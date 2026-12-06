// XMP native diagnostics boundary. GPL-3.0-only.
// No desktop dependency, transport, timers, identifiers or engine ownership.
#pragma once
namespace XmpNative
{
    struct Status
    {
        bool networkReady;
        bool modLoaded;
        bool transportConnected;
    };

    // Deliberately independent facts: none implies game-world readiness.
    // Sink must consume each static string synchronously on the engine thread.
    template <typename Sink>
    void Describe(const Status& status, Sink sink)
    {
        sink("XMP native client diagnostics (not a gameplay readiness assertion)");
        sink(status.networkReady ? "Network subsystem: ready" : "Network subsystem: not ready");
        sink(status.modLoaded ? "Client module: loaded" : "Client module: not loaded");
        sink(status.transportConnected ? "Network transport: connected" : "Network transport: disconnected");
    }
}
