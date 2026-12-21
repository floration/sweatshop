// roads.h - the road network: where the roads run, how high they are, and the graph that traffic, races and the GPS use.
//
// The surface roads are sound by construction rather than by patching:
//   blocks     the plane is tiled with square blocks of cells (80 m up to 2560 m, sized by wantBlock from the noise maps, some
//              merged in pairs). A road runs wherever two different blocks meet. A road therefore always has a block on both
//              sides, so it can't dead-end, and since the blocks tile the whole plane every road joins up with every other.
//   the warp   the grid is bent into the world by three layers of noise. Each layer's slope is kept low enough that it can't
//              fold over itself, so roads that don't cross on the grid can't cross in the world.
//   wedges     each street also swings and bows, but stays inside its own quarter of the grid square, so it can't touch another.
// Motorways are a second level: two one-way carriageways on lines 3840 m apart, always bridged over everything they cross,
// reached by slip roads at interchanges and joined to each other by cloverleafs.
#pragma once
#include "maps.h"

static const float NOY = -1e9f;                       // "height not worked out yet"
struct DP { double x, z; float y = NOY; };
static const double CELL = 640.0, LAT = 80.0;         // the spacing of points of interest, and of the street grid
enum { RK_NONE, RD_COUNTRY = 1, RD_MOTORWAY, RD_STREET, RD_LANE, RD_AVENUE, RD_SLIP };   // country road, one carriageway, city street, suburban street, avenue, slip road
static inline float roadHW(int kind) { static const float W[7] = { 0, 6.0f, 5.9f, 8.0f, 5.5f, 10.6f, 3.9f }; return W[kind]; }       // half width, pavements included
static inline float roadEdgeW(int kind) { static const float W[7] = { 0, 1.0f, 0.9f, 2.8f, 1.6f, 2.8f, 0.5f }; return W[kind]; }     // the pavement or shoulder's part of that
static inline bool isRaised(int kind) { return kind == RD_MOTORWAY || kind == RD_SLIP; }
static inline bool hasPavement(int kind) { return kind >= RD_STREET && kind <= RD_AVENUE; }
static inline double dist2d(DP a, DP b) { return sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }
static void fillY(std::vector<DP>& p) { for (DP& q : p) if (q.y == NOY) q.y = roadY(q.x, q.z); }

struct CityGenCfg {
    float swing = 0.42f;      // how hard streets turn as they leave a junction (all of a junction's streets turn together)
    float bow = 0.08f;        // how far a street may bow to one side, in grid squares
    float roundP = 0.07f;     // chance a junction of 3+ streets is a roundabout (never two within two squares of each other)
    float diagP = 0.2f;       // chance a single-square city block has a diagonal street across it
};
static CityGenCfg g_city;

// ------------------------------------------------------------------ the warp: grid (u,v) to the world and back
struct WarpLayer { double size, amp; u32 salt; };     // the slope of a layer is at most 3.75 * amp / size, which must stay under 0.5
static const WarpLayer WARP[3] = { { 230, 17, 200 }, { 620, 50, 210 }, { 1650, 160, 220 } };
static inline DP warpD(const WarpLayer& w, double x, double z) { DP d; d.x = (vnoise(x / w.size, z / w.size, g_seed + w.salt) - 0.5) * 2 * w.amp; d.z = (vnoise(x / w.size + 0.5, z / w.size + 0.5, g_seed + w.salt + 1) - 0.5) * 2 * w.amp; return d; }
static DP gridToWorld(double u, double v) { DP p; p.x = u * LAT; p.z = v * LAT; for (const WarpLayer& w : WARP) { DP d = warpD(w, p.x, p.z); p.x += d.x; p.z += d.z; } return p; }
static void worldToGrid(double x, double z, double& u, double& v) {
    for (int k = 2; k >= 0; k--) { double qx = x, qz = z; for (int it = 0; it < 24; it++) { DP d = warpD(WARP[k], qx, qz); double nx = x - d.x, nz = z - d.z, e = fabs(nx - qx) + fabs(nz - qz); qx = nx; qz = nz; if (e < 0.01) break; } x = qx; z = qz; }
    u = x / LAT; v = z / LAT;
}
static void cornerNear(double x, double z, int& i, int& j) { double u, v; worldToGrid(x, z, u, v); i = (int)floor(u + 0.5); j = (int)floor(v + 0.5); }

// ------------------------------------------------------------------ what's been worked out so far (one cache per thread)
struct Corner { DP p; float swing; int deg; bool round; u8 town; float wide; };   // town: 0 country, 1 suburb, 2 city. wide: half width of the widest road here
struct Street { int kind; float len; std::vector<DP> pts; };
enum PoiType { POI_NONE, POI_RACE, POI_GARAGE, POI_TRAP, POI_VISTA };
enum RaceKind { RK_CHECKPOINT, RK_CIRCUIT, RK_BLITZ };
struct Poi { int type, ci, cj; double x, z; int raceKind; float y; };
struct RoadCache {
    u32 seed = 0; std::unordered_map<u64, char> split[6]; std::unordered_map<u64, u64> cell; std::unordered_map<u64, Corner> corner; std::unordered_map<u64, Street> street[4];
    std::unordered_map<u64, float> need[2], knot[2]; std::unordered_map<u64, char> inter[2]; std::unordered_map<u64, Poi> poi;
    void clear() { for (auto& m : split) m.clear(); cell.clear(); corner.clear(); for (auto& m : street) m.clear(); for (int a = 0; a < 2; a++) { need[a].clear(); knot[a].clear(); inter[a].clear(); } poi.clear(); }
};
static RoadCache& roadCache() { static thread_local RoadCache c; return c; }
// Start using the cache for the current world. The cache is only ever emptied here, never in the middle of a query, because
// callers hold on to references into it.
static void syncRoads() { RoadCache& c = roadCache(); if (c.seed != g_seed || c.cell.size() > 120000 || c.street[0].size() > 40000) { c.clear(); c.seed = g_seed; } }
struct GraphCache { GraphCache() { syncRoads(); } ~GraphCache() {} };

