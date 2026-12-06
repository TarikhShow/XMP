> Current mission reran the synthetic service benchmark; latest numbers: evidence/closure/service-benchmark.json. Prior explanatory sample below is historical, not a performance comparison. Windows/Electron/game/low-end measurements remain BLOCKED.

# Performance — Implemented vs Measured

These are Shell/UI profiles, not GTA graphics profiles.

| Policy | Lite | Balanced | Premium |
|---|---|---|---|
| UI animation | Off | On | On |
| Hero artwork/effects | Not loaded | 960px JPEG | 1280px JPEG |
| Blur | Off | Off | On where CSS supported |
| Shadows | Off | On | On |
| Reduced motion | On | Off | Off |
| Default browser disk cache | 64MB | 128MB | 256MB |
| Resource sampling during active game | Off | Off | Allowed |
| Diagnostics sampling interval | 5s | 3s | 1s |

Manual overrides persist. Effects=false removes the hero source URL, not merely its opacity. Image quality selects actual differently-sized assets. Shared small branding remains in every profile. Hardware acceleration is selected before Electron ready; cache cap is passed as browser disk-cache-size at startup. UI explicitly requests restart for these two changes.

## Scheduling

No general 1.5s Renderer polling remains. Product state is pushed from main. Metrics are requested only on the visible diagnostics page, paused when document hidden, and blocked during gameplay unless background sampling is allowed. Policy-key caching avoids restarting the metrics timer on every unrelated state event.

The active Client still performs necessary 1s PID/lease checks. Native telemetry heartbeat is throttled to 2s. No background video, automatic public-server scans or account polling exists.

## Evidence

`service-benchmark.json`: Linux Node-only synthetic parser workload (1000 records × 1000 parses):

- Wall: ~384.79ms; user CPU: 394.08ms; system CPU: 0ms in this sample.
- RSS before/after: 45,408,256 / 68,435,968 bytes.
- This is not peak RAM, an idle test, a before/after optimization comparison, or a measurement of Electron/game processes. GC was not forced.

Artwork payload sizes: low 5,737 bytes; balanced 19,731; high 44,280. Lite requests no hero artwork. Compressed bytes are not decoded image memory.

UI smoke verifies dataset/CSS behavior and source removal/restoration. Its Chromium JS heap snapshot is recorded separately; TaskDuration was enabled late and is NOT an idle CPU benchmark. The renderer uses synthetic IPC and software headless graphics; it does not represent Windows or a low-end gaming PC.

## Remaining acceptance

BLOCKED: real Electron idle CPU/private working set, minimized behavior under Windows, native bridge frame overhead, weak/medium/strong hardware matrix, and game FPS with/without Shell. No FPS improvement, memory reduction percentage, or low-end certification is claimed.
