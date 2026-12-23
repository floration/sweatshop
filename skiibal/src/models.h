// models.h - people, monsters and guns: everyone who comes after you, whoever rides the lift, your own legs and skis, and what's
// in your hands. All of it is bent tubes (limb, loft in engine.h) in the textures of what it's made of, lit as K_BODY.
// Included by draw.h, after the terrain (sunAt reads the shadows on the snow).
#pragma once

// how much sun gets to a spot on the slope, so people (and your gun) go dark in the shade of the trees like the snow does
static float sunAt(float x, float z) {
    float gx = x / GC, gz = z / GC; int ix = (int)floorf(gx), iz = (int)floorf(gz); float fx = gx - ix, fz = gz - iz;
    float a = terr(ix, iz).vis, b = terr(ix + 1, iz).vis, c = terr(ix, iz + 1).vis, d = terr(ix + 1, iz + 1).vis; return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fz);
}

// ---------------------------------------------------------------- building blocks
// a body's own space: x to its right, y up, z ahead, in metres for a man 1.85 tall
struct Rn { float x, y, z, rx, ry; };
struct Rig {
    vec3 o, R, U, F; float sc; int seg;
    vec3 P(float x, float y, float z) const { return o + (R * x + U * y + F * z) * sc; }
    void limb(std::initializer_list<Rn> r, vec3 side, vec3 col, int layer, float ts = 1.6f, float sq = 1, int sg = 0) const {
        Knot k[16]; int n = 0; for (auto& q : r) if (n < 16) k[n++] = { P(q.x, q.y, q.z), q.rx * sc, q.ry * sc }; ::limb(k, n, side, col, layer, ts / sc, sg ? sg : seg, sq); }
    void box(float x, float y, float z, float hx, float hy, float hz, vec3 col, int layer = L_FLAT, float ts = 3) const { obox(P(x, y, z), R * (hx * sc), U * (hy * sc), F * (hz * sc), col, layer, ts / sc); }
};
static void ball(vec3 c, float r, vec3 col, int layer, float ts, int seg) {
    Knot k[7]; for (int i = 0; i < 7; i++) { float a = PI * i / 6 - PI / 2; k[i] = { c + V(0, sinf(a) * r, 0), cosf(a) * r + 1e-4f, cosf(a) * r + 1e-4f }; } limb(k, 7, V(1, 0, 0), col, layer, ts, seg); }
static void spike(vec3 a, vec3 b, float r, vec3 side, vec3 col, int layer, int seg = 5) { Knot k[3] = { { a, r, r }, { mix(a, b, 0.55f), r * 0.60f, r * 0.60f }, { b, r * 0.06f, r * 0.06f } }; limb(k, 3, side, col, layer, 4, seg); }
// where an elbow goes, for a shoulder, a hand, two bones and a rough idea which way it points
static vec3 elbowAt(vec3 s, vec3 h, float l1, float l2, vec3 hint) {
    vec3 d = h - s; float L = clampf(len(d), 0.05f, (l1 + l2) * 0.998f); vec3 z = norm(d); float a = (l1 * l1 - l2 * l2 + L * L) / (2 * L); vec3 q = hint - z * dot(hint, z);
    return s + z * a + norm(q + V(0, 1e-4f, 0)) * sqrtf(tmax(0.0f, l1 * l1 - a * a));
}
static vec3 dark(vec3 c, float k) { return c * k; }

// ---------------------------------------------------------------- the parts of a skier. c: how far he's crouching
static void ski(const Rig& g, float x, vec3 top, vec3 stripe, vec3 tip, bool fine) {   // waisted, with a turned-up tip
    g.limb({ { x, 0.042f, -0.80f, 0.030f, 0.010f }, { x, 0.034f, -0.74f, 0.052f, 0.012f }, { x, 0.034f, -0.10f, 0.042f, 0.015f }, { x, 0.034f, 0.62f, 0.053f, 0.012f }, { x, 0.040f, 0.80f, 0.056f, 0.010f } }, g.R, top, L_PAINT, 2, 0.35f, 4);
    g.limb({ { x, 0.040f, 0.79f, 0.0565f, 0.0105f }, { x, 0.062f, 0.92f, 0.050f, 0.009f }, { x, 0.105f, 1.02f, 0.034f, 0.008f }, { x, 0.140f, 1.065f, 0.010f, 0.006f } }, g.R, tip, L_PAINT, 2, 0.35f, 4);
    if (!fine) return;
    g.limb({ { x, 0.043f, 0.22f, 0.018f, 0.010f }, { x, 0.042f, 0.76f, 0.026f, 0.009f } }, g.R, stripe, L_PAINT, 2, 0.35f, 4); g.limb({ { x, 0.043f, -0.70f, 0.024f, 0.009f }, { x, 0.044f, -0.22f, 0.016f, 0.010f } }, g.R, stripe, L_PAINT, 2, 0.35f, 4);
    g.box(x, 0.062f, 0.20f, 0.034f, 0.020f, 0.040f, V(0.16f, 0.16f, 0.18f)); g.box(x, 0.068f, -0.15f, 0.032f, 0.028f, 0.045f, V(0.16f, 0.16f, 0.18f));   // bindings
}
static void boot(const Rig& g, float x, vec3 shell, vec3 trim, bool fine) {
    g.limb({ { x, 0.085f, -0.125f, 0.030f, 0.026f }, { x, 0.090f, -0.105f, 0.052f, 0.040f }, { x, 0.100f, 0.0f, 0.058f, 0.052f }, { x, 0.086f, 0.10f, 0.056f, 0.038f }, { x, 0.078f, 0.175f, 0.044f, 0.028f }, { x, 0.074f, 0.195f, 0.018f, 0.012f } }, g.R, shell, L_GRIP, 2.5f, 0.75f);
    g.limb({ { x, 0.09f, -0.02f, 0.060f, 0.074f }, { x, 0.20f, -0.015f, 0.062f, 0.070f }, { x, 0.325f, 0.020f, 0.070f, 0.078f } }, g.R, shell, L_GRIP, 2.5f, 0.85f);
    if (fine) for (int i = 0; i < 3; i++) g.box(x, i ? 0.13f + i * 0.065f : 0.128f, i ? 0.058f + i * 0.007f : 0.085f, 0.040f, 0.010f, 0.014f, i & 1 ? trim : V(0.60f, 0.61f, 0.64f), L_METAL);   // buckles
}
static void legs(const Rig& g, float c, vec3 col) {
    for (int s = -1; s <= 1; s += 2) g.limb({ { 0.085f * s, 0.95f - c, -0.045f, 0.085f, 0.10f }, { 0.100f * s, 0.87f - c, -0.045f, 0.108f, 0.122f }, { 0.125f * s, 0.70f - c * 0.8f, 0.050f, 0.102f, 0.108f }, { 0.145f * s, 0.53f - c * 0.55f, 0.115f, 0.080f, 0.088f },
        { 0.143f * s, 0.42f - c * 0.30f, 0.060f, 0.086f, 0.092f }, { 0.140f * s, 0.27f, 0.005f, 0.096f, 0.104f }, { 0.140f * s, 0.235f, 0.0f, 0.084f, 0.092f } }, g.R, col, L_CLOTH, 1.8f);
}
static void torso(const Rig& g, float c, vec3 col, vec3 yoke, int layer, bool fine) {
    g.limb({ { 0, 0.805f - c, -0.02f, 0.02f, 0.02f }, { 0, 0.80f - c, -0.02f, 0.176f, 0.132f }, { 0, 0.83f - c, -0.02f, 0.188f, 0.142f }, { 0, 0.94f - c, 0.0f, 0.182f, 0.134f }, { 0, 1.09f - c, 0.030f, 0.206f, 0.146f }, { 0, 1.24f - c, 0.050f, 0.226f, 0.150f },
        { 0, 1.35f - c, 0.055f, 0.200f, 0.128f }, { 0, 1.42f - c, 0.058f, 0.130f, 0.106f }, { 0, 1.46f - c, 0.062f, 0.096f, 0.096f }, { 0, 1.53f - c, 0.070f, 0.098f, 0.100f } }, g.R, col, layer, layer == L_PUFF ? 2.2f : 1.7f);
    g.limb({ { 0, 1.255f - c, 0.050f, 0.230f, 0.154f }, { 0, 1.35f - c, 0.055f, 0.206f, 0.134f }, { 0, 1.42f - c, 0.058f, 0.136f, 0.112f }, { 0, 1.462f - c, 0.062f, 0.102f, 0.102f } }, g.R, yoke, L_CLOTH, 1.7f);   // a panel in another colour over the shoulders
    if (!fine) return;
    g.limb({ { 0, 0.82f - c, 0.122f, 0.008f, 0.005f }, { 0, 0.94f - c, 0.136f, 0.008f, 0.005f }, { 0, 1.09f - c, 0.178f, 0.008f, 0.005f }, { 0, 1.24f - c, 0.206f, 0.008f, 0.005f }, { 0, 1.35f - c, 0.191f, 0.008f, 0.005f }, { 0, 1.42f - c, 0.172f, 0.008f, 0.005f } }, g.R, V(0.10f, 0.10f, 0.12f), L_METAL, 4, 1, 4);   // zip
    for (int s = -1; s <= 1; s += 2) g.limb({ { 0.055f * s, 0.945f - c, 0.130f, 0.004f, 0.004f }, { 0.135f * s, 0.985f - c, 0.112f, 0.004f, 0.004f } }, g.U, V(0.10f, 0.10f, 0.12f), L_FLAT, 4, 1, 4);   // pockets
}
// goggles: a wrap-round lens in a frame. out: pushed off the face (over a helmet)
static void goggles(const Rig& g, float y, vec3 lens, float out, float hy) {
    const float w = 1 + out * 5, z = out;
    g.limb({ { -0.107f * w, y, 0.085f, hy * 0.8f, 0.012f }, { -0.082f * w, y, 0.158f + z, hy + 0.009f, 0.014f }, { 0, y, 0.196f + z, hy + 0.010f, 0.014f }, { 0.082f * w, y, 0.158f + z, hy + 0.009f, 0.014f }, { 0.107f * w, y, 0.085f, hy * 0.8f, 0.012f } }, g.U, V(0.09f, 0.09f, 0.10f), L_GRIP, 3, 0.8f);
    g.limb({ { -0.094f * w, y, 0.135f + z, hy * 0.5f, 0.012f }, { -0.074f * w, y, 0.172f + z, hy, 0.014f }, { 0, y, 0.205f + z, hy, 0.014f }, { 0.074f * w, y, 0.172f + z, hy, 0.014f }, { 0.094f * w, y, 0.135f + z, hy * 0.5f, 0.012f } }, g.U, lens, L_FLAT, 1, 0.8f);
}
enum { HAT_BEANIE, HAT_HELMET, HAT_FULL, HAT_HOOD, HAT_NONE };
static void head(const Rig& g, float c, int hat, vec3 hc, vec3 wrap, vec3 skin, vec3 lens, bool fine) {
    const float z = 0.075f; auto Y = [&](float y) { return y - c; };
    if (hat == HAT_FULL) {   // a full-face race helmet: nothing of him shows but the visor
        g.limb({ { 0, Y(1.475f), z + 0.012f, 0.070f, 0.082f }, { 0, Y(1.500f), z + 0.014f, 0.108f, 0.128f }, { 0, Y(1.58f), z + 0.012f, 0.126f, 0.152f }, { 0, Y(1.68f), z, 0.134f, 0.154f }, { 0, Y(1.77f), z - 0.004f, 0.118f, 0.138f }, { 0, Y(1.835f), z - 0.008f, 0.070f, 0.086f }, { 0, Y(1.855f), z - 0.010f, 0.008f, 0.010f } }, g.R, hc, L_PAINT, 1.6f);
        goggles(g, Y(1.665f), lens, 0.030f, 0.034f);
        if (fine) { g.box(0, Y(1.545f), z + 0.160f, 0.040f, 0.010f, 0.008f, V(0.07f, 0.07f, 0.08f), L_GRIP); g.limb({ { 0, Y(1.70f), z + 0.156f, 0.012f, 0.004f }, { 0, Y(1.80f), z + 0.106f, 0.012f, 0.006f }, { 0, Y(1.862f), z - 0.01f, 0.012f, 0.006f }, { 0, Y(1.78f), z - 0.140f, 0.012f, 0.006f } }, g.R, V(0.92f, 0.92f, 0.92f), L_PAINT, 3, 1, 4); }
        return;
    }
    g.limb({ { 0, Y(1.48f), z - 0.005f, 0.055f, 0.060f }, { 0, Y(1.535f), z, 0.080f, 0.090f }, { 0, Y(1.60f), z, 0.096f, 0.113f }, { 0, Y(1.67f), z, 0.100f, 0.116f }, { 0, Y(1.74f), z, 0.088f, 0.102f }, { 0, Y(1.78f), z, 0.030f, 0.030f } }, g.R, skin, L_GRIP, 1.2f);
    g.limb({ { 0, Y(1.47f), z - 0.008f, 0.092f, 0.098f }, { 0, Y(1.51f), z, 0.096f, 0.106f }, { 0, Y(1.555f), z + 0.002f, 0.096f, 0.116f }, { 0, Y(1.600f), z + 0.002f, 0.101f, 0.121f }, { 0, Y(1.606f), z, 0.094f, 0.110f } }, g.R, wrap, L_CLOTH, 2.6f);   // a neck warmer pulled up over his chin
    if (fine) g.limb({ { 0, Y(1.642f), z + 0.108f, 0.010f, 0.010f }, { 0, Y(1.612f), z + 0.136f, 0.017f, 0.014f }, { 0, Y(1.600f), z + 0.112f, 0.014f, 0.010f } }, g.R, cmul(skin, V(1.02f, 0.88f, 0.85f)), L_GRIP, 1.2f, 1, 6);   // cold nose
    g.limb({ { 0, Y(1.640f), z, 0.103f, 0.119f }, { 0, Y(1.645f), z, 0.107f, 0.123f }, { 0, Y(1.685f), z, 0.108f, 0.124f } }, g.R, V(0.10f, 0.10f, 0.12f), L_CLOTH, 3);   // the strap
    if (hat == HAT_BEANIE) {
        g.limb({ { 0, Y(1.690f), z, 0.104f, 0.119f }, { 0, Y(1.688f), z - 0.002f, 0.117f, 0.132f }, { 0, Y(1.715f), z - 0.004f, 0.122f, 0.137f }, { 0, Y(1.742f), z - 0.006f, 0.118f, 0.133f } }, g.R, dark(hc, 0.80f), L_CLOTH, 4);
        g.limb({ { 0, Y(1.738f), z - 0.006f, 0.112f, 0.127f }, { 0, Y(1.790f), z - 0.012f, 0.102f, 0.116f }, { 0, Y(1.835f), z - 0.020f, 0.068f, 0.078f }, { 0, Y(1.856f), z - 0.024f, 0.012f, 0.012f } }, g.R, hc, L_CLOTH, 3);
        ball(g.P(0, Y(1.880f), z - 0.026f), 0.043f * g.sc, V(0.93f, 0.93f, 0.92f), L_FUR, 3 / g.sc, tmin(g.seg, 7));
    } else if (hat == HAT_HELMET) {
        g.limb({ { 0, Y(1.698f), z, 0.106f, 0.120f }, { 0, Y(1.692f), z - 0.004f, 0.126f, 0.146f }, { 0, Y(1.745f), z - 0.006f, 0.129f, 0.149f }, { 0, Y(1.805f), z - 0.012f, 0.104f, 0.122f }, { 0, Y(1.848f), z - 0.018f, 0.056f, 0.066f }, { 0, Y(1.860f), z - 0.020f, 0.006f, 0.006f } }, g.R, hc, L_PAINT, 1.6f);
        for (int s = -1; s <= 1; s += 2) g.limb({ { 0.110f * s, Y(1.725f), z - 0.018f, 0.018f, 0.050f }, { 0.116f * s, Y(1.64f), z - 0.012f, 0.024f, 0.050f }, { 0.102f * s, Y(1.565f), z - 0.004f, 0.014f, 0.028f } }, g.R, V(0.13f, 0.13f, 0.15f), L_CLOTH, 3);   // ear pads
        if (fine) for (int s = -1; s <= 1; s++) g.limb({ { 0.045f * s, Y(1.805f) + (s ? 0 : 0.012f), z + 0.092f, 0.008f, 0.006f }, { 0.040f * s, Y(1.846f) + (s ? 0 : 0.012f), z + 0.030f, 0.008f, 0.006f } }, g.R, V(0.05f, 0.05f, 0.06f), L_GRIP, 3, 1, 4);   // vents
    } else if (hat == HAT_HOOD)   // up over everything, trimmed with fur
        g.limb({ { 0, Y(1.40f), z - 0.050f, 0.150f, 0.120f }, { 0, Y(1.50f), z - 0.055f, 0.142f, 0.122f }, { 0, Y(1.62f), z - 0.040f, 0.148f, 0.140f }, { 0, Y(1.74f), z - 0.022f, 0.138f, 0.144f }, { 0, Y(1.83f), z - 0.022f, 0.092f, 0.104f }, { 0, Y(1.862f), z - 0.030f, 0.012f, 0.014f } }, g.R, hc, L_FUR, 2.2f);
    goggles(g, Y(1.660f), lens, hat == HAT_HOOD ? 0.022f : 0.004f, 0.032f);
}
// an arm from the shoulder to wherever the hand is, with a glove on the end. Returns which way the forearm points
static vec3 arm(const Rig& g, float s, float c, vec3 hand, vec3 col, vec3 glove, int layer, float th = 1, vec3 hint = V(0, 0, 0)) {
    const float k = g.sc; vec3 sh = g.P(0.215f * s, 1.335f - c, 0.050f), in = g.P(0.13f * s, 1.335f - c, 0.052f); if (len(hint) < 0.1f) hint = g.R * (s * 0.8f) - g.U * 0.7f - g.F * 0.45f;
    vec3 el = elbowAt(sh, hand, 0.30f * k, 0.28f * k, hint), f = norm(hand - el); hand = el + f * tmin(len(hand - el), 0.32f * k);
    const Knot a[] = { { in, 0.070f * k * th, 0.075f * k * th }, { sh, 0.088f * k * th, 0.092f * k * th }, { mix(sh, el, 0.45f), 0.078f * k * th, 0.080f * k * th }, { el, 0.069f * k * th, 0.071f * k * th }, { mix(el, hand, 0.5f), 0.066f * k * th, 0.068f * k * th }, { hand - f * (0.055f * k), 0.056f * k * th, 0.058f * k * th }, { hand - f * (0.048f * k), 0.040f * k, 0.040f * k } };
    limb(a, 7, g.F, col, layer, (layer == L_PUFF ? 2.4f : 1.9f) / k, g.seg);
    const Knot m[] = { { hand - f * (0.085f * k), 0.050f * k, 0.050f * k }, { hand - f * (0.03f * k), 0.050f * k, 0.047f * k }, { hand + f * (0.02f * k), 0.052f * k, 0.044f * k }, { hand + f * (0.065f * k) - g.U * (0.008f * k), 0.046f * k, 0.040f * k }, { hand + f * (0.095f * k) - g.U * (0.024f * k), 0.020f * k, 0.018f * k } };
    limb(m, 5, g.R, glove, L_GRIP, 3 / k, g.seg); return f;
}
static void pole(const Rig& g, vec3 hand, vec3 tip, vec3 col) {
    vec3 d = norm(tip - hand); const float k = g.sc; beam(hand + d * (0.04f * k), tip, 0.008f * k, col, L_METAL); const Knot gr[] = { { hand - d * (0.085f * k), 0.012f * k, 0.012f * k }, { hand - d * (0.075f * k), 0.021f * k, 0.021f * k }, { hand + d * (0.07f * k), 0.015f * k, 0.015f * k } }; limb(gr, 3, g.R, V(0.10f, 0.10f, 0.11f), L_GRIP, 5, 5);
    const Knot bk[] = { { tip - d * (0.075f * k), 0.008f * k, 0.008f * k }, { tip - d * (0.070f * k), 0.045f * k, 0.045f * k }, { tip - d * (0.060f * k), 0.006f * k, 0.006f * k } }; limb(bk, 3, g.R, V(0.14f, 0.14f, 0.16f), L_GRIP, 4, 6);
}
// locks of fur hanging off a body in a ring
static void tufts(const Rig& g, float y, float z, float rx, float ry, float drop, int n, vec3 col, u32 seed) {
    for (int i = 0; i < n; i++) { float a = 2 * PI * (i + 0.4f * h01(i, (int)seed, 91)) / n, w = 2 * PI / n * 0.62f, l = drop * (0.7f + 0.6f * h01(i, (int)seed, 92)); vec3 out = g.R * cosf(a) + g.F * sinf(a);
        vec3 p0 = g.P(cosf(a - w) * rx, y, z + sinf(a - w) * ry), p1 = g.P(cosf(a + w) * rx, y, z + sinf(a + w) * ry), t = g.P(cosf(a) * (rx + 0.035f), y - l, z + sinf(a) * (ry + 0.035f));
        vec3 c = lightN(norm(out + g.U * 0.25f), col * (0.86f + 0.2f * h01(i, (int)seed, 93))); wv(p0, 0, 0, L_FUR, c); wv(p1, 0, 0.35f, L_FUR, c); wv(t, 0.45f, 0.17f, L_FUR, c * 0.95f); }
}
static void ringBand(const Rig& g, float y, float z, float rx, float ry, float h, vec3 col, int layer) { g.limb({ { 0, y - h, z, rx - 0.012f, ry - 0.012f }, { 0, y - h, z, rx, ry }, { 0, y + h, z, rx, ry }, { 0, y + h, z, rx - 0.012f, ry - 0.012f } }, g.R, col, layer, 2.5f); }

