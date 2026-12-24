// world.h - the cliffs: their skies, terrain, forest and the static world mesh.
// Every zone is one mountainside. From the edge the rock drops WALL meters straight down, then the slope runs out flatter and
// flatter until it glides 1.5 to 1 and meets the valley floor. How fast it flattens comes from the diver himself: a full track
// is flown once and the slope stays a little steeper than that, so somebody who tracks well can skim it all the way down.
// Two sets of coordinates: x, z in the world, with the landing target at the origin, and a, b on the mountain, a meters out from the edge and
// b meters to the right of the middle. q is a without the rim's bends, so q = 0 is the edge everywhere.
#pragma once
#include "mesh.h"
#include "body.h"

enum Theme { T_FARM, T_MESA, T_ISLES, T_PEAKS, T_CITY };

struct Level {
    const char* name; const char* blurb; int theme; u32 seed;
    vec3 skyTop, skyHor, fog; float fogStart, fogEnd; vec3 sun, sunCol; float amb, night;
    vec3 wind; int rings, gates; float diff;
    bool clouds; float cloudAlt, cloudCover; vec3 cloudCol; bool water; vec3 waterCol;
    float par; vec3 suitA, suitB, canA, canB;
    float height;                                        // from the edge to the valley, 0 for the usual 1850 m
};

static const Level g_levels[] = {
    { "PATCHWORK VALLEY", "PINES OVER THE FARMS. WIDE PATHS, LIGHT WIND.", T_FARM, 1201,
      V(0.22f, 0.42f, 0.85f), V(0.72f, 0.82f, 0.94f), V(0.70f, 0.78f, 0.88f), 1400, 5600, V(0.45f, 0.8f, 0.35f), V(1.0f, 0.95f, 0.84f), 0.42f, 0,
      V(1.0f, 0, 0.6f), 8, 3, 0.1f, true, 2350, 0.32f, V(1, 1, 1), true, V(0.25f, 0.45f, 0.55f), 100,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(1.0f, 0.3f, 0.1f), V(1.0f, 0.95f, 0.85f) },
    { "RED WALL", "AN AUTUMN FOREST UNDER RED ROCK. GOLDEN HOUR.", T_MESA, 7713,
      V(0.28f, 0.40f, 0.72f), V(0.98f, 0.72f, 0.48f), V(0.92f, 0.70f, 0.50f), 1000, 4800, V(-0.65f, 0.32f, 0.25f), V(1.0f, 0.74f, 0.48f), 0.36f, 0,
      V(-1.8f, 0, 1.0f), 9, 3, 0.3f, false, 0, 0, V(1, 1, 1), false, V(0, 0, 0), 100,
      V(0.15f, 0.75f, 0.75f), V(0.95f, 0.95f, 0.9f), V(0.1f, 0.6f, 0.9f), V(1.0f, 0.85f, 0.2f) },
    { "GULL FJORD", "LAND ON THE SHORE. TOO FAR AND YOU SWIM.", T_ISLES, 5150,
      V(0.18f, 0.48f, 0.90f), V(0.76f, 0.88f, 0.96f), V(0.72f, 0.85f, 0.93f), 1100, 5200, V(0.3f, 0.65f, -0.5f), V(1.0f, 0.97f, 0.9f), 0.46f, 0,
      V(0.0f, 0, -2.0f), 10, 3, 0.5f, true, 2250, 0.5f, V(1, 1, 1), true, V(0.12f, 0.42f, 0.62f), 100,
      V(0.95f, 0.85f, 0.1f), V(0.15f, 0.15f, 0.2f), V(0.95f, 0.2f, 0.5f), V(0.2f, 0.9f, 0.8f) },
    { "WHITE WALL", "SNOW ON THE PINES. NARROW PATHS, STRONG WIND.", T_PEAKS, 3307,
      V(0.42f, 0.54f, 0.72f), V(0.82f, 0.86f, 0.92f), V(0.80f, 0.84f, 0.90f), 800, 4200, V(0.25f, 0.7f, 0.5f), V(0.92f, 0.94f, 1.0f), 0.5f, 0,
      V(2.2f, 0, -1.4f), 11, 4, 0.7f, true, 2300, 0.6f, V(0.96f, 0.97f, 1.0f), false, V(0, 0, 0), 100,
      V(0.85f, 0.1f, 0.15f), V(0.1f, 0.1f, 0.12f), V(0.2f, 0.25f, 0.3f), V(1.0f, 0.55f, 0.1f) },
    { "NEON DUSK", "LANTERNS IN THE TREES, THE CITY BELOW.", T_CITY, 9091,
      V(0.07f, 0.06f, 0.22f), V(0.92f, 0.38f, 0.36f), V(0.40f, 0.22f, 0.32f), 900, 4600, V(-0.75f, 0.1f, 0.3f), V(1.0f, 0.5f, 0.35f), 0.38f, 0.85f,
      V(-1.4f, 0, 1.4f), 12, 4, 0.9f, true, 2350, 0.28f, V(1.0f, 0.7f, 0.75f), false, V(0.12f, 0.12f, 0.22f), 100,
      V(0.6f, 0.2f, 0.95f), V(0.1f, 1.0f, 0.6f), V(0.1f, 1.0f, 0.75f), V(0.95f, 0.2f, 0.85f) },
    { "BASE CLIFF", "NO RINGS. SNOW, THEN AUTUMN, THEN GREEN.", T_FARM, 6047,
      V(0.16f, 0.36f, 0.82f), V(0.74f, 0.83f, 0.94f), V(0.70f, 0.79f, 0.90f), 1900, 9200, V(0.4f, 0.75f, 0.4f), V(1.0f, 0.95f, 0.86f), 0.43f, 0,
      V(0.8f, 0, 0.6f), 0, 0, 0.3f, true, 6900, 0.3f, V(1, 1, 1), true, V(0.25f, 0.45f, 0.55f), 170,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(0.95f, 0.9f, 0.8f), V(0.9f, 0.25f, 0.1f), 6000 },
};
static const int NLEVELS = sizeof g_levels / sizeof g_levels[0];

