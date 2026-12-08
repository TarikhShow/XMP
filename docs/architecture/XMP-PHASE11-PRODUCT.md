# Phase11 — native product implementation and acceptance

## Scope / identity

Starting commit: `99300b736000e14e17d41a001eb9875d5efc4d71`.
Last implementation commit / final validated product source: `7564cfc09ddb9e98e6c928d807cd3fe782c57838`.
Subsequent commits contain reports/evidence only.
Branch: `arena/9b9dce2f-xmp`. No main update, force push or public release.
Pinned MTA source: `1872235d9331ad74ba7f57de49e8346a55580be6`.

This is product implementation, not another installer audit. The accepted Phase10
installer/runtime and its evidence are preserved. Phase11 builds are candidate
runtime artifacts, not a claim that the Phase10 EXE contains these new changes.
No GTA content is included. GPL/upstream credits and server protocol/resources remain.

## User-visible changes

- A real, resizable Win32 pre-game desktop: searchable local saved destinations,
  favorites and recent accepted-connection filter, direct address input, persistent
  nickname draft, live browser, game focus/start, engine settings, disconnect,
  cooperative stop and diagnostics. No Electron runtime is needed.
- Empty-by-default saved list; no invented servers/ping/player data/reachability.
  MTA master-server discovery stays in the actual native engine browser. This is
  **not** an implemented pre-game live master-server list.
- Local atomic per-user profile/address persistence outside installed payload;
  latest accepted destination stays first after restart. No server passwords or
  capability tokens are stored. Recent flag requires correlation with this
  authenticated request's ConnectRequested and later Accepted observation; missing
  correlation fails closed. Accepted is not resource completion or gameplay.
- Browser/connect/settings requests can start the normal bootstrap, defer until
  authenticated engine readiness, and stop on actual failures. Explicit rejection
  guidance persists in a dialog instead of disappearing in the next status poll.
  Disconnect/stop and launch failure cancel pending desktop actions.
- New authenticated nickname operation validates the real pinned MTA rules and
  calls its CVar/save path only Ready/Error, not during shutdown. Connect/browser
  apply a nonempty draft first and do not proceed after rejection. Blank draft
  keeps the engine setting. Printable ASCII without spaces, max 22 bytes: no false
  Persian-nickname support claim. Engine remains authoritative.
- Registered GTA-path hint is explicitly not version/integrity detection. One-click
  read-only preflight launches the existing diagnostics script and opens its report;
  report completion is not asserted merely because PowerShell starts.
- Actual game exit/disconnect restores the desktop; process handles and authenticated
  engine lifecycle remain authoritative. A crash can replace an earlier generic
  error reason, without making every duplicate error overwrite the first failure.
- Native in-game hub retains upstream chat, mod snapshot roster, resources/settings,
  input ownership, Escape and cooperative shutdown. Added English/Persian navigation
  hints explain chat and server-scoreboard ownership. This phase does not replace
  the server's scoreboard or invent local chat.

Details: [native desktop usage](XMP-NATIVE-DESKTOP.md) and
[pinned integration trace](evidence/phase11/SOURCE-TRACE.md).

## Low-end / responsiveness work

The idle owner worker now blocks on a wake event when no game/bootstrap exists
instead of waking every 100 ms. Pending work wakes it immediately. Active engine
supervision/polling remains bounded and real. In-game menu layout is recomputed
only when resolution or RTL direction changes, not every refresh.

Actual Windows CI desktop sample (run `48139547474`, source `7564cfc`):
startup 486.3061 / 83.905 ms; working set 16,142,336 bytes; measured CPU 0 ms during
1,002.9378 ms idle. These are one hosted-runner sample with finite timer resolution,
not zero-CPU guarantees, before/after benchmarks, GTA memory/FPS measurements or
low-end hardware certification. No pretend Lite/Balanced/High profiles were added.

## Validation

### Local, simulated / model only

- Strict g++ `-std=c++17 -Wall -Wextra -Werror`: coordinator/protocol **2,130 assertions
  PASS**; nickname frame validation and crash-after-error included.
- Native menu fixture **PASS**: states, input/modal gates, locale/RTL layout,
  640x480, pagination/unavailable roster, chat/browser/disconnect/shutdown callbacks.
- Destination model **PASS**: parsing, ports, URI rejection, search, favorites,
  recent semantics, request-ack revision correlation and persistence order.
- Legacy launcher Node tests **42/42 PASS**. This is regression coverage, not the
  native desktop and not GTA evidence. `git diff --check` PASS.

### Actual Windows execution

Run `48139547474`, source `7564cfc`, independent job `147737121491` **SUCCESS**:
MSVC x86 desktop/control builds; real Windows named-pipe authentication, replay,
invalid frame/opcode/version, identity, timeout and cooperative separate-process
exit tests **PASS**. Pipe handler is **SIMULATED engine**, not GTA IPC.

