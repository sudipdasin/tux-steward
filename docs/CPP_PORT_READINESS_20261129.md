# C++ port and development readiness

> Superseding native development checkpoint: [3.2.0-beta.1 validation](NATIVE_DIAGNOSTICS_VALIDATION_20261130.md), 30 November 2026. Fifteen utility-backed checks now use direct compiled kernel readers. The native runtime finding below remains valid; the newer beta is merged, tested and [publicly published](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1), with its tag and all six assets independently verified.


Audited 29 November 2026 against maintained source `e9ca471a39ade3a65db5302fd0ac4741322a0906` and published application `3.1.0-rc.2` (`d64f64a36038946cce8cd1f11577232fb9cb7e77`).

**The original Python application's runtime port is complete. Native C++ development can continue from main. No current port, build or active-branch merge blocker was found.** Stable hardware/authorization certification and unfinished roadmap features are separate work.

## Port evidence

| Original Python component | Current implementation |
| --- | --- |
| Tk application, tool selection, review, worker updates and export | C++17/Qt Widgets windows, toolbox, reports and history |
| `core.py` catalog, dependency checks, search and execution control | `src/core.cpp` and native capability/management modules |
| `runner.py` subprocess handling, streaming, output bound and timeout | `src/runner.cpp`, POSIX argument-vector spawning, pipes/poll and lifecycle guards |
| Python application entry point | Compiled `syspulse`, `syspulse-diagnostic` and compatibility entry points |
| Original action catalog | **25/25 retained** with matching argument vectors and changes/admin/X11 safety flags; current catalog has **57** actions |

The old Python 0.1.1 catalog was inspected statically from the preserved pre-C++ history. Its AST was parsed without importing or executing it, and compared against the maintained C++ initializer. No original action, argument vector or safety flag was missing or changed. This comparison is source inspection, not a new runtime test or proof of every hardware interaction.

All 29 application files under `src` are C++; application headers are C++. CMake declares CXX/C++17 and links Qt5/system libraries. The maintained tree has no tracked `tux_steward` Python package or `pyproject.toml`, and no Python embedding/interpreter call was found in application sources. The verified native runtime archive contains five 64-bit x86-64 ELF programs and no `.py` or `.sh` files. The DEB has no direct Python dependency.

Some native C++ workflows invoke installed Linux utilities such as `lsblk`, `systemctl`, APT and optional third-party tools. Those programs can have their own language/runtime dependencies. Reimplementing every OS utility inside SysPulse is not part of completing the application port. Likewise, implementing every operation from the uploaded legacy administration scripts is a separate feature/safety scope; see [source decisions](SOURCE_INTEGRATION_20261129.md).

Project Python files and shell launch/build scripts are development, validation, VM or packaging tools. They are not the shipped application's implementation. Five ignored generated Python bytecode files left by the old checkout were moved outside the active checkout; no tracked source or user configuration was removed.

## Current development status

| Area | Audited status |
| --- | --- |
| Maintained main and active source-integration branch | Same revision at audit start; no divergence |
| Working tree and merge index | Clean; no unmerged index entries |
| Reported repository work | No open GitHub issues or pull requests at the audit snapshot |
| Application revision | Application/header/test/asset/CMake files unchanged from the verified release |
| Latest full execution record | **31/31 regression suites passed**, with 268 source-tool checks per installed target |
| Supported test matrix | Same DEB passed Ubuntu 22.04/24.04 userspace upgrades, byte checks, XFCE launch, removal and reinstallation |
| Publication | Published pre-release, exact tag target and all six asset names/sizes/server digests still match the receipt |
| Source and release write routes | Connected GitHub source operations and authenticated release uploads worked; missing CLI-push credentials have an established alternative |

See [executed validation](SOURCE_INTEGRATION_VALIDATION_20261129.md) and [publication receipt](releases/3.1.0-rc.2.json). This audit did not rerun the unchanged application suite: it inspected source/history, branch state, current release metadata and retained execution evidence. No hosted CI was triggered. The current follow-up changes documentation and workspace housekeeping only.

Stale 2.4 beta/CI instructions are now explicitly marked historical. Current milestone documentation uses the actual `3.1.0~rc2` Debian version. Historical releases remain immutable; repository documentation corrections do not retroactively alter their embedded documents.

## Remaining gates and feature work

| Work | Effect on continued development |
| --- | --- |
| Physical Linux Mint 22.3 XFCE validation, including the owner's constrained hardware profile | Required evidence before claiming that hardware is certified; does not block C++ development |
| Real system-service authorization and PolicyKit allow/deny/cancel paths | Required before promoting affected Experimental administrator workflows; the real user-timer workflow is already verified |
| Optional `iostat`, `pidstat`, `lsof`, `lsusb` execution with those programs installed and suitable devices | Their absence/failure paths passed, but real optional-tool measurements remain unverified |
| Wayland and additional desktop/distribution coverage | Unsupported/unverified targets must remain labeled; XFCE-first development can proceed |
| Signed automatic update installation | Unfinished feature; the implemented checker only reviews releases manually |
| Broader repair/tuning, recovery-safe input changes and managed Wine prefixes | Separate roadmap work with scoped review and verification; not missing pieces of the original Python runtime |

No open issue count or passing test record proves the absence of latent defects. Continue small native C++ batches from the maintained main, preserve existing functionality, and run the affected checks inside a real isolated VM. Keep GitHub Actions and CircleCI disabled. These boundaries permit full ongoing development while retaining honest release and support labels.
