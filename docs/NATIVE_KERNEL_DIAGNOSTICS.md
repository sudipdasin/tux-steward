# Native kernel diagnostics — 3.2.0-beta.1

The C++17/Qt application runtime is preserved. Fifteen source-integrated diagnostics now read fixed Linux interfaces directly in compiled C++, through the existing `syspulse-diagnostic` executable. They no longer launch `lscpu`, `swapon`, `sysctl`, `cat`, `lsblk`, `iostat`, `pidstat`, `lsof`, `lsusb` or `find` for these operations. Other catalog tools intentionally integrate distribution utilities and desktop services. All 57 catalog entries remain available by their existing IDs; the original 25 maintenance actions retain their argument vectors and review flags.

| Operation | Direct interface / scope |
| --- | --- |
| CPU capabilities | `/proc/cpuinfo` allowlisted fields and sysfs CPU topology; no CPU serial field |
| Swap devices | `/proc/swaps`, exact byte conversion and priorities |
| Current memory tuning | Seven fixed `/proc/sys/vm` values; no writes |
| Memory pressure; I/O pressure | `/proc/pressure/memory` and `/proc/pressure/io`; typed some/full averages and total stall microseconds |
| Transparent huge pages; MGLRU | Current sysfs modes / bit mask, with explicit unsupported errors |
| Disk queues | Whole-device sysfs size, queue geometry, scheduler and transport hint; no device-control calls |
| Disk I/O | Two `/proc/diskstats` snapshots over one second; per-device throughput, operations and busy percentage |
| Process I/O | Two visible-process `/proc/PID/io` snapshots, anchored process-directory handles and start-time identity |
| Deleted files still open | Visible `/proc/PID/fd` and `/proc/PID/map_files` links, regular-file/link-count checks and inode deduplication; never closes a descriptor or sends a signal |
| USB topology | sysfs bus/device/interface classes, driver bindings and link speed; no product or serial strings |
| Brave policy filenames | Fixed managed directory, regular `.json` filenames only; no contents or profile access |
| Kernel input; boot parameters | Fixed `/proc/bus/input/devices` and `/proc/cmdline` observations |

## CLI and reviewed execution

Run as a normal user:

```sh
syspulse-diagnostic --help
syspulse-diagnostic --list-native --json
syspulse-diagnostic --inspect memory-pressure --json
syspulse-diagnostic --preset input
```

`--inspect` displays local details; `--preset` saves owner-only redacted summaries. The CLI accepts a closed diagnostic ID, with no arbitrary command, root path, environment root override or administrator mode. The GUI resolves a regular executable sibling in its own package directory, validates ownership/permissions, and never looks up this helper through `PATH`. Review displays its actual fixed argument vector. Existing process-group deadlines, output bounds and cancellation remain in force. Opening a module or inspecting capabilities runs no diagnostic.

Native reports use schema 1, `backend: native-c++`, a fixed ID, actual state/exit code, typed data and bounded notes. Unsigned cumulative counters are decimal strings so values beyond JSON's exact double-integer range are preserved. States distinguish complete (0), partial (2), unavailable (3), error (4), timed-out (124) and cancelled (130). Partial observations must not be treated as proof of machine health. The existing summary export/history allowlist excludes command arguments and diagnostic data.

## New presets and upgrade behavior

Performance (seven native checks), Hardware (four) and Input (two) are available for explicit review in Health Check and Schedules. Defaults remain unchanged. The legacy `all` ID remains exactly its original six core diagnostics; existing enabled timers do not gain tasks after upgrade. New performance services allow 230 seconds for seven 30-second task deadlines plus startup; existing service text and 200-second deadline remain unchanged. No cleanup or configuration mutation is scheduled.

## Bounds and limitations

Each input has a size cap (normally 64 KiB; CPU and disk-counter tables at most 1 MiB). Directory enumeration stops at 4,096 names, scans at 512 processes / 256 devices / 8,192 descriptor/mapping references, and reports at most 128 deleted-file records or policy filenames. A soft scan deadline is 12 seconds; the GUI also owns a hard subprocess deadline. Native readers reject special input files and final symlinks, and anchor directory traversal beneath fixed roots. Legitimate sysfs links are resolved within the sysfs root before descriptor-based traversal. Explicit roots exist only as a C++ fixture-injection API.

Permission denial, disappearing processes/devices, identity changes, counter resets and reached limits retain truthful partial/error states. Process sample times use each baseline's monotonic timestamp. The deleted-file total is deduplicated logical size, not allocated or reclaimable space; a filename suffix is never evidence of unlinking. Long displayed paths carry a truncation flag; shortened CPU fields mark the report partial. USB speed is negotiated link speed, and block transport is a hint. Disk rows can overlap (whole disk, partition, stack); no misleading system total is produced. None of these checks establishes physical drive health, browser policy application, crash cause or universal tuning values.

Primary interface references: [Linux proc filesystem](https://docs.kernel.org/filesystems/proc.html), [disk I/O fields](https://docs.kernel.org/admin-guide/iostats.html), [pressure stall information](https://docs.kernel.org/accounting/psi.html). Execution receipts, rather than this design description, establish the tested environments and actual outcomes.
