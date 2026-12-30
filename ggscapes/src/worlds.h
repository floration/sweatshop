// worlds.h - ready-made node worlds. Every other project's landscape is one: its own height formula in a "Game ground" node, with its
// colors, water and growth as ordinary nodes around it, so any of them can be taken apart and changed. And a few to start from.
#pragma once
#include "graph.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // recipes: small rather than fast, until the end of the file
#pragma optimize("gs", on)
#endif

enum { SKY_FIRST_OWN = 10, SKY_FIRST_ORBS = 24, SKY_FIRST_WEATHER = 31, SKY_FIRST_SPACE = 47, SKY_COUNT = 56, SKY_DRIFT = 9, SKY_PIC = 100 };
namespace worlds {
static vec3 rgb(u32 c) { return V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f); }

// ---- skies
struct SkyMade {
    const char *name, *project;
    u32 top, hor, sun;
    float night;
};
static const SkyMade SKIES[SKY_COUNT - SKY_FIRST_OWN] = {
    { "meadow", "coastr", 0x3f7fd8, 0xc4e2f4, 0xfff2d0, 0 },     { "desert", "coastr", 0x4a86c5, 0xf3d6ae, 0xffe2b0, 0 },
    { "tundra", "coastr", 0x5d78c4, 0xf6c2a8, 0xffd8c0, 0 },     { "neon", "coastr", 0x04030c, 0x3a1258, 0xff7ae0, .95f },
    { "volcano", "coastr", 0x2a0f0c, 0xc0532a, 0xffa060, .3f },  { "autumn", "coastr", 0x5f8fc9, 0xf2d9b5, 0xffe6b8, 0 },
    { "farmland", "divers", 0x386bd9, 0xb8d1f0, 0xfff4da, 0 },   { "mesa sunset", "divers", 0x4766b8, 0xfab87a, 0xffd9a0, 0 },
    { "over the isles", "divers", 0x2e7ae6, 0xc2e0f5, 0xfff8e4, 0 }, { "thin air", "divers", 0x6b8ab8, 0xd1dbeb, 0xffffff, 0 },
    { "neon dusk", "divers", 0x120f38, 0xeb615c, 0xffb080, .7f }, { "flat white", "ggscapes", 0xc6ced2, 0xe8ecec, 0xffffff, 0 },
    { "deep space", "ggscapes", 0x020308, 0x0a0d18, 0xffffff, 1 }, { "blood", "johnjohn", 0x3a0a10, 0xa84438, 0xffb090, .1f },
    // with more than one sun, or planets: orbsOf in orbs.h says which
    { "two suns", "ggscapes", 0x3f78c0, 0xf2cfa4, 0xfff0cc, 0 }, { "ringed giant", "ggscapes", 0x1c2a58, 0xc88a80, 0xffd2a8, .4f },
    { "red giant", "ggscapes", 0x2a1218, 0xb0583c, 0xffc090, .2f }, { "earthrise", "ggscapes", 0x020308, 0x0a0d18, 0xffffff, 1 },
    { "crowded sky", "ggscapes", 0x141c44, 0x7c6a94, 0xffe0c0, .6f }, { "eclipse", "ggscapes", 0x3f74b8, 0xd8c4a8, 0xfff0d8, 0 },
    { "another sun", "ggscapes", 0x0a0820, 0x4a2468, 0xff9ae0, .8f },
    // with weather: SKY_WEATHER in weather.h says which, in this order
    { "fair weather", "ggscapes", 0x3a7fd6, 0xcfe6f6, 0xfff4d8, 0 }, { "thunderstorm", "ggscapes", 0x44505e, 0x8a959c, 0xdfe2de, .1f },
    { "steady rain", "ggscapes", 0x6a7884, 0xa8b2b6, 0xe6e8e4, 0 }, { "after the rain", "ggscapes", 0x4f86c4, 0xe6d8c0, 0xffe2b0, 0 },
    { "first snow", "ggscapes", 0x8fa2b8, 0xdce4ea, 0xfff4e4, 0 }, { "blizzard", "ggscapes", 0xa4b0bc, 0xd4dce2, 0xf4f4f0, 0 },
    { "morning fog", "ggscapes", 0x7c9cc4, 0xf0dac0, 0xffe0b4, 0 }, { "sandstorm", "ggscapes", 0x94703f, 0xd0a062, 0xffd890, 0 },
    { "mackerel evening", "ggscapes", 0x3a5a9c, 0xf4a878, 0xffc488, 0 }, { "northern lights", "ggscapes", 0x050b1c, 0x17304a, 0xa8c8e4, 1 },
    { "ash and embers", "ggscapes", 0x3a2824, 0x9c4c34, 0xff9050, .3f }, { "balloon morning", "ggscapes", 0x5a94d8, 0xfbe2c0, 0xffe4b0, 0 },
    { "noon over the reef", "ggscapes", 0x2a80dc, 0xbfe6f4, 0xfff8e0, 0 }, { "light down a shaft", "ggscapes", 0x4a88cc, 0xd4e8e8, 0xfff4d4, 0 },
    { "moon on the water", "ggscapes", 0x050a1a, 0x1c3450, 0xb8d0ec, .95f }, { "no sky at all", "ggscapes", 0x010102, 0x040406, 0x8c94a4, .6f },
    // out in space, with orbs and weather both
    { "nebula", "ggscapes", 0x05040c, 0x100a1c, 0xffffff, 1 }, { "the red planet", "ggscapes", 0xa07858, 0xe0b488, 0xf6f4ff, 0 },
    { "blue evening on Mars", "ggscapes", 0x54464a, 0x9c847c, 0x7cc4ff, .3f }, { "over the rings", "ggscapes", 0x020308, 0x0a0c14, 0xffffff, 1 },
    { "heart of the galaxy", "ggscapes", 0x04040a, 0x0c0b12, 0xfff0dc, 1 }, { "shooting stars", "ggscapes", 0x060c20, 0x1c2c4c, 0xb8ccec, 1 },
    { "black hole", "ggscapes", 0x030205, 0x100806, 0xffc890, 1 },
    { "beyond every evening", "ggscapes", 0x10123c, 0xb4687c, 0xffc890, .7f },
    { "late in the day", "ggscapes", 0x4a80c0, 0xf2dcc0, 0xffdca4, 0 },
};
enum { SKY_REEF = 43, SKY_SHAFT, SKY_MOON, SKY_NONE, SKY_NEBULA, SKY_MARS, SKY_MARS_EVENING, SKY_RINGS, SKY_GALAXY, SKY_METEORS, SKY_HOLE, SKY_BEYOND, SKY_LATE };
static bool airless(const char* sky) {
    for (const char* n : { "deep space", "earthrise", "nebula", "over the rings", "heart of the galaxy", "black hole" })
        if (!strcmp(sky, n)) return true;
    return false;
}
static SkyPal makePal(const SkyMade& m) { // ten colors out of three
    vec3 t = rgb(m.top), h = rgb(m.hor), s = rgb(m.sun);
    float l = clampf(h.x * .3f + h.y * .59f + h.z * .11f, 0, 1), bright = lerpf(.45f, .80f, smooth(.1f, .7f, l)), dim = lerpf(1, .72f, smooth(.4f, .9f, l)), dark = 1 - smooth(0, .3f, l);
    if (airless(m.name)) bright = 1.1f, dark = .25f; // no air, but the sun is as strong as ever
    if (!strcmp(m.name, "flat white")) bright = .42f;
    SkyPal p = { m.name, m.project, { h, mix(h, s, .45f), t, mix(h, t, .3f) * .85f, s, mix(t, h, .55f) * .8f, mix(h, V(1, 1, 1), .35f * l + .1f), s * bright, mix(h, V(.6f, .52f, .46f), .4f) * ((.35f + .5f * l) * dim), mix(t, h, .35f) * ((.25f + .45f * l) * dim) + V(.03f, .04f, .05f) + V(.13f, .10f, .18f) * dark }, m.night };
    return p;
}
} // namespace worlds
static const SkyPal& skyPal(int i) { // 0-8 hangtown's, 9 drifts through those, 10 and up from everywhere else
    static std::vector<SkyPal> own;
    static bool built = [] {
        for (const worlds::SkyMade& m : worlds::SKIES) own.push_back(worlds::makePal(m));
        for (int i = SKY_FIRST_WEATHER; i < SKY_COUNT; i++) { // the light around these suns is bright: so is the sun
            vec3& c = own[i - SKY_FIRST_OWN].c[4];
            c = mix(c, V(1, 1, 1), .5f) * 1.08f;
        }
        return true;
    }();
    (void)built;
    if (i >= SKY_FIRST_OWN && i < SKY_COUNT) return own[i - SKY_FIRST_OWN];
    return hangtown::SKIES[tmax(0, tmin(i, 8))];
}

