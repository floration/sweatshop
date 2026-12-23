// land.h - grows the world. Everything comes from one seed: first the hills, then where people would settle, then the
// easiest roads between those towns, then buildings along the roads, then woods, rock and water where nobody lives.
// HANGTOWN hung the result upside down over the sky. Here flip() at the end of generate() puts it back on its feet:
// everything above that point still thinks in hanging coordinates (y down from CEIL), everything below it is the right way up.
// It is a 512 m torus, so it never ends.
#pragma once
#include "base.h"
#include <algorithm>
#include <queue>

static const int HN = 256;
static const float CELL = 2.0f, WORLD = 512.0f, CEIL = 64.0f, CLOUDS = -115.0f, FALL_Y = -78.0f;
static inline float wrapPos(float a) {
    a = fmodf(a, WORLD);
    if (a < 0) a += WORLD;
    return a >= WORLD ? 0 : a;
}
static inline float wrapDelta(float d) {
    return d - WORLD * floorf(d / WORLD + 0.5f);
}
static inline vec3 delta(vec3 to, vec3 from) {
    return V(wrapDelta(to.x - from.x), to.y - from.y, wrapDelta(to.z - from.z));
}
static inline vec3 canon(vec3 p) {
    return V(wrapPos(p.x), p.y, wrapPos(p.z));
}

enum MeshId {
    M_CUBE,
    M_ROCK0,
    M_ROCK1,
    M_TREE0,
    M_TREE1,
    M_PINE,
    M_ROOF,
    M_CAR,
    M_LAMP,
    M_FALL,
    M_STACK,
    // what went zonkers (models_zonk.h). Things that move are cut into parts
    Z_TEETH_TOP,
    Z_TEETH_LOW,
    Z_SHOE,
    Z_KEY,
    Z_CROWN,
    Z_TOASTER,
    Z_TOAST,
    Z_BOOK,
    Z_BOOKWING,
    Z_BROLLY,
    Z_BROLLYSHUT,
    Z_GNOME,
    Z_GNOMEMAD,
    Z_TROLLEY,
    Z_CASTER,
    Z_CONE,
    Z_HOOVER,
    Z_HOOVERBAG,
    Z_TV,
    Z_SCREEN,
    Z_PEG,
    Z_RINGER,
    Z_BELLS,
    Z_WASHER,
    Z_DRUM,
    Z_BALLOON,
    Z_BOMB,
    Z_LAMPER,
    Z_LEG,
    Z_VAN,
    Z_WHEEL,
    Z_SCOOP,
    Z_CLOCK,
    Z_PENDULUM,
    Z_CLOCKHAND,
    Z_HOUSE,
    Z_THIGH,
    Z_SHIN,
    Z_JAW,
    // the second batch (models_more.h)
    Z_SOCKFOOT,
    Z_SOCKLEG,
    Z_HOSEHEAD,
    Z_HOSESEG,
    Z_HOSEEND,
    Z_CHAIR,
    Z_FOOTREST,
    Z_SAUCER,
    Z_TOOLBOX,
    Z_TOOLLID,
    Z_WRENCH,
    Z_MIMIC,
    Z_IRON,
    Z_FRIDGE,
    Z_FRIDGEDOOR,
    Z_STUMPFOOT,
    Z_CUBE,
    Z_ENGINE,
    Z_WAGON,
    Z_TRAINWHEEL,
    Z_PIANO,
    Z_PIANOLID,
    Z_PIANOLEG,
    Z_CHANDELIER,
    Z_CRYSTAL,
    // weapons and what they throw
    W_NAILER,
    W_PLATE,
    W_ZAPPER,
    W_BOWL,
    W_ROCKET,
    W_RECORD,
    W_FLAMINGO,
    W_BOOMBOX,
    W_PAINT,
    W_HIVE,
    W_NAIL,
    W_BEE,
    W_PIN,
    W_SHARD,
    // the gun you fire yourself, and the bits of it that move
    W_SLING,
    W_BAND,
    W_PEBBLE,
    W_REVOLVER,
    W_CYL,
    W_RIFLE,
    W_BOLT,
    W_MP9,
    W_MAG,
    W_SHELL,
    // passives, pickups, furniture of the game itself
    P_SAUCE,
    P_COFFEE,
    P_LENS,
    P_BATTERY,
    P_BAG,
    P_SODA,
    P_BANDAID,
    P_TINHAT,
    P_SHOES,
    P_SPRING,
    P_MAGNET,
    P_HORSESHOE,
    I_GEM,
    I_COIN,
    I_BOX,
    I_LID,
    I_BURGER,
    I_VENDING,
    I_PHONE,
    I_CASE,
    I_CAN,
    I_BOTTLE,
    I_DUCK,
    I_STAND,
    I_TRAMP,
    A_CAT,
    A_CATTAIL,
    A_BIRD,
    A_WING,
    // dressing: see dress.h. The F ones stand in for the trees when they are far off
    M_TREE0F,
    M_TREE1F,
    M_PINEF,
    M_DEAD,
    M_BUSH,
    M_TUFT,
    M_FLOWER,
    M_STONE,
    M_STUMP,
    M_VINE,
    M_ROOTS,
    M_SHROOM,
    M_VAN,
    M_BENCH,
    M_BIN,
    M_HYDRANT,
    M_POST,
    M_SIGNPOST,
    M_FENCE,
    M_CRATE,
    M_DRUMS,
    M_DOOR,
    M_SHOP,
    M_BALCONY,
    M_AC,
    M_PIPE,
    M_ESCAPE,
    M_PLANTER,
    M_TANK,
    M_DISH,
    M_VENT,
    M_CHIMNEY,
    M_BILL,
    M_WALK,
    M_WIRE,
    M_LANTERNS,
    M_LAUNDRY,
    M_CRANE,
    M_HOOKLINE,
    // yards and streets, put down by yards() once the world is on its feet
    M_GRILL,
    M_POOL,
    M_HOOP,
    M_PICNIC,
    M_SWING,
    M_MANHOLE,
    M_SPRINK,
    M_CONES,
    M_BLIMP,
    M_COUNT
};
enum Mat { MAT_MODEL, MAT_WALL, MAT_SLAB, MAT_NEON, MAT_FLAT, MAT_ROCK, MAT_WATER, MAT_LEAF, MAT_TOY, MAT_CLOTH, MAT_VIEW, MAT_STONE }; // VIEW: a toy with no haze or shadow on it
enum Tag { TAG_NONE, TAG_CAR, TAG_TRUNK };

struct Shape {
    u8 kind;
    vec3 c;
    float yaw, cy, sy;
    vec3 h;
    float r0, r1, rad;
    bool soft;
    u8 tag;
    bool up; // set by flip(): a cone stands on c instead of hanging from it
}; // soft: only a rope catches on it. 0: box turned by yaw, 1: upright cone, c = centre of its wide end, h.y = length
struct Thing {
    u8 mesh, mat;
    vec3 p;
    float yaw;
    vec3 s;
    vec3 tint;
    float bound, seed, tex;
    bool flip;
    float pitch, see; // see: how far off it is still drawn; 0 = decided by its size
    bool gone;        // broken during play
};
struct Hit {
    float t;
    vec3 n;
};

