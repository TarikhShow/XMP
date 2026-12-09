# XMP native runtime — development build, gameplay unverified

This is the complete clean MTA compose output plus XMP's native process owner,
control tool, legal notices and an integrity manifest. **No GTA files are included.**
Not a public release. Public-server acceptance/gameplay/input/rendering must still
be validated on an authorized PC; compiler and transport tests cannot establish them.

## Windows native candidate installer (preferred)

Use the private `XMP-Native-<commit>-Setup-GAMEPLAY-UNVERIFIED.exe` artifact;
compare its SHA-256 with `installer-result.json`. This is unsigned, not a public
release or a gameplay certification. Run under your normal Windows user account.
The installer verifies every runtime manifest entry, registers per-build uninstall
in Windows Apps, and creates **XMP Native → XMP** and **Real-game diagnostics**
Start-menu entries. It never installs GTA or changes an existing MTA registration.

Re-run the identical setup to repair. Run a newer setup against the same root to
update side-by-side; generated coreconfig/servercache settings migrate only to
absent destinations, and old versions/settings remain. Close XMP/GTA first.
Uninstall each build through Windows Apps; modified/unrelated files and repair
backups are intentionally retained. There is no automatic remote update service.

**One owner procedure:** install the candidate, ensure Microsoft legacy DirectX
runtime is present (the bundled `redist/dxwebsetup.exe` needs internet), then open
**Real-game diagnostics**. Select your legitimate supported classic GTA folder.
If the normal engine prompt selects another folder, correct it: diagnostics only
accept the selected game's PID with this build's core.dll and authenticated IPC.
Use the server browser, join a compatible server, exercise F10/Escape, physical
keyboard/mouse, settings/chat and the server scoreboard; disconnect, Stop game,
then close XMP. Repeat for a restart check. No process is force-killed.

The report opens automatically; files are under `%LOCALAPPDATA%\XMP\Diagnostics`
in a new random subdirectory. Share `report.json`, `REPORT.txt`, `events.jsonl` and
separately captured genuine screenshots after reviewing them for personal data.
The automatic numeric report does not collect raw game logs, server/player names,
credentials, license data or environment dumps. Physical input, rendered pixels,
chat delivery and server scoreboard remain BLOCKED until genuinely observed;
menu callbacks and lifecycle states alone do not pass them. GTA file checks do
not validate ownership, game version or engine compatibility.

## Start without Electron

1. Use Windows 10/11 x64 with x86 support and a legally owned supported classic
   GTA: San Andreas PC installation (not Definitive Edition). Never download a
   replacement game executable, bypass integrity/anti-cheat or copy GTA into XMP.
2. Extract the entire ZIP into a new private directory, not GTA or an existing
   MTA install. Verify its published SHA-256. Keep every file and directory.
   Install the normal Microsoft DirectX legacy runtime dependencies if needed
   (`d3dx9_43.dll`, `XINPUT1_3.dll`); use trusted installers, not loose DLL sites.
   Build prerequisites are not end-user dependencies. No Python/Electron needed.
3. Run **XMP.exe** and click **Start XMP**. Select the legitimate GTA location via
   the normal MTA bootstrap if prompted. Do not treat “Bootstrap started” as
   initialization. The native owner authenticates the game PID by session token
   and the exact installed core.dll module path, then displays actual coordinator
   state/revision. It does not replace unknown state with timed success.
4. Use the existing in-game server browser and normal MTA account/nickname setup.
   The custom pinned MTA 1.7 source may be rejected by some servers: retain the
   actual rejection; never disable integrity checks to force compatibility.
5. Once actual state is InGame, focus GTA and press F10 (or your configured
   `xmpmenu` bind). Close with Escape/close button. Chat opens existing upstream
   chat, not a new protocol. The native read-only player roster scrolls through
   all actual names and refreshes at most twice a second while visible. No fake
   ping, score or IDs: per-server scoreboard/resources remain upstream-owned.
   English/Persian labels/alignment exist; shaping/font/input remain unverified.
6. Native owner **Disconnect** uses authenticated engine dispatch; wait for actual
   Ready/Disconnected state. **Stop game** requests shutdown and waits to observe
   the actual process handle stop. Closing the owner alone does NOT kill GTA.
   An unknown/unresponsive engine is not force-terminated or auto-relaunched.

