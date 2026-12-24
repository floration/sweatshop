#pragma once
// Skulls, tombs and statues of theme 1. They are modeled as solids (distance functions), lit once with shadows and
// blocked-off light when the first map is made, and kept as small pictures of brightness. Cracks, stains and the final
// shades are added when one is put into the world, so no two look the same.
struct Relief { int w = 0, h = 0; float cx = 0, cy = 0, size = 1; std::vector<float> v; float at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? -1 : v[y * w + x]; } };   // below 0: nothing there
struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return { x, y, z }; }
static inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float len3(V3 a) { return sqrtf(dot3(a, a)); }
static inline float sdEgg(V3 p, V3 c, V3 r) { p = p - c; V3 a = { p.x / r.x, p.y / r.y, p.z / r.z }, b = { a.x / r.x, a.y / r.y, a.z / r.z }; float k = len3(a); return k * (k - 1) / tmax(len3(b), 1e-4f); }
static inline float sdBar(V3 p, V3 a, V3 b, float r0, float r1) { V3 q = p - a, d = b - a; float t = sat(dot3(q, d) / dot3(d, d)); return len3(q - d * t) - lerpf(r0, r1, t); }
static inline float sdBox(V3 p, V3 c, V3 b, float r) { p = p - c; V3 q = { fabsf(p.x) - b.x + r, fabsf(p.y) - b.y + r, fabsf(p.z) - b.z + r }; return len3({ tmax(q.x, 0.f), tmax(q.y, 0.f), tmax(q.z, 0.f) }) + tmin(tmax(q.x, tmax(q.y, q.z)), 0.f) - r; }
static inline float melt(float a, float b, float k) { float h = tmax(k - fabsf(a - b), 0.f) / k; return tmin(a, b) - h * h * k * .25f; }   // union with a soft seam
static inline float carve(float a, float b, float k) { return -melt(-a, b, k); }                                                    // a without b

// scale: pixels per unit; cx, cy: where the origin lies. x right, y down, z toward the viewer
template <class F> static Relief bake(int w, int h, float cx, float cy, float scale, float yaw, float pitch, float roll, int ss, F f) {
    Relief o; o.w = w; o.h = h; o.cx = cx; o.cy = cy; o.size = scale; o.v.assign(w * h, -1.f); float a = cosf(yaw), b = sinf(yaw), c = cosf(pitch), d = sinf(pitch), e = cosf(roll), g = sinf(roll);
    auto sdf = [&](V3 p) { V3 q = { p.x * e + p.y * g, -p.x * g + p.y * e, p.z }; q = { q.x, q.y * c + q.z * d, -q.y * d + q.z * c }; return f(V3{ q.x * a - q.z * b, q.y, q.x * b + q.z * a }); };
    const V3 L = { -.56f, -.66f, .50f };
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float sum = 0; int hit = 0; for (int s = 0; s < ss * ss; s++) {
            V3 p = { (x + (s % ss + .5f) / ss - cx) / scale, (y + (s / ss + .5f) / ss - cy) / scale, 2.6f }; bool on = false; for (int k = 0; k < 60 && p.z > -2.6f; k++) { float t = sdf(p); if (t < .008f) { on = true; break; } p.z -= tmax(t * .8f, .006f); } if (!on) continue; hit++;
            const float E = .02f; float n1 = sdf(p + V3{ E, -E, -E }), n2 = sdf(p + V3{ -E, -E, E }), n3 = sdf(p + V3{ -E, E, -E }), n4 = sdf(p + V3{ E, E, E }); V3 n = { n1 - n2 - n3 + n4, -n1 - n2 + n3 + n4, -n1 + n2 - n3 + n4 }; n = n * (1 / tmax(len3(n), 1e-5f));
            float ao = 1, sh = 1; for (int k = 1; k <= 4; k++) { float t = k * k * .035f; ao -= tmax(0.f, t - sdf(p + n * t)) * 1.5f / k; } ao = sat(ao); for (float t = .07f; t < 1.7f && sh > .02f;) { float q = sdf(p + n * .02f + L * t); sh = tmin(sh, sat(9 * q / t)); t += tclamp(q, .04f, .25f); }
            float lit = .13f * ao + .13f * ao * tmax(0.f, n.z) + 1.05f * tmax(0.f, dot3(n, L)) * sh * (.35f + .65f * ao) + .08f * ao * tmax(0.f, n.x); sum += lit < .5f ? lit : .5f + (lit - .5f) * .62f;
        }
        if (hit * 2 >= ss * ss) o.v[y * w + x] = sum / hit;
    }
    return o;
}

