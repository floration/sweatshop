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
    { "BUBBLEGUM", 0xfd84f9, 0x8f46dc, 0xfff0fb, 0x72f8e3, 0x0a4bff, 0,        1.0f, 1.3f, .034f, 1.0f, .05f, 0, 0, 0, 1 },
    { "TUXEDO",    0x3c2cc9, 0x2a1d96, 0xfff0fb, 0xeeffa3, 0xfd84f9, 0,        0,    1.4f, .040f, 1.05f, 0,   0, 0, 0, 1 },
    { "LAVENDER",  0xa29bff, 0x4a3fd6, 0xfbe6fb, 0x72f8e3, 0xeeffa3, 0,        1.0f, 1.0f, 0,     .7f,  0,    0, 0, 0, 1 },
    { "PATCHES",   0xfdeafa, 0x3c2cc9, 0xfff4fd, 0x72f8e3, 0x0a4bff, 0xfd84f9, 0,    1.0f, 0,     .8f,  0,    0, 2, 3, 1 },
    { "LEMON",     0xeeffa3, 0x6061ef, 0xf9ffd8, 0x0a4bff, 0xfd84f9, 0,        0,    0,    0,     0,    0,    1, 0, 0, 0 },
    { "MIDNIGHT",  0x261b86, 0x1a1266, 0xfff0fb, 0xa3f9ff, 0xeeffa3, 0,        0,    0,    0,     0,    0,    0, 0, 0, 0 },
};
static const int NCOATS = sizeof COATS / sizeof COATS[0];
static void wear(float* o, const Coat& c, const CatModel& m, const Pose& p) {
    auto s = [&](int i, float a, float b, float d, float e) { o[i * 4] = a; o[i * 4 + 1] = b; o[i * 4 + 2] = d; o[i * 4 + 3] = e; }; auto k = [&](int i, u32 h, float w) { vec3 l = LIN(h); s(i, l.x, l.y, l.z, w); };
    k(0, c.base, 0); k(1, c.dark, 0); k(2, c.white, 0); k(3, c.iris, 0); s(4, c.stripes, c.face, c.socks, c.bib); s(5, c.tail, c.points, c.patches, c.seed); s(6, p.lid, p.jaw, clampf(p.pupil, 0, 1), clampf(p.puff, 0, 1)); s(7, m.eyeC[0].x, m.eyeC[0].y - m.sole, m.eyeC[0].z, m.sole); s(8, 0, .2590f, .3400f, 0); k(9, c.third, c.pink); s(10, m.eyeR[0].x, m.eyeR[0].y, m.eyeR[0].z, 0); k(11, c.collar, 0);
}
