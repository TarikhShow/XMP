# Native increment 01 — execution and evidence

Date: 2026-12-05. This is a first implementation checkpoint, not the completed real-client transformation. Existing released Beta is unchanged. No installer or release produced this cycle.

## Source changes and implementation

- `engine/XmpNativeStatus.h`: small desktop-independent native status presentation boundary. Three independent engine facts, no inferred Playing state or sensitive identifiers.
- `scripts/apply-native-client.py`: fail-closed patch into pinned `Client/core/CCore.cpp`. Registers `xmpstatus` on the existing native command console, reads actual native APIs, disables scripted binds. Header included by an existing compiled translation unit; no parallel executable, GUI framework or dependency added.
- `scripts/apply-bridge.py`: hooks `CClientGame` after the real game Initialize call and `CResourceFileDownloadManager` at the first queued resource in an empty pending/active batch. No network or Lua behavior changed; two telemetry observations added.
- `launcher/services/bridge.cjs`: allowlists additive v1 observations and requires game source plus existing authentication/schema validation.
- `launcher/services/client.cjs`: records observation times without changing lifecycle phase or successful connection history. Repeated queue starts during gameplay do not revert Connected to Loading. A new launch clears observations.
- `.github/workflows/build-desktop.yml`: applies native patch, checks hook contracts and compiles/runs native status fixture with Windows x86 MSVC in future builds. No release/publishing policy changes.
- Tests: `engine/test/native-status.cpp`, `scripts/test-native-client.py`, `scripts/verify-engine-hooks.py`, `launcher/test/lifecycle.test.cjs`.

## Evidence matrix

| Feature / check | Method and observed result | Classification | Limits |
|---|---|---|---|
| Source pin | Local `git -C upstream rev-parse HEAD` equals `1872235d9331ad74ba7f57de49e8346a55580be6` | PASS — source inspection environment | Not runtime |
| Native status logic | g++ 12.2.0, C++17, `-Wall -Wextra -Werror -pedantic`; executable exit 0; all 8 fact combinations | SIMULATED — supplied snapshots, assertions passed | Not Windows, CEGUI or GTA |
| Native command patch | Apply to actual pinned CCore in temporary tree; exact single registration/header; duplicate/drift rejected without source mutation | SIMULATED — source contract assertions passed | Does not compile CCore |
| New real-event hook placement | Pinned-source patch contract verifies Initialize-before-event and empty queue guard; repeated/drift patch rejection | SIMULATED — source contract assertions passed | No event observed in a game |
| Additive protocol observations | Source/authentication rejection, timestamps, no false gameplay, repeat queues, launch reset tests | SIMULATED — assertions passed | Native sender/GTA not exercised |
| Desktop regression suite | `cd launcher && npm test`: 41 tests, 41 passed, 0 failed | Local suite succeeded; game/lifecycle fixtures remain SIMULATED | Filesystem/Node tests do not prove multiplayer |
| Whitespace/diff validation | `git diff --check`, exit 0 | PASS — repository validation | Not feature behavior |
| New full Win32 engine build | Windows runner/MSVC unavailable in this local Linux execution; workflow steps added but not dispatched | BLOCKED in local environment | Earlier Beta build does not validate this code |
| Native command inside game | Requires rebuilt engine + Windows + supported legally installed GTA SA | BLOCKED | No game installation/session available |
| Public server connect/load/play/disconnect | Requires preceding real game environment and network access to selected compatible servers | BLOCKED | Sandbox network allowlist also excludes public server endpoints |
| XMP native coordinator/control receiver | No implementation in this increment | NOT IMPLEMENTED | Current Bridge remains telemetry only |
| XMP in-game menu/chat/scoreboard replacement | No integrated XMP implementation in this increment | NOT IMPLEMENTED | Existing upstream systems are not claimed as new XMP features |
| Native performance profiles and measurements | No hardware/game measurements | NOT IMPLEMENTED | No claimed improvement |

## Reproduce local checks

```sh
# upstream must be the exact pin; checks work on temporary copies
python scripts/test-native-client.py upstream
python scripts/verify-engine-hooks.py upstream
mkdir -p .cache/native-client
g++ -std=c++17 -Wall -Wextra -Werror -pedantic engine/test/native-status.cpp -o .cache/native-client/native-status-test
.cache/native-client/native-status-test
(cd launcher && npm test)
git diff --check
```

Local detailed output lives in `.cache/native-client/` (ignored; not required to reproduce). This report preserves result counts/methods without large generated artifacts or secret-bearing logs.

## Next target-environment validation, not a completed test

Build the workflow on this branch with `publish_existing_beta=false` (the default); do not publish another Electron-only Beta. On a Windows machine with a legally installed supported GTA SA copy, launch the rebuilt native client without Electron; open its native console and run `xmpstatus` before/during/after a connection. Verify its independent flags against native state and ensure the missing pipe does not prevent play. Run a second session with the desktop observing authenticated events; correlate initialization and resource-queue observations with real game logs. Recheck rejection/disconnect, late downloads, editor/local contexts, mod unload, exit, server HUD/resource coexistence and overhead. Only those actual observations may become gameplay PASS evidence.

Then implement the native coordinator/secure command boundary described in the architecture document; diagnostics and one-way telemetry are explicitly not a substitute for it.