// a human skull about 1 unit in radius. jaw: 0 shut, above: how far it hangs open, below 0: gone. id: which teeth and holes
// bold: how much larger the sockets and teeth are; small skulls need it to have a face at all
static float skullShape(V3 p, float jaw, int id, float bold = 1) {
    V3 a = { fabsf(p.x), p.y, p.z }; float d = sdEgg(p, { 0, -.30f, -.22f }, { .86f, .80f, 1.06f }); d = melt(d, sdEgg(p, { 0, .06f, .34f }, { .60f, .56f, .52f }), .22f); d = melt(d, sdEgg(p, { 0, .20f, -.30f }, { .64f, .44f, .74f }), .15f);
    d = carve(d, sdEgg(a, { 1.02f, .16f, .42f }, { .34f, .46f, .46f }), .16f);                                                   // temples
    d = melt(d, sdBar(a, { .10f, .03f, .90f }, { .60f, -.07f, .62f }, .105f, .10f), .10f);                                       // an angry brow
    d = melt(d, sdBar(a, { .30f, .50f, .78f }, { .68f, .37f, .48f }, .12f, .11f), .10f); d = melt(d, sdBar(a, { .68f, .37f, .48f }, { .68f, .26f, -.28f }, .08f, .10f), .07f);   // cheekbones
    d = melt(d, sdEgg(p, { 0, .62f, .58f }, { .34f, .30f, .36f }), .14f); d = melt(d, sdBar(p, { 0, .08f, .88f }, { 0, .30f, 1.02f }, .075f, .05f), .07f);
    d = carve(d, sdEgg(a, { .33f + (bold - 1) * .06f, .19f, .92f }, { .235f * bold, .215f * bold, .46f * bold }), .05f); d = carve(d, sdEgg(a, { .07f, .47f, 1.02f }, { .085f * bold, .165f * bold, .34f }), .03f); d = carve(d, sdEgg(a, { .42f, .66f, .74f }, { .10f, .13f, .16f }), .08f);
    if (id % 3 == 1) { float rag = vnoise(p.x * 6 + id, p.y * 6, 3) * .16f; d = carve(d, sdEgg(p, { id & 1 ? .42f : -.42f, -.70f, .52f }, { .30f, .24f, .5f }) + rag - .06f, .02f); }   // bashed in
    auto teeth = [&](V3 q, float y0, float y1, int seed) { float t = atan2f(q.x, q.z - .40f), c = floorf(t / .235f) + .5f; if (fabsf(c) > 5) return 9.f; int n = (int)floorf(c) + 9; u32 h = hash2(n * 7 + id * 31, seed); if (h % 5 == 0) return 9.f; float g = c * .235f, l = (h >> 5 & 7) * .012f, r = .39f; V3 m = { sinf(g) * r, 0, .40f + cosf(g) * r * 1.05f }; return sdBar(q, { m.x, y0 - (seed ? l : 0), m.z }, { m.x * .98f, y1 + (seed ? 0 : l), m.z * .99f }, .052f, .036f); };
    d = melt(d, teeth(p, .80f, .96f, 0), .02f); if (jaw < 0) return d;
    float ca = cosf(jaw), sa = sinf(jaw); V3 q = { p.x, p.y - .42f, p.z + .05f }; q = { q.x, q.y * ca - q.z * sa, q.y * sa + q.z * ca }; q.y += .42f; q.z -= .05f; V3 b = { fabsf(q.x), q.y, q.z };
    float m = melt(sdBar(b, { 0, 1.30f, .74f }, { .34f, 1.24f, .56f }, .125f, .115f), sdBar(b, { .34f, 1.24f, .56f }, { .60f, 1.00f, .06f }, .115f, .10f), .06f); m = melt(m, sdBar(b, { .60f, 1.00f, .06f }, { .64f, .42f, -.05f }, .115f, .075f), .06f); m = melt(m, sdEgg(q, { 0, 1.35f, .80f }, { .19f, .13f, .12f }), .06f);
    return tmin(d, melt(m, teeth(q, 1.16f, 1.02f, 1), .02f));
}

