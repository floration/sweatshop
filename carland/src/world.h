// world.h - the endless world. Everything is a pure function of the seed and the position, so any place you drive
// away from comes back exactly the same: terrain, roads, towns, trees and events are all regenerated on demand.
//   biomes   continentalness (sea), mountains, temperature/moisture (desert, forest, farmland) and urban density
//   roads    a highway grid (one node per 640 m cell, curving edges, a few freeways) plus an 80 m street lattice in
//            towns (every street in the city, every other one in the suburbs); roads ride a smooth "base" height and the
//            terrain is cut and filled to meet them
//   chunks   160 m squares, meshed on worker threads at two levels of detail, with collision and physics data
#pragma once
#include "render.h"
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>

static u32 g_seed = 1;
static const double CELL = 640.0, LAT = 80.0;
static const int CHUNK = 160, FINE_N = 40, COARSE_N = 10;   // grid cells per chunk side
static const float CITY_T = 0.635f, SUB_T = 0.565f, SNOWLINE = 300.0f;

static inline int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static inline int fmodi(int a, int b) { int r = a % b; return r < 0 ? r + b : r; }
static inline u64 ckey(int x, int z) { return ((u64)(u32)x << 32) | (u32)z; }
static inline int ckx(u64 k) { return (int)(u32)(k >> 32); }
static inline int ckz(u64 k) { return (int)(u32)k; }

// ------------------------------------------------------------------ biomes and height
struct Bio { float cont, mount, temp, moist, desert, forest, farm, urban, home; };
static Bio bioAt(double x, double z) {
    Bio b;
    double r2 = x * x + z * z; b.home = (float)exp(-r2 / (2400.0 * 2400.0));   // the start is always a town on dry land
    b.cont = fbm(x / 9000.0, z / 9000.0, g_seed + 1, 4) + b.home * 0.4f;
    b.mount = smooth(0.54f, 0.7f, fbm(x / 6500.0 + 31.7, z / 6500.0, g_seed + 2, 4)) * (1 - b.home);
    b.temp = fbm(x / 8000.0, z / 8000.0, g_seed + 3, 3);
    b.moist = fbm(x / 5200.0, z / 5200.0, g_seed + 4, 3);
    b.desert = smooth(0.53f, 0.6f, b.temp) * smooth(0.55f, 0.47f, b.moist) * (1 - b.mount);
    b.forest = smooth(0.5f, 0.6f, b.moist) * (1 - b.desert);
    b.farm = smooth(0.46f, 0.54f, fbm(x / 3000.0, z / 3000.0, g_seed + 6, 2)) * (1 - b.forest * 0.85f) * (1 - b.desert) * (1 - b.mount);
    float u = fbm(x / 3400.0, z / 3400.0, g_seed + 5, 4);
    u += b.home * 0.4f; u -= b.mount * 0.6f + b.desert * 0.05f;
    b.urban = u;
    return b;
}
static inline float urbanW(const Bio& b) { return smooth(SUB_T - 0.03f, SUB_T + 0.01f, b.urban); }
static float g_townHill = 34;   // peak-to-peak-ish height (m) of the town hills
static float baseH(double x, double z, const Bio& b) {
    float h = 22 + 70 * (fbm(x / 2800.0, z / 2800.0, g_seed + 10, 3) - 0.5f);
    h += b.mount * 320 * fbm(x / 4500.0, z / 4500.0, g_seed + 11, 3);
    // rolling town hills: the streets climb and dip over crests a few hundred metres apart (roads follow baseH, so
    // everything in town goes up and down together); g_townHill scales it
    float uw = smooth(SUB_T - 0.08f, SUB_T + 0.08f, b.urban);
    if (uw > 0) h += uw * g_townHill * (fbm(x / 360.0, z / 360.0, g_seed + 90, 3) - 0.5f) + uw * 0.18f * g_townHill * (vnoise(x / 190.0, z / 190.0, g_seed + 91) - 0.5f);
    float sea = smooth(0.37f, 0.31f, b.cont);
    return lerpf(h, -45, sea);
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
static std::string regionName(double x, double z, std::string* kindOut = 0) {
    Bio b = bioAt(x, z); std::string base = makeName(hash2((int)floor(x / 4200.0), (int)floor(z / 4200.0), g_seed + 901)); std::string k;
    float bh = baseH(x, z, b);
    if (b.urban > CITY_T) { k = "CITY"; return townName(x, z); }
    if (b.urban > SUB_T) { k = "SUBURBS"; return townName(x, z) + " OUTSKIRTS"; }
    if (bh < 6 && b.cont < 0.4f) return base + " COAST";
    if (b.mount > 0.45f) return (hash2((int)floor(x / 4200.0), 7, g_seed) & 1) ? "MOUNT " + base : base + " RANGE";
    if (b.desert > 0.5f) return (hash2((int)floor(z / 4200.0), 9, g_seed) & 1) ? base + " DESERT" : base + " FLATS";
    if (b.forest > 0.5f) return base + " WOODS";
    if (b.farm > 0.5f) return base + " VALLEY";
    (void)kindOut; return base + " HILLS";
}

// ------------------------------------------------------------------ the road network
struct DP { double x, z; };
struct HNode { double x, z; bool snapped; int li, lj; };
static DP latPos(int i, int j);
static HNode hnodeCalc(int ci, int cj) {
    HNode n; double cx = (ci + 0.5) * CELL, cz = (cj + 0.5) * CELL; u32 h = hash2(ci, cj, g_seed + 30);
    Bio b = bioAt(cx, cz);
    if (b.urban > SUB_T && baseH(cx, cz, b) > 1) {   // in town: sit on a suburban street corner (every 160 m)
        int i = (int)floor(cx / LAT + 0.5) + ((int)(h % 3) - 1) * 2, j = (int)floor(cz / LAT + 0.5) + ((int)((h >> 4) % 3) - 1) * 2;
        Bio b2 = bioAt(i * LAT, j * LAT);
        if (b2.urban > SUB_T) { DP q = latPos(i, j); n.x = q.x; n.z = q.z; n.snapped = true; n.li = i; n.lj = j; return n; }
    }
    n.x = cx + ((h & 1023) / 1023.0 - 0.5) * 420; n.z = cz + (((h >> 10) & 1023) / 1023.0 - 0.5) * 420; n.snapped = false; n.li = n.lj = 0; return n;
}
struct HNodeCache { std::unordered_map<u64, HNode> m; const HNode& get(int ci, int cj) { u64 k = ckey(ci, cj); auto it = m.find(k); if (it != m.end()) return it->second; return m[k] = hnodeCalc(ci, cj); } };
static thread_local HNodeCache* t_hn = 0;
static HNode hnode(int ci, int cj) { if (t_hn) return t_hn->get(ci, cj); return hnodeCalc(ci, cj); }

// does the highway from cell (ci,cj) run east (dir 0) / north (dir 1)?  0 none, 1 highway, 2 freeway
static int hedgeKind(int ci, int cj, int dir) {
    int line = dir == 0 ? cj : ci; bool backbone = fmodi(line, 3) == 0;
    HNode a = hnode(ci, cj), b = dir == 0 ? hnode(ci + 1, cj) : hnode(ci, cj + 1);
    double mx = (a.x + b.x) * 0.5, mz = (a.z + b.z) * 0.5;
    Bio ba = bioAt(a.x, a.z), bb = bioAt(b.x, b.z), bm = bioAt(mx, mz);
    float lo = tmin(baseH(a.x, a.z, ba), tmin(baseH(b.x, b.z, bb), baseH(mx, mz, bm)));
    if (lo < -8 && !backbone) return 0;
    if (lo < -30) return 0;
    if (!backbone && hashf(ci, cj * 2 + dir, g_seed + 31) > 0.7f) return 0;
    if (backbone && fmodi(line, 6) == 0 && !(a.snapped && b.snapped)) return 2;
    return 1;
}
static inline float hedgeHW(int kind) { return kind == 2 ? 9.5f : 6.0f; }
// the curve: a Hermite spline with tangents along the grid axis, plus a sideways wiggle through mountains
static void hedgePts(int ci, int cj, int dir, std::vector<DP>& out) {
    out.clear(); HNode a = hnode(ci, cj), b = dir == 0 ? hnode(ci + 1, cj) : hnode(ci, cj + 1);
    double dx = b.x - a.x, dz = b.z - a.z, L = sqrt(dx * dx + dz * dz); bool straight = a.snapped && b.snapped;
    double tx = dir == 0 ? L : 0, tz = dir == 0 ? 0 : L; if (straight) tx = tz = 0;
    Bio bm = bioAt((a.x + b.x) * 0.5, (a.z + b.z) * 0.5); float wig = straight ? 0 : bm.mount * 110 + 15;
    u32 h = hash2(ci, cj * 2 + dir, g_seed + 32); float ph = (h & 255) / 255.0f * 6.28f, fr = 2 + (h >> 8) % 3;
    double px = dir == 0 ? 0 : 1, pz = dir == 0 ? 1 : 0;   // the sideways direction
    int n = (int)ceil(L / 7.0); if (n < 2) n = 2;
    for (int k = 0; k <= n; k++) {
        double t = k / (double)n, t2 = t * t, t3 = t2 * t;
        double h00 = 2 * t3 - 3 * t2 + 1, h10 = t3 - 2 * t2 + t, h01 = -2 * t3 + 3 * t2, h11 = t3 - t2;
        double x = h00 * a.x + h10 * tx + h01 * b.x + h11 * tx, z = h00 * a.z + h10 * tz + h01 * b.z + h11 * tz;
        double w = sin(t * 3.14159265) * sin(t * 3.14159265 * fr + ph) * wig * sin(t * 3.14159265);
        DP p = { x + px * w, z + pz * w }; out.push_back(p);
    }
}
// the street lattice: 0 nothing, 1 suburb, 2 city
static int latLevelCalc(int i, int j) { double x = i * LAT, z = j * LAT; Bio b = bioAt(x, z); if (baseH(x, z, b) < 1) return 0; return b.urban > CITY_T ? 2 : b.urban > SUB_T ? 1 : 0; }
struct LatCache { std::unordered_map<u64, int> m; int get(int i, int j) { u64 k = ckey(i, j); auto it = m.find(k); if (it != m.end()) return it->second; return m[k] = latLevelCalc(i, j); } };
static thread_local LatCache* t_lat = 0;
static int latLevel(int i, int j) { if (t_lat) return t_lat->get(i, j); return latLevelCalc(i, j); }
// the town street generator's knobs (all deterministic from the world seed)
struct CityGenCfg {
    float jitter = 34;        // how far (m) each junction is nudged off the 80 m lattice
    float swirl = 1.5f;       // the range (radians) of each junction's swirl: how hard its streets bend as they leave it
    float bulge = 24;         // how far (m) a street may bow out to one side
    float mergeP = 0.18f;     // chance a city street is missing, merging two blocks into one
    float roundP = 0.07f;     // chance a junction (with 3+ streets) is a roundabout (never two within a block of each other)
    float diagP = 0.2f;       // chance a city block has a diagonal street across it
    int parkEvery = 7;        // about one block in this many is a park
};
static CityGenCfg g_city;
// a lattice street's two corners. dir 0 east, 1 north (from (i,j)); diagonals across cell (i,j): 2 is (i,j)-(i+1,j+1), 3 is (i,j+1)-(i+1,j)
static inline void ledgeEnds(int i, int j, int dir, int& ai, int& aj, int& bi, int& bj) { ai = i; aj = j; bi = i + 1; bj = j + 1; if (dir == 0) bj = j; else if (dir == 1) bi = i; else if (dir == 3) { aj = j + 1; bj = j; } }
static int ledgeKind(int i, int j, int dir) {   // 0 none, 2 city street, 3 suburban street
    if (dir >= 2) {   // a diagonal across a city block: about one block in five, never through a park
        if (hashf(i, j, g_seed + 48) > g_city.diagP || hash2(i, j, g_seed + 70) % g_city.parkEvery == 0) return 0;
        if (latLevel(i, j) != 2 || latLevel(i + 1, j) != 2 || latLevel(i, j + 1) != 2 || latLevel(i + 1, j + 1) != 2) return 0;
        return ((hash2(i, j, g_seed + 49) & 1) ? 2 : 3) == dir ? 2 : 0;
    }
    int a = latLevel(i, j), b = dir == 0 ? latLevel(i + 1, j) : latLevel(i, j + 1); int lv = tmin(a, b); if (!lv) return 0;
    if (lv == 2) return hashf(i, j * 2 + dir, g_seed + 43) < g_city.mergeP ? 0 : 2;   // some city blocks merge into bigger loops
    int line = dir == 0 ? j : i; if (fmodi(line, 2)) return 0;
    if (hashf(i, j * 2 + dir, g_seed + 40) < 0.07f) return 0;
    return 3;
}
static inline float ledgeHW(int kind) { return kind == 2 ? 8.0f : 5.5f; }

// ------------------------------------------------------------------ the play-mat street layout
// Town streets keep the lattice's connections, but no two look alike: every corner is nudged off the grid and given a
// "swirl" (all its streets leave it turned the same way), so the streets between corners bend into S-curves and sweepers,
// each street also bows out to one side, and some corners are roundabouts with a fountain in the middle.
static DP latPos(int i, int j) { u32 h = hash2(i, j, g_seed + 41); DP p = { i * LAT + ((h & 1023) / 1023.0 - 0.5) * g_city.jitter, j * LAT + (((h >> 10) & 1023) / 1023.0 - 0.5) * g_city.jitter }; return p; }
static HNode hnode(int ci, int cj);
static bool latRoundCalc(int i, int j) {
    float hv = hashf(i, j, g_seed + 44); if (hv > g_city.roundP || !latLevel(i, j)) return false;
    for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { if (!di && !dj) continue; float hn = hashf(i + di, j + dj, g_seed + 44); if (hn <= g_city.roundP && hn < hv) return false; }   /* the lowest roll nearby wins */
    int d = (ledgeKind(i, j, 0) != 0) + (ledgeKind(i - 1, j, 0) != 0) + (ledgeKind(i, j, 1) != 0) + (ledgeKind(i, j - 1, 1) != 0); if (d < 3) return false;
    int ci = fdiv(i * (int)LAT + (int)LAT / 2 - 1, (int)CELL), cj = fdiv(j * (int)LAT, (int)CELL);   // not where a highway comes in
    for (int dc = -1; dc <= 1; dc++) for (int dd = -1; dd <= 1; dd++) { HNode h = hnode(ci + dc, cj + dd); if (h.snapped && h.li == i && h.lj == j) return false; }
    return true;
}
struct RoundCache { std::unordered_map<u64, bool> m; bool get(int i, int j) { u64 k = ckey(i, j); auto it = m.find(k); if (it != m.end()) return it->second; return m[k] = latRoundCalc(i, j); } };
static thread_local RoundCache* t_rnd = 0;
static bool latRound(int i, int j) { if (t_rnd) return t_rnd->get(i, j); return latRoundCalc(i, j); }
static float roundR(int i, int j) { return latLevel(i, j) == 2 ? 18.0f : 13.5f; }   // the ring's centre line
static float latSwirl(int i, int j) { return latRound(i, j) ? 0.0f : (hashf(i, j, g_seed + 42) - 0.5f) * g_city.swirl; }
// the centre line of a lattice street (see ledgeEnds), corner to corner
static void ledgePts(int i, int j, int dir, std::vector<DP>& out) {
    out.clear(); int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); DP a = latPos(ai, aj), b = latPos(bi, bj);
    double dx = b.x - a.x, dz = b.z - a.z, L = sqrt(dx * dx + dz * dz), ux = dx / L, uz = dz / L;
    double sa = latSwirl(ai, aj), sb = latSwirl(bi, bj);
    double tax = (ux * cos(sa) - uz * sin(sa)) * L, taz = (ux * sin(sa) + uz * cos(sa)) * L, tbx = (ux * cos(sb) - uz * sin(sb)) * L, tbz = (ux * sin(sb) + uz * cos(sb)) * L;
    double bulge = (hashf(i, j * 4 + dir, g_seed + 45) - 0.5) * g_city.bulge * (dir >= 2 ? 0.5 : 1.0);
    const int n = 14;
    for (int k = 0; k <= n; k++) { double t = k / (double)n, t2 = t * t, t3 = t2 * t;
        double h00 = 2 * t3 - 3 * t2 + 1, h10 = t3 - 2 * t2 + t, h01 = -2 * t3 + 3 * t2, h11 = t3 - t2, w = sin(t * 3.14159265) * bulge;
        DP p = { h00 * a.x + h10 * tax + h01 * b.x + h11 * tbx - uz * w, h00 * a.z + h10 * taz + h01 * b.z + h11 * tbz + ux * w }; out.push_back(p); }
}
// cut the end of a street (pts.back()) at a roundabout's ring; for driving, carry on round the ring the way the traffic goes
static void ringEnd(std::vector<DP>& pts, DP c, double R, int arcSign) {
    while (pts.size() > 2) { DP q = pts[pts.size() - 2]; if ((q.x - c.x) * (q.x - c.x) + (q.z - c.z) * (q.z - c.z) < R * R) pts.pop_back(); else break; }
    DP o = pts[pts.size() - 2], in = pts.back(); double d0 = sqrt((o.x - c.x) * (o.x - c.x) + (o.z - c.z) * (o.z - c.z)), d1 = sqrt((in.x - c.x) * (in.x - c.x) + (in.z - c.z) * (in.z - c.z));
    double t = d0 - d1 > 1e-6 ? (d0 - R) / (d0 - d1) : 1; DP e = { o.x + (in.x - o.x) * t, o.z + (in.z - o.z) * t }; pts.back() = e;
    if (!arcSign) return; double a0 = atan2(e.z - c.z, e.x - c.x);
    for (int k = 1; k <= 6; k++) { double a = a0 + arcSign * k * (1.5 / 6); DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; pts.push_back(p); }
}
// a street's points in the direction of travel (from corner (si,sj) to corner (ei,ej)), with the roundabouts at either end worked in
static void roundEnds(std::vector<DP>& pts, int si, int sj, int ei, int ej, bool drive) {
    if (latRound(ei, ej)) ringEnd(pts, latPos(ei, ej), roundR(ei, ej), drive ? 1 : 0);
    if (latRound(si, sj)) { std::reverse(pts.begin(), pts.end()); ringEnd(pts, latPos(si, sj), roundR(si, sj), drive ? -1 : 0); std::reverse(pts.begin(), pts.end()); }
}

