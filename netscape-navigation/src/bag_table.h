// bag_table.h - the table of Face Baguette: a Frenchman, seen from above. His beret is the arch, his eyes and his nose are bumpers,
// the mustache kicks, the mouth eats the ball, and he smokes. This file knows where everything is, what it looks like and how it is painted.
#pragma once
#include "bag_render.h"

// ---- where things are. The rules (bag_play.h) use the same numbers
static const float BALL_R = .5f, FACE_X = 9.3f;              // the middle of his face; everything left of the lane is a mirror image
static float bMir(float x) { return 2 * FACE_X - x; }
static const float WALL_L = .6f, WALL_R = 19.6f, WALL_W = .4f, ARCH_X = 10.1f, ARCH_Y = 11, ARCH_RX = 9.5f, ARCH_RY = 10.4f;
static const float LANE_X = 17.6f, LANE_MID = 18.45f, PLUNGER_Y = 36.6f, PLUNGER_PULL = 1.75f;
static const V2 EYE_AT = { 5.9f, 12.8f }, NOSE_AT = { FACE_X, 17.6f }, WING_AT = { 8.25f, 18.3f }, MOUTH_AT = { FACE_X, 24.0f };
static const float EYE_R = 1.55f, NOSE_R = 1.25f, WING_R = .72f, MOUTH_RX = 1.5f, MOUTH_RY = .95f;
static const V2 STACHE[] = { { 9.3f, 20.35f }, { 8.1f, 20.75f }, { 7.0f, 21.0f }, { 6.05f, 20.85f }, { 5.3f, 20.2f }, { 5.05f, 19.3f }, { 5.4f, 18.6f }, { 6.0f, 18.7f }, { 6.1f, 19.3f } };
static const int STACHES = 9, CURL_FROM = 3;                 // from here on it is the curl, a spring: it unrolls to these places and throws the ball away
static const V2 UNROLLED[STACHES] = { { 9.3f, 20.35f }, { 8.1f, 20.75f }, { 7.0f, 20.95f }, { 6.0f, 20.6f }, { 5.15f, 20.0f }, { 4.4f, 19.3f }, { 3.75f, 18.5f }, { 3.2f, 17.7f }, { 2.8f, 16.9f } };
static const float CURLS[4] = { 1, .5f, 0, 1.18f };           // its pictures: at rest, on the way, unrolled, and rolled up too far
static V2 stacheAt(int k, int pic) { const float c = CURLS[pic]; return { mixf(UNROLLED[k].x, STACHE[k].x, c), mixf(UNROLLED[k].y, STACHE[k].y, c) }; }
static const V2 SLING[3] = { { 4.15f, 28.4f }, { 4.15f, 31.5f }, { 6.45f, 33.2f } };
static const V2 GUIDE[3] = { { 2.5f, 28.0f }, { 2.5f, 32.3f }, { 4.85f, 34.05f } };
static const V2 FLIP_AT = { 5.2f, 34.6f }; static const float FLIP_L = 3.25f, FLIP_R0 = .5f, FLIP_R1 = .3f, FLIP_REST = .49f, FLIP_UP = -.50f; static const int FLIPS = 9;   // angles below and above the horizontal, and pictures between
static const float LANES_Y0 = 4.1f, LANES_Y1 = 5.85f; static const float LANE_POST[4] = { 6.22f, 8.27f, 10.33f, 12.38f };
static const V2 BADGE_AT = { 4.75f, 3.0f }; static const float BADGE_R = .5f;   // a pin on the beret: it stops the ball on its way around the arch, so it drops into O U I
static const float CHEESE_Y[3] = { 21.4f, 23.2f, 25.0f }; static const float TABAC_Y = 23.2f;

// ---- what is higher than the table: the beret is a deck, a ramp at each temple goes up, and two wireforms bring the ball back down.
// Heights are those of the floor below the ball
static const float DECK_Z = 1.2f, RAMPL_X = 4.2f, RAMPL_Y = 13.6f, RAMPR_X = 14.65f, RAMPR_Y = 14.4f, RAMPR_TOP = 11.6f, RAMPR_Z = 2.4f, LANE_TOP = 8.9f;
static const float BACK_Y = 9.59f;                           // where the back of the right ramp meets the wire
// At the top of the right ramp a round corner turns the ball to the left, into the wire: the middle of that bend, and how wide it is
static const V2 BEND_AT = { 15.45f, 11.59f }; static const float BEND_R = 2.0f, WIRE_HALF = .60f;
static float bRim(float x) { return 9.75f + .012f * (x - FACE_X) * (x - FACE_X); }                 // the edge of the beret
static float bBack(float x) { return BACK_Y - (x - RAMPR_X) * (BACK_Y - LANE_TOP) / (LANE_X - RAMPR_X); }   // behind the right ramp
static float bBend(float x, float y) { return x > BEND_AT.x && y < BEND_AT.y ? hypotf(x - BEND_AT.x, y - BEND_AT.y) - BEND_R : std::max(BACK_Y - y, x - BEND_AT.x - BEND_R); }   // above 0: outside the bend
static float bRampL(float x, float y) { return DECK_Z * sat((RAMPL_Y - y) / (RAMPL_Y - bRim(x))); }   // it ends exactly as high as the beret, all along its edge
static float bRampR(float y) { return RAMPR_Z * sat((RAMPR_Y - y) / (RAMPR_Y - RAMPR_TOP)); }
static float bLaneZ(float y) { return DECK_Z * sat((14 - y) / 4.5f); }
static float bHeight(float x, float y) {
    if (x > LANE_X) return bLaneZ(y);
    if (x > RAMPR_X) return y < bBack(x) ? DECK_Z : bRampR(y);
    if (y < bRim(x)) return DECK_Z;
    return x < RAMPL_X ? bRampL(x, y) : 0;
}
// A wireform: a smooth line through a few points, cut into short pieces
struct BagWire {
    std::vector<V3> p; std::vector<float> at; float all = 0;
    BagWire(std::initializer_list<V3> l) {
        const std::vector<V3> k(l); const int n = (int)k.size();
        for (int i = 0; i + 1 < n; i++) for (int j = 0; j < 12 + (i + 2 == n); j++) {
            const V3 a = k[std::max(0, i - 1)], b = k[i], c = k[i + 1], d = k[std::min(n - 1, i + 2)]; const float t = j / 12.f;
            p.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5f);
        }
        for (size_t i = 0; i < p.size(); i++) { if (i) all += len(p[i] - p[i - 1]); at.push_back(all); }
    }
    V3 on(float s, V3& dir) const {
        size_t i = 1; while (i + 1 < p.size() && at[i] < s) i++;
        dir = norm(p[i] - p[i - 1]); return p[i - 1] + (p[i] - p[i - 1]) * sat((s - at[i - 1]) / (at[i] - at[i - 1]));
    }
};
enum { W_BROW, W_EAR, WIRES };                               // over the forehead, and out of the ear
static const BagWire& bWire(int i) {
    // Over the forehead it follows the edge of the beret like a hat band. Its first three pieces are the bend on the ramp: no wire there yet
    auto brim = [](float x, float z) { return V3{ x, bRim(x) + .10f, z }; };
    static const BagWire W[WIRES] = {
        { { 16.85f, 11.6f, 2.4f }, { 16.44f, 10.6f, 2.4f }, { 15.45f, 10.19f, 2.4f }, { RAMPR_X, 10.19f, 2.4f }, brim(13.0f, 2.4f), brim(9.3f, 2.38f), brim(5.6f, 2.36f), { 3.2f, 10.08f, 2.34f }, { 1.4f, 10.85f, 2.3f }, { .40f, 12.4f, 2.22f }, { .12f, 15.0f, 2.08f }, { .1f, 18.5f, 1.9f }, { .2f, 23.4f, 1.65f }, { 1.6f, 26.9f, 1.2f }, { 3.33f, 28.8f, .5f } },
        { { 20.85f, 15.7f, 1.3f }, { 20.35f, 18.5f, 1.75f }, { 19.3f, 21.5f, 1.85f }, { 18.4f, 24.4f, 1.65f }, { 16.6f, 27.1f, 1.15f }, { bMir(3.33f), 28.8f, .5f } } };
    return W[i];
}
static int wireFrom(int w) { return w == W_BROW ? 36 : 0; }  // the point where its rails begin: 12 for each of the pieces above

