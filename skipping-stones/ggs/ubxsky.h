// ubxsky.h - skies worked out by UniverseBox (universebox_src\, floration's physically based sky renderer): air, sun, planet, stars and
// galaxy from a handful of knobs. Its names clash with everybody else's, so all of it lives in ubxsky.cpp and only this gets out.
#pragma once
#include <atomic>
#include <vector>

// Saved by position: new ones go right before UX_N
enum { UX_AZ, UX_EL, UX_TEMP, UX_SIZE, UX_ALT, UX_AIR, UX_HUE, UX_DUST, UX_GLOW, UX_PLANET, UX_LANDS, UX_GROUND, UX_SHOW, UX_MAG, UX_BAND, UX_GEL, UX_GAZ, UX_TILT, UX_OUT, UX_OVER, UX_ARMS, UX_LANES, UX_SEED, UX_N };
struct UbxKnob {
    const char *name, *group; // group: a heading goes above it
    float lo, hi, step;
};
static const UbxKnob UBX_KNOB[UX_N] = {
    { "sun direction", "sun", -180, 180, .5f }, { "sun height", 0, -90, 90, .5f }, { "sun temperature, K", 0, 2000, 20000, 50 }, { "sun size", 0, .3f, 20, .1f },
    { "height", "air and planet", 0, 10, .01f }, { "thickness of the air", 0, 0, 4, .01f }, { "color of the air", 0, 0, 3, .01f }, { "dust in the air", 0, 0, 12, .1f },
    { "airglow", 0, 0, 20, .1f }, { "size of the planet", 0, .02f, 4, .01f }, { "seas, land and clouds", 0, 0, 1, .01f }, { "brightness of the ground", 0, 0, 1, .01f },
    { "stars by daylight", "stars and galaxy", 0, 1, .01f }, { "faintest stars, magnitude", 0, 3, 11, .1f }, { "brightness of the galaxy", 0, 0, 5, .01f }, { "height of its middle", 0, -90, 90, 1 },
    { "direction of its middle", 0, -180, 180, 1 }, { "how it leans", 0, 0, 180, 1 }, { "how far out you are, kpc", 0, .3f, 20, .1f }, { "how far above it, kpc", 0, 0, 30, .1f },
    { "spiral arms", 0, 1, 8, 1 }, { "dark lanes", 0, 0, 3, .01f }, { "seed", 0, 1, 999, 1 },
};
struct UbxPreset {
    const char* name;
    float v[UX_N];
};
// sun direction, height, temperature, size | height as a power of ten in m, air, its color, dust, airglow, planet, lands, ground | show, magnitude, band, middle: height, direction, lean, out, above, arms, lanes, seed
static const UbxPreset UBX_PRESETS[] = {
    { "clear morning", { 25, 25, 5772, 1, .3f, 1, 0, 1, 1, 1, 1, .3f, 0, 9, 1, 25, -160, 60, 8.2f, .02f, 4, 1, 1 } },
    { "sunset", { 25, 1.5f, 5772, 1, .3f, 1, 0, 1.6f, 1, 1, 1, .3f, 0, 9, 1, 25, -160, 60, 8.2f, .02f, 4, 1, 1 } },
    { "earth's shadow", { 25, -6, 5772, 1, .3f, 1, 0, 1, 1, 1, 1, .3f, .25f, 7.5f, 1, 30, 40, 40, 8.2f, .02f, 4, 1, 3 } },
    { "dark night", { -140, -35, 5772, 1, 3.3f, 1, 0, .6f, 1.5f, 1, 1, .3f, 0, 8, 1, 22, 25, 35, 8.2f, .02f, 4, 1, 11 } },
    { "low orbit", { 30, 32, 5772, 1, 5.6f, 1, 0, 1, 1, 1, 1, .3f, .7f, 8.5f, 1, 30, 10, 60, 8.2f, .02f, 4, 1, 5 } },
    { "orbital sunrise", { 20, -17, 5772, 1, 5.6f, 1, 0, 1, 3, 1, 1, .3f, .8f, 8.5f, 1, 35, 30, 40, 8.2f, .02f, 4, 1, 7 } },
    { "on a moon", { 35, 22, 5772, 1, .3f, 0, 0, 0, 0, .27f, 0, .35f, .8f, 8.5f, 1, 40, 0, 55, 8.2f, .02f, 4, 1, 9 } },
    { "deep space", { -120, 30, 5772, 1, 10, 0, 0, 0, 0, 1, 0, 0, 1, 9, 1.2f, 10, 15, 75, 8.2f, .02f, 4, 1, 7 } },
    { "near the core", { -120, 40, 5000, 1, 10, 0, 0, 0, 0, 1, 0, 0, 1, 9, .4f, 15, 10, 70, 2.2f, .25f, 4, 1.2f, 21 } },
    { "above the galaxy", { -110, 35, 5772, .5f, 10, 0, 0, 0, 0, 1, 0, 0, 1, 5.5f, 2, 25, 10, 35, 9, 14, 4, 1, 4 } },
    { "red dwarf", { 25, 14, 3000, 9, .3f, 1.4f, 0, 2, 1, 1, 1, .3f, .1f, 8, 1, 30, -60, 50, 6, .1f, 4, 1, 13 } },
    { "green air", { 30, 20, 6500, 1.6f, .3f, 1, 1, 1, 1, 1, 1, .3f, 0, 8, 1, 30, -60, 50, 6, .1f, 4, 1, 17 } },
    { "red air", { 30, 12, 5772, .7f, .3f, .8f, 1.9f, 2.5f, 1, .53f, 0, .4f, 0, 8, 1, 30, -60, 50, 8.2f, .02f, 4, 1, 19 } },
};
static const int NUBX = sizeof UBX_PRESETS / sizeof UBX_PRESETS[0];

struct UbxLight {      // what falls on the land
    float sun[3];      // color of the sun as it gets here, the strongest of the three 1
    float strength;    // 0: the planet is in front of it
};
float ubxNight(const float* u); // 0 day, 1 night: street lamps and windows
// A panorama as linear light, 0 straight ahead (-z) in the middle. false: stopped halfway
bool ubxBake(const float* u, int w, int h, int threads, const std::atomic<bool>& stop, std::vector<float>& rgb, UbxLight& light);
