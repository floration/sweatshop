// glizzy_draw.h - how a course of Glizzy's World looks: 320 x 200 dots, seen from above and from the front at a slant, floating in space.
// Flat pieces in 3D are filled dot by dot with a depth for each dot. The ground, its sides, rails and shadows are painted once per map (Stage),
// what moves (ball, trains, knives, the flag) is put on a copy of it every frame.
#pragma once
#include "glizzy_play.h"

namespace gz {
static const int W = 320, H = 200; typedef std::vector<u32> Dots_; static const u32 NO = 0xFF000000;
using jugo::Canvas; using jg::Spr; using jg::take;
static u32 pack3(jugo::C3 c) { return jg::packed_(c); }
template <size_t N> static u32 tone(const u32 (&r)[N], float l, int x, int y, float soft = .6f) { return r[bb::tone(l, (int)N, x, y, soft)]; }

// ------------------------------------------------------------------ a view: where a point in the yard is on the picture, and how near
struct View {
    float ax, ay, bx, by, cx, cy, ox = 0, oy = 0, kx, ky, kz;   // one yard along x, y, z in dots. k: what is nearer has more of it
    void make() { const float d = ax * by - ay * bx; kz = 1; kx = -(cx * by - cy * bx) / d; ky = -(ax * cy - ay * cx) / d; }
    float sx(const P3& p) const { return ox + p.x * ax + p.y * bx + p.z * cx; } float sy(const P3& p) const { return oy + p.x * ay + p.y * by + p.z * cy; } float deep(const P3& p) const { return p.x * kx + p.y * ky + p.z * kz; }
    void plan(float dx, float dy, float& x, float& y) const { const float d = ax * by - ay * bx; x = (dx * by - dy * bx) / d; y = (ax * dy - ay * dx) / d; }      // a way on the picture, as a way on flat ground
};
static View eye() { View v = { 17.4f, .9f, 10.4f, -9.4f, 0, -13.5f }; v.make(); return v; }
struct Layer { int w, h; std::vector<u32> c; std::vector<float> d; Layer(int W_, int H_) : w(W_), h(H_), c((size_t)W_ * H_, NO), d((size_t)W_ * H_, -1e9f) {} };
// f(point, x, y) gives the color, NO leaves the dot alone. near_: how much nearer than it is
template <class F> static void fill3(Layer& L, const View& e, const std::vector<P3>& v, F f, float near_ = 0) {
    const int n = (int)v.size(); float X[12], Y[12], x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, area = 0; for (int i = 0; i < n; i++) { X[i] = e.sx(v[i]); Y[i] = e.sy(v[i]); x0 = std::min(x0, X[i]); x1 = std::max(x1, X[i]); y0 = std::min(y0, Y[i]); y1 = std::max(y1, Y[i]); } for (int i = 0; i < n; i++) area += X[i] * Y[(i + 1) % n] - X[(i + 1) % n] * Y[i]; if (fabsf(area) < .02f) return;
    int m = 2; float d = 0; for (int i = 2; i < n; i++) { const float q = (X[1] - X[0]) * (Y[i] - Y[0]) - (Y[1] - Y[0]) * (X[i] - X[0]); if (fabsf(q) > fabsf(d)) d = q, m = i; } if (fabsf(d) < 1e-5f) return; const float s = area > 0 ? 1.f : -1.f;
    for (int y = std::max(0, (int)floorf(y0)); y <= std::min(L.h - 1, (int)y1); y++) for (int x = std::max(0, (int)floorf(x0)); x <= std::min(L.w - 1, (int)x1); x++) {
        const float px = x + .5f, py = y + .5f; bool in = true; for (int i = 0; i < n && in; i++) { const int j = (i + 1) % n; in = ((X[j] - X[i]) * (py - Y[i]) - (Y[j] - Y[i]) * (px - X[i])) * s >= -.002f; } if (!in) continue;
        const float a = ((px - X[0]) * (Y[m] - Y[0]) - (py - Y[0]) * (X[m] - X[0])) / d, b = ((X[1] - X[0]) * (py - Y[0]) - (Y[1] - Y[0]) * (px - X[0])) / d; const P3 p = { v[0].x + a * (v[1].x - v[0].x) + b * (v[m].x - v[0].x), v[0].y + a * (v[1].y - v[0].y) + b * (v[m].y - v[0].y), v[0].z + a * (v[1].z - v[0].z) + b * (v[m].z - v[0].z) }; const float z = e.deep(p) + near_; const size_t i = (size_t)y * L.w + x; if (z <= L.d[i]) continue; const u32 c = f(p, x, y); if (c == NO) continue; L.c[i] = c; L.d[i] = z;
    }
}
// a box from its middle on the ground. side(k, u, v): 0 front, 1 right, 2 top, u and v go from 0 to 1
template <class F> static void box3(Layer& L, const View& e, float x, float y, float z, float hx, float hy, float h, F side) {
    const float x0 = x - hx, x1 = x + hx, y0 = y - hy, y1 = y + hy, t = z + h; fill3(L, e, { { x0, y0, z }, { x1, y0, z }, { x1, y0, t }, { x0, y0, t } }, [&](const P3& p, int a, int b) { return side(0, (p.x - x0) / (2 * hx), (p.z - z) / h, a, b); }); fill3(L, e, { { x1, y0, z }, { x1, y1, z }, { x1, y1, t }, { x1, y0, t } }, [&](const P3& p, int a, int b) { return side(1, (p.y - y0) / (2 * hy), (p.z - z) / h, a, b); }); fill3(L, e, { { x0, y0, t }, { x1, y0, t }, { x1, y1, t }, { x0, y1, t } }, [&](const P3& p, int a, int b) { return side(2, (p.x - x0) / (2 * hx), (p.y - y0) / (2 * hy), a, b); });
}
static void dotIn(Layer& L, int x, int y, float d, u32 c) { if (x < 0 || y < 0 || x >= L.w || y >= L.h) return; const size_t i = (size_t)y * L.w + x; if (d < L.d[i]) return; L.c[i] = c; }
static void spriteIn(Layer& L, const Spr& s, int x, int y, float d, bool flip = false) { for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { const u32 c = s.p[(size_t)j * s.w + (flip ? s.w - 1 - i : i)]; if (c != NO) dotIn(L, x - (int)s.ax + i, y - (int)s.ay + j, d, c); } }

// ------------------------------------------------------------------ the colors of the nine holes: the carpet, the rail, what is below
static const u32 CARPETS[HOLES][6] = { { 0x083008, 0x0C5010, 0x187818, 0x28A020, 0x50C830, 0x98F060 }, { 0x301008, 0x702010, 0xA83818, 0xD85820, 0xF88838, 0xFFC870 }, { 0x300408, 0x600810, 0x981018, 0xC82020, 0xF04830, 0xFF9068 }, { 0x101048, 0x182878, 0x2848B0, 0x3870E0, 0x60A0F8, 0xB0D8FF }, { 0x181820, 0x303038, 0x4C4C58, 0x686878, 0x8C8CA0, 0xC0C0D0 }, { 0x280838, 0x481060, 0x702090, 0x9838B8, 0xC068D8, 0xE8B0F8 }, { 0x100818, 0x201030, 0x381C50, 0x503078, 0x7850A8, 0xB090E0 }, { 0x382808, 0x685010, 0xA08018, 0xD0A820, 0xF0D040, 0xFFF098 }, { 0x083030, 0x105050, 0x187878, 0x28A098, 0x58D0B8, 0xB0F8E0 } };
static const u32 RAILS[HOLES][3] = { { 0x986008, 0xE8C020, 0xFFF880 }, { 0x606878, 0xB0B8C8, 0xF8F8FF }, { 0x986008, 0xE8C020, 0xFFF880 }, { 0x9088A8, 0xE0D8F0, 0xFFFFFF }, { 0xA03008, 0xF07018, 0xFFC060 }, { 0x986008, 0xE8C020, 0xFFF880 }, { 0x901060, 0xF028A8, 0xFF98E0 }, { 0x185088, 0x3890D0, 0xA0E0FF }, { 0x901818, 0xE83838, 0xFFA898 } };
static const u32 BRICKS[] = { 0x200C08, 0x482010, 0x783818, 0xA05828, 0xC88040, 0xE8B070 }, STEELS[] = { 0x101018, 0x283038, 0x485058, 0x707880, 0xA0A8B0, 0xE0E8F0 }, WHITES[] = { 0x282838, 0x585868, 0x8888A0, 0xB8B8C8, 0xE0E0E8, 0xFFFFFF };
static float sandy(int x, int y, int s) { return jugo::hash2(x, y, s) - .5f; }
static u32 sideOf(int look, float u, float z, float l, int x, int y) {      // what holds the course together. z counts from the top, down
    const float d = -z; switch (look) {
    case STATION: { const bool line = fmodf(d, .24f) < .05f || fmodf(u + 90 + ((int)(d / .24f) & 1) * .16f, .32f) < .05f; return d < .10f ? tone(STEELS, l + .3f, x, y) : line ? 0x584818 : tone(CARPETS[TILES], l + .20f + sandy(x, y, 3) * .15f, x, y); }
    case SKY_: return tone(CARPETS[SKY_], l - .1f + .3f * jugo::fog(u * 3, d * 7, 41, 3), x, y);
    case CLUB: { const bool lamp = fabsf(d - .28f) < .07f && fmodf(u + 90, .5f) < .18f; return lamp ? 0xFF50C0 : tone(STEELS, l - .22f + sandy(x, y, 5) * .1f, x, y); }
    case TILES: { const bool line = fmodf(d, .2f) < .045f || fmodf(u + 90, .2f) < .05f; return line ? 0x607080 : tone(WHITES, l + .28f, x, y); }
    case KITCHEN: { const int c = ((int)floorf(u / .25f) + (int)floorf(d / .25f)) & 1; return c ? tone(CARPETS[GRILL], l + .1f, x, y) : tone(WHITES, l + .2f, x, y); }
    case ROAD_: return fmodf(d + u * .02f, .36f) < .05f ? 0x181820 : tone(WHITES, l - .16f + (jugo::fog(u * 4, d * 5, 47, 3) - .5f) * .7f, x, y);
    case LOUNGE: { const float a = fmodf(u + 90, .5f) / .5f - .5f; return fabsf(fabsf(a) + (d - .3f) * .9f) < .06f ? 0xF0C840 : tone(CARPETS[LOUNGE], l - .15f, x, y); }
    default: { const int r = (int)floorf(d / .17f); const float a = u + 90 + (r & 1) * .19f, b = floorf(a / .38f); if (d - r * .17f < .045f || a - b * .38f < .045f) return 0x180804; return tone(BRICKS, l + (jugo::hash2((int)b, r, 9) - .5f) * .4f + sandy(x, y, 7) * .18f, x, y); } }
}

// ------------------------------------------------------------------ space: nearly black, with clouds of blue ink, stars, and somebody's saucers
static void space(Layer& L, int seed) {
    static const u32 INKS[] = { 0x000004, 0x04041C, 0x080838, 0x101058, 0x201C78 }; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const float n = jugo::fog(x * .022f, y * .028f, 700 + seed * 13, 5), m = jugo::fog(x * .07f + 40, y * .08f, 720 + seed, 3); L.c[(size_t)y * W + x] = tone(INKS, (n - .47f) * 3.6f + (m - .5f) * .7f, x, y, .8f); } Rng g((u32)seed * 91 + 3);
    for (int i = 0; i < 130; i++) { const int x = g.i(W), y = g.i(H); L.c[(size_t)y * W + x] = g.ch(.3f) ? 0xFFFFFF : g.ch(.5f) ? 0x7078B0 : 0xB0B8E0; } for (int i = 0; i < 7; i++) { const int x = 6 + g.i(W - 12), y = 5 + g.i(H - 40); for (int k = -3; k < 4; k++) { const u32 c = k ? abs(k) < 2 ? 0xC8D0FF : 0x5860B0 : 0xFFFFFF; L.c[(size_t)y * W + x + k] = c; L.c[(size_t)(y + k) * W + x] = c; } }
}
static void ballIn(Layer& L, int cx, int cy, float r, u32 c, int ring = 0, u32 rc = 0) {      // a planet, with or without a ring
    auto edge = [&](bool front) { if (ring) for (int i = 0; i < 200; i++) { const float a = i * TAU / 200; if ((sinf(a) > 0) != front) continue; const float u = cosf(a) * r * 1.75f, v = sinf(a) * r * .5f; for (int k = 0; k < (r > 7 ? 2 : 1); k++) dotIn(L, (int)floorf(cx + u + v * .3f + .5f), (int)floorf(cy + v - u * .35f + .5f) + k, 1e8f, k ? mixu(rc, 0, .5f) : rc); } }; edge(false);
    for (int y = -(int)r - 1; y <= r + 1; y++) for (int x = -(int)r - 1; x <= r + 1; x++) { const float u = x / r, v = y / r, q = u * u + v * v; if (q > 1.12f) continue; const float l = .30f + .72f * (-.45f * u - .55f * v + .62f * sqrtf(std::max(0.f, 1 - q))); const int i = bb::tone(l, 5, x + 64, y + 64, .6f); dotIn(L, cx + x, cy + y, 1e8f, q > .90f && r > 3 ? 0x080410 : i == 0 ? mixu(c, 0x080018, .75f) : i == 1 ? mixu(c, 0x080018, .45f) : i == 2 ? c : i == 3 ? mixu(c, 0xFFFFFF, .4f) : 0xFFFFFF); } edge(true);
}
static void saucerIn(Layer& L, int cx, int cy, int r, u32 c, u32 low, float t = 0) {      // a disc with lamps around it, and a cone below
    for (int j = 0; j < r; j++) { const int w = (r - j) * 2 / 5; for (int i = -w; i <= w; i++) dotIn(L, cx + i, cy + r / 4 + j, 1e8f, i == -w || i == w ? 0x080410 : i < -w / 3 ? mixu(low, 0xFFFFFF, .35f) : i < w / 3 ? low : mixu(low, 0, .5f)); } ballIn(L, cx, cy + r / 4 + r, std::max(2.f, r * .16f), 0xE83030);
    for (int y = -r / 3 - 1; y <= r / 3 + 3; y++) for (int x = -r - 1; x <= r + 1; x++) { const float u = x / (float)r, v = y / (r * .33f), v2 = (y - 2) / (r * .33f); const bool top = u * u + v * v <= 1, rim = u * u + v2 * v2 <= 1.08f; if (top) dotIn(L, cx + x, cy + y, 1e8f, mixu(c, u + v < -.3f ? 0xFFFFFF : 0x080018, fabsf(u + v) * .28f)); else if (rim) dotIn(L, cx + x, cy + y, 1e8f, ((x + 90) / 3 + (int)(t * 5)) % 3 ? mixu(c, 0, .5f) : 0xFFE860); }
}