// What makes one district different from the next. The same growth rules run everywhere; these only lean on them.
struct Theme {
    const char* name;
    float town, spread, tall, wood, spires, spireSize;
    int isles, falls, walks, stacks;
    float neon, ledge, roofs;
    int pal;
};
static const Theme THEMES[10] = {
    //  name                 town  spread tall  wood  spires size isles falls walks stacks neon ledge roofs palette
    { "the neighborhood", .33f, .28f, 0.55f, .50f, 60, 0.8f, 0, 0, 40, 0, .00f, .45f, 1.0f, 0 },
    { "old town", .56f, .42f, 0.62f, .34f, 70, 0.8f, 0, 0, 120, 0, .10f, .65f, 0.9f, 1 },
    { "the park", .24f, .34f, 0.70f, .92f, 190, 0.9f, 0, 0, 45, 0, .05f, .50f, 0.3f, 2 },
    { "the works", .52f, .48f, 0.75f, .16f, 130, 0.9f, 0, 0, 170, 70, .25f, .55f, 0.0f, 3 },
    { "downtown", .74f, .46f, 1.25f, .16f, 40, 0.8f, 0, 0, 130, 0, .95f, .60f, 0.0f, 4 },
    { "the teeth", .22f, .42f, 0.80f, .34f, 620, 1.5f, 0, 0, 60, 0, .05f, .50f, 0.2f, 5 },
    { "the loose end", .34f, .52f, 0.85f, .44f, 150, 1.0f, 170, 12, 60, 0, .35f, .55f, 0.3f, 6 },
    { "the root", .62f, .62f, 1.30f, .30f, 520, 1.3f, 70, 12, 130, 30, .60f, .60f, 0.0f, 7 },
    { "endless", .42f, .62f, 1.00f, .45f, 420, 1.0f, 60, 11, 85, 15, .50f, .55f, 0.2f, 8 },
    { "the hollow", .10f, .30f, 0.60f, .20f, 760, 1.7f, 130, 22, 25, 0, .15f, .45f, 0.0f, 9 }, // where the secret bosses wait
};
static const vec3 TINTS[10][6] = { { { .92f, .84f, .72f },
                                     { .80f, .52f, .42f },
                                     { .62f, .74f, .72f },
                                     { .93f, .88f, .80f },
                                     { .86f, .74f, .52f },
                                     { .74f, .78f, .66f } },
                                   { { .74f, .43f, .33f },
                                     { .82f, .60f, .42f },
                                     { .66f, .36f, .30f },
                                     { .86f, .76f, .62f },
                                     { .58f, .44f, .38f },
                                     { .78f, .50f, .36f } },
                                   { { .66f, .70f, .54f },
                                     { .84f, .78f, .64f },
                                     { .52f, .58f, .48f },
                                     { .72f, .62f, .46f },
                                     { .80f, .80f, .70f },
                                     { .56f, .66f, .60f } },
                                   { { .50f, .46f, .44f },
                                     { .62f, .40f, .28f },
                                     { .42f, .45f, .48f },
                                     { .66f, .58f, .48f },
                                     { .36f, .38f, .42f },
                                     { .70f, .48f, .32f } },
                                   { { .36f, .43f, .52f },
                                     { .46f, .44f, .58f },
                                     { .30f, .40f, .50f },
                                     { .56f, .56f, .64f },
                                     { .42f, .36f, .48f },
                                     { .50f, .58f, .64f } },
                                   { { .70f, .50f, .42f },
                                     { .60f, .42f, .38f },
                                     { .82f, .64f, .50f },
                                     { .54f, .46f, .48f },
                                     { .74f, .44f, .34f },
                                     { .66f, .58f, .54f } },
                                   { { .80f, .76f, .80f },
                                     { .62f, .56f, .70f },
                                     { .88f, .78f, .74f },
                                     { .54f, .62f, .70f },
                                     { .74f, .60f, .64f },
                                     { .90f, .86f, .84f } },
                                   { { .40f, .40f, .44f },
                                     { .54f, .42f, .38f },
                                     { .32f, .36f, .42f },
                                     { .62f, .54f, .46f },
                                     { .46f, .36f, .38f },
                                     { .36f, .44f, .46f } },
                                   { { .86f, .78f, .66f },
                                     { .74f, .43f, .33f },
                                     { .42f, .58f, .60f },
                                     { .56f, .50f, .56f },
                                     { .80f, .62f, .42f },
                                     { .36f, .43f, .52f } },
                                   { { .30f, .27f, .36f },
                                     { .40f, .32f, .42f },
                                     { .24f, .25f, .32f },
                                     { .52f, .44f, .50f },
                                     { .34f, .36f, .46f },
                                     { .46f, .38f, .40f } } };

struct Land {
    const Theme* th;
    int theme;
    u32 seed;
    float h[HN * HN], road[HN * HN], town[HN * HN], wood[HN * HN];
    float low, high; // high: the top of the highest hill once it is the right way up
    u8 nav[HN * HN]; // 1: no walking through this 2 m cell
    std::vector<Shape> shapes;
    std::vector<Thing> things;
    std::vector<vec3> perch, lamps, beacons;
    vec3 start;
    int nBuild, nRoad, nTown;
    static const int BN = 32;
    std::vector<int> bucket[BN * BN];
    u32 r;
    struct Foot {
        float x, z, hw, hd, yaw, rad, top, bottom;
        int front; // +1 or -1: which long side faces the road
    };
    std::vector<Foot> feet;
    struct Block { // one storey-stack of a building, for dress()
        float x, z, yaw, hw, hd, top, bot, rh;
        int front, tier;
        bool house, last, roofed;
        vec3 tint;
    };
    struct Walk {
        float x, y, z, yaw, hw;
    };
    struct Isle {
        vec3 p;
        float R, L, hut, yaw;
    };
    std::vector<Block> blocks;
    std::vector<Walk> walks;
    std::vector<Isle> isles;

    static float fade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
    static float grad(u32 k, float x, float y) {
        float a = (k & 0xffff) * (2 * PI / 65536.0f);
        return cosf(a) * x + sinf(a) * y;
    }
    static float pn(float x, float y, int per, u32 sd) {
        int ix = (int)floorf(x), iy = (int)floorf(y);
        float fx = x - ix, fy = y - iy;
        int x0 = ((ix % per) + per) % per, y0 = ((iy % per) + per) % per, x1 = (x0 + 1) % per, y1 = (y0 + 1) % per;
        float u = fade(fx), v = fade(fy);
        return lerpf(lerpf(grad(hash2(x0, y0, sd), fx, fy), grad(hash2(x1, y0, sd), fx - 1, fy), u),
                     lerpf(grad(hash2(x0, y1, sd), fx, fy - 1), grad(hash2(x1, y1, sd), fx - 1, fy - 1), u), v) *
               1.5f;
    }
    static int I(int x, int z) { return (z & (HN - 1)) * HN + (x & (HN - 1)); }
    static float samp(const float* a, float x, float z) {
        float gx = x / CELL, gz = z / CELL;
        int ix = (int)floorf(gx), iz = (int)floorf(gz);
        float fx = gx - ix, fz = gz - iz, b = a[I(ix + 1, iz)], c = a[I(ix, iz + 1)];
        if (fx + fz <= 1) {
            float q = a[I(ix, iz)];
            return q + (b - q) * fx + (c - q) * fz;
        }
        float d = a[I(ix + 1, iz + 1)];
        return d + (c - d) * (1 - fx) + (b - d) * (1 - fz);
    }
    float ceil_(float x, float z) const { return samp(h, x, z); }
    vec3 ceilN(float x, float z) const {
        float e = 1.5f;
        return -norm(V(ceil_(x - e, z) - ceil_(x + e, z), 2 * e, ceil_(x, z - e) - ceil_(x, z + e)));
    } // points down
    float rr(float a, float b) { return a + (b - a) * rnd01(r); }
    bool chance(float p) { return rnd01(r) < p; }

