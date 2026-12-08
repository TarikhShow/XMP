# Phase9 native candidate — installed Windows PASS, real-game acceptance BLOCKED

## Download and exact provenance

- [Private installer artifact (7-day retention)](https://github.com/TarikhShow/XMP/actions/runs/47953792356/artifacts/16120093039)
- Inside the artifact: `XMP-Native-f0dcd7ec692c-Setup-GAMEPLAY-UNVERIFIED.exe`
- EXE SHA-256: `66d8dd7b2577cb1ace0f64e09d250337a0bafa1d272ebbcdba4a35607c991bc8`
- EXE size: **164,369,902 bytes**. Unsigned private candidate, not a public release.
- Installer source: **ac77e54e0b37434ffc3ca7e780af2a64c3689416**.
- Complete runtime source: **f0dcd7ec692cca468defbba812e379a778b5b2a4**.
- Pinned MTA upstream: `1872235d9331ad74ba7f57de49e8346a55580be6`.

The installer was rebuilt independently against the exact hashed complete runtime
from the Windows source build, not six selected binaries. Its manifest and runtime
were not modified after extraction. Both source revisions are recorded separately
in `installer-result.json`; do not describe this as a single-revision build.

## Real results and retained failures

| Check | Result |
|---|---|
| Baseline/patched engine MSVC build and complete-runtime packaging | PASS |
| Real Windows IPC transport with simulated engine | PASS; **not GTA IPC** |
| Actual NSIS install, corrupt-owner detection/repair, manifest verification | PASS |
| Actual NSIS uninstall preserving generated XML/unrelated files | PASS |
| Installed Windows PowerShell diagnostic integrity and x86 architecture | PASS |
| Legacy DirectX prerequisite on hosted test image | **FAIL — correctly reported missing** |
| Different-version settings migration/rollback end-to-end | NOT TESTED; side-by-side migration implemented |
| GTA launched, loaded core, authenticated in-game IPC | **BLOCKED — not run** |
| Rendered menu, physical keyboard/mouse, fa/en shaping/input | **BLOCKED — not run** |
| Server join/resources/gameplay/chat/server scoreboard | **BLOCKED — not run** |
| Real-game disconnect, normal shutdown, crash, restart | **BLOCKED — not run** |

[Windows installer test run 47953792356](https://github.com/TarikhShow/XMP/actions/runs/47953792356)
completed **SUCCESS**. Raw API annotations and exact reports are under
`evidence/phase9/`. The installed diagnostic reported package/architecture PASS,
DirectX FAIL, and game observations BLOCKED; no game was started.

[Full Windows run 47950853568](https://github.com/TarikhShow/XMP/actions/runs/47950853568)
passed baseline/patched compilation, complete package, runtime lifecycle and
independent IPC, but **its overall result is FAILURE**, not success: the original
installed diagnostic entry failed its test. Earlier setup attempts also failed on
Windows PowerShell module resolution; the initial two prolonged runs were cancelled.
These failures were not gameplay evidence or certified installers.

Fixed defects: native PowerShell invocation/module resolution, SHA-256 verification
without cmdlet autoload dependence, and explicit version-root binding for the
installed diagnostic shortcut. The final independent installer run re-used the exact
full runtime and passed the real lifecycle plus installed diagnostic checks. Local
Node policy/regression tests: 42/42 PASS; native source/menu/coordinator and package
checks passed but are not game evidence.

## Requirements and one owner procedure

Windows 10/11 x64 with x86 support, Windows PowerShell 5.1, Microsoft legacy DirectX
runtime, and a legitimate supported classic GTA: San Andreas PC installation are
required. GTA/Definitive Edition replacement executables, integrity bypasses and game
data are not supplied. No separate Electron or pre-existing MTA installation is
needed. The complete composed MTA runtime, vendor libraries, notices/licenses and
manifest are installed. The bundled Microsoft `redist/dxwebsetup.exe` is a web
installer and needs internet; it is **not an offline DirectX redistribution**.

1. Download the private artifact, extract the EXE and compare its SHA-256 above.
   Install per-user, separately from GTA/existing MTA. Close XMP/GTA before repair
   or update. Re-run identical setup to repair; newer setups use versioned folders
   and copy known generated settings only to absent destinations. Previous user
   data/versions are retained. Windows Apps provides per-build uninstall; modified
   files/settings/backups are deliberately not recursively erased.
2. Ensure legacy DirectX is installed. Open **Start → XMP Native → Real-game
   diagnostics**, then select your legitimate GTA folder. Use that same folder in
   the engine's normal compatibility/selection prompt if needed. The native owner
   starts normally; diagnostics reject another game folder or core.dll path.
3. Join a compatible server via the normal browser. Observe F10/Escape, keyboard,
   mouse, settings/chat, actual roster and server scoreboard. Disconnect, use
   **Stop game**, then close the owner. Repeat the procedure for a restart check.
   Do not close the owner first: it does not forcibly terminate GTA or recover a
   lost capability session.
4. The report opens automatically. Return `report.json`, `REPORT.txt`,
   `events.jsonl` from the new directory under `%LOCALAPPDATA%\XMP\Diagnostics`
   and genuine screenshots/observations after reviewing them for personal data.

Diagnostics record numeric PIDs, authenticated lifecycle/event observations,
menu/input ownership counters and process exit codes. They do not store capability
tokens, credentials, license data, player names, server addresses, environment dumps
or raw game logs. They do not screenshot a nonexistent game or manufacture PASS.
Rendered pixels, physical input, chat delivery and server scoreboard remain BLOCKED
in automatic reports even when callbacks occur. Crash collection is limited to
observed engine crash events/process exit codes, not a minidump/crash diagnosis.

## Remaining acceptance gate

There is no authorized interactive GTA installation in this environment. This is an
installable **gameplay-unverified candidate**, not a declaration that XMP is playable
or ready for public Beta. Real GTA/server compatibility, licensing/normal engine
prompts, graphics/input/RTL, low-end performance, failure behaviour and safe game
shutdown/restart still require that station. Multi-version migration and rollback
also need actual Windows upgrade acceptance beyond the same-build repair test.
No main changes, force-push or public release were made.
