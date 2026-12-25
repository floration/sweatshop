// solid.h - the "prerendered in a 3D program from a magazine CD" department: a small ray marcher
#pragma once
#include "clip.h"

enum { SH_TEXT, SH_MOTIF, SH_COIN, SH_CUBE, SH_SPHERE, SH_GLOBE, SH_TORUS, SH_KNOT, SH_GEM, SH_PYRAMID, SH_CD, SH_RINGS, SH_BLOB, SH_SPIKES, SH_PILL, SH_SPRING, SH_JACK, SH_EYEBALL, SH_CHAIN, SH_CONE, SH_CROSS,
       SH_HEART, SH_STAR, SH_OCTA, SH_D20, SH_D12, SH_TETRA, SH_CAN, SH_MOBIUS, SH_GEAR, SH_ARROW, SH_BOMB, SH_SHROOM, SH_DUMBBELL, SH_FRAME, SH_GLASS, SH_PLANET, SH_SKULL, SH_TEAPOT, SH_ROCKET, SH_TIRE, SH_CRYSTAL, SH_MUG, SH_DIE, SH_SMILEY, SH_EIGHT, SH_BEACH, SH_COUNT };
static const char* const SH_NAMES[] = { "letters", "cut-out motif", "coin", "cube", "sphere", "globe", "donut", "knot", "gem", "pyramid", "disc", "rings", "blob", "spike ball", "pill", "spring", "jack", "eyeball", "chain links", "cone", "cross",
    "heart", "star", "octahedron", "20-sided", "12-sided", "tetrahedron", "soda can", "twisted band", "gear", "arrow", "bomb", "mushroom", "dumbbell", "cube frame", "hourglass", "ringed planet", "skull", "teapot", "rocket", "tire", "crystals", "mug", "die", "smiley", "eight ball", "beach ball" };
enum { MT_PLASTIC, MT_CHROME, MT_GOLD, MT_RAINBOW, MT_CHECKER, MT_MARBLE, MT_WOOD, MT_WIRE, MT_HOLO, MT_STRIPES, MT_LAVA, MT_TOON, MT_COPPER, MT_ROSEG, MT_GLASS, MT_ICE, MT_STONE, MT_ZEBRA, MT_LEOPARD, MT_DOTS, MT_BRICK, MT_GLITTER, MT_SLIME, MT_LOWPOLY, MT_XRAY, MT_1BIT, MT_CLAY, MT_NEON, MT_CAMO, MT_COUNT };
static const char* const MT_NAMES[] = { "plastic", "chrome", "gold", "rainbow", "checker", "marble", "wood", "wireframe", "hologram", "stripes", "lava", "toon", "copper", "rose gold", "glass", "ice", "stone", "zebra", "leopard", "polka dots", "bricks", "glitter", "slime", "low poly", "x-ray", "1-bit", "clay", "neon", "camo" };
enum { SP_TURN, SP_TUMBLE, SP_SWAY, SP_BACK, SP_ROLL, SP_WHEEL, SP_STEP, SP_FLICK, SP_WOBBLE, SP_COUNT };
static const char* const SPIN_NAMES[] = { "turntable", "tumble", "sway", "backwards", "head over heels", "cartwheel", "quarter steps", "spin and stop", "wobble" };
static_assert(sizeof SH_NAMES / sizeof *SH_NAMES == SH_COUNT && sizeof MT_NAMES / sizeof *MT_NAMES == MT_COUNT && sizeof SPIN_NAMES / sizeof *SPIN_NAMES == SP_COUNT, "a solid, material or spin has no name");
static bool isMetal(int m) { return m == MT_CHROME || m == MT_GOLD || m == MT_COPPER || m == MT_ROSEG; }

// a flat drawing turned into a height field you can cut a solid from
struct Cut { int n = 0; float hx = 1, hy = 1; std::vector<float> d; std::vector<C4> tex;
    float D(float x, float y) const { float u = (x / hx * .5f + .5f) * n - .5f, v = (y / hy * .5f + .5f) * n - .5f, cu = clampv(u, 0.f, n - 1.001f), cv = clampv(v, 0.f, n - 1.001f); int i = (int)cu, j = (int)cv; float fx_ = cu - i, fy = cv - j; const float* q = &d[(size_t)j * n + i]; float r = mixf(mixf(q[0], q[1], fx_), mixf(q[n], q[n + 1], fx_), fy), ex = (u - cu) * 2 * hx / n, ey = (v - cv) * 2 * hy / n; return r + sqrtf(ex * ex + ey * ey); }
    C4 T(float x, float y) const { int i = clampv((int)((x / hx * .5f + .5f) * n), 0, n - 1), j = clampv((int)((y / hy * .5f + .5f) * n), 0, n - 1); return tex[(size_t)j * n + i]; } };
