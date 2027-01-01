// gen.cpp - searches for levels. Climbs from random boards toward ones that need their trick, are short, and keep changing what you do.
// gen.req: seconds, then the numbers of the kinds to look for (see SPECS). Results: obj\gen.txt, ready to paste into levels.h
#include <string>
#include <algorithm>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include "sim.h"
#include "hard.h"
#include "levels.h"
#include <windows.h>

struct Spec { const char* name; int w, h; const char* blocks; int water, ice, fences, walls, gates; const char* ladders; int need, lo, hi, want; int saws = 0, welds = 0, mate = 0; const char* ev = 0; int seed = -1; };   // ev: what has to happen in the solution, a letter each time (see happened); boards with ev are also liked for being hard to see through. seed: a job to start from half the time   // blocks and ladders: their lengths. water: how many strips. gates: how many colors. want: steps. mate: 1 behind a fence, 2 behind water, 3 anywhere
static const Spec SPECS[] = {
    { "0 fill", 9, 7, "1", 1, 0, 0, 3, 0, "5", R_NOFILL, 5, 13, 8 },
    { "1 fill by sliding", 9, 7, "1", 1, 0, 0, 5, 0, "5", R_NOFILL | R_NOSHIFTPUSH, 7, 18, 12 },
    { "2 fill and turn", 9, 8, "1", 1, 0, 0, 6, 0, "5", R_NOFILL | R_NOTURN, 9, 22, 15 },
    { "3 fill, then bridge", 10, 7, "1", 2, 0, 0, 4, 0, "5", R_NOFILL | R_NOBRIDGE, 10, 24, 17 },
    { "4 fill twice", 10, 8, "11", 2, 0, 0, 5, 0, "5", R_NOFILL | R_NOTURN | R_NOSHIFTPUSH, 13, 28, 20 },
    { "5 long block", 9, 7, "2", 0, 0, 0, 6, 0, "5", R_NOPUSH | R_NOTURN, 6, 15, 10 },
    { "6 long block over a gap", 9, 7, "2", 1, 0, 0, 4, 0, "5", R_NOSPAN, 7, 18, 12 },
    { "7 long block fills", 10, 7, "2", 2, 0, 0, 3, 0, "5", R_NOFILL | R_NOSPAN, 9, 22, 15 },
    { "8 two long blocks", 9, 8, "23", 0, 0, 1, 5, 0, "5", R_NOSHIFTPUSH | R_NOTURN, 10, 24, 17 },
    { "9 long and short", 10, 8, "31", 2, 0, 0, 5, 0, "5", R_NOFILL | R_NOSPAN | R_NOTURN, 13, 28, 20 },
    { "10 ladder holds the gate", 9, 7, "", 0, 0, 0, 4, 1, "5", R_NOWEDGE, 5, 14, 9 },
    { "11 block on the plate", 9, 7, "1", 0, 0, 0, 4, 1, "5", R_NOBLOCKPRESS, 7, 18, 12 },
    { "12 gate, hold it elsewhere", 9, 8, "", 0, 0, 0, 5, 1, "5", R_NOWEDGE | R_NOREGRIP | R_NOTURN, 8, 22, 14 },
    { "13 gate, block and turn", 9, 8, "1", 0, 0, 0, 5, 1, "5", R_NOBLOCKPRESS | R_NOWEDGE | R_NOTURN, 11, 26, 17 },
    { "14 two gates", 10, 8, "1", 0, 0, 0, 3, 2, "5", R_NOWEDGE | R_NOBLOCKPRESS, 11, 28, 18 },
    { "15 ice", 9, 8, "", 0, 2, 0, 5, 0, "5", R_NOICE | R_NOTURN, 5, 14, 8 },
    { "16 the ladder stops you", 9, 8, "", 0, 2, 0, 6, 0, "5", R_NOBRAKE | R_NOREGRIP, 7, 18, 11 },
    { "17 ladder on the ice", 9, 8, "", 0, 2, 0, 6, 0, "5", R_NOGRIPICE | R_NOTURN, 8, 22, 14 },
    { "18 blocks glide", 9, 8, "1", 1, 2, 0, 5, 0, "5", R_NOGLIDE | R_NOFILL, 8, 22, 14 },
    { "19 ice and all", 10, 8, "1", 0, 2, 0, 5, 0, "5", R_NOGLIDE | R_NOBRAKE, 10, 26, 17 },
    { "20 one across the other", 9, 7, "", 1, 0, 0, 3, 0, "54", R_NOCARRY, 5, 15, 9 },
    { "21 a short one and a long one", 9, 8, "", 1, 0, 0, 5, 0, "53", R_NOCARRY | R_NOTURN, 9, 22, 14 },
    { "22 one stays on the plate", 9, 8, "", 0, 0, 0, 5, 1, "54", R_NOLAYPRESS | R_ONEONLY, 8, 22, 14 },
    { "23 two ladders and a block", 9, 8, "1", 1, 0, 0, 4, 0, "54", R_NOCARRY | R_NOPUSH, 11, 26, 18 },
    { "24 bridge and plate", 10, 8, "", 1, 0, 0, 4, 1, "54", R_NOCARRY | R_NOLAYPRESS, 13, 28, 20 },
    { "25 mix: fill, gate", 10, 8, "2", 1, 0, 0, 4, 1, "5", R_NOFILL | R_NOWEDGE | R_NOTURN, 12, 28, 20 },
    { "26 mix: ice, fill", 10, 8, "11", 1, 2, 0, 4, 0, "5", R_NOBRAKE | R_NOFILL | R_NOTURN, 12, 28, 20 },
    { "27 mix: two ladders, long block", 10, 8, "2", 1, 0, 0, 4, 0, "54", R_NOCARRY | R_NOSPAN, 13, 30, 21 },
    { "28 mix: ice, gate", 10, 8, "1", 0, 2, 0, 4, 1, "5", R_NOGLIDE | R_NOBLOCKPRESS, 11, 30, 19 },
    { "29 mix: all", 10, 8, "2", 1, 1, 0, 3, 1, "53", R_NOCARRY | R_NOPUSH | R_NOWEDGE, 15, 32, 24 },
    { "30 a bridge and a block in its way", 10, 8, "1", 1, 0, 0, 5, 0, "5", R_NOBRIDGE | R_NOPUSH | R_NOTURN, 13, 28, 19 },
    { "31 saw", 9, 7, "", 0, 0, 0, 5, 0, "5", R_NOCUT, 4, 13, 8, 1 },
    { "32 saw and turn", 9, 8, "", 0, 0, 0, 8, 0, "5", R_NOCUT | R_NOTURN, 8, 20, 13, 1 },
    { "33 saw, then bridge with one half", 10, 7, "", 1, 0, 0, 4, 0, "5", R_NOCUT | R_NOBRIDGE | R_NOCARRY, 9, 22, 15, 1 },
    { "34 saw, half of it on the plate", 9, 8, "", 0, 0, 0, 5, 1, "5", R_NOCUT | R_NOLAYPRESS, 9, 24, 16, 1 },
    { "35 saw and a block", 9, 8, "1", 0, 0, 0, 5, 0, "5", R_NOCUT | R_NOPUSH | R_NOTURN, 10, 24, 17, 1 },
    { "36 weld", 9, 7, "", 0, 0, 0, 3, 0, "32", R_NOFUSE, 5, 15, 10, 0, 1 },
    { "37 weld and turn", 9, 8, "", 0, 0, 0, 6, 0, "32", R_NOFUSE | R_NOTURN, 9, 22, 14, 0, 1 },
    { "38 weld, then bridge", 10, 8, "", 3, 0, 0, 2, 0, "33", R_NOFUSE | R_NOBRIDGE, 11, 26, 18, 0, 1 },
    { "39 cut it up and join it again", 10, 8, "", 0, 0, 0, 7, 0, "5", R_NOCUT | R_NOFUSE, 12, 28, 20, 1, 1 },
    { "40 weld and a block", 9, 8, "1", 0, 0, 0, 4, 0, "42", R_NOFUSE | R_NOPUSH, 10, 26, 18, 0, 1 },
    { "41 over the fence", 9, 7, "", 0, 0, 0, 3, 0, "5", R_ONEMAN, 5, 13, 8, 0, 0, 1 },
    { "42 over the fence, turned", 10, 8, "", 0, 0, 0, 6, 0, "5", R_ONEMAN | R_NOTURN | R_NOREGRIP, 9, 22, 15, 0, 0, 1 },
    { "43 over the water", 10, 7, "", 0, 0, 0, 4, 0, "5", R_ONEMAN | R_NOHAND | R_NOTURN, 9, 22, 15, 0, 0, 2 },
    { "44 he holds the gate", 10, 8, "", 0, 0, 0, 4, 1, "5", R_ONEMAN | R_NOHAND, 10, 24, 16, 0, 0, 1 },
    { "45 a block and two men", 10, 8, "1", 0, 0, 0, 4, 0, "5", R_ONEMAN | R_NOPUSH | R_NOTURN, 11, 26, 18, 0, 0, 1 },
    { "46 there and back", 10, 8, "11", 0, 0, 0, 3, 0, "5", R_ONEMAN | R_NOPUSH | R_NOHAND, 14, 30, 21, 0, 0, 1 },
    { "47 two men, two ladders", 10, 8, "", 0, 0, 0, 4, 0, "53", R_ONEMAN | R_NOBRIDGE, 11, 26, 18, 0, 0, 2 },
    { "48 two men and a saw", 10, 8, "", 0, 0, 0, 5, 0, "5", R_ONEMAN | R_NOCUT, 11, 26, 18, 1, 0, 1 },
    { "49 two men and a welder", 10, 8, "", 0, 0, 0, 4, 0, "32", R_ONEMAN | R_NOFUSE, 12, 28, 19, 0, 1, 1 },
    { "50 a piece for each", 10, 8, "", 0, 0, 0, 3, 1, "5", R_ONEMAN | R_NOCUT | R_NOLAYPRESS, 12, 30, 20, 1, 0, 1 },
    { "51 two men, cut and join", 10, 8, "", 0, 0, 0, 4, 0, "5", R_ONEMAN | R_NOCUT | R_NOFUSE, 14, 32, 23, 1, 1, 1 },
    { "52 two men on ice", 10, 8, "", 0, 2, 0, 4, 0, "5", R_ONEMAN | R_NOBRAKE, 9, 24, 15, 0, 0, 1 },
    // in depth: the same things, more than once and in each other's way
    { "53 deep fill: two gaps and a bridge", 10, 8, "111", 2, 0, 0, 4, 0, "5", R_NOFILL | R_NOBRIDGE | R_NOTURN, 16, 34, 25, 0, 0, 0, "ffb" },
    { "54 deep fill: three gaps", 10, 8, "111", 3, 0, 0, 3, 0, "5", R_NOFILL | R_NOSHIFTPUSH, 16, 34, 25, 0, 0, 0, "fff" },
    { "55 deep fill: pushed from across", 10, 8, "11", 2, 0, 0, 4, 0, "5", R_NOFILL | R_NOACROSS, 14, 32, 23, 0, 0, 0, "ffpppp" },
    { "56 deep long: two beams", 10, 8, "22", 2, 0, 0, 4, 0, "5", R_NOSPAN | R_NOFILL | R_NOTURN, 15, 34, 24, 0, 0, 0, "fpppp" },
    { "57 deep long: beam and bridge", 10, 8, "32", 2, 0, 0, 3, 0, "5", R_NOSPAN | R_NOBRIDGE, 15, 34, 24, 0, 0, 0, "bpppp" },
    { "58 deep long: three in a room", 9, 8, "221", 1, 0, 1, 3, 0, "5", R_NOSPAN | R_NOSHIFTPUSH | R_NOTURN, 15, 34, 24, 0, 0, 0, "pppppp" },
    { "59 deep gate: two gates, one block", 10, 8, "1", 0, 0, 0, 3, 2, "5", R_NOWEDGE | R_NOBLOCKPRESS | R_NOREGRIP, 16, 34, 25, 0, 0, 0, "wwwl" },
    { "60 deep gate: two gates, two blocks", 10, 8, "11", 0, 0, 0, 3, 2, "5", R_NOWEDGE | R_NOBLOCKPRESS | R_NOTURN, 16, 34, 25, 0, 0, 0, "wwll" },
    { "61 deep gate: nothing but the ladder", 10, 8, "", 0, 0, 0, 4, 2, "5", R_NOWEDGE | R_NOREGRIP | R_NOTURN, 14, 34, 22, 0, 0, 0, "www" },
    { "62 deep ice: grips", 10, 8, "", 0, 3, 0, 6, 0, "5", R_NOBRAKE | R_NOTURN, 11, 32, 20, 0, 0, 0, "iiii", 30 },
    { "63 deep ice: a block into the water", 10, 8, "1", 1, 3, 0, 4, 0, "5", R_NOGLIDE | R_NOFILL | R_NOBRAKE, 14, 34, 22, 0, 0, 0, "iifg" },
    { "64 deep ice: two blocks", 10, 8, "11", 0, 3, 0, 5, 0, "5", R_NOGLIDE | R_NOBRAKE | R_NOTURN, 14, 34, 23, 0, 0, 0, "gggii" },
    { "65 deep two ladders: leapfrog", 10, 7, "", 3, 0, 0, 3, 0, "54", R_NOCARRY | R_NOBRIDGE, 14, 34, 23, 0, 0, 0, "ccc" },
    { "66 deep two ladders: bridge, then weight", 10, 8, "", 2, 0, 0, 3, 1, "53", R_NOCARRY | R_NOLAYPRESS, 15, 36, 25, 0, 0, 0, "cclw" },
    { "67 deep two ladders: three of them", 10, 8, "", 2, 0, 0, 3, 0, "543", R_NOCARRY | R_NOTURN, 14, 34, 24, 0, 0, 0, "cc" },
    { "68 deep saw: twice", 9, 8, "", 0, 0, 0, 5, 0, "5", R_NOCUT | R_NOTURN, 14, 34, 23, 2, 0, 0, "ss", 46 },
    { "69 deep saw: weight and bridge", 10, 8, "", 1, 0, 0, 3, 1, "6", R_NOCUT | R_NOLAYPRESS | R_NOBRIDGE, 14, 34, 23, 1, 0, 0, "slbw", 44 },
    { "70 deep saw: and a block", 9, 8, "1", 0, 0, 0, 6, 0, "5", R_NOCUT | R_NOPUSH, 12, 32, 20, 1, 0, 0, "spp", 46 },
    { "71 deep weld: three pieces", 9, 8, "", 0, 0, 0, 5, 0, "222", R_NOFUSE | R_NOTURN, 14, 34, 23, 0, 1, 0, "jj" },
    { "72 deep weld: the long bridge", 11, 7, "", 4, 0, 0, 1, 0, "43", R_NOFUSE | R_NOBRIDGE, 13, 34, 21, 0, 1, 0, "jb" },
    { "73 deep weld: and a gap", 10, 8, "1", 1, 0, 0, 4, 0, "32", R_NOFUSE | R_NOFILL, 14, 34, 22, 0, 1, 0, "jf" },
    { "74 deep pass: back and forth", 10, 8, "", 0, 0, 0, 5, 0, "5", R_ONEMAN | R_NOHAND | R_NOTURN, 14, 34, 23, 0, 0, 1, "hhh" },
    { "75 deep pass: and a gap", 10, 8, "1", 0, 0, 0, 4, 0, "5", R_ONEMAN | R_NOHAND | R_NOFILL, 14, 34, 23, 0, 0, 2, "hhf" },
    { "76 deep pass: and a gate", 10, 8, "", 0, 0, 0, 3, 1, "5", R_ONEMAN | R_NOHAND | R_NOWEDGE, 14, 34, 23, 0, 0, 1, "hhw" },
    // two and three things at once
    { "77 ice, saw", 9, 8, "", 0, 2, 0, 6, 0, "5", R_NOCUT | R_NOBRAKE, 11, 32, 20, 1, 0, 0, "sii", 46 },
    { "78 ice, weld", 9, 8, "", 0, 2, 0, 5, 0, "32", R_NOFUSE | R_NOBRAKE, 13, 34, 22, 0, 1, 0, "jii", 48 },
    { "79 ice, two men", 10, 8, "", 0, 2, 0, 5, 0, "5", R_ONEMAN | R_NOBRAKE | R_NOHAND, 13, 34, 22, 0, 0, 1, "hii" },
    { "80 beam, gate, water", 10, 8, "2", 1, 0, 0, 3, 1, "5", R_NOBLOCKPRESS | R_NOSPAN, 14, 34, 23, 0, 0, 0, "pplw" },
    { "81 fill, saw", 9, 8, "1", 1, 0, 0, 4, 0, "5", R_NOCUT | R_NOFILL, 13, 34, 21, 1, 0, 0, "sf" },
    { "82 gate, weld", 9, 8, "", 0, 0, 0, 4, 1, "32", R_NOFUSE | R_NOWEDGE, 13, 34, 21, 0, 1, 0, "jw" },
    { "83 cut, join, bridge", 9, 7, "", 1, 0, 0, 5, 0, "5", R_NOCUT | R_NOFUSE | R_NOBRIDGE, 15, 36, 25, 1, 1, 0, "sjb", 51 },
    { "84 two men, two ladders, water", 10, 8, "", 0, 0, 0, 4, 0, "53", R_ONEMAN | R_NOCARRY | R_NOHAND, 14, 36, 24, 0, 0, 2, "ch" },
    { "85 ice, two ladders", 10, 8, "", 1, 2, 0, 4, 0, "54", R_NOCARRY | R_NOBRAKE, 13, 34, 22, 0, 0, 0, "cii" },
    { "86 ice, gate, block", 10, 8, "1", 0, 2, 0, 3, 1, "5", R_NOGLIDE | R_NOWEDGE | R_NOBLOCKPRESS, 14, 36, 23, 0, 0, 0, "gwl" },
    { "87 ice, beam, water", 10, 8, "2", 1, 2, 0, 3, 0, "5", R_NOGLIDE | R_NOFILL, 14, 34, 22, 0, 0, 0, "gfi" },
    { "88 two men, saw", 10, 8, "", 0, 0, 0, 3, 0, "5", R_ONEMAN | R_NOCUT | R_NOTURN, 13, 36, 23, 1, 0, 1, "shh", 58 },
    { "89 two men, weld, water", 10, 8, "", 0, 0, 0, 3, 0, "32", R_ONEMAN | R_NOFUSE | R_NOHAND, 14, 36, 24, 0, 1, 2, "jhh", 60 },
    { "90 two men, cut, join", 9, 8, "", 0, 0, 0, 4, 0, "43", R_ONEMAN | R_NOCUT | R_NOFUSE, 18, 36, 26, 1, 1, 1, "shj", 61 },
    { "91 two ladders, beam, gate", 10, 8, "2", 1, 0, 0, 3, 1, "53", R_NOCARRY | R_NOLAYPRESS | R_NOPUSH, 16, 36, 25, 0, 0, 0, "clpp" },
    { "92 fill, gate, ice", 10, 8, "11", 1, 2, 0, 3, 1, "5", R_NOFILL | R_NOWEDGE | R_NOBRAKE, 16, 36, 25, 0, 0, 0, "fwi" },
    { "93 two men, beam, gate", 10, 8, "2", 0, 0, 0, 3, 1, "5", R_ONEMAN | R_NOBLOCKPRESS | R_NOHAND, 15, 36, 24, 0, 0, 1, "hlpp" },
};
static const int NSPEC = sizeof SPECS / sizeof *SPECS;
struct R { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } int i(int n) { return n <= 0 ? 0 : (int)(u() % (uint32_t)n); } float f() { return (u() >> 8) / 16777216.f; } };
struct Cand { Board b; St s; Goal g; int prop = -1; float score = -1e9f; std::vector<int> p; };

