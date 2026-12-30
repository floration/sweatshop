// coats.h - a cat's looks. Same model, joints and movements for all of them; to make another cat, add a line here.
#pragma once
#include "render.h"

struct Coat {
    const char* name; u32 base, dark, white, iris, collar, third;
    float stripes;      // 0..1 tabby stripes
    float face;         // white muzzle: 0 none, 1 small, above 1.2 it runs up between the eyes
    float socks;        // white up to this height on the legs, in meters
    float bib;          // white chest and belly: 0 none, 1 normal
    float tail;         // white tail tip, in meters
    float points;       // 0..1 dark face, ears, legs and tail
    float patches, seed; // 1 dark patches, 2 also patches of the third color
    float pink;         // nose: 1 pink, 0 black
};
static const Coat COATS[] = {
    { "MARMALADE", 0xe58a38, 0xb4521c, 0xf7ecd6, 0x7fae3c, 0xcf3f2c, 0,        1.0f, 1.3f, .034f, 1.0f, .05f, 0, 0, 0, 1 },
    { "TUXEDO",    0x34312f, 0x1f1d1d, 0xf6efe0, 0xe2b04a, 0x2f62a0, 0,        0,    1.4f, .040f, 1.05f, 0,   0, 0, 0, 1 },
    { "MACKEREL",  0x9c9184, 0x4b433d, 0xf2e9d8, 0x86b04a, 0x2f62a0, 0,        1.0f, 1.0f, 0,     .7f,  0,    0, 0, 0, 1 },
    { "PATCHES",   0xf4e9d3, 0x3a3331, 0xf7ecd6, 0x8fbf5a, 0xe2b04a, 0xdf8436, 0,    1.0f, 0,     .8f,  0,    0, 2, 3, 1 },
    { "CREAM",     0xeedcbc, 0x5a3d2e, 0xf3e6cb, 0x4f9fd0, 0xcf3f2c, 0,        0,    0,    0,     0,    0,    1, 0, 0, 0 },
    { "MIDNIGHT",  0x2f2c30, 0x1d1b20, 0xf6efe0, 0xe8b93c, 0xcf3f2c, 0,        0,    0,    0,     0,    0,    0, 0, 0, 0 },
};
static const int NCOATS = sizeof COATS / sizeof COATS[0];
static void wear(float* o, const Coat& c, const CatModel& m, const Pose& p) {
    auto s = [&](int i, float a, float b, float d, float e) { o[i * 4] = a; o[i * 4 + 1] = b; o[i * 4 + 2] = d; o[i * 4 + 3] = e; }; auto k = [&](int i, u32 h, float w) { vec3 l = LIN(h); s(i, l.x, l.y, l.z, w); };
    k(0, c.base, 0); k(1, c.dark, 0); k(2, c.white, 0); k(3, c.iris, 0); s(4, c.stripes, c.face, c.socks, c.bib); s(5, c.tail, c.points, c.patches, c.seed); s(6, p.lid, p.jaw, clampf(p.pupil, 0, 1), clampf(p.puff, 0, 1)); s(7, m.eyeC[0].x, m.eyeC[0].y, m.eyeC[0].z, 0); s(8, 0, .2590f, .3400f, 0); k(9, c.third, c.pink); s(10, m.eyeR[0].x, m.eyeR[0].y, m.eyeR[0].z, 0); k(11, c.collar, 0);
}