struct RoadLine { std::vector<DP> p; float hw; int kind; };   // kind: 1 highway, 2 freeway, 3 city street, 4 suburban street
static void addLine(std::vector<RoadLine>& out, const std::vector<DP>& pts, float hw, int kind, bool extend) {
    RoadLine r; r.hw = hw; r.kind = kind; if (pts.size() < 2) return;
    if (extend) { DP a = pts[0], b = pts[1]; double l = sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z)); if (l > 0.01) { DP e = { a.x - (b.x - a.x) / l * hw, a.z - (b.z - a.z) / l * hw }; r.p.push_back(e); } }
    for (size_t i = 0; i < pts.size(); i++) {
        if (i > 0) {   // keep pieces short so the road can follow the ground
            DP a = pts[i - 1], b = pts[i]; double l = sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z)); int n = (int)(l / 10.0);
            for (int k = 1; k <= n; k++) { double t = k / (double)(n + 1); DP m = { a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t }; r.p.push_back(m); }
        }
        r.p.push_back(pts[i]);
    }
    if (extend) { size_t n = pts.size(); DP a = pts[n - 1], b = pts[n - 2]; double l = sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z)); if (l > 0.01) { DP e = { a.x - (b.x - a.x) / l * hw, a.z - (b.z - a.z) / l * hw }; r.p.push_back(e); } }
    out.push_back(r);
}
// every road with any part inside the box
static void gatherRoads(double x0, double z0, double x1, double z1, std::vector<RoadLine>& out) {
    std::vector<DP> pts;
    int ci0 = (int)floor(x0 / CELL) - 2, ci1 = (int)floor(x1 / CELL) + 1, cj0 = (int)floor(z0 / CELL) - 2, cj1 = (int)floor(z1 / CELL) + 1;
    for (int ci = ci0; ci <= ci1; ci++) for (int cj = cj0; cj <= cj1; cj++) for (int dir = 0; dir < 2; dir++) {
        HNode a = hnode(ci, cj), b = dir == 0 ? hnode(ci + 1, cj) : hnode(ci, cj + 1); double m = 160;
        if (tmax(a.x, b.x) + m < x0 || tmin(a.x, b.x) - m > x1 || tmax(a.z, b.z) + m < z0 || tmin(a.z, b.z) - m > z1) continue;
        int k = hedgeKind(ci, cj, dir); if (!k) continue;
        hedgePts(ci, cj, dir, pts); addLine(out, pts, hedgeHW(k), k, true);
    }
    int i0 = (int)floor(x0 / LAT) - 2, i1 = (int)floor(x1 / LAT) + 2, j0 = (int)floor(z0 / LAT) - 2, j1 = (int)floor(z1 / LAT) + 2;
    for (int i = i0; i <= i1; i++) for (int j = j0; j <= j1; j++) {
        for (int dir = 0; dir < 4; dir++) {
            int k = ledgeKind(i, j, dir); if (!k) continue;
            ledgePts(i, j, dir, pts); int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); double m = 40; double bx0 = 1e18, bx1 = -1e18, bz0 = 1e18, bz1 = -1e18; for (const DP& p : pts) { bx0 = tmin(bx0, p.x); bx1 = tmax(bx1, p.x); bz0 = tmin(bz0, p.z); bz1 = tmax(bz1, p.z); }
            if (bx1 + m < x0 || bx0 - m > x1 || bz1 + m < z0 || bz0 - m > z1) continue;
            roundEnds(pts, ai, aj, bi, bj, false);
            addLine(out, pts, ledgeHW(k), k == 2 ? 3 : 4, true);
        }
        if (latLevel(i, j) && latRound(i, j)) {   // the roundabout's ring
            DP c = latPos(i, j); double R = roundR(i, j); if (c.x + R + 20 < x0 || c.x - R - 20 > x1 || c.z + R + 20 < z0 || c.z - R - 20 > z1) continue;
            int lv = latLevel(i, j); pts.clear(); for (int k = 0; k <= 28; k++) { double a = k * 6.2831853 / 28; DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; pts.push_back(p); }
            addLine(out, pts, ledgeHW(lv == 2 ? 2 : 3), lv == 2 ? 3 : 4, false);
        }
    }
}

// ------------------------------------------------------------------ graph view of the roads (routes, races, traffic)
struct NodeId { int t, i, j; };   // t 0: a highway node off the lattice (cell i,j); t 1: a lattice corner (i,j)
static inline bool operator==(NodeId a, NodeId b) { return a.t == b.t && a.i == b.i && a.j == b.j; }
static inline u64 nkey(NodeId n) { return ((u64)(n.t & 1) << 63) ^ ckey(n.i, n.j); }
static NodeId hnodeId(int ci, int cj) { HNode h = hnode(ci, cj); NodeId n; if (h.snapped) { n.t = 1; n.i = h.li; n.j = h.lj; } else { n.t = 0; n.i = ci; n.j = cj; } return n; }
static DP nodePos(NodeId n) { if (n.t == 1) return latPos(n.i, n.j); HNode h = hnode(n.i, n.j); DP p = { h.x, h.z }; return p; }
struct GEdge { NodeId to; int kind; float hw; int ei, ej, edir; bool hwy, rev; double len; };
static double edgeLen(const GEdge& e);
static void edgesOf(NodeId n, std::vector<GEdge>& out) {
    out.clear();
    auto addH = [&](int ci, int cj, int dir, bool rev) {
        int k = hedgeKind(ci, cj, dir); if (!k) return; GEdge e; e.kind = k; e.hw = hedgeHW(k); e.ei = ci; e.ej = cj; e.edir = dir; e.hwy = true; e.rev = rev;
        e.to = rev ? hnodeId(ci, cj) : (dir == 0 ? hnodeId(ci + 1, cj) : hnodeId(ci, cj + 1)); e.len = edgeLen(e); out.push_back(e);
    };
    auto addHighways = [&](int ci, int cj) { addH(ci, cj, 0, false); addH(ci - 1, cj, 0, true); addH(ci, cj, 1, false); addH(ci, cj - 1, 1, true); };
    if (n.t == 0) { addHighways(n.i, n.j); return; }
    auto addL = [&](int i, int j, int dir, bool rev) {
        int k = ledgeKind(i, j, dir); if (!k) return; GEdge e; e.kind = k == 2 ? 3 : 4; e.hw = ledgeHW(k); e.ei = i; e.ej = j; e.edir = dir; e.hwy = false; e.rev = rev;
        int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); NodeId t; t.t = 1; if (rev) { t.i = ai; t.j = aj; } else { t.i = bi; t.j = bj; } e.to = t; e.len = edgeLen(e); out.push_back(e);
    };
    addL(n.i, n.j, 0, false); addL(n.i - 1, n.j, 0, true); addL(n.i, n.j, 1, false); addL(n.i, n.j - 1, 1, true);
    addL(n.i, n.j, 2, false); addL(n.i - 1, n.j - 1, 2, true); addL(n.i, n.j - 1, 3, false); addL(n.i - 1, n.j, 3, true);   // diagonals
    int ci = fdiv(n.i * (int)LAT + (int)LAT / 2 - 1, (int)CELL), cj = fdiv(n.j * (int)LAT, (int)CELL);   // which cell could own this corner
    for (int dc = -1; dc <= 1; dc++) for (int dd = -1; dd <= 1; dd++) { HNode h = hnode(ci + dc, cj + dd); if (h.snapped && h.li == n.i && h.lj == n.j) addHighways(ci + dc, cj + dd); }
}
// the points of an edge, from its start node to its end node as seen by the caller
static void edgePts(const GEdge& e, std::vector<DP>& out) {
    if (e.hwy) hedgePts(e.ei, e.ej, e.edir, out);
    else { ledgePts(e.ei, e.ej, e.edir, out); int ai, aj, bi, bj; ledgeEnds(e.ei, e.ej, e.edir, ai, aj, bi, bj);
        if (e.rev) { std::reverse(out.begin(), out.end()); roundEnds(out, bi, bj, ai, aj, true); } else roundEnds(out, ai, aj, bi, bj, true); return; }
    if (e.rev) std::reverse(out.begin(), out.end());
}
// a whole route's centre line: the edges in order, and at each roundabout the ring itself (anticlockwise, as traffic
// drives it) from where one street enters to where the next leaves. closed: the last edge comes back to the first.
static void routePts(const std::vector<GEdge>& es, std::vector<DP>& raw, bool closed, std::vector<int>* who = 0) {
    raw.clear(); if (who) who->clear(); std::vector<DP> pts; size_t n = es.size(); int curE = 0;
    auto put = [&](DP p) { raw.push_back(p); if (who) who->push_back(curE); };
    auto ringAt = [](const NodeId& nd) { return nd.t == 1 && latRound(nd.i, nd.j); };
    auto arcTo = [&](const NodeId& nd, DP to) {
        DP c = latPos(nd.i, nd.j); double R = roundR(nd.i, nd.j); DP fr = raw.back();
        double a0 = atan2(fr.z - c.z, fr.x - c.x), a1 = atan2(to.z - c.z, to.x - c.x); while (a1 < a0 + 0.05) a1 += 2 * PI;
        int k = (int)((a1 - a0) / 0.25) + 1; for (int q = 1; q < k; q++) { double a = a0 + (a1 - a0) * q / k; DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; put(p); }
    };
    for (size_t k = 0; k < n; k++) {
        const GEdge& e = es[k]; curE = (int)k;
        if (e.hwy) edgePts(e, pts);
        else { ledgePts(e.ei, e.ej, e.edir, pts); int ai, aj, bi, bj; ledgeEnds(e.ei, e.ej, e.edir, ai, aj, bi, bj);
            if (e.rev) { std::reverse(pts.begin(), pts.end()); roundEnds(pts, bi, bj, ai, aj, false); } else roundEnds(pts, ai, aj, bi, bj, false); }
        if (pts.empty()) continue;
        if (!raw.empty() && k > 0 && ringAt(es[k - 1].to)) arcTo(es[k - 1].to, pts[0]);
        for (size_t i = raw.empty() ? 0 : 1; i < pts.size(); i++) put(pts[i]);
    }
    if (closed && n && !raw.empty()) { curE = (int)n - 1; if (ringAt(es[n - 1].to)) arcTo(es[n - 1].to, raw[0]); put(raw[0]); }
}
static double edgeLen(const GEdge& e) {
    std::vector<DP> p; if (e.hwy) hedgePts(e.ei, e.ej, e.edir, p); else edgePts(e, p); double s = 0;
    for (size_t i = 1; i < p.size(); i++) s += sqrt((p[i].x - p[i - 1].x) * (p[i].x - p[i - 1].x) + (p[i].z - p[i - 1].z) * (p[i].z - p[i - 1].z)); return s;
}
// nearest graph node with at least one edge, searching outward
static bool nearestNode(double x, double z, NodeId& best) {
    double bd = 1e18; bool ok = false; std::vector<GEdge> ed;
    int ci = (int)floor(x / CELL), cj = (int)floor(z / CELL);
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { NodeId n = hnodeId(ci + a, cj + b); edgesOf(n, ed); if (ed.empty()) continue; DP p = nodePos(n); double d = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z); if (d < bd) { bd = d; best = n; ok = true; } }
    int li = (int)floor(x / LAT + 0.5), lj = (int)floor(z / LAT + 0.5);
    for (int a = -3; a <= 3; a++) for (int b = -3; b <= 3; b++) { NodeId n = { 1, li + a, lj + b }; DP p = nodePos(n); double d = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z); if (d >= bd) continue; edgesOf(n, ed); if (ed.empty()) continue; bd = d; best = n; ok = true; }
    return ok;
}

