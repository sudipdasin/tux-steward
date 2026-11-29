// SPDX-License-Identifier: GPL-3.0-or-later
#include "tux/core.hpp"
#include "tux/health.hpp"
#include "tux/native_diagnostics.hpp"
#include "syspulse/schedule.hpp"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <iostream>
#include <stdexcept>
namespace {
int checks=0;
void require(bool c,const char* m){++checks;if(!c)throw std::runtime_error(m);}
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    if(app.arguments().contains("--resolver-probe"))return tux::unavailable(tux::action("cpu-details")).isEmpty()?0:19;
    if(QFileInfo(app.applicationFilePath()).fileName()=="syspulse-diagnostic")return 91; // hostile PATH fixture
    try{
        const auto helper=app.applicationDirPath()+"/syspulse-diagnostic";
        require(QFileInfo(helper).isExecutable(),"real compiled helper is built beside test executable");
        auto result=tux::runCommand({helper,"--list-native","--json"},5000);
        require(result.code==0&&QJsonDocument::fromJson(result.output).object()["ids"].toArray()==QJsonArray::fromStringList(tux::native::ids()),"CLI enumerates exactly the native allowlist");
        require(tux::runCommand({helper,"--help"},5000).output.contains("--inspect"),"CLI has discoverable usage");
        QTemporaryDir hostile;require(hostile.isValid(),"private hostile PATH directory");
        require(QFile::copy(app.applicationFilePath(),hostile.filePath("syspulse-diagnostic")),"hostile native-name executable fixture");
        const auto oldPath=qgetenv("PATH");qputenv("PATH",hostile.path().toUtf8());qputenv("SYSPULSE_PROC_ROOT",hostile.path().toUtf8());
        QJsonArray receipt;
        for(const auto& id:tux::native::ids()){
            const auto& tool=tux::action(id);const auto command=tux::executionCommand(tool);
            require(command.first()==QFileInfo(helper).canonicalFilePath()&&command.mid(1)==QStringList{"--inspect",id,"--json"},"runner pins the compiled sibling and fixed arguments, independent of PATH");
            require(tux::unavailable(tool).isEmpty(),"native availability requires the packaged helper, not optional Linux tools");
            result=tux::execute(id,false,6000);
            const auto object=QJsonDocument::fromJson(result.output).object();
            if(object.isEmpty())std::cerr<<id.toStdString()<<" code "<<result.code<<" "<<result.output.constData()<<'\n';
            require(!object.isEmpty()&&object["schema"]==1&&object["backend"]=="native-c++"&&object["id"]==id,"every live reader produces structured native kernel evidence");
            require(object["code"].toInt(-1)==result.code&&QStringList{"complete","partial","unavailable","error"}.contains(object["state"].toString()),"permission gaps and unsupported interfaces retain actual exit/state");
            require(!result.truncated&&result.command==command&&tux::resultMatches(tool,result),"native output stays bounded and command identity is exact");
            auto altered=result;altered.command.append("--unreviewed");require(!tux::resultMatches(tool,altered),"altered native arguments cannot be matched to a reviewed result");
            require(tux::incompleteHealthActions({id},{result}).isEmpty()==(result.code==0),"native health recovery uses actual helper identity and completion state");
            receipt.append(QJsonObject{{"id",id},{"code",result.code},{"state",object["state"]},{"output_bytes",result.output.size()}});
        }
        qputenv("PATH",oldPath);qunsetenv("SYSPULSE_PROC_ROOT");
        result=tux::runCommand({helper,"--inspect","cpu-details; touch unreviewed-file","--json"},5000);
        require(result.code==4&&QJsonDocument::fromJson(result.output).object()["data"].toObject().isEmpty(),"unknown IDs are errors without executing text");
        require(tux::runCommand({helper,"--inspect","cpu-details","--root",hostile.path()},5000).code==1,"CLI refuses alternate roots and extra arguments");
        require(tux::runCommand({helper,"--preset","arbitrary"},5000).code==1,"unknown presets are rejected");
        std::atomic_bool cancel{true};result=tux::execute("disk-io",false,6000,{},&cancel);require(result.cancelled&&result.code==130,"reviewed native sampling supports runner cancellation");
        require(tux::healthPreset("all")==QStringList{"storage","memory","devices","failed","kernel","journal"},"existing all schedule scope is frozen at six core checks");
        for(const auto& preset:QStringList{"performance","hardware","input"}){
            const auto plan=tux::healthPreset(preset);require(!plan.isEmpty(),"new native preset exists");
            for(const auto& id:plan)require(tux::action(id).native,"new presets contain only native read-only diagnostics");
            syspulse::schedule::Plan schedule;schedule.preset=preset;
            require(syspulse::schedule::service(schedule).contains("--preset "+preset),"native schedule uses a fixed reviewed preset, without interpolated commands");
        }
        const auto probe=hostile.filePath("resolver-probe");require(QFile::copy(app.applicationFilePath(),probe),"isolated sibling resolver probe");
        require(QFile::remove(hostile.filePath("syspulse-diagnostic")),"remove hostile helper");
        require(tux::runCommand({probe,"--resolver-probe"},5000).code==19,"missing packaged sibling is unavailable");
        require(QFile::link(helper,hostile.filePath("syspulse-diagnostic")),"symlink sibling fixture");require(tux::runCommand({probe,"--resolver-probe"},5000).code==19,"helper symlinks cannot redirect execution outside the package");
        QFile::remove(hostile.filePath("syspulse-diagnostic"));require(QFile::copy(helper,hostile.filePath("syspulse-diagnostic")),"regular packaged helper fixture");
        QFile unsafe(hostile.filePath("syspulse-diagnostic"));const auto permissions=unsafe.permissions();require(unsafe.setPermissions(permissions|QFileDevice::WriteOther),"unsafe helper permissions fixture");
        require(tux::runCommand({probe,"--resolver-probe"},5000).code==19,"world-writable helper is unavailable");
        require(unsafe.setPermissions(permissions&~QFileDevice::WriteOther&~QFileDevice::WriteGroup),"restore helper safety");require(tux::runCommand({probe,"--resolver-probe"},5000).code==0,"safe complete sibling installation is available");
        QFile directoryPermissions(hostile.path());const auto original=directoryPermissions.permissions();
        require(directoryPermissions.setPermissions(original|QFileDevice::WriteOther),"unsafe package-directory fixture");
        require(tux::runCommand({probe,"--resolver-probe"},5000).code==19,"shared writable package directory is unavailable");
        require(directoryPermissions.setPermissions(original),"restore package-directory safety");
        if(argc==2){QFile output(QString::fromLocal8Bit(argv[1]));require(output.open(QIODevice::WriteOnly),"live receipt destination");output.write(QJsonDocument(QJsonObject{{"schema",1},{"observations",receipt}}).toJson());}
        std::cout<<checks<<" native live CLI, protected-helper, preset, recovery and scope checks passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
