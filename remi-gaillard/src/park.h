// park.h - the second level: a small caged pitch in a park. 16 by 26 m of turf, a tall mesh fence on three sides, wooden terrace
// seats on the fourth with a path and a grassy slope behind them, and trees all around. Same rules as yard.h: only basic shapes.
#pragma once
#include "yard.h"

struct Tree { float x, y, z, h, r; int seed; bool solid; };      // h: middle of the crown above the foot, r: how wide it is
static const Tree TREES[] = {
    { 15.6f, 1.45f, 2.5f, 7.6f, 5.4f, 3, true }, { 17.6f, 1.75f, -9.5f, 6.4f, 4.2f, 9, true },      // on the slope, hanging over the seats
    { -12.4f, 0, -3.5f, 6.8f, 4.4f, 5, false }, { -13.5f, 0, 8.5f, 6.0f, 3.6f, 11, false }, { -14.5f, 0, -14.0f, 7.4f, 4.4f, 21, false },
    { -3.5f, 0, 21.0f, 7.5f, 4.8f, 31, false }, { 7.5f, 0, 22.5f, 8.2f, 5.0f, 41, false }, { 13.5f, 0, -21.5f, 7.6f, 4.8f, 51, false }, { -13.5f, 0, -30.0f, 7.0f, 4.4f, 61, false }, { 14.0f, 0, -36.0f, 8.0f, 5.0f, 71, false },
    { -24.0f, 0, 2.0f, 8.5f, 5.0f, 81, false }, { -26.0f, 0, -12.0f, 9.0f, 5.4f, 91, false }, { 25.0f, 0, 9.0f, 9.0f, 5.6f, 101, false }, { 26.0f, 0, -5.0f, 8.6f, 5.4f, 111, false }, { -6.0f, 0, -50.0f, 9.0f, 5.6f, 121, false }, { 6.5f, 0, -52.0f, 8.4f, 5.4f, 131, false } };
static const int NTREES = sizeof TREES / sizeof TREES[0], NBLOBS = 8;

