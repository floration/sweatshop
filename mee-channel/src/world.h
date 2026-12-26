// world.h - the land, the fence round it, where every tree stands, what grows between them, and the static shapes it is all drawn with.
#pragma once
#include "levels.h"
#include "render.h"
#include "wood.h"

struct Range { u32 first = 0, count = 0; };
struct Assets {
    Mesh all; Range trunk[SP_COUNT][3], stump[SP_COUNT], wood[SP_COUNT][2][3], leaf[SP_COUNT][2][3], rock[4], fern[3], grass[2], pwood[P_COUNT][2], pleaf[P_COUNT][2], maul, crack, axe, haft[4], glove, tube, chip, stake, stone, ground, hills, bow, cross, chainB, bar[2], chain[2], wedge, pile, post, rail, block, hoop, splitter, ram, wing, barrow, dumper, yard, bundle; std::vector<u32> marks[SP_COUNT][2][3];
    // the g-th of G handfuls of limbs
    void limb(int s, int v, int l, int g, int G, Range& w, Range& f) const { const std::vector<u32>& k = marks[s][v][l]; const int M = (int)k.size() / 2 - 1, a = g * M / G, b = (g + 1) * M / G; w = { wood[s][v][l].first + k[a * 2], k[b * 2] - k[a * 2] }; f = { leaf[s][v][l].first + k[a * 2 + 1], k[b * 2 + 1] - k[a * 2 + 1] }; }
    static constexpr float HAFTS[4] = { 0.42f, 0.60f, 0.75f, 0.90f };
    Range put(const Mesh& m) { Range r; r.first = (u32)all.size(); r.count = (u32)m.size(); all.insert(all.end(), m.begin(), m.end()); return r; }
    void build() {
        for (int s = 0; s < SP_COUNT; s++) { for (int l = 0; l < 3; l++) { Mesh t; trunkUnit(s, l, t); trunk[s][l] = put(t); for (int v = 0; v < 2; v++) { Mesh w, f; crown(s, s * 10 + v + 1, l, w, f, &marks[s][v][l]); wood[s][v][l] = put(w); leaf[s][v][l] = put(f); } } Mesh q; stumpUnit(s, q); stump[s] = put(q); }
        for (int i = 0; i < 4; i++) { Mesh m; ::rock(m, 5 + i * 13); rock[i] = put(m); } for (int i = 0; i < 3; i++) { Mesh m; fernMesh(m, 77 + i); fern[i] = put(m); } for (int i = 0; i < 2; i++) { Mesh m; grassMesh(m, 31 + i); grass[i] = put(m); }
        for (int k = 0; k < P_COUNT; k++) for (int l = 0; l < 2; l++) { Mesh a, b; plantMesh(k, l, a, b); pwood[k][l] = put(a); pleaf[k][l] = put(b); }
        { Mesh m; const u32 c = mcol(0.13f, 0.08f, 0.05f, M_PLAIN); auto P = [&](float x, float z) { return vt(V(x, 0, z), V(0, 1, 0), 0, 1, c); }; quad(m, P(0.5f, 0), P(0.25f, 0.42f), P(-0.2f, 0.5f), P(-0.5f, 0)); quad(m, P(-0.25f, -0.5f), P(0.2f, -0.45f), P(0.5f, 0), P(-0.5f, 0)); crack = put(m); } /* a crack in the end of a round, as long and wide as the blows made it */
        { Mesh m; maulHead(m); maul = put(m); } { Mesh m; axeHead(m); axe = put(m); } for (int i = 0; i < 4; i++) { Mesh m; axeHaft(m, HAFTS[i]); haft[i] = put(m); } { Mesh m; ::glove(m); glove = put(m); } { Mesh m; tubeUnit(m, 14, M_PLAID, V(1, 1, 1)); tube = put(m); } { Mesh m; chipMesh(m); chip = put(m); }
        { Mesh m; bowSaw(m); bow = put(m); } { Mesh m; crossSaw(m); cross = put(m); } { Mesh m; chainBody(m); chainB = put(m); } for (int i = 0; i < 2; i++) { Mesh a, b; chainBar(a, b, i ? 1.60f : 0.60f); bar[i] = put(a); chain[i] = put(b); } { Mesh m; wedgeMesh(m); wedge = put(m); } { Mesh m; pileMesh(m); pile = put(m); }
        { Mesh m; stumpUnit(SP_OAK, m, 0.03f); block = put(m); } { Mesh m; hoopMesh(m); hoop = put(m); } { Mesh m; splitterMesh(m); splitter = put(m); } { Mesh m; ramMesh(m); ram = put(m); } { Mesh m; wingMesh(m); wing = put(m); }
        { Mesh m; barrowMesh(m); barrow = put(m); } { Mesh m; dumperMesh(m); dumper = put(m); } { Mesh m; yardMesh(m); yard = put(m); } { Mesh m; bundleMesh(m); bundle = put(m); }
        { Mesh m; const u32 c = mcol(0.46f, 0.41f, 0.35f, M_HAFT); boxMesh(m, V(-0.055f, -0.4f, -0.055f), V(0.055f, 1.18f, 0.055f), c); post = put(m); Mesh q; boxMesh(q, V(0, -0.045f, -0.022f), V(1, 0.045f, 0.022f), c); rail = put(q); }
        { Mesh m; boxMesh(m, V(-0.035f, -0.3f, -0.035f), V(0.035f, 1.35f, 0.035f), mcol(0.88f, 0.42f, 0.12f, M_PAINT)); boxMesh(m, V(-0.037f, 1.05f, -0.037f), V(0.037f, 1.17f, 0.037f), mcol(0.95f, 0.93f, 0.88f, M_PAINT)); stake = put(m); }
        { Mesh m; boxMesh(m, V(-0.035f, -0.012f, -0.09f), V(0.035f, 0.012f, 0.09f), mcol(0.38f, 0.40f, 0.42f, M_ROCK)); stone = put(m); }
    }
};

