// world.h - the five drop zones: their skies, terrain, scenery and the static world mesh.
// The landing target always sits at the origin; terrain is a height function per theme, flattened round the target.
#pragma once
#include "mesh.h"

enum Theme { T_FARM, T_MESA, T_ISLES, T_PEAKS, T_CITY };

struct Level {
    const char* name; const char* blurb; int theme; u32 seed;
    vec3 skyTop, skyHor, fog; float fogStart, fogEnd; vec3 sun, sunCol; float amb, night;
    vec3 wind; float exitAlt; int rings, gates; float diff;
    bool clouds; float cloudAlt, cloudCover; vec3 cloudCol; bool water; vec3 waterCol;
    float par; vec3 suitA, suitB, canA, canB;
};

static const Level g_levels[] = {
    { "PATCHWORK VALLEY", "FARMLAND AT NOON. LIGHT WIND, EASY RINGS.", T_FARM, 1201,
      V(0.22f, 0.42f, 0.85f), V(0.72f, 0.82f, 0.94f), V(0.70f, 0.78f, 0.88f), 1400, 5600, V(0.45f, 0.8f, 0.35f), V(1.0f, 0.95f, 0.84f), 0.42f, 0,
      V(1.5f, 0, 1.0f), 3000, 10, 3, 0.25f, true, 2150, 0.32f, V(1, 1, 1), true, V(0.25f, 0.45f, 0.55f), 115,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(1.0f, 0.3f, 0.1f), V(1.0f, 0.95f, 0.85f) },
    { "RED MESA", "DESERT AT GOLDEN HOUR. GUSTY, WIDER LINES.", T_MESA, 7713,
      V(0.28f, 0.40f, 0.72f), V(0.98f, 0.72f, 0.48f), V(0.92f, 0.70f, 0.50f), 1000, 4800, V(-0.65f, 0.32f, 0.25f), V(1.0f, 0.74f, 0.48f), 0.36f, 0,
      V(-3.5f, 0, 2.0f), 3200, 12, 3, 0.45f, false, 0, 0, V(1, 1, 1), false, V(0, 0, 0), 125,
      V(0.15f, 0.75f, 0.75f), V(0.95f, 0.95f, 0.9f), V(0.1f, 0.6f, 0.9f), V(1.0f, 0.85f, 0.2f) },
    { "GULL ISLANDS", "LAND ON A SMALL ISLAND. MISS AND YOU SWIM.", T_ISLES, 5150,
      V(0.18f, 0.48f, 0.90f), V(0.76f, 0.88f, 0.96f), V(0.72f, 0.85f, 0.93f), 1100, 5200, V(0.3f, 0.65f, -0.5f), V(1.0f, 0.97f, 0.9f), 0.46f, 0,
      V(0.0f, 0, -4.5f), 3400, 12, 4, 0.55f, true, 1650, 0.55f, V(1, 1, 1), true, V(0.12f, 0.42f, 0.62f), 130,
      V(0.95f, 0.85f, 0.1f), V(0.15f, 0.15f, 0.2f), V(0.95f, 0.2f, 0.5f), V(0.2f, 0.9f, 0.8f) },
    { "WHITE PEAKS", "A HIGH VALLEY. THICK CLOUD AND STRONG WIND.", T_PEAKS, 3307,
      V(0.42f, 0.54f, 0.72f), V(0.82f, 0.86f, 0.92f), V(0.80f, 0.84f, 0.90f), 800, 4200, V(0.25f, 0.7f, 0.5f), V(0.92f, 0.94f, 1.0f), 0.5f, 0,
      V(4.5f, 0, -3.0f), 3200, 14, 4, 0.72f, true, 1450, 0.62f, V(0.96f, 0.97f, 1.0f), false, V(0, 0, 0), 130,
      V(0.85f, 0.1f, 0.15f), V(0.1f, 0.1f, 0.12f), V(0.2f, 0.25f, 0.3f), V(1.0f, 0.55f, 0.1f) },
    { "NEON DUSK", "THE CITY AT SUNDOWN. TIGHT RINGS, ROOFTOPS.", T_CITY, 9091,
      V(0.07f, 0.06f, 0.22f), V(0.92f, 0.38f, 0.36f), V(0.40f, 0.22f, 0.32f), 900, 4600, V(-0.75f, 0.1f, 0.3f), V(1.0f, 0.5f, 0.35f), 0.3f, 0.85f,
      V(3.0f, 0, 3.5f), 3000, 14, 4, 0.85f, true, 2000, 0.28f, V(1.0f, 0.7f, 0.75f), true, V(0.12f, 0.12f, 0.22f), 120,
      V(0.6f, 0.2f, 0.95f), V(0.1f, 1.0f, 0.6f), V(0.1f, 1.0f, 0.75f), V(0.95f, 0.2f, 0.85f) },
};
static const int NLEVELS = sizeof g_levels / sizeof g_levels[0];