// ------------------------------------------------------------------ blocks
static const int MW_GAP = 48, MW_AT = 4;              // motorways run on grid lines 48k + 4, down the middle of a 640 m square
static inline bool cloverSquare(int mi, int mj) { return fmodi(mi, 6) == 0 && fmodi(mj, 6) == 0; }   // the 640 m square a cloverleaf fills
static bool splitCalc(int lv, int bi, int bj) {
    int n = 1 << lv;
    if (lv == 5) { int a = fdiv(bi * n + MW_GAP - 1, MW_GAP) * MW_GAP, b = fdiv(bj * n + MW_GAP - 1, MW_GAP) * MW_GAP; if (a < bi * n + n && b < bj * n + n) return true; }
    int k = lv >= 4 ? n / 4 : lv == 3 ? 4 : lv == 2 ? 3 : 2;
    for (int b = 0; b < k; b++) for (int a = 0; a < k; a++) { DP p = gridToWorld(bi * n + (a + 0.5) * n / k, bj * n + (b + 0.5) * n / k); if (wantBlock(p.x, p.z) < lv) return true; }
    return false;
}
static bool blockSplit(int lv, int bi, int bj) { auto& m = roadCache().split[lv]; u64 k = ckey(bi, bj); auto it = m.find(k); if (it != m.end()) return it->second != 0; bool s = splitCalc(lv, bi, bj); m[k] = s; return s; }
static int blockLevel(int i, int j) {                 // the size of the block that cell (i,j) is in
    if (cloverSquare(i >> 3, j >> 3)) return 3;
    int lv = 5; while (lv > 0 && blockSplit(lv, i >> lv, j >> lv)) lv--; return lv;
}
static inline u64 blockId(int tag, int bi, int bj) { return ((u64)tag << 60) | ((u64)(bi & 0x3fffffff) << 30) | (u64)(bj & 0x3fffffff); }
static u64 cellCalc(int i, int j) {
    int lv = blockLevel(i, j), mi = fmodi(i, MW_GAP), mj = fmodi(j, MW_GAP);
    if (lv < 3) {                                     // in town a motorway gets a clear strip two cells wide, with a street across every 320 m
        if (mj == MW_AT - 1 || mj == MW_AT) return blockId(6, i >> 2, fdiv(j, MW_GAP));
        if (mi == MW_AT - 1 || mi == MW_AT) return blockId(7, fdiv(i, MW_GAP), j >> 2);
    }
    int bi = i >> lv, bj = j >> lv;
    if (lv <= 3) {                                    // some pairs of blocks merge into one long one
        static const float P[4] = { 0.55f, 0.35f, 0.4f, 0.5f }; u32 h = hash2(bi >> 1, bj >> 1, g_seed + 230 + lv); bool alongX = ((h >> 8) & 1) != 0; int which = (h >> 9) & 3;   // both pairs, or just one
        if ((h & 255) / 256.0f < P[lv] && (which == 0 || (which & 1) == ((alongX ? bj : bi) & 1))) {
            int si = alongX ? bi ^ 1 : bi, sj = alongX ? bj : bj ^ 1;
            if (blockLevel(si << lv, sj << lv) == lv && !(lv == 3 && (cloverSquare(bi, bj) || cloverSquare(si, sj)))) return blockId(8 + lv, alongX ? bi & ~1 : bi, alongX ? bj : bj & ~1);
        }
    }
    return blockId(lv, bi, bj);
}
static u64 cellBlock(int i, int j) { auto& m = roadCache().cell; u64 k = ckey(i, j); auto it = m.find(k); if (it != m.end()) return it->second; u64 id = cellCalc(i, j); return m[k] = id; }

