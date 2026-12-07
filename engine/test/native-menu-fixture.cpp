#ifdef NDEBUG
#error Native validation tests require enabled assertions; compile with /UNDEBUG or -UNDEBUG
#endif
// SIMULATED CEGUI/engine callbacks. No real rendering or Windows events.
#include <cassert>
#include <iostream>
#include "../native/Menu.cpp"
namespace XmpNative {static Coordinator fixture;void RequestDisconnect(){fixture.observe(Event::DisconnectRequested);CloseMenu();}const Coordinator& Lifecycle(){return fixture;}}
int main(){
 using namespace XmpNative;auto& core=CCore::GetSingleton();
 CreateMenu();assert(CGUIElement::live==12);assert(!MenuVisible());assert(!OpenMenu());
 fixture.observe(Event::Start);fixture.observe(Event::Initialize);fixture.observe(Event::EngineReady);fixture.observe(Event::ConnectRequested);fixture.observe(Event::Accepted);fixture.observe(Event::GameplayVerified);
 core.chat=true;assert(!OpenMenu());core.chat=false;core.focused=false;assert(!OpenMenu());core.focused=true;
 core.gui.input=true;assert(!OpenMenu());core.gui.input=false;
 assert(OpenMenu());assert(MenuVisible());assert(core.gui.alpha==1.0f);assert(OpenMenu());
 auto* root=core.gui.root;assert(root->children[1]->text=="fixture-server");assert(root->children[2]->text=="fixture-local-player");assert(root->children[3]->text.find("1 players")!=std::string::npos);
 core.mod.client.names={"one","two","three","four","five","[bad]"};menu.refresh();assert(root->children[3]->text.find("6 players")!=std::string::npos);assert(root->children[3]->text.find("5. five")!=std::string::npos);assert(root->children[3]->text.find("[bad]")==std::string::npos);
 assert(root->children[3]->text.find("20 ms")!=std::string::npos);
 core.mod.client.names.assign(129,"page-player");menu.refresh();assert(menu.total==129);
 menu.next(nullptr);assert(menu.offset==128);assert(root->children[3]->text.find("129. page-player")!=std::string::npos);
 menu.previous(nullptr);assert(menu.offset==0);menu.next(nullptr);core.mod.client.names.clear();menu.refresh();assert(menu.offset==0);
 assert(ToggleMenu());assert(!MenuVisible());assert(core.gui.alpha==0.3f);assert(ToggleMenu());
 root->children[5]->callback(root->children[5]);assert(core.chat);assert(!MenuVisible());core.chat=false;
 assert(OpenMenu());root->children[4]->callback(root->children[4]);assert(!MenuVisible());assert(core.local.visible&&core.local.main.settings.visible);
 core.local.visible=false;assert(OpenMenu());core.focused=false;RefreshMenu();assert(!MenuVisible());core.focused=true;assert(OpenMenu());CloseMenu();assert(!MenuVisible());
 assert(OpenMenu());menu.disconnect(nullptr);assert(!MenuVisible());assert(fixture.state()==State::Disconnecting);
 DestroyMenu();assert(CGUIElement::live==0);DestroyMenu();assert(CGUIElement::live==0);
 CreateMenu();DestroyMenu();assert(CGUIElement::live==0);
 std::cout<<"SIMULATED: native menu open/close/focus exclusion/settings/chat/snapshot/recursive cleanup assertions succeeded\n";
}
