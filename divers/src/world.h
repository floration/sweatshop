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
    bool flat;                                           // a tall one with long runs at the flattest he can fly
    float mist, mistH; bool snow, sheer;                        // fog that gets thicker the deeper it is: how thick on the valley floor (1 / meters), and in how many meters up it thins out to a third. snow: it is falling. sheer: straight down all the way, see sheer.inc
};

// the hidden rings, see finds.inc
enum { FK_PATH, FK_RIDGE, FK_FAR, FK_CANYON, FK_ARCH, FK_GAP, FK_WOODS };
static const char* const FIND_NAME[7] = { "ON THE PATH", "OVER THE RIDGE", "FAR OUT", "IN THE CANYON", "THROUGH THE ARCH", "THE TIGHT GAP", "BETWEEN THE TREES" };
struct Find { int kind = 0, line = 0, worth = 0; float a = 0, b = 0, r = 9, spare = 0, after = 0, steep = 0; vec3 p, n, right; std::vector<float> way, low; };      // way: how far to the side he is on the way there, every 6 m out, low: how high he has to be at least
struct Feature { int kind = 0; float a = 0, b = 0, ca = 1, cb = 0, reach = 0, floor = 0, top = 0, gap = 0, len = 0, wide = 0, deep = 0; std::vector<float> way; };
struct Rock { vec3 p; float r; int find; bool next; };      // a lump of a rock arch. next: the one after it belongs to it

static const Level g_levels[] = {
    { "PATCHWORK VALLEY", "PINES OVER THE FARMS. WIDE PATHS, LIGHT WIND.", T_FARM, 1201,
      V(0.22f, 0.42f, 0.85f), V(0.72f, 0.82f, 0.94f), V(0.70f, 0.78f, 0.88f), 1400, 5600, V(0.45f, 0.8f, 0.35f), V(1.0f, 0.95f, 0.84f), 0.42f, 0,
      V(1.0f, 0, 0.6f), 8, 4, 0.1f, true, 2350, 0.32f, V(1, 1, 1), true, V(0.25f, 0.45f, 0.55f), 100,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(1.0f, 0.3f, 0.1f), V(1.0f, 0.95f, 0.85f) },
    { "RED WALL", "AN AUTUMN FOREST UNDER RED ROCK. GOLDEN HOUR.", T_MESA, 2154,
      V(0.28f, 0.40f, 0.72f), V(0.98f, 0.72f, 0.48f), V(0.92f, 0.70f, 0.50f), 1600, 7600, V(-0.65f, 0.32f, 0.25f), V(1.0f, 0.74f, 0.48f), 0.36f, 0,
      V(-1.8f, 0, 1.0f), 8, 4, 0.3f, false, 0, 0, V(1, 1, 1), false, V(0, 0, 0), 145,
      V(0.15f, 0.75f, 0.75f), V(0.95f, 0.95f, 0.9f), V(0.1f, 0.6f, 0.9f), V(1.0f, 0.85f, 0.2f), 4300 },
    { "GULL FJORD", "LAND ON THE SHORE. TOO FAR AND YOU SWIM.", T_ISLES, 5150,
      V(0.18f, 0.48f, 0.90f), V(0.76f, 0.88f, 0.96f), V(0.72f, 0.85f, 0.93f), 1700, 8400, V(0.3f, 0.65f, -0.5f), V(1.0f, 0.97f, 0.9f), 0.46f, 0,
      V(0.0f, 0, -2.0f), 8, 4, 0.5f, true, 5600, 0.5f, V(1, 1, 1), true, V(0.12f, 0.42f, 0.62f), 150,
      V(0.95f, 0.85f, 0.1f), V(0.15f, 0.15f, 0.2f), V(0.95f, 0.2f, 0.5f), V(0.2f, 0.9f, 0.8f), 4700 },
    { "WHITE WALL", "SNOW ON THE PINES. NARROW PATHS, STRONG WIND.", T_PEAKS, 3307,
      V(0.42f, 0.54f, 0.72f), V(0.82f, 0.86f, 0.92f), V(0.80f, 0.84f, 0.90f), 1500, 7000, V(0.25f, 0.7f, 0.5f), V(0.92f, 0.94f, 1.0f), 0.5f, 0,
      V(2.2f, 0, -1.4f), 8, 4, 0.7f, true, 6000, 0.6f, V(0.96f, 0.97f, 1.0f), false, V(0, 0, 0), 160,
      V(0.85f, 0.1f, 0.15f), V(0.1f, 0.1f, 0.12f), V(0.2f, 0.25f, 0.3f), V(1.0f, 0.55f, 0.1f), 5100 },
    { "NEON DUSK", "LANTERNS IN THE TREES, THE CITY BELOW.", T_CITY, 9091,
      V(0.07f, 0.06f, 0.22f), V(0.92f, 0.38f, 0.36f), V(0.40f, 0.22f, 0.32f), 1500, 7600, V(-0.75f, 0.1f, 0.3f), V(1.0f, 0.5f, 0.35f), 0.38f, 0.85f,
      V(-1.4f, 0, 1.4f), 8, 4, 0.9f, true, 6500, 0.28f, V(1.0f, 0.7f, 0.75f), false, V(0.12f, 0.12f, 0.22f), 170,
      V(0.6f, 0.2f, 0.95f), V(0.1f, 1.0f, 0.6f), V(0.1f, 1.0f, 0.75f), V(0.95f, 0.2f, 0.85f), 5600 },
    { "BASE CLIFF", "PEAKS, CLIFFS, PLATEAUS AND OPEN WOODS.", T_FARM, 6047,
      V(0.16f, 0.36f, 0.82f), V(0.74f, 0.83f, 0.94f), V(0.70f, 0.79f, 0.90f), 1900, 9200, V(0.4f, 0.75f, 0.4f), V(1.0f, 0.95f, 0.86f), 0.43f, 0,
      V(0.8f, 0, 0.6f), 8, 0, 0.3f, true, 6900, 0.3f, V(1, 1, 1), true, V(0.25f, 0.45f, 0.55f), 170,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(0.95f, 0.9f, 0.8f), V(0.9f, 0.25f, 0.1f), 6000 },
    { "LONG SHELF", "LONG RUNS AT MAX GLIDE. OUTFLY EVERY EDGE OR HIT IT.", T_FARM, 8221,
      V(0.20f, 0.34f, 0.72f), V(0.94f, 0.80f, 0.68f), V(0.82f, 0.76f, 0.76f), 1900, 9200, V(-0.5f, 0.5f, 0.45f), V(1.0f, 0.88f, 0.70f), 0.42f, 0,
      V(0.6f, 0, -0.5f), 8, 0, 0.3f, true, 7400, 0.3f, V(1, 0.95f, 0.9f), true, V(0.25f, 0.42f, 0.52f), 190,
      V(0.1f, 0.6f, 0.65f), V(0.95f, 0.85f, 0.3f), V(0.15f, 0.65f, 0.7f), V(1.0f, 0.85f, 0.25f), 6500, true },
    { "WHITEOUT", "DEEP WINTER. SNOW IN THE AIR, FOG DOWN TO THE VALLEY.", T_PEAKS, 4463,
      V(0.50f, 0.56f, 0.65f), V(0.60f, 0.66f, 0.74f), V(0.57f, 0.63f, 0.71f), 2600, 7000, V(0.35f, 0.6f, 0.45f), V(0.55f, 0.58f, 0.64f), 0.60f, 0,
      V(1.6f, 0, -0.9f), 8, 0, 0.35f, false, 0, 0, V(1, 1, 1), false, V(0, 0, 0), 175,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(0.95f, 0.35f, 0.1f), V(0.95f, 0.9f, 0.8f), 6200, false, 0.0044f, 5200, true },
    { "PLUMB LINE", "STRAIGHT DOWN TO THE FJORD. A GORGE ON THE RIGHT.", T_ISLES, 7013,
      V(0.22f, 0.42f, 0.76f), V(0.78f, 0.86f, 0.93f), V(0.68f, 0.78f, 0.87f), 2400, 11800, V(0.45f, 0.62f, -0.30f), V(1.0f, 0.95f, 0.87f), 0.42f, 0,
      V(0.9f, 0, -0.6f), 8, 0, 0.3f, true, 8900, 0.36f, V(1, 1, 1), true, V(0.10f, 0.34f, 0.46f), 200,
      V(1.0f, 0.45f, 0.1f), V(0.1f, 0.2f, 0.4f), V(0.95f, 0.75f, 0.1f), V(0.12f, 0.2f, 0.45f), 7000, false, 0, 0, false, true },
};
// the same place at night, for the switch in the level select. The mountain and the way the moon stands are those of the day
static Level nightOf(const Level& d) {
    Level n = d; auto dim = [](vec3 c, float k, float sat) { float g = (c.x + c.y + c.z) / 3; return (V(g, g, g) + (c - V(g, g, g)) * sat) * k; };
    n.skyTop = V(0.012f, 0.020f, 0.055f) + dim(d.skyTop, 0.03f, 1); n.skyHor = V(0.045f, 0.080f, 0.170f) + dim(d.skyHor, 0.055f, 1.2f); n.fog = V(0.032f, 0.058f, 0.130f) + dim(d.fog, 0.05f, 1.1f);
    n.sunCol = V(0.30f, 0.41f, 0.64f); n.amb = d.theme == T_PEAKS ? 0.19f : d.theme == T_CITY ? 0.36f : 0.29f; n.night = 1; n.cloudCol = n.fog * 1.3f; n.fogStart = d.fogStart * 0.8f; return n; }
