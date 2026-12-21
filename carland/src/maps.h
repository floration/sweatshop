// maps.h - the noise maps that shape the world. Everything about a place (is it sea, how hilly, how wooded, how built up,
// what the land is zoned for) is read off a small set of named noise maps. They all share one domain warp, which bends
// their contours into bays, tongues and wandering borders instead of round blobs. Pure functions of the seed and position.
#pragma once
#include "render.h"
#include <unordered_map>
#include <unordered_set>
#include <map>

static u32 g_seed = 1;
static const int CHUNK = 160, FINE_N = 40, COARSE_N = 10;   // grid cells per chunk side
static const float CITY_T = 0.635f, SUB_T = 0.565f, SNOWLINE = 300.0f;

static inline int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static inline int fmodi(int a, int b) { int r = a % b; return r < 0 ? r + b : r; }
static inline u64 ckey(int x, int z) { return ((u64)(u32)x << 32) | (u32)z; }
static inline int ckx(u64 k) { return (int)(u32)(k >> 32); }
static inline int ckz(u64 k) { return (int)(u32)k; }

// ------------------------------------------------------------------ the maps
struct NoiseMap { double size; int oct; u32 salt; float warp; };   // feature size (m), octaves, seed offset, how much of the shared warp it takes
static const NoiseMap
    MAP_LAND    = { 9000, 4, 1, 1.0f },    // continents and sea
    MAP_MOUNT   = { 6500, 4, 2, 1.0f },    // mountain ranges
    MAP_TEMP    = { 8000, 3, 3, 0.8f },
    MAP_MOIST   = { 5200, 3, 4, 1.0f },
    MAP_URBAN   = { 3400, 4, 5, 0.7f },    // how built up: towns are the high ground of this map
    MAP_FARM    = { 3000, 2, 6, 1.0f },
    MAP_WORKS   = { 1500, 2, 7, 0.6f },    // zoning: industry
    MAP_TRADE   = { 1100, 2, 8, 0.5f },    // zoning: shops and offices
    MAP_GREEN   = { 900,  2, 9, 0.5f },    // zoning: parks
    MAP_GROVE   = { 260,  3, 12, 0.15f },  // clumps of trees and the clearings between them
    MAP_EMPTY   = { 4200, 2, 13, 1.0f };   // the lonely country, where roads are few
struct WarpV { double x, z; };
static WarpV landWarp(double x, double z) { WarpV w = { (fbm(x / 2300.0, z / 2300.0, g_seed + 14, 2) - 0.5) * 1700, (fbm(x / 2300.0 + 57.3, z / 2300.0 - 11.9, g_seed + 15, 2) - 0.5) * 1700 }; return w; }
static float mapAt(const NoiseMap& m, double x, double z, const WarpV& w) { return fbm((x + w.x * m.warp) / m.size + m.salt * 3.17, (z + w.z * m.warp) / m.size, g_seed + m.salt, m.oct); }