struct Park {
    static constexpr float X = 8, Z = 13, FX = -8.8f, FZ = 14.4f, FH = 4.8f, SEAT = 8.6f, STEP = 0.38f, DEEP = 0.76f, BACK = 19.1f;      // the lines, the fence, the seats, the hedge
    static int surfAt(double, double) { return SF_GRASS; }
    static void blob(const Tree& t, int i, vec3& c, float& r) {
        c = V(t.x, t.y + t.h, t.z); if (i == 0) { c.y += t.r * 0.40f; r = t.r * 0.62f; return; }
        float a = i * 2 * PI / (NBLOBS - 1) + hashf(t.seed, i, 1) * 0.6f, k = 0.52f + 0.16f * hashf(t.seed, i, 2); c += V(cosf(a) * k, (hashf(t.seed, i, 3) - 0.6f) * 0.55f, sinf(a) * k) * t.r; r = t.r * (0.40f + 0.12f * hashf(t.seed, i, 4));
    }
    static void goal(Phys& W, int s) {
        const vec3 white = V(0.93f, 0.93f, 0.90f); const float w = 1.5f, h = 2.0f, z = s * (Z + 0.05f), d = 0.95f, r = 0.045f;
        Yard::hide(Yard::addPost(W, V(-w, 0, z), V(-w, h, z), r, SF_METAL, white)); Yard::hide(Yard::addPost(W, V(w, 0, z), V(w, h, z), r, SF_METAL, white)); Yard::hide(Yard::addPost(W, V(-w, h, z), V(w, h, z), r, SF_METAL, white));
        if (s < 0) for (int i = 0; i < 3; i++) { float x = -w + 0.25f + i * 1.0f; Shape& b = Yard::addPost(W, V(x, h, z), V(x + 0.5f, h, z), r + 0.0025f, SF_METAL, i & 1 ? V(0.16f, 0.55f, 0.28f) : V(0.82f, 0.22f, 0.16f)); b.solid = b.shadow = false; }
        Yard::goalNet(W, w, h, z, s, d, 0.025f, white, s * (FZ - 0.05f));
    }
    static void build(Phys& W) {
        W.net.clear(); W.shapes.clear(); W.groundAt = surfAt; const vec3 steel = V(0.72f, 0.75f, 0.76f), kerb = V(0.60f, 0.59f, 0.55f), seat = V(0.74f, 0.41f, 0.25f), leaf = V(0.24f, 0.43f, 0.16f);
        goal(W, -1); goal(W, 1); const float EX = SEAT + 3 * DEEP, mx = (FX + EX) / 2, hx = (EX - FX) / 2;
        // the fence: what the ball hits is a thin sheet, what is drawn is wire (see mesh)
        for (int s = -1; s <= 1; s += 2) { Shape& f = Yard::addBox(W, V(mx, FH / 2, s * FZ), V(hx, FH / 2, 0.02f), SF_FENCE, steel, -1); f.shadow = false; Yard::addBox(W, V(mx, 0.15f, s * (FZ + 0.02f)), V(hx, 0.15f, 0.12f), SF_CONCRETE, kerb, M_SPECK, 1);
            Yard::addPost(W, V(FX, FH, s * FZ), V(EX, FH, s * FZ), 0.035f, SF_METAL, steel); for (int i = 0; i <= 8; i++) { float x = FX + (EX - FX) * i / 8; Yard::addPost(W, V(x, 0, s * (FZ + 0.06f)), V(x, FH, s * (FZ + 0.06f)), 0.045f, SF_METAL, steel); } }
        { Shape& f = Yard::addBox(W, V(FX, FH / 2, 0), V(0.02f, FH / 2, FZ), SF_FENCE, steel, -1); f.shadow = false; Yard::addBox(W, V(FX - 0.02f, 0.15f, 0), V(0.12f, 0.15f, FZ), SF_CONCRETE, kerb, M_SPECK, 1); Yard::addPost(W, V(FX, FH, -FZ), V(FX, FH, FZ), 0.035f, SF_METAL, steel); for (int i = 1; i < 12; i++) { float z = -FZ + 2 * FZ * i / 12; Yard::addPost(W, V(FX - 0.06f, 0, z), V(FX - 0.06f, FH, z), 0.045f, SF_METAL, steel); } }
        // three rows of seats, the path behind them, the slope
        for (int i = 0; i < 3; i++) { float h = STEP * (i + 1); Yard::addBox(W, V(SEAT + DEEP * (i + 0.5f), h / 2, 0), V(DEEP / 2, h / 2, FZ - 0.1f), SF_WOOD, seat * (1 - 0.07f * i), M_PLANKS, 0.5f); }
        const float top = STEP * 3, P0 = EX, P1 = 13.5f, A = 0.17f, L = (BACK - P1) / 2 / cosf(A); Yard::addBox(W, V((P0 + P1) / 2, top / 2, 0), V((P1 - P0) / 2, top / 2, FZ - 0.1f), SF_CONCRETE, V(0.64f, 0.57f, 0.46f), M_SPECK);
        Yard::addBox(W, V(P1 + L * cosf(A) + 0.5f * sinf(A), top + L * sinf(A) - 0.5f * cosf(A), 0), V(FZ - 0.1f, 0.5f, L), SF_GRASS, V(0.32f, 0.46f, 0.20f), M_LAWN, 1, A, -PI / 2);
        for (int s = -1; s <= 1; s += 2) { Yard::addBox(W, V((P0 + P1) / 2, 1.4f, s * (FZ + 0.3f)), V((P1 - P0) / 2, 1.4f, 0.4f), SF_HEDGE, leaf, M_LEAF); Yard::addBox(W, V((P1 + BACK) / 2 + 0.4f, 1.9f, s * (FZ + 0.3f)), V((BACK - P1) / 2 + 0.4f, 1.9f, 0.4f), SF_HEDGE, leaf * 0.92f, M_LEAF); }
        Yard::addBox(W, V(BACK + 0.4f, 1.9f, 0), V(0.4f, 1.9f, FZ + 0.7f), SF_HEDGE, leaf, M_LEAF);
        // what people left on the seats
        const struct { float x, z, w, h, d; vec3 c; } BAG[] = { { 9.75f, 7.2f, 0.17f, 0.20f, 0.12f, V(0.76f, 0.60f, 0.38f) }, { 10.5f, 6.5f, 0.15f, 0.19f, 0.20f, V(0.18f, 0.20f, 0.27f) }, { 10.5f, -1.2f, 0.14f, 0.17f, 0.22f, V(0.16f, 0.36f, 0.62f) }, { 9.75f, -4.4f, 0.16f, 0.12f, 0.26f, V(0.15f, 0.15f, 0.16f) }, { 10.5f, -8.0f, 0.15f, 0.19f, 0.16f, V(0.80f, 0.42f, 0.14f) } };
        for (auto& b : BAG) { float y = b.x > 10.2f ? STEP * 3 : STEP * 2; Yard::addBox(W, V(b.x, y + b.h, b.z), V(b.w, b.h, b.d), SF_BODY, b.c, M_FLAT, 1, 0, hashf((int)(b.z * 10), 1, 2) * 0.8f); }
        Yard::addPost(W, V(9.7f, STEP * 2 + 0.035f, -3.7f), V(9.7f, STEP * 2 + 0.2f, -3.7f), 0.035f, SF_BODY, V(0.55f, 0.75f, 0.85f));
        for (const Tree& t : TREES) if (t.solid) Yard::addPost(W, V(t.x, t.y - 0.4f, t.z), V(t.x, t.y + t.h * 0.75f, t.z), 0.26f, SF_WOOD, V(0.34f, 0.26f, 0.20f));
    }
    // flat ground in squares of about `step`, uv = place in the world, w = which picture is painted on it
    static void slab(Mesh& o, float x0, float z0, float x1, float z1, vec3 c, int m, float step, float w = 0) {
        int nx = (int)ceilf((x1 - x0) / step - 0.01f), nz = (int)ceilf((z1 - z0) / step - 0.01f); for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { float a = x0 + (x1 - x0) * i / nx, b = x0 + (x1 - x0) * (i + 1) / nx, d = z0 + (z1 - z0) * j / nz, e = z0 + (z1 - z0) * (j + 1) / nz; const float q[6][2] = { { a, d }, { b, d }, { b, e }, { a, d }, { b, e }, { a, e } }; for (auto& k : q) o.push_back(vtx(V(k[0], 0, k[1]), V(k[0], k[1], w), c, m, V(0, 1, 0))); }
    }
    static void wire(Mesh& o, vec3 a, vec3 b, float h, vec3 n, vec3 col) { const int N = tmax(1, (int)(len(b - a) / 3)); for (int i = 0; i < N; i++) { vec3 p = mix(a, b, i / (float)N), q = mix(a, b, (i + 1) / (float)N), up = V(0, h, 0); quad(o, p, q, q + up, p + up, n, col, M_FENCE, floorf(len(q - p) * 2.5f + 0.5f), h * 5); } }
    // our own fence: the same wire in small pieces between the posts, so that a ball can shake it. uv.z: how far a spot can give (world.vert)
    static void panels(Mesh& o, vec3 a, vec3 b, float h, vec3 n, vec3 col, int spans) {
        const int NU = 8, NV = 12; const float cells = floorf(len(b - a) / spans * 2.5f + 0.5f); for (int s = 0; s < spans; s++) for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
            auto P = [&](int di, int dj) { float u = (i + di) / (float)NU, v = (j + dj) / (float)NV, g = tmin(1.0f, 5.2f * u * (1 - u)) * tmin(1.0f, 6.0f * v * (1 - v)); return vtx(mix(a, b, (s + u) / spans) + V(0, h * v, 0), V(u * cells, h * 5 * v, g), col, M_FENCE, n); };
            Vtx A = P(0, 0), B = P(1, 0), C = P(1, 1), E = P(0, 1); o.push_back(A); o.push_back(B); o.push_back(C); o.push_back(A); o.push_back(C); o.push_back(E); }
    }
    static void mesh(const Phys& W, Mesh& o) {
        const vec3 I[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }, turf = V(0.25f, 0.50f, 0.22f), red = V(0.68f, 0.31f, 0.25f), lawn = V(0.38f, 0.49f, 0.24f), steel = V(0.72f, 0.75f, 0.76f); const float A = -FX, B = FZ, C0 = -44;
        slab(o, -A, -B, SEAT, B, turf, M_PARK, 1.6f, 0); slab(o, -A, C0, A, -B, red, M_PARK, 2, 1);      // our pitch, and the red court next door
        slab(o, -60, C0, -A, 60, lawn, M_LAWN, 3); slab(o, A, C0, 60, -B, lawn, M_LAWN, 3); slab(o, SEAT, -B, 60, B, lawn, M_LAWN, 3); slab(o, -A, B, 60, 60, lawn, M_LAWN, 3); slab(o, -60, -60, 60, C0, lawn, M_LAWN, 3);
        for (int z = -400; z < 400; z += 20) for (int x = -400; x < 400; x += 20) if (x < -60 || x >= 60 || z < -60 || z >= 60) { float a = (float)x, b = (float)z; quad(o, V(a, 0, b), V(a + 20, 0, b), V(a + 20, 0, b + 20), V(a, 0, b + 20), V(0, 1, 0), lawn, M_LAWN); }
        Yard::shapes(W, o); for (int s = -1; s <= 1; s += 2) Yard::frame(o, 1.5f, 2.0f, s * (Z + 0.05f), s, 0.95f, 0.045f, 0.025f, V(0.95f, 0.95f, 0.93f));
        const float EX = SEAT + 3 * DEEP; panels(o, V(FX, 0.3f, -FZ), V(EX, 0.3f, -FZ), FH - 0.3f, V(0, 0, 1), steel, 8); panels(o, V(FX, 0.3f, FZ), V(EX, 0.3f, FZ), FH - 0.3f, V(0, 0, -1), steel, 8); panels(o, V(FX, 0.3f, -FZ), V(FX, 0.3f, FZ), FH - 0.3f, V(1, 0, 0), steel, 12);
        // the red court: its own fence and a red goal
        wire(o, V(-A, 0, C0), V(A, 0, C0), FH, V(0, 0, 1), steel); for (int s = -1; s <= 1; s += 2) { wire(o, V(s * A, 0, C0), V(s * A, 0, -FZ - 0.2f), FH, V((float)-s, 0, 0), steel); for (int i = 0; i < 11; i++) { float z = C0 + i * 2.7f; tube(o, V(s * A, 0, z), V(s * A, FH, z), 0.05f, 0.05f, steel, 5); } }
        { const float z = -42.4f; const vec3 r = V(0.80f, 0.20f, 0.16f); Yard::frame(o, 1.5f, 2.0f, z, -1, 0.95f, 0.045f, 0.025f, r); }
        // wooden huts behind the fence
        const struct { float x, z, w, d; } HUT[] = { { -19, -9, 2.2f, 3.4f }, { -18, 3, 2, 2.6f }, { -20, 14, 2.4f, 3 } }; for (auto& h : HUT) { box(o, V(h.x, 1.25f, h.z), I, V(h.w, 1.25f, h.d), V(0.68f, 0.37f, 0.21f), M_PLANKS, 3); box(o, V(h.x, 2.6f, h.z), I, V(h.w + 0.35f, 0.1f, h.d + 0.35f), V(0.30f, 0.30f, 0.32f)); box(o, V(h.x + h.w, 1.0f, h.z + 0.5f), I, V(0.04f, 1.0f, 0.5f), V(0.36f, 0.20f, 0.13f)); }
        // bushes against the outside of the fence
        for (int i = 0; i < 11; i++) { float z = -13 + i * 2.6f, r = 0.7f + 0.5f * hashf(i, 7, 1); if (i == 4 || i == 8) continue; vec3 c = V(FX - 1.5f, r * 0.7f, z); leaves(o, c, r, i); if (i % 3 == 0) leaves(o, c + V(0.1f, 1.3f, 0.2f), r * 0.8f, i + 50); }
        for (int i = 0; i < 6; i++) { float r = 0.9f + 0.5f * hashf(i, 8, 1); leaves(o, V(-7.5f + i * 3.2f, r * 0.7f, FZ + 1.9f), r, i + 20); }
        for (const Tree& t : TREES) { const vec3 bark = V(0.36f, 0.28f, 0.21f), f = V(t.x, t.y - 0.3f, t.z), k = V(t.x, t.y + t.h * 0.62f, t.z); tube(o, f, k, 0.10f + t.r * 0.050f, 0.05f + t.r * 0.030f, bark, 7); for (int i = 0; i < NBLOBS; i++) { vec3 c; float r; blob(t, i, c, r); if (i % 2 == 0) tube(o, k - V(0, 0.4f, 0), c, 0.03f + t.r * 0.020f, 0.04f, bark, 5, M_FLAT, false); leaves(o, c, r, t.seed + i, t.solid ? 0.80f : 1); } }
        u32 r = 21; for (int i = 0; i < 58; i++) { float a = i * 2 * PI / 58, d = 50 + rnd01(r) * 22, R = 5 + rnd01(r) * 4; leaves(o, V(cosf(a) * d, R * 0.75f, sinf(a) * d - 6), R, i + 300, 1, 0.75f); }      // the rest of the park
    }
};

