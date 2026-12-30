// scape.h - what the catalog is made of: a mesh library, landscapes (generators with knobs), objects, skies, and the ways to
// lay a landscape out. A new project is imported by adding its meshes to the library and a GenDef that fills a TileData.
#pragma once
#include "orbs.h"
#include "ubxsky.h"
#include <algorithm>
#include <atomic>
#include <functional>
#include <initializer_list>
#include <memory>
#include <queue>
#include <string>

struct Vtx {
    float p[3];
    int8_t n[4]; // w = 127: glows. w < 0: part of something round and thin, -w / 254 m thick, that never gets narrower than a pixel
    u8 c[4];     // a = 255: keeps its own color, whatever tint the part gets
};
struct MeshDef {
    std::string name;
    u32 first, count;
    float reach;
    int far_; // a simpler mesh that stands in for it far away, or -1
    bool grown = false; // from knobs, see grow.h: its triangles come from grow::vertsOf, not from here
    float tiny = 0;     // flowers: how big a blossom is, in meters. The patch is left out where they are too small to see
    int earth = 0;      // it is a globe that the shader draws from the maps in earth.h: which one, see growearth.h
    float mid = 0;      // and how high its middle is
    u32 gen = 0;        // counts up when the number gets a new model
    bool big = false;   // the Earth, 1 to 1,000: planet.h draws it
    float tall = 1, cloudy = 0;
};
struct Library {
    std::vector<Vtx> v;
    std::vector<MeshDef> m;
    std::atomic<int> n{ 0 }; // how many of them are in use, once the program runs
};
static Library& lib() {
    static Library l;
    return l;
}

static const int GN = 256, GW = GN + 1; // cells and corners along a tile
static const float TILE = 512.0f, GCELL = 2.0f;
enum Mat { MAT_MODEL, MAT_WALL, MAT_SLAB, MAT_NEON, MAT_FLAT, MAT_ROCK, MAT_WATER, MAT_VOX }; // the last: built of blocks, see voxel.h

