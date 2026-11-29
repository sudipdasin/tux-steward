#include "tux/core.hpp"
#include "tux/trusted_command.hpp"
#include "tux/native_diagnostics.hpp"
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <unistd.h>
#include <QJsonArray>
#include <QRegularExpression>
#include <QStandardPaths>
#include <stdexcept>

namespace tux {
const QVector<Action>& actions() {
    static const QVector<Action> catalog = {
        {"storage", "Storage", "Storage usage", "Review mounted filesystems and free space.", {"df", "-hT"}, false, false, false},
        {"devices", "Storage", "Disks & filesystems", "Inspect devices, rotation type, mount points and filesystem types.", {"lsblk", "-o", "NAME,SIZE,ROTA,FSTYPE,MOUNTPOINTS"}, false, false, false},
        {"mounts", "Storage", "Mount map", "Inspect loop devices and filesystem mounts before planning repairs.", {"findmnt"}, false, false, false},
        {"trim-check", "Storage", "SSD trim schedule", "Inspect the system SSD trim timer.", {"systemctl", "status", "fstrim.timer", "--no-pager"}, false, false, false},
        {"trim", "Storage", "Trim SSDs", "Reclaim unused blocks on supported mounted SSD filesystems. Requires administrator authentication.", {"fstrim", "--all", "--verbose"}, true, true, false},
        {"failed", "Diagnostics", "Failed services", "Inspect failed system services.", {"systemctl", "--failed", "--no-pager"}, false, false, false},
        {"kernel", "Diagnostics", "Kernel warnings", "Read the latest 150 kernel warnings from this boot. Access depends on local journal permissions.", {"journalctl", "-k", "-b", "-p", "warning", "-n", "150", "--no-pager"}, false, false, false},
        {"journal", "Diagnostics", "System warnings", "Read the latest 200 warnings and errors.", {"journalctl", "-b", "-p", "warning", "-n", "200", "--no-pager"}, false, false, false},
        {"journal-size", "Maintenance", "Journal disk usage", "Measure journal storage before deciding whether to prune.", {"journalctl", "--disk-usage"}, false, false, false},
        {"apt-preview", "Maintenance", "Preview unused packages", "Simulate APT autoremove. No packages are removed.", {"apt-get", "--simulate", "autoremove"}, false, false, false},
        {"apt-clean", "Maintenance", "Clean downloaded packages", "Delete cached APT package downloads. Installed applications remain available.", {"apt-get", "clean"}, true, true, false},
        {"journal-prune", "Maintenance", "Retain seven days of logs", "Permanently remove archived journal files older than seven days. Export needed diagnostics first.", {"journalctl", "--vacuum-time=7d"}, true, true, false},
        {"timers", "Schedules", "Scheduled system tasks", "Review timers including trim and package maintenance.", {"systemctl", "list-timers", "--all", "--no-pager"}, false, false, false},
        {"user-timers", "Schedules", "Your scheduled tasks", "Inspect timers in the current user session.", {"systemctl", "--user", "list-timers", "--all", "--no-pager"}, false, false, false},
        {"trim-enable", "Schedules", "Enable weekly SSD trim", "Enable and start the distribution-provided fstrim timer. Undo: sudo systemctl disable --now fstrim.timer", {"systemctl", "enable", "--now", "fstrim.timer"}, true, true, false},
        {"memory", "Performance", "Memory & swap", "Inspect RAM and swap usage before tuning.", {"free", "-h"}, false, false, false},
        {"zram", "Performance", "Compressed swap status", "Inspect active zRAM devices.", {"zramctl"}, false, false, false},
        {"power", "Performance", "Power management status", "Inspect TLP if installed. No packages are installed automatically.", {"tlp-stat", "-s"}, false, false, false},
        {"compositor-on", "Performance", "Enable XFCE compositor", "Enable desktop compositing. Reversible using Disable compositor.", {"xfconf-query", "-c", "xfwm4", "-p", "/general/use_compositing", "-s", "true"}, true, false, false},
        {"compositor-off", "Performance", "Disable XFCE compositor", "May reduce rendering overhead; can cause tearing. Reversible using Enable compositor.", {"xfconf-query", "-c", "xfwm4", "-p", "/general/use_compositing", "-s", "false"}, true, false, false},
        {"input", "Input", "List X11 input devices", "Inspect exact device IDs. X11 only; permanent keyboard disabling is intentionally deferred.", {"xinput", "list"}, false, false, true},
        {"wine", "Gaming", "Wine version", "Check whether Wine is installed.", {"wine", "--version"}, false, false, false},
        {"lutris", "Gaming", "Lutris version", "Check whether Lutris is installed.", {"lutris", "--version"}, false, false, false},
        {"vulkan", "Gaming", "Vulkan capabilities", "Inspect graphics driver support.", {"vulkaninfo", "--summary"}, false, false, false},
        {"arch", "Gaming", "32-bit architectures", "Inspect enabled foreign package architectures.", {"dpkg", "--print-foreign-architectures"}, false, false, false},
        {"network-links", "Network", "Network links", "Inspect link state and capabilities. Details stay local unless explicitly exported.", {"ip", "-brief", "link"}, false, false, false},
        {"network-addresses", "Network", "Network addresses", "Inspect local interface addresses. Review private details before sharing.", {"ip", "-brief", "address"}, false, false, false},
        {"network-routes", "Network", "Network routes", "Inspect the local route table without changing network configuration.", {"ip", "route", "show"}, false, false, false},
        {"firewall-status", "Security", "Firewall status", "Read UFW status and rules with administrator authorization. No rules are changed.", {"ufw", "status", "verbose"}, false, true, false},
        {"available-updates", "Security", "Available package updates", "List updates from the existing APT cache. Does not contact repositories or install packages.", {"apt", "list", "--upgradable"}, false, false, false},
        {"package-audit", "Maintenance", "Package health", "Inspect incomplete package installations without modifying packages.", {"dpkg", "--audit"}, false, false, false},
        {"desktop-channels", "Desktop", "XFCE configuration channels", "List available XFCE configuration channels without changing settings.", {"xfconf-query", "--list"}, false, false, false},
        {"filesystem-config", "Storage", "Filesystem configuration check", "Read and verify the mount configuration. Does not repair or remount filesystems.", {"findmnt", "--verify", "--verbose"}, false, false, false},
        {"session-state", "Desktop", "Desktop session state", "Inspect the current login session. Output may contain private local details.", {"loginctl", "session-status", "--no-pager"}, false, false, false},
        {"boot-time", "Diagnostics", "Boot timing", "Inspect measured system boot timing when systemd provides it.", {"systemd-analyze", "time"}, false, false, false},
        // Reviewed Computer Maintenance sources. Keep every command read-only,
        // finite and independent of the source scripts' machine-specific defaults.
        {"cpu-details", "Performance", "CPU capabilities", "Read CPU topology, instruction flags and current CPU information directly from kernel interfaces. A flag list does not establish a crash cause.", {"syspulse-diagnostic", "--inspect", "cpu-details", "--json"}, false, false, false, true},
        {"swap-details", "Performance", "Swap devices & priorities", "Inspect active swap devices, sizes and priorities, including zRAM. Device paths remain local unless detailed output is explicitly exported.", {"syspulse-diagnostic", "--inspect", "swap-details", "--json"}, false, false, false, true},
        {"vm-tuning", "Performance", "Current memory tuning", "Read current swap, cache and dirty-page settings. These values are observations, not a universal tuning recommendation; no sysctl is changed.", {"syspulse-diagnostic", "--inspect", "vm-tuning", "--json"}, false, false, false, true},
        {"memory-pressure", "Performance", "Memory pressure", "Read kernel memory stall counters. Pressure stall information may be unavailable on this kernel.", {"syspulse-diagnostic", "--inspect", "memory-pressure", "--json"}, false, false, false, true},
        {"io-pressure", "Storage", "I/O pressure", "Read kernel I/O stall counters without waking or reconfiguring a selected drive. Pressure stall information may be unavailable.", {"syspulse-diagnostic", "--inspect", "io-pressure", "--json"}, false, false, false, true},
        {"hugepage-status", "Performance", "Transparent huge page settings", "Read the kernel's current huge-page and defragmentation modes. Unsupported kernel interfaces report their actual error; no mode is changed.", {"syspulse-diagnostic", "--inspect", "hugepage-status", "--json"}, false, false, false, true},
        {"mglru-status", "Performance", "Multi-generation LRU status", "Read the kernel's multi-generation page-reclaim setting when supported. This does not enable it or promise a performance gain.", {"syspulse-diagnostic", "--inspect", "mglru-status", "--json"}, false, false, false, true},
        {"disk-queue", "Storage", "Disk transport & scheduler", "Inspect device transport, rotational state, current I/O scheduler and read-ahead. No device name is assumed and no queue setting is written.", {"syspulse-diagnostic", "--inspect", "disk-queue", "--json"}, false, false, false, true},
        {"disk-inodes", "Storage", "Filesystem inode usage", "Inspect inode exhaustion separately from free disk space. Mounted paths may appear in local details.", {"df", "-hi"}, false, false, false},
        {"disk-io", "Storage", "Disk I/O sample", "Sample kernel disk counters over one second in native C++. Per-device rates include partitions; overlapping devices must not be summed. This is not a physical drive health test.", {"syspulse-diagnostic", "--inspect", "disk-io", "--json"}, false, false, false, true},
        {"process-io", "Storage", "Process I/O sample", "Sample storage I/O counters over one second for visible processes in native C++. Permission gaps, process exits and scan limits are reported. Process names remain local by default.", {"syspulse-diagnostic", "--inspect", "process-io", "--json"}, false, false, false, true},
        {"deleted-open-files", "Storage", "Deleted files still open", "Inspect unlinked files still held open by visible processes. This does not close handles, terminate applications or reclaim space. Details can contain private file paths.", {"syspulse-diagnostic", "--inspect", "deleted-open-files", "--json"}, false, false, false, true},
        {"usb-topology", "Storage", "USB topology & link speeds", "Read USB topology and negotiated link speeds directly from sysfs in native C++. Serial numbers are not read. Link speed is not measured storage throughput.", {"syspulse-diagnostic", "--inspect", "usb-topology", "--json"}, false, false, false, true},
        {"brave-package", "Desktop", "Brave package version", "Inspect the native Debian Brave package version and installation status without launching the browser. Flatpak, Snap and unpacked copies are outside this check.", {"dpkg-query", "--show", "--showformat=${binary:Package}\t${Version}\t${db:Status-Status}\n", "brave-browser"}, false, false, false},
        {"held-packages", "Security", "Held package updates", "List APT package holds, including a possible Brave hold left by a legacy script. No hold is added or removed and repositories are not contacted.", {"apt-mark", "showhold"}, false, false, false},
        {"brave-updater-units", "Desktop", "Brave service & timer files", "Inspect matching system service and timer file states, including disabled or masked units when present. Package-manager updates and other installation methods are separate.", {"systemctl", "list-unit-files", "--no-pager", "--", "brave*.service", "brave*.timer"}, false, false, false},
        {"brave-policy-files", "Desktop", "Brave managed policy files", "List native Linux managed-policy JSON filenames only. A missing directory is reported; file presence does not prove valid or applied policy. Review effective settings in brave://policy yourself. No browser profile is read.", {"syspulse-diagnostic", "--inspect", "brave-policy-files", "--json"}, false, false, false, true},
        {"hdd-standby-state", "Storage", "Legacy HDD standby service", "Inspect whether the legacy hdd-standby.service exists and its current state. Does not create, start, enable or stop the service, issue hdparm commands, or select a disk.", {"systemctl", "show", "--no-pager", "--property=LoadState,ActiveState,SubState,UnitFileState", "--", "hdd-standby.service"}, false, false, false},
        {"input-kernel", "Input", "Kernel input devices", "Read kernel input-device discovery, including keyboards. Hardware identifiers may appear in local details. No device is disabled.", {"syspulse-diagnostic", "--inspect", "input-kernel", "--json"}, false, false, false, true},
        {"keyboard-boot", "Input", "Keyboard boot parameters", "Inspect this boot's kernel parameters, including existing i8042 options. Output may include device identifiers. Does not edit GRUB or require a reboot.", {"syspulse-diagnostic", "--inspect", "keyboard-boot", "--json"}, false, false, false, true},
        {"screenshot-bindings", "Desktop", "XFCE screenshot & keyboard shortcuts", "Inspect existing XFCE shortcuts to investigate screenshot bindings. Requires the desktop's configuration session; commands and paths may appear locally. No shortcut or capture wrapper is changed.", {"xfconf-query", "-c", "xfce4-keyboard-shortcuts", "--list", "--verbose"}, false, false, false},
        {"compositor-status", "Desktop", "XFCE compositor state", "Read the current XFCE compositor setting before deciding whether to change it. Requires access to the desktop's configuration session.", {"xfconf-query", "-c", "xfwm4", "-p", "/general/use_compositing"}, false, false, false},
    };
    return catalog;
}
const Action& action(const QString& id) {
    for (const auto& tool : actions()) if (tool.id==id) return tool;
    throw std::invalid_argument("Unknown tool identifier");
}
QStringList executionCommand(const Action& tool) {
    auto command=tool.command;
    if(tool.native) {
        if(!native::supports(tool.id)||tool.changes||tool.admin||tool.x11)
            throw std::runtime_error("Invalid native diagnostic catalog entry.");
        const auto dir=QFileInfo(QCoreApplication::applicationDirPath()).canonicalFilePath();
        const QFileInfo packagedDirectory(dir),helper(dir+"/syspulse-diagnostic");
        const auto permissions=helper.permissions();
        if(dir.isEmpty()||(packagedDirectory.permissions()&(QFileDevice::WriteGroup|QFileDevice::WriteOther))||
           (packagedDirectory.ownerId()!=0&&packagedDirectory.ownerId()!=::geteuid())||helper.isSymLink()||!helper.isFile()||!helper.isExecutable()||
           helper.canonicalPath()!=dir||(helper.ownerId()!=0&&helper.ownerId()!=::geteuid())||
           (permissions&(QFileDevice::WriteGroup|QFileDevice::WriteOther)))
            throw std::runtime_error("The packaged native diagnostic helper is missing or unsafe. Install the complete SysPulse package.");
        command=QStringList{helper.canonicalFilePath(),"--inspect",tool.id,"--json"};
    } else if(tool.admin) {
        const auto target=trustedSystemExecutable(command.first()),authorization=trustedSystemExecutable("pkexec");
        if(target.isEmpty()||authorization.isEmpty())throw std::runtime_error("A trusted system executable is no longer available.");
        command[0]=target;command.prepend(authorization);
    }
    return command;
}
bool resultMatches(const Action& tool,const Result& result) {
    if(result.action!=tool.title)return false;
    if(result.command==tool.command)return true;
    try{return result.command==executionCommand(tool);}catch(const std::exception&){return false;}
}
QString unavailable(const Action& tool) {
    if(tool.native){try{executionCommand(tool);return {};}catch(const std::exception& e){return QString::fromUtf8(e.what());}}
    if (tool.x11 && qEnvironmentVariable("XDG_SESSION_TYPE")=="wayland")
        return "Requires X11; XWayland cannot control native Wayland devices.";
    if ((tool.admin?trustedSystemExecutable(tool.command.first()):QStandardPaths::findExecutable(tool.command.first())).isEmpty())
        return "Missing dependency: "+tool.command.first();
    if (tool.admin && trustedSystemExecutable("pkexec").isEmpty())
        return "Missing dependency: pkexec (PolicyKit authentication agent required)";
    return {};
}
bool matches(const Action& tool, const QString& query) {
    const auto text=tool.title+" "+tool.group+" "+tool.description;
    for (const auto& word:query.split(QRegularExpression("\\s+"),Qt::SkipEmptyParts))
        if (!text.contains(word,Qt::CaseInsensitive)) return false;
    return true;
}
QString preview(const QStringList& command) {
    QStringList quoted;
    for (auto arg:command) {
        arg.replace("'", "'\\''");
        quoted.append("'"+arg+"'");
    }
    return quoted.join(' '); // Display only. Never evaluated by a shell.
}
Result execute(const QString& id, bool confirmed, int timeoutMs, Output output, const std::atomic_bool* cancel) {
    const auto& tool=action(id);
    if ((tool.changes || tool.admin) && !confirmed) throw std::runtime_error("Review and confirm this system action first.");
    const auto problem=unavailable(tool);
    if (!problem.isEmpty()) throw std::runtime_error(problem.toStdString());
    const auto command=executionCommand(tool);
    // Cancellation is deliberately unavailable to settings-changing/admin tasks.
    auto result=runCommand(command,timeoutMs,std::move(output),(!tool.changes && !tool.admin)?cancel:nullptr);
    result.action=tool.title;
    return result;
}
QJsonObject Result::json() const {
    return {{"action",action},{"command",QJsonArray::fromStringList(command)},
            {"code",code},{"output",QString::fromUtf8(output)},
            {"truncated",truncated},{"seconds",seconds},{"cancelled",cancelled}};
}
QJsonObject sessionReport(const QVector<Result>& results, bool includeDetails) {
    QJsonArray records;
    for (const auto& result:results) {
        if (includeDetails) { records.append(result.json()); continue; }
        QString title="Unrecognized task";
        for (const auto& tool:actions()) if (tool.title==result.action) { title=tool.title; break; }
        if (QStringList{"Thumbnail cache staging","Thumbnail cache restore","Thumbnail cache permanent removal","Diagnostic schedule"}.contains(result.action)) title=result.action;
        records.append(QJsonObject{{"action",title},{"code",result.code},
            {"seconds",result.seconds},{"truncated",result.truncated},{"cancelled",result.cancelled}});
    }
    return {{"version",Version},{"schema",1},{"mode",includeDetails?"detailed":"summary"},
        {"results",records}};
}
}
