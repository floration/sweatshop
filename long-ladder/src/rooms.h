// rooms.h - the test rooms. How a map is written is explained at RoomRules::read in room.h.
// Every room after the first two was found by src/hunt.h and has one way only: the self-test proves that nobody gets there without the tricks in needs,
// and that every ladder laid down and every lever moved on that way has to be exactly there. keys: that way, as roomKeys writes it.
#pragma once
#include "room.h"

struct RoomLv { const char *name, *map, *things; uint32_t needs; const char* keys; };
#define TT(x) (1u << (x))
static const RoomLv ROOMS[] = {
    { "Free room", "", "", 0, "" },
    { "Playground", "##############|#12..........#|#.....aa...3.#|B..1..aa...2.#|#............#|#..bb.....~~.#|#..bb..1..~~.#|#............#|########A#####", "h4 2 4, h2 9 4, h3 4 1, m 2 6, m 8 7, a0, b1, s 9 7, w 4 7", 0, "" },
};
static const int NROOM = sizeof ROOMS / sizeof *ROOMS;
static bool roomStart(int i, RoomRules& R, RoomS& s) { if (!i) { R.start(s); return true; } return R.read(ROOMS[i].map, ROOMS[i].things, s); }
