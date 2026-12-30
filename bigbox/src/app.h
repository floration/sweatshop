// app.h - the substances, the tools, the things, the ready-made boxes and the interface.
#pragma once
#include "gpu.h"
#include "audio.h"

// Every substance is one row of numbers in the same material model.
//  a: weight, stiffness, shear stiffness, how fast it forgets its shape (s, 0 = never)   b: stretch before it flows, inner friction, stringiness, thinness
//  c: grip on solids, pull toward solids, cohesion, family (0 watery 1 metal 2 magnetic 3 hot)   d: magnetism, how fast colors blend, 1 rubber / 2 melts, cooling
//  l: metal, rough, opaque, pearl   m: grains (0 none, else a drawing in grain.frag), body, thickness, folds
//  g: radius of a big grain (0 = fine stuff), how much sizes vary, air drag, room taken up   multi: every grain its own color
struct Mat { const char* name; u32 col; vec4 a, b, c, d, l, m; float pour, wide; vec4 g; bool multi; };
enum { WATER, HONEY, SLIME, PAINT, CHROME, FERRO, JELLY, PUTTY, FOAM, SAND, GLITTER, FILINGS, CHOCO, LAVA, GUM, PEARL,
       SNOW, FLOUR, MOON, FIZZ, BOOM, SUGAR, GLOW, BEADS, BEARINGS, GEMS, SPRINKLES, CONFETTI, STYRO, PEBBLES, CORN, COAL, NMAT, POPPED = NMAT, FIRE, FROTH, CARAMEL, NALL }; // the last four only appear by reaction; sim.comp has the recipes
