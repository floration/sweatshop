// gen_fortworth.h - Fort Worth, Texas: one fixed map instead of a land that is thrown together. The two forks of the Trinity meet under the
// bluff, the courthouse stands on it, Main Street runs from there to the Water Gardens, two freeways cross in the southeast, and further
// out lie the Stockyards, the Cultural District and TCU, closer together than they really are. The landmarks come from growcowtown.h,
// everything in between out of the rest of the catalog.
// x is east, z is south, in meters. The streets make a net of 64 m: column k runs along x = 64k + 8, row m along z = 64m + 8, and a cell
// has its streets on its west and north side and its block from 16 to 64. Main Street is column 4, West 7th row 5.
#pragma once
#include "roads.h"

namespace fw {
enum { K_CARS, K_PARKED, K_TREES, K_THINGS, K_TRAINS, K_TALL, K_N };
static const ParamDef KNOBS[K_N] = {
    { "traffic", 0, 3, .05f, "streets" }, { "parked cars", 0, 2, .05f, 0 }, { "trees", 0, 2, .05f, 0 }, { "lamps, signals", 0, 1, .05f, 0 }, { "trains", 0, 1, .05f, 0 }, { "how high it is built", .4f, 2, .05f, "between the landmarks" },
};
static const char* const PLACES[] = { "downtown", "the Stockyards", "the Cultural District", "where the forks meet", "TCU" };
static const int AT[5][2] = { { 0, 0 }, { 0, -2 }, { -2, 0 }, { -1, -1 }, { -2, 2 } }; // the tile each of them starts from
static void preset(int, float* v) {
    const float q[K_N] = { 1, 1, 1, 1, 1, 1 };
    memcpy(v, q, sizeof q);
}

// ---- the map
static const float HIGH = 20, CELL_ = 64;
static const float SOUTH = 0, NORTH = PI, EAST = -PI / 2, WEST = PI / 2; // which way a front looks
struct Mark {
    const char* name;
    float x, z, yaw, rx, rz; // rx, rz: half of the ground it keeps free
    float k = 1, up = 0;
};
static const Mark MARKS[] = {
    // downtown
    { "Tarrant County Courthouse", 264, -24, SOUTH, 47, 22 }, { "City Center tower one", 296, 104, SOUTH, 23, 23 }, { "City Center tower two", 360, 168, SOUTH, 23, 23 },
    { "Sundance Square Plaza", 232, 168, SOUTH, 23, 23 }, { "Bass Performance Hall", 360, 232, WEST, 23, 27, .92f }, { "The Tower", 104, 232, SOUTH, 23, 23 }, { "Frost Tower", 104, 296, SOUTH, 23, 23 },
    { "777 Main", 296, 360, WEST, 23, 23 }, { "Burnett Plaza", -88, 424, EAST, 23, 25 }, { "Flatiron Building", 168, 488, NORTH, 14, 20 }, { "Omni hotel", 168, 584, EAST, 23, 34 },
    { "Fort Worth Convention Center", 264, 512, NORTH, 56, 47 }, { "", 264, 600, 0, 56, 40 }, { "Water Gardens", 264, 680, SOUTH, 56, 24.5f }, { "Texas and Pacific station", 168, 738, NORTH, 53, 15 },
    // the Stockyards
    { "Cowtown Coliseum", 340, -863, SOUTH, 26, 30.5f }, { "Livestock Exchange", 400, -848, SOUTH, 31, 15.5f }, { "cattle pens", 470, -852, WEST, 13, 26 }, { "cattle pens", 440, -776, SOUTH, 25, 13 },
    { "Exchange Avenue storefronts", 306, -806, NORTH, 20, 10 }, { "Exchange Avenue storefronts", 347, -806, NORTH, 20, 10 }, { "western storefronts", 389, -806, NORTH, 13, 10 }, { "western storefronts", 294, -842, SOUTH, 13, 10 },
    { "western storefronts", 245, -790, EAST, 10, 13 }, { "Exchange Avenue storefronts", 245, -858, EAST, 10, 20 }, { "western storefronts", 283, -762, WEST, 10, 13 },
    // the west side
    { "Montgomery Plaza", -1000, 288, SOUTH, 60, 18 }, { "Kimbell Art Museum", -848, 424, WEST, 34, 51 }, { "Modern Art Museum", -704, 424, WEST, 36, 50 }, { "Will Rogers Memorial Center", -902, 592, NORTH, 80, 46 }, { "Dickies Arena", -1088, 580, NORTH, 66, 62 },
    { "Amon G. Carter Stadium", -900, 1176, SOUTH, 98, 72 },
    // along the river and the railroad
    { "coal power plant", 130, -470, SOUTH, 30, 30, .30f }, { "factory water tower", 210, -500, SOUTH, 8, 8 }, { "grain silos", 420, -560, WEST, 20, 14 },
};
static const int NMARK = sizeof MARKS / sizeof MARKS[0];
struct Way { // a freeway or a railroad, a point every 8 m. y: how far over the dry land
    bool rail;
    float half;
    const char* sign;
    std::vector<vec3> p;
};
struct Hit {
    float d = 999, up = 0;
    int way = -1;
};
static float hash01(int a, int b, u32 s) { return (hash2(a, b, s) >> 8) / 16777216.0f; }
struct Map {
    static const int N = 128;
    std::vector<vec3> river; // two for every piece
    std::vector<Way> ways;
    std::vector<std::vector<int>> wet, by; // pieces near each square of 64 m, from -4096 on
    float padY[NMARK];
    static int sq(float v) { return tmax(0, tmin(N - 1, (int)floorf((v + 4096) / 64))); }
    static float toSeg(float x, float z, vec3 a, vec3 b, float& t) {
        const float dx = b.x - a.x, dz = b.z - a.z;
        t = clampf(((x - a.x) * dx + (z - a.z) * dz) / tmax(1e-6f, dx * dx + dz * dz), 0, 1);
        const float ex = x - a.x - dx * t, ez = z - a.z - dz * t;
        return sqrtf(ex * ex + ez * ez);
    }
    void into(std::vector<std::vector<int>>& g, vec3 a, vec3 b, float r, int id) {
        for (int j = sq(tmin(a.z, b.z) - r); j <= sq(tmax(a.z, b.z) + r); j++)
            for (int i = sq(tmin(a.x, b.x) - r); i <= sq(tmax(a.x, b.x) + r); i++) g[j * N + i].push_back(id);
    }
    void road(bool rail, float half, const char* sign, const std::vector<vec3>& dots) {
        const std::vector<vec3> c = grow::curve(dots, 24);
        Way w = { rail, half, sign, {} };
        float left = 0;
        for (size_t i = 0; i + 1 < c.size(); i++) {
            const float L = len(V(c[i + 1].x - c[i].x, 0, c[i + 1].z - c[i].z));
            for (; left < L; left += 8) w.p.push_back(mix(c[i], c[i + 1], left / L));
            left -= L;
        }
        for (size_t i = 0; i + 1 < w.p.size(); i++) into(by, w.p[i], w.p[i + 1], 130, (int)ways.size() << 16 | (int)i);
        ways.push_back(w);
    }
    Map() : wet(N * N), by(N * N) {
        const std::vector<vec3> forks[3] = {
            { V(-2300, 0, 2700), V(-1700, 0, 1900), V(-1370, 0, 1500), V(-1240, 0, 1200), V(-1060, 0, 1000), V(-820, 0, 900), V(-680, 0, 820), V(-628, 0, 690), V(-600, 0, 540), V(-520, 0, 390), V(-420, 0, 230), V(-340, 0, 60), V(-310, 0, -80), V(-270, 0, -190), V(-180, 0, -268) },
            { V(-4000, 0, -1500), V(-2600, 0, -1150), V(-1850, 0, -900), V(-1400, 0, -640), V(-1050, 0, -600), V(-820, 0, -410), V(-580, 0, -440), V(-390, 0, -350), V(-180, 0, -268) },
            { V(-180, 0, -268), V(20, 0, -290), V(240, 0, -268), V(420, 0, -330), V(640, 0, -420), V(900, 0, -350), V(1200, 0, -430), V(1700, 0, -390), V(2700, 0, -520), V(4000, 0, -400) },
        };
        for (const auto& f : forks) {
            const std::vector<vec3> c = grow::curve(f, 12);
            for (size_t i = 0; i + 1 < c.size(); i++) {
                into(wet, c[i], c[i + 1], 190, (int)river.size());
                river.push_back(c[i]), river.push_back(c[i + 1]);
            }
        }
        const float F = 8.2f;
        road(false, 13, "DOWNTOWN", { V(760, F, -4000), V(700, F, -2600), V(664, F, -1200), V(630, F, -400), V(634, F, 300), V(640, F + 4, 560), V(642, F + 7.5f, 800), V(646, F + 4, 1050), V(660, F, 1500), V(640, F, 2600), V(600, F, 4000) });
        road(false, 13, "DALLAS", { V(-4000, F, 700), V(-2600, F, 760), V(-1500, F, 806), V(-900, F, 796), V(-500, F, 806), V(-200, F, 814), V(300, F, 814), V(640, F, 808), V(1200, F, 790), V(2600, F, 700), V(4000, F, 720) });
        road(false, 5, "", { V(610, F + 1, 160), V(612, F + 2, 480), V(590, F + 3, 640), V(520, F + 2, 752), V(400, F + .5f, 789), V(260, F, 793) }); // from one down to the other
        road(false, 5, "", { V(260, F, 836), V(420, F + .5f, 842), V(540, F + 2, 880), V(606, F + 3, 990), V(622, F + 2, 1160), V(638, F + 1, 1400) });
        road(true, 5, "", { V(430, 0, -4000), V(470, 0, -2600), V(515, 0, -1300), V(512, 0, -820), V(530, 0, -300), V(541, 0, 300), V(545, 0, 770), V(556, 0, 1400), V(600, 0, 2600), V(620, 0, 4000) });
        road(true, 5, "", { V(-4000, 0, 640), V(-2600, 0, 700), V(-1400, 0, 754), V(-600, 0, 757), V(-200, 0, 768), V(168, 0, 773), V(545, 0, 770), V(1200, 0, 740), V(2600, 0, 640), V(4000, 0, 650) });
        for (int i = 0; i < NMARK; i++) padY[i] = dry0(MARKS[i].x, MARKS[i].z);
    }
    float riverAt(float x, float z) const {
        float best = 999, t;
        for (int i : wet[sq(z) * N + sq(x)]) best = tmin(best, toSeg(x, z, river[i], river[i + 1], t));
        return best;
    }
    Hit wayAt(float x, float z, int want = -1) const { // the nearest one. want: 0 only freeways, 1 only rails
        Hit h;
        for (int id : by[sq(z) * N + sq(x)]) {
            const Way& w = ways[id >> 16];
            if (want >= 0 && w.rail != (want == 1)) continue;
            float t;
            const vec3 a = w.p[id & 65535], b = w.p[(id & 65535) + 1];
            const float d = toSeg(x, z, a, b, t) - w.half;
            if (d < h.d) h.d = d, h.up = lerpf(a.y, b.y, t), h.way = id >> 16;
        }
        return h;
    }
    static float dry0(float x, float z) { // the bluff, and the low land north and west of it
        const float d = tmax(lerpf(-215, -900, smooth(560, 900, z)) - x, -115 - z), low = lerpf(13, 9, smooth(60, -260, z)), k = smooth(0, 70, d);
        const float ox = tmax(tmax(-210 - x, x - 520), 0.0f), oz = tmax(tmax(-110 - z, z - 720), 0.0f), wild = smooth(0, 240, sqrtf(ox * ox + oz * oz));
        const float n = grow::noise(V(x / 190 + 300, 0, z / 190 + 300), 5) * .7f + grow::noise(V(x / 83 + 300, 0, z / 83 + 300), 6) * .3f - .5f;
        return lerpf(HIGH, low, k) + n * wild * lerpf(8, 4, k);
    }
    float dry(float x, float z) const {
        float h = dry0(x, z);
        for (int i = 0; i < NMARK; i++) { // the ground is level where something big stands
            const float a = fabsf(x - MARKS[i].x) - MARKS[i].rx, b = fabsf(z - MARKS[i].z) - MARKS[i].rz;
            if (a < 44 && b < 44) h = lerpf(h, padY[i], 1 - smooth(3, 44, sqrtf(tmax(a, 0.0f) * tmax(a, 0.0f) + tmax(b, 0.0f) * tmax(b, 0.0f))));
        }
        return h;
    }
    static bool taken(float x, float z, float r) {
        for (const Mark& q : MARKS)
            if (fabsf(x - q.x) < q.rx + r && fabsf(z - q.z) < q.rz + r) return true;
        return false;
    }
};
static const Map& map() {
    static const Map m;
    return m;
}

enum Zone { Z_DOWN, Z_PARK, Z_STOCK, Z_ARTS, Z_TCU, Z_MID, Z_WORKS, Z_HOMES };
enum { S_NONE, S_LOCAL, S_TOWN, S_MAIN }; // what kind of street
static const float TAR_HALF[4] = { 0, 4, 5.5f, 6.5f };
static int zoneOf(int k, int m) {
    const float x = 64 * k + 40.0f, z = 64 * m + 40.0f;
    if (k >= -3 && k <= 7 && m >= -1 && m <= 10) return Z_DOWN;
    const float r = map().riverAt(x, z);
    if (r < 112) return Z_PARK;
    if (x > -740 && x < -380 && z > 100 && z < 700) return z > 300 || x > -560 ? Z_PARK : Z_ARTS;
    if (x > 90 && x < 520 && z < -64 && z > -300) return Z_PARK;
    if (x > 130 && x < 490 && z > -960 && z < -690) return Z_STOCK;
    if (x > -1230 && x < -600 && z > 180 && z < 760) return Z_ARTS;
    if (x > -1060 && x < -560 && z > 830 && z < 1070) return Z_PARK;
    if (x > -1010 && x < -500 && z > 1070 && z < 1400) return Z_TCU;
    if (x > -120 && x < 510 && z > 830 && z < 1200) return Z_MID;
    if (x > -80 && x < 480 && z > -690 && z < -300) return hash01(k, m, 71) < .5f ? Z_WORKS : Z_MID;
    const Hit w = map().wayAt(x, z, 1);
    if (w.d < 95 && hash01(k, m, 72) < .8f) return Z_WORKS;
    return Z_HOMES;
}
static int streetOf(bool along, int k, int m) { // along: the one that runs south from the corner of this cell. Otherwise the one that runs east
    static const int DOWN_[] = { 4, -3, -12, -20, 14, 24, -30 }, OVER[] = { 5, 11, 19, -19, -9, -1, 30, -30 };
    const float x0 = 64 * k + 8.0f, z0 = 64 * m + 8.0f;
    int c = S_NONE;
    if (along) {
        for (int i : DOWN_) if (i == k) c = S_MAIN;
        if (k == 14 && m > -8 && m < -3) c = S_NONE;
    } else {
        for (int i : OVER) if (i == m) c = S_MAIN;
        if ((m == -1 && k < -3) || (m == 5 && k > 7) || (m == -9 && k < -3)) c = S_NONE;
    }
    const bool town = k >= -3 && k <= 7 && m >= -1 && m <= 10;
    if (c != S_MAIN) {
        const int z = zoneOf(k, m), y = along ? zoneOf(k - 1, m) : zoneOf(k, m - 1);
        if (town && !(k == 7 && !along)) c = S_TOWN;
        else if (m == 11 && !along) c = S_MAIN;
        else if (m == -13 && !along && k >= 4 && k <= 6) c = S_TOWN; // Exchange Avenue
        else if (z == Z_PARK || (town && !along) || (z == Z_ARTS && (m & 1 ? !along : along && (k & 1)))) c = S_NONE;
        else c = !along && (m & 1) && z != Z_STOCK && z != Z_MID && hash01(k >> 2, m, 73) < .8f ? S_NONE : S_LOCAL;
        if (y == Z_PARK && z == Z_PARK) c = S_NONE;
    }
    if (c == S_NONE) return c;
    for (int i = 0; i <= 6; i++) {
        const float x = along ? x0 : x0 + 8 + 48 * i / 6.0f, z = along ? z0 + 8 + 48 * i / 6.0f : z0;
        if (Map::taken(x, z, 7.5f)) return S_NONE;
        if (c == S_MAIN) continue;
        if (map().riverAt(x, z) < 88 || map().wayAt(x, z, 0).d < 12 || map().wayAt(x, z, 1).d < 9) return S_NONE;
    }
    return c;
}
struct Span { // where a street leaves the ground: straight from one height to the other
    bool along;
    int line;
    float a, b;
};
static const Span SPANS[] = { { true, 4, -66, -440 }, { true, -3, -66, -440 }, { false, 5, -204, -610 } };

struct Town {
    const Recipe& q;
    const Map& M;
    bool endless;
    float ox, oz, C;
    int k0, m0; // the first cell of the tile
    TileData& o;
    static const int R = 14;
    struct Cell { char zone, v, h, lot; } c[R * R]; // three cells more on every side
    std::vector<Part>& parts;

