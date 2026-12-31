// mold.h - tools for building machines out of code: chamfered blocks, extruded outlines, turned parts, tubes, tracks and wheels.
// y is up and +z is forward. White with team on becomes the owner's color.
#pragma once
#include "base.h"
#include <algorithm>
#include <initializer_list>

struct Vtx {
    float p[3];
    int8_t n[4]; // w: material. 0 paint, 40 bare metal, 80 glass, 127 glows
    u8 c[4];     // a = 0: takes the owner's color
};
struct P2 {
    float x, y;
};
struct Forge {
    std::vector<Vtx> v;
    Xf m = xfIdent();
    vec3 col = { 1, 1, 1 };
    bool team = false;
    int mat = 0; // 0 paint, 40 bare metal, 80 glass, 127 glows

    Forge& paint(vec3 c, int mt = 0) {
        col = c, mat = mt, team = false;
        return *this;
    }
    Forge& own() {
        col = V(1, 1, 1), mat = 0, team = true;
        return *this;
    }
    void put(vec3 p, vec3 n) {
        p = mul(m, p);
        n = norm(rot(m, n));
        auto q = [](float x) { return (u8)(clampf(x, 0, 1) * 255 + .5f); };
        Vtx t = { { p.x, p.y, p.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), (int8_t)mat }, { q(col.x), q(col.y), q(col.z), (u8)(team ? 0 : 255) } };
        v.push_back(t);
    }
    void tri(vec3 a, vec3 b, vec3 c, vec3 out) {
        vec3 n = cross(b - a, c - a);
        if (dot(n, n) < 1e-12f) return;
        n = norm(n);
        if (dot(n, out) < 0) n = -n, std::swap(b, c);
        put(a, n), put(b, n), put(c, n);
    }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 out) {
        tri(a, b, c, out);
        tri(a, c, d, out);
    }
    void smoothQuad(vec3 a, vec3 na, vec3 b, vec3 nb, vec3 c, vec3 nc, vec3 d, vec3 nd) {
        if (len(b - a) > 1e-5f) put(a, na), put(b, nb), put(c, nc);
        if (len(d - c) > 1e-5f) put(a, na), put(c, nc), put(d, nd);
    }
    // eight corners, numbered by bits x y z, with every edge cut off
    void hexa(const vec3* c, float bev) {
        static const int F[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } };
        vec3 mid = V(0, 0, 0), in[6][8];
        for (int i = 0; i < 8; i++) mid += c[i] * .125f;
        for (int f = 0; f < 6; f++) {
            for (int k = 0; k < 4; k++) {
                int i = F[f][k];
                vec3 a = c[F[f][(k + 1) & 3]] - c[i], b = c[F[f][(k + 3) & 3]] - c[i];
                float la = len(a), lb = len(b);
                in[f][i] = c[i] + norm(a) * tmin(bev, la * .45f) + norm(b) * tmin(bev, lb * .45f);
            }
            vec3 fc = (c[F[f][0]] + c[F[f][1]] + c[F[f][2]] + c[F[f][3]]) * .25f;
            quad(in[f][F[f][0]], in[f][F[f][1]], in[f][F[f][2]], in[f][F[f][3]], fc - mid);
        }
        if (bev <= 0) return;
        static const int FX[3][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 } };
        for (int i = 0; i < 8; i++)
            for (int b = 0; b < 3; b++) {
                int j = i | 1 << b;
                if (j == i) continue;
                int o1 = (b + 1) % 3, o2 = (b + 2) % 3, f1 = FX[o1][i >> o1 & 1], f2 = FX[o2][i >> o2 & 1];
                quad(in[f1][i], in[f1][j], in[f2][j], in[f2][i], (c[i] + c[j]) * .5f - mid);
            }
        for (int i = 0; i < 8; i++) tri(in[FX[0][i & 1]][i], in[FX[1][i >> 1 & 1]][i], in[FX[2][i >> 2 & 1]][i], c[i] - mid);
    }
    void box(vec3 c, vec3 s, float bev = .04f) { taper(c, s, 1, 1, 0, bev); }
    // the top is kx by kz as big as the foot and moved forward by dz
    void taper(vec3 c, vec3 s, float kx, float kz, float dz, float bev = .04f) {
        vec3 p[8];
        for (int i = 0; i < 8; i++) {
            float x = i & 1 ? .5f : -.5f, y = i & 2 ? .5f : -.5f, z = i & 4 ? .5f : -.5f;
            bool t = (i & 2) != 0;
            p[i] = c + V(x * s.x * (t ? kx : 1), y * s.y, z * s.z * (t ? kz : 1) + (t ? dz : 0));
        }
        hexa(p, bev);
    }
    // an outline seen from the side (x is forward, y is up), given a width. It may be hollowed as long as its middle sees every corner
    void side(std::initializer_list<P2> o, float x0, float x1, float bev = .04f) {
        std::vector<P2> p(o);
        const int n = (int)p.size();
        P2 c = { 0, 0 };
        for (P2 q : p) c.x += q.x / n, c.y += q.y / n;
        std::vector<P2> in(n);
        for (int i = 0; i < n; i++) {
            float dx = c.x - p[i].x, dy = c.y - p[i].y, l = tmax(1e-4f, sqrtf(dx * dx + dy * dy));
            in[i] = { p[i].x + dx / l * tmin(bev * 1.3f, l * .5f), p[i].y + dy / l * tmin(bev * 1.3f, l * .5f) };
        }
        if (x0 > x1) std::swap(x0, x1);
        auto P = [](P2 q, float x) { return V(x, q.y, q.x); };
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            vec3 out = V(0, (p[i].y + p[j].y) * .5f - c.y, (p[i].x + p[j].x) * .5f - c.x);
            // which side of an edge is outside: away from the middle
            vec3 e = V(0, p[j].y - p[i].y, p[j].x - p[i].x), nn = V(0, e.z, -e.y);
            if (dot(nn, out) < 0) nn = -nn;
            quad(P(p[i], x0 + bev), P(p[j], x0 + bev), P(p[j], x1 - bev), P(p[i], x1 - bev), nn);
            quad(P(p[i], x0 + bev), P(p[j], x0 + bev), P(in[j], x0), P(in[i], x0), nn + V(-1, 0, 0));
            quad(P(p[i], x1 - bev), P(p[j], x1 - bev), P(in[j], x1), P(in[i], x1), nn + V(1, 0, 0));
            tri(P(c, x0), P(in[i], x0), P(in[j], x0), V(-1, 0, 0));
            tri(P(c, x1), P(in[i], x1), P(in[j], x1), V(1, 0, 0));
        }
    }
    static Xf along(vec3 a, vec3 b) { // y runs from a to b
        vec3 y = norm(b - a), x = norm(fabsf(y.y) < .9f ? cross(V(0, 1, 0), y) : cross(V(0, 0, 1), y));
        Xf t = { x, y, cross(x, y), a };
        return t;
    }
    // turned on a lathe round y: radius and height, point by point
    void lathe(const std::vector<P2>& p, int n, float from = 0, float to = 2 * PI) {
        for (size_t i = 0; i + 1 < p.size(); i++) {
            float dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, l = sqrtf(dx * dx + dy * dy);
            if (l < 1e-6f) continue;
            float nr = dy / l, ny = -dx / l;
            for (int k = 0; k < n; k++) {
                float a = from + (to - from) * k / n, b = from + (to - from) * (k + 1) / n;
                vec3 da = V(cosf(a), 0, sinf(a)), db = V(cosf(b), 0, sinf(b)), Y = V(0, 1, 0);
                vec3 na = da * nr + Y * ny, nb = db * nr + Y * ny;
                smoothQuad(da * p[i].x + Y * p[i].y, na, db * p[i].x + Y * p[i].y, nb, db * p[i + 1].x + Y * p[i + 1].y, nb, da * p[i + 1].x + Y * p[i + 1].y, na);
            }
        }
    }
    void turned(vec3 a, vec3 b, const std::vector<P2>& p, int n) {
        Xf old = m;
        m = mul(m, along(a, b));
        lathe(p, n);
        m = old;
    }
    void cyl(vec3 a, vec3 b, float ra, float rb, int n = 12, float bev = .03f) {
        float l = len(b - a);
        bev = tmin(bev, l * .3f);
        float ba = tmin(bev, ra * .5f), bb = tmin(bev, rb * .5f);
        turned(a, b, { { 0, 0 }, { ra - ba, 0 }, { ra, ba }, { rb, l - bb }, { rb - bb, l }, { 0, l } }, n);
    }
    void pipe(vec3 a, vec3 b, float r, int n = 8) { cyl(a, b, r, r, n, 0); }
    void path(std::initializer_list<vec3> l, float r, int n = 8) { // a bent pipe with a ball in every bend
        const vec3* p = l.begin();
        for (size_t i = 0; i + 1 < l.size(); i++) {
            pipe(p[i], p[i + 1], r, n);
            if (i) ball(p[i], V(r, r, r), n, 4);
        }
    }
    void muzzle(vec3 a, vec3 b, float r, float hole, int n = 12) { // a barrel with a hole in its end
        float l = len(b - a);
        turned(a, b, { { 0, 0 }, { r, 0 }, { r, l - r * .3f }, { r * .85f, l }, { hole, l }, { hole, l - r * 2 }, { 0, l - r * 2 } }, n);
    }
    void ball(vec3 c, vec3 r, int n = 12, int rows = 8, float lo = -PI / 2, float hi = PI / 2) {
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < n; i++) {
                auto N = [&](int a, int b) {
                    float p = 2 * PI * a / n, q = lo + (hi - lo) * b / rows;
                    return V(cosf(p) * cosf(q), sinf(q), sinf(p) * cosf(q));
                };
                auto P = [&](vec3 d) { return c + V(d.x * r.x, d.y * r.y, d.z * r.z); };
                auto M = [&](vec3 d) { return norm(V(d.x / r.x, d.y / r.y, d.z / r.z)); };
                vec3 a = N(i, j), b = N(i + 1, j), d = N(i + 1, j + 1), e = N(i, j + 1);
                smoothQuad(P(a), M(a), P(b), M(b), P(d), M(d), P(e), M(e));
            }
    }
    void capsule(vec3 a, vec3 b, float ra, float rb, int n = 10) {
        cyl(a, b, ra, rb, n, 0);
        ball(a, V(ra, ra, ra), n, 6);
        ball(b, V(rb, rb, rb), n, 6);
    }
    void ring(vec3 c, vec3 axis, float R, float r, int n = 24, int k = 8) {
        Xf old = m;
        m = mul(m, along(c, c + axis));
        for (int i = 0; i < n; i++)
            for (int j = 0; j < k; j++) {
                auto D = [&](int a, int b) {
                    float p = 2 * PI * a / n, q = 2 * PI * b / k;
                    return V(cosf(p) * cosf(q), sinf(q), sinf(p) * cosf(q));
                };
                auto P = [&](int a, int b) { return V(cosf(2 * PI * a / n), 0, sinf(2 * PI * a / n)) * R + D(a, b) * r; };
                smoothQuad(P(i, j), D(i, j), P(i + 1, j), D(i + 1, j), P(i + 1, j + 1), D(i + 1, j + 1), P(i, j + 1), D(i, j + 1));
            }
        m = old;
    }
    void wheel(vec3 c, float R, float w, int n = 18) { // on its side: the axle runs along x
        const vec3 a = c - V(w * .5f, 0, 0), b = c + V(w * .5f, 0, 0);
        paint(V(.07f, .07f, .08f));
        turned(a, b, { { R * .62f, 0 }, { R * .9f, 0 }, { R, w * .18f }, { R, w * .82f }, { R * .9f, w }, { R * .62f, w } }, n);
        for (int i = 0; i < n; i++) { // tread
            float p = 2 * PI * i / n;
            Xf old = m, t = { V(1, 0, 0), V(0, cosf(p), sinf(p)), V(0, -sinf(p), cosf(p)), c };
            m = mul(m, t);
            box(V(i & 1 ? w * .22f : -w * .22f, R, 0), V(w * .44f, R * .1f, R * .16f), .01f);
            m = old;
        }
        paint(V(.42f, .43f, .45f), 40);
        turned(a + V(w * .12f, 0, 0), b - V(w * .12f, 0, 0), { { 0, w * .1f }, { R * .3f, w * .1f }, { R * .36f, 0 }, { R * .63f, 0 }, { R * .63f, w * .76f }, { R * .36f, w * .76f }, { R * .3f, w * .66f }, { 0, w * .66f } }, n);
    }
    // a tank's track: links round two end wheels. z0..z1 are the middles of the end wheels
    void track(float x, float w, float z0, float z1, float yb, float R) {
        const float run = z1 - z0, half = PI * R, all = 2 * (run + half);
        const int n = (int)(all / (R * .42f));
        paint(V(.09f, .09f, .10f));
        for (int i = 0; i < n; i++) {
            float s = all * i / n, z, y, a;
            if (s < run) z = z0 + s, y = yb + 2 * R, a = 0;
            else if (s < run + half) a = (s - run) / R, z = z1 + sinf(a) * R, y = yb + R + cosf(a) * R;
            else if (s < 2 * run + half) z = z1 - (s - run - half), y = yb, a = PI;
            else a = PI + (s - 2 * run - half) / R, z = z0 + sinf(a) * R, y = yb + R + cosf(a) * R;
            Xf old = m, t = { V(1, 0, 0), V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a)), V(x, y, z) };
            m = mul(m, t);
            box(V(0, 0, 0), V(w, R * .16f, all / n * .86f), .015f);
            box(V(0, R * .1f, 0), V(w * .8f, R * .1f, all / n * .3f), .01f);
            m = old;
        }
        paint(V(.16f, .16f, .17f));
        side({ { z0 - R * .8f, yb + R }, { z0 - R * .5f, yb + R * .28f }, { z1 + R * .5f, yb + R * .28f }, { z1 + R * .8f, yb + R }, { z1 + R * .5f, yb + R * 1.72f }, { z0 - R * .5f, yb + R * 1.72f } }, x - w * .3f, x + w * .3f, .03f);
        const int k = tmax(3, (int)(run / (R * 1.5f)) + 1);
        for (int i = 0; i < k; i++) {
            float z = z0 + run * i / (k - 1), q = i == 0 || i == k - 1 ? R * .82f : R * .66f;
            for (int sx = -1; sx <= 1; sx += 2) {
                paint(V(.36f, .37f, .39f), 40);
                cyl(V(x + sx * w * .22f, yb + (i == 0 || i == k - 1 ? R : R * .74f), z), V(x + sx * w * .46f, yb + (i == 0 || i == k - 1 ? R : R * .74f), z), q, q * .92f, 14, .03f);
                paint(V(.10f, .10f, .11f));
                cyl(V(x + sx * w * .44f, yb + (i == 0 || i == k - 1 ? R : R * .74f), z), V(x + sx * w * .50f, yb + (i == 0 || i == k - 1 ? R : R * .74f), z), q * .35f, q * .3f, 8, .02f);
            }
        }
    }
    static vec3 HAZE() { return V(.86f, .58f, .12f); }
    void hexaStrip(vec3 a, vec3 b, float w, float t) { // a flat strap from a to b
        vec3 d = norm(b - a), x = norm(cross(d, V(0, 0, 1))), z = cross(x, d), c[8];
        for (int i = 0; i < 8; i++) c[i] = (i & 2 ? b : a) + x * ((i & 1 ? .5f : -.5f) * w * (i & 2 ? .7f : 1)) + z * ((i & 4 ? .5f : -.5f) * t);
        hexa(c, t * .3f);
    }
    void bolts(vec3 a, vec3 b, int n, vec3 out, float r = .03f) {
        for (int i = 0; i < n; i++) {
            vec3 p = mix(a, b, n > 1 ? i / (n - 1.0f) : .5f);
            cyl(p, p + norm(out) * r * .8f, r, r * .7f, 6, 0);
        }
    }
    template <class F> void at(vec3 p, float yaw, F f, float pitch = 0) {
        Xf old = m;
        vec3 z = V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)), x = V(cosf(yaw), 0, -sinf(yaw));
        Xf t = { x, cross(z, x), z, p };
        m = mul(m, t);
        f();
        m = old;
    }
    template <class F> void both(F f) { // the same on the other side
        f(1.0f);
        f(-1.0f);
    }
};
