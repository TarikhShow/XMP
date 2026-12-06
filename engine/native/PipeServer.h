// Authenticated current-user local pipe, worker I/O -> engine-thread mailbox.
// GPL-3.0-only. No engine calls on the worker. One bounded request in flight.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <sddl.h>
#ifdef _MSC_VER
#pragma comment(lib,"advapi32.lib")
#endif
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include "Protocol.h"
namespace XmpNative {
class PipeServer {
    std::atomic<std::uint64_t> receiptId_{0};
    HANDLE stop_=nullptr, reply_=nullptr;
    std::thread worker_;
    std::mutex mutex_;
    Request request_{};
    Response response_{}, deferred_{};
    enum class Slot { Empty, Waiting, Taken, Answered } slot_=Slot::Empty;
    bool deferredReady_=false;
    std::uint64_t deadline_=0;
    std::array<unsigned char,32> token_{};
    std::wstring name_, acl_;
    bool transfer(HANDLE pipe, void* buffer, DWORD bytes, bool writing) {
        OVERLAPPED ov{};ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!ov.hEvent)return false;
        DWORD count=0;BOOL ok=writing?WriteFile(pipe,buffer,bytes,&count,&ov):ReadFile(pipe,buffer,bytes,&count,&ov);
        if(!ok&&GetLastError()==ERROR_IO_PENDING) {
            HANDLE handles[]={stop_,ov.hEvent};
            if(WaitForMultipleObjects(2,handles,FALSE,2000)==WAIT_OBJECT_0+1)ok=GetOverlappedResult(pipe,&ov,&count,FALSE);
            else {CancelIoEx(pipe,&ov);GetOverlappedResult(pipe,&ov,&count,TRUE);ok=FALSE;}
        }
        CloseHandle(ov.hEvent);return ok&&count==bytes;
    }
    void run() {
        PSECURITY_DESCRIPTOR descriptor=nullptr;
        if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(acl_.c_str(),SDDL_REVISION_1,&descriptor,nullptr))return;
        SECURITY_ATTRIBUTES sa{sizeof(sa),descriptor,FALSE};Validator validator(token_);
        while(WaitForSingleObject(stop_,0)==WAIT_TIMEOUT) {
            HANDLE pipe=CreateNamedPipeW(name_.c_str(),PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,
                PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,sizeof(Response),sizeof(Request)+1,2000,&sa);
            if(pipe==INVALID_HANDLE_VALUE)break; // Fail closed on namespace collision, never attach to another server.
            OVERLAPPED ov{};ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
            if(!ov.hEvent){CloseHandle(pipe);break;}
            BOOL connected=ConnectNamedPipe(pipe,&ov);DWORD err=connected?ERROR_SUCCESS:GetLastError();
            if(!connected&&err==ERROR_IO_PENDING){HANDLE handles[]={stop_,ov.hEvent};if(WaitForMultipleObjects(2,handles,FALSE,INFINITE)==WAIT_OBJECT_0+1){DWORD n=0;connected=GetOverlappedResult(pipe,&ov,&n,FALSE);}else{CancelIoEx(pipe,&ov);DWORD n=0;GetOverlappedResult(pipe,&ov,&n,TRUE);}}
            else if(err==ERROR_PIPE_CONNECTED)connected=TRUE;
            CloseHandle(ov.hEvent);
            if(connected&&WaitForSingleObject(stop_,0)==WAIT_TIMEOUT) {
                Request req{};Response resp{};
                if(transfer(pipe,&req,sizeof(req),false)) {
                    resp.id=req.id;resp.result=validator.check(req,sizeof(req));
                    const bool validRequest=resp.result==Result::Ok;
                    SecureZeroMemory(req.token.data(),req.token.size());
                    if(resp.result==Result::Ok) {
                        ResetEvent(reply_);
                        {std::lock_guard<std::mutex> lock(mutex_);request_=req;deadline_=ClockMs()+2000;slot_=Slot::Waiting;}
                        HANDLE handles[]={stop_,reply_};DWORD wait=WaitForMultipleObjects(2,handles,FALSE,2000);
                        {std::lock_guard<std::mutex> lock(mutex_);if(wait==WAIT_OBJECT_0+1&&slot_==Slot::Answered)resp=response_;else resp.result=Result::Timeout;slot_=Slot::Empty;}
                    }
                    if(WaitForSingleObject(stop_,0)==WAIT_TIMEOUT && transfer(pipe,&resp,sizeof(resp),true)) {
                        // Write completion means buffered, not consumed. DisconnectNamedPipe
                        // discards unread data. Wait for a bounded receipt, never FlushFileBuffers.
                        Receipt receipt{};
                        if(transfer(pipe,&receipt,sizeof(receipt),false) && validRequest && ValidReceipt(receipt,resp.id))
                            receiptId_.store(resp.id,std::memory_order_release);
                    }
                }
            }
            // No FlushFileBuffers: a peer must never hold the game hostage.
            DisconnectNamedPipe(pipe);CloseHandle(pipe);
        }
        LocalFree(descriptor);
    }
