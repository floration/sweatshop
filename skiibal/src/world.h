// world.h - the endless mountain. One analytic height function: a slope that falls towards +z forever, a groomed run that
// meanders down a valley, walls that climb into wild forest on both sides, mogul fields, and kickers built on the run.
// Everything on it (trees, rocks, snowmen, slalom flags, a chairlift, cabins) is placed by hashing grid cells, so the
// mountain is the same every time you look at the same place and costs nothing to store.
#pragma once
#include "base.h"
#include "tune.h"
#include <unordered_map>

static u32 g_seed = 1;
static inline float h01(int x, int z, u32 s) { return (hash2(x, z, s * 2654435761u ^ g_seed) & 0xffffff) / 16777216.0f; }
static float vn2(float x, float z, u32 s) {
    float fx = floorf(x), fz = floorf(z); int xi = (int)fx, zi = (int)fz; float tx = x - fx, tz = z - fz; tx = tx * tx * (3 - 2 * tx); tz = tz * tz * (3 - 2 * tz);
    return lerpf(lerpf(h01(xi, zi, s), h01(xi + 1, zi, s), tx), lerpf(h01(xi, zi + 1, s), h01(xi + 1, zi + 1, s), tx), tz);
}
static float vn1(float x, u32 s) { float fx = floorf(x); int xi = (int)fx; float t = x - fx; t = t * t * (3 - 2 * t); return lerpf(h01(xi, 0, s), h01(xi + 1, 0, s), t); }
static float fbm2(float x, float z, u32 s, int oct) { float a = 0.5f, t = 0, n = 0; for (int i = 0; i < oct; i++) { n += vn2(x, z, s + i * 101) * a; t += a; x *= 2.03f; z *= 2.03f; a *= 0.5f; } return n / t; }

// the run: big sweeping bends with tighter S-bends laid over them (the tightest term fades in over the first 150 m)
static float pathLo(float z) { float o = (g_seed % 97) * 0.37f; return T_PATHA1 * sinf(z / T_PATHW1 + o) - T_PATHA1 * sinf(o); }
static float pathX(float z) {
    float o = (g_seed % 97) * 0.37f, w = smooth(0, 150, z);
    return pathLo(z) + T_PATHA2 * sinf(z / T_PATHW2 + 1.3f + o) - T_PATHA2 * sinf(1.3f + o) + w * T_PATHA3 * sinf(z / T_PATHW3 + 0.4f + o * 2);
}

// ---------------------------------------------------------------- zones: the mountain changes character every few hundred metres
// open slopes, deep woods (trees on the run, logs to hop), a rockfield (boulders everywhere, rough ground), the rollers
// (big waves and extra kickers) and a village (cabins both sides, lamp posts). Neighbouring stretches blend into each other.
enum { Z_OPEN, Z_WOODS, Z_ROCKY, Z_HILLY, Z_VILLAGE, Z_COUNT };
static const char* ZONE_NAMES[Z_COUNT] = { "OPEN SLOPES", "THE DEEP WOODS", "ROCKFIELD", "THE ROLLERS", "VILLAGE" };
// the kinds of mountain open up as you get further down: woods first, then the rockfield, the rollers, the village
static int zoneKinds(int s) { return 1 + tmin(3, (int)floorf(s * T_ZONELEN / 1000.0f / tmax(0.1f, T_ZONEUNLOCK))); }
static int zoneRaw(int s) { if (s <= 0) return Z_OPEN; u32 h = hash2(s, 17, 4242u ^ g_seed); int n = zoneKinds(s);
    if (n == 4 && zoneKinds(s - 1) < 4) return Z_VILLAGE;   // each new kind shows up the moment it unlocks
    if (n == 3 && zoneKinds(s - 1) < 3) return Z_HILLY;
    if (n == 2 && zoneKinds(s - 1) < 2) return Z_ROCKY;
    return h01(s, 18, 4243) < 0.16f ? Z_OPEN : 1 + (int)(h % n); }
