// weather.h - what a sky does: kinds of clouds, what falls out of them, fog, lightning, and who flies about in it. All of it is numbers
// in SkyR::v, so it is saved, undone and carried over like the rest. shaders/weather.glsl draws the clouds, air.h everything that moves.
#pragma once
#include "worlds.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast; scene.h goes on like that
#pragma optimize("gs", on)
#endif

enum { FALL_NOTHING, FALL_RAIN, FALL_SNOW, FALL_HAIL, FALL_SAND, FALL_ASH, FALL_EMBERS, FALL_PETALS, FALL_LEAVES, FALL_FLIES, FALL_N };
static const char* const FALLS[FALL_N] = { "nothing", "rain", "snow", "hail", "sand", "ash", "embers", "petals", "leaves", "fireflies" };
enum { CLOUD_SHEET, CLOUD_PUFFS, CLOUD_TOWERS, CLOUD_WISPS, CLOUD_RIPPLES, CLOUD_BLANKET, CLOUD_N };
static const char* const CLOUDS_[CLOUD_N] = { "flat sheet", "puffs", "towers", "wisps", "small ripples", "gray blanket" };

typedef std::initializer_list<std::pair<int, float>> SkySet;
struct Weather {
    const char* name;
    SkySet set;
};
static const Weather WEATHERS[] = { // the buttons. What one does not mention goes back to none
    { "Clear", { { SK_CLOUD, 0 } } },
    { "Fair", { { SK_CLOUD, .42f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 210 }, { SK_THICK, 120 } } },
    { "Wisps", { { SK_CLOUD, .5f }, { SK_KIND, CLOUD_WISPS }, { SK_LEVEL, 420 } } },
    { "Cloudy", { { SK_CLOUD, .72f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 190 }, { SK_THICK, 130 }, { SK_GLOOM, .3f } } },
    { "Overcast", { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 240 }, { SK_GLOOM, .5f } } },
    { "Fog", { { SK_CLOUD, .6f }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 240 }, { SK_GLOOM, .2f }, { SK_FOG, .75f }, { SK_FOGH, 26 }, { SK_WIND, .4f } } },
    { "Rain", { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 200 }, { SK_GLOOM, .55f }, { SK_FALL, FALL_RAIN }, { SK_MUCH, .55f }, { SK_FOG, .15f }, { SK_FOGH, 40 }, { SK_WET, .8f }, { SK_WIND, 1.5f } } },
    { "Storm", { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_TOWERS }, { SK_LEVEL, 180 }, { SK_THICK, 260 }, { SK_GLOOM, .75f }, { SK_FALL, FALL_RAIN }, { SK_MUCH, .85f }, { SK_FOG, .15f }, { SK_FOGH, 50 }, { SK_WET, 1 }, { SK_WIND, 3.5f }, { SK_BOLT, .7f } } },
    { "Hail", { { SK_CLOUD, .85f }, { SK_KIND, CLOUD_TOWERS }, { SK_LEVEL, 180 }, { SK_THICK, 260 }, { SK_GLOOM, .6f }, { SK_FALL, FALL_HAIL }, { SK_MUCH, .6f }, { SK_WET, .5f }, { SK_LIES, .15f }, { SK_WIND, 2.5f }, { SK_BOLT, .2f } } },
    { "Snow", { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 220 }, { SK_GLOOM, .25f }, { SK_FALL, FALL_SNOW }, { SK_MUCH, .5f }, { SK_FOG, .1f }, { SK_FOGH, 40 }, { SK_LIES, .7f }, { SK_WIND, .8f } } },
    { "Blizzard", { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 160 }, { SK_GLOOM, .45f }, { SK_FALL, FALL_SNOW }, { SK_MUCH, 1 }, { SK_FOG, .45f }, { SK_FOGH, 45 }, { SK_LIES, 1 }, { SK_WIND, 6 } } },
    { "Sandstorm", { { SK_CLOUD, 0 }, { SK_FALL, FALL_SAND }, { SK_MUCH, .9f }, { SK_FOG, .3f }, { SK_FOGH, 60 }, { SK_WIND, 5 } } },
    { "Ash", { { SK_CLOUD, .9f }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 220 }, { SK_GLOOM, .55f }, { SK_FALL, FALL_ASH }, { SK_MUCH, .6f }, { SK_WIND, .6f } } },
    { "Petals", { { SK_CLOUD, .35f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 240 }, { SK_THICK, 100 }, { SK_FALL, FALL_PETALS }, { SK_MUCH, .5f }, { SK_WIND, .8f } } },
    { "Leaves", { { SK_CLOUD, .5f }, { SK_KIND, CLOUD_RIPPLES }, { SK_LEVEL, 330 }, { SK_FALL, FALL_LEAVES }, { SK_MUCH, .5f }, { SK_WIND, 2.2f } } },
};
static const int NWEATHER = sizeof WEATHERS / sizeof WEATHERS[0];

