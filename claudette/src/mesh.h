// mesh.h - turns a Hole into triangles: tiles, rails, skirts, the cup, the windmill, the big cat, decorations and
// the scenery around the course, plus the moving parts and the ball every frame. Materials are picked in world.frag.
#pragma once
#include "physics.h"
#include "custom_holes.h"
#include "render.h"

enum Mat { M_PLAIN = 0, M_TURF = 1, M_WATER = 2, M_SAND = 3, M_ICE = 4, M_LIGHT = 5, M_WOOD = 6, M_BRICK = 7, M_HEDGE = 8, M_CUP = 9, M_MAT = 10, M_LAWN = 11, M_GLOSS = 12, M_BALL = 13,
           M_STONE = 14, M_SEA = 15, M_PLAZA = 16, M_NEON = 17, M_FLAT = 18, M_METAL = 19, M_FELT = 20 };

struct Theme {
    vec3 turf, tee, sand, ice, water, rail, railTop, skirt, block, ground, pad;
    int turfM, railM, skirtM, blockM, groundM;
    vec3 fog, skyTop, sun, sunCol, bounce; float amb, fogD, night, clouds, shadowK;
};
static Theme themeFor(int th, int hole) {
    Theme t;
    if (th == TH_GARDEN) {
        t.turf = V(.34f, .66f, .26f); t.tee = V(.16f, .40f, .22f); t.sand = V(.96f, .86f, .60f); t.ice = V(.78f, .92f, 1); t.water = V(.20f, .50f, .78f);
        t.rail = V(.96f, .95f, .90f); t.railTop = V(.88f, .30f, .32f); t.skirt = V(.74f, .44f, .32f); t.block = V(.24f, .52f, .22f); t.ground = V(.44f, .70f, .30f); t.pad = V(1, .56f, .16f);
        t.turfM = M_TURF; t.railM = M_WOOD; t.skirtM = M_BRICK; t.blockM = M_HEDGE; t.groundM = M_LAWN;
        t.fog = V(.80f, .89f, 1.0f); t.skyTop = V(.30f, .56f, .95f); t.sun = norm(V(.45f, .8f, .38f)); t.sunCol = V(1.05f, 1.0f, .9f); t.bounce = V(.34f, .44f, .28f); t.amb = .62f; t.fogD = 95; t.night = 0; t.clouds = 1; t.shadowK = .72f;
    } else if (th == TH_SEASIDE) {
        t.turf = V(.26f, .70f, .52f); t.tee = V(.10f, .36f, .40f); t.sand = V(.97f, .86f, .62f); t.ice = V(.78f, .92f, 1); t.water = V(.12f, .55f, .70f);
        t.rail = V(.72f, .52f, .34f); t.railTop = V(.95f, .94f, .90f); t.skirt = V(.56f, .40f, .26f); t.block = V(.92f, .78f, .52f); t.ground = V(.10f, .46f, .62f); t.pad = V(1, .45f, .30f);
        t.turfM = M_TURF; t.railM = M_WOOD; t.skirtM = M_WOOD; t.blockM = M_BRICK; t.groundM = M_SEA;
        t.fog = V(1.0f, .84f, .68f); t.skyTop = V(.28f, .50f, .86f); t.sun = norm(V(-.62f, .42f, .40f)); t.sunCol = V(1.15f, .9f, .66f); t.bounce = V(.38f, .44f, .46f); t.amb = .58f; t.fogD = 120; t.night = 0; t.clouds = .6f; t.shadowK = .75f;
    } else {
        static const vec3 NEON[3] = { { 1.0f, .25f, .68f }, { .25f, .9f, 1.0f }, { .65f, 1.0f, .25f } };
        t.turf = V(.20f, .24f, .62f); t.tee = V(.55f, .16f, .45f); t.sand = V(.62f, .52f, .42f); t.ice = V(.62f, .88f, 1.0f); t.water = V(.10f, .30f, .55f);
        t.rail = V(.09f, .08f, .13f); t.railTop = NEON[hole % 3]; t.skirt = V(.10f, .09f, .15f); t.block = V(.13f, .11f, .22f); t.ground = V(.16f, .16f, .21f); t.pad = V(1, .5f, .1f);
        t.turfM = M_FELT; t.railM = M_METAL; t.skirtM = M_METAL; t.blockM = M_STONE; t.groundM = M_PLAZA;
        t.fog = V(.09f, .06f, .17f); t.skyTop = V(.01f, .02f, .07f); t.sun = norm(V(.35f, .62f, -.55f)); t.sunCol = V(.42f, .48f, .74f); t.bounce = V(.16f, .10f, .26f); t.amb = .55f; t.fogD = 75; t.night = 1; t.clouds = 0; t.shadowK = .65f;
    }
    return t;
}

struct MB {
    std::vector<Vtx>* o;
    static u8 cb(float x) { return (u8)clampf(x * 255.0f + 0.5f, 0, 255); }
    void v(vec3 p, vec3 n, vec3 c, int m) { Vtx q; q.x = p.x; q.y = p.y; q.z = p.z; q.nx = (i8)clampf(n.x * 127, -127, 127); q.ny = (i8)clampf(n.y * 127, -127, 127); q.nz = (i8)clampf(n.z * 127, -127, 127); q.pad = 0; q.r = cb(c.x); q.g = cb(c.y); q.b = cb(c.z); q.m = (u8)m; o->push_back(q); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 col, int m) { vec3 n = norm(cross(b - a, c - a)); v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, int m) { vec3 n = norm(cross(b - a, d - a)); if (len(cross(b - a, d - a)) < 1e-9f) n = norm(cross(c - b, a - b)); v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); v(a, n, col, m); v(c, n, col, m); v(d, n, col, m); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m) { v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); v(a, n, col, m); v(c, n, col, m); v(d, n, col, m); }
    // a box from a centre, half sizes, turned about y
    void box(vec3 c, vec3 h, float yaw, vec3 col, int m, bool bottom = false) {
        vec3 X = rotY(V(1, 0, 0), yaw), Y = V(0, 1, 0), Z = rotY(V(0, 0, 1), yaw);
        auto P = [&](float sx, float sy, float sz) { return c + X * (h.x * sx) + Y * (h.y * sy) + Z * (h.z * sz); };
        quadN(P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), Y, col, m);
        if (bottom) quadN(P(-1, -1, 1), P(1, -1, 1), P(1, -1, -1), P(-1, -1, -1), -Y, col, m);
        quadN(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, col, m); quadN(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), -Z, col, m);
        quadN(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), X, col, m); quadN(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, col, m);
    }
    void boxAA(vec3 lo, vec3 hi, vec3 col, int m) { box((lo + hi) * 0.5f, (hi - lo) * 0.5f, 0, col, m); }
    void cyl(vec3 b, float r, float h, int seg, vec3 col, int m, bool cap = true, float r2 = -1) {
        if (r2 < 0) r2 = r;
        for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 p0 = b + d0 * r, p1 = b + d1 * r, q0 = b + d0 * r2 + V(0, h, 0), q1 = b + d1 * r2 + V(0, h, 0);
            v(p0, d0, col, m); v(p1, d1, col, m); v(q1, d1, col, m); v(p0, d0, col, m); v(q1, d1, col, m); v(q0, d0, col, m);
            if (cap && r2 > 0) { v(b + V(0, h, 0), V(0, 1, 0), col, m); v(q1, V(0, 1, 0), col, m); v(q0, V(0, 1, 0), col, m); } }
    }
    void cone(vec3 b, float r, float h, int seg, vec3 col, int m) {
        for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 p0 = b + V(cosf(a0), 0, sinf(a0)) * r, p1 = b + V(cosf(a1), 0, sinf(a1)) * r; tri(p0, b + V(0, h, 0), p1, col, m); }
    }
    void sphere(vec3 c, vec3 rad, int seg, vec3 col, int m) {
        int rings = seg / 2;
        for (int j = 0; j < rings; j++) for (int i = 0; i < seg; i++) {
            auto P = [&](int ii, int jj, vec3& n) { float th = jj * PI / rings, ph = ii * 2 * PI / seg; n = V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); return c + V(n.x * rad.x, n.y * rad.y, n.z * rad.z); };
            vec3 n0, n1, n2, n3; vec3 a = P(i, j, n0), b = P(i + 1, j, n1), d = P(i + 1, j + 1, n2), e = P(i, j + 1, n3);
            v(a, n0, col, m); v(d, n2, col, m); v(b, n1, col, m); v(a, n0, col, m); v(e, n3, col, m); v(d, n2, col, m);
        }
    }
    void disc(vec3 c, float r, int seg, vec3 col, int m) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; v(c, V(0, 1, 0), col, m); v(c + V(cosf(a1) * r, 0, sinf(a1) * r), V(0, 1, 0), col, m); v(c + V(cosf(a0) * r, 0, sinf(a0) * r), V(0, 1, 0), col, m); } }
    void ring(vec3 c, float r0, float r1, int seg, vec3 col, int m) { for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1)); quadN(c + d0 * r1, c + d1 * r1, c + d1 * r0, c + d0 * r0, V(0, 1, 0), col, m); } }
    // a bar between two points (square section)
    void beam(vec3 a, vec3 b, float w, vec3 col, int m) {
        vec3 d = b - a; float L = len(d); if (L < 1e-5f) return; vec3 f = d * (1 / L); vec3 up = fabsf(f.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0); vec3 s = norm(cross(f, up)) * (w * 0.5f), u = norm(cross(s, f)) * (w * 0.5f);
        vec3 c[4] = { s + u, s * -1 + u, s * -1 - u, s - u };
        for (int k = 0; k < 4; k++) { vec3 p = c[k], q = c[(k + 1) & 3]; quad(a + p, b + p, b + q, a + q, col, m); }
    }
};

