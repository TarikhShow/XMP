# XMP Phase 3 — Windows validation gate

Date: 2026-12-05. **Phase 3 is incomplete. The user-usable native product gate is NOT MET.**
No Windows build, Windows IPC execution, GTA launch, rendered-menu observation, gameplay or public-server result was obtained in this session. No screenshots or Windows binaries are provided. Adding a workflow is not running it.

## Provenance and checkpoints

- Session branch: `arena/9b9dce2f-xmp`; original checkout HEAD `6eb46c4a0d54fcf4b0dc783ba560d52d7d51bd8c`.
- Requested Phase 2 checkpoint `70b50b1` is absent locally. A GitHub commit lookup also returned HTTP 422/no commit found; see evidence. Exact Git provenance from that commit cannot be certified.
- Existing restored source files were preserved and checkpointed at `165804f` atop fetched remote ancestor `4d84d2fd2ed62a8673feb821e178c7d1845256dc`. This is the reproducible source starting point, not proof of equivalence to `70b50b1`.
- Phase 3 implementation commit: `e4c4097` (receipt fix, tests, standalone Windows runner, manual workflow). This report/evidence is the subsequent documentation checkpoint; its enclosing Git commit is the final checkpoint (`git log -1 --format=%H -- docs/architecture/XMP-PHASE3-WINDOWS-VALIDATION.md`). A report cannot embed its own final commit hash without changing that hash.
- Real upstream checkout: `1872235d9331ad74ba7f57de49e8346a55580be6`, pristine after tests. Patch contract tests operate on temporary copies. No fake SDK headers substitute for actual engine build inputs.
- No push, workflow dispatch, release, installer change or main modification. Existing Beta remains unchanged. No new product feature was introduced.

## Actual results

Classification: PASS = an actually executed check at its stated scope; FAIL = executed and failed; SIMULATED = source contracts, fixtures or non-target substitutes; BLOCKED = required environment unavailable; NOT IMPLEMENTED = absent capability. A local pass never implies target runtime success.

| Requirement | Result | Evidence / limitation |
|---|---|---|
| Upstream revision / clean source inspection | PASS (metadata only) | Actual Git checkout; pinned real headers inspected |
| Coordinator/protocol/receipt checks | SIMULATED | 2114 assertions, g++ exit 0; no engine/Windows |
| Native Menu.cpp fixture | SIMULATED | ASan/UBSan compile/run exit 0, fake GUI/game APIs; no render |
| Source patch composition / duplicate and drift rejection | SIMULATED | Actual pinned source copied and patched, 11 runtime edits; not a compiler |
| Existing desktop tests | Local checks passed; engine portions SIMULATED | 41 tests, 41 passed, 0 failed; no GTA |
| NDEBUG protection | SIMULATED compiler check | Expected compile failure verified; avoids silently skipping assert side effects |
| PowerShell and workflow grammar | SIMULATED syntax-only | tree-sitter and YAML parse; no PowerShell semantics/CI execution |
| MSVC upstream baseline / patched engine / control executable | BLOCKED | Linux has no cl/MSBuild/Windows SDK runtime; no real build logs or PE outputs |
| Windows pipe regression/security/lifecycle tests | BLOCKED | Implemented test changes not compiled or run on Windows |
| Actual engine IPC, actual native lifecycle events | BLOCKED | Requires successfully built/running engine |
| GTA initialization, menu rendering/input/Escape/live data | BLOCKED | No accessible licensed supported GTA + Windows graphics session |
| Public MTA server/resource/chat/gameplay compatibility | BLOCKED | No game environment; sandbox network allows only specified package/Git hosts, not game servers |
| Full desktop-independent process ownership/crash recovery | NOT IMPLEMENTED as a validated product capability | Native pieces do not establish an independently usable complete client |
| User-ready native product | Not demonstrated; gate NOT MET | Do not ship another Beta on this evidence |

Machine-readable classifications, input hashes, tool versions and retained actual local outputs are under [`evidence/phase3/`](evidence/phase3/validation.json). `source-baseline.json` records pre-fix source hashes; `validation.json` records final native/runner hashes. Compiler negative-check errors are in `ndebug-rejected.log`. There are intentionally no invented target hashes.

## Environment and executed commands

Host: Linux x86_64; GCC 12.2.0, Python 3.11.2, Node 22.22.3. `cl`, `msbuild`, `pwsh`, `powershell` and `wine` unavailable. Thus baseline Windows status is **BLOCKED**, not FAIL. Historical non-MSVC cross-compiler failures are not grounds to alter upstream.