    const Cell& at(int k, int m) const { return c[tmax(0, tmin(R - 1, m - m0 + 3)) * R + tmax(0, tmin(R - 1, k - k0 + 3))]; }
    float rnd(int a, int b, int s) const { return hash01(a, b, q.seed * 131 + s); }
    Town(const Recipe& q_, bool e, int tx, int tz, TileData& o_) : q(q_), M(map()), endless(e), ox(tx * TILE), oz(tz * TILE), C(0), k0(tx * 8), m0(tz * 8), o(o_), parts(o_.parts) {
        C = floorf(M.dry(ox + 256, oz + 256) * 2) * .5f;
        for (int j = 0; j < R; j++)
            for (int i = 0; i < R; i++) {
                const int k = k0 - 3 + i, m = m0 - 3 + j;
                Cell& a = c[j * R + i];
                a.zone = (char)zoneOf(k, m), a.v = (char)streetOf(true, k, m), a.h = (char)streetOf(false, k, m);
                const bool free_ = !Map::taken(64 * k + 40.0f, 64 * m + 40.0f, 22);
                a.lot = free_ && ((a.zone == Z_DOWN && rnd(k, m, 1) < (k > 5 || m > 7 || k < -1 ? .30f : .06f)) || (a.zone == Z_MID && rnd(k, m, 1) < .25f) || (a.zone == Z_STOCK && rnd(k, m, 1) < .4f) || (a.zone == Z_ARTS && rnd(k, m, 1) < .12f));
            }
    }

