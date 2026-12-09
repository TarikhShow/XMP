#!/usr/bin/env python3
"""Fail-closed XMP coordinator/control/menu adapters for the pinned engine.
Apply after branding, apply-native-client and apply-bridge. No SDK ABI changes.
"""
import pathlib
import sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
CORE_INCLUDE = ('#include "StdInc.h"', '#include "StdInc.h"\n#include "XmpNative/Runtime.h"')
GAME_INCLUDE = ('#include "StdInc.h"', '#include "StdInc.h"\n#include "XmpNative/GameEvents.h"')
PATCHES = {
 'Client/gui/CGUI_Impl.cpp': [
  ('bool CGUI_Impl::Event_MouseClick(const CEGUI::EventArgs& Args)\n{', 'bool CGUI_Impl::Event_MouseClick(const CEGUI::EventArgs& Args)\n{\n    const auto eventChannel = m_Channel; // Object callbacks may change active menus.'),
  ('if (m_MouseClickHandlers[m_Channel])', 'if (m_MouseClickHandlers[eventChannel])'),
  ('m_MouseClickHandlers[m_Channel](NewArgs);', 'm_MouseClickHandlers[eventChannel](NewArgs);')],
 'Client/loader/Utils.cpp': [(
  'ePathResult GetGamePath(SString& strOutResult, bool bFindIfMissing)\n{',
  'ePathResult GetGamePath(SString& strOutResult, bool bFindIfMissing)\n{\n    // XMP owner-selected legitimate folder for this acceptance session only.\n    // Preserve subsequent normal loader version/file checks; never rewrite shared registration.\n    wchar_t xmpGta[32768]{};\n    const DWORD xmpLength = GetEnvironmentVariableW(L"XMP_DIAGNOSTIC_GTA", xmpGta, 32768);\n    if (GetEnvironmentVariableW(L"XMP_CONTROL_SESSION", nullptr, 0) && xmpLength && xmpLength < 32768)\n    {\n        strOutResult = ToUTF8(xmpGta);\n        if (!FileExists(PathJoin(strOutResult, MTA_GTA_KNOWN_FILE_NAME))) return GAME_PATH_MISSING;\n        return GAME_PATH_OK;\n    }')],
 'Client/loader/MainFunctions.cpp': [
  ('int LaunchGame(SString strCmdLine)\n{', 'int LaunchGame(SString strCmdLine)\n{\n    const bool xmpNativeSession = GetEnvironmentVariableW(L"XMP_CONTROL_SESSION", nullptr, 0) != 0;'),
  ('            if (status == WAIT_TIMEOUT)\n            {\n                CStuckProcessDetector detector', '            if (status == WAIT_TIMEOUT && !xmpNativeSession)\n            {\n                CStuckProcessDetector detector'),
  ('while (status == WAIT_TIMEOUT && WatchDogIsSectionOpen("Q0"))', 'while (status == WAIT_TIMEOUT && !xmpNativeSession && WatchDogIsSectionOpen("Q0"))'),
  ('        if (terminateRequired)\n        {', '        if (terminateRequired && !xmpNativeSession)\n        {'),
  ('    std::vector<DWORD> processIdListBefore = GetGTAProcessList();',
   '    // XMP owner credentials must cross the direct CreateProcess boundary.\n    // ShellExecute can delegate to an existing/elevated broker and lose them.\n    const DWORD xmpCreateError = GetLastError();\n    if (GetEnvironmentVariableW(L"XMP_CONTROL_SESSION", nullptr, 0))\n    {\n        dwOutError = xmpCreateError;\n        strOutErrorContext = "XMP-CreateProcess-session-preservation";\n        return false;\n    }\n\n    std::vector<DWORD> processIdListBefore = GetGTAProcessList();'),
 ],
 'Client/core/CCore.cpp': [CORE_INCLUDE,
  ('bool CCore::IsCursorForcedVisible()', 'bool CCore::IsCursorControlsToggled() { return XmpNative::MenuVisible() || m_bCursorToggleControls; }\n\nbool CCore::IsCursorForcedVisible()'),
  ('CCore::CCore()\n{', 'CCore::CCore()\n{\n    XmpNative::Observe(XmpNative::Event::Start);'),
  ('    // Setup our hooks.', '    XmpNative::Observe(XmpNative::Event::Initialize);\n\n    // Setup our hooks.'),
  ('CCore::~CCore()\n{', 'CCore::~CCore()\n{\n    XmpNative::Stop();'),
  ('        TerminateProcess(GetCurrentProcess(), 0);', '        XmpNative::Stop();\n        // Native-owner shutdown has already unloaded the mod and stopped IPC/GUI.\n        // Use normal process detach rather than the legacy forced termination.\n        if (XmpNative::CooperativeShutdown()) ExitProcess(0);\n        TerminateProcess(GetCurrentProcess(), 0);'),
  ('    delete m_pMessageLoopHook;', '    delete m_pMessageLoopHook;\n    XmpNative::Observe(XmpNative::Event::CoreStopped);'),
  ('    m_pLocalGUI->DoPulse();', '    m_pLocalGUI->DoPulse();\n    XmpNative::Pulse();'),
  ('            m_isNetworkReady = true;', '            m_isNetworkReady = true;\n            XmpNative::Observe(XmpNative::Event::EngineReady);'),
  ('void CCore::Quit(bool bInstantly)\n{', 'void CCore::Quit(bool bInstantly)\n{\n    XmpNative::Observe(XmpNative::Event::ShutdownRequested);'),
  ('void CCore::ShowNetErrorMessageBox(const SString& strTitle, SString strMessage, SString strTroubleLink, bool bLinkRequiresErrorCode)\n{', 'void CCore::ShowNetErrorMessageBox(const SString& strTitle, SString strMessage, SString strTroubleLink, bool bLinkRequiresErrorCode)\n{\n    XmpNative::Observe(XmpNative::Event::EngineError);'),
  ('        return (m_pLocalGUI->GetMainMenu()->IsVisible());', '        return (XmpNative::MenuVisible() || m_pLocalGUI->GetMainMenu()->IsVisible());'),
  ('        return (m_pLocalGUI->IsCursorForcedVisible());', '        return (XmpNative::MenuVisible() || m_pLocalGUI->IsCursorForcedVisible());'),
  ('    m_pCommands->Add("ver", _("shows the version"), CCommandFuncs::Ver);', '    m_pCommands->Add("ver", _("shows the version"), CCommandFuncs::Ver);\n    m_pCommands->Add("xmpmenu", _("opens the XMP in-game menu"), [](const char*) { XmpNative::ToggleMenu(); }, false, false);'),
 ],
 'Client/mods/deathmatch/logic/CTransferBox.h': [(
  '    uint64_t GetDownloadTotalSize() const { return m_downloadTotalSize; }',
  '    uint64_t GetDownloadTotalSize() const { return m_downloadTotalSize; }\n    uint64_t GetDownloadedSize() const { return m_xmpDownloaded; }') ,
  ('    uint64_t    m_downloadTotalSize = 0;', '    uint64_t    m_downloadTotalSize = 0;\n    uint64_t    m_xmpDownloaded = 0;')],
 'Client/mods/deathmatch/logic/CTransferBox.cpp': [(
  'void CTransferBox::SetDownloadProgress(uint64_t downloadedSizeTotal)\n{',
  'void CTransferBox::SetDownloadProgress(uint64_t downloadedSizeTotal)\n{\n    m_xmpDownloaded = downloadedSizeTotal;'),
  ('    m_downloadTotalSize = 0;', '    m_downloadTotalSize = 0;\n    m_xmpDownloaded = 0;')],
 'Client/core/CCore.h': [(
  '    CModManagerInterface*              GetModManager();',
  '    CModManagerInterface*              GetModManager();\n    bool IsModClientRunning() const { return m_pModManager && m_pModManager->IsClientRunning(); }'),(
  'bool IsCursorControlsToggled() { return m_bCursorToggleControls; }',
  'bool IsCursorControlsToggled();'),
  ('    void        RemoveMessageBox(bool bNextFrame = false);', '    void        RemoveMessageBox(bool bNextFrame = false);\n    bool IsMessageBoxVisible() const { return m_pMessageBox != nullptr; }')],
 'Client/core/CConnectManager.h': [(
  '    bool WasQuickConnect() const noexcept { return m_quickConnect; }',
  '    const std::string& GetTargetHost() const { return m_strHost; }\n    unsigned short GetTargetPort() const { return m_usPort; }\n    bool WasQuickConnect() const noexcept { return m_quickConnect; }')],
 'Client/core/CChat.cpp': [CORE_INCLUDE,
  ('                CCommands::GetSingleton().Execute(m_strCommand.c_str(), m_strInputText.c_str());', '            {\n                if (m_strCommand == \"chatboxsay\") XmpNative::RecordChatSubmission();\n                CCommands::GetSingleton().Execute(m_strCommand.c_str(), m_strInputText.c_str());\n            }'),
 ],
 'Client/core/CConnectManager.cpp': [CORE_INCLUDE,
  ('bool CConnectManager::Abort()\n{', 'bool CConnectManager::Abort()\n{\n    const bool xmpWasConnecting = m_bIsConnecting;'),
  ('    m_bIsConnecting = true;', '    XmpNative::Observe(XmpNative::Event::ConnectRequested);\n    m_bIsConnecting = true;'),
  ('    // Success\n    return true;\n}\n\nvoid CConnectManager::DoPulse()', '    if (xmpWasConnecting) XmpNative::Observe(XmpNative::Event::Disconnected);\n    // Success\n    return true;\n}\n\nvoid CConnectManager::DoPulse()'),
  ('            // Show a message that the connection timed out and abort', '            XmpNative::Observe(XmpNative::Event::Timeout);\n            // Show a message that the connection timed out and abort'),
  ('                    GetVersionUpdater()->InitiateSidegradeLaunch(', '                    XmpNative::Observe(XmpNative::Event::Rejected);\n                    GetVersionUpdater()->InitiateSidegradeLaunch('),
  ('                    case RID_INVALID_PASSWORD:', '                    case RID_INVALID_PASSWORD:\n                        XmpNative::Observe(XmpNative::Event::Rejected);'),
  ('                    case RID_NO_FREE_INCOMING_CONNECTIONS:', '                    case RID_NO_FREE_INCOMING_CONNECTIONS:\n                        XmpNative::Observe(XmpNative::Event::Rejected);'),
 ],
 'Client/core/CModManager.h': [(
  '    bool         IsLoaded() const override { return m_library != nullptr; }',
  '    bool         IsLoaded() const override { return m_library != nullptr; }\n    bool IsClientRunning() const { return m_state == State::Idle && m_client != nullptr; }')],
 'Client/core/CModManager.cpp': [CORE_INCLUDE,
  ('    m_library = {};', '    m_library = {};\n    XmpNative::Observe(XmpNative::Event::Disconnected);'),
 ],
 'Client/core/CGUI.cpp': [CORE_INCLUDE,
  ('#include \"XmpNative/Runtime.h\"','#include \"XmpNative/Runtime.h\"\n#include \"XmpNative/Profile.h\"'),
  ('    m_QueuedLocaleChange = strLocale;','    XmpProfile::Language(strLocale.substr(0,2) == \"fa\");\n    m_QueuedLocaleChange = strLocale;'),
  ('    // Create our news headlines if we\'re already ingame', '    XmpNative::CreateMenu();\n\n    // Create our news headlines if we\'re already ingame'),
  ('void CLocalGUI::DestroyWindows()\n{', 'void CLocalGUI::DestroyWindows()\n{\n    XmpNative::DestroyMenu();'),
  ('    return (IsConsoleVisible() || IsMainMenuVisible()', '    return (XmpNative::MenuVisible() || IsConsoleVisible() || IsMainMenuVisible()'),
 ],
 'Client/core/CMessageLoopHook.cpp': [CORE_INCLUDE,
  ('                                CLocalGUI::GetSingleton().SetMainMenuVisible(!CLocalGUI::GetSingleton().IsMainMenuVisible());', '                                if (CLocalGUI::GetSingleton().IsMainMenuVisible() || !XmpNative::OpenMenu())\n                                    CLocalGUI::GetSingleton().SetMainMenuVisible(!CLocalGUI::GetSingleton().IsMainMenuVisible());'),
  ('        // Pass escape keyup to onClientKey', '        if (XmpNative::HandleMenuInput(uMsg, wParam, lParam)) return true;\n\n        // Pass escape keyup to onClientKey'),
 ],
 'Client/core/CKeyBinds.cpp': [CORE_INCLUDE,
  ('                                                    {"F12", true, "screenshot", NULL},', '                                                    {"F12", true, "screenshot", NULL},\n                                                    {"F10", true, "xmpmenu", NULL},'),
  ('                    if (bInputGoesToGUI)\n                        break;', '                    if (bInputGoesToGUI && !(XmpNative::CanOpenMenu() && static_cast<CCommandBind*>(bind.get())->command == "xmpmenu" && !static_cast<CCommandBind*>(bind.get())->wasCreatedByScript))\n                        break;'),
 ],
 'Client/mods/deathmatch/CClient.cpp': [
  ('#include <StdInc.h>', '#include <StdInc.h>\n#include "logic/XmpNative/GameSnapshot.h"\n#include "logic/XmpNative/GameEvents.h"'),
  ('        g_pClientGame->HandleException(pExceptionInformation);', '        XmpNative::GameEvent(XmpNative::Event::Crash);\n        g_pClientGame->HandleException(pExceptionInformation);'),
  ('    if (command == mtasa::CMD_ALWAYS_SHOW_TRANSFERBOX)', '''    if (command == XmpNative::SnapshotCommand)
    {
        if (!userdata || userdataSize != sizeof(XmpNative::SnapshotQuery) || !g_pClientGame) return false;
        const auto& query = *static_cast<const XmpNative::SnapshotQuery*>(userdata);
        if (query.version != 4 || query.size != sizeof(query) || !query.output) return false;
        auto* player = g_pClientGame->GetLocalPlayer();
        if (!player) return false;
        XmpNative::GameSnapshot result{};
        strncpy_s(result.nickname, sizeof(result.nickname), player->GetNick(), _TRUNCATE);
        result.transferring = g_pClientGame->GetResourceFileDownloadManager()->IsTransferringInitialFiles();
        if (result.transferring)
        {
            result.downloaded = g_pClientGame->GetTransferBox()->GetDownloadedSize();
            result.downloadTotal = g_pClientGame->GetTransferBox()->GetDownloadTotalSize();
        }
        auto* players = g_pClientGame->GetPlayerManager();
        unsigned index = 0;
        for (auto it = players->IterBegin(); it != players->IterEnd(); ++it, ++index)
        {
            ++result.total;
            if (index < query.offset || result.count == XmpNative::SnapshotPlayers) continue;
            auto& row = result.players[result.count++];
            strncpy_s(row.nickname, sizeof(row.nickname), (*it)->GetNick(), _TRUNCATE);
            row.ping = (*it)->GetPing();
        }
        *query.output = result;
        return true;
    }

    if (command == mtasa::CMD_ALWAYS_SHOW_TRANSFERBOX)'''),
 ],
 'Client/mods/deathmatch/logic/CPacketHandler.cpp': [GAME_INCLUDE,
  ('                    g_pCore->ChatEchoColor(szMessage, ucRed, ucGreen, ucBlue, bColorCoded);', '                    XmpNative::GameAudit(XmpNative::ChatEchoAudit);\n                    g_pCore->ChatEchoColor(szMessage, ucRed, ucGreen, ucBlue, bColorCoded);'),
  ('    g_pClientGame->m_Status = CClientGame::STATUS_JOINED;', '    g_pClientGame->m_Status = CClientGame::STATUS_JOINED;\n    XmpNative::GameEvent(XmpNative::Event::Accepted);'),
 ],
 'Client/mods/deathmatch/logic/CClientGame.h': [('    bool m_bTriggeredIngameAndConnected;', '    bool m_bTriggeredIngameAndConnected;\n    bool m_xmpGameplayObserved = false;')],
 'Client/mods/deathmatch/logic/CClientGame.cpp': [GAME_INCLUDE,
  ('            g_pCore->ShowNetErrorMessageBox(_("Error") + _E("CD08"),', '            XmpNative::GameEvent(XmpNative::Event::Timeout);\n            g_pCore->ShowNetErrorMessageBox(_("Error") + _E("CD08"),'),
  ('        unsigned char ucError = g_pNet->GetConnectionError();', '        if (!m_xmpGameplayObserved && m_Status == STATUS_JOINED && m_bTriggeredIngameAndConnected && m_pManager->IsGameLoaded() && g_pNet->IsConnected() && m_ServerType != SERVER_TYPE_EDITOR && !GetResourceFileDownloadManager()->IsTransferringInitialFiles())\n        {\n            XmpNative::GameEvent(XmpNative::Event::GameplayVerified);\n            m_xmpGameplayObserved = true;\n        }\n\n        unsigned char ucError = g_pNet->GetConnectionError();'),
 ],
 'Client/mods/deathmatch/logic/CResourceFileDownloadManager.cpp': [GAME_INCLUDE,
  ('    m_PendingFileDownloadList.push_back(pResourceFile);', '    if (m_PendingFileDownloadList.empty() && m_ActiveFileDownloadList.empty()) XmpNative::GameEvent(XmpNative::Event::ResourcesStarted);\n    m_PendingFileDownloadList.push_back(pResourceFile);'),
  ('        g_pClientGame->GetResourceManager()->OnDownloadGroupFinished();\n        UpdatePendingDownloads();', '        g_pClientGame->GetResourceManager()->OnDownloadGroupFinished();\n        UpdatePendingDownloads();\n        if (m_PendingFileDownloadList.empty() && m_ActiveFileDownloadList.empty() && !m_bIsTransferingFiles) XmpNative::GameEvent(XmpNative::Event::ResourcesCompleted);'),
  ('        // Throw the error and disconnect', '        XmpNative::GameEvent(XmpNative::Event::EngineError);\n        // Throw the error and disconnect'),
 ],
}
def apply(root):
 root = pathlib.Path(root)
 replacements = {}
 for name, edits in PATCHES.items():
  # Latin-1 is a reversible byte mapping: the pin contains CP1252 comments.
  source = (root/name).read_bytes().decode('latin-1').replace('\r\n','\n')
  if 'XmpNative/' in source or 'XMP-CreateProcess-session-preservation' in source:
   raise RuntimeError(f'Already patched: {name}')
  for old,new in edits:
   if source.count(old)!=1:
    raise RuntimeError(f'Pinned runtime anchor changed: {name}: {old[:90]!r} ({source.count(old)})')
   source = source.replace(old,new,1)
  replacements[name] = source
 assets = {p.name:p.read_bytes() for p in (ROOT/'engine/native').iterdir() if p.suffix in ('.h','.cpp') and p.name != 'control-client.cpp'}
 for name, source in replacements.items():
  p=root/name;p.write_bytes(source.encode('latin-1'))
 for folder in ('Client/core/XmpNative','Client/mods/deathmatch/logic/XmpNative'):
  dest=root/folder;dest.mkdir(parents=True,exist_ok=True)
  for name,data in assets.items():
   if folder.endswith('logic/XmpNative') and name not in ('GameEvents.h','Protocol.h','Coordinator.h','GameSnapshot.h'):
    continue
   (dest/name).write_bytes(data)
 print('Native runtime hooks applied:',len(replacements))
if __name__=='__main__':apply(sys.argv[1])
