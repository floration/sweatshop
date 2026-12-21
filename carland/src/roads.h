// roads.h - the road network: where the roads run, how high they are, and the graph that traffic, races and the GPS use.
//
// It is laid out the way American road maps are, in layers, each filled in between the one before:
//   motorways    wandering a few km apart, one-way carriageways bridged over everything, with interchanges and cloverleafs
//   main roads   the "section line" roads. On farmland they are the surveyors' straight one-mile grid (960 m here); in
//                hills and woods they wind and thin out; in town they are the avenues, knocked out of line, with old
//                highways cutting across them at an angle
//   superblocks  what lies between the main roads. Each is laid out by itself, by a pattern that suits its zone, and at its
//                own angle: tight square blocks downtown (turned to the river or the railway, not to the compass), long
//                narrow blocks in the older neighbourhoods, big ones round the works, and in the suburbs curving lanes,
//                loops and cul-de-sacs with only a few ways in. Where two patterns meet at an avenue they don't line up.
// Every part is a pure function of the seed. A superblock only ever joins its neighbours through the main road between
// them, which gathers up both sides' streets and makes the junctions, so nothing depends on the order things are made in.
#pragma once
#include "maps.h"

static const float NOY = -1e9f;                       // "height not worked out yet"
struct DP { double x, z; float y = NOY; };
static const double CELL = 640.0, LAT = 80.0;         // the spacing of points of interest, and the unit of the warped grid
static const int SK = 12;                             // main roads are 12 units (960 m) apart
enum { RK_NONE, RD_COUNTRY = 1, RD_MOTORWAY, RD_STREET, RD_LANE, RD_AVENUE, RD_SLIP };   // country road, one carriageway, city street, suburban street, avenue, slip road
static inline float roadHW(int kind) { static const float W[7] = { 0, 6.0f, 5.9f, 8.0f, 5.5f, 10.6f, 3.9f }; return W[kind]; }       // half width, pavements included
static inline float roadEdgeW(int kind) { static const float W[7] = { 0, 1.0f, 0.9f, 2.8f, 1.6f, 2.8f, 0.5f }; return W[kind]; }     // the pavement or shoulder's part of that
static inline bool isRaised(int kind) { return kind == RD_MOTORWAY || kind == RD_SLIP; }
static inline bool hasPavement(int kind) { return kind >= RD_STREET && kind <= RD_AVENUE; }
static inline double dist2d(DP a, DP b) { return sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }
static inline DP mixDP(DP a, DP b, double t) { DP p; p.x = a.x + (b.x - a.x) * t; p.z = a.z + (b.z - a.z) * t; return p; }
static void fillY(std::vector<DP>& p) { for (DP& q : p) if (q.y == NOY) q.y = roadY(q.x, q.z); }
static double lineLen(const std::vector<DP>& p) { double s = 0; for (size_t i = 1; i < p.size(); i++) s += dist2d(p[i], p[i - 1]); return s; }

struct CityGenCfg {
    float roundP = 0.03f;     // chance a crossroads inside a superblock is a roundabout (they're rare in the US)
    float diagP = 0.24f;      // chance of an old highway running diagonally along any one line of squares
    float dropCross = 0.52f;  // suburbs: how many of the cross streets are left out
    float dropAlong = 0.14f;  // suburbs: how many pieces of the lanes themselves are left out
    float waysIn = 230;       // suburbs: least distance between two ways in off the main roads (m)
};
static CityGenCfg g_city;

// ------------------------------------------------------------------ the warp: grid (u,v) to the world and back
struct WarpLayer { double size, amp; u32 salt; };     // the slope of a layer is at most 3.75 * amp / size, which must stay under 0.5
static const WarpLayer WARP[2] = { { 1900, 100, 210 }, { 5600, 510, 220 } };   // broad sweeps: this is what bends the motorways
static inline DP warpD(const WarpLayer& w, double x, double z) { DP d; d.x = (vnoise(x / w.size, z / w.size, g_seed + w.salt) - 0.5) * 2 * w.amp; d.z = (vnoise(x / w.size + 0.5, z / w.size + 0.5, g_seed + w.salt + 1) - 0.5) * 2 * w.amp; return d; }
static DP gridToWorld(double u, double v) { DP p; p.x = u * LAT; p.z = v * LAT; for (const WarpLayer& w : WARP) { DP d = warpD(w, p.x, p.z); p.x += d.x; p.z += d.z; } return p; }
static void worldToGrid(double x, double z, double& u, double& v) {
    for (int k = 1; k >= 0; k--) { double qx = x, qz = z; for (int it = 0; it < 24; it++) { DP d = warpD(WARP[k], qx, qz); double nx = x - d.x, nz = z - d.z, e = fabs(nx - qx) + fabs(nz - qz); qx = nx; qz = nz; if (e < 0.01) break; } x = qx; z = qz; }
    u = x / LAT; v = z / LAT;
}

// ------------------------------------------------------------------ what's been worked out so far (one cache per thread)
enum PoiType { POI_NONE, POI_RACE, POI_GARAGE, POI_TRAP, POI_VISTA };
enum RaceKind { RK_CHECKPOINT, RK_CIRCUIT, RK_BLITZ };
struct Poi { int type, ci, cj; double x, z; int raceKind; float y; };
struct NodeId { int t, i, j, k = 0; NodeId() : t(0), i(0), j(0) {} NodeId(int T, int I, int J, int K = 0) : t(T), i(I), j(J), k(K) {} };
//   t 0: a point on a carriageway: i = line*4 + axis*2 + (side > 0), j = slot
//   t 1: a main road junction (i,j)
//   t 2: somewhere a street joins a main road: the road (i,j) and k = dir | cut << 2
//   t 3: a junction inside a superblock: the superblock's first square (i,j) and k = half | index << 2
static inline bool operator==(NodeId a, NodeId b) { return a.t == b.t && a.i == b.i && a.j == b.j && a.k == b.k; }
static inline u64 nkey(NodeId n) { return ((u64)(n.t & 3) << 62) | ((u64)(n.i & 0x7fffff) << 39) | ((u64)(n.j & 0x7fffff) << 16) | (u64)(n.k & 0xffff); }
struct Corner { DP p; int deg; bool round; u8 town; float wide, R; };   // town: 0 country, 1 suburb, 2 city. wide: half width of the widest road here. R: the roundabout ring's centre line
struct Rect { int a, b, w, h; };                      // a superblock: this many squares
static inline bool operator==(Rect p, Rect q) { return p.a == q.a && p.b == q.b && p.w == q.w && p.h == q.h; }
struct Join { int a, b, half, e; };                   // a superblock's street, where it joins a main road
struct MainRoad {                                     // the main road along one side of a square, or across it
    int kind; std::vector<DP> p; std::vector<double> s; double x0, z0, x1, z1, slip[2]; bool cut;
    std::vector<double> cs; std::vector<std::vector<Join>> join; std::vector<std::vector<DP>> sub; std::vector<float> subLen; int slipCut[2];   // where it's cut into pieces by junctions, and the pieces
};
struct FNode { DP p; bool round, on; float R; int m, n; std::vector<int> e; };
struct FEdge { int a, b, hit; double hs; int kind, cut; bool on, done; std::vector<DP> p; float len; double x0, z0, x1, z1; };   // from node a to node b, or (hit >= 0) to that side of the superblock, hs metres along it
struct FSide { int a, b, dir; bool rev; };
struct Lot { DP c; float yaw, hx, hz, h; u8 kind, zone; u32 seed; };   // a plot with something built on it (town.h)
struct Face { int a, b, half; Rect r; Zone zone; bool town, motor, lotsDone; std::vector<FSide> side; std::vector<DP> poly; std::vector<int> pe; std::vector<double> ps; double x0, z0, x1, z1; DP c; std::vector<FNode> n; std::vector<FEdge> e; std::vector<Lot> lots; };
struct SkNode { bool have = false, dirs = false; DP p; double u, v; float way[8]; int deg; };
struct SkKinds { signed char k[4] = { -1, -1, -1, -1 }; signed char diag = -1; bool haveR = false; Rect r; };
struct RoadCache {
    u32 seed = 0; std::unordered_map<u64, char> split[3]; std::unordered_map<u64, SkKinds> sq; std::unordered_map<u64, SkNode> node; std::unordered_map<u64, MainRoad> road[4]; std::unordered_map<u64, Face> face[3]; std::unordered_map<u64, Corner> corner;
    std::unordered_map<u64, float> need[2], knot[2], unit[2]; std::unordered_map<u64, char> inter[2]; std::unordered_map<u64, Poi> poi; Face* lastF = 0;
    void clear() { for (auto& m : split) m.clear(); sq.clear(); node.clear(); for (auto& m : road) m.clear(); for (auto& m : face) m.clear(); corner.clear(); for (int a = 0; a < 2; a++) { need[a].clear(); knot[a].clear(); unit[a].clear(); inter[a].clear(); } poi.clear(); lastF = 0; }
};
static RoadCache& roadCache() { static thread_local RoadCache c; return c; }
// Start using the cache for the current world. The cache is only ever emptied here, never in the middle of a query, because
// callers hold on to references into it.
static void syncRoads() { RoadCache& c = roadCache(); if (c.seed != g_seed || c.face[0].size() > 700 || c.corner.size() > 150000) { c.clear(); c.seed = g_seed; } }
struct GraphCache { GraphCache() { syncRoads(); } ~GraphCache() {} };

