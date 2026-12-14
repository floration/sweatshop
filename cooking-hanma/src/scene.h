// scene.h - everything that becomes triangles: the kitchen (built once), and every frame Hanma, the cook's hands,
// the knife, the food, the pots and pans. Colours are sRGB; materials are picked in world.frag.
#pragma once
#include "render.h"

enum Mat { M_PLAIN = 0, M_TILE = 1, M_WOOD = 2, M_STEEL = 3, M_SKIN = 4, M_EMIT = 5, M_FLOOR = 6, M_VEG = 7, M_BLOOD = 8, M_CLOTH = 9, M_EYE = 10, M_LIQUID = 11, M_GUIDE = 12,
           M_CERAMIC = 13, M_CEIL = 14, M_WINDOW = 15, M_SHELL = 16, M_FLESH = 17, M_IRON = 18, M_NAIL = 19, M_BANDAGE = 20, M_HAIR = 21, M_WALL = 22, M_EDGE = 23 };

// ---------------------------------------------------------------- the layout (metres; the counter top is y = 0)
static const float FLOOR_Y = -0.9f, CEIL_Y = 1.7f, BACK_Z = -1.5f, FRONT_Z = 1.7f, SIDE_X = 2.4f;
static const float BOARD_TOP = 0.024f;
static const vec3 BOARD_C = { 0.0f, 0.012f, 0.03f }, BOARD_H = { 0.25f, 0.012f, 0.16f };
static const vec3 POT_C = { 0.92f, 0.012f, -0.04f }; static const float POT_R = 0.13f, POT_H = 0.15f;
static const vec3 PAN_C = { 1.27f, 0.012f, 0.0f }; static const float PAN_R = 0.12f;
static const vec3 BOWL_C = { -0.78f, 0.0f, 0.0f }; static const float BOWL_R = 0.13f;

struct MB {
    std::vector<Vtx>* o;
    static u8 cb(float x) { return (u8)clampf(x * 255.0f + 0.5f, 0, 255); }
    void v(vec3 p, vec3 n, vec3 c, int m) { Vtx q; q.x = p.x; q.y = p.y; q.z = p.z; q.nx = (i8)clampf(n.x * 127, -127, 127); q.ny = (i8)clampf(n.y * 127, -127, 127); q.nz = (i8)clampf(n.z * 127, -127, 127); q.pad = 0; q.r = cb(c.x); q.g = cb(c.y); q.b = cb(c.z); q.m = (u8)m; o->push_back(q); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 col, int m) { vec3 n = norm(cross(b - a, c - a)); v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, int m) { vec3 n = norm(cross(b - a, d - a)); if (len(cross(b - a, d - a)) < 1e-12f) n = norm(cross(c - b, a - b)); v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); v(a, n, col, m); v(c, n, col, m); v(d, n, col, m); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m) { v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); v(a, n, col, m); v(c, n, col, m); v(d, n, col, m); }
    void box(vec3 c, vec3 h, float yaw, vec3 col, int m, bool bottom = false) {
        vec3 X = rotY(V(1, 0, 0), yaw), Y = V(0, 1, 0), Z = rotY(V(0, 0, 1), yaw);
        auto P = [&](float sx, float sy, float sz) { return c + X * (h.x * sx) + Y * (h.y * sy) + Z * (h.z * sz); };
        quadN(P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), Y, col, m);
        if (bottom) quadN(P(-1, -1, 1), P(1, -1, 1), P(1, -1, -1), P(-1, -1, -1), -Y, col, m);
        quadN(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, col, m); quadN(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), -Z, col, m);
        quadN(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), X, col, m); quadN(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, col, m);
    }
    void boxAA(vec3 lo, vec3 hi, vec3 col, int m, bool bottom = false) { box((lo + hi) * 0.5f, (hi - lo) * 0.5f, 0, col, m, bottom); }
    // an oriented box: centre and three half-axes
    void obox(vec3 c, vec3 X, vec3 Y, vec3 Z, vec3 col, int m) {
        auto P = [&](float sx, float sy, float sz) { return c + X * sx + Y * sy + Z * sz; };
        vec3 nx = norm(X), ny = norm(Y), nz = norm(Z);
        quadN(P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), ny, col, m); quadN(P(-1, -1, 1), P(1, -1, 1), P(1, -1, -1), P(-1, -1, -1), -ny, col, m);
        quadN(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), nz, col, m); quadN(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), -nz, col, m);
        quadN(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), nx, col, m); quadN(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -nx, col, m);
    }
    // an ellipsoid along three (scaled) axes
    void ell(vec3 c, vec3 X, vec3 Y, vec3 Z, int seg, vec3 col, int m) {
        int rings = tmax(4, seg / 2); float lx = dot(X, X), ly = dot(Y, Y), lz = dot(Z, Z);
        auto P = [&](int ii, int jj, vec3& n) { float th = jj * PI / rings, ph = ii * 2 * PI / seg; float a = sinf(th) * cosf(ph), b = cosf(th), d = sinf(th) * sinf(ph);
            n = norm(X * (a / lx) + Y * (b / ly) + Z * (d / lz)); return c + X * a + Y * b + Z * d; };
        for (int j = 0; j < rings; j++) for (int i = 0; i < seg; i++) { vec3 n0, n1, n2, n3; vec3 a = P(i, j, n0), b = P(i + 1, j, n1), d = P(i + 1, j + 1, n2), e = P(i, j + 1, n3);
            v(a, n0, col, m); v(d, n2, col, m); v(b, n1, col, m); v(a, n0, col, m); v(e, n3, col, m); v(d, n2, col, m); }
    }
    void sphere(vec3 c, float r, int seg, vec3 col, int m) { ell(c, V(r, 0, 0), V(0, r, 0), V(0, 0, r), seg, col, m); }
    // a tapered tube between two points
    void tube(vec3 a, vec3 b, float r0, float r1, int seg, vec3 col, int m, bool capA = false, bool capB = false) {
        vec3 d = b - a; float L = len(d); if (L < 1e-6f) return; vec3 f = d * (1 / L); vec3 up = fabsf(f.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0); vec3 s = norm(cross(f, up)), u = cross(s, f);
        for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 d0 = s * cosf(a0) + u * sinf(a0), d1 = s * cosf(a1) + u * sinf(a1);
            float sl = (r0 - r1) / L; vec3 n0 = norm(d0 + f * sl), n1 = norm(d1 + f * sl);
            v(a + d0 * r0, n0, col, m); v(a + d1 * r0, n1, col, m); v(b + d1 * r1, n1, col, m); v(a + d0 * r0, n0, col, m); v(b + d1 * r1, n1, col, m); v(b + d0 * r1, n0, col, m);
            if (capA) { v(a, -f, col, m); v(a + d1 * r0, -f, col, m); v(a + d0 * r0, -f, col, m); }
            if (capB) { v(b, f, col, m); v(b + d0 * r1, f, col, m); v(b + d1 * r1, f, col, m); } }
    }
    void capsule(vec3 a, vec3 b, float r, vec3 col, int m, int seg = 10) { tube(a, b, r, r, seg, col, m); sphere(a, r, seg, col, m); sphere(b, r, seg, col, m); }
    void cylY(vec3 b, float r, float h, int seg, vec3 col, int m, bool cap = true) { tube(b, b + V(0, h, 0), r, r, seg, col, m, false, cap); }
    // a disc facing n
    void discN(vec3 c, vec3 n, float r, int seg, vec3 col, int m, vec3 rimCol, float rimFrom = 2) {
        vec3 up = fabsf(n.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0); vec3 s = norm(cross(n, up)), u = cross(n, s);
        for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 p0 = c + (s * cosf(a0) + u * sinf(a0)) * r, p1 = c + (s * cosf(a1) + u * sinf(a1)) * r;
            if (rimFrom < 1) { vec3 q0 = c + (p0 - c) * rimFrom, q1 = c + (p1 - c) * rimFrom; v(c, n, col, m); v(q0, n, col, m); v(q1, n, col, m); v(q0, n, rimCol, m); v(p0, n, rimCol, m); v(p1, n, rimCol, m); v(q0, n, rimCol, m); v(p1, n, rimCol, m); v(q1, n, rimCol, m); }
            else { v(c, n, col, m); v(p0, n, col, m); v(p1, n, col, m); } }
    }
    // a surface of revolution around the y axis from a (radius, height) profile, normals from the profile
    void lathe(vec3 c, const float* rr, const float* hh, int np, int seg, vec3 col, int m) {
        for (int j = 0; j + 1 < np; j++) { float dr = rr[j + 1] - rr[j], dh = hh[j + 1] - hh[j]; float nl = sqrtf(dr * dr + dh * dh) + 1e-9f; float nr = dh / nl, ny = -dr / nl;
            for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
                vec3 p0 = c + d0 * rr[j] + V(0, hh[j], 0), p1 = c + d1 * rr[j] + V(0, hh[j], 0), q0 = c + d0 * rr[j + 1] + V(0, hh[j + 1], 0), q1 = c + d1 * rr[j + 1] + V(0, hh[j + 1], 0);
                vec3 n0 = d0 * nr + V(0, ny, 0), n1 = d1 * nr + V(0, ny, 0); v(p0, n0, col, m); v(p1, n1, col, m); v(q1, n1, col, m); v(p0, n0, col, m); v(q1, n1, col, m); v(q0, n0, col, m); } }
    }
};