// how far down things are, in meters below the edge
static const float WALL = 200, WALL_OUT = 2;        // the sheer part, and how far it leans out over that height
static float cliffHeight(const Level& l) { return l.height > 0 ? l.height : 1850.0f; }
static const float FLOOR = 12, TARGET_OUT = 170;    // the valley floor's height, and how far the target is from the foot of the slope
static const int PATHS = 5, LINES = 3;              // paths through the trees. The first three have rings

struct Building { float x0, z0, x1, z1, top; };
struct Tree { float x, y, z, h, r; };

// what a full track from a standing start glides at, by how far he has fallen, every 5 m
struct TrackGlide {
    float g[400];
    TrackGlide() {
        Phys P; Body b; Fly f; memset(&f, 0, sizeof f); f.track = true; b.reset(V(0, 0, 0), V(0, 0, -3), 0); int i = 0;
        while (i < 400) { b.step(P, f, V(0, 0, 0), 1 / 60.0f); while (i < 400 && -b.pos.y > i * 5) g[i++] = len2d(b.vel) / tmax(-b.vel.y, 1.0f); }
    }
    float at(float drop) const { return g[(int)clampf(drop / 5, 0, 399)]; }
};
static float trackGlide(float drop) { static const TrackGlide T; return T.at(drop); }

struct World {
    const Level* L; float targetY, topY; std::vector<Building> blds;
    float D_FOOT, D_FLAT, D_LOW;                             // meters below the edge: the valley starts, the slope is 1.5 to 1 from here, the paths stay inside a good track down to here
    float times; bool tall;                                  // how many times the usual height this one is
    vec3 out, side; float faceYaw, aFoot, aLow, edgeA;      // which way the wall faces, how far out the slope ends and the paths end. edgeA: the target's a
    std::vector<float> dropAt;                               // meters below the edge, every meter out
    std::vector<Tree> trees; std::vector<std::vector<int>> cells; int CX; static const int CZ = 160;
    static constexpr float CELL = 16;

