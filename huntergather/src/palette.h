// palette.h - the 72 colors everything in the world is made of. tools\palette.py reads the same list out of this file for the models and
// textures, the shaders write them as pal(0x5ac949u). The menus have their own colors, see themes.h.
#pragma once
#include <math.h>

static const unsigned WORLD72[72] = {      // 0xRRGGBB
    0x000000, 0x151b33, 0x303c6c, 0x4b5499, 0x6f7ab8, 0xb6bbf5, 0xe1e0ff, 0xffffff, 0x3c2339, 0x7e3749, 0xa73d53, 0xcd5570,
    0xf57c73, 0xffab7c, 0xffcab8, 0xffe3e2, 0x58335e, 0x932c5b, 0xd13274, 0xfe446b, 0xff90a3, 0xa42f38, 0xde3d4d, 0xff725e,
    0xffad5b, 0xffd4a7, 0xb13b37, 0xdb5343, 0xff8d57, 0xffcf70, 0xfff184, 0x1cad6c, 0x5ac949, 0x9fe551, 0xbef790, 0xeafcc2,
    0x188163, 0x3ed180, 0x8dec90, 0x8affb1, 0xc9f7dd, 0x264c73, 0x00748d, 0x0ba0a7, 0x13c5b5, 0x53f4be, 0x3671d9, 0x4884fc,
    0x6cc0ff, 0x96d8fa, 0xc5e8fe, 0x333ba0, 0x3358c2, 0x6569ff, 0x9593ff, 0x86a3ff, 0xc1c1ff, 0xefe0ff, 0x432cae, 0x4647b3,
    0x6965f0, 0x9d80ff, 0xc894f9, 0xb9aaff, 0xe2c5ff, 0x321e7f, 0x7043a0, 0x8c3991, 0xc13fa9, 0xf450b3, 0xff87ba, 0xffa7cf };
// it has no brown: these are the steps between its plum (7e3749) and its peach (ffab7c)
static const float BROWN[3] = { 0.16f, 0.36f, 0.62f };

struct Lab { float L, a, b; };
struct Swatch { float r, g, b; Lab o; };
static float unGamma(float c) { return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f); }
static float reGamma(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1 / 2.4f) - 0.055f; }
static Lab labOf(float r, float g, float b) {      // OKLab: distances in it are about as large as they look
    const float l = cbrtf(0.4122215f * r + 0.5363325f * g + 0.0514460f * b), m = cbrtf(0.2119035f * r + 0.6806995f * g + 0.1073970f * b), s = cbrtf(0.0883025f * r + 0.2817188f * g + 0.6299787f * b);
    return { 0.2104543f * l + 0.7936178f * m - 0.0040720f * s, 1.9779985f * l - 2.4285922f * m + 0.4505937f * s, 0.0259040f * l + 0.7827718f * m - 0.8086758f * s }; }
// how different two colors are: the hue counts most, how colorful they are the least, because the palette is brighter than most things in life
static float apart(Lab x, Lab y) { const float cx = hypotf(x.a, x.b), cy = hypotf(y.a, y.b), dL = x.L - y.L, dC = cx - cy, h = (x.a - y.a) * (x.a - y.a) + (x.b - y.b) * (x.b - y.b) - dC * dC; return dL * dL + 0.20f * dC * dC + 2.6f * (h > 0 ? h : 0); }
// the nearest color of the palette. other: up to two that are taken already. 0xBBGGRR, as the finds keep theirs
static unsigned toPalette(unsigned c, const unsigned* taken = 0, int nTaken = 0) {
    static Swatch S[75]; static bool ready = false;
    if (!ready) { ready = true; auto put = [](Swatch& s, float r, float g, float b) { s = { r, g, b, labOf(r, g, b) }; }; for (int i = 0; i < 72; i++) put(S[i], unGamma((WORLD72[i] >> 16) / 255.0f), unGamma((WORLD72[i] >> 8 & 255) / 255.0f), unGamma((WORLD72[i] & 255) / 255.0f));
        const Swatch A = S[9], B = S[13]; for (int i = 0; i < 3; i++) { const float t = BROWN[i]; put(S[72 + i], A.r + (B.r - A.r) * t, A.g + (B.g - A.g) * t, A.b + (B.b - A.b) * t); } }
    const Lab me = labOf(unGamma((c & 255) / 255.0f), unGamma((c >> 8 & 255) / 255.0f), unGamma((c >> 16 & 255) / 255.0f)); unsigned out = c; float best = 1e9f;
    for (const Swatch& s : S) { auto b8 = [](float v) { return (unsigned)(reGamma(v) * 255 + 0.5f); }; const unsigned h = b8(s.r) | b8(s.g) << 8 | b8(s.b) << 16; bool used = false; for (int i = 0; i < nTaken; i++) used |= taken[i] == h; const float d = apart(me, s.o); if (!used && d < best) { best = d; out = h; } }
    return out; }
