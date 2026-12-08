#ifdef NDEBUG
#error Native validation tests require enabled assertions; compile with /UNDEBUG or -UNDEBUG
#endif
// SIMULATED CEGUI/engine callbacks. No real rendering or Windows events.
#include <cassert>
#include <iostream>
#include "../native/Menu.cpp"
namespace XmpNative {static Coordinator fixture;bool stopped=false;bool RequestShutdown(){stopped=true;fixture.observe(Event::ShutdownRequested);CloseMenu();return true;}void RequestDisconnect(){fixture.observe(Event::DisconnectRequested);CloseMenu();}const Coordinator& Lifecycle(){return fixture;}}
int main(){
 using namespace XmpNative;auto& core=CCore::GetSingleton();
 CreateMenu();assert(CGUIElement::live==16);assert(!MenuVisible());assert(!OpenMenu());
 fixture.observe(Event::Start);fixture.observe(Event::Initialize);fixture.observe(Event::EngineReady);
 core.local.visible=true;assert(OpenMenu());assert(core.gui.channel==INPUT_CORE);
 assert(menu.players->text==Text_unavailable(false));assert(menu.nick->text.find("saved-player")!=std::string::npos);assert(menu.browse->enabled);assert(!menu.chatButton->enabled);
 menu.servers(nullptr);assert(!MenuVisible());assert(core.local.main.browser.visible);assert(!OpenMenu());core.local.main.browser.visible=false;
 RefreshMenu();assert(MenuVisible());assert(!handoff);
 assert(OpenMenu());core.modal=true;RefreshMenu();assert(!MenuVisible());assert(!OpenMenu());core.modal=false;
 core.local.visible=false;
 core.focused=false;assert(QueueMenu());RefreshMenu();assert(!MenuVisible());core.focused=true;RefreshMenu();assert(MenuVisible());CloseMenu();
 core.focused=false;assert(QueueMenu());CloseMenu();core.focused=true;RefreshMenu();assert(!MenuVisible());
 core.focused=false;assert(QueueMenu());menu.requestedUntil=ClockMs()-1;core.focused=true;RefreshMenu();assert(!MenuVisible());
 fixture.observe(Event::ConnectRequested);assert(OpenMenu());assert(menu.server->text=="test.invalid:22003");assert(!menu.browse->enabled);CloseMenu();
 fixture.observe(Event::Accepted);fixture.observe(Event::GameplayVerified);
 core.chat=true;assert(!OpenMenu());core.chat=false;core.focused=false;assert(!OpenMenu());core.focused=true;
 core.mod.loaded=false;assert(OpenMenu());CloseMenu();assert(core.gui.channel==INPUT_CORE);core.mod.loaded=true;core.mod.running=false;assert(OpenMenu());CloseMenu();assert(core.gui.channel==INPUT_CORE);core.mod.running=true;
 core.gui.input=true;assert(!OpenMenu());core.gui.input=false;
 assert(OpenMenu());assert(MenuVisible());assert(core.gui.alpha==1.0f);assert(core.multiplayer.disabled);assert(OpenMenu());
 assert(menu.server->text=="fixture-server");assert(menu.nick->text=="fixture-local-player");assert(menu.players->text.find("1 players")!=std::string::npos);
 core.mod.client.names={"one","two","three","four","five","[bad]"};menu.refresh();assert(menu.players->text.find("6 players")!=std::string::npos);assert(menu.players->text.find("5. five")!=std::string::npos);assert(menu.players->text.find("[bad]")==std::string::npos);
 assert(menu.players->text.find("20 ms")!=std::string::npos);
 fixture.observe(Event::ResourcesStarted);core.mod.transferring=true;core.mod.downloaded=42;core.mod.downloadTotal=100;menu.refresh();assert(menu.progress->text.find("42 / 100")!=std::string::npos);assert(!menu.chatButton->enabled);
 fixture.observe(Event::ResourcesCompleted);core.mod.transferring=false;menu.refresh();assert(menu.progress->text.empty());assert(menu.chatButton->enabled);
 core.mod.client.names.assign(129,"page-player");menu.refresh();assert(menu.total==129);assert(menu.nextButton->enabled);assert(!menu.prev->enabled);
 menu.next(nullptr);assert(menu.offset==128);assert(menu.players->text.find("129. page-player")!=std::string::npos);assert(!menu.nextButton->enabled);
 menu.previous(nullptr);assert(menu.offset==0);menu.next(nullptr);core.mod.client.names.clear();menu.refresh();assert(menu.offset==0);
 core.mod.available=false;menu.refresh();assert(menu.players->text==Text_unavailable(false));core.mod.available=true;
 core.gui.resolution={640,480};core.vars.locale="fa_IR";menu.refresh();assert(menu.rtl);assert(menu.status->align==CGUI_ALIGN_RIGHT);
 assert(menu.settingsButton->position.fX>menu.back->position.fX);
 assert(menu.window->position.fY>=0);assert(menu.window->position.fY+menu.window->size.fY<=480);
 for(auto* child:menu.window->children){assert(child->position.fX>=0&&child->position.fY>=0);assert(child->position.fX+child->size.fX<=menu.window->size.fX);assert(child->position.fY+child->size.fY<=menu.window->size.fY);}
 assert(HandleMenuEscape(WM_KEYDOWN,VK_ESCAPE,0));assert(!MenuVisible());
 for(int i=0;i<10;++i)assert(HandleMenuEscape(WM_KEYDOWN,VK_ESCAPE,0x40000000));
 assert(HandleMenuEscape(WM_CHAR,VK_ESCAPE,0));assert(HandleMenuEscape(WM_KEYUP,VK_ESCAPE,0));
 assert(!HandleMenuEscape(WM_KEYDOWN,VK_ESCAPE,0));assert(!HandleMenuEscape(WM_KEYUP,VK_ESCAPE,0));
 assert(OpenMenu());assert(ToggleMenu());assert(!MenuVisible());assert(core.gui.alpha==0.3f);assert(core.gui.channel==INPUT_MOD);assert(!core.multiplayer.disabled);assert(ToggleMenu());
 menu.chat(nullptr);assert(core.chat);assert(!MenuVisible());core.chat=false;
 assert(OpenMenu());menu.settings(nullptr);assert(!MenuVisible());assert(core.local.visible&&core.local.main.settings.visible);
 core.local.main.settings.visible=false;RefreshMenu();assert(MenuVisible());assert(!core.local.visible);assert(!handoff);
 core.local.visible=false;assert(OpenMenu());core.focused=false;RefreshMenu();assert(!MenuVisible());core.focused=true;assert(OpenMenu());CloseMenu();assert(!MenuVisible());
 assert(OpenMenu());menu.disconnect(nullptr);assert(!MenuVisible());assert(fixture.state()==State::Disconnecting);
 fixture.observe(Event::Disconnected);assert(OpenMenu());menu.shutdown(nullptr);assert(!stopped);assert(menu.quitArmed);
 CloseMenu();assert(OpenMenu());menu.shutdown(nullptr);assert(!stopped);menu.confirmUntil=ClockMs()-1;menu.refresh();assert(!menu.quitArmed);menu.shutdown(nullptr);assert(!stopped);menu.shutdown(nullptr);assert(stopped);assert(!MenuVisible());
 DestroyMenu();assert(CGUIElement::live==0);DestroyMenu();assert(CGUIElement::live==0);
 CreateMenu();DestroyMenu();assert(CGUIElement::live==0);
 std::cout<<"SIMULATED: native hub states, input channels, modal focus, live settings/RTL, 640x480 layout, roster pagination/unavailable, chat/browser/disconnect and confirmed shutdown callbacks passed\n";
}