struct Building { float x0, z0, x1, z1, top; };

struct World {
    const Level* L; float targetY; std::vector<Building> blds;
    // the bare terrain function, before the target is flattened in
    float raw(float x, float z) const {
        u32 s = L->seed;
        switch (L->theme) {
        case T_FARM: {
            float h = 25 + 70 * fbm(x / 1400, z / 1400, s, 4) + 10 * fbm(x / 260, z / 260, s + 9, 3);
            float rz = 520 * sinf(x / 1300) + 950 + 120 * sinf(x / 410); float d = fabsf(z - rz);
            if (d < 140) h = lerpf(-8, h, smooth(28, 140, d));
            return h; }
        case T_MESA: {
            float n = fbm(x / 1100, z / 1100, s, 4); float h = 30 + 25 * fbm(x / 420, z / 420, s + 3, 3);
            h += smooth(0.54f, 0.57f, n) * 210 + smooth(0.66f, 0.685f, n) * 130;
            float rr = 1 - fabsf(2 * fbm(x / 900 + 40, z / 900, s + 7, 3) - 1); h -= smooth(0.86f, 0.95f, rr) * 55;
            return h; }
        case T_ISLES: {
            float n = fbm(x / 1500, z / 1500, s, 5); float h = (n - 0.53f) * 1100 + 14 * fbm(x / 200, z / 200, s + 5, 2);
            float d = sqrtf(x * x + z * z); h = tmax(h, lerpf(18, -40, smooth(260, 640, d)) + 6 * fbm(x / 90, z / 90, s + 2, 2));
            return tmax(h, -45.0f); }
        case T_PEAKS: {
            float rg = 0, a = 1, f = 1.0f / 1500, tot = 0; for (int i = 0; i < 5; i++) { float nn = vnoise(x * f, z * f, s + i * 31); float r1 = 1 - fabsf(2 * nn - 1); rg += r1 * r1 * a; tot += a; a *= 0.5f; f *= 2.1f; }
            rg /= tot; float h = 650 + 1700 * rg * rg + 80 * fbm(x / 300, z / 300, s + 11, 2);
            return h; }
        default: {
            float h = 6 + 8 * fbm(x / 2200, z / 2200, s, 3);
            float rx = 700 * sinf(z / 2100) + 1350; float d = fabsf(x - rx); if (d < 90) h = lerpf(-8, h, smooth(40, 90, d));
            return h; }
        }
    }
    float flatR0() const { return L->theme == T_PEAKS ? 320.0f : L->theme == T_CITY ? 360.0f : 220.0f; }
    float flatR1() const { return L->theme == T_PEAKS ? 1000.0f : L->theme == T_MESA ? 700.0f : L->theme == T_ISLES ? 260.0f : 600.0f; }
    float terrain(float x, float z) const {
        float d = sqrtf(x * x + z * z); float h = raw(x, z); if (d < flatR1()) h = lerpf(targetY, h, smooth(flatR0(), flatR1(), d)); return h;
    }
    // what you land on: terrain, roofs, or the sea
    float ground(float x, float z, bool* water = 0, bool* roof = 0) const {
        float h = terrain(x, z); if (water) *water = false; if (roof) *roof = false;
        if (L->water && h < 0) { h = 0; if (water) *water = true; }
        for (const Building& b : blds) if (x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1 && b.top > h) { h = b.top; if (roof) *roof = true; }
        return h;
    }
    vec3 normalAt(float x, float z) const { float e = 4; return norm(V(terrain(x - e, z) - terrain(x + e, z), 2 * e, terrain(x, z - e) - terrain(x, z + e))); }

