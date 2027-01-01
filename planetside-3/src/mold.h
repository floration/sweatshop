// mold.h - tools for building machines out of code: chamfered blocks, extruded outlines, turned parts, lofted bodies, tubes, tracks and wheels.
// y is up and +z is forward. White with team on becomes the owner's color. The material picks one of the textures made in skins.h.
#pragma once
#include "base.h"
#include <algorithm>
#include <initializer_list>

enum { MT_PLAIN, MT_ARMOR, MT_HULL, MT_CLOTH, MT_CAMO, MT_RUBBER, MT_STEEL, MT_CONCRETE, MT_SHEET, MT_TREAD, MT_HAZARD, MT_GUN, MT_BURLAP, MT_BARK, MT_ROCK, MT_TECH, MT_TEXTURES, MT_LARGE = 32, MT_CRAFT = 48, MT_GLASS = 80, MT_BAKED = 100, MT_GLOW = 127 };

struct Vtx {
    float p[3];
    int8_t n[4]; // w: material, one of the above
    u8 c[4];     // a: 0 takes the owner's color, 255 does not; 64 and 191 are the same on an edge, where paint wears off
    // MT_BAKED instead: c is two bones, how much the first one pulls, and the texture; u the place in it
    u16 u[2];
};
struct P2 {
    float x, y;
};
struct Ring { // one slice of a lofted body: where its middle is, how wide and deep, and how square (2 round, 5 nearly a box)
    float y, x, z, rx, rz, sq;
};
struct Forge {
    std::vector<Vtx> v;
    Xf m = xfIdent();
    vec3 col = { 1, 1, 1 };
    bool team = false, edge = false;
    int mat = 0;
    u16 zone = 0; // on guns: which part of the paint a skin changes, 1 the main color, 2 the second, 3 cloth