// ------------------------------------------------------------------ streets: grid edges between two different blocks
// dir 0 runs from corner (i,j) to (i+1,j), dir 1 to (i,j+1). Diagonals across cell (i,j): dir 2 is (i,j)-(i+1,j+1), dir 3 is (i,j+1)-(i+1,j)
static inline void ledgeEnds(int i, int j, int dir, int& ai, int& aj, int& bi, int& bj) { ai = i; aj = j; bi = i + 1; bj = j + 1; if (dir == 0) bj = j; else if (dir == 1) bi = i; else if (dir == 3) { aj = j + 1; bj = j; } }
static const Corner& cornerAt(int i, int j);
static int ledgeCalc(int i, int j, int dir) {
    if (dir >= 2) {                                   // only across a block that is one single city cell
        if (hashf(i, j, g_seed + 48) > g_city.diagP || (int)(2 + (hash2(i, j, g_seed + 49) & 1)) != dir || (cellBlock(i, j) >> 60) != 0) return 0;
        DP c = gridToWorld(i + 0.5, j + 0.5); Zone z = zoneAt(c.x, c.z, bioAt(c.x, c.z)); if (z != Z_DOWNTOWN && z != Z_SHOPS && z != Z_FLATS) return 0;
        int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); const Corner &a = cornerAt(ai, aj), &b = cornerAt(bi, bj); if (a.round || b.round || fabsf(a.swing) > 0.2f || fabsf(b.swing) > 0.2f) return 0;
        for (int e = 0; e < 2; e++) {                 // and only where it leaves both corners at a decent angle to the streets there
            const Corner& c = e ? b : a; int ci = e ? bi : ai, cj = e ? bj : aj, su = e ? ai - bi : bi - ai, sv = e ? aj - bj : bj - aj;
            auto way = [&](double u, double v) { DP q = gridToWorld(ci + u * 0.12, cj + v * 0.12); return atan2(q.z - c.p.z, q.x - c.p.x); }; double d = way(su, sv), n[2] = { way(su, su * c.swing), way(-sv * c.swing, sv) };
            for (double w : n) { double q = fabs(d - w); if (q > 3.14159265) q = 6.2831853 - q; if (q < 0.79) return 0; } }
        return RD_STREET;
    }
    if (cellBlock(i, j) == (dir == 0 ? cellBlock(i, j - 1) : cellBlock(i - 1, j))) return 0;
    DP m = gridToWorld(i + (dir == 0 ? 0.5 : 0), j + (dir == 0 ? 0 : 0.5)); Bio b = bioAt(m.x, m.z);
    if (b.urban <= SUB_T || baseH(m.x, m.z, b) < 1) return RD_COUNTRY;
    if (fmodi(dir == 0 ? j : i, 8) == 0) return RD_AVENUE;   // the 640 m lines are the main roads through town
    return b.urban > CITY_T || zoneAt(m.x, m.z, b) == Z_WORKS ? RD_STREET : RD_LANE;
}
static Street& streetAt(int i, int j, int dir) {
    auto& m = roadCache().street[dir]; u64 k = ckey(i, j); auto it = m.find(k); if (it != m.end()) return it->second;
    Street s; s.kind = ledgeCalc(i, j, dir); s.len = -1; return m[k] = s;
}
static int ledgeKind(int i, int j, int dir) { return streetAt(i, j, dir).kind; }
static Corner cornerCalc(int i, int j) {
    Corner c; c.p = gridToWorld(i, j); Bio b = bioAt(c.p.x, c.p.z); float h = baseH(c.p.x, c.p.z, b); c.p.y = roadYFrom(h); c.town = h < 1 ? 0 : b.urban > CITY_T ? 2 : b.urban > SUB_T ? 1 : 0;
    int k[4] = { ledgeKind(i, j, 0), ledgeKind(i - 1, j, 0), ledgeKind(i, j, 1), ledgeKind(i, j - 1, 1) }; c.deg = 0; c.wide = 0; bool plain = true; for (int q = 0; q < 4; q++) { if (k[q]) c.deg++; c.wide = tmax(c.wide, roadHW(k[q])); if (k[q] == RD_AVENUE || k[q] == RD_COUNTRY) plain = false; }
    c.round = false; float hv = hashf(i, j, g_seed + 44); int mi = fmodi(i, MW_GAP), mj = fmodi(j, MW_GAP); bool byMotorway = abs(mi - MW_AT) <= 1 || abs(mj - MW_AT) <= 1;
    if (hv <= g_city.roundP && c.town && c.deg >= 3 && plain && !byMotorway) {
        c.round = true; for (int dj = -2; dj <= 2 && c.round; dj++) for (int di = -2; di <= 2; di++) { if (!di && !dj) continue; float hn = hashf(i + di, j + dj, g_seed + 44); if (hn <= g_city.roundP && hn < hv) { c.round = false; break; } } }   /* the lowest roll nearby wins */
    float k0 = c.town ? g_city.swing : lerpf(b.farm > 0.5f ? 0.14f : 0.3f, 0.5f, b.mount);   // mountain roads wind the most, farm roads the least
    c.swing = c.round ? 0.0f : (hashf(i, j, g_seed + 42) - 0.5f) * 2 * k0; return c;
}
static const Corner& cornerAt(int i, int j) { auto& m = roadCache().corner; u64 k = ckey(i, j); auto it = m.find(k); if (it != m.end()) return it->second; Corner c = cornerCalc(i, j); return m[k] = c; }
static DP latPos(int i, int j) { return cornerAt(i, j).p; }
static int latLevel(int i, int j) { const Corner& c = cornerAt(i, j); return c.deg ? c.town : 0; }
static bool latRound(int i, int j) { return cornerAt(i, j).round; }
static float roundR(int i, int j) { return latLevel(i, j) == 2 ? 18.0f : 13.5f; }   // the ring's centre line
// the centre line of a street, corner to corner (heights left for fillY)
static const std::vector<DP>& streetLine(int i, int j, int dir) {
    Street& s = streetAt(i, j, dir); if (!s.pts.empty()) return s.pts;
    int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); double sa = cornerAt(ai, aj).swing, sb = cornerAt(bi, bj).swing, bow = (hashf(i, j * 4 + dir, g_seed + 45) - 0.5) * 2 * g_city.bow * (cornerAt(ai, aj).town ? 1.0 : 0.5);
    const int n = dir >= 2 ? 14 : 10; std::vector<DP> out;
    for (int k = 0; k <= n; k++) { double t = k / (double)n, sn = sin(t * 3.14159265), w = sa * (t * t * t - 2 * t * t + t) + sb * (t * t * t - t * t) + bow * sn * sn;
        out.push_back(dir == 0 ? gridToWorld(i + t, j + w) : dir == 1 ? gridToWorld(i - w, j + t) : gridToWorld(ai + (bi - ai) * t, aj + (bj - aj) * t)); }
    s.len = 0; for (int k = 1; k <= n; k++) s.len += (float)dist2d(out[k], out[k - 1]);
    s.pts = out; return s.pts;
}
static void ledgePts(int i, int j, int dir, std::vector<DP>& out) { out = streetLine(i, j, dir); }
// cut the end of a street (pts.back()) at a roundabout's ring; for driving, carry on round the ring the way the traffic goes
static void ringEnd(std::vector<DP>& pts, DP c, double R, int arcSign) {
    while (pts.size() > 2) { if (dist2d(pts[pts.size() - 2], c) < R) pts.pop_back(); else break; }
    DP o = pts[pts.size() - 2], in = pts.back(); double d0 = dist2d(o, c), d1 = dist2d(in, c);
    double t = d0 - d1 > 1e-6 ? (d0 - R) / (d0 - d1) : 1; DP e = { o.x + (in.x - o.x) * t, o.z + (in.z - o.z) * t }; pts.back() = e;
    if (!arcSign) return; double a0 = atan2(e.z - c.z, e.x - c.x);
    for (int k = 1; k <= 6; k++) { double a = a0 + arcSign * k * (1.5 / 6); DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; pts.push_back(p); }
}
// a street's points in the direction of travel (from corner (si,sj) to corner (ei,ej)), with the roundabouts at either end worked in
static void roundEnds(std::vector<DP>& pts, int si, int sj, int ei, int ej, bool drive) {
    if (latRound(ei, ej)) ringEnd(pts, latPos(ei, ej), roundR(ei, ej), drive ? 1 : 0);
    if (latRound(si, sj)) { std::reverse(pts.begin(), pts.end()); ringEnd(pts, latPos(si, sj), roundR(si, sj), drive ? -1 : 0); std::reverse(pts.begin(), pts.end()); }
}