    // ------------------------------------------------------------------ shape
    void toAB(float x, float z, float& a, float& b) const { a = x * out.x + z * out.z + edgeA; b = x * side.x + z * side.z; }
    vec3 at(float a, float b) const { vec3 p = out * (a - edgeA) + side * b; p.y = heightAB(a, b); return p; }
    float rim(float b) const { u32 s = L->seed; float k = smooth(16, 130, fabsf(b)); return k * (70 * (fbm(b / 260, 3.5f, s + 41, 3) - 0.5f) + 9 * (vnoise(b / 17, 8.5f, s + 42) - 0.5f)); }
    float glideAt(float d) const { float g = trackGlide(d) * lerpf(0.76f, 0.79f, L->diff); return lerpf(tmax(g, 0.12f), 1.5f, smooth(D_LOW + 40, D_FLAT, d)); }
    float drop(float q) const { if (q <= 0) return 0; if (q < WALL_OUT) return WALL * q / WALL_OUT; int i = (int)q; if (i + 1 >= (int)dropAt.size()) return D_FOOT; return lerpf(dropAt[i], dropAt[i + 1], q - i); }
    float outAt(float d) const { int lo = 0, hi = (int)dropAt.size() - 1; while (hi - lo > 1) { int m = (lo + hi) / 2; if (dropAt[m] < d) lo = m; else hi = m; } return lo + clampf((d - dropAt[lo]) / tmax(dropAt[hi] - dropAt[lo], 1e-3f), 0, 1); }
    // the paths: they start together under the wall and fan out. 0 winds down the middle, 1 left, 2 right, 3 cuts across from 1 to 0, 4 leaves 2
    float pathB(int k, float a) const {
        u32 s = L->seed; float u = clampf(a / aLow, 0, 1.3f), c = tmin(u, 1.0f), still = smooth(0, 0.25f, u) * (1 - smooth(0.85f, 1.1f, u)), w = lerpf(3, 9, L->diff) * (tall ? 2.2f : 1.0f), fan = tall ? 1.9f : 1.0f;
        if (k == 0) return still * 1.6f * w * sinf(u * 8.2f * times + hashf(1, 0, s) * 6.28f);
        if (k == 1 || k == 2) return (k == 1 ? -1.0f : 1.0f) * fan * lerpf(140, 200, hashf(2, k, s)) * sinf(c * PI / 2) + still * w * sinf(u * 8.6f * times + hashf(1, k, s) * 6.28f);
        if (k == 3) return lerpf(pathB(1, a), pathB(0, a), smooth(0.32f, 0.8f, u));
        return pathB(2, a) + 130 * smooth(0.35f, 1.05f, u);
    }
    // which season it is there: the tall cliff starts in the snow, comes down through autumn and ends in its own theme
    int themeAt(float a, float b, float h) const { if (!tall) return L->theme; float d = topY - h + 320 * (fbm(a / 210, b / 210, L->seed + 61, 2) - 0.5f); return d < 1750 ? T_PEAKS : d < 3600 ? T_MESA : L->theme; }
    bool pathOn(int k, float a) const { float u = a / aLow; return k < LINES ? a > 45 : k == 3 ? u > 0.32f && u < 0.8f : u > 0.35f; }
    float pathHalf(int k) const { return (k < LINES ? 1.0f : 0.8f) * lerpf(19, 13, L->diff); }
    // how far outside the nearest path, 0 or less on one
    float offPath(float a, float b) const { float best = 1e9f; for (int k = 0; k < PATHS; k++) if (pathOn(k, a)) best = tmin(best, fabsf(b - pathB(k, a)) * 0.95f - pathHalf(k)); return best; }
    float heightAB(float a, float b) const {
        float q = a - rim(b); u32 s = L->seed;
        if (q <= 0) { float r = -q; return topY + r * 0.04f + 150 * smooth(30, 900, r) * fbm(a / 330, b / 330, s + 3, 4); }
        if (q < WALL_OUT) return topY - drop(q);
        float x = q - aFoot;
        if (x < 0) {
            float far1 = fabsf(b) > 700 ? 0 : 1 - smooth(-6, 14, offPath(a, b)); float amp = smooth(6, 160, q) * smooth(0, 160, -x);
            float n = 46 * (fbm(a / 150, b / 110, s + 11, 3) - 0.5f) * (1 - 0.85f * far1) - 7 * far1;      // the paths are cut into the slope
            return topY - drop(q) + n * amp;
        }
        float dt = sqrtf((a - edgeA) * (a - edgeA) + b * b), h = FLOOR + 14 * (fbm(a / 330, b / 330, s + 5, 3) - 0.35f) * smooth(110, 500, dt) * smooth(0, 120, x);
        if (L->theme == T_ISLES) h = lerpf(h, -40, smooth(TARGET_OUT + 90, TARGET_OUT + 230, x + 50 * (vnoise(b / 170, 1.5f, s + 6) - 0.5f) * smooth(60, 200, fabsf(b))));
        if (L->theme == T_FARM) { float d = fabsf(x - 760 - 90 * sinf(b / 420)); if (d < 130) h = lerpf(-8, h, smooth(30, 130, d)); }
        float m = smooth(1700, 4300, x); if (m > 0) { float r = 1 - fabsf(2 * fbm(a / 1500, b / 1500, s + 7, 4) - 1); h += m * (150 + 1500 * r * r); }      // the other side of the valley
        return h;
    }
    float terrain(float x, float z) const { float a, b; toAB(x, z, a, b); return heightAB(a, b); }
    // what you land on: terrain, roofs, or the sea
    float ground(float x, float z, bool* water = 0, bool* roof = 0) const {
        float h = terrain(x, z); if (water) *water = false; if (roof) *roof = false;
        if (L->water && h < 0) { h = 0; if (water) *water = true; }
        for (const Building& b : blds) if (x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1 && b.top > h) { h = b.top; if (roof) *roof = true; }
        return h;
    }
    bool hitTree(vec3 p, float pad) const {
        float a, b; toAB(p.x, p.z, a, b); int i = (int)floorf((a + 200) / CELL), j = (int)floorf(b / CELL) + CZ / 2;
        for (int jj = tmax(j - 1, 0); jj <= tmin(j + 1, CZ - 1); jj++) for (int ii = tmax(i - 1, 0); ii <= tmin(i + 1, CX - 1); ii++) for (int t : cells[jj * CX + ii]) {
            const Tree& tr = trees[t]; float k = (p.y - tr.y) / tr.h; if (k < 0 || k > 1) continue; float dx = p.x - tr.x, dz = p.z - tr.z, r = tr.r * (1 - k) + pad; if (dx * dx + dz * dz < r * r) return true; }
        return false;
    }

    void init(const Level* lv) {
        L = lv; blds.clear(); D_FOOT = cliffHeight(*L); D_FLAT = D_FOOT - 200; D_LOW = D_FOOT - 500; times = D_FOOT / 1850; tall = times > 1.01f; targetY = FLOOR; topY = FLOOR + D_FOOT;
        faceYaw = yawOf(flat(L->sun)) + (hashf(1, 2, L->seed) < 0.5f ? 0.6f : -0.6f); out = dirFrom(faceYaw, 0); side = V(-out.z, 0, out.x);      // the wall is in the sun
        dropAt.clear(); float d = 0; for (int q = 0; d < D_FOOT; q++) { d = q <= (int)WALL_OUT ? WALL * q / WALL_OUT : d + 1 / glideAt(d); dropAt.push_back(tmin(d, D_FOOT)); }
        aFoot = (float)dropAt.size() - 1; aLow = outAt(D_LOW); edgeA = aFoot + TARGET_OUT; CX = (int)((aFoot + 1200) / CELL) + 1;
    }