// ---------------------------------------------------------------- the bosses
static void drawYeti(const Rig& g, const Enemy& e, float c, bool fine) {
    const vec3 fur = e.jacket, hide = V(0.36f, 0.42f, 0.55f), horn = V(0.80f, 0.72f, 0.56f), claw = V(0.20f, 0.19f, 0.20f); const float k = g.sc;
    for (int s = -1; s <= 1; s += 2) {
        g.limb({ { 0.12f * s, 0.88f - c, -0.03f, 0.13f, 0.15f }, { 0.155f * s, 0.74f - c, -0.01f, 0.160f, 0.175f }, { 0.185f * s, 0.50f - c * 0.55f, 0.085f, 0.130f, 0.140f }, { 0.175f * s, 0.28f, 0.0f, 0.112f, 0.122f }, { 0.172f * s, 0.12f, 0.005f, 0.128f, 0.142f }, { 0.172f * s, 0.07f, 0.005f, 0.05f, 0.05f } }, g.R, e.pants, L_FUR, 1.8f);
        g.limb({ { 0.172f * s, 0.055f, -0.14f, 0.03f, 0.02f }, { 0.172f * s, 0.060f, -0.10f, 0.075f, 0.050f }, { 0.178f * s, 0.066f, 0.08f, 0.108f, 0.058f }, { 0.184f * s, 0.050f, 0.24f, 0.114f, 0.044f }, { 0.184f * s, 0.040f, 0.30f, 0.090f, 0.024f } }, g.R, hide, L_GRIP, 2);
        for (int i = -1; i <= 1; i++) spike(g.P(0.184f * s + i * 0.066f, 0.052f, 0.275f), g.P(0.188f * s + i * 0.074f, 0.018f, 0.375f), 0.021f * k, g.R, claw, L_FLAT);
        if (fine) tufts({ g.o + g.R * (0.172f * s * k), g.R, g.U, g.F, k, g.seg }, 0.19f, 0.0f, 0.118f, 0.130f, 0.12f, 9, e.pants, 7 + s);
    }
    g.limb({ { 0, 0.66f - c, -0.02f, 0.05f, 0.05f }, { 0, 0.71f - c, -0.03f, 0.225f, 0.190f }, { 0, 0.88f - c, -0.01f, 0.290f, 0.240f }, { 0, 1.08f - c, 0.030f, 0.325f, 0.258f }, { 0, 1.27f - c, 0.045f, 0.345f, 0.250f }, { 0, 1.42f - c, 0.030f, 0.285f, 0.215f }, { 0, 1.52f - c, 0.020f, 0.170f, 0.150f }, { 0, 1.56f - c, 0.02f, 0.03f, 0.03f } }, g.R, fur, L_FUR, 1.7f);
    g.limb({ { 0, 0.92f - c, 0.190f, 0.06f, 0.03f }, { 0, 1.02f - c, 0.232f, 0.130f, 0.060f }, { 0, 1.18f - c, 0.252f, 0.165f, 0.060f }, { 0, 1.30f - c, 0.235f, 0.130f, 0.050f }, { 0, 1.36f - c, 0.200f, 0.05f, 0.02f } }, g.R, hide * 1.1f, L_GRIP, 1.4f);   // bare chest
    if (fine) { tufts(g, 1.36f - c, 0.040f, 0.318f, 0.232f, 0.20f, 14, fur, 1); tufts(g, 1.10f - c, 0.028f, 0.326f, 0.258f, 0.19f, 15, fur * 0.95f, 2); tufts(g, 0.84f - c, -0.012f, 0.276f, 0.230f, 0.20f, 14, fur * 0.92f, 3); }
    // the head: sunk between his shoulders, heavy brow, short muzzle
    g.limb({ { 0, 1.44f - c, 0.09f, 0.09f, 0.09f }, { 0, 1.50f - c, 0.10f, 0.150f, 0.140f }, { 0, 1.62f - c, 0.105f, 0.165f, 0.156f }, { 0, 1.73f - c, 0.090f, 0.138f, 0.138f }, { 0, 1.80f - c, 0.075f, 0.070f, 0.075f }, { 0, 1.82f - c, 0.07f, 0.01f, 0.01f } }, g.R, fur, L_FUR, 2);
    g.limb({ { 0, 1.600f - c, 0.175f, 0.128f, 0.118f }, { 0, 1.595f - c, 0.235f, 0.112f, 0.106f }, { 0, 1.568f - c, 0.290f, 0.082f, 0.068f }, { 0, 1.560f - c, 0.318f, 0.050f, 0.040f }, { 0, 1.560f - c, 0.324f, 0.01f, 0.01f } }, g.R, hide, L_GRIP, 2);
    g.limb({ { -0.128f, 1.645f - c, 0.190f, 0.022f, 0.022f }, { -0.070f, 1.678f - c, 0.262f, 0.034f, 0.032f }, { 0, 1.664f - c, 0.280f, 0.030f, 0.030f }, { 0.070f, 1.678f - c, 0.262f, 0.034f, 0.032f }, { 0.128f, 1.645f - c, 0.190f, 0.022f, 0.022f } }, g.U, fur * 0.9f, L_FUR, 3);
    const float roar = e.windT > 0 || e.mode >= 1 ? 1.0f : 0.35f; g.limb({ { 0, 1.530f - c - 0.020f * roar, 0.262f, 0.050f, 0.012f + 0.024f * roar }, { 0, 1.528f - c - 0.020f * roar, 0.318f, 0.044f, 0.008f + 0.020f * roar }, { 0, 1.528f - c - 0.02f * roar, 0.324f, 0.01f, 0.01f } }, g.R, V(0.14f, 0.03f, 0.04f), L_GRIP, 2);
    for (int s = -1; s <= 1; s += 2) {
        g.box(s * 0.050f, 1.634f - c, 0.286f, 0.017f, 0.011f, 0.008f, V(0.95f, 0.16f, 0.06f)); g.box(s * 0.021f, 1.588f - c, 0.319f, 0.010f, 0.007f, 0.006f, V(0.08f, 0.07f, 0.09f), L_GRIP);
        spike(g.P(s * 0.036f, 1.546f - c, 0.320f), g.P(s * 0.038f, 1.496f - c, 0.326f), 0.011f * k, g.R, V(0.92f, 0.88f, 0.76f), L_FLAT); spike(g.P(s * 0.046f, 1.496f - c - 0.03f * roar, 0.308f), g.P(s * 0.050f, 1.548f - c - 0.02f * roar, 0.322f), 0.012f * k, g.R, V(0.92f, 0.88f, 0.76f), L_FLAT);   // fangs
        g.limb({ { 0.108f * s, 1.715f - c, 0.085f, 0.044f, 0.044f }, { 0.190f * s, 1.765f - c, 0.070f, 0.038f, 0.038f }, { 0.262f * s, 1.845f - c, 0.085f, 0.028f, 0.028f }, { 0.275f * s, 1.935f - c, 0.140f, 0.016f, 0.016f }, { 0.255f * s, 1.990f - c, 0.190f, 0.002f, 0.002f } }, g.U, horn, L_BARK, 2.5f, 1, 7);
    }
    // arms down past his knees, or a boulder of snow over his head
    vec3 hL = g.P(-0.50f, 0.60f - c, 0.30f), hR = g.P(0.50f, 0.60f - c, 0.30f);
    if (e.windT > 0) { float q = 1 - e.windT; hR = g.P(0.30f, 1.6f + 0.6f * q, 0.1f - 0.5f * q); hL = g.P(-0.30f, 1.6f + 0.6f * q, 0.1f - 0.5f * q); ball((hL + hR) * 0.5f + g.U * (0.1f * k), 0.30f * k, V(0.93f, 0.95f, 0.98f), L_POWDER, 0.6f, 10); }
    for (int s = 0; s < 2; s++) {
        const float sd = s ? 1.0f : -1.0f; vec3 sh = g.P(0.30f * sd, 1.33f - c, 0.03f), h = s ? hR : hL, el = elbowAt(sh, h, 0.44f * k, 0.44f * k, g.R * (sd * 0.9f) - g.F * 0.6f), f = norm(h - el);
        const Knot a[] = { { g.P(0.16f * sd, 1.34f - c, 0.03f), 0.12f * k, 0.13f * k }, { sh, 0.150f * k, 0.158f * k }, { mix(sh, el, 0.5f), 0.124f * k, 0.128f * k }, { el, 0.102f * k, 0.106f * k }, { mix(el, h, 0.45f), 0.120f * k, 0.122f * k }, { h - f * (0.05f * k), 0.090f * k, 0.090f * k }, { h, 0.04f * k, 0.04f * k } }; limb(a, 7, g.F, fur, L_FUR, 1.8f / k, g.seg);
        const Knot hd[] = { { h - f * (0.07f * k), 0.060f * k, 0.056f * k }, { h + f * (0.03f * k), 0.088f * k, 0.060f * k }, { h + f * (0.12f * k), 0.082f * k, 0.050f * k }, { h + f * (0.17f * k), 0.040f * k, 0.025f * k } }; limb(hd, 4, g.R, hide, L_GRIP, 2 / k, g.seg);
        for (int i = 0; i < 4; i++) { vec3 b = h + f * (0.13f * k) + g.R * ((i - 1.5f) * 0.044f * k); spike(b, b + f * (0.105f * k) + g.F * (0.03f * k), 0.018f * k, g.R, claw, L_FLAT); }
    }
    if (e.elite) { const vec3 gold = V(0.98f, 0.70f, 0.24f); for (int s = -3; s <= 3; s++) spike(g.P(s * 0.085f, 1.50f - c - 0.018f * s * s, -0.08f), g.P(s * 0.115f, 1.72f - c - 0.025f * s * s, -0.20f), 0.030f * k, g.R, gold, L_METAL, 7); ringBand(g, 0.82f - c, -0.015f, 0.290f, 0.242f, 0.035f, gold, L_METAL); }
}
static void cape(const Rig& g, float c, float t, vec3 col, vec3 lining) {
    vec3 p[6][5]; for (int j = 0; j < 6; j++) for (int i = 0; i < 5; i++) { float u = i / 2.0f - 1, v = j / 5.0f, wv_ = sinf(t * 7 - v * 5 + u * 2) * 0.06f * v + sinf(t * 4.3f + u * 3) * 0.04f * v; p[j][i] = g.P(u * (0.21f + 0.20f * v), 1.41f - c - 0.98f * v, -0.085f - 0.30f * v * v + 0.06f * u * u * (1 - v) + wv_); }
    for (int j = 0; j < 5; j++) for (int i = 0; i < 4; i++) { vec3 n = norm(cross(p[j][i + 1] - p[j][i], p[j + 1][i] - p[j][i])); if (dot(n, g.F) > 0) n = -n; vec3 cc = j == 4 ? lining : col; const int L = j == 4 ? L_FUR : L_CLOTH;
        auto mk = [&](int a, int b) { vec3 k = lightN(n, cc); return mkv(p[a][b], a * 0.35f, b * 0.35f, L, k, g_kind == K_BODY ? g_vis : 1, n, g_kind); }; quadv(mk(j, i), mk(j, i + 1), mk(j + 1, i + 1), mk(j + 1, i)); }
}

