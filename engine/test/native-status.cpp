// Portable logic test with supplied snapshots, NOT GTA evidence. GPL-3.0-only.
#include "../XmpNativeStatus.h"
#include <cassert>
#include <string>
#include <vector>
int main()
{
    for (unsigned mask = 0; mask < 8; ++mask)
    {
        std::vector<std::string> lines;
        XmpNative::Describe({bool(mask & 1), bool(mask & 2), bool(mask & 4)},
                            [&lines](const char* line) { lines.emplace_back(line); });
        assert(lines.size() == 4);
        assert(lines[1] == ((mask & 1) ? "Network subsystem: ready" : "Network subsystem: not ready"));
        assert(lines[2] == ((mask & 2) ? "Client module: loaded" : "Client module: not loaded"));
        assert(lines[3] == ((mask & 4) ? "Network transport: connected" : "Network transport: disconnected"));
        // Contradictory/transitional facts stay independent; never synthesize Playing.
        for (const auto& line : lines) assert(line.find("Playing") == std::string::npos);
    }
}