// st: 0 standing (or cut, while its Live is there), 1 knocked over and falling, 3 only the stump is left. down: it doesn't stand any more. lies: there is a Fell for it. cleared: nothing left to do
struct WTree { TreeDef d; vec3 p; float yaw; int var; int job; float ang, om, dir; u8 st; int live; bool down; float stump; bool lies, cleared; };
struct Prop { vec3 p; float s, yaw; int kind; };

struct World {
    static constexpr float CELL = 1.5f, X0 = -120, Z0 = -60, X1 = 120, Z1 = 510, FX = 104, FZ0 = -18, FZ1 = 466; /* the fence: everything inside it is yours to cut */ int gw = 0, gh = 0; std::vector<float> hm; std::vector<WTree> trees; std::vector<Prop> rocks, logs, plants, fence; int jobTree[NJOB]; vec3 stakeP[NJOB];
    static float trailX(float z) { return 13 * sinf(z * 0.021f) + 5 * sinf(z * 0.049f + 1); }
    static float rawH(float x, float z) { return (fbm2(x * 0.013f + 9, z * 0.013f, 3) - 0.47f) * 17 + (fbm2(x * 0.06f, z * 0.06f, 7) - 0.47f) * 1.6f; }
    float trailD(float x, float z) const { return fabsf(x - trailX(z)); }
    static float zoneH(int sp, float D) { static const float mx[SP_COUNT] = { 18, 22, 27, 30, 25, 66, 70, 98 }, k[SP_COUNT] = { 0.16f, 0.20f, 0.30f, 0.32f, 0.40f, 0.85f, 1.0f, 1.5f }; return mx[sp] * (1 - expf(-D / k[sp])); }
    float ground(float x, float z) const {
        float u = clampf((x - X0) / CELL, 0, gw - 1.001f), v = clampf((z - Z0) / CELL, 0, gh - 1.001f); int i = (int)u, j = (int)v; u -= i; v -= j; const float* h = &hm[(size_t)j * gw + i];
        return lerpf(lerpf(h[0], h[1], u), lerpf(h[gw], h[gw + 1], u), v);
    }
    float outer(float x, float z) const { // the valley's sides, beyond the land you walk on
        float dx = tmax(tmax(X0 - x, x - X1), 0.0f), dz = tmax(tmax(Z0 - z, z - Z1), 0.0f), d = sqrtf(dx * dx + dz * dz); return ground(clampf(x, X0, X1), clampf(z, Z0, Z1)) + smooth(0, 230, d) * (30 + 46 * fbm2(x * 0.006f + 3, z * 0.006f, 41)) + smooth(20, 90, d) * (fbm2(x * 0.03f, z * 0.03f, 43) - 0.47f) * 9; }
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
        // the hills outside are drawn in 15 meter steps: the edge follows them, so the two meet
        { const int N = 10; auto fix = [&](int at, int step, int n) { for (int k = 0; k + N < n; k += N) { float a = hm[at + (size_t)k * step], b = hm[at + (size_t)(k + N) * step]; for (int i = 1; i < N; i++) hm[at + (size_t)(k + i) * step] = lerpf(a, b, i / (float)N); } }; fix(0, 1, gw); fix((gh - 1) * gw, 1, gw); fix(0, gw, gh); fix(gw - 1, gw, gh); }
        { Mesh g; const float S = 15, R = 300; const int nx = (int)((X1 - X0 + 2 * R) / S), nz = (int)((Z1 - Z0 + 2 * R) / S); auto P = [&](int i, int j) { float x = X0 - R + i * S, z = Z0 - R + j * S; vec3 n = norm(V(outer(x - 4, z) - outer(x + 4, z), 8, outer(x, z - 4) - outer(x, z + 4))); return vt(V(x, outer(x, z), z), n, 0, 0, mcol(1, 1, 1, M_GROUND)); }; for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { float x = X0 - R + (i + 0.5f) * S, z = Z0 - R + (j + 0.5f) * S; if (x > X0 && x < X1 && z > Z0 && z < Z1) continue; quad(g, P(i, j), P(i, j + 1), P(i + 1, j + 1), P(i + 1, j)); } as.hills = as.put(g); }
        Mesh g; auto P = [&](int i, int j) { float x = X0 + i * CELL, z = Z0 + j * CELL; auto H = [&](int a, int b) { return hm[(size_t)clampi(b, 0, gh - 1) * gw + clampi(a, 0, gw - 1)]; }; vec3 n = norm(V(H(i - 1, j) - H(i + 1, j), 2 * CELL, H(i, j - 1) - H(i, j + 1))); float d = trailD(x, z), t = (1 - smooth(0.4f, 2.3f, d)) * smooth(FZ0 - 2, FZ0 + 4, z) * (1 - smooth(FZ1 - 4, FZ1 + 2, z)); for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); float e = hypotf(x - c.x, z - c.z); t = tmax(t, 0.62f * (1 - smooth(1.5f + jobs()[q].t.D, 4.5f + jobs()[q].t.D, e))); } return vt(V(x, H(i, j), z), n, t, 0, mcol(1, 1, 1, M_GROUND)); };
        for (int j = 0; j + 1 < gh; j++) for (int i = 0; i + 1 < gw; i++) quad(g, P(i, j), P(i, j + 1), P(i + 1, j + 1), P(i + 1, j)); as.ground = as.put(g);
        // the marked trees first, everything else keeps out of their way
        for (int q = 0; q < NJOB; q++) { WTree t = {}; t.d = jobs()[q].t; t.p = jobPos(q); t.p.y = ground(t.p.x, t.p.z); t.job = q; t.live = -1; t.var = q & 1; jobTree[q] = (int)trees.size(); trees.push_back(t); float a = jobs()[q].stake * DEG, l = tmin(t.d.H * 0.62f, 24.0f); stakeP[q] = t.p + V(cosf(a) * l, 0, sinf(a) * l); stakeP[q].y = ground(stakeP[q].x, stakeP[q].z); }
        // two rounds: the forest itself, then saplings in whatever room is left
        const float GC = 8; const int nw = (int)((X1 - X0) / GC) + 1, nh = (int)((Z1 - Z0) / GC) + 1; std::vector<std::vector<int>> near_((size_t)nw * nh); auto cellOf = [&](float x, float z) { return (size_t)clampi((int)((z - Z0) / GC), 0, nh - 1) * nw + clampi((int)((x - X0) / GC), 0, nw - 1); }; for (size_t k = 0; k < trees.size(); k++) near_[cellOf(trees[k].p.x, trees[k].p.z)].push_back((int)k);
        auto crowded = [&](float x, float z, float D, float k, float add) { int ci = clampi((int)((x - X0) / GC), 0, nw - 1), cj = clampi((int)((z - Z0) / GC), 0, nh - 1); for (int j = tmax(0, cj - 1); j <= tmin(nh - 1, cj + 1); j++) for (int i = tmax(0, ci - 1); i <= tmin(nw - 1, ci + 1); i++) for (int t : near_[(size_t)j * nw + i]) { float dx = trees[t].p.x - x, dz = trees[t].p.z - z, m = add + (trees[t].d.D + D) * k; if (dx * dx + dz * dz < m * m) return true; } return false; };
        for (int round = 0; round < 2; round++) { const float C = round ? 5.2f : 4.3f; for (int j = 0; j < (int)((Z1 - Z0) / C); j++) for (int i = 0; i < (int)((X1 - X0) / C); i++) {
            u32 r = hash2(i, j, 5 + round); float x = X0 + (i + rnds(r, 0.1f, 0.9f)) * C, z = Z0 + (j + rnds(r, 0.1f, 0.9f)) * C, zz = z + rnds(r, -22, 22), roll = rnd01(r), pick = rnd01(r), D; int sp; float p;
            if (round) { sp = zz < 72 ? (pick < 0.6f ? SP_BIRCH : SP_ASPEN) : zz < 205 ? (pick < 0.4f ? SP_PINE : pick < 0.7f ? SP_OAK : SP_HICKORY) : zz < 335 ? (pick < 0.55f ? SP_FIR : SP_SPRUCE) : (pick < 0.5f ? SP_REDWOOD : SP_SPRUCE); D = lerpf(0.04f, 0.13f, rnd01(r)); p = 0.27f; }
            else if (zz < 72) { sp = pick < 0.50f ? SP_BIRCH : pick < 0.85f ? SP_ASPEN : SP_PINE; D = lerpf(0.06f, 0.28f, powf(rnd01(r), 1.3f)); p = 0.66f; }
            else if (zz < 205) { sp = pick < 0.34f ? SP_PINE : pick < 0.62f ? SP_OAK : pick < 0.86f ? SP_HICKORY : SP_BIRCH; D = lerpf(0.10f, 0.62f, powf(rnd01(r), 1.7f)); p = 0.48f; }
            else if (zz < 335) { sp = pick < 0.52f ? SP_FIR : pick < 0.93f ? SP_SPRUCE : SP_PINE; D = lerpf(0.14f, 1.50f, powf(rnd01(r), 2.5f)); p = 0.42f; }
            else { bool big = pick < 0.30f; sp = big ? SP_REDWOOD : pick < 0.7f ? SP_FIR : SP_SPRUCE; D = big ? lerpf(0.7f, 3.1f, powf(rnd01(r), 2.1f)) : lerpf(0.10f, 0.60f, powf(rnd01(r), 1.5f)); p = 0.42f; }
            if (roll > p || trailD(x, z) < 2.4f + D || fabsf(x) > FX - 3 || z < FZ0 + 3 || z > FZ1 - 3) continue; bool bad = false;
            for (int q = 0; q < NJOB && !bad; q++) { const Job& J = jobs()[q]; vec3 c = jobPos(q); float dx = x - c.x, dz = z - c.z, d = hypotf(dx, dz); if (d < 3.6f + J.t.D * 1.8f + D) bad = true; float a = fabsf(wrapPi(atan2f(dz, dx) - J.stake * DEG)); if (d < tmin(J.t.H * 1.05f, 40.0f) + 3 && (a < 9 * DEG || (a < 1.5f && d * sinf(a) < 1.6f + J.t.D + D))) bad = true; }
            if (bad || crowded(x, z, D, 1.15f, 1.1f)) continue;
            WTree t = {}; t.d.sp = sp; t.d.D = D; t.d.H = zoneH(sp, D) * rnds(r, 0.88f, 1.08f); float la = rnds(r, 0, 6.28f), ll = t.d.H * rnds(r, 0.001f, 0.009f); t.d.leanX = cosf(la) * ll; t.d.leanZ = sinf(la) * ll; t.d.seed = r; t.p = V(x, ground(x, z), z); t.yaw = rnds(r, 0, 6.28f); t.var = r >> 9 & 1; t.job = -1; t.live = -1; near_[cellOf(x, z)].push_back((int)trees.size()); trees.push_back(t);
        } }
        u32 r = 5150; for (int i = 0; i < 420; i++) { float z = rnds(r, FZ0 + 3, FZ1 - 3), x = rnds(r, -FX + 3, FX - 3), s = 0.18f + 0.75f * powf(rnd01(r), 3); bool ok2 = trailD(x, z) > 1.8f + s && !crowded(x, z, 0, 0.8f, 0.3f + s); for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); if (hypotf(x - c.x, z - c.z) < 5.5f + jobs()[q].t.D * 2) ok2 = false; } if (!ok2) continue; Prop p = { V(x, ground(x, z) - s * 0.18f, z), s, rnds(r, 0, 6.28f), (int)(rnd32(r) & 3) }; rocks.push_back(p); }
        for (int i = 0; i < 70; i++) { float z = rnds(r, FZ0 + 10, FZ1 - 20), x = trailX(z) + (i & 1 ? 1 : -1) * rnds(r, 7, 60); bool ok2 = fabsf(x) < FX - 12 && !crowded(x, z, 0, 0.8f, 0.8f); for (int q = 0; q < NJOB; q++) { vec3 c = jobPos(q); if (hypotf(x - c.x, z - c.z) < 12 + jobs()[q].t.D * 3) ok2 = false; } if (!ok2) continue; Prop p = { V(x, ground(x, z), z), clampf(0.14f + z * 0.0016f * rnd01(r), 0.14f, 0.7f), rnds(r, 0, 6.28f), z < 70 ? SP_BIRCH : z < 200 ? SP_OAK : z < 330 ? SP_FIR : SP_REDWOOD }; logs.push_back(p); }
        // bushes in thickets, young trees in the light, flowers in patches near the trail, mushrooms at the foot of trees, twigs everywhere
        for (int i = 0; i < 26000; i++) {
            float x = rnds(r, -FX - 8, FX + 8), z = rnds(r, FZ0 - 14, FZ1 + 14), q = rnd01(r), a = noise2(x * 0.055f, z * 0.055f, 61), b = noise2(x * 0.09f, z * 0.09f, 62), td = trailD(x, z), s = rnd01(r), pk = rnd01(r); int kind;
            if (q < 0.42f) { if (a < 0.47f + 0.25f * rnd01(r) || td < 2.3f) continue; kind = z < 80 ? (pk < 0.55f ? P_SHRUB : P_BERRY) : z < 210 ? (pk < 0.4f ? P_BERRY : pk < 0.75f ? P_HUCKLE : P_SHRUB) : (pk < 0.55f ? P_HUCKLE : pk < 0.8f ? P_BERRY : P_SHRUB); s = kind == P_HUCKLE ? lerpf(0.45f, 0.95f, s) : lerpf(0.65f, 1.75f, s * s); if (crowded(x, z, 0, 0.7f, 0.4f + 0.3f * s)) continue; }
            else if (q < 0.50f) { if (td < 2.0f || pk > 0.6f) continue; kind = P_SEEDLING; s = lerpf(0.4f, 1.5f, s * s); if (crowded(x, z, 0, 0.7f, 0.8f)) continue; }
            else if (q < 0.72f) { if (b < 0.58f || td < 1.3f || pk > 0.9f) continue; kind = P_FLOWER_W + (int)(noise2(x * 0.03f, z * 0.03f, 63) * 2.99f); s = lerpf(0.26f, 0.46f, s); }
            else if (q < 0.92f) { if (pk > 0.45f) continue; kind = P_TWIG; s = lerpf(0.4f, 1.6f, s * s); if (td < 0.9f) continue; }
            else { kind = P_SHROOM; const WTree& t = trees[rnd32(r) % trees.size()]; if (t.d.D < 0.15f || pk > 0.5f) continue; float an = rnds(r, 0, 6.28f), d = t.d.D * 0.62f + rnds(r, 0.10f, 0.5f); x = t.p.x + cosf(an) * d; z = t.p.z + sinf(an) * d; s = lerpf(0.10f, 0.22f, s); }
            Prop p = { V(x, ground(x, z) - 0.01f, z), s, rnds(r, 0, 6.28f), kind }; plants.push_back(p);
        }
        // the fence: posts every four meters, two rails between them (kind 0 post, 1 rail; a rail's s is its length)
        auto run = [&](float x0, float z0, float x1, float z1) { float L = hypotf(x1 - x0, z1 - z0); int n = (int)(L / 4 + 0.5f); for (int i = 0; i < n; i++) { float t = i / (float)n, u = (i + 1) / (float)n; vec3 a = V(lerpf(x0, x1, t), 0, lerpf(z0, z1, t)), b = V(lerpf(x0, x1, u), 0, lerpf(z0, z1, u)); a.y = ground(a.x, a.z); b.y = ground(b.x, b.z); fence.push_back({ a, 1, rnds(r, -0.15f, 0.15f), 0 }); fence.push_back({ a, b.y - a.y, atan2f(b.z - a.z, b.x - a.x), 1 }); } }; run(-FX, FZ0, FX, FZ0); run(FX, FZ0, FX, FZ1); run(FX, FZ1, -FX, FZ1); run(-FX, FZ1, -FX, FZ0);
        LOG("world: %d trees, %d rocks, %d plants", (int)trees.size(), (int)rocks.size(), (int)plants.size());
    }
};
