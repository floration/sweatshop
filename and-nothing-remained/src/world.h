// world.h - the seamless map. The world is a torus: 512 m on a side, every lookup wraps,
// so there is no edge and no corner to camp in.
#pragma once
#include "base.h"
#include <unordered_set>
#include <algorithm>

static const int   HN = 256;          // height samples per side
static float CELL = 2.0f;             // metres per sample
static float WORLD = HN * CELL;       // 512 m; murk and skiibal shrink it to 256 (setWorldSize), the rest keep 512
static inline void setWorldSize(float w) { WORLD = w; CELL = w / HN; }
static inline int perOf(int f) { int p = (int)(f * WORLD / 512.0f + .5f); return p < 1 ? 1 : p; }   // a noise frequency (cycles across the map) for this map size, so features keep their size in metres

static inline float wrapPos(float a) { a = fmodf(a, WORLD); if (a < 0) a += WORLD; return a >= WORLD ? 0 : a; }
static inline float wrapDelta(float d) { return d - WORLD * floorf(d / WORLD + 0.5f); }
static inline vec3 delta(vec3 to, vec3 from) { return V(wrapDelta(to.x - from.x), to.y - from.y, wrapDelta(to.z - from.z)); }
static inline vec3 canon(vec3 p) { return V(wrapPos(p.x), p.y, wrapPos(p.z)); }

enum MeshId {
    M_PELVIS, M_TORSO, M_HEAD, M_UARM, M_LARM, M_THIGH, M_SHIN, M_CLOAK,
    M_RIFLE, M_PISTOL, M_VARM,
    M_TREE0, M_TREE1, M_TREE2, M_ROCK0, M_ROCK1, M_REEDS0, M_REEDS1, M_WALL, M_HEDGE, M_TRUCK, M_POST,
    M_PYLON, M_WIRE, M_ISLAND, M_RAMP, M_CRYSTAL, M_DRONE, M_ROTOR, M_SKULL, M_BONE, M_TOWER, M_LAUNCHER, M_SKI, M_WSKULL, M_SPIKE, M_CROWN, M_LAVA, M_GRATE, M_RPG, M_ROCKET,
    M_CAR_FLAT, M_CAR_BOX, M_CAR_TANK, M_CAR_GOND, M_CAR_HOP, M_CRATE, M_BAT, M_CACTUS, M_TPOLE,
    M_SEDAN, M_HATCH, M_LAMP, M_BALLOON, M_KNIFE, M_MOON, M_SMG, M_GLOVE, M_SNOWBALL,
    M_FIST, M_PALM, M_BOOT,   // more of the clay soldier: a closed hand, an open one, the foot
    M_BOLT, M_SMAG, M_PSLIDE, M_PMAG, M_REVOLVER, M_RCYL, M_RAIL, M_GREN,   // the moving parts of the guns (rifle bolt, magazines, pistol slide, revolver cylinder), and the newer weapons
    M_GUNR, M_GUNL, M_GUNP, M_HANDR, M_HANDL, M_HANDP,   // hands sculpted round the guns' shared grip, in the gun's own space: trigger hand, the one under a fore-end, the one supporting a pistol. GUN: yours, with a sleeve. HAND: other people's
    M_BLOCK,   // blackout: a plain unit box, scaled to size; the shader makes it concrete
    M_DISC,    // moons: a frisbee
    M_TRUNK, M_LIMB, M_LEAVES, M_VINE, M_FUNGUS,   // canopy: 12 m of trunk, a branch, a spray of big leaves, a hanging vine, glowing shelf mushrooms
    M_SNIPER, M_THERMO,   // this game's own two rifles (tools/rifles.py)
    M_PIPE, M_DARK, M_DISH,   // the sky structure (skyzone.h): a unit cylinder, a unit box of dark glass, a satellite dish, all scaled when drawn
    M_SPIKED,   // the iron warden's metal ball, 1 m to the middle of its shell
    // what stands around inside buildings and tunnels (propmesh.h), listed with their sizes in rooms.h
    M_DECKRAIL, M_STEPS1, M_STEPS2, M_STEPS3, M_XCRATE, M_XBROKEN, M_XPALLET, M_XBARREL, M_XBARRELS, M_XGIRDER,
    M_XFUSE, M_XCABINET, M_XTRANSFORMER, M_XGENERATOR, M_XDESK, M_XTV, M_XREEL, M_XPUMP, M_XBOILER, M_XTANK, M_XLATHE, M_XPRESS, M_XVALVE, M_XGAUGES, M_XFAN,
    M_XPIPE, M_XPIPES, M_XBIGPIPE, M_XBEND, M_XBROKENPIPE, M_XDUCT, M_XCABLES, M_XCOIL, M_XTRAY, M_XCHAIN,
    M_XTABLE, M_XTABLEOVER, M_XBENCH, M_XCHAIR, M_XCHAIRDOWN, M_XSHELF, M_XLOCKER, M_XMATTRESS, M_XSINK,
    M_XBUCKET, M_XCANS, M_XPOTS, M_XTOOLBOX, M_XTOOLS, M_XJERRY, M_XGAS, M_XTRASH, M_XBAGS, M_XRUBBLE, M_XPLANKS, M_XTIRES, M_XPAPERS, M_XSCRAP,
    M_XSKULL, M_XSKULLS, M_XBONES, M_XSKELETON, M_XBODYBAG, M_XHUNG, M_XFIREBARREL, M_XFIREPILE, M_XCANDLES,
    M_XLAMP, M_XTUBE, M_XCAGE, M_XWORK, M_XALARM, M_XWINDOW, M_XHOLE,
    M_XBARS, M_XCONVEYOR, M_XVAT, M_XHOIST, M_XOUTFALL, M_XDRAIN, M_XNEST, M_XSTUB, M_XDRIP,
    M_XPIPEEND0, M_XPIPEEND1, M_XPIPESEND0, M_XPIPESEND1, M_XTRAYEND0, M_XTRAYEND1, M_XDUCTEND,
    M_OCAR, M_OHEDGEHOG, M_OBAGS, M_OBARRIER, M_OCULVERT, M_OLOG, M_OSTUMP, M_OTOWER, M_OSIGN, M_OLAMP, M_OGRAVE, M_OCART, M_OFENCE, M_OCHIMNEY,   // outside (yardmesh.h), listed in yard.h
  // what comes by itself where a pipe, a tray or a duct stops. 0: on its left side, 1: on its right
    M_PODIN, M_PODOUT, M_PODDOOR, M_PODCRT, M_PODEYE, M_PODBALL, M_PODALL, M_XCRT,   // the capsule, its parts, all of it, and the console with a screen (podmesh.h)
    M_COUNT
};
static_assert(M_COUNT < 255, "Prop::mesh is a byte");
enum { MT_NONE, MT_SETS = 1, MT_STEEL = 15, MT_DECK, MT_GRIME, MT_LAMP };   // Prop::look, what it's made of. from MT_SETS on: one of the texture sets for rooms (SET_ in rooms.h). STEEL: painted once, rusty now, in its tint. DECK: a grating you see through. GRIME: a model out of propmesh.h. LAMP: that too, but it's drawn together with its light
static const int M_NONE = 255;  // there, but nothing to see: the slope under some stairs, what keeps you behind a railing