// ---------------------------------------------------------------- the kitchen, built once
static void buildKitchen(std::vector<Vtx>& out) {
    MB m; m.o = &out;
    const vec3 TILE = V(.93f, .92f, .86f), TILE2 = V(.62f, .8f, .78f), FLOORC = V(.92f, .9f, .84f), CEIL = V(.95f, .94f, .9f);
    const vec3 CAB = V(.62f, .82f, .72f), CABD = V(.52f, .72f, .62f), TOP = V(.92f, .9f, .84f), WOOD = V(.7f, .5f, .3f), STEEL = V(.78f, .78f, .8f);
    // floor and ceiling
    m.quadN(V(-SIDE_X, FLOOR_Y, BACK_Z), V(SIDE_X, FLOOR_Y, BACK_Z), V(SIDE_X, FLOOR_Y, FRONT_Z), V(-SIDE_X, FLOOR_Y, FRONT_Z), V(0, 1, 0), FLOORC, M_FLOOR);
    m.quadN(V(-SIDE_X, CEIL_Y, FRONT_Z), V(SIDE_X, CEIL_Y, FRONT_Z), V(SIDE_X, CEIL_Y, BACK_Z), V(-SIDE_X, CEIL_Y, BACK_Z), V(0, -1, 0), CEIL, M_CEIL);
    // back wall with a window in it
    const float WX0 = -0.55f, WX1 = 0.55f, WY0 = 0.25f, WY1 = 1.05f;
    auto wallRect = [&](float x0, float x1, float y0, float y1, float z, vec3 n, vec3 c) { m.quadN(V(x0, y0, z), V(x1, y0, z), V(x1, y1, z), V(x0, y1, z), n, c, M_WALL); };
    wallRect(-SIDE_X, WX0, FLOOR_Y, CEIL_Y, BACK_Z, V(0, 0, 1), TILE); wallRect(WX1, SIDE_X, FLOOR_Y, CEIL_Y, BACK_Z, V(0, 0, 1), TILE);
    wallRect(WX0, WX1, FLOOR_Y, WY0, BACK_Z, V(0, 0, 1), TILE); wallRect(WX0, WX1, WY1, CEIL_Y, BACK_Z, V(0, 0, 1), TILE);
    // a band of mint tiles at counter height all round
    auto band = [&](float y0, float y1) { m.quadN(V(-SIDE_X, y0, BACK_Z + .002f), V(WX0, y0, BACK_Z + .002f), V(WX0, y1, BACK_Z + .002f), V(-SIDE_X, y1, BACK_Z + .002f), V(0, 0, 1), TILE2, M_TILE);
        m.quadN(V(WX1, y0, BACK_Z + .002f), V(SIDE_X, y0, BACK_Z + .002f), V(SIDE_X, y1, BACK_Z + .002f), V(WX1, y1, BACK_Z + .002f), V(0, 0, 1), TILE2, M_TILE);
        m.quadN(V(-SIDE_X + .002f, y0, FRONT_Z), V(-SIDE_X + .002f, y0, BACK_Z), V(-SIDE_X + .002f, y1, BACK_Z), V(-SIDE_X + .002f, y1, FRONT_Z), V(1, 0, 0), TILE2, M_TILE);
        m.quadN(V(SIDE_X - .002f, y0, BACK_Z), V(SIDE_X - .002f, y0, FRONT_Z), V(SIDE_X - .002f, y1, FRONT_Z), V(SIDE_X - .002f, y1, BACK_Z), V(-1, 0, 0), TILE2, M_TILE); };
    band(0.11f, 0.22f);
    // window frame, sill and the cross
    m.boxAA(V(WX0 - .05f, WY0 - .05f, BACK_Z - .02f), V(WX1 + .05f, WY0, BACK_Z + .06f), V(.96f, .95f, .92f), M_CERAMIC);
    m.boxAA(V(WX0 - .05f, WY1, BACK_Z - .02f), V(WX1 + .05f, WY1 + .05f, BACK_Z + .03f), V(.96f, .95f, .92f), M_CERAMIC);
    m.boxAA(V(WX0 - .05f, WY0, BACK_Z - .02f), V(WX0, WY1, BACK_Z + .03f), V(.96f, .95f, .92f), M_CERAMIC);
    m.boxAA(V(WX1, WY0, BACK_Z - .02f), V(WX1 + .05f, WY1, BACK_Z + .03f), V(.96f, .95f, .92f), M_CERAMIC);
    m.boxAA(V(-.015f, WY0, BACK_Z - .01f), V(.015f, WY1, BACK_Z + .01f), V(.96f, .95f, .92f), M_CERAMIC);
    m.boxAA(V(WX0, .64f, BACK_Z - .01f), V(WX1, .67f, BACK_Z + .01f), V(.96f, .95f, .92f), M_CERAMIC);
    // a pot plant and a little bottle on the sill
    m.cylY(V(-.35f, WY0, BACK_Z + .03f), .04f, .07f, 12, V(.78f, .42f, .28f), M_CERAMIC); m.sphere(V(-.35f, WY0 + .1f, BACK_Z + .03f), .055f, 10, V(.3f, .55f, .22f), M_VEG);
    m.cylY(V(.32f, WY0, BACK_Z + .03f), .02f, .09f, 10, V(.4f, .7f, .75f), M_CERAMIC);
    // side and front walls
    m.quadN(V(-SIDE_X, FLOOR_Y, FRONT_Z), V(-SIDE_X, FLOOR_Y, BACK_Z), V(-SIDE_X, CEIL_Y, BACK_Z), V(-SIDE_X, CEIL_Y, FRONT_Z), V(1, 0, 0), TILE, M_WALL);
    m.quadN(V(SIDE_X, FLOOR_Y, BACK_Z), V(SIDE_X, FLOOR_Y, FRONT_Z), V(SIDE_X, CEIL_Y, FRONT_Z), V(SIDE_X, CEIL_Y, BACK_Z), V(-1, 0, 0), TILE, M_WALL);
    m.quadN(V(SIDE_X, FLOOR_Y, FRONT_Z), V(-SIDE_X, FLOOR_Y, FRONT_Z), V(-SIDE_X, CEIL_Y, FRONT_Z), V(SIDE_X, CEIL_Y, FRONT_Z), V(0, 0, -1), TILE, M_WALL);
    // the island the cook works at
    const float CX = 1.62f, CZ = 0.36f;
    m.boxAA(V(-CX, -0.04f, -CZ), V(CX, 0.0f, CZ), TOP, M_CERAMIC);
    m.boxAA(V(-CX + .03f, FLOOR_Y + .08f, -CZ + .03f), V(CX - .03f, -0.04f, CZ - .03f), CAB, M_PLAIN);
    m.boxAA(V(-CX + .06f, FLOOR_Y, -CZ + .06f), V(CX - .06f, FLOOR_Y + .08f, CZ - .06f), V(.2f, .22f, .2f), M_PLAIN);
    for (int i = 0; i < 6; i++) { float x0 = -CX + .06f + i * ((2 * CX - .12f) / 6), x1 = x0 + (2 * CX - .12f) / 6 - .02f;
        m.boxAA(V(x0, FLOOR_Y + .12f, CZ - .03f), V(x1, -0.08f, CZ - .01f), CABD, M_PLAIN);
        m.boxAA(V((x0 + x1) / 2 - .05f, -0.16f, CZ - .01f), V((x0 + x1) / 2 + .05f, -0.145f, CZ + .015f), STEEL, M_STEEL); }
    // the stove top: a steel plate with two burners and knobs on the front
    m.boxAA(V(.68f, 0.0f, -.32f), V(1.5f, .006f, .3f), V(.2f, .2f, .22f), M_IRON);
    for (int b = 0; b < 2; b++) { vec3 c = b ? PAN_C : POT_C; c.y = .006f;
        m.discN(c + V(0, .0005f, 0), V(0, 1, 0), .1f, 24, V(.08f, .08f, .08f), M_IRON, V(.3f, .3f, .32f), .85f);
        for (int k = 0; k < 4; k++) { float a = k * PI / 2 + PI / 4; vec3 d = V(cosf(a), 0, sinf(a)); m.box(c + d * .07f + V(0, .008f, 0), V(.045f, .004f, .006f), -a, V(.1f, .1f, .1f), M_IRON); } }
    for (int k = 0; k < 2; k++) { vec3 kc = V(.85f + k * .35f, -.03f, CZ + .012f); m.tube(kc, kc + V(0, 0, .02f), .016f, .014f, 14, V(.85f, .85f, .88f), M_STEEL, false, true); }
    // the back counter along the wall, with cupboards, a kettle, a toaster and a fruit bowl
    m.boxAA(V(-SIDE_X, -0.04f, BACK_Z), V(SIDE_X, 0.0f, BACK_Z + .6f), TOP, M_CERAMIC);
    m.boxAA(V(-SIDE_X, FLOOR_Y, BACK_Z), V(SIDE_X, -0.04f, BACK_Z + .57f), CABD, M_PLAIN);
    for (int i = 0; i < 9; i++) { float x0 = -SIDE_X + .03f + i * (2 * SIDE_X - .06f) / 9, x1 = x0 + (2 * SIDE_X - .06f) / 9 - .02f;
        m.boxAA(V(x0, FLOOR_Y + .1f, BACK_Z + .57f), V(x1, -0.07f, BACK_Z + .59f), CAB, M_PLAIN);
        m.boxAA(V((x0 + x1) / 2 - .04f, -0.14f, BACK_Z + .59f), V((x0 + x1) / 2 + .04f, -0.128f, BACK_Z + .61f), STEEL, M_STEEL); }
    { vec3 k = V(-1.05f, 0, BACK_Z + .3f); const float r[6] = { .07f, .085f, .085f, .07f, .03f, 0 }, h[6] = { 0, .03f, .13f, .18f, .2f, .2f }; m.lathe(k, r, h, 6, 20, V(.86f, .2f, .22f), M_CERAMIC);
      m.tube(k + V(.07f, .1f, 0), k + V(.14f, .16f, 0), .012f, .008f, 8, V(.86f, .2f, .22f), M_CERAMIC); m.tube(k + V(-.06f, .16f, 0), k + V(-.08f, .08f, 0), .008f, .008f, 8, V(.2f, .2f, .2f), M_CERAMIC); }
    m.box(V(1.2f, .06f, BACK_Z + .3f), V(.11f, .06f, .07f), 0, STEEL, M_STEEL); m.boxAA(V(1.15f, .118f, BACK_Z + .26f), V(1.25f, .121f, BACK_Z + .28f), V(.1f, .1f, .1f), M_IRON); m.boxAA(V(1.15f, .118f, BACK_Z + .32f), V(1.25f, .121f, BACK_Z + .34f), V(.1f, .1f, .1f), M_IRON);
    { vec3 fb = V(-1.6f, 0, BACK_Z + .32f); const float r[5] = { .05f, .1f, .13f, .135f, .125f }, h[5] = { 0, .015f, .05f, .07f, .072f }; m.lathe(fb, r, h, 5, 20, V(.95f, .95f, .92f), M_CERAMIC);
      m.sphere(fb + V(0, .07f, 0), .045f, 12, V(.85f, .15f, .12f), M_VEG); m.sphere(fb + V(.06f, .06f, .03f), .04f, 12, V(.95f, .62f, .1f), M_VEG); m.sphere(fb + V(-.05f, .065f, .04f), .04f, 12, V(.55f, .78f, .2f), M_VEG); m.ell(fb + V(.01f, .075f, -.05f), V(.09f, .02f, 0), V(0, .022f, 0), V(0, 0, .025f), 12, V(.98f, .85f, .2f), M_VEG); }
    // upper cupboards either side of the window
    auto upper = [&](float x0, float x1) { m.boxAA(V(x0, 1.12f, BACK_Z), V(x1, CEIL_Y, BACK_Z + .35f), CABD, M_PLAIN); int n = (int)((x1 - x0) / .45f); if (n < 1) n = 1;
        for (int i = 0; i < n; i++) { float a = x0 + .02f + i * (x1 - x0 - .04f) / n, b = a + (x1 - x0 - .04f) / n - .02f; m.boxAA(V(a, 1.15f, BACK_Z + .35f), V(b, CEIL_Y - .05f, BACK_Z + .37f), CAB, M_PLAIN);
            m.boxAA(V((a + b) / 2 - .01f, 1.2f, BACK_Z + .37f), V((a + b) / 2 + .01f, 1.28f, BACK_Z + .39f), STEEL, M_STEEL); } };
    upper(-SIDE_X, -0.75f); upper(0.75f, SIDE_X);
    // a shelf of jars on the left, a rail of utensils on the right
    m.boxAA(V(-1.7f, .66f, BACK_Z), V(-.8f, .68f, BACK_Z + .18f), WOOD, M_WOOD);
    { const vec3 JC[5] = { { .95f, .55f, .2f }, { .55f, .3f, .15f }, { .9f, .85f, .7f }, { .45f, .7f, .3f }, { .85f, .2f, .2f } };
      for (int i = 0; i < 5; i++) { vec3 b = V(-1.6f + i * .18f, .68f, BACK_Z + .09f); float hgt = .12f + .03f * (i % 2); m.cylY(b, .05f, hgt, 14, JC[i], M_CERAMIC); m.cylY(b + V(0, hgt, 0), .052f, .025f, 14, V(.85f, .85f, .85f), M_STEEL); } }
    m.tube(V(.8f, .7f, BACK_Z + .05f), V(1.65f, .7f, BACK_Z + .05f), .008f, .008f, 8, STEEL, M_STEEL);
    for (int i = 0; i < 5; i++) { float x = .9f + i * .17f; m.tube(V(x, .7f, BACK_Z + .05f), V(x, .62f, BACK_Z + .05f), .004f, .004f, 6, STEEL, M_STEEL);
        if (i == 0) { m.tube(V(x, .62f, BACK_Z + .05f), V(x, .38f, BACK_Z + .05f), .007f, .007f, 8, STEEL, M_STEEL); m.ell(V(x, .35f, BACK_Z + .07f), V(.04f, 0, 0), V(0, .03f, 0), V(0, 0, .02f), 12, STEEL, M_STEEL); }
        if (i == 1) { m.tube(V(x, .62f, BACK_Z + .05f), V(x, .45f, BACK_Z + .05f), .007f, .007f, 8, V(.15f, .15f, .15f), M_CERAMIC); m.boxAA(V(x - .035f, .34f, BACK_Z + .045f), V(x + .035f, .45f, BACK_Z + .055f), STEEL, M_STEEL); }
        if (i == 2) { m.tube(V(x, .62f, BACK_Z + .05f), V(x, .5f, BACK_Z + .05f), .008f, .008f, 8, V(.9f, .9f, .85f), M_CERAMIC); for (int k = 0; k < 4; k++) m.tube(V(x, .5f, BACK_Z + .05f), V(x + (k - 1.5f) * .01f, .38f, BACK_Z + .05f + (k % 2) * .01f), .0025f, .0025f, 5, STEEL, M_STEEL); }
        if (i >= 3) { m.boxAA(V(x - .012f, .52f, BACK_Z + .04f), V(x + .012f, .62f, BACK_Z + .06f), V(.12f, .1f, .1f), M_CERAMIC); m.boxAA(V(x - .02f, .3f, BACK_Z + .048f), V(x + .02f, .52f, BACK_Z + .052f), STEEL, M_EDGE); } }
    // the fridge in the corner
    m.boxAA(V(-SIDE_X, FLOOR_Y, BACK_Z + .62f), V(-1.75f, 1.2f, BACK_Z + 1.3f), V(.95f, .95f, .93f), M_CERAMIC);
    m.boxAA(V(-1.75f, .3f, BACK_Z + 1.1f), V(-1.72f, .7f, BACK_Z + 1.14f), STEEL, M_STEEL);
    m.boxAA(V(-1.75f, .2f, BACK_Z + .62f), V(-1.748f, .205f, BACK_Z + 1.3f), V(.7f, .7f, .7f), M_PLAIN);
    // the clock goes above the window (its hands are drawn every frame)
    { vec3 c = V(0, 1.32f, BACK_Z + .02f); m.discN(c, V(0, 0, 1), .13f, 32, V(.98f, .97f, .92f), M_CERAMIC, V(.9f, .35f, .4f), .88f);
      for (int k = 0; k < 12; k++) { float a = k * PI / 6; vec3 d = V(sinf(a), cosf(a), 0); m.tube(c + d * .095f + V(0, 0, .002f), c + d * .108f + V(0, 0, .002f), .004f, .004f, 4, V(.2f, .15f, .15f), M_PLAIN); } }
    // the lamp cord (the shade swings, so it's drawn every frame)
}

