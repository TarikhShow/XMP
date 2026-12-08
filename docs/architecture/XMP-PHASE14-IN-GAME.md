# Phase14 — native in-game hub and multiplayer transitions

## Revisions and boundaries

- Branch: `arena/9b9dce2f-xmp`, unchanged.
- Starting report: `565de5f43c5dc5a26e0d098c4fa2b7a618c5454f`.
- Starting validated executable source: `72d26d2f6721e9c30db6ca5dd6716988a7e2331e`.
- Implementation starts at `db056df`; final implementation/validation source: `86ce88a3e793b1b53768bbf6b56fc773e25d4782` (full build results below).
- Pinned MTA: `1872235d9331ad74ba7f57de49e8346a55580be6`.
- No GTA launched, real server joined, runner search, main change, force push, release or installer publication. Accepted installer suites were not repeated.

## Actual production changes

### Input and keyboard operation

`engine/native/Menu.cpp` now uses the same `CMultiplayer::DisablePadHandler` path as MTA's native main menu while the XMP hub owns input. Closing/focus loss restores the pad gate according to the remaining native main-menu ownership, alongside the existing core/mod handler and cursor restoration. This is a real engine call, not a counter or a second input system.

The core window-message hook calls `HandleMenuInput`. Escape, Tab, Enter and Space are matched across down/character/up messages. Autorepeat cannot reopen a closed hub, leak the closing keystroke into gameplay, repeatedly activate a button, or confirm quit by holding Enter. Tab/Shift+Tab traverse enabled native buttons; Enter/Space activate the selected action. Opening initializes native widget focus to Close. Real MTA widget activation callbacks can supply the secondary `CGUIElement_Impl` base pointer; the hub uses an RTTI cross-cast rather than comparing that address with the primary button interface pointer.

Existing F10 binding and the upstream Escape-open path remain in place. MTA's existing `IsMenuVisible`/cursor-control gates continue to suppress gameplay binds while the overlay is visible. No global script key handlers are replaced.

### Browser/settings handoff and native dialogs

Opening the existing MTA browser or settings records the hub origin. When that subwindow closes, the next core-frame refresh returns to the hub and restores the previous native-main-menu visibility. A new connect/disconnect or shutdown cancels the old handoff. Resource-group transitions within the same session do not discard it. Native question windows (password/nickname/restart prompts) block automatic return, so the hub cannot hide or cover them.

Discovery, server-list queries, password prompts, Connect, rejection codes, resource download/error dialogs and nickname validation remain owned by existing MTA components. No fabricated listing, ping, progress, player data or alternative networking was added. Native Settings remains the real nickname/settings path, not a parallel editor.

### Bilingual live hub and GUI ownership

The actual **FA / EN** button changes XMP hub captions and mirrored positions immediately, including during gameplay. This is a session-only preference for XMP's own widgets; it does not rebuild or translate a server's Lua GUI. Native Settings still controls the global engine locale and preserves MTA's disconnected-only locale-rebuild restriction. The pinned CEGUI bidi/shaping/font path renders the text; XMP does not manually reverse Persian or Latin strings.

Core skin/locale rebuilds preserve the hub-open intent and restore it at the subsequent frame rather than recreating it inside a click callback. Destruction clears owned button/activation/close callbacks, deletes XMP-owned SDK widgets explicitly, then deletes the root. It does not traverse private skin/CEGUI child windows. Existing core CreateWindows/DestroyWindows and render-loop integration remain the owner of creation/render lifetime.

### Session data and native multiplayer behavior

New connect/disconnect observations reset the roster page, total, cached text, scroll intent, quit confirmation and obsolete handoff even while the hub is hidden. Page changes start at the top rather than carrying another page's scroll position. Session-invalid states display unavailable player data and clear transfer text; snapshots still come from the running real mod. Chat is enabled only for InGame plus a running client and opens the existing MTA chat input. The receive path and server resources are untouched.

The hub roster is **not** a server scoreboard. Closing the hub restores normal server-owned bindings/resources. No scoreboard replacement, Lua resource, invented chat transport, Electron feature, new background poller or diagnostic counter was introduced.

## Exact engine paths

Production source changed:

- `engine/native/Menu.cpp`: actual CEGUI controls, handoff, bilingual layout, pad/focus/keyboard ownership, teardown, roster reset and chat availability.
- `engine/native/Runtime.h`: native input-handler declaration.
- `scripts/apply-native-runtime.py` applies the handler to pinned `Client/core/CMessageLoopHook.cpp`, before the upstream Escape-keyup/repeat handling, and copies the production menu/header into `Client/core/XmpNative/`.

