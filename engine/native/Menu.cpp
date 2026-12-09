// XMP native multiplayer hub. Existing CEGUI/DX9 renderer and MTA data paths.
// GPL-3.0-only. Server HUD/chat/scoreboard resources remain upstream-owned.
#include "StdInc.h"
#include "Runtime.h"
#include "GameSnapshot.h"
#include "MenuText.h"
#include "SafeText.h"
#include "Profile.h"
#include <algorithm>
#include <string>
namespace XmpNative {
namespace {
MenuAudit audit;
// Survives only CLocalGUI skin/locale window rebuilds, not process sessions.
bool reopenAfterRebuild=false;
int hubLanguage=-1; // Session preference for XMP widgets only; never rebuild server GUI in-game.
bool handoff=false,handoffMain=false;
std::uint64_t handoffRevision=0;
bool SessionState(State s){return s==State::Connected||s==State::LoadingResources||s==State::InGame;}
bool HubState(State s){return s==State::Ready||s==State::Error||s==State::Connecting||SessionState(s);}
class Menu {
public:
    CGUIWindow* window=nullptr;
    CGUILabel *status=nullptr,*server=nullptr,*nick=nullptr,*progress=nullptr,*hint=nullptr;
    CGUIMemo* players=nullptr;
    CGUIButton *settingsButton=nullptr,*chatButton=nullptr,*back=nullptr,*prev=nullptr,*leave=nullptr,*nextButton=nullptr,*browse=nullptr,*quit=nullptr,*languageButton=nullptr;
    std::string lastPlayers;
    bool rtl=false,mainAtOpen=false,quitArmed=false,resetScroll=true;
    unsigned offset=0,total=0,keyboard=2;
    std::array<CGUIButton*,9> buttons(){return {settingsButton,chatButton,back,prev,leave,nextButton,browse,quit,languageButton};}
    bool activated(CGUIElement* element){auto items=buttons();for(unsigned i=0;i<items.size();++i)if(items[i]==dynamic_cast<CGUIButton*>(element))keyboard=i;return true;}
    void stepFocus(bool reverse){auto items=buttons();for(unsigned i=0;i<items.size();++i){keyboard=(keyboard+items.size()+(reverse?-1:1))%items.size();if(items[keyboard]->IsEnabled()){items[keyboard]->Activate();return;}}}
    void invokeFocus(){
        auto items=buttons();if(!items[keyboard]->IsEnabled())return;
        using Action=bool(Menu::*)(CGUIElement*);
        const Action actions[]={&Menu::settings,&Menu::chat,&Menu::close,&Menu::previous,&Menu::disconnect,&Menu::next,&Menu::servers,&Menu::shutdown,&Menu::language};
        (this->*actions[keyboard])(items[keyboard]);
    }
    unsigned long long confirmUntil=0,requestedUntil=0;
    float width=0,height=0,screenWidth=-1,screenHeight=-1;bool layoutRtl=false;
    bool close(CGUIElement*){hide();return true;}
    void beginHandoff(){handoff=true;handoffMain=mainAtOpen;handoffRevision=Lifecycle().revision();hide();}
    bool settings(CGUIElement*){beginHandoff();if(!OpenSettings())handoff=false;return true;}
    bool servers(CGUIElement*){beginHandoff();if(!OpenBrowser())handoff=false;return true;}
    bool language(CGUIElement*){
        hubLanguage=rtl?0:1;XmpProfile::Language(hubLanguage!=0);
        if(Lifecycle().state()==State::Ready||Lifecycle().state()==State::Error)CCore::GetSingleton().GetLocalGUI()->RequestLocaleChange(hubLanguage?"fa_IR":"en_US");
        refresh();return true;
    }
    bool chat(CGUIElement*) {
        if(Lifecycle().state()!=State::InGame||!CCore::GetSingleton().IsModClientRunning())return true;
        ++audit.chatRequests;hide();char command[]="chatboxsay";CCore::GetSingleton().EnableChatInput(command,0xFFFFFFFF);return true;
    }
    bool previous(CGUIElement*){resetScroll=true;offset=offset>=SnapshotPlayers?offset-SnapshotPlayers:0;refresh();return true;}
    bool next(CGUIElement*){if(offset+SnapshotPlayers<total){offset+=SnapshotPlayers;resetScroll=true;}refresh();return true;}
    bool disconnect(CGUIElement*){hide();RequestDisconnect();return true;}
    bool shutdown(CGUIElement*){
        if(quitArmed&&ClockMs()<confirmUntil){hide();RequestShutdown();}
        else {quitArmed=true;confirmUntil=ClockMs()+5000;refresh();}
        return true;
    }
    void hide(){
        quitArmed=false;requestedUntil=0;
        if(window&&window->IsVisible()){
            window->SetVisible(false);++audit.closes;
            auto& core=CCore::GetSingleton();auto* gui=core.GetGUI();
            // Match the upstream core/mod handler ownership; opacity alone does
            // not stop server Lua GUI handlers receiving native menu clicks.
            const bool coreInput=core.GetLocalGUI()->IsMainMenuVisible()||!core.IsModClientRunning();
            gui->SelectInputHandlers(coreInput?INPUT_CORE:INPUT_MOD);
            if(auto* multiplayer=core.GetMultiplayer())multiplayer->DisablePadHandler(core.GetLocalGUI()->IsMainMenuVisible());
            if(!coreInput)++audit.modRestores;
            if(!coreInput&&!core.GetConsole()->IsVisible())
                gui->SetCursorAlpha(gui->GetCurrentServerCursorAlpha());
        }
    }
    CGUILabel* label(){
        auto* p=CCore::GetSingleton().GetGUI()->CreateLabel(window,"");
        p->SetTextColor(244,239,230);return p;
    }
    CGUIButton* button(bool(Menu::*fn)(CGUIElement*)){
        auto* p=CCore::GetSingleton().GetGUI()->CreateButton(window,"");p->SetClickHandler(GUI_CALLBACK(fn,this));p->SetActivateHandler(GUI_CALLBACK(&Menu::activated,this));return p;
    }
    void layout(){
        auto& core=CCore::GetSingleton();const auto screen=core.GetGUI()->GetResolution();
        if(screenWidth==screen.fX&&screenHeight==screen.fY&&layoutRtl==rtl)return;
        screenWidth=screen.fX;screenHeight=screen.fY;layoutRtl=rtl;
        // All controls remain inside a 640x480 viewport; recompute after a video
        // mode/device change rather than retaining stale creation coordinates.
        width=std::max(280.0f,std::min(580.0f,screen.fX-24));height=std::max(340.0f,std::min(560.0f,screen.fY-24));
        window->SetSize(CVector2D(width,height));window->SetPosition(CVector2D(std::max(0.0f,(screen.fX-width)/2),std::max(0.0f,(screen.fY-height)/2)));
        CGUILabel* labels[]={status,server,nick,progress,hint};const float ys[]={32,58,84,110,height-30};
        for(unsigned i=0;i<5;++i){labels[i]->SetPosition(CVector2D(16,ys[i]));labels[i]->SetSize(CVector2D(width-32,i==3?32:22));labels[i]->SetHorizontalAlign(rtl?CGUI_ALIGN_RIGHT:CGUI_ALIGN_LEFT);}
        players->SetPosition(CVector2D(16,150));players->SetSize(CVector2D(width-32,height-314));
        CGUIButton* buttons[]={settingsButton,chatButton,back,prev,leave,nextButton,browse,quit,languageButton};
        const float cell=(width-48)/3;
        for(unsigned i=0;i<9;++i){unsigned column=rtl?2-i%3:i%3;buttons[i]->SetPosition(CVector2D(16+column*(cell+8),height-152+(i/3)*42));buttons[i]->SetSize(CVector2D(cell,32));}
    }
    void create(){
        auto* gui=CCore::GetSingleton().GetGUI();window=gui->CreateWnd(nullptr,"XMP");
        window->SetMovable(false);window->SetSizingEnabled(false);window->SetAlwaysOnTop(true);window->SetCloseClickHandler(GUI_CALLBACK(&Menu::close,this));
        status=label();server=label();nick=label();progress=label();
        players=gui->CreateMemo(window,"");players->SetReadOnly(true);
        settingsButton=button(&Menu::settings);chatButton=button(&Menu::chat);back=button(&Menu::close);
        prev=button(&Menu::previous);leave=button(&Menu::disconnect);nextButton=button(&Menu::next);
        browse=button(&Menu::servers);quit=button(&Menu::shutdown);languageButton=button(&Menu::language);hint=label();hint->SetTextColor(201,169,106);
        window->SetVisible(false);layout();
    }
    void refresh(){
        if(!window||!window->IsVisible())return;
        auto& core=CCore::GetSingleton();const auto state=Lifecycle().state();
        SString locale;core.GetCVars()->Get("locale",locale);rtl=hubLanguage<0?locale.substr(0,2)=="fa":hubLanguage!=0;
        layout(); // Window positions, locale and text follow the actual engine settings.
        languageButton->SetText("FA / EN");languageButton->SetEnabled(true);
        settingsButton->SetText(Text_settings(rtl));chatButton->SetText(Text_chat(rtl));back->SetText(Text_close(rtl));
        prev->SetText(Text_previous(rtl));nextButton->SetText(Text_next(rtl));leave->SetText(Text_disconnect(rtl));browse->SetText(Text_servers(rtl));
        if(quitArmed&&ClockMs()>=confirmUntil)quitArmed=false;
        quit->SetText(quitArmed?Text_confirm(rtl):Text_quit(rtl));hint->SetText(Text_navigationHint(rtl));
        chatButton->SetEnabled(state==State::InGame&&core.IsModClientRunning());browse->SetEnabled(state==State::Ready||state==State::Error);
        leave->SetEnabled(state==State::Connecting||SessionState(state));
        std::string description="XMP | ";description+=Text_state(rtl,state);
        if(Lifecycle().hasFailure()){description+=" | ";description+=Text_failure(rtl,Lifecycle().failure());}
        status->SetText(description.c_str());
        std::string destination=SessionState(state)?SafeText(core.GetLastConnectedServerName()):Text_idle(rtl);
        if(state==State::Connecting)destination=SafeText(core.GetConnectManager()->GetTargetHost())+":"+std::to_string(core.GetConnectManager()->GetTargetPort());
        server->SetText(destination.c_str());
        GameSnapshot snapshot{};SnapshotQuery query{};query.output=&snapshot;query.offset=offset;
        auto* manager=core.GetModManager();
        const bool valid=SessionState(state)&&manager&&core.IsModClientRunning()&&manager->TriggerCommand(SnapshotCommand,sizeof(SnapshotCommand)-1,&query,sizeof(query));
        if(valid){
            ++audit.rosterSnapshots;total=snapshot.total;if(offset>=total&&offset){offset=0;refresh();return;}
            nick->SetText(SafeText(snapshot.nickname).c_str());
        }else{
            total=0;offset=0;SString saved;core.GetCVars()->Get("nick",saved);
            const auto identity=std::string(Text_savednick(rtl))+": "+SafeText(saved.c_str());nick->SetText(identity.c_str());
        }
        std::string transfer;
        if(valid&&snapshot.transferring)transfer=std::string(Text_download(rtl))+": "+std::to_string(snapshot.downloaded)+" / "+std::to_string(snapshot.downloadTotal);
        progress->SetText(transfer.c_str());
        // Missing snapshots are UNKNOWN, not zero players or invented latency.
        std::string text=valid?std::to_string(total)+" "+Text_players(rtl)+" | "+Text_ping(rtl):Text_unavailable(rtl);
        for(unsigned i=0;valid&&i<snapshot.count&&i<SnapshotPlayers;++i)
            text+="\n"+std::to_string(offset+i+1)+". "+SafeText(snapshot.players[i].nickname)+" | "+std::to_string(snapshot.players[i].ping)+" ms";
        prev->SetEnabled(valid&&offset>0);nextButton->SetEnabled(valid&&offset+SnapshotPlayers<total);
        if(text!=lastPlayers){const float scroll=resetScroll?0:players->GetVerticalScrollPosition();resetScroll=false;players->SetText(text.c_str());players->SetVerticalScrollPosition(scroll);lastPlayers=text;}
    }
} menu;
bool SubWindow(){auto* main=CCore::GetSingleton().GetLocalGUI()->GetMainMenu();return main&&(main->GetServerBrowser()->IsVisible()||main->GetSettingsWindow()->IsVisible()||main->GetQuestionWindow()->IsVisible());}
}
const MenuAudit& MenuDiagnostics(){return audit;}
void CreateMenu(){if(!menu.window){menu.create();if(menu.window)++audit.created;}}
void DestroyMenu(){
    if(menu.window){
        reopenAfterRebuild=(reopenAfterRebuild||MenuVisible())&&!Lifecycle().shutdownRequested();
        menu.hide();
        // Own SDK wrappers explicitly: skin windows also contain CEGUI-only
        // children. Do not recursively walk those implementation internals.
        auto buttons=menu.buttons();
        for(auto* button:buttons){button->SetClickHandler(GUI_CALLBACK());button->SetActivateHandler(GUI_CALLBACK());}
        menu.window->SetCloseClickHandler(GUI_CALLBACK());
        for(auto* button:buttons)delete button;
        delete menu.players;
        for(auto* label:{menu.status,menu.server,menu.nick,menu.progress,menu.hint})delete label;
        delete menu.window;menu=Menu{};}
}
void CloseMenu(){menu.hide();}
bool MenuVisible(){return menu.window&&menu.window->IsVisible();}
bool HandleMenuInput(unsigned message,std::uintptr_t key,std::intptr_t flags){
    static unsigned captured=0;
    const unsigned bit=key==VK_ESCAPE?1:key==VK_TAB?2:key==VK_RETURN?4:key==VK_SPACE?8:0;
    if(!bit)return false;
    if(message==WM_KEYDOWN){
        const bool repeat=(flags&0x40000000)!=0;
        if(!repeat){captured&=~bit;if(MenuVisible())captured|=bit;}
        if(captured&bit){
            if(!repeat){
                if(key==VK_ESCAPE)CloseMenu();
                else if(key==VK_TAB)menu.stepFocus((GetKeyState(VK_SHIFT)&0x8000)!=0);
                else menu.invokeFocus();
            }
            return true;
        }
    }
    if(message==WM_CHAR&&(captured&bit))return true;
    if(message==WM_KEYUP){const bool handled=(captured&bit)!=0;captured&=~bit;return handled;}
    return false;
}
bool CanOpenMenu(){
    if(MenuVisible())return true;
    auto& core=CCore::GetSingleton();
    return HubState(Lifecycle().state())&&!Lifecycle().shutdownRequested()&&menu.window&&core.IsFocused()&&!core.GetConsole()->IsVisible()&&!core.GetGUI()->GetGUIInputEnabled()&&!core.IsChatInputEnabled()&&!core.IsMessageBoxVisible()&&!SubWindow();
}
bool OpenMenu(){
    if(MenuVisible())return true;
    if(!CanOpenMenu())return false;
    const int sharedLanguage=XmpProfile::Language();if(sharedLanguage>=0){
        hubLanguage=sharedLanguage;
        if(Lifecycle().state()==State::Ready||Lifecycle().state()==State::Error){SString locale;CCore::GetSingleton().GetCVars()->Get("locale",locale);const bool fa=locale.substr(0,2)=="fa";if(fa!=(sharedLanguage!=0))CCore::GetSingleton().GetLocalGUI()->RequestLocaleChange(sharedLanguage?"fa_IR":"en_US");}
    }
    auto& core=CCore::GetSingleton();menu.mainAtOpen=core.GetLocalGUI()->IsMainMenuVisible();
    core.GetGUI()->SelectInputHandlers(INPUT_CORE);++audit.coreClaims;core.GetGUI()->SetCursorAlpha(1.0f);
    if(auto* multiplayer=core.GetMultiplayer())multiplayer->DisablePadHandler(true);
    menu.window->SetVisible(true);++audit.opens;menu.window->Activate();menu.refresh();menu.keyboard=2;menu.back->Activate();return true;
}
bool QueueMenu(){
    auto& core=CCore::GetSingleton();
    if(!HubState(Lifecycle().state())||Lifecycle().shutdownRequested()||core.IsFocused()||core.IsMessageBoxVisible()||SubWindow()||core.IsChatInputEnabled()||core.GetConsole()->IsVisible())return false;
    // A desktop action may precede GTA's focus event. Queue only the explicit
    // action, not a claim that the menu rendered, and expire rather than steal
    // focus later after an unrelated modal or application switch.
    menu.requestedUntil=ClockMs()+5000;return true;
}
bool ToggleMenu(){if(MenuVisible()){menu.hide();return true;}return OpenMenu();}
void RefreshMenu(){
    static std::uint64_t sessionRevision=0;
    for(unsigned i=0;i<Lifecycle().observationCount();++i){
        const auto& event=Lifecycle().observations()[i];
        if(event.revision>sessionRevision&&(event.event==Event::ConnectRequested||event.event==Event::Disconnected)){
            menu.offset=menu.total=0;menu.lastPlayers.clear();menu.resetScroll=true;menu.quitArmed=false;if(event.revision>handoffRevision)handoff=false;
        }
    }
    sessionRevision=Lifecycle().revision();
    if(Lifecycle().shutdownRequested()){handoff=false;reopenAfterRebuild=false;}
    if(handoff){
        if(!HubState(Lifecycle().state()))handoff=false; // A resource-group transition is still the same session.
        else if(!SubWindow()&&CCore::GetSingleton().IsFocused()&&!CCore::GetSingleton().IsMessageBoxVisible()){
            auto& core=CCore::GetSingleton();
            if(!handoffMain)core.GetLocalGUI()->SetMainMenuVisible(false);
            if(OpenMenu())handoff=false;
        }
    }
    if(reopenAfterRebuild&&OpenMenu())reopenAfterRebuild=false;
    if(menu.requestedUntil){
        if(ClockMs()>=menu.requestedUntil||Lifecycle().shutdownRequested())menu.requestedUntil=0;
        else if(OpenMenu())menu.requestedUntil=0;
    }
    if(!MenuVisible())return;
    auto& core=CCore::GetSingleton();
    if(!core.IsFocused())++audit.focusLosses;
    if(!HubState(Lifecycle().state())||!core.IsFocused()||core.GetConsole()->IsVisible()||core.IsChatInputEnabled()||core.IsMessageBoxVisible()||SubWindow()||(!menu.mainAtOpen&&core.GetLocalGUI()->IsMainMenuVisible())){CloseMenu();return;}
    static unsigned long long refreshed=0;const auto now=ClockMs();if(now-refreshed<500)return;refreshed=now;menu.refresh();
}
bool OpenSettings(){
    CloseMenu();auto* local=CCore::GetSingleton().GetLocalGUI();
    if(local&&local->GetMainMenu()){local->SetMainMenuVisible(true);local->GetMainMenu()->GetSettingsWindow()->SetVisible(true);return true;}
    return false;
}
bool OpenBrowser(){
    CloseMenu();auto* local=CCore::GetSingleton().GetLocalGUI();
    if(local&&local->GetMainMenu()){local->SetMainMenuVisible(true);local->GetMainMenu()->GetServerBrowser()->SetVisible(true);return true;}
    return false;
}
}
