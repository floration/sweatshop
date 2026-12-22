// levels.h - the boards, as text.
//  #  wall          .  floor         (space) nothing: mercury falls off     S  where the mercury starts
//  ^  splitter (a wedge that points away from the wall behind it)
//  0-7  goal, and the color it wants: 1 red + 2 green + 4 blue added up (0 silver, 3 yellow, 5 magenta, 6 cyan, 7 white)
//  r g b  dye       w  rinse (back to silver)
//  f  freezer       h  heater
//  x  grate (liquid falls through, frozen slides over)     m  comb (liquid runs through, frozen can't)
//  a c  pads that open doors A C while held                k  pad that opens doors K for good
//  R G B Y P T W  color gates: red green blue yellow magenta(P) cyan(T) white(W)
//  < > n v  conveyors                                     u U l L  ramps rising north / south / west / east
// hgt: one digit per tile, the floor level in steps. A ramp's digit is its low end.
// bot: how the self test plays the board, so a level that can't be finished never ships.
//  M x,z go   N x0,z0 x,z take the blob nearest x0,z0 to x,z   T tx,tz s hold a tilt   H x,z stay there until the end
#pragma once
#include "base.h"

struct LevelDef { const char* name; const char* hint; int count; float need; float par; std::vector<const char*> map, hgt; const char* bot; };
static const char* WORLD_NAME[4] = { "Cast", "Pigment", "Cryo", "Alloy" };
static const char* WORLD_SUB[4] = { "Tilt, roll, divide", "Dye it and mix it", "Freeze it and melt it", "Everything at once" };

