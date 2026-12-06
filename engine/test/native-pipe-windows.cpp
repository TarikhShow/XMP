// Windows IPC integration with a SIMULATED engine handler. NOT game evidence.
// GPL-3.0-only.
#include "../native/PipeServer.h"
#include "../native/ControlClient.h"
#include <bcrypt.h>
#include <cassert>
#include <future>
#include <iostream>
using namespace XmpNative;
int main(){
 unsigned char random[48]{};assert(BCryptGenRandom(nullptr,random,sizeof(random),BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0);
 char session[33]{},secret[65]{};const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<16;++i){session[2*i]=digits[random[i]>>4];session[2*i+1]=digits[random[i]&15];}
 for(unsigned i=0;i<32;++i){secret[2*i]=digits[random[16+i]>>4];secret[2*i+1]=digits[random[16+i]&15];}
 assert(SetEnvironmentVariableA("XMP_CONTROL_SESSION",session));assert(SetEnvironmentVariableA("XMP_CONTROL_TOKEN",secret));
 PipeServer server;assert(server.start());Coordinator coordinator;coordinator.observe(Event::Start);coordinator.observe(Event::Initialize);coordinator.observe(Event::EngineReady);
 unsigned handled=0;auto handler=[&](const Request& req){++handled;Response r{};r.id=req.id;r.result=Result::Ok;r.state=coordinator.state();return r;};
 auto exchange=[&](Request request){
  auto pending=std::async(std::launch::async,[request](){Response response{};return Exchange(GetCurrentProcessId(),request,response);});
  auto limit=ClockMs()+6000;
  while(pending.wait_for(std::chrono::milliseconds(1))!=std::future_status::ready&&ClockMs()<limit){server.pulse(handler);}
  assert(ClockMs()<limit);return pending.get();
 };
 // Give worker one chance to create its endpoint; only a test waits/retries.
 std::wstring endpoint=L"\\\\.\\pipe\\xmp-control-";for(char c:std::string(session))endpoint+=static_cast<wchar_t>(c);
 auto limit=ClockMs()+2000;while(!WaitNamedPipeW(endpoint.c_str(),20)&&ClockMs()<limit)Sleep(1);
 Request r{};r.id=1;assert(exchange(r)==Result::Ok);assert(handled==1);
 assert(exchange(r)==Result::Replay);assert(handled==1);
 r.id=2;r.version=99;assert(exchange(r)==Result::VersionMismatch);assert(handled==1);
 r.version=Version;r.op=static_cast<Op>(99);assert(exchange(r)==Result::Invalid);assert(handled==1);
 r.op=Op::Status;
 r.payload[255]='x';assert(exchange(r)==Result::Invalid);assert(handled==1);r.payload[255]=0;
 // Windows message boundaries reject both short and oversized frames without dispatch.
 auto raw=[&](DWORD bytes){
  auto deadline=ClockMs()+2000;
  while(!WaitNamedPipeW(endpoint.c_str(),20)&&ClockMs()<deadline)Sleep(10);
  HANDLE pipe=CreateFileW(endpoint.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);assert(pipe!=INVALID_HANDLE_VALUE);
  unsigned char frame[sizeof(Request)+1]{};bool timedOut=false;
  assert(ClientTransfer(pipe,frame,bytes,true,2000,timedOut));CloseHandle(pipe);
  Sleep(20);server.pulse(handler);assert(handled==1);
 };
 raw(10);raw(sizeof(Request)+1);
 // Caller process identity must match the actual native server PID.
 Response response{};assert(Exchange(GetCurrentProcessId()+1,r,response)==Result::Unauthorized);
 // Valid-length but incorrect secret must not dispatch.
 char wrong[65];std::memset(wrong,'0',64);wrong[64]=0;SetEnvironmentVariableA("XMP_CONTROL_TOKEN",wrong);
 assert(exchange(r)==Result::Unauthorized);assert(handled==1);SetEnvironmentVariableA("XMP_CONTROL_TOKEN",secret);
 // No engine pulse -> timeout, and expired mailbox work must not execute later.
 assert(Exchange(GetCurrentProcessId(),r,response,4000)==Result::Timeout);server.pulse(handler);assert(handled==1);
 r.id=3;assert(exchange(r)==Result::Ok);assert(handled==2);
 server.stop();r.id=4;assert(Exchange(GetCurrentProcessId(),r,response,50)==Result::PeerLost);
 SetEnvironmentVariableA("XMP_CONTROL_TOKEN",nullptr);SetEnvironmentVariableA("XMP_CONTROL_SESSION",nullptr);SecureZeroMemory(secret,sizeof(secret));
 std::cout<<"SIMULATED engine; real Windows pipe auth/replay/version/invalid/timeout/identity/disconnected-peer assertions succeeded\n";
}
