# XMP real client architecture — reality audit and first native increment

Follow-up implementation and current limitations: [Native increment 02](XMP-NATIVE-INCREMENT-02.md). The first-increment audit below is historical; the follow-up does not certify a finished native lifecycle migration or successful gameplay.

Date: 2026-12-05. Scope: first execution cycle, not completion of the transformation.

## Evidence rules and source baseline

Inspected a local checkout of `multitheftauto/mtasa-blue` at **1872235d9331ad74ba7f57de49e8346a55580be6**, the SHA pinned by `.github/workflows/build-desktop.yml`. Paths below are relative to that upstream tree unless prefixed `XMP:`. The checkout is ignored (`upstream/`); upstream code and licenses are not replaced. Inspection establishes implementation locations, **not successful gameplay**.

The existing 2.1.0-beta.1 release remains available and unchanged. Its Windows installer/Shell evidence does not certify multiplayer sessions. No new Beta is authorized by this document's acceptance gates alone.

## 1. Verified current architecture

```text
XMP Electron renderer (launcher/ui)
  -> restricted preload -> launcher/main.cjs
       -> settings, discovery, installation/update services
       -> services/client.cjs (desktop coordinator)
            -> launches Multi Theft Auto.exe with optional mtasa:// target
            <- authenticated v1 telemetry pipe from core/game DLLs

Native engine, not Electron:
Client/launch/Main.cpp -> loader.dll DoWinMain
Client/loader/Main.cpp + MainFunctions.cpp -> GTA launch/injection path
  -> Client/core/CCore.cpp + CModManager.cpp
       -> game_sa / multiplayer_sa / gui / network interfaces
       -> mods/deathmatch/logic/CClientGame.cpp
            -> CPacketHandler / CNetAPI
            -> resources / Lua / entities / synchronization / input / drawing
```

Electron currently owns the **desktop coordination policy**, session guard, launch request and distribution UI. It does not implement GTA simulation, resource execution or multiplayer networking. The native loader actually creates the GTA process (`MainFunctions.cpp`, `CreateProcessW`, `LaunchGame`). Replacing Electron does not require replacing this proven upstream loader with another injector.

### Subsystem map: inspected files and boundaries

