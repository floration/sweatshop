// world.h - the island. Every point of the ground is solid material up to S with a loose layer of thickness L on top. Solid ground is
// sand, soil, clay, rock or basalt, depending on where it is and how deep. Loose stuff slides until it is as flat as its kind wants to be.
// Rocks are separate round-ish bodies that roll, bump into each other and fall into the hole.
#pragma once
#include "ui.h"
#include "models.h"

static const int N = 1025, TN = 64, TS = 16, CH = 16, CS = 64; static const float CELL = 0.75f, HALF = 384, FLOORY = 1.2f, AREA = CELL * CELL, HOLE_R = 1.5f;
static const float VX = 45, VZ = -128, VR = 108, VH = 92, VC = 15;      // the volcano: middle, radius, height, radius of its crater
enum { MT_THING, MT_GROUND, MT_SEA, MT_SKY, MT_LAVA, MT_RAW };
enum { K_TREE, K_WOOD, K_DECO };
enum { SAND, SOIL, CLAY, RUBBLE, ROCK, BASALT, NMAT };
struct Material { const char* name; float rest, stand, swell, pay; vec3 c; };      // slope it comes to rest at when loose, slope it stands at untouched, how much it grows when loosened, bucks for a cubic meter
static const Material MAT[NMAT] = {
    { "sand", .58f, .75f, 1.05f, 7, { .90f, .78f, .54f } }, { "soil", .82f, 2.4f, 1.2f, 10, { .42f, .27f, .16f } }, { "clay", 1.35f, 7, 1.15f, 12, { .72f, .38f, .22f } },
    { "rubble", .74f, 1.2f, 1, 14, { .50f, .46f, .43f } }, { "rock", .74f, 1e6f, 1.45f, 14, { .56f, .52f, .48f } }, { "basalt", .74f, 1e6f, 1.45f, 16, { .25f, .23f, .24f } } };
static int looseOf(int m) { return m >= ROCK ? (int)RUBBLE : m; }

struct quat { float x, y, z, w; };
static quat qaxis(vec3 a, float t) { float s = sinf(t / 2); return { a.x * s, a.y * s, a.z * s, cosf(t / 2) }; }
static quat qmul(quat a, quat b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static quat qnorm(quat q) { float l = 1 / sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-12f); return { q.x * l, q.y * l, q.z * l, q.w * l }; }

static float hash2(int x, int y) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
static float vnoise(float x, float y) { int i = (int)floorf(x), j = (int)floorf(y); float a = smooth(0, 1, x - i), b = smooth(0, 1, y - j); return lerpf(lerpf(hash2(i, j), hash2(i + 1, j), a), lerpf(hash2(i, j + 1), hash2(i + 1, j + 1), a), b); }
static float fbm(float x, float y) { return vnoise(x, y) * 0.55f + vnoise(x * 2.1f + 9, y * 2.1f) * 0.3f + vnoise(x * 4.3f, y * 4.3f + 5) * 0.15f; }
static float wobble(float x, float y, float z) { return (vnoise(x + z * .7f, y - z * 1.3f) + vnoise(y + 31, z + x * .9f)) * .5f; }

static DVtx mk(vec3 p, vec3 n, vec3 c, int m, float u = 0, float v2 = 0, float w = 0) {
    DVtx v; v.x = p.x; v.y = p.y; v.z = p.z; v.u = u; v.v = v2; v.r = (u8)(clampf(c.x, 0, 1) * 255); v.g = (u8)(clampf(c.y, 0, 1) * 255); v.b = (u8)(clampf(c.z, 0, 1) * 255); v.m = (u8)m;
    v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); v.pad = (i8)(clampf(w, 0, 1) * 127); return v;
}
struct ModelDef { const char* name; int kind; float smin, smax, top, worth; int zone; float share; };      // zone 0 beach, 1 rainforest
static const ModelDef MODELS[] = {
    { "coconut palm", K_TREE, .8f, 1.2f, 9, 18, 0, 1.3f }, { "coconut palm", K_TREE, .7f, 1.1f, 9, 18, 0, 1.3f }, { "fan palm", K_TREE, .8f, 1.3f, 11, 22, 1, .7f }, { "tree fern", K_TREE, 1.1f, 2.2f, 3, 10, 1, 1.3f }, { "banana plant", K_TREE, .9f, 1.4f, 4, 12, 1, 1.1f },
    { "bamboo", K_TREE, .9f, 1.5f, 7, 15, 1, .6f }, { "oak", K_TREE, 1.0f, 1.7f, 13, 40, 1, 1.5f }, { "monstera", K_DECO, .8f, 1.5f, 1, 0, 1, 1.5f }, { "forest fern", K_DECO, .9f, 1.8f, 1, 0, 1, 2.4f }, { "hibiscus", K_DECO, .7f, 1.1f, 1, 0, 1, .6f }, { "big leaves", K_DECO, .6f, 1.1f, 1, 0, 1, 1.2f }, { "driftwood", K_WOOD, .4f, .7f, .5f, 8, 0, .8f } };
static const int NMODEL = sizeof MODELS / sizeof MODELS[0], NROCK = 5;
struct Obj { int m; vec3 p; float yaw, s, hp, base; int kind; bool alive; };
struct Rk { vec3 p, v; quat q; float r; u8 mesh, mat; bool sleep; float still; };
static float rockVol(float r) { return 3.0f * r * r * r; }
struct Range { u32 first, count; };
struct Swallow { float vol[NMAT]; int rocks; };

