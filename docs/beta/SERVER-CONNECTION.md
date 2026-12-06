# Server Discovery and Connection

Current provider: `PublicProvider` in `services/servers.cjs`, using the existing public master-list endpoint. Provider transport and orchestration are separated from Renderer. No XMP-hosted directory, account service or server is claimed.

## Implemented behavior

- Bounded response (16MiB), v0/v2 parser, safe buffer reads, byte-length metadata.
- Empty v0 list handled as an empty list; malformed dotted numeric addresses rejected.
- Name, address, players/capacity, mode/map/version when supplied by protocol.
- Explicit `Unknown` compatibility and null ping; no inferred compatibility or fake latency.
- Single-flight refresh, 15s timeout, cancellation, last-success timestamp and stale rows after failure.
- Search by name/address/mode; filters for Favorites, known player count and known open slots.
- Server Details, local Favorites, direct host:port input and Quick Launch from confirmed history.
- Player counts display independently of name availability.

## Connection

A validated target is passed to Client. Mandatory managed files and bridge manifest must verify before launch. Actual engine events drive state; selecting a server or receiving a directory entry never implies successful connection. Standard password/full/compatibility error dialogs remain engine-owned; telemetry exposes explicit codes when hooks observe them.

No parallel ping scan is performed. A future real single-server query can be added to the provider/service boundary with rate limits, but is not implemented here. Replacing directory infrastructure does not replace the engine network protocol.

## Test boundary

Unit protocol fixtures and provider failure/cancel/race tests passed. Fixtures are synthetic, not captured from the live master. UI smoke injects a clearly synthetic `fixture.invalid` server; it is not product backend data.

Live listing and two public-server connections are **BLOCKED**: this sandbox does not permit outbound access to the master service and has no Windows/GTA runtime. No attempts to stress, scan or manipulate public servers were made. Native validation should record server/version/time/normal connection result without recording credentials.