struct Part { // one thing in the world
    u16 mesh;
    u8 mat, flip;
    vec3 p;
    float yaw, pitch;
    vec3 s, tint;
    float bound, seed, tex;
    float ax, az, ar; // the middle and radius of what it belongs to
    float roll;       // last, so that files from before it was there can still be read
};
static const size_t OLD_PART = sizeof(Part) - 4, OLD_GROUND = 16;
static Xf partXf(const Part& t) {
    Xf m = xfLook(t.p, t.yaw, t.pitch);
    if (t.roll != 0) {
        float c = cosf(t.roll), s = sinf(t.roll);
        vec3 x = m.x * c + m.y * s;
        m.y = m.y * c - m.x * s;
        m.x = x;
    }
    if (t.flip) {
        m.x = -m.x;
        m.y = -m.y;
    }
    m.x = m.x * t.s.x;
    m.y = m.y * t.s.y;
    m.z = m.z * t.s.z;
    return m;
}
struct GroundV { // what the terrain shader reads for each corner
    float h, road;
    u32 townWood, normal;
    u32 color; // r g b, and how much of it covers hangtown's grass and streets
};
static const float NO_WATER = -1e9f;
namespace grow {
struct Flow;
}
struct Road; // see roads.h
typedef std::shared_ptr<const Road> RoadP;
typedef std::shared_ptr<grow::Flow> FlowP;
struct AirMask { // where a land makes its own weather, one number every 16 m
    static const int N = 33;
    int kind;
    std::vector<float> f;
};
struct Life { // who swims or flies about on a tile: deep.h moves them, by the clock alone
    int kind = 0, seed = 1;
    float many = 0, size = 1, high = .5f, speed = 1;
    vec3 c = { 1, 1, 1 };
    std::vector<float> f; // where they like it, AirMask::N x AirMask::N
};
static const float NO_ROOF = 1e5f;
static int colTop(u32 c) { return (int)(c >> 19) - 4096; }
static vec3 colColor(u32 c) { return V((c >> 13 & 63) / 63.0f, (c >> 6 & 127) / 127.0f, (c & 63) / 63.0f); }
struct TileData {
    std::vector<float> h, road, town, wood; // GW x GW. Empty for an object
    std::vector<GroundV> gpu;
    std::vector<Part> parts;
    std::vector<vec3> lamps, beacons;
    std::vector<int> owner; // for an object made of pieces: which piece each part came from
    float water; // the level of a sheet of water, or NO_WATER
    vec3 waterCol;
    bool glow; // it is lava
    bool hang;
    float base; // the height the ground averages around
    int nBuild, nRoad, nTree, nRide; // nRide: vehicles that stand on roads
    float lo, hi;
    std::vector<RoadP> lanes;                // roads the nodes asked for. They are only a plan until roads.h has laid them
    std::shared_ptr<TileData> laid;          // the same tile with those roads on it
    float laidFor[6];                        // and the layout that was for
    std::vector<FlowP> flows;                // every road on it, where it runs
    std::vector<FlowP> wires;                // and every power or phone line
    std::vector<float> under;                // the ground before the roads drawn by hand
    std::vector<std::shared_ptr<int>> hold;  // models made for this tile alone
    std::vector<AirMask> air;
    float block;           // more than 0: this is a tile in blocks of that size, made by voxel.h
    std::vector<u32> col;  // and these are its columns: how many blocks high, and the color
    float part[64][2];     // the lowest and highest top in each of 8 x 8 parts
    std::vector<u16> src;  // the model each part was before
    // a cave: a second sheet of heights over the first. Where the ground reaches it there is a wall, where hole is over a half the sky looks in
    std::vector<float> roof, hole, open; // GW x GW. open: how much daylight comes from above, spread out around the holes
    std::vector<GroundV> roofGpu;        // the same for the card, with the edges of the holes pulled up
    std::vector<u32> roofCol;            // and in blocks
    float dark, lamp, mist, damp;        // how dark it is without a light, how strong the one you carry is, dust in the air, how wet the rock
    float rock, rough, veins, moss, veinGlow; // what the rock is, and how much there is to see on it from close by: shaders/rock.glsl
    vec3 veinCol;
    float see, deepDark;                 // water one can look into: how far, and how deep down the daylight ends. see 0: a painted sheet
    std::vector<Life> life;
    u32 dressed;           // more than 0: style.h has been over it, and this says how
    std::vector<vec3> dye; // the eight colors of that style, for whoever writes the models into a file
    float dyeMuch;
    float roofAt(float x, float z) const {
        if (roof.empty()) return NO_ROOF;
        float gx = clampf(x / GCELL, 0, GN - .001f), gz = clampf(z / GCELL, 0, GN - .001f);
        int i = (int)gz * GW + (int)gx;
        gx -= (int)gx, gz -= (int)gz;
        if (hole[i] > .5f) return NO_ROOF;
        return lerpf(lerpf(roof[i], roof[i + 1], gx), lerpf(roof[i + GW], roof[i + GW + 1], gx), gz);
    }
    TileData() { reset(); }
    void reset() {
        h.clear();
        road.clear();
        town.clear();
        wood.clear();
        gpu.clear();
        parts.clear();
        lamps.clear();
        beacons.clear();
        owner.clear();
        water = NO_WATER;
        waterCol = V(.2f, .4f, .5f);
        glow = false;
        hang = false;
        base = lo = hi = 0;
        nBuild = nRoad = nTree = nRide = 0;
        lanes.clear();
        laid.reset();
        memset(laidFor, 0, sizeof laidFor);
        flows.clear();
        wires.clear();
        under.clear();
        hold.clear();
        air.clear();
        block = 0;
        col.clear();
        memset(part, 0, sizeof part);
        src.clear();
        roof.clear();
        hole.clear();
        open.clear();
        roofGpu.clear();
        roofCol.clear();
        life.clear();
        dye.clear();
        dressed = 0;
        dyeMuch = 0;
        dark = lamp = mist = damp = see = 0;
        rock = rough = veins = moss = veinGlow = 0;
        veinCol = V(.8f, .78f, .7f);
        deepDark = 60;
    }
    float ground(float x, float z) const {
        if (h.empty()) return base;
        if (!col.empty()) {
            const int n = (int)(TILE / block + .5f);
            return colTop(col[(size_t)tmax(0, tmin(n - 1, (int)(z / block))) * n + tmax(0, tmin(n - 1, (int)(x / block)))]) * block;
        }
        float gx = clampf(x / GCELL, 0, GN - .001f), gz = clampf(z / GCELL, 0, GN - .001f);
        int ix = (int)gx, iz = (int)gz;
        float fx = gx - ix, fz = gz - iz, b = h[iz * GW + ix + 1], c = h[(iz + 1) * GW + ix];
        if (fx + fz <= 1) {
            float q = h[iz * GW + ix];
            return q + (b - q) * fx + (c - q) * fz;
        }
        float d = h[(iz + 1) * GW + ix + 1];
        return d + (c - d) * (1 - fx) + (b - d) * (1 - fz);
    }
    u32 hash() const {
        u32 k = 2166136261u;
        auto eat = [&](const void* p, size_t n) {
            const u8* b = (const u8*)p;
            for (size_t i = 0; i < n; i++) k = (k ^ b[i]) * 16777619u;
        };
        if (!gpu.empty()) eat(gpu.data(), gpu.size() * sizeof(GroundV));
        if (!parts.empty()) eat(parts.data(), parts.size() * sizeof(Part));
        if (!lamps.empty()) eat(lamps.data(), lamps.size() * sizeof(vec3));
        return k;
    }
};
static u32 packUn(float a, float b) {
    return (u32)(clampf(a, 0, 1) * 65535 + .5f) | (u32)(clampf(b, 0, 1) * 65535 + .5f) << 16;
}
static u32 packCol(vec3 c, float a = 1) {
    auto q = [](float v) { return (u32)(clampf(v, 0, 1) * 255 + .5f); };
    return q(c.x) | q(c.y) << 8 | q(c.z) << 16 | q(a) << 24;
}
static vec3 unCol(u32 c) { return V((c & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c >> 16 & 255) / 255.0f); }
// Whatever has the color of grass gets the grass of a style, and so on: grass, leaves, dry grass, earth and wood, stone, snow, shadow, and
// what stands out. shaders/common.glsl does the same
static vec3 dyed(const vec3* to, float much, vec3 c) {
    const float hi = tmax(c.x, tmax(c.y, c.z)), lo = tmin(c.x, tmin(c.y, c.z)), d = hi - lo, s = hi > 0 ? d / hi : 0, lum = c.x * .3f + c.y * .59f + c.z * .11f;
    float h = 0;
    if (d > 1e-4f) h = hi == c.x ? (c.y - c.z) / d : hi == c.y ? 2 + (c.z - c.x) / d : 4 + (c.x - c.y) / d;
    if (h < -.35f) h += 6;
    const float grey = 1 - smooth(.10f, .24f, s), col = 1 - grey, dark = 1 - smooth(.10f, .22f, hi), b0 = smooth(.55f, .80f, h), b1 = smooth(.95f, 1.25f, h), b2 = smooth(2.7f, 3.1f, h), up = smooth(.62f, .80f, lum),
                vivid = smooth(.68f, .85f, s) * smooth(.5f, .7f, hi), tall = smooth(.22f, .42f, lum);
    const float w[8] = { col * b1 * (1 - b2) * tall, col * b1 * (1 - b2) * (1 - tall), col * b0 * (1 - b1), col * (1 - b0) * (1 - vivid), grey * (1 - up), grey * up, 0, col * ((1 - b0) * vivid + b2) };
    static const float REF[8] = { .42f, .24f, .50f, .34f, .42f, .82f, .08f, .45f };
    vec3 o = V(0, 0, 0);
    for (int i = 0; i < 8; i++) {
        const float a = i == 6 ? dark : w[i] * (1 - dark);
        vec3 t = to[i] * clampf(lum / REF[i], .78f, 1.22f);
        if (i == 7) t = mix(t, c, .5f);
        o += t * a;
    }
    return mix(c, o, much);
}
static u32 packSn(float a, float b) {
    return (u32)(u16)(int16_t)lrintf(clampf(a, -1, 1) * 32767) | (u32)(u16)(int16_t)lrintf(clampf(b, -1, 1) * 32767) << 16;
}