    // ---- heights
    float edge(float x, float z) const { return endless ? 1 : smooth(0, 40, tmin(tmin(x - ox, ox + TILE - x), tmin(z - oz, oz + TILE - z))); }
    float dry(float x, float z) const {
        const float e = edge(x, z);
        return e <= 0 ? C : lerpf(C, M.dry(x, z), e);
    }
    float deck(float x, float z) const { // the height of a street
        for (const Span& s : SPANS) {
            const float l = s.line * 64 + 8.0f, t = s.along ? z : x;
            if (fabsf((s.along ? x : z) - l) > 8.28f || t > s.a || t < s.b) continue;
            const float a = s.along ? dry(l, s.a) : dry(s.a, l), b = s.along ? dry(l, s.b) : dry(s.b, l), k = (t - s.a) / (s.b - s.a), e = edge(x, z);
            return lerpf(dry(x, z), lerpf(a, b, k), e);
        }
        return dry(x, z);
    }
    float bed(float x, float z) const { // without the streets
        float h = dry(x, z);
        const float r = M.riverAt(x, z);
        if (r < 96) {
            const float in = r < 17 ? -3.0f : r < 27 ? lerpf(-3, 1.6f, (r - 17) / 10) : 1.6f + (r - 27) * .06f, dike = 1.3f * expf(-(r - 80) * (r - 80) / 60);
            h = lerpf(in, h + dike, smooth(46, 78, r));
            h = lerpf(C, h, edge(x, z));
        }
        if (fabsf(x - 264) < 54.5f && fabsf(z - 680) < 23) h = HIGH - 9.8f; // the Water Gardens go down here
        return h;
    }
    float ground(float x, float z) const {
        float h = bed(x, z);
        const int k = (int)floorf(x / 64), m = (int)floorf(z / 64);
        const float lx = x - 64 * k, lz = z - 64 * m;
        const Cell& a = at(k, m);
        auto cut = [&](float d, int s) { // a trough for the asphalt to lie in, banks where the land is higher
            const float w = TAR_HALF[s], y = deck(x, z);
            if (d < w - .1f) h = tmin(h, y - .45f);
            else if (d < 26 && h > y) h = tmin(h, y + tmax(0.0f, d - 8) * .45f);
        };
        const bool corner = lz < 16, side = lx < 16;
        const int v = corner ? tmax(a.v, at(k, m - 1).v) : a.v, w = side ? tmax(a.h, at(k - 1, m).h) : a.h;
        if (v) cut(fabsf(lx - 8), v);
        if (w) cut(fabsf(lz - 8), w);
        if (lx > 46 && at(k + 1, m).v) cut(72 - lx, at(k + 1, m).v);
        if (lz > 46 && at(k, m + 1).h) cut(72 - lz, at(k, m + 1).h);
        const Hit r = M.wayAt(x, z, 1);
        if (r.d < 20 && h > dry(x, z) - .3f) h = tmin(h, dry(x, z) + (r.d < 0 ? -.25f : r.d * .4f));
        return h;
    }

    // ---- putting things down
    bool mine(float x, float z) const { return x >= ox && z >= oz && x < ox + TILE && z < oz + TILE; }
    void put(const std::string& what, int variant, vec3 p, float yaw, float k = 1, float pitch = 0, vec3 tint = V(1, 1, 1)) {
        const AssetP a = assetFor(what, 0, variant);
        if (a) stamp(*a, turnXf(V(p.x - ox, p.y, p.z - oz), yaw, pitch, 0), k, tint, (float)(variant % 97), o);
    }
    void cube(vec3 mid, vec3 size, int mat, vec3 tint, float seed, vec3 foot, float ar) {
        Part p;
        memset((void*)&p, 0, sizeof p);
        p.mesh = (u16)(hangtown::g_mesh0 + hangtown::M_CUBE), p.mat = (u8)mat;
        p.p = V(mid.x - ox, mid.y, mid.z - oz), p.s = size, p.tint = tint, p.bound = len(size) * .5f, p.seed = seed;
        p.ax = foot.x - ox, p.az = foot.z - oz, p.ar = ar;
        parts.push_back(p);
    }
    void loose(const std::shared_ptr<int>& h, vec3 at_, float cx, float cz, float ar) {
        if (!h) return;
        o.hold.push_back(h);
        Part p;
        memset((void*)&p, 0, sizeof p);
        p.mesh = (u16)*h, p.mat = MAT_MODEL, p.p = V(at_.x - ox, at_.y, at_.z - oz), p.s = p.tint = V(1, 1, 1), p.bound = lib().m[*h].reach, p.seed = 1;
        p.ax = clampf(cx - ox, 0, TILE - .01f), p.az = clampf(cz - oz, 0, TILE - .01f), p.ar = ar;
        parts.push_back(p);
    }
    void tree(float x, float z, float k, int n) { // live oaks, pecans, a crape myrtle now and then
        const float w = rnd(n, (int)x, 11);
        if (rnd((int)z, n, 12) > q.v[K_TREES] * .75f + (q.v[K_TREES] > 1 ? .2f : 0)) return;
        if (M.wayAt(x, z).d < 5 || M.riverAt(x, z) < 31 || Map::taken(x, z, 1)) return;
        const vec3 p = V(x, ground(x, z) - .08f, z);
        const float yaw = w * 40;
        if (w < .42f) put("mesh:tree_green", 0, p, yaw, k * 1.15f, 0, V(.82f, .92f, .78f));
        else if (w < .86f) put("grown:oak", n % 3, p, yaw, k * .62f);
        else put(w < .93f ? "grown:poplar" : "grown:cherry in bloom", n % 2, p, yaw, w < .93f ? k * .6f : k * .55f);
        o.nTree++;
    }
    void car(vec3 p, float yaw, float pitch, int n, bool parked) {
        static const struct { const char* name; float upTo; } CARS[] = { { "sedan", .26f }, { "pickup", .50f }, { "small car", .62f }, { "station wagon", .72f }, { "off-roader", .80f }, { "van", .88f }, { "taxi", .905f }, { "police car", .93f }, { "delivery truck", .965f }, { "city bus", 1.01f } };
        const float w = rnd(n, (int)(p.x + p.z), 21) * (parked ? .88f : 1);
        for (const auto& a : CARS)
            if (w < a.upTo) {
                put(std::string("grown:") + a.name, (int)(rnd(n, (int)p.z, 22) * 5.99f), p, yaw, 1, pitch);
                break;
            }
        o.nRide++;
    }

