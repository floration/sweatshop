// gen_hangtown.h - hangtown in the catalog: its world hanging, the same world standing, its objects and its skies.
// hangtown/land.h and hangtown/models.h are the game's own code; this file only turns their results into catalog parts.
#pragma once
#include "scape.h"

namespace hangtown {
#include "hangtown/land.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // models are built once: small rather than fast
#pragma optimize("gs", on)
#endif
#include "hangtown/models.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif

static int g_mesh0 = 0;
static const char* meshName(int m) {
    static const char* const A[M_STACK + 1] = { "block", "rock_a", "rock_b", "tree_green", "tree_gold", "pine", "roof", "car", "lamp", "waterfall", "smokestack" };
    static const char* const B[M_COUNT - M_TREE0F] = { "tree_green_far", "tree_gold_far", "pine_far", "dead_tree", "bush", "tuft", "flower", "stone", "stump", "vine", "roots", "mushroom", "van",
                                                       "bench", "bin", "hydrant", "letter_box", "signpost", "fence", "crates", "drums", "door", "shop_front", "balcony", "air_conditioner", "drainpipe",
                                                       "fire_escape", "planter", "water_tank", "dish", "vent", "chimney", "billboard", "catwalk_rail", "wire", "lanterns", "laundry", "crane", "crane_hook" };
    return m <= M_STACK ? A[m] : m >= M_TREE0F ? B[m - M_TREE0F] : m == M_GATE ? "gate" : "";
}
static void addMeshes() {
    const ModelBuilder& b = models();
    Library& l = lib();
    g_mesh0 = (int)l.m.size();
    u32 at = (u32)l.v.size();
    l.v.resize(at + b.v.size());
    static_assert(sizeof(hangtown::Vtx) == sizeof(::Vtx), "same layout");
    memcpy((void*)&l.v[at], b.v.data(), b.v.size() * sizeof(::Vtx));
    for (int i = 0; i < M_COUNT; i++) {
        int f = i == M_TREE0 ? M_TREE0F : i == M_TREE1 ? M_TREE1F : i == M_PINE ? M_PINEF : -1;
        MeshDef d = { meshName(i), at + b.range[i].first, b.range[i].count, b.reach[i], f < 0 ? -1 : g_mesh0 + f };
        l.m.push_back(d);
    }
}

enum { K_PAL, K_TOWN, K_SPREAD, K_TALL, K_LEDGE, K_NEON, K_ROOFS, K_WALKS, K_STACKS, K_TRIM, K_LIFE, K_LINES, K_CRANES, K_RELIEF, K_CRAGS, K_WOOD, K_GREEN, K_SPIRES, K_SPSIZE, K_ISLES, K_FALLS, K_N };
static const ParamDef KNOBS[K_N] = {
    { "colors", 0, 9, 1, "buildings" }, { "town", 0, 1, .01f, 0 },          { "town contrast", 0, 1, .01f, 0 },
    { "height", .2f, 2, .01f, 0 },      { "ledges", 0, 1, .01f, 0 },        { "neon", 0, 1, .01f, 0 },
    { "pitched roofs", 0, 1, .01f, 0 }, { "catwalks", 0, 200, 1, 0 },       { "smokestacks", 0, 100, 1, 0 },
    { "trimmings", 0, 2, .01f, "details" }, { "street things", 0, 2, .01f, 0 }, { "strings", 0, 300, 1, 0 },
    { "cranes", 0, 20, 1, 0 },
    { "hills", 0, 2.5f, .01f, "land" }, { "crags", 0, 2.5f, .01f, 0 },      { "woods", 0, 1, .01f, 0 },
    { "undergrowth", 0, 8000, 100, 0 }, { "rock spires", 0, 900, 5, 0 },    { "spire size", .3f, 2, .01f, 0 },
    { "floating islands", 0, 200, 1, 0 }, { "waterfalls", 0, 40, 1, 0 },
};
static const char* const DISTRICTS[10] = { "the neighbourhood", "old town",      "the park", "the works", "downtown",
                                           "the teeth",         "the loose end", "the root", "endless",   "the hollow" };
static void preset(int which, float* v) {
    const Theme& t = THEMES[which];
    const Dressing& d = DRESS[which];
    float q[K_N] = { (float)t.pal, t.town, t.spread, t.tall, t.ledge, t.neon, t.roofs, (float)t.walks, (float)t.stacks, 1, 1, (float)d.lines, (float)d.cranes,
                     1, 1, t.wood, (float)d.green, t.spires, t.spireSize, (float)t.isles, (float)t.falls };
    memcpy(v, q, sizeof q);
}
static void knobs(const float* v, int which, Land& l) {
    Theme t = { "", v[K_TOWN], v[K_SPREAD], v[K_TALL], v[K_WOOD], v[K_SPIRES], v[K_SPSIZE], (int)v[K_ISLES], (int)v[K_FALLS],
                (int)v[K_WALKS], (int)v[K_STACKS], v[K_NEON], v[K_LEDGE], v[K_ROOFS], (int)v[K_PAL] };
    l.own = t;
    l.relief = v[K_RELIEF];
    l.crags = v[K_CRAGS];
    l.dressId = which;
    l.dr = DRESS[which];
    float* trim[8] = { &l.dr.balcony, &l.dr.planter, &l.dr.ac, &l.dr.escape, &l.dr.shop, &l.dr.bill, &l.dr.tank, &l.dr.fence };
    for (float* q : trim) *q *= v[K_TRIM];
    l.dr.life = v[K_LIFE];
    l.dr.lines = (int)v[K_LINES];
    l.dr.cranes = (int)v[K_CRANES];
    l.dr.green = (int)v[K_GREEN];
}

static Part part(const Thing& t) {
    Part o;
    memset((void*)&o, 0, sizeof o);
    o.mesh = (u16)(g_mesh0 + t.mesh);
    o.mat = t.mat;
    o.flip = t.flip;
    o.p = t.p;
    o.yaw = t.yaw;
    o.pitch = t.pitch;
    o.s = t.s;
    o.tint = t.tint;
    o.bound = t.bound;
    o.seed = t.seed;
    o.tex = t.tex;
    o.ax = t.ax;
    o.az = t.az;
    o.ar = t.ar;
    return o;
}

// From the game's world to a tile. Standing is the hanging world turned over, a half turn round the x axis: the same streets, not a
// mirror image. The islands were the right way up already, so those are only moved; and since water that hung off the ceiling would
// now have to fall upward, the waterfalls pour off the islands instead.
static void collect(const Land& l, bool hang, bool ground, TileData& o) {
    o.reset();
    o.hang = hang;
    o.base = hang ? CEIL : 0;
    o.nBuild = l.nBuild;
    o.nRoad = l.nRoad;
    if (ground) {
        auto H = [&](int x, int z) {
            if (!l.tile || (x >= 0 && z >= 0 && x <= HN && z <= HN)) return l.h[l.I(x, z)];
            float a, b, c;
            l.field(x, z, a, b, c);
            return c;
        };
        o.h.resize(GW * GW);
        o.road.resize(GW * GW);
        o.town.resize(GW * GW);
        o.wood.resize(GW * GW);
        o.gpu.resize(GW * GW);
        o.lo = 1e9f;
        o.hi = -1e9f;
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                int k = z * GW + x, lz = hang ? z : HN - z, src = l.I(x, lz);
                float h = H(x, lz), dx = (H(x + 1, lz) - H(x - 1, lz)) / (2 * CELL), dz = (H(x, lz + 1) - H(x, lz - 1)) / (2 * CELL);
                vec3 n = hang ? norm(V(dx, -1, dz)) : norm(V(dx, 1, -dz));
                o.h[k] = hang ? h : CEIL - h;
                o.road[k] = l.road[src];
                o.town[k] = l.town[src];
                o.wood[k] = l.wood[src];
                o.lo = tmin(o.lo, o.h[k]);
                o.hi = tmax(o.hi, o.h[k]);
                GroundV g = { o.h[k], o.road[k], packUn(o.town[k], o.wood[k]), packSn(n.x, n.z), 0 };
                o.gpu[k] = g;
            }
    }
    for (size_t i = 0; i < l.things.size(); i++) {
        const Thing& t = l.things[i];
        Part p = part(t);
        if (t.mesh == M_TREE0 || t.mesh == M_TREE1 || t.mesh == M_PINE) o.nTree++;
        if (!hang) {
            if (t.mesh == M_FALL || (t.mesh == M_VINE && t.isle < 0)) continue; // nothing left for these to hang from
            if (t.isle >= 0) {
                const Land::Isle& s = l.isles[t.isle];
                vec3 d = delta(t.p, s.p);
                p.p = V(s.p.x + d.x, CEIL - s.p.y + s.L - 8 + d.y, WORLD - s.p.z + d.z);
                p.az = WORLD - s.p.z;
            } else {
                // what hangs by its own weight, or is meant for people walking on it, keeps its top at the top
                bool upright = t.mesh == M_WIRE || t.mesh == M_LANTERNS || t.mesh == M_LAUNDRY || t.mesh == M_HOOKLINE || t.mesh == M_WALK || t.mesh == M_BILL;
                p.p = V(t.p.x, CEIL - t.p.y, WORLD - t.p.z);
                p.yaw = PI - t.yaw;
                p.pitch = -t.pitch;
                p.flip = upright ? t.flip : !t.flip;
                p.az = WORLD - t.az;
                if (t.mesh == M_CUBE && t.mat == MAT_MODEL && t.s.y == .1f && t.s.z == .1f) p.p.y += 1.8f; // a catwalk's rail
            }
        }
        o.parts.push_back(p);
    }
    for (vec3 q : l.lamps) o.lamps.push_back(hang ? q : V(q.x, CEIL - q.y, WORLD - q.z));
    for (vec3 q : l.beacons) o.beacons.push_back(hang ? q : V(q.x, CEIL - q.y, WORLD - q.z));
    int pour = 0;
    for (size_t i = 0; !hang && i < l.isles.size() && pour < l.own.falls; i++) {
        const Land::Isle& s = l.isles[i];
        if (s.R < 4.5f) continue;
        u32 r = hash2((int)i, 77, l.seed) | 1;
        float a = rnd01(r) * 2 * PI, w = .5f + rnd01(r) * .8f, top = CEIL - s.p.y + s.L - 8 + .1f;
        vec3 q = V(s.p.x + cosf(a) * s.R * .95f, 0, WORLD - s.p.z + sinf(a) * s.R * .95f);
        float L = top - o.ground(q.x, q.z);
        if (L < 6) continue;
        Part p;
        memset((void*)&p, 0, sizeof p);
        p.mesh = (u16)(g_mesh0 + M_FALL);
        p.mat = MAT_WATER;
        p.p = V(q.x, top - L, q.z);
        p.s = V(w, L, w);
        p.tint = V(1, 1, 1);
        p.bound = L;
        p.seed = (float)(rnd32(r) % 997);
        p.ax = s.p.x;
        p.az = WORLD - s.p.z;
        p.ar = s.R;
        o.parts.push_back(p);
        pour++;
    }
}

