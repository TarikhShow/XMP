# Phase 8 — native multiplayer experience

Start: `e5ed7db05c7802f4842872790e3316e687568aab`.
Tested product source: `e808fdb892062ce2f1a8278dc0af3c58e79f6d74`.
Delivery end is the commit introducing this report (`git log -1 --format=%H -- docs/architecture/XMP-PHASE8-MULTIPLAYER.md`), also reported externally.
Branch: `arena/9b9dce2f-xmp`. No main changes, force-push or release. No packaging/workflow infrastructure was added or changed.

**Implemented source and actual Windows builds pass. Actual GTA gameplay is not certified.**

## Product changes

- **Native hub across the lifecycle.** XMP's CEGUI surface can now open at Ready, Connecting, Connected, LoadingResources, InGame and Error, rather than only after gameplay. Actual EngineReady/Disconnected observations schedule return to the hub when focus/dialog state permits; no timer asserts readiness. Servers uses the existing MTA server browser; settings uses the existing native settings/nickname editor. Chat, disconnect, pagination and confirmed Quit XMP are available according to the actual state.
- **Correct input ownership.** Opening XMP selects `INPUT_CORE`; hiding restores the upstream core/mod channel according to the remaining native menu. Cursor opacity is no longer the only ownership signal. A traced CEGUI ordering issue was fixed: its global click handler now uses the channel captured before an object callback, so a closing XMP button cannot switch the same click into a server Lua GUI handler. Existing server key handling, chat, key capture and Tab scoreboard resources remain intact.
- **Modal/focus safety.** The hub yields to native message boxes, server-browser/settings subwindows, console, chat and focus loss. Explicit desktop menu requests may queue briefly across GTA's actual focus event, expire without asserting rendering, and can be cancelled. Owner Servers/Settings/Menu actions restore/focus only the authenticated game process's window. Focus behaviour inside GTA remains an interactive test gate.
- **Responsive, live-language UI.** Layout is recomputed from the engine resolution and fits a 640×480 viewport in fixtures. Changes of locale, alignment and mirrored button placement follow the same engine CVars, not a second settings store. States, failure summaries, action captions and unknown-data labels have Persian/English text. Existing XMP skin/branding and font assets remain unchanged; actual Persian shaping/device-reset rendering has not been observed here.
- **Actual connection/download data.** Connecting shows the native connection manager's target host/port. A v4 same-process snapshot reads the transfer box's measured downloaded bytes and total alongside the actual player nickname/ping roster. Download progress is not synthesized from elapsed time and no arbitrary percentage is invented.
- **Truthful roster and identity.** Missing snapshots now show unavailable, not a misleading zero-player roster. Saved/configured nickname is labelled separately when there is no authoritative session snapshot. During a session, the roster still comes from the actual player manager, with bounded 128-player pages and actual ping. No fabricated score field was added: server-defined scores/custom columns continue to belong to existing MTA scoreboard resources.
- **Failures survive cleanup.** Rejection, timeout, crash-observation and engine/resource-error reasons remain visible after Disconnected returns the coordinator to Ready, and clear only when a new native connection attempt starts. The existing native error dialog retains its detailed message. Transport failure does not become an invented crash or gameplay state.
- **Disconnect and shutdown completion paths.** Explicit cancellation removes the connecting dialog after the actual abort. Menu Quit requires confirmation, shares the runtime shutdown request, and schedules Quit at the engine post-frame boundary rather than tearing down from a GUI callback. Existing cooperative native-session cleanup is preserved. Owner retains the bootstrap handle until observed loader exit to avoid restart/cleanup races; OS exit codes and observed shutdown/crash events are reported without guessing causality. Discovery now permits the normal engine-response budget instead of repeatedly missing slow loading frames.

## Compatibility and chat

MTA pin remains `1872235d9331ad74ba7f57de49e8346a55580be6`. Browser selection, nickname validation, passwords, connection/version negotiation, join packets, resource HTTP/group activation, server Lua/HUD and bitstream behaviour remain upstream-owned. This phase did not introduce a replacement protocol or relax version/integrity checks. Compatibility with a differently versioned server is not promised.

The hub's Chat action uses `CCore::EnableChatInput("chatboxsay")`; existing CChat/ClientCommands handle transmission, while the existing chat-echo packet handler handles received messages. No placeholder chat backend or duplicated chat history was added. Sending/receiving on a real server was **not tested** here. GPL and MTA attribution were preserved.

## Actual source files changed

Product:
- `engine/host/main.cpp`
- `engine/native/Coordinator.h`
- `engine/native/GameSnapshot.h`
- `engine/native/Menu.cpp`
- `engine/native/MenuText.h`
- `engine/native/Runtime.cpp`
- `engine/native/Runtime.h`
- `scripts/apply-native-runtime.py`