    // ---- streets
    struct Strip { // draws one cell's streets, counted from its corner
        const Town& t;
        plants::Mold& m;
        int k, w;
        float y0;
        bool fine;
        float Y(float x, float z) const { return t.deck(64 * k + x, 64 * w + z) - y0; }
        float G(float x, float z) const { return t.ground(64 * k + x, 64 * w + z) - y0; }
        vec3 P(bool along, float u, float s, float h) const { // u across, s along
            const float x = along ? 8 + u : 16 + s, z = along ? 16 + s : 8 + u;
            return V(x, Y(x, z) + h, z);
        }
        void flat(bool along, float u0, float u1, float s0, float s1, float h, vec3 col) { m.quad(P(along, u0, s0, h), P(along, u1, s0, h), P(along, u1, s1, h), P(along, u0, s1, h), col, V(0, 1, 0)); }
        void step(bool along, float u, float s0, float s1, float h0, float h1, vec3 col, float out) { m.quad(P(along, u, s0, h0), P(along, u, s1, h0), P(along, u, s1, h1), P(along, u, s0, h1), col, along ? V(out, 0, 0) : V(0, 0, out)); }
        void sides(bool along, float b0, float b1, float d0, float d1, vec3 kerb) { // of a bridge: a wall over an arch, and what is seen from below
            for (int g = -1; g <= 1; g += 2) {
                const vec3 A = P(along, g * 8.2f, b0, 1.05f), B = P(along, g * 8.2f, b1, 1.05f), out = along ? V((float)g, 0, 0) : V(0, 0, (float)g);
                m.quad(A, B, B - V(0, 1.05f + d1, 0), A - V(0, 1.05f + d0, 0), kerb * 1.04f, out);
                m.quad(A, B, B - out * .4f, A - out * .4f, kerb * 1.12f, V(0, 1, 0)), m.quad(A - out * .4f, B - out * .4f, B - out * .4f - V(0, .9f, 0), A - out * .4f - V(0, .9f, 0), kerb, -out);
            }
            m.quad(P(along, -8.2f, b0, -d0), P(along, 8.2f, b0, -d0), P(along, 8.2f, b1, -d1), P(along, -8.2f, b1, -d1), kerb * .55f, V(0, -1, 0));
        }
        void run(bool along, int s, bool brick_, bool on = false) { // on: it comes straight from the cell before
            const float a = TAR_HALF[s];
            const vec3 tar = brick_ ? V(.44f, .27f, .21f) : s == S_LOCAL ? V(.33f, .33f, .33f) : V(.235f, .24f, .255f), kerb = V(.70f, .68f, .63f), yellow = V(.88f, .66f, .16f), white = V(.86f, .86f, .83f);
            bool level = true, air = false;
            for (int i = 0; i <= 8; i++) {
                const vec3 p = P(along, 0, i * 6.0f, 0);
                level = level && fabsf(p.y - P(along, 0, 0, 0).y) < .004f, air = air || p.y - G(p.x, p.z) > 1.1f;
            }
            const int n = level && !air ? (fine ? 4 : 1) : fine ? 8 : 4;
            const float L = 48.0f / n;
            for (int i = 0; i < n; i++) {
                const float s0 = L * i, s1 = s0 + L;
                flat(along, -a, a, s0, s1, .02f, tar * (.97f + .06f * hash01(i, w * 3 + k, 5) * fine));
                if (s == S_LOCAL) {
                    for (int g = -1; g <= 1; g += 2) {
                        flat(along, g * a, g * (a + .35f), s0, s1, .07f, kerb);
                        flat(along, g * 5.3f, g * 6.6f, s0, s1, .10f, kerb * .97f);
                    }
                } else {
                    for (int g = -1; g <= 1; g += 2) {
                        step(along, g * a, s0, s1, 0, .17f, kerb * .85f, (float)-g);
                        flat(along, g * a, g * 8.0f, s0, s1, .17f, kerb * (.95f + .05f * (i & 1)));
                        step(along, g * 8.0f, s0, s1, -.4f, .17f, kerb * .7f, (float)g);
                    }
                    if (!brick_) {
                        flat(along, -.22f, -.08f, s0, s1, .045f, yellow), flat(along, .08f, .22f, s0, s1, .045f, yellow);
                        const int d = tmax(1, (int)(L / 6 + .5f));
                        const float lane = s == S_MAIN ? 3.3f : 3.1f;
                        if (fine) for (int j = 0; j < d; j++) for (int g = -1; g <= 1; g += 2) flat(along, g * lane - .07f, g * lane + .07f, s0 + L * j / d, s0 + L * j / d + 3, .045f, white);
                    }
                }
                if (!air) continue;
                // a bridge: arches of concrete under it, a wall on either side
                auto drop = [&](float t_) {
                    const float f = t_ / 24 - floorf(t_ / 24), e = 2 * f - 1;
                    return 1.0f + 4.2f * e * e * e * e;
                };
                const int bits = fine ? 3 : 1;
                for (int j = 0; j < bits; j++) {
                    const float b0 = s0 + L * j / bits, b1 = s0 + L * (j + 1) / bits;
                    sides(along, b0, b1, drop(b0 + .01f), drop(b1 - .01f), kerb);
                }
            }
            for (int i = 0, k_ = fine ? 6 : 2; i < k_ && air && on; i++) { // over the corner of the cell
                auto low = [&](int j) { const float e = 2.0f * j / k_ - 1; return 1.0f + 4.2f * e * e * e * e; };
                sides(along, -16 + 16.0f * i / k_, -16 + 16.0f * (i + 1) / k_, low(i), low(i + 1), kerb);
            }
            for (int i = 0; i < 2 && air; i++) { // piers
                const vec3 p = P(along, 0, i * 24.0f, -4.6f);
                const float g = G(p.x, p.z) - 1.5f;
                if (p.y - g < .5f) continue;
                m.box(V(p.x - (along ? 7.6f : 1.1f), g, p.z - (along ? 1.1f : 7.6f)), V(p.x + (along ? 7.6f : 1.1f), p.y, p.z + (along ? 1.1f : 7.6f)), kerb * .92f);
            }
        }
        void corner(int n, int s, int we, int e, bool brick_) { // the arms that meet here
            if (!(n | s | we | e)) return;
            const int big = tmax(tmax(n, s), tmax(we, e));
            const float av = TAR_HALF[tmax(n, s)], ah = TAR_HALF[tmax(we, e)], cv = tmax(av, 0.0f), ch = tmax(ah, 0.0f);
            const vec3 tar = brick_ ? V(.44f, .27f, .21f) : big == S_LOCAL ? V(.33f, .33f, .33f) : V(.235f, .24f, .255f), kerb = V(.70f, .68f, .63f), white = V(.86f, .86f, .83f);
            std::vector<float> xs = { 0, 16 }, zs = { 0, 16 };
            for (int q_ : { n, s }) if (q_) xs.push_back(8 - TAR_HALF[q_]), xs.push_back(8 + TAR_HALF[q_]);
            for (int q_ : { we, e }) if (q_) zs.push_back(8 - TAR_HALF[q_]), zs.push_back(8 + TAR_HALF[q_]);
            if (!cv) xs.push_back(8);
            if (!ch) zs.push_back(8);
            std::sort(xs.begin(), xs.end()), std::sort(zs.begin(), zs.end());
            for (size_t j = 0; j + 1 < zs.size(); j++)
                for (size_t i = 0; i + 1 < xs.size(); i++) {
                    const float x0 = xs[i], x1 = xs[i + 1], z0 = zs[j], z1 = zs[j + 1], cx = (x0 + x1) * .5f - 8, cz = (z0 + z1) * .5f - 8;
                    if (x1 - x0 < .01f || z1 - z0 < .01f) continue;
                    const bool mid = fabsf(cx) < (cv ? cv : 8) && fabsf(cz) < (ch ? ch : 8) && cv && ch;
                    const bool on = mid || (cz < 0 && n && fabsf(cx) < TAR_HALF[n]) || (cz > 0 && s && fabsf(cx) < TAR_HALF[s]) || (cx < 0 && we && fabsf(cz) < TAR_HALF[we]) || (cx > 0 && e && fabsf(cz) < TAR_HALF[e]);
                    if (!on && big == S_LOCAL) continue;
                    const float h = on ? .02f : .17f;
                    auto p = [&](float x, float z) { return V(x, Y(x, z) + h, z); };
                    m.quad(p(x0, z0), p(x1, z0), p(x1, z1), p(x0, z1), on ? tar : kerb * .97f, V(0, 1, 0));
                    if (on || !fine) continue;
                    const vec3 c = V((x0 + x1) * .5f, 0, (z0 + z1) * .5f); // the curb toward the asphalt
                    const float ex = c.x < 8 ? x1 : x0, ez = c.z < 8 ? z1 : z0;
                    m.quad(p(ex, z0), p(ex, z1), p(ex, z1) - V(0, .17f, 0), p(ex, z0) - V(0, .17f, 0), kerb * .8f, V(8 - c.x, 0, 0)), m.quad(p(x0, ez), p(x1, ez), p(x1, ez) - V(0, .17f, 0), p(x0, ez) - V(0, .17f, 0), kerb * .8f, V(0, 0, 8 - c.z));
                }
            if (big < S_TOWN || !cv || !ch || brick_) return;
            const int bars = fine ? 9 : 0; // zebra crossings
            for (int g = 0; g < 4; g++) {
                const int arm = g == 0 ? n : g == 1 ? s : g == 2 ? we : e;
                if (arm < S_TOWN) continue;
                const float a = TAR_HALF[arm], from = (g < 2 ? ch : cv) + .1f, to = 7.6f;
                for (int i = 0; i < bars && to - from > .8f; i++) {
                    const float u = -a + 2 * a * (i + .28f) / bars, v = u + a * .11f + .25f, sg = g & 1 ? 1.0f : -1.0f;
                    auto p = [&](float s_, float t_) { const float x = g < 2 ? 8 + s_ : 8 + sg * t_, z = g < 2 ? 8 + sg * t_ : 8 + s_; return V(x, Y(x, z) + .045f, z); };
                    m.quad(p(u, from), p(v, from), p(v, to), p(u, to), white, V(0, 1, 0));
                }
            }
        }
        void lot() { // painted bays
            const vec3 white = V(.80f, .80f, .77f);
            auto p = [&](float x, float z, float h) { return V(x, Y(x, z) + h, z); };
            const int n = fine ? 6 : 2;
            for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
                const float a = 16.3f + 47.4f * i / n, b = 16.3f + 47.4f * (i + 1) / n, c = 16.3f + 47.4f * j / n, d = 16.3f + 47.4f * (j + 1) / n;
                m.quad(p(a, c, .03f), p(b, c, .03f), p(b, d, .03f), p(a, d, .03f), V(.30f, .30f, .31f) * (.94f + .1f * hash01(i, j, 9)), V(0, 1, 0));
            }
            for (int row = 0; row < 4 && fine; row++) for (int i = 0; i <= 15; i++) {
                const float z = row < 2 ? 20.0f + 5.2f * row : 48.0f + 5.2f * (row - 2), x = 19 + 2.8f * i;
                m.quad(p(x - .05f, z, .06f), p(x + .05f, z, .06f), p(x + .05f, z + 5, .06f), p(x - .05f, z + 5, .06f), white, V(0, 1, 0));
            }
        }
    };
    void streets(int k, int m) {
        const Cell &a = at(k, m), &up = at(k, m - 1), &left = at(k - 1, m);
        const int n = up.v, s = a.v, w = left.h, e = a.h;
        const float X = 64.0f * k, Z = 64.0f * m, y0 = deck(X + 8, Z + 8);
        const bool brick_ = m == -13 && k >= 4 && k <= 6, painted = a.lot && a.zone != Z_STOCK;
        const bool cross_ = (n && s) + (w && e) + (!!n + !!s + !!w + !!e >= 2) > 0 || n + s + w + e > 0;
        if (!cross_ && !painted) return;
        Digest d;
        const int code[] = { n, s, w, e, brick_, painted, 3 };
        d.eat(code, sizeof code);
        for (int i = 0; i <= 8; i++) d.num(deck(X + 8, Z + 8 * i) - y0), d.num(deck(X + 8 * i, Z + 8) - y0), d.num(deck(X, Z + 8 * i) - y0), d.num(deck(X + 8 * i, Z) - y0), d.num(deck(X + 16, Z + 8 * i) - y0), d.num(deck(X + 8 * i, Z + 16) - y0);
        for (int i = 0; i <= 8; i++) { // only a bridge cares about what is under it
            const float gx = deck(X + 8, Z + 8 * i) - ground(X + 8, Z + 8 * i), gz = deck(X + 8 * i, Z + 8) - ground(X + 8 * i, Z + 8);
            if (s) d.num(gx > 1 ? gx : 0);
            if (e) d.num(gz > 1 ? gz : 0);
        }
        if (painted) for (int i = 0; i < 9; i++) d.num(deck(X + 16 + 24 * (i % 3), Z + 16 + 24 * (i / 3)) - y0);
        for (int part = 0; part < 4; part++) { // in pieces, so that a set piece can end between them
            if (!(part == 0 ? s : part == 1 ? e : part == 2 ? n + s + w + e : (int)painted)) continue;
            Digest one = d;
            one.num((float)part);
            loose(grow::looseMesh(one.k, [&](plants::Mold& mo, bool fine) {
                Strip q_ = { *this, mo, k, m, y0, fine };
                if (part == 0) q_.run(true, s, false, n && !w && !e);
                else if (part == 1) q_.run(false, e, brick_, w && !n && !s);
                else if (part == 2) q_.corner(n, s, w, e, brick_ && k > 4);
                else q_.lot();
            }), V(X, y0, Z), X + (part & 1 ? 40 : 8), Z + (part == 0 || part == 3 ? 40 : 8), part == 2 ? 13.0f : 30.0f);
        }
        o.nRoad++;
        const int arms = !!n + !!s + !!w + !!e;
        if (arms >= 3 && tmax(n, s) >= S_TOWN && tmax(w, e) >= S_TOWN && q.v[K_THINGS] > rnd(k, m, 30)) { // lights hang over the crossing
            const float y = y0 + .17f;
            put("grown:traffic light", 0, V(X + 15.2f, y, Z + .9f), 0), put("grown:traffic light", 0, V(X + .8f, y, Z + 15.1f), PI);
            if (rnd(k, m, 31) < .4f) put("grown:fire hydrant", 0, V(X + 15, y, Z + 15.2f), 1);
        }
        for (int g = 0; g < 2; g++) {
            const int st = g ? e : s;
            if (!st) continue;
            auto at_ = [&](float u, float t) { return g ? V(X + 16 + t, 0, Z + 8 + u) : V(X + 8 + u, 0, Z + 16 + t); };
            auto drive = [&](float u, float t, int n_, bool parked) { // on the right
                vec3 p = at_(u, t);
                const bool fwd = u > 0; // north, or east
                const float yaw = g ? (fwd ? PI / 2 : -PI / 2) : (fwd ? 0 : PI);
                const vec3 f = dirFrom(yaw, 0);
                p.y = deck(p.x, p.z) + .03f;
                car(p, yaw, atanf((deck(p.x + f.x * 2, p.z + f.z * 2) - deck(p.x - f.x * 2, p.z - f.z * 2)) * .25f), n_, parked);
            };
            const bool feet = st == S_TOWN && g && brick_; // cattle and people only
            const float busy = feet ? 0 : (st == S_MAIN ? .20f : st == S_TOWN ? .17f : .035f) * q.v[K_CARS];
            for (int i = 0; i < 12; i++) {
                const int lane = i % 4;
                if (st != S_MAIN && lane > 1) continue;
                const float u = (lane & 1 ? 1 : -1) * (st == S_MAIN ? (lane > 1 ? 4.9f : 1.75f) : st == S_TOWN ? 1.65f : 1.4f);
                if (rnd(k * 7 + g, m * 31 + i, 33) < busy) drive(u, 5 + 16.0f * (i / 4) + 7 * rnd(k * 7 + g, m * 31 + i, 34), i + k * 100, false);
            }
            const float parked = feet ? 0 : (st == S_TOWN ? .5f : st == S_LOCAL && a.zone != Z_PARK ? .13f : 0) * q.v[K_PARKED];
            for (int i = 0; i < 14; i++) if (rnd(k * 9 + g, m * 37 + i, 35) < parked) drive((i & 1 ? 1 : -1) * (st == S_TOWN ? 4.45f : 3.0f), 3.5f + 6.6f * (i / 2), i + m * 100, true);
            if (st >= S_TOWN && q.v[K_THINGS] > .02f)
                for (int i = 0; i < 4; i++) {
                    if (rnd(k * 3 + g, m * 5 + i, 36) > q.v[K_THINGS]) continue;
                    vec3 p = at_((i & 1 ? 1 : -1) * 7.35f, 6 + 12.0f * i);
                    p.y = deck(p.x, p.z) + .17f;
                    put("grown:old street lamp", 0, p, g ? PI / 2 : 0);
                    o.lamps.push_back(V(p.x - ox, p.y + 3.6f, p.z - oz));
                }
            if (st == S_TOWN && a.zone != Z_STOCK)
                for (int i = 0; i < 4; i++) {
                    vec3 p = at_((i & 2 ? 1 : -1) * 7.0f, i & 1 ? 34.0f : 13.0f);
                    if (rnd(k * 3 + g, m * 11 + i, 37) > .55f * q.v[K_TREES]) continue;
                    p.y = deck(p.x, p.z) + .12f;
                    put("grown:oak", i & 1, p, i * 2.1f + k, .40f + .10f * rnd(k, m * 5 + i, 38));
                    o.nTree++;
                }
            if (feet && k == 5) {
                const vec3 p = at_(0, 22);
                put("grown:longhorns on the drive", 0, V(p.x, deck(p.x, p.z) + .02f, p.z), 0);
            }
        }
        if (a.lot) {
            const bool dirt = a.zone == Z_STOCK;
            for (int row = 0; row < 4; row++) for (int i = 0; i < 15; i++) {
                if (rnd(k * 13 + i, m * 17 + row, 39) > .52f * q.v[K_PARKED]) continue;
                const float x = X + 20.4f + 2.8f * i, z = Z + (row < 2 ? 22.5f + 5.2f * row : 50.5f + 5.2f * (row - 2));
                car(V(x, (dirt ? ground(x, z) : deck(x, z)) + .04f, z), row & 1 ? 0 : PI, 0, i + row * 20, true);
            }
        }
    }

