// world.h - the island. Every point of the ground is solid material up to S with a loose layer of thickness L on top. Solid ground is
// sand, soil, clay, rock or basalt, depending on where it is and how deep. Loose stuff slides until it is as flat as its kind wants to be.
// The whole island is a grid of 75 cm (World). Around whoever is digging lies a second one of 9 cm (Fine), where spades, buckets and
// blades really cut. What moves in one is passed on to the other, and what was dug finely is remembered when the fine grid moves on.
// Rocks are separate round-ish bodies that roll, bump into each other and fall into the hole.
#pragma once
#include <unordered_map>
#include "ui.h"
#include "models.h"
#include "flora.h"

static const int N = 1025, TN = 64, TS = 16, CH = 16, CS = 64; static const float CELL = 0.75f, HALF = 384, FLOORY = 1.2f, AREA = CELL * CELL, HOLE_R = 1.5f;
static const int FR = 8, WC = 48, FN = WC * FR + 1, FT = 64, FW = FN / FT, AT = FN / TS;      // fine cells in a coarse one, coarse cells the fine grid covers, its size, its tiles for drawing and for sliding
static const float VX = 45, VZ = -128, VR = 108, VH = 92, VC = 15;      // the volcano: middle, radius, height, radius of its crater
enum { MT_THING, MT_GROUND, MT_SEA, MT_SKY, MT_LAVA, MT_RAW, MT_LEAF };
enum { K_TREE, K_WOOD, K_DECO };
enum { SAND, SOIL, CLAY, RUBBLE, ROCK, BASALT, NMAT };
// slope it comes to rest at when loose, slope it stands at untouched, how high a small step holds by sticking together, how much it grows when loosened, bucks for a cubic meter, work to cut a cubic meter
struct Material { const char* name; float rest, stand, coh, swell, pay, hard; vec3 c; };
static const Material MAT[NMAT] = {
    { "sand", .58f, .75f, .01f, 1.05f, 56, .55f, { .86f, .74f, .52f } }, { "soil", .80f, 2.4f, .40f, 1.2f, 80, 1, { .36f, .24f, .15f } }, { "clay", .95f, 7, 1.5f, 1.15f, 96, 2.3f, { .68f, .37f, .22f } },
    { "rubble", .74f, 1.2f, .04f, 1, 112, 1.6f, { .50f, .46f, .43f } }, { "rock", .74f, 1e6f, 9, 1.45f, 112, 9, { .56f, .52f, .48f } }, { "basalt", .74f, 1e6f, 9, 1.45f, 128, 14, { .25f, .23f, .24f } } };
static int looseOf(int m) { return m >= ROCK ? (int)RUBBLE : m; }
static int matAt(int reg, float d, float soil, float clay) { switch (reg) { case 1: return d < 1.5f + soil ? SAND : d < 3 + clay ? CLAY : ROCK; case 2: return d < soil * .4f ? SOIL : BASALT; case 3: return BASALT; } return d < soil ? SOIL : d < soil + clay ? CLAY : ROCK; }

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
struct ModelDef { const char* name; int kind; float smin, smax, top, worth; int zone; float share; };      // zone 0 beach, 1 rainforest. Names with a star are made in flora.h
static const ModelDef MODELS[] = {
    { "coconut palm", K_TREE, .8f, 1.2f, 9, 18, 0, 1.3f }, { "coconut palm", K_TREE, .7f, 1.1f, 9, 18, 0, 1.3f }, { "fan palm", K_TREE, .8f, 1.3f, 11, 22, 1, .5f }, { "tree fern", K_TREE, 1.1f, 2.2f, 3, 10, 1, 1.2f }, { "banana plant", K_TREE, .9f, 1.4f, 4, 12, 1, 1.0f },
    { "bamboo", K_TREE, .9f, 1.5f, 7, 15, 1, .4f }, { "*0", K_TREE, .95f, 1.45f, 15, 40, 1, .6f }, { "*0", K_TREE, .85f, 1.3f, 15, 40, 1, .6f }, { "*1", K_TREE, .8f, 1.3f, 11, 32, 1, .6f }, { "*1", K_TREE, .7f, 1.2f, 11, 32, 1, .6f },
    { "monstera", K_DECO, .8f, 1.5f, 1, 0, 1, 1.5f }, { "forest fern", K_DECO, .9f, 1.8f, 1, 0, 1, 2.4f }, { "hibiscus", K_DECO, .7f, 1.1f, 1, 0, 1, .6f }, { "big leaves", K_DECO, .6f, 1.1f, 1, 0, 1, 1.2f }, { "driftwood", K_WOOD, .4f, .7f, .5f, 8, 0, .8f } };
static const int NMODEL = sizeof MODELS / sizeof MODELS[0], NROCK = 5, NGRASS = 3;
struct Obj { int m; vec3 p; float yaw, s, hp, base; int kind; bool alive; };
struct Rk { vec3 p, v; quat q; float r; u8 mesh, mat; bool sleep; float still; };
static float rockVol(float r) { return 3.0f * r * r * r; }
struct Range { u32 first, count; };
struct Swallow { float vol[NMAT]; int rocks; };