static int zoneOfSeg(int s) { int a = zoneRaw(s); int n = zoneKinds(s); if (a != Z_OPEN && a == zoneRaw(s - 1)) a = n > 1 ? 1 + (a % n) : Z_OPEN; return a; }
static float zoneK(float z, int k) {
    float f = z / tmax(T_ZONELEN, 50.0f), fs = floorf(f), t = f - fs; int s = (int)fs;
    float b = smooth(0.84f, 1.0f, t), w = (zoneOfSeg(s) == k ? 1 - b : 0) + (zoneOfSeg(s + 1) == k ? b : 0);
    return k == Z_OPEN ? w * T_ZONEMIX + (1 - T_ZONEMIX) : w * T_ZONEMIX;
}
static int zoneAt(float z) { int best = 0; float bw = -1; for (int k = 0; k < Z_COUNT; k++) { float w = zoneK(z, k); if (w > bw) { bw = w; best = k; } } return best; }

// ---------------------------------------------------------------- kickers: a quadratic ramp that ends in a lip, then falls away
static const float KSEG = 150;
struct Kicker { float x, z, w, L, H; };
static bool kickerOf(int k, Kicker& o) {
    if (k < 1) return false; float a = h01(k, 7, 501), b = h01(k, 9, 502), c = h01(k, 11, 503);
    if (a < 1 - T_KICKERS && !(zoneK(k * KSEG + 70, Z_HILLY) > 0.5f && a > 0.15f)) return false;   // the rollers get nearly all of theirs
    o.z = k * KSEG + 30 + b * 80; o.x = pathX(o.z) + (c - 0.5f) * 14; o.w = 5 + a * 3; o.L = (12 + b * 5) * sqrtf(T_KICKH); o.H = (2.4f + a * 2.0f) * T_KICKH; return true;
}
static float kickerAdd(float x, float z) {
    int k = (int)floorf((z - 30) / KSEG); float best = 0;
    for (int kk = k - 1; kk <= k + 1; kk++) {
        Kicker K; if (!kickerOf(kk, K)) continue;
        float s = z - K.z; if (s < -K.L || s > 7) continue;
        float e = fabsf(x - K.x); float wm = 1 - smooth(K.w, K.w + 2.5f, e); if (wm <= 0) continue;
        float v = s <= 0 ? K.H * ((s + K.L) / K.L) * ((s + K.L) / K.L) : K.H * (1 - s / 7) * (1 - s / 7);
        best = tmax(best, v * wm);
    }
    return best;
}

// ---------------------------------------------------------------- the ground
static float groundH(float x, float z) {
    float base = -T_SLOPE * z - 26 * vn1(z / 240.0f, 11);
    float px = pathX(z), dx = x - px, adx = fabsf(dx);
    float valley = adx < 110 ? T_VALLEY * dx * dx : T_VALLEY * 110 * 110 + T_VALLEY * 220 * (adx - 110);
    float roll = T_ROLL * fbm2(x / 80.0f, z / 80.0f, 21, 3);
    float wild = 16 * fbm2(x / 38.0f, z / 38.0f, 31, 3) * smooth(24, 70, adx);
    float mog = T_MOGUL * sinf(x * 0.42f) * sinf(z * 0.5f) * smooth(0.55f, 0.72f, vn1(z / 110.0f, 41)) * (1 - smooth(12, 22, adx));
    float hilly = zoneK(z, Z_HILLY), rocky = zoneK(z, Z_ROCKY), zone = 0;
    if (hilly > 0) zone += hilly * T_ROLLERS * (sinf(z / 7.0f + 0.3f * sinf(x / 23.0f)) + 0.35f * sinf(z / 3.1f + x / 9.0f));   // waves across the run that throw you
    if (rocky > 0) zone += rocky * 3.2f * (fbm2(x / 9.0f, z / 9.0f, 51, 2) - 0.5f);                                          // broken, lumpy ground
    return base + valley + roll + wild + mog + zone + kickerAdd(x, z);
}
static vec3 groundN(float x, float z) {
    const float e = 0.35f;
    return norm(V(-(groundH(x + e, z) - groundH(x - e, z)) / (2 * e), 1, -(groundH(x, z + e) - groundH(x, z - e)) / (2 * e)));
}
// the rendered surface: groundH sampled on the 2.5 m grid and split into the same two triangles the mesh uses
static const float GC = 2.5f;
static float meshH(float x, float z) {
    float gx = x / GC, gz = z / GC, fx0 = floorf(gx), fz0 = floorf(gz), fx = gx - fx0, fz = gz - fz0;
    float x0 = fx0 * GC, z0 = fz0 * GC, ha = groundH(x0, z0), hd = groundH(x0 + GC, z0 + GC);
    if (fx >= fz) { float hb = groundH(x0 + GC, z0); return ha + (hb - ha) * fx + (hd - hb) * fz; }
    float hc = groundH(x0, z0 + GC); return ha + (hd - hc) * fx + (hc - ha) * fz;
}
static float forestP(float x, float z) {
    float adx = fabsf(x - pathX(z)), woods = zoneK(z, Z_WOODS), rocky = zoneK(z, Z_ROCKY), vil = zoneK(z, Z_VILLAGE);
    float edge = T_RUNW * (1 - 0.3f * woods + 0.6f * vil);
    float p = (0.025f + 0.11f * woods) * T_TREES / 0.88f + T_TREES * smooth(edge, edge + T_FORESTEDGE * (1 - 0.5f * woods), adx);
    return p * (1 - 0.55f * rocky);
}

