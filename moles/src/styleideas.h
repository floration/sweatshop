#pragma once
// Eight ideas for how a centipede could look, only as pictures ("styles" in obj\autotest). Nothing of this is in the game.
// Each is a solid made of distance functions (see relics.h), 1 unit is one pixel of the game: the neck at 0, 0, the head to the right,
// y down, z toward the viewer. Rendered three times as large, and once more in the size it would have in the game.
enum { SM_NONE, SM_IRON, SM_BRASS, SM_RUST, SM_BONE, SM_FLESH, SM_ICE, SM_STONE, SM_ROOT, SM_SKIN, SM_DARK, SM_LIFE, SM_HOT, SM_WHITE, SM_THROAT };
static const char* const STYLE_NAME[8] = { "1 Forged", "2 Scythe spine", "3 Flayed", "4 Choir", "5 Reliquary", "6 Saw", "7 Frostbitten", "8 Gravedigger" };
struct Clay {
    V3 p; float d = 1e9f; int m = SM_NONE;
    void add(float e, int k) { if (e < d) { d = e; m = k; } }
    void cut(float e, int k) { if (-e > d) { d = -e; m = k; } }
    void bar(V3 a, V3 b, float r0, float r1, int k) { add(sdBar(p, a, b, r0, r1), k); }
    void egg(V3 c, V3 r, int k) { add(sdEgg(p, c, r), k); }
    void ball(V3 c, float r, int k) { add(len3(p - c) - r, k); }
    void arc(V3 a, V3 b, V3 c, float r0, float r1, int k, float flat = 1, int n = 5) {   // a bent horn; flat: a blade
        V3 q = p; auto F = [&](V3 v) { v.z = a.z + (v.z - a.z) * flat; return v; }; if (flat != 1) q = F(q); V3 o = F(a); float r = r0, e = 1e9f; for (int i = 1; i <= n; i++) { float t = i / (float)n, u = 1 - t, s = lerpf(r0, r1, t); V3 v = F(a * (u * u) + b * (2 * u * t) + c * (t * t)); e = tmin(e, sdBar(q, o, v, r, s)); o = v; r = s; } add(flat != 1 ? e * .55f : e, k); }
};
static float sr(int i, int k) { return (hash2(i * 37 + 11, k * 19 + 5) & 1023) / 1023.f; }
static V3 spun(V3 p, float a) { float c = cosf(a), s = sinf(a); return { p.x * c + p.y * s, -p.x * s + p.y * c, p.z }; }
static V3 yawed(V3 p, float a) { float c = cosf(a), s = sinf(a); return { p.x * c - p.z * s, p.y, p.x * s + p.z * c }; }
static void feelers(Clay& c, int m, float r) { c.arc({ 7, -7, 2 }, { 8, -16, 3 }, { 19, -18, 4 }, r, .3f, m); c.arc({ 5, -7, -2 }, { 4, -15, -3 }, { 12, -21, -3 }, r, .3f, m); }
static void skullHead(Clay& c, V3 at, float R, float yaw, float jaw, int id, int bone, int eyes) {   // a human one, turned to the side
    V3 q = (c.p - at) * (1 / R); float far_ = len3(q - V3{ 0, .2f, 0 }); if (far_ > 2.3f) { c.add((far_ - 1.7f) * R, bone); return; } q = yawed(q, yaw); c.add(skullShape(q, jaw, id, 1.15f) * R, bone); if (!eyes) return; V3 a = { fabsf(q.x), q.y, q.z };
    if (eyes == 1 || q.x < 0) c.add((len3(a - V3{ .35f, .05f, .62f }) - .13f) * R, SM_LIFE); }
static void screamHead(Clay& c, V3 at, float R, float yaw, float roll, float gape, int id, bool lit) {
    V3 q = (c.p - at) * (1 / R); float far_ = len3(q - V3{ 0, .5f, 0 }); if (far_ > 2.8f) { c.add((far_ - 2.2f) * R, SM_BONE); return; } q = yawed(spun(q, roll), yaw); t_tone = 1; float e = screamShape(q, id, gape, lit) * R; c.add(e, t_tone > 1 ? SM_LIFE : t_tone < .5f ? (lit ? SM_THROAT : SM_DARK) : SM_BONE); t_tone = 1; }

