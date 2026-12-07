# Phase 7 — actual engine integration paths

## Provenance and result

Start: `c333feb60648c92f6f418e340ade2c9fc46cf2ec`.
Final product source: `5675c4a08d7bf34dd168cc0eef118bdb0df32bdb`.
Delivery end: resolve the commit adding this report with `git log -1 --format=%H -- docs/architecture/XMP-PHASE7-ENGINE-INTEGRATION.md` (also reported externally).
Branch remains `arena/9b9dce2f-xmp`. No main changes, release, protocol replacement, game download or license/integrity bypass. No packaging system/workflow was added or expanded.

**Actual Windows builds and tests PASS. Actual GTA execution, rendering, attached-engine IPC and server compatibility remain UNVERIFIED.** A source integration path is not an observed gameplay result.

## Source audit: traced, not inferred from Phase 6 descriptions

Pinned MTA source: `1872235d9331ad74ba7f57de49e8346a55580be6`. The listed upstream edits are applied reproducibly by `scripts/apply-native-runtime.py`, not committed vendor-tree modifications.

| Area | Actual path and finding |
| --- | --- |
| Bootstrap | `engine/host/main.cpp` launches the exact sibling `Multi Theft Auto.exe`, not a guessed running GTA PID. Loader `CInstallManager::SetMTASAPathSource`, `DiscoverGTAPath`/`GetGTAPath`, `GetGameExecutablePath`, `LaunchGame` and `StartGtaProcess` retain upstream supported-installation discovery and validation. `StartGtaProcess` uses `CreateProcessW` with inherited environment. The winmm loader proxy resolves the launcher's parent directory, loads that installation's netc/core, applies directory information and calls `InitializeCore`. No custom GTA injection or executable bypass was introduced. |
| IPC discovery defect | Phase 6 opened the single-instance pipe with access zero to discover its PID, closed it, then opened it again for Exchange. That probe consumed the server connection and raced the actual request. Discovery now checks server PID/core path and exchanges the authenticated request on the **same** pipe handle. The process handle is retained, rather than trusting a window title or a global process-name search. |
| Session boundary | Owner generates random session/token, passes a sorted custom Unicode environment to the loader; loader's direct child inherits it. The old ShellExecute fallback could broker a different environment: native sessions now fail explicitly instead of silently taking that fallback. The server copies the token and removes control variables from GTA's environment after successful capture, preventing later children inheriting them (not retroactively removing copies from earlier children). User-only pipe ACL, token, replay checks and server identity checks remain. |
| Engine thread | PipeServer's worker performs only transport/validation. Its bounded mailbox dispatches Runtime operations from the actual core frame pulse. An IPC timeout does not imply engine success. Polling on the owner thread does not advance engine state. |
| Initialization/states | CCore construction, initialization and actual network readiness drive Start/Initialize/EngineReady. CConnectManager drives ConnectRequested only after native validation/network start. Packet handler's actual STATUS_JOINED drives Accepted. Resource download queues and their completion drive resource events. GameplayVerified requires joined status, loaded game, actual network connection, the upstream ingame event, no initial transfer and a non-editor session. These source hooks already existed in Phase 6 and were traced, not replaced with timers. |
| Connect/resources | The real server browser reads native nick/password/settings and invokes CConnectManager::Connect. Its existing server detection, join packets, mod startup and CResourceFileDownloadManager HTTP/group/resource activation remain unchanged. Private IPC Connect also uses CConnectManager, not a console command or a replacement network protocol. Server version/bitstream incompatibilities still fail; no blanket 1.6/1.7 interoperability claim. |
| CEGUI/render/input | Menu windows are created/destroyed through CLocalGUI alongside its real CEGUI windows; rendering remains the existing CEGUI/DX9 lifecycle. Phase 6's menu-opacity change alone was insufficient as a control policy. This phase includes the menu in both forced-cursor visibility and cursor-control suppression, while preserving the server's cursor preference when closed. Escape now opens XMP through the existing console/chat/key-capture/server-key handling path; repeated Escape cannot immediately re-toggle it. F10/xmpmenu remains supported. Actual rendering/device-reset/input behavior still needs GTA. |
| Roster/scoreboard | The old GetPlayerNames API returned nametag text and no ping. A bounded v3 same-process snapshot now reads actual CClientPlayer::GetNick and GetPing through CClientPlayerManager. The native menu shows count, names and measured/replicated ping, with 128-row pages and explicit previous/next controls. Count is not fabricated; page offsets reset after roster shrink. No universal score field exists in MTA: custom server score/columns and the server's Tab scoreboard resources are deliberately preserved, not invented or intercepted. |
| Chat | Native Chat closes XMP's menu and invokes CCore::EnableChatInput("chatboxsay"). Existing CChat submits through CCommands; deathmatch ClientCommands maps chatboxsay to say and sends the existing command bitstream. Existing T/Y binds, server handlers and chat echo packets remain intact. This is reused actual chat plumbing, not a new mock chat backend; sending/receiving was not exercised on a server here. |
| Disconnect/return | GUI and IPC share RequestDisconnect: close XMP menu, request mod unload if loaded, otherwise abort the actual connection and observe completion. Existing TryStop returns to the native main menu and resets game/network/chat. Incidental Abort while not connecting no longer generates a false Disconnected event. |
| Shutdown | Audit found upstream CCore::Quit normally calls TerminateProcess after mod unload, and loader watchdog/cleanup can kill the game. Established native-control sessions now stop IPC/GUI and take ExitProcess's normal process-detach path after existing mod unload. Native loader sessions skip startup/quit automatic termination and cleanup killing. Non-native upstream recovery behavior is retained. A stalled native shutdown is reported/unconfirmed, never repaired by owner force-kill. This changed GTA detach path is **not yet runtime-validated**, including possible detach deadlocks/crashes. |

