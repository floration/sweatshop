// levels.h - the twenty-five puzzles and the hub they hang off. verify.cpp solves every one at build time.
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
// The far half. These layouts were searched for with forge.cpp (the game's own rules and solver) and picked by hand.
// ---------------------------------------------------------------- the frost: pieces slide on ice until something stops them
{ '1', "black ice", "1:eSW 2:tW", {
    "~~~~~~~~",
    "~....~~~",
    "~....~~~",
    "~..@1~~~",
    "~./ii~~~",
    "~2.ii~~~",
    "~~~~~~~~", 0 } },
{ '2', "slipway", "1:tW 2:eEW", {
    "~~~~~~~~~",
    "~...@1..~",
    "~.2.c...~",
    "~../ii./~",
    "~...ii.~~",
    "~~~~~~~~~", 0 } },
{ '3', "whiteout", "1:tB 2:eWW 3:tR", {
    "~~~~~~~~~",
    "~~@.~~~~~",
    "~~/.i...~",
    "~.ip...1~",
    "~..#....~",
    "~....2..~",
    "~3......~",
    "~~~~~~~~~", 0 } },
// ---------------------------------------------------------------- the pond: lilies only open while light crosses them
{ '4', "wake up", "1:eEW 2:tW", {
    "~~~~~~~~~",
    "~1...o~~~",
    "~..\\\\.~~~",
    "~~~...~~~",
    "~~~.@2~~~",
    "~~~~~~~~~", 0 } },
{ '5', "night garden", "1:eSW 2:tW", {
    "~~~~~~~~~",
    "~~~1....~",
    "~~~.....~",
    "~~~o.c@.~",
    "~~~/..\\2~",
    "~~~~....~",
    "~~~~~~~~~", 0 } },
{ '6', "toward the light", "1:eEW 2:tW", {
    "~~~~~~~~~",
    "~1..ooo.~",
    "~./c...\\~",
    "~..o..@.~",
    "~...2...~",
    "~~~~~~~~~", 0 } },
// ---------------------------------------------------------------- the echo coast: light into a shell comes out of its twin
{ '7', "seashell", "1:eNW 2:tW", {
    "~~~~~~~~",
    "~......~",
    "~.....1~",
    "~...s2.~",
    "~.@s...~",
    "~~~~~~~~", 0 } },
{ '8', "say it twice", "1:tW 2:tW 3:eWW", {
    "~~~~~~~~~",
    "~.......~",
    "~...1.s.~",
    "~..2K...~",
    "~~.....s~",
    "~....3..~",
    "~..@....~",
    "~~~~~~~~~", 0 } },
{ '9', "the far shore", "1:eNW 2:tW", {
    "~~~~~~~~~",
    "~..ooo\\.~",
    "~...oos.~",
    "~.\\.....~",
    "~1...s2.~",
    "~.....@.~",
    "~~~~~~~~~", 0 } },
};
static const int NLEVELS = (int)(sizeof LEVELS / sizeof LEVELS[0]);
static int levelIndex(char key) { for (int i = 0; i < NLEVELS; i++) if (LEVELS[i].key == key) return i; return -1; }