enum { T_ROUND, T_GOTHIC, T_CELTIC, T_LATIN, T_REAPER, T_HAND, TOMBS };
// one unit is ten pixels, the ground is at y = 0 and up is negative
static float tombShape(V3 p, int kind, int id) {
    float wear = (vnoise(p.x * 3.1f + p.z * 2 + 50 + id * 9, p.y * 3.1f + 50, 7) - .5f) * .16f + (vnoise(p.x * 9 + 90, p.y * 9 + p.z * 7 + 90, 8) - .5f) * .07f, d = 9;
    if (kind == T_ROUND || kind == T_GOTHIC) {
        float r = 1.25f, h = kind == T_ROUND ? 4.4f : 4.9f, y = p.y, s = kind == T_ROUND ? h - r : h - r * 1.7f, edge = y < -s ? kind == T_ROUND ? sqrtf(p.x * p.x + (y + s) * (y + s)) - r : tmax(sqrtf((p.x + r) * (p.x + r) + (y + s) * (y + s)), sqrtf((p.x - r) * (p.x - r) + (y + s) * (y + s))) - 2 * r : fabsf(p.x) - r;
        float t = .40f; if (edge < -.24f && y < -.75f) t -= .13f;                                                                   // a sunken panel
        float yy = y + (kind == T_ROUND ? 3.15f : 3.0f), ax = fabsf(p.x);
        if (id & 1) { bool cross = (ax < .12f && yy > -.62f && yy < .75f) || (ax < .46f && yy > -.28f && yy < -.04f); if (cross) t += .15f; }
        else { float k = tmin(sdEgg({ p.x, yy, 0 }, { 0, -.08f, 0 }, { .48f, .44f, .4f }), sdBox({ p.x, yy, 0 }, { 0, .38f, 0 }, { .26f, .22f, .3f }, .05f)); if (k < 0) t += .20f; if (sdEgg({ ax, yy, 0 }, { .20f, .02f, 0 }, { .14f, .15f, .2f }) < 0 || (yy > .36f && fabsf(sinf(p.x * 13)) > .8f && ax < .3f)) t -= .24f; }   // a death's head
        float row = (y + 1.95f) / .36f; if (row > 0 && row < 3 && row - floorf(row) < .5f && ax < .78f && hash2((int)floorf(p.x * 8) + 40, (int)row + id * 5) % 5) t -= .12f;   // a name nobody can read
        d = tmax(edge, fabsf(p.z) - t) + .05f; d = tmax(d, y - 1); float bite = p.x * (id & 2 ? .72f : -.66f) - y * .74f - (kind == T_ROUND ? 3.35f : 3.55f) + wear * 3; d = tmax(d, bite);   // the corner that broke off
        float split = p.x * .8f + (y + 2.3f) * .55f + (vnoise(y * 2.2f + 30, p.x * 2 + 30, id) - .5f) * .9f; d = tmax(d, .055f - fabsf(split)); d = tmin(d, sdBox(p, { 0, .9f, 0 }, { 1.62f, 1.32f, .72f }, .08f));
    } else if (kind == T_CELTIC || kind == T_LATIN) {
        float top = kind == T_CELTIC ? 5.9f : 5.0f, ay = kind == T_CELTIC ? -4.45f : -3.55f, w = .36f + (p.y + top) * .035f, x = p.x, ring = 9;
        float shaft = sdBox({ x, p.y, p.z }, { 0, -top / 2 + .5f, 0 }, { w, top / 2 + .5f, .30f }, .07f); bool snapped = kind == T_LATIN; float l0 = snapped ? 1.0f : 1.42f, l1 = 1.42f; float arm = sdBox({ x, p.y, p.z }, { (l1 - l0) / 2, ay, 0 }, { (l0 + l1) / 2, .34f, .28f }, .07f); if (snapped) arm = tmax(arm, -x - l0 - (vnoise(p.y * 5 + 9, p.z * 5 + 9, 4) - .5f) * .7f);
        if (kind == T_CELTIC) { float q = sqrtf(x * x + (p.y - ay) * (p.y - ay)); ring = tmax(fabsf(q - 1.02f) - .15f, fabsf(p.z) - .20f); if (fabsf(p.z) > .2f && q < .30f) shaft = tmin(shaft, sdEgg({ x, p.y, p.z }, { 0, ay, .30f }, { .30f, .30f, .16f })); float knot = sinf(p.y * 6.5f), kx = fabsf(fabsf(x) - fabsf(knot) * .17f); if (kx < .05f && p.y > ay + .5f && p.y < -1.1f && p.z > 0) shaft += .09f; }
        d = tmin(tmin(shaft, arm), ring); d = tmin(d, sdBox(p, { 0, -.45f, 0 }, { .80f, .42f, .58f }, .07f)); d = tmin(d, sdBox(p, { 0, 1.f, 0 }, { 1.20f, 1.23f, .85f }, .07f));
    } else if (kind == T_REAPER) {   // a hooded figure that prays with its head down. There is no face
        float an = atan2f(p.x, p.z), k = sat(-p.y / 4.2f), fold = (sinf(an * 9 + sinf(p.y * 1.3f) * 1.2f) * .085f + sinf(an * 4 + p.y * .8f) * .05f) * (1 - k * .6f); d = sdBar(p, { 0, -.3f, 0 }, { 0, -4.9f, -.05f }, 1.22f, .50f) + fold; V3 g = p; p.y += .6f;   // from here on: the upper body
        d = melt(d, sdBar({ fabsf(p.x), p.y, p.z }, { .10f, -4.15f, 0 }, { .74f, -3.62f, .02f }, .36f, .34f), .3f); d = melt(d, sdBar({ fabsf(p.x), p.y, p.z }, { .84f, -3.70f, .05f }, { .70f, -2.75f, .75f }, .36f, .30f) + fold * .5f, .12f); d = melt(d, sdBar({ fabsf(p.x), p.y, p.z }, { .70f, -2.75f, .75f }, { .10f, -3.10f, 1.18f }, .32f, .24f) + fold * .5f, .10f);
        d = melt(d, sdEgg(p, { 0, -5.05f, .16f }, { .64f, .78f, .72f }), .16f); d = melt(d, sdBar(p, { 0, -5.70f, .05f }, { 0, -5.95f, -.30f }, .24f, .08f), .2f); d = carve(d, sdEgg(p, { 0, -4.86f, .86f }, { .36f, .52f, .62f }), .05f);
        for (int i = 0; i < 4; i++) d = tmin(d, sdBar({ fabsf(p.x), p.y, p.z }, { .09f, -3.12f + i * .09f, 1.25f + i * .03f }, { .05f, -3.72f + i * .11f, 1.42f + i * .05f }, .065f, .04f)); d = tmin(d, sdBox(g, { 0, 1.f, 0 }, { 1.45f, 1.37f, 1.25f }, .08f)); wear *= .6f;
    } else {   // a dead arm that came up through the earth
        V3 wr = { .12f, -1.7f, 0 }; d = tmin(sdBar(p, { -.44f, 1.8f, 0 }, wr + V3{ -.17f, 0, 0 }, .17f, .15f), sdBar(p, { .26f, 1.8f, -.1f }, wr + V3{ .20f, .05f, 0 }, .15f, .17f)); d = melt(d, sdEgg(p, wr + V3{ 0, -.24f, 0 }, { .40f, .24f, .22f }), .10f);
        static const float A[5] = { -1.15f, -.50f, -.12f, .24f, .62f }, LN[5] = { 1.05f, 1.36f, 1.50f, 1.38f, 1.12f };
        for (int i = 0; i < 5; i++) { float a = A[i], c = sinf(a), s = -cosf(a), l = LN[i]; V3 a0 = wr + V3{ (i - 2) * .17f, -.32f, 0 }, a1 = a0 + V3{ c * l * .80f, s * l * .80f, .05f }, a2 = a1 + V3{ c * l * .55f, s * l * .52f, .16f }, a3 = a2 + V3{ c * l * .22f + .24f, s * l * .20f, .20f }, a4 = a3 + V3{ .24f, .22f, .10f };
            d = tmin(d, tmin(sdBar(p, a0, a1, .13f, .09f), tmin(sdBar(p, a1, a2, .12f, .085f), tmin(sdBar(p, a2, a3, .11f, .08f), sdBar(p, a3, a4, .10f, .03f))))); d = tmin(d, tmin(len3(p - a1) - .165f, tmin(len3(p - a2) - .15f, len3(p - a3) - .13f))); }
        wear *= .25f;
    }
    return (d + wear * .55f) * .8f;
}

