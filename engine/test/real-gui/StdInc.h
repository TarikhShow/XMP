// Engine services below are STUBS. GUI types and implementation are real pinned MTA.
#pragma once
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <cassert>
#include <cstring>
#include <string>
#include <list>
#include <vector>
#include <functional>
#include <SharedUtil.Defines.h>
#include <SString.h>
#include <gui/CGUI.h>
#include "../../native/GameSnapshot.h"
class CSettings {public:bool visible=false;bool IsVisible(){return visible;}void SetVisible(bool v){visible=v;}};
class Browser {public:bool visible=false;bool IsVisible(){return visible;}void SetVisible(bool v){visible=v;}};
class CMainMenu {public:Browser question;Browser* GetQuestionWindow(){return &question;}Browser browser;Browser* GetServerBrowser(){return &browser;}CSettings settings;CSettings* GetSettingsWindow(){return &settings;}};
class CLocalGUI {public:SString requestedLocale;void RequestLocaleChange(const SString& locale){requestedLocale=locale;}bool visible=false;CMainMenu main;bool IsMainMenuVisible(){return visible;}void SetMainMenuVisible(bool v){visible=v;}CMainMenu* GetMainMenu(){return &main;}};
class CVars{public:SString locale="en_US",nickname="saved-player";void Get(const char* key,SString& out){out=std::string(key)=="locale"?locale:nickname;}};
class Console {public:bool visible=false;bool IsVisible(){return visible;}};
class Client{public:std::vector<SString> names={"actual-fixture-player"};void GetPlayerNames(std::vector<SString>& output){output=names;}};
class Mod {public:bool loaded=true,available=true,transferring=false;unsigned long long downloaded=0,downloadTotal=0;Client client;bool IsLoaded(){return loaded;}bool IsClientRunning(){return loaded&&running;}bool running=true;Client* GetClient(){return &client;}
 bool TriggerCommand(const char*,std::size_t,const void* data,std::size_t){
  if(!available)return false;
  auto* q=static_cast<const XmpNative::SnapshotQuery*>(data);*q->output={};
  q->output->transferring=transferring;q->output->downloaded=downloaded;q->output->downloadTotal=downloadTotal;
  std::snprintf(q->output->nickname,128,"fixture-local-player");q->output->total=static_cast<unsigned>(client.names.size());
  for(unsigned i=q->offset;i<client.names.size()&&q->output->count<XmpNative::SnapshotPlayers;++i){auto& row=q->output->players[q->output->count++];std::snprintf(row.nickname,128,"%s",client.names[i].c_str());row.ping=i+20;}
  return true;}};

class ConnectManager {public:const char* GetTargetHost(){return "test.invalid";}unsigned GetTargetPort(){return 22003;}};
class Multiplayer {public:bool disabled=false;void DisablePadHandler(bool value){disabled=value;}};
class CCore {
public:
 ConnectManager connect;ConnectManager* GetConnectManager(){return &connect;}
 Multiplayer multiplayer;Multiplayer* GetMultiplayer(){return &multiplayer;}
 CGUI* gui=nullptr;CLocalGUI local;CVars vars;Console console;Mod mod;bool focused=true,chat=false,modal=false;
 static CCore& GetSingleton(){static CCore core;return core;}
 CGUI* GetGUI(){return gui;}CVars* GetCVars(){return &vars;}Mod* GetModManager(){return &mod;}bool IsModClientRunning(){return mod.IsClientRunning();}
 CLocalGUI* GetLocalGUI(){return &local;}Console* GetConsole(){return &console;}
 bool IsMessageBoxVisible(){return modal;}bool IsFocused(){return focused;}bool IsChatInputEnabled(){return chat;}
 SString GetLastConnectedServerName(){return "fixture-server";}
 void EnableChatInput(char*,unsigned long){chat=true;}
};