Tests:
- `engine/test/fixtures/StdInc.h`
- `engine/test/native-coordinator.cpp`
- `engine/test/native-menu-fixture.cpp`
- `scripts/test-native-runtime.py`

The adapter applies exact-anchor changes to the pinned core, CEGUI click dispatch, connection-manager getters, game snapshot and transfer-box measurement source. No SDK vtable or public server protocol was changed.

## Results and evidence

| Classification | Result |
| --- | --- |
| Actual Windows compilation | **PASS**: [47934654786](https://github.com/TarikhShow/XMP/actions/runs/47934654786), final product source e808fdb. Independent pristine baseline and patched MSVC x86 engine builds; actual core/client/cgui outputs; source/header inclusion, PE/export checks; native owner/control compilation. |
| Actual Windows helper execution | **PASS**: owner child-environment self-test; actual Windows pipe/auth/replay/PID/receipt/timeout tests, including a separate OS server process. Their engine handler is **SIMULATED**, not running GTA/core. |
| Existing runtime regressions | **PASS**: same-source 952-file compose package and real Windows install/Verify/corruption/repair/uninstall-preservation tests. Existing packaging was reused, not expanded. |
| Coordinator fixtures | **PASS**, 2,124 assertions. These are simulated lifecycle/protocol traces, not a server connection. |
| GUI fixtures | **PASS** under strict Linux compilation and ASan/UBSan: lifecycle hub, input-channel selection, unavailable data, pagination, measured-byte display, language changes, 640×480 bounds, modal/focus exclusions, queued-open cancellation/expiry, chat/browser/settings callbacks and confirmed-quit cancellation/expiry. No pixels were rendered by these fixtures. |
| Other local tests | **PASS**: pinned patch composition/drift/duplicate contracts; Node 42/42. |
| Independent Windows artifact/UI inspection | **PASS**: [47937228728](https://github.com/TarikhShow/XMP/actions/runs/47937228728), every ZIP entry rehashed and actual native owner startup/capture/confirmed close. Start was **not clicked**. |

Intermediate builds [47931407823](https://github.com/TarikhShow/XMP/actions/runs/47931407823) and [47931672221](https://github.com/TarikhShow/XMP/actions/runs/47931672221) also completed SUCCESS, but the final run is the authority for the delivered code. Local strict-warning failures during editing were corrected before the first push; no failed check is reclassified as a pass.

Raw run/annotation records, decoded summaries and local fixture logs are under `evidence/phase8/`. `native-owner-WINDOWS-NOT-GTA.png` is an original Windows owner capture, not an in-game screenshot or generated image.

### Existing runtime output

[Download complete runtime](https://github.com/TarikhShow/XMP/actions/runs/47934654786/artifacts/16112343648)

- `XMP-Native-e808fdb89206-UNVALIDATED-GAMEPLAY.zip`
- 952 files; 225,727,605 bytes; no GTA content.
- Nested ZIP SHA-256: `577fafd11838f4406de26af8f325a0c9bf8cb64349dfca69b742a6ac04f0e4bf` (not the GitHub wrapper digest).
- Existing seven-day artifact retention applies.

## Runtime acceptance — explicit answers

| Question | Observed here |
| --- | --- |
| Was GTA launched? | **No** |
| Did the native menu render inside GTA? | **Not verified** |
| Was authenticated IPC verified with running GTA/core? | **No**; only real Windows transport with simulated engine handlers |
| Did an existing MTA server connection work? | **Not tested** |
| Did chat send and receive on a real server? | **Not tested**; actual upstream path retained, callback fixture passed |
| Did the scoreboard render real server players/ping? | **Not tested in GTA**; source query integrated and fixture exercised |
| Did disconnect and shutdown work in GTA? | **Not tested**; source integrated and callback/OS helper tests are not substitutes |

No authorized interactive Windows/GTA station or legitimate game installation was supplied. No game download, credential request, repeated self-hosted probe or fabricated gameplay evidence was used. Actual foreground/fullscreen behaviour, rendered input isolation, device resets, Persian shaping, server/resource compatibility and cooperative game detach remain genuine acceptance gates. This is not a new Beta/release authorization.

### Concise owner-run check

On an authorized Windows station with supported legitimate GTA, use the verified runtime and normal game selection. Require actual engine Ready before judging startup. Exercise the returned XMP hub, Servers and native nickname/settings; connect to an authorized compatible MTA server and compare state/download bytes against real activity. In GTA use F10/Escape, mouse, chat/T/Y, roster pages and the server's Tab scoreboard; test 640×480, language changes, alt-tab and device reset. Reject a connection/cancel a download, then disconnect and reconnect: preserve the actual error reason and require return to Ready/hub. Confirm Quit and Stop separately and verify the real game and loader exit without forced termination. Preserve genuine failures/captures; do not call a fixture or owner window gameplay proof.