// Two maps. The hills are the old murk: rain, lightning, barbed wire and acid. Frost is ice islands over nothing.
enum MapId { MAP_HILLS, MAP_FROST, MAP_SKY, MAP_COUNT };   // MAP_SKY: no ground at all, only what's built (skyzone.h)
static const char* MAP_NAME[MAP_COUNT] = { "hills", "frost", "sky" };

#include "hull.h"
static Hull HULL[M_COUNT];   // of everything that stands around, by its mesh. Where there is one, only what you can see of it stops bullets, looks and (shape 3) bodies: the sizes in the Prop are only for the rest
enum { TR_ALL, TR_SIGHT, TR_BULLET };   // what's flying in World::trace. A look and a bullet go through the holes in a grating, a grenade doesn't. Only a look gets stuck in the reeds
struct Prop {
    u8 mesh; u8 shape;      // shape: 0 none, 1 upright cylinder, 2 sphere, 3 oriented box, 4 soft (blocks sight, not bullets), 6 ramp (a box you can ski up), 7 a railing (stops bodies, not looks or bullets), 8 only stops looks and bullets
    vec3 pos; float yaw, scale, tilt;
    float r, h;             // cylinder / sphere / soft; ramp: rise
    vec3 half;              // box half extents, centre at pos + (0,half.y,0)
    float bound;            // radius for culling
    u8 look; vec3 tint; float under;   // inside: MT_, the color of its paint (black: as it is), and how dark the ground under it is
};
struct Island { vec3 pos; float r, h, yaw; };   // pos is the middle of the flat top; underneath it narrows to a point h below
struct Wire { vec3 a, b; };                      // a coil of barbed wire between two stakes
struct Pool { vec3 pos; float r, deep; };        // acid: the middle of its surface, how far it reaches, how deep it is there

struct World {
    float ledge = .05f;                       // how high a floor's edge may be before it's a wall instead of a step
    u32 seed; int map; float wireK = 1;      // wireK: how many fence lines generate() strings, 1 is murk's
    float h[HN * HN]; std::vector<float> solid;   // solid: inside, what stops the light over every square meter (inside.h)
    std::vector<Prop> props; std::vector<Island> isl; std::vector<Wire> wires; std::vector<Pool> pools;
    static const int BN = 32;                 // buckets per side (16 m on the big map, 8 m on the small one)
    static float BS() { return WORLD / BN; }
    std::vector<int> bucket[BN * BN];

    // Island profile: full width for the top 30%, then a cone down to a point.
    static float islRad(const Island& s, float t) { return t < .3f ? s.r : s.r * lerpf(1.0f, .12f, (t - .3f) / .7f); }
    bool inIsland(const Island& s, vec3 p) const { vec3 d = delta(p, s.pos); if (d.y > 0 || d.y < -s.h) return false; float q = islRad(s, -d.y / s.h); return d.x * d.x + d.z * d.z < q * q; }
    int islandUnder(vec3 p) const { int best = -1; float by = -1e9f; for (size_t i = 0; i < isl.size(); i++) { vec3 d = delta(p, isl[i].pos); if (d.x * d.x + d.z * d.z < isl[i].r * isl[i].r && d.y > -0.8f && isl[i].pos.y > by) { by = isl[i].pos.y; best = (int)i; } } return best; }
    // Ground under a point, ignoring props: the hills, or the top of the island you are over.
    float below(vec3 p) const { if (map != MAP_FROST) return height(p.x, p.z); int i = islandUnder(p); return i >= 0 ? isl[i].pos.y : height(p.x, p.z); }

    float at(int x, int z) const { return h[(z & (HN - 1)) * HN + (x & (HN - 1))]; }

