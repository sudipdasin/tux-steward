# SysPulse

> Current development checkpoint (30 November 2026): **3.2.0-beta.1** adds 15 direct C++ kernel diagnostics, a native inspection CLI and three reviewed presets. All 34 suites and both VM install matrices passed; real user timers and controlled PolicyKit allow/deny/cancel passed. The [public beta release](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1) is published; its tag and all six server sizes/SHA256 digests were independently verified in the VM. See [executed native validation](docs/NATIVE_DIAGNOSTICS_VALIDATION_20261130.md).

**XFCE-first Linux system tools · native C++17 / Qt5 · free and open source**

SysPulse brings performance monitoring, startup and service management, desktop tools, and reviewed maintenance workflows into one white-and-crimson interface. It is the next major generation of the Tux Steward codebase, with the existing tested foundation retained.

Current development milestone: **3.2.0-beta.1**. This is experimental software. Read [the maintenance guide](docs/SYSPULSE_RC1.md) and [the source integration](docs/SOURCE_INTEGRATION_20261129.md) for supported workflows and remaining limits. Published alpha downloads below are older immutable builds.

The original Python application runtime is fully ported to C++17/Qt5. See [the current development-readiness audit](docs/CPP_PORT_READINESS_20261129.md) for retained functionality, verified evidence and remaining release-certification work.

The candidate retains [manual release checks and trusted XFCE launchers](docs/SYSPULSE_ALPHA3.md), adds reviewed cleanup/recovery and read-only scheduling, and expands the dependency audit to 57 tools. The [alpha.3 validation](docs/SYSPULSE_ALPHA3_VALIDATION.md) is historical evidence for that earlier release, not a test receipt for this candidate.

## What works in this milestone

- Overview with live CPU, memory, disk, and network values and direct tool navigation.
- Detailed 60-second monitoring histories, dynamic per-core views, memory/swap detail, disk and network selectors, and 1/2/5-second sampling with pause/resume.
- Process list/tree, inspection, sorting, and identity-checked same-user end/force-stop controls.
- Startup applications with source/state filters, per-user overrides, restore/undo safeguards, and session applicability.
- Service runtime and startup state, user/system scope, filtering, selected-unit inspector, dependencies, journal access, reviewed actions, and activity history.
- Fifty-seven reviewed catalog tools: all 35 prior tools plus 22 diagnostics from the supplied Computer Maintenance sources.
- Responsive task execution, bounded output, read-only cancellation, local reports, and a separate Experimental area for settings-changing catalog tasks.
- Protected native XFCE settings launchers, interface inspection with local addresses hidden by default, timer inspection, and startup recovery entry points.
- Manual release checks with explicit review, bounded HTTPS metadata and no automatic package installation.
- On-demand availability auditing and missing-dependency search for all 57 catalog tools, with inspection that does not execute them.

The interface follows the selected **Precision** identity, **Observatory** monitoring depth, and **Forge** management layout. See [the UI specification](docs/SYSPULSE_UI_SPECIFICATION.md).

## Testing and installation

The [3.2.0-beta.1 testing release](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1) contains a native amd64 DEB, executable ZIP/TGZ, corresponding application source, verification evidence and checksums. All six uploads and the exact tag target were independently verified. Read [the validation record](docs/NATIVE_DIAGNOSTICS_VALIDATION_20261130.md), [download guidance](docs/SYSPULSE_DOWNLOADS.md) and [publication receipt](docs/releases/3.2.0-beta.1.json).

All 34 regression suites passed. The same final DEB passed rc.2 upgrades, installed-byte comparison, configuration preservation, real XFCE desktop-entry launch, removal and reinstallation on Ubuntu 22.04 and 24.04 userspace in isolated VMs. The build uses Ubuntu 22.04 runtime libraries. These guests use a separate Debian kernel; actual Mint 22.3 hardware and stock Ubuntu kernels remain unverified.

```sh
sudo apt install ./syspulse-3.2.0-beta.1-x86_64-ubuntu-22.04.deb
```

Open SysPulse from the desktop menu as your normal user, or run `syspulse`. Native packages use system runtime libraries and include the fixed diagnostic helper plus the three compatibility applications. Removal retains personal settings, reports and recovery data. Disable an enabled diagnostic timer before uninstalling. The legacy setup wizard manages its original compatibility programs.

The [published alpha.3](https://github.com/sudipdasin/tux-steward/releases/tag/v3.0.0-alpha.3) and earlier downloads remain immutable historical builds. Debian-13-only alpha.1 packages must not be installed as Mint/Ubuntu packages. Full hardware, login, PolicyKit and Wayland certification remains open; settings-changing catalog workflows stay Experimental.

## Build and verify in a VM

Use an isolated real VM. The reproducible local harness is documented under [tools/vm](tools/vm/README.md). Inside a compatible VM with CMake, a C++17 compiler, Qt 5.15 Core/Widgets/Network development files, and standard Linux utilities:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/syspulse --version
```

CTest includes inherited regression coverage and new parser/rate, management, tool workflow, navigation/search, report privacy, and install-layout checks. GUI tests use a virtual/offscreen display inside the VM. This does not substitute for full XFCE, PolicyKit, hardware, or cross-distribution testing.

CPack supports DEB, executable ZIP, and TGZ. Debian dependency generation normally uses installed package metadata. If that metadata is absent, configuration requires an explicit verified dependency list; it must never silently produce a dependency-free DEB. `tools/create-portable-bundle.sh` creates the separate bundled-runtime archive inside a VM and stops when required dependency notices are missing.

**GitHub Actions and CircleCI remain disabled indefinitely unless Sudip Das explicitly approves them again.** Their former definitions are archived in [ci/disabled](ci/disabled/README.md). No hosted workflow is required for local VM validation or packaging. Do not dispatch archived workflows or assume an old release event is safe on another branch.

## Scope, privacy, and feedback

There is no telemetry, automatic report upload, automatic cleanup, or background self-update. Opening a page does not perform maintenance. Actions are reviewed in-app, and reports default to summaries that omit command lines and raw diagnostics. Detailed output is local and may contain machine identifiers or filesystem paths: review it before sharing.

Reviewed thumbnail cleanup/recovery, persistent summaries and fixed read-only diagnostic schedules are implemented in the candidate. Broader cleanup categories, snapshots, antivirus integration and general configuration rollback remain future work. Recovery is limited to explicitly supported saved states; a completed check is not a comprehensive security or health guarantee.

Use **Settings & help → Report a problem** or [open an issue](https://github.com/sudipdasin/tux-steward/issues/new/choose). Nothing is submitted automatically. Include the application version, distribution, XFCE/session type, steps, and whether the issue involved Experimental. Keep confidential details out of public issues.

Developers can start with [CONTRIBUTING.md](CONTRIBUTING.md), [AGENTS.md](AGENTS.md), the [project blueprint](docs/PROJECT_BLUEPRINT.md), the [UI specification](docs/SYSPULSE_UI_SPECIFICATION.md), and the [milestone scope](docs/SYSPULSE_MILESTONE.md). Verified fixes are inherited through shared source and regression tests; historical release archives do not update themselves. [Historical Tux Steward notes](docs/TUX_STEWARD_HISTORY.md) are retained separately.

Developed by **Sudip Das**. Licensed under [GNU GPL version 3 or later](LICENSE).