static void makeAny(const Recipe& q, bool hang, bool endless, int tx, int tz, TileData& o) {
    std::unique_ptr<Land> l(new Land);
    knobs(q.v, q.preset, *l);
    l->tile = endless;
    l->tx = tx;
    l->tz = hang ? tz : -tz - 1;
    l->generate(q.seed, (int)q.v[K_PAL]);
    collect(*l, hang, true, o);
}
static void makeHanging(const Recipe& q, bool endless, int tx, int tz, TileData& o) { makeAny(q, true, endless, tx, tz, o); }
static void makeStanding(const Recipe& q, bool endless, int tx, int tz, TileData& o) { makeAny(q, false, endless, tx, tz, o); }

// ---- its objects, one at a time, with knobs of their own
struct ObjDef {
    const char *name, *about;
    int n;
    ParamDef p[6];
    float def[6];
};
enum { O_HOUSE, O_TENEMENT, O_TOWER, O_SKY, O_STACK, O_TANK, O_SPIRE, O_ISLE, O_TREE, O_GOLD, O_PINE, O_CAR, O_LAMP, O_WALK, O_FALL, O_GATE, O_CRANE, O_LANTERNS, O_LAUNDRY, O_SIMPLE };
struct Simple { // one model as it is, in a color of its own or one of five others
    int mesh;
    const char *name, *about;
    vec3 tint;
    bool upright; // hangs by its own weight
};
static const Simple SIMPLE[] = {
    { M_VAN, "van", "parked, with the shopping in", { .86f, .82f, .72f }, false },
    { M_BENCH, "bench", "slats on iron", { .60f, .43f, .29f }, false },
    { M_BIN, "litter bin", "emptied on tuesdays", { .34f, .42f, .36f }, false },
    { M_HYDRANT, "hydrant", "for fires", { .78f, .30f, .24f }, false },
    { M_POST, "letter box", "last collection at five", { .70f, .28f, .24f }, false },
    { M_SIGNPOST, "signpost", "says where the road goes", { .28f, .46f, .56f }, false },
    { M_FENCE, "fence", "2.4 m of pickets, joins up along its length", { .90f, .87f, .80f }, false },
    { M_CRATE, "crates", "from the works", { 1, 1, 1 }, false },
    { M_DRUMS, "drums", "best left shut", { .36f, .48f, .52f }, false },
    { M_SHOP, "shop front", "4.4 m of window and awning, goes on a wall", { .74f, .28f, .24f }, false },
    { M_DOOR, "door", "with a step and a lantern, goes on a wall", { .24f, .38f, .42f }, false },
    { M_BALCONY, "balcony", "goes on a wall", { .80f, .70f, .60f }, false },
    { M_ESCAPE, "fire escape", "one floor of it, 3.4 m, stacks", { .30f, .26f, .25f }, false },
    { M_AC, "air conditioner", "goes on a wall", { .9f, .9f, .9f }, false },
    { M_PLANTER, "planter", "goes under a window", { .92f, .46f, .40f }, false },
    { M_TANK, "water tank", "for a roof", { .58f, .42f, .30f }, false },
    { M_VENT, "roof vent", "a box and a turbine", { .66f, .65f, .62f }, false },
    { M_DISH, "satellite dish", "for a roof", { .86f, .85f, .82f }, false },
    { M_CHIMNEY, "chimney", "brick, for a house", { .60f, .34f, .27f }, false },
    { M_BILL, "billboard", "lit, goes on a wall", { 1, .74f, .34f }, true },
    { M_DEAD, "dead tree", "has stopped trying", { 1, 1, 1 }, false },
    { M_STUMP, "stump", "was a tree", { 1, 1, 1 }, false },
    { M_BUSH, "bush", "low and round", { 1, 1, 1 }, false },
    { M_TUFT, "tuft of grass", "by the thousand", { 1, 1, 1 }, false },
    { M_FLOWER, "flowers", "white parts take the paint", { .92f, .70f, .30f }, false },
    { M_STONE, "stone", "small enough to trip over", { .56f, .48f, .43f }, false },
    { M_SHROOM, "mushroom", "only in the hollow", { 1, 1, 1 }, false },
};
static const int NSIMPLE = sizeof SIMPLE / sizeof SIMPLE[0], O_COUNT = O_SIMPLE + NSIMPLE;
#define P_WIDTH(a, b) { "width", a, b, .1f, 0 }
#define P_DEPTH(a, b) { "depth", a, b, .1f, 0 }
#define P_COLORS { "colors", 0, 9, 1, 0 }
#define P_SCALE { "scale", .3f, 3, .01f, 0 }
#define P_TRIM { "trimmings", 0, 2, .01f, 0 }
static const ObjDef MADE[O_SIMPLE] = {
    { "house", "a couple of floors under a tiled roof", 5, { P_WIDTH(5, 12), P_DEPTH(5, 12), P_COLORS, { "ledge", 0, 1, 1, 0 }, P_TRIM }, { 8, 7, 0, 0, 1 } },
    { "tenement", "one block, ledges you can stand on", 6, { P_WIDTH(8, 22), P_DEPTH(8, 22), P_COLORS, { "bulk", .43f, .62f, .01f, 0 }, { "ledges", 0, 1, .01f, 0 }, P_TRIM }, { 13, 11, 1, .5f, .65f, 1 } },
    { "tower", "stepped back floor by floor", 6, { P_WIDTH(8, 24), P_DEPTH(8, 24), P_COLORS, { "bulk", .6f, .85f, .01f, 0 }, { "neon", 0, 1, .01f, 0 }, P_TRIM }, { 14, 13, 4, .74f, .5f, 1 } },
    { "skyscraper", "as tall as hangtown gets", 6, { P_WIDTH(10, 26), P_DEPTH(10, 26), P_COLORS, { "bulk", .8f, 1, .01f, 0 }, { "neon", 0, 1, .01f, 0 }, P_TRIM }, { 17, 16, 7, .95f, 1, 1 } },
    { "smokestack", "from the works", 3, { { "height", 15, 90, .5f, 0 }, { "radius", .8f, 5, .05f, 0 }, { "brick", 0, 1, 1, 0 } }, { 48, 2, 1 } },
    { "tank", "short, wide, with a walkway", 3, { { "height", 6, 30, .5f, 0 }, { "radius", 2, 9, .05f, 0 }, { "brick", 0, 1, 1, 0 } }, { 12, 4.5f, 0 } },
    { "rock spire", "bare rock, with smaller ones at its foot", 2, { { "height", 8, 80, .5f, 0 }, { "radius", 2, 16, .1f, 0 } }, { 32, 7 } },
    { "floating island", "came loose and never fell", 4, { { "radius", 3, 20, .1f, 0 }, { "depth", .6f, 2.2f, .01f, 0 }, { "trees", 0, 14, 1, 0 }, { "hut", 0, 1, 1, 0 } }, { 9, 1.3f, 5, 1 } },
    { "tree, green", "broadleaf", 1, { P_SCALE }, { 1 } },
    { "tree, gold", "broadleaf, later in the year", 1, { P_SCALE }, { 1 } },
    { "pine", "grows on the high ground", 1, { P_SCALE }, { 1 } },
    { "car", "parked", 1, { { "paint", 0, 4, 1, 0 } }, { 0 } },
    { "street lamp", "lit", 1, { P_SCALE }, { 1 } },
    { "catwalk", "strung between two buildings", 2, { { "length", 8, 46, .5f, 0 }, { "height", 0, 40, .5f, 0 } }, { 24, 6 } },
    { "waterfall", "falls without a river", 2, { { "height", 6, 90, .5f, 0 }, { "width", .4f, 4, .05f, 0 } }, { 34, 1.4f } },
    { "gate", "a ring of stone, lit inside", 1, { { "radius", 1, 12, .1f, 0 } }, { 5.6f } },
    { "crane", "26 m of mast and a hook", 2, { { "paint", 0, 5, 1, 0 }, { "hook", 0, 1, 1, 0 } }, { 0, 1 } },
    { "lanterns", "strung from wall to wall", 2, { { "length", 4, 30, .5f, 0 }, { "height", 2, 20, .5f, 0 } }, { 14, 5 } },
    { "laundry", "out to dry", 2, { { "length", 4, 20, .5f, 0 }, { "height", 2, 20, .5f, 0 } }, { 9, 4 } },
};
static const vec3 PAINTS[6] = { { .86f, .58f, .22f }, { .74f, .28f, .24f }, { .28f, .46f, .56f }, { .40f, .52f, .34f }, { .88f, .84f, .74f }, { .28f, .28f, .32f } };
static const ObjDef& object(int id) {
    static std::vector<ObjDef> all;
    static bool built = [] {
        all.assign(MADE, MADE + O_SIMPLE);
        for (const Simple& s : SIMPLE) {
            ObjDef d = { s.name, s.about, 2, { P_SCALE, { "paint", 0, 5, 1, 0 } }, { 1, 0 } };
            all.push_back(d);
        }
        return true;
    }();
    (void)built;
    return all[id];
}

