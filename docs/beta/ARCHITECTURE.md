# XMP Beta — Implemented Architecture

Status: local implementation; native/runtime gates remain open. This document describes code, not a future backend.

```text
Renderer (ui/index.html + i18n.js + app.js + design tokens)
  ↕ narrow preload invoke API / pushed xmp:state events
main.cjs — composition and policy
  ├─ Settings: queued atomic writes, backup/recovery, profile policy
  ├─ Servers: provider orchestration, cancellation, freshness
  │    └─ PublicProvider: current public master-list protocol
  ├─ Client: sessions, process launch, readiness/connection/exit state
  │    └─ Bridge: authenticated v1 local telemetry socket
  │         ← CCore / CConnectManager / CClientGame pinned-source hooks
  ├─ Installation: managed manifest, hashing, validation, offline repair
  ├─ Windows process probe: conservative stale-session recovery
  └─ electron-updater: GitHub check/download, installation safety gate closed
```

## Existing boundaries, not parallel applications

- Electron and the existing C++ engine remain. No new backend, UI framework or runtime service was introduced.
- `services/**/*.cjs` is explicitly included in desktop packaging.
- Server provider is injectable (`list(signal)`); normalized rows and freshness are not tied to DOM code.
- Game state is owned by Client, not a launch button or inferred directory statistics.
- Shell→engine launch still uses a validated URI and `spawn` without a shell. Engine→Shell lifecycle is v1 telemetry. Interactive command RPC is **not** implemented.
- GitHub updater is composed in main; a generalized update-provider plugin system is not claimed. It can be extracted when a second real provider exists.
- Content foundation is limited to distribution manifest/validation and offline repair. No arbitrary executable mod installer exists.
- Local app state is JSON schema 1. Writes are serialized, file-fsynced and renamed atomically; prior bytes are backed up. Directory-fsync/power-loss guarantees are not claimed across all filesystems.

## Trust boundaries

Sandbox/context isolation/nodeIntegration=false/CSP and navigation restrictions remain. Renderer has no arbitrary filesystem or process API. IPC checks sender and main frame. Inputs are normalized at service boundaries. Remote server metadata is rendered using textContent.

Bridge token/session are generated per launch and passed via process environment, never persisted/exported. This is message authentication, not binary attestation and not protection against malware with equal-user privileges. Node's local pipe permissions and randomized endpoint are used; custom Windows ACL behavior still requires native verification.

Integrity manifest is bundled with the application and trusted as part of its installation boundary. Hash verification prevents mismatched repair files, not compromise of both application and manifest. Code-signing and a signed remote-manifest trust chain remain open.

## Product limits

In-game XMP branding from baseline is retained; no server HUD/resource replacement occurs. GTA path selected in Shell is diagnostic only. Nickname/password prompts and effective GTA path remain engine-owned. Online accounts/Friends/Store are not implemented or displayed.

## Blocker-closure additions

Build host requires Node >=22.12.0; scoped dependency overrides are documented in DEPENDENCY-REVIEW.md. Runtime dependencies remain unchanged. Windows Shell/Installer is x64; pinned GTA Client Core is x86 by upstream design. AfterPack now generates a build-time owned-file NSIS removal macro; it is not an installed/untrusted inventory. Unknown files, engine mutable directories and Shell AppData are not enumerated for deletion. Generator tests are not Windows uninstall certification. See WINDOWS-VALIDATION.md for current provenance and pending native gates.
