// world.h - ten maps of 5 km: land grown by ggscapes, with bases, roads, canyons, pits and a fallen cable worked into it, what stands about, what blocks a
// shot, and the walkers' maps that lead from anywhere to every control point. Angles: yaw 0 looks along +z and grows toward +x; seen from behind, +x is on
// the LEFT.
#pragma once
#include "sites.h"
#include <atomic>
#include <thread>

static inline vec3 aimDir(float yaw, float pitch) { return V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); }
static inline float aimYaw(vec3 d) { return atan2f(d.x, d.z); }
static inline Xf aimXf(vec3 p, float yaw, float pitch = 0, float roll = 0) { // a frame whose z looks along the aim
    vec3 z = aimDir(yaw, pitch), x = V(cosf(yaw), 0, -sinf(yaw)), y = cross(z, x);
    if (roll != 0) {
        vec3 a = x * cosf(roll) + y * sinf(roll);
        y = y * cosf(roll) - x * sinf(roll), x = a;
    }
    return { x, y, z, p };
}
static inline float flat(vec3 d) { return sqrtf(d.x * d.x + d.z * d.z); }

static const int CREWS = 3, MAPS = 10;
static const int SITES = 16; // at most, on one map
static const float SITE_R = 100;
// ---- where the maps lie: a triangle with a home in every corner. What a home has and what it looks like is that army's land
enum { MAP_HALDEN, MAP_VERDANT, MAP_ACCORD, MAP_1, MAP_2, MAP_3, MAP_4, MAP_5, MAP_6, MAP_CORE };
enum { D_HOME, D_CABLE, D_RAIL, D_CORE }; // the four designs: a home, the ring on the left, the ring on the right, the middle
struct MapDef {
    const char* name;
    const char* text;
    int land, design, orient; // orient: bits for mirrored x, mirrored z, x and z swapped
    float u, v;               // where it lies on the picture of the whole war
};
static const MapDef MAPDEF[MAPS] = {
    { "RED BASIN", "Home of the Halden Corps. Mesas, pits and dust.", LAND_DESERT, D_HOME, 0, .50f, .08f },
    { "GREENMOTHER", "Home of the Verdant Line. Rain and old trees.", LAND_FOREST, D_HOME, 1, .06f, .92f },
    { "WHITE SHELF", "Home of the North Accord. Snow and fog.", LAND_SNOW, D_HOME, 2, .94f, .92f },
    { "CABLEFALL", "The great cable came down across these canyons.", LAND_DESERT, D_CABLE, 5, .345f, .36f },
    { "RUSTLINE", "Rail yards at the foot of the mesas.", LAND_DESERT, D_RAIL, 3, .655f, .36f },
    { "MOSSGATE", "Cargo lies where the forest has grown over it.", LAND_FOREST, D_RAIL, 6, .20f, .64f },
    { "COLDHARBOR", "Hill towns under the broken cable.", LAND_SNOW, D_CABLE, 4, .80f, .64f },
    { "DEEPWOOD", "Canyons in the forest, and towns nobody lives in.", LAND_FOREST, D_CABLE, 2, .353f, .92f },
    { "ICEWORKS", "Trains, cranes and containers under snow.", LAND_SNOW, D_RAIL, 7, .647f, .92f },
    { "THE ASCENT", "What is left of the tower. Whoever holds it goes up.", LAND_ASH, D_CORE, 0, .50f, .64f },
};
static const signed char MAPLINK[18][2] = { { 0, 3 }, { 0, 4 }, { 3, 4 }, { 3, 5 }, { 3, 9 }, { 4, 9 }, { 4, 6 }, { 5, 9 }, { 9, 6 }, { 5, 1 }, { 5, 7 }, { 9, 7 }, { 9, 8 }, { 6, 8 }, { 6, 2 }, { 1, 7 }, { 7, 8 }, { 8, 2 } };
static inline bool mapsTouch(int a, int b) {
    for (const auto& l : MAPLINK)
        if ((l[0] == a && l[1] == b) || (l[0] == b && l[1] == a)) return true;
    return false;
}
static inline int basesOn(int map) { return map < 3 ? 8 : map == MAP_CORE ? 13 : 12; }

struct Site {
    const char* name;
    int kind, home; // home: the army that lands here, or -1 for a base that can be taken
    vec3 p;
    float yaw;
    std::vector<int> link;
    std::vector<vec3> pad, spawn;
    int beacon0, beacons;
    char label[32];
    std::vector<SiteGeo::Field> field; // the exits of its spawn room, and the room itself
    Box room;
    vec3 power, store, dock;
    bool lit;
    float drop_; // how far its ground was lowered: a canyon or a pit
};
struct Road {
    int a, b;
    float wide;
    std::vector<vec3> p; // every 16 m
};
struct Prop {
    int kind;
    vec3 p;
    float yaw, s, pitch = 0;
    int box = 0, blocks = 0;       // what stands in the way of it, in World::box
    float fall = 0, fallTo = 0;    // knocked over: 0..1, and to which side
};
enum { P_WRECK, P_TRAP, P_CABLE, P_POST, P_TOWER, P_KINDS }; // and from P_KINDS on: what comes from ggscapes, in the order of scapes.h
static const float CABLE_R = 13, CABLE_L = 42;

struct World {
    static const int HN = 1280, GRID = 320, NAV = 1280;
    static constexpr float CELL = 4.0f, HALF = HN * CELL / 2, GC = 16.0f, NC = 4.0f;
    int map = 0, sites = 0, bases = 0; // the bases come first, then the three landing camps
    std::vector<float> h;
    std::vector<vec3> color; // of the ground
    std::vector<Box> box;
    std::vector<std::vector<int>> grid;
    std::vector<Prop> prop;
    std::vector<std::vector<int>> propAt; // the props of every square of 64 m
    static const int PG = 80;
    std::vector<Road> road;
    std::vector<u8> bare;    // per corner of the land: nothing grows here, 2: a road
    Site site[SITES];
    std::vector<vec3> beacon;
    std::vector<int> beaconSite;
    std::vector<vec3> target;            // everything that ways lead to: first the beacons, then every site's power switch, then every site's dock
    int powerWay(int s) const { return (int)beacon.size() + s; }
    int dockWay(int s) const { return (int)beacon.size() + sites + s; }
    static const int FLANKS = 6; // places round every base from where an attack can begin, off the roads
    int flankWay(int s, int k) const { return (int)beacon.size() + 2 * sites + s * FLANKS + k; }
    std::vector<u8> flankOk; // can one get there at all?
    std::vector<int> free_;              // blocks that were taken away, to be used again
    int raise(const Box& b) { // a block that somebody builds while the war is on
        if (free_.empty()) { addBox(b); return (int)box.size() - 1; }
        const int id = free_.back();
        free_.pop_back(), box[id] = b;
        const float rx = fabsf(b.co) * b.h.x + fabsf(b.si) * b.h.z + 1.6f, rz = fabsf(b.si) * b.h.x + fabsf(b.co) * b.h.z + 1.6f;
        for (int j = gridAt(b.c.z - rz); j <= gridAt(b.c.z + rz); j++)
            for (int i = gridAt(b.c.x - rx); i <= gridAt(b.c.x + rx); i++) grid[(size_t)j * GRID + i].push_back(id);
        return id;
    }
    void fell(int id, bool again = true) { // and one that goes
        const Box b = box[id];
        const float rx = fabsf(b.co) * b.h.x + fabsf(b.si) * b.h.z + 1.6f, rz = fabsf(b.si) * b.h.x + fabsf(b.co) * b.h.z + 1.6f;
        for (int j = gridAt(b.c.z - rz); j <= gridAt(b.c.z + rz); j++)
            for (int i = gridAt(b.c.x - rx); i <= gridAt(b.c.x + rx); i++) {
                std::vector<int>& c = grid[(size_t)j * GRID + i];
                for (size_t k = 0; k < c.size(); k++) if (c[k] == id) { c.erase(c.begin() + k); break; }
            }
        box[id].h = V(0, 0, 0), box[id].c = V(0, -900, 0);
        if (again) free_.push_back(id);
    }
    bool crush(vec3 p, float rad, int* what = 0) { // something heavy drives over trees, cactuses and posts
        bool any = false;
        const int i0 = tmax(0, (int)((p.x - rad + HALF) / 64)), i1 = tmin(PG - 1, (int)((p.x + rad + HALF) / 64)), j0 = tmax(0, (int)((p.z - rad + HALF) / 64)), j1 = tmin(PG - 1, (int)((p.z + rad + HALF) / 64));
        for (int j = j0; j <= j1; j++)
            for (int i = i0; i <= i1; i++)
                for (int k : propAt[(size_t)j * PG + i]) {
                    Prop& q = prop[k];
                    if (q.s <= 0 || q.fall > 0 || q.blocks < 1 || flat(q.p - p) > rad) continue;
                    const int s = q.kind - P_KINDS;
                    if (q.kind != P_POST && (s < 0 || !(isTree(s) || isCactus(s)))) continue;
                    for (int b = q.box; b < q.box + q.blocks; b++) fell(b, false);
                    q.fall = .001f, q.fallTo = aimYaw(q.p - p), any = true, falling.push_back(k);
                    if (what) *what = s;
                }
        return any;
    }
    std::vector<int> falling;            // trees on their way down
    std::vector<u8> shut;                // cells a walker cannot enter
    std::vector<u8> gate;                // for every cell: which of its eight neighbors can be walked to
    std::vector<std::vector<u8>> way;    // for every beacon: which of eight ways to go from each cell

