#!/usr/bin/env python3
"""Install the first desktop-independent XMP native diagnostics surface.

Exact pinned-source anchors; validate before mutation. Compatible with apply-bridge.py.
Does not change network packets, Lua, resources, settings or server-owned UI.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
NAME = 'Client/core/CCore.cpp'
MARKER = '// XMP native diagnostics command'
EDITS = [
    ('#include "StdInc.h"', '#include "StdInc.h"\n#include "XmpNativeStatus.h"'),
    ('    m_pCommands->Add("ver", _("shows the version"), CCommandFuncs::Ver);', '''    m_pCommands->Add("ver", _("shows the version"), CCommandFuncs::Ver);
    // XMP native diagnostics command: read live engine facts, not desktop telemetry.
    // No scripted binds; no server address, nickname, serial, password or token.
    m_pCommands->Add("xmpstatus", _("shows native XMP subsystem status"), [](const char*) {
        auto& core = CCore::GetSingleton();
        auto* network = core.GetNetwork();
        auto* mod = core.GetModManager();
        const XmpNative::Status status{core.IsNetworkReady(), mod && mod->IsLoaded(), network && network->IsConnected()};
        XmpNative::Describe(status, [&core](const char* line) { core.GetConsole()->Print(line); core.GetConsole()->Print("\\n"); });
    }, false, false);'''),
]


def apply(root):
    root = pathlib.Path(root)
    target = root / NAME
    source = target.read_text(encoding='utf-8')
    if MARKER in source:
        raise RuntimeError('Native client already patched')
    for old, new in EDITS:
        if source.count(old) != 1:
            raise RuntimeError(f'Pinned native client anchor changed: {old[:70]}')
        source = source.replace(old, new, 1)
    header = (ROOT / 'engine/XmpNativeStatus.h').read_bytes()
    target.write_text(source, encoding='utf-8')
    (target.parent / 'XmpNativeStatus.h').write_bytes(header)
    print('XMP native diagnostics applied:', target)


if __name__ == '__main__':
    apply(sys.argv[1])