public:
    PipeServer()=default;
    PipeServer(const PipeServer&)=delete;
    ~PipeServer(){stop();}
    bool start() {
        if(worker_.joinable())return true;
        char session[33]{},secret[65]{};DWORD a=GetEnvironmentVariableA("XMP_CONTROL_SESSION",session,sizeof(session)),b=GetEnvironmentVariableA("XMP_CONTROL_TOKEN",secret,sizeof(secret));
        unsigned char sessionBytes[16]{};
        if(a!=32||b!=64||!Hex(session,16,sessionBytes)||!Hex(secret,32,token_.data())){SecureZeroMemory(secret,sizeof(secret));return false;}
        SecureZeroMemory(secret,sizeof(secret));
        name_=L"\\\\.\\pipe\\xmp-control-";for(char c:std::string(session))name_+=static_cast<wchar_t>(c);
        HANDLE token=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return false;
        DWORD length=0;GetTokenInformation(token,TokenUser,nullptr,0,&length);
        // TOKEN_USER size is bounded by Windows SID limits; no external input.
        std::string storage(length,'\0');bool ok=GetTokenInformation(token,TokenUser,storage.data(),length,&length)!=FALSE;CloseHandle(token);
        LPWSTR sid=nullptr;if(!ok||!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(storage.data())->User.Sid,&sid))return false;
        acl_=L"D:P(A;;GA;;;";acl_+=sid;acl_+=L")";LocalFree(sid);
        stop_=CreateEventW(nullptr,TRUE,FALSE,nullptr);reply_=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if(!stop_||!reply_){stop();return false;}
        try {worker_=std::thread([this]{run();});}catch(...){stop();return false;}return true;
    }
    template<class Handler> void pulse(Handler handler) {
        if(!worker_.joinable())return;
        Request request{};bool execute=false;
        {
            std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);if(!lock.owns_lock())return;
            if(deferredReady_) {
                if(slot_==Slot::Taken&&request_.id==deferred_.id){response_=deferred_;slot_=Slot::Answered;SetEvent(reply_);}
                deferredReady_=false;
            }
            if(slot_==Slot::Waiting) {
                if(ClockMs()>=deadline_){response_={};response_.id=request_.id;response_.result=Result::Timeout;slot_=Slot::Answered;SetEvent(reply_);}
                else {request=request_;slot_=Slot::Taken;execute=true;}
            }
        }
        if(execute) {
            deferred_=handler(request);deferred_.id=request.id;deferredReady_=true;
            // Deliver on next frame; never wait on worker or peer from game thread.
        }
    }
    bool received(std::uint64_t id) const {return id && receiptId_.load(std::memory_order_acquire)==id;}
    void stop() {
        if(stop_)SetEvent(stop_);if(worker_.joinable())worker_.join();
        if(stop_)CloseHandle(stop_);if(reply_)CloseHandle(reply_);stop_=reply_=nullptr;
        SecureZeroMemory(token_.data(),token_.size());
    }
};
}