// ------------------------------------------------------------------ motorways
// axis 0 runs along u on the line v = 48*line + 4, axis 1 along v. side +1 is the carriageway that travels toward +axis; it
// lies on the right of the centre line (we drive on the right). pos is the distance along, in grid squares.
static const float MW_OFF = 7.3f, MW_CLEAR = 9.0f, MW_GRADE = 4.3f;   // centre line to carriageway; bridge height; most climb per grid square (6%, up to 9 where the grid bunches up)
static const int MW_EASE = 22;                        // how many squares ahead a climb can start
static inline double mwLine(int line) { return line * (double)MW_GAP + MW_AT; }
static DP mwCentre(int axis, int line, double pos) { return axis == 0 ? gridToWorld(pos, mwLine(line)) : gridToWorld(mwLine(line), pos); }
// does a surface road pass under the motorway at whole grid position k?
static bool mwCrossed(int axis, int line, int k) { int L = line * MW_GAP + MW_AT; return axis == 0 ? ledgeKind(k, L - 1, 1) && ledgeKind(k, L, 1) : ledgeKind(L - 1, k, 0) && ledgeKind(L, k, 0); }
static float mwY(int axis, int line, double pos);
static float mwNeed(int axis, int line, int k) {      // the lowest the deck may be at k
    auto& m = roadCache().need[axis]; u64 key = ckey(line, k); auto it = m.find(key); if (it != m.end()) return it->second;
    float g = 0; for (int q = -2; q <= 2; q++) { DP p = mwCentre(axis, line, k + q * 0.25); g = tmax(g, roadY(p.x, p.z)); }
    int L = line * MW_GAP + MW_AT; bool town = axis == 0 ? blockLevel(k, L) < 3 || blockLevel(k - 1, L) < 3 : blockLevel(L, k) < 3 || blockLevel(L, k - 1) < 3;
    float r = g + (town || mwCrossed(axis, line, k) ? MW_CLEAR : 2.9f);
    if (axis == 1 && fmodi(k, MW_GAP) == MW_AT) r = tmax(r, mwY(0, fdiv(k, MW_GAP), mwLine(line)) + MW_CLEAR);   // north-south goes over east-west
    return m[key] = r;
}
static float mwKnot(int axis, int line, int k) {      // the needed heights, eased so the climb never gets steep
    auto& m = roadCache().knot[axis]; u64 key = ckey(line, k); auto it = m.find(key); if (it != m.end()) return it->second;
    float s = 0; for (int q = -1; q <= 1; q++) { float e = -1e9f; for (int w = -MW_EASE; w <= MW_EASE; w++) e = tmax(e, mwNeed(axis, line, k + q + w) - MW_GRADE * tmax(0, abs(w) - 1)); s += e * (q ? 0.25f : 0.5f); }
    return m[key] = s;
}
static float mwY(int axis, int line, double pos) {
    int k = (int)floor(pos); float t = (float)(pos - k), a = mwKnot(axis, line, k - 1), b = mwKnot(axis, line, k), c = mwKnot(axis, line, k + 1), d = mwKnot(axis, line, k + 2);
    float m0 = (c - a) * 0.5f, m1 = (d - b) * 0.5f, t2 = t * t, t3 = t2 * t; return (2 * t3 - 3 * t2 + 1) * b + (t3 - 2 * t2 + t) * m0 + (-2 * t3 + 3 * t2) * c + (t3 - t2) * m1;
}
// a point beside the motorway: off metres to the right of the centre line for traffic on that side
static DP mwBeside(int axis, int line, int side, double pos, double off) {
    DP a = mwCentre(axis, line, pos - 0.02), b = mwCentre(axis, line, pos + 0.02), c = mwCentre(axis, line, pos); double dx = b.x - a.x, dz = b.z - a.z, l = sqrt(dx * dx + dz * dz) + 1e-9;
    DP p; p.x = c.x - dz / l * side * off; p.z = c.z + dx / l * side * off; p.y = mwY(axis, line, pos); return p;
}
// an interchange, where a road crosses at one of the two places kept for them and the deck is low enough for the slip roads
static bool interchange(int axis, int line, int k) {
    int m = fmodi(k, MW_GAP); if (m != 16 && m != 32) return false; auto& c = roadCache().inter[axis]; u64 key = ckey(line, k); auto it = c.find(key); if (it != c.end()) return it->second != 0;
    bool ok = mwCrossed(axis, line, k); int L = line * MW_GAP + MW_AT;
    for (int s = -1; s <= 1 && ok; s += 2) { DP p = latPos(axis == 0 ? k : L + s, axis == 0 ? L + s : k); for (int d = -1; d <= 1; d++) { float up = mwY(axis, line, k + d * 2.0) - roadY(p.x, p.z); if (up < 2 || up > 16.5f) ok = false; } }
    c[key] = ok; return ok;
}
// does a slip road come down at this street corner?
static bool slipCorner(int i, int j) {
    int mi = fmodi(i, MW_GAP), mj = fmodi(j, MW_GAP);
    return (abs(mj - MW_AT) == 1 && (mi == 16 || mi == 32) && interchange(0, fdiv(j, MW_GAP), i)) || (abs(mi - MW_AT) == 1 && (mj == 16 || mj == 32) && interchange(1, fdiv(i, MW_GAP), j));
}
// the points along each carriageway where something joins or leaves, eight to every 48 squares: four round the cloverleaf,
// then either side of the two interchange places
static const double CL_R = 42, CL_O = 9.3, CL_IN = CL_R + CL_O, CL_OUT = 264, IC_LEN = 4.4;   // loop radius, slip road offset, where loops and connectors meet the motorway
static double slotPos(int g) { static const double P[8] = { MW_AT - CL_OUT / 80, MW_AT - CL_IN / 80, MW_AT + CL_IN / 80, MW_AT + CL_OUT / 80, 16 - IC_LEN, 16 + IC_LEN, 32 - IC_LEN, 32 + IC_LEN }; return fdiv(g, 8) * (double)MW_GAP + P[fmodi(g, 8)]; }

