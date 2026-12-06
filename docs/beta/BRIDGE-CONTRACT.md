# Bridge v1 — Implemented Telemetry Contract

Transport: Windows named pipe `\\.\pipe\xmp-<random>`; Unix-domain socket for local integration tests. One NDJSON message per short-lived connection. There is no public TCP listener or engine-command execution API.

## Envelope

Fields:

- `v`: integer 1.
- `session`: current launch UUID.
- `token`: per-launch random 32-byte secret encoded as 64 hex characters; never log/export it.
- `source`: `core` or `game`.
- `epoch`: positive safe integer, identifies the loaded emitting module instance.
- `seq`: increasing positive safe integer per source/epoch.
- `pid`: positive OS process ID, pinned by the first accepted frame.
- `event`: allowlisted lifecycle event.
- `code`: optional safe machine-readable code, not arbitrary error text.
- `address`: optional bounded host:port; coordinator validates before using in history.

The native emitter uses only fixed event/code strings and sanitized hosts. It never includes nickname, server password, logs, arbitrary resource data or filesystem paths.

## Events and hooks

- `engineReady`: CCore network-readiness transition.
- `heartbeat`: CCore frame pulse, throttled to 2 seconds.
- `connecting`: CConnectManager Connect.
- `loading`: CCore SetConnected(true), deliberately not interpreted as Connected.
- `connected`: CClientGame loaded/network-connected hook, excluding editor.
- `disconnected`: engine mod destruction, core flag reset, abort.
- `connectionFailed`: network error; server-full/invalid-password/version mismatch and rejected Connect paths receive codes.
- `exiting`: Quit/destructor intent; OS PID disappearance is still required for observed exit.

## Additive native observations (next development increment, not released Beta evidence)

- `gameInitialized` (`game` source only): emitted immediately after `CClientGame` calls `GetGame()->Initialize()` and that call returns. This can also describe non-public-server contexts. Not a join/resource-completion assertion.
- `resourceLoading` (`game` source only): emitted when `CResourceFileDownloadManager::AddPendingFileDownload` observes both pending and active lists empty before queuing work. Can recur during gameplay; no per-file identifiers, progress or completion promise.

These optional v1 events record desktop observation timestamps only. They never advance the desktop phase to Connected/Playing. They have pinned-source/fixture tests but **no actual GTA execution evidence yet**. The published 2.1.0-beta.1 binary does not contain this increment.

## Validation and failure policy

Constant-time secret comparison after byte-length check; current-session match; version/source/event/type/range checks; PID consistency; replay rejection. Maximum frame 4096 bytes, 8 simultaneous sockets, 2s incomplete-frame timeout, 32 source/epoch combinations per launch. Tokens are removed before dispatch to product services.

The native emitter attempts an overlapped local pipe write, waits up to 5ms before requesting cancellation, then completes cancellation before releasing stack memory. Cancellation completion is not a hard real-time latency guarantee; overhead must be measured in Windows. Missing Shell pipe never waits for Shell startup. No worker thread persists across DLL unload.

Heartbeat connection closure alone is not a disconnect event: every frame has its own connection. Lease expiry produces StateUnknown, never a fabricated disconnect or crash. There is currently no state-snapshot RPC or reattach handshake after Shell restart. A lost one-shot event can therefore leave state unknown until recovery/exit; this is a known native-validation risk.

## Source maintenance

`scripts/apply-bridge.py` validates all pinned anchors before source writes, copies `engine/XmpBridge.h`, and rejects reapplication/drift. Current source SHA: `1872235d9331ad74ba7f57de49e8346a55580be6`.

Contract application was tested against downloaded pinned source. This is not a C++ compiler test. Win32 pipe semantics, environment inheritance into GTA, DLL symbol/lifetime behavior, shutdown and error mapping remain BLOCKED until a rebuilt Windows client can run.
