// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cmath>
#include <limits>
#include <optional>

namespace syspulse::metrics {

struct CpuTicks { quint64 total = 0, idle = 0; };
struct DiskCounters {
    quint64 readSectors = 0, writeSectors = 0, busyMs = 0;
    quint64 readOperations = 0, writeOperations = 0;
    quint64 major = 0, minor = 0;
    QString generation;
};
struct NetworkCounters { quint64 received = 0, transmitted = 0, ifindex = 0; };
struct Memory {
    quint64 totalKiB = 0, availableKiB = 0, cachedKiB = 0, buffersKiB = 0;
    quint64 reclaimableKiB = 0, swapTotalKiB = 0, swapUsedKiB = 0;
    bool swapKnown = false;
    quint64 usedKiB() const { return totalKiB - availableKiB; }
};

inline std::optional<quint64> unsignedNumber(const QString& text)
{
    if (text.isEmpty()) return {};
    for (const auto character : text)
        if (character < QLatin1Char('0') || character > QLatin1Char('9')) return {};
    bool ok = false;
    const auto value = text.toULongLong(&ok);
    return ok ? std::optional<quint64>(value) : std::nullopt;
}

inline bool isCpuId(const QString& id)
{
    if (id == QStringLiteral("cpu")) return true;
    return id.startsWith(QStringLiteral("cpu")) && unsignedNumber(id.mid(3)).has_value();
}

inline QMap<QString, CpuTicks> parseCpu(const QString& text)
{
    QMap<QString, CpuTicks> result;
    QSet<QString> seen;
    for (const auto& line : text.split(QLatin1Char('\n'))) {
        const auto fields = line.simplified().split(QLatin1Char(' '));
        if (!isCpuId(fields[0])) continue;
        if (seen.contains(fields[0])) { result.remove(fields[0]); continue; }
        seen.insert(fields[0]);
        if (fields.size() < 5 || fields.size() > 11) continue;
        CpuTicks ticks;
        bool valid = true;
        // Linux includes guest/guest_nice in user/nice already. Count only
        // user, nice, system, idle, iowait, irq, softirq, steal.
        for (int i = 1; i < qMin(9, fields.size()); ++i) {
            const auto value = unsignedNumber(fields[i]);
            if (!value || ticks.total > std::numeric_limits<quint64>::max() - *value) {
                valid = false;
                break;
            }
            ticks.total += *value;
            if (i == 4 || i == 5) ticks.idle += *value;
        }
        for (int i = 9; valid && i < fields.size(); ++i)
            if (!unsignedNumber(fields[i])) valid = false;
        if (valid) result.insert(fields[0], ticks);
    }
    return result;
}

inline std::optional<double> cpuPercent(CpuTicks before, CpuTicks after)
{
    if (before.idle > before.total || after.idle > after.total ||
        after.total <= before.total || after.idle < before.idle) return {};
    const auto elapsed = after.total - before.total;
    const auto idle = after.idle - before.idle;
    if (idle > elapsed) return {};
    return 100.0 * static_cast<double>(elapsed - idle) / static_cast<double>(elapsed);
}

inline std::optional<double> rate(quint64 before, quint64 after, double seconds)
{
    if (!(seconds > 0.0) || !std::isfinite(seconds) || after < before) return {};
    const auto value = static_cast<double>(after - before) / seconds;
    return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
}

inline bool sameDisk(const DiskCounters& before, const DiskCounters& after)
{
    return before.major == after.major && before.minor == after.minor &&
        before.generation == after.generation && after.generation != QStringLiteral("invalid");
}
inline bool sameNetwork(const NetworkCounters& before, const NetworkCounters& after)
{
    return before.ifindex && before.ifindex == after.ifindex;
}
inline bool deviceName(const QString& name)
{
    if (name.isEmpty() || name.size() > 255) return false;
    for (const auto c : name) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || QStringLiteral("_-.!+").contains(c))) return false;
    return true;
}
inline QMap<QString, DiskCounters> parseDisks(const QString& text, int* rejectedRows = nullptr)
{
    struct Row { QString name, number; DiskCounters counters; };
    QVector<Row> rows;
    QMap<QString, int> names, numbers;
    int rejected = 0;
    for (const auto& line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const auto fields = line.simplified().split(QLatin1Char(' '));
        bool valid = fields.size() >= 14 && fields.size() <= 64 && deviceName(fields.value(2));
        for (int i = 0; valid && i < fields.size(); ++i)
            if (i != 2 && !unsignedNumber(fields[i])) valid = false;
        if (!valid) { ++rejected; continue; }
        const auto major = *unsignedNumber(fields[0]), minor = *unsignedNumber(fields[1]);
        const auto number = QString::number(major) + ':' + QString::number(minor);
        rows.append({fields[2], number, {*unsignedNumber(fields[5]), *unsignedNumber(fields[9]),
            *unsignedNumber(fields[12]), *unsignedNumber(fields[3]), *unsignedNumber(fields[7]), major, minor, {}}});
        ++names[fields[2]]; ++numbers[number];
    }
    QMap<QString, DiskCounters> result;
    for (const auto& row : rows) {
        if (names.value(row.name) != 1 || numbers.value(row.number) != 1) { ++rejected; continue; }
        result.insert(row.name, row.counters);
    }
    if (rejectedRows) *rejectedRows = rejected;
    return result;
}