// ------------------------------------------------------------------ biomes and height
struct Bio { float cont, mount, temp, moist, desert, forest, farm, urban, home; WarpV w; };
static Bio bioAt(double x, double z) {
    Bio b; b.w = landWarp(x, z);
    double r2 = x * x + z * z; b.home = (float)exp(-r2 / (2400.0 * 2400.0));   // the start is always a town on dry land
    b.cont = mapAt(MAP_LAND, x, z, b.w) + b.home * 0.4f;
    b.mount = smooth(0.54f, 0.7f, mapAt(MAP_MOUNT, x, z, b.w)) * (1 - b.home);
    b.temp = mapAt(MAP_TEMP, x, z, b.w); b.moist = mapAt(MAP_MOIST, x, z, b.w);
    b.desert = smooth(0.53f, 0.6f, b.temp) * smooth(0.55f, 0.47f, b.moist) * (1 - b.mount);
    b.forest = smooth(0.5f, 0.6f, b.moist) * (1 - b.desert);
    b.farm = smooth(0.46f, 0.54f, mapAt(MAP_FARM, x, z, b.w)) * (1 - b.forest * 0.85f) * (1 - b.desert) * (1 - b.mount);
    b.urban = mapAt(MAP_URBAN, x, z, b.w) + b.home * 0.4f - b.mount * 0.6f - b.desert * 0.05f;
    return b;
}
static inline float urbanW(const Bio& b) { return smooth(SUB_T - 0.03f, SUB_T + 0.01f, b.urban); }
static float g_townHill = 34;   // peak-to-peak-ish height (m) of the town hills
// the lie of the land straight off the maps: plains, mountains, sea
static float landRaw(double x, double z) {
    Bio b = bioAt(x, z); float h = 22 + 70 * (fbm(x / 2800.0, z / 2800.0, g_seed + 10, 3) - 0.5f) + b.mount * 320 * fbm(x / 4500.0, z / 4500.0, g_seed + 11, 3);
    return lerpf(h, -45, smooth(0.37f, 0.31f, b.cont));
}
// The relief map: landRaw with its cliffs eased out, so that anything that follows it (every road does) stays drivable
// wherever it goes. Each point is halfway between the lowest surface that clears the raw land without ever sloping more
// than RELIEF_G and the highest one that stays under it; both can't be steeper than that, so neither can the middle.
// Kept as tiles of grid points, one set per thread.
static const double RELIEF_D = 240; static const float RELIEF_G = 0.06f; static const int RELIEF_T = 24, RELIEF_W = 23;   // grid spacing, slope along each axis, points per tile, points looked at to each side
struct ReliefMap { u32 seed = 0; std::unordered_map<u64, std::vector<float>> tiles; u64 lastK = 0; const float* last = 0; };
static const float* reliefTile(int ti, int tj) {
    static thread_local ReliefMap m; u64 key = ckey(ti, tj); if (m.seed != g_seed || m.tiles.size() > 300) { m.tiles.clear(); m.seed = g_seed; m.last = 0; }
    if (m.last && m.lastK == key) return m.last; auto it = m.tiles.find(key);
    if (it == m.tiles.end()) {
        const int T = RELIEF_T, W = RELIEF_W, N = T + 2 * W; const float g = (float)(RELIEF_G * RELIEF_D); std::vector<float> a(N * N), up(T * N), lo(T * N), out(T * T);
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) a[j * N + i] = landRaw((ti * T + i - W) * RELIEF_D, (tj * T + j - W) * RELIEF_D);
        for (int j = 0; j < N; j++) for (int i = 0; i < T; i++) { float u = -1e9f, l = 1e9f; for (int k = -W; k <= W; k++) { float v = a[j * N + i + W + k], d = g * abs(k); u = tmax(u, v - d); l = tmin(l, v + d); } up[j * T + i] = u; lo[j * T + i] = l; }
        for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) { float u = -1e9f, l = 1e9f; for (int k = -W; k <= W; k++) { float d = g * abs(k); u = tmax(u, up[(j + W + k) * T + i] - d); l = tmin(l, lo[(j + W + k) * T + i] + d); } out[j * T + i] = (u + l) * 0.5f; }
        it = m.tiles.insert(std::make_pair(key, out)).first;
    }
    m.lastK = key; m.last = it->second.data(); return m.last;
}
static float relief(double x, double z) {   // smoothly between the points (a quadratic B-spline)
    double u = x / RELIEF_D, v = z / RELIEF_D; int i = (int)floor(u + 0.5), j = (int)floor(v + 0.5); float f = (float)(u - i), g = (float)(v - j), s = 0;
    float wu[3] = { 0.5f * (0.5f - f) * (0.5f - f), 0.75f - f * f, 0.5f * (0.5f + f) * (0.5f + f) }, wv[3] = { 0.5f * (0.5f - g) * (0.5f - g), 0.75f - g * g, 0.5f * (0.5f + g) * (0.5f + g) };
    for (int b = 0; b < 3; b++) for (int a = 0; a < 3; a++) { int p = i + a - 1, q = j + b - 1, ti = fdiv(p, RELIEF_T), tj = fdiv(q, RELIEF_T); s += wu[a] * wv[b] * reliefTile(ti, tj)[(q - tj * RELIEF_T) * RELIEF_T + p - ti * RELIEF_T]; }
    return s;
}
static float baseH(double x, double z, const Bio& b) {
    float h = relief(x, z);
    // rolling town hills: the streets climb and dip over crests a few hundred metres apart (roads follow baseH, so
    // everything in town goes up and down together); g_townHill scales it
    float uw = smooth(SUB_T - 0.08f, SUB_T + 0.08f, b.urban);
    if (uw > 0) h += uw * smooth(-6, 6, h) * (g_townHill * (fbm(x / 360.0, z / 360.0, g_seed + 90, 2) - 0.5f) + 0.18f * g_townHill * (vnoise(x / 190.0, z / 190.0, g_seed + 91) - 0.5f));
    return h;
}
static float detailH(double x, double z, const Bio& b) {
    float d = 16 * (fbm(x / 420.0, z / 420.0, g_seed + 20, 4) - 0.5f) * 2;
    float m = b.mount;
    if (m > 0.001f) d += m * m * (300 * ridged(x / 1300.0, z / 1300.0, g_seed + 21, 5) - 70);
    if (b.desert > 0.001f) {
        float f = fbm(x / 1000.0, z / 1000.0, g_seed + 22, 3);
        float mesa = smooth(0.585f, 0.6f, f) * 32 + smooth(0.665f, 0.675f, f) * 24;
        float dune = 3.0f * sinf((float)fmod(x * 0.021 + z * 0.013, 6.2831853)) * vnoise(x / 200.0, z / 200.0, g_seed + 23);
        d = lerpf(d, d * 0.35f + mesa + dune, b.desert);
    }
    return d * (1 - urbanW(b));
}
static inline float roadYFrom(float base) { return tmax(base, 2.5f); }
static float roadY(double x, double z) { Bio b = bioAt(x, z); return roadYFrom(baseH(x, z, b)); }

