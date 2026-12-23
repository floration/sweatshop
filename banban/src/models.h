// models.h - every mesh. Boards are built once each; the rest are small shared parts.
#pragma once
#include "render.h"
#include "sim.h"

static const float WALLH = 0.45f, FIT = 0.86f, YOUTOP = 0.62f, HIGH = 0.36f;   // YOUTOP: your top face sits this high above the floor you stand on. HIGH: the raised floor
struct Mesh { u32 first, count; };
enum { M_GOAL, M_PAD, M_DISC, M_MIRROR, M_CRATE, M_BARREL, M_BALL, M_TUFT, M_ARROW, M_BUTTON, M_BED, M_SHUT, M_CLING, M_LADDER, M_N };

struct Builder {
    std::vector<Vtx> v; u32 mark = 0; void begin() { mark = (u32)v.size(); } Mesh end() { Mesh m = { mark, (u32)v.size() - mark }; return m; }
    void vert(vec3 p, vec3 n, float u, float w, float t, u32 c, float k) { Vtx q = { p, n, u, w, t, c, k }; v.push_back(q); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, float t, u32 col, float k = 0, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) { vert(a, n, u0, v0, t, col, k); vert(b, n, u1, v0, t, col, k); vert(c, n, u1, v1, t, col, k); vert(a, n, u0, v0, t, col, k); vert(c, n, u1, v1, t, col, k); vert(d, n, u0, v1, t, col, k); }
    // side of a box: x runs along the side, seen from outside. d: DN..DW
    void side(vec3 c, float hw, float y0, float y1, float out, int d, float t, u32 col, float k = 0, float v0 = 0, float v1 = 1) { vec3 n = V((float)DX[d], 0, (float)DY[d]), r = V(n.z, 0, -n.x), o = c + n * out; vec3 a = o - r * hw, b = o + r * hw; quad(V(a.x, c.y + y1, a.z), V(b.x, c.y + y1, b.z), V(b.x, c.y + y0, b.z), V(a.x, c.y + y0, a.z), n, t, col, k, 0, v0, 1, v1); }
    void top(vec3 c, float hx, float hz, float y, float t, u32 col, float k = 0) { quad(V(c.x - hx, c.y + y, c.z - hz), V(c.x + hx, c.y + y, c.z - hz), V(c.x + hx, c.y + y, c.z + hz), V(c.x - hx, c.y + y, c.z + hz), V(0, 1, 0), t, col, k); }
    void bevel(vec3 c, float h, float b, float y, int d, u32 col, float k, float t) { vec3 n = V((float)DX[d], 0, (float)DY[d]), r = V(n.z, 0, -n.x); vec3 o = c + n * h, i = c + n * (h - b), N = norm(n + V(0, 1, 0)), a = i - r * (h - b), e = i + r * (h - b), f = o + r * h, g = o - r * h; a.y = e.y = c.y + y; f.y = g.y = c.y + y - b; quad(a, e, f, g, N, t, col, k, 0, 0, 1, 0.06f); }
    void bar(vec3 a, vec3 e, float w, float h, u32 col, float k) { const vec3 f = norm(e - a), s = norm(cross(fabsf(f.y) > 0.9f ? V(0, 0, 1) : V(0, 1, 0), f)), u = cross(f, s); const vec3 q[4] = { s * w + u * h, s * w - u * h, s * -w - u * h, s * -w + u * h }, nn[4] = { s, u * -1, s * -1, u }; for (int i = 0; i < 4; i++) { const vec3 p = q[i], r = q[(i + 1) & 3]; quad(a + p, a + r, e + r, e + p, nn[i], -1, col, k); } quad(a + q[0], a + q[1], a + q[2], a + q[3], f * -1, -1, col, k); quad(e + q[0], e + q[1], e + q[2], e + q[3], f, -1, col, k); }   // a stick from a to e
};

