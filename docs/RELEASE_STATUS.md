# Release validation status

## 3.2.0-beta.1 — published and independently verified

[Public beta](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1), published 30 November 2026 at 03:07 IST (29 November 21:37 UTC). Source/tag: `43cef7c449949ac8ab36b4c7bc8854426668bf75`, tree `f19802ae271b9b6e6c62c7cab050668c75d31f42`.

All 34 application suites, both Ubuntu 22.04/24.04 install and XFCE launch matrices, actual installed-helper checks, 17 real user-timer checks and controlled real PolicyKit allow/deny/cancel passed. Fifteen diagnostics now read kernel/sysfs interfaces directly in C++; all 57 catalog tools and five ELF executables are preserved. [Actual validation](NATIVE_DIAGNOSTICS_VALIDATION_20261130.md) records the real scope and remaining hardware/Wayland/owner-authentication/signed-update limits.

After explicit owner approval, the prepared six-file draft was published once. The existing verifier ran inside the real Ubuntu 24.04 VM and confirmed the public pre-release state, exact tag commit, all six filenames/sizes/server SHA256 digests, and five canonical-checksummed payloads. [Final publication receipt](releases/3.2.0-beta.1.json). The earlier [draft receipt](releases/3.2.0-beta.1-draft.json) is historical; its approval gate is resolved. Subsequent documentation changes no application, header, test, asset or CMake input and does not rewrite the immutable release.

The rc.2 and alpha records below are historical checkpoints.


Checked 2026-11-29.

## 3.1.0-rc.2: source integration published and verified