// ---- landscapes
struct ParamDef {
    const char* name;
    float lo, hi, step;
    const char* group; // a heading above it, or 0
};
static const int MAXP = 24;
struct Recipe {
    int gen, preset;
    u32 seed;
    float v[MAXP];
};
struct GenDef {
    const char *id, *name, *project, *about;
    bool hang;
    const ParamDef* par;
    int nPar;
    const char* const* presets;
    int nPresets;
    void (*preset)(int which, float* v);
    void (*make)(const Recipe& q, bool endless, int tx, int tz, TileData& o);
    bool graph; // grown from nodes: preset and make are not used
};

// ---- ways to lay it out
enum LayoutMode { LAY_LOOP, LAY_ENDLESS, LAY_SURFACE, LAY_PIECE };
enum SurfShape { SURF_CYL, SURF_SPHERE, SURF_TORUS };
struct Layout {
    int mode, shape, wraps;
    bool inside, round;
    float cx, cz, size, thick;
    float block = 0; // shown in blocks of so many meters: 1, 2, 4 or 8. 0: smooth
    Layout() {
        mode = LAY_LOOP;
        shape = SURF_SPHERE;
        wraps = 1;
        inside = false;
        round = false;
        cx = cz = 256;
        size = 128;
        thick = 14;
    }
};
struct Cut {
    bool on, round;
    float x, z, half;
    bool has(float px, float pz, float margin) const {
        if (!on) return true;
        float dx = px - x, dz = pz - z;
        float k = half - margin;
        if (round) return k > 0 && dx * dx + dz * dz <= k * k;
        return fabsf(dx) <= k && fabsf(dz) <= k;
    }
};
static Cut cutOf(const Layout& l) {
    Cut c = { l.mode == LAY_PIECE, l.round, l.cx, l.cz, l.size * .5f };
    return c;
}