    // ---- buildings out of a few boxes: the walls get their windows from the shader
    vec3 brickOf(int a, int b) const {
        static const vec3 P[] = { { .62f, .36f, .28f }, { .70f, .46f, .34f }, { .78f, .66f, .50f }, { .84f, .77f, .64f }, { .66f, .62f, .56f }, { .52f, .34f, .28f }, { .80f, .78f, .73f }, { .58f, .50f, .42f } };
        return P[(int)(rnd(a, b, 41) * 7.99f)] * (.90f + .16f * rnd(a, b, 42));
    }
    void tiles(vec3 p, float hx, float hz, vec3 col) { // a low roof of red clay
        Digest d;
        d.num(hx), d.num(hz), d.eat(&col, sizeof col), d.num(77);
        loose(grow::looseMesh(d.k, [&](plants::Mold& m, bool fine) {
            grow::Rng r(3);
            grow::Yard y = { m, r, fine, false, 1, col, col, col };
            grow::hip(y, -hx, hx, -hz, hz, 0, 3.6f, col);
            m.quad(V(-hx, 0, -hz), V(hx, 0, -hz), V(hx, 0, hz), V(-hx, 0, hz), col * .5f, V(0, -1, 0));
        }), p, p.x, p.z, sqrtf(hx * hx + hz * hz));
    }
    float building(float cx, float cz, float hx, float hz, int floors, int n, bool shops, vec3 tint, bool flat = true) { // tells how high its roof is
        float lo = 1e9f, hi = -1e9f;
        for (int i = 0; i < 5; i++) {
            const float h = ground(cx + (i & 1 ? hx : -hx) * (i < 4), cz + (i & 2 ? hz : -hz) * (i < 4));
            lo = tmin(lo, h), hi = tmax(hi, h);
        }
        const float g = hi, H = floors * 3.4f + 1.0f, ar = sqrtf(hx * hx + hz * hz), seed = floorf(rnd(n, (int)cx, 43) * 997) + 1;
        const vec3 foot = V(cx, g, cz), trim = mix(tint * 1.12f, V(.80f, .76f, .68f), .4f);
        const bool step_ = floors > 9 && rnd(n, (int)cz, 44) < .6f;
        const float H1 = step_ ? floorf(floors * .7f) * 3.4f + 1 : H;
        cube(V(cx, (lo - .5f + g + H1) * .5f, cz), V(hx * 2, g + H1 - lo + .5f, hz * 2), MAT_WALL, tint, seed, foot, ar);
        cube(V(cx, g + H1 + .1f, cz), V(hx * 2 + .7f, .75f, hz * 2 + .7f), MAT_MODEL, trim, 1, foot, ar);
        if (step_) cube(V(cx, g + (H1 + H) * .5f, cz), V(hx * 1.5f, H - H1, hz * 1.5f), MAT_WALL, tint, seed + 1, foot, ar), cube(V(cx, g + H + .1f, cz), V(hx * 1.5f + .6f, .7f, hz * 1.5f + .6f), MAT_MODEL, trim, 1, foot, ar);
        cube(V(cx, (lo - .5f + g + .5f) * .5f, cz), V(hx * 2 + .3f, g + 1 - lo, hz * 2 + .3f), MAT_MODEL, trim * .8f, 1, foot, ar);
        const size_t from = parts.size();
        if (shops) {
            cube(V(cx, g + 3.95f, cz), V(hx * 2 + .5f, .5f, hz * 2 + .5f), MAT_MODEL, trim, 1, foot, ar);
            static const vec3 CLOTH[] = { { .66f, .20f, .18f }, { .18f, .36f, .30f }, { .80f, .72f, .56f }, { .20f, .28f, .42f }, { .34f, .22f, .20f } };
            for (int s = 0; s < 4; s++) { // awnings over the windows, where people walk by
                const float half = s < 2 ? hx : hz, off = s < 2 ? hz : hx;
                const int c_ = (int)(half * 2 / 5.2f);
                for (int i = 0; i < c_; i++) {
                    if (rnd(n * 5 + s, i, 45) < .3f) continue;
                    const float u = -half + 2 * half * (i + .5f) / c_, sg = s & 1 ? 1.0f : -1.0f;
                    const vec3 p = s < 2 ? V(cx + u, g + .55f, cz + sg * off) : V(cx + sg * off, g + .55f, cz + u), out = s < 2 ? V(0, 0, sg) : V(sg, 0, 0);
                    put("object:shop front", 0, p, yawOf(out), 1, 0, CLOTH[(int)(rnd(n, i / 2 + s, 46) * 4.99f)] * 1.3f);
                }
            }
        }
        const int top = tmin(5, (int)(hx * hz / 45) + 1);
        const float tw = step_ ? .75f : 1;
        for (int i = 0; i < top && flat; i++) { // what stands on a roof
            const float x = cx + (rnd(n, i, 47) - .5f) * (hx * tw - 2) * 1.6f, z = cz + (rnd(n, i, 48) - .5f) * (hz * tw - 2) * 1.6f, w = rnd(n, i, 49);
            const vec3 p = V(x, g + H + .45f, z);
            if (hx < 4 || hz < 4) break;
            if (w < .45f) put("object:roof vent", 0, p, w * 9, 1.2f);
            else if (w < .75f) cube(p + V(0, .9f, 0), V(2.6f + 2 * w, 1.9f, 2.4f), MAT_MODEL, V(.62f, .62f, .60f), 1, foot, ar);
            else if (floors > 5) cube(p + V(0, 1.6f, 0), V(5, 3.4f, 4), MAT_MODEL, tint * .85f, 1, foot, ar);
        }
        for (size_t i = from; i < parts.size(); i++) parts[i].ax = cx - ox, parts[i].az = cz - oz, parts[i].ar = ar; // they come and go with the house
        o.nBuild++;
        return g + H + .47f;
    }
    void downtown(int k, int m) {
        const float cx = 64.0f * k + 40, cz = 64.0f * m + 40, D = len(V(cx - 210, 0, cz - 250));
        const float h = rnd(k, m, 50), tall = q.v[K_TALL];
        if (Map::taken(cx, cz, 0)) return;
        auto high = [&](int i) { return tmax(1, (int)(lerpf(15, 2.5f, clampf(D / 380, 0, 1)) * (.45f + 1.0f * rnd(k * 5 + i, m, 51)) * tall)); };
        const bool old = k >= 2 && k <= 5 && m >= 0 && m <= 4; // Sundance Square: brick, and not high
        if (!old && h < .16f) {
            put(D < 260 ? "grown:tall parking garage" : "grown:parking garage", (int)(h * 40), V(cx, deck(cx, cz) + .05f, cz), h < .08f ? SOUTH : EAST);
            o.nBuild++;
            return;
        }
        const int cut = Map::taken(cx, cz, 23.5f) ? 4 : h < .40f ? 1 : h < .70f ? 2 : 4;
        for (int i = 0; i < cut; i++) {
            const float hx = cut == 4 ? 11.4f : cut == 2 && (k + m) % 2 ? 11.4f : 23, hz = cut == 4 ? 11.4f : cut == 2 && !((k + m) % 2) ? 11.4f : 23;
            const float x = cx + (hx < 20 ? (i & 1 ? 11.8f : -11.8f) : 0), z = cz + (hz < 20 ? ((cut == 4 ? i & 2 : i & 1) ? 11.8f : -11.8f) : 0);
            if (Map::taken(x, z, 11.5f)) continue;
            const int n = k * 97 + m * 13 + i;
            const float w = rnd(n, 3, 52);
            if (cut == 4 && !old && D < 300 && w < .17f) { // the towers of the oil years
                static const char* const OLD[] = { "grown:Sinclair Building", "grown:Blackstone Hotel" };
                put(OLD[w < .085f], (int)(w * 80) % 4, V(x, HIGH + .05f, z), (n % 4) * PI / 2, .82f + 1.1f * w);
                o.nBuild++;
                continue;
            }
            if (cut == 4 && old && w < .16f) { put("grown:Blackstone Hotel", n % 3, V(x, HIGH + .05f, z), SOUTH), o.nBuild++; continue; }
            if (cut == 1 && w < .3f && D < 330) { put("grown:limestone office block", (int)(w * 10), V(cx, HIGH + .05f, cz), h < .3f ? SOUTH : EAST, 1.35f), o.nBuild++; continue; }
            if (D > 260 && w > .88f) { // a little green
                for (int t = 0; t < 4; t++) tree(x + (t & 1 ? 5 : -5), z + (t & 2 ? 5 : -5), .8f, n + t);
                continue;
            }
            const int f = old ? 2 + (int)(rnd(n, 1, 53) * 3.6f) : high(i);
            building(x, z, hx, hz, f, n, old || f < 7 ? true : w < .5f, brickOf(n, 2));
        }
    }
    void homes(int k, int m) {
        static const char* const HOUSE[] = { "brick ranch house", "tan ranch house", "white bungalow", "two-floor brick house", "brick ranch house", "suburban house", "yellow bungalow", "tan ranch house", "blue family house" };
        const Cell& a = at(k, m);
        const float X = 64.0f * k, Z = 64.0f * m;
        for (int i = 0; i < 4; i++) {
            const bool west = i < 2;
            const int n = k * 911 + m * 37 + i;
            const float x = X + (west ? 27.5f : 52.5f), z = Z + 17 + 12 + 24 * (i & 1);
            if (!(west ? a.v : at(k + 1, m).v)) {
                tree(x, z, 1.0f, n);
                continue;
            }
            if (Map::taken(x, z, 13) || M.riverAt(x, z) < 92 || M.wayAt(x, z).d < 16 || rnd(n, 1, 60) < .05f) continue;
            const float g[5] = { ground(x, z), ground(x - 5, z - 9), ground(x + 5, z - 9), ground(x - 5, z + 9), ground(x + 5, z + 9) };
            const float lo = tmin(tmin(tmin(g[0], g[1]), tmin(g[2], g[3])), g[4]), hi = tmax(tmax(tmax(g[0], g[1]), tmax(g[2], g[3])), g[4]);
            if (hi - lo > 2.0f) {
                tree(x, z, 1.2f, n);
                continue;
            }
            put(std::string("grown:") + HOUSE[(int)(rnd(n, 2, 61) * 8.99f)], (int)(rnd(n, 3, 62) * 3.99f), V(x, lerpf(lo, hi, .6f), z), west ? WEST : EAST, .95f + .08f * rnd(n, 4, 63));
            o.nBuild++;
            tree(x + (west ? -6.5f : 6.5f), z + 9.5f, .7f + .5f * rnd(n, 5, 64), n);
            if (rnd(n, 6, 65) < .7f) tree(X + 40 + (west ? -2 : 2), z - 6 + 10 * rnd(n, 7, 66), .9f + .5f * rnd(n, 8, 67), n + 5);
            if (rnd(n, 9, 68) < .10f) put("grown:letter box", 0, V(x + (west ? -8.8f : 8.8f), ground(x + (west ? -8.8f : 8.8f), z), z), west ? WEST : EAST);
            if (rnd(n, 9, 69) < .06f) put("grown:swings and a slide", 0, V(X + 40, ground(X + 40, z + 5), z + 5), west ? 0 : 1);
        }
    }
    void block(int k, int m) {
        const Cell& a = at(k, m);
        const float X = 64.0f * k, Z = 64.0f * m, cx = X + 40, cz = Z + 40;
        if (a.lot) {
            for (int i = 0; i < 4; i++) tree(cx + (i & 1 ? 22.5f : -22.5f), cz + (i & 2 ? 22.0f : -1.0f), .55f, k * 5 + i);
            return;
        }
        const float w = rnd(k, m, 80);
        auto clear = [&](float x, float z, float r) { return !Map::taken(x, z, r) && M.riverAt(x, z) > 84 + r && M.wayAt(x, z).d > r + 3; };
        if (a.zone == Z_DOWN) {
            if (M.wayAt(cx, cz).d > 27) downtown(k, m);
            else if (M.wayAt(cx, cz).d > 8) for (int i = 0; i < 5; i++) tree(X + 20 + 40 * rnd(k, i, 81), Z + 20 + 40 * rnd(m, i, 82), .7f, i);
        } else if (a.zone == Z_HOMES) homes(k, m);
        else if (a.zone == Z_PARK) {
            for (int i = 0; i < 9; i++) {
                const float x = X + 64 * rnd(k * 3 + i, m, 83), z = Z + 64 * rnd(k, m * 3 + i, 84), r = M.riverAt(x, z);
                if (r < 44 && rnd(i, k + m, 85) < .55f) continue; // the banks are kept mown
                if (r > 70 && r < 90) continue;
                const float lx = x - X, lz = z - Z;
                if ((lx < 18 && a.v) || (lz < 18 && a.h) || (lx > 56 && at(k + 1, m).v) || (lz > 56 && at(k, m + 1).h) || (lx < 18 && lz < 18)) continue;
                tree(x, z, .8f + .7f * rnd(i, k * m, 86), i + k);
            }
        } else if (a.zone == Z_WORKS) {
            static const struct { const char* name; float k, r; } W[] = { { "warehouse", .72f, 20 }, { "blue warehouse", .56f, 20 }, { "warehouse", .66f, 20 }, { "sawtooth factory", .70f, 20 }, { "shipping containers", 1, 12 }, { "storage tanks", .7f, 20 }, { "grain silos", .9f, 16 }, { "substation", .95f, 17 }, { "cement silos", .9f, 14 }, { "factory water tower", 1, 8 } };
            const auto& t = W[(int)(w * 9.99f)];
            if (clear(cx, cz, t.r)) put(std::string("grown:") + t.name, (int)(rnd(k, m, 87) * 2.99f), V(cx, ground(cx, cz) - .05f, cz), (int)(rnd(k, m, 88) * 3.99f) * PI / 2, t.k), o.nBuild++;
            for (int i = 0; i < 3; i++) {
                const float x = X + 20 + 40 * (i & 1), z = Z + 22 + 34 * rnd(k, m + i, 89);
                if (!clear(x, z, 3)) continue;
                if (i < 2 && rnd(k + i, m, 90) < .4f * q.v[K_PARKED]) put(i ? "grown:semi truck" : "grown:delivery truck", (int)(w * 30) % 4, V(x, ground(x, z), z), rnd(i, k, 91) < .5f ? 0 : PI), o.nRide++;
                else tree(x, z, .8f, i + k);
            }
        } else if (a.zone == Z_STOCK) {
            for (int i = 0; i < 4; i++) {
                const float x = cx + (i & 1 ? 11.8f : -11.8f), z = cz + (i & 2 ? 11.8f : -11.8f);
                const int n = k * 71 + m * 5 + i;
                if (!clear(x, z, 11.6f)) continue;
                if (rnd(n, 1, 92) < .62f) building(x, z, 10.5f, 10.5f, 1 + (int)(rnd(n, 2, 93) * 2.3f), n, true, brickOf(n, 5));
                else tree(x, z, 1, n), tree(x + 6, z + 5, .7f, n + 3);
            }
        } else if (a.zone == Z_MID || (a.zone == Z_ARTS && (m == 4 || m == 5 || k < -17) && w < .8f)) {
            if (w < .14f && clear(cx, cz, 23)) put("grown:parking garage", (int)(w * 50), V(cx, ground(cx, cz), cz), SOUTH), o.nBuild++;
            else if (w < .34f && clear(cx, cz, 22)) { // flats round a yard
                building(cx - 15, cz, 7.5f, 22, 4, k * 7 + m, false, brickOf(k, m)), building(cx + 15, cz, 7.5f, 22, 4, k * 7 + m + 1, false, brickOf(k, m)), building(cx, cz - 15, 7, 7, 4, k * 7 + m + 2, false, brickOf(k, m) * 1.05f);
                tree(cx, cz + 3, .8f, k), tree(cx, cz + 14, .9f, m);
            } else
                for (int i = 0; i < 4; i++) {
                    const float x = cx + (i & 1 ? 11.8f : -11.8f), z = cz + (i & 2 ? 11.8f : -11.8f);
                    const int n = k * 53 + m * 19 + i;
                    if (clear(x, z, 11.6f) && rnd(n, 1, 94) < .7f) building(x, z, 8 + 3 * rnd(n, 2, 95), 8 + 3 * rnd(n, 3, 96), 1 + (int)(rnd(n, 4, 97) * 4.5f * q.v[K_TALL]), n, rnd(n, 5, 98) < .5f, brickOf(n, 7));
                    else tree(x, z, 1, n);
                }
        } else if (a.zone == Z_TCU) { // buff brick under red tiles
            const bool one = clear(cx, cz, 23);
            if (one && w < .85f) {
                const vec3 buff = V(.84f, .72f, .52f) * (.95f + .08f * rnd(k, m, 99));
                const bool turn = w < .4f;
                const float hx = turn ? 8.5f : 21, hz = turn ? 21 : 8.5f, z = turn ? cz : cz - 11, x = turn ? cx - 11 : cx;
                tiles(V(x, building(x, z, hx, hz, 3, k * 17 + m, false, buff, false), z), hx + 1.1f, hz + 1.1f, V(.66f, .32f, .22f));
                for (int i = 0; i < 5; i++) tree(turn ? cx + 8 + 8 * (i & 1) : X + 20 + 10 * i, turn ? Z + 20 + 10 * i : cz + 6 + 9 * (i & 1), .8f, i + k);
            } else
                for (int i = 0; i < 6; i++) tree(X + 20 + 42 * rnd(k, i, 100), Z + 20 + 42 * rnd(m, i, 101), 1, i + m);
        } else // lawns between the museums
            for (int i = 0; i < 7; i++) tree(X + 19 + 43 * rnd(k * 3 + i, m, 102), Z + 19 + 43 * rnd(k, m * 3 + i, 103), .9f, i + k);
    }

