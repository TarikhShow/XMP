// Windows API integration fixture, not a game and not part of packaged files.
// Reproduce the two upstream PCH aliases that broke the first real build.
#include <windows.h>
#include <cstdio>
#define snprintf _snprintf
#define GetTickCount64 GetTickCount64_wont_work_on_XP_you_IDIOT
#include "../XmpBridge.h"
int main()
{
    XmpBridge::Emit("engineReady");
    Sleep(80);
    XmpBridge::Emit("connecting", "none", "fixture.invalid", 22003);
    Sleep(80);
    XmpBridge::Emit("exiting");
    Sleep(80);
    return 0;
}