static Mesh g_mesh[M_N];
static void buildShared(Builder& b) {
    const u32 W = 0xffffffff; const vec3 O = V(0, 0, 0), up = V(0, 1, 0);
    for (int i = 0; i < 4; i++) { b.begin(); b.top(O, 0.5f, 0.5f, 0, -1, W, (float)(2 + i)); g_mesh[i] = b.end(); }
    for (int i = 0; i < 2; i++) { b.begin(); b.top(O, 0.5f, 0.5f, 0, -1, W, (float)(9 + i)); g_mesh[M_BUTTON + i] = b.end(); }
    b.begin(); for (int d = 0; d < 4; d += 2) b.side(O, 0.5f, 0, 0.40f, 0.20f, d, 14, W, 0, 0.1f, 0.6f); b.quad(V(-0.5f, 0.40f, -0.20f), V(0.5f, 0.40f, -0.20f), V(0.5f, 0.40f, 0.20f), V(-0.5f, 0.40f, 0.20f), up, 20, W, 0, 0.1f, 0.1f, 0.9f, 0.4f); g_mesh[M_SHUT] = b.end();
    b.begin(); { const float h = 0.39f, c = 0.11f; const u32 k = rgba(1, 1, 1, 0.35f), lo = rgba(0.86f, 0.80f, 0.86f, 0.35f); for (int d = 0; d < 4; d++) { b.side(O, h, 0.02f, 0.78f - c, h, d, -1, lo, 8); b.bevel(O, h, c, 0.78f, d, k, 8, -1); } b.top(O, h - c, h - c, 0.78f, -1, k, 8); } g_mesh[M_CLING] = b.end();
    b.begin(); { const u32 y = rgba(0.62f, 0.95f, 0.12f, 0.35f), y2 = rgba(0.42f, 0.74f, 0.08f, 0.35f), s = rgba(0.97f, 0.97f, 0.92f, 0.35f); // a stepladder: two leaning pairs of rails, with rungs on both sides
        for (int d = -1; d <= 1; d += 2) { for (int e = -1; e <= 1; e += 2) b.bar(V(e * 0.32f, 0.0f, d * 0.38f), V(e * 0.24f, 0.80f, d * 0.09f), 0.045f, 0.045f, d > 0 ? y : y2, 1); for (int k = 0; k < 4; k++) { const float t = 0.17f + k * 0.21f, x = lerpf(0.32f, 0.24f, t); b.bar(V(-x, 0.80f * t, d * lerpf(0.39f, 0.10f, t)), V(x, 0.80f * t, d * lerpf(0.39f, 0.10f, t)), 0.028f, 0.040f, s, 1); } }
        b.bar(V(-0.29f, 0.81f, 0), V(0.29f, 0.81f, 0), 0.13f, 0.035f, y, 1); } g_mesh[M_LADDER] = b.end();
    b.begin(); { const float h = 0.40f, c = 0.045f; for (int d = 0; d < 4; d++) { b.side(O, h, 0.02f, 0.8f - c, h, d, 18, W); b.bevel(O, h, c, 0.8f, d, W, 0, 18); } b.top(O, h - c, h - c, 0.8f, 18, W); } g_mesh[M_CRATE] = b.end();
    b.begin(); { const int N = 18; const float R = 0.37f; auto pt = [](vec3 d, float r, float y) { return V(d.x * r, y, d.z * r); };
        for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N; vec3 p = V(cosf(a0), 0, sinf(a0)), q = V(cosf(a1), 0, sinf(a1)); float u0 = i * 2.0f / N, u1 = (i + 1) * 2.0f / N;
            const float ys[5] = { 0.02f, 0.10f, 0.40f, 0.68f, 0.76f }, rs[5] = { R * 0.93f, R, R * 1.03f, R, R * 0.93f }; for (int k = 0; k < 4; k++) { float v0 = 1 - ys[k] / 0.78f, v1 = 1 - ys[k + 1] / 0.78f; vec3 a = pt(p, rs[k + 1], ys[k + 1]), c = pt(q, rs[k + 1], ys[k + 1]), d = pt(q, rs[k], ys[k]), e = pt(p, rs[k], ys[k]); b.vert(a, p, u0, v1, 19, W, 7); b.vert(c, q, u1, v1, 19, W, 7); b.vert(d, q, u1, v0, 19, W, 7); b.vert(a, p, u0, v1, 19, W, 7); b.vert(d, q, u1, v0, 19, W, 7); b.vert(e, p, u0, v0, 19, W, 7); }
            vec3 d = pt(q, R * 0.82f, 0.76f), e = pt(p, R * 0.82f, 0.76f), d2 = pt(q, R * 0.80f, 0.72f), e2 = pt(p, R * 0.80f, 0.72f), z = V(0, 0.72f, 0); b.quad(pt(p, R * 0.93f, 0.76f), pt(q, R * 0.93f, 0.76f), d, e, up, 20, W, 7, 0, 0, 0.2f, 0.1f); b.quad(e, d, d2, e2, p * -1, 20, 0xff888888, 7, 0, 0, 0.2f, 0.1f);
            b.vert(z, up, 0.5f, 0.5f, 20, 0xffd0d0d0, 7); b.vert(e2, up, 0.5f + p.x * 0.45f, 0.5f + p.z * 0.45f, 20, 0xffd0d0d0, 7); b.vert(d2, up, 0.5f + q.x * 0.45f, 0.5f + q.z * 0.45f, 20, 0xffd0d0d0, 7); } } g_mesh[M_BARREL] = b.end();
    b.begin(); { const int A = 18, B = 10; auto s = [&](int i, int j) { float a = i * 2 * PI / A, t = j * PI / B; return V(sinf(t) * cosf(a), cosf(t), sinf(t) * sinf(a)); }; u32 c = rgba(1, 1, 1, 0.55f); const int o[6] = { 0, 1, 2, 0, 2, 3 }; for (int j = 0; j < B; j++) for (int i = 0; i < A; i++) { vec3 p[4] = { s(i, j), s(i + 1, j), s(i + 1, j + 1), s(i, j + 1) }; for (int k : o) b.vert(p[k], p[k], 0, 0, -1, c, 1); } } g_mesh[M_BALL] = b.end();
    b.begin(); for (int i = 0; i < 2; i++) { vec3 r = i ? V(0.32f, 0, 0.32f) : V(0.32f, 0, -0.32f), u = V(0, 0.55f, 0); b.quad(u - r, r + u, r, r * -1, up, 29, W, 6, 0.02f, 0.02f, 0.98f, 0.98f); } g_mesh[M_TUFT] = b.end();
    b.begin(); { // the hint arrow, pointing north
        u32 c = rgba(1, 0.85f, 0.1f, 0.5f), c2 = rgba(0.8f, 0.45f, 0.05f, 0.4f); float y = 0.10f; vec3 pts[8] = { V(0, y, -0.45f), V(0.32f, y, -0.08f), V(0.13f, y, -0.08f), V(0.13f, y, 0.35f), V(-0.13f, y, 0.35f), V(-0.13f, y, -0.08f), V(-0.32f, y, -0.08f), V(0, y, -0.45f) }; b.vert(pts[0], up, 0, 0, -1, c, 1); b.vert(pts[1], up, 0, 0, -1, c, 1); b.vert(pts[6], up, 0, 0, -1, c, 1); b.quad(pts[5], pts[2], pts[3], pts[4], up, -1, c, 1);
        vec3 dn = V(0, -y, 0); for (int i = 0; i < 7; i++) { vec3 e = pts[i + 1] - pts[i]; b.quad(pts[i], pts[i + 1], pts[i + 1] + dn, pts[i] + dn, norm(V(-e.z, 0, e.x)) * -1, -1, c2, 1); } } g_mesh[M_ARROW] = b.end();
}

