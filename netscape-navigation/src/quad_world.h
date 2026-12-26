// quad_world.h - what the 3D games Hoover! and Room are built from: flat walls with pictures and baked light on them, the boxes that
// throw shadows, and the things one runs into. Meters. x goes east, y north, z up. The painter for it is quad_view.h.
#pragma once

static V3 hvCross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static float hvEdge(float u, float v) { return std::min(std::min(u, 1 - u), std::min(v, 1 - v)); }
static float hvNoise(float u, float v, int k, int s) { return pnoise(u * k, v * k, k, k, s); }
static C4 hvWood(float u, float v, u32 dark, u32 light, int s) {   // the grain runs along v
    const float bend = .10f * hvNoise(u, v, 3, s), ring = .5f + .5f * sinf((u + bend) * TAU * 7), fine = pnoise(u * 64, v * 4, 64, 4, s + 1);
    return mixc(hex(dark), hex(light), .15f + .45f * ring + .4f * fine);
}

struct HvTex {   // a square picture, with smaller versions of itself for the distance
    int bits = 0; std::vector<u32> m[8];
    template <class P> void make(P paint, int b) {           // paint: from a place, u to the right and v up, both 0 to 1, to a color
        bits = b; const int n = 1 << b; m[0].resize((size_t)n * n);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const C4 c = paint((x + .5f) / n, (y + .5f) / n); m[0][(size_t)y * n + x] = toU(c) | (u32)(sat(c.a) * 255) << 24; }
        for (int l = 1; l < 8 && l <= b; l++) { const int w = n >> l; m[l].resize((size_t)w * w); for (int y = 0; y < w; y++) for (int x = 0; x < w; x++) { u32 o = 0; for (int s = 0; s < 32; s += 8) { u32 k = 2; for (int i = 0; i < 4; i++) k += m[l - 1][(size_t)(y * 2 + (i >> 1)) * w * 2 + x * 2 + (i & 1)] >> s & 255; o |= k / 4 << s; } m[l][(size_t)y * w + x] = o; } }
    }
};

struct HvQuad { V3 o, u, v, n; int tex; float su, sv; int lw = 0, lh = 0; std::vector<u8> light; bool glow = false; };   // a corner, two edges, and how often the picture repeats along them
struct HvBox { float x, y, hx, hy, z0, z1, c, s; };          // turned around its middle; c, s: how much
struct HvOb { float x, y, hx, hy, c, s, r, top; };           // what one runs into: a box, or a circle if r is not 0. top: how high one has to jump
static float hvObDist(const HvOb& b, float x, float y, V2& n) {
    const float dx = x - b.x, dy = y - b.y; if (b.r > 0) { const float l = std::max(1e-5f, hypotf(dx, dy)); n = { dx / l, dy / l }; return l - b.r; }
    const float u = dx * b.c + dy * b.s, v = dy * b.c - dx * b.s, a = fabsf(u) - b.hx, e = fabsf(v) - b.hy; float p, q, d;
    if (a > 0 && e > 0) { d = hypotf(a, e); p = a / d; q = e / d; } else if (a > e) { d = a; p = 1; q = 0; } else { d = e; p = 0; q = 1; }
    if (u < 0) p = -p; if (v < 0) q = -q; n = { p * b.c - q * b.s, p * b.s + q * b.c }; return d;
}

struct QuadWorld {
    std::vector<HvTex> tex; std::vector<HvQuad> quads; std::vector<HvBox> boxes; std::vector<HvOb> obs;
    float eyeTop = .5f, eyeLow = .05f;                       // nobody ever sees the top of what is higher, or the underside of what is lower
    int lid = 0;                                             // the picture on top of a barrel

