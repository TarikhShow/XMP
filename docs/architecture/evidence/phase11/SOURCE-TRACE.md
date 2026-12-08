# Phase11 pinned native integration trace

Pinned upstream: `1872235d9331ad74ba7f57de49e8346a55580be6`.
Integration is applied by `scripts/apply-native-runtime.py`; context mismatches
abort rather than silently skipping hooks. This is source analysis, not GTA execution.

| Product action / observation | Actual path retained |
| --- | --- |
| Bootstrap / attachment | `engine/host/main.cpp`: complete-runtime preflight, normal `Multi Theft Auto.exe` bootstrap, same-connection named-pipe PID verification, own-core/process-image verification, inherited random capability, actual process handle supervision. No elapsed-time connected success. |
| Connection / server discovery | `engine/native/Runtime.cpp` -> existing `CCore::GetConnectManager()->Connect`; `OpenBrowser()` uses existing native server-browser UI. Hooks in `Client/core/CConnectManager.cpp` emit ConnectRequested, timeout/rejection, Abort/disconnect. Packet format and discovery protocol are not replaced. |
| Nickname | Pinned `Client/core/CSettings.cpp` uses `IsValidNick` and `CVARS_SET`; public `CCore.h` exposes `SaveConfig` / `IsValidNick`; `CCore.cpp` enforces bytes 33–126 and MTA nickname length. New authenticated `SetNickname` dispatch calls those existing paths only Ready/Error and not shutdown. The CVARS const-char-pointer overload is used after an actual MSVC failure exposed an invalid SString array construction. |
| Acceptance / resources | Existing mod network hooks relay Accepted separately from resource-start/resource-finish and GameplayVerified. `Client/mods/deathmatch/logic/CResourceFileDownloadManager.cpp` completion is not treated as gameplay. The bounded observation ring is read by the owner. History requires this request's observed ConnectRequested revision, then Accepted, without an intervening superseding request/failure/disconnect. Missing/gapped correlation does not create a recent entry. |
| Menu rendering | `Client/core/CGUI.cpp` creates/destroys native menu objects with the existing local GUI; `engine/native/Menu.cpp` uses native CGUIWindow/labels/buttons/memo rendered by the existing MTA GUI/DX9 path. Unchanged layout geometry is now cached; resolution/RTL changes invalidate it. |
| F10 / Escape / input | `Client/core/CKeyBinds.cpp` preserves script-created binds and gates the built-in xmpmenu exception through CanOpenMenu. `Client/core/CMessageLoopHook.cpp` closes a visible XMP menu on Escape keydown and suppresses its next Escape character, retaining upstream main-menu fallback. Menu open/close selects INPUT_CORE / INPUT_MOD and restores server cursor ownership; modal/chat/console/focus guards prevent deliberate stealing. Physical key/focus behavior is still BLOCKED for GTA acceptance. |
| Chat | Menu action closes the hub then calls existing `CCore::EnableChatInput("chatboxsay", ...)`, guarded by real lifecycle InGame. This is not a local echo or independent transport. No new server chat channel or fake messages. End-to-end chat is BLOCKED. |
| Player roster | Existing mod snapshot command exposes actual player identities/ping with bounded pagination via `GameSnapshot.h`; Menu formats that snapshot. Missing/unloaded mod data remains unavailable. Server resource scoreboard bindings/Lua scripts remain untouched; roster is not represented as a universal replacement scoreboard. |
| Download / interrupted work | Transfer bytes come from the existing CTransferBox and resource-manager paths. Existing MTA transfer/cancel/error behavior is retained; no fabricated percent completion or new resume guarantee. Real interrupted download behavior needs GTA/server acceptance. |
| Disconnect | Runtime requests mod unload or ConnectManager Abort and observes actual Disconnected through the pinned CModManager / cancellation hooks. Menu closes, native owner restores on an observed disconnect; no successful disconnect is inferred from clicking. |
| Shutdown / crash / exit | Existing cooperative engine shutdown with response receipt is retained. Real process exit restores owner and clears deferred work. Crash observation now supersedes an older error but retains first generic failure otherwise. Existing error text/privacy filtering is retained. No force-kill recovery or fabricated crash reason. |

## Compatibility / validation limits

No Phase11 changes to network packet structures, Lua API, server resources,
server-defined HUD/scoreboard bindings, or release/Beta handshake/version rules.
The pinned custom MTA 1.7 runtime can still be rejected by an existing server;
no production compatibility is claimed without the real connection test.
GPL attribution and upstream credits remain; no GTA content was added.
The native owner works without Electron; the legacy launcher tests remain regression
coverage, not the Phase11 product UI. Existing shell/bridge architecture is preserved.

English/Persian menu text and alignment branches, 640x480 fixture layout, modal
focus gates, chat callbacks and roster pagination are model/fixture coverage only.
Actual Win32 pre-game desktop controls are separately exercised on Windows; they
are English, not a completed Persian/RTL desktop. No claim of genuine in-game
Persian shaping, physical keyboard navigation, server scoreboard compatibility,
GPU rendering, low-end FPS or successful GTA restart follows from either test.