namespace worlds {
// ---- putting graphs together
struct Mk {
    Graph g;
    int node(int type, const char* label, std::initializer_list<std::pair<int, float>> set, int a = -1, int b = -1, int c = -1) {
        Node n = newNode(type);
        n.label = label;
        for (auto& s : set) n.v[s.first] = s.second;
        n.in[0] = a;
        n.in[1] = b;
        n.in[2] = c;
        g.n.push_back(n);
        return (int)g.n.size() - 1;
    }
    void color(int n, int at, u32 c) {
        vec3 k = rgb(c);
        g.n[n].v[at] = k.x;
        g.n[n].v[at + 1] = k.y;
        g.n[n].v[at + 2] = k.z;
    }
    int world(int h, u32 bare, float water = NO_WATER, u32 waterCol = 0, bool glows = false) {
        int n = node(N_WORLD, "", {}, h);
        color(n, 2, bare);
        if (water > NO_WATER) {
            g.n[n].v[5] = 1;
            g.n[n].v[6] = water;
            color(n, 7, waterCol);
            g.n[n].v[10] = glows;
        }
        return n;
    }
    int paint(const char* label, int mask, u32 a, u32 b, float layer, float patchy = .3f, int t = -1) {
        int n = node(N_PAINT, label, { { 7, patchy }, { 8, layer } }, mask, t);
        color(n, 0, a);
        color(n, 3, b);
        return n;
    }
    int scatter(const char* label, const char* what, int mask, std::initializer_list<std::pair<int, float>> set) {
        int n = node(N_SCATTER, label, set, mask);
        g.n[n].what = what;
        return n;
    }
    int roads(const char* label, const char* what, int mask, std::initializer_list<std::pair<int, float>> set) {
        int n = node(N_ROADS, label, set, mask);
        g.n[n].what = what;
        return n;
    }
    GraphP done() {
        g.tidy();
        return std::make_shared<Graph>(g);
    }
};

// ---- the other projects
enum { W_LEVEL, W_LOW, W_HIGH, W_DIP, W_ANY, W_AFLOAT }; // where things grow: level ground, by the water, high up, in hollows, anywhere, on the water
struct Grows {
    const char* what;
    float every, often, least, most, groups;
    int where;
};
struct Spec {
    const char *name, *ground, *about;
    float size, height, raise, east, south;
    float water;
    u32 waterCol;
    bool glows;
    u32 a, b, rock;
    float steep;       // degrees where rock starts to show
    u32 sand;
    float sandTop;     // meters above the water
    u32 snow;
    float snowFrom;
    float road;        // a road lies at exactly this height, or 0
    int sky;
    Grows grow[4];
};
#define DRY NO_WATER, 0, false
#define NOSAND 0, 0
#define NOSNOW 0, 0
static const Spec SPECS[] = {
    { "murk, the hills", "murk-hills", "Low hills with wrecks and broken walls in the gloom.", 1, 1, 0, 0, 0, DRY, 0x59603f, 0x77704a, 0x5a5650, 30, NOSAND, NOSNOW, 0, 3,
      { { "mesh:dead_tree", 26, .6f, .8f, 1.4f, .5f, W_LEVEL }, { "mesh:boulder", 34, .5f, .5f, 1.8f, .2f, W_ANY }, { "mesh:wall_broken", 80, .7f, .8f, 1.2f, .4f, W_LEVEL }, { "mesh:truck_wreck", 128, .7f, 1, 1, 0, W_LEVEL } } },
    { "murk, frost", "murk-frost", "The same hills a winter later.", 1, 1, 0, 0, 0, DRY, 0xc9d3d8, 0xa7b4bd, 0x6d7378, 30, NOSAND, NOSNOW, 0, 6,
      { { "mesh:pine_snow", 18, .6f, .7f, 1.4f, .6f, W_LEVEL }, { "mesh:ice", 56, .5f, .6f, 1.6f, .3f, W_ANY }, { "mesh:wall_broken", 90, .6f, .8f, 1.2f, .4f, W_LEVEL }, { "mesh:truck_wreck", 170, .7f, 1, 1, 0, W_LEVEL } } },
    { "carpet, land and sea", "carpet-land", "Ridges and sounds, seen from a flying carpet.", 1, 1, 0, 0, 0, 0, 0x2c7f94, false, 0x5e8a41, 0x93a552, 0x857a68, 30, 0xdcc68e, 2.2f, NOSNOW, 0, 0,
      { { "mesh:palm", 15, .5f, .8f, 1.3f, .5f, W_LOW }, { "mesh:tree_green", 13, .5f, .8f, 1.3f, .7f, W_LEVEL }, { "mesh:tuft", 6, .5f, .8f, 1.6f, .4f, W_LEVEL }, { "mesh:stone", 16, .4f, .8f, 2.4f, .2f, W_ANY } } },
    { "carpet, under it", "carpet-cave", "The caves with their roof taken off, lakes and rivers in them.", 1, 1, 0, 0, 0, -5.5f, 0x1f6272, false, 0x6d6470, 0x84766f, 0x4c4552, 32, NOSAND, NOSNOW, 0, 8,
      { { "mesh:crystal", 26, .6f, .6f, 1.7f, .5f, W_DIP }, { "mesh:mushroom", 9, .5f, 1, 3, .7f, W_LEVEL }, { "mesh:boulder", 22, .4f, .5f, 1.5f, .2f, W_ANY } } },
    { "coastr, meadow", "coastr-meadow", "Six lands to lay a roller coaster over.", 1, 1, 0, 0, 0, 0, 0x3a8fc4, false, 0x5d9c3a, 0x9cc455, 0x8a8478, 32, 0xe3d39a, 2, NOSNOW, 0, 10,
      { { "mesh:tree_green", 14, .6f, .8f, 1.4f, .7f, W_LEVEL }, { "mesh:flower", 6, .5f, .8f, 1.5f, .6f, W_LEVEL }, { "mesh:tuft", 5, .5f, .8f, 1.4f, .2f, W_LEVEL } } },
    { "coastr, desert", "coastr-desert", "", 1, 1, 0, 0, 0, 0, 0x2aa198, false, 0xd99a5b, 0xc66c3a, 0xa5532f, 26, 0xf0cc8e, 2, NOSNOW, 0, 11,
      { { "mesh:cactus", 17, .5f, .7f, 1.4f, .3f, W_LEVEL }, { "mesh:slab_rock", 30, .5f, .6f, 1.8f, .2f, W_ANY }, { "mesh:palm", 12, .6f, .8f, 1.2f, .6f, W_LOW } } },
    { "coastr, tundra", "coastr-tundra", "", 1, 1, 0, 0, 0, 0, 0x5a7fa8, false, 0xdde6ee, 0xffffff, 0x5f6b78, 33, 0xc9d6df, 2, NOSNOW, 0, 12,
      { { "mesh:pine_snow", 13, .6f, .8f, 1.6f, .7f, W_LEVEL }, { "mesh:ice", 40, .5f, .6f, 1.8f, .3f, W_LOW }, { "mesh:boulder", 30, .4f, .6f, 1.6f, .2f, W_ANY } } },
    { "coastr, neon", "coastr-neon", "", 1, 1, 0, 0, 0, 0, 0xff2fd0, true, 0x3a2668, 0x552a88, 0x7a3ac0, 28, 0x3a1d5c, 2, NOSNOW, 0, 13,
      { { "mesh:crystal", 24, .7f, .8f, 2.2f, .4f, W_LEVEL }, { "mesh:shape_pyramid", 60, .5f, 4, 10, 0, W_LEVEL } } },
    { "coastr, volcano", "coastr-volcano", "", 1, 1, 0, 0, 0, 0, 0xff5a1a, true, 0x3b3433, 0x2a2424, 0x1c1818, 30, 0x5a4a42, 2, NOSNOW, 0, 14,
      { { "mesh:burnt_tree", 16, .5f, .7f, 1.4f, .5f, W_LEVEL }, { "mesh:boulder", 22, .5f, .5f, 2, .2f, W_ANY } } },
    { "coastr, autumn", "coastr-autumn", "", 1, 1, 0, 0, 0, 0, 0x4a7f9e, false, 0x8c7a3a, 0xb08a3e, 0x7d756a, 32, 0xd9c38f, 2, NOSNOW, 0, 15,
      { { "mesh:tree_gold", 12, .7f, .8f, 1.5f, .7f, W_LEVEL }, { "mesh:birch", 15, .5f, .8f, 1.3f, .7f, W_LEVEL }, { "mesh:tuft", 6, .5f, .8f, 1.4f, .2f, W_LEVEL } } },
    { "dingle, the hollow", "dingle", "A hollow in the hills with a stream through it.", 1, 1, 0, 0, 0, DRY, 0x5c7338, 0x7f8744, 0x6e6658, 34, NOSAND, NOSNOW, 0, 2,
      { { "mesh:tree_green", 11, .7f, .8f, 1.5f, .5f, W_HIGH }, { "mesh:fern", 5, .6f, .8f, 1.5f, .6f, W_LEVEL }, { "mesh:mushroom", 13, .5f, 1, 2, .7f, W_LEVEL }, { "mesh:stone", 14, .4f, .8f, 2, .2f, W_ANY } } },
    { "divers, farmland", "divers-farm", "Places to jump out of a plane over, at a quarter of their size.", .25f, .25f, 0, 0, -237, 0, 0x3b7ea6, false, 0x548c33, 0xccb352, 0x7a5638, 36, NOSAND, NOSNOW, 0, 16,
      { { "mesh:wheat", 4, .9f, .8f, 1.2f, .95f, W_LEVEL }, { "mesh:tree_green", 22, .5f, .6f, 1, .5f, W_LEVEL }, { "object:house", 110, .7f, .6f, .8f, 0, W_LEVEL } } },
    { "divers, mesas", "divers-mesa", "", .25f, .25f, 0, 0, 0, DRY, 0xdb9457, 0xbd7547, 0xa85233, 26, NOSAND, NOSNOW, 0, 17,
      { { "mesh:cactus", 22, .5f, .5f, 1, .3f, W_LEVEL }, { "mesh:joshua", 30, .5f, .5f, 1, .4f, W_LEVEL }, { "mesh:slab_rock", 30, .4f, .5f, 1.4f, .2f, W_ANY } } },
    { "divers, isles", "divers-isles", "", .25f, .25f, 0, 0, 0, 0, 0x2a9fc4, false, 0x47994a, 0x337333, 0x807868, 36, 0xebd699, 1.4f, NOSNOW, 0, 18,
      { { "mesh:palm", 10, .6f, .5f, 1, .5f, W_LOW }, { "mesh:tree_green", 9, .7f, .4f, .8f, .7f, W_LEVEL } } },
    { "divers, peaks", "divers-peaks", "", .25f, .25f, -190, 0, 0, DRY, 0x5c8542, 0x808c57, 0x70707f, 38, NOSAND, 0xf2f5fa, 150, 0, 19,
      { { "mesh:pine", 8, .7f, .4f, .8f, .5f, W_LOW }, { "mesh:boulder", 24, .5f, .5f, 2, .2f, W_ANY } } },
    { "divers, city plain", "divers-city", "", .25f, .5f, 0, -337, 0, 0, 0x2e4a66, false, 0x5c6058, 0x74736a, 0x5a5650, 36, NOSAND, NOSNOW, 0, 20,
      { { "object:skyscraper", 40, .5f, .8f, 1, .8f, W_LEVEL }, { "object:tower", 36, .5f, .8f, 1, .4f, W_LEVEL }, { "object:tenement", 30, .5f, .7f, 1, 0, W_LEVEL }, { "object:street lamp", 24, .5f, 1, 1, 0, W_LEVEL } } },
    { "flie, the island", "flie", "A 40 km island to fly round, here at a twentieth of its size.", .05f, .06f, 0, -280, -150, 0, 0x2c6f9a, false, 0x57853a, 0x70943d, 0x787066, 30, 0xc7b885, .8f, 0xf2f5fa, 85, 0, 18,
      { { "mesh:pine", 5, .7f, .18f, .36f, .8f, W_LEVEL }, { "mesh:tree_green", 6, .6f, .16f, .32f, .8f, W_LEVEL } } },
    { "johnjohn, the meat", "johnjohn", "Skin, fat, bone and gut around a sea of blood.", 1, 1, 0, 0, 0, 0, 0x7a0a12, false, 0xd9a088, 0xc0505a, 0x8c1c22, 24, 0xb87868, 1.5f, 0xe4dcc0, 26, 0, 23,
      { { "mesh:rib", 34, .6f, .7f, 1.8f, .5f, W_LEVEL }, { "mesh:stalk", 13, .5f, .6f, 1.8f, .6f, W_LEVEL }, { "mesh:eye", 40, .5f, .5f, 1.6f, .5f, W_ANY } } },
    { "mee-channel, the wood", "mee-channel", "A wood in zones, with a trail through the middle of it.", 1, 1, 0, 0, 0, DRY, 0x55613a, 0x6f6a3e, 0x6b6459, 34, NOSAND, NOSNOW, 0, 1,
      { { "mesh:birch", 9, .6f, .8f, 1.4f, .8f, W_LEVEL }, { "mesh:pine", 8, .7f, .8f, 1.6f, .7f, W_LEVEL }, { "mesh:redwood", 24, .6f, .7f, 1.2f, .8f, W_LEVEL }, { "mesh:fern", 5, .5f, .8f, 1.4f, .5f, W_LEVEL } } },
    { "mindfuck, the island", "mindfuck-sp", "Its drawn coastline, hills and beaches.", 1, 1, 0, 0, 0, 0, 0x263c3d, false, 0x5a6338, 0x747344, 0x574f4a, 32, 0x999075, 1.4f, NOSNOW, 0, 21,
      { { "mesh:cypress", 14, .6f, .8f, 1.5f, .6f, W_LEVEL }, { "mesh:tuft", 5, .6f, .8f, 1.6f, .3f, W_LEVEL }, { "mesh:boulder", 24, .4f, .5f, 1.6f, .2f, W_ANY } } },
    { "pevil, the pit", "pevil", "Hills round a pit, and mountains round the hills.", 1, 1, 0, 0, 0, DRY, 0x54732b, 0x738033, 0x736e66, 32, NOSAND, 0xe8edf2, 18, 0, 5,
      { { "mesh:dead_tree", 13, .5f, .8f, 1.5f, .5f, W_LEVEL }, { "mesh:stalk", 22, .5f, .5f, 1.6f, .7f, W_DIP }, { "mesh:boulder", 22, .5f, .5f, 1.8f, .2f, W_ANY } } },
    { "skiibal, the mountain", "skiibal", "A slope that never ends. Best laid out endless: it only goes down.", 1, 1, 0, 0, 0, DRY, 0xeef4fa, 0xd6e4f0, 0x6e7480, 46, NOSAND, NOSNOW, 0, 19,
      { { "mesh:pine_snow", 10, .7f, .8f, 1.7f, .7f, W_ANY }, { "mesh:boulder", 34, .4f, .6f, 1.8f, .2f, W_ANY } } },
    { "warr, plains", "warr-plains", "Battlefields, the same from both ends.", 1, 1, 0, 0, 0, DRY, 0x7b8a45, 0x9a9150, 0x7a7060, 30, NOSAND, NOSNOW, 0, 0,
      { { "mesh:tuft", 5, .6f, .8f, 1.6f, .3f, W_LEVEL }, { "mesh:tree_green", 34, .4f, .8f, 1.4f, .6f, W_LEVEL }, { "mesh:stone", 22, .4f, .8f, 2, 0, W_ANY } } },
    { "warr, hills", "warr-hills", "", 1, 1, 0, 0, 0, DRY, 0x6f8a40, 0x98964c, 0x7a7060, 26, NOSAND, NOSNOW, 0, 0,
      { { "mesh:tree_green", 22, .5f, .8f, 1.4f, .6f, W_LEVEL }, { "mesh:boulder", 30, .5f, .5f, 1.6f, .2f, W_ANY }, { "mesh:tuft", 6, .5f, .8f, 1.6f, .3f, W_LEVEL } } },
    { "warr, river", "warr-river", "", 1, 1, 0, 0, 0, .9f, 0x3e7f9c, false, 0x6f8f43, 0x94954c, 0x7a7060, 30, 0xb5a26c, .5f, NOSNOW, 0, 0,
      { { "mesh:reeds", 4, .7f, .8f, 1.3f, .6f, W_LOW }, { "mesh:tree_green", 24, .5f, .8f, 1.4f, .6f, W_LEVEL }, { "mesh:tuft", 6, .5f, .8f, 1.6f, .3f, W_LEVEL } } },
    { "warr, forest", "warr-forest", "", 1, 1, 0, 0, 0, DRY, 0x4d6a35, 0x65713a, 0x6e6658, 30, NOSAND, NOSNOW, 0, 2,
      { { "mesh:tree_green", 9, .8f, .8f, 1.5f, .5f, W_LEVEL }, { "mesh:pine", 11, .6f, .8f, 1.5f, .6f, W_LEVEL }, { "mesh:fern", 5, .5f, .8f, 1.4f, .4f, W_LEVEL } } },
    { "warr, highlands", "warr-highlands", "", 1, 1, 0, 0, 0, DRY, 0x7a8a52, 0xa09a62, 0x77716a, 24, NOSAND, 0xe9eef2, 17, 0, 6,
      { { "mesh:pine", 14, .5f, .7f, 1.4f, .6f, W_LEVEL }, { "mesh:boulder", 20, .5f, .5f, 2, .2f, W_ANY } } },
    { "warr, lakes", "warr-lakes", "", 1, 1, 0, 0, 0, 1.2f, 0x37799b, false, 0x688c43, 0x90984c, 0x7a7060, 30, 0xc4b27c, .5f, NOSNOW, 0, 0,
      { { "mesh:reeds", 4, .7f, .8f, 1.3f, .6f, W_LOW }, { "mesh:tree_green", 18, .5f, .8f, 1.4f, .6f, W_LEVEL }, { "mesh:tuft", 6, .5f, .8f, 1.6f, .3f, W_LEVEL } } },
    { "satisfy, the plot", "satisfy", "Meter by meter in blocks, hills round the edge.", 1, 1, 0, 0, 0, DRY, 0x6fa04a, 0x8fb257, 0x8a7f70, 60, NOSAND, NOSNOW, 0, 0,
      { { "mesh:tree_green", 11, .8f, .7f, 1.2f, .9f, W_LEVEL }, { "mesh:flower", 5, .5f, .8f, 1.4f, .6f, W_LEVEL } } },
    { "realn, the field", "realn", "Low bumps under thick grass.", 1, 1, 0, 0, 0, DRY, 0x5f7f3a, 0x86924a, 0x7a7060, 40, NOSAND, NOSNOW, 0, 0,
      { { "mesh:tuft", 3.5f, .8f, .8f, 2, .2f, W_LEVEL }, { "mesh:tree_green", 26, .5f, .8f, 1.5f, .5f, W_LEVEL }, { "mesh:bush", 14, .5f, .8f, 1.5f, .5f, W_LEVEL }, { "mesh:flower", 7, .5f, .8f, 1.4f, .7f, W_LEVEL } } },
    { "rts, the map", "rts", "Deep water, shallows, beach, grass and terraces of rock.", 1, 1, 0, 0, 0, 0, 0x2f86a8, false, 0x5f8f45, 0x86a04c, 0x7c7468, 26, 0xd8c48a, .9f, NOSNOW, 0, 0,
      { { "mesh:pine", 9, .7f, .7f, 1.3f, .85f, W_LEVEL }, { "mesh:crystal", 60, .7f, .8f, 1.6f, .6f, W_LEVEL }, { "mesh:stone", 20, .4f, 1, 2.4f, .2f, W_ANY } } },
    { "carland, the country", "carland", "A piece of a whole country, a quarter of its size, before the roads.", .25f, .5f, 0, 0, 0, 0, 0x35759a, false, 0x6a8a44, 0x9b9a55, 0x77706a, 30, 0xccb98a, 1, 0xeef2f5, 90, 0, 0,
      { { "mesh:pine", 9, .6f, .5f, 1, .8f, W_LEVEL }, { "mesh:tree_green", 12, .6f, .5f, 1, .7f, W_LEVEL }, { "mesh:tuft", 7, .4f, .8f, 1.4f, .3f, W_LEVEL } } },
    { "awalk, desert", "awalk-desert", "Eight roads to walk, with a long bend in each.", 1, 1, 0, 0, 0, DRY, 0xc09a68, 0xcfa878, 0xa56a45, 26, NOSAND, NOSNOW, 39.25f, 11,
      { { "mesh:joshua", 24, .5f, .8f, 1.4f, .3f, W_LEVEL }, { "mesh:cactus", 20, .5f, .7f, 1.3f, .4f, W_LEVEL }, { "mesh:slab_rock", 24, .4f, .5f, 1.6f, .2f, W_ANY } } },
    { "awalk, forest", "awalk-forest", "", 1, 1, 0, 0, 0, DRY, 0x5f6236, 0x74653f, 0x6a645a, 32, NOSAND, NOSNOW, 39.25f, 2,
      { { "mesh:pine", 8, .75f, .8f, 1.7f, .5f, W_LEVEL }, { "mesh:tree_green", 12, .5f, .8f, 1.4f, .6f, W_LEVEL }, { "mesh:fern", 5, .5f, .8f, 1.4f, .5f, W_LEVEL } } },
    { "awalk, mountain", "awalk-mountain", "", 1, 1, 0, 0, 0, DRY, 0x727848, 0x887d62, 0x76716c, 34, NOSAND, 0xeef2f6, 130, 39.25f, 19,
      { { "mesh:pine", 10, .7f, .7f, 1.5f, .7f, W_LEVEL }, { "mesh:boulder", 18, .5f, .5f, 2, .2f, W_ANY } } },
    { "awalk, coast", "awalk-coast", "", 1, 1, 0, 0, 0, 0, 0x2f7f9f, false, 0x968c58, 0x6e7a45, 0x80776a, 34, 0xc9b896, 2, NOSNOW, 12.25f, 18,
      { { "mesh:cypress", 16, .5f, .8f, 1.5f, .6f, W_LEVEL }, { "mesh:tuft", 5, .5f, .8f, 1.6f, .3f, W_LEVEL }, { "mesh:boulder", 20, .4f, .5f, 1.8f, .2f, W_ANY } } },
    { "awalk, canyon", "awalk-canyon", "", 1, 1, 0, 0, 0, DRY, 0xb87f5c, 0xc79a78, 0x9c553a, 24, NOSAND, NOSNOW, 39.25f, 17,
      { { "mesh:cactus", 20, .5f, .7f, 1.3f, .3f, W_LEVEL }, { "mesh:slab_rock", 20, .5f, .5f, 1.8f, .2f, W_ANY }, { "mesh:dead_tree", 34, .4f, .7f, 1.2f, .3f, W_LEVEL } } },
    { "awalk, city", "awalk-city", "", 1, 1, 0, 0, 0, DRY, 0x73716d, 0x84827c, 0x6a6660, 34, NOSAND, NOSNOW, 23.25f, 20,
      { { "object:tenement", 30, .8f, .8f, 1, .2f, W_LEVEL }, { "object:tower", 42, .7f, .8f, 1, .4f, W_LEVEL }, { "object:street lamp", 26, .5f, 1, 1, 0, W_LEVEL }, { "object:car", 22, .4f, 1, 1, 0, W_LEVEL } } },
    { "awalk, lava", "awalk-lava", "", 1, 1, 0, 0, 0, -1.5f, 0xff5a1a, true, 0x453f3d, 0x5e5955, 0x2c2827, 28, 0x241f1d, 2.5f, NOSNOW, 16.25f, 14,
      { { "mesh:burnt_tree", 15, .5f, .7f, 1.4f, .5f, W_LEVEL }, { "mesh:boulder", 18, .5f, .5f, 2, .2f, W_ANY } } },
    { "awalk, swamp", "awalk-swamp", "", 1, 1, 0, 0, 0, 0, 0x3a4a34, false, 0x5e6438, 0x716a42, 0x5d5848, 36, 0x4a4632, .7f, NOSNOW, 3.25f, 2,
      { { "mesh:swamp_tree", 14, .7f, .8f, 1.5f, .5f, W_LEVEL }, { "mesh:reeds", 4, .7f, .8f, 1.5f, .5f, W_LOW }, { "mesh:fern", 6, .5f, .8f, 1.4f, .5f, W_LEVEL } } },
    { "crabfox, jungle island", "crabfox-jungle", "The islands on its world map, five times as big.", 5, 5, 0, 0, 0, 0, 0x1f8fb0, false, 0x3f8f3c, 0x6bab45, 0x6d6254, 38, 0xf0dca0, 2.6f, NOSNOW, 0, 18,
      { { "mesh:palm", 8, .8f, .8f, 1.6f, .3f, W_LOW }, { "mesh:tree_green", 8, .8f, .8f, 1.5f, .4f, W_LEVEL }, { "mesh:fern", 6, .5f, 1, 2, .4f, W_LEVEL } } },
    { "crabfox, desert island", "crabfox-desert", "", 5, 5, 0, 0, 0, 0, 0x2aa198, false, 0xe2b46c, 0xd19a52, 0xa8673f, 34, 0xf4dca4, 2.6f, NOSNOW, 0, 11,
      { { "mesh:cactus", 13, .6f, .8f, 1.6f, .3f, W_LEVEL }, { "mesh:shape_pyramid", 90, .8f, 12, 22, 0, W_LEVEL }, { "mesh:palm", 12, .5f, .8f, 1.4f, .6f, W_LOW } } },
    { "crabfox, snow island", "crabfox-snow", "", 5, 5, 0, 0, 0, 0, 0x4a86b0, false, 0xe6eef4, 0xffffff, 0x76808c, 38, 0xc9d6df, 2.6f, NOSNOW, 0, 12,
      { { "mesh:pine_snow", 9, .8f, .8f, 1.7f, .5f, W_LEVEL }, { "mesh:ice", 26, .6f, .8f, 2, .3f, W_LOW } } },
    { "crabfox, city island", "crabfox-city", "", 5, 5, 0, 0, 0, 0, 0x2a4a72, false, 0x5d5f6a, 0x6e6f78, 0x55545c, 38, 0x8f8b84, 2.6f, NOSNOW, 0, 20,
      { { "object:skyscraper", 34, .8f, .8f, 1.1f, .3f, W_LEVEL }, { "object:tower", 28, .7f, .7f, 1, 0, W_LEVEL }, { "object:street lamp", 16, .5f, 1, 1, 0, W_LEVEL } } },
    { "crabfox, cloud island", "crabfox-cloud", "", 5, 5, 0, 0, 0, DRY, 0xf4f6fb, 0xdfe6f4, 0xc6d0e6, 40, NOSAND, NOSNOW, 0, 18,
      { { "mesh:cloud_puff", 20, .8f, .8f, 2.4f, .3f, W_ANY }, { "mesh:shape_arch", 90, .6f, 8, 14, 0, W_LEVEL } } },
    { "crabfox, space island", "crabfox-space", "", 5, 5, 0, 0, 0, DRY, 0x5b5372, 0x79708c, 0x3c3650, 36, NOSAND, NOSNOW, 0, 22,
      { { "mesh:crystal", 20, .7f, .8f, 2.4f, .4f, W_LEVEL }, { "mesh:boulder", 18, .5f, .6f, 2.2f, .2f, W_ANY } } },
    { "muskism, the hills", "muskism", "Its painted hills, one row behind the other.", 1, 1, 0, 0, 0, DRY, 0x7f8a3e, 0xc6aa5c, 0x8a7a58, 34, NOSAND, NOSNOW, 0, 15,
      { { "mesh:tuft", 6, .5f, .8f, 1.6f, .3f, W_LEVEL }, { "mesh:turbine", 100, .7f, .8f, 1.1f, .3f, W_HIGH }, { "mesh:bush", 14, .5f, .8f, 1.4f, .5f, W_LEVEL } } },
    // Bryce: real places in its first world, at their real size (the peaks at half of it, and lower). East and south are how far each lies from where the game starts you
    { "bryce, where you wake up", "bryce", "Its generator with the settings it ships with, at 24 places in its first world. East and south go anywhere else.", 1, 1, -88, 0, 0, 0, 0x3f7f96, false, 0x5f8a3c, 0x9a7a3c, 0x7d7870, 34, 0xb9a57c, 1, NOSNOW, 0, 15,
      { { "grown:maple in autumn", 17, .6f, .6f, 1.1f, .6f, W_LEVEL }, { "mesh:tree_gold", 12, .5f, .8f, 1.4f, .8f, W_LEVEL }, { "mesh:tuft", 5, .5f, .8f, 1.5f, .3f, W_LEVEL }, { "mesh:stone", 20, .4f, .8f, 2, .2f, W_ANY } } },
    { "bryce, meadow", "bryce", "", 1, 1, -65, 17152, -9216, 0, 0x3f86a8, false, 0x7eb04c, 0xb0ac58, 0x86817a, 40, 0xc9b98c, 1, NOSNOW, 0, 10,
      { { "grown:daisies", 6, .6f, .8f, 1.4f, .7f, W_LEVEL }, { "mesh:tuft", 5, .6f, .8f, 1.5f, .3f, W_LEVEL }, { "mesh:tree_green", 34, .5f, .8f, 1.4f, .7f, W_LEVEL }, { "mesh:flower", 7, .5f, .8f, 1.4f, .7f, W_LEVEL } } },
    { "bryce, giant tree grove", "bryce", "", 1, 1, -110, 5632, 6656, DRY, 0x47632e, 0x5f7a38, 0x5e5c54, 34, NOSAND, NOSNOW, 0, 37,
      { { "mesh:redwood", 17, .7f, 1.3f, 2.4f, .4f, W_LEVEL }, { "mesh:fern", 5, .6f, 1, 1.8f, .4f, W_LEVEL }, { "grown:mossy boulder", 26, .4f, .4f, 1.3f, .3f, W_ANY } } },
    { "bryce, taiga lakes", "bryce", "", 1, 1, -87, -1664, -6272, 0, 0x2f5f78, false, 0x56703e, 0x7a7a4a, 0x6e6e6a, 34, 0x8a8468, .8f, NOSNOW, 0, 6,
      { { "mesh:pine", 9, .75f, .7f, 1.6f, .6f, W_LEVEL }, { "mesh:reeds", 4, .6f, .8f, 1.3f, .6f, W_LOW }, { "mesh:boulder", 28, .4f, .5f, 1.6f, .3f, W_ANY } } },
    { "bryce, heath", "bryce", "", 1, 1, -150, 128, 1920, DRY, 0x7c6f6c, 0x8f8a56, 0x827c76, 42, NOSAND, NOSNOW, 0, 34,
      { { "grown:lavender", 6, .7f, .6f, 1.1f, .6f, W_LEVEL }, { "mesh:bush", 11, .5f, .6f, 1.2f, .5f, W_LEVEL }, { "grown:chipped granite", 32, .5f, .4f, 1.4f, .3f, W_ANY } } },
    { "bryce, lavender fields", "bryce", "", 1, 1, -230, 8064, -14080, DRY, 0x9a955a, 0x8272a0, 0x9a8f80, 48, NOSAND, NOSNOW, 0, 16,
      { { "grown:lavender", 5, .85f, .9f, 1.5f, .2f, W_LEVEL }, { "mesh:cypress", 30, .5f, .8f, 1.4f, .5f, W_LEVEL }, { "mesh:tuft", 7, .4f, .8f, 1.4f, .4f, W_LEVEL } } },
    { "bryce, bamboo and pools", "bryce", "", 1, 1, -74, -5888, -1280, 0, 0x3a8a88, false, 0x4f8a3e, 0x7a9a48, 0x6e6a5e, 34, 0x8f8a5e, .7f, NOSNOW, 0, 37,
      { { "mesh:palm", 12, .5f, .7f, 1.3f, .6f, W_LEVEL }, { "grown:big leaves", 6, .6f, .7f, 1.4f, .5f, W_LEVEL }, { "mesh:reeds", 4, .8f, 1.4f, 2.6f, .5f, W_LOW }, { "mesh:fern", 6, .5f, .8f, 1.4f, .5f, W_LEVEL } } },
    { "bryce, karst towers", "bryce", "", 1, 1, -78, -2560, -2432, 0, 0x3f8f88, false, 0x4f8240, 0x7f9048, 0x8f8a7c, 36, 0xa8a078, .8f, NOSNOW, 0, 37,
      { { "mesh:tree_green", 12, .6f, .7f, 1.3f, .6f, W_LEVEL }, { "grown:tree fern", 16, .5f, .8f, 1.6f, .6f, W_LEVEL }, { "mesh:tuft", 6, .5f, .8f, 1.5f, .3f, W_LEVEL } } },
    { "bryce, tepui", "bryce", "", 1, 1, -125, -2432, 8064, DRY, 0x5c7f3e, 0x8a8a4e, 0xb08a62, 30, NOSAND, NOSNOW, 0, 10,
      { { "mesh:tree_green", 11, .7f, .8f, 1.5f, .6f, W_LEVEL }, { "grown:big leaves", 6, .5f, .7f, 1.4f, .5f, W_LEVEL }, { "mesh:slab_rock", 24, .4f, .5f, 1.6f, .2f, W_ANY } } },
    { "bryce, cypress swamp", "bryce", "", 1, 1, 0, -1664, 15616, 0, 0x3c4a36, false, 0x54502f, 0x5f6a38, 0x5a5648, 36, 0x443e2c, 1, NOSNOW, 0, 33,
      { { "mesh:swamp_tree", 11, .8f, .8f, 1.6f, .3f, W_LEVEL }, { "mesh:reeds", 4, .7f, .8f, 1.5f, .5f, W_LOW }, { "mesh:fern", 6, .5f, .8f, 1.4f, .5f, W_LEVEL } } },
    { "bryce, warm coast", "bryce", "", 1, 1, 0, 4864, -12672, 0, 0x259fb4, false, 0x5f9a44, 0x8fae52, 0x8c8272, 36, 0xecd9a2, 3, NOSNOW, 0, 18,
      { { "grown:coconut palm", 13, .6f, .7f, 1.3f, .5f, W_LOW }, { "mesh:tree_green", 11, .6f, .8f, 1.4f, .6f, W_LEVEL }, { "mesh:tuft", 7, .5f, .8f, 1.4f, .3f, W_LEVEL } } },
    { "bryce, baobab savanna", "bryce", "", 1, 1, -45, 12288, -3968, 0, 0x6a8068, false, 0xb89c50, 0xa0803e, 0x96745a, 32, 0xc2a468, .8f, NOSNOW, 0, 42,
      { { "grown:baobab", 44, .6f, .7f, 1.2f, .3f, W_LEVEL }, { "grown:acacia", 38, .5f, .6f, 1.1f, .5f, W_LEVEL }, { "grown:tall grass", 6, .6f, .7f, 1.3f, .4f, W_LEVEL } } },
    { "bryce, dune sea", "bryce", "", 1, 1, -100, -4352, -896, DRY, 0xe0be7c, 0xd0a45e, 0xb08a62, 36, NOSAND, NOSNOW, 0, 11,
      { { "mesh:slab_rock", 44, .5f, .6f, 1.8f, .4f, W_ANY }, { "mesh:dead_tree", 70, .4f, .7f, 1.2f, .3f, W_LEVEL } } },
    { "bryce, white sands", "bryce", "", 1, 1, -54, 16768, -7936, 0, 0x58a8b0, false, 0xf0ece0, 0xdcd4c4, 0xb8a890, 34, 0xf4f0e6, .6f, NOSNOW, 0, 19,
      { { "grown:agave", 15, .4f, .6f, 1.1f, .5f, W_LEVEL }, { "mesh:joshua", 40, .5f, .7f, 1.2f, .3f, W_LEVEL } } },
    { "bryce, mesa country", "bryce", "", 1, 1, -90, 9472, 1408, DRY, 0xb86a42, 0xc98a58, 0x9c4e32, 26, NOSAND, NOSNOW, 0, 17,
      { { "mesh:cactus", 22, .5f, .7f, 1.4f, .3f, W_LEVEL }, { "grown:layered tower", 80, .5f, .5f, 1.2f, .3f, W_LEVEL }, { "mesh:slab_rock", 24, .5f, .5f, 1.8f, .2f, W_ANY }, { "mesh:bush", 13, .4f, .5f, 1, .4f, W_LEVEL } } },
    { "bryce, badlands", "bryce", "", 1, 1, -95, -3712, 2560, DRY, 0xc8a07a, 0xb08464, 0xa06a50, 26, NOSAND, NOSNOW, 0, 11,
      { { "mesh:tuft", 6, .5f, .8f, 1.5f, .5f, W_LEVEL }, { "mesh:slab_rock", 26, .5f, .5f, 1.6f, .2f, W_ANY }, { "mesh:dead_tree", 50, .4f, .7f, 1.2f, .4f, W_LEVEL } } },
    { "bryce, rainbow hills", "bryce", "", 1, 1, -36, -3072, 5760, 0, 0x4a9a98, false, 0xb0583c, 0xd8b060, 0x8a5a70, 22, 0xb8a070, .8f, NOSNOW, 0, 34,
      { { "mesh:tuft", 7, .4f, .7f, 1.3f, .5f, W_LOW }, { "mesh:boulder", 32, .4f, .4f, 1.4f, .3f, W_ANY } } },
    { "bryce, weird rock spikes", "bryce", "", 1, 1, -40, 1920, -4480, DRY, 0xa88a68, 0x7a7068, 0x5a5452, 28, NOSAND, NOSNOW, 0, 25,
      { { "mesh:rock_a", 34, .5f, .7f, 2, .4f, W_ANY }, { "grown:balancing rock", 60, .5f, .7f, 1.6f, .3f, W_LEVEL }, { "mesh:dead_tree", 36, .4f, .7f, 1.3f, .4f, W_LEVEL } } },
    { "bryce, ice spikes", "bryce", "", 1, 1, -115, -2688, -5760, DRY, 0xe4eef6, 0xffffff, 0x8fb0cc, 36, NOSAND, NOSNOW, 0, 19,
      { { "mesh:ice", 28, .6f, 1, 3.6f, .4f, W_LEVEL }, { "grown:salt spikes", 24, .7f, 3, 9, .3f, W_LEVEL }, { "mesh:pine_snow", 30, .4f, .7f, 1.4f, .7f, W_LEVEL } } },
    { "bryce, snowy peaks", "bryce", "", .5f, .27f, -190, 6592, -7808, DRY, 0x9aa0a0, 0x7f8480, 0x6c7078, 44, NOSAND, 0xf0f4fa, 20, 0, 19,
      { { "mesh:pine_snow", 11, .6f, .7f, 1.5f, .7f, W_LOW }, { "mesh:boulder", 28, .5f, .5f, 2, .2f, W_ANY } } },
    { "bryce, lava field", "bryce", "", 1, 1, -110, 5632, -15488, -5, 0xff5a1a, true, 0x3a3534, 0x4c4542, 0x282424, 28, 0x241f1d, 1, NOSNOW, 0, 41,
      { { "mesh:boulder", 18, .5f, .5f, 2, .3f, W_ANY }, { "mesh:burnt_tree", 28, .5f, .7f, 1.3f, .6f, W_LEVEL } } },
    { "bryce, volcanic island", "bryce", "", 1, 1, 0, 6528, 1280, 0, 0x1f86a4, false, 0x4a8a3c, 0x7a9a44, 0x4c4644, 32, 0x3c3836, 2.4f, NOSNOW, 0, 18,
      { { "grown:coconut palm", 14, .6f, .7f, 1.3f, .4f, W_LEVEL }, { "mesh:fern", 6, .5f, 1, 1.8f, .4f, W_LEVEL }, { "mesh:boulder", 20, .5f, .5f, 1.8f, .2f, W_ANY } } },
    { "bryce, glowing mushroom marsh", "bryce", "", 1, 1, -21, -4480, -10880, 0, 0x2a9a90, true, 0x5c4a68, 0x7a5a80, 0x4c4454, 34, 0x4a4050, .8f, NOSNOW, 0, 30,
      { { "grown:giant toadstool", 24, .6f, .7f, 2.4f, .5f, W_LEVEL }, { "grown:glowing caps", 11, .6f, .6f, 1.8f, .7f, W_LEVEL }, { "mesh:reeds", 5, .6f, .8f, 1.4f, .5f, W_LOW } } },
    { "bryce, crystal flats", "bryce", "", 1, 1, -95, 13824, -16768, DRY, 0xe2d8d4, 0xc8bcd0, 0xa898b4, 38, NOSAND, NOSNOW, 0, 24,
      { { "grown:crystal cluster", 13, .7f, .8f, 3.6f, .4f, W_LEVEL }, { "mesh:crystal", 34, .7f, 2, 5.5f, .3f, W_LEVEL }, { "grown:salt spikes", 26, .5f, .8f, 2, .6f, W_LEVEL } } },
};
static const int NSPEC = sizeof SPECS / sizeof SPECS[0];
struct Flora { // what else grows there: flowers, bushes, cacti and what lies on the ground
    const char* land;
    Grows grow[4];
};
static const Flora FLORA[] = {
    { "carpet, land and sea", { { "grown:poppies", 9, .5f, .8f, 1.3f, .85f, W_LEVEL }, { "grown:bougainvillea", 26, .4f, .8f, 1.3f, .6f, W_LEVEL } } },
    { "coastr, meadow", { { "grown:lupins", 9, .5f, .8f, 1.3f, .85f, W_LEVEL }, { "grown:ox-eye daisies", 7, .5f, .8f, 1.3f, .8f, W_LEVEL } } },
    { "coastr, desert", { { "grown:saguaro", 34, .4f, .7f, 1.3f, .4f, W_LEVEL }, { "grown:prickly pear", 19, .4f, .8f, 1.6f, .5f, W_LEVEL }, { "grown:tumbleweed", 24, .3f, .8f, 1.5f, 0, W_LEVEL } } },
    { "coastr, autumn", { { "grown:fallen leaves", 6, .6f, 1, 2, .6f, W_LEVEL }, { "grown:berry bush", 17, .4f, .8f, 1.3f, .5f, W_LEVEL }, { "grown:pumpkins", 32, .4f, .8f, 1.2f, .7f, W_LEVEL } } },
    { "dingle, the hollow", { { "grown:foxgloves", 9, .5f, .8f, 1.3f, .8f, W_LEVEL }, { "grown:fallen log", 34, .5f, .7f, 1.2f, .2f, W_LEVEL }, { "grown:moss cushions", 9, .5f, .8f, 1.8f, .5f, W_DIP } } },
    { "divers, farmland", { { "grown:sunflowers", 4, .8f, .5f, .8f, .98f, W_LEVEL } } },
    { "divers, isles", { { "grown:hibiscus", 13, .5f, .5f, 1, .5f, W_LEVEL } } },
    { "mee-channel, the wood", { { "grown:mossy stump", 26, .5f, .7f, 1.3f, .3f, W_LEVEL }, { "grown:fallen log", 34, .4f, .7f, 1.3f, .2f, W_LEVEL }, { "grown:brambles", 14, .4f, .8f, 1.4f, .7f, W_LEVEL } } },
    { "mindfuck, the island", { { "grown:heather", 8, .5f, .8f, 1.4f, .7f, W_LEVEL }, { "grown:thistles", 11, .4f, .8f, 1.3f, .6f, W_LEVEL } } },
    { "pevil, the pit", { { "grown:brambles", 14, .4f, .8f, 1.5f, .6f, W_LEVEL } } },
    { "warr, plains", { { "grown:field of poppies", 5, .7f, .8f, 1.3f, .85f, W_LEVEL }, { "grown:field of cornflowers", 8, .5f, .8f, 1.3f, .85f, W_LEVEL } } },
    { "warr, hills", { { "grown:dandelions", 7, .5f, .8f, 1.4f, .7f, W_LEVEL }, { "grown:broom in bloom", 21, .4f, .8f, 1.3f, .7f, W_LEVEL } } },
    { "warr, river", { { "grown:irises", 5, .5f, .8f, 1.3f, .7f, W_LOW }, { "grown:water lilies", 9, .6f, .8f, 1.4f, .7f, W_AFLOAT } } },
    { "warr, forest", { { "grown:fallen log", 30, .5f, .7f, 1.3f, .2f, W_LEVEL }, { "grown:clover", 5, .5f, .8f, 1.5f, .8f, W_LEVEL }, { "grown:twigs", 9, .4f, .8f, 1.3f, .4f, W_LEVEL } } },
    { "warr, highlands", { { "grown:heather", 7, .6f, .8f, 1.4f, .7f, W_LEVEL }, { "grown:thistles", 10, .4f, .8f, 1.3f, .7f, W_LEVEL } } },
    { "warr, lakes", { { "grown:cattails", 5, .6f, .8f, 1.2f, .7f, W_LOW }, { "grown:white water lilies", 9, .6f, .8f, 1.4f, .7f, W_AFLOAT }, { "grown:ox-eye daisies", 8, .4f, .8f, 1.3f, .8f, W_LEVEL } } },
    { "realn, the field", { { "grown:buttercups", 6, .5f, .8f, 1.4f, .8f, W_LEVEL }, { "grown:poppies", 9, .4f, .8f, 1.2f, .8f, W_LEVEL } } },
    { "carland, the country", { { "grown:sunflowers", 4.5f, .7f, .7f, 1, .98f, W_LEVEL } } },
    { "awalk, desert", { { "grown:ocotillo", 26, .4f, .8f, 1.3f, .4f, W_LEVEL }, { "grown:golden barrels", 17, .4f, .8f, 1.6f, .5f, W_LEVEL }, { "grown:tumbleweed", 26, .3f, .8f, 1.4f, 0, W_LEVEL } } },
    { "awalk, forest", { { "grown:foxgloves", 11, .4f, .8f, 1.3f, .8f, W_LEVEL }, { "grown:mossy stump", 30, .5f, .7f, 1.3f, .2f, W_LEVEL }, { "grown:pine cones", 7, .4f, .8f, 1.4f, .4f, W_LEVEL } } },
    { "awalk, mountain", { { "grown:heather", 8, .5f, .8f, 1.3f, .7f, W_LEVEL }, { "grown:lupins", 11, .4f, .8f, 1.3f, .85f, W_LEVEL } } },
    { "awalk, coast", { { "grown:pampas grass", 14, .5f, .7f, 1.2f, .6f, W_LEVEL }, { "grown:driftwood", 13, .4f, .7f, 1.8f, .3f, W_LOW } } },
    { "awalk, canyon", { { "grown:organ pipe cactus", 34, .4f, .7f, 1.2f, .3f, W_LEVEL }, { "grown:ocotillo", 24, .4f, .8f, 1.3f, .5f, W_LEVEL } } },
    { "awalk, swamp", { { "grown:cattails", 5, .6f, .8f, 1.3f, .7f, W_LOW }, { "grown:water lilies", 8, .6f, .8f, 1.5f, .6f, W_AFLOAT }, { "grown:pitcher plants", 9, .4f, .8f, 1.8f, .7f, W_LOW } } },
    { "crabfox, jungle island", { { "grown:banana plant", 13, .5f, .8f, 1.4f, .5f, W_LEVEL }, { "grown:monstera", 7, .5f, .8f, 1.6f, .5f, W_LEVEL }, { "grown:bird of paradise", 11, .5f, .9f, 1.5f, .7f, W_LEVEL } } },
    { "crabfox, desert island", { { "grown:prickly pear", 17, .5f, .8f, 1.7f, .5f, W_LEVEL }, { "grown:aloe in bloom", 13, .4f, .8f, 1.5f, .5f, W_LEVEL } } },
    { "crabfox, space island", { { "grown:moonflowers", 10, .5f, .9f, 2, .7f, W_LEVEL } } },
    { "muskism, the hills", { { "grown:field of sunflowers", 4, .8f, .7f, 1.1f, .9f, W_LEVEL } } },
    { "bryce, where you wake up", { { "grown:fallen leaves", 6, .6f, 1, 2, .6f, W_LEVEL }, { "grown:berry bush", 19, .4f, .8f, 1.3f, .6f, W_LEVEL } } },
    { "bryce, meadow", { { "grown:poppies", 8, .5f, .8f, 1.3f, .85f, W_LEVEL }, { "grown:cornflowers", 9, .5f, .8f, 1.3f, .85f, W_LEVEL }, { "grown:dandelions", 7, .4f, .8f, 1.4f, .7f, W_LEVEL } } },
    { "bryce, giant tree grove", { { "grown:fallen log", 26, .5f, 1.2f, 2.6f, .2f, W_LEVEL }, { "grown:clover", 5, .5f, .9f, 1.7f, .6f, W_LEVEL } } },
    { "bryce, taiga lakes", { { "grown:white water lilies", 10, .5f, .7f, 1.2f, .7f, W_AFLOAT }, { "grown:blueberries", 9, .5f, .8f, 1.3f, .7f, W_LEVEL }, { "grown:moss cushions", 8, .4f, .8f, 1.8f, .5f, W_LEVEL } } },
    { "bryce, heath", { { "grown:heather", 5, .7f, .8f, 1.5f, .5f, W_LEVEL }, { "grown:broom in bloom", 19, .4f, .8f, 1.2f, .7f, W_LEVEL } } },
    { "bryce, bamboo and pools", { { "grown:bamboo", 6, .7f, .7f, 1.4f, .7f, W_LEVEL }, { "grown:lotus", 8, .6f, .9f, 1.5f, .6f, W_AFLOAT }, { "grown:water lilies", 9, .6f, .8f, 1.4f, .6f, W_AFLOAT } } },
    { "bryce, karst towers", { { "grown:banana plant", 17, .4f, .8f, 1.3f, .7f, W_LEVEL }, { "grown:lotus", 9, .6f, .9f, 1.5f, .7f, W_AFLOAT } } },
    { "bryce, tepui", { { "grown:pitcher plants", 8, .5f, .8f, 2, .7f, W_LEVEL }, { "grown:orchid", 9, .5f, .9f, 1.6f, .7f, W_LEVEL } } },
    { "bryce, cypress swamp", { { "grown:water lilies", 7, .7f, .8f, 1.5f, .6f, W_AFLOAT }, { "grown:cattails", 6, .5f, .8f, 1.3f, .7f, W_LOW }, { "grown:flytraps", 7, .4f, 1, 2, .8f, W_LOW } } },
    { "bryce, warm coast", { { "grown:hibiscus", 13, .5f, .7f, 1.2f, .5f, W_LEVEL }, { "grown:bougainvillea", 17, .5f, .7f, 1.2f, .6f, W_LEVEL }, { "grown:driftwood", 15, .4f, .7f, 1.7f, .2f, W_LOW } } },
    { "bryce, baobab savanna", { { "grown:aloe in bloom", 15, .4f, .8f, 1.5f, .6f, W_LEVEL } } },
    { "bryce, white sands", { { "grown:prickly pear", 21, .4f, .7f, 1.3f, .5f, W_LEVEL } } },
    { "bryce, mesa country", { { "grown:saguaro", 30, .5f, .7f, 1.3f, .4f, W_LEVEL }, { "grown:ocotillo", 24, .4f, .8f, 1.3f, .5f, W_LEVEL }, { "grown:prickly pear", 19, .4f, .7f, 1.5f, .5f, W_LEVEL } } },
    { "bryce, badlands", { { "grown:tumbleweed", 26, .4f, .8f, 1.5f, 0, W_LEVEL } } },
    { "bryce, volcanic island", { { "grown:bird of paradise", 12, .5f, .9f, 1.5f, .7f, W_LEVEL }, { "grown:monstera", 8, .4f, .8f, 1.6f, .6f, W_LEVEL } } },
    { "bryce, glowing mushroom marsh", { { "grown:moonflowers", 12, .5f, .8f, 1.8f, .8f, W_LEVEL } } },
};
static GraphP fromSpec(const Spec& s) {
    Mk m;
    bool wet = s.water > NO_WATER;
    int ground = m.node(N_GROUND, "", { { 0, (float)grounds::find(s.ground) }, { 1, s.size }, { 2, s.height }, { 3, s.raise }, { 4, s.east }, { 5, s.south } });
    m.g.n[ground].label = std::string("ground of ") + grounds::ALL[grounds::find(s.ground)].project;
    int land = ground;
    if (!strcmp(s.ground, "bryce")) land = m.node(N_SMOOTH, "sharp edges, softened", { { 0, 2 } }, ground); // its cliffs are steeper than two points 2 m apart can show
    int rain = m.node(N_EROSION, "rain, switched off", { { 0, 24 } }, land);
    m.g.n[rain].off = true;
    m.world(rain, s.a, s.water, s.waterCol, s.glows);
    int soft = m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 90 }, { 2, 4 }, { 7, 5 } });
    m.paint("ground cover", -1, s.a, s.b, 2, 0, soft);
    int steep = m.node(N_SLOPE, "cliffs", { { 1, s.steep }, { 2, s.steep + 14 } }, rain);
    vec3 rk = rgb(s.rock) * .8f;
    int cliff = m.paint("bare rock", steep, s.rock, packCol(V(rk.z, rk.y, rk.x)) & 0xffffff, 6, .35f);
    (void)cliff;
    if (s.snow) m.paint("snow", m.node(N_BAND, "above the snow line", { { 0, s.snowFrom }, { 1, 1000 }, { 2, tmax(1.5f, s.snowFrom * .25f) } }, rain), s.snow, s.snow, 7, .4f);
    if (s.sandTop > 0) m.paint("shore", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, s.water + s.sandTop }, { 2, tmax(.4f, s.sandTop * .5f) } }, rain), s.sand, s.sand, 8, .25f);
    int road = -1;
    if (s.road != 0) {
        road = m.node(N_BAND, "the road", { { 0, s.road - .06f }, { 1, s.road + .06f }, { 2, .1f } }, ground);
        m.paint("asphalt", road, 0x3a3a3e, 0x46464a, 9, 0);
    }
    int level = -1, low = -1, high = -1, dip = -1;
    auto keepOff = [&](int k) { return road < 0 ? k : m.node(N_MATH, "not on the road", { { 0, 1 } }, k, road); };
    std::vector<Grows> all(s.grow, s.grow + 4);
    for (const Flora& f : FLORA)
        if (!strcmp(f.land, s.name)) all.insert(all.end(), f.grow, f.grow + 4);
    for (const Grows& w : all) {
        if (!w.what) continue;
        if (w.where == W_AFLOAT) {
            m.scatter(strchr(w.what, ':') + 1, w.what, m.node(N_BAND, "where it is not too deep", { { 0, s.water - 5 }, { 1, s.water }, { 2, 1.5f } }, rain), { { 0, w.often }, { 1, w.every }, { 2, w.groups }, { 3, 60 }, { 4, 0 }, { 5, 0 }, { 6, w.least }, { 7, w.most }, { 8, 0 }, { 13, .25f }, { 14, (float)(m.g.n.size() % 90) }, { 16, ON_WATER } });
            continue;
        }
        int at = -1;
        if (w.where == W_LEVEL) {
            if (level < 0) level = keepOff(m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, tmin(s.steep - 6, 26.0f) }, { 2, s.steep + 4 } }, rain));
            at = level;
        } else if (w.where == W_LOW) {
            float top = wet ? s.water + tmax(s.sandTop * 2.4f, 2.0f) : s.snow ? s.snowFrom * .55f : 6;
            if (low < 0) low = m.node(N_BAND, "low down", { { 0, wet ? s.water - .4f : -300 }, { 1, top }, { 2, tmax(1.0f, top * .2f) } }, rain);
            at = low;
        } else if (w.where == W_HIGH) {
            if (high < 0) high = m.node(N_HOLLOWS, "on the tops", { { 0, 1 }, { 1, 50 }, { 2, 2 } }, rain);
            at = high;
        } else if (w.where == W_DIP) {
            if (dip < 0) dip = m.node(N_HOLLOWS, "in the dips", { { 0, 0 }, { 1, 40 }, { 2, 2 } }, rain);
            at = dip;
        } else if (road >= 0) {
            if (level < 0) level = keepOff(m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, tmin(s.steep - 6, 26.0f) }, { 2, s.steep + 4 } }, rain));
            at = level;
        }
        bool house = !strncmp(w.what, "object:", 7), little = w.every <= 7;
        const char* nm = strchr(w.what, ':') + 1;
        std::string label = nm;
        for (const plants::Info& i : plants::INFO)
            if (label == i.mesh) label = i.name;
        float clear = house ? tmin(w.every * .3f, 14.0f) : little ? 0 : tmin(2.5f, w.every * .15f);
        int n = m.scatter(label.c_str(), w.what, at, { { 0, w.often }, { 1, w.every }, { 2, w.groups }, { 3, w.where == W_ANY ? 60.0f : house ? 14.0f : 34.0f }, { 4, strcmp(nm, "reeds") ? 1.0f : 0.0f }, { 5, clear }, { 6, w.least }, { 7, w.most }, { 8, house ? .25f : .1f }, { 9, w.where == W_ANY ? .6f : 0 }, { 13, house ? 0 : .35f }, { 14, (float)m.g.n.size() } });
        if (house) m.g.n[n].label = nm;
    }
    // big things first: small ones keep out of their way
    return m.done();
}