// ------------------------------------------------------------------ points of interest (one per highway node)
enum PoiType { POI_NONE, POI_RACE, POI_GARAGE, POI_TRAP, POI_VISTA };
enum RaceKind { RK_CHECKPOINT, RK_CIRCUIT, RK_BLITZ };
struct Poi { int type, ci, cj; double x, z; int raceKind; float y; };
static bool poiAt(int ci, int cj, Poi& p) {
    p.type = POI_NONE; p.ci = ci; p.cj = cj; HNode h = hnode(ci, cj); NodeId id = hnodeId(ci, cj);
    std::vector<GEdge> ed; edgesOf(id, ed); if (ed.empty()) return false;
    u32 r = hash2(ci, cj, g_seed + 50); float f = (r >> 8) * (1.0f / 16777216.0f);
    Bio b = bioAt(h.x, h.z); bool town = b.urban > SUB_T;
    p.x = h.x; p.z = h.z; p.raceKind = RK_CHECKPOINT;
    if (ci == 0 && cj == 0) p.type = POI_GARAGE;
    else if (f < (town ? 0.3f : 0.12f)) p.type = POI_GARAGE;
    else if (f < 0.68f) { p.type = POI_RACE; u32 k = r % 10; p.raceKind = town ? (k < 4 ? RK_CIRCUIT : k < 7 ? RK_CHECKPOINT : RK_BLITZ) : (k < 5 ? RK_CHECKPOINT : k < 9 ? RK_BLITZ : RK_CIRCUIT); }
    else if (b.mount > 0.4f && f < 0.85f) p.type = POI_VISTA;
    else if (!town && f < 0.8f) p.type = POI_TRAP;
    if (p.type == POI_GARAGE || p.type == POI_VISTA) { p.x = h.x + 22; p.z = h.z + 22; }   // off the junction, in the corner between roads
    if (p.type == POI_TRAP) {   // half way along the first highway out of here
        for (const GEdge& e : ed) if (e.hwy) { std::vector<DP> pts; edgePts(e, pts); DP m = pts[pts.size() / 2]; p.x = m.x; p.z = m.z; break; }
        if (p.x == h.x && p.z == h.z) p.type = POI_NONE;
    }
    p.y = roadY(p.x, p.z);
    return p.type != POI_NONE;
}
static inline u64 poiKey(int ci, int cj) { return ckey(ci, cj); }

