// Compile/link the real Windows server/client implementation without engine headers.
// This executable is not gameplay evidence. GPL-3.0-only.
#include "../native/PipeServer.h"
#include "../native/ControlClient.h"
int main(){XmpNative::PipeServer server;server.start();server.pulse([](const XmpNative::Request&){return XmpNative::Response{};});server.stop();}
