> **تحویل جدید Windows Beta:** Installer واقعی از commit `5e631b1` ساخته شد و [اجرای 47631010766](https://github.com/TarikhShow/XMP/actions/runs/47631010766) موفق است. کامپایل native، نصب، اجرای Shell/IPC و uninstall smoke PASS شدند؛ gameplay و upgrade/rollback هنوز تأیید نشده‌اند. **[دانلود و راهنمای نصب](WINDOWS-TEST-HANDOFF.md)**. گزارش قدیمی زیر برای سابقه حفظ شده و موارد BLOCKED آن را نباید وضعیت فعلی ساخت تلقی کرد.

# Installation, Update, Repair and Recovery

## Build path

Existing electron-builder/NSIS toolchain is retained. Package version is `2.1.0-beta.1`. Services, UI assets, engine payload, GPL license and generated engine manifest are included by configuration. Installer path selection remains enabled; license/sidebar branding is configured and automatic first launch after setup is disabled.

The desktop Workflow is now **manual artifact-only**, `contents: read`, with no release/push/tag command. It applies branding, desktop-engine update policy and telemetry hooks, builds the pinned engine, composes files, creates manifest, runs Node tests and packages with `--publish never`. It uploads artifacts only. This definition exists locally; GitHub still has the older definition until an authorized upload.

Legacy workflow/installer were not silently removed or treated as the v2 installer. Do not invoke legacy publishing for this candidate. No workflow was dispatched.

## Build result

`npm run dist --prefix launcher` was attempted. `check-build.cjs` returned exit 2/BLOCKED before packager:

- Windows/MSVC runner required.
- `upstream/InstallFiles/Multi Theft Auto.exe` absent.
- `upstream/InstallFiles/mta/core.dll` absent.
- `dist/engine-manifest.json` absent.

No installer for this source version exists. The old v2.0.0 executable is not a test or artifact of the current code.

## Manifest and launch safety

`engine-manifest.py` inventories composed immutable distribution files (SHA-256 and size), excludes mutable config/logs/resources/cache/screenshots, records upstream SHA and bridge version. The app checks critical entry names/bridge version and verifies managed file hashes before execution.

The manifest is trusted within the installed app boundary. If an attacker can replace both app/manifest and engine, these hashes are not independent authenticity. Commercial signing/signed remote manifest and supply-chain review are not complete.

## Verified offline repair

UI asks for a complete known-good engine folder from the same build. Installation service:

1. Parses bounded manifest with safe relative paths and SHA-256.
2. Rejects traversal, ADS, Windows reserved filenames, duplicate case-insensitive paths and managed symlinks.
3. Hashes every repair source candidate before changing any target.
4. Writes a temporary sibling copy, hashes it, backs up old bytes into userData/repair-backups/UUID, and renames the verified copy.
5. Does not delete unknown files or operate on an arbitrary GTA directory.

Linux filesystem tests cover actual damaged/missing files, invalid source, backup preservation and symlink escape. Power failure, Windows antivirus locks, junction behavior and crash between backup/promotion remain untested. Files can be repaired individually before a later IO failure; this is **not an all-files transaction** and not full rollback.

## Update

GitHub remains the actual library provider. Beta/Stable selection controls channel/prerelease policy. Downloads are opt-in, version downgrade disabled, progress includes library bytes/total/rate. The updater library's integrity mechanism is retained, but no two-release Windows E2E checksum/upgrade test was performed.

Game/unknown session and maintenance block check/download actions where unsafe; launch is blocked while update is downloading/ready. **Install is intentionally not exposed** while Windows recovery tests are open. A clear explanation appears instead of an inert install button. Full rollback, a generalized pause/resume manager and arbitrary content downloads are not implemented.

## Uninstall and prereqs

The default recursive NSIS removal was found unsafe for unknown installation files. A build-time afterPack ownership inventory now generates customRemoveFiles: Delete only packaged managed filenames, preserve engine mutable config/cache/log/resource directories, then RMDir nonrecursively. Missing inventory fails compilation. Unit generator tests passed, but NSIS compilation/runtime and protocol-association behavior remain NOT certified. See WINDOWS-VALIDATION.md. Standard wizard progress is not a verified prerequisite/repair product flow.

Windows VM acceptance is mandatory: architecture/OS support, disk capacity (including staging), limited user/UAC, clean install, v1/v2 migration, locked files, cancel/interruption, repair and uninstall with user-data retention. Do not advertise these as PASS based on a build alone.

## Recovery distinction

Session recovery only queries standard Windows process names and releases a conservative stale lock with user confirmation. It does not terminate GTA, recover an installation or restore a previous app version. Keep these meanings separate in support and release notes.
