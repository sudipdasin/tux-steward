# Source integration: executed validation

SysPulse **3.1.0-rc.2**, verified and published 29 November 2026. [Release and six attachments](https://github.com/sudipdasin/tux-steward/releases/tag/v3.1.0-rc.2); [publication receipt](releases/3.1.0-rc.2.json).

## Source identity

| Item | Exact identity |
| --- | --- |
| Released tag | `v3.1.0-rc.2` |
| Repository/tag application commit | `d64f64a36038946cce8cd1f11577232fb9cb7e77` |
| Complete application checkpoint tree | `872501585e5fde1823a51c081bf00f1b3dc7b86a` |
| Frozen VM input commit | `f2c38ab1c433849b1b0c2832b9fdc77b83f351ca` |
| Source comparison | Both commits have exactly the same complete Git tree; only commit metadata differs |
| Reference input review | 35 files, 28 unique contents, seven duplicate contents; original inputs were not executed or redistributed |
| Catalog | All 35 previous tools retained; 22 read-only additions; 57 total |

The VM verified its archive digest before extracting into a private guest source directory. Builds did not use a changing host worktree. Later publication documentation changes no application/header/test/CMake file. Corresponding source in the release is archived from the exact tagged repository commit.

## Executed checks

| Check | Result |
| --- | --- |
| Native C++17 Release build, Ubuntu 22.04.5 userspace | Passed; GCC 11.4.0, CMake 3.22.1 |
| Full CTest suite | **31/31 passed**, zero failures, 109.91 seconds |
| Source-tool suite | **268 checks passed** in both installed target environments |
| New tool safeguards | Every new tool is reachable, previews literal arguments, keeps default-Cancel review, and handles cancellation, missing helpers, real exit codes and summary privacy |
| DEB/ZIP/TGZ | All five executable versions, archive execute permissions, install layout, dependency metadata and absence of private build paths passed |
| Actual alpha.3 → rc.2 package upgrade | Passed on Ubuntu 22.04 and 24.04 userspace with the identical final DEB |
| Installed binaries | All five matched the extracted candidate byte-for-byte on both targets; installed dependencies resolved |
| Native GUI | Normal-user desktop-entry launch under real XFCE session/window manager and session bus on both guests; captured windows visually inspected |
| Configuration and package lifecycle | User-owned marker preserved; removal and fresh reinstallation passed; final package audits clean on both targets |
| Legacy ordering fixtures | `3.0.0`, `3.0.0-alpha.3`, `3.1.0~rc1` metadata-only cases upgraded on both targets; these are not actual historical package-content tests |
| Ubuntu 24.04 maintenance | Core maintenance/history tests and **35 maintenance UI checks** passed |
| Ubuntu 24.04 live diagnostic scheduling | **15 real systemd user-manager checks** passed: enable, actual helper service run, saved report visibility, disable and history preservation |
| Published release | `draft=false`, `prerelease=true`; tag resolves to the exact application commit |
| Independent publication verifier | Six uploaded asset names/sizes/server SHA-256 digests, five canonical-checksummed payloads and exact tag target passed inside the VM |
| Hosted CI | No active GitHub Actions or CircleCI definition at the release revision; neither service was triggered |

The release verification ZIP contains the machine-readable receipt, regression/package checks, redacted observation receipts, relevant VM evidence and installed XFCE screenshots. Canonical `SHA256SUMS` names the exact five uploaded payloads. It is a checksum manifest, not a signing-key claim.

## Observations and limits

Both real QEMU guests use a separate Debian **6.12.107** kernel with Ubuntu userspace. The build guest had 4 GiB configured RAM and the Ubuntu 24.04 target 3 GiB. A disposable virtual disk and disconnected NIC were used. GUI tests used offscreen rendering inside the VM; separate installed desktop-entry launches used Xvfb with actual XFCE sessions. These checks do not certify physical Mint hardware, stock Ubuntu kernels, a full login environment, Wayland or PolicyKit authorization.

The four optional programs `iostat`, `pidstat`, `lsof` and `lsusb` were absent from the minimal guests. Their exact argument dispatch and missing/error behavior were executable-fixture tested; they were not claimed as real hardware measurements. Actual observations retain missing/failed outcomes without raw diagnostic output. Brave was absent, and absent native package/policy data remained failed observations. Effective policies, crash causes and other installation formats were not certified. XFCE shortcut and compositor inspection were also exercised within the real session.

No uploaded optimization/repair script ran. No physical drive power operation, GRUB edit, browser profile change, policy overwrite, update suppression, arbitrary installer or broad deletion was added. The new tools do not alter an existing diagnostic schedule. Existing settings-changing workflows retain their separate Experimental scope.

## Resolved test-harness failure

The first native installation attempt exited **100** before upgrade: APT `--no-download` refused local package acquisition with an internal non-absolute archive pathname error. The failed queue result and logs were retained. The corrected test allowed local-file acquisition with remote package sources disabled and mounted the guest's devpts filesystem. The complete native retry and target installation jobs then exited **0**. The source/application/package bytes were unchanged by this harness correction.

The publication redirect briefly returned an upstream connection error after submission. One ordinary GET reload resolved to the published `v3.1.0-rc.2` page; no duplicate publication was submitted. Independent API metadata and the VM verifier confirmed the correct tag and all assets.
