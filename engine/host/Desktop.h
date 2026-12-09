// XMP native desktop. Event-driven GDI presentation, standard accessible text inputs.
// Actual MTA master/ASE discovery; original authenticated engine owns every game action.
#pragma once
#include "ServerBook.h"
#include "Locale.h"
#include "DiscoveryWin.h"
#include <shellapi.h>
#include <uxtheme.h>
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"uxtheme.lib")
namespace Desktop {
HWND address=nullptr,nickname=nullptr,search=nullptr,filter=nullptr,servers=nullptr,profileStatus=nullptr,sortBox=nullptr,details=nullptr,discoveryStatus=nullptr;
HFONT font=nullptr,titleFont=nullptr,brandFont=nullptr;std::wstring settings;
HBRUSH background=CreateSolidBrush(RGB(12,14,18)),surface=CreateSolidBrush(RGB(23,27,34));
constexpr COLORREF ink=RGB(242,239,232),muted=RGB(150,157,169),gold=RGB(201,169,106);
struct Placement{HWND h;int x,y,w,hgt;std::wstring original;unsigned pages;};std::vector<Placement> placements;
XmpDesktop::Book book;std::vector<unsigned> visible;std::vector<XmpDiscovery::Server> rows,live;
XmpDiscovery::Browser browser;unsigned page=0,buildPages=31;HWND parentWindow=nullptr;bool liveRequested=false;
std::wstring connection=L"Ready to start XMP. A legitimate supported GTA installation is required.";
std::wstring Wide(const std::string& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);if(!n)return L"[invalid UTF-8]";std::wstring w(n,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),w.data(),n);return w;}
std::string Utf8(const std::wstring& w){if(w.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w.data(),int(w.size()),nullptr,0,nullptr,nullptr);std::string s(n,0);if(n)WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w.data(),int(w.size()),s.data(),n,nullptr,nullptr);return s;}
std::wstring Text(HWND h){int n=GetWindowTextLengthW(h);std::wstring s(n+1,0);GetWindowTextW(h,s.data(),n+1);s.resize(n);return s;}
std::wstring T(const wchar_t* en,const wchar_t* fa){return XmpLocale::persian?fa:en;}
std::wstring Read(const wchar_t* section,const wchar_t* key){wchar_t b[1024]{};GetPrivateProfileStringW(section,key,L"",b,1024,settings.c_str());return b;}
bool Persist(){
 // Preserve unknown preferences/sections, including preferences saved by the game.
 auto temp=settings+L".new";DeleteFileW(temp.c_str());if(GetFileAttributesW(settings.c_str())!=INVALID_FILE_ATTRIBUTES&&!CopyFileW(settings.c_str(),temp.c_str(),FALSE))return false;
 WritePrivateProfileStringW(L"servers",nullptr,nullptr,temp.c_str());bool ok=true;
 for(unsigned i=0;i<book.rows.size();++i){const auto& r=book.rows[i];auto key=L"server"+std::to_wstring(i);auto value=Wide(r.endpoint.text())+L"|"+(r.favorite?L"1":L"0")+L"|"+(r.recent?L"1":L"0");ok=WritePrivateProfileStringW(L"servers",key.c_str(),value.c_str(),temp.c_str())&&ok;}
 ok=WritePrivateProfileStringW(L"profile",L"nickname",Text(nickname).c_str(),temp.c_str())&&ok;
 ok=WritePrivateProfileStringW(L"profile",L"language",XmpLocale::persian?L"fa":L"en",temp.c_str())&&ok;
 if(!ok)return false;WritePrivateProfileStringW(nullptr,nullptr,nullptr,temp.c_str());return MoveFileExW(temp.c_str(),settings.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
void Refresh(){
 if(!servers)return;auto selected=Text(address);rows=live;
 for(const auto& saved:book.rows){bool exists=false;for(const auto& row:rows)if(row.endpoint.text()==saved.endpoint.text()){exists=true;break;}if(!exists){XmpDiscovery::Server row;row.endpoint=saved.endpoint;rows.push_back(row);}}
 visible=XmpDiscovery::Filter(rows,Utf8(Text(search)),int(SendMessageW(filter,CB_GETCURSEL,0,0)),int(SendMessageW(sortBox,CB_GETCURSEL,0,0)),book);
 SendMessageW(servers,WM_SETREDRAW,FALSE,0);SendMessageW(servers,LB_RESETCONTENT,0,0);
 for(unsigned i=0;i<visible.size();++i){auto text=Wide(rows[visible[i]].endpoint.text());SendMessageW(servers,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));if(text==selected)SendMessageW(servers,LB_SETCURSEL,i,0);}
 SendMessageW(servers,WM_SETREDRAW,TRUE,0);InvalidateRect(servers,nullptr,TRUE);InvalidateRect(parentWindow,nullptr,FALSE);
}
void Select(){auto index=SendMessageW(servers,LB_GETCURSEL,0,0);if(index<0||size_t(index)>=visible.size())return;const auto& row=rows[visible[size_t(index)]];SetWindowTextW(address,Wide(row.endpoint.text()).c_str());
 auto value=Wide(row.name.empty()?row.endpoint.text():row.name)+L"\r\n"+Wide(row.mode)+L"  /  "+Wide(row.map)+L"  |  "+Wide(row.version);
 if(row.password)value+=T(L"  |  Password required (engine prompt)",L"  |  \u0631\u0645\u0632 \u0639\u0628\u0648\u0631 \u062f\u0631 \u067e\u0646\u062c\u0631\u0647\u0654 \u0627\u0635\u0644\u06cc \u0645\u0648\u062a\u0648\u0631");SetWindowTextW(details,value.c_str());}
bool Target(XmpDesktop::Endpoint& out){return XmpDesktop::Parse(Utf8(Text(address)),out);}
void Accepted(const XmpDesktop::Endpoint& endpoint){bool favorite=false;for(const auto& r:book.rows)if(r.endpoint.text()==endpoint.text())favorite=r.favorite;if(book.save(endpoint,favorite,true)){Persist();Refresh();}}
HWND Control(HWND parent,const wchar_t* cls,const wchar_t* text,int id,int x,int y,int w,int h,DWORD style=0){
 bool button=wcscmp(cls,L"BUTTON")==0,list=wcscmp(cls,L"LISTBOX")==0;
 if(button)style=(style&~BS_TYPEMASK)|BS_OWNERDRAW;if(list)style|=LBS_OWNERDRAWFIXED|LBS_HASSTRINGS;
 HWND control=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
 SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);if(list)SendMessageW(control,LB_SETITEMHEIGHT,0,52);
 SetWindowTheme(control,L"DarkMode_Explorer",nullptr);placements.push_back({control,x,y,w,h,text,buildPages});return control;
}
void Resize(int width,int height){
 if(width<=0||height<=0||placements.empty())return;double sx=double(width)/1100,sy=double(height)/760;
 auto next=CreateFontW(-std::max(11,int(15*std::min(sx,sy))),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");if(!next)return;
 for(const auto& p:placements){int x=XmpLocale::persian?1100-p.x-p.w:p.x;MoveWindow(p.h,int(x*sx),int(p.y*sy),std::max(1,int(p.w*sx)),std::max(1,int(p.hgt*sy)),TRUE);SendMessageW(p.h,WM_SETFONT,reinterpret_cast<WPARAM>(next),FALSE);}
 if(font)DeleteObject(font);font=next;SendMessageW(servers,LB_SETITEMHEIGHT,0,std::max(36,int(52*sy)));InvalidateRect(parentWindow,nullptr,TRUE);
}
void Localize(HWND parent){
 for(const auto& p:placements){if(!p.original.empty())SetWindowTextW(p.h,XmpLocale::Translate(p.original).c_str());wchar_t cls[32]{};GetClassNameW(p.h,cls,32);bool technical=p.h==address||p.h==nickname;auto ex=GetWindowLongPtrW(p.h,GWL_EXSTYLE);ex&=~(WS_EX_RTLREADING|WS_EX_RIGHT|WS_EX_LEFTSCROLLBAR);if(XmpLocale::persian&&!technical)ex|=WS_EX_RTLREADING|WS_EX_RIGHT|WS_EX_LEFTSCROLLBAR;SetWindowLongPtrW(p.h,GWL_EXSTYLE,ex);
  if(p.h==search){auto style=GetWindowLongPtrW(p.h,GWL_STYLE);style&=~LONG_PTR(ES_CENTER|ES_RIGHT);if(XmpLocale::persian)style|=ES_RIGHT;SetWindowLongPtrW(p.h,GWL_STYLE,style);}
  if(wcscmp(cls,L"STATIC")==0){auto style=GetWindowLongPtrW(p.h,GWL_STYLE);style&=~SS_TYPEMASK;style|=XmpLocale::persian?SS_RIGHT:SS_LEFT;SetWindowLongPtrW(p.h,GWL_STYLE,style);}}
 const wchar_t* navEn[]={L"Home",L"Servers",L"Profile",L"Settings",L"Library"};const wchar_t* navFa[]={L"\u062e\u0627\u0646\u0647",L"\u0633\u0631\u0648\u0631\u0647\u0627",L"\u0646\u0645\u0627\u06cc\u0647",L"\u062a\u0646\u0638\u06cc\u0645\u0627\u062a",L"\u06a9\u062a\u0627\u0628\u062e\u0627\u0646\u0647"};for(unsigned i=0;i<5;++i)SetWindowTextW(GetDlgItem(parent,200+i),XmpLocale::persian?navFa[i]:navEn[i]);
 int selection=int(SendMessageW(filter,CB_GETCURSEL,0,0));SendMessageW(filter,CB_RESETCONTENT,0,0);
 const wchar_t* fEn[]={L"All servers",L"Favorites",L"Recent",L"Has players",L"Available slots",L"No password"};const wchar_t* fFa[]={L"\u0647\u0645\u0647\u0654 \u0633\u0631\u0648\u0631\u0647\u0627",L"\u0639\u0644\u0627\u0642\u0647\u200c\u0645\u0646\u062f\u06cc\u200c\u0647\u0627",L"\u0627\u062e\u06cc\u0631",L"\u062f\u0627\u0631\u0627\u06cc \u0628\u0627\u0632\u06cc\u06a9\u0646",L"\u0638\u0631\u0641\u06cc\u062a \u0622\u0632\u0627\u062f",L"\u0628\u062f\u0648\u0646 \u0631\u0645\u0632"};for(unsigned i=0;i<6;++i)SendMessageW(filter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(XmpLocale::persian?fFa[i]:fEn[i]));SendMessageW(filter,CB_SETCURSEL,selection<0?0:selection,0);
 int sort=int(SendMessageW(sortBox,CB_GETCURSEL,0,0));SendMessageW(sortBox,CB_RESETCONTENT,0,0);for(auto s:{T(L"Name",L"\u0646\u0627\u0645"),T(L"Players",L"\u0628\u0627\u0632\u06cc\u06a9\u0646\u0627\u0646"),T(L"Ping",L"\u062a\u0623\u062e\u06cc\u0631")})SendMessageW(sortBox,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));SendMessageW(sortBox,CB_SETCURSEL,sort<0?1:sort,0);
 Refresh();RECT client{};GetClientRect(parent,&client);Resize(client.right,client.bottom);
}
void Navigate(unsigned next){if(next>4)return;page=next;for(const auto& p:placements)ShowWindow(p.h,(p.pages&(1u<<page))?SW_SHOW:SW_HIDE);if(page!=1)browser.Pause();InvalidateRect(parentWindow,nullptr,TRUE);HWND focus=GetDlgItem(parentWindow,200+page);SetFocus(focus);}
void StartDiscovery(){liveRequested=true;SetWindowTextW(discoveryStatus,T(L"Contacting the MTA master\u2026",L"\u062f\u0631 \u062d\u0627\u0644 \u062f\u0631\u06cc\u0627\u0641\u062a \u0641\u0647\u0631\u0633\u062a \u0627\u0635\u0644\u06cc MTA\u2026").c_str());browser.Refresh(parentWindow);}
void DiscoveryComplete(){std::string message;browser.Read(live,message);SetWindowTextW(discoveryStatus,Wide(message).c_str());EnableWindow(GetDlgItem(parentWindow,120),!browser.Busy());Refresh();}
void ReconcileProfile(){auto language=Read(L"profile",L"language");bool changed=(language==L"fa")!=XmpLocale::persian;if(changed){XmpLocale::persian=language==L"fa";Localize(parentWindow);}auto nick=Read(L"profile",L"nickname");if(!nick.empty()&&GetFocus()!=nickname)SetWindowTextW(nickname,nick.c_str());}
void Create(HWND parent){
 parentWindow=parent;font=CreateFontW(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");titleFont=CreateFontW(-34,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");brandFont=CreateFontW(-48,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 wchar_t local[32768]{};GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);settings=std::wstring(local)+L"\\XMP";CreateDirectoryW(settings.c_str(),nullptr);settings+=L"\\NativeProfile";CreateDirectoryW(settings.c_str(),nullptr);settings+=L"\\desktop.ini";XmpLocale::persian=Read(L"profile",L"language")==L"fa";
 buildPages=31;for(int i=0;i<5;++i)Control(parent,L"BUTTON",L"",200+i,20,152+i*54,154,42,WS_TABSTOP);Control(parent,L"BUTTON",L"English / Persian",115,20,650,154,36,WS_TABSTOP);
 buildPages=1;Control(parent,L"BUTTON",L"Explore servers",205,236,314,220,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Start / focus game",1,472,314,220,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Recent destinations",206,236,558,250,42,WS_TABSTOP);
 buildPages=2;search=Control(parent,L"EDIT",L"",101,236,160,430,32,WS_TABSTOP|ES_AUTOHSCROLL);filter=Control(parent,L"COMBOBOX",L"",102,680,160,182,220,WS_TABSTOP|CBS_DROPDOWNLIST);sortBox=Control(parent,L"COMBOBOX",L"",121,876,160,180,180,WS_TABSTOP|CBS_DROPDOWNLIST);
 servers=Control(parent,L"LISTBOX",L"",103,236,230,820,265,WS_VSCROLL|WS_TABSTOP|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT);discoveryStatus=Control(parent,L"STATIC",L"Refresh to discover live MTA servers. Saved addresses remain available offline.",0,236,200,820,24);
 details=Control(parent,L"STATIC",L"Select a server to see its reported mode, map and version.",0,236,507,820,45);
 address=Control(parent,L"EDIT",L"",104,236,567,480,32,WS_TABSTOP|ES_AUTOHSCROLL);SendMessageW(address,EM_SETLIMITTEXT,260,0);
 Control(parent,L"BUTTON",L"Connect address",7,732,564,154,40,WS_TABSTOP);Control(parent,L"BUTTON",L"Save / favorite",110,900,564,156,40,WS_TABSTOP);Control(parent,L"BUTTON",L"Refresh servers",120,236,624,180,36,WS_TABSTOP);Control(parent,L"BUTTON",L"Remove saved",111,430,624,160,36,WS_TABSTOP);Control(parent,L"BUTTON",L"Engine browser",4,876,624,180,36,WS_TABSTOP);
 buildPages=4;Control(parent,L"STATIC",L"Nickname (1\u201322 printable ASCII characters; no spaces)",0,236,176,780,28);nickname=Control(parent,L"EDIT",L"",105,236,224,500,36,WS_TABSTOP|ES_AUTOHSCROLL);SendMessageW(nickname,EM_SETLIMITTEXT,22,0);SetWindowTextW(nickname,Read(L"profile",L"nickname").c_str());Control(parent,L"BUTTON",L"Save profile / apply",112,236,282,230,42,WS_TABSTOP);profileStatus=Control(parent,L"STATIC",L"Local draft. Engine nickname is shown in status after synchronization.",0,236,350,780,58);
 buildPages=8;Control(parent,L"STATIC",L"Graphics, audio, controls and gameplay use the real engine settings. No duplicate sliders or cosmetic performance options.",0,236,168,780,68);Control(parent,L"BUTTON",L"Engine settings",5,236,258,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"In-game XMP menu",6,508,258,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Disconnect",2,236,348,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Stop game",3,508,348,250,44,WS_TABSTOP);
 buildPages=16;Control(parent,L"STATIC",L"Runtime integrity, offline repair and release downloads. Game resource transfers are managed by the MTA engine and shown in the session status.",0,236,168,780,70);
 Control(parent,L"BUTTON",L"Verify installation",122,236,266,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Repair installation",123,508,266,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Beta downloads",124,236,330,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Diagnostics / GTA check",113,508,330,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Real Game Acceptance",114,236,422,250,44,WS_TABSTOP);Control(parent,L"BUTTON",L"Open user data",125,508,422,250,44,WS_TABSTOP);
 for(unsigned i=0;i<64;++i){auto key=L"server"+std::to_wstring(i);auto value=Utf8(Read(L"servers",key.c_str()));auto end=value.find('|');XmpDesktop::Endpoint e;if(end!=std::string::npos&&XmpDesktop::Parse(value.substr(0,end),e)){bool favorite=value.substr(end)=="|1|0"||value.substr(end)=="|1|1";bool recent=value.substr(end)=="|1|1"||value.substr(end)=="|0|1";book.restore(e,favorite,recent);}}
 buildPages=31;Localize(parent);Navigate(0);
}
void Fill(HDC dc,RECT r,COLORREF color){auto b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);}
void DrawTextLine(HDC dc,std::wstring text,RECT r,COLORREF color,HFONT f,UINT flags=DT_LEFT){auto old=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);DrawTextW(dc,text.c_str(),int(text.size()),&r,flags|DT_NOPREFIX|DT_END_ELLIPSIS);SelectObject(dc,old);}
void Paint(HWND h,HDC dc){RECT c{};GetClientRect(h,&c);FillRect(dc,&c,background);double sx=double(c.right)/1100,sy=double(c.bottom)/760;
 auto area=[&](int x,int y,int w,int height){if(XmpLocale::persian)x=1100-x-w;return RECT{int(x*sx),int(y*sy),int((x+w)*sx),int((y+height)*sy)};};
 auto text=[&](const std::wstring& value,int x,int y,int w,int height,COLORREF color,HFONT f){DrawTextLine(dc,value,area(x,y,w,height),color,f,XmpLocale::persian?DT_RIGHT|DT_RTLREADING:DT_LEFT);};
 Fill(dc,area(0,0,194,760),RGB(17,20,25));Fill(dc,area(194,0,1,760),RGB(40,44,50));text(L"XMP",22,30,155,64,gold,brandFont);text(L"MULTIPLAYER",24,96,150,22,muted,font);text(L"NATIVE / BETA",24,704,150,22,muted,font);
 const auto title=page==0?T(L"Your next session starts here.",L"\u062c\u0644\u0633\u0647\u0654 \u0628\u0639\u062f\u06cc \u0627\u0632 \u0627\u06cc\u0646\u062c\u0627 \u0634\u0631\u0648\u0639 \u0645\u06cc\u200c\u0634\u0648\u062f."):page==1?T(L"Find your community.",L"\u062c\u0627\u0645\u0639\u0647\u0654 \u062e\u0648\u062f \u0631\u0627 \u067e\u06cc\u062f\u0627 \u06a9\u0646\u06cc\u062f."):page==2?T(L"Make your name.",L"\u0628\u0627 \u0646\u0627\u0645 \u062e\u0648\u062f\u062a\u0627\u0646 \u0628\u0627\u0632\u06cc \u06a9\u0646\u06cc\u062f."):page==3?T(L"Play your way.",L"\u0628\u0647 \u0633\u0628\u06a9 \u062e\u0648\u062f\u062a\u0627\u0646 \u0628\u0627\u0632\u06cc \u06a9\u0646\u06cc\u062f."):T(L"Keep XMP ready.",L"XMP \u0631\u0627 \u0622\u0645\u0627\u062f\u0647 \u0646\u06af\u0647 \u062f\u0627\u0631\u06cc\u062f.");
 text(title,236,34,820,57,ink,titleFont);text(T(L"XMP  /  SAN ANDREAS MULTIPLAYER",L"XMP  /  \u0633\u0646 \u0622\u0646\u062f\u0631\u06cc\u0627\u0633 \u0686\u0646\u062f\u0646\u0641\u0631\u0647"),236,105,820,24,gold,font);
 if(page==0){Fill(dc,area(218,152,856,236),RGB(23,27,34));Fill(dc,area(218,152,4,236),gold);text(T(L"One client. Your communities.",L"\u06cc\u06a9 \u06a9\u0644\u0627\u06cc\u0646\u062a\u061b \u062c\u0627\u0645\u0639\u0647\u200c\u0647\u0627\u06cc \u0634\u0645\u0627."),236,178,800,55,ink,titleFont);text(T(L"Discover MTA-compatible servers. Join with your profile.",L"\u0633\u0631\u0648\u0631\u0647\u0627\u06cc \u0633\u0627\u0632\u06af\u0627\u0631 \u0628\u0627 MTA \u0631\u0627 \u067e\u06cc\u062f\u0627 \u06a9\u0646\u06cc\u062f\u061b \u0628\u0627 \u0646\u0645\u0627\u06cc\u0647\u0654 \u062e\u0648\u062f \u0648\u0627\u0631\u062f \u0634\u0648\u06cc\u062f."),236,249,800,30,muted,font);
 Fill(dc,area(218,414,856,212),RGB(20,24,30));auto count=std::count_if(book.rows.begin(),book.rows.end(),[](const XmpDesktop::Saved& s){return s.favorite;});text(std::to_wstring(count)+T(L" favorites",L" \u0639\u0644\u0627\u0642\u0647\u200c\u0645\u0646\u062f\u06cc"),236,440,350,40,gold,titleFont);text(std::to_wstring(book.rows.size())+T(L" saved destinations",L" \u0646\u0634\u0627\u0646\u06cc \u0630\u062e\u06cc\u0631\u0647\u200c\u0634\u062f\u0647"),640,440,390,40,ink,titleFont);
 text(T(L"Real servers. No promoted listings or invented statistics.",L"\u0633\u0631\u0648\u0631 \u0648\u0627\u0642\u0639\u06cc\u061b \u0628\u062f\u0648\u0646 \u0622\u0645\u0627\u0631 \u06cc\u0627 \u0641\u0647\u0631\u0633\u062a \u0633\u0627\u062e\u062a\u06af\u06cc."),236,508,800,26,muted,font);}
 if(page==1&&visible.empty())text(T(L"No matching servers. Refresh or enter an address below.",L"\u0633\u0631\u0648\u0631\u06cc \u06cc\u0627\u0641\u062a \u0646\u0634\u062f\u061b \u062a\u0627\u0632\u0647\u200c\u0633\u0627\u0632\u06cc \u06a9\u0646\u06cc\u062f \u06cc\u0627 \u0646\u0634\u0627\u0646\u06cc \u0631\u0627 \u0648\u0627\u0631\u062f \u06a9\u0646\u06cc\u062f."),254,320,780,60,muted,font);
 Fill(dc,area(218,695,856,1),RGB(49,53,60));
}
bool DrawItem(DRAWITEMSTRUCT* d){if(d->CtlType==ODT_BUTTON){bool selected=d->CtlID>=200&&d->CtlID<205&&d->CtlID-200==page;bool primary=d->CtlID==7||d->CtlID==205;auto color=(d->itemState&ODS_SELECTED)?RGB(73,65,47):(selected||primary)?gold:RGB(30,35,43);Fill(d->hDC,d->rcItem,color);auto r=d->rcItem;r.left+=8;r.right-=8;auto text=Text(d->hwndItem);DrawTextLine(d->hDC,text,r,!(d->itemState&ODS_DISABLED)?((selected||primary)?RGB(16,18,22):ink):muted,font,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(d->itemState&ODS_FOCUS){auto focus=d->rcItem;InflateRect(&focus,-3,-3);DrawFocusRect(d->hDC,&focus);}return true;}
 if(d->CtlType==ODT_LISTBOX){if(d->itemID==UINT(-1)||d->itemID>=visible.size())return true;const auto& s=rows[visible[d->itemID]];bool selected=(d->itemState&ODS_SELECTED)!=0;Fill(d->hDC,d->rcItem,selected?RGB(53,48,38):(d->itemID%2?RGB(21,25,31):RGB(25,29,36)));auto r=d->rcItem;int w=r.right-r.left;auto a=r;a.left+=12;a.top+=5;a.right=r.left+int(w*.61);a.bottom=r.top+(r.bottom-r.top)/2+4;DrawTextLine(d->hDC,Wide(s.name.empty()?s.endpoint.text():s.name),a,selected?gold:ink,font,DT_SINGLELINE|(XmpLocale::persian?DT_RTLREADING:0));a.top=a.bottom-1;a.bottom=r.bottom-3;DrawTextLine(d->hDC,Wide(s.endpoint.text()+"  /  "+s.mode),a,muted,font,DT_SINGLELINE);
 auto b=r;b.left=r.left+int(w*.63);b.right=r.left+int(w*.84);auto counts=s.players<0?L"\u2014":std::to_wstring(s.players)+L" / "+(s.capacity<0?L"\u2014":std::to_wstring(s.capacity));DrawTextLine(d->hDC,counts,b,ink,font,DT_VCENTER|DT_SINGLELINE);b.left=b.right;b.right=r.right-8;DrawTextLine(d->hDC,s.ping<0?L"\u2014":std::to_wstring(s.ping)+L" ms",b,muted,font,DT_VCENTER|DT_SINGLELINE);return true;}return false;}
HBRUSH Color(HDC dc,HWND control){SetTextColor(dc,control==profileStatus?gold:ink);SetBkColor(dc,RGB(23,27,34));return surface;}
void Destroy(){browser.Stop();if(font)DeleteObject(font);if(titleFont)DeleteObject(titleFont);if(brandFont)DeleteObject(brandFont);DeleteObject(background);DeleteObject(surface);}
}
