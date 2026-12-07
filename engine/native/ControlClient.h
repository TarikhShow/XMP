// Standalone native pipe client. GPL-3.0-only. Never used on game/render thread.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include "Protocol.h"
namespace XmpNative {
inline bool ClientTransfer(HANDLE pipe, void* data,DWORD size,bool writing,DWORD timeout,bool& timedOut) {
    OVERLAPPED ov{};ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!ov.hEvent)return false;
    DWORD count=0;BOOL ok=writing?WriteFile(pipe,data,size,&count,&ov):ReadFile(pipe,data,size,&count,&ov);
    if(!ok&&GetLastError()==ERROR_IO_PENDING){
        if(WaitForSingleObject(ov.hEvent,timeout)==WAIT_OBJECT_0)ok=GetOverlappedResult(pipe,&ov,&count,FALSE);
        else{timedOut=true;CancelIoEx(pipe,&ov);GetOverlappedResult(pipe,&ov,&count,TRUE);ok=FALSE;}
    }
    CloseHandle(ov.hEvent);return ok&&count==size;
}
using VerifyPeer = bool (*)(DWORD, void*);
inline Result Exchange(DWORD expectedPid,Request request,Response& response,DWORD timeout=2500, VerifyPeer verify=nullptr, void* context=nullptr) {
    char session[33]{},secret[65]{};unsigned char ignored[16]{};
    DWORD a=GetEnvironmentVariableA("XMP_CONTROL_SESSION",session,sizeof(session)),b=GetEnvironmentVariableA("XMP_CONTROL_TOKEN",secret,sizeof(secret));
    bool valid=a==32&&b==64&&Hex(session,16,ignored)&&Hex(secret,32,request.token.data());SecureZeroMemory(secret,sizeof(secret));
    if(!valid||(!expectedPid&&!verify))return Result::Unauthorized;
    std::wstring name=L"\\\\.\\pipe\\xmp-control-";for(char c:std::string(session))name+=static_cast<wchar_t>(c);
    const auto recreationDeadline=ClockMs()+100;
    while(!WaitNamedPipeW(name.c_str(),timeout)) {
        DWORD error=GetLastError();if(error==ERROR_SEM_TIMEOUT)return Result::Timeout;
        if(error!=ERROR_FILE_NOT_FOUND||ClockMs()>=recreationDeadline)return Result::PeerLost;
        Sleep(10); // Standalone client only; never the game thread.
    }
    HANDLE pipe=CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
    if(pipe==INVALID_HANDLE_VALUE)return Result::PeerLost;
    ULONG pid=0;Result result=Result::PeerLost;bool responseValidated=false;
    if(!GetNamedPipeServerProcessId(pipe,&pid)||(expectedPid&&pid!=expectedPid)||(verify&&!verify(pid,context)))result=Result::Unauthorized;
    else {
        DWORD mode=PIPE_READMODE_MESSAGE;
        bool timedOut=false;
        if(SetNamedPipeHandleState(pipe,&mode,nullptr,nullptr)&&ClientTransfer(pipe,&request,sizeof(request),true,timeout,timedOut)&&ClientTransfer(pipe,&response,sizeof(response),false,timeout,timedOut)) {
            if(response.magic!=Magic||response.version!=Version||response.id!=request.id||response.bytes>=sizeof(response.payload)||response.payload[response.bytes]!=0||static_cast<unsigned>(response.state)>10||response.result>Result::PeerLost||response.eventCount>16)result=Result::Invalid;
            else {
                result=response.result;responseValidated=true;std::uint64_t previous=0;
                for(unsigned i=0;i<response.eventCount;++i){const auto& e=response.events[i];if(e.revision<=previous||e.revision>response.revision||static_cast<unsigned>(e.state)>10||static_cast<unsigned>(e.event)>16){result=Result::Invalid;responseValidated=false;break;}previous=e.revision;}
            }
        } else result=timedOut?Result::Timeout:Result::PeerLost;
    }
    // A receipt acknowledges response consumption, NOT successful gameplay.
    // If this write fails, a validated response remains valid; action delivery
    // and response receipt are distinct, and the server will time out safely.
    if(responseValidated) {
        Receipt receipt{};receipt.id=request.id;bool ignoredTimeout=false;
        ClientTransfer(pipe,&receipt,sizeof(receipt),true,timeout,ignoredTimeout);
    }
    CloseHandle(pipe);SecureZeroMemory(request.token.data(),request.token.size());return result;
}
}