// A flat sheet rolled onto a shape without tearing or shearing: every map here keeps angles, so roads stay roads and houses stay
// square. The sphere is Mercator, the torus is the one (R = r * sqrt 2) that a square sheet fits exactly. What changes is only scale.
struct Surface {
    int shape; // -1: flat
    float side, rho, base;
    struct At {
        vec3 p, x, n, z;
        float s;
    };
    static Surface flat() {
        Surface s = { -1, 1, 1, 0 };
        return s;
    }
    static Surface of(const Layout& l, float base, bool hang) {
        if (l.mode != LAY_SURFACE) return flat();
        Surface s = { l.shape, l.inside != hang ? -1.0f : 1.0f, TILE * l.wraps / (2 * PI), base }; // a hanging land grows the other way
        if (l.shape == SURF_TORUS) s.side = 1;
        return s;
    }
    At at(float x, float z) const {
        At o = { V(x, 0, z), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 1 };
        if (shape < 0) return o;
        float a = x / rho, ca = cosf(a), sa = sinf(a), span = rho * 2 * PI;
        if (shape == SURF_CYL) {
            o.n = V(sa * side, ca, 0);
            o.x = V(ca, -sa * side, 0);
            o.p = V(rho * sa, rho * ca * side, z - span * .5f);
            if (side < 0) {
                o.n = V(-sa, ca, 0);
                o.x = V(ca, sa, 0);
            }
        } else if (shape == SURF_SPHERE) {
            float m = (z - span * .5f) / rho, ph = 2 * atanf(expf(m)) - PI / 2;
            if (z <= .001f) ph = -PI / 2;
            if (z >= span - .001f) ph = PI / 2;
            float cp = cosf(ph), sp = sinf(ph);
            o.p = V(cp * sa, cp * ca * side, sp) * rho;
            o.n = o.p * (side / rho);
            o.x = V(ca, -sa * side, 0);
            o.z = V(-sp * sa, -sp * ca * side, cp);
            o.s = tmax(cp, .02f);
        } else {
            float r = rho * .70710678f, e = z / rho, th = -2 * atan2f(sinf(e * .5f) * 2.41421356f, cosf(e * .5f)), ct = cosf(th),
                  st = sinf(th), w = rho + r * ct;
            o.p = V(w * sa, r * st, w * ca);
            o.n = V(ct * sa, st, ct * ca);
            o.x = V(ca, 0, -sa);
            o.z = V(st * sa, -ct, st * ca);
            o.s = w / rho;
        }
        return o;
    }
    vec3 point(vec3 q) const {
        if (shape < 0) return q;
        At a = at(q.x, q.z);
        return a.p + a.n * ((q.y - base) * a.s);
    }
};

