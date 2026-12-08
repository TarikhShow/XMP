// Correlate a recent destination with this explicit request, never stale history.
#pragma once
#include "../native/Protocol.h"
namespace XmpDesktop {
inline std::uint64_t ConnectRevision(const XmpNative::Response& ack,std::uint64_t before){
 std::uint64_t revision=0;
 if(ack.result!=XmpNative::Result::Queued)return 0;
 for(unsigned i=0;i<ack.eventCount&&i<16;++i){const auto& e=ack.events[i];if(e.event==XmpNative::Event::ConnectRequested&&e.revision>before&&e.revision>revision)revision=e.revision;}
 return revision; // No matching request observation => no accepted-history claim.
}
}