[Public release candidate](https://github.com/sudipdasin/tux-steward/releases/tag/v3.1.0-rc.2), published 29 November 2026 at 21:18 IST. Tag target: `d64f64a36038946cce8cd1f11577232fb9cb7e77`; complete tree: `872501585e5fde1823a51c081bf00f1b3dc7b86a`. The frozen VM source commit has the identical complete Git tree.

All 31 regression suites, native DEB/ZIP/TGZ verification, both Ubuntu userspace installation/upgrade/XFCE/removal/reinstall matrices, 268 source-tool checks per target and the real Ubuntu 24.04 user-timer workflow passed. Independent post-publication verification matched all six uploads, their names, sizes and server SHA-256 digests, five canonical-checksummed payloads and the exact tag commit. See [validation](SOURCE_INTEGRATION_VALIDATION_20261129.md), [source decisions](SOURCE_INTEGRATION_20261129.md) and [publication receipt](releases/3.1.0-rc.2.json).

Physical Mint hardware, stock distribution kernels, Wayland, administrator-action certification and optional utility runtime coverage remain open. No GitHub Actions or CircleCI was used.

## 3.0.0-alpha.3: manual updates and availability audit published

**Published:** [SysPulse alpha.3 downloads](https://github.com/sudipdasin/tux-steward/releases/tag/v3.0.0-alpha.3), 27 November 2026 at 02:28 IST. Tag/source commit: `4851c3bae00093cafe0a843af80a11d72699d9bb`; corresponding source tree: `3757945b9e38ca654fea254436cc04de933da5a1`.

The native suite adds explicit manual release review, a 35-tool dependency/session audit and protected native XFCE settings launchers. All 26 final application suites passed in 59.39 seconds; all 13 publication regressions and native DEB/ZIP/TGZ checks passed. The identical final DEB passed alpha.2 → alpha.3 upgrades, exact installed-byte comparison, user-file preservation, actual XFCE desktop-entry launch, removal and reinstallation in both Ubuntu 22.04 and 24.04 real VMs. Visual review and a fresh full run followed the Updates card refinement.

The offline published-release verifier also passed inside the VM: exact tag target, six uploaded filenames, byte sizes/digests and all five canonical-checksummed payloads matched. See [publication receipt](releases/3.0.0-alpha.3.json), [download guidance](SYSPULSE_DOWNLOADS.md), [feature guide](SYSPULSE_ALPHA3.md) and [executed validation](SYSPULSE_ALPHA3_VALIDATION.md).

The VM source-cache defect was corrected and reproduced with separate boot/hash/coherence checks. A short paused Overview probe recorded zero delivered application timer events and 42,964 KiB endpoint RSS, with its measurement limits recorded in the raw evidence. Actual Mint hardware, full authorization/login/systemd/Wayland integration and live guest HTTPS/browser handoff remain unverified. The manual checker opens release notes only; package installation remains an explicit package-manager action. This remains an alpha, and hosted CI stayed disabled.

## 3.0.0-alpha.2: native Ubuntu / XFCE preview published

**Published:** [SysPulse 3.0.0-alpha.2 downloads](https://github.com/sudipdasin/tux-steward/releases/tag/v3.0.0-alpha.2), 26 November 2026 at 22:01 IST (16:31 UTC). The tag resolves to `0105b57667f79129765c56e3f1654cd91c42cf3a`; the source archive matches its exact tree `b56acee2f956beecedba0aaec70bb03ea1ca4d06`.

All 24 application suites passed in the real Ubuntu 22.04 build VM (GCC 11.4, Qt 5.15.3). Native package/archive checks passed. The same amd64 DEB installed, launched through its desktop entry in actual XFCE sessions, removed and reinstalled in both Ubuntu 22.04 / XFCE 4.16 and Ubuntu 24.04 / XFCE 4.18 VMs. The public filename explicitly labels the older build ABI. This package does not bundle Qt/libc.

After publication, a fresh isolated VM reran all 13 publication regressions and the offline release verifier: six uploaded assets and all five canonical-checksummed payloads matched the prepared names, sizes and SHA-256 digests, with the correct source tag. See [publication receipt](releases/3.0.0-alpha.2.json), [download guidance](SYSPULSE_DOWNLOADS.md) and [executed Ubuntu validation](SYSPULSE_UBUNTU_VALIDATION.md).

The owner's installation target is Mint 22.3 XFCE 64-bit. Its Ubuntu base is covered by the Ubuntu 24.04 runtime check; an actual Mint installation/hardware, full login/PolicyKit/systemd integration, Wayland and upgrades from every historical release are not certified. This remains an alpha. Settings-changing workflows remain Experimental. No hosted CI ran.

## 3.0.0-alpha.1: SysPulse experimental preview

**Published:** [SysPulse 3.0.0-alpha.1 downloads](https://github.com/sudipdasin/tux-steward/releases/tag/v3.0.0-alpha.1), 26 November 2026 at 21:06 IST (15:36 UTC). The tag resolves to `f0fe320677e40c05e0c176a2fd3efdbe961d9dcd`. All six uploaded native/source/checksum files were checked against their prepared byte sizes and SHA-256 digests. GitHub's two automatically generated source-archive links are separate from those six uploads.

GitHub normalizes the public DEB filename to `syspulse_3.0.0.alpha1_amd64.deb`; its internal Debian version remains `3.0.0~alpha1`. The canonical `SHA256SUMS` matches the public filenames. `SHA256SUMS-build-names.txt` preserves the original local build filenames separately. Use the canonical checksum list for downloads.

The SysPulse application checkpoint `c2150885c82bb202df8b82f6da760cc41fcd4f99` passed all 24 regression suites in an isolated QEMU VM. The maintained source retains the inherited tools and legacy applications. The source synchronization fallback was verified against the exact local Git tree; it does not replace VM validation with hosted CI.

Native DEB, executable ZIP and TGZ archives were produced in that VM, checked for version, executable layout, documentation and private build-path exclusion. They target **Debian 13 x86_64**, with libc6 >= 2.41 and Qt >= 5.15.15. These are not Mint/Ubuntu packages. Clean package-manager installation, upgrades, removal and desktop integration remain unverified for this alpha.

A separate portable test preview passed recursive bundled-loader dependency checks and extracted-file checksum/version verification. Its runtime notices are included, but exact third-party source-version provenance remains incomplete. Keep broader bundled-runtime redistribution gated on that provenance; native packages and the corresponding application source do not bundle those runtime libraries.

See [executed validation](SYSPULSE_VALIDATION.md) and [download guidance](SYSPULSE_DOWNLOADS.md). An alpha label permits exploratory testing with these explicit limits; it is not stable, release-candidate, full XFCE, PolicyKit or hardware certification. Publication metadata and digests were checked independently of local package creation.

GitHub Actions and CircleCI remain disabled. Manual VM packaging and source synchronization use no hosted workflow.

## 2.4.0-beta.1: source available, binary publication blocked

The integrated Task Manager source is merged at `a551dfa5d1a2f6506e5d40b992197ca7156a9d53`. It adds main/resource sidebars, first-class Startup apps and Services, separate service startup/runtime states, search and confirmed restart support.

Executed evidence:
- [Pre-release VM run](https://github.com/sudipdasin/tux-steward/actions/runs/44953839512): all 19 suites and package/upgrade/installed-GUI/removal checks passed on Ubuntu 22.04/GCC Release and Ubuntu 24.04/Clang Debug.
- [Tagged pipeline](https://github.com/sudipdasin/tux-steward/actions/runs/44954202865): Ubuntu 22.04 passed. Ubuntu 24.04 passed build/tests and package verification but later failed an historical-package download with curl exit 28 (connection timeout). The final packaging/upload job was skipped.
- GitHub release metadata currently contains zero binary/checksum assets for 2.4. Source archives are not executable downloads.

The timeout hardening committed after the tag adds connection, transfer, retry-budget and step limits to all eleven historical-DEB upgrade checks. It preserves checksum verification and all release gates. This workflow change has not been executed on a VM. No new GitHub Actions or CircleCI run was requested during this continuation because CI usage is restricted.

## Available verified binaries

[2.3.0-beta.1 downloads](https://github.com/sudipdasin/tux-steward/releases/tag/v2.3.0-beta.1): DEB, executable ZIP, TGZ and SHA256SUMS are uploaded. This version includes CPU/per-core, RAM, individual disk and network graphs; startup/services integration from 2.4 is source-only until its packaging gates pass.

## Remaining work

The 2.4 status above is historical. Continue current SysPulse verification in an isolated local VM without GitHub Actions or CircleCI. Do not replace a historical tag or describe the blocked 2.4 release as a verified executable release. Physical hardware, real PolicyKit prompts and Wayland remain unvalidated. Startup/service action regressions use isolated fixtures.