    void init(const Level* lv) { L = lv; blds.clear(); targetY = 0; targetY = raw(0, 0); if (L->theme == T_ISLES) targetY = tmax(targetY, 12.0f); if (L->theme == T_PEAKS) targetY = 820; }

    // ground colour and pattern
    void groundLook(float x, float z, float h, float ny, vec3& c, int& m) const {
        u32 s = L->seed; float d = sqrtf(x * x + z * z);
        switch (L->theme) {
        case T_FARM: {
            if (h < 1.5f) { c = V(0.55f, 0.5f, 0.35f); m = M_SAND; return; }
            if (d < 170) { c = V(0.42f, 0.62f, 0.26f); m = M_GRASS; return; }
            float wx = x + 60 * vnoise(x / 300, z / 300, s + 1), wz = z + 60 * vnoise(x / 300 + 9, z / 300, s + 2);
            int px = (int)floorf(wx / 230), pz = (int)floorf(wz / 190); float hh = hashf(px, pz, s + 77);
            static const vec3 P[6] = { { 0.33f, 0.55f, 0.20f }, { 0.80f, 0.70f, 0.32f }, { 0.48f, 0.34f, 0.22f }, { 0.52f, 0.66f, 0.26f }, { 0.20f, 0.36f, 0.16f }, { 0.70f, 0.62f, 0.25f } };
            int k = (int)(hh * 6) % 6; c = P[k]; m = k == 0 || k == 4 ? (k == 4 ? M_LEAVES : M_GRASS) : (hashf(px, pz, s + 5) < 0.5f ? M_ROWSU : M_ROWSV);
            if (ny < 0.9f) { c = c * 0.85f; m = M_GRASS; }
            return; }
        case T_MESA: {
            if (ny < 0.72f) { c = V(0.66f, 0.32f, 0.2f); m = M_ROCK; return; }
            if (h > 150) { c = V(0.72f, 0.44f, 0.27f); m = M_ROCK; return; }
            if (d < 160) { c = V(0.86f, 0.66f, 0.42f); m = M_SAND; return; }
            float n = vnoise(x / 120, z / 120, s + 3); c = mix(V(0.86f, 0.58f, 0.34f), V(0.74f, 0.46f, 0.28f), n); m = M_SAND; if (h < 5) c = c * 0.85f;
            return; }
        case T_ISLES: {
            if (h < 3.5f) { c = V(0.92f, 0.84f, 0.6f); m = M_SAND; return; }
            if (ny < 0.75f || h > 140) { c = V(0.52f, 0.5f, 0.44f); m = M_ROCK; return; }
            c = mix(V(0.28f, 0.6f, 0.25f), V(0.2f, 0.45f, 0.2f), vnoise(x / 80, z / 80, s + 4)); m = M_GRASS;
            return; }
        case T_PEAKS: {
            float snowLine = 1450 + 120 * vnoise(x / 200, z / 200, s + 6);
            if (h > snowLine && ny > 0.6f) { c = V(0.93f, 0.95f, 1.0f); m = M_SNOW; return; }
            if (ny < 0.72f) { c = V(0.44f, 0.44f, 0.5f); m = M_ROCK; return; }
            if (h > snowLine - 150) { c = V(0.6f, 0.6f, 0.58f); m = M_ROCK; return; }
            c = mix(V(0.36f, 0.52f, 0.26f), V(0.5f, 0.55f, 0.34f), vnoise(x / 100, z / 100, s + 8)); m = M_GRASS;
            return; }
        default: {
            if (h < 1.5f) { c = V(0.3f, 0.3f, 0.3f); m = M_ROCK; return; }
            if (d < 330) { c = V(0.3f, 0.5f, 0.25f); m = M_GRASS; return; }
            c = V(0.4f, 0.4f, 0.42f); m = M_FLAT; return; }
        }
    }

