// links.h - ready-made connections between the kinds of generator: roads, things, the sky and the land. Each one looks for what is there
// already and puts the few nodes in between that make the one follow the other. They are ordinary nodes, to be changed like any other.
#pragma once
#include "scene.h"

namespace links {
enum { L_FLOWERS, L_LEAVES, L_SHROOMS, L_STREET, L_PETALS, L_MOSS, L_DRIFTS, L_BARE, L_LUSH, L_SMALL, L_REEDS, L_SNOW, L_FOG, L_ROCK, L_FOREST, L_GARDEN, L_LILIES, L_ROOTS, L_GROVES, L_TOWN, L_BEDS };
struct Link {
    int id;
    const char *from, *name, *about;
};
static const Link LINKS[] = {
    { L_FLOWERS, "from the roads", "flowers along the roads", "flowers keep to the sides of the roads now, wherever those go" },
    { L_LEAVES, "from the things", "fallen leaves under trees", "the ground under the trees is covered in leaves" },
    { L_SHROOMS, "from the things", "mushrooms around trees", "mushrooms come up around the trees" },
    { L_FOREST, "from the things", "a forest floor under trees", "ferns, moss, logs and brambles grow under the trees" },
    { L_GARDEN, "from the things", "gardens around houses", "the houses have flower beds, roses and pots around them" },
    { L_STREET, "from the things", "streets to the houses", "streets go to wherever the houses stand" },
    { L_PETALS, "from the things", "petals where the trees are", "walk in among the trees and petals fall" },
    { L_ROCK, "from the things", "hills shaped like a rock", "there are hills in the shape of a boulder now: open that node to choose another thing" },
    { L_MOSS, "from the sky", "moss out of the sun", "moss grows where the sun does not get to: move the sun and it moves too" },
    { L_DRIFTS, "from the sky", "snowdrifts out of the wind", "drifts pile up as lying snow does: choose Snow or Blizzard under weather" },
    { L_BARE, "from the sky", "trees go bare in snow", "the trees lose their leaves as snow lies: choose Snow under weather" },
    { L_LUSH, "from the sky", "greener when it is wet", "the ground turns green when it is wet: choose Rain under weather" },
    { L_SMALL, "from the land", "trees smaller higher up", "the higher up, the smaller the trees" },
    { L_REEDS, "from the land", "reeds along the water", "reeds stand along the water, wherever it reaches" },
    { L_LILIES, "from the land", "lilies on the water", "water lilies float where the water is not too deep" },
    { L_SNOW, "from the land", "it snows on the heights", "go up high and it starts to snow" },
    { L_FOG, "from the land", "fog over the water", "fog comes up near the water" },
    { L_ROOTS, "round in a circle", "roots against the rain", "rain digs the ground away, roots hold it, and trees only stand where it was held" },
    { L_GROVES, "round in a circle", "trees keep each other company", "trees that stand alone die out, round by round, until there are groves and clearings" },
    { L_TOWN, "round in a circle", "houses and streets", "houses move to the streets, and the streets go to the houses" },
    { L_BEDS, "round in a circle", "water digs its own bed", "water runs down, digs, and runs where it dug" },
};
static const int NLINK = sizeof LINKS / sizeof LINKS[0];

static int kindOf(const std::string& what) { // of a grown model: 0 a tree, 1 a conifer, 8 a house and so on
    grow::Made q;
    if (!what.compare(0, 6, "grown:")) {
        const grow::Preset* p = grow::preset(what.substr(6).c_str());
        return p ? p->kind : -1;
    }
    return !what.compare(0, 5, "mesh:") && grow::parse(what.substr(5), q) ? q.kind : -1;
}
static bool hasWord(const std::string& what, std::initializer_list<const char*> words) {
    for (const char* w : words)
        if (what.find(w) != std::string::npos) return true;
    return false;
}
static bool isTree(const Node& q) {
    if (q.type != N_SCATTER || q.off) return false;
    const int k = kindOf(q.what);
    return k == 0 || k == 1 || (k < 0 && hasWord(q.what, { "tree", "pine", "palm", "birch", "redwood", "cypress" }));
}
static bool isHouse(const Node& q) { return q.type == N_SCATTER && !q.off && (kindOf(q.what) == 8 || (kindOf(q.what) < 0 && hasWord(q.what, { "house", "tenement", "tower", "skyscraper" }))); }
static bool isRoad(const Node& q) { return q.type == N_ROADS && !q.off && !laysLine(q.what); }

// lo, hi: how high the ground is. An empty answer: it is done.
static std::string add(Graph& g, int which, float lo, float hi) {
    const int w = g.find(N_WORLD);
    if (w < 0) return "this land has no World node to connect to";
    const int h = g.n[w].in[0];
    const bool wet = g.n[w].v[5] > .5f && g.n[w].v[6] > lo;
    const float high = hi - lo;
    float x = 1e9f, y = -1e9f;
    for (const Node& q : g.n) x = tmin(x, q.x), y = tmax(y, q.y);
    y += 130; // a row of their own under the rest
    bool round_ = false;
    int seed = 40 + (int)g.n.size();
    auto wire = [&](int from, int to, int slot) { round_ = !g.plug(from, to, slot) || round_; };
    auto put = [&](int type, const char* label, std::initializer_list<std::pair<int, float>> set, int a = -1, int b = -1) {
        Node q = newNode(type, x, y);
        x += 200;
        q.label = label;
        for (auto& s : set) q.v[s.first] = s.second;
        g.n.push_back(q);
        const int i = (int)g.n.size() - 1;
        if (a >= 0) wire(a, i, 0);
        if (b >= 0) wire(b, i, 1);
        return i;
    };
    auto thing = [&](const char* label, const char* what, int mask, float often, float every, float least, float most) {
        const int i = put(N_SCATTER, label, { { 0, often }, { 1, every }, { 2, .2f }, { 5, 0 }, { 6, least }, { 7, most }, { 14, (float)seed } }, mask);
        g.n[i].what = what;
        return i;
    };
    auto paint = [&](const char* label, int mask, u32 a, u32 b, float layer, float patchy) {
        const int i = put(N_PAINT, label, { { 7, patchy }, { 8, layer } }, mask);
        const vec3 p = worlds::rgb(a), q = worlds::rgb(b);
        const float c[6] = { p.x, p.y, p.z, q.x, q.y, q.z };
        memcpy(g.n[i].v, c, sizeof c);
        return i;
    };
    auto first = [&](bool (*is)(const Node&)) {
        for (size_t i = 0; i < g.n.size(); i++)
            if (is(g.n[i])) return (int)i;
        return -1;
    };
    const int tree = first(isTree), house = first(isHouse), road = first(isRoad);
    const char* const NOTREE = "there are no trees here yet: add a Scatter node with some first";
    const int id = LINKS[which].id;
    if (h < 0 && (id == L_MOSS || id == L_DRIFTS || id == L_SMALL || id == L_SNOW)) return "the ground has no shape yet: plug something into World first";
    switch (id) {
    case L_FLOWERS:
        if (road < 0) return "there are no roads here yet: add a Roads node first";
        thing("flowers by the road", "grown:daisies", put(N_NEAR, "beside the road", { { 1, 2 }, { 2, 6 } }, road), .8f, 3.5f, .7f, 1.3f);
        break;
    case L_LEAVES:
        if (tree < 0) return NOTREE;
        paint("fallen leaves", put(N_NEAR, "under the trees", { { 1, 2 }, { 2, 9 } }, tree), 0x75582f, 0x5c4629, 8, .6f);
        break;
    case L_SHROOMS:
        if (tree < 0) return NOTREE;
        thing("mushrooms", "grown:fly agaric", put(N_NEAR, "around the trees", { { 1, 2 }, { 2, 4 } }, tree), .5f, 4, .7f, 1.5f);
        break;
    case L_FOREST: {
        if (tree < 0) return NOTREE;
        const int k = put(N_NEAR, "under the trees", { { 1, 2 }, { 2, 7 } }, tree);
        thing("ferns", "grown:forest fern", k, .6f, 4, .6f, 1.3f);
        seed++;
        thing("moss", "grown:moss cushions", k, .5f, 6, .8f, 1.6f);
        seed++;
        thing("logs", "grown:fallen log", k, .5f, 26, .6f, 1.2f);
        seed++;
        thing("brambles", "grown:brambles", k, .4f, 13, .8f, 1.3f);
        break;
    }
    case L_GARDEN: {
        if (house < 0) return "there are no houses here yet: add a Scatter node with some first";
        const int k = put(N_NEAR, "around the houses", { { 1, 8 }, { 2, 6 } }, house);
        for (int i = 0; i < 4; i++, seed++) {
            static const char* const WHAT[4] = { "flower bed", "rose bush", "flower pot", "alliums" };
            static const float EVERY[4] = { 9, 7, 8, 5 };
            g.n[thing(WHAT[i], (std::string("grown:") + WHAT[i]).c_str(), k, .6f, EVERY[i], .7f, 1.1f)].v[5] = i < 3 ? 1.2f : 0;
        }
        break;
    }
    case L_LILIES: {
        if (!wet) return "there is no water here: switch it on in the World node first";
        const float level = g.n[w].v[6];
        Node& q = g.n[thing("water lilies", "grown:water lilies", put(N_BAND, "where it is not too deep", { { 0, level - 4 }, { 1, level }, { 2, 1.2f } }, h), .7f, 6, .8f, 1.4f)];
        q.v[3] = 60, q.v[4] = 0, q.v[8] = 0, q.v[16] = ON_WATER;
        break;
    }
    case L_STREET: {
        if (house < 0) return "there are no houses here yet: add a Scatter node with some first";
        const int i = put(N_ROADS, "streets", { { 0, 6 }, { 1, .4f }, { 2, 0 }, { 3, .4f }, { 4, (float)seed }, { 5, .15f } }, put(N_NEAR, "around the houses", { { 1, 16 }, { 2, 16 } }, house));
        g.n[i].what = "grown:village street";
        break;
    }
    case L_PETALS:
        if (tree < 0) return NOTREE;
        put(N_WEATHER, "petals", { { 0, 13 } }, put(N_NEAR, "among the trees", { { 1, 10 }, { 2, 20 } }, tree));
        break;
    case L_MOSS: paint("moss", put(N_SUN, "out of the sun", { { 0, 1 }, { 1, 40 }, { 2, 1.4f } }, h), 0x4d6b2c, 0x66803a, 8, .4f); break;
    case L_DRIFTS: {
        const int d = put(N_MATH, "drifts", { { 0, 2 } }, put(N_SUN, "out of the wind", { { 0, 3 }, { 1, 30 }, { 2, 1.5f } }, h), put(N_SKY, "how much snow lies", { { 0, SR_LIES }, { 2, 2.5f } }));
        wire(put(N_MATH, "the ground and the drifts", { { 0, 0 } }, h, d), w, 0);
        paint("snow", d, 0xf0f4f8, 0xffffff, 9, 0);
        break;
    }
    case L_BARE: {
        if (tree < 0) return NOTREE;
        const int k = put(N_SKY, "how much snow lies", { { 0, SR_LIES }, { 2, 1.4f } });
        for (int i = 0; i < k; i++) {
            if (!isTree(g.n[i]) || g.n[i].in[2] >= 0) continue;
            g.n[i].into = kindOf(g.n[i].what) == 1 || hasWord(g.n[i].what, { "pine", "spruce" }) ? "grown:spruce in snow" : "grown:bare in winter";
            wire(k, i, 2);
        }
        break;
    }
    case L_LUSH: paint("lush", put(N_SKY, "how wet it is", { { 0, SR_WET }, { 2, .8f } }), 0x3f6e2a, 0x5c8a34, 4, 0); break;
    case L_SMALL: {
        if (tree < 0) return NOTREE;
        const int k = put(N_LEVELS, "less and less upward", { { 0, lo + high * .25f }, { 1, lo + high * .9f }, { 2, 1 }, { 3, 0 } }, h);
        for (int i = 0; i < k; i++) {
            if (!isTree(g.n[i]) || g.n[i].in[1] >= 0) continue;
            g.n[i].v[6] = tmax(NODES[N_SCATTER].p[6].lo, g.n[i].v[6] * .35f);
            wire(k, i, 1);
        }
        break;
    }
    case L_REEDS:
        if (!wet) return "there is no water here: switch it on in the World node first";
    {
        const int k = put(N_NEAR, "along the water", { { 1, 1 }, { 2, 4 } }, w), low = put(N_BAND, "not where it is deep", { { 0, g.n[w].v[6] - .7f }, { 1, 1000 }, { 2, .4f } }, h);
        g.n[thing("reeds", "mesh:reeds", put(N_MATH, "at the edge", { { 0, 2 } }, k, low), .8f, 3, .8f, 1.4f)].v[4] = 0;
        break;
    }
    case L_SNOW: {
        const int k = put(N_BAND, "high up", { { 0, lo + high * .6f }, { 1, 1000 }, { 2, tmax(1.0f, high * .15f) } }, h);
        put(N_WEATHER, "snow up there", { { 0, 9 } }, k);
        paint("snow on the heights", k, 0xf0f4f8, 0xffffff, 9, .3f);
        break;
    }
    case L_FOG:
        if (!wet) return "there is no water here: switch it on in the World node first";
        put(N_WEATHER, "fog", { { 0, 5 } }, put(N_NEAR, "near the water", { { 1, 14 }, { 2, 28 } }, w));
        break;
    case L_ROCK: {
        const int p = put(N_SMOOTH, "worn", { { 0, 8 } }, put(N_PRINT, "a rock as a hill", { { 0, 200 }, { 1, .8f }, { 2, 14 }, { 3, 28 }, { 4, .6f }, { 7, (float)(seed % 90) } }));
        wire(put(N_MATH, "the ground and the rocks", { { 0, 0 } }, h >= 0 ? h : p, h >= 0 ? p : -1), w, 0);
        break;
    }
    case L_ROOTS: {
        if (tree < 0) return NOTREE;
        const int held = put(N_AGAIN, "what the roots hold", { { 0, 3 } }), ground = put(N_BLEND, "dug away, or held", {}, put(N_EROSION, "the rain", { { 0, 16 }, { 1, 1.6f } }, h), h);
        wire(held, ground, 2);
        wire(ground, w, 0);
        wire(put(N_NEAR, "where the roots are", { { 1, 3 }, { 2, 8 } }, tree), held, 1);
        break;
    }
    case L_GROVES: {
        if (tree < 0) return NOTREE;
        const int again = put(N_AGAIN, "where trees are left", { { 0, 4 }, { 1, 4 }, { 4, 1 } }, g.n[tree].in[0]);
        wire(again, tree, 0);
        wire(put(N_LEVELS, "enough of them", { { 0, .22f }, { 1, .5f } }, put(N_SMOOTH, "how many there are around", { { 0, 24 } }, put(N_NEAR, "at a tree", { { 1, 2 }, { 2, 8 } }, tree))), again, 1);
        break;
    }
    case L_TOWN: {
        if (house < 0) return "there are no houses here yet: add a Scatter node with some first";
        const int again = put(N_AGAIN, "where houses may stand", { { 0, 3 }, { 1, 4 }, { 4, 1 } }, g.n[house].in[0]);
        wire(again, house, 0);
        const int r = put(N_ROADS, "streets", { { 0, 6 }, { 1, .4f }, { 2, 0 }, { 3, .4f }, { 4, (float)seed }, { 5, .15f } }, put(N_NEAR, "around the houses", { { 1, 16 }, { 2, 16 } }, house));
        g.n[r].what = "grown:village street";
        wire(put(N_NEAR, "along the streets", { { 1, 16 }, { 2, 14 } }, r), again, 1);
        break;
    }
    case L_BEDS: {
        if (h < 0) return "the ground has no shape yet: plug something into World first";
        const int again = put(N_AGAIN, "the ground, as it is by then", { { 0, 5 } }, h);
        const int cut = put(N_LEVELS, "how deep it digs, m", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 1.6f } }, put(N_SMOOTH, "soft banks", { { 0, 4 } }, put(N_FLOW, "where water runs", { { 0, 18 }, { 1, 1 } }, again)));
        const int dug = put(N_MATH, "dug", { { 0, 1 } }, again, cut);
        wire(dug, again, 1);
        wire(dug, w, 0);
        break;
    }
    }
    return round_ ? "that would run in a circle: one of the two follows the other already" : "";
}
} // namespace links