// a grid of solid and loose ground that can be cut into and poured onto
struct Field {
    int n = 0, lo = 1, hi = 0; float cell = 1, area = 1, ox = 0, oz = 0; std::vector<float> S, L; std::vector<u8> lm;      // lm: what the loose layer is, +128 where something heavy drove
    virtual int solid(int k, float y) const = 0; virtual void touch(int k) = 0; virtual ~Field() {}
    float H(int k) const { return S[k] + L[k]; } float px(int k) const { return ox + (k % n) * cell; } float pz(int k) const { return oz + (k / n) * cell; } int cellId(float x, float z) const { return (int)clampf((z - oz) / cell + .5f, 0, n - 1) * n + (int)clampf((x - ox) / cell + .5f, 0, n - 1); }
    int topMat(int k) const { return L[k] > .02f ? lm[k] & 7 : solid(k, S[k] - .005f); }
    void addLoose(int k, float h, int m) { if (h <= 0) return; if (h >= L[k] * .5f) lm[k] = (u8)m; L[k] += h; }
    template <class F> void around(vec3 p, float r, F f) { int i0 = tmax(lo, (int)ceilf((p.x - r - ox) / cell)), i1 = tmin(hi, (int)floorf((p.x + r - ox) / cell)), j0 = tmax(lo, (int)ceilf((p.z - r - oz) / cell)), j1 = tmin(hi, (int)floorf((p.z + r - oz) / cell)); for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { float dx = ox + i * cell - p.x, dz = oz + j * cell - p.z, d2 = dx * dx + dz * dz; if (d2 <= r * r) f(j * n + i, sqrtf(d2)); } }
    // takes everything above y away. out: loose cubic meters of each kind. rip: goes through rock too
    float shave(int k, float y, float* out, bool rip = false) {
        float h = H(k), all = 0; if (y < FLOORY) y = FLOORY; if (h <= y) return 0; float a = tmin(L[k], h - y); if (a > 0) { L[k] -= a; out[lm[k] & 7] += a * area; all += a * area; }
        while (S[k] > y + 1e-4f) { int m = solid(k, S[k] - .004f); if (m >= ROCK && !rip) break; float b = tmin(S[k] - y, .2f), v = b * MAT[m].swell * area; S[k] -= b; out[looseOf(m)] += v; all += v; } if (all > 0) touch(k); return all;
    }
    // how much work that would be, and whether rock is in the way
    float toil(int k, float y, bool rip, bool& rock) const {
        float h = H(k), w = 0; if (y < FLOORY) y = FLOORY; if (h <= y) return 0; float a = tmin(L[k], h - y); w = a * MAT[lm[k] & 7].hard * ((lm[k] & 7) == RUBBLE ? .8f : .4f); for (float s = S[k]; s > y + 1e-4f; s -= .2f) { int m = solid(k, s - .004f); if (m >= ROCK && !rip) { if (s - y > .03f) rock = true; break; } w += tmin(s - y, .2f) * MAT[m].hard; } return w * area;
    }
    // breaks solid ground up where it lies
    float loosen(vec3 p, float r, float v, int& what) { float sum = 0, all = 0; what = topMat(cellId(p.x, p.z)); around(p, r, [&](int k, float d) { if (S[k] > FLOORY) sum += 1.1f - d * d / (r * r); }); if (sum > 0) around(p, r, [&](int k, float d) { if (S[k] <= FLOORY) return; int m = solid(k, S[k] - .005f); float a = tmin(v * (1.1f - d * d / (r * r)) * (.5f + hash2(k, 7)) / sum / area, S[k] - FLOORY); S[k] -= a; addLoose(k, a * MAT[m].swell, looseOf(m)); all += a * area; touch(k); }); return all; }
    void pour(vec3 p, float r, float v, int m) { r = tmax(r, cell * 1.1f); float sum = 0; around(p, r, [&](int, float d) { sum += 1.1f - d / r; }); if (sum > 0) around(p, r, [&](int k, float d) { addLoose(k, v * (1.1f - d / r) / sum / area, m); touch(k); }); }
};
struct Fine;
struct World : Field {
    std::vector<float> S0, shade, na, nb; std::vector<u8> region, soilD, clayD, act, dirty; std::vector<Obj> obj; std::vector<std::vector<int>> tileObj; std::vector<Rk> rk; std::vector<int> uprooted;
    std::vector<MV> digBase[2], digAll[2], dozer, truck; Range near_[NMODEL], mid_[NMODEL], far_[NMODEL], rockR[NROCK], grassR[NGRASS], baseR[2], houseR[2], dozerR, bladeR, truckR; float front = 3; std::vector<DVtx> things, land; std::vector<u32> index; Range lod[5][16]; DVtx* gpu = 0; Fine* F = 0;
    double need = 0; float depth = 0; Swallow got = {}; u32 rs = 4711; int busy = 0; float clearR = 0, clearZ = 0; /* no trees in the way between the camera and a machine */ float loudest = 0; vec3 loudAt = {};
    World() { n = N; cell = CELL; area = AREA; ox = oz = -HALF; hi = N - 2; }
    static int id(int i, int j) { return j * N + i; } static float X(int i) { return i * CELL - HALF; }
    float coarseAt(float x, float z) const { float a = clampf((x + HALF) / CELL, 0, N - 1.01f), b = clampf((z + HALF) / CELL, 0, N - 1.01f); int i = (int)a, j = (int)b; a -= i; b -= j; int k = id(i, j); return lerpf(lerpf(H(k), H(k + 1), a), lerpf(H(k + N), H(k + N + 1), a), b); }
    float at(float x, float z) const; int matHere(vec3 p) const; bool inside(int k) const; Field& pick(vec3 p, float r); void pourAt(vec3 p, float r, float v, int m); void loosenAt(vec3 p, float r, float v, int& what) { pick(p, r).loosen(p, r, v, what); }
    vec3 normAt(float x, float z, float e = .6f) const { return norm(V(at(x - e, z) - at(x + e, z), 2 * e, at(x, z - e) - at(x, z + e))); }
    bool lavaAt(int k) const { return region[k] == 3 && S0[k] - S[k] < .5f && L[k] < .3f; }
    int solid(int k, float y) const override { return matAt(region[k], S0[k] - y, soilD[k] * .03f, clayD[k] * .05f); }