    static SiteGeo* geos() { // the sixteen layouts are the same on every map: made once
        static SiteGeo g[K_KINDS];
        static bool done = false;
        if (!done) {
            done = true;
            scapes().open();
            gang().run(K_KINDS, 1, [&](int k) { g[k].make(k, k + 1); });
        }
        return g;
    }
    static float vn(float x, float z, u32 seed) {
        int i = (int)floorf(x), j = (int)floorf(z);
        float u = x - i, v = z - j;
        u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
        auto H = [&](int a, int b) { return (hash2(a, b, seed) & 0xffff) / 65535.0f; };
        return lerpf(lerpf(H(i, j), H(i + 1, j), u), lerpf(H(i, j + 1), H(i + 1, j + 1), u), v);
    }
    static float fb(float x, float z, u32 s) { return vn(x, z, s) * .5f + vn(x * 2.1f, z * 2.1f, s + 1) * .27f + vn(x * 4.3f, z * 4.3f, s + 2) * .15f + vn(x * 8.7f, z * 8.7f, s + 3) * .08f; }
    static float seg(vec3 p, vec3 a, vec3 b) {
        vec3 d = b - a, q = p - a;
        d.y = q.y = 0;
        float t = clampf(dot(q, d) / tmax(dot(d, d), 1e-3f), 0, 1);
        return flat(q - d * t);
    }
    float heightAt(float x, float z) const {
        float u = clampf((x + HALF) / CELL, 0, HN - .001f), v = clampf((z + HALF) / CELL, 0, HN - .001f);
        int i = (int)u, j = (int)v;
        u -= i, v -= j;
        const float *a = &h[(size_t)j * (HN + 1) + i], *b = a + HN + 1;
        return u > v ? a[0] + (a[1] - a[0]) * u + (b[1] - a[1]) * v : a[0] + (b[1] - b[0]) * u + (b[0] - a[0]) * v;
    }
    vec3 normalAt(float x, float z) const {
        const float e = 2;
        return norm(V(heightAt(x - e, z) - heightAt(x + e, z), 2 * e, heightAt(x, z - e) - heightAt(x, z + e)));
    }
    static int cornerAt(float x) { return tmin(HN, tmax(0, (int)((x + HALF) / CELL + .5f))); }
    int bareAt(float x, float z) const { return bare[(size_t)cornerAt(z) * (HN + 1) + cornerAt(x)]; }
    static int gridAt(float x) { return tmin(GRID - 1, tmax(0, (int)((x + HALF) / GC))); }
    const std::vector<int>& cell(float x, float z) const { return grid[(size_t)gridAt(z) * GRID + gridAt(x)]; }
    void addBox(const Box& b) {
        int id = (int)box.size();
        box.push_back(b);
        float rx = fabsf(b.co) * b.h.x + fabsf(b.si) * b.h.z + 1.6f, rz = fabsf(b.si) * b.h.x + fabsf(b.co) * b.h.z + 1.6f;
        for (int j = gridAt(b.c.z - rz); j <= gridAt(b.c.z + rz); j++)
            for (int i = gridAt(b.c.x - rx); i <= gridAt(b.c.x + rx); i++) grid[(size_t)j * GRID + i].push_back(id);
    }
    void cut(size_t n) { // take away every block that was added after the first n
        if (box.size() <= n) return;
        for (size_t k = n; k < box.size(); k++) {
            const Box& b = box[k];
            float rx = fabsf(b.co) * b.h.x + fabsf(b.si) * b.h.z + 1.6f, rz = fabsf(b.si) * b.h.x + fabsf(b.co) * b.h.z + 1.6f;
            for (int j = gridAt(b.c.z - rz); j <= gridAt(b.c.z + rz); j++)
                for (int i = gridAt(b.c.x - rx); i <= gridAt(b.c.x + rx); i++) {
                    std::vector<int>& c = grid[(size_t)j * GRID + i];
                    while (!c.empty() && c.back() >= (int)n) c.pop_back();
                }
        }
        box.resize(n);
    }
    bool room(vec3 p, float rad, float y0, float y1) const { // is a body's space between these heights free of blocks and land?
        if (heightAt(p.x, p.z) > y0 + .3f) return false;
        for (int id : cell(p.x, p.z)) {
            const Box& b = box[id];
            if (b.c.y + b.h.y <= y0 || b.c.y - b.h.y >= y1) continue;
            const vec3 q = toBox(b, p - b.c);
            if (fabsf(q.x) < b.h.x + rad && fabsf(q.z) < b.h.z + rad) return false;
        }
        return true;
    }
    static vec3 toBox(const Box& b, vec3 d) { return V(d.x * b.co - d.z * b.si, d.y, d.x * b.si + d.z * b.co); }
    static vec3 fromBox(const Box& b, vec3 d) { return V(d.x * b.co + d.z * b.si, d.y, -d.x * b.si + d.z * b.co); }
    static bool inside(const Box& b, vec3 p, float more = 0) {
        const vec3 q = toBox(b, p - b.c);
        return fabsf(q.x) < b.h.x + more && fabsf(q.y) < b.h.y + more && fabsf(q.z) < b.h.z + more;
    }
    static bool hitBox(const Box& b, vec3 p, vec3 d, float& t, vec3& n) { // d is the whole way; t from 0 to 1
        vec3 o = toBox(b, p - b.c), q = toBox(b, d);
        float t0 = 0, t1 = t;
        int ax = -1;
        const float *O = &o.x, *Q = &q.x, *H = &b.h.x;
        for (int k = 0; k < 3; k++) {
            if (fabsf(Q[k]) < 1e-7f) {
                if (fabsf(O[k]) > H[k]) return false;
                continue;
            }
            float a = (-H[k] - O[k]) / Q[k], c = (H[k] - O[k]) / Q[k];
            if (a > c) std::swap(a, c);
            if (a > t0) t0 = a, ax = k;
            t1 = tmin(t1, c);
            if (t0 > t1) return false;
        }
        if (ax < 0) return false; // it began inside
        t = t0;
        vec3 l = V(0, 0, 0);
        (&l.x)[ax] = Q[ax] > 0 ? -1.0f : 1.0f;
        n = fromBox(b, l);
        return true;
    }
    // how far along d a shot from p gets: 1 when nothing is in the way
    float cast(vec3 p, vec3 d, vec3* nor = 0) const {
        float best = 1, L = len(d);
        vec3 n = V(0, 1, 0);
        if (L < 1e-5f) return 1;
        const int st = tmax(1, (int)ceilf(flat(d) / 7.0f));
        const std::vector<int>* was = 0;
        for (int i = 0; i <= st; i++) {
            float t = (float)i / st;
            if (t > best + 8 / tmax(L, 8.0f)) break;
            const std::vector<int>& c = cell(p.x + d.x * t, p.z + d.z * t);
            if (&c == was) continue;
            was = &c;
            for (int id : c) hitBox(box[id], p, d, best, n);
        }
        const int g = tmax(1, (int)ceilf(flat(d) / 3.0f));
        float t0 = 0, e0 = p.y - heightAt(p.x, p.z);
        for (int i = 1; i <= g; i++) {
            float t = (float)i / g;
            if (t0 > best) break;
            float e = p.y + d.y * t - heightAt(p.x + d.x * t, p.z + d.z * t);
            if (e < 0) {
                float k = lerpf(t0, t, e0 > 0 ? e0 / (e0 - e) : 0);
                if (k < best) best = k, n = normalAt(p.x + d.x * k, p.z + d.z * k);
                break;
            }
            t0 = t, e0 = e;
        }
        if (nor) *nor = n;
        return best;
    }
    bool clear(vec3 a, vec3 b) const { return cast(a, b - a) > .995f; }
    // the ground under a pair of feet: land, or the top of a block no higher than a step
    float floorAt(vec3 p, float rad, float step = .62f) const {
        float y = heightAt(p.x, p.z);
        for (int id : cell(p.x, p.z)) {
            const Box& b = box[id];
            float top = b.c.y + b.h.y;
            if (top <= y || top > p.y + step) continue;
            vec3 q = toBox(b, p - b.c);
            if (fabsf(q.x) < b.h.x + rad * .5f && fabsf(q.z) < b.h.z + rad * .5f) y = top;
        }
        return y;
    }
    // push a standing cylinder out of every block; returns whether it touched one
    bool shove(vec3& p, float rad, float tall, float step = .62f) const {
        bool any = false;
        for (int pass = 0; pass < 2; pass++)
            for (int id : cell(p.x, p.z)) {
                const Box& b = box[id];
                if (b.c.y + b.h.y <= p.y + step || b.c.y - b.h.y >= p.y + tall) continue;
                vec3 q = toBox(b, p - b.c);
                float dx = b.h.x + rad - fabsf(q.x), dz = b.h.z + rad - fabsf(q.z);
                if (dx <= 0 || dz <= 0) continue;
                if (dx < dz) q.x += q.x < 0 ? -dx : dx;
                else q.z += q.z < 0 ? -dz : dz;
                vec3 w = fromBox(b, V(q.x, 0, q.z));
                p.x = b.c.x + w.x, p.z = b.c.z + w.z;
                any = true;
            }
        const float m = HALF - 40;
        p.x = clampf(p.x, -m, m), p.z = clampf(p.z, -m, m);
        return any;
    }
    float ceilAt(vec3 p, float tall) const { // the lowest underside above a head
        float y = 1e9f;
        for (int id : cell(p.x, p.z)) {
            const Box& b = box[id];
            float under = b.c.y - b.h.y;
            if (under < p.y + tall * .6f || under > y) continue;
            vec3 q = toBox(b, p - b.c);
            if (fabsf(q.x) < b.h.x + .2f && fabsf(q.z) < b.h.z + .2f) y = under;
        }
        return y;
    }