static const int NLEVELS = sizeof g_levels / sizeof g_levels[0];
static const int PLUMB = 8;      // the sheer one
static const char* const PLUMB_NAME[7] = { "STRAIGHT DOWN", "BESIDE THE FALLS", "OVER THE FJORD", "INTO THE GORGE", "DOWN THE CORNER", "DEEP IN THE GORGE", "BEHIND THE BLADE" };
static const char* findName(int zone, int kind) { return zone == PLUMB ? PLUMB_NAME[kind] : zone == 1 && kind == FK_CANYON ? "KING OF THE HILL" : FIND_NAME[kind]; }      // some have a name of their own

// how far down things are, in meters below the edge
static const float WALL = 200, WALL_OUT = 2;        // the sheer part, and how far it leans out over that height
static float cliffHeight(const Level& l) { return l.height > 0 ? l.height : 1850.0f; }
static const float LAST_CLIFF = 400;                         // where the paths end the slope breaks off once more: an opening takes 120 to 190 m, and he needs them under him
static float fullHeight(const Level& l) { return cliffHeight(l) + (l.sheer ? 0 : LAST_CLIFF); }      // from the edge to the valley
static const float FLOOR = 12, TARGET_OUT = 170;    // the valley floor's height, and how far the target is from the foot of the slope
static const int PATHS = 5, LINES = 3;              // paths through the trees. The first three go all the way

struct Building { float x0, z0, x1, z1, top; float gable = 0, cx = 0, cz = 0, ux = 1, uz = 0, hw = 0, hd = 0; };      // with a gable it is a turned house: middle, the way its ridge runs, half its length and width, and top is the eaves
struct Tree { float x, y, z, h, r; int kind, lod; };
struct Crag { float a, b, r, h, slim; };             // a rock standing out of the slope. slim: over 1 it is longer down the slope than across
struct Shelf { float d0, d1, q0, q1; };               // a run flatter than he can fly: from and to, in meters down and in meters out
struct Band { float end, glide; };                   // the tall cliff's steps: down to here the slope glides this

// what a full track from a standing start glides at, by how far he has fallen, every 5 m
struct TrackGlide {
    float g[400];
    TrackGlide(bool suit) {
        Phys P; if (suit) wearSuit(P); Body b; Fly f; memset(&f, 0, sizeof f); f.track = true; b.reset(V(0, 0, 0), V(0, 0, -3), 0); int i = 0;
        while (i < 400) { b.step(P, f, V(0, 0, 0), 1 / 60.0f); while (i < 400 && -b.pos.y > i * 5) g[i++] = len2d(b.vel) / tmax(-b.vel.y, 1.0f); }
    }
    float at(float drop) const { return g[(int)clampf(drop / 5, 0, 399)]; }
};
static float trackGlide(float drop, bool suit = false) { static const TrackGlide T(false), S(true); return (suit ? S : T).at(drop); }      // the mountains are built around the slick one

struct World {
    const std::atomic<bool>* stop = 0; bool off() const { return stop && stop->load(std::memory_order_relaxed); }      // set while it is made in the background: nobody wants it any more, get out quickly. What is there by then is thrown away
    const Level* L; float targetY, topY; std::vector<Building> blds;
    float D_FOOT, D_FLAT, D_LOW;                             // meters below the edge: the valley starts, the slope is 1.5 to 1 from here, the paths stay inside a good track down to here
    float LAST = 0; bool cut = false;                                  // how high the last cliff is, see addLast
    float times; bool tall;                                  // how many times the usual height this one is
    vec3 out, side; float faceYaw, aFoot, aLow, edgeA;      // which way the wall faces, how far out the slope ends and the paths end. edgeA: the target's a
    std::vector<float> dropAt;                               // meters below the edge, every meter out
    std::vector<Tree> trees; std::vector<std::vector<int>> cells; int CX; static const int CZ = 160;
    static constexpr float CELL = 16;
    // only on the tall cliff: its steps, its rocks (and which of them are near, by 64 m out), and for every path the lowest line a track can really fly over all of it
    std::vector<Shelf> shelves; std::vector<Band> bands; std::vector<Crag> crags; std::vector<std::vector<int>> cragAt; std::vector<float> flyY[LINES];