// ------------------------------------------------------------------ scenery pieces
static void mkTree(MB& m, vec3 p, float s, u32 h) {
    float th = 1.2f * s; m.cyl(p, 0.14f * s, th, 6, V(.45f, .30f, .18f), M_WOOD, false, 0.1f * s);
    vec3 g = V(.22f + .1f * hashf(h, 1, 3), .52f + .12f * hashf(h, 2, 3), .2f);
    m.sphere(p + V(0, th + .6f * s, 0), V(.9f, .8f, .9f) * s, 8, g, M_HEDGE); m.sphere(p + V(.4f * s, th + .2f * s, .2f * s), V(.6f, .55f, .6f) * s, 8, g * .92f, M_HEDGE); m.sphere(p + V(-.35f * s, th + .3f * s, -.25f * s), V(.62f, .56f, .62f) * s, 8, g * 1.05f, M_HEDGE);
}
static void mkBush(MB& m, vec3 p, float s, u32 h) { vec3 g = V(.2f, .48f + .1f * hashf(h, 5, 5), .2f); m.sphere(p + V(0, .25f * s, 0), V(.55f, .4f, .55f) * s, 8, g, M_HEDGE); if (hashf(h, 6, 6) < .5f) for (int k = 0; k < 5; k++) { float a = k * 1.3f + h; m.sphere(p + V(cosf(a) * .4f * s, .45f * s, sinf(a) * .4f * s), V(.07f, .07f, .07f) * s, 4, k & 1 ? V(1, .5f, .7f) : V(1, .95f, .5f), M_PLAIN); } }
static void mkPalm(MB& m, vec3 p, float s, u32 h) {
    vec3 at = p; float lean = (hashf(h, 1, 9) - .5f) * .5f, dir = hashf(h, 2, 9) * 2 * PI; vec3 L = V(cosf(dir), 0, sinf(dir));
    for (int k = 0; k < 6; k++) { vec3 nx = at + V(0, .55f * s, 0) + L * (lean * .25f * s * (k + 1) * .5f); m.beam(at, nx, .2f * s * (1 - k * .06f), k & 1 ? V(.6f, .45f, .28f) : V(.52f, .38f, .22f), M_WOOD); at = nx; }
    for (int k = 0; k < 7; k++) { float a = k * 2 * PI / 7 + h; vec3 d = V(cosf(a), 0, sinf(a)); vec3 mid = at + d * (.8f * s) + V(0, .15f * s, 0), tip = at + d * (1.6f * s) - V(0, .45f * s, 0); vec3 side = norm(cross(d, V(0, 1, 0))) * (.28f * s);
        m.quad(at, mid - side, tip, mid + side, V(.24f, .58f, .24f), M_HEDGE); }
    m.sphere(at + V(0, -.05f, 0), V(.18f, .18f, .18f) * s, 6, V(.4f, .28f, .14f), M_PLAIN);
}
static void mkUmbrella(MB& m, vec3 p, float s, u32 h) {
    static const vec3 CC[4] = { { .95f, .25f, .3f }, { .2f, .6f, .95f }, { 1, .8f, .2f }, { .3f, .8f, .5f } }; vec3 c = CC[h % 4];
    m.cyl(p, .04f * s, 1.9f * s, 5, V(.9f, .9f, .9f), M_GLOSS);
    int seg = 10; for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 top = p + V(0, 2.1f * s, 0); vec3 q0 = p + V(cosf(a0) * 1.1f * s, 1.6f * s, sinf(a0) * 1.1f * s), q1 = p + V(cosf(a1) * 1.1f * s, 1.6f * s, sinf(a1) * 1.1f * s); m.tri(q0, top, q1, i & 1 ? c : V(.97f, .96f, .92f), M_PLAIN); m.tri(q1, top, q0, i & 1 ? c : V(.97f, .96f, .92f), M_PLAIN); }
    m.box(p + V(.7f * s, .02f, .3f * s), V(.4f, .01f, .8f) * s, (float)h, CC[(h + 1) % 4], M_PLAIN);
}
static void mkGnome(MB& m, vec3 p, float s, float yaw) {
    vec3 f = rotY(V(0, 0, 1), yaw);
    m.cone(p, .22f * s, .5f * s, 8, V(.25f, .4f, .85f), M_GLOSS); m.sphere(p + V(0, .55f * s, 0), V(.13f, .13f, .13f) * s, 8, V(.98f, .78f, .65f), M_PLAIN);
    m.cone(p + V(0, .6f * s, 0), .15f * s, .38f * s, 8, V(.9f, .15f, .15f), M_GLOSS); m.cone(p + V(0, .36f * s, 0) + f * (.08f * s), .12f * s, .22f * s, 6, V(.97f, .97f, .97f), M_PLAIN);
    m.sphere(p + V(0, .56f * s, 0) + f * (.12f * s), V(.04f, .04f, .04f) * s, 4, V(.95f, .5f, .5f), M_PLAIN);
}
static void mkFlowers(MB& m, vec3 p, float s, u32 h) {
    m.cyl(p - V(0, .05f, 0), .9f * s, .1f, 12, V(.4f, .26f, .16f), M_PLAIN);
    for (int k = 0; k < 16; k++) { float a = hashf(h, k, 1) * 2 * PI, r = sqrtf(hashf(h, k, 2)) * .8f * s; vec3 q = p + V(cosf(a) * r, .05f, sinf(a) * r); float hh = .15f + .15f * hashf(h, k, 3);
        m.beam(q, q + V(0, hh, 0), .03f, V(.2f, .5f, .2f), M_PLAIN); static const vec3 FC[4] = { { 1, .4f, .6f }, { 1, .9f, .3f }, { .7f, .5f, 1 }, { 1, .55f, .25f } }; m.sphere(q + V(0, hh, 0), V(.07f, .05f, .07f), 5, FC[(h + k) % 4], M_PLAIN); }
}
static void mkLamp(MB& m, vec3 p, float s, std::vector<Light>& L, vec3 col) {
    m.cyl(p, .06f * s, 2.6f * s, 6, V(.12f, .12f, .16f), M_METAL); m.box(p + V(0, 2.98f * s, 0), V(.2f, .05f, .2f) * s, .3f, V(.1f, .1f, .14f), M_METAL);
    m.sphere(p + V(0, 2.75f * s, 0), V(.18f, .2f, .18f) * s, 7, col, M_LIGHT); Light l = { p + V(0, 2.6f * s, 0), 9.0f, col * 1.3f }; L.push_back(l);
}
// Claudette herself: a sitting cat
static void mkCat(MB& m, vec3 p, float s, float yaw, vec3 col, vec3 eye) {
    vec3 f = rotY(V(0, 0, 1), yaw), r = rotY(V(1, 0, 0), yaw);
    m.cyl(p, .5f * s, .12f * s, 10, col * .7f, M_STONE);
    m.sphere(p + V(0, .62f * s, 0), V(.42f, .55f, .4f) * s, 10, col, M_GLOSS);
    vec3 hd = p + V(0, 1.25f * s, 0) + f * (.08f * s); m.sphere(hd, V(.34f, .3f, .32f) * s, 10, col, M_GLOSS);
    for (int k = -1; k <= 1; k += 2) {
        vec3 eb = hd + r * (k * .2f * s) + V(0, .2f * s, 0); m.tri(eb + r * (-.1f * k * s) - V(0, .02f, 0), eb + V(0, .26f * s, 0), eb + r * (.12f * k * s), col, M_GLOSS); m.tri(eb + r * (.12f * k * s), eb + V(0, .26f * s, 0), eb + r * (-.1f * k * s) - V(0, .02f, 0), col, M_GLOSS);
        m.sphere(hd + r * (k * .12f * s) + f * (.28f * s) + V(0, .05f * s, 0), V(.06f, .07f, .04f) * s, 6, eye, M_LIGHT);
        for (int w = 0; w < 2; w++) m.beam(hd + f * (.3f * s) + r * (k * .06f * s) - V(0, .06f * s, 0), hd + f * (.3f * s) + r * (k * .42f * s) + V(0, (w ? .02f : -.12f) * s, 0), .012f * s + .01f, V(.95f, .95f, .95f), M_FLAT);
    }
    m.sphere(hd + f * (.31f * s) - V(0, .04f * s, 0), V(.04f, .03f, .03f) * s, 5, V(1, .5f, .6f), M_PLAIN);
    vec3 a = p + V(0, .15f * s, 0) - f * (.35f * s); for (int k = 0; k < 6; k++) { float u = (k + 1) / 6.0f; vec3 b = p - f * (.45f * s) + r * (.3f * s * sinf(u * 2.2f)) + V(0, .15f * s + u * u * .7f * s, 0); m.beam(a, b, .09f * s, col, M_GLOSS); a = b; }
    for (int k = -1; k <= 1; k += 2) m.sphere(p + f * (.32f * s) + r * (k * .16f * s) + V(0, .1f * s, 0), V(.11f, .1f, .14f) * s, 6, col, M_GLOSS);
}

