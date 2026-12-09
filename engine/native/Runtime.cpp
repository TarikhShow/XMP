// Compiled as part of upstream core.dll; all engine access on engine thread.
// GPL-3.0-only. Upstream licensing/notices remain unchanged.
#include "StdInc.h"
#include "Runtime.h"
#include "PipeServer.h"
#include "EventInbox.h"
#include "GameSnapshot.h"
#include "SafeText.h"
#include "Profile.h"
#include "MenuText.h"
#include <game/CSettings.h>
#include <cstdio>
#include <atomic>
namespace XmpNative {
static Coordinator coordinator;
static EventInbox gameEvents;
static bool closePending=false,stopped=false;
static std::atomic<bool> crashObserved{false};
static std::atomic<unsigned long long> chatSubmitted{0},chatEchoed{0};
void RecordChatSubmission(){++chatSubmitted;}
static PipeServer control;
static bool started=false, shutdownPending=false, cooperativeShutdown=false, homePending=false;
bool CooperativeShutdown(){return cooperativeShutdown;}
static unsigned long long shutdownAt=0;
static std::uint64_t shutdownId=0;
const Coordinator& Lifecycle(){return coordinator;}
static void ApplyEvent(Event event){
    if(coordinator.observe(event)!=Outcome::Applied)return;
    if(event==Event::EngineReady||event==Event::Disconnected)homePending=true;
    if(event==Event::ConnectRequested)homePending=false;
    if(event==Event::Disconnected||event==Event::ShutdownRequested)closePending=true;
}
void Observe(Event event){
    // Preserve mod-before-core ordering, without calling GUI or a mod snapshot
    // while Connect/TryStop/constructors are still on the stack.
    gameEvents.drain(ApplyEvent);ApplyEvent(event);
}

static Response Dispatch(const Request& request) {
    Response response{};response.id=request.id;response.result=Result::Ok;
    auto& core=CCore::GetSingleton();
    switch(request.op) {
    case Op::Status: {
        SString nick;core.GetCVars()->Get("nick",nick);
        static std::string savedNickname;if(savedNickname!=nick.c_str()){savedNickname=nick.c_str();XmpProfile::Nickname(savedNickname.c_str());}
        std::string identity=SafeText(nick.c_str());
        const auto state=coordinator.state();
        if(state==State::Connected||state==State::LoadingResources||state==State::InGame){
            GameSnapshot snapshot{};SnapshotQuery query{};query.output=&snapshot;
            auto* mod=core.GetModManager();
            if(mod&&core.IsModClientRunning()&&mod->TriggerCommand(SnapshotCommand,sizeof(SnapshotCommand)-1,&query,sizeof(query))){
                identity=SafeText(snapshot.nickname);
                if(snapshot.transferring)identity+=" | downloadBytes="+std::to_string(snapshot.downloaded)+"/"+std::to_string(snapshot.downloadTotal);
            }
            ::_snprintf_s(response.payload,sizeof(response.payload),_TRUNCATE,"nick=%s | server=%s",identity.c_str(),SafeText(core.GetLastConnectedServerName()).c_str());
        }else ::_snprintf_s(response.payload,sizeof(response.payload),_TRUNCATE,"nick=%s",identity.c_str());
        std::string detail=response.payload;
        if(state==State::Connecting)detail+=" | target="+SafeText(core.GetConnectManager()->GetTargetHost())+":"+std::to_string(core.GetConnectManager()->GetTargetPort());
        if(coordinator.hasFailure())detail+=" | "+std::string(Text_failure(false,coordinator.failure()));
        ::_snprintf_s(response.payload,sizeof(response.payload),_TRUNCATE,"%s",detail.c_str());
        response.bytes=static_cast<unsigned short>(std::strlen(response.payload));break;
    }
    case Op::Diagnostics: {
        const auto& a=MenuDiagnostics();
        GameSnapshot snapshot{};SnapshotQuery query{};query.output=&snapshot;
        auto* mod=core.GetModManager();
        bool available=mod&&core.IsModClientRunning()&&mod->TriggerCommand(SnapshotCommand,sizeof(SnapshotCommand)-1,&query,sizeof(query));
        // Numeric, privacy-preserving observations, not a simulated roster or chat delivery claim.
        ::_snprintf_s(response.payload,sizeof(response.payload),_TRUNCATE,"%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%u,%u,%u,%llu,%llu,%u,%llu,%llu",a.opens,a.closes,a.coreClaims,a.modRestores,a.focusLosses,a.chatRequests,a.rosterSnapshots,a.created,unsigned(available),snapshot.total,snapshot.count,static_cast<unsigned long long>(snapshot.downloaded),static_cast<unsigned long long>(snapshot.downloadTotal),unsigned(snapshot.transferring),chatSubmitted.load(),chatEchoed.load());
        response.bytes=static_cast<unsigned short>(std::strlen(response.payload));break;
    }
    case Op::Settings: {
        auto* game=core.GetGame();auto* settings=game?game->GetSettings():nullptr;
        if(!settings){response.result=Result::Unavailable;break;}
        SString locale;core.GetCVars()->Get("locale",locale);
        ::_snprintf_s(response.payload,sizeof(response.payload),_TRUNCATE,"videoMode=%u;radio=%u;sfx=%u;locale=%.32s",settings->GetCurrentVideoMode(),unsigned(settings->GetRadioVolume()),unsigned(settings->GetSFXVolume()),locale.c_str());
        response.bytes=static_cast<unsigned short>(std::strlen(response.payload));break;
    }
    case Op::SetNickname: {
        if(coordinator.shutdownRequested()||(coordinator.state()!=State::Ready&&coordinator.state()!=State::Error)){response.result=Result::InvalidState;break;}
        if(!core.IsValidNick(request.payload)){response.result=Result::Invalid;break;}
        CVARS_SET("nick",static_cast<const char*>(request.payload));core.SaveConfig();break;
    }
    case Op::Connect: {
        if(coordinator.shutdownRequested() || (coordinator.state()!=State::Ready&&coordinator.state()!=State::Error)){response.result=Result::InvalidState;break;}
        // No free-form console string. Nickname comes from the existing native settings.
        SString nick;core.GetCVars()->Get("nick",nick);
        const bool accepted=core.GetConnectManager()->Connect(request.payload,request.port,nick.c_str(),"");
        if(!accepted)Observe(Event::EngineError);
        response.result=accepted?Result::Queued:Result::InvalidState;break;
    }
    case Op::Disconnect:
        if(coordinator.shutdownRequested() || (coordinator.state()!=State::Connecting&&coordinator.state()!=State::Connected&&coordinator.state()!=State::LoadingResources&&coordinator.state()!=State::InGame&&coordinator.state()!=State::Error)){response.result=Result::InvalidState;break;}
        RequestDisconnect();response.result=Result::Queued;break;
    case Op::Browser:
        if(coordinator.shutdownRequested()||(coordinator.state()!=State::Ready&&coordinator.state()!=State::Error)){response.result=Result::InvalidState;break;}
        CloseMenu();response.result=OpenBrowser()?Result::Ok:Result::Unavailable;break;
    case Op::ShowSettings:
        if(coordinator.shutdownRequested()){response.result=Result::InvalidState;break;}
        CloseMenu();response.result=OpenSettings()?Result::Ok:Result::Unavailable;break;
    case Op::OpenMenu: response.result=OpenMenu()?Result::Ok:QueueMenu()?Result::Queued:Result::Unavailable;break;
    case Op::Shutdown:
        if(!RequestShutdown()){response.result=Result::InvalidState;break;}
        shutdownId=request.id;response.result=Result::Queued;break;
    default:response.result=Result::Invalid;break;
    }
    response.state=coordinator.state();response.revision=coordinator.revision();
    response.eventCount=static_cast<unsigned short>(coordinator.observationCount());
    for(unsigned i=0;i<response.eventCount;++i){const auto& e=coordinator.observations()[i];response.events[i]={e.revision,e.event,e.state};}
    return response;
}
void RequestDisconnect() {
    if(coordinator.shutdownRequested())return;
    const bool cancelling=coordinator.state()==State::Connecting;
    if(coordinator.observe(Event::DisconnectRequested)!=Outcome::Applied)return;
    CloseMenu();auto& core=CCore::GetSingleton();
    if(core.GetModManager()->IsLoaded())core.GetModManager()->RequestUnload();
    else {core.GetConnectManager()->Abort();if(cancelling)core.RemoveMessageBox(true);Observe(Event::Disconnected);}
}
bool RequestShutdown(){
    if(coordinator.observe(Event::ShutdownRequested)!=Outcome::Applied)return false;
    CloseMenu();cooperativeShutdown=true;shutdownPending=true;shutdownAt=ClockMs();shutdownId=0;homePending=false;return true;
}
void Pulse() {
    if(stopped)return;
    gameEvents.drain(ApplyEvent);
    if(closePending){closePending=false;CloseMenu();}
    if(crashObserved.exchange(false,std::memory_order_relaxed))Observe(Event::Crash);
    if(!started){
        started=true;cooperativeShutdown=control.start();
        // The server owns its copied capability now. Later resource/CEF child
        // processes must not inherit the owner's control secret from GTA.
        if(cooperativeShutdown){SetEnvironmentVariableW(L"XMP_CONTROL_TOKEN",nullptr);SetEnvironmentVariableW(L"XMP_CONTROL_SESSION",nullptr);}
    }
    control.pulse(Dispatch);
    RefreshMenu();
    if(homePending&&coordinator.state()==State::Ready&&OpenMenu())homePending=false;
    // Prefer an observed response receipt. A lost receipt has a bounded fallback;
    // this schedules a requested action, never asserts Stopped or gameplay success.
    if(shutdownPending&&(!shutdownId||control.received(shutdownId)||ClockMs()-shutdownAt>=2500)){shutdownPending=false;CCore::GetSingleton().Quit(false);}
}
void Stop(){if(stopped)return;stopped=true;control.stop();Observe(Event::ShutdownRequested);gameEvents.close();homePending=false;closePending=false;DestroyMenu();}
}
// Stable same-process event ABI. Does not expose a console or arbitrary memory payload.
// On MSVC x86 the explicit linker alias below owns this export. Combining it
// with dllexport produced duplicate name-table entries in the real PE output.
extern "C"
#if !defined(_MSC_VER) || !defined(_M_IX86)
__declspec(dllexport)
#endif
void __cdecl XmpNativeObserve(unsigned version,unsigned event) {
    if(version!=XmpNative::Version)return;
    if(event==XmpNative::ChatEchoAudit){++XmpNative::chatEchoed;return;}
    using E=XmpNative::Event;
    // Exception callback may be off-thread: never touch GUI/coordinator or wait here.
    if(static_cast<E>(event)==E::Crash){XmpNative::crashObserved.store(true,std::memory_order_relaxed);return;}
    switch(static_cast<E>(event)) {
    case E::Accepted: case E::ResourcesStarted: case E::ResourcesCompleted: case E::GameplayVerified: case E::Disconnected: case E::EngineError: case E::Timeout:
        XmpNative::gameEvents.push(static_cast<E>(event));break;
    default:break;
    }
}
#if defined(_MSC_VER) && defined(_M_IX86)
#pragma comment(linker, "/EXPORT:XmpNativeObserve=_XmpNativeObserve")
#endif