// ------------------------------------------------------------------ one map, painted once
struct Stage {
    View e = eye(), sun; Layer base{ W, H }; std::vector<float> dark; static const int SN = 440; const Map* m = nullptr; int look = 0;
    static bool lines(const Map& m, float x, float y, int& what) {      // what is painted on the ground: rails for the train, the marks of the road
        for (auto& q : m.th) if (q.k == TRAIN && x > q.x - q.hx && x < q.x + q.a + q.hx && fabsf(y - q.y) < q.hy + .08f) { const float d = fabsf(fabsf(y - q.y) - q.hy * .62f); if (d < .05f) { what = 1; return true; } if (fmodf(x + 9, .42f) < .17f) { what = 2; return true; } } if (m.look == ROAD_ && fmodf(x + y + 9, 1.1f) < .55f && (fabsf(y - 1.1f) < .05f || (fabsf(x - 5) < .05f && y > 2.4f && y < 7) || (fabsf(y - 8.4f) < .05f && x < 7.6f))) { what = 3; return true; } return false;
    }
    void make(const Map& map, int hole, int number) {
        m = &map; look = map.look; sun = View{ 30, 0, 0, -30, 24, -12 }; sun.make(); { float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f; for (auto& q : map.p) for (auto& v : q.v) for (float z : { v.z, -.62f }) { const P3 p = { v.x, v.y, z }; x0 = std::min(x0, e.sx(p)); x1 = std::max(x1, e.sx(p)); y0 = std::min(y0, e.sy(p)); y1 = std::max(y1, e.sy(p)); a0 = std::min(a0, sun.sx(p)); a1 = std::max(a1, sun.sx(p)); b0 = std::min(b0, sun.sy(p)); b1 = std::max(b1, sun.sy(p)); } e.ox = floorf(160 - (x0 + x1) / 2) + .5f; e.oy = floorf(100 - (y0 + y1) / 2) + .5f; sun.ox = SN / 2.f - (a0 + a1) / 2; sun.oy = SN / 2.f - (b0 + b1) / 2; }
        // everything flat that there is, with a name for each kind
        struct Flat { std::vector<P3> v; int kind; float l; int of; }; std::vector<Flat> all; const float RW = .15f, BASE = -.62f; enum { TOP, SIDE, RAILT, RAILF }; auto lit = [](float nx, float ny) { return .46f - .34f * nx - .16f * ny; };
        for (int i = 0; i < (int)map.p.size(); i++) all.push_back({ map.p[i].v, TOP, 0, i });
        for (auto& w : map.w) {
            const P3 a = { w.x0, w.y0, w.z0 }, b = { w.x1, w.y1, w.z1 }; const float low = w.air ? -.26f : 0; all.push_back({ { a, b, { b.x, b.y, w.air ? b.z + low : BASE }, { a.x, a.y, w.air ? a.z + low : BASE } }, SIDE, lit(w.nx, w.ny), w.of }); if (!w.rail) continue; const P3 c = { a.x + w.nx * RW, a.y + w.ny * RW, a.z }, d = { b.x + w.nx * RW, b.y + w.ny * RW, b.z }; auto up = [](P3 p, float z) { p.z += z; return p; };
            all.push_back({ { up(a, RAIL_H), up(b, RAIL_H), up(d, RAIL_H), up(c, RAIL_H) }, RAILT, 1, w.of }); all.push_back({ { a, b, up(b, RAIL_H), up(a, RAIL_H) }, RAILF, lit(-w.nx, -w.ny), w.of }); all.push_back({ { up(c, -.10f), up(d, -.10f), up(d, RAIL_H), up(c, RAIL_H) }, RAILF, lit(w.nx, w.ny), w.of }); all.push_back({ { up(c, -.10f), up(d, -.10f), { d.x, d.y, w.air ? b.z + low : BASE }, { c.x, c.y, w.air ? a.z + low : BASE } }, SIDE, lit(w.nx, w.ny), w.of });
            for (auto& o : map.w) if (o.rail && fabsf(o.x0 - w.x1) < .01f && fabsf(o.y0 - w.y1) < .01f && fabsf(o.z0 - w.z1) < .04f && w.nx * o.ny - w.ny * o.nx > .02f) {      // two rails meet at a corner: what is missing between them
                const float k = RW / (1 + w.nx * o.nx + w.ny * o.ny); const P3 mid = { b.x + (w.nx + o.nx) * k, b.y + (w.ny + o.ny) * k, b.z }, n = { b.x + o.nx * RW, b.y + o.ny * RW, b.z }; all.push_back({ { up(b, RAIL_H), up(d, RAIL_H), up(mid, RAIL_H), up(n, RAIL_H) }, RAILT, 1, w.of });
                const P3 q[3] = { d, mid, n }; for (int s = 0; s < 2; s++) { const float l = s ? lit(o.nx, o.ny) : lit(w.nx, w.ny), g = w.air ? b.z + low : BASE; all.push_back({ { up(q[s], -.10f), up(q[s + 1], -.10f), up(q[s + 1], RAIL_H), up(q[s], RAIL_H) }, RAILF, l, w.of }); all.push_back({ { up(q[s], -.10f), up(q[s + 1], -.10f), { q[s + 1].x, q[s + 1].y, g }, { q[s].x, q[s].y, g } }, SIDE, l, w.of }); } }
        }
        Layer far_(SN, SN); for (auto& q : all) fill3(far_, sun, q.v, [](const P3&, int, int) { return 1u; }); dark = far_.d; space(base, number); decor(hole); std::fill(base.d.begin(), base.d.end(), -1e9f); std::vector<int> id((size_t)W * H, -1);
        for (auto& q : all) fill3(base, e, q.v, [&](const P3& p, int x, int y) {
            const Piece& s = map.p[q.of]; const float shade = shadow(p) ? .27f : 0; id[(size_t)y * W + x] = q.kind == TOP ? q.of : 100 + q.kind;
            if (q.kind == RAILT) return RAILS[look][2 - (shade > 0)]; if (q.kind == RAILF) return RAILS[look][q.l > .5f ? 1 : ((x + y) & 1) && q.l > .4f ? 1 : 0]; if (q.kind == SIDE) { const float u = fabsf(q.v[0].x - q.v[1].x) > fabsf(q.v[0].y - q.v[1].y) ? p.x : p.y; return sideOf(look, u, p.z - std::max(q.v[0].z, q.v[1].z), q.l - shade * .5f, x, y); }
            return ground(s, p, shade, x, y); });
        // one dot of black where the course ends, or where something stands in front of something
        const auto c = base.c; for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) { const size_t i = (size_t)y * W + x; if (id[i] < 0) { if (id[i - 1] >= 0 || id[i + 1] >= 0 || id[i - W] >= 0 || id[i + W] >= 0) base.c[i] = 0x080408; continue; } for (int k : { -1, 1, -W, W }) if (id[i + k] >= 0 && id[i + k] != id[i] && (id[i + k] == 100 + RAILT || id[i + k] == 100 + RAILF) && id[i] < 100) { base.c[i] = mixu(c[i], 0, .55f); break; } else if (id[i + k] >= 0 && base.d[i + k] - base.d[i] > .75f) { base.c[i] = 0x100808; break; } }
    }
    bool shadow(const P3& p) const { const int x = (int)sun.sx(p), y = (int)sun.sy(p); return x >= 0 && y >= 0 && x < SN && y < SN && dark[(size_t)y * SN + x] > sun.deep(p) + .09f; }
    u32 ground(const Piece& s, const P3& p, float shade, int x, int y) const {
        const float n = sqrtf(1 + s.gx * s.gx + s.gy * s.gy), slope = (.55f * s.gx + .30f * s.gy) / n; float l = .50f + slope * 1.15f - shade; const float speck = sandy(x, y, 11) * .42f + sandy(x / 2, y, 12) * .16f; int what = 0;
        { const float d = hypotf(p.x - m->cup.x, p.y - m->cup.y); if (d < CUP_R + .03f && fabsf(p.z - m->cup.z) < .1f) return p.y - m->cup.y > .07f ? 0x504848 : 0x080408; if (d < CUP_R + .09f) return 0xF8F8F0; }
        for (auto& q : m->th) { const float d = hypotf(p.x - q.x, p.y - q.y); if (q.k == PIPE && fabsf(p.z - q.z) < .1f && d < .42f) return d < .27f ? 0x080408 : d < .32f ? 0x303038 : tone(STEELS, .75f - (p.x - q.x) * .9f + (p.y - q.y) * .7f, x, y);
            if (q.k == PIPE && hypotf(p.x - q.a, p.y - q.b) < .30f && fabsf(p.z - q.z2) < .1f) { const float r = hypotf(p.x - q.a, p.y - q.b); return r > .22f ? 0x4068A0 : fmodf(r * 14, 2) < 1 ? 0x203050 : 0x101828; }
            if (q.k == PUDDLE && d < q.r * (.90f + .16f * bNoise(p.x * 3, p.y * 3, 31))) { static const u32 SYRUP[] = { 0x180404, 0x3C0C08, 0x701C08, 0xA83C10, 0xE88830, 0xFFF0B0 }; const float e_ = d / q.r, w = bNoise(p.x * 2.2f + 9, p.y * 5, 33); return tone(SYRUP, .30f + (e_ > .80f ? .22f : 0) + (w > .70f ? .55f : (w - .5f) * .3f), x, y); } }
        if (lines(*m, p.x, p.y, what) && s.c < .5f) { if (what == 1) return tone(STEELS, .85f + speck * .3f - shade, x, y); if (what == 2) return tone(jugo::TIMBER, .40f + speck - shade, x, y); return tone(WHITES, .85f - shade + speck * .3f, x, y); }
        if (s.kind == BELT) return belt(s, p, shade, 0, x, y); if (s.kind == ICE) { const int c = ((int)floorf(p.x / .8f) + (int)floorf(p.y / .8f)) & 1; static const u32 LAMPS[4] = { 0xE02890, 0x28A0E8, 0xE8C828, 0x40D060 }; const float g = bNoise(p.x * 1.1f, p.y * 1.1f, 37); return c ? tone(WHITES, .30f + g * .6f - shade, x, y) : tone(CARPETS[CLUB], .22f + g * .4f - shade, x, y) == 0 ? 0 : mixu(LAMPS[(int)floorf(p.x / .8f) + (int)floorf(p.y / .8f) * 3 & 3], 0x100818, g > .5f ? .35f + ((x + y) & 1) * .15f : .55f + ((x + y) & 1) * .12f); }
        if (look == KITCHEN) { const bool line = fmodf(p.x + 9, 1) < .06f || fmodf(p.y + 9, 1) < .08f; if (line) l -= .24f; } if (look == GRILL) { const float d = hypotf(p.x - 4.5f, p.y - 4.5f); if (fabsf(d - 3.1f) < .07f || fabsf(d - 1.05f) < .06f) return tone(RAILS[GRILL], .5f + speck - shade, x, y); } if (look == SKY_ && bNoise(p.x * 1.3f, p.y * 1.3f, 39) > .62f) l += .22f; return tone(CARPETS[look], l + speck, x, y);
    }
    static u32 belt(const Piece& s, const P3& p, float shade, float t, int x, int y) {      // ribs that move, and an arrow on every fourth
        const bool alongX = fabsf(s.bx) > fabsf(s.by); const float v = alongX ? s.bx : s.by, u = (alongX ? p.x : p.y) - v * t, mid = alongX ? (s.v[0].y + s.v[2].y) / 2 : (s.v[0].x + s.v[2].x) / 2, w = fabsf((alongX ? p.y : p.x) - mid), r = u * 2.5f - floorf(u * 2.5f), a = u + (v > 0 ? w : -w) * .8f, k = a / 1.6f - floorf(a / 1.6f); static const u32 RUB[] = { 0x181024, 0x302448, 0x504070, 0x7860A0, 0xA890D0, 0xE0D0F8 }; if (w < .62f && k < .20f) return tone(RAILS[LAWN], .75f - shade, x, y); return tone(RUB, (r < .25f ? .82f : r < .75f ? .48f : .16f) - shade, x, y);
    }
    // planets and saucers, always in the corners where the course is not
    void decor(int hole) { static const u32 C[] = { 0x3090F0, 0xE84080, 0x40C060, 0xF0A030, 0x9050E0 }; std::fill(base.d.begin(), base.d.end(), 0.f); Rng g((u32)hole * 7 + 11); saucerIn(base, 150 + g.i(20), 12 + g.i(4), 11, C[hole % 5], 0x30B0C8); ballIn(base, 306, 92 + g.i(8), 4, C[(hole + 1) % 5], 1, 0xF8E060); ballIn(base, 12, 104 + g.i(20), 6, C[(hole + 2) % 5], hole & 1, 0x80F0F0); saucerIn(base, 14, 146, 9, C[(hole + 3) % 5], 0xD84090); ballIn(base, 214 + g.i(20), 12, 3, C[(hole + 4) % 5], 1, 0x60E0F0); }
};

