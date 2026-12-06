# Native increment 02 — coordinator, control channel and in-game adapters

2026-12-05. **Phase 2 Definition of Done is NOT met.** Native implementation exists and isolated components build, but the complete modified engine has not passed its intended Windows/MSVC build or any actual game test. Do not ship this checkpoint as a gameplay-validated client.

## A. Git and baseline

- Branch: `arena/9b9dce2f-xmp`.
- Starting HEAD: `a0dba3f` (verified ancestor and exact starting HEAD); working tree initially clean.
- Reviewed both previous architecture/reality reports, actual native diagnostic/bridge code, and pinned upstream source.
- Upstream checkout HEAD: `1872235d9331ad74ba7f57de49e8346a55580be6`.
- Implementation checkpoints: `e490524`, `7c5efef`, `070238e`. This report/evidence is a separate local checkpoint.
- No push, main modification, history rewrite, tag, release, installer replacement or release-history change. Published 2.1.0-beta.1 is unchanged and does not contain these features.

## B. Implementation, not merely a design

### Native running-core coordinator

`engine/native/Coordinator.h` implements all eleven requested states: Idle, Starting, Initializing, Ready, Connecting, Connected, LoadingResources, InGame, Disconnecting, Stopped and Error. It rejects invalid transitions and unknown events, treats duplicate observations idempotently, separates acceptance/resource/world readiness, and keeps the most recent 16 transitions in a fixed-size revisioned history. No success state is driven by a timeout.

`Runtime.cpp` owns the coordinator inside `core.dll`. `scripts/apply-native-runtime.py` installs the following fail-closed source adapters:

| Actual engine source | Observation/action |
|---|---|
| `Client/core/CCore.cpp` | Constructor/start, initialized core setup, actual network-ready branch, frame mailbox dispatch, Quit intent, network errors, transport cleanup before the upstream TerminateProcess path |
| `Client/core/CConnectManager.cpp` | Actual network attempt started, abort completion, full/password rejection, version rejection and existing connection timeout branch |
| `Client/mods/deathmatch/logic/CPacketHandler.cpp` | Actual `STATUS_JOINED` packet handling -> Connected, not InGame |
| `Client/mods/deathmatch/logic/CResourceFileDownloadManager.cpp` | First queued work, queue/group processing completion after `OnDownloadGroupFinished` and `UpdatePendingDownloads`, fatal HTTP error |
| `Client/mods/deathmatch/logic/CClientGame.cpp/.h` | One-shot gameplay observation only with STATUS_JOINED, game-loaded, existing game-initialized/event flag, connected network, non-editor context and no initial-file transfer |
| `Client/core/CModManager.cpp` | Actual client module unload -> Disconnected |
| `Client/mods/deathmatch/CClient.cpp` | Existing exception callback sets a best-effort crash observation flag; typed local-player snapshot query |

Game-to-core events use a versioned, allowlisted C export, resolved from the already loaded `core.dll` / `core_d.dll`. No shared SDK virtual table or server network protocol is changed. Crash callbacks only set an atomic flag at the export: no GUI or coordinator mutation from a potentially foreign exception thread. The engine pulse consumes it if execution continues. Abrupt termination can prevent that observation; it does not replace upstream crash dumps.

**Ownership limitation:** this is a running-core lifecycle authority and native action dispatcher, not the finished cross-process product coordinator. Existing upstream UI connection paths are observed rather than all gated by this FSM. Existing desktop/loader bootstrap ownership remains. Full native launch/handoff/recovery ownership is NOT IMPLEMENTED; do not describe it as migrated.

### Real native bidirectional control implementation

Files: `Protocol.h`, `PipeServer.h`, `ControlClient.h`, `Runtime.cpp`, `control-client.cpp`.