static const Mat MATS[NALL] = {
 { "water", 0x5cc4f0, { 1.0f, 300e3f, 0, 0 }, { 0, 0, 0, 2 }, { 0.5f, 0, 5000, 0 }, { 0, .20f, 0, 1.5f }, { 0, .03f, .05f, 0 }, { 0, 1, .40f, .25f }, 170, 5 },
 { "honey", 0xf09a14, { 1.4f, 260e3f, 70e3f, .020f }, { 9, 0, .05f, 0 }, { 40, 200, 11000, 0 }, { 0, .04f, 0, .2f }, { 0, .04f, .16f, 0 }, { 0, 1, .60f, .9f }, 95, 4.5f },
 { "slime", 0x74dc3c, { 1.1f, 230e3f, 10e3f, .40f }, { 9, 0, .07f, 0 }, { 40, 200, 11000, 0 }, { 0, .04f, 0, .2f }, { 0, .05f, .55f, 0 }, { 0, 1, .8f, 1.0f }, 95, 7 },
 { "paint", 0xe8362c, { 1.2f, 280e3f, 25e3f, .012f }, { 9, 0, .03f, 0 }, { 14, 60, 9000, 0 }, { 0, .10f, 0, .2f }, { 0, .07f, 1, 0 }, { 0, 1, 1, 1.0f }, 120, 5 },
 { "chrome", 0xf2f3f6, { 3.6f, 300e3f, 0, 0 }, { 0, 0, 0, 5 }, { 0, 0, 15000, 1 }, { 0, 0, 0, .3f }, { 1, .02f, 1, 0 }, { 0, 1, 1, 0 }, 150, 4 },
 { "ferro", 0x17161c, { 1.6f, 300e3f, 0, 0 }, { 0, 0, 0, 24 }, { 6, 0, 5000, 2 }, { 1, .05f, 0, .3f }, { 0, .04f, 1, .06f }, { 0, 1, 1, .2f }, 130, 5 },
 { "jelly", 0xf2385e, { 1.0f, 230e3f, 120e3f, 0 }, { 3.0f, 0, 0, 0 }, { 8, 0, 0, 0 }, { 0, 0, 1, .2f }, { 0, .05f, .28f, 0 }, { 0, 1, .55f, .15f }, 90, 9 },
 { "putty", 0xf28a5a, { 1.5f, 230e3f, 60e3f, 0 }, { .055f, 0, .10f, 0 }, { 30, 60, 0, 0 }, { 0, .01f, 0, .2f }, { 0, .55f, 1, 0 }, { 0, 1, 1, .9f }, 80, 8 },
 { "foam", 0xfdfaf6, { .30f, 330e3f, 22e3f, 0 }, { .10f, 0, .06f, 0 }, { 14, 40, 0, 0 }, { 0, .02f, 0, .2f }, { 0, .60f, .95f, .05f }, { 0, 1, .4f, 1.6f }, 90, 9 },
 { "sand", 0xe6bf80, { 1.6f, 250e3f, 60e3f, 0 }, { .004f, .55f, .005f, 0 }, { 12, 0, 0, 0 }, { 0, .004f, 0, .2f }, { 0, .95f, 1, 0 }, { 1, 1, 1, .3f }, 150, 4.5f },
 { "glitter", 0xf4d060, { .9f, 250e3f, 20e3f, 0 }, { .002f, .30f, 0, 0 }, { 3, 0, 0, 0 }, { 0, 0, 0, .2f }, { 1, .3f, 1, 0 }, { 2, 0, 1, 0 }, 110, 5 },
 { "filings", 0x35353b, { 2.0f, 250e3f, 30e3f, 0 }, { .002f, .35f, 0, 0 }, { 8, 0, 0, 2 }, { .55f, 0, 0, .3f }, { 1, .3f, 1, 0 }, { 3, 0, 1, 0 }, 130, 6 },
 { "choco", 0x6b3a1e, { 1.2f, 260e3f, 70e3f, .010f }, { 9, 0, .04f, 0 }, { 40, 200, 11000, 0 }, { 0, .03f, 2, .035f }, { 0, .12f, 1, 0 }, { 0, 1, 1, 1.0f }, 110, 5 },
 { "lava", 0xe2571a, { 2.2f, 260e3f, 70e3f, .030f }, { 9, 0, .04f, 0 }, { 30, 60, 10000, 3 }, { 0, .02f, 2, .045f }, { 0, .75f, 1, 0 }, { 0, 1, 1, 2.0f }, 90, 6 },
 { "gum", 0xff8fc0, { 1.1f, 230e3f, 45e3f, .10f }, { 9, 0, .12f, 0 }, { 120, 500, 14000, 0 }, { 0, .02f, 0, .2f }, { 0, .16f, .88f, 0 }, { 0, 1, 1, 1.3f }, 130, 6 },
 { "pearl", 0xe9dcf4, { 1.1f, 270e3f, 45e3f, .016f }, { 9, 0, .04f, 0 }, { 25, 120, 11000, 0 }, { 0, .05f, 0, .2f }, { 0, .07f, .9f, 1 }, { 0, 1, 1, 1.4f }, 110, 5 },
 // powders
 { "snow", 0xf4f8ff, { .35f, 250e3f, 40e3f, 0 }, { .035f, .45f, .03f, 0 }, { 14, 30, 0, 0 }, { 0, .004f, 0, .25f }, { 0, .75f, 1, 0 }, { 14, 1, 1, .3f }, 80, 9, { 0, 0, 5, 1 } },
 { "flour", 0xf3e6cf, { .6f, 250e3f, 30e3f, 0 }, { .004f, .50f, .01f, 0 }, { 14, 0, 0, 0 }, { 0, .006f, 0, .15f }, { 0, .95f, 1, 0 }, { 5, 1, 1, .5f }, 100, 6, { 0, 0, 3.5f, 1 } },
 { "moon sand", 0x7c8cf0, { 1.5f, 250e3f, 90e3f, 0 }, { .07f, .60f, .08f, 0 }, { 25, 40, 0, 0 }, { 0, .01f, 0, .2f }, { 0, .9f, 1, 0 }, { 1, 1, 1, .5f }, 90, 8, { 0, 0, 0, 1 } },
 { "fizz", 0xff9ad2, { .9f, 250e3f, 50e3f, 0 }, { .004f, .50f, .005f, 0 }, { 12, 0, 0, 0 }, { 0, .004f, 0, .2f }, { 0, .9f, 1, 0 }, { 14, 1, 1, .3f }, 120, 5, { 0, 0, .5f, 1 } },
 { "boom", 0x3a3740, { 1.4f, 250e3f, 50e3f, 0 }, { .003f, .55f, 0, 0 }, { 12, 0, 0, 0 }, { 0, .004f, 0, 1.0f }, { 0, .8f, 1, 0 }, { 1, 1, 1, .3f }, 120, 4, { 0, 0, 0, 1 } },
 { "sugar", 0xffffff, { 1.3f, 250e3f, 60e3f, 0 }, { .003f, .50f, .003f, 0 }, { 10, 0, 0, 0 }, { 0, .004f, 0, .2f }, { 0, .5f, 1, 0 }, { 14, 1, 1, .2f }, 130, 4.5f, { 0, 0, 0, 1 } },
 { "glow", 0x2ff0b8, { .6f, 250e3f, 20e3f, 0 }, { .002f, .30f, 0, 0 }, { 3, 0, 0, 0 }, { 0, 0, 0, .2f }, { 0, .5f, 1, 0 }, { 6, 0, 1, 0 }, 80, 6, { 0, 0, 2, 1 } },
 // big grains
 { "beads", 0x35a7ff, { 1.05f, 250e3f, 50e3f, 0 }, { 0, .12f, 0, 0 }, { 4, 0, 0, 0 }, { 0, 0, 0, .2f }, { 0, .04f, .45f, 0 }, { 4, 0, 1, 0 }, 110, 8, { 1.75f, .10f, .2f, 1 }, true },
 { "bearings", 0xe4e8ee, { 3.0f, 250e3f, 50e3f, 0 }, { 0, .08f, 0, 0 }, { 2, 0, 0, 2 }, { .5f, 0, 0, .2f }, { 1, .05f, 1, 0 }, { 4, 0, 1, 0 }, 140, 7, { 1.35f, 0, 0, 1 } },
 { "gems", 0xe0245e, { 2.0f, 250e3f, 50e3f, 0 }, { 0, .35f, 0, 0 }, { 5, 0, 0, 0 }, { 0, 0, 0, .2f }, { 0, .02f, .3f, 0 }, { 7, 0, 1, 0 }, 120, 8, { 1.6f, .22f, 0, 1 }, true },
 { "sprinkles", 0xff6fb0, { 1.0f, 250e3f, 50e3f, 0 }, { 0, .45f, 0, 0 }, { 6, 0, 0, 0 }, { 0, 0, 0, .2f }, { 0, .15f, 1, 0 }, { 8, 0, 1, 0 }, 110, 7, { .95f, .05f, .3f, 1 }, true },
 { "confetti", 0xffd21f, { .12f, 250e3f, 50e3f, 0 }, { 0, .35f, 0, 0 }, { 6, 0, 0, 0 }, { 0, 0, 0, .2f }, { .25f, .3f, 1, 0 }, { 9, 0, 1, 0 }, 60, 13, { 1.1f, .15f, 7, 1 }, true },
 { "styro", 0xfcfcfa, { .06f, 250e3f, 50e3f, 0 }, { 0, .20f, 0, 0 }, { 4, 0, 0, 0 }, { 0, 0, 0, .2f }, { 0, .8f, 1, 0 }, { 4, 0, 1, 0 }, 70, 10, { 1.25f, .30f, 3, 1 } },
 { "pebbles", 0x938a80, { 2.4f, 250e3f, 60e3f, 0 }, { 0, .65f, 0, 0 }, { 12, 0, 0, 0 }, { 0, 0, 0, .2f }, { 0, .5f, 1, 0 }, { 10, 0, 1, 0 }, 130, 9, { 1.75f, .40f, 0, 1 } },
 { "corn", 0xf2ae1c, { 1.3f, 250e3f, 50e3f, 0 }, { 0, .45f, 0, 0 }, { 6, 0, 0, 0 }, { 0, 0, 0, .15f }, { 0, .12f, 1, 0 }, { 11, 0, 1, 0 }, 120, 7, { 1.2f, .10f, 0, 1 } },
 { "coal", 0x2b2930, { 1.4f, 250e3f, 60e3f, 0 }, { 0, .65f, 0, 0 }, { 12, 0, 0, 0 }, { 0, 0, 0, .10f }, { 0, .35f, 1, 0 }, { 10, 0, 1, 0 }, 120, 9, { 2.0f, .28f, 0, 1 } },
 // made by reactions
 { "popcorn", 0xfff3d0, { .15f, 250e3f, 50e3f, 0 }, { 0, .50f, 0, 0 }, { 6, 0, 0, 0 }, { 0, 0, 0, .3f }, { 0, .7f, 1, 0 }, { 12, 0, 1, 0 }, 60, 9, { 2.25f, .12f, 1.5f, 1 } },
 { "fire", 0xff8020, { .9f, 260e3f, 0, 0 }, { 0, 0, 0, 1 }, { 2, 0, 0, 3 }, { 0, 0, 0, 0 }, { 0, .5f, 0, 0 }, { 13, 0, 1, 0 }, 60, 9, { 0, 0, 1.5f, 1 } },
 { "froth", 0xff9ad2, { .18f, 300e3f, 10e3f, .06f }, { .5f, 0, .04f, 0 }, { 8, 30, 0, 0 }, { 0, .02f, 0, .2f }, { 0, .5f, .9f, .08f }, { 0, 1, .45f, 1.5f }, 60, 9, { 0, 0, 0, 2.2f } },
 { "caramel", 0xc8700f, { 1.3f, 260e3f, 70e3f, .012f }, { 9, 0, .04f, 0 }, { 40, 200, 11000, 0 }, { 0, .03f, 2, .05f }, { 0, .04f, .15f, 0 }, { 0, 1, .7f, .9f }, 110, 5, { 0, 0, 0, 1 } } };