The native owner is an independent small Win32 application, not an Electron skin.
Its UI is intentionally minimal. Closing it before the game loses that owner's
session; close GTA normally before starting a new owner. It does not yet persist
or recover capability sessions, and is not a tested crash-recovery solution.

## Install, verify, repair and uninstall (per-user)

Portable extraction already works as the application layout; for tracked ownership
use Windows PowerShell/PowerShell 7 under your normal script policy (no bypass):

```powershell
$source = (Get-Location).Path # extracted runtime root containing manifest and XMP.exe
$install = "$env:LOCALAPPDATA\XMP\Native\<source-commit-prefix>"
.\Manage-XmpRuntime.ps1 -Action Install -SourceRuntime $source -Destination $install
& "$install\XMP.exe"
.\Manage-XmpRuntime.ps1 -Action Verify -Destination $install
# Close the owner and game normally before repair/uninstall.
.\Manage-XmpRuntime.ps1 -Action Repair -SourceRuntime $source -Destination $install
.\Manage-XmpRuntime.ps1 -Action Uninstall -Destination $install
```

Install refuses a nonempty target. Updates use **new version directories** and
retain the previous version for rollback; never overwrite an existing GTA/MTA
installation. Verify checks every packaged file. Repair requires the identical
manifest/version; replaced immutable files get unique backups. Modified text or
config is retained and reported, not overwritten. No automatic remote updater
is provided. The existing Electron installer is unchanged, not used by this path.

Uninstall deletes only unchanged, hash-matching owned files. It does not recurse
through directories or remove user logs/configs/extra files/repair backups. It does
not touch registry/GTA/other installations. Do not feed it untrusted manifests.
Read-only/locked file failures are explicit; no process is killed. The portable commands above do not register Windows Apps; the native candidate
installer does, per user and per build.

## Return genuine runtime results

Record package source commit/archive SHA-256, actual OS/GPU/GTA compatibility and
native owner state. Capture real screenshots of menu open/close and observe
keyboard/mouse/cursor focus, settings/chat exclusions, live player/server labels,
resource downloads/gameplay/chat, disconnect and process shutdown. Last-connected
server text is not independent proof that the server is still live. Do not record
session tokens, environment dumps, passwords or license keys. Share only reviewed
log excerpts from MTA/logs; do not zip GTA/config/registry/crash dumps blindly.

Source and dependency provenance is in runtime-manifest.json and licenses/SOURCE.txt.
GPL and upstream/third-party notices are under licenses/. System/API-set imports
are listed as prerequisites, not silently bundled proprietary Windows files.
Static import closure, source/PE/hash validation and a full compose tree are build
checks; they are not dynamic loader or gameplay acceptance.

## Native private Beta 0.15 maintenance

Keep this installer private. Setup retains an exact copy under the chosen installation
root as `Setup-<build>.exe`. Start menu **Verify XMP** checks package hashes and
legacy DirectX architecture without launching GTA. **Repair XMP** opens the retained
Setup; select the same directory. Identical-version reinstall repairs missing/corrupt
binaries and keeps backups of replaced binaries. Modified packaged text/configuration
is deliberately refused: keep the original directory and your changes, then install
into a new empty directory if you need a clean recovery. Never delete user data to
make repair pass. No prerequisite is silently downloaded or installed.

In XMP, **Real Game Acceptance** is the single guided launch/report action. Confirm
your exact legitimate GTA folder (registered copies are listed; Browse supports
unregistered installations). No registered copy is silently selected. Check-only
runs without an explicit path report GTA selection as BLOCKED, not as a failed game.
Classic x86 US/EU 1.0 signatures are checked before launch; unsupported editions are
not converted. The chosen path is passed to the existing authenticated bootstrap.
The local bilingual report separates machine evidence from owner observations and
never records private chat contents. Missing GTA/server means ALL unobserved
rendering/input/network/gameplay items remain BLOCKED.

Version 0.15 repackages the exact Phase14 Windows-validated engine binaries with
new maintenance/acceptance scripts. `runtime-manifest.json` records the engine
source separately from the packaging source. This is not a new engine compilation
or a claim of in-game validation. Uninstall removes only unchanged owned payload;
settings, unrelated files, modified files and repair backups survive.
