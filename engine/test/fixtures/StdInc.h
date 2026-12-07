// SIMULATED GUI/engine API fixture. Never compiled into the real client.
#pragma once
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
enum {CGUI_ALIGN_RIGHT,CGUI_ALIGN_LEFT};
class CGUIElement;
struct GUI_CALLBACK:std::function<bool(CGUIElement*)>{template<class C>GUI_CALLBACK(bool(C::*f)(CGUIElement*),C* c):std::function<bool(CGUIElement*)>([=](CGUIElement* e){return(c->*f)(e);}){}};
class CGUIElement {
public:
 inline static int live=0;
 bool visible=false,enabled=true;std::string text;int align=0;
 std::vector<CGUIElement*> children;std::function<bool(CGUIElement*)> callback;
 CGUIElement(){++live;}
 virtual ~CGUIElement(){for(auto* p:children)delete p;--live;}
 void SetPosition(CVector2D){}void SetSize(CVector2D){}void SetVisible(bool v){visible=v;}bool IsVisible(){return visible;}
 void SetEnabled(bool e){enabled=e;}void SetAlwaysOnTop(bool){}void Activate(){}
 void SetText(const char* s){text=s;}void SetClickHandler(GUI_CALLBACK f){callback=std::move(f);}
};
class CGUILabel:public CGUIElement{public:void SetHorizontalAlign(int a){align=a;}void SetTextColor(int,int,int){}};
class CGUIMemo:public CGUIElement{public:void SetReadOnly(bool){}float GetVerticalScrollPosition(){return 0;}void SetVerticalScrollPosition(float){}};
class CGUIButton:public CGUIElement{};
class CGUIWindow:public CGUIElement{public:void SetMovable(bool){}void SetSizingEnabled(bool){}void SetCloseClickHandler(GUI_CALLBACK f){callback=std::move(f);}};
class CGUI {
public:
 CGUIWindow* root=nullptr;bool input=false;float alpha=0.3f;
 void SetCursorAlpha(float a){alpha=a;}float GetCurrentServerCursorAlpha(){return 0.3f;}
 CGUIWindow* CreateWnd(CGUIElement*,const char*){root=new CGUIWindow;return root;}
 CGUILabel* CreateLabel(CGUIElement* p,const char*){auto* q=new CGUILabel;p->children.push_back(q);return q;}
 CGUIMemo* CreateMemo(CGUIElement* p,const char*){auto* q=new CGUIMemo;p->children.push_back(q);return q;}
 CGUIButton* CreateButton(CGUIElement* p,const char* s){auto* q=new CGUIButton;q->text=s;p->children.push_back(q);return q;}
 CVector2D GetResolution(){return {1280,720};}bool GetGUIInputEnabled(){return input;}
 void DestroyElementRecursive(CGUIElement* p){delete p;root=nullptr;}
};
class CSettings {public:bool visible=false;void SetVisible(bool v){visible=v;}};
class Browser {public:void SetVisible(bool){}};
class CMainMenu {public:Browser browser;Browser* GetServerBrowser(){return &browser;}CSettings settings;CSettings* GetSettingsWindow(){return &settings;}};
class CLocalGUI {public:bool visible=false;CMainMenu main;bool IsMainMenuVisible(){return visible;}void SetMainMenuVisible(bool v){visible=v;}CMainMenu* GetMainMenu(){return &main;}};
class CVars{public:void Get(const char*,SString& out){out="en_US";}};
class Console {public:bool visible=false;bool IsVisible(){return visible;}};
class Client{public:std::vector<SString> names={"actual-fixture-player"};void GetPlayerNames(std::vector<SString>& output){output=names;}};
class Mod {public:Client client;bool IsLoaded(){return true;}Client* GetClient(){return &client;}
 bool TriggerCommand(const char*,std::size_t,const void* data,std::size_t){
  auto* q=static_cast<const XmpNative::SnapshotQuery*>(data);*q->output={};
  std::snprintf(q->output->nickname,128,"fixture-local-player");q->output->total=static_cast<unsigned>(client.names.size());
  for(unsigned i=q->offset;i<client.names.size()&&q->output->count<XmpNative::SnapshotPlayers;++i){auto& row=q->output->players[q->output->count++];std::snprintf(row.nickname,128,"%s",client.names[i].c_str());row.ping=i+20;}
  return true;}};

class CCore {
public:
 CGUI gui;CLocalGUI local;CVars vars;Console console;Mod mod;bool focused=true,chat=false;
 static CCore& GetSingleton(){static CCore core;return core;}
 CGUI* GetGUI(){return &gui;}CVars* GetCVars(){return &vars;}Mod* GetModManager(){return &mod;}
 CLocalGUI* GetLocalGUI(){return &local;}Console* GetConsole(){return &console;}
 bool IsFocused(){return focused;}bool IsChatInputEnabled(){return chat;}
 SString GetLastConnectedServerName(){return "fixture-server";}
 void EnableChatInput(char*,unsigned long){chat=true;}
};
