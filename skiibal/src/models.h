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
static Rig footRig(const FootRig& f, float sc, int seg) { const Rig r = { f.o, f.R, f.U, f.F, sc, seg }; return r; }
// a leg from the hip down into a boot, wherever that boot is, bending at the knee. Returns the knee
static vec3 leg(vec3 hip, vec3 up, const Rig& ft, vec3 hint, vec3 col) {
    const float k = ft.sc; const vec3 an = ft.P(0, 0.29f, 0.012f), kn = elbowAt(hip, an, 0.40f * k, 0.28f * k, hint), d = norm(an - kn), th = norm(kn - hip), in = d - th;   // (three rings round the knee, the middle one drawn in, so it bends instead of folding)
    const vec3 hu = norm(mix(up, th * -1.0f, smooth(0.25f, 0.8f, 1 + dot(up, th))));   // (a leg swung up starts along itself, not with a corner at the hip)
    const Knot a[] = { { hip + hu * (0.125f * k), 0.012f * k, 0.014f * k }, { hip + hu * (0.108f * k), 0.052f * k, 0.060f * k }, { hip + hu * (0.06f * k), 0.088f * k, 0.10f * k }, { hip - hu * (0.02f * k), 0.108f * k, 0.122f * k }, { mix(hip, kn, 0.5f), 0.102f * k, 0.108f * k }, { kn - th * (0.110f * k), 0.092f * k, 0.099f * k }, { kn - th * (0.062f * k) + d * (0.007f * k), 0.087f * k, 0.094f * k }, { kn + in * (0.0275f * k), 0.085f * k, 0.092f * k }, { kn + d * (0.062f * k) - th * (0.007f * k), 0.084f * k, 0.091f * k }, { kn + d * (0.105f * k), 0.084f * k, 0.091f * k }, { mix(kn, an, 0.50f), 0.086f * k, 0.092f * k }, { an - d * (0.02f * k), 0.096f * k, 0.104f * k }, { an + d * (0.035f * k), 0.084f * k, 0.092f * k } };
    // the rings are laid out across the way the knee bends: across the boot, a leg swung out sideways would go flat as a board
    vec3 ax = cross(d, th); const float bend = len(ax); if (bend > 1e-3f) ax = ax * ((dot(ax, ft.R) < 0 ? -1.0f : 1.0f) / bend);
    limb(a, 13, norm(mix(ft.R, ax, smooth(0.10f, 0.45f, bend))), col, L_CLOTH, 1.8f / k, ft.seg); return kn;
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
static void head(const Rig& g, float c, int hat, vec3 hc, vec3 wrap, vec3 skin, vec3 lens, bool fine, bool gog = true) {   // gog: goggles on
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
    if (gog) g.limb({ { 0, Y(1.640f), z, 0.103f, 0.119f }, { 0, Y(1.645f), z, 0.107f, 0.123f }, { 0, Y(1.685f), z, 0.108f, 0.124f } }, g.R, V(0.10f, 0.10f, 0.12f), L_CLOTH, 3);   // the strap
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
    if (gog) goggles(g, Y(1.660f), lens, hat == HAT_HOOD ? 0.022f : 0.004f, 0.032f);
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
static void drawYeti(const Rig& g, const Rig& hg, const EPose& q, const Enemy& e, float c, bool fine) {
    const vec3 fur = e.jacket, hide = V(0.36f, 0.42f, 0.55f), horn = V(0.80f, 0.72f, 0.56f), claw = V(0.20f, 0.19f, 0.20f); const float k = g.sc;
    for (int s = -1; s <= 1; s += 2) {   // he runs
        const Rig ft = footRig(q.ft[s > 0], k, g.seg); const vec3 hip = q.hip + q.bR * (0.135f * s * k) - q.U * (0.06f * k), an = ft.P(0, 0.14f, 0), kn = elbowAt(hip, an, 0.38f * k, 0.37f * k, q.bF + q.bR * (0.35f * s));
        const Knot lg[] = { { hip + q.U * (0.08f * k), 0.13f * k, 0.15f * k }, { mix(hip, kn, 0.25f), 0.160f * k, 0.175f * k }, { kn, 0.130f * k, 0.140f * k }, { mix(kn, an, 0.6f), 0.112f * k, 0.122f * k }, { an - ft.U * (0.02f * k), 0.128f * k, 0.142f * k }, { an - ft.U * (0.07f * k), 0.05f * k, 0.05f * k } }; limb(lg, 6, ft.R, e.pants, L_FUR, 1.8f / k, g.seg);
        ft.limb({ { 0, 0.055f, -0.14f, 0.03f, 0.02f }, { 0, 0.060f, -0.10f, 0.075f, 0.050f }, { 0.006f * s, 0.066f, 0.08f, 0.108f, 0.058f }, { 0.012f * s, 0.050f, 0.24f, 0.114f, 0.044f }, { 0.012f * s, 0.040f, 0.30f, 0.090f, 0.024f } }, ft.R, hide, L_GRIP, 2);
        for (int i = -1; i <= 1; i++) spike(ft.P(0.012f * s + i * 0.066f, 0.052f, 0.275f), ft.P(0.016f * s + i * 0.074f, 0.018f, 0.375f), 0.021f * k, ft.R, claw, L_FLAT);
        if (fine) tufts(ft, 0.19f, 0.0f, 0.118f, 0.130f, 0.12f, 9, e.pants, 7 + s);
    }
    g.limb({ { 0, 0.66f - c, -0.02f, 0.05f, 0.05f }, { 0, 0.71f - c, -0.03f, 0.225f, 0.190f }, { 0, 0.88f - c, -0.01f, 0.290f, 0.240f }, { 0, 1.08f - c, 0.030f, 0.325f, 0.258f }, { 0, 1.27f - c, 0.045f, 0.345f, 0.250f }, { 0, 1.42f - c, 0.030f, 0.285f, 0.215f }, { 0, 1.52f - c, 0.020f, 0.170f, 0.150f }, { 0, 1.56f - c, 0.02f, 0.03f, 0.03f } }, g.R, fur, L_FUR, 1.7f);
    g.limb({ { 0, 0.92f - c, 0.190f, 0.06f, 0.03f }, { 0, 1.02f - c, 0.232f, 0.130f, 0.060f }, { 0, 1.18f - c, 0.252f, 0.165f, 0.060f }, { 0, 1.30f - c, 0.235f, 0.130f, 0.050f }, { 0, 1.36f - c, 0.200f, 0.05f, 0.02f } }, g.R, hide * 1.1f, L_GRIP, 1.4f);   // bare chest
    if (fine) { tufts(g, 1.36f - c, 0.040f, 0.318f, 0.232f, 0.20f, 14, fur, 1); tufts(g, 1.10f - c, 0.028f, 0.326f, 0.258f, 0.19f, 15, fur * 0.95f, 2); tufts(g, 0.84f - c, -0.012f, 0.276f, 0.230f, 0.20f, 14, fur * 0.92f, 3); }
    // the head: sunk between his shoulders, heavy brow, short muzzle
    { const Rig& body = g; const Rig& g = hg; (void)body;
    g.limb({ { 0, 1.44f - c, 0.09f, 0.09f, 0.09f }, { 0, 1.50f - c, 0.10f, 0.150f, 0.140f }, { 0, 1.62f - c, 0.105f, 0.165f, 0.156f }, { 0, 1.73f - c, 0.090f, 0.138f, 0.138f }, { 0, 1.80f - c, 0.075f, 0.070f, 0.075f }, { 0, 1.82f - c, 0.07f, 0.01f, 0.01f } }, g.R, fur, L_FUR, 2);
    g.limb({ { 0, 1.600f - c, 0.175f, 0.128f, 0.118f }, { 0, 1.595f - c, 0.235f, 0.112f, 0.106f }, { 0, 1.568f - c, 0.290f, 0.082f, 0.068f }, { 0, 1.560f - c, 0.318f, 0.050f, 0.040f }, { 0, 1.560f - c, 0.324f, 0.01f, 0.01f } }, g.R, hide, L_GRIP, 2);
    g.limb({ { -0.128f, 1.645f - c, 0.190f, 0.022f, 0.022f }, { -0.070f, 1.678f - c, 0.262f, 0.034f, 0.032f }, { 0, 1.664f - c, 0.280f, 0.030f, 0.030f }, { 0.070f, 1.678f - c, 0.262f, 0.034f, 0.032f }, { 0.128f, 1.645f - c, 0.190f, 0.022f, 0.022f } }, g.U, fur * 0.9f, L_FUR, 3);
    const float roar = e.windT > 0 || e.mode >= 1 || e.an.slam > 0 ? 1.0f : 0.35f + 0.12f * sinf(e.an.gait); g.limb({ { 0, 1.530f - c - 0.020f * roar, 0.262f, 0.050f, 0.012f + 0.024f * roar }, { 0, 1.528f - c - 0.020f * roar, 0.318f, 0.044f, 0.008f + 0.020f * roar }, { 0, 1.528f - c - 0.02f * roar, 0.324f, 0.01f, 0.01f } }, g.R, V(0.14f, 0.03f, 0.04f), L_GRIP, 2);
    for (int s = -1; s <= 1; s += 2) {
        g.box(s * 0.050f, 1.634f - c, 0.286f, 0.017f, 0.011f, 0.008f, V(0.95f, 0.16f, 0.06f)); g.box(s * 0.021f, 1.588f - c, 0.319f, 0.010f, 0.007f, 0.006f, V(0.08f, 0.07f, 0.09f), L_GRIP);
        spike(g.P(s * 0.036f, 1.546f - c, 0.320f), g.P(s * 0.038f, 1.496f - c, 0.326f), 0.011f * k, g.R, V(0.92f, 0.88f, 0.76f), L_FLAT); spike(g.P(s * 0.046f, 1.496f - c - 0.03f * roar, 0.308f), g.P(s * 0.050f, 1.548f - c - 0.02f * roar, 0.322f), 0.012f * k, g.R, V(0.92f, 0.88f, 0.76f), L_FLAT);   // fangs
        g.limb({ { 0.108f * s, 1.715f - c, 0.085f, 0.044f, 0.044f }, { 0.190f * s, 1.765f - c, 0.070f, 0.038f, 0.038f }, { 0.262f * s, 1.845f - c, 0.085f, 0.028f, 0.028f }, { 0.275f * s, 1.935f - c, 0.140f, 0.016f, 0.016f }, { 0.255f * s, 1.990f - c, 0.190f, 0.002f, 0.002f } }, g.U, horn, L_BARK, 2.5f, 1, 7);
    } }
    // arms down past his knees, pumping against his legs as he runs; reaching for you in a charge; or a boulder of snow over his head
    const float run = tmin(1.0f, len(flatv(e.vel)) / 10), sw = sinf(e.an.gait) * run * (e.mode == 2 ? 1.3f : 1.0f), lift = e.mode == 2 ? 0.30f : 0.0f;
    vec3 hL = g.P(-0.48f, 0.66f - c + lift + 0.14f * fabsf(sw), 0.26f + lift * 0.9f + 0.40f * sw), hR = g.P(0.48f, 0.66f - c + lift + 0.14f * fabsf(sw), 0.26f + lift * 0.9f - 0.40f * sw);
    if (e.mode == 3) { hL = g.P(-0.62f, 0.85f - c, -0.30f); hR = g.P(0.62f, 0.85f - c, -0.30f); } else if (e.mode == 4) { hL = g.P(-0.16f, 2.10f - c, 0.12f); hR = g.P(0.16f, 2.10f - c, 0.12f); }   // squatting, then both fists up
    if (e.an.slam > 0) { const float a = smooth(0, 0.35f, e.an.slam); hL = mix(hL, g.P(-0.26f, 0.72f - c, 0.62f), a); hR = mix(hR, g.P(0.26f, 0.72f - c, 0.62f), a); }                                    // and down
    if (e.an.fol > 0 && e.windT <= 0) { const float a = 1 - e.an.fol / 0.5f, d = smooth(0, 0.4f, a), b = smooth(0.45f, 1, a); const float y = lerpf(2.1f, 0.90f, d), z = -0.35f + 1.0f * d; hL = mix(g.P(-0.24f, y - c, z), hL, b); hR = mix(g.P(0.24f, y - c, z), hR, b); }   // heaved over the top
    if (e.windT > 0) { const float q = clampf(1 - e.windT, 0, 1), s = smooth(0, 0.7f, q); hR = mix(hR, g.P(0.30f, 2.1f, -0.35f), s); hL = mix(hL, g.P(-0.30f, 2.1f, -0.35f), s); ball((hL + hR) * 0.5f + g.U * (0.1f * k), 0.30f * k, V(0.93f, 0.95f, 0.98f), L_POWDER, 0.6f, 10); }
    for (int s = 0; s < 2; s++) {
        const float sd = s ? 1.0f : -1.0f; vec3 sh = g.P(0.30f * sd, 1.33f - c, 0.03f), h = s ? hR : hL, el = elbowAt(sh, h, 0.44f * k, 0.44f * k, g.R * (sd * 0.9f) - g.F * 0.6f), f = norm(h - el);
        const Knot a[] = { { g.P(0.16f * sd, 1.34f - c, 0.03f), 0.12f * k, 0.13f * k }, { sh, 0.150f * k, 0.158f * k }, { mix(sh, el, 0.5f), 0.124f * k, 0.128f * k }, { el, 0.102f * k, 0.106f * k }, { mix(el, h, 0.45f), 0.120f * k, 0.122f * k }, { h - f * (0.05f * k), 0.090f * k, 0.090f * k }, { h, 0.04f * k, 0.04f * k } }; limb(a, 7, g.F, fur, L_FUR, 1.8f / k, g.seg);
        const Knot hd[] = { { h - f * (0.07f * k), 0.060f * k, 0.056f * k }, { h + f * (0.03f * k), 0.088f * k, 0.060f * k }, { h + f * (0.12f * k), 0.082f * k, 0.050f * k }, { h + f * (0.17f * k), 0.040f * k, 0.025f * k } }; limb(hd, 4, g.R, hide, L_GRIP, 2 / k, g.seg);
        for (int i = 0; i < 4; i++) { vec3 b = h + f * (0.13f * k) + g.R * ((i - 1.5f) * 0.044f * k); spike(b, b + f * (0.105f * k) + g.F * (0.03f * k), 0.018f * k, g.R, claw, L_FLAT); }
    }
    if (e.elite) { const vec3 gold = V(0.98f, 0.70f, 0.24f); for (int s = -3; s <= 3; s++) spike(g.P(s * 0.085f, 1.50f - c - 0.018f * s * s, -0.08f), g.P(s * 0.115f, 1.72f - c - 0.025f * s * s, -0.20f), 0.030f * k, g.R, gold, L_METAL, 7); ringBand(g, 0.82f - c, -0.015f, 0.290f, 0.242f, 0.035f, gold, L_METAL); }
}
static void cape(const Rig& g, float c, float t, float spd, vec3 col, vec3 lining) {   // spd 0..1: how much wind there is under it
    vec3 p[6][5]; for (int j = 0; j < 6; j++) for (int i = 0; i < 5; i++) { float u = i / 2.0f - 1, v = j / 5.0f, wv_ = (sinf(t * (7 + 6 * spd) - v * 5 + u * 2) * 0.07f + sinf(t * 4.3f + u * 3) * 0.05f) * v * (1 + spd); p[j][i] = g.P(u * (0.21f + 0.20f * v), 1.41f - c - (0.98f - 0.42f * spd * v) * v + 0.5f * wv_ * spd, -0.085f - (0.30f * v + 0.50f * spd) * v + 0.06f * u * u * (1 - v) + wv_); }
    for (int j = 0; j < 5; j++) for (int i = 0; i < 4; i++) { vec3 n = norm(cross(p[j][i + 1] - p[j][i], p[j + 1][i] - p[j][i])); if (dot(n, g.F) > 0) n = -n; vec3 cc = j == 4 ? lining : col; const int L = j == 4 ? L_FUR : L_CLOTH;
        auto mk = [&](int a, int b) { vec3 k = lightN(n, cc); return mkv(p[a][b], a * 0.35f, b * 0.35f, L, k, g_kind == K_BODY ? g_vis : 1, n, g_kind); }; quadv(mk(j, i), mk(j, i + 1), mk(j + 1, i + 1), mk(j + 1, i)); }
}

// ---------------------------------------------------------------- everyone who comes after you
static void drawRare(const Enemy& e);   // models_rare.h
static void drawFoe(const Enemy& e);    // models_foe2.h, and the rest of these in models_foe.h
static void foeSkis(const Rig* f, const Enemy& e, bool fine); static vec3 foeBoot(int t); static int foeCloth(const Enemy& e); static bool foeBare(int t); static int foeHat(int t); static bool foePoles(const Enemy& e); static bool foeArmless(const Enemy& e, int hand); static void bareFace(const Rig& g, float c, vec3 brow, bool cross_);
static void foeDress(const Rig& g, const Rig& h, const EPose& q, const Rig* ftr, const vec3* knee, const Enemy& e, float c, bool fine); static void foeHands(const Rig& g, const EPose& q, const Enemy& e, float c, vec3* h); static void foeHold(const Rig& g, const EPose& q, const Enemy& e, float c, const vec3* h, int ti, bool fine);
static void drawGinger(const Rig& g, const Rig& h, const EPose& q, const Enemy& e, float c, bool fine); static void drawKrampus(const Rig& g, const Rig& hg, const EPose& q, const Enemy& e, float c, bool fine);
static vec3 foeGlove(const Enemy& e, vec3 skin) { switch (e.type) { case F_OWNER: case F_SKATER: return skin; case F_ELF: case F_DRUMMER: return V(0.90f, 0.90f, 0.90f); case F_MIRROR: return V(0.70f, 0.76f, 0.86f); case F_LUMBER: case F_FISHER: case F_CLIMBER: return V(0.42f, 0.30f, 0.18f); case F_CHAMP: return e.jacket * 0.8f; default: return V(0.15f, 0.15f, 0.18f); } }
static void drawEnemy(const Enemy& e0) {
    Enemy e = e0; const bool foe = isFoe(e.type); if (isMetal(e.type)) e.flinch = 0;   // (sheet metal doesn't blush)
    if (e.burnT > 0) { float k = 0.25f + 0.75f * clampf(e.burnT / 1.15f, 0, 1); e.jacket = mix(V(0.06f, 0.05f, 0.04f), e.jacket, k); e.pants = mix(V(0.06f, 0.05f, 0.04f), e.pants, k); e.hat = mix(V(0.06f, 0.05f, 0.04f), e.hat, k); }
    if (e.flinch > 0) e.jacket = mix(e.jacket, V(0.8f, 0.05f, 0.05f), e.flinch * 0.5f);
    if (ownBody(e.type)) { const Body body(offGround(e.type) ? 1.0f : sunAt(e.pos.x, e.pos.z)); if (foe) drawFoe(e); else drawRare(e); return; }
    const EPose q = enemyPose(e); const float sc = enScale(e.type), c = q.c; const vec3 F = q.F, R = q.R, U = q.U, Y = V(0, 1, 0);   // (anim.h: the hips up, his head and his feet each go their own way)
    const float dist = len(e.pos - g_deye); const bool fine = dist < 38 * sc; const Rig g = { q.o, R, U, F, sc, dist < 22 * sc ? 10 : dist < 60 * sc ? 7 : 5 }, hg = { q.hO, q.hR, q.hU, q.hF, sc, g.seg };
    const Body body(sunAt(e.pos.x, e.pos.z));
    // on fire he lights the snow around him; after dark everybody wears a lamp (yetis just have the eyes), so you always see them coming
    if (e.burnT > 0) addLight(g.P(0, 1.2f, 0), isBoss(e.type) ? 16.0f : 11.0f, V(1.3f, 0.62f, 0.18f) * ((1 + 0.2f * sinf(e.anim * 37)) * T_LAMPX * (0.4f + 0.6f * g_lamps)));
    if (e.type == F_KRAMPUS) { drawKrampus(g, hg, q, e, c, fine); return; }
    if (e.type == F_GINGER) { if (g_lamps > 0.05f) addLight(hg.P(0, 1.6f, 1.2f), 7, V(1.2f, 0.9f, 0.6f) * (0.7f * g_lamps * T_LAMPX)); if (e.elite) ringBand(g, 0.90f - c, 0, 0.222f, 0.090f, 0.026f, V(0.98f, 0.70f, 0.24f), L_METAL); drawGinger(g, hg, q, e, c, fine); return; }
    if (g_lamps > 0.05f && e.alive && e.type != F_CHAMP && !(e.type == F_CLIMBER && e.st == 0)) { bool yeti = e.type == E_YETI, bad = g_atWar; vec3 lc = yeti ? V(2.6f, 0.35f, 0.15f) : bad ? V(2.7f, 1.0f, 0.45f) : V(2.2f, 2.3f, 2.6f), at = hg.P(0, 1.755f - c, 0.225f); Shine sh(0);
        if (yeti) for (int s = -1; s <= 1; s += 2) hg.box(s * 0.05f, 1.634f - c, 0.290f, 0.022f, 0.015f, 0.010f, lc); else obox(at, hg.R * (0.036f * sc), hg.U * (0.030f * sc), hg.F * (0.03f * sc), lc);
        addLight(at + hg.F * (1.6f * sc) - hg.U * (0.6f * sc), 8 * sc, lc * (0.30f * g_lamps * T_LAMPX)); }
    if (e.type == E_YETI) { drawYeti(g, hg, q, e, c, fine); return; }

    const vec3 gold = V(0.98f, 0.70f, 0.24f), steel = V(0.52f, 0.54f, 0.58f), black = V(0.11f, 0.11f, 0.13f), white = V(0.92f, 0.93f, 0.94f), skin = e.burnT > 0 ? V(0.45f, 0.24f, 0.17f) : V(0.86f, 0.62f, 0.50f);
    const bool puffy = (e.type == E_SKIER && (e.id & 1)) || e.type == E_LOBBER; const int jl = foe ? foeCloth(e) : puffy ? L_PUFF : e.type == E_KING || e.type == E_SNIPER ? L_FUR : L_CLOTH; const vec3 yoke = foe ? dark(e.jacket, e.type == F_MIRROR || e.type == F_CHAMP ? 1.0f : 0.80f) : e.type == E_RAMMER ? V(0.16f, 0.16f, 0.18f) : e.type == E_BLOCKER || e.type == E_KING ? e.jacket : puffy ? dark(e.jacket, 0.55f) : mix(e.hat, black, 0.25f);
    // on his feet
    const Rig ftr[2] = { footRig(q.ft[0], sc, g.seg), footRig(q.ft[1], sc, g.seg) }; vec3 knee[2];
    if (e.type == F_SURFER) { const Rig b = footRig(q.brd, 1, g.seg);   // a longboard, pointed at both ends, with a stringer and one fin
        b.limb({ { 0, 0.22f, -1.24f, 0.01f, 0.008f }, { 0, 0.14f, -1.10f, 0.105f, 0.014f }, { 0, 0.055f, -0.80f, 0.200f, 0.022f }, { 0, 0.038f, -0.2f, 0.250f, 0.028f }, { 0, 0.038f, 0.35f, 0.245f, 0.028f }, { 0, 0.060f, 0.90f, 0.185f, 0.022f }, { 0, 0.17f, 1.22f, 0.085f, 0.014f }, { 0, 0.27f, 1.40f, 0.01f, 0.008f } }, b.R, V(0.96f, 0.93f, 0.82f), L_PAINT, 1.4f, 0.6f, 9);
        b.limb({ { 0, 0.075f, -0.80f, 0.02f, 0.006f }, { 0, 0.066f, -0.2f, 0.028f, 0.006f }, { 0, 0.066f, 0.35f, 0.028f, 0.006f }, { 0, 0.080f, 0.90f, 0.02f, 0.006f } }, b.R, e.pants, L_PAINT, 2, 0.4f, 4); for (int s = -1; s <= 1; s += 2) b.limb({ { 0.12f * s, 0.066f, -0.55f, 0.015f, 0.006f }, { 0.155f * s, 0.062f, 0.1f, 0.022f, 0.006f }, { 0.11f * s, 0.068f, 0.75f, 0.015f, 0.006f } }, b.R, e.jacket, L_PAINT, 2, 0.4f, 4); }
    else if (foe) foeSkis(ftr, e, fine);
    else if (e.type == E_BOARD) { const Rig b = footRig(q.brd, 1, g.seg); const vec3 hr = b.R;
        b.limb({ { 0, 0.13f, -0.84f, 0.06f, 0.008f }, { 0, 0.085f, -0.78f, 0.120f, 0.012f }, { 0, 0.040f, -0.62f, 0.148f, 0.014f }, { 0, 0.036f, 0, 0.122f, 0.016f }, { 0, 0.040f, 0.62f, 0.148f, 0.014f }, { 0, 0.085f, 0.78f, 0.120f, 0.012f }, { 0, 0.13f, 0.84f, 0.06f, 0.008f } }, hr, V(0.16f, 0.70f, 0.34f), L_PAINT, 1.4f, 0.4f, 6);
        if (fine) { b.limb({ { 0, 0.050f, -0.60f, 0.05f, 0.008f }, { 0, 0.048f, 0, 0.022f, 0.010f }, { 0, 0.050f, 0.60f, 0.05f, 0.008f } }, hr, V(0.95f, 0.86f, 0.25f), L_PAINT, 2, 0.4f, 4); for (int s = -1; s <= 1; s += 2) b.box(0, 0.075f, 0.24f * s, 0.10f, 0.022f, 0.06f, black, L_GRIP); } }
    else { vec3 top = e.type == E_RAMMER ? V(0.75f, 0.10f, 0.08f) : e.type == E_SNIPER ? V(0.80f, 0.83f, 0.86f) : e.type == E_KING ? V(0.40f, 0.05f, 0.09f) : mix(e.hat, black, 0.35f); for (int i = 0; i < 2; i++) ski(ftr[i], 0, top, e.type == E_KING ? gold : white, e.type == E_SNIPER ? V(0.6f, 0.64f, 0.68f) : V(0.92f, 0.76f, 0.16f), fine); }
    for (int i = 0; i < 2; i++) { const float s = i ? 1.0f : -1.0f; boot(ftr[i], 0, foe ? foeBoot(e.type) : e.type == E_SNIPER ? V(0.70f, 0.72f, 0.75f) : V(0.20f, 0.20f, 0.23f), e.hat, fine);
        knee[i] = leg(q.hip + q.bR * (0.095f * s * sc) - U * (0.03f * sc), U, ftr[i], q.bF + Y * 0.15f + q.bR * (0.12f * s - e.an.ln.x * 0.8f), e.pants); }
    torso(g, c, e.jacket, yoke, jl, fine && e.type != E_KING && e.type != E_SNIPER && !(foe && jl != L_PUFF));
    // his head
    { const Rig& body = g; const Rig& g = hg; const vec3 R = hg.R; (void)body; const vec3 orange = V(0.95f, 0.46f, 0.10f), lens = e.type == E_BOARD ? V(0.18f, 0.42f, 0.55f) : e.type == E_RAMMER || e.type == E_SNIPER ? V(0.10f, 0.11f, 0.14f) : orange; const bool armoured = e.elite && e.armor > 0 && !foe;
      if (foe) { const bool bare = foeBare(e.type); const int hk = foeHat(e.type); const vec3 brow = e.type == F_FISHER ? V(0.62f, 0.60f, 0.57f) : e.type == F_CHAMP ? V(0.8f, 0.9f, 1.0f) : V(0.24f, 0.15f, 0.09f), face = e.type == F_CHAMP ? e.jacket : e.type == F_CLIMBER ? V(0.62f, 0.70f, 0.78f) : skin;
          const vec3 ln = e.type == F_MIRROR ? V(0.95f, 1.0f, 1.1f) : e.type == F_TWIN ? (e.st ? V(2.4f, 1.6f, 0.4f) : V(0.10f, 0.11f, 0.14f)) : e.type == F_BIATH || e.type == F_JUMPER ? V(0.18f, 0.42f, 0.55f) : e.type == F_CLIMBER ? V(0.30f, 0.36f, 0.40f) : orange;
          head(g, c, hk, e.hat, bare && e.type != F_FISHER ? face : dark(e.jacket, 0.6f), face, ln, fine, !bare); if (bare) bareFace(g, c, brow, e.type != F_SKATER); }
      else if (e.type == E_KING) {
          head(g, c, HAT_NONE, e.hat, e.jacket, skin, V(0.16f, 0.14f, 0.18f), fine);
          g.limb({ { 0, 1.625f - c, 0.150f, 0.070f, 0.030f }, { 0, 1.575f - c, 0.185f, 0.092f, 0.044f }, { 0, 1.50f - c, 0.200f, 0.090f, 0.044f }, { 0, 1.40f - c, 0.215f, 0.060f, 0.032f }, { 0, 1.32f - c, 0.222f, 0.012f, 0.010f } }, R, V(0.86f, 0.86f, 0.85f), L_FUR, 3);   // beard
          g.limb({ { 0, 1.69f - c, 0.072f, 0.112f, 0.128f }, { 0, 1.75f - c, 0.068f, 0.106f, 0.120f }, { 0, 1.79f - c, 0.064f, 0.060f, 0.070f }, { 0, 1.80f - c, 0.06f, 0.01f, 0.01f } }, R, V(0.78f, 0.78f, 0.78f), L_FUR, 3);   // hair
          ringBand(g, 1.755f - c, 0.068f, 0.122f, 0.138f, 0.030f, gold, L_METAL);
          for (int i = 0; i < 8; i++) { float a = i * PI / 4; vec3 b = g.P(cosf(a) * 0.118f, 1.775f - c, 0.068f + sinf(a) * 0.134f), t = g.P(cosf(a) * 0.142f, (i & 1 ? 1.865f : 1.915f) - c, 0.068f + sinf(a) * 0.160f); spike(b, t, 0.026f * sc, R, gold, L_METAL, 5); if (fine && !(i & 1)) ball(t, 0.014f * sc, V(0.75f, 0.06f, 0.10f), L_FLAT, 1, 6); }
      } else if (armoured) {   // a steel helm with a gold crest
          head(g, c, HAT_NONE, steel, dark(e.jacket, 0.5f), skin, lens, fine);
          g.limb({ { 0, 1.690f - c, 0.073f, 0.108f, 0.122f }, { 0, 1.685f - c, 0.070f, 0.136f, 0.152f }, { 0, 1.70f - c, 0.070f, 0.132f, 0.148f }, { 0, 1.78f - c, 0.064f, 0.116f, 0.132f }, { 0, 1.845f - c, 0.060f, 0.066f, 0.078f }, { 0, 1.866f - c, 0.058f, 0.008f, 0.008f } }, R, steel, L_METAL, 2.2f);
          g.limb({ { 0, 1.73f - c, 0.205f, 0.010f, 0.010f }, { 0, 1.85f - c, 0.160f, 0.014f, 0.034f }, { 0, 1.915f - c, 0.060f, 0.014f, 0.046f }, { 0, 1.86f - c, -0.060f, 0.014f, 0.040f }, { 0, 1.74f - c, -0.105f, 0.010f, 0.016f } }, R, gold, L_METAL, 3, 1, 6);
      } else head(g, c, e.type == E_BOARD ? HAT_HELMET : e.type == E_RAMMER ? HAT_FULL : e.type == E_SNIPER ? HAT_HOOD : e.type == E_BLOCKER || e.type == E_RIVAL ? HAT_HELMET : HAT_BEANIE, e.hat, e.type == E_SNIPER ? white : mix(e.jacket, black, 0.55f), skin, lens, fine); }
    // what makes each of them who he is
    if (foe) foeDress(g, hg, q, ftr, knee, e, c, fine);
    const float signY = 0.07f * sinf(e.anim * 5) * (g_atWar ? 1.0f : 0.3f);   // the blocker shakes his sign at you
    if (e.type == E_LOBBER) {   // a rucksack full of snowballs
        g.limb({ { 0, 0.86f - c, -0.17f, 0.10f, 0.05f }, { 0, 0.90f - c, -0.20f, 0.175f, 0.110f }, { 0, 1.10f - c, -0.21f, 0.190f, 0.125f }, { 0, 1.30f - c, -0.19f, 0.180f, 0.120f }, { 0, 1.34f - c, -0.185f, 0.150f, 0.100f }, { 0, 1.32f - c, -0.185f, 0.12f, 0.08f } }, R, V(0.40f, 0.31f, 0.21f), L_CLOTH, 2, 0.7f);
        for (int i = 0; i < 5; i++) ball(g.P((i % 3 - 1) * 0.085f, 1.355f - c + (i > 2 ? 0.055f : 0.0f), -0.185f + (i & 1 ? 0.03f : -0.03f)), 0.066f * sc, white, L_POWDER, 1, tmin(g.seg, 8));
        if (fine) for (int s = -1; s <= 1; s += 2) g.limb({ { s * 0.125f, 1.39f - c, -0.06f, 0.022f, 0.008f }, { s * 0.130f, 1.385f - c, 0.10f, 0.022f, 0.008f }, { s * 0.135f, 1.24f - c, 0.180f, 0.022f, 0.008f }, { s * 0.165f, 1.02f - c, 0.110f, 0.018f, 0.008f }, { s * 0.18f, 0.94f - c, -0.06f, 0.014f, 0.008f } }, R, V(0.20f, 0.16f, 0.12f), L_GRIP, 3, 0.6f, 5);
    }
    if (e.type == E_RAMMER) for (int s = -1; s <= 1; s += 2) {   // race armour: shoulder cups, a chest guard, knees
        g.limb({ { s * 0.16f, 1.405f - c, 0.050f, 0.040f, 0.060f }, { s * 0.235f, 1.405f - c, 0.050f, 0.040f, 0.100f }, { s * 0.300f, 1.345f - c, 0.050f, 0.034f, 0.096f }, { s * 0.325f, 1.270f - c, 0.050f, 0.012f, 0.060f } }, U, V(0.80f, 0.11f, 0.08f), L_PAINT, 2);
        { const Rig& f = ftr[s > 0]; const vec3 k = knee[s > 0] + f.F * 0.080f; const Knot kp[] = { { k + f.U * 0.085f - f.F * 0.030f, 0.040f, 0.014f }, { k, 0.060f, 0.020f }, { k - f.U * 0.095f - f.F * 0.025f, 0.040f, 0.014f } }; limb(kp, 3, f.R, V(0.80f, 0.11f, 0.08f), L_PAINT, 2, 7); }
        if (s > 0) g.limb({ { 0, 1.00f - c, 0.150f, 0.090f, 0.018f }, { 0, 1.09f - c, 0.172f, 0.140f, 0.022f }, { 0, 1.26f - c, 0.196f, 0.150f, 0.022f }, { 0, 1.33f - c, 0.180f, 0.090f, 0.016f } }, R, V(0.22f, 0.22f, 0.25f), L_PAINT, 2, 0.7f);
    }
    if (e.type == E_BLOCKER) {   // hi-vis with reflective bands, and a STOP board on a pole
        ringBand(g, 0.965f - c, 0.004f, 0.188f, 0.140f, 0.022f, V(0.88f, 0.90f, 0.86f), L_METAL); ringBand(g, 1.13f - c, 0.036f, 0.216f, 0.154f, 0.022f, V(0.88f, 0.90f, 0.86f), L_METAL);
        beam(g.P(0.34f, 0.55f + signY, 0.38f), g.P(0.34f, 2.72f + signY, 0.38f), 0.018f * sc, V(0.55f, 0.55f, 0.58f), L_METAL);
        const vec3 m = g.P(0.34f, 2.58f + signY, 0.40f); for (int q = 0; q < 2; q++) { const float r = (q ? 0.315f : 0.345f) * sc; vec3 at = m + F * ((q ? 0.012f : 0.006f) * sc), cc = q ? V(0.78f, 0.07f, 0.06f) : white, col = lightN(F, cc);
            for (int i = 0; i < 8; i++) { float a0 = (i + 0.5f) * PI / 4, a1 = (i + 1.5f) * PI / 4; auto pt = [&](float a) { return at + R * (cosf(a) * r) + U * (sinf(a) * r); }; wv(at, 0.5f, 0.5f, L_PAINT, col); wv(pt(a0), 0.5f + cosf(a0) * 0.5f, 0.5f + sinf(a0) * 0.5f, L_PAINT, col); wv(pt(a1), 0.5f + cosf(a1) * 0.5f, 0.5f + sinf(a1) * 0.5f, L_PAINT, col); } }
        static const char* L[4] = { "111100111001111", "111010010010010", "111101101101111", "111101111100100" };
        if (dist < 90) for (int q = 0; q < 4; q++) for (int i = 0; i < 15; i++) if (L[q][i] == '1') { const float px = 0.034f; float lx = -0.27f + q * 0.144f + (i % 3) * px + 0.02f, ly = 0.068f - (i / 3) * px; vec3 p = m + (F * 0.016f - R * lx + U * ly) * sc; vec3 a = R * (px * 0.5f * sc), b = U * (px * 0.5f * sc), n = lightN(F, white); wv(p - a - b, 0, 0, L_CLOTH, n); wv(p + a - b, 0, 0, L_CLOTH, n); wv(p + a + b, 0, 0, L_CLOTH, n); wv(p - a - b, 0, 0, L_CLOTH, n); wv(p + a + b, 0, 0, L_CLOTH, n); wv(p - a + b, 0, 0, L_CLOTH, n); }
    }
    if (e.type == E_KING) { cape(g, c, e.anim, tmin(1.0f, len(e.vel) / 32), e.jacket * 0.85f, white);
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
    const vec3 glove = foe ? foeGlove(e, skin) : e.type == E_SNIPER ? V(0.62f, 0.64f, 0.67f) : e.type == E_KING ? V(0.32f, 0.20f, 0.12f) : V(0.15f, 0.15f, 0.18f);
    if (e.type == E_SNIPER) {   // a long wooden launcher up at his cheek; while he aims, a red laser on you
        // it comes up to his shoulder when he picks you out, kicks when it goes off, and hangs low across him in between
        const float up = e.mode == 1 ? 1.0f : e.an.fol > 0 ? 0.85f : 0.0f, kick = e.an.fol > 0 ? smooth(0, 0.35f, e.an.fol) : 0.0f; vec3 to = norm(P.pos + V(0, 1, 0) - g.P(0.13f, 1.44f - c, 0.10f)); if (dot(to, F) < 0.5f) to = F;
        const vec3 d = norm(mix(F - U * 0.40f - R * 0.45f, to, up) + U * (0.25f * kick)), a = g.P(0.13f, lerpf(1.20f, 1.44f, up) - c, 0.10f - 0.10f * kick), gun = a + d * 0.88f; arm(g, 1, c, a + d * 0.13f - U * 0.055f, e.jacket, glove, L_FUR, 1.05f); arm(g, -1, c, a + d * 0.43f - U * 0.045f, e.jacket, glove, L_FUR, 1.05f);
        const Knot st[] = { { a - d * 0.14f - U * 0.05f, 0.022f, 0.052f }, { a - U * 0.012f, 0.022f, 0.034f }, { a + d * 0.45f, 0.024f, 0.026f }, { a + d * 0.52f, 0.012f, 0.012f } }; limb(st, 4, R, V(0.62f, 0.60f, 0.56f), L_WOOD, 3, 7);
        const Knot br[] = { { a + d * 0.05f + U * 0.02f, 0.018f, 0.018f }, { gun, 0.014f, 0.014f }, { gun, 0.021f, 0.021f }, { gun + d * 0.07f, 0.021f, 0.021f }, { gun + d * 0.07f, 0.004f, 0.004f } }; limb(br, 5, R, V(0.30f, 0.32f, 0.35f), L_METAL, 4, 7);
        const Knot sp[] = { { a + d * 0.02f + U * 0.075f, 0.022f, 0.022f }, { a + d * 0.20f + U * 0.075f, 0.016f, 0.016f }, { a + d * 0.30f + U * 0.077f, 0.026f, 0.026f }, { a + d * 0.30f + U * 0.077f, 0.004f, 0.004f } }; limb(sp, 4, R, V(0.12f, 0.12f, 0.14f), L_METAL, 4, 7);
        if (e.mode == 1) { vec3 tgt = P.pos + V(0, 1.0f, 0), dv = tgt - gun; float ln = len(dv); if (ln > 14) beam(gun, gun + dv * ((ln - 12) / ln), 0.03f, V(2.6f, 0.15f, 0.1f)); sphere(gun, 0.09f + 0.05f * sinf(e.anim * 30), V(3.0f, 0.4f, 0.3f), 5); }
        return;
    }
    const float th = puffy ? 1.10f : e.type == E_KING ? 1.2f : 1.0f, spK = tmin(1.0f, len(flatv(e.vel)) / 20), pl = clampf(e.an.ln.v * 0.8f + e.an.ln.x * 0.9f, -1, 1), t = e.anim, ak = q.air; const bool wind = e.windT > 0, charge = e.mode == 2, burning = e.burnT > 0; const int style = (int)(e.id & 3);
    // each hand (s -1 left, 1 right): riding, reaching for the pole plant on the inside of the turn; out wide in the air; pumping, then tucked, for a charge
    auto handAt = [&](float s) {
        const float in = tmax(0.0f, -s * pl), push = (1 - spK) * sinf(t * 6); vec3 h = g.P(0.36f * s, 0.98f - c + 0.02f * sinf(t * 2.1f + s) + 0.17f * in - 0.05f * push, 0.36f + 0.13f * in - 0.20f * push);
        if (e.type == E_BOARD) h = g.P(0.50f * s, 1.05f - c + s * pl * 0.24f + 0.03f * sinf(t * 3.3f + s * 2), 0.18f - 0.10f * s * pl);   // out for balance, seesawing
        if (ak > 0.02f) { const float fl = 0.07f * sinf(t * 10 + s * 1.3f); h = mix(h, style == 0 && !isBoss(e.type) ? g.P(0.40f * s, 0.86f - c + fl, 0.40f) : style == 2 ? g.P(0.46f * s, 1.25f - c + fl, 0.34f * -s) : g.P(0.60f * s, 1.34f - c + fl, 0.10f), ak); }
        if (e.mode == 1) h = g.P(0.34f * s, 1.12f - c + 0.12f * sinf(t * 17), 0.10f - 0.10f * sinf(t * 17)); if (charge) h = g.P(0.15f * s, 1.20f - c, 0.44f);
        if (burning) h = g.P((0.42f + 0.10f * sinf(t * 13 + s)) * s, 1.52f - c + 0.24f * sinf(t * 21 + s * 2), 0.15f + 0.20f * sinf(t * 16 + s * 3));   // flailing
        if (e.type == E_BLOCKER) h = s > 0 ? g.P(0.34f, 1.18f - c + signY, 0.38f) : g.P(-0.44f, 1.40f - c + 0.10f * sinf(t * 7), 0.36f);
        if (e.flinch > 0) h = h + (U * 0.30f + R * (0.15f * s)) * (e.flinch * sc * (e.type == E_BLOCKER && s > 0 ? 0.0f : isBoss(e.type) ? 0.4f : 1.0f)); return h; };
    vec3 h[2] = { handAt(-1), handAt(1) }; const int ti = throwSide(e) > 0 ? 1 : 0; const float ts = ti ? 1.0f : -1.0f;
    // a throw: the arm cocks back behind his ear with the other one pointing at you, comes over the top and finishes down across him
    if (wind) { const float k = smooth(0, 0.75f, windK(e)); h[ti] = mix(h[ti], g.P(0.50f * ts, 1.68f - c, -0.30f), k); if (e.type != E_BLOCKER) h[1 - ti] = mix(h[1 - ti], g.P(-0.22f * ts, 1.42f - c, 0.50f), k); }
    else if (e.an.fol > 0 && !burning) { const float a = 1 - e.an.fol / (isBoss(e.type) ? 0.5f : 0.35f), b = smooth(0.55f, 1, a), u = clampf(a / 0.45f, 0, 1); const vec3 p0 = g.P(0.50f * ts, 1.68f - c, -0.30f), p1 = g.P(0.34f * ts, 2.15f - c, 0.35f), p2 = g.P(-0.12f * ts, 0.95f - c, 0.46f);
        h[ti] = mix(mix(mix(p0, p1, u), mix(p1, p2, u), u), h[ti], b); if (e.type != E_BLOCKER) h[1 - ti] = mix(g.P(-0.46f * ts, 1.05f - c, -0.12f), h[1 - ti], b); }
    if (foe) foeHands(g, q, e, c, h);
    for (int i = 0; i < 2; i++) { const bool th_ = wind && i == ti && !(foe && foeArmless(e, i)); vec3 f = arm(g, i ? 1.0f : -1.0f, c, h[i], e.jacket, glove, jl, th, th_ ? R * (0.9f * ts) + F * 0.35f : V(0, 0, 0)); if (th_) ball(h[i] + f * (0.13f * sc), 0.115f * sc, V(0.93f, 0.95f, 0.98f), L_POWDER, 1, 8);
        if (e.type == E_BOARD || e.type == E_BLOCKER || burning || th_ || (foe && (!foePoles(e) || (wind && i == ti)))) continue;
        const float s = i ? 1.0f : -1.0f, in = tmax(0.0f, -s * pl) * (1 - ak); vec3 d = charge ? q.bF * -1.0f + Y * 0.06f + q.bR * (0.10f * s) : mix(q.bF * (-0.35f - 0.50f * spK + 0.75f * in) - Y * 0.80f + q.bR * (0.20f * s), q.bF * -0.75f - Y * 0.20f + q.bR * (0.60f * s), ak);   // poles stream out behind, and swing forward for the plant
        vec3 tip = h[i] + norm(d) * (1.02f * sc); if (!e.air) tip.y = tmax(tip.y, e.pos.y + onPlane(q.n, tip - e.pos) + 0.02f); pole(g, h[i], tip, V(0.50f, 0.51f, 0.54f)); }
    if (foe && !burning) foeHold(g, q, e, c, h, ti, fine);
}
// someone sitting on the lift, facing the way it goes (up). seat: the top of the seat
static void drawRider(vec3 seat, vec3 jacket, vec3 hat, float sw, bool fine, vec3 F = V(0, 0, -1)) {
    const Body body(1); const Rig g = { seat - V(0, 0.80f, 0) - F * 0.08f, V(F.z, 0, -F.x), V(0, 1, 0), F, 1, fine ? 8 : 5 }; const vec3 dk = V(0.16f, 0.17f, 0.22f); torso(g, 0, jacket, mix(hat, dk, 0.3f), L_PUFF, false); head(g, 0, HAT_BEANIE, hat, dk, V(0.86f, 0.62f, 0.50f), V(0.95f, 0.46f, 0.10f), false);
    for (int s = -1; s <= 1; s += 2) {
        g.limb({ { 0.09f * s, 0.90f, -0.05f, 0.10f, 0.10f }, { 0.10f * s, 0.88f, 0.06f, 0.10f, 0.095f }, { 0.115f * s, 0.88f, 0.40f, 0.082f, 0.084f }, { 0.115f * s, 0.80f, 0.47f, 0.080f, 0.084f }, { 0.115f * s, 0.55f, 0.48f + sw, 0.090f, 0.095f } }, g.R, dk, L_CLOTH, 1.8f);
        const Rig ft = { g.P(0, 0.25f, 0.50f + sw), g.R, g.U, g.F, 1, g.seg }; boot(ft, 0.115f * s, V(0.22f, 0.22f, 0.25f), hat, false); ski(ft, 0.115f * s, mix(jacket, dk, 0.4f), V(0.9f, 0.9f, 0.9f), hat, false);
        arm(g, (float)s, 0, g.P(0.16f * s, 0.98f, 0.36f), jacket, V(0.15f, 0.15f, 0.18f), L_PUFF);
    }
}
// your own legs, boots and skis, there when you look down (lying in the snow you'd be looking out through your knees, so they go)
static const vec3 MY_JACKET = { 0.25f, 0.29f, 0.35f }, MY_TRIM = { 0.72f, 0.17f, 0.10f }, MY_GLOVE = { 0.33f, 0.33f, 0.37f };
static void fist(vec3 c, vec3 A, vec3 B, float dir, float r, float s, vec3 col); static void sleeve(vec3 h, vec3 e, vec3 side, float s);
static void drawPlayerBody() {
    const Body body(sunAt(P.pos.x, P.pos.z)); const BodyPose q = playerPose(); const Rig g = { q.o, q.R, q.U, q.F, 1, 12 };
    static const vec3 SKI[5] = { { 0.14f, 0.14f, 0.17f }, { 0.82f, 0.10f, 0.09f }, { 0.52f, 0.18f, 0.70f }, { 0.10f, 0.48f, 0.78f }, { 0.82f, 0.90f, 0.95f } }; const vec3 top = SKI[g_attract ? 0 : g_gear[0] % 5];   // (the skis you picked)
    for (int i = 0; i < 2; i++) { const Rig ft = footRig(q.ft[i], 1, 12); const float s = i ? 1.0f : -1.0f; ski(ft, 0, top, MY_TRIM, V(0.80f, 0.17f, 0.09f), true); boot(ft, 0, V(0.22f, 0.22f, 0.25f), MY_TRIM, true);
        if (P.crashT <= 0 && !P.dead) leg(q.hip + q.R * (0.095f * s), q.U, ft, q.F * 0.5f + ft.F * 0.6f + q.U * 0.35f + q.R * (0.12f * s + PA.drift.x * 0.12f + PA.edge.x * 0.15f), V(0.17f, 0.18f, 0.22f)); }
    // and the jacket you're wearing: from the tops of your legs to just under your chin, wherever your head is, so a wide lens doesn't find a pair of legs on their own
    if (P.crashT <= 0 && !P.dead) { const vec3 lo = q.hip - q.U * 0.04f - q.F * 0.02f, hi = g_deye - q.U * 0.17f - q.F * 0.21f, d = norm(hi - lo); auto at = [&](float t) { return mix(lo, hi, t); };
        const Knot k[] = { { lo - d * 0.045f, 0.030f, 0.030f }, { lo - d * 0.04f, 0.168f, 0.118f }, { lo, 0.184f, 0.134f }, { at(0.10f), 0.178f, 0.128f }, { at(0.30f), 0.170f, 0.120f }, { at(0.55f), 0.186f, 0.128f }, { at(0.74f), 0.196f, 0.124f }, { at(0.84f), 0.172f, 0.108f }, { at(0.91f), 0.122f, 0.088f }, { at(0.95f), 0.082f, 0.074f } }; limb(k, 10, q.R, MY_JACKET, L_PUFF, 2.4f, 14);
        const Knot n[] = { { at(0.92f), 0.050f, 0.046f }, { at(0.92f), 0.090f, 0.080f }, { at(0.955f), 0.088f, 0.078f }, { at(0.965f), 0.078f, 0.069f }, { at(0.95f), 0.066f, 0.058f } }, dk[] = { { at(0.95f), 0.066f, 0.058f }, { at(0.93f), 0.050f, 0.046f }, { at(0.93f), 0.004f, 0.004f } }; limb(n, 5, q.R, MY_JACKET * 0.72f, L_CLOTH, 2.4f, 14); limb(dk, 3, q.R, V(0.05f, 0.05f, 0.06f), L_CLOTH, 2.4f, 14);   // the collar, open at the top
        for (int s = -1; s <= 1; s += 2) { const vec3 sh = at(0.74f) + q.R * (0.150f * s); const Knot a[] = { { sh - q.R * (0.06f * s) + q.U * 0.02f, 0.040f, 0.040f }, { sh, 0.082f, 0.084f }, { sh + q.R * (0.050f * s) - q.U * 0.035f, 0.080f, 0.082f }, { sh + q.R * (0.078f * s) - q.U * 0.085f, 0.066f, 0.070f }, { sh + q.R * (0.088f * s) - q.U * 0.130f, 0.042f, 0.046f }, { sh + q.R * (0.090f * s) - q.U * 0.150f, 0.006f, 0.006f } }; limb(a, 6, q.F, MY_JACKET, L_PUFF, 3.2f, 12); }   // round shoulders (the arms are the ones holding the gun)
        const Knot b[] = { { at(0.055f), 0.150f, 0.110f }, { at(0.055f), 0.200f, 0.150f }, { at(0.105f), 0.198f, 0.148f }, { at(0.105f), 0.150f, 0.110f } }; limb(b, 4, q.R, MY_TRIM, L_CLOTH, 2.4f, 14); }
    // a grab is a real one: your left hand comes off the gun, down to the edge of the ski, and hauls on it
    const float k = PA.grab.x; if (k > 0.22f && P.crashT <= 0 && !P.dead) { const Rig ft = footRig(q.ft[0], 1, 12); const vec3 at = mix(g.P(-0.26f, 1.02f, 0.40f), ft.P(-0.045f, 0.05f, 0.24f), smooth(0.12f, 0.9f, k)), sh = mix(q.hip - q.U * 0.04f - q.F * 0.02f, g_deye - q.U * 0.17f - q.F * 0.21f, 0.74f) - q.R * 0.165f;   // (the jacket's own shoulder)
        const float al = std::max(0.34f, len(at - sh) * 0.52f); const vec3 el = elbowAt(sh, at, al, al, q.R * -1.0f + q.U * 0.1f);
        fist(at, ft.F, ft.R * -0.8f + ft.U * 0.6f, 1, 0.024f, 1.25f, MY_GLOVE); const vec3 w = at + norm(el - at) * 0.05f; sleeve(w, el, q.F, 1.25f); const vec3 bk = norm(sh - el); const Knot u[] = { { el - bk * 0.05f, 0.050f, 0.048f }, { el, 0.078f, 0.074f }, { mix(el, sh, 0.5f), 0.080f, 0.078f }, { sh, 0.082f, 0.082f }, { sh + bk * 0.05f, 0.064f, 0.064f }, { sh + bk * 0.08f, 0.030f, 0.030f }, { sh + bk * 0.088f, 0.002f, 0.002f } }; limb(u, 7, q.F, MY_JACKET, L_PUFF, 3.2f, 12); }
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
static const Cam* g_vc = 0; static float g_armShow = -9; static const char* g_armWho = "";   // --fov: how far onto the screen the cut end of a sleeve has got (above 0 you'd see it)
static void armCheck(vec3 e, float r) {
    const Cam& c = *g_vc; const float z = dot(e, c.f) + r, ty = tanf(c.fov * PI / 360), tx = ty * SW / SH; if (z < c.zn) return;
    g_armShow = tmax(g_armShow, tmin(tx - (fabsf(dot(e, c.r)) - r) / z, ty - (fabsf(dot(e, c.u)) - r) / z));
}
static void sleeve(vec3 h, vec3 e, vec3 side, float s) {
    vec3 d = norm(e - h); if (g_vc) { e = e + d * 0.26f; armCheck(e, 0.076f * s); }   // (your own go on well past the edge of the picture)
 const float L = len(e - h); auto at = [&](float t) { return h + d * t; };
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

// what your hands are up to. g_reload: 0..1 through a reload (0: not reloading); g_bolt: how far your right hand is over to the bolt; g_oneHand: the left one's busy
static float g_reload = 0, g_bolt = 0, g_letGo = 0; static bool g_oneHand = false;   // g_letGo: the left one on its way off the gun, down to grab a ski
// a left hand through a reload: from its place A, down out of sight to B, back up with the new one to C, a push home, and back to A
static vec3 reloadHand(vec3 A, vec3 B, vec3 C) { const float t = g_reload; if (t <= 0) return A; if (t < 0.45f) return mix(A, B, smooth(0.10f, 0.30f, t)); if (t < 0.76f) return mix(B, C, smooth(0.45f, 0.66f, t)); return mix(C, A, smooth(0.76f, 0.94f, t)); }
// and the magazine: drops out under its own weight, and the next one comes up in that hand
static vec3 reloadMag(vec3 B, vec3 C) { const float t = g_reload; if (t <= 0.10f || t >= 0.68f) return V(0, 0, 0); if (t < 0.45f) { const float q = t - 0.10f; return V(-0.1f * q, -7 * q * q - 0.1f * q, 0); } return mix(B, C, smooth(0.45f, 0.66f, t)) - C; }
static void leftHand(const Gun& g, vec3 at, vec3 A, vec3 B, float r, float s, vec3 wrist, vec3 elbow) {   // wrist, elbow: from the middle of the hand
    if (g_oneHand) return; at = at + V(-0.16f, -0.50f, -0.12f) * g_letGo; fist(g.P(at.x, at.y, at.z), A, B, 1, r, s, MY_GLOVE); sleeve(g.P(at.x + wrist.x, at.y + wrist.y, at.z + wrist.z), g.P(at.x + elbow.x, at.y + elbow.y, at.z + elbow.z), g.F, s); }

static void drawRifle(const Gun& g, float lift, float bolt) {   // lift: the handle turned up. bolt: how far it's hauled back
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
        float bz = -0.045f - bolt * 0.075f; vec3 h0 = g.P(0.018f, 0.012f, bz), h1 = g.P(0.052f + lift * 0.002f, -0.006f + lift * 0.040f, bz - 0.006f); const Knot k[] = { { h0, 0.0052f, 0.0052f }, { mix(h0, h1, 0.6f), 0.0044f, 0.0044f }, { h1, 0.0060f, 0.0060f } }; limb(k, 3, g.F, BRIGHT, L_METAL, 6, 8); ball(h1, 0.0108f, BRIGHT, L_METAL, 6, 9);
        g.tube({ { bz - 0.075f, 0.010f, 0.0115f, 0.0115f }, { bz + 0.02f, 0.010f, 0.0115f, 0.0115f } }, BRIGHT, L_METAL); }
    const vec3 LB = V(-0.12f, -0.50f, -0.04f), LC = V(-0.004f, -0.098f, 0.055f), mg = reloadMag(LB, LC);
    g.box(mg.x, -0.060f + mg.y, 0.055f + mg.z, 0.0165f, 0.022f, 0.036f, STEEL, L_METAL);   // magazine
    g.wire({ { 0, -0.060f, -0.072f, 0.006f, 0.0026f }, { 0, -0.086f, -0.066f, 0.006f, 0.0026f }, { 0, -0.098f, -0.040f, 0.006f, 0.0026f }, { 0, -0.091f, -0.012f, 0.006f, 0.0026f }, { 0, -0.060f, -0.003f, 0.006f, 0.0026f } }, g.R, STEEL, L_METAL, 6); g.wire({ { 0, -0.058f, -0.036f, 0.0035f, 0.0035f }, { 0, -0.074f, -0.034f, 0.0035f, 0.0030f }, { 0, -0.088f, -0.026f, 0.0030f, 0.0025f } }, g.R, BRIGHT, L_METAL, 6);   // trigger guard and trigger
    // one hand round the wrist of the stock, the other under the forend
    // (the right one goes over to the bolt, works it, and comes back)
    { const vec3 h = mix(V(0, -0.046f, -0.140f), V(0.058f, -0.002f + lift * 0.040f, -0.053f - bolt * 0.075f), g_bolt); fist(g.P(h.x, h.y, h.z), g.F, g.R * 0.95f + g.U * (0.5f * g_bolt - 0.3f), -1, lerpf(0.026f, 0.011f, g_bolt), 1, MY_GLOVE); sleeve(g.P(h.x + 0.036f, h.y - 0.024f, h.z - 0.035f), g.P(h.x * 0.5f + 0.17f, -0.31f, -0.46f), g.R, 1); }
    leftHand(g, reloadHand(V(0, -0.019f, 0.205f), LB, LC), g.F, -g.U - g.R * 0.35f, 0.027f, 1, V(-0.022f, -0.047f, -0.025f), V(-0.10f, -0.421f, -0.225f));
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
    const vec3 LB = V(-0.30f, -0.75f, -0.10f), LC = V(-0.120f, -0.160f, -0.130f), dm = reloadMag(LB, LC); const bool fed = dot(dm, dm) < 1e-6f;
    { const vec3 m = g.P(-0.118f + dm.x, -0.075f + dm.y, -0.130f + dm.z); const float s = g.sc; const Ring d[] = { { -0.050f * s, 0, 0.058f * s, 0.058f * s }, { -0.044f * s, 0, 0.066f * s, 0.066f * s }, { 0.044f * s, 0, 0.066f * s, 0.066f * s }, { 0.050f * s, 0, 0.058f * s, 0.058f * s } }; loft(m, g.F, g.U, g.R, d, 4, olive * 0.9f, L_PAINT, 5, 16); const Ring h[] = { { -0.056f * s, 0, 0.022f * s, 0.022f * s }, { -0.048f * s, 0, 0.026f * s, 0.026f * s } }; loft(m, g.F, g.U, g.R, h, 2, STEEL, L_METAL, 5, 12); }
    if (fed) for (int i = 0; i < 9; i++) { float t = (i + fmodf(a0 * 0.95f, 1.0f)) / 9, a = t * PI * 0.62f; vec3 p = g.P(-0.118f + 0.075f * (1 - cosf(a)), -0.012f + 0.050f * sinf(a), -0.095f), d = g.F * (0.030f * g.sc); const Knot k[] = { { p - d, 0.0068f * g.sc, 0.0068f * g.sc }, { p + d * 0.4f, 0.0068f * g.sc, 0.0068f * g.sc }, { p + d * 0.6f, 0.0045f * g.sc, 0.0045f * g.sc }, { p + d * 1.2f, 0.001f, 0.001f } }; limb(k, 4, g.U, brass, L_METAL, 6, 6); }
    g.wire({ { 0, 0.080f, -0.180f, 0.010f, 0.010f }, { 0, 0.128f, -0.165f, 0.010f, 0.010f }, { 0, 0.146f, -0.130f, 0.014f, 0.013f }, { 0, 0.146f, -0.060f, 0.014f, 0.013f }, { 0, 0.128f, -0.025f, 0.010f, 0.010f }, { 0, 0.080f, -0.010f, 0.010f, 0.010f } }, g.R, BLACK, L_GRIP);   // carry handle
    g.box(0, -0.110f, -0.215f, 0.019f, 0.052f, 0.022f, BLACK, L_GRIP, 0.5f); g.wire({ { -0.030f, -0.040f, 0.010f, 0.012f, 0.012f }, { -0.050f, -0.075f, 0.030f, 0.012f, 0.012f }, { -0.055f, -0.150f, 0.035f, 0.017f, 0.017f }, { -0.055f, -0.170f, 0.035f, 0.004f, 0.004f } }, g.R, BLACK, L_GRIP, 10);   // grips
    fist(g.P(0, -0.112f, -0.215f), g.U, g.R * 0.6f - g.F * 0.8f, -1, 0.021f * g.sc, 0.92f, MY_GLOVE); sleeve(g.P(0.050f, -0.135f, -0.285f), g.P(0.34f, -0.52f, -0.70f), g.R, 0.92f);
    leftHand(g, reloadHand(V(-0.055f, -0.118f, 0.034f), LB, LC), g.U, -g.R * 0.75f - g.F * 0.6f, 0.018f * g.sc, 0.92f, V(-0.043f, -0.032f, -0.044f), V(-0.195f, -0.582f, -0.334f));
    float heat = clampf(P.mgSpin * P.bloom, 0, 1); if (heat > 0.2f) for (int i = 0; i < 6; i++) { float a = a0 + i * PI / 3; g.tube({ { 0.47f, 0, 0.0100f, 0.0100f }, { 0.566f, 0, 0.0096f, 0.0096f } }, mix(BLACK, V(1.7f, 0.45f, 0.1f), heat), L_FLAT, cosf(a) * 0.033f, sinf(a) * 0.033f, 8); }
}
static void drawLauncher(const Gun& g, float rel) {
    const vec3 olive = V(0.36f, 0.39f, 0.24f), wood = V(0.52f, 0.29f, 0.14f);
    g.tube({ { -0.540f, 0, 0.066f, 0.066f }, { -0.530f, 0, 0.068f, 0.068f }, { -0.440f, 0, 0.036f, 0.036f }, { -0.390f, 0, 0.040f, 0.040f }, { 0.640f, 0, 0.040f, 0.040f }, { 0.642f, 0, 0.047f, 0.047f }, { 0.672f, 0, 0.047f, 0.047f }, { 0.675f, 0, 0.041f, 0.041f } }, olive, L_PAINT, 0, 0, 16); (void)rel; const bool loaded = P.mag[W_RPG] > 0 && g_reload <= 0, coming = g_reload > 0.42f; if (!loaded && g_reload < 0.70f) g.tube({ { 0.6745f, 0, 0.034f, 0.034f }, { 0.6765f, 0, 0.034f, 0.034f } }, BORE, L_CLOTH);
    g.tube({ { -0.130f, 0, 0.041f, 0.041f }, { -0.122f, 0, 0.050f, 0.050f }, { 0.000f, 0, 0.052f, 0.052f }, { 0.150f, 0, 0.050f, 0.050f }, { 0.158f, 0, 0.041f, 0.041f } }, wood, L_WOOD, 0, 0, 14); static const float BN[4] = { -0.105f, 0.132f, 0.235f, 0.500f }; for (float z : BN) g.tube({ { z - 0.007f, 0, z < 0.2f ? 0.0535f : 0.0430f, z < 0.2f ? 0.0535f : 0.0430f }, { z + 0.007f, 0, z < 0.2f ? 0.0535f : 0.0430f, z < 0.2f ? 0.0535f : 0.0430f } }, STEEL, L_METAL);   // wooden heat guard, steel bands
    for (int k = 0; k < 2; k++) { float z = k ? 0.560f : 0.205f; g.box(-0.012f, 0.062f, z, 0.004f, 0.026f, 0.006f, BLACK, L_METAL); g.wire({ { -0.026f, 0.088f, z, 0.003f, 0.003f }, { -0.026f, 0.112f, z, 0.003f, 0.003f }, { 0.002f, 0.112f, z, 0.003f, 0.003f }, { 0.002f, 0.088f, z, 0.003f, 0.003f }, { -0.026f, 0.088f, z, 0.003f, 0.003f } }, g.F, BLACK, L_METAL, 5); } g.box(-0.012f, 0.096f, 0.560f, 0.0022f, 0.010f, 0.002f, V(1.5f, 0.45f, 0.1f), L_FLAT);   // iron sights
    g.box(0, -0.056f, 0.020f, 0.015f, 0.020f, 0.050f, STEEL, L_METAL); g.box(0, -0.115f, 0.000f, 0.017f, 0.050f, 0.021f, wood, L_WOOD, 0.5f); g.box(0, -0.105f, 0.285f, 0.018f, 0.062f, 0.020f, wood, L_WOOD, 0.5f);
    g.wire({ { 0, -0.074f, 0.022f, 0.005f, 0.003f }, { 0, -0.108f, 0.034f, 0.005f, 0.003f }, { 0, -0.108f, 0.064f, 0.005f, 0.003f }, { 0, -0.070f, 0.074f, 0.005f, 0.003f } }, g.R, STEEL, L_METAL, 5);
    // a new one comes up in your left hand, lines up with the tube and gets shoved home
    const vec3 LA = V(0, -0.108f, 0.285f), LB = V(-0.30f, -0.60f, 0.10f), out = V(0, 0, 0.26f) * (1 - smooth(0.64f, 0.76f, g_reload)), rk = coming ? mix(V(-0.30f, -0.55f, -0.20f), out, smooth(0.42f, 0.62f, g_reload)) : V(0, 0, 0);
    if (loaded || coming) { const Gun gun = g; const Gun g = { gun.P(rk.x, rk.y, rk.z), gun.R, gun.U, gun.F, gun.sc };   // the rocket: a fat warhead with a yellow band
        g.tube({ { 0.670f, 0, 0.026f, 0.026f }, { 0.735f, 0, 0.030f, 0.030f }, { 0.790f, 0, 0.064f, 0.064f }, { 0.850f, 0, 0.066f, 0.066f }, { 0.905f, 0, 0.048f, 0.048f }, { 0.950f, 0, 0.024f, 0.024f } }, V(0.40f, 0.43f, 0.26f), L_PAINT, 0, 0, 16);
        g.tube({ { 0.812f, 0, 0.0668f, 0.0668f }, { 0.830f, 0, 0.0672f, 0.0672f } }, V(0.88f, 0.66f, 0.14f), L_PAINT, 0, 0, 16); g.tube({ { 0.945f, 0, 0.018f, 0.018f }, { 0.985f, 0, 0.013f, 0.013f }, { 0.995f, 0, 0.004f, 0.004f } }, BRIGHT, L_METAL); }
    fist(g.P(0, -0.112f, 0.002f), g.U, g.R * 0.6f - g.F * 0.8f, -1, 0.021f, 1, MY_GLOVE); sleeve(g.P(0.030f, -0.150f, -0.048f), g.P(0.16f, -0.42f, -0.34f), g.R, 1);
    { const float t = g_reload, w = coming ? 1 - smooth(0.78f, 0.90f, t) : 0.0f; vec3 at = LA; if (t > 0) at = coming ? mix(rk + V(0, -0.008f, 0.725f), LA, smooth(0.78f, 0.95f, t)) : mix(LA, LB, smooth(0.08f, 0.28f, t));
      leftHand(g, at, mix(g.U, g.F, w), mix(-g.R * 0.7f - g.F * 0.7f, -g.R * 0.6f - g.U * 0.8f, w), lerpf(0.021f, 0.030f, w), 1, V(-0.030f, -0.040f, -0.040f), V(-0.13f, -0.412f, -0.235f)); }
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
    leftHand(g, V(0, -0.088f, 0.154f), g.U, -g.R * 0.75f - g.F * 0.6f, 0.017f, 1, V(-0.034f, -0.038f, -0.034f), V(-0.13f, -0.372f, -0.214f));
    vec3 tip = g.P(0, 0, 0.45f); bill(tip, 0.018f + rnd(0, 0.01f), P.overheat ? V(0.6f, 0.6f, 0.6f) : V(0.5f, 0.8f, 2.0f), c.r, c.u);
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
    { const vec3 hc = g.P(0, 0.020f, -0.246f), hA = norm(g.F * 0.85f + g.U * 0.5f), b0 = g.R * 0.6f + g.U * 0.8f - g.F * 0.2f, hB = norm(b0 - hA * dot(b0, hA)); fist(hc, hA, hB, -1, 0.018f * g.sc, 0.92f, MY_GLOVE);
      sleeve(hc - hA * 0.040f + hB * 0.024f + g.R * 0.010f, g.P(0.34f, -0.40f, -0.78f), g.R, 0.92f); }   // the wrist grows out of the heel of the hand, so a swing can't show a gap
    leftHand(g, V(-0.074f, -0.004f, 0.0f), g.U, -g.R * 0.85f - g.F * 0.5f, 0.014f * g.sc, 0.92f, V(-0.044f, -0.030f, -0.040f), V(-0.206f, -0.656f, -0.340f));   // (down the side of the handle, out of the way of the bar)
    if (rv > 0.3f) for (int i = 0; i < 4; i++) { const float q = fmodf(P.aliveT * 3.1f + i * 0.25f, 1.0f), y = 0.055f + 0.10f * q; bill(g.P(0.066f + 0.12f * q + 0.012f * sinf(i * 9.0f + P.aliveT * 5), y, -0.10f - 0.06f * q), (0.004f + 0.007f * q) * (1 - q * q), V(0.42f, 0.42f, 0.44f), c.r, c.u); }   // a thread of exhaust
    if (cutting > 0 && rnd() < 0.5f) bill(g.P(0, 0.03f, 0.25f + rnd(0, 0.35f)), 0.008f + rnd(0, 0.01f), V(2.0f, 1.6f, 0.7f), c.r, c.u);   // sparks off the chain
}
// what's in your hands (drawn last, over everything). c.eye is the origin here
struct Holster { float x, y, z, pitch, yaw, roll; };   // where each gun comes up from, and which way it's pointing down there
static const Holster HOLSTER[5] = { { 0.05f, -0.38f, -0.05f, -0.80f, 0.12f, 0.70f }, { 0.04f, -0.44f, 0.00f, -0.55f, 0.00f, -0.40f }, { 0.14f, -0.40f, -0.08f, -0.35f, -0.55f, 0.35f }, { 0.02f, -0.40f, -0.04f, -0.95f, -0.10f, -0.60f }, { 0.06f, -0.46f, -0.04f, 0.45f, 0.30f, 0.80f } };
static void drawGun(const Cam& c) {
    // for a moment after a swap it's still the old one, on its way down
    const bool drop = PA.on && PA.swapT < SWAPOUT; const int w = drop ? PA.fromW : P.weapon; if ((w == W_RIFLE && P.zoom > 0.6f) || (P.dead && P.deadT > 0.1f)) return; g_vc = &c;
    static float vis = 1; vis += ((P.pos.y - meshH(P.pos.x, P.pos.z) > 6 ? 1.0f : sunAt(P.pos.x, P.pos.z)) - vis) * 0.18f; const Body body(vis);   // (in under the trees the gun goes dark with you)
    const PlayerAnim& A = PA; const float z = P.zoom, rec = P.recoil, spd = tmin(1.0f, len(P.vel) / 30), t = P.aliveT, k = (1 - z * 0.85f) * T_GUNSWAY, still = 1 - z, dq = A.swapT / SWAPOUT, up = drop ? dq * dq : A.raise.x, cm = A.calm.x * still, stride = sinf(A.skate) * A.skateK * still * T_GUNSWAY; const Holster& H = HOLSTER[w];
    const float RT = w == W_RIFLE ? RELOAD_T : WD[w].reload; g_reload = P.reloadT > 0 && RT > 0 ? clampf(1 - P.reloadT / RT, 0.001f, 1) : 0.0f; g_oneHand = A.grab.x > 0.30f && P.crashT <= 0; g_letGo = P.crashT <= 0 ? smooth(0, 0.30f, A.grab.x) : 0.0f; g_bolt = 0;
    const float rel = g_reload > 0 ? smooth(0, 0.14f, g_reload) * (w == W_RIFLE ? 1 - smooth(0.69f, 0.82f, g_reload) : 1 - smooth(0.80f, 1, g_reload)) + 0.22f * sinf(clampf((g_reload - 0.14f) / 0.50f, 0, 1) * PI) : 0.0f, shove = g_reload > 0.60f && g_reload < 0.80f ? sinf((g_reload - 0.60f) / 0.20f * PI) : 0.0f;   // tipped over to get at it, and the jolt as the new one goes home
    // breathing, and the chatter of the snow through your arms
    const float sway = sinf(t * 1.7f) * 0.006f * still, bobX = P.ground ? sinf(t * 9) * 0.0025f * spd : 0.0f, bobY = sinf(t * 3.4f) * 0.003f * still + (P.ground ? sinf(t * 23) * 0.0012f * spd : 0.0f);
    // every stride of a skate swings it across you; bringing it up to your eye it comes round in an arc instead of sliding along a rail
    const float zz = w == W_RIFLE ? smooth(0, 0.58f, z) : z, arc = sinf(clampf(zz, 0, 1) * PI);   // (the rifle's scope is right in front of your eye by the time you're looking through it)
    const vec3 off = c.r * (A.gx.x * k + sway + bobX + H.x * up + stride * 0.016f - cm * 0.02f) + c.u * (A.gy.x * k + bobY + H.y * up + shove * 0.018f - fabsf(stride) * 0.010f - cm * 0.045f - arc * 0.022f) + c.f * (A.gz.x * k + H.z * up - cm * 0.03f); auto at = [&](float x, float y, float d) { return c.eye + c.r * x + c.u * y + c.f * d + off; };
    vec3 gF, gR, gU; auto aim = [&](float pitch, float yaw, float roll) { gF = norm(c.f + c.u * (pitch + A.gp.x * k + H.pitch * up - cm * 0.17f) + c.r * (yaw + A.gw.x * k + H.yaw * up - cm * 0.10f + stride * 0.025f)); gR = norm(cross(c.u, gF)); gU = cross(gF, gR); const float a = roll - A.gr.x * k + H.roll * up + cm * 0.16f - stride * 0.07f + arc * 0.16f; const vec3 r0 = gR; gR = r0 * cosf(a) + gU * sinf(a); gU = cross(gF, gR); };
    // where the shots and the empties leave it, as seen by your eye (game.h starts tracers, flashes, rockets and flames there)
    auto mark = [&](const Gun& g, float tip, vec3 port) { const vec3 m = g.P(0, 0.010f, tip) - c.eye, e = g.P(port.x, port.y, port.z) - c.eye; g_muz = V(dot(m, c.r), dot(m, c.u), tmax(0.3f, dot(m, c.f))); g_port = V(dot(e, c.r), dot(e, c.u), dot(e, c.f)); };
    // the flash on the muzzle itself: a hot middle, a tongue ahead, and jets out of the sides of the brake
    auto petal = [&](vec3 at, vec3 d, float L, float W, vec3 col) { d = norm(d); const vec3 x = norm(cross(d, at - c.eye)) * W, p = at + d * L; col = plainC(col); wv(at - x, 0, 0, L_FLAT, col, 1); wv(at + x, 0, 0, L_FLAT, col, 1); wv(p, 0, 0, L_FLAT, col, 1); wv(at - x, 0, 0, L_FLAT, col, 1); wv(at + x, 0, 0, L_FLAT, col, 1); wv(at - d * (W * 0.8f), 0, 0, L_FLAT, col, 1); };
    auto flash = [&](const Gun& g, float tip, float s, bool jets) { const float q = A.flash; if (drop || q < 0.12f) return; const Shine sh(1.7f); const vec3 m = g.P(0, 0.010f, tip); const int sd = S.shots * 7 + (int)(P.mgBarrel * 3); const float a0 = 6.28f * h01(sd, 3, 5);
        for (int k = 0; k < 2; k++) { const float z = (k ? 0.58f : 1.0f) * s * (0.45f + 0.55f * q); const vec3 col = k ? V(1.0f, 0.93f, 0.66f) : V(1.0f, 0.46f, 0.08f), at = m + g.F * (0.004f + 0.004f * k);   // orange outside, white hot inside
            for (int i = 0; i < 5; i++) { const float a = a0 + i * 1.2566f + 0.5f * h01(sd, i, 8); petal(at, c.r * cosf(a) + c.u * sinf(a) + g.F * 0.5f, z * (0.9f + 0.9f * h01(sd, i, 2)), z * 0.20f, col); }
            petal(at, g.F, z * 3.4f, z * 0.34f, col); if (jets) for (int e = -1; e <= 1; e += 2) petal(at - g.F * 0.03f, g.R * (float)e + g.U * 0.30f - g.F * 0.25f, z * 2.3f, z * 0.22f, col); } };
    if (w == W_RIFLE) {   // hand to the bolt, up and back, forward and down, hand back to the grip
        const float u = g_reload > 0.76f ? (g_reload - 0.76f) / 0.24f : boltU(), lift = boltLift(u), bolt = boltBack(u); g_bolt = boltHand(u);
        aim(rec * 0.08f + bolt * 0.045f + rel * 0.10f, -rel * 0.28f + g_bolt * 0.03f, lift * 0.24f + bolt * 0.10f + g_bolt * 0.08f + rel * 0.55f);
        const Gun g = { at(0.19f - zz * 0.19f, -0.17f + zz * 0.10f - rel * 0.03f, 0.47f - zz * 0.20f - rec * 0.05f - bolt * 0.015f), gR, gU, gF, 1 }; drawRifle(g, lift, bolt); mark(g, 0.80f, V(0.020f, 0.014f, 0.070f)); flash(g, 0.80f, 0.100f, true);
    }
    else if (w == W_MINI) { float j = P.mgSpin > 0.9f && P.boltT > 0 ? 0.004f : 0.0014f * P.mgSpin; aim(rec * 0.08f + rel * 0.12f, -rel * 0.12f, -rel * 0.35f); const Gun g = { at(0.2f - z * 0.12f + rnd(-j, j), -0.19f + z * 0.07f + rel * 0.03f + rnd(-j, j), 0.36f - rec * 0.05f), gR, gU, gF, 0.72f }; drawMinigun(g, c); mark(g, 0.60f, V(0.070f, 0.0f, -0.08f)); flash(g, 0.585f, 0.085f, false); }
    else if (w == W_RPG) { aim(rec * 0.09f + rel * 0.10f, -rel * 0.42f, rel * 0.12f); const Gun g = { at(0.2f - z * 0.14f + rel * 0.05f, -0.13f + z * 0.06f - rel * 0.06f, 0.12f - rec * 0.09f - rel * 0.16f - shove * 0.03f), gR, gU, gF, 1 }; drawLauncher(g, rel); mark(g, 0.70f, V(0, 0, 0)); flash(g, 0.70f, 0.13f, false); }
    else if (w == W_FLAME) { float j = P.flameOn || P.recoil > 0.1f ? 0.004f : 0; aim(rec * 0.12f, 0, 0); const Gun g = { at(0.2f + rnd(-j, j), -0.17f + rnd(-j, j), 0.44f - rec * 0.05f), gR, gU, gF, 1 }; drawFlamer(g, c); mark(g, 0.45f, V(0, 0, 0));
        if (P.recoil > 0.1f && !P.overheat && !drop) { const Shine sh(1.5f); const vec3 m = g.P(0, 0, 0.44f); for (int i = 0; i < 6; i++) { const float in = i / 5.0f; petal(m + g.F * (0.003f * i), g.F + c.u * (rnd(-0.05f, 0.12f) * (1 - in)) + c.r * (rnd(-0.08f, 0.08f) * (1 - in)), (0.62f - 0.44f * in) * rnd(0.75f, 1.1f), 0.050f - 0.036f * in, i < 5 ? mix(V(1.0f, 0.30f, 0.04f), V(1.0f, 0.86f, 0.40f), in) : V(0.45f, 0.65f, 1.0f)); } } }   // a tongue off the nozzle, blue at the root
    else if (w == W_SAW) {   // held across you, so you see the bar. A lunge swings it right through; held down, you work it from side to side
        const float rv = P.sawRev, j = 0.002f + 0.006f * rv, cut = clampf(A.saw.x, 0, 1.2f), p = clampf(1 - g_sawLungeT / 0.6f, 0, 1), sl = g_sawLungeT > 0 ? sinf(p * PI) : 0.0f, sweep = sl * (0.75f - 1.5f * smooth(0.10f, 0.55f, p)) + cut * (1 - sl) * 0.16f * sinf(t * 7);
        aim(0.24f - cut * 0.06f + sl * (0.30f - 0.65f * smooth(0.10f, 0.55f, p)), -0.34f + cut * 0.12f + sweep, -sweep * 0.7f); drawChainsaw({ at(0.23f - cut * 0.03f + sweep * 0.14f + rnd(-j, j), -0.25f + cut * 0.04f + rnd(-j, j), 0.42f + cut * 0.07f + sl * 0.09f), gR, gU, gF, 0.72f }, c, cut > 0.5f ? 1.0f : 0.0f); }
    // the empties, tumbling
    for (const Brass& b : BRASS) if (b.t > 0 && b.p.z > 0.06f) { const vec3 p = c.eye + c.r * b.p.x + c.u * b.p.y + c.f * b.p.z, d = (c.f * cosf(b.a) + c.u * sinf(b.a)) * 0.011f + c.r * (0.004f * sinf(b.a * 0.7f)); const Knot k[] = { { p - d, 0.0044f, 0.0044f }, { p + d * 0.45f, 0.0044f, 0.0044f }, { p + d * 0.65f, 0.0031f, 0.0031f }, { p + d, 0.0031f, 0.0031f }, { p + d, 0.0005f, 0.0005f } }; limb(k, 5, c.r, V(0.95f, 0.70f, 0.28f), L_METAL, 6, 7); }
    g_vc = 0;
}
