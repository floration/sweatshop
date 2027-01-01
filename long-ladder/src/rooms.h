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
// "Prototype 1": twenty of them in five sets, by what they are about. Inside a set each asks for more than the one before, and the sets use what came earlier. The rest stays in the test rooms
struct ProtoSet { const char *name, *says; int n, room[5]; };
static const ProtoSet PROTO[5] = {
    { "Lend a hand", "Lift him, carry him, be his bridge", 5, { 3, 6, 21, 5, 4 } },
    { "Going up", "Levers and lifts", 3, { 8, 9, 10 } },
    { "Locked in", "A ladder is also a cage", 4, { 2, 7, 11, 16 } },
    { "Cut and weld", "Make the ladder you need", 4, { 12, 13, 14, 15 } },
    { "Overtime", "All of it at once", 4, { 17, 18, 19, 20 } } };
static int setOf(int room) { for (int s = 0; s < 5; s++) for (int k = 0; k < PROTO[s].n; k++) if (PROTO[s].room[k] == room) return s; return -1; }
static int placeOf(int room) { const int s = setOf(room); for (int k = 0; s >= 0 && k < PROTO[s].n; k++) if (PROTO[s].room[k] == room) return k; return -1; }
static const int NPROTO = 20; static int numOf(int room) { int n = 0; for (const ProtoSet& S : PROTO) for (int k = 0; k < S.n; k++, n++) if (S.room[k] == room) return n; return -1; }   // its place among all of them
static int roomAfter(int i) { const int s = setOf(i), k = placeOf(i); if (s >= 0) return k + 1 < PROTO[s].n ? PROTO[s].room[k + 1] : s < 4 ? PROTO[s + 1].room[0] : -1; for (i++; i < NROOM; i++) if (setOf(i) < 0) return i; return -1; }   // -1: that was the last one
// on which side of its lever a man stands in the written way (0 right, 1 down, 2 left, 3 up), -1 if nobody ever touches it: the console is turned to him
static void roomSides(int i, int side[2]) { side[0] = side[1] = -1; RoomRules R; RoomS s, o; if (!roomStart(i, R, s)) return; for (const char* k = ROOMS[i].keys; *k; k++) { if (*k == '/') { s.who ^= 1; continue; } const int w = s.who, m = roomMove(*k); if (m == RM_UP || m == RM_DOWN) if (const int g = R.leverAt(s, w)) if (side[g - 1] < 0) side[g - 1] = (s.d[w] + 2) & 3; if (!R.step(s, w, m, o)) return; s = o; } }
