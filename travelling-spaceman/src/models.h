// models.h - every shape in the game is made here at startup: simple solids for the props, and one rounded block mesh per island.
#pragma once
#include "render.h"
#include "world.h"

struct Mesh { u32 first = 0, count = 0; };
enum Shape { M_RBOX, M_SBOX, M_BOX, M_BALL, M_CYL, M_CONE, M_RING, M_DISC, M_PLATE, M_TUBE, M_ARCH, M_GABLE, M_HIP, M_NOSE, M_SHAPES };
static Mesh g_mesh[M_SHAPES], g_land[NISL];

struct Builder {
    std::vector<Vtx> v;
    void tri(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc, float ao0 = 1, float ao1 = 1, float ao2 = 1, float m = 0) { if (dot(cross(b - a, c - a), na + nb + nc) < 0) { std::swap(b, c); std::swap(nb, nc); std::swap(ao1, ao2); } if (len(cross(b - a, c - a)) < 1e-9f) return; Vtx q[3] = { { a, na, ao0, m }, { b, nb, ao1, m }, { c, nc, ao2, m } }; v.insert(v.end(), q, q + 3); }
    Mesh begin() { Mesh m; m.first = (u32)v.size(); return m; } void end(Mesh& m) { m.count = (u32)v.size() - m.first; }
    // a cube of size 1 with round edges
    void rbox(float r, int seg) {
        const float h = 0.5f; for (int f = 0; f < 6; f++) { const vec3 n = dirv(f), a = dirv((f + 2) % 6), b = cross(n, a); const int N = seg * 2 + 1; auto par = [&](int i) { return i <= seg ? -h + r * i / seg : h - r + r * (i - seg - 1) / seg; };
            auto pt = [&](int i, int j, vec3& o) { float x = par(i), y = par(j); vec3 p = a * x + b * y + n * h; auto in = [&](float q) { return clampf(q, -h + r, h - r); }; vec3 c = a * in(x) + b * in(y) + n * (h - r); o = norm(p - c); return c + o * r; };
            for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { vec3 n0, n1, n2, n3, p0 = pt(i, j, n0), p1 = pt(i + 1, j, n1), p2 = pt(i + 1, j + 1, n2), p3 = pt(i, j + 1, n3); tri(p0, p1, p2, n0, n1, n2); tri(p0, p2, p3, n0, n2, n3); } }
    }
    // turns a profile (radius, height) round the y axis
    void lathe(const std::vector<vec3>& p, int seg, bool smooth_) { for (size_t i = 0; i + 1 < p.size(); i++) for (int k = 0; k < seg; k++) { auto at = [&](size_t q, int s) { float a = s * 2 * PI / seg; return V(p[q].x * cosf(a), p[q].y, p[q].x * sinf(a)); }; auto nr = [&](size_t q, int s) { vec3 d; if (smooth_) { size_t a = q ? q - 1 : q, b = q + 1 < p.size() ? q + 1 : q; d = p[b] - p[a]; } else d = p[i + 1] - p[i]; float an = s * 2 * PI / seg; return norm(V(d.y * cosf(an), -d.x, d.y * sinf(an))); }; vec3 a = at(i, k), b = at(i, k + 1), c = at(i + 1, k + 1), d = at(i + 1, k), na = nr(i, k), nb = nr(i, k + 1), nc = nr(i + 1, k + 1), nd = nr(i + 1, k); tri(a, b, c, na, nb, nc); tri(a, c, d, na, nc, nd); } }
    void ball(int seg) { std::vector<vec3> p; for (int i = 0; i <= seg; i++) { float a = PI * i / seg - PI / 2; p.push_back(V(0.5f * cosf(a), 0.5f * sinf(a), 0)); } lathe(p, seg * 2, true); }
    void torus(float R, float r, int seg, int side) { std::vector<vec3> p; for (int i = 0; i < seg; i++) for (int k = 0; k < side; k++) { auto pt = [&](int a, int b, vec3& n) { float x = a * 2 * PI / seg, y = b * 2 * PI / side; vec3 d = V(cosf(x), 0, sinf(x)); n = d * cosf(y) + V(0, sinf(y), 0); return d * R + n * r; }; vec3 n[4], a = pt(i, k, n[0]), b = pt(i + 1, k, n[1]), c = pt(i + 1, k + 1, n[2]), d = pt(i, k + 1, n[3]); tri(a, b, c, n[0], n[1], n[2]); tri(a, c, d, n[0], n[2], n[3]); } }