static const int SKULLS = 14, BIGS = 6; static Relief g_skull[SKULLS], g_big[BIGS], g_tomb[TOMBS * 2];
static void makeRelics() {
    static bool made = false; if (made) return; made = true;
    par(SKULLS + BIGS + TOMBS * 2, [&](int i) {
        uint32_t s = hash2(i, 4242) | 1; for (int k = 0; k < 4; k++) xrand(s); static const float YAW[6] = { .55f, -.60f, .30f, -.38f, .72f, -.2f }, JAW[6] = { .42f, -1, 0, .55f, -1, .2f };
        if (i < SKULLS) { float r = 6.5f + i * .45f, j = i % 3 == 0 ? .45f : i % 3 == 1 ? -1.f : .12f; int w = (int)(r * 3.7f); g_skull[i] = bake(w, w, w * .5f, w * .42f, r, YAW[i % 6] * frange(s, .5f, 1.f), frange(s, -.2f, .15f), i ? frange(s, -.8f, .8f) : 0, 2, [&](V3 p) { return skullShape(p, j, i, 1.42f - i * .012f); }); return; }
        i -= SKULLS; if (i < BIGS) { float r = 25.f + i * 1.9f; int w = (int)(r * 3.4f), h = (int)(r * 3.6f); g_big[i] = bake(w, h, w * .5f, h * .38f, r, YAW[i], frange(s, -.05f, .22f), (i & 1 ? 1 : -1) * frange(s, .06f, .30f), 1, [&](V3 p) { return skullShape(p, JAW[i], i + 1, 1.12f) + (vnoise(p.x * 11 + 40, p.y * 11 + p.z * 9 + 40, 5) - .5f) * .035f; }); return; }
        i -= BIGS; int kind = i / 2; float up = kind == T_REAPER ? 7.2f : kind == T_HAND ? 5.4f : 6.3f; g_tomb[i] = bake(70, 100, 35, up * 11.4f, 11.4f, kind == T_HAND ? (i & 1 ? .5f : -.3f) : i & 1 ? -.52f : .24f, .10f, frange(s, .03f, .13f) * (i & 1 ? 1 : -1), 1, [&](V3 p) { return tombShape(p, kind, i); });
    });
}
static inline float rough(int x, int y);
// brightness to a shade 0..top: stains, hairline cracks and grit first, then a noisy dither
static int relicShade(float v, int X, int Y, int top, float crack) {
    float st = vnoise(X / 9.f, Y / 14.f, 61) - .5f, w = vnoise(X / 11.f + 7, Y / 11.f, 62), l = fabsf(vnoise(X / 13.f + w * 2, Y / 13.f + w * 2, 63) * 2 - 1); u32 h = hash2(X + 3, Y + 77); v = v * (1 + st * .75f) + st * .10f; if (l < crack) v *= .25f; else if (l < crack * 2.2f) v *= 1.15f; if ((h & 15) == 0) v -= .13f; else if ((h & 31) == 7) v += .10f;
    v += (vnoise(X / 2.3f, Y / 2.1f, 64) - .5f) * .16f * sat(v * 3);   // pitted
    return tclamp((int)floorf(v * (top + .8f) + rough(X, Y) * 1.1f - .1f), 0, top);
}
// x, y: where its origin goes. It stands on the ground, which covers the rest; close to the ground it is dirty
static void standRelic(const Relief& r, int x, int y, int top, float crack) {
    Canvas a(r.w + 2, r.h + 2); int x0 = x - (int)r.cx, y0 = y - (int)r.cy;
    for (int j = 0; j < r.h; j++) for (int i = 0; i < r.w; i++) { float v = r.at(i, j); if (v < 0) continue; int X = x0 + i, Y = y0 + j, up = g_surf[tclamp(X, 0, WW - 1)] - Y; if (up < 13) v *= .58f + .032f * tmax(up, 0); a.set(i + 1, j + 1, TK(relicShade(v, X, Y, top, crack)), L_PLANT); }
    a.outline(L_PLANT, TK(0)); a.stamp(x0 - 1, y0 - 1, true);
}