static Cut makeCut(const Cv& cv, float hx, float hy) {   // cv is square; distances come out in world units, negative inside
    Cut c; c.n = cv.w; c.hx = hx; c.hy = hy; Reg r; r.w = r.h = cv.w; r.m.resize(cv.p.size()); c.tex.resize(cv.p.size()); for (size_t i = 0; i < cv.p.size(); i++) { r.m[i] = cv.p[i].a > .5f; float a = std::max(.01f, cv.p[i].a); c.tex[i] = { cv.p[i].r / a, cv.p[i].g / a, cv.p[i].b / a, cv.p[i].a }; } regDist(r);
    c.d.resize(r.d.size()); float k = 2 * std::min(hx, hy) / cv.w; for (size_t i = 0; i < r.d.size(); i++) c.d[i] = -r.d[i] * k; return c;
}
struct Solid { int shape = SH_CUBE, mat = MT_PLASTIC, spin = SP_TURN, seed = 0; float t = 0, fit = 1; C4 pal[6]; const Cut* cut = nullptr; float S = 2; };

static const char* const EARTH[18] = { "............xxxxx.......x...........", "......xxx.xxxxxxx....x..xxxxxxxxxxx.", "xxxxxxxxxxx..xx..x..xxxxxxxxxxxxxxxx", ".xxxxxxxxx.xx.....xx.xxxxxxxxxxxx.x.", ".....xxxxxxx.....xxxxxxxxxxxxxxxx...", ".....xxxxxx......xx.xxxxxxxxxxxx.x..", "......xxxx.......xxxxxxxxxxxxxx.....", ".......xx.......xxxxxxx.xxxxxxx.....", "........xx......xxxxxx...xx.xx......", "..........xxx...xxxxxxx...x..x.x....", "..........xxxx.....xxxx......xx.xx..", "..........xxxxx....xxx........x..x..", "...........xxxx....xxx.x.......xxx..", "...........xxx.....xxx.x......xxxxx.", "...........xx.......x.........xx.xx.", "...........x......................x.", "...........x........................", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" };
static float sdBox(V3 p, V3 b) { V3 q = { fabsf(p.x) - b.x, fabsf(p.y) - b.y, fabsf(p.z) - b.z }; V3 m = { std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f) }; return len(m) + std::min(0.f, std::max(q.x, std::max(q.y, q.z))); }
static float sdCaps(V3 p, V3 a, V3 b, float r) { V3 q = p - a, d = b - a; return len(q - d * sat(dot(q, d) / dot(d, d))) - r; }
static float sdLink(V3 p, float le, float r1, float r2) { float y = std::max(fabsf(p.y) - le, 0.f), k = sqrtf(p.x * p.x + y * y) - r1; return sqrtf(k * k + p.z * p.z) - r2; }
static float slab(float d, float z, float h, float r) { float a = d + r, b = fabsf(z) - h + r, x = std::max(a, 0.f), y = std::max(b, 0.f); return sqrtf(x * x + y * y) + std::min(0.f, std::max(a, b)) - r; }
static float mapSolid(const Solid& s, V3 p) {
    switch (s.shape) {
    case SH_TEXT: { float h = .17f * std::min(1.f, s.cut->hy * 2.2f); return slab(s.cut->D(p.x, p.y), p.z, h, .035f); }
    case SH_MOTIF: return slab(s.cut->D(p.x, p.y), p.z, .13f, .04f);
    case SH_COIN: { float r = sqrtf(p.x * p.x + p.y * p.y), d = slab(r - .95f, p.z, .11f, .03f); if (r < .8f) { float x = p.z > 0 ? -p.x : p.x, e = s.cut->D(x / .72f, p.y / .72f) * .72f; d = std::max(d, fabsf(p.z) - .075f - .05f * smooth(.02f, -.05f, e)); } return d * .8f; }
    case SH_CUBE: return sdBox(p, { .54f, .54f, .54f }) - .05f;
    case SH_SPHERE: case SH_GLOBE: case SH_EYEBALL: return len(p) - .92f;
    case SH_TORUS: { float k = sqrtf(p.x * p.x + p.y * p.y) - .64f; return sqrtf(k * k + p.z * p.z) - .28f; }
    case SH_KNOT: { float a = atan2f(p.y, p.x), r = sqrtf(p.x * p.x + p.y * p.y), best = 9; for (int i = 0; i < 2; i++) { float q = (a + TAU * i) * 1.5f, x = r - .6f - .24f * cosf(q), z = p.z - .24f * sinf(q); best = std::min(best, sqrtf(x * x + z * z)); } return (best - .14f) * .75f; }
    case SH_GEM: { float a = atan2f(p.z, p.x), n = TAU / 8; a = fabsf(fractf(a / n + .5f) - .5f) * n; float r = sqrtf(p.x * p.x + p.z * p.z) * cosf(a), y = p.y; return std::max(std::max(r * .72f - y * -.0f + (y - .0f) * .69f - .60f, r * .6f - y * .8f - .72f + .0f), -y - .48f); }
    case SH_PYRAMID: { float q = std::max(fabsf(p.x), fabsf(p.z)); return std::max(q * .894f - (p.y + .85f) * .447f, p.y - .62f); }
    case SH_CD: { float r = sqrtf(p.x * p.x + p.y * p.y); return std::max(slab(r - .95f, p.z, .03f, .01f), .16f - r); }
    case SH_RINGS: { float d = len(p) - .24f; for (int i = 0; i < 3; i++) { float a = TAU * (s.t * (i & 1 ? -1 : 1) + i * .17f), c = cosf(a), n = sinf(a), R = .48f + i * .2f; V3 q = i == 1 ? V3{ p.x, p.y * c - p.z * n, p.y * n + p.z * c } : V3{ p.x * c - p.z * n, p.y, p.x * n + p.z * c }; float k = sqrtf(q.x * q.x + q.y * q.y) - R; d = std::min(d, sqrtf(k * k + q.z * q.z) - .055f); } return d; }
    case SH_BLOB: { float v = 0; for (int i = 0; i < 5; i++) { float a = TAU * (s.t * (i & 1 ? 1 : -1) + i * .2f); V3 c = { .42f * cosf(a + i), .42f * sinf(a * 1 + i * 2.1f), .32f * sinf(a + i * 1.3f) }; V3 q = p - c; v += expf(-dot(q, q) * 9.f); } return (.34f - v) * .36f; }
    case SH_SPIKES: { V3 n = norm(p); float r = len(p), k = 0; for (int i = 0; i < 14; i++) { float y = 1 - (i + .5f) / 7, q = sqrtf(1 - y * y), a = i * 2.39996f; k = std::max(k, dot(n, V3{ q * cosf(a), y, q * sinf(a) })); } return (r - .42f - .55f * powf(k, 26.f)) * .42f; }
    case SH_PILL: return sdCaps(p, { -.5f, 0, 0 }, { .5f, 0, 0 }, .4f);
    case SH_SPRING: { float r = sqrtf(p.x * p.x + p.z * p.z), a = atan2f(p.z, p.x) / TAU, y = p.y / .42f - a, ny = clampv(floorf(y + .5f), -2.f, 1.f), dy = (y - ny) * .42f, dr = r - .55f; return (sqrtf(dy * dy + dr * dr) - .12f) * .8f; }
    case SH_JACK: { float d = 9; V3 ax[3] = { { .75f, 0, 0 }, { 0, .75f, 0 }, { 0, 0, .75f } }; for (auto& a : ax) { d = std::min(d, sdCaps(p, a * -1.f, a, .11f)); d = std::min(d, std::min(len(p - a), len(p + a)) - .2f); } return d; }
    case SH_CHAIN: { V3 a = { p.x + .36f, p.y, p.z }, b = { p.x - .36f, p.y, p.z }; V3 q = { a.y, a.x, a.z }, r = { b.z, b.x, b.y }; return std::min(sdLink(q, .3f, .24f, .1f), sdLink(r, .3f, .24f, .1f)); }
    case SH_CONE: { float r = sqrtf(p.x * p.x + p.z * p.z); return std::max(r * .88f - (p.y + .85f) * .475f, p.y - .6f); }
    case SH_CROSS: return std::min(sdBox({ p.x, p.y, p.z }, { .17f, .9f, .15f }), sdBox({ p.x, p.y + .32f, p.z }, { .56f, .17f, .15f })) - .04f;
#include "solids2.h"
    }
    return len(p) - .8f;
}
static V3 spinPt(V3 p, const Solid& s) {   // world to object
    float a = TAU * s.t, b = 0; if (s.spin == SP_BACK) a = -a; if (s.spin == SP_STEP) { float q = s.t * 4, i = floorf(q); a = TAU * (i + smooth(.35f, 1, q - i)) / 4; } if (s.spin == SP_FLICK) a = TAU * smooth(.1f, .75f, s.t) * 2;
    if (s.spin == SP_ROLL) { b = a; a = 0; } if (s.spin == SP_WHEEL) { float c = cosf(a), n = sinf(a); p = { p.x * c + p.y * n, p.y * c - p.x * n, p.z }; a = 0; } if (s.spin == SP_WOBBLE) { b = .22f * cosf(a * 2); a = .45f * sinf(a); }
    if (s.shape == SH_TEXT && s.spin == SP_TURN) a = (fractf(s.t + .5f) - .5f) * TAU / 2;   // swaps sides while edge-on, so the word never reads backwards
    if (s.spin == SP_SWAY) { b = .18f * cosf(a); a = .75f * sinf(a); } else if (s.spin == SP_TUMBLE) b = a; if (s.shape == SH_CUBE || s.shape == SH_TORUS || s.shape == SH_KNOT || s.shape == SH_CD || s.shape == SH_PYRAMID || s.shape == SH_CONE || s.shape == SH_MOBIUS || s.shape == SH_FRAME || s.shape == SH_DIE || s.shape == SH_MUG || s.shape == SH_CAN || s.shape == SH_D12 || s.shape == SH_TEAPOT) b += s.spin == SP_TUMBLE || s.spin == SP_ROLL ? 0 : .45f; if (s.shape == SH_RINGS || s.shape == SH_BLOB) { a *= 0; }
    float c = cosf(b), n = sinf(b); V3 q = { p.x, p.y * c + p.z * n, p.z * c - p.y * n }; c = cosf(a); n = sinf(a); return { q.x * c + q.z * n, q.y, q.z * c - q.x * n };
}
static C4 solidColor(const Solid& s, V3 p, V3 n, V3 wn, V3 wp, bool& metal) {
    C4 a = s.pal[1], b = s.pal[2]; float t = s.t; metal = false; bool cut = s.cut && (s.shape == SH_TEXT || s.shape == SH_MOTIF);
    if (s.shape == SH_MOTIF && fabsf(n.z) > .5f) { C4 c = s.cut->T(p.x, p.y); if (c.a > .5f && !isMetal(s.mat)) return c; }
    if (s.shape == SH_SMILEY) { float x = fabsf(p.x), r = sqrtf(p.x * p.x + (p.y + .02f) * (p.y + .02f)); if (p.z < 0 && ((x - .27f) * (x - .27f) / .008f + (p.y + .26f) * (p.y + .26f) / .035f < 1 || (fabsf(r - .56f) < .055f && p.y > .12f))) return hex(0x100800); a = hex(0xFFE000); }
    if (s.shape == SH_EIGHT) { float r = sqrtf(p.x * p.x + p.y * p.y); if (p.z < 0 && r < .42f) { float u = sqrtf(p.x * p.x + (p.y + .11f) * (p.y + .11f)), w = sqrtf(p.x * p.x + (p.y - .12f) * (p.y - .12f)); return fabsf(u - .11f) < .04f || fabsf(w - .14f) < .04f ? hex(0x101010) : hex(0xFFFFFF); } a = hex(0x18181C); }
    if (s.shape == SH_BEACH) { if (fabsf(p.y) > .86f) return hex(0xFFFFFF); int i = imod((int)floorf(atan2f(p.x, p.z) / TAU * 6 + 6), 6); a = i & 1 ? hex(0xFFFFFF) : s.pal[1 + i / 2]; }
    {   // shapes made of parts get a second color where it helps you see what they are
        float r = sqrtf(p.x * p.x + p.z * p.z); C4 li = mixc(s.pal[4], hex(0xFFFFFF), .4f), dk = mulc(s.pal[5], .5f); switch (s.shape) { case SH_SHROOM: if (r < .3f && p.y > .04f) a = li; else if (len(V3{ fractf(p.x * 1.9f + .3f) - .5f, fractf(p.y * 1.9f + .1f) - .5f, fractf(p.z * 1.9f + .3f) - .5f }) < .34f) a = li; break; case SH_BOMB: if (p.y < -.72f) a = hex(0xD8B070); else if (s.mat == MT_PLASTIC) a = hex(0x303440); break; case SH_PLANET: if (r > .6f) a = fractf(r * 7) < .3f ? b : s.pal[3]; break; case SH_GLASS: if (fabsf(p.y) > .74f || r > .5f + .01f) a = s.pal[3]; else a = li; break; case SH_SKULL: { a = hex(0xF0E8D0); if (len(V3{ fabsf(p.x) - .27f, p.y + .06f, p.z + .62f }) < .22f || len(V3{ p.x * 1.3f, (p.y - .24f) * .8f, p.z + .62f }) < .115f) a = dk; break; } case SH_TIRE: { float q = sqrtf(p.x * p.x + p.y * p.y); a = q < .5f ? hex(0xC8CCD4) : hex(0x282828); break; } case SH_MUG: if (r < .47f && p.y > -.5f && p.y < -.3f && fabsf(n.y) > .5f) return hex(0x502810); break; case SH_ROCKET: a = p.y > .55f || r > .36f ? s.pal[1] : p.y < -.5f ? s.pal[1] : li; if (p.z < 0 && sqrtf(p.x * p.x + (p.y + .2f) * (p.y + .2f)) < .13f) a = s.pal[3]; break; case SH_DUMBBELL: if (fabsf(p.x) < .45f) a = hex(0xC0C4CC); break; case SH_CAN: if (fabsf(p.y) > .74f) a = hex(0xD0D4DC); else if (fabsf(p.y + .3f * sinf(atan2f(p.x, p.z) * 2)) < .12f) a = li; break; case SH_DIE: { float q = std::max(fabsf(p.x), std::max(fabsf(p.y), fabsf(p.z))); if (q < .6f && len(p) < .85f) return lum(a) > .5f ? hex(0x101010) : hex(0xFFFFFF); break; } }
    }
    if (s.shape == SH_CUBE && s.cut && s.mat != MT_WIRE && !isMetal(s.mat)) { V3 q = { fabsf(n.x), fabsf(n.y), fabsf(n.z) }; float u, v; if (q.x > q.y && q.x > q.z) { u = n.x > 0 ? p.z : -p.z; v = p.y; } else if (q.y > q.z) { u = p.x; v = n.y > 0 ? -p.z : p.z; } else { u = n.z > 0 ? -p.x : p.x; v = p.y; } C4 c = s.cut->T(u / .56f, v / .56f), g = q.x > q.y && q.x > q.z ? s.pal[1] : q.y > q.z ? s.pal[2] : s.pal[3]; return mixc(g, c, c.a > .5f ? 1.f : 0.f); }
    if (s.shape == SH_COIN && s.cut && !isMetal(s.mat)) { float x = p.z > 0 ? -p.x : p.x; if (fabsf(n.z) > .5f) { C4 c = s.cut->T(x / .72f, p.y / .72f); if (c.a > .5f && fabsf(x) < .72f && fabsf(p.y) < .72f) return c; } }
    if (s.shape == SH_GLOBE) { float la = asinf(clampv(p.y / .92f, -1.f, 1.f)), lo = atan2f(p.x, -p.z); float x = (lo / TAU + .5f) * 36, y = (la / (TAU / 2) + .5f) * 18, k = pnoise(x * 1.7f, y * 1.7f, 61, 64, 4) - .5f; int i = imod((int)floorf(x + k), 36), j = clampv((int)floorf(y + k), 0, 17); if (j == 0 || j == 17) return hex(0xF0F8FF); return EARTH[j][i] == 'x' ? mixc(hex(0x38A038), hex(0xC8A850), sat(1.4f - fabsf(y - 7.f) * .7f + k)) : hex(0x1850C0); }
    if (s.shape == SH_EYEBALL) { float r = sqrtf(p.x * p.x + p.y * p.y); if (p.z < 0 && r < .44f) { if (r < .2f) return hex(0x000000); return mulc(mixc(s.pal[1], s.pal[3], pnoise(atan2f(p.y, p.x) * 5 + 20, r * 6, 64, 64, 3)), r > .4f ? .35f : 1.f); } float v = pnoise(p.x * 7 + 40, p.y * 7 + 40, 256, 256, 2); return fabsf(v - .5f) < .03f && r > .5f ? hex(0xE03020) : hex(0xFFF8F0); }
    if (s.shape == SH_CD) { metal = false; float g = fractf(atan2f(wn.y * .2f + p.y, p.x) / TAU * 2 + s.t * 2); C4 c = hsv(sqrtf(p.x * p.x + p.y * p.y) * 1.3f + g, .55f, .95f); return sqrtf(p.x * p.x + p.y * p.y) < .32f ? hex(0xD8E0F0) : g < .25f ? mixc(c, hex(0xFFFFFF), .3f) : hex(0xA8B0C4); }
    float tu, tv; { V3 q = { fabsf(n.x), fabsf(n.y), fabsf(n.z) }; if (s.shape == SH_SPHERE) { tu = atan2f(p.x, p.z) * .9f; tv = asinf(clampv(p.y / .92f, -1.f, 1.f)); } else if (q.x > q.y && q.x > q.z) { tu = p.z; tv = p.y; } else if (q.y > q.z) { tu = p.x; tv = p.z; } else { tu = p.x; tv = p.y; } }   // where on the surface a print goes
    switch (s.mat) {
    case MT_CHROME: case MT_GOLD: case MT_COPPER: case MT_ROSEG: metal = true; return a;
    case MT_ZEBRA: return sinf(tv * 13 + 5 * pnoise(tu * 1.6f + 20, tv * 1.6f + 20, 256, 256, s.seed)) > 0 ? a : (lum(a) > .4f ? s.pal[5] : s.pal[4]);
    case MT_LEOPARD: { float q = leopard(tu * 3.6f + 20, tv * 3.6f + 20, 512, 512, s.seed); return q == 1 ? hex(0x1A0D05) : q > 0 ? mulc(a, .7f) : mixc(a, hex(0xFFD890), .55f); }
    case MT_DOTS: { float u = tu * 3, v = tv * 3 + .5f * ((int)floorf(tu * 3 + 100) & 1), x = fractf(u) - .5f, y = fractf(v) - .5f; return x * x + y * y < .1f ? s.pal[4] : a; }
    case MT_BRICK: { float v = tv * 5.5f, u = tu * 2.8f + .5f * ((int)floorf(v + 100) & 1); return fractf(v) < .14f || fractf(u) < .07f ? hex(0xD0C8C0) : mulc(a, .75f + .35f * hashf((int)floorf(u), (int)floorf(v), s.seed)); }
    case MT_CAMO: { float x = pfbm(tu * 1.8f + 20, tv * 1.8f + 20, 256, 256, s.seed, 3), y = pfbm(tu * 2.4f + 50, tv * 2.4f + 9, 256, 256, s.seed + 3, 3); return x > .56f ? mulc(a, .5f) : y > .55f ? b : x < .42f ? mulc(b, .5f) : a; }
    case MT_STONE: { float q = pfbm(tu * 4 + 20, tv * 4 + 20, 256, 256, s.seed, 4), g = lum(a); C4 c = mixc(a, { g, g, g, 1 }, .7f); return fabsf(pnoise(tu * 3 + 9, tv * 3 + 9, 256, 256, s.seed + 1) - .5f) < .02f ? mulc(c, .35f) : mulc(c, .6f + .7f * q); }
    case MT_ICE: { float q = pfbm(tu * 3 + 20, tv * 3 + 20, 256, 256, s.seed, 3); return fabsf(q - .5f) < .02f ? hex(0xFFFFFF) : mixc(hex(0x58A8E8), hex(0xE0F8FF), sat(q * 2 - .5f)); }
    case MT_GLITTER: { int x = (int)floorf(tu * 34), y = (int)floorf(tv * 34); float h = hashf(x, y, s.seed); return h > .7f && fractf(h * 77 + t) < .35f ? hex(0xFFFFFF) : mulc(a, .5f + .8f * h); }
    case MT_SLIME: { float x = fractf(tu * 3) - .5f, y = fractf(tv * 3 + t) - .5f, h = hashf((int)floorf(tu * 3), (int)floorf(tv * 3 + t), s.seed); return x * x + y * y < .06f * h ? mixc(a, hex(0xFFFFFF), .6f) : mixc(mulc(a, .7f), a, sat(.5f - p.y)); }
    case MT_RAINBOW: return cut ? hsv(p.x * .45f + p.y * .3f + t, .95f, 1) : hsv(p.y * .5f + p.x * .25f + t, .95f, 1);
    case MT_CHECKER: { if (s.shape == SH_SPHERE) { float u = atan2f(p.x, p.z) / TAU * 12, v = asinf(clampv(p.y / .92f, -1.f, 1.f)) / TAU * 12; return (imod((int)floorf(u), 2) ^ imod((int)floorf(v), 2)) ? a : s.pal[4]; } int k = imod((int)floorf(p.x * 4.2f + .1f), 2) ^ imod((int)floorf(p.y * 4.2f + .1f), 2) ^ imod((int)floorf(p.z * 4.2f + .1f), 2); return k ? a : s.pal[4]; }
    case MT_MARBLE: { float q = pfbm(p.x * 2 + p.z + 20, p.y * 2 + p.z + 20, 256, 256, s.seed); return mixc(mulc(a, .5f), mixc(a, hex(0xFFFFFF), .75f), powf(fabsf(sinf((p.x + p.y * .7f + q * 3) * 5)), .5f)); }
    case MT_WOOD: { float q = sqrtf(p.x * p.x * .3f + p.z * p.z * 4) * 7 + pnoise(p.x * 3 + 20, p.y * 3 + 20, 256, 256, s.seed); return mixc(hex(0x8A4E20), hex(0xD89850), fractf(q)); }
    case MT_WIRE: return a;
    case MT_HOLO: return hsv(wn.x * .5f + wn.y * .5f + t + p.x * .2f, .5f, 1);
    case MT_STRIPES: return imod((int)floorf((p.x + p.y) * 4.5f), 2) ? a : b;
    case MT_LAVA: { float q = fabsf(pfbm(p.x * 2.5f + 20, p.y * 2.5f + p.z * 1.5f + 20, 256, 256, s.seed) - .5f); return q < .045f ? hex(0xFFD030) : q < .09f ? hex(0xF04808) : hex(0x301410); }
    default: return cut && fabsf(n.z) < .5f ? mulc(b, .9f) : a;
    }
}
static void renderSolid(Cv& cv, const Solid& s, float cx, float cy, float rad) {   // one ray per canvas pixel, camera in front, y down
    int x0 = std::max(0, (int)(cx - rad * 1.5f)), x1 = std::min(cv.w, (int)(cx + rad * 1.5f) + 1), y0 = std::max(0, (int)(cy - rad * 1.5f)), y1 = std::min(cv.h, (int)(cy + rad * 1.5f) + 1); const float cam = 4.2f; V3 L = norm({ -.55f, -.75f, -.75f }); float hy = s.cut && s.shape == SH_TEXT ? s.cut->hy : 1.f;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float px = (x + .5f - cx) / rad, py = (y + .5f - cy) / rad; if (fabsf(py) > hy * 1.55f) continue; V3 o = { 0, 0, -cam }, d = norm({ px, py, cam }); float b = dot(o, d), disc = b * b - (cam * cam - 1.21f * 1.21f); if (disc < 0) continue; float t = -b - sqrtf(disc), te = -b + sqrtf(disc); bool hit = false; V3 p = { 0, 0, 0 };
        for (int i = 0; i < 64 && t < te; i++) { p = o + d * t; float m = mapSolid(s, spinPt(p, s)); if (m < .004f) { hit = true; break; } t += std::max(m, .004f); } if (!hit) continue;
        const float e = .012f; auto D = [&](V3 q) { return mapSolid(s, spinPt(q, s)); }; V3 n = norm({ D({ p.x + e, p.y, p.z }) - D({ p.x - e, p.y, p.z }), D({ p.x, p.y + e, p.z }) - D({ p.x, p.y - e, p.z }), D({ p.x, p.y, p.z + e }) - D({ p.x, p.y, p.z - e }) });
        if (s.mat == MT_LOWPOLY) n = norm({ roundf(n.x * 1.6f) + .001f, roundf(n.y * 1.6f), roundf(n.z * 1.6f) - .001f }); V3 op = spinPt(p, s), on = spinPt(n, s); bool metal; C4 c = solidColor(s, op, on, n, p, metal); float nl = dot(n, L), df = std::max(0.f, nl); V3 r = d - n * (2 * dot(d, n)); float sp = powf(std::max(0.f, dot(r, L)), 24.f);
        if (s.mat == MT_WIRE && s.shape != SH_GLOBE && s.shape != SH_EYEBALL && s.shape != SH_CD) { float fz = fabsf(dot(n, d)); float gx = fabsf(fractf(op.x * 3.5f) - .5f), gy = fabsf(fractf(op.y * 3.5f) - .5f), gz = fabsf(fractf(op.z * 3.5f) - .5f); bool ln = (gx > .43f && fabsf(on.x) < .8f) || (gy > .43f && fabsf(on.y) < .8f) || (gz > .43f && fabsf(on.z) < .8f) || fz < .28f; if (s.cut && (s.shape == SH_TEXT || s.shape == SH_MOTIF)) ln = fabsf(on.z) > .5f ? s.cut->D(op.x, op.y) > -.05f : fz < .25f || gy > .43f; c = ln ? s.pal[1] : mulc(s.pal[0], .3f); c.a = 1; cv.put(x, y, satc(c)); continue; }
        if (metal) { float env = .5f - r.y * .5f + .06f * sinf(r.x * 7 + s.seed); c = chromeAt(env, s.mat == MT_GOLD ? 2 : s.mat == MT_COPPER ? 3 : s.mat == MT_ROSEG ? 4 : s.seed & 1); c = mixc(c, { 1, 1, 1, 1 }, sp); if (s.mat == MT_CHROME) c = mixc(c, mulc(s.pal[1], 1.3f), .13f); c = mulc(c, .72f + .3f * df); }
        else if (s.mat == MT_TOON) { c = mulc(c, nl > .35f ? 1.f : nl > -.2f ? .7f : .45f); if (fabsf(dot(n, d)) < .3f) c = { 0, 0, 0, 1 }; if (sp > .5f) c = { 1, 1, 1, 1 }; }
        else if (s.mat == MT_GLASS || s.mat == MT_SLIME) { float fr = 1 - fabsf(dot(n, d)), low = .5f + .5f * n.y; c = mixc(mixc(mulc(c, .45f), c, low), hex(0xFFFFFF), (s.mat == MT_GLASS ? .5f : .2f) * low); c = mixc(c, mulc(c, .4f), powf(fr, 3)); if (sp > .25f || (nl > .55f && nl < .62f)) c = mixc(c, { 1, 1, 1, 1 }, .85f); }
        else if (s.mat == MT_XRAY || s.mat == MT_NEON) { float fr = powf(1 - fabsf(dot(n, d)), s.mat == MT_NEON ? 1.6f : 1.1f); c = s.mat == MT_NEON ? (fr > .55f ? mixc(c, hex(0xFFFFFF), (fr - .55f) * 1.8f) : mulc(c, .12f + fr)) : mixc(mulc(c, .12f), mixc(c, hex(0xFFFFFF), .75f), sat(fr * 1.2f)); }
        else if (s.mat == MT_1BIT) { float l = (.25f + .75f * lum(c)) * (.15f + 1.f * df) + sp; c = l > (BAYER[y / 2 & 7][x / 2 & 7] + .5f) / 64.f ? hex(0xFFFFFF) : hex(0); }
        else if (s.mat == MT_CLAY || s.mat == MT_LOWPOLY || s.mat == MT_STONE || s.mat == MT_BRICK) c = mulc(c, .42f + .7f * (.5f + .5f * nl) * (.5f + .5f * nl) + .12f * df);
        else { c = mulc(c, .3f + .8f * df); c = mixc(c, { 1, 1, 1, 1 }, sp * .85f); }
        c.a = 1; cv.put(x, y, satc(c));
    }
}
