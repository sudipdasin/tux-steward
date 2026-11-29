// SPDX-License-Identifier: GPL-3.0-or-later
#include "syspulse/history.hpp"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QThread>
#include <csignal>
#include <functional>
#include <unistd.h>
#include <iostream>
#include <stdexcept>
namespace {
int checks=0;
void expect(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
bool waitUntil(QCoreApplication& app,const std::function<bool()>& ready,int limit=5000){QElapsedTimer t;t.start();while(!ready()&&t.elapsed()<limit){app.processEvents();QThread::msleep(5);}return ready();}
QByteArray bytes(const QString& path){QFile file(path);if(!file.open(QIODevice::ReadOnly))return {};return file.readAll();}
void put(const QString& path,const QByteArray& data){QDir().mkpath(QFileInfo(path).path());QFile file(path);expect(file.open(QIODevice::WriteOnly),"fixture record opens");expect(file.write(data)==data.size(),"fixture record writes");file.close();expect(file.setPermissions(QFile::ReadOwner|QFile::WriteOwner),"fixture remains owner-only");}
QProcessEnvironment environment(const QString& helpers,const QString& root){auto env=QProcessEnvironment::systemEnvironment();env.insert("PATH",helpers);env.insert("XDG_DATA_HOME",root+"/share");env.insert("SYSPULSE_BATCH_MARKER",root);return env;}
}
int main(int argc,char** argv){
    const auto name=QFileInfo(QString::fromLocal8Bit(argv[0])).fileName();
    if(QStringList{"df","free","lsblk","systemctl"}.contains(name)){
        const auto root=qEnvironmentVariable("SYSPULSE_BATCH_MARKER");QFile marker(root+"/seen-"+name);
        if(!marker.open(QIODevice::WriteOnly))return 91;
        marker.write(QByteArray::number(::getpid()));marker.close();
        std::cout<<"PRIVATE_SAMPLE_OUTPUT /home/private-device\n"<<std::flush;
        if(name=="free")::sleep(30);
        return 0;
    }
    QCoreApplication app(argc,argv);
    try{
        const auto helper=app.applicationDirPath()+"/syspulse-diagnostic";expect(QFileInfo(helper).isExecutable(),"real compiled diagnostic helper exists");
        QTemporaryDir fixtures;expect(fixtures.isValid(),"private subprocess fixtures");const auto helpers=fixtures.path()+"/bin";QDir().mkpath(helpers);
        for(const auto& program:QStringList{"df","free","lsblk","systemctl"})expect(QFile::copy(app.applicationFilePath(),helpers+"/"+program),"native command fixture, without shell wrappers");
        const auto first=fixtures.path()+"/first";QDir().mkpath(first);
        QProcess batch;batch.setProcessEnvironment(environment(helpers,first));batch.start(helper,{"--preset","balanced"});expect(batch.waitForStarted(5000),"preset helper starts");
        expect(waitUntil(app,[&]{return QFile::exists(first+"/seen-free");}),"second check is running");
        const auto history=first+"/share/syspulse";auto rows=syspulse::readHistory(history);
        expect(rows.size()==1&&rows[0].toObject()["action"]=="Storage usage"&&rows[0].toObject()["code"]==0,"first summary is already durable while the next check is still active");
        expect(!QFile::exists(first+"/seen-lsblk")&&!QFile::exists(first+"/seen-systemctl"),"unreviewed later stages have not started");
        batch.terminate();expect(batch.waitForFinished(5000),"SIGTERM cancels the active owned subprocess within the deadline");
        expect(batch.exitStatus()==QProcess::NormalExit&&batch.exitCode()==130,"preset interruption has an explicit cancellation exit rather than a crash");
        rows=syspulse::readHistory(history);
        expect(rows.size()==2&&rows[1].toObject()["cancelled"].toBool()&&rows[1].toObject()["code"]==130,"completed and cancelled summaries both survive interruption");
        expect(!QFile::exists(first+"/seen-lsblk")&&!QFile::exists(first+"/seen-systemctl"),"no remaining diagnostic starts after cancellation");
        const auto report=bytes(history+"/history.json");expect(!report.contains("PRIVATE_SAMPLE_OUTPUT")&&!report.contains("private-device")&&!report.contains("command")&&!report.contains("output"),"interrupted batch storage remains a strict redacted summary");
        for(const auto& row:rows)expect(QDateTime::fromString(row.toObject()["finished_at"].toString(),Qt::ISODate).isValid(),"each streamed completion has its own valid timestamp");
        const auto corrupt=fixtures.path()+"/corrupt";QDir().mkpath(corrupt);put(corrupt+"/share/syspulse/history.json","[broken");
        expect(QFile::setPermissions(corrupt+"/share/syspulse",QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner),"corrupt-history fixture has otherwise valid private permissions");
        QProcess refused;refused.setProcessEnvironment(environment(helpers,corrupt));refused.start(helper,{"--preset","balanced"});expect(refused.waitForStarted(5000)&&refused.waitForFinished(5000),"corrupt-history preflight returns");
        expect(refused.exitCode()==1&&!QFile::exists(corrupt+"/seen-df")&&bytes(corrupt+"/share/syspulse/history.json")=="[broken","corrupt saved history is retained and no diagnostic is launched");
        const auto failure=fixtures.path()+"/write-failure";QDir().mkpath(failure);
        QProcess cannotSave;cannotSave.setProcessEnvironment(environment(helpers,failure));cannotSave.start(helper,{"--preset","balanced"});expect(cannotSave.waitForStarted(5000)&&waitUntil(app,[&]{return QFile::exists(failure+"/seen-free");}),"write-failure batch reaches the slow second check");
        const auto privateDirectory=failure+"/share/syspulse";expect(QFile::setPermissions(privateDirectory,QFile::ReadOwner|QFile::ExeOwner),"simulate lost directory write access only in this fixture");
        cannotSave.terminate();const bool ended=cannotSave.waitForFinished(5000);QFile::setPermissions(privateDirectory,QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner);
        expect(ended&&cannotSave.exitCode()==1,"a summary write failure is a failure, never manufactured success");
        expect(syspulse::readHistory(privateDirectory).size()==1&&!QFile::exists(failure+"/seen-lsblk"),"earlier summary survives a later storage failure and remaining work stops");
        QProcess inspect;inspect.start(helper,{"--inspect","disk-io","--json"});expect(inspect.waitForStarted(5000),"native inspection starts");
        const auto pid=inspect.processId();
        expect(waitUntil(app,[&]{const auto status=bytes(QString("/proc/%1/status").arg(pid));for(const auto& line:status.split('\n'))if(line.startsWith("SigCgt:")){bool ok=false;const auto caught=line.mid(7).trimmed().toULongLong(&ok,16);return ok&&(caught&(quint64(1)<<(SIGINT-1)))&&(caught&(quint64(1)<<(SIGTERM-1)));}return false;}),"native inspection established both signal handlers");
        expect(inspect.state()==QProcess::Running&&::kill(pid,SIGINT)==0,"interrupt only the owned native inspection process");
        expect(inspect.waitForFinished(5000)&&inspect.exitStatus()==QProcess::NormalExit&&inspect.exitCode()==130,"SIGINT is handled gracefully by the native reader");
        const auto result=QJsonDocument::fromJson(inspect.readAllStandardOutput()).object();
        expect(result["state"]=="cancelled"&&result["code"]==130&&result["id"]=="disk-io","machine-readable native cancellation retains a valid report envelope");
        std::cout<<checks<<" actual diagnostic streaming, preflight, storage-failure and SIGINT/SIGTERM checks passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
