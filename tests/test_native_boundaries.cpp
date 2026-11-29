// SPDX-License-Identifier: GPL-3.0-or-later
#include "tux/native_diagnostics.hpp"
#include "syspulse/metrics.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QSaveFile>
#include <QTemporaryDir>
#include <poll.h>
#include <fcntl.h>
#include <sys/inotify.h>
#include <sys/resource.h>
#include <unistd.h>
#include <iostream>
#include <stdexcept>
#include <thread>
namespace {
int checks=0;
void expect(bool c,const char* message){++checks;if(!c)throw std::runtime_error(message);}
void put(const QString& path,const QByteArray& data){QDir().mkpath(QFileInfo(path).path());QFile f(path);expect(f.open(QIODevice::WriteOnly),"fixture opens");expect(f.write(data)==data.size(),"fixture writes");}
QByteArray identity(int pid){QByteArray line=QByteArray::number(pid)+" (fixture) S";for(int i=4;i<22;++i)line+=" 0";return line+" 42 0 0\n";}
std::thread replaceAfterRead(const QString& path,const QByteArray& data){
    const int fd=::inotify_init1(IN_CLOEXEC|IN_NONBLOCK);expect(fd>=0,"snapshot synchronization descriptor");
    expect(::inotify_add_watch(fd,QFile::encodeName(path).constData(),IN_CLOSE_NOWRITE)>=0,"snapshot read watch");
    return std::thread([fd,path,data]{pollfd ready{fd,POLLIN,0};if(::poll(&ready,1,5000)>0){char event[4096];if(::read(fd,event,sizeof event)>0){QSaveFile file(path);if(file.open(QIODevice::WriteOnly)){file.write(data);file.commit();}}}::close(fd);});
}
struct RestoreLimit {rlimit old{};bool changed=false;~RestoreLimit(){if(changed)::setrlimit(RLIMIT_NOFILE,&old);}};
}
int main(int argc,char** argv){QCoreApplication app(argc,argv);try{
    using namespace syspulse::metrics;
    int rejected=0;
    const QString valid="252 0 vda 1 0 10 0 2 0 20 0 0 30 0\n";
    auto parsed=parseDisks(valid+"252 1 bad 1 malformed 10 0 2 0 20 0 0 30 0\n",&rejected);
    expect(parsed.size()==1&&rejected==1,"unused malformed counter columns cannot be silently accepted");
    expect(parseDisks(valid+valid,&rejected).isEmpty()&&rejected==2,"duplicate names and device numbers have no trusted winner");
    expect(parseDisks(valid+QString(valid).replace("vda","renamed"),&rejected).isEmpty()&&rejected==2,"duplicate major/minor identities under different names are excluded");
    expect(parseDisks(valid+QString(valid).replace("252 0","253 0"),&rejected).isEmpty()&&rejected==2,"one name cannot represent two identities in a snapshot");
    auto before=parseDisks(valid).value("vda"),after=before;
    expect(sameDisk(before,after),"unchanged device identity is comparable");after.minor=1;expect(!sameDisk(before,after),"minor-number replacement breaks the baseline");after=before;after.major=253;expect(!sameDisk(before,after),"major-number replacement breaks the baseline");after=before;after.generation="2";before.generation="1";expect(!sameDisk(before,after),"same-number disk generation replacement breaks the baseline");
    NetworkCounters first{1,2,7},second{3,4,8};expect(!sameNetwork(first,second),"recycled network names do not bridge different ifindexes");
    QTemporaryDir temp;expect(temp.isValid(),"private boundary fixtures");
    const tux::native::Roots roots{temp.path()+"/proc",temp.path()+"/sys",temp.path()+"/etc"};
    for(const auto& root:QStringList{roots.proc,roots.sys,roots.etc})QDir().mkpath(root);
    put(roots.proc+"/diskstats",(valid+"malformed\n").toUtf8());
    auto result=tux::native::inspect("disk-io",roots,10);
    expect(result.code==2&&result.data["devices"].toArray().size()==1,"native sampling retains good data and reports malformed rows as partial");
    put(roots.proc+"/diskstats","malformed\n");expect(tux::native::inspect("disk-io",roots,10).code==4,"a readable corrupt disk table is an error rather than unsupported hardware");
    put(roots.proc+"/diskstats",valid.toUtf8());put(roots.sys+"/class/block/vda/diskseq","1\n");
    auto replace=replaceAfterRead(roots.sys+"/class/block/vda/diskseq","2\n");result=tux::native::inspect("disk-io",roots,200);replace.join();
    expect(result.code==2&&result.data["devices"].toArray().isEmpty(),"live generation changes omit rates even when counters do not decrease");
    replace=replaceAfterRead(roots.proc+"/diskstats",QString(valid).replace("252 0","253 0").toUtf8());result=tux::native::inspect("disk-io",roots,200);replace.join();
    expect(result.code==2&&result.data["devices"].toArray().isEmpty(),"live major/minor replacement cannot produce throughput for the old device");
    put(roots.sys+"/kernel/mm/transparent_hugepage/enabled","[madvise] always never\n");
    result=tux::native::inspect("hugepage-status",roots,10);expect(result.code==2&&result.data.contains("enabled"),"one missing huge-page interface preserves the supported field as partial");
    put(roots.sys+"/kernel/mm/lru_gen/enabled","+1\n");expect(tux::native::inspect("mglru-status",roots,10).code==4,"signed-looking MGLRU masks are invalid");
    put(roots.proc+"/swaps","Filename-invalid\n");expect(tux::native::inspect("swap-details",roots,10).code==4,"a partial header cannot masquerade as an empty swap inventory");
    put(roots.proc+"/swaps","Filename Type Size Used Priority\n/swap file 4 0 -2\n/swap file 4 0 -2\n");expect(tux::native::inspect("swap-details",roots,10).code==4,"duplicate swap paths cannot be double counted");
    put(roots.proc+"/cpuinfo","processor : 0\nprocessor : 0\n");expect(tux::native::inspect("cpu-details",roots,10).code==4,"duplicate CPU records are rejected");
    put(roots.proc+"/cpuinfo","processor : 0\n");put(roots.sys+"/devices/system/cpu/cpu0/topology/core_id","-1\n");put(roots.sys+"/devices/system/cpu/cpu0/topology/physical_package_id","-1\n");
    result=tux::native::inspect("cpu-details",roots,10);expect(result.code==2&&!result.data.contains("reported_cores"),"unknown topology does not fabricate one real core or package");
    const auto hostile=QString("quiet ")+QChar(0x202e)+QChar(0x85)+QChar(0x1b)+" parameter\n";
    put(roots.proc+"/cmdline",hostile.toUtf8());result=tux::native::inspect("keyboard-boot",roots,10);
    const auto text=result.data["parameters"].toString();expect(!text.contains(QChar(0x202e))&&!text.contains(QChar(0x85))&&!text.contains(QChar(0x1b)),"bidi, C1 and terminal controls are neutralized in local details");
    put(roots.etc+"/brave/policies/managed/good.json","not read");
    const auto bad=QFile::encodeName(roots.etc+"/brave/policies/managed/")+QByteArray("invalid-")+QByteArray(1,char(0xff))+".json";
    const int invalid=::open(bad.constData(),O_CREAT|O_WRONLY|O_CLOEXEC,0600);expect(invalid>=0,"raw filename fixture");::close(invalid);
    result=tux::native::inspect("brave-policy-files",roots,10);expect(result.code==2&&result.data["filenames"].toArray().size()==1,"unrepresentable filenames mark incomplete discovery");
    QFile held(temp.filePath("open-proof"));expect(held.open(QIODevice::ReadWrite),"held unlinked-file fixture");held.write("retained");held.flush();expect(::unlink(QFile::encodeName(held.fileName()).constData())==0,"unlink without closing");
    put(roots.proc+"/123/stat",identity(123));QDir().mkpath(roots.proc+"/123/map_files");QDir().mkpath(roots.proc+"/123/fd");
    for(int i=0;i<128;++i)expect(QFile::link(QString("/proc/self/fd/%1").arg(held.handle()),roots.proc+QString("/123/fd/%1").arg(i)),"reference-limit fixture");
    result=tux::native::inspect("deleted-open-files",roots,10);
    expect(result.code==2&&result.data["files"].toArray().size()==128,"exactly reaching the deleted-file cap cannot report complete");
    expect(result.data["unique_inodes"]==1&&result.data["unique_logical_bytes"]=="8","repeated open references still deduplicate the logical estimate");
    for(int i=1000;i<1020;++i){put(roots.proc+QString("/%1/stat").arg(i),identity(i));put(roots.proc+QString("/%1/io").arg(i),"read_bytes: 10\nwrite_bytes: 20\n");}
    RestoreLimit limits;expect(::getrlimit(RLIMIT_NOFILE,&limits.old)==0,"read descriptor limits");auto small=limits.old;small.rlim_cur=qMin<rlim_t>(32,limits.old.rlim_cur);expect(::setrlimit(RLIMIT_NOFILE,&small)==0,"lower only this test's descriptor soft limit");limits.changed=true;
    result=tux::native::inspect("process-io",roots,10);
    expect(result.code==2&&result.data["descriptor_budget"].toInt()<=8,"sampling adapts to low descriptor limits instead of exhausting the process");
    expect(result.data["processes"].toArray().size()>0&&result.data["processes"].toArray().size()<=result.data["descriptor_budget"].toInt(),"bounded samples remain available under descriptor pressure");
    std::cout<<checks<<" native boundary, identity, incomplete-state and resource-pressure checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
