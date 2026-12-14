// sim.h - the battlefield: terrain, regiments, soldiers, couriers, fire, morale, vision and the AI general.
// Deterministic: fixed 20 Hz ticks, one RNG, no wall-clock reads, so two PCs fed the same commands stay in step.
#pragma once
#include "data.h"

static const float MAPW = 240; static const int GN = 96; static const float CELL = 2.5f;
static const float DT = 0.05f;
enum Terr { T_GRASS, T_FOREST, T_WATER, T_FORD, T_MARSH, T_ROAD, T_ROCK, T_SAND, T_VILLAGE, T_BRIDGE, T_TRENCH, T_CRATER, NTERR };
static const char* TERR_NAME[NTERR] = { "OPEN GROUND", "WOODS", "DEEP WATER", "FORD", "MARSH", "ROAD", "CLIFFS", "SAND", "VILLAGE", "BRIDGE", "TRENCHES", "CRATERS" };
static const float T_SPEED[NTERR] = { 1, .62f, 0, .45f, .5f, 1.2f, 0, .85f, .8f, 1.1f, .6f, .75f };
static const float T_SPEEDV[NTERR] = { 1, .4f, 0, .3f, .28f, 1.3f, 0, .8f, .6f, 1.2f, .5f, .6f };
static const float T_COVER[NTERR] = { 1, .6f, 1, 1.15f, 1, 1, 1, 1, .5f, 1, .35f, .65f };

// ---------------------------------------------------------------- terrain
struct Map {
    float h[GN + 1][GN + 1]; u8 t[GN][GN]; int biome, kind; u32 seed; bool trenchEra;
    static int ci(float v) { int i = (int)floorf(v / CELL); return i < 0 ? 0 : (i >= GN ? GN - 1 : i); }
    float height(float x, float z) const {
        float fx = clampf(x / CELL, 0, GN - 0.001f), fz = clampf(z / CELL, 0, GN - 0.001f); int i = (int)fx, j = (int)fz; float u = fx - i, v = fz - j;
        return lerpf(lerpf(h[i][j], h[i + 1][j], u), lerpf(h[i][j + 1], h[i + 1][j + 1], u), v);
    }
    u8 terr(float x, float z) const { return t[ci(x)][ci(z)]; }
    float speed(float x, float z, bool veh, bool hover) const {
        if (x < 0.5f || z < 0.5f || x > MAPW - 0.5f || z > MAPW - 0.5f) return 0;
        u8 k = terr(x, z); if (hover) { if (k == T_ROCK) return 0; if (k == T_WATER || k == T_MARSH || k == T_FORD) return 1.1f; }
        return veh ? T_SPEEDV[k] : T_SPEED[k];
    }
    bool passable(int i, int j, bool hover) const { if (i < 0 || j < 0 || i >= GN || j >= GN) return false; u8 k = t[i][j]; if (k == T_ROCK) return false; if (k == T_WATER) return hover; return true; }
};

static float mirrorAvg(float (*f)(int, int, u32), int i, int j, u32 s, int n) { return 0.5f * (f(i, j, s) + f(n - i, n - j, s)); }
static float hfield(int i, int j, u32 s) { return fbm(i * 0.045f, j * 0.045f, s, 5); }
static float ffield(int i, int j, u32 s) { return fbm(i * 0.09f + 31, j * 0.09f + 17, s ^ 0x5151u, 4); }

static void stampCircle(Map& m, float cx, float cz, float r, u8 k, bool keepWater = true) {
    for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL - cx, z = (j + 0.5f) * CELL - cz; if (x * x + z * z <= r * r) { if (keepWater && (m.t[i][j] == T_WATER)) continue; m.t[i][j] = k; } }
}
static void stampLine(Map& m, float x0, float z0, float x1, float z1, float w, u8 k) {
    float L = sqrtf((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0)); int n = (int)(L / 1.0f) + 1;
    for (int s = 0; s <= n; s++) { float u = s / (float)n; float x = lerpf(x0, x1, u), z = lerpf(z0, z1, u);
        for (int i = Map::ci(x - w); i <= Map::ci(x + w); i++) for (int j = Map::ci(z - w); j <= Map::ci(z + w); j++) { float dx = (i + 0.5f) * CELL - x, dz = (j + 0.5f) * CELL - z; if (dx * dx + dz * dz <= w * w) {
            u8& c = m.t[i][j]; if (k == T_ROAD) { if (c == T_WATER || c == T_BRIDGE) c = T_BRIDGE; else if (c == T_FORD) c = T_FORD; else c = T_ROAD; } else c = k; } } }
}
static void addHeight(Map& m, float cx, float cz, float r, float amt) {
    for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) { float x = i * CELL - cx, z = j * CELL - cz; float d = sqrtf(x * x + z * z) / r; if (d < 1) m.h[i][j] += amt * (0.5f + 0.5f * cosf(d * PI)); }
}
static void ridge(Map& m, float x0, float z0, float x1, float z1, float r, float amt) {
    for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) { float px = i * CELL, pz = j * CELL; float dx = x1 - x0, dz = z1 - z0; float t = clampf(((px - x0) * dx + (pz - z0) * dz) / (dx * dx + dz * dz), 0, 1);
        float ex = px - (x0 + dx * t), ez = pz - (z0 + dz * t); float d = sqrtf(ex * ex + ez * ez) / r; if (d < 1) m.h[i][j] += amt * (0.5f + 0.5f * cosf(d * PI)); }
}
static float cellH(const Map& m, int i, int j) { return 0.25f * (m.h[i][j] + m.h[i + 1][j] + m.h[i][j + 1] + m.h[i + 1][j + 1]); }
static void waterBelow(Map& m, float lvl, float zmin, float zmax) { for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float z = (j + 0.5f) * CELL; if (z >= zmin && z <= zmax && cellH(m, i, j) < lvl) m.t[i][j] = T_WATER; } }
static void smoothH(Map& m, int it) { for (int k = 0; k < it; k++) { static float tmp[GN + 1][GN + 1]; for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) { float s = 0; int c = 0; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { int x = i + a, y = j + b; if (x < 0 || y < 0 || x > GN || y > GN) continue; s += m.h[x][y]; c++; } tmp[i][j] = s / c; } memcpy(m.h, tmp, sizeof tmp); } }

// the three objectives are the same for every random map (centre and two flanks, point-symmetric)
static const float OBJ_POS[3][2] = { { 55, 128 }, { 120, 120 }, { 185, 112 } };