static const V3 CIG_A = { 10.9f, 24.05f, 1.2f }, CIG_B = { 16.7f, 21.3f, 2.6f }; static const int CIGS = 6;   // the last picture is only the filter
static float cigLeft(int n) { return .30f + .70f * (1 - n / (float)(CIGS - 1)); }
static V3 cigTip(int n) { return CIG_A + (CIG_B - CIG_A) * (cigLeft(n) + .05f); }
static V2 archAt(float t) { const float a = PI_ + PI_ * t; return { ARCH_X + ARCH_RX * cosf(a), ARCH_Y + ARCH_RY * sinf(a) }; }   // 0 left, 1 right

enum { G_EYEL, G_EYER, G_NOSE, G_CHEESE, G_CIG, G_MOUTH, G_TABAC, G_SLINGL, G_SLINGR, G_STACHEL, G_STACHER, G_FLIPL, G_FLIPR, G_PLUNGER, G_ALL };
static const int BAG_STATES[G_ALL] = { 2, 2, 2, 8, CIGS, 2, 2, 2, 2, 4, 4, FLIPS, FLIPS, 6 };

// ---- the lamps under the paint
enum { L_O, L_U, L_I, L_CHEESE, L_ARROW = L_CHEESE + 3, L_TABAC = L_ARROW + 3, L_RANK, L_MULT = L_RANK + 9, L_OUTL = L_MULT + 3, L_INL, L_INR, L_OUTR, L_AGAIN, L_RAMPL, L_RAMPR, LAMPS };
struct BLamp { float x, y, r; u32 c; char s; };
static const BLamp* bLamps() {
    static BLamp L[LAMPS]; static const bool ok = [] {
        for (int i = 0; i < 3; i++) {
            L[L_O + i] = { 7.245f + i * 2.055f, 6.92f, .68f, 0xFFD838, "OUI"[i] };
            L[L_CHEESE + i] = { 2.75f, CHEESE_Y[i], .42f, 0xFFB020, 0 };
            L[L_ARROW + i] = { FACE_X, 28.5f - i * .95f, .46f, 0xFF5030, '^' };
            L[L_MULT + i] = { FACE_X + (i - 1) * 1.6f, 37.18f, .60f, 0x50C8FF, "235"[i] };
        }
        for (int i = 0; i < 9; i++) { const float a = -PI_ / 2 + i * TAU / 9; L[L_RANK + i] = { FACE_X + 1.72f * cosf(a), 31.8f + 1.72f * sinf(a), .36f, i % 3 == 0 ? 0x5C84FFu : i % 3 == 1 ? 0xFFF8E8u : 0xFF4848u, 0 }; }
        L[L_TABAC] = { 15.85f, TABAC_Y, .5f, 0xFF3030, 0 };
        L[L_OUTL] = { 1.68f, 30.0f, .45f, 0xFF5030, 0 }; L[L_INL] = { 3.33f, 30.0f, .40f, 0x60E060, 0 };
        L[L_INR] = { bMir(3.33f), 30.0f, .40f, 0x60E060, 0 }; L[L_OUTR] = { bMir(1.68f), 30.0f, .45f, 0xFF5030, 0 };
        L[L_AGAIN] = { FACE_X, 35.65f, .60f, 0xFFD838, '+' };
        L[L_RAMPL] = { 2.75f, 15.4f, .60f, 0xFFD838, '^' }; L[L_RAMPR] = { 15.95f, 16.0f, .60f, 0x50C8FF, '^' };
        return true;
    }();
    (void)ok; return L;
}
static const Gly* bGly[128];                                 // the letters on the lamps, looked up before the painters start
static bool bLetter(char s, float u, float v) {              // u, v: -1 to 1 in the lamp
    if (s == '^') return v > -.55f && v < .5f && fabsf(u) < (v + .55f) * .62f;
    if (s == '+') return (fabsf(u) < .18f && fabsf(v) < .6f) || (fabsf(v) < .18f && fabsf(u) < .6f);
    const Gly* g = bGly[(int)s]; if (!g || !g->w) return false;
    int y0 = g->h, y1 = 0; for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) if (g->b[(size_t)y * g->w + x]) { y0 = std::min(y0, y); y1 = std::max(y1, y); }
    const float px = 1.25f / (y1 - y0 + 1); const int x = (int)floorf(u / px + g->w * .5f), y = (int)floorf(v / px + (y0 + y1 + 1) * .5f);
    return x >= 0 && y >= 0 && x < g->w && y < g->h && g->b[(size_t)y * g->w + x];
}

