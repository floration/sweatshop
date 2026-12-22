// The font list: 16 genres x 10 fonts. Each font picks an alphabet, a pen, proportions and finishing effects.
#pragma once
#include <string>
#include <vector>

static const float PI = 3.14159265358979f;

enum : unsigned long long {
    ST = 1u << 0,   // stencil bridges
    IN = 1u << 1,   // thin line down the middle of each stroke
    OU = 1u << 2,   // hollow outline
    SH = 1u << 3,   // detached drop shadow
    SC = 1u << 4,   // horizontal cuts
    RO = 1u << 5,   // rough edges
    DI = 1u << 6,   // worn holes
    DR = 1u << 7,   // drips
    WA = 1u << 8,   // wave
    BO = 1u << 9,   // bouncing letters
    WO = 1u << 10,  // hand wobble
    TA = 1u << 11,  // tapered stroke ends
    SP = 1u << 12,  // spiked stroke ends
    CL = 1u << 13,  // diagonal slashes
    Z0 = 1u << 14,  // slashed zero
    SA = 1u << 15,  // single-storey a
    EX = 1u << 16,  // solid 3D extrusion
    FL = 1u << 17,  // flared (chiselled) stroke ends
    TU = 1u << 18,  // Tuscan spurs halfway up the stems
    VA = 1u << 19,  // rim line around a solid core (varsity)
    GL = 1u << 20,  // glitch: rows knocked sideways
    CK = 1u << 21,  // checkered lower half
    BB = 1u << 22,  // strokes made of beads
    BT = 1u << 23,  // ball terminals
    TH = 1u << 24,  // thorns along the strokes
    LL = 1u << 25,  // parallel lines following the outline
    HT = 1u << 26,  // halftone dots, thinning out towards the baseline
    HA = 1u << 27,  // outline with diagonal shading
    BR = 1u << 28,  // brick joints
    SPL = 1u << 29, // cut in half and shifted
    ZZ = 1u << 30,  // crimped edge
    SO = 1u << 31,  // only the shadow is drawn
    GS = 1ull << 32, // lines that fade towards the top
    CR = 1ull << 33, // cracks
    HF = 1ull << 34, // solid below, hollow above
};
enum { AB_PLAIN, AB_BLACK, AB_RUNE, AB_TECH, AB_SHIP, AB_SCRIPT, AB_DECO, AB_UNI, AB_FLOW };

struct Style {
    std::string name; int genre = 0;
    float w = 42;                                   // stroke half-width, 1000 units per em
    float nax = 1, nay = 0.88f, nang = 0;           // pen ellipse. Default: horizontals a little thinner than verticals
    bool round = false, pen = false;                // round ends / broad-nib pen. Default ends are cut flat
    float sq = 0, oct = 0, wid = 1, xh = 500, slant = 0, waist = 0.5f, trap = 0, pinch = 0;
    int serif = 0, caps = 0, alt = AB_PLAIN; unsigned long long fx = 0; int tile = 0, holes = 0;   // tile: letter knocked out of 1 a box 2 a rounded box 3 a disc; holes: 1 diamonds 2 hearts 3 circles
  // serif 1 slab 2 wedge 3 bracketed; caps 1 small 2 all
    float serT = 0.8f;
    int pix = 0; float pcw = 100, pch = 100; int pmode = 0;     // pixel: 0 solid 1 dots 2 gapped 3 heavy 4 outline 5 diamonds 6 crosses 7 rings 8 blobs
    float scP = 80, scG = 16, scO = 0, scL = 1e5f, rough = 10, wob = 12, dist = 0.8f; int slashes = 3;