static void genMap(Map& m, int kind, int biome, u32 seed, int era0, int era1) {
    memset(&m, 0, sizeof m); m.kind = kind; m.biome = biome; m.seed = seed;
    u32 rs = seed * 2654435761u + 7; if (!rs) rs = 1;
    if (kind == MK_RANDOM) kind = 1 + (int)(rnd01(rs) * (NMK - 1)), m.kind = kind;
    float amp = 6; float fthr = 0.66f;
    switch (kind) { case MK_PLAINS: amp = 3.5f; fthr = 0.72f; break; case MK_HILLS: amp = 16; fthr = 0.68f; break; case MK_RIVER: amp = 6; break; case MK_FOREST: amp = 7; fthr = 0.52f; break; case MK_HIGHLANDS: amp = 26; fthr = 0.66f; break; case MK_LAKES: amp = 9; fthr = 0.64f; break; default: break; }
    bool hist = kind >= 100;
    if (!hist) {
        for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) { float v = mirrorAvg(hfield, i, j, seed, GN); if (kind == MK_HILLS || kind == MK_HIGHLANDS) v = v * v * 1.6f; m.h[i][j] = v * amp; }
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) {
            float f = 0.5f * (ffield(i, j, seed) + ffield(GN - 1 - i, GN - 1 - j, seed)); float z = (j + 0.5f) * CELL;
            if (f > fthr && z > 30 && z < MAPW - 30) m.t[i][j] = T_FOREST;
        }
        if (kind == MK_HIGHLANDS) { float mx = 0; for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) mx = tmax(mx, m.h[i][j]); for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float z = (j + 0.5f) * CELL; if (cellH(m, i, j) > mx * 0.72f && z > 40 && z < MAPW - 40) m.t[i][j] = T_ROCK; } }
        if (kind == MK_LAKES) waterBelow(m, amp * 0.32f, 60, MAPW - 60);
        if (kind == MK_RIVER) {
            float A = 18 + 10 * rnd01(rs); float k = 1 + (int)(rnd01(rs) * 2);
            for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) { float x = i * CELL, z = j * CELL; float rz = 120 + A * sinf(2 * PI * k * (x - 120) / MAPW); float d = fabsf(z - rz); if (d < 14) m.h[i][j] -= 3.5f * (1 - d / 14); }
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; float rz = 120 + A * sinf(2 * PI * k * (x - 120) / MAPW); float d = fabsf(z - rz);
                if (d < 5.5f) m.t[i][j] = T_WATER; else if (d < 9 && m.t[i][j] != T_FOREST && hashf(i, j, seed) < 0.5f) m.t[i][j] = T_MARSH; }
            for (int f = 0; f < 2; f++) { float fx = f ? 180 : 60; for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL; if (fabsf(x - fx) < 6 && m.t[i][j] == T_WATER) m.t[i][j] = T_FORD; } }
        }
        // the road: an odd function about the centre keeps it point-symmetric
        float RA = 10 + 14 * rnd01(rs);
        for (int s = 0; s < 240; s++) { float z0 = s, z1 = s + 1; float x0 = 120 + RA * sinf(2 * PI * (z0 - 120) / MAPW), x1 = 120 + RA * sinf(2 * PI * (z1 - 120) / MAPW); stampLine(m, x0, z0, x1, z1, 1.6f, T_ROAD); }
        // villages at the flank objectives
        for (int o = 0; o < 3; o += 2) { stampCircle(m, OBJ_POS[o][0], OBJ_POS[o][1], 9, T_VILLAGE); }
        if (kind == MK_FOREST) stampCircle(m, OBJ_POS[1][0], OBJ_POS[1][1], 10, T_GRASS);
        // the Great War: trench lines in front of each army and a cratered no-man's land
        if (era0 == E_GREATWAR || era1 == E_GREATWAR) {
            for (int sd = 0; sd < 2; sd++) for (int s = 0; s < 30; s++) { float x0 = 20 + s * 7, x1 = x0 + 7; float z0 = 62 + ((s & 1) ? 3 : -3), z1 = 62 + ((s & 1) ? -3 : 3); if (sd) { x0 = MAPW - x0; x1 = MAPW - x1; z0 = MAPW - z0; z1 = MAPW - z1; } stampLine(m, x0, z0, x1, z1, 1.3f, T_TRENCH); }
            for (int c = 0; c < 26; c++) { float x = 15 + rnd01(rs) * 210, z = 80 + rnd01(rs) * 80; for (int sd = 0; sd < 2; sd++) { float px = sd ? MAPW - x : x, pz = sd ? MAPW - z : z; int i = Map::ci(px), j = Map::ci(pz); if (m.t[i][j] == T_GRASS || m.t[i][j] == T_FOREST) stampCircle(m, px, pz, 3.5f, T_CRATER); addHeight(m, px, pz, 4, -1.2f); } }
        }
        // keep the deployment zones open
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float z = (j + 0.5f) * CELL; if ((z < 20 || z > MAPW - 20) && (m.t[i][j] == T_ROCK || m.t[i][j] == T_WATER)) m.t[i][j] = T_GRASS; }
    } else {
        // famous fields: shaped by hand, not symmetric
        for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) m.h[i][j] = hfield(i, j, seed) * 3;
        switch (kind) {
        case MK_KADESH: {   // the Orontes winds across; the city of Kadesh on the far bank
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; float rz = 135 + 15 * sinf(x * 0.03f); if (fabsf(z - rz) < 5) m.t[i][j] = T_WATER; else if (fabsf(z - rz) < 8) m.t[i][j] = T_MARSH; }
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL; if ((fabsf(x - 70) < 7 || fabsf(x - 165) < 7) && m.t[i][j] == T_WATER) m.t[i][j] = T_FORD; }
            stampCircle(m, 200, 200, 14, T_VILLAGE); addHeight(m, 200, 200, 20, 3); stampCircle(m, 40, 175, 18, T_FOREST);
            m.biome = B_ARID; break; }
        case MK_MARATHON: {
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; if (x > 215 - z * 0.08f) m.t[i][j] = T_WATER; else if (x > 185 && z > 150) m.t[i][j] = T_MARSH; }
            ridge(m, 15, 0, 15, 240, 35, 14); ridge(m, 60, 0, 30, 60, 25, 8); stampCircle(m, 40, 30, 14, T_FOREST); break; }
        case MK_THERMOPYLAE: {
            for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) { float x = i * CELL; if (x < 100) m.h[i][j] += (100 - x) * 0.35f; }
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; float narrow = fabsf(z - 115) < 14 ? 14 : 0;
                float wall = 95 + narrow * 0.7f; float sea = 150 - narrow * 0.9f; if (x < wall) m.t[i][j] = x < wall - 10 ? T_ROCK : T_FOREST; else if (x > sea) m.t[i][j] = T_WATER; else if (x > sea - 4) m.t[i][j] = T_SAND; }
            stampLine(m, 105, 112, 128, 112, 1.2f, T_TRENCH);   // the Phocian wall
            break; }
        case MK_GAUGAMELA: { for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) m.h[i][j] *= 0.3f; addHeight(m, 20, 220, 30, 6); addHeight(m, 225, 25, 30, 5); break; }
        case MK_CANNAE: {
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; float rx = 18 + 6 * sinf(z * 0.04f); if (x < rx) m.t[i][j] = T_WATER; else if (x < rx + 4) m.t[i][j] = T_MARSH; }
            ridge(m, 225, 0, 225, 240, 30, 9); stampCircle(m, 200, 30, 10, T_VILLAGE); break; }
        case MK_HASTINGS: {
            ridge(m, 40, 175, 200, 175, 45, 16); stampCircle(m, 120, 222, 40, T_FOREST); stampCircle(m, 30, 230, 25, T_FOREST); stampCircle(m, 215, 225, 25, T_FOREST);
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; if ((x < 45 || x > 200) && z > 90 && z < 140) m.t[i][j] = T_MARSH; }
            m.biome = B_AUTUMN; break; }
        case MK_AGINCOURT: {
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; float pinch = 50 + 22 * expf(-(z - 115) * (z - 115) / 1500.0f);
                if (z > 55 && z < 185 && (x < pinch || x > MAPW - pinch)) m.t[i][j] = T_FOREST; else if (z > 85 && z < 160) m.t[i][j] = T_MARSH; }
            stampCircle(m, 30, 210, 12, T_VILLAGE); stampCircle(m, 210, 210, 12, T_VILLAGE); break; }
        case MK_WATERLOO: {
            ridge(m, 0, 52, 240, 58, 30, 9); ridge(m, 0, 190, 240, 185, 30, 8);
            stampCircle(m, 70, 100, 9, T_VILLAGE); stampCircle(m, 74, 96, 12, T_FOREST); stampCircle(m, 70, 100, 8, T_VILLAGE); stampCircle(m, 126, 92, 7, T_VILLAGE); stampCircle(m, 200, 85, 8, T_VILLAGE);
            stampLine(m, 120, 0, 125, 240, 1.6f, T_ROAD); stampLine(m, 0, 50, 240, 56, 1.4f, T_ROAD); break; }
        case MK_SOMME: {
            for (int c = 0; c < 70; c++) { u32 r2 = hash2(c, 3, seed); float x = (r2 & 1023) / 1023.0f * 230 + 5, z = ((r2 >> 10) & 1023) / 1023.0f * 160 + 50; stampCircle(m, x, z, 3 + (c % 3), T_CRATER); addHeight(m, x, z, 5, -1.4f); }
            for (int s = 0; s < 34; s++) { float x0 = s * 7.2f, x1 = x0 + 7.2f; stampLine(m, x0, 160 + ((s & 1) ? 3 : -3), x1, 160 + ((s & 1) ? -3 : 3), 1.3f, T_TRENCH); stampLine(m, x0, 192 + ((s & 1) ? 3 : -3), x1, 192 + ((s & 1) ? -3 : 3), 1.3f, T_TRENCH); stampLine(m, x0, 58 + ((s & 1) ? 3 : -3), x1, 58 + ((s & 1) ? -3 : 3), 1.3f, T_TRENCH); }
            stampLine(m, 60, 160, 60, 192, 1.1f, T_TRENCH); stampLine(m, 180, 160, 180, 192, 1.1f, T_TRENCH);
            stampCircle(m, 120, 210, 14, T_VILLAGE); stampCircle(m, 200, 120, 12, T_FOREST); m.biome = B_MUD; break; }
        case MK_KURSK: {
            for (int s = 0; s < 34; s++) { float x0 = s * 7.2f, x1 = x0 + 7.2f; stampLine(m, x0, 150 + ((s & 1) ? 3 : -3), x1, 150 + ((s & 1) ? -3 : 3), 1.3f, T_TRENCH); stampLine(m, x0, 182 + ((s & 1) ? 2 : -2), x1, 182 + ((s & 1) ? -2 : 2), 1.3f, T_TRENCH); }
            stampCircle(m, 60, 200, 12, T_VILLAGE); stampCircle(m, 180, 205, 12, T_VILLAGE); stampCircle(m, 130, 60, 16, T_FOREST); ridge(m, 0, 120, 240, 130, 25, 4);
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL; if (fabsf(x - 95 - z * 0.1f) < 4 && z > 70 && z < 140) m.t[i][j] = T_MARSH; }
            break; }
        case MK_EASTING: { for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) m.h[i][j] *= 0.4f; ridge(m, 0, 160, 240, 150, 20, 3);
            for (int s = 0; s < 34; s++) { float x0 = s * 7.2f, x1 = x0 + 7.2f; if (s % 5 != 2) stampLine(m, x0, 170, x1, 170, 1.2f, T_TRENCH); }
            break; }
        case MK_OLYMPUS: {
            for (int i = 0; i <= GN; i++) for (int j = 0; j <= GN; j++) m.h[i][j] = hfield(i, j, seed) * 10 + j * CELL * 0.05f;
            for (int c = 0; c < 22; c++) { u32 r2 = hash2(c, 9, seed); float x = (r2 & 1023) / 1023.0f * 220 + 10, z = ((r2 >> 10) & 1023) / 1023.0f * 160 + 40; float r = 4 + (c % 4) * 3; addHeight(m, x, z, r * 1.6f, 2); addHeight(m, x, z, r, -4); }
            for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float z = (j + 0.5f) * CELL; if (cellH(m, i, j) > 13 && z > 50 && z < 190 && hashf(i, j, 4) < 0.7f) m.t[i][j] = T_ROCK; }
            m.biome = B_MARS; break; }
        }
    }
    smoothH(m, hist ? 2 : 1);
    // water sits flat and a bit below the banks
    for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) if (m.t[i][j] == T_WATER) { for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) m.h[i + a][j + b] = tmin(m.h[i + a][j + b], cellH(m, i, j) - 0.6f); }
    for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) if (m.t[i][j] == T_TRENCH) { for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) m.h[i + a][j + b] -= 0.25f; }
    if (biome == B_ARID || biome == B_MARS) for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) if (m.t[i][j] == T_GRASS && hashf(i, j, seed + 3) < 0.35f) m.t[i][j] = T_SAND;
}

// ---------------------------------------------------------------- commands (the only way anything is changed from outside)
enum CmdKind { CK_ORDER = 1, CK_FORM, CK_DOCTRINE, CK_CARD, CK_DEPLOY, CK_READY, CK_SURRENDER };
enum Order { O_HOLD, O_MARCH, O_ADVANCE, O_ATTACK, O_FALLBACK, NORDERS };
static const char* ORDER_NAME[NORDERS] = { "HOLD", "MARCH", "ADVANCE", "ATTACK", "FALL BACK" };
enum Form { FM_LINE, FM_COLUMN, FM_WEDGE, FM_LOOSE, FM_SQUARE, NFORM };
static const char* FORM_NAME[NFORM] = { "LINE", "COLUMN", "WEDGE", "LOOSE", "SQUARE" };
#pragma pack(push, 1)
struct Cmd { u8 kind, side, a, b; i16 reg, target; float x, z, face; };
#pragma pack(pop)

enum EvKind { EV_FIRE, EV_IMPACT, EV_DEATH, EV_ROUT, EV_ORDER, EV_COURIER_DEAD, EV_CHARGE, EV_CAPTURE, EV_CARD, EV_RALLY, EV_HIT, EV_MELEE, EV_WIN };
struct Event { int kind, side, a, b; float x, y, z; };
struct LogMsg { char text[96]; int side; float t; int tone; };   // tone 0 info, 1 good, 2 bad

struct Soldier {
    float x, z, px, pz, alt, palt; float hp, cd, face, anim, deadT, hitT; int reg, tgt, slot; u8 alive, fled; float orbit;
};
struct Regiment {
    int side, def, first, n, alive, id;
    float cx, cz, face; float tface; bool hasFace;
    int order, target, engaged, form;
    float morale, entrench, chargeT, inspireT, suppress, lastHitT, lastFireT;
    bool routing, dead, moving, pending, fled; int seq, appliedSeq;
    std::vector<float> path; int pathi;
    int kills; bool vis[2]; float seenX, seenZ, seenT; bool everSeen;
    float lossPer; int aiTarget; float aiT; int aiRole; float spawnX, spawnZ;
};
struct Projectile { float sx, sy, sz, tx, ty, tz, t, dur, arc, dmg, splash; int type, side, tgt, ap, shooter; bool hit, vsAir, alive; };
struct Courier { float x, z, t, deliverAt; int side, reg, seq; Cmd cmd; bool alive, radio; };
struct Strike { float at, x, z, dmg, splash; int ap, proj, side; };
struct Area { float x, z, r, until; int side; };
struct Objective { float x, z, prog; int owner; };

struct Battle {
    Map map; int era[2]; int phase; int winner; float time; int tick; u32 rng; bool ai[2]; int aiLevel[2]; bool ready[2];
    std::vector<Regiment> regs; std::vector<Soldier> sol; std::vector<Projectile> proj; std::vector<Courier> cour; std::vector<Strike> strikes; std::vector<Area> recon, smoke;
    Objective obj[3]; float resolve[2]; int prio[2], aggr[2], lives[2]; float cardT[2][2]; bool hqDead[2];
    std::vector<Event> ev; std::vector<LogMsg> logs; float holdTime; int holdSide; float timeLimit; float deployT;
    u8 vis[2][GN * GN]; float aiClock[2]; float lostT[2]; int kills[2], losses[2]; float armyCost[2];
    std::vector<int> gHead, gNext; static const int GG = 60;
    const char* sideName[2]; int histIdx; float endT;
    enum { DEPLOY, FIGHT, OVER };

