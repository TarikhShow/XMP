#ifdef NDEBUG
#error Native validation tests require enabled assertions; compile with /UNDEBUG or -UNDEBUG
#endif
// Windows IPC integration with a SIMULATED engine handler. NOT game evidence.
// GPL-3.0-only.
#include "../native/PipeServer.h"
#include "../native/ControlClient.h"
#include <bcrypt.h>
#include <cassert>
#include <future>
#include <iostream>
#include <cstdlib>
using namespace XmpNative;
int main(int argc,char** argv){
 if(argc==2 && std::strcmp(argv[1],"--server-child")==0){
  PipeServer childServer;if(!childServer.start())return 10;
  std::uint64_t shutdown=0;auto deadline=ClockMs()+15000;
  auto dispatch=[&](const Request& req){Response res{};res.id=req.id;res.result=Result::Ok;res.state=State::Ready;if(req.op==Op::Shutdown)shutdown=req.id;return res;};
  while(ClockMs()<deadline){childServer.pulse(dispatch);if(shutdown&&childServer.received(shutdown)){childServer.stop();return 0;}Sleep(1);}
  return 11;
 }
 if(argc==3 && std::strcmp(argv[1],"--wrong-token-client")==0){
  char* end=nullptr;unsigned long pid=std::strtoul(argv[2],&end,10);assert(end&&!*end&&pid);
  Request request{};request.id=2;Response response{};
  return Exchange(static_cast<DWORD>(pid),request,response)==Result::Unauthorized?0:1;
 }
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
 // Regression: an immediate rejection must survive a deliberately late reader.
 // Former server disconnected immediately after a buffered write, discarding it.
 {
  HANDLE pipe=CreateFileW(endpoint.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);assert(pipe!=INVALID_HANDLE_VALUE);
  DWORD mode=PIPE_READMODE_MESSAGE;assert(SetNamedPipeHandleState(pipe,&mode,nullptr,nullptr));
  Request bad{};bad.id=1;bad.version=99;Response response{};bool expired=false;
  assert(ClientTransfer(pipe,&bad,sizeof(bad),true,2000,expired));Sleep(100);
  assert(ClientTransfer(pipe,&response,sizeof(response),false,2000,expired));assert(response.result==Result::VersionMismatch);
  Receipt receipt{};receipt.id=bad.id;assert(ClientTransfer(pipe,&receipt,sizeof(receipt),true,2000,expired));CloseHandle(pipe);
  std::cout<<"PASS Windows: delayed reader consumes version rejection before pipe disconnect (100ms race regression)"<<std::endl;
 }
 Request r{};r.id=1;assert(exchange(r)==Result::Ok);assert(handled==1);
 auto receiptDeadline=ClockMs()+2000;while(!server.received(r.id)&&ClockMs()<receiptDeadline)Sleep(1);assert(server.received(r.id));
 std::cout<<"PASS Windows: authenticated request/response and matching server-observed receipt"<<std::endl;
 assert(exchange(r)==Result::Replay);assert(handled==1);
 r.id=2;r.version=99;assert(exchange(r)==Result::VersionMismatch);assert(handled==1);
 r.version=Version;r.op=static_cast<Op>(99);assert(exchange(r)==Result::Invalid);assert(handled==1);
 std::cout<<"PASS Windows: duplicate request, invalid version and opcode rejected"<<std::endl;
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
 std::cout<<"PASS Windows: malformed payload, short/oversized frame, client disconnect without dispatch"<<std::endl;
 // Caller process identity must match the actual native server PID.
 Response response{};assert(Exchange(GetCurrentProcessId()+1,r,response)==Result::Unauthorized);
 // Valid-length but incorrect secret must not dispatch.
 char wrong[65];std::memcpy(wrong,secret,sizeof(wrong));wrong[0]=secret[0]=='0'?'1':'0';SetEnvironmentVariableA("XMP_CONTROL_TOKEN",wrong);
 assert(exchange(r)==Result::Unauthorized);assert(handled==1);
 // Separate same-user OS process, deliberately not given the right capability.
 // This is token enforcement across processes, NOT a different-user DACL test.
 wchar_t executable[32768]{};assert(GetModuleFileNameW(nullptr,executable,32768));
 std::wstring childCommand=L"\""+std::wstring(executable)+L"\" --wrong-token-client "+std::to_wstring(GetCurrentProcessId());
 STARTUPINFOW startup{};startup.cb=sizeof(startup);PROCESS_INFORMATION child{};
 assert(CreateProcessW(executable,childCommand.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&child));
 assert(WaitForSingleObject(child.hProcess,6000)==WAIT_OBJECT_0);DWORD code=1;assert(GetExitCodeProcess(child.hProcess,&code));assert(code==0);
 CloseHandle(child.hThread);CloseHandle(child.hProcess);assert(handled==1);
 std::cout<<"PASS Windows: invalid token, server PID mismatch and separate wrong-token child rejected"<<std::endl;
 SetEnvironmentVariableA("XMP_CONTROL_TOKEN",secret);
 // No engine pulse -> timeout, and expired mailbox work must not execute later.
 assert(Exchange(GetCurrentProcessId(),r,response,4000)==Result::Timeout);server.pulse(handler);assert(handled==1);
 r.id=3;assert(exchange(r)==Result::Ok);assert(handled==2);
 std::cout<<"PASS Windows: missing engine pulse times out; stale work not executed; next request succeeds"<<std::endl;
 // Stop with an attached client withholding a request: worker read must cancel.
 auto idleDeadline=ClockMs()+2000;while(!WaitNamedPipeW(endpoint.c_str(),20)&&ClockMs()<idleDeadline)Sleep(1);
 HANDLE idle=CreateFileW(endpoint.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);assert(idle!=INVALID_HANDLE_VALUE);
 const auto stopAt=ClockMs();server.stop();assert(ClockMs()-stopAt<2500);CloseHandle(idle);
 std::cout<<"PASS Windows: server shutdown cancels attached idle client within bound"<<std::endl;
 r.id=4;assert(Exchange(GetCurrentProcessId(),r,response,50)==Result::PeerLost);
 // Real separate OS server process with inherited session; engine handler remains SIMULATED.
 childCommand=L"\""+std::wstring(executable)+L"\" --server-child";
 child={};assert(CreateProcessW(executable,childCommand.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&child));
 auto childReady=ClockMs()+3000;while(!WaitNamedPipeW(endpoint.c_str(),20)&&ClockMs()<childReady)Sleep(1);assert(ClockMs()<childReady);
 struct Peer {DWORD expected;unsigned checks;};Peer peer{child.dwProcessId,0};
 auto accept=[](DWORD pid,void* ctx)->bool{auto* p=static_cast<Peer*>(ctx);++p->checks;return pid==p->expected;};
 auto reject=[](DWORD,void*)->bool{return false;};
 r={};r.id=1;
 assert(Exchange(0,r,response,2500,reject,nullptr)==Result::Unauthorized);
 assert(Exchange(0,r,response,2500,accept,&peer)==Result::Ok);assert(peer.checks==1);assert(response.state==State::Ready);
 r.id=2;r.op=Op::Shutdown;assert(Exchange(child.dwProcessId,r,response)==Result::Ok);
 assert(WaitForSingleObject(child.hProcess,6000)==WAIT_OBJECT_0);code=1;assert(GetExitCodeProcess(child.hProcess,&code)&&code==0);
 CloseHandle(child.hThread);CloseHandle(child.hProcess);
 std::cout<<"PASS Windows: single-connection PID discovery/rejection, inherited capability, response receipt and cooperative separate-process exit (SIMULATED engine)"<<std::endl;
 SetEnvironmentVariableA("XMP_CONTROL_TOKEN",nullptr);SetEnvironmentVariableA("XMP_CONTROL_SESSION",nullptr);SecureZeroMemory(secret,sizeof(secret));
 std::cout<<"SIMULATED engine; real Windows pipe auth/replay/version/invalid/timeout/identity/disconnected-peer assertions succeeded\n";
}