static const u32 COLORS[11] = { 0xe8362c, 0xf58220, 0xffd21f, 0x3fc04a, 0x18b5b0, 0x2a62e0, 0x8a3fe0, 0xff6fb0, 0xfafafa, 0x1a1a20, 0 };
enum { FINGER, BALL, BLOCK, CUP, BOWL, DUCK, FUNNEL, SHELF, MIXER, STAR, TIERS, MAGNET, TAP, PLATE, NTHING };
static const char* THING_NAME[NTHING] = { "", "ball", "block", "cup", "bowl", "duck", "funnel", "shelf", "mixer", "star", "tiers", "magnet", "tap", "hot plate" };
static const float THING_HX[NTHING] = { 1, 13, 15, 17, 22, 20, 21, 30, 20, 17, 32, 13, 8, 20 }, THING_HY[NTHING] = { 1, 13, 9, 19, 13, 19, 15, 4, 20, 17, 38, 5, 9, 4 };
enum { T_POUR, T_DROP, T_GRAB, T_POKE, T_MAGNET, T_BLOW, T_HEAT, T_CHILL, T_WALL, T_ERASE, NTOOL };
static const char* TOOL_NAME[NTOOL] = { "pour", "drop", "grab", "poke", "magnet", "blow", "heat", "chill", "wall", "erase" };
static const int NSCENE = 22, NIGHT = 15, ORDER[NSCENE] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 9 };
static const char* SCENES[NSCENE] = { "pour over", "magnets", "paint", "fountain", "slime", "jelly", "lava", "sand", "chrome", "empty", "beads", "popcorn", "snow", "boom", "volcano", "night", "candy", "confetti", "pinball", "campfire", "castle", "dough" };

struct Thing { int type; vec2 p, v, want; float ang, om, wantAng, s; int mat, col; int left; float acc; };
struct Input { float mx = 0, my = 0, wheel = 0; bool l = false, r = false, m = false, lhit = false, rhit = false, mhit = false; bool key[256] = {}, hit[256] = {}; vec2 shove = { 0, 0 }; };

static vec4 absorb(u32 c, float temp) { vec4 v = rgb(c); auto k = [](float x) { return -logf(tmax(powf(x, 2.2f), 0.015f)); }; return V4(k(v.x), k(v.y), k(v.z), temp); }

struct App {
    static constexpr float DT = 1.0f / 1200; Font font; Gpu* g = 0; Audio* au = 0; Input in; UBO U; std::vector<Emit> em; std::vector<Quad> ui; std::vector<Thing> th; std::vector<float> wall; bool wallDirty = true, wipe = true;
    int tool = T_POUR, mat = HONEY, col = -1, shp = 0, scene = 0, backdrop = 0, held = -1, sub = 0; bool openFloor = false, paused = false, slow = false, zerog = false, mute = false, hide = false, uiGrab = false, wasPour = false, fullReq = false; float size = 1, t = 0, acc = 0, rate = 1, busy = 0, W = 1600, H = 900, S = 1, shakeT = 0, note = 0; vec2 grabOff = { 0, 0 }, mw = { 0, 0 }, mv = { 0, 0 }, tv = { 0, 0 }, lastWall = { 0, 0 }; float accPour = 0; const char* tip = 0;