- Local Windows message-mode named pipe, overlapped I/O on one worker thread. Native frame pulse executes engine calls through one bounded mailbox. No engine/GUI access on the I/O worker.
- Commands: Status, Connect, Disconnect, Settings, OpenMenu, Shutdown. No free-form shell, console, Lua, file path or filesystem operation is accepted.
- Connect uses `CConnectManager::Connect` directly; native nickname settings and upstream saved-password/dialog behavior remain. Password entry and IPv6 are not provided by this protocol.
- Disconnect uses the upstream module unload request when a game module exists; abort/reset is used for an attempt without a loaded module.
- Settings returns actual current video mode, radio volume, SFX volume and native locale. It is a read-only subset, not a complete controls/settings API.
- OpenMenu calls the native GUI host. Unavailable/focus/phase restrictions return Unavailable, not fabricated success.
- Shutdown acknowledgment is Queued. Native Quit is deferred briefly to give the response a chance to leave the mailbox; the delay is an action scheduling detail, **not** a Stopped assertion. The standalone tool waits on a real OS process handle before reporting Stopped after an acknowledged shutdown. Lost acknowledgment remains uncertain.
- Status responses include actual coordinator state/revision plus the last 16 native observations. This is a bounded pull snapshot/history, not an unbounded event subscription. Callers detect history gaps from revision numbers and must not reconstruct unseen successful edges.
- A passive `watch` tool path waits on the actual OS handle and reports process disappearance/exit code. It does not call every unexpected exit a proven crash. Automatic correlation with the running-core session/recovery is NOT IMPLEMENTED.

#### Security and failure contract

Protocol **v2**, distinct from existing v1 telemetry. Fixed request 308 bytes; fixed response 1246 bytes; strict magic/version/opcode, nonzero increasing request ID, exact message length, bounded ASCII host/port and zeroed unused payload. Constant-work token comparison over 32 bytes. Token is cleared before mailbox delivery. Duplicate/out-of-order requests are rejected before any second engine action; ID is consumed even if a response is lost.

Endpoint: `\\.\pipe\xmp-control-<32 lowercase hex session>`. Protected DACL grants only the current user SID; remote pipe clients rejected. 256-bit token and 128-bit session must be set per launch through `XMP_CONTROL_TOKEN` / `XMP_CONTROL_SESSION`; missing/malformed values disable control, not the game/menu. Client checks the actual named-pipe server PID against the expected game PID. Never print tokens or export environment dumps.

Worker waits are bounded for read/write and dispatch (2 seconds), canceled safely before stack I/O buffers are released. Engine pulse uses try-lock, not waits for peers. Only one request/peer is serviced at a time. Shutdown joins the worker outside steady-state frame handling; cancellation completion has no hard real-time guarantee. Peer loss or timeout after dispatch can leave action outcome unknown; do not retry with a new ID assuming the old action never happened.

**Remaining security work:** automatic fresh credential provisioning by the native bootstrap, lifetime/process-handoff identity pinning across relaunch, Windows ACL/peer/adversarial stress execution and signed/verified native bootstrap distribution. The environment token is not isolation from a compromised same-user process or arbitrary native code already inside GTA. The same-process snapshot/export is a trusted native-module boundary, not a sandbox for arbitrary plugins.

### Native in-game menu implementation

Files: `Menu.cpp`, `MenuText.h`, `SafeText.h`, `GameSnapshot.h`; adapters in `CGUI.cpp`, `CCore.cpp`, `CKeyBinds.cpp`, `CMessageLoopHook.cpp`, game `CClient.cpp`.

- Creates a real CEGUI window through the existing GUI/DirectX9 host in `CLocalGUI::CreateWindows`; recursively destroys it before GUI teardown/skin/locale rebuild and on controlled shutdown. No Electron/browser window or additional renderer.
- XMP title, existing premium skin, restrained ivory/champagne labels, no animations or background polling.
- `xmpmenu` command; F10 default for default/new bind sets. Existing user bindings are not overwritten. Existing profiles can bind it explicitly: `bind F10 down xmpmenu`. User can unbind/rebind normally. F10 can conflict with server bindings and needs target-server coexistence tests.
- Close button, binding toggle and Escape close path. Auto-repeat filtering remains upstream. Native menu participates in `IsMenuVisible` and `InputGoesToGUI`, so upstream input/cursor suppression applies. It does not pause multiplayer. It refuses opening over active chat/console/main-menu or GUI input capture, and only opens in native InGame state.
- Cursor alpha is made visible on open, restored from the server's current cursor policy on close. No saved global input toggle overwrites a server's later state.
- Actual last-connected server name, typed query of the current local player's `GetNick()` (not a hardcoded nickname), native coordinator status, and a real player-display-name snapshot via existing `CClientBase::GetPlayerNames()`.
- Settings opens the existing native settings interface; Chat enters existing `chatboxsay` input and lets upstream/server commands handle messages. Chat button is disabled outside InGame. No replacement network/chat implementation.
- Persian/English menu catalog foundation, right/left label alignment and mirrored primary button positions, byte-escaped Persian UTF-8 to avoid compiler codepage corruption. Status codes remain English; Persian shaping, full localization, IME/DPI and real rendering are **BLOCKED/unvalidated**. Do not claim complete RTL support.
- Bounded label sanitation preserves complete valid UTF-8 and strips control/CEGUI markup delimiter characters from server/player display values.

