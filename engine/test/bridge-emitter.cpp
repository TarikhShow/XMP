// Windows API integration fixture, not a game and not part of packaged files.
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
