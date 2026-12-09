# XMP Native Beta — getting started

XMP is a native Windows multiplayer client built on the pinned MTA engine. No
Electron is required. Provide your own legitimate supported GTA: San Andreas;
GTA files are not included. The Beta is unsigned.

## Your hub

- **Home:** start/focus the game or explore multiplayer communities.
- **Servers:** Refresh obtains the actual MTA master list and queries servers using
  ASE. Search name, address, mode or map. Filter favorites, recent destinations,
  servers with players, available slots or no password; sort by name, players or
  measured ping. Select a row for details; **Query selected** refreshes that server.
  A dash means unavailable, never an estimated number. Master-reported information
  is not a guarantee that the server will accept a connection.
- **Connect address:** enter `hostname:port` or an `mtasa://` address. The game and
  connection are owned by the original MTA engine. Password/version/full-server
  prompts remain engine-owned. Recent destinations are recorded only after the
  engine actually reports acceptance.
- **Profile:** save your nickname (MTA's 1–22 printable ASCII rule). Changes apply
  through the engine when offline; an active server can own your session nickname.
  This is a local profile, not an invented XMP cloud account. Existing server
  accounts/authentication continue to be owned by each server's resources.
- **Settings:** open the real engine graphics/audio/controls/gameplay settings.
  There are no duplicated sliders or cosmetic performance toggles. Language is
  English/Persian, with RTL layout. Offline locale changes use the engine's normal
  UI rebuild. A language toggle during gameplay changes the XMP hub without
  rebuilding server-owned GUI; the engine locale catches up after disconnect.
- **Library:** Verify files, run offline Repair, check/download native Beta updates,
  cancel a download, or explicitly install a SHA-256-verified update. Updates use
  the official XMP GitHub releases and their published asset hashes. Nothing is
  installed silently, and a download never overwrites a running runtime. The
  standalone release-download link remains available for manual recovery.

## In the game

The native XMP hub opens through the actual engine GUI. Escape and `xmpmenu` use
its focus/input handoff; Settings and Servers open the existing engine paths. Chat
uses the existing chat entry; resources, networking, Lua and server-owned scoreboard
bindings are not replaced. The roster is informational and is **not** a replacement
for a server's scoreboard. Resource feedback displays the engine's actual transfer
bytes; no artificial progress or loading percentages are generated.

Disconnect returns to the hub. Stop game requests normal engine shutdown and waits
for process exit; closing the desktop does not force-kill GTA.

## Installation and recovery

Install the complete native Setup, not individual DLLs. Keep existing settings and
user files. Supported classic US/EU 1.0 GTA and optional legacy x86 DirectX libraries
are checked by the normal launch/acceptance paths. If the prerequisite gate blocks
launch, follow the local guidance to [Microsoft's DirectX June 2010 package](https://www.microsoft.com/en-us/download/details.aspx?id=8109).
Never download loose DLLs or disable security protections.

Verify is read-only. Repair runs the retained Setup offline, preserving modified
text/configuration rather than overwriting it. A repair refusal is intentional:
keep your changes and install into a new empty directory for clean recovery.
Uninstall removes unchanged owned files only; user data, modified files and backups
survive. Known settings/server cache migrate across side-by-side upgrades.

## Validation boundary

Native Windows desktop behavior, real MTA master/ASE discovery, official XMP update
download/hash verification, engine compilation, native GUI rendering and installer
lifecycle are separate tests. Native GUI harnesses still use stub game/network
services. They do not establish actual GTA gameplay or real server compatibility.
Use Library's Real Game Acceptance action for a timestamped bilingual checklist and
local report. Unobserved rendering/input/gameplay/network checks must remain BLOCKED.