Actual Win32 app/control test **PASS**: isolated LOCALAPPDATA; insert favorite;
search hides nonmatch; nickname/profile written; no fabricated recent flag; normal
close; actual process restart restores favorite; all checked controls inside a
640x480 window; no overlapping action buttons. No Connect or game launch was clicked.
Raw results: `evidence/phase11/windows-independent-desktop.json`.

Full baseline/patched build and complete candidate runtime: **PASS** in run
`48137985399` (source `19c426dc236a5a821b737f96fed8bb9a4d0e1ca6`), including
actual x86 PE/export checks, all native fixtures, Windows pipes, owner self-test
and actual desktop controls. Raw: `evidence/phase11/windows-full-build.json`.
Windows collector `48141021238` independently verified all **954** ZIP payload
entries against their manifest and digest; **948** files beyond the old six binaries.
Archive `XMP-Native-19c426dc236a-UNVALIDATED-GAMEPLAY.zip`, **225,788,899** bytes,
SHA256 `93608d50aa58ed67539f0737b03a4009b1917d51f4a091e21ba8dbc96e035d5f`.
Includes 56 x86 / 5 x64 / 5 arm64 / 888 data entries, no GTA. Raw:
`evidence/phase11/composed-artifact-verification.json`.

Final history-restore revision full rerun **SUCCESS**: run `48139547474`, source
`7564cfc09ddb9e98e6c928d807cd3fe782c57838`. **All three** baseline, patched and
independent jobs succeeded. Full engine/control build, Windows fixtures/pipes,
owner self-test and actual native controls passed; complete runtime package uploaded.
Final-source results are in `evidence/phase11/windows-full-build.json`.
Final artifact integrity collection is run `48142468745`; see the record below.
Do not mislabel the earlier 19c426d ZIP as the final-source artifact.


Final-source artifact verification **PASS** (collector `48142468745`):
`XMP-Native-7564cfc09ddb-UNVALIDATED-GAMEPLAY.zip`, **225,789,221 bytes**, **954 manifested files**;
SHA256 `849f932b191a50701fe993516b495b7bda59f8c9ca195bb0485bb831c9e3fd1c`. No GTA content; complete compose output.
Private validation artifact (not a public release):
https://github.com/TarikhShow/XMP/actions/runs/48139547474/artifacts/16206345243
The evidence record now tracks this final artifact; the earlier ZIP values above
are historical first-success results, not the recommended candidate source.

### Failures retained / corrected

1. Actual full Windows run `48133004113` failed in Runtime.cpp at invalid
   `SString(request.payload)` construction (const array overload). Corrected to
   the actual CVar setter's const-char-pointer overload; retained in
   `first-windows-build-failure.json`. Baseline and independent pipe jobs passed;
   that failed run is never counted as product validation.
2. Real desktop smoke originally used SetWindowText against cross-process controls;
   the favorite click encountered a modal invalid-input dialog. Bounded messages
   exposed this in run `48137945606`. Corrected harness uses bounded WM_SETTEXT.
   `desktop-test-harness-failure.json` retains the observed failure. Subsequent
   actual native-control tests in `48137985399` and `48139547474` passed.
3. Local model caught wrong mtasa:// prefix length and first-error preservation
   regression; fixed before Windows execution. Review caught overlapping diagnostics
   and in-game-menu buttons and reverse history replay; fixed with coverage.
4. Superseded/cancelled validation runs are not passes. Build annotations no longer
   let compiler /errorReport command lines hide actual compiler diagnostics.

## Not completed / genuine blockers

**No GTA was launched. No existing MTA server was tested.** No authorized legitimate
GTA station was supplied; runner inventory was not repeatedly probed. Game checks
are **BLOCKED**, not passed by simulated handlers or successful native Windows UI.

Outstanding: real authentication/engine attachment inside GTA; real launch/connect
and accepted-history correlation; actual English/Persian rendering/shaping and
physical input/focus/Escape/chat; live-server password/rejection/version compatibility;
resource interruption/retry; actual server scoreboard/HUD/Lua behavior; gameplay,
low-end FPS/VRAM/CPU; disconnect/return and safe real-game restart/crash handling.
Pre-game desktop is English; full Persian/RTL desktop localization is not delivered.

The custom pinned MTA 1.7 build may be rejected by existing servers. None of the
source-preserving decisions above certify production server compatibility.
Official DirectX prerequisite install/recheck on a real owner machine is still an
acceptance gate; no unofficial dependency mirrors/bypasses were added. Trusted
retained-version reselection remains recovery, not transactional rollback.

Phase10 successful installer lifecycle tests were deliberately not rerun. Product-only
workflow mode skips installer compilation/lifecycle but still requests full native
build/package. A future installer containing Phase11 needs manifest-owned packaging
and targeted regression validation; do not copy binaries into the accepted install.