    Style& W(float v) { w = v; return *this; }
    Style& R() { round = true; return *this; }
    Style& Sq(float v) { sq = v; return *this; }
    Style& Oct(float v) { oct = v; return *this; }
    Style& Wid(float v) { wid = v; return *this; }
    Style& Xh(float v) { xh = v; return *this; }
    Style& Sl(float v) { slant = v; return *this; }
    Style& Waist(float v) { waist = v; return *this; }
    Style& Trap(float v) { trap = v; return *this; }
    Style& Pinch(float v) { pinch = v; return *this; }
    Style& Ser(int v, float t = 0.8f) { serif = v; serT = t; return *this; }
    Style& Caps(int v) { caps = v; return *this; }
    Style& Alt(int v) { alt = v; return *this; }
    Style& Tile(int v) { tile = v; return *this; }
    Style& Holes(int v) { holes = v; return *this; }
    Style& Fx(unsigned long long v) { fx |= v; if (v & TA) round = true; return *this; }
    Style& Contrast(float ay) { nax = 1; nay = ay; return *this; }
    Style& Rev(float ax) { nax = ax; nay = 1; return *this; }
    Style& Cal(float deg, float thin) { nax = 1; nay = thin; nang = deg * PI / 180.f; pen = round = true; return *this; }
    Style& Pix(float cw, float ch, int mode) { pix = 1; pcw = cw; pch = ch; pmode = mode; return *this; }
    Style& Scan(float P, float g, float o, float lim) { fx |= SC; scP = P; scG = g; scO = o; scL = lim; return *this; }
    Style& Rough(float a) { fx |= RO; rough = a; return *this; }
    Style& Wob(float a) { fx |= WO; wob = a; return *this; }
    Style& Dist(float t) { fx |= DI; dist = t; return *this; }
    Style& Slash(int n) { fx |= CL; slashes = n; return *this; }
};

static const int NGEN = 16, NG = 26;                // 16 genres, then the genre-free fonts in 10 looks (styles2.h)
static const char* GENRES[NG] = {
    "Action", "Adventure", "Fantasy RPG", "Horror", "Sci-Fi", "Cyberpunk", "Racing", "Sports",
    "Fighting", "Platformer", "Puzzle", "Strategy", "Simulation", "Rhythm", "Retro Arcade", "Western",
    "Clean Sans", "Serif", "Slab and Typewriter", "Script", "Rounded", "Art Deco", "Tall and Narrow", "Textured", "Ornamental", "Pixel and Dot",
};

static std::vector<Style> g_styles;
static Style& F(const char* n, int g) { g_styles.push_back(Style()); Style& s = g_styles.back(); s.name = n; s.genre = g; return s; }