// ------------------------------------------------------------------ the painting on the table
static float bInk(float d, float w) { return 1 - smooth(w - .05f, w + .07f, fabsf(d)); }
static C4 bFace(float x, float y) {
    const float m = FACE_X - fabsf(x - FACE_X), n = pfbm(x * .8f + 40, y * .8f + 40, 4096, 4096, 31, 4), pore = bNoise(x * 9, y * 9, 33);
    C4 c = mixc(hex(0xE6AC80), hex(0xF6CBA0), .2f + .7f * n + .12f * pore);
    auto dab = [&](float cx, float cy, float rx, float ry, u32 h, float k) { const float d = hypotf((x - cx) / rx, (y - cy) / ry); c = mixc(c, hex(h), k * sat(1 - d) * sat(1.6f - d)); };
    auto line = [&](float ax, float ay, float bx, float by, float w, u32 h, float k) { c = mixc(c, hex(h), k * bInk(bSeg(m, y, ax, ay, bx, by), w)); };   // both sides at once
    for (float cx : { 3.4f, bMir(3.4f) }) dab(cx, 19.6f, 3.2f, 2.9f, 0xE04838, .78f);                          // he has been outside, or inside a bottle
    for (float cx : { EYE_AT.x, bMir(EYE_AT.x) }) { dab(cx, 14.2f, 2.9f, 2.0f, 0x8A4A5C, .75f); dab(cx, 11.0f, 2.8f, 1.5f, 0xFFE0BC, .6f); }
    dab(FACE_X, 19.6f, 2.6f, 1.5f, 0xA05A48, .6f);
    for (int i = 0; i < 3; i++) { const float w = y - 14.75f - i * .52f + .10f * (m - EYE_AT.x) * (m - EYE_AT.x) * (1.f - i * .2f); if (fabsf(m - EYE_AT.x) < 1.9f - i * .35f) c = mixc(c, hex(0x8A4636), .75f * bInk(w, .07f)); }   // bags under the eyes
    line(7.0f, 18.6f, 5.7f, 22.2f, .09f, 0x9C5038, .8f); line(5.7f, 22.2f, 6.1f, 24.6f, .08f, 0x9C5038, .7f);
    line(8.6f, 10.6f, 8.75f, 11.9f, .08f, 0x9C5038, .7f);
    line(3.0f, 13.0f, 1.9f, 12.2f, .06f, 0x9C5038, .7f); line(3.0f, 13.5f, 1.8f, 13.6f, .06f, 0x9C5038, .7f);
    line(3.0f, 11.05f, 5.0f, 10.15f, .26f, 0x141018, .95f); line(5.0f, 10.15f, 8.3f, 10.75f, .36f, 0x141018, .95f);   // brows
    // he shaved on Tuesday
    const float beard = smooth(18.8f, 22.5f, y) * (1 - .55f * sat(1.4f - hypotf((x - FACE_X) / 2.4f, (y - 24.2f) / 1.5f)));
    c = mixc(c, hex(0x8C8088), .42f * beard);
    { const float gx = x * 3.6f, gy = y * 3.6f; const int ix = (int)floorf(gx), iy = (int)floorf(gy); const float d = hypotf(gx - ix - .2f - .6f * hashf(ix, iy, 41), gy - iy - .2f - .6f * hashf(ix, iy, 42)); if (hashf(ix, iy, 43) < beard * .8f) c = mixc(c, hex(0x2C2028), .85f * (1 - smooth(.10f, .22f, d))); }
    if (y > 25.0f) { const float w = .55f * (1 - (y - 25.0f) / 1.35f); if (fabsf(x - FACE_X) < w) c = hex(0x120E14); }   // what he calls a beard
    c = mixc(c, hex(0x8A4636), .75f * bInk(y - 26.75f + .16f * (x - FACE_X) * (x - FACE_X), .08f) * (fabsf(x - FACE_X) < 1.5f));
    return c;
}
static C4 bShirt(float x, float y) {
    const float bow = y - .020f * (x - FACE_X) * (x - FACE_X) + .16f * sinf(x * .8f + y * .3f), s = fractf(bow / 1.5f), knit = .5f + .5f * sinf(x * 22) * sinf(y * 22);
    const float fold = pfbm(x * .5f + 60, y * .22f + 60, 4096, 4096, 35, 4);
    const float e = smooth(0, .06f, s) * (1 - smooth(.50f, .56f, s));
    return mulc(mixc(hex(0xF2EEE2), hex(0x1C2A5A), e), .70f + .42f * fold + .05f * knit);
}
static C4 bScarf(float x, float y, float along) {
    const float f = .5f + .5f * sinf(along * 7 + 2.6f * bNoise(x * .7f, y * .7f, 37));
    return mixc(hex(0x9C0E1C), hex(0xF03038), .15f + .8f * f);
}
// ---- his belt: a strap around the belly, the end of it through the buckle and under a keeper, and the loops of his trousers.
// It is only something to look at, the ball is gone when it gets there. All of it is measured from the middle of the buckle
static const float BELT_Y = 38.78f, BELT_H = .50f, TAIL_H = .40f, TAIL_X = 4.3f, KEEPER_X = 3.05f;
static float beltMid(float x) { return BELT_Y - .0055f * (x - FACE_X) * (x - FACE_X); }
static bool beltLoop(float u, float v) { const float a = fabsf(u); return fabsf(v) < .66f && (fabsf(a - 5.5f) < .24f || fabsf(a - 7.75f) < .24f); }
static float tailEdge(float u, float v) { return std::max(std::max(-.55f - u, fabsf(v) - TAIL_H), u + fabsf(v) * .9f - TAIL_X); }   // below 0 is on the loose end, which has a point
static float beltHeight(float x, float y) {
    const float u = x - FACE_X, v = y - beltMid(x); if (fabsf(v) > .70f || x > LANE_X) return -9;
    auto pad = [](float edge, float h) { const float k = sat(edge / .12f); return h * sqrtf(1 - (1 - k) * (1 - k)); };   // thick leather with a round edge
    float h = pad(BELT_H - fabsf(v), .15f); const float tail = -tailEdge(u, v); if (tail > 0) h = std::max(h, .13f + pad(tail, .12f));
    if (fabsf(u - KEEPER_X) < .17f && fabsf(v) < .56f) h = std::max(h, .22f + pad(std::min(.17f - fabsf(u - KEEPER_X), .56f - fabsf(v)), .13f));
    if (beltLoop(u, v)) { const float a = fabsf(u), in = .24f - std::min(fabsf(a - 5.5f), fabsf(a - 7.75f)); h = std::max(h, .12f + pad(in, .14f)); }
    return h;
}
static C4 bBelt(float x, float y, C4 under) {                // under: the shirt
    const float u = x - FACE_X, v = y - beltMid(x), tail = tailEdge(u, v), a = fabsf(u);
    auto stitch = [&](float d, float along) { return fabsf(d) < .035f && fractf(along * 3.2f) < .62f; };
    const C4 cloth = mulc(mixc(hex(0x2A3040), hex(0x4A5268), .5f + .5f * sinf((x + y) * 34)), .75f + .5f * bNoise(x * 2, y * 2, 51));
    if (beltLoop(u, v)) { const float in = std::min(fabsf(a - 5.5f), fabsf(a - 7.75f)); return stitch(in - .15f, y) ? hex(0xC89048) : cloth; }
    const float grain = bNoise(x * 9, y * 9, 53), crease = bNoise(x * 1.6f, y * 14, 54); C4 hide = mixc(hex(0x4A2410), hex(0x9A5426), .15f + .55f * grain + .3f * crease);
    if (fabsf(u - KEEPER_X) < .17f && fabsf(v) < .56f) return mulc(hide, .80f);
    if (tail < 0) {                                          // the loose end, with its holes. He used the third one, before lunch
        for (int i = 0; i < 4; i++) { const float d = hypotf(u - 1.35f - i * .42f, v); if (d < .085f) return hex(0x0C0604); if (d < .13f) hide = mulc(hide, .6f); }
        if (fabsf(u - 1.93f) < .03f + .02f * grain && fabsf(v) < .3f) hide = mulc(hide, .72f);   // where the buckle sat for years
        return stitch(tail + .10f, x + y * .5f) ? hex(0xE8C080) : mulc(hide, 1.08f);
    }
    if (fabsf(v) < BELT_H) { hide = mulc(hide, 1 - .45f * smooth(.22f, 0, tail)); return stitch(fabsf(v) - BELT_H + .11f, x) ? hex(0xD8A868) : hide; }
    if (v > 0) {                                             // the trousers
        if (stitch(v - .74f, x) || (a > .14f && a < .20f)) return a < .5f ? mulc(cloth, .5f) : hex(0xB07C3C);
        return mulc(cloth, .55f + .45f * smooth(0, .5f, v - BELT_H));
    }
    // the shirt, tucked in: gathers that open upwards, and the shade right above the belt
    const float near_ = smooth(1.5f, 0, -v - BELT_H), fold = .5f + .5f * sinf(x * 5.2f + 2.2f * bNoise(x * .9f, 3, 58) + u * v * .10f);
    return mulc(under, (1 - .42f * near_ * fold) * (1 - .35f * smooth(.28f, 0, -v - BELT_H)));
}
static BPaint bagPaint(float x, float y) {
    C4 c; const float dx = x - FACE_X, rim = bRim(x), jaw = 28.0f - .047f * dx * dx, collar = 29.3f - .035f * dx * dx;
    if (x > LANE_X) {                                        // the lane is a bottle
        const float u = (x - LANE_MID) / .85f; c = mixc(hex(0x0E3A20), hex(0x2F8A4C), sat(1 - fabsf(u + .15f))); if (y > 10) c = mixc(c, hex(0xC8F0C8), .55f * bInk(u + .55f, .10f));
        if (y > 24 && y < 31) { c = mixc(hex(0xF0E6C8), hex(0xD0C098), sat(fabsf(u))); for (float ly : { 24.4f, 30.6f }) c = mixc(c, hex(0x8A1C28), bInk(y - ly, .10f)); if (y > 25.4f && y < 27.2f && fabsf(u) < .6f) c = hex(0x8A1C28); if (y > 28 && fractf(y * 1.6f) < .35f && fabsf(u) < .55f) c = hex(0x6A5A48); }
        if (y < rim) c = y > rim - .85f ? mixc(hex(0x3A2418), hex(0x7A5030), sat((y - rim + .85f) * 1.2f) * (.6f + .4f * bNoise(x * 12, y * 12, 47))) : mixc(hex(0x15151E), hex(0x34364E), .2f + .6f * bNoise(x * 12, y * 12, 47));   // the band of the beret goes on here
    } else if (x > RAMPR_X && y > bBack(x) && y < RAMPR_Y) { // the right ramp: a brass plate with arrows
        const float v = fractf((y - fabsf(x - 16.12f) * .8f) / 1.25f), rivet = hypotf(fractf((x - RAMPR_X) / .59f) * .59f - .295f, y - RAMPR_Y + .24f);
        c = mixc(hex(0xB98A34), hex(0xE8C46C), .3f + .5f * bNoise(x * 14, y * .8f, 55)); if (v < .42f && y > RAMPR_TOP + .15f && y < RAMPR_Y - .5f) c = hex(0xB01824);
        if (y > RAMPR_Y - .5f) c = mulc(hex(0xC8CCD4), rivet < .10f ? .45f : y > RAMPR_Y - .07f ? 1.15f : .85f);   // a steel flap, riveted on
        if (bBend(x, y) > 0) c = mixc(hex(0x15151E), hex(0x34364E), .2f + .6f * bNoise(x * 12, y * 12, 47));       // the beret, around the bend
    } else if (x < RAMPL_X && y >= rim && y < RAMPL_Y) {     // the left one: the leather band of the beret, let down
        const float v = fractf((y - fabsf(x - 2.6f) * .8f) / 1.25f), rivet = hypotf(fractf((x - 1.0f) / .64f) * .64f - .32f, y - RAMPL_Y + .24f);
        c = mixc(hex(0x3A2418), hex(0x7A5030), bNoise(x * 7, y * 7, 57)); if (v < .34f && y > rim + .35f && y < RAMPL_Y - .5f) c = hex(0xF0C040);
        if (y > RAMPL_Y - .5f) c = mulc(hex(0xC8CCD4), rivet < .10f ? .45f : y > RAMPL_Y - .07f ? 1.15f : .85f);
    } else if (y < rim) {                                   // wool, with folds that run to the little stalk in the middle
        const float a = atan2f(y + 1.5f, x - 9), f = .5f + .5f * sinf(a * 26 + 3 * bNoise(x * .5f, y * .5f, 45)), w = bNoise(x * 12, y * 12, 47);
        c = mixc(hex(0x12121C), hex(0x34364E), .15f + .45f * f * f + .28f * w);
        if (y > rim - .85f) c = mixc(hex(0x3A2418), hex(0x7A5030), sat((y - rim + .85f) * 1.2f) * (.6f + .4f * w));
    } else if (y < jaw) c = mulc(bFace(x, y), .72f + .28f * smooth(rim, rim + 1.5f, y));
    else if (y < collar) c = mulc(mixc(hex(0xB87850), hex(0xD89A70), bNoise(x * 3, y * 3, 49)), .72f + .28f * smooth(0, 1.4f, y - jaw));   // the neck, in the shade of the chin
    else c = bShirt(x, y);
    if (x < LANE_X && y >= rim) c = mixc(c, hex(0x4A1E14), .8f * bInk(y - jaw, .09f));
    if (x < LANE_X) {                                        // the red scarf: around the neck, a knot, and two ends
        const float band = y - collar; if (fabsf(band) < .62f) c = mulc(bScarf(x, y, band * 1.2f + x * .08f), 1 - .35f * smooth(.2f, .62f, band));
        const float side = fabsf(dx), t = (y - 29.3f) / 5.6f, mid = .75f + 2.7f * t + .25f * sinf(y * 1.3f), wide = .42f + .55f * t;
        if (t > 0 && t < 1 - .05f * sinf(x * 9) && fabsf(side - mid - .9f * t) < wide) c = bScarf(x, y, (side - mid) * 1.3f + 4);
        const float k = hypotf(dx / .95f, (y - 29.3f) / .72f); if (k < 1) c = mulc(bScarf(x, y, x * 1.4f), 1.12f - .4f * k * k);
        const float r = hypotf(dx, y - 31.8f);               // the cockade with his career on it
        if (r < 2.35f) { const float p = .92f + .08f * sinf(atan2f(y - 31.8f, dx) * 28); c = mulc(hex(r < .75f ? 0x2A48B0 : r < 1.2f ? 0xF4F0E6 : 0x9C1828), p); if (r > 1.2f) c = mixc(c, hex(0x18141C), .45f); if (r > 2.2f) c = hex(0xD8A838); }
    }
    if (x > LANE_X) { if (y > 38.6f) c = mulc(hex(0x20242C), .8f + .4f * bNoise(x * 8, y * 8, 51)); }
    else if (y > BELT_Y - 2.6f) c = bBelt(x, y, c);
    BPaint o = { c, c, -1 }; const BLamp* L = bLamps();
    for (int i = 0; i < LAMPS; i++) {
        const float u = (x - L[i].x) / L[i].r, v = (y - L[i].y) / L[i].r, d = hypotf(u, v); if (d > 1.18f) continue;
        o.light = i; if (d > 1) { o.off = hex(0x18141C); o.on = hex(0x40302C); break; }
        const C4 k = hex(L[i].c); const bool ink = L[i].s && bLetter(L[i].s, u, v);
        o.off = mulc(k, ink ? .10f : .34f + .10f * (1 - d)); o.on = ink ? mulc(k, .22f) : mixc(k, hex(0xFFFFFF), .75f * sat(1 - d * 1.15f)); break;
    }
    return o;
}

