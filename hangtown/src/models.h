// models.h - every model, built from code at startup. Scenery is modelled right way up; the world hangs it upside down.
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

        // --- the wardens of the place. Dark hulls, lime lamps: nothing else in the world is that colour.
        const vec3 hull = V(.15f, .165f, .20f), trim = V(.30f, .315f, .36f), lime = V(.74f, 1, .20f);
        wardens();
        const vec3 rust = V(.62f, .26f, .22f), brass = V(.62f, .46f, .22f);
        begin(M_KEEPER);
        mat(hull.x, hull.y, hull.z);
        blob(V(0, 0, 0), .80f, 1, 11);
        mat(trim.x, trim.y, trim.z);
        ring(V(0, -.10f, 0), 1.35f, .16f, .20f, 16);
        mat(brass.x, brass.y, brass.z);
        for (int k = 0; k < 8; k++) {
            float a = 2 * PI * k / 8;
            vec3 o = V(cosf(a), 0, sinf(a)), s = V(-sinf(a), 0, cosf(a)) * .10f;
            vec3 t = o * 1.35f;
            tri(t - s + V(0, .1f, 0), t + s + V(0, .1f, 0), o * 1.7f + V(0, .95f, 0), o);
            tri(t - s - V(0, .1f, 0), t + s - V(0, .1f, 0), o * 1.55f - V(0, 1.25f, 0), o);
            tri(t + V(0, .1f, 0) - o * .12f, t + s + V(0, .1f, 0), o * 1.7f + V(0, .95f, 0), s);
        }
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4 + .4f;
            vec3 o = V(cosf(a), 0, sinf(a));
            cyl(o * .7f, o * 1.25f, .07f, .07f, 4);
        }
        glow = true;
        mat(lime.x, lime.y, lime.z);
        for (int k = 0; k < 8; k++) {
            float a = 2 * PI * (k + .5f) / 8;
            blob(V(cosf(a) * .72f, .05f, sinf(a) * .72f), .16f, 1.3f, k);
        }
        blob(V(0, -.72f, 0), .28f, .7f, 2);
        blob(V(0, .74f, 0), .22f, .7f, 3);
        glow = false;
        end(M_KEEPER);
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

        gear();

        // --- the ones that hide. Same dark hulls, but their lamps are not lime
        const vec3 violet = V(.80f, .45f, 1.0f), ice = V(.55f, .90f, 1.0f), ember = V(1.0f, .45f, .25f);
        begin(M_TWIN);
        mat(hull.x, hull.y, hull.z);
        blob(V(0, 0, 0), .62f, 1, 21);
        mat(trim.x, trim.y, trim.z);
        ring(V(0, -.06f, 0), .95f, .10f, .12f, 14);
        for (int k = 0; k < 6; k++) {
            float a = 2 * PI * k / 6;
            vec3 o = V(cosf(a), 0, sinf(a));
            cyl(o * .55f, o * 1.25f + V(0, (k & 1) ? .35f : -.35f, 0), .08f, .02f, 4);
        }
        mat(brass.x, brass.y, brass.z);
        ring(V(0, .45f, 0), .38f, .08f, .10f, 10);
        glow = true;
        mat(violet.x, violet.y, violet.z);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 + .5f;
            blob(V(cosf(a) * .50f, .20f, sinf(a) * .50f), .19f, 1, 22 + k);
        }
        blob(V(0, -.55f, 0), .22f, .8f, 25);
        for (int k = 0; k < 6; k++) {
            float a = 2 * PI * (k + .5f) / 6;
            blob(V(cosf(a) * .62f, 0, sinf(a) * .62f), .09f, 1, k);
        }
        glow = false;
        end(M_TWIN);
        begin(M_STORM);
        mat(hull.x, hull.y, hull.z);
        blob(V(0, 0, 0), .55f, 1, 31);
        for (int r2 = 0; r2 < 3; r2++) {
            float t = r2 * 1.05f;
            mat(r2 == 1 ? brass.x : trim.x, r2 == 1 ? brass.y : trim.y, r2 == 1 ? brass.z : trim.z);
            for (int k = 0; k < 16; k++) {
                float a = 2 * PI * k / 16, b = 2 * PI * (k + .7f) / 16, R2 = .82f + r2 * .12f;
                vec3 pa = V(cosf(a) * R2, sinf(a) * R2 * sinf(t), sinf(a) * R2 * cosf(t)),
                     pb = V(cosf(b) * R2, sinf(b) * R2 * sinf(t), sinf(b) * R2 * cosf(t));
                cyl(pa, pb, .05f, .05f, 4, false);
            }
        }
        glow = true;
        mat(ice.x, ice.y, ice.z);
        for (int k = 0; k < 8; k++) {
            float a = 2 * PI * k / 8;
            blob(V(cosf(a) * .82f, 0, sinf(a) * .82f), .07f, 1, k);
        }
        glow = false;
        end(M_STORM);
        begin(M_SWARM);
        mat(hull.x, hull.y, hull.z);
        for (int k = 0; k < 7; k++) {
            float a = 2 * PI * k / 7, y = (k & 1) ? .3f : -.25f;
            blob(V(cosf(a) * .45f, y, sinf(a) * .45f), .42f, 1.1f, 40 + k);
        }
        blob(V(0, 0, 0), .55f, 1, 47);
        mat(trim.x, trim.y, trim.z);
        for (int k = 0; k < 10; k++) {
            float a = 2 * PI * k / 10;
            vec3 o = norm(V(cosf(a), (k & 1) ? .6f : -.5f, sinf(a)));
            cyl(o * .6f, o * 1.15f, .06f, .015f, 4);
        }
        glow = true;
        mat(ember.x, ember.y, ember.z);
        for (int k = 0; k < 12; k++) {
            float a = 2 * PI * k / 12;
            vec3 o = norm(V(cosf(a), (k % 3) * .4f - .4f, sinf(a)));
            blob(o * .78f, .07f, 1, k);
        }
        glow = false;
        end(M_SWARM);
        begin(M_MAW);
        mat(hull.x, hull.y, hull.z);
        blob(V(0, 0, .05f), .82f, .9f, 51);
        mat(trim.x, trim.y, trim.z);
        ring(V(0, 0, 0), .86f, .1f, .08f, 18);
        mat(.86f, .82f, .74f);
        for (int k = 0; k < 14; k++) {
            float a = 2 * PI * k / 14, b = 2 * PI * (k + .5f) / 14, c2 = 2 * PI * (k + 1) / 14;
            vec3 pa = V(cosf(a) * .62f, sinf(a) * .62f, -.62f), pb = V(cosf(b) * .40f, sinf(b) * .40f, -.78f),
                 pc = V(cosf(c2) * .62f, sinf(c2) * .62f, -.62f);
            tri(pa, pb, pc, V(0, 0, -1));
            tri(pa, pc, pb, V(0, 0, 1));
        }
        mat(.05f, .04f, .06f);
        cyl(V(0, 0, -.60f), V(0, 0, -.40f), .55f, .30f, 14, true);
        glow = true;
        mat(violet.x, violet.y, violet.z);
        blob(V(0, 0, -.72f), .20f, 1, 52);
        for (int k = 0; k < 5; k++) {
            float a = 2 * PI * k / 5 + .3f;
            blob(V(cosf(a) * .55f, sinf(a) * .55f + .25f, -.45f), .06f, 1, k);
        }
        glow = false;
        end(M_MAW);

        // --- the campaign's bosses. Each is related to its small one, but built for its own trick.
        auto use = [&](vec3 c) { mat(c.x, c.y, c.z); };
        auto fin = [&](vec3 a, vec3 b, vec3 c, vec3 out, float t) {
            vec3 o = norm(out) * t;
            tri(a + o, b, c + o, out);
            tri(a - o, b, c - o, -out);
            quad(a + o, a - o, b, b, a - c);
            quad(c + o, c - o, b, b, c - a);
        };
        auto spoke = [&](float a) { return V(cosf(a), 0, sinf(a)); };

        begin(M_MOTHER); // a fat body, four rotors, and her young in sacs underneath
        use(hull);
        blob(V(0, .08f, -.12f), .52f, .85f, 61);
        blob(V(0, -.02f, .55f), .46f, .85f, 62);
        for (int k = 0; k < 4; k++) {
            float sx = k & 1 ? 1.0f : -1.0f, z = k & 2 ? .62f : -.38f;
            vec3 c = V(sx * 1.0f, .22f, z);
            use(trim);
            cyl(V(sx * .3f, .1f, z * .7f), c, .08f, .05f, 5);
            ring(c - V(0, .07f, 0), .38f, .06f, .14f, 10);
            mat(.4f, .42f, .46f);
            box(c.x - .33f, c.y - .01f, c.z - .03f, c.x + .33f, c.y + .02f, c.z + .03f);
            box(c.x - .03f, c.y - .01f, c.z - .33f, c.x + .03f, c.y + .02f, c.z + .33f);
        }
        use(brass);
        ring(V(0, -.36f, .12f), .44f, .06f, .07f, 12);
        for (int s = -1; s <= 1; s += 2) cyl(V(s * .16f, -.12f, -.5f), V(s * .16f, -.16f, -.95f), .06f, .045f, 6);
        glow = true;
        use(lime);
        cyl(V(0, .14f, -.58f), V(0, .14f, -.68f), .20f, .15f, 9);
        for (int s = -1; s <= 1; s += 2) blob(V(s * .30f, .30f, -.44f), .09f, 1, 3);
        for (int k = 0; k < 5; k++) {
            vec3 o = spoke(2 * PI * k / 5);
            blob(V(o.x * .28f, -.46f, .12f + o.z * .28f), .15f, 1.25f, k);
        }
        glow = false;
        end(M_MOTHER);

        begin(M_HORNET); // a spear with wings
        use(hull);
        cyl(V(0, 0, -.62f), V(0, 0, -.30f), .16f, .30f, 8);
        cyl(V(0, 0, -.30f), V(0, 0, .15f), .30f, .26f, 8);
        for (int k = 0; k < 4; k++) {
            use(k & 1 ? rust : hull);
            float r0 = .27f - k * .05f;
            cyl(V(0, 0, .15f + k * .2f), V(0, 0, .35f + k * .2f), r0, r0 - .05f, 8);
        }
        mat(.72f, .74f, .76f);
        cyl(V(0, 0, -1.25f), V(0, 0, -.60f), .008f, .10f, 6);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 + PI / 2;
            vec3 o = V(cosf(a), sinf(a), 0), w = cross(o, V(0, 0, 1));
            use(rust);
            fin(o * .24f + V(0, 0, -.22f), o * .98f + V(0, 0, .62f), o * .20f + V(0, 0, .28f), w, .02f);
            use(trim);
            fin(o * .16f + V(0, 0, .45f), o * .50f + V(0, 0, 1.0f), o * .08f + V(0, 0, .80f), w, .015f);
        }
        glow = true;
        use(lime);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 - PI / 2;
            blob(V(cosf(a) * .22f, sinf(a) * .22f, -.46f), .10f, 1, k);
        }
        cyl(V(0, 0, .95f), V(0, 0, 1.02f), .07f, .05f, 6);
        glow = false;
        end(M_HORNET);

        begin(M_GARDENER); // a hopper full of mines, with thorny arms to plant them
        use(hull);
        cyl(V(0, 0, -.75f), V(0, 0, -.40f), .22f, .52f, 9);
        cyl(V(0, 0, -.40f), V(0, 0, .55f), .52f, .56f, 9);
        cyl(V(0, 0, .55f), V(0, 0, .85f), .56f, .30f, 9);
        use(brass);
        for (int k = 0; k < 3; k++)
            for (int j = 0; j < 9; j++) {
                float a = 2 * PI * j / 9, b = 2 * PI * (j + 1) / 9, z = -.30f + k * .38f;
                cyl(V(cosf(a) * .57f, sinf(a) * .57f, z), V(cosf(b) * .57f, sinf(b) * .57f, z), .035f, .035f, 4, false);
            }
        for (int k = 0; k < 5; k++) {
            float a = 2 * PI * k / 5 + PI / 2;
            vec3 o = V(cosf(a), sinf(a), 0), elbow = o * .98f + V(0, 0, -.05f), tip = o * .86f + V(0, 0, -.62f);
            use(trim);
            cyl(o * .5f, elbow, .07f, .05f, 5);
            cyl(elbow, tip, .05f, .035f, 5);
            use(rust);
            fin(elbow + V(0, 0, .12f), elbow + o * .30f, elbow - V(0, 0, .12f), cross(o, V(0, 0, 1)), .02f);
            mat(.20f, .21f, .25f);
            blob(tip - V(0, 0, .12f), .14f, 1, 9);
            glow = true;
            mat(1, .38f, .22f);
            blob(tip - V(0, 0, .26f), .05f, 1, k);
            glow = false;
        }
        glow = true;
        use(lime);
        cyl(V(0, 0, -.74f), V(0, 0, -.80f), .18f, .13f, 8);
        cyl(V(0, 0, .84f), V(0, 0, .90f), .22f, .16f, 8);
        glow = false;
        end(M_GARDENER);

        begin(M_FURNACE); // a boiler on three legs. the beam comes out of the door
        use(trim);
        for (int k = 0; k < 3; k++) {
            vec3 o = spoke(2 * PI * k / 3 + PI / 2);
            cyl(V(o.x * .3f, .65f, o.z * .3f), V(o.x * .85f, .30f, o.z * .85f), .10f, .08f, 5);
            cyl(V(o.x * .85f, .30f, o.z * .85f), V(o.x * .95f, -.10f, o.z * .95f), .08f, .04f, 5);
        }
        use(hull);
        cyl(V(0, .96f, -.55f), V(0, .96f, .55f), .55f, .55f, 11);
        cyl(V(0, .96f, .55f), V(0, .96f, .75f), .55f, .25f, 11);
        use(rust);
        for (int k = 0; k < 3; k++)
            for (int j = 0; j < 11; j++) {
                float a = 2 * PI * j / 11, b = 2 * PI * (j + 1) / 11, z = -.5f + k * .5f;
                cyl(V(cosf(a) * .56f, .96f + sinf(a) * .56f, z), V(cosf(b) * .56f, .96f + sinf(b) * .56f, z), .045f, .045f, 4,
                    false);
            }
        use(trim);
        for (int s = -1; s <= 1; s += 2) {
            cyl(V(s * .24f, 1.35f, .25f), V(s * .24f, 2.05f, .32f), .11f, .09f, 7);
            cyl(V(s * .24f, 2.0f, .31f), V(s * .24f, 2.1f, .33f), .13f, .13f, 7);
        }
        cyl(V(0, .96f, -.55f), V(0, .96f, -.85f), .34f, .24f, 10, false);
        glow = true;
        mat(1, .50f, .18f);
        cyl(V(0, .96f, -.56f), V(0, .96f, -.62f), .30f, .22f, 10);
        for (int k = 0; k < 6; k++) {
            float a = 2 * PI * k / 6 + .52f;
            blob(V(cosf(a) * .45f, .96f + sinf(a) * .45f, -.56f), .06f, 1, k);
        }
        for (int s = -1; s <= 1; s += 2) cyl(V(s * .24f, 2.08f, .33f), V(s * .24f, 2.12f, .33f), .08f, .08f, 7);
        glow = false;
        end(M_FURNACE);

        begin(M_KING); // two crossed wheels and a crown
        use(hull);
        cyl(V(0, -1.05f, 0), V(0, .10f, 0), .05f, .36f, 8);
        cyl(V(0, .10f, 0), V(0, .62f, 0), .36f, .26f, 8);
        use(brass);
        for (int w = 0; w < 2; w++)
            for (int k = 0; k < 16; k++) {
                float a = 2 * PI * k / 16, b = 2 * PI * (k + 1) / 16, R = w ? .82f : 1.05f;
                vec3 p = w ? V(0, sinf(a) * R, cosf(a) * R) : V(cosf(a) * R, sinf(a) * R, 0),
                     q = w ? V(0, sinf(b) * R, cosf(b) * R) : V(cosf(b) * R, sinf(b) * R, 0);
                cyl(p, q, w ? .05f : .075f, w ? .05f : .075f, 4, false);
            }
        ring(V(0, .58f, 0), .34f, .06f, .12f, 12);
        for (int k = 0; k < 7; k++) {
            vec3 o = spoke(2 * PI * k / 7);
            cyl(V(o.x * .31f, .66f, o.z * .31f), V(o.x * .42f, .98f, o.z * .42f), .055f, .01f, 4);
        }
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4 + .78f;
            cyl(V(0, .05f, 0), V(cosf(a) * 1.05f, sinf(a) * 1.05f, 0), .035f, .035f, 4, false);
        }
        glow = true;
        mat(.45f, .90f, 1.0f);
        blob(V(0, .22f, -.33f), .20f, 1, 4);
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4;
            blob(V(cosf(a) * 1.05f, sinf(a) * 1.05f, 0), .14f, 1, k);
        }
        glow = false;
        end(M_KING);

        begin(M_QUEEN); // plates that overlap like a pine cone, with the wasps' doors between them
        use(hull);
        blob(V(0, .1f, 0), .82f, 1.35f, 71);
        for (int row = 0; row < 3; row++)
            for (int k = 0; k < 7; k++) {
                float a = 2 * PI * (k + .5f * (row & 1)) / 7, y = .85f - row * .62f, R = row == 1 ? .82f : .66f;
                vec3 o = spoke(a), t = V(-o.z, 0, o.x) * .30f, top = V(o.x * R * .8f, y + .22f, o.z * R * .8f),
                     low = V(o.x * (R + .42f), y - .36f, o.z * (R + .42f));
                if ((k + row) & 1)
                    use(rust);
                else
                    use(trim);
                tri(top - t, top + t, low, o);
                tri(top - t, low, V(o.x * R * .7f, y - .28f, o.z * R * .7f) - t, -o);
                tri(top + t, low, V(o.x * R * .7f, y - .28f, o.z * R * .7f) + t, t);
            }
        use(brass);
        ring(V(0, 1.12f, 0), .40f, .07f, .10f, 10);
        for (int k = 0; k < 6; k++) {
            vec3 o = spoke(2 * PI * k / 6);
            cyl(V(o.x * .37f, 1.2f, o.z * .37f), V(o.x * .52f, 1.62f, o.z * .52f), .05f, .01f, 4);
        }
        glow = true;
        use(lime);
        for (int k = 0; k < 7; k++) {
            vec3 o = spoke(2 * PI * k / 7);
            blob(V(o.x * .84f, -.02f, o.z * .84f), .13f, 1.2f, k);
        }
        blob(V(0, -1.02f, 0), .24f, .8f, 2);
        glow = false;
        end(M_QUEEN);

        begin(M_TAILOR); // two pairs of shears round a bobbin
        use(brass);
        cyl(V(-.34f, 0, .1f), V(-.26f, 0, .1f), .36f, .36f, 12);
        cyl(V(.26f, 0, .1f), V(.34f, 0, .1f), .36f, .36f, 12);
        use(rust);
        cyl(V(-.26f, 0, .1f), V(.26f, 0, .1f), .27f, .27f, 12, false);
        use(hull);
        cyl(V(-.48f, 0, .1f), V(.48f, 0, .1f), .09f, .09f, 7);
        for (int p = 0; p < 2; p++)
            for (int s = -1; s <= 1; s += 2) { // one pair flat, one upright
                auto at = [&](float side, float thick, float z) { return p ? V(thick, side, z) : V(side, thick, z); };
                mat(.72f, .74f, .76f);
                vec3 a[8] = { at(s * .08f, -.035f, -.12f), at(s * .26f, -.035f, -.12f), at(s * .66f, -.03f, -.62f),
                              at(s * .50f, -.03f, -.56f),  at(s * .08f, .035f, -.12f),  at(s * .26f, .035f, -.12f),
                              at(s * .66f, .03f, -.62f),   at(s * .50f, .03f, -.56f) };
                hex(a);
                vec3 b[8] = { at(s * .50f, -.03f, -.56f),   at(s * .66f, -.03f, -.62f), at(s * .10f, -.006f, -1.45f),
                              at(s * .05f, -.006f, -1.38f), at(s * .50f, .03f, -.56f),  at(s * .66f, .03f, -.62f),
                              at(s * .10f, .006f, -1.45f),  at(s * .05f, .006f, -1.38f) };
                hex(b);
                use(trim);
                cyl(V(s * .3f, 0, .3f), V(s * .75f, .45f - p * .9f, .85f), .05f, .012f, 5);
            }
        glow = true;
        use(lime);
        blob(V(0, 0, -.22f), .16f, 1, 3);
        for (int s = -1; s <= 1; s += 2) blob(V(s * .48f, 0, .1f), .11f, 1, 5);
        glow = false;
        end(M_TAILOR);

        begin(M_EYE); // drawn on a boss that has opened up: white, tinted by whoever wears it. faces -z
        glow = true;
        mat(1, 1, 1);
        blob(V(0, 0, 0), 1, 1, 81);
        mat(.10f, .08f, .14f);
        cyl(V(0, 0, -.88f), V(0, 0, -1.06f), .42f, .30f, 9);
        mat(1, 1, 1);
        cyl(V(0, 0, -1.05f), V(0, 0, -1.10f), .13f, .10f, 7);
        glow = false;
        use(brass);
        for (int k = 0; k < 12; k++) {
            float a = 2 * PI * k / 12, b = 2 * PI * (k + 1) / 12;
            cyl(V(cosf(a) * .98f, sinf(a) * .98f, -.15f), V(cosf(b) * .98f, sinf(b) * .98f, -.15f), .13f, .13f, 5, false);
        }
        end(M_EYE);
        begin(M_LID); // the same eye, shut
        use(trim);
        blob(V(0, 0, 0), 1, 1, 81);
        use(brass);
        for (int k = 0; k < 12; k++) {
            float a = 2 * PI * k / 12, b = 2 * PI * (k + 1) / 12;
            cyl(V(cosf(a) * .98f, sinf(a) * .98f, -.15f), V(cosf(b) * .98f, sinf(b) * .98f, -.15f), .13f, .13f, 5, false);
        }
        glow = true;
        mat(.35f, .55f, .62f);
        box(-.62f, -.035f, -1.02f, .62f, .035f, -.70f);
        glow = false;
        end(M_LID);
    }
};
#include "models_world.h"
#include "models_enemy.h"
#include "models_gear.h"
// Built once, then used both to draw and to decide what a shot hits.
static const ModelBuilder& models() {
    static ModelBuilder b;
    static bool built = (b.build(), true);
    (void)built;
    return b;
}