    void init(Gpu* gg, Audio* a) { g = gg; au = a; font.bake(); wall.assign(NN, 99); memset(&U, 0, sizeof U); for (int i = 0; i < NALL; i++) { const Mat& m = MATS[i]; vec4 r[7] = { m.a, m.b, m.c, m.d, m.l, m.m, m.g }; if (r[6].w == 0) r[6].w = 1; memcpy(&U.mats[i * 7], r, sizeof r); } load(0); }
    u32 colorOf(int m, int c) const { if (c < 0) return MATS[m].col; if (c < 10) return COLORS[c]; float h = t * 0.35f; auto f = [&](float o) { return (u32)(255 * clampf(0.55f + 0.5f * cosf(6.2832f * (h + o)), 0.02f, 1)); }; return f(0) << 16 | f(0.67f) << 8 | f(0.33f); }
    float hotness(int m) const { return m == CHOCO ? 0.72f : m == LAVA ? 1.0f : 0; }
    static float gap(int m) { return MATS[m].g.x > 0 ? 2.05f * MATS[m].g.x : 0.5f; } // how far apart new grains start
    float warm = 0; int backWas = -1;
    void put(vec2 p, vec2 v, int m, vec4 K, float z, bool own = false) { if (em.size() > 200000) return; if (own && MATS[m].multi) K = absorb(COLORS[tmin(8, (int)(rnd() * (m == SPRINKLES ? 9 : 8)))], 0); K.w = tmax(K.w, warm); Emit e = { p, v, K, (u32)m, z, rnd(), 0 }; em.push_back(e); }
    // A round jet: `half` wide, moving at v, for T seconds.
    void jet(vec2 p, vec2 v, float half, int m, int c, float T, float& carry) {
        float sp = tmax(len(v), 1.0f); vec2 d = v * (1 / sp), n = V2(-d.y, d.x); carry += sp * T * 2 * half / (gap(m) * gap(m)) * (MATS[m].g.x > 0 ? 0.55f : 1); int k = (int)carry; carry -= k; vec4 K = absorb(colorOf(m, c), hotness(m));
        for (int i = 0; i < k; i++) { float a = rnd(-1, 1); put(p + n * (a * half) + d * (rnd() * sp * T), v, m, K, clampf(0.5f + 0.34f * sinf(t * 9 + a * 2.2f) + 0.2f * sinf(t * 23 - a * 5), 0, 1), c < 0); } }
    static float sil(int k, vec2 p) { // shapes for the drop tool, inside when negative, radius 1
        if (k == 0) return len(p) - 1; if (k == 1) return tmax(fabsf(p.x), fabsf(p.y)) - 0.86f; if (k == 2) { float a = atan2f(p.x, p.y), r = len(p); a = fabsf(fmodf(a + PI + PI / 5, PI * 2 / 5) - PI / 5); return r * (cosf(a) + 1.05f * sinf(a)) - 0.62f * 1.05f - 0.0f; }
        if (k == 3) { float x = fabsf(p.x) * 1.15f, y = p.y * 1.15f + 0.25f, q = x * x + y * y - 0.8f; return (y > -1.2f ? q * q * q - x * x * y * y * y * 1.6f : 1); } float r = len(p); return tmax(r - 1, 0.45f - r); }
    void stamp(int k, vec2 c, float r, int m, int cc) { vec4 K = absorb(colorOf(m, cc), hotness(m)); float g = gap(m); int n = (int)(r / g) + 2; for (int y = -n; y <= n; y++) for (int x = -n; x <= n; x++) { vec2 q = V2(x * g, y * g); if (sil(k, q * (1 / r)) < 0) put(c + q + V2(rnd(-.06f, .06f), rnd(-.06f, .06f)), V2(0, 0), m, K, 0.5f + 0.3f * sinf(q.x * 0.35f) * cosf(q.y * 0.28f + 1), cc < 0); } }
    void fill(float x0, float y0, float x1, float y1, int m, int cc) { vec4 K = absorb(colorOf(m, cc), hotness(m)); float g = gap(m), e = g > 0.6f ? g * 0.5f : 0; for (float y = y0 + e; y < y1; y += g) for (float x = x0 + e; x < x1; x += g) put(V2(x + rnd(-.08f, .08f), y + rnd(-.08f, .08f)), V2(0, 0), m, K, 0.5f + 0.35f * sinf(x * 0.13f + 2 * sinf(y * 0.09f)) * sinf(y * 0.21f), cc < 0); }
    int add(int type, float x, float y, float s = 1, float deg = 0, int m = HONEY, int c = -1, int left = -1) { if (th.size() >= 31) return -1; Thing q = {}; q.type = type; q.p = q.want = V2(x, y); q.s = s; q.ang = q.wantAng = deg * PI / 180; q.mat = m; q.col = c; q.left = left; th.push_back(q); return (int)th.size() - 1; }
    void line(vec2 a, vec2 b, float r) { vec2 d = b - a; float dd = tmax(dot(d, d), 1e-6f); for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { vec2 q = V2((float)x, (float)y) - a; float k = clampf(dot(q, d) / dd, 0, 1); float& w = wall[y * GW + x]; w = tmin(w, len(q - d * k) - r); } wallDirty = true; }
    void clearAll() { em.clear(); wipe = true; }
    void load(int k) {
        scene = k; em.clear(); th.clear(); wall.assign(NN, 99); wallDirty = wipe = true; held = -1; openFloor = false; size = 1; col = -1; zerog = false; const float w = GW, f = 2.5f; if (backWas >= 0) { backdrop = backWas; backWas = -1; }
        if (k == 0) { add(DUCK, 186, 78, 2.3f); add(SHELF, 186, 30, 1.7f); add(TAP, 205, 196, 1.2f, 0, HONEY, -1, 34000); add(TAP, 128, 196, 1, 0, GUM, -1, 16000); add(CUP, 316, 28, 1.4f); tool = T_POUR; mat = SLIME; }
        if (k == 1) { line(V2(3, 58), V2(238, 58), 2.6f); line(V2(238, 58), V2(238, 92), 2.6f); fill(4, 62, 235, 76, FERRO, -1); for (int i = 0; i < 4; i++) add(MAGNET, 32 + i * 58.0f, 28, 1.8f, 90); add(MAGNET, 312, 92, 1.7f, 0); fill(258, 140, 366, 158, FILINGS, -1); tool = T_MAGNET; mat = FERRO; }
        if (k == 2) { static const int c[5] = { 2, 5, 0, 8, 4 }; for (int i = 0; i < 5; i++) fill(4 + i * 75.0f, f, 79 + i * 75.0f, 76, PAINT, c[i]); add(MIXER, 110, 44, 1.7f); add(MIXER, 272, 44, 1.7f); tool = T_POKE; mat = PAINT; size = 1.3f; }
        if (k == 3) { add(TIERS, 192, 84, 2.05f); add(TAP, 192, 200, 1.5f, 0, CHOCO, -1, 70000); static const int c[4] = { 0, 2, 0, 3 }; for (int i = 0; i < 4; i++) stamp(i & 1 ? 0 : 3, V2(26 + (i > 1 ? 262.0f : 0) + (i & 1) * 34.0f, 24), 13, JELLY, c[i]); tool = T_POUR; mat = PEARL; }
        if (k == 4) { fill(70, 60, 315, 112, SLIME, 4); fill(70, 112, 315, 116, GLITTER, -1); stamp(0, V2(130, 150), 17, SLIME, 7); stamp(0, V2(250, 150), 17, SLIME, 6); add(BALL, 192, 26, 1.5f); add(BALL, 104, 20, 1.1f); add(BALL, 280, 20, 1.1f); tool = T_GRAB; mat = GLITTER; size = 1.5f; }
        if (k == 5) { static const int c[6] = { 0, 1, 2, 3, 5, 6 }; for (int r = 0; r < 2; r++) for (int i = 0; i < 4 - r; i++) add(BALL, 57 + r * 45 + i * 90.0f, 62 + r * 46.0f, 0.55f); for (int i = 0; i < 6; i++) stamp(i % 5, V2(46 + i * 58.0f, 180), 26, JELLY, c[i]); for (int i = 0; i < 3; i++) stamp(i == 1 ? 3 : 0, V2(102 + i * 90.0f, 28), 24, JELLY, 7 - i * 3); tool = T_DROP; mat = JELLY; }
        if (k == 6) { line(V2(4, 128), V2(196, 92), 4); line(V2(176, 4), V2(176, 48), 4); fill(182, f, w - 5, 46, WATER, -1); add(TAP, 40, 192, 1.4f, 0, LAVA, -1, 45000); add(PLATE, 84, 8, 2.4f); fill(24, 14, 150, 34, CHOCO, -1); stamp(0, V2(340, 70), 15, FOAM, -1); tool = T_HEAT; mat = LAVA; size = 1.4f; }
        if (k == 7) { line(V2(70, 212), V2(70, 150), 3); line(V2(70, 150), V2(183, 104), 3); line(V2(314, 212), V2(314, 150), 3); line(V2(314, 150), V2(201, 104), 3); for (int i = 0; i < 6; i++) fill(76, 152 + i * 9.0f, 308, 161 + i * 9.0f, SAND, i % 3 == 0 ? -1 : i % 3 == 1 ? 7 : 4); add(STAR, 192, 58, 1.2f); tool = T_POUR; mat = SAND; }
        if (k == 8) { add(STAR, 192, 62, 0.8f); add(BOWL, 192, 48, 2.8f); add(TAP, 192, 198, 1.2f, 0, CHROME, -1, 26000); add(BALL, 78, 74, 1.4f); add(TAP, 78, 198, 1.1f, 0, PEARL, 7, 18000); add(BALL, 306, 74, 1.4f); add(TAP, 306, 198, 1.1f, 0, PEARL, 4, 18000); tool = T_POKE; mat = CHROME; }
        if (k == 9) { tool = T_POUR; }
        if (k == 10) { for (int r = 0; r < 4; r++) for (int i = 0; i < 9 + (r & 1); i++) { vec2 p = V2(56 + i * 34.0f - (r & 1) * 17, 158 - r * 27.0f); line(p, p + V2(0.1f, 0), 3.2f); } for (int i = 1; i < 6; i++) line(V2(i * 64.0f, 3), V2(i * 64.0f, 34), 1.6f); add(TAP, 150, 202, 1.4f, 0, BEADS, -1, 850); add(TAP, 234, 202, 1.4f, 0, GEMS, -1, 850); tool = T_POUR; mat = BEARINGS; }
        if (k == 11) { line(V2(120, 7), V2(110, 118), 3); line(V2(264, 7), V2(274, 118), 3); add(PLATE, 192, 10, 3.2f); fill(126, 21, 258, 47, CORN, -1); add(BOWL, 60, 30, 1.6f); add(DUCK, 326, 34, 1.4f); tool = T_POUR; mat = SUGAR; }
        if (k == 12) { line(V2(3, 44), V2(96, 12), 5); line(V2(300, 6), V2(381, 58), 5); add(DUCK, 150, 34, 1.7f); add(SHELF, 246, 96, 1.5f, 12); add(BLOCK, 238, 13, 1.3f); for (int i = 0; i < 26000; i++) put(V2(rnd(4, 380), rnd(66, 212)), V2(0, 0), SNOW, absorb(MATS[SNOW].col, 0), rnd()); add(TAP, 60, 202, 1.6f, 0, SNOW, -1, 9000); add(TAP, 192, 202, 1.6f, 0, SNOW, -1, 9000); add(TAP, 324, 202, 1.6f, 0, SNOW, -1, 9000); tool = T_HEAT; mat = SNOW; }
        if (k == 13) { fill(8, f, 236, 7, BOOM, -1); fill(236, f, 336, 24, BOOM, -1); fill(244, 25, 330, 41, PEBBLES, -1); fill(246, 42, 328, 60, CONFETTI, -1); line(V2(236, 14), V2(236, 74), 2.4f); line(V2(338, 4), V2(338, 74), 2.4f); add(BALL, 120, 60, 0.9f); fill(90, 74, 150, 78, BOOM, -1); tool = T_HEAT; mat = BOOM; size = 0.7f; }
        if (k == 14) { line(V2(100, 4), V2(170, 92), 4.5f); line(V2(284, 4), V2(214, 92), 4.5f); for (int i = 0; i < 6; i++) fill(118 + i * 8.0f, f + i * 11, 266 - i * 8.0f, f + 11 + i * 11, FIZZ, i % 3 == 0 ? 7 : i % 3 == 1 ? 1 : 2); add(TAP, 192, 196, 1.1f, 0, WATER, 5, 9000); tool = T_POUR; mat = WATER; }
        if (k == NIGHT) { backWas = backdrop; backdrop = 3; fill(4, f, 380, 56, WATER, 5); add(MIXER, 192, 40, 1.6f); add(TAP, 90, 200, 1.4f, 0, GLOW, -1, 7000); add(TAP, 192, 200, 1.4f, 0, GLOW, 7, 7000); add(TAP, 294, 200, 1.4f, 0, GLOW, 2, 7000); tool = T_POKE; mat = GLOW; }
        if (k == 16) { add(BOWL, 192, 46, 2.7f); for (int i = 0; i < 3; i++) stamp(0, V2(166 + i * 26.0f, 66), 12.5f, FOAM, i == 0 ? 7 : i == 1 ? -1 : 2); add(TAP, 192, 200, 1.3f, 0, CHOCO, -1, 13000); add(TAP, 150, 200, 1.2f, 0, SPRINKLES, -1, 420); add(TAP, 234, 200, 1.2f, 0, SPRINKLES, -1, 420); stamp(3, V2(46, 24), 18, JELLY, 0); stamp(4, V2(338, 24), 18, JELLY, 3); fill(20, 50, 76, 62, SUGAR, -1); tool = T_POUR; mat = SPRINKLES; }
        if (k == 17) { fill(4, f, 380, 34, CONFETTI, -1); fill(110, 36, 274, 64, STYRO, -1); add(MIXER, 86, 40, 1.7f); add(MIXER, 298, 40, 1.7f); tool = T_BLOW; mat = CONFETTI; size = 1.5f; }
        if (k == 18) { line(V2(3, 40), V2(150, 14), 3); line(V2(381, 40), V2(234, 14), 3); line(V2(3, 156), V2(120, 128), 3); line(V2(381, 156), V2(264, 128), 3); static const float px[5] = { 150, 234, 192, 126, 258 }, py[5] = { 108, 108, 74, 74, 74 }; for (int i = 0; i < 5; i++) add(i == 2 ? STAR : BALL, px[i], py[i], i == 2 ? 0.9f : 0.75f); add(MAGNET, 60, 78, 1.2f, 90); add(MAGNET, 324, 78, 1.2f, 90); add(TAP, 50, 200, 1.4f, 0, BEARINGS, -1, 700); add(TAP, 334, 200, 1.4f, 0, BEARINGS, 2, 700); tool = T_MAGNET; mat = BEARINGS; }
        if (k == 19) { line(V2(92, 4), V2(84, 34), 3); line(V2(292, 4), V2(300, 34), 3); warm = 0.6f; fill(96, f, 288, 34, COAL, -1); warm = 0; for (int i = 0; i < 4; i++) stamp(i & 1 ? 1 : 0, V2(126 + i * 44.0f, 62 + (i & 1) * 8.0f), 13, SUGAR, -1); fill(170, 104, 214, 116, CORN, -1); add(TAP, 344, 196, 1.2f, 0, WATER, -1, 0); add(CUP, 344, 28, 1.3f); tool = T_POUR; mat = WATER; }
        if (k == 20) { fill(64, f, 320, 20, MOON, -1); fill(104, 20, 144, 66, MOON, 5); fill(240, 20, 280, 66, MOON, 5); fill(144, 20, 240, 46, MOON, 7); for (int i = 0; i < 3; i++) { fill(104 + i * 16.0f, 66, 112 + i * 16.0f, 73, MOON, 5); fill(240 + i * 16.0f, 66, 248 + i * 16.0f, 73, MOON, 5); } for (int i = 0; i < 5; i++) fill(150 + i * 19.0f, 46, 158 + i * 19.0f, 53, MOON, 7); fill(4, f, 50, 15, WATER, -1); fill(334, f, 380, 15, WATER, -1); add(STAR, 40, 140, 0.8f); tool = T_POKE; mat = MOON; size = 1.2f; }
        if (k == 21) { fill(50, f, 334, 40, FLOUR, -1); add(MIXER, 126, 38, 1.5f); add(MIXER, 258, 38, 1.5f); add(TAP, 192, 200, 1.2f, 0, WATER, -1, 8000); tool = T_POUR; mat = WATER; }
    }
    vec2 toWorld(float x, float y) const { return V2((x - U.view.x) / U.view.z * GW, GH - (y - U.view.y) / U.view.w * GH); }
    int thingAt(vec2 p) const { for (int i = (int)th.size() - 1; i >= 0; i--) { const Thing& q = th[i]; vec2 d = p - q.p; float c = cosf(q.ang), s = sinf(q.ang); if (fabsf(c * d.x + s * d.y) < THING_HX[q.type] * q.s + 2 && fabsf(-s * d.x + c * d.y) < THING_HY[q.type] * q.s + 2) return i; } return -1; }

