// Typed same-process query via existing CModManager::TriggerCommand.
// Not accepted from IPC/Lua; no shared SDK vtable or server protocol change.
// GPL-3.0-only.
#pragma once
#include <cstdint>
namespace XmpNative {
constexpr char SnapshotCommand[]="xmp.snapshot.v2";
struct GameSnapshot { char nickname[128]{}; };
struct SnapshotQuery {
    std::uint32_t version=2;
    std::uint32_t size=sizeof(SnapshotQuery);
    GameSnapshot* output=nullptr;
};
}