static void makeObject(int id, u32 seed, const float* v, bool hang, TileData& o) {
    std::unique_ptr<Land> up(new Land);
    Land& l = *up;
    float kv[K_N];
    int which = id == O_HOUSE ? 0 : id == O_TENEMENT ? 1 : id == O_TOWER ? 4 : id == O_ISLE ? 6 : 7;
    preset(which, kv);
    if (id <= O_SKY) kv[K_TRIM] = v[object(id).n - 1];
    kv[K_LINES] = kv[K_CRANES] = kv[K_GREEN] = 0; // nothing but the thing itself
    knobs(kv, which, l);
    if (id == O_HOUSE && kv[K_TRIM] < .01f) l.dr.fence = 0;
    l.seed = seed;
    l.r = (seed * 747796405u + 2891336453u) | 1;
    for (int i = 0; i < Land::G * Land::G; i++) {
        l.h[i] = CEIL;
        l.road[i] = 14;
        l.town[i] = l.wood[i] = 0;
    }
    l.low = CEIL;
    l.nBuild = l.nRoad = l.nTown = 0;
    vec3 m = V(256, CEIL, 256);
    Land::Foot f = {};
    f.x = m.x;
    f.z = m.z;
    if (id <= O_SKY) {
        f.hw = v[0] * .5f;
        f.hd = v[1] * .5f;
        f.rad = sqrtf(f.hw * f.hw + f.hd * f.hd);
        l.theme = (int)v[2];
        f.front = hang ? 1 : -1; // toward the camera
        if (id == O_TENEMENT) l.own.ledge = v[4];
        if (id >= O_TOWER) l.own.neon = v[4];
        l.building(f, id == O_HOUSE ? .3f : v[3]);
        if (id == O_HOUSE) { // the ledge is a throw of the dice in the game; here it is a switch
            for (size_t i = l.things.size(); i-- > 0;)
                if (l.things[i].mat == MAT_SLAB) l.things.erase(l.things.begin() + i);
            if (v[3] > .5f) {
                float low = CEIL;
                for (const Thing& t : l.things)
                    if (t.mesh == M_ROOF) low = t.p.y;
                l.box(V(f.x, low + 1.13f, f.z), V(f.hw + 1.7f, .22f, f.hd + 1.7f), 0, MAT_SLAB, V(.62f, .56f, .50f));
            }
        }
        l.dress();
    } else if (id == O_STACK || id == O_TANK) {
        float L = v[0], R = v[1];
        l.thing(M_STACK, MAT_MODEL, m, l.rr(0, 6.28f), V(R, L, R), v[2] > .5f ? V(.66f, .36f, .26f) : V(.52f, .50f, .48f),
                sqrtf(R * R + L * L), .8f);
        l.box(m - V(0, L * l.rr(.45f, .8f), 0), V(R + 1.7f, .22f, R + 1.7f), l.rr(0, 3), MAT_SLAB, V(.45f, .42f, .40f));
        if (id == O_STACK) l.beacons.push_back(m - V(0, L + .3f, 0));
    } else if (id == O_SPIRE) {
        float L = v[0], R = v[1];
        vec3 t = V(.56f, .47f, .43f) * l.rr(.82f, 1.1f);
        l.cone(m, L, R, R * .18f, M_ROCK0 + (rnd32(l.r) & 1), t);
        for (int k = 0; R > 4 && k < 2; k++) {
            float a = l.rr(0, 6.28f);
            l.cone(m + V(cosf(a) * R, 0, sinf(a) * R), L * l.rr(.35f, .6f), R * .5f, R * .09f, M_ROCK0 + (rnd32(l.r) & 1), t * .95f);
        }
    } else if (id == O_ISLE) {
        float R = v[0], L = R * v[1];
        vec3 p = V(256, hang ? CEIL - 14 : CEIL - 8, 256);
        Land::Isle s = { p, R, L, 0, 0 };
        l.onIsle = 0;
        l.hold(p.x, p.z, R);
        l.cone(p, L, R, R * .16f, M_ROCK0 + (rnd32(l.r) & 1), V(.58f, .48f, .42f) * l.rr(.85f, 1.1f));
        for (int k = 0; k < (int)v[2]; k++) {
            float a = l.rr(0, 6.28f), q = R * l.rr(.35f, .8f), z = l.rr(.6f, 1.1f);
            l.thing(M_TREE0 + rnd32(l.r) % 3, MAT_MODEL, p + V(cosf(a) * q, -.1f, sinf(a) * q), l.rr(0, 6.28f), V(z, z, z),
                    V(1, 1, 1) * l.rr(.85f, 1.15f), 7 * z, 2.2f);
        }
        if (v[3] > .5f) {
            float hx = tmin(l.rr(1.8f, 2.6f), R * .4f);
            s.hut = hx;
            s.yaw = l.rr(0, 6.28f);
            l.box(p + V(0, 1.5f, 0), V(hx, 1.6f, hx), s.yaw, MAT_WALL, TINTS[6][rnd32(l.r) % 6]);
        }
        l.isles.push_back(s);
        l.dress();
    } else if (id >= O_TREE && id <= O_PINE) {
        float s = v[0];
        l.thing(M_TREE0 + (id - O_TREE), MAT_MODEL, m, l.rr(0, 6.28f), V(s, s, s), V(1, 1, 1) * l.rr(.8f, 1.2f), 8 * s, 2, true);
    } else if (id == O_CAR) {
        static const vec3 CP[5] = { { .85f, .36f, .28f }, { .90f, .86f, .76f }, { .30f, .50f, .56f }, { .88f, .68f, .30f }, { .28f, .30f, .36f } };
        l.thing(M_CAR, MAT_MODEL, m, .7f, V(1, 1, 1), CP[(int)v[0]], 3, 0, true);
    } else if (id == O_LAMP) {
        float s = v[0];
        l.thing(M_LAMP, MAT_MODEL, m, 0, V(s, s, s), V(1, 1, 1), 5 * s, 0, true);
        l.lamps.push_back(m - V(0, 4.43f * s, 1.0f * s));
    } else if (id == O_WALK) {
        float L = v[0], y = CEIL - v[1] - .3f;
        l.box(V(m.x, y, m.z), V(L * .5f, .25f, 1.5f), 0, MAT_SLAB, V(.58f, .52f, .48f));
        for (int s = -1; s <= 1; s += 2)
            l.box(V(m.x, y + .9f, m.z + 1.45f * s), V(L * .5f, .05f, .05f), 0, MAT_MODEL, V(.40f, .34f, .30f), false);
        l.thing(M_WALK, MAT_MODEL, V(m.x, y, m.z), 0, V(L, 1, 1), V(1, 1, 1), L * .5f + 1.6f);
    } else if (id == O_CRANE) {
        float yaw = hang ? -2.2f : PI + 2.2f;
        l.thing(M_CRANE, MAT_MODEL, m, yaw, V(1, 1, 1), PAINTS[(int)v[0]], 36, 0, true);
        if (v[1] > .5f) l.thing(M_HOOKLINE, MAT_MODEL, m + dirFrom(yaw, 0) * 13 - V(0, 24.2f, 0), yaw, V(1, 1, 1), V(1, 1, 1), 8.5f);
        l.beacons.push_back(m - V(0, 28.7f, 0));
    } else if (id == O_LANTERNS || id == O_LAUNDRY) {
        float L = v[0];
        l.thing(id == O_LANTERNS ? M_LANTERNS : M_LAUNDRY, MAT_MODEL, m + V(L * .5f, -v[1], 0), -PI / 2, V(1, 1, L), id == O_LANTERNS ? V(1, .80f, .46f) : V(1, 1, 1), L + 2);
    } else if (id >= O_SIMPLE) {
        const Simple& q = SIMPLE[id - O_SIMPLE];
        float s = v[0];
        int pt = (int)v[1];
        l.thing(q.mesh, MAT_MODEL, q.upright ? m - V(0, 4 * s, 0) : m, hang ? PI : 0, V(s, s, s), pt ? PAINTS[pt] : q.tint, 6 * s, q.mesh == M_TANK ? .8f : 0, !q.upright);
    }
    collect(l, hang, false, o);
    if (id == O_FALL || id == O_GATE) {
        Part p;
        memset((void*)&p, 0, sizeof p);
        p.mesh = (u16)(g_mesh0 + (id == O_FALL ? M_FALL : M_GATE));
        p.mat = id == O_FALL ? MAT_WATER : MAT_MODEL;
        p.tint = V(1, 1, 1);
        p.seed = (float)(seed % 997);
        float a = v[0];
        p.s = id == O_FALL ? V(v[1], a, v[1]) : V(a, a, a);
        p.p = id == O_FALL ? V(256, hang ? CEIL - a : 0, 256) : V(256, hang ? CEIL - a * 1.05f : a * 1.05f, 256);
        p.bound = a * 1.1f;
        o.parts.push_back(p);
    }
}