    void generate() {
        const int M = N * N; S.assign(M, 0); L = S; na = nb = S; shade.assign(M, 1); lm.assign(M, SOIL); region.assign(M, 0); soilD = clayD = region; act.assign(TN * TN, 0); dirty = act; tileObj.assign(TN * TN, {});
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
            float x = X(i), z = X(j), d = sqrtf(x * x + z * z), t = 232 + 50 * (fbm(x * .012f + 40, z * .012f) - .5f) - d, h; int k = id(i, j), rg = 0;
            if (t < 0) h = tmax(-14.f, t * .14f); else {      // a bowl: it slopes down to the hole, so what comes loose wants to go there
                float bowl = 2 + .075f * tmin(d, 170.f), hills = 24 * fbm(x * .013f, z * .013f + 20) * smooth(20, 90, d) + 5 * fbm(x * .06f, z * .06f) * smooth(12, 40, d); h = smooth(0, 26, t) * 2.2f + smooth(18, 75, t) * (bowl + hills) + fbm(x * .3f, z * .3f) * .5f * smooth(4, 16, t); }
            h = lerpf(FLOORY, h, smooth(6, 17, d));
            float vx = x - VX, vz = z - VZ, dv = sqrtf(vx * vx + vz * vz), q = dv / VR; if (q < 1.12f) { float gully = lerpf(1, .86f + .28f * vnoise(atan2f(vz, vx) * 6 + 30, dv * .03f) , smooth(VC, VC + 25, dv)), rim = VH * powf(1 - VC / VR, 1.5f), c = dv < VC ? rim - 11 * (1 - powf(dv / VC, 4)) : q < 1 ? VH * powf(1 - q, 1.5f) * gully : 0; c *= smooth(10, 34, d); h += c; if (c > 4 + 3 * vnoise(x * .1f, z * .1f)) rg = 2; if (dv < VC * .82f) rg = 3; }
            if (!rg && t < 34 && h < 3.4f + 1.5f * vnoise(x * .08f, z * .08f)) rg = 1;
            S[k] = h; region[k] = rg; soilD[k] = (u8)(18 + 60 * vnoise(x * .05f, z * .05f + 7)); clayD[k] = (u8)(20 + 150 * smooth(.3f, .8f, vnoise(x * .03f + 3, z * .03f))); na[k] = vnoise(x * .25f, z * .25f); nb[k] = vnoise(x * .04f, z * .04f);
            if (d < HOLE_R - .1f) S[k] = FLOORY - 3;
        }
        S0 = S; double v = 0; for (int k = 0; k < M; k++) for (float y = S[k]; y > FLOORY; y -= .5f) { float e = tmin(.5f, y - FLOORY); v += e * AREA * MAT[solid(k, y - e / 2)].swell; } need = v * .9; depth = (float)(need / (PI * HOLE_R * HOLE_R)); LOG("island: %.0f cubic meters of loose stuff to move, hole %.0f m deep", need, depth);
    }
    vec3 normalAt(int i, int j) const { int a = tmax(i - 1, 0), b = tmin(i + 1, N - 1), c = tmax(j - 1, 0), d = tmin(j + 1, N - 1); return norm(V((H(id(a, j)) - H(id(b, j))) / ((b - a) * CELL), 1, (H(id(i, c)) - H(id(i, d))) / ((d - c) * CELL))); }
    // what a point of the ground looks like. wild: nobody dug here. f, g2: noise, sh: how much light gets there under the plants
    static DVtx paint(vec3 p, vec3 n, int m, int reg, bool wild, float f, float g2, float sh, bool mark) {
        vec3 c = MAT[m].c * (.88f + .24f * f); float rock = m == ROCK || m == BASALT, stones = m == RUBBLE, grass = 0, h = p.y, d2 = p.x * p.x + p.z * p.z;
        if (m == RUBBLE && reg >= 2) c = c * .68f; if (m == SOIL && reg >= 2) c = V(.30f, .26f, .245f) * (.88f + .24f * f);
        if (wild) { if (reg == 1) { grass = smooth(2.6f, 3.6f, h + f); c = mix(c, V(.36f, .44f, .18f), grass); } else if (reg == 0 || m == SOIL) { vec3 green = mix(V(.19f, .27f, .10f), V(.36f, .40f, .18f), f * .6f + g2 * .4f); float bare = 1 - smooth(.62f, .8f, n.y); if (d2 < 260) bare = tmax(bare, 1 - smooth(6, 15, sqrtf(d2) + f * 4)); if (reg == 2) bare = tmax(bare, smooth(18, 42, h + f * 16)); c = mix(green, reg == 2 ? V(.33f, .28f, .26f) : V(.42f, .30f, .19f), bare); grass = 1 - bare; } }
        if (mark) c = c * .74f; if (h < .25f) c = c * .78f; return mk(p, n, c * (.45f + .55f * sh), MT_GROUND, rock, stones, grass);
    }
    DVtx ground(int i, int j) const {
        int k = id(i, j); float x = X(i), z = X(j), h = H(k); vec3 n = normalAt(i, j); if (lavaAt(k)) return mk(V(x, h, z), n, V(1, .4f, .1f), MT_LAVA);
        return paint(V(x, inside(k) ? h - 60 : h, z), n, topMat(k), region[k], L[k] < .05f && S0[k] - S[k] < .06f, na[k], nb[k], shade[k], false);      // below the fine ground it hides far down
    }
    void touch(int k) override { int i = k % N, j = k / N, ti = tmin(i / TS, TN - 1), tj = tmin(j / TS, TN - 1), t = tj * TN + ti; act[t] = 12; dirty[t] = 1; if (i % TS == 0 && ti) act[t - 1] = 12, dirty[t - 1] = 1; if (j % TS == 0 && tj) act[t - TN] = 12, dirty[t - TN] = 1; if (i % TS == TS - 1 && ti < TN - 1) act[t + 1] = 12, dirty[t + 1] = 1; if (j % TS == TS - 1 && tj < TN - 1) act[t + TN] = 12, dirty[t + TN] = 1; }
    void upload() {      // rewrite what changed
        for (int t = 0; t < TN * TN; t++) if (dirty[t]) { dirty[t] = 0; int ti = t % TN, tj = t / TN; for (int j = tj * TS; j <= tj * TS + TS; j++) for (int i = ti * TS; i <= ti * TS + TS; i++) gpu[id(i, j)] = ground(i, j);
            for (int o : tileObj[t]) { Obj& b = obj[o]; if (!b.alive) continue; int k = cellId(b.p.x, b.p.z); b.p.y = at(b.p.x, b.p.z); if (b.base - S[k] > .55f || L[k] > (b.kind == K_TREE ? 2.5f : .5f)) uprooted.push_back(o); } }
    }
    void swallow(float vol, int m) { got.vol[m] += vol; }
    // one step of everything loose, on the coarse grid. Solid ground that is too steep for what it is made of breaks off and becomes loose
    void slide(int step) {
        busy = 0; static const int DD[2][4][2] = { { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } }, { { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } } }; const auto& D = DD[step & 1]; const float len_ = step & 1 ? 1.414f : 1;      // straight and diagonal by turns, or heaps would be pyramids
        for (int t = 0; t < TN * TN; t++) { if (!act[t]) continue; act[t]--; busy++; int ti = t % TN, tj = t / TN, i0 = tmax(1, ti * TS), i1 = tmin(N - 2, ti * TS + TS - 1), j0 = tmax(1, tj * TS), j1 = tmin(N - 2, tj * TS + TS - 1);
            for (int q = 0; q < TS * TS; q++) { int i = i0 + (step & 1 ? TS - 1 - q % TS : q % TS), j = j0 + (step & 2 ? TS - 1 - q / TS : q / TS); if (i > i1 || j > j1) continue; int k = id(i, j); float h = H(k); bool in = inside(k);
                for (int e = 0; e < 4; e++) {
                    const int* d = D[(e + (step >> 1)) & 3]; int b = k + d[0] + d[1] * N; float hb = H(b), dh = h - hb; if (dh < .3f || (in && inside(b))) continue; bool moved = false; int m0 = lm[k] & 7;
                    if (L[k] > .001f) { float lim = MAT[m0].rest * CELL * len_; if (h < .1f) lim *= .6f; float over = dh - lim; if (over > .015f) { float m = tmin(L[k], over * (m0 == CLAY ? .12f : m0 == SAND ? .3f : .24f)); L[k] -= m; addLoose(b, m, m0); moved = true; } }
                    float over = S[k] - hb; if (over > .5f) { int sm = solid(k, S[k] - .02f); over -= MAT[sm].stand * CELL * len_; if (over > .03f && S[k] > FLOORY + .05f) { float m = tmin(over * .35f, .6f); S[k] -= m; addLoose(k, m * MAT[sm].swell, looseOf(sm)); moved = true; } }
                    if (moved) { h = H(k); touch(k); touch(b); } } } }
        int c = (N - 1) / 2; for (int j = c - 2; j <= c + 2; j++) for (int i = c - 2; i <= c + 2; i++) { int k = id(i, j); if (S[k] < FLOORY - 2 && L[k] > 0 && !inside(k)) { swallow(L[k] * AREA, lm[k] & 7); L[k] = 0; touch(k); } }
    }

    // ---- rocks
    void addRock(vec3 p, vec3 v, float r, int mat, bool sleep = false) {
        if (rk.size() >= 5000) { int b = -1; for (int t = 0; t < 40; t++) { int i = (int)(rnd01(rs) * rk.size()); if (rk[i].sleep && (b < 0 || rk[i].r < rk[b].r)) b = i; } if (b < 0) { pourAt(p, r * 2, rockVol(r), RUBBLE); return; } pourAt(rk[b].p, rk[b].r * 2, rockVol(rk[b].r), RUBBLE); rk[b] = rk.back(); rk.pop_back(); }
        Rk k; k.p = p; k.v = v; k.r = r; k.mat = (u8)mat; k.mesh = (u8)(rnd01(rs) * NROCK * .999f); k.q = qnorm({ rnd01(rs) - .5f, rnd01(rs) - .5f, rnd01(rs) - .5f, rnd01(rs) - .5f }); k.sleep = sleep; k.still = 0; rk.push_back(k);
    }
    void dropRock(int i) { rk[i] = rk.back(); rk.pop_back(); }
    void split(int i, vec3 push, float hard) { Rk a = rk[i]; dropRock(i); float left = rockVol(a.r); int n = a.r > .5f ? 5 : 3; for (int k = 0; k < n && a.r > .22f; k++) { float r = a.r * (.38f + .2f * rnd01(rs)); if (rockVol(r) > left) break; left -= rockVol(r); vec3 d = V(rnd01(rs) - .5f, rnd01(rs) * .6f, rnd01(rs) - .5f); addRock(a.p + d * a.r, a.v + push + d * hard, r, a.mat); } pourAt(a.p, a.r * 1.5f, left, RUBBLE); }
    void wake(vec3 p, float r) { for (Rk& k : rk) if (k.sleep && len(k.p - p) < r + k.r) k.sleep = false, k.still = 0; }
    std::vector<int> head, next_; bool stirs(vec3 p) const;
    void roll(float dt) {
        const int HN = 4096; head.assign(HN, -1); next_.assign(rk.size(), -1); auto cell = [&](int x, int z) { return ((u32)x * 73856093u ^ (u32)z * 19349663u) & (HN - 1); }; const float G = 2.6f; loudest = 0;
        for (int i = 0; i < (int)rk.size(); i++) { u32 c = cell((int)floorf(rk[i].p.x / G), (int)floorf(rk[i].p.z / G)); next_[i] = head[c]; head[c] = i; }
        for (int i = 0; i < (int)rk.size(); i++) {
            Rk& a = rk[i]; if (a.sleep) { if (stirs(a.p) && at(a.p.x, a.p.z) + a.r * .8f - a.p.y < -.05f - a.r * .1f) a.sleep = false, a.still = 0; else continue; }
            a.v.y -= 9.8f * dt; a.p += a.v * dt; float d = sqrtf(a.p.x * a.p.x + a.p.z * a.p.z), g = at(a.p.x, a.p.z); vec3 n; bool hole = d < HOLE_R + .6f && a.p.y > FLOORY - 25;
            if (hole) { if (a.r < 1.3f && (d + a.r * .6f < HOLE_R || a.p.y < FLOORY)) { float lim = HOLE_R - a.r; if (d > lim && lim > 0) { a.p.x *= lim / d; a.p.z *= lim / d; a.v.x *= -.3f; a.v.z *= -.3f; } if (a.p.y < FLOORY - 18) a.still = -99; continue; } if (g < FLOORY) g = FLOORY; n = UP; if (a.r < 1.3f) { a.v.x -= a.p.x * 5 * dt; a.v.z -= a.p.z * 5 * dt; } } else n = normAt(a.p.x, a.p.z, tmax(.3f, a.r * .8f));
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
        Field& g = pick(p, R * 2.4f); double thrown[NMAT] = {}, moved = 0; g.around(p, R, [&](int k, float d) { float bot = tmax(p.y - sqrtf(tmax(0.f, R * R - d * d)) * (.72f + .16f * vnoise(g.px(k) * 1.7f, g.pz(k) * 1.7f)), FLOORY); float top = g.H(k), lo_ = tmax(0.f, tmin(g.L[k], top - bot)); if (g.S[k] < FLOORY - 2) return; if (lo_ > 0) { g.L[k] -= lo_ * .6f; thrown[g.lm[k] & 7] += lo_ * .6f * g.area; moved += lo_ * .6f * g.area; } while (g.S[k] > bot + .01f) { int m = g.solid(k, g.S[k] - .02f); float e = tmin(.5f, g.S[k] - bot); g.S[k] -= e; moved += e * MAT[m].swell * g.area; thrown[looseOf(m)] += e * MAT[m].swell * g.area * .55; g.addLoose(k, e * MAT[m].swell * .45f, looseOf(m)); } g.touch(k); });
        bool dark = region[cellId(p.x, p.z)] >= 2; double rv = thrown[RUBBLE] * .45; int n = (int)tmin(90.f, 8 + R * 6); for (int i = 0; i < n && rv > .02; i++) { float q = rnd01(rs), r = tmin(R * (.03f + .11f * q * q * q), 2.2f); if (rockVol(r) > rv) continue; rv -= rockVol(r); thrown[RUBBLE] -= rockVol(r); float a = rnd01(rs) * 6.283f, e = .5f + rnd01(rs), s = (5 + 2.2f * sqrtf(R) * rnd01(rs) * 2) / (.7f + r * .5f); vec3 q3 = p + V(cosf(a), 0, sinf(a)) * (R * .7f * rnd01(rs)); q3.y = at(q3.x, q3.z) + r + .5f; addRock(q3, V(cosf(a) * s * .7f, s * e, sinf(a) * s * .7f), r, dark ? BASALT : ROCK); }
        for (int m = 0; m < NMAT; m++) if (thrown[m] > 0) { float sum = 0; auto w = [&](int k, float d) { return d < R * .7f ? 0.f : (2.4f * R - d) / R * (.35f + vnoise(g.px(k) * .7f, g.pz(k) * .7f)); }; g.around(p, 2.4f * R, [&](int k, float d) { sum += w(k, d); }); if (sum > 0) g.around(p, 2.4f * R, [&](int k, float d) { float a = w(k, d); if (a > 0) { g.addLoose(k, (float)thrown[m] * a / sum / g.area, m); g.touch(k); } }); }
        for (int i = (int)rk.size() - 1; i >= 0; i--) { vec3 e = rk[i].p - p; float d = len(e); if (d > R * 1.8f || rk[i].v.y > 3) continue; vec3 push = (norm(e) + V(0, .8f, 0)) * ((1.9f * R - d) / R * 7 / (.6f + rk[i].r)); if (d < R && rk[i].r > .35f) split(i, push, 5); else { rk[i].v += push; rk[i].sleep = false; rk[i].still = 0; } } return (float)moved;
    }

    // ---- what grows, and the pictures of everything
    static vec3 rot(quat q, vec3 v) { vec3 a = V(q.x, q.y, q.z), t = cross(a, v) * 2; return v + t * q.w + cross(a, t); }
    static DVtx plain(const MV& a, bool plant = false) { DVtx v; v.x = a.p[0]; v.y = a.p[1]; v.z = a.p[2]; v.u = v.v = 0; v.r = a.c[0]; v.g = a.c[1]; v.b = a.c[2]; v.m = plant && a.c[1] > a.c[0] * 1.08f && a.c[1] > a.c[2] ? MT_LEAF : MT_THING; v.nx = a.n[0]; v.ny = a.n[1]; v.nz = a.n[2]; v.pad = 0; return v; }
    Range thin(const std::vector<MV>& m, int every) {      // from afar: fewer triangles, each larger
        Range r = { (u32)things.size(), 0 }; float g = sqrtf((float)every) * .92f; for (size_t t = 0; t + 2 < m.size(); t += 3) { if ((hash2((int)t, 5) * every) >= 1) continue; vec3 c = V(0, 0, 0); for (int k = 0; k < 3; k++) c += V(m[t + k].p[0], m[t + k].p[1], m[t + k].p[2]) * (1 / 3.f); for (int k = 0; k < 3; k++) { DVtx v = plain(m[t + k], true); v.x = c.x + (v.x - c.x) * g; v.y = c.y + (v.y - c.y) * g; v.z = c.z + (v.z - c.z) * g; things.push_back(v); } } r.count = (u32)things.size() - r.first; return r;
    }
    Range rockMesh(int which) {      // a dented ball, cut flat on some sides
        Range r = { (u32)things.size(), 0 }; vec3 cut[9]; float cd[9]; u32 s = 91 + which * 777; for (int i = 0; i < 9; i++) { cut[i] = norm(V(rnd01(s) - .5f, rnd01(s) - .5f, rnd01(s) - .5f)); cd[i] = .66f + .22f * rnd01(s); }
        const int A = 18, B = 12; auto P = [&](int i, int j) { float a = (i % A) * 2 * PI / A, b = j * PI / B; vec3 d = V(sinf(b) * cosf(a), cosf(b), sinf(b) * sinf(a)); float l = .95f + .2f * wobble(d.x * 2 + which * 7, d.y * 2, d.z * 2) + .06f * wobble(d.x * 7, d.y * 7 + which, d.z * 7); for (int k = 0; k < 9; k++) { float e = dot(d, cut[k]); if (e > .05f) l = tmin(l, (cd[k] + .03f * wobble(d.x * 6, d.y * 6, d.z * 6)) / e); } return d * l; };
        auto nrm = [&](int i, int j) { if (j == 0) return UP; if (j == B) return -UP; vec3 n = cross(P(i, j + 1) - P(i, j - 1), P(i + 1, j) - P(i + A - 1, j)); if (dot(n, P(i, j)) < 0) n = -n; return norm(n); };
        for (int j = 0; j < B; j++) for (int i = 0; i < A; i++) { vec3 q[4] = { P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1) }, sn[4] = { nrm(i, j), nrm(i + 1, j), nrm(i + 1, j + 1), nrm(i, j + 1) }; for (int t = 0; t < 2; t++) { int ix[3] = { 0, 1 + t, 2 + t }; vec3 n = cross(q[ix[1]] - q[0], q[ix[2]] - q[0]); if (dot(n, n) < 1e-10f) continue; n = norm(n); if (dot(n, q[0] + q[ix[1]] + q[ix[2]]) < 0) n = -n; for (int e : ix) { float k = .40f + .10f * wobble(q[e].x * 5 + which * 9, q[e].y * 5, q[e].z * 5); things.push_back(mk(q[e], norm(mix(n, sn[e], .55f)), V(k, k * .96f, k * .92f), MT_THING, 1)); } } }
        r.count = (u32)things.size() - r.first; return r;
    }
    Range flora(int kind, u32 seed, int lod_) { Range r = { (u32)things.size(), 0 }; Flora f(things, seed); if (lod_ < 0) f.grass(kind); else f.tree(kind, lod_); r.count = (u32)things.size() - r.first; return r; }
    void plant() {
        std::vector<MV> mesh; for (int i = 0; i < NMODEL; i++) {
            if (MODELS[i].name[0] == '*') { int kind = MODELS[i].name[1] - '0'; near_[i] = flora(kind, i, 0); mid_[i] = flora(kind, i, 1); far_[i] = flora(kind, i, 2); }
            else { growModel(MODELS[i].name, 7 + i * 3, mesh); std::vector<MV> best; growModel(MODELS[i].name, 7 + i * 3, best, true); if (best.size() > 70000) best = mesh; near_[i] = { (u32)things.size(), (u32)best.size() }; for (MV& v : best) things.push_back(plain(v, true)); mid_[i] = { (u32)things.size(), (u32)mesh.size() }; for (MV& v : mesh) things.push_back(plain(v, true)); far_[i] = thin(mesh, mesh.size() < 900 ? 3 : 6); }
            LOG("%s: %u, %u, %u corners", MODELS[i].name, near_[i].count, mid_[i].count, far_[i].count); }
        growMachine("mini digger", 3, digBase[0], digAll[0]); growMachine("excavator", 5, digBase[1], digAll[1]); growModel("bulldozer", 3, dozer); growModel("dump truck", 3, truck); { std::vector<MV> t2; for (size_t t = 0; t + 2 < truck.size(); t += 3) { const u8* c = truck[t].c; if (c[0] > 50 && c[2] > c[0] * .38f && c[0] > c[2] * 1.2f) continue; t2.insert(t2.end(), truck.begin() + t, truck.begin() + t + 3); } LOG("truck: %d of %d corners were its cargo", (int)(truck.size() - t2.size()), (int)truck.size()); truck.swap(t2); }      // ggscapes sends it loaded, ours comes empty
        { std::vector<MV> body, blade; float z0 = 0; for (MV& v : dozer) z0 = tmin(z0, v.p[2]); front = -z0; for (size_t t = 0; t + 2 < dozer.size(); t += 3) { bool b = true; for (int e = 0; e < 3; e++) if (dozer[t + e].p[2] > z0 + .62f) b = false; auto& to = b ? blade : body; to.insert(to.end(), dozer.begin() + t, dozer.begin() + t + 3); } auto add = [&](const std::vector<MV>& m) { Range r = { (u32)things.size(), (u32)m.size() }; for (const MV& v : m) things.push_back(plain(v)); return r; }; baseR[0] = add(digBase[0]); houseR[0] = add(digAll[0]); baseR[1] = add(digBase[1]); houseR[1] = add(digAll[1]); dozerR = add(body); bladeR = add(blade); truckR = add(truck); LOG("bulldozer: front at %.2f, blade %d of %d corners", front, (int)blade.size(), (int)dozer.size()); } for (int i = 0; i < NROCK; i++) rockR[i] = rockMesh(i); for (int i = 0; i < NGRASS; i++) grassR[i] = flora(i, 60 + i, -1); LOG("%d corners of things, digger %d", (int)things.size(), (int)(digBase[1].size() + digAll[1].size()));
        u32 seed = 12345; float sum = 0; for (const ModelDef& m : MODELS) sum += m.share; std::vector<std::vector<int>> grid(200 * 200);
        for (int tries = 0; tries < 60000 && obj.size() < 8000; tries++) {
            float r = rnd01(seed) * sum; int m = 0; while (m < NMODEL - 1 && r > MODELS[m].share) r -= MODELS[m++].share; const ModelDef& d = MODELS[m]; float x = (rnd01(seed) * 2 - 1) * 255, z = (rnd01(seed) * 2 - 1) * 255, h = coarseAt(x, z), hr = sqrtf(x * x + z * z), thick = vnoise(x * .03f + 50, z * .03f); int k = cellId(x, z), rg = region[k]; if (hr < 15 || rg == 3) continue;
            if (d.zone == 0 ? (rg != 1 || h < .5f) : (rg == 1 || h > 42 || normAt(x, z).y < .75f || (rg == 2 && rnd01(seed) < h / 45))) continue; if (d.zone == 1 && thick < .42f && rnd01(seed) < .85f) continue; float gap = d.kind == K_TREE ? 4.8f : 1.1f; int gx = (int)((x + 256) / 2.56f), gz = (int)((z + 256) / 2.56f); bool ok = true; for (int a = tmax(0, gz - 2); a <= tmin(199, gz + 2) && ok; a++) for (int b = tmax(0, gx - 2); b <= tmin(199, gx + 2) && ok; b++) for (int o : grid[a * 200 + b]) { vec3 e = flat(obj[o].p - V(x, 0, z)); float g = obj[o].kind == d.kind ? gap : 1.2f; if (dot(e, e) < g * g) { ok = false; break; } } if (!ok) continue;
            Obj o = { m, V(x, h, z), rnd01(seed) * 6.28f, lerpf(d.smin, d.smax, rnd01(seed)), 4, S[k], d.kind, true }; grid[gz * 200 + gx].push_back((int)obj.size()); tileObj[tmin(k / N / TS, TN - 1) * TN + tmin(k % N / TS, TN - 1)].push_back((int)obj.size()); obj.push_back(o);
            if (d.kind != K_WOOD) { float R = d.kind == K_TREE ? 3.2f * o.s : 1.0f; around(o.p, R, [&](int q, float e) { e /= R; shade[q] = tmax(.45f, shade[q] * lerpf(.7f, 1, e * e)); }); } }
        LOG("%d plants", (int)obj.size());
    }
    void strew() { rk.clear(); u32 s = 777; for (int t = 0; t < 9000 && rk.size() < 1900; t++) { float a = rnd01(s) * 6.283f, d = 7 + 225 * rnd01(s) * (t < 420 ? .16f : 1), x = cosf(a) * d, z = sinf(a) * d, h = coarseAt(x, z); int rg = region[cellId(x, z)]; if (h < .3f || rg == 3) continue; float q = rnd01(s), r = .11f + .13f * q; if (rnd01(s) < (rg == 2 ? .22f : .05f) && d > 22) r = .5f + 1.5f * q * q; addRock(V(x, h + r * .55f, z), V(0, 0, 0), r, rg == 2 ? BASALT : ROCK, true); } }
    void indices() {
        for (int l = 0; l < 5; l++) for (int mask = 0; mask < 16; mask++) { int s = 1 << l; u32 first = (u32)index.size(); auto at_ = [&](int i, int j) { if ((mask & 1) && i == 0 && (j / s & 1)) j -= s; if ((mask & 2) && i == CS && (j / s & 1)) j -= s; if ((mask & 4) && j == 0 && (i / s & 1)) i -= s; if ((mask & 8) && j == CS && (i / s & 1)) i -= s; return (u32)id(i, j); };
            for (int j = 0; j < CS; j += s) for (int i = 0; i < CS; i += s) { u32 a = at_(i, j), b = at_(i + s, j), c = at_(i, j + s), d = at_(i + s, j + s); u32 q[6] = { a, c, b, b, c, d }; index.insert(index.end(), q, q + 6); } lod[l][mask] = { first, (u32)index.size() - first }; }
    }
    void emitAll() { gpu = land.data(); for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) gpu[id(i, j)] = ground(i, j); }
    void show(FrameDesc& f);
    double total() const { double v = 0; for (int k = 0; k < N * N; k++) { v += L[k] * AREA; for (float y = S[k]; y < S0[k] - 1e-4f; y += .1f) { float e = tmin(.1f, S0[k] - y); v -= e * AREA * MAT[solid(k, y + e / 2)].swell; } } for (const Rk& r : rk) v += rockVol(r.r); return v; }      // loose stuff minus the holes it came from: stays the same whatever happens
};

