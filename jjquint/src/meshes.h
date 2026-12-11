// meshes.h - every model is built from code at startup: boxes, spheres, frustums, a torus. Chunky toy shapes.
#pragma once
#include "base.h"

enum MeshId { M_CUBE, M_DISC, M_CONE, M_BALL, M_BALLOON, M_STAR, M_BODY, M_FACE, M_GUN, M_RING, M_BELL, M_PIGEON, M_BOSS, M_EYE, M_TARGET, M_CROWN, M_CLOUD, M_HAND, M_VASE, M_PLATE, M_JAR, M_UFO, M_MOLE, M_COUNT };
struct Vtx { float p[3]; int8_t n[4]; u8 c[4]; };   // n.w = 127: glows by itself
struct MeshRange { u32 first, count; };

struct MeshBuilder {
    std::vector<Vtx> v; MeshRange range[M_COUNT]; u8 col[4] = { 255, 255, 255, 255 }; bool glow = false; vec3 ref = { 0, 0, 0 }; u32 seed = 1234;
    void color(float r, float g, float b, bool gl = false) { col[0] = (u8)(clampf(r, 0, 1) * 255); col[1] = (u8)(clampf(g, 0, 1) * 255); col[2] = (u8)(clampf(b, 0, 1) * 255); col[3] = 255; glow = gl; }
    void vert(vec3 p, vec3 n) { Vtx x; x.p[0] = p.x; x.p[1] = p.y; x.p[2] = p.z; n = norm(n); x.n[0] = (int8_t)(n.x * 127); x.n[1] = (int8_t)(n.y * 127); x.n[2] = (int8_t)(n.z * 127); x.n[3] = glow ? 127 : 0; memcpy(x.c, col, 4); v.push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c) { vec3 n = cross(b - a, c - a); if (dot(n, (a + b + c) * (1 / 3.0f) - ref) < 0) { n = -n; vec3 t = b; b = c; c = t; } vert(a, n); vert(b, n); vert(c, n); }
    void triS(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc) { vert(a, na); vert(b, nb); vert(c, nc); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d) { tri(a, b, c); tri(a, c, d); }
    void box(vec3 lo, vec3 hi) { vec3 o = ref; ref = (lo + hi) * .5f; vec3 p[8] = { V(lo.x,lo.y,lo.z),V(hi.x,lo.y,lo.z),V(hi.x,lo.y,hi.z),V(lo.x,lo.y,hi.z),V(lo.x,hi.y,lo.z),V(hi.x,hi.y,lo.z),V(hi.x,hi.y,hi.z),V(lo.x,hi.y,hi.z) };
        quad(p[0], p[1], p[2], p[3]); quad(p[4], p[5], p[6], p[7]); quad(p[0], p[1], p[5], p[4]); quad(p[2], p[3], p[7], p[6]); quad(p[1], p[2], p[6], p[5]); quad(p[3], p[0], p[4], p[7]); ref = o; }
    void sphere(vec3 c, vec3 r, int lat, int lon, float jit = 0, bool smoothN = true) {
        std::vector<vec3> P((lat + 1) * (lon + 1)); for (int i = 0; i <= lat; i++) for (int j = 0; j <= lon; j++) { float th = PI * i / lat, ph = 2 * PI * (j % lon) / lon; vec3 d = V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); float k = 1;
                if (jit > 0 && i > 0 && i < lat) { u32 s = seed + (u32)(i * 131 + (j % lon) * 7919); k = 1 + (rnd01(s) - .5f) * 2 * jit; } P[i * (lon + 1) + j] = c + hmul(d * k, r); }
        vec3 o = ref; ref = c;
        for (int i = 0; i < lat; i++) for (int j = 0; j < lon; j++) { vec3 a = P[i * (lon + 1) + j], b = P[i * (lon + 1) + j + 1], cc = P[(i + 1) * (lon + 1) + j + 1], d = P[(i + 1) * (lon + 1) + j];
            if (smoothN) { auto N = [&](vec3 q) { return norm(hmul(q - c, V(1 / (r.x * r.x), 1 / (r.y * r.y), 1 / (r.z * r.z)))); }; if (i > 0) triS(a, b, cc, N(a), N(b), N(cc)); if (i < lat - 1) triS(a, cc, d, N(a), N(cc), N(d)); }
            else { if (i > 0) tri(a, b, cc); if (i < lat - 1) tri(a, cc, d); } }
        ref = o;
    }
    void frustum(vec3 c, float r0, float r1, float y0, float y1, int sides, float twist = 0, bool caps = true) {
        vec3 o = ref; ref = c + V(0, (y0 + y1) * .5f, 0);
        for (int i = 0; i < sides; i++) { float a = 2 * PI * i / sides + twist, b = 2 * PI * (i + 1) / sides + twist; vec3 p0 = c + V(cosf(a) * r0, y0, sinf(a) * r0), p1 = c + V(cosf(b) * r0, y0, sinf(b) * r0), q0 = c + V(cosf(a) * r1, y1, sinf(a) * r1), q1 = c + V(cosf(b) * r1, y1, sinf(b) * r1);
            if (r1 > 1e-4f) quad(p0, p1, q1, q0); else tri(p0, p1, q0); if (caps) { tri(c + V(0, y0, 0), p0, p1); if (r1 > 1e-4f) tri(c + V(0, y1, 0), q0, q1); } }
        ref = o;
    }
    // a cylinder along z (for barrels, facing -z)
    void tubeZ(vec3 c, float r, float z0, float z1, int sides) { vec3 o = ref; ref = c + V(0, 0, (z0 + z1) * .5f);
        for (int i = 0; i < sides; i++) { float a = 2 * PI * i / sides, b = 2 * PI * (i + 1) / sides; vec3 p0 = c + V(cosf(a) * r, sinf(a) * r, z0), p1 = c + V(cosf(b) * r, sinf(b) * r, z0), q0 = c + V(cosf(a) * r, sinf(a) * r, z1), q1 = c + V(cosf(b) * r, sinf(b) * r, z1);
            quad(p0, p1, q1, q0); tri(c + V(0, 0, z0), p0, p1); tri(c + V(0, 0, z1), q0, q1); } ref = o; }
    void discZ(vec3 c, float r, int sides) { for (int i = 0; i < sides; i++) { float a = 2 * PI * i / sides, b = 2 * PI * (i + 1) / sides; vec3 p0 = c + V(cosf(a) * r, sinf(a) * r, 0), p1 = c + V(cosf(b) * r, sinf(b) * r, 0); vec3 o = ref; ref = c + V(0, 0, 1); tri(c, p0, p1); ref = o; } }
    void torus(float R, float r, int n, int m) { for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) {
            auto P = [&](int a, int b) { float u = 2 * PI * a / n, w = 2 * PI * b / m; return V(cosf(u) * (R + r * cosf(w)), r * sinf(w), sinf(u) * (R + r * cosf(w))); };
            auto Nn = [&](int a, int b) { float u = 2 * PI * a / n, w = 2 * PI * b / m; return V(cosf(u) * cosf(w), sinf(w), sinf(u) * cosf(w)); };
            vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1); triS(a, b, c, Nn(i, j), Nn(i + 1, j), Nn(i + 1, j + 1)); triS(a, c, d, Nn(i, j), Nn(i + 1, j + 1), Nn(i, j + 1)); } }
    void begin(int m) { range[m].first = (u32)v.size(); } void end(int m) { range[m].count = (u32)v.size() - range[m].first; }

    void build() {
        begin(M_CUBE); color(1, 1, 1); box(V(-1, -1, -1), V(1, 1, 1)); end(M_CUBE);
        begin(M_DISC); color(1, 1, 1); frustum(V(0, 0, 0), 1, 1, -1, 0, 48); end(M_DISC);
        begin(M_CONE); color(1, 1, 1); seed = 5; { int S = 16; for (int i = 0; i < S; i++) { float a = 2 * PI * i / S, b = 2 * PI * (i + 1) / S; u32 s1 = seed + i, s2 = seed + (i + 1) % S; float j1 = .85f + rnd01(s1) * .3f, j2 = .85f + rnd01(s2) * .3f; ref = V(0, -.5f, 0);
                vec3 p0 = V(cosf(a), 0, sinf(a)), p1 = V(cosf(b), 0, sinf(b)), m0 = V(cosf(a) * .7f * j1, -.45f, sinf(a) * .7f * j1), m1 = V(cosf(b) * .7f * j2, -.45f, sinf(b) * .7f * j2); quad(p0, p1, m1, m0); tri(m0, m1, V(0, -1, 0)); } } end(M_CONE);
        begin(M_BALL); color(1, 1, 1); sphere(V(0, 0, 0), V(1, 1, 1), 8, 12); end(M_BALL);
        begin(M_BALLOON); color(1, 1, 1); sphere(V(0, .1f, 0), V(.85f, 1, .85f), 8, 12); frustum(V(0, -.95f, 0), .16f, .05f, -.12f, .08f, 6); color(.95f, .95f, .95f); box(V(-.015f, -2.2f, -.015f), V(.015f, -1.05f, .015f)); end(M_BALLOON);
        begin(M_STAR); color(1, .85f, .15f, true); { vec3 c0 = V(0, 0, 0); for (int i = 0; i < 10; i++) { float a = 2 * PI * i / 10 + PI / 2, b = 2 * PI * (i + 1) / 10 + PI / 2; float ra = i & 1 ? .45f : 1, rb = i & 1 ? 1 : .45f; vec3 p = V(cosf(a) * ra, sinf(a) * ra, 0), q = V(cosf(b) * rb, sinf(b) * rb, 0);
                ref = V(0, 0, -1); tri(V(0, 0, .3f), p, q); ref = V(0, 0, 1); tri(V(0, 0, -.3f), p, q); (void)c0; } } end(M_STAR);
        // the little party guy: pear body, round head, stubby feet. Everything white so the player colour tints it.
        begin(M_BODY); color(1, 1, 1); frustum(V(0, 0, 0), .42f, .32f, .25f, 1.05f, 10); sphere(V(0, 1.05f, 0), V(.32f, .14f, .32f), 4, 10); sphere(V(0, 1.42f, 0), V(.36f, .36f, .36f), 7, 12);
        color(.85f, .85f, .85f); box(V(-.3f, 0, -.22f), V(-.06f, .25f, .14f)); box(V(.06f, 0, -.22f), V(.3f, .25f, .14f)); end(M_BODY);
        begin(M_FACE); color(1, 1, 1); box(V(-.2f, 1.42f, -.36f), V(-.06f, 1.62f, -.3f)); box(V(.06f, 1.42f, -.36f), V(.2f, 1.62f, -.3f)); color(.05f, .05f, .1f); box(V(-.17f, 1.45f, -.37f), V(-.09f, 1.56f, -.35f)); box(V(.09f, 1.45f, -.37f), V(.17f, 1.56f, -.35f));
        color(.9f, .2f, .3f); box(V(-.12f, 1.27f, -.36f), V(.12f, 1.33f, -.31f)); end(M_FACE);
        // pop blaster: chunky toy, orange tip, faces -z
        begin(M_GUN); color(.95f, .95f, .98f); box(V(-.05f, -.06f, -.25f), V(.05f, .06f, .12f)); color(.2f, .75f, 1); tubeZ(V(0, .0f, 0), .035f, -.42f, -.2f, 8); color(1, .45f, .1f, true); tubeZ(V(0, 0, 0), .045f, -.46f, -.42f, 8);
        color(.25f, .25f, .3f); box(V(-.035f, -.2f, .0f), V(.035f, -.05f, .09f)); color(1, .8f, .2f); box(V(-.055f, .06f, -.15f), V(.055f, .09f, .05f)); end(M_GUN);
        begin(M_HAND); color(1, .85f, .7f); sphere(V(0, 0, 0), V(.07f, .07f, .08f), 4, 6); end(M_HAND);
        begin(M_RING); color(1, 1, 1); torus(1, .08f, 32, 6); end(M_RING);
        begin(M_BELL); color(1, .82f, .2f); frustum(V(0, 0, 0), .55f, .25f, -.5f, .35f, 10); sphere(V(0, .35f, 0), V(.25f, .2f, .25f), 4, 10); color(.6f, .4f, .1f); sphere(V(0, -.55f, 0), V(.13f, .13f, .13f), 4, 6); color(.95f, .95f, .95f); torus(.12f, .03f, 8, 4); end(M_BELL);
        begin(M_PIGEON); color(1, .45f, .15f); frustum(V(0, 0, 0), .5f, .3f, -.08f, .08f, 14); color(1, .9f, .3f); frustum(V(0, 0, 0), .3f, .15f, .08f, .12f, 14); end(M_PIGEON);
        // boss: a huge grinning head with horns
        begin(M_BOSS); color(.6f, .25f, .85f); sphere(V(0, 0, 0), V(1, .9f, 1), 10, 16); color(1, .9f, .3f); frustum(V(-.6f, .6f, 0), .2f, 0, 0, .7f, 6); frustum(V(.6f, .6f, 0), .2f, 0, 0, .7f, 6);
        color(1, 1, 1); sphere(V(-.35f, .2f, -.78f), V(.22f, .26f, .15f), 5, 8); sphere(V(.35f, .2f, -.78f), V(.22f, .26f, .15f), 5, 8); color(1, .1f, .1f, true); sphere(V(-.35f, .18f, -.92f), V(.08f, .1f, .04f), 3, 6); sphere(V(.35f, .18f, -.92f), V(.08f, .1f, .04f), 3, 6);
        color(.15f, .02f, .1f); box(V(-.45f, -.42f, -.9f), V(.45f, -.22f, -.7f)); color(1, 1, 1); for (int i = 0; i < 5; i++) box(V(-.42f + i * .18f, -.3f, -.92f), V(-.3f + i * .18f, -.22f, -.88f)); end(M_BOSS);
        begin(M_EYE); color(1, 1, 1); sphere(V(0, 0, 0), V(1, 1, 1), 10, 14); color(.1f, .5f, 1); sphere(V(0, 0, -.82f), V(.5f, .5f, .22f), 5, 10); color(.02f, .02f, .05f); sphere(V(0, 0, -.98f), V(.24f, .24f, .06f), 4, 8); end(M_EYE);
        begin(M_TARGET); { float R[5] = { 1, .8f, .6f, .4f, .2f }; for (int i = 0; i < 5; i++) { if (i & 1) color(1, 1, 1); else color(1, .15f, .2f); discZ(V(0, 0, -.02f * i - .02f), R[i], 24); } color(.95f, .95f, .95f); tubeZ(V(0, 0, 0), 1, 0, .08f, 24); color(.5f, .3f, .15f); box(V(-.06f, -2.6f, .02f), V(.06f, -.9f, .14f)); } end(M_TARGET);
        begin(M_CROWN); color(1, .8f, .15f, true); frustum(V(0, 0, 0), .3f, .3f, 0, .14f, 10, 0, false); for (int i = 0; i < 5; i++) { float a = 2 * PI * i / 5; vec3 b = V(cosf(a) * .3f, .14f, sinf(a) * .3f); ref = V(0, .1f, 0); tri(b + V(-sinf(a) * .12f, 0, cosf(a) * .12f), b + V(sinf(a) * .12f, 0, -cosf(a) * .12f), b + V(0, .2f, 0)); } end(M_CROWN);
        // shop wares, about 0.6 m tall, sitting on y = -0.27 (their centre is the target centre)
        begin(M_VASE); color(1, 1, 1); frustum(V(0, -.27f, 0), .12f, .26f, 0, .22f, 10, 0, true); frustum(V(0, -.27f, 0), .26f, .1f, .22f, .48f, 10, 0, false); frustum(V(0, -.27f, 0), .1f, .16f, .48f, .6f, 10, 0, true); color(1, .85f, .3f); frustum(V(0, -.27f, 0), .265f, .265f, .18f, .26f, 10, 0, false); end(M_VASE);
        begin(M_PLATE); color(1, 1, 1); { vec3 o = V(0, 0, 0); (void)o; } tubeZ(V(0, 0, 0), .34f, -.03f, .03f, 16); color(.3f, .5f, 1); discZ(V(0, 0, -.035f), .25f, 16); color(.6f, .45f, .3f); box(V(-.05f, -.34f, .03f), V(.05f, -.2f, .12f)); end(M_PLATE);
        begin(M_JAR); color(1, 1, 1); sphere(V(0, -.05f, 0), V(.27f, .25f, .27f), 6, 10); frustum(V(0, .15f, 0), .14f, .14f, 0, .1f, 10); color(.75f, .45f, .2f); frustum(V(0, .25f, 0), .17f, .17f, 0, .07f, 10); end(M_JAR);
        begin(M_UFO); color(.75f, .78f, .85f); frustum(V(0, 0, 0), .4f, 1.3f, -.25f, 0, 16); frustum(V(0, 0, 0), 1.3f, .5f, 0, .2f, 16); color(.4f, 1, .9f, true); sphere(V(0, .25f, 0), V(.5f, .4f, .5f), 6, 12);
            color(1, .9f, .2f, true); for (int i = 0; i < 8; i++) { float a = i * PI / 4; sphere(V(cosf(a) * 1.05f, .02f, sinf(a) * 1.05f), V(.09f, .09f, .09f), 3, 5); } end(M_UFO);
        begin(M_MOLE); color(.5f, .32f, .2f); sphere(V(0, 0, 0), V(.48f, .6f, .48f), 7, 10); color(1, .6f, .7f); sphere(V(0, .05f, -.47f), V(.12f, .09f, .1f), 3, 6); color(1, 1, 1); box(V(-.2f, .2f, -.44f), V(-.06f, .36f, -.36f)); box(V(.06f, .2f, -.44f), V(.2f, .36f, -.36f));
            color(.05f, .05f, .05f); box(V(-.16f, .23f, -.46f), V(-.1f, .32f, -.43f)); box(V(.1f, .23f, -.46f), V(.16f, .32f, -.43f)); color(1, 1, .9f); box(V(-.08f, -.12f, -.44f), V(.08f, -.02f, -.4f)); end(M_MOLE);
        begin(M_CLOUD); color(1, 1, 1); for (int i = 0; i < 5; i++) { u32 s = 900 + i * 17; float x = (rnd01(s) - .5f) * 2.4f, z = (rnd01(s) - .5f) * 1.4f, r = .6f + rnd01(s) * .5f; sphere(V(x, r * .3f, z), V(r, r * .8f, r), 5, 8); } end(M_CLOUD);
    }
};
