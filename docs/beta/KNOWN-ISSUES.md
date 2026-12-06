> **تحویل جدید Windows Beta:** Installer واقعی از commit `5e631b1` ساخته شد و [اجرای 47631010766](https://github.com/TarikhShow/XMP/actions/runs/47631010766) موفق است. کامپایل native، نصب، اجرای Shell/IPC و uninstall smoke PASS شدند؛ gameplay و upgrade/rollback هنوز تأیید نشده‌اند. **[دانلود و راهنمای نصب](WINDOWS-TEST-HANDOFF.md)**. گزارش قدیمی زیر برای سابقه حفظ شده و موارد BLOCKED آن را نباید وضعیت فعلی ساخت تلقی کرد.

# Known Issues / Release Blockers

## Critical acceptance gaps

- Native bridge source hooks are NOT compiled or executed on Windows. Engine environment inheritance, cross-DLL state and handoff must be verified before treating lifecycle as game-proven.
- No Windows installer of 2.1.0-beta.1 exists. No live public-server connection of the new source has been demonstrated.
- Update installation is deliberately disabled; full rollback is not implemented. Existing check/download integration is not a completed upgrade system.
- Repair is offline, manifest-driven and per-file, not an atomic installation-wide transaction. Windows IO errors/junctions/interruptions need testing.
- Desktop NSIS recursive removal was replaced by a generated owned-file macro, preserving unknown files and engine mutable config directories. Generator tests PASS; actual NSIS compile/uninstall and interrupted migration remain unverified. Legacy installer risks still apply to legacy source.

## Conservative behavior / usability limits

- Lost bridge events can leave StateUnknown. No snapshot RPC/automatic reattachment exists. Unknown remains locked to avoid duplicate game/update actions.
- Shell normal close is blocked during an active/unknown session. Forced close preserves a guard. Windows recovery checks standard process names and asks for confirmation; it does not certify custom-named processes or kill a game.
- Switching server from Shell while an engine is active is not supported; use the engine UI or close game first.
- GTA folder picker is diagnostic only; effective GTA path and nickname/password remain engine-owned.
- Public compatibility and ping remain Unknown. Protocol metadata can be missing. Only available fields are shown; no synthetic latency is inserted.
- Some technical error codes/details and native recovery/file dialogs remain English. Core navigation/settings are bilingual. Complete localization/accessibility of all error dialogs is not certified.
- Full in-game UI redesign, sound settings, screenshots, social features, account/backend and arbitrary mod downloads were intentionally not added.

## Security / performance limits

- Bridge authenticates messages with a process-environment secret but does not resist equal-user malware or attest executable identity. Custom Windows pipe ACL behavior is not tested.
- Manifest SHA-256 is integrity relative to the trusted installed manifest, not a signed remote trust root. Both-package-and-manifest compromise is outside that guarantee.
- Native telemetry uses small overlapped writes; cancellation completion may still incur latency. Benchmark on Windows required.
- All managed files hash on launch: safe but potentially slow for a large payload. No unsafe timestamp-only optimization was introduced.
- A payload with filesystem races/junction changes during repair has not been adversarially tested on Windows. Do not claim hardened anti-malware containment.
- Low-end hardware/idle Electron CPU/GPU/RAM and gameplay impact are not measured. Source microbenchmarks and headless JS heap are not substitutes.
- Current lockfile audit reports **10 Moderate, 0 High, 0 Low, 0 Critical**. Tar and minimatch findings remediated with tested overrides; glob-chain findings remain OPEN. See DEPENDENCY-REVIEW.md and evidence/closure/audit-after.json. Do not ship before remediation/review and Windows regression.

## Unblocking

Use a controlled Windows build/QA environment with the pinned source and legitimate GTA. If GitHub is selected, first authorize uploading the new artifact-only workflow; do not dispatch the old auto-publication definition. Keep source checkpoints and test failures visible. Do not label this snapshot BETA READY or an executable Release Candidate before these gates close.