    void quad(V3 o, V3 u, V3 v, int t, float su, float sv, bool glow = false) { HvQuad q; q.o = o; q.u = u; q.v = v; q.n = norm(hvCross(u, v)); q.tex = t; q.su = su; q.sv = sv; q.glow = glow; quads.push_back(q); }
    // size: how many meters one picture is wide; front: another picture for the side that looks to `side` (0 south, 1 east, 2 north, 3 west), fn of them next to each other
    void box(float x0, float y0, float z0, float x1, float y1, float z1, int t, float size, int side = -1, int front = 0, float fn = 1, float turn = 0) {
        const float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hx = (x1 - x0) / 2, hy = (y1 - y0) / 2, c = cosf(turn), s = sinf(turn), h = z1 - z0; boxes.push_back({ cx, cy, hx, hy, z0, z1, c, s });
        auto P = [&](float u, float v, float z) { return V3{ cx + u * c - v * s, cy + u * s + v * c, z }; }; const V3 X = V3{ c, s, 0 } * (2 * hx), Y = V3{ -s, c, 0 } * (2 * hy), Z = { 0, 0, h };
        const V3 O[4] = { P(-hx, -hy, z0), P(hx, -hy, z0), P(hx, hy, z0), P(-hx, hy, z0) }, U[4] = { X, Y, X * -1, Y * -1 };
        for (int i = 0; i < 4; i++) { if (i == side) quad(O[i], U[i], Z, front, fn, 1); else quad(O[i], U[i], Z, t, len(U[i]) / size, h / size); }
        if (z1 < eyeTop) quad(P(-hx, -hy, z1), X, Y, t, 2 * hx / size, 2 * hy / size); if (z0 > eyeLow) quad(P(-hx, hy, z0), X, Y * -1, t, 2 * hx / size, 2 * hy / size);
    }
    void solid(float x0, float y0, float x1, float y1, float top, float turn = 0) { obs.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, cosf(turn), sinf(turn), 0, top }); }
    void post(float x, float y, float r, float top) { obs.push_back({ x, y, 0, 0, 1, 0, r, top }); }
    void barrel(float x, float y, float r, float z0, float z1, int t, float n) {
        const int N = 12; for (int i = 0; i < N; i++) { const float a = i * TAU / N, b = (i + 1) * TAU / N; const V3 p = { x + r * cosf(a), y + r * sinf(a), z0 }, q = { x + r * cosf(b), y + r * sinf(b), z0 }; quad(p, q - p, { 0, 0, z1 - z0 }, t, n / N, 1); }
        if (z1 < eyeTop) quad({ x - r * .7f, y - r * .7f, z1 - .012f }, { r * 1.4f, 0, 0 }, { 0, r * 1.4f, 0 }, lid, 1, 1);
        boxes.push_back({ x, y, r * .86f, r * .86f, z0, z1, 1, 0 });
    }
    // how far it is from o in the direction d until a box is hit, at most t1
    float far_(V3 o, V3 d, float t1) const {
        float best = t1;
        for (const HvBox& b : boxes) {
            const float px = o.x - b.x, py = o.y - b.y, ox = px * b.c + py * b.s, oy = py * b.c - px * b.s, dx = d.x * b.c + d.y * b.s, dy = d.y * b.c - d.x * b.s; float a = 1e-4f, z = best;
            auto cut = [&](float p, float q, float lo, float hi) { if (fabsf(q) < 1e-7f) return p > lo && p < hi; float t = (lo - p) / q, u = (hi - p) / q; if (t > u) std::swap(t, u); a = std::max(a, t); z = std::min(z, u); return a < z; };
            if (cut(ox, dx, -b.hx, b.hx) && cut(oy, dy, -b.hy, b.hy) && cut(o.z, d.z, b.z0, b.z1)) best = a;
        }
        return best;
    }
    static u8 pack(float l) { return (u8)clampv(l * 128, 0.f, 255.f); }   // 128 is as bright as the picture itself
    // one small map of light for every quad. lit(place, normal, seed) says how bright it is there; step: meters between two dots
    template <class L> void bake(L lit, float step, int most) {
        pRows((int)quads.size(), [&](int i) {
            HvQuad& q = quads[i]; if (q.glow) return; q.lw = clampv((int)ceilf(len(q.u) / step) + 1, 2, most); q.lh = clampv((int)ceilf(len(q.v) / step) + 1, 2, most / 2); q.light.resize((size_t)q.lw * q.lh);
            for (int y = 0; y < q.lh; y++) for (int x = 0; x < q.lw; x++) q.light[(size_t)y * q.lw + x] = pack(lit(q.o + q.u * clampv(x / (float)(q.lw - 1), .01f, .99f) + q.v * clampv(y / (float)(q.lh - 1), .01f, .99f), q.n, hash2(x, y, i)));
        });
    }
};
