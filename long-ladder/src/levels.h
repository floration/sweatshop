// levels.h - the twelve jobs, as text. The letters are explained in sim.h (parseMap).
// Every build solves all of them and proves, by taking the trick away, that each one can't be done without it (needs).
#pragma once
#include "sim.h"

static const Level LV[] = {   // name, the line under it, what waits there (0 lamp, 1 cat, 2 banner) and on which tile, the map, the goal, the trick
    { "Through the door", "The lamp over there is out.", 0, 12, 1,
      "#############|#.....#.....#|#H@HHR#.....#|#...........#|#.....#.....#|#.....#.....#|#############", 7, 1, 0, 0, "a long thing goes through a door lengthwise" },
    { "Side street", "There is a cat on the wall.", 1, 4, 6,
      "########|#RHHH@.#|#......#|#......#|#......#|#......#|#####.##|#####.##|#####.##|########", 5, 4, 1, R_NOTURN, "turning in the open" },
    { "Corner shop", "Another lamp, a smaller corner.", 0, 4, 6,
      "#########|#.....###|#.....###|#HH@HR..#|#.......#|##......#|#####.###|#####.###|#########", 5, 3, 1, R_NOTURN, "turning around the middle" },
    { "The wrong end", "The cat has moved.", 1, 8, 4,
      "#########|#.......#|#...H...#|#...H...#|#...H...#|#...H#..#|#...Z#..#|#########", 7, 2, 1, R_NOTURN | R_NOREGRIP, "holding it somewhere else" },
    { "Farm gate", "Hang up the banner.", 2, 2, 0,
      "#########|#.......#|#HHH@R..#|#.o==.=.#|#..====.#|#..=.#..#|#########", 2, 1, 1, R_NOSHIFTPUSH, "pushing by sliding the ladder" },
    { "No bridge", "The lamp is on the other side.", 0, 4, 6,
      "##########|#.....~.H#|#.....~.H#|#.....~.@#|#.....~.H#|#.....~.R#|##########", 4, 1, 1, R_NOBRIDGE, "the ladder is a bridge" },
    { "Far side", "The banner goes over there.", 2, 7, 0,
      "#########|#..#....#|#H.#....#|#H.~....#|#H.~....#|#@.~....#|#R.~....#|#########", 7, 1, 1, R_NOBRIDGE | R_SAMEGRIP | R_NOTURN, "cross it, then take the other end" },
    { "Duck pond", "A cat, nowhere near the ducks.", 1, 8, 1,
      "#########|#.......#|#....~~.#|#...o.~.#|#..hhhhZ#|#...~...#|#########", 3, 1, 0, R_NOPUSH | R_NOACROSS, "pushing something you can't walk to" },
    { "Back garden", "The garden light is out.", 0, 8, 4,
      "#########|#..=....#|#HHf@R..#|#..=.=o.#|#..===..#|#.##....#|#.#.....#|#########", 7, 2, 1, R_NOSHIFTPUSH | R_NOTURN, "slide, push and turn" },
    { "Canal street", "One cat, one crate, one canal.", 1, 0, 3,
      "##########|#...#..H.#|#......H.#|#......H.#|#.~~~~~h~#|#...o..Z.#|#........#|##########", 1, 1, 1, R_NOBRIDGE | R_NOPUSH | R_NOTURN, "a bridge, and something in the way of it" },
    { "Hands free", "The last banner.", 2, 7, 0,
      "#########|####....#|#H.##...#|#H......#|#H.....o#|#@......#|#R......#|#########", 7, 1, 1, R_NODROP | R_NOTURN, "let go of it to get around it" },
    { "Everything at once", "One last lamp.", 0, 9, 4,
      "##########|#..oh@HhR#|#....~~~.#|#.......o#|#..#.....#|#..#.....#|#..#.....#|##########", 8, 2, 1, R_NOBRIDGE | R_NOSHIFTPUSH | R_NOTURN | R_SAMEGRIP, "all of it" },
};
static const int NLV = sizeof LV / sizeof LV[0];
static int PAR[NLV];   // the fewest steps, worked out when the game starts
static void solveAll() { Solver S; for (int i = 0; i < NLV; i++) { Board b; St s; PAR[i] = 0; if (!parseMap(LV[i].map, b, s)) continue; int e = S.run(b, s, 0, LV[i].gy * b.w + LV[i].gx, LV[i].gax); PAR[i] = e >= 0 ? S.dist[e] : 0; } }