**Rendering reality:** source is integrated into actual engine rendering/input architecture. It has **not** been seen rendering in a running GTA session. The fake GUI test is explicitly not that evidence.

### Chat / scoreboard foundation

The menu Chat action reuses native chat input; existing server/team chat code and bindings remain untouched. Team-chat-specific XMP UI is NOT IMPLEMENTED. The menu shows a snapshot count and up to four actual display names from the native client interface. This is not a full/live scoreboard: no new IDs, ping, scores, or server-specific scoreboard replacement are claimed. Snapshot refresh is on opening and native lifecycle changes, not continuous player updates.

## C. Builds, tests and evidence

Machine-readable evidence: `docs/architecture/evidence/native-phase2-validation.json`. Generated binaries/compiler caches stay ignored in `.cache/`; no generated EXE, compiler or dataset committed.

| Check | Observed result | Classification |
|---|---|---|
| Pinned source/starting Git state | Correct SHA, checkpoint ancestry, clean start | PASS — source/Git environment only |
| C++ coordinator/protocol/UTF-8/ring tests | g++ 12.2.0 C++17, warnings-as-errors; **2109 assertions succeeded** | SIMULATED events and requests |
| CEGUI adapter logic fixture | Open/close, focus exclusions, cursor policy, snapshot, settings/chat callbacks and recursive cleanup succeeded | SIMULATED GUI/engine |
| Menu fixture with AddressSanitizer/UBSan | Exit 0, no diagnostic | SIMULATED GUI/engine |
| Source patch composition | All 11 source files patched; exact assets copied; duplicate and late drift rejected without source mutation | SIMULATED source contracts, not compilation |
| Existing Node suite | **41/41**, zero failures | Local checks; lifecycle/engine fixtures remain SIMULATED |
| Native CLI + real Windows pipe implementation test executable | Cross-compiled and linked successfully as actual PE x86 files using Zig 0.13.0 | Build succeeded on Linux; Windows execution BLOCKED |
| Actual upstream-header cross syntax attempt | **FAIL**, exit 1: WithLock deduced-return errors + missing case-sensitive `WinVer.h` | FAIL; identical failures reproduced with unmodified `#include StdInc.h` baseline |
| Full intended Windows/MSVC engine build | Not executed for this checkpoint | BLOCKED — no local MSVC/Windows; no authorized push of these commits to the remote runner |
| Windows IPC test execution | Auth/replay/version/malformed/oversized/timeout/peer/PID test code exists and cross-builds, not executed | BLOCKED |
| GTA rendering/input/focus/menu, real network/resources/gameplay/crash | No target environment | BLOCKED |
| Compatibility/performance improvement | No actual sessions/hardware measurements | BLOCKED; no improvement or universal compatibility claim |

The cross-compiler is a local isolated build tool only: PyPI `ziglang==0.13.0`, wheel SHA256 recorded in evidence. No production npm/engine dependency was added. Cross-build success does not certify MSVC integration or game runtime.

### Reproduce executed checks

