// rooms.h - the test rooms. How a map is written is explained at RoomRules::read in room.h.
// Every room after the first two was found by src/hunt.h and has one way only: the self-test proves that nobody gets there without the tricks in needs (bits of the list TRICK),
// and that every ladder laid down and every lever moved on that way has to be exactly there. keys: that way, as roomKeys writes it.
#pragma once
#include "room.h"

struct RoomLv { const char *name, *map, *things; uint32_t needs; const char* keys; };
static const RoomLv ROOMS[] = {
    { "Free room", "yyyyyzzz#xxx|y123..3....x|y..........x|x.......2..x|x..........x|x..........x|x.1..1...13x|xxxxxxxxxxxx", "h4 2 4, m 3 5, m 8 5", 0, "" },
    { "Playground", "yyyy##xxxxzz|y12.......3z|x....aa...2z|B.1..aa....x|x..........x|x.bb..#.~~.x|x.bb..1.~~.x|xxxxxxxAxxxx", "h4 2 4, h2 8 4, h3 3 1, m 1 6, m 7 6, a0, b1, s 8 1, w 7 3", 0, "" },
    { "Over the wall", "yyyyyyy|y.3...y|x2.~3.y|x.3.~.y|x.3.~.y|xyxxyyy", "h5 1 1, m 3 3, m 4 2, G5 2 -3", 0x40001800u, "/awaww d ss s www aa " },
    { "Locked in, let out", "xz#xxxxx|x21~...y|x...2..y|x...~3.x|xxxxxxxx", "h5 2 2, m 2 1, m 1 1, g5 -1 1", 0x40001a18u, "dwaww /wdw/ s/ ^dsd / /aw/s " },
    { "Human crane", "zzzzxxx|z1~...y|z~2...y|x..3..y|xxxxxxx", "h4 2 3, m 2 3, m 1 1, G4 2 -1", 0x4000020au, " s w sdv/dw/d^sa / aa " },
    { "One on top of the other", "xx###xxx|x.~~.~1x|x..2~~3x|y2~..~.x|yyyxxxxx", "h3 3 1, h3 4 2, m 6 2, m 6 1, p 4 1, p 1 3", 0x40017a19u, " aaa / as / /s /s/^^/ssasd ssdw" },
    { "Hold still", "x####xx|x.....x|x3....x|x~....x|x3~~..x|xxxxxyx", "h5 1 3, m 3 2, m 1 4, g5 -1 4", 0x60001800u, "wdw ^^/aw/asd / d ww a " },
    { "Under his boots", "yyyyyyy|#..3.3y|#..~13#|#...z.#|x.....#|x.....x|xxxxxxx", "h4 2 1, m 4 1, m 4 2, G4 4 2", 0x40009a00u, " a / aa / dd /saw/ waa " },
    { "Lock, lift, swing", "xxxxxx|x~#..#|x.~3.x|x.~1~y|x2..~x|xxxxxx", "v4 3 1, m 3 2, m 1 3, p 3 1, p 1 4", 0x40000a1au, " d /aw dwa / /aw/ sdwwaw/ss" },
    { "The floor leaves", "xxxxxx|x...~#|xb#32x|x..~.x|x..Bbx|xxxyxx", "v4 4 1, m 1 1, m 3 2, b2, p 4 3, p 2 1", 0x14000880u, "/wdwwdv/dwwawdwa^/ /vsawwwdw/^w" },
    { "Longer arms", "xxxxxxx|#a....x|xz.A..y|x..3.ay|x~...2y|xxxyyyy", "v4 1 1, m 3 1, m 3 3, a2, g4 5 4", 0x50000300u, "dvdww ^/a^/a/v/wwwwasssd " },
    { "Going down", "####xxx|#...3.x|#a...zA|#..2..x|xxxxyyx", "h5 1 2, m 5 2, m 3 3, a0, p 1 1, p 3 2", 0x54000800u, "^^^/awaww /v/^/vsss/dwv/aww" },
    { "Alone in the cage", "yyyy#x|x.A1ax|x2.~3x|y.~..x|yyyyxx", "h4 1 2, m 4 3, m 1 2, a3, g4 2 1", 0x52001808u, "/wavdww awaw vs w ^^" },
    { "Guillotine", "xxxxxxx|y.3~..x|y.yAa.y|y2...~y|xxxxxxy", "h5 1 2, m 2 3, m 3 3, s 2 2, a3, p 5 1, p 1 3", 0x10160600u, "/w/wavvv/aw av/dw/w^d/dwawdwaw/w" },
    { "Two halves, one prisoner", "yyy####|y#~..~y|y3..~~y|y..~1.y|yzzzxxx", "v2 4 2, v2 2 1, m 4 3, m 1 3, w 3 1, G4 5 3", 0x40a13a18u, " a^a/waw dw/ssa w/dsd  ^s w ^dsawdsaw / w^^a " },
    { "The other half is up there", "#xxAx##|#~~..~x|z~~#~1#|xa..~3#|xa2#a3x|xxxxxxx", "h2 4 4, h3 2 1, m 4 1, m 5 3, w 3 1, a2, G5 4 -2", 0x60a17a0du, "s w^/dw dw ww/v/s/^/ w/s^/aww/ w s /v/s/sss  ^d " },
    { "Dry dock", "xy#zzzz|x#.~1~z|xy.3~.z|x...~2z|xxyxxxx", "h2 1 2, v2 4 1, m 2 1, m 5 3, w 2 3, G4 4 -1", 0x60a13e18u, "dw as^a ww ass^^dwwaw saww ^^dwwas  ^^/s/wdssa /s ^aaa " },
    { "Shoebox", "zxzyAx|z1.~.#|z.~#.x|z3a.2x|zzzxxx", "h4 1 3, m 4 3, m 4 1, a3, p 1 1, p 1 3", 0x50009e1fu, "sss w ww/av/ a /s w /w/s w s w s w^a / /aw/ /s/ ^aaa/dw" },
    { "Ship in a bottle", "z##xxxx|z~~.~.x|y32z#1y|x12~1~x|xxxxxxx", "v3 3 1, h2 4 1, m 3 2, m 5 2, W 2 2, G5 2 2", 0x40e13a1au, "dw/awaww dssdsdd s dssds/ss/^/ a/ /d/w/wdw /dw / /w/wwas /sd / w " },
    { "Ten things in a row", "zyyy##y|z1.3~~y|z~#~.~y|x.~..2y|x..11~x|yxxxyxx", "h4 2 3, m 3 1, m 4 2, G4 3 -1", 0x60009e1fu, "/dw wa/dw/wdww^/www/dw / /sdw/ /s/ ^d^w s ^w s ^w /aww d " },
    { "Everything but the sink", "##yyxxx|#..~~1x|#....~x|y1.2~2z|y.~~~.z|yxxxxxx", "h4 2 4, m 5 4, m 3 3, g4 5 1", 0x60009e1bu, " ^/dw/d /aw aa / ^aa /ss d wwwwdwdwdw sdwav/aw/dsss^aw / dd " },
    { "Twelve tiles of hell", "#xyyzz|#.zzaA|#.#..x|#a3~.x|xxxxzx", "h4 1 3, m 4 2, m 4 1, a0, p 1 3, p 2 3", 0x52009aaeu, "dw asasv/^dw/^d/w/awawd ^^ aa ddv/w/vsss/dww ass/dw" },
};
static const int NROOM = sizeof ROOMS / sizeof *ROOMS;
static bool roomStart(int i, RoomRules& R, RoomS& s) { if (!R.read(ROOMS[i].map, ROOMS[i].things, s)) return false; if (!i) { s.d[0] = 3; s.d[1] = 2; } return true; }
