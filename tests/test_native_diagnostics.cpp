// SPDX-License-Identifier: GPL-3.0-or-later
#include "tux/native_diagnostics.hpp"
#include "tux/core.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QSaveFile>
#include <chrono>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <sys/stat.h>
#include <sys/inotify.h>
#include <poll.h>
#include <unistd.h>
namespace {
int checks=0;
void require(bool c,const char* m){++checks;if(!c)throw std::runtime_error(m);}
void write(const QString& path,const QByteArray& data){QDir().mkpath(QFileInfo(path).path());QFile f(path);require(f.open(QIODevice::WriteOnly),"fixture opens");require(f.write(data)==data.size(),"fixture writes");}
void rejects(const std::function<void()>& f){bool denied=false;try{f();}catch(const std::exception&){denied=true;}require(denied,"invalid kernel observation is rejected");}
QByteArray statLine(const QByteArray& start="42") {QByteArray s="123 (fixture ) process) S";for(int i=4;i<=21;++i)s+=" 0";return s+" "+start+" 0 0\n";}
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    try {
        QTemporaryDir temp;require(temp.isValid(),"private fixture root");
        const tux::native::Roots r{temp.path()+"/proc",temp.path()+"/sys",temp.path()+"/etc"};
        QDir().mkpath(r.proc);QDir().mkpath(r.sys);QDir().mkpath(r.etc);
        const QByteArray psi="some avg10=1.25 avg60=0.50 avg300=0.10 total=18446744073709551615\nfull avg10=0.25 avg60=0.10 avg300=0.00 total=9007199254740993\n";
        const auto parsed=tux::native::parsePressure(psi);
        require(parsed["some"].toObject()["total"].toString()=="18446744073709551615","64-bit maximum is retained exactly");
        require(parsed["full"].toObject()["total"].toString()=="9007199254740993","counters beyond JSON double precision remain exact");
        require(parsed["some"].toObject()["avg10"].toDouble()==1.25,"pressure units retain percentages");
        for(const auto& invalid:QList<QByteArray>{"",psi+psi,"some avg10=1 avg60=2 avg300=3 total=-1\nfull avg10=0 avg60=0 avg300=0 total=0\n"}) {
            if(invalid==psi)continue;
            rejects([&]{tux::native::parsePressure(invalid);});
        }
        for(const auto& replacement:QList<QByteArray>{"nan","inf","100.1","-0.1","x"}) {auto b=psi;b.replace("avg10=1.25","avg10="+replacement);rejects([&]{tux::native::parsePressure(b);});}
        auto dup=psi;dup.replace("avg60=0.50","avg10=0.50");rejects([&]{tux::native::parsePressure(dup);});
        auto overflow=psi;overflow.replace("18446744073709551615","18446744073709551616");rejects([&]{tux::native::parsePressure(overflow);});
        write(r.proc+"/pressure/memory",psi);write(r.proc+"/pressure/io",psi);
        write(r.proc+"/cpuinfo","processor : 0\nmodel name : Fixture CPU\nflags : sse2 avx\nSerial : PRIVATE-SERIAL\n\nprocessor : 1\n");
        write(r.sys+"/devices/system/cpu/online","0-1\n");
        for(int i=0;i<2;++i){write(r.sys+QString("/devices/system/cpu/cpu%1/topology/core_id").arg(i),QByteArray::number(i));write(r.sys+QString("/devices/system/cpu/cpu%1/topology/physical_package_id").arg(i),"0");}
        write(r.proc+"/swaps","Filename Type Size Used Priority\n/swap\\040file file 4096 1024 -2\n");
        for(const auto& key:QStringList{"swappiness","page-cluster","vfs_cache_pressure","dirty_ratio","dirty_background_ratio","dirty_bytes","dirty_background_bytes"})write(r.proc+"/sys/vm/"+key,"60\n");
        write(r.sys+"/kernel/mm/transparent_hugepage/enabled","always [madvise] never\n");write(r.sys+"/kernel/mm/transparent_hugepage/defrag","always defer [never]\n");write(r.sys+"/kernel/mm/lru_gen/enabled","0x0007\n");
        write(r.sys+"/class/block/vda/size","131072\n");
        for(const auto& key:QStringList{"rotational","read_ahead_kb","logical_block_size","physical_block_size"})write(r.sys+"/class/block/vda/queue/"+key,key=="rotational"?"0\n":"512\n");
        write(r.sys+"/class/block/vda/queue/scheduler","[none] mq-deadline\n");
        write(r.proc+"/diskstats","252 0 vda 1 0 9007199254740993 0 2 0 100 0 0 0 0\n");
        const auto usb=r.sys+"/bus/usb/devices/usb1/";
        for(const auto& key:QStringList{"busnum","devnum","bDeviceClass","speed","maxchild","bcdUSB"})write(usb+key,key=="bDeviceClass"?"09\n":key=="bcdUSB"?"0200\n":"1\n");
        write(usb+"serial","PRIVATE-USB-SERIAL");
        for(const auto& key:QStringList{"bInterfaceNumber","bInterfaceClass","bInterfaceSubClass","bInterfaceProtocol"})write(r.sys+"/bus/usb/devices/1-1:1.0/"+key,"03\n");
        QDir().mkpath(r.sys+"/bus/usb/drivers/usbhid");require(QFile::link(r.sys+"/bus/usb/drivers/usbhid",r.sys+"/bus/usb/devices/1-1:1.0/driver"),"USB driver-binding fixture");
        write(r.proc+"/123/stat",statLine());write(r.proc+"/123/io","read_bytes: 9007199254740993\nwrite_bytes: 64\n");QDir().mkpath(r.proc+"/123/fd");QDir().mkpath(r.proc+"/123/map_files");
        write(r.etc+"/brave/policies/managed/a.json","PRIVATE-POLICY-CONTENTS");write(r.etc+"/brave/policies/managed/ignore.txt","ignored");
        require(QFile::link(temp.path()+"/outside.json",r.etc+"/brave/policies/managed/link.json"),"policy symlink fixture");
        write(r.proc+"/bus/input/devices","I: Bus=0003\nN: Name=\"Fixture keyboard\"\n");write(r.proc+"/cmdline","quiet i8042.nomux\n");
        require(tux::native::ids().size()==15,"exact closed native operation allowlist");
        for(const auto& id:tux::native::ids()){
            const auto observation=tux::native::inspect(id,r,10);
            if(observation.code)std::cerr<<id.toStdString()<<": "<<QJsonDocument(observation.json()).toJson().constData();
            require(observation.code==0&&observation.state=="complete","each native reader succeeds against a complete fixture");
            require(observation.json()["backend"]=="native-c++"&&!observation.data.isEmpty(),"typed native evidence is present");
            const auto& tool=tux::action(id);require(tool.native&&!tool.admin&&!tool.changes&&!tool.x11,"native catalog entries are read-only without privilege");
        }
        auto observed=tux::native::inspect("cpu-details",r,10);require(observed.data["logical_processors"]==2&&!QJsonDocument(observed.json()).toJson().contains("PRIVATE-SERIAL"),"CPU reads allowlisted fields and excludes serials");
        write(r.proc+"/cpuinfo","processor : 0\nflags : "+QByteArray(5000,'x')+"\n");
        observed=tux::native::inspect("cpu-details",r,10);require(observed.code==2&&observed.data["flags"].toString().size()==4096,"shortened CPU fields explicitly mark partial output");
        observed=tux::native::inspect("usb-topology",r,10);require(!QJsonDocument(observed.json()).toJson().contains("PRIVATE-USB-SERIAL")&&observed.data["interfaces"].toArray()[0].toObject()["driver"]=="usbhid","USB includes interface classes and bound drivers without serial strings");
        observed=tux::native::inspect("brave-policy-files",r,10);require(observed.data["filenames"].toArray().size()==1&&!QJsonDocument(observed.json()).toJson().contains("PRIVATE-POLICY-CONTENTS"),"policy discovery reads filenames only and excludes links");
        observed=tux::native::inspect("swap-details",r,10);require(observed.data["devices"].toArray()[0].toObject()["size_bytes"]=="4194304","KiB conversion is exact");
        require(tux::native::inspect("not-allowed",r,10).code==4,"unknown IDs fail before reading inputs");
        require(tux::native::inspect("disk-io",r,0).code==4,"invalid sample bounds fail");
        std::atomic_bool stop{true};require(tux::native::inspect("disk-io",r,100,&stop).code==130,"pre-cancel stops native operations");stop.store(false);
        std::thread cancel([&]{std::this_thread::sleep_for(std::chrono::milliseconds(40));stop.store(true);});
        observed=tux::native::inspect("disk-io",r,1000,&stop);cancel.join();require(observed.code==130,"live sample cancellation is bounded");
        auto replaceLater=[&](const QString& path,QByteArray bytes){
            const int watch=::inotify_init1(IN_CLOEXEC|IN_NONBLOCK);require(watch>=0,"kernel observation synchronization");
            require(::inotify_add_watch(watch,QFile::encodeName(path).constData(),IN_CLOSE_NOWRITE)>=0,"watch the first snapshot read");
            return std::thread([watch,path,bytes]{pollfd event{watch,POLLIN,0};if(::poll(&event,1,5000)>0){char buffer[4096];if(::read(watch,buffer,sizeof buffer)>0){QSaveFile f(path);if(f.open(QIODevice::WriteOnly)){f.write(bytes);f.commit();}}}::close(watch);});
        };
        auto reset=replaceLater(r.proc+"/diskstats","252 0 vda 0 0 1 0 0 0 0 0 0 0 0\n");
        observed=tux::native::inspect("disk-io",r,200);reset.join();
        require(observed.code==2&&observed.data["devices"].toArray().isEmpty(),"disk counter resets omit affected rates instead of producing negative spikes");
        auto recycled=replaceLater(r.proc+"/123/stat",statLine("43"));
        observed=tux::native::inspect("process-io",r,200);recycled.join();
        require(observed.code==2&&observed.data["processes"].toArray().isEmpty()&&observed.data["changed_or_exited"]==1,"process start identity changes cannot be attributed to an old sample");
        auto ioReset=replaceLater(r.proc+"/123/io","read_bytes: 1\nwrite_bytes: 0\n");
        observed=tux::native::inspect("process-io",r,200);ioReset.join();
        require(observed.code==2&&observed.data["processes"].toArray().isEmpty(),"process counter resets cannot produce false throughput");
        QFile::remove(r.proc+"/pressure/memory");require(::mkfifo(QFile::encodeName(r.proc+"/pressure/memory").constData(),0600)==0,"FIFO fixture");require(tux::native::inspect("memory-pressure",r,10).code!=0,"FIFO cannot hang a reader or manufacture PSI");QFile::remove(r.proc+"/pressure/memory");
        write(temp.path()+"/outside","some avg10=0 avg60=0 avg300=0 total=0\nfull avg10=0 avg60=0 avg300=0 total=0\n");require(QFile::link(temp.path()+"/outside",r.proc+"/pressure/memory"),"outside final symlink fixture");require(tux::native::inspect("memory-pressure",r,10).code!=0,"final symlinks cannot supply kernel data");
        QDir(r.proc+"/pressure").removeRecursively();QDir().mkpath(temp.path()+"/external-pressure");write(temp.path()+"/external-pressure/memory",psi);require(QFile::link(temp.path()+"/external-pressure",r.proc+"/pressure"),"outside parent symlink fixture");require(tux::native::inspect("memory-pressure",r,10).code!=0,"parent symlinks escaping the kernel root are rejected");
        QFile::remove(r.proc+"/cmdline");write(r.proc+"/cmdline",QByteArray(65537,'x'));require(tux::native::inspect("keyboard-boot",r,10).code!=0,"oversized input fails explicitly");
        QFile::remove(r.proc+"/sys/vm/swappiness");observed=tux::native::inspect("vm-tuning",r,10);require(observed.code==2&&observed.state=="partial"&&observed.data.size()==6,"missing optional tuning fields retain partial evidence");
        write(r.proc+"/swaps","Filename Type Size Used Priority\n/swap file 18446744073709551615 1 -2\n");require(tux::native::inspect("swap-details",r,10).code==4,"overflowing swap conversion fails");
        // A real unlinked open regular file in this isolated VM, and a live linked
        // filename ending in '(deleted)': only the actual unlinked inode qualifies.
        QFile unlinked(temp.filePath("native-open-proof"));require(unlinked.open(QIODevice::ReadWrite),"live open-file fixture");require(unlinked.write("retained bytes")==14,"live retained bytes");unlinked.flush();require(::unlink(QFile::encodeName(unlinked.fileName()).constData())==0,"unlink without closing fixture");
        QFile misleading(temp.filePath("still linked (deleted)"));require(misleading.open(QIODevice::ReadWrite),"linked suffix fixture");misleading.write("linked");misleading.flush();
        observed=tux::native::inspect("deleted-open-files",{},10);bool found=false,falsePositive=false;
        for(const auto& item:observed.data["files"].toArray()){const auto row=item.toObject();if(row["pid"]!=QString::number(::getpid()))continue;if(row["fd"]==QString::number(unlinked.handle()))found=true;if(row["fd"]==QString::number(misleading.handle()))falsePositive=true;}
        require(found&&!falsePositive,"live native fd scan verifies link count, without relying on the deleted suffix");
        tux::Result result;result.action=tux::action("deleted-open-files").title;result.output=QJsonDocument(observed.json()).toJson();result.command=tux::action("deleted-open-files").command;
        const auto summary=QJsonDocument(tux::sessionReport({result})).toJson();require(!summary.contains("native-open-proof")&&!summary.contains("output")&&!summary.contains("command"),"native details never leak through summary export");
        std::cout<<checks<<" native parser, file guard, scope, precision, cancellation and real deleted-file checks passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
