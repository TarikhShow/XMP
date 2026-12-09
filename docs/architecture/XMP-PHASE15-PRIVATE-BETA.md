# Phase15 — installable private native Beta 0.15

## Publication update — explicitly requested by owner

The owner subsequently authorized releasing the Setup. The exact accepted installer
is now public as [v0.15.0-beta.1](https://github.com/TarikhShow/XMP/releases/tag/v0.15.0-beta.1),
**Pre-release**, not stable and not marked Latest. No binary was rebuilt or changed.
Promotion run `48288016419` verified the original artifact/source/hash before upload;
GitHub's published asset digest independently matches the SHA256 below. The release
also contains checksum, installer-result and installer-test files. See
`evidence/phase15/public-beta-release.json`. All gameplay blockers still apply.
The private-only statements below describe the original Phase15 handoff, before
this subsequent explicit publication authorization.

## Decision

**Private installer functional acceptance: PASS on Windows. Real-game acceptance: BLOCKED.**

GTA launched: **NO**. Real server joined: **NO**. No authorized GTA/server station was
available; no runner search was repeated. No standalone GUI, simulated event fixture,
loaded DLL, or IPC counter is being substituted for gameplay.

## Exact provenance and artifact

| Item | Identity |
|---|---|
| Starting Phase14 report | `16cbd5e67f1cdb14dbb26afaf11738da0470679d` |
| Unchanged validated engine/owner binaries | `86ce88a3e793b1b53768bbf6b56fc773e25d4782` |
| Phase15 installer/runtime-script implementation **and Windows-validated source** | `eacd5d1fe7ccfb7dd3bea7921ab83eba225271dd` |
| Full final-source Windows installer run | [48278047735](https://github.com/TarikhShow/XMP/actions/runs/48278047735), job `148212904571`, **SUCCESS**, 17m45s |
| Independent artifact inspection | [48281546151](https://github.com/TarikhShow/XMP/actions/runs/48281546151), job `148225168573`, **SUCCESS** |
| Collector-only source | `11fc787` (subsequent changes are evidence collection/reporting, not installer contents) |
| Private Actions artifact | [16271494616](https://github.com/TarikhShow/XMP/actions/runs/48278047735/artifacts/16271494616), `XMP-Native-Installer-48278047735-GAMEPLAY-UNVERIFIED` |
| Installer inside artifact | `XMP-Native-eacd5d1fe7cc-Setup-GAMEPLAY-UNVERIFIED.exe` |
| Installer bytes | **164376079** |
| Installer SHA256 | `a657934db38410c0b3c062f9d2673e57951ac430db43b2ba7837dc078256f292` |
| Signature | **Unsigned**, private Beta; not a trusted production release |

Download requires repository access. Seven-day Actions retention applies; see
`evidence/phase15/private-artifact.json` for the artifact's reported expiry. No public
release, main-branch update, or public installer distribution was performed. This
sandbox cannot fetch Actions' redirected blob storage directly; a separate Windows
collector downloaded the private artifact, independently verified its executable
SHA/size and correlated all source/report identities. The installer itself is not
committed into Git.

This is deliberately **not a new engine compilation**. The latest engine source is
unchanged from the Phase14 validated build. Composition first verifies the exact
Phase14 ZIP SHA `bc2682376cf26e254ee83a7bef4dc606f935f77e0ff7dc1c86afa574b94dcf65`,
all base file hashes/sizes and inventory, and absence of engine/patch-source changes.
It preserves every executable/DLL byte, updates the maintenance/acceptance scripts,
and records `engineSourceCommit`, `packagingSourceCommit`, and the base manifest
hash separately. The installer suite above ran against this **new final package**;
Phase14 installer/runtime results were not reused as its acceptance.

## Installed product and owner actions

- Per-user native Windows x64 installer; x86 owner/bootstrap/MTA client. No Electron,
  GTA data, third-party automatic prerequisite installation, or replacement network,
  Lua, resources, chat, or server scoreboard implementation.
- **958 manifest-owned payload files**, including **66 executable/module files**,
  under `<chosen root>/versions/eacd5d1fe7cc/`. Includes `XMP.exe`,
  `Multi Theft Auto.exe`, core/client/GUI dependencies and data, tools, licenses,
  manifest, maintenance scripts, and owner guide.
- Setup has branded welcome/header/license/location/progress/completion pages;
  optional finish action opens the native owner. Version metadata is
  `0.15.0-beta+eacd5d1fe7cc`; Setup PE version is `0.15.0.0`.
- Start menu **XMP** opens the native owner directly. **Verify XMP** is read-only
  integrity/prerequisite inspection. **Repair XMP** opens the retained, identical
  Setup offline. **Real-game diagnostics**, or **Real Game Acceptance** inside XMP,
  invokes the guided owner workflow. Shortcuts have an installed working directory.
- The root retains `Setup-eacd5d1fe7cc.exe` and its checksum for offline repair,
  `Uninstall-eacd5d1fe7cc.exe`, ownership receipt, current-version pointer and
  prerequisite results. Settings in `%LOCALAPPDATA%/XMP/NativeProfile` remain
  independent of the installed version. Known engine settings/server cache migrate
  only to absent destinations; old versions and unrelated data are retained.
- Same-directory Setup repairs missing/corrupt binaries with backups. Changed
  packaged configuration/text is explicitly refused, never silently overwritten.
  Safe recovery: keep the old directory and changes, install into a new empty
  directory, or reselect the retained prior installer/version. No owner developer
  commands or manual log collection are required.
- Uninstall deletes unchanged owned payload only; modified files, user settings,
  unrelated files and repair backups survive. Shared links are removed only for
  exact matching targets/arguments, and registration only for its matching root.
  Generated metadata/reparse redirection is refused before lifecycle writes.

## Windows acceptance — final source/package

All rows below were actually exercised on `windows-2025-vs2026` unless explicitly
marked fixture/static. Machine execution is not human visual or gameplay acceptance.

| Check | Result / boundary |
|---|---|
| Exact final NSIS Setup, empty-directory install, full Verify, uninstall | PASS |
| Upgrade from actual previous Phase9 Setup | PASS; prior installer SHA pinned; settings/server-cache fixtures migrated; unrelated old files retained |
| Same-version reinstall | PASS |
| Missing core DLL/public manifest, recovery via same Setup | PASS; interrupted-copy state reconstructed with real installed files, **not a physical power-loss test** |
| Tampered public manifest rejected, restored by trusted Setup | PASS |
| Corrupt native owner detected, binary repaired, full Verify rerun | PASS |
| Changed packaged configuration | PASS explicit repair refusal, original changes retained |
| Retained previous-version selection, then current reinstall | PASS; no in-place downgrade |
| Offline Setup cache | PASS exact installer SHA; unchanged cache removed during uninstall |
| Version, registration, shortcut targets/working directory | PASS |
| Owner-modified shortcut and config during uninstall | PASS retained; unchanged owned native link/core removed |
| User/unrelated settings/file preservation | PASS; lifecycle scripts never recursively remove the install root |
| Installed native owner window, capture and confirmed normal close | PASS before/after repair; no game launched |
| Actual missing-prerequisite Start gate | PASS; `prerequisiteBlocked`, no bootstrap event |
| Installed Windows PowerShell diagnostic/Verify action | PASS integrity/architecture; gameplay checks correctly BLOCKED |
| Registry-candidate deduplication/multiple copies/explicit selection | PASS **synthetic directories**, no real GTA claim |
| Bilingual local report and numeric observation classification | PASS Windows PowerShell; classification traces are explicitly **simulated fixtures** |
| Local Python packaging fixture regression suite | PASS, 4 tests; not Windows/gameplay evidence |
| Human inspection of the Setup wizard, physical input or in-game rendering | BLOCKED/not performed |

Intermediate failures are not hidden: `48274999553` failed before compilation with a shallow checkout
(ancestry fetching and error diagnostics were added); `48275217996` exposed a missing test-output directory;
`48275387596` exposed shortcut canonical-path handling; `48276743699` exposed an
incorrect uninstall-key name in the test. Superseded runs `48276873878` and
`48277506431` were cancelled. Final run `48278047735` passed the entire suite.
Initial collector `48281423853` assumed the wrong artifact root; the successful
collector locates each expected file uniquely and verifies source/hash correlation.

## GTA selection, prerequisites and real-game boundary

Registered candidates are read from both registry views without changing shared
GTA/MTA registration. A bilingual native chooser lists registered copies and offers
Browse; **none is silently selected**, even when only one exists. Noninteractive
checks without an explicit path report selection-required. Stale/duplicate entries
are filtered. Chosen executable, model archive, audio directory, x86 architecture,
and pinned classic US/EU 1.0 signature are checked. Unsupported editions are not
converted or bypassed. The selected folder reaches the existing bootstrap through
`XMP_DIAGNOSTIC_GTA`; process-image matching and authenticated IPC must agree with
that exact folder. Physical real-install selection is still unobserved.

Actual final Windows runner observations:

- Package integrity **PASS**, owner/bootstrap/core/client x86 **PASS**.
- DirectX preflight **FAIL**: missing **`d3dx9_43.dll` and `xinput1_3.dll`**;
  invalid-architecture list empty. This is an environment blocker, **not** a claim
  that all prerequisites were installed. The normal Start action blocked correctly.
- Guidance points only to Microsoft DirectX End-User Runtimes (June 2010):
  <https://www.microsoft.com/en-us/download/details.aspx?id=8109> (or Microsoft web
  installer id 35). DirectX 12 alone does not supply these legacy x86 components.
  No loose-DLL source, silent download or automatic install is used.
- Registered GTA candidate count **0**; selection-required; no authorized folder
  supplied. No GTA architecture/version or real server result was established.
- Module SHA256 and available version resources were recorded. Some native modules
  have no PE version string; these remain **null**, not invented. Exact versions are
  identified by manifest/source/hash. Bootstrap reports `1.7.0.0`.

**Still BLOCKED:** genuine game startup/initialization/authenticated engine IPC for
this owner session; rendered native hub; physical keyboard/mouse/Escape ownership;
Persian readability and desktop/in-game language consistency as seen by an owner;
live browser/connect; resource download/cache execution; chat delivery; roster/server
scoreboard behavior; real disconnect/clean game shutdown; low-end game performance.
No machine counters or standalone CEGUI results promote those to PASS.

Owner next step is entirely installed UI: run private Setup, open **XMP → Real Game
Acceptance**, address the displayed official prerequisite guidance, confirm the
legitimate GTA folder, then follow the bilingual real-server checklist. Reports are
timestamped locally, distinguish machine observations from owner confirmations,
and exclude private chat text, server addresses and credentials. If GTA/server is
unavailable, leave the named checks BLOCKED; do not manufacture acceptance.

## Durable evidence

- `evidence/phase15/windows-final-suite.json`: exact final Setup results and native
  owner observations mirrored from the Windows job.
- `evidence/phase15/private-artifact-verification.json`: independent executable
  verification, installed prerequisite/check/module/selection/lifecycle evidence.
- `evidence/phase15/private-artifact.json`: private artifact identity and retention.

The final report commit follows the validated implementation and collector commits;
it does not alter the tested installer, scripts or executable payload.
