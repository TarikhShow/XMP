# XMP owner-run GTA validation kit — NOT a complete game/runtime

This kit is a **test harness and instructions**, not a release. The locally produced base ZIP contains NO engine binaries, NO GTA, NO game assets, NO user configuration and NO secrets. `PACKAGE-STATUS.json` says exactly what is included. Optional overlay assembly copies only seven hash-verified CI binaries, never a GTA directory. Windows scripts are **not executed/validated on Windows in Phase 5**; inspect them before use.

## Prerequisites and provenance

- An authorized owner-operated **interactive Windows 10 22H2 or Windows 11 x64** PC (recommended test targets, not a claim that all versions passed), x86 application support and a working DX9-capable GPU/driver. Windows Server/headless CI is not gameplay proof. Record actual OS/GPU/DPI and test locally, not via Session 0.
- PowerShell 7, Python 3.11+ for kit assembly; no developer tools needed for an already complete runtime. For rebuilding: VS2026 C++ desktop + MFC v145, Windows SDK 10.0.26100.0, legacy DirectX SDK and pinned upstream prerequisites.
- A legally owned, installed **classic GTA: San Andreas PC** installation accepted by this pinned MTA client; use an already legitimately supported 1.0 US/EU installation as the initial validation target. Pinned `CGameSA::FindGameVersion` recognizes 1.0 US/EU and also detects 1.1, but detection alone is not a compatibility guarantee. Definitive Edition is not this client's target. A `gta_sa.exe` filename alone establishes neither compatibility nor ownership. Let normal MTA checks accept/reject it; never replace/download game executables, run a downgrader/crack, disable anti-cheat or bypass integrity checks to satisfy this test.
- **MTA-derived custom 1.7.0 source**, not an arbitrary retail MTA 1.6 install: upstream `1872235d9331ad74ba7f57de49e8346a55580be6`, XMP source `b24848574c9efe77a865250cfeb4d2d151c15835`. The exact tag is CUSTOM/build 0 in pinned `Shared/sdk/version.h`. Existing release `2.1.0-beta.1` is NOT a substitute for this native build.
- Complete matching composed runtime/dependencies/data, isolated from GTA and existing MTA/XMP installs. Legacy runtime imports include d3dx9_43.dll and XINPUT1_3.dll. Install prerequisites only via normal trusted Microsoft/upstream installers; do not fetch loose system DLLs.

## Important missing payload

