#ifdef NDEBUG
#error Assertions must be enabled
#endif
// Actual production Runtime.cpp + Windows PipeServer, SIMULATED MTA engine/GUI.
#include <iostream>
#include <atomic>
#include "../native/Runtime.cpp"
static DWORD engineThread=GetCurrentThreadId();
static unsigned guiCalls=0;static bool browserAvailable=true;
namespace XmpNative {
static MenuAudit fakeAudit;
const MenuAudit& MenuDiagnostics(){return fakeAudit;}
void RefreshMenu(){assert(GetCurrentThreadId()==engineThread);++guiCalls;}
void CloseMenu(){assert(GetCurrentThreadId()==engineThread);++guiCalls;}
bool OpenMenu(){assert(GetCurrentThreadId()==engineThread);++guiCalls;return true;}
bool QueueMenu(){return false;}void DestroyMenu(){++guiCalls;}
bool OpenSettings(){return browserAvailable;}bool OpenBrowser(){return browserAvailable;}
}
bool FakeConnect::Connect(const char*,unsigned short,const char*,const char*){XmpNative::Observe(XmpNative::Event::ConnectRequested);return true;}
void FakeConnect::Abort(){XmpNative::Observe(XmpNative::Event::Disconnected);}
void FakeMod::RequestUnload(){loaded=false;XmpNative::Observe(XmpNative::Event::Disconnected);}
bool FakeMod::TriggerCommand(const char*,size_t,const void*,size_t){++queries;if(emitDuringQuery)XmpNativeObserve(XmpNative::Version,static_cast<unsigned>(XmpNative::Event::Disconnected));return available;}
int main(){
 using namespace XmpNative;
 Observe(Event::Start);Observe(Event::Initialize);Observe(Event::EngineReady);
 assert(guiCalls==0);Pulse();assert(guiCalls>0);
 auto& core=CCore::GetSingleton();core.mod.loaded=true;
 Observe(Event::ConnectRequested);unsigned before=guiCalls;
 std::thread callback([]{XmpNativeObserve(Version,unsigned(Event::ResourcesStarted));XmpNativeObserve(Version,unsigned(Event::Accepted));});callback.join();
 assert(guiCalls==before&&Lifecycle().state()==State::Connecting);Pulse();assert(Lifecycle().state()==State::LoadingResources);
 XmpNativeObserve(Version,unsigned(Event::ResourcesCompleted));XmpNativeObserve(Version,unsigned(Event::GameplayVerified));Pulse();assert(Lifecycle().state()==State::InGame);
 core.mod.running=false;Request unavailable{};unavailable.op=Op::Diagnostics;auto queries=core.mod.queries;Dispatch(unavailable);assert(core.mod.queries==queries);core.mod.running=true;
 core.mod.emitDuringQuery=true;Request request{};request.op=Op::Diagnostics;
 before=guiCalls;auto response=Dispatch(request);assert(response.state==State::InGame&&Lifecycle().state()==State::InGame&&guiCalls==before);
 core.mod.emitDuringQuery=false;Pulse();assert(Lifecycle().state()==State::Ready);
 // Old queued acceptance must be drained before a later core disconnect/new attempt.
 Observe(Event::ConnectRequested);XmpNativeObserve(Version,unsigned(Event::Accepted));Observe(Event::Disconnected);Observe(Event::ConnectRequested);Pulse();assert(Lifecycle().state()==State::Connecting);
 Observe(Event::Disconnected);browserAvailable=false;request.op=Op::Browser;assert(Dispatch(request).result==Result::Unavailable);
 // Overflow is fail-closed, never a partially accepted session.
 for(unsigned i=0;i<300;++i)XmpNativeObserve(Version,unsigned(Event::Accepted));Pulse();assert(Lifecycle().state()==State::Error);
 Stop();Observe(Event::CoreStopped);before=guiCalls;XmpNativeObserve(Version,unsigned(Event::Accepted));Pulse();Stop();assert(guiCalls==before&&Lifecycle().state()==State::Stopped);
 std::cout<<"SIMULATED MTA facade: actual Runtime.cpp cross-thread inbox, frame-bound GUI, nested callbacks, reconnect ordering, unavailable actions, overflow and stop lifetime PASS; no GTA/server\n";
}