// ------------------------------------------------------------------ meshing helpers
struct C3 { u8 r, g, b; };
static inline C3 col3(float r, float g, float b) { C3 c = { (u8)clampf(r * 255 + 0.5f, 0, 255), (u8)clampf(g * 255 + 0.5f, 0, 255), (u8)clampf(b * 255 + 0.5f, 0, 255) }; return c; }
static inline C3 colv(vec3 c) { return col3(c.x, c.y, c.z); }
struct MB {
    std::vector<Vtx>* v;
    void vert(vec3 p, vec3 n, C3 c, u8 m) { Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.nx = (i8)clampf(n.x * 127, -127, 127); x.ny = (i8)clampf(n.y * 127, -127, 127); x.nz = (i8)clampf(n.z * 127, -127, 127); x.pad = 0; x.r = c.r; x.g = c.g; x.b = c.b; x.m = m; v->push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 n, C3 col, u8 m) { vert(a, n, col, m); vert(b, n, col, m); vert(c, n, col, m); }
    void triA(vec3 a, vec3 b, vec3 c, C3 col, u8 m) { tri(a, b, c, norm(cross(b - a, c - a)), col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, C3 col, u8 m) { vec3 n = norm(cross(b - a, c - a)); tri(a, b, c, n, col, m); tri(a, c, d, n, col, m); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, C3 col, u8 m) { tri(a, b, c, n, col, m); tri(a, c, d, n, col, m); }
    void quadS(vec3 a, vec3 b, vec3 c, vec3 d, vec3 na, vec3 nb, vec3 nc, vec3 nd, C3 col, u8 m) { vert(a, na, col, m); vert(b, nb, col, m); vert(c, nc, col, m); vert(a, na, col, m); vert(c, nc, col, m); vert(d, nd, col, m); }   // smooth shaded
    // a box from y0 to y1, half sizes hx/hz, turned by yaw about its centre
    void box(float cx, float cz, float y0, float y1, float hx, float hz, float yaw, C3 col, u8 m, C3 tc, u8 tm, bool bottom = false) {
        float c = cosf(yaw), s = sinf(yaw); vec3 ax = V(c, 0, s), az = V(-s, 0, c), ctr = V(cx, 0, cz);
        vec3 p[8]; for (int i = 0; i < 8; i++) { float sx = (i & 1) ? hx : -hx, sz = (i & 2) ? hz : -hz; p[i] = ctr + ax * sx + az * sz; p[i].y = (i & 4) ? y1 : y0; }
        quadN(p[0], p[1], p[5], p[4], -az, col, m); quadN(p[3], p[2], p[6], p[7], az, col, m); quadN(p[2], p[0], p[4], p[6], -ax, col, m); quadN(p[1], p[3], p[7], p[5], ax, col, m);
        quadN(p[4], p[5], p[7], p[6], V(0, 1, 0), tc, tm); if (bottom) quadN(p[0], p[2], p[3], p[1], V(0, -1, 0), col, m);
    }
    void prism(vec3 base, float h, float r0, float r1, int sides, C3 col, u8 m, bool cap, float rot = 0) {
        for (int i = 0; i < sides; i++) {
            float a0 = rot + i * 2 * PI / sides, a1 = rot + (i + 1) * 2 * PI / sides; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 nn = norm(d0 + d1 + V(0, (r0 - r1) / tmax(h, 0.01f), 0));
            vec3 a = base + d0 * r0, b = base + d1 * r0, c = base + d1 * r1 + V(0, h, 0), d = base + d0 * r1 + V(0, h, 0);
            if (r1 > 0.001f) quadN(a, b, c, d, nn, col, m); else tri(a, b, c, nn, col, m);
            if (cap && r1 > 0.001f) tri(base + V(0, h, 0), d, c, V(0, 1, 0), col, m);
        }
    }
    // a gabled roof over a w x d footprint; the ridge runs along x when alongX
    void gable(float cx, float cz, float y0, float y1, float hx, float hz, bool alongX, C3 col, u8 m, C3 endCol, u8 endM) {
        float o = 0.5f;
        if (alongX) {
            vec3 a = V(cx - hx - o, y0, cz - hz - o), b = V(cx + hx + o, y0, cz - hz - o), c = V(cx + hx + o, y1, cz), d = V(cx - hx - o, y1, cz);
            vec3 e = V(cx - hx - o, y0, cz + hz + o), f = V(cx + hx + o, y0, cz + hz + o);
            quad(a, b, c, d, col, m); quad(f, e, d, c, col, m);
            tri(V(cx - hx, y0, cz - hz), V(cx - hx, y0, cz + hz), V(cx - hx, y1, cz), V(-1, 0, 0), endCol, endM); tri(V(cx + hx, y0, cz - hz), V(cx + hx, y0, cz + hz), V(cx + hx, y1, cz), V(1, 0, 0), endCol, endM);
        } else {
            vec3 a = V(cx - hx - o, y0, cz - hz - o), b = V(cx - hx - o, y0, cz + hz + o), c = V(cx, y1, cz + hz + o), d = V(cx, y1, cz - hz - o);
            vec3 e = V(cx + hx + o, y0, cz - hz - o), f = V(cx + hx + o, y0, cz + hz + o);
            quad(a, b, c, d, col, m); quad(f, e, d, c, col, m);
            tri(V(cx - hx, y0, cz - hz), V(cx + hx, y0, cz - hz), V(cx, y1, cz - hz), V(0, 0, -1), endCol, endM); tri(V(cx - hx, y0, cz + hz), V(cx + hx, y0, cz + hz), V(cx, y1, cz + hz), V(0, 0, 1), endCol, endM);
        }
    }
    void blob(vec3 c, float rx, float ry, float rz, C3 col, u8 m, u32& s) {   // a lumpy octahedron (a tree crown, a bush)
        vec3 p[6] = { V(rx, 0, 0), V(-rx, 0, 0), V(0, ry, 0), V(0, -ry * 0.7f, 0), V(0, 0, rz), V(0, 0, -rz) };
        for (int i = 0; i < 6; i++) p[i] = c + p[i] * (0.8f + 0.4f * rnd01(s));
        int f[8][3] = { {0,2,4},{4,2,1},{1,2,5},{5,2,0},{4,3,0},{1,3,4},{5,3,1},{0,3,5} };
        for (int i = 0; i < 8; i++) { vec3 a = p[f[i][0]], b = p[f[i][1]], d = p[f[i][2]]; vec3 n = norm((a + b + d) * (1.0f / 3) - c); tri(a, b, d, n, col, m); }
    }
};

// ------------------------------------------------------------------ chunk data
struct RSeg { float ax, az, bx, bz, ay, by, hw; u8 kind; };
struct Box2 { float x0, z0, x1, z1, y1; };
struct Circ { float x, z, r; };
struct Lamp { float x, y, z; u8 kind; };   // kind 0 street light (warm), 1 neon/shop (cool)
struct Pad { float x, z, r, y; };
struct MapTile { u32 col[16]; std::vector<float> roads; };   // roads: x0 z0 x1 z1 kind, chunk-local
struct ChunkData {
    int cx, cz, lod; u32 gen;
    std::vector<Vtx> verts;
    std::vector<float> hgrid; std::vector<u8> surf;   // (FINE_N+1)^2, fine level only
    std::vector<RSeg> segs; std::vector<std::vector<u16>> bucket;   // 8x8 buckets of 20 m
    std::vector<Box2> boxes; std::vector<Circ> circs; std::vector<Lamp> lamps;
    struct RampRef { float x, z, dx, dz, y, len, wid, hgt; u8 kind; }; std::vector<RampRef> ramps;
    struct Prop { float x, y, z, yaw; u8 kind; }; std::vector<Prop> props;   // knockable cones, barrels, hay bales (drawn and simulated by the game)
    // trees near the player are billboard sprites, drawn by the game facing the camera each frame
    struct Spr { float x, y, z, h, w; u8 kind, r, g, b, seed; }; std::vector<Spr> sprites;
    MapTile tile; bool hasWater;
};
typedef ChunkData::Spr Sprite;
enum { SP_TREE, SP_PALM, SP_PINE, SP_SNOWPINE };
static thread_local std::vector<Sprite>* t_spr;   // set while a fine chunk is being built
static void addSprite(float x, float y, float z, float h, float w, int kind, C3 col, u32& s) { Sprite p = { x, y, z, h, w, (u8)kind, col.r, col.g, col.b, (u8)(rnd01(s) * 255) }; t_spr->push_back(p); }
enum Surf { SF_ROAD, SF_GRASS, SF_DIRT, SF_SAND, SF_SNOW, SF_ROCK, SF_CONCRETE };

// ------------------------------------------------------------------ stunt ramps beside the country roads
// (x,z) is the middle of the run-up edge, (dx,dz) the way you drive up it, y its base height. Heights are a pure
// function of the local position, so the mesh and the physics agree exactly.
typedef ChunkData::RampRef Ramp;
enum { RP_KICKER, RP_CURL, RP_TWIST_L, RP_TWIST_R, RP_TABLE, RP_COUNT };
static const char* RAMP_NAME[RP_COUNT] = { "KICKER", "CURL", "CORKSCREW", "CORKSCREW", "TABLE TOP" };
static const float RAMP_TAPER = 1.8f;
typedef ChunkData::Prop Prop;
static inline float roadEdge2(int kind) { return kind >= 3 ? (kind == 3 ? 2.8f : 1.6f) : 1.0f; }   // shoulder / pavement width
enum { PR_CONE, PR_BARREL, PR_HAY, PR_COUNT };
static float rampProfile(const Ramp& r, float s, float t) {   // height above r.y, or -1 off the ramp
    float hw = r.wid * 0.5f, at = fabsf(t); if (s < 0 || s > r.len || at > hw + RAMP_TAPER) return -1;
    float u = s / r.len, h;
    switch (r.kind) {
    case RP_KICKER: h = r.hgt * powf(u, 1.5f); break;
    case RP_CURL: h = r.hgt * powf(u, 2.2f); break;   // a steep curled lip: about one backflip at 90 km/h
    case RP_TWIST_L: case RP_TWIST_R: { float side = (r.kind == RP_TWIST_L ? -1.0f : 1.0f) * clampf(t / hw, -1, 1); h = r.hgt * powf(u, 1.7f) * (1 + 0.75f * side); break; }   // banked lip: a barrel roll
    default: h = r.hgt * smooth(0, 0.32f, u) * (1 - smooth(0.68f, 1.0f, u)); break;
    }
    if (at > hw) h *= 1 - (at - hw) / RAMP_TAPER;
    return tmax(h, 0.0f);
}
static inline void rampLocal(const Ramp& r, float lx, float lz, float& s, float& t) { float ex = lx - r.x, ez = lz - r.z; s = ex * r.dx + ez * r.dz; t = -ex * r.dz + ez * r.dx; }
static float rampTop(const std::vector<Ramp>& rs, float lx, float lz) {
    float best = -1e9f; for (const Ramp& r : rs) { float s, t; rampLocal(r, lx, lz, s, t); float h = rampProfile(r, s, t); if (h >= 0) best = tmax(best, r.y + h); } return best;
}
static void rampMesh(MB& mb, const Ramp& r) {
    float hw = r.wid * 0.5f, T = RAMP_TAPER; vec3 D = V(r.dx, 0, r.dz), S = V(-r.dz, 0, r.dx), O = V(r.x, r.y, r.z);
    auto P = [&](float s, float t) { float h = rampProfile(r, s, t); return O + D * s + S * t + V(0, tmax(h, 0.0f) + 0.02f, 0); };
    auto Q = [&](vec3 a, vec3 b, vec3 c, vec3 d, C3 col, u8 m) { vec3 n = norm(cross(b - a, c - a)); if (n.y < 0) n = -n; mb.quadN(a, b, c, d, n, col, m); };
    C3 wood = col3(0.7f, 0.53f, 0.33f), wood2 = col3(0.6f, 0.44f, 0.27f), side = col3(0.42f, 0.32f, 0.22f), haz = col3(0.95f, 0.72f, 0.08f), blk = col3(0.08f, 0.08f, 0.08f);
    int ns = r.kind == RP_TABLE ? 18 : 12; float lipS = r.kind == RP_TABLE ? -1.0f : r.len - 0.7f;
    for (int i = 0; i < ns; i++) {
        float s0 = r.len * i / ns, s1 = r.len * (i + 1) / ns; bool lip = s1 > lipS && lipS > 0;
        for (int k = 0; k < 4; k++) {   // four planks across the top
            float t0 = -hw + r.wid * k / 4, t1 = -hw + r.wid * (k + 1) / 4; C3 c = lip ? (((k + i) & 1) ? haz : blk) : ((k + i) & 1 ? wood : wood2);
            Q(P(s0, t0), P(s1, t0), P(s1, t1), P(s0, t1), c, lip ? 22 : 16);
        }
        for (int sd = -1; sd <= 1; sd += 2) { float a = hw * sd, b = (hw + T) * sd; Q(P(s0, a), P(s1, a), P(s1, b), P(s0, b), side, 16); }
    }
    if (r.kind != RP_TABLE) {   // the drop at the back, down into the ground
        for (int k = 0; k < 6; k++) { float t0 = -hw - T + (r.wid + 2 * T) * k / 6, t1 = -hw - T + (r.wid + 2 * T) * (k + 1) / 6; vec3 a = P(r.len - 0.001f, t0), b = P(r.len - 0.001f, t1);
            mb.quadN(a, b, V(b.x, r.y - 1.5f, b.z), V(a.x, r.y - 1.5f, a.z), D, side, 16); }
        for (int sd = -1; sd <= 1; sd += 2) { vec3 a = O + D * (r.len - 0.3f) + S * (sd * (hw + 0.2f)); mb.box(a.x, a.z, r.y - 1, rampProfile(r, r.len - 0.001f, sd * hw) + r.y + 0.9f, 0.12f, 0.12f, 0, blk, 22, haz, 22); }   // marker posts
    }
}

static inline float segDist(float px, float pz, const RSeg& s, float& t) {
    float dx = s.bx - s.ax, dz = s.bz - s.az, l2 = dx * dx + dz * dz; t = l2 > 1e-6f ? clampf(((px - s.ax) * dx + (pz - s.az) * dz) / l2, 0, 1) : 0;
    float qx = s.ax + dx * t - px, qz = s.az + dz * t - pz; return sqrtf(qx * qx + qz * qz);
}

static vec3 groundColor(double x, double z, const Bio& b, float h, float base, float roadD, int* surf) {
    vec3 grass = mix(V(0.29f, 0.45f, 0.15f), V(0.55f, 0.52f, 0.27f), smooth(0.47f, 0.6f, b.temp));
    vec3 c = grass; int sf = SF_GRASS;
    c = mix(c, V(0.17f, 0.29f, 0.09f), b.forest);
    if (b.farm > 0.4f) {
        int fi = (int)floor(x / 72.0), fj = (int)floor(z / 48.0); u32 hh = hash2(fi, fj, g_seed + 60); vec3 crops[6] = { V(0.8f, 0.68f, 0.32f), V(0.34f, 0.55f, 0.16f), V(0.42f, 0.31f, 0.2f), V(0.68f, 0.62f, 0.3f), V(0.46f, 0.6f, 0.2f), V(0.55f, 0.42f, 0.25f) };
        vec3 crop = crops[hh % 6]; float edge = (float)tmin(tmin(fmod(fabs(x), 72.0), 72 - fmod(fabs(x), 72.0)), tmin(fmod(fabs(z), 48.0), 48 - fmod(fabs(z), 48.0)));
        if (edge > 2.5f) c = mix(c, crop, smooth(0.4f, 0.6f, b.farm)); if ((hh % 6) == 2) sf = SF_DIRT;
    }
    if (b.desert > 0.01f) { vec3 sand = V(0.84f, 0.65f, 0.43f); vec3 red = V(0.7f, 0.39f, 0.25f); vec3 d = mix(sand, red, smooth(6, 18, h - base)); c = mix(c, d, smooth(0.2f, 0.6f, b.desert)); if (b.desert > 0.5f) sf = SF_SAND; }
    float alp = smooth(base + 60, base + 160, h) * b.mount; c = mix(c, V(0.44f, 0.42f, 0.39f), alp * 0.85f); if (alp > 0.5f) sf = SF_ROCK;
    float snow = smooth(SNOWLINE - 15 + vnoise(x / 60.0, z / 60.0, g_seed + 61) * 40, SNOWLINE + 15, h); if (snow > 0.01f) { c = mix(c, V(0.93f, 0.95f, 0.98f), snow); if (snow > 0.5f) sf = SF_SNOW; }
    if (h < 3.5f && base < 12 && b.desert < 0.5f) { c = mix(c, V(0.86f, 0.79f, 0.6f), smooth(3.5f, 1.5f, h)); if (h < 2.5f) sf = SF_SAND; }
    if (h < 0) c = mix(c, V(0.45f, 0.42f, 0.33f), smooth(0, -3, h));
    float uw = urbanW(b);
    if (uw > 0.01f) {
        // town blocks are bright play-mat lawns between the roads
        vec3 u = mix(V(0.1f, 0.3f, 0.2f), V(0.14f, 0.36f, 0.22f), vnoise(x / 30.0, z / 30.0, g_seed + 71)); c = mix(c, u, uw);   // deep green lawns
    }
    if (roadD < 7) { c = mix(c, V(0.45f, 0.4f, 0.33f), smooth(7, 2, roadD) * 0.5f); }
    if (surf) *surf = sf; return c;
}

// ------------------------------------------------------------------ props
static C3 jitterC(vec3 c, u32& s, float k) { float f = 1 + (rnd01(s) - 0.5f) * k; return colv(c * f); }
static void tree(MB& mb, float x, float y, float z, float sc, u32& s, std::vector<Circ>* cc, bool lowDetail) {
    C3 bark = jitterC(V(0.33f, 0.24f, 0.16f), s, 0.2f); C3 leaf = jitterC(V(0.2f + rnd01(s) * 0.12f, 0.36f + rnd01(s) * 0.12f, 0.1f), s, 0.2f);
    float h = (3 + rnd01(s) * 2.5f) * sc;
    if (t_spr && !lowDetail) { addSprite(x, y, z, h + 3.4f * sc, 2.4f * sc, SP_TREE, leaf, s); if (cc) { Circ c = { x, z, 0.35f * sc }; cc->push_back(c); } return; }
    if (lowDetail) { mb.blob(V(x, y + h * 1.2f, z), 2.2f * sc, 2.6f * sc, 2.2f * sc, leaf, 15, s); return; }
    mb.prism(V(x, y - 0.3f, z), h + 0.3f, 0.22f * sc, 0.14f * sc, 5, bark, 16, false);
    mb.blob(V(x, y + h + 0.8f * sc, z), 2.3f * sc, 2.4f * sc, 2.3f * sc, leaf, 15, s);
    mb.blob(V(x + (rnd01(s) - 0.5f) * 1.5f * sc, y + h + 2.0f * sc, z + (rnd01(s) - 0.5f) * 1.5f * sc), 1.6f * sc, 1.7f * sc, 1.6f * sc, leaf, 15, s);
    if (cc) { Circ c = { x, z, 0.35f * sc }; cc->push_back(c); }
}
// a palm: a tall leaning trunk and a crown of drooping fronds
static void palm(MB& mb, float x, float y, float z, float sc, u32& s, std::vector<Circ>* cc, bool lowDetail) {
    C3 bark = jitterC(V(0.3f, 0.25f, 0.2f), s, 0.15f), leaf = jitterC(V(0.07f, 0.3f, 0.22f), s, 0.2f);
    float h = (7 + rnd01(s) * 5) * sc, lean = (rnd01(s) - 0.5f) * 0.3f, la = rnd01(s) * 2 * PI; int seg = lowDetail ? 2 : 5;
    if (t_spr && !lowDetail) { addSprite(x, y, z, h, 3.6f * sc, SP_PALM, leaf, s); if (cc) { Circ c = { x, z, 0.32f * sc }; cc->push_back(c); } return; }
    auto at = [&](float t) { return V(x + cosf(la) * lean * h * t * t, y + h * t, z + sinf(la) * lean * h * t * t); };
    for (int k = 0; k < seg; k++) { vec3 a = at(k / (float)seg); mb.prism(a - V(0, k ? 0.05f : 0.3f, 0), h / seg + (k ? 0.1f : 0.3f), 0.26f * sc * (1 - 0.3f * k / seg), 0.24f * sc * (1 - 0.3f * (k + 1) / seg), 5, bark, 16, false); }
    vec3 top = at(1); int n = lowDetail ? 5 : 8;
    for (int i = 0; i < n; i++) { float a = i * 2 * PI / n + rnd01(s) * 0.4f, len = (3.0f + rnd01(s) * 1.2f) * sc, droop = (0.8f + rnd01(s) * 0.6f) * sc;
        vec3 d = V(cosf(a), 0, sinf(a)), sv = V(-d.z, 0, d.x) * (0.55f * sc), M = top + d * (len * 0.5f) + V(0, 0.35f * sc, 0), T = top + d * len - V(0, droop, 0);
        vec3 n1 = norm(cross(M - sv - top, T - top)); if (n1.y < 0) n1 = -n1; mb.tri(top, M - sv, T, n1, leaf, 15); mb.tri(top, T, M + sv, n1, leaf, 15); }
    if (!lowDetail) mb.blob(top - V(0, 0.25f * sc, 0), 0.45f * sc, 0.35f * sc, 0.45f * sc, col3(0.2f, 0.15f, 0.08f), 16, s);
    if (cc) { Circ c = { x, z, 0.32f * sc }; cc->push_back(c); }
}
static void pine(MB& mb, float x, float y, float z, float sc, u32& s, std::vector<Circ>* cc, bool lowDetail, bool snowy) {
    C3 bark = jitterC(V(0.3f, 0.22f, 0.15f), s, 0.2f); C3 leaf = jitterC(V(0.1f, 0.25f, 0.14f), s, 0.25f); if (snowy) leaf = jitterC(V(0.7f, 0.76f, 0.76f), s, 0.1f);
    float h = (7 + rnd01(s) * 6) * sc;
    if (t_spr && !lowDetail) { addSprite(x, y, z, h, 2.6f * sc, snowy ? SP_SNOWPINE : SP_PINE, leaf, s); if (cc) { Circ c = { x, z, 0.4f * sc }; cc->push_back(c); } return; }
    if (lowDetail) { mb.prism(V(x, y, z), h, 2.4f * sc, 0, 4, leaf, 15, false, rnd01(s)); return; }
    mb.prism(V(x, y - 0.3f, z), h * 0.35f, 0.25f * sc, 0.2f * sc, 5, bark, 16, false);
    for (int k = 0; k < 3; k++) { float b = h * (0.2f + k * 0.24f), r = (2.6f - k * 0.65f) * sc; mb.prism(V(x, y + b, z), h * 0.42f, r, 0, 7, leaf, 15, false, rnd01(s) * 3); }
    if (cc) { Circ c = { x, z, 0.4f * sc }; cc->push_back(c); }
}
static void palm(MB& mb, float x, float y, float z, float sc, u32& s, std::vector<Circ>* cc) {
    C3 bark = jitterC(V(0.48f, 0.38f, 0.26f), s, 0.2f); C3 leaf = jitterC(V(0.22f, 0.45f, 0.14f), s, 0.2f);
    float h = (7 + rnd01(s) * 4) * sc, lean = (rnd01(s) - 0.5f) * 1.5f; vec3 top = V(x + lean, y + h, z);
    if (t_spr) { addSprite(x, y, z, h, 4.0f * sc, SP_PALM, leaf, s); if (cc) { Circ c = { x, z, 0.3f * sc }; cc->push_back(c); } return; }
    for (int k = 0; k < 4; k++) { float t0 = k / 4.0f, t1 = (k + 1) / 4.0f; vec3 a = V(x + lean * t0 * t0, y + h * t0, z), b = V(x + lean * t1 * t1, y + h * t1, z); mb.prism(a, b.y - a.y, 0.22f * sc, 0.18f * sc, 5, bark, 16, false, (b.x - a.x)); }
    for (int k = 0; k < 7; k++) { float a = k * 2 * PI / 7 + rnd01(s); vec3 d = V(cosf(a), 0, sinf(a)), sd = V(-d.z, 0, d.x); vec3 mid = top + d * 2.2f * sc + V(0, 0.6f, 0), tip = top + d * 4.2f * sc - V(0, 1.4f * sc, 0);
        mb.triA(top - sd * 0.25f, top + sd * 0.25f, mid + sd * 0.7f, leaf, 15); mb.triA(top - sd * 0.25f, mid + sd * 0.7f, mid - sd * 0.7f, leaf, 15); mb.triA(mid - sd * 0.7f, mid + sd * 0.7f, tip, leaf, 15); }
    if (cc) { Circ c = { x, z, 0.3f * sc }; cc->push_back(c); }
}
static void cactus(MB& mb, float x, float y, float z, u32& s, std::vector<Circ>* cc) {
    C3 g = jitterC(V(0.3f, 0.48f, 0.22f), s, 0.2f); float h = 3 + rnd01(s) * 3;
    mb.prism(V(x, y - 0.2f, z), h, 0.35f, 0.3f, 6, g, 15, true);
    for (int k = 0; k < 2; k++) { if (rnd01(s) < 0.3f) continue; float side = k ? 1.0f : -1.0f, ay = y + 1 + rnd01(s) * (h - 2); float ex = x + side * 0.9f;
        mb.box(x + side * 0.5f, z, ay, ay + 0.45f, 0.5f, 0.2f, 0, g, 15, g, 15); mb.prism(V(ex, ay, z), 1.2f + rnd01(s), 0.22f, 0.2f, 5, g, 15, true); }
    if (cc) { Circ c = { x, z, 0.4f }; cc->push_back(c); }
}
static void rock(MB& mb, float x, float y, float z, float sc, vec3 tint, u32& s, std::vector<Circ>* cc) {
    C3 c = jitterC(tint, s, 0.25f); mb.blob(V(x, y + sc * 0.3f, z), sc * 1.3f, sc, sc * 1.1f, c, 17, s);
    if (cc && sc > 0.8f) { Circ k = { x, z, sc * 1.0f }; cc->push_back(k); }
}
static void streetLamp(MB& mb, float x, float y, float z, float dirx, float dirz, std::vector<Circ>* cc, std::vector<Lamp>* lamps) {
    C3 pole = col3(0.3f, 0.31f, 0.33f);
    mb.prism(V(x, y, z), 7.5f, 0.12f, 0.09f, 5, pole, 12, false);
    vec3 a = V(x, y + 7.4f, z), b = V(x + dirx * 1.8f, y + 7.6f, z + dirz * 1.8f);
    mb.box((a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f, y + 7.35f, y + 7.5f, fabsf(dirx) * 0.9f + 0.06f, fabsf(dirz) * 0.9f + 0.06f, 0, pole, 12, pole, 12);
    mb.box(b.x, b.z, y + 7.2f, y + 7.38f, 0.35f, 0.35f, 0, col3(1.0f, 0.82f, 0.55f), 18, pole, 12);
    if (cc) { Circ c = { x, z, 0.2f }; cc->push_back(c); }
    if (lamps) { Lamp l = { b.x, y + 7.0f, b.z, 0 }; lamps->push_back(l); }
}
static const vec3 FACADES[] = { {0.72f,0.7f,0.66f}, {0.62f,0.6f,0.58f}, {0.78f,0.74f,0.66f}, {0.5f,0.52f,0.55f}, {0.68f,0.62f,0.55f}, {0.82f,0.8f,0.76f} };
static const vec3 GLASS[] = { {0.35f,0.5f,0.62f}, {0.3f,0.55f,0.5f}, {0.55f,0.45f,0.32f}, {0.4f,0.42f,0.48f} };
static const vec3 BRICK[] = { {0.58f,0.3f,0.22f}, {0.66f,0.42f,0.3f}, {0.5f,0.36f,0.3f}, {0.72f,0.6f,0.45f} };
static const vec3 HOUSE[] = { {0.92f,0.9f,0.82f}, {0.78f,0.84f,0.9f}, {0.95f,0.85f,0.65f}, {0.75f,0.85f,0.72f}, {0.88f,0.72f,0.66f}, {0.8f,0.78f,0.74f}, {0.98f,0.95f,0.92f}, {0.65f,0.72f,0.8f} };
static const vec3 ROOFS[] = { {0.35f,0.22f,0.18f}, {0.25f,0.25f,0.28f}, {0.45f,0.3f,0.22f}, {0.3f,0.35f,0.4f}, {0.5f,0.25f,0.2f} };
static void tower(MB& mb, float cx, float cz, float y, float hx, float hz, float h, u32& s, std::vector<Box2>* bx, std::vector<Lamp>* lamps, bool low) {
    int kind = h > 45 ? (rnd01(s) < 0.55f ? 7 : 6) : (h < 22 && rnd01(s) < 0.6f ? 21 : 6);
    vec3 base = kind == 7 ? GLASS[rnd32(s) % 4] : kind == 21 ? BRICK[rnd32(s) % 4] : FACADES[rnd32(s) % 6]; C3 col = jitterC(base, s, 0.12f), roof = col3(0.2f, 0.2f, 0.21f);
    mb.box(cx, cz, y - 2, y + h, hx, hz, 0, col, (u8)kind, roof, 5);
    if (bx) { Box2 b = { cx - hx, cz - hz, cx + hx, cz + hz, y + h }; bx->push_back(b); }
    if (low) return;
    float top = y + h;
    if (h > 50 && rnd01(s) < 0.6f) {   // a setback tier and a spire
        float h2 = h * (0.15f + rnd01(s) * 0.3f), sx = hx * (0.55f + rnd01(s) * 0.25f), sz = hz * (0.55f + rnd01(s) * 0.25f);
        mb.box(cx, cz, top, top + h2, sx, sz, 0, col, (u8)kind, roof, 5); top += h2;
        if (rnd01(s) < 0.6f) { mb.prism(V(cx, top, cz), 8 + rnd01(s) * 18, 0.4f, 0.05f, 4, col3(0.6f, 0.6f, 0.62f), 12, false); mb.box(cx, cz, top + 6, top + 6.6f, 0.4f, 0.4f, 0, col3(1, 0.1f, 0.05f), 14, col3(1, 0.1f, 0.05f), 14); }
    } else {
        mb.box(cx, cz, top, top + 1.1f, hx, hz, 0, col3(0.55f, 0.55f, 0.55f), 5, roof, 5);   // parapet
        for (int k = 0; k < 2; k++) { float ax = cx + (rnd01(s) - 0.5f) * hx, az = cz + (rnd01(s) - 0.5f) * hz; mb.box(ax, az, top, top + 1.8f + rnd01(s) * 2, 1.2f + rnd01(s) * 1.5f, 1 + rnd01(s), 0, col3(0.62f, 0.63f, 0.64f), 12, col3(0.5f, 0.5f, 0.52f), 12); }
    }
    // a lit shop sign at street level on one face
    if (rnd01(s) < 0.55f) { static const vec3 NE[] = { {1,0.2f,0.5f}, {0.2f,0.9f,1}, {1,0.6f,0.1f}, {0.5f,1,0.3f}, {0.9f,0.3f,1} }; C3 nc = colv(NE[rnd32(s) % 5]); int f = rnd32(s) % 4; float w = 3 + rnd01(s) * 4;
        float sx = f < 2 ? cx : cx + (f == 2 ? -hx - 0.15f : hx + 0.15f), sz = f >= 2 ? cz : cz + (f == 0 ? -hz - 0.15f : hz + 0.15f);
        mb.box(sx, sz, y + 4.2f, y + 5.4f, f < 2 ? w : 0.1f, f < 2 ? 0.1f : w, 0, nc, 20, nc, 20);
        if (lamps) { Lamp l = { sx, y + 4.8f, sz, 1 }; lamps->push_back(l); } }
}
static void house(MB& mb, float cx, float cz, float y, float hx, float hz, int face, u32& s, std::vector<Box2>* bx, bool low) {
    // face: which side looks at the street, 0 -z, 1 +z, 2 -x, 3 +x
    C3 wall = jitterC(HOUSE[rnd32(s) % 8], s, 0.08f), roof = jitterC(ROOFS[rnd32(s) % 5], s, 0.15f);
    float h = rnd01(s) < 0.4f ? 6.0f : 3.2f, rh = 2.2f + rnd01(s);
    mb.box(cx, cz, y - 1, y + h, hx, hz, 0, wall, 8, wall, 8);
    bool alongX = hx > hz; mb.gable(cx, cz, y + h, y + h + rh, hx, hz, alongX, roof, 9, wall, 8);
    if (bx) { Box2 b = { cx - hx, cz - hz, cx + hx, cz + hz, y + h + rh }; bx->push_back(b); }
    if (low) return;
    // door and windows on the street side, windows on the others
    vec3 fn = face == 0 ? V(0, 0, -1) : face == 1 ? V(0, 0, 1) : face == 2 ? V(-1, 0, 0) : V(1, 0, 0); vec3 ax = V(fabsf(fn.z), 0, fabsf(fn.x));
    float half = (face < 2) ? hx : hz, dep = (face < 2) ? hz : hx; vec3 fc = V(cx, y, cz) + fn * (dep + 0.03f);
    auto win = [&](vec3 c, float w, float hh, C3 col, u8 m) { mb.quadN(c - ax * w + V(0, -hh, 0), c + ax * w + V(0, -hh, 0), c + ax * w + V(0, hh, 0), c - ax * w + V(0, hh, 0), fn, col, m); };
    win(fc + V(0, 1.1f, 0), 0.55f, 1.1f, col3(0.35f, 0.22f, 0.15f), 16);
    for (int k = -1; k <= 1; k += 2) { win(fc + ax * (half * 0.55f * k) + V(0, 1.6f, 0), 0.75f, 0.6f, col3(0.1f, 0.1f, 0.1f), 23); if (h > 5) win(fc + ax * (half * 0.55f * k) + V(0, 4.6f, 0), 0.75f, 0.6f, col3(0.1f, 0.1f, 0.1f), 23); }
    if (rnd01(s) < 0.5f) mb.box(cx + hx * 0.5f, cz + hz * 0.3f, y + h, y + h + rh + 1.2f, 0.4f, 0.4f, 0, col3(0.5f, 0.32f, 0.26f), 21, col3(0.3f, 0.3f, 0.3f), 5);
}
static void garageBuilding(MB& mb, float cx, float cz, float y, std::vector<Box2>* bx, std::vector<Lamp>* lamps) {
    // a tuning shop: a big shed with a lit roller door facing the pad, and a sign on a pole
    C3 wall = col3(0.25f, 0.27f, 0.3f), trim = col3(1.0f, 0.4f, 0.1f);
    mb.box(cx, cz, y - 1, y + 7, 9, 7, 0, wall, 5, col3(0.2f, 0.2f, 0.22f), 5);
    mb.box(cx, cz, y + 6.5f, y + 7.4f, 9.2f, 7.2f, 0, trim, 14, trim, 14);
    mb.quadN(V(cx - 5, y, cz - 7.05f), V(cx + 5, y, cz - 7.05f), V(cx + 5, y + 5, cz - 7.05f), V(cx - 5, y + 5, cz - 7.05f), V(0, 0, -1), col3(0.9f, 0.85f, 0.7f), 18);
    mb.quadN(V(cx - 7.05f, y, cz - 4), V(cx - 7.05f, y, cz + 4), V(cx - 7.05f, y + 5, cz + 4), V(cx - 7.05f, y + 5, cz - 4), V(-1, 0, 0), col3(0.9f, 0.85f, 0.7f), 18);
    mb.prism(V(cx - 12, y, cz - 10), 9, 0.2f, 0.2f, 5, col3(0.4f, 0.4f, 0.42f), 12, false);
    mb.box(cx - 12, cz - 10, y + 9, y + 11.5f, 3.2f, 0.3f, 0, trim, 20, trim, 20);
    if (bx) { Box2 b = { cx - 9, cz - 7, cx + 9, cz + 7, y + 7 }; bx->push_back(b); }
    if (lamps) { Lamp l = { cx, y + 4, cz - 9, 1 }; lamps->push_back(l); Lamp l2 = { cx - 12, y + 10, cz - 10, 1 }; lamps->push_back(l2); }
}
static void vistaSign(MB& mb, float x, float y, float z) {
    mb.prism(V(x - 1.2f, y, z), 2.5f, 0.1f, 0.1f, 4, col3(0.4f, 0.3f, 0.2f), 16, false); mb.prism(V(x + 1.2f, y, z), 2.5f, 0.1f, 0.1f, 4, col3(0.4f, 0.3f, 0.2f), 16, false);
    mb.box(x, z, y + 1.6f, y + 2.6f, 1.5f, 0.08f, 0, col3(0.2f, 0.4f, 0.25f), 22, col3(0.3f, 0.3f, 0.3f), 16);
    mb.box(x, z + 3, y - 0.5f, y + 0.5f, 1.6f, 0.5f, 0, col3(0.45f, 0.33f, 0.22f), 16, col3(0.45f, 0.33f, 0.22f), 16);
}

// ------------------------------------------------------------------ building one chunk
static void buildChunk(ChunkData& cd) {
    HNodeCache hc; LatCache lc; RoundCache rcache; t_hn = &hc; t_lat = &lc; t_rnd = &rcache;
    const int cx = cd.cx, cz = cd.cz; const bool fine = cd.lod == 0; const double ox = cx * (double)CHUNK, oz = cz * (double)CHUNK;
    cd.sprites.clear(); t_spr = fine ? &cd.sprites : 0;
    const float M = 90;  // how far a road can reach to cut the terrain
    std::vector<RoadLine> lines; gatherRoads(ox - M, oz - M, ox + CHUNK + M, oz + CHUNK + M, lines);
    // segments (chunk-local), with base heights
    std::vector<RSeg> segs; std::vector<float> lineStart;
    for (const RoadLine& r : lines) for (size_t i = 0; i + 1 < r.p.size(); i++) {
        RSeg s; s.ax = (float)(r.p[i].x - ox); s.az = (float)(r.p[i].z - oz); s.bx = (float)(r.p[i + 1].x - ox); s.bz = (float)(r.p[i + 1].z - oz);
        if (tmax(s.ax, s.bx) < -M || tmin(s.ax, s.bx) > CHUNK + M || tmax(s.az, s.bz) < -M || tmin(s.az, s.bz) > CHUNK + M) continue;
        s.ay = roadY(r.p[i].x, r.p[i].z); s.by = roadY(r.p[i + 1].x, r.p[i + 1].z); s.hw = r.hw; s.kind = (u8)r.kind; segs.push_back(s);
    }
    // pads: flat ground around the points of interest that sit beside the road
    std::vector<Pad> pads; std::vector<Poi> pois;
    for (int ci = (int)floor(ox / CELL) - 1; ci <= (int)floor((ox + CHUNK) / CELL) + 1; ci++) for (int cj = (int)floor(oz / CELL) - 1; cj <= (int)floor((oz + CHUNK) / CELL) + 1; cj++) {
        Poi p; if (!poiAt(ci, cj, p)) continue; pois.push_back(p);
        if (p.type == POI_GARAGE || p.type == POI_VISTA) { Pad d = { (float)(p.x - ox), (float)(p.z - oz), p.type == POI_GARAGE ? 34.0f : 14.0f, p.y }; pads.push_back(d); }
    }
    auto nearestRoad = [&](float lx, float lz, float& ry, float& hw) { float best = 1e9f; ry = 0; hw = 0;
        for (const RSeg& s : segs) { if (lx < tmin(s.ax, s.bx) - M || lx > tmax(s.ax, s.bx) + M || lz < tmin(s.az, s.bz) - M || lz > tmax(s.az, s.bz) + M) continue; float t, d = segDist(lx, lz, s, t) - s.hw; if (d < best) { best = d; ry = lerpf(s.ay, s.by, t); hw = s.hw; } }
        for (const Pad& p : pads) { float d = len2d(lx - p.x, lz - p.z) - p.r; if (d < best) { best = d; ry = p.y; hw = p.r; } }
        return best; };
    // ---- stunt ramps: out in the open country, a short hop off the side of a road, pointing along it. Chosen before
    // the terrain is built so the ground under each one (and its run-up) can be levelled.
    auto terrainH = [&](float lx, float lz) { double wx = ox + lx, wz = oz + lz; Bio b = bioAt(wx, wz); float raw = baseH(wx, wz, b) + detailH(wx, wz, b); float ry, hw; float d = nearestRoad(lx, lz, ry, hw);
        if (d < M) { float diff = raw - ry; float w = 5 + tmin(fabsf(diff), 75.0f) * 1.1f; raw = lerpf(ry, raw, smooth(3, 3 + w, d)); } return raw; };
    const float RUNUP = 14, FLAT = 7;   // levelled run-up length, and the blend back into the land around it
    std::vector<Ramp> ramps;
    {
        Bio bc = bioAt(ox + 80, oz + 80); u32 qs = hash2(cx, cz, g_seed + 313) | 1;
        int want = urbanW(bc) > 0.3f ? 0 : (rnd01(qs) < 0.7f ? 1 : 0) + (rnd01(qs) < (bc.desert > 0.5f || bc.farm > 0.5f ? 0.5f : 0.25f) ? 1 : 0);
        if (segs.empty() && rnd01(qs) > 0.3f) want = 0;   // far from any road they're rarer
        for (int tries = 0; tries < 40 && (int)ramps.size() < want; tries++) {
            RSeg sg; if (segs.empty()) { float a = rnd01(qs) * 2 * PI, px = 30 + rnd01(qs) * 100, pz = 30 + rnd01(qs) * 100; sg.ax = px; sg.az = pz; sg.bx = px + cosf(a) * 20; sg.bz = pz + sinf(a) * 20; sg.hw = -12; }   // open country
            else sg = segs[(size_t)(rnd01(qs) * segs.size()) % segs.size()];
            float L = len2d(sg.bx - sg.ax, sg.bz - sg.az); if (L < 8) continue;
            float tt = 0.2f + rnd01(qs) * 0.6f, mx = sg.ax + (sg.bx - sg.ax) * tt, mz = sg.az + (sg.bz - sg.az) * tt;
            float dx = (sg.bx - sg.ax) / L, dz = (sg.bz - sg.az) / L; if (rnd01(qs) < 0.5f) { dx = -dx; dz = -dz; }
            Ramp r; float kr = rnd01(qs); r.kind = (u8)(kr < 0.3f ? RP_KICKER : kr < 0.55f ? RP_CURL : kr < 0.7f ? RP_TWIST_L : kr < 0.85f ? RP_TWIST_R : RP_TABLE);
            r.len = r.kind == RP_TABLE ? 28.0f : r.kind == RP_KICKER ? 10.0f : r.kind == RP_CURL ? 9.0f : 10.0f;
            r.hgt = r.kind == RP_TABLE ? 2.4f : r.kind == RP_KICKER ? 1.8f : r.kind == RP_CURL ? 2.6f : 2.0f; r.wid = r.kind == RP_TABLE ? 7.0f : 5.0f;
            r.dx = dx; r.dz = dz; float sd = rnd01(qs) < 0.5f ? -1.0f : 1.0f, off = sg.hw + 12 + r.wid * 0.5f + RAMP_TAPER;
            r.x = mx - dz * sd * off - dx * r.len * 0.5f; r.z = mz + dx * sd * off - dz * r.len * 0.5f;
            bool ok = true; float lo = 1e9f, hi = -1e9f, ht = r.wid * 0.5f + RAMP_TAPER + 1;
            for (int k = 0; k < 9 && ok; k++) { float s = k % 3 == 0 ? -RUNUP : k % 3 == 1 ? r.len * 0.5f : r.len + 2, t = ht * ((k / 3) - 1);   // footprint and run-up
                float px = r.x + dx * s - dz * t, pz = r.z + dz * s + dx * t; if (px < FLAT + 2 || pz < FLAT + 2 || px > CHUNK - FLAT - 2 || pz > CHUNK - FLAT - 2) { ok = false; break; }
                for (const RSeg& q : segs) { float tq; if (segDist(px, pz, q, tq) < q.hw + 3) { ok = false; break; } }
                for (const Pad& p : pads) if (len2d(px - p.x, pz - p.z) < p.r + 6) ok = false;
                float h = terrainH(px, pz); lo = tmin(lo, h); hi = tmax(hi, h); }
            for (int k = 0; k < 4 && ok; k++) { float s = r.len + 15.0f * k; Bio bb = bioAt(ox + r.x + dx * s, oz + r.z + dz * s); if (bb.urban > SUB_T - 0.06f) ok = false; }   // nothing to land on but open country
            for (const Ramp& o : ramps) if (len2d(o.x - r.x, o.z - r.z) < 60) ok = false;
            r.y = terrainH(r.x, r.z);
            for (int k = 1; k <= 3 && ok; k++) { float s = r.len + 9.0f * k, h0 = terrainH(r.x + dx * s, r.z + dz * s);   // a landing that isn't a cliff or an embankment
                float hl = terrainH(r.x + dx * s - dz * 6, r.z + dz * s + dx * 6), hr = terrainH(r.x + dx * s + dz * 6, r.z + dz * s - dx * 6);
                if (fabsf(hl - hr) > 2.2f || h0 < r.y - 5 - 2.0f * k || h0 > r.y + 2.0f) ok = false; }
            if (!ok || hi - lo > 6.0f || lo < 1.5f) continue;
            r.y = terrainH(r.x, r.z); ramps.push_back(r);
        }
    }
    auto rampFlat = [&](float lx, float lz, float h) { for (const Ramp& r : ramps) { float s, t; rampLocal(r, lx, lz, s, t);
            float ds = s < -RUNUP ? -RUNUP - s : s > r.len + 2 ? s - r.len - 2 : 0, dtt = tmax(0.0f, fabsf(t) - (r.wid * 0.5f + RAMP_TAPER + 1)), dd = sqrtf(ds * ds + dtt * dtt);
            if (dd < FLAT) h = lerpf(r.y, h, smooth(0, FLAT, dd)); } return h; };
    // ---- terrain grid (with a one-cell border for normals)
    const int N = fine ? FINE_N : COARSE_N; const float step = (float)CHUNK / N; const int G = N + 3;
    std::vector<float> hh(G * G), rd(G * G); std::vector<vec3> colg(G * G); std::vector<u8> sfg(G * G); float minH = 1e9f;
    for (int j = 0; j < G; j++) for (int i = 0; i < G; i++) {
        float lx = (i - 1) * step, lz = (j - 1) * step; double wx = ox + lx, wz = oz + lz;
        Bio b = bioAt(wx, wz); float base = baseH(wx, wz, b), raw = base + detailH(wx, wz, b);
        float ry, hw; float d = nearestRoad(lx, lz, ry, hw); float h = raw;
        if (d < M) { float diff = raw - ry; float w = 5 + tmin(fabsf(diff), 75.0f) * 1.1f; float t = smooth(3, 3 + w, d); h = lerpf(ry, raw, t); }
        if (!ramps.empty()) h = rampFlat(lx, lz, h);
        hh[j * G + i] = h; rd[j * G + i] = d; int sf; colg[j * G + i] = groundColor(wx, wz, b, h, base, d, &sf); sfg[j * G + i] = (u8)sf;
        if (i >= 1 && j >= 1 && i <= N + 1 && j <= N + 1) minH = tmin(minH, h);
    }
    MB mb; mb.v = &cd.verts;
    auto P = [&](int i, int j) { return V((i - 1) * step, hh[j * G + i], (j - 1) * step); };
    auto Nn = [&](int i, int j) { float dx = hh[j * G + i + 1] - hh[j * G + i - 1], dz = hh[(j + 1) * G + i] - hh[(j - 1) * G + i]; return norm(V(-dx, 2 * step, -dz)); };
    for (int j = 1; j <= N; j++) for (int i = 1; i <= N; i++) {
        int a[4][2] = { {i, j}, {i + 1, j}, {i + 1, j + 1}, {i, j + 1} };
        int tri[6] = { 0, 1, 2, 0, 2, 3 };
        for (int k = 0; k < 6; k++) { int ii = a[tri[k]][0], jj = a[tri[k]][1]; mb.vert(P(ii, jj), Nn(ii, jj), colv(colg[jj * G + ii]), 1); }
    }
    // skirts hide cracks against a neighbour at the other detail level
    for (int e = 0; e < 4; e++) for (int k = 1; k <= N; k++) {
        int i0, j0, i1, j1; if (e == 0) { i0 = k; j0 = 1; i1 = k + 1; j1 = 1; } else if (e == 1) { i0 = k; j0 = N + 1; i1 = k + 1; j1 = N + 1; } else if (e == 2) { i0 = 1; j0 = k; i1 = 1; j1 = k + 1; } else { i0 = N + 1; j0 = k; i1 = N + 1; j1 = k + 1; }
        vec3 p0 = P(i0, j0), p1 = P(i1, j1); C3 c0 = colv(colg[j0 * G + i0] * 0.8f);
        mb.quadN(p0, p1, p1 - V(0, 12, 0), p0 - V(0, 12, 0), Nn(i0, j0), c0, 1);
    }
    if (fine) { cd.hgrid.resize((N + 1) * (N + 1)); cd.surf.resize((N + 1) * (N + 1)); for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) { cd.hgrid[j * (N + 1) + i] = hh[(j + 1) * G + i + 1]; cd.surf[j * (N + 1) + i] = sfg[(j + 1) * G + i + 1]; } }
    cd.hasWater = minH < 0.3f;
    if (cd.hasWater) { float o = -4; mb.quadN(V(o, 0, o), V(CHUNK - o, 0, o), V(CHUNK - o, 0, CHUNK - o), V(o, 0, CHUNK - o), V(0, 1, 0), col3(0.1f, 0.3f, 0.35f), 2); }
    // ---- road surfaces and markings
    const float lift = fine ? 0.0f : 0.3f;
    for (const RoadLine& r : lines) {
        size_t n = r.p.size(); std::vector<vec3> lp(n); std::vector<vec3> side(n); std::vector<float> sAcc(n);
        for (size_t i = 0; i < n; i++) { lp[i] = V((float)(r.p[i].x - ox), roadY(r.p[i].x, r.p[i].z), (float)(r.p[i].z - oz)); }
        bool any = false; for (size_t i = 0; i + 1 < n; i++) { float mx = (lp[i].x + lp[i + 1].x) * 0.5f, mz = (lp[i].z + lp[i + 1].z) * 0.5f; if (mx >= 0 && mx < CHUNK && mz >= 0 && mz < CHUNK) { any = true; break; } }
        if (!any) continue;
        for (size_t i = 0; i < n; i++) { vec3 a = lp[i > 0 ? i - 1 : 0], b = lp[i + 1 < n ? i + 1 : n - 1]; vec3 d = norm(V(b.x - a.x, 0, b.z - a.z)); side[i] = V(-d.z, 0, d.x); sAcc[i] = i ? sAcc[i - 1] + len2d(lp[i].x - lp[i - 1].x, lp[i].z - lp[i - 1].z) : 0; }
        bool street = r.kind >= 3; float hw = r.hw, edge = street ? (r.kind == 3 ? 2.8f : 1.6f) : 1.0f;
        C3 asph = r.kind == 2 ? col3(0.2f, 0.2f, 0.21f) : col3(0.24f, 0.24f, 0.25f), sh = street ? (r.kind == 3 ? col3(0.62f, 0.61f, 0.58f) : col3(0.33f, 0.47f, 0.2f)) : col3(0.4f, 0.38f, 0.34f);
        u8 shm = street && r.kind == 4 ? 1 : 5;
        float total = sAcc[n - 1], endSkip = street ? hw + 4 : hw * 1.5f;
        for (size_t i = 0; i + 1 < n; i++) {
            float mx = (lp[i].x + lp[i + 1].x) * 0.5f, mz = (lp[i].z + lp[i + 1].z) * 0.5f; if (!(mx >= 0 && mx < CHUNK && mz >= 0 && mz < CHUNK)) continue;
            vec3 a = lp[i] + V(0, lift, 0), b = lp[i + 1] + V(0, lift, 0), sa = side[i], sb = side[i + 1];
            float w0 = hw - edge;
            mb.quadN(a - sa * w0 + V(0, 0.06f, 0), b - sb * w0 + V(0, 0.06f, 0), b + sb * w0 + V(0, 0.06f, 0), a + sa * w0 + V(0, 0.06f, 0), V(0, 1, 0), asph, 3);
            for (int k = -1; k <= 1; k += 2) { float f = (float)k; mb.quadN(a + sa * (f * w0) + V(0, 0.04f, 0), b + sb * (f * w0) + V(0, 0.04f, 0), b + sb * (f * hw) + V(0, 0.04f, 0), a + sa * (f * hw) + V(0, 0.04f, 0), V(0, 1, 0), sh, shm); }
            if (!fine) continue;
            // markings
            float s0 = sAcc[i], s1 = sAcc[i + 1]; if (s1 < endSkip || s0 > total - endSkip) continue;
            auto stripe = [&](float off, float w, float ta, float tb, C3 c) { vec3 p0 = lp[i] + (lp[i + 1] - lp[i]) * ta, p1 = lp[i] + (lp[i + 1] - lp[i]) * tb; vec3 q0 = sa + (sb - sa) * ta, q1 = sa + (sb - sa) * tb; float y = 0.08f + lift;
                mb.quadN(p0 + q0 * (off - w) + V(0, y, 0), p1 + q1 * (off - w) + V(0, y, 0), p1 + q1 * (off + w) + V(0, y, 0), p0 + q0 * (off + w) + V(0, y, 0), V(0, 1, 0), c, 4); };
            auto dashed = [&](float off, float w, float period, float on, C3 c) { float L = s1 - s0; if (L < 0.01f) return; for (float d0 = floorf(s0 / period) * period; d0 < s1; d0 += period) { float a0 = tmax(d0, s0), a1 = tmin(d0 + on, s1); if (a1 > a0) stripe(off, w, (a0 - s0) / L, (a1 - s0) / L, c); } };
            C3 yel = col3(0.95f, 0.75f, 0.15f), wht = col3(0.92f, 0.92f, 0.9f);
            if (r.kind == 1) { dashed(0, 0.1f, 9, 4, yel); stripe(-(w0 - 0.35f), 0.1f, 0, 1, wht); stripe(w0 - 0.35f, 0.1f, 0, 1, wht); }
            else if (r.kind == 2) { stripe(-0.25f, 0.1f, 0, 1, yel); stripe(0.25f, 0.1f, 0, 1, yel); dashed(-(w0 * 0.5f), 0.1f, 12, 4, wht); dashed(w0 * 0.5f, 0.1f, 12, 4, wht); stripe(-(w0 - 0.35f), 0.12f, 0, 1, wht); stripe(w0 - 0.35f, 0.12f, 0, 1, wht); }
            else if (r.kind == 3) { stripe(-0.12f, 0.07f, 0, 1, yel); stripe(0.12f, 0.07f, 0, 1, yel); }
            else dashed(0, 0.08f, 8, 3, wht);
        }
    }
    // ---- physics data and the map tile (fine level)
    std::vector<RSeg> mine; for (const RSeg& s : segs) { if (tmax(s.ax, s.bx) < -s.hw - 1 || tmin(s.ax, s.bx) > CHUNK + s.hw + 1 || tmax(s.az, s.bz) < -s.hw - 1 || tmin(s.az, s.bz) > CHUNK + s.hw + 1) continue; mine.push_back(s); }
    if (fine) {
        cd.segs = mine; cd.bucket.assign(64, std::vector<u16>());
        for (size_t k = 0; k < cd.segs.size() && k < 65535; k++) { const RSeg& s = cd.segs[k]; int i0 = (int)floorf((tmin(s.ax, s.bx) - s.hw - 1) / 20), i1 = (int)floorf((tmax(s.ax, s.bx) + s.hw + 1) / 20), j0 = (int)floorf((tmin(s.az, s.bz) - s.hw - 1) / 20), j1 = (int)floorf((tmax(s.az, s.bz) + s.hw + 1) / 20);
            for (int j = tmax(j0, 0); j <= tmin(j1, 7); j++) for (int i = tmax(i0, 0); i <= tmin(i1, 7); i++) cd.bucket[j * 8 + i].push_back((u16)k); }
    }
    for (int k = 0; k < 16; k++) { int i = k % 4, j = k / 4; int gi = 1 + (int)((i + 0.5f) * N / 4), gj = 1 + (int)((j + 0.5f) * N / 4); vec3 c = colg[gj * G + gi]; if (hh[gj * G + gi] < 0) c = V(0.12f, 0.3f, 0.42f); cd.tile.col[k] = (u32)(c.x * 255) | (u32)(c.y * 255) << 8 | (u32)(c.z * 255) << 16; }
    for (const RSeg& s : mine) { float mx = (s.ax + s.bx) * 0.5f, mz = (s.az + s.bz) * 0.5f; if (mx < 0 || mx >= CHUNK || mz < 0 || mz >= CHUNK) continue; float t[5] = { s.ax, s.az, s.bx, s.bz, (float)s.kind }; cd.tile.roads.insert(cd.tile.roads.end(), t, t + 5); }
    // ---- things standing on the ground
    u32 rs = hash2(cx, cz, g_seed + 77) | 1;
    auto groundAtL = [&](float lx, float lz) { float fi = lx / step + 1, fj = lz / step + 1; int i = (int)clampf(floorf(fi), 0, (float)G - 2), j = (int)clampf(floorf(fj), 0, (float)G - 2); float fx = clampf(fi - i, 0, 1), fz = clampf(fj - j, 0, 1);
        float h00 = hh[j * G + i], h10 = hh[j * G + i + 1], h01 = hh[(j + 1) * G + i], h11 = hh[(j + 1) * G + i + 1]; return fx > fz ? h00 + (h10 - h00) * fx + (h11 - h10) * fz : h00 + (h11 - h01) * fx + (h01 - h00) * fz; };
    auto roadClear = [&](float lx, float lz, float m) { for (const Ramp& r : ramps) { float s, t; rampLocal(r, lx, lz, s, t); if (s > -m - 40 && s < r.len + m + 45 && fabsf(t) < r.wid * 0.5f + RAMP_TAPER + m + 2) return false; }
        for (const RSeg& s : mine) { if (lx < tmin(s.ax, s.bx) - s.hw - m || lx > tmax(s.ax, s.bx) + s.hw + m || lz < tmin(s.az, s.bz) - s.hw - m || lz > tmax(s.az, s.bz) + s.hw + m) continue; float t; if (segDist(lx, lz, s, t) < s.hw + m) return false; }
        for (const Pad& p : pads) if (len2d(lx - p.x, lz - p.z) < p.r + m) return false; return true; };
    for (const Ramp& r : ramps) { rampMesh(mb, r); float t[5] = { r.x, r.z, r.x + r.dx * r.len, r.z + r.dz * r.len, 9.0f }; cd.tile.roads.insert(cd.tile.roads.end(), t, t + 5); }   // kind 9: a ramp on the map
    if (fine) cd.ramps = ramps;
    std::vector<Box2>* bx = fine ? &cd.boxes : 0; std::vector<Circ>* cc = fine ? &cd.circs : 0; std::vector<Lamp>* lamps = fine ? &cd.lamps : 0;
    // POI buildings
    for (const Poi& p : pois) {
        float lx = (float)(p.x - ox), lz = (float)(p.z - oz);
        if (p.type == POI_GARAGE) { float gx = lx + 12, gz = lz + 14; if (gx >= 0 && gx < CHUNK && gz >= 0 && gz < CHUNK) garageBuilding(mb, gx, gz, p.y, bx, lamps); }
        if (p.type == POI_VISTA && lx >= 0 && lx < CHUNK && lz >= 0 && lz < CHUNK) vistaSign(mb, lx + 4, p.y, lz + 4);
    }
    // town blocks: one per lattice cell whose corner is in this chunk
    for (int bj = 0; bj < 2; bj++) for (int bi = 0; bi < 2; bi++) {
        int li = cx * 2 + bi, lj = cz * 2 + bj; double bxw = li * LAT, bzw = lj * LAT; Bio b = bioAt(bxw + 40, bzw + 40); if (b.urban <= SUB_T) continue;
        u32 s = hash2(li, lj, g_seed + 80) | 1; bool city = b.urban > CITY_T; bool park = hash2(li, lj, g_seed + 70) % g_city.parkEvery == 0;
        // the block is the (nudged) quad between its four corners; u,v run 0..1 across it
        DP P00 = latPos(li, lj), P10 = latPos(li + 1, lj), P01 = latPos(li, lj + 1), P11 = latPos(li + 1, lj + 1);
        auto bil = [&](float u, float v) { double x = (P00.x * (1 - u) + P10.x * u) * (1 - v) + (P01.x * (1 - u) + P11.x * u) * v, z = (P00.z * (1 - u) + P10.z * u) * (1 - v) + (P01.z * (1 - u) + P11.z * u) * v; return V((float)(x - ox), 0, (float)(z - oz)); };
        vec3 bc = bil(0.5f, 0.5f);
        // each side's street as it really runs, sampled at a fraction f along it: point, and the normal pointing into this block
        static const int SIDE_E[4][3] = { { 0, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 1, 0, 1 } };   // di, dj, dir
        std::vector<DP> sp[4]; int sk[4];
        for (int sd = 0; sd < 4; sd++) { int ei = li + SIDE_E[sd][0], ej = lj + SIDE_E[sd][1], ed = SIDE_E[sd][2]; sk[sd] = ledgeKind(ei, ej, ed); if (sk[sd]) ledgePts(ei, ej, ed, sp[sd]); }
        auto sideAt = [&](int sd, float f, vec3& P, vec3& N, float& endD) {
            const std::vector<DP>& p = sp[sd]; int n = (int)p.size() - 1; float fi = f * n; int i = (int)clampf(floorf(fi), 0, (float)n - 1); float t = fi - i;
            P = V((float)(p[i].x + (p[i + 1].x - p[i].x) * t - ox), 0, (float)(p[i].z + (p[i + 1].z - p[i].z) * t - oz)); vec3 T = norm(V((float)(p[i + 1].x - p[i].x), 0, (float)(p[i + 1].z - p[i].z)));
            N = V(-T.z, 0, T.x); if (dot(N, bc - P) < 0) N = -N;
            int ai = li + SIDE_E[sd][0], aj = lj + SIDE_E[sd][1], bi2 = ai + (SIDE_E[sd][2] == 0), bj2 = aj + (SIDE_E[sd][2] == 1); float L = 0; for (int k = 1; k <= n; k++) L += len2d((float)(p[k].x - p[k - 1].x), (float)(p[k].z - p[k - 1].z));
            endD = 1e9f; if (latRound(ai, aj)) endD = f * L - roundR(ai, aj); if (latRound(bi2, bj2)) endD = tmin(endD, (1 - f) * L - roundR(bi2, bj2)); };
        auto fits = [&](float x, float z, float hx, float hz) { for (int c = 0; c < 4; c++) if (!roadClear(x + ((c & 1) ? hx : -hx), z + ((c & 2) ? hz : -hz), 2.0f)) return false; return roadClear(x, z, tmax(hx, hz)); };
        if (park) { for (int k = 0; k < (fine ? 16 : 6); k++) { vec3 q = bil(0.12f + rnd01(s) * 0.76f, 0.12f + rnd01(s) * 0.76f); if (roadClear(q.x, q.z, 2.5f)) { float sc = 1.0f + rnd01(s) * 0.4f; if (rnd01(s) < 0.55f) palm(mb, q.x, groundAtL(q.x, q.z), q.z, sc, s, cc, !fine); else tree(mb, q.x, groundAtL(q.x, q.z), q.z, sc, s, cc, !fine); } } continue; }
        if (city) {
            float k = smooth(CITY_T, CITY_T + 0.12f, b.urban); int split = k > 0.65f && rnd01(s) < 0.6f ? 1 : (rnd01(s) < 0.5f ? 2 : 4);
            float in0 = 10, in1 = 70; float y = 1e9f;
            for (int q = 0; q < split; q++) {
                float qx0 = in0, qx1 = in1, qz0 = in0, qz1 = in1;
                if (split == 2) { if (q == 0) qx1 = 39; else qx0 = 41; } if (split == 4) { if (q & 1) qx0 = 41; else qx1 = 39; if (q & 2) qz0 = 41; else qz1 = 39; }
                vec3 q0 = bil((qx0 + qx1) / 160.0f, (qz0 + qz1) / 160.0f); float cxl = q0.x, czl = q0.z, hx = (qx1 - qx0) * 0.5f - 0.5f - rnd01(s) * 2, hz = (qz1 - qz0) * 0.5f - 0.5f - rnd01(s) * 2;
                for (int tr = 0; tr < 3 && !fits(cxl, czl, hx, hz); tr++) { hx *= 0.75f; hz *= 0.75f; }
                if (hx < 4 || hz < 4 || !fits(cxl, czl, hx, hz)) { if (roadClear(cxl, czl, 3)) palm(mb, cxl, groundAtL(cxl, czl), czl, 1.1f, s, cc, !fine); continue; }   // no room: a palm instead
                float hgt = 10 + rnd01(s) * 18 + k * k * (40 + rnd01(s) * 150) * (split == 1 ? 1.2f : 0.8f) * (hx * hz > 200 ? 1.0f : 0.6f);
                float ty = y; for (int c = 0; c < 4; c++) ty = tmin(ty, roadY(ox + cxl + ((c & 1) ? hx : -hx), oz + czl + ((c & 2) ? hz : -hz)));   // on a hill: the downhill corner, dug into the slope
                tower(mb, cxl, czl, ty, hx, hz, hgt, s, bx, lamps, !fine);
            }
            if (fine) for (int side = 0; side < 4; side++) for (int q = 0; q < 3; q++) {   // street lights along the pavement
                if (sk[side] != 2) continue; vec3 P, N; float endD; sideAt(side, 0.22f + q * 0.28f, P, N, endD); if (endD < 12) continue;
                vec3 l = P + N * 6.8f; if (l.x < 0 || l.x >= CHUNK || l.z < 0 || l.z >= CHUNK) continue;
                streetLamp(mb, l.x, groundAtL(l.x, l.z), l.z, -N.x, -N.z, cc, lamps);
            }
        } else {
            // suburbs: houses along whichever sides have a street, facing it
            for (int side = 0; side < 4; side++) {
                int ek = sk[side]; if (!ek) continue;
                for (int q = 0; q < 3; q++) {
                    vec3 P, N; float endD; sideAt(side, 0.25f + q * 0.25f + (rnd01(s) - 0.5f) * 0.05f, P, N, endD); if (endD < 8) continue;
                    vec3 hp = P + N * 17; float lx = hp.x, lz = hp.z; bool alongX = fabsf(N.z) > fabsf(N.x); int face = alongX ? (N.z > 0 ? 0 : 1) : (N.x > 0 ? 2 : 3);
                    if (rnd01(s) < 0.12f) continue; float hx = alongX ? 5.5f + rnd01(s) * 1.5f : 4 + rnd01(s), hz = alongX ? 4 + rnd01(s) : 5.5f + rnd01(s) * 1.5f;
                    if (lx < -4 || lx > CHUNK + 4 || lz < -4 || lz > CHUNK + 4 || !roadClear(lx, lz, 5.5f)) continue;
                    house(mb, lx, lz, groundAtL(lx, lz), hx, hz, face, s, bx, !fine);
                    if (rnd01(s) < 0.6f) { vec3 tp = hp + N * 9 + V(-N.z, 0, N.x) * ((rnd01(s) - 0.5f) * 8); if (roadClear(tp.x, tp.z, 2)) tree(mb, tp.x, groundAtL(tp.x, tp.z), tp.z, 0.8f + rnd01(s) * 0.4f, s, cc, !fine); }
                }
                if (fine && ek == 3) { vec3 P, N; float endD; sideAt(side, 0.5f, P, N, endD); vec3 l = P + N * 6.2f; if (endD > 10 && l.x >= 0 && l.x < CHUNK && l.z >= 0 && l.z < CHUNK) streetLamp(mb, l.x, groundAtL(l.x, l.z), l.z, -N.x, -N.z, cc, lamps); }
            }
        }
    }
    // roundabout islands: a kerbed lawn with flowers round a fountain (or one big tree)
    for (int j = (int)floor(oz / LAT) - 1; j <= (int)floor((oz + CHUNK) / LAT) + 1; j++) for (int i = (int)floor(ox / LAT) - 1; i <= (int)floor((ox + CHUNK) / LAT) + 1; i++) {
        if (!latLevel(i, j) || !latRound(i, j)) continue; DP c = latPos(i, j); float lx = (float)(c.x - ox), lz = (float)(c.z - oz); if (lx < 0 || lx >= CHUNK || lz < 0 || lz >= CHUNK) continue;
        float ir = roundR(i, j) - ledgeHW(latLevel(i, j) == 2 ? 2 : 3) - 0.3f, y = roadY(c.x, c.z); u32 s = hash2(i, j, g_seed + 46) | 1; const int SG = 28;
        // the kerb and lawn follow the road's slope round the ring (towns are hilly)
        float ry[SG + 1]; for (int k = 0; k <= SG; k++) { float a = k * 2 * PI / SG; ry[k] = roadY(c.x + cosf(a) * ir, c.z + sinf(a) * ir); }
        for (int k = 0; k < SG; k++) { float a0 = k * 2 * PI / SG, a1 = (k + 1) * 2 * PI / SG; vec3 p0 = V(lx + cosf(a0) * ir, 0, lz + sinf(a0) * ir), p1 = V(lx + cosf(a1) * ir, 0, lz + sinf(a1) * ir);
            vec3 nO = V(cosf((a0 + a1) / 2), 0, sinf((a0 + a1) / 2)); C3 kerb = col3(0.9f, 0.9f, 0.88f);
            mb.tri(V(p0.x, ry[k] - 0.5f, p0.z), V(p1.x, ry[k + 1] - 0.5f, p1.z), V(p1.x, ry[k + 1] + 0.22f, p1.z), nO, kerb, 5); mb.tri(V(p0.x, ry[k] - 0.5f, p0.z), V(p1.x, ry[k + 1] + 0.22f, p1.z), V(p0.x, ry[k] + 0.22f, p0.z), nO, kerb, 5);
            mb.tri(V(lx, y + 0.22f, lz), V(p1.x, ry[k + 1] + 0.22f, p1.z), V(p0.x, ry[k] + 0.22f, p0.z), V(0, 1, 0), col3(0.13f, 0.34f, 0.22f), 13); }
        if (cc) { Circ k = { lx, lz, ir }; cc->push_back(k); }
        static const vec3 FL[4] = { { 0.9f, 0.2f, 0.2f }, { 0.95f, 0.8f, 0.15f }, { 0.95f, 0.5f, 0.75f }, { 0.95f, 0.95f, 0.95f } };
        int nf = fine ? 10 : 4; for (int k = 0; k < nf; k++) { float a = k * 2 * PI / nf + rnd01(s) * 0.3f, rr = ir * (0.62f + rnd01(s) * 0.2f); mb.blob(V(lx + cosf(a) * rr, y + 0.45f, lz + sinf(a) * rr), 0.7f, 0.45f, 0.7f, colv(FL[k % 4]), 15, s); }
        if (hash2(i, j, g_seed + 47) % 3) {   // the fountain
            mb.prism(V(lx, y + 0.2f, lz), 0.6f, 3.2f, 3.2f, 16, col3(0.75f, 0.74f, 0.7f), 5, true);
            mb.prism(V(lx, y + 0.72f, lz), 0.02f, 2.9f, 2.9f, 16, col3(0.25f, 0.55f, 0.8f), 2, true);
            mb.prism(V(lx, y + 0.7f, lz), 1.8f, 0.35f, 0.25f, 8, col3(0.75f, 0.74f, 0.7f), 5, false);
            mb.prism(V(lx, y + 2.4f, lz), 0.35f, 0.4f, 1.3f, 12, col3(0.75f, 0.74f, 0.7f), 5, true);
            mb.prism(V(lx, y + 2.76f, lz), 0.9f, 0.5f, 0.0f, 8, col3(0.6f, 0.85f, 1.0f), 2, false);
        } else palm(mb, lx, y + 0.2f, lz, 1.4f, s, 0, !fine);
    }
    // countryside scatter
    {
        float gstep = fine ? 9.0f : 22.0f; int gn = (int)(CHUNK / gstep);
        for (int j = 0; j < gn; j++) for (int i = 0; i < gn; i++) {
            float lx = (i + rnd01(rs)) * gstep, lz = (j + rnd01(rs)) * gstep; float r1 = rnd01(rs), r2 = rnd01(rs), sc = 0.8f + rnd01(rs) * 0.6f;
            double wx = ox + lx, wz = oz + lz; Bio b = bioAt(wx, wz); float uw = urbanW(b); if (uw > 0.3f) continue;
            float h = groundAtL(lx, lz); if (h < 1.2f) continue; float base = baseH(wx, wz, b);
            float dens = 0.03f + b.forest * 0.6f + b.mount * 0.25f; if (b.farm > 0.5f) dens *= 0.25f; if (b.desert > 0.5f) dens = 0.05f;
            float snowy = smooth(SNOWLINE - 40, SNOWLINE + 10, h); if (h > SNOWLINE + 30) dens *= 0.2f;
            float alp = smooth(base + 80, base + 170, h) * b.mount; dens *= 1 - alp * 0.8f;
            if (!fine) dens *= 0.6f;
            if (r1 > dens) { if (r2 < 0.02f + b.mount * 0.05f + b.desert * 0.04f && roadClear(lx, lz, 3)) rock(mb, lx, h, lz, 0.6f + rnd01(rs) * (fine ? 2.2f : 3.0f), b.desert > 0.5f ? V(0.66f, 0.42f, 0.3f) : V(0.48f, 0.46f, 0.43f), rs, cc); continue; }
            if (!roadClear(lx, lz, 2.5f)) continue;
            if (b.desert > 0.5f) { if (r2 < 0.5f) { if (fine) cactus(mb, lx, h, lz, rs, cc); } else if (r2 < 0.65f && h < 12) palm(mb, lx, h, lz, sc, rs, cc); else rock(mb, lx, h, lz, 0.5f + rnd01(rs), V(0.62f, 0.45f, 0.32f), rs, cc); }
            else if (b.mount > 0.3f || b.temp < 0.42f || r2 < b.forest * 0.45f) pine(mb, lx, h, lz, sc, rs, cc, !fine, snowy > 0.5f);
            else if (h < 4 && b.temp > 0.5f && r2 < 0.5f) palm(mb, lx, h, lz, sc, rs, cc);
            else tree(mb, lx, h, lz, sc, rs, cc, !fine);
        }
        // a farmhouse with a barn now and then
        Bio bc = bioAt(ox + 80, oz + 80);
        if (bc.farm > 0.45f && urbanW(bc) < 0.1f && rnd01(rs) < 0.35f) {
            float lx = 30 + rnd01(rs) * 100, lz = 30 + rnd01(rs) * 100;
            if (roadClear(lx, lz, 16)) { float y = groundAtL(lx, lz); house(mb, lx, lz, y, 6, 5, 0, rs, bx, !fine);
                float bxl = lx + 20, bzl = lz + 4; if (roadClear(bxl, bzl, 10)) { float by = groundAtL(bxl, bzl); C3 red = col3(0.58f, 0.16f, 0.12f); mb.box(bxl, bzl, by - 1, by + 7, 7, 5, 0, red, 8, red, 8); mb.gable(bxl, bzl, by + 7, by + 11, 7, 5, false, col3(0.3f, 0.3f, 0.32f), 9, red, 8); if (bx) { Box2 b = { bxl - 7, bzl - 5, bxl + 7, bzl + 5, by + 11 }; bx->push_back(b); }
                    if (fine) { mb.prism(V(bxl + 10, by - 0.5f, bzl - 2), 13, 2.6f, 2.6f, 10, col3(0.75f, 0.75f, 0.72f), 12, false); mb.prism(V(bxl + 10, by + 12.5f, bzl - 2), 2.2f, 2.7f, 0.3f, 10, col3(0.6f, 0.6f, 0.62f), 12, false); if (cc) { Circ c = { bxl + 10, bzl - 2, 2.6f }; cc->push_back(c); } } } }
        }
    }
    // ---- knockable props (fine level only; the game draws and simulates them)
    if (fine) {
        u32 ps = hash2(cx, cz, g_seed + 515) | 1; std::vector<Prop>& pr = cd.props;
        auto add = [&](float x, float z, float y, int kind) { if (x < 1 || z < 1 || x > CHUNK - 1 || z > CHUNK - 1) return; Prop p = { x, y, z, rnd01(ps) * 2 * PI, (u8)kind }; pr.push_back(p); };
        for (const Ramp& r : ramps) {   // cone lanes into each ramp, hay bales by the lip
            float hw = r.wid * 0.5f + RAMP_TAPER + 0.7f;
            for (int k = 0; k < 5; k++) for (int sd = -1; sd <= 1; sd += 2) { float s = -RUNUP + 1.5f + k * 3.0f, t = sd * hw; float x = r.x + r.dx * s - r.dz * t, z = r.z + r.dz * s + r.dx * t; add(x, z, groundAtL(x, z), PR_CONE); }
            for (int sd = -1; sd <= 1; sd += 2) { float s = r.len - 1.5f, t = sd * (hw + 1.3f); float x = r.x + r.dx * s - r.dz * t, z = r.z + r.dz * s + r.dx * t; add(x, z, groundAtL(x, z), r.kind == RP_TABLE ? PR_BARREL : PR_HAY); }
        }
        Bio bc = bioAt(ox + 80, oz + 80);
        if (bc.farm > 0.5f && urbanW(bc) < 0.1f) {   // round bales out in the fields
            int nc = (int)(rnd01(ps) * 3);
            for (int c = 0; c < nc; c++) { float x = 20 + rnd01(ps) * 120, z = 20 + rnd01(ps) * 120; if (!roadClear(x, z, 6)) continue; int n = 3 + (int)(rnd01(ps) * 4);
                for (int k = 0; k < n; k++) { float bx2 = x + (k % 3) * 2.1f, bz2 = z + (k / 3) * 2.3f; if (roadClear(bx2, bz2, 2)) add(bx2, bz2, groundAtL(bx2, bz2), PR_HAY); } }
        }
        if (bc.desert > 0.5f && rnd01(ps) < 0.3f) { float x = 20 + rnd01(ps) * 120, z = 20 + rnd01(ps) * 120; if (roadClear(x, z, 4)) for (int k = 0; k < 5; k++) { float bx2 = x + rnd01(ps) * 4, bz2 = z + rnd01(ps) * 4; add(bx2, bz2, groundAtL(bx2, bz2), PR_BARREL); } }
        if (!mine.empty() && rnd01(ps) < 0.16f) {   // road works: a row of cones down the edge of a lane, a barrel at the head
            const RSeg& s = mine[(size_t)(rnd01(ps) * mine.size()) % mine.size()]; float L = len2d(s.bx - s.ax, s.bz - s.az);
            if (L > 30) { float dx = (s.bx - s.ax) / L, dz = (s.bz - s.az) / L, sd = rnd01(ps) < 0.5f ? -1.0f : 1.0f, off = s.hw - roadEdge2(s.kind) - 0.6f, t0 = rnd01(ps) * (L - 26);
                for (int k = 0; k < 7; k++) { float tt = t0 + k * 4.0f, x = s.ax + dx * tt - dz * off * sd, z = s.az + dz * tt + dx * off * sd; add(x, z, lerpf(s.ay, s.by, tt / L) + 0.06f, k == 0 ? PR_BARREL : PR_CONE); } }
        }
    }
    t_hn = 0; t_lat = 0; t_rnd = 0; t_spr = 0;
}

// ------------------------------------------------------------------ streaming: workers build chunks, the main thread uploads them
struct Chunk { int cx, cz, lod; GpuMesh mesh; ChunkData* data; };
struct World {
    static const int FINE_R = 2, COARSE_R = 8;
    std::unordered_map<u64, Chunk> chunks;
    std::unordered_map<u64, MapTile> tiles;    // the explored map
    std::unordered_set<u64> explored;
    // job system
    struct Job { int cx, cz, lod; u32 gen; };
    std::vector<Job> jobs; std::vector<ChunkData*> done; std::unordered_set<u64> pendingFine, pendingCoarse, pendingTile;
    std::mutex mx; std::condition_variable cv; std::vector<std::thread> threads; std::atomic<bool> quit; std::atomic<int> pcx, pcz; u32 gen;
    Renderer* R;
    void start(Renderer* r) {
        R = r; quit = false; gen = 1; pcx = pcz = 0; int n = (int)std::thread::hardware_concurrency(); n = tmax(1, tmin(n - 1, 6));
        for (int i = 0; i < n; i++) threads.push_back(std::thread([this]() { work(); }));
        LOG("world: %d worker threads", n);
    }
    void stop() { { std::lock_guard<std::mutex> l(mx); quit = true; } cv.notify_all(); for (auto& t : threads) t.join(); threads.clear(); }
    void work() {
        while (true) {
            Job j;
            { std::unique_lock<std::mutex> l(mx); cv.wait(l, [this]() { return quit || !jobs.empty(); }); if (quit) return;
              int bi = 0; float bd = 1e9f; int px = pcx, pz = pcz; for (size_t i = 0; i < jobs.size(); i++) { float d = (float)((jobs[i].cx - px) * (jobs[i].cx - px) + (jobs[i].cz - pz) * (jobs[i].cz - pz)) + (jobs[i].lod == 0 ? -6.0f : 0) + (jobs[i].lod == 2 ? 40.0f : 0); if (d < bd) { bd = d; bi = (int)i; } }
              j = jobs[bi]; jobs[bi] = jobs.back(); jobs.pop_back(); }
            ChunkData* cd = new ChunkData(); cd->cx = j.cx; cd->cz = j.cz; cd->lod = j.lod; cd->gen = j.gen;
            if (j.lod == 2) { cd->lod = 0; buildChunk(*cd); cd->lod = 2; cd->verts.clear(); cd->verts.shrink_to_fit(); }
            else buildChunk(*cd);
            { std::lock_guard<std::mutex> l(mx); done.push_back(cd); }
        }
    }
    void enqueue(int cx, int cz, int lod) { Job j = { cx, cz, lod, gen }; { std::lock_guard<std::mutex> l(mx); jobs.push_back(j); } cv.notify_one(); }
    void clearAll() {
        { std::lock_guard<std::mutex> l(mx); jobs.clear(); for (ChunkData* d : done) delete d; done.clear(); gen++; }
        for (auto& kv : chunks) { R->retire(kv.second.mesh); delete kv.second.data; } chunks.clear(); pendingFine.clear(); pendingCoarse.clear(); pendingTile.clear(); tiles.clear(); explored.clear();
    }
    void requestTile(u64 k) { if (tiles.count(k) || pendingTile.count(k)) return; pendingTile.insert(k); enqueue(ckx(k), ckz(k), 2); }
    // keep the right chunks loaded around (px,pz); returns how many fine chunks near the player are still missing
    int update(double px, double pz, int maxUploads) {
        int cx = (int)floor(px / CHUNK), cz = (int)floor(pz / CHUNK); pcx = cx; pcz = cz;
        // collect finished work
        std::vector<ChunkData*> got; { std::lock_guard<std::mutex> l(mx); size_t keep = 0; std::sort(done.begin(), done.end(), [&](ChunkData* a, ChunkData* b) { return (a->lod == 0) > (b->lod == 0); });
            for (size_t i = 0; i < done.size(); i++) { if ((int)got.size() < maxUploads || done[i]->lod == 2) got.push_back(done[i]); else done[keep++] = done[i]; } done.resize(keep); }
        for (ChunkData* d : got) {
            u64 k = ckey(d->cx, d->cz);
            if (d->gen != gen) { delete d; continue; }
            if (d->lod == 2) { pendingTile.erase(k); tiles[k] = d->tile; delete d; continue; }
            (d->lod == 0 ? pendingFine : pendingCoarse).erase(k);
            int dist = tmax(abs(d->cx - cx), abs(d->cz - cz)); if (dist > COARSE_R + 1) { delete d; continue; }
            if (d->lod == 0) { tiles[k] = d->tile; if (dist <= 1) explored.insert(k); }
            auto it = chunks.find(k);
            if (it != chunks.end()) { if (it->second.lod == 0 && d->lod == 1 && dist <= FINE_R) { delete d; continue; } R->retire(it->second.mesh); delete it->second.data; chunks.erase(it); }
            Chunk c; c.cx = d->cx; c.cz = d->cz; c.lod = d->lod; c.mesh = R->upload(d->verts); d->verts.clear(); d->verts.shrink_to_fit(); c.data = d; chunks[k] = c;
        }
        // drop far chunks
        for (auto it = chunks.begin(); it != chunks.end();) { int dx = it->second.cx - cx, dz = it->second.cz - cz; if (dx * dx + dz * dz > (COARSE_R + 2) * (COARSE_R + 2)) { R->retire(it->second.mesh); delete it->second.data; it = chunks.erase(it); } else ++it; }
        // ask for what's missing
        int missing = 0;
        for (int dz = -COARSE_R; dz <= COARSE_R; dz++) for (int dx = -COARSE_R; dx <= COARSE_R; dx++) {
            if (dx * dx + dz * dz > COARSE_R * COARSE_R + 1) continue;
            int x = cx + dx, z = cz + dz; u64 k = ckey(x, z); int want = (abs(dx) <= FINE_R && abs(dz) <= FINE_R) ? 0 : 1;
            auto it = chunks.find(k); bool have = it != chunks.end() && (it->second.lod == want || (want == 1 && it->second.lod == 0));
            if (have) continue; if (want == 0 && abs(dx) <= 1 && abs(dz) <= 1) missing++;
            if (want == 0) { if (!pendingFine.count(k)) { pendingFine.insert(k); enqueue(x, z, 0); } }
            else if (!pendingCoarse.count(k) && it == chunks.end()) { pendingCoarse.insert(k); enqueue(x, z, 1); }
        }
        // a fine chunk that has fallen back into the coarse ring can stay until it's swapped
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) explored.insert(ckey(cx + dx, cz + dz));
        return missing;
    }
    const ChunkData* fineAt(double x, double z) const { int cx = (int)floor(x / CHUNK), cz = (int)floor(z / CHUNK); auto it = chunks.find(ckey(cx, cz)); if (it == chunks.end() || it->second.lod != 0) return 0; return it->second.data; }
};

