# XMP Phase 4 — real Windows build and IPC evidence

## Outcome

**Real Windows infrastructure was obtained and used.** This phase is not a repeat of the Linux-only Phase 3 result. Three complete Windows validation runs built the pristine upstream baseline, the XMP-patched engine and native control executable, and ran actual Windows named-pipe tests successfully. Binary inspection then found a duplicate export; the corrected rebuild also passed and its evidence is recorded below.

**No GTA launch, in-game rendering, actual-engine IPC session or public-server compatibility is claimed.** Those require an authorized interactive machine and legitimate supported GTA installation, neither supplied nor established here. There is no release/product-readiness approval.

## Git provenance and scope

- Actual starting HEAD, verified before changes: `a3c44e2f5584f02ac3e15471ea1bafa2abb9b4fd`; clean working tree. Both reported Phase 3 commits were present.
- Only branch used/pushed: `arena/9b9dce2f-xmp`.
- Real upstream pin: `1872235d9331ad74ba7f57de49e8346a55580be6`.
- First Windows validation source: `5c93f2de647f0ae5fe5641f3bdb228dfdd289d40`.
- Expanded test/evidence source: `e6896d46dad35171dd442340e123e6bde722f26f`.
- Export correction and final engine-validation source: `b24848574c9efe77a865250cfeb4d2d151c15835`.
- Final infrastructure checkpoint: `8e02e8eb91fb667da9b986f5213acd97f6ff51df`; workflow-policy tests updated at `0dd8a5d`.
- Subsequent commits repair artifact-evidence transport and extend workflow-policy tests; they do not change engine source. Final reporting commit is the commit containing this report: `git log -1 --format=%H -- docs/architecture/XMP-PHASE4-WINDOWS-VALIDATION.md`. Its resolved hash is also provided in the final session response; embedding a commit's own hash in its file is self-referential.
- No main modification, force-push, history rewrite, tag, release or product feature. Existing release jobs were explicitly skipped in every validation/collection run. No upstream source changes were required.

## Verified infrastructure and permissions

`gh auth status` confirmed working GitHub authentication. `gh repo view --json viewerPermission,defaultBranchRef` returned ADMIN/main, but this is not blanket integration scope: `GET actions/permissions` and `GET actions/runners` both returned **403 Resource not accessible by integration**. Thus self-hosted runner inventory could not be inspected; do not infer that no self-hosted machines exist. Repository secrets were not inspected or claimed.

Verified actions: current-branch push; workflow/run/check/artifact metadata reads; manual dispatch; actual execution on GitHub-hosted Windows; check annotation reads. No custom secrets are needed. Artifact collection uses only a job-scoped `github.token` with `contents:read, actions:read`; build jobs remain contents-read-only with checkout credential persistence disabled.

A direct dispatch of the new `validate-native-windows.yml` returned **404** because it was not registered on the default branch. Main was not changed to work around this. Instead, the existing registered `build-desktop.yml` gained an explicit opt-in `native_validation` input and invokes the branch-local reusable workflow. Default installer/release behavior is retained; validation and evidence collection exclude both original build/release jobs. Push does not auto-trigger any checked-in workflow.

### Actual runner and toolchain