// ------------------------------------------------------------------ zoning
// Inside a town the land is zoned by its own maps, so districts have irregular borders of their own: a downtown core, shops,
// blocks of flats, factories, parks, and suburbs round the outside. The zone decides the street spacing and the buildings.
enum Zone { Z_WILD, Z_FARM, Z_SUBURB, Z_FLATS, Z_SHOPS, Z_DOWNTOWN, Z_WORKS, Z_PARK, Z_COUNT };
static const char* ZONE_NAME[Z_COUNT] = { "COUNTRY", "FARMLAND", "OUTSKIRTS", "HEIGHTS", "MARKET", "DOWNTOWN", "WORKS", "PARK" };
static Zone zoneAt(double x, double z, const Bio& b) {
    if (b.urban <= SUB_T) return b.farm > 0.5f ? Z_FARM : Z_WILD;
    float trade = mapAt(MAP_TRADE, x, z, b.w), core = b.urban + (trade - 0.5f) * 0.4f;
    if (mapAt(MAP_GREEN, x, z, b.w) > 0.68f) return Z_PARK;
    if (core > 0.79f) return Z_DOWNTOWN;
    if (mapAt(MAP_WORKS, x, z, b.w) > 0.6f) return Z_WORKS;
    if (trade > (b.urban > CITY_T ? 0.53f : 0.66f)) return Z_SHOPS;
    return b.urban > CITY_T ? Z_FLATS : Z_SUBURB;
}
// how big the blocks between the roads want to be here: 0 is 80 m, and each step doubles it (5 is 2560 m)
static int wantBlock(double x, double z) {
    Bio b = bioAt(x, z); float h = baseH(x, z, b);
    if (h < -14) return 5; if (h < 1) return 4;
    if (b.urban > SUB_T) switch (zoneAt(x, z, b)) { case Z_DOWNTOWN: return 0; case Z_SHOPS: return b.urban > CITY_T ? 0 : 1; case Z_FLATS: return b.urban > CITY_T + 0.05f ? 0 : 1; case Z_PARK: return 2; default: return 1; }
    if (b.urban > SUB_T - 0.045f) return 2;   // the edge of town
    float lone = mapAt(MAP_EMPTY, x, z, b.w);
    if (b.mount > 0.5f || b.desert > 0.6f) return lone > 0.47f ? 4 : 3;
    if (b.farm > 0.6f) return lone < 0.45f ? 2 : 3;
    return lone > 0.6f ? 4 : 3;
}

// ------------------------------------------------------------------ names
static std::string makeName(u32 h) {
    static const char* ON[] = { "B","C","D","F","G","H","K","L","M","N","P","R","S","T","V","W","Br","Cr","Dr","Gr","Pr","St","Tr","Sh","Ch","Th","Bl","Gl","Sl","Fl","Kr","Z" };
    static const char* VO[] = { "a","e","i","o","u","ai","ea","oo","ou","y","a","e","o" };
    static const char* CO[] = { "n","r","l","s","x","th","nd","rk","st","m","ck","ll","ng","","","rr","v","z" };
    static const char* SU[] = { "ton","ville","ford","burg","dale","field","port","wood","haven","ridge","mouth","stead","more","bury","vale","crest","","","","a","o" };
    u32 s = h | 1; std::string n = ON[rnd32(s) % 32]; n += VO[rnd32(s) % 13]; n += CO[rnd32(s) % 18];
    if (rnd32(s) % 3 == 0) { n += VO[rnd32(s) % 13]; n += CO[rnd32(s) % 18]; }
    n += SU[rnd32(s) % 21]; for (char& c : n) c = (char)toupper(c); return n;
}
static std::string townName(double x, double z) { return makeName(hash2((int)floor(x / 2560.0), (int)floor(z / 2560.0), g_seed + 900)); }
static std::string regionName(double x, double z) {
    Bio b = bioAt(x, z); std::string base = makeName(hash2((int)floor(x / 4200.0), (int)floor(z / 4200.0), g_seed + 901)); float bh = baseH(x, z, b);
    if (b.urban > SUB_T) return townName(x, z) + " " + ZONE_NAME[zoneAt(x, z, b)];
    if (bh < 6 && b.cont < 0.4f) return base + " COAST";
    if (b.mount > 0.45f) return (hash2((int)floor(x / 4200.0), 7, g_seed) & 1) ? "MOUNT " + base : base + " RANGE";
    if (b.desert > 0.5f) return (hash2((int)floor(z / 4200.0), 9, g_seed) & 1) ? base + " DESERT" : base + " FLATS";
    if (b.forest > 0.5f) return base + " WOODS";
    if (b.farm > 0.5f) return base + " VALLEY";
    return base + " HILLS";
}
