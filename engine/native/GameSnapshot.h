// Bounded same-process query through the existing mod command ABI. GPL-3.0-only.
#pragma once
#include <cstdint>
namespace XmpNative {
constexpr char SnapshotCommand[]="xmp.snapshot.v4";
constexpr unsigned SnapshotPlayers=128;
struct PlayerSnapshot { char nickname[128]{}; std::uint32_t ping=0; };
struct GameSnapshot {
    char nickname[128]{};
    std::uint32_t count=0,total=0;
    bool transferring=false;
    std::uint64_t downloaded=0,downloadTotal=0;
    PlayerSnapshot players[SnapshotPlayers]{};
};
struct SnapshotQuery {
    std::uint32_t version=4;
    std::uint32_t size=sizeof(SnapshotQuery);
    GameSnapshot* output=nullptr;
    std::uint32_t offset=0;
};
}
