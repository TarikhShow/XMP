# Phase10 — final owner acceptance candidate

**GAMEPLAY-UNVERIFIED.** No authorized GTA installation or interactive game station
was supplied. No GTA gameplay, rendered menu, server session or game shutdown is
claimed. The non-game Windows lifecycle suite is now accepted.

## Deliverable

[Download private Windows candidate artifact](https://github.com/TarikhShow/XMP/actions/runs/48122082689/artifacts/16195643297)
(seven-day retention; unsigned; not a public release).

- EXE: `XMP-Native-7f6af469929b-Setup-GAMEPLAY-UNVERIFIED.exe`
- SHA-256: `2db66e6ce43b17e3163eefeb9d4feabb911db55f79b587ef0ef2af18a68b4eae`
- Size: **164,327,892 bytes**.
- Installer/test source: **b2970c7c4ef5290f71b08487eb568379391fe8d7**.
- Complete runtime/MSVC source: **7f6af469929b1dc5bd35bcd8a9e7c6eb0305358c**.
- Pinned upstream: `1872235d9331ad74ba7f57de49e8346a55580be6`.
- Upgrade predecessor: Phase9 installer source `ac77e54e0b37434ffc3ca7e780af2a64c3689416`,
  runtime `f0dcd7ec692cca468defbba812e379a778b5b2a4`, EXE hash
  `66d8dd7b2577cb1ace0f64e09d250337a0bafa1d272ebbcdba4a35607c991bc8`.

The final installer uses the exact complete runtime ZIP built at the runtime
revision above; it does not patch the staged payload or re-label older binaries.
Runtime ZIP SHA-256 is
`5ebad08a030259b16f34e2afdc103d0e4d7f38a95b84960ead31bea964ea2217`.
A Windows collector independently verified every one of its 954 manifest entries.
Installer and runtime revisions differ because acceptance-probe fixes followed the
full source build; both revisions are retained explicitly in installer-result.json.

## Actual results

| Acceptance | Classification |
|---|---|
| Baseline and patched full MSVC x86 engine build | PASS — real Windows compilation |
| Complete packaging, hashes, PE/exports, runtime install/repair/uninstall | PASS — real Windows |
| Portable extracted-runtime manifest verification | PASS — real Windows, read-only |
| Fresh NSIS install and same-build reinstall | PASS — actual EXE execution |
| Upgrade from exact hash-verified Phase9 installer | PASS — generated settings migrated; old version/unrelated files retained |
| Corrupted owner binary repair and full integrity recheck | PASS — actual Windows file fault injection + actual setup EXE |
| Interrupted-copy recovery (missing payload/public manifest) | PASS — controlled on-disk partial-install fault injection, not a power-loss test |
| Tampered public manifest detection/recovery | PASS — verification rejects it; identical trusted setup restores metadata with backup |
| Changed packaged configuration | PASS — explicit refusal; changes preserved, not silently accepted/overwritten |
| Generated settings/unrelated files across uninstall | PASS — actual EXE uninstall preserves them |
| Retained-version recovery | PASS — reselected Phase9 via its real installer, then reinstalled current; no in-place downgrade |
| Native owner startup and confirmed normal close, before/after repair | PASS — actual Win32 execution; no GTA |
| Native diagnostic auto-Start with missing prerequisites | PASS — genuine prerequisiteBlocked event and no bootstrap event, after normal owner close |
| Installed diagnostic integrity/architecture | PASS — Windows PowerShell 5.1 execution |
| Hosted end-user legacy DirectX prerequisites | **FAIL correctly detected:** d3dx9_43.dll and xinput1_3.dll missing; no wrong-architecture component found |
| GTA file/version/process/core.dll/authenticated engine IPC | BLOCKED — no legitimate game supplied |
| Rendering/input/chat/server scoreboard/resources/gameplay | BLOCKED — no game session |

[Final installer/upgrade run 48122082689](https://github.com/TarikhShow/XMP/actions/runs/48122082689)
is **SUCCESS**. It preserves actual native owner PNGs/JSON and the numeric gate-event
log in the artifact, alongside installer-result.json, installer-test.json and
installer-diagnostic-test.json. These screenshots are owner windows, **not GTA**.
Raw API annotations, decoded evidence and results are in `evidence/phase10/`.

[Full source run 48118531697](https://github.com/TarikhShow/XMP/actions/runs/48118531697)
has overall **FAILURE**, despite successful compiler/package/runtime stages: its
then-current acceptance probe tried to read the native diagnostic log while the
owner held it exclusively. The corrected final probe waits for normal owner close,
then asserts the actual recorded prerequisiteBlocked event and absence of bootstrap.
The unchanged runtime was retested through the successful final installer run.
Earlier reinstallation testing also exposed a real PowerShell File.Replace null
backup-argument defect; the installer now uses an explicit version-pointer backup.
Failures were retained, not turned into PASS or hidden with continue-on-error.

**Not game evidence:** the Windows IPC transport suite uses a simulated engine;
local coordinator/menu/package fixtures are simulated. They passed, as did 42/42
local Node regression/policy tests, but none establishes GTA integration.

## Product changes, not a new wrapper

- Shared x86 legacy DirectX presence/PE-architecture preflight before and after
  installation, readable exact missing-component names and official Microsoft
  installation links. Installation-integrity success is distinct from prerequisite
  failure. Native Start rechecks both file integrity and prerequisites every time.
  No prerequisite is silently downloaded/executed; no unofficial end-user DLL source.
- Restored missing/tampered public manifests from the identical verified package;
  preserved portable verification; atomic selected-version updates retain backups.
  Uninstall no longer recursively traverses unknown user-added directories/junctions.
- Guided diagnostics locate registered GTA or offer folder selection, validate x86
  and model/audio presence, and recognize the pinned engine's US/EU 1.0 PE-mapped
  signature. Unknown/other versions remain BLOCKED; no executable conversion,
  integrity bypass, license validation or compatibility certification is inferred.
- Normal native bootstrap path, selected-GTA-image/exact-core-module checks and
  authenticated IPC remain intact. Native event revision tracking resets on restart;
  genuine bootstrap creation/exit failures are recorded numerically.
- Existing engine/resource/server protocols, native menu/input/focus, fa/en catalog,
  RTL/LTR foundations, licensing/notices and low-overhead rendering paths preserved.
  Their real-game behaviour/performance remains an owner acceptance gate.

## One owner procedure and remaining limits

Follow [the concise owner/prerequisite/recovery guide](XMP-OWNER-ACCEPTANCE.md).
Requires Windows 10/11 x64, Windows PowerShell 5.1, Microsoft legacy DirectX and a
legitimate supported classic GTA: San Andreas installation. Electron is not required. No GTA files are provided; the owner must supply GTA separately.

Install Microsoft's official legacy runtime if diagnostics reports it missing;
then rerun diagnostics to recheck. Microsoft redistributable installation itself
was **not executed/certified on the hosted runner**. Windows build SDK dependencies
are separate from these end-user components; build success cannot satisfy them.

Open **Start → XMP Native → Real-game diagnostics**, select/confirm GTA, exercise
server join/downloads/play, F10/Escape, physical keyboard/mouse, alt-tab/modal focus,
English/Persian input, chat delivery and the server's own scoreboard. Disconnect,
Stop game, wait for actual exit, close the owner last, and repeat for restart.
Reports live under `%LOCALAPPDATA%\XMP\Diagnostics`; review/share the report, numeric
trace and genuine screenshots. Tokens, credentials, license data, player names,
private server addresses, environment dumps and raw game logs are not collected.

Real rendering/input/RTL shaping, server compatibility/resources, low-end hardware
performance, actual engine crash behaviour and game shutdown/restart remain
**BLOCKED until that real-GTA test succeeds**. Automatic callbacks never pass
physical input, rendered pixels, chat delivery or the server scoreboard.

There is no transactional/in-place downgrade or automatic capability-session crash
recovery. Retained-version reselection is tested; malformed ownership receipts or
preserved leftovers after uninstall require preserving data and choosing a new
empty installation root, rather than guessing ownership/deleting user files.
All work remains on the existing development branch. No main changes, force-push
or public release were made.
