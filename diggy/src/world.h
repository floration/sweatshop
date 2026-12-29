// world.h - the island: a grid of heights that can be dug away, and the things that stand on it. Everything lives in one vertex buffer
// that stays mapped, so digging only rewrites the few triangles that changed.
#pragma once
#include "ui.h"
#include "models.h"

static const int N = 257; static const float CELL = 0.75f, HALF = 96, FLOORY = 1.2f, AREA = CELL * CELL, HOLE_R = 1.5f;
static const float VX = 10, VZ = -46;      // the volcano
enum { MT_THING, MT_GROUND, MT_SEA, MT_SKY, MT_LAVA, MT_RAW };
enum { K_TREE, K_LOOT, K_DECO, K_BOULDER };

static float hash2(int x, int y) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
static float vnoise(float x, float y) { int i = (int)floorf(x), j = (int)floorf(y); float a = smooth(0, 1, x - i), b = smooth(0, 1, y - j); return lerpf(lerpf(hash2(i, j), hash2(i + 1, j), a), lerpf(hash2(i, j + 1), hash2(i + 1, j + 1), a), b); }
static float fbm(float x, float y) { return vnoise(x, y) * 0.55f + vnoise(x * 2.1f + 9, y * 2.1f) * 0.3f + vnoise(x * 4.3f, y * 4.3f + 5) * 0.15f; }

static DVtx mk(vec3 p, vec3 n, vec3 c, int m) {
    DVtx v; v.x = p.x; v.y = p.y; v.z = p.z; v.u = v.v = 0; v.r = (u8)(clampf(c.x, 0, 1) * 255); v.g = (u8)(clampf(c.y, 0, 1) * 255); v.b = (u8)(clampf(c.z, 0, 1) * 255); v.m = (u8)m;
    v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); v.pad = 0; return v;
}
struct ModelDef { const char* name; int kind; float smin, smax, top, worth; int zone; float share; };      // zone 0 beach, 1 rainforest, 2 anywhere
static const ModelDef MODELS[] = {
    { "coconut palm", K_TREE, .8f, 1.15f, 9, 18, 0, 1 }, { "coconut palm", K_TREE, .7f, 1.1f, 9, 18, 0, 1 }, { "fan palm", K_TREE, .7f, 1.1f, 11, 22, 1, .9f }, { "tree fern", K_TREE, 1.1f, 2.0f, 3, 10, 1, 1.5f },
    { "banana plant", K_TREE, .9f, 1.4f, 4, 12, 1, 1.4f }, { "bamboo", K_TREE, .8f, 1.3f, 7, 15, 1, .8f }, { "oak", K_TREE, .9f, 1.35f, 13, 40, 1, .8f }, { "monstera", K_DECO, .8f, 1.5f, 1, 0, 1, 1.6f },
    { "forest fern", K_DECO, .9f, 1.8f, 1, 0, 1, 2.6f }, { "hibiscus", K_DECO, .7f, 1.1f, 1, 0, 1, .7f }, { "big leaves", K_DECO, .6f, 1.1f, 1, 0, 1, 1.4f }, { "mossy boulder", K_BOULDER, .6f, 1.1f, 2, 45, 1, .5f },
    { "chipped granite", K_LOOT, .14f, .24f, .5f, 5, 2, 2.4f }, { "mossy boulder", K_LOOT, .12f, .2f, .5f, 4, 2, 1.6f }, { "driftwood", K_LOOT, .4f, .7f, .5f, 6, 0, .9f } };
static const int NMODEL = sizeof MODELS / sizeof MODELS[0];
struct Obj { int m; float x, z, yaw, s; int kind; float hp; u32 first, count; bool alive; };