## Implemented files

Product: `engine/host/main.cpp`; `engine/native/{ControlClient.h,GameSnapshot.h,Menu.cpp,MenuText.h,Protocol.h,Runtime.cpp,Runtime.h,control-client.cpp}`; `scripts/apply-native-runtime.py`.

Tests: `engine/test/{fixtures/StdInc.h,native-coordinator.cpp,native-menu-fixture.cpp,native-pipe-windows.cpp}`; `scripts/test-native-runtime.py`.

The owner now provides native Servers and Settings/Nickname actions, plus real engine nickname/server details in status replies. These use the existing game browser/settings, not a parallel Electron configuration store. Bootstrap process handles also allow an observed failed/cancelled bootstrap to return to a manual Start retry, rather than remaining permanently stuck at launched=true. No automatic duplicate game launch is asserted safe.

## Windows and local results

- [Final Windows run 47924594984](https://github.com/TarikhShow/XMP/actions/runs/47924594984): **SUCCESS** at product source `5675c4a`. Independent pristine baseline and patched full MSVC x86 engine builds, source inclusion/header equality, PE/export checks, owner child-environment self-test, actual Windows pipe tests, existing complete-runtime regression and installer lifecycle tests.
- Real Windows IPC additionally starts a **separate OS server process**, checks rejecting and accepting discovery callbacks on the same connection, inherited capability, response receipt and cooperative child exit. Its engine handler is **SIMULATED**, not actual core/GTA dispatch. Wrong-token child, replay/version/length/opcode rejection, PID mismatch, timeout/stale-work, disconnected-peer and cancellation coverage is retained.
- Native coordinator: **2,116 fixture assertions**; menu snapshot/pagination/roster-shrink/chat/settings/focus/disconnect/cleanup fixture PASS under strict Linux compilation and ASan/UBSan. GUI callbacks are simulated, not CEGUI render proof.
- Patch composition/drift/duplicate contracts PASS against the pristine pin, including loader, input, cooperative exit and actual GetPing source anchors. Local CP1252 decoding failure in a newly added source assertion was fixed using reversible latin-1 reading; final tests pass.
- Node **42/42 PASS** after restoring locked dependencies with npm ci; initial missing-dependency failures were environment setup, not silently counted as passes. Existing four packaging fixtures also pass; their synthetic data is not an actual package.
- Intermediate Windows runs [47923112272](https://github.com/TarikhShow/XMP/actions/runs/47923112272), [47923487644](https://github.com/TarikhShow/XMP/actions/runs/47923487644), [47923512894](https://github.com/TarikhShow/XMP/actions/runs/47923512894), [47923638995](https://github.com/TarikhShow/XMP/actions/runs/47923638995) all completed SUCCESS. They are intermediate revisions, not substitutes for the final build.
- [Latest artifact inspection 47927344084](https://github.com/TarikhShow/XMP/actions/runs/47927344084): **SUCCESS**, independent complete ZIP rehash and actual latest owner window startup/capture/confirmed close. Start was **not clicked**. PNG `evidence/phase7/native-owner-WINDOWS-NOT-GTA.png` is an original Windows capture, not a generated game screenshot.
- [Phase 6 artifact regression 47927351572](https://github.com/TarikhShow/XMP/actions/runs/47927351572): **SUCCESS**, independently downloaded and verified the existing Phase 6 complete artifact from run 47676796012: all 952 file sizes/hashes and original ZIP SHA `ca175684954217bab34c099b4000790dec9e5eea58224713812f1e9de8b5301b` preserved. This old binary is a regression baseline, not Phase 7 functionality proof.

Raw runs, check annotations, decoded summaries and original owner capture are in `evidence/phase7/`. Full compiler logs remain in linked CI artifacts. Actual native engine runtime tests cannot be claimed from these fixture/transport tests.

## Existing runtime output, not a new packaging system

[Phase 7 complete runtime artifact](https://github.com/TarikhShow/XMP/actions/runs/47924594984/artifacts/16106428416)

`XMP-Native-5675c4a08d7b-UNVALIDATED-GAMEPLAY.zip`: **952 files**, **225,721,435 bytes**.
SHA-256: `59c2e72372a68a298d3cbaac532b2402cfe51db1cb9d391d3ebc773c98977c9e`.
This is the nested runtime ZIP hash, not the GitHub wrapper digest. Existing artifact retention is seven days. No GTA content. Licensing/attribution remain intact.

## Explicit runtime gates and concise owner procedure

GTA launched here: **NO**. In-game XMP menu rendered here: **NO**. IPC with a running GTA/core instance verified here: **NO**. Existing MTA server connection tested here: **NO**. No authorized interactive Windows/GTA installation was supplied; hosted CI is not such a station. No repeated self-hosted runner probes or credential requests were made.

On an authorized interactive Windows station with supported legitimate GTA:

1. Use the verified Phase 7 runtime and Start XMP; complete normal game selection. Require actual Ready/engine PID, not merely an owner window. Cancelled startup must allow retry; initialization failures must not claim connected/gameplay.
2. Settings/Nickname: set the player identity using native settings. Servers: use the native browser to select an authorized compatible MTA test server (saved passwords stay in upstream native handling). Confirm connection/resource stages against actual activity; failure must not report InGame.
3. In GTA, use F10 and Escape. Verify visible native menu, mouse hit-testing, no movement/fire/control leakage, scroll/paging, close/resume, console/chat exclusion, alt-tab and renderer/device reset. Compare names/ping with real server data; test roster changes and more than one page where possible.
4. Chat through the native Chat button and normal T/Y binds; verify reception on another actual client. Exercise the server's existing Tab scoreboard/custom resources. Do not treat the generic name/ping roster as implementation of arbitrary server scoring rules.
5. Disconnect while connecting, downloading and in-game; require actual Ready/native main menu, then reconnect. Stop game after acknowledgement and verify actual process exit. On a hang, preserve the failure: owner/loader must not silently kill it or claim Stopped. Specifically inspect the new normal-detach shutdown path.

These are remaining **runtime acceptance gates**, not routine build steps delegated to the owner. Session recovery after owner crash, final premium UI polish, exhaustive low-resolution/RTL behavior, and end-to-end server/resource compatibility are not certified by this phase. No Beta/release is authorized by these results.
