// Native integration tool, not a replacement launcher. GPL-3.0-only.
#include "ControlClient.h"
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <limits>
static bool number(const char* text,unsigned long long& n) {
    if(!text||!*text||*text=='-')return false;char* end=nullptr;errno=0;n=std::strtoull(text,&end,10);return !errno&&end&&!*end&&n;
}
int main(int argc,char** argv) {
    using namespace XmpNative;
    unsigned long long pid=0,id=0;
    if(argc<3||!number(argv[1],pid)||pid>0xffffffffULL)return 2;
    if(std::strcmp(argv[2],"watch")==0) {
        if(argc!=3)return 2;
        HANDLE process=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,static_cast<DWORD>(pid));if(!process)return 3;
        DWORD wait=WaitForSingleObject(process,INFINITE),code=0;
        bool ok=wait==WAIT_OBJECT_0&&GetExitCodeProcess(process,&code);CloseHandle(process);
        if(!ok)return 3;
        // Exit code cannot prove crash causality. Never call every loss a crash.
        std::printf("processStopped pid=%lu exitCode=%lu classification=UnexpectedExit-unless-shutdown-correlated\n",static_cast<unsigned long>(pid),static_cast<unsigned long>(code));
        return 0;
    }
    if(argc<4||!number(argv[2],id))return 2;
    Request request{};request.id=id;
    const char* operations[]={"status","connect","disconnect","settings","menu","shutdown","browser","show-settings"};
    bool found=false;for(unsigned i=0;i<8;++i)if(std::strcmp(argv[3],operations[i])==0){request.op=static_cast<Op>(i+1);found=true;}
    if(!found)return 2;
    if(request.op==Op::Connect){
        unsigned long long port=0;if(argc!=6||!number(argv[5],port)||port>65535||std::strlen(argv[4])>253)return 2;
        request.bytes=static_cast<unsigned short>(std::strlen(argv[4]));request.port=static_cast<unsigned short>(port);std::memcpy(request.payload,argv[4],request.bytes);
    }else if(argc!=4)return 2;
    HANDLE supervised=nullptr;
    if(request.op==Op::Shutdown){supervised=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,static_cast<DWORD>(pid));if(!supervised)return 3;}
    Response response{};Result result=Exchange(static_cast<DWORD>(pid),request,response);
    std::printf("result=%u state=%s revision=%llu\n",static_cast<unsigned>(result),Name(response.state),static_cast<unsigned long long>(response.revision));
    if(result==Result::Ok)for(unsigned i=0;i<response.eventCount;++i)std::printf("event=%u revision=%llu state=%s\n",unsigned(response.events[i].event),static_cast<unsigned long long>(response.events[i].revision),Name(response.events[i].state));
    if(result==Result::Ok&&response.bytes)std::printf("%.*s\n",int(response.bytes),response.payload);
    if(supervised){
        DWORD wait=(result==Result::Queued)?WaitForSingleObject(supervised,10000):WAIT_FAILED;
        CloseHandle(supervised);
        if(wait==WAIT_OBJECT_0)std::puts("state=Stopped source=OS-process-handle after acknowledged shutdown request");
        else {std::puts("shutdown not confirmed; no Stopped assertion");return 1;}
    }
    return result==Result::Ok||result==Result::Queued?0:1;
}