    // ---- interface
    void quad(float x, float y, float w, float h, vec4 a, vec4 c, vec4 b) { Quad q = { V4(x, y, w, h), a, c, b }; ui.push_back(q); }
    void box(float x, float y, float w, float h, float r, vec4 c, float puff = 0) { quad(x, y, w, h, V4(0, 0, 0, 0), c, V4(0, r, 0, puff)); }
    void shadow(float x, float y, float w, float h, float r, float soft, float a) { quad(x - soft, y - soft, w + soft * 2, h + soft * 2, V4(0, 0, 0, 0), V4(0.25f, 0.13f, 0.12f, a), V4(0, r, soft, 0)); }
    void text(float x, float y, const char* s, float h, vec4 c, float align = 0) { float k = h / 7, u = k / Font::U; x -= font.width(s, h) * align; for (; *s; s++) { int id = font.map[(u8)*s]; if (id < 0) continue; if (*s != ' ') { float gx = (float)(id % 16 * Font::CW), gy = (float)(id / 16 * Font::CH); quad(x - Font::OX * u, y - Font::BY * u, Font::CW * u, Font::CH * u, V4(gx / Font::W, gy / Font::H, (gx + Font::CW) / Font::W, (gy + Font::CH) / Font::H), c, V4(1, 0, 0, 0)); } x += (GLYPHS[id].w + 1.15f) * k; } }
    bool over(float x, float y, float w, float h) const { return in.mx >= x && in.my >= y && in.mx < x + w && in.my < y + h; }
    bool button(float x, float y, float w, float h, bool on, vec4 tint) { bool o = over(x, y, w, h) && !uiGrab; bool d = o && in.l; float n = d ? 1.5f * S : 0; shadow(x + 1, y + 3 * S - n, w - 2, h, 11 * S, 5 * S, on ? 0.22f : 0.13f); vec4 c = on ? tint : dark() ? V4(.27f, .26f, .33f, 1) : V4(1, .985f, .965f, 1); if (o && !on) c = V4(lerpf(c.x, tint.x, .22f), lerpf(c.y, tint.y, .22f), lerpf(c.z, tint.z, .22f), 1); box(x, y + n, w, h, 11 * S, c, 1); return o && in.lhit; }
    bool dark() const { return backdrop == 3; }
    vec4 ink(bool on = false) const { return on ? V4(1, 1, 1, 1) : dark() ? V4(.90f, .88f, .93f, 1) : V4(.33f, .24f, .25f, 1); }
    void tick(float f) { if (au) au->pop(f); }
    void layout() {
        ui.clear(); tip = 0; if (hide) return; const vec4 PINK = rgb(0xf2647f), TEAL = rgb(0x2fae9f), GOLD = rgb(0xee9a2e); float x = 14 * S, y = 8 * S, h = 28 * S;
        for (int j = 0; j < NSCENE; j++) { int i = ORDER[j]; if (j == 10) { x = 14 * S; y += 34 * S; } float w = font.width(SCENES[i], 14 * S) + 20 * S; if (button(x, y, w, h, i == scene, TEAL)) { load(i); tick(520 + j * 20.0f); } text(x + w / 2 + 1 * S, y + 19.5f * S, SCENES[i], 14 * S, ink(i == scene), 0.5f); x += w + 7 * S; } y = 8 * S;
        struct Tg { const char* n; bool on; int id; }; Tg tg[7] = { { "pause", paused, 0 }, { "slow", slow, 1 }, { "float", zerog, 2 }, { "no floor", openFloor, 3 }, { "paper", false, 4 }, { "sound", !mute, 5 }, { "clear", false, 6 } }; x = W - 14 * S;
        for (int i = 6; i >= 0; i--) { float w = font.width(tg[i].n, 14 * S) + 20 * S; x -= w; if (button(x, y, w, h, tg[i].on, GOLD)) { toggle(tg[i].id); tick(700); } text(x + w / 2 + 1 * S, y + 19.5f * S, tg[i].n, 14 * S, ink(tg[i].on), 0.5f); x -= 7 * S; }
        // tools on the left, things on the right
        float top = 82 * S, bh = 66 * S, bw = 72 * S; for (int i = 0; i < NTOOL; i++) { float yy = top + i * (bh + 6 * S); bool on = i == tool; if (button(16 * S, yy, bw, bh, on, PINK)) { tool = i; tick(440 + i * 45.0f); } quad(16 * S + bw / 2 - 16 * S, yy + 8 * S, 32 * S, 32 * S, V4(0, 0, 0, 0), on ? ink(true) : V4(ink().x, ink().y, ink().z, .88f), V4(3, (float)i, 0, 0)); text(16 * S + bw / 2 + 1 * S, yy + 57 * S, TOOL_NAME[i], 13 * S, ink(on), 0.5f); }
        bh = 51 * S; bw = 76 * S; x = W - 16 * S - bw; for (int i = 1; i < NTHING; i++) { float yy = top + (i - 1) * (bh + 4.6f * S); if (button(x, yy, bw, bh, false, TEAL) && th.size() < 31) { held = add(i, mw.x, mw.y, i == TIERS ? 1.4f : 1.2f, i == MAGNET ? 90.0f : 0, mat, col); th[held].p = th[held].want = V2(clampf(mw.x, 8, GW - 8), clampf(mw.y, 8, GH - 8)); grabOff = V2(0, 0); uiGrab = fromShelf = true; tick(600); } float sc = 0.5f * tmin(30 / THING_HX[i], 13.5f / THING_HY[i]) * 2 * S * 0.98f; quad(x + 4 * S, yy + 1 * S, bw - 8 * S, 34 * S, V4(0, 0, 0, 0), i == DUCK ? rgb(0xf0b81c) : ink(), V4(4, (float)i, sc, 0)); text(x + bw / 2 + 1 * S, yy + 45 * S, THING_NAME[i], 12 * S, ink(), 0.5f); }
        // substances and colors along the bottom
        float pw = 68 * S, rh = 60 * S, tot = pw * 16 + 26 * S + 6 * 31 * S; x = (W - tot) / 2; y = H - 134 * S; shadow(x - 14 * S, y + 2 * S, tot + 22 * S, 126 * S, 22 * S, 9 * S, 0.13f); box(x - 14 * S, y, tot + 22 * S, 126 * S, 22 * S, dark() ? V4(.20f, .195f, .25f, 1) : V4(1, .985f, .965f, 1), 1);
        for (int i = 0; i < NMAT; i++) { float ry = y + 3 * S + rh * (i / 16), cx = x + pw * (i % 16 + 0.5f), cy = ry + 23 * S; bool o = over(x + pw * (i % 16), ry, pw, rh) && !uiGrab, on = i == mat; float r = (on ? 22 : o ? 23 : 20) * S; if (o && in.lhit) { mat = i; if (tool != T_DROP) tool = T_POUR; tick(330 + i * 18.0f); } if (on) quad(cx - 24.5f * S, cy - 24.5f * S, 49 * S, 49 * S, V4(0, 0, 0, 0), PINK, V4(5, 1.4f * S, 0, 0)); vec4 K = absorb(colorOf(i, on && i != LAVA ? col : -1), 0); quad(cx - r, cy - r, r * 2, r * 2, K, V4(1, 1, 1, 1), V4(2, (float)i, (float)i, MATS[i].multi && !(on && col >= 0) ? 1.0f : 0.0f)); text(cx, ry + 56 * S, MATS[i].name, 12 * S, on ? PINK : ink(), 0.5f); }
        x += pw * 16 + 26 * S; y += 16 * S; for (int i = 0; i < 12; i++) { int c = i - 1; float cx = x + 31 * S * (i % 6 + 0.5f), cy = y + (i < 6 ? 29 : 64) * S; bool o = over(cx - 15 * S, cy - 17 * S, 30 * S, 34 * S) && !uiGrab, on = c == col; if (o && in.lhit) { col = c; tick(800 + i * 30.0f); } float r = (o ? 13 : 11.5f) * S; if (on) quad(cx - 15.5f * S, cy - 15.5f * S, 31 * S, 31 * S, V4(0, 0, 0, 0), PINK, V4(5, 1.2f * S, 0, 0)); if (c < 0) { box(cx - r, cy - r, r * 2, r * 2, r, dark() ? V4(.35f, .34f, .42f, 1) : V4(.90f, .86f, .82f, 1), 1); text(cx + .5f * S, cy + 5 * S, "own", 9 * S, ink(), 0.5f); } else { vec4 q = rgb(colorOf(0, c)); box(cx - r - S, cy - r - S, r * 2 + 2 * S, r * 2 + 2 * S, r + S, V4(.35f, .25f, .25f, .28f)); box(cx - r, cy - r, r * 2, r * 2, r, q, 1.3f); if (c == 10) text(cx, cy + 4 * S, "?", 12 * S, V4(1, 1, 1, 1), 0.5f); } }
        // brush outline
        if (inBox() && held < 0 && thingHover < 0 && tool != T_POKE) { float r = radius() * U.view.z / GW; if (tool == T_DROP) { static const char* SH[5] = { "ball", "block", "star", "heart", "ring" }; text(in.mx, in.my - r - 8 * S, SH[shp], 14 * S, V4(ink().x, ink().y, ink().z, .75f), 0.5f); } vec4 c = dark() ? V4(1, 1, 1, .5f) : V4(.25f, .15f, .15f, .42f); r = tmax(r, 4.0f) + 2; quad(in.mx - r, in.my - r, r * 2, r * 2, V4(0, 0, 0, 0), c, V4(5, 0.8f * S, 0, 0)); }
        if (note > 0) text(U.view.x + U.view.z / 2, U.view.y + 26 * S, "the box is full, the oldest stuff gets recycled", 15 * S, V4(ink().x, ink().y, ink().z, tmin(1.0f, note)), 0.5f);
    }
    void toggle(int id) { if (id == 0) paused = !paused; if (id == 1) slow = !slow; if (id == 2) zerog = !zerog; if (id == 3) openFloor = !openFloor; if (id == 4) { backdrop = (backdrop + 1) % 4; backWas = -1; } if (id == 5) mute = !mute; if (id == 6) clearAll(); }
    bool inBox() const { return mw.x > 0 && mw.y > 0 && mw.x < GW && mw.y < GH; }
    float radius() const { switch (tool) { case T_POUR: return MATS[mat].wide * size; case T_DROP: return 15 * size; case T_POKE: return 7 * size; case T_WALL: return 3.2f * size; case T_ERASE: return 12 * size; case T_MAGNET: return 5; case T_GRAB: return 17 * size; default: return 26 * size; } }
    int thingHover = -1;