    static int navAt(float x) { return tmin(NAV - 1, tmax(0, (int)((x + HALF) / NC))); }
    static vec3 navMid(int i, int j) { return V((i + .5f) * NC - HALF, 0, (j + .5f) * NC - HALF); }
    bool closed(vec3 p) const { return shut[(size_t)navAt(p.z) * NAV + navAt(p.x)] != 0; }
    static int dx(int k) { static const int D[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }; return D[k]; }
    static int dz(int k) { static const int D[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }; return D[k]; }
    bool solidAt(float x, float z, float room) const { // does a wall stand within `room` of here, at the height of a body?
        const std::vector<int>& c = cell(x, z);
        if (c.empty()) return false;
        const vec3 p = V(x, heightAt(x, z), z);
        for (int id : c) {
            const Box& b = box[id];
            if (b.floor || b.c.y + b.h.y < p.y + .45f || b.c.y - b.h.y > p.y + 2.3f) continue; // on a slope a low top is a wall from below
            vec3 q = toBox(b, p - b.c);
            if (fabsf(q.x) < b.h.x + room && fabsf(q.z) < b.h.z + room) return true;
        }
        return false;
    }
    bool lane(vec3 a, vec3 b, float wide = .40f) const { // can a body walk straight from a to b? Thin walls fall between the cells, so look every half meter
        const int n = tmax(1, (int)ceilf(flat(b - a) / .5f));
        for (int i = 1; i <= n; i++) {
            vec3 m = mix(a, b, (float)i / n);
            if (solidAt(m.x, m.z, wide)) return false;
        }
        return true;
    }
    void makeShut() {
        shut.assign((size_t)NAV * NAV, 0), gate.assign((size_t)NAV * NAV, 0);
        gang().run(NAV, 8, [&](int j) {
            for (int i = 0; i < NAV; i++) {
                vec3 p = navMid(i, j);
                p.y = heightAt(p.x, p.z);
                shut[(size_t)j * NAV + i] = i < 12 || j < 12 || i > NAV - 13 || j > NAV - 13 || normalAt(p.x, p.z).y < .74f || solidAt(p.x, p.z, .7f);
            }
        });
        gang().run(NAV, 8, [&](int j) {
            for (int i = 0; i < NAV; i++) {
                if (shut[(size_t)j * NAV + i]) continue;
                const vec3 a = navMid(i, j);
                for (int k = 0; k < 8; k++) {
                    int x = i + dx(k), z = j + dz(k);
                    if (x < 0 || z < 0 || x >= NAV || z >= NAV || shut[(size_t)z * NAV + x]) continue;
                    const vec3 b = navMid(x, z);
                    bool steep = false;
                    for (float t : { .25f, .5f, .75f }) {
                        vec3 m = mix(a, b, t);
                        steep = steep || normalAt(m.x, m.z).y < .68f;
                    }
                    if (!steep && ((cell(a.x, a.z).empty() && cell(b.x, b.z).empty()) || (lane(a, b) && lane(b, a)))) gate[(size_t)j * NAV + i] |= 1 << k;
                }
            }
        });
    }
    void flow(int b, int far_ = 1 << 29, bool wild = false) { // outward from the beacon, ring by ring. Roads are quicker; the wild ways keep off them
        std::vector<u8>& w = way[b];
        w.assign((size_t)NAV * NAV, 255);
        std::vector<int> cost((size_t)NAV * NAV, 1 << 30);
        std::vector<std::vector<int>> ring(64);
        int at = navAt(target[b].z) * NAV + navAt(target[b].x);
        cost[at] = 0;
        ring[0].push_back(at);
        size_t left = 1;
        std::vector<int> now;
        for (int c = 0; left; c++) {
            now.clear(), now.swap(ring[c & 63]);
            left -= now.size();
            for (int a : now) {
                if (cost[a] != c) continue;
                const int i = a % NAV, j = a / NAV;
                for (int k = 0; k < 8; k++) {
                    if (!(gate[a] >> k & 1)) continue;
                    const int x = i + dx(k), z = j + dz(k), q = z * NAV + x;
                    if ((k & 1) && (shut[j * NAV + x] || shut[z * NAV + i])) continue;
                    const int n = c + (k & 1 ? 14 : 10) + (!wild ? tight[q] : tight[q] >= 5 ? tight[q] - 5 : tight[q] + 5);
                    if (n >= cost[q] || n > far_) continue;
                    cost[q] = n;
                    w[q] = (u8)((k + 4) & 7);
                    ring[n & 63].push_back(q);
                    left++;
                }
            }
        }
    }
    std::vector<u8> tight; // what a cell costs more: walls beside it, rough ground
    // is every cell the line touches open? Exactly, not in steps: a shut cell clipped at its corner sends a walker back and forth for ever
    bool openLine(vec3 a, vec3 b) const {
        int i = navAt(a.x), j = navAt(a.z);
        const int ei = navAt(b.x), ej = navAt(b.z), si = b.x > a.x ? 1 : -1, sj = b.z > a.z ? 1 : -1;
        const float lx = tmax(fabsf(b.x - a.x), 1e-5f), lz = tmax(fabsf(b.z - a.z), 1e-5f);
        float tx = fabsf((i + (si > 0)) * NC - HALF - a.x) / lx, tz = fabsf((j + (sj > 0)) * NC - HALF - a.z) / lz;
        for (int n = 0; n < 64 && (i != ei || j != ej); n++) {
            if (j == ej || (i != ei && tx < tz)) i += si, tx += NC / lx;
            else j += sj, tz += NC / lz;
            if (i < 0 || j < 0 || i >= NAV || j >= NAV || shut[(size_t)j * NAV + i]) return false;
        }
        return true;
    }
    // where to walk next to reach beacon b: a few cells ahead, so nobody hugs the grid
    vec3 toward(vec3 p, int b, int ahead = 4) const {
        int i = navAt(p.x), j = navAt(p.z);
        const std::vector<u8>& w = way[b];
        if (w[(size_t)j * NAV + i] == 255) { // off the map: find the nearest cell that knows
            for (int strict = 1; strict >= 0; strict--) // pressed against a rock no line is clear: then just the nearest one
                for (int r = strict ? 0 : 1; r < 7; r++) {
                    float best = 1e9f;
                    vec3 to = p;
                    for (int z = j - r; z <= j + r; z++) // the whole ring, not only its eight corners: a spawn room is left through its door
                        for (int x = i - r; x <= i + r; x += abs(z - j) == r ? 1 : tmax(1, 2 * r)) {
                            if (x < 0 || z < 0 || x >= NAV || z >= NAV || w[(size_t)z * NAV + x] == 255) continue;
                            const vec3 m = navMid(x, z);
                            const float l = flat(m - p);
                            if (l < best && (!strict || lane(p, m))) best = l, to = m;
                        }
                    if (best < 1e8f) return to;
                }
            return target[b];
        }
        vec3 last = navMid(i, j);
        {   // where the next cell is hidden behind a corner, go to the middle of this one first
            u8 k = w[(size_t)j * NAV + i];
            const vec3 next = navMid(i + dx(k), j + dz(k));
            if (flat(last - p) > (ahead > 4 ? 3.0f : .8f) && !lane(p, next, ahead > 4 ? .40f : .34f)) { // .34: somebody who leans on a wall may walk along it
                if (ahead <= 4) // or to any place on the line between the two: a crowd in a doorway cannot all stand in one middle
                    for (float t : { .75f, .5f, .25f }) {
                        const vec3 on = mix(last, next, t);
                        if (flat(on - p) < .7f) return next; // already on that line
                        if (lane(p, on, .34f)) return on;
                    }
                return last;
            }
        }
        for (int n = 0; n < ahead; n++) {
            u8 k = w[(size_t)j * NAV + i];
            if (k == 255) return target[b];
            i += dx(k), j += dz(k);
            vec3 q = navMid(i, j);
            // never cut a corner: the straight line has to be open as well
            if (n >= (ahead > 4 ? 2 : 1) && (!openLine(p, q) || !lane(p, q, ahead > 4 ? 2.1f : .40f))) break; // what rolls cannot turn on the spot: never closer than two cells
            last = q;
        }
        return last;
    }