// ---- its skies
static const SkyPal SKIES[9] = {
    { "late afternoon", "hangtown", { { .74f, .75f, .74f }, { 1, .82f, .56f }, { .24f, .44f, .53f }, { .72f, .63f, .62f }, { 1, .97f, .84f }, { .52f, .49f, .58f }, { 1, .90f, .77f }, { 1.02f, .80f, .55f }, { .62f, .52f, .47f }, { .29f, .38f, .43f } }, 0 },
    { "golden hour", "hangtown", { { .66f, .63f, .62f }, { 1, .70f, .44f }, { .20f, .36f, .43f }, { .62f, .47f, .50f }, { 1, .93f, .74f }, { .43f, .36f, .47f }, { 1, .80f, .63f }, { 1.05f, .68f, .40f }, { .60f, .44f, .40f }, { .25f, .35f, .41f } }, 0 },
    { "pollen haze", "hangtown", { { .62f, .67f, .58f }, { 1, .84f, .52f }, { .17f, .33f, .31f }, { .53f, .56f, .49f }, { 1, .97f, .76f }, { .37f, .42f, .42f }, { .95f, .90f, .70f }, { .98f, .82f, .46f }, { .50f, .52f, .40f }, { .22f, .34f, .31f } }, 0 },
    { "smoke", "hangtown", { { .56f, .50f, .46f }, { .98f, .60f, .34f }, { .22f, .26f, .29f }, { .48f, .39f, .38f }, { 1, .80f, .52f }, { .33f, .28f, .31f }, { .86f, .64f, .50f }, { .98f, .60f, .36f }, { .50f, .40f, .36f }, { .25f, .29f, .33f } }, .2f },
    { "after sundown", "hangtown", { { .24f, .22f, .36f }, { .92f, .44f, .36f }, { .06f, .09f, .19f }, { .21f, .18f, .33f }, { 1, .70f, .46f }, { .13f, .12f, .25f }, { .52f, .38f, .50f }, { .62f, .36f, .34f }, { .31f, .25f, .38f }, { .14f, .17f, .26f } }, .9f },
    { "red", "hangtown", { { .56f, .38f, .38f }, { 1, .50f, .28f }, { .20f, .15f, .25f }, { .44f, .26f, .31f }, { 1, .80f, .52f }, { .29f, .17f, .26f }, { .92f, .52f, .42f }, { 1.02f, .54f, .32f }, { .52f, .33f, .32f }, { .25f, .22f, .30f } }, .3f },
    { "before dawn", "hangtown", { { .60f, .55f, .74f }, { 1, .74f, .74f }, { .19f, .20f, .43f }, { .53f, .44f, .66f }, { 1, .95f, .96f }, { .36f, .31f, .53f }, { 1, .82f, .86f }, { .95f, .68f, .68f }, { .52f, .43f, .56f }, { .27f, .29f, .42f } }, .4f },
    { "eclipse", "hangtown", { { .27f, .31f, .35f }, { 1, .62f, .36f }, { .04f, .07f, .11f }, { .19f, .19f, .24f }, { .03f, .03f, .05f }, { .10f, .10f, .15f }, { .62f, .45f, .38f }, { .78f, .50f, .36f }, { .30f, .27f, .29f }, { .14f, .18f, .22f } }, .8f },
    { "the hollow", "hangtown", { { .20f, .16f, .26f }, { .70f, .36f, .62f }, { .03f, .02f, .07f }, { .14f, .10f, .18f }, { .95f, .70f, 1.0f }, { .09f, .07f, .14f }, { .42f, .30f, .50f }, { .62f, .42f, .70f }, { .24f, .18f, .30f }, { .12f, .10f, .20f } }, .9f },
};
} // namespace hangtown

static const GenDef HANGTOWN[2] = {
    { "hangtown-hanging", "hangtown, hanging", "hangtown", "The city as the game has it: hung from the ground, over the clouds.", true,
      hangtown::KNOBS, hangtown::K_N, hangtown::DISTRICTS, 10, hangtown::preset, hangtown::makeHanging, false },
    { "hangtown-standing", "hangtown, standing", "hangtown", "The same city turned the right way up. Same seed, same streets.", false,
      hangtown::KNOBS, hangtown::K_N, hangtown::DISTRICTS, 10, hangtown::preset, hangtown::makeStanding, false },
};
static std::vector<GenDef> GENS(HANGTOWN, HANGTOWN + 2); // worlds.h adds one for every other project when the program starts
static int NGEN = 2;
static Recipe recipeOf(int gen, int which, u32 seed) {
    Recipe q;
    memset((void*)&q, 0, sizeof q);
    q.gen = gen;
    q.preset = which;
    q.seed = seed;
    if (GENS[gen].preset) GENS[gen].preset(which, q.v);
    return q;
}