| Responsibility | Actual source | XMP integration decision |
|---|---|---|
| Native executable entry | `Client/launch/Main.cpp`, `Client/loader/Main.cpp` | Retain executable/loader handoff; later introduce native XMP startup orchestration here, not in a second engine |
| GTA launch, compatibility checks, injection | `Client/loader/MainFunctions.cpp`, `GameExecutablePatcher.cpp` | Keep upstream game-version safety; no patch/injection rewrite in this cycle |
| Core pulse, menu, shutdown | `Client/core/CCore.cpp`, `CModManager.cpp` | XMP native adapters attach here; Quit intent is not OS-confirmed exit |
| Connection attempt, version/auth failures | `Client/core/CConnectManager.cpp` | Observe existing branches; never bypass authentication, sidegrade requirements or change protocol |
| Network interface and packets | `Client/sdk/net/CNet.h`, `Client/mods/deathmatch/logic/CNetAPI.cpp`, `CPacketHandler.cpp` | Preserve packet handling and synchronization; net implementation has external binary/provenance constraints |
| Join and world readiness | `Client/mods/deathmatch/logic/CClientGame.cpp` | Distinguish transport, join, game initialization and resource states |
| Resource download/execution | `CResourceFileDownloadManager.cpp`, `CDownloadableResource.cpp`, `CResourceManager.cpp`, `CResource.cpp` in deathmatch/logic | Observe queue transitions; retain hashing/download/execution behavior and Lua events |
| Lua | `Client/mods/deathmatch/logic/lua/CLuaManager.cpp`, `CLuaMain.cpp`, `CLuaFunctionDefs.*` | Keep upstream VM/export semantics; no resource-supplied desktop commands |
| Native menu/GUI | `Client/core/CMainMenu.cpp`, `CGUI.cpp`, `Client/gui/CGUI_Impl.cpp` | Existing CEGUI DirectX9 rendering is the first native UI candidate; test focus and font shaping before changing menus |
| Rendering | `Client/core/Graphics/CGraphics.cpp`, `Client/game_sa`, `Client/multiplayer_sa` | Use existing device/reset/frame lifecycle; no extra browser overlay as default |
| Chat/team chat | `Client/core/CChat.cpp`, `CCommandFuncs.cpp`, deathmatch command/resource paths | Preserve commands and server scripting; XMP visual host must not intercept or replace server-owned behavior blindly |
| Scoreboard/player list | No dedicated native scoreboard implementation found by filename/source search in inspected client tree | Do not assume a native class exists; inventory server resources and suppression/customization semantics before adding a fallback |
| Map/radar | `Client/mods/deathmatch/logic/CPlayerMap.cpp`, `CClientRadarAreaManager.cpp`, `CClientRadarMarkerManager.cpp`, `Client/sdk/game/CHud.h` | Integrate existing map/radar data and respect server HUD rules |
| Input/controls | `Client/core/CKeyBinds.cpp`, deathmatch `CScriptKeyBinds.cpp` | Centralize overlay focus; preserve GTA, console and server bindings |
| Settings/audio/video | `Client/core/CSettings.cpp`, `CClientVariables.cpp`, `Client/game_sa/CSettingsSA.cpp` | Native settings remain authoritative; do not label Electron appearance preferences game settings |
| Discovery/query | `Client/core/ServerBrowser/CServerBrowser*.cpp`, `CServerList.cpp`, `CServerInfo.cpp` | Prefer native existing query machinery; compare actual returned fields/cancellation before reuse |
| Configuration | Native settings + XMP `launcher/services/settings.cjs` | Currently separate stores; needs explicit migration/versioned ownership, not silent overwrite |
| Distribution/updating | Upstream loader/install + `Client/core/CVersionUpdater.cpp`; XMP installer/services/workflows | Existing `desktop-engine.py` diverts executable updates; this must migrate with native distribution ownership |
| Engine/desktop communication | XMP `engine/XmpBridge.h`, `scripts/apply-bridge.py`, `launcher/services/bridge.cjs` | Local authenticated telemetry only, not an engine-control protocol |

## 2. What XMP already changed

- `scripts/apply-branding.py`: images, skin, presentation strings and icons. These are branding, not a new multiplayer architecture.
- `scripts/desktop-engine.py`: upstream executable update/sidegrade launch policy redirects to desktop updates. Incompatible server versions remain incompatible; compatibility risk, not a protocol feature.
- `scripts/apply-bridge.py` / `engine/XmpBridge.h`: core/game telemetry hooks, heartbeat and connection/error/exit observations.
- `launcher/`: Electron interface, desktop coordinator, public-master discovery, persistence, installation verification/repair helpers and update UI.
- Installer/build support and manifest/completeness checks: distribution plumbing, not gameplay proof.

### Electron dependency map

`launcher/main.cjs` depends on Electron window/dialog/IPC and electron-updater. `preload.cjs` is the renderer capability boundary. `services/client.cjs` uses Node processes, timers and Bridge, but no direct Electron import; it can inform a native coordinator specification, not be relabeled native. `services/servers.cjs` fetches master discovery data; it does **not** implement active per-server ping/query. `settings.cjs` stores desktop preferences, favorites/history and recovery guard. `install.cjs` and `processes.cjs` use host filesystem/process facilities. None of these services provides native in-game rendering.

Lite/Balanced/Premium currently select desktop CSS/effect/cache preferences; cache and acceleration are startup settings. No measured in-game profile or CPU/GPU improvement is established. Native game video/audio/control configuration is not synchronized with those profiles.

## 3. Lifecycle facts and gaps

