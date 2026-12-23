// ranges.h - the mountains on the horizon. When the game starts, 48 x 48 km of alps are raised from ridged noise, worn down by half a
// million raindrops, and looked at once from where you ski. What's kept is not a picture but what each pixel IS (which way it faces,
// snow / rock / forest / lake, how far, how high, how sheltered), so sky.frag can light it for any time of day.
#pragma once
#include <stdint.h>
#include <atomic>
#include <vector>

static const int PAN_W = 4096, PAN_H = 512, PAN_LAYERS = 3;
static const float PAN_LO = -26.0f, PAN_HI = 24.0f;   // degrees over the horizon of the bottom and top row (same numbers in shaders/sky.frag)

// RGBA8, row 0 at the bottom, column 0 looking straight back up the mountain, the middle one straight down it
//   layer 0: normal xyz, snow (0 bare rock .. 1 snow)      layer 1: haze, height, openness, coverage      layer 2: lights, forest, tone, lake
struct RangeMap { std::vector<uint8_t> px; float seconds = 0; std::atomic<bool> done{ false }; };
void rangesStart(RangeMap* job);   // in the background at low priority; poll job->done