// ---- caves and water, piece by piece
static int caveWall(Mk& m, float chance, float size, float seed) { // 1 in the rock, 0 in the open
    return m.node(N_MATH, "nooks and corners", {}, m.node(N_SMOOTH, "worn by water", { { 0, 7 } }, m.node(N_SPREAD, "rock closes in", { { 0, chance }, { 1, 6 }, { 3, seed } }, m.node(N_NOISE, "where it is likely", { { 1, size }, { 2, 3 }, { 5, .2f }, { 6, .84f }, { 7, seed } }))),
                  m.node(N_NOISE, "uneven rock", { { 0, 2 }, { 1, 16 }, { 2, 3 }, { 5, -.11f }, { 6, .13f }, { 7, seed + 40 } }));
}
static int caveFloor(Mk& m, int wall, float lo, float hi, float up) {
    return m.node(N_MATH, "floor and walls", {}, m.node(N_LEVELS, "walls", { { 0, .2f }, { 1, .75f }, { 3, up } }, wall), m.node(N_NOISE, "floor", { { 1, 64 }, { 2, 5 }, { 3, .54f }, { 5, lo }, { 6, hi }, { 7, 3 } }));
}
struct RockLook { // the last knobs of a Cave roof: what the rock is like from close by
    int kind;
    float rough, veins;
    u32 vein;
    float moss, glow;
};
static void rockLook(Mk& m, int roof, RockLook k) {
    float* v = m.g.n[roof].v;
    v[13] = (float)k.kind, v[14] = k.rough, v[15] = k.veins, v[19] = k.moss, v[20] = k.glow;
    m.color(roof, 16, k.vein);
}
static int bits(Mk& m, const char* label, const char* what, int mask, int held, float often, float every, float groups, float least, float most, float sinks, float leans, float seed, vec3 tint = { 1, 1, 1 }) { // small stuff that keeps out of nobody's way
    return m.scatter(label, (std::string("grown:") + what).c_str(), mask, { { 0, often }, { 1, every }, { 2, groups }, { 3, held == ON_WALL ? 90.0f : held == ON_GROUND ? 34.0f : 48.0f }, { 4, held == ON_GROUND ? 1.0f : 0.0f }, { 5, 0 }, { 6, least }, { 7, most }, { 8, sinks }, { 9, leans }, { 10, tint.x }, { 11, tint.y }, { 12, tint.z }, { 13, .25f }, { 14, seed }, { 16, (float)held } });
}
static void rockWork(Mk& m, int open_, int edge, u32 rock, float seed, float big) { // the rock itself: what sticks out of walls and roof, and what fell from them
    const vec3 c = rgb(rock), was = rgb(0x887862), t = V(clampf(c.x / was.x, .1f, 1), clampf(c.y / was.y, .1f, 1), clampf(c.z / was.z, .1f, 1));
    bits(m, "stacked ledges", "stacked ledges", -1, ON_WALL, .55f, 5, .3f, .45f * big, 1.15f * big, .10f, 0, seed, t);
    bits(m, "ledges", "rock ledge", -1, ON_WALL, .55f, 3.5f, .2f, .3f * big, .95f * big, .08f, 0, seed + 1, t);
    bits(m, "buttresses", "row of buttresses", edge, ON_WALL, .6f, 8, .2f, .5f * big, 1.2f * big, .15f, 0, seed + 2, t);
    bits(m, "one buttress", "rock buttress", edge, ON_WALL, .6f, 6, .2f, .5f * big, 1.3f * big, .15f, 0, seed + 3, t);
    bits(m, "hanging rock", "hanging rock", -1, ON_ROOF, .6f, 4.5f, .3f, .4f * big, 1.3f * big, .15f, 0, seed + 4, t);
    bits(m, "rubble at the walls", "rubble heap", edge, ON_GROUND, .7f, 4.5f, .2f, .4f * big, 1.2f * big, .08f, .8f, seed + 5, t);
    bits(m, "slabs from the roof", "fallen slabs", open_, ON_GROUND, .5f, 13, .4f, .5f * big, 1.3f * big, .1f, .8f, seed + 6, t);
    m.g.n[bits(m, "loose stones", "loose stones", -1, ON_GROUND, .6f, 4, .4f, .35f, 1.2f, .04f, .9f, seed + 7, t)].v[3] = 30;
    m.g.n[bits(m, "gravel", "gravel", -1, ON_GROUND, .6f, 3, .4f, .5f, 1, .015f, 1, seed + 8, t)].v[3] = 22; // it does not stay on anything steeper
}
struct RoofLook {
    float dark, lamp, dust, damp, thick;
};
static int caveRoof(Mk& m, int wall, float lo, float hi, float down, int holes, u32 a, u32 b, RoofLook k) {
    const int h = m.node(N_MATH, "comes down at the walls", { { 0, 1 } }, m.node(N_NOISE, "vault", { { 1, 85 }, { 2, 5 }, { 3, .5f }, { 5, lo }, { 6, hi }, { 7, 11 } }), m.node(N_LEVELS, "how far down", { { 0, .15f }, { 1, .7f }, { 3, down } }, wall));
    const int n = m.node(N_ROOF, "the roof", { { 8, k.thick }, { 9, k.dark }, { 10, k.lamp }, { 11, k.dust }, { 12, k.damp } }, h, holes);
    m.color(n, 2, a);
    m.color(n, 5, b);
    return n;
}
static int lives(Mk& m, const char* label, int who, int where, float many, float size, float high, float speed, u32 col, float seed = 1) {
    const int n = m.node(N_LIFE, label, { { 0, (float)who }, { 1, many }, { 2, size }, { 3, high }, { 4, speed }, { 8, seed } }, where);
    m.color(n, 5, col);
    return n;
}
static int sea(Mk& m, int h, u32 bare, float level, u32 col, float clear, float dark) { // water to dive into
    const int w = m.world(h, bare, level, col);
    m.g.n[w].v[11] = clear;
    m.g.n[w].v[12] = dark;
    return w;
}

// ---- plants, in a line each
static int plantsAt(Mk& m, const char* what, int mask, float often, float every, float groups, float least, float most, float seed, float clear = 0) {
    return m.scatter(what, (std::string("grown:") + what).c_str(), mask, { { 0, often }, { 1, every }, { 2, groups }, { 3, 40 }, { 5, clear }, { 6, least }, { 7, most }, { 14, seed } });
}
static int afloat(Mk& m, const char* what, int h, float level, float deepest, float often, float every, float groups, float least, float most, float seed) { // on the water, near its edge
    const int n = plantsAt(m, what, m.node(N_BAND, "where it is not too deep", { { 0, level - deepest }, { 1, level }, { 2, deepest * .3f } }, h), often, every, groups, least, most, seed);
    m.g.n[n].v[3] = 60, m.g.n[n].v[4] = 0, m.g.n[n].v[8] = 0, m.g.n[n].v[16] = ON_WATER;
    return n;
}