    int addShape(Shape s) {
        s.c = canon(s.c);
        s.cy = cosf(s.yaw);
        s.sy = sinf(s.yaw);
        int id = (int)shapes.size();
        shapes.push_back(s);
        int x0 = (int)floorf((s.c.x - s.rad) / 16), x1 = (int)floorf((s.c.x + s.rad) / 16),
            z0 = (int)floorf((s.c.z - s.rad) / 16), z1 = (int)floorf((s.c.z + s.rad) / 16);
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++) bucket[(z & (BN - 1)) * BN + (x & (BN - 1))].push_back(id);
        return id;
    }
    void thing(int mesh, int mat, vec3 p, float yaw, vec3 s, vec3 tint, float bound, float tex = 0, bool flip = false) {
        Thing t;
        t.mesh = (u8)mesh;
        t.mat = (u8)mat;
        t.p = canon(p);
        t.yaw = yaw;
        t.s = s;
        t.tint = tint;
        t.bound = bound;
        t.seed = (float)(rnd32(r) % 997);
        t.tex = tex;
        t.flip = flip;
        t.pitch = t.see = 0;
        t.gone = false;
        things.push_back(t);
    }
    void box(vec3 c, vec3 half, float yaw, int mat, vec3 tint, bool solid = true) {
        thing(M_CUBE, mat, c, yaw, half * 2, tint, len(half));
        if (solid) {
            Shape s = {};
            s.kind = 0;
            s.c = c;
            s.h = half;
            s.yaw = yaw;
            s.rad = sqrtf(half.x * half.x + half.z * half.z);
            addShape(s);
        }
    }
    void cone(vec3 top, float L, float r0, float r1, int mesh, vec3 tint) {
        thing(mesh, MAT_ROCK, top, rr(0, 6.28f), V(r0, L, r0), tint, sqrtf(r0 * r0 + L * L));
        Shape s = {};
        s.kind = 1;
        s.c = top;
        s.h = V(r0, L, r0);
        s.r0 = r0 * .97f;
        s.r1 = r1;
        s.rad = tmax(r0, r1);
        addShape(s);
    }

    // Trees, cars and lamps: a rope catches on them, everything else goes through.
    void softBox(vec3 c, vec3 half, float yaw) {
        Shape s = {};
        s.kind = 0;
        s.c = c;
        s.h = half;
        s.yaw = yaw;
        s.rad = sqrtf(half.x * half.x + half.z * half.z);
        s.soft = true;
        addShape(s);
    }
    void softTree(vec3 p, float s, bool pine, bool hanging) {
        float up = hanging ? -1.0f : 1.0f;
        if (!pine) {
            softBox(p + V(0, 4 * s * up, 0), V(1.6f, 1.4f, 1.6f) * s, 0);
            return;
        }
        softBox(p + V(0, 2.6f * s * up, 0), V(1.0f, 1.4f, 1.0f) * s, 0);
        softBox(p + V(0, 5.3f * s * up, 0), V(.5f, 1.3f, .5f) * s, 0);
    }
    // A roof is a wedge pointing down. Four boxes, each narrower than the last, follow it closely.
    void roofShape(const Foot& f, float y, float hw, float rh, float hd) {
        const int N = 4;
        for (int i = 0; i < N; i++) {
            Shape s = {};
            s.c = V(f.x, y - rh * (i + .5f) / N, f.z);
            s.h = V(hw * (1 - (i + .5f) / N), rh * .5f / N, hd);
            s.yaw = f.yaw;
            s.rad = sqrtf(s.h.x * s.h.x + s.h.z * s.h.z);
            addShape(s);
        }
    }

    bool clearFoot(const Foot& f, float gap) const { // separating axes against everything already standing
        for (size_t i = 0; i < feet.size(); i++) {
            const Foot& g = feet[i];
            float dx = wrapDelta(g.x - f.x), dz = wrapDelta(g.z - f.z), m = f.rad + g.rad + gap;
            if (dx * dx + dz * dz > m * m) continue;
            bool sep = false;
            const Foot* q[2] = { &f, &g };
            for (int k = 0; k < 4 && !sep; k++) {
                float a = q[k >> 1]->yaw + (k & 1 ? PI / 2 : 0), ax = cosf(a), az = sinf(a), e = 0;
                for (int j = 0; j < 2; j++)
                    e += fabsf(cosf(q[j]->yaw) * ax + sinf(q[j]->yaw) * az) * q[j]->hw +
                         fabsf(-sinf(q[j]->yaw) * ax + cosf(q[j]->yaw) * az) * q[j]->hd;
                if (fabsf(dx * ax + dz * az) > e + gap) sep = true;
            }
            if (!sep) return false;
        }
        for (int k = 0; k < 9; k++) {
            float u = (k % 3 - 1) * f.hw, v = (k / 3 - 1) * f.hd, c = cosf(f.yaw), s = sinf(f.yaw);
            if (samp(road, f.x + u * c - v * s, f.z + u * s + v * c) < 4.6f) return false;
        }
        return true;
    }

    void building(Foot f, float dens) {
        static const vec3 TILE[3] = { { .62f, .33f, .26f }, { .34f, .38f, .44f }, { .48f, .30f, .24f } };
        vec3 tint = TINTS[theme][rnd32(r) % 6] * rr(.88f, 1.06f);
        float top = -999, bot = 999;
        for (int k = 0; k < 4; k++) {
            float u = (k & 1 ? 1 : -1) * f.hw, v = (k & 2 ? 1 : -1) * f.hd, c = cosf(f.yaw), s = sinf(f.yaw),
                  y = ceil_(f.x + u * c - v * s, f.z + u * s + v * c);
            top = tmax(top, y);
            bot = tmin(bot, y);
        }
        float c = cosf(f.yaw), s = sinf(f.yaw);
        nBuild++;
        if (dens < .42f) { // houses: a couple of floors and a roof that points at the sky, which is down
            float L = rr(4, 8), y1 = bot - L;
            box(V(f.x, (top + y1) * .5f + .5f, f.z), V(f.hw, (top - y1) * .5f + .5f, f.hd), f.yaw, MAT_WALL, tint);
            float rh = rr(2.2f, 4);
            thing(M_ROOF, MAT_MODEL, V(f.x, y1 + .07f, f.z), f.yaw, V(f.hw + .5f, rh, f.hd + .5f), TILE[rnd32(r) % 3], f.rad + rh,
                  1.2f);
            roofShape(f, y1 + .07f, f.hw + .5f, rh, f.hd + .5f);
            if (chance(.35f)) {
                box(V(f.x, y1 + 1.2f, f.z), V(f.hw + 1.7f, .22f, f.hd + 1.7f), f.yaw, MAT_SLAB, V(.62f, .56f, .50f));
                perch.push_back(V(f.x + c * (f.hw + .9f), y1 + 1.42f, f.z + s * (f.hw + .9f)));
            }
            f.top = top;
            f.bottom = y1 - rh;
            feet.push_back(f);
            Block b = { f.x, f.z, f.yaw, f.hw, f.hd, top + 1, y1, rh, f.front, 0, true, true, true, tint };
            blocks.push_back(b);
            return;
        }
        float total = lerpf(14, 92, powf(clampf((dens - .42f) / .5f, 0, 1), 1.25f)) * rr(.62f, 1.22f) * th->tall;
        total = tmin(total, bot + 46);
        int tiers = total > 55 ? 3 : total > 26 ? 2 : 1;
        float y = bot, hw = f.hw, hd = f.hd;
        box(V(f.x, (top + bot) * .5f + 1.5f, f.z), V(hw, (top - bot) * .5f + 1.5f, hd), f.yaw, MAT_MODEL, tint * .7f);
        things.back().tex = 1.7f; // rough stone
        for (int t = 0; t < tiers; t++) {
            float L = t == tiers - 1 ? total : total * rr(.42f, .62f);
            total -= L;
            box(V(f.x, y - L * .5f, f.z), V(hw, L * .5f, hd), f.yaw, MAT_WALL, tint);
            Block b = { f.x, f.z, f.yaw, hw, hd, y, y - L, 0, f.front, t, false, t == tiers - 1, false, tint };
            blocks.push_back(b);
            int nl = 1 + (L > 24) + (L > 44);
            for (int k = 0; k < nl; k++) {
                float ly = y - L * (k + rr(.35f, .9f)) / nl, o = rr(1.7f, 2.9f);
                if (chance(th->ledge))
                    box(V(f.x, ly, f.z), V(hw + o, .28f, hd + o), f.yaw, MAT_SLAB, tint * .82f);
                else {
                    float sd = chance(.5f) ? 1.0f : -1.0f;
                    box(V(f.x + c * sd * (hw + o * .8f), ly, f.z + s * sd * (hw + o * .8f)), V(o * .85f, .28f, hd * rr(.5f, .9f)),
                        f.yaw, MAT_SLAB, tint * .82f);
                    perch.push_back(V(f.x + c * sd * (hw + o * .8f), ly + .28f, f.z + s * sd * (hw + o * .8f)));
                    continue;
                }
                perch.push_back(V(f.x - s * (hd + o * .5f), ly + .28f, f.z + c * (hd + o * .5f)));
            }
            if (dens > .5f && chance(th->neon)) {
                static const vec3 NEON[5] = {
                    { 1, .36f, .42f }, { .30f, .92f, .95f }, { 1, .75f, .25f }, { .95f, .45f, .85f }, { .45f, .70f, 1 }
                };
                float sh = tmin(L * .35f, rr(4, 10)), sd = chance(.5f) ? 1.0f : -1.0f, off = rr(-.6f, .6f) * hw;
                box(V(f.x + c * off - s * sd * (hd + 1.1f), y - L * rr(.35f, .65f), f.z + s * off + c * sd * (hd + 1.1f)),
                    V(.18f, sh, 1.0f), f.yaw, MAT_NEON, NEON[rnd32(r) % 5]);
            }
            y -= L;
            hw *= rr(.55f, .78f);
            hd *= rr(.55f, .78f);
        }
        if (chance(th->roofs)) {
            float rh = rr(2.5f, 5.5f);
            hw /= .66f;
            hd /= .66f;
            hw = tmin(hw, f.hw);
            hd = tmin(hd, f.hd);
            thing(M_ROOF, MAT_MODEL, V(f.x, y + .07f, f.z), f.yaw, V(hw, rh, hd), TILE[rnd32(r) % 3], f.rad + rh, 1.2f);
            roofShape(f, y + .07f, hw, rh, hd);
            blocks.back().roofed = true;
            y -= rh;
        } else if (tiers > 1 && chance(.7f)) {
            float a = rr(4, 11);
            box(V(f.x, y - a * .5f, f.z), V(.16f, a * .5f, .16f), f.yaw, MAT_MODEL, V(.35f, .33f, .34f));
            beacons.push_back(V(f.x, y - a, f.z));
            y -= a;
        }
        f.top = top;
        f.bottom = y;
        feet.push_back(f);
    }

    std::vector<std::vector<vec3>> roads;
    void stampRoad(const std::vector<vec3>& p) {
        for (size_t i = 0; i + 1 < p.size(); i++) {
            vec3 a = p[i], d = p[i + 1] - a;
            d.y = 0;
            float L2 = tmax(dot(d, d), 1e-4f);
            int x0 = (int)floorf((tmin(a.x, a.x + d.x) - 16) / CELL), x1 = (int)ceilf((tmax(a.x, a.x + d.x) + 16) / CELL),
                z0 = (int)floorf((tmin(a.z, a.z + d.z) - 16) / CELL), z1 = (int)ceilf((tmax(a.z, a.z + d.z) + 16) / CELL);
            for (int z = z0; z <= z1; z++)
                for (int x = x0; x <= x1; x++) {
                    float px = x * CELL - a.x, pz = z * CELL - a.z, t = clampf((px * d.x + pz * d.z) / L2, 0, 1),
                          ex = px - d.x * t, ez = pz - d.z * t, q = sqrtf(ex * ex + ez * ez);
                    float& k = road[I(x, z)];
                    k = tmin(k, q);
                }
        }
    }
    bool route(
        vec3 a, vec3 b,
        std::vector<vec3>& out) { // cheapest way over the hills on a 4 m grid; roads that already exist are cheap, so they merge
        const int N = 128;
        static float cost[N * N];
        static int from[N * N];
        for (int i = 0; i < N * N; i++) {
            cost[i] = 1e9f;
            from[i] = -1;
        }
        auto id = [&](vec3 p) { return ((int)floorf(wrapPos(p.z) / 4) % N) * N + (int)floorf(wrapPos(p.x) / 4) % N; };
        int s = id(a), e = id(b);
        typedef std::pair<float, int> P;
        std::priority_queue<P, std::vector<P>, std::greater<P>> q;
        cost[s] = 0;
        q.push(P(0, s));
        while (!q.empty()) {
            P t = q.top();
            q.pop();
            int k = t.second;
            if (k == e) break;
            if (t.first > cost[k]) continue;
            int x = k % N, z = k / N;
            for (int dz = -1; dz <= 1; dz++)
                for (int dx = -1; dx <= 1; dx++)
                    if (dx || dz) {
                        int nx = (x + dx) & (N - 1), nz = (z + dz) & (N - 1), n = nz * N + nx;
                        float L = dx && dz ? 1.414f : 1, up = fabsf(h[I(nx * 2, nz * 2)] - h[I(x * 2, z * 2)]) / (4 * L),
                              c = t.first + L * (1 + up * up * 60 + (road[I(nx * 2, nz * 2)] < 3 ? -.65f : 0) +
                                                 .35f * (hash2(nx, nz, seed + 5) & 255) / 255.0f);
                        if (c < cost[n]) {
                            cost[n] = c;
                            from[n] = k;
                            q.push(P(c, n));
                        }
                    }
        }
        if (from[e] < 0) return false;
        std::vector<int> c;
        for (int k = e; k >= 0; k = from[k]) c.push_back(k);
        std::reverse(c.begin(), c.end());
        out.clear();
        vec3 p = V((c[0] % N) * 4 + 2.0f, 0, (c[0] / N) * 4 + 2.0f);
        out.push_back(p);
        for (size_t i = 1; i < c.size(); i++) {
            vec3 w = V((c[i] % N) * 4 + 2.0f, 0, (c[i] / N) * 4 + 2.0f);
            p = p + delta(w, p);
            out.push_back(p);
        }
        for (int it = 0; it < 10; it++)
            for (size_t i = 1; i + 1 < out.size(); i++) out[i] = (out[i - 1] + out[i + 1]) * .25f + out[i] * .5f;
        return true;
    }
    bool freeAt(vec3 p, float rad) const {
        if (p.y + rad > ceil_(p.x, p.z)) return false;
        bool ok = true;
        near_(p, rad, [&](const Shape& s) {
            vec3 n;
            float d = dist(s, delta(p, s.c), n);
            if (d < rad) ok = false;
        });
        return ok;
    }

    void generate(u32 sd, int themeId) {
        theme = themeId;
        th = &THEMES[themeId];
        seed = sd;
        r = sd * 747796405u + 2891336453u;
        if (!r) r = 1;
        shapes.clear();
        things.clear();
        perch.clear();
        lamps.clear();
        beacons.clear();
        feet.clear();
        roads.clear();
        blocks.clear();
        walks.clear();
        isles.clear();
        nBuild = nRoad = nTown = 0;
        for (int i = 0; i < BN * BN; i++) bucket[i].clear();
        low = 999;
        for (int z = 0; z < HN; z++)
            for (int x = 0; x < HN; x++) {
                float u = x / (float)HN, v = z / (float)HN, wu = u + .05f * pn(u * 4, v * 4, 4, sd + 11),
                      wv = v + .05f * pn(u * 4, v * 4, 4, sd + 12);
                float big = pn(wu * 3, wv * 3, 3, sd + 1), mid = pn(wu * 7, wv * 7, 7, sd + 2),
                      sm = pn(u * 20, v * 20, 20, sd + 3), ridge = 1 - fabsf(pn(wu * 5, wv * 5, 5, sd + 4)) * 2;
                int i = I(x, z);
                town[i] = clampf(
                    th->town + th->spread * pn(u * 4, v * 4, 4, sd + 21) + th->spread * .5f * pn(u * 9, v * 9, 9, sd + 22), 0, 1);
                wood[i] = clampf(
                    th->wood + .7f * pn(u * 6, v * 6, 6, sd + 31) + .3f * pn(u * 16, v * 16, 16, sd + 32) - town[i] * .35f, 0, 1);
                float wild = 1 - smooth(.35f, .6f, town[i]);
                h[i] = CEIL - (big * 14 + mid * 7 * (.4f + .6f * wild) + sm * 1.6f * wild + tmax(0.0f, ridge - .45f) * 20 * wild);
                road[i] = 14;
                low = tmin(low, h[i]);
            }
        // towns: the best-suited spots that keep their distance from each other
        std::vector<vec3> c, nodes;
        for (int i = 0; i < 500; i++) {
            vec3 p = V(rr(0, WORLD), 0, rr(0, WORLD));
            p.y = samp(town, p.x, p.z) + ceilN(p.x, p.z).y * -.2f;
            c.push_back(p);
        }
        std::sort(c.begin(), c.end(), [](const vec3& a, const vec3& b) { return a.y > b.y; });
        for (size_t i = 0; i < c.size() && nodes.size() < 15; i++) {
            bool ok = true;
            for (size_t k = 0; k < nodes.size(); k++) {
                vec3 d = delta(c[i], nodes[k]);
                d.y = 0;
                if (len(d) < 92) ok = false;
            }
            if (ok) nodes.push_back(c[i]);
        }
        nTown = (int)nodes.size();
        for (size_t i = 0; i < nodes.size(); i++) {
            std::vector<std::pair<float, int>> o;
            for (size_t k = 0; k < nodes.size(); k++)
                if (k != i) {
                    vec3 d = delta(nodes[k], nodes[i]);
                    d.y = 0;
                    o.push_back(std::make_pair(len(d), (int)k));
                }
            std::sort(o.begin(), o.end());
            for (int k = 0; k < 3 && k < (int)o.size(); k++) {
                if (k == 2 && chance(.5f)) continue;
                std::vector<vec3> p;
                if (route(nodes[i], nodes[o[k].second], p)) {
                    stampRoad(p);
                    roads.push_back(p);
                }
            }
        }
        size_t mains = roads.size();
        for (size_t i = 0; i < mains; i++)
            for (size_t k = 4; k + 4 < roads[i].size(); k += 7) {
                vec3 p = roads[i][k];
                float d = samp(town, p.x, p.z);
                if (!chance((d - .42f) * 2.2f)) continue;
                vec3 t = norm(roads[i][k + 1] - roads[i][k - 1]);
                float a = atan2f(t.z, t.x) + (chance(.5f) ? 1 : -1) * rr(1.2f, 1.9f), bendy = rr(-.035f, .035f);
                std::vector<vec3> q;
                q.push_back(p);
                int n = (int)rr(7, 18);
                for (int s = 0; s < n; s++) {
                    a += bendy + rr(-.05f, .05f);
                    p = p + V(cosf(a), 0, sinf(a)) * 4;
                    if (s > 2 && samp(road, p.x, p.z) < 7) {
                        q.push_back(p);
                        break;
                    }
                    q.push_back(p);
                }
                stampRoad(q);
                roads.push_back(q);
            }
        nRoad = (int)roads.size();
        // buildings line the roads and face them
        for (size_t i = 0; i < roads.size(); i++) {
            for (int side = -1; side <= 1; side += 2) {
                float skip = rr(0, 8);
                for (size_t k = 1; k + 1 < roads[i].size(); k++) {
                    vec3 a = roads[i][k], t = roads[i][k + 1] - roads[i][k - 1];
                    float st = len(roads[i][k + 1] - a);
                    skip -= st;
                    if (skip > 0) continue;
                    t = norm(t);
                    float d = samp(town, a.x, a.z) + rr(-.08f, .08f);
                    if (d < .20f || !chance(clampf(d * 1.7f, .1f, .95f))) {
                        skip = rr(4, 12);
                        continue;
                    }
                    Foot f = {};
                    f.front = -side;
                    bool house = d < .42f;
                    f.hw = house ? rr(3, 5) : rr(4.5f, 6.5f + 4 * d);
                    f.hd = house ? rr(3, 4.5f) : rr(4.5f, 6 + 4 * d);
                    f.yaw = atan2f(t.z, t.x) + (house ? rr(-.12f, .12f) : 0);
                    float off = 5.6f + f.hd + (house ? rr(1, 5) : rr(0, 1.5f));
                    vec3 n = V(-t.z, 0, t.x) * (float)side;
                    f.x = wrapPos(a.x + n.x * off);
                    f.z = wrapPos(a.z + n.z * off);
                    f.rad = sqrtf(f.hw * f.hw + f.hd * f.hd);
                    if (ceilN(f.x, f.z).y > -.72f || !clearFoot(f, house ? 2.5f : 1.2f)) {
                        skip = 3;
                        continue;
                    }
                    building(f, d);
                    skip = f.hw * 2 + (house ? rr(3, 9) : rr(1.5f, 6));
                }
            }
        }
        for (int i = 0; i < 900; i++) {
            float x = rr(0, WORLD), z = rr(0, WORLD), d = samp(town, x, z);
            if (d < .5f || feet.empty()) continue;
            const Foot* nf = &feet[0];
            float bd = 1e9f;
            for (size_t k = 0; k < feet.size(); k++) {
                float dx = wrapDelta(feet[k].x - x), dz = wrapDelta(feet[k].z - z), q = dx * dx + dz * dz;
                if (q < bd) {
                    bd = q;
                    nf = &feet[k];
                }
            }
            Foot f = {};
            f.x = x;
            f.z = z;
            f.yaw = nf->yaw;
            f.hw = rr(4, 8);
            f.hd = rr(4, 8);
            f.rad = sqrtf(f.hw * f.hw + f.hd * f.hd);
            if (bd < 2500 && ceilN(x, z).y < -.75f && clearFoot(f, 2)) building(f, d * rr(.75f, 1));
        }
        // catwalks, strung between neighbours that are tall enough
        size_t nb = feet.size();
        int made = 0;
        for (int i = 0; i < 6000 && made < th->walks && nb > 2; i++) {
            const Foot& a = feet[rnd32(r) % nb];
            const Foot& b = feet[rnd32(r) % nb];
            float dx = wrapDelta(b.x - a.x), dz = wrapDelta(b.z - a.z), L = sqrtf(dx * dx + dz * dz);
            if (&a == &b || L < 15 || L > 46) continue;
            float yl = tmax(a.bottom, b.bottom) + 10, yh = tmin(a.top, b.top) - 12;
            if (yh < yl) continue;
            float y = rr(yl, yh), yaw = atan2f(dz, dx);
            vec3 m = V(a.x + dx * .5f, y, a.z + dz * .5f);
            if (!freeAt(m, 3)) continue;
            box(m, V(L * .5f, .25f, 1.5f), yaw, MAT_SLAB, V(.58f, .52f, .48f));
            for (int s = -1; s <= 1; s += 2)
                box(V(m.x - sinf(yaw) * 1.45f * s, y - .9f, m.z + cosf(yaw) * 1.45f * s), V(L * .5f, .05f, .05f), yaw, MAT_MODEL,
                    V(.40f, .34f, .30f), false);
            perch.push_back(m + V(0, .25f, 0));
            Walk w = { m.x, y, m.z, yaw, L * .5f };
            walks.push_back(w);
            made++;
        }
        // the works: chimneys and tanks, still going
        for (int i = 0, n = 0; i < 3000 && n < th->stacks; i++) {
            float x = rr(0, WORLD), z = rr(0, WORLD);
            if (samp(town, x, z) < .40f) continue;
            bool tank = chance(.35f);
            Foot f = {};
            float R = tank ? rr(3, 5.5f) : rr(1.2f, 2.4f);
            f.x = x;
            f.z = z;
            f.hw = f.hd = R;
            f.rad = R * 1.2f;
            if (!clearFoot(f, 1.5f)) continue;
            float y = ceil_(x, z) + 3, L = tank ? rr(9, 15) : rr(34, 70);
            L = tmin(L, y + 42);
            f.top = y;
            f.bottom = y - L;
            feet.push_back(f);
            vec3 t = chance(.5f) ? V(.66f, .36f, .26f) : V(.52f, .50f, .48f);
            thing(M_STACK, MAT_MODEL, V(x, y, z), rr(0, 6.28f), V(R, L, R), t, sqrtf(R * R + L * L), .8f);
            Shape s = {};
            s.kind = 1;
            s.c = V(x, y, z);
            s.h = V(R, L, R);
            s.r0 = R;
            s.r1 = R * .8f;
            s.rad = R;
            addShape(s);
            float ly = y - L * rr(.45f, .8f);
            box(V(x, ly, z), V(R + 1.7f, .22f, R + 1.7f), rr(0, 3), MAT_SLAB, V(.45f, .42f, .40f));
            perch.push_back(V(x + R + .8f, ly + .22f, z));
            if (!tank) beacons.push_back(V(x, y - L - .3f, z));
            n++;
        }
        // where nobody builds: spires of bare rock
        for (int i = 0; i < (int)th->spires; i++) {
            float x = rr(0, WORLD), z = rr(0, WORLD), d = samp(town, x, z);
            if (d > .42f || samp(road, x, z) < 13 || !chance(1.1f - d * 2)) continue;
            float R = rr(2.6f, 8.5f) * (1.15f - d) * th->spireSize, L = R * rr(2.4f, 6.5f);
            Foot f = {};
            f.x = x;
            f.z = z;
            f.hw = f.hd = R * .8f;
            f.rad = R;
            if (!clearFoot(f, 3)) continue;
            float y = ceil_(x, z) + 4;
            L = tmin(L + 4, y + 48);
            f.top = y;
            f.bottom = y - L;
            feet.push_back(f);
            vec3 t = V(.56f, .47f, .43f) * rr(.82f, 1.1f);
            cone(V(x, y, z), L, R, R * .18f, M_ROCK0 + (rnd32(r) & 1), t);
            if (R > 4)
                for (int k = 0; k < 2; k++) {
                    float a = rr(0, 6.28f);
                    cone(V(x + cosf(a) * R, y, z + sinf(a) * R), L * rr(.35f, .6f), R * .5f, R * .09f, M_ROCK0 + (rnd32(r) & 1),
                         t * .95f);
                }
        }
        // pieces that came loose and never fell: islands, right way up
        for (int i = 0, n = 0; i < 4000 && n < th->isles; i++) {
            float R = rr(3.5f, 11), L = R * rr(.9f, 1.7f);
            vec3 p = V(rr(0, WORLD), rr(-38, 40), rr(0, WORLD));
            if (!freeAt(p + V(0, 4, 0), R + 4) || !freeAt(p - V(0, L * .5f, 0), R * .7f + 2)) continue;
            cone(p, L, R, R * .16f, M_ROCK0 + (rnd32(r) & 1), V(.58f, .48f, .42f) * rr(.85f, 1.1f));
            perch.push_back(p);
            int tr = (int)(R * rr(.1f, .6f));
            for (int k = 0; k < tr; k++) {
                float a = rr(0, 6.28f), q = R * rr(.35f, .8f), s = rr(.6f, 1.1f);
                thing(M_TREE0 + rnd32(r) % 3, MAT_MODEL, p + V(cosf(a) * q, -.1f, sinf(a) * q), rr(0, 6.28f), V(s, s, s),
                      V(1, 1, 1) * rr(.85f, 1.15f), 7 * s, 2.2f);
                softTree(things.back().p, s, things.back().mesh == M_PINE, false);
            }
            Isle is = { p, R, L, 0, 0 };
            isles.push_back(is);
            if (R > 6 && chance(theme == 6 ? .8f : .45f)) {
                float hx = rr(1.8f, 2.6f), yw = rr(0, 6.28f);
                box(p + V(0, 1.5f, 0), V(hx, 1.6f, hx), yw, MAT_WALL, TINTS[theme][rnd32(r) % 6]);
                isles.back().hut = hx;
                isles.back().yaw = yw;
            }
            n++;
        }
        // woods, hanging
        for (int i = 0; i < 7000; i++) {
            float x = rr(0, WORLD), z = rr(0, WORLD), w = samp(wood, x, z);
            if (!chance((w - .34f) * 2.4f) || samp(road, x, z) < 6 || ceilN(x, z).y > -.7f) continue;
            bool bad = false;
            for (size_t k = 0; k < feet.size() && !bad; k++) {
                float dx = wrapDelta(feet[k].x - x), dz = wrapDelta(feet[k].z - z);
                if (dx * dx + dz * dz < feet[k].rad * feet[k].rad) bad = true;
            }
            if (bad) continue;
            float s = rr(.7f, 1.5f);
            bool pine = ceil_(x, z) < CEIL - 6;
            thing(pine && chance(.8f) ? (int)M_PINE : M_TREE0 + (int)(rnd32(r) & 1), MAT_MODEL, V(x, ceil_(x, z) + .25f, z),
                  rr(0, 6.28f), V(s, s, s), V(1, 1, 1) * rr(.8f, 1.2f), 8 * s, 2.0f, true);
            softTree(things.back().p, s, things.back().mesh == M_PINE, true);
            softBox(V(x, ceil_(x, z) - 1.2f, z), V(.24f, 1.6f, .24f), 0);
            shapes.back().tag = TAG_TRUNK;
        }
        for (size_t i = 0; i < roads.size(); i++)
            for (size_t k = 2; k + 2 < roads[i].size(); k += 5) {
                vec3 p = roads[i][k], t = norm(roads[i][k + 1] - roads[i][k - 1]), n = V(-t.z, 0, t.x);
                float d = samp(town, p.x, p.z);
                if (d < .36f) continue;
                float sd2 = (k / 5) & 1 ? 1.0f : -1.0f;
                vec3 q = p + n * (4.6f * sd2);
                if (samp(road, q.x, q.z) > 4.0f) {
                    q.y = ceil_(q.x, q.z);
                    thing(M_LAMP, MAT_MODEL, q, atan2f(-n.x * sd2, n.z * sd2), V(1, 1, 1), V(1, 1, 1), 5, 0, true);
                    softBox(q - V(0, 2.3f, 0), V(.15f, 2.3f, .15f), 0);
                    lamps.push_back(canon(q - V(0, 4.3f, 0) - n * (sd2 * 1.0f)));
                }
                if (chance(.45f)) {
                    vec3 w = p + n * (2.4f * -sd2);
                    w.y = ceil_(w.x, w.z);
                    static const vec3 CP[5] = { { .85f, .36f, .28f },
                                                { .90f, .86f, .76f },
                                                { .30f, .50f, .56f },
                                                { .88f, .68f, .30f },
                                                { .28f, .30f, .36f } };
                    thing(M_CAR, MAT_MODEL, w, atan2f(t.z, t.x) + PI / 2, V(1, 1, 1), CP[rnd32(r) % 5], 3, 0, true);
                    softBox(w - V(0, .72f, 0), V(.9f, .76f, 2.1f), things.back().yaw);
                    shapes.back().tag = TAG_CAR;
                }
            }
        // springs, where it is wet and steep: the water just keeps going
        for (int i = 0, n = 0; i < 3000 && n < th->falls; i++) {
            float x = rr(0, WORLD), z = rr(0, WORLD);
            if (samp(town, x, z) > .4f || samp(road, x, z) < 10 || ceilN(x, z).y < -.93f) continue;
            float y = ceil_(x, z), L = 90;
            if (!freeAt(V(x, y - 14, z), 4) || !freeAt(V(x, y - 40, z), 4)) continue;
            float R = rr(.8f, 2.0f);
            thing(M_FALL, MAT_WATER, V(x, y - L + 1, z), 0, V(R, L, R), V(1, 1, 1), L);
            n++;
        }
        start = V(0, 0, 0);
        dress();
        flip();
        yards();
    }
    void dress(); // dress.h
    void yards();
    // room for something r meters across, on ground that is flat enough and not on the road
    bool openAt(vec3 p, float r_) const {
        if (samp(road, p.x, p.z) < 4.6f + r_ || !walk(p.x, p.z) || groundN(p.x, p.z).y < .955f) return false;
        bool ok = true;
        vec3 q = V(p.x, ground(p.x, p.z) + .9f, p.z);
        near_(q, r_ + .3f, [&](const Shape& s) {
            vec3 n;
            if (dist(s, delta(q, s.c), n) < r_) ok = false;
        });
        return ok;
    }

    // Mirror the hanging world about its ceiling, so the ceiling is the ground and everything stands on it.
    void flip() {
        high = -999;
        for (int i = 0; i < HN * HN; i++) {
            h[i] = CEIL - h[i];
            high = tmax(high, h[i]);
        }
        for (Shape& s : shapes) {
            s.c.y = CEIL - s.c.y;
            s.up = true;
            if (s.tag) s.soft = false; // cars and trunks are in the way when you are on foot
        }
        std::vector<Thing> keep;
        keep.reserve(things.size());
        for (Thing t : things) {
            t.p.y = CEIL - t.p.y;
            t.pitch = -t.pitch;
            switch (t.mesh) {
            case M_FALL:
            case M_VINE:
            case M_ROOTS: continue;                                                          // only made sense over the sky
            case M_ROOF:
            case M_ROCK0:
            case M_ROCK1:
            case M_STACK:
            case M_PIPE: t.flip = true; break;                                               // modelled as they hang
            case M_TREE0:
            case M_TREE1:
            case M_PINE:
            case M_BUSH:
            case M_TUFT:
            case M_FLOWER: t.flip = false; t.mat = MAT_LEAF; break;                          // these move in the wind
            case M_LANTERNS:
            case M_LAUNDRY:
            case M_WIRE: t.flip = false; t.mat = MAT_CLOTH; break;
            case M_CUBE:
                if (t.s.y == .07f) t.s.y = .02f; // paint on the road
                t.flip = false;
                break;
            default: t.flip = false;
            }
            keep.push_back(t);
        }
        things.swap(keep);
        for (vec3& p : perch) p.y = CEIL - p.y;
        for (vec3& p : lamps) p.y = CEIL - p.y;
        for (vec3& p : beacons) p.y = CEIL - p.y;
        // where feet can go
        for (int z = 0; z < HN; z++)
            for (int x = 0; x < HN; x++) {
                vec3 p = V(x * CELL + 1, 0, z * CELL + 1);
                p.y = ground(p.x, p.z) + .9f;
                u8 b = 0;
                near_(p, 1.3f, [&](const Shape& s) {
                    vec3 n;
                    if (s.tag != TAG_TRUNK && dist(s, delta(p, s.c), n) < .75f) b = 1;
                });
                nav[I(x, z)] = b;
            }
        // start on a street, in the most built-up spot that is open enough
        float bs = -1e9f;
        for (const std::vector<vec3>& rd : roads)
            for (size_t i = 2; i + 2 < rd.size(); i += 2) {
                vec3 p = canon(rd[i]);
                int open = 0;
                for (int k = 0; k < 49; k++) open += !nav[I((int)(p.x / CELL) + k % 7 - 3, (int)(p.z / CELL) + k / 7 - 3)];
                float s = samp(town, p.x, p.z) * 20 + open * .5f;
                if (open > 34 && s > bs) {
                    bs = s;
                    start = V(p.x, ground(p.x, p.z), p.z);
                }
            }
    }
    float ground(float x, float z) const { return samp(h, x, z); }
    vec3 groundN(float x, float z) const {
        float e = 1.5f;
        return norm(V(ground(x - e, z) - ground(x + e, z), 2 * e, ground(x, z - e) - ground(x, z + e)));
    }
    bool walk(float x, float z) const { return !nav[I((int)floorf(x / CELL), (int)floorf(z / CELL))]; }
    // the highest thing to stand on at or below y
    float floorAt(vec3 p) const {
        float g = ground(p.x, p.z);
        near_(p, .3f, [&](const Shape& s) {
            if (s.kind || s.tag == TAG_TRUNK) return;
            vec3 d = delta(p, s.c);
            float x = d.x * s.cy + d.z * s.sy, z = -d.x * s.sy + d.z * s.cy, t = s.c.y + s.h.y;
            if (fabsf(x) < s.h.x && fabsf(z) < s.h.z && t <= p.y + .3f) g = tmax(g, t);
        });
        return g;
    }

    // ---- queries
    template <class F> void near_(vec3 p, float rad, F f) const {
        int x0 = (int)floorf((p.x - rad) / 16), x1 = (int)floorf((p.x + rad) / 16), z0 = (int)floorf((p.z - rad) / 16),
            z1 = (int)floorf((p.z + rad) / 16);
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++) {
                const std::vector<int>& b = bucket[(z & (BN - 1)) * BN + (x & (BN - 1))];
                for (size_t i = 0; i < b.size(); i++)
                    if (!shapes[b[i]].soft) f(shapes[b[i]]);
            }
    }
    // Signed distance from a point (relative to the shape) to its surface, and the way out.
    static float dist(const Shape& s, vec3 p, vec3& n) {
        if (s.kind == 1 && s.up) {
            Shape q = s;
            q.up = false;
            p.y = -p.y;
            float d = dist(q, p, n);
            n.y = -n.y;
            return d;
        }
        if (s.kind == 0) {
            float x = p.x * s.cy + p.z * s.sy, z = -p.x * s.sy + p.z * s.cy, qx = fabsf(x) - s.h.x, qy = fabsf(p.y) - s.h.y,
                  qz = fabsf(z) - s.h.z;
            vec3 l;
            float d;
            if (qx < 0 && qy < 0 && qz < 0) {
                if (qy >= qx && qy >= qz) {
                    l = V(0, p.y > 0 ? 1.0f : -1.0f, 0);
                    d = qy;
                } else if (qx >= qz) {
                    l = V(x > 0 ? 1.0f : -1.0f, 0, 0);
                    d = qx;
                } else {
                    l = V(0, 0, z > 0 ? 1.0f : -1.0f);
                    d = qz;
                }
            } else {
                l = V(tmax(qx, 0.0f) * (x > 0 ? 1 : -1), tmax(qy, 0.0f) * (p.y > 0 ? 1 : -1), tmax(qz, 0.0f) * (z > 0 ? 1 : -1));
                d = len(l);
                l = norm(l);
            }
            n = V(l.x * s.cy - l.z * s.sy, l.y, l.x * s.sy + l.z * s.cy);
            return d;
        }
        float l = sqrtf(p.x * p.x + p.z * p.z), L = s.h.y, k = (s.r0 - s.r1) / L, ux = l > 1e-4f ? p.x / l : 1,
              uz = l > 1e-4f ? p.z / l : 0;
        if (p.y >= -.6f && l < s.r0 + k * tmin(p.y, 0.0f)) {
            n = V(0, 1, 0);
            return p.y;
        }
        if (p.y > 0) {
            float e = l - s.r0;
            n = norm(V(ux * e, p.y, uz * e));
            return sqrtf(e * e + p.y * p.y);
        }
        if (p.y < -L) {
            float y = p.y + L;
            if (l < s.r1) {
                n = V(0, -1, 0);
                return -y;
            }
            float e = l - s.r1;
            n = norm(V(ux * e, y, uz * e));
            return sqrtf(e * e + y * y);
        }
        float q = 1 / sqrtf(1 + k * k);
        n = V(ux * q, -k * q, uz * q);
        return (l - (s.r0 + k * p.y)) * q;
    }
    static bool ray(const Shape& s, vec3 o, vec3 d, float maxT, Hit& h) {
        if (s.kind == 1 && s.up) {
            Shape q = s;
            q.up = false;
            o.y = -o.y;
            d.y = -d.y;
            bool got = ray(q, o, d, maxT, h);
            h.n.y = -h.n.y;
            return got;
        }
        if (s.kind == 0) {
            float O[3] = { o.x * s.cy + o.z * s.sy, o.y, -o.x * s.sy + o.z * s.cy },
                  D[3] = { d.x * s.cy + d.z * s.sy, d.y, -d.x * s.sy + d.z * s.cy }, H[3] = { s.h.x, s.h.y, s.h.z }, t0 = -1e9f,
                  t1 = maxT;
            int ax = 0;
            for (int i = 0; i < 3; i++) {
                if (fabsf(D[i]) < 1e-8f) {
                    if (fabsf(O[i]) > H[i]) return false;
                    continue;
                }
                float a = (-H[i] - O[i]) / D[i], b = (H[i] - O[i]) / D[i];
                if (a > b) {
                    float q = a;
                    a = b;
                    b = q;
                }
                if (a > t0) {
                    t0 = a;
                    ax = i;
                }
                t1 = tmin(t1, b);
                if (t0 > t1) return false;
            }
            if (t0 < 0) return false;
            float g = D[ax] > 0 ? -1.0f : 1.0f;
            h.t = t0;
            h.n = ax == 1 ? V(0, g, 0) : ax == 0 ? V(g * s.cy, 0, g * s.sy) : V(-g * s.sy, 0, g * s.cy);
            return true;
        }
        float L = s.h.y, k = (s.r0 - s.r1) / L, R = s.r0 + k * o.y, S = k * d.y, A = d.x * d.x + d.z * d.z - S * S,
              B = o.x * d.x + o.z * d.z - R * S, C = o.x * o.x + o.z * o.z - R * R, best = maxT;
        bool got = false;
        if (fabsf(A) > 1e-9f) {
            float D = B * B - A * C;
            if (D >= 0) {
                D = sqrtf(D);
                for (int g = -1; g <= 1; g += 2) {
                    float t = (-B + g * D) / A, y = o.y + d.y * t;
                    if (t > 1e-4f && t < best && y <= 0 && y >= -L && s.r0 + k * y > 0) {
                        float x = o.x + d.x * t, z = o.z + d.z * t;
                        vec3 n = norm(V(x, -k * sqrtf(x * x + z * z), z));
                        if (dot(n, d) < 0) {
                            best = t;
                            h.n = n;
                            got = true;
                        }
                    }
                }
            }
        }
        for (int g = 0; g < 2; g++) {
            float py = g ? -L : 0, pr = g ? s.r1 : s.r0;
            if (fabsf(d.y) < 1e-8f || (g ? d.y < 0 : d.y > 0)) continue;
            float t = (py - o.y) / d.y, x = o.x + d.x * t, z = o.z + d.z * t;
            if (t > 1e-4f && t < best && x * x + z * z < pr * pr) {
                best = t;
                h.n = V(0, g ? -1.0f : 1.0f, 0);
                got = true;
            }
        }
        h.t = best;
        return got;
    }
    bool cast(vec3 o, vec3 d, float maxT, Hit& out,
              bool rope = false) const { // d must be unit length; walks the bucket grid. rope: catch on soft things too
        float best = maxT;
        bool got = false;
        int cx = (int)floorf(o.x / 16), cz = (int)floorf(o.z / 16), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
        float ix = fabsf(d.x) > 1e-8f ? 1 / fabsf(d.x) : 1e9f, iz = fabsf(d.z) > 1e-8f ? 1 / fabsf(d.z) : 1e9f,
              tx = (d.x > 0 ? (cx + 1) * 16 - o.x : o.x - cx * 16) * ix,
              tz = (d.z > 0 ? (cz + 1) * 16 - o.z : o.z - cz * 16) * iz, t = 0;
        while (t < best) {
            const std::vector<int>& b = bucket[(cz & (BN - 1)) * BN + (cx & (BN - 1))];
            vec3 mid = V(cx * 16 + 8.0f, 0, cz * 16 + 8.0f);
            for (size_t i = 0; i < b.size(); i++) {
                const Shape& s = shapes[b[i]];
                if (s.soft && !rope) continue;
                vec3 c = mid + delta(s.c, mid);
                Hit h;
                if (ray(s, o - c, d, best, h) && h.t < best) {
                    best = h.t;
                    out = h;
                    got = true;
                }
            }
            if (tx < tz) {
                t = tx;
                tx += 16 * ix;
                cx += sx;
            } else {
                t = tz;
                tz += 16 * iz;
                cz += sz;
            }
        }
        float t0 = 0;
        if (o.y > high) {
            if (d.y >= 0)
                t0 = best;
            else
                t0 = (high - o.y) / d.y;
        }
        for (float p = t0; p < best;) {
            vec3 q = o + d * p;
            float g = q.y - ground(q.x, q.z);
            if (g < .02f) {
                best = p;
                got = true;
                out.t = p;
                out.n = groundN(q.x, q.z);
                break;
            }
            p += tmax(.15f, g * .42f);
        }
        out.t = best;
        return got;
    }
    bool sees(vec3 a, vec3 b) const {
        vec3 d = delta(b, a);
        float L = len(d);
        Hit h;
        return L < .01f || !cast(a, d * (1 / L), L - .05f, h);
    }
    // Push a ball out of everything; returns how many surfaces it touched and reports each normal.
    template <class F> int push(vec3& p, float rad, F onHit) const {
        int n = 0;
        near_(p, rad + .5f, [&](const Shape& s) {
            vec3 q;
            float d = dist(s, delta(p, s.c), q);
            if (d < rad) {
                p += q * (rad - d);
                onHit(q);
                n++;
            }
        });
        float g = p.y - ground(p.x, p.z);
        vec3 m = groundN(p.x, p.z);
        g *= m.y;
        if (g < rad) {
            p += m * (rad - g);
            onHit(m);
            n++;
        }
        return n;
    }
    void pack(std::vector<float>& o) const {
        o.resize(HN * HN * 4);
        for (int i = 0; i < HN * HN; i++) {
            o[i * 4] = h[i];
            o[i * 4 + 1] = road[i];
            o[i * 4 + 2] = town[i];
            o[i * 4 + 3] = wood[i];
        }
    }
};