static int kindOf(int m) { return m < 4 ? 0 : m < 6 ? 1 : m < 8 ? 2 : m == MV_LADDER ? 3 : 4; }
static bool rim(const Board& b, int i) { return !b.x(i) || !b.y(i) || b.x(i) == b.w - 1 || b.y(i) == b.h - 1; }
// nothing overlaps, everything fits, and no gate starts out held open by accident
static bool sane(Board& b, const St& s) {
    if (!b.index()) return false; int own[MAXT] = {}; if (b.t[s.p] != T_FLOOR) return false;
    for (int i = 0; i < b.w * b.h; i++) for (int k = 0; k < 2; k++) { const int m = b.mk[i] & (k ? SAW_Y | WELD_Y : SAW_X | WELD_X), j = i + (k ? b.w : 1); if (!m) continue; if (rim(b, i) || rim(b, j) || b.t[i] != T_FLOOR || b.t[j] != T_FLOOR || b.ch[i] || b.ch[j] || (m & (m - 1))) return false; }
    if (s.p2 != NOBODY && (b.t[s.p2] != T_FLOOR || b.ch[s.p2] || s.p2 == s.p || s.block(b, s.p2) >= 0 || s.lying(b, s.p2) >= 0 || s.on(b, 0, s.p2) >= 0)) return false; { int x, y; if (weldPair(b, s, x, y)) return false; }
    for (int k = 0; k < s.nl; k++) { int x = b.x(s.l[k]), y = b.y(s.l[k]); if ((s.ax[k] ? y : x) + s.len[k] > (s.ax[k] ? b.h : b.w)) return false; for (int j = 0; j < s.len[k]; j++) { int i = s.tile(b, k, j), t = b.t[i]; if (t == T_WALL || t == T_GATE || own[i]) return false; own[i] = 1; if (k + 1 != s.held && (t == T_FENCE || t == T_WATER)) return false; } }
    for (int k = 0; k < s.n; k++) { int x = b.x(s.c[k]), y = b.y(s.c[k]); if ((b.bax[k] ? y : x) + b.bl[k] > (b.bax[k] ? b.h : b.w)) return false; for (int j = 0; j < b.bl[k]; j++) { int i = s.c[k] + j * (b.bax[k] ? b.w : 1); if (b.t[i] != T_FLOOR || own[i] || b.ch[i]) return false; own[i] = 1; } }
    for (int c = 1; c < 3; c++) { int g = 0, p = 0; for (int i = 0; i < b.w * b.h; i++) if (b.ch[i] == c) (b.t[i] == T_GATE ? g : p)++; if (!g != !p || p > 2 || g > 2) return false; } return true;
}
static int prizeAt(const Board& b, const Goal& g) {   // a wall to put the prize on, best beyond one end of the ladder
    const int st = g.ax ? b.w : 1; auto good = [&](int i) { return i >= 0 && b.t[i] == T_WALL && !(b.y(i) == b.h - 1 && (!b.x(i) || b.x(i) == b.w - 1)); }; const int e[2] = { g.l, g.l + (g.len - 1) * st };
    for (int k = 0; k < 2; k++) { int i = nextTile(b, e[k], g.ax ? 0 : k ? 1 : -1, g.ax ? (k ? 1 : -1) : 0); if (good(i)) return i; } for (int k = 0; k < 2; k++) for (int d = 0; d < 4; d++) { int i = nextTile(b, e[k], DX[d], DY[d]); if (good(i)) return i; } return -1;
}
// what one step did, counted by letter: f a gap filled, p a block pushed, g a block glided, i you slid, b onto a bridge, c onto a bridge with a ladder in hand, w something new in a gate, l a plate weighed down, s cut, j welded, h handed over
static void happened(const Board& b, const St& s, const St& o, const Info& I, int* n) {
    for (const Seg& g : I.seg) { n['p']++; n['f'] += g.sank; n['g'] += g.d > 1.5f; } n['i'] += I.n > 1; for (const Job& j : I.job) n[j.weld ? 'j' : 's']++; n['h'] += I.passed; auto over = [&](const St& q) { return b.t[q.p] == T_WATER && !q.filled(b, q.p); }; if (s.who == o.who && over(o) && !over(s)) { n['b']++; n['c'] += o.held != 0; }
    if (b.np) { auto heavy = [&](const St& q, int i) { return q.p == i || q.p2 == i || q.block(b, i) >= 0 || q.lying(b, i) >= 0; }; for (int k = 0; k < b.np; k++) n['l'] += heavy(o, b.plate[k]) && !heavy(s, b.plate[k]); for (int i = 0; i < b.w * b.h; i++) if (b.t[i] == T_GATE) n['w'] += o.inUse(b, i) && !s.inUse(b, i); }
}
static void eval(Cand& c, const Spec& q, Solver& S) {
    c.score = -1e9f; c.g.l = -1; if (!sane(c.b, c.s)) return; bool mine[MAXT] = {}; if (q.mate) {   // each man has his own side, and the ladder has to end up on the other one's
        std::vector<int> z(1, c.s.p); mine[c.s.p] = true; while (!z.empty()) { const int i = z.back(); z.pop_back(); for (int d = 0; d < 4; d++) { const int j = nextTile(c.b, i, DX[d], DY[d]), t = j < 0 ? T_WALL : c.b.t[j]; if (j < 0 || mine[j] || t == T_WALL || t == T_WATER || t == T_FENCE) continue; mine[j] = true; z.push_back(j); } } if (mine[c.s.p2]) return; }
    const size_t cap = q.mate && q.welds && q.saws ? 220000 : q.ev ? 60000 : 90000; S.run(c.b, c.s, 0, Goal(), cap); if (S.full) return; static thread_local Solver T; bool ok[MAXLEN + 1][2][MAXT] = {}; int any = 0, most = 0; float best = -1e9f; const Board& b = c.b; const int NT = b.w * b.h;
    for (int L = 2; L <= MAXLEN; L++) for (int a = 0; a < 2; a++) for (int i = 0; i < NT; i++) { int k = S.best[L][a][i]; if (k < 0) continue; most = std::max(most, S.dist[k]); bool o = S.dist[k] >= (q.ev ? 8 : q.lo) && S.dist[k] <= (q.ev ? 22 : q.hi); for (int j = 0; j < L && o; j++) { int t = i + j * (a ? b.w : 1); if (b.t[t] != T_FLOOR || b.ch[t] || mine[t]) o = false; } ok[L][a][i] = o; any += o; } if (!any) { c.score = -300.f + most; return; }
    int flags = 0, had = 0; for (int f = 1; f <= R_LAST; f <<= 1) if (q.need & f) { flags++; T.run(b, c.s, f, Goal(), cap); if (T.full) return; bool k2[MAXLEN + 1][2][MAXT] = {}; bool left = false; for (int L = 2; L <= MAXLEN; L++) for (int a = 0; a < 2; a++) for (int i = 0; i < NT; i++) { k2[L][a][i] = ok[L][a][i] && T.best[L][a][i] < 0; left |= k2[L][a][i]; } if (left) { memcpy(ok, k2, sizeof ok); had++; } } if (had < flags) { c.score = -200.f + had * 20 + most * .2f; return; }
    // how messy the board looks: every separate piece costs, pieces that shape the edge of the room cost little
    float mess = c.s.n * 2.0f + c.s.nl * 1.f + b.nm * 1.5f; { bool seen[MAXT] = {}; std::vector<int> z; for (int i = 0; i < NT; i++) { if (b.ch[i]) mess += 1.2f; if (b.t[i] == T_GATE) { auto w = [&](int j) { return b.t[j] == T_WALL || b.t[j] == T_GATE; }; if (!(w(i - 1) && w(i + 1)) && !(w(i - b.w) && w(i + b.w))) mess += 7; }   /* a gate belongs in a wall */ if (rim(b, i) || seen[i] || b.t[i] == T_FLOOR || b.t[i] == T_GATE) continue; bool touch = false; int n = 0; z.assign(1, i); seen[i] = true; while (!z.empty()) { int k = z.back(); z.pop_back(); n++; for (int d = 0; d < 4; d++) { int j = nextTile(b, k, DX[d], DY[d]); if (rim(b, j)) { touch = true; continue; } if (!seen[j] && b.t[j] == b.t[i]) { seen[j] = true; z.push_back(j); } } } mess += (touch ? 1.6f : 2.8f) + n * (b.t[i] == T_ICE ? .10f : .20f); } }
    struct Try { float v; Goal g; std::vector<int> p; int pr; }; std::vector<Try> tr;
    for (int L = 2; L <= MAXLEN; L++) for (int a = 0; a < 2; a++) for (int i = 0; i < NT; i++) if (ok[L][a][i]) {
        Goal g; g.l = i; g.ax = a; g.len = L; int pr = prizeAt(b, g); if (pr < 0) continue; std::vector<int> p = S.path(S.best[L][a][i]); int sw = 0, push = 0, run = 0; float bore = 0; int ev[128] = {}, back = 0; auto far1 = [&](const St& z) { const int a2 = z.held ? z.held - 1 : z.held2 ? z.held2 - 1 : -1; return a2 < 0 ? -1 : abs(b.x(z.l[a2]) - b.x(i)) + abs(b.y(z.l[a2]) - b.y(i)); }; St s = c.s; for (size_t k = 0; k < p.size(); k++) { St o; Info I; stepSim(b, s, p[k], o, &I); if (q.ev) { happened(b, s, o, I, ev); const int d0 = far1(s), d1 = far1(o); back += d0 >= 0 && d1 > d0; } push += (int)I.seg.size(); if (k && kindOf(p[k]) != kindOf(p[k - 1])) sw++; run = k && p[k] == p[k - 1] ? run + 1 : 0; if (run >= 2) bore += .7f; s = o; }
        int turns = 0, x = 0, men = 0; for (int m : p) { turns += kindOf(m) == 2; x += kindOf(m) == 3; men += m == MV_SWAP; } const int xs = q.ladders[1] || q.saws ? 7 : q.mate ? 5 : 4; float v = 100 + std::min(sw, 9) * 2.2f + std::min(push, 5) * 1.0f - bore - fabsf((float)stepsIn(p) - q.want) * 1.1f - mess - (x > xs ? (x - xs) * 2.f : 0) - (turns > 3 ? (turns - 3) * 1.5f : 0) - (men > 5 ? (men - 5) * 2.f : 0);
        // the number of steps is no measure of anything: beyond 14 every one of them costs. What counts is how hard it is to see through (hard.h), worked out for the few best places only
        if (q.ev) { v = 60 - bore - mess - std::max(0, stepsIn(p) - 14) * 1.2f - (men > 4 ? (men - 4) * 1.5f : 0); for (int e = 0; e < 128; e++) if (!ev[e] && strchr(q.ev, e ? e : 1)) v -= 9; tr.push_back({ v + std::min(back, 6) * 1.f, g, p, pr }); continue; }
        if (v > best) { best = v; c.g = g; c.p = p; c.prop = pr; }
    }
    if (tr.size() > 3) std::partial_sort(tr.begin(), tr.begin() + 3, tr.end(), [](const Try& x, const Try& y) { return x.v > y.v; }); for (size_t k = 0; k < tr.size() && k < 3; k++) { const Hard h = howHard(b, c.s, tr[k].g, tr[k].p, 12000); const float v = tr[k].v + h.rate() * 7; if (v > best) { best = v; c.g = tr[k].g; c.p = tr[k].p; c.prop = tr[k].pr; } }
    if (best > -1e8f) c.score = best; else c.score = -150;
}
static bool place(Cand& c, R& r, bool ladder, int k) {   // somewhere it may be
    Board& b = c.b; St& s = c.s; if (ladder) { int L = s.len[k], a = r.i(2); s.ax[k] = (uint8_t)a; s.l[k] = (uint8_t)((1 + r.i(b.h - 2 - (a ? L - 1 : 0))) * b.w + 1 + r.i(b.w - 2 - (a ? 0 : L - 1))); if (s.held == k + 1) s.p = (uint8_t)s.tile(b, k, r.i(L)); }
    else { int L = b.bl[k], a = L > 1 ? r.i(2) : 0; b.bax[k] = (uint8_t)a; s.c[k] = (uint8_t)((1 + r.i(b.h - 2 - (a ? L - 1 : 0))) * b.w + 1 + r.i(b.w - 2 - (a ? 0 : L - 1))); } return true;
}
static void machine(Board& b, R& r, bool weld) {   // onto a line somewhere on open ground
    for (int t = 0; t < 60; t++) { const int i = (1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2), k = r.i(2), j = i + (k ? b.w : 1); if (rim(b, j) || b.t[i] != T_FLOOR || b.t[j] != T_FLOOR || b.ch[i] || b.ch[j] || (b.mk[i] & (k ? SAW_Y | WELD_Y : SAW_X | WELD_X))) continue; b.mk[i] |= (weld ? WELD_X : SAW_X) << k; return; }
}
static void random(Cand& c, const Spec& q, R& r) {
    Board& b = c.b; St& s = c.s; b = Board(); s = St(); b.w = q.w; b.h = q.h; for (int i = 0; i < b.w * b.h; i++) b.t[i] = rim(b, i) ? T_WALL : T_FLOOR; auto put = [&](int x, int y, int t) { if (x > 0 && y > 0 && x < b.w - 1 && y < b.h - 1) b.t[y * b.w + x] = (uint8_t)t; };
    for (int k = 0; k < q.ice; k++) { int x = 1 + r.i(b.w - 3), y = 1 + r.i(b.h - 3), w = 2 + r.i(4), h = 2 + r.i(3); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put(x + i, y + j, T_ICE); }
    for (int k = 0; k < q.walls;) { int x = 1 + r.i(b.w - 2), y = 1 + r.i(b.h - 2), d = r.i(2), n = 1 + r.i(3); for (int i = 0; i < n; i++) put(x + d * i, y + !d * i, T_WALL); k += n; }
    int col = 2 + r.i(b.w - 5); for (int k = 0; k < q.water; k++) { int n = 1 + (r.i(3) == 0); if (r.i(3)) { for (int y = 1; y < b.h - 1; y++) for (int i = 0; i < n; i++) if (r.i(14)) put(col + i, y, T_WATER); col += n + (r.i(2) ? 0 : 2); } else { int y = 2 + r.i(b.h - 4); for (int x = 1; x < b.w - 1; x++) if (r.i(14)) put(x, y, T_WATER); } }
    for (int k = 0; k < q.fences; k++) { int x = 1 + r.i(b.w - 2), y = 1 + r.i(b.h - 2), d = r.i(2); for (int i = 0; i < 2 + r.i(3); i++) put(x + d * i, y + !d * i, T_FENCE); }
    for (int k = 0; k < q.gates; k++) { bool v = r.i(3) > 0; int at = v ? 3 + r.i(b.w - 6) : 3 + r.i(b.h - 6), n = v ? b.h : b.w, g = 1 + r.i(n - 2); for (int j = 1; j < n - 1; j++) put(v ? at : j, v ? j : at, T_WALL); int i = v ? g * b.w + at : at * b.w + g; b.t[i] = T_GATE; b.ch[i] = (uint8_t)(k + 1); for (int t = 0; t < 40; t++) { int e = (1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2); if (b.t[e] == T_FLOOR && !b.ch[e]) { b.ch[e] = (uint8_t)(k + 1); break; } } }
    s.nl = (uint8_t)strlen(q.ladders); s.n = (uint8_t)strlen(q.blocks); s.held = 1; for (int k = 0; k < s.nl; k++) { s.len[k] = (uint8_t)(q.ladders[k] - '0'); s.col[k] = (uint8_t)k; } for (int k = 0; k < s.n; k++) b.bl[k] = (uint8_t)(q.blocks[k] - '0');
    if (q.mate == 1 || q.mate == 2) { const bool v = r.i(4) > 0; const int at = v ? 3 + r.i(b.w - 6) : 3 + r.i(b.h - 6), n = 1 + (r.i(3) == 0); for (int j = 1; j < (v ? b.h : b.w) - 1; j++) for (int k = 0; k < n; k++) if (k == 0 || r.i(3)) put(v ? at + k : j, v ? j : at + k, r.i(7) == 0 ? T_WALL : q.mate == 1 ? T_FENCE : T_WATER); }
    for (int k = 0; k < q.saws; k++) machine(b, r, false); for (int k = 0; k < q.welds; k++) machine(b, r, true);
    for (int t = 0; t < 600; t++) { if (q.mate) s.p2 = (uint8_t)((1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2)); for (int k = 0; k < s.nl; k++) place(c, r, true, k); for (int k = 0; k < s.n; k++) place(c, r, false, k); if (sane(b, s)) return; }
}
static void mutate(Cand& c, const Spec& q, R& r) {
    Board& b = c.b; St& s = c.s; for (int n = 1 + r.i(3); n > 0; n--) { int i = (1 + r.i(b.h - 2)) * b.w + 1 + r.i(b.w - 2), k = r.i(16);
        if (q.mate && r.i(9) == 0) { if (r.i(2)) s.p2 = (uint8_t)i; else { const int j = nextTile(b, s.p2, DX[k & 3], DY[k & 3]); if (j > 0) s.p2 = (uint8_t)j; } continue; }
        if (b.nm && r.i(6) == 0) { int e = -1, m = 0; for (int j = 0; j < b.w * b.h; j++) if (b.mk[j] && r.i(++m) == 0) e = j; if (e < 0) continue; int bit = 0; m = 0; for (int f = 1; f < 16; f <<= 1) if ((b.mk[e] & f) && r.i(++m) == 0) bit = f; const bool weld = bit >= WELD_X; b.mk[e] &= ~bit; if (r.i(2)) machine(b, r, weld); else { const int j = nextTile(b, e, DX[k & 3], DY[k & 3]); if (j > 0) b.mk[j] |= bit; } continue; }
        if (q.mate && q.mate < 3 && r.i(8) == 0) { const int d = r.i(4), j = nextTile(b, i, DX[d], DY[d]), T = q.mate == 1 ? T_FENCE : T_WATER; if (j > 0 && !rim(b, j) && !b.ch[i] && !b.ch[j]) { if (b.t[i] == T) b.t[j] = (uint8_t)T; else if (b.t[j] == T) b.t[i] = (uint8_t)T; } continue; }
        if (k < 6) { if (b.ch[i]) continue; int o = r.i(12); if (q.mate == 1 && o == 9) { b.t[i] = T_FENCE; continue; } if (q.mate == 2 && o == 9) { b.t[i] = T_WATER; continue; } b.t[i] = o < 5 ? T_FLOOR : o < 8 ? T_WALL : o < 10 && q.water ? T_WATER : o < 11 && q.ice ? T_ICE : q.fences ? T_FENCE : q.ice ? T_ICE : T_FLOOR; }
        else if (k < 8 && s.n) place(c, r, false, r.i(s.n)); else if (k == 8 && s.held) s.p = (uint8_t)s.tile(b, s.held - 1, r.i(s.len[s.held - 1])); else if (k == 9 && s.nl > 1) place(c, r, true, 1 + r.i(s.nl - 1)); else if (k == 10) place(c, r, true, 0);
        else if (k == 11) { int a = s.held - 1, d = r.i(4), l = nextTile(b, s.l[a], DX[d], DY[d]), p = nextTile(b, s.p, DX[d], DY[d]); if (l >= 0 && p >= 0) { s.l[a] = (uint8_t)l; s.p = (uint8_t)p; } }
        else if (k == 12 && q.gates) { int e = -1, m = 0; for (int j = 0; j < b.w * b.h; j++) if (b.ch[j] && r.i(++m) == 0) e = j; if (e >= 0 && !b.ch[i]) { int t = b.t[e]; b.ch[i] = b.ch[e]; b.ch[e] = 0; b.t[e] = t == T_GATE ? b.t[i] == T_WALL ? T_WALL : T_FLOOR : T_FLOOR; b.t[i] = (uint8_t)t; } }
        else if (k == 13) { int d = r.i(2), j = nextTile(b, i, DX[d], DY[d]); if (j > 0 && !rim(b, j)) { std::swap(b.t[i], b.t[j]); std::swap(b.ch[i], b.ch[j]); } }
        else { St o; if (stepSim(b, s, r.i(8), o) && !o.sunk && o.held == 1 && b.t[o.p] == T_FLOOR) s = o; } }
}
static std::string mapText(const Board& b) { std::string m; for (int i = 0; i < b.w * b.h; i++) { if (i && !b.x(i)) m += '|'; m += b.t[i] == T_GATE ? "?AB"[b.ch[i]] : b.t[i] == T_FLOOR ? ".ab"[b.ch[i]] : ".#~=,?"[b.t[i]]; } return m; }
static std::string thingText(const Board& b, const St& s) {
    std::string o; char t[80]; for (int k = 0; k < s.nl; k++) { const bool h = s.held == k + 1; if (h) snprintf(t, sizeof t, "%c%d %d %d %d %d", s.ax[k] ? 'V' : 'H', s.len[k], b.x(s.l[k]), b.y(s.l[k]), s.on(b, k, s.p), s.red[k]); else snprintf(t, sizeof t, "%c%d %d %d %d", s.ax[k] ? 'v' : 'h', s.len[k], b.x(s.l[k]), b.y(s.l[k]), s.red[k]); o += (o.empty() ? "" : ", ") + std::string(t); }
    for (int k = 0; k < s.n; k++) { snprintf(t, sizeof t, ", %c%d %d %d", b.bax[k] ? 'd' : 'o', b.bl[k], b.x(s.c[k]), b.y(s.c[k])); o += t; }
    for (int i = 0; i < b.w * b.h; i++) for (int f = 0; f < 4; f++) if (b.mk[i] >> f & 1) { snprintf(t, sizeof t, ", %c%d %d %d", f > 1 ? 'w' : 's', 1 + (f & 1), b.x(i), b.y(i)); o += t; } if (s.p2 != NOBODY) { snprintf(t, sizeof t, ", m1 %d %d", b.x(s.p2), b.y(s.p2)); o += t; } return o;
}
static std::string show(const Cand& c) {
    const Board& b = c.b; std::string o; for (int y = 0; y < b.h; y++) { std::string a, g; for (int x = 0; x < b.w; x++) { int i = y * b.w + x; char f = b.t[i] == T_GATE ? "?AB"[b.ch[i]] : b.t[i] == T_FLOOR ? ".ab"[b.ch[i]] : ".#~=,?"[b.t[i]], h = f; int k = c.s.block(b, i); if (k >= 0) h = "o23"[b.bl[k] - 1]; for (int q = 0; q < c.s.nl; q++) if (c.s.on(b, q, i) >= 0) h = i == c.s.p ? '@' : q + 1 == c.s.held ? 'H' : 'l'; if (i == c.s.p2) h = 'M'; a += h; bool G = false; for (int j = 0; j < c.g.len; j++) G |= i == c.g.l + j * (c.g.ax ? b.w : 1); g += i == c.prop ? 'P' : G ? 'G' : f; } o += "  " + a + "    " + g + "\n"; } return o;
}
static std::string report(const Cand& c, int need) { char h[300]; const Hard d = howHard(c.b, c.s, c.g, c.p, 1000000); snprintf(h, sizeof h, "score %.1f  hard %.2f (tried %d, needed %d, lure %d)  %d steps  ", c.score, d.rate(), d.tried, d.needed, d.lure, stepsIn(c.p)); std::string r = h + pathText(c.p) + "\n" + show(c); snprintf(h, sizeof h, "%d, %d,\n      \"%s\", \"%s\", %d, %d, %d, %d, %d, %d\n", c.b.x(c.prop), c.b.y(c.prop), mapText(c.b).c_str(), thingText(c.b, c.s).c_str(), c.b.x(c.g.l), c.b.y(c.g.l), c.g.ax, c.g.len, stepsIn(c.p), need); return r + "  " + h; }

