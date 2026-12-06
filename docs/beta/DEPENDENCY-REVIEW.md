# Dependency finding review — blocker closure

Date: 2026-12-05. Registry audit of lockfile, before and after; no suppressions and no force-fix.

**12 original package findings → 10 Moderate remaining, 0 High, 0 Low, 0 Critical.** Tar and minimatch findings closed by dependency changes. These are package-level findings, with multiple underlying advisories, not 12 independent CVEs. Production-only lockfile audit reports zero. This does not certify native binaries, Electron, or the supply chain.

Direct product dependencies unchanged. Electron 45.6.1 and electron-builder 26.18.0 unchanged. Node build minimum raised to >=22.12.0 (CI pinned 22.22.3) to make the tar 8 requirement explicit. All installations in this sandbox used npm ci --ignore-scripts: valid lockfile installation, NOT an Electron binary download/runtime test.

## @electron/asar — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `3.4.1`; after: `3.4.1`.
- Audit affected range: `3.2.1 - 4.3.1`.
- Fixed boundary: Current 4.3.4 with glob >=14.0.6.
- Type: Inherited glob issue.
- Scope: development/build only; not production runtime.
- Reachability: Packaging creates asar, reachable and covered by roundtrip test. App runtime reads Electron archives without running Node glob crawler.
- Compatibility/remediation: Retain pinned 3.4.1: builder 26 explicitly pins it. 4.x is ESM/Node22 API migration; not substitute blindly before full packaging regression.

## @electron/universal — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `2.0.3`; after: `2.0.3`.
- Audit affected range: `1.3.2 - 3.0.3`.
- Fixed boundary: Current 3.0.6 with modern asar/glob resolution.
- Type: Inherited asar issue (previous minimatch issue fixed by scoped override).
- Scope: development/build only; not production runtime.
- Reachability: macOS universal packaging, not Windows NSIS. Still installed by builder.
- Compatibility/remediation: 3.x major follows ESM asar migration; no reason to force a macOS tool migration in this Windows blocker mission.

## app-builder-lib — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `26.18.0`; after: `26.18.0`.
- Audit affected range: `24.13.4-alpha.0 - 27.0.0-alpha.15`.
- Fixed boundary: Current stable 26.18.0 still pins affected asar tree.
- Type: Inherited asar/universal/Squirrel findings; own minimatch path remediated.
- Scope: development/build only; not production runtime.
- Reachability: Actual Windows NSIS/asar packager; not runtime.
- Compatibility/remediation: No builder major upgrade/downgrade used. Native build remains required.

## dmg-builder — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `26.18.0`; after: `26.18.0`.
- Audit affected range: `24.13.4-alpha.0 - 27.0.0-alpha.15`.
- Fixed boundary: Current stable 26.18.0 inherits builder findings.
- Type: Inherited app-builder-lib issues.
- Scope: development/build only; not production runtime.
- Reachability: macOS DMG only; not current Windows target.
- Compatibility/remediation: Do not mistake unreachable DMG target for clean installed build supply chain.

## electron-builder — OPEN

- Severity: moderate; direct.
- Installed/resolved before: `26.18.0`; after: `26.18.0`.
- Audit affected range: `19.25.0 || 24.13.4-alpha.0 - 27.0.0-alpha.15`.
- Fixed boundary: Latest stable 26.18.0 still has affected tree.
- Type: Inherited build dependencies, not separate application vulnerability.
- Scope: development/build only; not production runtime.
- Reachability: Direct dev dependency; invoked by npm run dist.
- Compatibility/remediation: Retained current stable; npm audit suggested 24.13.3 major downgrade not accepted as safe remediation.

## electron-builder-squirrel-windows — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `26.18.0`; after: `26.18.0`.
- Audit affected range: `24.13.4-alpha.0 - 27.0.0-alpha.15`.
- Fixed boundary: No fixed stable tree verified; current builder 26.18.0.
- Type: Inherited electron-winstaller issues.
- Scope: development/build only; not production runtime.
- Reachability: Squirrel optional target tooling, not XMP NSIS target.
- Compatibility/remediation: No direct compatible stable fix known.

## electron-winstaller — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `5.4.0`; after: `5.4.0`.
- Audit affected range: `>=3.0.0`.
- Fixed boundary: No complete fix via current 5.4.4: retains asar ^3.2.1/temp ^0.9.0.
- Type: Inherited asar/temp issues.
- Scope: development/build only; not production runtime.
- Reachability: Squirrel.Windows packaging, not selected NSIS target. Not shipped as runtime.
- Compatibility/remediation: Patch update alone does not remove findings; forced transitive APIs unsafe.