// ------------------------------------------------------------------ the shape of the table, and everything that stands on it
static float bagGround(V3 p) {
    const float arch = (hypotf((p.x - ARCH_X) / ARCH_RX, (p.y - ARCH_Y) / ARCH_RY) - 1) * ARCH_RX;
    float edge = std::max(std::max(WALL_L - p.x, p.x - WALL_R), p.y - 40.2f); if (p.y < ARCH_Y) edge = arch;
    const float pit = pEl(p, { MOUTH_AT.x, MOUTH_AT.y, 0 }, { MOUTH_RX, MOUTH_RY, 1.5f });
    float d = std::max(p.z, -pit);
    if (p.y < 15.5f) {                                       // the deck and what leads up to it; the slopes are a little steeper than their distance
        d = std::min(d, std::max(p.z - DECK_Z, p.x < RAMPR_X ? p.y - bRim(p.x) : std::max(p.y - bBack(p.x), p.x - LANE_X)));
        d = std::min(d, std::max((p.z - bRampL(p.x, p.y)) * .92f, std::max(p.x - RAMPL_X, p.y - RAMPL_Y)));
        const float right = std::max(std::max(RAMPR_X - p.x, p.x - LANE_X), std::max(p.y - RAMPR_Y, bBack(p.x) - p.y));
        d = std::min(d, std::max((p.z - bRampR(p.y)) * .75f, right)); d = std::min(d, std::max(std::max(p.z - RAMPR_Z - .35f, -bBend(p.x, p.y)), std::max(right, p.y - BEND_AT.y)));
        d = std::min(d, std::max((p.z - bLaneZ(p.y)) * .95f, LANE_X - p.x));
    }
    if (p.y > 37.4f && p.z < .5f) d = std::min(d, (p.z - beltHeight(p.x, p.y)) * .5f);
    else if (p.y > 36.9f) d = std::min(d, std::max(p.z - .36f, .1f));   // near the belt: small steps, so that no ray jumps over it
    return std::max(std::max(d, -1.6f - p.z), edge);
}
struct BBuild {
    std::vector<BPrim>& v; int grp = -1; u32 when = ~0u; int melt = 0;
    void put(BPrim q) { q.grp = grp; q.when = when; q.melt = melt; v.push_back(q); }
    void caps(V3 a, V3 b, float r, float r2, int m) { put({ BP_CAPS, a, b, r, r2, m }); }
    void ell(V3 a, V3 r, int m, float turn = 0) { put({ BP_ELL, a, r, turn, 0, m }); }
    void lid(V3 a, V3 r, float cut, float side, int m) { put({ BP_LID, a, r, cut, side, m }); }
    void box(V3 a, V3 h, float r, int m, float turn = 0) { put({ BP_BOX, a, h, r, turn, m }); }
    void wall(V2 a, V2 b, float z0, float z1, float r, int m, float soft = .12f) { put({ BP_WALL, { a.x, a.y, z0 }, { b.x, b.y, z1 }, r, soft, m }); }
    void cyl(V2 a, float z0, float z1, float r, int m, float soft = .08f) { put({ BP_CYL, { a.x, a.y, z0 }, { a.x, a.y, z1 }, r, soft, m }); }
    void tri(V2 a, V2 b, V2 c, float h, int m, float soft = .15f) { BPrim q = { BP_TRI, { a.x, a.y, 0 }, { b.x, b.y, 0 }, h, soft, m }; q.c = c; put(q); }
    void part(int g = -1, u32 w = ~0u) { grp = g; when = w; }
};
static void bagEye(BBuild& B, int g, float x) {
    const V2 at = { x, EYE_AT.y }; const float out = x < FACE_X ? -1.f : 1.f;
    B.part(g, 1); B.cyl(at, 0, .42f, EYE_R, BM_SKIRT); B.ell({ at.x, at.y, .55f }, { 1.30f, 1.24f, 1.0f }, BM_EYE);
    B.lid({ at.x, at.y, .55f }, { 1.44f, 1.38f, 1.13f }, .80f + (out > 0 ? .14f : 0), 1, BM_SKIN);   // he has seen pinball before
    B.part(g, 2); B.cyl(at, 0, .42f, EYE_R + .08f, BM_SKIRTLIT); B.ell({ at.x, at.y, .62f }, { 1.42f, 1.36f, 1.22f }, BM_EYE); B.lid({ at.x, at.y, .55f }, { 1.52f, 1.46f, 1.28f }, -.85f, 1, BM_SKIN);
    B.part();
}
// The beret: a wide soft saucer that is lower on the left, with a roll along its edge. The table is a hole in it
static float bagBeret(V3 p) {
    static const float RX = 13.3f, RY = 7.3f, RZ = 2.9f, N = 2.5f;
    const float dx = p.x - 9.7f, dy = p.y - (5.25f - .055f * dx - .0035f * fabsf(dx) * dx * (dx > 0 ? 1.f : -1.f) * .5f), u = fabsf(dx) / RX, v = fabsf(dy) / RY;
    const float rho = std::max(.001f, powf(powf(u, N) + powf(v, N), 1 / N)), ang = atan2f(dy / RY, dx / RX);
    const float roll = (rho - .87f) / .045f, drape = .012f * sinf(ang * 5 + 1.2f) + .008f * sinf(ang * 13 + .5f * dx);
    const float w = rho * (1 + drape), F = std::max(.001f, sqrtf(w * w + p.z * p.z / (RZ * RZ)));
    const float gx = powf(u / rho, N - 1) / RX * w / F, gy = powf(v / rho, N - 1) / RY * w / F, gz = p.z / (RZ * RZ) / F;
    float d = (F - 1) / std::max(.05f, sqrtf(gx * gx + gy * gy + gz * gz)) * .85f + .16f * expf(-roll * roll);
    const float hole = p.y < ARCH_Y ? (hypotf((p.x - ARCH_X) / ARCH_RX, (p.y - ARCH_Y) / ARCH_RY) - 1) * ARCH_RX : std::max(WALL_L - p.x, p.x - WALL_R);
    return std::max(d, (.25f - hole) * .9f);
}
// An ear, seen from the front: a plate, the rim that curls around it, the fold inside, the bowl and the lobe. e: -1 left, 1 right
static void bagEar(BBuild& B, float x, float y, float e) {
    auto at = [&](float u, float v, float z) { return V3{ x + e * (u + .10f * -v), y + v, z }; };   // a little further out at the top
    auto line = [&](const std::vector<V3>& p, float r0, float r1) { const int n = (int)p.size() - 1; for (int i = 0; i < n; i++) B.caps(p[i], p[i + 1], mixf(r0, r1, i / (float)n), mixf(r0, r1, (i + 1) / (float)n), BM_EAR); };
    B.melt = 3;
    B.ell(at(1.15f, -.25f, .15f), { 1.40f, 2.15f, .42f }, BM_EAR, e * .10f); B.ell(at(.80f, 1.75f, .28f), { .66f, .80f, .42f }, BM_EAR);
    line({ at(.55f, -.35f, .55f), at(.20f, -.9f, .68f), at(.25f, -1.6f, .74f), at(.75f, -2.2f, .76f), at(1.45f, -2.35f, .76f), at(2.1f, -1.95f, .76f), at(2.45f, -1.2f, .74f), at(2.45f, -.3f, .70f), at(2.2f, .55f, .64f), at(1.75f, 1.25f, .55f), at(1.25f, 1.75f, .45f) }, .22f, .27f);
    line({ at(1.75f, -1.5f, .50f), at(1.65f, -.75f, .62f), at(1.62f, -.05f, .64f), at(1.35f, .65f, .62f), at(.85f, .98f, .60f) }, .12f, .20f); line({ at(1.05f, -1.55f, .48f), at(1.35f, -1.1f, .58f), at(1.65f, -.75f, .62f) }, .10f, .15f);
    B.ell(at(.18f, .25f, .60f), { .27f, .46f, .40f }, BM_EAR);
    B.melt = 0;
    B.ell(at(.88f, -.02f, .42f), { .56f, .82f, .24f }, BM_EARIN); B.ell(at(.70f, .10f, .55f), { .34f, .46f, .16f }, BM_DARK);
}
static BScene bagScene() {
    BScene S; S.ground = bagGround; S.paint = bagPaint; BBuild B = { S.v };
    // the rail around the table
    B.wall({ WALL_L, 40 }, { WALL_L, ARCH_Y }, 0, 1.15f, WALL_W, BM_RAIL, .3f); B.wall({ WALL_R, 40 }, { WALL_R, ARCH_Y }, 0, 1.15f, WALL_W, BM_RAIL, .3f);
    const int N = 30; for (int i = 0; i < N; i++) B.wall(archAt(i / (float)N), archAt((i + 1) / (float)N), 0, 2.1f, WALL_W, BM_RAIL, .3f);
    for (float x : { WALL_L, WALL_R }) B.caps({ x, 14.6f, .7f }, { x, ARCH_Y, 1.65f }, WALL_W, WALL_W, BM_HAIR);
    // the rails of the ramps: each one begins and ends in a knob
    auto handrail = [&](const std::vector<V3>& p) { for (size_t i = 0; i + 1 < p.size(); i++) B.caps(p[i], p[i + 1], .15f, .15f, BM_GOLD); for (const V3& e : { p.front(), p.back() }) B.ell(e, { .25f, .25f, .25f }, BM_GOLD); };
    const float gateY = 10.19f + WIRE_HALF + .15f;           // the front side of the way into the wire
    handrail({ { RAMPL_X, RAMPL_Y, .25f }, { RAMPL_X, bRim(RAMPL_X), DECK_Z + .25f } });
    handrail({ { RAMPR_X, RAMPR_Y, .25f }, { RAMPR_X, RAMPR_TOP, RAMPR_Z + .25f }, { RAMPR_X, gateY, RAMPR_Z + .25f } });
    // the right rail of the brass ramp goes on around the bend, and ends where the wire begins
    std::vector<V3> bend = { { LANE_X - .15f, RAMPR_Y, .25f }, { LANE_X - .15f, BEND_AT.y, RAMPR_Z + .35f } };
    for (int i = 1; i <= 8; i++) bend.push_back({ BEND_AT.x + BEND_R * cosf(i * PI_ / 16), BEND_AT.y - BEND_R * sinf(i * PI_ / 16), RAMPR_Z + .35f });
    bend.push_back({ RAMPR_X, BACK_Y, RAMPR_Z + .35f }); handrail(bend);
    // a piping along the beret, from one side to the other: over the leather ramp it is a flat brass strip
    for (int i = 0; i < 8; i++) { auto at = [](int k) { const float x = mixf(RAMPL_X, RAMPR_X, k / 8.f); return V3{ x, bRim(x), DECK_Z - .04f }; }; B.caps(at(i), at(i + 1), .10f, .10f, BM_LIP); }
    for (int i = 0; i < 4; i++) { auto at = [](int k) { const float x = mixf(WALL_L + WALL_W, RAMPL_X, k / 4.f); return V3{ x, bRim(x), DECK_Z - .06f }; }; B.caps(at(i), at(i + 1), .11f, .11f, BM_GOLD); }
    // the wireforms: four rails, and a hoop now and then. The ball lies in them
    for (int w = 0; w < WIRES; w++) {
        const BagWire& W = bWire(w); const int n = (int)W.p.size(); std::vector<V3> side(n);
        for (int i = 0; i < n; i++) { const V3 d = W.p[std::min(n - 1, i + 1)] - W.p[std::max(0, i - 1)]; side[i] = norm(V3{ -d.y, d.x, 0 }); }
        auto rail = [&](int i, float a) { return W.p[i] + V3{ 0, 0, BALL_R } + side[i] * (.60f * sinf(a)) + V3{ 0, 0, -.60f * cosf(a) }; };   // a: around the ball, 0 is below it
        for (float a : { -1.65f, -.55f, .55f, 1.65f }) for (int i = wireFrom(w); i + 1 < n; i += 2) B.caps(rail(i, a), rail(std::min(n - 1, i + 2), a), .075f, .075f, BM_STEEL);
        // hoops at even distances, the first and the last one right at its ends and thicker
        const float s0 = W.at[wireFrom(w)], all = W.all - s0; const int hoops = (int)(all / 2.6f + .5f);
        for (int h = 0; h <= hoops; h++) {
            int i = wireFrom(w); while (i + 1 < n && W.at[i] < s0 + all * h / hoops - .01f) i++;
            const float r = h == 0 || h == hoops ? .13f : .085f; for (int k = 0; k < 6; k++) B.caps(rail(i, -1.65f + k * .55f), rail(i, -1.10f + k * .55f), r, r, BM_GOLD);
        }
    }
    for (float y : { 16.0f, 21.0f }) B.caps({ WALL_L - .3f, y, .9f }, { WALL_L - .1f, y, 1.75f }, .13f, .13f, BM_STEEL);   // and what holds them
    B.caps({ WALL_R, 18.6f, 1.0f }, { 19.95f, 18.6f, 1.8f }, .13f, .13f, BM_STEEL); B.caps({ LANE_X, 25.4f, .7f }, { 17.75f, 25.4f, 1.4f }, .13f, .13f, BM_STEEL);
    // the beret, and the little stub on top of it
    S.own = bagBeret; B.put({ BP_OWN, { -5, -4, 0 }, { 25, 13, 0 }, 0, 0, BM_FELT }); B.wall({ 9.3f, -1.3f }, { 9.6f, -2.75f }, .7f, 1.5f, .36f, BM_FELT, .14f);
    for (int s = 0; s < 2; s++) {                            // ears, hair, sleeves
        const float e = s ? 1.f : -1.f, x0 = s ? WALL_R : WALL_L;
        bagEar(B, x0 + e * .35f, 15.4f, e); B.caps({ x0 + e * .15f, 11.0f, .9f }, { x0 + e * .1f, 14.0f, .8f }, .50f, .36f, BM_HAIR);
        B.caps({ x0 + e * .1f, 30.2f, -.6f }, { x0 + e * 1.9f, 34.0f, -.7f }, 1.0f, 1.5f, BM_SHIRT); B.caps({ x0 + e * 1.9f, 34.0f, -.7f }, { x0 + e * 1.7f, 43, -.7f }, 1.5f, 1.3f, BM_SHIRT);
    }
    // the buckle: a brass frame with round corners, its bar, and the pin that lies over the frame
    {
        const float w = .92f, h = .70f, r = .22f; std::vector<V3> f; auto at = [&](float u, float v, float z) { return V3{ FACE_X + u, BELT_Y + v, z }; };
        for (int q = 0; q < 4; q++) for (int i = 0; i < 4; i++) { const float a = (q + i / 3.f) * PI_ / 2; f.push_back(at((q == 0 || q == 3 ? 1 : -1) * (w - r) + r * cosf(a), (q < 2 ? 1 : -1) * (h - r) + r * sinf(a), .30f)); }
        for (size_t i = 0; i < f.size(); i++) B.caps(f[i], f[(i + 1) % f.size()], .125f, .125f, BM_GOLD);
        B.caps(at(-.42f, -h, .24f), at(-.42f, h, .24f), .08f, .08f, BM_GOLD); B.caps(at(-.46f, 0, .36f), at(.62f, 0, .40f), .085f, .075f, BM_STEEL); B.caps(at(.62f, 0, .40f), at(1.0f, 0, .42f), .075f, .06f, BM_STEEL);
        B.caps(at(-.42f, -.10f, .30f), at(-.42f, .10f, .30f), .12f, .12f, BM_STEEL);
    }
    // the bottle and the plunger, which is its cork
    B.wall({ LANE_X, 14 }, { LANE_X, 40 }, 0, .85f, .15f, BM_GLASS); B.wall({ LANE_X, LANE_TOP }, { LANE_X, 14 }, 0, DECK_Z + .6f, .15f, BM_GLASS);
    for (int k = 0; k < 6; k++) { const float y = PLUNGER_Y + PLUNGER_PULL * k / 5; B.part(G_PLUNGER, 1u << k); B.caps({ LANE_MID, y + .52f, .5f }, { LANE_MID, y + 1.5f, .5f }, .52f, .58f, BM_CORK); B.caps({ LANE_MID, y + 1.9f, .5f }, { LANE_MID, 40.6f, .5f }, .14f, .14f, BM_STEEL); } B.part();
    for (float x : LANE_POST) B.wall({ x, LANES_Y0 }, { x, LANES_Y1 }, DECK_Z, DECK_Z + .8f, .18f, BM_GOLD, .16f);
    B.cyl(BADGE_AT, DECK_Z, DECK_Z + .85f, BADGE_R, BM_GOLD, .14f); B.ell({ BADGE_AT.x, BADGE_AT.y, DECK_Z + .85f }, { .30f, .30f, .22f }, BM_TABAC);
    bagEye(B, G_EYEL, EYE_AT.x); bagEye(B, G_EYER, bMir(EYE_AT.x));
    // a nose with a history
    B.melt = 2;
    for (int s = 0; s < 2; s++) {
        B.part(G_NOSE, 1u << s); const int m = s ? BM_NOSELIT : BM_NOSE; const float up = s * .15f;
        B.caps({ FACE_X, 11.7f, .05f }, { FACE_X, 16.8f, .55f }, .50f, .95f, m); B.ell({ NOSE_AT.x, NOSE_AT.y, .65f + up }, { NOSE_R + up * .5f, NOSE_R + up * .5f, 1.15f }, m);
        for (float x : { WING_AT.x, bMir(WING_AT.x) }) B.ell({ x, WING_AT.y, .35f }, { WING_R, WING_R, .62f }, m);
    }
    B.melt = 0; B.part(); for (float x : { 8.72f, bMir(8.72f) }) B.ell({ x, 18.86f, .52f }, { .30f, .20f, .24f }, BM_DARK);
    // a very thin mustache, waxed
    for (int e = 0; e < 2; e++) for (int s = 0; s < 4; s++) { B.part(e ? G_STACHER : G_STACHEL, 1u << s); for (int i = 0; i + 1 < STACHES; i++) { auto at = [&](int k) { const V2 q = stacheAt(k, s); return V3{ e ? bMir(q.x) : q.x, q.y, .42f + .05f * sat(k - 5) }; }; auto fat = [](int k) { return .25f - .16f * k / (STACHES - 1); }; B.caps(at(i), at(i + 1), fat(i), fat(i + 1), BM_HAIR); } }
    // the mouth, open, and the same mouth when it is full
    B.part(G_MOUTH, 1);
    for (int i = 0; i < 18; i++) { const float a = i * TAU / 18, b = (i + 1) * TAU / 18; auto at = [](float q) { return V3{ MOUTH_AT.x + (MOUTH_RX + .12f) * cosf(q), MOUTH_AT.y + (MOUTH_RY + .12f) * sinf(q) * (sinf(q) < 0 ? 1 - .18f * powf(1 - fabsf(cosf(q)), 4) : 1.05f), .02f }; }; B.caps(at(a), at(b), .20f + .08f * std::max(0.f, sinf(a)), .20f + .08f * std::max(0.f, sinf(b)), BM_LIP); }
    for (int i = -2; i <= 2; i++) if (i != 1) B.box({ MOUTH_AT.x + i * .50f, MOUTH_AT.y - .78f + .05f * i * i, -.25f }, { .22f, .13f, .30f }, .07f, BM_TOOTH);   // one of them is on holiday
    B.ell({ MOUTH_AT.x + .1f, MOUTH_AT.y + .45f, -.75f }, { .85f, .55f, .35f }, BM_TONGUE);
    B.part(G_MOUTH, 2);
    B.caps({ MOUTH_AT.x - 1.05f, MOUTH_AT.y + .05f, .15f }, { MOUTH_AT.x + 1.05f, MOUTH_AT.y - .05f, .15f }, .34f, .30f, BM_LIP); B.ell({ MOUTH_AT.x, MOUTH_AT.y, -.1f }, { 1.9f, 1.3f, .32f }, BM_SKIN);
    B.part();
    for (int k = 0; k < CIGS; k++) {
        B.part(G_CIG, 1u << k); const V3 d = CIG_B - CIG_A; auto at = [&](float t) { return CIG_A + d * t; }; const float end = cigLeft(k);
        B.caps(at(0), at(.27f), .31f, .31f, BM_FILTER); if (k + 1 < CIGS) { B.caps(at(.30f), at(end - .03f), .30f, .30f, BM_PAPER); B.caps(at(end), at(end + .01f), .31f, .31f, BM_EMBER); B.caps(at(end + .04f), at(end + .09f), .25f, .19f, BM_ASH); }
        else B.caps(at(.28f), at(.30f), .30f, .27f, BM_ASH);
    }
    // cheese: three to knock over, and two that kick
    for (int i = 0; i < 3; i++) { u32 up = 0; for (int k = 0; k < 8; k++) if (!(k >> i & 1)) up |= 1u << k; B.part(G_CHEESE, up); const int m[3] = { BM_CHEESE, BM_BRIE, BM_BLUE }; if (i == 1) B.ell({ 1.20f, CHEESE_Y[i], .55f }, { .72f, .90f, .62f }, m[i]); else B.box({ 1.42f, CHEESE_Y[i], .55f }, { .46f, .86f, .60f }, .10f, m[i]); }
    for (int s = 0; s < 2; s++) { B.part(G_TABAC, 1u << s); B.box({ LANE_X - .42f + s * .24f, TABAC_Y, .60f }, { .24f, 1.05f, .62f }, .07f, BM_TABAC); }
    for (int e = 0; e < 2; e++) for (int s = 0; s < 2; s++) {
        B.part(e ? G_SLINGR : G_SLINGL, 1u << s); auto X = [&](V2 q) { return V2{ e ? bMir(q.x) : q.x, q.y }; };
        B.tri(X(SLING[0]), X(SLING[1]), X(SLING[2]), .95f, s ? BM_CHEESEHOT : BM_CHEESE); const V2 a = X(SLING[0]), c = X(SLING[2]); const float o = (e ? -1 : 1) * (.05f + s * .28f); B.wall({ a.x, a.y }, { a.x + (c.x - a.x) * .5f + o, a.y + (c.y - a.y) * .5f - fabsf(o) * .5f }, .35f, .7f, .13f, BM_LIP); B.wall({ a.x + (c.x - a.x) * .5f + o, a.y + (c.y - a.y) * .5f - fabsf(o) * .5f }, c, .35f, .7f, .13f, BM_LIP);
    }
    B.part();
    for (int e = 0; e < 2; e++) {
        auto X = [&](V2 q) { return V2{ e ? bMir(q.x) : q.x, q.y }; };
        for (int i = 0; i < 2; i++) B.wall(X(GUIDE[i]), X(GUIDE[i + 1]), 0, .75f, .15f, BM_STEEL);
        for (int f = 0; f < FLIPS; f++) {                    // fresh every morning
            B.part(e ? G_FLIPR : G_FLIPL, 1u << f); const float a = mixf(FLIP_REST, FLIP_UP, f / (float)(FLIPS - 1)); const V2 p = X(FLIP_AT), q = X({ FLIP_AT.x + FLIP_L * cosf(a), FLIP_AT.y + FLIP_L * sinf(a) });
            B.caps({ p.x, p.y, .55f }, { q.x, q.y, .50f }, FLIP_R0, FLIP_R1, BM_BREAD);
        }
        B.part();
    }
    S.sort(); return S;
}
static BCam bagCam(int w, int h) {
    BCam C; C.eye = { 10, 51, 50 }; C.right = { 1, 0, 0 }; C.fwd = norm(V3{ 0, -31, -50 }); C.up = { 0, C.fwd.z, -C.fwd.y }; C.f = 1; C.cx = C.cy = 0;
    float x, z, top, low; C.at({ 9, -3.0f, 2.6f }, x, top, z); C.at({ 10, 40.3f, 0 }, x, low, z);
    C.f = (h - 3) / (low - top); C.cy = 1 - C.f * top; C.cx = w / 2.f; return C;
}