// ---------------------------------------------------------------- the cook's hands
struct HandPose {
    vec3 palm; float yaw;        // yaw 0: fingers point +x, thumb towards the camera (+z)
    float flat;                  // 0 tucked claw, 1 flat
    float cut[4];                // how much of each finger is left (1 = all of it); 0 = index (thumb side)
    bool bandaged; vec3 skin, sleeve; float tremble, t; vec3 armDir; float spread;
};
static const float FING_L[4] = { 0.072f, 0.08f, 0.075f, 0.06f }, FING_R[4] = { 0.0088f, 0.0092f, 0.0086f, 0.0076f }, FING_Z[4] = { 0.027f, 0.009f, -0.009f, -0.027f };
// where finger i runs, as a polyline of joints (for drawing, and for knowing what the knife hits)
static int fingerJoints(const HandPose& h, int i, vec3* p) {
    vec3 X = rotY(V(1, 0, 0), -h.yaw), Z = rotY(V(0, 0, 1), -h.yaw), Y = V(0, 1, 0);
    float z = FING_Z[i] * (1 + h.spread);
    p[0] = h.palm + X * 0.038f + Z * z + Y * 0.004f;
    const float seg[3] = { .45f, .3f, .25f };
    float aFlat[3] = { 0.12f, 0.05f, 0.03f }, aClaw[3] = { 0.35f, 1.25f, 1.0f };
    float acc = 0;
    for (int k = 0; k < 3; k++) { acc += lerpf(aClaw[k], aFlat[k], h.flat); vec3 d = X * cosf(acc) - Y * sinf(acc); p[k + 1] = p[k] + d * (FING_L[i] * seg[k]); }
    return 4;
}
static void drawFingerPiece(MB& m, const vec3* p, float from, float to, float r, vec3 skin, bool nail, bool stumpAtFrom, bool stumpAtTo, bool bandage, bool bloody) {
    // walk the polyline between arc lengths [from, to]
    float acc = 0; vec3 prev = p[0]; bool started = false; vec3 a0 = p[0];
    auto at = [&](float s, vec3& dir) { float a = 0; for (int k = 0; k < 3; k++) { float L = len(p[k + 1] - p[k]); if (s <= a + L || k == 2) { dir = norm(p[k + 1] - p[k]); return p[k] + dir * clampf(s - a, 0, L); } a += L; } dir = V(1, 0, 0); return p[3]; };
    (void)acc; (void)prev; (void)started; (void)a0;
    float total = 0; for (int k = 0; k < 3; k++) total += len(p[k + 1] - p[k]);
    to = tmin(to, total); if (to <= from + 1e-4f) return;
    float rr = r * (bandage ? 1.35f : 1.0f); vec3 col = bandage ? V(.93f, .9f, .85f) : skin; int mat = bandage ? M_BANDAGE : M_SKIN;
    int steps = 6; vec3 dir; vec3 last = at(from, dir);
    for (int s = 1; s <= steps; s++) { float u = lerpf(from, to, s / (float)steps); vec3 d2; vec3 q = at(u, d2); float r0 = rr * (1 - 0.12f * ((u - (to - from) / steps) / total)), r1 = rr * (1 - 0.12f * (u / total)); m.tube(last, q, r0, r1, 10, col, mat); m.sphere(q, r1, 8, col, mat); last = q; }
    vec3 dA; vec3 pa = at(from, dA); vec3 dB; vec3 pb = at(to, dB);
    if (!stumpAtFrom) m.sphere(pa, rr, 10, col, mat);
    if (stumpAtFrom) { m.discN(pa - dA * .0002f, -dA, rr * .98f, 14, bloody ? V(.55f, .04f, .04f) : V(.75f, .25f, .25f), M_FLESH, V(.4f, .02f, .02f), .7f); m.discN(pa - dA * .0004f, -dA, rr * .3f, 8, V(.95f, .92f, .85f), M_CERAMIC, V(.9f, .85f, .8f)); }
    if (stumpAtTo) {
        if (bandage) { m.sphere(pb, rr * 1.02f, 10, V(.6f, .1f, .08f), M_BANDAGE); }
        else { m.discN(pb + dB * .0002f, dB, rr * .98f, 14, bloody ? V(.55f, .04f, .04f) : V(.75f, .25f, .25f), M_FLESH, V(.4f, .02f, .02f), .7f); m.discN(pb + dB * .0004f, dB, rr * .3f, 8, V(.95f, .92f, .85f), M_CERAMIC, V(.9f, .85f, .8f)); }
    } else m.sphere(pb, rr, 10, col, mat);
    if (nail && !stumpAtTo && !bandage) {   // the nail sits on the back of the last joint
        vec3 up = V(0, 1, 0); vec3 side = norm(cross(dB, up)); vec3 nu = norm(cross(side, dB)); if (nu.y < 0) nu = -nu;
        vec3 c = pb - dB * (r * 0.9f) + nu * (r * 0.72f); m.ell(c, dB * (r * 1.0f), nu * (r * 0.28f), side * (r * 0.75f), 10, V(.96f, .82f, .78f), M_NAIL);
    }
}
static void drawHand(MB& m, const HandPose& h) {
    vec3 X = rotY(V(1, 0, 0), -h.yaw), Z = rotY(V(0, 0, 1), -h.yaw), Y = V(0, 1, 0);
    vec3 tr = V(sinf(h.t * 37) * .7f, sinf(h.t * 43 + 1) * .5f, sinf(h.t * 31 + 2) * .7f) * (h.tremble * .004f);
    HandPose hp = h; hp.palm = h.palm + tr;
    // palm and back of the hand
    m.ell(hp.palm + Y * .004f, X * .046f, Y * .017f, Z * .043f, 18, h.skin, M_SKIN);
    m.ell(hp.palm + X * .03f + Y * .006f, X * .018f, Y * .013f, Z * .041f, 14, h.skin, M_SKIN);   // knuckles
    // fingers
    for (int i = 0; i < 4; i++) { vec3 p[4]; fingerJoints(hp, i, p); float total = 0; for (int k = 0; k < 3; k++) total += len(p[k + 1] - p[k]);
        float keep = clampf(h.cut[i], 0, 1) * total; bool cut = h.cut[i] < 0.999f;
        if (keep > 0.003f) drawFingerPiece(m, p, 0, keep, FING_R[i], h.skin, true, false, cut, false, true);
        if (cut && h.bandaged) drawFingerPiece(m, p, 0, tmax(keep, 0.012f) + 0.006f, FING_R[i] * 1.02f, h.skin, false, false, true, true, true);
    }
    // thumb, tucked along the side
    vec3 tb = hp.palm + Z * .036f - X * .005f; vec3 td = norm(X * .75f + Z * .45f - Y * .35f);
    vec3 t1 = tb + td * .03f, t2 = t1 + norm(td + X * .5f - Y * .3f) * .025f;
    m.capsule(tb, t1, .0115f, h.skin, M_SKIN, 10); m.capsule(t1, t2, .0105f, h.skin, M_SKIN, 10);
    { vec3 dB = norm(t2 - t1); vec3 side = norm(cross(dB, Y)); vec3 nu = norm(cross(side, dB)); if (nu.y < 0) nu = -nu; m.ell(t2 - dB * .008f + nu * .0075f, dB * .009f, nu * .003f, side * .0075f, 10, V(.96f, .82f, .78f), M_NAIL); }
    // wrist, forearm, sleeve
    vec3 w0 = hp.palm - X * .04f, ad = norm(h.armDir);
    m.tube(w0, w0 + ad * .14f, .026f, .03f, 16, h.skin, M_SKIN); m.sphere(w0, .026f, 12, h.skin, M_SKIN);
    m.tube(w0 + ad * .12f, w0 + ad * .5f, .042f, .05f, 16, h.sleeve, M_CLOTH, true, false);
}

