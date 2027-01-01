// world.h - the drained basin: its ground, its thirteen bases, what stands about, what blocks a shot, and the walkers' maps that lead
// from anywhere to every control point. Angles: yaw 0 looks along +z and grows toward +x; seen from behind, +x is on the LEFT.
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

static const int CREWS = 3;
static const int SITES = 13;
static const float SITE_R = 74;
struct Site {
    const char* name;
    int kind, home; // home: whose home it is, or -1
    vec3 p;
    float yaw;
    std::vector<int> link;
    std::vector<vec3> pad, spawn;
    int beacon0, beacons;
};
struct Prop {
    int kind;
    vec3 p;
    float yaw, s;
};
enum { P_TREE, P_MAST, P_BOULDER, P_ROCK0, P_ROCK1, P_SCRUB, P_WRECK, P_TRAP, P_KINDS };

struct World {
    static const int HN = 512, GRID = 192, NAV = 768;
    static constexpr float CELL = 6.0f, HALF = HN * CELL / 2, GC = 16.0f, NC = 4.0f, WATER = -9.0f;
    std::vector<float> h;
    std::vector<vec3> color; // of the ground
    std::vector<Box> box;
    std::vector<std::vector<int>> grid;
    std::vector<Prop> prop;
    Site site[SITES];
    SiteGeo geo[SITES];
    std::vector<vec3> beacon;
    std::vector<int> beaconSite;
    std::vector<u8> shut;                // cells a walker cannot enter
    std::vector<u8> gate;                // for every cell: which of its eight neighbors can be walked to
    std::vector<std::vector<u8>> way;    // for every beacon: which of eight ways to go from each cell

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
    static float low(float x, float z) { // the wide shape: a bowl with the hole in its middle
        float r = sqrtf(x * x + z * z);
        return (fb(x / 620, z / 620, 11) - .5f) * 46 + smooth(300, 1400, r) * 16 - 26 * smooth(330, 90, r);
    }
    float shape(float x, float z) const {
        vec3 p = V(x, 0, z);
        float r = sqrtf(x * x + z * z), l = low(x, z), wild = 1;
        for (int i = 0; i < SITES; i++) {
            for (int k : site[i].link)
                if (k > i) wild = tmin(wild, smooth(26, 120, seg(p, site[i].p, site[k].p) + (vn(x / 60, z / 60, 5) - .5f) * 30));
            wild = tmin(wild, smooth(90, 210, flat(p - site[i].p)));
        }
        float ridge = 1 - fabsf(fb(x / 330, z / 330, 31) * 2 - 1);
        ridge = smooth(.66f, .97f, ridge);
        float mesa = smooth(.55f, .60f, fb(x / 240 + 9, z / 240, 47)) * 15 + smooth(.63f, .67f, fb(x / 240 + 9, z / 240, 47)) * 13;
        float y = l + (ridge * 40 + mesa) * wild + (fb(x / 48, z / 48, 71) - .5f) * (3 + 7 * wild);
        // the old coast: cliffs all round
        float edge = r + (fb(x / 170, z / 170, 91) - .5f) * 190;
        y += smooth(1330, 1400, edge) * 74 + smooth(1415, 1465, edge) * 60 + smooth(1400, 1500, edge) * 24 * fb(x / 60, z / 60, 17);
        for (int i = 0; i < SITES; i++) {
            float d = flat(p - site[i].p);
            if (d < 150) y = lerpf(site[i].p.y, y, smooth(SITE_R + 4, 145, d));
        }
        return tmax(y, WATER - 3.0f);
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
        for (auto& c : grid)
            while (!c.empty() && c.back() >= (int)n) c.pop_back();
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
    static int dx(int k) { static const int D[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }; return D[k]; }
    static int dz(int k) { static const int D[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }; return D[k]; }
    bool solidAt(float x, float z, float room) const { // does a wall stand within `room` of here, at the height of a body?
        const std::vector<int>& c = cell(x, z);
        if (c.empty()) return false;
        const vec3 p = V(x, heightAt(x, z), z);
        for (int id : c) {
            const Box& b = box[id];
            if (b.floor || b.c.y + b.h.y < p.y + .15f || b.c.y - b.h.y > p.y + 2.3f) continue; // on a slope a low top is a wall from below
            vec3 q = toBox(b, p - b.c);
            if (fabsf(q.x) < b.h.x + room && fabsf(q.z) < b.h.z + room) return true;
        }
        return false;
    }
    bool lane(vec3 a, vec3 b) const { // can a body walk straight from a to b? Thin walls fall between the cells, so look every half meter
        const int n = tmax(1, (int)ceilf(flat(b - a) / .5f));
        for (int i = 1; i <= n; i++) {
            vec3 m = mix(a, b, (float)i / n);
            if (solidAt(m.x, m.z, .40f)) return false;
        }
        return true;
    }
    template <class S> void makeShut(S split) {
        shut.assign((size_t)NAV * NAV, 0), gate.assign((size_t)NAV * NAV, 0);
        split(NAV, [&](int j) {
            for (int i = 0; i < NAV; i++) {
                vec3 p = navMid(i, j);
                p.y = heightAt(p.x, p.z);
                shut[(size_t)j * NAV + i] = i < 12 || j < 12 || i > NAV - 13 || j > NAV - 13 || normalAt(p.x, p.z).y < .74f || p.y < WATER - 1.3f || solidAt(p.x, p.z, .7f);
            }
        });
        split(NAV, [&](int j) {
            for (int i = 0; i < NAV; i++)
                for (int k = 0; k < 8; k++) {
                    int x = i + dx(k), z = j + dz(k);
                    if (x < 0 || z < 0 || x >= NAV || z >= NAV || shut[(size_t)z * NAV + x] || shut[(size_t)j * NAV + i]) continue;
                    bool steep = false;
                    for (float t : { .25f, .5f, .75f }) {
                        vec3 m = mix(navMid(i, j), navMid(x, z), t);
                        steep = steep || normalAt(m.x, m.z).y < .68f;
                    }
                    if (!steep && lane(navMid(i, j), navMid(x, z)) && lane(navMid(x, z), navMid(i, j))) gate[(size_t)j * NAV + i] |= 1 << k;
                }
        });
    }
    void flow(int b) { // outward from the beacon, ring by ring
        std::vector<u8>& w = way[b];
        w.assign((size_t)NAV * NAV, 255);
        std::vector<int> cost((size_t)NAV * NAV, 1 << 30);
        std::vector<std::vector<int>> ring(64);
        int at = navAt(beacon[b].z) * NAV + navAt(beacon[b].x);
        cost[at] = 0;
        ring[0].push_back(at);
        size_t left = 1;
        for (int c = 0; left; c++) {
            std::vector<int> now;
            now.swap(ring[c & 63]);
            left -= now.size();
            for (int a : now) {
                if (cost[a] != c) continue;
                int i = a % NAV, j = a / NAV;
                for (int k = 0; k < 8; k++) {
                    int x = i + dx(k), z = j + dz(k);
                    if (x < 0 || z < 0 || x >= NAV || z >= NAV) continue;
                    int q = z * NAV + x;
                    if (!(gate[a] >> k & 1)) continue;
                    if ((k & 1) && (shut[j * NAV + x] || shut[z * NAV + i])) continue;
                    int near_ = 0;
                    for (int m = 0; m < 8; m += 2) {
                        int xx = x + dx(m), zz = z + dz(m);
                        if (xx >= 0 && zz >= 0 && xx < NAV && zz < NAV && shut[zz * NAV + xx]) near_ += 3;
                    }
                    int n = c + (k & 1 ? 14 : 10) + near_;
                    if (n >= cost[q]) continue;
                    cost[q] = n;
                    w[q] = (u8)((k + 4) & 7);
                    ring[n & 63].push_back(q);
                    left++;
                }
            }
        }
    }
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
                for (int r = 1; r < 7; r++) {
                    float best = 1e9f;
                    vec3 to = p;
                    for (int k = 0; k < 8; k++) {
                        int x = i + dx(k) * r, z = j + dz(k) * r;
                        if (x < 0 || z < 0 || x >= NAV || z >= NAV || w[(size_t)z * NAV + x] == 255) continue;
                        float l = flat(navMid(x, z) - p);
                        if (l < best && (!strict || lane(p, navMid(x, z)))) best = l, to = navMid(x, z);
                    }
                    if (best < 1e8f) return to;
                }
            return beacon[b];
        }
        vec3 last = navMid(i, j);
        {   // where the next cell is hidden behind a corner, go to the middle of this one first
            u8 k = w[(size_t)j * NAV + i];
            if (flat(last - p) > .8f && !lane(p, navMid(i + dx(k), j + dz(k)))) return last;
        }
        for (int n = 0; n < ahead; n++) {
            u8 k = w[(size_t)j * NAV + i];
            if (k == 255) return beacon[b];
            i += dx(k), j += dz(k);
            vec3 q = navMid(i, j);
            // never cut a corner: the straight line has to be open as well
            if (n && (!openLine(p, q) || !lane(p, q))) break;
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

    void plan() { // three homes on the rim, nine bases between them, the core in the middle: the same distances for everyone
        static const char* const NAME[SITES] = { "THE CORE", "HARROW RELAY", "NIGHTJAR RELAY", "WIDOW RELAY", "GULLET REFINERY", "TALLOW REFINERY", "SUMP REFINERY", "MERIDIAN DEPOT", "COLDWATER DEPOT", "STUBBS DEPOT", "FORT HALDEN", "FORT VERDANT", "FORT ACCORD" };
        auto put = [&](int i, int kind, float r, float deg, int home) {
            float a = deg * PI / 180;
            Site& s = site[i];
            s.name = NAME[i], s.kind = kind, s.home = home;
            s.p = V(sinf(a) * r, 0, cosf(a) * r);
            s.yaw = home >= 0 ? aimYaw(-s.p) : r > 1 ? aimYaw(-s.p) : 0;
            s.p.y = tmax(low(s.p.x, s.p.z), WATER + 5);
        };
        put(0, K_PLUG, 0, 0, -1);
        for (int k = 0; k < 3; k++) {
            put(1 + k, K_LIGHT, 440, 120.0f * k + 60, -1);
            put(4 + k, K_PUMP, 800, 120.0f * k, -1);
            put(7 + k, K_WRECK, 900, 120.0f * k + 60, -1);
            put(10 + k, K_HOME, 1190, 120.0f * k, k);
        }
        auto tie = [&](int a, int b) { site[a].link.push_back(b), site[b].link.push_back(a); };
        for (int k = 0; k < 3; k++) {
            tie(0, 1 + k);
            tie(1 + k, 4 + k), tie(1 + k, 4 + (k + 1) % 3), tie(1 + k, 7 + k);
            tie(4 + k, 7 + k), tie(4 + (k + 1) % 3, 7 + k);
            tie(10 + k, 4 + k), tie(10 + k, 7 + k), tie(10 + k, 7 + (k + 2) % 3);
        }
    }
    void make(int threads) {
        plan();
        h.resize((size_t)(HN + 1) * (HN + 1));
        color.resize(h.size());
        auto split = [&](int n, auto f) {
            std::atomic<int> at(0);
            std::vector<std::thread> t;
            for (int i = 0; i < threads; i++) t.emplace_back([&] { for (int k; (k = at++) < n;) f(k); });
            for (auto& q : t) q.join();
        };
        split(HN + 1, [&](int j) {
            for (int i = 0; i <= HN; i++) h[(size_t)j * (HN + 1) + i] = shape(i * CELL - HALF, j * CELL - HALF);
        });
        split(HN + 1, [&](int j) {
            for (int i = 0; i <= HN; i++) {
                float x = i * CELL - HALF, z = j * CELL - HALF, y = h[(size_t)j * (HN + 1) + i];
                float a = fb(x / 260, z / 260, 101), b = fb(x / 90 + 3, z / 90, 111), g = fb(x / 38, z / 38, 121);
                vec3 c = mix(V(.46f, .39f, .30f), V(.38f, .29f, .20f), smooth(.42f, .60f, a));
                c = mix(c, V(.31f, .29f, .27f), smooth(.54f, .70f, b) * .8f);                       // gravel
                c = mix(c, V(.24f, .26f, .13f), smooth(.54f, .68f, fb(x / 130 + 40, z / 130, 131)) * .85f); // dry grass
                c = mix(c, V(.54f, .48f, .39f), smooth(.60f, .72f, g) * .5f);
                c = mix(c, V(.17f, .14f, .11f), smooth(WATER + 3.5f, WATER + .3f, y) * .8f); // silt by the pools
                color[(size_t)j * (HN + 1) + i] = c;
            }
        });
        grid.assign((size_t)GRID * GRID, {});
        for (int i = 0; i < SITES; i++) {
            Site& s = site[i];
            SiteGeo& g = geo[i];
            g.make(s.kind, i + 1);
            Xf m = aimXf(s.p, s.yaw);
            for (Box b : g.box) {
                b.c = mul(m, b.c), b.yaw += s.yaw, b.co = cosf(b.yaw), b.si = sinf(b.yaw);
                addBox(b);
            }
            s.beacon0 = (int)beacon.size(), s.beacons = (int)g.beacon.size();
            for (vec3 q : g.beacon) beacon.push_back(mul(m, q)), beaconSite.push_back(i);
            for (vec3 q : g.pad) s.pad.push_back(mul(m, q));
            for (vec3 q : g.spawn) s.spawn.push_back(mul(m, q));
        }
        u32 r = 4242;
        for (int tries = 0; tries < 30000 && prop.size() < 1500; tries++) { // rocks, dead trees, and what earlier battles left behind
            float x = (rnd01(r) * 2 - 1) * 1430, z = (rnd01(r) * 2 - 1) * 1430;
            vec3 p = V(x, heightAt(x, z), z);
            float grove = fb(x / 150 + 7, z / 150, 141);
            if (rnd01(r) > smooth(.44f, .64f, grove) + .07f || p.y < WATER + .4f || normalAt(x, z).y < .84f || flat(p) > 1420) continue;
            bool ok = true;
            for (int i = 0; i < SITES && ok; i++) {
                ok = flat(p - site[i].p) > 92;
                for (int k : site[i].link)
                    if (k > i && seg(p, site[i].p, site[k].p) < 17) ok = false;
            }
            if (!ok) continue;
            float q = rnd01(r);
            Prop o = { q < .24f ? P_TREE : q < .27f ? P_MAST : q < .44f ? P_BOULDER : q < .62f ? P_ROCK0 : q < .72f ? P_ROCK1 : q < .87f ? P_SCRUB : q < .92f ? P_WRECK : P_TRAP, p, rnd01(r) * 2 * PI, .7f + .9f * rnd01(r) * rnd01(r) + .3f * rnd01(r) };
            const bool made = o.kind == P_MAST || o.kind == P_WRECK || o.kind == P_TRAP;
            if (made) o.s = 1;
            float apart = made ? 12.0f : 7.0f;
            for (const Prop& e : prop)
                if (flat(e.p - p) < apart || (e.kind == o.kind && made && flat(e.p - p) < 60)) ok = false;
            if (!ok) continue;
            prop.push_back(o);
            auto block = [&](vec3 c, vec3 s, float yaw) { addBox({ p + V(0, c.y * o.s, 0) + V(c.x * cosf(o.yaw) + c.z * sinf(o.yaw), 0, -c.x * sinf(o.yaw) + c.z * cosf(o.yaw)) * o.s, s * (o.s * .5f), o.yaw + yaw, cosf(o.yaw + yaw), sinf(o.yaw + yaw), false }); };
            if (o.kind == P_TREE) block(V(0, 4, 0), V(.9f, 10, .9f), 0);
            if (o.kind == P_MAST) block(V(0, 5, 0), V(2.3f, 14, 2.3f), 0);
            if (o.kind == P_BOULDER) block(V(0, 1.2f, 0), V(4.2f, 4.0f, 4.2f), 0), block(V(0, 1.2f, 0), V(4.2f, 4.0f, 4.2f), PI / 4);
            if (o.kind == P_ROCK0) block(V(0, 1.0f, 0), V(5.0f, 3.6f, 3.6f), 0);
            if (o.kind == P_ROCK1) block(V(0, 2.0f, 0), V(3.2f, 6.8f, 3.0f), .3f);
            if (o.kind == P_WRECK) block(V(0, .3f, 0), V(3.6f, 2.2f, 6.2f), 0), block(V(.35f, 1.6f, -.45f), V(2.2f, 1.5f, 2.8f), .7f);
            if (o.kind == P_TRAP) block(V(0, .6f, .3f), V(7.2f, 2.4f, 2.4f), 0);
        }
        for (int i = 0; i < 1800; i++) { // dry grass; nothing bumps into that
            float x = (rnd01(r) * 2 - 1) * 1380, z = (rnd01(r) * 2 - 1) * 1380, near_ = 1e9f;
            vec3 p = V(x, heightAt(x, z), z);
            for (const Site& s : site) near_ = tmin(near_, flat(p - s.p));
            if (near_ > 78 && p.y > WATER + .3f && normalAt(x, z).y > .86f && fb(x / 130 + 40, z / 130, 131) > .47f) prop.push_back({ P_SCRUB, p, rnd01(r) * 2 * PI, .6f + .6f * rnd01(r) });
        }
        makeShut(split);
        way.resize(beacon.size());
        split((int)beacon.size(), [&](int b) { flow(b); });
    }
};
