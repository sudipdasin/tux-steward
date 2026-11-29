# Computer Maintenance source integration

Reviewed on 29 November 2026. Development candidate: **SysPulse 3.1.0-rc.2**.

The 14 attachments and 21 project sources are reference inputs, not executable plugins. The [content inventory](SOURCE_INVENTORY_20261129.json) records all 35 inputs: 28 unique contents and seven duplicates, with filenames, sizes, hashes, classifications and shell-parse results. No original script, log, configuration value, device serial, username or local path is redistributed. A successful shell parse establishes syntax only.

All 35 prior catalog tools and the native monitoring, service/startup, reviewed cleanup/recovery, report-history and diagnostic-scheduling features are retained. Twenty-two read-only diagnostics use the shared C++ catalog, existing review, availability audit, cancellation, output limits and privacy controls. No additional script runtime is installed.

## Source decisions

| Sources | Implemented coverage | Unsupported legacy behavior |
| --- | --- | --- |
| `diagnose.sh`, `brave_tune.sh`, `system_brave_wizard.sh`, batch system/Brave setup | CPU capabilities, swap devices/priorities, current memory tuning, pressure, huge-page and multi-generation LRU observations; retained RAM/zRAM/power checks | Machine-specific sysctl/THP/scheduler/USB settings, stored sudo passwords, root desktop sessions, implicit installations and promised performance gains |
| `check_hdd_access.sh`, `setup_hdd_standby.sh` | Disk transport/scheduler, inode use, I/O pressure, finite disk/process samples, deleted-open-file inspection, USB topology and existing standby-service state; retained disk histories/mounts/trim | Assumed disk identifiers, forced sleep/standby, hdparm mutations, block_dump tracing or service creation |
| `Brave_Error_Fix.sh`, `Disabling Brave Update Check.sh`, Brave tuning sources | Native package status/version, APT holds, matching service/timer file states and managed-policy filenames | Claimed safe-version downgrade, browser termination, blocked updates, unverified downloads, policy overwrite, profile edits or attributing crashes solely to CPU flags |
| `active_window_capture.sh`, `claude desktop manage.txt` | XFCE shortcut inspection and existing trusted keyboard/settings launcher | The second file is another capture-script variant, not Claude integration. Silent capture, overwritten bindings, blanket reset, generated wrappers and implicit installation are excluded |
| `Fix Keyboard issue in Linux.txt`, input toggle | Kernel input-device and current boot-parameter inspection; retained X11 device listing | Automatic GRUB editing/reboot or input-device disabling; i8042 workarounds need targeted hardware diagnosis and recovery |
| sysdiag 2.0 and 3.0 | CPU/swap/pressure/tuning/disk/inode checks; retained package audit, warnings, reports, reviewed thumbnail recovery and read-only schedules | Broad browser/profile/trash/log/kernel deletion, forced SQLite VACUUM, arbitrary recursive cleanup, blanket repairs or tuning |
| Weekly SSD/HDD maintenance, XFCE optimization, filesystem notes | Retained APT simulation, reviewed experimental cache/log actions, trim/timers, mount verification and compositor controls; added compositor-state inspection | Root cron installation, package/kernel purge, mounted-filesystem repair, lazy unmount, recursive ownership changes or disabled updates |
| Gaming setup, Wine installers/launchers | Existing Wine/Lutris/architecture/Vulkan diagnostics | Global process kill, prefix deletion, unverified installer execution or assumed repository/package compatibility |
| `install-antigravity.sh` | Installation/provenance requirements documented for future work | Product-specific installation is deferred: the script deletes an installation and grants setuid to archive-supplied code without verified provenance |
| Logs, debug traces and suite configuration | Failure evidence reviewed privately; only hashes/classifications retained | No raw logs, configuration contents or embedded media paths |

## New tools

| Workspace | Catalog identifiers |
| --- | --- |
| Storage & cleanup → tools | `io-pressure`, `disk-queue`, `disk-inodes`, `disk-io`, `process-io`, `deleted-open-files`, `usb-topology`, `hdd-standby-state` |
| Desktop tools → tools | `cpu-details`, `swap-details`, `vm-tuning`, `memory-pressure`, `hugepage-status`, `mglru-status`, `brave-package`, `brave-updater-units`, `brave-policy-files`, `input-kernel`, `keyboard-boot`, `screenshot-bindings`, `compositor-status` |
| Security & diagnostics → tools | `held-packages` |

Search by name or purpose, select the tool and review its exact arguments. Viewing a tool does not run it. Every addition retains default-Cancel review and requires no privilege elevation. No task is added to an enabled schedule or existing Health Check preset. Settings-changing tools remain separately reviewed in Experimental. Both SysPulse and the compatibility tools application share the additions.

`iostat`/`pidstat` need optional sysstat, `lsusb` needs usbutils, and `lsof` is optional. Missing helpers are reported without installation. Runtime permissions, desktop/systemd sessions and optional kernel interfaces still apply. Absent Brave packages/policy directories and unsupported kernel interfaces retain their actual errors. Process/file visibility is restricted to the invoking user's access; empty output is not a health certificate.

The disk sample comprises two reports a second apart: one since boot, followed by the interval. Process I/O uses three one-second samples. Existing timeouts, cancellation and the 250,000-byte output bound apply. USB link speed is not measured throughput. Service-file states and policy filenames do not prove effective browser update behavior or applied policies. The standby-service check never selects or sends a command to a disk.

Details may include identifiers, kernel arguments, paths, process names and shortcut commands. Existing summary/history allowlists exclude the commands and output; detailed export retains fresh consent. No browser history, cookies, profile or credentials are read. Nothing is uploaded automatically.

## Primary references

- [Brave policy guidance](https://support.brave.app/hc/en-us/articles/360039248271-Group-Policy): native Linux managed policy uses `/etc/brave/policies/managed/`; inspect effective policy within `brave://policy`. Filename discovery does not validate keys or prove application. The source's singular `/etc/brave/policy` path is excluded. Snap/Flatpak layouts are outside this check.
- [Linux virtual-memory controls](https://kernel.org/doc/html/latest/admin-guide/sysctl/vm.html): swap and writeback behavior depends on workload/storage costs. SysPulse observes the current settings and does not impose universal tuning values. Both byte and ratio writeback settings are read.

## Verification scope

The new regression exercises all 22 tools through executable fixtures and the real subprocess runner: literal wildcard/package-format arguments, cancelled reviews, missing dependencies, failure propagation, cancellation and summary privacy. Fixtures are not hardware evidence. The separate validation record documents executed VM checks, source identity and packaging. Physical Mint hardware, disk power management, live Brave crash reproduction and screenshot capture/binding changes are outside this change.

Developed by Sudip Das. GNU GPL version 3 or later.
