# SysPulse source-integration handover

## Cross-project authorization update — 30 November 2026

The owner's latest explicit instruction grants full standing release-publication authorization for all current and future projects/releases. [Exact instruction and operating scope](GLOBAL_RELEASE_AUTHORIZATION_20261130.md). AGENTS.md, the blueprint and release policy now record the expanded scope. Do not ask for routine per-release project approval; retain required tests, accurate maturity labels, existing CI/cost/credential/privacy rules and any platform-enforced confirmations. This documentation-only update changes no application or release artifact.

## Latest continuation — 30 November 2026

Application source merged to remote main: `43cef7c449949ac8ab36b4c7bc8854426668bf75`, tree `f19802ae271b9b6e6c62c7cab050668c75d31f42`, version `3.2.0-beta.1` / DEB `3.2.0~beta1`. Local development history is preserved under `archive/native-kernel-local-2b8ca33`. Do not resume an older worktree as current source.

Completed: 15 direct native readers, protected sibling helper dispatch, typed CLI, native capability labels, three reviewed native presets, legacy six-task all scope preserved; full 34/34 regression run (107.34 s), native parser/CLI/GUI 191/148/11 checks on both userspaces and actual installed-helper CLI/GUI checks, same-DEB actual rc.2 upgrade and three simulated legacy metadata upgrades, five installed-byte comparisons, user-marker preservation, actual XFCE launches, remove/reinstall, 17 real systemd user-manager checks, all three controlled real PolicyKit outcomes, 15 no-utility execve traces and full 183-file/mode proof. [Validation](NATIVE_DIAGNOSTICS_VALIDATION_20261130.md) is authoritative for the real limits. Application sources/headers/assets/CMake are unchanged from the final full-suite input; only manual authentication-probe fixtures were refined and rebuilt afterward.

Publication is complete after the owner explicitly replied “approved” to the six-file public-release question. The prepared draft was published once as [v3.2.0-beta.1](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1), with the exact application source above. The verifier then ran in the real Ubuntu 24.04 VM (queue job 9, exit 0): public pre-release state, tag target, all six filenames/sizes/server SHA256 digests and five canonical-checksummed payloads passed. [Final receipt](releases/3.2.0-beta.1.json). The prior draft receipt and automatic-review rejection are historical, resolved records; no approval is pending for this release. Current download/status guidance now points to the public beta. No application rebuild or historical-asset replacement was performed for this publication-only continuation.

Prepared files: `/workspace/shared/syspulse-beta1-release`; real-VM evidence: `/workspace/scratch/073fbf4c611a/native-kernel-validation`. Code is synchronized through the connected GitHub API because shell push is not authenticated. GitHub Actions and CircleCI remain disabled. Current hardware/Wayland/owner-authentication and signed automatic update work is separate from verified native development readiness.


The Computer Maintenance source-integration batch is complete. Fetch the current remote `main` before work; older local `main`, alpha and release-candidate worktrees can predate the maintained source. The repository is `sudipdasin/tux-steward`.

The subsequent [C++ port and development-readiness audit](CPP_PORT_READINESS_20261129.md) confirms the original Python application runtime is fully replaced and all 25 original action argument vectors/safety flags are retained in the 57-action C++ catalog. No current development blocker was found; the document separates remaining hardware/authorization certification and feature work. Generated legacy bytecode was moved outside the active checkout and stale readiness/version documentation was corrected. These follow-up changes do not alter application, header, test, asset or CMake files or rewrite the published release.

The old local main at `13669e6` belonged to unrelated historical Git ancestry. Its committed history was preserved locally as `archive/pre-syspulse-main-13669e6`, and a clean local main was created to track the authoritative remote. No unrelated-history merge, history deletion or force push was used. Do not confuse that archive with the maintained application checkpoint.

- Published application: **3.1.0-rc.2**, immutable tag `v3.1.0-rc.2`, commit `d64f64a36038946cce8cd1f11577232fb9cb7e77`, tree `872501585e5fde1823a51c081bf00f1b3dc7b86a`.
- The frozen build input commit `f2c38ab1c433849b1b0c2832b9fdc77b83f351ca` has the identical complete Git tree. Publication/receipt documentation follows without modifying application/header/test/CMake files.
- Reviewed all 35 current attachments/project-source files: 28 unique contents and seven duplicates. See [inventory](SOURCE_INVENTORY_20261129.json) and [source decisions](SOURCE_INTEGRATION_20261129.md). Private originals remain reference inputs and must not be imported or executed.
- Added 22 read-only native catalog diagnostics; all 35 previous tools and core monitoring, management, maintenance/recovery, summaries and fixed schedules remain. No new task enters an existing schedule.
- [Validation](SOURCE_INTEGRATION_VALIDATION_20261129.md): 31/31 suites, 268 source checks per target, verified native packages, real Ubuntu 22.04/24.04 userspace upgrade/XFCE/remove/reinstall checks, 15 real user-timer checks and six-asset publication verification passed.
- [Release](https://github.com/sudipdasin/tux-steward/releases/tag/v3.1.0-rc.2): native amd64 DEB, executable ZIP/TGZ, exact corresponding source, verification ZIP and canonical checksums. [Receipt](releases/3.1.0-rc.2.json) records exact sizes and digests. Historical assets remain immutable.

## Working routes and retained failures

Git fetch works in this environment; CLI push lacks a noninteractive credential. Connected GitHub tree/commit/ref operations were used for source and verified against the exact local tree. The authenticated browser release form supported all six binary/source/evidence/checksum attachments. Do not access stored secrets or invent credentials to reuse a route.

The initial offline APT `--no-download` invocation failed before upgrade. Preserve its evidence; permit local-file acquisition with remote sources disabled in the isolated guest. Do not weaken dependency checks, force a downgrade or hide the failed attempt. The corrected complete installation matrix passed with unchanged package bytes.

A transient upstream error after publishing was resolved by one GET reload and independently checked release/tag metadata. Always verify publication before retrying a mutation. The public release tag is the application checkpoint above, not an automatically generated draft identifier.

## Continuing constraints

Read AGENTS.md, the blueprint and source/validation records. Continue native C++17/Qt development with the approved Precision/Observatory/Forge interface. Keep `[skip ci]`; GitHub Actions and CircleCI remain disabled. Application builds, tests, installers and system mutations run only in a real isolated VM. Use immutable input snapshots and per-job exit markers; never promote an old success marker.

Physical Mint 22.3 hardware, stock distribution kernels, Wayland, general PolicyKit certification and live optional-utility hardware measurements remain unverified. Automatic tuning, forced HDD sleep, browser downgrade/update blocking, arbitrary archive installation and automatic shortcut/GRUB changes are deferred decisions, not hidden functionality. Manual release checking is not an automatic installer/updater. New reference sources need a fresh hash/deduplication and safety mapping before native integration.