// ---------------------------------------------------------------- the chairlift: straight runs between stations, pylons every 45 m
// the lift follows only the big bends, far enough up the valley side that the S-bends never reach it
static float liftX(float z) { float o = (g_seed % 97) * 0.37f, k = 52 + T_PATHA2 - T_PATHA2 * sinf(1.3f + o) + T_RUNW - 17; float s = floorf(z / 200), t = z / 200 - s; return lerpf(pathLo(s * 200) + k, pathLo((s + 1) * 200) + k, t); }
static const float PYL = 45, PYLH = 12;

// ---------------------------------------------------------------- grind rails: long, low rails along the run that follow its line
// At most one in each RAILSEG stretch, never on top of a kicker. Jump onto one, or ride straight up its ramp, and you slide
// (game.h). The rail's height is the ground smoothed along it, so it rides the big waves but not every mogul.
static const float RAILSEG = 170, RAILH = 0.75f;
struct Rail { float z0, z1, off; u32 id; int k; };
static bool railOf(int k, Rail& r) {
    if (k < 1 || T_RAILS <= 0 || h01(k, 21, 611) > T_RAILS) return false;
    float L = tmin(RAILSEG - 40, (18 + 16 * h01(k, 22, 612)) * T_RAILLEN), z0 = k * RAILSEG + 20 + h01(k, 23, 613) * tmax(0.0f, RAILSEG - L - 40);
    int kk0 = (int)floorf((z0 - 30) / KSEG);
    for (int kk = kk0 - 1; kk <= kk0 + 2; kk++) { Kicker K; if (kickerOf(kk, K) && z0 - 20 < K.z + 25 && z0 + L > K.z - K.L - 15) return false; }
    r.z0 = z0; r.z1 = z0 + L; r.off = (h01(k, 24, 614) - 0.5f) * 12; r.id = hash2(k, 25, 615); r.k = k; return true;
}
static bool railNear(float z, Rail& r) { return railOf((int)floorf(z / RAILSEG), r); }
static float railX(const Rail& r, float z) { return pathX(z) + r.off; }
static float railY(const Rail& r, float z) {
    float x = railX(r, z), h = 0; for (int i = -2; i <= 2; i++) h += groundH(x, z + i * 2.0f);
    return h / 5 + RAILH;
}
// ---------------------------------------------------------------- cabins
struct Cabin { float x, z, y, hw, hd, rot; };
static bool cabinAt(int cx, int cz, Cabin& c) {
    if (cx != 0 && cx != 1) return false;   // cabins only along the run: column 0 everywhere, column 1 (the other side) in villages
    float z = (cz + 0.5f) * 70 + (h01(0, cz, 902) - 0.5f) * 30, vil = zoneK(z, Z_VILLAGE);
    if (cx == 1 && vil < 0.5f) return false;
    if (h01(cx, cz, 901) > 0.32f + 0.68f * vil) return false;
    float side = h01(0, cz, 903) < 0.5f ? -1.0f : 1.0f; if (cx == 1) { side = -side; z += 20; }
    float x = pathX(z) + side * (vil > 0.5f ? 22 + h01(cx, cz, 904) * 5 : 31 + h01(cx, cz, 904) * 10);
    if (fabsf(x - liftX(z)) < 12) return false;
    c.x = x; c.z = z; c.hw = 3.0f; c.hd = 3.8f; c.rot = 0; c.y = groundH(x, z); return true;
}
static bool cabinNear(float x, float z, Cabin& out, float margin) {
    int cz = (int)floorf(z / 70);
    for (int k = cz - 1; k <= cz + 1; k++) for (int cx = 0; cx < 2; cx++) { Cabin c; if (cabinAt(cx, k, c) && fabsf(x - c.x) < c.hw + margin && fabsf(z - c.z) < c.hd + margin) { out = c; return true; } }
    return false;
}
// village lamp posts along both edges of the run
static const float LAMPS = 19;
struct Lamp { float x, y, z; };
static bool lampAt(int k, int side, Lamp& l) {
    float z = k * LAMPS + (side > 0 ? 9.5f : 0); if (zoneK(z, Z_VILLAGE) < 0.55f) return false;
    l.x = pathX(z) + side * 12.5f; l.z = z; l.y = groundH(l.x, l.z); return true;
}
// fallen logs lying across the run in the woods: jump them or go round
struct Log { float x, y, z, yaw, half, r; u32 id; };
static const float LOGS = 46;
static std::vector<int> g_brokenLogs;   // logs you've smashed through this run (by slot), gone for good
static bool logAt(int k, Log& g) {
    float z = k * LOGS + 23 + (h01(k, 3, 951) - 0.5f) * 14; if (zoneK(z, Z_WOODS) < 0.6f || h01(k, 4, 952) > 0.7f) return false;
    for (int b : g_brokenLogs) if (b == k) return false;
    { Rail r; if (railNear(z, r) && z > r.z0 - 8 && z < r.z1 + 6) return false; }   // no log across a rail
    g.z = z; g.x = pathX(z) + (h01(k, 5, 953) - 0.5f) * 14; g.yaw = (h01(k, 6, 954) - 0.5f) * 0.7f; g.half = 3.0f + 2.5f * h01(k, 7, 955); g.r = 0.38f + 0.12f * h01(k, 8, 956);
    g.y = groundH(g.x, g.z); g.id = hash2(k, 9, 957); return true;
}