struct World {
    std::vector<float> H, H0, shade; std::vector<u8> rock, lava; std::vector<MV> mesh[NMODEL], digger, mini, truck; std::vector<Obj> obj; u8* gpu = 0; std::vector<DVtx> all;
    double need = 0; float depth = 0;
    static int id(int i, int j) { return j * N + i; }
    static float X(int i) { return i * CELL - HALF; }
    float at(float x, float z) const { float a = clampf((x + HALF) / CELL, 0, N - 1.001f), b = clampf((z + HALF) / CELL, 0, N - 1.001f); int i = (int)a, j = (int)b; a -= i; b -= j; return lerpf(lerpf(H[id(i, j)], H[id(i + 1, j)], a), lerpf(H[id(i, j + 1)], H[id(i + 1, j + 1)], a), b); }
    int cellId(float x, float z) const { int i = (int)clampf((x + HALF) / CELL + .5f, 0, N - 1), j = (int)clampf((z + HALF) / CELL + .5f, 0, N - 1); return id(i, j); }

    void generate() {
        H.assign(N * N, 0); rock.assign(N * N, 0); lava = rock; shade.assign(N * N, 1);
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
            float x = X(i), z = X(j), d = sqrtf(x * x + z * z), t = 80 + 14 * (fbm(x * .03f + 40, z * .03f) - .5f) - d, h;
            if (t < 0) h = t * .16f; else h = smooth(0, 16, t) * 2.0f + smooth(11, 38, t) * (1.5f + 11 * fbm(x * .045f, z * .045f + 20)) + fbm(x * .3f, z * .3f) * .5f * smooth(4, 16, t);
            h = lerpf(FLOORY, h, smooth(7, 26, d));
            float vx = x - VX, vz = z - VZ, dv = sqrtf(vx * vx + vz * vz), q = dv / 36, c = 0;
            if (q < 1) { float rim = 40 * powf(1 - 7 / 36.f, 1.35f); c = dv < 7 ? rim - 6 * (1 - dv * dv / 49) : 40 * powf(1 - q, 1.35f) * lerpf(1, .8f + .4f * vnoise(atan2f(vz, vx) * 5 + 30, dv * .08f), smooth(7, 14, dv)); c *= smooth(8, 20, d); }
            h += c; int k = id(i, j); H[k] = h; rock[k] = c > 7; lava[k] = dv < 4.6f;
        }
        H0 = H; double v = 0; for (float h : H) v += tmax(0.f, h - FLOORY) * AREA; need = v * .93; depth = (float)(need / (PI * HOLE_R * HOLE_R)); LOG("island: %.0f cubic meters to move, hole %.0f m deep", need, depth);
    }
    vec3 normalAt(int i, int j) const { int a = tmax(i - 1, 0), b = tmin(i + 1, N - 1), c = tmax(j - 1, 0), d = tmin(j + 1, N - 1); return norm(V((H[id(a, j)] - H[id(b, j)]) / ((b - a) * CELL), 1, (H[id(i, c)] - H[id(i, d)]) / ((d - c) * CELL))); }
    DVtx ground(int i, int j) const {
        int k = id(i, j); float x = X(i), z = X(j), h = H[k], dug = H0[k] - h, f = vnoise(x * .25f, z * .25f); vec3 n = normalAt(i, j), c; int m = MT_GROUND;
        if (fabsf(dug) > .05f) {
            if (h < FLOORY + .03f) c = V(.66f, .53f, .36f); else { float band = .5f + .5f * sinf(h * 2.6f + f * 2); c = rock[k] ? mix(V(.30f, .28f, .28f), V(.47f, .42f, .39f), band) : mix(V(.40f, .25f, .14f), V(.60f, .38f, .20f), band); }
        } else if (lava[k]) { c = V(1, .4f, .1f); m = MT_LAVA; }
        else {
            vec3 sand = V(.93f, .84f, .62f), green = mix(V(.22f, .40f, .14f), V(.38f, .52f, .18f), f), stone = mix(V(.27f, .24f, .24f), V(.40f, .34f, .31f), f); c = mix(sand, green, smooth(1.5f, 2.6f, h + f)); if (x * x + z * z < 500 && h < 2.6f) c = mix(V(.62f, .54f, .34f), green, smooth(6, 14, sqrtf(x * x + z * z) + f * 4));
            float r = tmax(smooth(6, 14, H0[k] - 8 * f) * (rock[k] ? 1.f : 0.f), 1 - smooth(.55f, .75f, n.y)); c = mix(c, stone, r); if (h < .25f) c = c * .8f;
        }
        return mk(V(x, h, z), n, c * (dug > .4f ? 1 : shade[k]), m);
    }
    void emitCell(int i, int j) {
        DVtx* o = (DVtx*)gpu + (j * (N - 1) + i) * 6; float x = X(i) + CELL / 2, z = X(j) + CELL / 2; if (x * x + z * z < 2.6f * 2.6f) { DVtx q = mk(V(0, -900, 0), UP, V(0, 0, 0), 5); for (int k = 0; k < 6; k++) o[k] = q; return; }
        DVtx a = ground(i, j), b = ground(i + 1, j), c = ground(i, j + 1), d = ground(i + 1, j + 1); o[0] = a; o[1] = c; o[2] = b; o[3] = b; o[4] = c; o[5] = d;
    }
    void emitObj(const Obj& o) {
        DVtx* v = (DVtx*)gpu + o.first; if (!o.alive) { DVtx q = mk(V(0, -900, 0), UP, V(0, 0, 0), 5); for (u32 i = 0; i < o.count; i++) v[i] = q; return; }
        put(mesh[o.m], V(o.x, at(o.x, o.z) - .06f, o.z), o.yaw, o.s, 0, v);
    }
    static void put(const std::vector<MV>& m, vec3 p, float yaw, float s, float tilt, DVtx* out) {      // tilt: falling over, backward from where it looks
        float c = cosf(yaw), q = sinf(yaw), tc = cosf(tilt), ts = sinf(tilt);
        for (size_t i = 0; i < m.size(); i++) {
            const MV& a = m[i]; auto turn = [&](float x, float y, float z) { float y2 = y * tc - z * ts, z2 = y * ts + z * tc; return V(x * c - z2 * q, y2, x * q + z2 * c); }; vec3 w = turn(a.p[0], a.p[1], a.p[2]) * s + p, n = turn(a.n[0] / 127.f, a.n[1] / 127.f, a.n[2] / 127.f);
            DVtx v; v.x = w.x; v.y = w.y; v.z = w.z; v.u = v.v = 0; v.r = a.c[0]; v.g = a.c[1]; v.b = a.c[2]; v.m = MT_THING; v.nx = (i8)clampf(n.x * 127, -127, 127); v.ny = (i8)clampf(n.y * 127, -127, 127); v.nz = (i8)clampf(n.z * 127, -127, 127); v.pad = 0; out[i] = v;
        }
    }
    void plant() {
        for (int i = 0; i < NMODEL; i++) { growModel(MODELS[i].name, 7 + i * 3, mesh[i]); LOG("%s: %d corners", MODELS[i].name, (int)mesh[i].size()); } growModel("excavator", 7, digger); growModel("mini digger", 7, mini); growModel("dump truck", 7, truck); LOG("excavator %d, mini digger %d, dump truck %d corners", (int)digger.size(), (int)mini.size(), (int)truck.size());
        u32 seed = 12345, total = (N - 1) * (N - 1) * 6; const u32 most = 2600000; float sum = 0; for (const ModelDef& m : MODELS) sum += m.share;
        for (int tries = 0; tries < 9000 && obj.size() < 1100; tries++) {
            float r = rnd01(seed) * sum; int m = 0; while (m < NMODEL - 1 && r > MODELS[m].share) r -= MODELS[m++].share; const ModelDef& d = MODELS[m]; float x = (rnd01(seed) * 2 - 1) * 84, z = (rnd01(seed) * 2 - 1) * 84, h = at(x, z), hr = sqrtf(x * x + z * z); int k = cellId(x, z);
            Obj o; o.m = m; o.x = x; o.z = z; o.yaw = rnd01(seed) * 6.28f; o.s = lerpf(d.smin, d.smax, rnd01(seed)); o.kind = d.kind; o.hp = d.kind == K_BOULDER ? 6.f : 4.f; o.alive = true; o.first = total; o.count = (u32)mesh[m].size();
            if (!o.count || hr < (d.kind == K_LOOT ? 6 : 13) || lava[k] || (rock[k] && d.kind != K_LOOT && (h > 17 || d.kind == K_BOULDER))) continue;
            if (d.zone == 0 ? (h < .45f || h > 2.7f || hr < 40) : d.zone == 1 ? h < 2.7f : h < .4f) continue; float gap = d.kind == K_TREE ? 3.2f : 1.0f; bool ok = true; for (const Obj& p : obj) if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < gap * gap * (p.kind == d.kind ? 1 : .3f)) { ok = false; break; }
            if (!ok || total + o.count > most) continue; total += o.count; obj.push_back(o);
            if (d.kind != K_LOOT) { float R = d.kind == K_TREE ? 3.6f : 1.2f; for (int j = 0; j < N; j++) { float dz = X(j) - z; if (fabsf(dz) > R) continue; for (int i = 0; i < N; i++) { float dx = X(i) - x, e = sqrtf(dx * dx + dz * dz) / R; if (e < 1) shade[id(i, j)] = tmax(.5f, shade[id(i, j)] * lerpf(.62f, 1, e * e)); } } }
        }
        LOG("%d things on the island, %u corners", (int)obj.size(), total); all.resize(total);
    }
    void emitAll() { for (int j = 0; j < N - 1; j++) for (int i = 0; i < N - 1; i++) emitCell(i, j); for (const Obj& o : obj) emitObj(o); }

    bool locked(int i, int j) const { float x = X(i), z = X(j); return x * x + z * z < 25; }
    // takes up to v cubic meters out of the ground around p and lets the edges slide. why: 1 all flat here, 2 needs a pickaxe
    float dig(vec3 p, float r, float v, bool canRock, int& why) {
        int i0 = tmax(1, (int)ceilf((p.x - r + HALF) / CELL)), i1 = tmin(N - 2, (int)floorf((p.x + r + HALF) / CELL)), j0 = tmax(1, (int)ceilf((p.z - r + HALF) / CELL)), j1 = tmin(N - 2, (int)floorf((p.z + r + HALF) / CELL)); float sum = 0, got = 0; bool hard = false; why = 0;
        auto w = [&](int i, int j) { int k = id(i, j); float dx = X(i) - p.x, dz = X(j) - p.z, q = 1 - (dx * dx + dz * dz) / (r * r); if (q <= 0 || H[k] <= FLOORY + .001f || locked(i, j)) return 0.f; if (rock[k] && !canRock) { hard = true; return 0.f; } return q + .1f; };
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) sum += w(i, j); if (sum <= 0) { why = hard ? 2 : 1; return 0; }
        for (int pass = 0; pass < 3 && v - got > v * .02f; pass++) { float s2 = 0, left = v - got; for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) s2 += w(i, j); if (s2 <= 0) break; for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { float q = w(i, j); if (q <= 0) continue; int k = id(i, j); float d = tmin(left * q / s2 / AREA, H[k] - FLOORY); H[k] -= d; got += d * AREA; } }
        i0 = tmax(1, i0 - 6); i1 = tmin(N - 3, i1 + 6); j0 = tmax(1, j0 - 6); j1 = tmin(N - 3, j1 + 6);
        for (int it = 0; it < 14; it++) { bool moved = false; for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) for (int e = 0; e < 2; e++) {
            int i2 = i + (e == 0), j2 = j + (e == 1), a = id(i, j), b = id(i2, j2); if (H[a] < H[b]) std::swap(a, b); if (H[b] < FLOORY - .001f || locked(i, j) || locked(i2, j2)) continue; float lim = CELL * (rock[a] ? 2.0f : 1.3f), d = H[a] - H[b] - lim; if (d > .01f) { H[a] -= d * .4f; H[b] += d * .4f; moved = true; } } if (!moved) break; }
        for (int j = j0 - 1; j <= j1 + 1; j++) for (int i = i0 - 1; i <= i1 + 1; i++) emitCell(i, j);
        for (const Obj& o : obj) if (o.alive && o.x > X(i0) - 1 && o.x < X(i1) + 2 && o.z > X(j0) - 1 && o.z < X(j1) + 2) emitObj(o); return got;
    }
};