struct Det { std::vector<short> s, l; std::vector<u8> m; };      // what a piece of 6 x 6 m looked like when the fine grid left it, in mm from what the coarse grid says
struct Fine : Field {
    World& w; int cx = 0, cz = 0; bool on = false; std::vector<float> S_, L_, S0, sd, cd, sh, na, nb; std::vector<u8> reg, gr, act, chg, dirty; std::vector<float> cS, cL; std::unordered_map<int, Det> kept; std::vector<u8> mod; DVtx* gpu = 0; std::vector<u32> index; int busy = 0;
    Fine(World& w_) : w(w_) { n = FN; cell = CELL / FR; area = cell * cell; lo = 9; hi = FN - 10; size_t M = FN * FN; S.assign(M, 0); L = S_ = L_ = S0 = sd = cd = sh = na = nb = S; lm.assign(M, 0); reg = gr = lm; act.assign(AT * AT, 0); chg = act; dirty.assign(FW * FW, 0); cS.assign((WC + 1) * (WC + 1), 0); cL = cS; mod.assign(128 * 128, 0); const int Q = FT + 1; for (int j = 0; j < FT; j++) for (int i = 0; i < FT; i++) { u32 a = j * Q + i, q[6] = { a, a + Q, a + 1, a + 1, a + Q, a + Q + 1 }; index.insert(index.end(), q, q + 6); } }
    static size_t verts() { return (size_t)FW * FW * (FT + 1) * (FT + 1); }
    int solid(int k, float y) const override { return matAt(reg[k], S0[k] - y, sd[k], cd[k]); }
    void touch(int k) override { mark(k); int i = k % FN, j = k / FN; chg[tmin(j / TS, AT - 1) * AT + tmin(i / TS, AT - 1)] = 1; int gx = (cx * FR + i) / FT, gz = (cz * FR + j) / FT; mod[gz * 128 + gx] = 1; }
    void mark(int k) { int i = k % FN, j = k / FN; for (int b = (j - 1) / TS; b <= (j + 1) / TS; b++) for (int a = (i - 1) / TS; a <= (i + 1) / TS; a++) if (a >= 0 && b >= 0 && a < AT && b < AT) act[b * AT + a] = 25; for (int b = (j - 1) / FT; b <= (j + 1) / FT; b++) for (int a = (i - 1) / FT; a <= (i + 1) / FT; a++) if (a < FW && b < FW) dirty[b * FW + a] = 1; }
    bool holds(vec3 p, float r) const { float a = p.x - ox, b = p.z - oz, e = r + cell * 10, m = WC * CELL; return on && a > e && b > e && a < m - e && b < m - e; }
    float vh(int i, int j) const { int e = tmin(tmin(i, j), tmin(FN - 1 - i, FN - 1 - j)); float h = H(j * FN + i); return e >= FR ? h : lerpf(w.coarseAt(ox + i * cell, oz + j * cell), h, e / (float)FR); }
    float at(float x, float z) const { float a = (x - ox) / cell, b = (z - oz) / cell; int i = (int)a, j = (int)b; if (i < FR || j < FR || i > FN - 2 - FR || j > FN - 2 - FR) { i = tmin(i, FN - 2); j = tmin(j, FN - 2); a -= i; b -= j; return lerpf(lerpf(vh(i, j), vh(i + 1, j), a), lerpf(vh(i, j + 1), vh(i + 1, j + 1), a), b); } a -= i; b -= j; int k = j * FN + i; return lerpf(lerpf(H(k), H(k + 1), a), lerpf(H(k + FN), H(k + FN + 1), a), b); }
    bool in(float x, float z) const { return on && x > ox && z > oz && x < ox + WC * CELL - .001f && z < oz + WC * CELL - .001f; }

