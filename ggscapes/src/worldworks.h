// worldworks.h - ready-made worlds where people work and live, and one made of geometry. Included by worlds.h, inside its namespace;
// STARTS lists them at its end.
#pragma once
static const Start AT_WORK[] = {
    { "the refinery", 11,
      [](Mk& m) {
          const int wild = m.node(N_NOISE, "flat country", { { 1, 256 }, { 2, 4 }, { 3, .38f }, { 5, -4 }, { 6, 11 }, { 7, 21 } }), site = m.node(N_STAMPS, "where they built it", { { 0, 3 }, { 1, 512 }, { 2, 1 }, { 3, 176 }, { 4, 200 }, { 5, .05f }, { 6, 1 }, { 7, 0 }, { 8, 4 } });
          const int h = m.node(N_BLEND, "leveled for it", { { 1, 3 } }, wild, -1, site), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 8 }, { 2, 16 } }, h), in = m.node(N_MATH, "on the grounds", { { 0, 2 } }, l, site), out = m.node(N_MATH, "outside", { { 0, 1 } }, l, site);
          m.world(h, 0x8c8468, 0, 0x4c7c80);
          m.paint("dry grass", -1, 0x74784c, 0x9a8c5c, 2, .2f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("concrete and gravel", site, 0x94908a, 0x7c7872, 4, .2f, m.node(N_CELLS, "slabs", { { 0, 2 }, { 1, 10 }, { 2, .05f }, { 3, 0 }, { 4, 1 }, { 5, 3 } }));
          m.paint("oil", m.node(N_LEVELS, "where it dripped", { { 0, .62f }, { 1, .85f } }, m.node(N_MATH, "on the concrete", { { 0, 2 } }, site, m.node(N_NOISE, "spots", { { 1, 32 }, { 2, 4 }, { 5, 0 }, { 6, 1 }, { 7, 12 } }))), 0x4c4844, 0x5c5650, 5, .4f);
          m.roads("the railway", "grown:railway", out, { { 0, 2 }, { 1, 0 }, { 2, 1 }, { 3, .8f }, { 4, 5 }, { 5, .7f } });
          m.roads("roads", "grown:haul road", l, { { 0, 5 }, { 1, .4f }, { 2, .5f }, { 3, .4f }, { 4, 1 }, { 5, .5f } });
          m.scatter("the refinery", "grown:refinery", in, { { 0, 1 }, { 1, 128 }, { 2, 0 }, { 3, 12 }, { 5, 24 }, { 6, 1 }, { 7, 1.25f }, { 8, .1f }, { 13, .05f }, { 14, 2 } });
          m.scatter("a blast furnace", "grown:blast furnace", in, { { 0, 1 }, { 1, 256 }, { 2, 0 }, { 3, 12 }, { 5, 30 }, { 6, 1 }, { 7, 1.2f }, { 8, .1f }, { 13, .05f }, { 14, 3 } });
          m.scatter("chimneys", "grown:striped chimneys", in, { { 0, .8f }, { 1, 170 }, { 2, 0 }, { 3, 12 }, { 5, 14 }, { 6, .7f }, { 7, 1 }, { 8, .2f }, { 13, 0 }, { 14, 4 } });
          m.scatter("storage tanks", "grown:storage tanks", in, { { 0, .8f }, { 1, 102 }, { 2, .2f }, { 3, 12 }, { 5, 28 }, { 6, .7f }, { 7, 1.1f }, { 8, .1f }, { 13, .1f }, { 14, 5 } });
          m.scatter("gas spheres", "grown:gas spheres", in, { { 0, .7f }, { 1, 170 }, { 2, 0 }, { 3, 12 }, { 5, 26 }, { 6, .8f }, { 7, 1 }, { 8, .1f }, { 13, .05f }, { 14, 6 } });
          m.scatter("pipe bridges", "grown:pipe bridge", in, { { 0, .7f }, { 1, 64 }, { 2, 0 }, { 3, 12 }, { 5, 18 }, { 6, .8f }, { 7, 1.2f }, { 8, .1f }, { 13, .1f }, { 14, 7 } });
          m.scatter("silos", "grown:cement silos", in, { { 0, .6f }, { 1, 128 }, { 2, 0 }, { 3, 12 }, { 5, 17 }, { 6, .8f }, { 7, 1.1f }, { 8, .1f }, { 13, .1f }, { 14, 8 } });
          m.scatter("halls", "grown:sawtooth factory", in, { { 0, .6f }, { 1, 128 }, { 2, 0 }, { 3, 12 }, { 5, 30 }, { 6, .8f }, { 7, 1.1f }, { 8, .1f }, { 13, .1f }, { 14, 9 } });
          m.scatter("settling basins", "grown:settling basins", in, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 10 }, { 5, 28 }, { 6, .7f }, { 7, 1 }, { 8, .1f }, { 13, .05f }, { 14, 10 } });
          m.scatter("flares", "grown:gas flare", in, { { 0, .7f }, { 1, 170 }, { 2, 0 }, { 3, 12 }, { 5, 9 }, { 6, .8f }, { 7, 1.1f }, { 8, .1f }, { 13, 0 }, { 14, 11 } });
          m.scatter("heaps", "grown:ore heap and stacker", in, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 12 }, { 5, 28 }, { 6, .8f }, { 7, 1 }, { 8, .1f }, { 13, .1f }, { 14, 12 } });
          m.scatter("containers", "grown:shipping containers", in, { { 0, .6f }, { 1, 64 }, { 2, .5f }, { 3, 10 }, { 5, 13 }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 13 } });
          m.scatter("dust filters", "grown:dust filter", in, { { 0, .5f }, { 1, 74 }, { 2, 0 }, { 3, 10 }, { 5, 9 }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 14 } });
          m.scatter("the water tower", "grown:factory water tower", l, { { 0, .5f }, { 1, 170 }, { 2, 0 }, { 3, 10 }, { 5, 8 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 15 } });
          m.scatter("tank trucks", "grown:tank truck", in, { { 0, .5f }, { 1, 47 }, { 2, .2f }, { 3, 10 }, { 5, 7 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .1f }, { 14, 16 } });
          m.scatter("drums", "grown:rusty drums", in, { { 0, .6f }, { 1, 24 }, { 2, .5f }, { 3, 12 }, { 5, 3 }, { 6, .7f }, { 7, 1.1f }, { 8, 0 }, { 13, .2f }, { 14, 17 } });
          m.scatter("dry bushes", "mesh:bush", out, { { 0, .5f }, { 1, 9 }, { 2, .6f }, { 5, .5f }, { 6, .6f }, { 7, 1.2f }, { 10, 1 }, { 11, .85f }, { 12, .6f }, { 14, 18 } });
          m.roads("power", "grown:high voltage pylons", l, { { 0, 3 }, { 1, 0 }, { 2, 1 }, { 4, 3 } });
      } },
    { "the power valley", 31,
      [](Mk& m) {
          const int hills = m.node(N_NOISE, "hills", { { 0, 0 }, { 1, 256 }, { 2, 5 }, { 3, .42f }, { 5, 2 }, { 6, 62 }, { 7, 14 } }), river = m.node(N_PATH, "the valley", { { 0, 0 }, { 1, 1 }, { 2, 120 }, { 3, 130 }, { 4, 30 }, { 5, 256 }, { 6, 3 } }), low = m.node(N_BLEND, "wide and flat", { { 1, 4 } }, hills, -1, river);
          const int h = m.node(N_MATH, "the river in it", { { 0, 1 } }, low, m.node(N_LEVELS, "how deep it is", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 9 } }, m.node(N_PATH, "the river", { { 0, 0 }, { 1, 1 }, { 2, 17 }, { 3, 14 }, { 4, 30 }, { 5, 256 }, { 6, 3 } })));
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 8 }, { 2, 17 } }, h), dry = m.node(N_MATH, "level and dry", { { 0, 2 } }, l, m.node(N_BAND, "above the river", { { 0, 1.6f }, { 1, 1000 }, { 2, .5f } }, h)), flat = m.node(N_MATH, "down in the valley", { { 0, 2 } }, dry, river), up = m.node(N_MATH, "up on the hills", { { 0, 1 } }, m.node(N_SLOPE, "not too steep", { { 0, 1 }, { 1, 16 }, { 2, 28 } }, h), river);
          const int land = m.world(h, 0x6c8a40, 0, 0x3c7c94), road = m.roads("the road", "grown:country road", dry, { { 0, 4 }, { 1, .2f }, { 2, 1 }, { 3, .7f }, { 4, 4 }, { 5, .2f } });
          const int plant = m.scatter("the nuclear plant", "grown:nuclear plant", m.node(N_MATH, "room for a power plant", { { 0, 2 } }, flat, m.node(N_MATH, "very far from both", { { 0, 2 } }, m.node(N_NEAR, "away from the river", { { 0, 1 }, { 1, 22 }, { 2, 3 } }, land), m.node(N_NEAR, "away from the road", { { 0, 1 }, { 1, 24 }, { 2, 3 } }, road))), { { 0, 1 }, { 1, 102 }, { 2, 0 }, { 3, 14 }, { 5, 30 }, { 6, .32f }, { 7, .36f }, { 8, .3f }, { 13, 0 }, { 14, 2 } });
          const int open_ = m.node(N_MATH, "outside its fence", { { 0, 2 } }, dry, m.node(N_NEAR, "away from the plant", { { 0, 1 }, { 1, 40 }, { 2, 6 } }, plant));
          const int in = m.node(N_MATH, "room for large things", { { 0, 2 } }, m.node(N_MATH, "in the valley, outside the fence", { { 0, 2 } }, flat, open_), m.node(N_MATH, "far from both", { { 0, 2 } }, m.node(N_NEAR, "far from the river", { { 0, 1 }, { 1, 15 }, { 2, 3 } }, land), m.node(N_NEAR, "far from the road", { { 0, 1 }, { 1, 14 }, { 2, 3 } }, road)));
          const int by = m.node(N_MATH, "room for small things", { { 0, 2 } }, open_, m.node(N_MATH, "off both", { { 0, 2 } }, m.node(N_NEAR, "off the river", { { 0, 1 }, { 1, 9 }, { 2, 3 } }, land), m.node(N_NEAR, "off the road", { { 0, 1 }, { 1, 8 }, { 2, 3 } }, road)));
          m.paint("meadow", -1, 0x5f8a3c, 0x92984c, 2, 0, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("rock", m.node(N_SLOPE, "steep", { { 1, 32 }, { 2, 46 } }, h), 0x7c776f, 0x615d58, 5);
          m.paint("banks", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .8f }, { 2, .6f } }, h), 0xa89c7c, 0xb8ab8c, 6);
          m.scatter("the solar tower", "grown:solar tower", in, { { 0, 1 }, { 1, 256 }, { 2, 0 }, { 3, 12 }, { 5, 30 }, { 6, .38f }, { 7, .42f }, { 8, .1f }, { 13, 0 }, { 14, 3 } });
          m.scatter("cooling towers", "grown:cooling towers", in, { { 0, 1 }, { 1, 170 }, { 2, 0 }, { 3, 14 }, { 5, 26 }, { 6, .32f }, { 7, .38f }, { 8, .3f }, { 13, 0 }, { 14, 14 } });
          m.scatter("a gas station", "grown:gas station", by, { { 0, .8f }, { 1, 128 }, { 2, 0 }, { 3, 12 }, { 5, 20 }, { 6, 1 }, { 7, 1.1f }, { 8, .1f }, { 13, 0 }, { 14, 15 } });
          m.scatter("a coal power plant", "grown:coal power plant", in, { { 0, .7f }, { 1, 170 }, { 2, 0 }, { 3, 14 }, { 5, 28 }, { 6, .33f }, { 7, .38f }, { 8, .3f }, { 13, 0 }, { 14, 16 } });
          m.scatter("car chargers", "grown:car chargers", by, { { 0, .8f }, { 1, 74 }, { 2, 0 }, { 3, 12 }, { 5, 8 }, { 6, 1 }, { 7, 1.1f }, { 8, .1f }, { 13, 0 }, { 14, 17 } });
          m.scatter("transformers", "grown:transformer", by, { { 0, .7f }, { 1, 43 }, { 2, .3f }, { 3, 14 }, { 5, 3 }, { 6, .9f }, { 7, 1.2f }, { 8, .1f }, { 13, .1f }, { 14, 18 } });
          m.scatter("mirror troughs", "grown:mirror troughs", in, { { 0, .8f }, { 1, 74 }, { 2, .5f }, { 3, 10 }, { 5, 24 }, { 6, .7f }, { 7, .85f }, { 8, .1f }, { 13, 0 }, { 14, 4 } });
          m.scatter("solar trackers", "grown:solar trackers", in, { { 0, .8f }, { 1, 51 }, { 2, .5f }, { 3, 12 }, { 5, 15 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 5 } });
          m.scatter("batteries", "grown:battery storage", by, { { 0, .8f }, { 1, 74 }, { 2, 0 }, { 3, 10 }, { 5, 16 }, { 6, .9f }, { 7, 1.1f }, { 8, .1f }, { 13, 0 }, { 14, 6 } });
          m.scatter("substations", "grown:substation", in, { { 0, .8f }, { 1, 74 }, { 2, 0 }, { 3, 10 }, { 5, 24 }, { 6, .9f }, { 7, 1.1f }, { 8, .1f }, { 13, 0 }, { 14, 7 } });
          m.scatter("steam out of the ground", "grown:geothermal wells", in, { { 0, .7f }, { 1, 85 }, { 2, 0 }, { 3, 12 }, { 5, 24 }, { 6, .8f }, { 7, 1 }, { 8, .1f }, { 13, .05f }, { 14, 8 } });
          m.scatter("wind turbines", "grown:wind turbine", up, { { 0, .7f }, { 1, 85 }, { 2, 0 }, { 3, 24 }, { 5, 9 }, { 6, .9f }, { 7, 1.2f }, { 8, .5f }, { 13, 0 }, { 14, 9 } });
          m.scatter("small ones", "grown:vertical wind turbine", up, { { 0, .5f }, { 1, 51 }, { 2, .4f }, { 3, 22 }, { 5, 5 }, { 6, .8f }, { 7, 1.2f }, { 8, .2f }, { 13, .05f }, { 14, 10 } });
          m.scatter("water wheels", "grown:water wheel", m.node(N_BAND, "at the water", { { 0, .1f }, { 1, 1.2f }, { 2, .3f } }, h), { { 0, .6f }, { 1, 64 }, { 2, 0 }, { 3, 40 }, { 4, 0 }, { 5, 6 }, { 6, .8f }, { 7, 1.1f }, { 8, .6f }, { 13, .1f }, { 14, 11 } });
          m.scatter("firs", "grown:spruce", up, { { 0, .6f }, { 1, 14 }, { 2, .9f }, { 3, 40 }, { 5, 2 }, { 6, .6f }, { 7, 1.1f }, { 14, 12 } });
          m.scatter("daisies", "grown:daisies", dry, { { 0, .5f }, { 1, 9 }, { 2, .8f }, { 5, 0 }, { 6, .8f }, { 7, 1.3f }, { 14, 13 } });
          m.roads("high voltage", "grown:high voltage pylons", l, { { 0, 4 }, { 1, .1f }, { 2, 1 }, { 4, 3 } });
      } },
    { "the factory floor", 21,
      [](Mk& m) {
          const int h = m.node(N_VALUE, "flat", { { 0, 0 } }), lane = m.node(N_MATH, "the lanes", { { 0, 4 } }, m.node(N_PATH, "lanes one way", { { 0, 0 }, { 1, 4 }, { 2, 5 }, { 3, .5f }, { 4, 0 }, { 5, 256 }, { 6, 3 } }), m.node(N_PATH, "and the other", { { 0, 1 }, { 1, 4 }, { 2, 5 }, { 3, .5f }, { 4, 0 }, { 5, 256 }, { 6, 5 } }));
          const int edge = m.node(N_MATH, "their edges", { { 0, 4 } }, m.node(N_PATH, "edges one way", { { 0, 0 }, { 1, 4 }, { 2, 6 }, { 3, .5f }, { 4, 0 }, { 5, 256 }, { 6, 3 } }), m.node(N_PATH, "edges the other way", { { 0, 1 }, { 1, 4 }, { 2, 6 }, { 3, .5f }, { 4, 0 }, { 5, 256 }, { 6, 5 } })), wide = m.node(N_MATH, "kept clear", { { 0, 4 } }, m.node(N_PATH, "clear one way", { { 0, 0 }, { 1, 4 }, { 2, 13 }, { 3, 1 }, { 4, 0 }, { 5, 256 }, { 6, 3 } }), m.node(N_PATH, "clear the other way", { { 0, 1 }, { 1, 4 }, { 2, 13 }, { 3, 1 }, { 4, 0 }, { 5, 256 }, { 6, 5 } }));
          const int bays = m.node(N_CHANGE, "between the lanes", {}, wide);
          m.world(h, 0x9ca09c);
          m.paint("the floor", -1, 0xa4aaa6, 0x949a98, 2, 0, m.node(N_CELLS, "slabs", { { 0, 2 }, { 1, 8 }, { 2, 0 }, { 3, 0 }, { 4, 1 }, { 5, 3 } }));
          m.paint("yellow lines", edge, 0xe0b02c, 0xe0b02c, 4, 0);
          m.paint("lanes", lane, 0x7c868a, 0x747e82, 5, 0);
          m.paint("oil on the floor", m.node(N_LEVELS, "where it dripped", { { 0, .66f }, { 1, .9f } }, m.node(N_NOISE, "spots", { { 1, 20 }, { 2, 4 }, { 5, 0 }, { 6, 1 }, { 7, 12 } })), 0x5c5e5c, 0x6c6c68, 6, .4f);
          m.scatter("assembly lines", "grown:assembly line", bays, { { 0, 1 }, { 1, 43 }, { 2, 0 }, { 5, 10 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 2 } });
          m.scatter("white lines", "grown:white assembly line", bays, { { 0, .7f }, { 1, 51 }, { 2, 0 }, { 5, 8 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 3 } });
          m.scatter("welding cells", "grown:welding cell", bays, { { 0, .9f }, { 1, 37 }, { 2, .2f }, { 5, 6 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 4 } });
          m.scatter("presses", "grown:stamping press", bays, { { 0, .7f }, { 1, 43 }, { 2, .3f }, { 5, 5 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 13, .1f }, { 14, 5 } });
          m.scatter("a steel mill", "grown:ladle of steel", bays, { { 0, .5f }, { 1, 102 }, { 2, 0 }, { 5, 8 }, { 6, 1 }, { 7, 1.2f }, { 8, 0 }, { 13, .05f }, { 14, 6 } });
          m.scatter("printing presses", "grown:printing press", bays, { { 0, .6f }, { 1, 64 }, { 2, 0 }, { 5, 10 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 7 } });
          m.scatter("bottling lines", "grown:bottling line", bays, { { 0, .6f }, { 1, 64 }, { 2, 0 }, { 5, 8 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 8 } });
          m.scatter("racks", "grown:pallet racks", bays, { { 0, .8f }, { 1, 43 }, { 2, .4f }, { 5, 9 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 9 } });
          m.scatter("milling machines", "grown:milling machine", bays, { { 0, .8f }, { 1, 24 }, { 2, .5f }, { 5, 4 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .05f }, { 14, 10 } });
          m.scatter("lathes", "grown:metal lathe", bays, { { 0, .7f }, { 1, 20 }, { 2, .5f }, { 5, 2.5f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 11 } });
          m.scatter("power hammers", "grown:power hammer", bays, { { 0, .5f }, { 1, 43 }, { 2, .2f }, { 5, 4 }, { 6, .9f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 12 } });
          m.scatter("coils", "grown:steel coils", bays, { { 0, .6f }, { 1, 34 }, { 2, .4f }, { 5, 4 }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 13 } });
          m.scatter("control desks", "grown:control desk", bays, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 5, 4 }, { 6, .7f }, { 7, .8f }, { 8, 0 }, { 13, .05f }, { 14, 14 } });
          m.scatter("workbenches", "grown:workbench", bays, { { 0, .7f }, { 1, 17 }, { 2, .3f }, { 5, 2 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 15 } });
          m.scatter("drills", "grown:pillar drill", bays, { { 0, .5f }, { 1, 17 }, { 2, .3f }, { 5, 1.5f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 16 } });
          m.scatter("boxes", "grown:boxes on a pallet", bays, { { 0, .6f }, { 1, 14 }, { 2, .5f }, { 5, 1.5f }, { 6, .8f }, { 7, 1.1f }, { 8, 0 }, { 13, .15f }, { 14, 17 } });
          m.scatter("forklifts", "grown:forklift", lane, { { 0, .6f }, { 1, 32 }, { 2, 0 }, { 5, 3 }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 18 } });
          m.scatter("gears", "grown:train of gears", bays, { { 0, .4f }, { 1, 51 }, { 2, 0 }, { 5, 4 }, { 6, .6f }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 19 } });
      } },
    { "the suburb", 10,
      [](Mk& m) {
          const int h = m.node(N_NOISE, "gentle rises", { { 1, 256 }, { 2, 3 }, { 3, .35f }, { 5, 0 }, { 6, 9 }, { 7, 12 } }), l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 9 }, { 2, 17 } }, h);
          m.world(h, 0x6c9440);
          m.paint("lawns", -1, 0x64963c, 0x74a448, 2, 0, m.node(N_CHANGE, "back and forth", { { 0, 6 } }, m.node(N_WAVES, "the mowers", { { 0, 9 }, { 1, 2 }, { 2, 0 }, { 3, 0 } })));
          const int houses = m.scatter("houses", "grown:suburban house", l, { { 0, .9f }, { 1, 47 }, { 2, 0 }, { 3, 10 }, { 5, 16 }, { 6, .95f }, { 7, 1.05f }, { 8, .15f }, { 13, .15f }, { 14, 2 } });
          m.scatter("bungalows", "grown:yellow bungalow", l, { { 0, .8f }, { 1, 51 }, { 2, 0 }, { 3, 10 }, { 5, 16 }, { 6, .95f }, { 7, 1.05f }, { 8, .15f }, { 13, .15f }, { 14, 3 } });
          m.scatter("blue houses", "grown:blue family house", l, { { 0, .7f }, { 1, 57 }, { 2, 0 }, { 3, 10 }, { 5, 16 }, { 6, .95f }, { 7, 1.05f }, { 8, .15f }, { 13, .15f }, { 14, 4 } });
          m.scatter("row houses", "grown:pastel row houses", l, { { 0, .4f }, { 1, 102 }, { 2, 0 }, { 3, 8 }, { 5, 16 }, { 6, 1 }, { 7, 1.1f }, { 8, .15f }, { 13, .05f }, { 14, 5 } });
          m.scatter("somebody did well", "grown:modern villa", l, { { 0, .5f }, { 1, 128 }, { 2, 0 }, { 3, 8 }, { 5, 16 }, { 6, 1 }, { 7, 1.1f }, { 8, .1f }, { 13, 0 }, { 14, 6 } });
          m.scatter("flats", "grown:flats with balconies", l, { { 0, .4f }, { 1, 128 }, { 2, 0 }, { 3, 8 }, { 5, 17 }, { 6, 1 }, { 7, 1.1f }, { 8, .1f }, { 13, .05f }, { 14, 7 } });
          const int streets = m.roads("streets", "grown:city street", m.node(N_NEAR, "around the houses", { { 1, 17 }, { 2, 18 } }, houses), { { 0, 9 }, { 1, .5f }, { 2, .5f }, { 3, .3f }, { 4, 3 }, { 5, .3f } });
          const int side = m.node(N_MATH, "level, by the street", { { 0, 2 } }, l, m.node(N_NEAR, "beside the streets", { { 1, 3 }, { 2, 6 } }, streets)), yard = m.node(N_MATH, "away from the street", { { 0, 2 } }, l, m.node(N_NEAR, "not on it", { { 0, 1 }, { 1, 6 }, { 2, 9 } }, streets));
          m.scatter("street lamps", "grown:old street lamp", side, { { 0, .8f }, { 1, 19 }, { 2, 0 }, { 3, 14 }, { 5, .5f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 8 } });
          m.scatter("letter boxes", "grown:letter box", side, { { 0, .6f }, { 1, 21 }, { 2, 0 }, { 3, 14 }, { 5, .4f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .3f }, { 14, 9 } });
          m.scatter("trash day", "grown:trash cans", side, { { 0, .6f }, { 1, 24 }, { 2, 0 }, { 3, 14 }, { 5, 1.6f }, { 6, .7f }, { 7, 1 }, { 8, 0 }, { 13, .1f }, { 14, 10 } });
          m.scatter("hydrants", "grown:fire hydrant", side, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 14 }, { 5, .4f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 11 } });
          m.scatter("parked cars", "grown:sedan", side, { { 0, .5f }, { 1, 26 }, { 2, 0 }, { 3, 12 }, { 5, 2.6f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 9, 1 }, { 13, .8f }, { 14, 12 } });
          m.scatter("fences", "grown:white picket fence", yard, { { 0, .6f }, { 1, 14 }, { 2, .2f }, { 3, 12 }, { 5, 3 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 9, .8f }, { 13, 0 }, { 14, 13 } });
          m.scatter("sheds", "grown:garden shed", yard, { { 0, .6f }, { 1, 30 }, { 2, 0 }, { 3, 12 }, { 5, 2.5f }, { 6, 1 }, { 7, 1.1f }, { 8, .05f }, { 13, .3f }, { 14, 14 } });
          m.scatter("swings", "grown:swings and a slide", yard, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 10 }, { 5, 3 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .2f }, { 14, 15 } });
          m.scatter("trampolines", "grown:trampoline", yard, { { 0, .5f }, { 1, 34 }, { 2, 0 }, { 3, 10 }, { 5, 2.5f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 16 } });
          m.scatter("garden tables", "grown:garden table and umbrella", yard, { { 0, .6f }, { 1, 26 }, { 2, 0 }, { 3, 10 }, { 5, 2 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .3f }, { 14, 17 } });
          m.scatter("barbecues", "grown:barbecue", yard, { { 0, .5f }, { 1, 24 }, { 2, 0 }, { 3, 10 }, { 5, 1 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .1f }, { 14, 18 } });
          m.scatter("the washing", "grown:clothesline", yard, { { 0, .5f }, { 1, 37 }, { 2, 0 }, { 3, 10 }, { 5, 3.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 19 } });
          m.scatter("dog houses", "grown:dog house", yard, { { 0, .5f }, { 1, 43 }, { 2, 0 }, { 3, 10 }, { 5, 1.2f }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, .2f }, { 14, 20 } });
          m.scatter("hoops", "grown:basketball hoop", yard, { { 0, .5f }, { 1, 47 }, { 2, 0 }, { 3, 8 }, { 5, 1.5f }, { 6, 1 }, { 7, 1 }, { 8, 0 }, { 13, 0 }, { 14, 21 } });
          m.scatter("hot tubs", "grown:hot tub", yard, { { 0, .4f }, { 1, 64 }, { 2, 0 }, { 3, 8 }, { 5, 2 }, { 6, 1 }, { 7, 1.1f }, { 8, 0 }, { 13, 0 }, { 14, 22 } });
          m.scatter("trees", "grown:maple in autumn", yard, { { 0, .4f }, { 1, 37 }, { 2, .2f }, { 5, 4 }, { 6, .5f }, { 7, .8f }, { 14, 23 } });
          m.scatter("oaks", "grown:oak", yard, { { 0, .5f }, { 1, 30 }, { 2, .2f }, { 5, 4 }, { 6, .5f }, { 7, .8f }, { 14, 24 } });
          plantsAt(m, "hedge", yard, .5f, 17, .3f, .8f, 1.1f, 25, 1.5f);
          plantsAt(m, "rose bush", yard, .5f, 14, .3f, .8f, 1.2f, 26, 1);
          plantsAt(m, "flower bed", yard, .5f, 17, .2f, .8f, 1.2f, 27, 1.5f);
      } },
    { "the geometry garden", 31,
      [](Mk& m) {
          const int steps = m.node(N_TERRACE, "in steps", { { 0, 3 }, { 1, 1 }, { 2, 1 } }, m.node(N_CELLS, "square plates", { { 0, 2 }, { 1, 32 }, { 2, 0 }, { 3, 0 }, { 4, 12 }, { 5, 8 } })), h = m.node(N_MATH, "with pools between", { { 0, 1 } }, steps, m.node(N_LEVELS, "how deep", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 6 } }, m.node(N_PATH, "canals", { { 0, 1 }, { 1, 2 }, { 2, 9 }, { 3, 1 }, { 4, 0 }, { 5, 256 }, { 6, 5 } })));
          const int l = m.node(N_SLOPE, "level ground", { { 0, 1 }, { 1, 12 }, { 2, 24 } }, h), dry = m.node(N_MATH, "level and dry", { { 0, 2 } }, l, m.node(N_BAND, "above the water", { { 0, .6f }, { 1, 1000 }, { 2, .2f } }, h));
          m.world(h, 0xd8d4c8, 0, 0x2c94a4);
          m.paint("checkered", -1, 0xe8e4d8, 0xb8c4c0, 2, 0, m.node(N_LEVELS, "one or the other", { { 0, .49f }, { 1, .51f } }, m.node(N_CELLS, "tiles", { { 0, 2 }, { 1, 4 }, { 2, 0 }, { 3, 0 }, { 4, 1 }, { 5, 3 } })));
          m.paint("grass on some", m.node(N_LEVELS, "which ones", { { 0, .60f }, { 1, .62f } }, m.node(N_CELLS, "beds", { { 0, 2 }, { 1, 32 }, { 2, 0 }, { 3, 0 }, { 4, 1 }, { 5, 19 } })), 0x5c9848, 0x6ca854, 4, 0);
          m.paint("walls", m.node(N_SLOPE, "steep", { { 1, 34 }, { 2, 50 } }, h), 0xc86c4c, 0xb85c44, 5, 0);
          static const struct { const char *label, *what; float every, clear, lo, hi; } PUT[] = {
              { "twisted towers", "grown:twisted tower", 85, 5, 1.2f, 2.6f }, { "endless columns", "grown:endless column", 74, 3, 1, 1.8f }, { "string towers", "grown:string tower", 74, 4, 1, 2 }, { "geodesic balls", "grown:geodesic ball", 64, 6, .8f, 1.6f },
              { "stars", "grown:star with twelve points", 51, 3, 1.2f, 2.6f }, { "frames", "grown:icosahedron frame", 57, 3, 1.2f, 2.8f }, { "sponges", "grown:sponge of cubes", 57, 4, 1.4f, 3.4f }, { "pyramids", "grown:pyramid of pyramids", 57, 4, 1.4f, 3 },
              { "knots", "grown:trefoil knot", 57, 3, 1.4f, 3 }, { "colored knots", "grown:five-fold knot", 64, 3, 1.2f, 2.6f }, { "bands", "grown:Moebius band", 57, 3, 1.3f, 3 }, { "Klein bottles", "grown:Klein bottle", 64, 3, 1.4f, 3 },
              { "gyroids", "grown:gyroid ball", 57, 3, 1.4f, 3 }, { "wave balls", "grown:wave ball", 64, 3, 1.2f, 2.4f }, { "helixes", "grown:double helix", 57, 3, 1.2f, 2.6f }, { "hypercubes", "grown:cube in four dimensions", 64, 3, 1.4f, 3 },
              { "golden rectangles", "grown:three golden rectangles", 64, 3, 1.2f, 2.6f }, { "cones", "grown:ball of cones", 57, 3, 1.2f, 2.6f }, { "rings", "grown:linked rings", 57, 3, 1.2f, 2.6f }, { "pipes", "grown:space filling pipe", 64, 3, 1.2f, 2.8f },
              { "cube trees", "grown:cube tree", 43, 3, .9f, 1.7f }, { "saddles", "grown:string saddle", 57, 3, 1.2f, 2.4f }, { "dodecahedra", "grown:open dodecahedron", 47, 2.5f, 1, 2.4f }, { "octahedra", "grown:cut octahedron", 47, 2.5f, 1, 2.4f },
              { "icosidodecahedra", "grown:icosidodecahedron", 47, 2.5f, 1, 2.4f }, { "cubes", "grown:cubes in cubes", 47, 2.5f, 1, 2.2f }, { "twisted cubes", "grown:twisted cube", 47, 2.5f, 1, 2.4f }, { "spirals", "grown:spiral of cubes", 64, 3, 1.2f, 2.6f },
          };
          float seed = 2;
          for (auto& p : PUT) m.scatter(p.label, p.what, dry, { { 0, .75f }, { 1, p.every }, { 2, 0 }, { 3, 12 }, { 5, p.clear }, { 6, p.lo }, { 7, p.hi }, { 8, 0 }, { 13, .08f }, { 14, seed++ } });
          m.scatter("some float", "grown:icosahedron", -1, { { 0, .6f }, { 1, 74 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, 1.5f }, { 7, 5 }, { 8, 0 }, { 13, .3f }, { 14, 40 }, { 15, 70 } });
          m.scatter("others too", "grown:octahedron", -1, { { 0, .6f }, { 1, 74 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, 1.5f }, { 7, 5 }, { 8, 0 }, { 13, .3f }, { 14, 41 }, { 15, 80 } });
          m.scatter("and stars", "grown:star with twenty points", -1, { { 0, .5f }, { 1, 85 }, { 2, 0 }, { 3, 90 }, { 5, 0 }, { 6, 1.5f }, { 7, 4 }, { 8, 0 }, { 13, .1f }, { 14, 42 }, { 15, 90 } });
      } },
};
