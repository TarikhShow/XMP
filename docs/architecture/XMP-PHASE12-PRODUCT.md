# Phase12 — real-game acceptance path, Persian desktop and native polish

## Revision and scope

Starting commit: `b33dd17d11fa887d5d446e643a73c4dd8c5c6c00`.
Final implementation / validation source:
`fd0a0cc00628daf72c60cbcd65c2fe0b3c603915`.
Branch: `arena/9b9dce2f-xmp`; subsequent commits contain documentation/evidence only.
Pinned MTA: `1872235d9331ad74ba7f57de49e8346a55580be6`.
No main update, force push, release or public installer. Phase10 installer/runtime
acceptance is retained unchanged; candidate runtime changes are not claimed to be
in the old installer.

The workspace files initially matched Phase11 but local Git metadata still pointed
at the initial base. Fetched the exact existing remote branch and reconciled only
branch/index metadata, preserving every workspace file and the published history.
No source reset/cleanup or branch switch was used.

## Delivered product changes

### Native Persian/English desktop

- Full catalog for the desktop's own navigation, profile/address controls, status,
  action dialogs, diagnostics and acceptance handoff, with a persistent language
  switch. No Electron dependency.
- RTL mirrored positions, native RTL reading/alignment and left scrollbars;
  Persian search is explicitly right aligned. Hostname/port and ASCII nickname
  edits remain LTR; saved addresses use directional isolation inside Persian rows.
- Existing real saved/favorite/recent model, direct-connect, profile, native engine
  settings/browser/menu actions are retained. No invented live listing, ping,
  player count, connection progress or reachability was added.
- Minimum window size 640x480; actual Windows font extents test long Persian
  static/button captions. Controls/actions do not overlap or leave the viewport.
- Fixed actual keyboard navigation: initialize child focus, own WM_NEXTDLGCTL and
  route Tab/Shift-Tab through the native tab order. Tests verify UI-thread focus
  movement, not merely that an injected message was sent.
- Engine-returned technical identity values are not run through the desktop text
  translator; a nickname resembling a UI label is not silently rewritten.
- Nickname timeout wording no longer claims the mutation did not happen when its
  acknowledgement was lost. Subsequent actions are not requested after rejection
  or unavailable confirmation; the draft is retained.

Desktop language is a local UI preference. The original engine's browser/settings
and the XMP in-game hub use its real `locale` setting (`fa_IR` assets are present
in the pinned source). Use Engine settings to choose that language. Switching the
pre-game desktop does not silently rebuild a running engine's UI or overwrite its
settings. Genuine Persian shaping/rendering inside GTA remains untested.

### One-click real-game acceptance

A distinct **Real Game Acceptance** control hands off from the **idle** native hub:
closes the old owner, waits for its worker, releases its mutex, then starts the
installed acceptance script. Active-game handoff is refused instead of orphaning
an authenticated session or starting a conflicting second owner. This is different
from Diagnostics / GTA check, which remains non-launching preflight.

The owner path verifies full manifest integrity, x86 owner/bootstrap/engine,
registered GTA locations or a normal folder picker, supported classic US/EU 1.0
signature, and official DirectX dependencies. On success it launches the real
native owner with diagnostics and the normal bootstrap. No fake server handler or
automatic timer asserts a connected/playing state.

Fixed a real path-selection gap: the folder validated by the diagnostic was not
necessarily the one the loader would use from its Common registration. The pinned
GetGamePath hook now uses the acceptance-selected folder **for that capability
session only**, validates the normal known file and retains all subsequent normal
loader version/file checks. It does not change shared registration or bypass
compatibility/license checks. Discovery now includes Common registration too.

The report opens automatically as self-contained local Persian/English HTML with
named statuses, component/reason/recovery, exact missing DLLs, official Microsoft
recovery link, readable event timeline and numeric observations. JSON, raw numeric
events and text fallback are saved automatically. No developer command sequence,
manual log collection or automatic upload is required.