    // ------------------------------------------------------------------ shape
    void toAB(float x, float z, float& a, float& b) const { a = x * out.x + z * out.z + edgeA; b = x * side.x + z * side.z; }
    vec3 at(float a, float b) const { vec3 p = out * (a - edgeA) + side * b; p.y = heightAB(a, b); return p; }
    float rim(float b) const { if (sheer) return sheerRim(b); u32 s = L->seed; float k = smooth(16, 130, fabsf(b)); return k * (70 * (fbm(b / 260, 3.5f, s + 41, 3) - 0.5f) + 9 * (vnoise(b / 17, 8.5f, s + 42) - 0.5f)); }
    float glideAt(float d) const { if (cut) { if (d > lastEdge() + LAST) d -= LAST; else if (d > lastEdge()) return 0.17f; } if (!bands.empty() && d > BAND0 && d < bands.back().end) for (const Band& n : bands) if (d < n.end) return n.glide;
        float g = trackGlide(d) * lerpf(0.76f, 0.79f, L->diff); return lerpf(tmax(g, 0.12f), 1.5f, smooth(D_LOW + 40, D_FLAT, d)); }
    float drop(float q) const { if (q <= 0) return 0; if (q < WALL_OUT) return WALL * q / WALL_OUT; int i = (int)q; if (i + 1 >= (int)dropAt.size()) return topY - targetY; return lerpf(dropAt[i], dropAt[i + 1], q - i); }
    float outAt(float d) const { int lo = 0, hi = (int)dropAt.size() - 1; while (hi - lo > 1) { int m = (lo + hi) / 2; if (dropAt[m] < d) lo = m; else hi = m; } return lo + clampf((d - dropAt[lo]) / tmax(dropAt[hi] - dropAt[lo], 1e-3f), 0, 1); }
    // ------------------------------------------------------------------ the tall cliff is a mountain range of its own
    static constexpr float BAND0 = 520;
    // steep, a cliff to drop off, a plateau flatter than anybody can glide, then an even slope, over and over, never the same size twice
    void makeBands(float k) {   // k: makes everything but the plateaus this much steeper
        bands.clear(); shelves.clear(); if (!tall) return; u32 s = L->seed + 80; float d = BAND0;
        if (L->flat) {   // an edge to drop off, a run that is flatter than he can fly and closes in under him, a lip at its end, then a long one he can just hold, and a short steep part to breathe
            auto add = [&](float n, float r) { if (d + n > D_LOW - 60) return; d += n; bands.push_back({ d, r > 0 ? r * trackGlide(d - n * 0.5f) : 0.17f }); };      // r: times what he glides there. 0: a cliff
            for (int i = 0; d < D_LOW - 200; i++) { auto h = [&](int c) { return hashf(i, c, s); }; bool big = i % 3 == 1; float shelf = big ? 330.0f : lerpf(170, 250, h(1)), over = big ? 1.20f : lerpf(1.20f, 1.32f, h(2)), hold = lerpf(60, 110, h(5));
                add(shelf * (over - 1) + lerpf(26, 40, h(3)), 0); float d0 = d; add(shelf * 0.5f, over); add(shelf * 0.5f, over); add(lerpf(10, 16, h(4)), 2.4f); if (d > d0 + shelf * 0.8f) shelves.push_back({ d0, d, 0, 0 }); add(lerpf(40, 60, h(8)), 0);
                for (int j = 0; j < 4; j++) add(hold, 0.97f * lerpf(k, 1, 0.5f)); add(lerpf(150, 230, h(6)), k * lerpf(0.66f, 0.76f, h(7))); }
            return; }
        for (int i = 0; d < D_LOW - 420; i++) { bool big = i % 3 == 1; auto add = [&](float n, float g) { d += n; bands.push_back({ d, g }); };
            add(lerpf(130, 230, hashf(i, 1, s)) + (i ? 0 : 130), k * lerpf(0.52f, 0.66f, hashf(i, 2, s))); if (!i || big || hashf(i, 3, s) < 0.65f) add(lerpf(38, 75, hashf(i, 4, s)), 0.17f);
            add(big ? 62.0f : lerpf(30, 50, hashf(i, 5, s)), lerpf(2.6f, 3.3f, hashf(i, 6, s))); add(lerpf(110, 270, hashf(i, 7, s)), k * lerpf(0.74f, 0.88f, hashf(i, 8, s))); }
    }
    // the steps do not run level across the mountain: how far out the slope is, as the steps see it
    float stepQ(float a, float b, float q) const { if (!tall || q < 150 || q > aFoot) return q; return q + smooth(150, 500, q) * smooth(0, 500, aFoot - q) * (L->flat ? 130 : 200) * (fbm(a / (L->flat ? 2600 : 800), b / (L->flat ? 260 : 330), L->seed + 72, 2) - 0.5f); }
    // beside every path a ravine is cut through each shelf, on one side: outfly the edge, or lose some way going over there and dive through. How far from the nearest one, and how deep it is there
    float ravine(float a, float b, float sq, float& deep) const { deep = 0; float best = 1e9f; if (fabsf(b) > 620) return best; for (int i = 0; i < (int)shelves.size(); i++) { const Shelf& f = shelves[i]; if (sq < f.q0 - 40 || sq > f.q1 + 90) continue; deep = smooth(f.q0 - 10, f.q0 + 90, sq) * (1 - smooth(f.q1 + 15, f.q1 + 85, sq));
            for (int k = 0; k < LINES; k++) { u32 s = L->seed + 95; float sg = hashf(i, k, s) < 0.5f ? -1.0f : 1.0f; if (k == 1 && i % 2) sg = 1; if (k == 2 && i % 2) sg = -1; best = tmin(best, fabsf(b - pathB(k, a) - sg * lerpf(78, 104, hashf(i, k + 4, s)))); } break; } return best; }
    // 1 in the open woods, where the trees stand far apart and there is no path to keep to
    float openAt(float a, float b) const { if (!tall || sheer) return 0; return smooth(L->flat ? 0.43f : 0.50f, L->flat ? 0.50f : 0.57f, fbm(a / 430, b / 330, L->seed + 71, 2)) * smooth(330, 520, a) * smooth(0, 200, aLow + 100 - a); }
    static float ridge(float v) { return 1 - fabsf(2 * v - 1); }
    float cragHeight(float a, float b) const { int i = (int)floorf(a / 64); if (i < 0 || i >= (int)cragAt.size()) return 0; float h = 0, w = -1;
        for (int k : cragAt[i]) { const Crag& c = crags[k]; float da = (a - c.a) / c.slim, db = b - c.b, d = sqrtf(da * da + db * db) / c.r; if (d > 1.3f) continue; if (w < 0) w = 0.78f + 0.44f * vnoise(a / 15, b / 15, L->seed + 74);
            float t = 1 - d * w; if (t > 0) h = tmax(h, c.h * (0.62f * smooth(0, 0.42f, t) + 0.38f * t)); } return h; }
    float tallHeight(float a, float b, float q) const {
        u32 s = L->seed; float side = fabsf(b), op = side < 950 ? offPath(a, b) : 1000.0f, o = side < 1100 ? openAt(a, b) : 0, env = smooth(120, 420, q) * smooth(120, 800, aFoot - q);
        float r = smooth(0.55f, 1, ridge(fbm(a / 420, b / 200, s + 73, 3))), meadow = L->flat ? 100.0f : 0.0f, n = smooth(meadow, meadow + 95, op) * (165 * r - 30) * (1 - 0.6f * o) + (L->flat ? lerpf(18, 42, smooth(meadow, meadow + 60, op)) : 42.0f) * (fbm(a / 110, b / 80, s + 11, 3) - 0.5f) * smooth(0, 30, op) - 7 * (1 - smooth(-6, 14, op)) * (1 - o);
        float far1 = smooth(520, 1500, side); if (far1 > 0) { float r2 = ridge(fbm(a / 900, b / 700, s + 75, 4)); n += far1 * (620 * r2 * r2 - 150); }      // the neighbors: whole mountains
        n += cragHeight(a, b) * smooth(5, 15, op + 17);      // a rock may stand in half of a path, never in all of it
        float sq = stepQ(a, b, q); if (L->flat) { float deep, d = ravine(a, b, sq, deep), in = deep * (1 - smooth(20, 46, d)); n = lerpf(n, n * 0.25f - 48, in); }
        return topY - drop(sq) + n * env; }
    void makeCrags() {
        crags.clear(); cragAt.clear(); if (!tall) return; u32 s = L->seed + 90; int n = 0;
        for (int k = 0; k < PATHS; k++) for (float a = 430 + 90 * hashf(k, 0, s); a < aLow - 100; a += (250 + 270 * hashf(++n, 1, s)) * (L->flat ? 2.2f : 1.0f)) {      // on the inside of the bends, so the path has to go around them
            if (!pathOn(k, a)) continue; float b = pathB(k, a), sg = pathB(k, a + 60) + pathB(k, a - 60) - 2 * b > 0 ? 1.0f : -1.0f; bool gap = !L->flat && hashf(n, 2, s) < 0.28f;
            for (int j = 0; j < (gap ? 2 : 1); j++) { float r = lerpf(34, 64, hashf(n, 3 + j, s)), h = lerpf(50, 125, hashf(n, 5 + j, s)) * (L->flat ? 0.8f : 1.0f); if (L->flat) { float deep, ca = a + 20 * j, cb = b + (j ? -sg : sg) * (r * 0.72f + 7); if (ravine(ca, cb, ca, deep) < r + 45) continue; } crags.push_back({ a + 20 * j, b + (j ? -sg : sg) * (r * 0.72f + (gap ? 13 : 7)), r, h, lerpf(0.8f, 1.7f, hashf(n, 7 + j, s)) }); } }
        for (int i = 0; i < 150; i++) { float a = lerpf(330, aLow, hashf(i, 11, s)), b = (hashf(i, 12, s) - 0.5f) * 1900, r = lerpf(40, 130, hashf(i, 13, s) * hashf(i, 14, s)), h = r * lerpf(1.2f, 2.1f, hashf(i, 15, s)); if (offPath(a, b) > r * 0.6f + (L->flat ? 75 : 0)) crags.push_back({ a, b, r, h, lerpf(0.7f, 1.8f, hashf(i, 16, s)) }); }
        cragAt.resize((int)(aFoot / 64) + 2); for (int k = 0; k < (int)crags.size(); k++) { const Crag& c = crags[k]; float w = c.r * c.slim * 1.3f; for (int i = tmax((int)floorf((c.a - w) / 64), 0); i <= tmin((int)floorf((c.a + w) / 64), (int)cragAt.size() - 1); i++) cragAt[i].push_back(k); }
    }
    // the line to fly: as low as it can be and still clear every plateau further down. It is found from the bottom up, because the height for a plateau has to be saved long before it
    bool makeFly() {   // false: too much to ask of him
        for (int k = 0; k < LINES; k++) flyY[k].clear(); if (!tall) return true; bool fine = true; int n = (int)aFoot; float end = D_LOW - 20;
        for (int k = 0; k < LINES; k++) { std::vector<float>& F = flyY[k]; F.resize(n + 1); std::vector<float> G(n + 1);
            for (int i = 0; i <= n; i++) { float a = (float)i, b = pathB(k, a), y = heightAB(a, b); G[i] = y; if (i > 60) y = tmax(y, tmax(heightAB(a, b - 9), heightAB(a, b + 9)) - 3); float d = topY - y; F[i] = y + (L->flat ? 18 : 26) + 38 * (1 - smooth(430, 700, d)) + 52 * smooth(end - 252, end, d); }
            for (int i = tmin((int)outAt(D_LOW + 60), n - 1); i >= 120; i--) F[i] = tmax(F[i], F[i + 1] + 1 / tmax((L->flat ? 0.92f : 0.93f) * trackGlide(topY - F[i + 1]), 0.35f));
            for (int i = 150; i <= n; i++) F[i] = tmax(F[i], F[i - 1] - 1 / 0.38f);
            for (int p = 0; p < 2; p++) { std::vector<float> S = F; for (int i = 140; i < n - 20; i++) { float t = 0; for (int j = -20; j <= 20; j++) t += S[i + j]; F[i] = t / 41; } }
            if (L->flat) for (int p = 0; p < 2; p++) { std::vector<float> S(n + 1, 0.0f); for (int i = 140; i < n - 20; i++) { float t = 0; for (int j = -14; j <= 14; j++) t = tmax(t, G[i + j] + 14 - F[i + j]); S[i] = t; } for (int i = 160; i < n - 40; i++) { float t = 0; for (int j = -12; j <= 12; j++) t += S[i + j]; F[i] += t / 25; } }      // the smoothing must not cut the edges off
            // what is left of a perfect track from the edge, and how high the line has to hang over the ground
            float y = topY, spare = 1e9f, high = 0, low = 1e9f, mean = 0; int at0 = 0, atH = 0; for (int i = 4; i < (int)aLow; i++) { y -= 1 / tmax(trackGlide(topY - y), 0.02f); if (i > 120 && y - F[i] < spare) { spare = y - F[i]; at0 = i; } if (i > 400) { if (F[i] - G[i] > high) { high = F[i] - G[i]; atH = i; } mean += (F[i] - G[i]) / (aLow - 400); low = tmin(low, F[i] - G[i]); } }
            LOG("  path %d: a perfect track has %.0f m to spare where it is tightest, %d m out; the line hangs %.0f to %.0f m over the ground (highest %d m out), %.0f on average", k, spare, at0, low, high, atH, mean); if (spare < (L->flat ? 28 : 40)) fine = false;
            { int hold = 0, c = 0, run = 0, most = 0; for (int i = 420; i < (int)aLow - 20; i++) { bool hard = F[i] - G[i] < 45 && 20 / tmax(F[i] - F[i + 20], 0.01f) > 0.92f * trackGlide(topY - F[i]); c++; hold += hard; run = hard ? run + 1 : 0; most = tmax(most, run); } LOG("    close to the ground at full glide for %d%% of it, %d m in one go at most", hold * 100 / tmax(c, 1), most); } }
        return fine;
    }
    float flyAt(int k, float a) const { const std::vector<float>& F = flyY[k]; float x = clampf(a, 0, (float)F.size() - 1.01f); int i = (int)x; return lerpf(F[i], F[i + 1], x - i); }
    // the paths: they start together under the wall and fan out. 0 winds down the middle, 1 left, 2 right, 3 cuts across from 1 to 0, 4 leaves 2
    float pathB(int k, float a) const {
        if (sheer) return (k == 0 ? 0.0f : k == 1 ? -0.35f : 0.35f) * a;
        u32 s = L->seed; float u = clampf(a / aLow, 0, 1.3f), c = tmin(u, 1.0f), still = smooth(0, 0.25f, u) * (1 - smooth(0.85f, 1.1f, u)), w = lerpf(3, 9, L->diff) * (tall ? 4.6f : 1.0f), fan = tall ? 1.9f : 1.0f;
        if (k == 0) return still * 1.6f * w * sinf(u * 8.2f * times + hashf(1, 0, s) * 6.28f);
        if (k == 1 || k == 2) return (k == 1 ? -1.0f : 1.0f) * fan * lerpf(140, 200, hashf(2, k, s)) * sinf(c * PI / 2) + still * w * sinf(u * 8.6f * times + hashf(1, k, s) * 6.28f);
        if (k == 3) return lerpf(pathB(1, a), pathB(0, a), smooth(0.32f, 0.8f, u));
        return pathB(2, a) + 130 * smooth(0.35f, 1.05f, u);
    }
    // which season it is there: the zones with a look of their own keep it all the way. Over the farms a tall cliff starts in the snow, comes down through green conifers and autumn and ends in its own theme
    int themeAt(float a, float b, float h) const { if (!tall || L->theme != T_FARM) return L->theme; float d = topY - h + 900 * (fbm(a / 260, b / 230, L->seed + 61, 3) - 0.5f); return d < 1500 ? T_PEAKS : d < 2750 ? T_ISLES : d < 4200 ? T_MESA : L->theme; }
    bool pathOn(int k, float a) const { float u = a / aLow; return k < LINES ? a > 45 : k == 3 ? u > 0.32f && u < 0.8f : u > 0.35f; }
    float pathHalf(int k) const { return (k < LINES ? 1.0f : 0.8f) * lerpf(19, 13, L->diff); }
    // how far outside the nearest path, 0 or less on one
    float offPath(float a, float b) const { if (sheer) return 1000; float best = 1e9f; for (int k = 0; k < PATHS; k++) if (pathOn(k, a)) best = tmin(best, fabsf(b - pathB(k, a)) * 0.95f - pathHalf(k)); if (L->flat && best > 0 && !shelves.empty()) { float deep, d = ravine(a, b, stepQ(a, b, a - rim(b)), deep); if (deep > 0.15f) best = tmin(best, d - 24); } return best; }
#include "finds.inc"
#include "sheer.inc"
    float shapeAB(float a, float b) const { float h = bareAB(a, b), q; if (feats.empty()) return h; q = a - rim(b); return q > 40 && q < aFoot ? carved(a, b, h) : h; }
    float bareAB(float a, float b) const {      // what the mountain is made from
        float q = a - rim(b); u32 s = L->seed;
        if (q <= 0) { float r = -q; return topY + r * 0.04f + 150 * smooth(30, 900, r) * fbm(a / 330, b / 330, s + 3, 4); }
        if (q < WALL_OUT) return topY - drop(q);
        float x = q - aFoot;
        if (x < 0 && tall) return tallHeight(a, b, q);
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
    // the ground as it is drawn: a grid of heights with straight triangles between them. Everything that touches the ground asks this and not the shape
    // it was made from, because beside a steep rock the two are meters apart
    std::vector<float> gA, gB, gR, gH; int nGround = 0, nForest = 0;      // gA: rows, meters out from the rim. gB: columns. gR: the rim at every column
    void makeGrid() {
        std::vector<float> A, B; gH.clear();
        for (float q : { -4200.0f, -3000.0f, -2200.0f, -1600.0f, -1200.0f, -900.0f, -700.0f, -550.0f, -430.0f, -330.0f, -250.0f, -190.0f, -140.0f, -100.0f, -70.0f, -45.0f, -25.0f, -12.0f, -5.0f, 0.0f }) { if (tall && q == 0) A.push_back(-0.3f); A.push_back(q); }      // the tall cliff has a worn lip, he stands on it
        for (int i = 1; i <= 10; i++) A.push_back(WALL_OUT * i / 10);
        float q = WALL_OUT; while (q < aFoot - 6) { q += q < 60 ? 4.0f : q < 200 ? 6.0f : 9.0f; A.push_back(tmin(q, aFoot)); }
        if (A.back() < aFoot) A.push_back(aFoot); q = aFoot; while (q < aFoot + 1000) A.push_back(q += 20); while (q < aFoot + 7500) A.push_back(q += 110);
        for (float b = 0, s = 7; b < (tall ? 9500 : 5600); b += s) { if (b > 660) s *= tall ? 1.10f : 1.12f; B.push_back(b); if (b > 0) B.push_back(-b); } std::sort(B.begin(), B.end());
        gA = A; gB = B; int nx = (int)A.size(), nz = (int)B.size(); gR.resize(nz); std::vector<float> h(nx * nz);
        for (int j = 0; j < nz; j++) { gR[j] = rim(B[j]); for (int i = 0; i < nx; i++) h[j * nx + i] = shapeAB(A[i] + gR[j] + (A[i] == 0 ? -1e-3f : 0), B[j]); }
        gH.swap(h);
    }
    float heightAB(float a, float b) const {
        if (sheer) return sheerHeight(a, b);
        if (gH.empty() || !(b > gB.front() && b < gB.back())) return shapeAB(a, b);
        int nx = (int)gA.size(), j = (int)(std::upper_bound(gB.begin(), gB.end(), b) - gB.begin()) - 1; float t = (b - gB[j]) / (gB[j + 1] - gB[j]), q = a - lerpf(gR[j], gR[j + 1], t); if (!(q > gA.front() && q < gA.back())) return shapeAB(a, b);
        int i = (int)(std::upper_bound(gA.begin(), gA.end(), q) - gA.begin()) - 1; float u = (q - gA[i]) / (gA[i + 1] - gA[i]); const float* h = &gH[j * nx + i]; float h0 = h[0], h1 = h[1], h2 = h[nx + 1], h3 = h[nx];
        return u >= t ? h0 + u * (h1 - h0) + t * (h2 - h1) : h0 + t * (h3 - h0) + u * (h2 - h3);
    }
    float terrain(float x, float z) const { float a, b; toAB(x, z, a, b); return heightAB(a, b); }
    // what you land on: terrain, roofs, or the sea
    float ground(float x, float z, bool* water = 0, bool* roof = 0) const {
        float h = terrain(x, z); if (water) *water = false; if (roof) *roof = false;
        if (L->water && h < 0) { h = 0; if (water) *water = true; }
        for (const Building& b : blds) if (x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1) { float top = b.top;
            if (b.gable > 0) { float dx = x - b.cx, dz = z - b.cz, l = fabsf(dx * b.ux + dz * b.uz), w = fabsf(dz * b.ux - dx * b.uz); if (l > b.hw || w > b.hd) continue; top += b.gable * (1 - w / b.hd); }
            if (top > h) { h = top; if (roof) *roof = true; } }
        return h;
    }
    // how wide a tree is at k of its height, the same shapes as tree() draws
    static float treeWidth(const Tree& t, float k) {
        if (t.kind == 3) return (t.h * 0.03f + 0.25f) * (1 - k); float trunk = t.lod < 2 ? (t.h * 0.035f + 0.2f) * tmax(1 - k * 2, 0.0f) : 0, w = 0;
        if (t.kind == 1) { if (t.lod == 2) w = k < 0.08f ? 0 : (1 - k) / 0.92f; else { int n = t.lod ? 2 : 3; for (int i = 0; i < n; i++) { float f = i / (float)n, y = 0.12f + 0.8f * f, hh = (1 - y) * (i == n - 1 ? 1.0f : 0.62f), x = (k - y) / hh; if (x >= 0 && x <= 1) w = tmax(w, (1 - 0.72f * f) * (1 - x)); } } }
        else if (t.lod == 2) w = k < 0.15f ? 0 : (1 - k) / 0.85f;
        else { static const float Y[5] = { 0.20f, 0.38f, 0.62f, 0.85f, 1.0f }, W[5] = { 0.42f, 0.95f, 1.0f, 0.62f, 0 }; for (int i = 0; i < 4; i++) if (k >= Y[i] && k <= Y[i + 1]) w = lerpf(W[i], W[i + 1], (k - Y[i]) / (Y[i + 1] - Y[i])); }
        return tmax(trunk, w * t.r * 0.86f); }      // the crowns have corners
    bool hitTree(vec3 p, float pad) const { return treeAt(p, pad) != 0; }
    const Tree* treeAt(vec3 p, float pad) const {
        for (const Rock& r : rocks) { vec3 d = p - r.p; float l = r.r * 0.96f + pad; if (dot(d, d) < l * l) { rockT = { r.p.x, r.p.y - r.r, r.p.z, r.r * 2, r.r, 9, 0 }; lastRock = true; return &rockT; } } lastRock = false;      // the arches count as very fat trees
        float a, b; toAB(p.x, p.z, a, b); int i = (int)floorf((a + 200) / CELL), j = (int)floorf(b / CELL) + CZ / 2;
        for (int jj = tmax(j - 1, 0); jj <= tmin(j + 1, CZ - 1); jj++) for (int ii = tmax(i - 1, 0); ii <= tmin(i + 1, CX - 1); ii++) for (int t : cells[jj * CX + ii]) {
            const Tree& tr = trees[t]; float k = (p.y - tr.y) / tr.h; if (k < 0 || k > 1) continue; float dx = p.x - tr.x, dz = p.z - tr.z, r = treeWidth(tr, k); if (r <= 0) continue; r += pad; if (dx * dx + dz * dz < r * r) return &tr; }
        return 0;
    }

    void init(const Level* lv) {
        L = lv; if (salt < 0) salt = saltOf((int)(lv - g_levels)); blds.clear(); finds.clear(); feats.clear(); rocks.clear(); D_FOOT = cliffHeight(*L); D_FLAT = D_FOOT - 200; D_LOW = D_FOOT - 500; LAST = L->sheer ? 0 : LAST_CLIFF; times = D_FOOT / 1850; tall = times > 1.01f; targetY = FLOOR; topY = FLOOR + D_FOOT + LAST;
        sheer = L->sheer; faceYaw = yawOf(flat(L->sun)) + (hashf(1, 2, L->seed) < 0.5f ? 0.6f : -0.6f); out = dirFrom(faceYaw, 0); side = V(-out.z, 0, out.x);      // the wall is in the sun
        if (sheer) { initSheer(); return; } gX.clear();
        for (int again = 0; again < 14 && !off(); again++) {   // the tall cliff gets a little steeper until every path can be flown with height to spare
        gH.clear(); crags.clear(); cragAt.clear(); makeBands(1 - 0.03f * again); cut = false; dropAt.clear(); float d = 0; for (int q = 0; d < D_FOOT; q++) { d = q <= (int)WALL_OUT ? WALL * q / WALL_OUT : d + 1 / glideAt(d); dropAt.push_back(tmin(d, D_FOOT)); }
        if (tall) { std::vector<float> S = dropAt; for (int i = 200; i + 5 < (int)S.size(); i++) { float t = 0; for (int j = -4; j <= 4; j++) t += S[i + j]; dropAt[i] = t / 9; } }      // round off the edges of the steps
        addLast(); aFoot = (float)dropAt.size() - 1; aLow = outAt(D_LOW); for (Shelf& f : shelves) { f.q0 = outAt(f.d0); f.q1 = outAt(f.d1); } edgeA = aFoot + TARGET_OUT; CX = (int)((aFoot + 1200) / CELL) + 1; makeCrags(); makeGrid(); if (makeFly()) break; }
        placeFinds(); D_FOOT += LAST;
    }
    // everything down to the end of the paths stays as it was. There it goes straight down for LAST meters, and what is left of the slope is laid out over what is left of the way
    void addLast() {
        cut = true; const int n = (int)dropAt.size(), q0 = (int)outAt(lastEdge()); const float w = LAST * 0.17f, d0 = dropAt[q0]; const std::vector<float> S = dropAt;
        for (int q = q0 + 1; q < n; q++) { const float x = (float)(q - q0); if (x <= w) { dropAt[q] = d0 + LAST * x / w; continue; } const float p = q0 + (x - w) / (n - 1 - q0 - w) * (n - 1 - q0); const int i = tmin((int)p, n - 2); dropAt[q] = LAST + lerpf(S[i], S[i + 1], p - i); } }
    float lastEdge() const { return D_LOW + 60; }      // meters down: where the last cliff starts

    // ------------------------------------------------------------------ colors
    vec3 rockCol() const { static const vec3 C[5] = { { 0.55f, 0.53f, 0.5f }, { 0.70f, 0.34f, 0.21f }, { 0.46f, 0.46f, 0.46f }, { 0.44f, 0.46f, 0.53f }, { 0.36f, 0.31f, 0.42f } }; return C[L->theme]; }
    vec3 rockAt(int T, float a, float b, float h) const { static const vec3 C[5] = { { 0.57f, 0.52f, 0.45f }, { 0.66f, 0.35f, 0.23f }, { 0.47f, 0.48f, 0.45f }, { 0.45f, 0.47f, 0.54f }, { 0.36f, 0.31f, 0.42f } }; return C[T] * (0.72f + 0.42f * vnoise(h / 6.5f, (a + b) / 120, L->seed + 76)); }      // in layers
    void groundLook(float a, float b, float x, float z, float h, float ny, vec3& c, int& m) const {
        if (sheer) { sheerLook(a, b, h, ny, c, m); return; }
        u32 s = L->seed; int T = themeAt(a, b, h); float q = a - rim(b), v = vnoise(a / 45, b / 45, s + 8);
        static const vec3 WOOD[5] = { { 0.22f, 0.34f, 0.15f }, { 0.46f, 0.30f, 0.15f }, { 0.20f, 0.38f, 0.18f }, { 0.60f, 0.67f, 0.78f }, { 0.20f, 0.24f, 0.24f } };
        static const vec3 PATH[5] = { { 0.55f, 0.61f, 0.31f }, { 0.80f, 0.60f, 0.38f }, { 0.50f, 0.62f, 0.33f }, { 0.96f, 0.97f, 1.0f }, { 0.50f, 0.42f, 0.44f } };
        static const vec3 LAWN[5] = { { 0.42f, 0.62f, 0.26f }, { 0.76f, 0.58f, 0.30f }, { 0.40f, 0.64f, 0.28f }, { 0.90f, 0.93f, 0.98f }, { 0.28f, 0.40f, 0.28f } };
        int soft = T == T_PEAKS ? M_SNOW : M_GRASS;
        if (q <= 0) { c = mix(LAWN[T], WOOD[T], v); m = soft; if (q > -7) { c = rockCol(); m = M_ROCK; } return; }
        if (q < aFoot) {
            float d = drop(q); if (d <= WALL + 4) { c = rockCol() * (0.88f + 0.2f * vnoise(b / 13, h / 60, s + 9)); m = M_ROCK; return; }
            if (!feats.empty() && ny < 0.86f && rockiness(a, b) > 0.2f) { c = rockAt(T, a, b, h); m = M_ROCK; return; }
            float o = openAt(a, b); if (tall && ny < (T == T_PEAKS ? 0.40f : 0.36f) + 0.08f * v) { c = rockAt(T, a, b, h); m = M_ROCK; return; }
            float op = offPath(a, b) + 60 * o + 7 * (vnoise(a / 11, b / 11, s + 12) - 0.6f); if (op < 0) { c = (tall && T == T_ISLES ? V(0.47f, 0.53f, 0.30f) : PATH[T]) * (0.86f + 0.16f * vnoise(a / 9, b / 6, s + 13) + 0.06f * v) * (op > -5 ? 0.86f : 1.0f); m = T == T_MESA ? M_SAND : soft; return; }
            if (ny < 0.33f + 0.14f * v) { c = rockCol() * (0.8f + 0.25f * v); m = M_ROCK; return; }
            c = mix(mix(WOOD[T], WOOD[T] * 0.8f, v), LAWN[T], tmax(smooth(D_LOW, D_FLAT, d) * 0.7f, o * 0.85f)); m = soft;
            if (tall) { float p = fbm(a / 38, b / 38, s + 77, 2); if (T == T_ISLES) c = mix(c, V(0.34f, 0.41f, 0.22f), 0.65f); if (T == T_ISLES && p > lerpf(0.60f, 0.80f, smooth(1500, 2500, topY - h))) { c = V(0.78f, 0.83f, 0.88f); m = M_SNOW; } else if (T != T_PEAKS && p < 0.33f) { c = rockAt(T, a, b, h) * 1.05f; m = M_ROCK; } else if (T == T_FARM) c = mix(mix(c, V(0.33f, 0.42f, 0.19f), 0.35f), V(0.58f, 0.56f, 0.28f), 0.65f * smooth(0.50f, 0.70f, p)); }      // old snow, scree, dry grass
            return;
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
        const std::vector<float>& A = gA; const std::vector<float>& B = gB; int nx = (int)A.size(), nz = (int)B.size(); std::vector<vec3> P(nx * nz), N(nx * nz);
        for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { P[j * nx + i] = out * (A[i] + gR[j] - edgeA) + side * B[j]; P[j * nx + i].y = gH[j * nx + i]; }
        for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { vec3 du = P[j * nx + tmin(i + 1, nx - 1)] - P[j * nx + tmax(i - 1, 0)], dv = P[tmin(j + 1, nz - 1) * nx + i] - P[tmax(j - 1, 0) * nx + i]; vec3 n = norm(cross(dv, du)); N[j * nx + i] = n.y < 0 ? -n : n; }
        for (int j = 0; j + 1 < nz; j++) for (int i = 0; i + 1 < nx; i++) {
            int k0 = j * nx + i, k1 = k0 + 1, k2 = k1 + nx, k3 = k0 + nx; if (L->water && tmax(tmax(P[k0].y, P[k1].y), tmax(P[k2].y, P[k3].y)) < -1) continue;
            vec3 c = (P[k0] + P[k1] + P[k2] + P[k3]) * 0.25f; float a, b; toAB(c.x, c.z, a, b); vec3 n = norm(cross(P[k3] - P[k0], P[k1] - P[k0])); vec3 col; int mat;
            if (A[i] >= 0 && A[i] < WALL_OUT) { float v = hashf(i, j / 2, L->seed + 9); col = rockCol() * (0.82f + 0.3f * v); mat = M_ROCK; } else groundLook(a, b, c.x, c.z, c.y, fabsf(n.y), col, mat);
            bool lip = tall && A[i] >= 0 && A[i] < WALL_OUT; vec3 flatN = dot(n, out) < 0 ? -n : n; if (tall && A[i + 1] == 0) col = rockCol() * 1.45f;      // a hard edge: the top is lit as the top, the wall as the wall
            bool fields = mat == M_ROWSU || mat == M_ROWSV; float v0 = (A[i] + drop(A[i])) * 0.5f, v1 = (A[i + 1] + drop(A[i + 1])) * 0.5f, u0 = B[j] * 0.5f, u1 = B[j + 1] * 0.5f;
            auto put = [&](int k, float u, float v) { if (fields) { u = P[k].x * 0.5f; v = P[k].z * 0.5f; } M.vert(P[k], u, v, col, mat, lip ? flatN : tall && (k == k1 || k == k2) && A[i + 1] == 0 ? V(0, 1, 0) : N[k]); };
            put(k0, u0, v0); put(k1, u0, v1); put(k2, u1, v1); put(k0, u0, v0); put(k2, u1, v1); put(k3, u1, v0);
        }
    }
    // kind 0: a round crown. 1: a pine. 2: a bush. 3: a dead tree. 4: a birch. lod 0 up close, 2 far away
    void tree(Mesh& M, vec3 p, int kind, float H, float R, vec3 g, u32 h, int lod) {
        float rot = (h & 255) / 40.0f; vec3 bark = L->theme == T_MESA ? V(0.36f, 0.24f, 0.16f) : V(0.28f, 0.2f, 0.14f); float ta, tb; toAB(p.x, p.z, ta, tb); bool snow = themeAt(ta, tb, p.y) == T_PEAKS;
        if (kind == 2) { M.cone(p - V(0, 0.4f, 0), R, H + 0.4f, 5, g, M_LEAVES, rot); if (lod == 0) M.cone(p + V(cosf(rot) * R * 0.7f, -0.4f, sinf(rot) * R * 0.7f), R * 0.7f, H * 0.75f, 5, g * 0.88f, M_LEAVES, rot + 1); return; }
        if (kind == 3) { vec3 gray = V(0.50f, 0.46f, 0.41f); M.cone(p - V(0, 2, 0), H * 0.03f + 0.25f, H + 2, 4, gray, M_FLAT, rot); if (lod < 2) for (int i = 0; i < 5; i++) { float an = rot + i * 2.4f, y = H * (0.35f + 0.12f * i); vec3 q = p + V(0, y, 0); M.stick(q, q + V(cosf(an), 0.45f, sinf(an)) * (H * (0.20f - 0.025f * i)), 0.10f, gray * 0.9f, M_FLAT); } return; }
        if (kind == 4) { bark = V(0.90f, 0.89f, 0.84f); kind = 0; }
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
            for (float b = -hi; b < hi && !off(); b += st) for (float a = -700; a < aFoot + 900; a += st) {
                int ci = (int)((a + 700) / st + 0.5f), cj = (int)((b + hi) / st + 0.5f); bool bush = false; float open = 0; int ia = (int)floorf(a), ib = (int)floorf(b); u32 h = hash2(ia, ib, s + 21); float aa = a + ((h & 255) / 255.0f - 0.5f) * st * 0.85f, bb = b + ((h >> 8 & 255) / 255.0f - 0.5f) * st * 0.85f; if (fabsf(bb) < lo || fabsf(bb) >= hi) continue;
                float q = aa - rim(bb), chance, clump = fbm(aa / 120, bb / 120, s + 22, 2), dt = sqrtf((aa - edgeA) * (aa - edgeA) + bb * bb), offp = 1e9f, slope = 0;
                if (q < 0) { if (q > -9 || (fabsf(bb) < 26 && q > -110)) continue; chance = 0.25f + clump * 0.9f; }
                else if (q < 34) continue;
                else if (q < aFoot) {
                    float d = drop(q), g = glideAt(d); slope = g / sqrtf(1 + g * g); offp = offPath(aa, bb); if (offp < 5 && !tall) continue; chance = smooth(0.22f, 0.40f, slope) * (0.5f + clump * 0.8f); if (offp < 26) chance = tmax(chance, smooth(0.2f, 0.36f, slope) * 0.95f);      // the paths have clean walls
                    if (tall) {   // by how steep it really is there. In the open woods one tree every thirty meters or so, wide enough to fly through, and bushes under them
                        open = openAt(aa, bb); float h0 = shapeAB(aa, bb), ga = (shapeAB(aa + 5, bb) - h0) / 5, gb = (shapeAB(aa, bb + 5) - h0) / 5, ny = 1 / sqrtf(1 + ga * ga + gb * gb), hold = smooth(0.33f, 0.46f, ny);
                        if (open > 0.5f && st < 20) { if (offp < -3) continue; bush = ci % 3 || cj % 3; chance = bush ? 0.10f : 0.8f * smooth(0.36f, 0.46f, ny); } else { if (offp < 5) continue; chance = hold * (0.45f + 1.1f * clump) * (1 - 0.7f * open); if (offp < 26) chance = tmax(chance, hold * 0.9f); } }
                    chance *= 1 - 0.72f * smooth(D_LOW + 40, D_FLAT, d) * smooth(-20, 60, offp + 40 * clump); if (dt < 130) continue; }
                else { if (dt < 150 || q > aFoot + 850) continue; if (T == T_CITY && dt > 330) continue; chance = clump > 0.58f ? 0.5f : 0.03f; }
                const int grow = q > 0 && q < aFoot && fabsf(bb) < 900 ? growth(aa, bb) : 0; if (grow == 1) continue; if (grow == 2 && st < 20 && offp > 5) { chance = 0.95f; bush = false; }      // see finds.inc
                if ((h >> 16 & 1023) / 1023.0f > chance) continue;
                vec3 p = at(aa, bb); if (p.y < 3) continue; int Z = themeAt(aa, bb, p.y); u32 h2 = hash2(ib, ia, s + 23); float k = (h2 & 255) / 255.0f, big = (h2 >> 8 & 255) / 255.0f;
                bool leaf = (h2 >> 16 & 255) / 255.0f < LEAFY[Z] * (q > 0 && q < aFoot * 0.4f && Z != T_MESA ? 0.3f : 1.0f); float H = (leaf ? lerpf(12, 20, big) : lerpf(15, 28, big)) * (q < 0 ? 0.75f : 1), R = H * (leaf ? 0.36f : 0.21f); int lod = fabsf(bb) < 300 && q > 0 && q < aFoot ? 0 : fabsf(bb) < 800 ? 1 : 2; if (tall && q > 0) lod = offp < 40 ? 0 : offp < 120 ? 1 : 2; if (grow == 2) { lod = 0; H = tmax(H, lerpf(19, 27, big)); R = H * (leaf ? 0.30f : 0.21f); }
                int shape = leaf ? 0 : 1;
                if (tall) {   // what grows depends on the height: dwarf pines and dead wood in the snow, tall spruce with golden larches, autumn with birches, then broad trees and poplars
                    float r = (h2 >> 16 & 255) / 255.0f, deep = topY - p.y; int kind = 1; vec3 g = mix(PINE[Z][0], PINE[Z][1], k); auto round = [&](int kk, float lo1, float hi1, float wide) { kind = kk; H = lerpf(lo1, hi1, big); R = H * wide; g = LEAF[Z][(h2 >> 24) % 3] * (0.85f + 0.25f * k); };
                    H = lerpf(15, 28, big); R = H * 0.21f;
                    if (Z == T_PEAKS) { float dwarf = lerpf(0.42f, 0.9f, smooth(500, 1400, deep)); H *= dwarf; R *= dwarf * 1.1f; if (r < 0.10f) kind = 3; }
                    else if (Z == T_ISLES) { H *= 1.12f; if (r < 0.22f) g = mix(V(0.78f, 0.60f, 0.16f), V(0.62f, 0.58f, 0.18f), k); else if (r < 0.27f) kind = 3; else if (r < 0.36f) round(0, 9, 14, 0.36f); }
                    else if (Z == T_MESA) { if (r < 0.52f) round(0, 12, 20, 0.36f); else if (r < 0.80f) { round(4, 14, 21, 0.21f); g = mix(V(0.95f, 0.78f, 0.22f), V(0.86f, 0.62f, 0.14f), k); } else if (r < 0.83f) kind = 3; }
                    else { if (r < 0.50f) round(0, 13, 23, 0.40f); else if (r < 0.64f) round(0, 20, 29, 0.14f); else if (r < 0.72f) round(4, 13, 19, 0.22f); }
                    if (grow == 2) { if (kind == 3) kind = 1; H = tmax(H, lerpf(20, 27, big)); R = H * 0.2f; }
                    if (kind == 3) { H *= 0.7f; R = H * 0.07f; }
                    if (bush) { kind = 2; H = lerpf(1.2f, 2.8f, big); R = H * 0.95f; if (Z != T_MESA) g = mix(PINE[Z][1], V(0.40f, 0.50f, 0.20f), k * 0.7f); if (L->snow) g = mix(V(0.74f, 0.80f, 0.88f), V(0.90f, 0.93f, 1.0f), k); }
                    tree(M, p, kind, H, R, g, h2, lod); if (bush) continue; shape = kind; }
                else
                tree(M, p, leaf ? 0 : 1, H, R, leaf ? LEAF[Z][(h2 >> 24) % 3] * (0.85f + 0.25f * k) : mix(PINE[Z][0], PINE[Z][1], k), h2, lod);
                Tree t = { p.x, p.y, p.z, H, R, shape, lod }; int i = (int)floorf((aa + 200) / CELL), j = (int)floorf(bb / CELL) + CZ / 2; if (i >= 0 && j >= 0 && i < CX && j < CZ) { cells[j * CX + i].push_back((int)trees.size()); trees.push_back(t); }
            }
        };
        plant(10.5f, 0, 700); plant(24, 700, 2600);
        // poles along the paths, lanterns at dusk
        for (int k = 0; k < PATHS; k++) for (float a = 70; a < aFoot - 40; a += 34) for (int sg = -1; sg <= 1; sg += 2) {
            if (!pathOn(k, a) || openAt(a, pathB(k, a)) > 0.2f) continue; float b = pathB(k, a) + sg * (pathHalf(k) + 2.5f); if (offPath(a, b) < 0.5f) continue; vec3 p = at(a, b); vec3 col = k == 0 ? V(1, 0.75f, 0.1f) : k == 1 ? V(0.2f, 0.7f, 1) : k == 2 ? V(1, 0.25f, 0.15f) : V(0.95f, 0.95f, 0.95f);
            if (T == T_CITY) { M.stick(p - V(0, 1, 0), p + V(0, 5, 0), 0.12f, V(0.2f, 0.16f, 0.2f), M_FLAT); M.aabb(p + V(-0.7f, 4.6f, -0.7f), p + V(0.7f, 6.2f, 0.7f), k < LINES ? mix(col, V(1, 0.85f, 0.5f), 0.4f) : V(1, 0.8f, 0.45f), M_FLAT | M_UNLIT); }
            else { M.stick(p - V(0, 1, 0), p + V(0, 4, 0), 0.14f, V(0.9f, 0.9f, 0.88f), M_FLAT); M.stick(p + V(0, 2.6f, 0), p + V(0, 4.2f, 0), 0.3f, col, M_GLOW); }
        }
        if (tall) for (int i = 0; i < 2600; i++) {   // and all the way down
            float a = lerpf(250, aFoot, hashf(i, 1, s + 33)), b = (hashf(i, 2, s + 33) - 0.5f) * 1100; if (offPath(a, b) < 4 || growth(a, b) == 1) continue; vec3 p = at(a, b); float r = 1.0f + 5 * hashf(i, 3, s + 33) * hashf(i, 4, s + 33), w = hashf(i, 5, s + 33) * 6;
            M.box(p, V(cosf(w), 0.3f, sinf(w)) * r, V(-0.25f, 0.9f, 0.1f) * (r * 0.75f), V(-sinf(w), 0.1f, cosf(w)) * (r * 0.85f), rockAt(themeAt(a, b, p.y), a, b, p.y), M_ROCK, 0.5f); }
        for (int i = 0; i < 260; i++) {   // boulders under the wall
            float b = (hashf(i, 1, s + 31) - 0.5f) * 1500, a = 6 + 190 * hashf(i, 2, s + 31) + rim(b); if (offPath(a, b) < 6) continue; vec3 p = at(a, b); float r = 1.5f + 4 * hashf(i, 3, s + 31) * hashf(i, 4, s + 31), w = hashf(i, 5, s + 31) * 3;
            M.box(p, V(cosf(w), 0.3f, sinf(w)) * r, V(-0.25f, 0.9f, 0.1f) * (r * 0.8f), V(-sinf(w), 0.1f, cosf(w)) * (r * 0.9f), rockCol() * 0.92f, M_ROCK, 0.5f); }
    }
    // posts with a light on them around the place to land
    void lamps(Mesh& M, vec3 c, float r) { for (int i = 0; i < 10; i++) { float an = i * 2 * PI / 10; vec3 p = c + V(cosf(an) * r, 0, sinf(an) * r); p.y = terrain(p.x, p.z); M.stick(p - V(0, 0.5f, 0), p + V(0, 1.3f, 0), 0.08f, V(0.3f, 0.3f, 0.32f), M_FLAT); M.aabb(p + V(-0.22f, 1.3f, -0.22f), p + V(0.22f, 1.75f, 0.22f), i & 1 ? V(1, 0.80f, 0.42f) : V(1, 0.45f, 0.30f), M_LAMP); } }
    void house(Mesh& M, float x, float z, float w, float d, float h, vec3 wall, vec3 roof, float rot = 0) {
        float y = terrain(x, z) - 1; vec3 ax = V(cosf(rot), 0, sinf(rot)) * (w * 0.5f), az = V(-sinf(rot), 0, cosf(rot)) * (d * 0.5f);
        M.box(V(x, y + h * 0.5f, z), ax, V(0, h * 0.5f, 0), az, wall, M_FLAT);
        vec3 c = V(x, y + h, z); vec3 r0 = c - ax - az, r1 = c + ax - az, r2 = c + ax + az, r3 = c - ax + az, ridge0 = c - ax + V(0, h * 0.5f, 0), ridge1 = c + ax + V(0, h * 0.5f, 0);
        M.quad(r0, r1, ridge1, ridge0, roof, M_ROOF, 0, 0, w / 2, d / 2); M.quad(r2, r3, ridge0, ridge1, roof, M_ROOF, 0, 0, w / 2, d / 2);
        M.triN(r0, ridge0, r3, wall, M_FLAT); M.triN(r1, r2, ridge1, wall, M_FLAT);
        for (int sg = -1; sg <= 1; sg += 2) for (int i = -1; i <= 1; i++) { vec3 m = V(x, y + 1 + h * 0.42f, z) + ax * (i * 0.58f) + az * (sg * 1.012f), u = norm(ax) * 0.75f, t = V(0, 0.65f, 0); if (hashf((int)x * 3 + i, (int)z + sg, L->seed) < 0.3f) continue; M.quad(m - u - t, m + u - t, m + u + t, m - u + t, V(1, 0.80f, 0.44f), M_LAMP); }
        blds.push_back({ x - tmax(fabsf(ax.x) + fabsf(az.x), 1.0f), z - tmax(fabsf(ax.z) + fabsf(az.z), 1.0f), x + tmax(fabsf(ax.x) + fabsf(az.x), 1.0f), z + tmax(fabsf(ax.z) + fabsf(az.z), 1.0f), y + h, h * 0.5f, x, z, cosf(rot), sinf(rot), w * 0.5f, d * 0.5f });
    }
    void tower(Mesh& M, float x0, float z0, float x1, float z1, float h, vec3 col) {
        float y = tmin(tmin(terrain(x0, z0), terrain(x1, z1)), tmin(terrain(x0, z1), terrain(x1, z0))) - 2;
        M.aabb(V(x0, y, z0), V(x1, y + h, z1), col, M_WINDOWS, 1.0f / 3.5f);
        M.aabb(V(x0 + 2, y + h, z0 + 2), V(x1 - 2, y + h + 2.5f, z1 - 2), col * 0.7f, M_FLAT);
        if (h > 60) { float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f; M.stick(V(cx, y + h, cz), V(cx, y + h + 18, cz), 0.4f, V(0.6f, 0.6f, 0.6f), M_FLAT); M.aabb(V(cx - 0.9f, y + h + 18, cz - 0.9f), V(cx + 0.9f, y + h + 19.8f, cz + 0.9f), V(1, 0.15f, 0.1f), M_FLAT | M_UNLIT); }
        blds.push_back({ x0, z0, x1, z1, y + h + 2.5f });
    }
    // where he stands: out on the plank, or on the tall cliff right on the rock, with his toes at the edge
    vec3 exitSpot() const { vec3 p = out * ((tall ? -0.98f : 2.6f) - edgeA); p.y = topY + (tall ? 0 : 0.25f); return p; }

    void build(std::vector<Vtx>& outv) {
        outv.clear(); blds.clear(); Mesh M = { &outv }; u32 s = L->seed; int T = L->theme; vec3 up = V(0, 1, 0);
        if (sheer) { emitSheer(M); nGround = (int)outv.size(); sheerThings(M); nForest = (int)outv.size() - nGround; drawFalls(M); } else {
        emitMountain(M); nGround = (int)outv.size(); forest(M); nForest = (int)outv.size() - nGround; drawRocks(M); }
        if (L->water) { float c = 512; for (int j = 0; j < 32; j++) for (int i = 0; i < 32; i++) { float x = -8192 + i * c, z = -8192 + j * c; float a, b; toAB(x + c / 2, z + c / 2, a, b); if (a < aFoot - 400) continue;
            M.quad(V(x, 0, z), V(x + c, 0, z), V(x + c, 0, z + c), V(x, 0, z + c), L->waterCol, M_WATER, x / 8, z / 8, (x + c) / 8, (z + c) / 8); } }
        M.disc(V(0, targetY + 0.12f, 0), 34, 28, V(0.62f, 0.58f, 0.5f), M_TARGET, 25); lamps(M, V(0, targetY, 0), 37);
        if (tall) for (int i = 0; i < 46; i++) {   // loose stones along the lip, none where he stands
            float b = (hashf(i, 1, s + 35) - 0.5f) * 40, a = -0.4f - 5 * hashf(i, 2, s + 35) * hashf(i, 3, s + 35), r = 0.07f + 0.30f * hashf(i, 4, s + 35) * hashf(i, 5, s + 35), w = hashf(i, 6, s + 35) * 6; if (fabsf(b) < 1.3f) continue; vec3 p = at(a, b);
            M.box(p, V(cosf(w), 0.2f, sinf(w)) * r, V(-0.2f, 0.9f, 0.1f) * (r * 0.7f), V(-sinf(w), 0.1f, cosf(w)) * (r * 0.8f), rockCol() * (0.75f + 0.4f * hashf(i, 7, s + 35)), M_ROCK, 1); }
        // the exit: a plank out over the edge (not on the tall cliff, there he stands on the rock), a tent and a flag behind it
        { vec3 e = exitSpot() - V(0, 0.25f, 0); if (!tall) M.box(e - out * 2.2f + up * 0.12f, out * 3.2f, up * 0.12f, side * 0.7f, V(0.5f, 0.36f, 0.22f), M_ROWSV, 2); if (!tall) M.box(e + out * 0.8f + up * 0.255f, out * 0.15f, up * 0.01f, side * 0.7f, V(1, 0.85f, 0.1f), M_FLAT);
          vec3 t = at(-13, -7); vec3 w = side * 1.6f, l = out * 2.0f, r = up * 2.0f; vec3 tc = V(0.95f, 0.45f, 0.1f); M.quad(t - w - l, t - w + l, t + r + l, t + r - l, tc, M_FLAT); M.quad(t + w - l, t + w + l, t + r + l, t + r - l, tc * 0.85f, M_FLAT); M.triN(t - w - l, t + w - l, t + r - l, tc * 0.7f, M_FLAT); M.triN(t - w + l * 0.96f, t + w + l * 0.96f, t + r + l * 0.96f, V(0.15f, 0.1f, 0.1f), M_FLAT);
          vec3 f = at(-6, 5); M.stick(f, f + up * 6, 0.07f, V(0.85f, 0.85f, 0.85f), M_FLAT); vec3 fw = norm(flat(L->wind) + V(0.01f, 0, 0)); M.quad(f + up * 6, f + up * 6 + fw * 2.2f, f + up * 4.7f + fw * 2.2f, f + up * 4.7f, V(1, 0.3f, 0.1f), M_FLAT); }
        // the valley
        auto spot = [&](int k, float x0, float x1, float w) { float a = aFoot + lerpf(x0, x1, hashf(k, 1, s + 51)), b = (hashf(k, 2, s + 51) - 0.5f) * 2 * w; return at(a, b); };
        if (T == T_FARM) {
            for (int k = 0; k < 34; k++) { vec3 p = spot(k, 60, 1500, 1500); if (len2d(p) < 320 || p.y < 4) continue; float rot = hashf(k, 3, s) * PI; house(M, p.x, p.z, 14, 9, 6, V(0.92f, 0.88f, 0.78f), V(0.6f, 0.22f, 0.15f), rot); house(M, p.x + 24, p.z + 6, 22, 14, 10, V(0.6f, 0.15f, 0.12f), V(0.35f, 0.35f, 0.38f), rot); }
        } else if (T == T_MESA) {
            for (int k = 0; k < 12; k++) { vec3 p = spot(k, 60, 900, 900); if (len2d(p) < 220) continue; house(M, p.x, p.z, 13, 9, 6, V(0.82f, 0.70f, 0.55f), V(0.45f, 0.24f, 0.16f), hashf(k, 3, s) * PI); }
        } else if (sheer) {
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