static void defineStyles() {
    // 0 Action: heavy, slanted, cut
    F("Breakline", 0).W(76).Sq(.5f).Sl(.2f).Slash(1).Caps(2).Wid(1.1f);
    F("Kickflare", 0).W(58).Sl(.22f).Fx(SP).Caps(1);
    F("Hardpoint", 0).W(70).Oct(.4f).Fx(ST).Caps(2);
    F("Overdrive", 0).W(68).Sq(.8f).Sl(.28f).Scan(64, 16, 0, 340).Caps(2).Wid(1.25f);
    F("Rampage", 0).W(88).Sl(.1f).Rough(18).Caps(2).Trap(.12f);
    F("Detonator", 0).W(82).Oct(.35f).Fx(OU | EX).Caps(2).Wid(1.1f);
    F("Gunmetal", 0).W(58).Oct(.35f).Wid(.7f).Xh(540);
    F("Strikeforce", 0).W(84).Oct(.45f).Fx(VA).Caps(2).Wid(1.2f);
    F("Ricochet", 0).W(58).Sl(.3f).Fx(TA);
    F("Blastwave", 0).W(92).Sq(.7f).Dist(.76f).Caps(2).Wid(1.25f);
    // 1 Adventure: bookish, carved, hand-lettered
    F("Wayfarer", 1).W(46).Contrast(.4f).Ser(3).Wid(1.05f);
    F("Compass Rose", 1).W(50).Contrast(.2f).Ser(2).Caps(1).Waist(.42f);
    F("Junglevine", 1).W(64).Fx(TA).Wob(14).Trap(.15f);
    F("Treasure Map", 1).W(54).Cal(35, .2f).Wob(10).Rough(6);
    F("Old Expedition", 1).W(32).Ser(1, 1).Rough(7).Dist(.84f);
    F("Ruinstone", 1).W(64).Alt(AB_RUNE).Caps(2).Rough(9);
    F("Lantern", 1).W(66).R().Fx(IN).Caps(1).Wid(1.1f);
    F("Skyship", 1).W(58).Contrast(.13f).Ser(2).Sl(.15f).Wid(1.1f);
    F("Tidepool", 1).W(62).R().Fx(WA | SA);
    F("Trailmark", 1).W(62).Cal(50, .22f).Sl(.18f);
    // 2 Fantasy RPG: blackletter, runes, chiselled capitals
    F("Elderglyph", 2).W(66).Cal(40, .18f).Alt(AB_BLACK);
    F("Runecarver", 2).W(46).Alt(AB_RUNE).Caps(2).Fx(SP);
    F("Kingsmark", 2).W(50).Contrast(.32f).Fx(FL).Caps(1).Waist(.57f);
    F("Grimoire", 2).W(50).Cal(30, .3f).Alt(AB_BLACK).Rough(6);
    F("Dragonscale", 2).W(64).Contrast(.4f).Fx(SP | FL).Caps(1);
    F("Elvensong", 2).W(38).Cal(20, .28f).Fx(TA).Wid(.9f).Sl(.12f).Xh(400).Waist(.6f);
    F("Dwarfhold", 2).W(90).Oct(.5f).Ser(1, .7f).Caps(2).Wid(1.15f);
    F("Manaflow", 2).W(60).R().Fx(IN | WA | SA);
    F("Questbook", 2).W(50).Contrast(.45f).Ser(3).Xh(470);
    F("Arcane Sigil", 2).W(64).Alt(AB_RUNE).Fx(OU).Caps(2);
    // 3 Horror: dripping, scratched, unstable
    F("Bloodletter", 3).W(68).Contrast(.5f).Fx(DR).Rough(7).Caps(2);
    F("Hollow Asylum", 3).W(26).R().Wob(26).Waist(.68f).Wid(.75f).Rough(5);
    F("Clawmark", 3).W(88).Slash(3).Caps(2).Wid(1.05f);
    F("Rotwood", 3).W(60).Cal(30, .35f).Rough(15).Fx(SP);
    F("Cryptwick", 3).W(62).Cal(42, .22f).Alt(AB_BLACK).Dist(.77f).Rough(5);
    F("Static Ghost", 3).W(66).Scan(46, 15, 0, 1e5f).Fx(GL);
    F("Stitchface", 3).W(58).R().Fx(ST | BO).Wob(16).Caps(2);
    F("Morgue Tag", 3).W(34).Ser(1, 1).Dist(.76f).Rough(8).Wid(.88f);
    F("Nightcrawl", 3).W(64).Fx(TA).Wob(18).Sl(-.1f).Wid(.7f).Caps(2).Pinch(.2f);
    F("Last Breath", 3).W(24).Rough(9).Fx(DR).Wid(.6f).Waist(.65f);
    // 4 Sci-Fi: wide, squared, reduced
    F("Ionframe", 4).W(46).Sq(.85f).Alt(AB_TECH).Wid(1.3f).Caps(2);
    F("Starlane", 4).W(22).Sq(.4f).Alt(AB_SHIP).Wid(1.5f).Caps(2);
    F("Quasar Grid", 4).W(80).Sq(.85f).Alt(AB_TECH).Scan(5000, 24, 350, 1e5f).Caps(2).Wid(1.25f);
    F("Hyperion Deck", 4).W(68).Sq(.75f).Fx(IN).Caps(2).Wid(1.35f);
    F("Voidrunner", 4).W(58).Oct(.5f).Alt(AB_SHIP).Sl(.2f).Caps(2).Wid(1.2f);
    F("Nebula Soft", 4).W(54).R().Sq(.5f).Wid(1.15f).Xh(560).Fx(SA);
    F("Exo Panel", 4).W(72).Sq(.85f).Alt(AB_TECH).Fx(ST).Caps(2).Wid(1.1f);
    F("Telemetry", 4).W(52).Rev(.56f).Sq(.75f).Wid(1.05f);
    F("Ansible", 4).W(66).Oct(.5f).Alt(AB_SHIP).Fx(OU).Caps(2).Wid(1.15f);
    F("Dyson", 4).W(17).Xh(540).Wid(1.1f).Fx(Z0 | SA);
    // 5 Cyberpunk
    F("Neon Vein", 5).W(58).R().Fx(OU).Caps(1);
    F("Chromejack", 5).W(80).Sl(.22f).Oct(.45f).Fx(SH).Caps(2).Wid(1.1f);
    F("Glitchmarket", 5).W(72).Sq(.6f).Fx(GL).Xh(540);
    F("Netrunner", 5).W(42).Sq(.95f).Wid(.75f).Fx(Z0 | SA);
    F("Kowloon Rain", 5).W(58).Rev(.5f).Sl(.2f).Oct(.3f);
    F("Datastream", 5).Pix(80, 100, 1);
    F("Synthskin", 5).W(68).R().Sq(.55f).Fx(IN).Wid(1.15f).Xh(540);
    F("Black ICE", 5).W(74).Alt(AB_RUNE).Fx(SP).Caps(2).Wid(.95f);
    F("Holotag", 5).W(56).R().Scan(32, 10, 0, 1e5f).Fx(SA);
    F("Megacorp", 5).W(86).Sq(.85f).Alt(AB_TECH).Wid(1.5f).Caps(2);
    // 6 Racing: slant, width, speed lines
    F("Redline Rush", 6).W(74).Sq(.65f).Sl(.35f).Scan(50, 14, 0, 300).Caps(2).Wid(1.15f);
    F("Pitlane", 6).W(76).Sq(.8f).Sl(.2f).Fx(ST).Caps(2);
    F("Apex Line", 6).W(84).Sl(.3f).Sq(.4f).Wid(1.35f).Caps(2);
    F("Nitro Burst", 6).W(86).Sl(.28f).Sq(.5f).Fx(OU | EX).Caps(2).Wid(1.1f);
    F("Checkered", 6).W(92).Sl(.18f).Sq(.6f).Fx(CK).Caps(2).Wid(1.2f);
    F("Drift King", 6).W(66).Contrast(.35f).Sl(.38f).Fx(TA);
    F("Turbo Grid", 6).W(62).Oct(.5f).Alt(AB_TECH).Sl(.25f).Wid(.85f).Caps(2);
    F("Rally Dust", 6).W(82).Sl(.15f).Rough(12).Dist(.78f).Caps(2);
    F("Slipstream", 6).W(28).Alt(AB_SHIP).Sq(.4f).Sl(.4f).Wid(1.5f).Caps(2);
    F("Podium", 6).W(76).Sl(.2f).Fx(VA).Sq(.5f).Wid(1.1f).Caps(2);
    // 7 Sports
    F("Varsity Block", 7).W(86).Oct(.5f).Ser(1, .75f).Fx(VA).Caps(2).Wid(1.1f);
    F("Scoreboard", 7).Pix(100, 100, 1).Caps(2);
    F("Jersey Number", 7).W(86).Oct(.5f).Caps(2).Wid(.85f);
    F("Fastbreak", 7).W(90).Sl(.18f).Sq(.5f).Caps(2).Slash(1);
    F("Touchline", 7).W(58).Wid(.62f).Sq(.35f).Xh(560);
    F("Hat Trick", 7).W(58).Cal(25, .4f).Sl(.3f).Fx(TA);
    F("Grandstand", 7).W(88).Sq(.75f).Wid(1.4f).Caps(2);
    F("Penalty Box", 7).W(76).Oct(.45f).Fx(ST).Caps(2).Wid(.8f);
    F("Overtime", 7).W(72).Sl(.15f).Scan(5000, 20, 250, 1e5f).Xh(540);
    F("Pennant", 7).W(68).Contrast(.4f).Ser(2).Sl(.12f).Caps(1).Trap(.15f);
    // 8 Fighting
    F("Knockout", 8).W(92).Sq(.45f).Sl(.12f).Fx(EX).Caps(2).Trap(.12f);
    F("Combo Breaker", 8).W(66).Sl(.28f).Fx(SP | FL).Caps(1);
    F("Iron Fist", 8).W(94).Sq(.95f).Dist(.78f).Caps(2).Wid(1.1f);
    F("Final Round", 8).W(70).Contrast(.22f).Ser(2).Sl(.2f).Caps(2);
    F("Brawlhaus", 8).W(88).Rough(12).Fx(BO).Caps(2);
    F("Shoryu Ink", 8).W(74).Cal(45, .3f).Fx(TA).Rough(12).Sl(.1f);
    F("Versus", 8).W(80).Sl(.28f).Oct(.4f).Fx(OU | SH).Caps(2).Wid(1.1f);
    F("Uppercut", 8).W(80).Sl(.32f).Sq(.3f).Wid(.8f).Caps(2);
    F("Dojo Sign", 8).W(76).Cal(65, .35f).Fx(TA).Rough(8).Wob(12).Caps(2);
    F("Bloodsport Arena", 8).W(88).Sl(.12f).Slash(3).Rough(8).Caps(2);
    // 9 Platformer: soft, fat, bouncy
    F("Bouncy Castle", 9).W(78).R().Fx(BO | SA).Xh(540).Wid(1.1f);
    F("Coin Hop", 9).W(76).R().Sq(.2f).Fx(EX | SA).Xh(540).Wid(1.1f);
    F("Jellybean", 9).W(96).R().Wid(1.25f).Xh(590).Fx(SA);
    F("Pipe Dream", 9).W(76).R().Sq(.5f).Fx(IN).Caps(2);
    F("Leaf Leap", 9).W(62).Fx(TA | SA | BO).Wob(10);
    F("Starbit", 9).Pix(100, 100, 3);
    F("Gumdrop", 9).W(88).R().Fx(WA | SA).Xh(560).Wid(1.15f).Trap(-.12f);
    F("Spring Step", 9).W(60).R().Sl(.1f).Fx(BO | SA).Waist(.6f);
    F("Toybox", 9).W(70).R().Ser(1, .7f).Wid(1.15f).Xh(540);
    F("Cloudhop", 9).W(90).R().Fx(OU | EX | SA).Xh(560).Wid(1.2f);
    // 10 Puzzle
    F("Blockwise", 10).W(74).Sq(1).Xh(560).Wid(1.05f);
    F("Tangram", 10).W(64).Alt(AB_RUNE).Oct(.9f).Fx(ST).Caps(2);
    F("Gridlock", 10).Pix(110, 90, 3);
    F("Match Three", 10).W(80).R().Fx(VA | SA).Xh(540).Wid(1.1f);
    F("Clueless", 10).W(30).R().Ser(1, 1);
    F("Mindmaze", 10).W(80).Sq(.95f).Fx(IN).Caps(2).Wid(1.1f);
    F("Wordsmith", 10).W(52).Contrast(.35f).Ser(3).Caps(1);
    F("Pebble", 10).W(66).R().Sq(.35f).Wid(1.1f).Xh(560).Fx(SA);
    F("Lightbulb", 10).W(62).R().Sq(.3f).Fx(OU | SA).Xh(540);
    F("Crossword", 10).W(36).Sq(.6f).Caps(2).Waist(.56f);
    // 11 Strategy
    F("Warroom", 11).W(66).Ser(1, .75f).Fx(ST).Caps(2);
    F("Field Marshal", 11).W(48).Contrast(.35f).Fx(FL).Caps(1);
    F("Empire Ledger", 11).W(48).Contrast(.28f).Ser(3).Xh(450);
    F("Siegeworks", 11).W(84).Oct(.45f).Dist(.77f).Caps(2);
    F("Hexmap", 11).W(34).Oct(.5f).Wid(1.1f);
    F("Supply Line", 11).W(66).Wid(.64f).Sq(.4f).Caps(2).Fx(Z0);
    F("Citadel", 11).W(58).Contrast(.4f).Ser(2).Caps(2).Waist(.6f);
    F("Tactician", 11).W(44).Sq(.45f).Wid(1.05f).Xh(530);
    F("Frontline", 11).W(76).Fx(ST).Dist(.79f).Rough(7).Caps(2).Wid(.85f);
    F("Dominion", 11).W(72).Contrast(.4f).Ser(3).Fx(IN).Caps(2);
    // 12 Simulation: clean and usable
    F("Farmstead", 12).W(56).Ser(3).Xh(520);
    F("Cityplanner", 12).W(38).Xh(530);
    F("Spreadsheet", 12).W(36).Sq(.5f).Wid(.88f).Fx(Z0).Xh(530);
    F("Flight Deck", 12).W(34).Sq(.7f).Wid(1.25f).Caps(2).Fx(Z0);
    F("Cozy Kitchen", 12).W(54).R().Wob(9).Fx(SA);
    F("Station Clock", 12).W(56).Xh(550);
    F("Life Sim", 12).W(48).R().Wid(1.08f).Xh(550).Fx(SA);
    F("Tycoon", 12).W(72).Contrast(.15f).Ser(1, .9f).Caps(1);
    F("Blueprint", 12).W(54).Sq(.9f).Fx(OU).Caps(2).Wid(1.1f);
    F("Harvest Ledger", 12).W(50).Ser(3).Dist(.81f).Rough(6);
    // 13 Rhythm
    F("Beatdrop", 13).W(88).R().Fx(WA).Caps(2);
    F("Bassline", 13).W(80).Sq(.6f).Scan(52, 15, 0, 1e5f).Caps(2).Wid(1.15f);
    F("Tempo Tap", 13).W(66).Sl(.15f).Fx(BO).Xh(540);
    F("Synth Pop", 13).W(74).R().Fx(OU | SH).Caps(2).Sl(.1f);
    F("Groove Machine", 13).W(92).R().Waist(.34f).Trap(-.25f).Caps(2).Wid(1.1f);
    F("Equalizer", 13).Pix(120, 60, 2).Caps(2);
    F("Vinyl Spin", 13).W(52).Cal(15, .3f).Fx(TA | WA).Sl(.2f);
    F("Dancefloor", 13).Pix(100, 100, 2);
    F("Metronome", 13).W(48).Waist(.68f).Caps(2).Wid(.9f);
    F("Encore Beat", 13).W(66).Contrast(.12f).Caps(2).Waist(.35f);
    // 14 Retro Arcade
    F("Insert Coin", 14).Pix(100, 100, 0);
    F("Hi-Score", 14).Pix(100, 100, 3).Caps(2);
    F("Cabinet", 14).Pix(100, 100, 3).Sl(.25f).Caps(2);
    F("Phosphor", 14).Pix(100, 100, 1);
    F("Attract Mode", 14).W(82).Sq(.6f).Scan(36, 11, 0, 1e5f).Caps(2).Sl(.15f).Wid(1.2f);
    F("Vector Rider", 14).W(18).Alt(AB_RUNE).Wid(1.1f).Caps(2);
    F("Two Player", 14).Pix(100, 100, 4).Caps(2);
    F("Bonus Stage", 14).W(82).R().Sq(.6f).Fx(OU | EX).Caps(2).Wid(1.1f);
    F("Game Over", 14).Pix(90, 130, 0).Caps(2);
    F("Joystick", 14).W(84).Sq(.9f).Alt(AB_TECH).Fx(VA).Caps(2).Wid(1.15f);
    // 15 Western: slabs, spurs, reversed contrast
    F("Dusty Trail", 15).W(66).Rev(.5f).Ser(1, .95f).Caps(1);
    F("Saloon Door", 15).W(74).Ser(1, .9f).Fx(TU | IN).Caps(2);
    F("Wanted Poster", 15).W(82).Ser(3, .8f).Dist(.77f).Rough(6).Caps(2);
    F("Gold Rush", 15).W(68).Contrast(.4f).Ser(2).Fx(TU | EX).Caps(2);
    F("Tumbleweed", 15).W(56).R().Rough(9).Wob(16).Fx(BO);
    F("Sheriff Star", 15).W(76).Ser(1, .8f).Fx(TU | OU | EX).Caps(2);
    F("Rattlesnake", 15).W(60).Cal(35, .3f).Fx(SP).Wob(10);
    F("Railroad Spike", 15).W(64).Ser(1, .8f).Wid(.66f).Caps(2);
    F("High Noon", 15).W(74).Rev(.6f).Ser(1, 1).Fx(TU).Wid(.8f).Caps(2);
    F("Branding Iron", 15).W(72).Ser(2).Fx(FL).Rough(8).Dist(.8f).Caps(2);
}