After an actual recognized game process, an optional bilingual owner-observation
form captures rendering, Escape/input, keyboard/mouse, chat delivery, server
scoreboard and disconnect/return observations. They remain **OWNER-REPORTED**,
not automatic PASS checks or invented machine evidence. The artifact classification
is not promoted by checkbox answers.

Owner-facing instructions, including Persian:
[XMP-REAL-GAME-ACCEPTANCE.md](XMP-REAL-GAME-ACCEPTANCE.md).

### Meaningful engine instrumentation, not replacement systems

- Existing authenticated IPC and process/image checks remain. Acceptance additionally
  records exact runtime-owned module path matches for core/client/cgui/game_sa/
  multiplayer_sa, with numeric PID/module mask and no private paths in reports.
- Real engine Diagnostics samples existing mod snapshots for roster total/count and
  actual transfer bytes/transfer flag. Menu creation is counted separately from
  visibility/input claims. Completion is the real resource lifecycle observation,
  not bytes divided by a guessed total or gameplay inferred from downloads.
- Added hooks on pinned **CChat -> CCommands::Execute(chatboxsay)** submission and
  **CPacketHandler::Packet_ChatEcho -> onClientChatMessage -> ChatEchoColor** path.
  Only counters cross the same-process audit entry; no chat text/player identity
  collection, network packets, Lua semantics or server messages are modified.
- Chat submission/echo, chat-input request, roster availability and server-owned
  scoreboard are distinct checks. None proves the operator's own message round trip.
- Completed the Persian in-game navigation hint, including closing the menu before
  the server-owned scoreboard. Existing CEGUI/DX9 rendering, modal/focus guards,
  Escape restoration, real chat input, roster pagination, server binds/resources,
  normal disconnect and cooperative shutdown remain the integration paths.

No universal scoreboard resource or Tab binding was fabricated. No fake MTA
networking, resource runner or gameplay subsystem was introduced.

## Lifecycle gaps and gates

| Stage | Work / evidence boundary |
| --- | --- |
| Runtime/prerequisites | Actual scripts check full manifest/PE architecture and named x86 optional DirectX DLLs; official Microsoft recovery only. Installed missing-runtime failure/report path tested on Windows. Real owner dependency install/recheck not performed here. |
| GTA selection | Common registrations plus picker; conservative signature check; selected path now reaches normal loader without persistent registry mutation. A legitimate authorized installation is still required. |
| Bootstrap -> engine | Normal source loader, inherited capability, same-connection PID/image/core verification. A process PID is not accepted as authenticated engine/gameplay success. Actual GTA execution remains BLOCKED. |
| Connection/server | Real native browser/ConnectManager and its timeout/rejection/error states. Custom pinned MTA 1.7 can be rejected by servers; no live server compatibility is certified. |
| Resources/game state | Real download-manager events and numeric snapshot bytes. Cached/no-file sessions may have no progress observation and stay BLOCKED. Resource completion is not gameplay acceptance. |
| Menu/chat/roster/input | Instrumentation and native paths compiled; Windows fixtures remain SIMULATED. No rendered GTA pixels, physical in-game input or server-owned scoreboard executed here. |
| Disconnect/shutdown/relaunch | Existing native unload/Abort/cooperative shutdown and actual exit supervision retained. UI focus defect fixed. Repeated real-GTA sessions/crash recovery remain BLOCKED; no automatic force kill/relaunch. |

## Windows and local validation

Final-source run: **48160734314**. Final independent job: **147812224581**.

**Actual focused Windows checks PASS:** MSVC x86 native owner/control compilation;
real pipe auth/replay/version/invalid/identity/timeout/receipt/cooperative-exit API
checks (engine handler **SIMULATED**); actual Win32 favorite/search/profile,
normal close/restart, language restore and en/fa switching; RTL position/style,
LTR address exception; 640x480 bounds/non-overlap and long-caption font extents;
actual UI-thread Tab focus movement.

**Actual installed PowerShell 5.1 PASS:** syntax parsing; missing-runtime diagnostic
fails safely with package FAIL, game BLOCKED and actionable recovery; local English
and Persian HTML generation without external scripts. Numeric event and prerequisite
presentation cases are explicitly **SIMULATED fixtures**, not game observations.
Raw focused results: `evidence/phase12/windows-focused-tests.json`.