// The same as plinth below, for a tile in blocks: whole columns, layers of whole blocks.
static void plinthBlocks(const TileData& t, const Cut& c, float thick, std::vector<Vtx>& out) {
    const float B = t.block, dir = t.hang ? 1.0f : -1.0f;
    const int n = (int)(TILE / B + .5f);
    auto in = [&](int x, int z) { return x >= 0 && z >= 0 && x < n && z < n && c.has((x + .5f) * B, (z + .5f) * B, 0); };
    float far_ = 0;
    bool any = false;
    std::vector<int> rim;
    for (int z = 0; z < n; z++)
        for (int x = 0; x < n; x++) {
            if (!in(x, z) || (in(x + 1, z) && in(x - 1, z) && in(x, z + 1) && in(x, z - 1))) continue;
            const float y = colTop(t.col[z * n + x]) * B;
            far_ = !any ? y : t.hang ? tmax(far_, y) : tmin(far_, y);
            any = true;
            rim.push_back(z * n + x);
        }
    if (!any) return;
    far_ += dir * tmax(1.0f, floorf(thick / B + .5f)) * B;
    static const vec3 LAYER[4] = { { .36f, .30f, .20f }, { .50f, .41f, .32f }, { .42f, .36f, .33f }, { .33f, .30f, .31f } };
    auto quad = [&](vec3 a, vec3 b, vec3 d, vec3 e, vec3 nn, vec3 col) {
        const vec3 k[6] = { a, b, d, a, d, e };
        for (vec3 q : k) {
            Vtx v = { { q.x, q.y, q.z }, { (int8_t)(nn.x * 127), (int8_t)(nn.y * 127), (int8_t)(nn.z * 127), 0 }, { (u8)(clampf(col.x, 0, 1) * 255), (u8)(clampf(col.y, 0, 1) * 255), (u8)(clampf(col.z, 0, 1) * 255), 0 } };
            out.push_back(v);
        }
    };
    for (int i : rim) {
        const int x = i % n, z = i / n, top = colTop(t.col[i]);
        for (int e = 0; e < 4; e++) {
            const int dx = e == 0 ? 1 : e == 1 ? -1 : 0, dz = e == 2 ? 1 : e == 3 ? -1 : 0;
            if (in(x + dx, z + dz)) continue;
            const vec3 nn = V((float)dx, 0, (float)dz), a = V((x + (dx > 0)) * B, 0, (z + (dz > 0)) * B), b = a + (dx ? V(0, 0, B) : V(B, 0, 0));
            const float y = top * B;
            auto wall = [&](float y0, float y1, vec3 col) {
                if (y0 != y1) quad(V(a.x, y0, a.z), V(b.x, y0, b.z), V(b.x, y1, b.z), V(a.x, y1, a.z), nn, col);
            };
            if (!t.hang && t.water > y && t.see <= 0) wall(y, t.water, t.waterCol * .8f);
            const int deep = (int)(fabsf(far_ - y) / B + .5f);
            static const float TO[4] = { .06f, .34f, .72f, 1 };
            int from = 0;
            for (int l = 0; l < 4; l++) {
                const int to = l == 3 ? deep : tmin(deep, tmax(l + 1, (int)(deep * TO[l] + .5f)));
                if (to > from) wall(y + dir * from * B, y + dir * to * B, LAYER[l]);
                from = tmax(from, to);
            }
        }
    }
    for (int z = 0; z < n; z++)
        for (int x = 0; x < n; x++) { // the underside, a row at a time
            if (!in(x, z)) continue;
            const int x0 = x;
            while (in(x + 1, z)) x++;
            quad(V(x0 * B, far_, z * B), V((x + 1) * B, far_, z * B), V((x + 1) * B, far_, (z + 1) * B), V(x0 * B, far_, (z + 1) * B), V(0, dir, 0), LAYER[3]);
        }
}
// The earth under a cut-out piece: walls down from the edge in layers, and a lid.
static void plinth(const TileData& t, const Cut& c, float thick, std::vector<Vtx>& out) {
    out.clear();
    if (!c.on || t.h.empty()) return;
    if (!t.col.empty()) {
        plinthBlocks(t, c, thick, out);
        return;
    }
    std::vector<vec3> rim;
    int n = c.round ? 256 : 4 * tmax(8, (int)(c.half * 2));
    for (int i = 0; i < n; i++) {
        float x, z;
        if (c.round) {
            x = c.x + cosf(2 * PI * i / n) * c.half;
            z = c.z + sinf(2 * PI * i / n) * c.half;
        } else {
            int q = n / 4, s = i / q;
            float k = -c.half + 2 * c.half * (i % q) / q;
            x = c.x + (s == 0 ? k : s == 1 ? c.half : s == 2 ? -k : -c.half);
            z = c.z + (s == 0 ? -c.half : s == 1 ? k : s == 2 ? c.half : -k);
        }
        rim.push_back(V(x, t.ground(x, z), z));
    }
    float dir = t.hang ? 1.0f : -1.0f, far_ = rim[0].y;
    for (vec3 p : rim) far_ = t.hang ? tmax(far_, p.y) : tmin(far_, p.y);
    far_ += dir * thick;
    static const vec3 LAYER[4] = { { .36f, .30f, .20f }, { .50f, .41f, .32f }, { .42f, .36f, .33f }, { .33f, .30f, .31f } };
    auto put = [&](vec3 a, vec3 b, vec3 q, vec3 nn, vec3 col) {
        vec3 k[3] = { a, b, q };
        for (int i = 0; i < 3; i++) {
            Vtx v = { { k[i].x, k[i].y, k[i].z },
                      { (int8_t)(nn.x * 127), (int8_t)(nn.y * 127), (int8_t)(nn.z * 127), 0 },
                      { (u8)(col.x * 255), (u8)(col.y * 255), (u8)(col.z * 255), 0 } };
            out.push_back(v);
        }
    };
    for (int i = 0; i < n; i++) {
        vec3 a = rim[i], b = rim[(i + 1) % n], o0 = V((a.x + b.x) * .5f - c.x, 0, (a.z + b.z) * .5f - c.z);
        if (t.water <= tmin(a.y, b.y) || t.see > 0) continue; // the side of the water, as if behind glass. Clear water is drawn by the shaders
        vec3 up0 = V(a.x, tmax(a.y, t.water), a.z), up1 = V(b.x, tmax(b.y, t.water), b.z);
        put(a, b, up1, norm(o0), t.waterCol * .8f);
        put(a, up1, up0, norm(o0), t.waterCol * .8f);
    }
    for (int i = 0; i < n; i++) {
        vec3 a = rim[i], b = rim[(i + 1) % n], o = norm(V((a.x + b.x) * .5f - c.x, 0, (a.z + b.z) * .5f - c.z));
        if (!c.round) o = fabsf(o.x) > fabsf(o.z) ? V(o.x > 0 ? 1.0f : -1.0f, 0, 0) : V(0, 0, o.z > 0 ? 1.0f : -1.0f);
        float da = 0, db = 0;
        for (int l = 0; l < 4; l++) {
            static const float TO[4] = { .06f, .34f, .72f, 1 };
            float ea = (far_ - a.y) * TO[l], eb = (far_ - b.y) * TO[l];
            vec3 p0 = a + V(0, da, 0), p1 = b + V(0, db, 0), p2 = b + V(0, eb, 0), p3 = a + V(0, ea, 0);
            put(p0, p1, p2, o, LAYER[l]);
            put(p0, p2, p3, o, LAYER[l]);
            da = ea;
            db = eb;
        }
        put(V(a.x, far_, a.z), V(b.x, far_, b.z), V(c.x, far_, c.z), V(0, dir, 0), LAYER[3]);
    }
}

