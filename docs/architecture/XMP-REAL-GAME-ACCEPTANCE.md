# XMP Real Game Acceptance / آزمون واقعی بازی

This is an owner-facing path through the **actual native client**, not a fixture,
server emulator or alternative launcher. A candidate remains **GAMEPLAY-UNVERIFIED**
until a legitimate GTA installation and real server session have actually been
accepted. No GTA content, executable converter, license bypass or unofficial
redistributable is supplied.

## One-click entry

1. Extract the **complete** private candidate runtime into a new directory. Do not
   copy DLLs into the accepted Phase10 installation or overwrite its manifest.
2. Open **XMP.exe**. Choose **English / Persian** (فارسی / English) if desired.
   This preference is per Windows user and restored on restart.
3. With the game stopped, click **Real Game Acceptance / آزمون واقعی بازی** at
   the top of the hub. Confirm the handoff. XMP closes this idle owner, releases
   its single-owner mutex, then starts acceptance automatically—no terminal,
   environment variables or manual log collection is required.
4. The acceptance action checks the complete manifest and x86 binaries, detects
   registered GTA locations (including the loader's Common registration), offers
   a normal folder picker when needed, checks classic US/EU 1.0 and official
   DirectX dependencies, then opens the normal XMP owner and launches the game.
   The chosen legitimate GTA path is passed to the loader for **this session only**;
   normal loader version/file checks still run. Shared MTA registration is not
   rewritten by this override.
5. Use **Live browser / مرورگر زنده** to discover actual MTA servers or connect
   to your own real address. Saved destinations are **not** live discovery. Server
   version/password/rejection dialogs belong to the real engine. The pinned custom
   MTA 1.7 build may be rejected; no compatibility success is assumed.
6. In the real session exercise resources, F10/XMP menu, Escape, chat and the
   server's own scoreboard binding. Disconnect normally. Use **Stop game / خروج
   از بازی** and wait for actual exit, then close the XMP owner **last**.
7. A short optional owner-observation form records what you actually saw; it is
   explicitly **OWNER-REPORTED**, separate from machine evidence. The bilingual
   local report then opens automatically. No game or report is uploaded.

Do not start acceptance while a game is running. The hub refuses this handoff,
rather than orphaning a capability session and launching an unattachable second
owner. Diagnostics / GTA check is still a **non-launching preflight**, distinct
from the real-session acceptance button.

## راهنمای کوتاه فارسی

بستهٔ کامل آزمایشی را در پوشه‌ای تازه استخراج و XMP.exe را باز کنید. زبان فارسی
را با دکمهٔ بالای پنجره انتخاب کنید. پس از خروج کامل از بازی، «آزمون واقعی بازی»
را بزنید. پنجرهٔ فعلی بسته و بررسی خودکار آغاز می‌شود. اگر پوشهٔ GTA پیدا نشد،
پوشهٔ نصب قانونی خود را انتخاب کنید. هیچ بازی دانلود یا اجرایی تبدیل نمی‌شود.

پس از اجرای واقعی موتور، با مرورگر زنده به سرور واقعی وصل شوید. دریافت منابع،
منوی XMP، کلید Escape، گفتگو و جدول امتیاز خود سرور را آزمایش کنید. ابتدا قطع
اتصال و خروج از بازی و در پایان بستن پنجرهٔ XMP را انجام دهید. فرم مشاهدات شخصی
و سپس گزارش خودکار باز می‌شود. این پاسخ‌ها با شواهد عددی موتور مخلوط نمی‌شوند.

نام بازیکن طبق محدودیت موتور فقط ۱ تا ۲۲ نویسهٔ ASCII چاپ‌پذیر و بدون فاصله است؛
فارسی بودن رابط به معنی پشتیبانی نام فارسی نیست. زبان مرورگر/تنظیمات اصلی و منوی
درون بازی از تنظیم زبان خود موتور پیروی می‌کند؛ تنظیمات موتور را باز و فارسی
را انتخاب کنید. تغییر زبان میزکار، تنظیمات یک نشست در حال اجرا را بی‌اجازه
بازنویسی نمی‌کند.

## Report location and meaning

Reports are local at `%LOCALAPPDATA%\XMP\Diagnostics\<run>\`:

- `REPORT.html`: self-contained Persian/English report; no scripts or remote assets.
- `report.json`: source revision, named checks, exact component/recovery and
  separately attributed owner observations.
- `events.jsonl`: native numeric event timeline, when the owner actually ran.
- `prerequisites.json`, `REPORT.txt`: technical dependency and fallback summary.

**PASS** is only the named observation. **FAIL** is an observed failed check/event.
**BLOCKED** means not observed or could not run—not an inferred failure or success.

Evidence includes authenticated process PID/image match, exact runtime-owned
core/client/cgui/game_sa/multiplayer module path observations, IPC receipts/status,
ConnectRequested/Accepted/resource/game-state/disconnect/shutdown observations,
actual transfer byte snapshots, menu creation/open/close/input ownership counters,
and actual mod roster counts. It does not store paths to GTA, server addresses,
player names, capability tokens, chat text, account details or license identifiers.

A chat-input request is not a sent message. The chat-command counter records the
existing CChat -> CCommands submission; server-echo count records the valid native
packet/event -> ChatEcho path. These do not prove the operator's own message reached
another player, rendered correctly or round-tripped. Similarly roster counts are
not the server's scoreboard, and menu initialization is not rendered pixels.
Physical input, Persian shaping, delivery and server-defined gameplay need real
owner observation. They are never passed by the automated parser or fixtures.

## Actionable recovery

- **Integrity / wrong architecture:** re-extract the exact complete trusted
  candidate into a new directory, or repair the matching installed version.
  Never replace individual manifested files.
- **Missing DirectX:** the report lists exact missing/invalid x86 DLL names and
  links the official Microsoft DirectX June 2010 installer. Install the official
  prerequisites and rerun the same acceptance button to recheck; no silent skip.
- **Missing/unsupported GTA:** choose your own supported classic US/EU 1.0 copy.
  No download, conversion or license bypass is offered.
- **No authenticated engine:** check the normal GTA/loader compatibility dialog;
  the report does not equate a bootstrap PID with an attached engine.
- **Connection rejection / timeout / engine error:** inspect the original engine
  dialog for its server-specific code. Retry through Live browser only after the
  real disconnect/Ready state. No fake reachability or forced recovery is used.
- **Crash / process exit:** retain the automatically collected report. Wait for
  the previous bootstrap to exit before restarting; no automatic kill/relaunch.
- **No download bytes:** a cached/no-file session may legitimately have no
  observed download. The check stays BLOCKED; it is not invented completion.

The Phase10 installer acceptance remains intact and was not repeated merely to
exercise this path. A future installer containing Phase12 will need targeted
packaging/integration regression checks; this candidate is not a public release.

## Phase13 evidence attribution

Each owner event now has a monotonic millisecond timestamp, UTC FILETIME value
and launch-attempt ID. The classifier uses only the latest launch, including a
failed latest launch; prior successes remain in the timeline but cannot certify
the retry. An authenticated process identity and successful IPC are required.
Connection/resource/disconnect observations require causal lifecycle events and
a subsequent matching successful state response. A detected history gap blocks
those classifications. A cached session without observed transfer bytes cannot
certify a download. Gameplay state remains a fact, not gameplay acceptance.

Menu/chat/input/roster counters remain **facts only**, never PASS criteria.
Physical input, pixels, mixed Persian/English shaping, message delivery and
server-defined scoreboard still require independently attributed real-game
observation. Package preflight also checks the exact pinned upstream revision,
x86 engine architecture, full-compose manifest and absence of included GTA.
The Phase13 runtime is not included in the previously accepted installer.

## Phase14 native hub checks

The in-game **FA / EN** action switches the actual XMP hub captions and mirrored
layout immediately, including during gameplay, without rebuilding server GUI.
This hub-only preference lasts until the game exits. Use native Settings for the
whole engine language; MTA permits that locale rebuild only while disconnected.
The hub is restored after native core GUI rebuilds. Desktop and engine language
remain separate preferences.
Use native **Settings** for the engine's nickname validation and saved nickname;
verify the actual accepted nickname on the next server connection.

With the hub open, Tab / Shift+Tab traverse enabled buttons, Enter or Space invoke
the focused button, and Escape closes it. Holding a key must not repeatedly invoke
an action or confirm quit. Closing the browser/settings opened from the hub should
return to that hub, but beginning a connection must not resurrect the old overlay.
Multiplayer continues while the hub is open; game movement should be blocked only
while the hub/native main menu owns input, then restored on close or focus loss.

On a real server, confirm your own chat message with another participant and a
received reply; submission and unrelated echo counters are insufficient. Compare
the native roster with real connected players. Close the hub and use the server's
own scoreboard binding—XMP never substitutes its roster for that resource. Exercise
resource cancellation/failure and retry where the authorized test server permits
it, then disconnect: the hub must not retain the old player page, target or byte
progress. Exit normally and start a fresh session.

The final owner form includes these observations separately, defaults each to
**Not exercised**, and keeps them OWNER-REPORTED. It is not an automated PASS and
never collects message text or player names. Unobserved game criteria stay BLOCKED.
