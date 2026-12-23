// skybake.h - the skies, computed by UniverseBox (universebox_src/, its CPU path) while the game starts:
//   SkyLut   what the air looks like in every direction at dawn, midday, sunset, dusk and midnight. A sky only depends on the
//            angle from the sun, so half a turn is enough. Linear light, scaled so the game's own exposures fit
//   StarMap  the Milky Way and the stars over the whole sphere
// It lives in its own translation unit so UniverseBox's GLSL-style names never meet windows.h.
#pragma once
#include <stdint.h>
#include <atomic>
#include <vector>

static const int LUT_AZ = 128, LUT_EL = 96, LUT_N = 5;      // the first two are in shaders/common.glsl too; the layers go in the order of enum Tod
static const float SKY_EL[LUT_N] = { 5.0f, 50.4f, 4.5f, -4.2f, 21.0f };     // how high the sun stands, in degrees. At midnight it's the moon
static const int STAR_W = 4096, STAR_H = 2048;

struct SkyLut {
    std::vector<uint16_t> px;      // RGBA half floats
    float sunT[LUT_N][3], hor[LUT_N][3], top[LUT_N][3], west[LUT_N][3];     // colors to light the ground with: the sunlight that gets through, the sky low down, overhead, and low on the sun's side
    float seconds = 0; bool ready = false;
};
struct StarMap { std::vector<uint8_t> px; float seconds = 0, band = 0; std::atomic<bool> done{ false }; };   // RGBA8, equirectangular, +Y at the top

void skyLutBake(SkyLut& out);           // blocks for a moment, on half the cores
void starMapStart(StarMap* job);        // in the background at low priority; poll job->done
