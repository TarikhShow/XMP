# Phase13 — engine callback lifetime and truthful acceptance

## Revisions and scope

- Branch: `arena/9b9dce2f-xmp` (unchanged).
- Starting report: `4140b54151b4f1093e72ce71fa40b175995c273c`; preceding validated source: `fd0a0cc00628daf72c60cbcd65c2fe0b3c603915`.
- Implementation: `e2355f8`, `c164032`, `79531db`, `28bfac2`, corrected final source `72d26d2f6721e9c30db6ca5dd6716988a7e2331e`.
- Pinned upstream: `1872235d9331ad74ba7f57de49e8346a55580be6`.
- No GTA launch or real MTA server session. No public release, installer distribution, main change, force push or runner search.

## Functional changes

### Safe mod callbacks and frame ownership

The pinned packet/resource callbacks can run within client operations, and mod initialization/destruction can emit events before the client is safe to query. Previously a lifecycle observation could immediately refresh the GUI and query the mod from within that stack. Exported mod events now enqueue bounded value-only observations; core-frame processing drains them before GUI work. Core observations drain preceding mod values first to retain causal ordering. Closing/hiding is scheduled to the safe frame boundary. Overflow discards incomplete history and applies EngineError instead of certifying partial connection history. Stop closes the inbox and prevents subsequent pulses from restarting control or touching the destroyed menu. Crash reporting remains atomic and defers engine work.

DLL residency alone is insufficient: the concrete mod manager now exposes its Idle/client-present condition through a core-owned accessor. Menu snapshots, diagnostic snapshots and input restoration use that lifetime condition. A loaded-but-stopping client is not queried and does not receive restored input ownership. No SDK vtable or shared mod interface ABI change.

### Real action availability and stale desktop state

Browser/settings actions report actual availability, not unconditional success. Failed or interrupted IPC makes engine state unknown and clears pending acceptance; later actions cannot use an old Ready/Error snapshot as permission. Diagnostic request failures are no longer recorded as a fabricated Idle state. Normal requested shutdown retains the existing cooperative path; no forced normal game termination was introduced.

### Acceptance attribution

Each diagnostic event carries monotonic milliseconds, UTC FILETIME and launch-attempt ID. New attempts reset lifecycle attribution even if bootstrap fails. The classifier considers only the latest process/launch and requires authenticated IPC. Connection/resources/disconnect need causal lifecycle observations and matching later successful state responses. History gaps block those observations. Menu/chat/input/roster counters are facts only, not acceptance passes. The former diagnostic-level counter overrides were removed. Gameplay state remains a fact, not completed gameplay acceptance.

Package preflight verifies exact upstream pin, engine x86 architecture, full-compose output, source revision format and no included GTA. Local bilingual reports preserve distinct machine facts and owner observations. Existing one-action acceptance remains the owner path; no manual developer log collection was added.

## Validation and limitations

- Local strict C++ Menu.cpp fixture: PASS, including loaded-but-stopping/unloaded input restoration. **SIMULATED GUI/MTA facade**.
- Local Coordinator/protocol model: PASS, 2,130 assertions. **SIMULATED**, no Windows/GTA.
- Local pinned-source runtime/client composition: PASS, including duplicate/drift rejection. **Static/simulated**, not execution in GTA.
- Local runtime packaging tests: PASS, four cases. Fixture package only.
- Windows run [48169119838](https://github.com/TarikhShow/XMP/actions/runs/48169119838), independent check `147841971538`: PASS real x86 Win32 controls and pipe APIs, real separate-process capability/identity/receipt/cooperative exit; **simulated engine handler**. Runtime.cpp fixture PASS with simulated MTA facade; Windows PowerShell diagnostic failure path and synthetic acceptance isolation tests PASS. Retained in `evidence/phase13/windows-focused-tests.json`. These results precede the final concrete-accessor compile correction and are not final-source validation.
- Full engine compilation exposed `CModManagerInterface` missing the new concrete method. Retained failure: run [48168616048](https://github.com/TarikhShow/XMP/actions/runs/48168616048), patched check `147840200084`, `evidence/phase13/mod-interface-build-failure.json`. Corrected through CCore rather than changing the SDK interface. A facade PASS did not establish pinned-engine compilation.
- Corrected final-source independent Windows check `147850425190`: **PASS** actual Win32 controls, real Windows pipe APIs/separate-process IPC with simulated handler, production Runtime.cpp with simulated facade, and Windows PowerShell acceptance tests. Evidence: `evidence/phase13/windows-focused-tests-final-source.json`.
- Corrected final-source baseline/patched Windows rebuild: [48171508294](https://github.com/TarikhShow/XMP/actions/runs/48171508294). **PASS** baseline check `147850425212`, patched check `147850424717`, independent check `147850425190`; exact validated source `72d26d2f6721e9c30db6ca5dd6716988a7e2331e`. Full pinned engine compose and x86 PE/export verification succeeded; retained in `evidence/phase13/windows-full-build.json`. Baseline does not run XMP tests. Patched native model/facade tests remain SIMULATED; real pipe tests do not establish actual GTA IPC.

Actual GTA bootstrap/module loading, CEGUI rendered pixels, physical input/Escape, Persian/English/mixed shaping in-game, real server discovery/connect/rejection, resource download/interruption, chat submission-to-server delivery/received rendering, server-defined scoreboard, gameplay, disconnect/reconnect, game shutdown/restart and GTA/low-end performance remain **BLOCKED**: no supported legitimate GTA installation and authorized real server session are available here. Roster snapshots are not server scoreboard verification. Chat command and independent echo counts are not correlated delivery. Cached/no-file sessions cannot prove transfer bytes. Windows desktop timing is not GTA performance.

Phase10 installer acceptance is retained, not repeated; it does not contain these new runtime changes. Candidate artifacts remain GAMEPLAY-UNVERIFIED and are not a public installer or release.

## Final artifact verification

Collector [48175064826](https://github.com/TarikhShow/XMP/actions/runs/48175064826),
check `147862797990`: **PASS**. Verified all 956 manifested payload files and ZIP
SHA-256, exact source, full compose, safe paths and no included GTA. Evidence:
`evidence/phase13/composed-artifact-verification.json`.

- Candidate artifact: [complete runtime](https://github.com/TarikhShow/XMP/actions/runs/48171508294/artifacts/16223763322).
- ZIP: `XMP-Native-72d26d2f6721-UNVALIDATED-GAMEPLAY.zip`.
- ZIP bytes: `225808819`.
- SHA-256: `d8942123f7708f76fdea4d100a28714c440fc025576330616a2300f962e171a1`.
- Manifest: 56 x86, 5 x64, 5 arm64 binaries and 890 data files. Architecture inventory
  is **not** execution validation of each architecture. The GTA-facing engine is
  x86; focused Win32 tests executed on the Windows x64 hosted environment.

This is a candidate complete runtime, not an accepted gameplay build. Documentation
and retained evidence after `72d26d2` do not change executable source. Nothing was
published as a release or installer. Remaining blocked owner/game/server criteria
are listed above rather than converted into fixture passes.