1. Desktop launches the native bootstrap; bootstrap exit alone does not mean GTA exit.
2. Loader starts/integrates GTA; core pulses and network readiness follow native code.
3. `CConnectManager::Connect` requests connection; rejection paths and errors must stay failures.
4. `CCore::IsConnected()` returns main-menu `GetIsIngame()` at this pin. **It is not proof of network/world readiness.** Existing `loading` observation must not assert Playing.
5. `CPacketHandler` has explicit joining/joined handling. Existing `connected` telemetry observes the game-loaded/event branch with network check and editor exclusion; the exact ordering is still a runtime validation target.
6. `CClientGame` calls `GetGame()->Initialize()` after the event branch. This cycle adds a separate **gameInitialized** observation immediately after that call returns. It is not proof all resources finished.
7. `CResourceFileDownloadManager` queues resource files; resources can arrive after joining. This cycle adds **resourceLoading** only at empty-to-nonempty pending/active queue transition. It means work queued, not bytes received or script success. No resource names, paths, URLs or script payloads cross the Bridge.
8. Abort, mod destruction, Quit and process disappearance are distinct. UnexpectedExit is not a proven crash; crash dump correlation/recovery remains missing.

Missing: bidirectional authenticated commands/acknowledgments, native coordinator ownership, state snapshot/reattach, complete resource progress/completion semantics, player join/leave observations suitable for UI, crash attribution/recovery, native XMP in-game menu/chat/scoreboard integration and full discovery queries.

## 4. Target: three coordinated systems

### A. XMP Client

Progressively move user-facing startup/browser/preferences into native hosts reusing `Client/core` GUI and connection APIs. Keep Electron as a development/support front end until feature parity and performance evidence exist. One session identity, diagnostics vocabulary, language/design tokens and native lifecycle authority. No new account/social/store backend in this scope.

### B. XMP Game Core

Keep upstream loader, GTA integration, networking, resource/Lua and synchronization intact. Maintain small fail-closed patch adapters in `scripts/` and XMP-owned native headers/sources in `engine/`; do not scatter proprietary logic through upstream networking. Native core owns truth; front ends request actions and observe outcomes. Provider abstraction at discovery/connect entry points only, not a parallel packet stack.

First new native seam: `engine/XmpNativeStatus.h`, installed into core by `scripts/apply-native-client.py`. Native `xmpstatus` command reads **live** `IsNetworkReady`, `GetModManager()->IsLoaded`, and `GetNetwork()->IsConnected` on the command thread and prints separate facts to the existing native console. It needs neither Electron nor a pipe. It never says Playing. No input forwarding, credential exposure, process manipulation or ABI changes. Scripted binds disabled. This is diagnostics infrastructure, **not the finished native client**.

### C. XMP In-Game UI

First evaluate existing CEGUI/DirectX9 and `CChat`, `CPlayerMap`, input focus and resource rendering order. Share semantic charcoal/ivory/champagne tokens, spacing and localization messages with desktop; do not embed a disconnected HTML page. Persian requires actual font shaping/RTL tests, not string reversal. Preserve server resource HUD/chat/scoreboard ownership; provide fallback UI only with tested coexistence policy. Do not add a second always-visible scoreboard over a server's scoreboard.

## 5. Bridge boundary and security

v1 remains a bounded authenticated NDJSON telemetry protocol with per-launch secret/session, source/epoch/sequence, PID consistency and allowlisted events. This cycle adds two optional game-source events without changing existing meanings. Old hosts may ignore them; new hosts must not require them to assert Connected. Desktop records observation timestamps only; absence is unknown, not failure or success.

Before control commands: define a separate negotiated capability/version, authenticated native receiver, current-user Windows pipe ACL, OS peer/process ownership validation, request IDs/replay bounds, typed connect/disconnect payloads, explicit engine-thread queue and response/error mapping, no arbitrary commands or Lua/paths, credential lifetime and DLL unload tests. Environment-token authentication and first-message PID pinning are not strong isolation from a compromised same-user process. No TCP control server. Telemetry loss needs snapshots; heartbeats alone cannot restore state.

