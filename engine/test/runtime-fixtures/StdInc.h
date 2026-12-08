// SIMULATED MTA facade for compiling/executing the actual Runtime.cpp on Windows.
#pragma once
#include <windows.h>
#include <string>
#include <cstring>
#include <cassert>
struct SString:std::string{using std::string::string;};
struct FakeVars{
 SString nick="fixture-player";
 template<class T> void Get(const char*,T& out){out=nick.c_str();}
 void Set(const char*,const char* value){nick=value;}
 static FakeVars& GetSingleton(){static FakeVars v;return v;}
};
#define CVARS_SET FakeVars::GetSingleton().Set
struct FakeSettings{unsigned GetCurrentVideoMode(){return 1;}unsigned GetRadioVolume(){return 1;}unsigned GetSFXVolume(){return 1;}};
struct FakeGame{FakeSettings settings;FakeSettings* GetSettings(){return &settings;}};
struct FakeConnect{
 bool Connect(const char*,unsigned short,const char*,const char*);
 void Abort();const char* GetTargetHost(){return "fixture.invalid";}unsigned short GetTargetPort(){return 22003;}
};
struct FakeMod{
 bool loaded=false,available=false,emitDuringQuery=false;unsigned queries=0;
 bool IsLoaded(){return loaded;}bool IsClientRunning(){return loaded&&running;}bool running=true;void RequestUnload();
 bool TriggerCommand(const char*,size_t,const void*,size_t);
};
struct CCore{
 FakeGame game;FakeMod mod;FakeConnect connect;unsigned saves=0,quits=0;
 static CCore& GetSingleton(){static CCore c;return c;}
 FakeVars* GetCVars(){return &FakeVars::GetSingleton();}FakeGame* GetGame(){return &game;}
 FakeMod* GetModManager(){return &mod;}bool IsModClientRunning(){return mod.IsClientRunning();}FakeConnect* GetConnectManager(){return &connect;}
 const char* GetLastConnectedServerName(){return "fixture-server";}
 bool IsValidNick(const char* nick){return *nick!=0;}void SaveConfig(){++saves;}
 void RemoveMessageBox(bool){}void Quit(bool){++quits;}
};