    // ---- freeways and rails, 32 m at a time
    void ways() {
        for (size_t wi = 0; wi < M.ways.size(); wi++) {
            const Way& w = M.ways[wi];
            const int n = (int)w.p.size();
            auto Q = [&](int i) { // on the road, in the middle
                const vec3 p = w.p[tmax(0, tmin(n - 1, i))];
                return V(p.x, dry(p.x, p.z) + p.y, p.z);
            };
            auto way = [&](int i) {
                const vec3 a = w.p[tmax(0, i - 1)], b = w.p[tmin(n - 1, i + 1)];
                return norm(V(b.x - a.x, 0, b.z - a.z));
            };
            for (int i = 0; i + 4 < n; i += 4) {
                const vec3 mid = w.p[i + 2];
                if (!mine(mid.x, mid.z)) continue;
                const vec3 org = V(mid.x, Q(i + 2).y, mid.z);
                vec3 P_[5], S_[5];
                float gr[5];
                Digest d;
                d.eat(&w.rail, 1), d.num(w.half), d.num((float)(i / 4 % 12)), d.num(8);
                bool foot = true;
                for (int j = 0; j <= 4; j++) {
                    P_[j] = Q(i + j) - org;
                    const vec3 f = way(i + j);
                    S_[j] = V(-f.z, 0, f.x);
                    const vec3 a = w.p[i + j];
                    gr[j] = ground(a.x, a.z) - org.y;
                    d.eat(&P_[j], sizeof P_[j]), d.eat(&S_[j], sizeof S_[j]), d.num(gr[j]);
                }
                for (float u : { -.75f, 0.0f, .75f }) { // no column in the middle of a street
                    const float x = w.p[i].x + S_[0].x * w.half * u, z = w.p[i].z + S_[0].z * w.half * u;
                    const int k = (int)floorf(x / 64), m = (int)floorf(z / 64);
                    const Cell& a = at(k, m);
                    if ((x - 64 * k < 17.5f && (a.v || at(k, m - 1).v)) || (z - 64 * m < 17.5f && (a.h || at(k - 1, m).h))) foot = false;
                    if (!w.rail && M.wayAt(x, z, 1).d < 1) foot = false;
                }
                d.num(foot);
                const int sect = i / 4 % 12;
                loose(grow::looseMesh(d.k, [&](plants::Mold& m, bool fine) {
                    const vec3 conc = V(.66f, .64f, .59f), up = V(0, 1, 0);
                    auto at_ = [&](int j, float u, float h) { return P_[j] + S_[j] * u + V(0, h, 0); };
                    const int st = fine ? 1 : 2;
                    for (int j = 0; j < 4; j += st) {
                        const int e = j + st;
                        auto top = [&](float u0, float u1, float h, vec3 c) { m.quad(at_(j, u0, h), at_(j, u1, h), at_(e, u1, h), at_(e, u0, h), c, up); };
                        auto wall = [&](float u, float h0, float h1, vec3 c, float g) { m.quad(at_(j, u, h0), at_(e, u, h0), at_(e, u, h1), at_(j, u, h1), c, S_[j] * g); };
                        if (w.rail) {
                            const bool air = P_[j].y - gr[j] > 1.0f || P_[e].y - gr[e] > 1.0f;
                            top(-4.6f, 4.6f, .08f, V(.47f, .43f, .39f)), wall(-4.6f, -1, .08f, V(.42f, .38f, .34f), -1), wall(4.6f, -1, .08f, V(.42f, .38f, .34f), 1);
                            for (float c : { -2.35f, 2.35f }) {
                                if (fine) for (int s = 0; s < 10; s++) {
                                    const vec3 a = mix(at_(j, c - 1.25f, .13f), at_(e, c - 1.25f, .13f), (s + .3f) / 10), b = mix(at_(j, c + 1.25f, .13f), at_(e, c + 1.25f, .13f), (s + .3f) / 10), t = (at_(e, c, 0) - at_(j, c, 0)) * .035f;
                                    m.quad(a, b, b + t, a + t, V(.30f, .24f, .19f), up);
                                }
                                for (float g : { -.72f, .72f }) top(c + g - .05f, c + g + .05f, .26f, V(.62f, .56f, .50f)), wall(c + g - .05f, .08f, .26f, V(.36f, .28f, .22f), -1), wall(c + g + .05f, .08f, .26f, V(.36f, .28f, .22f), 1);
                            }
                            if (air) for (float g : { -4.7f, 4.7f }) wall(g, -2.2f, .9f, V(.30f, .26f, .25f), g), wall(g * .97f, -2.2f, .9f, V(.26f, .22f, .21f), -g);
                            if (air) m.quad(at_(j, -4.6f, -2), at_(j, 4.6f, -2), at_(e, 4.6f, -2), at_(e, -4.6f, -2), V(.20f, .18f, .17f), -up);
                            continue;
                        }
                        const float H = w.half;
                        top(-H, H, 0, V(.60f, .59f, .56f) * (.97f + .04f * (j & 1))), m.quad(at_(j, -H, -1.5f), at_(j, H, -1.5f), at_(e, H, -1.5f), at_(e, -H, -1.5f), conc * .62f, -up);
                        for (int g = -1; g <= 1; g += 2) {
                            const float s = (float)g;
                            wall(s * H, -1.5f, .95f, conc * 1.04f, s), wall(s * (H - .35f), 0, .95f, conc, -s), top(s * (H - .35f), s * H, .95f, conc * 1.08f);
                            top(s * (H - 2.3f) - .07f, s * (H - 2.3f) + .07f, .03f, V(.88f, .88f, .85f));
                            if (H < 8) continue;
                            wall(s * .3f, 0, .95f, conc, s), top(s * 1.05f - .07f, s * 1.05f + .07f, .03f, V(.88f, .68f, .18f));
                            if (fine) for (float l : { 4.4f, 7.6f }) { const vec3 a = at_(j, s * l - .07f, .03f), b = at_(j, s * l + .07f, .03f), c = at_(e, s * l + .07f, .03f), f = at_(e, s * l - .07f, .03f); m.quad(a, b, mix(b, c, .45f), mix(a, f, .45f), V(.88f, .88f, .85f), up); }
                        }
                        if (H > 8) top(-.3f, .3f, .95f, conc * 1.08f);
                    }
                    const vec3 f = norm(P_[1] - P_[0]);
                    if (w.rail) {
                        if (P_[0].y - gr[0] > 1.6f) grow::brick(m, V(P_[0].x, (P_[0].y - 2.2f + gr[0] - 1) * .5f, P_[0].z), S_[0] * 4.2f, up * ((P_[0].y - 2.2f - gr[0] + 1) * .5f), f * .9f, V(.60f, .56f, .50f));
                        return;
                    }
                    if (foot) { // two columns and a beam across them
                        const float low = gr[0] - 1.5f, cap = P_[0].y - 1.5f;
                        for (float u : { -.55f, .55f }) grow::turned(m, V(P_[0].x, low, P_[0].z) + S_[0] * (w.half * u * (w.half < 8 ? .01f : 1)), up, { { 0, 1.0f, conc * .95f }, { cap - low - 1.4f, 1.0f, conc }, { cap - low - .7f, 1.35f, conc } }, fine ? 12 : 5);
                        grow::brick(m, P_[0] - up * 2.1f, S_[0] * (w.half * .92f), up * .62f, f * 1.0f, conc * 1.02f);
                    }
                    if (sect == 5 && w.sign[0]) { // green signs over the lanes
                        grow::Rng r(3);
                        grow::Yard y = { m, r, fine, false, 1, conc, conc, conc };
                        for (float g : { -1.0f, 1.0f }) {
                            const vec3 a = P_[0] + S_[0] * (g * (w.half - .2f)), b = P_[0] + S_[0] * (g * .1f);
                            grow::bar(m, a, a + up * 7.6f, .2f, 6, V(.62f, .64f, .66f)), grow::bar(m, a + up * 7.4f, b + up * 7.4f, .16f, 4, V(.62f, .64f, .66f)), grow::bar(m, a + up * 6.2f, b + up * 6.2f, .16f, 4, V(.62f, .64f, .66f));
                            const vec3 look = f * -g, c = mix(a, b, .5f) + up * 6.9f + look * .3f, side = norm(cross(up, look)); // whoever comes along on the right reads it
                            grow::brick(m, c, side * 4.0f, up * 1.5f, look * .06f, V(.06f, .34f, .20f));
                            const float wide = grow::wordWide(w.sign, .8f);
                            if (fine) grow::letters(y, w.sign, c + look * .12f - side * (wide * .5f) - up * .4f, side, .8f, .07f, V(.94f, .94f, .92f));
                        }
                    }
                }), org, mid.x, mid.z, 20);
                if (w.rail) continue;
                for (int j = 0; j < 4; j++) // and who is on it
                    for (int l = 0; l < (w.half < 8 ? 1 : 6); l++) {
                        if (rnd(i + j, (int)wi * 10 + l, 110) > .13f * q.v[K_CARS]) continue;
                        const float side = w.half < 8 ? 0.0f : l < 3 ? 1.0f : -1.0f, u = w.half < 8 ? 0 : side * (2.7f + 3.2f * (l % 3)), g = w.half < 8 ? 1 : side;
                        const vec3 a = Q(i + j), f = way(i + j), p = a + V(-f.z, 0, f.x) * u + V(0, .02f, 0);
                        if (!mine(p.x, p.z)) continue;
                        const float yaw = yawOf(f * g), pitch = atanf((Q(i + j + 1).y - Q(i + j - 1).y) / 16 * g);
                        if (l % 3 == 2 && rnd(i, j, 111) < .22f) put("grown:semi truck", (int)(rnd(i, l, 112) * 3.99f), p, yaw, 1, pitch), o.nRide++;
                        else car(p, yaw, pitch, i + j * 7 + l, false);
                    }
            }
            if (!w.rail || q.v[K_TRAINS] < .02f) continue;
            for (int t = 0; t * 1100 + 700 < n * 8; t++) { // a freight train every kilometer or so
                if (rnd(t, (int)wi, 113) > q.v[K_TRAINS] * .85f) continue;
                const float track = t & 1 ? 2.35f : -2.35f, dir = t & 1 ? -1.0f : 1.0f;
                float s = t * 1100 + 500 + 300 * rnd(t, (int)wi, 114);
                const int cars = 14 + (int)(rnd(t, (int)wi, 115) * 12);
                for (int c_ = 0; c_ < cars; c_++) {
                    const float r = rnd(t * 40 + c_, (int)wi, 116), L = c_ < 2 ? 14.6f : r < .72f ? 12.0f : 10.6f;
                    const int i = (int)(s / 8);
                    if (i > 0 && i + 1 < n) {
                        const vec3 f = way(i), p = mix(Q(i), Q(i + 1), s / 8 - i) + V(-f.z, 0, f.x) * track + V(0, .28f, 0);
                        if (mine(p.x, p.z)) put(c_ < 2 ? "grown:diesel engine" : r < .45f ? "grown:goods wagon" : r < .72f ? "grown:tank wagon" : "grown:coal wagon", c_ < 2 ? 0 : (int)(r * 30) % 3, p, yawOf(f * dir)), o.nRide++;
                    }
                    s -= dir * L;
                }
            }
        }
    }