## 6. Concrete change map

| Milestone | XMP files / upstream components requiring work |
|---|---|
| This cycle: native diagnostics + missing observations | `engine/XmpNativeStatus.h`, `scripts/apply-native-client.py`, `scripts/apply-bridge.py`; upstream `CCore.cpp`, `CClientGame.cpp`, `CResourceFileDownloadManager.cpp`; additive desktop consumers/tests |
| Native coordinator/control | New XMP native coordinator and secure channel; `CCore` pulse/shutdown, `CConnectManager`, loader process handoff; replace desktop ownership only after validation |
| Native startup/browser | `CMainMenu`, `CGUI`, `ServerBrowser/*`, `CSettings`, `CKeyBinds`; native settings adapter and language catalog |
| In-game host | `CGUI`/`Graphics`, `CChat`, `CClientGame`, `CPlayerMap`, resource ownership/input adapter; player list sourced from actual client entities |
| Distribution migration | `desktop-engine.py`, updater integration, native startup/install manifest; preserve existing installer until replacement works |

## 7. Compatibility risks

- Server-required engine revisions and disabled upstream sidegrades can prevent joining; never claim every public server works.
- Mutable downloaded engine dependencies/network binaries limit reproducibility. Preserve GPL and notices and audit binary provenance.
- Native x86 game/bridge ABI must remain; x64 Electron is a temporary independent process, not grounds for an x64 game rewrite.
- Header copies must be identical across hooked game translation units; no per-TU state with invented session authority.
- Telemetry is best effort and currently incurs bounded wait plus cancellation completion; no measured frame-time guarantee.
- Resource queue entry is not download completion, resource execution, or player-ready state. Later downloads are normal during play.
- Native commands must avoid server command conflicts (`xmpstatus` is namespaced but requires coexistence testing).
- GUI device reset, alt-tab, cursor/key capture, DPI, RTL and low-end overhead require actual Windows/GTA evidence.

## 8. Phases and real acceptance gates

0. **Reality audit:** this source map and gaps recorded. Code presence never upgrades a feature to runtime PASS.
1. **Native foundation:** this increment supplies a native diagnostic seam and observations. Next: compile full Win32 engine, run xmpstatus with desktop closed, implement negotiated secure native coordinator. Acceptance: actual engine commands/events, no fabricated timers, startup/shutdown ownership verified.
2. **Real lifecycle:** legally installed supported GTA SA on Windows; start/init/connect/resource load/play/disconnect/exit/relaunch and rejection/timeouts. Correlate native events with game/network/log evidence; no credentials in artifacts. External legal game installation is missing here.
3. **In-game experience:** native menu, chat/team chat, server-coexisting scoreboard, status/notifications. Acceptance: captured actual gameplay, keyboard/focus/server resource tests; English/Persian layouts. Currently NOT IMPLEMENTED as XMP systems.
4. **Unified client:** real browser queries/details/favorites/history/profile/settings/control/audio/video/language/diagnostics/update paths backed by native state. Desktop can be retired only after native parity; no removal of working Beta beforehand.
5. **Compatibility/performance:** multiple public servers with permission/non-disruptive connections, resource compatibility/error/disconnect cases, low-end and high-resolution hardware. Measure startup wall time, private working set, idle CPU, GPU where available and frame-time overhead on recorded hardware. Lite must change real settings; no improvement claims without before/after captures.
6. **Beta:** real game tests plus installer upgrade/repair/uninstall preservation/recovery. Publish next prerelease only after those gates; green CI or Shell screenshots are insufficient.

## 9. First-cycle evidence classification

See `docs/architecture/XMP-NATIVE-INCREMENT-01.md` for exact commands/results. This document intentionally does not certify phases 1–6 complete.