// ------------------------------------------------------------------ the two levels
struct Light { vec3 sun, col, top, hor; float sky, x, z, half; };      // the sun, the sky, and the middle and half size of what the shadow map covers
static Light lightOf(int level) { Light y = { V(-0.45f, 0.78f, 0.35f), V(3.05f, 2.85f, 2.45f), V(0.20f, 0.44f, 0.80f), V(0.70f, 0.82f, 0.92f), 0.95f, 0, 0, 88 }, p = { V(0.50f, 0.66f, 0.42f), V(3.30f, 3.00f, 2.40f), V(0.13f, 0.38f, 0.82f), V(0.62f, 0.79f, 0.94f), 0.92f, 4, -1, 27 }; return level ? p : y; }
static void turfOf(int level, std::vector<TurfPatch>& o) {      // where blades grow
    o.clear(); if (!level) { o.push_back({ -34, -50, 34, 50, 0, 0, 0 }); return; } const float e = Park::SEAT, z = Park::FZ;
    o.push_back({ Park::FX, -z, e, z, 0, 0, 1 }); o.push_back({ 13.5f, -z + 0.12f, Park::BACK, z - 0.12f, 1.14f, tanf(0.17f), 2 }); o.push_back({ -17, -16, Park::FX - 0.15f, 18, 0, 0, 2 }); o.push_back({ Park::FX - 0.15f, z + 0.15f, 19, 22, 0, 0, 2 });
}
static const char* LEVELS[] = { "TRAINING GROUND", "PARK FIELD" }; static const int NLEVELS = 2;
struct Bounds { float x0, z0, x1, z1; };      // where the ball belongs
static Bounds boundsOf(int level) { Bounds y = { -YARD_X, -YARD_Z, YARD_X, YARD_Z }, p = { Park::FX, -Park::FZ, Park::BACK, Park::FZ }; return level ? p : y; }
