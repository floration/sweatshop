// world.h - the land, the trail, where every tree stands, and the static shapes they are drawn with.
#pragma once
#include "levels.h"
#include "render.h"

struct Range { u32 first = 0, count = 0; };
struct Assets {
    Mesh all; Range trunk[SP_COUNT][3], wood[SP_COUNT][2][3], leaf[SP_COUNT][2][3], rock[4], fern[3], grass[2], axe, haft[4], glove, tube, chip, stake, ribbon, stone, ground;
    static constexpr float HAFTS[4] = { 0.42f, 0.60f, 0.75f, 0.90f };
    Range put(const Mesh& m) { Range r; r.first = (u32)all.size(); r.count = (u32)m.size(); all.insert(all.end(), m.begin(), m.end()); return r; }
    void build() {
        for (int s = 0; s < SP_COUNT; s++) for (int l = 0; l < 3; l++) { Mesh t; trunkUnit(s, l, t); trunk[s][l] = put(t); for (int v = 0; v < 2; v++) { Mesh w, f; crown(s, s * 10 + v + 1, l, w, f); wood[s][v][l] = put(w); leaf[s][v][l] = put(f); } }
        for (int i = 0; i < 4; i++) { Mesh m; ::rock(m, 5 + i * 13); rock[i] = put(m); } for (int i = 0; i < 3; i++) { Mesh m; fernMesh(m, 77 + i); fern[i] = put(m); } for (int i = 0; i < 2; i++) { Mesh m; grassMesh(m, 31 + i); grass[i] = put(m); }
        { Mesh m; axeHead(m); axe = put(m); } for (int i = 0; i < 4; i++) { Mesh m; axeHaft(m, HAFTS[i]); haft[i] = put(m); } { Mesh m; ::glove(m); glove = put(m); } { Mesh m; tubeUnit(m, 14, M_PLAID, V(1, 1, 1)); tube = put(m); } { Mesh m; chipMesh(m); chip = put(m); }
        { Mesh m; boxMesh(m, V(-0.035f, -0.3f, -0.035f), V(0.035f, 1.35f, 0.035f), mcol(0.88f, 0.42f, 0.12f, M_PAINT)); boxMesh(m, V(-0.037f, 1.05f, -0.037f), V(0.037f, 1.17f, 0.037f), mcol(0.95f, 0.93f, 0.88f, M_PAINT)); stake = put(m); }
        { Mesh m; boxMesh(m, V(-0.035f, -0.012f, -0.09f), V(0.035f, 0.012f, 0.09f), mcol(0.38f, 0.40f, 0.42f, M_ROCK)); stone = put(m); }
    }
};

struct WTree { TreeDef d; vec3 p; float yaw; int var; int job; float ang, om, dir; u8 st; int live; };   // st: 0 standing, 1 knocked over and falling, 2 lying
struct Prop { vec3 p; float s, yaw; int kind; };