struct World {
    std::vector<float> S, L, S0, shade; std::vector<u8> lm, region, soilD, clayD, act, dirty; std::vector<Obj> obj; std::vector<std::vector<int>> tileObj; std::vector<Rk> rk; std::vector<int> uprooted;
    std::vector<MV> digBase[2], digAll[2], dozer, truck; Range near_[NMODEL], mid_[NMODEL], far_[NMODEL], rockR[NROCK]; std::vector<DVtx> things, land; std::vector<u32> index; Range lod[5][16]; DVtx* gpu = 0;
    double need = 0; float depth = 0; Swallow got = {}; u32 rs = 4711; int busy = 0; float clearR = 0, clearZ = 0; /* no trees in the way between the camera and a machine */ float loudest = 0; vec3 loudAt = {};
    static int id(int i, int j) { return j * N + i; } static float X(int i) { return i * CELL - HALF; } static int I(float x) { return (int)clampf((x + HALF) / CELL + .5f, 0, N - 1); }
    float H(int k) const { return S[k] + L[k]; }
    float at(float x, float z) const { float a = clampf((x + HALF) / CELL, 0, N - 1.01f), b = clampf((z + HALF) / CELL, 0, N - 1.01f); int i = (int)a, j = (int)b; a -= i; b -= j; int k = id(i, j); return lerpf(lerpf(H(k), H(k + 1), a), lerpf(H(k + N), H(k + N + 1), a), b); }
    int cellId(float x, float z) const { return id(I(x), I(z)); }
    vec3 normAt(float x, float z, float e = .6f) const { return norm(V(at(x - e, z) - at(x + e, z), 2 * e, at(x, z - e) - at(x, z + e))); }
    bool lavaAt(int k) const { return region[k] == 3 && S0[k] - S[k] < .5f && L[k] < .3f; }
    // what is at height y below point k
    int solid(int k, float y) const { float d = S0[k] - y; switch (region[k]) { case 1: return d < 1.5f + soilD[k] * .05f ? SAND : d < 3 + clayD[k] * .05f ? CLAY : ROCK; case 2: return d < soilD[k] * .012f ? SOIL : BASALT; case 3: return BASALT; } float a = soilD[k] * .05f; return d < a ? SOIL : d < a + clayD[k] * .05f ? CLAY : ROCK; }
    int topMat(int k) const { return L[k] > .05f ? lm[k] : solid(k, S[k] - .02f); }

