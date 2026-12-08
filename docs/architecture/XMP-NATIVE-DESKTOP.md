# Using the native XMP client

The Phase11 desktop is a Win32 application, not an Electron wrapper. It is still
**GAMEPLAY-UNVERIFIED**. Use the complete candidate runtime in a new directory;
never replace individual files inside a manifest-owned Phase10 installation.
The Phase10 installer and its accepted lifecycle are retained unchanged.

## Before the game

- **Saved destinations** is your local address book, not a master-server/online
  list. It starts empty. Enter a real hostname/IPv4 address, optionally `:port`
  (default MTA game port 22003), or `mtasa://host:port`.
- **Save / favorite** stores the destination, or toggles its favorite flag if
  already saved. **Remove** removes the selected saved entry. Search filters
  saved addresses without issuing background network queries. The filter offers
  all saved, favorites and recent accepted connections.
- Nothing is labeled currently reachable/online, and no players or ping are
  invented. Recent entries mean an authenticated engine actually reported an
  Accepted event for a desktop-requested connection; this is not proof of resources
  loading, gameplay or current reachability. Most recently accepted entries appear
  first. Actual GTA-backed history creation remains an owner acceptance check.
- **Live browser** launches/focuses the game as needed, waits for authenticated
  engine readiness, applies the nonempty nickname draft, then opens MTA's native
  discovery browser. Live master-server discovery remains **inside the engine**,
  not an untested reimplementation in the pre-game desktop.
- **Connect address** uses the existing native ConnectManager and networking,
  after engine readiness and nickname validation. A queued request is not a
  connected/gameplay assertion. IPv6, embedded passwords and URI query strings are
  not supported by this direct-connect field. Use the engine browser for password
  prompts; the desktop does not store credentials.

## Nickname and settings

The nickname is a local draft until applied through authenticated engine dispatch.
**Save profile / apply** persists the draft before game startup; when the engine
is ready it requests the engine nickname change/save. Connect and Live browser
also apply a nonempty draft first, and stop if the engine rejects it.

A blank draft keeps the engine's current saved nickname. The pinned MTA nickname
validator accepts printable ASCII without spaces, up to 22 bytes; Persian nicknames
are not falsely advertised as supported. Engine-side validation is final. Applying
while connected/initializing may be rejected: disconnect and wait for Ready.

The live status area reports the actual engine nickname/state; a local draft is
not a fabricated connected identity. The desktop does not silently overwrite an
edited draft when the engine reports another nickname. **Engine settings** opens
the existing native settings window, including graphics, audio, language and binds;
there are no cosmetic Lite/Balanced/High presets claiming unmeasured FPS improvements.

The profile and up to 64 destinations are local to the Windows user at
`%LOCALAPPDATA%\XMP\NativeProfile\desktop.ini`, outside version-owned payload.
They contain deliberately saved addresses/nickname preferences, not passwords,
license data or capability tokens. Do not share that file if your addresses are
private. Diagnostics does not collect it. Normal uninstall preserves user data.

## Navigation, errors and diagnostics

- **Start / focus game** uses the normal native bootstrap. Missing prerequisites
  or integrity failure block launch; no success is inferred from elapsed time.
- **Diagnostics / GTA check** starts read-only preflight and opens the report when
  complete. The registered-path desktop hint is not game-version verification.
  For full real-game diagnostic collection, close this owner first and use the
  installed Start-menu diagnostic entry or Invoke-XmpGameDiagnostic.ps1 normally.
- **Disconnect** uses the authenticated engine request. The owner is restored on
  an observed disconnect or actual game exit. It is not a replacement in-game menu.
- **Stop game** requests cooperative shutdown and waits for real process exit.
  Closing the owner does not kill GTA or recover its capability session later.
- Rejected explicit engine actions show actionable guidance instead of disappearing
  under the next status poll. Pending launch actions are cancelled on launch failure
  or desktop disconnect/stop. A failed connection is not saved as an accepted recent.
- Actual crashes can now supersede an earlier connection error rather than being
  discarded as a duplicate failure. No automatic destructive crash recovery is added.

## In the game

F10 / the `xmpmenu` bind opens the existing XMP native hub; Escape/close restores
upstream input ownership. Chat opens the existing MTA chat input and uses normal
server messages/networking. Player names/ping/download byte counts come from the
actual mod snapshot/transfer paths. Missing data remains unavailable, not invented.
Close the XMP menu before using the server's own scoreboard binding: its Lua
resources and controls are preserved, not replaced by a guessed client scoreboard.

The menu caches unchanged layout geometry, still recomputes on resolution/RTL
changes, and has English/Persian navigation hints. The desktop is resizable and
fits the work area; its real Win32 controls are checked at 640x480 in Windows CI.
Persian shaping/typing, physical input/focus, rendered in-game layout, actual chat,
server scoreboard, download failures, disconnect and safe game restart still need
the final legitimate-GTA acceptance procedure in XMP-OWNER-ACCEPTANCE.md.

While no game is running the native worker waits on an event instead of polling.
Startup/idle CPU/working-set observations from CI concern only this desktop, not
GTA memory, GPU performance, gameplay latency or low-end hardware certification.