    float rnd() { return rnd01(rng); }
    float rr(float a, float b) { return a + (b - a) * rnd(); }
    void log(int side, int tone, const char* fmt, ...) { LogMsg m; va_list ap; va_start(ap, fmt); vsnprintf(m.text, sizeof m.text, fmt, ap); va_end(ap); m.side = side; m.t = time; m.tone = tone; logs.push_back(m); if (logs.size() > 60) logs.erase(logs.begin()); }
    void event(int k, int side, float x, float y, float z, int a = 0, int b = 0) { Event e = { k, side, a, b, x, y, z }; if (ev.size() < 4000) ev.push_back(e); }
    const UnitDef& D(const Regiment& r) const { return UNITS[r.def]; }
    bool isAir(const Regiment& r) const { return UNITS[r.def].cls == C_AIR; }
    bool isVeh(const Regiment& r) const { return (UNITS[r.def].flags & (F_VEHICLE | F_BEAST)) != 0; }
    bool canSee(int side, float x, float z) const { return vis[side][Map::ci(x) * GN + Map::ci(z)] != 0; }

    // ------------------------------------------------ setup
    void init(int kind, int biome, u32 seed, int e0, int e1) {
        *this = Battle(); genMap(map, kind, biome, seed, e0, e1); era[0] = e0; era[1] = e1; rng = seed * 747796405u + 2891336453u; if (!rng) rng = 1;
        phase = DEPLOY; winner = -1; time = 0; tick = 0; resolve[0] = resolve[1] = 100; holdSide = -1; holdTime = 0; timeLimit = 20 * 60; deployT = 0; histIdx = -1; endT = 0;
        for (int s = 0; s < 2; s++) { prio[s] = PR_NEAREST; aggr[s] = 1; lives[s] = 1; cardT[s][0] = cardT[s][1] = 25; hqDead[s] = false; ready[s] = false; ai[s] = false; aiLevel[s] = 1; aiClock[s] = 0; lostT[s] = 0; kills[s] = losses[s] = 0; armyCost[s] = 0; sideName[s] = s ? "ENEMY" : "YOU"; }
        for (int o = 0; o < 3; o++) { obj[o].x = OBJ_POS[o][0]; obj[o].z = OBJ_POS[o][1]; obj[o].prog = 0; obj[o].owner = -1; }
        if (kind >= 100) {   // famous fields put their objectives where the fighting was
            float P[3][2] = { { 70, 120 }, { 120, 120 }, { 170, 120 } };
            if (kind == MK_THERMOPYLAE) { P[0][0] = 112; P[0][1] = 80; P[1][0] = 120; P[1][1] = 112; P[2][0] = 125; P[2][1] = 150; }
            if (kind == MK_HASTINGS) { P[0][1] = P[1][1] = P[2][1] = 172; }
            if (kind == MK_WATERLOO) { P[0][0] = 70; P[0][1] = 100; P[1][0] = 126; P[1][1] = 92; P[2][0] = 200; P[2][1] = 85; }
            if (kind == MK_SOMME || kind == MK_KURSK) { P[0][1] = P[2][1] = 160; P[1][1] = 185; }
            for (int o = 0; o < 3; o++) { obj[o].x = P[o][0]; obj[o].z = P[o][1]; }
        }
        memset(vis, 0, sizeof vis); gHead.assign(GG * GG, -1);
    }
    int addRegiment(int side, int def) {
        Regiment r; r.side = side; r.def = def; const UnitDef& d = UNITS[def]; r.n = d.count; r.alive = d.count; r.first = (int)sol.size(); r.id = (int)regs.size();
        r.cx = r.cz = 0; r.face = side ? PI : 0; r.tface = r.face; r.hasFace = false; r.order = O_HOLD; r.target = -1; r.engaged = -1; r.form = (d.flags & F_LOOSE) ? FM_LOOSE : FM_LINE;
        if (d.cls == C_CAV || d.cls == C_ARMOR) r.form = FM_WEDGE; if (d.flags & F_VEHICLE) r.form = FM_LOOSE;
        r.morale = 100; r.entrench = 0; r.chargeT = 0; r.inspireT = 0; r.suppress = 0; r.lastHitT = -99; r.lastFireT = -99; r.routing = r.dead = r.moving = r.pending = r.fled = false; r.seq = r.appliedSeq = 0; r.pathi = 0;
        r.kills = 0; r.vis[0] = r.vis[1] = false; r.seenX = r.seenZ = 0; r.seenT = -99; r.everSeen = false; r.lossPer = 0; r.aiTarget = -2; r.aiT = 0; r.aiRole = 0; r.spawnX = r.spawnZ = 0;
        for (int i = 0; i < d.count; i++) { Soldier s; memset(&s, 0, sizeof s); s.hp = d.hp; s.reg = r.id; s.tgt = -1; s.alive = 1; s.slot = i; s.face = r.face; s.orbit = i * 2 * PI / d.count; s.cd = rnd() * 2; s.alt = d.cls == C_AIR ? ((d.flags & F_HELI) ? 9.0f : 22.0f) : 0; s.palt = s.alt; sol.push_back(s); }
        armyCost[side] += d.cost + 40; regs.push_back(r); return r.id;
    }
    void finishArmies() { for (auto& r : regs) { const UnitDef& d = D(r); r.lossPer = 95.0f * ((d.cost + 40) / armyCost[r.side]) / r.n; } }
    vec3 slotLocal(const Regiment& r, int k, int N) const {
        const UnitDef& d = D(r); float sp = (d.flags & F_VEHICLE) ? 6.5f : (d.model == M_HORSE || d.model == M_HOUND) ? 2.2f : (d.flags & F_BEAST) ? 7.0f : 1.25f * d.size;
        if (d.cls == C_AIR) { float a = k * 2 * PI / tmax(1, N); return V(cosf(a) * 8, 0, sinf(a) * 8); }
        int form = r.form; if (form == FM_LOOSE) sp *= 1.9f;
        if (form == FM_COLUMN) { int files = tmin(4, N); float x = (k % files - (files - 1) * 0.5f) * sp, z = -(k / files) * sp; return V(x, 0, z + (N / files) * sp * 0.5f); }
        if (form == FM_WEDGE) { int row = (int)((sqrtf(8.0f * k + 1) - 1) * 0.5f); int pos = k - row * (row + 1) / 2; return V((pos - row * 0.5f) * sp, 0, -row * sp + 2 * sp); }
        if (form == FM_SQUARE) { int side = (int)ceilf(N / 4.0f) + 1; int e = k % 4, i = k / 4; float half = side * sp * 0.5f; float u = -half + (i + 0.5f) * sp; if (e == 0) return V(u, 0, half); if (e == 1) return V(half, 0, -u); if (e == 2) return V(-u, 0, -half); return V(-half, 0, u); }
        int ranks = N <= 8 ? 1 : (N <= 20 ? 2 : 3); if (form == FM_LOOSE) ranks = N <= 10 ? 1 : 2; int files = (N + ranks - 1) / ranks;
        float x = (k % files - (files - 1) * 0.5f) * sp, z = -(k / files) * sp; if (form == FM_LOOSE) { x += (hashf(k, r.id, 3) - 0.5f) * sp * 0.4f; z += (hashf(k, r.id, 5) - 0.5f) * sp * 0.4f; } return V(x, 0, z + (ranks - 1) * sp * 0.5f);
    }
    float halfWidth(const Regiment& r) const { vec3 a = slotLocal(r, 0, r.alive), b = slotLocal(r, r.alive - 1, r.alive); return tmax(2.0f, fabsf(a.x - b.x) * 0.5f + 1); }
    void slotWorld(const Regiment& r, int k, int N, float& x, float& z) const { vec3 l = slotLocal(r, k, N); float c = cosf(r.face), s = sinf(r.face); x = r.cx + l.x * c + l.z * s; z = r.cz - l.x * s + l.z * c; }
    void placeRegiment(Regiment& r, float x, float z, float face) {
        nearestPassable(x, z, (D(r).flags & F_HOVER) != 0); r.cx = x; r.cz = z; r.face = face; r.tface = face; r.path.clear(); r.pathi = 0; r.spawnX = x; r.spawnZ = z;
        int k = 0; for (int i = 0; i < r.n; i++) { Soldier& s = sol[r.first + i]; if (!s.alive) continue; s.slot = k; float sx, sz; slotWorld(r, k, r.alive, sx, sz); k++; float tx = sx, tz = sz; if (!isAir(r)) nearestPassable(tx, tz, false); s.x = s.px = tx; s.z = s.pz = tz; s.face = face; }
    }
    void nearestPassable(float& x, float& z, bool hover) const {
        x = clampf(x, 2, MAPW - 2); z = clampf(z, 2, MAPW - 2); int i0 = Map::ci(x), j0 = Map::ci(z); if (map.passable(i0, j0, hover)) return;
        for (int r = 1; r < 30; r++) for (int a = -r; a <= r; a++) for (int b = -r; b <= r; b++) { if (abs(a) != r && abs(b) != r) continue; if (map.passable(i0 + a, j0 + b, hover)) { x = (i0 + a + 0.5f) * CELL; z = (j0 + b + 0.5f) * CELL; return; } }
    }
    // standard deployment: melee in front, missile troops behind, horse on the wings, guns and the general at the back
    void autoDeploy(int side, float zFront = 52, float zBack = 18) {
        std::vector<int> front, second, wings, back, air; int hq = -1;
        for (auto& r : regs) { if (r.side != side) continue; int c = D(r).cls; if (c == C_HQ) hq = r.id; else if (c == C_INF || c == C_PIKE || c == C_ARMOR) front.push_back(r.id); else if (c == C_RANGED) second.push_back(r.id); else if (c == C_CAV) wings.push_back(r.id); else if (c == C_SIEGE) back.push_back(r.id); else air.push_back(r.id); }
        auto row = [&](std::vector<int>& v, float z, float x0, float x1) { int n = (int)v.size(); for (int i = 0; i < n; i++) { float x = n == 1 ? (x0 + x1) * 0.5f : lerpf(x0, x1, i / (float)(n - 1)); place(side, v[i], x, z); } };
        float zm = (zFront + zBack) * 0.5f;
        row(front, zFront, 120 - 14.0f * front.size(), 120 + 14.0f * front.size()); row(second, zFront - 14, 120 - 12.0f * second.size(), 120 + 12.0f * second.size());
        for (size_t i = 0; i < wings.size(); i++) { float x = (i & 1) ? 120 + 14.0f * front.size() + 22 + (i / 2) * 14 : 120 - 14.0f * front.size() - 22 - (i / 2) * 14; place(side, wings[i], clampf(x, 15, 225), zFront - 6); }
        row(back, zBack + 6, 120 - 16.0f * back.size(), 120 + 16.0f * back.size()); row(air, zm, 40, 200);
        if (hq >= 0) place(side, hq, 120, zBack);
    }
    void place(int side, int id, float x, float z) { float face = side ? PI : 0; if (side) { x = MAPW - x; z = MAPW - z; } placeRegiment(regs[id], x, z, face); }
    bool inDeployZone(int side, float z) const { return side == 0 ? z < 70 : z > MAPW - 70; }

