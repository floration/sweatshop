// worldspace.h - ready-made worlds in outer space. Included by worlds.h, inside its namespace; STARTS lists them at its end.
#pragma once
static int cratered(Mk& m, int h, float big, float deep, float seed) { // craters of three sizes in a ground
    const int a = m.node(N_MATH, "big craters", {}, h, m.node(N_STAMPS, "the big ones", { { 0, 2 }, { 1, big }, { 2, .8f }, { 3, big * .16f }, { 4, big * .36f }, { 6, deep }, { 7, .5f }, { 8, seed } }));
    const int b = m.node(N_MATH, "smaller craters", {}, a, m.node(N_STAMPS, "smaller ones", { { 0, 2 }, { 1, 64 }, { 2, .75f }, { 3, 6 }, { 4, 21 }, { 6, deep * .30f }, { 7, .6f }, { 8, seed + 1 } }));
    return m.node(N_MATH, "little craters", {}, b, m.node(N_STAMPS, "little ones", { { 0, 2 }, { 1, 22 }, { 2, .7f }, { 3, 2 }, { 4, 6 }, { 6, deep * .09f }, { 7, .6f }, { 8, seed + 2 } }));
}
static const Start OUT_THERE[] = {
    { "the moon base", 27,
      [](Mk& m) {
          const int wild = cratered(m, m.node(N_NOISE, "plains", { { 1, 256 }, { 2, 5 }, { 3, .42f }, { 5, -5 }, { 6, 13 }, { 7, 8 } }), 170, 13, 3);
          const int base = m.node(N_STAMPS, "where the base is", { { 0, 3 }, { 1, 256 }, { 2, 1 }, { 3, 66 }, { 4, 84 }, { 5, .5f }, { 6, 1 }, { 7, 0 }, { 8, 4 } }), h = m.node(N_BLEND, "leveled for the base", { { 1, 3 } }, wild, -1, base);
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 9 }, { 2, 18 } }, h), in = m.node(N_MATH, "in the base", { { 0, 2 } }, l, base), out = m.node(N_MATH, "outside it", { { 0, 1 } }, l, base);
          m.world(h, 0x8a8886);
          m.paint("dust", -1, 0x9c9a97, 0x787674, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 64 }, { 7, 5 } }));
          m.paint("steep", m.node(N_SLOPE, "steep", { { 1, 22 }, { 2, 38 } }, h), 0x6c6a6a, 0x5a585a, 5);
          m.paint("driven flat", in, 0x7c7a78, 0x6a6866, 2, .5f);
          m.scatter("launch pads", "grown:launch pad", in, { { 0, .8f }, { 1, 128 }, { 2, 0 }, { 3, 14 }, { 5, 24 }, { 6, .9f }, { 7, 1 }, { 8, .1f }, { 13, .05f }, { 14, 2 } });
          m.scatter("domes", "grown:glass dome", in, { { 0, .9f }, { 1, 64 }, { 2, 0 }, { 3, 14 }, { 5, 15 }, { 6, .8f }, { 7, 1.15f }, { 8, .1f }, { 13, .05f }, { 14, 3 } });
          m.scatter("habitats", "grown:row of habitats", in, { { 0, .8f }, { 1, 43 }, { 2, 0 }, { 3, 14 }, { 5, 15 }, { 6, .75f }, { 7, 1 }, { 8, .1f }, { 13, .1f }, { 14, 4 } });
          m.scatter("a radio telescope", "grown:radio telescope on a moon", l, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 14 }, { 5, 14 }, { 6, .9f }, { 7, 1.3f }, { 8, .1f }, { 13, .05f }, { 14, 5 } });
          m.scatter("solar fields", "grown:solar field", in, { { 0, .7f }, { 1, 32 }, { 2, .2f }, { 3, 14 }, { 5, 9 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 6 } });
          m.scatter("landers", "grown:moon lander", l, { { 0, .6f }, { 1, 64 }, { 2, 0 }, { 3, 12 }, { 5, 7 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 7 } });
          m.scatter("tanks", "grown:fuel tanks", in, { { 0, .6f }, { 1, 43 }, { 2, 0 }, { 3, 14 }, { 5, 9 }, { 6, .7f }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 8 } });
          m.scatter("crew rovers", "grown:crew rover", l, { { 0, .6f }, { 1, 37 }, { 2, .2f }, { 3, 16 }, { 5, 4 }, { 6, .95f }, { 7, 1.1f }, { 8, 0 }, { 9, 1 }, { 13, .15f }, { 14, 9 } });
          m.scatter("crates", "grown:space crates", in, { { 0, .7f }, { 1, 24 }, { 2, .3f }, { 3, 14 }, { 5, 3 }, { 6, .6f }, { 7, 1 }, { 8, 0 }, { 13, .3f }, { 14, 10 } });
          m.scatter("the crew", "grown:astronaut", in, { { 0, .6f }, { 1, 17 }, { 2, .3f }, { 3, 16 }, { 5, .6f }, { 6, .95f }, { 7, 1.05f }, { 8, 0 }, { 13, .1f }, { 14, 11 } });
          m.scatter("someone further out", "grown:crew of three", out, { { 0, .5f }, { 1, 85 }, { 2, 0 }, { 3, 14 }, { 5, 2 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 12 } });
          m.scatter("rovers", "grown:rover", out, { { 0, .5f }, { 1, 51 }, { 2, 0 }, { 3, 18 }, { 5, 2 }, { 6, .9f }, { 7, 1.2f }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 13 } });
          m.scatter("beacons", "grown:beacon", l, { { 0, .6f }, { 1, 43 }, { 2, 0 }, { 3, 20 }, { 5, 1.5f }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 14 } });
          m.scatter("a flag", "grown:flag on a moon", out, { { 0, .5f }, { 1, 102 }, { 2, 0 }, { 3, 14 }, { 5, 1 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 14, 15 } });
          m.scatter("boulders", "grown:asteroid", out, { { 0, .4f }, { 1, 26 }, { 2, .5f }, { 3, 40 }, { 5, .5f }, { 6, .06f }, { 7, .22f }, { 8, .9f }, { 9, .6f }, { 13, .3f }, { 14, 16 } });
          m.scatter("stones", "mesh:stone", out, { { 0, .5f }, { 1, 7 }, { 2, .5f }, { 3, 50 }, { 5, 0 }, { 6, .6f }, { 7, 2.4f }, { 8, .15f }, { 9, .7f }, { 13, .3f }, { 14, 17 } });
          m.scatter("the station overhead", "grown:space station", -1, { { 0, .5f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, .8f }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 18 }, { 15, 190 } });
      } },
    { "the red planet", SKY_MARS,
      [](Mk& m) {
          const int hills = m.node(N_TERRACE, "cliffs in layers", { { 0, 9 }, { 1, .8f }, { 2, .75f } }, m.node(N_WARP, "ragged", { { 0, 18 }, { 1, 64 } }, m.node(N_LEVELS, "mesas", { { 0, .45f }, { 1, .75f }, { 2, 0 }, { 3, 46 } }, m.node(N_NOISE, "where they are", { { 0, 1 }, { 1, 256 }, { 2, 4 }, { 5, 0 }, { 6, 1 }, { 7, 23 } }))));
          const int dunes = m.node(N_MATH, "dunes on the plain", {}, m.node(N_NOISE, "plain", { { 1, 256 }, { 2, 4 }, { 5, -3 }, { 6, 7 }, { 7, 6 } }), m.node(N_WAVES, "dunes", { { 0, 28 }, { 1, 35 }, { 2, .4f }, { 3, .7f }, { 5, 2.4f } }));
          const int wild = m.node(N_MATH, "hit by a few", {}, m.node(N_MATH, "all of it", {}, hills, dunes), m.node(N_STAMPS, "craters", { { 0, 2 }, { 1, 128 }, { 2, .5f }, { 3, 9 }, { 4, 32 }, { 6, 6 }, { 7, .5f }, { 8, 7 } }));
          const int base = m.node(N_STAMPS, "where they settled", { { 0, 3 }, { 1, 256 }, { 2, 1 }, { 3, 56 }, { 4, 72 }, { 5, .4f }, { 6, 1 }, { 7, 0 }, { 8, 12 } }), h = m.node(N_BLEND, "leveled for them", { { 1, 4 } }, wild, -1, base);
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 12 }, { 2, 22 } }, h), in = m.node(N_MATH, "in the settlement", { { 0, 2 } }, l, base), out = m.node(N_MATH, "outside it", { { 0, 1 } }, l, base);
          m.world(h, 0xb0683c);
          m.paint("red dust", -1, 0xc07444, 0xa05830, 2, .2f, m.node(N_WAVES, "ripples", { { 0, 5 }, { 1, 40 }, { 2, .3f }, { 3, .8f } }));
          m.paint("pale dust", m.node(N_NOISE, "where it settles", { { 0, 1 }, { 1, 85 }, { 5, -.9f }, { 6, 1.1f }, { 7, 15 } }), 0xd09868, 0xc48854, 2, .4f);
          m.paint("layers of rock", m.node(N_SLOPE, "steep", { { 1, 24 }, { 2, 38 } }, h), 0x7c4028, 0x9c5c3c, 5);
          m.scatter("the ship home", "grown:heavy launcher", in, { { 0, 1 }, { 1, 256 }, { 2, 0 }, { 3, 14 }, { 5, 18 }, { 6, .9f }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 2 } });
          m.scatter("launch pad", "grown:launch pad", in, { { 0, .7f }, { 1, 128 }, { 2, 0 }, { 3, 14 }, { 5, 24 }, { 6, .9f }, { 7, 1 }, { 8, .1f }, { 10, .56f }, { 11, .46f }, { 12, .42f }, { 13, .05f }, { 14, 3 } });
          m.scatter("greenhouses", "grown:space greenhouse", in, { { 0, .9f }, { 1, 32 }, { 2, .2f }, { 3, 14 }, { 5, 9 }, { 6, 1 }, { 7, 1.3f }, { 8, .05f }, { 13, .05f }, { 14, 4 } });
          m.scatter("the great dome", "grown:great dome", in, { { 0, .6f }, { 1, 128 }, { 2, 0 }, { 3, 14 }, { 5, 20 }, { 6, .6f }, { 7, .7f }, { 8, .1f }, { 13, .05f }, { 14, 5 } });
          m.scatter("habitats", "grown:habitat", in, { { 0, .8f }, { 1, 37 }, { 2, 0 }, { 3, 14 }, { 5, 12 }, { 6, .9f }, { 7, 1.1f }, { 8, .1f }, { 13, .1f }, { 14, 6 } });
          m.scatter("a reactor", "grown:reactor", in, { { 0, .6f }, { 1, 85 }, { 2, 0 }, { 3, 14 }, { 5, 9 }, { 6, .9f }, { 7, 1.1f }, { 8, .1f }, { 13, .05f }, { 14, 7 } });
          m.scatter("solar fields", "grown:solar field", in, { { 0, .6f }, { 1, 30 }, { 2, .2f }, { 3, 14 }, { 5, 9 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 8 } });
          m.scatter("eight wheelers", "grown:eight wheeled rover", l, { { 0, .6f }, { 1, 47 }, { 2, 0 }, { 3, 18 }, { 5, 4 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 9 } });
          m.scatter("the old rovers", "grown:rover", out, { { 0, .6f }, { 1, 64 }, { 2, 0 }, { 3, 20 }, { 5, 2 }, { 6, .9f }, { 7, 1.2f }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 10 } });
          m.scatter("settlers", "grown:crew of three", in, { { 0, .6f }, { 1, 26 }, { 2, .2f }, { 3, 16 }, { 5, 1.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 11 } });
          m.scatter("robots", "grown:robot", in, { { 0, .5f }, { 1, 21 }, { 2, 0 }, { 3, 16 }, { 5, .8f }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .2f }, { 14, 12 } });
          m.scatter("crates", "grown:space crates", in, { { 0, .6f }, { 1, 24 }, { 2, .3f }, { 3, 14 }, { 5, 3 }, { 6, .6f }, { 7, 1 }, { 8, 0 }, { 13, .3f }, { 14, 13 } });
          m.scatter("a capsule that came down", "grown:burnt capsule", out, { { 0, .5f }, { 1, 102 }, { 2, 0 }, { 3, 18 }, { 5, 2 }, { 6, .9f }, { 7, 1.1f }, { 8, .08f }, { 9, 1 }, { 14, 14 } });
          m.scatter("a wreck", "grown:wrecked ship", out, { { 0, .5f }, { 1, 256 }, { 2, 0 }, { 3, 16 }, { 5, 14 }, { 6, .9f }, { 7, 1.2f }, { 8, 1.2f }, { 9, .8f }, { 10, .60f }, { 11, .44f }, { 12, .36f }, { 13, .1f }, { 14, 15 } });
          m.scatter("boulders", "grown:iron asteroid", out, { { 0, .5f }, { 1, 24 }, { 2, .5f }, { 3, 45 }, { 5, .5f }, { 6, .05f }, { 7, .20f }, { 8, .8f }, { 9, .6f }, { 13, .3f }, { 14, 16 } });
          m.scatter("stones", "mesh:stone", out, { { 0, .5f }, { 1, 6 }, { 2, .6f }, { 3, 50 }, { 5, 0 }, { 6, .6f }, { 7, 2 }, { 8, .15f }, { 9, .7f }, { 10, .90f }, { 11, .55f }, { 12, .38f }, { 13, .3f }, { 14, 17 } });
          lives(m, "dust in the wind", LI_SPECKS, -1, 18, 1, .5f, 1, 0xf0c090);
      } },
    { "the asteroid belt", SKY_NEBULA,
      [](Mk& m) {
          const int h = cratered(m, m.node(N_MATH, "lumpy", {}, m.node(N_NOISE, "lumps", { { 0, 3 }, { 1, 200 }, { 2, 5 }, { 3, .5f }, { 5, -34 }, { 6, 40 }, { 7, 5 } }), m.node(N_NOISE, "rough", { { 0, 2 }, { 1, 43 }, { 2, 4 }, { 5, -2 }, { 6, 5 }, { 7, 9 } })), 200, 24, 11);
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 14 }, { 2, 26 } }, h), veins = m.node(N_LEVELS, "along the veins", { { 0, .5f }, { 1, .85f } }, m.node(N_NOISE, "veins", { { 0, 2 }, { 1, 85 }, { 2, 3 }, { 5, 0 }, { 6, 1 }, { 7, 13 } }));
          m.world(h, 0x5c544e);
          m.paint("grit", -1, 0x6c625a, 0x504844, 2, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 43 }, { 7, 5 } }));
          m.paint("bare rock", m.node(N_SLOPE, "steep", { { 1, 24 }, { 2, 42 } }, h), 0x443e3c, 0x5c5048, 5);
          m.paint("ore", veins, 0x70503c, 0x584c5c, 5, .5f);
          m.scatter("miners at work", "grown:mining ship", l, { { 0, .8f }, { 1, 51 }, { 2, 0 }, { 3, 18 }, { 5, 11 }, { 6, .8f }, { 7, 1.1f }, { 8, .2f }, { 9, .8f }, { 13, .15f }, { 14, 2 } });
          m.scatter("tanks", "grown:fuel tanks", l, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 14 }, { 5, 9 }, { 6, .8f }, { 7, 1 }, { 8, .2f }, { 13, .1f }, { 14, 3 } });
          m.scatter("crates", "grown:space crates", l, { { 0, .6f }, { 1, 32 }, { 2, .4f }, { 3, 16 }, { 5, 3 }, { 6, .7f }, { 7, 1.1f }, { 8, .05f }, { 9, .8f }, { 13, .3f }, { 14, 4 } });
          m.scatter("beacons", "grown:beacon", l, { { 0, .7f }, { 1, 47 }, { 2, 0 }, { 3, 24 }, { 5, 1.5f }, { 6, .9f }, { 7, 1.3f }, { 8, 0 }, { 13, .1f }, { 14, 5 } });
          m.scatter("miners", "grown:crew of three", l, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 18 }, { 5, 1.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 6 } });
          m.scatter("crystals in the ore", "grown:crystal spire", veins, { { 0, .6f }, { 1, 24 }, { 2, .4f }, { 3, 60 }, { 5, 2 }, { 6, .25f }, { 7, .7f }, { 8, .3f }, { 9, .8f }, { 13, .3f }, { 14, 7 } });
          m.scatter("rocks", "grown:asteroid", -1, { { 0, .5f }, { 1, 15 }, { 2, .4f }, { 3, 60 }, { 5, .5f }, { 6, .1f }, { 7, .3f }, { 8, .4f }, { 9, .7f }, { 13, .3f }, { 14, 8 } });
          m.scatter("asteroids", "grown:asteroid", -1, { { 0, .5f }, { 1, 47 }, { 2, .5f }, { 3, 90 }, { 5, 0 }, { 6, .3f }, { 7, 1.5f }, { 8, 0 }, { 13, .3f }, { 14, 9 }, { 15, 240 } });
          m.scatter("iron ones", "grown:iron asteroid", -1, { { 0, .6f }, { 1, 64 }, { 2, .2f }, { 3, 90 }, { 5, 0 }, { 6, .3f }, { 7, 2 }, { 8, 0 }, { 13, .3f }, { 14, 10 }, { 15, 250 } });
          m.scatter("ice", "grown:ice asteroid", -1, { { 0, .5f }, { 1, 85 }, { 2, .2f }, { 3, 90 }, { 5, 0 }, { 6, .3f }, { 7, 1.2f }, { 8, 0 }, { 13, .2f }, { 14, 11 }, { 15, 250 } });
          m.scatter("ones worth having", "grown:asteroid with veins", -1, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, .3f }, { 7, 1.1f }, { 8, 0 }, { 13, .2f }, { 14, 12 }, { 15, 160 } });
          m.scatter("rubble", "grown:rubble in space", -1, { { 0, .5f }, { 1, 64 }, { 2, .5f }, { 3, 90 }, { 5, 0 }, { 6, .5f }, { 7, 1.5f }, { 8, 0 }, { 13, .3f }, { 14, 13 }, { 15, 220 } });
          m.scatter("a hauler", "grown:cargo hauler", -1, { { 0, .7f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, .9f }, { 7, 1.2f }, { 8, 0 }, { 13, .1f }, { 14, 14 }, { 15, 110 } });
          m.scatter("a star whale", "grown:star whale", -1, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, .9f }, { 7, 1.4f }, { 8, 0 }, { 13, .1f }, { 14, 15 }, { 15, 150 } });
          lives(m, "grains of dust", LI_SPECKS, -1, 14, 1, .5f, 1, 0xc8b8d8);
      } },
    { "the skin of a great ship", SKY_GALAXY,
      [](Mk& m) {
          const int blocks = m.node(N_CELLS, "plates of the hull", { { 0, 2 }, { 1, 37 }, { 2, .25f }, { 3, 0 }, { 4, 5 }, { 5, 3 } }), more = m.node(N_CELLS, "smaller plates", { { 0, 2 }, { 1, 13 }, { 2, .15f }, { 3, 0 }, { 4, 1.6f }, { 5, 8 } });
          const int flat = m.node(N_MATH, "one on the other", {}, m.node(N_TERRACE, "in steps", { { 0, 1.7f }, { 1, 1 }, { 2, 1 } }, blocks), m.node(N_TERRACE, "in small steps", { { 0, .55f }, { 1, 1 }, { 2, 1 } }, more));
          const int trench = m.node(N_PATH, "the trench", { { 0, 0 }, { 1, 1 }, { 2, 26 }, { 3, 2 }, { 4, 0 }, { 5, 256 }, { 6, 3 } }), gaps = m.node(N_PATH, "service trenches", { { 0, 1 }, { 1, 3 }, { 2, 6 }, { 3, 1 }, { 4, 0 }, { 5, 256 }, { 6, 5 } });
          const int h = m.node(N_MATH, "cut by the trench", { { 0, 1 } }, m.node(N_MATH, "cut by the small ones", { { 0, 1 } }, flat, m.node(N_LEVELS, "how deep the small ones are", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 5 } }, gaps)), m.node(N_LEVELS, "how deep the trench is", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 27 } }, trench));
          const int either = m.node(N_MATH, "any trench", { { 0, 4 } }, trench, gaps), top = m.node(N_CHANGE, "on top", {}, either);
          m.world(h, 0x484c54);
          m.paint("what lies under them", -1, 0x565a62, 0x3c4048, 4, 0, m.node(N_CELLS, "which plate", { { 0, 2 }, { 1, 13 }, { 2, .15f }, { 3, 0 }, { 4, 1 }, { 5, 21 } }));
          m.paint("walls", m.node(N_SLOPE, "steep", { { 1, 30 }, { 2, 50 } }, h), 0x5c6068, 0x4c5058, 5, 0);
          m.paint("down in the trench", trench, 0x50545c, 0x64686e, 4, .3f);
          m.scatter("the bridge", "grown:hull tower", top, { { 0, 1 }, { 1, 256 }, { 2, 0 }, { 3, 40 }, { 5, 24 }, { 6, 2 }, { 7, 2.4f }, { 8, 1 }, { 13, 0 }, { 14, 2 } });
          m.scatter("towers", "grown:hull tower", top, { { 0, .7f }, { 1, 64 }, { 2, .2f }, { 3, 40 }, { 5, 9 }, { 6, .4f }, { 7, 1 }, { 8, .6f }, { 13, .15f }, { 14, 3 } });
          m.scatter("turrets", "grown:gun turret", top, { { 0, .8f }, { 1, 47 }, { 2, 0 }, { 3, 40 }, { 5, 6 }, { 6, .8f }, { 7, 1.6f }, { 8, .2f }, { 13, .1f }, { 14, 4 } });
          m.scatter("plates of steel", "grown:hull plates", top, { { 0, 1 }, { 1, 12 }, { 2, 0 }, { 3, 70 }, { 5, 0 }, { 6, 1 }, { 7, 1.6f }, { 8, .3f }, { 13, .2f }, { 14, 20 } });
          m.scatter("machinery", "grown:crowded hull plates", top, { { 0, .8f }, { 1, 32 }, { 2, .3f }, { 3, 60 }, { 5, 0 }, { 6, 1.1f }, { 7, 1.9f }, { 8, .1f }, { 13, .15f }, { 14, 5 } });
          m.scatter("machinery in the trench", "grown:crowded hull plates", trench, { { 0, 1 }, { 1, 9 }, { 2, 0 }, { 3, 60 }, { 5, 0 }, { 6, .7f }, { 7, 1.2f }, { 8, .2f }, { 13, .15f }, { 14, 6 } });
          m.scatter("dishes", "grown:radio telescope on a moon", top, { { 0, .5f }, { 1, 102 }, { 2, 0 }, { 3, 40 }, { 5, 9 }, { 6, .5f }, { 7, 1 }, { 8, .3f }, { 13, .05f }, { 14, 7 } });
          m.scatter("tanks", "grown:fuel tanks", top, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 40 }, { 5, 7 }, { 6, .7f }, { 7, 1 }, { 8, .3f }, { 13, .1f }, { 14, 8 } });
          m.scatter("a repair crew", "grown:crew of three", top, { { 0, .5f }, { 1, 64 }, { 2, 0 }, { 3, 20 }, { 5, 1.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 9 } });
          m.scatter("fighters", "grown:star fighter", -1, { { 0, .6f }, { 1, 64 }, { 2, .5f }, { 3, 90 }, { 5, 0 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 10 }, { 15, 70 } });
          m.scatter("interceptors", "grown:interceptor", -1, { { 0, .5f }, { 1, 74 }, { 2, .5f }, { 3, 90 }, { 5, 0 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 11 }, { 15, 90 } });
          m.scatter("another of the fleet", "grown:star cruiser", -1, { { 0, .8f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, .5f }, { 7, .8f }, { 8, 0 }, { 13, .1f }, { 14, 12 }, { 15, 240 } });
      } },
    { "the ice moon", SKY_RINGS,
      [](Mk& m) {
          const int cracks = m.node(N_CELLS, "cracks", { { 0, 1 }, { 1, 74 }, { 2, 1 }, { 3, 0 }, { 4, 1 }, { 5, 4 } }), open_ = m.node(N_LEVELS, "along the cracks", { { 0, .06f }, { 1, .50f }, { 2, 1 }, { 3, 0 } }, m.node(N_WARP, "crooked", { { 0, 9 }, { 1, 32 } }, cracks)), by = m.node(N_BAND, "beside the cracks", { { 0, .55f }, { 1, .93f }, { 2, .10f } }, m.node(N_WARP, "as crooked", { { 0, 9 }, { 1, 32 } }, cracks));
          const int plain = m.node(N_MATH, "ridges beside them", {}, m.node(N_NOISE, "plain", { { 1, 256 }, { 2, 5 }, { 5, -6 }, { 6, 16 }, { 7, 8 } }), m.node(N_LEVELS, "pressed up", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 2.6f } }, by));
          const int h = m.node(N_MATH, "cracked open", { { 0, 1 } }, m.node(N_MATH, "hit by a few", {}, plain, m.node(N_STAMPS, "craters", { { 0, 2 }, { 1, 128 }, { 2, .6f }, { 3, 10 }, { 4, 36 }, { 6, 8 }, { 7, .5f }, { 8, 7 } })), m.node(N_LEVELS, "how deep they are", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 9 } }, open_));
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 12 }, { 2, 22 } }, h);
          m.world(h, 0xb4c4d0);
          m.paint("ice", -1, 0xc0ced8, 0x98b0c0, 3, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 64 }, { 7, 5 } }));
          m.paint("what comes up through it", by, 0xa47c68, 0xb49884, 3, .6f);
          m.paint("deep ice", open_, 0x2c6c90, 0x4488a4, 3, .3f);
          m.scatter("geysers", "grown:geyser", by, { { 0, .7f }, { 1, 47 }, { 2, .2f }, { 3, 40 }, { 5, 5 }, { 6, .6f }, { 7, 2.4f }, { 8, .1f }, { 13, 0 }, { 14, 2 } });
          m.scatter("ice crystals", "grown:crystal spire", open_, { { 0, .6f }, { 1, 14 }, { 2, .4f }, { 3, 70 }, { 5, 1 }, { 6, .15f }, { 7, .6f }, { 8, .3f }, { 9, .7f }, { 14, 3 } });
          m.scatter("a lander", "grown:moon lander", l, { { 0, .7f }, { 1, 102 }, { 2, 0 }, { 3, 12 }, { 5, 6 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 4 } });
          m.scatter("habitats on the ice", "grown:habitat", l, { { 0, .6f }, { 1, 128 }, { 2, 0 }, { 3, 12 }, { 5, 11 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 5 } });
          m.scatter("rovers", "grown:crew rover", l, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 18 }, { 5, 4 }, { 6, .95f }, { 7, 1.1f }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 6 } });
          m.scatter("someone out there", "grown:astronaut", l, { { 0, .5f }, { 1, 43 }, { 2, .3f }, { 3, 18 }, { 5, .6f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .05f }, { 14, 7 } });
          m.scatter("blocks of ice", "grown:ice asteroid", -1, { { 0, .5f }, { 1, 24 }, { 2, .6f }, { 3, 45 }, { 5, .5f }, { 6, .06f }, { 7, .3f }, { 8, .35f }, { 9, .6f }, { 13, .15f }, { 14, 8 } });
          m.scatter("ice spikes", "mesh:ice", l, { { 0, .5f }, { 1, 19 }, { 2, .6f }, { 3, 30 }, { 5, .5f }, { 6, .5f }, { 7, 1.8f }, { 8, .15f }, { 13, .2f }, { 14, 9 } });
          m.scatter("meteorites", "grown:old meteorite", l, { { 0, .5f }, { 1, 85 }, { 2, 0 }, { 3, 10 }, { 5, 5 }, { 6, .5f }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 10, .72f }, { 11, .78f }, { 12, .84f }, { 14, 10 } });
          m.scatter("a probe passing", "grown:deep space probe", -1, { { 0, .7f }, { 1, 170 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, 1 }, { 7, 1.3f }, { 8, 0 }, { 13, 0 }, { 14, 11 }, { 15, 30 } });
          m.scatter("a ring station", "grown:ring station", -1, { { 0, .6f }, { 1, 256 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, .8f }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 12 }, { 15, 220 } });
          lives(m, "ice in the air", LI_SPECKS, -1, 20, 1, .5f, 1, 0xe8f4ff);
      } },
    { "behind the star gate", SKY_HOLE,
      [](Mk& m) {
          const int hills = m.node(N_WARP, "twisted", { { 0, 26 }, { 1, 85 } }, m.node(N_NOISE, "hills", { { 0, 4 }, { 1, 170 }, { 2, 4 }, { 3, .42f }, { 5, -8 }, { 6, 30 }, { 7, 17 } })), pools = m.node(N_MATH, "pools", {}, hills, m.node(N_STAMPS, "bowls", { { 0, 4 }, { 1, 102 }, { 2, .7f }, { 3, 14 }, { 4, 34 }, { 6, 9 }, { 7, .4f }, { 8, 6 } }));
          const int site = m.node(N_STAMPS, "where the gate stands", { { 0, 3 }, { 1, 170 }, { 2, .9f }, { 3, 19 }, { 4, 27 }, { 5, .5f }, { 6, 1 }, { 7, 0 }, { 8, 9 } }), h = m.node(N_BLEND, "level round the gate", { { 1, 9 } }, pools, -1, site);
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 22 }, { 2, 36 } }, h), dry = m.node(N_BAND, "not in the pools", { { 0, .5f }, { 1, 1000 }, { 2, .4f } }, h), wild = m.node(N_MATH, "away from the gate", { { 0, 1 } }, m.node(N_MATH, "dry and level", { { 0, 2 } }, l, dry), site), gate = m.node(N_MATH, "at the gate", { { 0, 2 } }, l, site);
          m.world(h, 0x4c3c54, 0, 0x28c8a8, true);
          m.paint("alien moss", -1, 0x8c6098, 0x547890, 1, .4f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 64 }, { 7, 5 } }));
          m.paint("red where it is high", m.node(N_BAND, "high up", { { 0, 17 }, { 1, 1000 }, { 2, 6 } }, h), 0xb84c60, 0x944470, 1, .5f);
          m.paint("rock", m.node(N_SLOPE, "steep", { { 1, 30 }, { 2, 46 } }, h), 0x3c3444, 0x504458, 5);
          m.paint("old paving", gate, 0x5c5864, 0x48444c, 4, .4f);
          m.scatter("the gate", "grown:star gate", gate, { { 0, 1 }, { 1, 170 }, { 2, 0 }, { 3, 20 }, { 5, 7 }, { 6, 1.2f }, { 7, 1.4f }, { 8, .1f }, { 13, 0 }, { 14, 2 } });
          m.scatter("monoliths", "grown:ring of monoliths", l, { { 0, .6f }, { 1, 102 }, { 2, 0 }, { 3, 16 }, { 5, 11 }, { 6, .8f }, { 7, 1.4f }, { 8, .4f }, { 13, .05f }, { 14, 3 } });
          m.scatter("a gate that no longer works", "grown:dead star gate", wild, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 18 }, { 5, 7 }, { 6, .8f }, { 7, 1.2f }, { 8, 1 }, { 9, .8f }, { 13, .1f }, { 14, 4 } });
          m.scatter("relics", "grown:relic", l, { { 0, .6f }, { 1, 64 }, { 2, 0 }, { 3, 18 }, { 5, 4 }, { 6, .7f }, { 7, 1.3f }, { 8, .05f }, { 13, .05f }, { 14, 5 } });
          m.scatter("hives", "grown:hive", wild, { { 0, .6f }, { 1, 64 }, { 2, .2f }, { 3, 24 }, { 5, 8 }, { 6, .6f }, { 7, 1.4f }, { 8, .4f }, { 13, .15f }, { 14, 6 } });
          m.scatter("something long dead", "grown:alien skeleton", wild, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 18 }, { 5, 6 }, { 6, .7f }, { 7, 1.6f }, { 8, .1f }, { 9, 1 }, { 13, .1f }, { 14, 7 } });
          m.scatter("bulb trees", "grown:bulb tree", wild, { { 0, .6f }, { 1, 24 }, { 2, .7f }, { 3, 32 }, { 5, 2 }, { 6, .7f }, { 7, 1.6f }, { 8, .05f }, { 13, .3f }, { 14, 8 } });
          m.scatter("orange bulb trees", "grown:orange bulb tree", wild, { { 0, .5f }, { 1, 30 }, { 2, .8f }, { 3, 32 }, { 5, 2 }, { 6, .7f }, { 7, 1.5f }, { 8, .05f }, { 13, .2f }, { 14, 9 } });
          m.scatter("crystal spires", "grown:red crystal spire", wild, { { 0, .5f }, { 1, 37 }, { 2, .3f }, { 3, 40 }, { 5, 2 }, { 6, .4f }, { 7, 1.6f }, { 8, .3f }, { 13, .15f }, { 14, 10 } });
          m.scatter("tentacles", "grown:tentacles", wild, { { 0, .5f }, { 1, 19 }, { 2, .6f }, { 3, 40 }, { 5, 1 }, { 6, .5f }, { 7, 1.5f }, { 8, .03f }, { 13, .3f }, { 14, 11 } });
          m.scatter("red weed", "grown:red weed", wild, { { 0, .5f }, { 1, 13 }, { 2, .8f }, { 3, 50 }, { 5, .5f }, { 6, .25f }, { 7, .9f }, { 8, .03f }, { 13, .3f }, { 14, 12 } });
          m.scatter("spiral plants", "grown:spiral plant", wild, { { 0, .5f }, { 1, 14 }, { 2, .7f }, { 3, 40 }, { 5, .8f }, { 6, .4f }, { 7, 1.2f }, { 8, .02f }, { 13, .3f }, { 14, 13 } });
          m.scatter("eye stalks", "grown:eye stalks", wild, { { 0, .5f }, { 1, 26 }, { 2, .5f }, { 3, 36 }, { 5, .8f }, { 6, .5f }, { 7, 1.2f }, { 8, .03f }, { 13, .2f }, { 14, 14 } });
          m.scatter("spore pods", "grown:spore pods", wild, { { 0, .5f }, { 1, 22 }, { 2, .6f }, { 3, 40 }, { 5, .8f }, { 6, .4f }, { 7, 1.1f }, { 8, .03f }, { 13, .3f }, { 14, 15 } });
          m.scatter("eggs", "grown:alien eggs", wild, { { 0, .5f }, { 1, 34 }, { 2, .5f }, { 3, 26 }, { 5, 1 }, { 6, .7f }, { 7, 1.3f }, { 8, .05f }, { 9, .7f }, { 13, .15f }, { 14, 16 } });
          m.scatter("they came to look", "grown:visitors", gate, { { 0, .8f }, { 1, 17 }, { 2, 0 }, { 3, 18 }, { 5, 1 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 17 } });
          m.scatter("our own", "grown:astronaut", gate, { { 0, .5f }, { 1, 24 }, { 2, 0 }, { 3, 18 }, { 5, .6f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .05f }, { 14, 18 } });
          lives(m, "spores", LI_GLOW, wild, 26, 1, .3f, 1, 0x80ffd8);
          lives(m, "what floats in the air", LI_SPECKS, -1, 20, 1, .5f, 1, 0xd8a8f0, 2);
      } },
};
