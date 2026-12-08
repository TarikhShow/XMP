// SIMULATED GUI/engine API fixture. Never compiled into the real client.
#pragma once
constexpr unsigned WM_KEYDOWN=0x100,WM_KEYUP=0x101,WM_CHAR=0x102,VK_ESCAPE=27,VK_TAB=9,VK_RETURN=13,VK_SPACE=32,VK_SHIFT=16;
inline short GetKeyState(unsigned){return 0;}
#include <algorithm>
#include <string>
#include <vector>
#include <functional>
#include <cstdio>
#include <utility>
#include "../../native/GameSnapshot.h"
#define _(s) (s)
struct SString:std::string {
 using std::string::string;
 SString()=default;
 SString(const char* format,const char* arg){char out[256];std::snprintf(out,sizeof(out),format,arg);assign(out);}
 operator const char*()const{return c_str();}
};
struct CVector2D{float fX,fY;CVector2D(float x,float y):fX(x),fY(y){}};
enum {CGUI_ALIGN_RIGHT,CGUI_ALIGN_LEFT,INPUT_CORE,INPUT_MOD};
class CGUIElement;
struct GUI_CALLBACK:std::function<bool(CGUIElement*)>{GUI_CALLBACK()=default;template<class C>GUI_CALLBACK(bool(C::*f)(CGUIElement*),C* c):std::function<bool(CGUIElement*)>([=](CGUIElement* e){return(c->*f)(e);}){}};
class CGUIElement {
public:
 inline static int live=0;
 CVector2D position{0,0},size{0,0};
 std::function<bool(CGUIElement*)> activate;bool visible=false,enabled=true;std::string text;int align=0;
 CGUIElement* parent=nullptr;std::vector<CGUIElement*> children;std::function<bool(CGUIElement*)> callback;
 CGUIElement(){++live;}
 virtual ~CGUIElement(){while(!children.empty())delete children.back();if(parent){auto& siblings=parent->children;siblings.erase(std::remove(siblings.begin(),siblings.end(),this),siblings.end());}--live;}
 void SetPosition(CVector2D p){position=p;}void SetSize(CVector2D s){size=s;}void SetVisible(bool v){visible=v;}bool IsVisible(){return visible;}
 void SetEnabled(bool e){enabled=e;}void SetAlwaysOnTop(bool){}bool IsEnabled(){return enabled;}void SetActivateHandler(GUI_CALLBACK f){activate=std::move(f);}void Activate(){if(activate)activate(this);}
 void SetText(const char* s){text=s;}void SetClickHandler(GUI_CALLBACK f){callback=std::move(f);}
};
class CGUILabel:public CGUIElement{public:void SetHorizontalAlign(int a){align=a;}void SetTextColor(int,int,int){}};
class CGUIMemo:public CGUIElement{public:void SetReadOnly(bool){}float GetVerticalScrollPosition(){return 0;}void SetVerticalScrollPosition(float){}};
class CGUIButton:public CGUIElement{};
class CGUIWindow:public CGUIElement{public:void SetMovable(bool){}void SetSizingEnabled(bool){}void SetCloseClickHandler(GUI_CALLBACK f){callback=std::move(f);}};
class CGUI {
public:
 int channel=INPUT_MOD;CVector2D resolution{1280,720};
 void SelectInputHandlers(int c){channel=c;}
 CGUIWindow* root=nullptr;bool input=false;float alpha=0.3f;
 void SetCursorAlpha(float a){alpha=a;}float GetCurrentServerCursorAlpha(){return 0.3f;}
 CGUIWindow* CreateWnd(CGUIElement*,const char*){root=new CGUIWindow;return root;}
 CGUILabel* CreateLabel(CGUIElement* p,const char*){auto* q=new CGUILabel;q->parent=p;p->children.push_back(q);return q;}
 CGUIMemo* CreateMemo(CGUIElement* p,const char*){auto* q=new CGUIMemo;q->parent=p;p->children.push_back(q);return q;}
 CGUIButton* CreateButton(CGUIElement* p,const char* s){auto* q=new CGUIButton;q->text=s;q->parent=p;p->children.push_back(q);return q;}
 CVector2D GetResolution(){return resolution;}bool GetGUIInputEnabled(){return input;}
 void DestroyElementRecursive(CGUIElement* p){delete p;root=nullptr;}
};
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
 CGUI gui;CLocalGUI local;CVars vars;Console console;Mod mod;bool focused=true,chat=false,modal=false;
 static CCore& GetSingleton(){static CCore core;return core;}
 CGUI* GetGUI(){return &gui;}CVars* GetCVars(){return &vars;}Mod* GetModManager(){return &mod;}bool IsModClientRunning(){return mod.IsClientRunning();}
 CLocalGUI* GetLocalGUI(){return &local;}Console* GetConsole(){return &console;}
 bool IsMessageBoxVisible(){return modal;}bool IsFocused(){return focused;}bool IsChatInputEnabled(){return chat;}
 SString GetLastConnectedServerName(){return "fixture-server";}
 void EnableChatInput(char*,unsigned long){chat=true;}
};