- Runner label: `windows-2025-vs2026` (also used by pinned upstream's own Windows workflow).
- Observed image: `20261129.326.1`; OS `Microsoft Windows NT 10.0.26100.0`.
- VS developer environment: Visual Studio 2026, `v18.12.1`.
- MSBuild: `18.12.3.55912`.
- Toolset directory: `14.52.37025` / v145.
- Actual `cl.exe /Bv`: compiler **19.52.37029.0**; linker/dumpbin **14.52.37029.0**.
- Windows SDK selected in the x86 compiler environment: **10.0.26100.0**.
- Engine: Release/Win32, real premake solution, upstream C++23/PCH settings. Standalone native tools/tests: `/std:c++20 /EHsc`, tests `/UNDEBUG`, x86 vcvars.

Pinned upstream README requires VS2026 C++ desktop/MFC v145 and legacy DirectX SDK. Its `premake5.lua` selects v145; Windows CI uses the same runner and Win32 configuration. No `.gitmodules` exists at the pin: vendor inputs are checked in and additional dependencies are provisioned through upstream premake actions. The workflow installs CEF, data/network DLLs, Unifont and Discord dependencies and provisions/caches legacy DirectX. Actual core imports include `d3dx9_43.dll`, `XINPUT1_3.dll`, `pthread.dll` and Windows system DLLs. Import inspection is not proof of successful loader resolution in GTA.

External SDK/data mirrors and caches are still mutable dependencies. Recorded source pins, image/tool versions and binary hashes reproduce the recipe/evidence, not a guarantee of bit-for-bit deterministic rebuilding. No MinGW substitution or fake engine SDK headers were used.

## Runs and reproduction

| Run | Source / purpose | Result |
|---|---|---|
| [47665133440](https://github.com/TarikhShow/XMP/actions/runs/47665133440) | `5c93f2d`; initial baseline/patched/independent IPC | PASS, all three Windows jobs completed successfully |
| [47665876485](https://github.com/TarikhShow/XMP/actions/runs/47665876485) | `e6896d4`; expanded receipt/shutdown tests and evidence notices | PASS, all three Windows jobs completed successfully |
| [47667647781](https://github.com/TarikhShow/XMP/actions/runs/47667647781) | Read-only inspection of actual run-47665876485 artifacts | PASS; original duplicate export observed |
| [47667801149](https://github.com/TarikhShow/XMP/actions/runs/47667801149) | Repeated inspection; grouped annotations | PASS as execution, but individual annotation size still truncated output; not complete evidence |
| [47667788619](https://github.com/TarikhShow/XMP/actions/runs/47667788619) | `b248485`; corrected export + stricter export gate | PASS, baseline/patched/control/IPC; strict unique-export gate passed |

Commands actually used (each dispatch was followed by run monitoring and check/artifact inspection):

```sh
git push origin arena/9b9dce2f-xmp
gh workflow run build-desktop.yml --ref arena/9b9dce2f-xmp \
  -f native_validation=true -f publish_existing_beta=false
gh run watch <run-id> --exit-status --interval 30
gh run view <run-id> --json headSha,status,conclusion,jobs,url
gh api repos/TarikhShow/XMP/actions/runs/<run-id>/artifacts
gh api 'repos/TarikhShow/XMP/check-runs/<job-id>/annotations?per_page=100'
# Read-only Windows-side collection when Azure redirects are blocked locally:
gh workflow run build-desktop.yml --ref arena/9b9dce2f-xmp \
  -f evidence_run=<successful-run-id> -f native_validation=false \
  -f publish_existing_beta=false
```

Each baseline/patched job uses a fresh exact-pin checkout. `scripts/windows-native-validation.ps1 -Mode <baseline|patched> -Prepare -Output dist/native-validation/<mode>` invokes preflight, patch composition/source-copy checks, premake prerequisite installation, `vs2026`, MSBuild `/t:Rebuild /p:Configuration=Release /p:Platform=Win32`, and `compose_files`. Nonzero exits fail the job; no continue-on-error hides failures. Generated real core project inclusion of Runtime/Menu and game/core header equality are checked; actual engine build does not use fixture include directories.

The runner validates x86 PE32 headers for all six primary engine outputs and native tools/tests, dumps dependencies/exports, checks the required undecorated export, and records SHA-256 plus composed runtime inventory. Complete MSBuild console/file logs, `/Bv` outputs, PE dumps, generated core project, native executable output and binaries are uploaded with `always()` and retained for seven days. Artifacts are validation inputs, not a release or a complete GTA installation.

## Failures found and fixes

1. **Dispatch 404:** repaired using the registered manual workflow's reusable-workflow entry point, without modifying main.
2. **Local artifact/log downloads blocked:** GitHub redirected downloads to Azure blob hosts outside this sandbox's allowlist; the request failed with EOF. Artifacts themselves existed. A read-only Windows collector downloaded the actual artifacts and rehashed their actual binaries, then mirrored selected log evidence into GitHub checks. This is not a simulated build and does not bypass game licensing.
3. **Annotation transport limits:** GitHub truncated individual messages at 4096 characters; grouping large logs alone did not fix this. The collector now emits compact evidence in numbered <=3500-character chunks with a bounded notice count. Earlier partial inventories are labeled `annotation-excerpt.txt`, not valid complete JSON. Full original logs remain in artifacts. Local excerpts are not represented as full compiler logs.
4. **Actual x86 export duplication:** original patched dumpbin output contained two `XmpNativeObserve` name entries at the same RVA (`0018D530`) because both `__declspec(dllexport)` and explicit linker alias owned the x86 export. Required-name presence passed the original gate, but uniqueness was not checked. The x86 declaration now relies only on the explicit undecorated alias; other architectures retain dllexport. The runner now requires exactly one named export in patched mode and zero in baseline. No SDK vtable/server protocol/upstream source change was made. Original output retained under `evidence/phase4/patched/collected-core-exports.log`; corrected output is under final evidence.
5. **Local workflow-policy regressions:** first post-infrastructure launcher test run returned 39/41; the two strict policy tests still expected exactly two jobs and only workflow_dispatch. Updated them to explicitly allow only this manual reusable-workflow path, verify read-only collector permissions, preserve pinned-action/no-credentials/no-auto-push rules and release guards, and require independent non-skippable Windows IPC. Final local result: **42/42**. Original failures preserved, not erased.

Neither original full MSVC build failed compilation/linking. There was no reason to patch upstream to resolve historical Linux cross-compiler errors. Shared upstream warnings remain warnings, not hidden failures.

## Actual Windows IPC scope and output

**PASS at Windows transport/test scope; simulated engine handler.** These executables use real Win32 named pipes, OS processes, authentication, overlapped I/O, timeout and cancellation. They do not load core.dll/GTA; actual-engine IPC is a separate BLOCKED gate. The independent job runs even if engine builds fail.

Expanded executable output from run 47665876485 (also exercised by the corrected rebuild):

```text
PASS Windows: delayed reader consumes version rejection before pipe disconnect (100ms race regression)
PASS Windows: authenticated request/response and matching server-observed receipt
PASS Windows: duplicate request, invalid version and opcode rejected
PASS Windows: malformed payload, short/oversized frame, client disconnect without dispatch
PASS Windows: invalid token, server PID mismatch and separate wrong-token child rejected
PASS Windows: missing engine pulse times out; stale work not executed; next request succeeds
PASS Windows: server shutdown cancels attached idle client within bound
SIMULATED engine; real Windows pipe auth/replay/version/invalid/timeout/identity/disconnected-peer assertions succeeded
```

The delayed reader consumes an actual rejection after 100 ms before sending receipt. A valid request additionally waits for the matching receipt to be observed on the actual server. The shutdown test attaches an idle client withholding a request and requires worker cancellation within 2500 ms. Duplicate IDs and malformed/short/oversized frames must not dispatch. Timeout must not execute expired work on a later pulse. The separate child is same-user/wrong-token, **not** proof of different-user DACL enforcement. No arbitrary shell/filesystem operations are exposed. Same-user token theft/admin/injected code are outside this boundary.

Portable coordinator/menu tests retain **SIMULATED** classification even when compiled by MSVC; no GUI rendered. Actual Windows compiler/test binaries are x86 PE32, not x64 shell replacements.

## Genuine GTA validation path — BLOCKED, prepared

A GitHub-hosted build VM is not an established authorized interactive game test station. No supported licensed GTA installation, interactive graphics session or authorized self-hosted target was supplied. The runners inventory API denial prevents claims about undisclosed private machines. No game was downloaded/distributed, no DRM/integrity/license bypass performed, and no screenshots fabricated.

To proceed, the user/test owner must provide or operate an authorized Windows test machine with a legitimately owned **supported GTA:SA PC installation** recognized by the pinned upstream, working graphics/DX9 prerequisites and normal game-server network access. Record OS/GPU, game version/hash locally and binary provenance, not game files or secrets. Use a separate disposable MTA/XMP test installation; do not overwrite the existing release or the original game files. The uploaded six engine binaries are not the entire composed runtime: reproduce the same pinned Windows build and transfer its complete `InstallFiles`/dependencies/notices, or explicitly preserve a full composed validation artifact before testing. Never mix DLLs from unrelated builds and call that the tested configuration.

Native control is not automatically provisioned by the launcher in this source. In a non-logging PowerShell 7 parent session, generate fresh random `XMP_CONTROL_SESSION` (16 bytes -> 32 lowercase hex) and `XMP_CONTROL_TOKEN` (32 bytes -> 64 lowercase hex), then start the test MTA bootstrap from that same session so the actual game process inherits them. Do not print/store them in evidence, command arguments or repository files. Identify the **actual process hosting the tested core.dll**, not merely the bootstrap PID. From the same secure parent environment, use `xmp-control.exe <actual-engine-pid> <monotonically-increasing-id> status|settings|menu|disconnect|shutdown`, and `connect <host> <port>` only on an authorized/available public server. Receipt/Queued never means gameplay success. Remove environment values after shutdown. Do not report this procedure as executed here.

Capture genuine timestamped logs and screenshots tied to final binary hashes for:

1. Actual launch/native initialization/EngineReady; endpoint and authenticated actual-engine status.
2. Native menu render/open/close/F10/rebind/Escape, cursor/focus/key suppression, settings/chat exclusion; English/Persian shaping/font/DPI/readability, live nickname/server and real state transitions.
3. Public server connection or exact rejection; Accepted versus InGame, initial/later resource downloads, Lua/resources/HUD/chat/input compatibility; real disconnect and clean shutdown.
4. Pending-request quit/crash/unload, bounded waits, no access-after-free/deadlock, and frame-time impact.

Retain the Phase 3 caveats: asynchronous pipe readiness/error propagation, menu-aware observation on dispatch paths, actual lifecycle/thread/unload semantics, crash ownership and complete desktop-independent process control remain unproven. A successful build does not close them.

## Evidence and final gate

Local durable records: [`evidence/phase4/`](evidence/phase4/infrastructure.json), actual run/check metadata, Windows-generated summaries and raw test output, original/corrected export evidence, selected actual compiler/PE/import output, original policy-test failures and final local summaries. No generated EXE/DLL or large dataset is committed. GitHub API timestamps are preserved exactly as returned (including 2026-12-06 in run metadata); they are not rewritten to match the session date.

### Final completed validation

Corrected run **[47667788619](https://github.com/TarikhShow/XMP/actions/runs/47667788619): SUCCESS**. Independent read-only Windows download/inspection **[47669541511](https://github.com/TarikhShow/XMP/actions/runs/47669541511): SUCCESS**. Numbered evidence chunks were retrieved through GitHub API and reassembled without truncation. All **18 actual downloaded binary hashes** match the Windows-generated inventories; every one is machine `0x014c`, optional-header magic `0x010b` (**x86 PE32**). Final native source is unchanged from validated engine commit `b248485`.

Actual corrected export output:

```text
          22 number of functions
          22 number of names
         12    1 0011C670 InitializeCore = _InitializeCore
          1    5 0018D530 XmpNativeObserve = _XmpNativeObserve
```

Exactly one named `XmpNativeObserve` entry remains. Baseline has 21 names and no XMP export. The generated actual core project includes both `XmpNative/Runtime.cpp` and `XmpNative/Menu.cpp`, with v145. Compiler summaries: baseline **406 warnings, 0 errors**, patched **409 warnings, 0 errors**. Warnings are not represented as clean/warning-free output; complete details remain in artifacts. Successful linking/PE checks do not execute the engine's DllMain or establish GTA dependency loading.

| Gate | Classification | Actual evidence |
|---|---|---|
| Pristine upstream MSVC Release/Win32 build | PASS | Full real solution rebuild, PE and import/export inspection |
| XMP-patched MSVC Release/Win32 build | PASS | Runtime/Menu included; all primary outputs checked |
| Native control client build | PASS | Patched and independent jobs; actual cl.exe and PE output |
| Windows IPC / response-race / receipt / shutdown | PASS (OS transport scope) | Actual executable exit 0 in patched and independent jobs; simulated engine handler |
| Unique required engine export | PASS | Exactly one undecorated `XmpNativeObserve` after repair |
| Downloaded artifact hashes/architectures | PASS | 18 binaries rehashed/PE-read on Windows, compared with original inventories locally |
| Coordinator/menu assertions | SIMULATED | 2114 coordinator assertions and fake-GUI menu fixture; not rendering |
| Actual engine IPC and lifecycle observation | BLOCKED | No running authorized GTA session |
| GTA runtime / in-game rendering | BLOCKED | Authorized supported GTA installation and interactive machine required |
| Public MTA server compatibility | BLOCKED | No genuine game/server test session |
| Fully independent user-ready native product | NOT IMPLEMENTED as a validated capability | Phase 3 ownership/runtime caveats remain open |

### Final artifacts (seven-day retention, not releases)

- [XMP-native-patched-47667788619-NOT-GAMEPLAY-VALIDATED](https://github.com/TarikhShow/XMP/actions/runs/47667788619/artifacts/15996415626) — 6,525,611 bytes.
- [XMP-native-baseline-47667788619-NOT-GAMEPLAY-VALIDATED](https://github.com/TarikhShow/XMP/actions/runs/47667788619/artifacts/15995687251) — 5,777,968 bytes.
- [XMP-Windows-IPC-47667788619-NOT-GTA](https://github.com/TarikhShow/XMP/actions/runs/47667788619/artifacts/15995621123) — 364,712 bytes.

These include build logs, PE dumps, source-input hashes, original runtime inventory and the six primary engine binaries; the patched artifact also contains coordinator/menu/IPC/control executables. The separate IPC artifact contains its independently compiled control/pipe binaries and output. They do not include GTA or a complete composed runtime distribution. Preserve artifacts before expiry if required; durable selected evidence and hashes are committed here.

### Final primary binary SHA-256

All rows are **x86 PE32** from run 47667788619. These hashes identify this run's actual outputs; different rebuild timestamps can change hashes without source differences.

| Scope | Binary | SHA-256 |
|---|---|---|
| baseline | `core` | `03ee682d3df5567381e2a5f15e19e732c805f07af19526c0f4d4647f8c629d3c` |
| baseline | `client` | `094f7494f9c5d323390cf58dd9481240cbb7c1bfd3dbaaae125e9b745e51cf86` |
| baseline | `cgui` | `87246d29fcf138980a6ec2554c3548a07f5581ccc154263ce14b027dfd37d3bd` |
| baseline | `game_sa` | `1b3c8bb232eaf36acb604fa0639fffe4f430da34a43094cf6bd2ac14011bbe25` |
| baseline | `multiplayer_sa` | `17689b06f2e42bf248d8fb0b71f5a4ecfd3cd13e6e4f455d42622d16782a5dd2` |
| baseline | `engine-bootstrap` | `847e06fac788105019996a604db83437fd284fbb2e71300c449ae81aab46fb04` |
| patched | `core` | `43858555f0a12ac97b3b63f36229503433402a72f745b4295a0436de78d7ca3b` |
| patched | `client` | `eb7ccff929002165ce17a364ac27a2786ac6f4b72067b12af59974f8608b60c5` |
| patched | `cgui` | `339647e6c27007aa0ae2ab642d86c51d7b70dec4eb5daf0cfe8ba03331fa6077` |
| patched | `game_sa` | `d3bada4ab217c9b671462d9fb00508ceb88e8a37814dc6fdaaffd3547741985f` |
| patched | `multiplayer_sa` | `614221ee8ddc1c6af27539a22112991d6f68247f5637f864371807819fea0ec1` |
| patched | `engine-bootstrap` | `f759144017019119817b46dc5a6f4636c0da6bcdbedfe8f8ffd0ce7bf8b40504` |
| patched | `xmp-control` | `90842d8b7072c097280bcb54e715c46f3d21d9e266305f8403ea9364d259c13c` |

Independent-job control/pipe hashes and every fixture/tool hash are in [`evidence/phase4/validation.json`](evidence/phase4/validation.json), with the Windows-native inventories under `final/`. The complete reassembled collector output is `final-collected-evidence.json`; original messages and run metadata are retained beside it.

**Bottom line:** Windows builds and Windows pipe behavior now have genuine, reproducible target evidence. GTA launch, actual-engine lifecycle/IPC, rendering and multiplayer compatibility do not. An authorized interactive game test is the remaining runtime gate—not another simulated menu or another compiler-only success claim.