// ------------------------------------------------------------------ graph view of the roads (routes, races, traffic)
struct NodeId { int t, i, j; };   // t 1: a street corner (i,j). t 0: a point on a carriageway: i = line*4 + axis*2 + (side > 0), j = slot
static inline bool operator==(NodeId a, NodeId b) { return a.t == b.t && a.i == b.i && a.j == b.j; }
static inline u64 nkey(NodeId n) { return ((u64)(n.t & 1) << 63) ^ ckey(n.i, n.j); }
struct MwRef { int axis, line, side; };
static inline MwRef mwRef(int i) { MwRef r = { (i >> 1) & 1, i >> 2, (i & 1) ? 1 : -1 }; return r; }
static inline NodeId mwNode(int axis, int line, int side, int slot) { NodeId n = { 0, line * 4 + axis * 2 + (side > 0), slot }; return n; }
struct GEdge { NodeId to; int kind; float hw; int ei, ej, edir; bool hwy, rev; double len; };   // hwy: a one-way motorway piece, and edir is one of these:
enum { MW_MAIN, MW_OFFRAMP, MW_ONRAMP, MW_LOOP, MW_RIGHT };
static DP nodePos(NodeId n) { if (n.t == 1) return latPos(n.i, n.j); MwRef r = mwRef(n.i); return mwBeside(r.axis, r.line, r.side, slotPos(n.j), MW_OFF); }
static inline DP mixDP(DP a, DP b, double t) { DP p; p.x = a.x + (b.x - a.x) * t; p.z = a.z + (b.z - a.z) * t; return p; }
static inline double bez(double a, double b, double c, double d, double t) { double s = 1 - t; return s * s * s * a + 3 * s * s * t * b + 3 * s * t * t * c + t * t * t * d; }
// 0 to 1 between e0 and e1 at an even climb, eased in and out at the ends
static float evenly(float e0, float e1, float t) { const float k = 0.17f; float u = clampf((t - e0) / (e1 - e0), 0, 1), q = 2 * k * (1 - k); return u < k ? u * u / q : u > 1 - k ? 1 - (1 - u) * (1 - u) / q : (u - k * 0.5f) / (1 - k); }
// a motorway piece's centre line in the direction of travel, with heights. (i,j) is its carriageway node
static void mwPts(int i, int j, int what, std::vector<DP>& out) {
    out.clear(); MwRef r = mwRef(i); double p0 = slotPos(j); int s = r.side, q = fmodi(j, 8), per = fdiv(j, 8);
    if (what == MW_MAIN) { double p1 = slotPos(j + s); int n = tmax(2, (int)ceil(fabs(p1 - p0) * 8)); for (int k = 0; k <= n; k++) out.push_back(mwBeside(r.axis, r.line, s, p0 + (p1 - p0) * k / n, MW_OFF)); return; }
    if (what == MW_OFFRAMP || what == MW_ONRAMP) {    // a diamond's slip road: hugs the carriageway, peels off, and comes down to the corner
        int I = per * MW_GAP + (q < 6 ? 16 : 32); double L = mwLine(r.line), d = s * (what == MW_OFFRAMP ? -1.0 : 1.0); const int n = 30;
        for (int k = 0; k <= n; k++) { double t = k / (double)n, a = bez(IC_LEN, 2.5, 0.7, 0, t), l = bez(0.11, 0.11, 0.45, 1, t), pos = I + d * a;
            DP g = r.axis == 0 ? gridToWorld(pos, L + s * l) : gridToWorld(L - s * l, pos), m = mwBeside(r.axis, r.line, s, pos, CL_O + tmax(0.0, l - 0.11) * 80);
            DP p = mixDP(m, g, smooth(0.08f, 0.45f, (float)t)); p.y = lerpf(m.y, roadY(p.x, p.z), evenly(0.32f, 0.97f, (float)t)); out.push_back(p); }   /* it only starts down once it's clear of the carriageway */
        if (what == MW_ONRAMP) std::reverse(out.begin(), out.end()); return;
    }
    // cloverleaf: x metres on from the crossing, y metres to the right, as the driver coming in sees it
    int ax2 = 1 - r.axis, line2 = per, s2 = what == MW_RIGHT ? (r.axis == 0 ? s : -s) : (r.axis == 0 ? -s : s); double cA = mwLine(per), cB = mwLine(r.line); const int n = 32;
    for (int k = 0; k <= n; k++) { double t = k / (double)n, x, y, xb, yb;
        if (what == MW_LOOP) { double a = t * 1.5 * 3.14159265358979; x = CL_IN + CL_R * sin(a); y = CL_IN - CL_R * cos(a); xb = -y; yb = x; }
        else { x = bez(-CL_OUT, -CL_OUT + 100, -CL_O, -CL_O, t); y = bez(CL_O, CL_O, CL_OUT - 100, CL_OUT, t); xb = y; yb = -x; }
        DP g = r.axis == 0 ? gridToWorld(cA + s * x / 80, cB + s * y / 80) : gridToWorld(cB - s * y / 80, cA + s * x / 80);
        DP a = mwBeside(r.axis, r.line, s, cA + s * x / 80, y), b = mwBeside(ax2, line2, s2, cB + s2 * xb / 80, yb);
        DP p = mixDP(mixDP(a, g, smooth(0.06f, 0.3f, (float)t)), b, smooth(0.7f, 0.94f, (float)t)); p.y = lerpf(a.y, b.y, evenly(0.1f, 0.9f, (float)t)); out.push_back(p); }
}
static double lineLen(const std::vector<DP>& p) { double s = 0; for (size_t i = 1; i < p.size(); i++) s += dist2d(p[i], p[i - 1]); return s; }
static double edgeLen(const GEdge& e) { if (e.hwy) { std::vector<DP> p; mwPts(e.ei, e.ej, e.edir, p); return lineLen(p); } streetLine(e.ei, e.ej, e.edir); return streetAt(e.ei, e.ej, e.edir).len; }
static void edgesOf(NodeId n, std::vector<GEdge>& out) {
    out.clear();
    auto addM = [&](NodeId at, int what, NodeId to) { GEdge e; e.to = to; e.kind = what == MW_MAIN ? RD_MOTORWAY : RD_SLIP; e.hw = roadHW(e.kind); e.ei = at.i; e.ej = at.j; e.edir = what; e.hwy = true; e.rev = false; e.len = edgeLen(e); out.push_back(e); };
    if (n.t == 0) {
        MwRef r = mwRef(n.i); int s = r.side, q = fmodi(n.j, 8), per = fdiv(n.j, 8), L = r.line * MW_GAP + MW_AT; NodeId on = n; on.j += s; addM(n, MW_MAIN, on);
        if (q < 4) { int tq = s > 0 ? q : 3 - q;      // round the cloverleaf: first the right turn, then past the bridge the loop that makes a left
            if (tq == 0) { int s2 = r.axis == 0 ? s : -s; addM(n, MW_RIGHT, mwNode(1 - r.axis, per, s2, r.line * 8 + (s2 > 0 ? 3 : 0))); }
            if (tq == 2) { int s2 = r.axis == 0 ? -s : s; addM(n, MW_LOOP, mwNode(1 - r.axis, per, s2, r.line * 8 + (s2 > 0 ? 1 : 2))); }
        } else if ((q & 1) == (s > 0 ? 0 : 1)) { int I = per * MW_GAP + (q < 6 ? 16 : 32); if (interchange(r.axis, r.line, I)) { NodeId c = { 1, r.axis == 0 ? I : L - s, r.axis == 0 ? L + s : I }; addM(n, MW_OFFRAMP, c); } }
        return;
    }
    auto addL = [&](int i, int j, int dir, bool rev) {
        int k = ledgeKind(i, j, dir); if (!k) return; GEdge e; e.kind = k; e.hw = roadHW(k); e.ei = i; e.ej = j; e.edir = dir; e.hwy = false; e.rev = rev;
        int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); NodeId t; t.t = 1; if (rev) { t.i = ai; t.j = aj; } else { t.i = bi; t.j = bj; } e.to = t; e.len = edgeLen(e); out.push_back(e);
    };
    addL(n.i, n.j, 0, false); addL(n.i - 1, n.j, 0, true); addL(n.i, n.j, 1, false); addL(n.i, n.j - 1, 1, true);
    addL(n.i, n.j, 2, false); addL(n.i - 1, n.j - 1, 2, true); addL(n.i, n.j - 1, 3, false); addL(n.i - 1, n.j, 3, true);   // diagonals
    for (int axis = 0; axis < 2; axis++) {            // the slip road up from this corner, if it's at an interchange
        int along = axis == 0 ? n.i : n.j, across = axis == 0 ? n.j : n.i, d = fmodi(across, MW_GAP) - MW_AT, m = fmodi(along, MW_GAP); if (abs(d) != 1 || (m != 16 && m != 32)) continue;
        int line = fdiv(across, MW_GAP), s = axis == 0 ? d : -d; if (!interchange(axis, line, along)) continue;
        NodeId to = mwNode(axis, line, s, fdiv(along, MW_GAP) * 8 + (m == 16 ? 4 : 6) + (s > 0 ? 1 : 0)); addM(to, MW_ONRAMP, to);
    }
}
// the points of an edge, from its start node to its end node as seen by the caller
static void edgePts(const GEdge& e, std::vector<DP>& out, bool drive = true) {
    if (e.hwy) { mwPts(e.ei, e.ej, e.edir, out); return; }
    ledgePts(e.ei, e.ej, e.edir, out); int ai, aj, bi, bj; ledgeEnds(e.ei, e.ej, e.edir, ai, aj, bi, bj);
    if (e.rev) { std::reverse(out.begin(), out.end()); roundEnds(out, bi, bj, ai, aj, drive); } else roundEnds(out, ai, aj, bi, bj, drive);
}
// a whole route's centre line: the edges in order, and at each roundabout the ring itself (the way traffic drives it) from
// where one street enters to where the next leaves. closed: the last edge comes back to the first.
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
        curE = (int)k; edgePts(es[k], pts, false); if (pts.empty()) continue;
        if (!raw.empty() && k > 0 && ringAt(es[k - 1].to)) arcTo(es[k - 1].to, pts[0]);
        for (size_t i = raw.empty() ? 0 : 1; i < pts.size(); i++) put(pts[i]);
    }
    if (closed && n && !raw.empty()) { curE = (int)n - 1; if (ringAt(es[n - 1].to)) arcTo(es[n - 1].to, raw[0]); put(raw[0]); }
}
// The nearest junction to a point. With a height, a car up on a motorway gets the next point along its own carriageway
// instead of a street corner underneath it.
static bool nearestNode(double x, double z, NodeId& best, float y = NOY) {
    double u, v; worldToGrid(x, z, u, v);
    if (y != NOY) for (int axis = 0; axis < 2; axis++) {
        double pos = axis == 0 ? u : v, across = axis == 0 ? v : u; int line = (int)floor((across - MW_AT) / MW_GAP + 0.5); double d = (across - mwLine(line)) * LAT; if (fabs(d) > 24) continue;
        if (fabsf(mwY(axis, line, pos) - y) > 3.5f) continue; int s = (d > 0) == (axis == 0) ? 1 : -1; int g = (int)floor(pos / MW_GAP) * 8 - 2;
        if (s > 0) { while (slotPos(g) <= pos) g++; } else { g += 12; while (slotPos(g) >= pos) g--; }
        best = mwNode(axis, line, s, g); return true;
    }
    int ci = (int)floor(u + 0.5), cj = (int)floor(v + 0.5); double bd = 1e18; int found = -1;
    for (int r = 0; r <= 40 && (found < 0 || r <= found * 3 / 2 + 1); r++) for (int b = -r; b <= r; b++) for (int a = -r; a <= r; a++) {
        if (tmax(abs(a), abs(b)) != r) continue; const Corner& c = cornerAt(ci + a, cj + b); if (!c.deg) continue;
        double d = (c.p.x - x) * (c.p.x - x) + (c.p.z - z) * (c.p.z - z); if (d < bd) { bd = d; best.t = 1; best.i = ci + a; best.j = cj + b; if (found < 0) found = r; } }
    return found >= 0;
}
// from a car on a motorway to the point ahead that nearestNode gave it: the bit of carriageway between them
static void mwTo(double x, double z, NodeId n, std::vector<DP>& out) {
    MwRef r = mwRef(n.i); double u, v; worldToGrid(x, z, u, v); double p0 = r.axis == 0 ? u : v, p1 = slotPos(n.j); int k = (int)(fabs(p1 - p0) * 10); out.clear();
    for (int q = 0; q < k; q++) out.push_back(mwBeside(r.axis, r.line, r.side, p0 + (p1 - p0) * q / k, MW_OFF));
}
// a motorway within `reach` metres of a point: the last junction on it before that point, on the given side
static bool motorwayNear(double x, double z, double reach, int side, NodeId& n) {
    double u, v; worldToGrid(x, z, u, v); double bd = reach / LAT; bool ok = false;
    for (int axis = 0; axis < 2; axis++) { double pos = axis == 0 ? u : v, across = axis == 0 ? v : u; int line = (int)floor((across - MW_AT) / MW_GAP + 0.5); double d = fabs(across - mwLine(line)); if (d > bd) continue; bd = d; ok = true;
        int g = (int)floor(pos / MW_GAP) * 8 - 2; if (side > 0) { while (slotPos(g + 1) <= pos) g++; } else { g += 12; while (slotPos(g - 1) >= pos) g--; } n = mwNode(axis, line, side, g); }
    return ok;
}

