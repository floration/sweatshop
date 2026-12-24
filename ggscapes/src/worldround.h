// worldround.h - a ready-made world that goes round in circles: water, roots and trees all answer each other. Included by worlds.h,
// inside its namespace; STARTS lists it at its end.
#pragma once
static const Start IN_CIRCLES[] = {
    { "round and round", 31,
      [](Mk& m) {
          const int hills = m.node(N_NOISE, "hills", { { 1, 220 }, { 2, 5 }, { 3, .42f }, { 5, -26 }, { 6, 50 }, { 7, 5 } });
          // the first circle: water digs where it runs, and runs where it dug
          const int bed = m.node(N_AGAIN, "the ground, as it is by then", { { 0, 4 } }, hills);
          const int cut = m.node(N_LEVELS, "how deep it digs, m", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 2 } }, m.node(N_SMOOTH, "soft banks", { { 0, 4 } }, m.node(N_FLOW, "where water runs", { { 0, 14 }, { 1, 1.2f } }, bed)));
          m.g.n[bed].in[1] = m.node(N_MATH, "dug", { { 0, 1 } }, bed, cut);
          // the second: rain takes the ground away, roots hold it, trees stand where it was held
          const int held = m.node(N_AGAIN, "what the roots hold", { { 0, 3 } });
          const int h = m.node(N_BLEND, "dug away, or held", {}, m.node(N_EROSION, "the rain", { { 0, 14 }, { 1, 2 } }, bed), bed, held);
          const int l = m.node(N_SLOPE, "not too steep", { { 0, 1 }, { 1, 18 }, { 2, 32 } }, h), dry = m.node(N_BAND, "above the water", { { 0, .8f }, { 1, 1000 }, { 2, .4f } }, h);
          m.world(h, 0x7c7248, 0, 0x3a7f98);
          // the third: trees that stand alone die out
          const int left = m.node(N_AGAIN, "where trees are left", { { 0, 4 }, { 1, 4 } }, m.node(N_MATH, "level and dry", { { 0, 2 } }, l, dry));
          const int oaks = m.scatter("oaks", "grown:oak", left, { { 0, .75f }, { 1, 15 }, { 2, .75f }, { 3, 34 }, { 5, 3 }, { 6, .5f }, { 7, 1.15f }, { 14, 6 } });
          const int at = m.node(N_NEAR, "where the roots are", { { 1, 3 }, { 2, 8 } }, oaks);
          m.g.n[held].in[1] = at;
          m.g.n[left].in[1] = m.node(N_LEVELS, "enough of them", { { 0, .22f }, { 1, .5f } }, m.node(N_SMOOTH, "how many there are around", { { 0, 22 } }, at));
          const int open_ = m.node(N_MATH, "out in the clearings", { { 0, 1 } }, m.node(N_MATH, "level and dry too", { { 0, 2 } }, l, dry), at);
          m.paint("meadow", m.node(N_MATH, "where it is not steep", { { 0, 2 } }, l, dry), 0x5c8438, 0x8c9448, 3, .3f, m.node(N_NOISE, "patches", { { 0, 1 }, { 1, 60 }, { 7, 9 } }));
          m.paint("washed bare", m.node(N_SLOPE, "steep", { { 1, 26 }, { 2, 42 } }, h), 0x8c7654, 0x6e5e48, 5, .2f);
          m.paint("shore", m.node(N_BAND, "near the water", { { 0, -300 }, { 1, .8f }, { 2, .6f } }, h), 0xb8a987, 0xc8bb98, 6);
          m.paint("under the oaks", at, 0x4c5a2c, 0x5c4c2c, 8, .5f);
          plantsAt(m, "forest fern", at, .5f, 5, .3f, .6f, 1.3f, 12);
          plantsAt(m, "fallen leaves", at, .5f, 6, .2f, .9f, 1.7f, 13);
          plantsAt(m, "poppies", open_, .5f, 7, .8f, .8f, 1.3f, 14);
          plantsAt(m, "daisies", open_, .5f, 6, .7f, .8f, 1.3f, 15);
          m.scatter("stones the water left", "mesh:boulder", m.node(N_FLOW, "where it ran in the end", { { 0, 14 }, { 1, 1 } }, h), { { 0, .4f }, { 1, 9 }, { 2, .5f }, { 3, 60 }, { 4, 0 }, { 5, 1 }, { 6, .25f }, { 7, .8f }, { 14, 16 } });
      } },
};
