# XMP Phase 5 — interactive GTA runtime validation

## Outcome: runtime gate remains BLOCKED; owner-run kit prepared

**No GTA launch, native in-game menu, real-engine IPC, real lifecycle trace or public-server session was executed in this phase.** No screenshot/game log is supplied because none was captured. Phase 4 Windows build/pipe-test results remain valid at their stated scope; they are not gameplay results.

A precise local guide, fail-closed preflight/explicit launch harness, optional verified overlay assembler and reproducible source-only test kit were created. This does not establish that a player can yet launch/use the complete native product. The kit is NOT a ready-to-play runtime distribution.

## Verified Git and artifact provenance

- Actual starting HEAD: `de78645f97137524b73a4052cdda71fd5614fbee`, clean tree on `arena/9b9dce2f-xmp`; verified before any edits.
- Validated engine source: `b24848574c9efe77a865250cfeb4d2d151c15835`.
- Pinned upstream: `1872235d9331ad74ba7f57de49e8346a55580be6`.
- `git diff b248485 -- engine/native` was empty: Phase 5 does not change engine/product code, protocol or lifecycle hooks.
- Final Phase 5 reporting commit is the enclosing commit of this report (`git log -1 --format=%H -- docs/architecture/XMP-PHASE5-GTA-RUNTIME-VALIDATION.md`), also supplied resolved in the session response. Embedding a commit's own hash inside its content is self-referential.
- No push, workflow dispatch, release, main change, force-push or history rewrite in Phase 5. No product features added.

