// models.h - from hangtown at commit 73d143fd, without its enemies and guns. Scenery is modelled right way up; the world hangs it upside down.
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
        vec3 q[3] = { a, b, c };
        for (int i = 0; i < 3; i++) {
            Vtx t;
            t.p[0] = q[i].x;
            t.p[1] = q[i].y;
            t.p[2] = q[i].z;
            t.n[0] = (int8_t)(n.x * 127);
            t.n[1] = (int8_t)(n.y * 127);
            t.n[2] = (int8_t)(n.z * 127);
            t.n[3] = glow ? 127 : 0;
            t.c[0] = (u8)(clampf(col.x, 0, 1) * 255);
            t.c[1] = (u8)(clampf(col.y, 0, 1) * 255);
            t.c[2] = (u8)(clampf(col.z, 0, 1) * 255);
            t.c[3] = (u8)(clampf(heat, 0, 1) * 255);
            v.push_back(t);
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
    void begin(int m) {
        range[m].first = (u32)v.size();
        glow = false;
        heat = 0;
    }
    void end(int m) {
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
        for (int i = 0; i < m; i++)
            cyl(p[i], p[i + 1], lerpf(r0, r1, i / (float)m), lerpf(r0, r1, (i + 1) / (float)m), n, i == m - 1);
    }
    void hoop(vec3 c, vec3 axis, float R, float t, int n, int sides = 4, float from = 0,
              float part = 1) { // a round bar bent into a ring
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
    void wardens();
    void gear();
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

        begin(M_GATE);
        mat(.90f, .84f, .72f);
        for (int k = 0; k < 20; k++) {
            float a = 2 * PI * k / 20, b = 2 * PI * (k + .82f) / 20;
            vec3 p = V(cosf(a), sinf(a), 0), q = V(cosf(b), sinf(b), 0);
            vec3 h[8] = { p * .92f + V(0, 0, -.06f), q * .92f + V(0, 0, -.06f),  q * .92f + V(0, 0, .06f),
                          p * .92f + V(0, 0, .06f),  p * 1.05f + V(0, 0, -.06f), q * 1.05f + V(0, 0, -.06f),
                          q * 1.05f + V(0, 0, .06f), p * 1.05f + V(0, 0, .06f) };
            hex(h);
        }
        glow = true;
        mat(1, .72f, .30f);
        for (int k = 0; k < 20; k++) {
            float a = 2 * PI * k / 20, b = 2 * PI * (k + .82f) / 20;
            vec3 p = V(cosf(a), sinf(a), 0), q = V(cosf(b), sinf(b), 0);
            quad(p * .915f + V(0, 0, -.03f), q * .915f + V(0, 0, -.03f), q * .915f + V(0, 0, .03f), p * .915f + V(0, 0, .03f),
                 -p);
        }
        glow = false;
        end(M_GATE);
    }
};
#include "models_world.h"
// Built once, then used both to draw and to decide what a shot hits.
static const ModelBuilder& models() {
    static ModelBuilder b;
    static bool built = (b.build(), true);
    (void)built;
    return b;
}