struct World {
    static constexpr float CELL = 1.5f, X0 = -120, Z0 = -60, X1 = 120, Z1 = 510; int gw = 0, gh = 0; std::vector<float> hm; std::vector<WTree> trees; std::vector<Prop> rocks, logs; int jobTree[NJOB]; vec3 stakeP[NJOB]; std::vector<std::vector<int>> grid;
    static float trailX(float z) { return 13 * sinf(z * 0.021f) + 5 * sinf(z * 0.049f + 1); }
    static float rawH(float x, float z) { return (fbm2(x * 0.013f + 9, z * 0.013f, 3) - 0.47f) * 17 + (fbm2(x * 0.06f, z * 0.06f, 7) - 0.47f) * 1.6f; }
    float trailD(float x, float z) const { return fabsf(x - trailX(z)); }
    static float zoneH(int sp, float D) { static const float mx[SP_COUNT] = { 18, 22, 27, 30, 25, 66, 70, 98 }, k[SP_COUNT] = { 0.16f, 0.20f, 0.30f, 0.32f, 0.40f, 0.85f, 1.0f, 1.5f }; return mx[sp] * (1 - expf(-D / k[sp])); }
    float ground(float x, float z) const {
        float u = clampf((x - X0) / CELL, 0, gw - 1.001f), v = clampf((z - Z0) / CELL, 0, gh - 1.001f); int i = (int)u, j = (int)v; u -= i; v -= j; const float* h = &hm[(size_t)j * gw + i];
        return lerpf(lerpf(h[0], h[1], u), lerpf(h[gw], h[gw + 1], u), v);
    }
    vec3 jobPos(int j) const { const Job& J = jobs()[j]; float x = trailX(J.z) + J.side; return V(x, 0, J.z); }
    void build(Assets& as) {
        gw = (int)((X1 - X0) / CELL) + 1; gh = (int)((Z1 - Z0) / CELL) + 1; hm.resize((size_t)gw * gh);
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
            float x = X0 + i * CELL, z = Z0 + j * CELL, h = rawH(x, z), tx = trailX(z), k = smooth(1.5f, 11, fabsf(x - tx)); h = lerpf(rawH(tx, z) * 0.75f, h, k); h -= 0.10f * (1 - smooth(0.6f, 2.2f, fabsf(x - tx)));
            for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); float d = hypotf(x - c.x, z - c.z), r = 3.2f + jobs()[q].t.D * 1.5f; if (d < r + 9) h = lerpf(rawH(trailX(c.z), c.z) * 0.75f + 0.1f, h, smooth(r, r + 9, d)); } hm[(size_t)j * gw + i] = h;
        }
        // where a marked tree is meant to fall the ground runs even, so the trunk can lie down
        for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); float a = jobs()[q].stake * DEG, cx = cosf(a), cz = sinf(a), L = jobs()[q].t.H * 1.06f, y0 = ground(c.x, c.z), y1 = ground(c.x + cx * L, c.z + cz * L), wd = 2 + jobs()[q].t.D * 1.6f + L * 0.04f; y1 = y0 + clampf(y1 - y0, -0.05f * L, 0.05f * L);
            for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) { float dx = X0 + i * CELL - c.x, dz = Z0 + j * CELL - c.z, s = dx * cx + dz * cz, e = fabsf(dx * cz - dz * cx), o = tmax(tmax(-s, s - L), 0.0f), d = sqrtf(e * e + o * o); if (d > wd + 13) continue; float& h = hm[(size_t)j * gw + i]; h = lerpf(lerpf(y0, y1, clampf(s / L, 0, 1)), h, smooth(wd, wd + 13, d)); } }
        Mesh g; auto P = [&](int i, int j) { float x = X0 + i * CELL, z = Z0 + j * CELL; auto H = [&](int a, int b) { return hm[(size_t)clampi(b, 0, gh - 1) * gw + clampi(a, 0, gw - 1)]; }; vec3 n = norm(V(H(i - 1, j) - H(i + 1, j), 2 * CELL, H(i, j - 1) - H(i, j + 1))); float d = trailD(x, z), t = 1 - smooth(0.4f, 2.3f, d); for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); float e = hypotf(x - c.x, z - c.z); t = tmax(t, 0.62f * (1 - smooth(1.5f + jobs()[q].t.D, 4.5f + jobs()[q].t.D, e))); } return vt(V(x, H(i, j), z), n, t, 0, mcol(1, 1, 1, M_GROUND)); };
        for (int j = 0; j + 1 < gh; j++) for (int i = 0; i + 1 < gw; i++) quad(g, P(i, j), P(i, j + 1), P(i + 1, j + 1), P(i + 1, j)); as.ground = as.put(g);
        // the marked trees first, everything else keeps out of their way
        for (int q = 0; q < NJOB; q++) { WTree t = {}; t.d = jobs()[q].t; t.p = jobPos(q); t.p.y = ground(t.p.x, t.p.z); t.job = q; t.live = -1; t.var = q & 1; jobTree[q] = (int)trees.size(); trees.push_back(t); float a = jobs()[q].stake * DEG, l = tmin(t.d.H * 0.62f, 24.0f) ; stakeP[q] = t.p + V(cosf(a) * l, 0, sinf(a) * l); stakeP[q].y = ground(stakeP[q].x, stakeP[q].z); }
        const float C = 4.3f; for (int j = 0; j < (int)((Z1 - Z0) / C); j++) for (int i = 0; i < (int)((X1 - X0) / C); i++) {
            u32 r = hash2(i, j, 5); float x = X0 + (i + rnds(r, 0.1f, 0.9f)) * C, z = Z0 + (j + rnds(r, 0.1f, 0.9f)) * C, zz = z + rnds(r, -22, 22), roll = rnd01(r), pick = rnd01(r), D; int sp; float p;
            if (zz < 72) { sp = pick < 0.50f ? SP_BIRCH : pick < 0.85f ? SP_ASPEN : SP_PINE; D = lerpf(0.07f, 0.26f, rnd01(r)); p = 0.42f; }
            else if (zz < 205) { sp = pick < 0.34f ? SP_PINE : pick < 0.62f ? SP_OAK : pick < 0.86f ? SP_HICKORY : SP_BIRCH; D = lerpf(0.12f, 0.60f, powf(rnd01(r), 1.4f)); p = 0.32f; }
            else if (zz < 335) { sp = pick < 0.52f ? SP_FIR : pick < 0.93f ? SP_SPRUCE : SP_PINE; D = lerpf(0.18f, 1.45f, powf(rnd01(r), 1.7f)); p = 0.27f; }
            else { bool big = pick < 0.52f; sp = big ? SP_REDWOOD : pick < 0.8f ? SP_FIR : SP_SPRUCE; D = big ? lerpf(0.8f, 3.6f, powf(rnd01(r), 1.3f)) : lerpf(0.12f, 0.6f, rnd01(r)); p = 0.24f; }
            if (roll > p || trailD(x, z) < 2.4f + D || fabsf(x) > 112) continue; bool bad = false;
            for (int q = 0; q < NJOB && !bad; q++) { const Job& J = jobs()[q]; vec3 c = jobPos(q); float dx = x - c.x, dz = z - c.z, d = hypotf(dx, dz); if (d < 4.2f + J.t.D * 2.2f + D) bad = true; float a = fabsf(wrapPi(atan2f(dz, dx) - J.stake * DEG)); if (d < J.t.H * 1.05f + 3 && (a < 13 * DEG || (a < 1.5f && d * sinf(a) < 2.4f + J.t.D + D))) bad = true; }
            for (size_t k = 0; k < trees.size() && !bad; k++) { float dx = trees[k].p.x - x, dz = trees[k].p.z - z, m = 1.0f + (trees[k].d.D + D) * 1.25f; if (dx * dx + dz * dz < m * m) bad = true; } if (bad) continue;
            WTree t = {}; t.d.sp = sp; t.d.D = D; t.d.H = zoneH(sp, D) * rnds(r, 0.88f, 1.08f); float la = rnds(r, 0, 6.28f), ll = t.d.H * rnds(r, 0.001f, 0.009f); t.d.leanX = cosf(la) * ll; t.d.leanZ = sinf(la) * ll; t.d.seed = r; t.p = V(x, ground(x, z), z); t.yaw = rnds(r, 0, 6.28f); t.var = r >> 9 & 1; t.job = -1; t.live = -1; trees.push_back(t);
        }
        u32 r = 5150; for (int i = 0; i < 330; i++) { float z = rnds(r, Z0 + 5, Z1 - 5), x = trailX(z) + rnds(r, -70, 70), s = 0.18f + 0.75f * powf(rnd01(r), 3); bool ok2 = trailD(x, z) > 1.8f + s && fabsf(x) < 115; for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); if (hypotf(x - c.x, z - c.z) < 5.5f + jobs()[q].t.D * 2) ok2 = false; } if (!ok2) continue; Prop p = { V(x, ground(x, z) - s * 0.18f, z), s, rnds(r, 0, 6.28f), (int)(rnd32(r) & 3) }; rocks.push_back(p); }
        for (int i = 0; i < 90; i++) { float z = rnds(r, Z0 + 10, Z1 - 10), x = trailX(z) + (i & 1 ? 1 : -1) * rnds(r, 7, 60); bool ok2 = true; for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); if (hypotf(x - c.x, z - c.z) < 12 + jobs()[q].t.D * 3) ok2 = false; } if (!ok2) continue; Prop p = { V(x, ground(x, z), z), clampf(0.14f + z * 0.0016f * rnd01(r), 0.14f, 0.7f), rnds(r, 0, 6.28f), z < 70 ? SP_BIRCH : z < 200 ? SP_OAK : z < 330 ? SP_FIR : SP_REDWOOD }; logs.push_back(p); }
        LOG("world: %d trees, %d rocks", (int)trees.size(), (int)rocks.size());
    }
};