Actual GitHub API reads reconfirmed [run 47667788619](https://github.com/TarikhShow/XMP/actions/runs/47667788619) is successful, on this branch, with exact head SHA b248485. The patched artifact metadata also binds to that source:

- [Patched artifact 15996415626](https://github.com/TarikhShow/XMP/actions/runs/47667788619/artifacts/15996415626), 6,525,611 bytes, reported non-expired at inspection.
- Original artifact archive digest: `sha256:86d3387c92003f0a2a6501353a80ef95e40f064747b962112a62d823db29dea2` (actual GitHub metadata).
- Baseline artifact 15995687251 and independent Windows IPC artifact 15995621123 also reported non-expired. Seven-day retention means availability must be rechecked later.

This phase inspected current remote metadata and the committed Phase 4 actual Windows artifact/download/rehash evidence. It did **not** newly download/re-hash binary bytes on Linux: Azure redirect hosts remain outside the sandbox allowlist. Phase 4's successful actual Windows collector [47669541511](https://github.com/TarikhShow/XMP/actions/runs/47669541511) rehashed 18 downloaded binaries and read their PE headers. The distinction is explicit: provenance inspection here is PASS; prior actual byte verification is inherited evidence, not a new Phase 5 execution.

## Missing prerequisite discovered in installation handoff

The final patched artifact contains the six primary engine binaries, control/fixture executables and logs/inventories, **not the complete composed `InstallFiles` runtime**. It lacks the full dependency/data/font/skin/CEF tree needed for a standalone test install. It is not a GTA or MTA installer. The old released Beta is not a substitute for this exact native build.

Pinned `utils/buildactions/compose_files.lua` copies data from `Shared/data/MTA San Andreas` and EXE/DLL/PAK/BIN/DAT output from `Bin` to `InstallFiles`. The authoritative inventory is the original full `runtime-binaries.json` within the artifact (not the truncated annotation excerpt retained in Phase 4 Git evidence). Even that EXE/DLL inventory does not enumerate every non-binary asset; retain the complete compose output.

**Exact packaging blocker:** no complete matching original composed tree is available in this sandbox or retained as a Phase 4 artifact. Copying six DLL/EXE files into arbitrary retail MTA or silently mixing a timestamp-different rebuild would not reproduce the validated installation. No such unsafe installation was attempted.

Resolution requires either the original complete matching tree, or a separately authorized genuine Windows build that preserves the entire clean composed runtime plus its own source/input hashes, validation summary and logs. A new build has new binary identities; generate/review a separately versioned reference kit from that genuine evidence, not edit old expected hashes to waive checks. No additional CI push/build was performed without authorization in this phase.

## Interactive-machine availability

- Current host is Linux, not an interactive Windows desktop. No accessible legitimate GTA installation is established here.
- Previously used Actions runner `windows-2025-vs2026` supplied Windows compilation and OS IPC, not a licensed interactive GTA test station.
- `gh api repos/TarikhShow/XMP/actions/runners` again returned **HTTP 403, Resource not accessible by integration**. Self-hosted inventory is UNKNOWN; this does not prove no private runner exists. No authorized interactive machine was exposed/provided to this session.
- No unattended RDP/VNC tunnel, game download, DRM/integrity workaround, credential retrieval or account/license request was attempted.

**Exact runtime blocker:** an owner-authorized interactive Windows PC with a legitimately owned supported classic GTA:SA installation, working graphics/prerequisites and complete matching composed XMP runtime must be supplied or operated by the project owner. No password, account credential, product key or private licensing data is needed in chat/evidence.

## Installation requirements / layout

Full step-by-step procedure and privacy-aware return checklist: [`../../tools/gta-validation/README.md`](../../tools/gta-validation/README.md).

- Recommended first test target: Windows 10 22H2 or Windows 11 **x64 OS**, running the **x86/PE32** engine. These are recommended targets, not tested Phase 5 compatibility claims. Interactive desktop and DX9-capable GPU/driver required; hosted/headless CI is not gameplay proof.
- Use a legitimate classic GTA:SA PC installation normally accepted by the client; initial target is already legally supported 1.0 US/EU. Pinned `CGameSA::FindGameVersion` recognizes those variants and also detects 1.1; recognition is not compatibility proof. Definitive Edition is not this engine's target. Never obtain a replacement game EXE or bypass loader/integrity rejection.
- MTA version is **custom 1.7.0/build 0** at pinned `Shared/sdk/version.h`, not an arbitrary MTA 1.6 release. XMP's historical launcher/Beta number does not identify this engine build. No separate retail install is a prerequisite if the full composed runtime is available.
- PowerShell 7 for the harness; Python 3.11+ for reproducible kit assembly. Running an already complete build needs no compiler. Rebuilding needs Phase 4's VS2026 v145/Windows SDK/DirectX/MFC prerequisites.
- Stage under a new isolated non-shared directory, separate from GTA and existing MTA/XMP. Preserve `Multi Theft Auto.exe`, `MTA/{core,cgui,game_sa,multiplayer_sa}.dll`, all matching network/CEF/pthread/etc. dependencies, `MTA/{CEF,cgui,data,locale,config}`, `mods/deathmatch/{client,lua5.1c,pcre2,...}.dll`, skins/redist and other complete compose output. Preserve server files too if the original full inventory lists them.
- Keep native control outside the runtime (`kit/engine-overlay/tools/xmp-control.exe`). Do not copy GTA files into a kit/archive. Isolated files do not guarantee isolated per-user registry state; use a dedicated test profile if needed, with normal upstream prompts and no hand-written registry edits.

## Owner test kit and safeguards

Sources: `tools/gta-validation/`:

- `expected-artifact.json`: seven exact original CI file hashes/sizes, source/run/artifact identity.
- `package_kit.py`: creates deterministic source-only kit; optional `--artifact <extracted-original-patched-artifact>` packages only seven whitelisted, hash/size/x86-PE32-verified binaries plus original inventory/summary. Never packages a GTA or arbitrary runtime tree. Refuses existing output, wrong/missing exact-source successful summary or missing inventory. Optional overlay creation is **not executed here**, because local artifact bytes are unavailable.
- `Invoke-Validation.ps1`: owner-operated preflight and explicitly opt-in launch, **not run on Windows in Phase 5**. It checks non-overlapping paths, seven reference hashes, all entries of the full runtime inventory, representative data directories and actual game-file presence. Presence does not prove licensing/compatibility. It refuses overwriting evidence and requires explicit authorization before launching.
- The harness creates fresh capability values only in parent/child process memory, verifies the chosen game PID hosts the exact isolated core.dll, and exposes only fixed status/settings/menu/disconnect/shutdown operations. No environment dump/transcript, shell/filesystem commands or arbitrary console execution. Parent environment is restored in finally; an unclosed child retains inherited capability until normal exit. No force-kill.
- Successful real status may be marked PASS only at actual-engine IPC scope. GUI/rendering/focus/gameplay/lifecycle results remain BLOCKED until genuine owner observations; starting a bootstrap or mapping core.dll is never auto-marked game initialization PASS.
- Logs include UTC, request ID, exit code and genuine native CLI output; event histories must be sampled frequently because the ring holds 16 events. Queue/receipt is not gameplay success. Shutdown process observation is distinct from final in-process event availability.
- Screen capture is deliberate/manual using normal Windows tools. No synthetic imagery, automatic desktop capture or invented logs. Reviewed log excerpts and annotated screenshots accompany a human checklist. The kit never blindly copies game logs/config/crash dumps/registry, which may contain private data.

The guide specifies exact commands, artifact extraction/staging, legitimate installation checks, focus-sensitive menu testing, input/Escape/F10/rebinding, live nick/server/player comparison, existing public-server acceptance/rejection/resources/gameplay/chat/disconnect and clean shutdown. Menu is intentionally unavailable outside InGame/when unfocused or conflicting GUI is active; a shell-focused IPC menu request can be Unavailable. Take genuine in-game observations, not terminal-only inference.

## Validation performed in Phase 5

- **PASS (metadata scope):** actual Git HEAD/clean tree and source equality inspection; current GitHub run/artifact identity/availability/digest reads.
- **PASS (packaging scope only):** source-only kit generated, opened and inspected; payload checksums verified; no EXE/DLL/GTA or user secrets included. ZIP hash recorded below.
- **SIMULATED:** four Python packaging tests covering deterministic output/payload hashes, reference agreement with Phase 4 inventory, wrong-source/missing artifact rejection without output, synthetic PE/hash/tamper rejection. Optional seven-binary assembly against actual artifact bytes is BLOCKED, not tested.
- **SIMULATED syntax-only:** tree-sitter PowerShell grammar parsed the harness; not PowerShell execution or Windows semantics.
- **PASS (existing local suite only):** 42/42 launcher tests; any engine fixtures remain SIMULATED and provide no new GTA evidence.
- **BLOCKED:** all actual interactive/runtime tasks. No runtime failure was reproduced and no product/runtime fix is claimed.

Build local kit without network/game files:

```sh
python tools/gta-validation/package_kit.py --output <new-output-kit.zip>
python -m unittest discover -s tools/gta-validation -p 'test_*.py'
```

## Result table

| Requirement | Classification | Evidence / blocker |
|---|---|---|
| Exact validated source/artifact association | PASS (metadata + inherited Phase 4 verification) | Current GitHub metadata, expected hashes, prior actual Windows rehash |
| Installation layout/prerequisite guide | PASS (documentation scope) | Owner guide derived from actual pinned compose/source |
| Source-only diagnostic kit | PASS (packaging scope) | Generated ZIP and payload manifest; NOT engine distribution |
| Seven-binary optional overlay assembly | BLOCKED locally | Actual artifact bytes unavailable through sandbox Azure redirect |
| Complete runnable runtime test package | BLOCKED | Full matching composed tree was not retained in original artifact |
| Authorized interactive Windows/GTA machine | BLOCKED | None accessible/provided; inventory API denied, inventory unknown |
| Actual launch/native initialization | BLOCKED | No authorized game session |
| IPC with running engine | BLOCKED | Phase 4 real pipe APIs used a simulated engine handler only |
| Coordinator lifecycle in real game | BLOCKED | No actual engine trace; enum/source mapping is not runtime evidence |
| In-game menu render/open/close | BLOCKED | No rendered frame or screenshot |
| Keyboard/mouse/Escape/focus | BLOCKED | No interactive observation |
| Correct server/nickname/player data | BLOCKED | No live session; last-connected server label is not liveness proof |
| Public MTA server/resources/gameplay/chat | BLOCKED | No legitimate game/server session |
| Clean actual disconnect/shutdown | BLOCKED | No running game; Windows fixture shutdown is not GTA shutdown |
| Fully independent user-ready native client | NOT IMPLEMENTED as a validated capability | Existing ownership/runtime gaps remain; no product gate approved |

## Returning genuine results

Owner runs preflight first, then explicitly `-Launch` with a **new** evidence directory, follows the guide and returns reviewed `session.json`, `ipc.jsonl`, manifest/inventory, actual observations/timestamps and selected genuine screenshots. OS/GPU/DPI/game compatibility result is useful; no credentials, license keys, GTA binaries, complete registry/config or crash dump is requested. Preserve originals locally and disclose redactions. If a prerequisite or loader rejects the install, return the actual local error and retain that attempt; do not bypass checks. A narrow fix can then be reviewed/rebuilt/retested against real evidence.

Machine-readable records and executed local outputs: [`evidence/phase5/`](evidence/phase5/infrastructure.json). There are deliberately no fabricated game logs or screenshots in this directory.

## Exact reference binary hashes (Phase 4 outputs, x86 PE32)

| Path in overlay | Bytes | SHA-256 |
|---|---:|---|
| `mta/core.dll` | 3187200 | `43858555f0a12ac97b3b63f36229503433402a72f745b4295a0436de78d7ca3b` |
| `mods/deathmatch/client.dll` | 4958720 | `eb7ccff929002165ce17a364ac27a2786ac6f4b72067b12af59974f8608b60c5` |
| `mta/cgui.dll` | 2275840 | `339647e6c27007aa0ae2ab642d86c51d7b70dec4eb5daf0cfe8ba03331fa6077` |
| `mta/game_sa.dll` | 1158144 | `d3bada4ab217c9b671462d9fb00508ceb88e8a37814dc6fdaaffd3547741985f` |
| `mta/multiplayer_sa.dll` | 476672 | `614221ee8ddc1c6af27539a22112991d6f68247f5637f864371807819fea0ec1` |
| `Multi Theft Auto.exe` | 603648 | `f759144017019119817b46dc5a6f4636c0da6bcdbedfe8f8ffd0ce7bf8b40504` |
| `tools/xmp-control.exe` | 133120 | `90842d8b7072c097280bcb54e715c46f3d21d9e266305f8403ea9364d259c13c` |

## Generated owner handoff

File: `artifacts/phase5/XMP-b248485-owner-validation-KIT-v1-NO-ENGINE-NO-GTA.zip` (25,534 bytes).

SHA-256: `0e310f14b7bc03ab1e2d60af48dd9510e9f5c546c566dbba727dbff8eac95e14`.

This generated ZIP is kept outside Git under the existing ignored artifacts convention; its small payload is reproducible from committed sources. It contains only guide/harness/assembler/reference manifest/GPL license/package-status files, **no engine, GTA or user data**. The exact payload hashes are in [`evidence/phase5/package.json`](evidence/phase5/package.json). The report/kit sources are committed on the existing branch; nothing is pushed in Phase 5.