    void generate() {
        const int M = N * N; S.assign(M, 0); L = S; shade.assign(M, 1); lm.assign(M, SOIL); region.assign(M, 0); soilD = clayD = region; act.assign(TN * TN, 0); dirty = act; tileObj.assign(TN * TN, {});
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
            float x = X(i), z = X(j), d = sqrtf(x * x + z * z), t = 232 + 50 * (fbm(x * .012f + 40, z * .012f) - .5f) - d, h; int k = id(i, j), rg = 0;
            if (t < 0) h = tmax(-14.f, t * .14f); else {      // a bowl: it slopes down to the hole, so what comes loose wants to go there
                float bowl = 2 + .075f * tmin(d, 170.f), hills = 24 * fbm(x * .013f, z * .013f + 20) * smooth(20, 90, d) + 5 * fbm(x * .06f, z * .06f) * smooth(12, 40, d); h = smooth(0, 26, t) * 2.2f + smooth(18, 75, t) * (bowl + hills) + fbm(x * .3f, z * .3f) * .5f * smooth(4, 16, t); }
            h = lerpf(FLOORY, h, smooth(6, 17, d));
            float vx = x - VX, vz = z - VZ, dv = sqrtf(vx * vx + vz * vz), q = dv / VR; if (q < 1.12f) { float gully = lerpf(1, .86f + .28f * vnoise(atan2f(vz, vx) * 6 + 30, dv * .03f) , smooth(VC, VC + 25, dv)), rim = VH * powf(1 - VC / VR, 1.5f), c = dv < VC ? rim - 11 * (1 - powf(dv / VC, 4)) : q < 1 ? VH * powf(1 - q, 1.5f) * gully : 0; c *= smooth(10, 34, d); h += c; if (c > 4 + 3 * vnoise(x * .1f, z * .1f)) rg = 2; if (dv < VC * .82f) rg = 3; }
            if (!rg && t < 34 && h < 3.4f + 1.5f * vnoise(x * .08f, z * .08f)) rg = 1;
            S[k] = h; region[k] = rg; soilD[k] = (u8)(18 + 60 * vnoise(x * .05f, z * .05f + 7)); clayD[k] = (u8)(20 + 150 * smooth(.3f, .8f, vnoise(x * .03f + 3, z * .03f)));
            if (d < HOLE_R - .1f) S[k] = FLOORY - 3;
        }
        S0 = S; double v = 0; for (int k = 0; k < M; k++) for (float y = S[k]; y > FLOORY; y -= .5f) { float e = tmin(.5f, y - FLOORY); v += e * AREA * MAT[solid(k, y - e / 2)].swell; } need = v * .9; depth = (float)(need / (PI * HOLE_R * HOLE_R)); LOG("island: %.0f cubic meters of loose stuff to move, hole %.0f m deep", need, depth);
    }
    vec3 normalAt(int i, int j) const { int a = tmax(i - 1, 0), b = tmin(i + 1, N - 1), c = tmax(j - 1, 0), d = tmin(j + 1, N - 1); return norm(V((H(id(a, j)) - H(id(b, j))) / ((b - a) * CELL), 1, (H(id(i, c)) - H(id(i, d))) / ((d - c) * CELL))); }
    DVtx ground(int i, int j) const {
        int k = id(i, j); float x = X(i), z = X(j), h = H(k), f = vnoise(x * .25f, z * .25f), g2 = vnoise(x * .04f, z * .04f); vec3 n = normalAt(i, j), c; int m = topMat(k); bool wild = L[k] < .05f && S0[k] - S[k] < .06f; float rock = 0, stones = 0, grass = 0;
        if (lavaAt(k)) return mk(V(x, h, z), n, V(1, .4f, .1f), MT_LAVA);
        c = MAT[m].c * (.88f + .24f * f); if (m == ROCK || m == BASALT) rock = 1; if (m == RUBBLE) stones = 1;
        if (m == RUBBLE && region[k] >= 2) c = c * .68f; if (m == SOIL && region[k] >= 2) c = V(.30f, .26f, .245f) * (.88f + .24f * f);      // ash
        if (wild) { if (region[k] == 1) { grass = smooth(2.6f, 3.6f, h + f); c = mix(c, V(.42f, .52f, .2f), grass); } else if (region[k] == 0 || m == SOIL) { vec3 green = mix(V(.17f, .35f, .11f), V(.40f, .52f, .18f), f * .6f + g2 * .4f); float bare = 1 - smooth(.62f, .8f, n.y); if (x * x + z * z < 260) bare = tmax(bare, 1 - smooth(6, 15, sqrtf(x * x + z * z) + f * 4)); if (region[k] == 2) bare = tmax(bare, smooth(18, 42, h + f * 16)); c = mix(green, region[k] == 2 ? V(.33f, .28f, .26f) : MAT[SOIL].c * 1.25f, bare); grass = 1 - bare; } }
        if (h < .25f) c = c * .78f; return mk(V(x, h, z), n, c * (wild ? shade[k] : .5f + .5f * shade[k]), MT_GROUND, rock, stones, grass);
    }
    void touch(int k) { int i = k % N, j = k / N, ti = tmin(i / TS, TN - 1), tj = tmin(j / TS, TN - 1), t = tj * TN + ti; act[t] = 12; dirty[t] = 1; if (i % TS == 0 && ti) act[t - 1] = 12, dirty[t - 1] = 1; if (j % TS == 0 && tj) act[t - TN] = 12, dirty[t - TN] = 1; if (i % TS == TS - 1 && ti < TN - 1) act[t + 1] = 12, dirty[t + 1] = 1; if (j % TS == TS - 1 && tj < TN - 1) act[t + TN] = 12, dirty[t + TN] = 1; }
    void addLoose(int k, float h, int m) { if (h <= 0) return; if (h >= L[k] * .8f) lm[k] = (u8)m; L[k] += h; }
    void upload() {      // rewrite what changed
        for (int t = 0; t < TN * TN; t++) if (dirty[t]) { dirty[t] = 0; int ti = t % TN, tj = t / TN; for (int j = tj * TS; j <= tj * TS + TS; j++) for (int i = ti * TS; i <= ti * TS + TS; i++) gpu[id(i, j)] = ground(i, j);
            for (int o : tileObj[t]) { Obj& b = obj[o]; if (!b.alive) continue; int k = cellId(b.p.x, b.p.z); b.p.y = at(b.p.x, b.p.z); if (b.base - S[k] > .7f || L[k] > (b.kind == K_TREE ? 2.5f : .5f)) uprooted.push_back(o); } }
    }
    void swallow(float vol, int m) { got.vol[m] += vol; }
    // one step of everything loose. Solid ground that is too steep for what it is made of breaks off and becomes loose
    void slide(int step) {
        busy = 0; static const int D[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
        for (int t = 0; t < TN * TN; t++) { if (!act[t]) continue; act[t]--; busy++; int ti = t % TN, tj = t / TN, i0 = tmax(1, ti * TS), i1 = tmin(N - 2, ti * TS + TS - 1), j0 = tmax(1, tj * TS), j1 = tmin(N - 2, tj * TS + TS - 1);
            for (int q = 0; q < TS * TS; q++) { int i = i0 + (step & 1 ? TS - 1 - q % TS : q % TS), j = j0 + (step & 2 ? TS - 1 - q / TS : q / TS); if (i > i1 || j > j1) continue; int k = id(i, j); float h = H(k);
                for (int e = 0; e < 4; e++) {
                    const int* d = D[(e + step) & 3]; int b = k + d[0] + d[1] * N; float hb = H(b), dh = h - hb; if (dh < .3f) continue; bool moved = false;
                    if (L[k] > .001f) { float lim = MAT[lm[k]].rest * CELL; if (h < .1f) lim *= .6f; float over = dh - lim; if (over > .015f) { float m = tmin(L[k], over * (lm[k] == CLAY ? .12f : lm[k] == SAND ? .3f : .24f)); L[k] -= m; addLoose(b, m, lm[k]); moved = true; } }
                    float over = S[k] - hb; if (over > .5f) { int sm = solid(k, S[k] - .02f); over -= MAT[sm].stand * CELL; if (over > .03f && S[k] > FLOORY - 20) { float m = tmin(over * .35f, .6f); S[k] -= m; addLoose(k, m * MAT[sm].swell, looseOf(sm)); moved = true; } }
                    if (moved) { h = H(k); touch(k); touch(b); } } } }
        int c = (N - 1) / 2; for (int j = c - 2; j <= c + 2; j++) for (int i = c - 2; i <= c + 2; i++) { int k = id(i, j); if (S[k] < FLOORY - 2 && L[k] > 0) { swallow(L[k] * AREA, lm[k]); L[k] = 0; touch(k); } }
    }
    template <class F> void around(vec3 p, float r, F f) { int i0 = tmax(1, (int)ceilf((p.x - r + HALF) / CELL)), i1 = tmin(N - 2, (int)floorf((p.x + r + HALF) / CELL)), j0 = tmax(1, (int)ceilf((p.z - r + HALF) / CELL)), j1 = tmin(N - 2, (int)floorf((p.z + r + HALF) / CELL)); for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { float dx = X(i) - p.x, dz = X(j) - p.z, d = sqrtf(dx * dx + dz * dz); if (d <= r) f(id(i, j), d); } }
    // scoops up to v cubic meters (loose measure). ease: how well this tool gets through each solid material, 0 not at all. hard: what stopped it, or -1
    float take(vec3 p, float r, float v, const float* ease, float* out, int& hard) {
        float sum = 0, all = 0; hard = -1; auto w = [&](float d) { return 1.1f - d * d / (r * r); }; auto can = [&](int k) { if (L[k] > .01f) return true; if (S[k] <= FLOORY + .005f) return false; int m = solid(k, S[k] - .02f); if (ease[m] <= 0) { hard = m; return false; } return true; };
        for (int pass = 0; pass < 2 && all < v * .95f; pass++) { sum = 0; around(p, r, [&](int k, float d) { if (can(k)) sum += w(d); }); if (sum <= 0) break; float left = v - all;
            around(p, r, [&](int k, float d) { if (!can(k)) return; float h = left * w(d) / sum / AREA, a = tmin(h, L[k]); if (a > 0) { L[k] -= a; out[lm[k]] += a * AREA; all += a * AREA; h -= a; } for (int g = 0; g < 8 && h > 1e-4f && S[k] > FLOORY; g++) { int m = solid(k, S[k] - .02f); if (ease[m] <= 0) break; float b = tmin(tmin(h / MAT[m].swell * ease[m], S[k] - FLOORY), .5f); S[k] -= b; out[looseOf(m)] += b * MAT[m].swell * AREA; all += b * MAT[m].swell * AREA; h -= b * MAT[m].swell / ease[m]; } touch(k); }); }
        if (all > 0) hard = -1; return all;
    }
    // breaks solid ground up where it lies
    float loosen(vec3 p, float r, float v, int& what) { float sum = 0, all = 0; what = topMat(cellId(p.x, p.z)); around(p, r, [&](int k, float d) { if (S[k] > FLOORY) sum += 1.1f - d * d / (r * r); }); if (sum > 0) around(p, r, [&](int k, float d) { if (S[k] <= FLOORY) return; int m = solid(k, S[k] - .02f); float a = tmin(v * (1.1f - d * d / (r * r)) / sum / AREA, S[k] - FLOORY); S[k] -= a; addLoose(k, a * MAT[m].swell, looseOf(m)); all += a * AREA; touch(k); }); return all; }
    void pour(vec3 p, float r, float v, int m) { if (v <= 0) return; if (p.x * p.x + p.z * p.z < (HOLE_R - .2f) * (HOLE_R - .2f)) { swallow(v, m); return; } r = tmax(r, .8f); float sum = 0; around(p, r, [&](int, float d) { sum += 1.1f - d / r; }); if (sum > 0) around(p, r, [&](int k, float d) { addLoose(k, v * (1.1f - d / r) / sum / AREA, m); touch(k); }); }

    // ---- rocks
    void addRock(vec3 p, vec3 v, float r, int mat, bool sleep = false) {
        if (rk.size() >= 5000) { int b = -1; for (int t = 0; t < 40; t++) { int i = (int)(rnd01(rs) * rk.size()); if (rk[i].sleep && (b < 0 || rk[i].r < rk[b].r)) b = i; } if (b < 0) { pour(p, r * 2, rockVol(r), RUBBLE); return; } pour(rk[b].p, rk[b].r * 2, rockVol(rk[b].r), RUBBLE); rk[b] = rk.back(); rk.pop_back(); }
        Rk k; k.p = p; k.v = v; k.r = r; k.mat = (u8)mat; k.mesh = (u8)(rnd01(rs) * NROCK * .999f); k.q = qnorm({ rnd01(rs) - .5f, rnd01(rs) - .5f, rnd01(rs) - .5f, rnd01(rs) - .5f }); k.sleep = sleep; k.still = 0; rk.push_back(k);
    }
    void dropRock(int i) { rk[i] = rk.back(); rk.pop_back(); }
    void split(int i, vec3 push, float hard) { Rk a = rk[i]; dropRock(i); float left = rockVol(a.r); int n = a.r > .5f ? 5 : 3; for (int k = 0; k < n && a.r > .22f; k++) { float r = a.r * (.38f + .2f * rnd01(rs)); if (rockVol(r) > left) break; left -= rockVol(r); vec3 d = V(rnd01(rs) - .5f, rnd01(rs) * .6f, rnd01(rs) - .5f); addRock(a.p + d * a.r, a.v + push + d * hard, r, a.mat); } pour(a.p, a.r * 1.5f, left, RUBBLE); }
    void wake(vec3 p, float r) { for (Rk& k : rk) if (k.sleep && len(k.p - p) < r + k.r) k.sleep = false, k.still = 0; }
    std::vector<int> head, next_;
    void roll(float dt) {
        const int HN = 4096; head.assign(HN, -1); next_.assign(rk.size(), -1); auto cell = [&](int x, int z) { return ((u32)x * 73856093u ^ (u32)z * 19349663u) & (HN - 1); }; const float G = 2.6f; loudest = 0;
        for (int i = 0; i < (int)rk.size(); i++) { u32 c = cell((int)floorf(rk[i].p.x / G), (int)floorf(rk[i].p.z / G)); next_[i] = head[c]; head[c] = i; }
        for (int i = 0; i < (int)rk.size(); i++) {
            Rk& a = rk[i]; if (a.sleep) { int k = cellId(a.p.x, a.p.z), t = tmin(k / N / TS, TN - 1) * TN + tmin(k % N / TS, TN - 1); if (act[t] > 9 && fabsf(at(a.p.x, a.p.z) + a.r * .7f - a.p.y) > .12f) a.sleep = false, a.still = 0; else continue; }
            a.v.y -= 9.8f * dt; a.p += a.v * dt; float d = sqrtf(a.p.x * a.p.x + a.p.z * a.p.z), g = at(a.p.x, a.p.z); vec3 n; bool hole = d < HOLE_R + .6f && a.p.y > FLOORY - 25;
            if (hole) { if (a.r < 1.3f && (d + a.r * .6f < HOLE_R || a.p.y < FLOORY)) { float lim = HOLE_R - a.r; if (d > lim && lim > 0) { a.p.x *= lim / d; a.p.z *= lim / d; a.v.x *= -.3f; a.v.z *= -.3f; } if (a.p.y < FLOORY - 18) a.still = -99; continue; } if (g < FLOORY) g = FLOORY; n = UP; if (a.r < 1.3f) { a.v.x -= a.p.x * 5 * dt; a.v.z -= a.p.z * 5 * dt; } } else n = normAt(a.p.x, a.p.z, tmax(.4f, a.r * .8f));
            float pen = g + a.r * .8f - a.p.y;
            if (pen > 0) {
                a.p += n * (pen * n.y); float vn = dot(a.v, n); if (vn < 0) { a.v -= n * (vn * (vn < -2.5f ? 1.28f : 1)); if (-vn * a.r > loudest) loudest = -vn * a.r, loudAt = a.p; } vec3 vt = a.v - n * dot(a.v, n); float sp = len(vt), drag = (L[cellId(a.p.x, a.p.z)] > .3f ? 6.5f : 4.6f) * dt; if (g < -.2f) drag *= 3;
                a.v -= vt * (sp > drag ? drag / sp : 1); if (sp > .02f) a.q = qnorm(qmul(qaxis(norm(cross(n, vt)), sp * dt / a.r), a.q)); if (len(a.v) < .45f && !hole) { a.still += dt; if (a.still > .5f) { a.sleep = true; a.v = V(0, 0, 0); } } else a.still = 0;
            } else a.q = qnorm(qmul(qaxis(norm(V(a.v.z, .3f, -a.v.x)), tmin(9.f, len(a.v) / a.r * .5f) * dt), a.q));
            int cx = (int)floorf(a.p.x / G), cz = (int)floorf(a.p.z / G); for (int x = cx - 1; x <= cx + 1; x++) for (int z = cz - 1; z <= cz + 1; z++) for (int j = head[cell(x, z)]; j >= 0; j = next_[j]) { if (j == i) continue; Rk& b = rk[j]; vec3 e = a.p - b.p; float R = (a.r + b.r) * .85f, l2 = dot(e, e); if (l2 >= R * R || l2 < 1e-6f || (b.sleep == false && j < i)) continue; float l = sqrtf(l2), ma = rockVol(a.r), mb = rockVol(b.r); e = e * (1 / l); float s = ma / (ma + mb), vn = dot(a.v - b.v, e); if (b.sleep && (vn > -.6f || mb > ma * 8)) { a.p += e * (R - l); if (vn < 0) a.v -= e * (vn * 1.2f); continue; } a.p += e * ((R - l) * (1 - s)); b.p -= e * ((R - l) * s); if (vn < 0) { a.v -= e * (vn * 1.25f * (1 - s)); b.v += e * (vn * 1.25f * s); b.sleep = false; b.still = 0; } }
        }
        for (int i = 0; i < (int)rk.size();) { if (rk[i].still < -90) { got.vol[ROCK] += rockVol(rk[i].r); got.rocks++; dropRock(i); } else if (rk[i].p.y < -60) dropRock(i); else i++; }
    }
    // an explosion: a crater, half of what was there broken up in place, half thrown around it, and rocks flying
    float blast(vec3 p, float R) {
        double thrown[NMAT] = {}, moved = 0; around(p, R, [&](int k, float d) { float bot = tmax(p.y - sqrtf(tmax(0.f, R * R - d * d)) * .8f, FLOORY), a = 0; float top = H(k), lo = tmax(0.f, tmin(L[k], top - bot)); if (S[k] < FLOORY - 2) return; if (lo > 0) { L[k] -= lo * .6f; thrown[lm[k]] += lo * .6f * AREA; moved += lo * .6f * AREA; } while (S[k] > bot + .01f) { int m = solid(k, S[k] - .02f); float e = tmin(.5f, S[k] - bot); S[k] -= e; a += e * MAT[m].swell; thrown[looseOf(m)] += e * MAT[m].swell * AREA * .55; addLoose(k, e * MAT[m].swell * .45f, looseOf(m)); } moved += a * AREA; touch(k); });
        bool dark = region[cellId(p.x, p.z)] >= 2; double rv = thrown[RUBBLE] * .45; int n = (int)tmin(90.f, 8 + R * 6); for (int i = 0; i < n && rv > .02; i++) { float q = rnd01(rs), r = tmin(R * (.03f + .11f * q * q * q), 2.2f); if (rockVol(r) > rv) continue; rv -= rockVol(r); thrown[RUBBLE] -= rockVol(r); float a = rnd01(rs) * 6.283f, e = .5f + rnd01(rs), s = (5 + 2.2f * sqrtf(R) * rnd01(rs) * 2) / (.7f + r * .5f); vec3 q3 = p + V(cosf(a), 0, sinf(a)) * (R * .7f * rnd01(rs)); q3.y = at(q3.x, q3.z) + r + .5f; addRock(q3, V(cosf(a) * s * .7f, s * e, sinf(a) * s * .7f), r, dark ? BASALT : ROCK); }
        for (int m = 0; m < NMAT; m++) if (thrown[m] > 0) { float sum = 0; auto w = [&](int k, float d) { return d < R * .7f ? 0.f : (2.4f * R - d) / R * (.35f + vnoise((k % N) * .5f, (k / N) * .5f)); }; around(p, 2.4f * R, [&](int k, float d) { sum += w(k, d); }); if (sum > 0) around(p, 2.4f * R, [&](int k, float d) { float a = w(k, d); if (a > 0) { addLoose(k, (float)thrown[m] * a / sum / AREA, m); touch(k); } }); }
        for (int i = (int)rk.size() - 1; i >= 0; i--) { vec3 e = rk[i].p - p; float d = len(e); if (d > R * 1.8f || rk[i].v.y > 3) continue; vec3 push = (norm(e) + V(0, .8f, 0)) * ((1.9f * R - d) / R * 7 / (.6f + rk[i].r)); if (d < R && rk[i].r > .35f) split(i, push, 5); else { rk[i].v += push; rk[i].sleep = false; rk[i].still = 0; } } return (float)moved;
    }

    // ---- what grows, and the pictures of everything
    static vec3 rot(quat q, vec3 v) { vec3 a = V(q.x, q.y, q.z), t = cross(a, v) * 2; return v + t * q.w + cross(a, t); }
    static DVtx plain(const MV& a) { DVtx v; v.x = a.p[0]; v.y = a.p[1]; v.z = a.p[2]; v.u = v.v = 0; v.r = a.c[0]; v.g = a.c[1]; v.b = a.c[2]; v.m = MT_THING; v.nx = a.n[0]; v.ny = a.n[1]; v.nz = a.n[2]; v.pad = 0; return v; }
    Range thin(const std::vector<MV>& m, int every) {      // from afar: fewer triangles, each larger
        Range r = { (u32)things.size(), 0 }; float g = sqrtf((float)every) * .92f; for (size_t t = 0; t + 2 < m.size(); t += 3) { if ((hash2((int)t, 5) * every) >= 1) continue; vec3 c = V(0, 0, 0); for (int k = 0; k < 3; k++) c += V(m[t + k].p[0], m[t + k].p[1], m[t + k].p[2]) * (1 / 3.f); for (int k = 0; k < 3; k++) { DVtx v = plain(m[t + k]); v.x = c.x + (v.x - c.x) * g; v.y = c.y + (v.y - c.y) * g; v.z = c.z + (v.z - c.z) * g; things.push_back(v); } } r.count = (u32)things.size() - r.first; return r;
    }
    Range rockMesh(int which) {      // a ball of 8 x 6 patches, dented, cut flat on some sides
        Range r = { (u32)things.size(), 0 }; vec3 cut[7]; float cd[7]; u32 s = 91 + which * 777; for (int i = 0; i < 7; i++) { cut[i] = norm(V(rnd01(s) - .5f, rnd01(s) - .5f, rnd01(s) - .5f)); cd[i] = .68f + .22f * rnd01(s); }
        const int A = 12, B = 8; auto P = [&](int i, int j) { float a = (i % A) * 2 * PI / A, b = j * PI / B; vec3 d = V(sinf(b) * cosf(a), cosf(b), sinf(b) * sinf(a)); float l = .95f + .2f * wobble(d.x * 2 + which * 7, d.y * 2, d.z * 2); for (int k = 0; k < 7; k++) { float e = dot(d, cut[k]); if (e > .05f) l = tmin(l, cd[k] / e); } return d * l; };
        for (int j = 0; j < B; j++) for (int i = 0; i < A; i++) { vec3 q[4] = { P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1) }; for (int t = 0; t < 2; t++) { vec3 a = q[0], b = q[1 + t], c = q[2 + t], n = cross(b - a, c - a); if (dot(n, n) < 1e-9f) continue; n = norm(n); if (dot(n, a + b + c) < 0) n = -n; float k = .37f + .09f * hash2(i * 3 + t, j + which * 9); vec3 col = V(k, k * .96f, k * .92f); things.push_back(mk(a, n, col, MT_THING, 1)); things.push_back(mk(b, n, col, MT_THING, 1)); things.push_back(mk(c, n, col, MT_THING, 1)); } }
        r.count = (u32)things.size() - r.first; return r;
    }
    void plant() {
        std::vector<MV> mesh; for (int i = 0; i < NMODEL; i++) { growModel(MODELS[i].name, 7 + i * 3, mesh); std::vector<MV> best; growModel(MODELS[i].name, 7 + i * 3, best, true); if (best.size() > 70000) best = mesh; near_[i] = { (u32)things.size(), (u32)best.size() }; for (MV& v : best) things.push_back(plain(v)); mid_[i] = { (u32)things.size(), (u32)mesh.size() }; for (MV& v : mesh) things.push_back(plain(v)); far_[i] = thin(mesh, mesh.size() < 900 ? 3 : 6); LOG("%s: %u, %u, %u corners", MODELS[i].name, near_[i].count, mid_[i].count, far_[i].count); }
        for (int i = 0; i < NROCK; i++) rockR[i] = rockMesh(i); growMachine("mini digger", 0, digBase[0], digAll[0]); growMachine("excavator", 0, digBase[1], digAll[1]); growModel("bulldozer", 7, dozer); growModel("dump truck", 7, truck); LOG("%d corners of things, digger %d", (int)things.size(), (int)digAll[1].size());
        u32 seed = 12345; float sum = 0; for (const ModelDef& m : MODELS) sum += m.share; std::vector<std::vector<int>> grid(200 * 200);
        for (int tries = 0; tries < 60000 && obj.size() < 8000; tries++) {
            float r = rnd01(seed) * sum; int m = 0; while (m < NMODEL - 1 && r > MODELS[m].share) r -= MODELS[m++].share; const ModelDef& d = MODELS[m]; float x = (rnd01(seed) * 2 - 1) * 255, z = (rnd01(seed) * 2 - 1) * 255, h = at(x, z), hr = sqrtf(x * x + z * z), thick = vnoise(x * .03f + 50, z * .03f); int k = cellId(x, z), rg = region[k]; if (hr < 15 || rg == 3) continue;
            if (d.zone == 0 ? (rg != 1 || h < .5f) : (rg == 1 || h > 42 || normAt(x, z).y < .75f || (rg == 2 && rnd01(seed) < h / 45))) continue; if (d.zone == 1 && thick < .42f && rnd01(seed) < .85f) continue; float gap = d.kind == K_TREE ? 4.6f : 1.1f; int gx = (int)((x + 256) / 2.56f), gz = (int)((z + 256) / 2.56f); bool ok = true; for (int a = tmax(0, gz - 2); a <= tmin(199, gz + 2) && ok; a++) for (int b = tmax(0, gx - 2); b <= tmin(199, gx + 2) && ok; b++) for (int o : grid[a * 200 + b]) { vec3 e = flat(obj[o].p - V(x, 0, z)); float g = obj[o].kind == d.kind ? gap : 1.2f; if (dot(e, e) < g * g) { ok = false; break; } } if (!ok) continue;
            Obj o = { m, V(x, h, z), rnd01(seed) * 6.28f, lerpf(d.smin, d.smax, rnd01(seed)), 4, S[k], d.kind, true }; grid[gz * 200 + gx].push_back((int)obj.size()); tileObj[tmin(k / N / TS, TN - 1) * TN + tmin(k % N / TS, TN - 1)].push_back((int)obj.size()); obj.push_back(o);
            if (d.kind != K_WOOD) { float R = d.kind == K_TREE ? 4.2f * o.s : 1.3f; around(o.p, R, [&](int q, float e) { e /= R; shade[q] = tmax(.45f, shade[q] * lerpf(.6f, 1, e * e)); }); } }
        LOG("%d plants", (int)obj.size());
    }
    void strew() { rk.clear(); u32 s = 777; for (int t = 0; t < 9000 && rk.size() < 1900; t++) { float a = rnd01(s) * 6.283f, d = 7 + 225 * rnd01(s) * (t < 420 ? .16f : 1), x = cosf(a) * d, z = sinf(a) * d, h = at(x, z); int rg = region[cellId(x, z)]; if (h < .3f || rg == 3) continue; float q = rnd01(s), r = .13f + .16f * q; if (rnd01(s) < (rg == 2 ? .22f : .05f) && d > 22) r = .5f + 1.5f * q * q; addRock(V(x, h + r * .5f, z), V(0, 0, 0), r, rg == 2 ? BASALT : ROCK, true); } }
    void indices() {
        for (int l = 0; l < 5; l++) for (int mask = 0; mask < 16; mask++) { int s = 1 << l; u32 first = (u32)index.size(); auto at_ = [&](int i, int j) { if ((mask & 1) && i == 0 && (j / s & 1)) j -= s; if ((mask & 2) && i == CS && (j / s & 1)) j -= s; if ((mask & 4) && j == 0 && (i / s & 1)) i -= s; if ((mask & 8) && j == CS && (i / s & 1)) i -= s; return (u32)id(i, j); };
            for (int j = 0; j < CS; j += s) for (int i = 0; i < CS; i += s) { u32 a = at_(i, j), b = at_(i + s, j), c = at_(i, j + s), d = at_(i + s, j + s); u32 q[6] = { a, c, b, b, c, d }; index.insert(index.end(), q, q + 6); } lod[l][mask] = { first, (u32)index.size() - first }; }
    }
    void emitAll() { gpu = land.data(); for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) gpu[id(i, j)] = ground(i, j); }
    // what the camera sees of ground, plants and rocks
    void show(FrameDesc& f) {
        f.tdraw.clear(); f.inst.clear(); f.idraw.clear(); float sx = sqrtf(1 + f.tx * f.tx), sy = sqrtf(1 + f.ty * f.ty); auto seen = [&](vec3 c, float r) { vec3 e = c - f.cam; float z = dot(e, f.f); return z > -r && fabsf(dot(e, f.r)) < z * f.tx + r * sx && fabsf(dot(e, f.u)) < z * f.ty + r * sy; };
        int lv[CH][CH]; for (int j = 0; j < CH; j++) for (int i = 0; i < CH; i++) { float x = (i + .5f) * CS * CELL - HALF, z = (j + .5f) * CS * CELL - HALF, d = sqrtf((x - f.cam.x) * (x - f.cam.x) + (z - f.cam.z) * (z - f.cam.z) + f.cam.y * f.cam.y * .4f); lv[j][i] = d < 85 ? 0 : d < 170 ? 1 : d < 330 ? 2 : 3; }
        for (int k = 0; k < 4; k++) for (int j = 0; j < CH; j++) for (int i = 0; i < CH; i++) { int m = lv[j][i]; if (i) m = tmin(m, lv[j][i - 1] + 1); if (j) m = tmin(m, lv[j - 1][i] + 1); if (i < CH - 1) m = tmin(m, lv[j][i + 1] + 1); if (j < CH - 1) m = tmin(m, lv[j + 1][i] + 1); lv[j][i] = m; }
        for (int j = 0; j < CH; j++) for (int i = 0; i < CH; i++) { if (!seen(V((i + .5f) * CS * CELL - HALF, 25, (j + .5f) * CS * CELL - HALF), 62)) continue; int l = lv[j][i], m = (i && lv[j][i - 1] > l) | (i < CH - 1 && lv[j][i + 1] > l) << 1 | (j && lv[j - 1][i] > l) << 2 | (j < CH - 1 && lv[j + 1][i] > l) << 3; f.tdraw.push_back({ lod[l][m].first, lod[l][m].count, j * CS * N + i * CS }); }
        static std::vector<Inst> bin[NMODEL * 3 + NROCK]; for (auto& b : bin) b.clear();
        for (const Obj& o : obj) { if (!o.alive) continue; float h = MODELS[o.m].top * o.s; vec3 c = o.p + UP * (h * .5f); if (!seen(c, h * .8f + 2)) continue; float d = len(c - f.cam); if (o.kind != K_TREE && (d > 130 || d < .5f + o.s)) continue; if (clearR > 0) { vec3 e = c - f.cam; float z = dot(e, f.f); vec3 y = e - f.f * z; float w = clearR + o.s * 4; if (z < clearZ && dot(y, y) < w * w) continue; } quat q = qaxis(UP, -o.yaw); bin[o.m * 3 + (d < (o.kind == K_TREE ? 26 : 12) ? 0 : d < 105 ? 1 : 2)].push_back({ { o.p.x, o.p.y - .06f, o.p.z }, o.s, { q.x, q.y, q.z, q.w } }); }
        for (const Rk& r : rk) { if (!seen(r.p, r.r)) continue; float d = len(r.p - f.cam); if (d > r.r * 500) continue; bin[NMODEL * 3 + r.mesh].push_back({ { r.p.x, r.p.y, r.p.z }, r.mat == BASALT ? -r.r : r.r, { r.q.x, r.q.y, r.q.z, r.q.w } }); }
        for (int b = 0; b < NMODEL * 3 + NROCK; b++) if (!bin[b].empty()) { Range r = b >= NMODEL * 3 ? rockR[b - NMODEL * 3] : b % 3 == 0 ? near_[b / 3] : b % 3 == 1 ? mid_[b / 3] : far_[b / 3]; f.idraw.push_back({ r.first, r.count, (u32)f.inst.size(), (u32)bin[b].size() }); f.inst.insert(f.inst.end(), bin[b].begin(), bin[b].end()); }
    }
    double total() const { double v = 0; for (int k = 0; k < N * N; k++) { v += L[k] * AREA; for (float y = S[k]; y < S0[k] - 1e-4f; y += .1f) { float e = tmin(.1f, S0[k] - y); v -= e * AREA * MAT[solid(k, y + e / 2)].swell; } } for (const Rk& r : rk) v += rockVol(r.r); return v; }      // loose stuff minus the holes it came from: stays the same whatever happens
};