Existing pinned paths used, not replaced:

- `Client/core/CGUI.cpp`: CreateWindows / DoPulse queued locale work / DestroyWindows; native question, browser and settings ownership.
- `Client/core/CCore.cpp`: mod pre-frame then local GUI pulse then XMP frame pulse (existing integration).
- `Client/core/DXHook/CDirect3DEvents9.cpp`, `Client/gui/CGUI_Impl.cpp`, CEGUI D3D9 renderer: actual draw/bidi pipeline.
- `Client/core/CMainMenu.cpp`, `ServerBrowser/CServerBrowser.cpp`, `CConnectManager.cpp`, `CSettings.cpp`: real discovery, connect/rejection, prompts and settings/nickname actions.
- Existing `Client/mods/deathmatch` packet/resource/chat/player/server-script paths remain unchanged in this phase.

## Stronger execution evidence and fixture boundaries

The new `engine/test/native-real-gui.cpp` compiles production `Menu.cpp` against the **actual pinned GUI SDK**, dynamically loads the **actual cgui.dll**, initializes its CEGUI/fonts/skin and drives a real Windows D3D9 HAL device. Mouse clicks go through `CGUI::ProcessMouseInput` and actual CEGUI callback dispatch. The test checks actual widget captions/alignment/bounds, widget-font extents, non-background render-target pixels, live hub language changes, native-wrapper destruction/recreation, focus/navigation/repeat handling and UI state across rejection/resource-failure/cancellation/reconnect scenarios.

**Isolated stubs:** `engine/test/real-gui/StdInc.h` replaces CCore, browser/settings/question service objects, multiplayer pad gate, connection target, chat entry, CVars and mod/player snapshots. Lifecycle transitions are driven through the production Coordinator; no real CConnectManager networking, packet handling, server, Lua scoreboard or GTA is executed by this harness. Keyboard assertions invoke the production message handler with synthetic Windows messages; they do not execute physical input through GTA's WndProc. Pad enable/disable assertions observe the stub engine service; the actual CMultiplayer call is compiled into the full engine but not exercised in GTA. The install-root registry fixture redirects only that test process to a volatile HKCU hive and preserves the real Windows font map. It never rewrites an installed MTA registration.

The test uses the pinned static CRT/language mode and reproduces core GUI Cleanup around window rebuilds. It runs in a private copy of the composed runtime so test executables, screenshots, logs and settings cannot enter the candidate package. Official Microsoft.DXSDK.D3DX 9.29.952.8 supplies a signature-checked D3DX dependency only through the test process PATH; it is not installed or bundled by this test. The harness has a 60-second bound; any forced stop is exclusively of this standalone test executable, never GTA.

The independent job reuses Phase13's exact renderer DLL (renderer code is unchanged); the patched-engine job also tests its **newly built** cgui.dll. Both remain **NOT GTA**. A standalone bitmap is evidence of standalone CEGUI output, not correct GTA composition, physical input, Persian readability or gameplay.

### Failed evidence retained rather than relabeled

- Actual SDK compilation caught the new locale-string construction ambiguity and missing harness SDK prerequisites; corrected before final validation.
- A missing D3DX dependency blocked DLL loading. The official signed Microsoft dependency resolved that test prerequisite.
- Standalone initialization required the normal core-created log directory and an absolute install-root fixture; these are harness setup, not gameplay fixes.
- An actual CEGUI memo appends a terminal newline, unlike the old facade. Exact content assertions now normalize only that native terminal CR/LF. The failure was localized to the harness assertion with a native source-line stack; it was **not** proof of a product heap corruption or a successful test. The old simplified GUI fixture could not establish this behavior.

Retained records are under `evidence/phase14/`. Earlier fixture PASS results are not substituted for final actual-GUI execution.

## Final Windows results

