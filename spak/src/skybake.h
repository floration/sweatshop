// skybake.h - the space backdrop, baked by UniverseBox (universebox_src/, CPU path) into two cube maps:
// "day" (sun high over the planet below) and "night" (the planet's night side, city lights, the far limb in twilight).
// The galaxy and the stars are shared by both. Values are already exposed for display (1.0 ~ paper white), stored as
// RGBA half floats, faces in Vulkan order +X -X +Y -Y +Z -Z. The bake runs on worker threads and is cached on disk.
#pragma once
#include <stdint.h>
#include <atomic>
#include <vector>

struct SkyBake {
    int size = 0;                       // face edge in texels
    std::vector<uint16_t> day, night;   // 6 * size * size * 4 halves each
    std::atomic<int> rowsDone{0};
    int rowsTotal = 1;
    std::atomic<bool> done{false};
    float seconds = 0;                  // bake time (0 when it came from the cache)
    bool fromCache = false;
};

// Bake synchronously (blocks; uses every core). cachePath may be null.
void skyBakeRun(SkyBake* job, int size, const char* cachePath);
// Start the bake on a background thread; poll job->done.
void skyBakeStart(SkyBake* job, int size, const char* cachePath);

// Shared with the game: geometry of the orbit the backdrop was baked for.
static const float SKY_PLANET_R_KM = 6360.0f;
static const float SKY_ALT_KM = 900.0f;
static const float SKY_SUN_EL_DEG = 50.0f;      // sun elevation of the day bake (the night bake has the sun opposite)
static const float SKY_SUN_AZ_DEG = 35.0f;      // 0 = -Z, 90 = +X
float halfToFloat(uint16_t h);
uint16_t floatToHalf(float f);
