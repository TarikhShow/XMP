# Phase 6 — native runtime delivery and verification

## Provenance

- Phase start: `deb70395229455aabc54229c533dcafec4f48479`.
- Verified complete product/package source: `3e343b66f6c87e5c3df571b29458e6eb482d0731`.
- Latest product change: `5fc6240c60668ee2924fb546c614084c3f58683e` (sorted child environment and real child inheritance self-test). Its actual Windows build, child-inheritance self-test, packaging and installer tests now **PASS** in run 47676796012.
- Final delivery commit: the commit introducing this report, resolvable with `git log -1 --format=%H -- docs/architecture/XMP-PHASE6-DELIVERY.md`. A report cannot embed its own enclosing commit hash.
- Branch: `arena/9b9dce2f-xmp`; upstream pinned at `1872235d9331ad74ba7f57de49e8346a55580be6`. No main changes or public release.

## Implemented product work

`engine/host/main.cpp` adds an independent Win32 native owner with Start, Disconnect and Stop commands, random inherited session credentials, authenticated control client, pipe server PID and exact sibling core DLL checks, real process-exit observation, single-installation mutex and confirmed normal close. It does not force-kill GTA or assert success from elapsed time. Electron is not required by this owner. It remains a functional minimal Windows control surface, **not the final premium native interface**. Crash/session recovery is not complete.

`engine/native/Menu.cpp` and `Runtime.cpp` extend the existing integrated native runtime: scrollable real roster snapshots, refresh, chat/console/menu focus exclusions and disconnect/shutdown cleanup. Existing MTA protocol/Lua/resource behavior is retained, not replaced. Fixture tests do not establish actual rendered GTA input behavior or server compatibility.

`scripts/package-native-runtime.py` packages the pinned upstream complete compose output, same-source native binaries, control and owner, required data/dependencies and licensing notices. It checks PE imports, records per-file sizes/SHA-256/architecture and source provenance, rejects missing dependencies, and does not bundle GTA.

`scripts/Manage-XmpRuntime.ps1` provides empty per-user installation, integrity verification, same-manifest repair and conservative uninstall. Modified owned files and unrelated files survive uninstall; repair backs up modified binaries. Updates use a separate installation directory, **not an automatic in-place updater**. See [quickstart](XMP-NATIVE-RUNTIME-QUICKSTART.md).

## Latest-source complete package

[Download latest complete runtime](https://github.com/TarikhShow/XMP/actions/runs/47676796012/artifacts/15999273838)

- Source: `5fc6240c60668ee2924fb546c614084c3f58683e`.
- ZIP: `XMP-Native-5fc6240c6066-UNVALIDATED-GAMEPLAY.zip`, **225,720,183 bytes**, **952 files**.
- SHA-256: `ca175684954217bab34c099b4000790dec9e5eea58224713812f1e9de8b5301b`.
- Actual packaging and Windows installation tests PASS; separate download/reinspection and owner screenshot records below apply to the earlier 3e343b6 package, not this new binary.

## Earlier independently reinspected package

[Complete runtime artifact](https://github.com/TarikhShow/XMP/actions/runs/47672722730/artifacts/15997953823)

- Nested ZIP: `XMP-Native-3e343b66f6c8-UNVALIDATED-GAMEPLAY.zip`
- Size: **225,717,019 bytes**; **952 files** (946 beyond the earlier six-binary upload).
- ZIP SHA-256: `0e47b95c0a11f3c8f065b20880846085fd13107d5494c8aa74fcc3f0925728f0`
- GitHub wrapper artifact size: 225,178,703 bytes; wrapper digest: `74afcd73e46317251f52f8598cd523385d9230794e0e0d2c22b11ed3fa62dec1`. The wrapper digest is not the nested ZIP hash.
- Inventory: 56 x86, 5 x64, 5 ARM64 PE files and 886 data files. This is the complete upstream multiarchitecture compose inventory; the owner/core/control execution path tested here is x86, not ARM64 validation.
- Artifacts use seven-day retention, not permanent release hosting. Download may require repository access.

## Actual Windows evidence

| Run | Outcome and exact scope |
| --- | --- |
| [47672123652](https://github.com/TarikhShow/XMP/actions/runs/47672123652) | Failed: incorrect CEF packaging dependency path. Baseline/patched compilation and Windows IPC succeeded. Failure retained, not reclassified. |
| [47672722730](https://github.com/TarikhShow/XMP/actions/runs/47672722730) | **SUCCESS**: independent baseline/patched MSVC x86 engine builds, PE/export/source gates, independent real Windows pipe tests, 952-file packaging and real PowerShell install/Verify/corruption/Repair/uninstall preservation tests. |
| [47673489530](https://github.com/TarikhShow/XMP/actions/runs/47673489530) | **SUCCESS**: actual owner window startup/capture/confirmed close, using first-run binaries; no Start button clicked. |
| [47674543200](https://github.com/TarikhShow/XMP/actions/runs/47674543200) | **SUCCESS**: independent download and streaming verification of every complete-package ZIP entry, size and hash; source provenance and GTA exclusion checks; actual access-zero Win32 named-pipe server PID discovery probe and owner UI smoke. |
| [47674777760](https://github.com/TarikhShow/XMP/actions/runs/47674777760) | **SUCCESS**: repeated complete-package inspection and original native owner PNG preservation. Image SHA-256 `94c3bec46bf5128f906db096ea9b98e497406ffd7cf1b2ff2df9ff0f4b03ae7b` (7,671 bytes). This is NOT GTA. |
| [47675116047](https://github.com/TarikhShow/XMP/actions/runs/47675116047) | **FAILED**: added child-inheritance self-test returned 5 because its executable path had an incorrect escaped separator. Engine compile and independent IPC passed; packaging correctly did not run. Annotation retained. Fixed in 5fc6240. |
| [47676796012](https://github.com/TarikhShow/XMP/actions/runs/47676796012) | **SUCCESS**: corrected latest source. Baseline/patched builds, real child environment inheritance self-test, independent Windows IPC, complete packaging and real installer lifecycle tests passed. |

Native control tests exercise real Windows pipe/authentication/replay/timeout/PID APIs with a **simulated engine handler**. They are not actual attached GTA IPC. Local coordinator (2,114 assertions), menu ASan/UBSan fixture, patch composition, four packaging fixtures and 42 Node tests pass; these remain source/fixture evidence. Raw run JSON, annotations, integrity and installer records are under `evidence/phase6/`.

## Remaining release blockers and minimal owner procedure

**Phase 6 is not gameplay-complete.** No licensed GTA installation or authorized interactive Windows game station was provided. No GTA was launched; no public-server connection, in-game screenshot, menu rendering, cursor/Escape behavior, chat, scoreboard, resource compatibility, disconnect/reconnect or in-game shutdown is certified. Connected is not InGame. No new Beta or release is authorized by these checks.

Next: install the verified package on an authorized interactive Windows station with the owner's supported, legitimate GTA installation. Follow the quickstart and existing `tools/gta-validation` procedure, regenerating expected hashes for this exact new package rather than using historical Phase 5 hashes. Start XMP, record genuine process/IPC attachment and stage transitions, validate menu/focus/cursor/Escape, use an authorized compatible test server for roster/chat/scoreboard/resource tests, disconnect/reconnect, stop and verify actual process exit. Preserve failures and genuine captures. Never download/distribute GTA or bypass licensing/integrity controls.