    void update(float dt, float w, float h) {
        W = w; H = h; S = tmin(W / 1600, H / 900); float l = hide ? 0 : 100 * S, tp = hide ? 0 : 78 * S, bt = hide ? 0 : 142 * S, aw = W - 2 * l, ah = H - tp - bt; float vw = tmin(aw, ah * GW / GH), vh = vw * GH / GW; U.view = V4(l + (aw - vw) / 2, tp + (ah - vh) / 2, vw, vh); U.res = V4(W, H, S, (float)backdrop); t += dt;
        // when the graphics card can't keep up, time runs slower instead of the picture stuttering
        busy = lerpf(busy, dt, 0.05f); if (busy > 0.022f) rate = tmax(0.35f, rate * 0.985f); else if (busy < 0.0185f) rate = tmin(1.0f, rate * 1.01f + 0.001f);
        vec2 m2 = toWorld(in.mx, in.my); mv = V2(lerpf(mv.x, (m2.x - mw.x) / tmax(dt, 0.001f), 0.5f), lerpf(mv.y, (m2.y - mw.y) / tmax(dt, 0.001f), 0.5f)); mw = m2;
        for (int k = 0; k < 256; k++) if (in.hit[k]) { if (k >= '0' && k <= '9') tool = k == '0' ? 9 : k - '1'; else switch (k) { case VK_SPACE: toggle(0); break; case 'S': toggle(1); break; case 'G': toggle(2); break; case 'F': toggle(3); break; case 'B': toggle(4); break; case 'M': toggle(5); break; case 'C': toggle(6); break; case 'R': load(scene); break; case 'H': hide = !hide; break; case 'X': shakeT = 0.7f; break; case VK_TAB: mat = (mat + (in.key[VK_SHIFT] ? NMAT - 1 : 1)) % NMAT; break; } }
        layout(); bool free = !uiGrab && inBox(); thingHover = free || held >= 0 ? thingAt(mw) : -1; if (!in.l && !in.r) uiGrab = false;
        // things: right button (or the grab tool) carries them
        if (held < 0 && free && thingHover >= 0 && (in.rhit || (in.lhit && tool == T_GRAB))) { held = thingHover; grabOff = th[held].p - mw; }
        if (free && thingHover >= 0 && (in.mhit || in.hit[VK_DELETE])) { th.erase(th.begin() + thingHover); thingHover = held = -1; tick(260); }
        if (free && in.lhit && thingHover >= 0 && th[thingHover].type == TAP && tool != T_GRAB && tool != T_ERASE) { Thing& q = th[thingHover]; q.left = q.left ? 0 : -1; if (q.left) { q.mat = mat; q.col = col; } uiGrab = true; tick(q.left ? 620.0f : 420.0f); }
        if (held >= (int)th.size()) held = -1; if (held >= 0) { Thing& q = th[held]; if (inBox()) fromShelf = false; if (!in.l && !in.r) { held = -1; if (fromShelf) { q.want = V2(GW / 2 + rnd(-40, 40), 110 + rnd(-20, 20)); q.p = q.want; q.v = V2(0, 0); fromShelf = false; } /* a plain click: put it in the middle */ vec2 p = q.want; if (p.x < 0 || p.y < 0 || p.x > GW || p.y > GH) { th.erase(th.begin() + (&q - th.data())); tick(260); } } else { q.want = mw + grabOff; if (in.wheel) { if (in.key[VK_SHIFT]) q.s = clampf(q.s * powf(1.08f, in.wheel), 0.35f, 3.2f); else q.wantAng += in.wheel * PI / 12; } float tw = (in.key['Q'] ? 1.0f : 0) - (in.key['E'] ? 1.0f : 0); q.wantAng += tw * dt * 2.5f; } }
        else if (in.wheel && free) { if (tool == T_DROP && in.key[VK_SHIFT]) shp = (shp + (in.wheel > 0 ? 1 : 4)) % 5; else if (thingHover >= 0 && in.key[VK_SHIFT]) th[thingHover].s = clampf(th[thingHover].s * powf(1.08f, in.wheel), 0.35f, 3.2f); else size = clampf(size * powf(1.12f, in.wheel), 0.35f, 3.0f); }

        // physics time
        acc += paused ? 0 : tmin(dt, 0.034f) * rate * (slow ? 0.25f : 1) / DT; sub = tmin((int)acc, 26); acc = tmin(acc - sub, 4.0f); float T = sub * DT; bool act = free && held < 0 && in.l && !(in.lhit && uiGrab), pull = free && held < 0 && in.r; vec2 gr = V2(0, zerog ? 0 : -350.0f); float ax = (in.key[VK_RIGHT] ? 1.0f : 0) - (in.key[VK_LEFT] ? 1.0f : 0), ay = (in.key[VK_UP] ? 1.0f : 0) - (in.key[VK_DOWN] ? 1.0f : 0); if (ax || ay) gr = V2(ax * 420, ay * 420 + (ay ? 0 : zerog ? 0 : -210)); if (shakeT > 0) { shakeT -= dt; gr = gr + V2(sinf(t * 43) * 2200, cosf(t * 37) * 1500 + 300); } gr = gr + in.shove;
        U.grav = V4(gr.x, gr.y, DT, t); float R = radius(); int kind = 0; float str = 0; vec2 tp2 = mw;
        if (act) switch (tool) {
        case T_POUR: { vec2 v = V2(clampf(mv.x * 0.25f, -120, 120), -MATS[mat].pour + clampf(mv.y * 0.15f, -60, 60)); if (T > 0) jet(mw, v, R, mat, col, T, accPour); } break;
        case T_DROP: if (in.lhit) { stamp(shp, mw, R, mat, col); tick(300); } break;
        case T_GRAB: kind = 1; break; case T_MAGNET: kind = 5; str = 42 * size; break; case T_BLOW: kind = 2; break; case T_HEAT: kind = 4; break; case T_CHILL: kind = 7; break;
        case T_WALL: line(in.lhit ? mw : lastWall, mw, R); lastWall = mw; break;
        case T_ERASE: { kind = 3; for (int y = tmax(0, (int)(mw.y - R - 2)); y < tmin(GH, (int)(mw.y + R + 3)); y++) for (int x = tmax(0, (int)(mw.x - R - 2)); x < tmin(GW, (int)(mw.x + R + 3)); x++) { float& q = wall[y * GW + x]; float d = R - len(V2((float)x, (float)y) - mw); if (d > q) { q = d; wallDirty = true; } } if (thingHover >= 0 && in.lhit) { th.erase(th.begin() + thingHover); thingHover = -1; } } break; }
        else if (pull) { if (tool == T_MAGNET) { kind = 6; str = 42 * size; } else { kind = 1; R = 17 * tmax(size, 1.0f); } }
        U.tool = V4(tp2.x, tp2.y, R, (float)kind); float ml = len(mv); vec2 mc = ml > 600 ? mv * (600 / ml) : mv; U.toolv = V4(mc.x, mc.y, str, T);

        // move the things, let the taps run
        int n = 0; auto put3 = [&](const Thing& q) { if (n < 32) { U.things[n * 3] = V4(q.p.x, q.p.y, q.ang, (float)q.type); U.things[n * 3 + 1] = V4(q.v.x, q.v.y, q.om, q.s); U.things[n * 3 + 2] = V4(0, 0, 0, 0); n++; } };
        if (T > 0) for (Thing& q : th) { vec2 v = (q.want - q.p) * 16; float vl = len(v); if (vl > 420) v = v * (420 / vl); q.v = V2(lerpf(q.v.x, v.x, 0.45f), lerpf(q.v.y, v.y, 0.45f)); if (vl < 0.4f) q.v = v; q.p = q.p + q.v * T; if (q.type == MIXER) q.wantAng += T * 3.2f; q.om = lerpf(q.om, clampf((q.wantAng - q.ang) * 14, -5, 5), 0.5f); q.ang += q.om * T;
            if (q.type == TAP && q.left) { float c = cosf(q.ang), s = sinf(q.ang), sp = MATS[q.mat].pour; vec2 d = V2(s, -c); int before = (int)em.size(); jet(q.p + d * (6.5f * q.s), d * sp + q.v, 3.0f * q.s, q.mat, q.col, T, q.acc); if (q.left > 0) q.left = tmax(0, q.left - ((int)em.size() - before)); } }
        for (const Thing& q : th) put3(q);
        if (tool == T_POKE && free && held < 0 && thingHover < 0) { static vec2 fp = { 0, 0 }; if (len(fp - mw) > 60 || !fingerOn) fp = mw; fingerOn = true; vec2 v = (mw - fp) * 20; float vl = len(v); if (vl > 420) v = v * (420 / vl); Thing q = {}; q.type = FINGER; q.v = T > 0 ? v : V2(0, 0); fp = fp + q.v * T; q.p = fp; q.s = 7 * size; put3(q); } else fingerOn = false;
        U.cnt[1] = n; U.cnt[2] = openFloor; U.cnt[3] = 0; heatPlates(T); if (g && g->emitted >= MAXP && !noted) { noted = true; note = 5; } if (g && g->emitted < MAXP) noted = false; note -= dt;

        if (au) { const i32* s = g->stats; auto lv = [&](int k, float full) { return clampf((s[k] / (float)tmax(1, s[k + 3]) - 5) / 90, 0, 1) * clampf(s[k + 3] / full, 0, 1); }; bool q = paused; au->liquid = q ? 0 : lv(1, 15000); au->sticky = q ? 0 : lv(2, 15000); au->grains = q ? 0 : lv(3, 12000); au->hum = kind >= 5 && kind <= 6 ? 1.0f : 0; if (s[7] && !mute) au->pop(520 + rnd(0, 420)); if (s[8] && !mute) au->bang = tmin(1.2f, au->bang + s[8] / 900.0f); if (s[9] && !mute) au->grains = tmax((float)au->grains, tmin(0.6f, s[9] / 60.0f)); au->air = kind == 2 ? 1.0f : 0; au->fire = kind == 4 ? 1.0f : 0; au->vol = mute ? 0 : 0.8f; }
        in.wheel = 0; in.lhit = in.rhit = in.mhit = false; memset(in.hit, 0, sizeof in.hit); in.shove = V2(0, 0);
    }
    bool fingerOn = false, noted = false, fromShelf = false;
    // Only one heat source goes to the shader at a time, so a hot plate borrows the tool slot whenever the hand isn't using it.
    void heatPlates(float) { if (U.tool.w != 0) return; static int turn = 0; int c = 0; for (const Thing& q : th) c += q.type == PLATE; if (!c) return; turn = (turn + 1) % c; int k = 0; for (const Thing& q : th) if (q.type == PLATE && k++ == turn) { vec2 up = V2(-sinf(q.ang), cosf(q.ang)); U.tool = V4(q.p.x + up.x * 6 * q.s, q.p.y + up.y * 6 * q.s, 24 * q.s, 4); } }
    void render() { const float* w = wallDirty ? wall.data() : 0; if (g->frame(U, em, ui, sub, wipe, w, font)) { wipe = false; wallDirty = false; } }
};