// Each side of a board has its own space, with y = 0 the floor of that side. cellIn gives a cell as seen from side f, even if it is on the one underneath.
static inline float thick(const Level& L) { return 0.43f * (L.n + 2) / FIT; }
static inline vec3 cellPos(const Level& L, int c) { const int q = c % (L.n * L.n); return V(q % L.n - (L.n - 1) * 0.5f, L.hi[c] ? HIGH : 0.0f, q / L.n - (L.n - 1) * 0.5f); }
static inline vec3 cellIn(const Level& L, int c, int f) { vec3 p = cellPos(L, c); return L.face(c) == f ? p : V(-p.x, -thick(L) - p.y, p.z); }
static inline Aff spinZ(float a) { const float c = cosf(a), s = sinf(a); Aff r = { V(c, s, 0), V(-s, c, 0), V(0, 0, 1), V(0, 0, 0) }; return r; }
static inline Aff tumble(const Level& L, float a) { const vec3 c = V(0, -thick(L) * 0.5f, 0); return mul(moveTo(c), mul(spinZ(a), moveTo(c * -1))); }   // turn the whole block about the line through its middle, from front to back
static bool wallRing(const Level& L, int x, int y, int f = 0) { int n = L.n, k = f * 4; if (x < -1 || y < -1 || x > n || y > n) return false; if (y == -1) return !(x >= 0 && x < n && L.door[k + DN] == x); if (y == n) return !(x >= 0 && x < n && L.door[k + DS] == x); if (x == -1) return y >= n || (L.door[k + DW] != y && !L.seam(f, DW, y)); if (x == n) return y >= n || (L.door[k + DE] != y && !L.seam(f, DE, y)); return L.t[f * n * n + y * n + x] == T_WALL; }

