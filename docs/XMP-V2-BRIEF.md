# XMP v2 — implementation brief

Build a real independent desktop launcher, not a recolored engine main menu.
Use a restrained premium visual system: graphite, warm ivory, muted champagne;
no cyberpunk/neon, no fake metrics, accounts, servers or progress indicators.

## Product boundaries
- XMP is the visible product identity. Required engine/dependency attribution stays in Licenses.
- Use existing public multiplayer servers now; no claim of XMP-owned infrastructure.
- Standalone launcher controls discovery, favorites, direct connection and GitHub updates.
- Existing engine still handles GTA discovery, nickname, password prompts and gameplay.
- Replacing in-game engine menus is separate work; launcher replacement does not accomplish this.
- Never remove upstream authorship/license notices, or imply a new proprietary engine.

## Implemented first slice
Electron sandboxed UI, narrow IPC API, bounded public master-list parser (v0/v2),
explicit user-initiated server-list fetch, local favorites, validated host:port,
engine launch without a shell, GitHub electron-updater with explicit download/install.
The directory reads addresses and available name/player metadata from the published master list; it does not probe individual servers or fabricate ping.
No UDP scanning/probing or unsolicited connections to listed hosts.

## Release acceptance
- Windows clean install, direct connection, favorites persistence and uninstall tests.
- Live directory must be tested outside the network-restricted development sandbox.
- Two published versions required for end-to-end updater test.
- Bump package.json version and lockfile for every update; release tags must be semver (`v2.0.0`). Existing versions are never overwritten.
- New GitHub assets: installer, latest.yml and blockmap; old v1 exe alone is not an update feed.
- Existing GPL engine sources pinned by build workflow and modification script remain available.
- Unsigned builds may trigger Windows SmartScreen; code signing is not configured.
- Later: first-party server directory, engine menu overhaul, opt-in richer server metadata.

Development dependencies currently have npm audit advisories; production npm dependencies audit clean. Review build-tool advisories before production signing/distribution.

Desktop engine patch: upstream executable installers/sidegrades are blocked in favor of full GitHub package updates. Discovery metadata remains enabled. Servers requiring other engine versions remain incompatible until XMP updates; no compatibility bypass is attempted. Upstream news/diagnostics behavior has not been removed. Close the game before installing desktop updates.
