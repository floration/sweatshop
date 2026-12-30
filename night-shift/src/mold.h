// mold.h - building machines out of code: chamfered blocks, extruded outlines, turned parts, pipes and tracks. Taken from OPERAND (../operand/src/mold.h)
// and fitted to this game's vertices. y is up and +z is forward. Colors are linear light. own() takes its color from the instance. pane() makes a window.
#pragma once
#include "mesh.h"

enum { K_PAINT = 70, K_BARE, K_GLASSY, K_GLOW, K_WINDOW };
enum { M_BRICK = 10, M_BOARD, M_CLOTH, M_LEAF, M_SLATE, M_PLASTER, M_TIN };   // surfaces that shaders\scene.frag draws itself
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline float rnd01(u32& r) { r = r * 1664525u + 1013904223u; return (r >> 8) * (1.0f / 16777216.0f); }
struct P2 { float x, y; };

struct Forge {
    std::vector<MV> v; M34 m = mI(); vec3 col = { 1, 1, 1 }; bool team = false; int mat = 0, win = 0;   // mat: 0 paint, 10 to 16 see below, 40 bare metal, 80 glass, 90 a window, 127 glows. win: number of the window, or of the board
    vec3 ta = { 1, 0, 0 }, tb = { 0, 0, 0 }, tc = { 0, 0, 0 }; float t0 = 0;   // along and across the board being made, for its grain
    void pane(vec3 c, vec3 s, vec3 u, float w, float h, vec3 out) { paint(V(1, 1, 1), 90); win++; ta = s * (1 / w); tb = u * (1 / h); tc = c - s * (w * .5f) - u * (h * .5f); quad(c - s * (w * .5f) - u * (h * .5f), c + s * (w * .5f) - u * (h * .5f), c + s * (w * .5f) + u * (h * .5f), c - s * (w * .5f) + u * (h * .5f), out); }

