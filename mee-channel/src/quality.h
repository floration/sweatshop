// quality.h - what the Graphics setting changes. "high" is the look the game was made in. Only looks: what you can hit, hear and earn stays the same.
#pragma once

struct Quality {
    const char* name;
    float scale;    // size of the 3D picture against the window. Words and marks are always drawn at full size
    int msaa;       // samples per pixel at the edges
    int shadow;     // side of each of the two shadow maps
    int air;        // steps the light takes through the air (sun shafts)
    float veg;      // how far grass, ferns and bushes reach
    float lod;      // how far trees keep their full detail
};
enum { GFX_LOW, GFX_MEDIUM, GFX_HIGH, GFX_ULTRA, GFX_COUNT };
static const Quality QUAL[GFX_COUNT] = {
    { "low",    0.67f, 2, 1024, 14, 0.55f, 0.50f },
    { "medium", 0.85f, 4, 1536, 20, 0.80f, 0.75f },
    { "high",   1.00f, 4, 2048, 30, 1.00f, 1.00f },
    { "ultra",  1.00f, 8, 4096, 48, 1.50f, 1.70f },
};