// ---------------------------------------------------------------- trees
static const float TC = 6.5f;
struct Tree { float x, y, z, h, r; int kind; u32 id; };
static bool clearZone(float x, float z) {
    float adx = fabsf(x - pathX(z));
    if (z > -60 && z < 70 && adx < 26) return true;
    if (fabsf(x - liftX(z)) < 6.5f) return true;
    int k = (int)floorf((z - 30) / KSEG);
    for (int kk = k - 1; kk <= k + 1; kk++) { Kicker K; if (kickerOf(kk, K) && z > K.z - K.L - 14 && z < K.z + 30 && fabsf(x - K.x) < K.w + 6) return true; }
    Cabin c; if (cabinNear(x, z, c, 3.5f)) return true;
    { Rail r; if (railNear(z, r) && z > r.z0 - 8 && z < r.z1 + 6 && fabsf(x - railX(r, z)) < 4) return true; }   // rails stay clear
    return false;
}
static bool treeAt(int cx, int cz, Tree& t) {
    u32 s = hash2(cx, cz, 77u ^ g_seed) | 1u;
    float f1 = rnd01(s), f2 = rnd01(s), f3 = rnd01(s), f4 = rnd01(s), f5 = rnd01(s);
    float x = (cx + 0.1f + 0.8f * f1) * TC, z = (cz + 0.1f + 0.8f * f2) * TC;
    if (f3 >= forestP(x, z)) return false;
    if (clearZone(x, z)) return false;
    t.x = x; t.z = z; t.h = 6 + 9 * f4 * f4 + 2 * f5; t.kind = f5 < 0.1f ? 1 : 0; t.r = 0.38f + t.h * 0.015f; t.y = groundH(x, z); t.id = s; return true;
}
// placing a tree asks a lot of questions, so the answer for each cell is kept in a ring cache around wherever you are
struct TreeSlot { int cx, cz; bool valid, has; Tree t; };
static TreeSlot g_treeCache[128 * 128];
static bool treeAtC(int cx, int cz, Tree& t) {
    TreeSlot& s = g_treeCache[((cz & 127) << 7) | (cx & 127)];
    if (!s.valid || s.cx != cx || s.cz != cz) { s.valid = true; s.cx = cx; s.cz = cz; s.has = treeAt(cx, cz, s.t); }
    if (s.has) t = s.t; return s.has;
}
// trees that have been shot, chopped, blown up or skied through: they topple over and stop being in the way
struct Felled { float x, z, h; vec3 dir; float t; bool landed; };
static std::unordered_map<u32, Felled> g_felled;
static std::unordered_map<u32, float> g_treeDmg;
// standing trees only, unless withFelled (the drawing wants the fallen ones too)
template<class F> static void forTrees(float x, float z, float rad, F f, bool withFelled = false) {
    int x0 = (int)floorf((x - rad) / TC), x1 = (int)floorf((x + rad) / TC), z0 = (int)floorf((z - rad) / TC), z1 = (int)floorf((z + rad) / TC);
    bool any = !g_felled.empty();
    for (int cz = z0; cz <= z1; cz++) for (int cx = x0; cx <= x1; cx++) { Tree t; if (treeAtC(cx, cz, t) && (withFelled || !any || !g_felled.count(t.id))) f(t); }
}