#include "deep.h"
#include "lab.h"
#include "hunt.h"
#include "rooms.h"
#include "spice.h"
#include "tidy.h"
#include <atomic>
// ---- a finished room turned over. A turned puzzle is the same puzzle, only the keys have to be written down again
struct Turned { std::string map, things, keys; int v = 0, use[4] = {}; float cost = 0; };
struct TurnAct { int w, kind, d; };   // kind: a move of room.h. d: walking and levers, which way on the screen; turning, 1 clockwise
static std::vector<TurnAct> turnActs(const RoomRules& R, RoomS s, const char* keys) {
    std::vector<TurnAct> r; for (; *keys; keys++) { if (*keys == '/') { s.who ^= 1; continue; } const int w = s.who, m = roomMove(*keys); const bool has = s.held(w) >= 0; if (m == RM_FWD || m == RM_BACK) r.push_back({ w, RM_FWD, m == RM_FWD ? s.d[w] : (s.d[w] + 2) & 3 }); else if (m == RM_LEFT || m == RM_RIGHT) { if (has) r.push_back({ w, RM_RIGHT, m == RM_RIGHT }); } else r.push_back({ w, m, has || m == RM_LADDER ? -1 : s.d[w] }); RoomS o; R.step(s, w, m, o); s = o; } return r;
}
static std::string turnKeys(const RoomRules& R, RoomS s, const std::vector<TurnAct>& acts) {
    std::string r; auto go = [&](int m) { RoomS o; r += "wsad^v "[m]; if (!R.step(s, s.who, m, o)) return false; s = o; return true; }; for (const TurnAct& a : acts) {
        if (s.who != a.w) { s.who = (uint8_t)a.w; r += '/'; } const bool has = s.held(a.w) >= 0; if (a.kind == RM_RIGHT) { if (!go(a.d ? RM_RIGHT : RM_LEFT)) return "?"; continue; } if (a.d < 0) { if (!go(a.kind)) return "?"; continue; }
        const int t = (a.d - s.d[a.w]) & 3; if (a.kind == RM_FWD && t == 2) { if (!go(RM_BACK)) return "?"; continue; } if (has && t) return "?"; if (t == 3) go(RM_LEFT); else for (int k = 0; k < t; k++) go(RM_RIGHT); if (!go(a.kind)) return "?"; } return R.done(s) ? r : "?";
}
static Turned turnRoom(const RoomLv& L, int v) {
    Turned T; T.v = v; std::vector<std::string> g(1); for (const char* c = L.map; *c; c++) if (*c == '|') g.push_back(""); else g.back() += *c; const int w = (int)g[0].size(), h = (int)g.size(); const bool fx = v & 1, fy = v & 2, tr = v & 4; auto to = [&](int x, int y, int& X, int& Y) { if (fx) x = w - 1 - x; if (fy) y = h - 1 - y; X = tr ? y : x; Y = tr ? x : y; };
    const int W = tr ? h : w, H = tr ? w : h; std::vector<std::string> o(H, std::string(W, ' ')); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int X, Y; to(x, y, X, Y); o[Y][X] = g[y][x]; } for (int y = 0; y < H; y++) { if (y) T.map += '|'; T.map += o[y]; }
    for (const char* q = L.things; *q;) { while (*q == ' ' || *q == ',') q++; if (!*q) break; const char* e = strchr(q, ','); std::string s(q, e ? e - q : strlen(q)); q += s.size(); if (!T.things.empty()) T.things += ", "; char c = s[0]; int n = 2, x = 0, y = 0; if (c == 'a' || c == 'b') { T.things += s; continue; } const bool num = strchr("hvgG", c) != 0; if (num) sscanf(s.c_str() + 1, "%d %d %d", &n, &x, &y); else sscanf(s.c_str() + 1, "%d %d", &x, &y); if (c == 'm' || c == 'p') n = 1;
        const bool down = strchr("vGSW", c) != 0; int X0, Y0, X1, Y1; to(x, y, X0, Y0); to(x + (down ? 0 : n - 1), y + (down ? n - 1 : 0), X1, Y1); if (tr) { static const char F[] = "hvgGsSwW"; if (const char* k = strchr(F, c)) c = F[(k - F) ^ 1]; } char b[40]; if (num) snprintf(b, sizeof b, "%c%d %d %d", c, n, std::min(X0, X1), std::min(Y0, Y1)); else snprintf(b, sizeof b, "%c %d %d", c, std::min(X0, X1), std::min(Y0, Y1)); T.things += b; }
    RoomRules R, Q; RoomS s, z; if (!R.read(L.map, L.things, s) || !Q.read(T.map.c_str(), T.things.c_str(), z)) { T.keys = "?"; return T; } auto acts = turnActs(R, s, L.keys); const bool flip = (fx + fy + tr) & 1; for (TurnAct& a : acts) if (a.kind == RM_RIGHT) a.d ^= flip; else if (a.d >= 0) { int dx = DX[a.d], dy = DY[a.d]; if (fx) dx = -dx; if (fy) dy = -dy; if (tr) std::swap(dx, dy); for (int d = 0; d < 4; d++) if (DX[d] == dx && DY[d] == dy) { a.d = d; break; } if (a.kind != RM_FWD) T.use[a.d]++; } T.keys = turnKeys(Q, z, acts);
    // what is bad: a lever worked from behind, beams in the front row, something tall in front of something low, a room that is taller than it is wide
    auto high = [&](int x, int y) { const char c = o[y][x]; return c == '#' ? (y == H - 1 ? 0 : 5) : c >= '1' && c <= '3' ? c - '0' : c >= 'x' && c <= 'z' ? c - 'x' + 1 : c == 'a' || c == 'b' ? 1 : strchr("ABCD", c) ? 2 : 0; }; T.cost = (T.use[1] ? 60.f + T.use[1] : 0) + std::max(0, H - W) * 2.5f + (v ? .4f : 0);
    for (int x = 0; x < W; x++) { T.cost += o[H - 1][x] == '#' ? 4.f : strchr("ABCD", o[H - 1][x]) ? 30.f : 0; } auto thing = [&](int x, int y) { const int i = Q.at(x, y); bool t = o[y][x] == '~' || strchr("ABCD", o[y][x]) || Q.b.mk[i]; for (int k = 0; k < 2; k++) t |= z.p[k] == i || Q.goal.pad[k] == i; return t; };
    for (int y = 1; y < H; y++) for (int x = 1; x < W - 1; x++) for (int k = 1; k < 3 && y - k > 0; k++) { const float over = high(x, y) - high(x, y - k) - (k - 1) * 3 - 1.f; if (over > 0) T.cost += over * (thing(x, y - k) ? 1.2f : .5f); } return T;
}
static void turnRooms(FILE* out) {
    FILE* inc = fopen("src/roomlist.inc", "w"); if (!inc) return; fprintf(inc, "    // written by gen.req \"-5 o\". The first rooms, made for walls that go all the way up. Those are cut down as far as nothing changes (\"-5 w\"): what still goes up in front has to\n"); std::vector<int> n(4, 0); WallCut C;
    for (int i = 2; i < NROOM; i++) {
        const RoomLv& L = ROOMS[i]; if (i == 2 + NOLD) fprintf(inc, "    // the second ones, bred for low walls: the ladder has to swing out over them\n"); std::vector<Turned> t; int best = -1; float bc = 1e9f; for (int v = 0; v < 8; v++) { t.push_back(turnRoom(L, v)); const Turned& T = t.back(); if (T.keys[0] == '?') { fprintf(out, "%s, turn %d: the way is lost\n", L.name, v); continue; } int d = -1; for (int k = 0; k < 4; k++) if (T.use[k] && (d < 0 || T.use[k] > T.use[d])) d = k; const float c = T.cost + (d >= 0 ? n[d] * 1.6f : 0); if (c < bc) { bc = c; best = v; } }
        if (best < 0) continue; Turned T = t[best]; for (int k = 0; k < 4; k++) n[k] += T.use[k] > 0;
        // high shelves come in twos at least: the old rooms had them all round, so one more changes nothing. The check below has the last word
        if (i < 2 + NOLD) { const int W = (int)T.map.find('|'); std::string q = T.map; for (int x = 0; x < W; x++) if (T.map[x] == '#' && (!x || T.map[x - 1] != '#') && T.map[x + 1] != '#') { const int y = x < W / 2 ? (x ? x - 1 : x + 1) : (x < W - 1 ? x + 1 : x - 1); if (q[y] >= 'x' && q[y] <= 'z') q[y] = '#'; } T.map = q; }
        C.things = T.things; C.keys = T.keys; C.needs = L.needs; C.deed.clear(); C.at.clear(); const bool ok = C.same(T.map, true); fprintf(out, "%s %d %s: turn %d, cost %.1f instead of %.1f, levers used right %d down %d left %d up %d%s\n", ok ? "ok   " : "CHECK", i, L.name, best, T.cost, t[0].cost, T.use[0], T.use[1], T.use[2], T.use[3], ok ? "" : (", " + C.why).c_str());
        std::string pic = T.map; for (char& c : pic) if (c == '|') c = '\n'; fprintf(out, "%s\n%s\n", T.things.c_str(), pic.c_str()); fprintf(inc, "    { \"%s\", \"%s\", \"%s\", 0x%xu, \"%s\" },\n", L.name, T.map.c_str(), T.things.c_str(), L.needs, T.keys.c_str()); fflush(out); }
    fprintf(out, "rooms with a lever worked looking right %d, down %d, left %d, up %d\n", n[0], n[1], n[2], n[3]); fclose(inc);
}
// The room and the idea are given, only the crates (n of them) are still to be placed. With two plates the idea is that a crate on each of them looks right and
// is a dead end. With one: the plate lies where the ladder has to turn, so with the gate open
// and the ladder still the wrong way round it must be too late, always. trap: how many such positions there are; leaks: from how many of them it can still be done
static int trapOf(const Board& b, const Graph& G, const Player& P, const Goal& g, int& leaks) { int t = 0; leaks = 0; for (size_t i = 0; i < G.st.size(); i++) { const St& s = G.st[i]; bool on = b.np > 1 || (s.held && s.ax[s.held - 1] != g.ax); for (int k = 0; k < b.np && on; k++) on = s.block(b, b.plate[k]) >= 0; if (on) { t++; leaks += P.togo[i] >= 0; } } return t; }
static void placeCrates(FILE* out, const Cand& base, int n) {
    std::vector<int> spots; const Board& b = base.b; for (int i = 0; i < b.w * b.h; i++) if (b.t[i] == T_FLOOR && !base.s.inUse(b, i)) { bool goal = false; for (int j = 0; j < base.g.len; j++) goal |= i == base.g.l + j * (base.g.ax ? b.w : 1) && b.y(i) > 5; if (!goal) spots.push_back(i); }
    std::vector<std::vector<int>> sets; std::vector<int> cur; std::function<void(size_t)> pick = [&](size_t from) { if ((int)cur.size() == n) { sets.push_back(cur); return; } for (size_t i = from; i < spots.size(); i++) { cur.push_back(spots[i]); pick(i + 1); cur.pop_back(); } }; pick(0);
    struct Hit { float v; Cand c; int trap, leaks, places, alive; float r; }; std::vector<Hit> top; std::mutex mx; std::atomic<int> next{ 0 }; int solvable = 0, tight = 0, big = 0; std::vector<std::thread> th;
    for (int t = 0; t < 6; t++) th.emplace_back([&]() { Graph G; for (;;) { const int i = next++; if (i >= (int)sets.size()) return; Cand c = base; for (int q : sets[i]) { c.b.bl[c.s.n] = 1; c.s.c[c.s.n++] = (uint8_t)q; } try {
        if (!G.run(c.b, c.s, 260000)) { std::lock_guard<std::mutex> g(mx); big++; continue; } const int e = G.best[c.g.len][c.g.ax][c.g.l]; if (e < 0) continue; const Player P(c.b, G, c.g); int leaks, trap = trapOf(c.b, G, P, c.g, leaks); { std::lock_guard<std::mutex> g(mx); solvable++; if (trap > 20 && !leaks) tight++; }
        if (G.dist[e] < 14 || G.dist[e] > 45) continue; c.p = G.path(e); const float r = sqrtf(average(P, 60, 2, 4000) * average(P, 250, 2, 4000)) / G.dist[e]; const int al = 100 * P.alive / (int)G.st.size(); Hit h = { 10 * log2f(r + 1) - al * .15f + setups(c.b, c.s, c.p) * .5f - (trap ? 15.f * leaks / trap : 15.f), c, trap, leaks, (int)G.st.size(), al, r };
        std::lock_guard<std::mutex> g(mx); top.push_back(h); std::sort(top.begin(), top.end(), [](const Hit& x, const Hit& y) { return x.v > y.v; }); if (top.size() > 4) top.pop_back(); } catch (const std::bad_alloc&) { G = Graph(); Sleep(2000); } } });
    for (auto& x : th) x.join(); fprintf(out, "==== %d ways to put %d crates, %d can be done, %d with a tight trap, %d too big\n%s\n", (int)sets.size(), n, solvable, tight, big, top.empty() ? show(base).c_str() : "");
    for (const Hit& h : top) fprintf(out, "%.1f  %d steps, %d set-ups, %d places, %d%% alive, ratio %.0f, trap %d leaks %d  %s\n%s  \"%s\", \"%s\"\n\n", h.v, stepsIn(h.c.p), setups(h.c.b, h.c.s, h.c.p), h.places, h.alive, h.r, h.trap, h.leaks, pathText(h.c.p).c_str(), show(h.c).c_str(), mapText(h.c.b).c_str(), thingText(h.c.b, h.c.s).c_str()); fflush(out);
}
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) { printf("CRASH %08lx at +%llx, address %llx\n", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0)), (unsigned long long)(e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0)); fflush(stdout); return EXCEPTION_EXECUTE_HANDLER; }
int main(int argc, char** argv) {
    SetUnhandledExceptionFilter(crashed); std::set_terminate([]() { try { if (auto p = std::current_exception()) std::rethrow_exception(p); } catch (const std::exception& e) { printf("THROWN %s\n", e.what()); } catch (...) {} fflush(stdout); _exit(3); }); atexit([]() { printf("the end\n"); fflush(stdout); }); printf("started\n"); fflush(stdout);
    if (argc > 2 && atoi(argv[1]) == -5 && argv[2][0] == 'T') { SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); return tidyAll(); }   // before gen.txt is opened, so it can run next to a long search
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); FILE* out = fopen("obj/gen.txt", "w"); if (!out) return 1; float secs = argc > 1 ? (float)atof(argv[1]) : 20; std::vector<int> todo; for (int i = 2; i < argc; i++) todo.push_back(atoi(argv[i])); if (todo.empty()) for (int i = 0; i < NSPEC; i++) todo.push_back(i);
    // the test rooms: "-5 0" checks the rules and takes apart what is in obj\rooms.txt ("-5 1": step by step), "-5 60 5 7": 60 seconds each for the breeds 5 and 7 of src\hunt.h, "-5 60": for all of them. A k after the seconds is how many thousand positions a room may have
    // "-5 q": every finished room of rooms.h. Is the written way one of the shortest, is every ladder laid down and lever moved on it forced, is every trick needed, and can the goal be reached with fewer of either
    if (secs == -5 && argc > 2 && argv[2][0] == 'q') {
        std::vector<std::string> res(NROOM); std::atomic<int> next{ 0 }; std::vector<std::thread> th; for (int t = 0; t < 9; t++) th.emplace_back([&]() { WallCut C; for (;;) { const int i = next++; if (i >= NROOM) return; const RoomLv& L = ROOMS[i]; if (!L.needs) continue; C.things = L.things; C.keys = L.keys; C.needs = L.needs; C.deed.clear(); C.at.clear(); const bool ok = C.same(L.map, true); RoomRules R; RoomS s; roomStart(i, R, s); const RoomProof P = roomProof(R, s, C.cap, C.S); std::string dead; for (int k = 0; k < s.n; k++) { bool used = false; for (const RoomDeed& D : C.deed) used |= D.lay; if (!used) dead = ", nothing is ever laid down"; }
            const std::string d = std::to_string(C.deed.size()); res[i] = std::string(ok && P.forced == P.deeds && (int)C.deed.size() == P.deeds ? "ok    " : "CHECK ") + std::to_string(i) + " " + L.name + ": " + (ok ? "all " + d + " deeds of the written way forced" : C.why) + ", " + std::to_string(P.forced) + " of " + std::to_string(P.deeds) + " in the proof, " + std::to_string(C.len) + " steps, needs " + trickList(P.needs) + dead; } }); for (auto& x : th) x.join(); for (const auto& r : res) if (!r.empty()) fprintf(out, "%s\n", r.c_str()); fclose(out); return 0; }
    // "-5 o": turns and mirrors every finished room so that it can be seen best and no lever has to be worked from behind it, looking at the screen. Writes src\roomlist.inc
    if (secs == -5 && argc > 2 && argv[2][0] == 'o') { turnRooms(out); fclose(out); return 0; }
    // "-5 T" cleans up what was picked from the three below; see src\tidy.h
    // "-5 l", "-5 W 300 2 3", "-5 S 300 8 9", "-5 N 300 0 4": see src\spice.h. A k behind the seconds again is thousands of positions; without numbers it is every room, or every notion
    if (secs == -5 && argc > 2 && argv[2][0] == 'l') { spiceList(out); fclose(out); return 0; }
    if (secs == -5 && argc > 3 && strchr("WSN", argv[2][0])) { const int m = argv[2][0] == 'W' ? 1 : argv[2][0] == 'S' ? 2 : 3; const char* k = strchr(argv[3], 'k'); std::vector<int> which; for (int i = 4; i < argc; i++) if (argv[i][0] == 'm') g_most = atoi(argv[i] + 1); else which.push_back(atoi(argv[i])); if (which.empty()) for (int i = m < 3 ? 2 : 0; i < (m < 3 ? NROOM : (int)O_N); i++) which.push_back(i); for (int i : which) { spice(out, m, (float)atof(argv[3]), i, k ? atoi(k + 1) * 1000 : 300000); printf("%d done\n", i); fflush(stdout); } fclose(out); return 0; }
    if (secs == -5 && argc > 2 && argv[2][0] == 'w') { huntWalls(out, 9); fclose(out); return 0; }   // "-5 w": the outer walls of finished rooms, cut down as far as the puzzle stays the same
    if (secs == -5) { const float each = argc > 2 ? (float)atof(argv[2]) : 0; const char* kk = argc > 2 ? strchr(argv[2], 'k') : 0; const size_t cap = kk ? (size_t)atoi(kk + 1) * 1000 : 60000; if (each <= 1) { const int bad = roomTest([&](const std::string& w, bool c) { fprintf(out, "%s %s\n", c ? "ok  " : "FAIL", w.c_str()); fflush(out); }); fprintf(out, "%d wrong\n\n", bad); huntRead(out, each == 1); } else if (argc > 3) { for (int i = 3; i < argc; i++) if (argv[i][0] == 'r') huntTune(out, each, 9, cap); else if (argv[i][0] == 'f') { if (atoi(argv[i] + 1) < D_N) huntFor(out, each, atoi(argv[i] + 1), 9, cap); } else if (atoi(argv[i]) >= 0 && atoi(argv[i]) < NBREED) hunt(out, each, atoi(argv[i]), 9, cap); } else for (int i = 0; i < NBREED; i++) hunt(out, each, i, 9, cap); fclose(out); return 0; }
    if (secs == -4) { g_tryPush = argc > 2 ? atoi(argv[2]) : 1; const float each = argc > 3 ? (float)atof(argv[3]) : 0; if (each <= 0) labOld(out); else for (int h = P_ANY; h < H_N; h++) { bool on = argc <= 4; for (int i = 4; i < argc; i++) on |= atoi(argv[i]) == h; if (on) labSearch(out, each, h); } fclose(out); return 0; }   // the try-out rule of sim.h: "-4 1 0" goes through the finished jobs with it, "-4 1 20" looks for what it makes possible
    if (secs == -3) { const float each = argc > 2 ? (float)atof(argv[2]) : 0; if (each <= 0) labKnown(out); else if (argc > 3) { for (int i = 3; i < argc; i++) if (atoi(argv[i]) >= 0 && atoi(argv[i]) < H_N) labSearch(out, each, atoi(argv[i])); } else for (int h = 0; h < H_N; h++) labSearch(out, each, h); fclose(out); return 0; }
    if (secs == -2) {   // boards thought up by hand, from obj\draft.txt: the map, the things and the goal (x y direction length), with a ; between them
        if (argc > 3) g_tryPush = atoi(argv[3]);
        FILE* in = fopen("obj/draft.txt", "r"); if (!in) return 1; char ln[1000];
        while (fgets(ln, sizeof ln, in)) {
            char* a = strchr(ln, ';'); if (!a) continue; *a++ = 0; char* q = strchr(a, ';'); if (!q) continue; *q++ = 0; Cand c; int x = 0, y = 0, L = 0; if (sscanf(q, "%d %d %d %d", &x, &y, &c.g.ax, &L) != 4 || !parseMap(ln, c.b, c.s, a)) { fprintf(out, "CAN'T READ %s\n", ln); continue; } c.g.len = L; c.g.l = y * c.b.w + x; c.prop = -1;
            const char* star = strchr(q, '*'); if (star) { placeCrates(out, c, atoi(star + 1)); continue; }   // "* 3" after the goal: put three crates everywhere
            Graph G; bool big = true; for (int go = 0; go < 60; go++) try { big = !G.run(c.b, c.s, 900000); break; } catch (const std::bad_alloc&) { G = Graph(); Sleep(3000); } if (big) { fprintf(out, "too big\n%s\n", show(c).c_str()); fflush(out); continue; } const int e = G.best[L][c.g.ax][c.g.l]; if (e < 0) { fprintf(out, "NO SOLUTION, %d places\n%s\n", (int)G.st.size(), show(c).c_str()); continue; }
            c.p = G.path(e); const Player P(c.b, G, c.g); const float n = (float)stepsIn(c.p); int need = 0; for (int f = 1; f <= R_LAST; f <<= 1) { Solver T; if (T.run(c.b, c.s, f, c.g, 1500000) < 0 && !T.full) need |= f; }
            fprintf(out, "%d steps, %d set-ups, %d places, %d%% alive, ratio %.0f %.0f %.0f, needs %d\n%s\n%s", stepsIn(c.p), setups(c.b, c.s, c.p), (int)G.st.size(), (int)(100.f * P.alive / G.st.size()), average(P, 40, 3, 20000) / n, average(P, 150, 3, 20000) / n, average(P, 500, 3, 20000) / n, need, pathText(c.p).c_str(), show(c).c_str());
            fprintf(out, "truths needed:"); for (int h = 0; h < H_N; h++) if (doneWithout(c.b, c.s, c.g, h, 600000) == 0) fprintf(out, " [%s]", TRUTH[h].id); fprintf(out, "\n");
            St s = c.s; std::string seen; if (todo[0] > 0) for (int m : c.p) { St o; if (m == MV_SWAP) o = s.swapped(); else stepSim(c.b, s, m, o); seen += "rdlu+-EQx/"[m]; if (setup(c.b, o) != setup(c.b, s)) { Cand d = c; d.s = o; fprintf(out, " %s\n%s", seen.c_str(), show(d).c_str()); } s = o; } fprintf(out, "\n"); fflush(out);
        } fclose(in); fclose(out); return 0;
    }
    if (todo[0] == -1) { if (secs <= 0) listDeep(out); else for (size_t i = 1; i < todo.size(); i++) if (todo[i] >= 0 && todo[i] < NDEEP) searchDeep(out, secs, todo[i]); fclose(out); return 0; }
    if (secs <= 0) for (int i = 0; i < NLV; i++) { Board b; St s; Goal g; Solver S; if (!load(LV[i], b, s, g)) continue; int e = S.run(b, s, 0, g, 3000000); if (e < 0) continue; Hard h = howHard(b, s, g, S.path(e), 1000000); fprintf(out, "%5.2f  id %3d %-22s %2d steps  tried %5d needed %2d lure %2d%s\n", h.rate(), i, LV[i].name, S.dist[e], h.tried, h.needed, h.lure, h.full ? " +" : ""); fflush(out); }
    if (secs > 0 && todo[0] == 0) for (int i = 0; i < NLV; i++) { Board b; St s; Goal g; Solver S; if (!load(LV[i], b, s, g)) { fprintf(out, "job %d can't be read\n", i + 1); continue; } int e = S.run(b, s, 0, g, 3000000); std::string lost; for (int f = 1; f <= R_LAST; f <<= 1) if (LV[i].needs & f) { Solver T; if (T.run(b, s, f, g, 3000000) >= 0) lost += " " + std::to_string(f); } fprintf(out, "job %d %s: %d steps (%d written) %s%s%s\n", i + 1, LV[i].name, e < 0 ? -1 : S.dist[e], LV[i].par, e < 0 ? "" : pathText(S.path(e)).c_str(), lost.empty() ? "" : "  NOT NEEDED:", lost.c_str()); } fflush(out);
    for (int id : todo) {
        if (id < 0 || id >= NSPEC || secs <= 0) continue; const Spec& q = SPECS[id]; std::vector<Cand> top; std::mutex mx; auto t0 = std::chrono::steady_clock::now(); auto over = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() > secs; }; std::vector<std::thread> th; int tries = 0; long long evals = 0;
        for (int t = 0; t < 6; t++) th.emplace_back([&, t]() {
            R r; r.s = (uint32_t)(t * 7919 + id * 104729 + 17 + GetTickCount()) | 1; Solver S; long long n0 = 0;
            while (!over()) {
                Cand c; random(c, q, r); if (q.seed >= 0 && r.i(3)) { Goal g; load(LV[q.seed], c.b, c.s, g); for (int k = c.s.n; k < (int)strlen(q.blocks); k++) { c.b.bl[k] = (uint8_t)(q.blocks[k] - '0'); c.s.n = (uint8_t)(k + 1); for (int t = 0; t < 80; t++) { place(c, r, false, k); if (sane(c.b, c.s)) break; } } for (int k = 0; k < 4; k++) { Cand n = c; mutate(n, q, r); if (sane(n.b, n.s)) c = n; } } if (!sane(c.b, c.s)) continue; eval(c, q, S); int stuck = 0; Cand best = c;
                for (int i = 0; i < 1800 && stuck < 420 && !over(); i++) { Cand n = c; mutate(n, q, r); eval(n, q, S); n0++; float T = 4.f * (1 - i / 1800.f) + .05f; if (n.score >= c.score || r.f() < expf((n.score - c.score) / T)) c = n; if (c.score > best.score + .01f) { best = c; stuck = 0; } else stuck++; if (i == 260 && best.score < -170) break; }
                if (best.score < 0) continue;
                for (int pass = 0; pass < 2; pass++) for (int i = 0; i < best.b.w * best.b.h; i++) { for (int f = 1; f < 16; f <<= 1) if (best.b.mk[i] & f) { Cand n = best; n.b.mk[i] &= ~f; eval(n, q, S); if (n.score >= best.score) best = n; } if (rim(best.b, i) || (best.b.t[i] == T_FLOOR && !best.b.ch[i])) continue; Cand n = best; n.b.t[i] = T_FLOOR; n.b.ch[i] = 0; eval(n, q, S); if (n.score >= best.score) best = n; }   // take out what isn't needed
                std::lock_guard<std::mutex> g(mx); tries++; bool dup = false; for (Cand& k : top) if (k.p == best.p && k.g.l == best.g.l) dup = true; if (!dup) { top.push_back(best); std::sort(top.begin(), top.end(), [](const Cand& a, const Cand& b2) { return a.score > b2.score; }); if (top.size() > 4) top.pop_back(); }
            } std::lock_guard<std::mutex> g(mx); evals += n0; });
        for (auto& x : th) x.join(); fprintf(out, "==== %s (%d climbs, %lld boards)\n", q.name, tries, evals); for (Cand& c : top) fprintf(out, "%s\n", report(c, q.need).c_str()); fflush(out);
    }
    fclose(out); return 0;
}