// The hub. Upper case A-P: the door to that puzzle (walk into it). Lower case a-p: land that rises when that puzzle is solved.
// Between the four regions stand gate courtyards: real light puzzles played right on the hub with what the islands taught.
// Q R S T lamps (shine east, white)   W X Y Z gate crystals (white, green, blue, magenta)   w x y z land that rises when that gate is lit
// % crate  & prism  / \ mirrors  { } turnstiles  [ ] half mirrors  q u v glass (yellow, cyan, magenta)  ^ lighthouse  ! the end
// The map is laid out by coordinates (x east, y south) rather than typed as rows, so nothing can slip a column.
// The far half (region 4 frost, 5 the pond, 6 the echo coast) comes up once the first lighthouse is lit. Its doors are 1-9; the land
// they raise has codes 1-9. Its three gates are stamped in from GATE_MAPS, which the same parser reads as the puzzles.
static const LevelDef GATE_MAPS[3] = {
{ '<', "the ice gate", "1:eWW 2:tW", {
    "~~~~~~~~~",
    "~......~~",
    "~...1./.~",
    "~.ii..c.~",
    "~....m..~",
    "~~.2....~",
    "~~..@..~~",
    "~~~~~~~~~", 0 } },
{ '>', "the lily gate", "1:eWW 2:fC 3:tC", {
    "~~~~~~~~~",
    "~~~~~~~~~",
    "~~.M.o.1~",
    "~./.....~",
    "~.2.....~",
    "~.......~",
    "~3..@...~",
    "~~~~~~~~~", 0 } },
{ '=', "the echo gate", "1:eSW 2:tW", {
    "~~~~~~~~~~",
    "~.......~~",
    "~...s.\\s~~",
    "~...1.oo~~",
    "~.....oo~~",
    "~.2....o~~",
    "~....@.M~~",
    "~~~~~~~~~~", 0 } },
};
// the gate courtyards: crystal key, the box verify.cpp solves it in (inclusive), and where you walk in from
struct GateDef { char key; int x0, y0, x1, y1, ex, ey; const char* name; };
static const GateDef GATES[7] = {
    { 'W', 9, 26, 14, 30, 14, 27, "the west gate" },
    { 'X', 2, 7, 8, 12, 4, 12, "the north gate" },
    { 'Y', 25, 6, 31, 10, 25, 8, "the east gate" },
    { 'Z', 23, 14, 30, 19, 28, 19, "the last gate" },
    { '<', 50, 10, 58, 17, 54, 16, "the ice gate" },
    { '>', 32, 26, 40, 33, 36, 32, "the lily gate" },
    { '=', 0, 30, 9, 37, 5, 36, "the echo gate" },
};
enum { H_STAMP = 22, H_KEPT = '*', H_PAD2 = 20, H_LIGHT2 = 21 };
static const int NGATES = 7;
static const char GATE_CRYSTAL[NGATES + 1] = "WXYZ\x0e\x0f\x10", GATE_RISE[NGATES + 1] = "wxyz\x11\x12\x13", GATE_SAVE[NGATES + 1] = "WXYZ<>=";
struct Prog { bool solved[32], gates[8], kept; };   // everything that is saved about how far you are (kept: the first light is lit)