// ---------------------------------------------------------------- rocks, snowmen, flags
static const float RC = 17;
struct Rock { float x, y, z, s; u32 id; };
static bool rockAt(int cx, int cz, Rock& r) {
    u32 s = hash2(cx, cz, 313u ^ g_seed) | 1u; float f1 = rnd01(s), f2 = rnd01(s), f3 = rnd01(s), f4 = rnd01(s);
    float x = (cx + 0.15f + 0.7f * f1) * RC, z = (cz + 0.15f + 0.7f * f2) * RC; float adx = fabsf(x - pathX(z));
    float rocky = zoneK(z, Z_ROCKY);
    float p = (adx < 12 ? 0.03f + 0.5f * rocky : 0.11f + 0.6f * rocky) * (1 - 0.8f * zoneK(z, Z_VILLAGE)); if (f3 >= p) return false; if (clearZone(x, z) && adx < 26) return false;
    if (fabsf(x - liftX(z)) < 4) return false;
    r.x = x; r.z = z; r.s = 0.7f + (1.6f + 1.4f * rocky) * f4 * f4; r.y = groundH(x, z); r.id = s; return true;
}
template<class F> static void forRocks(float x, float z, float rad, F f) {
    int x0 = (int)floorf((x - rad) / RC), x1 = (int)floorf((x + rad) / RC), z0 = (int)floorf((z - rad) / RC), z1 = (int)floorf((z + rad) / RC);
    for (int cz = z0; cz <= z1; cz++) for (int cx = x0; cx <= x1; cx++) { Rock r; if (rockAt(cx, cz, r)) f(r); }
}
static const float SMC = 38;
struct Snowman { float x, y, z; u32 id; };
static bool snowmanAt(int cz, Snowman& m) {
    if (cz < 2 || h01(cz, 3, 707) > 0.45f) return false;
    float z = (cz + 0.5f) * SMC, side = h01(cz, 5, 708) < 0.5f ? -1.0f : 1.0f; float x = pathX(z) + side * (9 + 9 * h01(cz, 6, 709));
    m.x = x; m.z = z; m.y = groundH(x, z); m.id = hash2(cz, 99, 710); return true;
}