// The skies that come with weather: SKY_FIRST_WEATHER and up, in the order of worlds::SKIES.
static const SkySet SKY_WEATHER[SKY_COUNT - SKY_FIRST_WEATHER] = {
    { { SK_EL, 42 }, { SK_CLOUD, .42f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 210 }, { SK_THICK, 130 }, { SK_SIZE, 6 } },
    { { SK_EL, 40 }, { SK_CLOUD, .9f }, { SK_KIND, CLOUD_TOWERS }, { SK_LEVEL, 180 }, { SK_THICK, 260 }, { SK_GLOOM, .55f }, { SK_FALL, FALL_RAIN }, { SK_MUCH, .85f }, { SK_FOG, .12f }, { SK_FOGH, 50 }, { SK_WET, 1 }, { SK_WIND, 3.5f }, { SK_BOLT, .7f } },
    { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 200 }, { SK_GLOOM, .35f }, { SK_FALL, FALL_RAIN }, { SK_MUCH, .55f }, { SK_FOG, .16f }, { SK_FOGH, 40 }, { SK_WET, .85f }, { SK_WIND, 1.2f } },
    { { SK_AZ, 160 }, { SK_EL, 18 }, { SK_SIZE, 6 }, { SK_CLOUD, .5f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 230 }, { SK_THICK, 140 }, { SK_GLOOM, .12f }, { SK_WET, .7f }, { SK_BOW, .9f } },
    { { SK_CLOUD, .95f }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 230 }, { SK_GLOOM, .1f }, { SK_FALL, FALL_SNOW }, { SK_MUCH, .45f }, { SK_LIES, .7f }, { SK_WIND, .6f } },
    { { SK_CLOUD, 1 }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 160 }, { SK_GLOOM, .25f }, { SK_FALL, FALL_SNOW }, { SK_MUCH, 1 }, { SK_FOG, .45f }, { SK_FOGH, 45 }, { SK_LIES, 1 }, { SK_WIND, 6 }, { SK_HAZE, 420 } },
    { { SK_EL, 11 }, { SK_SIZE, 6 }, { SK_CLOUD, .4f }, { SK_KIND, CLOUD_WISPS }, { SK_LEVEL, 420 }, { SK_FOG, .7f }, { SK_FOGH, 16 }, { SK_WIND, .3f }, { SK_BIRDS, 3 } },
    { { SK_CLOUD, 0 }, { SK_FALL, FALL_SAND }, { SK_MUCH, .9f }, { SK_FOG, .25f }, { SK_FOGH, 60 }, { SK_WIND, 5 } },
    { { SK_EL, 7 }, { SK_SIZE, 7 }, { SK_CLOUD, .62f }, { SK_KIND, CLOUD_RIPPLES }, { SK_LEVEL, 340 }, { SK_BIRDS, 4 } },
    { { SK_AZ, -120 }, { SK_EL, 32 }, { SK_SIZE, 3 }, { SK_POWER, .45f }, { SK_CLOUD, 0 }, { SK_AURORA, .9f }, { SK_LIES, .6f } },
    { { SK_EL, 20 }, { SK_CLOUD, .9f }, { SK_KIND, CLOUD_BLANKET }, { SK_LEVEL, 220 }, { SK_GLOOM, .3f }, { SK_FALL, FALL_EMBERS }, { SK_MUCH, .7f }, { SK_FOG, .12f }, { SK_FOGH, 40 }, { SK_WIND, 1 } },
    { { SK_EL, 17 }, { SK_SIZE, 6 }, { SK_CLOUD, .4f }, { SK_KIND, CLOUD_WISPS }, { SK_LEVEL, 420 }, { SK_FOG, .22f }, { SK_FOGH, 14 }, { SK_WIND, .6f }, { SK_BALLOONS, 24 }, { SK_BIRDS, 2 }, { SK_FLYH, 60 } },
    { { SK_EL, 64 }, { SK_CLOUD, .3f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 230 }, { SK_THICK, 110 }, { SK_BIRDS, 2 } },
    { { SK_EL, 70 }, { SK_CLOUD, .25f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 260 }, { SK_THICK, 100 } },
    { { SK_EL, 38 }, { SK_SIZE, 4 }, { SK_POWER, .5f }, { SK_CLOUD, .3f }, { SK_KIND, CLOUD_WISPS }, { SK_LEVEL, 420 } },
    { { SK_EL, 50 }, { SK_POWER, .15f }, { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS } },
    // out in space
    { { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS }, { SK_NEBULA, .9f }, { SK_NEBHUE, .92f } },
    { { SK_CLOUD, .22f }, { SK_KIND, CLOUD_WISPS }, { SK_LEVEL, 420 }, { SK_HAZE, 520 } },
    { { SK_AZ, 14 }, { SK_EL, 6 }, { SK_SIZE, 5 }, { SK_POWER, .7f }, { SK_CLOUD, .25f }, { SK_KIND, CLOUD_WISPS }, { SK_LEVEL, 420 }, { SK_HAZE, 480 } },
    { { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS }, { SK_GALAXY, .25f } },
    { { SK_AZ, -70 }, { SK_EL, 32 }, { SK_SIZE, 3 }, { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS }, { SK_GALAXY, 1 } },
    { { SK_AZ, -120 }, { SK_EL, 34 }, { SK_SIZE, 4 }, { SK_POWER, .5f }, { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS }, { SK_METEORS, .9f }, { SK_GALAXY, .4f } },
    { { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS }, { SK_NEBULA, .22f }, { SK_NEBHUE, .04f }, { SK_GALAXY, .15f } },
    { { SK_AZ, 3 }, { SK_EL, 13 }, { SK_SIZE, 4 }, { SK_POWER, .5f }, { SK_CLOUD, 0 }, { SK_KIND, CLOUD_WISPS }, { SK_NEBULA, .22f }, { SK_NEBHUE, .90f }, { SK_GALAXY, .14f }, { SK_METEORS, .4f }, { SK_AURORA, .35f }, { SK_FOG, .18f }, { SK_FOGH, 12 }, { SK_WIND, .7f }, { SK_HAZE, 900 }, { SK_SHINE, .4f } },
    // back on the ground, an hour before supper
    { { SK_AZ, -138 }, { SK_EL, 43 }, { SK_SIZE, 5 }, { SK_CLOUD, .38f }, { SK_KIND, CLOUD_PUFFS }, { SK_LEVEL, 330 }, { SK_THICK, 110 }, { SK_FALL, FALL_PETALS }, { SK_MUCH, .10f }, { SK_FOG, .10f }, { SK_FOGH, 14 }, { SK_WIND, .5f }, { SK_BIRDS, 4 }, { SK_FLYH, 40 }, { SK_HAZE, 900 }, { SK_SHINE, .15f } },
};
static bool isWeatherKnob(int i) { return (i >= SK_KIND && i <= SK_AURORA) || i >= SK_NEBULA; }
static bool isAirKnob(int i) { return i >= SK_PLANES && i <= SK_FLYH; }

// ---- lightning: at most once in every stretch of 2.4 seconds, a flash and a weaker one after it
struct Strike {
    float light; // how bright the sky is from it right now
    int slot;    // which one it is
    float age;   // seconds since, or less than 0
};
static Strike strikeAt(float time, float often) {
    const float LONG = 2.4f;
    Strike k = { 0, (int)floorf(time / LONG), -1 };
    if (often < .005f) return k;
    float in = time - k.slot * LONG, at = k.slot == 8 ? .74f : .2f + 1.2f * (hash2(k.slot, 3, 71) % 1000 / 1000.0f); // the one at 20 seconds is there for the pictures on the cards
    if (k.slot != 8 && hash2(k.slot, 9, 72) % 1000 / 1000.0f > often * .85f) return k;
    k.age = in - at;
    if (k.age < 0) return k;
    k.light = expf(-k.age * 7) + (k.age > .22f ? .45f * expf(-(k.age - .22f) * 6) : 0);
    return k;
}