    // ------------------------------------------------ pathfinding (A* on the terrain grid)
    void findPath(Regiment& r, float tx, float tz) {
        const UnitDef& d = D(r); r.path.clear(); r.pathi = 0; bool hover = (d.flags & F_HOVER) != 0, veh = (d.flags & (F_VEHICLE | F_BEAST)) != 0;
        if (d.cls == C_AIR) { r.path.push_back(clampf(tx, 2, MAPW - 2)); r.path.push_back(clampf(tz, 2, MAPW - 2)); return; }
        nearestPassable(tx, tz, hover);
        int si = Map::ci(r.cx), sj = Map::ci(r.cz), ti = Map::ci(tx), tj = Map::ci(tz);
        // straight line first: if every cell on it is passable, no search needed
        bool clear = true; { float L = sqrtf((tx - r.cx) * (tx - r.cx) + (tz - r.cz) * (tz - r.cz)); int n = (int)(L / 1.2f) + 1; for (int s = 0; s <= n && clear; s++) { float u = s / (float)n; int i = Map::ci(lerpf(r.cx, tx, u)), j = Map::ci(lerpf(r.cz, tz, u)); if (!map.passable(i, j, hover) || map.speed((i + .5f) * CELL, (j + .5f) * CELL, veh, hover) < 0.5f) clear = false; } }
        if (clear) { r.path.push_back(tx); r.path.push_back(tz); return; }
        static float g[GN * GN]; static int from[GN * GN]; static u8 closed[GN * GN]; std::vector<std::pair<float, int>> open;
        for (int i = 0; i < GN * GN; i++) { g[i] = 1e9f; from[i] = -1; closed[i] = 0; }
        auto H = [&](int c) { int i = c / GN, j = c % GN; float dx = (float)(i - ti), dz = (float)(j - tj); return sqrtf(dx * dx + dz * dz) * 0.85f; };
        int s0 = si * GN + sj, goal = ti * GN + tj; g[s0] = 0; open.push_back({ -H(s0), s0 }); std::push_heap(open.begin(), open.end()); int it = 0; bool found = false;
        while (!open.empty() && it++ < 9000) {
            std::pop_heap(open.begin(), open.end()); int c = open.back().second; open.pop_back(); if (closed[c]) continue; closed[c] = 1; if (c == goal) { found = true; break; }
            int ci_ = c / GN, cj = c % GN;
            for (int k = 0; k < 8; k++) { static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 }; int ni = ci_ + DX[k], nj = cj + DZ[k]; if (!map.passable(ni, nj, hover)) continue;
                if (k >= 4 && (!map.passable(ci_ + DX[k], cj, hover) || !map.passable(ci_, cj + DZ[k], hover))) continue;
                int nc = ni * GN + nj; float sp = map.speed((ni + .5f) * CELL, (nj + .5f) * CELL, veh, hover); if (sp <= 0) continue; float cost = (k >= 4 ? 1.414f : 1.0f) / sp; float ng = g[c] + cost;
                if (ng < g[nc]) { g[nc] = ng; from[nc] = c; open.push_back({ -(ng + H(nc)), nc }); std::push_heap(open.begin(), open.end()); } }
        }
        if (!found) { r.path.push_back(tx); r.path.push_back(tz); return; }
        std::vector<int> cells; for (int c = goal; c != -1 && c != s0; c = from[c]) cells.push_back(c); std::reverse(cells.begin(), cells.end());
        for (size_t k = 0; k < cells.size(); k++) { if (k + 1 < cells.size() && (k % 3) != 2) continue; float x = (cells[k] / GN + 0.5f) * CELL, z = (cells[k] % GN + 0.5f) * CELL; r.path.push_back(x); r.path.push_back(z); }
        r.path.push_back(tx); r.path.push_back(tz);
    }

    // ------------------------------------------------ commands
    Regiment* hqOf(int side) { for (auto& r : regs) if (r.side == side && D(r).cls == C_HQ && !r.dead) return &r; return 0; }
    void issue(const Cmd& c) {   // called at a tick boundary with a command from a player or the AI
        if (c.kind == CK_DOCTRINE) { if (c.a == 0) prio[c.side] = c.b % NPRIO; else if (c.a == 1) aggr[c.side] = c.b % 3; else lives[c.side] = c.b % 3; return; }
        if (c.kind == CK_READY) { ready[c.side] = true; return; }
        if (c.kind == CK_SURRENDER) { if (phase != OVER) { resolve[c.side] = 0; log(-1, 2, "%s HAS SURRENDERED", sideName[c.side]); } return; }
        if (c.kind == CK_CARD) { useCard(c.side, c.a, c.x, c.z); return; }
        if (c.reg < 0 || c.reg >= (int)regs.size()) return; Regiment& r = regs[c.reg]; if (r.side != c.side || r.dead) return;
        if (c.kind == CK_DEPLOY) { if (phase == DEPLOY && inDeployZone(c.side, c.z)) placeRegiment(r, c.x, c.z, c.face); return; }
        if (phase == DEPLOY) { if (c.kind == CK_FORM) { r.form = c.a % NFORM; placeRegiment(r, r.cx, r.cz, r.face); } return; }
        // everything else travels: by runner, rider or radio
        const EraInfo& E = ERAS[era[c.side]]; Courier k; memset(&k, 0, sizeof k); k.cmd = c; k.side = c.side; k.reg = c.reg; k.alive = true; k.seq = ++r.seq; r.pending = true;
        bool isHQ = D(r).cls == C_HQ;
        if (isHQ) { applyOrder(r, c); r.appliedSeq = k.seq; r.pending = false; return; }
        Regiment* hq = hqOf(c.side);
        if (E.physical) { k.radio = false; if (hq) { k.x = hq->cx; k.z = hq->cz; } else { k.x = 120; k.z = c.side ? MAPW - 3 : 3; } k.deliverAt = time + E.baseDelay * (hq ? 1 : 2); }
        else { k.radio = true; k.x = r.cx; k.z = r.cz; k.deliverAt = time + E.baseDelay * (hq ? 1 : 2.5f); }
        cour.push_back(k); event(EV_ORDER, c.side, k.x, 0, k.z, c.reg);
    }
    void applyOrder(Regiment& r, const Cmd& c) {
        if (c.kind == CK_FORM) { r.form = c.a % NFORM; return; }
        r.order = c.a; r.target = c.target; r.hasFace = c.b != 0; r.tface = c.face; r.engaged = -1; r.entrench = 0;
        if (r.routing) { if (r.morale > 30) { r.routing = false; } else return; }
        if (r.order == O_ATTACK && r.target >= 0 && r.target < (int)regs.size()) { Regiment& t = regs[r.target]; float tx = t.vis[r.side] ? t.cx : (t.everSeen ? t.seenX : c.x), tz = t.vis[r.side] ? t.cz : (t.everSeen ? t.seenZ : c.z); findPath(r, tx, tz); }
        else if (r.order == O_HOLD && !(c.x > 0)) { r.path.clear(); r.pathi = 0; }
        else findPath(r, c.x, c.z);
    }
    void updateCouriers() {
        for (auto& k : cour) {
            if (!k.alive) continue; Regiment& r = regs[k.reg]; if (r.dead) { k.alive = false; continue; }
            const EraInfo& E = ERAS[era[k.side]];
            if (!k.radio) {
                float dx = r.cx - k.x, dz = r.cz - k.z, d = sqrtf(dx * dx + dz * dz);
                float sp = E.courierSpeed * (hqDead[k.side] ? 0.75f : 1) * tmax(0.5f, map.speed(k.x, k.z, false, false)); if (map.terr(k.x, k.z) == T_WATER) sp = E.courierSpeed * 0.4f;
                if (time >= k.deliverAt && d < 3.0f) { deliver(k); continue; }
                if (d > 0.01f) { float st = tmin(d, sp * DT); k.x += dx / d * st; k.z += dz / d * st; }
                // a runner who passes too close to the enemy may not arrive
                if ((tick & 3) == 0) { int nearE = nearestEnemySoldier(k.x, k.z, 5.0f, k.side, false); if (nearE >= 0 && rnd() < 0.25f) { k.alive = false; r.pending = false; event(EV_COURIER_DEAD, k.side, k.x, 0, k.z); log(k.side, 2, "MESSENGER TO %s WAS CUT DOWN", D(r).name); } }
            } else { k.x = r.cx; k.z = r.cz; if (time >= k.deliverAt) deliver(k); }
        }
        size_t w = 0; for (size_t i = 0; i < cour.size(); i++) if (cour[i].alive) cour[w++] = cour[i]; cour.resize(w);
    }
    void deliver(Courier& k) { k.alive = false; Regiment& r = regs[k.reg]; if (k.seq > r.appliedSeq) { r.appliedSeq = k.seq; applyOrder(r, k.cmd); } if (r.appliedSeq >= r.seq) r.pending = false; }

    // ------------------------------------------------ command cards
    bool cardReady(int side, int i) const { return cardT[side][i] <= 0; }
    void useCard(int side, int i, float x, float z) {
        if (i < 0 || i > 1 || cardT[side][i] > 0 || phase != FIGHT) return; const CardDef& c = CARDS[era[side]][i]; cardT[side][i] = 90;
        event(EV_CARD, side, x, 0, z, era[side], i); log(side, 1, "%s!", c.name);
        if (c.fx == FX_RALLY) { for (auto& r : regs) if (r.side == side && !r.dead) { r.morale = tmin(100.0f, r.morale + 40); r.inspireT = c.dur; if (r.routing) { r.routing = false; r.order = O_HOLD; r.path.clear(); } } event(EV_RALLY, side, 0, 0, 0); }
        else if (c.fx == FX_BARRAGE) { float flight = c.proj == P_ROCKET ? 4 : c.proj == P_LASER ? 1.5f : c.proj == P_BOMB ? 3 : 2.5f; for (int k = 0; k < c.n; k++) { Strike s; float a = rnd() * 2 * PI, rd = sqrtf(rnd()) * c.radius; s.x = x + cosf(a) * rd; s.z = z + sinf(a) * rd; s.at = time + flight + c.dur * k / tmax(1, c.n); s.dmg = c.dmg; s.splash = c.splash; s.ap = c.ap; s.proj = c.proj; s.side = side; strikes.push_back(s); } }
        else if (c.fx == FX_RECON) { Area a = { x, z, c.radius, time + c.dur, side }; recon.push_back(a); }
        else if (c.fx == FX_SMOKE) { Area a = { x, z, c.radius, time + c.dur, side }; smoke.push_back(a); }
    }

    // ------------------------------------------------ spatial grid
    void buildGrid() {
        gHead.assign(GG * GG, -1); gNext.assign(sol.size(), -1);
        for (int i = 0; i < (int)sol.size(); i++) { Soldier& s = sol[i]; if (!s.alive || s.fled) continue; int gx = clampf(s.x / 4, 0, GG - 1), gz = clampf(s.z / 4, 0, GG - 1); int c = gx * GG + gz; gNext[i] = gHead[c]; gHead[c] = i; }
    }
    template<class F> void query(float x, float z, float r, F f) {
        int x0 = (int)clampf((x - r) / 4, 0, GG - 1), x1 = (int)clampf((x + r) / 4, 0, GG - 1), z0 = (int)clampf((z - r) / 4, 0, GG - 1), z1 = (int)clampf((z + r) / 4, 0, GG - 1);
        for (int a = x0; a <= x1; a++) for (int b = z0; b <= z1; b++) for (int i = gHead[a * GG + b]; i >= 0; i = gNext[i]) f(i);
    }
    int nearestEnemySoldier(float x, float z, float r, int side, bool airToo) {
        int best = -1; float bd = r * r;
        query(x, z, r, [&](int i) { Soldier& s = sol[i]; Regiment& rg = regs[s.reg]; if (rg.side == side || (!airToo && isAir(rg))) return; float dx = s.x - x, dz = s.z - z, d = dx * dx + dz * dz; if (d < bd) { bd = d; best = i; } });
        return best;
    }

    // ------------------------------------------------ vision
    bool losClear(float x0, float z0, float e0, float x1, float z1, float e1) const {
        float dx = x1 - x0, dz = z1 - z0, L = sqrtf(dx * dx + dz * dz); int n = (int)(L / CELL); if (n < 2) return true; int forest = 0;
        for (int s = 1; s < n; s++) { float u = s / (float)n; float x = x0 + dx * u, z = z0 + dz * u; float y = lerpf(e0, e1, u); float h = map.height(x, z); u8 k = map.terr(x, z);
            if (k == T_FOREST) { forest++; h += 5; } else if (k == T_VILLAGE) h += 3; if (h > y) return false; if (forest > 3) return false; }
        for (auto& a : smoke) { float t = clampf(((a.x - x0) * dx + (a.z - z0) * dz) / (L * L), 0, 1); float ex = x0 + dx * t - a.x, ez = z0 + dz * t - a.z; if (ex * ex + ez * ez < a.r * a.r * 0.8f) return false; }
        return true;
    }
    void computeVis() {
        memset(vis, 0, sizeof vis);
        for (auto& r : regs) {
            if (r.dead) continue; const UnitDef& d = D(r); float sight = d.sight * (hqDead[r.side] ? 0.9f : 1); bool air = isAir(r); float e0 = map.height(r.cx, r.cz) + (air ? 25 : 2.5f);
            int i0 = Map::ci(r.cx - sight), i1 = Map::ci(r.cx + sight), j0 = Map::ci(r.cz - sight), j1 = Map::ci(r.cz + sight); u8* V_ = vis[r.side];
            for (int i = i0; i <= i1; i++) for (int j = j0; j <= j1; j++) {
                if (V_[i * GN + j]) continue; float x = (i + .5f) * CELL, z = (j + .5f) * CELL, dx = x - r.cx, dz = z - r.cz, dd = dx * dx + dz * dz; if (dd > sight * sight) continue;
                if (dd < 14 * 14) { V_[i * GN + j] = 1; continue; }
                bool hiddenSpot = (map.t[i][j] == T_FOREST || map.t[i][j] == T_VILLAGE) && dd > 22 * 22;
                if (!hiddenSpot && losClear(r.cx, r.cz, e0, x, z, map.height(x, z) + 1.5f)) V_[i * GN + j] = 1;
            }
        }
        for (auto& a : recon) for (int i = Map::ci(a.x - a.r); i <= Map::ci(a.x + a.r); i++) for (int j = Map::ci(a.z - a.r); j <= Map::ci(a.z + a.r); j++) { float dx = (i + .5f) * CELL - a.x, dz = (j + .5f) * CELL - a.z; if (dx * dx + dz * dz < a.r * a.r) vis[a.side][i * GN + j] = 1; }
        for (auto& r : regs) {
            int o = 1 - r.side; bool v = false; if (!r.dead) { for (int k = 0; k < r.n && !v; k += tmax(1, r.n / 6)) { Soldier& s = sol[r.first + k]; if (s.alive && canSee(o, s.x, s.z)) v = true; } if (!v && canSee(o, r.cx, r.cz)) v = true; if (isAir(r) && !v) { for (auto& q : regs) if (q.side == o && !q.dead) { float dx = q.cx - r.cx, dz = q.cz - r.cz; if (dx * dx + dz * dz < 80 * 80) { v = true; break; } } } }
            r.vis[o] = v; r.vis[r.side] = !r.dead; if (v) { r.seenX = r.cx; r.seenZ = r.cz; r.seenT = time; r.everSeen = true; }
        }
    }

    // ------------------------------------------------ fire and damage
    static float projSpeed(int t) { switch (t) { case P_BULLET: return 160; case P_LASER: case P_RAIL: return 400; case P_SHELL: return 120; case P_ROCKET: return 70; case P_BALL: return 90; case P_BOMB: return 40; case P_ARROW: case P_BOLT: return 55; case P_JAVELIN: return 30; case P_STONE: return 40; case P_BOULDER: return 38; case P_PLASMA: return 90; case P_FIRE: return 30; } return 60; }
    void shoot(int si, int ti, int burstIdx = 0) {
        Soldier& s = sol[si]; Regiment& r = regs[s.reg]; const UnitDef& d = D(r); Soldier& t = sol[ti]; Regiment& tr = regs[t.reg]; const UnitDef& td = D(tr);
        float dx = t.x - s.x, dz = t.z - s.z, dist = sqrtf(dx * dx + dz * dz); bool tAir = isAir(tr);
        Projectile p; memset(&p, 0, sizeof p); p.alive = true; p.type = d.proj; p.side = r.side; p.tgt = ti; p.dmg = d.dmg; p.ap = d.ap; p.splash = d.splash; p.shooter = r.id; p.vsAir = tAir;
        p.sx = s.x; p.sz = s.z; p.sy = map.height(s.x, s.z) + s.alt + 1.3f * d.size;
        if (d.flags & F_VEHICLE) p.sy += 1.2f; if (d.model == M_TREBUCHET) p.sy += 6;
        float acc = d.acc * (1 - 0.4f * dist / tmax(1.0f, d.range)); if (tr.moving) acc *= 0.85f; if (d.flags & F_GUIDED) acc = d.acc;
        for (auto& a : smoke) { float ex = t.x - a.x, ez = t.z - a.z; if (ex * ex + ez * ez < a.r * a.r) acc *= 0.35f; }
        if (r.suppress > 4) acc *= 0.6f; if (s.alt <= 0 && tAir && !(d.flags & F_GUIDED)) acc *= 0.6f;
        if (d.flags & F_INDIRECT) {
            float sc = (1 - d.acc) * dist * 0.12f + 1.5f; float a = rnd() * 2 * PI, rd = sqrtf(rnd()) * sc;
            p.tx = tr.cx + cosf(a) * rd + (t.x - tr.cx) * 0.5f; p.tz = tr.cz + sinf(a) * rd + (t.z - tr.cz) * 0.5f; p.ty = map.height(p.tx, p.tz); p.hit = false; p.tgt = -1;
            p.arc = dist * 0.35f; p.dur = dist / projSpeed(d.proj) * 1.3f + 0.6f;
        } else {
            p.hit = rnd() < acc; p.tx = t.x; p.tz = t.z; p.ty = map.height(t.x, t.z) + t.alt + (tAir ? 0 : 1.0f);
            if (!p.hit) { float a = rnd() * 2 * PI, rd = 1.5f + rnd() * 3; p.tx += cosf(a) * rd; p.tz += sinf(a) * rd; if (!tAir) p.ty = map.height(p.tx, p.tz); }
            float arcK = d.proj == P_ARROW ? 0.16f : d.proj == P_STONE ? 0.1f : d.proj == P_JAVELIN ? 0.2f : d.proj == P_BOULDER ? 0.3f : d.proj == P_BOLT ? 0.06f : d.proj == P_BALL ? 0.03f : d.proj == P_ROCKET ? 0.04f : 0;
            p.arc = dist * arcK; p.dur = dist / projSpeed(d.proj) + 0.02f;
        }
        if (d.proj == P_BOMB) { p.sy = map.height(s.x, s.z) + s.alt; p.arc = 0; p.dur = 1.2f; }
        p.t = -burstIdx * 0.18f;
        proj.push_back(p); event(EV_FIRE, r.side, s.x, p.sy, s.z, d.proj, r.id);
        if (d.flags & F_KAMIKAZE) { p.dur = 0.5f; proj.back() = p; s.alive = 0; s.deadT = time; r.alive--; resolve[r.side] -= r.lossPer * 0.3f; if (r.alive <= 0) r.dead = true; }
    }
    void hurt(int ti, float dmg, int ap, int attReg, bool melee, float fx, float fz, int proj = 0) {
        Soldier& t = sol[ti]; if (!t.alive) return; Regiment& tr = regs[t.reg]; const UnitDef& td = D(tr);
        float mult = ap >= td.armor ? 1.0f : powf(0.3f, (float)(td.armor - ap));
        bool rear = false; float fwx = sinf(tr.face), fwz = cosf(tr.face);
        if (attReg >= 0) {
            Regiment& ar = regs[attReg]; const UnitDef& ad = D(ar);
            if (ad.bonusMask & CB(td.cls)) mult *= ad.bonusMul; if (ar.inspireT > 0) mult *= 1.2f;
            if (melee) {
                float dx = t.x - fx, dz = t.z - fz; float l = sqrtf(dx * dx + dz * dz) + 1e-4f; float along = (dx * fwx + dz * fwz) / l;   // >0: blow lands from behind
                rear = along > 0.35f && tr.form != FM_SQUARE;
                if (rear) mult *= 1.5f;
                if (ar.chargeT > 0) { bool braced = (td.cls == C_PIKE && !rear) || tr.form == FM_SQUARE; mult *= braced ? 0.6f : 2.0f; if (!braced) tr.morale -= 0.8f; }
                if (td.cls == C_PIKE && !rear && (ad.cls == C_CAV) ) { /* pikes answer: the charging horse takes the point */ }
            }
        }
        if (!melee) {
            if ((td.flags & F_SHIELD) && fx * 0 == 0) { float dx = fx - t.x, dz = fz - t.z; if (dx * fwx + dz * fwz > 0) mult *= 0.6f; }
            if (!isAir(tr)) mult *= T_COVER[map.terr(t.x, t.z)] * (1 - 0.35f * tr.entrench);
        }
        t.hp -= dmg * mult; t.hitT = time; tr.lastHitT = time;
        float md = 0.25f; if (attReg >= 0) { const UnitDef& ad = UNITS[regs[attReg].def]; if (ad.flags & F_SUPPRESS) md = 0.6f; if (ad.flags & F_FEAR) md *= 2.5f; } if (rear) md *= 2;
        if (td.cls != C_HQ) tr.morale -= md * (td.flags & F_VEHICLE ? 0.4f : 1); tr.suppress += md;
        if (t.hp <= 0) kill(ti, attReg, proj);
    }
    void kill(int ti, int attReg, int proj) {
        Soldier& t = sol[ti]; if (!t.alive) return; Regiment& tr = regs[t.reg]; const UnitDef& td = D(tr);
        t.alive = 0; t.deadT = time; tr.alive--; losses[tr.side]++; if (attReg >= 0) { regs[attReg].kills++; kills[regs[attReg].side]++; }
        resolve[tr.side] -= tr.lossPer;
        if (td.cls != C_HQ) tr.morale -= (100.0f / tr.n) * ((td.flags & F_VEHICLE) ? 0.5f : 0.85f);
        event(EV_DEATH, tr.side, t.x, map.height(t.x, t.z) + t.alt, t.z, tr.def, proj);
        if (tr.alive <= 0) {
            tr.dead = true; log(-1, tr.side == 0 ? 2 : 1, "%s %s DESTROYED", tr.side ? "ENEMY" : "OUR", td.name);
            for (auto& o : regs) if (o.side == tr.side && !o.dead) { float dx = o.cx - tr.cx, dz = o.cz - tr.cz; if (dx * dx + dz * dz < 30 * 30) o.morale -= 8; }
            if (td.cls == C_HQ) { hqDead[tr.side] = true; resolve[tr.side] -= 12; for (auto& o : regs) if (o.side == tr.side && !o.dead) o.morale -= 22; log(-1, tr.side == 0 ? 2 : 1, "%s GENERAL HAS FALLEN!", tr.side ? "THE ENEMY" : "OUR"); }
        }
    }
    void impact(Projectile& p) {
        float ix = p.tx, iz = p.tz;
        if (p.splash > 0) {
            int att = p.shooter; float sr = p.splash;
            query(ix, iz, sr + 1, [&](int i) { Soldier& s = sol[i]; if (!s.alive) return; Regiment& rg = regs[s.reg]; if (isAir(rg) != p.vsAir) return; float dx = s.x - ix, dz = s.z - iz, d = sqrtf(dx * dx + dz * dz); if (d > sr) return; float k = 1 - d / sr * 0.7f; if (rg.side == p.side) k *= 0.5f; hurt(i, p.dmg * k, p.ap, att, false, ix - dx * 3, iz - dz * 3, p.type); });
            event(EV_IMPACT, p.side, ix, p.ty, iz, p.type, (int)(p.splash * 10));
        } else {
            if (p.hit && p.tgt >= 0 && sol[p.tgt].alive) hurt(p.tgt, p.dmg * rr(0.75f, 1.25f), p.ap, p.shooter, false, p.sx, p.sz, p.type);
            event(EV_IMPACT, p.side, ix, p.ty, iz, p.type, p.hit ? 1 : 0);
        }
        if (p.type == P_BALL) {   // roundshot skips on through the ranks
            float dx = p.tx - p.sx, dz = p.tz - p.sz, l = sqrtf(dx * dx + dz * dz) + 1e-4f; dx /= l; dz /= l; float run = 14;
            query(ix + dx * run * 0.5f, iz + dz * run * 0.5f, run * 0.6f, [&](int i) { Soldier& s = sol[i]; if (!s.alive || isAir(regs[s.reg])) return; float ex = s.x - ix, ez = s.z - iz; float t = ex * dx + ez * dz; if (t < 0 || t > run) return; float px = ex - dx * t, pz = ez - dz * t; if (px * px + pz * pz < 0.8f) hurt(i, p.dmg * 0.7f, p.ap, p.shooter, false, p.sx, p.sz, p.type); });
        }
    }

    // ------------------------------------------------ regiment brains
    bool canTarget(const Regiment& r, const Regiment& e) const {
        const UnitDef& d = D(r); bool eAir = isAir(e);
        if (eAir && !(d.flags & F_AA)) return false; if ((d.flags & F_AAONLY) && !eAir) return false;
        if (d.cls == C_AIR && eAir && !(d.flags & F_AA)) return false; return true;
    }
    float regDist(const Regiment& a, const Regiment& b) const { float dx = a.cx - b.cx, dz = a.cz - b.cz; return sqrtf(dx * dx + dz * dz); }
    bool prioMatch(int pr, const Regiment& e) const { int c = D(e).cls; switch (pr) { case PR_INF: return c == C_INF || c == C_PIKE; case PR_CAV: return c == C_CAV; case PR_RANGED: return c == C_RANGED; case PR_SIEGE: return c == C_SIEGE; case PR_ARMOR: return c == C_ARMOR; case PR_AIR: return c == C_AIR; case PR_HQ: return c == C_HQ; } return false; }
    void setDest(Regiment& r, float x, float z) { findPath(r, x, z); }
    void think(Regiment& r) {
        const UnitDef& d = D(r); int s = r.side;
        // regiment slots get re-packed as men fall
        { int k = 0; for (int i = 0; i < r.n; i++) { Soldier& q = sol[r.first + i]; if (q.alive) q.slot = k++; } }
        if (r.routing) {
            r.engaged = -1; float ez = s ? MAPW - 1 : 1; if (r.path.empty() || r.pathi * 2 >= (int)r.path.size()) setDest(r, r.cx, ez);
            float nd = 1e9f; for (auto& e : regs) if (e.side != s && !e.dead && !isAir(e)) nd = tmin(nd, regDist(r, e));
            if (r.morale > 45 && nd > 30) { r.routing = false; r.order = O_HOLD; r.path.clear(); r.pathi = 0; log(s, 1, "%s HAVE RALLIED", d.name); event(EV_RALLY, s, r.cx, 0, r.cz); }
            return;
        }
        if (d.cls != C_HQ && lives[s] == 0 && r.alive < r.n * 0.35f && r.order != O_FALLBACK) {
            Regiment* hq = hqOf(s); float bx = hq ? hq->cx : r.cx, bz = hq ? hq->cz : (s ? MAPW - 20 : 20); r.order = O_FALLBACK; setDest(r, bx + rr(-10, 10), bz + (s ? -8.0f : 8.0f)); log(s, 0, "%s FALL BACK TO SPARE LIVES", d.name);
        }
        bool ranged = d.range > 6; float engR;
        int ag = aggr[s];
        switch (r.order) {
        case O_ADVANCE: engR = ranged ? d.range + 12 : (ag == 2 ? 40.0f : ag == 1 ? 30.0f : 20.0f); break;
        case O_ATTACK: engR = ranged ? d.range : (ag == 0 ? 12.0f : 18.0f); break;
        case O_MARCH: case O_FALLBACK: engR = (d.flags & F_FIREMOVE) ? d.range : 0; if (!ranged) engR = 3; break;
        default: engR = ranged ? d.range : (ag == 2 ? 22.0f : ag == 1 ? 12.0f : 6.0f); break;
        }
        if (d.cls == C_AIR && r.order != O_MARCH) engR = tmax(engR, 70.0f);
        int best = -1; float bs = 1e9f;
        if (r.order == O_ATTACK && r.target >= 0) { Regiment& t = regs[r.target]; if (!t.dead && t.vis[s] && canTarget(r, t)) { best = t.id; } }
        if (best < 0) for (auto& e : regs) {
            if (e.side == s || e.dead || !e.vis[s] || !canTarget(r, e)) continue; float dd = regDist(r, e) - halfWidth(e) * 0.5f; if (dd > engR) continue;
            if ((d.flags & F_INDIRECT) && regDist(r, e) < d.minRange) continue;
            float sc = dd; if (prioMatch(prio[s], e)) sc -= 45; if (prio[s] == PR_WEAKEST) sc += 40.0f * e.alive / e.n; if (e.engaged == r.id) sc -= 10; if ((d.flags & F_AA) && isAir(e)) sc -= 60; if (e.routing) sc += ag == 2 ? -5 : 25;
            if (sc < bs) { bs = sc; best = e.id; }
        }
        r.engaged = best;
        if (best >= 0) {
            Regiment& t = regs[best]; float dist = regDist(r, t);
            if (d.cls == C_AIR) { setDestDirect(r, t.cx, t.cz); }
            else if (ranged && !(d.flags & F_INDIRECT && dist < d.minRange)) {
                bool mayMove = r.order == O_ADVANCE || r.order == O_ATTACK;
                if (dist > d.range * 0.92f && mayMove && !(d.flags & F_SETUP && r.order != O_ATTACK && dist > d.range * 1.4f)) { float dx = (t.cx - r.cx) / dist, dz = (t.cz - r.cz) / dist; float gx = t.cx - dx * d.range * 0.8f, gz = t.cz - dz * d.range * 0.8f; if (needRepath(r, gx, gz)) setDest(r, gx, gz); }
                else if (r.order != O_MARCH && r.order != O_FALLBACK) { r.path.clear(); r.pathi = 0; }
                // cautious missile troops step back from charging melee
                if (ag == 0 && d.cls == C_RANGED) for (auto& e : regs) { if (e.side == s || e.dead || !e.vis[s] || UNITS[e.def].range > 6 || isAir(e)) continue; float ed = regDist(r, e); if (ed < 14 && UNITS[e.def].speed <= d.speed * 1.2f) { float dx = (r.cx - e.cx) / ed, dz = (r.cz - e.cz) / ed; setDest(r, r.cx + dx * 18, r.cz + dz * 18); break; } }
            } else if (!ranged || dist < 4) {
                bool go = r.order == O_ADVANCE || r.order == O_ATTACK || (r.order == O_HOLD && dist < engR);
                if (go) { if (needRepath(r, t.cx, t.cz)) setDest(r, t.cx, t.cz); if ((d.flags & F_CHARGE) && dist < 30 && dist > 6 && r.chargeT <= 0 && !r.routing) { r.chargeT = 4; event(EV_CHARGE, s, r.cx, 0, r.cz, r.def); } }
            }
        } else if (r.order == O_ATTACK && r.target >= 0) {
            Regiment& t = regs[r.target]; if (t.dead) { r.order = O_HOLD; r.target = -1; } else if (r.path.empty() || r.pathi * 2 >= (int)r.path.size()) { if (t.everSeen && (fabsf(t.seenX - r.cx) > 4 || fabsf(t.seenZ - r.cz) > 4)) setDest(r, t.seenX, t.seenZ); else { r.order = O_HOLD; r.target = -1; } }
        }
        if (r.order == O_FALLBACK && (r.path.empty() || r.pathi * 2 >= (int)r.path.size())) r.order = O_HOLD;
    }
    void setDestDirect(Regiment& r, float x, float z) { r.path.clear(); r.pathi = 0; r.path.push_back(clampf(x, 2, MAPW - 2)); r.path.push_back(clampf(z, 2, MAPW - 2)); }
    bool needRepath(const Regiment& r, float x, float z) const { if (r.path.size() < 2) return true; float ex = r.path[r.path.size() - 2] - x, ez = r.path.back() - z; return ex * ex + ez * ez > 36; }

    void moveRegiment(Regiment& r) {
        const UnitDef& d = D(r); r.moving = false; bool veh = isVeh(r), hover = (d.flags & F_HOVER) != 0;
        if (r.chargeT > 0) r.chargeT -= DT; if (r.inspireT > 0) r.inspireT -= DT; r.suppress *= 0.985f;
        if (r.pathi * 2 + 1 < (int)r.path.size()) {
            float wx = r.path[r.pathi * 2], wz = r.path[r.pathi * 2 + 1]; float dx = wx - r.cx, dz = wz - r.cz, dist = sqrtf(dx * dx + dz * dz);
            if (dist < 1.2f) { r.pathi++; }
            else {
                float sp = d.speed * (isAir(r) ? 1 : tmax(0.25f, map.speed(r.cx, r.cz, veh, hover)));
                if (r.form == FM_COLUMN) sp *= 1.15f; if (r.form == FM_SQUARE) sp *= 0.5f; if (r.chargeT > 0) sp *= 1.6f; if (r.routing) sp *= 1.2f; if (r.suppress > 6 && !veh) sp *= 0.6f;
                if (!isAir(r) && r.chargeT <= 0 && !r.routing) { float lag = 0; int c = 0; for (int i = 0; i < r.n; i += tmax(1, r.n / 5)) { Soldier& s = sol[r.first + i]; if (!s.alive) continue; float sx, sz; slotWorld(r, s.slot, r.alive, sx, sz); lag += fabsf(s.x - sx) + fabsf(s.z - sz); c++; } if (c && lag / c > 7) sp *= 0.45f; }
                float st = tmin(dist, sp * DT); r.cx += dx / dist * st; r.cz += dz / dist * st; r.moving = true; r.entrench = 0;
                float want = atan2f(dx, dz); float da = wrapAng(want - r.face); float tr = (veh ? 1.2f : 2.2f) * DT; r.face += clampf(da, -tr, tr);
            }
        } else {
            float want = r.face;
            if (r.engaged >= 0) { Regiment& t = regs[r.engaged]; want = atan2f(t.cx - r.cx, t.cz - r.cz); } else if (r.hasFace) want = r.tface;
            float da = wrapAng(want - r.face); float tr = (veh ? 0.9f : 1.6f) * DT; r.face += clampf(da, -tr, tr);
            if ((r.order == O_HOLD) && r.engaged < 0) r.entrench = tmin(1.0f, r.entrench + DT / 25);
        }
    }

    void updateSoldiers() {
        for (int ri = 0; ri < (int)regs.size(); ri++) {
            Regiment& r = regs[ri]; if (r.dead && r.alive <= 0) continue; const UnitDef& d = D(r); bool air = isAir(r), veh = isVeh(r), hover = (d.flags & F_HOVER) != 0;
            float rad = (d.flags & F_VEHICLE) ? 2.4f : (d.flags & F_BEAST) ? 2.8f : (d.model == M_HORSE || d.model == M_HOUND) ? 0.9f : 0.42f * d.size;
            Regiment* tgtR = r.engaged >= 0 ? &regs[r.engaged] : 0; float tdist = tgtR ? regDist(r, *tgtR) : 1e9f;
            bool meleeMode = tgtR && !isAir(*tgtR) && (d.range <= 6 || tdist < 6) && tdist < 14 && !air;
            for (int k = 0; k < r.n; k++) {
                int si = r.first + k; Soldier& s = sol[si]; if (!s.alive || s.fled) continue; s.px = s.x; s.pz = s.z; s.palt = s.alt; if (s.cd > 0) s.cd -= DT;
                float gx, gz; slotWorld(r, s.slot, r.alive, gx, gz);
                if (air) {
                    if (d.flags & F_HELI) { if (tgtR) { float dx = s.x - tgtR->cx, dz = s.z - tgtR->cz, l = sqrtf(dx * dx + dz * dz) + 1e-3f; float keep = d.range * 0.75f; gx = tgtR->cx + dx / l * keep + (gx - r.cx) * 0.5f; gz = tgtR->cz + dz / l * keep + (gz - r.cz) * 0.5f; } }
                    else { s.orbit += DT * d.speed / 18.0f; float R = tgtR ? 16.0f : 22.0f; float cx = tgtR ? tgtR->cx : r.cx, cz = tgtR ? tgtR->cz : r.cz; gx = cx + cosf(s.orbit) * R; gz = cz + sinf(s.orbit) * R; }
                    if (d.flags & F_KAMIKAZE && tgtR) { gx = tgtR->cx + (k % 5 - 2) * 1.5f; gz = tgtR->cz + (k / 5 - 2) * 1.5f; }
                    float dx = gx - s.x, dz = gz - s.z, dist = sqrtf(dx * dx + dz * dz); float sp = d.speed * 1.3f; if (dist > 0.01f) { float st = tmin(dist, sp * DT); s.x += dx / dist * st; s.z += dz / dist * st; float want = atan2f(dx, dz); s.face += clampf(wrapAng(want - s.face), -3 * DT, 3 * DT); }
                    float wantAlt = (d.flags & F_HELI) ? 9.0f : (d.proj == P_BOMB && tgtR && tdist < 25 ? 10.0f : (d.flags & F_KAMIKAZE) && tgtR ? 4.0f : 22.0f); s.alt += (wantAlt - s.alt) * 0.05f;
                    s.x = clampf(s.x, 1, MAPW - 1); s.z = clampf(s.z, 1, MAPW - 1);
                    if (tgtR && s.cd <= 0 && !r.routing) { int ti = pickTarget(*tgtR); if (ti >= 0) { Soldier& t = sol[ti]; float ex = t.x - s.x, ez = t.z - s.z; if (ex * ex + ez * ez < d.range * d.range * 1.2f) { for (int b = 0; b < d.burst; b++) shoot(si, ti, b); s.cd = 1.0f / d.rof * rr(0.8f, 1.25f); } } }
                    continue;
                }
                // melee: find someone to fight
                if (s.tgt >= 0) { Soldier& t = sol[s.tgt]; float ex = t.x - s.x, ez = t.z - s.z; if (!t.alive || ex * ex + ez * ez > 64) s.tgt = -1; }
                if (s.tgt < 0 && !r.routing && ((tick + k) & 3) == 0) { float sr = meleeMode ? 9.0f : 2.6f + d.reach; s.tgt = nearestEnemySoldier(s.x, s.z, sr, r.side, false); }
                bool firing = false;
                if (s.tgt >= 0 && d.melee > 0) {
                    Soldier& t = sol[s.tgt]; Regiment& tr = regs[t.reg]; float trad = isVeh(tr) ? 2.4f : 0.45f;
                    float ex = t.x - s.x, ez = t.z - s.z, el = sqrtf(ex * ex + ez * ez) + 1e-4f; float reach = d.reach + rad + trad;
                    if (el > reach * 0.9f) { gx = t.x - ex / el * reach * 0.8f; gz = t.z - ez / el * reach * 0.8f; }
                    else { gx = s.x; gz = s.z; if (s.cd <= 0) { float dm = d.melee * rr(0.7f, 1.3f); if (r.routing) dm *= 0.3f; hurt(s.tgt, dm, d.ap, r.id, true, s.x, s.z); s.cd = (veh ? 1.4f : 1.0f) * rr(0.85f, 1.2f); event(EV_MELEE, r.side, s.x, 0, s.z, d.weap, d.model); if (d.flags & F_TRAMPLE) query(t.x, t.z, 2.5f, [&](int i) { if (i != s.tgt && sol[i].alive && regs[sol[i].reg].side != r.side && !isAir(regs[sol[i].reg]) && rnd() < 0.3f) hurt(i, d.melee * 0.5f, d.ap, r.id, true, s.x, s.z); }); } }
                    s.face += clampf(wrapAng(atan2f(ex, ez) - s.face), -6 * DT, 6 * DT); firing = true;
                } else if (tgtR && d.range > 0 && d.dmg > 0 && !r.routing && (!r.moving || (d.flags & F_FIREMOVE))) {
                    if (s.cd <= 0) { int ti = pickTarget(*tgtR); if (ti >= 0) { Soldier& t = sol[ti]; float ex = t.x - s.x, ez = t.z - s.z, dd = sqrtf(ex * ex + ez * ez); float hb = clampf((map.height(s.x, s.z) - map.height(t.x, t.z)) * 0.02f, -0.1f, 0.2f); float rng_ = d.range * (1 + hb);
                        if (dd <= rng_ && (!(d.flags & F_INDIRECT) || dd >= d.minRange)) { for (int b = 0; b < d.burst; b++) shoot(si, ti, b); s.cd = 1.0f / d.rof * rr(0.8f, 1.25f); r.lastFireT = time; } else s.cd = 0.3f; } }
                    if (!r.moving) { Soldier* t = 0; if (tgtR) { float want = atan2f(tgtR->cx - s.x, tgtR->cz - s.z); s.face += clampf(wrapAng(want - s.face), -4 * DT, 4 * DT); firing = true; } (void)t; }
                }
                // steer toward the goal, push off neighbours
                float dx = gx - s.x, dz = gz - s.z, dist = sqrtf(dx * dx + dz * dz);
                float sp = d.speed * 1.35f * (r.chargeT > 0 ? 1.6f : 1) * (r.routing ? 1.25f : 1); float terr = map.speed(s.x, s.z, veh, hover); sp *= tmax(0.3f, terr);
                float vx = 0, vz = 0; if (dist > 0.05f) { float v = tmin(sp, dist * 4); vx = dx / dist * v; vz = dz / dist * v; }
                if (((tick + k) & 1) == 0) query(s.x, s.z, rad * 2 + 0.5f, [&](int i) { if (i == si) return; Soldier& o = sol[i]; if (isAir(regs[o.reg])) return; float ox = s.x - o.x, oz = s.z - o.z, od = ox * ox + oz * oz; float orad = isVeh(regs[o.reg]) ? 2.4f : 0.45f; float m = rad + orad; if (od < m * m && od > 1e-6f) { float l = sqrtf(od); float push = (m - l) / m * 3.5f; vx += ox / l * push; vz += oz / l * push; } });
                float nx = s.x + vx * DT, nz = s.z + vz * DT;
                if (map.speed(nx, nz, veh, hover) > 0) { s.x = nx; s.z = nz; } else if (map.speed(nx, s.z, veh, hover) > 0) s.x = nx; else if (map.speed(s.x, nz, veh, hover) > 0) s.z = nz;
                float mv = sqrtf(vx * vx + vz * vz); if (mv > 0.3f) { s.anim += mv * DT * 1.6f; if (!firing) s.face += clampf(wrapAng(atan2f(vx, vz) - s.face), -5 * DT, 5 * DT); }
                else if (!firing) s.face += clampf(wrapAng(r.face - s.face), -3 * DT, 3 * DT);
                if (r.routing) { float ez = r.side ? MAPW - 1.5f : 1.5f; if (fabsf(s.z - ez) < 2.5f) { s.fled = 1; s.alive = 0; r.alive--; resolve[r.side] -= r.lossPer * 0.5f; if (r.alive <= 0) { r.dead = true; r.fled = true; log(-1, r.side ? 1 : 2, "%s %s FLED THE FIELD", r.side ? "ENEMY" : "OUR", d.name); } } }
            }
        }
    }
    int pickTarget(Regiment& t) { if (t.alive <= 0) return -1; for (int tries = 0; tries < 6; tries++) { int k = (int)(rnd() * t.n); if (k >= t.n) k = t.n - 1; if (sol[t.first + k].alive) return t.first + k; } for (int k = 0; k < t.n; k++) if (sol[t.first + k].alive) return t.first + k; return -1; }

    void updateProjectiles() {
        for (auto& p : proj) { if (!p.alive) continue; p.t += DT; if (p.t >= p.dur) { p.alive = false; impact(p); } }
        size_t w = 0; for (size_t i = 0; i < proj.size(); i++) if (proj[i].alive) proj[w++] = proj[i]; proj.resize(w);
        for (auto& s : strikes) if (s.at <= time && s.at > -1) {
            Projectile p; memset(&p, 0, sizeof p); p.alive = false; p.type = s.proj; p.side = s.side; p.tgt = -1; p.dmg = s.dmg; p.ap = s.ap; p.splash = s.splash; p.shooter = -1; p.tx = s.x; p.tz = s.z; p.ty = map.height(s.x, s.z); p.sx = s.x; p.sz = s.z - 20; impact(p); s.at = -2;
        }
        size_t w2 = 0; for (size_t i = 0; i < strikes.size(); i++) if (strikes[i].at > -1) strikes[w2++] = strikes[i]; strikes.resize(w2);
    }

    void updateMorale() {
        for (auto& r : regs) {
            if (r.dead) continue; const UnitDef& d = D(r); if (d.cls == C_HQ) { r.morale = 100; continue; }
            bool quiet = time - r.lastHitT > 6;
            if (quiet) r.morale += 2.0f * DT; if (r.routing && quiet) r.morale += 2.5f * DT;
            Regiment* hq = hqOf(r.side); if (hq && regDist(r, *hq) < 35) r.morale += 1.0f * DT;
            for (auto& o : regs) if (o.side == r.side && !o.dead && o.id != r.id && (UNITS[o.def].flags & F_INSPIRE) && regDist(r, o) < 28) { r.morale += 1.5f * DT; break; }
            if (r.inspireT > 0) r.morale += 3 * DT;
            r.morale = clampf(r.morale, 0, 100);
            if (!r.routing && r.morale < 15) {
                r.routing = true; r.engaged = -1; r.chargeT = 0; r.path.clear(); r.pathi = 0; log(-1, r.side ? 1 : 2, "%s %s ARE ROUTING!", r.side ? "ENEMY" : "OUR", d.name); event(EV_ROUT, r.side, r.cx, 0, r.cz, r.def);
                for (auto& o : regs) if (o.side == r.side && !o.dead && o.id != r.id && regDist(r, o) < 25) o.morale -= 7;
            }
            if (r.routing && r.alive < r.n * 0.12f) { for (int i = 0; i < r.n; i++) { Soldier& s = sol[r.first + i]; if (s.alive) { s.alive = 0; s.fled = 1; resolve[r.side] -= r.lossPer * 0.5f; } } r.alive = 0; r.dead = true; r.fled = true; log(-1, r.side ? 1 : 2, "%s %s HAVE SCATTERED", r.side ? "ENEMY" : "OUR", d.name); }
        }
    }
    void updateObjectives() {
        for (auto& o : obj) {
            int c[2] = { 0, 0 };
            query(o.x, o.z, 12, [&](int i) { Soldier& s = sol[i]; Regiment& r = regs[s.reg]; if (!s.alive || r.routing || isAir(r)) return; float dx = s.x - o.x, dz = s.z - o.z; if (dx * dx + dz * dz < 144) c[r.side]++; });
            float rate = 0.5f / 8.0f; int before = o.owner;
            if (c[0] > 0 && c[1] == 0) o.prog = tmax(-1.0f, o.prog - rate); else if (c[1] > 0 && c[0] == 0) o.prog = tmin(1.0f, o.prog + rate);
            if (o.prog <= -1) o.owner = 0; else if (o.prog >= 1) o.owner = 1; else if (o.owner == 0 && o.prog > 0) o.owner = -1; else if (o.owner == 1 && o.prog < 0) o.owner = -1;
            if (o.owner != before && o.owner >= 0) { event(EV_CAPTURE, o.owner, o.x, 0, o.z); log(-1, o.owner == 0 ? 1 : 2, "%s TAKEN %s", (&o == &obj[0]) ? "OBJECTIVE A" : (&o == &obj[1]) ? "OBJECTIVE B" : "OBJECTIVE C", o.owner == 0 ? "BY US" : "BY THE ENEMY"); }
        }
        int h0 = 0, h1 = 0; for (auto& o : obj) { if (o.owner == 0) h0++; if (o.owner == 1) h1++; }
        if (h0 > h1) resolve[1] -= 0.1f * (h0 - h1); else if (h1 > h0) resolve[0] -= 0.1f * (h1 - h0);
    }
    void checkVictory() {
        if (phase != FIGHT) return;
        for (int s = 0; s < 2; s++) {
            bool any = false; for (auto& r : regs) if (r.side == s && !r.dead && !r.routing && D(r).cls != C_HQ) any = true;
            if (!any) lostT[s] += DT; else lostT[s] = 0;
            if (lostT[s] > 4 || resolve[s] <= 0) { resolve[s] = tmax(0.0f, resolve[s]); winner = 1 - s; }
        }
        if (winner < 0 && holdSide >= 0 && time >= holdTime) winner = holdSide;
        if (winner < 0 && time >= timeLimit) winner = resolve[0] >= resolve[1] ? 0 : 1;
        if (winner >= 0) { phase = OVER; endT = time; event(EV_WIN, winner, 0, 0, 0); log(-1, winner == 0 ? 1 : 2, "%s", winner == 0 ? "THE ENEMY ARMY BREAKS. VICTORY!" : "OUR ARMY BREAKS. DEFEAT."); }
    }

    // ------------------------------------------------ the AI general: same orders, same couriers, same fog
    void aiIssue(int s, Regiment& r, int order, float x, float z, int target = -1) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_ORDER; c.side = (u8)s; c.reg = (i16)r.id; c.a = (u8)order; c.x = x; c.z = z; c.target = (i16)target; c.face = s ? PI : 0; c.b = 0; issue(c); r.aiTarget = target; r.aiT = time; }
    void aiThink(int s) {
        int L = aiLevel[s]; float fz = s ? -1.0f : 1.0f;   // forward
        std::vector<int> mine, foes; for (auto& r : regs) { if (r.dead) continue; if (r.side == s) mine.push_back(r.id); else if (r.vis[s]) foes.push_back(r.id); }
        // cards
        for (int ci = 0; ci < 2; ci++) if (cardReady(s, ci)) {
            const CardDef& c = CARDS[era[s]][ci]; int routing = 0; for (int id : mine) if (regs[id].routing) routing++;
            if (c.fx == FX_RALLY && (routing >= 2 || (routing >= 1 && L >= 2))) useCard(s, ci, 0, 0);
            else if (c.fx == FX_BARRAGE && !foes.empty() && time > 40) { int best = -1, bn = 0; for (int id : foes) { Regiment& e = regs[id]; if (isAir(e)) continue; int n = 0; for (int id2 : foes) if (regDist(e, regs[id2]) < 18) n += regs[id2].alive; bool friendsNear = false; for (int m : mine) if (regDist(regs[m], e) < c.radius + 6) friendsNear = true; if (!friendsNear && n > bn) { bn = n; best = id; } } if (best >= 0) useCard(s, ci, regs[best].cx, regs[best].cz); }
            else if (c.fx == FX_RECON && foes.size() < 2 && time > 30) useCard(s, ci, 120, s ? 70.0f : 170.0f);
            else if (c.fx == FX_SMOKE && time > 60 && foes.size() >= 3) { Regiment* front = 0; for (int id : mine) { Regiment& r = regs[id]; if (D(r).cls == C_INF && r.moving && (!front || (r.cz - front->cz) * fz > 0)) front = &r; } if (front) useCard(s, ci, front->cx, front->cz + fz * 20); }
        }
        // objectives we do not hold, nearest-first for each regiment
        for (int id : mine) {
            Regiment& r = regs[id]; const UnitDef& d = D(r); if (r.routing || r.pending) continue; if (time - r.aiT < (L == 0 ? 10 : L == 1 ? 5 : 3)) continue;
            if (d.cls == C_HQ) { float bz = s ? MAPW - 30 : 30; Regiment* front = 0; for (int m : mine) if (D(regs[m]).cls == C_INF || D(regs[m]).cls == C_PIKE) { if (!front || (regs[m].cz - front->cz) * fz < 0) front = &regs[m]; } float wz = front ? front->cz - fz * 35 : bz; if ((wz - bz) * fz < 0) wz = bz; if (fabsf(wz - r.cz) > 15) aiIssue(s, r, O_MARCH, 120, wz); continue; }
            if (r.alive < r.n * 0.3f && r.morale < 40 && L >= 1) { Regiment* hq = hqOf(s); if (hq && regDist(r, *hq) > 25 && r.order != O_FALLBACK) { aiIssue(s, r, O_FALLBACK, hq->cx, hq->cz + fz * 8); continue; } }
            if (r.engaged >= 0 && d.range <= 6 && regDist(r, regs[r.engaged]) < 12) continue;   // already locked in melee
            int best = -1; float bs = 1e9f;
            for (int eid : foes) {
                Regiment& e = regs[eid]; const UnitDef& ed = D(e); if (!canTarget(r, e)) continue; float dist = regDist(r, e); float sc = dist;
                if (L >= 1) {
                    if (d.bonusMask & CB(ed.cls)) sc -= 40; if (ed.bonusMask & CB(d.cls)) sc += 50;
                    if (d.cls == C_CAV) { if (ed.cls == C_RANGED || ed.cls == C_SIEGE) sc -= 30; if (ed.cls == C_PIKE) sc += 80; }
                    if (d.cls == C_PIKE && ed.cls != C_CAV && ed.cls != C_ARMOR) sc += 15;
                    if (ed.cls == C_HQ) sc -= L >= 2 ? 15 : 0; if (e.routing) sc += 30;
                    if (L >= 2) { int guards = 0; for (int g : foes) if (g != eid && regDist(regs[g], e) < 20 && D(regs[g]).cls == C_PIKE) guards++; if (d.cls == C_CAV) sc += guards * 35; sc -= 20.0f * (1 - e.alive / (float)e.n); }
                }
                if (sc < bs) { bs = sc; best = eid; }
            }
            if (d.cls == C_SIEGE || (d.cls == C_RANGED && (d.flags & F_AAONLY))) {
                // guns stay behind the line, inside range of whatever is in front
                Regiment* front = 0; for (int m : mine) { int c = D(regs[m]).cls; if ((c == C_INF || c == C_PIKE || c == C_ARMOR) && (!front || (regs[m].cz - front->cz) * fz > 0)) front = &regs[m]; }
                float wz = front ? front->cz - fz * 22 : r.cz; if (d.flags & F_AAONLY) wz = front ? front->cz - fz * 12 : r.cz;
                if (best >= 0 && regDist(r, regs[best]) < d.range * 0.95f) { if (r.order != O_HOLD) aiIssue(s, r, O_HOLD, r.cx, r.cz); }
                else if (fabsf(wz - r.cz) > 12 || r.order != O_ADVANCE) aiIssue(s, r, O_ADVANCE, clampf(front ? front->cx : r.cx, 20, 220), wz);
                continue;
            }
            if (d.cls == C_RANGED) {
                Regiment* screen = 0; for (int m : mine) { int c = D(regs[m]).cls; if ((c == C_INF || c == C_PIKE) && (!screen || regDist(regs[m], r) < regDist(*screen, r))) screen = &regs[m]; }
                if (best >= 0 && regDist(r, regs[best]) < d.range * 1.1f) { if (r.order != O_HOLD || r.aiTarget != best) aiIssue(s, r, O_HOLD, r.cx, r.cz, best); }
                else if (screen) { float wx = screen->cx, wz = screen->cz - fz * 10; if (fabsf(wz - r.cz) + fabsf(wx - r.cx) > 10) aiIssue(s, r, O_ADVANCE, wx, wz); }
                else if (best >= 0) aiIssue(s, r, O_ATTACK, regs[best].cx, regs[best].cz, best);
                continue;
            }
            float reach = d.cls == C_AIR ? 260.0f : L == 0 ? 60.0f : 110.0f;
            if (best >= 0 && bs < reach) { if (r.aiTarget != best || r.order != O_ATTACK) aiIssue(s, r, O_ATTACK, regs[best].cx, regs[best].cz, best); continue; }
            // nothing to hit: take objectives (cavalry the flanks, the rest the centre)
            int want = 1; if (d.cls == C_CAV || (L >= 1 && (r.id % 3) == 0)) want = (r.id & 1) ? 0 : 2;
            if (obj[want].owner == s) { for (int o = 0; o < 3; o++) if (obj[o].owner != s) { want = o; break; } }
            float ox = obj[want].x + ((r.id * 37) % 21 - 10), oz = obj[want].z + ((r.id * 53) % 15 - 7);
            if (obj[want].owner == s && time < 240) { oz += fz * 10; }
            if (fabsf(ox - r.cx) + fabsf(oz - r.cz) > 12 && (r.order != O_ADVANCE || r.aiTarget != -10 - want)) { aiIssue(s, r, O_ADVANCE, ox, oz); r.aiTarget = -10 - want; }
        }
    }

    // ------------------------------------------------ the tick
    void step(const std::vector<Cmd>& cmds) {
        ev.clear();
        for (const Cmd& c : cmds) issue(c);
        if (phase == DEPLOY) {
            deployT += DT; for (int s = 0; s < 2; s++) if (ai[s]) ready[s] = true;
            if (ready[0] && ready[1]) { phase = FIGHT; computeVis(); log(-1, 0, "THE BATTLE BEGINS"); for (auto& r : regs) { r.path.clear(); r.pathi = 0; } }
            for (auto& s : sol) { s.px = s.x; s.pz = s.z; s.palt = s.alt; }
            return;
        }
        if (phase == OVER) { time += DT; tick++; for (auto& s : sol) { s.px = s.x; s.pz = s.z; s.palt = s.alt; } return; }
        time += DT; tick++;
        buildGrid();
        if (tick % 10 == 0) computeVis();
        updateCouriers();
        for (auto& r : regs) if (!r.dead && ((tick + r.id) % 6) == 0) think(r);
        for (auto& r : regs) if (!r.dead) moveRegiment(r);
        updateSoldiers();
        updateProjectiles();
        updateMorale();
        if (tick % 10 == 0) updateObjectives();
        for (int s = 0; s < 2; s++) for (int i = 0; i < 2; i++) if (cardT[s][i] > 0) cardT[s][i] -= DT;
        { size_t w = 0; for (size_t i = 0; i < recon.size(); i++) if (recon[i].until > time) recon[w++] = recon[i]; recon.resize(w); w = 0; for (size_t i = 0; i < smoke.size(); i++) if (smoke[i].until > time) smoke[w++] = smoke[i]; smoke.resize(w); }
        for (int s = 0; s < 2; s++) if (ai[s]) { aiClock[s] += DT; float iv = aiLevel[s] == 0 ? 3.0f : aiLevel[s] == 1 ? 1.5f : 0.8f; if (aiClock[s] >= iv) { aiClock[s] = 0; aiThink(s); } }
        checkVictory();
    }
    u32 hash() const { u32 h = 2166136261u; auto mixf = [&](float f) { u32 u; memcpy(&u, &f, 4); h = (h ^ u) * 16777619u; }; for (auto& s : sol) { mixf(s.x); mixf(s.z); mixf(s.hp); } mixf(resolve[0]); mixf(resolve[1]); h ^= rng; return h; }
};