// ---------------------------------------------------------------- the knife (edge at y = e.y, blade along -z from the heel)
static void drawKnife(MB& m, vec3 e, float tiltX, float blood, vec3 skin, vec3 sleeve, bool hand, float cleaver = 0) {
    // the blade outline in (z, y) relative to the edge point under the cursor
    float zt = cleaver > 0.5f ? -0.08f : -0.085f, zh = 0.05f; float hgt = cleaver > 0.5f ? 0.09f : 0.045f;
    vec3 X = V(1, 0, 0), Y = rotX(V(0, 1, 0), tiltX), Z = rotX(V(0, 0, 1), tiltX);
    auto P = [&](float z, float y, float x) { return e + Z * z + Y * y + X * x; };
    const int NS = 10; float th = 0.0012f;
    vec3 steel = V(.82f, .83f, .86f);
    for (int i = 0; i < NS; i++) {
        float u0 = i / (float)NS, u1 = (i + 1) / (float)NS; float z0 = lerpf(zt, zh, u0), z1 = lerpf(zt, zh, u1);
        auto top = [&](float u) { return cleaver > 0.5f ? hgt : hgt * powf(u, 0.55f); };
        auto bot = [&](float u) { return cleaver > 0.5f ? 0.0f : 0.004f * (1 - u) * (1 - u) * 3; };
        for (int sd = -1; sd <= 1; sd += 2) {
            vec3 a = P(z0, bot(u0), th * sd * .3f), b = P(z1, bot(u1), th * sd * .3f), c = P(z1, top(u1), th * sd), d = P(z0, top(u0), th * sd);
            m.quadN(a, b, c, d, X * (float)sd, steel, M_EDGE);
        }
        m.quad(P(z0, top(u0), -th), P(z1, top(u1), -th), P(z1, top(u1), th), P(z0, top(u0), th), steel, M_STEEL);
        if (blood > 0) { float bz = lerpf(zt, zh, u0); float h2 = hashf(i, 3, 5); if (h2 < blood) { for (int sd = -1; sd <= 1; sd += 2) m.quadN(P(z0, bot(u0) + .001f, th * sd * 1.6f), P(z1, bot(u1) + .001f, th * sd * 1.6f), P(z1, top(u1) * (0.3f + 0.5f * h2), th * sd * 1.6f), P(z0, top(u0) * (0.25f + 0.4f * h2), th * sd * 1.6f), X * (float)sd, V(.35f, .02f, .02f), M_BLOOD); } (void)bz; }
    }
    // bolster and handle
    m.obox(P(zh + .006f, hgt * .55f, 0), X * .004f, Y * (hgt * .5f), Z * .006f, steel, M_STEEL);
    vec3 hc = P(zh + .065f, hgt * .55f + .002f, 0);
    m.obox(hc, X * .009f, Y * .012f, Z * .058f, cleaver > 0.5f ? V(.35f, .22f, .12f) : V(.08f, .07f, .07f), cleaver > 0.5f ? M_WOOD : M_CERAMIC);
    for (int k = 0; k < 3; k++) m.ell(hc + Z * (-.035f + k * .03f) + X * .0095f, Y * .003f, Z * .003f, X * .0008f, 6, steel, M_STEEL);
    if (hand) {   // the right hand wrapped round the handle, the arm off to the bottom right
        m.ell(hc + Z * .02f + Y * .004f, X * .035f, Y * .03f, Z * .045f, 16, skin, M_SKIN);
        for (int k = 0; k < 4; k++) m.capsule(hc + Z * (-.02f + k * .018f) + X * (-.012f) + Y * (-.012f), hc + Z * (-.02f + k * .018f) + X * .01f + Y * (-.016f), .0085f, skin, M_SKIN, 8);
        m.capsule(hc + Z * (-.025f) + X * (-.01f) + Y * .015f, hc + Z * (-.045f) + X * (-.004f) + Y * .012f, .009f, skin, M_SKIN, 8);
        vec3 w = hc + Z * .06f + X * .01f + Y * .01f; vec3 ad = norm(V(.55f, .35f, .75f));
        m.tube(w, w + ad * .14f, .027f, .031f, 14, skin, M_SKIN); m.tube(w + ad * .12f, w + ad * .55f, .043f, .05f, 16, sleeve, M_CLOTH, true, false);
    }
}

