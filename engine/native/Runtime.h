// Engine-thread entry points, implemented inside core.dll. GPL-3.0-only.
#pragma once
#include "Protocol.h"
namespace XmpNative {
struct MenuAudit { unsigned long long opens=0,closes=0,coreClaims=0,modRestores=0,focusLosses=0,chatRequests=0,rosterSnapshots=0,created=0; };
const MenuAudit& MenuDiagnostics();
void Observe(Event event);
void RecordChatSubmission();
void Pulse();
void Stop();
bool CooperativeShutdown();
void CreateMenu();
void DestroyMenu();
bool MenuVisible();
bool HandleMenuEscape(unsigned message,std::uintptr_t key,std::intptr_t flags);
bool ToggleMenu();
bool OpenMenu();
bool CanOpenMenu();
bool QueueMenu();
void RefreshMenu();
void CloseMenu();
bool OpenSettings();
bool OpenBrowser();
void RequestDisconnect();
bool RequestShutdown();
const Coordinator& Lifecycle();
}
