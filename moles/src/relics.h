#pragma once
// Skulls, tombs and statues of theme 1. They are modeled as solids (distance functions), lit once with shadows and
// blocked-off light when the first map is made, and kept as small pictures of brightness. Cracks, stains and the final
// shades are added when one is put into the world, so no two look the same.
struct Relief { int w = 0, h = 0; float cx = 0, cy = 0, size = 1; std::vector<float> v; std::vector<u32> n; float at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? -1 : v[y * w + x]; } };   // below 0: nothing there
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

static thread_local float t_tone = 1;   // a shape can set this for the point it was asked about: below 1 darker, above 1 it glows
// scale: pixels per unit; cx, cy: where the origin lies. x right, y down, z toward the viewer
template <class F> static Relief bake(int w, int h, float cx, float cy, float scale, float yaw, float pitch, float roll, int ss, F f) {
    Relief o; o.w = w; o.h = h; o.cx = cx; o.cy = cy; o.size = scale; o.v.assign(w * h, -1.f); o.n.assign(w * h, 0); float a = cosf(yaw), b = sinf(yaw), c = cosf(pitch), d = sinf(pitch), e = cosf(roll), g = sinf(roll);
    auto sdf = [&](V3 p) { V3 q = { p.x * e + p.y * g, -p.x * g + p.y * e, p.z }; q = { q.x, q.y * c + q.z * d, -q.y * d + q.z * c }; return f(V3{ q.x * a - q.z * b, q.y, q.x * b + q.z * a }); };
    const V3 L = { -.56f, -.66f, .50f };
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float sum = 0, sx = 0, sy = 0, sa = 0; int hit = 0; for (int s = 0; s < ss * ss; s++) {
            V3 p = { (x + (s % ss + .5f) / ss - cx) / scale, (y + (s / ss + .5f) / ss - cy) / scale, 2.6f }; bool on = false; for (int k = 0; k < 60 && p.z > -2.6f; k++) { float t = sdf(p); if (t < .008f) { on = true; break; } p.z -= tmax(t * .8f, .006f); } if (!on) continue; hit++; t_tone = 1; sdf(p); float tone = t_tone; if (tone > 1) { sum += 1; continue; }
            const float E = .02f; float n1 = sdf(p + V3{ E, -E, -E }), n2 = sdf(p + V3{ -E, -E, E }), n3 = sdf(p + V3{ -E, E, -E }), n4 = sdf(p + V3{ E, E, E }); V3 n = { n1 - n2 - n3 + n4, -n1 - n2 + n3 + n4, -n1 + n2 - n3 + n4 }; n = n * (1 / tmax(len3(n), 1e-5f));
            float ao = 1, sh = 1; for (int k = 1; k <= 4; k++) { float t = k * k * .035f; ao -= tmax(0.f, t - sdf(p + n * t)) * 1.5f / k; } ao = sat(ao); sx += n.x; sy += n.y; sa += ao; for (float t = .07f; t < 1.7f && sh > .02f;) { float q = sdf(p + n * .02f + L * t); sh = tmin(sh, sat(9 * q / t)); t += tclamp(q, .04f, .25f); }
            float lit = .13f * ao + .13f * ao * tmax(0.f, n.z) + 1.05f * tmax(0.f, dot3(n, L)) * sh * (.35f + .65f * ao) + .08f * ao * tmax(0.f, n.x); sum += (lit < .5f ? lit : .5f + (lit - .5f) * .62f) * tone;
        }
        if (hit * 2 >= ss * ss) { o.v[y * w + x] = sum / hit; o.n[y * w + x] = packN(sx / hit, sy / hit, sa / hit); }
    }
    return o;
}

