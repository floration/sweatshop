// looks.h - how the finished picture is lit and developed: the knobs under "picture". None of it belongs to a world; it is kept in ggscapes.cfg.
#pragma once
static const char* const CURVES[] = { "As before", "ACES (Hill)", "ACES (Narkowicz)", "AgX", "AgX punchy", "AgX golden", "Uncharted 2", "Hable 2017", "Hejl Burgess-Dawson", "Hejl 2015", "Uchimura", "Gran Turismo 7", "Lottes", "Reinhard", "Reinhard white", "Reinhard-Jodie", "Khronos neutral", "Drago", "Unreal 3", "Exponential", "Linear, cut off" }; // as in shaders\curves.glsl
static const int CURVE_N = sizeof CURVES / sizeof *CURVES;
enum { LK_EXPOSURE, LK_CONTRAST, LK_RANGE, LK_SHADOW, LK_SOFT, LK_AO, LK_AOSIZE, LK_BLOOM, LK_RAYS, LK_WATER, LK_DETAIL, LK_LEAVES, LK_ROOTS, LK_SHORE, LK_N };
struct LookKnob {
    const char *name, *key;
    float lo, hi, step, def;
};
static const LookKnob LOOK_KNOBS[LK_N] = {
    { "exposure, stops", "exposure", -3, 3, .05f, 0 }, { "contrast", "contrast", .6f, 1.6f, .01f, 1 }, { "bright things", "range", 0, 6, .05f, 1.1f },
    { "sun shadows", "shadow", 0, 1, .01f, .82f }, { "shadow softness", "soft", .5f, 3, .05f, 1.2f },
    { "corners darker", "ao", 0, 1.5f, .01f, .85f }, { "how far that goes", "aosize", .3f, 3, .05f, 1 },
    { "bloom", "bloom", 0, 2, .01f, .35f }, { "sun rays", "rays", 0, 2, .01f, .7f }, { "water mirrors things", "water", 0, 1, .01f, 1 },
    { "fine ground and rock", "detail", 0, 1, .01f, 1 }, { "light through leaves", "leaves", 0, 1.5f, .01f, 1 }, { "darker grass roots", "roots", 0, 1, .01f, .8f }, { "soft shores", "shore", 0, 1, .01f, 1 },
};
struct Looks {
    bool on = false, taa = false;
    int curve = 0;
    float v[LK_N] = {};
    static Looks def() {
        Looks l;
        l.on = l.taa = true;
        l.curve = 11;
        for (int i = 0; i < LK_N; i++) l.v[i] = LOOK_KNOBS[i].def;
        return l;
    }
};
