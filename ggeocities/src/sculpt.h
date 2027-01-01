// sculpt.h - figures that are built, not drawn: every one is a real solid (see sculpts.h for the forms), looked at by a small camera and then inked the way a printmaker would: stipple, engraving, halftone, wire, chrome. Included by motifs.h.
#pragma once
#include <memory>
#include <mutex>
#include <map>
#include "clip9.h"

namespace sc {
static float sminf(float a, float b, float k) { if (k <= 0) return std::min(a, b); const float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
static V3 ax(V3 p) { return { fabsf(p.x), p.y, p.z }; }
static V3 rx(V3 p, float a) { const float c = cosf(a), s = sinf(a); return { p.x, p.y * c - p.z * s, p.y * s + p.z * c }; }
static V3 ry(V3 p, float a) { const float c = cosf(a), s = sinf(a); return { p.x * c + p.z * s, p.y, -p.x * s + p.z * c }; }
static V3 rz(V3 p, float a) { const float c = cosf(a), s = sinf(a); return { p.x * c - p.y * s, p.x * s + p.y * c, p.z }; }
static float ell(V3 p, V3 c, V3 r) { const V3 q = p - c; const float a = sqrtf(q.x * q.x / (r.x * r.x) + q.y * q.y / (r.y * r.y) + q.z * q.z / (r.z * r.z)), b = sqrtf(q.x * q.x / (r.x * r.x * r.x * r.x) + q.y * q.y / (r.y * r.y * r.y * r.y) + q.z * q.z / (r.z * r.z * r.z * r.z)); return b < 1e-5f ? -std::min(r.x, std::min(r.y, r.z)) : a * (a - 1) / b; }
static float cap(V3 p, V3 a, V3 b, float ra, float rb, float* at = nullptr) { const V3 d = b - a, q = p - a; const float h = sat(dot(q, d) / std::max(1e-6f, dot(d, d))); if (at) *at = h; return len(q - d * h) - mixf(ra, rb, h); }
static float box(V3 p, V3 c, V3 h, float r) { const V3 q = p - c; const float x = fabsf(q.x) - h.x + r, y = fabsf(q.y) - h.y + r, z = fabsf(q.z) - h.z + r; return len({ std::max(x, 0.f), std::max(y, 0.f), std::max(z, 0.f) }) + std::min(std::max(x, std::max(y, z)), 0.f) - r; }
static float torus(V3 p, V3 c, float R, float r) { const V3 q = p - c; const float a = sqrtf(q.x * q.x + q.z * q.z) - R; return sqrtf(a * a + q.y * q.y) - r; }   // lies flat
static float ringz(V3 p, V3 c, float R, float r) { const V3 q = p - c; const float a = sqrtf(q.x * q.x + q.y * q.y) - R; return sqrtf(a * a + q.z * q.z) - r; }   // faces the viewer
struct K { float x, y, z, r; };   // one bead of a tube
static float tube(V3 p, const K* k, int n, float* at = nullptr, float sm = .02f) { float d = 9, best = 9; for (int i = 0; i + 1 < n; i++) { float h; const float e = cap(p, { k[i].x, k[i].y, k[i].z }, { k[i + 1].x, k[i + 1].y, k[i + 1].z }, k[i].r, k[i + 1].r, &h); if (e < best) { best = e; if (at) *at = (i + h) / (n - 1); } d = sminf(d, e, sm); } return d; }
#define TUBE(p, at, ...) [&] { static const K k_[] = { __VA_ARGS__ }; return tube(p, k_, (int)(sizeof k_ / sizeof *k_), at); }()
struct Sd {   // what has been put together so far: how far away it is, and what it is made of
    float d = 9; int m = 0;
    void u(float e, int mat, float k = 0) { if (e < d) m = mat; d = sminf(d, e, k); }
    void cut(float e, float k, int mat = -1) { const float q = -sminf(-d, e, k); if (mat >= 0 && -e > d - .02f) m = mat; d = q; }
    void groove(float e, float w, float deep) { d += deep * (1 - smooth(0, w, fabsf(e))); }   // a line scratched into the surface
};
typedef void (*Form)(Sd& s, V3 p);
enum { WV_NONE, WV_SWIM, WV_DRIFT, WV_BREATHE };
struct Def { Form f; u32 c[6]; V3 mid, half; float yaw, pitch, roll, sway; int wave; };
#include "sculpts.h"

// ------------------------------------------------------------------ the camera: what it sees is kept, so that the next frame or the next color does not have to look again
struct Grid { int nx, ny, nz; float h; V3 o; std::vector<float> v; float at(V3 p) const { float x = (p.x - o.x) / h, y = (p.y - o.y) / h, z = (p.z - o.z) / h; x = clampv(x, 0.f, nx - 1.001f); y = clampv(y, 0.f, ny - 1.001f); z = clampv(z, 0.f, nz - 1.001f); const int i = (int)x, j = (int)y, k = (int)z; x -= i; y -= j; z -= k; const float* q = &v[((size_t)k * ny + j) * nx + i]; const float* w = q + (size_t)nx * ny; return mixf(mixf(mixf(q[0], q[1], x), mixf(q[nx], q[nx + 1], x), y), mixf(mixf(w[0], w[1], x), mixf(w[nx], w[nx + 1], x), y), z); } };
struct Px3 { V3 n; float z; float light; u8 hit, m; V3 p; };
struct View { int R; float k; std::vector<Px3> p; const Px3& at(int x, int y) const { static const Px3 none = { { 0, 0, 0 }, -9, 0, 0, 0, { 0, 0, 0 } }; return x < 0 || y < 0 || x >= R || y >= R ? none : p[(size_t)y * R + x]; } };
static std::mutex g_mx; static std::map<int, std::shared_ptr<Grid>> g_grid; static std::map<u64, std::shared_ptr<View>> g_view; static std::vector<u64> g_order;
static std::shared_ptr<Grid> grid(int id) {
    { std::lock_guard<std::mutex> lk(g_mx); auto i = g_grid.find(id); if (i != g_grid.end()) return i->second; }
    const Def& D = DEFS[id]; auto g = std::make_shared<Grid>(); const float big = std::max(D.half.x, std::max(D.half.y, D.half.z)); g->h = 2 * big / 84; g->nx = (int)(2 * D.half.x / g->h) + 5; g->ny = (int)(2 * D.half.y / g->h) + 5; g->nz = (int)(2 * D.half.z / g->h) + 5; g->o = D.mid - V3{ (g->nx - 1) * g->h / 2, (g->ny - 1) * g->h / 2, (g->nz - 1) * g->h / 2 }; g->v.assign((size_t)g->nx * g->ny * g->nz, 9); const int B = 4; const float far_ = g->h * B * 1.9f;
    for (int k = 0; k < g->nz; k += B) for (int j = 0; j < g->ny; j += B) for (int i = 0; i < g->nx; i += B) {   // blocks that are far from any surface are not worth a closer look
        const V3 c = g->o + V3{ (i + 1.5f) * g->h, (j + 1.5f) * g->h, (k + 1.5f) * g->h }; Sd s; D.f(s, c); const bool empty = fabsf(s.d) > far_ * 1.6f; for (int z = k; z < std::min(k + B, g->nz); z++) for (int y = j; y < std::min(j + B, g->ny); y++) for (int x = i; x < std::min(i + B, g->nx); x++) { float e = s.d > 0 ? s.d - far_ * .5f : s.d + far_ * .5f; if (!empty) { Sd q; D.f(q, g->o + V3{ x * g->h, y * g->h, z * g->h }); e = q.d; } g->v[((size_t)z * g->ny + y) * g->nx + x] = e; }
    }
    std::lock_guard<std::mutex> lk(g_mx); g_grid[id] = g; return g;
}
static std::shared_ptr<View> look(int id, int yawq, int R) {   // yawq in 64ths of a turn
    const u64 key = (u64)id << 32 | (u64)(imod(yawq, 64)) << 16 | (u32)R; { std::lock_guard<std::mutex> lk(g_mx); auto i = g_view.find(key); if (i != g_view.end()) return i->second; }
    const Def& D = DEFS[id]; auto g = grid(id); auto v = std::make_shared<View>(); v->R = R; v->p.assign((size_t)R * R, Px3{ { 0, 0, 0 }, -9, 0, 0, 0, { 0, 0, 0 } }); const float yaw = TAU * yawq / 64;
    auto fwd = [&](V3 q) { return rz(rx(ry(q, yaw), D.pitch), D.roll); }; auto inv = [&](V3 q) { return ry(rx(rz(q, -D.roll), -D.pitch), -yaw); };
    // the eight corners tell how much room it needs; it is framed by what is really there afterwards
    float ext = 0; for (int i = 0; i < 8; i++) { const V3 q = fwd({ i & 1 ? D.half.x : -D.half.x, i & 2 ? D.half.y : -D.half.y, i & 4 ? D.half.z : -D.half.z }); ext = std::max(ext, std::max(fabsf(q.x), fabsf(q.y))); } const float rad = len(D.half);
    const V3 dir = inv({ 0, 0, -1 }), L = inv(norm({ -.5f, .68f, .62f })); auto inside = [&](V3 p) { const V3 q = p - D.mid; return fabsf(q.x) < D.half.x + g->h && fabsf(q.y) < D.half.y + g->h && fabsf(q.z) < D.half.z + g->h; };
    auto shoot = [&](float x, float y, float& s) { V3 o = D.mid + inv({ x, y, rad }); float t0 = 0, t1 = 2 * rad; const float O[3] = { o.x - D.mid.x, o.y - D.mid.y, o.z - D.mid.z }, E[3] = { dir.x, dir.y, dir.z }, H[3] = { D.half.x, D.half.y, D.half.z }; for (int a = 0; a < 3; a++) { if (fabsf(E[a]) < 1e-5f) { if (fabsf(O[a]) > H[a]) return false; continue; } float a0 = (-H[a] - O[a]) / E[a], a1 = (H[a] - O[a]) / E[a]; if (a0 > a1) std::swap(a0, a1); t0 = std::max(t0, a0); t1 = std::min(t1, a1); } if (t0 > t1) return false; s = t0; for (int i = 0; i < 90 && s < t1; i++) { const float d = g->at(o + dir * s); if (d < g->h * .06f) return true; s += std::max(d * .8f, g->h * .12f); } return false; };
    float x0 = 9, x1 = -9, y0 = 9, y1 = -9; const int T = 40; for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) { const float x = ((i + .5f) / T * 2 - 1) * ext, y = ((j + .5f) / T * 2 - 1) * ext; float s; if (shoot(x, y, s)) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } }
    if (x1 < x0) { x0 = y0 = -ext; x1 = y1 = ext; } const float half = std::max(x1 - x0, y1 - y0) / 2 + ext * .045f, mx = (x0 + x1) / 2, my = (y0 + y1) / 2; v->k = half;
    for (int j = 0; j < R; j++) for (int i = 0; i < R; i++) {
        const float x = mx + ((i + .5f) / R * 2 - 1) * half, y = my - ((j + .5f) / R * 2 - 1) * half; float s; if (!shoot(x, y, s)) continue; const V3 o = D.mid + inv({ x, y, rad }); Px3 q; { Sd f; D.f(f, o + dir * s); s += clampv(f.d, -g->h, g->h) * .9f; } const V3 p = o + dir * s; Sd f; D.f(f, p); const float e = .009f; auto at = [&](V3 w) { Sd z; D.f(z, p + w); return z.d - f.d; };
        const V3 nn = norm({ at({ e, 0, 0 }), at({ 0, e, 0 }), at({ 0, 0, e }) }); q.n = fwd(nn); q.hit = 1; q.m = (u8)clampv(f.m, 0, 5); q.z = rad - s; q.p = p;
        float ao = 0; for (int w = 1; w <= 4; w++) { const float r = w * .05f; ao += (r - std::min(r, g->at(p + nn * r))) / r; } ao = sat(1 - ao * .3f); float sh = 1, w = .06f; for (int z = 0; z < 22; z++) { const V3 u = p + nn * .03f + L * w; if (!inside(u)) break; const float h = g->at(u); if (h < .004f) { sh = 0; break; } sh = std::min(sh, h * 9 / w); w += std::max(h, .03f); }
        const float lam = dot(nn, L); q.light = sat((.18f + .2f * (nn.y * .5f + .5f) + .72f * std::max(0.f, lam) * (.25f + .75f * sat(sh))) * (.35f + .65f * ao)); v->p[(size_t)j * R + i] = q;
    }
    std::lock_guard<std::mutex> lk(g_mx); if (g_order.size() > 260) { for (int i = 0; i < 130; i++) g_view.erase(g_order[i]); g_order.erase(g_order.begin(), g_order.begin() + 130); } if (!g_view.count(key)) g_order.push_back(key); g_view[key] = v; return v;
}