    Forge& paint(vec3 c, int mt = 0) { col = c; mat = mt; team = false; return *this; }
    Forge& own(int mt = 0) { col = V(1, 1, 1); mat = mt; team = true; return *this; }
    void put(vec3 p, vec3 n) {
        auto q = [](float x) { return (u32)(powf(clampf(x, 0, 1), 1 / 2.2f) * 255 + .5f); };
        MV t = {}; t.p = mpt(m, p); t.n = norm(mdir(m, n)); t.c = q(col.x) | q(col.y) << 8 | q(col.z) << 16 | 0xff000000u; t.ro = 200; t.ki = (u8)(mat == 0 ? K_PAINT : mat >= 10 && mat <= 16 ? mat + 50 : mat == 40 ? K_BARE : mat == 80 ? K_GLASSY : mat == 90 ? K_WINDOW : K_GLOW); t.me = (u8)win; t.bn[3] = team ? 0 : 9; auto sn = [](float x) { return (i16)(clampf(x / 8, -1, 1) * 32767); }; t.uv[0] = sn(dot(p - tc, ta)); t.uv[1] = sn(dot(p - tc, tb)); v.push_back(t);
    }
    void tri(vec3 a, vec3 b, vec3 c, vec3 out) { vec3 n = cross(b - a, c - a); if (dot(n, n) < 1e-16f) return; n = norm(n); if (dot(n, out) < 0) { n = -n; std::swap(b, c); } put(a, n); put(b, n); put(c, n); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 out) { tri(a, b, c, out); tri(a, c, d, out); }
    void smoothQuad(vec3 a, vec3 na, vec3 b, vec3 nb, vec3 c, vec3 nc, vec3 d, vec3 nd) { if (len(b - a) > 1e-5f) { put(a, na); put(b, nb); put(c, nc); } if (len(d - c) > 1e-5f) { put(a, na); put(c, nc); put(d, nd); } }
    // eight corners, numbered by bits x y z, with every edge cut off
    void hexa(const vec3* c, float bev) {
        static const int F[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } }; vec3 mid = V(0, 0, 0), in[6][8]; for (int i = 0; i < 8; i++) mid += c[i] * .125f;
        for (int f = 0; f < 6; f++) {
            for (int k = 0; k < 4; k++) { int i = F[f][k]; vec3 a = c[F[f][(k + 1) & 3]] - c[i], b = c[F[f][(k + 3) & 3]] - c[i]; in[f][i] = c[i] + norm(a) * tmin(bev, len(a) * .45f) + norm(b) * tmin(bev, len(b) * .45f); }
            vec3 fc = (c[F[f][0]] + c[F[f][1]] + c[F[f][2]] + c[F[f][3]]) * .25f; quad(in[f][F[f][0]], in[f][F[f][1]], in[f][F[f][2]], in[f][F[f][3]], fc - mid);
        }
        if (bev <= 0) return; static const int FX[3][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 } };
        for (int i = 0; i < 8; i++) for (int b = 0; b < 3; b++) { int j = i | 1 << b; if (j == i) continue; int o1 = (b + 1) % 3, o2 = (b + 2) % 3, f1 = FX[o1][i >> o1 & 1], f2 = FX[o2][i >> o2 & 1]; quad(in[f1][i], in[f1][j], in[f2][j], in[f2][i], (c[i] + c[j]) * .5f - mid); }
        for (int i = 0; i < 8; i++) tri(in[FX[0][i & 1]][i], in[FX[1][i >> 1 & 1]][i], in[FX[2][i >> 2 & 1]][i], c[i] - mid);
    }
    void box(vec3 c, vec3 s, float bev = .012f) { taper(c, s, 1, 1, 0, bev); }
    // the top is kx by kz as big as the foot and moved forward by dz
    void taper(vec3 c, vec3 s, float kx, float kz, float dz, float bev = .012f) { if (mat == M_BOARD) { win++; tc = c; const bool lx = s.x >= s.y && s.x >= s.z, ly = !lx && s.y >= s.z; ta = V(lx, ly, !lx && !ly); tb = V(!lx, lx || !ly, lx || ly) - ta * 0; } vec3 p[8]; for (int i = 0; i < 8; i++) { float x = i & 1 ? .5f : -.5f, y = i & 2 ? .5f : -.5f, z = i & 4 ? .5f : -.5f; bool t = (i & 2) != 0; p[i] = c + V(x * s.x * (t ? kx : 1), y * s.y, z * s.z * (t ? kz : 1) + (t ? dz : 0)); } hexa(p, bev); }
    // an outline seen from the side (x is forward, y is up), given a width. Its middle has to see every corner
    void side(std::initializer_list<P2> o, float x0, float x1, float bev = .012f) {
        std::vector<P2> p(o); const int n = (int)p.size(); P2 c = { 0, 0 }; for (P2 q : p) { c.x += q.x / n; c.y += q.y / n; } std::vector<P2> in(n);
        for (int i = 0; i < n; i++) { float dx = c.x - p[i].x, dy = c.y - p[i].y, l = tmax(1e-4f, sqrtf(dx * dx + dy * dy)); in[i] = { p[i].x + dx / l * tmin(bev * 1.3f, l * .5f), p[i].y + dy / l * tmin(bev * 1.3f, l * .5f) }; }
        if (x0 > x1) std::swap(x0, x1); auto P = [](P2 q, float x) { return V(x, q.y, q.x); };
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n; vec3 out = V(0, (p[i].y + p[j].y) * .5f - c.y, (p[i].x + p[j].x) * .5f - c.x), e = V(0, p[j].y - p[i].y, p[j].x - p[i].x), nn = V(0, e.z, -e.y); if (dot(nn, out) < 0) nn = -nn;
            quad(P(p[i], x0 + bev), P(p[j], x0 + bev), P(p[j], x1 - bev), P(p[i], x1 - bev), nn); quad(P(p[i], x0 + bev), P(p[j], x0 + bev), P(in[j], x0), P(in[i], x0), nn + V(-1, 0, 0)); quad(P(p[i], x1 - bev), P(p[j], x1 - bev), P(in[j], x1), P(in[i], x1), nn + V(1, 0, 0));
            tri(P(c, x0), P(in[i], x0), P(in[j], x0), V(-1, 0, 0)); tri(P(c, x1), P(in[i], x1), P(in[j], x1), V(1, 0, 0));
        }
    }
    static M34 along(vec3 a, vec3 b) { vec3 y = norm(b - a), x = norm(fabsf(y.y) < .9f ? cross(V(0, 1, 0), y) : cross(V(0, 0, 1), y)); M34 t = { x, y, cross(x, y), a }; return t; }   // y runs from a to b
    // turned on a lathe round y: radius and height, point by point
    void lathe(const std::vector<P2>& p, int n) {
        for (size_t i = 0; i + 1 < p.size(); i++) {
            float dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, l = sqrtf(dx * dx + dy * dy); if (l < 1e-6f) continue; float nr = dy / l, ny = -dx / l;
            for (int k = 0; k < n; k++) { float a = 2 * PI * k / n, b = 2 * PI * (k + 1) / n; vec3 da = V(cosf(a), 0, sinf(a)), db = V(cosf(b), 0, sinf(b)), Y = V(0, 1, 0), na = da * nr + Y * ny, nb = db * nr + Y * ny; smoothQuad(da * p[i].x + Y * p[i].y, na, db * p[i].x + Y * p[i].y, nb, db * p[i + 1].x + Y * p[i + 1].y, nb, da * p[i + 1].x + Y * p[i + 1].y, na); }
        }
    }
    void turned(vec3 a, vec3 b, const std::vector<P2>& p, int n) { M34 old = m; m = m * along(a, b); lathe(p, n); m = old; }
    void cyl(vec3 a, vec3 b, float ra, float rb, int n = 12, float bev = .01f) { float l = len(b - a); bev = tmin(bev, l * .3f); float ba = tmin(bev, ra * .5f), bb = tmin(bev, rb * .5f); turned(a, b, { { 0, 0 }, { ra - ba, 0 }, { ra, ba }, { rb, l - bb }, { rb - bb, l }, { 0, l } }, n); }
    // a smooth body through rings laid on each other: height, half its width, half its depth, moved forward by. sq: 2 round, 3 and up more and more like a box
    struct Ring { float y, rx, rz, z; };
    void loft(const std::vector<Ring>& r, int n = 20, float sq = 2) {
        auto P = [&](const Ring& q, int k) { float a = 2 * PI * k / n, c = cosf(a), s = sinf(a), e = powf(powf(fabsf(c), sq) + powf(fabsf(s), sq), -1 / sq); return V(c * e * q.rx, q.y, s * e * q.rz + q.z); }; const int R = (int)r.size();
        auto N = [&](int i, int k) { vec3 t = P(r[i], k + 1) - P(r[i], k - 1), u = P(r[tmin(i + 1, R - 1)], k) - P(r[tmax(i - 1, 0)], k); vec3 q = cross(u, t); if (len(q) < 1e-7f) return V(0, i ? 1.f : -1.f, 0); q = norm(q); vec3 o = P(r[i], k) - V(0, r[i].y, r[i].z); return dot(q, o) < 0 ? -q : q; };
        for (int i = 0; i + 1 < R; i++) for (int k = 0; k < n; k++) smoothQuad(P(r[i], k), N(i, k), P(r[i], k + 1), N(i, k + 1), P(r[i + 1], k + 1), N(i + 1, k + 1), P(r[i + 1], k), N(i + 1, k));
    }
    void pipe(vec3 a, vec3 b, float r, int n = 8) { cyl(a, b, r, r, n, 0); }
    void path(std::initializer_list<vec3> l, float r, int n = 8) { const vec3* p = l.begin(); for (size_t i = 0; i + 1 < l.size(); i++) { pipe(p[i], p[i + 1], r, n); if (i) ball(p[i], V(r, r, r), n, 4); } }   // a bent pipe with a ball in every bend
    void ball(vec3 c, vec3 r, int n = 12, int rows = 8, float lo = -PI / 2, float hi = PI / 2) {
        for (int j = 0; j < rows; j++) for (int i = 0; i < n; i++) {
            auto N = [&](int a, int b) { float p = 2 * PI * a / n, q = lo + (hi - lo) * b / rows; return V(cosf(p) * cosf(q), sinf(q), sinf(p) * cosf(q)); }; auto P = [&](vec3 d) { return c + V(d.x * r.x, d.y * r.y, d.z * r.z); }; auto M = [&](vec3 d) { return norm(V(d.x / r.x, d.y / r.y, d.z / r.z)); };
            vec3 a = N(i, j), b = N(i + 1, j), d = N(i + 1, j + 1), e = N(i, j + 1); smoothQuad(P(a), M(a), P(b), M(b), P(d), M(d), P(e), M(e));
        }
    }
    void capsule(vec3 a, vec3 b, float ra, float rb, int n = 10) { cyl(a, b, ra, rb, n, 0); ball(a, V(ra, ra, ra), n, 6); ball(b, V(rb, rb, rb), n, 6); }
    void ring(vec3 c, vec3 axis, float R, float r, int n = 24, int k = 8) {
        M34 old = m; m = m * along(c, c + axis);
        for (int i = 0; i < n; i++) for (int j = 0; j < k; j++) { auto D = [&](int a, int b) { float p = 2 * PI * a / n, q = 2 * PI * b / k; return V(cosf(p) * cosf(q), sinf(q), sinf(p) * cosf(q)); }; auto P = [&](int a, int b) { return V(cosf(2 * PI * a / n), 0, sinf(2 * PI * a / n)) * R + D(a, b) * r; }; smoothQuad(P(i, j), D(i, j), P(i + 1, j), D(i + 1, j), P(i + 1, j + 1), D(i + 1, j + 1), P(i, j + 1), D(i, j + 1)); }
        m = old;
    }
    // a tank's track: links round two end wheels. z0..z1 are the middles of the end wheels
    void track(float x, float w, float z0, float z1, float yb, float R) {
        const float run = z1 - z0, half = PI * R, all = 2 * (run + half); const int n = (int)(all / (R * .42f)); paint(V(.09f, .09f, .10f));
        for (int i = 0; i < n; i++) {
            float s = all * i / n, z, y, a; if (s < run) { z = z0 + s; y = yb + 2 * R; a = 0; } else if (s < run + half) { a = (s - run) / R; z = z1 + sinf(a) * R; y = yb + R + cosf(a) * R; } else if (s < 2 * run + half) { z = z1 - (s - run - half); y = yb; a = PI; } else { a = PI + (s - 2 * run - half) / R; z = z0 + sinf(a) * R; y = yb + R + cosf(a) * R; }
            M34 old = m, t = { V(1, 0, 0), V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a)), V(x, y, z) }; m = m * t; box(V(0, 0, 0), V(w, R * .16f, all / n * .86f), .015f); box(V(0, R * .1f, 0), V(w * .8f, R * .1f, all / n * .3f), .01f); m = old;
        }
        paint(V(.16f, .16f, .17f)); side({ { z0 - R * .8f, yb + R }, { z0 - R * .5f, yb + R * .28f }, { z1 + R * .5f, yb + R * .28f }, { z1 + R * .8f, yb + R }, { z1 + R * .5f, yb + R * 1.72f }, { z0 - R * .5f, yb + R * 1.72f } }, x - w * .3f, x + w * .3f, .03f);
        const int k = tmax(3, (int)(run / (R * 1.5f)) + 1); for (int i = 0; i < k; i++) { bool e = i == 0 || i == k - 1; float z = z0 + run * i / (k - 1), q = e ? R * .82f : R * .66f, y = yb + (e ? R : R * .74f); for (int sx = -1; sx <= 1; sx += 2) { paint(V(.36f, .37f, .39f), 40); cyl(V(x + sx * w * .22f, y, z), V(x + sx * w * .46f, y, z), q, q * .92f, 14, .03f); paint(V(.10f, .10f, .11f)); cyl(V(x + sx * w * .44f, y, z), V(x + sx * w * .50f, y, z), q * .35f, q * .3f, 8, .02f); } }
    }
    template <class F> void at(vec3 p, float yaw, F f, float pitch = 0) { M34 old = m; vec3 z = V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)), x = V(cosf(yaw), 0, -sinf(yaw)); M34 t = { x, cross(z, x), z, p }; m = m * t; f(); m = old; }
    template <class F> void both(F f) { f(1.0f); f(-1.0f); }   // the same on the other side
};