## glob — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `7.2.3`; after: `7.2.3`.
- Audit affected range: `<=14.0.5`.
- Fixed boundary: 14.0.6.
- Type: Absolute ignore pattern bypass when root/cwd contains braces (GHSA-c6wh-w8c3-cv3g).
- Scope: development/build only; not production runtime.
- Reachability: Reachable via asar createPackage crawl and legacy rimraf cleanup. Static XMP packaging uses controlled paths and no such absolute ignore rule identified; exploit not reproduced, not declared impossible.
- Compatibility/remediation: NOT overridden: asar 3 promisifies callback-style glob; glob 14 is promise-only, so a blind override can hang packaging.

## minimatch — CLOSED_BY_UPDATE

- Severity: moderate; transitive.
- Installed/resolved before: `10.2.6, 3.1.5, 5.1.9, 9.0.9`; after: `11.0.10, 3.1.5, 5.1.9`.
- Audit affected range: `7.0.0 - 11.0.7`.
- Fixed boundary: 11.0.10 (also avoids new low-severity cache issue in 11.0.6–11.0.9).
- Type: Globparts DoS / literal escape mismatch.
- Scope: development/build only; not production runtime.
- Reachability: Reachable in app-builder-lib FileMatcher (Windows packaging) and universal (macOS only). Config patterns mostly repository-controlled; malicious build input remains a risk.
- Compatibility/remediation: Scoped overrides only for builder/universal; older safe minimatch 3 consumers unchanged. Matching/import regression PASS; Windows packaging pending.

## rimraf — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `2.6.3`; after: `2.6.3`.
- Audit affected range: `2.3.0 - 3.0.2 || 4.2.0 - 6.1.3`.
- Fixed boundary: 6.1.4 with updated glob resolution.
- Type: Inherited glob issue.
- Scope: development/build only; not production runtime.
- Reachability: Legacy cleanup paths via temp/electron-winstaller; Squirrel is not the configured NSIS target. Installed tooling still contains it.
- Compatibility/remediation: NOT overridden: temp expects callable callback API and .sync; rimraf 6 exports object/promise API.

## tar — CLOSED_BY_UPDATE

- Severity: high; transitive.
- Installed/resolved before: `7.5.24`; after: `8.1.3`.
- Audit affected range: `<=8.0.1`.
- Fixed boundary: 8.1.3 (all reported ranges end below 8.0.2).
- Type: Archive symlink/path traversal, parser differentials, deadlocks and resource exhaustion; multiple advisories, not one exploit.
- Scope: development/build only; not production runtime.
- Reachability: Reachable in builder tool extraction (electronGet.js) and archive targets. Downloaded build tools are external input; compromised archives can attack build host.
- Compatibility/remediation: Targeted major override retains CJS extract/create APIs; Node >=22 required; archive roundtrip/import regression PASS. Full Windows build pending.

## temp — OPEN

- Severity: moderate; transitive.
- Installed/resolved before: `0.9.4`; after: `0.9.4`.
- Audit affected range: `>=0.8.4`.
- Fixed boundary: No fixed published temp release identified; latest 0.9.4 still uses rimraf ~2.6.2.
- Type: Inherited rimraf → glob issue.
- Scope: development/build only; not production runtime.
- Reachability: Squirrel temp/cleanup only; not a runtime import or configured NSIS target. Native path not exercised.
- Compatibility/remediation: No compatible package-only update; requires upstream adaptation/removal of optional Squirrel tooling.

## Evidence and residual decision

Raw audit/advisories/ranges: evidence/closure/audit-before.json and audit-after.json. Per-package machine-readable detail: dependency-review.json. Initial audit-generated fixAvailable is advisory advice, not a compatibility guarantee. Remaining findings are OPEN, not accepted-as-fixed or hidden by audit level. CI audit-level=high makes regressions fail while preserving visibility of Moderate findings; it is not a release waiver. Windows Beta publication remains blocked on review/remediation of this tree.

An intermediate minimatch 11.0.8 trial eliminated the original Moderate but introduced a reported Low; it was replaced with 11.0.10 before checkpoint. Final audit has no Low.

No latest-package override was applied to glob/rimraf because inspected callers depend on removed callback APIs. The next safe path is upstream builder/asar/temp migration or a separately reviewed, tested patch to those callers; replacing dependency metadata alone is not a safe closure.