// ------------------------------------------------------------------ ink
static float dots(int X, int Y) { return fractf(.7548777f * X + .5698403f * Y + .31f * hashf(X >> 1, Y >> 1, 5)); }   // spread evenly, but not in rows
static void draw(G& g, float t, int id) {
    const Def& D = DEFS[id]; const M23& m = g.m; const float det = m.a * m.d - m.b * m.c; if (fabsf(det) < 1e-4f) return; const float S = g.S, scl = sqrtf(fabsf(det)), px = scl * 100 / S; const int R = clampv((int)(px * 1.25f + 15) / 16 * 16, 48, 208), fl = g.fill;
    static const int VIEW[] = { 0, 0, 2, 4, -3, -11 }, FLAT[] = { 0, 0, 1, 2, -2, -4 }; const int vi = hash2(g.seed, id, 77) % 6, yq = (int)roundf(D.yaw * 64) + (D.half.z < .6f || id == SHARK || id == EYE || id == ANGEL ? FLAT[vi] : VIEW[vi]) + (int)roundf(D.sway * 64 * W(t)); auto vw = look(id, yq, R); const View& v = *vw;
    C4 col[6], ink = g.sty(0x101010).ink; for (int i = 0; i < 6; i++) col[i] = g.col(D.c[i]); const C4 wt = { 1, 1, 1, 1 }; const C4 main = col[0]; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (int i = 0; i < 4; i++) { const V2 q = m.at({ i & 1 ? 104.f : -4.f, i & 2 ? 104.f : -4.f }); x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); }
    const float ia = m.d / det, ib = -m.b / det, ic = -m.c / det, id_ = m.a / det, px1 = S / scl;   // px1: one finished pixel, in the units of the 100 x 100 box
    const int kind = fl == F_FLASH || fl == F_CLIP || fl == F_STIPPLEF || fl == F_DUSTPIX ? 0 : fl == F_ENGRAVED || fl == F_INK || fl == F_HATCHF || fl == F_COMIC || fl == F_BICPEN || fl == F_SKETCH ? 1 : fl == F_HALFTONE || fl == F_ADDOTS || fl == F_HALFWAVEF ? 2 : fl == F_DITHER || fl == F_DFADE || fl == F_WORN ? 3 : fl == F_CHROME || fl == F_GOLD || fl == F_COPPER || fl == F_ROSEG || fl == F_DARKCHROME || fl == F_CANDYCHROME || fl == F_LIQUID || fl == F_LIQUIDBG || fl == F_BRUSHED ? 4 : fl == F_NEON || fl == F_LINE || fl == F_NIGHTCUT ? 5 : fl == F_MESH || fl == F_WIREBODY || fl == F_SKINF || fl == F_MOIREF || fl == F_LATTICEF ? 6 : fl == F_XRAY || fl == F_GLASS || fl == F_GEL || fl == F_ICE ? 7 : fl == F_HOLO || fl == F_RAINBOW || fl == F_OIL || fl == F_PEARL || fl == F_FOILF ? 8 : fl == F_FIRE || fl == F_LAVA || fl == F_EMBER || fl == F_SUNSET || fl == F_BLACKLIGHT || fl == F_GRAINF || fl == F_GLOWGRAIN || fl == F_AIRBRUSH ? 9 : fl == F_FLAT || fl == F_TWOTONE || fl == F_GRAD || fl == F_STICKER || fl == F_DUOLINE || fl == F_MARKER || fl == F_CRAYON || fl == F_FLATTIP || fl == F_BEVEL || fl == F_ECHO || fl == F_MISPRINT || fl == F_SPLITF || fl == F_SPEEDF ? 10 : 11;
    Reg reg; Sty ps; if (kind == 11) { reg.x0 = (int)x0; reg.y0 = (int)y0; reg.w = std::max(1, (int)(x1 - x0)); reg.h = std::max(1, (int)(y1 - y0)); reg.dmax = reg.w * .25f; reg.d.assign((size_t)reg.w * reg.h, 99.f); reg.m.assign((size_t)reg.w * reg.h, 1); ps = g.sty(D.c[0]); ps.ow = 0; }
    const bool flip = hash2(g.seed, id, 78) % 5 < 2;   // some look the other way
    auto samp = [&](float bx, float by) -> const Px3& { if (D.wave) { const float a = TAU * t; if (D.wave == WV_SWIM) bx += 2.6f * sinf(by * .07f + a) * sat(by / 70); else if (D.wave == WV_DRIFT) { bx += 2.2f * sinf(by * .09f - a) * sat((by - 40) / 50); by += 1.6f * sinf(a); } else { const float e = 1 + .012f * sinf(a); bx = 50 + (bx - 50) * e; } } if (flip) bx = 100 - bx; return v.at((int)floorf(bx * v.R / 100), (int)floorf(by * v.R / 100)); };
    const bool dk = lum(ink) < .5f; const C4 deep = mixc(ink, main, .1f); const int sd = g.seed;
    for (int y = std::max(0, (int)y0); y < std::min(g.cv->h, (int)y1 + 1); y++) for (int x = std::max(0, (int)x0); x < std::min(g.cv->w, (int)x1 + 1); x++) {
        const float dx = x + .5f - m.e, dy = y + .5f - m.f, bx = ia * dx + ic * dy, by = ib * dx + id_ * dy; const Px3& q = samp(bx, by); const float w = px1 * .62f; const Px3 *n[4] = { &samp(bx - w, by), &samp(bx + w, by), &samp(bx, by - w), &samp(bx, by + w) };
        if (g_parts && !q.hit) continue; if (!q.hit) { bool near_ = n[0]->hit || n[1]->hit || n[2]->hit || n[3]->hit; if (near_ && kind != 5 && kind != 7) g.cv->put(x, y, kind == 6 || kind == 3 ? (kind == 3 ? ink : mulc(main, .3f)) : ink); else if (near_) g.cv->put(x, y, main); else if (fl == F_STICKER || fl == F_DUOLINE) { const float e = px1 * 2.2f; if (samp(bx - e, by).hit || samp(bx + e, by).hit || samp(bx, by - e).hit || samp(bx, by + e).hit || samp(bx - e * .7f, by - e * .7f).hit || samp(bx + e * .7f, by + e * .7f).hit) g.cv->put(x, y, wt); } else if (fl == F_MISPRINT) { if (samp(bx - px1 * 2, by - px1 * 2).hit) g.cv->put(x, y, mixc(g.pal[2], wt, .15f)); } continue; }
        bool line = false; float cr = 0; for (int i = 0; i < 4; i++) { if (!n[i]->hit) continue; if (q.z - n[i]->z < -.075f * v.k) line = true; if (n[i]->m != q.m && (i & 1)) line = true; cr = std::max(cr, 1 - dot(n[i]->n, q.n)); } if (cr > .62f && q.light < .6f) line = true;
        if (g_parts) { PartPx& o = g_parts->at(x, y); o.a = col[q.m]; o.L = sat(q.light); o.nx = q.n.x; o.ny = q.n.y; o.id = 1; o.on = 1; o.mk = o.raw = 0; o.ln = line; continue; }
        const int X = (int)floorf(x / S), Y = (int)floorf(y / S); const C4 a = col[q.m]; const float L = q.light; C4 o = a;
        switch (kind) {
        case 0: { const float s = sat((.62f - L) * 1.9f); o = s > .93f || dots(X, Y) < s * 1.05f ? mixc(ink, a, .06f) : L > .8f ? mixc(a, wt, lum(a) > .8f ? 1.f : .42f) : a; if (line) o = ink; break; }
        case 1: { const float f = fl == F_BICPEN || fl == F_SKETCH ? .34f : .42f, c = (fl == F_INK || fl == F_HATCHF ? Y + X * .5f : Y + 5.f * q.n.x) * f + q.n.y * 1.1f, e = sat((.82f - L) * 1.35f); const C4 k = fl == F_BICPEN ? mixc(hex(0x1830A0), a, .15f) : ink, pa = fl == F_BICPEN || fl == F_SKETCH ? hex(0xF6F4EA) : mixc(a, wt, lum(a) < .25f ? .3f : .15f); o = fractf(c) < e || (L < .3f && fractf((X - Y) * .31f) < .45f) || L < .13f ? k : pa; if (line) o = k; break; }
        case 2: { const float cs = px > 130 ? 4.f : 3.f, gx = (x + y) * .7071f / (S * cs), gy = (y - x) * .7071f / (S * cs), u = fractf(gx) - .5f, e = fractf(gy) - .5f, s = sat(1.02f - L) * .72f; o = u * u + e * e < s * s ? ink : L > .82f ? mixc(a, wt, .6f) : a; if (line) o = ink; break; }
        case 3: { const float k = L * 1.15f * (.45f + .65f * lum(a)) + .04f; const bool on = k > (BAYER[imod(Y, 8)][imod(X, 8)] + .5f) / 64.f; o = on ? (fl == F_DITHER ? mixc(g.pal[4], wt, .3f) : a) : ink; if (line) o = ink; break; }
        case 4: { const float e = .5f - q.n.y * .48f + q.n.x * .12f + .06f * sinf(q.n.x * 6 + TAU * t); o = fl == F_LIQUID || fl == F_LIQUIDBG ? chromeAt(.5f + .5f * sinf(q.n.y * 5 + q.n.x * 3.4f + TAU * t), 0) : chromeAt(sat(e), fl == F_GOLD ? 2 : fl == F_COPPER ? 3 : fl == F_ROSEG ? 4 : g.seed & 1); if (fl == F_DARKCHROME) o = mulc(mixc(o, { .1f, .11f, .16f, 1 }, .35f), .85f); if (fl == F_CANDYCHROME) o = mixc(o, main, .45f); o = mixc(mulc(o, .5f + .62f * L), a, q.m ? .22f : .04f); if (L > .93f) o = wt; if (line) o = mulc(o, .22f); break; }
        case 5: { float e = 9; for (int i = 1; i <= 3 && e > 8; i++) { const float z = px1 * i * .8f; if (!samp(bx - z, by).hit || !samp(bx + z, by).hit || !samp(bx, by - z).hit || !samp(bx, by + z).hit) e = (float)i; } const bool ed = line || e < 2 || cr > .22f; if (fl == F_NEON) { o = ed ? mixc(a, wt, .55f) : mulc(a, .1f + .28f * L); if (!ed) o.a = .9f; } else if (fl == F_LINE) o = ed ? a : g.pal[0]; else o = ed ? a : L > .78f ? mulc(a, .7f) : hashf(X, Y, sd) > .972f ? wt : mixc(ink, a, .08f); break; }
        case 6: { const float f = 11; const V3 c = (q.p - D.mid) * (1 / std::max(D.half.x, std::max(D.half.y, D.half.z))); const float ar = atan2f(c.x, c.z + .0001f) * f / TAU * 2, hh = c.y * f, ring = fabsf(fractf(hh) - .5f), me = fabsf(fractf(ar) - .5f), th = clampv(.055f * 200 / std::max(60.f, px), .06f, .17f); const bool on = fl == F_SKINF || fl == F_MOIREF ? fractf(hh * 1.3f + q.n.x * .8f + (fl == F_MOIREF ? t : 0)) < .45f : ring < th || me < th * (.6f + .8f * fabsf(q.n.z)); const C4 gr = lum(main) > .4f ? main : mixc(main, wt, .5f); o = on ? mulc(gr, .18f) : mulc(gr, L > .7f ? 1.15f : L > .4f ? .9f : .62f); if (line) o = mulc(gr, .12f); break; }
        case 7: { const float e = powf(1 - sat(q.n.z), 1.3f); o = mixc(mulc(main, .12f), mixc(main, wt, .5f * e), sat(e * 1.25f + (q.m == 2 ? .25f : 0.f) + .12f * L)); if (line) o = mixc(main, wt, .75f); if (fl != F_XRAY && L > .9f) o = wt; break; }
        case 8: { o = hsv(.55f + q.n.x * .32f + q.n.y * .4f + t, fl == F_PEARL ? .22f : .5f, 1); o = mulc(o, .32f + .85f * L); if (L > .88f) o = wt; if (line) o = mulc(o, .2f); break; }
        case 9: { const float n_ = (hashf(X, Y, sd) - .5f) * .22f; const C4 rp[5] = { mixc(ink, g.pal[0], .25f), g.pal[1], g.pal[2], g.pal[3], mixc(g.pal[4], wt, .6f) }; C4 so[5] = { rp[0], rp[1], rp[2], rp[3], rp[4] }; std::sort(so, so + 5, [](const C4& p, const C4& q_) { return lum(p) < lum(q_); }); o = fl == F_FIRE || fl == F_LAVA || fl == F_EMBER ? ramp(FIRE_RAMP, 6, sat(L * 1.15f + n_)) : ramp(so, 5, sat(L * 1.1f + n_)); if (line) o = ink; break; }
        case 10: { o = L < .33f ? mixc(ink, a, .08f) : L < .55f ? mulc(a, .62f) : a; if (fl == F_FLAT || fl == F_MARKER || fl == F_FLATTIP) o = L < .4f ? mixc(ink, a, .1f) : a; if (fl == F_GRAD) o = mixc(mulc(a, .25f), mixc(a, wt, .25f), L); if (fl == F_MISPRINT && hashf(X, Y, sd) > .97f) o = mulc(o, .5f); if (fl == F_ECHO) { const float e = fractf(L * 4.5f - t); o = e < .5f ? a : mixc(ink, a, .1f); } if (fl == F_SPLITF || fl == F_SPEEDF) { if (imod((int)floorf(by / 9), 2)) o = mixc(wt, o, L < .5f ? .9f : .12f); } if (L > .86f && fl != F_ECHO) o = mixc(a, wt, .55f); if (line) o = ink; break; }
        default: { ps.a = a; ps.b = mulc(a, .35f); C4 c = fillColor(ps, reg, clampv(x - reg.x0, 0, reg.w - 1), clampv(y - reg.y0, 0, reg.h - 1), 99.f); c.a = 1; o = L < .3f ? mulc(c, .22f) : L < .52f ? mulc(c, .6f) : L > .85f ? mixc(c, wt, .35f) : c; if (line) o = ink; break; }
        }
        (void)dk; (void)deep; g.cv->put(x, y, satc(o));
    }
}
}   // namespace sc
#define SCM(n, i) static void m_##n(G& g, float t) { sc::draw(g, t, sc::i); }
#include "sculptlist.h"