```sh
python scripts/test-native-client.py upstream
python scripts/verify-engine-hooks.py upstream
python scripts/test-native-runtime.py upstream
mkdir -p .cache/native-phase2
g++ -std=c++17 -Wall -Wextra -Werror -pedantic engine/test/native-coordinator.cpp -o .cache/native-phase2/coordinator-test
.cache/native-phase2/coordinator-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iengine/test/fixtures engine/test/native-menu-fixture.cpp -o .cache/native-phase2/menu-fixture
.cache/native-phase2/menu-fixture
# Add -fsanitize=address,undefined to repeat the sanitizer fixture check.
(cd launcher && npm test)
# With the isolated Zig 0.13.0 executable on PATH:
zig c++ -target x86-windows-gnu -std=c++17 -Wall -Wextra -Werror engine/native/control-client.cpp -o .cache/native-phase2/xmp-control.exe -ladvapi32
zig c++ -target x86-windows-gnu -std=c++17 -Wall -Wextra -Werror engine/test/native-pipe-windows.cpp -o .cache/native-phase2/native-pipe-windows.exe -ladvapi32 -lbcrypt
git diff --check
```

Intended Windows workflow now tests patch composition, applies runtime adapters before premake/build, compiles the native tool/fixtures, and executes the IPC test with a **simulated** engine handler. It was not dispatched for these unpushed commits. Existing release-promotion controls were not changed.

### Developer target-machine exercise — NOT executed evidence

Use the full rebuilt engine, not the existing released Beta. Generate fresh 16-byte session and 32-byte secret with Windows cryptographic RNG for every game launch; set the two environment variables in the parent process without logging their values. Launch the native engine from that parent. The GTA PID is not necessarily the bootstrap PID.

With those same environment values, run the newly built native tool:

```text
xmp-control.exe <actual-GTA-PID> 1 status
xmp-control.exe <actual-GTA-PID> 2 connect <compatible-host> 22003
xmp-control.exe <actual-GTA-PID> 3 settings
xmp-control.exe <actual-GTA-PID> 4 menu
xmp-control.exe <actual-GTA-PID> 5 disconnect
xmp-control.exe <actual-GTA-PID> 6 shutdown
xmp-control.exe <actual-GTA-PID> watch
```

IDs must increase globally within the launch; the sequence above is illustrative, not server evidence. Connect acknowledgment is not acceptance or gameplay. Menu requires actual native InGame. Verify transitions against actual game/resources, capture no secrets, test bad credentials/frame versions/order/size/peer loss, then verify default/rebound key and Escape, focus, server-owned GUI/chat/scoreboard, nick changes, resource reloads, skin/locale/device reset, shutdown and real OS disappearance. Test English/Persian at real DPI before enabling these features in a release.

## D. Remaining acceptance gaps

1. Full modified engine MSVC build, export/link verification and actual Windows IPC execution.
2. Real supported legal GTA SA installation; actual menu rendering/input/focus/cleanup and crash tests.
3. Native bootstrap + process-handoff authority and automatic credentials; desktop still owns its existing launch guard/coordinator. No Electron removal yet.
4. Native supervisor session correlation, reattach/recovery and reliable crash evidence beyond best-effort native exception observations and OS process disappearance.
5. Complete settings/profile/player UI, live scoreboard data adapters and server coexistence tests; full localized/RTL layout/shaping validation.
6. Multiple real public servers, resources/Lua/game modes, connect rejection/timeout/disconnect/reconnect and low-end performance measurements. Outbound sandbox allowlist does not permit those game endpoints.

## E. Product reality check

1. **Still dependent on Electron?** The current shipped desktop product is. The new C++ coordinator/control/menu code has no Electron dependency, but this does not retire the existing desktop lifecycle service.
2. **Separate MTA-derived process?** Yes. The upstream native bootstrap/loader still launches GTA with the MTA-derived engine modules.
3. **Menu actually rendered in a running game?** Not verified. Native CEGUI source integration exists; actual target build/rendering is not proven.
4. **Bidirectional native communication?** Both implementations and strict protocol exist; standalone Windows components cross-build. Actual Windows IPC/game execution is not verified.
5. **Native coordinator owns the complete actual lifecycle?** No. It owns the new running-core FSM/native dispatch semantics in source, with actual engine hooks, but complete bootstrap/OS supervision/recovery migration and runtime validation remain incomplete.
6. **Real public server tested?** No.
7. **What can the user use today?** The unchanged published Beta. These unpushed source checkpoints are developer work, not a new installable/gameplay-verified version. No claim that the released installer contains the new menu or channel.