// ------------------------------------------------------------------ superblocks
static const int MW_GAP = 72, MW_AT = 6;              // motorways run on grid lines 72k + 6, down the middle of a row of squares
static inline bool mwSquare(int a) { return fmodi(a, 6) == 0; }
static bool blockSplit(int lv, int bi, int bj) {
    auto& m = roadCache().split[lv]; u64 key = ckey(bi, bj); auto it = m.find(key); if (it != m.end()) return it->second != 0;
    int n = (1 << lv) * SK, k = lv + 1; bool s = false; for (int b = 0; b < k && !s; b++) for (int a = 0; a < k && !s; a++) { DP p = gridToWorld(bi * n + (a + 0.5) * n / k, bj * n + (b + 0.5) * n / k); if (wantBlock(p.x, p.z) < lv) s = true; }
    m[key] = s; return s;
}
static int blockLevel(int a, int b) { int lv = 2; while (lv > 0 && blockSplit(lv, a >> lv, b >> lv)) lv--; return lv; }
// does an old highway cut across square (a,b)? 2: from (a,b) to (a+1,b+1). 3: from (a,b+1) to (a+1,b). They keep going for several squares
static int diagOf(int a, int b) {
    SkKinds& q = roadCache().sq[ckey(a, b)]; if (q.diag >= 0) return q.diag; int d = 0;
    if (!mwSquare(a) && !mwSquare(b) && blockLevel(a, b) == 0) {
        if (hashf(a - b, fdiv(a, 9), g_seed + 48) < g_city.diagP) d = 2; else if (hashf(a + b, fdiv(a, 9), g_seed + 49) < g_city.diagP) d = 3;
        if (d) { DP c = gridToWorld((a + 0.5) * SK, (b + 0.5) * SK); Bio bi = bioAt(c.x, c.z); if (bi.urban < SUB_T - 0.02f || baseH(c.x, c.z, bi) < 2) d = 0; }
    }
    return roadCache().sq[ckey(a, b)].diag = (signed char)d;
}
static Rect cellRect(int a, int b) {
    { SkKinds& q = roadCache().sq[ckey(a, b)]; if (q.haveR) return q.r; }
    int lv = blockLevel(a, b), n = 1 << lv, bi = a >> lv, bj = b >> lv; Rect r = { bi * n, bj * n, n, n };
    if (lv < 2 && !(lv == 0 && diagOf(a, b))) {       // some pairs of superblocks merge into one long one
        static const float P[2] = { 0.42f, 0.4f }; u32 h = hash2(bi >> 1, bj >> 1, g_seed + 230 + lv); bool alongX = ((h >> 8) & 1) != 0; int which = (h >> 9) & 3;   // both pairs, or just one
        if ((h & 255) / 256.0f < P[lv] && (which == 0 || (which & 1) == ((alongX ? bj : bi) & 1))) {
            int si = alongX ? bi ^ 1 : bi, sj = alongX ? bj : bj ^ 1;
            if (blockLevel(si << lv, sj << lv) == lv && !(lv == 0 && diagOf(si, sj))) { if (alongX) { r.a = (bi & ~1) * n; r.w = 2 * n; } else { r.b = (bj & ~1) * n; r.h = 2 * n; } }
        }
    }
    SkKinds& q = roadCache().sq[ckey(a, b)]; q.r = r; q.haveR = true; return r;
}

// ------------------------------------------------------------------ main roads
// dir 0 runs from junction (a,b) to (a+1,b), dir 1 to (a,b+1). Across the square (a,b): dir 2 is (a,b)-(a+1,b+1), dir 3 is (a,b+1)-(a+1,b)
static inline void roadEnds(int a, int b, int dir, int& ai, int& aj, int& bi, int& bj) { ai = a; aj = b; bi = a + 1; bj = b + 1; if (dir == 0) bj = b; else if (dir == 1) bi = a; else if (dir == 3) { aj = b + 1; bj = b; } }
static SkNode& skNode(int a, int b) {
    SkNode& n = roadCache().node[ckey(a, b)]; if (n.have) return n;
    DP q = gridToWorld(a * SK, b * SK); Bio bi = bioAt(q.x, q.z); bool town = bi.urban > SUB_T - 0.03f;
    double J = (town ? 0.17 : lerpf(0.23f, 0.015f, smooth(0.35f, 0.6f, bi.farm))) * SK, du = (hashf(a, b, g_seed + 41) - 0.5f) * 2 * J, dv = (hashf(a, b, g_seed + 42) - 0.5f) * 2 * J;
    auto keep = [](int i, double& d) { int m = fmodi(i, 6); if (m == 0) d = tmin(d, 1.2); if (m == 1) d = tmax(d, -1.2); }; keep(a, du); keep(b, dv);   // not too near a motorway
    n.u = a * SK + du; n.v = b * SK + dv; n.p = gridToWorld(n.u, n.v); n.have = true; return n;
}
static int mainKind(int a, int b, int dir) {
    { SkKinds& q = roadCache().sq[ckey(a, b)]; if (q.k[dir] >= 0) return q.k[dir]; } int k = 0;
    if (dir >= 2) k = diagOf(a, b) == dir ? RD_AVENUE : 0;
    else if (!(cellRect(a, b) == (dir == 0 ? cellRect(a, b - 1) : cellRect(a - 1, b)))) { DP p = skNode(a, b).p, q = dir == 0 ? skNode(a + 1, b).p : skNode(a, b + 1).p, m = mixDP(p, q, 0.5); Bio bi = bioAt(m.x, m.z); k = bi.urban <= SUB_T || baseH(m.x, m.z, bi) < 1 ? RD_COUNTRY : RD_AVENUE; }
    roadCache().sq[ckey(a, b)].k[dir] = (signed char)k; return k;
}
static inline double mwLine(int line) { return line * (double)MW_GAP + MW_AT; }
// where the main road in column c crosses a motorway (how far along the motorway)
static double crossPos(int axis, int line, int c) { return axis == 0 ? (skNode(c, line * 6).u + skNode(c, line * 6 + 1).u) * 0.5 : (skNode(line * 6, c).v + skNode(line * 6 + 1, c).v) * 0.5; }
static bool crossesMw(int a, int b, int dir, int& axis, int& line, int& c) { if (dir == 1 && mwSquare(b)) { axis = 0; line = fdiv(b, 6); c = a; return true; } if (dir == 0 && mwSquare(a)) { axis = 1; line = fdiv(a, 6); c = b; return true; } return false; }
static inline DP mwAcross(int axis, int line, double pos, double off) { return axis == 0 ? gridToWorld(pos, mwLine(line) + off) : gridToWorld(mwLine(line) + off, pos); }
// the eight ways a road can leave a junction, and the main road each one is
static const int WAYS[8][4] = { { 0, 0, 0, 0 }, { 0, 0, 2, 0 }, { 0, 0, 1, 0 }, { -1, 0, 3, 1 }, { -1, 0, 0, 1 }, { -1, -1, 2, 1 }, { 0, -1, 1, 1 }, { 0, -1, 3, 0 } };   // da, db, dir, and whether it's the road's far end
static const SkNode& junction(int a, int b) {         // with the direction each road leaves in: straight toward where it's going, eased apart so none are too tight
    SkNode& n = skNode(a, b); if (n.dirs) return n; int w[8], c = 0; double g[8]; n.deg = 0;
    for (int q = 0; q < 8; q++) { n.way[q] = 0; int ra = a + WAYS[q][0], rb = b + WAYS[q][1], dir = WAYS[q][2]; if (!mainKind(ra, rb, dir)) continue; int ai, aj, bi, bj; roadEnds(ra, rb, dir, ai, aj, bi, bj); bool far_ = WAYS[q][3] != 0; DP to = far_ ? skNode(ai, aj).p : skNode(bi, bj).p;
        int axis, line, col; if (crossesMw(ra, rb, dir, axis, line, col)) to = mwAcross(axis, line, crossPos(axis, line, col), far_ ? 1.6 : -1.6);
        w[c] = q; g[c++] = atan2(to.z - n.p.z, to.x - n.p.x); }
    n.deg = c; for (int i = 1; i < c; i++) for (int k = i; k > 0 && g[k] < g[k - 1]; k--) { std::swap(g[k], g[k - 1]); std::swap(w[k], w[k - 1]); }
    if (c > 1) { double least = tmin(1.1, 0.93 * 6.2831853 / c); for (int it = 0; it < 60; it++) for (int i = 0; i < c; i++) { int k = (i + 1) % c; double d = g[k] - g[i] + (k == 0 ? 6.2831853 : 0); if (d < least) { g[i] -= (least - d) * 0.5; g[k] += (least - d) * 0.5; } } }
    for (int i = 0; i < c; i++) n.way[w[i]] = (float)g[i]; n.dirs = true; return n;
}
static void hermite(std::vector<DP>& out, DP a, double adir, DP b, double bdir) {   // from a to b, leaving and arriving in the given directions; b itself is included, a isn't
    double d = dist2d(a, b), m = d * 0.75; int n = tmax(4, (int)(d / 18)); for (int k = 1; k <= n; k++) { double t = k / (double)n, t2 = t * t, t3 = t2 * t, h1 = t3 - 2 * t2 + t, h2 = 3 * t2 - 2 * t3, h3 = t3 - t2;
        DP p; p.x = a.x * (1 - h2) + b.x * h2 + m * (h1 * cos(adir) + h3 * cos(bdir)); p.z = a.z * (1 - h2) + b.z * h2 + m * (h1 * sin(adir) + h3 * sin(bdir)); out.push_back(p); }
}
static MainRoad& mainRoad(int a, int b, int dir) {
    auto& m = roadCache().road[dir]; u64 key = ckey(a, b); auto it = m.find(key); if (it != m.end()) return it->second;
    MainRoad r; r.kind = mainKind(a, b, dir); r.cut = false; r.slip[0] = r.slip[1] = -1; r.slipCut[0] = r.slipCut[1] = -1; int s0 = -1, s1 = -1;
    if (r.kind) {
        int ai, aj, bi, bj; roadEnds(a, b, dir, ai, aj, bi, bj); static const int W0[4] = { 0, 2, 1, 7 }, W1[4] = { 4, 6, 5, 3 }; const SkNode &A = junction(ai, aj), &B = junction(bi, bj); double da = A.way[W0[dir]], db = B.way[W1[dir]] + 3.14159265358979; r.p.push_back(A.p);
        int axis, line, c;
        if (crossesMw(a, b, dir, axis, line, c)) {    // straight under the motorway, square to it
            double k = crossPos(axis, line, c); auto P = [&](double o) { return mwAcross(axis, line, k, o); }; auto way = [&](double o) { DP p = P(o - 0.05), q = P(o + 0.05); return atan2(q.z - p.z, q.x - p.x); };
            hermite(r.p, A.p, da, P(-1.6), way(-1.6)); int at = (int)r.p.size() - 1; for (int q = 1; q <= 16; q++) r.p.push_back(P(-1.6 + q * 0.2)); s0 = at + 3; s1 = at + 13; hermite(r.p, P(1.6), way(1.6), B.p, db);
        } else {
            hermite(r.p, A.p, da, B.p, db); DP mid = mixDP(A.p, B.p, 0.5); Bio bi2 = bioAt(mid.x, mid.z); double L = dist2d(A.p, B.p), nx = -(B.p.z - A.p.z) / L, nz = (B.p.x - A.p.x) / L;
            float amp = r.kind == RD_AVENUE ? 12.0f : 85 * bi2.mount + 45 * (1 - smooth(0.3f, 0.6f, bi2.farm)) * (1 - bi2.desert * 0.6f);   // country roads wander round the hills; section roads don't
            for (size_t k = 1; k + 1 < r.p.size(); k++) { double t = k / (double)(r.p.size() - 1), e = 4 * t * (1 - t), o = (vnoise(t * L / 270 + a * 7.31, b * 3.17 + dir * 0.7, g_seed + 45) - 0.5) * 2 * amp * e * e; r.p[k].x += nx * o; r.p[k].z += nz * o; }
        }
    }
    r.x0 = r.z0 = 1e18; r.x1 = r.z1 = -1e18; r.s.push_back(0); for (size_t k = 0; k < r.p.size(); k++) { if (k) r.s.push_back(r.s.back() + dist2d(r.p[k], r.p[k - 1])); r.x0 = tmin(r.x0, r.p[k].x); r.x1 = tmax(r.x1, r.p[k].x); r.z0 = tmin(r.z0, r.p[k].z); r.z1 = tmax(r.z1, r.p[k].z); }
    if (s0 >= 0) { r.slip[0] = r.s[s0]; r.slip[1] = r.s[s1]; }
    return m[key] = r;
}
static DP roadAtS(const MainRoad& r, double s, double* dx = 0, double* dz = 0) {
    size_t k = std::upper_bound(r.s.begin(), r.s.end(), s) - r.s.begin(); if (k < 1) k = 1; if (k > r.p.size() - 1) k = r.p.size() - 1; double l = r.s[k] - r.s[k - 1], t = l > 1e-9 ? (s - r.s[k - 1]) / l : 0;
    if (dx) { *dx = (r.p[k].x - r.p[k - 1].x) / tmax(l, 1e-9); *dz = (r.p[k].z - r.p[k - 1].z) / tmax(l, 1e-9); } return mixDP(r.p[k - 1], r.p[k], t);
}