// ---------------------------------------------------------------- everyone who comes after you
static void drawEnemy(const Enemy& e0) {
    Enemy e = e0;
    if (e.burnT > 0) { float k = 0.25f + 0.75f * clampf(e.burnT / 1.15f, 0, 1); e.jacket = mix(V(0.06f, 0.05f, 0.04f), e.jacket, k); e.pants = mix(V(0.06f, 0.05f, 0.04f), e.pants, k); e.hat = mix(V(0.06f, 0.05f, 0.04f), e.hat, k); }
    if (e.flinch > 0) e.jacket = mix(e.jacket, V(0.8f, 0.05f, 0.05f), e.flinch * 0.5f);
    float sc = enScale(e.type), yaw = e.heading + (e.type == E_BOARD ? 1.15f : 0), l = e.lean;
    vec3 F = V(sinf(yaw), 0, cosf(yaw)), R0 = V(F.z, 0, -F.x), Y = V(0, 1, 0), U = Y * cosf(l) - R0 * sinf(l), R = R0 * cosf(l) + Y * sinf(l);
    const float dist = len(e.pos - g_deye); const bool fine = dist < 38 * sc; const Rig g = { e.pos, R, U, F, sc, dist < 22 * sc ? 10 : dist < 60 * sc ? 7 : 5 };
    float c = e.air ? 0.1f : 0.06f + 0.04f * sinf(e.anim * 3);
    if (e.type == E_RAMMER || isBoss(e.type)) c += e.mode == 2 ? 0.22f : e.mode == 1 ? 0.12f + 0.05f * sinf(e.anim * 30) : 0;   // tucked for the charge
    if (e.mode == 3) c += 0.3f + 0.06f * sinf(e.anim * 40);   // squatting for the ground pound
    const Body body(sunAt(e.pos.x, e.pos.z));
    // on fire he lights the snow around him; after dark everybody wears a lamp (yetis just have the eyes), so you always see them coming
    if (e.burnT > 0) addLight(g.P(0, 1.2f, 0), isBoss(e.type) ? 16.0f : 11.0f, V(1.3f, 0.62f, 0.18f) * ((1 + 0.2f * sinf(e.anim * 37)) * T_LAMPX * (0.4f + 0.6f * g_lamps)));
    if (g_lamps > 0.05f && e.alive) { bool yeti = e.type == E_YETI, bad = g_atWar; vec3 lc = yeti ? V(2.6f, 0.35f, 0.15f) : bad ? V(2.7f, 1.0f, 0.45f) : V(2.2f, 2.3f, 2.6f), at = g.P(0, 1.755f - c, 0.225f); Shine sh(0);
        if (yeti) for (int s = -1; s <= 1; s += 2) g.box(s * 0.05f, 1.634f - c, 0.290f, 0.022f, 0.015f, 0.010f, lc); else obox(at, R * (0.036f * sc), U * (0.030f * sc), F * (0.03f * sc), lc);
        addLight(at + F * (1.6f * sc) - U * (0.6f * sc), 8 * sc, lc * (0.30f * g_lamps * T_LAMPX)); }
    if (e.type == E_YETI) { drawYeti(g, e, c, fine); return; }

    const vec3 gold = V(0.98f, 0.70f, 0.24f), steel = V(0.52f, 0.54f, 0.58f), black = V(0.11f, 0.11f, 0.13f), white = V(0.92f, 0.93f, 0.94f), skin = e.burnT > 0 ? V(0.45f, 0.24f, 0.17f) : V(0.86f, 0.62f, 0.50f);
    const bool puffy = (e.type == E_SKIER && (e.id & 1)) || e.type == E_LOBBER; const int jl = puffy ? L_PUFF : e.type == E_KING || e.type == E_SNIPER ? L_FUR : L_CLOTH; const vec3 yoke = e.type == E_RAMMER ? V(0.16f, 0.16f, 0.18f) : e.type == E_BLOCKER || e.type == E_KING ? e.jacket : puffy ? dark(e.jacket, 0.55f) : mix(e.hat, black, 0.25f);
    // on his feet
    if (e.type == E_BOARD) { vec3 hf = V(sinf(e.heading), 0, cosf(e.heading)), hr = V(hf.z, 0, -hf.x); const Rig b = { e.pos, hr, Y, hf, 1, g.seg };
        b.limb({ { 0, 0.13f, -0.84f, 0.06f, 0.008f }, { 0, 0.085f, -0.78f, 0.120f, 0.012f }, { 0, 0.040f, -0.62f, 0.148f, 0.014f }, { 0, 0.036f, 0, 0.122f, 0.016f }, { 0, 0.040f, 0.62f, 0.148f, 0.014f }, { 0, 0.085f, 0.78f, 0.120f, 0.012f }, { 0, 0.13f, 0.84f, 0.06f, 0.008f } }, hr, V(0.16f, 0.70f, 0.34f), L_PAINT, 1.4f, 0.4f, 6);
        if (fine) { b.limb({ { 0, 0.050f, -0.60f, 0.05f, 0.008f }, { 0, 0.048f, 0, 0.022f, 0.010f }, { 0, 0.050f, 0.60f, 0.05f, 0.008f } }, hr, V(0.95f, 0.86f, 0.25f), L_PAINT, 2, 0.4f, 4); for (int s = -1; s <= 1; s += 2) b.box(0, 0.075f, 0.24f * s, 0.10f, 0.022f, 0.06f, black, L_GRIP); } }
    else { vec3 top = e.type == E_RAMMER ? V(0.75f, 0.10f, 0.08f) : e.type == E_SNIPER ? V(0.80f, 0.83f, 0.86f) : e.type == E_KING ? V(0.40f, 0.05f, 0.09f) : mix(e.hat, black, 0.35f); for (int s = -1; s <= 1; s += 2) ski(g, s * 0.14f, top, e.type == E_KING ? gold : white, e.type == E_SNIPER ? V(0.6f, 0.64f, 0.68f) : V(0.92f, 0.76f, 0.16f), fine); }
    for (int s = -1; s <= 1; s += 2) boot(g, s * 0.14f, e.type == E_SNIPER ? V(0.70f, 0.72f, 0.75f) : V(0.20f, 0.20f, 0.23f), e.hat, fine);
    legs(g, c, e.pants); torso(g, c, e.jacket, yoke, jl, fine && e.type != E_KING && e.type != E_SNIPER);
    // his head
    { const vec3 orange = V(0.95f, 0.46f, 0.10f), lens = e.type == E_BOARD ? V(0.18f, 0.42f, 0.55f) : e.type == E_RAMMER || e.type == E_SNIPER ? V(0.10f, 0.11f, 0.14f) : orange; const bool armoured = e.elite && e.armor > 0;
      if (e.type == E_KING) {
          head(g, c, HAT_NONE, e.hat, e.jacket, skin, V(0.16f, 0.14f, 0.18f), fine);
          g.limb({ { 0, 1.625f - c, 0.150f, 0.070f, 0.030f }, { 0, 1.575f - c, 0.185f, 0.092f, 0.044f }, { 0, 1.50f - c, 0.200f, 0.090f, 0.044f }, { 0, 1.40f - c, 0.215f, 0.060f, 0.032f }, { 0, 1.32f - c, 0.222f, 0.012f, 0.010f } }, R, V(0.86f, 0.86f, 0.85f), L_FUR, 3);   // beard
          g.limb({ { 0, 1.69f - c, 0.072f, 0.112f, 0.128f }, { 0, 1.75f - c, 0.068f, 0.106f, 0.120f }, { 0, 1.79f - c, 0.064f, 0.060f, 0.070f }, { 0, 1.80f - c, 0.06f, 0.01f, 0.01f } }, R, V(0.78f, 0.78f, 0.78f), L_FUR, 3);   // hair
          ringBand(g, 1.755f - c, 0.068f, 0.122f, 0.138f, 0.030f, gold, L_METAL);
          for (int i = 0; i < 8; i++) { float a = i * PI / 4; vec3 b = g.P(cosf(a) * 0.118f, 1.775f - c, 0.068f + sinf(a) * 0.134f), t = g.P(cosf(a) * 0.142f, (i & 1 ? 1.865f : 1.915f) - c, 0.068f + sinf(a) * 0.160f); spike(b, t, 0.026f * sc, R, gold, L_METAL, 5); if (fine && !(i & 1)) ball(t, 0.014f * sc, V(0.75f, 0.06f, 0.10f), L_FLAT, 1, 6); }
      } else if (armoured) {   // a steel helm with a gold crest
          head(g, c, HAT_NONE, steel, dark(e.jacket, 0.5f), skin, lens, fine);
          g.limb({ { 0, 1.690f - c, 0.073f, 0.108f, 0.122f }, { 0, 1.685f - c, 0.070f, 0.136f, 0.152f }, { 0, 1.70f - c, 0.070f, 0.132f, 0.148f }, { 0, 1.78f - c, 0.064f, 0.116f, 0.132f }, { 0, 1.845f - c, 0.060f, 0.066f, 0.078f }, { 0, 1.866f - c, 0.058f, 0.008f, 0.008f } }, R, steel, L_METAL, 2.2f);
          g.limb({ { 0, 1.73f - c, 0.205f, 0.010f, 0.010f }, { 0, 1.85f - c, 0.160f, 0.014f, 0.034f }, { 0, 1.915f - c, 0.060f, 0.014f, 0.046f }, { 0, 1.86f - c, -0.060f, 0.014f, 0.040f }, { 0, 1.74f - c, -0.105f, 0.010f, 0.016f } }, R, gold, L_METAL, 3, 1, 6);
      } else head(g, c, e.type == E_BOARD ? HAT_HELMET : e.type == E_RAMMER ? HAT_FULL : e.type == E_SNIPER ? HAT_HOOD : e.type == E_BLOCKER ? HAT_HELMET : HAT_BEANIE, e.hat, e.type == E_SNIPER ? white : mix(e.jacket, black, 0.55f), skin, lens, fine); }
    // what makes each of them who he is
    if (e.type == E_LOBBER) {   // a rucksack full of snowballs
        g.limb({ { 0, 0.86f - c, -0.17f, 0.10f, 0.05f }, { 0, 0.90f - c, -0.20f, 0.175f, 0.110f }, { 0, 1.10f - c, -0.21f, 0.190f, 0.125f }, { 0, 1.30f - c, -0.19f, 0.180f, 0.120f }, { 0, 1.34f - c, -0.185f, 0.150f, 0.100f }, { 0, 1.32f - c, -0.185f, 0.12f, 0.08f } }, R, V(0.40f, 0.31f, 0.21f), L_CLOTH, 2, 0.7f);
        for (int i = 0; i < 5; i++) ball(g.P((i % 3 - 1) * 0.085f, 1.355f - c + (i > 2 ? 0.055f : 0.0f), -0.185f + (i & 1 ? 0.03f : -0.03f)), 0.066f * sc, white, L_POWDER, 1, tmin(g.seg, 8));
        if (fine) for (int s = -1; s <= 1; s += 2) g.limb({ { s * 0.125f, 1.39f - c, -0.06f, 0.022f, 0.008f }, { s * 0.130f, 1.385f - c, 0.10f, 0.022f, 0.008f }, { s * 0.135f, 1.24f - c, 0.180f, 0.022f, 0.008f }, { s * 0.165f, 1.02f - c, 0.110f, 0.018f, 0.008f }, { s * 0.18f, 0.94f - c, -0.06f, 0.014f, 0.008f } }, R, V(0.20f, 0.16f, 0.12f), L_GRIP, 3, 0.6f, 5);
    }
    if (e.type == E_RAMMER) for (int s = -1; s <= 1; s += 2) {   // race armour: shoulder cups, a chest guard, knees
        g.limb({ { s * 0.16f, 1.405f - c, 0.050f, 0.040f, 0.060f }, { s * 0.235f, 1.405f - c, 0.050f, 0.040f, 0.100f }, { s * 0.300f, 1.345f - c, 0.050f, 0.034f, 0.096f }, { s * 0.325f, 1.270f - c, 0.050f, 0.012f, 0.060f } }, U, V(0.80f, 0.11f, 0.08f), L_PAINT, 2);
        g.limb({ { s * 0.146f, 0.62f - c * 0.55f, 0.165f, 0.040f, 0.014f }, { s * 0.146f, 0.53f - c * 0.55f, 0.198f, 0.060f, 0.020f }, { s * 0.144f, 0.43f - c * 0.35f, 0.158f, 0.040f, 0.014f } }, R, V(0.80f, 0.11f, 0.08f), L_PAINT, 2);
        if (s > 0) g.limb({ { 0, 1.00f - c, 0.150f, 0.090f, 0.018f }, { 0, 1.09f - c, 0.172f, 0.140f, 0.022f }, { 0, 1.26f - c, 0.196f, 0.150f, 0.022f }, { 0, 1.33f - c, 0.180f, 0.090f, 0.016f } }, R, V(0.22f, 0.22f, 0.25f), L_PAINT, 2, 0.7f);
    }
    if (e.type == E_BLOCKER) {   // hi-vis with reflective bands, and a STOP board on a pole
        ringBand(g, 0.965f - c, 0.004f, 0.188f, 0.140f, 0.022f, V(0.88f, 0.90f, 0.86f), L_METAL); ringBand(g, 1.13f - c, 0.036f, 0.216f, 0.154f, 0.022f, V(0.88f, 0.90f, 0.86f), L_METAL);
        beam(g.P(0.34f, 0.55f, 0.38f), g.P(0.34f, 2.72f, 0.38f), 0.018f * sc, V(0.55f, 0.55f, 0.58f), L_METAL);
        const vec3 m = g.P(0.34f, 2.58f, 0.40f); for (int q = 0; q < 2; q++) { const float r = (q ? 0.315f : 0.345f) * sc; vec3 at = m + F * ((q ? 0.012f : 0.006f) * sc), cc = q ? V(0.78f, 0.07f, 0.06f) : white, col = lightN(F, cc);
            for (int i = 0; i < 8; i++) { float a0 = (i + 0.5f) * PI / 4, a1 = (i + 1.5f) * PI / 4; auto pt = [&](float a) { return at + R * (cosf(a) * r) + U * (sinf(a) * r); }; wv(at, 0.5f, 0.5f, L_PAINT, col); wv(pt(a0), 0.5f + cosf(a0) * 0.5f, 0.5f + sinf(a0) * 0.5f, L_PAINT, col); wv(pt(a1), 0.5f + cosf(a1) * 0.5f, 0.5f + sinf(a1) * 0.5f, L_PAINT, col); } }
        static const char* L[4] = { "111100111001111", "111010010010010", "111101101101111", "111101111100100" };
        if (dist < 90) for (int q = 0; q < 4; q++) for (int i = 0; i < 15; i++) if (L[q][i] == '1') { const float px = 0.034f; float lx = -0.27f + q * 0.144f + (i % 3) * px + 0.02f, ly = 0.068f - (i / 3) * px; vec3 p = m + (F * 0.016f - R * lx + U * ly) * sc; vec3 a = R * (px * 0.5f * sc), b = U * (px * 0.5f * sc), n = lightN(F, white); wv(p - a - b, 0, 0, L_CLOTH, n); wv(p + a - b, 0, 0, L_CLOTH, n); wv(p + a + b, 0, 0, L_CLOTH, n); wv(p - a - b, 0, 0, L_CLOTH, n); wv(p + a + b, 0, 0, L_CLOTH, n); wv(p - a + b, 0, 0, L_CLOTH, n); }
    }
    if (e.type == E_KING) { cape(g, c, e.anim, e.jacket * 0.85f, white);
        Knot k[10]; for (int i = 0; i < 10; i++) { float a = 2 * PI * i / 9 + 0.3f; k[i] = { g.P(cosf(a) * 0.165f, 1.425f - c - 0.035f * sinf(a), 0.040f + sinf(a) * 0.130f), 0.052f * sc, 0.046f * sc }; } limb(k, 10, U, white, L_FUR, 2.2f / sc, 7);   // ermine
        ringBand(g, 0.90f - c, -0.008f, 0.194f, 0.146f, 0.026f, gold, L_METAL); }
    // elites: a gold belt; while the armour holds, a steel cuirass and shoulder plates edged in gold
    if (e.elite) {
        ringBand(g, 0.86f - c, -0.012f, 0.198f, 0.152f, 0.026f, gold, L_METAL);
        if (isBoss(e.type)) for (int s = -3; s <= 3; s++) { if (s) spike(g.P(s * 0.075f, 1.41f - c, -0.03f), g.P(s * 0.105f, 1.58f - c, -0.12f), 0.026f * sc, R, gold, L_METAL, 6); }
        else if (e.armor > 0) {
            g.limb({ { 0, 0.96f - c, 0.002f, 0.18f, 0.13f }, { 0, 0.96f - c, 0.002f, 0.204f, 0.158f }, { 0, 1.09f - c, 0.034f, 0.226f, 0.172f }, { 0, 1.24f - c, 0.054f, 0.244f, 0.178f }, { 0, 1.35f - c, 0.056f, 0.206f, 0.148f }, { 0, 1.38f - c, 0.056f, 0.16f, 0.12f } }, R, steel, L_METAL, 2);
            ringBand(g, 0.965f - c, 0.002f, 0.210f, 0.164f, 0.012f, gold, L_METAL); g.limb({ { 0, 0.99f - c, 0.170f, 0.010f, 0.010f }, { 0, 1.09f - c, 0.208f, 0.014f, 0.010f }, { 0, 1.24f - c, 0.234f, 0.022f, 0.010f }, { 0, 1.33f - c, 0.212f, 0.010f, 0.008f } }, R, gold, L_METAL, 3);
            for (int s = -1; s <= 1; s += 2) { g.limb({ { s * 0.150f, 1.42f - c, 0.050f, 0.030f, 0.060f }, { s * 0.240f, 1.425f - c, 0.050f, 0.040f, 0.120f }, { s * 0.325f, 1.355f - c, 0.050f, 0.036f, 0.118f }, { s * 0.355f, 1.26f - c, 0.050f, 0.012f, 0.080f } }, U, steel, L_METAL, 2.4f); g.limb({ { s * 0.348f, 1.275f - c, -0.045f, 0.010f, 0.010f }, { s * 0.368f, 1.262f - c, 0.050f, 0.012f, 0.012f }, { s * 0.348f, 1.275f - c, 0.145f, 0.010f, 0.010f } }, U, gold, L_METAL, 3, 1, 5); }
        }
    }
    // his arms, and whatever is in his hands
    const vec3 glove = e.type == E_SNIPER ? V(0.62f, 0.64f, 0.67f) : e.type == E_KING ? V(0.32f, 0.20f, 0.12f) : V(0.15f, 0.15f, 0.18f);
    if (e.type == E_SNIPER) {   // a long wooden launcher up at his cheek; while he aims, a red laser on you
        vec3 a = g.P(0.13f, 1.44f - c, 0.10f), gun = g.P(0.13f, 1.47f - c, 0.98f), d = norm(gun - a); arm(g, 1, c, g.P(0.16f, 1.38f - c, 0.22f), e.jacket, glove, L_FUR, 1.05f); arm(g, -1, c, g.P(0.09f, 1.40f - c, 0.52f), e.jacket, glove, L_FUR, 1.05f);
        const Knot st[] = { { a - d * 0.14f - U * 0.05f, 0.022f, 0.052f }, { a - U * 0.012f, 0.022f, 0.034f }, { a + d * 0.45f, 0.024f, 0.026f }, { a + d * 0.52f, 0.012f, 0.012f } }; limb(st, 4, R, V(0.62f, 0.60f, 0.56f), L_WOOD, 3, 7);
        const Knot br[] = { { a + d * 0.05f + U * 0.02f, 0.018f, 0.018f }, { gun, 0.014f, 0.014f }, { gun, 0.021f, 0.021f }, { gun + d * 0.07f, 0.021f, 0.021f }, { gun + d * 0.07f, 0.004f, 0.004f } }; limb(br, 5, R, V(0.30f, 0.32f, 0.35f), L_METAL, 4, 7);
        const Knot sp[] = { { a + d * 0.02f + U * 0.075f, 0.022f, 0.022f }, { a + d * 0.20f + U * 0.075f, 0.016f, 0.016f }, { a + d * 0.30f + U * 0.077f, 0.026f, 0.026f }, { a + d * 0.30f + U * 0.077f, 0.004f, 0.004f } }; limb(sp, 4, R, V(0.12f, 0.12f, 0.14f), L_METAL, 4, 7);
        if (e.mode == 1) { vec3 tgt = P.pos + V(0, 1.0f, 0), dv = tgt - gun; float ln = len(dv); if (ln > 14) beam(gun, gun + dv * ((ln - 12) / ln), 0.03f, V(2.6f, 0.15f, 0.1f)); sphere(gun, 0.09f + 0.05f * sinf(e.anim * 30), V(3.0f, 0.4f, 0.3f), 5); }
        return;
    }
    const float th = puffy ? 1.10f : e.type == E_KING ? 1.2f : 1.0f; vec3 hL = g.P(-0.36f, 0.98f - c, 0.36f), hR = g.P(0.36f, 0.98f - c, 0.36f); const bool wind = e.windT > 0;
    if (e.type == E_BOARD) { hL = g.P(-0.50f, 1.05f - c, 0.16f); hR = g.P(0.48f, 0.98f - c, 0.20f); }   // out for balance
    if (e.burnT > 0) { hL = g.P(-0.40f, 1.55f - c + 0.18f * sinf(e.anim * 23), 0.2f); if (!wind) hR = g.P(0.40f, 1.55f - c + 0.18f * sinf(e.anim * 21 + 2), 0.2f); }   // flailing
    if (e.type == E_BLOCKER) { hR = g.P(0.34f, 1.18f - c, 0.38f); hL = g.P(-0.42f, 1.32f - c, 0.44f); }
    if (wind) { float k = 1 - e.windT / 0.45f; hR = g.P(0.36f, 1.35f + 0.45f * k, 0.1f - 0.45f * k); }
    arm(g, -1, c, hL, e.jacket, glove, jl, th); vec3 f = arm(g, 1, c, hR, e.jacket, glove, jl, th, wind ? R * 0.9f + F * 0.35f : V(0, 0, 0));
    if (wind) ball(hR + f * (0.13f * sc), 0.115f * sc, V(0.93f, 0.95f, 0.98f), L_POWDER, 1, 8);
    if (e.type != E_BOARD && e.type != E_BLOCKER && e.burnT <= 0) { const vec3 al = V(0.50f, 0.51f, 0.54f); pole(g, hL, g.P(-0.50f, 0.03f, -0.42f), al); if (!wind) pole(g, hR, g.P(0.50f, 0.03f, -0.42f), al); }
}
// someone sitting on the lift, facing the way it goes (up). seat: the top of the seat
static void drawRider(vec3 seat, vec3 jacket, vec3 hat, float sw, bool fine) {
    const Body body(1); const Rig g = { seat - V(0, 0.80f, -0.08f), V(-1, 0, 0), V(0, 1, 0), V(0, 0, -1), 1, fine ? 8 : 5 }; const vec3 dk = V(0.16f, 0.17f, 0.22f); torso(g, 0, jacket, mix(hat, dk, 0.3f), L_PUFF, false); head(g, 0, HAT_BEANIE, hat, dk, V(0.86f, 0.62f, 0.50f), V(0.95f, 0.46f, 0.10f), false);
    for (int s = -1; s <= 1; s += 2) {
        g.limb({ { 0.09f * s, 0.90f, -0.05f, 0.10f, 0.10f }, { 0.10f * s, 0.88f, 0.06f, 0.10f, 0.095f }, { 0.115f * s, 0.88f, 0.40f, 0.082f, 0.084f }, { 0.115f * s, 0.80f, 0.47f, 0.080f, 0.084f }, { 0.115f * s, 0.55f, 0.48f + sw, 0.090f, 0.095f } }, g.R, dk, L_CLOTH, 1.8f);
        const Rig ft = { g.P(0, 0.25f, 0.50f + sw), g.R, g.U, g.F, 1, g.seg }; boot(ft, 0.115f * s, V(0.22f, 0.22f, 0.25f), hat, false); ski(ft, 0.115f * s, mix(jacket, dk, 0.4f), V(0.9f, 0.9f, 0.9f), hat, false);
        arm(g, (float)s, 0, g.P(0.16f * s, 0.98f, 0.36f), jacket, V(0.15f, 0.15f, 0.18f), L_PUFF);
    }
}
// your own legs, boots and skis, there when you look down (lying in the snow you'd be looking out through your knees, so they go)
static const vec3 MY_JACKET = { 0.25f, 0.29f, 0.35f }, MY_TRIM = { 0.72f, 0.17f, 0.10f }, MY_GLOVE = { 0.33f, 0.33f, 0.37f };
static void drawPlayerBody() {
    vec3 F, R, U; playerBasis(F, R, U); const Body body(sunAt(P.pos.x, P.pos.z)); const Rig g = { P.pos + V(0, 0.02f, 0), R, U, F, 1, 12 };
    for (int s = -1; s <= 1; s += 2) { ski(g, s * 0.14f, V(0.14f, 0.14f, 0.17f), MY_TRIM, V(0.80f, 0.17f, 0.09f), true); boot(g, s * 0.14f, V(0.22f, 0.22f, 0.25f), MY_TRIM, true); }
    if (P.crashT <= 0 && !P.dead) legs(g, 0.10f + P.tuckK * 0.2f, V(0.17f, 0.18f, 0.22f));
}

