// earth.h - what the Earth looks like, from measured maps, and the shaders, both kept small inside the exe: earth.cpp unpacks them when
// they are first asked for.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <vector>

struct EarthMaps { // from 180 west to 180 east, from the north pole to the south pole
    int w = 0, h = 0;          // 4096 x 2048, 10 km to a point at the equator
    int w2 = 0, h2 = 0;        // 2048 x 1024
    std::vector<uint8_t> look; // r g b, and whether it is open water. Under water the colors of the land go on
    std::vector<uint16_t> lay; // 256 times as much: height (see earthKm), clouds, lights at night, 255
};
const EarthMaps& earthMaps(); // from any thread
static inline float earthKm(float v) { // 0 to 255 as kilometers over the sea: finest around the coast
    v -= 100;
    return v > 0 ? v * v / 24025 * 8.85f : -v * v / 10000 * 11;
}
struct ShaderCode {
    const uint32_t* p;
    size_t bytes;
};
enum { SH_SKY_V, SH_SKY_F, SH_TERRAIN_V, SH_TERRAIN_F, SH_VOXEL_V, SH_VOXEL_F, SH_MESH_V, SH_MESH_F, SH_FX_V, SH_FX_F, SH_POST_V, SH_POST_F, SH_UI_V, SH_UI_F, SH_COUNT }; // as in tools\pack.cpp
ShaderCode shaderCode(int i);