// ------------------------------------------------------------------ motorways
// axis 0 runs along u on the line v = 72*line + 6, axis 1 along v. side +1 is the carriageway that travels toward +axis; it
// lies on the right of the centre line (we drive on the right). pos is the distance along, in grid units.
static const float MW_OFF = 7.3f, MW_CLEAR = 9.0f, MW_GRADE = 0.05f;   // centre line to carriageway; bridge height; steepest climb
static const int MW_EASE = 48;                       // how many units ahead a climb can start
static DP mwCentre(int axis, int line, double pos) { return mwAcross(axis, line, pos, 0); }
// does main road c pass under the motorway? and does any, at about whole position k?
static bool mwCrossed(int axis, int line, int c) { return (axis == 0 ? mainKind(c, line * 6, 1) : mainKind(line * 6, c, 0)) != 0; }
static bool mwCrossedAt(int axis, int line, int k) { int c = fdiv(k + SK / 2, SK); return mwCrossed(axis, line, c) && fabs(crossPos(axis, line, c) - k) < 1.5; }
static float mwY(int axis, int line, double pos);
static float mwNeed(int axis, int line, int k) {      // the lowest the deck may be at k
    auto& m = roadCache().need[axis]; u64 key = ckey(line, k); auto it = m.find(key); if (it != m.end()) return it->second;
    float g = 0; for (int q = -2; q <= 2; q++) { DP p = mwCentre(axis, line, k + q * 0.25); g = tmax(g, roadY(p.x, p.z)); }
    float r = g + (mwCrossedAt(axis, line, k) ? MW_CLEAR : 2.9f);
    if (axis == 1 && fmodi(k, MW_GAP) == MW_AT) r = tmax(r, mwY(0, fdiv(k, MW_GAP), mwLine(line)) + MW_CLEAR);   // north-south goes over east-west
    return roadCache().need[axis][key] = r;
}
static float mwUnit(int axis, int line, int k) {      // how many metres it is from k to k + 1: the grid bunches up in places
    auto& m = roadCache().unit[axis]; u64 key = ckey(line, k); auto it = m.find(key); if (it != m.end()) return it->second;
    return m[key] = (float)dist2d(mwCentre(axis, line, k), mwCentre(axis, line, k + 1));
}
static float mwKnot(int axis, int line, int k) {      // the needed heights, eased so the climb never gets steep
    auto& m = roadCache().knot[axis]; u64 key = ckey(line, k); auto it = m.find(key); if (it != m.end()) return it->second;
    float s = 0; for (int q = -1; q <= 1; q++) { int c = k + q; float e = mwNeed(axis, line, c), up = 0, dn = 0; for (int w = 1; w <= MW_EASE; w++) { if (w > 1) { up += mwUnit(axis, line, c + w - 1); dn += mwUnit(axis, line, c - w); } e = tmax(e, tmax(mwNeed(axis, line, c + w) - MW_GRADE * up, mwNeed(axis, line, c - w) - MW_GRADE * dn)); } s += e * (q ? 0.25f : 0.5f); }
    return roadCache().knot[axis][key] = s;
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
// an interchange, where a main road crosses in one of the two columns kept for them and the deck is low enough for the slip roads
static bool interchange(int axis, int line, int c) {
    int m = fmodi(c, 6); if (m != 2 && m != 4) return false; u64 key = ckey(line, c); { auto& ch = roadCache().inter[axis]; auto it = ch.find(key); if (it != ch.end()) return it->second != 0; }
    bool ok = mwCrossed(axis, line, c); double k = crossPos(axis, line, c);
    float room[2]; for (int d = 0; d < 2; d++) room[d] = (float)tmin(1.0, dist2d(mwCentre(axis, line, k), mwCentre(axis, line, k + (d ? 4.4 : -4.4))) / 352);   // shorter slip roads where the grid bunches up
    for (int s = -1; s <= 1 && ok; s += 2) { DP p = mwAcross(axis, line, k, s); for (int d = -1; d <= 1; d++) { float up = mwY(axis, line, k + d * 2.0) - roadY(p.x, p.z); if (up < 2 || up > 16.5f * (d ? room[d > 0] : tmin(room[0], room[1]))) ok = false; } }
    roadCache().inter[axis][key] = ok; return ok;
}
// the points along each carriageway where something joins or leaves, eight to every 72 units: four round the cloverleaf,
// then either side of the two interchange places
static const double CL_R = 42, CL_O = 9.3, CL_IN = CL_R + CL_O, CL_OUT = 264, IC_LEN = 4.4;   // loop radius, slip road offset, where loops and connectors meet the motorway
static double slotPos(int axis, int line, int g) {
    static const double P[4] = { MW_AT - CL_OUT / 80, MW_AT - CL_IN / 80, MW_AT + CL_IN / 80, MW_AT + CL_OUT / 80 }; int per = fdiv(g, 8), q = fmodi(g, 8); if (q < 4) return per * (double)MW_GAP + P[q];
    return crossPos(axis, line, per * 6 + (q < 6 ? 2 : 4)) + ((q & 1) ? IC_LEN : -IC_LEN);
}
// is this spot too close to a motorway, a slip road or a cloverleaf for a street or a building?
static bool mwKeepOut(double x, double z, double more = 0) {
    double u, v; worldToGrid(x, z, u, v);
    for (int axis = 0; axis < 2; axis++) { double pos = axis == 0 ? u : v, across = axis == 0 ? v : u; int line = (int)floor((across - MW_AT) / MW_GAP + 0.5); double d = fabs(across - mwLine(line)) * LAT; if (d < 58 + more) return true; if (d > 120 + more) continue;
        int c = (int)floor(pos / SK + 0.5); for (int q = c - 1; q <= c + 1; q++) if (interchange(axis, line, q) && fabs(pos - crossPos(axis, line, q)) < 5.0) return true; }
    double du = fabs(u - mwLine((int)floor((u - MW_AT) / MW_GAP + 0.5))), dv = fabs(v - mwLine((int)floor((v - MW_AT) / MW_GAP + 0.5))); return du < 4.4 && dv < 4.4 && du + dv < 5.2 + more / 80;
}

// ------------------------------------------------------------------ filling a superblock with streets
static bool inPoly(const std::vector<DP>& p, double x, double z) { bool in = false; for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) if ((p[i].z > z) != (p[j].z > z) && x < (p[j].x - p[i].x) * (z - p[i].z) / (p[j].z - p[i].z) + p[i].x) in = !in; return in; }
static double polyDist(const std::vector<DP>& p, double x, double z) { double best = 1e18; for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) { double dx = p[i].x - p[j].x, dz = p[i].z - p[j].z, l = dx * dx + dz * dz, t = l > 1e-9 ? ((x - p[j].x) * dx + (z - p[j].z) * dz) / l : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; double ex = p[j].x + dx * t - x, ez = p[j].z + dz * t - z; best = tmin(best, ex * ex + ez * ez); } return sqrt(best); }
// from a junction inside a superblock to a point on a main road running in direction (dx,dz): straight if it meets it at a
// fair angle, otherwise it bends at the end to come in square
static void stubPts(DP a, DP b, double dx, double dz, std::vector<DP>& out) {
    double nx = -dz, nz = dx, d = dist2d(a, b), c = ((a.x - b.x) * nx + (a.z - b.z) * nz) / tmax(d, 1e-6); if (c < 0) { nx = -nx; nz = -nz; c = -c; }
    double k = c > 0.8 ? 0 : tmin(d * 0.42, 27.0); DP m = mixDP(a, b, 0.5); if (k > 0) { m.x = b.x + nx * k; m.z = b.z + nz * k; } out.clear();
    for (int q = 0; q <= 8; q++) { double t = q / 8.0, u = 1 - t; DP p; p.x = a.x * u * u + 2 * m.x * u * t + b.x * t * t; p.z = a.z * u * u + 2 * m.z * u * t + b.z * t * t; out.push_back(p); }
}
struct Pattern { double along, across, bend, turn; int kind; bool lanes; };   // junction spacing along the streets and between them, how far they curve, their angle
static Pattern patternFor(Face& f) {
    Pattern p = { 150, 78, 0, 0, RD_STREET, false }; u32 h = hash2(f.a * 3 + f.half, f.b, g_seed + 240); float r = (h & 1023) / 1024.0f;
    // most neighbourhoods were platted square to one of the main roads beside them; downtown is square to something older
    const FSide& sd = f.side[(h >> 10) % f.side.size()]; int ai, aj, bi, bj; roadEnds(sd.a, sd.b, sd.dir, ai, aj, bi, bj); DP A = skNode(ai, aj).p, B = skNode(bi, bj).p; p.turn = atan2(B.z - A.z, B.x - A.x); if ((h >> 20) & 1) p.turn += PI * 0.5;
    switch (f.zone) {
    case Z_DOWNTOWN: p.along = 96; p.across = 92; p.turn = (hashf((int)floor(f.c.x / 3600), (int)floor(f.c.z / 3600), g_seed + 241) - 0.5) * 1.5; break;
    case Z_SHOPS: p.along = 124; p.across = 82; break;
    case Z_FLATS: p.along = 150 + r * 20; p.across = 78; break;
    case Z_WORKS: p.along = 230; p.across = 150; break;
    default: p.kind = RD_LANE; if (r < 0.22f) { p.along = 150; p.across = 76; } else { p.lanes = true; p.along = 104 + r * 24; p.across = 74; p.bend = 30 + r * 16; } break;
    }
    return p;
}
static void fillFace(Face& f) {
    const Pattern P = patternFor(f); const double c = cos(P.turn), s = sin(P.turn); const u32 S = hash2(f.a * 3 + f.half, f.b, g_seed + 242);
    auto at = [&](double m, double n) { double x = m * P.along, z = n * P.across; DP p; p.x = f.c.x + x * c - z * s; p.z = f.c.z + x * s + z * c;
        if (P.bend > 0) { double bx = (vnoise(p.x / 310, p.z / 310, g_seed + 243) - 0.5) * 2 * P.bend, bz = (vnoise(p.x / 310 + 9.7, p.z / 310, g_seed + 244) - 0.5) * 2 * P.bend; p.x += bx; p.z += bz; } return p; };
    auto fits = [&](DP p, double room) { return p.x > f.x0 && p.x < f.x1 && p.z > f.z0 && p.z < f.z1 && inPoly(f.poly, p.x, p.z) && polyDist(f.poly, p.x, p.z) > room && !(f.motor && mwKeepOut(p.x, p.z)); };
    double rad = 0; for (const DP& p : f.poly) rad = tmax(rad, dist2d(p, f.c)); int M = (int)(rad / P.along) + 2, N = (int)(rad / P.across) + 2; std::vector<int> id((2 * M + 1) * (2 * N + 1), -1); auto idx = [&](int m, int n) -> int& { return id[(n + N) * (2 * M + 1) + m + M]; };
    for (int n = -N; n <= N; n++) for (int m = -M; m <= M; m++) { DP p = at(m, n); if (!fits(p, 43)) continue; Bio b = bioAt(p.x, p.z); if (b.urban < SUB_T - 0.01f || baseH(p.x, p.z, b) < 2) continue;
        FNode q; q.p = p; q.p.y = roadY(p.x, p.z); q.round = false; q.on = true; q.R = 0; q.m = m; q.n = n; idx(m, n) = (int)f.n.size(); f.n.push_back(q); }
    int nn = (int)f.n.size(); if (!nn) return;
    auto add = [&](int a, int b, int hit, double hs, const std::vector<DP>& pts, bool main) { FEdge e; e.a = a; e.b = b; e.hit = hit; e.hs = hs; e.cut = -1; e.kind = main && !P.lanes && P.kind == RD_STREET && f.zone != Z_WORKS ? RD_AVENUE : P.kind; e.on = true; e.done = hit < 0; e.p = pts; e.len = (float)lineLen(pts); e.x0 = e.z0 = 1e18; e.x1 = e.z1 = -1e18;
        for (const DP& p : pts) { e.x0 = tmin(e.x0, p.x); e.x1 = tmax(e.x1, p.x); e.z0 = tmin(e.z0, p.z); e.z1 = tmax(e.z1, p.z); } f.e.push_back(e); };
    // the streets between neighbouring junctions
    std::vector<DP> pts; for (int q = 0; q < nn; q++) for (int d = 0; d < 2; d++) { int m = f.n[q].m, n = f.n[q].n, o = d == 0 ? (m < M ? idx(m + 1, n) : -1) : (n < N ? idx(m, n + 1) : -1); if (o < 0) continue;
        pts.clear(); for (int k = 0; k <= 8; k++) pts.push_back(d == 0 ? at(m + k / 8.0, n) : at(m, n + k / 8.0)); if (!fits(pts[2], 26) || !fits(pts[4], 26) || !fits(pts[6], 26)) continue; add(q, o, -1, 0, pts, d == 0 && n == 0); }
    int inner = (int)f.e.size(); std::vector<int> deg(nn, 0); for (const FEdge& e : f.e) { deg[e.a]++; deg[e.b]++; }
    // which of them are really built: a street grid with the odd double block, or a suburb with most cross streets left out
    std::vector<int> up(nn); for (int q = 0; q < nn; q++) up[q] = q; auto root = [&](int q) { while (up[q] != q) q = up[q] = up[up[q]]; return q; };
    for (int k = 0; k < inner; k++) { FEdge& e = f.e[k]; bool cross = f.n[e.a].m == f.n[e.b].m; float r = hashf(k, 1, S); if (P.lanes ? r < (cross ? g_city.dropCross : g_city.dropAlong) : (r < 0.07f && deg[e.a] > 3 && deg[e.b] > 3 && e.kind != RD_AVENUE)) { e.on = false; deg[e.a]--; deg[e.b]--; } else up[root(e.a)] = root(e.b); }
    { std::vector<std::pair<u32, int>> back; for (int k = 0; k < inner; k++) if (!f.e[k].on) back.push_back(std::make_pair(hash2(k, 2, S), k)); std::sort(back.begin(), back.end());   // put back what it takes to keep it in one piece
      for (auto& w : back) { FEdge& e = f.e[w.second]; int a = root(e.a), b = root(e.b); if (a == b) continue; up[a] = b; e.on = true; } }
    // where the streets run on out to the main roads round the edge
    struct Out { u32 r; int node, side; double s; DP p; bool main; }; std::vector<Out> outs;
    for (int q = 0; q < nn; q++) for (int d = 0; d < 4; d++) { int m = f.n[q].m, n = f.n[q].n, dm = d == 0 ? 1 : d == 1 ? -1 : 0, dn = d == 2 ? 1 : d == 3 ? -1 : 0; if (abs(m + dm) <= M && abs(n + dn) <= N && idx(m + dm, n + dn) >= 0) continue;
        DP a = f.n[q].p; double step = 12 / (dm ? P.along : P.across); int found = -1; double hs = 0; DP hp = a;
        for (int k = 1; k <= 14 && found < 0; k++) { DP b = at(m + dm * step * k, n + dn * step * k); if (f.motor && mwKeepOut(b.x, b.z)) break;
            for (size_t i = 0; i < f.poly.size() && found < 0; i++) { const DP &u = f.poly[i], &v = f.poly[(i + 1) % f.poly.size()]; double ax = b.x - a.x, az = b.z - a.z, bx = v.x - u.x, bz = v.z - u.z, den = ax * bz - az * bx; if (fabs(den) < 1e-9) continue;
                double t = ((u.x - a.x) * bz - (u.z - a.z) * bx) / den, w = ((u.x - a.x) * az - (u.z - a.z) * ax) / den; if (t < 0 || t > 1 || w < 0 || w > 1) continue;
                double la = sqrt(ax * ax + az * az), lb = sqrt(bx * bx + bz * bz); if (fabs(den) / (la * lb) < 0.62) { k = 99; break; }   /* too slanted to make a junction of */
                found = f.pe[i]; const FSide& sd = f.side[found]; double s0 = f.ps[i]; hs = sd.rev ? s0 - w * lb : s0 + w * lb; hp = mixDP(u, v, w); }
            a = b; }
        if (found < 0) continue; const MainRoad& r = mainRoad(f.side[found].a, f.side[found].b, f.side[found].dir); if (hs < 58 || hs > r.s.back() - 58) continue; if (r.slip[0] >= 0 && hs > r.slip[0] - 50 && hs < r.slip[1] + 50) continue; if (dist2d(hp, f.n[q].p) < 30) continue;
        Out o = { hash2(q, 5 + d, S), q, found, hs, hp, dm != 0 && n == 0 }; outs.push_back(o); }
    std::sort(outs.begin(), outs.end(), [](const Out& a, const Out& b) { return a.main != b.main ? a.main : a.r < b.r; }); std::vector<char> way(nn, 0); std::vector<Out> in;
    for (const Out& o : outs) { int rt = root(o.node); bool ok = true; for (const Out& i : in) if ((i.side == o.side && fabs(i.s - o.s) < 53) || (P.lanes && way[rt] && dist2d(i.p, o.p) < g_city.waysIn)) { ok = false; break; } if (!ok) continue;
        const FSide& sd = f.side[o.side]; double dx, dz; roadAtS(mainRoad(sd.a, sd.b, sd.dir), o.s, &dx, &dz); DP a = f.n[o.node].p; stubPts(a, o.p, dx, dz, pts);   // it mustn't brush past any other street on the way
        for (size_t q = 1; q < pts.size() && ok; q++) { const DP& p = pts[q]; if (q <= 5 && polyDist(f.poly, p.x, p.z) < 20) ok = false;
            for (const FEdge& e : f.e) { if (!ok) break; if (!e.on || p.x < e.x0 - 24 || p.x > e.x1 + 24 || p.z < e.z0 - 24 || p.z > e.z1 + 24) continue; if ((e.a == o.node || e.b == o.node) && dist2d(p, a) < 42) continue;
                for (size_t k = 1; k < e.p.size(); k++) { double ex = e.p[k].x - e.p[k - 1].x, ez = e.p[k].z - e.p[k - 1].z, l = ex * ex + ez * ez, t = l > 1e-9 ? ((p.x - e.p[k - 1].x) * ex + (p.z - e.p[k - 1].z) * ez) / l : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; double qx = e.p[k - 1].x + ex * t - p.x, qz = e.p[k - 1].z + ez * t - p.z; if (qx * qx + qz * qz < 24 * 24) { ok = false; break; } } } }
        if (!ok) continue;
        way[rt] = 1; in.push_back(o); add(o.node, -1, o.side, o.s, pts, o.main); }
    // anything cut off is never built, and a city street that leads nowhere isn't either. In the suburbs that's a cul-de-sac
    for (int q = 0; q < nn; q++) if (!way[root(q)]) f.n[q].on = false;
    for (FEdge& e : f.e) if (!f.n[e.a].on) e.on = false;
    auto degs = [&]() { std::fill(deg.begin(), deg.end(), 0); for (const FEdge& e : f.e) if (e.on) { deg[e.a]++; if (e.b >= 0) deg[e.b]++; } }; degs();
    for (bool again = true; again;) { again = false; for (FEdge& e : f.e) { if (!e.on) continue; for (int z = 0; z < 2; z++) { int q = z ? e.b : e.a; if (q < 0 || deg[q] != 1 || (P.kind == RD_LANE && e.kind == RD_LANE)) continue; e.on = false; f.n[q].on = false; deg[e.a]--; if (e.b >= 0) deg[e.b]--; again = true; break; } } }
    for (int q = 0; q < nn; q++) if (!deg[q]) f.n[q].on = false;
    for (int k = 0; k < (int)f.e.size(); k++) if (f.e[k].on) { f.n[f.e[k].a].e.push_back(k); if (f.e[k].b >= 0) f.n[f.e[k].b].e.push_back(k); }
    for (int q = 0; q < nn; q++) { FNode& n = f.n[q]; if (!n.on) continue; if (deg[q] == 1) { n.round = true; n.R = 9.5f; continue; }
        if (deg[q] < 3 || f.zone == Z_DOWNTOWN || hashf(q, 9, S) > g_city.roundP) continue; bool ok = true; for (int k : n.e) if (f.e[k].hit >= 0 || f.e[k].kind == RD_AVENUE) ok = false; for (int o = 0; o < nn && ok; o++) if (o != q && f.n[o].on && f.n[o].round && dist2d(f.n[o].p, n.p) < 190) ok = false; if (ok) { n.round = true; n.R = P.kind == RD_LANE ? 13.5f : 18.0f; } }
}
static Face& faceGet(int a, int b, int half) {        // (a,b): the superblock's first square
    auto& m = roadCache().face[half]; u64 key = ckey(a, b); { auto it = m.find(key); if (it != m.end()) return it->second; }
    Face f; f.a = a; f.b = b; f.half = half; f.r = cellRect(a, b); f.lotsDone = false; int w = f.r.w, h = f.r.h; auto side = [&](int i, int j, int d, bool rev) { FSide s = { i, j, d, rev }; f.side.push_back(s); };
    if (!half) { for (int i = 0; i < w; i++) side(a + i, b, 0, false); for (int j = 0; j < h; j++) side(a + w, b + j, 1, false); for (int i = w - 1; i >= 0; i--) side(a + i, b + h, 0, true); for (int j = h - 1; j >= 0; j--) side(a, b + j, 1, true); }
    else if (diagOf(a, b) == 2) { if (half == 1) { side(a, b, 0, false); side(a + 1, b, 1, false); side(a, b, 2, true); } else { side(a, b, 2, false); side(a, b + 1, 0, true); side(a, b, 1, true); } }
    else { if (half == 1) { side(a, b, 0, false); side(a, b, 3, true); side(a, b, 1, true); } else { side(a + 1, b, 1, false); side(a, b + 1, 0, true); side(a, b, 3, false); } }
    f.x0 = f.z0 = 1e18; f.x1 = f.z1 = -1e18; double A = 0, cx = 0, cz = 0;
    for (int q = 0; q < (int)f.side.size(); q++) { const MainRoad& r = mainRoad(f.side[q].a, f.side[q].b, f.side[q].dir); int n = (int)r.p.size(); for (int k = 0; k + 1 < n; k++) { int i = f.side[q].rev ? n - 1 - k : k; f.poly.push_back(r.p[i]); f.pe.push_back(q); f.ps.push_back(r.s[i]); } }
    DP o = f.poly[0]; for (size_t i = 0; i < f.poly.size(); i++) { const DP &p = f.poly[i], &q = f.poly[(i + 1) % f.poly.size()]; f.x0 = tmin(f.x0, p.x); f.x1 = tmax(f.x1, p.x); f.z0 = tmin(f.z0, p.z); f.z1 = tmax(f.z1, p.z); double k = (p.x - o.x) * (q.z - o.z) - (q.x - o.x) * (p.z - o.z); A += k; cx += (p.x + q.x - 2 * o.x) * k; cz += (p.z + q.z - 2 * o.z) * k; }
    f.c.x = o.x + cx / (3 * A); f.c.z = o.z + cz / (3 * A); f.motor = false; for (int i = 0; i < w; i++) if (mwSquare(a + i)) f.motor = true; for (int j = 0; j < h; j++) if (mwSquare(b + j)) f.motor = true;
    // what it's zoned for: whatever most of it is
    int count[Z_COUNT] = {}, urban = 0; for (int j = 0; j < 6; j++) for (int i = 0; i < 6; i++) { double x = f.x0 + (f.x1 - f.x0) * (i + 0.5) / 6, z = f.z0 + (f.z1 - f.z0) * (j + 0.5) / 6; if (!inPoly(f.poly, x, z)) continue; Bio bi = bioAt(x, z); if (bi.urban > SUB_T) { urban++; count[zoneAt(x, z, bi)]++; } }
    f.town = urban >= 2; f.zone = Z_SUBURB; int best = 0; for (int z = Z_SUBURB; z < Z_COUNT; z++) if (count[z] > best) { best = count[z]; f.zone = (Zone)z; }
    if (f.zone == Z_PARK && hashf(a * 3 + half, b, g_seed + 245) > 0.4f) { best = 0; f.zone = Z_SUBURB; for (int z = Z_SUBURB; z < Z_PARK; z++) if (count[z] > best) { best = count[z]; f.zone = (Zone)z; } }   // a whole square mile of park is a rare thing
    if (!f.town) f.zone = Z_WILD; else if (f.zone != Z_PARK) fillFace(f);
    return roadCache().face[half][key] = f;
}
// the superblock on one side of a square: 0 its near edge (low v), 1 its high-u edge, 2 high v, 3 low u
static Face& faceBeside(int a, int b, int side) { Rect r = cellRect(a, b); int d = r.w == 1 && r.h == 1 ? diagOf(a, b) : 0; return faceGet(r.a, r.b, !d ? 0 : d == 2 ? (side < 2 ? 1 : 2) : (side == 0 || side == 3 ? 1 : 2)); }
static Face* faceAt(double x, double z) {
    RoadCache& C = roadCache(); auto in = [&](Face& f) { return x >= f.x0 && x <= f.x1 && z >= f.z0 && z <= f.z1 && inPoly(f.poly, x, z); }; if (C.lastF && in(*C.lastF)) return C.lastF;
    double u, v; worldToGrid(x, z, u, v); int a = (int)floor(u / SK), b = (int)floor(v / SK);
    for (int r = 0; r < 2; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { if (tmax(abs(i), abs(j)) != r) continue; Face& f = faceBeside(a + i, b + j, 0); if (in(f)) return C.lastF = &f; if (f.half) { Face& g = faceGet(f.a, f.b, 2); if (in(g)) return C.lastF = &g; } }
    return 0;
}
static Zone townZone(double x, double z, const Bio& b) {
    if (b.urban <= SUB_T) return zoneAt(x, z, b); RoadCache& C = roadCache(); if (C.seed != g_seed) { C.clear(); C.seed = g_seed; } Face* f = faceAt(x, z); return f && f->town ? f->zone : Z_SUBURB;
}
// cut a main road into pieces at its junctions: the slip roads', and wherever a street comes in from the superblock on either side
static MainRoad& cutRoad(int a, int b, int dir) {
    MainRoad& r = mainRoad(a, b, dir); if (r.cut || !r.kind) return r; r.cut = true; struct Cut { double s; int n; }; std::vector<Cut> cuts; std::vector<double> all;
    Face* fs[2]; if (dir == 0) { fs[0] = &faceBeside(a, b - 1, 2); fs[1] = &faceBeside(a, b, 0); } else if (dir == 1) { fs[0] = &faceBeside(a - 1, b, 1); fs[1] = &faceBeside(a, b, 3); } else { fs[0] = &faceGet(a, b, 1); fs[1] = &faceGet(a, b, 2); }
    auto mine = [&](const Face& f, const FEdge& e) { if (!e.on || e.hit < 0) return false; const FSide& s = f.side[e.hit]; return s.a == a && s.b == b && s.dir == dir; };
    for (Face* f : fs) for (const FEdge& e : f->e) if (mine(*f, e)) all.push_back(e.hs);
    std::sort(all.begin(), all.end()); for (double s : all) { if (!cuts.empty() && cuts.back().n == 1 && s - cuts.back().s < 30) { cuts.back().s = (cuts.back().s + s) * 0.5; cuts.back().n = 2; } else { Cut c = { s, 1 }; cuts.push_back(c); } }   // streets from the two sides that nearly line up make one crossroads
    int axis, line, c; if (crossesMw(a, b, dir, axis, line, c) && interchange(axis, line, c)) for (int q = 0; q < 2; q++) { Cut k = { r.slip[q], 9 + q }; cuts.push_back(k); }
    std::sort(cuts.begin(), cuts.end(), [](const Cut& p, const Cut& q) { return p.s < q.s; }); r.cs.push_back(0); for (size_t k = 0; k < cuts.size(); k++) { r.cs.push_back(cuts[k].s); if (cuts[k].n >= 9) r.slipCut[cuts[k].n - 9] = (int)k; } r.cs.push_back(r.s.back()); r.join.resize(cuts.size());
    for (Face* f : fs) for (int k = 0; k < (int)f->e.size(); k++) { FEdge& e = f->e[k]; if (!mine(*f, e)) continue; int best = 0; double bd = 1e18; for (size_t q = 0; q < cuts.size(); q++) { double d = fabs(cuts[q].s - e.hs); if (d < bd) { bd = d; best = (int)q; } } e.cut = best; Join j = { f->a, f->b, f->half, k }; r.join[best].push_back(j); }
    for (size_t k = 0; k + 1 < r.cs.size(); k++) { std::vector<DP> p; p.push_back(roadAtS(r, r.cs[k])); for (size_t q = 0; q < r.p.size(); q++) if (r.s[q] > r.cs[k] + 3 && r.s[q] < r.cs[k + 1] - 3) p.push_back(r.p[q]); p.push_back(roadAtS(r, r.cs[k + 1]));
        while (p.size() < 6) { std::vector<DP> t; for (size_t q = 0; q + 1 < p.size(); q++) { t.push_back(p[q]); t.push_back(mixDP(p[q], p[q + 1], 0.5)); } t.push_back(p.back()); p = t; } r.sub.push_back(p); r.subLen.push_back((float)lineLen(p)); }
    return r;
}
static inline NodeId cutNode(int a, int b, int dir, int cut) { return NodeId(2, a, b, dir | cut << 2); }
// a superblock's street, bent if need be to meet the main road squarely at the junction it ended up with
static FEdge& fillLine(Face& f, int k) {
    FEdge& e = f.e[k]; if (e.done) return e; e.done = true; const FSide& s = f.side[e.hit]; MainRoad& r = cutRoad(s.a, s.b, s.dir); double dx, dz; DP a = f.n[e.a].p, b = roadAtS(r, r.cs[e.cut + 1], &dx, &dz); stubPts(a, b, dx, dz, e.p); e.x0 = e.z0 = 1e18; e.x1 = e.z1 = -1e18;
    for (const DP& p : e.p) { e.x0 = tmin(e.x0, p.x); e.x1 = tmax(e.x1, p.x); e.z0 = tmin(e.z0, p.z); e.z1 = tmax(e.z1, p.z); }
    e.len = (float)lineLen(e.p); return e;
}

// ------------------------------------------------------------------ graph view of the roads (routes, races, traffic)
struct MwRef { int axis, line, side; };
static inline MwRef mwRef(int i) { MwRef r = { (i >> 1) & 1, i >> 2, (i & 1) ? 1 : -1 }; return r; }
static inline NodeId mwNode(int axis, int line, int side, int slot) { return NodeId(0, line * 4 + axis * 2 + (side > 0), slot); }
struct GEdge { NodeId to; int kind; float hw; int ei, ej, edir; bool hwy, rev; double len; };
//   hwy: a one-way motorway piece, and edir is one of these. Otherwise it's a piece of a main road (edir = dir << 1 | piece << 3)
//   or a superblock's street (edir = 1 | half << 1 | index << 3)
enum { MW_MAIN, MW_OFFRAMP, MW_ONRAMP, MW_LOOP, MW_RIGHT };
struct SurfRoad { const std::vector<DP>* p; float len; NodeId a, b; int kind; };   // a surface road: its line, and the junctions at its ends
static SurfRoad surfOf(int i, int j, int edir) {
    SurfRoad s; if (edir & 1) { int half = (edir >> 1) & 3, k = edir >> 3; Face& f = faceGet(i, j, half); FEdge& e = fillLine(f, k); s.p = &e.p; s.len = e.len; s.kind = e.kind; s.a = NodeId(3, i, j, half | e.a << 2); if (e.hit >= 0) { const FSide& d = f.side[e.hit]; s.b = cutNode(d.a, d.b, d.dir, e.cut); } else s.b = NodeId(3, i, j, half | e.b << 2); return s; }
    int dir = (edir >> 1) & 3, k = edir >> 3; MainRoad& r = cutRoad(i, j, dir); int ai, aj, bi, bj; roadEnds(i, j, dir, ai, aj, bi, bj); s.p = &r.sub[k]; s.len = r.subLen[k]; s.kind = r.kind; s.a = k == 0 ? NodeId(1, ai, aj) : cutNode(i, j, dir, k - 1); s.b = k + 1 == (int)r.sub.size() ? NodeId(1, bi, bj) : cutNode(i, j, dir, k); return s;
}
static DP nodePos(NodeId n) {
    if (n.t == 1) { DP p = skNode(n.i, n.j).p; if (p.y == NOY) p.y = skNode(n.i, n.j).p.y = roadY(p.x, p.z); return p; }
    if (n.t == 2) { MainRoad& r = cutRoad(n.i, n.j, n.k & 3); DP p = roadAtS(r, r.cs[(n.k >> 2) + 1]); p.y = roadY(p.x, p.z); return p; }
    if (n.t == 3) return faceGet(n.i, n.j, n.k & 3).n[n.k >> 2].p;
    MwRef r = mwRef(n.i); return mwBeside(r.axis, r.line, r.side, slotPos(r.axis, r.line, n.j), MW_OFF);
}
static void edgesOf(NodeId n, std::vector<GEdge>& out);
static const Corner& cornerOf(NodeId n) {             // what's at a surface junction
    u64 key = nkey(n); { auto& m = roadCache().corner; auto it = m.find(key); if (it != m.end()) return it->second; } Corner c; c.p = nodePos(n); c.deg = 0; c.wide = 0; c.round = false; c.R = 0;
    std::vector<GEdge> ed; edgesOf(n, ed); for (const GEdge& e : ed) if (!e.hwy) { c.deg++; c.wide = tmax(c.wide, e.hw); } Bio b = bioAt(c.p.x, c.p.z); c.town = b.urban > CITY_T ? 2 : b.urban > SUB_T ? 1 : 0;
    if (n.t == 3) { const FNode& q = faceGet(n.i, n.j, n.k & 3).n[n.k >> 2]; c.round = q.round; c.R = q.R; if (!c.town) c.town = 1; } return roadCache().corner[key] = c;
}
static inline bool isRound(NodeId n, float& R) { if (n.t != 3) return false; const FNode& q = faceGet(n.i, n.j, n.k & 3).n[n.k >> 2]; R = q.R; return q.round; }
// the main road corner where an interchange's slip roads come down, on side d (-1 or 1) of the motorway
static NodeId slipNode(int axis, int line, int c, int d) { int a = axis == 0 ? c : line * 6, b = axis == 0 ? line * 6 : c, dir = axis == 0 ? 1 : 0; return cutNode(a, b, dir, cutRoad(a, b, dir).slipCut[d > 0 ? 1 : 0]); }

static inline double bez(double a, double b, double c, double d, double t) { double s = 1 - t; return s * s * s * a + 3 * s * s * t * b + 3 * s * t * t * c + t * t * t * d; }
// 0 to 1 between e0 and e1 at an even climb, eased in and out at the ends
static float evenly(float e0, float e1, float t) { const float k = 0.17f; float u = clampf((t - e0) / (e1 - e0), 0, 1), q = 2 * k * (1 - k); return u < k ? u * u / q : u > 1 - k ? 1 - (1 - u) * (1 - u) / q : (u - k * 0.5f) / (1 - k); }
// a motorway piece's centre line in the direction of travel, with heights. (i,j) is its carriageway node
static void mwPts(int i, int j, int what, std::vector<DP>& out) {
    out.clear(); MwRef r = mwRef(i); double p0 = slotPos(r.axis, r.line, j); int s = r.side, q = fmodi(j, 8), per = fdiv(j, 8);
    if (what == MW_MAIN) { double p1 = slotPos(r.axis, r.line, j + s); int n = tmax(2, (int)ceil(fabs(p1 - p0) * 8)); for (int k = 0; k <= n; k++) out.push_back(mwBeside(r.axis, r.line, s, p0 + (p1 - p0) * k / n, MW_OFF)); return; }
    if (what == MW_OFFRAMP || what == MW_ONRAMP) {    // a diamond's slip road: hugs the carriageway, peels off, and comes down to the corner
        double I = crossPos(r.axis, r.line, per * 6 + (q < 6 ? 2 : 4)), L = mwLine(r.line), d = s * (what == MW_OFFRAMP ? -1.0 : 1.0); const int n = 30;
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
static void edgesOf(NodeId n, std::vector<GEdge>& out) {
    out.clear();
    auto addM = [&](NodeId at, int what, NodeId to) { GEdge e; e.to = to; e.kind = what == MW_MAIN ? RD_MOTORWAY : RD_SLIP; e.hw = roadHW(e.kind); e.ei = at.i; e.ej = at.j; e.edir = what; e.hwy = true; e.rev = false; std::vector<DP> p; mwPts(at.i, at.j, what, p); e.len = lineLen(p); out.push_back(e); };
    if (n.t == 0) {
        MwRef r = mwRef(n.i); int s = r.side, q = fmodi(n.j, 8), per = fdiv(n.j, 8); NodeId on = n; on.j += s; addM(n, MW_MAIN, on);
        if (q < 4) { int tq = s > 0 ? q : 3 - q;      // round the cloverleaf: first the right turn, then past the bridge the loop that makes a left
            if (tq == 0) { int s2 = r.axis == 0 ? s : -s; addM(n, MW_RIGHT, mwNode(1 - r.axis, per, s2, r.line * 8 + (s2 > 0 ? 3 : 0))); }
            if (tq == 2) { int s2 = r.axis == 0 ? -s : s; addM(n, MW_LOOP, mwNode(1 - r.axis, per, s2, r.line * 8 + (s2 > 0 ? 1 : 2))); }
        } else if ((q & 1) == (s > 0 ? 0 : 1)) { int c = per * 6 + (q < 6 ? 2 : 4); if (interchange(r.axis, r.line, c)) addM(n, MW_OFFRAMP, slipNode(r.axis, r.line, c, r.axis == 0 ? s : -s)); }
        return;
    }
    auto addS = [&](int i, int j, int edir, bool rev) { SurfRoad s = surfOf(i, j, edir); GEdge e; e.to = rev ? s.a : s.b; e.kind = s.kind; e.hw = roadHW(s.kind); e.ei = i; e.ej = j; e.edir = edir; e.hwy = false; e.rev = rev; e.len = s.len; out.push_back(e); };
    if (n.t == 1) { for (int q = 0; q < 8; q++) { int a = n.i + WAYS[q][0], b = n.j + WAYS[q][1], dir = WAYS[q][2]; if (!mainKind(a, b, dir)) continue; bool rev = WAYS[q][3] != 0; addS(a, b, dir << 1 | (rev ? (int)cutRoad(a, b, dir).sub.size() - 1 : 0) << 3, rev); } return; }
    if (n.t == 3) { int half = n.k & 3, q = n.k >> 2; const std::vector<int> es = faceGet(n.i, n.j, half).n[q].e; for (int k : es) addS(n.i, n.j, 1 | half << 1 | k << 3, faceGet(n.i, n.j, half).e[k].a != q); return; }
    int dir = n.k & 3, cut = n.k >> 2; MainRoad& r = cutRoad(n.i, n.j, dir); addS(n.i, n.j, dir << 1 | cut << 3, true); addS(n.i, n.j, dir << 1 | (cut + 1) << 3, false);
    for (const Join& j : r.join[cut]) addS(j.a, j.b, 1 | j.half << 1 | j.e << 3, true);
    for (int q = 0; q < 2; q++) if (r.slipCut[q] == cut) {   // the slip road up from this corner
        int axis, line, c; crossesMw(n.i, n.j, dir, axis, line, c); int d = q ? 1 : -1, s = axis == 0 ? d : -d; NodeId to = mwNode(axis, line, s, fdiv(c, 6) * 8 + (fmodi(c, 6) == 2 ? 4 : 6) + (s > 0 ? 1 : 0)); addM(to, MW_ONRAMP, to); }
}
// cut the end of a street (pts.back()) at a roundabout's ring; for driving, carry on round the ring the way the traffic goes
static void ringEnd(std::vector<DP>& pts, DP c, double R, int arcSign) {
    while (pts.size() > 2) { if (dist2d(pts[pts.size() - 2], c) < R) pts.pop_back(); else break; }
    DP o = pts[pts.size() - 2], in = pts.back(); double d0 = dist2d(o, c), d1 = dist2d(in, c);
    double t = d0 - d1 > 1e-6 ? (d0 - R) / (d0 - d1) : 1; DP e = { o.x + (in.x - o.x) * t, o.z + (in.z - o.z) * t }; pts.back() = e;
    if (!arcSign) return; double a0 = atan2(e.z - c.z, e.x - c.x);
    for (int k = 1; k <= 6; k++) { double a = a0 + arcSign * k * (1.5 / 6); DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; pts.push_back(p); }
}
// a street's points in the direction of travel (from node s to node e), with the roundabouts at either end worked in
static void roundEnds(std::vector<DP>& pts, NodeId s, NodeId e, bool drive) {
    float R; if (isRound(e, R)) ringEnd(pts, nodePos(e), R, drive ? 1 : 0);
    if (isRound(s, R)) { std::reverse(pts.begin(), pts.end()); ringEnd(pts, nodePos(s), R, drive ? -1 : 0); std::reverse(pts.begin(), pts.end()); }
}
// the points of an edge, from its start node to its end node as seen by the caller
static void edgePts(const GEdge& e, std::vector<DP>& out, bool drive = true) {
    if (e.hwy) { mwPts(e.ei, e.ej, e.edir, out); return; }
    SurfRoad s = surfOf(e.ei, e.ej, e.edir); out = *s.p; if (e.rev) std::reverse(out.begin(), out.end()); roundEnds(out, e.rev ? s.b : s.a, e.rev ? s.a : s.b, drive);
}
// a whole route's centre line: the edges in order, and at each roundabout the ring itself (the way traffic drives it) from
// where one street enters to where the next leaves. closed: the last edge comes back to the first.
static void routePts(const std::vector<GEdge>& es, std::vector<DP>& raw, bool closed, std::vector<int>* who = 0) {
    raw.clear(); if (who) who->clear(); std::vector<DP> pts; size_t n = es.size(); int curE = 0; float R = 0;
    auto put = [&](DP p) { raw.push_back(p); if (who) who->push_back(curE); };
    auto arcTo = [&](const NodeId& nd, DP to) {
        DP c = nodePos(nd), fr = raw.back();
        double a0 = atan2(fr.z - c.z, fr.x - c.x), a1 = atan2(to.z - c.z, to.x - c.x); while (a1 < a0 + 0.05) a1 += 2 * PI;
        int k = (int)((a1 - a0) / 0.25) + 1; for (int q = 1; q < k; q++) { double a = a0 + (a1 - a0) * q / k; DP p = { c.x + cos(a) * R, c.z + sin(a) * R }; put(p); }
    };
    for (size_t k = 0; k < n; k++) {
        curE = (int)k; edgePts(es[k], pts, false); if (pts.empty()) continue;
        if (!raw.empty() && k > 0 && isRound(es[k - 1].to, R)) arcTo(es[k - 1].to, pts[0]);
        for (size_t i = raw.empty() ? 0 : 1; i < pts.size(); i++) put(pts[i]);
    }
    if (closed && n && !raw.empty()) { curE = (int)n - 1; if (isRound(es[n - 1].to, R)) arcTo(es[n - 1].to, raw[0]); put(raw[0]); }
}

// ------------------------------------------------------------------ finding things near a place
// the range of grid cells that can reach into a box
static void gridRange(double x0, double z0, double x1, double z1, int& i0, int& j0, int& i1, int& j1) {
    double u0 = 1e18, v0 = 1e18, u1 = -1e18, v1 = -1e18; for (int b = 0; b <= 4; b++) for (int a = 0; a <= 4; a++) { double u, v; worldToGrid(x0 + (x1 - x0) * a / 4, z0 + (z1 - z0) * b / 4, u, v); u0 = tmin(u0, u); u1 = tmax(u1, u); v0 = tmin(v0, v); v1 = tmax(v1, v); }
    i0 = (int)floor(u0) - 2; i1 = (int)floor(u1) + 2; j0 = (int)floor(v0) - 2; j1 = (int)floor(v1) + 2;
}
// the superblocks and main roads that reach into a box
static void piecesIn(double x0, double z0, double x1, double z1, std::vector<Face*>* faces, std::vector<FSide>* roads) {
    int i0, j0, i1, j1; gridRange(x0, z0, x1, z1, i0, j0, i1, j1); int a0 = fdiv(i0, SK) - 1, a1 = fdiv(i1, SK) + 1, b0 = fdiv(j0, SK) - 1, b1 = fdiv(j1, SK) + 1; std::unordered_set<u64> seen;
    for (int b = b0; b <= b1; b++) for (int a = a0; a <= a1; a++) {
        if (roads) for (int dir = 0; dir < 4; dir++) { if (!mainKind(a, b, dir)) continue; const MainRoad& r = mainRoad(a, b, dir); if (r.x1 < x0 || r.x0 > x1 || r.z1 < z0 || r.z0 > z1) continue; FSide s = { a, b, dir, false }; roads->push_back(s); }
        if (faces) { Rect r = cellRect(a, b); if (!seen.insert(ckey(r.a, r.b)).second) continue; bool d = r.w == 1 && r.h == 1 && diagOf(a, b); for (int h = d ? 1 : 0; h <= (d ? 2 : 0); h++) { Face& f = faceGet(r.a, r.b, h); if (f.x1 >= x0 && f.x0 <= x1 && f.z1 >= z0 && f.z0 <= z1) faces->push_back(&f); } }
    }
}
// every surface junction in a box
static void nodesIn(double x0, double z0, double x1, double z1, std::vector<NodeId>& out) {
    out.clear(); std::vector<Face*> fs; std::vector<FSide> rs; piecesIn(x0, z0, x1, z1, &fs, &rs); auto in = [&](DP p) { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; }; std::unordered_set<u64> seen;
    for (const FSide& s : rs) { MainRoad& r = cutRoad(s.a, s.b, s.dir); for (size_t k = 0; k + 2 < r.cs.size(); k++) if (in(roadAtS(r, r.cs[k + 1]))) out.push_back(cutNode(s.a, s.b, s.dir, (int)k)); int e[4]; roadEnds(s.a, s.b, s.dir, e[0], e[1], e[2], e[3]); for (int q = 0; q < 4; q += 2) if (in(skNode(e[q], e[q + 1]).p) && seen.insert(ckey(e[q], e[q + 1])).second) out.push_back(NodeId(1, e[q], e[q + 1])); }
    for (Face* f : fs) for (int k = 0; k < (int)f->n.size(); k++) if (f->n[k].on && in(f->n[k].p)) out.push_back(NodeId(3, f->a, f->b, f->half | k << 2));
}
// The nearest junction to a point. With a height, a car up on a motorway gets the next point along its own carriageway
// instead of a street corner underneath it.
static bool nearestNode(double x, double z, NodeId& best, float y = NOY) {
    if (y != NOY) { double u, v; worldToGrid(x, z, u, v); for (int axis = 0; axis < 2; axis++) {
        double pos = axis == 0 ? u : v, across = axis == 0 ? v : u; int line = (int)floor((across - MW_AT) / MW_GAP + 0.5); double d = (across - mwLine(line)) * LAT; if (fabs(d) > 24) continue;
        if (fabsf(mwY(axis, line, pos) - y) > 3.5f) continue; int s = (d > 0) == (axis == 0) ? 1 : -1; int g = (int)floor(pos / MW_GAP) * 8 - 2;
        if (s > 0) { while (slotPos(axis, line, g) <= pos) g++; } else { g += 12; while (slotPos(axis, line, g) >= pos) g--; }
        best = mwNode(axis, line, s, g); return true;
    } }
    static const double REACH[6] = { 90, 260, 700, 1600, 3500, 7000 }; std::vector<NodeId> ns;
    for (double r : REACH) { nodesIn(x - r, z - r, x + r, z + r, ns); double bd = r * r; bool ok = false; for (const NodeId& n : ns) { DP p = nodePos(n); double d = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z); if (d < bd) { bd = d; best = n; ok = true; } } if (ok) return true; }
    return false;
}
// from a car on a motorway to the point ahead that nearestNode gave it: the bit of carriageway between them
static void mwTo(double x, double z, NodeId n, std::vector<DP>& out) {
    MwRef r = mwRef(n.i); double u, v; worldToGrid(x, z, u, v); double p0 = r.axis == 0 ? u : v, p1 = slotPos(r.axis, r.line, n.j); int k = (int)(fabs(p1 - p0) * 10); out.clear();
    for (int q = 0; q < k; q++) out.push_back(mwBeside(r.axis, r.line, r.side, p0 + (p1 - p0) * q / k, MW_OFF));
}
// a motorway within `reach` metres of a point: the last junction on it before that point, on the given side
static bool motorwayNear(double x, double z, double reach, int side, NodeId& n) {
    double u, v; worldToGrid(x, z, u, v); double bd = reach / LAT; bool ok = false;
    for (int axis = 0; axis < 2; axis++) { double pos = axis == 0 ? u : v, across = axis == 0 ? v : u; int line = (int)floor((across - MW_AT) / MW_GAP + 0.5); double d = fabs(across - mwLine(line)); if (d > bd) continue; bd = d; ok = true;
        int g = (int)floor(pos / MW_GAP) * 8 - 2; if (side > 0) { while (slotPos(axis, line, g + 1) <= pos) g++; } else { g += 12; while (slotPos(axis, line, g - 1) >= pos) g--; } n = mwNode(axis, line, side, g); }
    return ok;
}

// ------------------------------------------------------------------ every road in an area, for the mesher
// ghost: the first and last points only steer the ends, so neighbouring pieces meet exactly. skip0, skip1: metres at each end with no paint
struct RoadLine { std::vector<DP> p; float hw; int kind; bool ghost; float skip0 = 0, skip1 = 0; bool ring = false; };
static void addLine(std::vector<RoadLine>& out, const std::vector<DP>& pts, int kind, float past0, float past1, bool ghost = false) {   // past0, past1: how far to run on beyond each end
    RoadLine r; r.hw = roadHW(kind); r.kind = kind; r.ghost = ghost; size_t n = pts.size(); if (n < 2) return;
    auto past = [&](DP a, DP b, float w) { double l = dist2d(a, b); if (l > 0.01) { DP e = { a.x - (b.x - a.x) / l * w, a.z - (b.z - a.z) / l * w }; r.p.push_back(e); } };
    if (past0 > 0) past(pts[0], pts[1], past0);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) { DP a = pts[i - 1], b = pts[i]; int c = (int)(dist2d(a, b) / 10.0);   // keep pieces short so the road can follow the ground
            for (int k = 1; k <= c; k++) { double t = k / (double)(c + 1); DP m = mixDP(a, b, t); if (a.y != NOY && b.y != NOY) m.y = lerpf(a.y, b.y, (float)t); r.p.push_back(m); } }
        r.p.push_back(pts[i]);
    }
    if (past1 > 0) past(pts[n - 1], pts[n - 2], past1);
    fillY(r.p); out.push_back(r);
}
static void gatherRoads(double x0, double z0, double x1, double z1, std::vector<RoadLine>& out) {
    std::vector<DP> pts; const double PAD = 14; std::vector<Face*> fs; std::vector<FSide> rs; piecesIn(x0 - PAD, z0 - PAD, x1 + PAD, z1 + PAD, &fs, &rs);
    auto inBox = [&](const std::vector<DP>& p, double m) { double a0 = 1e18, a1 = -1e18, b0 = 1e18, b1 = -1e18; for (const DP& q : p) { a0 = tmin(a0, q.x); a1 = tmax(a1, q.x); b0 = tmin(b0, q.z); b1 = tmax(b1, q.z); } return a1 + m >= x0 && a0 - m <= x1 && b1 + m >= z0 && b0 - m <= z1; };
    auto surf = [&](int i, int j, int edir) {
        SurfRoad s = surfOf(i, j, edir); if (!inBox(*s.p, PAD)) return; pts = *s.p; roundEnds(pts, s.a, s.b, false);
        // on a bend the tarmac runs on far enough to fill the outside corner; at a junction the other roads mostly cover it
        auto pastAt = [&](NodeId n) { const Corner& c = cornerOf(n); return c.round ? 0.0f : c.deg <= 2 ? roadHW(s.kind) : (edir & 1) && n.t == 2 ? 0.0f : roadHW(s.kind) * 0.35f; }; addLine(out, pts, s.kind, pastAt(s.a), pastAt(s.b));
        // the paint stops short of a junction, but runs straight on where the road simply continues, and past the end of a side street
        auto skipAt = [&](NodeId n) { const Corner& c = cornerOf(n); if (c.round) return roadHW(s.kind) + 9; if (c.deg <= 2) return roadHW(s.kind); if (n.t == 2 && s.kind == RD_AVENUE) return roadHW(s.kind) + 9.0f; return roadHW(s.kind) + c.wide + 3; };
        out.back().skip0 = skipAt(s.a); out.back().skip1 = skipAt(s.b); };
    for (const FSide& r : rs) { int n = (int)cutRoad(r.a, r.b, r.dir).sub.size(); for (int k = 0; k < n; k++) surf(r.a, r.b, r.dir << 1 | k << 3); }
    for (Face* f : fs) {
        for (int k = 0; k < (int)f->e.size(); k++) { if (!f->e[k].on) continue; const FEdge& e = fillLine(*f, k); if (e.x1 + PAD < x0 || e.x0 - PAD > x1 || e.z1 + PAD < z0 || e.z0 - PAD > z1) continue; surf(f->a, f->b, 1 | f->half << 1 | k << 3); }
        for (const FNode& q : f->n) if (q.on && q.round) {   // a roundabout's ring, or the turning circle at the end of a cul-de-sac
            pts.clear(); for (int k = 0; k <= 28; k++) { double a = k * 6.2831853 / 28; DP p = { q.p.x + cos(a) * q.R, q.p.z + sin(a) * q.R }; pts.push_back(p); }
            if (inBox(pts, PAD)) { addLine(out, pts, q.R > 15 ? RD_STREET : RD_LANE, 0, 0); out.back().ring = true; if (q.R < 11) out.back().skip0 = 1e9f; } }
    }
    int i0, j0, i1, j1; gridRange(x0, z0, x1, z1, i0, j0, i1, j1);
    for (int axis = 0; axis < 2; axis++) {            // the motorways last, so they draw on top on the map
        int a0 = axis == 0 ? i0 : j0, a1 = axis == 0 ? i1 : j1, c0 = axis == 0 ? j0 : i0, c1 = axis == 0 ? j1 : i1;
        for (int line = fdiv(c0 - MW_AT - 4, MW_GAP); line <= fdiv(c1 - MW_AT + 4, MW_GAP); line++) {
            if (mwLine(line) < c0 - 4 || mwLine(line) > c1 + 4) continue;
            for (int k = a0; k <= a1; k++) for (int s = -1; s <= 1; s += 2) { pts.clear(); for (int q = -1; q <= 9; q++) pts.push_back(mwBeside(axis, line, s, k + (s > 0 ? q : 8 - q) / 8.0, MW_OFF)); if (inBox(pts, 14)) addLine(out, pts, RD_MOTORWAY, 0, 0, true); }
            for (int g = fdiv(a0 - 5, MW_GAP) * 8; slotPos(axis, line, g) <= a1 + 5; g++) for (int s = -1; s <= 1; s += 2) {
                if (slotPos(axis, line, g) < a0 - 5) continue; int q = fmodi(g, 8), what = -1, node = mwNode(axis, line, s, g).i;
                if (q < 4) { int tq = s > 0 ? q : 3 - q; if (tq == 0) what = MW_RIGHT; if (tq == 2) what = MW_LOOP; }
                else if (interchange(axis, line, fdiv(g, 8) * 6 + (q < 6 ? 2 : 4))) what = (q & 1) == (s > 0 ? 0 : 1) ? MW_OFFRAMP : MW_ONRAMP;
                if (what < 0) continue; mwPts(node, g, what, pts); if (inBox(pts, 14)) addLine(out, pts, RD_SLIP, 0, 0);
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
// the junctions a square's point of interest could belong to, best first: busy ones on through roads, then any
static void poiNodes(int ci, int cj, std::vector<NodeId>& out) {
    std::vector<NodeId> ns; nodesIn(ci * CELL, cj * CELL, (ci + 1) * CELL, (cj + 1) * CELL, ns); std::vector<std::pair<u32, int>> q; out.clear();
    for (int k = 0; k < (int)ns.size(); k++) { const Corner& c = cornerOf(ns[k]); if (c.round || c.deg < 2 || mwKeepOut(c.p.x, c.p.z)) continue; bool good = c.deg > 2 && (ns[k].t < 3 || faceGet(ns[k].i, ns[k].j, ns[k].k & 3).zone != Z_SUBURB); q.push_back(std::make_pair((hash2((int)(nkey(ns[k]) >> 32), (int)nkey(ns[k]), g_seed + 30) >> 2) | (good ? 0 : c.deg > 2 ? 1u << 30 : 2u << 30), k)); }
    std::sort(q.begin(), q.end()); for (auto& w : q) out.push_back(ns[w.second]);
}
static bool poiNode(int ci, int cj, int skip, NodeId& n) { std::vector<NodeId> ns; poiNodes(ci, cj, ns); if (skip >= (int)ns.size()) return false; n = ns[skip]; return true; }
static Poi poiCalc(int ci, int cj) {
    Poi p; p.type = POI_NONE; p.ci = ci; p.cj = cj; p.x = p.z = 0; p.y = 0; p.raceKind = RK_CHECKPOINT; std::vector<NodeId> ns; poiNodes(ci, cj, ns); if (ns.empty()) return p; NodeId n = ns[0];
    u32 r = hash2(ci, cj, g_seed + 50); float f = (r >> 8) * (1.0f / 16777216.0f); DP h = nodePos(n); Bio b = bioAt(h.x, h.z); bool town = b.urban > SUB_T; p.x = h.x; p.z = h.z;
    double u, v; worldToGrid((ci + 0.5) * CELL, (cj + 0.5) * CELL, u, v); int onMw = -1; for (int a = 0; a < 2; a++) { double ac = a == 0 ? v : u; if (fabs(ac - mwLine((int)floor((ac - MW_AT) / MW_GAP + 0.5))) < 3.5) onMw = onMw < 0 ? a : 2; }
    if (ci == 0 && cj == 0) p.type = POI_GARAGE;
    else if (f < (town ? 0.3f : 0.12f)) p.type = POI_GARAGE;
    else if (f < 0.68f) { p.type = POI_RACE; u32 k = r % 10; p.raceKind = town ? (k < 4 ? RK_CIRCUIT : k < 7 ? RK_CHECKPOINT : RK_BLITZ) : (k < 5 ? RK_CHECKPOINT : k < 9 ? RK_BLITZ : RK_CIRCUIT); }
    else if (b.mount > 0.4f && f < 0.85f) p.type = POI_VISTA;
    else if (onMw == 0 || onMw == 1 || (!town && f < 0.8f)) p.type = POI_TRAP;
    if (p.type == POI_GARAGE || p.type == POI_VISTA) {   // off the junction, on a spot that's clear of every road
        bool ok = false;
        for (int skip = 0; skip < (p.type == POI_GARAGE && !ci && !cj ? 40 : 4) && skip < (int)ns.size() && !ok; skip++) {
            n = ns[skip]; h = nodePos(n); std::vector<RoadLine> rs; gatherRoads(h.x - 90, h.z - 90, h.x + 90, h.z + 90, rs);
            for (int k = 0; k < 48 && !ok; k++) { double a = (k % 16) * 0.3926991, d = 24 + (k / 16) * 9, x = h.x + cos(a) * d, z = h.z + sin(a) * d, gap = roadGap(rs, x, z); if (gap < 1 || gap > 14) continue;
                if (p.type == POI_VISTA) { if (gap < 5) continue; }
                else { bool clear = true; for (int c = 0; c < 9 && clear; c++) if (roadGap(rs, x + 12 + (c % 3 - 1) * 9.5, z + 14 + (c / 3 - 1) * 7.5) < 1.5) clear = false; if (!clear) continue; }
                ok = true; p.x = x; p.z = z; }
        }
        if (!ok) { p.type = POI_NONE; return p; }
    }
    p.y = roadY(p.x, p.z);
    if (p.type == POI_TRAP) {
        if (onMw == 0 || onMw == 1) { double ac = onMw == 0 ? v : u; DP m = mwBeside(onMw, (int)floor((ac - MW_AT) / MW_GAP + 0.5), (r & 1) ? 1 : -1, onMw == 0 ? u : v, MW_OFF); p.x = m.x; p.z = m.z; p.y = m.y; }
        else { std::vector<GEdge> ed; edgesOf(n, ed); std::vector<DP> pts; edgePts(ed[r % ed.size()], pts); DP m = pts[pts.size() / 2]; p.x = m.x; p.z = m.z; p.y = m.y != NOY ? m.y : roadY(m.x, m.z); }
    }
    return p;
}
static bool poiAt(int ci, int cj, Poi& p) { u64 k = ckey(ci, cj); auto& m = roadCache().poi; auto it = m.find(k); if (it == m.end()) { Poi q = poiCalc(ci, cj); it = m.insert(std::make_pair(k, q)).first; } p = it->second; return p.type != POI_NONE; }
static inline u64 poiKey(int ci, int cj) { return ckey(ci, cj); }