inline bool interfaceName(const QString& name)
{
    if (name.isEmpty() || name == "." || name == ".." || name.toUtf8().size() > 15) return false;
    for (const auto c : name)
        if (c == '/' || c == ':' || c.isSpace() || c.category() == QChar::Other_Control || c.category() == QChar::Other_Format) return false;
    return true;
}

inline QMap<QString, NetworkCounters> parseNetwork(const QString& text, int* rejectedRows = nullptr)
{
    QMap<QString, NetworkCounters> result;
    QSet<QString> seen;
    int rejected = 0;
    for (const auto& line : text.split(QLatin1Char('\n'))) {
        const auto colon = line.indexOf(QLatin1Char(':'));
        if (colon < 0) continue;
        const auto name = line.left(colon).trimmed();
        const auto fields = line.mid(colon + 1).simplified().split(QLatin1Char(' '));
        if (seen.contains(name)) { if (result.remove(name)) ++rejected; ++rejected; continue; }
        seen.insert(name);
        bool valid = interfaceName(name) && fields.size() == 16;
        for (const auto& field : fields) if (!unsignedNumber(field)) valid = false;
        if (valid) result.insert(name, {*unsignedNumber(fields[0]), *unsignedNumber(fields[8]), 0});
        else ++rejected;
    }
    if (rejectedRows) *rejectedRows = rejected;
    return result;
}

inline QMap<QString, quint64> memoryFields(const QString& text)
{
    QMap<QString, quint64> fields;
    QSet<QString> seen;
    for (const auto& line : text.split(QLatin1Char('\n'))) {
        const auto values = line.simplified().split(QLatin1Char(' '));
        if (!values[0].endsWith(QLatin1Char(':'))) continue;
        const auto name = values[0].chopped(1);
        if (seen.contains(name)) { fields.remove(name); continue; }
        seen.insert(name);
        if (values.size() != 3 || values[2] != QStringLiteral("kB")) continue;
        const auto value = unsignedNumber(values[1]);
        if (value) fields.insert(name, *value);
    }
    return fields;
}

inline std::optional<Memory> parseMemory(const QString& text)
{
    const auto fields = memoryFields(text);
    if (!fields.contains(QStringLiteral("MemTotal")) || !fields.contains(QStringLiteral("MemAvailable"))) return {};
    Memory memory;
    memory.totalKiB = fields.value(QStringLiteral("MemTotal"));
    memory.availableKiB = fields.value(QStringLiteral("MemAvailable"));
    if (!memory.totalKiB || memory.availableKiB > memory.totalKiB) return {};
    memory.cachedKiB = fields.value(QStringLiteral("Cached"));
    memory.buffersKiB = fields.value(QStringLiteral("Buffers"));
    memory.reclaimableKiB = fields.value(QStringLiteral("SReclaimable"));
    if (fields.contains(QStringLiteral("SwapTotal"))) {
        memory.swapTotalKiB = fields.value(QStringLiteral("SwapTotal"));
        memory.swapKnown = memory.swapTotalKiB == 0 || fields.contains(QStringLiteral("SwapFree"));
        const auto free = fields.value(QStringLiteral("SwapFree"));
        if (free > memory.swapTotalKiB) memory.swapKnown = false;
        if (memory.swapKnown) memory.swapUsedKiB = memory.swapTotalKiB - free;
    }
    return memory;
}

// /proc/diskstats sectors are always 512 bytes, independent of a drive's
// reported physical or logical sector size. Only aggregate a non-overlapping
// set of devices selected by the caller; never add both a disk and its partition.
inline double sectorsPerSecondToMiB(double value) { return value / 2048.0; }
inline double bytesPerSecondToKiB(double value) { return value / 1024.0; }

} // namespace syspulse::metrics