// one segment: c.p is in its own coordinates, x to the head. t: 0 at the neck, 1 at the tail; w: the swing of its legs
static void segment(Clay& c, int style, int i, int n, float t, float w, float wf) {
    const float k = 1 - .38f * t * t; const V3 P = c.p;
    switch (style) {
    case 0: {   // plates with a window, like the health bar
        c.add(sdBox(P, { 0, 0, 0 }, { 4.5f, 5.2f * k, 3.8f * k }, 1.5f), SM_IRON); c.cut(sdEgg(P, { .2f, .2f, 4.2f * k }, { 2.9f, 3.6f * k, 2.4f }), SM_DARK); c.egg({ .2f, .3f, 2.3f * k }, { 2.1f, 2.7f * k, 1.7f }, SM_LIFE); c.bar({ -6.5f, 0, 0 }, { 5, 0, 0 }, 2.6f * k, 2.6f * k, SM_RUST);
        for (int s = -1; s <= 1; s += 2) for (int r = -1; r <= 1; r += 2) c.ball({ r * 3.3f, s * 3.9f * k, 3.5f * k }, .75f, SM_BRASS);
        c.arc({ 1, -4.5f * k, 0 }, { 0, -10 * k, 0 }, { -6, -11.5f * k, 0 }, 1.9f, .2f, SM_IRON, 1.6f);
        for (int s = -1; s <= 1; s += 2) { float z = s * 3.f, q = s > 0 ? w : wf; c.bar({ 0, 4 * k, z }, { 2 + q * .5f, 8 * k, z + s * 2 }, 1.5f, 1.1f, SM_IRON); c.ball({ 2 + q * .5f, 8 * k, z + s * 2 }, 1.7f, SM_IRON); c.arc({ 2 + q * .5f, 8 * k, z + s * 2 }, { 5 + q, 12 * k, z + s * 3 }, { -2 + q * 1.5f, 15.5f * k, z + s }, 1.4f, .2f, SM_IRON, 1.5f); }
        break; }
    case 1: {   // vertebrae with a pair of scythes
        c.egg({ 0, 0, 0 }, { 3, 3.4f * k, 3.2f * k }, SM_BONE); c.add(sdBox(P, { 2.2f, -.3f, 0 }, { .9f, 4 * k, 3.6f * k }, .7f), SM_BONE); c.bar({ -5, .2f, 0 }, { 5, .2f, 0 }, 1.8f * k, 1.8f * k, SM_LIFE); c.arc({ 0, -2.5f, 0 }, { -1, -7 * k, 0 }, { -5.5f, -9.5f * k, 0 }, 1.5f, .3f, SM_BONE); c.bar({ 0, -1, 2 }, { -2.5f, -3.5f * k, 4.6f }, 1.1f, .5f, SM_BONE);
        for (int s = -1; s <= 1; s += 2) { float q = s > 0 ? w : wf; V3 a = { 0, 1.5f, s * 2.5f }, b = { 9 + q, 8 * k, s * 4.f }, e = { -7 + q * 1.5f, 17 * k, s * 2.5f }; c.arc(a, b, e, 2.1f, .15f, SM_IRON, 2.2f, 7); c.ball({ .5f, 2, s * 3.f }, 1.7f, SM_RUST); }
        if (t > .55f && c.m == SM_IRON && P.y > (17 - 12 * (t - .55f) / .45f) * k) c.m = P.y > (20 - 13 * (t - .55f) / .45f) * k ? SM_HOT : SM_LIFE; break; }
    case 2: {   // muscle, and ribs that come through it
        float a = atan2f(P.y, P.z), e = sdBar(P, { -5, 0, 0 }, { 5, 0, 0 }, 4.9f * k, 4.9f * k) + sinf(a * 9 + P.x * .5f + i) * .32f + sinf(P.x * .9f) * .35f; c.add(e, SM_FLESH); { V3 q = { P.x, P.y - 1.2f * sinf(P.x * .45f + i * 3.15f), P.z }; c.add(sdBar(q, { -5, -1.5f, 4.3f * k }, { 5, -1.5f, 4.3f * k }, .7f, .7f), SM_BONE); }
        for (int s = -1; s <= 1; s += 2) { float q = s > 0 ? w : wf; c.arc({ 1, -3.5f * k, s * 2.5f }, { 4 + q * .6f, 3 * k, s * 8.f }, { -2 + q * 1.3f, 13.5f * k, s * 3.5f }, 1.25f, .25f, SM_BONE, 1, 7); } c.arc({ 0, -4 * k, 0 }, { -1, -6.5f * k, 0 }, { -3, -7.5f * k, 0 }, 1, .3f, SM_BONE);
        break; }
    case 3: {   // faces. Half of them scream
        const bool lit = (i * 5 + 1) % 3 != 0; screamHead(c, { 0, -2.5f * k, 1 }, 6.2f * k, -.35f + sr(i, 1) * 1.1f, (sr(i, 2) - .5f) * 1.1f, lit ? .5f + sr(i, 3) * .8f : .05f, i * 2 + 1, lit); c.bar({ -6, -.5f, -2.5f }, { 6, -.5f, -2.5f }, 4 * k, 4 * k, SM_FLESH);
        for (int q = 0; q < 2; q++) for (int s = -1; s <= 1; s += 2) { float x = -2.5f + q * 5, v = (s > 0 ? w : wf) * (q ? -1 : 1); V3 kn = { x + 2.5f + v * .5f, 8.5f * k, s * 4.5f }; c.bar({ x, 3 * k, s * 2.f - 1 }, kn, 1.1f, .7f, SM_BONE); c.ball(kn, 1, SM_BONE); c.bar(kn, { x - .5f + v * 1.4f, 15 * k, s * 3.5f }, .8f, .3f, SM_BONE); }
        break; }
    case 4: {   // bones in brass and thorns, a vial in each
        c.bar({ -4, 0, 0 }, { 4, 0, 0 }, 2.5f * k, 2.5f * k, SM_BONE); c.ball({ 3.6f, -1.6f, 1 }, 2.5f * k, SM_BONE); c.ball({ 3.6f, 1.6f, 1 }, 2.4f * k, SM_BONE); c.ball({ -4, 0, 0 }, 2.9f * k, SM_BONE);
        for (int s = -1; s <= 1; s += 2) c.bar({ s * 2.3f, -3.4f * k, 3 * k }, { s * 2.3f, 3.6f * k, 3 * k }, .8f, .8f, SM_BRASS); c.bar({ -2.3f, -3.6f * k, 3 * k }, { 2.3f, -3.6f * k, 3 * k }, 1.1f, 1.1f, SM_BRASS); c.bar({ -2.3f, 3.8f * k, 3 * k }, { 2.3f, 3.8f * k, 3 * k }, 1.1f, 1.1f, SM_BRASS); c.bar({ 0, -2.2f * k, 3 * k }, { 0, 2.4f * k, 3 * k }, 1.7f, 1.7f, SM_LIFE);
        { float e = 1e9f; V3 o = {}; for (int j = 0; j <= 8; j++) { float a = j * .9f + i, x = -5 + j * 1.25f; V3 v = { x, cosf(a) * 4.3f * k, sinf(a) * 4.3f * k }; if (j) e = tmin(e, sdBar(P, o, v, .6f, .6f)); if (j & 1) c.bar(v, { v.x + 1, v.y * 1.8f, v.z * 1.7f }, .6f, .1f, SM_RUST); o = v; } c.add(e, SM_RUST); }
        c.arc({ 0, -4 * k, 1 }, { 0, -8 * k, 1 }, { -3.5f, -10.5f * k, 0 }, 1.2f, .2f, SM_BRASS);
        for (int s = -1; s <= 1; s += 2) { float q = s > 0 ? w : wf; V3 kn = { 3 + q * .6f, 8.5f * k, s * 5.f }; c.bar({ 0, 2, s * 2.f }, kn, 1.1f, .9f, SM_BONE); c.ball(kn, 1.5f, SM_BRASS); c.arc(kn, { 4 + q, 12 * k, s * 5.f }, { -1 + q * 1.5f, 15 * k, s * 3.5f }, 1, .2f, SM_BONE); }
        break; }
    case 5: {   // a chain of saw teeth around a groove of blood
        c.add(sdBox(P, { 0, 0, 0 }, { 2.9f, 4.6f * k, 2.1f }, .6f), i & 1 ? SM_IRON : SM_RUST); c.cut(sdBox(P, { 0, 0, 2.8f }, { 4, 1.5f * k, 1.4f }, .3f), SM_DARK); c.bar({ -3, 0, 1.2f }, { 3, 0, 1.2f }, 1.15f * k, 1.15f * k, SM_LIFE); c.ball({ 0, -3.1f * k, 2.1f }, .8f, SM_IRON); c.ball({ 0, 3.1f * k, 2.1f }, .8f, SM_IRON);
        for (int s = -1; s <= 1; s += 2) { bool chip = sr(i, 7 + s) > .86f; float l = (chip ? 3.f : 7.5f + sr(i, 9 + s) * 2.5f) * k; V3 q = P; q.z *= 2; float e = sdBar(q, { -.6f, s * 3.6f * k, 0 }, { s > 0 ? 3.4f : -3.4f, s * (4 * k + l), 0 }, 2.7f, chip ? 1.2f : .1f) * .55f; c.add(e, SM_IRON); if (c.d == e && t > .5f && fabsf(P.y) > (13.5f - 9 * (t - .5f)) * k) c.m = fabsf(P.y) > (15 - 9 * (t - .5f)) * k ? SM_HOT : SM_LIFE; }
        break; }
    case 6: {   // cracked ice, with somebody in it
        V3 q = spun(P, (sr(i, 1) - .5f) * .9f); q = yawed(q, .6f + sr(i, 2)); c.add(sdBox(q, { 0, 0, 0 }, { 4.8f * k, 5 * k, 4.6f * k }, .3f), SM_ICE); q = yawed(spun(P, .8f + sr(i, 3)), .3f); c.add(sdBox(q, { 0, 0, 0 }, { 4.6f * k, 4.2f * k, 4.6f * k }, .2f), SM_ICE);
        for (int j = 0; j < 2; j++) { float a = (sr(i, 4 + j) - .7f) * 1.4f, l = (8 + sr(i, 6 + j) * 6) * k; c.bar({ j * 3.f - 1.5f, -2, j * 2.f - 1 }, { j * 3.f - 1.5f + sinf(a) * l, -2 - cosf(a) * l, j * 2.f - 1 }, 1.9f, .1f, SM_ICE); }
        for (int s = -1; s <= 1; s += 2) { float v = s > 0 ? w : wf; V3 kn = { 3.5f + v * .6f, 7.5f * k, s * 5.5f }; c.bar({ 0, 2, s * 2.f }, kn, 1.5f, 1.3f, SM_ICE); c.bar(kn, { -1 + v * 1.5f, 16 * k, s * 3.5f }, 1.5f, .1f, SM_ICE); }
        break; }
    default: {   // what lies around on the islands: slabs, roots, arms that end in hands
        const float big = k * (.72f + sr(i, 5) * .62f); V3 q = spun(P, (sr(i, 1) - .6f) * 1.5f); q.y += 6.5f * big; float h = 6.5f * big, r = 3.6f * big, y = q.y, edge = y < 0 ? sqrtf(q.x * q.x + y * y) - r : fabsf(q.x) - r; edge = tmax(edge, y - h); edge = tmax(edge, q.x * (i & 1 ? .8f : -.75f) - y * .7f - (3.6f + sr(i, 3) * 1.4f) * k); float th = 1.6f; if (edge < -.9f && y < 3) th -= .4f; bool cross = (fabsf(q.x) < .55f && y > -2.2f && y < 2.8f) || (fabsf(q.x) < 1.7f && y > -1 && y < .1f); if (cross && edge < -.5f) th -= .8f; c.add(tmax(edge, fabsf(q.z - 1) - th) * .75f, SM_STONE);
        for (int s = 0; s < 3; s++) { V3 o = {}; float e = 1e9f; for (int j = 0; j <= 6; j++) { float a = (i * 6 + j) * .55f + s * 2.1f; V3 v = { 6 - j * 2.f, 1 + cosf(a) * 2.5f * k, sinf(a) * 2.7f * k }; if (j) e = tmin(e, sdBar(P, o, v, 1.5f * k, 1.5f * k)); o = v; } c.add(e, SM_ROOT); }
        for (int s = -1; s <= 1; s += 2) { float v = s > 0 ? w : wf; V3 el = { 4 + v * .7f, 7 * k, s * 5.5f }, wr = { .5f + v * 1.3f, 12.5f * k, s * 4.5f }; c.bar({ -1, 2, s * 2.f }, el, 1.5f, 1, SM_SKIN); c.ball(el, 1.35f, SM_SKIN); c.bar(el, wr, 1.15f, .8f, SM_SKIN); c.egg(wr + V3{ .4f, .8f, 0 }, { 1.6f, 1.2f, 1.5f }, SM_SKIN); for (int f = 0; f < 4; f++) { V3 kn = wr + V3{ 2.6f - f * 1.5f, .9f, s * .8f }, tip = wr + V3{ 4.4f - f * 2.3f, 3.6f * k, s * 1.2f }; c.bar(wr, kn, .6f, .65f, SM_SKIN); c.bar(kn, tip, .6f, .25f, SM_SKIN); } }
        break; }
    }
}
static void styleHead(Clay& c, int style) {
    const float R = 9; const V3 at = { 7, -3.5f, 0 };
    switch (style) {
    case 0: skullHead(c, at, R, 1.0f, .42f, 2, SM_IRON, 1); c.ball({ 5, .5f, 5.6f }, 1.9f, SM_BRASS); c.arc({ 3, -10, 1 }, { 2, -17, 1 }, { -7, -17, 0 }, 1.9f, .2f, SM_IRON, 1.5f); c.arc({ 7, -11, -1 }, { 8, -18, -1 }, { 0, -21, -1 }, 1.7f, .2f, SM_IRON, 1.5f); for (int i = 0; i < 5; i++) { float a = -2.5f + i * .42f; c.ball({ 5.5f + cosf(a) * 7.6f, -6 + sinf(a) * 6.2f, 3.5f }, .7f, SM_BRASS); } break;
    case 1: {   // a horse
        c.egg({ 3, -3.5f, 0 }, { 6, 5, 4.2f }, SM_BONE); c.d = melt(c.d, sdBar(c.p, { 5, -3.5f, 0 }, { 22, 4.5f, 0 }, 4, 2.3f), 3); c.d = melt(c.d, sdBar(c.p, { 2, -1, 2.6f }, { 12, 2.5f, 2.6f }, 1.2f, .9f), 1.2f); { V3 q = spun(c.p - V3{ 7.2f, -4.1f, 4 }, .45f); c.cut(sdEgg(q, { 0, 0, 0 }, { 3, 1.7f, 2.6f }), SM_DARK); } c.cut(sdEgg(c.p, { 12, 3.6f, 3.4f }, { 4, 1, 1.6f }), SM_DARK); c.cut(sdEgg(c.p, { 19.5f, 1.4f, 2 }, { 3.2f, 1.1f, 2.4f }), SM_DARK); c.ball({ 7.9f, -3.8f, 2.2f }, .85f, SM_LIFE);
        c.arc({ 1, 1, 2.5f }, { 1, 9, 2.5f }, { 8, 8.5f, 2.3f }, 1.9f, 1.3f, SM_BONE); c.bar({ 8, 8.5f, 2.3f }, { 21, 11.5f, 1 }, 1.4f, .9f, SM_BONE); for (int i = 0; i < 6; i++) { float x = 11.f + i * 1.9f, y = 1.3f + (x - 5) * .47f; c.bar({ x, y + .8f, 1.7f }, { x + .2f, y + 2.7f, 1.7f }, .85f, .6f, SM_BONE); c.bar({ x, 8.3f + i * .45f, 1.8f }, { x, 6.8f + i * .5f, 1.8f }, .7f, .5f, SM_BONE); } c.arc({ 1, -7, 1 }, { -2, -13, 1 }, { -10, -14, 0 }, 1.5f, .2f, SM_IRON, 1.7f); break; }
    case 2: { skullHead(c, at, R, 1.0f, .30f, 3, SM_BONE, 0); V3 q = c.p - at; if (c.m == SM_BONE && vnoise(q.x * .32f + 20, q.y * .32f + 20, 41) + (q.y > 1 && q.y < 7 && q.x < 4 ? .25f : 0) - (q.x > 5 ? .2f : 0) > .52f) { c.m = SM_FLESH; c.d -= .25f + .2f * sinf(q.y * 2.1f + q.x * 1.1f); } c.ball({ 12.3f, -3.2f, 4.2f }, 1.75f, SM_WHITE); c.ball({ 13.2f, -3.1f, 5.1f }, .95f, SM_LIFE);
        { V3 h = spun(c.p - V3{ -7.5f, -3.2f, 4.5f }, -.5f); float e = melt(sdEgg(h, { 0, 1, 0 }, { 3.7f, 5.4f, 3.3f }), sdEgg(h, { -2.2f, -2.4f, .3f }, { 2.8f, 2.9f, 2.8f }), 1); e = melt(e, sdEgg(h, { 2.4f, -2.6f, .2f }, { 2.3f, 2.4f, 2.4f }), .8f); float g = fabsf(h.x - .5f - sinf(h.y * .6f) * .8f); c.add(e + (vnoise(h.x * .9f + 30, h.y * .6f + 30, 3) - .5f) * .7f, SM_LIFE); if (c.m == SM_LIFE && g < .45f && h.y > -2.5f) c.m = SM_BONE; else if (c.m == SM_LIFE && vnoise(h.x * .8f + 9, h.y * .5f + 50, 8) > .5f) c.m = SM_FLESH; c.arc({ -6.5f, -8, 4.5f }, { -7.5f, -14, 4 }, { -12, -12, 3 }, 1.5f, 1.1f, SM_LIFE); } c.arc({ -6, -7.5f, 4 }, { -4, -12, 4 }, { 1, -9, 3 }, 1.3f, 1, SM_FLESH); c.arc({ -9, -7.5f, 4 }, { -10, -12, 3 }, { -14, -8, 2 }, 1.2f, .8f, SM_FLESH); feelers(c, SM_FLESH, .9f); break; }
    case 3: screamHead(c, { 6, -6, 0 }, 8.6f, .95f, 0, .75f, 4, true); feelers(c, SM_BONE, .8f); break;
    case 4: { skullHead(c, at, R, 1.0f, .10f, 5, SM_BONE, 1); V3 o = { 3, -5, -4 }; for (int i = 0; i < 13; i++) { float a = -PI * .5f + (i - 6) * .36f; if (i == 9) continue; V3 u = { cosf(a), sinf(a), 0 }; float l = i & 1 ? 15.5f : 18.5f; c.bar(o + u * 9, o + u * l, 1, .15f, SM_IRON); } { V3 q = c.p - o; float r = sqrtf(q.x * q.x + q.y * q.y) - 12, e = sqrtf(r * r + q.z * q.z) - .95f; if (!(q.x > 7 && q.y > -5)) c.add(e, SM_BRASS); } for (int i = 0; i < 4; i++) { float x = 3.f + i * 3; c.bar({ x, -9.6f + i * .7f, 4.6f }, { x + 3, -8.9f + i * .7f, 4.6f - i * .3f }, 1, 1, SM_BRASS); c.bar({ x + 1, -9.5f + i * .7f, 4.6f }, { x + 1.4f, -13.5f + i * .7f, 5 }, .8f, .1f, SM_BRASS); } break; }
    case 5: { skullHead(c, at, R, 1.0f, -1, 6, SM_BONE, 1); V3 q = c.p; q.z *= .6f; c.add(sdBar(q, { 1, 5, 0 }, { 18, 12, 0 }, 2.6f, 1.6f) * .8f, SM_IRON); for (int i = 0; i < 6; i++) { float x = 6.f + i * 2.3f, y = 5 + (x - 1) * .41f; c.bar({ x, y, 3.4f }, { x - .8f, y - 5.2f, 4.2f }, 1.35f, .1f, SM_IRON); } c.ball({ 2, 3, 4.5f }, 2, SM_RUST); for (int i = 0; i < 4; i++) { float x = -1.f + i * 3.6f, y = -10.5f - sinf(i * .9f + .3f) * 1.8f; c.bar({ x, y + 2, 0 }, { x - 3, y - 4.5f, 0 }, 2, .1f, SM_IRON); } break; }
    case 6: skullHead(c, at, R, 1.0f, .25f, 7, SM_ICE, 1); for (int i = 0; i < 5; i++) { float a = -2.75f + i * .34f, l = 10 + sr(i, 31) * 6; c.bar({ 4 + cosf(a) * 4, -6 + sinf(a) * 4, 0 }, { 4 + cosf(a) * (4 + l), -6 + sinf(a) * (4 + l), i % 2 * 2.f - 1 }, 2.3f, .1f, SM_ICE); } for (int i = 0; i < 4; i++) c.bar({ 6.5f + i * 2.4f, 5.5f, 3 }, { 6 + i * 2.4f, 10 + sr(i, 33) * 4, 3 }, 1.1f, .1f, SM_ICE); break;
    default: skullHead(c, at, R, .95f, .36f, 4, SM_BONE, 2); c.arc({ 0, 2, 3 }, { -1, -8, 7 }, { 5, -12.5f, 3 }, 1.1f, .6f, SM_ROOT); c.arc({ 5, -12.5f, 3 }, { 9, -19, 2 }, { 17, -17, 2 }, .8f, .2f, SM_ROOT); c.arc({ 2, -12, -1 }, { 0, -19, -2 }, { 8, -22, -2 }, .9f, .2f, SM_ROOT); c.arc({ 0, 3, 3 }, { 4, 7, 7 }, { 9, 5.5f, 5 }, 1, .4f, SM_ROOT); break;
    }
}
static const int STYLE_N[8] = { 9, 10, 12, 7, 9, 18, 10, 8 };
struct StylePose { float x[20], y[20], a[20]; int n; float step; };
static StylePose stylePose(int style) { StylePose o; o.n = STYLE_N[style]; o.step = 80.f / o.n; for (int i = 0; i < o.n; i++) { float x = -(i + .35f) * o.step; o.x[i] = x; o.y[i] = 2.6f * sinf(x * .075f); o.a[i] = atanf(2.6f * .075f * cosf(x * .075f)); } return o; }
static Clay styleAt(const StylePose& o, int style, V3 p) {
    Clay all; all.p = p; if (p.x > -19) styleHead(all, style); float skip = 1e9f;
    for (int i = 0; i < o.n; i++) { float dx = p.x - o.x[i], ax = fabsf(dx) - o.step * .5f - 9; if (ax > 0) { skip = tmin(skip, ax + 2); continue; } float t = i / (o.n - 1.f), w = sinf(i * 1.15f) * 2.2f, wf = sinf(i * 1.15f + 2) * 2.2f; Clay c; V3 q = { dx, p.y - o.y[i], p.z }; c.p = spun(q, o.a[i]); segment(c, style, i, o.n, t, w, wf); if (c.d < all.d) { all.d = c.d; all.m = c.m; } }
    { int l = o.n - 1; Clay c; c.p = { p.x - o.x[l], p.y - o.y[l], p.z }; if (c.p.x < 8) { static const int M[8] = { SM_IRON, SM_IRON, SM_BONE, SM_BONE, SM_BRASS, SM_IRON, SM_ICE, SM_ROOT }; for (int s = -1; s <= 1; s += 2) c.arc({ -o.step * .4f, 0, s * 1.5f }, { -o.step * .4f - 8, -1.f + s * 3, s * 2.f }, { -o.step * .4f - 14, 3.f + s * 4.5f, s * 2.f }, 1.4f, .2f, M[style]); if (c.d < all.d) { all.d = c.d; all.m = c.m; } } }
    if (all.d > skip) all.d = skip; return all;
}
static u32 styleMix(u32 a, u32 b, float t) { u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (u32)((a >> s & 255) * (1 - t) + (b >> s & 255) * t + .5f) << s; return o; }
static u32 styleColor(int m, float v, int slot) {   // v: 0 to 1
    static const u32 C[8] = { 0xff252b, 0x2f78ff, 0xffd420, 0x35e04a, 0xff4fc8, 0x28ecec, 0xff8418, 0x9a48ff }; const u32* S = HUE_PAL[slot]; int i = tclamp((int)(v * 8), 0, 7);
    auto ramp = [&](u32 a, u32 b, u32 c, u32 d, float tint) { float u = i / 7.f * 3; u32 k = u < 1 ? styleMix(a, b, u) : u < 2 ? styleMix(b, c, u - 1) : styleMix(c, d, u - 2); return RAW(styleMix(k, C[slot], tint)); };
    switch (m) {
    case SM_IRON: return METAL[0][i]; case SM_BRASS: return METAL[1][i]; case SM_RUST: return METAL[2][i]; case SM_DARK: return METAL[0][tmin(i, 1)];
    case SM_BONE: return ramp(0x0c0509, 0x5c4440, 0xb8a088, 0xfff6e4, .10f); case SM_FLESH: return S[tclamp(3 + (int)(v * 8.5f), 3, 10)]; case SM_ICE: return ramp(0x05070f, 0x1d3348, 0x5f8ba6, 0xf2fdff, .06f);
    case SM_STONE: return ramp(0x08060b, 0x332e3a, 0x6f6a74, 0xc9c4c6, .03f); case SM_ROOT: return ramp(0x0a0405, 0x2c1a14, 0x5d3f2b, 0xa98a63, .03f); case SM_SKIN: return ramp(0x0c0509, 0x4a3a3c, 0x94807a, 0xe8d8c8, .08f);
    case SM_LIFE: return S[tclamp(7 + (int)(v * 5), 7, 11)]; case SM_HOT: return v < .42f ? S[11] : v < .58f ? S[12] : v < .8f ? S[0] : PURE; case SM_THROAT: return S[tclamp(5 + (int)(v * 6), 5, 11)]; case SM_WHITE: return i < 3 ? S[2] : i < 5 ? S[1] : PURE; } return METAL[0][0];
}
struct StylePic { int w, h; float ox, oy; std::vector<u32> c; };
static StylePic drawStyle(int style, int slot, float k, int ss) {   // k: pixels per unit
    const StylePose o = stylePose(style); StylePic g; g.w = (int)(126 * k); g.h = (int)(46 * k) + 2; g.ox = 98 * k; g.oy = 25 * k; g.c.assign(g.w * g.h, CLEAR); const V3 L = { -.52f, -.68f, .52f }, Hv = { -.30f, -.39f, .87f };
    struct Px { float v; int m; float ny; }; std::vector<Px> px(g.w * g.h, Px{ 0, 0, 0 });
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
        float sum = 0, sy = 0; int hit = 0, votes[16] = {}; for (int s = 0; s < ss * ss; s++) {
            V3 p = { (x + (s % ss + .5f) / ss - g.ox) / k, (y + (s / ss + .5f) / ss - g.oy) / k, 13 }; Clay c; bool on = false; for (int q = 0; q < 110 && p.z > -12; q++) { c = styleAt(o, style, p); if (c.d < .05f) { on = true; break; } p.z -= tmax(c.d * .75f, .06f); } if (!on) continue; hit++; int m = c.m; auto D = [&](V3 q) { return styleAt(o, style, q).d; };
            const float E = .12f; float n1 = D(p + V3{ E, -E, -E }), n2 = D(p + V3{ -E, -E, E }), n3 = D(p + V3{ -E, E, -E }), n4 = D(p + V3{ E, E, E }); V3 n = { n1 - n2 - n3 + n4, -n1 - n2 + n3 + n4, -n1 + n2 - n3 + n4 }; n = n * (1 / tmax(len3(n), 1e-5f));
            float ao = 1, sh = 1; for (int q = 1; q <= 3; q++) { float t = q * .9f; ao -= tmax(0.f, t - D(p + n * t)) * .30f / q; } ao = sat(ao); for (float t = .5f; t < 11 && sh > .03f;) { float q = D(p + n * .15f + L * t); sh = tmin(sh, sat(6 * q / t)); t += tclamp(q, .35f, 2.f); }
            float dif = tmax(0.f, dot3(n, L)), e = tmax(0.f, dot3(n, Hv)), v, far_ = p.z < -1.5f ? .55f : 1; float noise = vnoise(p.x * .9f + 200, p.y * .9f + 200, 31 + style) - .5f, fine = vnoise(p.x * 2.6f + 300, p.y * 2.6f + 300, 77) - .5f;
            switch (m) {
            case SM_IRON: case SM_BRASS: case SM_RUST: v = .15f + .42f * dif * sh + .55f * powf(e, 14) * sh + .05f * ao + noise * .16f + fine * .08f; if (m == SM_IRON && vnoise(p.x * .5f + 90, p.y * .5f + 90, 91) > .68f && v < .55f) m = SM_RUST; break;
            case SM_ICE: { float crack = tmin(fabsf(vnoise(p.x * .19f + 60, p.y * .23f + p.z * .1f + 60, 13) - .5f), p.x > -1 ? 1.f : fabsf(vnoise(p.x * .17f + 20, p.y * .26f - p.z * .1f + 80, 14) - .5f)); v = .16f + .40f * dif * sh + .6f * powf(e, 30) * sh + .22f * (1 - fabsf(n.z)); if (crack < .013f) { m = SM_LIFE; v = .8f; } else if (crack < .04f) v += .12f; else { float r = fabsf(sinf(p.x * .95f)), q = fabsf(p.y - 1); if (p.x < -3 && (q < 1.1f || (r > .86f && q < 4.4f))) v = v * .6f + .34f; } break; }
            case SM_THROAT: v = .15f + .7f * sat(n.z) * ao + noise * .5f; break;
            case SM_LIFE: case SM_HOT: case SM_WHITE: v = .35f + .35f * tmax(0.f, n.z) + .25f * tmax(0.f, n.y) + noise * .5f + (e > .965f ? .6f : 0); if (m == SM_LIFE && e > .985f) m = SM_HOT; break;
            case SM_FLESH: v = .14f + .62f * dif * sh + .45f * powf(e, 18) * sh + .10f * ao + noise * .2f; break;
            default: v = .08f + .10f * ao + .86f * dif * (.15f + .85f * sh) * (.4f + .6f * ao) + noise * .18f + fine * .10f; if (m == SM_BONE && fabsf(vnoise(p.x * .45f + 70, p.y * .7f + 70, 55) - .5f) < .016f) v *= .55f; }   // hairline cracks
            if (m < SM_LIFE) v += .24f * ao * tmax(0.f, n.x * .62f - n.y * .1f + n.z * .45f - .25f);   // some light from the front, so that the face isn't in the dark
            if (m < SM_LIFE) v = v * (.45f + .55f * ao) * far_; sum += v; sy += n.y; votes[m]++;
        }
        if (hit * 2 < ss * ss) continue; int best = 1; for (int q = 2; q < 16; q++) if (votes[q] * (q >= SM_LIFE ? 2 : 1) > votes[best] * (best >= SM_LIFE ? 2 : 1)) best = q; px[y * g.w + x] = { sum / hit, best, sy / hit };
    }
    auto at = [&](int x, int y) { return (unsigned)x < (unsigned)g.w && (unsigned)y < (unsigned)g.h ? px[y * g.w + x].m : 0; };
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
        const Px& q = px[y * g.w + x]; u32& out = g.c[y * g.w + x]; if (!q.m) { if (at(x - 1, y) || at(x + 1, y) || at(x, y - 1) || at(x, y + 1)) out = METAL[0][0]; continue; } float v = q.v; if (ss > 2) { float m = 0; int n = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (at(x + i, y + j)) { m += px[(y + j) * g.w + x + i].v; n++; } v += (v - m / n) * .6f; }
        if (q.ny > .72f && q.m < SM_LIFE && v < .45f && v > .06f && bayer8(x, y) < 40) { out = SPIDER_PAL[8]; continue; } out = styleColor(q.m, v + (bayer8(x, y) / 64.f - .5f) * .09f, slot); }
    return g;
}
static void styleTests() {
    LOG("---- eight styles for the centipede ----"); isleNew(0); double t = nowUs(); static const int SLOT[8] = { 0, 3, 0, 7, 2, 6, 5, 1 }, OTHER[8] = { 5, 0, 4, 2, 7, 1, 3, 6 }; static StylePic big[8], small_[8], other[8];
    par(24, [&](int i) { int s = i % 8; if (i < 8) big[s] = drawStyle(s, SLOT[s], 2.9f, 2); else (i < 16 ? small_ : other)[s] = drawStyle(s, i < 16 ? SLOT[s] : OTHER[s], 1, 4); });
    auto put = [](const StylePic& p, int x, int y) { for (int j = 0; j < p.h; j++) for (int i = 0; i < p.w; i++) { u32 c = p.c[j * p.w + i]; if (c != CLEAR && (unsigned)(x + i) < (unsigned)W && (unsigned)(y + j) < (unsigned)H) FB[(y + j) * W + x + i] = c; } };
    auto back = [] { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = vnoise(x / 60.f, y / 24.f, 5) * .9f + vnoise(x / 9.f, y / 5.f, 6) * .5f + bayer8(x, y) / 64.f * .5f; FB[y * W + x] = SPIDER_PAL[v > 1.15f ? 5 : v > .8f ? 4 : 3]; } };
    const int ROW = 130; static u32 sheet[ROW * 4 * W]; for (int page = 0; page < 2; page++) { for (int r = 0; r < 4; r++) { int s = page * 4 + r; back(); put(big[s], 0, 100); text(392, 122, STYLE_NAME[s], PURE); put(small_[s], 372, 150); put(other[s], 498, 150); paintRest(0); memcpy(&sheet[r * ROW * W], &FB[102 * W], ROW * W * 4); } writePNG(fmt("test_results/09_styles%d.png", page + 1).c_str(), 0, 0, W, ROW * 4, 3, sheet, W); }
    for (int s = 0; s < 8; s++) { back(); put(big[s], 4, 20); paintRest(0); writePNG(fmt("test_results/09_style_%d.png", s + 1).c_str(), 0, 0, 375, 160, 4); }
    LOG("drawn in %.1f s", (nowUs() - t) / 1e6);
}