Source `86ce88a3e793b1b53768bbf6b56fc773e25d4782`, run [48182157613](https://github.com/TarikhShow/XMP/actions/runs/48182157613):

- Independent **actual CEGUI** check `147887715738`: **PASS**, including HAL draw and non-background pixel readback, SDK click dispatch, native widgets/font bounds, live hub bilingual switching, wrapper rebuild, question-window protection, keyboard/repeat/focus and stub-driven lifecycle/resource failure/retry UI assertions. Evidence: `evidence/phase14/windows-actual-gui.json`; standalone bitmap is in the run's `XMP-actual-CEGUI-...-STUB-ENGINE-NOT-GTA` artifact.
- Full pinned-source baseline check `147887715887`: **PASS**, x86 engine build. Baseline does not execute XMP UI tests.
- Full patched-engine check `147887715877`: **PASS**, x86 complete engine compose, PE/export verification, newly built cgui.dll harness (`realGUI: PASS`), affected native/Windows regressions. Full record: `evidence/phase14/windows-full-build.json`. Detailed actual-GUI logs/bitmap for the newly built DLL are retained in the patched artifact (bounded check annotations do not mirror every nested log).
- Independent check `147887715561`: **PASS** real Windows controls/APIs, separate-process IPC with simulated engine handler, production Runtime.cpp with simulated MTA facade, and Windows PowerShell acceptance failure/classification tests. These are supplemental affected regression results, not the primary UI evidence and not actual GTA IPC. `evidence/phase14/windows-focused.json`.
- Complete runtime verification: **PASS**, collector [48185352510](https://github.com/TarikhShow/XMP/actions/runs/48185352510), check `147898817502`; all 956 payload files, exact source, ZIP digest, safe paths and no included GTA. `evidence/phase14/composed-artifact-verification.json`.
- Local strict Menu.cpp fixture and pinned patch-composition tests: PASS, explicitly SIMULATED/static and supplemental, not the main GUI evidence.

## Owner acceptance and remaining blockers

The existing one-action legitimate-game acceptance workflow remains the entry. Its bilingual owner form now separately asks about mixed text/rendering, Escape, keyboard/mouse, browser/settings return, peer-confirmed chat/reply, real roster, server-owned scoreboard, resource cancellation/retry, disconnect-to-hub and fresh launch. Every answer defaults to Not exercised and remains OWNER-REPORTED, separate from machine checks; no chat text or player names are collected. No developer command sequence or manual log collection is required.

**GTA actually launched: NO. Real MTA server joined: NO.** Supported legitimate GTA and an authorized real-server session are unavailable here. Actual GTA bootstrap/composition, physical mouse/keyboard/pad behavior, server discovery results/acceptance/rejections, real resource failure/retry, gameplay, chat round-trip, real players, server scoreboard, in-game Persian readability, disconnect/reconnect and fresh game-process restart remain **BLOCKED** until exercised there. Full compilation, a standalone rendered bitmap and stub-driven lifecycle tests cannot certify those criteria. No GTA or low-end-game performance result is claimed.


## Candidate artifact — GAMEPLAY-UNVERIFIED

[Complete runtime artifact](https://github.com/TarikhShow/XMP/actions/runs/48182157613/artifacts/16226624873)
(retained by Actions for seven days, not a public release or installer).

- ZIP: `XMP-Native-86ce88a3e793-UNVALIDATED-GAMEPLAY.zip`.
- Bytes: `225810745`.
- SHA-256: `bc2682376cf26e254ee83a7bef4dc606f935f77e0ff7dc1c86afa574b94dcf65`.
- Complete inventory: 56 x86 / 5 x64 / 5 arm64 binaries and 890 data files. Inventory
  is not execution validation of all architectures; GTA-facing engine/GUI tests
  are x86 on a hosted Windows x64 environment.
- [Independent standalone CEGUI evidence/bitmap artifact](https://github.com/TarikhShow/XMP/actions/runs/48182157613/artifacts/16227111823): **STUB ENGINE, NOT GTA**.
- [Patched engine and newly built CEGUI evidence](https://github.com/TarikhShow/XMP/actions/runs/48182157613/artifacts/16226759424): includes the corresponding native GUI result/bitmap, not GTA evidence.

No confirmed failing assertion remains in the exercised standalone GUI path. This
is not a claim that unexercised multiplayer paths are defect-free. Concrete known
constraints remain: no legitimate GTA/authorized server here; pinned custom MTA
1.7 may be server-rejected; global engine locale rebuild is offline-only by MTA
design; scoreboard semantics depend on the real server resource. Peer delivery,
real resource/network interruptions, physical input and game render coexistence
cannot be established by the standalone harness. Installer integration of this
new candidate was deliberately not accepted or published.

Commits after the validated source contain this report, owner guide and retained
evidence only; executable source is bound to the exact source above.
