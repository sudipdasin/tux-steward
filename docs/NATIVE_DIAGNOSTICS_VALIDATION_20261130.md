# SysPulse 3.2.0-beta.1 — executed validation (30 November 2026)

Release source: `43cef7c449949ac8ab36b4c7bc8854426668bf75` · tree `f19802ae271b9b6e6c62c7cab050668c75d31f42`.

Fifteen utility-backed diagnostics now use direct C++ kernel/sysfs readers. The full 57-tool catalog, original 25 maintenance actions, five native executables, scoped review, cancellation and summary privacy are preserved. New Performance, Hardware and Input presets are explicit choices; the legacy `all` preset remains its original six tasks.

| Gate | Actual outcome |
| --- | --- |
| Full application regressions | 34/34 passed in 107.34 seconds in real QEMU Ubuntu 22.04 userspace |
| Native parser/file safety | 191 checks passed on Ubuntu 22.04 and Ubuntu 24.04, including a real unlinked open file |
| Live native CLI / protected helper | 148 checks passed on both; repeated against the actual installed `/usr/bin` helper |
| Real native toolbox flow | 11 checks passed on both, including review, execution, summary privacy and owned-process cancellation; repeated against the installed helper |
| Existing source integrations | 215 command/review/privacy/failure checks retained |
| DEB, ZIP and TAR | Five ELF executables; exact executable bytes match across formats; no packaged Python/shell/test-probe payloads; dependency/version/path checks passed |
| Both install matrices | Actual rc.2 upgrade, three simulated legacy metadata upgrades, user-marker preservation, all five installed-byte checks, desktop-entry launch in actual XFCE, removal and reinstall passed |
| Real systemd user manager | 17 native Input-preset timer enable/run/report/disable checks passed on Ubuntu 24.04 |
| Controlled real PolicyKit | Allow: exit 0 / harmless UID-0 probe; deny: exit 127 / probe not run; cancel: agent invoked for the expected action, exit 126 / probe not run. Temporary program and scoped rule removed; no password used |
| Direct native execution | All 15 installed inspections traced: one execve each, the compiled helper only; no utility subprocesses |
| Exact source | All 183 release-source file hashes/modes verified in the guest after the final manual authentication probe rebuild |
| Maintenance portability | Ubuntu 24.04 also passed 41 recovery/safety, 28 private-history/schedule and 35 maintenance-UI checks |

The builder VM used Ubuntu 22.04 / Qt 5.15.3 / XFCE session 4.16, 4 GiB RAM and six emulated CPUs. The target VM used Ubuntu 24.04 / Qt 5.15.13 / XFCE session 4.18, 3 GiB RAM and four emulated CPUs. Both booted the harness's Debian `6.12.107+deb13-amd64` kernel, rather than stock Ubuntu kernels; these are genuine isolated VMs, not host/container execution. NICs were disconnected and storage was disposable virtio fixture media. Hosted GitHub Actions and CircleCI remained disabled.

The builder's 15 live outcomes were 11 complete, two partial (permission-limited process I/O/deleted-reference views), and two unavailable (no guest USB interface tree and no Brave managed-policy directory). Fixture tests cover USB interfaces/drivers and policy filenames; no physical USB or Brave-policy-application certification is claimed. Partial/unavailable states are actual outcomes, not all-clear results.

A paused Overview observation recorded 43,888 KiB RSS at its final endpoint and zero measured CPU ticks during 12.013 seconds at 100-Hz tick resolution. This is an emulated endpoint observation, not peak-memory or hardware performance certification.

The first full run exposed an overly broad test assertion matching the word “parameters” in the approved task title. The test now checks the JSON fields themselves; the final full run passed. Manual authorization-fixture iterations corrected offline-cache assumptions, the D-Bus string path signature, registration for pkexec's actual calling parent and the documented agent detail keys. Earlier failures are retained in the evidence; the final authorization receipt verifies actual agent invocation and cancellation.

The application sources, headers, assets and CMake are unchanged from the final 34-suite input. Only the manual authentication probe and its VM harness were refined afterward, rebuilt and verified against real PolicyKit; the final complete source hash/mode proof matches the release revision. Relevant primary interfaces: [kernel proc](https://docs.kernel.org/filesystems/proc.html), [I/O statistics](https://docs.kernel.org/admin-guide/iostats.html), [PSI](https://docs.kernel.org/accounting/psi.html), [PolicyKit agent](https://www.freedesktop.org/software/polkit/docs/latest/eggdbus-interface-org.freedesktop.PolicyKit1.AuthenticationAgent.html), [pkexec caller source](https://github.com/polkit-org/polkit/blob/master/src/programs/pkexec.c).

Physical Mint 22.3 / Intel i3 / 4-GiB hardware, real owner desktop-agent/password workflows, physical disks/USB devices and Wayland remain unverified. Settings-changing catalog workflows remain Experimental. Signed automatic update distribution/installation remains separate work; the existing release checker is manual. These limits do not prevent continued C++ development, but this build remains a beta.

Publication is complete after explicit owner approval. The verifier ran inside the real Ubuntu 24.04 VM and confirmed the public pre-release state, exact source tag and all six asset names/sizes/server SHA256 digests against the prepared files and canonical checksums. See [the final publication receipt](releases/3.2.0-beta.1.json) and [public release](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1).
