> **تحویل جدید Windows Beta:** Installer واقعی از commit `5e631b1` ساخته شد و [اجرای 47631010766](https://github.com/TarikhShow/XMP/actions/runs/47631010766) موفق است. کامپایل native، نصب، اجرای Shell/IPC و uninstall smoke PASS شدند؛ gameplay و upgrade/rollback هنوز تأیید نشده‌اند. **[دانلود و راهنمای نصب](WINDOWS-TEST-HANDOFF.md)**. گزارش قدیمی زیر برای سابقه حفظ شده و موارد BLOCKED آن را نباید وضعیت فعلی ساخت تلقی کرد.

> **Current pre-push review:** [PUSH-AUTHORIZATION](PUSH-AUTHORIZATION.md). Local merge `d427637` now preserves origin `52a9f70` as ancestry without changing the reviewed Beta tree; missing historical f6b038b/baseline objects remain unverified. All workflows are manual-only. No push/dispatch performed. Earlier mission results below are preserved as historical evidence.

# Windows blocker closure — current mission

Date: 2026-12-05. **PARTIALLY READY**. No executable RC or installer has been produced in this environment.

## Source provenance (important correction)

Requested previous checkpoint: `f6b038b`. On mission entry, actual HEAD was `6eb46c4a0d54fcf4b0dc783ba560d52d7d51bd8c` on `arena/9b9dce2f-xmp`, and only README.md was tracked. Beta source, assets and reports were present as untracked workspace files. `git cat-file -t f6b038b` could not resolve the object. Therefore the old commit could NOT be cryptographically confirmed in this checkout. No history rewrite, reset, clean or deletion was used.

The supplied workspace was preserved as local commit `560a23c` before remediation. Its initial tests passed 28/28. Previous reports/checkpoint identifiers remain historical context, not claimed ancestors of the current HEAD. New work continues on the mandated current branch.

## Security closure

See [per-package review](DEPENDENCY-REVIEW.md) for all 12 original findings, installed versions, affected/fixed boundaries, scope/reachability and compatibility decisions. Full raw advisories are retained.

- **CLOSED:** tar High (`7.5.24` → `8.1.3`); minimatch Moderate (`9.0.9` / `10.2.6` affected consumers → `11.0.10`; unaffected legacy minimatch 3 remains).
- **OPEN:** 10 Moderate package findings in glob/asar/rimraf/temp and ancestor packaging tools. No suppression or blanket major downgrade.
- Final full lockfile audit: **0 High, 10 Moderate, 0 Low, 0 Critical**.
- Production-only lockfile audit: zero findings. That does not certify native binaries or installed application security.
- Node build baseline >=22.12.0; CI pinned 22.22.3. Existing Electron and builder versions unchanged.
- Clean `npm ci --ignore-scripts` succeeded. The Electron download/postinstall was intentionally NOT executed by that command. Regression tests exercise actual installed tar create/extract, builder FileMatcher and asar roundtrip APIs.

## Actual Windows architecture and prerequisites

Pinned engine source: `multitheftauto/mtasa-blue@1872235d9331ad74ba7f57de49e8346a55580be6`.

- Host/Installer/Electron target: **Windows x64**.
- GTA/engine client modules: **x86**. `Client/core/premake5.lua` explicitly excludes non-x86 Client Core. Upstream x64 matrix is not evidence of a usable x64 GTA client.
- Runner: `windows-2025-vs2026`, matching pinned upstream workflow; Visual Studio 2026, v145 C++ toolset (14.5x), C++23, x86/x64 tools, Windows SDK.
- `scripts/windows-preflight.ps1` discovers actual MSBuild/vcvars and SDK headers, fails if required tools are absent, and reports versions/paths without dumping environment variables. Script is prepared but NOT RUN locally (PowerShell unavailable).
- Node 22.22.3/npm comes from setup-node; npm ci installs locked dependencies. Electron 45.6.1/build-tools downloads need outbound GitHub/registry access on the runner. Current sandbox only installed JS dependencies with scripts disabled.
- Pillow 12.0.0 is pinned for branding. Premake executable and vendor sources come from pinned upstream.

### Native/data downloads and cache boundaries

Inspected pinned `utils/buildactions` source via GitHub; downloaded source only, not binaries.

| Component | Pinned source policy / location | Status |
|---|---|---|
| DirectX SDK | `mirror-cdn.multitheftauto.com/bdata/DXFiles.zip`, cache `upstream/utils/DXFiles`, key dxfiles-0001 | Existing upstream cache policy retained; independent archive digest not available/verified. Supply-chain gap OPEN |
| CEF windows32 | 152.0.5+gb129680+chromium-152.0.7977.54, SHA-256 ad0a3de19a23791cdbeb7eea11ad3af4e2216ea818f047d24c9114c721661c2f; spotifycdn download, vendor/cef3 cache | Upstream checksum logic inspected, actual download NOT RUN |
| Engine data/net binaries | install_data from upstream Shared/data and mirror-cdn bdata (net.dll/netc.dll etc.) into Bin | Mutable remote assets; generated final manifest does not independently authenticate original downloads. Supply-chain gap OPEN |
| Discord RPC | v3.4.3 archive, upstream pinned SHA-256 dacfcf9ac6f005923eef55b4e41f0e46dc64f7a25da88e00faeef86e8553f32f | Upstream checksum logic, NOT RUN |
| RapidJSON | v1.1.1 archive SHA-256 3d638ad2549645a4831e8e98cf7b919f191de0d60816e63e1d5aa08cd56e6db8 | Upstream checksum logic, NOT RUN |
| Unifont | v16.0.04 SHA-256 6b18fdcf0f61f3df2e61db9737af6de9f37048ec93083621d41504ebf8cb18f4 | Upstream checksum logic, NOT RUN |
| Electron / NSIS helper binaries | Existing electron/get and builder tool caches (runner defaults); no custom mirror | Native downloads NOT RUN locally |

These hostnames are not all allowed from this Linux sandbox. No bypass was attempted; a hosted Windows runner needs normal outbound access. No game files or GTA are bundled.

## Build pipeline improvements (prepared, not executed)

- All build workflows are manual artifact-only with read-only repository permissions. Legacy build source remains, but its automatic triggers and public Release creation were removed locally. Installer compile-only workflow remains explicitly dummy-only.
- Desktop dependency tests and High-severity audit gate run before expensive engine downloads/build.
- Avoid upstream `win-build.bat`, which can finish via pause/labels without reliably propagating all failed prerequisite codes. Explicit premake actions and MSBuild invocations each check exit code.
- Native header smoke: compile `engine/test/bridge-emitter.cpp` with real MSVC x86; send frames to actual Windows named pipe; assert PID/events/sequence/token stripping. This is NOT full engine/game validation even if it passes later.
- Generate exact engine manifest after compose; existing launch/build integrity gates retained.
- NSIS custom removal macro generated from actual afterPack payload, not an installed file list. Only owned filenames are deleted; directories are removed nonrecursively. Unknown files are intentionally left. Missing generated include fails NSIS compilation rather than falling back to recursive deletion.
- Disposable-runner silent install/uninstall smoke is prepared; it verifies expected payload and preservation of an unknown file in the target directory. It refuses to run unless GitHub Actions identifies a github-hosted runner with a runner-temp directory (self-hosted execution is rejected). **It has NOT been executed.** It does not prove AppData retention, UI shortcuts, limited-user/UAC, upgrade or interruption recovery.
- Installer SHA256SUMS and engine/native-smoke/installer-smoke evidence are uploaded separately. Normal text MSBuild log is retained; binary environment-capturing binlogs are not enabled. No tokens/secrets are passed as build arguments or dumped.

## Bridge technical review

Hooks were revalidated against all three freshly downloaded pinned source files. Repeat application and source-anchor drift are rejected. New work did not change the protocol or claim native success.

Review confirmed: session/token checks, protocol v1, source/epoch/monotonic sequence, frame bounds and PID pinning; Connected accepted only from game-source world-ready hook. Normal exit intent still requires OS PID death; lost heartbeat stays unknown/locked; bootstrap exit is not GTA exit. Generic core SetConnected remains Loading only. Version mismatch in a frame is rejected; it cannot report EngineReady. Manifest bridge version is checked before launch. Full native API, DLL ODR/environment inheritance and GTA PID handoff remain unproven until Windows execution.

No C++/Win32 compiler, SDK, Wine, PowerShell or NSIS exists locally. Linux g++ alone cannot compile the real windows.h header. **Patch PASS ≠ native compile PASS ≠ game PASS.**

## Current results

| Test / acceptance | Result | Scope |
|---|---|---|
| Node unit/integration/security/storage/provider/repair | PASS (31 tests) | Real local sockets, child simulator and temporary filesystem; no GTA |
| Security dependency compatibility | PASS | Actual locked JS modules/archive APIs; Windows packaging pending |
| Ownership inventory/removal macro | PASS | Linux generator tests; no NSIS compile/runtime |
| Renderer | PASS | Chromium, synthetic IPC; RTL/LTR, 7 routes, Lite/Premium, Reduced Motion, Favorites, state changes |
| Workflow YAML and static policy | PASS | Parse/contract tests; not hosted execution |
| Pinned hook contracts | PASS | Actual source anchors; not native compile |
| Full dependency release gate | FAIL / OPEN | 10 Moderate remain; High gate clean |
| Distribution command | BLOCKED, exit 2 | Missing Windows/MSVC + composed engine/core.dll/manifest |
| Native emitter, full engine build | BLOCKED | Prepared Windows workflow only |
| Installer generation / install / uninstall | BLOCKED | Prepared test, not executed |
| Actual Electron boot, game/2 servers | BLOCKED | No Windows/GTA; browser fixture is not substitute |
| Update install/rollback | BLOCKED | Install deliberately gated; full rollback absent |
| Windows crash/interruption/UAC/disk-space/shortcut matrix | NOT RUN | Requires real candidate/VM |
| CPU/RAM | Informational parser microbenchmark only | No Electron/game/low-end or idle acceptance |

Existing offline Repair remains operational in real temporary-filesystem tests; it is not a Windows repair certification or full rollback. Existing settings/Favorites persistence tests pass; Windows upgrade preservation is not proven. UI source/design preserved. No weak-hardware performance claim.

## Next user action that actually unblocks Windows

Either:

1. **Explicitly authorize push of this branch only and execution of the artifact-only Desktop workflow**; then inspect actual build failures/diagnostics, iterate on this branch and download installer artifacts. No public Release or tag is needed or authorized by that build permission.
2. Transfer the source ZIP to a controlled Windows x64 VM with VS2026/v145/SDK and execute the prepared pipeline there; return build/native/installer logs. Then use legitimately installed GTA for manual launch and two ordinary public-server sessions.

Do not dispatch the old remote workflow assuming it contains these local protections. Workflow edits cannot take effect on GitHub without upload. No push, remote mutation, workflow dispatch, tag or Release was performed in this mission.

## Local checkpoints and deliverables

- `560a23c`: preserve supplied workspace (not a reconstruction of missing historical Git objects).
- `b16a634`: targeted dependency remediation and per-package review.
- `0d1821e`: fail-closed Windows build/tests and owned-file uninstall implementation.
- `186c731`: preserve mutable engine defaults and failed native/installer evidence.
- Final documentation/evidence checkpoint recorded by `artifacts/handoff.json` after packaging.

`artifacts/XMP-2.1.0-beta.1-source.zip` and companion SHA-256/handoff metadata are regenerated from the final clean source commit. **SOURCE ONLY, not Windows Installer or executable RC.** See evidence/closure for mission-specific results; earlier evidence remains historical.
