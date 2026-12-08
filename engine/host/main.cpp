// XMP native process owner. GPL-3.0-only; no Electron dependency or game files.
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <atomic>
#include <algorithm>
#include <mutex>
#include <thread>
#include <string>
#include <vector>
#include <cwctype>
#include <cstdio>
#include "../native/ControlClient.h"
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"user32.lib")
namespace {
HWND window=nullptr,label=nullptr;
std::atomic<bool> running{true};
std::atomic<int> command{0};
std::mutex statusMutex;
std::wstring status=L"Ready to start XMP. A legitimate supported GTA installation is required.";
std::wstring directory;
bool diagnostic=false;FILE* diagnosticLog=nullptr;
void Evidence(const char* kind,unsigned long long a=0,unsigned long long b=0,unsigned long long c=0){
 if(diagnosticLog){std::fprintf(diagnosticLog,"{\"event\":\"%s\",\"ms\":%llu,\"a\":%llu,\"b\":%llu,\"c\":%llu}\n",kind,GetTickCount64(),a,b,c);std::fflush(diagnosticLog);}
}
bool GameImage(DWORD pid){
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!h)return false;
 wchar_t path[32768]{};DWORD n=32768;bool ok=QueryFullProcessImageNameW(h,0,path,&n)!=FALSE;CloseHandle(h);
 std::wstring image(path);auto at=image.find_last_of(L"\\/");auto name=image.substr(at==std::wstring::npos?0:at+1);
 wchar_t expected[32768]{};DWORD length=GetEnvironmentVariableW(L"XMP_DIAGNOSTIC_GTA",expected,32768);
 if(diagnostic&&(!length||length>=32768||at==std::wstring::npos||_wcsicmp(image.substr(0,at).c_str(),expected)!=0))return false;
 return ok&&(_wcsicmp(name.c_str(),L"gta_sa.exe")==0||_wcsicmp(name.c_str(),L"gta-sa.exe")==0);
}
void Show(const std::wstring& text){ {std::lock_guard<std::mutex> lock(statusMutex);status=text;} PostMessageW(window,WM_APP+1,0,0); }
std::wstring Root(){wchar_t path[32768]{};DWORD n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return {};std::wstring s(path);return s.substr(0,s.find_last_of(L"\\/"));}
std::wstring Hex(const unsigned char* bytes,unsigned n){const wchar_t* h=L"0123456789abcdef";std::wstring s;for(unsigned i=0;i<n;++i){s+=h[bytes[i]>>4];s+=h[bytes[i]&15];}return s;}
std::vector<wchar_t> Environment(const std::wstring& session,const std::wstring& token){
 std::vector<wchar_t> out;std::vector<std::wstring> entries;LPWCH env=GetEnvironmentStringsW();if(!env)return out;
 for(const wchar_t* p=env;*p;p+=wcslen(p)+1){if(_wcsnicmp(p,L"XMP_CONTROL_SESSION=",20)==0||_wcsnicmp(p,L"XMP_CONTROL_TOKEN=",18)==0)continue;entries.emplace_back(p);}FreeEnvironmentStringsW(env);
 entries.push_back(L"XMP_CONTROL_SESSION="+session);entries.push_back(L"XMP_CONTROL_TOKEN="+token);
 // CreateProcess custom Unicode blocks must preserve case-insensitive ordering,
 // including when a user's environment contains names sorting after XMP_*.
 std::sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){return _wcsicmp(a.c_str(),b.c_str())<0;});
 for(const auto& s:entries){out.insert(out.end(),s.begin(),s.end());out.push_back(0);}out.push_back(0);return out;
}
bool OwnCore(DWORD pid){
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);if(snap==INVALID_HANDLE_VALUE)return false;
 MODULEENTRY32W m{};m.dwSize=sizeof(m);bool found=false;
 if(Module32FirstW(snap,&m))do{if(_wcsicmp(m.szExePath,(directory+L"\\mta\\core.dll").c_str())==0){found=true;break;}}while(Module32NextW(snap,&m));CloseHandle(snap);return found;
}
void FocusGame(DWORD pid){
 struct Search {DWORD pid;HWND found;};Search search{pid,nullptr};
 EnumWindows([](HWND h,LPARAM data)->BOOL{
  auto* s=reinterpret_cast<Search*>(data);DWORD owner=0;GetWindowThreadProcessId(h,&owner);
  if(owner==s->pid&&GetWindow(h,GW_OWNER)==nullptr&&(IsWindowVisible(h)||IsIconic(h))){s->found=h;return FALSE;}return TRUE;
 },reinterpret_cast<LPARAM>(&search));
 if(search.found){ShowWindowAsync(search.found,SW_RESTORE);SetForegroundWindow(search.found);}
}
bool LaunchPreflight(){
 wchar_t windows[MAX_PATH]{};if(!GetWindowsDirectoryW(windows,MAX_PATH))return false;
 std::wstring powershell=std::wstring(windows)+L"\\Sysnative\\WindowsPowerShell\\v1.0\\powershell.exe";
 std::wstring cmd=L"\""+powershell+L"\" -NoProfile -ExecutionPolicy Bypass -File \""+directory+L"\\Test-XmpPrerequisites.ps1\" -RuntimeRoot \""+directory+L"\" -RequireReady";
 STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(powershell.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,directory.c_str(),&si,&pi))return false;
 CloseHandle(pi.hThread);DWORD code=1;bool ok=WaitForSingleObject(pi.hProcess,60000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&code)&&code==0;CloseHandle(pi.hProcess);return ok;
}
void Worker(){
 using namespace XmpNative;
 unsigned char random[48]{};
 if(BCryptGenRandom(nullptr,random,sizeof(random),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0){Show(L"Secure session creation failed. No game started.");return;}
 auto session=Hex(random,16),token=Hex(random+16,32);SecureZeroMemory(random,sizeof(random));
 // Exchange reads only this native owner's environment, never the desktop shell's.
 SetEnvironmentVariableW(L"XMP_CONTROL_SESSION",session.c_str());SetEnvironmentVariableW(L"XMP_CONTROL_TOKEN",token.c_str());
 auto block=Environment(session,token);SecureZeroMemory(token.data(),token.size()*sizeof(wchar_t));
 const std::wstring endpoint=L"\\\\.\\pipe\\xmp-control-"+session;
 HANDLE game=nullptr,bootstrap=nullptr;DWORD gamePid=0;bool launched=false,quitRequested=false,attachedThisRun=false,crashReported=false;std::uint64_t id=0,lastRevision=0;unsigned polls=0;ULONGLONG lastPoll=0,startAt=0;
 while(running.load()){
  int op=command.exchange(0);
  if(op==1&&game)FocusGame(gamePid);
  if(op==1&&!launched){
   if(!LaunchPreflight()){Evidence("prerequisiteBlocked");Show(L"Launch blocked by prerequisite/integrity preflight. Open Real-game diagnostics for exact missing DLLs. Install Microsoft DirectX June 2010 from microsoft.com (download id 8109), then retry Start XMP. No game was started.");continue;}
   quitRequested=false;lastRevision=0;polls=0;
   std::wstring executable=directory+L"\\Multi Theft Auto.exe",cmd=L"\""+executable+L"\"";
   STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
   if(block.empty()||!CreateProcessW(executable.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,block.data(),directory.c_str(),&si,&pi)){Evidence("bootstrapFailure",GetLastError());Show(L"Bootstrap could not start. Repair the complete XMP runtime; GTA files are user-provided.");}
   else{CloseHandle(pi.hThread);bootstrap=pi.hProcess;Evidence("bootstrap",pi.dwProcessId);launched=true;attachedThisRun=false;crashReported=false;startAt=GetTickCount64();Show(L"Bootstrap started; waiting for authenticated native engine. No gameplay asserted.");}
  }
  if(launched&&!game){
   // Discover and authenticate on ONE pipe connection. Opening an access-zero
   // probe first consumes the single server instance and races the real request.
   struct Discovery { HANDLE process=nullptr;DWORD pid=0; } discovered;
   auto verify=[](DWORD pid,void* context)->bool {
    auto* d=static_cast<Discovery*>(context);
    HANDLE process=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return false;
    if(WaitForSingleObject(process,0)!=WAIT_TIMEOUT||!OwnCore(pid)||(diagnostic&&!GameImage(pid))){CloseHandle(process);return false;}
    d->process=process;d->pid=pid;return true;
   };
   Request request{};request.id=++id;Response response{};
   // Discovery includes two actual engine pulses, just like normal control.
   // A shorter 500ms read budget could repeatedly miss a loading/low-FPS engine.
   auto result=Exchange(0,request,response,2500,verify,&discovered);
   if(discovered.process){
    if(result==Result::Ok){game=discovered.process;gamePid=discovered.pid;attachedThisRun=true;Evidence("engine",gamePid,1,GameImage(gamePid)?1:0);Show(L"Authenticated engine discovered in process "+std::to_wstring(gamePid));}
    else CloseHandle(discovered.process);
   }
   if(!game&&bootstrap&&WaitForSingleObject(bootstrap,0)==WAIT_OBJECT_0){
    DWORD code=0;GetExitCodeProcess(bootstrap,&code);Evidence("bootstrapExit",code);CloseHandle(bootstrap);bootstrap=nullptr;launched=false;
    if(!attachedThisRun)Show(L"Bootstrap exited without an authenticated engine (exit "+std::to_wstring(code)+L"). Resolve GTA selection/compatibility errors, then Start XMP to retry.");
    else Show(L"Game and bootstrap have exited. Start XMP to begin another session.");
   }
   if(launched&&!game&&GetTickCount64()-startAt>30000)Show(L"Engine not observed. Check normal GTA selection/compatibility prompts. Session remains unverified; no automatic relaunch.");
  }
  if(game){
   if(WaitForSingleObject(game,0)==WAIT_OBJECT_0){
    DWORD exitCode=0;GetExitCodeProcess(game,&exitCode);Evidence("gameExit",exitCode,quitRequested?1:0,crashReported?1:0);
    const std::wstring reason=quitRequested?L"Game exited after an observed shutdown request":crashReported?L"Game exited after an engine-reported crash":L"Game process exited; cause unverified";
    Show(reason+L" (exit "+std::to_wstring(exitCode)+L").");CloseHandle(game);game=nullptr;gamePid=0;quitRequested=false;
    // Keep the loader handle until its actual exit, preventing a restart racing
    // the previous loader's cleanup or duplicate-instance handling.
    launched=bootstrap&&WaitForSingleObject(bootstrap,0)==WAIT_TIMEOUT;
    if(!launched&&bootstrap){CloseHandle(bootstrap);bootstrap=nullptr;}
   }
   else if(op==2||op==3||op==4||op==5||op==6||GetTickCount64()-lastPoll>=500){
    Request request{};request.id=++id;request.op=op==2?Op::Disconnect:op==3?Op::Shutdown:op==4?Op::Browser:op==5?Op::ShowSettings:op==6?Op::OpenMenu:(diagnostic&&++polls%2==0)?Op::Diagnostics:Op::Status;Response response{};
    if(op==4||op==5||op==6)FocusGame(gamePid);
    auto result=Exchange(gamePid,request,response);lastPoll=GetTickCount64();
    if(diagnostic){
     Evidence("ipc",static_cast<unsigned>(request.op),static_cast<unsigned>(result),static_cast<unsigned>(response.state));
     if(result==Result::Ok||result==Result::Queued){
      for(unsigned i=0;i<response.eventCount;++i){const auto& e=response.events[i];if(e.revision>lastRevision){if(e.revision>lastRevision+1)Evidence("gap",lastRevision,e.revision);Evidence("lifecycle",e.revision,static_cast<unsigned>(e.event),static_cast<unsigned>(e.state));lastRevision=e.revision;}}
      if(request.op==Op::Diagnostics){unsigned long long a=0,b=0,c=0,d=0,e=0,f=0,g=0;if(std::sscanf(response.payload,"%llu,%llu,%llu,%llu,%llu,%llu,%llu",&a,&b,&c,&d,&e,&f,&g)==7){Evidence("menu",a,b);Evidence("input",c,d,e);Evidence("actions",f,g);}}
     }
    }
    if(request.op==Op::Shutdown&&result==Result::Queued)quitRequested=true;
    if(result==Result::Ok||result==Result::Queued){
     for(unsigned i=0;i<response.eventCount;++i){if(response.events[i].event==Event::Crash)crashReported=true;if(response.events[i].event==Event::ShutdownRequested)quitRequested=true;}
     if(op==4||op==5||op==6)FocusGame(gamePid);
     auto name=Name(response.state);std::wstring text=L"Native engine: ";for(const char* p=name;*p;++p)text+=wchar_t(*p);text+=L" | revision "+std::to_wstring(response.revision);
     if(response.bytes&&request.op!=Op::Diagnostics){int chars=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,response.payload,response.bytes,nullptr,0);if(chars>0){std::wstring detail(chars,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,response.payload,response.bytes,detail.data(),chars);text+=L"\r\n"+detail;}}if(quitRequested)text+=L" | shutdown requested, awaiting process exit";Show(text);}
    else Show(L"Native control unavailable/rejected (code "+std::to_wstring(unsigned(result))+L"). Engine state unknown; no forced termination.");
   }
  }else if(op>=2&&op<=6)Show(L"Start XMP and wait for an authenticated engine before using this command.");
  Sleep(100); // Owner UI worker only, never engine/render thread.
 }
 if(game)CloseHandle(game);
 if(bootstrap)CloseHandle(bootstrap);
 SecureZeroMemory(block.data(),block.size()*sizeof(wchar_t));SetEnvironmentVariableW(L"XMP_CONTROL_SESSION",nullptr);SetEnvironmentVariableW(L"XMP_CONTROL_TOKEN",nullptr);
}
LRESULT CALLBACK Procedure(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_COMMAND){int op=LOWORD(wp);if(op>=1&&op<=6){int empty=0;command.compare_exchange_strong(empty,op);}return 0;}
 if(msg==WM_APP+1){std::lock_guard<std::mutex> lock(statusMutex);SetWindowTextW(label,status.c_str());return 0;}
 if(msg==WM_CLOSE){if(MessageBoxW(h,L"Close the native owner? This does NOT kill GTA. Use Stop game first and wait for confirmed process exit.",L"XMP",MB_OKCANCEL|MB_ICONINFORMATION)==IDOK)DestroyWindow(h);return 0;}
 if(msg==WM_DESTROY){running=false;PostQuitMessage(0);return 0;}return DefWindowProcW(h,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
 directory=Root();if(directory.empty())return 1;
 diagnostic=wcscmp(args,L"--diagnose")==0;
 if(diagnostic){wchar_t out[32768]{};DWORD n=GetEnvironmentVariableW(L"XMP_DIAGNOSTIC_DIR",out,32768);if(!n||n>=32768)return 7;std::wstring path=std::wstring(out)+L"\\events.jsonl";if(_wfopen_s(&diagnosticLog,path.c_str(),L"wx")!=0)return 8;Evidence("ownerStart");}

 if(wcscmp(args,L"--environment-child-test")==0){char s[33]{},t[65]{};unsigned char sb[16]{},tb[32]{};bool ok=GetEnvironmentVariableA("XMP_CONTROL_SESSION",s,33)==32&&GetEnvironmentVariableA("XMP_CONTROL_TOKEN",t,65)==64&&XmpNative::Hex(s,16,sb)&&XmpNative::Hex(t,32,tb);SecureZeroMemory(t,sizeof(t));SecureZeroMemory(tb,sizeof(tb));return ok?0:4;}
 if(wcscmp(args,L"--self-test")==0){
  unsigned char bytes[48]{};if(BCryptGenRandom(nullptr,bytes,sizeof(bytes),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return 2;auto s=Hex(bytes,16),t=Hex(bytes+16,32);auto e=Environment(s,t);
  if(s.size()!=32||t.size()!=64||e.size()<2||e.back()!=0)return 3;
  const std::wstring path=directory+L"\\XMP.exe";std::wstring cmd=L"\""+path+L"\" --environment-child-test";STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
  if(!CreateProcessW(path.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,e.data(),directory.c_str(),&si,&pi))return 5;
  CloseHandle(pi.hThread);DWORD code=1;bool ok=WaitForSingleObject(pi.hProcess,5000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&code)&&code==0;CloseHandle(pi.hProcess);SecureZeroMemory(e.data(),e.size()*sizeof(wchar_t));return ok?0:6;
 }
 unsigned long long hash=1469598103934665603ULL;for(wchar_t c:directory){hash^=std::towlower(c);hash*=1099511628211ULL;}
 HANDLE unique=CreateMutexW(nullptr,FALSE,(L"Local\\XMP-Native-"+std::to_wstring(hash)).c_str());if(!unique||GetLastError()==ERROR_ALREADY_EXISTS){if(unique)CloseHandle(unique);MessageBoxW(nullptr,L"XMP native owner is already running for this installation.",L"XMP",MB_OK);return 1;}
 WNDCLASSW wc{};wc.lpfnWndProc=Procedure;wc.hInstance=instance;wc.lpszClassName=L"XmpNativeOwner";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=GetSysColorBrush(COLOR_WINDOW);RegisterClassW(&wc);
 window=CreateWindowW(wc.lpszClassName,L"XMP \x2014 Native client",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,660,275,nullptr,nullptr,instance,nullptr);if(!window){CloseHandle(unique);return 1;}
 label=CreateWindowW(L"STATIC",status.c_str(),WS_CHILD|WS_VISIBLE,20,20,610,85,window,nullptr,instance,nullptr);
 const wchar_t* titles[]={L"Start XMP",L"Disconnect",L"Stop game",L"Servers",L"Settings / Nickname",L"XMP menu"};for(int i=0;i<6;++i)CreateWindowW(L"BUTTON",titles[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP,20+(i%3)*205,120+(i/3)*42,190,32,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(i+1)),instance,nullptr);
 ShowWindow(window,show);if(diagnostic)command=1;std::thread worker(Worker);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(window,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}running=false;worker.join();CloseHandle(unique);Evidence("ownerExit");if(diagnosticLog)std::fclose(diagnosticLog);return 0;
}
