// XMP native process owner. GPL-3.0-only; no Electron dependency or game files.
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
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
#include "Desktop.h"
#include "AcceptedConnection.h"
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"user32.lib")
namespace {
HWND window=nullptr,label=nullptr;
std::atomic<bool> running{true};
std::atomic<int> command{0};
HANDLE wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
std::mutex statusMutex;
std::wstring status=L"Ready to start XMP. A legitimate supported GTA installation is required.";
std::wstring directory;
std::mutex intentMutex;
struct Intent {XmpDesktop::Endpoint target;std::string nick;};
Intent queuedIntent;
void Queue(int op){int empty=0;if(!command.compare_exchange_strong(empty,op))MessageBeep(MB_ICONINFORMATION);else SetEvent(wake);}

std::atomic<bool> gameActive{false};
bool acceptanceHandoff=false;
unsigned long long diagnosticLaunch=0;
bool diagnostic=false;FILE* diagnosticLog=nullptr;
void Evidence(const char* kind,unsigned long long a=0,unsigned long long b=0,unsigned long long c=0){
 if(diagnosticLog){FILETIME time{};GetSystemTimeAsFileTime(&time);ULARGE_INTEGER utc{};utc.LowPart=time.dwLowDateTime;utc.HighPart=time.dwHighDateTime;std::fprintf(diagnosticLog,"{\"event\":\"%s\",\"ms\":%llu,\"utc100ns\":%llu,\"launch\":%llu,\"a\":%llu,\"b\":%llu,\"c\":%llu}\n",kind,GetTickCount64(),utc.QuadPart,diagnosticLaunch,a,b,c);std::fflush(diagnosticLog);}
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
int Dialog(HWND h,const wchar_t* text,const wchar_t* title,UINT flags){return MessageBoxW(h,XmpLocale::Translate(text).c_str(),XmpLocale::Translate(title).c_str(),flags|(XmpLocale::persian?(MB_RTLREADING|MB_RIGHT):0));}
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
unsigned ModuleMask(DWORD pid){
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);if(snap==INVALID_HANDLE_VALUE)return 0;
 MODULEENTRY32W m{};m.dwSize=sizeof(m);unsigned mask=0;
 const wchar_t* modules[]={L"\\mta\\core.dll",L"\\mods\\deathmatch\\client.dll",L"\\mta\\cgui.dll",L"\\mta\\game_sa.dll",L"\\mta\\multiplayer_sa.dll"};
 if(Module32FirstW(snap,&m))do{for(unsigned i=0;i<5;++i)if(_wcsicmp(m.szExePath,(directory+modules[i]).c_str())==0)mask|=1u<<i;}while(Module32NextW(snap,&m));CloseHandle(snap);return mask;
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
 HANDLE game=nullptr,bootstrap=nullptr;DWORD gamePid=0;bool launched=false,quitRequested=false,attachedThisRun=false,crashReported=false;std::uint64_t id=0,lastRevision=0;unsigned polls=0;int pending=0;Intent work,pendingIntent;XmpDesktop::Endpoint attemptedTarget;std::uint64_t attemptAfter=0,seenRevision=0;State observed=State::Idle;bool awaitingAcceptance=false,stateKnown=false;ULONGLONG lastPoll=0,startAt=0;
 while(running.load()){
  int op=command.exchange(0);
  if(op==4||op==7||op==8){std::lock_guard<std::mutex> lock(intentMutex);work=queuedIntent;}
  if(op==2||op==3)pending=0;
  if(op==4||op==5||op==7){if(!game){pending=op;pendingIntent=work;op=1;}}
  if(op==8&&!game){PostMessageW(window,WM_APP+4,work.nick.empty()?2:3,0);Show(L"Profile saved locally. It will be applied when you Connect address; engine settings remain authoritative.");op=0;}
  if(game&&pending&&stateKnown&&(observed==State::Ready||observed==State::Error)&&!op){op=pending;work=pendingIntent;pending=0;}

  if(op==1&&game)FocusGame(gamePid);
  if(op==1&&!launched){
   ++diagnosticLaunch;
   if(!LaunchPreflight()){pending=0;Evidence("prerequisiteBlocked");Show(L"Launch blocked by prerequisite/integrity preflight. Open Real-game diagnostics for exact missing DLLs. Install Microsoft DirectX June 2010 from microsoft.com (download id 8109), then retry Start XMP. No game was started.");continue;}
   stateKnown=false;awaitingAcceptance=false;quitRequested=false;lastRevision=0;seenRevision=0;polls=0;
   std::wstring executable=directory+L"\\Multi Theft Auto.exe",cmd=L"\""+executable+L"\"";
   STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
   if(block.empty()||!CreateProcessW(executable.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,block.data(),directory.c_str(),&si,&pi)){pending=0;Evidence("bootstrapFailure",GetLastError());Show(L"Bootstrap could not start. Repair the complete XMP runtime; GTA files are user-provided.");}
   else{CloseHandle(pi.hThread);bootstrap=pi.hProcess;Evidence("bootstrap",pi.dwProcessId);launched=true;gameActive=true;observed=State::Starting;attachedThisRun=false;crashReported=false;startAt=GetTickCount64();Show(L"Bootstrap started; waiting for authenticated native engine. No gameplay asserted.");}
  }
  if(launched&&!game){
   // Discover and authenticate on ONE pipe connection. Opening an access-zero
   // probe first consumes the single server instance and races the real request.
   struct Discovery { HANDLE process=nullptr;DWORD pid=0; } discovered;
   auto verify=[](DWORD pid,void* context)->bool {
    auto* d=static_cast<Discovery*>(context);
    HANDLE process=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return false;
    if(WaitForSingleObject(process,0)!=WAIT_TIMEOUT||!(ModuleMask(pid)&1)||(diagnostic&&!GameImage(pid))){CloseHandle(process);return false;}
    d->process=process;d->pid=pid;return true;
   };
   Request request{};request.id=++id;Response response{};
   // Discovery includes two actual engine pulses, just like normal control.
   // A shorter 500ms read budget could repeatedly miss a loading/low-FPS engine.
   auto result=Exchange(0,request,response,2500,verify,&discovered);
   if(discovered.process){
    if(result==Result::Ok){game=discovered.process;gamePid=discovered.pid;attachedThisRun=true;stateKnown=true;observed=response.state;seenRevision=response.revision;Evidence("engine",gamePid,1,GameImage(gamePid)?1:0);Show(L"Authenticated engine discovered in process "+std::to_wstring(gamePid));}
    else CloseHandle(discovered.process);
   }
   if(!game&&bootstrap&&WaitForSingleObject(bootstrap,0)==WAIT_OBJECT_0){
    DWORD code=0;GetExitCodeProcess(bootstrap,&code);Evidence("bootstrapExit",code);CloseHandle(bootstrap);bootstrap=nullptr;launched=false;gameActive=false;pending=0;
    if(!attachedThisRun)Show(L"Bootstrap exited without an authenticated engine (exit "+std::to_wstring(code)+L"). Resolve GTA selection/compatibility errors, then Start XMP to retry.");
    else Show(L"Game and bootstrap have exited. Start XMP to begin another session.");
   }
   if(launched&&!game&&GetTickCount64()-startAt>30000)Show(L"Engine not observed. Check normal GTA selection/compatibility prompts. Session remains unverified; no automatic relaunch.");
  }
  if(game){
   if(WaitForSingleObject(game,0)==WAIT_OBJECT_0){
    DWORD exitCode=0;GetExitCodeProcess(game,&exitCode);Evidence("gameExit",exitCode,quitRequested?1:0,crashReported?1:0);
    const std::wstring reason=quitRequested?L"Game exited after an observed shutdown request":crashReported?L"Game exited after an engine-reported crash":L"Game process exited; cause unverified";
    PostMessageW(window,WM_APP+5,0,0);Show(reason+L" (exit "+std::to_wstring(exitCode)+L").");CloseHandle(game);game=nullptr;gamePid=0;quitRequested=false;pending=0;awaitingAcceptance=false;observed=State::Stopped;
    // Keep the loader handle until its actual exit, preventing a restart racing
    // the previous loader's cleanup or duplicate-instance handling.
    launched=bootstrap&&WaitForSingleObject(bootstrap,0)==WAIT_TIMEOUT;
    gameActive=launched;
    if(!launched&&bootstrap){CloseHandle(bootstrap);bootstrap=nullptr;}
   }
   else if(op==2||op==3||op==4||op==5||op==6||op==7||op==8||GetTickCount64()-lastPoll>=500){
    if((op==4||op==7||op==8)&&!work.nick.empty()){
     Request nick{};nick.id=++id;nick.op=Op::SetNickname;nick.bytes=static_cast<unsigned short>(work.nick.size());std::memcpy(nick.payload,work.nick.data(),work.nick.size());Response ack{};
     const auto result=Exchange(gamePid,nick,ack);
     PostMessageW(window,WM_APP+4,result==Result::Ok?1:0,0);
     if(result!=Result::Ok){Show(L"Nickname confirmation was rejected or unavailable. A timed-out request may have applied; no following action was requested. Check engine status or disconnect and retry. Local draft is retained.");continue;}
    }
    if(op==8){if(work.nick.empty())PostMessageW(window,WM_APP+4,2,0);continue;}
    Request request{};request.id=++id;request.op=op==7?Op::Connect:op==2?Op::Disconnect:op==3?Op::Shutdown:op==4?Op::Browser:op==5?Op::ShowSettings:op==6?Op::OpenMenu:(diagnostic&&++polls%2==0)?Op::Diagnostics:Op::Status;Response response{};
    if(op==7){attemptAfter=seenRevision;attemptedTarget=work.target;request.port=work.target.port;request.bytes=static_cast<unsigned short>(work.target.host.size());std::memcpy(request.payload,work.target.host.data(),work.target.host.size());}
    if(op==4||op==5||op==6)FocusGame(gamePid);
    auto result=Exchange(gamePid,request,response);lastPoll=GetTickCount64();
    if(diagnostic){
     Evidence("modules",gamePid,ModuleMask(gamePid),GameImage(gamePid)?1:0);
     Evidence("ipc",static_cast<unsigned>(request.op),static_cast<unsigned>(result),(result==Result::Ok||result==Result::Queued)?static_cast<unsigned>(response.state):11);
     if(result==Result::Ok||result==Result::Queued){
      for(unsigned i=0;i<response.eventCount;++i){const auto& e=response.events[i];if(e.revision>lastRevision){if(e.revision>lastRevision+1)Evidence("gap",lastRevision,e.revision);Evidence("lifecycle",e.revision,static_cast<unsigned>(e.event),static_cast<unsigned>(e.state));lastRevision=e.revision;}}
      if(request.op==Op::Diagnostics){unsigned long long a=0,b=0,c=0,d=0,e=0,f=0,g=0;if(std::sscanf(response.payload,"%llu,%llu,%llu,%llu,%llu,%llu,%llu",&a,&b,&c,&d,&e,&f,&g)==7){Evidence("menu",a,b);Evidence("input",c,d,e);Evidence("actions",f,g);unsigned long long init=0,available=0,total=0,count=0,downloaded=0,bytes=0,transferring=0,sent=0,echoed=0;
       if(std::sscanf(response.payload,"%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu",&a,&b,&c,&d,&e,&f,&g,&init,&available,&total,&count,&downloaded,&bytes,&transferring,&sent,&echoed)==16){Evidence("chat",sent,echoed);Evidence("menuInitialized",init);Evidence("roster",available,total,count);Evidence("download",downloaded,bytes,transferring);}}}
     }
    }
    if(op==7){attemptAfter=XmpDesktop::ConnectRevision(response,attemptAfter);awaitingAcceptance=result==Result::Queued&&attemptAfter!=0;}
    if(request.op==Op::Shutdown&&result==Result::Queued)quitRequested=true;
    if(result==Result::Ok||result==Result::Queued){
     stateKnown=true;observed=response.state;
     if(awaitingAcceptance&&response.eventCount&&seenRevision&&response.events[0].revision>seenRevision+1)awaitingAcceptance=false;
     bool acceptedNow=false;
     for(unsigned i=0;i<response.eventCount;++i){const auto& e=response.events[i];
      if(awaitingAcceptance&&e.revision>attemptAfter){
       if(e.event==Event::Accepted){acceptedNow=true;awaitingAcceptance=false;}
       else if(e.event==Event::ConnectRequested||e.event==Event::DisconnectRequested||e.event==Event::Disconnected||e.event==Event::ShutdownRequested||e.event==Event::Rejected||e.event==Event::EngineError||e.event==Event::Timeout||e.event==Event::UnexpectedExit||e.event==Event::Crash)awaitingAcceptance=false;
      }
      if(e.revision>seenRevision&&e.event==Event::Disconnected)PostMessageW(window,WM_APP+5,0,0);
     }
     seenRevision=response.revision;
     if(acceptedNow){auto* accepted=new XmpDesktop::Endpoint(attemptedTarget);if(!PostMessageW(window,WM_APP+2,0,reinterpret_cast<LPARAM>(accepted)))delete accepted;awaitingAcceptance=false;}
     if(observed==State::Error||observed==State::Ready)awaitingAcceptance=false;
     for(unsigned i=0;i<response.eventCount;++i){if(response.events[i].event==Event::Crash)crashReported=true;if(response.events[i].event==Event::ShutdownRequested)quitRequested=true;}
     if(op==4||op==5||op==6)FocusGame(gamePid);
     std::wstring text=L"XMP | ";text+=L"{state:"+std::to_wstring(unsigned(response.state))+L"}";if(diagnostic)text+=L" | revision "+std::to_wstring(response.revision);
     if(response.bytes&&request.op!=Op::Diagnostics){int chars=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,response.payload,response.bytes,nullptr,0);if(chars>0){std::wstring detail(chars,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,response.payload,response.bytes,detail.data(),chars);text+=L"\r\n\x1f"+detail;}}if(quitRequested)text+=L" | shutdown requested, awaiting process exit";Show(text);}
    else {stateKnown=false;awaitingAcceptance=false;if(op>=2)PostMessageW(window,WM_APP+7,static_cast<WPARAM>(result),0);Show(L"Native control unavailable/rejected (code "+std::to_wstring(unsigned(result))+L"). Engine state unknown; no forced termination.");}
   }
  }else if(op>=2&&op<=6)Show(L"Start XMP and wait for an authenticated engine before using this command.");
  WaitForSingleObject(wake,launched?100:INFINITE); // No idle desktop polling; commands wake immediately.
 }
 if(game)CloseHandle(game);
 if(bootstrap)CloseHandle(bootstrap);
 SecureZeroMemory(block.data(),block.size()*sizeof(wchar_t));SetEnvironmentVariableW(L"XMP_CONTROL_SESSION",nullptr);SetEnvironmentVariableW(L"XMP_CONTROL_TOKEN",nullptr);
}
LRESULT CALLBACK Procedure(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_PAINT){PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);auto memory=CreateCompatibleDC(dc);auto bitmap=CreateCompatibleBitmap(dc,std::max(1,int(r.right)),std::max(1,int(r.bottom)));auto old=SelectObject(memory,bitmap);Desktop::Paint(h,memory);BitBlt(dc,0,0,r.right,r.bottom,memory,0,0,SRCCOPY);SelectObject(memory,old);DeleteObject(bitmap);DeleteDC(memory);EndPaint(h,&ps);return 0;}
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_DRAWITEM&&Desktop::DrawItem(reinterpret_cast<DRAWITEMSTRUCT*>(lp)))return TRUE;
 if(msg==WM_MEASUREITEM){auto* m=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);m->itemHeight=52;return TRUE;}
 if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX)return reinterpret_cast<LRESULT>(Desktop::Color(reinterpret_cast<HDC>(wp),reinterpret_cast<HWND>(lp)));
 if(msg==WM_ACTIVATE&&LOWORD(wp)!=WA_INACTIVE&&Desktop::nickname)Desktop::ReconcileProfile();
 if(msg==WM_TIMER&&wp==42){Desktop::UpdateProgress();return 0;}
 if(msg==WM_APP+8){Desktop::DiscoveryComplete();return 0;}
 if(msg==WM_NEXTDLGCTL){HWND next=lp?reinterpret_cast<HWND>(wp):GetNextDlgTabItem(h,GetFocus(),wp!=0);if(next){SetFocus(next);wchar_t cls[16]{};GetClassNameW(next,cls,16);if(wcscmp(cls,L"EDIT")==0)SendMessageW(next,EM_SETSEL,0,-1);}return 0;}
 if(msg==WM_SIZE){Desktop::Resize(LOWORD(lp),HIWORD(lp));return 0;}
 if(msg==WM_GETMINMAXINFO){auto* limits=reinterpret_cast<MINMAXINFO*>(lp);limits->ptMinTrackSize={900,640};return 0;}
 if(msg==WM_COMMAND){
  int op=LOWORD(wp),notice=HIWORD(wp);
  if(op>=200&&op<=204){Desktop::Navigate(op-200);return 0;}
  if(op==205){Desktop::Navigate(1);Desktop::StartDiscovery();return 0;}
  if(op==206){Desktop::Navigate(1);SendMessageW(Desktop::filter,CB_SETCURSEL,2,0);Desktop::Refresh();return 0;}
  if(op==130){Desktop::QuerySelected();return 0;}
  if(op==120){Desktop::StartDiscovery();EnableWindow(GetDlgItem(h,120),FALSE);return 0;}
  if(op==126||op==127){if(!XmpUpdates::Start(h,directory,op==127))Show(L"Update request could not start. Retry from Library.");Desktop::UpdateProgress();return 0;}
  if(op==128){XmpUpdates::Cancel();return 0;}
  if(op==129){if(gameActive.load()){Dialog(h,L"Stop game and wait for its exit before starting Real Game Acceptance.",L"XMP",MB_OK);return 0;}if(Dialog(h,L"Install the downloaded XMP Beta? Its SHA-256 will be checked again. Setup is unsigned; keep your existing settings and installation directory.",L"XMP",MB_OKCANCEL|MB_ICONINFORMATION)==IDOK&&!XmpUpdates::Install(h))Show(L"The downloaded Setup could not be verified or started. Download again from Library.");return 0;}
  if(op>=122&&op<=125){
   if(op==124){ShellExecuteW(h,L"open",L"https://github.com/TarikhShow/XMP/releases",nullptr,nullptr,SW_SHOWNORMAL);return 0;}
   if(op==125){auto folder=Desktop::settings.substr(0,Desktop::settings.find_last_of(L"\\"));ShellExecuteW(h,L"open",folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);return 0;}
   wchar_t windows[MAX_PATH]{};GetWindowsDirectoryW(windows,MAX_PATH);
   if(op==122){auto exe=std::wstring(windows)+L"\\Sysnative\\WindowsPowerShell\\v1.0\\powershell.exe";auto args=L"-NoProfile -STA -ExecutionPolicy Bypass -File \""+directory+L"\\Verify-XmpInstallation.ps1\" -RuntimeRoot \""+directory+L"\"";if(reinterpret_cast<INT_PTR>(ShellExecuteW(h,L"open",exe.c_str(),args.c_str(),directory.c_str(),SW_SHOWNORMAL))<=32)Show(L"Verification could not start. Reinstall the complete native package.");return 0;}
   auto split=directory.find_last_of(L"\\");auto build=directory.substr(split+1);auto versions=directory.substr(0,split);auto root=versions.substr(0,versions.find_last_of(L"\\"));auto setup=root+L"\\Setup-"+build+L".exe";if(GetFileAttributesW(setup.c_str())==INVALID_FILE_ATTRIBUTES){Dialog(h,L"Offline repair Setup is not retained here. Download the matching Beta Setup from XMP releases and select this installation directory. Your settings and modified files must be preserved.",L"XMP",MB_OK|MB_ICONINFORMATION);return 0;}auto args=L"/D="+root;ShellExecuteW(h,L"open",setup.c_str(),args.c_str(),root.c_str(),SW_SHOWNORMAL);return 0;
  }
  if((op==101&&notice==EN_CHANGE)||((op==102||op==121)&&notice==CBN_SELCHANGE)){Desktop::Refresh();return 0;}
  if(op==103&&(notice==LBN_SELCHANGE||notice==LBN_DBLCLK)){Desktop::Select();if(notice==LBN_DBLCLK)SendMessageW(h,WM_COMMAND,7,0);return 0;}
  if(op==110){XmpDesktop::Endpoint e;if(!Desktop::Target(e)){Dialog(h,L"Enter hostname[:port] or mtasa://hostname:port. IPv6, passwords, spaces and query strings are not accepted.",L"XMP",MB_OK|MB_ICONINFORMATION);return 0;}bool favorite=true;for(const auto& r:Desktop::book.rows)if(r.endpoint.text()==e.text())favorite=!r.favorite;if(!Desktop::book.save(e,favorite)||!Desktop::Persist())Dialog(h,L"Address book could not be saved (limit 64 destinations).",L"XMP",MB_OK);Desktop::Refresh();return 0;}
  if(op==111){XmpDesktop::Endpoint target;if(Desktop::Target(target)){auto& rows=Desktop::book.rows;rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const XmpDesktop::Saved& item){return item.endpoint.text()==target.text();}),rows.end());if(!Desktop::Persist())Dialog(h,L"Could not save address-book changes.",L"XMP",MB_OK);Desktop::Refresh();}return 0;}
  if(op==115){XmpLocale::persian=!XmpLocale::persian;Desktop::Localize(h);if(!Desktop::Persist())Dialog(h,L"Language could not be saved. Check access to your local profile folder.",L"XMP",MB_OK);PostMessageW(h,WM_APP+1,0,0);return 0;}
  if(op==114){if(gameActive.load()){Dialog(h,L"Stop game and wait for its exit before starting Real Game Acceptance.",L"XMP",MB_OK);return 0;}if(Dialog(h,L"Close this hub and start Real Game Acceptance? Use Stop game first if a game is running. The acceptance window will launch the real game after checks and open its report when you finish.",L"XMP",MB_OKCANCEL)==IDOK){acceptanceHandoff=true;DestroyWindow(h);}return 0;}
  if(op==113){wchar_t windows[MAX_PATH]{};GetWindowsDirectoryW(windows,MAX_PATH);std::wstring exe=std::wstring(windows)+L"\\Sysnative\\WindowsPowerShell\\v1.0\\powershell.exe";std::wstring args=L"-NoProfile -STA -ExecutionPolicy Bypass -File \""+directory+L"\\Invoke-XmpGameDiagnostic.ps1\" -RuntimeRoot \""+directory+L"\" -CheckOnly -OpenReport";if(reinterpret_cast<INT_PTR>(ShellExecuteW(h,L"open",exe.c_str(),args.c_str(),directory.c_str(),SW_SHOWNORMAL))<=32)Show(L"Diagnostics could not start. Run Invoke-XmpGameDiagnostic.ps1 from the installed version folder.");else Show(L"Preflight started; its report opens when finished under LOCALAPPDATA/XMP/Diagnostics. Repair if PowerShell reports an error. Close this owner before using the full game diagnostic from Start menu.");return 0;}
  if(op==4||op==7||op==112){
   Intent next;next.nick=Desktop::Utf8(Desktop::Text(Desktop::nickname));
   if(next.nick.size()>22||std::any_of(next.nick.begin(),next.nick.end(),[](unsigned char c){return c<33||c>126;})){Dialog(h,L"MTA nicknames accept 1-22 printable ASCII characters without spaces. Persian chat/UI remains engine-owned; do not use a Persian nickname here.",L"XMP",MB_OK|MB_ICONINFORMATION);return 0;}
   if(op==7&&!Desktop::Target(next.target)){Dialog(h,L"Enter a real hostname or IPv4 address, optionally :port. No passwords or query strings.",L"XMP",MB_OK);return 0;}
   if(!Desktop::Persist()){Dialog(h,L"Could not save the local profile.",L"XMP",MB_OK);return 0;}
   std::lock_guard<std::mutex> lock(intentMutex);if(command.load()){MessageBeep(MB_ICONINFORMATION);return 0;}queuedIntent=next;command=op==112?8:op;SetEvent(wake);SetWindowTextW(Desktop::profileStatus,XmpLocale::Translate(L"Local profile saved; engine confirmation pending or waiting for a game.").c_str());return 0;
  }
  if(op>=1&&op<=6){Queue(op);return 0;}
 }
 if(msg==WM_APP+2){auto* accepted=reinterpret_cast<XmpDesktop::Endpoint*>(lp);if(accepted){Desktop::Accepted(*accepted);delete accepted;}return 0;}
 if(msg==WM_APP+4){SetWindowTextW(Desktop::profileStatus,XmpLocale::Translate(wp==3?L"Profile saved locally. It will be applied when you Connect address; engine settings remain authoritative.":wp==2?L"Saved locally; blank draft keeps the engine nickname.":wp?L"Engine nickname applied; native save requested.":L"Engine rejected nickname. Local draft retained.").c_str());return 0;}
 if(msg==WM_APP+7){Dialog(h,(L"The authenticated engine did not accept this action (code "+std::to_wstring(wp)+L"). Disconnect before connecting/browsing again; wait for Ready. If control timed out, engine state is unknown. No action success or forced shutdown is inferred.").c_str(),L"XMP action not completed",MB_OK|MB_ICONINFORMATION);return 0;}
 if(msg==WM_APP+5){ShowWindow(h,SW_RESTORE);SetForegroundWindow(h);return 0;}
 if(msg==WM_APP+1){std::lock_guard<std::mutex> lock(statusMutex);auto raw=status.find(L'\x1f');auto text=XmpLocale::Translate(status.substr(0,raw));for(unsigned i=0;i<11;++i){auto key=L"{state:"+std::to_wstring(i)+L"}";auto pos=text.find(key);if(pos!=std::wstring::npos)text.replace(pos,key.size(),XmpLocale::State(i));}if(raw!=std::wstring::npos)text+=status.substr(raw+1);SetWindowTextW(label,text.c_str());return 0;}
 if(msg==WM_CLOSE){if(Dialog(h,L"Close the native owner? This does NOT kill GTA. Use Stop game first and wait for confirmed process exit.",L"XMP",MB_OKCANCEL|MB_ICONINFORMATION)==IDOK)DestroyWindow(h);return 0;}
 if(msg==WM_DESTROY){running=false;SetEvent(wake);PostQuitMessage(0);return 0;}return DefWindowProcW(h,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
 directory=Root();if(directory.empty()||!wake)return 1;
 diagnostic=wcscmp(args,L"--diagnose")==0;
 if(diagnostic){wchar_t out[32768]{};DWORD n=GetEnvironmentVariableW(L"XMP_DIAGNOSTIC_DIR",out,32768);if(!n||n>=32768)return 7;std::wstring path=std::wstring(out)+L"\\events.jsonl";if(_wfopen_s(&diagnosticLog,path.c_str(),L"wx")!=0)return 8;Evidence("ownerStart");}

 if(wcscmp(args,L"--environment-child-test")==0){char s[33]{},t[65]{};unsigned char sb[16]{},tb[32]{};bool ok=GetEnvironmentVariableA("XMP_CONTROL_SESSION",s,33)==32&&GetEnvironmentVariableA("XMP_CONTROL_TOKEN",t,65)==64&&XmpNative::Hex(s,16,sb)&&XmpNative::Hex(t,32,tb);SecureZeroMemory(t,sizeof(t));SecureZeroMemory(tb,sizeof(tb));return ok?0:4;}
 if(wcscmp(args,L"--discovery-test")==0){
  XmpDiscovery::Browser live;live.Refresh(nullptr);auto deadline=GetTickCount64()+75000;while(live.Busy()&&GetTickCount64()<deadline)Sleep(100);live.Stop();std::vector<XmpDiscovery::Server> rows;std::string message;live.Read(rows,message);unsigned replies=0;for(const auto& row:rows)if(row.ping>=0)++replies;FILE* file=nullptr;auto output=directory+L"\\discovery-live.json";if(_wfopen_s(&file,output.c_str(),L"wb")!=0)return 9;std::fprintf(file,"{\"scope\":\"Actual MTA master HTTPS and ASE UDP discovery; no GTA or multiplayer connection\",\"masterServers\":%u,\"udpReplies\":%u,\"discoveryStatus\":\"%s\",\"gameplay\":\"BLOCKED\"}\n",unsigned(rows.size()),replies,message.c_str());std::fclose(file);return rows.empty()?20:0;
 }
 if(wcscmp(args,L"--self-test")==0){
  unsigned char bytes[48]{};if(BCryptGenRandom(nullptr,bytes,sizeof(bytes),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return 2;auto s=Hex(bytes,16),t=Hex(bytes+16,32);auto e=Environment(s,t);
  if(s.size()!=32||t.size()!=64||e.size()<2||e.back()!=0)return 3;
  const std::wstring path=directory+L"\\XMP.exe";std::wstring cmd=L"\""+path+L"\" --environment-child-test";STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
  if(!CreateProcessW(path.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,e.data(),directory.c_str(),&si,&pi))return 5;
  CloseHandle(pi.hThread);DWORD code=1;bool ok=WaitForSingleObject(pi.hProcess,5000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&code)&&code==0;CloseHandle(pi.hProcess);SecureZeroMemory(e.data(),e.size()*sizeof(wchar_t));return ok?0:6;
 }
 unsigned long long hash=1469598103934665603ULL;for(wchar_t c:directory){hash^=std::towlower(c);hash*=1099511628211ULL;}
 HANDLE unique=CreateMutexW(nullptr,FALSE,(L"Local\\XMP-Native-"+std::to_wstring(hash)).c_str());if(!unique||GetLastError()==ERROR_ALREADY_EXISTS){if(unique)CloseHandle(unique);Dialog(nullptr,L"XMP native owner is already running for this installation.",L"XMP",MB_OK);return 1;}
 WNDCLASSW wc{};wc.lpfnWndProc=Procedure;wc.hInstance=instance;wc.lpszClassName=L"XmpNativeOwner";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=GetSysColorBrush(COLOR_WINDOW);RegisterClassW(&wc);
 RECT workArea{};SystemParametersInfoW(SPI_GETWORKAREA,0,&workArea,0);int initialWidth=std::min(1120,int(workArea.right-workArea.left)),initialHeight=std::min(800,int(workArea.bottom-workArea.top));
 window=CreateWindowW(wc.lpszClassName,L"XMP \x2014 Native client",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,initialWidth,initialHeight,nullptr,nullptr,instance,nullptr);if(!window){CloseHandle(unique);return 1;}
 Desktop::Create(window);
 label=Desktop::Control(window,L"STATIC",status.c_str(),0,236,705,820,45);
 Desktop::Localize(window);Desktop::Navigate(0);PostMessageW(window,WM_APP+1,0,0);

 ShowWindow(window,show);SetFocus(GetNextDlgTabItem(window,nullptr,FALSE));if(diagnostic)command=1;std::thread worker(Worker);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){if(msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB&&(msg.hwnd==window||IsChild(window,msg.hwnd))&&GetKeyState(VK_CONTROL)>=0&&GetKeyState(VK_MENU)>=0){SendMessageW(window,WM_NEXTDLGCTL,GetKeyState(VK_SHIFT)<0,0);continue;}if(!IsDialogMessageW(window,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}running=false;worker.join();Desktop::Destroy();CloseHandle(wake);CloseHandle(unique);Evidence("ownerExit");if(diagnosticLog)std::fclose(diagnosticLog);
 if(acceptanceHandoff){wchar_t windows[MAX_PATH]{};GetWindowsDirectoryW(windows,MAX_PATH);std::wstring exe=std::wstring(windows)+L"\\Sysnative\\WindowsPowerShell\\v1.0\\powershell.exe";std::wstring params=L"-NoProfile -STA -ExecutionPolicy Bypass -File \""+directory+L"\\Invoke-XmpGameDiagnostic.ps1\" -RuntimeRoot \""+directory+L"\" -OpenReport";if(reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",exe.c_str(),params.c_str(),directory.c_str(),SW_SHOWNORMAL))<=32)Dialog(nullptr,L"Acceptance could not start. Repair the complete runtime and try again.",L"XMP",MB_OK);}
 return 0;
}