// ---------------------------------------------------------------- Hanma
struct HanmaPose {
    vec3 pos; float yaw, lean, headYaw, headPitch, headRoll;
    float smile, mouthOpen, wideMouth;       // wideMouth 0..1 stretches the grin past the cheeks
    int eyes;                                // 0 sparkly, 1 hollow black, 2 hollow with red pin-pricks
    float blink, wave, t, horror;
    vec3 handL, handR;                       // world targets for the hands (0 = resting on the counter)
    bool cleaver; float cleaverRaise; bool hatOff; int fingersLeft; bool handFlat;
    float neck;                              // extra neck length; it grows a little every meal once things go wrong
    vec3 headAt; float headAtK;              // pull the head to a point in the world (the neck stretches to reach)
};
static void drawHanma(MB& m, const HanmaPose& h, HandPose* flatHand = 0) {
    const vec3 SKIN = V(.98f, .8f, .68f), DRESS = V(.93f, .42f, .52f), APRON = V(.97f, .96f, .93f), HAIR = V(.38f, .22f, .14f), HAT = V(.98f, .98f, .97f);
    vec3 F = rotY(V(0, 0, 1), -h.yaw), R = rotY(V(1, 0, 0), -h.yaw), U = V(0, 1, 0);
    vec3 base = h.pos;
    // body: a soft pear of a dress with an apron, slightly leaning in
    vec3 Fl = norm(F * cosf(h.lean) + U * 0), Ul = norm(U * cosf(h.lean) + F * sinf(h.lean));
    vec3 hip = base + U * 0.85f, chest = hip + Ul * 0.42f;
    m.ell(hip + Ul * .05f, R * .25f, Ul * .38f, Fl * .2f, 22, DRESS, M_CLOTH);
    m.ell(chest - Ul * .02f, R * .22f, Ul * .2f, Fl * .17f, 20, DRESS, M_CLOTH);
    m.ell(hip + Ul * .12f + Fl * .06f, R * .2f, Ul * .34f, Fl * .16f, 20, APRON, M_CLOTH);
    m.ell(chest + Fl * .07f - Ul * .02f, R * .15f, Ul * .14f, Fl * .12f, 18, APRON, M_CLOTH);
    m.ell(chest + Fl * .175f + Ul * .03f, R * .04f, Ul * .03f, Fl * .015f, 12, V(.93f, .42f, .52f), M_CLOTH);   // a heart pocket
    // neck and head
    // the neck: long necks lean further forward than the body, so the face comes at you
    vec3 neck = chest + Ul * .17f; vec3 nDir = norm(Ul + Fl * (h.neck * 1.6f));
    vec3 hc = neck + nDir * (.17f + h.neck);
    if (h.headAtK > 0) { hc = mix(hc, h.headAt, clampf(h.headAtK, 0, 1)); }   // the head goes where it wants and the neck follows
    vec3 nTop = hc - norm(hc - neck) * .11f; float nLen = len(nTop - neck); nDir = norm(nTop - neck);
    float nr = .045f / (1 + tmax(0.0f, nLen - .06f) * 3);
    m.tube(neck - Ul * .04f, nTop, .05f, nr, 14, SKIN, M_SKIN);
    if (nLen > .1f) for (int k = 1; k < 5; k++) { vec3 p = neck + nDir * (nLen * k / 5); m.tube(p - nDir * .004f, p + nDir * .004f, nr + .004f, nr + .004f, 12, SKIN * .9f, M_SKIN); }   // ridges where it stretched
    vec3 hF = rotY(Fl, -h.headYaw), hR = rotY(R, -h.headYaw); hF = rotX(hF, 0) ; vec3 hU = U;
    { vec3 f2 = norm(hF * cosf(h.headPitch) - hU * sinf(h.headPitch)); hU = norm(cross(f2, hR)) * -1.0f; if (hU.y < 0) hU = -hU; hF = f2; }
    { vec3 r2 = hR * cosf(h.headRoll) + hU * sinf(h.headRoll), u2 = hU * cosf(h.headRoll) - hR * sinf(h.headRoll); hR = r2; hU = u2; }
    const float HR = .13f;
    m.ell(hc, hR * HR, hU * (HR * 1.02f), hF * (HR * .96f), 28, SKIN, M_SKIN);
    // hair: a cap at the back and a bun, bangs swept across
    m.ell(hc + hU * .022f - hF * .025f, hR * (HR * 1.06f), hU * (HR * 1.04f), hF * (HR * .95f), 24, HAIR, M_HAIR);
    m.ell(hc - hF * .12f - hU * .01f, hR * .06f, hU * .06f, hF * .05f, 14, HAIR, M_HAIR);
    m.ell(hc + hU * .085f + hF * .06f + hR * .03f, hR * .085f, hU * .03f, hF * .05f, 14, HAIR, M_HAIR);
    m.ell(hc + hU * .08f + hF * .07f - hR * .06f, hR * .04f, hU * .025f, hF * .04f, 12, HAIR, M_HAIR);
    // the hat
    if (!h.hatOff) { vec3 hb = hc + hU * .09f - hF * .01f; m.tube(hb, hb + hU * .13f, .1f, .105f, 24, HAT, M_CLOTH);
        for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5 + .3f; m.ell(hb + hU * .16f + hR * (cosf(a) * .055f) + hF * (sinf(a) * .055f), hR * .065f, hU * .05f, hF * .065f, 14, HAT, M_CLOTH); }
        m.ell(hb + hU * .19f, hR * .07f, hU * .05f, hF * .07f, 14, HAT, M_CLOTH);
        m.tube(hb + hU * .005f, hb + hU * .035f, .102f, .102f, 24, V(.93f, .42f, .52f), M_CLOTH); }
    // face: everything sits on the sphere's front
    auto onFace = [&](float x, float y, float out) { vec3 d = norm(hR * x + hU * y + hF * sqrtf(tmax(0.0f, 1 - x * x - y * y))); return hc + d * (HR * (1.0f + out)); };
    float hor = h.horror;
    // cheeks
    for (int s = -1; s <= 1; s += 2) { vec3 c = onFace(s * .55f, -.22f, -.04f); vec3 n = norm(c - hc); m.ell(c, hR * .028f, hU * .018f, n * .006f, 12, lerpf(1, .6f, hor) * V(1.0f, .55f, .6f) + V(0, 0, 0), M_SKIN); }
    // nose
    m.ell(onFace(0, -.08f, .0f), hR * .016f, hU * .014f, hF * .016f, 10, SKIN * .97f, M_SKIN);
    // eyes
    for (int s = -1; s <= 1; s += 2) {
        vec3 c = onFace(s * .33f, .1f, -.03f); vec3 n = norm(c - hc);
        float bl = h.eyes == 0 ? clampf(h.blink, 0, 1) : 0;
        if (h.eyes == 0) {
            float ey = .021f * (1 - bl * .9f);
            m.ell(c, hR * .016f, hU * ey, n * .008f, 14, V(.05f, .03f, .03f), M_EYE);
            if (bl < .5f) { m.sphere(c + hR * (-.005f * s) + hU * .007f + n * .007f, .0045f, 8, V(1, 1, 1), M_EMIT); m.sphere(c + hR * (.004f) - hU * .006f + n * .007f, .0022f, 6, V(1, 1, 1), M_EMIT); }
            // brows, raised and happy
            m.tube(onFace(s * .22f, .33f, .02f), onFace(s * .45f, .3f, .02f), .0035f, .003f, 6, HAIR, M_HAIR);
        } else {
            float sz = 1.0f + .4f * hor;
            m.ell(c, hR * (.024f * sz), hU * (.03f * sz), n * .01f, 16, V(0, 0, 0), M_EYE);
            if (h.eyes == 2) { vec3 p = c + n * .011f + hR * (sinf(h.t * 3) * .002f); m.sphere(p, .0028f, 8, V(1, .05f, .02f), M_EMIT); }
            // brows down and in
            m.tube(onFace(s * .18f, .26f, .02f), onFace(s * .45f, .34f, .02f), .0035f, .003f, 6, HAIR * .6f, M_HAIR);
            // dark tear tracks
            if (hor > .5f) for (int k = 0; k < 6; k++) { float y0 = .05f - k * .07f; m.ell(onFace(s * .35f + sinf(k + s) * .01f, y0, -.035f), hR * .006f, hU * .02f, norm(onFace(s * .35f, y0, 0) - hc) * .002f, 6, V(.08f, .02f, .02f), M_BLOOD); }
        }
    }
    // the mouth: a curved line, or open, or a grin with too many teeth
    {
        float w = .32f + .35f * h.wideMouth; int NS = 14; float open = clampf(h.mouthOpen, 0, 1);
        vec3 prev = onFace(-w, -.33f + .1f * h.smile * 1.0f, .0f);
        for (int i = 0; i <= NS; i++) {
            float u = i / (float)NS * 2 - 1; float x = u * w; float y = -.36f + .1f * h.smile * (u * u) - .02f * h.smile;
            vec3 p = onFace(x, y, .005f); if (i > 0 && open < .05f) m.tube(prev, p, .004f, .004f, 6, V(.55f, .12f, .14f), M_SKIN); prev = p;
        }
        if (open >= .05f) {
            int N2 = 16; vec3 mc = onFace(0, -.38f, -.01f); vec3 n = norm(mc - hc);
            for (int i = 0; i < N2; i++) {
                float u0 = i / (float)N2 * 2 - 1, u1 = (i + 1) / (float)N2 * 2 - 1;
                float yt0 = -.34f + .08f * h.smile * u0 * u0, yt1 = -.34f + .08f * h.smile * u1 * u1;
                float yb0 = yt0 - open * .22f * sqrtf(tmax(0.0f, 1 - u0 * u0)) - .01f, yb1 = yt1 - open * .22f * sqrtf(tmax(0.0f, 1 - u1 * u1)) - .01f;
                vec3 a = onFace(u0 * w, yt0, .002f), b = onFace(u1 * w, yt1, .002f), c = onFace(u1 * w, yb1, .002f), d = onFace(u0 * w, yb0, .002f);
                m.quad(a, b, c, d, V(.18f, .02f, .03f), M_EYE);
                if (hor > .3f) {   // teeth, top and bottom
                    float tw = .045f; vec3 ta = onFace(u0 * w, yt0, .004f), tb2 = onFace(u1 * w, yt1, .004f); vec3 tc = onFace((u0 + u1) * .5f * w, yt0 - tw, .004f);
                    m.tri(ta, tb2, tc, V(.95f, .92f, .82f), M_CERAMIC);
                    vec3 ba = onFace(u0 * w, yb0, .004f), bb = onFace(u1 * w, yb1, .004f), bc = onFace((u0 + u1) * .5f * w, yb0 + tw, .004f); m.tri(ba, bb, bc, V(.9f, .86f, .74f), M_CERAMIC);
                }
            }
            (void)n;
        }
    }
    // arms: shoulder -> elbow -> hand, hands are soft mitts unless one is laid flat on the board
    vec3 sh[2] = { chest + R * .2f + Ul * .1f, chest - R * .2f + Ul * .1f };   // 0 = her left (our right)
    vec3 tgt[2] = { h.handL, h.handR };
    for (int s = 0; s < 2; s++) {
        vec3 hand = tgt[s];
        if (s == 1 && h.wave > 0) hand = hc - R * .32f + U * (.05f + .04f * sinf(h.t * 9)) + F * .1f + R * (.05f * sinf(h.t * 9));
        vec3 mid = (sh[s] + hand) * .5f + (s ? -R : R) * .1f - U * .1f;
        m.tube(sh[s], mid, .05f, .045f, 14, DRESS, M_CLOTH); m.sphere(sh[s], .055f, 12, DRESS, M_CLOTH);
        m.tube(mid, hand, .038f, .03f, 14, SKIN, M_SKIN); m.sphere(mid, .04f, 12, SKIN, M_SKIN);
        if (s == 0 && h.handFlat && flatHand) drawHand(m, *flatHand);
        else m.ell(hand, R * .04f, U * .032f, F * .05f, 14, SKIN, M_SKIN);
        if (s == 1 && h.cleaver) {   // a cleaver held high
            vec3 hd = hand + U * .02f; vec3 bl = hd + U * .03f + F * (.05f - .05f * h.cleaverRaise);
            m.obox(hd + F * .0f, R * .012f, U * .015f, F * .06f, V(.35f, .22f, .12f), M_WOOD);
            m.obox(bl + F * .1f + U * .04f, R * .0025f, U * .055f, F * .085f, V(.8f, .8f, .82f), M_EDGE);
        }
    }
}