// ---- to start from
struct Start {
    const char* name;
    int sky;
    void (*make)(Mk& m);
    const char* text; // or as text: worldwonder.h
};
static const Start IN_BLOOM[] = {
    { "a sea of flowers", 31,
      [](Mk& m) {
          int river = m.node(N_PATH, "a stream", { { 0, 0 }, { 2, 5 }, { 3, 26 }, { 4, 50 }, { 5, 256 }, { 6, 5 } });
          int h = m.node(N_BLEND, "the stream cuts in", { { 1, -2.2f } }, m.node(N_NOISE, "long hills", { { 1, 256 }, { 2, 4 }, { 3, .38f }, { 5, 2 }, { 6, 34 }, { 7, 14 } }), -1, river);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 20 }, { 2, 34 } }, h), dry = m.node(N_BAND, "not in the wet", { { 0, .4f }, { 1, 1000 }, { 2, .4f } }, h), open_ = m.node(N_MATH, "meadow", { { 0, 2 } }, l, dry);
          int red = m.node(N_MATH, "red ones here", { { 0, 2 } }, open_, m.node(N_NOISE, "drift of poppies", { { 1, 100 }, { 2, 2 }, { 5, -1.4f }, { 6, 2.2f }, { 7, 3 } })), blue = m.node(N_MATH, "blue ones here", { { 0, 2 } }, open_, m.node(N_NOISE, "drift of lupins", { { 1, 100 }, { 2, 2 }, { 5, -1.4f }, { 6, 2.2f }, { 7, 8 } })), gold = m.node(N_MATH, "yellow ones here", { { 0, 2 } }, open_, m.node(N_NOISE, "drift of sunflowers", { { 1, 128 }, { 2, 2 }, { 5, -1.9f }, { 6, 2.0f }, { 7, 12 } }));
          m.world(h, 0x6c8c40, 0, 0x3f88a4);
          m.paint("meadow", -1, 0x5f8a3a, 0x92a048, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("wet ground", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .5f }, { 2, .4f } }, h), 0x6a5c40, 0x7c6c4c, 5);
          m.paint("red from afar", red, 0x8c783c, 0x6e8a3e, 2, .2f);
          m.paint("blue from afar", blue, 0x687860, 0x608a48, 2, .2f);
          m.paint("yellow from afar", gold, 0x969a38, 0x809238, 2, .2f);
          plantsAt(m, "oak", l, .4f, 42, .5f, .7f, 1.2f, 2, 5);
          plantsAt(m, "birch clump", l, .3f, 38, .7f, .6f, 1.1f, 3, 4);
          plantsAt(m, "field of poppies", red, 1, 3.2f, 0, .9f, 1.3f, 4);
          plantsAt(m, "field of lupins", blue, 1, 3.2f, 0, .9f, 1.3f, 5);
          plantsAt(m, "field of sunflowers", gold, 1, 3.3f, 0, .8f, 1.05f, 6);
          plantsAt(m, "field of daisies", open_, .7f, 5, .4f, .9f, 1.3f, 7);
          plantsAt(m, "field of cornflowers", open_, .6f, 6, .8f, .9f, 1.3f, 8);
          plantsAt(m, "tall grass", open_, .5f, 6, .3f, .6f, 1.1f, 9);
          plantsAt(m, "coneflowers", open_, .4f, 7, .9f, .8f, 1.3f, 10);
          plantsAt(m, "broom in bloom", open_, .3f, 26, .8f, .7f, 1.3f, 11);
          plantsAt(m, "irises", m.node(N_BAND, "banks", { { 0, .15f }, { 1, 1.2f }, { 2, .4f } }, h), .8f, 3, .3f, .8f, 1.2f, 12);
          plantsAt(m, "cattails", m.node(N_BAND, "at the water's edge", { { 0, .1f }, { 1, .5f }, { 2, .3f } }, h), .6f, 4.5f, .6f, .8f, 1.1f, 13);
          afloat(m, "water lilies", h, 0, 4, .7f, 7, .5f, .7f, 1.2f, 14);
      } },
    { "the lily garden", 10,
      [](Mk& m) {
          int pond = m.node(N_WARP, "a crooked edge", { { 0, 12 }, { 1, 60 } }, m.node(N_STAMPS, "ponds", { { 0, 3 }, { 1, 170 }, { 2, .9f }, { 3, 30 }, { 4, 48 }, { 5, .45f }, { 6, 1 }, { 7, .2f }, { 8, 5 } }));
          int h = m.node(N_MATH, "dug out", { { 0, 1 } }, m.node(N_NOISE, "lawn", { { 1, 200 }, { 2, 3 }, { 3, .36f }, { 5, .8f }, { 6, 7 }, { 7, 4 } }), m.node(N_LEVELS, "how deep", { { 0, .15f }, { 1, .8f }, { 3, 7 } }, pond));
          int dry = m.node(N_BAND, "dry land", { { 0, .5f }, { 1, 1000 }, { 2, .3f } }, h);
          int w = m.world(h, 0x5f8f3c, 0, 0x2f7c80);
          m.paint("lawn", -1, 0x5c9038, 0x6c9c42, 2, 0, m.node(N_CHANGE, "back and forth", { { 0, 6 } }, m.node(N_WAVES, "the mower", { { 0, 17 }, { 1, 2 }, { 2, 0 }, { 3, 0 } })));
          m.paint("wet ground", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .4f }, { 2, .3f } }, h), 0x5c5138, 0x6c6044, 5);
          int paths = m.roads("garden paths", "grown:garden path", dry, { { 0, 8 }, { 1, .5f }, { 2, .5f }, { 3, .5f }, { 4, 3 }, { 5, .1f } });
          int beside = m.node(N_MATH, "beside the paths", { { 0, 2 } }, m.node(N_NEAR, "near the paths", { { 1, 2 }, { 2, 5 } }, paths), dry), lawn = m.node(N_MATH, "away from the paths", { { 0, 1 } }, dry, beside), bank = m.node(N_MATH, "bank", { { 0, 2 } }, m.node(N_NEAR, "by the water", { { 1, 1 }, { 2, 4 } }, w), m.node(N_BAND, "not where it is wet", { { 0, .15f }, { 1, 1000 }, { 2, .2f } }, h));
          plantsAt(m, "cherry in bloom", lawn, .5f, 40, .2f, .6f, 1, 2, 5);
          plantsAt(m, "wisteria", lawn, .5f, 47, 0, .9f, 1.2f, 3, 4);
          plantsAt(m, "rose arch", beside, .5f, 37, 0, .9f, 1.1f, 4, 2);
          plantsAt(m, "clipped ball", beside, .5f, 21, 0, .8f, 1.1f, 5, 1.5f);
          plantsAt(m, "clipped spiral", beside, .5f, 30, 0, .8f, 1.1f, 6, 1.5f);
          plantsAt(m, "flower bed", beside, .8f, 7, 0, .9f, 1.4f, 7, 1.6f);
          plantsAt(m, "rose bush", beside, .7f, 6, .3f, .8f, 1.2f, 8, 1);
          plantsAt(m, "hydrangea", beside, .7f, 7, .4f, .8f, 1.2f, 9, 1);
          plantsAt(m, "azalea", lawn, .6f, 10, .6f, .8f, 1.4f, 10, 1);
          plantsAt(m, "field of tulips", lawn, .9f, 3.2f, .93f, .9f, 1.2f, 22);
          plantsAt(m, "field of daisies", lawn, .5f, 7, .6f, .8f, 1.2f, 23);
          plantsAt(m, "wheelbarrow of flowers", beside, .4f, 57, 0, 1, 1.1f, 11, 1.5f);
          plantsAt(m, "bamboo", lawn, .4f, 15, .95f, .7f, 1.2f, 12, 1);
          plantsAt(m, "alliums", beside, .8f, 3, .5f, .8f, 1.2f, 13);
          plantsAt(m, "peonies", beside, .8f, 3, .5f, .8f, 1.2f, 14);
          plantsAt(m, "white lilies", beside, .8f, 3.2f, .5f, .8f, 1.2f, 15);
          m.g.n[plantsAt(m, "irises", bank, .9f, 1.9f, .3f, .8f, 1.2f, 16)].v[3] = 60;
          m.g.n[plantsAt(m, "cattails", bank, .6f, 3.4f, .6f, .8f, 1.1f, 17)].v[3] = 60;
          m.g.n[plantsAt(m, "forest fern", bank, .6f, 3, .5f, .6f, 1.1f, 24)].v[3] = 60;
          plantsAt(m, "clover", lawn, .4f, 7, .8f, .8f, 1.5f, 18);
          afloat(m, "water lilies", h, 0, 5, .8f, 5, .4f, .7f, 1.3f, 19);
          afloat(m, "white water lilies", h, 0, 6, .6f, 7, .5f, .7f, 1.2f, 20);
          afloat(m, "lotus", h, 0, 3, .7f, 6, .7f, .8f, 1.3f, 21);
      } },
    { "what blooms at night", 30,
      [](Mk& m) {
          int h = m.node(N_NOISE, "soft hills", { { 1, 170 }, { 2, 5 }, { 3, .42f }, { 5, -9 }, { 6, 22 }, { 7, 23 } }), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 18 }, { 2, 32 } }, h);
          int glade = m.node(N_NOISE, "glades", { { 1, 85 }, { 2, 2 }, { 5, -1.2f }, { 6, 2.2f }, { 7, 5 } }), in = m.node(N_MATH, "level, in a glade", { { 0, 2 } }, l, glade), out = m.node(N_MATH, "under the trees", { { 0, 1 } }, l, glade);
          m.world(h, 0x3a5a52, -1, 0x2090a8, true);
          m.paint("dark moss", -1, 0x325c50, 0x4c4e78, 2, .2f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 4 } }));
          m.paint("stone", m.node(N_SLOPE, "steep", { { 1, 30 }, { 2, 46 } }, h), 0x34344c, 0x282a40, 5);
          int t = plantsAt(m, "tree fern", out, .7f, 11, .4f, .9f, 2.2f, 2, 1);
          m.g.n[t].v[10] = .6f, m.g.n[t].v[11] = .85f, m.g.n[t].v[12] = 1.15f;
          t = plantsAt(m, "willow", out, .5f, 24, .3f, .8f, 1.4f, 3, 4);
          m.g.n[t].v[10] = .6f, m.g.n[t].v[11] = .75f, m.g.n[t].v[12] = 1.2f;
          plantsAt(m, "moonflowers", in, .9f, 3.5f, .3f, .8f, 2.2f, 4);
          plantsAt(m, "ember lilies", in, .7f, 4.5f, .8f, .8f, 1.8f, 5);
          plantsAt(m, "glowing caps", out, .6f, 7, .7f, .6f, 1.4f, 6, 1);
          plantsAt(m, "pitcher plants", out, .4f, 9, .8f, 1, 3, 7);
          plantsAt(m, "flytraps", in, .4f, 6, .8f, 1.5f, 5, 8);
          afloat(m, "water lilies", h, -1, 5, .6f, 7, .5f, .9f, 1.8f, 9);
          lives(m, "fireflies", LI_GLOW, in, 30, 1.2f, .25f, .8f, 0x90e8ff);
          lives(m, "sparks", LI_GLOW, out, 14, 1, .4f, .6f, 0xffc070, 2);
      } },
};
#include "worldspace.h"
#include "worldworks.h"
#include "worldround.h"
#include "worldnodes.h"
#include "worldwonder.h"
static const Start STARTS[] = { // files know them by their number: new ones go to the end
    { "a blank sheet", 21, [](Mk& m) { m.world(m.node(N_VALUE, "flat", { { 0, 0 } }), 0xb9b7ad); } },
    { "rolling hills", 10,
      [](Mk& m) {
          int h = m.node(N_NOISE, "hills", { { 1, 210 }, { 2, 5 }, { 3, .42f }, { 5, -14 }, { 6, 30 } });
          m.world(h, 0x67813d, 0, 0x3a7f9c);
          m.paint("grass", -1, 0x5f8238, 0x98974a, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 70 }, { 7, 9 } }));
          m.paint("shore", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, 1 }, { 2, .7f } }, h), 0xcdb98a, 0xd8c79c, 5);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 30 } }, h);
          m.scatter("trees", "mesh:tree_green", l, { { 0, .7f }, { 1, 11 }, { 2, .8f } });
          m.scatter("bushes", "mesh:bush", l, { { 0, .4f }, { 1, 9 }, { 2, .5f }, { 5, 0 }, { 14, 4 } });
          m.scatter("grass", "mesh:tuft", l, { { 0, .6f }, { 1, 5 }, { 2, .2f }, { 5, 0 }, { 6, .8f }, { 7, 1.8f }, { 14, 5 } });
          plantsAt(m, "ox-eye daisies", l, .5f, 7, .8f, .8f, 1.3f, 6);
          plantsAt(m, "poppies", l, .4f, 9, .9f, .8f, 1.3f, 7);
          plantsAt(m, "cattails", m.node(N_BAND, "at the water's edge", { { 0, .1f }, { 1, .8f }, { 2, .4f } }, h), .7f, 5, .5f, .8f, 1.2f, 8);
          afloat(m, "water lilies", h, 0, 4, .6f, 9, .7f, .8f, 1.4f, 9);
      } },
    { "the rain decides", 0,
      [](Mk& m) {
          int a = m.node(N_NOISE, "ridges", { { 0, 2 }, { 1, 256 }, { 2, 6 }, { 5, -16 }, { 6, 120 } }), b = m.node(N_NOISE, "broad shape", { { 1, 256 }, { 2, 3 }, { 5, -18 }, { 6, 34 }, { 7, 2 } });
          int h = m.node(N_EROSION, "rain", { { 0, 40 }, { 1, 1.6f }, { 2, .35f } }, m.node(N_MATH, "together", {}, a, b));
          int w = m.node(N_FLOW, "where water runs", { { 0, 60 }, { 1, 1 } }, h), s = m.node(N_SLOPE, "cliffs", { { 1, 34 }, { 2, 50 } }, h), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 24 }, { 2, 42 } }, h);
          m.world(h, 0x8b8852, -2, 0x3b7f95);
          m.paint("dry to lush", -1, 0xa79a5c, 0x4c7434, 2, .2f, w);
          m.paint("cliffs", s, 0x857b70, 0x6a625b, 5);
          m.paint("snow", m.node(N_MATH, "high and not steep", { { 0, 2 } }, m.node(N_BAND, "snow line", { { 0, 66 }, { 1, 1000 }, { 2, 14 } }, h), l), 0xf0f4f8, 0xffffff, 7, .4f);
          int wet = m.node(N_MATH, "wet and level", { { 0, 2 } }, w, l);
          m.scatter("forest by the streams", "mesh:tree_green", wet, { { 0, .9f }, { 1, 8 }, { 2, .2f }, { 6, .7f }, { 7, 1.4f } });
          m.scatter("pines on the dry side", "mesh:pine", m.node(N_MATH, "dry", { { 0, 1 } }, l, w), { { 0, .45f }, { 1, 11 }, { 2, .6f }, { 14, 3 } });
          m.scatter("reeds", "mesh:reeds", m.node(N_BAND, "at the water's edge", { { 0, -2.6f }, { 1, -1 }, { 2, .5f } }, h), { { 0, .9f }, { 1, 3 }, { 2, 0 }, { 4, 0 }, { 5, 0 }, { 14, 4 } });
          plantsAt(m, "forest fern", wet, .7f, 6, .4f, .7f, 1.4f, 6);
          plantsAt(m, "foxgloves", wet, .5f, 9, .8f, .8f, 1.3f, 7);
          plantsAt(m, "heather", m.node(N_BAND, "above the woods", { { 0, 34 }, { 1, 64 }, { 2, 6 } }, h), .6f, 6, .6f, .8f, 1.5f, 8);
          m.scatter("boulders under the cliffs", "mesh:boulder", m.node(N_HOLLOWS, "foot of the cliffs", { { 1, 20 }, { 2, 2 } }, h), { { 0, .4f }, { 1, 14 }, { 3, 60 }, { 6, .4f }, { 7, 1.8f }, { 9, .7f }, { 14, 5 } });
      } },
    { "dunes and mesas", 17,
      [](Mk& m) {
          int d = m.node(N_WAVES, "dunes", { { 0, 52 }, { 1, 25 }, { 2, .7f }, { 3, .55f }, { 5, 9 } }), base = m.node(N_NOISE, "ground", { { 1, 256 }, { 2, 4 }, { 5, -6 }, { 6, 14 } });
          int mesa = m.node(N_WARP, "ragged edges", { { 0, 22 }, { 1, 70 } }, m.node(N_STAMPS, "mesas", { { 0, 3 }, { 1, 170 }, { 2, .75f }, { 3, 36 }, { 4, 74 }, { 6, 58 }, { 7, .5f } }));
          int t = m.node(N_TERRACE, "ledges", { { 0, 11 }, { 1, .75f }, { 2, .85f } }, mesa), h = m.node(N_MATH, "all of it", { { 0, 4 }, { 2, 8 } }, m.node(N_MATH, "dunes on ground", {}, base, d), t);
          m.world(h, 0xe0ae70);
          m.paint("sand", -1, 0xe6b878, 0xcf9254, 2, 0, d);
          m.paint("red rock", m.node(N_SLOPE, "cliffs", { { 1, 30 }, { 2, 42 } }, h), 0xa9543a, 0xc27a52, 5, .2f);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 28 } }, h);
          m.scatter("cacti", "mesh:cactus", l, { { 0, .4f }, { 1, 17 }, { 2, .5f } });
          m.scatter("joshua trees", "mesh:joshua", l, { { 0, .4f }, { 1, 26 }, { 2, .5f }, { 14, 3 } });
          plantsAt(m, "saguaro", l, .4f, 34, .5f, .7f, 1.3f, 5, 2);
          plantsAt(m, "prickly pear", l, .4f, 20, .6f, .8f, 1.6f, 6, 1);
          plantsAt(m, "ocotillo", l, .4f, 26, .6f, .8f, 1.3f, 7, 1);
          plantsAt(m, "tumbleweed", l, .3f, 26, 0, .8f, 1.5f, 8);
          m.scatter("flat rocks", "mesh:slab_rock", m.node(N_HOLLOWS, "foot of the cliffs", { { 1, 24 }, { 2, 2 } }, h), { { 0, .5f }, { 1, 14 }, { 3, 50 }, { 6, .5f }, { 7, 1.8f }, { 9, .7f }, { 10, .95f }, { 11, .66f }, { 12, .5f }, { 14, 4 } });
      } },
    { "archipelago", 18,
      [](Mk& m) {
          int n = m.node(N_NOISE, "islands", { { 1, 190 }, { 2, 6 }, { 3, .48f } }), h = m.node(N_CURVE, "deep, then beach, then hills", { { 0, .25f }, { 1, .8f }, { 2, 0 }, { 3, .25f }, { 4, .36f }, { 5, .62f }, { 6, 1 }, { 7, -22 }, { 8, 48 } }, n);
          m.world(h, 0x4f9347, 0, 0x2796b8);
          m.paint("green", -1, 0x3f8a40, 0x82ab4c, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 3 } }));
          m.paint("cliffs", m.node(N_SLOPE, "cliffs", { { 1, 34 }, { 2, 46 } }, h), 0x8a8070, 0x746b5e, 5);
          m.paint("beach", m.node(N_BAND, "beach", { { 0, -300 }, { 1, 2 }, { 2, 1 } }, h), 0xf0dfac, 0xe2cc92, 7, .1f);
          m.scatter("palms", "mesh:palm", m.node(N_BAND, "back of the beach", { { 0, 1.4f }, { 1, 5 }, { 2, 1.5f } }, h), { { 0, .8f }, { 1, 7 }, { 2, .5f } });
          int in = m.node(N_BAND, "inland", { { 0, 6 }, { 1, 100 }, { 2, 2 } }, h);
          m.scatter("trees", "mesh:tree_green", in, { { 0, .8f }, { 1, 9 }, { 2, .5f }, { 14, 3 } });
          plantsAt(m, "banana plant", in, .5f, 16, .6f, .8f, 1.3f, 4, 1);
          plantsAt(m, "hibiscus", in, .5f, 13, .5f, .8f, 1.3f, 5, 1);
          plantsAt(m, "bird of paradise", in, .5f, 10, .7f, .8f, 1.3f, 6);
          plantsAt(m, "monstera", in, .5f, 7, .6f, .7f, 1.4f, 7);
          plantsAt(m, "driftwood", m.node(N_BAND, "washed up", { { 0, .2f }, { 1, 1.2f }, { 2, .3f } }, h), .5f, 13, .2f, .6f, 1.7f, 8);
      } },
    { "canyons", 11,
      [](Mk& m) {
          int top = m.node(N_NOISE, "plateau", { { 1, 256 }, { 2, 4 }, { 5, 54 }, { 6, 80 } }), river = m.node(N_PATH, "river", { { 2, 16 }, { 3, 70 }, { 4, 90 }, { 5, 256 } }), side = m.node(N_PATH, "side canyon", { { 0, 1 }, { 2, 6 }, { 3, 50 }, { 4, 70 }, { 5, 170 }, { 6, 4 } });
          int cut = m.node(N_MATH, "the deeper one", { { 0, 4 }, { 2, .15f } }, river, m.node(N_MATH, "not as deep", { { 0, 2 }, { 1, .8f } }, side));
          int depth = m.node(N_CURVE, "how the walls stand", { { 2, 0 }, { 3, .08f }, { 4, .42f }, { 5, .86f }, { 6, 1 }, { 8, 72 } }, m.node(N_WARP, "rough", { { 0, 14 }, { 1, 50 } }, cut));
          int h = m.node(N_TERRACE, "layers", { { 0, 9 }, { 1, .8f }, { 2, .8f } }, m.node(N_MATH, "dig", { { 0, 1 } }, top, depth));
          m.world(h, 0xc98d62, 2, 0x4b8a80);
          m.paint("tops", -1, 0xc99a6c, 0xb98458, 2, .1f);
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 28 }, { 2, 42 } }, h), 0xa24d33, 0xc9764c, 5, .1f, m.node(N_CHANGE, "in stripes", { { 0, 6 } }, m.node(N_MATH, "thin layers", { { 0, 2 }, { 1, .13f } }, h)));
          m.paint("green by the river", m.node(N_BAND, "river banks", { { 0, -300 }, { 1, 5 }, { 2, 2 } }, h), 0x7c9448, 0xa3a05a, 7);
          m.scatter("trees by the river", "mesh:tree_green", m.node(N_BAND, "on the banks", { { 0, 2.4f }, { 1, 9 }, { 2, 1 } }, h), { { 0, .7f }, { 1, 8 }, { 2, .5f }, { 6, .7f } });
          m.scatter("dry bushes", "mesh:bush", m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 26 } }, h), { { 0, .4f }, { 1, 9 }, { 2, .5f }, { 10, 1.0f }, { 11, .85f }, { 12, .6f }, { 14, 3 } });
          int bank = m.node(N_BAND, "by the river", { { 0, 2.1f }, { 1, 5 }, { 2, .5f } }, h), up = m.node(N_MATH, "level, higher up", { { 0, 2 } }, m.node(N_SLOPE, "level", { { 0, 1 }, { 1, 14 }, { 2, 26 } }, h), m.node(N_BAND, "above the river", { { 0, 9 }, { 1, 1000 }, { 2, 2 } }, h));
          plantsAt(m, "pampas grass", bank, .5f, 9, .5f, .7f, 1.2f, 4);
          plantsAt(m, "irises", bank, .6f, 5, .7f, .8f, 1.3f, 5);
          plantsAt(m, "ocotillo", up, .4f, 22, .5f, .8f, 1.3f, 6, 1);
          plantsAt(m, "golden barrels", up, .4f, 19, .5f, .8f, 1.5f, 7, 1);
      } },
    { "crater moon", 27,
      [](Mk& m) {
          int g = m.node(N_NOISE, "dust", { { 0, 3 }, { 1, 128 }, { 2, 6 }, { 5, -6 }, { 6, 12 } }), big = m.node(N_STAMPS, "big craters", { { 0, 2 }, { 1, 170 }, { 2, .8f }, { 3, 50 }, { 4, 90 }, { 6, 30 } }), few = m.node(N_STAMPS, "small craters", { { 0, 2 }, { 1, 40 }, { 2, .7f }, { 3, 6 }, { 4, 16 }, { 6, 6 }, { 8, 2 } });
          int h = m.node(N_MATH, "all of it", {}, m.node(N_MATH, "craters", {}, big, few), g);
          m.world(h, 0x8d8b88);
          m.paint("light and dark", -1, 0x77757a, 0xa8a5a0, 2, 0, m.node(N_NOISE, "seas", { { 1, 150 }, { 2, 6 }, { 7, 6 } }));
          m.scatter("rocks", "mesh:boulder", -1, { { 0, .5f }, { 1, 13 }, { 2, .5f }, { 3, 60 }, { 5, 0 }, { 6, .2f }, { 7, 1.7f }, { 9, .8f }, { 10, 1 }, { 11, 1.0f }, { 12, 1 } });
      } },
    { "crystal caves", 8,
      [](Mk& m) {
          int c = m.node(N_SPREAD, "rock closes in", { { 0, .5f }, { 1, 6 } }, m.node(N_NOISE, "where it is likely", { { 1, 64 }, { 2, 3 }, { 5, .2f }, { 6, .84f } })), wall = m.node(N_SMOOTH, "worn", { { 0, 5 } }, c);
          int h = m.node(N_MATH, "floor and walls", {}, m.node(N_LEVELS, "walls", { { 0, .25f }, { 1, .75f }, { 3, 24 } }, wall), m.node(N_NOISE, "floor", { { 1, 64 }, { 2, 4 }, { 5, -5 }, { 6, 4 } }));
          m.world(h, 0x4a4560, -1.4f, 0x2ad0c0, true);
          m.paint("floor", -1, 0x4f4a68, 0x665a78, 2);
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 34 }, { 2, 50 } }, h), 0x332f48, 0x463c58, 5);
          int f = m.node(N_CHANGE, "open floor", {}, wall);
          m.scatter("crystals", "mesh:crystal", m.node(N_BAND, "along the walls", { { 0, .06f }, { 1, .3f }, { 2, .05f } }, wall), { { 0, .6f }, { 1, 9 }, { 2, .5f }, { 3, 60 }, { 6, .5f }, { 7, 2.2f }, { 9, .8f } });
          m.scatter("mushrooms", "mesh:mushroom", f, { { 0, .5f }, { 1, 6 }, { 2, .8f }, { 5, 0 }, { 6, 1 }, { 7, 4 }, { 14, 3 } });
      } },
    { "fields of fire", 14,
      [](Mk& m) {
          int v = m.node(N_STAMPS, "volcanoes", { { 0, 6 }, { 1, 256 }, { 2, .8f }, { 3, 110 }, { 4, 160 }, { 6, 120 }, { 7, .4f } }), g = m.node(N_NOISE, "ground", { { 1, 170 }, { 2, 6 }, { 5, -12 }, { 6, 16 } }), h = m.node(N_MATH, "all of it", {}, v, g);
          m.world(h, 0x3a3432, -2, 0xff5414, true);
          int crack = m.node(N_CELLS, "cooling", { { 0, 1 }, { 1, 26 } });
          m.paint("crust", -1, 0x2c2726, 0x4d4643, 2, 0, crack);
          m.paint("ash", m.node(N_FLOW, "washed down", { { 0, 60 } }, h), 0x6e6660, 0x57504c, 4);
          m.paint("embers", m.node(N_MATH, "cracks low down", { { 0, 2 } }, m.node(N_CHANGE, "in the cracks", {}, crack), m.node(N_BAND, "near the lava", { { 0, -300 }, { 1, 2 }, { 2, 4 } }, h)), 0xff7a2a, 0xd8401a, 8, 0);
          m.scatter("burnt trees", "mesh:burnt_tree", m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 28 } }, h), { { 0, .5f }, { 1, 13 }, { 2, .6f } });
          m.scatter("boulders", "mesh:boulder", -1, { { 0, .4f }, { 1, 16 }, { 2, .3f }, { 3, 60 }, { 6, .4f }, { 7, 2 }, { 9, .7f }, { 10, .6f }, { 11, .55f }, { 12, .55f }, { 14, 3 } });
      } },
    { "the old wood", 2,
      [](Mk& m) { // everything in it is grown from knobs, three individuals of each
          int a = m.node(N_NOISE, "hills", { { 1, 200 }, { 2, 6 }, { 3, .46f }, { 5, -10 }, { 6, 30 } }), h = m.node(N_EROSION, "rain", { { 0, 26 }, { 1, 1.2f }, { 2, .4f } }, a);
          int w = m.node(N_FLOW, "where water runs", { { 0, 60 }, { 1, 1 } }, h), s = m.node(N_SLOPE, "steep", { { 1, 28 }, { 2, 42 } }, h), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 22 }, { 2, 38 } }, h);
          m.world(h, 0x55603a, 0, 0x35636b);
          m.paint("moss to dry leaves", -1, 0x73683f, 0x4a6a32, 2, .25f, w);
          m.paint("stone", s, 0x77736c, 0x5e5a56, 5);
          m.paint("mud by the water", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .8f }, { 2, .6f } }, h), 0x5a4c38, 0x6a5a42, 6);
          int wet = m.node(N_MATH, "wet and level", { { 0, 2 } }, w, l), dry = m.node(N_MATH, "dry and level", { { 0, 1 } }, l, w);
          m.scatter("old oaks", "grown:oak", l, { { 0, .6f }, { 1, 19 }, { 2, .4f }, { 5, 4 }, { 6, .8f }, { 7, 1.5f } });
          m.scatter("spruces on the dry side", "grown:spruce", dry, { { 0, .7f }, { 1, 12 }, { 2, .8f }, { 5, 2 }, { 6, .7f }, { 7, 1.5f }, { 14, 3 } });
          m.scatter("willows by the water", "grown:willow", m.node(N_BAND, "banks", { { 0, .4f }, { 1, 2.6f }, { 2, .6f } }, h), { { 0, .6f }, { 1, 16 }, { 2, .2f }, { 5, 4 }, { 6, .7f }, { 7, 1.1f }, { 14, 4 } });
          m.scatter("mossy boulders", "grown:mossy boulder", m.node(N_HOLLOWS, "in the dips", { { 1, 24 }, { 2, 2 } }, h), { { 0, .5f }, { 1, 17 }, { 2, .3f }, { 3, 50 }, { 5, 2 }, { 6, .3f }, { 7, 1.5f }, { 9, .6f }, { 14, 5 } });
          m.scatter("ferns", "grown:forest fern", wet, { { 0, .9f }, { 1, 3.4f }, { 2, .3f }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 14, 6 } });
          m.scatter("bluebells", "grown:bluebells", l, { { 0, .8f }, { 1, 3 }, { 2, .9f }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 14, 7 } });
          m.scatter("fly agarics", "grown:fly agaric", dry, { { 0, .4f }, { 1, 10 }, { 2, .7f }, { 5, 0 }, { 6, .7f }, { 7, 1.4f }, { 14, 8 } });
          plantsAt(m, "fallen log", l, .5f, 32, .2f, .7f, 1.4f, 9, 2);
          plantsAt(m, "mossy stump", l, .5f, 34, .2f, .7f, 1.3f, 10, 1.5f);
          plantsAt(m, "fallen leaves", l, .7f, 3.6f, .4f, 1, 2, 11);
          plantsAt(m, "moss cushions", wet, .7f, 4, .4f, .8f, 1.8f, 12);
          plantsAt(m, "bracken", dry, .7f, 5, .5f, .7f, 1.3f, 17);
          plantsAt(m, "foxgloves", l, .5f, 7, .85f, .8f, 1.3f, 13);
          plantsAt(m, "brambles", dry, .4f, 15, .7f, .8f, 1.3f, 14);
          plantsAt(m, "pine cones", dry, .4f, 8, .5f, .8f, 1.4f, 15);
          afloat(m, "white water lilies", h, 0, 4, .6f, 8, .6f, .8f, 1.3f, 16);
      } },
    { "under another sun", 30,
      [](Mk& m) {
          int c = m.node(N_CELLS, "plates", { { 0, 1 }, { 1, 85 } }), n = m.node(N_NOISE, "ground", { { 1, 128 }, { 2, 5 }, { 5, -9 }, { 6, 22 } });
          int h = m.node(N_MATH, "all of it", {}, n, m.node(N_LEVELS, "raised plates", { { 0, .1f }, { 1, .35f }, { 3, 9 } }, c));
          m.world(h, 0x3b2f5c, -3, 0x28d0c0, true);
          m.paint("two colors of moss", -1, 0x4a2f66, 0x2f5a66, 2, .2f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 64 }, { 7, 4 } }));
          m.paint("edges", m.node(N_SLOPE, "steep", { { 1, 30 }, { 2, 46 } }, h), 0x241d3a, 0x3a2c58, 5);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 16 }, { 2, 32 } }, h);
          m.scatter("giant toadstools", "grown:giant toadstool", l, { { 0, .6f }, { 1, 26 }, { 2, .5f }, { 5, 5 }, { 6, .7f }, { 7, 2.6f }, { 10, .9f }, { 11, .7f }, { 12, 1.2f } });
          m.scatter("glowing caps", "grown:glowing caps", l, { { 0, .6f }, { 1, 9 }, { 2, .8f }, { 5, 1 }, { 6, .6f }, { 7, 1.8f }, { 14, 3 } });
          m.scatter("shards", "grown:glowing shards", m.node(N_HOLLOWS, "foot of the plates", { { 1, 24 }, { 2, 2 } }, h), { { 0, .5f }, { 1, 21 }, { 2, .5f }, { 3, 50 }, { 5, 2 }, { 6, .5f }, { 7, 1.8f }, { 9, .5f }, { 14, 4 } });
          m.scatter("tree ferns", "grown:tree fern", l, { { 0, .5f }, { 1, 13 }, { 2, .6f }, { 5, 1 }, { 6, .8f }, { 7, 2 }, { 10, .7f }, { 11, .8f }, { 12, 1.24f }, { 14, 5 } });
      } },
    { "a village", 10,
      [](Mk& m) {
          int h = m.node(N_NOISE, "gentle hills", { { 1, 256 }, { 2, 4 }, { 3, .38f }, { 5, -7 }, { 6, 17 } }), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 8 }, { 2, 16 } }, h);
          int v = m.node(N_STAMPS, "where people settled", { { 0, 3 }, { 1, 512 }, { 2, 1 }, { 3, 110 }, { 4, 150 }, { 5, .1f }, { 6, 1 }, { 7, 0 }, { 8, 4 } }), in = m.node(N_MATH, "level, in the village", { { 0, 2 } }, v, l), out = m.node(N_MATH, "outside it", { { 0, 1 } }, l, v);
          m.world(h, 0x6c8a40, -1.5f, 0x3f8098);
          m.paint("meadow", -1, 0x5f8a3c, 0x9aa04e, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("trodden ground", v, 0x9c8a62, 0x86904e, 4, .4f);
          m.scatter("cottages", "grown:cottage", in, { { 0, .75f }, { 1, 19 }, { 2, .2f }, { 3, 14 }, { 5, 6.5f }, { 6, .95f }, { 7, 1.1f }, { 8, .1f }, { 13, .15f } });
          m.scatter("timbered houses", "grown:timbered house", in, { { 0, .6f }, { 1, 27 }, { 2, .2f }, { 3, 12 }, { 5, 7.5f }, { 6, .9f }, { 7, 1.05f }, { 8, .1f }, { 13, .15f }, { 14, 3 } });
          m.scatter("a tower", "grown:bell tower", in, { { 0, .5f }, { 1, 110 }, { 2, 0 }, { 3, 12 }, { 5, 6 }, { 6, 1 }, { 7, 1.1f }, { 13, 0 }, { 14, 4 } });
          m.scatter("garden walls", "grown:garden wall", in, { { 0, .4f }, { 1, 17 }, { 2, .4f }, { 3, 14 }, { 5, 5 }, { 6, .7f }, { 7, 1 }, { 9, .7f }, { 14, 5 } });
          m.scatter("oaks", "grown:oak", out, { { 0, .5f }, { 1, 21 }, { 2, .8f }, { 5, 4 }, { 6, .6f }, { 7, 1.1f }, { 14, 6 } });
          m.scatter("poplars", "grown:poplar", l, { { 0, .3f }, { 1, 26 }, { 2, .7f }, { 5, 3 }, { 6, .6f }, { 7, 1 }, { 14, 7 } });
          m.scatter("daisies", "grown:daisies", out, { { 0, .6f }, { 1, 7 }, { 2, .8f }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 14, 8 } });
          plantsAt(m, "flower bed", in, .5f, 17, .2f, .8f, 1.2f, 9, 2);
          plantsAt(m, "rose bush", in, .5f, 14, .3f, .8f, 1.2f, 10, 1);
          plantsAt(m, "hydrangea", in, .4f, 16, .3f, .8f, 1.2f, 11, 1);
          plantsAt(m, "hedge", in, .4f, 19, .5f, .8f, 1.1f, 12, 1.5f);
          plantsAt(m, "flower pot", in, .4f, 15, .3f, .8f, 1.2f, 13, 1);
          plantsAt(m, "pumpkins", in, .3f, 30, .5f, .9f, 1.2f, 14, 1.5f);
          plantsAt(m, "poppies", out, .5f, 8, .9f, .8f, 1.3f, 15);
          m.roads("village streets", "grown:village street", v, { { 0, 6 }, { 1, .5f }, { 2, 0 }, { 3, .4f }, { 4, 3 }, { 5, .15f } });
          m.roads("the road through", "grown:old highway", out, { { 0, 3 }, { 1, .3f }, { 2, 1 }, { 3, .6f }, { 4, 2 }, { 5, .3f } });
          m.roads("paths into the fields", "grown:forest track", out, { { 0, 4 }, { 1, .1f }, { 2, .5f }, { 3, .6f }, { 4, 4 } });
      } },
    { "what was left", 2,
      [](Mk& m) {
          int h = m.node(N_EROSION, "rain", { { 0, 22 }, { 1, 1.1f }, { 2, .4f } }, m.node(N_NOISE, "hills", { { 1, 230 }, { 2, 5 }, { 3, .42f }, { 5, -8 }, { 6, 24 } }));
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 26 } }, h), n = m.node(N_NOISE, "where the city was", { { 1, 150 }, { 2, 2 }, { 5, -1.2f }, { 6, 2.2f }, { 7, 6 } }), c = m.node(N_MATH, "level city ground", { { 0, 2 } }, l, n);
          m.world(h, 0x6a7244, -1, 0x4a7468);
          m.paint("moss and dry grass", -1, 0x5c6e38, 0x8e8850, 2, .2f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 50 }, { 7, 3 } }));
          m.paint("old streets", c, 0x8a8474, 0x6e7050, 3, .5f);
          m.scatter("arenas", "grown:ruined arena", l, { { 0, .6f }, { 1, 220 }, { 2, 0 }, { 3, 16 }, { 5, 26 }, { 6, .8f }, { 7, 1.1f }, { 8, .4f }, { 13, .1f } });
          m.scatter("abbeys", "grown:abbey in ruins", c, { { 0, .5f }, { 1, 62 }, { 2, .2f }, { 3, 18 }, { 5, 13 }, { 6, .8f }, { 7, 1.2f }, { 8, .3f }, { 13, .15f }, { 14, 3 } });
          m.scatter("houses", "grown:ruined house", c, { { 0, .75f }, { 1, 24 }, { 2, .3f }, { 3, 18 }, { 5, 8 }, { 6, .8f }, { 7, 1.2f }, { 8, .2f }, { 13, .2f }, { 14, 4 } });
          m.scatter("watchtowers", "grown:broken watchtower", l, { { 0, .4f }, { 1, 80 }, { 2, .1f }, { 3, 22 }, { 5, 7 }, { 6, .8f }, { 7, 1.4f }, { 8, .2f }, { 13, .15f }, { 14, 5 } });
          m.scatter("bits of wall", "grown:crumbling wall", c, { { 0, .5f }, { 1, 18 }, { 2, .3f }, { 3, 22 }, { 5, 6 }, { 6, .6f }, { 7, 1.2f }, { 8, .15f }, { 9, .8f }, { 14, 6 } });
          m.scatter("columns", "grown:ruined column", c, { { 0, .5f }, { 1, 19 }, { 2, .6f }, { 5, 3 }, { 6, .6f }, { 7, 1.1f }, { 14, 7 } });
          m.scatter("trees", "grown:oak", l, { { 0, .4f }, { 1, 24 }, { 2, .7f }, { 5, 4 }, { 6, .5f }, { 7, 1.2f }, { 14, 8 } });
          m.scatter("grass", "grown:tall grass", l, { { 0, .7f }, { 1, 6 }, { 2, .4f }, { 5, 0 }, { 6, .7f }, { 7, 1.4f }, { 14, 9 } });
          plantsAt(m, "ivy on a stone", c, .5f, 19, .3f, .7f, 1.5f, 10, 1.5f);
          plantsAt(m, "brambles", l, .4f, 12, .6f, .8f, 1.5f, 11);
          plantsAt(m, "poppies", c, .5f, 7, .8f, .8f, 1.3f, 12);
          plantsAt(m, "thistles", l, .4f, 11, .6f, .8f, 1.3f, 13);
      } },
    { "over the passes", 10,
      [](Mk& m) {
          int hills = m.node(N_EROSION, "rain", { { 0, 24 }, { 1, 1 }, { 2, .4f } }, m.node(N_NOISE, "ridges", { { 0, 2 }, { 1, 256 }, { 2, 5 }, { 3, .42f }, { 5, 2 }, { 6, 74 }, { 7, 5 } }));
          int river = m.node(N_PATH, "a river", { { 0, 0 }, { 2, 14 }, { 3, 46 }, { 4, 60 }, { 5, 256 }, { 6, 3 } });
          int h = m.node(N_BLEND, "the river cuts in", { { 1, -5 } }, hills, -1, river);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 16 }, { 2, 32 } }, h), s = m.node(N_SLOPE, "cliffs", { { 1, 34 }, { 2, 48 } }, h);
          m.world(h, 0x6f8246, 0, 0x3a7f98);
          m.paint("meadows", -1, 0x5c7f38, 0x9a9650, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("cliffs", s, 0x857d72, 0x6b645c, 5);
          m.paint("shore", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .8f }, { 2, .6f } }, h), 0xb8a987, 0xc8bb98, 6);
          m.roads("the pass road", "grown:mountain road", l, { { 0, 4 }, { 1, .35f }, { 2, 1 }, { 3, .6f }, { 4, 1 }, { 5, .08f } });
          m.roads("tracks","grown:forest track", l, { { 0, 7 }, { 1, .2f }, { 2, 0 }, { 3, .5f }, { 4, 2 } });
          m.scatter("firs", "grown:spruce", l, { { 0, .75f }, { 1, 11 }, { 2, .8f }, { 5, 2 }, { 6, .5f }, { 7, 1.1f } });
          m.scatter("old pines", "grown:old pine", l, { { 0, .35f }, { 1, 24 }, { 2, .6f }, { 5, 4 }, { 6, .6f }, { 7, 1.1f }, { 14, 3 } });
          m.scatter("boulders", "grown:mossy boulder", -1, { { 0, .3f }, { 1, 18 }, { 2, .6f }, { 3, 50 }, { 5, 1.5f }, { 6, .4f }, { 7, 1.3f }, { 14, 4 } });
          m.scatter("grass", "grown:tall grass", l, { { 0, .6f }, { 1, 6 }, { 2, .5f }, { 5, 0 }, { 6, .6f }, { 7, 1.2f }, { 14, 5 } });
          plantsAt(m, "lupins", l, .5f, 8, .85f, .8f, 1.3f, 6);
          plantsAt(m, "heather", l, .5f, 9, .8f, .8f, 1.4f, 7);
          plantsAt(m, "fallen log", l, .4f, 40, .4f, .7f, 1.3f, 8, 2);
      } },
    { "the long wires", 10,
      [](Mk& m) {
          int h = m.node(N_NOISE, "wide open land", { { 1, 256 }, { 2, 4 }, { 3, .36f }, { 5, -2 }, { 6, 26 }, { 7, 12 } }), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 10 }, { 2, 20 } }, h);
          int f = m.node(N_NOISE, "fields", { { 1, 128 }, { 2, 2 }, { 5, -1.6f }, { 6, 3.4f }, { 7, 4 } }), w = m.node(N_MATH, "level fields", { { 0, 2 } }, l, f), out = m.node(N_MATH, "between the fields", { { 0, 1 } }, l, f);
          m.world(h, 0x7c8a44, -6, 0x3f7a92);
          m.paint("meadow", -1, 0x6c8a3c, 0xa49c4e, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("wheat", w, 0xc0a04a, 0xb0913e, 4, .15f);
          m.roads("the highway", "grown:old highway", l, { { 0, 3 }, { 1, .2f }, { 2, 1 }, { 3, .6f }, { 4, 1 }, { 5, .35f } });
          m.roads("tracks between the fields", "grown:forest track", l, { { 0, 4 }, { 1, .1f }, { 2, 0 }, { 3, .4f }, { 4, 2 }, { 5, .2f } });
          m.scatter("harvesters", "grown:combine harvester", w, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 3, 8 }, { 5, 6 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, 0 }, { 14, 11 } });
          m.scatter("windmills", "grown:farm windmill", out, { { 0, .4f }, { 1, 120 }, { 2, 0 }, { 3, 10 }, { 5, 5 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 13, 0 }, { 14, 12 } });
          m.roads("high voltage", "grown:high voltage pylons", l, { { 0, 3 }, { 1, 0 }, { 2, 1 }, { 4, 3 } });
          m.roads("power for the farms", "grown:power poles", l, { { 0, 5 }, { 1, 0 }, { 2, 0 }, { 4, 6 } });
          m.scatter("the radio mast", "grown:radio mast", l, { { 0, .5f }, { 1, 256 }, { 2, 0 }, { 3, 12 }, { 5, 9 }, { 6, 1 }, { 7, 1 }, { 13, 0 } });
          m.scatter("cell towers", "grown:lattice cell tower", l, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 12 }, { 5, 8 }, { 6, .8f }, { 7, 1.1f }, { 13, 0 }, { 14, 2 } });
          m.scatter("farms", "grown:cottage", out, { { 0, .5f }, { 1, 70 }, { 2, .3f }, { 3, 12 }, { 5, 9 }, { 6, 1 }, { 7, 1.2f }, { 8, .1f }, { 13, .15f }, { 14, 3 } });
          m.scatter("wheat", "grown:wheat field", w, { { 0, .9f }, { 1, 4.5f }, { 2, 0 }, { 5, 0 }, { 6, .9f }, { 7, 1.3f }, { 14, 4 } });
          m.scatter("oaks", "grown:oak", out, { { 0, .4f }, { 1, 30 }, { 2, .8f }, { 5, 4 }, { 6, .6f }, { 7, 1.1f }, { 14, 5 } });
          m.scatter("poplars", "grown:poplar", out, { { 0, .35f }, { 1, 26 }, { 2, .8f }, { 5, 3 }, { 6, .6f }, { 7, 1 }, { 14, 6 } });
          m.scatter("grass", "grown:tall grass", out, { { 0, .6f }, { 1, 7 }, { 2, .5f }, { 5, 0 }, { 6, .7f }, { 7, 1.3f }, { 14, 7 } });
          plantsAt(m, "field of sunflowers", out, .9f, 3.6f, .95f, .8f, 1.1f, 8);
          plantsAt(m, "cornflowers", l, .4f, 9, .7f, .8f, 1.3f, 9);
      } },
    { "the works", 11,
      [](Mk& m) {
          int land = m.node(N_NOISE, "worn down land", { { 1, 256 }, { 2, 4 }, { 3, .38f }, { 5, 2 }, { 6, 20 }, { 7, 21 } }), pit = m.node(N_STAMPS, "the pits", { { 0, 4 }, { 1, 256 }, { 2, .5f }, { 3, 60 }, { 4, 84 }, { 5, .6f }, { 6, 34 }, { 7, .3f }, { 8, 6 } });
          int cut = m.node(N_TERRACE, "dug in steps", { { 0, 6 }, { 1, .82f }, { 2, 1 } }, pit), h = m.node(N_MATH, "all of it", {}, land, cut);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 7 }, { 2, 14 } }, h), in = m.node(N_BAND, "inside a pit", { { 0, -300 }, { 1, -5 }, { 2, 1 } }, pit), dug = m.node(N_MATH, "level, in a pit", { { 0, 2 } }, l, in), up = m.node(N_MATH, "level, outside", { { 0, 1 } }, l, in);
          int site = m.node(N_NOISE, "where they build", { { 1, 128 }, { 2, 2 }, { 5, -1.4f }, { 6, 2.6f }, { 7, 8 } }), yard = m.node(N_MATH, "building ground", { { 0, 2 } }, up, site), wild = m.node(N_MATH, "left alone", { { 0, 1 } }, up, site);
          m.world(h, 0x9a8a6c, -24, 0x5a8478);
          m.paint("dry grass", -1, 0x7c7c4a, 0x9c8a5c, 2, .1f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("bare ground", site, 0xa08c6c, 0x8c7a60, 3, .2f);
          m.paint("the pits", in, 0xb49c78, 0xa08464, 4, 0);
          m.paint("walls of the pits", m.node(N_SLOPE, "steep", { { 1, 22 }, { 2, 34 } }, h), 0x8c6c50, 0xa88460, 5, .1f);
          m.roads("the railway", "grown:railway", up, { { 0, 2 }, { 1, 0 }, { 2, 1 }, { 3, .8f }, { 4, 5 }, { 5, .7f } });
          m.roads("haul roads", "grown:haul road", l, { { 0, 5 }, { 1, .3f }, { 2, .5f }, { 3, .4f }, { 4, 1 }, { 5, .5f } });
          m.roads("power", "grown:concrete poles", up, { { 0, 4 }, { 1, 0 }, { 2, 0 }, { 4, 4 } });
          m.scatter("half finished blocks", "grown:apartment block", yard, { { 0, .5f }, { 1, 86 }, { 2, 0 }, { 3, 9 }, { 5, 14 }, { 6, .8f }, { 7, 1 }, { 8, .3f }, { 13, .1f }, { 14, 2 } });
          m.scatter("tower cranes", "grown:tower crane", yard, { { 0, .7f }, { 1, 100 }, { 2, 0 }, { 3, 10 }, { 5, 6 }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 3 } });
          m.scatter("wind turbines", "grown:wind turbine", wild, { { 0, .4f }, { 1, 170 }, { 2, 0 }, { 3, 14 }, { 5, 7 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 4 } });
          m.scatter("pumpjacks", "grown:pumpjack", wild, { { 0, .5f }, { 1, 52 }, { 2, .5f }, { 3, 8 }, { 5, 6 }, { 6, .9f }, { 7, 1.2f }, { 8, 0 }, { 13, .1f }, { 14, 5 } });
          m.scatter("conveyors", "grown:conveyor", dug, { { 0, .7f }, { 1, 46 }, { 2, 0 }, { 3, 8 }, { 5, 11 }, { 6, .9f }, { 7, 1.4f }, { 8, 0 }, { 13, .1f }, { 14, 6 } });
          m.scatter("excavators", "grown:excavator", dug, { { 0, .7f }, { 1, 30 }, { 2, 0 }, { 3, 10 }, { 5, 7 }, { 6, 1 }, { 7, 1.5f }, { 8, 0 }, { 9, 1 }, { 13, 0 }, { 14, 7 } });
          m.scatter("loaders", "grown:wheel loader", dug, { { 0, .5f }, { 1, 34 }, { 2, 0 }, { 3, 10 }, { 5, 5 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 9, 1 }, { 13, 0 }, { 14, 8 } });
          m.scatter("bulldozers", "grown:bulldozer", yard, { { 0, .5f }, { 1, 48 }, { 2, 0 }, { 3, 10 }, { 5, 5 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 9, 1 }, { 13, 0 }, { 14, 9 } });
          m.scatter("crawler cranes", "grown:crawler crane", yard, { { 0, .5f }, { 1, 110 }, { 2, 0 }, { 3, 8 }, { 5, 7 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 10 } });
          m.scatter("generators", "grown:generator", yard, { { 0, .5f }, { 1, 40 }, { 2, .3f }, { 3, 8 }, { 5, 4 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 11 } });
          m.scatter("scrap", "grown:wrecked car", wild, { { 0, .5f }, { 1, 15 }, { 2, .95f }, { 3, 14 }, { 5, 2.6f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .2f }, { 14, 12 } });
          m.scatter("crates", "mesh:crates", yard, { { 0, .5f }, { 1, 17 }, { 2, .6f }, { 3, 10 }, { 5, 2 }, { 6, 1 }, { 7, 1.4f }, { 8, 0 }, { 13, .3f }, { 14, 13 } });
          m.scatter("dry bushes", "mesh:bush", wild, { { 0, .4f }, { 1, 9 }, { 2, .5f }, { 5, .5f }, { 6, .6f }, { 7, 1.2f }, { 10, 1 }, { 11, .85f }, { 12, .6f }, { 14, 14 } });
      } },
    { "balloon festival", 42,
      [](Mk& m) {
          int h = m.node(N_NOISE, "long low hills", { { 1, 256 }, { 2, 4 }, { 3, .36f }, { 5, 0 }, { 6, 34 }, { 7, 5 } }), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 9 }, { 2, 18 } }, h);
          int f = m.node(N_NOISE, "the big field", { { 1, 256 }, { 2, 1 }, { 5, -1.0f }, { 6, 2.8f }, { 7, 8 } }), field = m.node(N_MATH, "level, on the field", { { 0, 2 } }, l, f), out = m.node(N_MATH, "around it", { { 0, 1 } }, l, f);
          m.world(h, 0x6f8a42, -4, 0x4a86a0);
          m.paint("meadow", -1, 0x5f8638, 0x9c9a4e, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("mown in stripes", field, 0x86a84c, 0x739a42, 4, .1f, m.node(N_CHANGE, "back and forth", { { 0, 6 } }, m.node(N_WAVES, "the mower", { { 0, 17 }, { 1, 2 }, { 2, 0 }, { 3, 0 } })));
          m.scatter("about to go up", "grown:hot air balloon", field, { { 0, .5f }, { 1, 85 }, { 2, .5f }, { 3, 9 }, { 5, 12 }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f } });
          m.scatter("more of them", "grown:zigzag balloon", field, { { 0, .5f }, { 1, 102 }, { 2, .5f }, { 3, 9 }, { 5, 12 }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 2 } });
          m.scatter("and more", "grown:spiral balloon", field, { { 0, .5f }, { 1, 128 }, { 2, .4f }, { 3, 9 }, { 5, 12 }, { 6, .8f }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 13 } });
          m.scatter("already on their way", "grown:hot air balloon", -1, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 4, 0 }, { 5, 0 }, { 6, .8f }, { 7, 1.1f }, { 13, 0 }, { 14, 21 }, { 15, 110 } });
          m.scatter("the pretty one", "grown:rainbow balloon", field, { { 0, .45f }, { 1, 170 }, { 2, 0 }, { 3, 9 }, { 5, 12 }, { 6, .9f }, { 7, 1.2f }, { 8, 0 }, { 13, 0 }, { 14, 3 } });
          m.scatter("kites", "grown:kite", field, { { 0, .6f }, { 1, 74 }, { 2, 0 }, { 5, 0 }, { 6, 1 }, { 7, 1.5f }, { 13, .1f }, { 14, 4 } });
          m.scatter("bunches of balloons", "grown:bunch of balloons", field, { { 0, .5f }, { 1, 42 }, { 2, .2f }, { 5, 2 }, { 6, .9f }, { 7, 1.2f }, { 13, 0 }, { 14, 5 } });
          m.scatter("escaped ones", "grown:bunch of balloons", -1, { { 0, .5f }, { 1, 110 }, { 2, 0 }, { 4, 0 }, { 5, 0 }, { 6, .8f }, { 7, 1.1f }, { 13, 0 }, { 14, 11 }, { 15, 90 } });
          m.scatter("the crews' trucks", "grown:pickup", field, { { 0, .7f }, { 1, 44 }, { 2, .2f }, { 3, 9 }, { 5, 5 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 6 } });
          m.scatter("oaks", "grown:oak", out, { { 0, .5f }, { 1, 24 }, { 2, .8f }, { 5, 4 }, { 6, .6f }, { 7, 1.1f }, { 14, 7 } });
          m.scatter("poplars", "grown:poplar", out, { { 0, .4f }, { 1, 26 }, { 2, .9f }, { 5, 3 }, { 6, .6f }, { 7, 1 }, { 14, 8 } });
          m.scatter("farms", "grown:cottage", out, { { 0, .5f }, { 1, 90 }, { 2, .3f }, { 3, 12 }, { 5, 9 }, { 6, 1 }, { 7, 1.2f }, { 8, .1f }, { 13, .15f }, { 14, 9 } });
          m.scatter("daisies", "grown:daisies", out, { { 0, .6f }, { 1, 7 }, { 2, .8f }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 14, 10 } });
          m.scatter("grass", "grown:tall grass", out, { { 0, .6f }, { 1, 7 }, { 2, .5f }, { 5, 0 }, { 6, .7f }, { 7, 1.3f }, { 14, 12 } });
          plantsAt(m, "poppies", out, .5f, 8, .9f, .8f, 1.3f, 14);
          plantsAt(m, "buttercups", out, .5f, 7, .8f, .8f, 1.3f, 15);
      } },
    { "one leads to another", 31,
      [](Mk& m) { // every kind of generator listens to the others here
          int rock = m.node(N_SMOOTH, "worn", { { 0, 14 } }, m.node(N_PRINT, "a boulder as a mountain", { { 0, 256 }, { 1, .6f }, { 2, 24 }, { 3, 36 }, { 4, .75f }, { 5, .5f }, { 7, 3 } }));
          int h = m.node(N_MATH, "hills and boulder", {}, m.node(N_NOISE, "hills", { { 1, 230 }, { 2, 5 }, { 3, .4f }, { 5, -9 }, { 6, 34 }, { 7, 4 } }), rock);
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 12 }, { 2, 26 } }, h), up = m.node(N_LEVELS, "how high up", { { 0, 8 }, { 1, 42 }, { 2, 0 }, { 3, 1 } }, h);
          int w = m.world(h, 0x68833e, 0, 0x3a7f98);
          m.paint("meadow", -1, 0x5c8438, 0x94984a, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("bare rock", m.node(N_SLOPE, "cliffs", { { 1, 36 }, { 2, 50 } }, h), 0x7c776f, 0x615d58, 5);
          m.paint("shore", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .8f }, { 2, .6f } }, h), 0xb8a987, 0xc8bb98, 6);
          int village = m.node(N_MATH, "level, where people settled", { { 0, 2 } }, m.node(N_STAMPS, "where people settled", { { 0, 3 }, { 1, 256 }, { 2, .6f }, { 3, 60 }, { 4, 90 }, { 5, .4f }, { 6, 1 }, { 7, 0 }, { 8, 4 } }), l);
          int homes = m.scatter("cottages", "grown:cottage", village, { { 0, .7f }, { 1, 24 }, { 2, 0 }, { 3, 14 }, { 5, 8 }, { 6, .95f }, { 7, 1.1f }, { 8, .1f }, { 13, .15f } });
          int streets = m.roads("streets to the cottages", "grown:village street", m.node(N_NEAR, "around the cottages", { { 1, 14 }, { 2, 16 } }, homes), { { 0, 7 }, { 1, .4f }, { 2, 0 }, { 3, .4f }, { 4, 3 }, { 5, .15f } });
          int side = m.node(N_NEAR, "beside the streets", { { 1, 2 }, { 2, 6 } }, streets);
          m.scatter("daisies by the street", "grown:daisies", side, { { 0, .8f }, { 1, 2.5f }, { 2, .1f }, { 5, 0 }, { 6, .7f }, { 7, 1.3f }, { 14, 8 } });
          m.scatter("tulips by the street", "grown:tulips", side, { { 0, .6f }, { 1, 3.5f }, { 2, .7f }, { 5, 0 }, { 6, .7f }, { 7, 1.2f }, { 14, 9 } });
          int woods = m.node(N_MATH, "away from the cottages", { { 0, 2 } }, l, m.node(N_NEAR, "not too near", { { 0, 1 }, { 1, 14 }, { 2, 16 } }, homes));
          int oaks = m.scatter("oaks, in autumn higher up", "grown:oak", woods, { { 0, .6f }, { 1, 17 }, { 2, .7f }, { 5, 4 }, { 6, .5f }, { 7, 1.4f }, { 14, 6 } });
          m.g.n[oaks].in[1] = m.node(N_CHANGE, "smaller higher up", {}, up);
          m.g.n[oaks].in[2] = up;
          m.g.n[oaks].into = "grown:maple in autumn";
          int birches = m.scatter("birches, bare in snow", "grown:birch clump", woods, { { 0, .4f }, { 1, 21 }, { 2, .8f }, { 5, 3 }, { 6, .6f }, { 7, 1.1f }, { 14, 7 } });
          m.g.n[birches].in[2] = m.node(N_SKY, "how much snow lies", { { 0, SR_LIES }, { 2, 1.4f } });
          m.g.n[birches].into = "grown:bare in winter";
          int under = m.node(N_NEAR, "under the oaks", { { 1, 2 }, { 2, 9 } }, oaks);
          m.paint("fallen leaves", under, 0x75582f, 0x5c4629, 8, .6f);
          m.scatter("mushrooms", "grown:fly agaric", under, { { 0, .35f }, { 1, 5 }, { 2, .4f }, { 5, 0 }, { 6, .7f }, { 7, 1.5f }, { 14, 10 } });
          plantsAt(m, "fallen leaves", under, .5f, 5, .2f, .9f, 1.8f, 12);
          plantsAt(m, "flower bed", m.node(N_MATH, "close to a cottage", { { 0, 2 } }, m.node(N_NEAR, "around the cottages", { { 1, 9 }, { 2, 6 } }, homes), l), .6f, 9, 0, .7f, 1.1f, 13, 1.5f);
          plantsAt(m, "poppies", woods, .4f, 9, .9f, .8f, 1.3f, 14);
          afloat(m, "water lilies", h, 0, 4, .6f, 8, .6f, .8f, 1.4f, 15);
          m.paint("moss out of the sun", m.node(N_SUN, "out of the sun", { { 0, 1 }, { 1, 40 }, { 2, 1.4f } }, h), 0x44652a, 0x5c7a34, 7, .4f);
          m.g.n[m.scatter("reeds", "mesh:reeds", m.node(N_MATH, "at the edge", { { 0, 2 } }, m.node(N_NEAR, "along the water", { { 1, 1 }, { 2, 4 } }, w), m.node(N_BAND, "not where it is deep", { { 0, -.7f }, { 1, 1000 }, { 2, .4f } }, h)), { { 0, .8f }, { 1, 3 }, { 2, .3f }, { 5, 0 }, { 14, 11 } })].v[4] = 0;
          int peak = m.node(N_BAND, "high up", { { 0, 36 }, { 1, 1000 }, { 2, 8 } }, h);
          m.node(N_WEATHER, "it snows up there", { { 0, 9 } }, peak);
          m.paint("snow up there", peak, 0xf0f4f8, 0xffffff, 9, .3f);
          m.node(N_WEATHER, "fog by the water", { { 0, 5 }, { 1, .8f } }, m.node(N_NEAR, "near the water", { { 1, 8 }, { 2, 28 } }, w));
      } },
    // ---- under a roof. In a scatter, 16 is 1 for what hangs and 2 for what reaches from the floor to the roof
    { "the dark cavern", SKY_NONE,
      [](Mk& m) {
          int wall = caveWall(m, .47f, 85, 1), h = caveFloor(m, wall, -6, 5, 12), open_ = m.node(N_CHANGE, "open floor", {}, wall), edge = m.node(N_BAND, "along the walls", { { 0, .06f }, { 1, .35f }, { 2, .06f } }, wall);
          sea(m, h, 0x7c6c58, -2.6f, 0x1c5c60, 26, 60);
          m.paint("floor", -1, 0x86745c, 0x6a5c4c, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 32 }, { 2, 48 } }, h), 0x75644f, 0x94806a, 5);
          m.paint("wet clay", m.node(N_BAND, "by the water", { { 0, -300 }, { 1, -2 }, { 2, .6f } }, h), 0x5c4c3c, 0x6c5a44, 6);
          m.paint("iron in the clay", m.node(N_NOISE, "stains", { { 1, 40 }, { 2, 3 }, { 5, -1.6f }, { 6, 1.9f }, { 7, 61 } }), 0x8c5a34, 0x9c7448, 7, .4f);
          rockLook(m, caveRoof(m, wall, 13, 31, 34, -1, 0x7c6b56, 0x9c876c, { .90f, 1, .35f, .6f, 8 }), { 0, 1, .22f, 0xe8dcc4, .10f, 0 });
          m.scatter("columns", "grown:dripstone column", open_, { { 0, .6f }, { 1, 32 }, { 2, .4f }, { 3, 40 }, { 4, 0 }, { 5, 3 }, { 6, .8f }, { 7, 1.5f }, { 8, .15f }, { 14, 2 }, { 16, 2 } });
          m.scatter("great stalagmites", "grown:great stalagmite", open_, { { 0, .5f }, { 1, 24 }, { 2, .5f }, { 3, 40 }, { 4, 0 }, { 5, 3 }, { 6, .5f }, { 7, 1.2f }, { 14, 3 } });
          m.scatter("great stalactites", "grown:great stalactite", open_, { { 0, .6f }, { 1, 20 }, { 2, .4f }, { 3, 38 }, { 4, 0 }, { 5, 2 }, { 6, .5f }, { 7, 1.3f }, { 14, 4 }, { 16, 1 } });
          m.scatter("stalactites", "grown:stalactites", -1, { { 0, .6f }, { 1, 8.5f }, { 2, .5f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .5f }, { 7, 1.5f }, { 14, 5 }, { 16, 1 } });
          m.scatter("soda straws", "grown:soda straws", -1, { { 0, .5f }, { 1, 8 }, { 2, .8f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 14, 6 }, { 16, 1 } });
          m.scatter("stone curtains", "grown:stone curtain", edge, { { 0, .6f }, { 1, 14 }, { 2, .2f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 14, 7 }, { 16, 1 } });
          m.scatter("stalagmites", "grown:stalagmites", open_, { { 0, .6f }, { 1, 9 }, { 2, .6f }, { 3, 45 }, { 5, 1 }, { 6, .5f }, { 7, 1.3f }, { 14, 8 } });
          m.scatter("flowstone", "grown:flowstone", edge, { { 0, .5f }, { 1, 19 }, { 2, 0 }, { 3, 40 }, { 5, 2 }, { 6, .7f }, { 7, 1.4f }, { 14, 9 } });
          m.scatter("rimstone pools", "grown:rimstone pools", open_, { { 0, .4f }, { 1, 36 }, { 2, 0 }, { 3, 14 }, { 5, 3 }, { 6, .8f }, { 7, 1.4f }, { 9, 1 }, { 14, 10 } });
          m.scatter("rubble", "grown:chipped granite", edge, { { 0, .4f }, { 1, 13 }, { 2, .4f }, { 3, 60 }, { 4, 0 }, { 6, .2f }, { 7, .8f }, { 9, .7f }, { 10, .9f }, { 11, .8f }, { 12, .7f }, { 14, 11 } });
          m.scatter("sleeping bats", "grown:sleeping bats", open_, { { 0, .5f }, { 1, 21 }, { 2, .8f }, { 3, 60 }, { 4, 0 }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 14, 12 }, { 16, 1 } });
          m.scatter("somebody was here", "grown:campfire", open_, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 3, 14 }, { 5, 3 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 13 } });
          m.scatter("lanterns", "grown:cave lantern", open_, { { 0, .5f }, { 1, 57 }, { 2, 0 }, { 3, 20 }, { 5, 1 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 13, 0 }, { 14, 14 } });
          m.scatter("old bones", "grown:old bones", open_, { { 0, .4f }, { 1, 100 }, { 2, 0 }, { 3, 16 }, { 5, 2 }, { 6, .8f }, { 7, 1.1f }, { 9, 1 }, { 14, 15 } });
          rockWork(m, open_, edge, 0x86745c, 100, 1);
          bits(m, "flowstone falls", "flowstone fall", edge, ON_WALL, .7f, 9, .2f, .5f, 1.5f, .04f, 0, 110);
          bits(m, "curtains on the walls", "stone curtain", -1, ON_WALL, .45f, 6, .5f, .4f, 1.1f, .3f, 0, 111);
          bits(m, "popcorn", "cave popcorn", -1, ON_WALL, .6f, 2.5f, .7f, .6f, 1.8f, .02f, 1, 112);
          bits(m, "twisted straws", "helictites", -1, ON_WALL, .4f, 3.5f, .8f, .6f, 1.6f, .02f, 1, 113);
          bits(m, "stone flowers", "gypsum flowers", -1, ON_WALL, .35f, 4, .9f, .5f, 1.3f, .02f, 1, 114);
          bits(m, "broken stalactites", "broken stalactites", open_, ON_GROUND, .55f, 7, .4f, .4f, 1.3f, .02f, 1, 115);
          bits(m, "small stalagmites", "stalagmites", -1, ON_GROUND, .5f, 4, .7f, .15f, .5f, .04f, 0, 116);
          bits(m, "small stalactites", "stalactites", -1, ON_ROOF, .55f, 3.5f, .6f, .2f, .7f, 0, 0, 117);
          bits(m, "cave pearls", "cave pearls", open_, ON_GROUND, .4f, 9, .8f, .6f, 1.5f, .02f, .9f, 118);
          bits(m, "clay", "clay mound", open_, ON_GROUND, .5f, 12, .4f, .5f, 1.4f, .02f, .8f, 119);
          bits(m, "pale mushrooms", "little cave mushrooms", open_, ON_GROUND, .4f, 6, .9f, .4f, 1.1f, .02f, .5f, 120);
          bits(m, "hands on the wall", "red hands", edge, ON_WALL, .6f, 24, 0, .7f, 1.2f, .04f, 0, 121);
          bits(m, "candles", "candle niche", edge, ON_WALL, .5f, 26, 0, .7f, 1.1f, .06f, 0, 122);
          bits(m, "egg sacs", "egg sacs", -1, ON_WALL, .4f, 14, .9f, .5f, 1.2f, .02f, 1, 123);
          lives(m, "bats", LI_BATS, open_, 7, 1, .7f, 1, 0xffffff);
          lives(m, "it drips", LI_DRIPS, open_, 40, 1, .5f, 1, 0xffffff);
          lives(m, "dust", LI_SPECKS, -1, 12, 1, .5f, 1, 0xd8ccb8);
      } },
    { "the crystal cave", SKY_NONE,
      [](Mk& m) {
          int wall = caveWall(m, .48f, 64, 4), h = caveFloor(m, wall, -5, 5, 11), open_ = m.node(N_CHANGE, "open floor", {}, wall), edge = m.node(N_BAND, "along the walls", { { 0, .06f }, { 1, .4f }, { 2, .06f } }, wall);
          sea(m, h, 0x4c4660, -2.4f, 0x3078c0, 34, 60);
          m.paint("floor", -1, 0x4f4a66, 0x6a5c7c, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 32 }, { 2, 48 } }, h), 0x3c3850, 0x564a6c, 5);
          rockLook(m, caveRoof(m, wall, 12, 27, 32, -1, 0x453f5a, 0x5c4c74, { .85f, .7f, .3f, .5f, 8 }), { 2, 1, .45f, 0x60a8f0, 0, .55f });
          rockWork(m, open_, edge, 0x544c6c, 100, 1);
          m.scatter("giant crystals", "grown:giant selenite", open_, { { 0, .6f }, { 1, 37 }, { 2, .2f }, { 3, 40 }, { 4, 0 }, { 5, 4 }, { 6, .6f }, { 7, 1.5f }, { 9, .5f }, { 14, 2 } });
          m.scatter("giant crystals above", "grown:giant selenite", open_, { { 0, .5f }, { 1, 43 }, { 2, .2f }, { 3, 60 }, { 4, 0 }, { 5, 3 }, { 6, .5f }, { 7, 1.1f }, { 14, 3 }, { 16, 1 } });
          m.scatter("blue crystals", "grown:cave crystals", edge, { { 0, .7f }, { 1, 11 }, { 2, .4f }, { 3, 60 }, { 4, 0 }, { 5, 1 }, { 6, .5f }, { 7, 1.6f }, { 9, .8f }, { 14, 4 } });
          m.scatter("pink crystals", "grown:cave crystals", -1, { { 0, .4f }, { 1, 14 }, { 2, .7f }, { 3, 60 }, { 4, 0 }, { 5, 1 }, { 6, .4f }, { 7, 1.3f }, { 9, .8f }, { 10, 1 }, { 11, .45f }, { 12, .85f }, { 14, 5 } });
          m.scatter("crystals above", "grown:cave crystals", -1, { { 0, .5f }, { 1, 13 }, { 2, .5f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .4f }, { 7, 1.2f }, { 14, 6 }, { 16, 1 } });
          m.scatter("geodes", "grown:open geode", open_, { { 0, .5f }, { 1, 26 }, { 2, .3f }, { 3, 30 }, { 5, 2 }, { 6, .7f }, { 7, 2 }, { 9, .5f }, { 14, 7 } });
          m.scatter("blue geodes", "grown:blue geode", open_, { { 0, .4f }, { 1, 30 }, { 2, .3f }, { 3, 30 }, { 5, 2 }, { 6, .7f }, { 7, 1.8f }, { 9, .5f }, { 14, 8 } });
          m.scatter("soda straws", "grown:soda straws", -1, { { 0, .5f }, { 1, 9 }, { 2, .7f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .7f }, { 7, 1.5f }, { 10, .85f }, { 11, .85f }, { 12, 1 }, { 14, 9 }, { 16, 1 } });
          bits(m, "crystals out of the walls", "cave crystals", -1, ON_WALL, .6f, 4, .6f, .35f, 1.4f, .02f, 1, 110);
          bits(m, "pink ones", "cave crystals", -1, ON_WALL, .5f, 5, .8f, .3f, 1.1f, .02f, 1, 111, V(1, .45f, .85f));
          bits(m, "clear ones", "giant selenite", -1, ON_WALL, .4f, 11, .4f, .2f, .6f, .02f, 1, 112);
          bits(m, "small crystals", "cave crystals", -1, ON_GROUND, .6f, 4, .7f, .15f, .5f, .02f, .9f, 113);
          bits(m, "geodes in the walls", "blue geode", -1, ON_WALL, .5f, 8, .5f, .5f, 1.5f, .4f, 0, 114);
          bits(m, "purple geodes", "open geode", -1, ON_WALL, .5f, 8, .5f, .5f, 1.5f, .4f, 0, 115);
          bits(m, "glowing popcorn", "glowing popcorn", -1, ON_WALL, .5f, 4, .8f, .6f, 1.6f, .02f, 1, 116);
          bits(m, "stone flowers", "gypsum flowers", -1, ON_WALL, .45f, 3.5f, .8f, .6f, 1.7f, .02f, 1, 117);
          bits(m, "twisted straws", "helictites", -1, ON_WALL, .45f, 3.5f, .7f, .6f, 1.8f, .02f, 1, 118);
          bits(m, "pearls", "cave pearls", open_, ON_GROUND, .5f, 9, .7f, .6f, 1.6f, .02f, .9f, 119);
          bits(m, "glowing mushrooms", "little glowing mushrooms", open_, ON_GROUND, .45f, 6, .9f, .5f, 1.4f, .02f, .5f, 120);
          lives(m, "sparks", LI_GLOW, open_, 16, 1, .5f, .6f, 0x90c8ff);
          lives(m, "it drips", LI_DRIPS, open_, 20, 1, .5f, 1, 0xffffff);
          lives(m, "dust", LI_SPECKS, -1, 10, 1, .5f, 1, 0xb8b8e0);
      } },
    { "a forest under the holes", SKY_SHAFT,
      [](Mk& m) {
          int wall = caveWall(m, .42f, 128, 7), h = caveFloor(m, wall, -5, 7, 14), open_ = m.node(N_CHANGE, "open floor", {}, wall);
          int fell = m.node(N_WARP, "ragged", { { 0, 10 }, { 1, 32 } }, m.node(N_STAMPS, "where the roof fell in", { { 0, 3 }, { 1, 170 }, { 2, .85f }, { 3, 19 }, { 4, 34 }, { 5, .6f }, { 6, 1 }, { 7, 0 }, { 8, 3 } }));
          int hole = m.node(N_MATH, "not in the rock", { { 0, 2 } }, fell, open_), lit = m.node(N_SMOOTH, "where light gets to", { { 0, 22 } }, hole), green = m.node(N_LEVELS, "green", { { 0, .08f }, { 1, .45f } }, lit), dark_ = m.node(N_MATH, "dark floor", { { 0, 1 } }, open_, green);
          sea(m, h, 0x6c6450, -2.2f, 0x2c8878, 34, 60);
          m.paint("floor", -1, 0x776c58, 0x5c5546, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 34 }, { 2, 50 } }, h), 0x75695a, 0x5c5a48, 5);
          m.paint("moss", green, 0x44702c, 0x6c8c3a, 6, .35f);
          int edge = m.node(N_BAND, "along the walls", { { 0, .06f }, { 1, .4f }, { 2, .06f } }, wall);
          rockLook(m, caveRoof(m, wall, 25, 42, 44, hole, 0x7c705e, 0x5c6248, { .60f, .85f, .75f, .6f, 9 }), { 0, 1, .12f, 0xe0d8c0, .55f, 0 });
          m.scatter("trees under the holes", "grown:oak", hole, { { 0, .7f }, { 1, 14 }, { 2, 0 }, { 3, 40 }, { 5, 3 }, { 6, .5f }, { 7, 1 }, { 14, 2 } });
          m.scatter("tree ferns", "grown:tree fern", green, { { 0, .7f }, { 1, 9 }, { 2, .3f }, { 3, 45 }, { 5, 1 }, { 6, .7f }, { 7, 1.5f }, { 14, 3 } });
          m.scatter("big leaves", "grown:big leaves", green, { { 0, .7f }, { 1, 4.5f }, { 2, .3f }, { 3, 45 }, { 5, 0 }, { 6, .6f }, { 7, 1.4f }, { 14, 4 } });
          m.scatter("ferns", "grown:forest fern", green, { { 0, .8f }, { 1, 3 }, { 2, .2f }, { 3, 50 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 14, 5 } });
          m.scatter("roots", "grown:hanging roots", green, { { 0, .8f }, { 1, 6.5f }, { 2, .2f }, { 3, 50 }, { 4, 0 }, { 5, 0 }, { 6, .8f }, { 7, 2.4f }, { 14, 6 }, { 16, 1 } });
          m.scatter("stalactites", "grown:great stalactite", dark_, { { 0, .6f }, { 1, 19 }, { 2, .4f }, { 3, 40 }, { 4, 0 }, { 5, 2 }, { 6, .6f }, { 7, 1.4f }, { 14, 7 }, { 16, 1 } });
          m.scatter("small stalactites", "grown:stalactites", dark_, { { 0, .5f }, { 1, 9 }, { 2, .5f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .6f }, { 7, 1.6f }, { 14, 8 }, { 16, 1 } });
          m.scatter("columns", "grown:dripstone column", dark_, { { 0, .5f }, { 1, 43 }, { 2, .3f }, { 3, 40 }, { 4, 0 }, { 5, 3 }, { 6, 1 }, { 7, 1.8f }, { 8, .15f }, { 14, 9 }, { 16, 2 } });
          m.scatter("stalagmites", "grown:stalagmites", dark_, { { 0, .5f }, { 1, 11 }, { 2, .6f }, { 3, 45 }, { 5, 1 }, { 6, .6f }, { 7, 1.4f }, { 14, 10 } });
          m.scatter("mossy boulders", "grown:mossy boulder", hole, { { 0, .5f }, { 1, 11 }, { 2, .2f }, { 3, 60 }, { 4, 0 }, { 5, 1 }, { 6, .4f }, { 7, 1.4f }, { 9, .6f }, { 14, 11 } });
          m.g.n[plantsAt(m, "hanging ivy", green, .7f, 7, .2f, .8f, 2.6f, 15)].v[16] = ON_ROOF;
          m.g.n[plantsAt(m, "morning glories", green, .4f, 13, .4f, .8f, 2, 16)].v[16] = ON_ROOF;
          plantsAt(m, "monstera", green, .5f, 6, .3f, .7f, 1.4f, 17);
          plantsAt(m, "orchid", green, .5f, 5, .6f, .9f, 1.6f, 18);
          plantsAt(m, "moss cushions", green, .6f, 5, .3f, .8f, 2, 19);
          m.scatter("an old god", "grown:stone idol", green, { { 0, .5f }, { 1, 100 }, { 2, 0 }, { 3, 16 }, { 5, 3 }, { 6, 1 }, { 7, 1.6f }, { 14, 12 } });
          m.scatter("arches", "grown:natural arch", dark_, { { 0, .5f }, { 1, 110 }, { 2, 0 }, { 3, 20 }, { 5, 5 }, { 6, .9f }, { 7, 1.3f }, { 8, .15f }, { 14, 13 } });
          m.scatter("glow worms", "grown:glow worms", dark_, { { 0, .5f }, { 1, 14 }, { 2, .7f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .8f }, { 7, 1.6f }, { 14, 14 }, { 16, 1 } });
          rockWork(m, dark_, edge, 0x776c58, 100, 1.4f);
          bits(m, "flowstone falls", "flowstone fall", edge, ON_WALL, .6f, 11, .2f, .8f, 2.2f, .04f, 0, 110);
          bits(m, "roots down the walls", "roots on the wall", lit, ON_WALL, .8f, 3.5f, .3f, .6f, 2.2f, .02f, 0, 111);
          bits(m, "ivy on the walls", "hanging ivy", lit, ON_WALL, .8f, 3.5f, .3f, .7f, 2.2f, .05f, 0, 112);
          bits(m, "ferns on the walls", "forest fern", lit, ON_WALL, .8f, 2.5f, .3f, .6f, 1.4f, .05f, .6f, 113);
          bits(m, "moss on the walls", "moss cushions", lit, ON_WALL, .8f, 2, .3f, .5f, 1.6f, .05f, 1, 114);
          bits(m, "shelf fungi", "shelf fungus", -1, ON_WALL, .5f, 4, .7f, .6f, 1.8f, .03f, 0, 115);
          bits(m, "glowing fungi", "glowing shelf fungus", dark_, ON_WALL, .5f, 5, .8f, .6f, 1.8f, .03f, 0, 116);
          bits(m, "glowing mushrooms", "little glowing mushrooms", dark_, ON_GROUND, .5f, 5, .8f, .6f, 1.7f, .02f, .5f, 117);
          bits(m, "pale mushrooms", "little cave mushrooms", green, ON_GROUND, .5f, 5, .6f, .5f, 1.5f, .02f, .5f, 118);
          bits(m, "popcorn", "cave popcorn", dark_, ON_WALL, .5f, 3.5f, .7f, .7f, 2, .02f, 1, 119);
          bits(m, "small stalagmites", "stalagmites", dark_, ON_GROUND, .5f, 5, .7f, .2f, .6f, .04f, 0, 120);
          bits(m, "small moss", "moss cushions", lit, ON_GROUND, .6f, 3, .4f, .5f, 1.6f, .03f, .8f, 121);
          lives(m, "bats", LI_BATS, open_, 6, 1, .75f, 1, 0xffffff);
          lives(m, "fireflies", LI_GLOW, green, 16, 1, .2f, 1, 0xd8f080);
          lives(m, "it drips", LI_DRIPS, open_, 20, 1, .5f, 1, 0xffffff);
          lives(m, "dust in the light", LI_SPECKS, -1, 24, 1, .5f, 1, 0xfff4d8);
      } },
    { "the lava tubes", SKY_NONE,
      [](Mk& m) {
          int a = m.node(N_PATH, "a tube", { { 0, 0 }, { 2, 30 }, { 3, 26 }, { 4, 70 }, { 5, 256 }, { 6, 3 } }), b = m.node(N_PATH, "one across", { { 0, 1 }, { 2, 24 }, { 3, 24 }, { 4, 60 }, { 5, 256 }, { 6, 8 } }), room = m.node(N_STAMPS, "halls", { { 0, 0 }, { 1, 170 }, { 2, .8f }, { 3, 34 }, { 4, 58 }, { 6, 1.2f }, { 7, .2f }, { 8, 5 } });
          int open_ = m.node(N_WARP, "rough walls", { { 0, 7 }, { 1, 32 } }, m.node(N_MATH, "all that is open", { { 0, 4 } }, m.node(N_MATH, "both tubes", { { 0, 4 } }, a, b), room)), wall = m.node(N_LEVELS, "rock", { { 0, .1f }, { 1, .8f }, { 2, 1 }, { 3, 0 } }, open_);
          int stream = m.node(N_LEVELS, "the bed of the lava", { { 0, .55f }, { 1, 1 }, { 2, 0 }, { 3, 6 } }, m.node(N_PATH, "a stream", { { 0, 0 }, { 2, 8 }, { 3, 18 }, { 4, 70 }, { 5, 256 }, { 6, 3 } }));
          int h = m.node(N_MATH, "dug by the lava", { { 0, 1 } }, caveFloor(m, wall, -2, 3, 14), stream), floor_ = m.node(N_CHANGE, "open floor", {}, wall);
          m.world(h, 0x342e2c, -1.8f, 0xff5414, true);
          int crack = m.node(N_CELLS, "cooling", { { 0, 1 }, { 1, 13 } });
          m.paint("crust", -1, 0x2c2726, 0x4a413e, 2, 0, crack);
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 32 }, { 2, 48 } }, h), 0x3c3230, 0x54403a, 5);
          m.paint("hot by the lava", m.node(N_BAND, "near the lava", { { 0, -300 }, { 1, -1.2f }, { 2, 1 } }, h), 0xd84c18, 0x5c2818, 8, .3f);
          int edge = m.node(N_BAND, "along the walls", { { 0, .06f }, { 1, .45f }, { 2, .06f } }, wall);
          rockLook(m, caveRoof(m, wall, 13, 22, 30, -1, 0x4a3e3a, 0x64504a, { .78f, .95f, .4f, .25f, 8 }), { 1, 1.1f, .38f, 0xff6a1c, 0, .9f });
          rockWork(m, floor_, edge, 0x4c403c, 100, 1);
          bits(m, "lava columns", "lava columns", edge, ON_GROUND, .6f, 6, .3f, .6f, 1.8f, .06f, .2f, 110, V(1.0f, .95f, .92f));
          bits(m, "broken crust", "broken lava crust", floor_, ON_GROUND, .6f, 5, .3f, .5f, 1.4f, .04f, .9f, 111);
          bits(m, "hot crust", "hot lava crust", m.node(N_BAND, "close to the lava", { { 0, -1.7f }, { 1, .1f }, { 2, .5f } }, h), ON_GROUND, .8f, 4, .2f, .5f, 1.3f, .06f, .9f, 112);
          bits(m, "drips on the walls", "lava drips", -1, ON_WALL, .5f, 4, .4f, .6f, 1.8f, .3f, 0, 113);
          bits(m, "burnt stumps", "stalagmites", -1, ON_GROUND, .5f, 5, .6f, .2f, .9f, .04f, 0, 114, V(.42f, .37f, .36f));
          bits(m, "burnt teeth", "stalactites", -1, ON_ROOF, .6f, 3.5f, .5f, .2f, .8f, 0, 0, 115, V(.42f, .37f, .36f));
          bits(m, "skulls", "heap of skulls", floor_, ON_GROUND, .4f, 40, 0, .7f, 1.2f, .02f, .8f, 116);
          m.scatter("lava drips", "grown:lava drips", floor_, { { 0, .6f }, { 1, 7 }, { 2, .5f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .6f }, { 7, 1.6f }, { 14, 2 }, { 16, 1 } });
          m.scatter("burnt stalactites", "grown:great stalactite", floor_, { { 0, .5f }, { 1, 17 }, { 2, .3f }, { 3, 40 }, { 4, 0 }, { 5, 2 }, { 6, .3f }, { 7, .8f }, { 10, .42f }, { 11, .36f }, { 12, .36f }, { 14, 3 }, { 16, 1 } });
          m.scatter("columns", "grown:dripstone column", floor_, { { 0, .5f }, { 1, 37 }, { 2, .3f }, { 3, 40 }, { 5, 3 }, { 6, .9f }, { 7, 1.6f }, { 8, .15f }, { 10, .42f }, { 11, .36f }, { 12, .36f }, { 14, 4 }, { 16, 2 } });
          m.scatter("boulders", "grown:chipped granite", floor_, { { 0, .5f }, { 1, 11 }, { 2, .4f }, { 3, 50 }, { 5, 1 }, { 6, .2f }, { 7, .9f }, { 9, .6f }, { 10, .4f }, { 11, .36f }, { 12, .36f }, { 14, 5 } });
          m.scatter("somebody big died here", "grown:giant skull", floor_, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 3, 18 }, { 5, 3 }, { 6, .8f }, { 7, 1.3f }, { 8, .15f }, { 14, 6 } });
          m.scatter("bones", "grown:old bones", floor_, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 18 }, { 5, 2 }, { 6, .8f }, { 7, 1.2f }, { 9, 1 }, { 14, 7 } });
          lives(m, "embers", LI_GLOW, floor_, 24, 1, .3f, 1.6f, 0xff7c28);
          lives(m, "ash", LI_SPECKS, -1, 20, 1, .5f, 1, 0xc88c70);
      } },
    { "the flooded cave", SKY_SHAFT,
      [](Mk& m) {
          int wall = caveWall(m, .43f, 102, 9), h = caveFloor(m, wall, -21, -5, 26), open_ = m.node(N_CHANGE, "open", {}, wall);
          int hole = m.node(N_MATH, "not in the rock", { { 0, 2 } }, m.node(N_WARP, "ragged", { { 0, 8 }, { 1, 32 } }, m.node(N_STAMPS, "where the roof fell in", { { 0, 3 }, { 1, 170 }, { 2, .9f }, { 3, 15 }, { 4, 28 }, { 5, .6f }, { 6, 1 }, { 7, 0 }, { 8, 2 } })), open_), lit = m.node(N_LEVELS, "where light gets to", { { 0, .08f }, { 1, .5f } }, m.node(N_SMOOTH, "spread out", { { 0, 24 } }, hole));
          sea(m, h, 0x8c8468, 0, 0x1c98a8, 58, 70);
          m.paint("silt", -1, 0xa89c7c, 0x7c745c, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 34 }, { 2, 50 } }, h), 0x9c907c, 0x746c5c, 5);
          m.paint("green where it is light", lit, 0x5c7c48, 0x7c8c54, 6, .5f);
          int edge = m.node(N_BAND, "along the walls", { { 0, .06f }, { 1, .45f }, { 2, .06f } }, wall);
          rockLook(m, caveRoof(m, wall, 3, 15, 40, hole, 0x9c907c, 0x6c6c58, { .7f, .9f, .4f, .8f, 10 }), { 0, 1, .15f, 0xf0e8d4, .30f, 0 });
          m.scatter("columns", "grown:dripstone column", open_, { { 0, .6f }, { 1, 26 }, { 2, .4f }, { 3, 40 }, { 4, 0 }, { 5, 3 }, { 6, 1 }, { 7, 1.8f }, { 8, .15f }, { 14, 2 }, { 16, 2 } });
          m.scatter("great stalactites", "grown:great stalactite", open_, { { 0, .6f }, { 1, 17 }, { 2, .3f }, { 3, 40 }, { 4, 0 }, { 5, 2 }, { 6, .7f }, { 7, 1.7f }, { 14, 3 }, { 16, 1 } });
          m.scatter("stalactites", "grown:stalactites", -1, { { 0, .6f }, { 1, 9 }, { 2, .5f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .7f }, { 7, 1.8f }, { 14, 4 }, { 16, 1 } });
          m.scatter("roots", "grown:hanging roots", lit, { { 0, .8f }, { 1, 7 }, { 2, .2f }, { 3, 50 }, { 4, 0 }, { 5, 0 }, { 6, 1 }, { 7, 3 }, { 14, 5 }, { 16, 1 } });
          m.scatter("stalagmites", "grown:great stalagmite", open_, { { 0, .5f }, { 1, 17 }, { 2, .4f }, { 3, 40 }, { 4, 0 }, { 5, 2 }, { 6, .5f }, { 7, 1.2f }, { 14, 6 } });
          m.scatter("weed in the light", "grown:seagrass", lit, { { 0, .7f }, { 1, 3 }, { 2, .5f }, { 3, 40 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 2 }, { 14, 7 } });
          m.scatter("what they threw in", "grown:amphoras", hole, { { 0, .5f }, { 1, 30 }, { 2, 0 }, { 3, 30 }, { 4, 2 }, { 5, 2 }, { 6, .8f }, { 7, 1.2f }, { 9, 1 }, { 14, 8 } });
          m.scatter("whom they threw in", "grown:old bones", open_, { { 0, .4f }, { 1, 74 }, { 2, 0 }, { 3, 30 }, { 4, 2 }, { 5, 2 }, { 6, .8f }, { 7, 1 }, { 9, 1 }, { 14, 9 } });
          m.scatter("olms", "grown:olm", open_, { { 0, .5f }, { 1, 17 }, { 2, .5f }, { 3, 25 }, { 4, 2 }, { 5, 0 }, { 6, .9f }, { 7, 1.4f }, { 8, -.1f }, { 14, 10 } });
          m.scatter("glow worms", "grown:glow worms", m.node(N_CHANGE, "where no light gets to", {}, lit), { { 0, .5f }, { 1, 16 }, { 2, .7f }, { 3, 40 }, { 4, 0 }, { 5, 0 }, { 6, .8f }, { 7, 1.6f }, { 14, 11 }, { 16, 1 } });
          rockWork(m, open_, edge, 0x9c907c, 100, 1.2f);
          for (int i = (int)m.g.n.size() - 4; i < (int)m.g.n.size(); i++) m.g.n[i].v[4] = 0; // down there too
          bits(m, "flowstone falls", "flowstone fall", -1, ON_WALL, .6f, 8, .3f, .6f, 1.8f, .04f, 0, 110);
          bits(m, "curtains on the walls", "stone curtain", -1, ON_WALL, .5f, 6, .4f, .5f, 1.3f, .3f, 0, 111);
          bits(m, "popcorn", "cave popcorn", -1, ON_WALL, .6f, 3, .7f, .7f, 2, .02f, 1, 112);
          bits(m, "twisted straws", "helictites", -1, ON_WALL, .4f, 4, .8f, .7f, 1.8f, .02f, 1, 113);
          bits(m, "roots down the walls", "roots on the wall", lit, ON_WALL, .8f, 4, .3f, .8f, 2.4f, .02f, 0, 114);
          bits(m, "small stalactites", "stalactites", -1, ON_ROOF, .6f, 4, .5f, .25f, .9f, 0, 0, 115);
          m.g.n[bits(m, "small stalagmites", "stalagmites", -1, ON_GROUND, .5f, 4.5f, .6f, .25f, .9f, .04f, 0, 116)].v[4] = 0;
          m.g.n[bits(m, "broken stalactites", "broken stalactites", open_, ON_GROUND, .5f, 7, .4f, .6f, 1.6f, .02f, 1, 117)].v[4] = 0;
          m.g.n[bits(m, "skulls", "heap of skulls", hole, ON_GROUND, .6f, 21, 0, .8f, 1.3f, .02f, .8f, 118)].v[4] = 0;
          lives(m, "small fish", LI_SHOAL, open_, 14, 1, .6f, .7f, 0xffffff);
          lives(m, "bubbles", LI_BUBBLES, open_, 8, 1, .5f, 1, 0xffffff);
          lives(m, "what drifts in it", LI_SPECKS, -1, 20, 1, .5f, .6f, 0xd8f0ec);
          lives(m, "it drips", LI_DRIPS, open_, 14, 1, .5f, 1, 0xffffff);
      } },
    { "the old mine", SKY_NONE,
      [](Mk& m) {
          int a = m.node(N_PATH, "the main gallery", { { 0, 0 }, { 2, 7 }, { 3, 6 }, { 4, 22 }, { 5, 256 }, { 6, 2 } }), b = m.node(N_PATH, "side galleries", { { 0, 1 }, { 1, 3 }, { 2, 6 }, { 3, 6 }, { 4, 20 }, { 5, 256 }, { 6, 5 } }), more = m.node(N_PATH, "more of them", { { 0, 0 }, { 1, 2 }, { 2, 6 }, { 3, 6 }, { 4, 26 }, { 5, 256 }, { 6, 7 } });
          int ways = m.node(N_MATH, "all galleries", { { 0, 4 } }, m.node(N_MATH, "two of them", { { 0, 4 } }, a, b), more), hall = m.node(N_LEVELS, "worked out", { { 0, .1f }, { 1, .6f } }, m.node(N_WARP, "ragged", { { 0, 6 }, { 1, 24 } }, m.node(N_STAMPS, "halls", { { 0, 0 }, { 1, 128 }, { 2, .8f }, { 3, 18 }, { 4, 34 }, { 6, 1.3f }, { 7, .2f }, { 8, 4 } })));
          int open_ = m.node(N_MATH, "all that is dug out", { { 0, 4 } }, ways, hall), wall = m.node(N_LEVELS, "rock", { { 0, .1f }, { 1, .85f }, { 2, 1 }, { 3, 0 } }, open_), floor_ = m.node(N_LEVELS, "open floor", { { 0, .75f }, { 1, .95f } }, open_), inHall = m.node(N_MATH, "floor of the halls", { { 0, 2 } }, floor_, hall), track = m.node(N_MATH, "only the galleries", { { 0, 1 } }, floor_, hall);
          int h = caveFloor(m, wall, -.8f, .8f, 6);
          m.world(h, 0x6c5a48);
          m.paint("trodden floor", -1, 0x75624c, 0x5c4e40, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 32 }, { 7, 5 } }));
          m.paint("walls", m.node(N_SLOPE, "walls", { { 1, 30 }, { 2, 46 } }, h), 0x6a5a4c, 0x84705a, 5);
          int vault = m.node(N_MATH, "higher in the halls", {}, m.node(N_NOISE, "low roof", { { 1, 43 }, { 2, 4 }, { 5, 4.2f }, { 6, 5.6f }, { 7, 11 } }), m.node(N_LEVELS, "halls", { { 0, 0 }, { 1, 1 }, { 3, 10 } }, hall));
          int rf = m.node(N_ROOF, "the roof", { { 9, .92f }, { 10, 1 }, { 11, .5f }, { 12, .25f } }, m.node(N_MATH, "comes down at the walls", { { 0, 1 } }, vault, m.node(N_LEVELS, "how far down", { { 0, .15f }, { 1, .8f }, { 3, 16 } }, wall)));
          m.color(rf, 2, 0x6a5a4a);
          m.color(rf, 5, 0x84705a);
          rockLook(m, rf, { 3, 1, .34f, 0xe8b040, .05f, .10f });
          int foot = m.node(N_BAND, "along the walls", { { 0, .04f }, { 1, .55f }, { 2, .05f } }, wall);
          m.roads("rails", "grown:railway", track, { { 0, 6 }, { 1, .4f }, { 2, 1 }, { 3, 1 }, { 4, 3 } });
          m.g.n.back().off = true; // the look of a real railway is too wide in here: the short track lies about instead
          m.scatter("props", "grown:mine support", track, { { 0, .9f }, { 1, 8 }, { 2, 0 }, { 3, 20 }, { 5, 3 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .2f }, { 14, 2 } });
          m.scatter("track", "grown:mine track", floor_, { { 0, .7f }, { 1, 9 }, { 2, .2f }, { 3, 14 }, { 5, 2 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 3 } });
          m.scatter("carts", "grown:minecart", floor_, { { 0, .6f }, { 1, 24 }, { 2, 0 }, { 3, 14 }, { 5, 1.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 4 } });
          m.scatter("carts of gold", "grown:minecart of gold", inHall, { { 0, .6f }, { 1, 26 }, { 2, 0 }, { 3, 14 }, { 5, 1.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 5 } });
          m.scatter("gold", "grown:gold vein", m.node(N_BAND, "along the walls", { { 0, .05f }, { 1, .6f }, { 2, .06f } }, wall), { { 0, .7f }, { 1, 14 }, { 2, .4f }, { 3, 70 }, { 5, 1 }, { 6, .6f }, { 7, 1.5f }, { 8, .2f }, { 9, .7f }, { 14, 6 } });
          m.scatter("hanging lamps", "grown:hanging lamp", floor_, { { 0, .8f }, { 1, 17 }, { 2, 0 }, { 3, 40 }, { 5, 0 }, { 6, .8f }, { 7, 1.2f }, { 8, 0 }, { 13, 0 }, { 14, 7 }, { 16, 1 } });
          m.scatter("lanterns", "grown:cave lantern", floor_, { { 0, .6f }, { 1, 24 }, { 2, 0 }, { 3, 16 }, { 5, .5f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 8 } });
          m.scatter("tools", "grown:pickaxe and shovel", floor_, { { 0, .5f }, { 1, 19 }, { 2, 0 }, { 3, 16 }, { 5, .5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 14, 9 } });
          m.scatter("dynamite", "grown:dynamite", inHall, { { 0, .6f }, { 1, 17 }, { 2, 0 }, { 3, 16 }, { 5, .5f }, { 6, 1 }, { 7, 1.3f }, { 8, 0 }, { 14, 10 } });
          m.scatter("crates", "mesh:crates", inHall, { { 0, .5f }, { 1, 15 }, { 2, .5f }, { 3, 12 }, { 5, 1.5f }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 14, 11 } });
          m.scatter("cobwebs", "grown:cobweb", floor_, { { 0, .5f }, { 1, 9 }, { 2, .4f }, { 3, 50 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 14, 12 }, { 16, 1 } });
          m.scatter("spiders", "grown:cave spider", floor_, { { 0, .5f }, { 1, 21 }, { 2, .4f }, { 3, 30 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 8, 0 }, { 9, 1 }, { 14, 13 } });
          m.scatter("ladders", "grown:wooden ladder", inHall, { { 0, .4f }, { 1, 26 }, { 2, 0 }, { 3, 14 }, { 5, 1 }, { 6, 1 }, { 7, 1.4f }, { 8, 0 }, { 14, 14 } });
          rockWork(m, inHall, foot, 0x75624c, 100, .5f);
          bits(m, "boards against the wall", "wall of boards", -1, ON_WALL, .6f, 6, .4f, .7f, 1.1f, .02f, 0, 110);
          bits(m, "pipes and lamps", "pipes and cable", -1, ON_WALL, .5f, 7, .4f, .7f, 1.1f, .01f, 0, 111);
          bits(m, "torches", "wall torch", -1, ON_WALL, .5f, 14, 0, .8f, 1.1f, .01f, 0, 112);
          bits(m, "gold in the walls", "gold vein", -1, ON_WALL, .5f, 5, .5f, .3f, 1, .25f, 1, 113);
          bits(m, "chains", "chains on the wall", inHall, ON_WALL, .5f, 13, 0, .8f, 1.2f, 0, 0, 114);
          bits(m, "barrels", "barrels", foot, ON_GROUND, .5f, 13, .4f, .7f, 1, .01f, .6f, 115);
          bits(m, "sacks", "sacks", foot, ON_GROUND, .5f, 14, .4f, .7f, 1, .02f, .7f, 116);
          bits(m, "webs on the walls", "cobweb", -1, ON_WALL, .5f, 6, .4f, .5f, 1.4f, .05f, .6f, 117);
          bits(m, "egg sacs", "egg sacs", -1, ON_WALL, .4f, 9, .8f, .5f, 1.1f, .02f, 1, 118);
          bits(m, "fungi", "shelf fungus", -1, ON_WALL, .45f, 6, .7f, .4f, 1, .03f, 0, 119);
          bits(m, "spoil", "rubble heap", foot, ON_GROUND, .6f, 5, .3f, .3f, .9f, .05f, .8f, 120);
          bits(m, "dripping roof", "soda straws", -1, ON_ROOF, .5f, 5, .7f, .2f, .5f, 0, 0, 121);
          lives(m, "bats", LI_BATS, inHall, 3, 1, .7f, 1, 0xffffff);
          lives(m, "it drips", LI_DRIPS, floor_, 10, 1, .5f, 1, 0xffffff);
          lives(m, "dust", LI_SPECKS, -1, 24, 1, .5f, 1, 0xf0d8b0);
      } },
    // ---- under water
    { "the coral reef", SKY_REEF,
      [](Mk& m) {
          int base = m.node(N_NOISE, "sand", { { 1, 170 }, { 2, 4 }, { 3, .4f }, { 5, -24 }, { 6, -6 }, { 7, 4 } }), heads = m.node(N_WARP, "ragged", { { 0, 12 }, { 1, 40 } }, m.node(N_STAMPS, "the reef", { { 0, 3 }, { 1, 85 }, { 2, .8f }, { 3, 16 }, { 4, 34 }, { 6, 8 }, { 7, .5f }, { 8, 2 } }));
          int h = m.node(N_MATH, "never out of the water", { { 0, 3 }, { 1, -1.5f }, { 2, 3 } }, m.node(N_MATH, "reef on sand", {}, base, m.node(N_MATH, "bumpy", {}, heads, m.node(N_NOISE, "bumps", { { 0, 3 }, { 1, 32 }, { 2, 4 }, { 5, 0 }, { 6, 3 }, { 7, 6 } }))));
          int reef = m.node(N_LEVELS, "on the reef", { { 0, .8f }, { 1, 4 } }, heads), sand = m.node(N_CHANGE, "on the sand", {}, reef);
          sea(m, h, 0xd8c8a0, 0, 0x1890b8, 62, 90);
          m.paint("sand", -1, 0xe4d6b0, 0xcdbd94, 2, .1f, m.node(N_WAVES, "ripples", { { 0, 6 }, { 1, 40 }, { 2, .3f }, { 3, .6f } }));
          m.paint("reef rock", reef, 0x9c8c74, 0x8c6c78, 5, .4f);
          m.scatter("coral heads", "grown:coral heads", reef, { { 0, .85f }, { 1, 5.5f }, { 2, 0 }, { 3, 85 }, { 4, 2 }, { 5, .7f }, { 6, .6f }, { 7, 1.6f }, { 9, .5f }, { 13, .5f }, { 14, 2 } });
          m.scatter("staghorn", "grown:staghorn coral", reef, { { 0, .8f }, { 1, 3 }, { 2, .5f }, { 3, 75 }, { 4, 2 }, { 5, .5f }, { 6, .6f }, { 7, 1.5f }, { 9, .5f }, { 13, .5f }, { 14, 3 } });
          m.scatter("tables", "grown:table coral", reef, { { 0, .6f }, { 1, 5 }, { 2, .4f }, { 3, 60 }, { 4, 2 }, { 5, 1 }, { 6, .7f }, { 7, 1.8f }, { 13, .5f }, { 14, 4 } });
          m.scatter("brain coral", "grown:brain coral", reef, { { 0, .6f }, { 1, 5 }, { 2, .3f }, { 3, 85 }, { 4, 2 }, { 5, 1 }, { 6, .5f }, { 7, 1.6f }, { 9, .6f }, { 13, .5f }, { 14, 5 } });
          m.scatter("leaf coral", "grown:leaf coral", reef, { { 0, .6f }, { 1, 5 }, { 2, .5f }, { 3, 85 }, { 4, 2 }, { 5, 1 }, { 6, .6f }, { 7, 1.5f }, { 13, .5f }, { 14, 6 } });
          m.scatter("sea fans", "grown:sea fan", reef, { { 0, .6f }, { 1, 4.5f }, { 2, .5f }, { 3, 89 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.7f }, { 13, .6f }, { 14, 7 } });
          m.scatter("yellow sea fans", "grown:yellow sea fan", reef, { { 0, .4f }, { 1, 9 }, { 2, .5f }, { 3, 70 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.7f }, { 14, 8 } });
          m.scatter("sponges", "grown:tube sponges", reef, { { 0, .6f }, { 1, 5 }, { 2, .5f }, { 3, 85 }, { 4, 2 }, { 5, 0 }, { 6, .6f }, { 7, 1.5f }, { 13, .6f }, { 14, 9 } });
          m.scatter("barrel sponges", "grown:barrel sponge", reef, { { 0, .5f }, { 1, 15 }, { 2, .2f }, { 3, 40 }, { 4, 2 }, { 5, 1 }, { 6, .7f }, { 7, 1.4f }, { 14, 10 } });
          m.scatter("anemones", "grown:anemone", reef, { { 0, .6f }, { 1, 5 }, { 2, .4f }, { 3, 85 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.4f }, { 9, .6f }, { 13, .5f }, { 14, 11 } });
          m.scatter("soft coral", "grown:soft coral", reef, { { 0, .6f }, { 1, 4 }, { 2, .5f }, { 3, 89 }, { 4, 2 }, { 5, 0 }, { 6, .6f }, { 7, 1.4f }, { 13, .5f }, { 14, 12 } });
          m.scatter("giant clams", "grown:giant clam", -1, { { 0, .4f }, { 1, 19 }, { 2, 0 }, { 3, 30 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.3f }, { 9, 1 }, { 14, 13 } });
          m.scatter("starfish", "grown:handful of starfish", sand, { { 0, .4f }, { 1, 11 }, { 2, .4f }, { 3, 30 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.4f }, { 8, 0 }, { 9, 1 }, { 14, 14 } });
          m.scatter("urchins", "grown:sea urchins", -1, { { 0, .4f }, { 1, 10 }, { 2, .5f }, { 3, 50 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.4f }, { 9, 1 }, { 14, 15 } });
          m.scatter("shells", "grown:sea shells", sand, { { 0, .4f }, { 1, 9 }, { 2, .3f }, { 3, 30 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.3f }, { 8, 0 }, { 9, 1 }, { 14, 16 } });
          m.scatter("seagrass", "grown:seagrass", sand, { { 0, .8f }, { 1, 3 }, { 2, .95f }, { 3, 24 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.4f }, { 14, 17 } });
          m.scatter("a parrotfish", "grown:parrotfish", reef, { { 0, .5f }, { 1, 15 }, { 2, 0 }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 8, 0 }, { 14, 18 }, { 15, 3 } });
          m.scatter("angelfish", "grown:angelfish", reef, { { 0, .5f }, { 1, 14 }, { 2, .2f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.2f }, { 8, 0 }, { 14, 19 }, { 15, 3 } });
          m.scatter("a lionfish", "grown:lionfish", reef, { { 0, .5f }, { 1, 26 }, { 2, 0 }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .9f }, { 7, 1.2f }, { 8, 0 }, { 14, 20 }, { 15, 2 } });
          m.scatter("treasure", "grown:treasure chest", sand, { { 0, .5f }, { 1, 256 }, { 2, 0 }, { 3, 16 }, { 4, 2 }, { 5, 1 }, { 6, 1 }, { 7, 1 }, { 8, .15f }, { 9, 1 }, { 14, 21 } });
          lives(m, "reef fish", LI_REEF, reef, 56, 1.6f, .3f, 1, 0xffffff);
          lives(m, "silver fish", LI_SHOAL, -1, 26, 1.6f, .6f, 1, 0xffffff, 2);
          lives(m, "sharks", LI_SHARK, -1, 7, 1, .6f, 1, 0xffffff, 3);
          lives(m, "turtles", LI_TURTLE, -1, 7, 1, .6f, 1, 0xffffff, 4);
          lives(m, "manta rays", LI_MANTA, sand, 4, 1, .6f, 1, 0xffffff, 5);
          lives(m, "bubbles", LI_BUBBLES, reef, 8, 1, .5f, 1, 0xffffff, 6);
          lives(m, "what drifts in it", LI_SPECKS, -1, 16, 1, .5f, 1, 0xe0f4f0, 7);
      } },
    { "the kelp forest", SKY_REEF,
      [](Mk& m) {
          int h = m.node(N_MATH, "never out of the water", { { 0, 3 }, { 1, -4 }, { 2, 3 } }, m.node(N_MATH, "rocks on the ground", {}, m.node(N_NOISE, "ground", { { 1, 170 }, { 2, 5 }, { 5, -29 }, { 6, -11 }, { 7, 6 } }), m.node(N_NOISE, "rocks", { { 0, 2 }, { 1, 43 }, { 2, 4 }, { 5, -3 }, { 6, 7 }, { 7, 2 } })));
          int rock = m.node(N_SLOPE, "steep", { { 1, 22 }, { 2, 36 } }, h);
          sea(m, h, 0x8c8464, 0, 0x3c8c74, 46, 75);
          m.paint("sand", -1, 0xa89c74, 0x7c7850, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("rock", rock, 0x6c6454, 0x7c5058, 5, .4f);
          m.scatter("kelp", "grown:giant kelp", -1, { { 0, .75f }, { 1, 7 }, { 2, .6f }, { 3, 50 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 14, 2 } });
          m.scatter("young kelp", "grown:young kelp", -1, { { 0, .5f }, { 1, 7 }, { 2, .6f }, { 3, 50 }, { 4, 2 }, { 5, 0 }, { 6, .5f }, { 7, 1.3f }, { 14, 3 } });
          m.scatter("bladder weed", "grown:bladder weed", rock, { { 0, .6f }, { 1, 5 }, { 2, .4f }, { 3, 70 }, { 4, 2 }, { 5, 0 }, { 6, .6f }, { 7, 1.4f }, { 14, 4 } });
          m.scatter("red seaweed", "grown:red seaweed", -1, { { 0, .6f }, { 1, 3.5f }, { 2, .6f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 13, .5f }, { 14, 5 } });
          m.scatter("sea lettuce", "grown:sea lettuce", -1, { { 0, .5f }, { 1, 4 }, { 2, .7f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.5f }, { 14, 6 } });
          m.scatter("boulders", "grown:mossy boulder", -1, { { 0, .5f }, { 1, 17 }, { 2, .4f }, { 3, 60 }, { 4, 2 }, { 5, 1 }, { 6, .4f }, { 7, 1.6f }, { 9, .6f }, { 14, 7 } });
          m.scatter("urchins", "grown:sea urchins", rock, { { 0, .7f }, { 1, 5 }, { 2, .4f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.3f }, { 9, 1 }, { 14, 8 } });
          m.scatter("starfish", "grown:starfish", -1, { { 0, .5f }, { 1, 7 }, { 2, .4f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 8, 0 }, { 9, 1 }, { 13, .6f }, { 14, 9 } });
          m.scatter("crabs", "grown:crab", -1, { { 0, .4f }, { 1, 13 }, { 2, .3f }, { 3, 25 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.4f }, { 8, 0 }, { 9, 1 }, { 14, 10 } });
          m.scatter("lobsters", "grown:lobster", -1, { { 0, .4f }, { 1, 19 }, { 2, .2f }, { 3, 25 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 8, 0 }, { 9, 1 }, { 14, 11 } });
          m.scatter("octopuses", "grown:octopus", -1, { { 0, .5f }, { 1, 43 }, { 2, 0 }, { 3, 25 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 8, 0 }, { 9, 1 }, { 14, 12 } });
          m.scatter("seahorses", "grown:seahorse", -1, { { 0, .5f }, { 1, 12 }, { 2, .5f }, { 3, 40 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.5f }, { 8, 0 }, { 14, 13 }, { 15, 1.5f } });
          m.scatter("a rowing boat", "grown:sunken rowing boat", -1, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 18 }, { 4, 2 }, { 5, 3 }, { 6, 1 }, { 7, 1.2f }, { 9, 1 }, { 14, 14 } });
          lives(m, "silver fish", LI_SHOAL, -1, 36, 1.6f, .5f, 1, 0xf4e4c0);
          lives(m, "sharks", LI_SHARK, -1, 4, 1, .4f, .8f, 0xffffff, 2);
          lives(m, "jellyfish", LI_JELLY, -1, 6, 1, .7f, 1, 0xffffff, 3);
          lives(m, "squid", LI_SQUID, -1, 4, 1, .6f, 1, 0xffffff, 4);
          lives(m, "what drifts in it", LI_SPECKS, -1, 30, 1, .5f, 1, 0xd8e8b8, 5);
      } },
    { "the bottom of the sea", SKY_NONE,
      [](Mk& m) {
          int h = m.node(N_MATH, "all of it", {}, m.node(N_NOISE, "plain", { { 1, 256 }, { 2, 5 }, { 5, -158 }, { 6, -128 }, { 7, 6 } }), m.node(N_MATH, "rifts", { { 0, 2 }, { 1, 16 } }, m.node(N_NOISE, "ridges", { { 0, 2 }, { 1, 85 }, { 2, 5 }, { 5, -.6f }, { 6, 1.2f }, { 7, 3 } })));
          int hot = m.node(N_STAMPS, "where it is hot below", { { 0, 0 }, { 1, 128 }, { 2, .8f }, { 3, 24 }, { 4, 44 }, { 6, 1 }, { 7, .2f }, { 8, 3 } }), cold = m.node(N_CHANGE, "elsewhere", {}, hot);
          sea(m, h, 0x4c4a50, 0, 0x0c3058, 80, 26);
          m.paint("ooze", -1, 0x5c5a60, 0x44424c, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("rock", m.node(N_SLOPE, "steep", { { 1, 26 }, { 2, 42 } }, h), 0x3a3840, 0x504a50, 5);
          m.paint("what the vents leave", hot, 0x7c5030, 0x9c8038, 6, .5f);
          m.scatter("black smokers", "grown:black smoker", hot, { { 0, .8f }, { 1, 15 }, { 2, 0 }, { 3, 40 }, { 4, 2 }, { 5, 3 }, { 6, .6f }, { 7, 1.7f }, { 14, 2 } });
          m.scatter("glowing coral", "grown:glowing coral", cold, { { 0, .5f }, { 1, 9 }, { 2, .7f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .5f }, { 7, 1.6f }, { 9, .5f }, { 14, 3 } });
          m.scatter("glowing sea pens", "grown:glowing sea pens", cold, { { 0, .5f }, { 1, 9 }, { 2, .7f }, { 3, 30 }, { 4, 2 }, { 5, 0 }, { 6, .6f }, { 7, 1.6f }, { 14, 4 } });
          m.scatter("glowing sponges", "grown:tube sponges", cold, { { 0, .4f }, { 1, 14 }, { 2, .5f }, { 3, 50 }, { 4, 2 }, { 5, 0 }, { 6, .6f }, { 7, 1.4f }, { 14, 5 } });
          m.scatter("anglerfish", "grown:anglerfish", -1, { { 0, .5f }, { 1, 30 }, { 2, 0 }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.6f }, { 8, 0 }, { 14, 6 }, { 15, 7 } });
          m.scatter("jellyfish that glow", "grown:deep sea jellyfish", -1, { { 0, .6f }, { 1, 17 }, { 2, .3f }, { 3, 90 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 2 }, { 8, 0 }, { 13, .7f }, { 14, 7 }, { 15, 22 } });
          m.scatter("bones of a whale", "grown:old bones", cold, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 3, 18 }, { 4, 2 }, { 5, 5 }, { 6, 3 }, { 7, 4 }, { 9, 1 }, { 14, 8 } });
          m.scatter("someone looking", "grown:little submarine", -1, { { 0, .6f }, { 1, 170 }, { 2, 0 }, { 3, 40 }, { 4, 2 }, { 5, 3 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 9 }, { 15, 9 } });
          m.scatter("a submarine that never came up", "grown:sunken submarine", cold, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 14 }, { 4, 2 }, { 5, 14 }, { 6, 1 }, { 7, 1 }, { 8, 1 }, { 9, 1 }, { 13, 0 }, { 14, 10 } });
          lives(m, "sparks", LI_GLOW, -1, 34, 1, .2f, .5f, 0x60d0ff);
          lives(m, "squid", LI_SQUID, -1, 6, 1.6f, .15f, 1, 0xf0b0b0, 2);
          lives(m, "bubbles from the vents", LI_BUBBLES, hot, 14, 1.3f, .5f, 1, 0xffffff, 3);
          lives(m, "a whale, diving", LI_WHALE, -1, 1, 1, .3f, 1, 0xffffff, 4);
          lives(m, "it snows down here", LI_SPECKS, -1, 40, 1, .5f, 1, 0xc8d4e0, 5);
          m.g.n[m.scatter("lamps", "grown:diving bell", cold, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 3, 14 }, { 4, 2 }, { 5, 3 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 13, 0 }, { 14, 11 } })].label = "diving bells";
      } },
    { "where the ships lie", SKY_REEF,
      [](Mk& m) {
          int h = m.node(N_MATH, "never out of the water", { { 0, 3 }, { 1, -9 }, { 2, 4 } }, m.node(N_MATH, "dunes on the ground", {}, m.node(N_NOISE, "ground", { { 1, 256 }, { 2, 5 }, { 5, -40 }, { 6, -21 }, { 7, 9 } }), m.node(N_WAVES, "dunes", { { 0, 43 }, { 1, 30 }, { 2, .3f }, { 3, .7f }, { 5, 1.6f } })));
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 12 }, { 2, 24 } }, h);
          sea(m, h, 0xa89c7c, 0, 0x2478a0, 74, 85);
          m.paint("sand", -1, 0xb4a884, 0x908870, 2, .2f, m.node(N_WAVES, "ripples", { { 0, 5 }, { 1, 60 }, { 2, .3f }, { 3, .7f } }));
          m.paint("rock", m.node(N_SLOPE, "steep", { { 1, 24 }, { 2, 38 } }, h), 0x6c6860, 0x7c6464, 5);
          int ships = m.scatter("ships", "grown:shipwreck", l, { { 0, .7f }, { 1, 102 }, { 2, 0 }, { 3, 16 }, { 4, 2 }, { 5, 18 }, { 6, .7f }, { 7, 1.2f }, { 8, .8f }, { 9, .7f }, { 13, .2f }, { 14, 2 } });
          m.scatter("submarines", "grown:sunken submarine", l, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 16 }, { 4, 2 }, { 5, 20 }, { 6, .9f }, { 7, 1.1f }, { 8, 1.2f }, { 9, .8f }, { 13, .1f }, { 14, 3 } });
          m.scatter("airplanes", "grown:sunken airplane", l, { { 0, .6f }, { 1, 128 }, { 2, 0 }, { 3, 16 }, { 4, 2 }, { 5, 9 }, { 6, .9f }, { 7, 1.1f }, { 8, .4f }, { 9, .8f }, { 13, .2f }, { 14, 4 } });
          m.scatter("containers", "grown:sunken container", l, { { 0, .5f }, { 1, 85 }, { 2, .3f }, { 3, 18 }, { 4, 2 }, { 5, 8 }, { 6, .9f }, { 7, 1.1f }, { 8, .3f }, { 9, .8f }, { 13, .3f }, { 14, 5 } });
          int by = m.node(N_NEAR, "around the ships", { { 1, 12 }, { 2, 16 } }, ships);
          m.scatter("cannons", "grown:naval cannon", by, { { 0, .6f }, { 1, 12 }, { 2, 0 }, { 3, 30 }, { 4, 2 }, { 5, 2 }, { 6, .8f }, { 7, 1.1f }, { 9, 1 }, { 14, 6 } });
          m.scatter("treasure", "grown:treasure chest", by, { { 0, .5f }, { 1, 19 }, { 2, 0 }, { 3, 30 }, { 4, 2 }, { 5, 1 }, { 6, .9f }, { 7, 1.2f }, { 9, 1 }, { 14, 7 } });
          m.scatter("amphoras", "grown:amphoras", by, { { 0, .6f }, { 1, 12 }, { 2, .3f }, { 3, 30 }, { 4, 2 }, { 5, 1 }, { 6, .8f }, { 7, 1.2f }, { 9, 1 }, { 14, 8 } });
          m.scatter("anchors", "grown:anchor", l, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 20 }, { 4, 2 }, { 5, 2 }, { 6, .8f }, { 7, 1.4f }, { 9, 1 }, { 14, 9 } });
          m.scatter("mines", "grown:sea mine", l, { { 0, .5f }, { 1, 47 }, { 2, .4f }, { 3, 20 }, { 4, 2 }, { 5, 1 }, { 6, .9f }, { 7, 1.4f }, { 8, 0 }, { 14, 10 } });
          m.scatter("oil drums", "grown:oil drums", l, { { 0, .5f }, { 1, 32 }, { 2, .4f }, { 3, 20 }, { 4, 2 }, { 5, 2 }, { 6, .8f }, { 7, 1.2f }, { 9, 1 }, { 14, 11 } });
          m.scatter("propellers", "grown:lost propeller", l, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 20 }, { 4, 2 }, { 5, 2 }, { 6, .8f }, { 7, 1.4f }, { 8, .2f }, { 14, 12 } });
          m.scatter("helmets", "grown:diving helmet", by, { { 0, .5f }, { 1, 26 }, { 2, 0 }, { 3, 20 }, { 4, 2 }, { 5, 0 }, { 6, 1 }, { 7, 1.2f }, { 9, 1 }, { 14, 13 } });
          m.scatter("coral on the rocks", "grown:coral heads", -1, { { 0, .4f }, { 1, 14 }, { 2, .7f }, { 3, 60 }, { 4, 2 }, { 5, 2 }, { 6, .4f }, { 7, 1.1f }, { 9, .5f }, { 13, .5f }, { 14, 14 } });
          m.scatter("sea fans", "grown:sea fan", by, { { 0, .5f }, { 1, 7 }, { 2, .5f }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.6f }, { 13, .5f }, { 14, 15 } });
          m.scatter("seagrass", "grown:seagrass", l, { { 0, .7f }, { 1, 4 }, { 2, .9f }, { 3, 24 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.4f }, { 14, 16 } });
          m.scatter("morays", "grown:moray eel", by, { { 0, .5f }, { 1, 17 }, { 2, 0 }, { 3, 60 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 8, 0 }, { 14, 17 }, { 15, 2.5f } });
          m.scatter("the great white", "grown:great white shark", -1, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 4, 2 }, { 5, 0 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 14, 18 }, { 15, 14 } });
          m.scatter("the divers' submarine", "grown:little submarine", -1, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 4, 2 }, { 5, 0 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 19 }, { 15, 10 } });
          lives(m, "silver fish", LI_SHOAL, -1, 30, 1.8f, .35f, 1, 0xffffff);
          lives(m, "sharks", LI_SHARK, -1, 9, 1.3f, .4f, 1, 0xffffff, 2);
          lives(m, "tuna", LI_TUNA, -1, 5, 1, .65f, 1, 0xffffff, 3);
          lives(m, "whales", LI_WHALE, -1, 2, 1, .7f, 1, 0xffffff, 4);
          lives(m, "jellyfish", LI_JELLY, -1, 6, 1.2f, .7f, 1, 0xffffff, 5);
          lives(m, "bubbles", LI_BUBBLES, by, 8, 1, .5f, 1, 0xffffff, 6);
          lives(m, "what drifts in it", LI_SPECKS, -1, 24, 1, .5f, 1, 0xd8ecf0, 7);
      } },
    { "the sunken city", SKY_REEF,
      [](Mk& m) {
          int h = m.node(N_MATH, "terraces in the hills", {}, m.node(N_TERRACE, "terraces", { { 0, 5 }, { 1, .9f }, { 2, .7f } }, m.node(N_NOISE, "hills", { { 1, 256 }, { 2, 4 }, { 3, .4f }, { 5, -40 }, { 6, -14 }, { 7, 12 } })), m.node(N_NOISE, "sand on it", { { 1, 43 }, { 2, 3 }, { 5, -.6f }, { 6, .6f }, { 7, 2 } }));
          int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 26 } }, h), town = m.node(N_MATH, "level, in the city", { { 0, 2 } }, l, m.node(N_NOISE, "where the city was", { { 1, 170 }, { 2, 2 }, { 5, -1 }, { 6, 2.4f }, { 7, 6 } })), out = m.node(N_MATH, "outside it", { { 0, 1 } }, l, town);
          sea(m, h, 0xa89c80, 0, 0x208c98, 66, 75);
          m.paint("sand", -1, 0xc0b490, 0xa09878, 2, .2f, m.node(N_WAVES, "ripples", { { 0, 6 }, { 1, 60 }, { 2, .3f }, { 3, .7f } }));
          m.paint("old paving", town, 0xa8a494, 0x7c8c78, 4, .5f);
          m.paint("steps", m.node(N_SLOPE, "steep", { { 1, 26 }, { 2, 42 } }, h), 0x8c8878, 0x6c7c6c, 5);
          m.scatter("the arena", "grown:ruined arena", town, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 16 }, { 4, 2 }, { 5, 26 }, { 6, .8f }, { 7, 1 }, { 8, .4f }, { 10, .8f }, { 11, .95f }, { 12, .9f }, { 13, .1f }, { 14, 2 } });
          m.scatter("temples", "grown:abbey in ruins", town, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 18 }, { 4, 2 }, { 5, 13 }, { 6, .8f }, { 7, 1.2f }, { 8, .3f }, { 10, .8f }, { 11, .95f }, { 12, .9f }, { 14, 3 } });
          m.scatter("columns", "grown:ruined column", town, { { 0, .7f }, { 1, 13 }, { 2, .5f }, { 3, 24 }, { 4, 2 }, { 5, 2 }, { 6, .7f }, { 7, 1.4f }, { 10, .85f }, { 11, .96f }, { 12, .92f }, { 14, 4 } });
          m.scatter("statues", "grown:robed statue", town, { { 0, .5f }, { 1, 26 }, { 2, 0 }, { 3, 20 }, { 4, 2 }, { 5, 2 }, { 6, 1 }, { 7, 2.4f }, { 8, .05f }, { 10, .75f }, { 11, .88f }, { 12, .84f }, { 14, 5 } });
          m.scatter("fallen heads", "grown:fallen head", town, { { 0, .5f }, { 1, 47 }, { 2, 0 }, { 3, 24 }, { 4, 2 }, { 5, 3 }, { 6, 1.5f }, { 7, 4 }, { 8, .15f }, { 9, .6f }, { 10, .75f }, { 11, .88f }, { 12, .84f }, { 14, 6 } });
          m.scatter("their gods", "grown:stone idol", town, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 20 }, { 4, 2 }, { 5, 2 }, { 6, 1 }, { 7, 2.6f }, { 8, .05f }, { 14, 7 } });
          m.scatter("amphoras", "grown:amphoras", town, { { 0, .6f }, { 1, 13 }, { 2, .3f }, { 3, 24 }, { 4, 2 }, { 5, 1 }, { 6, .8f }, { 7, 1.3f }, { 9, 1 }, { 14, 8 } });
          m.scatter("treasure", "grown:treasure chest", town, { { 0, .5f }, { 1, 64 }, { 2, 0 }, { 3, 20 }, { 4, 2 }, { 5, 1 }, { 6, 1 }, { 7, 1.2f }, { 9, 1 }, { 14, 9 } });
          m.scatter("coral on everything", "grown:coral heads", -1, { { 0, .5f }, { 1, 13 }, { 2, .5f }, { 3, 60 }, { 4, 2 }, { 5, 2 }, { 6, .4f }, { 7, 1.2f }, { 9, .5f }, { 13, .5f }, { 14, 10 } });
          m.scatter("sea fans", "grown:sea fan", -1, { { 0, .4f }, { 1, 8 }, { 2, .6f }, { 3, 70 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.7f }, { 13, .5f }, { 14, 11 } });
          m.scatter("staghorn", "grown:staghorn coral", -1, { { 0, .4f }, { 1, 8 }, { 2, .6f }, { 3, 50 }, { 4, 2 }, { 5, .5f }, { 6, .6f }, { 7, 1.5f }, { 13, .5f }, { 14, 12 } });
          m.scatter("kelp outside", "grown:giant kelp", out, { { 0, .5f }, { 1, 10 }, { 2, .8f }, { 3, 40 }, { 4, 2 }, { 5, 0 }, { 6, .6f }, { 7, 1.4f }, { 14, 13 } });
          m.scatter("seagrass", "grown:seagrass", l, { { 0, .7f }, { 1, 3.5f }, { 2, .8f }, { 3, 24 }, { 4, 2 }, { 5, 0 }, { 6, .7f }, { 7, 1.5f }, { 14, 14 } });
          m.scatter("octopuses", "grown:octopus", town, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 24 }, { 4, 2 }, { 5, 0 }, { 6, .9f }, { 7, 1.6f }, { 8, 0 }, { 9, 1 }, { 14, 15 } });
          m.scatter("nautiluses", "grown:nautilus", -1, { { 0, .5f }, { 1, 26 }, { 2, 0 }, { 3, 90 }, { 4, 2 }, { 5, 0 }, { 6, .8f }, { 7, 1.6f }, { 8, 0 }, { 14, 16 }, { 15, 8 } });
          lives(m, "reef fish", LI_REEF, town, 44, 1.7f, .25f, 1, 0xffffff);
          lives(m, "silver fish", LI_SHOAL, -1, 28, 1.6f, .5f, 1, 0xffffff, 2);
          lives(m, "manta rays", LI_MANTA, -1, 6, 1, .6f, 1, 0xffffff, 3);
          lives(m, "turtles", LI_TURTLE, -1, 6, 1.2f, .6f, 1, 0xffffff, 4);
          lives(m, "jellyfish", LI_JELLY, out, 6, 1, .7f, 1, 0xffffff, 5);
          lives(m, "sharks", LI_SHARK, -1, 4, 1.2f, .5f, 1, 0xffffff, 6);
          lives(m, "what drifts in it", LI_SPECKS, -1, 18, 1, .5f, 1, 0xe0f4f0, 7);
      } },
    IN_BLOOM[0],
    IN_BLOOM[1],
    IN_BLOOM[2],
    OUT_THERE[0],
    OUT_THERE[1],
    OUT_THERE[2],
    OUT_THERE[3],
    OUT_THERE[4],
    OUT_THERE[5],
    AT_WORK[0],
    AT_WORK[1],
    AT_WORK[2],
    AT_WORK[3],
    AT_WORK[4],
    IN_CIRCLES[0],
    OUT_OF_NODES[0],
    OUT_OF_NODES[1],
    OUT_OF_NODES[2],
    OUT_OF_NODES[3],
};
static const int NFIRST = sizeof STARTS / sizeof STARTS[0], NWONDER = sizeof WONDERFUL / sizeof WONDERFUL[0], NSTART = NFIRST + NWONDER; // and then those: new ones go to the end of WONDERFUL
static const Start& startOf(int i) { return i < NFIRST ? STARTS[i] : WONDERFUL[i - NFIRST]; }
static int cityStart() { return NFIRST - 4; } // the one with a city in it

