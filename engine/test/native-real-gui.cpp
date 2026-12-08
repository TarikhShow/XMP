// Production Menu.cpp + actual pinned cgui.dll/SDK + real D3D9 device.
// ONLY CCore, browser/settings/network/player services in real-gui/StdInc.h are STUBS.
// No GTA, physical input, server or screenshot/pixel acceptance claim.
#include <cassert>
#include <iostream>
#include <fstream>
#include "real-gui/StdInc.h"
#include <dbghelp.h>
#include "../native/Menu.cpp"
namespace XmpNative {
static Coordinator authority;
const Coordinator& Lifecycle(){return authority;}
void RequestDisconnect(){authority.observe(Event::DisconnectRequested);}
bool RequestShutdown(){return authority.observe(Event::ShutdownRequested)==Outcome::Applied;}
}
LONG WINAPI TestCrash(EXCEPTION_POINTERS* failure){
 auto process=GetCurrentProcess();SymInitialize(process,nullptr,TRUE);
 CONTEXT context=*failure->ContextRecord;STACKFRAME64 frame{};
 frame.AddrPC={context.Eip,0,AddrModeFlat};frame.AddrFrame={context.Ebp,0,AddrModeFlat};frame.AddrStack={context.Esp,0,AddrModeFlat};
 std::cerr<<"FAIL native test exception "<<std::hex<<failure->ExceptionRecord->ExceptionCode<<"\n";
 for(unsigned i=0;i<16;++i){
  char storage[sizeof(SYMBOL_INFO)+MAX_SYM_NAME]{};auto* symbol=reinterpret_cast<SYMBOL_INFO*>(storage);symbol->SizeOfStruct=sizeof(SYMBOL_INFO);symbol->MaxNameLen=MAX_SYM_NAME;DWORD64 displacement=0;
  if(SymFromAddr(process,frame.AddrPC.Offset,&displacement,symbol))std::cerr<<symbol->Name<<"+"<<displacement<<"\n";
  else {IMAGEHLP_MODULE64 module{};module.SizeOfStruct=sizeof(module);if(SymGetModuleInfo64(process,frame.AddrPC.Offset,&module))std::cerr<<module.ModuleName<<"+"<<frame.AddrPC.Offset-module.BaseOfImage<<"\n";}
  IMAGEHLP_LINE64 line{};line.SizeOfStruct=sizeof(line);DWORD lineOffset=0;if(SymGetLineFromAddr64(process,frame.AddrPC.Offset,&lineOffset,&line))std::cerr<<"test source line "<<std::dec<<line.LineNumber<<std::hex<<"\n";
  if(!StackWalk64(IMAGE_FILE_MACHINE_I386,process,GetCurrentThread(),&frame,&context,nullptr,SymFunctionTableAccess64,SymGetModuleBase64,nullptr))break;
 }
 return EXCEPTION_EXECUTE_HANDLER;
}
int RunActualGUI(){
 using namespace XmpNative;
 std::cout<<std::unitbuf;SetUnhandledExceptionFilter(TestCrash);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 auto window=CreateWindowExW(0,L"STATIC",L"XMP actual CEGUI test (NOT GTA)",WS_OVERLAPPEDWINDOW,0,0,640,480,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 assert(window);
 auto* d3d=Direct3DCreate9(D3D_SDK_VERSION);assert(d3d);
 D3DPRESENT_PARAMETERS pp{};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=window;pp.BackBufferWidth=640;pp.BackBufferHeight=480;pp.BackBufferFormat=D3DFMT_UNKNOWN;
 IDirect3DDevice9* device=nullptr;const char* deviceKind="HAL";
 auto hr=d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&device);
 if(FAILED(hr)){deviceKind="REF";hr=d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_REF,window,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&device);}
 if(FAILED(hr)){deviceKind="NULLREF";hr=d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_NULLREF,window,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&device);}
 if(FAILED(hr)){std::cerr<<"BLOCKED: D3D9 device unavailable HRESULT="<<std::hex<<hr<<"\n";return 2;}
 std::cout<<"D3D9 device "<<deviceKind<<" ready\n";
 // cgui normally learns its absolute install root from core/loader registration.
 // Replace ONLY that process's registry view, using a volatile HKCU test hive.
 // Never edit a real MTA registration. Preserve the machine's font map in the fixture.
 struct InstallRootFixture {
  HKEY root=nullptr;std::wstring path;
  InstallRootFixture(){
   path=L"Software\\XMP\\CEGUI-test-"+std::to_wstring(GetCurrentProcessId());
   assert(RegCreateKeyExW(HKEY_CURRENT_USER,path.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&root,nullptr)==ERROR_SUCCESS);
   HKEY original=nullptr,fonts=nullptr;
   if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts",0,KEY_READ,&original)==ERROR_SUCCESS){
    assert(RegCreateKeyExW(root,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts",0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&fonts,nullptr)==ERROR_SUCCESS);
    assert(RegCopyTreeW(original,nullptr,fonts)==ERROR_SUCCESS);RegCloseKey(fonts);RegCloseKey(original);
   }
   HKEY install=nullptr;assert(RegCreateKeyExW(root,L"Software\\Multi Theft Auto: San Andreas All\\1.7",0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&install,nullptr)==ERROR_SUCCESS);
   wchar_t directory[32768]{};assert(GetCurrentDirectoryW(32768,directory));
   assert(RegSetValueExW(install,L"Last Run Location",0,REG_SZ,reinterpret_cast<const BYTE*>(directory),DWORD((wcslen(directory)+1)*sizeof(wchar_t)))==ERROR_SUCCESS);RegCloseKey(install);
   assert(RegOverridePredefKey(HKEY_LOCAL_MACHINE,root)==ERROR_SUCCESS);
  }
  ~InstallRootFixture(){RegOverridePredefKey(HKEY_LOCAL_MACHINE,nullptr);RegCloseKey(root);RegDeleteTreeW(HKEY_CURRENT_USER,path.c_str());}
 } installRootFixture;
 auto dll=LoadLibraryW(L"mta\\cgui.dll");if(!dll){std::cerr<<"cgui load failed "<<GetLastError()<<"\n";return 3;}
 using Init=CGUI* (__cdecl*)(IDirect3DDevice9*);
 auto init=reinterpret_cast<Init>(GetProcAddress(dll,"InitGUIInterface"));assert(init);
 auto& core=CCore::GetSingleton();std::cout<<"cgui init starting\n";core.gui=init(device);assert(core.gui);std::cout<<"cgui init complete; skin starting\n";core.gui->SetSkin("Default 2023");std::cout<<"skin loaded\n";core.gui->SetBidiEnabled(true);
 authority.observe(Event::Start);authority.observe(Event::Initialize);authority.observe(Event::EngineReady);
 auto draw=[&](){device->Clear(0,nullptr,D3DCLEAR_TARGET,0xff102030,1.0f,0);assert(SUCCEEDED(device->BeginScene()));core.gui->Draw();device->EndScene();};
 auto contained=[&](CGUIElement* e){const auto p=e->GetPosition(),s=e->GetSize(),w=menu.window->GetSize();assert(p.fX>=0&&p.fY>=0&&p.fX+s.fX<=w.fX+1&&p.fY+s.fY<=w.fY+1);};
 XmpNative::CreateMenu();core.mod.loaded=false;assert(OpenMenu());assert(core.multiplayer.disabled);
 for(bool fa:{false,true}){
  core.vars.locale=fa?"fa_IR":"en_US";menu.refresh();draw();
  assert(menu.rtl==fa);assert(menu.status->GetHorizontalAlign()==(fa?CGUI_ALIGN_RIGHT:CGUI_ALIGN_LEFT));
  for(auto* e:{static_cast<CGUIElement*>(menu.status),static_cast<CGUIElement*>(menu.players),static_cast<CGUIElement*>(menu.languageButton),static_cast<CGUIElement*>(menu.quit)})contained(e);
  for(auto* b:{menu.settingsButton,menu.chatButton,menu.back,menu.prev,menu.leave,menu.nextButton,menu.browse,menu.quit,menu.languageButton}){
   contained(b);assert(core.gui->GetTextExtent(b->GetText().c_str(),b->GetFont().c_str())+8<=b->GetSize().fX);
  }
 }
 // Verify actual non-background render-target pixels when the device supports readback.
 // This is a standalone renderer test, NOT evidence of GTA composition or Persian readability.
 IDirect3DSurface9 *target=nullptr,*readback=nullptr;
 bool pixelEvidence=false;
 if(std::string(deviceKind)!="NULLREF"&&SUCCEEDED(device->GetRenderTarget(0,&target))){
  D3DSURFACE_DESC desc{};target->GetDesc(&desc);
  if((desc.Format==D3DFMT_X8R8G8B8||desc.Format==D3DFMT_A8R8G8B8)&&SUCCEEDED(device->CreateOffscreenPlainSurface(desc.Width,desc.Height,desc.Format,D3DPOOL_SYSTEMMEM,&readback,nullptr))&&SUCCEEDED(device->GetRenderTargetData(target,readback))){
   D3DLOCKED_RECT lock{};
   if(SUCCEEDED(readback->LockRect(&lock,nullptr,D3DLOCK_READONLY))){
    unsigned changed=0;std::vector<unsigned> pixels(desc.Width*desc.Height);
    for(unsigned y=0;y<desc.Height;++y){auto* row=reinterpret_cast<const unsigned*>(static_cast<const char*>(lock.pBits)+y*lock.Pitch);for(unsigned x=0;x<desc.Width;++x){pixels[(desc.Height-1-y)*desc.Width+x]=row[x];if((row[x]&0xffffff)!=0x102030)++changed;}}
    readback->UnlockRect();assert(changed>100);pixelEvidence=true;
    BITMAPFILEHEADER file{};BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=desc.Width;info.biHeight=desc.Height;info.biPlanes=1;info.biBitCount=32;info.biSizeImage=unsigned(pixels.size()*4);file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);file.bfSize=file.bfOffBits+info.biSizeImage;
    std::ofstream image("real-gui-STANDALONE-NOT-GTA.bmp",std::ios::binary);image.write(reinterpret_cast<char*>(&file),sizeof(file));image.write(reinterpret_cast<char*>(&info),sizeof(info));image.write(reinterpret_cast<char*>(pixels.data()),info.biSizeImage);assert(image.good());
   }
  }
 }
 if(readback)readback->Release();if(target)target->Release();
 std::cout<<(pixelEvidence?"PASS":"BLOCKED")<<" standalone render-target pixel readback; NOT GTA composition/readability.\n";
 std::cout<<"language request/rebuild starting\n";menu.language(nullptr);assert(!menu.rtl);assert(menu.settingsButton->GetText()==Text_settings(false));
 DestroyMenu();core.gui->Cleanup();std::cout<<"old menu destroyed; native GUI cleanup complete\n";XmpNative::CreateMenu();std::cout<<"new menu created\n";RefreshMenu();assert(MenuVisible());draw();
 std::cout<<"menu rebuilt\n";
 // Real CEGUI callback dispatch: no direct invocation of the button handler.
 const auto root=menu.window->GetPosition(),pos=menu.browse->GetPosition(),size=menu.browse->GetSize();
 std::cout<<"inject mouse position\n";core.gui->ProcessMouseInput(CGUI_MI_MOUSEPOS,unsigned(root.fX+pos.fX+size.fX/2),unsigned(root.fY+pos.fY+size.fY/2));
 std::cout<<"inject mouse click\n";core.gui->ProcessMouseInput(CGUI_MI_MOUSEDOWN,0,0,LeftButton);core.gui->ProcessMouseInput(CGUI_MI_MOUSEUP,0,0,LeftButton);
 std::cout<<"click dispatched\n";assert(core.local.main.browser.visible);assert(!MenuVisible());
 core.local.main.browser.visible=false;core.local.main.question.visible=true;RefreshMenu();assert(!MenuVisible());assert(handoff);
 core.local.main.question.visible=false;RefreshMenu();assert(MenuVisible());std::cout<<"browser returned; quit focus starting\n";
 menu.quit->Activate();std::cout<<"quit focused\n";assert(HandleMenuInput(WM_KEYDOWN,VK_RETURN,0));assert(menu.quitArmed);
 for(int i=0;i<8;++i)assert(HandleMenuInput(WM_KEYDOWN,VK_RETURN,0x40000000));
 assert(!Lifecycle().shutdownRequested());assert(HandleMenuInput(WM_KEYUP,VK_RETURN,0));CloseMenu();assert(OpenMenu());
 assert(HandleMenuInput(WM_KEYDOWN,VK_TAB,0));assert(menu.keyboard==6);assert(HandleMenuInput(WM_KEYUP,VK_TAB,0));
 assert(HandleMenuInput(WM_KEYDOWN,VK_RETURN,0));assert(core.local.main.browser.visible);assert(HandleMenuInput(WM_KEYUP,VK_RETURN,0));core.local.main.browser.visible=false;RefreshMenu();assert(MenuVisible());
 authority.observe(Event::ConnectRequested);RefreshMenu();core.mod.loaded=true;
 authority.observe(Event::Accepted);authority.observe(Event::ResourcesStarted);core.mod.transferring=true;core.mod.downloaded=7;core.mod.downloadTotal=9;menu.refresh();draw();assert(menu.progress->GetText().find("7 / 9")!=std::string::npos);
 RequestDisconnect();RefreshMenu();assert(!MenuVisible());authority.observe(Event::Disconnected);core.mod.loaded=false;assert(OpenMenu());assert(menu.progress->GetText().empty());assert(menu.offset==0);
 authority.observe(Event::ConnectRequested);authority.observe(Event::Accepted);authority.observe(Event::ResourcesStarted);core.mod.loaded=true;core.mod.transferring=true;menu.refresh();
 authority.observe(Event::EngineError);menu.refresh();assert(menu.progress->GetText().empty());
 std::cout<<"resource failure: reading actual memo\n";
 std::string actualRoster=menu.players->GetText();
 // Native CEGUI MultiLineEditbox canonicalizes text with one terminal newline.
 if(!actualRoster.empty()&&actualRoster.back()=='\n')actualRoster.pop_back();
 if(!actualRoster.empty()&&actualRoster.back()=='\r')actualRoster.pop_back();
 const std::string expectedRoster=Text_unavailable(menu.rtl);
 std::cout<<"resource failure memo bytes="<<actualRoster.size()<<" expected="<<expectedRoster.size()<<"\n";
 assert(actualRoster==expectedRoster);
 authority.observe(Event::Disconnected);core.mod.loaded=false;assert(OpenMenu());
 authority.observe(Event::ConnectRequested);authority.observe(Event::Rejected);menu.refresh();draw();assert(menu.browse->IsEnabled());
 authority.observe(Event::ConnectRequested);authority.observe(Event::Accepted);authority.observe(Event::GameplayVerified);core.mod.loaded=true;
 core.mod.client.names={"Latin","\xd8\xa8\xd8\xa7\xd8\xb2\xdb\x8c\xda\xa9\xd9\x86 Latin 42"};menu.refresh();draw();assert(menu.players->GetText().find("Latin")!=std::string::npos);
 menu.language(nullptr);assert(menu.rtl);draw();menu.language(nullptr);assert(!menu.rtl);draw();
 for(int i=0;i<20;++i){assert(HandleMenuInput(WM_KEYDOWN,VK_ESCAPE,0));
  assert(HandleMenuInput(WM_KEYDOWN,VK_ESCAPE,0x40000000));assert(HandleMenuInput(WM_CHAR,VK_ESCAPE,0));assert(HandleMenuInput(WM_KEYUP,VK_ESCAPE,0));assert(!core.multiplayer.disabled);assert(OpenMenu());assert(core.multiplayer.disabled);draw();}
 core.focused=false;RefreshMenu();assert(!MenuVisible());assert(!core.multiplayer.disabled);core.focused=true;
 RequestShutdown();DestroyMenu();RefreshMenu();assert(!MenuVisible());
 FreeLibrary(dll);device->Release();d3d->Release();DestroyWindow(window);
 std::cout<<"PASS actual pinned cgui.dll/CEGUI widgets, SDK callbacks, bilingual bounds/font extents, device draw API ("<<deviceKind<<"), production Menu.cpp. STUB engine/browser/network/roster. NOT GTA or pixels/input/delivery acceptance.\n";
 return 0;
}

int main(){
 try{return RunActualGUI();}
 catch(const char* message){std::cerr<<"FAIL actual GUI exception: "<<message<<"\n";return 4;}
 catch(const std::exception& error){std::cerr<<"FAIL actual GUI exception: "<<error.what()<<"\n";return 4;}
 catch(...){std::cerr<<"FAIL unhandled actual GUI exception (see CEGUI.log)\n";return 4;}
}