    // ------------------------------------------------------------------ colors
    vec3 rockCol() const { static const vec3 C[5] = { { 0.55f, 0.53f, 0.5f }, { 0.70f, 0.34f, 0.21f }, { 0.46f, 0.46f, 0.46f }, { 0.44f, 0.46f, 0.53f }, { 0.36f, 0.31f, 0.42f } }; return C[L->theme]; }
    void groundLook(float a, float b, float x, float z, float h, float ny, vec3& c, int& m) const {
        u32 s = L->seed; int T = themeAt(a, b, h); float q = a - rim(b), v = vnoise(a / 45, b / 45, s + 8);
        static const vec3 WOOD[5] = { { 0.22f, 0.34f, 0.15f }, { 0.46f, 0.30f, 0.15f }, { 0.20f, 0.38f, 0.18f }, { 0.60f, 0.67f, 0.78f }, { 0.20f, 0.24f, 0.24f } };
        static const vec3 PATH[5] = { { 0.55f, 0.61f, 0.31f }, { 0.80f, 0.60f, 0.38f }, { 0.50f, 0.62f, 0.33f }, { 0.96f, 0.97f, 1.0f }, { 0.50f, 0.42f, 0.44f } };
        static const vec3 LAWN[5] = { { 0.42f, 0.62f, 0.26f }, { 0.76f, 0.58f, 0.30f }, { 0.40f, 0.64f, 0.28f }, { 0.90f, 0.93f, 0.98f }, { 0.28f, 0.40f, 0.28f } };
        int soft = T == T_PEAKS ? M_SNOW : M_GRASS;
        if (q <= 0) { c = mix(LAWN[T], WOOD[T], v); m = soft; if (q > -7) { c = rockCol(); m = M_ROCK; } return; }
        if (q < aFoot) {
            float d = drop(q); if (d <= WALL + 4) { c = rockCol() * (0.88f + 0.2f * vnoise(b / 13, h / 60, s + 9)); m = M_ROCK; return; }
            float op = offPath(a, b) + 7 * (vnoise(a / 11, b / 11, s + 12) - 0.6f); if (op < 0) { c = PATH[T] * (0.86f + 0.16f * vnoise(a / 9, b / 6, s + 13) + 0.06f * v) * (op > -5 ? 0.86f : 1.0f); m = T == T_MESA ? M_SAND : soft; return; }
            if (ny < 0.33f + 0.14f * v) { c = rockCol() * (0.8f + 0.25f * v); m = M_ROCK; return; }
            c = mix(mix(WOOD[T], WOOD[T] * 0.8f, v), LAWN[T], smooth(D_LOW, D_FLAT, d) * 0.7f); m = soft; return;
        }
        float qx = q - aFoot, dt = sqrtf(x * x + z * z);
        if (L->water && h < 2.5f) { c = V(0.86f, 0.79f, 0.58f); m = M_SAND; return; }
        if (qx > 1900) { bool snow = h > 900 + 200 * v && ny > 0.6f; c = snow || T == T_PEAKS ? V(0.93f, 0.95f, 1.0f) : ny < 0.75f ? rockCol() : WOOD[T]; m = snow ? M_SNOW : ny < 0.75f ? M_ROCK : soft; return; }
        if (T == T_FARM && dt > 190) {   // fields
            float wx = x + 60 * vnoise(x / 300, z / 300, s + 1), wz = z + 60 * vnoise(x / 300 + 9, z / 300, s + 2); int px = (int)floorf(wx / 230), pz = (int)floorf(wz / 190); float hh = hashf(px, pz, s + 77);
            static const vec3 P[6] = { { 0.33f, 0.55f, 0.20f }, { 0.80f, 0.70f, 0.32f }, { 0.48f, 0.34f, 0.22f }, { 0.52f, 0.66f, 0.26f }, { 0.20f, 0.36f, 0.16f }, { 0.70f, 0.62f, 0.25f } };
            int k = (int)(hh * 6) % 6; c = P[k]; m = k == 0 ? M_GRASS : k == 4 ? M_LEAVES : hashf(px, pz, s + 5) < 0.5f ? M_ROWSU : M_ROWSV; return; }
        if (T == T_CITY && dt > 330) { c = V(0.34f, 0.32f, 0.38f); m = M_FLAT; return; }
        c = mix(LAWN[T], WOOD[T], 0.35f * v); m = T == T_MESA ? M_SAND : soft;
    }

