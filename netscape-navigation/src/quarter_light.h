// quarter_light.h - the light of Quarter-Life. It is worked out once: every surface gets a coarse picture of the light on it, one dot for each LUXEL
// meters, in color and with shadows. Light goes through the building in straight lines and bounces once. Hardly anything else is bright.
#pragma once
#include "quarter_tex.h"

struct QlLamp {                                              // PANEL: a flat lamp that shines along `way`. BULB: also a bit to the sides. SPOT: a narrow cone
    enum { PANEL, BULB, SPOT }; V3 at; C4 c; V3 way; int kind; float wide;   // wide: half of its size, that makes the shadows soft
};
struct QlLight {
    static constexpr float LUXEL = .36f, RANGE = 11; std::vector<QlLamp> lamps; std::vector<HvBox> boxes;
    static u32 pack(C4 c) { auto q = [](float v) { return (u32)clampv(v * 128 + .5f, 0.f, 255.f); }; return q(c.r) << 16 | q(c.g) << 8 | q(c.b); }   // 128 is as bright as the picture itself
    static C4 more(C4 a, C4 b, float k) { return { a.r + b.r * k, a.g + b.g * k, a.b + b.b * k, 1 }; }

    // the first box in the direction d, closer than t. n: which way its side looks
    float hit(V3 o, V3 d, float t, V3* n = nullptr) const {
        const float P[3] = { o.x, o.y, o.z }, D[3] = { d.x, d.y, d.z }; float I[3]; for (int k = 0; k < 3; k++) I[k] = fabsf(D[k]) < 1e-7f ? 1e9f : 1 / D[k];
        for (const HvBox& b : boxes) {
            const float lo[3] = { b.x - b.hx, b.y - b.hy, b.z0 }, hi[3] = { b.x + b.hx, b.y + b.hy, b.z1 }; float a = 1e-4f, z = t; int from = -1;
            for (int k = 0; k < 3 && a < z; k++) { float p = (lo[k] - P[k]) * I[k], q = (hi[k] - P[k]) * I[k]; if (p > q) std::swap(p, q); if (p > a) { a = p; from = k; } z = std::min(z, q); }
            if (a < z && from >= 0) { t = a; if (n) *n = V3{ from == 0 ? 1.f : 0.f, from == 1 ? 1.f : 0.f, from == 2 ? 1.f : 0.f } * (D[from] > 0 ? -1.f : 1.f); }
        }
        return t;
    }
    C4 direct(V3 p, V3 n, int soft) const {                  // soft: how many places on the lamp are asked
        C4 o = { 0, 0, 0, 1 }; static const V2 AT[4] = { { -.6f, -.4f }, { .5f, -.6f }, { -.4f, .6f }, { .6f, .5f } };
        for (auto& l : lamps) {
            if (dot(l.at - p, l.at - p) > RANGE * RANGE) continue; const V3 a = norm(fabsf(l.way.z) > .7f ? V3{ 1, 0, 0 } : V3{ 0, 0, 1 }), b = hvCross(l.way, a);
            for (int i = 0; i < soft; i++) {
                const V3 at = soft == 1 ? l.at : l.at + a * (AT[i].x * l.wide) + b * (AT[i].y * l.wide), d = at - p; const float r = len(d); const V3 e = d * (1 / r); const float c = dot(n, e), s = -dot(l.way, e); if (c <= 0 || (l.kind != QlLamp::BULB && s <= 0)) continue;
                const float out = l.kind == QlLamp::PANEL ? s : l.kind == QlLamp::SPOT ? smooth(.62f, .92f, s) * 1.6f : .45f + .55f * std::max(0.f, s), k = c * out / (r * r + .35f) * smooth(RANGE, RANGE * .7f, r); if (k * std::max(l.c.r, l.c.g) < .004f) continue; if (hit(p, e, r - .02f) >= r - .021f) o = more(o, l.c, k / soft);
            }
        }
        return o;
    }
    C4 full(V3 p, V3 n, int soft) const {
        p = p + n * .015f; C4 o = direct(p, n, soft); const int N = 20; const V3 a = norm(fabsf(n.z) > .5f ? hvCross(n, { 1, 0, 0 }) : hvCross(n, { 0, 0, 1 })), b = hvCross(n, a); float open = 0; C4 round = { 0, 0, 0, 1 };
        for (int i = 0; i < N; i++) { const float r = sqrtf((i + .5f) / N), w = i * 2.39996f; const V3 d = a * (r * cosf(w)) + b * (r * sinf(w)) + n * sqrtf(1 - r * r); V3 m = n; const float t = hit(p, d, 9, &m); open += sat(t / 1.3f); if (t < 9) round = more(round, direct(p + d * (t - .02f), m, 1), 1.f / N); }
        open /= N; o = more(o, { round.r * 1.02f, round.g * .96f, round.b * .88f, 1 }, .52f); o = more(o, { .040f, .046f, .062f, 1 }, open * open);   // what bounced off the walls, and a trace of blue so that nothing is quite black
        const float m = std::max(o.r, std::max(o.g, o.b)), k = m > 1e-4f ? powf(m, .80f) / m : 1; const float top = m * k; return mulc(o, k * (top > 1 ? (1 + .55f * (top - 1)) / top : 1));   // a screen of that time shows the dark brighter, and does not get much brighter than white
    }
    // the picture of light for one surface
    void bake(HvQuad& q, std::vector<u32>& map) const {
        if (q.glow) return; q.lw = clampv((int)ceilf(len(q.u) / LUXEL) + 1, 2, 64); q.lh = clampv((int)ceilf(len(q.v) / LUXEL) + 1, 2, 64); map.resize((size_t)q.lw * q.lh);
        const float a = std::min(.2f, .03f / len(q.u)), b = std::min(.2f, .03f / len(q.v)); for (int y = 0; y < q.lh; y++) for (int x = 0; x < q.lw; x++) map[(size_t)y * q.lw + x] = pack(full(q.o + q.u * clampv(x / (float)(q.lw - 1), a, 1 - a) + q.v * clampv(y / (float)(q.lh - 1), b, 1 - b), q.n, 4));
    }
};