// ---- skies
enum { SK_AZ, SK_EL, SK_NIGHT, SK_WARM, SK_CLOUD, SK_LEVEL, SK_WIND, SK_WHERE, SK_HAZE, SK_POS, SK_SIZE, SK_POWER,
       SK_KIND, SK_THICK, SK_GLOOM, SK_FALL, SK_MUCH, SK_FOG, SK_FOGH, SK_BOLT, SK_WET, SK_LIES, SK_BOW, SK_AURORA, // weather: weather.h
       SK_PLANES, SK_BALLOONS, SK_BIRDS, SK_FLYH,                                                                   // who flies about: air.h
       SK_NEBULA, SK_NEBHUE, SK_METEORS, SK_GALAXY,                                                                 // what shines far behind it: shaders/space.glsl
       SK_SHINE,                                                                                                    // bright things glow: post.frag
       SK_N };
struct SkyR {
    int id; // below 100: made from a palette. 100 and up: a picture, hdri file id-100
    float v[SK_N];
    int own;    // 1: its colors were changed by hand
    vec3 c[10]; // and these are they
    int n;      // more suns and planets: orbs.h. The places behind the last one are all zero
    Orb orb[MAXORB];
    float u[UX_N]; // knobs of a UniverseBox sky: ubxsky.h. All zero for the others
};
struct SkyPal {
    const char *name, *project;
    vec3 c[10]; // horizon away, horizon at the sun, overhead, below, sun, cloud shade, cloud lit, sunlight, bounce, top light
    float night;
};