    // ------------------------------------------------------------------ static mesh
    void emitMountain(Mesh& M) {   // a grid that follows the edge: rows are meters out from it, close together where the ground bends
        std::vector<float> A, B;
        for (float q : { -4200.0f, -3000.0f, -2200.0f, -1600.0f, -1200.0f, -900.0f, -700.0f, -550.0f, -430.0f, -330.0f, -250.0f, -190.0f, -140.0f, -100.0f, -70.0f, -45.0f, -25.0f, -12.0f, -5.0f, 0.0f }) A.push_back(q);
        for (int i = 1; i <= 10; i++) A.push_back(WALL_OUT * i / 10);
        float q = WALL_OUT; while (q < aFoot - 6) { q += q < 60 ? 4.0f : q < 200 ? 6.0f : 9.0f; A.push_back(tmin(q, aFoot)); }
        if (A.back() < aFoot) A.push_back(aFoot); q = aFoot; while (q < aFoot + 1000) A.push_back(q += 20); while (q < aFoot + 7500) A.push_back(q += 110);
        for (float b = 0, s = 7; b < (tall ? 9500 : 5600); b += s) { if (b > (tall ? 470 : 320)) s *= 1.12f; B.push_back(b); if (b > 0) B.push_back(-b); } std::sort(B.begin(), B.end());
        int nx = (int)A.size(), nz = (int)B.size(); std::vector<vec3> P(nx * nz), N(nx * nz);
        for (int j = 0; j < nz; j++) { float r = rim(B[j]); for (int i = 0; i < nx; i++) P[j * nx + i] = at(A[i] + r + (A[i] == 0 ? -1e-3f : 0), B[j]); }
        for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { vec3 du = P[j * nx + tmin(i + 1, nx - 1)] - P[j * nx + tmax(i - 1, 0)], dv = P[tmin(j + 1, nz - 1) * nx + i] - P[tmax(j - 1, 0) * nx + i]; vec3 n = norm(cross(dv, du)); N[j * nx + i] = n.y < 0 ? -n : n; }
        for (int j = 0; j + 1 < nz; j++) for (int i = 0; i + 1 < nx; i++) {
            int k0 = j * nx + i, k1 = k0 + 1, k2 = k1 + nx, k3 = k0 + nx; if (L->water && tmax(tmax(P[k0].y, P[k1].y), tmax(P[k2].y, P[k3].y)) < -1) continue;
            vec3 c = (P[k0] + P[k1] + P[k2] + P[k3]) * 0.25f; float a, b; toAB(c.x, c.z, a, b); vec3 n = norm(cross(P[k3] - P[k0], P[k1] - P[k0])); vec3 col; int mat;
            if (A[i] >= 0 && A[i] < WALL_OUT) { float v = hashf(i, j / 2, L->seed + 9); col = rockCol() * (0.82f + 0.3f * v); mat = M_ROCK; } else groundLook(a, b, c.x, c.z, c.y, fabsf(n.y), col, mat);
            bool fields = mat == M_ROWSU || mat == M_ROWSV; float v0 = (A[i] + drop(A[i])) * 0.5f, v1 = (A[i + 1] + drop(A[i + 1])) * 0.5f, u0 = B[j] * 0.5f, u1 = B[j + 1] * 0.5f;
            auto put = [&](int k, float u, float v) { if (fields) { u = P[k].x * 0.5f; v = P[k].z * 0.5f; } M.vert(P[k], u, v, col, mat, N[k]); };
            put(k0, u0, v0); put(k1, u0, v1); put(k2, u1, v1); put(k0, u0, v0); put(k2, u1, v1); put(k3, u1, v0);
        }
    }
    // kind 0: a round crown. 1: a pine. lod 0 up close, 2 far away
    void tree(Mesh& M, vec3 p, int kind, float H, float R, vec3 g, u32 h, int lod) {
        float rot = (h & 255) / 40.0f; vec3 bark = L->theme == T_MESA ? V(0.36f, 0.24f, 0.16f) : V(0.28f, 0.2f, 0.14f); float ta, tb; toAB(p.x, p.z, ta, tb); bool snow = themeAt(ta, tb, p.y) == T_PEAKS;
        if (lod < 2) M.cone(p - V(0, 3, 0), H * 0.035f + 0.2f, H * 0.5f, 4, bark, M_FLAT, rot);
        if (kind == 0) {
            if (lod == 2) { M.cone(p + V(0, H * 0.15f, 0), R, H * 0.85f, 5, g, M_LEAVES, rot); return; }
            int n = lod ? 5 : 7; static const float Y[5] = { 0.20f, 0.38f, 0.62f, 0.85f, 1.0f }, W[5] = { 0.42f, 0.95f, 1.0f, 0.62f, 0 };      // a round crown, a little lopsided
            for (int i = 0; i < 4; i++) for (int j = 0; j < n; j++) { vec3 q[4], nn[4]; for (int k = 0; k < 4; k++) { int r = i + (k >= 2), t = (j + (k == 1 || k == 2)) % n; float an = t * 2 * PI / n + rot + r * 0.35f, w = W[r] * R * (0.86f + 0.28f * hashf(t, r, h)); vec3 d = V(cosf(an), 0, sinf(an)); q[k] = p + d * w + V(0, H * Y[r], 0); nn[k] = norm(d * W[r] + V(0, (Y[r] - 0.5f) * 2.2f, 0)); }
                vec3 c = g * (0.72f + 0.12f * i); M.vert(q[0], 0, 0, c, M_LEAVES, nn[0]); M.vert(q[1], 2, 0, c, M_LEAVES, nn[1]); M.vert(q[2], 2, 2, c, M_LEAVES, nn[2]); if (i < 3) { M.vert(q[0], 0, 0, c, M_LEAVES, nn[0]); M.vert(q[2], 2, 2, c, M_LEAVES, nn[2]); M.vert(q[3], 0, 2, c, M_LEAVES, nn[3]); } }
        } else {
            if (lod == 2) { M.cone(p + V(0, H * 0.08f, 0), R, H * 0.92f, 5, snow ? mix(g, V(0.9f, 0.93f, 1), 0.45f) : g, M_LEAVES, rot); return; }
            int n = lod ? 5 : 6, tiers = lod ? 2 : 3;
            for (int i = 0; i < tiers; i++) { float t = i / (float)tiers; float y = 0.12f + 0.8f * t, r = R * (1 - 0.72f * t); float hh = (1 - y) * (i == tiers - 1 ? 1.0f : 0.62f); M.cone(p + V(0, H * y, 0), r, H * hh, n, g * (0.86f + 0.16f * i), M_LEAVES, rot + i * 0.5f);
                if (snow) M.cone(p + V(0, H * (y + hh * 0.42f), 0), r * 0.62f, H * hh * 0.6f, n, V(0.92f, 0.94f, 1.0f), M_SNOW, rot + i * 0.5f); }
        }
    }
    void forest(Mesh& M) {
        u32 s = L->seed; int T = L->theme; trees.clear(); cells.assign(CX * CZ, std::vector<int>());
        static const vec3 PINE[5][2] = { { { 0.10f, 0.27f, 0.13f }, { 0.20f, 0.38f, 0.17f } }, { { 0.20f, 0.30f, 0.14f }, { 0.30f, 0.36f, 0.16f } }, { { 0.09f, 0.30f, 0.17f }, { 0.18f, 0.42f, 0.20f } }, { { 0.10f, 0.23f, 0.20f }, { 0.17f, 0.31f, 0.24f } }, { { 0.13f, 0.20f, 0.26f }, { 0.22f, 0.24f, 0.33f } } };
        static const vec3 LEAF[5][3] = { { { 0.30f, 0.48f, 0.16f }, { 0.38f, 0.54f, 0.20f }, { 0.24f, 0.42f, 0.15f } }, { { 0.86f, 0.42f, 0.10f }, { 0.90f, 0.64f, 0.14f }, { 0.70f, 0.20f, 0.10f } }, { { 0.28f, 0.52f, 0.20f }, { 0.36f, 0.58f, 0.22f }, { 0.22f, 0.44f, 0.18f } }, { { 0.4f, 0.4f, 0.4f }, { 0.4f, 0.4f, 0.4f }, { 0.4f, 0.4f, 0.4f } }, { { 0.52f, 0.20f, 0.36f }, { 0.36f, 0.22f, 0.44f }, { 0.60f, 0.28f, 0.34f } } };
        static const float LEAFY[5] = { 0.22f, 0.72f, 0.15f, 0, 0.3f };
        auto plant = [&](float st, float lo, float hi) {
            for (float b = -hi; b < hi; b += st) for (float a = -700; a < aFoot + 900; a += st) {
                int ia = (int)floorf(a), ib = (int)floorf(b); u32 h = hash2(ia, ib, s + 21); float aa = a + ((h & 255) / 255.0f - 0.5f) * st * 0.85f, bb = b + ((h >> 8 & 255) / 255.0f - 0.5f) * st * 0.85f; if (fabsf(bb) < lo || fabsf(bb) >= hi) continue;
                float q = aa - rim(bb), chance, clump = fbm(aa / 120, bb / 120, s + 22, 2), dt = sqrtf((aa - edgeA) * (aa - edgeA) + bb * bb), offp = 1e9f, slope = 0;
                if (q < 0) { if (q > -9 || (fabsf(bb) < 26 && q > -110)) continue; chance = 0.25f + clump * 0.9f; }
                else if (q < 34) continue;
                else if (q < aFoot) {
                    float d = drop(q), g = glideAt(d); slope = g / sqrtf(1 + g * g); offp = offPath(aa, bb); if (offp < 5) continue; chance = smooth(0.22f, 0.40f, slope) * (0.5f + clump * 0.8f); if (offp < 26) chance = tmax(chance, smooth(0.2f, 0.36f, slope) * 0.95f);      // the paths have clean walls
                    chance *= 1 - 0.72f * smooth(D_LOW + 40, D_FLAT, d) * smooth(-20, 60, offp + 40 * clump); if (dt < 130) continue; }
                else { if (dt < 150 || q > aFoot + 850) continue; if (T == T_CITY && dt > 330) continue; chance = clump > 0.58f ? 0.5f : 0.03f; }
                if ((h >> 16 & 1023) / 1023.0f > chance) continue;
                vec3 p = at(aa, bb); if (p.y < 3) continue; int Z = themeAt(aa, bb, p.y); u32 h2 = hash2(ib, ia, s + 23); float k = (h2 & 255) / 255.0f, big = (h2 >> 8 & 255) / 255.0f;
                bool leaf = (h2 >> 16 & 255) / 255.0f < LEAFY[Z] * (q > 0 && q < aFoot * 0.4f && Z != T_MESA ? 0.3f : 1.0f); float H = (leaf ? lerpf(12, 20, big) : lerpf(15, 28, big)) * (q < 0 ? 0.75f : 1), R = H * (leaf ? 0.36f : 0.21f); int lod = fabsf(bb) < 300 && q > 0 && q < aFoot ? 0 : fabsf(bb) < 800 ? 1 : 2; if (tall && q > 0) lod = offp < 40 ? 0 : offp < 120 ? 1 : 2;
                tree(M, p, leaf ? 0 : 1, H, R, leaf ? LEAF[Z][(h2 >> 24) % 3] * (0.85f + 0.25f * k) : mix(PINE[Z][0], PINE[Z][1], k), h2, lod);
                Tree t = { p.x, p.y, p.z, H, R }; int i = (int)floorf((aa + 200) / CELL), j = (int)floorf(bb / CELL) + CZ / 2; if (i >= 0 && j >= 0 && i < CX && j < CZ) { cells[j * CX + i].push_back((int)trees.size()); trees.push_back(t); }
            }
        };
        plant(10.5f, 0, 700); plant(24, 700, 2600);
        // poles along the paths, lanterns at dusk
        for (int k = 0; k < PATHS; k++) for (float a = 70; a < aFoot - 40; a += 34) for (int sg = -1; sg <= 1; sg += 2) {
            if (!pathOn(k, a)) continue; float b = pathB(k, a) + sg * (pathHalf(k) + 2.5f); if (offPath(a, b) < 0.5f) continue; vec3 p = at(a, b); vec3 col = k == 0 ? V(1, 0.75f, 0.1f) : k == 1 ? V(0.2f, 0.7f, 1) : k == 2 ? V(1, 0.25f, 0.15f) : V(0.95f, 0.95f, 0.95f);
            if (T == T_CITY) { M.stick(p - V(0, 1, 0), p + V(0, 5, 0), 0.12f, V(0.2f, 0.16f, 0.2f), M_FLAT); M.aabb(p + V(-0.7f, 4.6f, -0.7f), p + V(0.7f, 6.2f, 0.7f), k < LINES ? mix(col, V(1, 0.85f, 0.5f), 0.4f) : V(1, 0.8f, 0.45f), M_FLAT | M_UNLIT); }
            else { M.stick(p - V(0, 1, 0), p + V(0, 4, 0), 0.14f, V(0.9f, 0.9f, 0.88f), M_FLAT); M.stick(p + V(0, 2.6f, 0), p + V(0, 4.2f, 0), 0.3f, col, M_FLAT); }
        }
        for (int i = 0; i < 260; i++) {   // boulders under the wall
            float b = (hashf(i, 1, s + 31) - 0.5f) * 1500, a = 6 + 190 * hashf(i, 2, s + 31) + rim(b); if (offPath(a, b) < 6) continue; vec3 p = at(a, b); float r = 1.5f + 4 * hashf(i, 3, s + 31) * hashf(i, 4, s + 31), w = hashf(i, 5, s + 31) * 3;
            M.box(p, V(cosf(w), 0.3f, sinf(w)) * r, V(-0.25f, 0.9f, 0.1f) * (r * 0.8f), V(-sinf(w), 0.1f, cosf(w)) * (r * 0.9f), rockCol() * 0.92f, M_ROCK, 0.5f); }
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
    vec3 exitSpot() const { vec3 p = out * (2.6f - edgeA); p.y = topY + 0.25f; return p; }

    void build(std::vector<Vtx>& outv) {
        outv.clear(); blds.clear(); Mesh M = { &outv }; u32 s = L->seed; int T = L->theme; vec3 up = V(0, 1, 0);
        emitMountain(M); int nGround = (int)outv.size(); forest(M); int nForest = (int)outv.size() - nGround;
        if (L->water) { float c = 512; for (int j = 0; j < 32; j++) for (int i = 0; i < 32; i++) { float x = -8192 + i * c, z = -8192 + j * c; float a, b; toAB(x + c / 2, z + c / 2, a, b); if (a < aFoot - 400) continue;
            M.quad(V(x, 0, z), V(x + c, 0, z), V(x + c, 0, z + c), V(x, 0, z + c), L->waterCol, M_WATER, x / 8, z / 8, (x + c) / 8, (z + c) / 8); } }
        M.disc(V(0, targetY + 0.12f, 0), 34, 28, V(0.62f, 0.58f, 0.5f), M_TARGET, 25);
        // the exit: a plank out over the edge, a tent and a flag behind it
        { vec3 e = exitSpot() - V(0, 0.25f, 0); M.box(e - out * 2.2f + up * 0.12f, out * 3.2f, up * 0.12f, side * 0.7f, V(0.5f, 0.36f, 0.22f), M_ROWSV, 2); M.box(e + out * 0.8f + up * 0.255f, out * 0.15f, up * 0.01f, side * 0.7f, V(1, 0.85f, 0.1f), M_FLAT);
          vec3 t = at(-13, -7); vec3 w = side * 1.6f, l = out * 2.0f, r = up * 2.0f; vec3 tc = V(0.95f, 0.45f, 0.1f); M.quad(t - w - l, t - w + l, t + r + l, t + r - l, tc, M_FLAT); M.quad(t + w - l, t + w + l, t + r + l, t + r - l, tc * 0.85f, M_FLAT); M.triN(t - w - l, t + w - l, t + r - l, tc * 0.7f, M_FLAT); M.triN(t - w + l * 0.96f, t + w + l * 0.96f, t + r + l * 0.96f, V(0.15f, 0.1f, 0.1f), M_FLAT);
          vec3 f = at(-6, 5); M.stick(f, f + up * 6, 0.07f, V(0.85f, 0.85f, 0.85f), M_FLAT); vec3 fw = norm(flat(L->wind) + V(0.01f, 0, 0)); M.quad(f + up * 6, f + up * 6 + fw * 2.2f, f + up * 4.7f + fw * 2.2f, f + up * 4.7f, V(1, 0.3f, 0.1f), M_FLAT); }
        // the valley
        auto spot = [&](int k, float x0, float x1, float w) { float a = aFoot + lerpf(x0, x1, hashf(k, 1, s + 51)), b = (hashf(k, 2, s + 51) - 0.5f) * 2 * w; return at(a, b); };
        if (T == T_FARM) {
            for (int k = 0; k < 34; k++) { vec3 p = spot(k, 60, 1500, 1500); if (len2d(p) < 320 || p.y < 4) continue; float rot = hashf(k, 3, s) * PI; house(M, p.x, p.z, 14, 9, 6, V(0.92f, 0.88f, 0.78f), V(0.6f, 0.22f, 0.15f), rot); house(M, p.x + 24, p.z + 6, 22, 14, 10, V(0.6f, 0.15f, 0.12f), V(0.35f, 0.35f, 0.38f), rot); }
        } else if (T == T_MESA) {
            for (int k = 0; k < 12; k++) { vec3 p = spot(k, 60, 900, 900); if (len2d(p) < 220) continue; house(M, p.x, p.z, 13, 9, 6, V(0.82f, 0.70f, 0.55f), V(0.45f, 0.24f, 0.16f), hashf(k, 3, s) * PI); }
        } else if (T == T_ISLES) {
            static const vec3 W[4] = { { 0.75f, 0.16f, 0.12f }, { 0.92f, 0.92f, 0.88f }, { 0.88f, 0.65f, 0.16f }, { 0.25f, 0.42f, 0.6f } };
            for (int k = 0; k < 40; k++) { vec3 p = spot(k, 30, 230, 900); if (len2d(p) < 130 || p.y < 5) continue; house(M, p.x, p.z, 11, 8, 6, W[k & 3], V(0.25f, 0.25f, 0.28f), faceYaw + (k % 3) * 0.4f); }
            for (int k = 0; k < 26; k++) { vec3 p = spot(k + 100, 480, 1500, 1600); if (p.y > -8) continue; float rot = hashf(k, 3, s) * 6.28f; vec3 d = V(cosf(rot), 0, sinf(rot)), sd = V(-d.z, 0, d.x); p.y = 0.8f; M.box(p, d * 7, up * 1.2f, sd * 2.4f, V(0.95f, 0.95f, 0.95f), M_FLAT); M.box(p + up * 2 - d * 1.5f, d * 2.5f, up, sd * 1.6f, V(0.2f, 0.4f, 0.7f), M_FLAT); }
        } else if (T == T_PEAKS) {
            for (int k = 0; k < 18; k++) { vec3 p = spot(k, 40, 700, 800); if (len2d(p) < 170) continue; house(M, p.x, p.z, 15, 10, 7, V(0.45f, 0.3f, 0.2f), V(0.88f, 0.91f, 0.97f), hashf(k, 3, s) * PI); }
        } else {
            float B = 130, st = 22; for (int bz = -16; bz <= 16; bz++) for (int bx = -16; bx <= 16; bx++) {
                float x0 = bx * B + st * 0.5f, z0 = bz * B + st * 0.5f, x1 = x0 + B - st, z1 = z0 + B - st, cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f, a, b; toAB(cx, cz, a, b); if (cx * cx + cz * cz < 420 * 420 || a < aFoot + 150 || a > aFoot + 1650) continue;
                int split = (int)(hashf(bx, bz, s) * 3) + 1; float w = (x1 - x0) / split; float dc = sqrtf(cx * cx + cz * cz);
                for (int i = 0; i < split; i++) for (int j = 0; j < split; j++) { float ax0 = x0 + i * w + 2, az0 = z0 + j * w + 2, hh = hashf(bx * 7 + i, bz * 7 + j, s + 3), h = 12 + hh * hh * (dc < 1100 ? 140 : 70) + (dc < 1100 ? 30 : 0);
                    static const vec3 PAL[5] = { { 0.55f, 0.55f, 0.6f }, { 0.65f, 0.55f, 0.45f }, { 0.4f, 0.45f, 0.55f }, { 0.7f, 0.68f, 0.62f }, { 0.35f, 0.33f, 0.4f } }; tower(M, ax0, az0, ax0 + w - 4, az0 + w - 4, h, PAL[(int)(hh * 47) % 5]); } }
        }
        // the cloud deck: two screen-door layers
        if (L->clouds) {
            float c = tall ? 512.0f : 256.0f; for (int layer = 0; layer < 2; layer++) { float y = L->cloudAlt + layer * 28; vec3 col = L->cloudCol * (layer ? 1.0f : 0.92f);
                for (int j = 0; j < 44; j++) for (int i = 0; i < 44; i++) { float x = -5632 + i * c, z = -5632 + j * c; float o = layer * 3.7f;
                    M.quad(V(x, y, z), V(x + c, y, z), V(x + c, y, z + c), V(x, y, z + c), col, M_CLOUD | M_UNLIT, x / 140 + o, z / 140 + o, (x + c) / 140 + o, (z + c) / 140 + o); } }
        }
        LOG("world %s: %d verts (%d ground, %d forest), %d trees to hit, %d buildings, slope %.0f m long, paths end at %.0f m", L->name, (int)outv.size(), nGround, nForest, (int)trees.size(), (int)blds.size(), aFoot, aLow);
    }
};
