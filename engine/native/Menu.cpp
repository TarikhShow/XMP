// XMP's first native in-game surface; existing CEGUI/DX9 host, not Electron.
// GPL-3.0-only. Resource HUD and chat implementations remain upstream-owned.
#include "StdInc.h"
#include "Runtime.h"
#include "GameSnapshot.h"
#include "MenuText.h"
#include "SafeText.h"
#include <string>
namespace XmpNative {
namespace {
class Menu {
public:
    CGUIWindow* window=nullptr;
    CGUILabel *status=nullptr,*server=nullptr,*nick=nullptr;
    CGUIMemo* players=nullptr;
    std::string lastPlayers;
    bool rtl=false;
    unsigned offset=0,total=0;
    CGUIButton* chatButton=nullptr;
    bool close(CGUIElement*){hide();return true;}
    bool settings(CGUIElement*){hide();OpenSettings();return true;}
    bool chat(CGUIElement*) {
        if(Lifecycle().state()!=State::InGame)return true;
        hide();char command[]="chatboxsay";CCore::GetSingleton().EnableChatInput(command,0xFFFFFFFF);return true;
    }
    bool previous(CGUIElement*){offset=offset>=SnapshotPlayers?offset-SnapshotPlayers:0;refresh();return true;}
    bool next(CGUIElement*){if(offset+SnapshotPlayers<total)offset+=SnapshotPlayers;refresh();return true;}
    bool disconnect(CGUIElement*){hide();RequestDisconnect();return true;}
    void hide(){
        if(window&&window->IsVisible()){
            window->SetVisible(false);
            auto& core=CCore::GetSingleton();
            if(!core.GetLocalGUI()->IsMainMenuVisible()&&!core.GetConsole()->IsVisible())
                core.GetGUI()->SetCursorAlpha(core.GetGUI()->GetCurrentServerCursorAlpha());
        }
    }
    CGUILabel* label(float y,float height) {
        auto* p=CCore::GetSingleton().GetGUI()->CreateLabel(window,"");
        p->SetPosition(CVector2D(24,y));p->SetSize(CVector2D(412,height));
        p->SetHorizontalAlign(rtl?CGUI_ALIGN_RIGHT:CGUI_ALIGN_LEFT);p->SetTextColor(244,239,230);return p;
    }
    void create() {
        auto& core=CCore::GetSingleton();auto* gui=core.GetGUI();
        SString locale;core.GetCVars()->Get("locale",locale);rtl=locale.substr(0,2)=="fa";
        window=gui->CreateWnd(nullptr,"XMP");window->SetSize(CVector2D(460,540));
        window->SetMovable(false);window->SetSizingEnabled(false);window->SetAlwaysOnTop(true);
        window->SetCloseClickHandler(GUI_CALLBACK(&Menu::close,this));
        status=label(40,28);server=label(78,46);nick=label(130,28);players=gui->CreateMemo(window, "");players->SetPosition(CVector2D(24,168));players->SetSize(CVector2D(412,158));players->SetReadOnly(true);
        auto* settingsButton=gui->CreateButton(window,Text_settings(rtl));settingsButton->SetPosition(CVector2D(rtl?308:24,345));settingsButton->SetSize(CVector2D(125,36));settingsButton->SetClickHandler(GUI_CALLBACK(&Menu::settings,this));
        chatButton=gui->CreateButton(window,Text_chat(rtl));chatButton->SetPosition(CVector2D(166,345));chatButton->SetSize(CVector2D(125,36));chatButton->SetClickHandler(GUI_CALLBACK(&Menu::chat,this));
        auto* back=gui->CreateButton(window,Text_close(rtl));back->SetPosition(CVector2D(rtl?24:308,345));back->SetSize(CVector2D(125,36));back->SetClickHandler(GUI_CALLBACK(&Menu::close,this));
        auto* prev=gui->CreateButton(window,rtl?"<":"Previous");prev->SetPosition(CVector2D(24,395));prev->SetSize(CVector2D(125,32));prev->SetClickHandler(GUI_CALLBACK(&Menu::previous,this));
        auto* leave=gui->CreateButton(window,Text_disconnect(rtl));leave->SetPosition(CVector2D(166,395));leave->SetSize(CVector2D(125,32));leave->SetClickHandler(GUI_CALLBACK(&Menu::disconnect,this));
        auto* next=gui->CreateButton(window,rtl?">":"Next");next->SetPosition(CVector2D(308,395));next->SetSize(CVector2D(125,32));next->SetClickHandler(GUI_CALLBACK(&Menu::next,this));
        auto* hint=label(451,46);hint->SetText(Text_hint(rtl));hint->SetTextColor(201,169,106);
        window->SetVisible(false);
    }
    void refresh() {
        if(!window||!window->IsVisible())return;
        auto& core=CCore::GetSingleton();
        chatButton->SetEnabled(Lifecycle().state()==State::InGame);
        status->SetText(SString("XMP | %s",Name(Lifecycle().state())));
        server->SetText(SafeText(core.GetLastConnectedServerName()).c_str());
        GameSnapshot snapshot{};SnapshotQuery query{};query.output=&snapshot;query.offset=offset;
        auto* manager=core.GetModManager();
        bool valid=manager && manager->IsLoaded() && manager->TriggerCommand(SnapshotCommand,sizeof(SnapshotCommand)-1,&query,sizeof(query));
        if(valid){
            total=snapshot.total;
            if(offset>=total&&offset){offset=0;refresh();return;}
            nick->SetText(SafeText(snapshot.nickname).c_str());
        }else{total=0;offset=0;nick->SetText("-");}
        // Server-replicated ping and actual player nicknames. No fabricated score:
        // MTA has no universal score field; server scoreboard resources stay intact.
        std::string text=std::to_string(total)+" "+Text_players(rtl)+" | "+Text_ping(rtl);
        for(unsigned i=0;i<snapshot.count&&i<SnapshotPlayers;++i)
            text+="\n"+std::to_string(offset+i+1)+". "+SafeText(snapshot.players[i].nickname)+" | "+std::to_string(snapshot.players[i].ping)+" ms";
        if(text!=lastPlayers){const float scroll=players->GetVerticalScrollPosition();players->SetText(text.c_str());players->SetVerticalScrollPosition(scroll);lastPlayers=text;}
    }
} menu;
}
void CreateMenu(){if(!menu.window)menu.create();}
void DestroyMenu(){
    if(menu.window){menu.hide();auto* window=menu.window;menu.window=nullptr;menu.status=menu.server=menu.nick=nullptr;menu.players=nullptr;menu.lastPlayers.clear();menu.chatButton=nullptr;CCore::GetSingleton().GetGUI()->DestroyElementRecursive(window);}
}
void CloseMenu(){menu.hide();}
bool MenuVisible(){return menu.window&&menu.window->IsVisible();}
bool OpenMenu(){
    auto& core=CCore::GetSingleton();
    if(MenuVisible())return true;
    if(Lifecycle().state()!=State::InGame||!menu.window||!core.IsFocused()||core.GetConsole()->IsVisible()||core.GetGUI()->GetGUIInputEnabled()||core.GetLocalGUI()->IsMainMenuVisible()||core.IsChatInputEnabled())return false;
    const auto screen=core.GetGUI()->GetResolution();menu.window->SetPosition(CVector2D((screen.fX-460)/2,(screen.fY-540)/2));
    core.GetGUI()->SetCursorAlpha(1.0f);
    menu.window->SetVisible(true);menu.window->Activate();menu.refresh();return true;
}
bool ToggleMenu(){if(MenuVisible()){menu.hide();return true;}return OpenMenu();}
void RefreshMenu(){
    if(!MenuVisible())return;
    auto& core=CCore::GetSingleton();
    if(!core.IsFocused()||core.GetConsole()->IsVisible()||core.IsChatInputEnabled()||core.GetLocalGUI()->IsMainMenuVisible()){CloseMenu();return;}
    static unsigned long long refreshed=0;const auto now=ClockMs();
    if(now-refreshed<500)return;
    refreshed=now;menu.refresh();
}
void OpenSettings(){
    auto* local=CCore::GetSingleton().GetLocalGUI();
    if(local&&local->GetMainMenu()){local->SetMainMenuVisible(true);local->GetMainMenu()->GetSettingsWindow()->SetVisible(true);}
}
}

namespace XmpNative {
void OpenBrowser(){
    auto* local=CCore::GetSingleton().GetLocalGUI();
    if(local&&local->GetMainMenu()){
        local->SetMainMenuVisible(true);
        local->GetMainMenu()->GetServerBrowser()->SetVisible(true);
    }
}
}