```sh
git -C upstream rev-parse HEAD
git -C upstream status --short
python scripts/test-native-runtime.py upstream
python scripts/verify-engine-hooks.py upstream
python scripts/test-native-client.py upstream
g++ -std=c++17 -Wall -Wextra -Werror -pedantic engine/test/native-coordinator.cpp -o .cache/phase3/coordinator
.cache/phase3/coordinator
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -Iengine/test/fixtures engine/test/native-menu-fixture.cpp -o .cache/phase3/menu
.cache/phase3/menu
# Expected rejection, not an actual target compiler failure:
g++ -std=c++17 -DNDEBUG engine/test/native-coordinator.cpp -o .cache/phase3/disabled-assertions
npm ci --ignore-scripts --no-audit --no-fund --prefix launcher
(cd launcher && npm test)
git diff --check
```

Baseline coordinator/menu fixture and composition checks also exited 0 before the receipt change. Baseline source hashes and fixture outputs are retained separately. Full Windows baseline/patched compiler output does not exist. Grammar validation used isolated tree-sitter 0.25.2, tree-sitter-powershell 0.26.4 and PyYAML 6.0.3; grammar acceptance is not a tested PowerShell runner.

## Audit and changes

Reviewed Phase 2 report/evidence against Coordinator, Protocol, Runtime, PipeServer, ControlClient, Menu, snapshot/text helpers, game event export, source patch scripts and build workflows. Inspected actual upstream premake/PCH/globs, CCore/local GUI/input/key binds, connect manager, mod unload, client game join/download/gameplay sites, SDK GUI and settings interfaces. Retained existing packet/Lua/resource APIs and SDK vtables. Branding/distribution was not redesigned.

### Response lifetime bug identified by source audit

`WriteFile` completion means data was buffered, not that the client consumed it. Immediate `DisconnectNamedPipe` can discard unread response bytes. The old shutdown's 100 ms delay also did not prove receipt. This is a source/API-contract finding, **not a Windows reproduction**.

Changes in `e4c4097`:

- Add packed 16-byte receipt with magic/version/reserved/request-ID validation, retaining Request=308 and Response=1246 byte layouts.
- Client sends receipt only after complete response/history validation. A failed receipt delivery does not invalidate a response already read.
- Server waits for receipt with the existing bounded overlapped-transfer mechanism before disconnect; no blocking `FlushFileBuffers`. Only validator-accepted requests can update the observed receipt ID. Rejected responses are still given a bounded read opportunity.
- Shutdown waits for matching receipt or a bounded 2500 ms fallback before scheduling the requested quit; the timer never asserts Stopped or gameplay success.
- Add delayed-reader and same-user wrong-token child-process Windows regressions. These remain **unexecuted**. Portable receipt validation checks passed within simulated tests.
- Native assertion-driven tests reject NDEBUG instead of silently compiling away side-effectful checks.

Compatibility caveat: old clients do not send receipts and incur the bounded server wait. There is no published validated native protocol compatibility guarantee. Both sides must be rebuilt together. Throughput is intentionally single-mailbox/local control, not a game networking channel.

### Security boundary and remaining gaps

The source uses a current-user SID DACL, remote pipe rejection, random session endpoint, 32-byte token, monotonic request IDs, strict fixed wire sizes/version/opcode/history validation and six dispatch operations: Status/Connect/Disconnect/Settings/OpenMenu/Shutdown. No arbitrary shell commands or filesystem operations are exposed by this control protocol. Source inspection is not a Windows penetration test.

A compromised same-user process that can obtain the token is **not** isolated by the current-user DACL. The child-process wrong-token test is not different-user DACL proof. PID checking is not an independent signature/integrity boundary. Do not claim protection against same-user injected code/admin access. Secrets and environment dumps are not recorded.

Remaining runtime uncertainties, deliberately not papered over:

- Pipe start returns before worker endpoint creation/readiness, so endpoint creation errors are not synchronously propagated into native UI state. No tested readiness/recovery gate exists.
- Runtime disconnect/shutdown dispatch directly invokes coordinator observation rather than the menu-aware Observe helper. Menu reconciliation during those asynchronous transitions needs target verification; no fake outcome emitted to hide it.
- Crash handling and final shutdown/unload ordering need a real process test; no authoritative external crash/recovery ownership proof.
- Lifecycle hooks are source-mapped only: Accepted is not InGame, resource completion alone is not gameplay. Actual game semantics and thread affinity must be traced in the engine.
- RTL alignment/text sanitization is not proof of Persian shaping, font coverage, DPI behavior or correct focus/input/rendering.
- Timeouts/replay/oversized/malformed/auth/disconnect/stop paths exist in Windows tests, but no target run exists. Different-user ACL and actual GTA IPC need separate tests.
- Performance/frame pacing, server HUD coexistence, resource compatibility and live nickname/server display have not been observed.

