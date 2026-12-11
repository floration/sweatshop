// meshes.h - every model is built from code at startup: boxes, lumpy spheres, frustums. Low poly on purpose.
#pragma once
#include "base.h"

enum MeshId { M_CUBE, M_BALL, M_BOMB, M_SKULL, M_EFFIGY, M_PILLAR, M_ROCK, M_SHARD, M_LINK, M_FLAME, M_SPIKE, M_COUNT };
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
    void sphere(vec3 c, vec3 r, int lat, int lon, float jit, bool smoothN) {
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
    void begin(int m) { range[m].first = (u32)v.size(); } void end(int m) { range[m].count = (u32)v.size() - range[m].first; }

    void build() {
        begin(M_CUBE); color(1, 1, 1); box(V(-1, -1, -1), V(1, 1, 1)); end(M_CUBE);
        begin(M_BALL); color(.16f, .15f, .15f); sphere(V(0, 0, 0), V(1, 1, 1), 7, 10, 0, true); color(.32f, .28f, .26f);
        for (int i = 0; i < 14; i++) { vec3 d = i < 6 ? V(i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f, i == 4 ? 1.f : i == 5 ? -1.f : 0.f) : norm(V((i & 1) ? 1.f : -1.f, (i & 2) ? 1.f : -1.f, (i & 4) ? 1.f : -1.f)); vec3 t = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : V(0, 1, 0))), b = cross(d, t); float w = .22f;
            vec3 base[3] = { d * .85f + t * w, d * .85f + (t * -.5f + b * .866f) * w, d * .85f + (t * -.5f - b * .866f) * w }; vec3 tip = d * 1.45f; ref = V(0, 0, 0); for (int k = 0; k < 3; k++) tri(base[k], base[(k + 1) % 3], tip); }
        end(M_BALL);
        begin(M_BOMB); color(.10f, .05f, .05f); sphere(V(0, 0, 0), V(1, 1, 1), 7, 10, 0, true); color(.9f, .25f, .05f, true); for (int i = 0; i < 4; i++) { float a = i * PI / 2; box(V(cosf(a) * .98f - .08f, -.5f, sinf(a) * .98f - .08f), V(cosf(a) * .98f + .08f, .5f, sinf(a) * .98f + .08f)); }
        color(.25f, .2f, .15f); frustum(V(0, 0, 0), .22f, .18f, .9f, 1.25f, 6); color(1, .8f, .3f, true); sphere(V(0, 1.38f, 0), V(.16f, .16f, .16f), 3, 4, 0, false); end(M_BOMB);
        begin(M_SKULL); color(.86f, .82f, .70f); sphere(V(0, .12f, .05f), V(.95f, .85f, 1.0f), 6, 9, .04f, true); box(V(-.55f, -.75f, -1.0f), V(.55f, -.25f, -.35f)); color(.08f, .02f, .02f);
        box(V(-.62f, .0f, -.98f), V(-.18f, .36f, -.70f)); box(V(.18f, .0f, -.98f), V(.62f, .36f, -.70f)); color(1, .15f, .05f, true); box(V(-.5f, .1f, -1.0f), V(-.3f, .26f, -.95f)); box(V(.3f, .1f, -1.0f), V(.5f, .26f, -.95f));
        color(.05f, .02f, .02f); box(V(-.1f, -.25f, -1.02f), V(.1f, -.05f, -.9f)); end(M_SKULL);
        begin(M_EFFIGY); color(.10f, .06f, .07f); frustum(V(0, 0, 0), .21f, .12f, -.42f, .10f, 7, .2f); color(.30f, .05f, .05f); frustum(V(0, 0, 0), .215f, .2f, -.42f, -.36f, 7, .2f, false);
        color(.12f, .07f, .08f); sphere(V(0, .22f, 0), V(.15f, .15f, .15f), 5, 7, .05f, false); frustum(V(0, .3f, .02f), .1f, 0, 0, .14f, 5, 0); color(.02f, .01f, .01f); box(V(-.09f, .14f, -.155f), V(.09f, .29f, -.11f));
        color(1.0f, .85f, .35f, true); box(V(-.07f, .2f, -.165f), V(-.025f, .235f, -.15f)); box(V(.025f, .2f, -.165f), V(.07f, .235f, -.15f));
        color(.12f, .07f, .08f); box(V(-.2f, -.1f, -.08f), V(-.13f, .06f, .08f)); box(V(.13f, -.1f, -.08f), V(.2f, .06f, .08f)); end(M_EFFIGY);
        begin(M_PILLAR); color(.30f, .28f, .30f); box(V(-1, -1, -1), V(1, -.9f, 1)); color(.36f, .33f, .34f); frustum(V(0, 0, 0), .8f, .74f, -.9f, .88f, 8, .2f, false); color(.30f, .28f, .30f); box(V(-1, .88f, -1), V(1, 1, 1)); end(M_PILLAR);
        begin(M_ROCK); color(.22f, .17f, .17f); seed = 77; sphere(V(0, 0, 0), V(1, .8f, 1), 5, 7, .22f, false); end(M_ROCK);
        begin(M_SHARD); color(.20f, .14f, .14f); { seed = 99; int S = 10; std::vector<vec3> ring[3]; float rr[3] = { 1.0f, .62f, .25f }, yy[3] = { 0, -.35f, -.75f }; for (int k = 0; k < 3; k++) for (int i = 0; i < S; i++) { float a = 2 * PI * i / S + k * .3f; u32 s = seed + i * 31 + k * 7; float j = 1 + (rnd01(s) - .5f) * .3f; ring[k].push_back(V(cosf(a) * rr[k] * j, yy[k] + (rnd01(s) - .5f) * .1f, sinf(a) * rr[k] * j)); }
            ref = V(0, -.4f, 0); for (int k = 0; k < 2; k++) for (int i = 0; i < S; i++) quad(ring[k][i], ring[k][(i + 1) % S], ring[k + 1][(i + 1) % S], ring[k + 1][i]); for (int i = 0; i < S; i++) tri(ring[2][i], ring[2][(i + 1) % S], V(.05f, -1, -.03f)); }
        end(M_SHARD);
        begin(M_LINK); color(.20f, .17f, .16f); box(V(-.35f, -1, -.12f), V(-.2f, 1, .12f)); box(V(.2f, -1, -.12f), V(.35f, 1, .12f)); box(V(-.35f, .82f, -.12f), V(.35f, 1, .12f)); box(V(-.35f, -1, -.12f), V(.35f, -.82f, .12f)); end(M_LINK);
        begin(M_FLAME); color(1, .55f, .12f, true); ref = V(0, 0, 0); { vec3 t = V(0, 1, 0), b = V(0, -.4f, 0); vec3 r[4] = { V(.35f, 0, 0), V(0, 0, .35f), V(-.35f, 0, 0), V(0, 0, -.35f) }; for (int i = 0; i < 4; i++) { tri(r[i], r[(i + 1) % 4], t); tri(r[i], r[(i + 1) % 4], b); } } end(M_FLAME);
        begin(M_SPIKE); color(.24f, .2f, .2f); frustum(V(0, 0, 0), .5f, 0, 0, 1, 5); end(M_SPIKE);
    }
};