// The board on side f, or with body = true the block under it, which gets its color when it is drawn. y = 0 is the floor.
static Mesh buildBoard(Builder& b, const Level& L, u32 seed, bool body, int f = 0) {
    auto high = [&](int x, int y) { return x >= 0 && y >= 0 && x < L.n && y < L.n && L.hi[f * L.n * L.n + y * L.n + x]; };
    b.begin(); const int n = L.n; const float o = (n - 1) * 0.5f, H = (n + 2) * 0.5f, F = (n + 2) / FIT, bv = 0.07f, ty = WALLH; const u32 W = 0xffffffff; const vec3 up = V(0, 1, 0);
    for (int y = -1; !body && y <= n; y++) for (int x = -1; x <= n; x++) {
        vec3 p = V(x - o, 0, y - o); float r = hashf(x, y, seed); bool ring = x < 0 || y < 0 || x >= n || y >= n;
        if ((x < 0 || x >= n) && y >= 0 && y < n && L.seam(f, x < 0 ? DW : DE, y)) { const float e = x < 0 ? -0.5f : 0.5f, sl = 0; b.quad(p + V(-e, 0, -0.5f), p + V(e, sl, -0.5f), p + V(e, sl, 0.5f), p + V(-e, 0, 0.5f), up, -1, W, 11); continue; }   // the rolled edge
        if (high(x, y)) { const float sh = ((x + y) & 1) ? 0.90f : 1.0f; b.top(p, 0.5f, 0.5f, HIGH, 6, rgba(sh, sh, sh)); for (int d = 0; d < 4; d++) if (!high(x + DX[d], y + DY[d]) && !wallRing(L, x + DX[d], y + DY[d], f)) { b.side(p, 0.5f, 0, HIGH, 0.5f, d, 11, W, 0, 0.02f, 0.62f); b.side(p, 0.5f, HIGH - 0.05f, HIGH + 0.004f, 0.506f, d, -1, rgba(1.0f, 0.93f, 0.55f, 0.3f), 1); const vec3 q = V((float)DX[d], 0, (float)DY[d]), s = V(-q.z, 0, q.x) * 0.5f, a = p + q * 0.5f + V(0, HIGH + 0.004f, 0), i = a - q * 0.06f; b.quad(a - s, a + s, i + s, i - s, up, -1, rgba(1.0f, 0.93f, 0.55f, 0.3f), 1); } continue; }
        if (!wallRing(L, x, y, f)) { float sh = ((x + y) & 1) ? 0.88f : 1.0f; b.top(p, 0.5f, 0.5f, 0, ring ? 23.0f : r < 0.10f ? 1.0f : 0.0f, ring ? W : rgba(sh, sh, sh)); continue; }
        bool open[4]; for (int d = 0; d < 4; d++) { open[d] = !wallRing(L, x + DX[d], y + DY[d], f); if (!open[d]) continue; float q = hashf(x * 7 + d, y * 3, seed + 5); bool outer = x + DX[d] < -1 || y + DY[d] < -1 || x + DX[d] > n || y + DY[d] > n; float t = outer ? 11.0f : ring ? (q < 0.13f ? 12.0f : q < 0.24f ? 13.0f : q < 0.36f ? 15.0f : q < 0.50f ? 9.0f : 10.0f) : (q < 0.25f ? 15.0f : q < 0.45f ? 9.0f : 10.0f); float v0 = t == 12 ? 0.08f : t == 10 ? 0.52f : t == 15 ? 0.15f : 0.02f; b.side(p, 0.5f, 0, ty - bv, 0.5f, d, t, W, 0, v0, t == 12 ? 0.92f : v0 + 0.48f); }   // walls are low, so they show part of their texture
        float x0 = open[DW] ? bv - 0.5f : -0.5f, x1 = open[DE] ? 0.5f - bv : 0.5f, z0 = open[DN] ? bv - 0.5f : -0.5f, z1 = open[DS] ? 0.5f - bv : 0.5f; b.quad(p + V(x0, ty, z0), p + V(x1, ty, z0), p + V(x1, ty, z1), p + V(x0, ty, z1), up, ring ? 20.0f : 2.0f, W);
        const float yl = ty - bv; if (open[DW]) b.quad(p + V(-0.5f, yl, -0.5f), p + V(x0, ty, z0), p + V(x0, ty, z1), p + V(-0.5f, yl, 0.5f), norm(V(-1, 1, 0)), 20, W, 0, 0.1f, 0.1f, 0.2f, 0.4f); if (open[DE]) b.quad(p + V(0.5f, yl, -0.5f), p + V(x1, ty, z0), p + V(x1, ty, z1), p + V(0.5f, yl, 0.5f), norm(V(1, 1, 0)), 20, W, 0, 0.1f, 0.1f, 0.2f, 0.4f);
        if (open[DN]) b.quad(p + V(-0.5f, yl, -0.5f), p + V(0.5f, yl, -0.5f), p + V(x1, ty, z0), p + V(x0, ty, z0), norm(V(0, 1, -1)), 20, W, 0, 0.1f, 0.1f, 0.9f, 0.2f); if (open[DS]) b.quad(p + V(-0.5f, yl, 0.5f), p + V(0.5f, yl, 0.5f), p + V(x1, ty, z1), p + V(x0, ty, z1), norm(V(0, 1, 1)), 20, W, 0, 0.1f, 0.1f, 0.9f, 0.2f);
    }
    // the body: a shiny block with cut corners, a striped belt under the board, and a chute below every door
    const float yb = -0.43f * F, cut = 0.07f * F, bz = 0.06f * F, belt = 0.075f * F; u32 main = rgba(1, 1, 1, 0.45f), low = rgba(0.84f, 0.80f, 0.84f, 0.45f);
    auto pt = [&](int i, float in, float y) { static const int sx[8] = { -1, 1, 1, 1, 1, -1, -1, -1 }, sz[8] = { -1, -1, -1, 1, 1, 1, 1, -1 }, cx[8] = { 1, 1, 0, 0, 1, 1, 0, 0 }; i &= 7; float h = H - in, k = h - cut; return V(sx[i] * (cx[i] ? k : h), y, sz[i] * (cx[i] ? h : k)); };
    const float ys[4] = { 0, -belt, yb + (L.two ? belt : bz), yb }, in[4] = { 0, 0.004f * F, 0.004f * F, L.two ? 0.004f * F : bz };   // with two sides both ends are the same
    for (int i = 0; i < 8; i++) { vec3 a = pt(i, 0, 0), c = pt(i + 1, 0, 0), e = c - a, nn = norm(V(e.z, 0, -e.x)); if (dot(nn, a + c) < 0) nn = nn * -1; float w = len(e); for (int k = 0; k < 3; k++) { if ((k > 0) != body) continue; vec3 N = k == 2 ? norm(nn + V(0, -1, 0)) : nn; vec3 p = pt(i, in[k], ys[k]), q = pt(i + 1, in[k], ys[k]), r = pt(i + 1, in[k + 1], ys[k + 1]), s = pt(i, in[k + 1], ys[k + 1]); if (k == 0) b.quad(p, q, r, s, N, 16, W, 7, 0, 0, w / belt, 1); else b.quad(p, q, r, s, N, -1, k == 2 ? low : main, 8); }
        if (body && !L.two) { vec3 z = V(0, yb, 0); b.vert(z, up * -1, 0, 0, -1, low, 8); b.vert(pt(i, bz, yb), up * -1, 0, 0, -1, low, 8); b.vert(pt(i + 1, bz, yb), up * -1, 0, 0, -1, low, 8); } }
    if (body) return b.end();
    { vec3 A = V(-H, -0.01f, -H); b.quad(A, A + V(2 * H, 0, 0), A + V(2 * H, 0, 2 * H), A + V(0, 0, 2 * H), up * -1, 20, 0xff909090); }
    for (int d = 1; d < 4; d += 2) for (int y = 0; y < n; y++) if (L.seam(f, d, y)) b.side(V(0, 0, y - o), 0.5f, yb * 0.5f, 0, H + 0.014f * F, d, -1, W, 12, 0, H * 0.5f);   // the strip that leads round
    for (int d = 0; d < 4; d++) if (L.door[d + f * 4] >= 0) { float k = L.door[d + f * 4] - o; vec3 c = d == DN || d == DS ? V(k, 0, 0) : V(0, 0, k); b.side(c, 0.5f, -belt * 1.02f, 0, H + 0.012f * F, d, 23, W); if (d == DS) continue; b.side(c, 0.72f, -belt * 2.6f, -belt * 1.02f, H + 0.012f * F, d, -1, rgba(0.12f, 0.08f, 0.12f, 0.2f), 1); b.side(c, 0.50f, -belt * 2.35f, -belt * 1.02f, H + 0.016f * F, d, 30, W); }
    return b.end();
}