// ------------------------------------------------------------------ every road in an area, for the mesher
// ghost: the first and last points only steer the ends, so neighbouring pieces meet exactly. skip0, skip1: metres at each end with no paint
struct RoadLine { std::vector<DP> p; float hw; int kind; bool ghost; float skip0 = 0, skip1 = 0; };
static void addLine(std::vector<RoadLine>& out, const std::vector<DP>& pts, int kind, bool extend, bool ghost = false) {
    RoadLine r; r.hw = roadHW(kind); r.kind = kind; r.ghost = ghost; size_t n = pts.size(); if (n < 2) return;
    auto past = [&](DP a, DP b) { double l = dist2d(a, b); if (l > 0.01) { DP e = { a.x - (b.x - a.x) / l * r.hw, a.z - (b.z - a.z) / l * r.hw }; r.p.push_back(e); } };
    if (extend) past(pts[0], pts[1]);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) { DP a = pts[i - 1], b = pts[i]; int c = (int)(dist2d(a, b) / 10.0);   // keep pieces short so the road can follow the ground
            for (int k = 1; k <= c; k++) { double t = k / (double)(c + 1); DP m = mixDP(a, b, t); if (a.y != NOY && b.y != NOY) m.y = lerpf(a.y, b.y, (float)t); r.p.push_back(m); } }
        r.p.push_back(pts[i]);
    }
    if (extend) past(pts[n - 1], pts[n - 2]);
    fillY(r.p); out.push_back(r);
}
// the range of grid cells that can reach into a box
static void gridRange(double x0, double z0, double x1, double z1, int& i0, int& j0, int& i1, int& j1) {
    double u0 = 1e18, v0 = 1e18, u1 = -1e18, v1 = -1e18; for (int b = 0; b <= 4; b++) for (int a = 0; a <= 4; a++) { double u, v; worldToGrid(x0 + (x1 - x0) * a / 4, z0 + (z1 - z0) * b / 4, u, v); u0 = tmin(u0, u); u1 = tmax(u1, u); v0 = tmin(v0, v); v1 = tmax(v1, v); }
    i0 = (int)floor(u0) - 2; i1 = (int)floor(u1) + 2; j0 = (int)floor(v0) - 2; j1 = (int)floor(v1) + 2;
}
static void gatherRoads(double x0, double z0, double x1, double z1, std::vector<RoadLine>& out) {
    std::vector<DP> pts; int i0, j0, i1, j1; gridRange(x0, z0, x1, z1, i0, j0, i1, j1);
    auto inBox = [&](const std::vector<DP>& p, double m) { double a0 = 1e18, a1 = -1e18, b0 = 1e18, b1 = -1e18; for (const DP& q : p) { a0 = tmin(a0, q.x); a1 = tmax(a1, q.x); b0 = tmin(b0, q.z); b1 = tmax(b1, q.z); } return a1 + m >= x0 && a0 - m <= x1 && b1 + m >= z0 && b0 - m <= z1; };
    for (int i = i0; i <= i1; i++) for (int j = j0; j <= j1; j++) {
        for (int dir = 0; dir < 4; dir++) {
            int k = ledgeKind(i, j, dir); if (!k) continue; ledgePts(i, j, dir, pts); if (!inBox(pts, 14)) continue;
            int ai, aj, bi, bj; ledgeEnds(i, j, dir, ai, aj, bi, bj); roundEnds(pts, ai, aj, bi, bj, false); addLine(out, pts, k, true);
            // the paint stops short of a junction, but runs straight on where the road simply continues
            auto skipAt = [&](int ci, int cj) { const Corner& c = cornerAt(ci, cj); if (c.round) return roadHW(k) + 9; return roadHW(k) + (c.deg > 2 || slipCorner(ci, cj) ? c.wide + 3 : 0.0f); };
            out.back().skip0 = skipAt(ai, aj); out.back().skip1 = skipAt(bi, bj);
        }
        if (latRound(i, j)) {   // the roundabout's ring
            DP c = latPos(i, j); double R = roundR(i, j); pts.clear(); for (int k = 0; k <= 28; k++) { double a = k * 6.2831853 / 28; DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; pts.push_back(p); }
            if (inBox(pts, 14)) addLine(out, pts, latLevel(i, j) == 2 ? RD_STREET : RD_LANE, false);
        }
    }
    for (int axis = 0; axis < 2; axis++) {            // the motorways last, so they draw on top on the map
        int a0 = axis == 0 ? i0 : j0, a1 = axis == 0 ? i1 : j1, c0 = axis == 0 ? j0 : i0, c1 = axis == 0 ? j1 : i1;
        for (int line = fdiv(c0 - MW_AT - 4, MW_GAP); line <= fdiv(c1 - MW_AT + 4, MW_GAP); line++) {
            if (mwLine(line) < c0 - 4 || mwLine(line) > c1 + 4) continue;
            for (int k = a0; k <= a1; k++) for (int s = -1; s <= 1; s += 2) { pts.clear(); for (int q = -1; q <= 9; q++) pts.push_back(mwBeside(axis, line, s, k + (s > 0 ? q : 8 - q) / 8.0, MW_OFF)); if (inBox(pts, 14)) addLine(out, pts, RD_MOTORWAY, false, true); }
            for (int g = fdiv(a0 - 5, MW_GAP) * 8; slotPos(g) <= a1 + 5; g++) for (int s = -1; s <= 1; s += 2) {
                if (slotPos(g) < a0 - 5) continue; int q = fmodi(g, 8), what = -1, node = mwNode(axis, line, s, g).i;
                if (q < 4) { int tq = s > 0 ? q : 3 - q; if (tq == 0) what = MW_RIGHT; if (tq == 2) what = MW_LOOP; }
                else if (interchange(axis, line, fdiv(g, 8) * MW_GAP + (q < 6 ? 16 : 32))) what = (q & 1) == (s > 0 ? 0 : 1) ? MW_OFFRAMP : MW_ONRAMP;
                if (what < 0) continue; mwPts(node, g, what, pts); if (inBox(pts, 14)) addLine(out, pts, RD_SLIP, false);
            }
        }
    }
}
// metres from a point to the nearest road's edge (negative: on the road), out of a gathered set
static double roadGap(const std::vector<RoadLine>& rs, double x, double z) {
    double best = 1e9; for (const RoadLine& r : rs) for (size_t i = 1; i < r.p.size(); i++) { double dx = r.p[i].x - r.p[i - 1].x, dz = r.p[i].z - r.p[i - 1].z, l2 = dx * dx + dz * dz, t = l2 > 1e-9 ? ((x - r.p[i - 1].x) * dx + (z - r.p[i - 1].z) * dz) / l2 : 0; t = t < 0 ? 0 : t > 1 ? 1 : t;
        double qx = r.p[i - 1].x + dx * t - x, qz = r.p[i - 1].z + dz * t - z; best = tmin(best, sqrt(qx * qx + qz * qz) - r.hw); } return best;
}

