// hairs.h - the brush head as separate hairs. Each one has a root in the ferrule and a tip that rubs along the surface:
// pressing makes more of them touch and bends them further, friction leaves the tips behind, a turn swings them round,
// and as the paint runs out they gather into tufts with gaps between.
#pragma once
#include "paint.h"

struct HairSeg { int16_t ax, ay, bx, by; float v, w; }; // one hair lying on the surface: tip, bend (1/64 unit; 1/256 on very fine grids), firmness, half width (units)
struct HairKind { float per, lo, hi, length, conv, splay, clump, rag, dome, ferr; };
// per: hairs per unit of radius (flat kinds) or of area (round kinds); length: free hair in radii; conv, splay: footprint at no and full pressure;
// clump: how strongly hairs stick in tufts; rag: uneven lengths; dome: how much shorter the outer hairs are; ferr: ferrule width
static const HairKind HAIR_[T_STIPPLER + 2] = {
    { 1.1f, 70, 700, 3.6f, .45f, .62f, .25f, .07f, .62f, .36f },   // round sable
    { 9.0f, 90, 950, 2.1f, .72f, .42f, .58f, .10f, .34f, .74f },   // hog flat
    { 10.f, 90, 950, 2.3f, .68f, .42f, .42f, .10f, .42f, .66f },   // filbert
    { 5.0f, 70, 500, 1.9f, .84f, .24f, .88f, .16f, .16f, .20f },   // fan
    { 5.0f, 24, 120, 9.0f, .50f, .55f, .15f, .05f, .55f, .60f },   // rigger
    { .42f, 200, 1000, 2.5f, .60f, .46f, .30f, .06f, .50f, .42f },   // mop
    { 9.0f, 90, 950, 2.1f, .74f, .36f, .30f, .04f, .01f, .70f },     // angled
    { 8.0f, 120, 1000, 1.7f, .82f, .26f, .45f, .12f, .12f, .82f },   // hake
    { .55f, 200, 1000, 1.4f, .80f, .24f, .60f, .26f, .10f, .80f },   // stippler
    { 1, 1, 1, 6.0f, .50f, .55f, 0, 0, 0, .30f } };                  // the single hair
static int hairRow(int t) { return t == T_HAIR ? T_STIPPLER + 1 : t; }
static const HairKind& hairKind(int t) { return HAIR_[hairRow(t)]; }

// How the whole head is bent out of shape. lean: weight on one side (-1..1 across the hairs); bow: how far the outer hairs
// trail behind the middle, in radii along the brush's y; gather: how much drag pulls the head together (0..1)
// tilt: which way and how far the handle leans over
// tap: above 0 the head is put straight down and lifted off again, and this number tells one tap from the next. The tufts of a splayed
// or loosely cut head then land each by itself, a little out of line, and some not at all.
struct Pose { float lean = 0, bow = 0, gather = 0; v2 tilt = { 0, 0 }; float tap = 0; };