    void fill(int i0, int i1, int j0, int j1) {      // makes fine ground out of the coarse, plus what is remembered of it
        for (int j = j0; j < j1; j++) for (int i = i0; i < i1; i++) {
            int gx = cx * FR + i, gz = cz * FR + j, ci = gx / FR, cj = gz / FR, k = j * FN + i, c = World::id(ci, cj); float a = (gx % FR) / (float)FR, b = (gz % FR) / (float)FR, W0 = (1 - a) * (1 - b), W1 = a * (1 - b), W2 = (1 - a) * b, W3 = a * b, x = ox + i * cell, z = oz + j * cell; auto get = [&](const auto& v) { return v[c] * W0 + v[c + 1] * W1 + v[c + N] * W2 + v[c + N + 1] * W3; };
            float n1 = vnoise(x * 1.3f, z * 1.3f), n2 = vnoise(x * 4.1f + 9, z * 4.1f), s = get(w.S), l = get(w.L), d2 = x * x + z * z; S0[k] = get(w.S0); sd[k] = get(w.soilD) * .03f + (n2 - .5f) * .08f; cd[k] = get(w.clayD) * .05f; sh[k] = get(w.shade); na[k] = get(w.na); nb[k] = get(w.nb); reg[k] = w.region[w.cellId(x + (n1 - .5f) * 1.5f, z + (n2 - .5f) * 1.5f)];
            float bump = ((n1 - .5f) * .11f + (n2 - .5f) * .045f) * smooth(36, 90, d2) * (reg[k] == 1 ? .5f : 1); if (S0[k] < 0) bump = 0; S0[k] += bump; lm[k] = w.lm[c] & 7;
            auto it = kept.empty() ? kept.end() : kept.find((gz / FT) * 128 + gx / FT); if (it != kept.end()) { int q = (gz % FT) * FT + gx % FT; s += it->second.s[q] * .001f; l += it->second.l[q] * .001f; lm[k] = it->second.m[q]; if (l < 0) { s += l; l = 0; } } else s += bump * smooth(.8f, .2f, S0[k] - bump - s);
            if (d2 < HOLE_R * HOLE_R) { s = FLOORY - 3; l = 0; } else if (d2 < 7) { s = tmax(s, FLOORY); if (S0[k] < FLOORY) S0[k] = FLOORY; } S[k] = S_[k] = s; L[k] = L_[k] = l; gr[k] = 0; }
    }
    void keep(int ti, int tj) {
        int gx = cx / FR + ti, gz = cz / FR + tj; if (!mod[gz * 128 + gx]) return; if (kept.size() > 5000) kept.erase(kept.begin()); Det& d = kept[gz * 128 + gx]; d.s.resize(FT * FT); d.l.resize(FT * FT); d.m.resize(FT * FT);
        for (int j = 0; j < FT; j++) for (int i = 0; i < FT; i++) { int a = ti * FT + i, b = tj * FT + j, k = b * FN + a, c = World::id(cx + a / FR, cz + b / FR), q = j * FT + i; float u = (a % FR) / (float)FR, v = (b % FR) / (float)FR; auto get = [&](const std::vector<float>& e) { return lerpf(lerpf(e[c], e[c + 1], u), lerpf(e[c + N], e[c + N + 1], u), v); }; d.s[q] = (short)clampf((S[k] - get(w.S)) * 1000, -32000, 32000); d.l[q] = (short)clampf((L[k] - get(w.L)) * 1000, -32000, 32000); d.m[q] = lm[k]; }
    }
    void keepAll() { if (on) { up(); for (int b = 0; b < FW; b++) for (int a = 0; a < FW; a++) keep(a, b); } }
    void coarseDirty() { for (int j = cz / TS; j <= (cz + WC) / TS; j++) for (int i = cx / TS; i <= (cx + WC) / TS; i++) if (i < TN && j < TN) w.dirty[j * TN + i] = 1; }
    template <class T> void shift(std::vector<T>& v, int dx, int dz) { std::vector<T> t(v.size()); int a = tmax(0, -dx), b = tmin(FN, FN - dx); for (int j = tmax(0, -dz); j < tmin(FN, FN - dz); j++) memcpy(&t[j * FN + a], &v[(j + dz) * FN + a + dx], (b - a) * sizeof(T)); v.swap(t); }
    void center(vec3 p, bool force = false) {      // moves along with whoever digs
        auto to = [](float x) { return (int)clampf(floorf((x + HALF) / CELL / FR + .5f) * FR - WC / 2, FR, N - 1 - WC - FR); }; int nx = to(p.x), nz = to(p.z); if (on && !force) { if (fabsf(p.x - (World::X(cx) + 18)) < 4.6f && fabsf(p.z - (World::X(cz) + 18)) < 4.6f) return; if (nx == cx && nz == cz) return; } if (force) on = false;
        int dx = (nx - cx) * FR, dz = (nz - cz) * FR; bool some = on && abs(dx) < FN - 1 && abs(dz) < FN - 1; if (on) { up(); for (int b = 0; b < FW; b++) for (int a = 0; a < FW; a++) { int na_ = a - dx / FT, nb_ = b - dz / FT; if (na_ < 0 || nb_ < 0 || na_ >= FW || nb_ >= FW) keep(a, b); } coarseDirty(); }
        if (some) { shift(S, dx, dz); shift(L, dx, dz); shift(S0, dx, dz); shift(sd, dx, dz); shift(cd, dx, dz); shift(sh, dx, dz); shift(na, dx, dz); shift(nb, dx, dz); shift(lm, dx, dz); shift(reg, dx, dz); shift(gr, dx, dz); S_ = S; L_ = L; }
        cx = nx; cz = nz; ox = World::X(cx); oz = World::X(cz); for (int b = 0; b < FW; b++) for (int a = 0; a < FW; a++) { int oa = a + dx / FT, ob = b + dz / FT; if (!some || oa < 0 || ob < 0 || oa >= FW || ob >= FW) fill(a * FT, a * FT + FT, b * FT, b * FT + FT); } fill(FN - 1, FN, 0, FN); fill(0, FN, FN - 1, FN);
        for (int j = 0; j <= WC; j++) for (int i = 0; i <= WC; i++) { int k = World::id(cx + i, cz + j); cS[j * (WC + 1) + i] = w.S[k]; cL[j * (WC + 1) + i] = w.L[k]; } on = true; std::fill(act.begin(), act.end(), (u8)12); std::fill(chg.begin(), chg.end(), (u8)0); std::fill(dirty.begin(), dirty.end(), (u8)1); coarseDirty();
    }
    void up() {      // what changed here is passed on to the coarse grid
        const float q = 1.f / (FR * FR); for (int t = 0; t < AT * AT; t++) if (chg[t]) { chg[t] = 0; for (int j = t / AT * TS; j < t / AT * TS + TS; j++) for (int i = t % AT * TS; i < t % AT * TS + TS; i++) { int k = j * FN + i; float ds = S[k] - S_[k], dl = L[k] - L_[k]; if (ds == 0 && dl == 0) continue; S_[k] = S[k]; L_[k] = L[k]; int ci = i / FR, cj = j / FR; float a = (i % FR) / (float)FR, b = (j % FR) / (float)FR, wt[4] = { (1 - a) * (1 - b) * q, a * (1 - b) * q, (1 - a) * b * q, a * b * q }; for (int e = 0; e < 4; e++) if (wt[e] > 0) { int ii = ci + (e & 1), jj = cj + (e >> 1), c = World::id(cx + ii, cz + jj), s = jj * (WC + 1) + ii; w.S[c] += ds * wt[e]; cS[s] += ds * wt[e]; if (dl > 0 && w.L[c] < .05f) w.lm[c] = lm[k] & 7; w.L[c] += dl * wt[e]; cL[s] += dl * wt[e]; w.touch(c); } } }
    }
    void down() {      // and the other way: what happened to the coarse grid around here
        for (int j = 0; j <= WC; j++) for (int i = 0; i <= WC; i++) { int c = World::id(cx + i, cz + j), s = j * (WC + 1) + i; float ds = w.S[c] - cS[s], dl = w.L[c] - cL[s]; if (fabsf(ds) < 1e-5f && fabsf(dl) < 1e-5f) continue; cS[s] = w.S[c]; cL[s] = w.L[c]; for (int y = tmax(0, j * FR - FR + 1); y < tmin(FN, j * FR + FR); y++) for (int x = tmax(0, i * FR - FR + 1); x < tmin(FN, i * FR + FR); x++) { float t = (1 - fabsf((float)(x - i * FR)) / FR) * (1 - fabsf((float)(y - j * FR)) / FR); int k = y * FN + x; float l0 = L[k], l = l0 + dl * t, s0 = S[k]; S[k] += ds * t; if (l < 0) { S[k] += l; l = 0; } if (dl > 0 && l0 < .02f) lm[k] = w.lm[c] & 7; L[k] = l; S_[k] += S[k] - s0; L_[k] += l - l0; } mark(tmin(j * FR, FN - 2) * FN + tmin(i * FR, FN - 2)); mark(tmax(j * FR - FR + 1, 1) * FN + tmax(i * FR - FR + 1, 1)); }
    }
    void slide(int step) {
        busy = 0; static const int DD[2][4][2] = { { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } }, { { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } } }; const auto& D = DD[step & 1]; const float ln = step & 1 ? 1.414f : 1, C8 = cell * 8 * ln;
        for (int t = 0; t < AT * AT; t++) { if (!act[t]) continue; act[t]--; busy++; int i0 = t % AT * TS, j0 = t / AT * TS;
            for (int q = 0; q < TS * TS; q++) { int i = i0 + (step & 1 ? TS - 1 - q % TS : q % TS), j = j0 + (step & 2 ? TS - 1 - q / TS : q / TS); if (i < 9 || j < 9 || i > FN - 10 || j > FN - 10) continue; int k = j * FN + i; float h = H(k);
                for (int e = 0; e < 4; e++) {
                    const int* d = D[(e + (step >> 1)) & 3]; int dk = d[0] + d[1] * FN, b = k + dk; float hb = H(b), dh = h - hb; if (dh < .02f && (e != (step >> 3 & 3) || h - H(k + dk * 8) < .5f)) continue; bool moved = false;
                    if (L[k] > .0004f && dh > .02f) { int m0 = lm[k] & 7; float lim = MAT[m0].rest * cell * ln * (.85f + .3f * hash2(k, step >> 5)) + (m0 == CLAY ? .07f * hash2(k, 3) : 0), over = dh - lim; if (over > .004f) { float m = tmin(L[k], over * (m0 == CLAY ? .05f : m0 == SAND ? .30f : .22f)); L[k] -= m; addLoose(b, m, m0); moved = true; } }
                    float s = S[k]; if (s > FLOORY + .02f) { int sm = -1; float ov = s - hb; if (ov > .06f) { sm = solid(k, s - .005f); ov -= MAT[sm].stand * cell * ln + MAT[sm].coh; } else ov = 0; float hf = s - H(k + dk * 8); if (hf > .5f) { if (sm < 0) sm = solid(k, s - .005f); ov = tmax(ov, (hf - MAT[sm].stand * C8 - MAT[sm].coh * 1.2f) * .5f); } if (ov > .004f) { float m = tmin(ov * .4f, .05f); m = tmin(m, s - FLOORY); S[k] -= m; addLoose(k, m * MAT[sm].swell, looseOf(sm)); moved = true; } }
                    if (moved) { h = H(k); touch(k); touch(b); } } } }
        if (holds(V(0, 0, 0), 2)) around(V(0, 0, 0), HOLE_R, [&](int k, float) { if (L[k] > 0) { w.swallow(L[k] * area, lm[k] & 7); L[k] = 0; touch(k); } });
    }
    void emit(int ti, int tj) {
        static float h[(FT + 3) * (FT + 3)]; const int Q = FT + 3; for (int b = -1; b <= FT + 1; b++) for (int a = -1; a <= FT + 1; a++) h[(b + 1) * Q + a + 1] = vh((int)clampf(ti * FT + a, 0, FN - 1), (int)clampf(tj * FT + b, 0, FN - 1));
        DVtx* o = gpu + (tj * FW + ti) * (FT + 1) * (FT + 1); for (int b = 0; b <= FT; b++) for (int a = 0; a <= FT; a++) { int i = ti * FT + a, j = tj * FT + b, k = j * FN + i, q = (b + 1) * Q + a + 1; vec3 nn = norm(V(h[q - 1] - h[q + 1], 2 * cell, h[q - Q] - h[q + Q])); bool wild = L[k] < .012f && S0[k] - S[k] < .035f && !(lm[k] & 128); DVtx v = World::paint(V(ox + i * cell, h[q], oz + j * cell), nn, L[k] > .012f ? lm[k] & 7 : solid(k, S[k] - .005f), reg[k], wild, na[k], nb[k], sh[k], (lm[k] & 128) != 0); gr[k] = (u8)tmax(0, (int)v.pad); *o++ = v; }
    }
    void upload() { for (int t = 0; t < FW * FW; t++) if (dirty[t]) { dirty[t] = 0; emit(t % FW, t / FW); } }
    void rut(vec3 p, float r) { if (!holds(p, r)) return; around(p, r, [&](int k, float) { if (lm[k] & 128) return; int m = L[k] > .02f ? lm[k] : solid(k, S[k] - .005f); lm[k] = (u8)((L[k] > .02f ? m : looseOf(m)) | 128); float d = m >= RUBBLE ? 0 : .035f; S[k] -= d; S_[k] -= d; int gx = (cx * FR + k % FN) / FT, gz = (cz * FR + k / FN) / FT; mod[gz * 128 + gx] = 1; mark(k); }); }      // pressed down, not dug: the coarse grid does not hear of it
};
inline float World::at(float x, float z) const { return F && F->in(x, z) ? F->at(x, z) : coarseAt(x, z); }
inline int World::matHere(vec3 p) const { return F && F->holds(p, 0) ? F->topMat(F->cellId(p.x, p.z)) : topMat(cellId(p.x, p.z)); }
inline bool World::inside(int k) const { if (!F || !F->on) return false; int i = k % N - F->cx, j = k / N - F->cz; return i > 0 && j > 0 && i < WC && j < WC; }
inline Field& World::pick(vec3 p, float r) { if (F && F->holds(p, r)) return *F; return *this; }
inline void World::pourAt(vec3 p, float r, float v, int m) { if (v <= 0) return; if (p.x * p.x + p.z * p.z < (HOLE_R - .1f) * (HOLE_R - .1f)) { swallow(v, m); return; } pick(p, r).pour(p, r, v, m); }
inline bool World::stirs(vec3 p) const { if (F && F->holds(p, 0)) { int k = F->cellId(p.x, p.z); return F->act[tmin(k / FN / TS, AT - 1) * AT + tmin(k % FN / TS, AT - 1)] > 0; } int k = cellId(p.x, p.z); return act[tmin(k / N / TS, TN - 1) * TN + tmin(k % N / TS, TN - 1)] > 9; }
// what the camera sees of ground, plants and rocks, and what the sun sees of them
inline void World::show(FrameDesc& f) {
    f.tdraw.clear(); f.fdraw.clear(); f.inst.clear(); f.idraw.clear(); f.sdraw[0].clear(); f.sdraw[1].clear(); float sx = sqrtf(1 + f.tx * f.tx), sy = sqrtf(1 + f.ty * f.ty); auto seen = [&](vec3 c, float r) { vec3 e = c - f.cam; float z = dot(e, f.f); return z > -r && fabsf(dot(e, f.r)) < z * f.tx + r * sx && fabsf(dot(e, f.u)) < z * f.ty + r * sy; };
    int lv[CH][CH]; for (int j = 0; j < CH; j++) for (int i = 0; i < CH; i++) { float x = (i + .5f) * CS * CELL - HALF, z = (j + .5f) * CS * CELL - HALF, d = sqrtf((x - f.cam.x) * (x - f.cam.x) + (z - f.cam.z) * (z - f.cam.z) + f.cam.y * f.cam.y * .4f); lv[j][i] = d < 85 ? 0 : d < 170 ? 1 : d < 330 ? 2 : 3; }
    for (int k = 0; k < 4; k++) for (int j = 0; j < CH; j++) for (int i = 0; i < CH; i++) { int m = lv[j][i]; if (i) m = tmin(m, lv[j][i - 1] + 1); if (j) m = tmin(m, lv[j - 1][i] + 1); if (i < CH - 1) m = tmin(m, lv[j][i + 1] + 1); if (j < CH - 1) m = tmin(m, lv[j + 1][i] + 1); lv[j][i] = m; }
    for (int j = 0; j < CH; j++) for (int i = 0; i < CH; i++) { if (!seen(V((i + .5f) * CS * CELL - HALF, 25, (j + .5f) * CS * CELL - HALF), 62)) continue; int l = lv[j][i], m = (i && lv[j][i - 1] > l) | (i < CH - 1 && lv[j][i + 1] > l) << 1 | (j && lv[j - 1][i] > l) << 2 | (j < CH - 1 && lv[j + 1][i] > l) << 3; f.tdraw.push_back({ lod[l][m].first, lod[l][m].count, j * CS * N + i * CS }); }
    if (F && F->on) for (int t = 0; t < FW * FW; t++) f.fdraw.push_back({ 0, (u32)F->index.size(), t * (FT + 1) * (FT + 1) });
    static std::vector<Inst> bin[NMODEL * 3 + NROCK + NGRASS], sha[2][NMODEL + NROCK]; for (auto& b : bin) b.clear(); for (auto& a : sha) for (auto& b : a) b.clear(); vec3 far_c = f.cam + flat(f.f) * 70;
    for (size_t oi = 0; oi < obj.size(); oi++) {
        const Obj& o = obj[oi]; if (!o.alive) continue; float h = MODELS[o.m].top * o.s; vec3 c = o.p + UP * (h * .5f); float d = len(c - f.cam); if (o.kind != K_TREE && (d > 130 || d < .5f + o.s)) continue; quat q = qaxis(UP, -o.yaw); float t = .84f + .32f * hash2((int)oi, 3); Inst in = { { o.p.x, o.p.y - .06f, o.p.z }, o.s, { q.x, q.y, q.z, q.w }, { t, t * (.95f + .1f * hash2((int)oi, 4)), t * .97f, o.kind == K_WOOD ? 0.f : .010f } };
        if (len(flat(c - f.focus)) < 27 + h * .6f) sha[0][o.m].push_back(in); if (o.kind == K_TREE && len(flat(c - far_c)) < 140) sha[1][o.m].push_back(in);
        if (!seen(c, h * .8f + 2)) continue; if (clearR > 0) { vec3 e = c - f.cam; float z = dot(e, f.f); vec3 y = e - f.f * z; float w = clearR + o.s * 4; if (z < clearZ && dot(y, y) < w * w) continue; } bin[o.m * 3 + (d < (o.kind == K_TREE ? 32 : 14) ? 0 : d < 105 ? 1 : 2)].push_back(in); }
    for (const Rk& r : rk) { float d = len(r.p - f.cam); if (d > r.r * 500) continue; float t = r.mat == BASALT ? .52f : .66f + .32f * hash2((int)(r.r * 9000), 1); Inst in = { { r.p.x, r.p.y, r.p.z }, r.r, { r.q.x, r.q.y, r.q.z, r.q.w }, { t, t, t, 0 } }; if (len(r.p - f.focus) < 30) sha[0][NMODEL + r.mesh].push_back(in); if (r.r > .5f && d < 200) sha[1][NMODEL + r.mesh].push_back(in); if (seen(r.p, r.r)) bin[NMODEL * 3 + r.mesh].push_back(in); }
    if (F && F->on) { const float g = .27f, R = 13; for (int j = (int)((f.cam.z - R) / g); j < (f.cam.z + R) / g; j++) for (int i = (int)((f.cam.x - R) / g); i < (f.cam.x + R) / g; i++) { float a = hash2(i, j), b = hash2(j + 77, i), x = (i + a) * g, z = (j + b) * g, dx = x - f.cam.x, dz = z - f.cam.z, d = sqrtf(dx * dx + dz * dz); if (d > R || !F->holds(V(x, 0, z), 0)) continue; int k = F->cellId(x, z); float w = F->gr[k] / 127.f; if (w < .35f || hash2(i, j + 999) > w * 1.1f) continue; float s = (.55f + .9f * a * b + .5f * F->na[k]) * (1 - smooth(R * .65f, R, d)); vec3 p = V(x, F->at(x, z), z); if (s < .1f || !seen(p, .4f)) continue; float t = (.8f + .4f * b) * (.5f + .5f * F->sh[k]); quat q = qaxis(UP, a * 6.28f); bin[NMODEL * 3 + NROCK + (i * 7 + j * 3 & 1023) % NGRASS].push_back({ { p.x, p.y, p.z }, s, { q.x, q.y, q.z, q.w }, { t, t, t, .09f } }); } }
    for (int b = 0; b < NMODEL * 3 + NROCK + NGRASS; b++) if (!bin[b].empty()) { Range r = b >= NMODEL * 3 + NROCK ? grassR[b - NMODEL * 3 - NROCK] : b >= NMODEL * 3 ? rockR[b - NMODEL * 3] : b % 3 == 0 ? near_[b / 3] : b % 3 == 1 ? mid_[b / 3] : far_[b / 3]; f.idraw.push_back({ r.first, r.count, (u32)f.inst.size(), (u32)bin[b].size() }); f.inst.insert(f.inst.end(), bin[b].begin(), bin[b].end()); }
    for (int c = 0; c < 2; c++) for (int b = 0; b < NMODEL + NROCK; b++) if (!sha[c][b].empty()) { Range r = b >= NMODEL ? rockR[b - NMODEL] : c ? far_[b] : mid_[b]; f.sdraw[c].push_back({ r.first, r.count, (u32)f.inst.size(), (u32)sha[c][b].size() }); f.inst.insert(f.inst.end(), sha[c][b].begin(), sha[c][b].end()); }
}