// ------------------------------------------------------------------ round things: a column of dots with a radius for each height. col(turn, height, light)
template <class R, class F> static void turned(Layer& L, const View& e, float x, float y, float z, int high, R rad, float spin, F col, float near_ = .3f) {
    const P3 p = { x, y, z }; const int cx = (int)floorf(e.sx(p)), cy = (int)floorf(e.sy(p)); const float d = e.deep(p) + near_; for (int h = 0; h < high; h++) { const float v = h / (float)high, r = rad(v); const int n = (int)(r + .5f); for (int i = -n; i <= n; i++) { const float u = i / (r + .5f), a = asinf(clampv(u, -1.f, 1.f)), l = .30f + .78f * std::max(0.f, cosf(a + .65f)); const int Y = cy - h + (int)(sqrtf(std::max(0.f, 1 - u * u)) * r * .34f); dotIn(L, cx + i, Y, d + v * .8f, abs(i) == n || h == 0 ? 0x080408 : col(a + spin, v, l, cx + i, Y)); } }
}
static void kebab(Layer& L, const View& e, const Thing& q, float t) {
    turned(L, e, q.x, q.y, q.z, 5, [](float) { return 11.f; }, 0, [](float, float v, float l, int x, int y) { return tone(STEELS, l * (v > .7f ? 1.1f : .7f), x, y); }, .2f);
    turned(L, e, q.x, q.y, q.z + .3f, 36, [](float v) { return v > .93f ? 2.f : 5.2f + 5.2f * powf(v, .7f); }, q.c * t, [&](float a, float v, float l, int x, int y) { if (v > .93f) return tone(CARPETS[TILES], l, x, y); static const u32 MEATS[] = { 0x200804, 0x501808, 0x8C3810, 0xC06420, 0xE89848, 0xFFD890 }; const float n = bNoise(cosf(a) * 3 + 9, sinf(a) * 3 + v * 3, 61), s = fmodf(v * 13 + n * 1.5f, 1.f); return tone(MEATS, l * .75f + (n - .5f) * .7f + (s < .25f ? -.25f : .05f), x, y); }, .5f);
    turned(L, e, q.x, q.y, q.z + 3.0f, 6, [](float v) { return v < .5f ? 1.f : 2.6f; }, 0, [](float, float, float l, int x, int y) { return tone(CARPETS[GRILL], l, x, y); }, .5f);
}
static void shisha(Layer& L, const View& e, const Thing& q, float t, float hit) {
    const u32 (&C)[6] = CARPETS[((int)(q.x * 3 + q.y) & 1) ? SKY_ : LAWN]; const float fat = 1 + hit * .35f; turned(L, e, q.x, q.y, q.z, 24, [&](float v) { return (v < .36f ? 2.6f + 3.2f * sinf(PI_ * sat(v / .36f * .86f + .1f)) : v < .44f ? 1.8f : v < .50f ? 3.f : v < .78f ? 1.2f : v < .84f ? 4.6f : 2.6f) * fat; }, 0, [&](float a, float v, float l, int x, int y) { if (v < .36f) return v > .20f && v < .26f ? 0xF8D850 : fabsf(a + .7f) < .2f ? 0xFFFFFF : tone(C, l * .9f, x, y); if (v < .84f) return tone(RAILS[LAWN], l * 1.1f, x, y); return bNoise(x * .7f, y * .7f + t * 3, 63) > .5f ? 0xFF8020u : 0x602018u; }, .4f);
    const P3 p = { q.x, q.y, q.z }; const int cx = (int)e.sx(p), cy = (int)e.sy(p); const float d = e.deep(p) + 1; for (int i = 0; i < 26; i++) { const float u = i / 25.f; dotIn(L, cx + 2 + (int)(9 * sinf(u * 2.8f)), cy - 10 + (int)(12 * u - 7 * sinf(u * PI_)), d - .4f, i & 1 ? 0xE83030 : 0xF8D850); } for (int i = 0; i < 9; i++) { const float k = fmodf(t * .35f + i * .111f, 1); const int x = cx + (int)(4 * k * sinf(k * 9 + i + t)), y = cy - 25 - (int)(20 * k); if ((x + y + i) & 1) { dotIn(L, x, y, d + 1, 0xB8B0D0); if (k > .3f) dotIn(L, x + 1, y, d + 1, 0x8880A8); } }
}
static void train(Layer& L, const View& e, const Thing& q, float X, float Y, int look) {      // yellow, as it has to be. In the kitchen it is what she has cooked
    if (look == KITCHEN) { box3(L, e, X, Y, .12f, q.hx, q.hy, .10f, [](int, float, float, int x, int y) { return tone(STEELS, .8f, x, y); }); box3(L, e, X, Y, .2f, q.hx * .86f, q.hy * .8f, .46f, [](int k, float u, float v, int x, int y) { static const u32 PASTA[] = { 0x581808, 0xA83010, 0xE06020, 0xF0A840, 0xF8D880, 0xFFF8D0 }; if (k == 2) return tone(PASTA, .35f + bNoise(u * 14, v * 6, 67) * .75f, x, y); return tone(PASTA, ((int)(v * 5.9f) & 1 ? .80f : .22f) - k * .12f + sandy(x, y, 8) * .2f, x, y); }); return; }
    for (int s = -1; s < 2; s += 2) box3(L, e, X + s * q.hx * .6f, Y, 0, .22f, q.hy * .9f, .16f, [](int, float, float, int, int) { return 0x101014u; });
    box3(L, e, X, Y, .12f, q.hx, q.hy, q.h - .12f, [&](int k, float u, float v, int x, int y) { static const u32 YEL[] = { 0x604000, 0xA87800, 0xE8B810, 0xFFE040, 0xFFF8A0 }; if (k == 2) return tone(STEELS, .62f + (fmodf(u * 6, 1) < .15f ? -.3f : 0) + sandy(x, y, 9) * .1f, x, y); const float w = k ? 1 : 6; const float f = u * w - floorf(u * w); if (v < .10f) return 0x282830u; if (v > .92f) return YEL[4]; if (v > .46f && v < .84f && f > .14f && f < .88f) return v > .74f ? 0x90C8F0u : f + v < 1.05f ? 0x486890u : 0x182840u; if (!k && ((int)(u * 6) == 1 || (int)(u * 6) == 4) && f > .47f && f < .55f) return 0x403000u; if (k && v < .34f && v > .20f) return u < .26f || u > .74f ? 0xFFFFFFu : YEL[1]; return YEL[k ? 2 : 3]; });
}
static void coupe(Layer& L, const View& e, float X, float Y, bool back) {      // matte black, rented
    static const u32 BLK[] = { 0x080810, 0x181820, 0x303040, 0x585870, 0x9898B0 }; for (int i = 0; i < 4; i++) box3(L, e, X + (i & 1 ? .27f : -.27f), Y + (i & 2 ? .42f : -.42f), 0, .10f, .14f, .20f, [](int k, float u, float v, int, int) { return k == 1 && hypotf(u - .5f, v - .5f) < .3f ? 0xD0D0E0u : 0x080808u; });
    box3(L, e, X, Y, .10f, .34f, .72f, .20f, [&](int k, float u, float v, int x, int y) { if (k == 0) return v > .35f && v < .8f && (u < .24f || u > .76f) ? (back ? 0xFFFFA0u : 0xFF2020u) : v < .3f ? 0x080808u : fabsf(u - .5f) < .16f ? 0xF0F0F0u : BLK[2]; if (k == 1) return v > .7f ? BLK[4] : fabsf(u - .5f) < .02f ? BLK[0] : BLK[1]; return tone(BLK, .55f - fabsf(u - .5f) * .5f + (fabsf(u - .5f) < .08f ? .3f : 0), x, y); }); box3(L, e, X, Y + (back ? .06f : -.06f), .30f, .27f, .36f, .17f, [&](int k, float u, float v, int x, int y) { if (k == 2) return tone(BLK, .62f, x, y); return v > .85f || u < .06f || u > .94f ? BLK[1] : u + v < .9f ? 0x7890B0u : 0x203048u; });
}
}