// ------------------------------------------------------------------ the picture of the title: a baguette with a face
static BScene bagTitleScene() {
    BScene S; BBuild B = { S.v };
    S.back = [](float x, float y) -> u32 { const float v = 1 - .55f * hypotf(x - .5f, y - .5f); return toU(mulc(hex(x < .333f ? 0x2A48B0 : x < .667f ? 0xE8E4D8 : 0xC82838), v)); };
    B.caps({ -1.0f, 5.6f, 0 }, { .35f, -2.3f, 0 }, 1.45f, 1.25f, BM_BREAD);
    for (float x : { -.55f, .75f }) { const float y = -1.5f; B.ell({ x, y, 1.12f }, { .55f, .50f, .42f }, BM_EYE); B.lid({ x, y, 1.12f }, { .62f, .57f, .50f }, -.02f, 1, BM_BREAD); }
    B.ell({ .02f, -.45f, 1.45f }, { .36f, .52f, .45f }, BM_NOSE);
    for (float e : { -1.f, 1.f }) { static const V2 M[] = { { 0, 0 }, { .55f, .12f }, { 1.15f, .05f }, { 1.65f, -.35f }, { 1.72f, -.85f }, { 1.42f, -1.0f }, { 1.25f, -.75f } }; for (int i = 0; i < 6; i++) B.caps({ .02f + e * M[i].x, .28f + M[i].y, 1.55f - M[i].x * .45f }, { .02f + e * M[i + 1].x, .28f + M[i + 1].y, 1.55f - M[i + 1].x * .45f }, .13f - i * .012f, .12f - i * .012f, BM_HAIR); }
    B.caps({ -.45f, .82f, 1.38f }, { .28f, .78f, 1.42f }, .09f, .07f, BM_LIP);
    B.caps({ .25f, .85f, 1.5f }, { .85f, 1.05f, 1.9f }, .13f, .13f, BM_FILTER); B.caps({ .92f, 1.07f, 1.95f }, { 1.75f, 1.35f, 2.45f }, .12f, .12f, BM_PAPER); B.caps({ 1.8f, 1.37f, 2.5f }, { 1.84f, 1.39f, 2.52f }, .13f, .13f, BM_EMBER);
    B.melt = 1; B.ell({ .45f, -3.0f, .25f }, { 2.25f, .85f, 1.5f }, BM_FELT, .14f); B.ell({ 1.5f, -2.75f, .2f }, { 1.4f, .8f, 1.2f }, BM_FELT, .3f); B.caps({ .4f, -3.6f, .2f }, { .55f, -4.3f, .2f }, .16f, .13f, BM_FELT); B.melt = 0;
    S.sort(); return S;
}
// Where the big word at the bottom goes: as wide as the picture, but never so tall that no room is left for the face
struct BagWord {
    int size, top, low, y;                                   // of the font; the first and last row of its capitals; where its line starts
    BagWord(int w, int h) {
        const int edge = std::max(8, h / 20);
        for (size = std::min(w * 27 / 100, h * 40 / 100); size > 12; size--) {
            rows(); if (textW(face(TF_IMPACT, size), "BAGUETTE") <= w - 14 && low - top < h * 28 / 100) break;
        }
        rows(); y = h - edge - low; top += y; low += y;
    }
    void rows() {
        const Gly& g = face(TF_IMPACT, size).g[(int)'B']; top = g.h; low = 0;
        for (int j = 0; j < g.h; j++) for (int i = 0; i < g.w; i++) if (g.b[(size_t)j * g.w + i]) { top = std::min(top, j); low = std::max(low, j + 1); }
    }
};
// He is as large as he can be with beret, mustache and cigarette all above the word
static BCam bagTitleCam(int w, int h, int wordTop) {
    BCam C; C.eye = { 0, 3, 24 }; C.right = { 1, 0, 0 }; C.fwd = norm(V3{ 0, -.13f, -1 }); C.up = { 0, C.fwd.z, -C.fwd.y }; C.f = 1; C.cx = C.cy = 0;
    float x, z, top, low; C.at({ .5f, -4.25f, .2f }, x, top, z); C.at({ .5f, 1.72f, 1.6f }, x, low, z);
    C.f = (wordTop - 4) / (low - top); C.cy = 1 - C.f * top; C.cx = w * .64f; return C;
}

