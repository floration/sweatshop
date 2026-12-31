// rooms.h - the test rooms. How a map is written is explained at RoomRules::read in room.h.
// Every room after the first two was found by src/hunt.h and has one way only: the self-test proves that nobody gets there without the tricks in needs (bits of the list TRICK),
// and that every ladder laid down and every lever moved on that way has to be exactly there. keys: that way, as roomKeys writes it.
#pragma once
#include "room.h"

struct RoomLv { const char *name, *map, *things; uint32_t needs; const char* keys; };
static const RoomLv ROOMS[] = {
    { "Free room", "", "", 0, "" },
    { "Playground", "##############|#12..........#|#.....aa...3.#|B..1..aa...2.#|#............#|#..bb.....~~.#|#..bb..1..~~.#|#............#|########A#####", "h4 2 4, h2 9 4, h3 4 1, m 2 6, m 8 7, a0, b1, s 9 7, w 4 7", 0, "" },
    { "Locked in, let out", "########|#....3.#|#......#|#1...1~#|#......#|#......#|########", "h4 2 3, m 5 3, m 2 5, p 5 1, p 5 3", 0x18u, "/aww/ s / /dw/w/s/w / /dw/ /s/ ^d" },
    { "Human crane", "#######|#.....#|#..3~.#|##2...#|#.....#|#######", "v4 3 1, m 2 4, m 5 2, p 2 3, p 4 4", 0x203u, "waw d w ^d /s/ ^^a dw/aw" },
    { "One on top of the other", "######|#..#.#|#3.3.#|#..~.#|######", "h3 2 2, v2 4 1, m 4 1, m 4 2, p 3 2, p 1 3", 0x5a01u, "/ s/ /^/s ss /^a/ ww/ www" },
    { "Hold still", "#########|#.......#|#22.....#|#..~..2~#|#...~.~1#|#########", "h5 1 3, m 6 3, m 4 3, p 2 4, p 7 4", 0x20001e04u, "/ /s/^w s w/dw/s w s sdwdw" },
    { "Under his boots", "#######|#..~..#|#...~.#|#...3.#|#.~~.~#|#.32.2#|#######", "h3 2 5, m 5 3, m 4 4, p 5 2, p 4 3", 0x9a00u, "/dw d w a /dw/ ^^/dwdw/ sdww" },
    { "Lock, lift, swing", "#######|#..3..#|#...3.#|#..2.2#|#.12..#|#######", "h4 2 3, m 3 3, m 5 3, G4 4 1", 0x21au, " a / /sawdwwdw/ / a /ss a " },
    { "The floor leaves", "######|#.a3a#|#.#.3#|#.~a2#|###A##", "h4 1 3, m 3 2, m 2 1, a2, p 3 1, p 4 1", 0x10000080u, "/wwdwwdwavaw /dw/^/^/ aw/aw/w/aw/aw/w" },
    { "Longer arms", "#######|#.....#|#..3a.#|#..#..#|#.....#|#.....#|#####A#", "h5 1 2, m 5 3, m 3 4, a0, p 3 2, p 2 1", 0x10000300u, "dww^/waww /^^dwwwdwwww/ w" },
    { "Going down", "#######|A.....#|#.....#|#a.3.2#|#######", "h5 1 3, m 1 1, m 5 3, a1, p 3 2, p 5 2", 0x14001800u, "dd^^/ssss /v/ /vssssaw/wawdw" },
    { "Alone in the cage", "#######|#.....#|#.#...#|#~....#|#.3b..#|###B###", "h4 2 4, m 2 4, m 1 4, b0, p 5 2, p 1 4", 0x120018a8u, "wd^^^ s wdvdw s avawwaww" },
    { "Guillotine", "#########|#.a.#...#|#~......#|#a~~22..#|#####A###", "h5 1 3, m 6 1, m 1 3, s 4 3, a3, p 1 1, p 1 3", 0x101e1800u, "dwdwwww/wwwwdvv/dwaw/^dwwww" },
    { "Two halves, one prisoner", "#######|#.....#|#222..#|#2.3..#|#.....#|#######", "v2 3 2, v2 1 3, m 1 2, m 2 2, w 2 2, g4 2 3", 0xe00018u, "dw s/w/a w/dw sd  a / d " },
    { "The other half is up there", "#######|#....~#|#~~#~1#|#a..~.#|#32#a3#|#####A#", "h2 4 3, h3 2 1, m 4 1, m 5 3, w 3 1, a2, g5 1 1", 0xa17804u, "s w/ dsaaw/s/a/s /s " },
    { "Dry dock", "#######|#.212.#|#....~#|#13#3.#|#######", "v2 2 2, h3 3 1, m 1 2, m 2 3, w 2 2, g5 1 2", 0x20a17a1cu, "ww/awwdww /awaws/s / /dw/s/dw dddsa/ww/s /ss / w^d " },
    { "Shoebox", "######|#....#|#.~3.#|#.a12#|#A####", "h4 1 3, m 3 1, m 4 2, a3, p 3 2, p 3 3", 0x10009f18u, "ssdwwvvvaw /awawwwaww^/ /^/sdvv/aw /^^/ ww /^aw/ / /s/ waw" },
    { "Ship in a bottle", "########|#.~.3..#|#.~...##|#~.1~3.#|##.....#|########", "v2 1 2, v2 2 2, m 5 3, m 3 3, w 3 2, G4 5 1", 0xa13a1du, "/s dw/s/awa/w / /a/aw/www s ^^d / /aw/ /s/ ^d w s / d " },
    { "Ten things in a row", "########|#a2a2.1#|#.2..~.#|#a~~~.a#|#313.a~#|#####A##", "h5 1 4, m 4 2, m 1 3, a3, p 5 1, p 6 1", 0x16009aadu, "s/dwawwwwdvv/awawwaww/^/wawww/^ ^^/wdvvdw/ w s/a^aw/ /aw/av/wwaw/sawaww" },
    { "Everything but the sink", "#######|#~~2~a#|#~#3.2#|##~#~.#|#~~..~#|#A#####", "h2 4 1, h3 1 4, m 4 4, m 3 2, w 3 4, a0, g5 1 4", 0x30a1fa45u, "sssd^aww w s w/awdww as ss/ /w/ / s/s^^/dss/ w s /v/s/www " },
    { "Sixteen tiles of hell", "######|#~13~#|#a3.1#|#~#~2#|#a~a.A|######", "h2 3 4, v3 4 1, m 4 3, m 2 2, a1, p 2 1, p 3 2", 0x32017e7du, " s dv s w^s wdssa/w/a/s/d/d^aw w/sa dw/^^/dww/ / /aw/ sdwdw/ a / wa saw" },
};
static const int NROOM = sizeof ROOMS / sizeof *ROOMS;
static bool roomStart(int i, RoomRules& R, RoomS& s) { if (!i) { R.start(s); return true; } return R.read(ROOMS[i].map, ROOMS[i].things, s); }