struct HubMap { int w, h, sx, sy; char ch[MAXC]; u8 sterr[MAXC]; Obj sobj[MAXC]; };   // sterr, sobj: what a stamped cell holds
static void loadHub(HubMap& m) {
    memset(&m, 0, sizeof m); m.w = 64; m.h = 46; memset(m.ch, '~', (size_t)(m.w * m.h));
    auto S = [&](int x, int y, char c) { m.ch[y * m.w + x] = c; };
    auto L = [&](int x0, int y0, int x1, int y1) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) S(x, y, '.'); };
    auto Row = [&](int x, int y, const char* s) { for (int k = 0; s[k]; k++) S(x + k, y, s[k]); };
    // the shore: A B C D
    L(14, 21, 21, 25); S(16, 21, 'A'); m.sx = 17; m.sy = 23;
    S(22, 23, 'a'); S(23, 23, 'a'); L(24, 21, 27, 24); S(26, 22, 'B');
    S(24, 25, 'b'); L(23, 26, 27, 27); S(25, 27, 'C');
    S(20, 27, 'c'); S(21, 27, 'c'); S(22, 27, 'c'); L(15, 27, 19, 28); S(17, 28, 'D');
    S(17, 26, 'd'); S(14, 27, 'd');
    // the west gate: sink the crate, bring the mirror over it
    Row(9, 26, "~W~~~"); Row(9, 27, "w...."); Row(9, 28, "Q.~%."); Row(9, 29, "~~./."); Row(9, 30, "~~...");
    // the glass coast: E F G H
    L(2, 22, 8, 29); S(6, 24, 'E'); S(5, 20, 'e'); S(5, 21, 'e'); L(2, 17, 7, 19); S(6, 18, 'F'); S(8, 18, 'f'); S(9, 18, 'f'); L(10, 17, 12, 19); S(11, 18, 'G');
    S(4, 16, 'g'); L(2, 13, 7, 15); S(6, 14, 'H'); S(4, 12, 'h');
    // the north gate: the right glass in the beam, the wrong glass out
    Row(2, 8, "#.....#"); Row(2, 9, "R.q.v.X"); Row(2, 10, "#.....#"); Row(2, 11, "#.u...#"); S(4, 7, 'x');
    // the prism isles: I J K L
    L(2, 1, 11, 6); S(4, 2, 'I'); S(12, 3, 'i'); S(13, 3, 'i'); L(14, 2, 17, 4); S(16, 2, 'J'); S(18, 3, 'j'); S(19, 3, 'j'); L(20, 1, 23, 4); S(22, 2, 'K');
    S(22, 5, 'k'); L(21, 6, 24, 8); S(23, 7, 'L'); S(25, 8, 'l');
    // the east gate: split the light and send only the blue up
    Row(26, 6, "~~Y~~"); Row(26, 7, "....."); Row(26, 8, "..&\\."); Row(26, 9, "S./.."); Row(26, 10, "#####"); S(31, 9, '#'); S(31, 7, 'y');
    // the far reach: M N O P
    L(32, 4, 38, 9); S(35, 5, 'M'); S(34, 10, 'm'); S(34, 11, 'm'); L(32, 12, 36, 14); S(34, 13, 'N'); S(34, 15, 'n');
    L(32, 16, 36, 18); S(33, 17, 'O'); S(34, 19, 'o'); L(32, 20, 36, 22); S(35, 21, 'P');
    S(28, 19, 'p'); for (int x = 28; x <= 31; x++) S(x, 20, 'p');
    // the last gate: red from one side and blue from another make magenta
    Row(23, 15, "#.....Z"); Row(23, 16, "T......"); Row(23, 17, "#&/.\\.}"); Row(23, 18, "~.....~");
    // the lighthouse
    S(24, 14, 'z'); L(19, 10, 24, 13); S(21, 11, '^'); S(21, 12, '!');
    // the frost: 1 2 3, then the ice gate
    for (int x = 39; x <= 41; x++) S(x, 7, H_KEPT);
    L(42, 4, 48, 9); S(45, 5, '1'); S(49, 6, 1); S(50, 6, 1); L(51, 4, 55, 8); S(53, 5, '2'); S(56, 6, 2); S(57, 6, 2); L(58, 3, 62, 8); S(60, 4, '3');
    S(60, 9, 3); S(60, 10, 3); L(59, 11, 62, 19); L(52, 18, 58, 19); S(54, 17, '.');
    S(55, 20, GATE_RISE[4]); S(55, 21, GATE_RISE[4]);
    // the pond: 4 5 6, then the lily gate
    L(52, 22, 58, 26); S(56, 23, '4'); S(51, 24, 4); S(50, 24, 4); L(45, 22, 49, 26); S(47, 23, '5'); S(47, 27, 5); S(47, 28, 5); L(44, 29, 49, 32); S(46, 30, '6');
    S(43, 31, 6); L(41, 31, 42, 35); L(35, 34, 40, 35); S(36, 33, '.');
    S(34, 35, GATE_RISE[5]); S(33, 35, GATE_RISE[5]);
    // the echo coast: 7 8 9, then the echo gate and the other lighthouse
    L(27, 33, 32, 37); S(29, 34, '7'); S(26, 35, 7); S(25, 35, 7); L(19, 33, 24, 37); S(22, 34, '8'); S(18, 35, 8); S(17, 35, 8); L(11, 33, 16, 38); S(13, 34, '9');
    S(10, 38, 9); L(4, 38, 9, 38); S(5, 37, '.');
    S(6, 39, GATE_RISE[6]); S(6, 40, GATE_RISE[6]); L(3, 41, 10, 44); S(6, 42, H_LIGHT2); S(6, 43, H_PAD2);
    for (int g = 0; g < 3; g++) {
        static Board b; char err[128]; if (!parseLevel(GATE_MAPS[g], b, err)) { printf("gate map %d: %s\n", g, err); continue; }
        const GateDef& gd = GATES[4 + g];
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            int i = (gd.y0 + y) * m.w + gd.x0 + x, k = b.idx(x, y); if (b.terr[k] == T_WATER) continue;
            m.ch[i] = b.obj[k].type == O_TARGET ? GATE_CRYSTAL[4 + g] : (char)H_STAMP; m.sterr[i] = b.terr[k]; m.sobj[i] = b.obj[k];
        }
    }
    S(36, 16, 't');   // stops the last gate's lamp from shining on across the far half
    // trees and flowers, kept off every path
    static const int TREES[][2] = { {6,1},{10,1},{11,2},{2,3},{23,3},{14,4},{6,5},{10,6},{33,4},{37,6},{34,8},{21,8},{20,10},{19,13},{2,14},{7,15},
        {2,17},{6,19},{10,19},{32,22},{4,22},{4,28},{8,29},{2,25},{19,21},{15,24},{21,24},{27,23},{26,26},{15,28},{32,18},{32,14},{38,9},
        {43,4},{48,8},{42,9},{47,4},{51,4},{55,8},{52,8},{58,3},{62,8},{62,3},{62,15},{59,18},{62,19},
        {52,22},{58,26},{53,26},{45,22},{49,26},{45,26},{49,32},{44,32},{42,34},{52,25},
        {27,33},{32,37},{28,37},{19,37},{24,33},{23,37},{11,33},{16,37},{12,37},{4,42},{9,41},{9,44},{3,44} };
    static const int FLOWERS[][2] = { {3,1},{7,3},{15,3},{21,4},{3,6},{33,6},{37,8},{20,12},{36,14},{3,15},{35,17},{3,19},{36,22},{3,23},{21,23},{14,23},
        {25,24},{5,26},{17,27},{3,29},{8,23},{6,27},{38,5},{12,17},
        {57,25},{54,23},{48,24},{46,25},{48,30},{41,33},{30,36},{20,34},{15,36},{12,35},{8,43},{5,44} };
    for (auto& t : TREES) if (m.ch[t[1] * m.w + t[0]] == '.') S(t[0], t[1], 't');
    for (auto& f : FLOWERS) if (m.ch[f[1] * m.w + f[0]] == '.') S(f[0], f[1], ',');
}

