// SPDX-License-Identifier: GPL-3.0-or-later
#include "syspulse/history.hpp"
#include "syspulse/private_store.hpp"
#include "tux/health.hpp"
#include "tux/native_diagnostics.hpp"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <atomic>
#include <csignal>
#include <iostream>
#include <unistd.h>
namespace {
std::atomic_bool interrupted{false};
static_assert(std::atomic_bool::is_always_lock_free,"Signal cancellation requires lock-free boolean atomics.");
extern "C" void interruptDiagnostic(int) { interrupted.store(true,std::memory_order_relaxed); }
class InterruptGuard {
    using Handler=void(*)(int);
    Handler previousInt_,previousTerm_;
public:
    InterruptGuard(){
        previousInt_=std::signal(SIGINT,interruptDiagnostic);
        if(previousInt_==SIG_ERR)throw std::runtime_error("Cannot establish diagnostic interruption handling.");
        previousTerm_=std::signal(SIGTERM,interruptDiagnostic);
        if(previousTerm_==SIG_ERR){std::signal(SIGINT,previousInt_);throw std::runtime_error("Cannot establish diagnostic termination handling.");}
    }
    ~InterruptGuard(){std::signal(SIGINT,previousInt_);std::signal(SIGTERM,previousTerm_);}
};
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);app.setApplicationName("SysPulse");app.setApplicationVersion(tux::Version);
    const auto args=app.arguments().mid(1);
    if(args==QStringList{"--version"}){std::cout<<"SysPulse diagnostic "<<tux::Version<<'\n';return 0;}
    if(args==QStringList{"--help"}){std::cout<<"SysPulse native read-only diagnostics\n--inspect ID [--json]  Read a fixed diagnostic locally\n--list-native --json   List native diagnostic IDs\n--preset ID            Save each completed check's redacted summary immediately\nPresets: balanced, storage, logs, all, performance, hardware, input\nSIGINT/SIGTERM cancel read-only work; completed summaries remain saved.\nNo arbitrary command, file path or administrator mode is accepted.\n";return 0;}
    if(::geteuid()==0){std::cerr<<"Run diagnostics as a normal user.\n";return 1;}
    try{
        InterruptGuard interruptGuard;
        if(args==QStringList{"--list-native","--json"}){std::cout<<QJsonDocument(QJsonObject{{"schema",1},{"backend","native-c++"},{"ids",QJsonArray::fromStringList(tux::native::ids())}}).toJson(QJsonDocument::Compact).constData()<<'\n';return 0;}
        if((args.size()==2||args.size()==3)&&args[0]=="--inspect"&&(args.size()==2||args[2]=="--json")){
            const auto report=tux::native::inspect(args[1],{},1000,&interrupted);
            std::cout<<QJsonDocument(report.json()).toJson(args.size()==3?QJsonDocument::Compact:QJsonDocument::Indented).constData()<<'\n';return report.code;
        }
        if(args.size()!=2||args[0]!="--preset")throw std::runtime_error("Use --help for supported diagnostic commands.");
        const auto plan=tux::healthPreset(args[1]);const auto directory=syspulse::historyDirectory();
        // Validate private report storage before starting a diagnostic. Nothing is
        // launched if existing history is unsafe or corrupt.
        auto storage=syspulse::storage::directory(directory,true,true);
        syspulse::readHistory(directory);
        int saved=0;
        const auto run=tux::runHealthCheck(plan,false,30000,&interrupted,[&](const QString&,const tux::Result* result){
            if(result){syspulse::appendHistory(directory,*result);++saved;}
        });
        bool ok=!run.stopped;
        for(const auto& result:run.results)if(result.code||result.cancelled)ok=false;
        std::cout<<saved<<" diagnostic summaries saved locally; "<<(run.stopped?"cancelled; remaining checks were not run":ok?"all checks completed":"some checks need attention")<<".\n";
        return run.stopped?130:ok?0:2;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
