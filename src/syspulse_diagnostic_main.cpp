// SPDX-License-Identifier: GPL-3.0-or-later
#include "syspulse/history.hpp"
#include "tux/health.hpp"
#include "tux/native_diagnostics.hpp"
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <iostream>
#include <unistd.h>
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);app.setApplicationName("SysPulse");app.setApplicationVersion(tux::Version);
    const auto args=app.arguments().mid(1);
    if(args==QStringList{"--version"}){std::cout<<"SysPulse diagnostic "<<tux::Version<<'\n';return 0;}
    if(args==QStringList{"--help"}){std::cout<<"SysPulse native read-only diagnostics\n--inspect ID [--json]  Read a fixed diagnostic locally\n--list-native --json   List native diagnostic IDs\n--preset ID            Save reviewed read-only preset summaries locally\nPresets: balanced, storage, logs, all, performance, hardware, input\nNo arbitrary command, file path or administrator mode is accepted.\n";return 0;}
    if(::geteuid()==0){std::cerr<<"Run diagnostics as a normal user.\n";return 1;}
    try{
        if(args==QStringList{"--list-native","--json"}){std::cout<<QJsonDocument(QJsonObject{{"schema",1},{"backend","native-c++"},{"ids",QJsonArray::fromStringList(tux::native::ids())}}).toJson(QJsonDocument::Compact).constData()<<'\n';return 0;}
        if((args.size()==2||args.size()==3)&&args[0]=="--inspect"&&(args.size()==2||args[2]=="--json")){
            const auto report=tux::native::inspect(args[1]);std::cout<<QJsonDocument(report.json()).toJson(args.size()==3?QJsonDocument::Compact:QJsonDocument::Indented).constData()<<'\n';return report.code;
        }
        if(args.size()!=2||args[0]!="--preset")throw std::runtime_error("Use --help for supported diagnostic commands.");
        const auto plan=tux::healthPreset(args[1]);const auto run=tux::runHealthCheck(plan,false,30000);
        bool ok=true;for(const auto& result:run.results){syspulse::appendHistory(syspulse::historyDirectory(),result);if(result.code||result.cancelled)ok=false;}
        std::cout<<run.results.size()<<" diagnostic summaries saved locally; "<<(ok?"all checks completed":"some checks need attention")<<".\n";return ok?0:2;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