// ---------------------------------------------------------------- your hands
// a gloved fist round a grip. c: the middle of the grip, A: along it towards the thumb, B: towards the back of the hand, dir: which way the fingers go round, r: how thick the grip is
static void fist(vec3 c, vec3 A, vec3 B, float dir, float r, float s, vec3 col) {
    A = norm(A); B = norm(B - A * dot(A, B)); const vec3 C = cross(A, B) * dir; auto at = [&](float off, float deg, float rr) { float a = deg * PI / 180; return c + A * (off * s) + (B * cosf(a) + C * sinf(a)) * rr; };
    for (int i = 0; i < 4; i++) { const float off = 0.031f - i * 0.0205f, rr = r + 0.0095f * s, w = (i == 3 ? 0.0092f : 0.0106f) * s, bend = i == 3 ? 215.0f : 235.0f; vec3 cc = col * (i & 1 ? 0.90f : 1.04f);
        const Knot k[] = { { at(off, 20, rr + 0.004f * s), w * 1.05f, w * 1.1f }, { at(off, 62, rr + 0.004f * s), w * 1.12f, w * 1.12f }, { at(off, 108, rr), w, w }, { at(off, 150, rr + 0.002f * s), w * 1.06f, w * 1.04f }, { at(off, 192, rr), w * 0.96f, w * 0.94f }, { at(off, bend, rr - 0.001f * s), w * 0.80f, w * 0.78f }, { at(off, bend + 8, rr - 0.002f * s), w * 0.2f, w * 0.2f } }; limb(k, 7, A, cc, L_GRIP, 9, 7); }
    const Knot pm[] = { { at(-0.050f, -2, r + 0.012f * s), 0.010f * s, 0.006f * s }, { at(-0.043f, 2, r + 0.014f * s), 0.030f * s, 0.014f * s }, { at(0.0f, 6, r + 0.016f * s), 0.036f * s, 0.017f * s }, { at(0.038f, 6, r + 0.015f * s), 0.033f * s, 0.015f * s }, { at(0.047f, 6, r + 0.012f * s), 0.012f * s, 0.007f * s } }; limb(pm, 5, C, col, L_GRIP, 9, 10, 0.85f);
    const Knot tb[] = { { at(0.012f, -8, r + 0.014f * s), 0.015f * s, 0.013f * s }, { at(0.034f, -52, r + 0.013f * s), 0.0142f * s, 0.0132f * s }, { at(0.046f, -98, r + 0.010f * s), 0.0128f * s, 0.0118f * s }, { at(0.050f, -138, r + 0.009f * s), 0.0112f * s, 0.0100f * s }, { at(0.050f, -152, r + 0.008f * s), 0.003f * s, 0.003f * s } }; limb(tb, 5, A, col * 1.02f, L_GRIP, 9, 8);
}
// and the sleeve it comes out of: from the heel of the hand towards the elbow
static void sleeve(vec3 h, vec3 e, vec3 side, float s) {
    vec3 d = norm(e - h); const float L = len(e - h); auto at = [&](float t) { return h + d * t; };
    const Knot g[] = { { at(-0.012f * s), 0.026f * s, 0.022f * s }, { at(0.020f * s), 0.031f * s, 0.027f * s }, { at(0.045f * s), 0.033f * s, 0.030f * s }, { at(0.060f * s), 0.040f * s, 0.037f * s }, { at(0.105f * s), 0.043f * s, 0.040f * s } }; limb(g, 5, side, MY_GLOVE * 0.85f, L_GRIP, 8, 12);
    const Knot b[] = { { at(0.084f * s), 0.040f * s, 0.038f * s }, { at(0.084f * s), 0.0475f * s, 0.0445f * s }, { at(0.106f * s), 0.0475f * s, 0.0445f * s }, { at(0.106f * s), 0.040f * s, 0.038f * s } }; limb(b, 4, side, MY_TRIM, L_CLOTH, 8, 12);   // the cuff strap
    const Knot j[] = { { at(0.098f * s), 0.040f * s, 0.038f * s }, { at(0.102f * s), 0.050f * s, 0.047f * s }, { at(0.18f * s), 0.056f * s, 0.053f * s }, { at(tmax(0.25f * s, L * 0.6f)), 0.064f * s, 0.060f * s }, { at(tmax(0.35f * s, L)), 0.076f * s, 0.070f * s } }; limb(j, 5, side, MY_JACKET, L_PUFF, 4.2f, 14);
}

