// Win32 desktop presentation and per-user address book; no Electron or background polling.
#pragma once
#include "ServerBook.h"
#include "Locale.h"
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")
namespace Desktop {
HWND address=nullptr,nickname=nullptr,search=nullptr,filter=nullptr,servers=nullptr,profileStatus=nullptr;
HFONT font=nullptr;std::wstring settings;
struct Placement{HWND h;int x,y,w,hgt;std::wstring original;};std::vector<Placement> placements;
XmpDesktop::Book book;std::vector<unsigned> visible;
std::wstring Wide(const std::string& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);std::wstring w(n,0);if(n)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),w.data(),n);return w;}
std::string Utf8(const std::wstring& w){if(w.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w.data(),int(w.size()),nullptr,0,nullptr,nullptr);std::string s(n,0);if(n)WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w.data(),int(w.size()),s.data(),n,nullptr,nullptr);return s;}
std::wstring Text(HWND h){int n=GetWindowTextLengthW(h);std::wstring s(n+1,0);GetWindowTextW(h,s.data(),n+1);s.resize(n);return s;}
std::wstring Read(const wchar_t* section,const wchar_t* key){wchar_t b[512]{};GetPrivateProfileStringW(section,key,L"",b,512,settings.c_str());return b;}
bool Persist(){
 std::wstring temp=settings+L".new";DeleteFileW(temp.c_str());bool ok=true;
 for(unsigned i=0;i<book.rows.size();++i){const auto& r=book.rows[i];auto key=L"server"+std::to_wstring(i);auto value=Wide(r.endpoint.text())+L"|"+(r.favorite?L"1":L"0")+L"|"+(r.recent?L"1":L"0");ok=WritePrivateProfileStringW(L"servers",key.c_str(),value.c_str(),temp.c_str())&&ok;}
 ok=WritePrivateProfileStringW(L"profile",L"nickname",Text(nickname).c_str(),temp.c_str())&&ok;
 ok=WritePrivateProfileStringW(L"profile",L"language",XmpLocale::persian?L"fa":L"en",temp.c_str())&&ok;
 if(!ok)return false;
 WritePrivateProfileStringW(nullptr,nullptr,nullptr,temp.c_str());
 return MoveFileExW(temp.c_str(),settings.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
void Refresh(){
 visible=book.filter(Utf8(Text(search)),int(SendMessageW(filter,CB_GETCURSEL,0,0)));SendMessageW(servers,LB_RESETCONTENT,0,0);
 for(auto i:visible){const auto& r=book.rows[i];auto line=std::wstring(r.favorite?L"[Favorite] ":L"")+L"\u2066"+Wide(r.endpoint.text())+L"\u2069"+(r.recent?L"  | previously accepted":L"  | saved, not checked");SendMessageW(servers,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(XmpLocale::Translate(line).c_str()));}
}
void Select(){auto index=SendMessageW(servers,LB_GETCURSEL,0,0);if(index>=0&&size_t(index)<visible.size())SetWindowTextW(address,Wide(book.rows[visible[size_t(index)]].endpoint.text()).c_str());}
bool Target(XmpDesktop::Endpoint& out){return XmpDesktop::Parse(Utf8(Text(address)),out);}
void Accepted(const XmpDesktop::Endpoint& endpoint){bool favorite=false;for(const auto& r:book.rows)if(r.endpoint.text()==endpoint.text())favorite=r.favorite;if(book.save(endpoint,favorite,true)){Persist();Refresh();}}
HWND Control(HWND parent,const wchar_t* cls,const wchar_t* text,int id,int x,int y,int w,int h,DWORD style=0){HWND control=CreateWindowExW(wcscmp(cls,L"EDIT")==0?WS_EX_CLIENTEDGE:0,cls,text,WS_CHILD|WS_VISIBLE|style|(wcscmp(cls,L"BUTTON")==0?BS_MULTILINE:0),x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);placements.push_back({control,x,y,w,h,text});return control;}
std::wstring GameStatus(){
 const wchar_t* keys[]={L"Software\\Multi Theft Auto: San Andreas All\\1.7",L"Software\\Multi Theft Auto: San Andreas All\\1.6"};
 for(auto key:keys){HKEY h=nullptr;if(RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_READ,&h)==ERROR_SUCCESS){wchar_t path[32768]{};DWORD bytes=sizeof(path),type=0;LSTATUS result=RegQueryValueExW(h,L"GTA:SA Path",nullptr,&type,reinterpret_cast<BYTE*>(path),&bytes);RegCloseKey(h);if(result==ERROR_SUCCESS&&type==REG_SZ&&bytes<sizeof(path)){DWORD attributes=GetFileAttributesW(path);if(attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&FILE_ATTRIBUTE_DIRECTORY))return L"GTA path registered — use Diagnostics to verify version, files and prerequisites.";}}}
 return L"GTA not detected in current-user MTA registration. Diagnostics checks other registrations; normal bootstrap selects GTA.";
}
void Create(HWND parent){
 font=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 wchar_t local[32768]{};GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);settings=std::wstring(local)+L"\\XMP";CreateDirectoryW(settings.c_str(),nullptr);settings+=L"\\NativeProfile";CreateDirectoryW(settings.c_str(),nullptr);settings+=L"\\desktop.ini";
 XmpLocale::persian=Read(L"profile",L"language")==L"fa";
 Control(parent,L"STATIC",L"XMP  /  MULTIPLAYER",0,20,12,300,26);
 Control(parent,L"BUTTON",L"Real Game Acceptance",114,340,8,235,30,WS_TABSTOP);
 Control(parent,L"BUTTON",L"English / Persian",115,590,8,170,30,WS_TABSTOP);
 Control(parent,L"STATIC",L"Saved destinations — not a live online list. Use Live browser for MTA discovery.",0,20,43,740,25);
 Control(parent,L"STATIC",L"Search saved addresses",0,20,78,220,22);
 search=Control(parent,L"EDIT",L"",101,20,103,492,26,WS_TABSTOP|ES_AUTOHSCROLL);
 filter=Control(parent,L"COMBOBOX",L"",102,524,103,235,130,WS_TABSTOP|CBS_DROPDOWNLIST);
 for(auto s:{L"All saved",L"Favorites",L"Recent accepted connections"})SendMessageW(filter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));SendMessageW(filter,CB_SETCURSEL,0,0);
 servers=Control(parent,L"LISTBOX",L"",103,20,142,739,155,WS_BORDER|WS_VSCROLL|WS_TABSTOP|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT);
 Control(parent,L"STATIC",L"Address / hostname:port (default 22003; no passwords or URI query strings)",0,20,307,739,22);
 address=Control(parent,L"EDIT",L"",104,20,332,492,27,WS_TABSTOP|ES_AUTOHSCROLL);SendMessageW(address,EM_SETLIMITTEXT,260,0);
 Control(parent,L"BUTTON",L"Save / favorite",110,524,331,115,29,WS_TABSTOP);Control(parent,L"BUTTON",L"Remove",111,647,331,112,29,WS_TABSTOP);
 Control(parent,L"STATIC",L"Nickname (MTA accepts 1–22 printable ASCII characters, no spaces)",0,20,371,739,22);
 nickname=Control(parent,L"EDIT",L"",105,20,396,235,27,WS_TABSTOP|ES_AUTOHSCROLL);SendMessageW(nickname,EM_SETLIMITTEXT,22,0);SetWindowTextW(nickname,Read(L"profile",L"nickname").c_str());
 Control(parent,L"BUTTON",L"Save profile / apply",112,268,395,171,29,WS_TABSTOP);
 profileStatus=Control(parent,L"STATIC",L"Local draft. Engine nickname is shown in status after synchronization.",0,450,395,310,43);
 const wchar_t* titles[]={L"Start / focus game",L"Disconnect",L"Stop game",L"Live browser",L"Engine settings",L"In-game XMP menu",L"Connect address"};
 for(int i=0;i<7;++i)Control(parent,L"BUTTON",titles[i],i==6?7:i+1,20+(i%4)*188,450+(i/4)*38,178,30,WS_TABSTOP);
 Control(parent,L"BUTTON",L"Diagnostics / GTA check",113,584,488,178,30,WS_TABSTOP);
 Control(parent,L"STATIC",GameStatus().c_str(),0,20,557,739,24);
 Control(parent,L"STATIC",L"Chat uses the existing game chat (T). Server-defined scoreboard bindings/resources stay unchanged.",0,20,531,739,24);
 for(unsigned i=0;i<64;++i){auto key=L"server"+std::to_wstring(i);auto value=Utf8(Read(L"servers",key.c_str()));auto end=value.find('|');XmpDesktop::Endpoint e;if(end!=std::string::npos&&XmpDesktop::Parse(value.substr(0,end),e)){bool favorite=value.substr(end)=="|1|0"||value.substr(end)=="|1|1";bool recent=value.substr(end)=="|1|1"||value.substr(end)=="|0|1";book.restore(e,favorite,recent);}}
 Refresh();
}
void Resize(int width,int height){
 if(width<=0||height<=0||placements.empty())return;
 const double sx=double(width)/784.0,sy=double(height)/681.0;
 HFONT next=CreateFontW(-std::max(10,int(16*std::min(sx,sy))),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 if(!next)return;
 for(const auto& p:placements){MoveWindow(p.h,int((XmpLocale::persian?784-p.x-p.w:p.x)*sx),int(p.y*sy),std::max(1,int(p.w*sx)),std::max(1,int(p.hgt*sy)),FALSE);SendMessageW(p.h,WM_SETFONT,reinterpret_cast<WPARAM>(next),FALSE);}
 if(font)DeleteObject(font);font=next;
 InvalidateRect(GetParent(address),nullptr,TRUE);
}
void Localize(HWND parent){
 for(const auto& p:placements){
  if(!p.original.empty())SetWindowTextW(p.h,XmpLocale::Translate(p.original).c_str());
  wchar_t cls[32]{};GetClassNameW(p.h,cls,32);
  bool technical=p.h==address||p.h==nickname;
  auto ex=GetWindowLongPtrW(p.h,GWL_EXSTYLE);
  ex&=~(WS_EX_RTLREADING|WS_EX_RIGHT|WS_EX_LEFTSCROLLBAR);
  if(XmpLocale::persian&&!technical)ex|=WS_EX_RTLREADING|WS_EX_RIGHT|WS_EX_LEFTSCROLLBAR;
  SetWindowLongPtrW(p.h,GWL_EXSTYLE,ex);
  if(p.h==search){auto style=GetWindowLongPtrW(p.h,GWL_STYLE);style&=~LONG_PTR(ES_CENTER|ES_RIGHT);if(XmpLocale::persian)style|=ES_RIGHT;SetWindowLongPtrW(p.h,GWL_STYLE,style); }
  if(wcscmp(cls,L"STATIC")==0){auto style=GetWindowLongPtrW(p.h,GWL_STYLE);style&=~SS_TYPEMASK;style|=XmpLocale::persian?SS_RIGHT:SS_LEFT;SetWindowLongPtrW(p.h,GWL_STYLE,style);}
 }
 int selection=int(SendMessageW(filter,CB_GETCURSEL,0,0));SendMessageW(filter,CB_RESETCONTENT,0,0);
 for(auto text:{L"All saved",L"Favorites",L"Recent accepted connections"})SendMessageW(filter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(XmpLocale::Translate(text).c_str()));
 SendMessageW(filter,CB_SETCURSEL,selection<0?0:selection,0);Refresh();
 RECT client{};GetClientRect(parent,&client);Resize(client.right,client.bottom);
}
void Destroy(){if(font){DeleteObject(font);font=nullptr;}}
}