Hosted-runner desktop sample: startup **476.0589 / 91.5214 ms**, working set
**16,175,104 bytes**, measured CPU **0 ms over 1,004.8932 ms** idle. Finite timer
resolution; not zero-CPU guarantees, comparative benchmarks, low-end certification
or GTA memory/FPS. The idle worker still waits on an event, not added polling.
Extra module/snapshot audit sampling is limited to an explicit diagnostic session.
No cosmetic Lite/Balanced/High profiles were added.

Local strict g++ coordinator/protocol **2,130 assertions PASS**, menu and desktop
models PASS; pinned-source hook composition/drift checks PASS; fixture package tests
**4/4 PASS**; legacy Node regression **42/42 PASS**. All these engine/UI/source models
are simulated/static, not a GTA session.

**Full final-source Windows build/package SUCCESS:** run `48160734314`, source
`fd0a0cc00628daf72c60cbcd65c2fe0b3c603915`. Baseline, patched and independent
jobs all succeeded. The real pinned core/client/GUI/game modules and bootstrap,
PE/export checks, owner self-test, native fixtures and real Windows controls passed.
The native fixtures/pipe handler remain SIMULATED and actual GTA engine IPC remains
BLOCKED in the machine-readable validation. No installer suite was rerun.
Raw build results: `evidence/phase12/windows-full-build.json`.

**Final composed artifact integrity PASS:** collector `48163448072` independently
verified every ZIP payload entry/digest against its manifest and the exact final
source. No GTA content; full compose output, not six standalone binaries.

- `XMP-Native-fd0a0cc00628-UNVALIDATED-GAMEPLAY.zip`
- **225,807,014 bytes**, **956 verified payload files**
- SHA256 `81eeeffbc3bad7e9f363f632df7d0f2ca62e8e84b9735dd73df664ce31c788c5`
- Architecture inventory: 5 arm64, 890 data, 5 x64, 56 x86
- Private candidate: https://github.com/TarikhShow/XMP/actions/runs/48160734314/artifacts/16219105519
- Classification: **GAMEPLAY-UNVERIFIED** (not a public release or installer)

Raw integrity record: `evidence/phase12/composed-artifact-verification.json`.


### Real failures fixed, retained

- PowerShell treats smart apostrophes as delimiters: the English server’s caption
  broke report parsing. Replaced it and added explicit installed-PS5 parsing/tests.
- Actual Tab focus did not move: replaced unverified navigation requests with focus
  assertions, then fixed native focus ownership and explicit Tab routing.
- RTL address directional-isolation concatenation added two wchar pointers: MSVC
  caught it; corrected to an explicit std::wstring prefix and revalidated.
- Renderer test initially relied on a child script's function scope; explicitly
  dot-sourced its helper in the test. Installed failure/report tests now pass.

Observed failures are retained under `evidence/phase12/`; superseded/cancelled
runs are not counted as passes. A prematurely started collector refused an unfinished
source run; that infrastructure refusal is not product or gameplay validation.

## Actual game result and remaining blockers

**No legitimate GTA installation was launched. No real MTA server session was
performed. Actual GTA engine IPC, gameplay and server acceptance are BLOCKED.**
No authorized GTA station/copy/server session was provided and no runner inventory
was repeatedly probed. All independent implementation/testing continued anyway.

Remaining genuine acceptance: owner bootstrap/path/version/prerequisite checks on
its real installation; real server version/password/connect/reject behavior;
resource downloads/interruption/retry; actual English/Persian rendering/shaping;
physical in-game keyboard/mouse/Escape/focus restoration; chat round trip and
server-owned scoreboard/HUD/Lua behavior; real disconnect/return/clean exit/restart
and crash handling; real gameplay performance on target low-end hardware.

The usable path to attempt those checks is now in the product UI, with automatic
collection and actionable recovery. This report does **not** substitute passing
fixtures or Windows desktop tests for those missing observations.