    // ------------------------------------------------------------------ static mesh
    void emitTerrain(Mesh& M, float x0, float z0, float x1, float z1, float cell, float holeR) {
        int nx = (int)((x1 - x0) / cell), nz = (int)((z1 - z0) / cell);
        std::vector<float> hs((nx + 1) * (nz + 1)); std::vector<vec3> ns((nx + 1) * (nz + 1));
        for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) { float x = x0 + i * cell, z = z0 + j * cell; hs[j * (nx + 1) + i] = terrain(x, z); }
        for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) {
            int i0 = tmax(i - 1, 0), i1 = tmin(i + 1, nx), j0 = tmax(j - 1, 0), j1 = tmin(j + 1, nz);
            float dx = (hs[j * (nx + 1) + i1] - hs[j * (nx + 1) + i0]) / ((i1 - i0) * cell), dz = (hs[j1 * (nx + 1) + i] - hs[j0 * (nx + 1) + i]) / ((j1 - j0) * cell);
            ns[j * (nx + 1) + i] = norm(V(-dx, 1, -dz));
        }
        float uvk = 0.5f;
        for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
            float x = x0 + i * cell, z = z0 + j * cell; float cx = x + cell * 0.5f, cz = z + cell * 0.5f;
            if (holeR > 0 && fabsf(cx) < holeR && fabsf(cz) < holeR) continue;
            int k00 = j * (nx + 1) + i, k10 = k00 + 1, k01 = k00 + nx + 1, k11 = k01 + 1;
            float hmax = tmax(tmax(hs[k00], hs[k10]), tmax(hs[k01], hs[k11])); if (L->water && hmax < -1) continue;
            float hc = (hs[k00] + hs[k10] + hs[k01] + hs[k11]) * 0.25f; vec3 nc = norm(ns[k00] + ns[k10] + ns[k01] + ns[k11]);
            vec3 col; int mat; groundLook(cx, cz, hc, nc.y, col, mat);
            vec3 p00 = V(x, hs[k00], z), p10 = V(x + cell, hs[k10], z), p01 = V(x, hs[k01], z + cell), p11 = V(x + cell, hs[k11], z + cell);
            float u0 = x * uvk, v0 = z * uvk, u1 = (x + cell) * uvk, v1 = (z + cell) * uvk;
            M.vert(p00, u0, v0, col, mat, ns[k00]); M.vert(p10, u1, v0, col, mat, ns[k10]); M.vert(p11, u1, v1, col, mat, ns[k11]);
            M.vert(p00, u0, v0, col, mat, ns[k00]); M.vert(p11, u1, v1, col, mat, ns[k11]); M.vert(p01, u0, v1, col, mat, ns[k01]);
        }
    }
    void tree(Mesh& M, float x, float z, int kind, float sz, u32 h) {
        float y = terrain(x, z); float rot = (h & 255) / 40.0f;
        if (kind == 0) {   // broadleaf: trunk and two stacked lumps
            M.aabb(V(x - 0.5f * sz, y, z - 0.5f * sz), V(x + 0.5f * sz, y + 3 * sz, z + 0.5f * sz), V(0.35f, 0.25f, 0.15f), M_FLAT);
            vec3 g = mix(V(0.18f, 0.38f, 0.14f), V(0.3f, 0.5f, 0.18f), (h >> 8 & 255) / 255.0f);
            M.cone(V(x, y + 2 * sz, z), 4 * sz, 7 * sz, 5, g, M_LEAVES, rot);
            M.cone(V(x, y + 9 * sz, z), 3 * sz, -4 * sz, 5, g * 0.8f, M_LEAVES, rot);
        } else if (kind == 1) {   // pine
            M.aabb(V(x - 0.4f * sz, y, z - 0.4f * sz), V(x + 0.4f * sz, y + 2 * sz, z + 0.4f * sz), V(0.3f, 0.2f, 0.12f), M_FLAT);
            vec3 g = mix(V(0.1f, 0.25f, 0.14f), V(0.16f, 0.32f, 0.18f), (h >> 8 & 255) / 255.0f);
            M.cone(V(x, y + 1.5f * sz, z), 3.6f * sz, 6 * sz, 6, g, M_LEAVES, rot); M.cone(V(x, y + 5 * sz, z), 2.6f * sz, 5 * sz, 6, g * 1.1f, M_LEAVES, rot + 0.5f);
            if (y > 1300) M.cone(V(x, y + 8.2f * sz, z), 1.4f * sz, 2.5f * sz, 6, V(0.92f, 0.94f, 1.0f), M_SNOW, rot);
        } else if (kind == 2) {   // palm: leaning trunk, a crown of fronds
            vec3 b = V(x, y, z), tp = b + V(cosf(rot) * 2 * sz, 9 * sz, sinf(rot) * 2 * sz); M.stick(b, tp, 0.35f * sz, V(0.55f, 0.42f, 0.28f), M_FLAT);
            for (int k = 0; k < 6; k++) { float a = k * PI / 3 + rot; vec3 d = V(cosf(a), 0, sinf(a)); vec3 s = V(-d.z, 0, d.x);
                vec3 tip = tp + d * (4.5f * sz) - V(0, 2.2f * sz, 0); M.triN(tp + s * (0.6f * sz), tp - s * (0.6f * sz), tip, V(0.2f, 0.55f, 0.2f), M_LEAVES); }
        } else {   // cactus
            vec3 g = V(0.3f, 0.5f, 0.25f); M.aabb(V(x - 0.5f * sz, y, z - 0.5f * sz), V(x + 0.5f * sz, y + 5 * sz, z + 0.5f * sz), g, M_ROWSU, 2);
            M.aabb(V(x + 0.5f * sz, y + 2 * sz, z - 0.3f * sz), V(x + 1.8f * sz, y + 2.6f * sz, z + 0.3f * sz), g, M_FLAT);
            M.aabb(V(x + 1.3f * sz, y + 2 * sz, z - 0.3f * sz), V(x + 1.8f * sz, y + 4 * sz, z + 0.3f * sz), g, M_FLAT);
        }
    }
    void house(Mesh& M, float x, float z, float w, float d, float h, vec3 wall, vec3 roof, float rot = 0) {
        float y = terrain(x, z) - 1; vec3 ax = V(cosf(rot), 0, sinf(rot)) * (w * 0.5f), az = V(-sinf(rot), 0, cosf(rot)) * (d * 0.5f);
        M.box(V(x, y + h * 0.5f, z), ax, V(0, h * 0.5f, 0), az, wall, M_FLAT);
        vec3 c = V(x, y + h, z); vec3 r0 = c - ax - az, r1 = c + ax - az, r2 = c + ax + az, r3 = c - ax + az, ridge0 = c - ax + V(0, h * 0.5f, 0), ridge1 = c + ax + V(0, h * 0.5f, 0);
        M.quad(r0, r1, ridge1, ridge0, roof, M_ROOF, 0, 0, w / 2, d / 2); M.quad(r2, r3, ridge0, ridge1, roof, M_ROOF, 0, 0, w / 2, d / 2);
        M.triN(r0, ridge0, r3, wall, M_FLAT); M.triN(r1, r2, ridge1, wall, M_FLAT);
        blds.push_back({ x - tmax(fabsf(ax.x) + fabsf(az.x), 1.0f), z - tmax(fabsf(ax.z) + fabsf(az.z), 1.0f), x + tmax(fabsf(ax.x) + fabsf(az.x), 1.0f), z + tmax(fabsf(ax.z) + fabsf(az.z), 1.0f), y + h });
    }
    void tower(Mesh& M, float x0, float z0, float x1, float z1, float h, vec3 col) {
        float y = tmin(tmin(terrain(x0, z0), terrain(x1, z1)), tmin(terrain(x0, z1), terrain(x1, z0))) - 2;
        M.aabb(V(x0, y, z0), V(x1, y + h, z1), col, M_WINDOWS, 1.0f / 3.5f);
        M.aabb(V(x0 + 2, y + h, z0 + 2), V(x1 - 2, y + h + 2.5f, z1 - 2), col * 0.7f, M_FLAT);
        if (h > 60) { float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f; M.stick(V(cx, y + h, cz), V(cx, y + h + 18, cz), 0.4f, V(0.6f, 0.6f, 0.6f), M_FLAT); M.aabb(V(cx - 0.9f, y + h + 18, cz - 0.9f), V(cx + 0.9f, y + h + 19.8f, cz + 0.9f), V(1, 0.15f, 0.1f), M_FLAT | M_UNLIT); }
        blds.push_back({ x0, z0, x1, z1, y + h + 2.5f });
    }
    void strip(Mesh& M, vec3 a, vec3 b, float w, vec3 col, int mat, float lift) {   // a road/runway following the ground
        vec3 d = b - a; float l = len2d(d); vec3 dir = norm(flat(d)); vec3 s = V(-dir.z, 0, dir.x) * (w * 0.5f); int n = tmax(1, (int)(l / 24));
        for (int i = 0; i < n; i++) { vec3 p0 = a + d * (i / (float)n), p1 = a + d * ((i + 1) / (float)n); vec3 pm = (p0 + p1) * 0.5f; if (L->theme == T_CITY && pm.x * pm.x + pm.z * pm.z < 345 * 345) continue;
            vec3 q[4] = { p0 - s, p0 + s, p1 + s, p1 - s }; for (int k = 0; k < 4; k++) q[k].y = terrain(q[k].x, q[k].z) + lift;
            float u0 = i * l / n, u1 = (i + 1) * l / n; M.quad(q[0], q[3], q[2], q[1], col, mat, u0, 0, u1, 1); }
    }

    void build(std::vector<Vtx>& out) {
        out.clear(); blds.clear(); Mesh M = { &out }; u32 s = L->seed;
        // terrain: fine near the target, coarse out to the fog
        emitTerrain(M, -2560, -2560, 2560, 2560, 32, 0);
        emitTerrain(M, -8192, -8192, 8192, 8192, 128, 2560);
        if (L->water) {   // the sea / river surface: big cells, moving glints
            float c = 512; vec3 wc = L->waterCol;
            for (int j = 0; j < 32; j++) for (int i = 0; i < 32; i++) { float x = -8192 + i * c, z = -8192 + j * c;
                M.quad(V(x, 0, z), V(x + c, 0, z), V(x + c, 0, z + c), V(x, 0, z + c), wc, M_WATER, x / 8, z / 8, (x + c) / 8, (z + c) / 8); }
        }
        // the landing target, a gravel ring round it and a windsock pole
        float ty = targetY; M.disc(V(0, ty + 0.12f, 0), 34, 28, V(0.62f, 0.58f, 0.5f), M_TARGET, 25);
        // scenery per theme
        u32 hs = s * 31 + 7;
        if (L->theme == T_FARM) {
            strip(M, V(-160, 0, -700), V(-160, 0, 300), 30, V(0.3f, 0.3f, 0.32f), M_ROAD, 0.4f);            // the airstrip
            house(M, -215, -120, 40, 26, 12, V(0.75f, 0.74f, 0.7f), V(0.55f, 0.2f, 0.18f));                  // hangar
            house(M, -215, -170, 14, 10, 6, V(0.9f, 0.88f, 0.8f), V(0.3f, 0.35f, 0.5f));
            strip(M, V(-2500, 0, 400), V(2500, 0, -300), 9, V(0.35f, 0.33f, 0.3f), M_ROAD, 0.4f);
            for (int k = 0; k < 40; k++) { float x = (hashf(k, 1, s) - 0.5f) * 4400, z = (hashf(k, 2, s) - 0.5f) * 4400; if (x * x + z * z < 500 * 500 || terrain(x, z) < 3) continue;
                float rot = hashf(k, 3, s) * PI; house(M, x, z, 14, 9, 6, V(0.92f, 0.88f, 0.78f), V(0.6f, 0.22f, 0.15f), rot); house(M, x + 24, z + 6, 22, 14, 10, V(0.6f, 0.15f, 0.12f), V(0.35f, 0.35f, 0.38f), rot); }
            for (float z = -2400; z < 2400; z += 20) for (float x = -2400; x < 2400; x += 20) {   // hedgerows along field edges, and woods
                u32 h = hash2((int)x, (int)z, hs); float wx = x + 60 * vnoise(x / 300, z / 300, s + 1), wz = z + 60 * vnoise(x / 300 + 9, z / 300, s + 2);
                float ex = fabsf(fmodf(wx + 23000, 230) - 115), ez = fabsf(fmodf(wz + 19000, 190) - 95); bool edge = ex > 107 || ez > 88;
                int px = (int)floorf(wx / 230), pz = (int)floorf(wz / 190); bool wood = (int)(hashf(px, pz, s + 77) * 6) % 6 == 4;
                if (x * x + z * z < 260 * 260 || terrain(x, z) < 2) continue; if (fabsf(x + 160) < 40 && z > -720 && z < 320) continue;
                if ((edge && (h & 7) < 2) || (wood && (h & 7) < 3)) tree(M, x + (h % 9), z + (h / 9 % 9), 0, 0.9f + (h >> 20 & 7) * 0.1f, h);
            }
        } else if (L->theme == T_MESA) {
            house(M, 120, -60, 30, 22, 9, V(0.82f, 0.78f, 0.7f), V(0.5f, 0.5f, 0.52f), 0.3f);
            strip(M, V(-3000, 0, -200), V(3000, 0, 150), 10, V(0.3f, 0.28f, 0.27f), M_ROAD, 0.4f);
            for (int k = 0; k < 900; k++) { float x = (hashf(k, 1, s) - 0.5f) * 5000, z = (hashf(k, 2, s) - 0.5f) * 5000; if (x * x + z * z < 120 * 120) continue; float h = terrain(x, z);
                if (h > 120 || normalAt(x, z).y < 0.9f) continue; u32 hh = hash2(k, 7, s); if (hh & 1) tree(M, x, z, 3, 0.8f + (hh >> 8 & 3) * 0.2f, hh);
                else { float r = 1.5f + (hh >> 10 & 7); M.box(V(x, h, z), V(r, 0, 0), V(0, r * 0.6f, 0), V(0, 0, r * 0.8f), V(0.6f, 0.36f, 0.24f), M_ROCK); } }
        } else if (L->theme == T_ISLES) {
            house(M, 70, 40, 12, 9, 5, V(0.95f, 0.95f, 0.92f), V(0.2f, 0.45f, 0.75f), 0.6f);
            { float lx = -150, lz = 120, ly = terrain(lx, lz); M.cyl(V(lx, ly, lz), 4, 26, 8, V(0.95f, 0.95f, 0.95f), M_STRIPES); M.cyl(V(lx, ly + 26, lz), 2.6f, 4, 8, V(1, 0.9f, 0.5f), M_FLAT | M_UNLIT); M.cone(V(lx, ly + 30, lz), 3.4f, 4, 8, V(0.8f, 0.15f, 0.1f), M_FLAT);
              blds.push_back({ lx - 4, lz - 4, lx + 4, lz + 4, ly + 34 }); }
            for (float z = -3000; z < 3000; z += 16) for (float x = -3000; x < 3000; x += 16) {
                u32 h = hash2((int)x, (int)z, hs); float y = terrain(x, z); if (y < 2.5f || y > 90 || (h & 15) > 1 || x * x + z * z < 70 * 70) continue;
                if (normalAt(x, z).y < 0.8f) continue; tree(M, x + (h % 7), z + (h / 7 % 7), 2, 0.8f + (h >> 20 & 7) * 0.08f, h); }
            for (int k = 0; k < 25; k++) { float x = (hashf(k, 1, s) - 0.5f) * 6000, z = (hashf(k, 2, s) - 0.5f) * 6000; if (terrain(x, z) > -8) continue; float rot = hashf(k, 3, s) * 6.28f;   // boats
                vec3 d = V(cosf(rot), 0, sinf(rot)), sd = V(-d.z, 0, d.x); M.box(V(x, 0.8f, z), d * 7, V(0, 1.2f, 0), sd * 2.4f, V(0.95f, 0.95f, 0.95f), M_FLAT); M.box(V(x, 2.8f, z) - d * 1.5f, d * 2.5f, V(0, 1, 0), sd * 1.6f, V(0.2f, 0.4f, 0.7f), M_FLAT); }
        } else if (L->theme == T_PEAKS) {
            house(M, 90, -80, 26, 16, 9, V(0.45f, 0.3f, 0.2f), V(0.25f, 0.25f, 0.28f), 0.2f);
            house(M, 120, -40, 10, 8, 5, V(0.5f, 0.35f, 0.22f), V(0.25f, 0.25f, 0.28f), 0.5f);
            for (float z = -2600; z < 2600; z += 22) for (float x = -2600; x < 2600; x += 22) {
                u32 h = hash2((int)x, (int)z, hs); float y = terrain(x, z); if (y > 1380 || (h & 7) > 1 || x * x + z * z < 200 * 200) continue;
                if (vnoise(x / 260, z / 260, s + 21) < 0.42f || normalAt(x, z).y < 0.78f) continue; tree(M, x + (h % 11), z + (h / 11 % 11), 1, 0.9f + (h >> 20 & 7) * 0.12f, h); }
        } else {   // the city: a grid of blocks round the park, towers growing towards the river
            float B = 130, st = 22;
            for (int bz = -14; bz <= 14; bz++) for (int bx = -14; bx <= 14; bx++) {
                float x0 = bx * B + st * 0.5f, z0 = bz * B + st * 0.5f, x1 = x0 + B - st, z1 = z0 + B - st; float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;
                if (cx * cx + cz * cz < 420 * 420) continue; bool wet = false; for (int k = 0; k < 4; k++) if (terrain(k & 1 ? x0 : x1, k & 2 ? z0 : z1) < 1.5f) wet = true; if (wet) continue;
                int split = (int)(hashf(bx, bz, s) * 3) + 1;
                for (int a = 0; a < split; a++) for (int b = 0; b < split; b++) {
                    float w = (x1 - x0) / split, d = (z1 - z0) / split; float ax0 = x0 + a * w + 2, az0 = z0 + b * d + 2;
                    float dc = sqrtf(cx * cx + cz * cz); float hh = hashf(bx * 7 + a, bz * 7 + b, s + 3); float h = 12 + hh * hh * (dc < 900 ? 140 : 70) + (dc < 900 ? 30 : 0);
                    static const vec3 PAL[5] = { { 0.55f, 0.55f, 0.6f }, { 0.65f, 0.55f, 0.45f }, { 0.4f, 0.45f, 0.55f }, { 0.7f, 0.68f, 0.62f }, { 0.35f, 0.33f, 0.4f } };
                    tower(M, ax0, az0, ax0 + w - 4, az0 + d - 4, h, PAL[(int)(hh * 47) % 5]);
                }
            }
            for (int k = -14; k <= 15; k++) { float c = k * B; strip(M, V(c, 0, -1850), V(c, 0, 1950), st - 4, V(0.2f, 0.2f, 0.22f), M_ROAD, 0.6f); strip(M, V(-1850, 0, c), V(1950, 0, c), st - 4, V(0.2f, 0.2f, 0.22f), M_ROAD, 0.6f); }
            for (float z = -420; z < 420; z += 14) for (float x = -420; x < 420; x += 14) { u32 h = hash2((int)x, (int)z, hs); float d = sqrtf(x * x + z * z); if (d < 70 || d > 400 || (h & 7) > 1) continue; tree(M, x, z, 0, 0.8f, h); }
        }
        // the cloud deck: two screen-door layers
        if (L->clouds) {
            float c = 256; for (int layer = 0; layer < 2; layer++) { float y = L->cloudAlt + layer * 28; vec3 col = L->cloudCol * (layer ? 1.0f : 0.92f);
                for (int j = 0; j < 44; j++) for (int i = 0; i < 44; i++) { float x = -5632 + i * c, z = -5632 + j * c; float o = layer * 3.7f;
                    M.quad(V(x, y, z), V(x + c, y, z), V(x + c, y, z + c), V(x, y, z + c), col, M_CLOUD | M_UNLIT, x / 140 + o, z / 140 + o, (x + c) / 140 + o, (z + c) / 140 + o); } }
        }
        LOG("world %s: %d verts, %d buildings, target at %.1f m", L->name, (int)out.size(), (int)blds.size(), targetY);
    }
};