struct Hairs {
    struct H { v2 u, cu; float thr, r1, r2; v2 T, r; bool on; };
    Pose pose; float lift(const H& q) const { return tool == T_HAIR ? 0.0f : clampv(q.thr - pose.lean * q.u.x * .46f + fabsf(pose.lean) * .14f + (pose.tap > 0 ? apart(tool) * .55f * chance(q.cu, 3) : 0.0f), 0.0f, .96f); }
    // How far the tufts of a head stand apart when it is tapped, and a number from 0 to 1 for each tuft and tap
    static float apart(int t) { return t == T_FAN ? 1.0f : t == T_STIPPLER ? .8f : t == T_HAKE ? .5f : 0.0f; }
    float chance(v2 c, int k) const { const float x = sinf(c.x * 127.1f + c.y * 311.7f + pose.tap * 74.7f + k * 19.19f) * 4375.85f; return x - floorf(x); }
    // the fine grid has room for more and thinner hairs
    static float more() { return g_Z > 3.5f ? 2.6f : g_Z > 1.2f ? 1.6f : 1.0f; }
    static const int MAXN = 3072, USUAL = 1664; int asked = 0; float stiff = .5f; std::vector<H> h; int tool = -1; float R = 0, len_ = 0, wid = 1; v2 lag = {}, at = {}; float P = 0, ang = 0, walked = 0; int touching = 0; unsigned rs = 1;
    float rnd() { rs = rs * 1664525u + 1013904223u; return ((rs >> 8) & 0xffff) / 65536.0f; }
    static bool has(int t) { return t <= T_STIPPLER || t == T_HAIR; } float made = 0; // the grid these hairs were made for
    // How many hairs a brush of this kind and size has when nobody asks for another number
    static int natural(int t, float r) { if (t == T_HAIR) return 1; const HairKind& K = hairKind(t); return tmin((int)(clampv(TOOL[t].aspect < 1 ? K.per * r : K.per * r * r, K.lo, K.hi) * more()), USUAL); }
    // Half the thickness of a hair in units, for n hairs. More hairs than usual have to be finer to fit; fewer are hardly any
    // thicker, so they leave gaps.
    static float usualWid(int t, float r, int n) { const float asp = TOOL[t].aspect, area = asp < 1 ? 4 * r * r * asp : 3.14f * r * r, u = (float)natural(t, r), few = u / n; return clampv(.42f * sqrtf(area / u) * (few > 1 ? powf(few, .15f) : sqrtf(few)) + .25f / g_Z, .5f / g_Z, 3.0f); }
    // the thinnest the grid can show, and the thickest of which n still fit in the ferrule
    static float leastWid() { return tmax(.125f, .5f / g_Z); }
    static float mostWid(int t, float r, int n) { const int u = natural(t, r); return tmax(leastWid() * 1.2f, tmin(tmin(5.0f, r * .3f), 5 * usualWid(t, r, u) * u / n)); }
    // want: number of hairs, 0 for the usual one. st: stiffness from 0 to 1, below 0 for the usual one. mm: thickness of a hair, 0 for the usual one.
    float thick = 0;
    void make(int t, float r, int want = 0, float st = -1, float mm = 0) {
        stiff = st < 0 ? TOOL[t].stiff : st; if (t == tool && fabsf(r - R) < .01f && made == g_Z && asked == want && thick == mm) return; made = g_Z; asked = want; thick = mm; tool = t; R = r; rs = 4242 + t * 77; const HairKind& K = hairKind(t); if (t == T_HAIR) { h.assign(1, H()); h[0].r1 = h[0].r2 = .5f; len_ = K.length * R; wid = clampv(mm * 2.5f, leastWid(), 3.0f); return; } const float asp = TOOL[t].aspect; bool flat = asp < 1; const int usual = natural(t, R), n = want ? clampv(want, 4, (int)MAXN) : usual; h.assign(n, H()); len_ = tmin(K.length * R, 230.0f);
        int nc = tmax(5, t == T_FAN ? 13 : (int)(n / (11 * more()))); std::vector<v2> c(nc); std::vector<float> ct(nc); auto spot = [&]() { if (flat) { v2 q = { rnd() * 2 - 1, rnd() * 2 - 1 }; if (t == T_FILBERT) q.y *= sqrtf(tmax(0.0f, 1 - q.x * q.x * .8f)); q.y *= asp; return q; } float a = rnd() * 6.2832f, m = sqrtf(rnd()); return v2{ cosf(a) * m, sinf(a) * m }; };
        for (int i = 0; i < nc; i++) { c[i] = spot(); if (t == T_FAN) c[i].x = (i + .5f + (rnd() - .5f) * .7f) / nc * 2 - 1; ct[i] = rnd(); }
        for (auto& q : h) {
            q.u = spot(); int b = 0; float bd = 1e9f; for (int i = 0; i < nc; i++) { v2 e = q.u - c[i]; if (flat) e.y *= .5f; float d = e.x * e.x + e.y * e.y; if (d < bd) { bd = d; b = i; } } q.cu = c[b]; q.r1 = rnd(); q.r2 = rnd(); float m = flat ? fabsf(q.u.x) : len(q.u);
            q.thr = K.rag * (.75f * ct[b] + .45f * q.r1) + K.dome * (flat ? m * m * m : powf(m, 1.6f)); if (t == T_FLAT || t == T_HAKE) q.thr += .10f * powf(m, 10.0f); if (t == T_ANGLED) q.thr += .60f * powf(tmax(0.0f, .5f + .5f * q.u.x), .8f) - .12f; if (rnd() < .025f && K.dome < .2f) { q.u = q.u * 1.12f; q.cu = q.u; q.thr *= .4f; }
        }
        wid = mm > 0 ? clampv(mm * 2.5f, leastWid(), mostWid(t, R, n)) : usualWid(t, R, n);
    }
    float ca = 1, sa = 0; void aim(float a) { ang = a; ca = cosf(a); sa = sinf(a); }
    static float wave(float x) { x *= .15915f; x -= floorf(x); return x < .5f ? 16 * x * (.5f - x) : -16 * (x - .5f) * (1 - x); }
    v2 rest(const H& q, float dry) const { const HairKind& K = hairKind(tool); float k = K.clump * (.15f + .85f * dry); const float ap = pose.tap > 0 ? apart(tool) : 0; if (ap > 0) k = tmax(k, ap * (.45f + .35f * chance(q.cu, 1))); v2 u = q.u + (q.cu - q.u) * k; if (ap > 0) { u.x += ap * .07f * (chance(q.cu, 4) - .5f); u.y += ap * .26f * (chance(q.cu, 2) - .5f); } float sp = (K.conv + K.splay * P * (1 + .2f * (TOOL[tool].stiff - stiff))) * R; if (tool == T_FAN) u.y += .1f - .3f * u.x * u.x;
        // the loaded side spreads, the light side closes up, and drag draws everything toward the middle
        u.x *= (1 - .34f * pose.gather) * (1 + .16f * pose.lean * (u.x > 0 ? 1 : -1)); u.y += pose.bow * (u.x * u.x - .3f); u = u * sp; v2 w = { ca * u.x - sa * u.y, sa * u.x + ca * u.y };
        // held low, the brush works with its side: the footprint stretches out along the lean
        float tl = len(pose.tilt); if (tl > .02f) { v2 d = pose.tilt * (1 / tl); w = w + d * ((w.x * d.x + w.y * d.y) * 1.1f * tl + R * .3f * tl * P); } return at + w; }
    // Moves the brush to c and lets the hairs follow. dry: 0 dripping, 1 empty. Returns how many hairs touch; out holds where.
    // placed: at and the tips (T) belong together. Not so between strokes, when the brush on screen is drawn around 0, 0.
    bool placed = false;
    int step(v2 c, float a, float press, float travel, bool land, float dry, HairSeg* out) {
        placed = true; at = c; aim(a); P = press; walked += travel; if (land) { lag = {}; for (auto& q : h) q.on = false; } v2 sum = {}; int n = 0; touching = 0;
        // A hair on its own trails by the same length however hard it is pressed. Would it spring straight while it is lifted, it would skip and leave a dot after the line.
        const bool one = tool == T_HAIR;
        for (auto& q : h) {
            v2 r = q.r = rest(q, dry); float th = lift(q), d = (P - th) / (1 - th); if (d <= 0) { q.T = r + (q.T - r) * .5f; q.on = false; continue; }
            float b = one ? R * (1.1f - .8f * stiff) : len_ * tmin(.8f, .72f * sqrtf(d) * (1.25f - stiff)) * (.82f + .36f * q.r2); if (!q.on) { v2 o = r - at; float l = len(o); q.T = r + lag * (.8f + .4f * q.r2) + (l > .1f ? o * (b * .12f / l) : v2{}); q.on = true;
                // tapped, the hairs of a flat head lie the way they point: down from the ferrule, fanned out to the sides
                if (pose.tap > 0 && TOOL[tool].aspect < 1) { const v2 f = { q.cu.x * .7f, 1 }; const float m = R * .08f / len(f); q.T = r + v2{ (ca * f.x - sa * f.y) * m, (sa * f.x + ca * f.y) * m }; } }
            v2 e = q.T - r; float l = len(e); if (l > b) q.T = r + e * (b / l); sum = sum + (q.T - r); touching++;
        }
        if (!touching) return 0; v2 mean = sum * (1.0f / touching); lag = land ? mean : lag + (mean - lag) * tmin(1.0f, .15f + travel * .12f); v2 org = { floorf(c.x * g_Z) / g_Z, floorf(c.y * g_Z) / g_Z }; const float fine = g_Z > 4.5f ? 256.0f : 64.0f; auto fx = [&](float x) { return (int16_t)clampv(x * fine, -32000.0f, 32000.0f); };
        for (auto& q : h) if (q.on) {
            v2 r = q.r, t = q.T - lag, e = r - q.T; float l = len(e), th = lift(q), d = (P - th) / (1 - th), laid = one ? tmax(.5f, wid) : tmin(1.2f, R * .2f) + len_ * d * .30f * (1.3f - stiff); if (l < .5f) { e = r - at; l = len(e) + 1e-3f; } e = e * (laid / l);
            // a hair is never quite straight, so its track wanders a little as it goes
            float w = .5f * wave(walked * .021f + q.r1 * 40) + .35f * wave(walked * .053f + q.r2 * 40); v2 s = { -e.y * w / laid, e.x * w / laid }, A = t + s - org - e * (.5f + (one ? .05f : .9f) * wave(walked * (1.1f + q.r1)) / laid), B = A + e; float body = clampv(.50f + .85f * d + .22f * (q.r1 - .5f), .25f, 1.0f);
            out[n++] = { fx(A.x), fx(A.y), fx(B.x), fx(B.y), body, wid * (.75f + .5f * q.r2) };
        }
        return n;
    }
};