static const std::vector<LevelDef>& levels() {
    static const std::vector<LevelDef> L = {
    // ---- Cast
    { "First Pour", "Tilt the board and roll the mercury into the glowing basin.", 180, 0.6f, 5, {
        "############",
        "#....#.....#",
        "#.S..#.....#",
        "#..........#",
        "#....#...00#",
        "#....#...00#",
        "############" }, {}, "M 4,3 M 7,3 H 9.5,4.5" },
    { "Off the Rails", "No walls out here. What falls off is gone.", 180, 0.6f, 9.5f, {
        "####           ",
        "#S....         ",
        "#.....  .....  ",
        "#...... .....  ",
        "   ........... ",
        "   ......  ... ",
        "           ... ",
        "        000... ",
        "        000... " }, {}, "M 3,2 M 5,3.6 M 7,4 M 9,3.2 M 11.9,3.2 M 12,5 M 12,7 H 9,7.5" },
    { "Two Halves", "Run it square into the splitter. Each basin needs a share.", 200, 0.3f, 7.5f, {
        "###########",
        "#....S....#",
        "#.........#",
        "#.........#",
        "#....^....#",
        "#....#....#",
        "#....#....#",
        "#00..#..00#",
        "#00..#..00#",
        "###########" }, {}, "T 0,1 2.4 T -1,.4 3.5 T 1,.4 3.5 T -1,.4 3 T 1,.4 3" },
    { "Overpass", "Up one side and down the other. Take the bend slowly.", 200, 0.6f, 10, {
        "######          ",
        "#....LL.....    ",
        "#.S..LL.....    ",
        "#....LL.....    ",
        "######  ....    ",
        "        uuuu    ",
        "        uuuu    ",
        " 00.........    ",
        " 00.........    ",
        " 00.........    " }, {
        "0000000000000000",
        "0000001222220000",
        "0000001222220000",
        "0000001222220000",
        "0000000022220000",
        "0000000011110000",
        "0000000000000000",
        "0000000000000000",
        "0000000000000000",
        "0000000000000000" }, "M 3,2 M 8,2 M 9.6,3 M 9.6,8 M 6,8 H 1.6,8" },
    // ---- Pigment
    { "Dip", "Gates only pass their own color. Dye the mercury first.", 180, 0.6f, 6.5f, {
        "###########",
        "#...#.....#",
        "#.S.R.....#",
        "#...R.....#",
        "#...#..11.#",
        "#rrr#..11.#",
        "###########" }, {}, "M 2,4.6 M 2.4,2.5 M 6,2.5 H 7.5,4.5" },
    { "Rinse", "Rinsing takes the color back off.", 190, 0.6f, 11, {
        "############",
        "#...R....bb ",
        "#.S.R....bb ",
        "#...#....bb ",
        "#rrr###BBB##",
        "#rrr#......#",
        "#####......#",
        "    #00.ww.#",
        "    #00.ww.#",
        "    ########" }, {}, "M 2,4.4 M 2.4,1.5 M 6,1.6 M 8.2,1.8 M 8,3 M 8,5 M 8.7,7.4 H 5.5,7.5" },
    { "Yellow", "Two dyes that meet make a third color.", 220, 0.65f, 9, {
        "###########",
        "#....S....#",
        "#.........#",
        "#....^....#",
        "#rrrr#gggg#",
        "#....#....#",
        "#....#....#",
        "#.........#",
        "#.........#",
        "#...333...#",
        "###########" }, {}, "T 0,1 3 T -1,.5 2.5 H 5,9" },
    { "Crossing", "Red goes right, blue goes left, and they must not touch.", 220, 0.3f, 15, {
        "#############",
        "#.....S.....#",
        "#...........#",
        "#.....^.....#",
        "#rrrrr#bbbbb#",
        "#.....#.....#",
        "#.....#.....#",
        "####..#..####",
        "#...........#",
        "#44.......11#",
        "#44.......11#",
        "#############" }, {}, "T 0,1 1.15 T -1,0 1 N 8,6 7.5,6 N 7.5,6 7.5,8.5 N 7.5,8.5 1.8,9.5 T -1,.3 1.8 N 1,6 4.6,6 N 4.6,6 4.6,8.6 N 4.6,8.6 10,9.5 T 1,.3 2" },
    // ---- Cryo
    { "Cold Bridge", "Liquid drops through a grate. Ice doesn't.", 180, 0.6f, 5.5f, {
        "########       ",
        "#...ff.xxxx... ",
        "#.S.ff.xxxx.00 ",
        "#......xxxx.00 ",
        "########       " }, {}, "M 4.6,1.7 M 7,2 H 12.5,2.5" },
    { "Meltwater", "The comb stops solids. Find the heat.", 180, 0.6f, 9, {
        "##############",
        "#...#hhh.m..0#",
        "#.S.#hhh.m..0#",
        "#...#....#..0#",
        "#.ffxxx..#####",
        "#.ffxxx..#    ",
        "##########    " }, {}, "M 2.6,4.4 M 5,4.5 M 7.4,4.4 M 6.4,1.6 M 8.4,1.5 H 11.8,2" },
    { "Fast Color", "Dye doesn't stick to ice.", 190, 0.6f, 8, {
        "###############",
        "#...ff.bbb.   #",
        "#.S.ff.bbb....#",
        "#......bbb....#",
        "#......bbb..11#",
        "#rrr...bbb..11#",
        "###############" }, {}, "M 2,5 M 3,3.4 M 4.6,1.8 M 7,2.8 H 12.5,4.5" },
    { "Cold Storage", "One half has to cross as liquid, the other as ice.", 230, 0.3f, 15, {
        "#############",
        "#.....S.....#",
        "#...........#",
        "#.....^.....#",
        "#.....#...ff#",
        "#.....#...ff#",
        "#.....#...ff#",
        "#.....#.....#",
        "#mm####xx####",
        "#mm####xx    ",
        "#.....#...00#",
        "#.....#...00#",
        "#...00#######",
        "#...00#      ",
        "#######      " }, {}, "T 0,1 1.2 T 1,0 2.5 N 11,5 7.6,6.6 N 7.6,7 7.6,10 N 7.6,10 10.5,10.5 T -1,.6 3 T 0,1 3 T 1,.6 3 T 1,.6 4" },
    // ---- Alloy
    { "Counterweight", "The door stays open only while the pad is held down.", 220, 0.3f, 6, {
        "#############",
        "#.....S.....#",
        "#...........#",
        "#.....^.....#",
        "#.....#.....#",
        "#.....#.....#",
        "####aa#AA####",
        "#######.....#",
        "      #.....#",
        "      #...00#",
        "      #...00#",
        "      #######" }, {}, "T 0,1 2.4 T 1,1 1.4 T -.5,1 3 T .1,1 2 T 1,.8 4" },
    { "Assembly Line", "The belts push harder than you can tilt.", 190, 0.6f, 9.5f, {
        "  #####           ",
        "  #.S.#           ",
        "  #...>>>>>....   ",
        "  #...>>>>>....   ",
        "  ####  .....vv   ",
        "        .....vv   ",
        " 00.<<<<......    ",
        " 00.<<<<......    ",
        " ...    ...       " }, {}, "M 4.4,2.5 M 10.6,2.6 M 10.4,4.6 M 9.6,6.4 M 7,6.5 M 3,6.5 H 1.5,6.5" },
    { "Relay", "A heavy enough blob locks the green pad down for good.", 240, 0.55f, 18.5f, {
        "###############",
        "#......S......#",
        "#.............#",
        "#......^......#",
        "#rrrrrr#bbbbbb#",
        "#......#......#",
        "#......#......#",
        "###RR#####KK###",
        "#.............#",
        "#kk...........#",
        "#kk.........55#",
        "#...........55#",
        "###############" }, {}, "T 0,1 2.4 N 3,6 3.5,6 N 3.5,6 3.5,8.6 N 3.5,8.6 1.5,9.5 T -1,0 1.5 N 11,6 10.5,6 N 10.5,6 10.5,9 T -1,0 2.5 H 12.4,10.4" },
    { "Quicksilver", "Three dyes, one white pour, and a cold way out.", 320, 0.6f, 18, {
        "#################",
        "#.......S.......#",
        "#...............#",
        "#.......^.......#",
        "#.......#.......#",
        "#.......#.......#",
        "#.......#...^...#",
        "#rrrrrrr#ggg#bbb#",
        "#.......#...#...#",
        "#.......#...#...#",
        "#...............#",
        "#fff............#",
        "#fff............#",
        "#xx##############",
        "#xx##            ",
        "#...#            ",
        "#.77#            ",
        "#.77#            ",
        "#####            " }, {}, "T 0,1 1.2 N 10,5 12,3.9 n 12,4 12,3.4 T 0,1 2.6 T 1,.5 3 T -1,.5 3 M 1.6,11.6 M 1.5,14.8 H 2.5,16.5" },
    };
    return L;
}
