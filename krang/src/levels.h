// levels.h - the sixteen puzzles and the hub they hang off. verify.cpp solves every one at build time.
// Map key (see logic.h): ~ sea  . grass  , flowers  # rock  t tree  @ you  c crate  / \ mirrors  k K half-mirrors
// p prism  m M turnstiles  digits: legend.  Legend: e<dir><colour> lamp, t<colour> crystal (t0 wants dark), f<colour> glass.
// Mirror '/' turns east-going light north; '\' turns east-going light south.
// A prism sends red to the left of the light's travel, green straight on, blue to the right.
#pragma once
#include "logic.h"

static const LevelDef LEVELS[] = {
// ---------------------------------------------------------------- the shore: mirrors, crates, turnstiles
{ 'A', "first light", "1:eEW 2:tW", {          // one mirror into the beam
    "~~~~~~~~~",
    "~..2....~",
    "~.......~",
    "~1......~",
    "~...@./.~",
    "~.......~",
    "~~~~~~~~~", 0 } },
{ 'B', "dogleg", "1:eSW 2:tW", {               // two mirrors, and don't stand in your own light
    "~~~~~~~~~~",
    "~1....#..~",
    "~.....#..~",
    "~..\\.....~",
    "~.....\\..~",
    "~.@......~",
    "~#.....2.~",
    "~~~~~~~~~~", 0 } },
{ 'C', "low tide", "1:eEW 2:tW", {             // crates sink and become bridges
    "~~~~~~~~~~~",
    "~...~~~2..~",
    "~.c.~~~...~",
    "~1..~~../.~",
    "~..c~~~...~",
    "~.@.~~~...~",
    "~~~~~~~~~~~", 0 } },
{ 'D', "swivel", "1:eEW 2:tW", {               // turnstiles: walk into one to turn it
    "~~~~~~~~~~",
    "~~..#...~~",
    "~~.M..m.~~",
    "~1.M..m.2~",
    "~~...#..~~",
    "~~..@...~~",
    "~~~~~~~~~~", 0 } },
// ---------------------------------------------------------------- the glasshouse: coloured glass, half-mirrors, dark crystals
{ 'E', "two panes", "1:eEW 2:tR 3:fY 4:fM", {   // neither pane is red, but yellow and magenta only share red
    "~~~~~~~~~~",
    "~1.....2.~",
    "~.#.#.#..~",
    "~..3..4..~",
    "~...@....~",
    "~~~~~~~~~~", 0 } },
{ 'F', "half light", "1:eEW 2:tW 3:tW", {       // a half-mirror lets light through and turns it too
    "~~~~~~~~~~",
    "~~2......~",
    "~~.#..\\.#~",
    "~1.......~",
    "~~.#K/..#~",
    "~~3..@...~",
    "~~~~~~~~~~", 0 } },
{ 'G', "stand here", "1:eEW 2:eEW 3:t0 4:tW", { // the crate has to be a bridge, so you are the shade
    "~~~~~~~~~~~",
    "~1.......3~",
    "~~~~~.~~~~~",
    "~2.@.c.~\\.~",
    "~~~~~~~~~.~",
    "~~~~~~~~~4~",
    "~~~~~~~~~~~", 0 } },
{ 'H', "glasshouse", "1:eSW 2:tR 3:tB 4:fR 5:fB", {
    "~~~~~~~~~~",
    "~#1#...2~~",
    "~#...#..~~",
    "~#..5..M.~",
    "~~.K#4.#.~",
    "~3M...@..~",
    "~~~~~~~~~~", 0 } },
// ---------------------------------------------------------------- the prism isles: splitting and mixing colour
{ 'I', "prism", "1:eSW 2:tB 3:tR 4:tG", {
    "~~~~~~~~~~~",
    "~~~~1~~~~~~",
    "~.........~",
    "~2.......3~",
    "~.p....@..~",
    "~.........~",
    "~~~~4~~~~~~", 0 } },
{ 'J', "magenta", "1:eEW 2:tM 3:tG", {          // red and blue have to meet again
    "~~~~~~~~~~",
    "~#.....m#~",
    "~#./.##.#~",
    "~1......3~",
    "~##p.##.#~",
    "~#@.m..2#~",
    "~~~~~~~~~~", 0 } },
{ 'K', "backwards", "1:eEW 2:tB 3:tR", {        // hit the prism from the other side and red and blue swap
    "~~~~~~~~~~~",
    "~~~2~~~~~~~",
    "~1........~",
    "~#..\\..p.~~",
    "~~.@../.~~~",
    "~~~3~~~~~~~",
    "~~~~~~~~~~~", 0 } },
{ 'L', "rainbow road", "1:eEW 2:tR 3:tB", {     // three crates, three gaps, one way in
    "~~~~~~~~~~~~~",
    "~....~~~~2~~~",
    "~1.p.~~~....~",
    "~..c.~~~....~",
    "~.c.c~~~.\\.3~",
    "~.@..~~~....~",
    "~~~~~~~~~~~~~", 0 } },
// ---------------------------------------------------------------- the reach: everything at once
{ 'M', "double duty", "1:eER 2:tR 3:eWB 4:tB", { // one mirror can serve two lights
    "~~~~~~~~~~~",
    "~~~~~2~~~~~",
    "~~~.....~~~",
    "~1...\\...3~",
    "~~~./..@~~~",
    "~~~~...~~~~",
    "~~~~~4~~~~~",
    "~~~~~~~~~~~", 0 } },
{ 'N', "no blue", "1:eEW 2:tR 3:tG 4:t0 5:fY 6:fM", { // the dark crystal sits right under the prism
    "~~~~~~~~~~~",
    "~~~~~2~~~~~",
    "~~~.....~~~",
    "~1.6..p.3~~",
    "~~#.54.#~~~",
    "~~~.@..~~~~",
    "~~~~~~~~~~~", 0 } },
{ 'O', "two prisms", "1:eEW 2:tR 3:tG 4:tB", {   // a prism is a mirror that only some colours obey
    "~~~~~~~~~~~",
    "~~~~~2~~~~~",
    "~#..#.#..#~",
    "~1..p....3~",
    "~#.....#.#~",
    "~4...@p...~",
    "~~~~~~~~~~~", 0 } },
{ 'P', "lighthouse keeper", "1:eEW 2:tY 3:tB", {  // bridges, a prism, a turnstile, and red has to go the long way round
    "~~~~~~~~~~~~~",
    "~~~~~/..~~m.~",
    "~~@...~~~~..~",
    "~1..c...~~2.~",
    "~~.p.c..~~..~",
    "~~~..3~~~~~~~",
    "~~~~~~~~~~~~~", 0 } },
};
static const int NLEVELS = (int)(sizeof LEVELS / sizeof LEVELS[0]);
static int levelIndex(char key) { for (int i = 0; i < NLEVELS; i++) if (LEVELS[i].key == key) return i; return -1; }