// ground under a world point: height, normal, surface. Exact on roads, the mesh's own triangles elsewhere.
struct GroundHit { float h; vec3 n; int surf; bool road; };
static float gridH(const ChunkData* c, float lx, float lz) {
    const float st = (float)CHUNK / FINE_N; float fi = clampf(lx / st, 0, FINE_N - 0.0001f), fj = clampf(lz / st, 0, FINE_N - 0.0001f); int i = (int)fi, j = (int)fj; float fx = fi - i, fz = fj - j; const int S = FINE_N + 1;
    float h00 = c->hgrid[j * S + i], h10 = c->hgrid[j * S + i + 1], h01 = c->hgrid[(j + 1) * S + i], h11 = c->hgrid[(j + 1) * S + i + 1];
    return fx > fz ? h00 + (h10 - h00) * fx + (h11 - h10) * fz : h00 + (h11 - h01) * fx + (h01 - h00) * fz;
}
static bool roadAt(const ChunkData* c, float lx, float lz, float& h, vec3& n) {
    int bi = (int)clampf(floorf(lx / 20), 0, 7), bj = (int)clampf(floorf(lz / 20), 0, 7); float best = 1e9f;
    for (u16 k : c->bucket[bj * 8 + bi]) { const RSeg& s = c->segs[k]; float t, d = segDist(lx, lz, s, t); if (d < s.hw && d - s.hw < best) { best = d - s.hw; float y = lerpf(s.ay, s.by, t) + 0.06f; h = y;
        float L = len2d(s.bx - s.ax, s.bz - s.az); vec3 dir = V((s.bx - s.ax) / tmax(L, 0.01f), 0, (s.bz - s.az) / tmax(L, 0.01f)); float slope = (s.by - s.ay) / tmax(L, 0.01f); n = norm(V(0, 1, 0) - dir * slope); } }
    return best < 1e8f;
}
static bool groundAt(const World& w, double x, double z, GroundHit& g) {
    const ChunkData* c = w.fineAt(x, z);
    if (!c) { g.h = roadY(x, z) + 0.06f; g.n = V(0, 1, 0); g.surf = SF_ROAD; g.road = true; return false; }
    float lx = (float)(x - c->cx * (double)CHUNK), lz = (float)(z - c->cz * (double)CHUNK);
    if (roadAt(c, lx, lz, g.h, g.n)) { g.surf = SF_ROAD; g.road = true; return true; }
    g.road = false; float e = 0.6f; g.h = gridH(c, lx, lz);
    float hx = gridH(c, tmin(lx + e, (float)CHUNK - 0.01f), lz) - gridH(c, tmax(lx - e, 0.0f), lz), hz = gridH(c, lx, tmin(lz + e, (float)CHUNK - 0.01f)) - gridH(c, lx, tmax(lz - e, 0.0f));
    g.n = norm(V(-hx, 2 * e, -hz));
    const float st = (float)CHUNK / FINE_N; int i = (int)clampf(floorf(lx / st + 0.5f), 0, FINE_N), j = (int)clampf(floorf(lz / st + 0.5f), 0, FINE_N); g.surf = c->surf[j * (FINE_N + 1) + i];
    if (!c->ramps.empty()) {   // on a ramp: its own height, and a normal from the combined surface
        float rh = rampTop(c->ramps, lx, lz);
        if (rh > g.h) {
            auto H = [&](float x, float z) { return tmax(gridH(c, clampf(x, 0, CHUNK - 0.01f), clampf(z, 0, CHUNK - 0.01f)), rampTop(c->ramps, x, z)); };
            float e2 = 0.3f; g.h = rh; g.n = norm(V(-(H(lx + e2, lz) - H(lx - e2, lz)), 2 * e2, -(H(lx, lz + e2) - H(lx, lz - e2)))); g.surf = SF_CONCRETE; g.road = true;
        }
    }
    return true;
}
