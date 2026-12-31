// rooms.h - the test rooms. How a map is written is explained at RoomRules::read in room.h.
// Every room after the first two was found by src/hunt.h and has one way only: the self-test proves that nobody gets there without the tricks in needs (bits of the list TRICK),
// and that every ladder laid down and every lever moved on that way has to be exactly there. keys: that way, as roomKeys writes it.
#pragma once
#include "room.h"

struct RoomLv { const char *name, *map, *things; uint32_t needs; const char* keys; };
static const RoomLv ROOMS[] = {
    { "Free room", "yyyyyzzz#xxx|y123..3....x|y..........x|x.......2..x|x..........x|x..........x|x.1..1...13x|xxxxxxxxxxxx", "h4 2 4, m 3 5, m 8 5", 0, "" },
    { "Playground", "yyyy##xAxxzz|y12.......3z|x....aa...2z|B.1..aa....x|x..........x|x.bb..#.~~.x|x.bb..1.~~.x|xxxxxxxxxxxx", "h4 2 4, h2 8 4, h3 3 1, m 1 6, m 7 6, a0, b1, s 8 1, w 7 3", 0, "" },
#include "roomlist.inc"
};
static const int NROOM = sizeof ROOMS / sizeof *ROOMS, NOLD = 19;   // NOLD: how many of the first ones, from room 2 on
static bool roomStart(int i, RoomRules& R, RoomS& s) { if (!R.read(ROOMS[i].map, ROOMS[i].things, s)) return false; if (!i) { s.d[0] = 3; s.d[1] = 2; } return true; }
// on which side of its lever a man stands in the written way (0 right, 1 down, 2 left, 3 up), -1 if nobody ever touches it: the console is turned to him
static void roomSides(int i, int side[2]) { side[0] = side[1] = -1; RoomRules R; RoomS s, o; if (!roomStart(i, R, s)) return; for (const char* k = ROOMS[i].keys; *k; k++) { if (*k == '/') { s.who ^= 1; continue; } const int w = s.who, m = roomMove(*k); if (m == RM_UP || m == RM_DOWN) if (const int g = R.leverAt(s, w)) if (side[g - 1] < 0) side[g - 1] = (s.d[w] + 2) & 3; if (!R.step(s, w, m, o)) return; s = o; } }
