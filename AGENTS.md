# SysPulse project instructions

SysPulse is an XFCE-first native C++ Linux system/administration suite built on Tux Steward. The approved UI is Precision (white/crimson, concept 1), using Observatory monitoring depth (3) and Forge service table/inspector/activity organization (5). Read docs/SYSPULSE_UI_SPECIFICATION.md before UI changes.

- The owner expanded standing release-publication authorization to **all current and future projects/releases** on 30 November 2026, superseding the earlier project-only instruction of 26 November. See docs/GLOBAL_RELEASE_AUTHORIZATION_20261130.md, docs/PROJECT_BLUEPRINT.md and docs/RELEASE_POLICY.md. After required verification, commit and publish the appropriately labeled release, including tags, binary/source/evidence/checksum uploads and release-link updates, without routine per-release approval. Keep validation, privacy, provenance, cost/credential rules and CI restrictions in force; honor any platform-enforced confirmation.
- Do not run or trigger GitHub Actions or CircleCI unless the developer explicitly approves them again. Their definitions are archived under ci/disabled. Source commits use `[skip ci]`. Do not publish tags or release events that could invoke old workflows on other branches.
- Build and verify applications, installers, system mutations and regression tests in a REAL isolated VM. An offscreen display may run inside that VM; a container or chroot alone is not a VM. Host-side source inspection and editing are allowed. Use tools/vm for the documented local harness.
- Preserve every validated feature through shared source and regression tests. Reuse audited Tux Steward modules; do not silently remove inherited capabilities or import unrelated private/Pro code.
- Keep machine-identifying information, private paths, personal logs and local configuration out of source, public fixtures, screenshots and release artifacts. Developer credit remains Sudip Das.
- Opening the app, navigating, inspecting a result or exporting a summary must not start maintenance automatically. System changes require an explicit scoped in-app review. Use fixed argument vectors, never shell-interpolated commands.
- Keep settings-changing catalog workflows in Experimental until their supported environments are verified. State runtime capability limits honestly. Never treat test fixtures or generated UI mockups as proof of real functionality.
- No telemetry or automatic uploads. Reports default to redacted summaries; raw details require fresh opt-in. Never promise universal undo or retroactive updates to historical release artifacts.
- Separate UI, collectors, planning, execution and reports. Use C++17 and the existing Qt foundation. Development tooling is separate from application runtime.

- For new Computer Maintenance sources, inspect and hash/deduplicate reference inputs, map useful functions to guarded native workflows and document deferred behavior. Never execute uploaded all-in-one maintenance scripts as an ingestion step or copy private logs/configuration into source. Start from the current remote main and the latest handover; old local worktrees may predate the maintained release.


## Standing central backup policy (2026-12-01)
The [central backup blueprint addendum](docs/CENTRAL_BACKUP_POLICY.md) is binding for repository and workspace recovery, reconciliation, merges and releases. Maintain verified local and centralized private online recovery copies. Existing stricter security and CI restrictions remain binding. Actual backup automation and upload verification are separate implementation gates.


<!-- masterci-fleet-policy:v1 -->
## Maintainer governance preflight
For owner-authorized maintenance, retrieve the current canonical fleet standing instructions and machine-readable policy from the maintainer's approved private governance workspace before planning, testing, setup, repair, or deployment. Record the policy version and exact source revision; preserve stricter local security and release rules. Do not expose private infrastructure, credentials or policy details. If access is unavailable, stop the affected privileged operation; ordinary public contributions follow this repository's public guidance. No automatic execution or release is authorized.
<!-- /masterci-fleet-policy:v1 -->