    // ---- all of it
    void grow_() {
        o.reset();
        o.waterCol = V(.29f, .37f, .33f);
        o.h.resize(GW * GW), o.gpu.resize(GW * GW), o.road.assign(GW * GW, 30), o.town.assign(GW * GW, 0), o.wood.assign(GW * GW, 0);
        o.lo = 1e9f, o.hi = -1e9f;
        const int S = GW + 2;
        std::vector<float> h(S * S);
        for (int z = 0; z < S; z++)
            for (int x = 0; x < S; x++) h[z * S + x] = ground(ox + (x - 1) * GCELL, oz + (z - 1) * GCELL);
        double sum = 0;
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                const float* p = &h[(z + 1) * S + x + 1];
                const float X = ox + x * GCELL, Z = oz + z * GCELL;
                const vec3 n = norm(V((p[-1] - p[1]) / (2 * GCELL), 1, (p[-S] - p[S]) / (2 * GCELL)));
                const int i = z * GW + x;
                const GroundV g = { *p, 30, packUn(0, 0), packSn(n.x, n.z), paint(X, Z, *p) };
                o.h[i] = *p, o.gpu[i] = g;
                o.lo = tmin(o.lo, *p), o.hi = tmax(o.hi, *p), sum += *p;
            }
        o.base = (float)(sum / (GW * GW));
        if (o.lo < 0) o.water = 0;
        for (int m = m0; m < m0 + 8; m++)
            for (int k = k0; k < k0 + 8; k++) streets(k, m), block(k, m);
        ways();
        for (const Mark& a : MARKS) {
            if (!a.name[0] || !mine(a.x, a.z)) continue;
            const bool pit = !strcmp(a.name, "Water Gardens");
            put(std::string("grown:") + a.name, 0, V(a.x, pit ? HIGH - 9.36f : dry(a.x, a.z) + .06f, a.z), a.yaw, a.k);
            o.nBuild++;
        }
        const float ex = 291;
        if (mine(ex, -824)) put("grown:Fort Worth Stock Yards sign", 0, V(ex, deck(ex, -824) + .1f, -824), WEST), o.nBuild++;
        for (int i = 0; i < 6; i++) { // the arches of the West 7th Street bridge
            const float x = -326 - 50.0f * i;
            if (mine(x, 328)) put("grown:West 7th Street arches", 0, V(x, deck(x, 328) - 1.0f, 328), 0, 1, 0), o.nBuild++;
        }
        static const float LAWN[][2] = { { -905, 380 }, { -905, 400 }, { -905, 420 }, { -905, 440 }, { -905, 460 }, { 212, 648 }, { 228, 722 }, { 300, 722 }, { 316, 722 } };
        int n = 0;
        for (const auto& t : LAWN) if (n++, mine(t[0], t[1])) tree(t[0], t[1], .8f, n);
    }
    u32 paint(float x, float z, float h) const {
        const int k = (int)floorf(x / 64), m = (int)floorf(z / 64);
        const Cell& a = at(k, m);
        const float n = grow::noise(V(x / 23 + 200, 0, z / 23 + 200), 9), f = grow::noise(V(x / 5 + 900, 0, z / 5 + 900), 10), r = M.riverAt(x, z);
        const vec3 lawn = mix(V(.36f, .46f, .21f), V(.50f, .50f, .27f), n);
        vec3 col = lawn;
        float strong = .75f;
        const bool in = x - 64 * k >= 15.9f && z - 64 * m >= 15.9f;
        switch (a.zone) {
        case Z_DOWN: col = a.lot ? V(.30f, .30f, .31f) : mix(V(.62f, .60f, .55f), V(.56f, .54f, .50f), f), strong = 1; break;
        case Z_STOCK: col = mix(V(.64f, .54f, .42f), V(.55f, .47f, .36f), f), strong = .95f; break;
        case Z_WORKS: col = mix(V(.54f, .50f, .43f), V(.45f, .47f, .32f), smooth(.4f, .7f, n)), strong = .95f; break;
        case Z_MID: col = a.lot ? V(.30f, .30f, .31f) : mix(V(.55f, .54f, .48f), lawn, smooth(.35f, .6f, n)), strong = .9f; break;
        case Z_ARTS: if (a.lot && in) col = V(.30f, .30f, .31f), strong = 1; break;
        }
        if (Map::taken(x, z, 4) && a.zone != Z_DOWN) col = mix(V(.68f, .65f, .58f), V(.62f, .59f, .52f), f), strong = 1;
        const Hit w = M.wayAt(x, z);
        if (w.d < 6 && r > 60) col = mix(V(.50f, .47f, .41f), col, smooth(1, 6, w.d)), strong = tmax(strong, .9f);
        if (r < 100) {
            col = mix(mix(V(.40f, .50f, .22f), V(.52f, .54f, .27f), n), col, smooth(78, 100, r)), strong = .85f;
            if (r > 33.5f && r < 37.5f && h > .5f) col = V(.74f, .70f, .62f), strong = 1; // the Trinity Trails
            if (h < .9f) col = mix(V(.44f, .38f, .28f), col, smooth(.2f, .9f, h)), strong = .95f;
        }
        const float lx = x - 64 * k, lz = z - 64 * m; // asphalt under the asphalt, for where a set piece cuts it off
        const int v = lz < 8 ? at(k, m - 1).v : a.v, e = lx < 8 ? at(k - 1, m).h : a.h;
        if (((v > S_LOCAL && fabsf(lx - 8) < TAR_HALF[v]) || (e > S_LOCAL && fabsf(lz - 8) < TAR_HALF[e])) && deck(x, z) - h < .8f) col = V(.25f, .25f, .27f), strong = 1;
        return packCol(col, strong);
    }
};
static void make(const Recipe& q, bool endless, int tx, int tz, TileData& o) {
    const int* a = AT[tmax(0, tmin(4, q.preset))];
    std::unique_ptr<Town> t(new Town(q, endless, tx + a[0], tz + a[1], o));
    t->grow_();
}
struct Look {
    float x, y, z, yaw, pitch, dist;
};
static const Look LOOKS[5] = { { 190, 66, 290, .62f, -.21f, 600 }, { 330, 18, 196, .55f, -.25f, 165 }, { 230, 24, 440, .62f, -.30f, 340 }, { 340, 14, 300, 2.42f, -.24f, 320 }, { 130, 26, 150, .58f, -.32f, 310 } };
static void add() {
    static bool once = false;
    if (once) return;
    once = true;
    const GenDef d = { "fort-worth", "Fort Worth, Texas", "ggscapes", "Cowtown as one fixed map: the bluff, the Trinity, downtown, the Stockyards, the museums. Best seen endless.", false, KNOBS, K_N, PLACES, 5, preset, make, false };
    GENS.push_back(d);
    NGEN = (int)GENS.size();
}
} // namespace fw
static bool isCity(int gen) { return !strcmp(GENS[gen].id, "fort-worth"); }
static int cityGen() {
    for (int i = 0; i < NGEN; i++)
        if (isCity(i)) return i;
    return 0;
}