static inline bool isDoor(char c) { return ((c >= 'A' && c <= 'P') || (c >= '1' && c <= '9')) && levelIndex(c) >= 0; }
static inline int findIn(const char* s, char c) { if (!c) return -1; const char* p = strchr(s, c); return p ? (int)(p - s) : -1; }
static inline int gateOf(char c) { return findIn(GATE_CRYSTAL, c); }
static inline char levelRise(int li) { char k = LEVELS[li].key; return k >= 'A' ? (char)(k + 32) : (char)(k - '0'); }   // the land code a puzzle raises
static inline bool isRise(char c) { return (c >= 'a' && c <= 'p') || (c >= 1 && c <= 9) || c == H_KEPT || findIn(GATE_RISE, c) >= 0; }
static inline bool riseUp(char c, const Prog& p) {
    if (c == H_KEPT) return p.kept; int g = findIn(GATE_RISE, c); if (g >= 0) return p.gates[g];
    int li = levelIndex(c >= 'a' ? (char)(c - 32) : (char)(c + '0')); return li >= 0 && p.solved[li];
}
// which part of the world a hub cell belongs to; also what puzzle li looks like
static inline int regionOfLevel(int li) { return li < 16 ? li / 4 : 4 + (li - 16) / 3; }
static inline int regionAt(int x, int y) {
    if (x >= 39 && y <= 20) return 4; if (x >= 32 && y >= 22 && !(x <= 37 && y <= 23)) return 5; if (y >= 31) return 6;
    if (x >= 32 || (y >= 13 && y <= 20 && x >= 22) || (x >= 18 && y >= 10 && y <= 20)) return 3; if (x <= 13 && y >= 13) return 1; if (y <= 12) return 2; return 0;
}