    // Exactly the triangulation the GPU draws, so feet and bullets agree with the picture.
    float height(float x, float z) const {
        float gx = x / CELL, gz = z / CELL; int ix = (int)floorf(gx), iz = (int)floorf(gz);
        float fx = gx - ix, fz = gz - iz;
        float b = at(ix + 1, iz), c = at(ix, iz + 1);
        if (fx + fz <= 1) { float a = at(ix, iz); return a + (b - a) * fx + (c - a) * fz; }
        float d = at(ix + 1, iz + 1); return d + (c - d) * (1 - fx) + (b - d) * (1 - fz);
    }
    vec3 normal(float x, float z) const {
        float e = 1.0f; return norm(V(height(x - e, z) - height(x + e, z), 2 * e, height(x, z - e) - height(x, z + e)));
    }

    static float fade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
    static float grad(u32 hsh, float x, float y) { float a = (hsh & 0xffff) * (2 * PI / 65536.0f); return cosf(a) * x + sinf(a) * y; }
    // Gradient noise on a lattice that repeats every `per` cells: this is what makes the hills tile.
    static float pnoise(float x, float y, int per, u32 sd) {
        int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy;
        int x0 = ((ix % per) + per) % per, y0 = ((iy % per) + per) % per, x1 = (x0 + 1) % per, y1 = (y0 + 1) % per;
        float u = fade(fx), v = fade(fy);
        float a = grad(hash2(x0, y0, sd), fx, fy), b = grad(hash2(x1, y0, sd), fx - 1, fy);
        float c = grad(hash2(x0, y1, sd), fx, fy - 1), d = grad(hash2(x1, y1, sd), fx - 1, fy - 1);
        return lerpf(lerpf(a, b, u), lerpf(c, d, u), v) * 1.5f;
    }

    void addProp(Prop p) {
        p.pos = canon(p.pos); int id = (int)props.size(); props.push_back(p);
        if (p.shape) { int bx = (int)(p.pos.x / BS()) & (BN - 1), bz = (int)(p.pos.z / BS()) & (BN - 1); bucket[bz * BN + bx].push_back(id); }
    }

    // Drop every prop kill() says to, and rebuild the buckets (prop ids change).
    template<class F> void removeProps(F kill) {
        std::vector<Prop> keep; keep.reserve(props.size()); for (size_t i = 0; i < props.size(); i++) if (!kill(props[i])) keep.push_back(props[i]);
        props.clear(); for (int i = 0; i < BN * BN; i++) bucket[i].clear(); for (size_t i = 0; i < keep.size(); i++) addProp(keep[i]);
    }
    // Clear a patch of ground: barbed wire (and its stakes) and acid within `hazR`, anything solid within `solidR`.
    void clearAround(vec3 c, float hazR, float solidR) {
        std::vector<Wire> wk; for (size_t i = 0; i < wires.size(); i++) { vec3 a = delta(wires[i].a, c), ab = wires[i].b - wires[i].a; float L2 = ab.x * ab.x + ab.z * ab.z, t = L2 > 1e-6f ? clampf(-(a.x * ab.x + a.z * ab.z) / L2, 0, 1) : 0; float dx = a.x + ab.x * t, dz = a.z + ab.z * t; if (dx * dx + dz * dz > hazR * hazR) wk.push_back(wires[i]); } wires = wk;
        std::vector<Pool> pk; for (size_t i = 0; i < pools.size(); i++) { vec3 d = delta(pools[i].pos, c); float r = hazR + pools[i].r; if (d.x * d.x + d.z * d.z > r * r) pk.push_back(pools[i]); } pools = pk;
        removeProps([&](const Prop& q) { vec3 d = delta(q.pos, c); float h2 = d.x * d.x + d.z * d.z; if (q.mesh == M_POST) return h2 < hazR * hazR; float r = solidR + (q.shape ? q.bound * .4f : 0); return q.shape != 0 && h2 < r * r; });
    }

