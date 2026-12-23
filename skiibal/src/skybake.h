// skybake.h - the sky, computed by UniverseBox (universebox_src/, its CPU path) when the game starts:
//   SkyLut   what the atmosphere looks like in every direction, for 41 heights of the sun from 20 degrees under the horizon
//            to 60 over it (the sky only depends on the angle from the sun, so half a turn is enough), exposed for display
//   StarMap  the Milky Way and the stars over the whole sphere, exposed for display
// It lives in its own translation unit so UniverseBox's GLSL-style names never meet windows.h.
#pragma once
#include <stdint.h>
#include <atomic>
#include <vector>

static const int LUT_AZ = 64, LUT_EL = 48, LUT_SUN = 41;      // same numbers in shaders/sky.glsl
static const float LUT_SUN0 = -20.0f, LUT_SUNSTEP = 2.0f;     // sun elevation (degrees) of layer 0, and per layer
static const int STAR_W = 4096, STAR_H = 2048;

struct SkyLut { std::vector<uint16_t> px; float sunT[LUT_SUN][3]; float seconds; };   // px: RGBA half floats; sunT: how much sunlight gets through, by colour
struct StarMap { std::vector<uint8_t> px; float seconds = 0; std::atomic<bool> done{ false }; };   // px: RGBA8, equirectangular, +Y at the top

void skyLutBake(SkyLut& out);           // blocks for a moment, on half the cores
void starMapStart(StarMap* job, const std::atomic<bool>* after);   // in the background at low priority, once *after is set (so two bakes never pile up); poll job->done