Run [47667788619](https://github.com/TarikhShow/XMP/actions/runs/47667788619) succeeded, but its patched artifact uploaded only six primary engine binaries, tests/control and logs. It did **not** retain the complete `InstallFiles` tree. CI's ephemeral workspace is not available as a game installation. Thus that artifact by itself **cannot produce a complete runnable installation**. A stock MTA install or mismatched rebuild cannot silently fill the gap.

Original patched artifact: [15996415626](https://github.com/TarikhShow/XMP/actions/runs/47667788619/artifacts/15996415626), source b248485, archive SHA-256 `86d3387c92003f0a2a6501353a80ef95e40f064747b962112a62d823db29dea2` (GitHub metadata). Retention is seven days; check availability first. The ZIP digest applies to the original downloaded artifact archive, not a locally re-zipped folder. Do not request account tokens in chat; use normal authenticated browser/gh access.

On an owner machine with GitHub access:

```powershell
gh run view 47667788619 --repo TarikhShow/XMP --json headSha,conclusion
# Must show b24848574c9efe77a865250cfeb4d2d151c15835 and success.
gh run download 47667788619 --repo TarikhShow/XMP `
  --name XMP-native-patched-47667788619-NOT-GAMEPLAY-VALIDATED `
  --dir C:\XMP-Test\original-artifact
python .\package_kit.py --artifact C:\XMP-Test\original-artifact `
  --output C:\XMP-Test\verified-overlay-kit.zip
```

`--artifact` expects an EXTRACTED ARTIFACT root, not GTA or arbitrary MTA. Assembly fails on wrong/missing summary, binary hash/size/PE mismatch or missing full original inventory. It packages only known files, the exact summary/inventory, this harness and GPL license. It does **not** install or launch anything. The overlay remains incomplete even after successful assembly.

To obtain a complete runtime, an owner-authorized build must retain the **entire clean `upstream/InstallFiles` tree and notices** after the genuine Windows validation runner succeeds, along with `validation.json`, `source-inputs.json`, `runtime-binaries.json`, logs and new hashes. Use a fresh checkout of the validated source and pinned upstream; run `scripts/windows-native-validation.ps1 -Mode patched -Prepare` with upstream prerequisites installed. Preserve the original failure if any. No new CI run/push is dispatched in Phase 5 without authorization.

A new build has its own hashes (timestamps differ): **do not edit expected hashes just to make preflight pass**. Return its genuine evidence so a separate explicitly versioned reference kit can be generated/reviewed against that build. This kit deliberately binds to the original seven binaries; it will fail closed on a mismatched full runtime. If the original full matching tree cannot be supplied, this is a packaging BLOCKER, not a GTA failure. The present local deliverable is therefore a diagnostic kit, NOT a ready-to-play test distribution.

## Exact layout / isolated staging

Use a new non-admin-writable-by-others directory, e.g. `C:\XMP-Test\runtime-b248485\`; never stage inside the GTA install or overwrite a working MTA installation. Preserve relative paths and filename spelling from upstream `compose_files`:

```text
runtime-b248485/
  Multi Theft Auto.exe                 # tested bootstrap
  MTA/
    core.dll cgui.dll game_sa.dll multiplayer_sa.dll
    netc.dll pthread.dll cefweb.dll ... # full matching runtime inventory, not just these
    CEF/                               # matching CEF binaries, pak/bin data and locales
    cgui/ data/ locale/ config/ ...     # actual complete upstream assets
  mods/deathmatch/
    client.dll lua5.1c.dll pcre2.dll ...
  skins/ redist/ ...                    # preserve complete compose output
  server/ ...                          # retain if listed by original full inventory
kit/
  expected-artifact.json Invoke-Validation.ps1 README.md LICENSE
  engine-overlay/tools/xmp-control.exe # optional verified overlay; keep outside runtime
  runtime-binaries.json                # FULL original, not annotation excerpt
```

The authoritative layout is pinned `utils/buildactions/compose_files.lua` plus the actual full CI inventory: data comes from `Shared/data/MTA San Andreas`, binaries/data from `Bin`. No hand-written short file list guarantees all loader assets. The harness checks all EXE/DLL inventory entries and representative data directories; it cannot prove completeness of every non-binary asset or loader compatibility. Do not copy a GTA EXE/DLL/data file into the runtime or ZIP. This kit has no automated installer or registry modification.

## Preflight, explicit launch and evidence

1. Review scripts. Close existing GTA/MTA sessions normally; do not run as admin just to suppress errors. Keep copies of original working configuration; normal bootstrap may set its usual per-user GTA/MTA settings, so an isolated directory is not a promise of isolated registry state. Prefer a dedicated local test user/profile you control. No passwords/license data need be returned.
2. Stage the complete *matching* tree as above. Verify original artifact and manifest hashes. Run preflight first with a new output directory:

```powershell
pwsh -NoProfile -File .\Invoke-Validation.ps1 `
  -RuntimeRoot C:\XMP-Test\runtime-b248485 -GtaRoot 'D:\Games\GTA San Andreas' `
  -ControlPath C:\XMP-Test\kit\engine-overlay\tools\xmp-control.exe `
  -InventoryPath C:\XMP-Test\kit\runtime-binaries.json `
  -OutputRoot C:\XMP-Test\evidence-preflight-01
```

Failure is retained. Do not run `Set-ExecutionPolicy Unrestricted`, disable AV/integrity protection or waive hash checks. If local policy rejects the script, review/sign it under your normal policy. No launch occurs without `-Launch`. Once preflight genuinely passes, repeat with `-Launch` and **another NEW output directory**. Confirm authorization interactively, then use the normal bootstrap's GTA-path selection if needed. An unaccepted game version is a recorded FAIL/BLOCKED condition, never permission to bypass validation.

3. The script creates fresh session/token only in parent process memory and inherited game processes. Never enable transcripts, environment dumps or shell tracing. It does not print credentials, alter game files or force-kill a process. Supply the actual PID hosting the exact isolated core.dll; bootstrap PID alone is not sufficient. It verifies the module path before IPC. If no game appears, do not invent a PID: cancel, retain results and capture the real error manually. Module enumeration failure is BLOCKED, not a reason to inject code or bypass access control.
4. Use allowlisted prompts: `status`, `settings`, `menu`, `disconnect`, `shutdown`, `finish`. Each command has a monotonically increasing ID and records UTC, output and exit code. Start with `status`; successful real engine status returns state/revision and numeric observed events. Capture status before/after every manual action. The 16-event ring can overwrite old entries; frequent snapshots preserve actual history. Rejected commands and unavailable menu are real results, not hidden successes. `settings` only queries data; do not mistake it for opening native settings.
5. Connect using the normal native MTA browser to an existing server you are permitted to use. Record rejection verbatim if no compatible public server accepts the custom build. Do not modify packets, credentials, resources or anti-cheat. Native menu opens only in **InGame**, focused, with no console/chat/settings/other GUI competing. A Ready-state `menu` request may legitimately be Unavailable. Return focus to GTA after issuing IPC from PowerShell, then test F10/`xmpmenu`/normal `bind` handling in-game. An IPC failure while the console owns focus is not proof the menu implementation is broken.
6. Screenshot real frames manually (Windows Snipping Tool/Print Screen). Use labels below and UTC timestamps in `observations.md`. Do not show desktop notifications, chat/private data or any environment/token. Capture open/closed frames and evidence of keyboard/mouse behavior; a still image alone cannot prove focus. A short owner-recorded screen capture is useful but optional. Do not generate/mock/retouch menu contents. Redaction must be disclosed.
7. `disconnect` may return Queued; capture status again until an actual Disconnected/Ready observation, not a timer-success assumption. Capture server departure separately. `shutdown` waits for the actual process handle after acknowledgement in the native CLI. Review its result; the harness intentionally does not automatically mark game shutdown/menu/lifecycle PASS. If the process exits before final event collection, report the observation limit. `finish` leaves the game running; close normally. Finally removes parent environment values; a still-running child retains its inherited capability until exit.

### Observation checklist — enter actual PASS/FAIL/BLOCKED, never presumed

- `01-init`: real native status + xmpstatus console output; bootstrap started != game initialized.
- `02-lifecycle`: actual numeric event history, revisions and state. Event enum: 0 Start, 1 Initialize, 2 EngineReady, 3 ConnectRequested, 4 Accepted, 5 Rejected, 6 ResourcesStarted, 7 ResourcesCompleted, 8 GameplayVerified, 9 DisconnectRequested, 10 Disconnected, 11 ShutdownRequested, 12 CoreStopped, 13 Timeout, 14 EngineError, 15 UnexpectedExit, 16 Crash. Connected != InGame; resources done != gameplay.
- `03-menu-open` / `04-menu-close`: in-game XMP window, F10/rebind, Escape and close button. Record owner input actions and effect, not just screenshots.
- `05-focus`: mouse button/cursor, game movement/fire key suppression while menu open, restored controls after close; chat/console/settings exclusions, alt-tab/refocus.
- `06-live-data`: compare nickname/server/player list to actual session; displayed server name is upstream last-connected value, not independent liveness proof. Menu currently shows player count and at most four names, not a full roster. Test English and Persian locale/font/shaping separately.
- `07-server`: actual server acceptance/rejection, initial/later resource loading, real movement/gameplay, HUD/resource coexistence, chat send/receive, then actual disconnect. Do not claim all public servers compatible from one server.
- `08-shutdown`: response, actual process exit and no leftover game, deadlock or forced termination. Crash/unload behavior remains unproven unless genuinely observed.

### Return evidence safely

Return `session.json`, `ipc.jsonl`, expected-artifact/inventory files and `observations.md` plus selected genuine screenshots/video. Keep manual classifications and timestamps beside each screenshot. Add OS version, GPU/driver, DPI/window mode, game compatibility accepted/rejected (not license key), build/run IDs and hash verification results.

After closing the game, inspect `MTA/logs/` (e.g. console/client logs where actually generated). Copy ONLY relevant reviewed excerpts; filenames vary. Do not blindly zip the runtime, GTA, config directory, registry, crash dumps or complete logs. They can contain nicknames/IPs/chat/passwords/serials or local paths. The harness does not auto-copy them for this reason. Keep unredacted originals locally; share redacted copies with redactions disclosed. No credential, account/password, product key, savegame or GTA file is required.

A preflight PASS, mapped module, status PASS or script launch is never auto-converted into rendering/gameplay PASS. On failure retain the original directory and exact local error, document it, and repeat into a new evidence folder only after a narrow reviewed fix.