// ---------------------------------------------------------------- the guns
struct Gun {   // a gun's own space, scaled: x right, y up, z towards the muzzle
    vec3 o, R, U, F; float sc;
    vec3 P(float x, float y, float z) const { return o + (R * x + U * y + F * z) * sc; }
    void box(float x, float y, float z, float hx, float hy, float hz, vec3 col, int layer, float bevel = 0.30f) const { rbox(P(x, y, z), R * (hx * sc), U * (hy * sc), F * (hz * sc), col, layer, 5, 12, bevel); }
    void tube(std::initializer_list<Ring> r, vec3 col, int layer, float x = 0, float y = 0, int seg = 14, float sq = 1) const { Ring q[14]; int n = 0; for (auto& a : r) if (n < 14) q[n++] = { a.z * sc, a.y * sc, a.hx * sc, a.hy * sc }; loft(o + (R * x + U * y) * sc, R, U, F, q, n, col, layer, 5, seg, sq); }
    void wire(std::initializer_list<Rn> r, vec3 side, vec3 col, int layer, int seg = 8) const { Knot k[14]; int n = 0; for (auto& a : r) if (n < 14) k[n++] = { P(a.x, a.y, a.z), a.rx * sc, a.ry * sc }; limb(k, n, side, col, layer, 6, seg); }
};
static const vec3 STEEL = { 0.34f, 0.35f, 0.39f }, BLACK = { 0.17f, 0.17f, 0.19f }, BRIGHT = { 0.74f, 0.75f, 0.79f }, BORE = { 0.02f, 0.02f, 0.02f };

