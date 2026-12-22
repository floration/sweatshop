// models.h - every model, built from code at startup. Scenery is modelled right way up; the world hangs it upside down.
#pragma once
#include "land.h"

struct Vtx {
    float p[3];
    int8_t n[4];
    u8 c[4];
}; // n.w = 127: glowing lens.  c.a: body heat, 255 = gun barrel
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

    void rock(int sd) { // unit radius at y=0 tapering to ~.17 at y=-1, lumpy
        r = 771 + sd * 91;
        const int N = 9, K = 10;
        vec3 p[N + 1][K];
        float w[K];
        for (int j = 0; j < K; j++) w[j] = rr(.90f, 1.06f);
        for (int i = 0; i <= N; i++) {
            float t = i / (float)N;
            for (int j = 0; j < K; j++) {
                float a = 2 * PI * (j + .35f * (i & 1)) / K, q = lerpf(1, .17f, t) * (i == 0 ? 1.0f : w[j] * rr(.90f, 1.10f));
                p[i][j] = V(cosf(a) * q, -t + (i && i < N ? rr(-.03f, .03f) : 0), sinf(a) * q);
            }
        }
        for (int i = 0; i < N; i++)
            for (int j = 0; j < K; j++) {
                int k = (j + 1) % K;
                vec3 o = p[i][j] + p[i + 1][k];
                o.y = 0;
                tri(p[i][j], p[i][k], p[i + 1][j], o);
                tri(p[i][k], p[i + 1][k], p[i + 1][j], o);
            }
        for (int j = 0; j < K; j++) {
            int k = (j + 1) % K;
            tri(V(0, .02f, 0), p[0][j], p[0][k], V(0, 1, 0));
            tri(V(0, -1.05f, 0), p[N][j], p[N][k], V(0, -1, 0));
        }
    }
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
        for (int i = 0; i < 2; i++) {
            begin(M_ROCK0 + i);
            mat(1, 1, 1);
            rock(i);
            end(M_ROCK0 + i);
        }
        for (int i = 0; i < 2; i++) {
            begin(M_TREE0 + i);
            mat(.36f, .27f, .21f);
            cyl(V(0, -.6f, 0), V(.1f, 2.6f, 0), .24f, .15f, 5, false);
            cyl(V(.1f, 2.4f, 0), V(.9f, 3.8f, .3f), .11f, .05f, 4, false);
            if (i)
                mat(.50f, .52f, .22f);
            else
                mat(.36f, .46f, .24f);
            blob(V(.1f, 4.0f, 0), 1.75f, .85f, i * 3);
            if (i)
                mat(.60f, .55f, .24f);
            else
                mat(.42f, .50f, .25f);
            blob(V(1.1f, 4.3f, .5f), 1.15f, .8f, i * 3 + 1);
            blob(V(-.9f, 3.5f, -.5f), 1.1f, .8f, i * 3 + 2);
            end(M_TREE0 + i);
        }
        begin(M_PINE);
        mat(.34f, .25f, .20f);
        cyl(V(0, -.6f, 0), V(0, 2, 0), .2f, .16f, 5, false);
        for (int i = 0; i < 4; i++) {
            float s = 1 - i * .2f;
            mat(.22f + i * .02f, .35f + i * .03f, .27f);
            cyl(V(0, 1.2f + i * 1.25f, 0), V(0, 3.3f + i * 1.25f, 0), 1.55f * s, .05f, 7, true);
        }
        end(M_PINE);
        begin(M_ROOF);
        mat(1, 1, 1);
        {
            vec3 a = V(-1, 0, -1), b = V(1, 0, -1), c = V(1, 0, 1), d = V(-1, 0, 1), e = V(0, -1, -1), f = V(0, -1, 1);
            quad(a, d, f, e, V(-1, -.6f, 0));
            quad(b, c, f, e, V(1, -.6f, 0));
            tri(a, b, e, V(0, 0, -1));
            tri(d, c, f, V(0, 0, 1));
            quad(a, b, c, d, V(0, 1, 0));
        }
        end(M_ROOF);
        begin(M_CAR);
        mat(1, 1, 1);
        box(-.9f, .35f, -2.1f, .9f, .95f, 2.1f);
        taper(V(0, .95f, .2f), .85f, 1.25f, V(0, 1.5f, .25f), .7f, .85f);
        mat(.25f, .3f, .34f);
        box(-.87f, 1.02f, -.75f, .87f, 1.35f, 1.2f);
        mat(.2f, .2f, .22f);
        for (int k = 0; k < 4; k++) {
            float sx = k & 1 ? 1.0f : -1.0f, z = k & 2 ? 1.35f : -1.35f;
            cyl(V(sx * .7f, .36f, z), V(sx * .95f, .36f, z), .36f, .36f, 7);
        }
        end(M_CAR);
        begin(M_LAMP);
        mat(.28f, .30f, .32f);
        cyl(V(0, -.4f, 0), V(0, 4.6f, 0), .09f, .06f, 5, false);
        box(-.05f, 4.5f, -1.2f, .05f, 4.62f, .05f);
        glow = true;
        mat(1, .82f, .50f);
        box(-.14f, 4.36f, -1.25f, .14f, 4.5f, -.75f);
        glow = false;
        end(M_LAMP);
        begin(M_STACK);
        mat(1, 1, 1);
        cyl(V(0, 0, 0), V(0, -1, 0), 1, .8f, 12, false);
        mat(.35f, .33f, .33f);
        for (int i = 0; i < 4; i++) {
            float y = -.2f - i * .24f, q = lerpf(1, .8f, -y) + .05f;
            cyl(V(0, y, 0), V(0, y - .025f, 0), q, q, 12, true);
        }
        mat(.16f, .14f, .14f);
        cyl(V(0, -.985f, 0), V(0, -1.002f, 0), .7f, .7f, 12, true);
        end(M_STACK);
        begin(M_FALL);
        mat(1, 1, 1);
        cyl(V(0, 0, 0), V(0, 1, 0), 2.3f, 1, 9, false);
        end(M_FALL);

        // --- the wardens of the place. Dark hulls, lime lamps: nothing else in the world is that colour.
        const vec3 hull = V(.115f, .125f, .15f), trim = V(.24f, .25f, .29f), lime = V(.74f, 1, .20f);
        begin(M_GNAT);
        mat(hull.x, hull.y, hull.z);
        taper(V(0, -.42f, 0), .16f, .22f, V(0, 0, 0), .42f, .48f);
        taper(V(0, 0, 0), .42f, .48f, V(0, .30f, .05f), .20f, .24f);
        mat(trim.x, trim.y, trim.z);
        for (int s = -1; s <= 1; s += 2) {
            box(s * .72f - .32f, -.03f, -.06f, s * .72f + .32f, .05f, .06f);
            ring(V(s * 1.05f, -.06f, 0), .42f, .07f, .14f, 8);
            mat(.4f, .42f, .46f);
            box(s * 1.05f - .36f, 0, -.03f, s * 1.05f + .36f, .03f, .03f);
            mat(trim.x, trim.y, trim.z);
        }
        cyl(V(0, -.25f, -.25f), V(0, -.28f, -.85f), .06f, .05f, 5);
        glow = true;
        mat(lime.x, lime.y, lime.z);
        cyl(V(0, .02f, -.46f), V(0, .02f, -.56f), .17f, .13f, 7);
        glow = false;
        end(M_GNAT);
        begin(M_WASP);
        mat(hull.x, hull.y, hull.z);
        cyl(V(0, 0, -.9f), V(0, 0, .1f), .03f, .27f, 6);
        cyl(V(0, 0, .1f), V(0, 0, .6f), .27f, .16f, 6);
        mat(.62f, .26f, .22f);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 + PI / 2;
            vec3 o = V(cosf(a), sinf(a), 0);
            tri(o * .2f + V(0, 0, 0), o * .85f + V(0, 0, .75f), o * .15f + V(0, 0, .55f), cross(o, V(0, 0, 1)));
        }
        glow = true;
        mat(lime.x, lime.y, lime.z);
        cyl(V(0, 0, .58f), V(0, 0, .70f), .15f, .10f, 6);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 - PI / 2;
            blob(V(cosf(a) * .16f, sinf(a) * .16f, -.35f), .055f, 1, k);
        }
        glow = false;
        end(M_WASP);
        begin(M_LANCER);
        mat(trim.x, trim.y, trim.z);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 + .5f;
            cyl(V(0, .75f, 0), V(cosf(a) * .7f, 0, sinf(a) * .7f), .08f, .05f, 4);
        }
        mat(hull.x, hull.y, hull.z);
        taper(V(0, .7f, 0), .28f, .34f, V(0, 1.25f, 0), .36f, .46f);
        mat(trim.x, trim.y, trim.z);
        box(-.10f, .92f, -1.75f, .10f, 1.10f, -.3f);
        box(-.16f, .86f, -.95f, .16f, 1.16f, -.75f);
        box(-.12f, 1.25f, .1f, .12f, 1.5f, .42f);
        glow = true;
        mat(lime.x, lime.y, lime.z);
        box(-.055f, .955f, -1.79f, .055f, 1.065f, -1.74f);
        cyl(V(0, 1.12f, -.44f), V(0, 1.12f, -.50f), .14f, .11f, 7);
        glow = false;
        end(M_LANCER);
        begin(M_BELL);
        mat(hull.x, hull.y, hull.z);
        cyl(V(0, 1.15f, 0), V(0, .55f, 0), .35f, .85f, 10);
        cyl(V(0, .55f, 0), V(0, -.55f, 0), .85f, 1.12f, 10, false);
        cyl(V(0, -.55f, 0), V(0, -.85f, 0), 1.12f, 1.35f, 10);
        mat(trim.x, trim.y, trim.z);
        ring(V(0, .40f, 0), 1.02f, .12f, .16f, 10);
        ring(V(0, 1.1f, 0), .42f, .12f, .4f, 8);
        for (int k = 0; k < 5; k++) {
            float a = 2 * PI * k / 5;
            vec3 o = V(cosf(a), 0, sinf(a));
            cyl(o * 1.15f + V(0, -.5f, 0), o * 1.75f + V(0, -.15f, 0), .13f, .07f, 5);
        }
        glow = true;
        mat(lime.x, lime.y, lime.z);
        blob(V(0, -.98f, 0), .42f, .8f, 1);
        for (int k = 0; k < 10; k++) {
            float a = 2 * PI * (k + .5f) / 10;
            vec3 o = V(cosf(a), 0, sinf(a));
            blob(o * 1.0f + V(0, -.12f, 0), .10f, 1.5f, k);
        }
        glow = false;
        end(M_BELL);

        const vec3 rust = V(.62f, .26f, .22f), brass = V(.62f, .46f, .22f);
        begin(M_SHEARS);
        mat(hull.x, hull.y, hull.z);
        taper(V(0, -.18f, .15f), .14f, .22f, V(0, .18f, .18f), .20f, .28f);
        mat(.72f, .74f, .76f);
        for (int s = -1; s <= 1; s += 2) {
            vec3 p[8] = { V(s * .05f, -.03f, -.05f), V(s * .20f, -.03f, -.05f), V(s * .52f, -.02f, -.55f),
                          V(s * .40f, -.02f, -.50f), V(s * .05f, .03f, -.05f),  V(s * .20f, .03f, -.05f),
                          V(s * .52f, .02f, -.55f),  V(s * .40f, .02f, -.50f) };
            hex(p);
            vec3 q[8] = { V(s * .40f, -.02f, -.50f),   V(s * .52f, -.02f, -.55f), V(s * .10f, -.005f, -1.25f),
                          V(s * .06f, -.005f, -1.20f), V(s * .40f, .02f, -.50f),  V(s * .52f, .02f, -.55f),
                          V(s * .10f, .005f, -1.25f),  V(s * .06f, .005f, -1.20f) };
            hex(q);
        }
        mat(rust.x, rust.y, rust.z);
        for (int s = -1; s <= 1; s += 2) tri(V(s * .12f, .05f, .2f), V(s * .75f, .35f, .62f), V(s * .12f, .05f, .5f), V(0, 1, 0));
        glow = true;
        mat(lime.x, lime.y, lime.z);
        blob(V(0, .14f, -.12f), .12f, .8f, 3);
        glow = false;
        end(M_SHEARS);
        begin(M_HIVE);
        mat(hull.x, hull.y, hull.z);
        blob(V(0, .2f, 0), 1.0f, 1.25f, 5);
        blob(V(.55f, -.45f, .2f), .62f, 1.1f, 6);
        blob(V(-.5f, -.4f, -.25f), .66f, 1.1f, 7);
        mat(trim.x, trim.y, trim.z);
        cyl(V(0, 1.2f, 0), V(0, 1.9f, 0), .10f, .04f, 5);
        for (int k = 0; k < 6; k++) {
            float a = 2 * PI * k / 6;
            vec3 o = V(cosf(a), .25f * ((k & 1) ? 1 : -1), sinf(a));
            cyl(o * .80f, o * 1.12f, .26f, .20f, 6);
            glow = true;
            mat(lime.x, lime.y, lime.z);
            cyl(o * 1.10f, o * 1.14f, .15f, .13f, 6);
            glow = false;
            mat(trim.x, trim.y, trim.z);
        }
        end(M_HIVE);
        begin(M_SHEPHERD);
        mat(hull.x, hull.y, hull.z);
        cyl(V(0, -.9f, 0), V(0, .35f, 0), .05f, .30f, 6);
        cyl(V(0, .35f, 0), V(0, .75f, 0), .30f, .12f, 6);
        mat(brass.x, brass.y, brass.z);
        for (int k = 0; k < 14; k++) {
            float a = 2 * PI * k / 14, b = 2 * PI * (k + 1) / 14;
            cyl(V(cosf(a) * .95f, sinf(a) * .95f + .2f, .12f), V(cosf(b) * .95f, sinf(b) * .95f + .2f, .12f), .06f, .06f, 4,
                false);
        }
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4 + .78f;
            cyl(V(0, .2f, .12f), V(cosf(a) * .95f, sinf(a) * .95f + .2f, .12f), .03f, .03f, 4, false);
        }
        glow = true;
        mat(.45f, .90f, 1.0f);
        blob(V(0, .2f, -.22f), .17f, 1, 4);
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4;
            blob(V(cosf(a) * .95f, sinf(a) * .95f + .2f, .12f), .10f, 1, k);
        }
        glow = false;
        end(M_SHEPHERD);
        begin(M_SOWER);
        mat(hull.x, hull.y, hull.z);
        cyl(V(0, 0, -.85f), V(0, 0, -.35f), .12f, .42f, 8);
        cyl(V(0, 0, -.35f), V(0, 0, .75f), .42f, .36f, 8);
        mat(rust.x, rust.y, rust.z);
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4 + .78f;
            vec3 o = V(cosf(a), sinf(a), 0);
            quad(o * .35f + V(0, 0, .35f), o * .95f + V(0, 0, .8f), o * .95f + V(0, 0, 1.05f), o * .3f + V(0, 0, .8f),
                 cross(o, V(0, 0, 1)));
        }
        mat(trim.x, trim.y, trim.z);
        for (int k = 0; k < 3; k++) box(-.16f, -.58f, -.2f + k * .32f, .16f, -.36f, .02f + k * .32f);
        glow = true;
        mat(lime.x, lime.y, lime.z);
        for (int k = 0; k < 3; k++) box(-.08f, -.62f, -.14f + k * .32f, .08f, -.57f, -.04f + k * .32f);
        cyl(V(0, 0, .74f), V(0, 0, .80f), .24f, .18f, 8);
        glow = false;
        end(M_SOWER);
        begin(M_MINE);
        mat(.20f, .21f, .25f);
        blob(V(0, 0, 0), .42f, 1, 9);
        mat(brass.x, brass.y, brass.z);
        static const vec3 SP[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        for (int k = 0; k < 6; k++) cyl(SP[k] * .36f, SP[k] * .68f, .07f, .04f, 4);
        glow = true;
        mat(1, .38f, .22f);
        for (int k = 0; k < 6; k++) blob(SP[k] * .70f, .06f, 1, k);
        glow = false;
        end(M_MINE);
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

        // --- what you carry
        begin(M_RIFLE);
        mat(.86f, .82f, .74f);
        box(-.026f, -.01f, -.34f, .026f, .062f, .10f);
        {
            vec3 p[8] = { V(-.020f, -.075f, .10f), V(.020f, -.075f, .10f), V(.020f, -.10f, .31f), V(-.020f, -.10f, .31f),
                          V(-.020f, .048f, .10f),  V(.020f, .048f, .10f),  V(.020f, .035f, .31f), V(-.020f, .035f, .31f) };
            hex(p);
        }
        mat(.90f, .45f, .22f);
        box(-.028f, .012f, -.30f, .028f, .026f, .06f);
        mat(.17f, .18f, .20f);
        taper(V(0, -.135f, .03f), .016f, .024f, V(0, 0, 0), .018f, .028f);
        box(-.022f, -.105f, .31f, .022f, .04f, .33f);
        cyl(V(0, .028f, -.34f), V(0, .028f, -.62f), .013f, .012f, 6);
        box(-.021f, .004f, -.50f, .021f, .052f, -.34f);
        cyl(V(0, .028f, -.58f), V(0, .028f, -.67f), .021f, .021f, 6);
        box(-.018f, .062f, -.22f, .018f, .074f, .06f);
        ring(V(0, .085f, -.02f), .03f, .006f, .004f, 6);
        box(-.022f, .074f, -.05f, -.016f, .118f, .01f);
        box(.016f, .074f, -.05f, .022f, .118f, .01f);
        box(-.022f, .112f, -.05f, .022f, .118f, .01f);
        box(-.003f, .074f, -.30f, .003f, .094f, -.29f);
        mat(.30f, .42f, .46f);
        {
            vec3 p[8] = { V(-.017f, -.19f, -.17f), V(.017f, -.19f, -.17f), V(.017f, -.18f, -.10f), V(-.017f, -.18f, -.10f),
                          V(-.017f, -.01f, -.14f), V(.017f, -.01f, -.14f), V(.017f, -.01f, -.07f), V(-.017f, -.01f, -.07f) };
            hex(p);
        }
        end(M_RIFLE);
        begin(M_SHIELD); // a curved plate, held by a bar behind it. faces -z
        {
            const int N = 6;
            for (int i = 0; i < N; i++) {
                float a0 = lerpf(-.62f, .62f, i / (float)N), a1 = lerpf(-.62f, .62f, (i + 1) / (float)N);
                vec3 p0 = V(sinf(a0) * .42f, 0, -cosf(a0) * .42f + .34f), p1 = V(sinf(a1) * .42f, 0, -cosf(a1) * .42f + .34f),
                     in = V(0, 0, .022f);
                float t0 = .30f - .10f * a0 * a0, t1 = .30f - .10f * a1 * a1, b0 = -.36f + .28f * a0 * a0,
                      b1 = -.36f + .28f * a1 * a1;
                bool rim = i == 0 || i == N - 1;
                if (rim)
                    mat(.90f, .56f, .24f);
                else
                    mat(.80f, .77f, .70f);
                vec3 h[8] = { p0 + V(0, b0, 0), p1 + V(0, b1, 0), p1 + V(0, b1, 0) + in, p0 + V(0, b0, 0) + in,
                              p0 + V(0, t0, 0), p1 + V(0, t1, 0), p1 + V(0, t1, 0) + in, p0 + V(0, t0, 0) + in };
                hex(h);
                mat(.90f, .56f, .24f);
                vec3 g[8] = { p0 + V(0, t0, -.008f),        p1 + V(0, t1, -.008f),         p1 + V(0, t1, .034f),
                              p0 + V(0, t0, .034f),         p0 + V(0, t0 + .022f, -.008f), p1 + V(0, t1 + .022f, -.008f),
                              p1 + V(0, t1 + .022f, .034f), p0 + V(0, t0 + .022f, .034f) };
                hex(g);
            }
            mat(.30f, .42f, .46f);
            box(-.16f, .02f, -.05f, .16f, .06f, -.03f);
            box(-.16f, -.14f, -.05f, .16f, -.10f, -.03f);
            mat(.17f, .18f, .20f);
            cyl(V(0, -.16f, .02f), V(0, .08f, .02f), .016f, .016f, 6);
            box(-.015f, .04f, -.04f, .015f, .07f, .03f);
            box(-.015f, -.16f, -.04f, .015f, -.13f, .03f);
            glow = true;
            mat(1, .72f, .30f);
            box(-.05f, .15f, -.058f, .05f, .165f, -.05f);
            glow = false;
        }
        end(M_SHIELD);
        begin(M_LAUNCHER);
        mat(.36f, .50f, .54f);
        cyl(V(0, .05f, -.52f), V(0, .05f, .34f), .072f, .072f, 10, false);
        mat(.80f, .77f, .70f);
        cyl(V(0, .05f, -.56f), V(0, .05f, -.46f), .086f, .080f, 10, false);
        cyl(V(0, .05f, .30f), V(0, .05f, .42f), .074f, .098f, 10, false);
        mat(.08f, .08f, .10f);
        cyl(V(0, .05f, -.50f), V(0, .05f, -.49f), .070f, .070f, 10);
        cyl(V(0, .05f, .36f), V(0, .05f, .37f), .070f, .070f, 10);
        mat(.90f, .45f, .22f);
        cyl(V(0, .05f, -.22f), V(0, .05f, -.17f), .077f, .077f, 10, false);
        cyl(V(0, .05f, .12f), V(0, .05f, .17f), .077f, .077f, 10, false);
        mat(.17f, .18f, .20f);
        taper(V(0, -.135f, .03f), .016f, .024f, V(0, -.01f, 0), .018f, .028f);
        box(-.018f, -.12f, -.26f, .018f, -.01f, -.22f);
        box(-.12f, .06f, -.20f, -.07f, .13f, -.04f);
        glow = true;
        mat(1, .50f, .25f);
        box(-.112f, .075f, -.041f, -.078f, .115f, -.036f);
        glow = false;
        end(M_LAUNCHER);
        begin(M_MISSILE);
        mat(.86f, .82f, .74f);
        cyl(V(0, 0, -.30f), V(0, 0, .32f), .10f, .10f, 8);
        mat(.90f, .45f, .22f);
        cyl(V(0, 0, -.52f), V(0, 0, -.30f), .01f, .10f, 8);
        mat(.30f, .42f, .46f);
        for (int k = 0; k < 4; k++) {
            float a = 2 * PI * k / 4;
            vec3 o = V(cosf(a), sinf(a), 0);
            tri(o * .09f + V(0, 0, .06f), o * .28f + V(0, 0, .40f), o * .09f + V(0, 0, .34f), cross(o, V(0, 0, 1)));
        }
        glow = true;
        mat(1, .80f, .45f);
        cyl(V(0, 0, .32f), V(0, 0, .36f), .08f, .05f, 6);
        glow = false;
        end(M_MISSILE);
        begin(M_REVOLVER); // faces -z like the rifle: barrel, cylinder, frame, grip
        mat(.80f, .77f, .70f);
        cyl(V(0, .030f, -.08f), V(0, .030f, -.40f), .016f, .016f, 8);
        box(-.012f, .046f, -.40f, .012f, .058f, -.08f);
        mat(.36f, .50f, .54f);
        cyl(V(0, .018f, -.10f), V(0, .018f, .02f), .040f, .040f, 7);
        mat(.17f, .18f, .20f);
        for (int k = 0; k < 6; k++) {
            float a = 2 * PI * k / 6;
            cyl(V(cosf(a) * .026f, .018f + sinf(a) * .026f, -.104f), V(cosf(a) * .026f, .018f + sinf(a) * .026f, -.098f), .008f,
                .008f, 5);
        }
        mat(.80f, .77f, .70f);
        box(-.020f, -.012f, .02f, .020f, .052f, .08f);
        box(-.004f, .058f, -.38f, .004f, .070f, -.36f);
        mat(.52f, .33f, .22f);
        {
            vec3 p[8] = { V(-.019f, -.01f, .04f), V(.019f, -.01f, .04f), V(.019f, -.012f, .09f), V(-.019f, -.012f, .09f),
                          V(-.022f, -.16f, .10f), V(.022f, -.16f, .10f), V(.022f, -.15f, .17f),  V(-.022f, -.15f, .17f) };
            hex(p);
        }
        mat(.90f, .56f, .24f);
        box(-.006f, .05f, .06f, .006f, .075f, .085f);
        cyl(V(0, -.035f, -.02f), V(0, -.035f, .04f), .012f, .012f, 5, false);
        end(M_REVOLVER);
        begin(M_SHOTGUN); // two barrels over a pump
        mat(.17f, .18f, .20f);
        cyl(V(-.016f, .040f, -.70f), V(-.016f, .040f, -.02f), .016f, .016f, 7);
        cyl(V(.016f, .040f, -.70f), V(.016f, .040f, -.02f), .016f, .016f, 7);
        mat(.90f, .45f, .22f);
        cyl(V(-.016f, .040f, -.72f), V(-.016f, .040f, -.69f), .019f, .019f, 7, false);
        cyl(V(.016f, .040f, -.72f), V(.016f, .040f, -.69f), .019f, .019f, 7, false);
        mat(.52f, .33f, .22f);
        box(-.030f, -.010f, -.48f, .030f, .030f, -.30f);
        mat(.80f, .77f, .70f);
        box(-.028f, -.02f, -.04f, .028f, .066f, .12f);
        mat(.52f, .33f, .22f);
        {
            vec3 p[8] = { V(-.024f, -.06f, .10f), V(.024f, -.06f, .10f), V(.024f, -.11f, .36f), V(-.024f, -.11f, .36f),
                          V(-.024f, .05f, .10f),  V(.024f, .05f, .10f),  V(.024f, .03f, .36f),  V(-.024f, .03f, .36f) };
            hex(p);
        }
        mat(.17f, .18f, .20f);
        taper(V(0, -.135f, .06f), .016f, .024f, V(0, -.02f, .04f), .018f, .028f);
        glow = true;
        mat(1, .50f, .25f);
        box(-.006f, .066f, .02f, .006f, .072f, .06f);
        glow = false;
        end(M_SHOTGUN);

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

        begin(M_ARM);
        mat(.52f, .33f, .22f);
        box(-.034f, -.035f, -.055f, .034f, .028f, .05f);
        box(-.040f, -.01f, -.075f, .030f, .03f, -.045f);
        mat(.40f, .58f, .62f);
        {
            vec3 p[8] = { V(-.040f, -.045f, .05f), V(.040f, -.045f, .05f), V(.062f, -.075f, .42f), V(-.062f, -.075f, .42f),
                          V(-.040f, .035f, .05f),  V(.040f, .035f, .05f),  V(.062f, .05f, .42f),   V(-.062f, .05f, .42f) };
            hex(p);
        }
        mat(.90f, .56f, .24f);
        box(-.047f, -.052f, .07f, .047f, .042f, .10f);
        end(M_ARM);
        begin(M_HOOK);
        mat(.80f, .76f, .68f);
        box(-.032f, .03f, -.02f, .032f, .075f, .20f);
        mat(.36f, .50f, .54f);
        cyl(V(-.04f, .055f, .13f), V(.04f, .055f, .13f), .042f, .042f, 8);
        mat(.90f, .56f, .24f);
        cyl(V(0, .07f, -.02f), V(0, .07f, -.10f), .030f, .022f, 6);
        mat(.75f, .75f, .72f);
        for (int k = 0; k < 3; k++) {
            float a = 2 * PI * k / 3 + .5f;
            vec3 o = V(cosf(a), sinf(a), 0);
            cyl(V(0, .07f, -.10f), V(0, .07f, -.13f) + o * .035f, .007f, .005f, 4);
            cyl(V(0, .07f, -.13f) + o * .035f, V(0, .07f, -.17f) + o * .018f, .006f, .002f, 4);
        }
        end(M_HOOK);
    }
};
// Built once, then used both to draw and to decide what a shot hits.
static const ModelBuilder& models() {
    static ModelBuilder b;
    static bool built = (b.build(), true);
    (void)built;
    return b;
}