    Forge& paint(vec3 c, int mt = MT_PLAIN) {
        col = c, mat = mt, team = false, zone = 0;
        return *this;
    }
    Forge& own(int mt = MT_ARMOR, float shade = 1) {
        col = V(shade, shade, shade), mat = mt, team = true;
        return *this;
    }
    void put(vec3 p, vec3 n) {
        p = mul(m, p);
        n = norm(rot(m, n));
        auto q = [](float x) { return (u8)(clampf(x, 0, 1) * 255 + .5f); };
        Vtx t = { { p.x, p.y, p.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), (int8_t)mat }, { q(col.x), q(col.y), q(col.z), (u8)(team ? (edge ? 64 : 0) : (edge ? 191 : 255)) }, { zone, 0 } };
        v.push_back(t);
    }
    void tri(vec3 a, vec3 b, vec3 c, vec3 out) {
        vec3 n = cross(b - a, c - a);
        if (dot(n, n) < 1e-14f) return;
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
    // eight corners, numbered by bits x y z, with every edge cut off and shaded round
    void hexa(const vec3* c, float bev) {
        static const int F[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } };
        vec3 mid = V(0, 0, 0), in[6][8], fn[6];
        for (int i = 0; i < 8; i++) mid += c[i] * .125f;
        for (int f = 0; f < 6; f++) {
            for (int k = 0; k < 4; k++) {
                int i = F[f][k];
                vec3 a = c[F[f][(k + 1) & 3]] - c[i], b = c[F[f][(k + 3) & 3]] - c[i];
                float la = len(a), lb = len(b);
                in[f][i] = c[i] + norm(a) * tmin(bev, la * .45f) + norm(b) * tmin(bev, lb * .45f);
            }
            vec3 fc = (c[F[f][0]] + c[F[f][1]] + c[F[f][2]] + c[F[f][3]]) * .25f;
            fn[f] = cross(c[F[f][2]] - c[F[f][0]], c[F[f][3]] - c[F[f][1]]);
            fn[f] = norm(dot(fn[f], fc - mid) < 0 ? -fn[f] : fn[f]);
            quad(in[f][F[f][0]], in[f][F[f][1]], in[f][F[f][2]], in[f][F[f][3]], fc - mid);
        }
        if (bev <= 0) return;
        const bool was = edge;
        edge = true;
        static const int FX[3][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 } };
        for (int i = 0; i < 8; i++)
            for (int b = 0; b < 3; b++) {
                int j = i | 1 << b;
                if (j == i) continue;
                int o1 = (b + 1) % 3, o2 = (b + 2) % 3, f1 = FX[o1][i >> o1 & 1], f2 = FX[o2][i >> o2 & 1];
                smoothQuad(in[f1][i], fn[f1], in[f1][j], fn[f1], in[f2][j], fn[f2], in[f2][i], fn[f2]);
            }
        for (int i = 0; i < 8; i++) {
            int a = FX[0][i & 1], b = FX[1][i >> 1 & 1], d = FX[2][i >> 2 & 1];
            put(in[a][i], fn[a]), put(in[b][i], fn[b]), put(in[d][i], fn[d]);
        }
        edge = was;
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
    // a bent plate: the outline (x across, y up) at depth z, thick, its left and right edges swept back by `bow`
    void plate(vec3 c, float w, float h, float thick, float kTop, float bow, float bev = .008f) {
        const int N = 6;
        const float to = bow < 0 ? -1.0f : 1.0f, hw = w * .5f, z0 = thick * .5f;
        bev = tmin(bev, thick * .45f);
        // t runs from edge to edge, u from bottom to top; `in` pulls the face in from the rim
        auto at = [&](float t, float u, float in, float z) {
            const float half = hw * lerpf(1, kTop, u * .5f + .5f), x = t * (half - in);
            return c + V(x, u * (h * .5f - in), to * z - bow * (x / hw) * (x / hw));
        };
        auto face = [&](float t) { return norm(V(2 * bow * t / hw, 0, 1) * to); };
        auto side = [&](vec3 a, vec3 b, vec3 d, vec3 e, vec3 n0, vec3 n1) { // front to back in the order the winding needs
            if (dot(cross(b - a, d - a), n0 + n1) < 0) smoothQuad(a, n0, e, n1, d, n1, b, n0);
            else smoothQuad(a, n0, b, n0, d, n1, e, n1);
        };
        const bool was = edge;
        for (int i = 0; i < N; i++) {
            const float a = i * 2.0f / N - 1, b = (i + 1) * 2.0f / N - 1;
            const vec3 na = face(a), nb = face(b);
            edge = was;
            for (int f = 0; f < 2; f++) { // the front, and the hollow behind
                const float z = f ? -z0 : z0, in = f ? 0 : bev, k = f ? -1.0f : 1.0f;
                const vec3 p = at(a, -1, in, z), q = at(b, -1, in, z), r = at(b, 1, in, z), s = at(a, 1, in, z);
                if (dot(cross(q - p, r - p), na * k) < 0) smoothQuad(p, na * k, s, na * k, r, nb * k, q, nb * k);
                else smoothQuad(p, na * k, q, nb * k, r, nb * k, s, na * k);
            }
            for (int u = -1; u <= 1; u += 2) {
                const vec3 out = V(0, (float)u, 0);
                edge = true, side(at(a, (float)u, bev, z0), at(b, (float)u, bev, z0), at(b, (float)u, 0, z0 - bev), at(a, (float)u, 0, z0 - bev), na, out);
                edge = was, side(at(a, (float)u, 0, z0 - bev), at(b, (float)u, 0, z0 - bev), at(b, (float)u, 0, -z0), at(a, (float)u, 0, -z0), out, out);
            }
        }
        for (int t = -1; t <= 1; t += 2) {
            const vec3 out = V((float)t, 0, 0), n = face((float)t);
            edge = true, side(at((float)t, -1, bev, z0), at((float)t, 1, bev, z0), at((float)t, 1, 0, z0 - bev), at((float)t, -1, 0, z0 - bev), n, out);
            edge = was, side(at((float)t, -1, 0, z0 - bev), at((float)t, 1, 0, z0 - bev), at((float)t, 1, 0, -z0), at((float)t, -1, 0, -z0), out, out);
        }
        edge = was;
    }
    // an outline seen from the side (x is forward, y is up), given a width. It may be hollowed as long as its middle sees every corner
    void side(std::initializer_list<P2> o, float x0, float x1, float bev = .04f) { outline(std::vector<P2>(o), x0, x1, bev); }
    void outline(const std::vector<P2>& p, float x0, float x1, float bev) {
        const int n = (int)p.size();
        P2 c = { 0, 0 };
        for (P2 q : p) c.x += q.x / n, c.y += q.y / n;
        std::vector<P2> in(n);
        for (int i = 0; i < n; i++) {
            float dx = c.x - p[i].x, dy = c.y - p[i].y, l = tmax(1e-4f, sqrtf(dx * dx + dy * dy));
            in[i] = { p[i].x + dx / l * tmin(bev * 1.3f, l * .5f), p[i].y + dy / l * tmin(bev * 1.3f, l * .5f) };
        }
        if (x0 > x1) std::swap(x0, x1);
        bev = tmin(bev, (x1 - x0) * .45f);
        auto P = [](P2 q, float x) { return V(x, q.y, q.x); };
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            vec3 out = V(0, (p[i].y + p[j].y) * .5f - c.y, (p[i].x + p[j].x) * .5f - c.x);
            // which side of an edge is outside: away from the middle
            vec3 e = V(0, p[j].y - p[i].y, p[j].x - p[i].x), nn = norm(V(0, e.z, -e.y)), L = V(-1, 0, 0), R = V(1, 0, 0);
            if (dot(nn, out) < 0) nn = -nn;
            quad(P(p[i], x0 + bev), P(p[j], x0 + bev), P(p[j], x1 - bev), P(p[i], x1 - bev), nn);
            const bool was = edge;
            edge = true;
            smoothQuad(P(p[i], x0 + bev), nn, P(p[j], x0 + bev), nn, P(in[j], x0), L, P(in[i], x0), L);
            smoothQuad(P(p[i], x1 - bev), nn, P(p[j], x1 - bev), nn, P(in[j], x1), R, P(in[i], x1), R);
            edge = was;
            tri(P(c, x0), P(in[i], x0), P(in[j], x0), L);
            tri(P(c, x1), P(in[i], x1), P(in[j], x1), R);
        }
    }
    // a body through slices, from the lowest up, shaded smooth
    void loft(const std::vector<Ring>& r, int n, bool caps = true) {
        const int k = (int)r.size();
        auto P = [&](int i, int a) {
            const Ring& q = r[i];
            float t = 2 * PI * (a % n) / n, c = cosf(t), s = sinf(t), e = 2 / q.sq;
            return V(q.x + q.rx * (c < 0 ? -1 : 1) * powf(fabsf(c), e), q.y, q.z + q.rz * (s < 0 ? -1 : 1) * powf(fabsf(s), e));
        };
        auto N = [&](int i, int a) {
            vec3 u = P(tmin(k - 1, i + 1), a) - P(tmax(0, i - 1), a), w = P(i, a + 1) - P(i, a + n - 1), q = cross(u, w), o = P(i, a) - V(r[i].x, r[i].y, r[i].z);
            if (dot(q, q) < 1e-14f) q = o + V(0, i ? 1e-4f : -1e-4f, 0);
            return norm(dot(q, o) < 0 ? -q : q);
        };
        for (int i = 0; i + 1 < k; i++)
            for (int a = 0; a < n; a++) smoothQuad(P(i, a), N(i, a), P(i, a + 1), N(i, a + 1), P(i + 1, a + 1), N(i + 1, a + 1), P(i + 1, a), N(i + 1, a));
        if (caps)
            for (int e = 0; e < 2; e++) {
                const int i = e ? k - 1 : 0;
                for (int a = 0; a < n; a++) tri(V(r[i].x, r[i].y, r[i].z), P(i, a), P(i, a + 1), V(0, e ? 1.0f : -1.0f, 0));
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
    void wheel(vec3 c, float R, float w, int n = 20) { // on its side: the axle runs along x
        const vec3 a = c - V(w * .5f, 0, 0), b = c + V(w * .5f, 0, 0);
        paint(V(.055f, .055f, .06f), MT_RUBBER);
        turned(a, b, { { R * .60f, w * .06f }, { R * .66f, 0 }, { R * .88f, 0 }, { R * .97f, w * .14f }, { R * .98f, w * .86f }, { R * .88f, w }, { R * .66f, w }, { R * .60f, w * .94f } }, n);
        for (int i = 0; i < n; i++) // tread
            for (int s = -1; s <= 1; s += 2) {
                float p = 2 * PI * (i + (s > 0 ? .5f : 0)) / n;
                Xf old = m, t = { V(1, 0, 0), V(0, cosf(p), sinf(p)), V(0, -sinf(p), cosf(p)), c };
                m = mul(m, t);
                box(V(s * w * .25f, R * .985f, 0), V(w * .46f, R * .07f, R * .17f), .01f);
                m = old;
            }
        paint(V(.16f, .17f, .18f), MT_STEEL);
        turned(a, b, { { 0, w * .10f }, { R * .20f, w * .10f }, { R * .26f, w * .24f }, { R * .50f, w * .30f }, { R * .56f, w * .06f }, { R * .62f, w * .06f }, { R * .62f, w * .94f }, { R * .56f, w * .94f }, { R * .50f, w * .70f }, { R * .26f, w * .76f }, { R * .20f, w * .90f }, { 0, w * .90f } }, n);
        for (int i = 0; i < 6; i++)
            for (int s = -1; s <= 1; s += 2) {
                float p = 2 * PI * i / 6;
                vec3 o = c + V(s * w * .24f, cosf(p) * R * .36f, sinf(p) * R * .36f);
                cyl(o, o + V(s * w * .06f, 0, 0), R * .05f, R * .045f, 6, 0);
            }
    }
    // a tank's track: links round two end wheels. z0..z1 are the middles of the end wheels
    void track(float x, float w, float z0, float z1, float yb, float R) {
        const float run = z1 - z0, half = PI * R, all = 2 * (run + half);
        const int n = (int)(all / (R * .42f));
        paint(V(.075f, .072f, .07f), MT_STEEL);
        for (int i = 0; i < n; i++) {
            float s = all * i / n, z, y, a;
            if (s < run) z = z0 + s, y = yb + 2 * R, a = 0;
            else if (s < run + half) a = (s - run) / R, z = z1 + sinf(a) * R, y = yb + R + cosf(a) * R;
            else if (s < 2 * run + half) z = z1 - (s - run - half), y = yb, a = PI;
            else a = PI + (s - 2 * run - half) / R, z = z0 + sinf(a) * R, y = yb + R + cosf(a) * R;
            Xf old = m, t = { V(1, 0, 0), V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a)), V(x, y, z) };
            m = mul(m, t);
            box(V(0, 0, 0), V(w, R * .13f, all / n * .84f), .012f);
            paint(V(.05f, .05f, .05f), MT_RUBBER);
            for (int q = -1; q <= 1; q += 2) box(V(q * w * .24f, R * .09f, 0), V(w * .40f, R * .09f, all / n * .55f), .012f);
            paint(V(.075f, .072f, .07f), MT_STEEL);
            m = old;
        }
        const int k = tmax(3, (int)(run / (R * 1.5f)) + 1);
        for (int i = 0; i < k; i++) {
            float z = z0 + run * i / (k - 1), q = i == 0 || i == k - 1 ? R * .80f : R * .66f, y = yb + (i == 0 || i == k - 1 ? R : R * .74f);
            for (int sx = -1; sx <= 1; sx += 2) {
                paint(V(.05f, .05f, .05f), MT_RUBBER);
                turned(V(x + sx * w * .10f, y, z), V(x + sx * w * .44f, y, z), { { q * .8f, 0 }, { q, 0 }, { q, w * .34f }, { q * .8f, w * .34f } }, 18);
                own(MT_HULL, .8f);
                turned(V(x + sx * w * .12f, y, z), V(x + sx * w * .47f, y, z), { { 0, 0 }, { q * .82f, 0 }, { q * .82f, w * .30f }, { q * .45f, w * .24f }, { q * .34f, w * .34f }, { 0, w * .35f } }, 16);
                paint(V(.2f, .2f, .2f), MT_STEEL);
                for (int b = 0; b < 6; b++) cyl(V(x + sx * w * .36f, y + cosf(b * PI / 3) * q * .58f, z + sinf(b * PI / 3) * q * .58f), V(x + sx * w * .42f, y + cosf(b * PI / 3) * q * .58f, z + sinf(b * PI / 3) * q * .58f), q * .07f, q * .06f, 6, 0);
            }
        }
    }
    void hexaStrip(vec3 a, vec3 b, float w, float t) { // a flat strap from a to b
        vec3 d = norm(b - a), x = norm(cross(d, fabsf(d.z) > .95f ? V(1, 0, 0) : V(0, 0, 1))), z = cross(x, d), c[8];
        for (int i = 0; i < 8; i++) c[i] = (i & 2 ? b : a) + x * ((i & 1 ? .5f : -.5f) * w * (i & 2 ? .7f : 1)) + z * ((i & 4 ? .5f : -.5f) * t);
        hexa(c, t * .3f);
    }
    void beam(vec3 a, vec3 b, float w, float t, float bev = .01f) { // a straight square bar
        Xf old = m;
        m = mul(m, along(a, b));
        box(V(0, len(b - a) * .5f, 0), V(w, len(b - a), t), bev);
        m = old;
    }
    void bolts(vec3 a, vec3 b, int n, vec3 out, float r = .03f) {
        for (int i = 0; i < n; i++) {
            vec3 p = mix(a, b, n > 1 ? i / (n - 1.0f) : .5f);
            cyl(p, p + norm(out) * r * .8f, r, r * .7f, 6, 0);
        }
    }
    void rail(float y, float z0, float z1, float w = .021f) { // the toothed strip on a weapon that things are clamped to
        box(V(0, y - .006f, (z0 + z1) / 2), V(w * .72f, .008f, z1 - z0), .001f);
        const int n = (int)((z1 - z0) / .0105f);
        for (int i = 0; i < n; i++) box(V(0, y, z0 + (i + .5f) * (z1 - z0) / n), V(w, .0065f, .0058f), .0008f);
    }
    // letters sprayed through a stencil: 3 by 5 dots, thin plates on a wall. p is the lower left corner, x and y run along the wall
    void stencil(const char* t, vec3 p, vec3 x, vec3 y, float h) {
        static const char* const S = "0123456789ABCDEFGHKLNRSTVX-";
        static const u16 B[] = { 075557, 026227, 071747, 071717, 055711, 074717, 074757, 071122, 075757, 075717, 025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 055655, 044447, 075555, 065655, 034216, 072222, 055552, 055255, 000700 };
        const float d = h / 5;
        vec3 o = cross(x, y) * .006f;
        for (; *t; t++, p += x * (d * 4)) {
            const char* k = strchr(S, *t);
            if (!k || *t == ' ') continue;
            u32 b = B[k - S];
            for (int j = 0; j < 5; j++)
                for (int i = 0; i < 3; i++) {
                    if (!(b >> ((4 - j) * 3 + (2 - i)) & 1)) continue;
                    vec3 a = p + x * (d * i) + y * (d * (4 - j)) + o, X = x * (d * .96f), Y = y * (d * .96f);
                    quad(a, a + X, a + X + Y, a + Y, o);
                }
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
