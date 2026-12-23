// models.h - every model, built from code at startup.
#pragma once
#include "land.h"
#include "dress.h"
#include <initializer_list>

struct Vtx {
    float p[3];
    int8_t n[4];
    u8 c[4];
}; // n.w = 127: glowing lens.  c.a = 255: keeps its own colour, whatever tint the object gets
struct P2 {
    float a, b;
};
struct MeshRange {
    u32 first, count;
};

struct ModelBuilder {
    std::vector<Vtx> v;
    MeshRange range[M_COUNT];
    float reach[M_COUNT]; // how far each model sticks out from its own middle
    vec3 col;
    float heat;
    bool glow;
    u32 r;
    ModelBuilder() {
        col = V(.2f, .2f, .2f);
        heat = 0;
        glow = false;
        r = 1234567;
        memset(range, 0, sizeof range);
        memset(reach, 0, sizeof reach);
        memset(lo, 0, sizeof lo);
    }
    void mat(float R, float G, float B, float h = 0) {
        col = V(R, G, B);
        heat = h;
    }
    float rr(float a, float b) { return a + (b - a) * rnd01(r); }

    void tri(vec3 a, vec3 b, vec3 c, vec3 out) {
        vec3 n = cross(b - a, c - a);
        if (len(n) < 1e-9f) return; // nothing to see
        n = norm(n);
        if (dot(n, out) < 0) n = -n;
        tri3(a, b, c, n, n, n);
    }
    // Everything passes through X, so a part can be modelled straight and then turned, moved or mirrored into place.
    Xf X = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, 0 } };
    int shine = 0; // 0 matt, 40 glossy, 80 metal
    void at(vec3 t = V(0, 0, 0), float yaw = 0, float pitch = 0, float roll = 0) {
        X = xfLook(t, yaw, pitch);
        X.x = rotAxis(X.x, X.z, roll);
        X.y = rotAxis(X.y, X.z, roll);
    }
    void tri3(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc) {
        vec3 q[3] = { mul(X, a), mul(X, b), mul(X, c) }, m[3] = { rot(X, na), rot(X, nb), rot(X, nc) };
        for (int i = 0; i < 3; i++) {
            Vtx t;
            t.p[0] = q[i].x;
            t.p[1] = q[i].y;
            t.p[2] = q[i].z;
            t.n[0] = (int8_t)(m[i].x * 127);
            t.n[1] = (int8_t)(m[i].y * 127);
            t.n[2] = (int8_t)(m[i].z * 127);
            t.n[3] = (int8_t)(glow ? 127 : shine);
            t.c[0] = (u8)(clampf(col.x, 0, 1) * 255);
            t.c[1] = (u8)(clampf(col.y, 0, 1) * 255);
            t.c[2] = (u8)(clampf(col.z, 0, 1) * 255);
            t.c[3] = (u8)(clampf(heat, 0, 1) * 255);
            v.push_back(t);
        }
    }
    void quad3(vec3 a, vec3 b, vec3 c, vec3 d, vec3 na, vec3 nb, vec3 nc, vec3 nd) {
        if (len(cross(b - a, c - a)) > 1e-9f) tri3(a, b, c, na, nb, nc);
        if (len(cross(c - a, d - a)) > 1e-9f) tri3(a, c, d, na, nc, nd);
    }
    // ---- smooth shapes: these get a normal per corner
    void egg(vec3 c, vec3 R, int rows = 8, int n = 12, float t0 = 0, float t1 = 1) { // t0..t1: how much of it, from the top down
        rows = few(rows), n = few(n);
        auto P = [&](int y, int x, vec3& nn) {
            float t = PI * lerpf(t0, t1, y / (float)rows), a = 2 * PI * x / n;
            vec3 q = V(sinf(t) * cosf(a), cosf(t), sinf(t) * sinf(a));
            nn = norm(V(q.x / R.x, q.y / R.y, q.z / R.z));
            return c + V(q.x * R.x, q.y * R.y, q.z * R.z);
        };
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < n; j++) {
                vec3 k[4], a = P(i, j, k[0]), b = P(i, j + 1, k[1]), d = P(i + 1, j + 1, k[2]), e = P(i + 1, j, k[3]);
                quad3(a, b, d, e, k[0], k[1], k[2], k[3]);
            }
    }
    // A turned part again, round instead of faceted: points are (distance along the axis, radius). soft: no edges between the rings either
    void turn(vec3 o, vec3 d, std::initializer_list<P2> pr, int n = 14, bool soft = false) {
        d = norm(d);
        n = few(n);
        vec3 u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u);
        const P2* p = pr.begin();
        int m = (int)pr.size();
        auto slope = [&](int k) { // normal of ring segment k, as (along, outward)
            P2 q = { -(p[k + 1].b - p[k].b), p[k + 1].a - p[k].a };
            float l = sqrtf(q.a * q.a + q.b * q.b);
            if (l > 1e-7f) q.a /= l, q.b /= l;
            return q;
        };
        for (int k = 0; k + 1 < m; k++) {
            P2 s = slope(k), s0 = s, s1 = s;
            if (soft && k > 0) s0 = slope(k - 1), s0.a = (s0.a + s.a) * .5f, s0.b = (s0.b + s.b) * .5f;
            if (soft && k + 2 < m) s1 = slope(k + 1), s1.a = (s1.a + s.a) * .5f, s1.b = (s1.b + s.b) * .5f;
            for (int i = 0; i < n; i++) {
                float t0 = 2 * PI * i / n, t1 = 2 * PI * (i + 1) / n;
                vec3 a = u * cosf(t0) + w * sinf(t0), b = u * cosf(t1) + w * sinf(t1);
                quad3(o + d * p[k].a + a * p[k].b, o + d * p[k].a + b * p[k].b, o + d * p[k + 1].a + b * p[k + 1].b,
                      o + d * p[k + 1].a + a * p[k + 1].b, norm(a * s0.b + d * s0.a), norm(b * s0.b + d * s0.a),
                      norm(b * s1.b + d * s1.a), norm(a * s1.b + d * s1.a));
            }
        }
    }
    // A box with rounded edges. top: how wide its upper end is compared to its lower one
    void rbox(vec3 c, vec3 h, float r, float top = 1) {
        r = tmin(r, tmin(h.x, tmin(h.y, h.z)) * .98f);
        const float H[3] = { h.x, h.y, h.z };
        auto pos = [&](const float* q, vec3& n) {
            float k[3], l[3];
            for (int i = 0; i < 3; i++) k[i] = clampf(q[i], -(H[i] - r), H[i] - r), l[i] = q[i] - k[i];
            n = norm(V(l[0], l[1], l[2]));
            vec3 p = V(k[0], k[1], k[2]) + n * r;
            float s = lerpf(1, top, (p.y + h.y) / (2 * h.y));
            return c + V(p.x * s, p.y, p.z * s);
        };
        for (int ax = 0; ax < 3; ax++)
            for (int sg = -1; sg <= 1; sg += 2) {
                int U = (ax + 1) % 3, W = (ax + 2) % 3;
                float gu[6] = { -H[U], -H[U] + r * .42f, -H[U] + r, H[U] - r, H[U] - r * .42f, H[U] },
                      gw[6] = { -H[W], -H[W] + r * .42f, -H[W] + r, H[W] - r, H[W] - r * .42f, H[W] };
                if (low) { // one bevel instead of two
                    gu[1] = gu[2], gu[2] = gu[3], gu[3] = gu[5];
                    gw[1] = gw[2], gw[2] = gw[3], gw[3] = gw[5];
                }
                const int GN = low ? 3 : 5;
                for (int i = 0; i < GN; i++)
                    for (int j = 0; j < GN; j++) {
                        vec3 p[4], n[4];
                        for (int k = 0; k < 4; k++) {
                            float q[3];
                            q[ax] = sg * H[ax];
                            q[U] = gu[i + (k == 1 || k == 2)];
                            q[W] = gw[j + (k >= 2)];
                            p[k] = pos(q, n[k]);
                        }
                        quad3(p[0], p[1], p[2], p[3], n[0], n[1], n[2], n[3]);
                    }
            }
    }
    // A round bar along any path, thick as r at one end and r1 at the other, flattened by sq, with round ends.
    void sweep(const std::vector<vec3>& p, float r0, float r1, int n = 8, float sq = 1, vec3 up = V(0, 1, 0)) {
        int m = (int)p.size();
        n = few(n);
        std::vector<vec3> P, N;
        const int CAP = low ? 1 : 2;
        vec3 last = V(0, 0, 0);
        for (int i = -CAP; i < m + CAP; i++) {
            int k = i < 0 ? 0 : i >= m ? m - 1 : i;
            vec3 d = norm(p[tmin(k + 1, m - 1)] - p[tmax(k - 1, 0)]);
            vec3 x = cross(d, up);
            x = len(x) < .05f ? norm(cross(d, V(1, 0, .2f))) : norm(x);
            if (sq == 1 && i > -CAP) { // a round bar has no up: carry the last ring along, so that it never twists
                vec3 c = last - d * dot(last, d);
                if (len(c) > .05f) x = norm(c);
            }
            last = x;
            vec3 y = cross(x, d);
            float r = lerpf(r0, r1, k / tmax(1.0f, m - 1.0f)), e = i < 0 ? -i / (float)CAP : i >= m ? (i - m + 1) / (float)CAP : 0,
                  ca = cosf(e * PI / 2), sa = sinf(e * PI / 2) * (i < 0 ? -1.0f : 1.0f);
            for (int j = 0; j < n; j++) {
                float a = 2 * PI * j / n;
                vec3 o = x * cosf(a) + y * (sinf(a) * sq), q = x * cosf(a) + y * (sinf(a) / tmax(sq, .01f));
                P.push_back(p[k] + o * (r * ca) + d * (r * sa * tmin(1.0f, sq)));
                N.push_back(norm(norm(q) * ca + d * sa));
            }
        }
        for (int i = 0; i + 1 < m + 2 * CAP; i++)
            for (int j = 0; j < n; j++) {
                int a = i * n + j, b = i * n + (j + 1) % n, c = b + n, d = a + n;
                quad3(P[a], P[b], P[c], P[d], N[a], N[b], N[c], N[d]);
            }
    }
    void torus(vec3 c, vec3 axis, float R, float t, int n = 16, int m = 7) {
        n = few(n), m = few(m);
        vec3 d = norm(axis), u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u);
        auto P = [&](int i, int j, vec3& nn) {
            float a = 2 * PI * i / n, b = 2 * PI * j / m;
            vec3 o = u * cosf(a) + w * sinf(a);
            nn = o * cosf(b) + d * sinf(b);
            return c + o * R + nn * t;
        };
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++) {
                vec3 k[4], a = P(i, j, k[0]), b = P(i + 1, j, k[1]), e = P(i + 1, j + 1, k[2]), f = P(i, j + 1, k[3]);
                quad3(a, b, e, f, k[0], k[1], k[2], k[3]);
            }
    }
    // A flat outline with thickness: points anticlockwise in (x, y), extruded from z0 to z1. Any shape a fan from its middle can fill.
    void plate(const std::vector<P2>& p, float z0, float z1) {
        int n = (int)p.size();
        vec3 m = V(0, 0, 0);
        for (P2 q : p) m += V(q.a / n, q.b / n, 0);
        for (int i = 0; i < n; i++) {
            P2 a = p[i], b = p[(i + 1) % n];
            tri(V(m.x, m.y, z0), V(a.a, a.b, z0), V(b.a, b.b, z0), V(0, 0, z0 < z1 ? -1.0f : 1.0f));
            tri(V(m.x, m.y, z1), V(a.a, a.b, z1), V(b.a, b.b, z1), V(0, 0, z0 < z1 ? 1.0f : -1.0f));
            vec3 o = V(b.b - a.b, a.a - b.a, 0);
            quad(V(a.a, a.b, z0), V(b.a, b.b, z0), V(b.a, b.b, z1), V(a.a, a.b, z1), o);
        }
    }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 out) {
        tri(a, b, c, out);
        tri(a, c, d, out);
    }
    // Eight corners: bottom ring then top ring, each (-x-z, +x-z, +x+z, -x+z)
    void hex(const vec3* p) {
        vec3 m = V(0, 0, 0);
        for (int i = 0; i < 8; i++) m += p[i] * 0.125f;
        static const int f[6][4] = { { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 },
                                     { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 } };
        for (int i = 0; i < 6; i++) {
            vec3 c = (p[f[i][0]] + p[f[i][1]] + p[f[i][2]] + p[f[i][3]]) * 0.25f;
            quad(p[f[i][0]], p[f[i][1]], p[f[i][2]], p[f[i][3]], c - m);
        }
    }
    void box(float x0, float y0, float z0, float x1, float y1, float z1) {
        vec3 p[8] = { V(x0, y0, z0), V(x1, y0, z0), V(x1, y0, z1), V(x0, y0, z1),
                      V(x0, y1, z0), V(x1, y1, z0), V(x1, y1, z1), V(x0, y1, z1) };
        hex(p);
    }
    // Tapered box: bottom centre a with half sizes (ax,az), top centre b with (bx,bz)
    void taper(vec3 a, float ax, float az, vec3 b, float bx, float bz) {
        vec3 p[8] = { a + V(-ax, 0, -az), a + V(ax, 0, -az), a + V(ax, 0, az), a + V(-ax, 0, az),
                      b + V(-bx, 0, -bz), b + V(bx, 0, -bz), b + V(bx, 0, bz), b + V(-bx, 0, bz) };
        hex(p);
    }
    void cyl(vec3 a, vec3 b, float ra, float rb, int n, bool caps = true) {
        vec3 d = norm(b - a), u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u);
        for (int i = 0; i < n; i++) {
            float t0 = 2 * PI * i / n, t1 = 2 * PI * (i + 1) / n;
            vec3 o0 = u * cosf(t0) + w * sinf(t0), o1 = u * cosf(t1) + w * sinf(t1);
            quad(a + o0 * ra, a + o1 * ra, b + o1 * rb, b + o0 * rb, o0 + o1);
            if (caps) {
                tri(a, a + o0 * ra, a + o1 * ra, -d);
                tri(b, b + o0 * rb, b + o1 * rb, d);
            }
        }
    }
    // Everything that moves is built twice: once properly, and once with half as many corners for when it is far away or a shadow.
    bool low = false;
    MeshRange lo[M_COUNT];
    int few(int n) const { return low ? tmax(3, (n + 1) / 2) : n; }
    void begin(int m) {
        (low ? lo : range)[m].first = (u32)v.size();
        at();
        shine = 0;
        glow = false;
        heat = 0;
    }
    void end(int m) {
        if (low) {
            lo[m].count = (u32)v.size() - lo[m].first;
            return;
        }
        range[m].count = (u32)v.size() - range[m].first;
        for (u32 i = range[m].first; i < v.size(); i++) reach[m] = tmax(reach[m], len(V(v[i].p[0], v[i].p[1], v[i].p[2])));
    }

    void use(vec3 c, float own = 0) { mat(c.x, c.y, c.z, own); }
    void on(vec3 c, float own = 0) { // from here on: a lens that glows
        glow = true;
        use(c, own);
    }
    void off() {
        glow = false;
        heat = 0;
    }
    // A turned part: distance along the axis and radius, point by point. Going back down the axis makes the inside of a tube.
    void lathe(vec3 o, vec3 d, std::initializer_list<P2> pr, int n, float turn = 0) {
        d = norm(d);
        vec3 u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u);
        const P2* p = pr.begin();
        for (size_t k = 0; k + 1 < pr.size(); k++) {
            float h0 = p[k].a, h1 = p[k + 1].a, r0 = p[k].b, r1 = p[k + 1].b;
            for (int i = 0; i < n; i++) {
                float t0 = turn + 2 * PI * i / n, t1 = turn + 2 * PI * (i + 1) / n;
                vec3 o0 = u * cosf(t0) + w * sinf(t0), o1 = u * cosf(t1) + w * sinf(t1);
                quad(o + d * h0 + o0 * r0, o + d * h0 + o1 * r0, o + d * h1 + o1 * r1, o + d * h1 + o0 * r1,
                     (o0 + o1) * (h1 - h0) - d * (2 * (r1 - r0)));
            }
        }
    }
    // A side view (z, y) given thickness from x0 to x1, with its edges cut by b. The outline has to be visible from its middle.
    void slab(std::initializer_list<P2> pr, float x0, float x1, float b) {
        const P2* p = pr.begin();
        int n = (int)pr.size();
        float mz = 0, my = 0;
        for (int i = 0; i < n; i++) {
            mz += p[i].a / n;
            my += p[i].b / n;
        }
        auto in = [&](int i) {
            float dz = mz - p[i].a, dy = my - p[i].b, k = tmin(.8f, 1.3f * b / tmax(1e-5f, sqrtf(dz * dz + dy * dy)));
            P2 q = { p[i].a + dz * k, p[i].b + dy * k };
            return q;
        };
        for (int s = 0; s < 2; s++) {
            float X = s ? x1 : x0, E = s ? x1 - b : x0 + b, nx = s ? 1.0f : -1.0f;
            for (int i = 0; i < n; i++) {
                int j = (i + 1) % n;
                P2 a = in(i), c = in(j);
                tri(V(X, my, mz), V(X, a.b, a.a), V(X, c.b, c.a), V(nx, 0, 0));
                if (b > 0)
                    quad(V(E, p[i].b, p[i].a), V(E, p[j].b, p[j].a), V(X, c.b, c.a), V(X, a.b, a.a),
                         norm(V(0, (p[i].b + p[j].b) * .5f - my, (p[i].a + p[j].a) * .5f - mz)) + V(nx, 0, 0));
            }
        }
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            quad(V(x0 + b, p[i].b, p[i].a), V(x0 + b, p[j].b, p[j].a), V(x1 - b, p[j].b, p[j].a), V(x1 - b, p[i].b, p[i].a),
                 V(0, (p[i].b + p[j].b) * .5f - my, (p[i].a + p[j].a) * .5f - mz));
        }
    }
    void tube(std::initializer_list<vec3> pts, float r0, float r1, int n) { // a bent pipe
        const vec3* p = pts.begin();
        int m = (int)pts.size() - 1;
        for (int i = 0; i < m; i++) cyl(p[i], p[i + 1], lerpf(r0, r1, i / (float)m), lerpf(r0, r1, (i + 1) / (float)m), n, i == m - 1);
    }
    void hoop(vec3 c, vec3 axis, float R, float t, int n, int sides = 4, float from = 0, float part = 1) { // a round bar bent into a ring
        vec3 d = norm(axis), u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u);
        for (int i = 0; i < n; i++) {
            float a = from + 2 * PI * part * i / n, b = from + 2 * PI * part * (i + 1) / n;
            cyl(c + (u * cosf(a) + w * sinf(a)) * R, c + (u * cosf(b) + w * sinf(b)) * R, t, t, sides, false);
        }
    }
    void bolt(vec3 c, vec3 out, float R) { lathe(c, out, { { 0, R }, { R * .6f, R * .8f }, { R * .6f, 0 } }, 5); }
    void ball(vec3 c, vec3 R, int rows, int n) { // smooth, unlike blob
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < n; j++) {
                auto at = [&](int y, int x) {
                    float t = PI * y / rows, a = 2 * PI * x / n;
                    return V(sinf(t) * cosf(a), cosf(t), sinf(t) * sinf(a));
                };
                auto on_ = [&](vec3 q) { return c + V(q.x * R.x, q.y * R.y, q.z * R.z); };
                vec3 a = at(i, j), b = at(i, j + 1), d = at(i + 1, j + 1), e = at(i + 1, j);
                quad(on_(a), on_(b), on_(d), on_(e), a + b + d + e);
                if (i == 0) tri(on_(a), on_(d), on_(e), d + e);
            }
    }
    void fin3(vec3 a, vec3 b, vec3 c, vec3 out, float t) { // a plate a to c, narrowing to a point at b
        vec3 o = norm(out) * t;
        tri(a + o, b, c + o, out);
        tri(a - o, b, c - o, -out);
        quad(a + o, a - o, b, b, a - c);
        quad(c + o, c - o, b, b, c - a);
    }
    void rock(int sd);
    void scenery();
    void zonkers();
    void eye(vec3 c, float R, vec3 look, float lid, float angry, vec3 skin);
    void arch(bool top);
    void gnome(bool mad);
    void bosses();
    void lodgers();
    void gear();
    void arms();
    void yard();
    void blob(vec3 c, float R, float sq, int sd) {
        r = 313 + sd * 17;
        const int N = 4, K = 7;
        vec3 p[N + 1][K];
        for (int i = 0; i <= N; i++)
            for (int j = 0; j < K; j++) {
                float t = PI * i / N, a = 2 * PI * (j + .5f * (i & 1)) / K, w = (i == 0 || i == N) ? 1.0f : rr(.84f, 1.14f);
                p[i][j] = c + V(sinf(t) * cosf(a) * w, cosf(t) * sq, sinf(t) * sinf(a) * w) * R;
            }
        for (int i = 0; i < N; i++)
            for (int j = 0; j < K; j++) {
                int k = (j + 1) % K;
                vec3 o = (p[i][j] + p[i + 1][k]) * .5f - c;
                tri(p[i][j], p[i][k], p[i + 1][j], o);
                tri(p[i][k], p[i + 1][k], p[i + 1][j], o);
            }
    }
    void ring(vec3 c, float R, float t, float hgt, int n) {
        for (int i = 0; i < n; i++) {
            float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
            vec3 u = V(cosf(a), 0, sinf(a)), w = V(cosf(b), 0, sinf(b)), up = V(0, hgt, 0);
            quad(c + u * R, c + w * R, c + w * R + up, c + u * R + up, u + w);
            quad(c + u * (R - t), c + w * (R - t), c + w * (R - t) + up, c + u * (R - t) + up, -(u + w));
            quad(c + u * R + up, c + w * R + up, c + w * (R - t) + up, c + u * (R - t) + up, V(0, 1, 0));
            quad(c + u * R, c + w * R, c + w * (R - t), c + u * (R - t), V(0, -1, 0));
        }
    }

    void build() {
        begin(M_CUBE);
        mat(1, 1, 1);
        box(-.5f, -.5f, -.5f, .5f, .5f, .5f);
        end(M_CUBE);
        scenery();
        memcpy(lo, range, sizeof lo); // the town has its own far-off versions
        zonkers();
        low = true;
        zonkers();
        low = false;
    }
};
#include "models_world.h"
#include "models_zonk.h"
#include "models_extra.h"
#include "models_more.h"
// Built once, then used both to draw and to decide what a shot hits.
static const ModelBuilder& models() {
    static ModelBuilder b;
    static bool built = (b.build(), true);
    (void)built;
    return b;
}