// The hub. Upper case: the door to that puzzle (walk into it). Lower case: land that rises when that puzzle is solved.
// * rises when every puzzle is solved and leads to the lighthouse (^); ! at its foot ends the game.
static const char* HUB[] = {
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~~.t..,..t.~~~~~~~~..t.~~~~~~~~~~~~",
    "~~~..I....,.~~..J.~~..K.~~~~~~~~~~~~",
    "~~~,....t...ii.,..jj...t~~~~~~~~~~~~",
    "~~~.t......,~~t...~~.,..~~~~~~~~~~~~",
    "~~~..,..t...~~~~~~~~~k~~~~~.t......~",
    "~~~~..,..~~~~~~~~~~~~k~~~~~...M....~",
    "~~~~~h~~~~~~~~~~~~~~~..L.ll.t...,..~",
    "~~~~~h~~~~~~~~~~~~~~~.,..~~..,...t.~",
    "~~~~..H..~~~~~~~~~~~~~~~~~~......,.~",
    "~~~~.t..,~~~~~~..,...~~~~~~~..t...~~",
    "~~~~.....~~~~~~.t^...~~~~~~~~~~m~~~~",
    "~~~~~g~~~~~~~~~..,..t~~~~~~~~~~m~~~~",
    "~~~~~g~~~~~~~~~t.!..,~~~~~~~~..,..~~",
    "~~~~..F..~~.G.~~....~~~~~~~~~t.N..~~",
    "~~~~.t...ff..t~~~*~~~~~~~~~~~.,...~~",
    "~~~~,....~~...~~~*~~~~~~~~~~~~~n~~~~",
    "~~~~~~e~~~~~~~~~~*~~~~~~~~~~~~~n~~~~",
    "~~~~~~e~~~~~~~~~~*~~~~~~~~~~~~..,..~",
    "~~~~...t...~~~..A..,..~~.t..~~.t.O.~",
    "~~~~.,.....~~~.t....t.~~..B.~~....,~",
    "~~~~....E.t~~~...@....aa....~~.t...~",
    "~~~~t......~~~,..,..t.~~.,..~~~~o~~~",
    "~~~~...,...~~~.t....,.~~b~~~~~...P.~",
    "~~~~.t.....~~~~~~d~~~~~..C..~~.,..t~",
    "~~~~.......dddd.....ccc.t..,~~~~~~~~",
    "~~~~.,.t..~~~~~.,D.,~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    0 };

struct HubMap { int w, h, sx, sy; char ch[MAXC]; };
static void loadHub(HubMap& m) {
    memset(&m, 0, sizeof m); while (HUB[m.h]) { m.w = tmax(m.w, (int)strlen(HUB[m.h])); m.h++; }
    for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) { char c = x < (int)strlen(HUB[y]) ? HUB[y][x] : '~'; if (c == '@') { m.sx = x; m.sy = y; c = '.'; } m.ch[y * m.w + x] = c; }
}
static inline bool isDoor(char c) { return c >= 'A' && c < 'A' + NLEVELS; }
static inline bool isRise(char c) { return (c >= 'a' && c < 'a' + NLEVELS && c != 't') || c == '*'; }
static inline bool riseUp(char c, const bool* solved, bool all) { return c == '*' ? all : solved[levelIndex((char)(c - 32))]; }
static inline bool hubWalk(char c, const bool* solved, bool all) {
    if (c == '.' || c == ',' || c == '!') return true;
    if (isRise(c)) return riseUp(c, solved, all);
    return false;
}