// ------------------------------------------------------------------ the hole
struct HoleMesh { std::vector<Vtx> v; std::vector<Light> lights; vec3 lo, hi; std::vector<std::pair<vec3, vec3>> camBlock; };

static void buildHole(const Hole& h, int idx, HoleMesh& out) {
    const HoleDef& D = holeDef(idx); Theme T = themeFor(D.theme, idx); out.v.clear(); out.lights.clear(); out.camBlock.clear(); MB m; m.o = &out.v;
    const float RW = 0.14f;   // rail thickness
    auto C = [&](int i, int j, int k) { const Tile& t = h.at(i, j); static const float CX[4] = { 0, 1, 1, 0 }, CZ[4] = { 0, 0, 1, 1 }; return V(i + CX[k], t.h[k], j + CZ[k]); };
    // windmill tiles paint white instead of hedge
    auto nearMill = [&](int i, int j) { for (auto& o : h.obj) if (o.t == O_WINDMILL && fabsf(i + .5f - o.x) < 2.6f && fabsf(j + .5f - o.z) < 1.0f) return true; return false; };
    bool catHole = idx == 17;
    for (int j = 0; j < h.H; j++) for (int i = 0; i < h.W; i++) {
        const Tile& t = h.at(i, j); if (!isFloor(t.s)) continue;
        vec3 p0 = C(i, j, 0), p1 = C(i, j, 1), p2 = C(i, j, 2), p3 = C(i, j, 3);
        bool blk = t.s == SU_BLOCK || t.s == SU_TALL; bool mill = blk && nearMill(i, j); bool cat = blk && catHole;
        vec3 topCol = T.turf; int topM = T.turfM;
        switch (t.s) {
        case SU_SAND: topCol = T.sand; topM = M_SAND; break; case SU_ICE: topCol = T.ice; topM = M_ICE; break; case SU_BOOST: topCol = T.pad; topM = M_GLOSS; break;
        case SU_BLOCK: case SU_TALL: topCol = mill ? V(.95f, .93f, .88f) : cat ? V(.08f, .07f, .1f) : T.block; topM = mill ? M_STONE : cat ? M_GLOSS : T.blockM; break; default: break;
        }
        if (t.s == SU_WATER) { float y = h.waterY(t); m.quadN(V(i, y, j), V(i + 1.f, y, j), V(i + 1.f, y, j + 1.f), V(i, y, j + 1.f), V(0, 1, 0), T.water, M_WATER); }
        else if (t.s == SU_CUP) {
            vec3 c = V(h.cupX, h.cupY, h.cupZ); int N = 24;
            for (int k = 0; k < N; k++) { float a0 = k * 2 * PI / N, a1 = (k + 1) * 2 * PI / N;
                auto sq = [&](float a) { float cx = cosf(a), sz = sinf(a), tt = 0.5f / tmax(fabsf(cx), fabsf(sz)); return c + V(cx * tt, 0, sz * tt); };
                vec3 i0 = c + V(cosf(a0) * CUP_R, 0, sinf(a0) * CUP_R), i1 = c + V(cosf(a1) * CUP_R, 0, sinf(a1) * CUP_R);
                m.quadN(i0, sq(a0), sq(a1), i1, V(0, 1, 0), topCol, topM);
                vec3 n0 = V(-cosf(a0), 0, -sinf(a0)), n1 = V(-cosf(a1), 0, -sinf(a1)); vec3 d = V(0, -CUP_D, 0), l = V(0, -0.045f, 0);
                m.v(i0, n0, V(.95f, .95f, .95f), M_GLOSS); m.v(i1, n1, V(.95f, .95f, .95f), M_GLOSS); m.v(i1 + l, n1, V(.95f, .95f, .95f), M_GLOSS); m.v(i0, n0, V(.95f, .95f, .95f), M_GLOSS); m.v(i1 + l, n1, V(.95f, .95f, .95f), M_GLOSS); m.v(i0 + l, n0, V(.95f, .95f, .95f), M_GLOSS);
                m.v(i0 + l, n0, V(.3f, .3f, .32f), M_CUP); m.v(i1 + l, n1, V(.3f, .3f, .32f), M_CUP); m.v(i1 + d, n1, V(.1f, .1f, .1f), M_CUP); m.v(i0 + l, n0, V(.3f, .3f, .32f), M_CUP); m.v(i1 + d, n1, V(.1f, .1f, .1f), M_CUP); m.v(i0 + d, n0, V(.1f, .1f, .1f), M_CUP);
                m.tri(c + d, i1 + d, i0 + d, V(.08f, .08f, .08f), M_CUP);
            }
        } else {
            m.quad(p0, p3, p2, p1, topCol, topM);
            if (t.s == SU_TEE) { float y = t.h[0] + 0.004f; m.quadN(V(i + .12f, y, j + .12f), V(i + .88f, y, j + .12f), V(i + .88f, y, j + .88f), V(i + .12f, y, j + .88f), V(0, 1, 0), T.tee, M_MAT);
                for (int k = -1; k <= 1; k += 2) m.sphere(V(i + .5f + k * .38f, y + .04f, j + .5f), V(.05f, .05f, .05f), 6, D.theme == TH_MIDNIGHT ? T.railTop : V(.95f, .3f, .3f), D.theme == TH_MIDNIGHT ? M_LIGHT : M_GLOSS); }
        }
        // the four edges
        for (int dir = 1; dir <= 4; dir++) {
            int ni = i + (dir == 2) - (dir == 4), nj = j + (dir == 3) - (dir == 1); const Tile& B = h.at(ni, nj);
            vec3 a, b; vec3 out_; float ha, hb;   // a -> b along the edge, out_ points to the neighbour
            if (dir == 1) { a = p0; b = p1; out_ = V(0, 0, -1); } else if (dir == 2) { a = p1; b = p2; out_ = V(1, 0, 0); } else if (dir == 3) { a = p2; b = p3; out_ = V(0, 0, 1); } else { a = p3; b = p0; out_ = V(-1, 0, 0); }
            if (t.s == SU_WATER) { a.y = b.y = h.waterY(t); }
            ha = a.y; hb = b.y;
            vec3 skC = blk ? topCol * 0.85f : T.skirt; int skM = blk ? (mill ? M_STONE : cat ? M_GLOSS : T.blockM) : T.skirtM;
            if (B.s == SU_VOID && !blk) {
                // a rail standing just outside the edge, down to the ground
                vec3 o = out_ * RW; float g = GROUND_Y;
                vec3 ia = V(a.x, ha + RAIL_H, a.z), ib = V(b.x, hb + RAIL_H, b.z), oa = ia + o, ob = ib + o;
                m.quad(ia, ib, ob, oa, T.rail, T.railM);   // top (winding gives an upward normal either way after normalising; fix below)
                m.quadN(V(a.x, g, a.z) + o, V(b.x, g, b.z) + o, ob, oa, out_, T.rail * 0.92f, T.railM);
                m.quadN(V(b.x, tmin(ha, hb) - 0.02f, b.z), V(a.x, tmin(ha, hb) - 0.02f, a.z), ia, ib, out_ * -1.0f, T.rail * 0.95f, T.railM);
                // corner posts with a coloured cap
                for (int e = 0; e < 2; e++) { vec3 q = e ? b : a; float hy = (e ? hb : ha) + RAIL_H; vec3 pc = q + o * 0.5f; m.box(V(pc.x, (hy + g) * 0.5f + 0.02f, pc.z), V(RW * 0.62f, (hy - g) * 0.5f + 0.02f, RW * 0.62f), 0, T.rail * 0.97f, T.railM);
                    m.box(V(pc.x, hy + 0.055f, pc.z), V(RW * 0.66f, 0.025f, RW * 0.66f), 0, T.railTop, D.theme == TH_MIDNIGHT ? M_NEON : M_GLOSS); }
                if (D.theme == TH_MIDNIGHT) { vec3 up = V(0, 0.012f, 0); m.beam(ia + o * 0.5f + up, ib + o * 0.5f + up, 0.05f, T.railTop, M_NEON); }
                else m.beam(ia + o * 0.5f + V(0, 0.005f, 0), ib + o * 0.5f + V(0, 0.005f, 0), 0.03f, T.railTop, M_GLOSS);
                continue;
            }
            float ga, gb;   // the neighbour's height along the edge
            if (B.s == SU_VOID || B.s == SU_CHASM) { ga = gb = GROUND_Y; }
            else { vec3 q[4]; for (int k = 0; k < 4; k++) q[k] = C(ni, nj, k); if (B.s == SU_WATER) { ga = gb = B.h[0]; }
                else if (dir == 1) { ga = q[3].y; gb = q[2].y; } else if (dir == 2) { ga = q[0].y; gb = q[3].y; } else if (dir == 3) { ga = q[1].y; gb = q[0].y; } else { ga = q[2].y; gb = q[1].y; } }
            const int S = 4; for (int s = 0; s < S; s++) {   // skirt where this tile is the higher one
                float u0 = s / (float)S, u1 = (s + 1) / (float)S; float ta = lerpf(ha, hb, u0), tb = lerpf(ha, hb, u1), ba = lerpf(ga, gb, u0), bb = lerpf(ga, gb, u1);
                if (ta <= ba + 0.004f && tb <= bb + 0.004f) continue; ba = tmin(ba, ta); bb = tmin(bb, tb);
                vec3 A0 = mix(a, b, u0), A1 = mix(a, b, u1); m.quadN(V(A0.x, ba, A0.z), V(A1.x, bb, A1.z), V(A1.x, tb, A1.z), V(A0.x, ta, A0.z), out_, skC, skM);
            }
            if (D.theme == TH_MIDNIGHT && !blk && (B.s == SU_CHASM || (isFloor(B.s) && fabsf(ha - ga) > 0.1f && ha > ga))) m.beam(a + out_ * 0.01f + V(0, -0.02f, 0), b + out_ * 0.01f + V(0, -0.02f, 0), 0.03f, T.railTop, M_NEON);
        }
    }
    // the ground the course stands on, and a far horizon
    { float x0 = -70, x1 = h.W + 70.f, z0 = -70, z1 = h.H + 70.f; float st = T.groundM == M_SEA ? 3.0f : 10.0f;
      for (float z = z0; z < z1; z += st) for (float x = x0; x < x1; x += st) m.quadN(V(x, GROUND_Y, z), V(x + st, GROUND_Y, z), V(x + st, GROUND_Y, z + st), V(x, GROUND_Y, z + st), V(0, 1, 0), T.ground, T.groundM); }
    // features
    for (auto& o : h.obj) {
        vec3 b = V(o.x, o.base, o.z);
        if (o.t == O_POST) {
            if (D.theme == TH_GARDEN) { m.cyl(b, o.r, .35f, 10, V(.78f, .4f, .26f), M_PLAIN, true, o.r * 1.25f); mkBush(m, b + V(0, .3f, 0), .55f, (u32)(o.x * 7 + o.z * 13)); }
            else if (D.theme == TH_SEASIDE) { m.cyl(b, o.r, .55f, 10, V(.5f, .36f, .22f), M_WOOD); m.cyl(b + V(0, .3f, 0), o.r * 1.08f, .06f, 10, V(.85f, .78f, .6f), M_PLAIN); }
            else { m.cyl(b, o.r, .5f, 10, V(.1f, .1f, .14f), M_METAL); m.cyl(b + V(0, .5f, 0), o.r * .8f, .05f, 10, T.railTop, M_NEON); m.cyl(b + V(0, .25f, 0), o.r * 1.02f, .04f, 10, T.railTop, M_NEON); }
        } else if (o.t == O_SPINNER) { m.cyl(b, .13f, .45f, 10, D.theme == TH_MIDNIGHT ? V(.12f, .12f, .16f) : V(.85f, .85f, .88f), M_METAL); m.sphere(b + V(0, .47f, 0), V(.1f, .1f, .1f), 6, T.railTop, D.theme == TH_MIDNIGHT ? M_LIGHT : M_GLOSS); }
        else if (o.t == O_TELE) {
            vec3 c0 = T.railTop; if (D.theme != TH_MIDNIGHT) c0 = V(.6f, .3f, 1); m.ring(b + V(0, .006f, 0), .26f, .34f, 20, c0, M_NEON); m.disc(b + V(0, .004f, 0), .26f, 20, c0 * .25f, M_FLAT);
            vec3 e = V(o.x1, h.floorH(o.x1, o.z1), o.z1); m.ring(e + V(0, .006f, 0), .22f, .28f, 20, c0 * .8f, M_NEON);
            vec3 f = V(sinf(o.phase), 0, -cosf(o.phase)), r = V(-f.z, 0, f.x); m.tri(e + V(0, .008f, 0) + f * .5f, e + V(0, .008f, 0) + f * .3f + r * .14f, e + V(0, .008f, 0) + f * .3f - r * .14f, c0, M_NEON);
            Light L = { b + V(0, .5f, 0), 3.5f, c0 * .8f }; out.lights.push_back(L);
        } else if (o.t == O_WINDMILL) {
            float fx, fz; h.faceDir(o.face, fx, fz); vec3 f = V(fx, 0, fz), l = V(-fz, 0, fx); vec3 c = b + V(0, 0, 0);
            float y0 = o.base + 1.0f;   // the tall blocks are 1 m: the mill's body sits on them and roofs the tunnel
            vec3 hl = l * 1.5f + f * 0.5f; vec3 lo = V(o.x - fabsf(hl.x), y0, o.z - fabsf(hl.z)), hi = V(o.x + fabsf(hl.x), y0 + 1.3f, o.z + fabsf(hl.z));
            m.boxAA(lo, hi, V(.96f, .94f, .9f), M_STONE);
            vec3 rc = V(o.x, y0 + 1.3f, o.z); vec3 corners[4] = { rc + l * 1.6f + f * 0.62f, rc - l * 1.6f + f * 0.62f, rc - l * 1.6f - f * 0.62f, rc + l * 1.6f - f * 0.62f }; vec3 apex = rc + V(0, 1.2f, 0);
            for (int k = 0; k < 4; k++) m.tri(corners[k], corners[(k + 1) & 3], apex, k & 1 ? V(.75f, .25f, .22f) : V(.85f, .3f, .26f), M_PLAIN);
            m.box(b + f * 0.53f + V(0, 1.0f, 0) - l * 0.0f, V(.55f, .06f, .05f), atan2f(f.x, f.z), V(.6f, .35f, .2f), M_WOOD);   // lintel over the tunnel
            for (int k = -1; k <= 1; k += 2) m.box(b + f * 0.52f + l * (k * 0.9f) + V(0, 1.6f, 0), V(.18f, .2f, .02f), atan2f(f.x, f.z), V(.35f, .55f, .8f), M_GLOSS);   // windows
            out.camBlock.push_back(std::make_pair(lo - V(.3f, .3f, .3f), hi + V(.3f, 1.5f, .3f)));
        }
    }
    // Claudette's head over the last hole: a black cat whose mouth is the tunnel to the cup
    if (catHole) {
        float x0 = 2, x1 = 7, z0 = 0, z1 = 4, y0 = 1.0f, y1 = 2.9f; vec3 bk = V(.07f, .06f, .09f);
        m.boxAA(V(x0, y0, z0), V(x1, y1, z1), bk, M_GLOSS);
        for (int k = 0; k < 2; k++) { float ex = k ? x1 - 0.9f : x0 + 0.9f; vec3 eb = V(ex, y1, 1.6f); m.tri(eb + V(-.75f, 0, 0), eb + V(0, 1.3f, .2f), eb + V(.75f, 0, 0), bk, M_GLOSS); m.tri(eb + V(.75f, 0, 0), eb + V(0, 1.3f, .2f), eb + V(-.75f, 0, 0), bk, M_GLOSS);
            m.tri(eb + V(-.45f, .1f, .05f), eb + V(0, 1.0f, .25f), eb + V(.45f, .1f, .05f), V(.95f, .45f, .6f), M_PLAIN); }
        for (int k = -1; k <= 1; k += 2) { vec3 e = V(4.5f + k * 1.25f, 2.05f, z1 + .01f); m.box(e, V(.42f, .34f, .02f), 0, V(.55f, 1.0f, .35f), M_LIGHT); m.box(e + V(0, 0, .015f), V(.09f, .3f, .02f), 0, V(.02f, .02f, .02f), M_FLAT);
            Light L = { e + V(0, 0, .6f), 5.0f, V(.4f, 1.0f, .3f) }; out.lights.push_back(L);
            for (int w = 0; w < 3; w++) m.beam(V(4.5f + k * 0.6f, 1.45f + w * .12f, z1 + .05f), V(4.5f + k * 2.9f, 1.25f + w * .28f, z1 + .3f), .03f, V(.95f, .95f, .95f), M_FLAT); }
        m.tri(V(4.25f, 1.7f, z1 + .02f), V(4.75f, 1.7f, z1 + .02f), V(4.5f, 1.45f, z1 + .02f), V(1, .5f, .65f), M_LIGHT);
        m.boxAA(V(4.0f, 1.0f, z1), V(5.0f, 1.08f, z1 + .03f), V(.95f, .35f, .5f), M_NEON);   // lips
        out.camBlock.push_back(std::make_pair(V(x0 - .3f, y0 - .3f, z0 - .3f), V(x1 + .3f, y1 + 1.8f, z1 + .4f)));
    }
    // decorations named in the hole
    for (auto& d : h.deco) {
        vec3 p = V(d.x, GROUND_Y, d.z); { int i = (int)floorf(d.x), j = (int)floorf(d.z); if (isFloor(h.at(i, j).s)) p.y = h.floorH(d.x, d.z); }
        if (d.kind == 'k') mkCat(m, p, d.s * 1.4f, d.yaw, D.theme == TH_MIDNIGHT ? V(.1f, .09f, .12f) : D.theme == TH_SEASIDE ? V(.95f, .82f, .58f) : V(.86f, .84f, .8f), V(.4f, 1.0f, .35f));
        else if (d.kind == 'g') mkGnome(m, p, d.s * 1.6f, d.yaw);
        else if (d.kind == 'f') mkFlowers(m, p, d.s * 1.2f, (u32)(d.x * 31 + d.z * 17));
        else if (d.kind == 'u') mkUmbrella(m, p, d.s * 1.2f, (u32)(d.x * 31 + d.z * 17 + 5));
        else if (d.kind == 'q') mkLamp(m, p, d.s, out.lights, V(1.0f, .72f, .4f));
    }
    // scenery: scattered around the course, never on it
    std::vector<float> dist(  (h.W + 60) * (h.H + 60), 99.f);
    auto nearFloor = [&](float x, float z) { float best = 99; for (int j = tmax(0, (int)z - 4); j <= tmin(h.H - 1, (int)z + 4); j++) for (int i = tmax(0, (int)x - 4); i <= tmin(h.W - 1, (int)x + 4); i++) if (isFloor(h.at(i, j).s) || h.at(i, j).s == SU_CHASM) { float dx = clampf(x, (float)i, i + 1.f) - x, dz = clampf(z, (float)j, j + 1.f) - z; best = tmin(best, sqrtf(dx * dx + dz * dz)); } return best; };
    (void)dist;
    u32 seed = 7777 + idx * 101; float cx = h.W * .5f, cz = h.H * .5f;
    for (int k = 0; k < 170; k++) {
        float a = rnd01(seed) * 2 * PI, r = 3 + powf(rnd01(seed), 0.8f) * 34; float x = cx + cosf(a) * (r + h.W * .5f), z = cz + sinf(a) * (r + h.H * .5f);
        float nf = nearFloor(x, z); if (nf < 1.2f) continue; u32 hh = rnd32(seed); vec3 p = V(x, GROUND_Y, z);
        if (D.theme == TH_GARDEN) { if (nf > 4.5f && rnd01(seed) < .55f) mkTree(m, p, .9f + rnd01(seed) * .8f, hh); else if (rnd01(seed) < .6f) mkBush(m, p, .6f + rnd01(seed) * .6f, hh); else if (rnd01(seed) < .5f) mkFlowers(m, p, .5f + rnd01(seed) * .4f, hh); }
        else if (D.theme == TH_SEASIDE) { if (k % 3 == 0 && nf > 3) { m.cyl(p + V(0, -.3f, 0), .14f, .7f, 6, V(.45f, .32f, .2f), M_WOOD); } else if (k % 5 == 1) { m.sphere(p + V(0, .05f, 0), V(.18f, .18f, .18f), 6, (k & 2) ? V(.95f, .3f, .25f) : V(.97f, .97f, .95f), M_GLOSS); } else if (nf > 6 && k % 7 == 2) {   // a little island with a palm
                m.sphere(p + V(0, -.5f, 0), V(1.6f, .7f, 1.4f), 10, V(.96f, .86f, .62f), M_SAND); mkPalm(m, p + V(0, .1f, 0), .9f + rnd01(seed) * .5f, hh); } }
        else { if (k % 4 == 0 && nf > 2.5f) mkLamp(m, p, 1.0f, out.lights, (k & 8) ? V(1.0f, .45f, .8f) : V(.45f, .8f, 1.0f)); else if (k % 6 == 1 && nf > 5) { float s = 1.2f + rnd01(seed); m.cone(p, 1.3f * s, 1.6f * s, 8, (k & 2) ? V(.8f, .2f, .3f) : V(.25f, .3f, .8f), M_PLAIN); m.sphere(p + V(0, 1.65f * s, 0), V(.12f, .12f, .12f), 5, V(1, .9f, .5f), M_LIGHT); } }
    }
    // the far distance
    if (D.theme == TH_GARDEN) { for (int k = 0; k < 14; k++) { float a = k * 2 * PI / 14 + .2f; vec3 p = V(cx + cosf(a) * 62, GROUND_Y - 6, cz + sinf(a) * 62); m.sphere(p, V(16, 10 + 5 * hashf(k, 1, 4), 16), 10, V(.32f, .56f, .3f), M_HEDGE); } }
    else if (D.theme == TH_SEASIDE) { vec3 p = V(cx + 40, GROUND_Y, cz - 45); m.cyl(p, 3, 2.5f, 10, V(.85f, .82f, .75f), M_STONE); m.cyl(p + V(0, 2.5f, 0), 1.3f, 9, 10, V(.95f, .95f, .93f), M_STONE, true, 1.0f); m.cyl(p + V(0, 11.5f, 0), 1.1f, 1.2f, 10, V(1, .9f, .6f), M_LIGHT);
        for (int k = 0; k < 3; k++) { vec3 q = V(cx - 30 + k * 22, GROUND_Y, cz - 60 - k * 6); m.box(q + V(0, .4f, 0), V(1.8f, .4f, .6f), .3f * k, V(.9f, .9f, .92f), M_GLOSS); m.tri(q + V(0, .8f, 0), q + V(0, 3.8f, 0), q + V(1.4f, .9f, 0), V(.97f, .96f, .9f), M_PLAIN); m.tri(q + V(1.4f, .9f, 0), q + V(0, 3.8f, 0), q + V(0, .8f, 0), V(.97f, .96f, .9f), M_PLAIN); } }
    else {   // a skyline with lit windows, and a ferris wheel
        u32 s2 = 99; for (int k = 0; k < 26; k++) { float a = -2.2f + k * 0.17f; float r = 55 + rnd01(s2) * 12; vec3 p = V(cx + cosf(a) * r, GROUND_Y, cz + sinf(a) * r); float hgt = 6 + rnd01(s2) * 16, w = 2 + rnd01(s2) * 2.5f;
            m.box(p + V(0, hgt * .5f, 0), V(w, hgt * .5f, w), a, V(.05f, .05f, .09f), M_PLAIN);
            for (int wy = 0; wy < (int)(hgt / 1.6f); wy++) for (int wx = -1; wx <= 1; wx++) if (rnd01(s2) < .45f) { vec3 d = V(cx, 0, cz) - p; d.y = 0; d = norm(d); vec3 sd = V(-d.z, 0, d.x); m.box(p + d * (w + .02f) + sd * (wx * w * .55f) + V(0, 1 + wy * 1.6f, 0), V(.3f, .35f, .02f), atan2f(d.x, d.z), rnd01(s2) < .5f ? V(1, .85f, .5f) : V(.6f, .8f, 1), M_LIGHT); } }
        vec3 fw = V(cx - 34, GROUND_Y, cz - 30); float R = 9; m.beam(fw, fw + V(-2, R + 1, 0), .4f, V(.3f, .3f, .4f), M_METAL); m.beam(fw + V(4, 0, 0), fw + V(2, R + 1, 0), .4f, V(.3f, .3f, .4f), M_METAL);
        vec3 hub = fw + V(0, R + 1, 0); for (int k = 0; k < 16; k++) { float a0 = k * 2 * PI / 16, a1 = (k + 1) * 2 * PI / 16; vec3 q0 = hub + V(cosf(a0) * R, sinf(a0) * R, 0), q1 = hub + V(cosf(a1) * R, sinf(a1) * R, 0); m.beam(q0, q1, .25f, k & 1 ? V(1, .3f, .7f) : V(.3f, .85f, 1), M_NEON); m.beam(hub, q0, .1f, V(.5f, .5f, .6f), M_METAL); m.sphere(q0 - V(0, .9f, 0), V(.5f, .5f, .5f), 6, k & 1 ? V(.9f, .8f, .3f) : V(.9f, .4f, .3f), M_GLOSS); }
    }
    out.lo = V(0, h.minY, 0); out.hi = V((float)h.W, h.maxY + 1, (float)h.H);
}