// ------------------------------------------------------------------ points of interest (at most one per 640 m square)
// the junction a square's point of interest belongs to: a real one if there is one, starting from a random corner
static bool poiNode(int ci, int cj, int skip, NodeId& n) {
    u32 h = hash2(ci, cj, g_seed + 30); for (int want = 3; want >= 2; want--) for (int k = 0; k < 64; k++) { int q = (k * 27 + (int)(h % 64)) & 63, i = ci * 8 + (q & 7), j = cj * 8 + (q >> 3);
        if (abs(fmodi(i, MW_GAP) - MW_AT) <= 1 || abs(fmodi(j, MW_GAP) - MW_AT) <= 1) continue; const Corner& c = cornerAt(i, j); if (c.round || (want == 3 ? c.deg < 3 : c.deg != 2)) continue; if (skip-- > 0) continue; n.t = 1; n.i = i; n.j = j; return true; }
    return false;
}
static Poi poiCalc(int ci, int cj) {
    Poi p; p.type = POI_NONE; p.ci = ci; p.cj = cj; p.x = p.z = 0; p.y = 0; p.raceKind = RK_CHECKPOINT; NodeId n; if (!poiNode(ci, cj, 0, n)) return p;
    u32 r = hash2(ci, cj, g_seed + 50); float f = (r >> 8) * (1.0f / 16777216.0f); DP h = nodePos(n); Bio b = bioAt(h.x, h.z); bool town = b.urban > SUB_T; p.x = h.x; p.z = h.z;
    bool onMw = (fmodi(ci, 6) == 0) != (fmodi(cj, 6) == 0);
    if (ci == 0 && cj == 0) p.type = POI_GARAGE;
    else if (f < (town ? 0.3f : 0.12f)) p.type = POI_GARAGE;
    else if (f < 0.68f) { p.type = POI_RACE; u32 k = r % 10; p.raceKind = town ? (k < 4 ? RK_CIRCUIT : k < 7 ? RK_CHECKPOINT : RK_BLITZ) : (k < 5 ? RK_CHECKPOINT : k < 9 ? RK_BLITZ : RK_CIRCUIT); }
    else if (b.mount > 0.4f && f < 0.85f) p.type = POI_VISTA;
    else if (onMw || (!town && f < 0.8f)) p.type = POI_TRAP;
    if (p.type == POI_GARAGE || p.type == POI_VISTA) {   // off the junction, on a spot that's clear of every road
        bool ok = false;
        for (int skip = 0; skip < (p.type == POI_GARAGE && !ci && !cj ? 40 : 4) && !ok; skip++) {
            if (!poiNode(ci, cj, skip, n)) break; h = nodePos(n); std::vector<RoadLine> rs; gatherRoads(h.x - 90, h.z - 90, h.x + 90, h.z + 90, rs);
            for (int k = 0; k < 48 && !ok; k++) { double a = (k % 16) * 0.3926991, d = 24 + (k / 16) * 9, x = h.x + cos(a) * d, z = h.z + sin(a) * d, gap = roadGap(rs, x, z); if (gap < 1 || gap > 14) continue;
                if (p.type == POI_VISTA) { if (gap < 5) continue; }
                else { bool clear = true; for (int c = 0; c < 9 && clear; c++) if (roadGap(rs, x + 12 + (c % 3 - 1) * 9.5, z + 14 + (c / 3 - 1) * 7.5) < 1.5) clear = false; if (!clear) continue; }
                ok = true; p.x = x; p.z = z; }
        }
        if (!ok) { p.type = POI_NONE; return p; }
    }
    p.y = roadY(p.x, p.z);
    if (p.type == POI_TRAP) {
        if (onMw) { int axis = fmodi(cj, 6) == 0 ? 0 : 1; DP m = mwBeside(axis, fdiv(axis == 0 ? cj : ci, 6), (r & 1) ? 1 : -1, (axis == 0 ? ci : cj) * 8 + 4.0, MW_OFF); p.x = m.x; p.z = m.z; p.y = m.y; }
        else { std::vector<GEdge> ed; edgesOf(n, ed); std::vector<DP> pts; edgePts(ed[r % ed.size()], pts); DP m = pts[pts.size() / 2]; p.x = m.x; p.z = m.z; p.y = m.y != NOY ? m.y : roadY(m.x, m.z); }
    }
    return p;
}
static bool poiAt(int ci, int cj, Poi& p) { auto& m = roadCache().poi; u64 k = ckey(ci, cj); auto it = m.find(k); if (it == m.end()) { Poi q = poiCalc(ci, cj); it = m.insert(std::make_pair(k, q)).first; } p = it->second; return p.type != POI_NONE; }
static inline u64 poiKey(int ci, int cj) { return ckey(ci, cj); }