These gaps prevent product acceptance even if a future compiler run succeeds.

## Reproducible Windows validation (prepared, NOT EXECUTED)

Run in **two separate fresh checkouts/jobs** on Windows x64 with pinned upstream's VS2026 v145 x86 tools (14.5x), Windows SDK and the upstream DirectX SDK prerequisites. Preserve each original failure; do not repair a patched build by omitting Runtime.cpp/Menu.cpp or by using fixture includes.

```powershell
# Each command uses its own fresh checkout/upstream tree. Prepare refuses dirty/differently pinned source.
./scripts/windows-native-validation.ps1 -Mode baseline -Prepare -Output dist/native-validation/baseline
./scripts/windows-native-validation.ps1 -Mode patched -Prepare -Output dist/native-validation/patched
```

The runner's source is the exact executable command record: `windows-preflight.ps1 -UpstreamRoot ...`; `vcvarsall.bat x86 -vcvars_ver=14.5`; upstream dependency installation and `premake5 vs2026`; generated real core project verification of Runtime/Menu source inclusion (with upstream PCH settings left intact); game/core ABI-header equality; MSBuild Release/Win32 Rebuild. It rebuilds upstream outputs and checks composed `InstallFiles/mta/{core,cgui,game_sa,multiplayer_sa}.dll` and `InstallFiles/mods/deathmatch/client.dll`, inspects PE32/x86, dumps headers/imports/exports, verifies patched undecorated `XmpNativeObserve` and inventories hashes. It builds/tests the native coordinator/menu/Win32 pipe/control artifacts separately with enabled assertions; fixture results remain labeled simulated-engine. Dumpbin imports are not proof that Windows can resolve/load every transitive runtime dependency; validate that on the target install too.

Manual workflow: `.github/workflows/validate-native-windows.yml`, baseline/patched independent matrix on `windows-2025-vs2026`, read-only contents permission, pinned action revisions, failure-independent log/artifact preservation for seven days. It does not install GTA, launch the game, publish or release. Runner-image availability/toolchain/download failures must be recorded as such, not silently replaced with a fake engine. DirectX/network SDK provisioning follows upstream/existing build conventions and still has external mutable dependency provenance limitations. This workflow was neither pushed nor dispatched, per user restriction; its semantics remain unverified.

Expected evidence per job: `validation.json`, toolchain/preparation/MSBuild/native test logs, binary SHA-256 inventory, source-input hashes, dumpbin headers/imports/exports and actual artifacts. On failure preserve original logs and rerun after a narrow reviewed fix; compare pristine baseline with patched build. If both fail, identify the real common prerequisite/compiler error before changing upstream.

## Required genuine target session before acceptance

1. Run both Windows builds. Verify architecture, dependency loading, exported entry point and exact final hashes; retain compiler/linker output and original errors.
2. Run Win32 IPC suite and an actual-engine control session: endpoint creation, valid/invalid token, version, malformed/oversized/replay, timeout/peer loss/stop. Test a separate unauthorized Windows user to establish DACL behavior. Never expose tokens in evidence.
3. With a legitimate supported GTA installation, record init/EngineReady, native menu open/close/rebind/Escape, cursor/focus/game key suppression, settings/chat exclusion, English/Persian readability, live nickname/server and real event transitions. Capture genuine timestamped logs/screenshots tied to binary hashes. Observe, do not synthesize success.
4. Connect to an available public MTA server (or record exact rejection/unavailability), verify acceptance versus actual gameplay, initial/later resource downloads, HUD/resources/Lua/chat/input compatibility, disconnect and clean shutdown. Redact personal/server secrets without fabricating output.
5. Exercise quit and crash/unload while control requests are pending, verify bounded waits and no UI/access-after-free/thread violations. Record frame impact and process ownership limitations.

## Direct reality answers

- Real MSVC build performed? **No — BLOCKED.**
- Actual game launched? **No — BLOCKED.**
- Native menu rendered and input verified? **No — BLOCKED; fixture only.**
- Windows IPC executed? **No — BLOCKED; test code only.**
- Real lifecycle events observed? **No — BLOCKED; source hooks only.**
- Public server tested? **No — BLOCKED.**
- User-usable product established? **No. Phase 3 must remain open.**