    // what grows on the first planet, made in one piece with its rock: 4 grass, 5 petals, 6 pebbles (7, the garden paths, is part of the rock's own faces)
    void blade(vec3 b, vec3 t, vec3 up, float r, float m) { const vec3 d = norm(t - b), x = norm(cross(fabsf(d.y) < 0.8f ? V(0, 1, 0) : V(1, 0, 0), d)), z = cross(d, x); vec3 p[3]; for (int k = 0; k < 3; k++) { const float a = k * 2 * PI / 3; p[k] = b + (x * cosf(a) + z * sinf(a)) * r; } for (int k = 0; k < 3; k++) { const vec3 e = p[k], f = p[(k + 1) % 3], n = norm((e + f) * 0.5f - b), l = norm(n + up); tri(e, f, t, l, l, up, 0.55f, 0.55f, 1, m); } }
    void lump(vec3 o, vec3 up, float r, float h, float m) { const vec3 x = fabsf(up.y) > 0.5f ? V(1, 0, 0) : V(0, 1, 0), z = cross(up, x); for (int k = 0; k < 6; k++) { auto at = [&](int j) { const float a = j * PI / 3; return (x * cosf(a) + z * sinf(a)) * r; }; const vec3 a = at(k), b = at(k + 1), t = up * h, l = up * (-h * 0.6f); tri(o + a, o + b, o + t, norm(a + up * r), norm(b + up * r), up, 0.8f, 0.8f, 1, m); tri(o + a, o + b, o + l, norm(a), norm(b), up * -1, 0.8f, 0.8f, 0.5f, m); } }
    void garden(const Island& L) {
        for (int c = 0; c < L.cells(); c++) {
            if (L.t[c]) continue; bool busy = c == L.start.c; for (int w : L.path) busy |= w / 6 == c; for (const Spot& d : L.doors) busy |= d.c == c; for (int i = 0; i < L.s0.n; i++) busy |= L.s0.it[i].c == c; if (busy) continue;
            for (int u = 0; u < 6; u++) { const int f = L.nb(c, opp(u)); if (f < 0 || L.t[f] != T_ROCK) continue; const int back = L.nb(f, opp(u)), over = L.nb(c, u); if (back < 0 || !L.t[back] || (over >= 0 && L.t[over])) continue; /* and nothing in the ditches: there is a wall beside every cell of those */ bool ditch = false; for (int d = 0; d < 6; d++) { const int q = L.nb(c, d); ditch |= (d >> 1) != (u >> 1) && q >= 0 && L.t[q] == T_ROCK; } if (ditch) continue;
                u32 h = (u32)c * 2654435761u + u * 977 + 5; rnd32(h); const vec3 up = dirv(u), x = dirv((u + 2) % 6), z = cross(up, x), o = L.pos(c) - up * 0.5f; auto pick = [&] { float a = rnd01(h) * 0.8f - 0.4f, b = rnd01(h) * 0.8f - 0.4f; if (fabsf(a) < 0.2f && fabsf(b) < 0.2f) a += a < 0 ? -0.2f : 0.2f; return o + x * a + z * b; };
                const float k = rnd01(h); if (k < 0.55f) for (int n = 1 + rnd32(h) % 3; n; n--) { const vec3 p = pick(); for (int j = 0; j < 4; j++) { const float a = j * 1.6f + rnd01(h); const vec3 out = x * cosf(a) + z * sinf(a); blade(p + out * 0.02f, p + out * (0.05f + 0.05f * rnd01(h)) + up * (0.10f + 0.10f * rnd01(h)), up, 0.022f, 4); } }
                if (k > 0.40f && k < 0.62f) for (int n = 1 + rnd32(h) % 3; n; n--) { const vec3 p = pick(); const float t = 0.12f + 0.08f * rnd01(h); blade(p, p + up * t, up, 0.014f, 4); lump(p + up * t, up, 0.052f, 0.035f, 5); }
                if (k > 0.75f && k < 0.92f) for (int n = 1 + rnd32(h) % 3; n; n--) lump(pick(), up, 0.04f + 0.05f * rnd01(h), 0.035f + 0.03f * rnd01(h), 6); }
        }
    }
    // one island. Every open face is a 3x3 patch whose rim bends over the edge where nothing continues it.
    void land(const Island& L) {
        auto sol = [&](int x, int y, int z) { if (x < 0 || y < 0 || z < 0 || x >= L.n[0] || y >= L.n[1] || z >= L.n[2]) return false; const u8 t = L.t[L.at(x, y, z)]; return t == T_ROCK || t == T_METAL || t == T_EMIT || t == T_RECV; }; const float R = 0.13f;
        for (int c = 0; c < L.cells(); c++) {
            int p[3]; L.xyz(c, p); if (!sol(p[0], p[1], p[2])) continue; const float matl = L.t[c] == T_ROCK ? 1.0f : L.t[c] == T_METAL ? 2.0f : 3.0f; const float r = L.t[c] == T_ROCK ? R : 0.06f; const vec3 o = V((float)p[0], (float)p[1], (float)p[2]);
            for (int f = 0; f < 6; f++) {
                auto s = [&](vec3 d) { return sol(p[0] + (int)lroundf(d.x), p[1] + (int)lroundf(d.y), p[2] + (int)lroundf(d.z)); }; const vec3 n = dirv(f), a = dirv((f + 2) % 6), b = cross(n, a); if (s(n)) continue;
                const bool ea[2] = { !s(a * -1), !s(a) }, eb[2] = { !s(b * -1), !s(b) }; const float at[4] = { -0.5f, -0.5f + r, 0.5f - r, 0.5f }; float ao[2][2]; for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { const vec3 da = a * (i ? 1.0f : -1.0f), db = b * (j ? 1.0f : -1.0f); const int k1 = s(n + da), k2 = s(n + db), k3 = s(n + da + db); ao[i][j] = 1 - 0.20f * (k1 && k2 ? 3 : k1 + k2 + k3); }
                auto pt = [&](int i, int j, vec3& nn, float& sh) { const float x = at[i], y = at[j]; auto in = [&](float q, const bool* e) { if (q < 0) return e[0] ? tmax(q, -0.5f + r) : q; return e[1] ? tmin(q, 0.5f - r) : q; }; const vec3 q = a * x + b * y + n * 0.5f, k = a * in(x, ea) + b * in(y, eb) + n * (0.5f - r); nn = norm(q - k); const float u = x + 0.5f, w = y + 0.5f; sh = lerpf(lerpf(ao[0][0], ao[1][0], u), lerpf(ao[0][1], ao[1][1], u), w); return o + k + nn * r; };
                const float m = std::find(L.path.begin(), L.path.end(), L.nb(c, f) * 6 + f) != L.path.end() ? 7.0f : matl;
                for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { vec3 k[4]; float h[4]; const vec3 q0 = pt(i, j, k[0], h[0]), q1 = pt(i + 1, j, k[1], h[1]), q2 = pt(i + 1, j + 1, k[2], h[2]), q3 = pt(i, j + 1, k[3], h[3]); tri(q0, q1, q2, k[0], k[1], k[2], h[0], h[1], h[2], m); tri(q0, q2, q3, k[0], k[2], k[3], h[0], h[2], h[3], m); }
            }
        }
    }
    void all(const World& W) {
        auto mk = [&](int i, auto f) { g_mesh[i] = begin(); f(); end(g_mesh[i]); }; mk(M_RBOX, [&] { rbox(0.13f, 3); }); mk(M_SBOX, [&] { rbox(0.045f, 2); }); mk(M_BOX, [&] { rbox(0.012f, 1); }); mk(M_BALL, [&] { ball(18); });
        mk(M_CYL, [&] { lathe({ V(0, -0.5f, 0), V(0.46f, -0.5f, 0), V(0.5f, -0.46f, 0), V(0.5f, 0.46f, 0), V(0.46f, 0.5f, 0), V(0, 0.5f, 0) }, 32, false); }); mk(M_CONE, [&] { lathe({ V(0, -0.5f, 0), V(0.5f, -0.5f, 0), V(0.30f, 0.5f, 0), V(0, 0.5f, 0) }, 28, false); });
        mk(M_RING, [&] { torus(0.5f, 0.06f, 40, 10); }); mk(M_DISC, [&] { lathe({ V(0, 0, 0), V(0.5f, 0, 0) }, 32, false); }); mk(M_PLATE, [&] { vec3 n = V(0, 1, 0), a = V(-0.5f, 0, -0.5f), b = V(0.5f, 0, -0.5f), c = V(0.5f, 0, 0.5f), d = V(-0.5f, 0, 0.5f); tri(a, b, c, n, n, n); tri(a, c, d, n, n, n); });
        mk(M_TUBE, [&] { lathe({ V(0.5f, -0.5f, 0), V(0.5f, 0.5f, 0) }, 12, false); });
        // a round-topped door leaf, one wide, one and a half tall, standing on the ground
        mk(M_ARCH, [&] { std::vector<vec3> o = { V(-0.5f, 0, 0), V(0.5f, 0, 0), V(0.5f, 1.0f, 0) }; for (int i = 1; i < 16; i++) { float a = PI * i / 16; o.push_back(V(0.5f * cosf(a), 1.0f + 0.5f * sinf(a), 0)); } o.push_back(V(-0.5f, 1.0f, 0)); const vec3 c = V(0, 0.7f, 0), z = V(0, 0, 0.5f), n = V(0, 0, 1); for (size_t i = 0; i < o.size(); i++) { vec3 a = o[i], b = o[(i + 1) % o.size()], e = norm(V(b.y - a.y, a.x - b.x, 0)); tri(c + z, a + z, b + z, n, n, n); tri(c - z, a - z, b - z, n * -1, n * -1, n * -1); tri(a - z, b - z, b + z, e, e, e); tri(a - z, b + z, a + z, e, e, e); } });
        // for the houses, all standing on the ground: the triangle under a pitched roof, a roof with four slopes cut off flat, and the nose of a rocket
        auto quad = [&](vec3 a, vec3 b, vec3 c, vec3 d, vec3 n) { n = norm(n); tri(a, b, c, n, n, n); tri(a, c, d, n, n, n); };
        mk(M_GABLE, [&] { const vec3 z = V(0, 0, 0.5f), l = V(-0.5f, 0, 0), r = V(0.5f, 0, 0), t = V(0, 1, 0), n = V(0, 0, 1); tri(l + z, r + z, t + z, n, n, n); tri(l - z, r - z, t - z, n * -1, n * -1, n * -1); quad(l - z, l + z, t + z, t - z, V(-1, 0.5f, 0)); quad(r - z, r + z, t + z, t - z, V(1, 0.5f, 0)); });
        mk(M_HIP, [&] { const float T = 0.33f; for (int s = -1; s <= 1; s += 2) { quad(V(s * 0.5f, 0, -0.5f), V(s * 0.5f, 0, 0.5f), V(s * T, 1, T), V(s * T, 1, -T), V((float)s, 0.5f - T, 0)); quad(V(-0.5f, 0, s * 0.5f), V(0.5f, 0, s * 0.5f), V(T, 1, s * T), V(-T, 1, s * T), V(0, 0.5f - T, (float)s)); } quad(V(-T, 1, -T), V(T, 1, -T), V(T, 1, T), V(-T, 1, T), V(0, 1, 0)); });
        mk(M_NOSE, [&] { std::vector<vec3> p; for (int i = 0; i <= 14; i++) { const float t = i / 14.0f; p.push_back(V(0.5f * (1 - powf(t, 1.9f)), t, 0)); } lathe(p, 32, true); });
        for (int i = 0; i < NISL; i++) { g_land[i] = begin(); land(W.isl[i]); if (!W.isl[i].doors.empty()) garden(W.isl[i]); end(g_land[i]); }
    }
};
