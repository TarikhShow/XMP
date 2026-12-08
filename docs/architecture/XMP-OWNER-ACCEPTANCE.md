# XMP final owner acceptance — GAMEPLAY-UNVERIFIED

## Prerequisites, not game or license workarounds

Use Windows 10/11 x64, Windows PowerShell 5.1 and your own legitimate classic GTA:
San Andreas PC installation. Definitive Edition is not supported. XMP does not
supply game files, modify license checks or download replacement executables.

Setup checks optional legacy **x86** DirectX components before and after copying
XMP. Native **Start XMP** rechecks prerequisites and all owned files on every
launch. Installation can complete with prerequisites missing, but explicitly warns
and records a separate prerequisite failure; game launch is blocked. This is not
an installation-integrity failure and reinstalling XMP will not install DirectX.

Check `<installation root>\prerequisites.json`, or run **Real-game diagnostics**
for exact missing/wrong-architecture names: `d3dx9_43.dll`, `d3dcompiler_43.dll`,
`xinput1_3.dll`. Windows DirectX 12 does not replace these optional components.

1. Use Microsoft's [DirectX End-User Runtimes (June 2010)](https://www.microsoft.com/en-us/download/details.aspx?id=8109)
   for offline installation, or Microsoft's [DirectX web setup](https://www.microsoft.com/en-us/download/details.aspx?id=35).
2. Download only from Microsoft's page and Microsoft-hosted download links.
   Check the file's Windows digital-signature properties for a valid Microsoft
   signature. Do not disable signature checks, download individual DLLs, or use
   DLL sites/unofficial mirrors. Nothing is downloaded/executed automatically.
3. For June 2010, extract the official package to a temporary folder and run its
   `DXSETUP.exe`, accepting the normal Microsoft elevation/license prompts.
4. Re-run **Real-game diagnostics** (or `Test-XmpPrerequisites.ps1 -RuntimeRoot
   '<installed version folder>'`). Proceed only when prerequisites are PASS.
   Retry **Start XMP**; it rechecks rather than trusting a previous result.

The bundled upstream `dxwebsetup.exe` is not an offline DirectX installation.
Prefer the current official Microsoft page above, particularly if its signature
cannot be verified. Do not treat existence of a DLL as proof of game compatibility:
preflight checks presence and x86 PE architecture; normal engine loading is final.

## Install, repair, update, recover

- Keep the EXE/hash and source revisions from the candidate delivery. Install per
  user outside GTA and existing MTA. No admin access is required for XMP itself.
- Re-run the same EXE for reinstall/repair. Binary replacements are backed up.
  An interrupted payload copy with a valid ownership receipt resumes via repair;
  missing/tampered public manifests are recovered from the identical package.
- Modified **packaged** text/config files cause explicit repair/integrity failure,
  not silent overwriting. Review/back up your changes, restore the packaged version
  from your trusted candidate, then retry. Generated `mta/config/coreconfig.xml`
  and `servercache.xml` are not payload files and remain user-owned.
- Updates install side-by-side and copy those generated settings only if absent in
  the new version. Old versions and unrelated files remain intact. Close XMP/GTA
  normally before install/repair/update/uninstall. No process is force-killed.
- There is no in-place binary downgrade or transactional registry/shortcut rollback.
  Recovery: rerun the retained previous candidate installer to select its version;
  rerun the new candidate when ready. If an ownership receipt is itself malformed,
  preserve the whole folder and install into a new empty root rather than guessing
  ownership or deleting files. Do not manually point setup at GTA/MTA.
- Uninstall each build using Windows Apps. Only unchanged owned payload is removed;
  settings, changed files, backups, reports and directory skeletons intentionally
  remain. Removing the selected build does not auto-select an older version: rerun
  that older installer. This is intentional data preservation, not recursive cleanup.

## One final legitimate-game procedure

1. Open **Start → XMP Native → Real-game diagnostics**. It checks the manifest,
   prerequisites and registered GTA location, or asks for the GTA folder. Check the
   selected folder in the normal bootstrap if prompted. Detection checks x86 PE,
   expected models/audio, and the pinned engine's classic US/EU 1.0 byte signature.
   Unknown/other versions remain BLOCKED; no conversion/bypass is supplied.
2. Normal XMP/bootstrap launch is used. Only the selected GTA executable with the
   exact installed `core.dll` and authenticated IPC can count as observed engine
   attachment. Do not equate owner startup, callback counters or Connected state
   with working gameplay. Timeouts do not manufacture success.
3. Join a permitted compatible server; verify resource downloads and actual play.
   Exercise F10/Escape, mouse/keyboard/cursor restoration, alt-tab, settings/modal
   screens, English/Persian labels and text input. Send/receive chat and open the
   **server's own scoreboard**. Confirm actual roster/player changes, not fixtures.
4. Disconnect, wait for real ready/disconnected state, use **Stop game**, and wait
   for actual process exit. Close the owner last. Repeat to check restart. Record
   genuine failures, including rejected servers, stalled downloads, crashes and
   abnormal exits. Never bypass normal compatibility/integrity checks.
5. Reports open automatically under `%LOCALAPPDATA%\XMP\Diagnostics\<run>`.
   Share `REPORT.txt`, `report.json`, `prerequisites.json`, `events.jsonl` and genuine
   screenshots after privacy review. Numeric evidence excludes credentials, tokens,
   license data, server addresses, player names, raw game logs and environment dumps.
   Do not send full game dumps/configurations containing personal/server details.

Automatic reports never pass rendered pixels, physical input, chat delivery or the
server scoreboard solely from callbacks. Those checks remain BLOCKED pending your
actual observations. Version recognition is a compatibility hint, not ownership,
executable integrity, legal-license verification or completed engine/game acceptance.
