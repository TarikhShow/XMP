#!/usr/bin/env python3
"""Fail-closed XMP telemetry hooks for the pinned upstream tree. No gameplay changes."""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PATCHES = {
    'Client/core/CCore.cpp': [
        ('#include "StdInc.h"', '#include "StdInc.h"\n#include "XmpBridge.h"'),
        ('CCore::~CCore()\n{', 'CCore::~CCore()\n{\n    XmpBridge::Emit("exiting");'),
        ('void CCore::DoPreFramePulse()\n{', 'void CCore::DoPreFramePulse()\n{\n    XmpBridge::Pulse();'),
        ('            m_isNetworkReady = true;', '            m_isNetworkReady = true;\n            XmpBridge::Emit("engineReady");'),
        ('    m_pLocalGUI->GetMainMenu()->SetIsIngame(bConnected);', '    XmpBridge::Emit(bConnected ? "loading" : "disconnected");\n    m_pLocalGUI->GetMainMenu()->SetIsIngame(bConnected);'),
        ('void CCore::ShowNetErrorMessageBox(const SString& strTitle, SString strMessage, SString strTroubleLink, bool bLinkRequiresErrorCode)\n{', 'void CCore::ShowNetErrorMessageBox(const SString& strTitle, SString strMessage, SString strTroubleLink, bool bLinkRequiresErrorCode)\n{\n    XmpBridge::Emit("connectionFailed", "network-error");'),
        ('void CCore::Quit(bool bInstantly)\n{', 'void CCore::Quit(bool bInstantly)\n{\n    XmpBridge::Emit("exiting");'),
    ],
    'Client/core/CConnectManager.cpp': [
        ('bool CConnectManager::Abort()\n{', 'bool CConnectManager::Abort()\n{\n    if (m_bIsConnecting) XmpBridge::Emit("disconnected");'),
        ('                    GetVersionUpdater()->InitiateSidegradeLaunch(', '                    XmpBridge::Emit("connectionFailed", "incompatible-version");\n                    GetVersionUpdater()->InitiateSidegradeLaunch('),
        ('#include "StdInc.h"', '#include "StdInc.h"\n#include "XmpBridge.h"'),
        ('    m_bNotifyServerBrowser = bNotifyServerBrowser;', '    XmpBridge::Emit("connecting", "none", szHost, usPort);\n    m_bNotifyServerBrowser = bNotifyServerBrowser;'),
        ('                    case RID_NO_FREE_INCOMING_CONNECTIONS:', '                    case RID_NO_FREE_INCOMING_CONNECTIONS:\n                        XmpBridge::Emit("connectionFailed", "server-full");'),
        ('                    case RID_INVALID_PASSWORD:', '                    case RID_INVALID_PASSWORD:\n                        XmpBridge::Emit("connectionFailed", "invalid-password");'),
    ],
    'Client/mods/deathmatch/logic/CClientGame.cpp': [
        ('#include "StdInc.h"', '#include "StdInc.h"\n#define XMP_BRIDGE_SOURCE "game"\n#include "XmpBridge.h"'),
        ('            Event_OnIngameAndConnected();', '            if (m_ServerType != SERVER_TYPE_EDITOR && g_pNet->IsConnected()) XmpBridge::Emit("connected");\n            Event_OnIngameAndConnected();'),
        ('CClientGame::~CClientGame()\n{', 'CClientGame::~CClientGame()\n{\n    XmpBridge::Emit("disconnected");'),
        ('            g_pCore->GetGame()->Initialize();', '            g_pCore->GetGame()->Initialize();\n            XmpBridge::Emit("gameInitialized");'),
    ],
    'Client/mods/deathmatch/logic/CResourceFileDownloadManager.cpp': [
        ('#include "StdInc.h"', '#include "StdInc.h"\n#define XMP_BRIDGE_SOURCE "game"\n#include "XmpBridge.h"'),
        ('    m_PendingFileDownloadList.push_back(pResourceFile);', '    if (m_PendingFileDownloadList.empty() && m_ActiveFileDownloadList.empty()) XmpBridge::Emit("resourceLoading");\n    m_PendingFileDownloadList.push_back(pResourceFile);'),
    ],
}

def apply(root):
    root = pathlib.Path(root)
    replacements = {}
    # Validate every anchor before changing any source file.
    for name, edits in PATCHES.items():
        source = (root / name).read_text(encoding='utf-8')
        if 'XmpBridge::' in source:
            raise RuntimeError(f'Already patched: {name}')
        for old, new in edits:
            if source.count(old) != 1:
                raise RuntimeError(f'Pinned source changed: {name}: {old[:80]!r}')
            source = source.replace(old, new, 1)
        if name == 'Client/core/CConnectManager.cpp':
            start = source.index('bool CConnectManager::Connect(')
            end = source.index('bool CConnectManager::Reconnect(')
            block = source[start:end]
            if block.count('return false;') != 5:
                raise RuntimeError('Pinned Connect rejection paths changed')
            block = block.replace('return false;', '{ XmpBridge::Emit("connectionFailed", "connect-rejected"); return false; }')
            source = source[:start] + block + source[end:]
        replacements[name] = source
    for name, source in replacements.items():
        p = root / name
        p.write_text(source, encoding='utf-8')
        (p.parent / 'XmpBridge.h').write_bytes((ROOT / 'engine/XmpBridge.h').read_bytes())
        print('Bridge hooks applied:', name)

if __name__ == '__main__':
    apply(sys.argv[1])