// cut one gate's courtyard out of the hub board; returns the crystal's cell in it, or -1
static int cutGate(const HubMap& m, const Board& full, int g, Board& sub) {
    const GateDef& gd = GATES[g]; clearBoard(sub); sub.w = gd.x1 - gd.x0 + 1; sub.h = gd.y1 - gd.y0 + 1; sub.px = full.px - gd.x0; sub.py = full.py - gd.y0; sub.pdir = 2; int cell = -1;
    for (int y = 0; y < sub.h; y++) for (int x = 0; x < sub.w; x++) { int fi = (gd.y0 + y) * m.w + gd.x0 + x, si = y * sub.w + x; sub.terr[si] = full.terr[fi]; sub.obj[si] = full.obj[fi]; if (gateOf(m.ch[fi]) == g) cell = si; }
    return cell;
}

// the hub as a board: the same rules as the puzzles. risen(i) says whether rising land at cell i is up.
template<class Risen>
static void buildHubBoard(const HubMap& m, Risen risen, Board& b) {
    clearBoard(b); b.w = m.w; b.h = m.h; b.px = m.sx; b.py = m.sy; b.pdir = 2;
    for (int i = 0; i < m.w * m.h; i++) {
        char c = m.ch[i]; Obj& o = b.obj[i]; b.terr[i] = T_GROUND;
        switch (c) {
        case H_STAMP: case 14: case 15: case 16: b.terr[i] = m.sterr[i]; o = m.sobj[i]; break; case H_PAD2: break; case H_LIGHT2: b.terr[i] = T_WALL; break;
        case '~': b.terr[i] = T_WATER; break; case '#': case '^': b.terr[i] = T_WALL; break; case 't': b.terr[i] = T_TREE; break;
        case '.': case ',': case '!': break;
        case '%': o.type = O_CRATE; break; case '&': o.type = O_PRISM; break;
        case '/': o.type = O_MIRROR; o.ori = 0; break; case '\\': o.type = O_MIRROR; o.ori = 1; break;
        case '{': o.type = O_TURN; o.ori = 0; break; case '}': o.type = O_TURN; o.ori = 1; break;
        case '[': o.type = O_SPLIT; o.ori = 0; break; case ']': o.type = O_SPLIT; o.ori = 1; break;
        case 'Q': case 'R': case 'S': case 'T': o.type = O_EMIT; o.ori = 1; o.col = C_W; break;
        case 'W': o.type = O_TARGET; o.col = 7; break; case 'X': o.type = O_TARGET; o.col = 2; break;
        case 'Y': o.type = O_TARGET; o.col = 4; break; case 'Z': o.type = O_TARGET; o.col = 5; break;
        case 'q': o.type = O_FILTER; o.col = 3; break; case 'u': o.type = O_FILTER; o.col = 6; break; case 'v': o.type = O_FILTER; o.col = 5; break;
        default:
            if (isDoor(c)) { o.type = O_GATE; o.ori = (u8)levelIndex(c); }
            else if (isRise(c)) b.terr[i] = risen(i) ? T_GROUND : T_WATER;
            else b.terr[i] = T_WATER;
        }
    }
}
