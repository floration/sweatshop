// phys.h - rolling: rigid dice with real corners, friction and spin on a table inside a round invisible wall
#pragma once
#include "model.h"

struct Body { vec3 p, v, w; quat q; int shape = 0; float size = 1; bool still = true; };
struct Hit { float x, power; };
struct World {
    std::vector<Body> b; std::vector<Hit> hits; float wall = 6.4f, t = 0; int calm = 0, tick = 0; bool running = false;
    static float inertia(const Body& b) { float R = g_shape[b.shape].R * b.size; return .27f * R * R; }
    static vec3 corner(const Body& b, const vec3& v) { return qrot(b.q, v * b.size); }
    static int upFace(const Body& b, float* how = nullptr) { const Shape& s = g_shape[b.shape]; int best = 0; float m = -2; for (int f = 0; f < (int)s.n.size(); f++) { float y = qrot(b.q, s.n[f]).y; if (b.shape == D4) y = -y; if (y > m) { m = y; best = f; } } if (how) *how = m; return best; }
    void push(Body& a, Body* o, vec3 at, vec3 n, float deep, float dt, float bounce, float mu) {   // n points into a
        vec3 ra = at - a.p, rb = o ? at - o->p : vec3(), v = a.v + cross(a.w, ra); if (o) v = v - o->v - cross(o->w, rb); float vn = dot(v, n), Ia = 1 / inertia(a), Ib = o ? 1 / inertia(*o) : 0;
        auto k = [&](vec3 d) { vec3 c = cross(ra, d); float m = 1 + dot(c, c) * Ia; if (o) { vec3 e = cross(rb, d); m += 1 + dot(e, e) * Ib; } return m; };
        auto hit = [&](vec3 j) { a.v = a.v + j; a.w = a.w + cross(ra, j) * Ia; if (o) { o->v = o->v - j; o->w = o->w - cross(rb, j) * Ib; } };
        float want = std::max(0.f, deep - .004f) * .18f / dt; want = std::min(want, 3.f); if (vn < -2.2f) { want = std::max(want, -vn * bounce); if (hits.size() < 8 && vn < -4) hits.push_back({ at.x, -vn }); } float jn = (want - vn) / k(n); if (jn <= 0) return; hit(n * jn);
        v = a.v + cross(a.w, ra); if (o) v = v - o->v - cross(o->w, rb); vec3 tv = v - n * dot(v, n); float l = len(tv); if (l > 1e-4f) { vec3 d = tv * (1 / l); hit(d * -std::min(l / k(d), mu * jn)); }
    }
    void step(float dt) {
        // corners are solved in a changing order: a fixed one quietly loads the dice (a D10 came up 60% more often on one side)
        t += dt; tick++; for (auto& a : b) { a.v.y -= 62 * dt; a.v = a.v * (1 - .12f * dt); a.w = a.w * (1 - .35f * dt); }
        for (int it = 0; it < 6; it++) {
            for (auto& a : b) { const Shape& s = g_shape[a.shape]; if (a.p.y < s.R * a.size + .02f) for (int i = 0, n = (int)s.verts.size(); i < n; i++) { u32 z = hash2(tick, it, 77); int k = (i + (z >> 8) % n) % n; if (z & 1) k = n - 1 - k; vec3 c = a.p + corner(a, s.verts[k]); if (c.y < .004f) push(a, nullptr, c, vec3(0, 1, 0), -c.y, dt, .42f, .34f); } float r = len2(a.p.x, a.p.z), lim = wall - s.R * a.size; if (r > lim) { vec3 n(-a.p.x / r, 0, -a.p.z / r); push(a, nullptr, a.p - n * (s.R * a.size), n, r - lim, dt, .5f, .2f); } }
            for (size_t i = 0; i < b.size(); i++) for (size_t j = i + 1; j < b.size(); j++) {
                Body &A = b[i], &B = b[j]; const Shape &sa = g_shape[A.shape], &sb = g_shape[B.shape]; vec3 d = A.p - B.p; float l = len(d), R = sa.R * A.size + sb.R * B.size; if (l >= R || l < 1e-4f) continue; vec3 n = d * (1 / l);
                float core = (sa.d * A.size + sb.d * B.size) * 1.03f; if (l < core) push(A, &B, B.p + n * (sb.d * B.size), n, core - l, dt, .4f, .15f);
                for (int side = 0; side < 2; side++) { Body &X = side ? B : A, &Y = side ? A : B; const Shape &sx = g_shape[X.shape], &sy = g_shape[Y.shape]; quat iq = qconj(Y.q); for (auto& v : sx.verts) { vec3 c = X.p + corner(X, v), q = qrot(iq, c - Y.p); if (dot(q, q) > sy.R * sy.R * Y.size * Y.size) continue; float m = -1e9; int f = 0; for (int k = 0; k < (int)sy.n.size(); k++) { float h = dot(q, sy.n[k]) - sy.d * Y.size; if (h > m) { m = h; f = k; } } if (m < 0) push(X, &Y, c, qrot(Y.q, sy.n[f]), -m, dt, .35f, .2f); } }
            }
        }
        float e = 0; for (auto& a : b) { a.p = a.p + a.v * dt; float w = len(a.w); if (w > 60) { a.w = a.w * (60 / w); w = 60; } if (w > 1e-5f) a.q = qnorm(qmul(qaxis(a.w, w * dt), a.q)); e = std::max(e, dot(a.v, a.v) + dot(a.w, a.w)); if (!(a.p.y > -5 && a.p.y < 60)) { a.p = vec3(0, 3, 0); a.v = a.w = vec3(); a.q = quat(); } }
        calm = e < .12f ? calm + 1 : 0;
    }
    // returns true once everything lies flat and still
    bool advance(float dt, Rng& r) {
        if (!running) return true; int n = std::max(1, (int)ceilf(dt * 240)); for (int i = 0; i < n; i++) step(dt / n); if (calm < 30 && t < 12) return false; bool cocked = false;
        for (auto& a : b) { float how; upFace(a, &how); if ((how < .995f || a.p.y > g_shape[a.shape].d * a.size + .12f) && t < 10) { a.v = vec3(r.range(-4, 4), r.range(6, 10), r.range(-4, 4)); a.w = vec3(r.range(-9, 9), r.range(-9, 9), r.range(-9, 9)); cocked = true; } } if (cocked) { calm = 0; return false; }
        for (auto& a : b) settle(a); running = false; return true;
    }
    static void settle(Body& a) { const Shape& s = g_shape[a.shape]; int f = upFace(a); vec3 n = qrot(a.q, s.n[f]); a.q = qnorm(qmul(qbetween(n, vec3(0, a.shape == D4 ? -1.f : 1.f, 0)), a.q)); a.p.y = s.d * a.size; a.v = a.w = vec3(); }
    void toss(Rng& r) {
        float side = r.range(0, 2 * PI); vec3 from(cosf(side), 0, sinf(side)), across(-from.z, 0, from.x); int n = (int)b.size(); t = 0; calm = 0; running = n > 0;
        for (int i = 0; i < n; i++) { Body& a = b[i]; int row = i / 4; a.p = from * (4.0f - row * 1.9f) + across * ((i % 4 - (std::min(n - row * 4, 4) - 1) * .5f) * 2.4f) + vec3(0, 3.2f + row * 2.3f, 0); a.v = from * r.range(-17, -10) + across * r.range(-3, 3) + vec3(0, r.range(-3, 3), 0); a.w = vec3(r.range(-22, 22), r.range(-22, 22), r.range(-22, 22)); quat q; float l; do { q = { r.range(-1, 1), r.range(-1, 1), r.range(-1, 1), r.range(-1, 1) }; l = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w; } while (l > 1 || l < .01f); a.q = qnorm(q); }   // points in the ball, so that no direction is favored
    }
    static void faceUp(Body& a, int f, float yaw) { const Shape& s = g_shape[a.shape]; quat q = qbetween(s.n[f], vec3(0, a.shape == D4 ? -1.f : 1.f, 0)); vec3 up = qrot(q, a.shape == D4 ? s.up[f] : s.up[f]); float a0 = atan2f(up.x, up.z); a.q = qnorm(qmul(qaxis(vec3(0, 1, 0), PI - a0 + yaw), q)); a.p.y = s.d * a.size; }
    void lineUp() {   // rows, biggest in front, highest number up, turned toward the camera
        int n = (int)b.size(); std::vector<int> row; if (n <= 4) row = { n }; else if (n <= 7) row = { n / 2, n - n / 2 }; else row = { n / 3, (n - n / 3) / 2, n - n / 3 - (n - n / 3) / 2 }; int i = 0; float z = -(float)(row.size() - 1) * 1.35f; Rng r(5);
        for (int k : row) { for (int j = 0; j < k; j++, i++) { Body& a = b[i]; const Shape& s = g_shape[a.shape]; int f = 0; for (int g = 0; g < (int)s.n.size(); g++) if (s.num[g] > s.num[f]) f = g; a.v = a.w = vec3(); a.p = vec3((j - (k - 1) * .5f) * 2.75f, 0, z + r.range(-.12f, .12f)); faceUp(a, f, r.range(-.3f, .3f)); } z += 2.7f; } running = false;
    }
};
