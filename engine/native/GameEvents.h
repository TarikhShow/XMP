// Game DLL -> native core, same process only; no SDK vtable changes. GPL-3.0-only.
#pragma once
#include <windows.h>
#include "Protocol.h"
namespace XmpNative {
inline void GameAudit(unsigned event) {
    // Resolve per call: do not retain a function pointer across core unload.
#ifdef MTA_DEBUG
    auto core=GetModuleHandleW(L"core_d.dll");
#else
    auto core=GetModuleHandleW(L"core.dll");
#endif
    if(!core)return;
    using Observe=void (__cdecl*)(unsigned, unsigned);
    auto fn=reinterpret_cast<Observe>(GetProcAddress(core,"XmpNativeObserve"));
    if(fn)fn(Version,event);
}
inline void GameEvent(Event event){GameAudit(static_cast<unsigned>(event));}
}
