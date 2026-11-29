// SPDX-License-Identifier: GPL-3.0-or-later
// Manual only: fixed harmless root probe in a disposable VM with test-only policy.
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <unistd.h>
struct Subject {QString kind;QVariantMap values;};
using Identities=QList<Subject>;
using Details=QMap<QString,QString>;
Q_DECLARE_METATYPE(Subject)
Q_DECLARE_METATYPE(Identities)
Q_DECLARE_METATYPE(Details)
QDBusArgument& operator<<(QDBusArgument& a,const Subject& s){a.beginStructure();a<<s.kind<<s.values;a.endStructure();return a;}
const QDBusArgument& operator>>(const QDBusArgument& a,Subject& s){a.beginStructure();a>>s.kind>>s.values;a.endStructure();return a;}
class CancelAgent final:public QObject,protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface","org.freedesktop.PolicyKit1.AuthenticationAgent")
public:
    bool invoked=false,expected=false;QString actionId;QStringList detailKeys;
public slots:
    void BeginAuthentication(const QString& action,const QString&,const QString&,const Details& details,const QString&,const Identities&,const QDBusMessage& request){
        invoked=true;actionId=action;detailKeys=details.keys();
        // Agent details need not repeat the program. The root-only fixture rule
        // already scopes the request to the fixed executable and argument vector.
        expected=action=="org.freedesktop.policykit.exec"&&(!details.contains("program")||details.value("program")=="/usr/bin/syspulse-auth-probe");
        setDelayedReply(true);
        connection().send(request.createErrorReply("org.freedesktop.PolicyKit1.Error.Cancelled","Cancelled by isolated VM test agent."));
    }
    void CancelAuthentication(const QString&){}
};
qulonglong startTicks(qint64 pid){QFile f(QString("/proc/%1/stat").arg(pid));if(!f.open(QIODevice::ReadOnly))throw std::runtime_error("Cannot identify waiting authorization process.");const auto b=f.readAll();const auto fields=b.mid(b.lastIndexOf(") ")+2).simplified().split(' ');bool ok=false;const auto n=fields.value(19).toULongLong(&ok);if(!ok)throw std::runtime_error("Invalid authorization process identity.");return n;}
int main(int argc,char** argv){QCoreApplication app(argc,argv);const auto args=app.arguments().mid(1);
    const QStringList modes={"allow","deny","cancel"};
    if(args.size()==2&&args[0]=="--elevated"&&modes.contains(args[1])){std::cout<<"probe-euid="<<::geteuid()<<'\n';return ::geteuid()==0?0:1;}
    if(args.size()==2&&args[0]=="--wait-exec"&&modes.contains(args[1])&&::geteuid()!=0){char go=0;if(::read(STDIN_FILENO,&go,1)!=1||go!='G')return 2;const auto mode=args[1].toLatin1();::execl("/usr/bin/pkexec","pkexec","--disable-internal-agent","/usr/bin/syspulse-auth-probe","--elevated",mode.constData(),nullptr);return 3;}
    try{
        if(::geteuid()==0||args.size()!=2||args[0]!="--exercise"||!modes.contains(args[1]))throw std::runtime_error("Run --exercise allow|deny|cancel as the VM test user after installing the scoped fixture.");
        qDBusRegisterMetaType<Subject>();qDBusRegisterMetaType<Identities>();qDBusRegisterMetaType<Details>();
        auto bus=QDBusConnection::systemBus();if(!bus.isConnected())throw std::runtime_error("Real system bus is required.");
        QDBusInterface authority("org.freedesktop.PolicyKit1","/org/freedesktop/PolicyKit1/Authority","org.freedesktop.PolicyKit1.Authority",bus);
        if(!authority.isValid())throw std::runtime_error("Real PolicyKit authority is required.");
        CancelAgent agent;const QString path="/org/syspulse/IsolatedCancelAgent";
        if(!bus.registerObject(path,&agent,QDBusConnection::ExportAllSlots))throw std::runtime_error("Cannot export the test authentication agent.");
        QProcess process;process.start(app.applicationFilePath(),{"--wait-exec",args[1]});
        if(!process.waitForStarted(5000))throw std::runtime_error("Cannot start waiting probe process.");
        // pkexec authorizes its calling parent, which is this driver process.
        const Subject subject{"unix-process",{{"pid",uint(::getpid())},{"uid",uint(::geteuid())},{"start-time",QVariant::fromValue(startTicks(::getpid()))}}};
        bool registered=false;
        if(args[1]=="cancel"){
            const auto reply=authority.call("RegisterAuthenticationAgent",QVariant::fromValue(subject),QString("C"),path);
            if(reply.type()==QDBusMessage::ErrorMessage){process.kill();process.waitForFinished(3000);throw std::runtime_error(("Real agent registration failed: "+reply.errorName()+" "+reply.errorMessage()).toStdString());}registered=true;
        }
        bool timedOut=false;QTimer timeout;timeout.setSingleShot(true);
        QObject::connect(&timeout,&QTimer::timeout,&app,[&]{timedOut=true;process.kill();});
        QObject::connect(&process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),&app,[&]{app.quit();});
        process.write("G",1);process.closeWriteChannel();timeout.start(25000);app.exec();timeout.stop();
        if(registered)authority.call("UnregisterAuthenticationAgent",QVariant::fromValue(subject),path);
        const auto output=process.readAllStandardOutput(),error=process.readAllStandardError();const int code=process.exitCode();
        const bool root=output.contains("probe-euid=0");
        const bool passed=!timedOut&&process.exitStatus()==QProcess::NormalExit&&(args[1]=="allow"?(code==0&&root&&!agent.invoked):args[1]=="deny"?(code==127&&!root&&!agent.invoked):(code==126&&!root&&agent.invoked&&agent.expected));
        const QJsonObject receipt{{"schema",1},{"mode",args[1]},{"exit_code",code},{"authentication_agent_invoked",agent.invoked},{"expected_action",agent.expected},{"agent_action_id",agent.actionId},{"agent_detail_keys",QJsonArray::fromStringList(agent.detailKeys)},{"harmless_probe_ran_as_root",root},{"timed_out",timedOut},{"passed",passed}};
        std::cout<<QJsonDocument(receipt).toJson(QJsonDocument::Compact).constData()<<'\n';
        if(!passed)std::cerr<<error.constData();
        return passed?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
#include "syspulse_auth_live_probe.moc"