// ---------------------------------------------------------------- food: a solid of revolution along x, chopped into pieces
enum FoodKind { F_CUCUMBER, F_TOMATO, F_CARROT, F_ONION, F_COUNT };
struct FoodDef { float x0, x1, rMax; vec3 skin, capOut, capMid, capIn; };
static FoodDef foodDef(int k) {
    FoodDef d;
    if (k == F_CUCUMBER) { d.x0 = -0.11f; d.x1 = 0.13f; d.rMax = .022f; d.skin = V(.16f, .38f, .12f); d.capOut = V(.38f, .6f, .25f); d.capMid = V(.78f, .9f, .6f); d.capIn = V(.9f, .94f, .72f); }
    else if (k == F_TOMATO) { d.x0 = -0.034f; d.x1 = 0.034f; d.rMax = .034f; d.skin = V(.86f, .12f, .08f); d.capOut = V(.9f, .2f, .14f); d.capMid = V(.98f, .55f, .3f); d.capIn = V(.92f, .3f, .2f); }
    else if (k == F_CARROT) { d.x0 = -0.12f; d.x1 = 0.12f; d.rMax = .02f; d.skin = V(.95f, .45f, .08f); d.capOut = V(.98f, .55f, .15f); d.capMid = V(.99f, .62f, .2f); d.capIn = V(.96f, .72f, .3f); }
    else { d.x0 = -0.042f; d.x1 = 0.042f; d.rMax = .042f; d.skin = V(.82f, .6f, .3f); d.capOut = V(.85f, .7f, .45f); d.capMid = V(.96f, .94f, .88f); d.capIn = V(.92f, .9f, .82f); }
    return d;
}
static float foodR(int k, float x) {   // x relative to the food's centre
    FoodDef d = foodDef(k); float u = (x - d.x0) / (d.x1 - d.x0); if (u <= 0 || u >= 1) return 0;
    if (k == F_CUCUMBER) { float e = fabsf(u * 2 - 1); return d.rMax * powf(tmax(0.0f, 1 - powf(e, 6)), 0.22f); }
    if (k == F_TOMATO || k == F_ONION) { float e = u * 2 - 1; return d.rMax * sqrtf(tmax(0.0f, 1 - e * e)) * (k == F_ONION ? 1.0f : 1.0f); }
    // carrot: a thick rounded shoulder at the left tapering to a point
    float shoulder = powf(tmax(0.0f, 1 - powf(tmax(0.0f, 1 - u * 12), 2)), 0.5f);
    return d.rMax * (1 - 0.8f * u) * shoulder * (1 - powf(tmax(0.0f, u - 0.96f) / 0.04f, 2) * .9f);
}
// one piece [a, b] (food-local x), centred at c; caps where it was cut
static void drawFoodPiece(MB& m, int k, vec3 c, float a, float b, bool cutA, bool cutB, float roll, float squashY = 1.0f) {
    FoodDef d = foodDef(k); int seg = 20; int steps = tmax(2, (int)((b - a) / 0.006f));
    auto ring = [&](float x, float ang) { float r = foodR(k, x); return c + V(x, sinf(ang) * r * squashY, cosf(ang) * r); };
    auto nrm = [&](float x, float ang) { float e = 0.0015f; float dr = (foodR(k, x + e) - foodR(k, x - e)) / (2 * e); return norm(V(-dr, sinf(ang), cosf(ang))); };
    for (int i = 0; i < steps; i++) { float x0 = lerpf(a, b, i / (float)steps), x1 = lerpf(a, b, (i + 1) / (float)steps);
        for (int j = 0; j < seg; j++) { float a0 = j * 2 * PI / seg + roll, a1 = (j + 1) * 2 * PI / seg + roll;
            vec3 col = d.skin; if (k == F_CUCUMBER && (j % 4 == 0)) col = d.skin * 1.25f; if (k == F_CARROT && ((int)(x0 * 400) % 7 == 0)) col = d.skin * .85f;
            m.v(ring(x0, a0), nrm(x0, a0), col, M_VEG); m.v(ring(x1, a0), nrm(x1, a0), col, M_VEG); m.v(ring(x1, a1), nrm(x1, a1), col, M_VEG);
            m.v(ring(x0, a0), nrm(x0, a0), col, M_VEG); m.v(ring(x1, a1), nrm(x1, a1), col, M_VEG); m.v(ring(x0, a1), nrm(x0, a1), col, M_VEG); } }
    for (int e = 0; e < 2; e++) { bool cut = e ? cutB : cutA; if (!cut) continue; float x = e ? b : a; float r = foodR(k, x); if (r < 1e-4f) continue; vec3 n = e ? V(1, 0, 0) : V(-1, 0, 0);
        vec3 cc = c + V(x, 0, 0);
        for (int j = 0; j < seg; j++) { float a0 = j * 2 * PI / seg + roll, a1 = (j + 1) * 2 * PI / seg + roll;
            auto P = [&](float rf, float ang) { return cc + V(0, sinf(ang) * r * rf * squashY, cosf(ang) * r * rf); };
            const float RF[4] = { 0, .45f, .85f, 1.0f }; vec3 CC[3] = { d.capIn, d.capMid, d.capOut };
            if (k == F_ONION) { CC[0] = d.capIn; CC[1] = (j % 2) ? d.capMid : d.capIn * .95f; }
            for (int q = 0; q < 3; q++) { vec3 col = CC[q]; if (k == F_TOMATO && q == 1 && (j % 5) < 2) col = V(.95f, .85f, .4f); if (k == F_CUCUMBER && q == 1 && (j % 3) == 0) col = V(.95f, .97f, .85f);
                if (q == 0) { m.v(cc, n, col, M_VEG); m.v(P(RF[1], e ? a0 : a1), n, col, M_VEG); m.v(P(RF[1], e ? a1 : a0), n, col, M_VEG); }
                else { vec3 p0 = P(RF[q], a0), p1 = P(RF[q], a1), p2 = P(RF[q + 1], a1), p3 = P(RF[q + 1], a0); m.quadN(p0, p1, p2, p3, n, col, M_VEG); } }
            if (k == F_ONION) for (int rr = 1; rr < 5; rr++) { float rf = rr / 5.0f; m.quadN(P(rf, a0) + n * .0003f, P(rf, a1) + n * .0003f, P(rf + .02f, a1) + n * .0003f, P(rf + .02f, a0) + n * .0003f, n, V(.8f, .78f, .65f), M_VEG); }
        }
    }
    // a little green crown on the tomato, a leafy stub on the carrot
    if (k == F_TOMATO && !cutA && a <= d.x0 + .001f) { vec3 tc = c + V(d.x0 + .002f, 0, 0); for (int s = 0; s < 5; s++) { float ang = s * 2 * PI / 5; m.tube(tc, tc + V(-.004f, sinf(ang) * .012f, cosf(ang) * .012f), .003f, .001f, 5, V(.2f, .5f, .15f), M_VEG); } }
    if (k == F_CARROT && !cutA && a <= d.x0 + .001f) { vec3 tc = c + V(d.x0, 0, 0); for (int s = 0; s < 3; s++) m.tube(tc, tc + V(-.03f, .01f * (s - 1), .012f * (s - 1)), .004f, .002f, 6, V(.25f, .55f, .15f), M_VEG); }
}