// ------------------------------------------------------------------ all the pictures for one size of the window
struct BagArt {
    int w, h, tw, th; BCam cam; BagWord word; BShot base, title; std::vector<BPatch> patch[G_ALL]; std::atomic<int> done{ 0 }; std::atomic<bool> ok{ false }; std::atomic<int> all{ 1 }; double ms = 0;
    BagArt(int W, int H, int TW, int TH) : w(W), h(H), tw(TW), th(TH), cam(bagCam(W, H)), word(TW, TH) {}
    static void blank(BShot& s, int w, int h) { s.w = w; s.h = h; s.c.assign((size_t)w * h, 0); s.z.assign((size_t)w * h, 1e9f); }
    Box reach(const BScene& S, int g) const {                // the part of the picture that a moving part can change, with its shadow
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (auto& q : S.v) if (q.grp == g) for (int k = 0; k < 16; k++) {
            const float m = q.type == BP_ELL || q.type == BP_LID || q.type == BP_BOX ? std::max(q.b.x, q.b.y) : q.type == BP_TRI ? .1f : std::max(q.r, q.r2);
            V3 p = q.type == BP_ELL || q.type == BP_LID || q.type == BP_BOX || !(k & 8) ? q.a : q.b; if (q.type == BP_TRI && (k & 12) == 12) p = { q.c.x, q.c.y, 0 };
            float x, y, z; if (!cam.at({ p.x + (k & 1 ? m + 1.1f : -m - .3f), p.y + (k & 2 ? m + 1.1f : -m - .4f), k & 4 ? p.z + m : 0 }, x, y, z)) continue; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y);
        }
        return meet({ (int)x0 - 2, (int)y0 - 2, (int)(x1 - x0) + 5, (int)(y1 - y0) + 5 }, { 0, 0, w, h });
    }
    void make() {
        const double t0 = nowMs(); const BScene S = bagScene(); u8 st[BGROUPS] = {}; std::vector<Box> bx; int rows = h + th; for (int g = 0; g < G_ALL; g++) { bx.push_back(reach(S, g)); rows += bx[g].h * (BAG_STATES[g] - 1); } all = rows;
        blank(title, tw, th); { const BScene T = bagTitleScene(); bRender(T, bagTitleCam(tw, th, word.top), st, title, { 0, 0, tw, th }, 0, &done); }
        blank(base, w, h); bRender(S, cam, st, base, { 0, 0, w, h }, LAMPS, &done);
        for (int g = 0; g < G_ALL; g++) for (int k = 1; k < BAG_STATES[g]; k++) {
            BShot s; blank(s, w, h); st[g] = (u8)k; const Box b = bx[g]; bRender(S, cam, st, s, b, 0, &done); st[g] = 0;
            BPatch p; p.grp = g; p.state = k; p.eyes = s.eyes;
            for (int y = b.y; y < b.y + b.h; y++) for (int x = b.x; x < b.x + b.w; x++) { const int i = y * w + x; if (s.c[i] != base.c[i] || fabsf(s.z[i] - base.z[i]) > .05f) p.dots.push_back({ i, s.c[i], s.z[i] }); }
            patch[g].push_back(std::move(p));
        }
        ms = nowMs() - t0; ok = true;
    }
};
// The last one made is kept, so closing and opening the game costs nothing
static std::shared_ptr<BagArt> bagArt(int w, int h, int tw, int th) {
    static std::shared_ptr<BagArt> last; if (last && last->w == w && last->h == h) return last;
    for (int c = 32; c < 127; c++) bGly[c] = &UIB().g[c]; bLamps();
    auto a = last = std::make_shared<BagArt>(w, h, tw, th);
    std::thread([a] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); a->make(); }).detach();
    return a;
}