static void drawRifle(const Gun& g, float bolt, float rel) {
    const vec3 wood = V(0.66f, 0.36f, 0.17f);
    // one piece of walnut from the butt, through the wrist, to the tip of the forend
    g.tube({ { -0.400f, -0.076f, 0.021f, 0.060f }, { -0.385f, -0.074f, 0.025f, 0.064f }, { -0.280f, -0.060f, 0.024f, 0.050f }, { -0.190f, -0.050f, 0.021f, 0.036f }, { -0.125f, -0.044f, 0.021f, 0.030f }, { -0.070f, -0.034f, 0.026f, 0.032f }, { 0.060f, -0.026f, 0.028f, 0.029f }, { 0.200f, -0.020f, 0.028f, 0.026f }, { 0.310f, -0.013f, 0.024f, 0.021f }, { 0.345f, -0.009f, 0.017f, 0.015f } }, wood, L_WOOD, 0, 0, 14, 0.80f);
    g.tube({ { -0.418f, -0.077f, 0.022f, 0.061f }, { -0.398f, -0.076f, 0.0255f, 0.0645f } }, BLACK, L_GRIP, 0, 0, 12, 0.80f); g.tube({ { 0.262f, -0.0155f, 0.0275f, 0.0255f }, { 0.275f, -0.0150f, 0.0270f, 0.0250f } }, STEEL, L_METAL, 0, 0, 12, 0.80f);
    g.tube({ { -0.105f, 0.004f, 0.015f, 0.016f }, { -0.090f, 0.006f, 0.021f, 0.024f }, { 0.165f, 0.007f, 0.021f, 0.024f }, { 0.185f, 0.009f, 0.016f, 0.017f } }, STEEL, L_METAL, 0, 0, 12, 0.75f);
    g.tube({ { 0.170f, 0.010f, 0.0155f, 0.0155f }, { 0.300f, 0.010f, 0.0130f, 0.0130f }, { 0.735f, 0.010f, 0.0095f, 0.0095f }, { 0.737f, 0.010f, 0.0150f, 0.0150f }, { 0.790f, 0.010f, 0.0150f, 0.0150f } }, STEEL, L_METAL); g.tube({ { 0.7895f, 0.010f, 0.0070f, 0.0070f }, { 0.7908f, 0.010f, 0.0070f, 0.0070f } }, BORE, L_CLOTH);
    g.box(0, 0.030f, 0.725f, 0.003f, 0.010f, 0.008f, BLACK, L_METAL); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 2; i++) g.box(s * 0.0145f, 0.010f, 0.755f + i * 0.018f, 0.002f, 0.007f, 0.005f, BORE, L_CLOTH);   // front sight, slots in the brake
    g.box(0.0195f, 0.012f, 0.070f, 0.0035f, 0.010f, 0.036f, BLACK, L_METAL);   // the ejection port
    // the scope: eyepiece with its rubber, tube, turrets, and a flared front with its lens
    g.tube({ { -0.118f, 0.070f, 0.0225f, 0.0225f }, { -0.112f, 0.070f, 0.0245f, 0.0245f }, { -0.092f, 0.070f, 0.0240f, 0.0240f } }, V(0.12f, 0.12f, 0.13f), L_GRIP);
    g.tube({ { -0.094f, 0.070f, 0.0232f, 0.0232f }, { -0.070f, 0.070f, 0.0232f, 0.0232f }, { -0.050f, 0.070f, 0.0145f, 0.0145f }, { 0.105f, 0.070f, 0.0145f, 0.0145f }, { 0.145f, 0.070f, 0.0250f, 0.0250f }, { 0.205f, 0.070f, 0.0265f, 0.0265f } }, BLACK, L_METAL);
    g.tube({ { -0.1200f, 0.070f, 0.0185f, 0.0185f }, { -0.1175f, 0.070f, 0.0185f, 0.0185f } }, V(0.05f, 0.09f, 0.15f), L_FLAT); g.tube({ { 0.204f, 0.070f, 0.0225f, 0.0225f }, { 0.2065f, 0.070f, 0.0225f, 0.0225f } }, V(0.14f, 0.08f, 0.22f), L_FLAT);
    g.wire({ { 0, 0.082f, 0.025f, 0.0105f, 0.0105f }, { 0, 0.092f, 0.025f, 0.0105f, 0.0105f }, { 0, 0.093f, 0.025f, 0.0125f, 0.0125f }, { 0, 0.104f, 0.025f, 0.0125f, 0.0125f }, { 0, 0.104f, 0.025f, 0.001f, 0.001f } }, g.R, STEEL, L_METAL, 10); g.wire({ { 0.012f, 0.070f, 0.025f, 0.0100f, 0.0100f }, { 0.021f, 0.070f, 0.025f, 0.0100f, 0.0100f }, { 0.022f, 0.070f, 0.025f, 0.0120f, 0.0120f }, { 0.032f, 0.070f, 0.025f, 0.0120f, 0.0120f }, { 0.032f, 0.070f, 0.025f, 0.001f, 0.001f } }, g.U, STEEL, L_METAL, 10);
    for (int k = 0; k < 2; k++) { float z = k ? 0.080f : -0.030f; g.box(0, 0.044f, z, 0.007f, 0.014f, 0.009f, STEEL, L_METAL); g.tube({ { z - 0.009f, 0.070f, 0.0175f, 0.0175f }, { z + 0.009f, 0.070f, 0.0175f, 0.0175f } }, STEEL, L_METAL); g.box(0.0175f, 0.070f, z, 0.004f, 0.005f, 0.005f, BRIGHT, L_METAL); }   // rings, with their screws
    {   // the bolt: a bright handle that turns down, with a round knob
        float bz = -0.045f - bolt * 0.075f; vec3 h0 = g.P(0.018f, 0.012f, bz), h1 = g.P(0.052f, 0.012f - (0.012f - bolt * 0.026f), bz - 0.006f); const Knot k[] = { { h0, 0.0052f, 0.0052f }, { mix(h0, h1, 0.6f), 0.0044f, 0.0044f }, { h1, 0.0060f, 0.0060f } }; limb(k, 3, g.F, BRIGHT, L_METAL, 6, 8); ball(h1, 0.0108f, BRIGHT, L_METAL, 6, 9);
        g.tube({ { bz - 0.075f, 0.010f, 0.0115f, 0.0115f }, { bz + 0.02f, 0.010f, 0.0115f, 0.0115f } }, BRIGHT, L_METAL); }
    g.box(0, -0.060f - rel * 0.1f, 0.055f, 0.0165f, 0.022f, 0.036f, STEEL, L_METAL);   // magazine
    g.wire({ { 0, -0.060f, -0.072f, 0.006f, 0.0026f }, { 0, -0.086f, -0.066f, 0.006f, 0.0026f }, { 0, -0.098f, -0.040f, 0.006f, 0.0026f }, { 0, -0.091f, -0.012f, 0.006f, 0.0026f }, { 0, -0.060f, -0.003f, 0.006f, 0.0026f } }, g.R, STEEL, L_METAL, 6); g.wire({ { 0, -0.058f, -0.036f, 0.0035f, 0.0035f }, { 0, -0.074f, -0.034f, 0.0035f, 0.0030f }, { 0, -0.088f, -0.026f, 0.0030f, 0.0025f } }, g.R, BRIGHT, L_METAL, 6);   // trigger guard and trigger
    // one hand round the wrist of the stock, the other under the forend
    fist(g.P(0, -0.046f, -0.140f), g.F, g.R * 0.95f - g.U * 0.3f, -1, 0.026f, 1, MY_GLOVE); sleeve(g.P(0.036f, -0.070f, -0.175f), g.P(0.17f, -0.31f, -0.46f), g.R, 1);
    fist(g.P(0, -0.019f, 0.205f), g.F, -g.U - g.R * 0.35f, 1, 0.027f, 1, MY_GLOVE); sleeve(g.P(-0.022f, -0.066f, 0.180f), g.P(-0.10f, -0.44f, -0.02f), g.F, 1);
}
static void drawMinigun(const Gun& g, const Cam& c) {
    const vec3 olive = V(0.33f, 0.36f, 0.25f), brass = V(0.92f, 0.68f, 0.28f); const float a0 = P.mgBarrel;
    g.tube({ { -0.262f, 0, 0.030f, 0.030f }, { -0.255f, 0, 0.050f, 0.050f }, { -0.205f, 0, 0.056f, 0.056f }, { -0.203f, 0, 0.066f, 0.066f }, { -0.060f, 0, 0.066f, 0.066f }, { -0.058f, 0, 0.060f, 0.060f }, { 0.000f, 0, 0.060f, 0.060f }, { 0.020f, 0, 0.046f, 0.046f } }, olive, L_PAINT, 0, 0, 16);   // the motor
    for (int i = 0; i < 5; i++) g.tube({ { -0.186f + i * 0.026f, 0, 0.0695f, 0.0695f }, { -0.174f + i * 0.026f, 0, 0.0695f, 0.0695f } }, olive * 0.8f, L_PAINT, 0, 0, 16);   // its cooling fins
    g.box(0, 0.072f, -0.110f, 0.024f, 0.016f, 0.105f, BLACK, L_METAL); g.wire({ { 0.030f, 0.050f, -0.24f, 0.006f, 0.006f }, { 0.062f, 0.070f, -0.17f, 0.006f, 0.006f }, { 0.060f, 0.066f, -0.05f, 0.006f, 0.006f }, { 0.030f, 0.060f, 0.0f, 0.006f, 0.006f } }, g.U, BLACK, L_GRIP);   // a cable to it
    for (int i = 0; i < 6; i++) { float a = a0 + i * PI / 3, x = cosf(a) * 0.033f, y = sinf(a) * 0.033f; g.tube({ { 0.02f, 0, 0.0115f, 0.0115f }, { 0.22f, 0, 0.0100f, 0.0100f }, { 0.565f, 0, 0.0092f, 0.0092f } }, STEEL, L_METAL, x, y, 9); g.tube({ { 0.5645f, 0, 0.0055f, 0.0055f }, { 0.5665f, 0, 0.0055f, 0.0055f } }, BORE, L_CLOTH, x, y, 7); }
    g.tube({ { 0.03f, 0, 0.012f, 0.012f }, { 0.53f, 0, 0.012f, 0.012f } }, BLACK, L_METAL);
    static const float CL[3] = { 0.045f, 0.270f, 0.505f }; for (float z : CL) { g.tube({ { z - 0.012f, 0, 0.044f, 0.044f }, { z - 0.009f, 0, 0.048f, 0.048f }, { z + 0.009f, 0, 0.048f, 0.048f }, { z + 0.012f, 0, 0.044f, 0.044f } }, BLACK, L_METAL, 0, 0, 16); for (int i = 0; i < 6; i++) { float a = a0 + (i + 0.5f) * PI / 3; g.box(cosf(a) * 0.045f, sinf(a) * 0.045f, z, 0.0055f, 0.0055f, 0.012f, BRIGHT, L_METAL); } }   // clamps and their bolts
    // the drum of ammunition slung on the left, and the belt climbing out of it
    { const vec3 m = g.P(-0.118f, -0.075f, -0.130f); const float s = g.sc; const Ring d[] = { { -0.050f * s, 0, 0.058f * s, 0.058f * s }, { -0.044f * s, 0, 0.066f * s, 0.066f * s }, { 0.044f * s, 0, 0.066f * s, 0.066f * s }, { 0.050f * s, 0, 0.058f * s, 0.058f * s } }; loft(m, g.F, g.U, g.R, d, 4, olive * 0.9f, L_PAINT, 5, 16); const Ring h[] = { { -0.056f * s, 0, 0.022f * s, 0.022f * s }, { -0.048f * s, 0, 0.026f * s, 0.026f * s } }; loft(m, g.F, g.U, g.R, h, 2, STEEL, L_METAL, 5, 12); }
    for (int i = 0; i < 9; i++) { float t = (i + fmodf(a0 * 0.95f, 1.0f)) / 9, a = t * PI * 0.62f; vec3 p = g.P(-0.118f + 0.075f * (1 - cosf(a)), -0.012f + 0.050f * sinf(a), -0.095f), d = g.F * (0.030f * g.sc); const Knot k[] = { { p - d, 0.0068f * g.sc, 0.0068f * g.sc }, { p + d * 0.4f, 0.0068f * g.sc, 0.0068f * g.sc }, { p + d * 0.6f, 0.0045f * g.sc, 0.0045f * g.sc }, { p + d * 1.2f, 0.001f, 0.001f } }; limb(k, 4, g.U, brass, L_METAL, 6, 6); }
    g.wire({ { 0, 0.080f, -0.180f, 0.010f, 0.010f }, { 0, 0.128f, -0.165f, 0.010f, 0.010f }, { 0, 0.146f, -0.130f, 0.014f, 0.013f }, { 0, 0.146f, -0.060f, 0.014f, 0.013f }, { 0, 0.128f, -0.025f, 0.010f, 0.010f }, { 0, 0.080f, -0.010f, 0.010f, 0.010f } }, g.R, BLACK, L_GRIP);   // carry handle
    g.box(0, -0.110f, -0.215f, 0.019f, 0.052f, 0.022f, BLACK, L_GRIP, 0.5f); g.wire({ { -0.030f, -0.040f, 0.010f, 0.012f, 0.012f }, { -0.050f, -0.075f, 0.030f, 0.012f, 0.012f }, { -0.055f, -0.150f, 0.035f, 0.017f, 0.017f }, { -0.055f, -0.170f, 0.035f, 0.004f, 0.004f } }, g.R, BLACK, L_GRIP, 10);   // grips
    fist(g.P(0, -0.112f, -0.215f), g.U, g.R * 0.6f - g.F * 0.8f, -1, 0.021f * g.sc, 0.92f, MY_GLOVE); sleeve(g.P(0.050f, -0.135f, -0.285f), g.P(0.34f, -0.52f, -0.70f), g.R, 0.92f);
    fist(g.P(-0.055f, -0.118f, 0.034f), g.U, -g.R * 0.75f - g.F * 0.6f, 1, 0.018f * g.sc, 0.92f, MY_GLOVE); sleeve(g.P(-0.098f, -0.150f, -0.010f), g.P(-0.25f, -0.70f, -0.30f), g.F, 0.92f);
    float heat = clampf(P.mgSpin * P.bloom, 0, 1); if (heat > 0.2f) for (int i = 0; i < 6; i++) { float a = a0 + i * PI / 3; g.tube({ { 0.47f, 0, 0.0100f, 0.0100f }, { 0.566f, 0, 0.0096f, 0.0096f } }, mix(BLACK, V(1.7f, 0.45f, 0.1f), heat), L_FLAT, cosf(a) * 0.033f, sinf(a) * 0.033f, 8); }
    if (P.boltT > WD[W_MINI].cycle * 0.4f) bill(g.P(0, 0, 0.60f), 0.05f + rnd(0, 0.06f), V(2.0f, 1.5f, 0.6f), c.r, c.u);
}
static void drawLauncher(const Gun& g, float rel) {
    const vec3 olive = V(0.36f, 0.39f, 0.24f), wood = V(0.52f, 0.29f, 0.14f);
    g.tube({ { -0.540f, 0, 0.066f, 0.066f }, { -0.530f, 0, 0.068f, 0.068f }, { -0.440f, 0, 0.036f, 0.036f }, { -0.390f, 0, 0.040f, 0.040f }, { 0.640f, 0, 0.040f, 0.040f }, { 0.642f, 0, 0.047f, 0.047f }, { 0.672f, 0, 0.047f, 0.047f }, { 0.675f, 0, 0.041f, 0.041f } }, olive, L_PAINT, 0, 0, 16); if (P.mag[W_RPG] <= 0 || rel >= 0.6f) g.tube({ { 0.6745f, 0, 0.034f, 0.034f }, { 0.6765f, 0, 0.034f, 0.034f } }, BORE, L_CLOTH);
    g.tube({ { -0.130f, 0, 0.041f, 0.041f }, { -0.122f, 0, 0.050f, 0.050f }, { 0.000f, 0, 0.052f, 0.052f }, { 0.150f, 0, 0.050f, 0.050f }, { 0.158f, 0, 0.041f, 0.041f } }, wood, L_WOOD, 0, 0, 14); static const float BN[4] = { -0.105f, 0.132f, 0.235f, 0.500f }; for (float z : BN) g.tube({ { z - 0.007f, 0, z < 0.2f ? 0.0535f : 0.0430f, z < 0.2f ? 0.0535f : 0.0430f }, { z + 0.007f, 0, z < 0.2f ? 0.0535f : 0.0430f, z < 0.2f ? 0.0535f : 0.0430f } }, STEEL, L_METAL);   // wooden heat guard, steel bands
    for (int k = 0; k < 2; k++) { float z = k ? 0.560f : 0.205f; g.box(-0.012f, 0.062f, z, 0.004f, 0.026f, 0.006f, BLACK, L_METAL); g.wire({ { -0.026f, 0.088f, z, 0.003f, 0.003f }, { -0.026f, 0.112f, z, 0.003f, 0.003f }, { 0.002f, 0.112f, z, 0.003f, 0.003f }, { 0.002f, 0.088f, z, 0.003f, 0.003f }, { -0.026f, 0.088f, z, 0.003f, 0.003f } }, g.F, BLACK, L_METAL, 5); } g.box(-0.012f, 0.096f, 0.560f, 0.0022f, 0.010f, 0.002f, V(1.5f, 0.45f, 0.1f), L_FLAT);   // iron sights
    g.box(0, -0.056f, 0.020f, 0.015f, 0.020f, 0.050f, STEEL, L_METAL); g.box(0, -0.115f, 0.000f, 0.017f, 0.050f, 0.021f, wood, L_WOOD, 0.5f); g.box(0, -0.105f, 0.285f, 0.018f, 0.062f, 0.020f, wood, L_WOOD, 0.5f);
    g.wire({ { 0, -0.074f, 0.022f, 0.005f, 0.003f }, { 0, -0.108f, 0.034f, 0.005f, 0.003f }, { 0, -0.108f, 0.064f, 0.005f, 0.003f }, { 0, -0.070f, 0.074f, 0.005f, 0.003f } }, g.R, STEEL, L_METAL, 5);
    if (P.mag[W_RPG] > 0 && rel < 0.6f) {   // the rocket: a fat warhead with a yellow band
        g.tube({ { 0.670f, 0, 0.026f, 0.026f }, { 0.735f, 0, 0.030f, 0.030f }, { 0.790f, 0, 0.064f, 0.064f }, { 0.850f, 0, 0.066f, 0.066f }, { 0.905f, 0, 0.048f, 0.048f }, { 0.950f, 0, 0.024f, 0.024f } }, V(0.40f, 0.43f, 0.26f), L_PAINT, 0, 0, 16);
        g.tube({ { 0.812f, 0, 0.0668f, 0.0668f }, { 0.830f, 0, 0.0672f, 0.0672f } }, V(0.88f, 0.66f, 0.14f), L_PAINT, 0, 0, 16); g.tube({ { 0.945f, 0, 0.018f, 0.018f }, { 0.985f, 0, 0.013f, 0.013f }, { 0.995f, 0, 0.004f, 0.004f } }, BRIGHT, L_METAL); }
    fist(g.P(0, -0.112f, 0.002f), g.U, g.R * 0.6f - g.F * 0.8f, -1, 0.021f, 1, MY_GLOVE); sleeve(g.P(0.030f, -0.150f, -0.048f), g.P(0.16f, -0.42f, -0.34f), g.R, 1);
    fist(g.P(0, -0.108f, 0.285f), g.U, -g.R * 0.7f - g.F * 0.7f, 1, 0.021f, 1, MY_GLOVE); sleeve(g.P(-0.030f, -0.148f, 0.245f), g.P(-0.13f, -0.52f, 0.05f), g.F, 1);
}
static void drawFlamer(const Gun& g, const Cam& c) {
    const vec3 red = V(0.66f, 0.13f, 0.09f), ochre = V(0.62f, 0.50f, 0.20f); vec3 hot = mix(STEEL, V(1.6f, 0.40f, 0.09f), P.heat * P.heat);
    g.tube({ { -0.260f, 0, 0.020f, 0.024f }, { -0.250f, 0, 0.032f, 0.036f }, { 0.080f, 0, 0.032f, 0.036f }, { 0.095f, 0, 0.024f, 0.026f } }, ochre, L_PAINT, 0, 0, 14, 0.7f);
    // two bottles underneath, strapped on
    for (int s = -1; s <= 1; s += 2) { g.tube({ { -0.190f, 0, 0.006f, 0.006f }, { -0.182f, 0, 0.024f, 0.024f }, { -0.160f, 0, 0.037f, 0.037f }, { 0.075f, 0, 0.037f, 0.037f }, { 0.098f, 0, 0.024f, 0.024f }, { 0.106f, 0, 0.012f, 0.012f }, { 0.125f, 0, 0.012f, 0.012f } }, s < 0 ? red : V(0.60f, 0.61f, 0.63f), s < 0 ? L_PAINT : L_METAL, s * 0.038f, -0.082f, 14); g.tube({ { 0.118f, 0, 0.017f, 0.017f }, { 0.132f, 0, 0.017f, 0.017f } }, V(0.80f, 0.60f, 0.25f), L_METAL, s * 0.038f, -0.082f, 8); }
    for (int k = 0; k < 2; k++) g.tube({ { (k ? 0.030f : -0.130f) - 0.008f, -0.060f, 0.080f, 0.066f }, { (k ? 0.030f : -0.130f) + 0.008f, -0.060f, 0.080f, 0.066f } }, BLACK, L_GRIP, 0, 0, 14, 0.7f);
    g.wire({ { -0.038f, -0.082f, 0.130f, 0.008f, 0.008f }, { -0.050f, -0.060f, 0.170f, 0.008f, 0.008f }, { -0.042f, -0.020f, 0.180f, 0.008f, 0.008f }, { -0.022f, 0.0f, 0.165f, 0.008f, 0.008f } }, g.U, BLACK, L_GRIP); g.wire({ { 0.038f, -0.082f, 0.130f, 0.007f, 0.007f }, { 0.050f, -0.055f, 0.160f, 0.007f, 0.007f }, { 0.040f, -0.010f, 0.170f, 0.007f, 0.007f }, { 0.020f, 0.004f, 0.150f, 0.007f, 0.007f } }, g.U, V(0.78f, 0.50f, 0.28f), L_METAL);   // hose and copper pipe
    g.tube({ { 0.085f, 0, 0.018f, 0.018f }, { 0.300f, 0, 0.018f, 0.018f } }, STEEL, L_METAL); g.tube({ { 0.180f, 0, 0.026f, 0.026f }, { 0.186f, 0, 0.031f, 0.031f }, { 0.330f, 0, 0.031f, 0.031f }, { 0.336f, 0, 0.026f, 0.026f } }, BLACK, L_METAL); for (int i = 0; i < 4; i++) for (int j = 0; j < 6; j++) { float a = j * PI / 3 + (i & 1) * PI / 6; vec3 d = g.R * cosf(a) + g.U * sinf(a), p = g.o + d * (0.0305f * g.sc) + g.F * ((0.205f + i * 0.034f) * g.sc); const Knot k[] = { { p, 0.0062f, 0.0095f }, { p + d * 0.0012f, 0.0062f, 0.0095f }, { p + d * 0.0013f, 0.0005f, 0.0005f } }; limb(k, 3, cross(d, g.F), mix(BORE, V(1.3f, 0.35f, 0.08f), P.heat), P.heat > 0.8f ? L_FLAT : L_CLOTH, 5, 7); }   // a shroud full of holes
    g.tube({ { 0.330f, 0, 0.014f, 0.014f }, { 0.390f, 0, 0.017f, 0.017f }, { 0.430f, 0, 0.025f, 0.025f }, { 0.432f, 0, 0.019f, 0.019f } }, hot, L_METAL); g.wire({ { 0.0f, -0.028f, 0.20f, 0.005f, 0.005f }, { 0.0f, -0.038f, 0.33f, 0.005f, 0.005f }, { 0.0f, -0.026f, 0.425f, 0.005f, 0.005f } }, g.R, V(0.78f, 0.50f, 0.28f), L_METAL, 6);   // nozzle and pilot pipe
    { const vec3 m = g.P(-0.012f, 0.050f, -0.040f), d = norm(-g.F + g.U * 0.55f), x = g.R, y = cross(d, x); const Ring q[] = { { -0.012f, 0, 0.017f, 0.017f }, { 0.006f, 0, 0.019f, 0.019f } }, f[] = { { 0.006f, 0, 0.0155f, 0.0155f }, { 0.0068f, 0, 0.0155f, 0.0155f } }; loft(m, x, y, d, q, 2, V(0.80f, 0.60f, 0.25f), L_METAL, 5, 12); loft(m, x, y, d, f, 2, V(0.88f, 0.87f, 0.80f), L_CLOTH, 5, 12); float a = 2.4f - 4.8f * P.heat; beam(m + d * 0.0075f, m + d * 0.0075f + (x * -sinf(a) + y * cosf(a)) * 0.012f, 0.0012f, V(0.75f, 0.08f, 0.05f)); }   // the pressure gauge climbs with the heat
    g.box(0, -0.075f, -0.225f, 0.016f, 0.050f, 0.021f, BLACK, L_GRIP, 0.5f); g.wire({ { 0, -0.030f, 0.100f, 0.011f, 0.011f }, { 0, -0.050f, 0.145f, 0.014f, 0.014f }, { 0, -0.115f, 0.160f, 0.016f, 0.016f }, { 0, -0.125f, 0.162f, 0.003f, 0.003f } }, g.R, BLACK, L_GRIP, 10);
    fist(g.P(0, -0.078f, -0.225f), g.U, g.R * 0.6f - g.F * 0.8f, -1, 0.020f, 1, MY_GLOVE); sleeve(g.P(0.030f, -0.115f, -0.275f), g.P(0.18f, -0.36f, -0.52f), g.R, 1);
    fist(g.P(0, -0.088f, 0.154f), g.U, -g.R * 0.75f - g.F * 0.6f, 1, 0.017f, 1, MY_GLOVE); sleeve(g.P(-0.034f, -0.126f, 0.120f), g.P(-0.13f, -0.46f, -0.06f), g.F, 1);
    vec3 tip = g.P(0, 0, 0.45f); bill(tip, 0.018f + rnd(0, 0.01f), P.overheat ? V(0.6f, 0.6f, 0.6f) : V(0.5f, 0.8f, 2.0f), c.r, c.u);
    if (P.recoil > 0.1f && !P.overheat) for (int i = 0; i < 4; i++) bill(tip + g.F * (0.06f + i * 0.08f) + c.u * rnd(-0.01f, 0.01f), 0.04f + i * 0.025f, V(1.9f, 0.9f + i * 0.1f, 0.25f), c.r, c.u);
}
static void drawChainsaw(const Gun& g, const Cam& c, float cutting) {
    const vec3 orange = V(0.86f, 0.36f, 0.08f); const float rv = P.sawRev;
    g.box(0, -0.010f, -0.070f, 0.056f, 0.060f, 0.125f, orange, L_PAINT, 0.35f); g.box(0, 0.050f, -0.085f, 0.044f, 0.026f, 0.092f, BLACK, L_PAINT, 0.45f); g.box(0, -0.066f, -0.050f, 0.050f, 0.012f, 0.110f, BLACK, L_GRIP);   // engine, air filter, belly pan
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 6; i++) g.box(s * 0.0555f, 0.022f - i * 0.012f, -0.095f, 0.0030f, 0.0032f, 0.040f, BORE, L_CLOTH);   // vents
    { vec3 m = g.P(-0.058f, -0.010f, -0.020f); const float s = g.sc; const Ring q[] = { { 0, 0, 0.036f * s, 0.036f * s }, { 0.010f * s, 0, 0.032f * s, 0.032f * s } }; loft(m, g.F, g.U, -g.R, q, 2, BLACK, L_PAINT, 5, 14); g.box(-0.072f, -0.010f, -0.020f, 0.005f, 0.006f, 0.017f, orange, L_PAINT); }   // the pull start
    g.box(0.050f, 0.000f, 0.050f, 0.012f, 0.040f, 0.055f, orange * 0.9f, L_PAINT); for (int i = 0; i < 2; i++) g.box(0.062f, -0.006f, 0.040f + i * 0.036f, 0.004f, 0.007f, 0.007f, BRIGHT, L_METAL);   // clutch cover and its nuts
    g.box(0.040f, -0.030f, 0.070f, 0.018f, 0.018f, 0.016f, STEEL, L_METAL);
    // the bar, round at the nose, and the chain running over it
    g.box(0, -0.010f, 0.310f, 0.0055f, 0.036f, 0.270f, V(0.60f, 0.61f, 0.65f), L_METAL, 0.2f); { vec3 m = g.P(0, -0.010f, 0.580f); const float s = g.sc; const Ring q[] = { { -0.0054f * s, 0, 0.0355f * s, 0.0355f * s }, { 0.0054f * s, 0, 0.0355f * s, 0.0355f * s } }; loft(m, g.F, g.U, g.R, q, 2, V(0.60f, 0.61f, 0.65f), L_METAL, 5, 16); const Ring n[] = { { -0.0062f * s, 0, 0.007f * s, 0.007f * s }, { 0.0062f * s, 0, 0.007f * s, 0.007f * s } }; loft(m, g.F, g.U, g.R, n, 2, BLACK, L_METAL, 5, 8); }
    { const float r = 0.040f, L = 0.50f, z0 = 0.080f, arc = PI * r, tot = 2 * L + arc; const int N = 40; float run = fmodf(P.aliveT * (2 + 28 * rv), 1.0f) * (tot / N) * 2;
      for (int i = 0; i < N; i++) { float u = fmodf(i * tot / N + run, tot), y, z; vec3 t, n; if (u < L) { y = r; z = z0 + u; t = g.F; n = g.U; } else if (u < L + arc) { float a = (u - L) / r; y = cosf(a) * r; z = z0 + L + sinf(a) * r; n = g.U * cosf(a) + g.F * sinf(a); t = g.F * cosf(a) - g.U * sinf(a); } else { y = -r; z = z0 + L - (u - L - arc); t = -g.F; n = -g.U; }
          vec3 p = g.P(0, -0.010f + y, z); const float s = g.sc; obox(p, g.R * (0.0075f * s), n * (0.0048f * s), t * (0.0095f * s), i & 1 ? STEEL : BLACK, L_METAL, 6); if (i & 1) { vec3 q = p + n * (0.0085f * s); obox(q, g.R * (0.0065f * s), n * (0.0042f * s) + t * (0.002f * s), t * (0.0050f * s), BRIGHT, L_METAL, 6); } } }   // links, and a cutter on every other one
    if (S.kills > 0) { g.box(0.0062f, -0.012f, 0.40f, 0.0012f, 0.026f, 0.150f, V(0.42f, 0.02f, 0.03f), L_GRIP); g.box(-0.0062f, -0.016f, 0.47f, 0.0012f, 0.022f, 0.090f, V(0.36f, 0.01f, 0.02f), L_GRIP); }   // blood on the bar
    g.wire({ { -0.064f, -0.060f, 0.000f, 0.011f, 0.011f }, { -0.078f, 0.020f, 0.000f, 0.012f, 0.012f }, { -0.058f, 0.105f, 0.000f, 0.013f, 0.013f }, { 0.0f, 0.120f, 0.000f, 0.013f, 0.013f }, { 0.050f, 0.105f, 0.000f, 0.012f, 0.012f }, { 0.060f, 0.040f, 0.000f, 0.011f, 0.011f } }, g.F, BLACK, L_GRIP, 10);   // the handle that wraps over it
    g.wire({ { -0.052f, 0.050f, 0.062f, 0.008f, 0.005f }, { -0.040f, 0.092f, 0.072f, 0.008f, 0.005f }, { 0.030f, 0.092f, 0.072f, 0.008f, 0.005f }, { 0.042f, 0.045f, 0.058f, 0.008f, 0.005f } }, g.F, BLACK, L_PAINT, 8);   // hand guard
    g.wire({ { 0, 0.030f, -0.185f, 0.016f, 0.016f }, { 0, 0.028f, -0.240f, 0.015f, 0.018f }, { 0, -0.010f, -0.290f, 0.015f, 0.018f }, { 0, -0.065f, -0.285f, 0.015f, 0.016f }, { 0, -0.078f, -0.200f, 0.022f, 0.010f }, { 0, -0.070f, -0.150f, 0.022f, 0.010f } }, g.R, BLACK, L_GRIP, 10);   // rear handle
    fist(g.P(0, 0.020f, -0.246f), g.F * 0.85f + g.U * 0.5f, g.R * 0.6f + g.U * 0.8f - g.F * 0.2f, -1, 0.018f * g.sc, 0.92f, MY_GLOVE); sleeve(g.P(0.058f, 0.030f, -0.300f), g.P(0.34f, -0.40f, -0.78f), g.R, 0.92f);
    fist(g.P(-0.074f, -0.004f, 0.0f), g.U, -g.R * 0.85f - g.F * 0.5f, 1, 0.014f * g.sc, 0.92f, MY_GLOVE); sleeve(g.P(-0.118f, -0.034f, -0.040f), g.P(-0.28f, -0.66f, -0.34f), g.F, 0.92f);   // (down the side of the handle, out of the way of the bar)
    if (rv > 0.3f && rnd() < rv) bill(g.P(0.05f, 0.07f, -0.14f), 0.02f + rnd(0, 0.02f), V(0.6f, 0.6f, 0.62f), c.r, c.u);   // exhaust
    if (cutting > 0 && rnd() < 0.5f) bill(g.P(0, 0.03f, 0.25f + rnd(0, 0.35f)), 0.008f + rnd(0, 0.01f), V(2.0f, 1.6f, 0.7f), c.r, c.u);   // sparks off the chain
}
// what's in your hands (drawn last, over everything). c.eye is the origin here
static void drawGun(const Cam& c) {
    const int w = P.weapon; if ((w == W_RIFLE && P.zoom > 0.6f) || (P.dead && P.deadT > 0.1f)) return;
    static float vis = 1; vis += ((P.pos.y - meshH(P.pos.x, P.pos.z) > 6 ? 1.0f : sunAt(P.pos.x, P.pos.z)) - vis) * 0.18f; const Body body(vis);   // (in under the trees the gun goes dark with you)
    const float z = P.zoom, rec = P.recoil, spd = tmin(1.0f, len(P.vel) / 30), bob = P.ground ? sinf(P.aliveT * 9) * 0.002f * spd : 0, sw = P.switchT > 0 ? P.switchT / 0.22f : 0;
    if (w == W_RIFLE) {
        float bolt = P.boltT > 0 ? sinf(tmax(0.0f, 1 - P.boltT / BOLT_T) * PI) : 0, rel = tmax(P.reloadT > 0 ? sinf(tmin(1.0f, (RELOAD_T - P.reloadT) / RELOAD_T) * PI) : 0, sw), sway = sinf(P.aliveT * 1.7f) * 0.006f + bob;
        vec3 gF = norm(c.f + c.u * (rec * 0.18f + bolt * 0.05f) - c.r * (rel * 0.3f)), gR = norm(cross(c.u, gF)), gU = cross(gF, gR); gR = norm(gR * cosf(bolt * 0.35f + rel * 0.5f) + gU * sinf(bolt * 0.35f + rel * 0.5f)); gU = cross(gF, gR);
        drawRifle({ c.eye + c.r * (0.19f - z * 0.19f + sway) + c.u * (-0.17f + z * 0.10f - rel * 0.12f + sway * 0.5f) + c.f * (0.47f - rec * 0.08f), gR, gU, gF, 1 }, bolt, rel); return;
    }
    const float rel = P.reloadT > 0 && WD[w].reload > 0 ? sinf(tmin(1.0f, (WD[w].reload - P.reloadT) / WD[w].reload) * PI) : 0, sway = sinf(P.aliveT * 1.7f) * 0.006f * (1 - z) + bob;
    vec3 gF = norm(c.f + c.u * (rec * 0.12f) - c.r * (rel * 0.25f)), gR = norm(cross(c.u, gF)), gU = cross(gF, gR); auto at = [&](float x, float y, float d) { return c.eye + c.r * x + c.u * y + c.f * d; };
    if (w == W_MINI) { float j = P.mgSpin > 0.9f && P.boltT > 0 ? 0.004f : 0.0f; drawMinigun({ at(0.2f - z * 0.12f + sway + rnd(-j, j), -0.19f + z * 0.07f - rel * 0.12f - sw * 0.3f + rnd(-j, j), 0.36f - rec * 0.04f), gR, gU, gF, 0.72f }, c); }
    else if (w == W_RPG) drawLauncher({ at(0.2f - z * 0.14f + sway, -0.13f + z * 0.06f - rel * 0.14f - sw * 0.3f, 0.12f - rec * 0.1f), gR, gU, gF, 1 }, rel);
    else if (w == W_FLAME) { float j = P.flameOn || P.recoil > 0.1f ? 0.004f : 0; drawFlamer({ at(0.2f + sway + rnd(-j, j), -0.17f - sw * 0.3f + rnd(-j, j), 0.44f - rec * 0.05f), gR, gU, gF, 1 }, c); }
    else if (w == W_SAW) { float rv = P.sawRev, j = 0.002f + 0.006f * rv, cut = rv > 0.55f ? 1.0f : 0.0f;
        gF = norm(gF + c.u * 0.24f - c.r * 0.34f); gR = norm(cross(c.u, gF)); gU = cross(gF, gR); drawChainsaw({ at(0.23f + sway + rnd(-j, j), -0.25f - sw * 0.35f + rnd(-j, j) + cut * 0.03f, 0.42f + cut * 0.07f), gR, gU, gF, 0.72f }, c, cut); }   // held across you, so you see the bar
}