// ------------------------------------------------------------------ things that move, drawn every frame
// Claudette herself, out on the course: walking, or napping in a loaf with her tail round her (and a paw out when she swats)
static void mkKitty(MB& m, vec3 p, float heading, bool nap, float walk, float swat, vec3 col, vec3 eye, bool glow) {
    vec3 f = V(sinf(heading), 0, -cosf(heading)), r = V(cosf(heading), 0, sinf(heading)), up = V(0, 1, 0); vec3 dark = col * 0.72f; int fur = M_GLOSS;
    if (!nap) {
        float ph = walk * 9, bob = fabsf(sinf(ph)) * 0.012f; vec3 b = p + V(0, 0.17f + bob, 0);
        for (int k = 0; k < 4; k++) { float side = (k & 1) ? 1.f : -1.f, fwd = k < 2 ? 0.11f : -0.11f, sw = sinf(ph + (k == 0 || k == 3 ? 0 : PI)) * 0.06f;
            vec3 hip = b + f * fwd + r * (side * 0.05f), foot = p + f * (fwd + sw) + r * (side * 0.05f) + V(0, 0.015f, 0); m.beam(hip, foot, 0.04f, dark, fur); }
        for (int k = 0; k < 3; k++) m.sphere(b + f * (0.1f - k * 0.1f), V(0.095f, 0.085f, 0.095f), 8, col, fur);
        vec3 hd = b + f * 0.2f + V(0, 0.1f, 0); m.sphere(hd, V(0.085f, 0.075f, 0.085f), 8, col, fur);
        for (int k = -1; k <= 1; k += 2) { vec3 eb = hd + r * (k * 0.045f) + V(0, 0.055f, 0); m.tri(eb - r * 0.03f, eb + V(0, 0.07f, 0) - f * 0.01f, eb + r * 0.03f, col, fur); m.tri(eb + r * 0.03f, eb + V(0, 0.07f, 0) - f * 0.01f, eb - r * 0.03f, col, fur);
            m.sphere(hd + f * 0.07f + r * (k * 0.032f) + V(0, 0.015f, 0), V(0.014f, 0.016f, 0.012f), 5, eye, glow ? M_LIGHT : M_PLAIN); }
        m.sphere(hd + f * 0.085f - V(0, 0.012f, 0), V(0.012f, 0.009f, 0.01f), 4, V(1, .5f, .6f), M_PLAIN);
        vec3 a = b - f * 0.18f; for (int k = 0; k < 6; k++) { float u = (k + 1) / 6.0f; vec3 q = b - f * (0.2f + u * 0.1f) + r * (sinf(walk * 3 + u * 2) * 0.07f * u) + up * (u * 0.26f); m.beam(a, q, 0.035f, col, fur); a = q; }
    } else {
        float br = 1 + 0.03f * sinf(walk * 2.2f); vec3 b = p + V(0, 0.09f, 0);
        m.sphere(b, V(0.15f, 0.09f * br, 0.15f), 10, col, fur);
        vec3 hd = b + f * 0.11f + V(0, 0.04f, 0); m.sphere(hd, V(0.08f, 0.07f, 0.08f), 8, col, fur);
        for (int k = -1; k <= 1; k += 2) { vec3 eb = hd + r * (k * 0.045f) + V(0, 0.05f, 0); m.tri(eb - r * 0.03f, eb + V(0, 0.065f, 0), eb + r * 0.03f, col, fur); m.tri(eb + r * 0.03f, eb + V(0, 0.065f, 0), eb - r * 0.03f, col, fur);
            m.beam(hd + f * 0.072f + r * (k * 0.02f) + V(0, 0.015f, 0), hd + f * 0.072f + r * (k * 0.045f) + V(0, 0.012f, 0), 0.008f, dark * 0.5f, M_PLAIN); }   // eyes shut
        vec3 a = b - f * 0.12f; for (int k = 0; k < 8; k++) { float u = (k + 1) / 8.0f, ang = PI + u * 2.4f; vec3 q = b + (f * cosf(ang) + r * sinf(ang)) * 0.17f - V(0, 0.06f, 0); m.beam(a, q, 0.035f, col, fur); a = q; }
        float paw = clampf(swat * 2, 0, 1); vec3 sh = b + f * 0.08f + r * 0.08f; m.beam(sh, sh + f * (0.08f + 0.16f * paw) + r * (0.03f + 0.08f * paw) + V(0, -0.06f + 0.12f * paw, 0), 0.04f, col, fur);
        for (int k = 0; k < 3; k++) { float u = fmodf(walk * 0.4f + k / 3.0f, 1.0f); vec3 z = hd + V(0.05f * sinf(u * 6 + k), 0.12f + u * 0.35f, 0); float w = 0.03f * (1 - u * 0.5f); vec3 zc = V(1, 1, 1) * (1 - u);   // z z z
            m.beam(z + V(-w, w, 0), z + V(w, w, 0), 0.008f, zc, M_FLAT); m.beam(z + V(w, w, 0), z + V(-w, -w, 0), 0.008f, zc, M_FLAT); m.beam(z + V(-w, -w, 0), z + V(w, -w, 0), 0.008f, zc, M_FLAT); }
    }
}
static void drawMoving(MB& m, Hole& h, int idx, float t, float rt) {
    const HoleDef& D = holeDef(idx); Theme T = themeFor(D.theme, idx);
    for (auto& o : h.obj) {
        vec3 b = V(o.x, o.base, o.z);
        if (o.t == O_BUMPER) {
            float fl = o.flash; vec3 c = D.theme == TH_GARDEN ? V(.95f, .35f, .4f) : D.theme == TH_SEASIDE ? V(1, .6f, .2f) : T.railTop; vec3 c2 = mix(c, V(1, 1, 1), fl);
            m.cyl(b, o.r, .1f, 14, V(.15f, .15f, .2f), M_METAL, false); m.cyl(b + V(0, .1f, 0), o.r * (1 + .12f * fl), .14f, 14, c2, fl > .3f || D.theme == TH_MIDNIGHT ? M_LIGHT : M_GLOSS, false); m.cyl(b + V(0, .24f, 0), o.r * .75f, .06f, 14, V(.97f, .97f, .97f), M_GLOSS, true);
        } else if (o.t == O_SPINNER) {
            float a = h.spinAngle(o, t); vec3 d = V(cosf(a), 0, sinf(a)) * o.len; vec3 y = V(0, .2f, 0);
            m.beam(b + y - d, b + y + d, .15f, D.theme == TH_GARDEN ? V(.95f, .8f, .2f) : D.theme == TH_SEASIDE ? V(.5f, .36f, .22f) : T.railTop, D.theme == TH_MIDNIGHT ? M_NEON : D.theme == TH_SEASIDE ? M_WOOD : M_GLOSS);
            for (int k = -1; k <= 1; k += 2) m.sphere(b + y + d * (float)k, V(.09f, .09f, .09f), 6, V(.95f, .95f, .95f), M_GLOSS);
        } else if (o.t == O_SLIDER) {
            float cx, cz, vx, vz; h.sliderAt(o, t, cx, cz, vx, vz); vec3 c = V(cx, o.base + .2f, cz);
            if (idx == 17) {   // teeth
                m.box(c, V(o.hx, .2f, o.hz), 0, V(.97f, .97f, .94f), M_GLOSS); for (int k = 0; k < 4; k++) { float x = cx - o.hx + (k + .5f) * o.hx * .5f; m.tri(V(x - .1f, o.base + .4f, cz + o.hz + .01f), V(x + .1f, o.base + .4f, cz + o.hz + .01f), V(x, o.base + .62f, cz + o.hz + .01f), V(.97f, .97f, .94f), M_PLAIN); }
            } else if (D.theme == TH_SEASIDE && o.hx < .4f) {   // a crab
                m.sphere(c, V(o.hx, .14f, o.hz * .8f), 8, V(.92f, .3f, .22f), M_GLOSS);
                float wv = sinf(rt * 9) * .1f; for (int k = -1; k <= 1; k += 2) { m.sphere(c + V(k * (o.hx + .08f), .05f + wv * k, -.05f), V(.09f, .07f, .07f), 6, V(.95f, .35f, .25f), M_GLOSS); m.beam(c + V(k * .08f, .1f, -.1f), c + V(k * .1f, .28f, -.14f), .03f, V(.9f, .3f, .2f), M_PLAIN); m.sphere(c + V(k * .1f, .3f, -.14f), V(.04f, .04f, .04f), 4, V(.05f, .05f, .05f), M_PLAIN);
                    for (int l = 0; l < 3; l++) m.beam(c + V(k * o.hx * .7f, -.02f, -.1f + l * .1f), c + V(k * (o.hx + .12f), -.2f, -.12f + l * .12f + wv * .3f), .03f, V(.85f, .28f, .2f), M_PLAIN); }
            } else if (D.theme == TH_SEASIDE) {   // driftwood
                m.box(c, V(o.hx, .16f, o.hz), 0, V(.62f, .5f, .38f), M_WOOD); m.box(c + V(0, .17f, 0), V(o.hx * .96f, .01f, o.hz * .3f), 0, V(.5f, .4f, .3f), M_WOOD);
            } else { m.box(c, V(o.hx, .2f, o.hz), 0, D.theme == TH_GARDEN ? V(.6f, .42f, .25f) : V(.12f, .12f, .18f), D.theme == TH_GARDEN ? M_WOOD : M_METAL); if (D.theme == TH_MIDNIGHT) m.beam(c + V(-o.hx, .21f, 0), c + V(o.hx, .21f, 0), .05f, T.railTop, M_NEON); }
        } else if (o.t == O_WINDMILL) {
            float fx, fz; h.faceDir(o.face, fx, fz); vec3 f = V(fx, 0, fz), l = V(-fz, 0, fx); vec3 hub = b + f * 0.66f + V(0, Hole::HUB, 0);
            m.sphere(hub, V(.14f, .14f, .14f), 8, V(.4f, .25f, .15f), M_WOOD);
            for (int k = 0; k < Hole::BLADES; k++) { float psi = o.speed * t + k * (2 * PI / Hole::BLADES); vec3 dn = l * sinf(psi) - V(0, cosf(psi), 0);
                vec3 side = norm(cross(dn, f)) * (Hole::BLADE_W * .5f); vec3 a = hub + dn * .2f, e = hub + dn * 1.25f;
                m.quad(a - side + f * .01f, e - side + f * .01f, e + side + f * .01f, a + side + f * .01f, k & 1 ? V(.95f, .92f, .85f) : V(.85f, .22f, .22f), M_PLAIN);
                m.quad(a + side - f * .01f, e + side - f * .01f, e - side - f * .01f, a - side - f * .01f, V(.8f, .76f, .7f), M_PLAIN);
                m.beam(hub, e, .05f, V(.45f, .3f, .18f), M_WOOD); }
        } else if (o.t == O_CAT) {
            float cx, cz, vx, vz, hd; bool nap; h.catAt(o, t, cx, cz, vx, vz, nap, hd);
            vec3 col = D.theme == TH_MIDNIGHT ? V(.12f, .11f, .15f) : D.theme == TH_SEASIDE ? V(.95f, .8f, .55f) : V(.88f, .86f, .82f);
            mkKitty(m, V(cx, h.floorH(cx, cz), cz), hd, nap, nap ? rt : t, o.flash, col, D.theme == TH_MIDNIGHT ? V(.4f, 1.0f, .35f) : V(.25f, .55f, .2f), D.theme == TH_MIDNIGHT);
        } else if (o.t == O_TELE) {
            vec3 c0 = D.theme == TH_MIDNIGHT ? T.railTop : V(.7f, .4f, 1);
            for (int k = 0; k < 6; k++) { float a = rt * 3 + k * PI / 3, r = .1f + .14f * fmodf(rt * .8f + k / 6.0f, 1.0f); vec3 p = b + V(cosf(a) * r, .02f + .3f * fmodf(rt * .8f + k / 6.0f, 1.0f), sinf(a) * r); m.box(p, V(.025f, .025f, .025f), a, c0, M_LIGHT); }
        }
    }
    // boost pads: chevrons that run in the push direction
    for (int j = 0; j < h.H; j++) for (int i = 0; i < h.W; i++) { const Tile& tt = h.at(i, j); if (tt.s != SU_BOOST) continue;
        float dx = BOOST_DX[tt.boost], dz = BOOST_DZ[tt.boost]; vec3 f = V(dx, 0, dz), r = V(-dz, 0, dx); vec3 c = V(i + .5f, tt.h[0] + .006f, j + .5f);
        for (int k = 0; k < 3; k++) { float u = fmodf(rt * 1.4f + k / 3.0f, 1.0f) - .5f; vec3 p = c + f * (u * .7f); float br = .55f + .45f * sinf((u + .5f) * PI);
            vec3 col = V(1, 1, .85f) * br; m.tri(p + f * .16f, p - r * .26f - f * .04f, p - r * .17f - f * .1f, col, M_FLAT); m.tri(p + f * .16f, p - r * .17f - f * .1f, p + f * .06f, col, M_FLAT);
            m.tri(p + f * .16f, p + r * .17f - f * .1f, p + r * .26f - f * .04f, col, M_FLAT); m.tri(p + f * .16f, p + f * .06f, p + r * .17f - f * .1f, col, M_FLAT); } }
}