// a human skull about 1 unit in radius. jaw: 0 shut, above: how far it hangs open, below 0: gone. id: which teeth and holes
// bold: how much larger the sockets and teeth are; small skulls need it to have a face at all
static float skullShape(V3 p, float jaw, int id, float bold = 1) {
    // Measured off a real one, 1 unit is about 87 mm: the eyes are halfway between crown and chin, the forehead is much
    // narrower than the back of the head, and the sides are flat. Any rounder and it looks like a toy.
    p.x += (vnoise(p.y * 1.3f + 20, id * 3.7f + 5, 9) - .5f) * .09f;                                                            // nobody is symmetrical
    V3 a = { fabsf(p.x), p.y, p.z }; float d = sdEgg(p, { 0, -.36f, -.36f }, { .84f, .70f, .74f }); d = melt(d, sdEgg(p, { 0, -.36f, .20f }, { .62f, .66f, .68f }), .20f); d = melt(d, sdEgg(p, { 0, -.10f, -.78f }, { .52f, .46f, .36f }), .20f);
    d = -melt(-d, .735f - a.x - tmax(0.f, -.45f - p.y) * -.35f, .16f);                                                           // flat sides that lean in toward the crown
    d = melt(d, sdEgg(p, { 0, .22f, -.26f }, { .54f, .34f, .66f }), .12f); d = melt(d, sdBar(a, { .60f, .34f, -.26f }, { .54f, .60f, -.18f }, .15f, .08f), .08f);   // its base, and the knobs behind the ears
    d = carve(d, sdEgg(a, { .90f, .06f, .44f }, { .32f, .50f, .34f }), .10f);                                                    // temples
    d = melt(d, sdEgg(p, { 0, .20f, .46f }, { .50f, .46f, .44f }), .10f); d = melt(d, sdEgg(p, { 0, .52f, .56f }, { .38f, .34f, .38f }), .10f);   // the face
    d = melt(d, sdBar(a, { .07f, -.13f, .88f }, { .34f, -.24f, .84f }, .085f, .075f), .08f); d = melt(d, sdBar(a, { .34f, -.24f, .84f }, { .63f, -.09f, .62f }, .075f, .065f), .07f);   // brow
    d = melt(d, sdBar(a, { .63f, -.09f, .62f }, { .61f, .26f, .60f }, .065f, .085f), .05f); d = melt(d, sdBar(a, { .16f, .24f, .84f }, { .58f, .30f, .66f }, .065f, .10f), .07f);     // the rim of the eye
    d = melt(d, sdBar(a, { .36f, .46f, .74f }, { .60f, .34f, .58f }, .10f, .13f), .08f); d = tmin(d, tmin(sdBar(a, { .62f, .34f, .54f }, { .78f, .30f, .20f }, .095f, .055f), sdBar(a, { .78f, .30f, .20f }, { .68f, .24f, -.16f }, .055f, .075f)));   // cheekbones, free of the head
    d = melt(d, sdBar(p, { 0, -.08f, .86f }, { 0, .17f, 1.01f }, .085f, .055f), .07f);                                           // the bridge of the nose
    { V3 o = { a.x, a.y - (a.x - .35f) * .26f, a.z }; float b = (bold - 1) * .16f; d = carve(d, sdBox(o, { .355f, .03f, .92f }, { .205f + b, .175f + b, .50f }, .125f), .035f); d = tmin(d, sdEgg(a, { .44f, .02f, .36f }, { .23f, .24f, .17f })); }   // the wall behind the eye; square sockets that hang down on the outside
    d = carve(d, tmin(sdEgg(p, { 0, .27f, 1.02f }, { .075f * bold, .15f, .34f }), sdEgg(a, { .065f, .40f, .98f }, { .085f * bold, .12f * bold, .34f })), .025f); if (bold < 1.2f) d = tmin(d, sdBar(p, { 0, .26f, .76f }, { 0, .46f, .80f }, .018f, .022f));   // a pear with a wall in it
    d = carve(d, sdEgg(a, { .33f, .50f, .90f }, { .10f, .13f, .13f }), .09f);                                                    // hollow above the teeth
    for (int i = 0; i < 4; i++) d = melt(d, sdBar(a, { .05f + i * .088f, .58f, .90f - i * i * .028f }, { .05f + i * .086f, .70f, .92f - i * i * .030f }, .045f, .045f), .05f);          // roots
    if (bold < 1.2f && p.y < 0) { float z1 = p.z - .02f + (vnoise(p.x * 7 + 30, p.y * 7 + 30, 12) - .5f) * .16f, z2 = p.y + .34f + p.z * .5f + (vnoise(p.z * 8 + 30, p.x * 7 + 30, 13) - .5f) * .18f; float seam = tmin(fabsf(z1), p.z < -.02f ? fabsf(z2) : 9.f); if (seam < .025f) d += .022f; }   // the seams of the plates
    if (id % 3 == 1 && bold < 1.2f) { float rag = vnoise(p.x * 6 + id, p.y * 6, 3) * .16f; d = carve(d, sdEgg(p, { id & 1 ? .42f : -.42f, -.70f, .52f }, { .30f, .24f, .5f }) + rag - .06f, .02f); }   // bashed in
    auto teeth = [&](V3 q, float y0, float y1, int seed) { float t = atan2f(q.x, q.z - .40f), c = floorf(t / .235f) + .5f; if (fabsf(c) > 5) return 9.f; int n = (int)floorf(c) + 9; u32 h = hash2(n * 7 + id * 31, seed); if (h % 5 == 0) return 9.f; float g = c * .235f, l = (h >> 5 & 7) * .012f, r = .39f; V3 m = { sinf(g) * r, 0, .40f + cosf(g) * r * 1.05f }; return sdBar(q, { m.x, y0 - (seed ? l : 0), m.z }, { m.x * .98f, y1 + (seed ? 0 : l), m.z * .99f }, .052f, .036f); };
    d = melt(d, teeth(p, .72f, .85f, 0), .02f); if (jaw < 0) return d;
    float ca = cosf(jaw), sa = sinf(jaw); V3 q = { p.x, p.y - .30f, p.z + .02f }; q = { q.x, q.y * ca - q.z * sa, q.y * sa + q.z * ca }; q.y += .30f; q.z -= .02f; V3 b = { fabsf(q.x), q.y, q.z };
    float m = melt(sdBar(b, { 0, 1.24f, .82f }, { .28f, 1.21f, .66f }, .085f, .085f), sdBar(b, { .28f, 1.21f, .66f }, { .57f, .95f, .08f }, .085f, .095f), .05f);              // its lower edge
    m = melt(m, melt(sdBar(b, { 0, 1.09f, .82f }, { .31f, 1.06f, .62f }, .07f, .07f), sdBar(b, { .31f, 1.06f, .62f }, { .55f, .82f, .20f }, .07f, .08f), .05f), .12f);              // and where the teeth stand
    m = melt(m, sdBar(b, { .57f, .93f, .08f }, { .63f, .30f, -.02f }, .10f, .065f), .07f); m = melt(m, sdBar(b, { .56f, .84f, .20f }, { .58f, .38f, .26f }, .09f, .04f), .09f);     // the two horns at the back
    m = melt(m, sdBar(b, { 0, 1.27f, .88f }, { .13f, 1.29f, .84f }, .07f, .065f), .06f);                                                                                           // chin
    return tmin(d, melt(m, teeth(q, 1.02f, .88f, 1), .02f));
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

// ---- the dead in the soil, after the pictures goochie sent ----
// a skull whose jaw has dropped much too far. gape: how far; glint: there is still something in the eyes
static float screamShape(V3 p, int id, float gape, bool glint) {
    float d = skullShape(p, -1, id, 1.2f); V3 a = { fabsf(p.x), p.y, p.z }; float b = 1.2f + gape;
    float m = melt(sdBar(a, { .62f, .34f, 0 }, { .52f, .85f + gape * .5f, .15f }, .06f, .075f), sdBar(a, { .52f, .85f + gape * .5f, .15f }, { .30f, b, .50f }, .075f, .085f), .06f); m = melt(m, sdBar(a, { .30f, b, .50f }, { 0, b + .07f, .62f }, .085f, .10f), .06f);
    for (int i = 0; i < 4; i++) { float x = .05f + i * .088f; if (hash2(id * 9 + i + (p.x < 0 ? 4 : 0), 5) % 4) m = tmin(m, sdBar(a, { x, b - .04f, .62f - i * i * .018f }, { x, b - .22f, .64f - i * i * .018f }, .046f, .026f)); }
    for (int i = 0; i < 3; i++) m = tmin(m, sdBar(a, { .40f + i * .08f, .60f - i * .08f, .56f - i * .2f }, { .34f + i * .08f, .95f + gape * (.85f - i * .22f), .48f - i * .13f }, .032f, .016f));   // what still holds it
    float hole = sdEgg(p, { 0, .90f + gape * .5f, .08f }, { .50f, .46f + gape * .55f, .20f }), o = tmin(d, m); if (hole < o) { t_tone = .05f; o = hole; }
    if (glint) { float e = len3(a - V3{ .35f, .05f, .60f }) - .075f; if (e < o) { t_tone = 2; o = e; } }
    return o;
}
static float finger(V3 p, V3 k, V3 t, float lift, float r) {   // from the knuckle to the tip, bent toward the viewer
    V3 a = k + (t - k) * .42f, b = k + (t - k) * .76f; a.z += lift; b.z += lift * .8f;
    float d = tmin(sdBar(p, k, a, r * 1.05f, r * .75f), tmin(sdBar(p, a, b, r * .95f, r * .7f), sdBar(p, b, t, r * .85f, r * .28f))); return tmin(d, tmin(len3(p - k), tmin(len3(p - a), len3(p - b) + r * .1f)) - r * 1.3f);
}
static float gauntArm(V3 p, V3 elbow, V3 wrist, V3 palm, V3 across, const V3* tip, float lift, float r) {   // skin on bone. tip[4] is the thumb
    float d = melt(sdBar(p, elbow - across * .5f, wrist - across * .35f, r * 1.7f, r * 1.05f), sdBar(p, elbow + across * .6f, wrist + across * .4f, r * 1.5f, r * 1.1f), r * 1.2f); d = melt(d, sdEgg(p, wrist, { r * 2.1f, r * 1.8f, r * 1.6f }), r);
    for (int i = 0; i < 4; i++) { V3 k = palm + across * (i - 1.5f); d = melt(d, sdBar(p, wrist + across * ((i - 1.5f) * .4f), k, r * .85f, r * .8f), r * .7f); d = tmin(d, finger(p, k, tip[i], lift, r)); }
    return tmin(d, finger(p, wrist + (palm - wrist) * .25f - across * (tip[4].x < wrist.x ? 1.1f : -1.1f) * (across.x < 0 ? -1.f : 1.f), tip[4], lift * .6f, r));
}
static float gripShape(V3 p, int id) {   // it tears at its own face
    if (id & 1) p.x = -p.x; float d = screamShape(p, id, .35f + (id % 3) * .30f, id % 3 != 1), t = t_tone; float in = (id >> 1) * .06f;
    const V3 L[5] = { { -1.12f, -.74f, .22f }, { -.90f, -.72f + in, .56f }, { -.68f, -.40f, .80f }, { -.52f, .02f, .84f }, { -.52f, .74f, .86f } }, R[5] = { { .56f, -.62f + in, .90f }, { .78f, -.92f, .62f }, { 1.0f, -.92f, .32f }, { 1.2f, -.70f, .10f }, { .56f, .62f, .84f } };
    float h = tmin(gauntArm(p, { -1.65f, 3.2f, .1f }, { -1.42f, 1.55f, .52f }, { -1.17f, .72f, .74f }, { .150f, .05f, .03f }, L, .15f, .078f), gauntArm(p, { 1.45f, 3.2f, .2f }, { 1.36f, 1.25f, .48f }, { 1.18f, .40f, .70f }, { .150f, -.05f, -.05f }, R, .15f, .078f));
    if (h < d) t_tone = 1; else { t_tone = t; if (t == 1 && h < .11f) t_tone = .30f; } return tmin(d, h);   // a dark line where the fingers dig in
}
static float reachShape(V3 p, int id) {   // an arm that wants out
    float s = id & 1 ? -1.f : 1.f, c = (id >> 1) * .22f; p.x *= s; const V3 T[5] = { { -.60f, -.85f + c, .30f + c }, { -.20f, -1.22f + c, .36f + c }, { .30f, -1.28f + c * .6f, .30f }, { .74f, -.95f, .30f + c }, { -.85f, .10f, .62f } };
    return gauntArm(p, { .10f, 2.7f, -.3f }, { .02f, .72f, 0 }, { .06f, -.08f, .12f }, { .20f, .02f, 0 }, T, .20f + c * .5f, .10f);
}
static float huskShape(V3 p, int id) {   // starved, curled up, hands over the head
    V3 q = p - V3{ -1.0f, -1.02f, .28f }; const float s = .56f, r = id & 1 ? .75f : .45f, c = cosf(r), n = sinf(r); q = { q.x * c + q.y * n, -q.x * n + q.y * c, q.z }; q = { q.x * .75f + q.z * .66f, q.y, -q.x * .66f + q.z * .75f }; float d = skullShape(q * (1 / s), .35f, id + 3, 1.2f) * s;
    V3 a = { -.38f, -.70f, 0 }, b = { .60f, -.18f, 0 }; float t = dot3(p - a, b - a) / dot3(b - a, b - a), rib = t > -.1f && t < 1.05f ? sinf((t + p.x * .1f - p.y * .22f) * 24) : 1; float body = sdBar(p, a, b, .47f, .38f) + (rib < 0 ? .055f * -rib : 0); body = melt(body, sdBar(p, b, { .98f, .72f, 0 }, .24f, .34f), .16f);
    for (int i = 0; i < 12; i++) { float u = i / 11.f, v = 1 - u; V3 k = { v * v * -.80f + 2 * u * v * .95f + u * u * 1.36f, v * v * -.98f + 2 * u * v * -1.35f + u * u * .85f, .12f }; body = melt(body, len3(p - k) - .085f, .05f); }   // the spine
    float leg = tmin(sdBar(p, { 1.02f, .78f, .30f }, { -.58f, .42f, .46f }, .22f, .12f), sdBar(p, { -.58f, .42f, .46f }, { .50f, 1.46f, .40f }, .13f, .07f)); leg = tmin(leg, tmin(len3(p - V3{ -.58f, .42f, .48f }) - .165f, sdBar(p, { .50f, 1.46f, .40f }, { .02f, 1.62f, .52f }, .09f, .045f)));
    leg = tmin(leg, tmin(sdBar(p, { 1.0f, .85f, -.2f }, { -.34f, .72f, .02f }, .2f, .12f), sdBar(p, { -.34f, .72f, .02f }, { .78f, 1.56f, 0 }, .12f, .07f)));
    float arm = tmin(sdBar(p, { -.18f, -.66f, .42f }, { -.66f, .12f, .78f }, .13f, .08f), sdBar(p, { -.66f, .12f, .78f }, { -1.10f, -.86f, .86f }, .085f, .055f)); arm = tmin(arm, len3(p - V3{ -.66f, .12f, .78f }) - .115f);
    for (int i = 0; i < 4; i++) arm = tmin(arm, finger(p, { -1.22f + i * .09f, -1.02f, .88f }, { -1.52f + i * .22f, -1.56f - (i == 1 || i == 2) * .10f, .56f }, .10f, .050f));
    return tmin(tmin(d, body), tmin(leg, arm));
}

static const int SKULLS = 14, BIGS = 6, SCREAMS = 5, GRIPS = 4, REACHES = 4, HUSKS = 2, DEADS = SCREAMS + GRIPS + REACHES + HUSKS; static Relief g_skull[SKULLS], g_big[BIGS], g_tomb[TOMBS * 2], g_dead[DEADS];
static void sharpen(Relief& r, float k) { Relief o = r; for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) if (o.at(x, y) >= 0) { float m = 0, n = 0; for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { float q = o.at(x + a, y + b); if (q >= 0) { m += q; n++; } } r.v[y * o.w + x] = sat(o.at(x, y) + (o.at(x, y) - m / n) * k); } }
static void makeRelics() {
    static bool made = false; if (made) return; made = true;
    par(DEADS + SKULLS + BIGS + TOMBS * 2, [&](int i) {
        if (i < DEADS) {
            if (g_headless) return;   // they only lie in the soil, where a server draws nothing
            Relief& o = g_dead[i]; uint32_t s = hash2(i, 777) | 1; xrand(s); int k = i; float side = i & 1 ? 1.f : -1.f;
            if (k < SCREAMS) { float r = 10.5f + k * .9f, g = .5f + k * 7 % 5 * .32f; o = bake((int)(r * 2.6f), (int)(r * (3.1f + g)), r * 1.3f, r * 1.35f, r, side * frange(s, .1f, .5f), frange(s, -.1f, .12f), side * frange(s, .04f, .22f), 2, [&](V3 p) { return screamShape(p, k, g, k == 3); }); }
            else if ((k -= SCREAMS) < GRIPS) { float r = 18.f + k * 1.6f; o = bake((int)(r * 3.8f), (int)(r * 4.5f), r * 1.9f, r * 1.4f, r, side * frange(s, .05f, .25f), frange(s, -.05f, .1f), side * frange(s, .05f, .2f), 1, [&](V3 p) { return gripShape(p, k); }); }
            else if ((k -= GRIPS) < REACHES) { float r = 13.f + k; o = bake((int)(r * 2.6f), (int)(r * 4.2f), r * 1.3f, r * 1.6f, r, side * .3f, 0, 0, 2, [&](V3 p) { return reachShape(p, k); }); }
            else { k -= REACHES; float r = 20.f + k * 3; o = bake((int)(r * 3.7f), (int)(r * 3.8f), r * 1.95f, r * 1.9f, r, side * .15f, .1f, side * .2f, 1, [&](V3 p) { return huskShape(p, k); }); }
            sharpen(o, .6f); return;
        }
        i -= DEADS;
        uint32_t s = hash2(i, 4242) | 1; for (int k = 0; k < 4; k++) xrand(s); static const float YAW[6] = { .55f, -.60f, .30f, -.38f, .72f, -.2f }, JAW[6] = { .42f, -1, 0, .55f, -1, .2f };
        if (i < SKULLS) { float r = i ? 8.5f + i * .42f : 7.f, j = i % 3 == 0 ? .30f : i % 3 == 1 ? -1.f : .06f; int w = (int)(r * 3.7f); g_skull[i] = bake(w, w, w * .5f, w * .42f, r, YAW[i % 6] * frange(s, .8f, 1.3f), frange(s, -.15f, .15f), i ? frange(s, -.45f, .45f) : 0, 3, [&](V3 p) { return skullShape(p, j, i, 1.2f); });
            sharpen(g_skull[i], .7f); return; }   // this small, every pixel is a feature
        i -= SKULLS; if (i < BIGS) { float r = 25.f + i * 1.9f; int w = (int)(r * 3.4f), h = (int)(r * 3.6f); g_big[i] = bake(w, h, w * .5f, h * .38f, r, YAW[i], frange(s, -.05f, .22f), (i & 1 ? 1 : -1) * frange(s, .06f, .30f), 1, [&](V3 p) { return skullShape(p, JAW[i] * (JAW[i] > 0 ? .75f : 1), i + 1, 1.05f) + (vnoise(p.x * 11 + 40, p.y * 11 + p.z * 9 + 40, 5) - .5f) * .035f; }); return; }
        i -= BIGS; int kind = i / 2; float up = kind == T_REAPER ? 7.2f : kind == T_HAND ? 5.4f : 6.3f; g_tomb[i] = bake(70, 100, 35, up * 11.4f, 11.4f, kind == T_HAND ? (i & 1 ? .5f : -.3f) : i & 1 ? -.52f : .24f, .10f, frange(s, .03f, .13f) * (i & 1 ? 1 : -1), 1, [&](V3 p) { return tombShape(p, kind, i); });
    });
}
static inline float rough(int x, int y);
// brightness to a shade 0..top: stains, hairline cracks and grit first, then a noisy dither
static int relicShade(float v, int X, int Y, int top, float crack, bool small = false) {
    if (small) { float l = fabsf(vnoise(X / 10.f, Y / 10.f, 63) * 2 - 1); if (l < crack && v > .3f) v *= .45f; return tclamp((int)floorf(v * (.86f + (vnoise(X / 6.f, Y / 8.f, 61) - .5f) * .6f) * (top + .8f) + rough(X, Y) * .8f), 0, top); }   // more dirt than this would eat its face
    float st = vnoise(X / 9.f, Y / 14.f, 61) - .5f, w = vnoise(X / 11.f + 7, Y / 11.f, 62), l = fabsf(vnoise(X / 13.f + w * 2, Y / 13.f + w * 2, 63) * 2 - 1); u32 h = hash2(X + 3, Y + 77); v = v * (1 + st * .75f) + st * .10f; if (l < crack) v *= .25f; else if (l < crack * 2.2f) v *= 1.15f; if ((h & 15) == 0) v -= .13f; else if ((h & 31) == 7) v += .10f;
    v += (vnoise(X / 2.3f, Y / 2.1f, 64) - .5f) * .16f * sat(v * 3);   // pitted
    return tclamp((int)floorf(v * (top + .8f) + rough(X, Y) * 1.1f - .1f), 0, top);
}
// It is kept in shadow, because the light comes from the sky behind it (moonlight.h).
// x, y: where its origin goes. It stands on the ground, which covers the rest; close to the ground it is dirty
static void standRelic(const Relief& r, int x, int y, int top, float crack) {
    Canvas a(r.w + 2, r.h + 2); int x0 = x - (int)r.cx, y0 = y - (int)r.cy;
    for (int j = 0; j < r.h; j++) for (int i = 0; i < r.w; i++) { float v = r.at(i, j); if (v < 0) continue; int X = x0 + i, Y = y0 + j, up = g_surf[onMap(X)] - Y; v *= .64f; if (up < 13) v *= .58f + .032f * tmax(up, 0); a.face(i + 1, j + 1, r.n[j * r.w + i]); a.set(i + 1, j + 1, TK(relicShade(v, X, Y, top, crack, r.size < 18 && &r < g_skull + SKULLS && &r >= g_skull)), L_PLANT); }
    a.outline(L_PLANT, TK(0)); a.stamp(x0 - 1, y0 - 1, true);
}