// ---- into the catalog
struct Group {
    std::string id, name, project;
    std::vector<const char*> names;
    int first;
};
static std::vector<std::unique_ptr<Group>>& groups() {
    static std::vector<std::unique_ptr<Group>> g;
    return g;
}
static void addAll() {
    static const char* const OWN = "Build them up from noise. Open the nodes to see how each is made, and change anything.";
    auto put = [](Group* g, const char* about) {
        GenDef d = { g->id.c_str(), g->name.c_str(), g->project.c_str(), about, false, 0, 0, g->names.data(), (int)g->names.size(), 0, 0, true };
        GENS.push_back(d);
    };
    std::unique_ptr<Group> s(new Group);
    s->id = "start";
    s->name = "start here";
    s->project = "ggscapes";
    s->first = -1;
    for (int i = 0; i < NSTART; i++) s->names.push_back(startOf(i).name);
    put(s.get(), OWN);
    groups().push_back(std::move(s));
    for (int i = 0; i < NSPEC;) {
        std::unique_ptr<Group> g(new Group);
        const char* p = grounds::ALL[grounds::find(SPECS[i].ground)].project;
        g->project = g->name = p;
        g->id = std::string("world-") + p;
        g->first = i;
        const char* about = SPECS[i].about;
        for (; i < NSPEC && !strcmp(grounds::ALL[grounds::find(SPECS[i].ground)].project, p); i++) {
            const char* c = strchr(SPECS[i].name, ',');
            g->names.push_back(c ? c + 2 : SPECS[i].name);
        }
        put(g.get(), about);
        groups().push_back(std::move(g));
    }
    NGEN = (int)GENS.size();
}
static bool isStart(int gen) { return gen >= 2 && gen - 2 < (int)groups().size() && groups()[gen - 2]->first < 0; } // the cities are none of these
static GraphP graphOf(int gen, int preset) { // built once
    static std::map<int, GraphP> made;
    GraphP& g = made[gen * 1000 + preset];
    if (!g) {
        if (isStart(gen)) {
            Mk m;
            if (startOf(preset).make) startOf(preset).make(m);
            else fromText(m, startOf(preset).text);
            g = m.done();
        } else
            g = fromSpec(SPECS[groups()[gen - 2]->first + preset]);
    }
    return g;
}
static int skyOf(int gen, int preset) { return isStart(gen) ? startOf(preset).sky : SPECS[groups()[gen - 2]->first + preset].sky; }
} // namespace worlds
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
