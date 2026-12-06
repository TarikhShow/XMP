# Client Lifecycle

Implementation: `launcher/services/client.cjs`; composition in `main.cjs`.

## States and evidence

| State | Evidence |
|---|---|
| Idle | No session started |
| Validating | Exclusive launch lock acquired; preflight executing |
| Launching | Bridge listener ready, process creation requested; spawn does not imply ready |
| EngineReady | Core network-readiness hook |
| Connecting | Engine Connect entry past network-ready check; target normalized |
| Loading | Engine core ingame/loading flag, **not** proof of connection |
| Connected | Game DLL's loaded-and-connected hook, non-editor and network-connected condition |
| Disconnected | Game destruction/core disconnect or aborted connection |
| Exited | Engine PID observed gone after an explicit exit event, or explicit Windows no-process recovery |
| LaunchFailed | Preflight or OS spawn failure |
| ConnectionFailed | Actual engine rejection/network-error event; code can be generic |
| UnexpectedExit | Known engine PID disappeared without observed orderly exit; NOT a proven crash diagnosis |
| StateUnknown | Lost heartbeat, ready timeout, bootstrap handoff without telemetry or persisted unverified session |

`StateUnknown` stays locked. No auto-relaunch, repair or update over an unobserved game.

## Sessions and handoff

Each launch has a UUID. Bootstrap exit does not equal GTA exit. A valid bridge frame identifies the engine PID; process liveness is sampled at 1s only during an active launch/session. Heartbeats are normally emitted at 2s; silence >8s after known PID leads to unknown. Launch without readiness >30s becomes unknown even if core heartbeat exists.

History is appended only on the game-source Connected event with a validated target. Launch attempts alone never create successful history. Disconnect/exit timestamps close segments. In-game server changes can update target through core Connect telemetry. Directly switching an already-running engine from Shell is **not** supported: use the engine's existing UI or exit it first.

## Closing and recovery

Normal Shell close is prevented while a session is active/unknown. Forced termination cannot be prevented; a persisted nonsecret guard protects against accidental relaunch after restart. Known dead PID can clear a startup guard; absent PID remains unknown.

Windows recovery action queries tasklist for standard engine/GTA process names twice and requires explicit user confirmation. It does not kill any process. Custom process names, PID reuse and native probe behavior remain Windows QA concerns. No process identity attestation is claimed.

## Tests

Unit tests distinguish bootstrap/engine/world readiness; reject core Connected assertions; test missing-engine failure, repeated launch, silence and unexpected exit. An actual Node child and actual local socket simulate an engine lifecycle in integration tests. That simulator is test-only and excluded from packaged files. Real Windows engine lifecycle remains BLOCKED.
