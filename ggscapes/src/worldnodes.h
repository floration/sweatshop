// worldnodes.h - ready-made worlds for the nodes that build things, stack layers, bring whole cities in and turn the sky. Included by
// worlds.h, inside its namespace; STARTS lists them at its end.
#pragma once
static int plug(Mk& m, int to, int slot, int from) {
    m.g.n[to].in[slot] = from;
    return to;
}
static int says(Mk& m, int n, const char* what) {
    m.g.n[n].what = what;
    return n;
}
static int sum(Mk& m, const char* label, const char* what, int a = -1, int b = -1, int c = -1, std::initializer_list<std::pair<int, float>> set = {}) { return says(m, m.node(N_FORMULA, label, set, a, b, c), what); }
static int dots(Mk& m, int type, const char* label, std::initializer_list<std::pair<int, float>> set, std::initializer_list<float> at) {
    const int n = m.node(type, label, set);
    int k = DOTS_AT;
    for (float f : at) m.g.n[n].v[k++] = f;
    m.g.n[n].v[0] = (float)(at.size() / 2);
    return n;
}
static const Start OUT_OF_NODES[] = {
    { "a city as nodes", 1,
      [](Mk& m) {
          const int town = m.node(N_WARP, "a crooked edge", { { 0, 34 }, { 1, 130 }, { 2, 3 } }, m.node(N_SPOT, "where the town is", { { 2, 118 }, { 3, 74 } }));
          const int city = says(m, m.node(N_CITY, "", { { 0, 0 }, { 1, 4242 } }, town), "hangtown-standing");
          const int hills = m.node(N_MATH, "hills round it", {}, m.node(N_NOISE, "hills", { { 1, 170 }, { 2, 5 }, { 3, .45f }, { 5, 6 }, { 6, 74 }, { 7, 12 } }));
          const int h = m.node(N_BLEND, "town in the hills", {}, hills, city, town);
          m.world(h, 0x66783c);
          const int out = m.node(N_CHANGE, "outside of it", { { 0, 0 } }, town), l = m.node(N_MATH, "level, and not in town", { { 0, 2 } }, m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 24 }, { 2, 38 } }, h), out);
          m.paint("meadow", out, 0x5f7a38, 0x8c9048, 2, .3f);
          m.paint("rock", m.node(N_MATH, "steep, and not in town", { { 0, 2 } }, m.node(N_SLOPE, "steep", { { 1, 32 }, { 2, 46 } }, h), out), 0x7c746a, 0x625a52, 5, .2f);
          plantsAt(m, "oak", l, .5f, 19, .6f, .5f, 1.1f, 3, 4);
          m.scatter("pines", "mesh:pine", l, { { 0, .5f }, { 1, 10 }, { 2, .8f }, { 14, 4 } });
          plantsAt(m, "tall grass", l, .5f, 6, .4f, .6f, 1.2f, 5);
      } },
    { "arches and ledges", 12,
      [](Mk& m) {
          const int h = m.node(N_TERRACE, "steps", { { 0, 11 }, { 1, .75f }, { 2, .7f } }, m.node(N_NOISE, "hills", { { 1, 200 }, { 2, 5 }, { 3, .42f }, { 5, -22 }, { 6, 52 }, { 7, 8 } }));
          m.world(h, 0xa8794e, -4, 0x2f7c84);
          m.paint("sand to red earth", -1, 0xc49a62, 0x9c5a3a, 2, .2f);
          m.paint("rock", m.node(N_SLOPE, "steep", { { 1, 30 }, { 2, 46 } }, h), 0x8c5238, 0x74402e, 5, .2f);
          // an arch along a line: how far along says how high, how far away says how wide
          const std::initializer_list<float> run = { 70, 300, 190, 210, 320, 250, 440, 170 };
          const int along = dots(m, N_LINE, "how far along the arch", { { 3, 1 } }, run), away = dots(m, N_LINE, "how far from its middle", { { 3, 2 } }, run);
          auto layer = [&](const char* label, std::initializer_list<std::pair<int, float>> set, int height, int thick, int mask, u32 a, u32 b, u32 rock) {
              const int n = m.node(N_SLAB, label, set, height, thick, mask);
              m.color(n, 7, a), m.color(n, 10, b), m.color(n, 13, rock);
              return n;
          };
          layer("the arch", { { 4, 1 }, { 5, .5f }, { 6, 2 } }, sum(m, "how high it is", "p + q * sin(pi * a) + 2 * noise(x / 24, z / 24)", along, -1, -1, { { 0, -6 }, { 1, 78 } }), sum(m, "how thick", "p + q * abs(2 * a - 1) ^ 2", along, -1, -1, { { 0, 6 }, { 1, 20 } }),
                sum(m, "how wide", "smooth(1, 0, a / (p + q * abs(2 * b - 1) ^ 2 + 3 * noise(x / 19, z / 19)))", away, along, -1, { { 0, 19 }, { 1, 22 } }), 0xb07048, 0xc48c5c, 0x8e4c34);
          const int shelf = m.node(N_NOISE, "where ledges are", { { 1, 95 }, { 2, 3 }, { 5, -.55f }, { 6, 1.45f }, { 7, 21 } });
          layer("ledges", { { 0, 21 }, { 3, 1 }, { 4, 1 }, { 5, .8f }, { 6, 3 }, { 16, 3 } }, m.node(N_NOISE, "how high above the ground", { { 1, 150 }, { 2, 2 }, { 5, 13 }, { 6, 30 }, { 7, 4 } }), m.node(N_VALUE, "4 m thick", { { 0, 4 } }), shelf, 0x9c8a4c, 0xb0885a, 0x93553a);
          const int isles = m.node(N_WARP, "crooked", { { 0, 9 }, { 1, 40 }, { 2, 6 } }, m.node(N_STAMPS, "islands", { { 0, 0 }, { 1, 128 }, { 2, .55f }, { 3, 22 }, { 4, 40 }, { 5, .8f }, { 6, 1.4f }, { 7, .3f }, { 8, 6 } }));
          layer("islands in the air", { { 4, 1 }, { 5, 1 }, { 6, 16 }, { 16, 9 } }, m.node(N_NOISE, "how high they float", { { 1, 120 }, { 2, 3 }, { 5, 98 }, { 6, 136 }, { 7, 9 } }), m.node(N_VALUE, "12 m thick", { { 0, 12 } }), isles, 0x6c8a42, 0x8e9a50, 0x8c6248);
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 28 } }, h);
          m.scatter("on the layers", "grown:oak", -1, { { 0, .5f }, { 1, 17 }, { 2, .3f }, { 3, 26 }, { 5, 3 }, { 6, .3f }, { 7, .7f }, { 14, 5 }, { 16, ON_LAYER } });
          m.scatter("grass on the layers", "grown:tall grass", -1, { { 0, .8f }, { 1, 5 }, { 2, .2f }, { 3, 30 }, { 5, 0 }, { 6, .5f }, { 7, 1.1f }, { 14, 6 }, { 16, ON_LAYER } });
          m.scatter("boulders", "mesh:boulder", l, { { 0, .4f }, { 1, 22 }, { 2, .5f }, { 6, .5f }, { 7, 2.4f }, { 14, 7 } });
          plantsAt(m, "tall grass", l, .4f, 7, .6f, .5f, 1.1f, 8);
      } },
    { "standing stones", 10,
      [](Mk& m) {
          const int flat_ = m.node(N_SPOT, "kept level", { { 2, 58 }, { 3, 60 } });
          const int h = m.node(N_BLEND, "a level place in the hills", { { 1, 9 } }, sum(m, "hills, as a formula", "q * hills(x / p, z / p) + 1.5 * noise(x / 31, z / 31)", -1, -1, -1, { { 0, 150 }, { 1, 34 }, { 4, 6 } }), -1, flat_);
          m.world(h, 0x66803c);
          m.paint("grass", -1, 0x5c7c36, 0x8a9448, 2, .3f);
          const std::initializer_list<float> run = { 20, 470, 120, 440, 170, 350, 226, 300, 256, 262 };
          const int way = dots(m, N_LINE, "the way there", { { 1, 3.5f }, { 2, 3 } }, run);
          m.paint("trodden", way, 0x94805a, 0x84704c, 6, .4f);
          // two posts and a stone across, twelve times round; and inside of them a pile
          auto stone = [&](const char* label, std::initializer_list<std::pair<int, float>> set) {
              const int n = says(m, m.node(N_THING, label, set), "mesh:block");
              m.color(n, 10, 0xe8e4d8);
              return n;
          };
          const int post = stone("a post", { { 0, -1.9f }, { 7, 1.7f }, { 8, 5.6f }, { 9, 1.2f }, { 5, 2 } }), post2 = stone("another", { { 0, 1.9f }, { 7, 1.6f }, { 8, 5.5f }, { 9, 1.3f }, { 5, -2 } }), across = stone("the one across", { { 1, 5.5f }, { 7, 5.9f }, { 8, 1.1f }, { 9, 1.4f } });
          const int gate = m.node(N_JOIN, "a gate", {}, post, post2, across), ring = m.node(N_REPEAT, "in a ring", { { 0, 1 }, { 1, 12 }, { 2, 8.6f }, { 6, .06f } }, gate);
          const int small_ = m.node(N_MOVE, "smaller", { { 3, 15 }, { 6, .55f } }, ring);
          const int pile = m.node(N_REPEAT, "a pile", { { 0, 4 }, { 1, 26 }, { 2, 1.3f }, { 6, .3f }, { 7, 1 } }, says(m, m.node(N_THING, "a stone", { { 6, .7f } }), "grown:mossy boulder"));
          const int all = m.node(N_LAMP, "a light in the middle", { { 1, 5 } }, m.node(N_JOIN, "all of it", {}, ring, small_, pile));
          const int here = m.node(N_PLACE, "", { { 8, 24 } }, all);
          const int near_ = m.node(N_NEAR, "round the stones", { { 1, 20 }, { 2, 16 } }, here), l = m.node(N_MATH, "level and free", { { 0, 1 } }, m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 20 }, { 2, 34 } }, h), m.node(N_MATH, "stones or the way", { { 0, 4 } }, near_, way));
          plantsAt(m, "oak", l, .45f, 26, .7f, .6f, 1.2f, 2, 5);
          plantsAt(m, "field of daisies", l, .5f, 6, .6f, .8f, 1.3f, 3);
          plantsAt(m, "tall grass", l, .7f, 4.5f, .2f, .6f, 1.2f, 4);
          // the day goes by
          const int day = m.node(N_CLOCK, "a day", { { 0, 180 }, { 5, .32f } });
          const int high = sum(m, "how high the sun is", "clamp(.5 - .5 * cos(2 * pi * a), 0, 1)", day);
          says(m, m.node(N_SET, "the sun goes round", {}, day), "sky:sun direction");
          says(m, m.node(N_SET, "and up and down", { { 0, .10f }, { 1, .72f } }, high), "sky:sun height");
          says(m, m.node(N_SET, "stars come out", {}, sum(m, "dark when it is down", "smooth(.24, .06, a)", high)), "sky:night");
          says(m, m.node(N_SET, "it gets darker", { { 0, .04f }, { 1, .5f } }, high), "sky:sun strength");
          const int light = sum(m, "daylight", "smooth(.08, .42, a)", high);
          static const struct {
              const char* label;
              int which;
              u32 night, day;
          } COLORS[] = { { "far horizon", 0, 0x18213a, 0xc4e2f4 }, { "horizon at the sun", 1, 0x6a3f4c, 0xe6eef0 }, { "overhead", 2, 0x050918, 0x3f7fd8 }, { "clouds, dark side", 5, 0x10141f, 0xa4b4c8 }, { "clouds, bright side", 6, 0x283048, 0xffffff }, { "light off the ground", 8, 0x090c12, 0x66704c }, { "light from above", 9, 0x1a2440, 0xa0bfe4 } };
          for (auto& q : COLORS) {
              const int n = m.node(N_SKYCOLOR, q.label, { { 0, (float)q.which } }, light);
              m.color(n, 1, q.night), m.color(n, 4, q.day);
          }
      } },
    { "the Alps, from the maps", 10,
      [](Mk& m) {
          const int h = m.node(N_GLOBE, "the Alps, and the plain of the Po", { { 0, 46.0f }, { 1, 9.3f }, { 2, 430 }, { 3, 15 }, { 4, .5f } });
          const int s = m.node(N_SLOPE, "cliffs", { { 1, 36 }, { 2, 52 } }, h), l = m.node(N_CHANGE, "not a cliff", { { 0, 0 } }, s);
          m.world(h, 0x7c7c50, 0, 0x2c6480);
          m.paint("meadow to scree", -1, 0x64803c, 0x8c8468, 2, .2f, m.node(N_LEVELS, "higher up", { { 0, 6 }, { 1, 32 } }, h));
          m.paint("cliffs", s, 0x847c74, 0x686058, 5, .2f);
          m.paint("snow", m.node(N_MATH, "high, and not a cliff", { { 0, 2 } }, m.node(N_BAND, "snow line", { { 0, 40 }, { 1, 1000 }, { 2, 14 } }, h), m.node(N_SLOPE, "it holds there", { { 0, 1 }, { 1, 44 }, { 2, 62 } }, h)), 0xeef3f8, 0xffffff, 7, .3f);
          m.scatter("pines", "mesh:pine", m.node(N_MATH, "below the tree line", { { 0, 2 } }, m.node(N_BAND, "tree line", { { 0, 2 }, { 1, 26 }, { 2, 4 } }, h), l), { { 0, .8f }, { 1, 6 }, { 2, .6f }, { 3, 40 }, { 5, 0 }, { 6, .2f }, { 7, .5f }, { 14, 3 } });
      } },
};