    void generate(u32 s, int m = MAP_HILLS) {
        seed = s; map = m; props.clear(); isl.clear(); wires.clear(); pools.clear(); for (int i = 0; i < BN * BN; i++) bucket[i].clear();
        bool snow = map == MAP_FROST; if (snow) s = s * 31u + 7u;   // frost: the same wrapping hills, a different shape, under snow
        for (int z = 0; z < HN; z++) for (int x = 0; x < HN; x++) {
            float u = x / (float)HN, v = z / (float)HN;
            // bend the domain a little (periodically) so the hills are not a regular egg box
            int f4 = perOf(4), f8 = perOf(8), f20 = perOf(20), f64 = perOf(64);   // the same size of hill in metres on either size of map
            float wu = u + 0.035f * 4 / f4 * pnoise(u * f4, v * f4, f4, s + 11), wv = v + 0.035f * 4 / f4 * pnoise(u * f4, v * f4, f4, s + 12);
            float big = pnoise(wu * f4, wv * f4, f4, s + 1);
            float mid = pnoise(wu * f8, wv * f8, f8, s + 2);
            float sml = pnoise(u * f20, v * f20, f20, s + 3);
            float trash = pnoise(u * f64, v * f64, f64, s + 4);
            float e = (big * 19.0f + mid * 10.0f + sml * 2.2f) * (snow ? 1.2f : 1.0f) + trash * 0.35f;
            h[z * HN + x] = e;
        }
        u32 r = s * 747796405u + 2891336453u; if (!r) r = 1;
        auto place = [&](float maxSlope, float clear, vec3& out) {
            for (int k = 0; k < 40; k++) {
                float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD;
                if (normal(x, z).y < maxSlope) continue;
                vec3 p = V(x, height(x, z), z); bool ok = true;
                nearby(p, 14, [&](const Prop& q) { vec3 d = delta(q.pos, p); float m = clear + q.bound * 0.6f; if (d.x * d.x + d.z * d.z < m * m) ok = false; });   // the widest is 13.2 m
                if (ok) { out = p; return true; }
            }
            return false;
        };
        vec3 p; const float A = (WORLD / 512) * (WORLD / 512); auto cnt = [&](int n) { return (int)(n * A + .5f); };   // as many things per square metre whatever the map size
        for (int i = 0; i < cnt(14); i++) if (place(0.96f, 5, p)) {
            Prop q = {}; q.mesh = M_TRUCK; q.shape = 3; q.pos = p - V(0, 0.15f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 1; q.half = V(1.1f, 1.05f, 2.7f); q.bound = 3.2f; addProp(q);
        }
        for (int i = 0; i < cnt(34); i++) if (place(0.93f, 4, p)) {          // broken walls, usually two at a corner
            float yaw = rnd01(r) * 2 * PI;
            for (int k = 0; k < (rnd01(r) < 0.6f ? 2 : 1); k++) {
                Prop q = {}; q.mesh = M_WALL; q.shape = 3; float a = yaw + k * PI * 0.5f;
                vec3 o = k ? V(cosf(yaw) * 2.2f + sinf(yaw) * 2.4f, 0, sinf(yaw) * 2.2f - cosf(yaw) * 2.4f) : V(0, 0, 0);
                q.pos = p + o; q.pos.y = height(q.pos.x, q.pos.z) - 0.5f; q.yaw = a; q.scale = 1; q.half = V(2.2f, 1.15f, 0.2f); q.bound = 2.6f; addProp(q);
            }
        }
        for (int i = 0; i < cnt(150); i++) if (place(0.80f, 3, p)) {
            Prop q = {}; q.mesh = (u8)(M_TREE0 + rnd32(r) % 3); q.shape = 1; q.pos = p - V(0, 0.15f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 0.75f + rnd01(r) * 0.7f;
            q.r = 0.17f * q.scale; q.h = 5.5f * q.scale; q.tilt = (rnd01(r) - 0.5f) * 0.18f; q.bound = 6 * q.scale; addProp(q); props.back().bound = 6 * q.scale;
        }
        for (int i = 0; i < cnt(170); i++) if (place(0.5f, 2, p)) {
            Prop q = {}; q.mesh = (u8)(M_ROCK0 + rnd32(r) % 2); q.shape = 2; q.scale = 0.45f + rnd01(r) * rnd01(r) * 1.7f; q.yaw = rnd01(r) * 2 * PI;
            q.pos = p + V(0, 0.1f * q.scale, 0); q.r = 0.86f * q.scale; q.bound = 1.2f * q.scale; addProp(q);
        }
        if (snow) {   // ice crystals jutting from the snow, and ramps for jumps
            for (int i = 0; i < cnt(90); i++) if (place(0.85f, 3, p)) { Prop q = {}; q.mesh = M_CRYSTAL; q.shape = 1; q.pos = p - V(0, .2f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 0.7f + rnd01(r) * 0.9f; q.r = .45f * q.scale; q.h = 4.2f * q.scale; q.bound = 4 * q.scale; addProp(q); }
            for (int i = 0; i < cnt(30); i++) if (place(0.93f, 4, p)) { float a = rnd01(r) * 2 * PI; float hz = 3.2f + rnd01(r) * 1.5f, hx = 1.6f + rnd01(r) * .6f, rise = 1.2f + rnd01(r) * 1.0f;
                Prop q = {}; q.mesh = M_RAMP; q.shape = 6; q.pos = p; q.pos.y = tmin(height(p.x - sinf(a) * hz, p.z + cosf(a) * hz), height(p.x + sinf(a) * hz, p.z - cosf(a) * hz)) - .05f; q.yaw = a; q.scale = 1; q.h = rise; q.half = V(hx, rise * .5f, hz); q.bound = hz + 1; addProp(q); }
        }
        for (int i = 0; i < (snow ? 0 : cnt(40)); i++) if (place(0.9f, 2, p)) {
            Prop q = {}; q.mesh = M_HEDGE; q.shape = 2; q.scale = 1; q.yaw = rnd01(r) * 2 * PI; q.pos = p + V(0, 0.45f, 0); q.r = 0.35f; q.bound = 1.3f; addProp(q);
        }
        for (int i = 0; i < (snow ? 0 : cnt(420)); i++) {                     // reed beds grow in drifts
            float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD;
            if (pnoise(x / 32, z / 32, perOf(16), s + 9) < 0.12f || normal(x, z).y < 0.85f) continue;
            for (int k = 0; k < 3; k++) {
                float px = x + (rnd01(r) - 0.5f) * 5, pz = z + (rnd01(r) - 0.5f) * 5;
                Prop q = {}; q.mesh = (u8)(M_REEDS0 + rnd32(r) % 2); q.shape = 4; q.scale = 0.75f + rnd01(r) * 0.5f; q.yaw = rnd01(r) * 2 * PI;
                q.pos = V(px, height(px, pz) - 0.1f, pz); q.r = 1.0f * q.scale; q.h = 1.7f * q.scale; q.bound = 2.2f; addProp(q);
            }
        }
        const int n0 = cnt(26), n1 = (int)(26 * A * wireK + .5f); u32 after = r;   // wireK: how much of it. However much, everything placed after it stays where it was
        for (int i = 0; i < tmax(n0, n1); i++) {                              // fence lines: leaning stakes strung with barbed wire. It bites.
            if (i == n0) after = r; const bool put = i < n1; float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD, a = rnd01(r) * 2 * PI; bool prev = false; vec3 last = V(0, 0, 0);
            for (int k = 0; k < 9; k++) {
                if (rnd01(r) < 0.2f) { prev = false; continue; }
                float px = x + cosf(a) * k * 2.6f, pz = z + sinf(a) * k * 2.6f;
                Prop q = {}; q.mesh = M_POST; q.shape = 0; q.scale = 0.85f + rnd01(r) * 0.3f; q.yaw = rnd01(r) * 2 * PI; q.tilt = (rnd01(r) - 0.5f) * 0.5f;
                q.pos = V(px, height(px, pz) - 0.1f, pz); q.bound = 1.5f; if (put) addProp(q);
                vec3 here = canon(V(px, height(px, pz), pz)); if (prev && put) { Wire w = { last, last + delta(here, last) }; wires.push_back(w); } prev = true; last = here;
            }
        }
        if (n1 > n0) r = after;
        for (int i = 0; i < cnt(46); i++) if (place(0.9f, 6, p)) {            // old telegraph poles: something to swing from
            Prop q = {}; q.mesh = M_PYLON; q.shape = 1; q.pos = p - V(0, 0.3f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 1; q.r = 0.2f; q.h = 11.5f; q.tilt = 0; q.bound = 12; addProp(q);
        }
        // (no acid pools any more)
    }

    // Frost: islands of packed snow and ice over a drop with no bottom. The heights are far below, out of sight.
    void frost(u32 s) {
        for (int i = 0; i < HN * HN; i++) h[i] = -300;
        u32 r = s * 2654435761u + 977u; if (!r) r = 1;
        for (int k = 0; k < 12000 && isl.size() < 170; k++) {   // enough to fill the whole wrapped square, so it carries on in every direction
            float rad = 7 + rnd01(r) * rnd01(r) * 16, x = rnd01(r) * WORLD, z = rnd01(r) * WORLD; vec3 c = V(x, 0, z); bool ok = true, near_ = isl.empty();
            for (size_t i = 0; i < isl.size() && ok; i++) { vec3 d = delta(isl[i].pos, c); float g = sqrtf(d.x * d.x + d.z * d.z) - isl[i].r - rad; if (g < 5) ok = false; if (g < 34) near_ = true; }
            if (!ok || !near_) continue;
            c.y = 26 * pnoise(x / WORLD * 4, z / WORLD * 4, 4, s + 5) + 12 * pnoise(x / WORLD * 12, z / WORLD * 12, 12, s + 6) + (rnd01(r) - .5f) * 22;   // tiers: neighbours sit well above and below each other
            Island q = { canon(c), rad, rad * (0.8f + rnd01(r) * 0.7f), rnd01(r) * 2 * PI }; isl.push_back(q);
        }
        for (size_t i = 0; i < isl.size(); i++) {
            const Island& s0 = isl[i]; vec3 c = s0.pos; int nThings = (int)(s0.r * s0.r / 40);
            auto onTop = [&](float maxR, vec3& out) { for (int k = 0; k < 20; k++) { float a = rnd01(r) * 2 * PI, d = sqrtf(rnd01(r)) * maxR; vec3 p = c + V(cosf(a) * d, 0, sinf(a) * d); bool ok = true; for (size_t j = 0; j < props.size() && ok; j++) if (props[j].shape) { vec3 e = delta(props[j].pos, p); if (e.x * e.x + e.z * e.z < (props[j].bound * .7f + 2) * (props[j].bound * .7f + 2)) ok = false; } if (ok) { out = canon(p); return true; } } return false; };
            vec3 p;
            if (s0.r > 10 && rnd01(r) < 0.75f) {   // a ramp aimed off the edge, for skiing across the gap
                float a = rnd01(r) * 2 * PI; vec3 dir = V(sinf(a), 0, -cosf(a)); float hz = 3.2f + rnd01(r) * 1.5f, hx = 1.6f + rnd01(r) * .6f, rise = 1.4f + rnd01(r) * 1.1f;
                Prop q = {}; q.mesh = M_RAMP; q.shape = 6; q.pos = canon(c + dir * (s0.r - hz - 0.4f)); q.pos.y = c.y; q.yaw = a; q.scale = 1; q.h = rise; q.half = V(hx, rise * .5f, hz); q.bound = hz + 1; addProp(q);
            }
            for (int k = 0; k < nThings; k++) if (onTop(s0.r - 1.5f, p)) {
                float u = rnd01(r);
                if (u < 0.35f) { Prop q = {}; q.mesh = M_CRYSTAL; q.shape = 1; q.pos = p - V(0, .2f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 0.7f + rnd01(r) * 0.9f; q.r = .45f * q.scale; q.h = 4.2f * q.scale; q.bound = 4 * q.scale; addProp(q); }
                else if (u < 0.65f) { Prop q = {}; q.mesh = M_WALL; q.shape = 3; q.pos = p - V(0, .5f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 1; q.half = V(2.2f, 1.15f, .2f); q.bound = 2.6f; addProp(q); }
                else { Prop q = {}; q.mesh = (u8)(M_ROCK0 + rnd32(r) % 2); q.shape = 2; q.scale = .6f + rnd01(r) * 1.1f; q.yaw = rnd01(r) * 2 * PI; q.pos = p + V(0, .1f * q.scale, 0); q.r = .86f * q.scale; q.bound = 1.2f * q.scale; addProp(q); }
            }
        }
    }
    // Slope physics wants the surface under your feet: hill, island top, or ramp.
    vec3 surfNormal(vec3 p) const {
        vec3 n = map == MAP_FROST && !isl.empty() ? V(0, 1, 0) : normal(p.x, p.z);
        nearby(p, 4, [&](const Prop& q) { if (q.shape != 6) return; vec3 d = -delta(q.pos, p); float c = cosf(q.yaw), s = sinf(q.yaw), lx = d.x * c + d.z * s, lz = -d.x * s + d.z * c;
            if (fabsf(lx) < q.half.x && fabsf(lz) < q.half.z) { float k = q.h / (2 * q.half.z), top = q.h * (q.half.z - lz) / (2 * q.half.z); if (d.y > top - .3f && d.y < top + .5f) { vec3 l = norm(V(0, 1, k)); n = V(-s * l.z, l.y, c * l.z); } } });
        return n;
    }

    template<class F> void nearby(vec3 p, float radius, F f) const {
        float bs = BS(); int r = (int)ceilf((radius + 4) / bs), bx = (int)floorf(p.x / bs), bz = (int)floorf(p.z / bs);
        if (r > BN / 2 - 1) r = BN / 2 - 1;
        for (int z = -r; z <= r; z++) for (int x = -r; x <= r; x++) {
            const std::vector<int>& b = bucket[((bz + z) & (BN - 1)) * BN + ((bx + x) & (BN - 1))];
            for (size_t i = 0; i < b.size(); i++) f(props[b[i]]);
        }
    }

    // Segment a->a+d against one prop. Returns hit fraction or 2.
    static vec3 sized(const Prop& p) { return p.mesh == M_DISH ? V(p.half.x, p.half.y * 2, p.half.z) : V(p.scale, p.scale, p.scale); }   // how big it's drawn (drawWorld in main.cpp)
    static vec3 into(const Prop& p, vec3 v) {   // a direction, or a place seen from p.pos, as its mesh sees it
        const float c = cosf(p.yaw), s = sinf(p.yaw); vec3 q = V(v.x * c + v.z * s, v.y, -v.x * s + v.z * c); if (p.tilt != 0) { const float C = cosf(p.tilt), S = sinf(p.tilt); q = V(q.x, q.y * C + q.z * S, q.z * C - q.y * S); } const vec3 k = sized(p); return V(q.x / k.x, q.y / k.y, q.z / k.z); }
    static bool real(const Prop& p) { return p.mesh < M_COUNT && HULL[p.mesh].made; }
    static float hitProp(const Prop& p, vec3 a, vec3 d, int how) {
        const bool soft = how == TR_SIGHT; vec3 o = -delta(p.pos, a);   // ray start relative to prop
        if (p.shape == 7 || (p.shape == 4 && !soft)) return 2; if (real(p)) return HULL[p.mesh].hit(into(p, o), into(p, d)); if (p.mesh == M_NONE || (p.look == MT_DECK && how != TR_ALL)) return 2;   // the slope you walk on under some stairs, or a grating
        if (p.shape == 2) {
            float A = dot(d, d), B = dot(o, d), C = dot(o, o) - p.r * p.r; if (C < 0) return 0; float D = B * B - A * C;
            if (D < 0 || B > 0 || A < 1e-9f) return 2; float t = (-B - sqrtf(D)) / A; return t <= 1 ? t : 2;
        }
        if (p.shape == 1 || (p.shape == 4 && soft)) {
            float A = d.x * d.x + d.z * d.z, B = o.x * d.x + o.z * d.z, C = o.x * o.x + o.z * o.z - p.r * p.r; float t;
            if (C < 0) { if (p.shape == 4) return 2; t = 0; } else { float D = B * B - A * C; if (D < 0 || B > 0 || A < 1e-9f) return 2; t = (-B - sqrtf(D)) / A; }
            if (t > 1) return 2; float y = o.y + d.y * t; return (y >= -0.02f && y <= p.h) ? t : 2;
        }
        if (p.shape == 3 || p.shape == 6 || p.shape == 8) {
            float c = cosf(p.yaw), s = sinf(p.yaw);
            float O[3] = { o.x * c + o.z * s, o.y - p.half.y, -o.x * s + o.z * c }, D[3] = { d.x * c + d.z * s, d.y, -d.x * s + d.z * c }, H[3] = { p.half.x, p.half.y, p.half.z };
            float t0 = 0, t1 = 1;
            for (int i = 0; i < 3; i++) {
                if (fabsf(D[i]) < 1e-9f) { if (fabsf(O[i]) > H[i]) return 2; continue; }
                float a0 = (-H[i] - O[i]) / D[i], a1 = (H[i] - O[i]) / D[i]; if (a0 > a1) { float q = a0; a0 = a1; a1 = q; }
                t0 = tmax(t0, a0); t1 = tmin(t1, a1); if (t0 > t1) return 2;
            }
            if (p.shape == 6) {   // only what's under the slope
                const float g = p.h / (2 * H[2]), f0 = O[1] + H[1] - p.h * .5f + g * O[2], f1 = D[1] + g * D[2]; if (fabsf(f1) < 1e-9f) { if (f0 > 0) return 2; } else { const float t = -f0 / f1; if (f1 < 0) t0 = tmax(t0, t); else t1 = tmin(t1, t); if (t0 > t1) return 2; }
            }
            return t0;
        }
        return 2;
    }

    // First solid thing along a->a+d (fraction, or 2). prop=-1 for ground.
    float trace(vec3 a, vec3 d, int how, bool* ground, const Prop* but = 0) const {   // but: one that doesn't count
        float L = len(d), best = 2; if (ground) *ground = false;
        int n = tmax(1, (int)ceilf(L / (hasCaves() ? .5f : 1.0f))); float prev = 0;
        for (int i = 1; i <= n; i++) {
            float t = i / (float)n; vec3 p = a + d * t;
            if (rock(p)) {
                float lo = prev, hi = t; for (int k = 0; k < 8; k++) { float m = (lo + hi) * 0.5f; vec3 q = a + d * m; if (rock(q)) hi = m; else lo = m; }
                best = hi; if (ground) *ground = true; break;
            }
            prev = t;
        }
        float lim = tmin(best, 1.0f); int steps = tmax(1, (int)ceilf(L * lim / 14));
        for (int i = 0; i < steps; i++) {       // walk the buckets along the segment
            vec3 s0 = a + d * (lim * i / steps), sd = d * (lim / steps); float hit = 2;
            nearby(s0 + sd * 0.5f, 8, [&](const Prop& p) { if (&p != but) hit = tmin(hit, hitProp(p, s0, sd, how)); });
            if (hit <= 1) { float t = lim * (i + hit) / steps; if (t < best) { best = t; if (ground) *ground = false; } break; }
        }
        for (size_t k = 0; k < isl.size(); k++) {   // islands: march through the ones the segment passes near, then bisect
            const Island& s = isl[k]; float lim2 = tmin(best, 1.0f), R = tmax(s.r, s.h * .5f) + 0.5f; vec3 rel = delta(s.pos - V(0, s.h * .5f, 0), a); float dd = dot(d, d), tc = dd > 1e-9f ? clampf(dot(rel, d) / dd, 0, lim2) : 0; vec3 e = rel - d * tc; if (dot(e, e) > R * R) continue;
            int n = tmax(1, (int)ceilf(L * lim2 / 0.35f)); float prev = 0; if (inIsland(s, a)) { best = 0; if (ground) *ground = true; break; }
            for (int i = 1; i <= n; i++) { float t = lim2 * i / n; if (inIsland(s, a + d * t)) { float lo = prev, hi = t; for (int j = 0; j < 8; j++) { float m = (lo + hi) * .5f; if (inIsland(s, a + d * m)) hi = m; else lo = m; } if (hi < best) { best = hi; if (ground) *ground = true; } break; } prev = t; }
        }
        if (city()) { const float t = traceCity(a, d); if (t < best) { best = t; if (ground) *ground = false; } }
        return best;
    }
    bool sees(vec3 a, vec3 b) const { return trace(a, delta(b, a), TR_SIGHT, 0) > 1; }

    // Push an upright body out of props.
    void collide(vec3& p, float rad) const {
        nearby(p, 4, [&](const Prop& q) { bump(q, p, rad); }); if (city()) pushOut(p, rad); }
    void bump(const Prop& q, vec3& p, float rad) const {   // out of one of them
            vec3 d = -delta(q.pos, p);
            if (q.shape == 1 || q.shape == 2) {
                if (q.shape == 2 ? d.y > q.r * 0.9f || d.y + 1.7f < -q.r : d.y > q.h - .05f || d.y + 1.7f < 0) return;   // over it, or way under it
                const float off = clampf(0, d.y, d.y + 1.7f), wide = q.shape == 2 ? sqrtf(tmax(0.0f, q.r * q.r - off * off)) : q.r;   // a ball is only as wide as it is at that height
                float r = wide + rad, l2 = d.x * d.x + d.z * d.z; if (l2 < r * r && l2 > 1e-6f) { float l = sqrtf(l2), k = (r - l) / l; p.x += d.x * k; p.z += d.z * k; }
            } else if (q.shape == 3 && real(q)) {   // what you see of it, from above. Low enough: a step
                const Hull& H = HULL[q.mesh]; const vec3 k = sized(q); const float step_ = map == MAP_SKY ? .34f : tmax(ledge, .25f), r = rad / k.x; if (d.y > H.hi.y * k.y || d.y + 1.7f < H.lo.y * k.y || H.top.empty()) return; vec3 l = into(q, d); if (l.x < H.lo.x - r || l.x > H.hi.x + r || l.z < H.lo.z - r || l.z > H.hi.z + r) return;
                const float feet = (d.y + step_) / k.y, head = (d.y + 1.7f) / k.y, on = H.under(l.x, l.z, 0, (d.y + .9f) / k.y); if (on * k.y > d.y + step_) { p.y = q.pos.y + on * k.y; return; }   // dropped in through the top (a fast fall skips the step): land on it, never get shoved out the side
                if (H.push(l.x, l.z, r, feet, head)) { const float c = cosf(q.yaw), s = sinf(q.yaw), x = l.x * k.x, z = l.z * k.z; p.x = q.pos.x + (x * c - z * s) + (p.x - q.pos.x - d.x); p.z = q.pos.z + (x * s + z * c) + (p.z - q.pos.z - d.z); }
            } else if (q.shape == 3 || q.shape == 6 || q.shape == 7) {
                if (d.y > q.half.y * 2 - (q.shape != 3 ? .05f : map == MAP_SKY ? .34f : ledge) || d.y + 1.7f < 0) return;   // in the sky stairs end at a floor: its edge is a step, not a wall
                float c = cosf(q.yaw), s = sinf(q.yaw), lx = d.x * c + d.z * s, lz = -d.x * s + d.z * c, hx = q.half.x, hz = q.half.z;
                if (q.shape == 6 && d.y > q.h * (hz - clampf(lz, -hz, hz)) / (2 * hz) - .45f) return;   // on the slope, not against it
                if (q.shape == 6 && d.y + 1.68f < q.h) { const float z0 = tmax(-hz, hz - 2 * hz * (d.y + 1.68f) / q.h), m = (z0 + hz) * .5f; lz -= m; hz -= m; }   // under some stairs: only where they're too low to stand
                float cx = clampf(lx, -hx, hx), cz = clampf(lz, -hz, hz), ex = lx - cx, ez = lz - cz, l2 = ex * ex + ez * ez, mx = 0, mz = 0;
                if (l2 > rad * rad) return;
                if (l2 <= 1e-8f && q.shape == 3 && d.y > q.half.y * 2 - 0.9f) { p.y = q.pos.y + q.half.y * 2; return; }   // dropped in through the top (a fast fall skips the ledge check): land on it, never get shoved out the side
                if (l2 > 1e-8f) { float l = sqrtf(l2), k = (rad - l) / l; mx = ex * k; mz = ez * k; }
                else if (hx - fabsf(lx) < hz - fabsf(lz)) mx = (lx > 0 ? 1 : -1) * (hx - fabsf(lx) + rad); else mz = (lz > 0 ? 1 : -1) * (hz - fabsf(lz) + rad);
                p.x += mx * c - mz * s; p.z += mx * s + mz * c;
            }
    }
    // Keep a 1.7 m body (feet at p) out of island rock: slide it sideways off the edge, or down out of the underside,
    // whichever is shorter. Feet within 0.9 m of a top are left alone: floorAt lifts them onto it (a ledge grab).
    bool islandPush(vec3& p, float rad, vec3& n) const {
        bool any = false;
        for (size_t i = 0; i < isl.size(); i++) {
            const Island& s = isl[i]; vec3 d = delta(p, s.pos); float hq = d.x * d.x + d.z * d.z; if (hq > (s.r + rad + 1) * (s.r + rad + 1) || d.y > -0.9f || d.y + 1.7f < -s.h) continue;
            float y1 = tmin(d.y + 1.7f, -0.01f), q = islRad(s, -y1 / s.h), hd = sqrtf(hq); if (hd >= q + rad) continue;
            float out = q + rad - hd, x = tmax(0.0f, hd - rad), t = x >= s.r ? .3f : clampf(.3f + .7f * (1 - x / s.r) / .88f, .3f, 1.0f), down = d.y + 1.7f + s.h * t;
            if (down < out || hd < 1e-3f) { p.y -= down; n = V(0, -1, 0); } else { p.x += d.x / hd * out; p.z += d.z / hd * out; n = V(d.x / hd, 0, d.z / hd); }
            any = true;
        }
        return any;
    }
    float wireNear(vec3 p, float* dist = 0) const {   // how badly the wire has you: 1 in the coil, 0 clear of it
        float best = 0, bd = 99;
        for (size_t i = 0; i < wires.size(); i++) { vec3 a = wires[i].a, ab = delta(wires[i].b, a), ap = delta(p, a); float t = clampf(dot(V(ap.x, 0, ap.z), V(ab.x, 0, ab.z)) / tmax(1e-4f, ab.x * ab.x + ab.z * ab.z), 0, 1); vec3 c = ap - ab * t; float hd = sqrtf(c.x * c.x + c.z * c.z); if (c.y > 0.95f || c.y < -0.6f) continue; bd = tmin(bd, hd); best = tmax(best, clampf((0.75f - hd) / 0.3f, 0, 1)); }
        if (dist) *dist = bd; return best;
    }
    int poolAt(vec3 p) const { for (size_t i = 0; i < pools.size(); i++) { vec3 d = delta(p, pools[i].pos); if (d.x * d.x + d.z * d.z < pools[i].r * pools[i].r && d.y < 0 && d.y > -pools[i].deep - 1) return (int)i; } return -1; }   // whose acid p is in

#include "caves.h"
#include "city.h"

    float land(float x, float z, float near_) const { return map == MAP_SKY ? floorAt(V(x, near_ + .9f, z)) : height(x, z); }   // the ground there, or in the sky the floor closest under that height. Below -100: there is none
    // Standing height: ground, or the top of a box / rock we are above.
    float floorAt(vec3 p) const {
        float f = ground(p);
        nearby(p, 4, [&](const Prop& q) {
            vec3 d = -delta(q.pos, p);
            if (q.shape == 3 && real(q)) {
                const Hull& H = HULL[q.mesh]; const vec3 k = sized(q), l = into(q, d); if (d.y > H.lo.y * k.y - .3f && !H.top.empty()) { const float t = H.under(l.x, l.z, .12f / k.x, (d.y + .25f) / k.y); if (t > -1e8f) f = tmax(f, q.pos.y + t * k.y); }
            } else if (q.shape == 3) {
                float c = cosf(q.yaw), s = sinf(q.yaw), lx = d.x * c + d.z * s, lz = -d.x * s + d.z * c, top = q.half.y * 2;
                if (fabsf(lx) < q.half.x + 0.15f && fabsf(lz) < q.half.z + 0.15f && d.y > top - 0.25f) f = tmax(f, q.pos.y + top);
            } else if (q.shape == 6) {
                float c = cosf(q.yaw), s = sinf(q.yaw), lx = d.x * c + d.z * s, lz = -d.x * s + d.z * c;
                if (fabsf(lx) < q.half.x && fabsf(lz) < q.half.z) { float top = q.h * (q.half.z - lz) / (2 * q.half.z); if (d.y > top - .45f) f = tmax(f, q.pos.y + top); }
            } else if (q.shape == 2 && q.mesh != M_HEDGE) {
                float l2 = d.x * d.x + d.z * d.z; if (l2 < q.r * q.r) { float top = sqrtf(q.r * q.r - l2); if (d.y > q.r * 0.75f) f = tmax(f, q.pos.y + top); }
            }
        });
        if (map == MAP_FROST) { int i = islandUnder(p); if (i >= 0) f = tmax(f, isl[i].pos.y); }
        return f;
    }
};