    bool freed(vec3& p, int b) const { // somebody is wedged in: a spot a few cells further along the way
        int i = navAt(p.x), j = navAt(p.z);
        const std::vector<u8>& w = way[b];
        for (int r = 0; r < 4; r++)
            for (int k = 0; k < (r ? 8 : 1); k++) {
                int x = i + dx(k) * r, z = j + dz(k) * r;
                if (x < 0 || z < 0 || x >= NAV || z >= NAV || w[(size_t)z * NAV + x] == 255) continue;
                for (int n = 0; n < 3; n++) {
                    u8 q = w[(size_t)z * NAV + x];
                    if (q == 255) break;
                    x += dx(q), z += dz(q);
                }
                p = navMid(x, z), p.y = heightAt(p.x, p.z);
                return true;
            }
        return false;
    }

    // ---- making a map
    void plan() {
        static const char* const WORD[48] = { "HARROW", "NIGHTJAR", "WIDOW", "GULLET", "TALLOW", "SUMMIT", "MERIDIAN", "COLDWATER", "STUBBS", "KESTREL", "LONGFALL", "ORRIN", "BASALT", "VESPER", "CINDER", "HOLLIN", "MARROW", "TARN", "QUILLON", "FERRO", "ASHLAR", "BRACKEN", "DUNMORE", "ESKER", "GANTRY", "HALYARD", "IRONSIDE", "JUNIPER", "KNOLL", "LOWRY", "MIREK", "NORTHWAY", "OXBOW", "PALISADE", "QUARREL", "RAVEN", "SALLOW", "THORNE", "UMBER", "VARGAS", "WICKET", "YARROW", "ZENITH", "ALDER", "BULWARK", "CORSAIR", "DREY", "ELMSTEAD" };
        const int design = MAPDEF[map].design;
        sites = bases = 0;
        auto put = [&](int kind, float x, float z, int home = -1, float drop_ = 0) {
            Site& s = site[sites];
            s = Site();
            s.kind = kind, s.home = home, s.p = V(roundf(x / 4) * 4, 0, roundf(z / 4) * 4), s.drop_ = drop_;
            const float a = kind == K_HOME ? 0 : aimYaw(-s.p); // the spawn room lies away from the middle
            s.yaw = roundf(a / (PI / 2)) * (PI / 2);
            if (kind == K_PLUG) snprintf(s.label, sizeof s.label, "THE CORE");
            else if (kind == K_HOME) snprintf(s.label, sizeof s.label, "FORT %s", map == MAP_HALDEN ? "HALDEN" : map == MAP_VERDANT ? "VERDANT" : "ACCORD");
            else if (kind == K_CAMP) snprintf(s.label, sizeof s.label, "%s LANDING", home == 0 ? "HALDEN" : home == 1 ? "VERDANT" : "ACCORD");
            else snprintf(s.label, sizeof s.label, "%s %s", WORD[(map * 11 + sites * 5) % 48], KINDNAME[kind]);
            s.name = s.label;
            sites++;
        };
        auto at = [&](int kind, float r, float deg, int home = -1, float drop_ = 0) { put(kind, sinf(deg * PI / 180) * r, cosf(deg * PI / 180) * r, home, drop_); };
        if (design == D_HOME) {
            put(K_HOME, 0, -1560);
            put(K_LAUNCH, -700, -780), put(K_LAUNCH, 700, -780);
            put(K_FACTORY, -1300, 180), put(K_PUMP, 0, 160), put(K_FACTORY, 1300, 180);
            put(K_MINE, -680, 1120, -1, 20), put(K_MINE, 680, 1120, -1, 20);
            bases = sites;
            for (int k = 0, n = 0; k < 3; k++) {
                if (k == map) put(K_CAMP, 0, -2280, k); // behind the fortress
                else put(K_CAMP, n++ ? 1640.0f : -1640.0f, 1980, k);
            }
        } else if (design == D_CORE) {
            put(K_PLUG, 0, 0);
            static const int IN_[6] = { K_BUNKER, K_LIGHT, K_BUNKER, K_WRECK, K_BUNKER, K_PUMP }, OUT_[6] = { K_BUNKER, K_PLAIN, K_TOWN, K_BUNKER, K_CARGO, K_PLAIN };
            for (int i = 0; i < 6; i++) at(IN_[i], 900, 30 + 60.0f * i);
            for (int i = 0; i < 6; i++) at(OUT_[i], 1760, 30 + 60.0f * i);
            bases = sites;
            for (int k = 0; k < 3; k++) at(K_CAMP, 2300, k == 0 ? 0 : k == 1 ? 240.0f : 120.0f, k);
        } else { // twelve bases on a net of triangles
            static const int A[12] = { K_CABLE, K_TOWN, K_LIGHT, K_CABLE, K_TOWN, K_BUNKER, K_CABLE, K_CABLE, K_TOWN, K_TOWN, K_WRECK, K_CABLE };
            static const int B[12] = { K_CARGO, K_RAIL, K_PLAIN, K_YARD, K_RAIL, K_PLAIN, K_YARD, K_YARD, K_PLAIN, K_RAIL, K_YARD, K_PLAIN };
            const int* K = design == D_CABLE ? A : B;
            auto low = [&](int i) { return design == D_CABLE && (i == 2 || i == 5 || i == 10) ? 34.0f : 0.0f; }; // the three in the canyons
            const float turn = map * 37.0f;
            for (int i = 0; i < 3; i++) at(K[i], 700, turn + 60 + 120.0f * i, -1, low(i));
            for (int i = 0; i < 3; i++) at(K[3 + i], 1390, turn + 120.0f * i, -1, low(3 + i));
            for (int i = 0; i < 6; i++) at(K[6 + i], 1840, turn + 120.0f * (i / 2) + (i & 1 ? 79.1f : 40.9f), -1, low(6 + i));
            bases = sites;
            for (int k = 0; k < 3; k++) { // every army lands on the side it comes from
                int best = 0;
                float b = 1e9f;
                const float u = MAPDEF[k].u - MAPDEF[map].u, v = MAPDEF[k].v - MAPDEF[map].v;
                const vec3 from = norm(V(-u, 0, -v)) * 2300; // on the map +x is left and +z is up
                for (int i = 0; i < 3; i++) {
                    bool used = false;
                    for (int j = bases; j < sites; j++) used = used || flat(site[j].p - V(sinf((turn + 120.0f * i) * PI / 180), 0, cosf((turn + 120.0f * i) * PI / 180)) * 2290) < 50;
                    const float d = flat(V(sinf((turn + 120.0f * i) * PI / 180), 0, cosf((turn + 120.0f * i) * PI / 180)) * 2290 - from);
                    if (!used && d < b) b = d, best = i;
                }
                at(K_CAMP, 2290, turn + 120.0f * best, k);
            }
        }
        // neighbors: whatever is near and has nobody between
        for (int i = 0; i < sites; i++)
            for (int k = i + 1; k < sites; k++) {
                if (site[i].home >= 0 && site[k].home >= 0) continue;
                const float d = flat(site[i].p - site[k].p);
                if (d > 1720) continue;
                bool between = false;
                for (int m = 0; m < sites; m++)
                    if (m != i && m != k && tmax(flat(site[m].p - site[i].p), flat(site[m].p - site[k].p)) < d * .90f) between = true;
                if (!between) site[i].link.push_back(k), site[k].link.push_back(i);
            }
    }
    void grow() { // the land as ggscapes made it, then bases, canyons and pits, then the roads
        const MapDef& M = MAPDEF[map];
        int n, m;
        std::vector<float> H;
        std::vector<vec3> C;
        scapes().land(M.land, n, H, m, C);
        const int N = HN + 1;
        h.resize((size_t)N * N), color.resize(h.size()), bare.assign(h.size(), 0);
        gang().run(N, 16, [&](int j) {
            for (int i = 0; i < N; i++) {
                int x = M.orient & 1 ? HN - i : i, z = M.orient & 2 ? HN - j : j;
                if (M.orient & 4) std::swap(x, z);
                h[(size_t)j * N + i] = H[(size_t)z * n + x];
                const int a = x / 2, b = z / 2, a1 = tmin(m - 1, a + (x & 1)), b1 = tmin(m - 1, b + (z & 1));
                color[(size_t)j * N + i] = (C[(size_t)b * m + a] + C[(size_t)b * m + a1] + C[(size_t)b1 * m + a] + C[(size_t)b1 * m + a1]) * .25f;
            }
        });
        // where the bases lie: as high as the land is there, in the middle of what it does
        for (int i = 0; i < sites; i++) {
            Site& s = site[i];
            std::vector<float> y;
            for (int a = -6; a <= 6; a++)
                for (int b = -6; b <= 6; b++) y.push_back(heightAt(s.p.x + a * 15, s.p.z + b * 15));
            std::nth_element(y.begin(), y.begin() + y.size() / 2, y.end());
            s.p.y = y[y.size() / 2] - s.drop_;
        }
        for (int i = 0; i < sites; i++) {
            const Site& s = site[i];
            const bool pit = s.kind == K_MINE;
            const float far_ = pit ? 230.0f : s.drop_ > 0 ? 150.0f : 210.0f;
            const int c = (int)(far_ / CELL) + 1, x0 = cornerAt(s.p.x), z0 = cornerAt(s.p.z);
            for (int z = tmax(0, z0 - c); z <= tmin(HN, z0 + c); z++)
                for (int x = tmax(0, x0 - c); x <= tmin(HN, x0 + c); x++) {
                    const vec3 p = V(x * CELL - HALF, 0, z * CELL - HALF);
                    const float d = flat(p - s.p);
                    float& y = h[(size_t)z * N + x];
                    if (d < SITE_R + 5) bare[(size_t)z * N + x] = 1;
                    if (pit && d > SITE_R + 4) { // terraces
                        const float t = (d - SITE_R - 4) / 17, k = floorf(t), up = s.p.y + (k + smooth(.55f, .95f, t - k)) * 5.5f;
                        y = lerpf(tmin(y, up), y, smooth(190, 230, d));
                        if (d < 190 && y < s.p.y) y = lerpf(s.p.y, y, smooth(SITE_R + 4, 190, d));
                        if (d < 190) color[(size_t)z * N + x] = color[(size_t)z * N + x] * (.62f + .25f * smooth(.5f, .9f, t - k));
                    } else y = lerpf(s.p.y, y, smooth(SITE_R + 4, far_, d));
                    if (s.home < 0 || true) { // worn ground
                        const float worn = smooth(SITE_R + 20, SITE_R - 25, d) * (.55f + .35f * vn(p.x / 13, p.z / 13, 9));
                        color[(size_t)z * N + x] = mix(color[(size_t)z * N + x], M.land == LAND_SNOW ? V(.33f, .33f, .335f) : M.land == LAND_FOREST ? V(.15f, .13f, .095f) : M.land == LAND_ASH ? V(.09f, .085f, .08f) : V(.30f, .22f, .15f), worn);
                    }
                }
        }
        if (M.land == LAND_ASH) { // a battlefield before you ever came
            u32 r = 99;
            for (int i = 0; i < 1500; i++) {
                const vec3 p = V(rnd01(r) * 2 - 1, 0, rnd01(r) * 2 - 1) * 2350;
                const float R = 5 + 22 * rnd01(r) * rnd01(r) * rnd01(r);
                bool no = false;
                for (int k = 0; k < sites; k++) no = no || flat(p - site[k].p) < SITE_R + 12 + R * 1.5f;
                if (no) continue;
                const int c = (int)(R * 1.6f / CELL) + 1, x0 = cornerAt(p.x), z0 = cornerAt(p.z);
                for (int z = tmax(0, z0 - c); z <= tmin(HN, z0 + c); z++)
                    for (int x = tmax(0, x0 - c); x <= tmin(HN, x0 + c); x++) {
                        const float d = flat(V(x * CELL - HALF, 0, z * CELL - HALF) - p) / R;
                        if (d > 1.6f) continue;
                        h[(size_t)z * N + x] += d < 1 ? -R * .30f * (1 - d * d) + R * .07f * d * d : R * .07f * smooth(1.6f, 1, d);
                        color[(size_t)z * N + x] = color[(size_t)z * N + x] * (1 - .35f * smooth(1.2f, .3f, d));
                    }
            }
        }
        roads();
    }
    void roads() {
        const int N = HN + 1;
        road.clear();
        for (int i = 0; i < sites; i++)
            for (int k : site[i].link) {
                if (k < i) continue;
                Road r;
                const vec3 a = site[i].p, b = site[k].p, d = norm(V(b.x - a.x, 0, b.z - a.z)), side = V(d.z, 0, -d.x);
                const float L = flat(b - a), bow = ((hash2(i, k, 5 + map) & 255) / 127.5f - 1) * 90, wave = ((hash2(i, k, 6 + map) & 255) / 127.5f - 1) * 45;
                const int c = (int)(L / 16);
                r.a = i, r.b = k, r.wide = MAPDEF[map].design == D_CABLE && (site[i].drop_ > 0 || site[k].drop_ > 0) ? 26.0f : 7.0f;
                for (int q = 0; q <= c; q++) {
                    const float t = (float)q / c, in = smooth(SITE_R / L, .5f, t) * smooth(1 - SITE_R / L, .5f, t);
                    vec3 p = mix(a, b, t) + side * ((bow * in + wave * sinf(t * 2 * PI)) * tmin(1.0f, in * 3));
                    p.y = heightAt(p.x, p.z);
                    r.p.push_back(p);
                }
                const float grade = .15f, near_ = SITE_R + 12; // never steeper than this
                std::vector<float> y(c + 1);
                auto bound = [&] {
                    for (int q = 0; q <= c; q++) {
                        const float sa = tmax(0.0f, q * L / c - near_), sb = tmax(0.0f, L - q * L / c - near_), all = L - 2 * near_, g = tmax(grade, fabsf(a.y - b.y) / all);
                        y[q] = clampf(y[q], tmax(a.y - g * sa, b.y - g * sb), tmin(a.y + g * sa, b.y + g * sb));
                    }
                };
                for (int q = 0; q <= c; q++) y[q] = r.p[q].y;
                for (int pass = 0; pass < 60; pass++) {
                    bound();
                    std::vector<float> o = y;
                    for (int q = 1; q < c; q++) y[q] = (o[q - 1] + o[q] * 2 + o[q + 1]) / 4;
                }
                bound();
                for (int q = 0; q <= c; q++) r.p[q].y = y[q];
                road.push_back(r);
            }
        std::vector<float> dist(h.size(), 1e9f), want(h.size(), 0), broad(h.size(), 7);
        for (const Road& r : road)
            for (size_t q = 0; q + 1 < r.p.size(); q++) {
                const vec3 a = r.p[q], b = r.p[q + 1], d = V(b.x - a.x, 0, b.z - a.z);
                const float R = r.wide + 115;
                for (int z = cornerAt(tmin(a.z, b.z) - R); z <= cornerAt(tmax(a.z, b.z) + R); z++)
                    for (int x = cornerAt(tmin(a.x, b.x) - R); x <= cornerAt(tmax(a.x, b.x) + R); x++) {
                        const vec3 p = V(x * CELL - HALF - a.x, 0, z * CELL - HALF - a.z);
                        const float t = clampf(dot(p, d) / dot(d, d), 0, 1), l = flat(p - d * t) - r.wide;
                        const size_t k = (size_t)z * N + x;
                        if (l < dist[k]) dist[k] = l, want[k] = lerpf(a.y, b.y, t), broad[k] = r.wide;
                    }
            }
        const int land = MAPDEF[map].land;
        gang().run(N, 16, [&](int z) {
            for (int x = 0; x < N; x++) {
                const size_t k = (size_t)z * N + x;
                if (dist[k] > 1e8f) continue;
                const vec3 p = V(x * CELL - HALF, 0, z * CELL - HALF);
                float own = 1e9f;
                for (int i = 0; i < sites; i++) own = tmin(own, flat(p - site[i].p));
                const float high = fabsf(h[k] - want[k]), l = dist[k] + (broad[k] > 20 ? (vn(p.x / 30, p.z / 30, 3) - .5f) * 22 : 0);
                if (own > SITE_R) h[k] = lerpf(want[k], h[k], smooth(1, 6 + clampf(high * (broad[k] > 20 ? .8f : 2.0f), 8, 105), l));
                const float mid = dist[k] + broad[k];
                if (own > SITE_R - 30 && mid < 12) {
                    const float on = smooth(8.5f, 4, mid) * (.80f + .2f * vn(p.x / 5, p.z / 5, 4));
                    color[k] = mix(color[k], land == LAND_SNOW ? V(.20f, .20f, .21f) : land == LAND_FOREST ? V(.13f, .11f, .08f) : land == LAND_ASH ? V(.13f, .125f, .12f) : V(.36f, .25f, .16f), on);
                    bare[k] = mid < 8 ? 2 : tmax(bare[k], (u8)1);
                }
            }
        });
    }
    void stand(int s, vec3 p, float yaw, float k) { // something from ggscapes, and what one bumps into of it
        prop.push_back({ P_KINDS + s, p, yaw, k, 0, (int)box.size(), (int)scapes().lump[s].size() });
        const float co = cosf(yaw), si = sinf(yaw);
        for (const auto& l : scapes().lump[s]) addBox({ p + V(l.c.x * co + l.c.z * si, l.c.y, -l.c.x * si + l.c.z * co) * k, l.h * k, yaw, co, si, false });
    }
    void nature() {
        const int land = MAPDEF[map].land;
        struct Kind { int s; float share, grove, steep, lo, hi, apart; }; // grove: 0 anywhere .. 1 only in woods; steep: the least the ground may point up
        static const std::vector<Kind> K[LANDS] = {
            { { S_saguaro, 1.6f, .3f, .86f, .8f, 1.25f, 9 }, { S_saguaro2, 1.3f, .3f, .86f, .8f, 1.25f, 9 }, { S_ocotillo, 1.5f, .2f, .84f, .8f, 1.2f, 8 }, { S_joshua, 1.6f, .7f, .86f, .8f, 1.3f, 9 }, { S_acacia, 1.5f, 1, .90f, .8f, 1.2f, 15 }, { S_tower, .05f, 0, .90f, .8f, 1.2f, 90 }, { S_tower2, .05f, 0, .90f, .8f, 1.2f, 90 }, { S_balance, .07f, 0, .90f, .8f, 1.3f, 60 }, { S_redrock, 1.1f, 0, .76f, .6f, 1.7f, 12 } },
            { { S_oak, 2.0f, .9f, .86f, .8f, 1.2f, 11 }, { S_oak2, 1.7f, .9f, .86f, .8f, 1.2f, 11 }, { S_birch, 2.0f, 1, .84f, .8f, 1.2f, 6.5f }, { S_pine, 3.4f, .8f, .80f, .8f, 1.3f, 6.5f }, { S_poplar, .5f, .3f, .90f, .8f, 1.2f, 7 }, { S_treefern, .8f, 1, .84f, .8f, 1.2f, 6 }, { S_log, .35f, .8f, .88f, .9f, 1.1f, 9 }, { S_mossrock, 1.0f, .1f, .76f, .6f, 1.9f, 9 } },
            { { S_spruce, 3.6f, 1, .80f, .8f, 1.3f, 6.5f }, { S_spruce2, 3.0f, 1, .80f, .8f, 1.3f, 6.5f }, { S_fir, 2.6f, .9f, .80f, .8f, 1.25f, 7 }, { S_larch, 1.6f, .7f, .84f, .8f, 1.2f, 8 }, { S_slate, 1.2f, 0, .74f, .6f, 1.8f, 11 }, { S_standing, .25f, 0, .88f, .8f, 1.3f, 30 } },
            { { S_burnt, 2.0f, .8f, .84f, .8f, 1.2f, 8 }, { S_dead, 1.8f, .6f, .84f, .8f, 1.2f, 9 }, { S_granite, 1.6f, 0, .74f, .6f, 1.9f, 11 }, { S_granite2, 1.4f, 0, .74f, .6f, 1.9f, 11 }, { S_bombed, .05f, 0, .94f, 1, 1, 70 }, { S_carwreck, .16f, 0, .92f, 1, 1, 40 } },
        };
        static const int MANY[LANDS] = { 5200, 15000, 13000, 5600 };
        const std::vector<Kind>& T = K[land];
        float all = 0;
        for (const Kind& k : T) all += k.share;
        static const int OG = 512; // squares of 10 m, to keep them apart
        std::vector<std::vector<int>> by((size_t)OG * OG);
        u32 r = 4242 + map * 77;
        const size_t from = prop.size();
        for (int tries = 0; tries < MANY[land] * 9 && (int)(prop.size() - from) < MANY[land]; tries++) {
            const vec3 q = V((rnd01(r) * 2 - 1) * 2500, 0, (rnd01(r) * 2 - 1) * 2500);
            float pick = rnd01(r) * all;
            size_t t = 0;
            while (t + 1 < T.size() && (pick -= T[t].share) > 0) t++;
            const Kind& k = T[t];
            const float wood = smooth(.42f, .60f, fb(q.x / 260 + 7, q.z / 260, 141 + land)), up = normalAt(q.x, q.z).y, g = k.grove > 0 ? lerpf(.5f, wood, k.grove) : .5f, say = rnd01(r), yaw = rnd01(r) * 2 * PI, size = lerpf(k.lo, k.hi, rnd01(r));
            if (say > g || up < k.steep || (isTree(k.s) && up < .8f)) continue;
            const float foot = isRock(k.s) ? scapes().hi[k.s].x * size + 2 : 2.5f;
            bool no = bareAt(q.x, q.z) != 0;
            for (int i = 0; i < 8 && !no; i++) no = bareAt(q.x + cosf(i * PI / 4) * foot, q.z + sinf(i * PI / 4) * foot) != 0;
            const int cx = (int)((q.x + HALF) / 10), cz = (int)((q.z + HALF) / 10), c = tmin(3, (int)(k.apart / 10) + 1);
            for (int j = tmax(0, cz - c); j <= tmin(OG - 1, cz + c) && !no; j++)
                for (int i = tmax(0, cx - c); i <= tmin(OG - 1, cx + c) && !no; i++)
                    for (int e : by[(size_t)j * OG + i]) no = no || flat(prop[e].p - q) < k.apart * (.55f + .45f * (prop[e].kind == P_KINDS + k.s)) * size;
            if (no) continue;
            by[(size_t)cz * OG + cx].push_back((int)prop.size());
            const float sink = isRock(k.s) ? .25f * size : isTree(k.s) ? .12f : .05f;
            stand(k.s, V(q.x, heightAt(q.x, q.z) - sink, q.z), yaw, size);
        }
        if (land == LAND_ASH || MAPDEF[map].design != D_HOME) // what earlier battles left behind
            for (int i = 0; i < (land == LAND_ASH ? 420 : 130); i++) {
                const vec3 q = V((rnd01(r) * 2 - 1) * 2300, 0, (rnd01(r) * 2 - 1) * 2300);
                const int kind = rnd01(r) < .3f ? P_WRECK : P_TRAP;
                if (bareAt(q.x, q.z) || normalAt(q.x, q.z).y < .93f || solidAt(q.x, q.z, 5)) continue;
                own(kind, V(q.x, heightAt(q.x, q.z), q.z), rnd01(r) * 2 * PI);
            }
    }
    void own(int kind, vec3 p, float yaw) {
        prop.push_back({ kind, p, yaw, 1, 0, (int)box.size(), kind == P_WRECK ? 2 : 1 });
        auto block = [&](vec3 c, vec3 s, float turn) { addBox({ p + V(c.x * cosf(yaw) + c.z * sinf(yaw), c.y, -c.x * sinf(yaw) + c.z * cosf(yaw)), s * .5f, yaw + turn, cosf(yaw + turn), sinf(yaw + turn), false }); };
        if (kind == P_WRECK) block(V(0, .3f, 0), V(3.6f, 2.2f, 6.2f), 0), block(V(.35f, 1.6f, -.45f), V(2.2f, 1.5f, 2.8f), .7f);
        if (kind == P_TRAP) block(V(0, .6f, .3f), V(7.2f, 2.4f, 2.4f), 0);
        if (kind == P_POST) block(V(0, .5f, 0), V(.2f, 1.4f, .2f), 0);
    }
    void roadside() { // posts that shine back at you, and lamps near the bases
        for (const Road& r : road)
            for (size_t q = 7; q + 7 < r.p.size(); q += 2) {
                const vec3 d = norm(V(r.p[q + 1].x - r.p[q].x, 0, r.p[q + 1].z - r.p[q].z));
                const float s = q / 2 & 1 ? 1.0f : -1.0f;
                vec3 p = r.p[q] + V(d.z, 0, -d.x) * (s * 8.6f);
                p.y = heightAt(p.x, p.z);
                if (!solidAt(p.x, p.z, 1)) own(P_POST, p, aimYaw(d));
            }
    }
    void cable() { // it once held the tower, and fell across three maps. It lies in pieces: every road goes through a gap
        std::vector<vec3> k;
        auto by = [&](int i, float off) { // past this base, not over it
            const vec3 p = site[i].p, d = norm(V(p.z, 0, -p.x));
            return p + d * off;
        };
        const vec3 e0 = norm(V(site[9].p.x, 0, site[9].p.z)) * 2950, e1 = norm(V(site[11].p.x, 0, site[11].p.z)) * 2950;
        k = { e0 * 1.1f, e0, by(7, 190), by(3, 150), by(0, 150), by(0, 150) + V(site[0].p.z, 0, -site[0].p.x) * .5f };
        lay(k);
        k = { e1 * 1.1f, e1, by(11, 190), by(6, -200), by(6, -200) * 1.4f };
        lay(k);
    }
    void lay(const std::vector<vec3>& k) {
        std::vector<vec3> path;
        for (size_t i = 0; i + 1 < k.size(); i++) {
            const vec3 a = k[i ? i - 1 : 0], b = k[i], c = k[i + 1], d = k[tmin(k.size() - 1, i + 2)];
            for (int s = 0; s < 64; s++) {
                const float t = s / 64.0f;
                path.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5f);
            }
        }
        vec3 at = path[0];
        for (const vec3& q : path) {
            if (flat(q - at) < CABLE_L) continue;
            const vec3 d = norm(V(q.x - at.x, 0, q.z - at.z)), to = at + d * CABLE_L, mid = (at + to) * .5f;
            const vec3 a = at;
            at = to;
            if (fabsf(mid.x) > HALF - 30 || fabsf(mid.z) > HALF - 30) continue;
            bool gap = false;
            for (int i = 0; i < sites; i++) gap = gap || flat(mid - site[i].p) < SITE_R + 48;
            for (const Road& r : road)
                for (size_t i = 0; i + 1 < r.p.size() && !gap; i++) gap = seg(mid, r.p[i], r.p[i + 1]) < r.wide + 32;
            if (gap) continue;
            const float y0 = heightAt(a.x, a.z), y1 = heightAt(to.x, to.z), yaw = aimYaw(d), pitch = atan2f(y1 - y0, CABLE_L);
            const vec3 c = V(mid.x, (y0 + y1) / 2 + CABLE_R * .55f, mid.z);
            prop.push_back({ P_CABLE, c, yaw, 1, pitch });
            for (int s = -1; s <= 1; s++) { // three short pieces follow the slope
                const vec3 o = c + aimDir(yaw, pitch) * (s * CABLE_L / 3);
                for (vec3 b : { V(12.9f, 3, 0), V(11.2f, 7, 0), V(8.5f, 10, 0), V(4.5f, 12.4f, 0) }) addBox({ o, V(b.x, b.y, CABLE_L / 6 + .3f), yaw, cosf(yaw), sinf(yaw), false });
            }
            for (int s = -1; s <= 1; s++)
                for (int b = -3; b <= 3; b++) {
                    const vec3 o = mid + d * (s * CABLE_L / 3) + V(d.z, 0, -d.x) * (b * 5.0f);
                    bare[(size_t)cornerAt(o.z) * (HN + 1) + cornerAt(o.x)] = 1;
                }
        }
    }
    void tower() { // six feet of the broken tower stand round the core
        prop.push_back({ P_TOWER, site[0].p, 0, 1 });
        for (int i = 0; i < 6; i++) {
            const float a = i * PI / 3;
            const vec3 p = site[0].p + V(sinf(a) * 150, 0, cosf(a) * 150);
            addBox({ p + V(0, 10, 0), V(15, 22, 17), a, cosf(a), sinf(a), false });
            for (int s = 1; s < 6; s++) addBox({ p + V(-sinf(a) * s * 11.0f, 20 + s * 30.0f, -cosf(a) * s * 11.0f), V(11, 17, 12), a, cosf(a), sinf(a), false });
        }
    }
    void make(int map_) {
        const double t0 = clockMs();
        map = map_;
        SiteGeo* geo = geos();
        beacon.clear(), beaconSite.clear(), box.clear(), prop.clear(), free_.clear(), falling.clear();
        plan(), grow();
        const double t1 = clockMs();
        grid.assign((size_t)GRID * GRID, {});
        for (int i = 0; i < sites; i++) {
            Site& s = site[i];
            const SiteGeo& g = geo[s.kind];
            Xf m = aimXf(s.p, s.yaw);
            auto turned_ = [&](Box b) {
                b.c = mul(m, b.c), b.yaw += s.yaw, b.co = cosf(b.yaw), b.si = sinf(b.yaw);
                return b;
            };
            for (const Box& b : g.box) addBox(turned_(b));
            for (const auto& d : g.deco) prop.push_back({ P_KINDS + d.s, mul(m, d.p), d.yaw + s.yaw, d.k });
            s.beacon0 = (int)beacon.size(), s.beacons = (int)g.beacon.size();
            for (vec3 q : g.beacon) beacon.push_back(mul(m, q)), beaconSite.push_back(i);
            for (vec3 q : g.pad) s.pad.push_back(mul(m, q));
            for (vec3 q : g.spawn) s.spawn.push_back(mul(m, q));
            for (SiteGeo::Field q : g.field) q.c = mul(m, q.c), q.yaw += s.yaw, s.field.push_back(q);
            s.room = turned_(g.room), s.power = mul(m, g.power), s.store = mul(m, g.store), s.dock = mul(m, g.dock), s.lit = g.lit;
        }
        if (MAPDEF[map].design == D_CABLE) cable();
        if (MAPDEF[map].design == D_CORE) tower();
        roadside();
        nature();
        propAt.assign((size_t)PG * PG, {});
        for (size_t i = 0; i < prop.size(); i++) propAt[(size_t)tmin(PG - 1, tmax(0, (int)((prop[i].p.z + HALF) / 64))) * PG + tmin(PG - 1, tmax(0, (int)((prop[i].p.x + HALF) / 64)))].push_back((int)i);
        const double t2 = clockMs();
        makeShut();
        tight.assign((size_t)NAV * NAV, 0);
        gang().run(NAV, 16, [&](int j) {
            for (int i = 0; i < NAV; i++) {
                int n = bareAt((i + .5f) * NC - HALF, (j + .5f) * NC - HALF) ? 0 : 5;
                for (int k = 0; k < 8; k += 2) {
                    const int x = i + dx(k), z = j + dz(k);
                    if (x >= 0 && z >= 0 && x < NAV && z < NAV && shut[(size_t)z * NAV + x]) n += 3;
                }
                int near_ = 0; // a truck is wider than a man: a little way round every tree and rock
                for (int z = tmax(0, j - 2); z <= tmin(NAV - 1, j + 2); z++)
                    for (int x = tmax(0, i - 2); x <= tmin(NAV - 1, i + 2); x++) if (shut[(size_t)z * NAV + x]) near_ = tmax(near_, abs(x - i) < 2 && abs(z - j) < 2 ? 12 : 4);
                n += near_;
                tight[(size_t)j * NAV + i] = (u8)n;
            }
        });
        target = beacon;
        for (int i = 0; i < sites; i++) target.push_back(site[i].power);
        for (int i = 0; i < sites; i++) target.push_back(site[i].dock);
        way.resize(target.size());
        gang().run((int)target.size(), 1, [&](int b) { flow(b); });
        auto reached = [&](int b) { int n = 0; for (size_t k = 0; k < (size_t)NAV * NAV; k += 101) n += way[b][k] != 255; return n; };
        int hub = 0, most = -1;
        std::vector<int> wide(target.size());
        for (size_t b = 0; b < target.size(); b++) if ((wide[b] = reached((int)b)) > most) most = wide[b], hub = (int)b;
        for (int b = 0; b < (int)target.size(); b++) { // what lies in a wall or a closed corner: the way ends at the nearest spot one can get to, and a dock moves there
            if (wide[b] * 2 > most) continue;
            const vec3 was = target[b];
            const int cx = navAt(was.x), cz = navAt(was.z), i = b - dockWay(0);
            float best = 1e9f;
            vec3 to = was;
            for (int z = tmax(0, cz - 12); z <= tmin(NAV - 1, cz + 12); z++)
                for (int x = tmax(0, cx - 12); x <= tmin(NAV - 1, cx + 12); x++) {
                    if (way[hub][(size_t)z * NAV + x] == 255) continue;
                    const vec3 m = navMid(x, z);
                    const float d = flat(m - was) + (i >= 0 && solidAt(m.x, m.z, 2.2f) ? 8.0f : 0);
                    if (d < best) best = d, to = m;
                }
            to.y = heightAt(to.x, to.z);
            LOG("way %d (%s) had no end, now %.1f m beside it", b, i >= 0 ? site[i].name : b < (int)beacon.size() ? site[beaconSite[b]].name : "a power room", flat(to - was));
            target[b] = to, flow(b);
            if (i >= 0) site[i].dock = to;
            else target[b] = was;
        }
        flankOk.assign((size_t)bases * FLANKS, 0);
        for (int s = 0; s < bases; s++)
            for (int k = 0; k < FLANKS; k++) {
                const float a = (k + .5f) * 2 * PI / FLANKS;
                const vec3 want = site[s].p + V(sinf(a) * 340, 0, cosf(a) * 340);
                const int cx = navAt(want.x), cz = navAt(want.z);
                float best = 1e9f;
                vec3 to = site[s].p;
                for (int z = tmax(0, cz - 14); z <= tmin(NAV - 1, cz + 14); z++)
                    for (int x = tmax(0, cx - 14); x <= tmin(NAV - 1, cx + 14); x++) {
                        if (way[hub][(size_t)z * NAV + x] == 255 || shut[(size_t)z * NAV + x]) continue;
                        const vec3 m = navMid(x, z);
                        const float d = flat(m - want) + tight[(size_t)z * NAV + x];
                        if (d < best) best = d, to = m;
                    }
                to.y = heightAt(to.x, to.z), flankOk[(size_t)s * FLANKS + k] = best < 1e8f, target.push_back(to);
            }
        way.resize(target.size());
        gang().run(bases * FLANKS, 1, [&](int b) { flow(flankWay(0, 0) + b, 6000, true); });
        LOG("map %d %s: land %.0f ms, %d props and %d blocks %.0f ms, ways to %d points %.0f ms", map, MAPDEF[map].name, t1 - t0, (int)prop.size(), (int)box.size(), t2 - t1, (int)beacon.size(), clockMs() - t2);
    }
};
