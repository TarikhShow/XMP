// Engine-thread entry points, implemented inside core.dll. GPL-3.0-only.
#pragma once
#include "Protocol.h"
namespace XmpNative {
void Observe(Event event);
void Pulse();
void Stop();
bool CooperativeShutdown();
void CreateMenu();
void DestroyMenu();
bool MenuVisible();
bool ToggleMenu();
bool OpenMenu();
void RefreshMenu();
void CloseMenu();
void OpenSettings();
void OpenBrowser();
void RequestDisconnect();
const Coordinator& Lifecycle();
}
