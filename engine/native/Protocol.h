// Fixed-size little-endian Windows control protocol. GPL-3.0-only.
#pragma once
#include "Coordinator.h"
#include <array>
#include <cstddef>
#include <cstring>
#include <chrono>
namespace XmpNative {
inline unsigned long long ClockMs() { return static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
constexpr std::uint32_t Magic = 0x32504d58; // XMP2
constexpr std::uint16_t Version = 2;
constexpr unsigned ChatEchoAudit = 0xff01; // Audit only, never a lifecycle event or packet change.
enum class Op : std::uint16_t { Status = 1, Connect, Disconnect, Settings, OpenMenu, Shutdown, Browser, ShowSettings, Diagnostics, SetNickname };
enum class Result : std::uint16_t { Ok, Queued, Invalid, VersionMismatch, Unauthorized, Replay, InvalidState, Unavailable, Timeout, PeerLost };
#pragma pack(push, 1)
struct Request {
    std::uint32_t magic = Magic;
    std::uint16_t version = Version;
    Op op = Op::Status;
    std::uint64_t id = 0;
    std::array<unsigned char,32> token{};
    std::uint16_t port = 0, bytes = 0;
    char payload[256]{};
};
// Receipt only; cannot carry an engine operation or a filesystem path.
struct Receipt {
    std::uint32_t magic = Magic;
    std::uint16_t version = Version, reserved = 0;
    std::uint64_t id = 0;
};
struct WireEvent { std::uint64_t revision = 0; Event event = Event::Start; State state = State::Idle; };
struct Response {
    std::uint32_t magic = Magic;
    std::uint16_t version = Version;
    Result result = Result::Invalid;
    std::uint64_t id = 0, revision = 0;
    State state = State::Idle;
    std::uint16_t bytes = 0;
    std::uint16_t eventCount = 0;
    WireEvent events[16]{};
    char payload[1024]{};
};
#pragma pack(pop)
static_assert(sizeof(Request) == 308 && sizeof(Response) == 1246 && sizeof(Receipt) == 16, "wire ABI drift");
inline bool ValidReceipt(const Receipt& receipt, std::uint64_t id) {
    return receipt.magic==Magic && receipt.version==Version && receipt.reserved==0 && receipt.id==id;
}
inline bool Hex(const char* text, std::size_t n, unsigned char* out) {
    if(!text||std::strlen(text)!=n*2)return false;
    for (std::size_t i=0;i<n;++i) {
        auto digit=[](char c)->int { if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1; };
        int a=digit(text[i*2]), b=digit(text[i*2+1]);if(a<0||b<0)return false;out[i]=static_cast<unsigned char>(a*16+b);
    } return text[n*2]=='\0';
}
class Validator {
    std::array<unsigned char,32> token_;
    std::uint64_t last_ = 0;
public:
    explicit Validator(std::array<unsigned char,32> token):token_(token){}
    Result check(const Request& r, std::size_t size) {
        if(size!=sizeof(r)||r.magic!=Magic)return Result::Invalid;
        if(r.version!=Version)return Result::VersionMismatch;
        unsigned diff=0;for(unsigned i=0;i<32;++i)diff|=r.token[i]^token_[i];
        if(diff)return Result::Unauthorized;
        if(r.id==0||r.id<=last_)return Result::Replay;
        if(r.op<Op::Status||r.op>Op::SetNickname||r.bytes>253)return Result::Invalid;
        if(r.op==Op::Connect) {
            if(!r.port||!r.bytes)return Result::Invalid;
            for(unsigned i=0;i<r.bytes;++i) {char c=r.payload[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return Result::Invalid;}
            if(r.payload[0]=='.'||r.payload[r.bytes-1]=='.'||r.payload[0]=='-')return Result::Invalid;
        } else if(r.op==Op::SetNickname){
            if(r.port||!r.bytes||r.bytes>22)return Result::Invalid;
            for(unsigned i=0;i<r.bytes;++i)if(static_cast<unsigned char>(r.payload[i])<33||static_cast<unsigned char>(r.payload[i])>126)return Result::Invalid;
        } else if(r.port||r.bytes)return Result::Invalid;
        for(unsigned i=r.bytes;i<256;++i)if(r.payload[i])return Result::Invalid;
        last_=r.id;return Result::Ok; // Reserve before any engine side effect, even if response is lost.
    }
};
}
