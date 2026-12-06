#!/usr/bin/env python3
"""Route executable updates to XMP Desktop, retaining discovery metadata.

Only used by the desktop build. Do not allow upstream installers/sidegrades to
replace the bundled branded engine. Server version requirements still apply;
this does not bypass compatibility checks or enable incompatible connections.
"""
import pathlib
import sys


def patch(root):
    p = pathlib.Path(root) / 'Client/core/CVersionUpdater.cpp'
    source = p.read_text(encoding='utf-8')
    needle = 'void CVersionUpdater::RunProgram(EUpdaterProgramType strProgramName)\n{\n'
    if source.count(needle) != 1 or '// XMP Desktop owns updates' in source:
        raise RuntimeError('Pinned updater entry point changed; review patch')
    replacement = needle + '''    // XMP Desktop owns updates for the complete bundled engine.
    // Keep master metadata, news and diagnostics behavior separate.
    switch (strProgramName)
    {
        case EUpdaterProgramType::VersionCheck:
        case EUpdaterProgramType::ServerSaysRecommend:
            return;
        case EUpdaterProgramType::ManualCheck:
        case EUpdaterProgramType::ManualCheckSim:
        case EUpdaterProgramType::ServerSaysUpdate:
        case EUpdaterProgramType::ServerSaysDataFilesWrong:
        case EUpdaterProgramType::SidegradeLaunch:
            CCore::GetSingleton().ShowMessageBox("XMP Updates",
                "Close the game and check for updates in XMP Desktop. "
                "If this server requires another engine version, it may not be compatible yet.",
                MB_BUTTON_OK | MB_ICON_ERROR);
            return;
        default:
            break;
    }
'''
    p.write_text(source.replace(needle, replacement), encoding='utf-8')
    print('Desktop update ownership applied:', p)


if __name__ == '__main__':
    patch(sys.argv[1])
