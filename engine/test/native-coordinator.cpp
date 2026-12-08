#ifdef NDEBUG
#error Native validation tests require enabled assertions; compile with /UNDEBUG or -UNDEBUG
#endif
// SIMULATED event traces. No game/network/process is running here. GPL-3.0-only.
#include "../native/Protocol.h"
#include "../native/SafeText.h"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace XmpNative;
static Coordinator ready(){Coordinator c;assert(c.observe(Event::Start)==Outcome::Applied);assert(c.observe(Event::Initialize)==Outcome::Applied);assert(c.observe(Event::EngineReady)==Outcome::Applied);return c;}
int main(){
 unsigned checks=0;
 auto test=[&](bool value){assert(value);++checks;};
 auto c=ready();test(c.state()==State::Ready);test(c.observe(Event::GameplayVerified)==Outcome::Rejected);
 test(c.observe(Event::ConnectRequested)==Outcome::Applied);test(c.observe(Event::Accepted)==Outcome::Applied);test(c.state()==State::Connected);
 auto revision=c.revision();test(c.observe(Event::Accepted)==Outcome::Duplicate);test(c.revision()==revision);
 test(c.observe(Event::ResourcesStarted)==Outcome::Applied);test(c.state()==State::LoadingResources);
 test(c.observe(Event::GameplayVerified)==Outcome::Rejected);test(c.observe(Event::ResourcesCompleted)==Outcome::Applied);test(c.state()==State::Connected);
 test(c.observe(Event::GameplayVerified)==Outcome::Applied);test(c.state()==State::InGame);
 test(c.observe(Event::ResourcesStarted)==Outcome::Applied);test(c.observe(Event::ResourcesCompleted)==Outcome::Applied);test(c.state()==State::InGame);
 test(c.observe(Event::DisconnectRequested)==Outcome::Applied);test(c.observe(Event::Accepted)==Outcome::Rejected);
 test(c.observe(Event::Disconnected)==Outcome::Applied);test(c.state()==State::Ready);
 test(c.observe(Event::ConnectRequested)==Outcome::Applied);test(c.observe(Event::Rejected)==Outcome::Applied);test(c.state()==State::Error);
 test(c.observe(Event::Disconnected)==Outcome::Applied);
 test(c.observe(Event::ShutdownRequested)==Outcome::Applied);test(c.observe(Event::ConnectRequested)==Outcome::Rejected);test(c.observe(Event::CoreStopped)==Outcome::Applied);test(c.state()==State::Stopped);
 for(auto failure:{Event::Timeout,Event::UnexpectedExit,Event::Crash,Event::EngineError}){auto f=ready();test(f.observe(failure)==Outcome::Applied);test(f.state()==State::Error);test(f.observe(failure)==Outcome::Duplicate);}
 auto early=ready();early.observe(Event::ConnectRequested);early.observe(Event::ResourcesStarted);test(early.observe(Event::Accepted)==Outcome::Applied);test(early.state()==State::LoadingResources);early.observe(Event::ResourcesCompleted);test(early.state()==State::Connected);
 // Cleanup must not erase the observed reason before a new genuine attempt.
 auto failure=ready();failure.observe(Event::ConnectRequested);failure.observe(Event::Rejected);
 test(failure.hasFailure());test(failure.failure()==Event::Rejected);failure.observe(Event::Disconnected);
 test(failure.state()==State::Ready);test(failure.hasFailure());test(failure.failure()==Event::Rejected);
 failure.observe(Event::ConnectRequested);test(!failure.hasFailure());
 failure.observe(Event::Timeout);failure.observe(Event::EngineError);test(failure.failure()==Event::Timeout);
 test(failure.observe(Event::Crash)==Outcome::Applied);test(failure.failure()==Event::Crash);
 failure.observe(Event::Disconnected);failure.observe(Event::ShutdownRequested);test(failure.observe(Event::ConnectRequested)==Outcome::Rejected);
 // Every invalid enum rejects without state mutation.
 for(unsigned i=17;i<1024;++i){auto f=ready();test(f.observe(static_cast<Event>(i))==Outcome::Rejected);test(f.state()==State::Ready);}
 {std::array<unsigned char,32> token{};Validator nickname(token);Request n{};n.id=1;n.op=Op::SetNickname;n.bytes=5;std::memcpy(n.payload,"Owner",5);test(nickname.check(n,sizeof(n))==Result::Ok);
 n.id=2;n.payload[0]=' ';test(nickname.check(n,sizeof(n))==Result::Invalid);n.payload[0]='O';n.port=1;test(nickname.check(n,sizeof(n))==Result::Invalid);n.port=0;n.bytes=23;test(nickname.check(n,sizeof(n))==Result::Invalid);}
 std::array<unsigned char,32> key{};key.fill(0xa5);Validator validator(key);Request r{};r.id=1;r.token=key;
 test(validator.check(r,sizeof(r)-1)==Result::Invalid);test(validator.check(r,sizeof(r)+1)==Result::Invalid);
 auto bad=r;bad.version=3;test(validator.check(bad,sizeof(bad))==Result::VersionMismatch);
 bad=r;bad.token[31]^=1;test(validator.check(bad,sizeof(bad))==Result::Unauthorized);
 bad=r;bad.op=static_cast<Op>(99);test(validator.check(bad,sizeof(bad))==Result::Invalid);
 bad=r;bad.bytes=254;test(validator.check(bad,sizeof(bad))==Result::Invalid);
 bad=r;bad.payload[255]=1;test(validator.check(bad,sizeof(bad))==Result::Invalid);
 test(validator.check(r,sizeof(r))==Result::Ok);test(validator.check(r,sizeof(r))==Result::Replay);
 r.id=2;r.op=Op::Connect;r.port=22003;r.bytes=11;std::memcpy(r.payload,"example.org",11);test(validator.check(r,sizeof(r))==Result::Ok);
 for(const char* host:{"a;b","a/b","a b","a:b",".ab","-ab","ab.","a\nb"}){Request m{};m.token=key;m.id=3;m.op=Op::Connect;m.port=22003;m.bytes=static_cast<unsigned short>(std::strlen(host));std::memcpy(m.payload,host,m.bytes);test(validator.check(m,sizeof(m))==Result::Invalid);}
 for(unsigned op=1;op<=8;++op){Request m{};m.token=key;m.id=10+op;m.op=static_cast<Op>(op);if(m.op==Op::Connect){m.port=1;m.bytes=1;m.payload[0]='a';}test(validator.check(m,sizeof(m))==Result::Ok);}
 unsigned char bytes[2]{};test(Hex("a50f",2,bytes));test(bytes[0]==0xa5&&bytes[1]==0x0f);test(!Hex("A50f",2,bytes));test(!Hex("a50fx",2,bytes));
 test(SafeText("[colour]name\n")==" colour name ");test(SafeText(std::string(255,'a')+"\xd8\xa8").size()==255);
 test(SafeText("\xc0\x80")=="??");test(SafeText("\xed\xa0\x80")=="???");test(SafeText("\xd8\xa8")=="\xd8\xa8");
 auto bounded=ready();for(unsigned i=0;i<20;++i){bounded.observe(Event::ConnectRequested);bounded.observe(Event::Accepted);bounded.observe(Event::GameplayVerified);bounded.observe(Event::DisconnectRequested);bounded.observe(Event::Disconnected);}
 test(bounded.observationCount()==16);std::uint64_t last=0;for(const auto& e:bounded.observations()){test(e.revision>last);last=e.revision;}test(last==bounded.revision());
 Receipt receipt{};receipt.id=42;test(ValidReceipt(receipt,42));test(!ValidReceipt(receipt,43));
 receipt.reserved=1;test(!ValidReceipt(receipt,42));receipt.reserved=0;receipt.version=99;test(!ValidReceipt(receipt,42));
 receipt.version=Version;receipt.magic=0;test(!ValidReceipt(receipt,42));
 std::cout<<"SIMULATED: "<<checks<<" coordinator/protocol assertions succeeded; no GTA or Windows IPC execution\n";
}
