// SPDX-License-Identifier: GPL-3.0-or-later
#include "tux/native_diagnostics.hpp"
#include "syspulse/metrics.hpp"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QRegularExpression>
#include <QSet>
#include <QThread>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <limits>
#include <memory>
#include <vector>
#include <stdexcept>
#include <sys/stat.h>
#include <sys/resource.h>
#include <sys/utsname.h>
#include <unistd.h>
namespace tux::native {
namespace {
constexpr int MaxEntries=4096, MaxProcesses=512, MaxDevices=256, MaxFds=8192;
struct Error : std::runtime_error { int code; bool fatal; Error(const QString& s,int c=4,bool f=false):std::runtime_error(s.toStdString()),code(c),fatal(f){} };
struct Fd {
    int n=-1;
    explicit Fd(int value=-1):n(value){}
    ~Fd(){if(n>=0)::close(n);}
    Fd(const Fd&)=delete; Fd& operator=(const Fd&)=delete;
};
QString clean(QString s,int limit=4096) {
    for(auto& c:s) if(c.category()==QChar::Other_Control || c.category()==QChar::Other_Format) c=QChar(' ');
    return s.left(limit);
}
quint64 number(const QString& s) {
    const auto n=syspulse::metrics::unsignedNumber(s);
    if(!n) throw Error("Invalid unsigned kernel counter.");
    return *n;
}
QString decimal(quint64 n){return QString::number(n);}
void note(Report& r,const QString& s){if(r.notes.size()<32&&!r.notes.contains(s))r.notes.append(s);r.state="partial";r.code=2;}
void check(const std::atomic_bool* cancel,QElapsedTimer& deadline) {
    if(cancel&&cancel->load(std::memory_order_relaxed))throw Error("Diagnostic cancelled.",130);
    if(deadline.elapsed()>12000)throw Error("Native diagnostic scan reached its time limit.",124);
}
QByteArray readAt(int directory,const QString& leaf,int limit=65536) {
    const auto name=QFile::encodeName(leaf);
    Fd fd(::openat(directory,name.constData(),O_RDONLY|O_CLOEXEC|O_NONBLOCK|O_NOFOLLOW));
    if(fd.n<0)throw Error(QString("Cannot read %1: %2").arg(clean(leaf),QString::fromLocal8Bit(std::strerror(errno))),errno==ENOENT?3:4);
    struct stat st{};
    if(::fstat(fd.n,&st)||!S_ISREG(st.st_mode))throw Error("Kernel input is not a regular file.");
    QByteArray data;char buffer[4096];
    while(true){const auto n=::read(fd.n,buffer,qMin<int>(sizeof buffer,limit+1-data.size()));
        if(n<0){if(errno==EINTR)continue;throw Error("Kernel input read failed.");}
        if(!n)break;
        data.append(buffer,int(n));if(data.size()>limit)throw Error("Kernel input exceeds the size limit.");}
    return data;
}
// Resolve legitimate sysfs links once, then walk using anchored O_NOFOLLOW directory
// descriptors. A racing replacement cannot redirect a later open outside this root.
std::unique_ptr<Fd> directory(const QString& root,const QString& relative={}) {
    const auto base=QFileInfo(root).canonicalFilePath();
    const auto full=QFileInfo(root+(relative.isEmpty()?"":"/"+relative)).canonicalFilePath();
    if(base.isEmpty()||full.isEmpty()||(full!=base&&!full.startsWith(base+"/")))throw Error("Kernel directory is unavailable or escapes its fixed root.",3);
    auto current=std::make_unique<Fd>(::open(QFile::encodeName(base).constData(),O_DIRECTORY|O_RDONLY|O_CLOEXEC|O_NOFOLLOW));
    if(current->n<0)throw Error("Cannot open kernel root.");
    for(const auto& part:full.mid(base.size()).split('/',Qt::SkipEmptyParts)) {
        const int next=::openat(current->n,QFile::encodeName(part).constData(),O_DIRECTORY|O_RDONLY|O_CLOEXEC|O_NOFOLLOW);
        if(next<0)throw Error("Cannot open kernel directory.");
        current=std::make_unique<Fd>(next);
    }
    return current;
}
QByteArray read(const QString& root,const QString& relative,int limit=65536) {
    const int slash=relative.lastIndexOf('/');
    auto parent=directory(root,slash<0?QString():relative.left(slash));
    return readAt(parent->n,relative.mid(slash+1),limit);
}
QString value(const QString& root,const QString& path){return QString::fromUtf8(read(root,path)).trimmed();}
QStringList entries(int dir,Report& report) {
    Fd copy(::openat(dir,".",O_RDONLY|O_DIRECTORY|O_CLOEXEC));
    if(copy.n<0)throw Error("Cannot enumerate kernel directory.");
    DIR* stream=::fdopendir(copy.n);if(!stream)throw Error("Cannot enumerate kernel directory.");copy.n=-1;
    QStringList names;int count=0;errno=0;
    while(auto* e=::readdir(stream)) {
        if(!std::strcmp(e->d_name,".")||!std::strcmp(e->d_name,".."))continue;
        if(++count>MaxEntries){note(report,"Directory enumeration limit reached; observation is incomplete.");break;}
        const auto name=QFile::decodeName(e->d_name);
        if(QFile::encodeName(name)!=QByteArray(e->d_name)){note(report,"An undecodable filename was omitted.");errno=0;continue;}
        names.append(name);errno=0;
    }
    const int error=errno;::closedir(stream);if(error)note(report,"Directory changed or could not be fully enumerated.");
    std::sort(names.begin(),names.end());return names;
}
QStringList entries(const QString& root,const QString& path,Report& report){auto d=directory(root,path);return entries(d->n,report);}
QString optional(const QString& root,const QString& path){try{return value(root,path);}catch(const Error&){return {};}}
QString inputText(QString s){for(auto& c:s)if((c.category()==QChar::Other_Control&&c!='\n'&&c!='\t')||c.category()==QChar::Other_Format)c=QChar(' ');return s;}
QJsonObject cpu(const Roots& roots,Report& report,QElapsedTimer& timer,const std::atomic_bool* cancel) {
    const auto text=QString::fromUtf8(read(roots.proc,"cpuinfo",1024*1024));
    QJsonObject summary;QSet<QString> processors;
    const QStringList fields={"vendor_id","model name","cpu family","model","stepping","microcode","cpu MHz","cache size","flags","Features","CPU architecture","CPU implementer"};
    for(const auto& line:text.split('\n')){check(cancel,timer);const auto colon=line.indexOf(':');if(colon<0)continue;
        const auto k=line.left(colon).trimmed(),v=line.mid(colon+1).trimmed();
        if(k=="processor"){number(v);if(processors.contains(v))throw Error("Duplicate CPU processor record.");processors.insert(v);}
        if(fields.contains(k)&&!summary.contains(k)){if(v.size()>4096)note(report,"A CPU display field exceeded its length limit and was shortened.");summary.insert(k,clean(v));}}
    if(processors.isEmpty())throw Error("CPU information has no processor records.");
    summary.insert("logical_processors",processors.size());
    struct utsname machine{};if(!::uname(&machine))summary.insert("architecture",QString::fromLocal8Bit(machine.machine));
    for(const auto& field:QStringList{"online","present","possible"}){const auto s=optional(roots.sys,"devices/system/cpu/"+field);if(!s.isEmpty())summary.insert(field,clean(s));}
    QJsonArray topology;int count=0;
    try {for(const auto& name:entries(roots.sys,"devices/system/cpu",report)){
        check(cancel,timer);
        if(!QRegularExpression("^cpu[0-9]+$").match(name).hasMatch())continue;
        if(++count>MaxProcesses){note(report,"CPU topology limit reached.");break;}
        const auto base="devices/system/cpu/"+name+"/topology/";
        const auto core=optional(roots.sys,base+"core_id"),package=optional(roots.sys,base+"physical_package_id");
        if(!core.isEmpty()&&!package.isEmpty()&&syspulse::metrics::unsignedNumber(core)&&syspulse::metrics::unsignedNumber(package))topology.append(QJsonObject{{"cpu",name},{"core",core},{"package",package}});
        else note(report,"Some CPU topology fields are unavailable or unknown.");
    }}catch(const Error& e){if(e.code==124||e.code==130)throw;note(report,"CPU topology is unavailable; CPU information remains available.");}
    QSet<QString> packages,cores;
    for(const auto& item:topology){const auto row=item.toObject();packages.insert(row["package"].toString());cores.insert(row["package"].toString()+":"+row["core"].toString());}
    if(!topology.isEmpty()){summary.insert("reported_packages",packages.size());summary.insert("reported_cores",cores.size());}
    summary.insert("frequency_scope","CPU MHz/cache/flags describe the first CPU record when present; topology covers enumerated CPUs.");
    summary.insert("topology",topology);return summary;
}
QJsonObject swaps(const Roots& roots){
    const auto lines=QString::fromUtf8(read(roots.proc,"swaps")).split('\n',Qt::SkipEmptyParts);
    if(lines.isEmpty()||lines.first().simplified().split(' ')!=QStringList{"Filename","Type","Size","Used","Priority"})throw Error("Invalid swap table header.");
    QJsonArray rows;QSet<QString> paths;
    for(const auto& line:lines.mid(1)){const auto f=line.simplified().split(' ');if(f.size()!=5)throw Error("Invalid swap table row.");
        const auto size=number(f[2]),used=number(f[3]);bool ok=false;const int priority=f[4].toInt(&ok);
        if(!ok||paths.contains(f[0])||!QStringList{"file","partition"}.contains(f[1])||used>size||size>std::numeric_limits<quint64>::max()/1024)throw Error("Invalid swap counters.");
        paths.insert(f[0]);rows.append(QJsonObject{{"path",clean(f[0])},{"type",clean(f[1])},{"size_bytes",decimal(size*1024)},{"used_bytes",decimal(used*1024)},{"priority",priority}});}
    return {{"devices",rows},{"path_encoding","Kernel whitespace escapes are retained."}};
}
QString activeMode(const QString& modes){
    const auto matches=QRegularExpression("\\[([^\\]\\s]+)\\]").globalMatch(modes);auto it=matches;
    if(!it.hasNext())throw Error("Kernel mode has no active selection.");
    const auto found=it.next().captured(1);
    if(it.hasNext())throw Error("Kernel mode has multiple active selections.");
    return found;
}
QJsonObject queue(const Roots& roots,Report& report,QElapsedTimer& timer,const std::atomic_bool* cancel){
    QJsonArray rows;int count=0;
    for(const auto& name:entries(roots.sys,"class/block",report)){
        check(cancel,timer);if(!QRegularExpression("^[A-Za-z0-9_.!+-]+$").match(name).hasMatch())continue;
        const auto base="class/block/"+name+"/";
        if(!optional(roots.sys,base+"partition").isEmpty())continue;
        if(++count>MaxDevices){note(report,"Block device limit reached.");break;}
        try {QJsonObject row{{"device",name},{"sectors_512",decimal(number(value(roots.sys,base+"size")))}};
            for(const auto& key:QStringList{"rotational","read_ahead_kb","logical_block_size","physical_block_size"}) {
                const auto v=optional(roots.sys,base+"queue/"+key);
                if(v.isEmpty()){note(report,"Some block queue fields are unavailable.");continue;}const auto n=number(v);if(key=="rotational"&&n>1)throw Error("Invalid rotational flag.");row.insert(key,decimal(n));}
            const auto sched=optional(roots.sys,base+"queue/scheduler");if(!sched.isEmpty()){row.insert("scheduler_modes",clean(sched));row.insert("active_scheduler",activeMode(sched));}
            else note(report,"Some device scheduler interfaces are unavailable.");
            const auto device=QFileInfo(roots.sys+"/"+base+"device").canonicalFilePath();
            QString transport="unclassified";
            if(device.contains("/usb"))transport="usb";else if(name.startsWith("nvme"))transport="nvme";else if(device.contains("/ata"))transport="ata";else if(name.startsWith("vd"))transport="virtio";
            row.insert("transport_hint",transport);rows.append(row);
        }catch(const Error&){note(report,"A block device disappeared or its queue is inaccessible.");}}
    return {{"devices",rows},{"scope","Whole devices; transport is a sysfs/name hint. No devices are opened or reconfigured."}};
}
void pause(int ms,const std::atomic_bool* cancel,QElapsedTimer& timer){QElapsedTimer elapsed;elapsed.start();while(elapsed.elapsed()<ms){check(cancel,timer);const auto remaining=ms-elapsed.elapsed();if(remaining<=0)break;QThread::msleep(static_cast<unsigned long>(qMin<qint64>(20,remaining)));}}
QMap<QString,syspulse::metrics::DiskCounters> diskSnapshot(const Roots& roots,Report& report,QElapsedTimer& timer,const std::atomic_bool* cancel){
    int rejected=0;
    auto counters=syspulse::metrics::parseDisks(QString::fromUtf8(read(roots.proc,"diskstats",1024*1024)),&rejected);
    if(rejected)note(report,"Malformed or duplicate disk counter rows were omitted; the observation is incomplete.");
    if(counters.isEmpty())throw Error("No valid disk counter rows are available.",rejected?4:3);
    if(counters.size()>MaxDevices){note(report,"Disk counter limit reached; observation is incomplete.");while(counters.size()>MaxDevices)counters.erase(std::prev(counters.end()));}
    for(auto it=counters.begin();it!=counters.end();++it){
        check(cancel,timer);
        const auto base="class/block/"+it.key()+"/";
        auto generation=optional(roots.sys,base+"diskseq");
        if(generation.isEmpty()&&!optional(roots.sys,base+"partition").isEmpty())generation=optional(roots.sys,base+"../diskseq");
        if(!generation.isEmpty()){
            const auto n=syspulse::metrics::unsignedNumber(generation);
            if(n&&*n>0)it->generation=decimal(*n);
            else {it->generation="invalid";note(report,"A device generation value is invalid; affected rates are omitted.");}
        }
    }
    return counters;
}
QJsonObject diskIo(const Roots& roots,Report& report,int sampleMs,QElapsedTimer& timer,const std::atomic_bool* cancel){
    const auto before=diskSnapshot(roots,report,timer,cancel);
    QElapsedTimer sample;sample.start();pause(sampleMs,cancel,timer);
    const auto after=diskSnapshot(roots,report,timer,cancel);
    const double seconds=sample.nsecsElapsed()/1e9;QJsonArray rows;int unknownGeneration=0;
    for(auto it=after.begin();it!=after.end();++it){
        check(cancel,timer);
        if(!before.contains(it.key())){note(report,"A disk appeared during sampling; its baseline is unavailable.");continue;}
        const auto a=before.value(it.key()),b=it.value();
        if(!syspulse::metrics::sameDisk(a,b)||a.generation=="invalid") {note(report,"A device identity or generation changed; affected rates are omitted.");continue;}
        const auto rd=syspulse::metrics::rate(a.readSectors,b.readSectors,seconds),wr=syspulse::metrics::rate(a.writeSectors,b.writeSectors,seconds);
        const auto ro=syspulse::metrics::rate(a.readOperations,b.readOperations,seconds),wo=syspulse::metrics::rate(a.writeOperations,b.writeOperations,seconds),busy=syspulse::metrics::rate(a.busyMs,b.busyMs,seconds);
        if(!rd||!wr||!ro||!wo||!busy){note(report,"Disk counters reset during sampling; affected rates are omitted.");continue;}
        if(b.generation.isEmpty())++unknownGeneration;
        rows.append(QJsonObject{{"device",it.key()},{"major",decimal(b.major)},{"minor",decimal(b.minor)},{"generation",b.generation},
            {"read_bytes_per_second",*rd*512},{"write_bytes_per_second",*wr*512},{"reads_per_second",*ro},{"writes_per_second",*wo},
            {"busy_percent",qMin(100.0,*busy/10.0)},{"read_sectors_512",decimal(b.readSectors)},{"write_sectors_512",decimal(b.writeSectors)}});
    }
    for(auto it=before.begin();it!=before.end();++it)if(!after.contains(it.key()))note(report,"A disk disappeared during sampling.");
    return {{"sample_seconds",seconds},{"devices",rows},{"devices_without_generation",unknownGeneration},
        {"identity_scope","Major/minor identity and diskseq when supported. Same-number reuse cannot be excluded without diskseq."},
        {"scope","Per-device rows include partitions and stacked devices; never sum overlapping rows. Counters are not a drive health test."}};
}
struct Process {QString pid,start,name;std::unique_ptr<Fd> dir;quint64 read=0,write=0; qint64 baselineNs=0;};
QString identity(int fd,QString* name=nullptr){const auto text=QString::fromUtf8(readAt(fd,"stat",16384));const auto close=text.lastIndexOf(')');const auto open=text.indexOf('(');
    if(open<0||close<=open)throw Error("Invalid process identity.");
    const auto f=text.mid(close+1).simplified().split(' ');if(f.size()<20)throw Error("Incomplete process identity.");
    if(name)*name=clean(text.mid(open+1,close-open-1));
    return decimal(number(f[19]));}
void processCounters(Process& p){QMap<QString,quint64> data;
    for(const auto& line:QString::fromUtf8(readAt(p.dir->n,"io",16384)).split('\n')){const int c=line.indexOf(':');if(c>0&&(line.left(c)=="read_bytes"||line.left(c)=="write_bytes")){if(data.contains(line.left(c)))throw Error("Duplicate process I/O counter.");data.insert(line.left(c),number(line.mid(c+1).trimmed()));}}
    if(!data.contains("read_bytes")||!data.contains("write_bytes"))throw Error("Incomplete process I/O counters.");
    p.read=data["read_bytes"];p.write=data["write_bytes"];}
QJsonObject processIo(const Roots& roots,Report& report,int sampleMs,QElapsedTimer& timer,const std::atomic_bool* cancel){
    std::vector<Process> processes;int seen=0,denied=0;auto proc=directory(roots.proc);
    struct rlimit limit{};size_t budget=MaxProcesses;
    if(!::getrlimit(RLIMIT_NOFILE,&limit)&&limit.rlim_cur!=RLIM_INFINITY)budget=qMin<size_t>(MaxProcesses,qMax<rlim_t>(1,limit.rlim_cur>24?(limit.rlim_cur-16)/2:4));
    for(const auto& pid:entries(proc->n,report)) {check(cancel,timer);if(!QRegularExpression("^[1-9][0-9]*$").match(pid).hasMatch())continue;
        if(++seen>MaxProcesses){note(report,"Process scan limit reached; observation is incomplete.");break;}
        if(processes.size()>=budget){note(report,"Process sampling reached its open-descriptor budget; observation is incomplete.");break;}
        try {Process p;p.pid=pid;p.dir=directory(roots.proc,pid);p.start=identity(p.dir->n,&p.name);processCounters(p);p.baselineNs=timer.nsecsElapsed();processes.push_back(std::move(p));}catch(const Error&){++denied;}}
    QElapsedTimer sample;sample.start();pause(sampleMs,cancel,timer);QJsonArray rows;int changed=0;
    for(auto& p:processes){check(cancel,timer);try{
        const auto beforeR=p.read,beforeW=p.write;processCounters(p);const auto start=identity(p.dir->n);
        if(start!=p.start||p.read<beforeR||p.write<beforeW){++changed;continue;}
        const double seconds=(timer.nsecsElapsed()-p.baselineNs)/1e9;
        rows.append(QJsonObject{{"pid",p.pid},{"start_ticks",p.start},{"name",p.name},{"read_bytes",decimal(p.read)},{"write_bytes",decimal(p.write)},
            {"read_bytes_per_second",double(p.read-beforeR)/seconds},{"write_bytes_per_second",double(p.write-beforeW)/seconds},{"sample_seconds",seconds}});
    }catch(const Error&){++changed;}}
    if(denied)note(report,"Some processes are inaccessible or exited before a baseline was read.");
    if(changed)note(report,"Some processes exited, changed identity or reset counters; affected rates are omitted.");
    return {{"processes",rows},{"scanned_processes",qMin(seen,MaxProcesses)},{"descriptor_budget",int(budget)},{"inaccessible_or_exited",denied},{"changed_or_exited",changed},{"scope","Visible processes only. Per-process intervals begin after the baseline scan; counters measure storage I/O, not all read/write syscalls."}};
}
QJsonObject deleted(const Roots& roots,Report& report,QElapsedTimer& timer,const std::atomic_bool* cancel){
    QJsonArray rows;QSet<QString> inodes;int pids=0,references=0,denied=0;quint64 logical=0;
    for(const auto& pid:entries(roots.proc,{},report)){
        check(cancel,timer);if(!QRegularExpression("^[1-9][0-9]*$").match(pid).hasMatch())continue;
        if(++pids>MaxProcesses){note(report,"Process scan limit reached; observation is incomplete.");break;}
        try {
            auto p=directory(roots.proc,pid);const auto start=identity(p->n);QJsonArray pending;
            for(const auto& kind:QStringList{"fd","map_files"}) {
                Fd links(::openat(p->n,kind.toLatin1().constData(),O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW));
                if(links.n<0){++denied;continue;}
                for(const auto& entry:entries(links.n,report)){
                    check(cancel,timer);
                    const auto pattern=kind=="fd"?"^[0-9]+$":"^[0-9a-f]+-[0-9a-f]+$";
                    if(!QRegularExpression(pattern).match(entry).hasMatch())continue;
                    if(++references>MaxFds){note(report,"Open-reference scan limit reached; observation is incomplete.");break;}
                    struct stat st{};const auto encoded=entry.toLocal8Bit();
                    if(::fstatat(links.n,encoded.constData(),&st,0)){++denied;continue;}
                    if(!S_ISREG(st.st_mode)||st.st_nlink!=0||st.st_size<0)continue;
                    // Stat follows only the kernel's reference; no target is opened.
                    // Recheck identity after the name observation to detect reuse.
                    char target[4097];const auto n=::readlinkat(links.n,encoded.constData(),target,sizeof target-1);
                    struct stat again{};
                    if(n<0||n>=4096||::fstatat(links.n,encoded.constData(),&again,0)||!S_ISREG(again.st_mode)||again.st_ino!=st.st_ino||again.st_dev!=st.st_dev||again.st_nlink!=0){note(report,"An open reference changed during observation.");continue;}
                    if(rows.size()+pending.size()>=128){note(report,"Deleted-file result limit reached; observation is incomplete.");break;}
                    const auto key=decimal(st.st_dev)+":"+decimal(st.st_ino);
                    QJsonObject row{{"pid",pid},{"start_ticks",start},{"reference",kind},{kind=="fd"?"fd":"mapping",entry},
                        {"path",clean(QString::fromLocal8Bit(target,int(n)),512)},{"path_truncated",QString::fromLocal8Bit(target,int(n)).size()>512},
                        {"inode_key",key},{"logical_bytes",decimal(st.st_size)}};
                    pending.append(row);
                }
                if(references>MaxFds||rows.size()+pending.size()>=128){if(rows.size()+pending.size()>=128)note(report,"Deleted-file result limit reached; observation is incomplete.");break;}
            }
            if(identity(p->n)!=start){note(report,"A process changed identity during open-reference inspection.");continue;}
            for(const auto& item:pending){
                const auto obj=item.toObject();const auto key=obj.value("inode_key").toString();
                if(!inodes.contains(key)){const auto size=number(obj.value("logical_bytes").toString());if(logical>std::numeric_limits<quint64>::max()-size)throw Error("Deleted-file estimate overflow.",4,true);logical+=size;inodes.insert(key);}
                rows.append(obj);
            }
        }catch(const Error& e){if(e.code==124||e.code==130||e.fatal)throw;++denied;}
        if(references>MaxFds||rows.size()>=128){if(rows.size()>=128)note(report,"Deleted-file result limit reached; observation is incomplete.");break;}
    }
    if(denied)note(report,"Some descriptors or mappings are inaccessible or disappeared; this is not a system-wide inventory.");
    return {{"files",rows},{"unique_inodes",inodes.size()},{"unique_logical_bytes",decimal(logical)},{"inaccessible_or_exited",denied},
        {"scope","Visible unlinked regular files referenced by descriptors or mappings; logical size is not allocated or reclaimable disk space. No references are closed and no signals are sent."}};
}
QJsonObject usb(const Roots& roots,Report& report,QElapsedTimer& timer,const std::atomic_bool* cancel){
    QJsonArray rows,interfaces;int count=0;
    for(const auto& name:entries(roots.sys,"bus/usb/devices",report)){check(cancel,timer);
        if(QRegularExpression("^[0-9]+-[0-9]+(\\.[0-9]+)*:[0-9]+\\.[0-9]+$").match(name).hasMatch()) {
            if(++count>MaxDevices){note(report,"USB device/interface limit reached.");break;}
            try {
                const auto base="bus/usb/devices/"+name+"/";QJsonObject row{{"topology",name},{"device_topology",name.section(':',0,0)}};
                for(const auto& field:QStringList{"bInterfaceNumber","bInterfaceClass","bInterfaceSubClass","bInterfaceProtocol"}){
                    const auto v=value(roots.sys,base+field);if(!QRegularExpression("^[0-9a-fA-F]{2}$").match(v).hasMatch())throw Error("Invalid USB interface attribute.");row.insert(field,v);
                }
                const auto driver=QFileInfo(roots.sys+"/"+base+"driver").canonicalFilePath(),root=QFileInfo(roots.sys).canonicalFilePath();
                if(!driver.isEmpty()&&driver.startsWith(root+"/bus/usb/drivers/"))row.insert("driver",QFileInfo(driver).fileName());
                else row.insert("driver","unbound or unavailable");
                interfaces.append(row);
            }catch(const Error&){note(report,"A USB interface disappeared or its attributes are inaccessible.");}
            continue;
        }
        if(!QRegularExpression("^(usb[0-9]+|[0-9]+-[0-9]+(\\.[0-9]+)*)$").match(name).hasMatch())continue;
        if(++count>MaxDevices){note(report,"USB device limit reached.");break;}
        try {const auto base="bus/usb/devices/"+name+"/";QJsonObject row{{"topology",name}};
            for(const auto& f:QStringList{"busnum","devnum","bDeviceClass","speed","maxchild","bcdUSB"}){
                const auto v=value(roots.sys,base+f);
                if(f=="bDeviceClass"||f=="bcdUSB") {if(!QRegularExpression(f=="bDeviceClass"?"^[0-9A-Fa-f]{2}$":"^[0-9A-Fa-f]{4}$").match(v).hasMatch())throw Error("Invalid USB hexadecimal attribute.");}
                else if(f=="speed"){bool ok=false;const auto n=v.toDouble(&ok);if(!ok||!std::isfinite(n)||n<0)throw Error("Invalid USB link speed.");}
                else number(v);
                row.insert(f,clean(v));
            }
            rows.append(row);
        }catch(const Error&){note(report,"A USB device disappeared or its attributes are inaccessible.");}}
    return {{"devices",rows},{"interfaces",interfaces},{"scope","Negotiated link speed in Mbit/s; not measured throughput. Serial numbers and product strings are not read."}};
}
}
QStringList ids(){return {"cpu-details","swap-details","vm-tuning","memory-pressure","io-pressure","hugepage-status","mglru-status","disk-queue","disk-io","process-io","deleted-open-files","usb-topology","brave-policy-files","input-kernel","keyboard-boot"};}
bool supports(const QString& id){return ids().contains(id);}
QJsonObject Report::json()const{return {{"schema",1},{"backend","native-c++"},{"id",id},{"state",state},{"code",code},{"data",data},{"notes",QJsonArray::fromStringList(notes)},{"counter_encoding","Unsigned cumulative counters are decimal strings."}};}
QJsonObject parsePressure(const QByteArray& bytes){
    QJsonObject result;
    for(const auto& line:QString::fromUtf8(bytes).split('\n',Qt::SkipEmptyParts)){
        const auto f=line.simplified().split(' ');if(f.size()!=5||(f[0]!="some"&&f[0]!="full")||result.contains(f[0]))throw Error("Invalid pressure row.");
        QJsonObject row;
        for(int i=1;i<f.size();++i){const int equal=f[i].indexOf('=');const auto k=f[i].left(equal),v=f[i].mid(equal+1);if(equal<1||row.contains(k))throw Error("Invalid pressure field.");
            if(k=="total")row.insert("total",decimal(number(v)));else if(QStringList{"avg10","avg60","avg300"}.contains(k)){bool ok=false;const double n=v.toDouble(&ok);if(!ok||!std::isfinite(n)||n<0||n>100)throw Error("Invalid pressure percentage.");row.insert(k,n);}else throw Error("Unknown pressure field.");}
        if(row.size()!=4||!row.contains("total")||!row.contains("avg10")||!row.contains("avg60")||!row.contains("avg300"))throw Error("Incomplete pressure fields.");
        result.insert(f[0],row);
    }
    if(!result.contains("some")||!result.contains("full"))throw Error("Incomplete pressure observation.");
    return result;
}
Report inspect(const QString& id,const Roots& roots,int sampleMs,const std::atomic_bool* cancel){
    Report report;report.id=id;QElapsedTimer timer;timer.start();
    try {if(!supports(id))throw Error("Unknown native diagnostic ID.");if(sampleMs<10||sampleMs>3000)throw Error("Sampling interval outside supported bounds.");check(cancel,timer);
        if(id=="cpu-details")report.data=cpu(roots,report,timer,cancel);
        else if(id=="swap-details")report.data=swaps(roots);
        else if(id=="vm-tuning"){
            for(const auto& key:QStringList{"swappiness","page-cluster","vfs_cache_pressure","dirty_ratio","dirty_background_ratio","dirty_bytes","dirty_background_bytes"})try{report.data.insert("vm."+key,decimal(number(value(roots.proc,"sys/vm/"+key))));}catch(const Error&){note(report,"Some VM tuning fields are unavailable or invalid.");}
            if(report.data.isEmpty())throw Error("VM tuning interfaces are unavailable.",3);
        }else if(id=="memory-pressure"||id=="io-pressure")report.data=parsePressure(read(roots.proc,id=="memory-pressure"?"pressure/memory":"pressure/io"));
        else if(id=="hugepage-status"){
            for(const auto& key:QStringList{"enabled","defrag"})try{const auto s=value(roots.sys,"kernel/mm/transparent_hugepage/"+key);report.data.insert(key,QJsonObject{{"active",activeMode(s)},{"modes",clean(s)}});}catch(const Error&){note(report,"Some huge-page modes are unavailable or invalid.");}
            if(report.data.isEmpty())throw Error("Huge-page mode interfaces are unavailable.",3);
        }else if(id=="mglru-status"){const auto s=value(roots.sys,"kernel/mm/lru_gen/enabled");bool ok=false;s.toULongLong(&ok,0);if(!ok||!QRegularExpression("^(0[xX][0-9a-fA-F]+|[0-9]+)$").match(s).hasMatch())throw Error("Invalid MGLRU bit mask.");report.data.insert("enabled_mask",s);}
        else if(id=="disk-queue")report.data=queue(roots,report,timer,cancel);
        else if(id=="disk-io")report.data=diskIo(roots,report,sampleMs,timer,cancel);
        else if(id=="process-io")report.data=processIo(roots,report,sampleMs,timer,cancel);
        else if(id=="deleted-open-files")report.data=deleted(roots,report,timer,cancel);
        else if(id=="usb-topology")report.data=usb(roots,report,timer,cancel);
        else if(id=="brave-policy-files"){
            auto d=directory(roots.etc,"brave/policies/managed");QJsonArray files;
            for(const auto& name:entries(d->n,report)){check(cancel,timer);if(!name.endsWith(".json"))continue;struct stat st{};if(::fstatat(d->n,QFile::encodeName(name).constData(),&st,AT_SYMLINK_NOFOLLOW)){note(report,"A policy filename disappeared or could not be inspected.");continue;}if(S_ISREG(st.st_mode)){if(files.size()>=128){note(report,"Policy filename result limit reached.");break;}files.append(clean(name));}}
            report.data={{"filenames",files},{"scope","Filenames only; contents and browser profiles are not read. Presence does not establish valid or applied policy."}};
        }else if(id=="input-kernel")report.data={{"devices",inputText(QString::fromUtf8(read(roots.proc,"bus/input/devices",65536)))}};
        else if(id=="keyboard-boot")report.data={{"parameters",clean(value(roots.proc,"cmdline"),65536)}};
        check(cancel,timer);
    }catch(const Error& e){report.code=e.code;report.state=e.code==130?"cancelled":e.code==124?"timed-out":e.code==3?"unavailable":"error";if(report.notes.size()<32)report.notes.append(QString::fromUtf8(e.what()));}
    catch(const std::exception&){report.code=4;report.state="error";report.notes.append("Native diagnostic failed.");}
    return report;
}
}
