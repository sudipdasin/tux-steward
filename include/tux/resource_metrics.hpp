// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "syspulse/metrics.hpp"
namespace tux {
using CpuTicks = syspulse::metrics::CpuTicks;
inline QMap<QString,CpuTicks> cpuTicks(const QString& text) { return syspulse::metrics::parseCpu(text); }
inline std::optional<double> cpuUsage(CpuTicks before,CpuTicks now) { return syspulse::metrics::cpuPercent(before,now); }
inline std::optional<double> counterRate(quint64 before,quint64 now,double seconds) { return syspulse::metrics::rate(before,now,seconds); }
struct IoCounters {
    quint64 read=0,write=0,busyMs=0;
    quint64 major=0,minor=0,ifindex=0;
    QString generation;
};
inline bool sameDisk(const IoCounters& before,const IoCounters& after) {
    return before.major==after.major && before.minor==after.minor &&
        before.generation==after.generation && after.generation!="invalid";
}
inline bool sameNetwork(const IoCounters& before,const IoCounters& after) {
    return before.ifindex && before.ifindex==after.ifindex;
}
inline QMap<QString,IoCounters> diskCounters(const QString& text,int* rejected=nullptr) {
    QMap<QString,IoCounters> out;
    const auto parsed=syspulse::metrics::parseDisks(text,rejected);
    for(auto it=parsed.cbegin();it!=parsed.cend();++it)
        out.insert(it.key(),{it->readSectors,it->writeSectors,it->busyMs,it->major,it->minor,0,it->generation});
    return out;
}
inline QMap<QString,IoCounters> networkCounters(const QString& text,int* rejected=nullptr) {
    QMap<QString,IoCounters> out;
    const auto parsed=syspulse::metrics::parseNetwork(text,rejected);
    for(auto it=parsed.cbegin();it!=parsed.cend();++it)out.insert(it.key(),{it->received,it->transmitted,0,0,0,0,{}});
    return out;
}
inline QMap<QString,quint64> memoryCounters(const QString& text) { return syspulse::metrics::memoryFields(text); }
}
