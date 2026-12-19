// The font list: 16 genres x 10 fonts. Every font is a set of knobs applied to the shared skeletons.
#pragma once
#include <string>
#include <vector>

static const float PI = 3.14159265358979f;

enum : unsigned {
    ST = 1u << 0,   // stencil gaps
    IN = 1u << 1,   // inline channel
    OU = 1u << 2,   // hollow outline
    SH = 1u << 3,   // drop shadow with a gap
    SC = 1u << 4,   // horizontal scan cuts
    RO = 1u << 5,   // rough edges
    DI = 1u << 6,   // distressed holes
    DR = 1u << 7,   // drips
    WA = 1u << 8,   // wavy baseline
    BO = 1u << 9,   // bouncing letters
    WO = 1u << 10,  // hand wobble
    TA = 1u << 11,  // tapered stroke ends
    SP = 1u << 12,  // spiked terminals
    CL = 1u << 13,  // claw slashes
    Z0 = 1u << 14,  // slashed zero
    SA = 1u << 15,  // single-storey a
    EX = 1u << 16,  // long 3D extrusion
};

struct Style {
    std::string name; int genre = 0;
    float w = 42;                       // pen radius (units, 1000/em)
    int nib = 0; float nax = 1, nay = 1, nang = 0;   // 0 round, 1 square, 2 ellipse (axes, angle)
    float sq = 0, oct = 0, wid = 1, xh = 500, slant = 0;
    int serif = 0, caps = 0; unsigned fx = 0;     // serif 1 slab 2 wedge; caps 1 small caps 2 all caps
    int pix = 0; float pcw = 100, pch = 100; int pmode = 0;   // pixel font: cell size, 0 solid 1 dots 2 gapped squares
    float scP = 80, scG = 16, scO = 0, scL = 1e5f, rough = 10, wob = 12, dist = 0.8f;

    Style& W(float v) { w = v; return *this; }
    Style& Sq(float v) { sq = v; return *this; }
    Style& Oct(float v) { oct = v; return *this; }
    Style& Wid(float v) { wid = v; return *this; }
    Style& Xh(float v) { xh = v; return *this; }
    Style& Sl(float v) { slant = v; return *this; }
    Style& Ser(int v) { serif = v; return *this; }
    Style& Caps(int v) { caps = v; return *this; }
    Style& Fx(unsigned v) { fx |= v; return *this; }
    Style& Contrast(float ay) { nib = 2; nax = 1; nay = ay; nang = 0; return *this; }
    Style& Rev(float ax) { nib = 2; nax = ax; nay = 1; nang = 0; return *this; }
    Style& Cal(float deg, float thin) { nib = 2; nax = 1; nay = thin; nang = deg * PI / 180.f; return *this; }
    Style& Sqn() { nib = 1; return *this; }
    Style& Pix(float cw, float ch, int mode) { pix = 1; pcw = cw; pch = ch; pmode = mode; if (sq == 0) sq = 0.55f; return *this; }
    Style& Scan(float P, float g, float o, float lim) { fx |= SC; scP = P; scG = g; scO = o; scL = lim; return *this; }
    Style& Rough(float a) { fx |= RO; rough = a; return *this; }
    Style& Wob(float a) { fx |= WO; wob = a; return *this; }
    Style& Dist(float t) { fx |= DI; dist = t; return *this; }
};

static const char* GENRES[16] = {
    "Action", "Adventure", "Fantasy RPG", "Horror", "Sci-Fi", "Cyberpunk", "Racing", "Sports",
    "Fighting", "Platformer", "Puzzle", "Strategy", "Simulation", "Rhythm", "Retro Arcade", "Western",
};

static std::vector<Style> g_styles;
static Style& F(const char* n, int g) { g_styles.push_back(Style()); Style& s = g_styles.back(); s.name = n; s.genre = g; return s; }

static void defineStyles() {
    // 0 Action
    F("Breakline", 0).W(48).Sq(.7f).Sl(.2f).Caps(2);
    F("Kickflare", 0).W(40).Sl(.25f).Fx(SP).Caps(1);
    F("Hardpoint", 0).W(46).Sqn().Oct(.5f).Fx(ST).Caps(2);
    F("Overdrive", 0).W(46).Sq(.85f).Sl(.3f).Scan(80, 16, 0, 330).Caps(2);
    F("Rampage", 0).W(54).Sl(.15f).Rough(14).Caps(2);
    F("Detonator", 0).W(50).Sq(.6f).Fx(EX).Caps(2);
    F("Gunmetal", 0).W(48).Contrast(.4f).Oct(.35f).Wid(.82f);
    F("Strikeforce", 0).W(58).Oct(.4f).Fx(IN).Caps(2).Wid(1.1f);
    F("Ricochet", 0).W(44).Sl(.3f).Fx(TA);
    F("Blastwave", 0).W(54).Sq(.9f).Sl(.1f).Dist(.78f).Caps(2);
    // 1 Adventure
    F("Wayfarer", 1).W(40).Contrast(.45f).Ser(1).Wid(1.05f);
    F("Compass Rose", 1).W(42).Contrast(.35f).Ser(2).Caps(1);
    F("Junglevine", 1).W(42).Fx(TA).Wob(10);
    F("Treasure Map", 1).W(40).Cal(35, .3f).Wob(8).Rough(6);
    F("Old Expedition", 1).W(36).Sqn().Ser(1).Dist(.82f);
    F("Ruinstone", 1).W(50).Oct(.55f).Caps(2).Rough(8);
    F("Lantern", 1).W(52).Fx(IN).Caps(1).Wid(1.1f);
    F("Skyship", 1).W(40).Contrast(.4f).Ser(2).Sl(.12f);
    F("Tidepool", 1).W(44).Fx(WA | SA);
    F("Trailmark", 1).W(42).Cal(45, .3f).Fx(TA).Sl(.15f);
    // 2 Fantasy RPG
    F("Elderglyph", 2).W(40).Cal(40, .25f).Fx(SP);
    F("Runecarver", 2).W(44).Sqn().Oct(.75f).Caps(2).Fx(SP);
    F("Kingsmark", 2).W(42).Contrast(.3f).Ser(2).Caps(1).Wid(1.05f);
    F("Grimoire", 2).W(42).Cal(30, .3f).Ser(2).Rough(5);
    F("Dragonscale", 2).W(46).Contrast(.4f).Sl(.1f).Fx(SP | TA);
    F("Elvensong", 2).W(36).Cal(20, .3f).Fx(TA).Wid(.9f).Sl(.15f).Xh(420);
    F("Dwarfhold", 2).W(58).Sqn().Oct(.4f).Ser(1).Caps(2);
    F("Manaflow", 2).W(52).Fx(IN | WA | SA);
    F("Questbook", 2).W(42).Contrast(.45f).Ser(1).Xh(470);
    F("Arcane Sigil", 2).W(58).Oct(.3f).Fx(OU).Caps(1);
    // 3 Horror
    F("Bloodletter", 3).W(48).Contrast(.45f).Fx(DR).Rough(8).Caps(2);
    F("Hollow Asylum", 3).W(30).Wob(20).Dist(.8f);
    F("Clawmark", 3).W(56).Sq(.3f).Fx(CL).Caps(2);
    F("Rotwood", 3).W(44).Cal(30, .35f).Rough(14).Fx(SP);
    F("Cryptwick", 3).W(42).Contrast(.4f).Ser(2).Dist(.8f).Rough(5);
    F("Static Ghost", 3).W(46).Scan(46, 14, 0, 1e5f).Wob(10);
    F("Stitchface", 3).W(48).Fx(ST).Wob(12).Caps(2);
    F("Morgue Tag", 3).W(38).Sqn().Ser(1).Dist(.78f).Wid(.78f).Caps(2);
    F("Nightcrawl", 3).W(42).Fx(TA).Wob(14).Sl(-.12f);
    F("Last Breath", 3).W(30).Rough(10).Fx(DR);
    // 4 Sci-Fi
    F("Ionframe", 4).W(40).Sq(1).Wid(1.25f).Caps(2);
    F("Starlane", 4).W(28).Oct(.6f).Wid(1.2f).Caps(1).Fx(Z0);
    F("Quasar Grid", 4).W(44).Sqn().Sq(1).Scan(5000, 18, 330, 1e5f).Caps(2);
    F("Hyperion Deck", 4).W(52).Sq(.8f).Fx(IN).Caps(2).Wid(1.15f);
    F("Voidrunner", 4).W(42).Oct(.5f).Sl(.2f).Scan(60, 12, 0, 300);
    F("Nebula Soft", 4).W(42).Sq(.4f).Wid(1.15f).Xh(560).Fx(SA);
    F("Exo Panel", 4).W(48).Sqn().Sq(1).Fx(ST).Caps(2);
    F("Telemetry", 4).W(46).Rev(.4f).Sq(.8f);
    F("Ansible", 4).W(58).Oct(.5f).Fx(OU).Caps(2);
    F("Dyson", 4).W(24).Xh(560).Wid(1.1f).Fx(Z0);
    // 5 Cyberpunk
    F("Neon Vein", 5).W(56).Fx(OU).Caps(1);
    F("Chromejack", 5).W(48).Sl(.2f).Oct(.6f).Fx(SH).Caps(2);
    F("Glitchmarket", 5).W(48).Sq(.8f).Scan(36, 10, 0, 1e5f).Dist(.8f);
    F("Netrunner", 5).W(40).Sqn().Sq(1).Wid(.75f).Fx(Z0);
    F("Kowloon Rain", 5).W(44).Rev(.45f).Sl(.25f).Oct(.3f);
    F("Datastream", 5).Pix(80, 100, 1).Fx(Z0);
    F("Synthskin", 5).W(54).Sq(.6f).Fx(IN).Wid(1.1f);
    F("Black ICE", 5).W(46).Oct(.8f).Fx(SP).Caps(2);
    F("Holotag", 5).W(40).Scan(30, 9, 0, 1e5f).Wob(6);
    F("Megacorp", 5).W(46).Sqn().Sq(.9f).Wid(1.3f).Xh(560).Caps(1);
    // 6 Racing
    F("Redline Rush", 6).W(48).Sq(.8f).Sl(.35f).Scan(70, 14, 0, 330).Caps(2);
    F("Pitlane", 6).W(46).Sqn().Sq(.9f).Sl(.2f).Fx(ST).Caps(2);
    F("Apex Line", 6).W(54).Sl(.3f).Wid(1.15f);
    F("Nitro Burst", 6).W(50).Sl(.3f).Sq(.6f).Fx(EX).Caps(2);
    F("Checkered", 6).W(56).Sl(.25f).Sq(.7f).Fx(IN).Caps(2);
    F("Drift King", 6).W(46).Contrast(.35f).Sl(.3f).Fx(TA);
    F("Turbo Grid", 6).W(46).Oct(.6f).Sl(.25f).Wid(.85f).Caps(2);
    F("Rally Dust", 6).W(52).Sl(.2f).Rough(10).Dist(.8f).Caps(2);
    F("Slipstream", 6).W(26).Sl(.4f).Wid(1.3f).Scan(55, 10, 0, 1e5f);
    F("Podium", 6).W(60).Sl(.2f).Fx(OU).Sq(.5f);
    // 7 Sports
    F("Varsity Block", 7).W(52).Sqn().Ser(1).Fx(SH).Caps(2);
    F("Scoreboard", 7).Pix(100, 100, 1).Caps(2);
    F("Jersey Number", 7).W(60).Oct(.3f).Ser(1).Fx(IN).Caps(2);
    F("Fastbreak", 7).W(58).Sl(.15f).Sq(.7f).Caps(2);
    F("Touchline", 7).W(40).Wid(.8f).Xh(540);
    F("Hat Trick", 7).W(44).Cal(25, .45f).Sl(.2f).Fx(TA);
    F("Grandstand", 7).W(54).Sq(1).Wid(1.2f).Caps(2);
    F("Penalty Box", 7).W(48).Oct(.3f).Fx(ST).Caps(2);
    F("Overtime", 7).W(48).Sl(.1f).Scan(64, 14, 0, 1e5f);
    F("Pennant", 7).W(44).Contrast(.4f).Ser(2).Sl(.1f).Caps(1);
    // 8 Fighting
    F("Knockout", 8).W(62).Sq(.5f).Sl(.12f).Fx(SH).Caps(2);
    F("Combo Breaker", 8).W(42).Cal(40, .3f).Sl(.25f).Fx(SP);
    F("Iron Fist", 8).W(58).Sqn().Sq(1).Dist(.8f).Caps(2);
    F("Final Round", 8).W(50).Contrast(.35f).Sl(.2f).Fx(TA).Caps(2);
    F("Brawlhaus", 8).W(58).Rough(10).Fx(BO).Caps(2);
    F("Shoryu Ink", 8).W(48).Cal(45, .25f).Fx(TA).Rough(9);
    F("Versus", 8).W(56).Sl(.3f).Oct(.4f).Fx(OU).Caps(2);
    F("Uppercut", 8).W(54).Sl(.35f).Sq(.3f).Wid(.85f);
    F("Dojo Sign", 8).W(50).Cal(60, .3f).Fx(TA).Rough(6).Wob(6);
    F("Bloodsport Arena", 8).W(58).Sl(.15f).Fx(CL).Caps(2);
    // 9 Platformer
    F("Bouncy Castle", 9).W(56).Fx(BO | SA);
    F("Coin Hop", 9).W(52).Sq(.2f).Fx(SH);
    F("Jellybean", 9).W(60).Wid(1.1f).Xh(560).Fx(SA);
    F("Pipe Dream", 9).W(54).Sq(.5f).Fx(OU).Caps(2);
    F("Leaf Leap", 9).W(42).Fx(TA).Wob(8);
    F("Starbit", 9).Pix(100, 100, 0).Sq(.4f);
    F("Gumdrop", 9).W(58).Fx(WA);
    F("Spring Step", 9).W(50).Sl(.1f).Fx(BO);
    F("Toybox", 9).W(52).Ser(1).Wid(1.1f);
    F("Cloudhop", 9).W(60).Fx(OU | WA).Sq(.1f);
    // 10 Puzzle
    F("Blockwise", 10).W(50).Sqn().Sq(1);
    F("Tangram", 10).W(44).Sqn().Oct(1);
    F("Gridlock", 10).Pix(110, 90, 0).Sq(.9f);
    F("Match Three", 10).W(60).Fx(IN);
    F("Clueless", 10).W(30).Ser(1).Dist(.85f);
    F("Mindmaze", 10).W(46).Sq(.9f).Fx(ST);
    F("Wordsmith", 10).W(42).Contrast(.4f).Ser(1).Caps(1);
    F("Pebble", 10).W(50).Sq(.3f).Wid(1.1f).Xh(560).Fx(SA);
    F("Lightbulb", 10).W(56).Sq(.5f).Fx(OU);
    F("Crossword", 10).W(34).Sqn().Sq(1).Caps(2);
    // 11 Strategy
    F("Warroom", 11).W(48).Sqn().Ser(1).Fx(ST).Caps(2);
    F("Field Marshal", 11).W(42).Contrast(.35f).Ser(2).Caps(1);
    F("Empire Ledger", 11).W(40).Contrast(.4f).Ser(1).Xh(460);
    F("Siegeworks", 11).W(54).Oct(.5f).Dist(.8f).Caps(2);
    F("Hexmap", 11).W(30).Oct(.6f).Wid(1.1f);
    F("Supply Line", 11).W(42).Sqn().Wid(.75f).Caps(2).Fx(Z0);
    F("Citadel", 11).W(42).Cal(20, .35f).Ser(2).Caps(1);
    F("Tactician", 11).W(40).Sq(.6f).Wid(1.05f);
    F("Frontline", 11).W(50).Fx(ST).Dist(.8f).Rough(5).Caps(2);
    F("Dominion", 11).W(56).Contrast(.45f).Ser(2).Fx(IN).Caps(2);
    // 12 Simulation
    F("Farmstead", 12).W(44).Ser(1).Wob(5);
    F("Cityplanner", 12).W(30).Xh(540).Wid(1.05f);
    F("Spreadsheet", 12).W(38).Sqn().Sq(.9f).Wid(.85f).Fx(Z0);
    F("Flight Deck", 12).W(32).Sqn().Sq(.7f).Wid(1.2f).Caps(2);
    F("Cozy Kitchen", 12).W(50).Wob(5).Fx(SA);
    F("Station Clock", 12).W(44).Contrast(.5f).Caps(1).Wid(1.05f);
    F("Life Sim", 12).W(42).Wid(1.1f).Xh(560).Fx(SA);
    F("Tycoon", 12).W(50).Contrast(.35f).Ser(2).Caps(1);
    F("Blueprint", 12).W(52).Sqn().Sq(1).Fx(OU).Caps(2);
    F("Harvest Ledger", 12).W(42).Ser(1).Dist(.82f).Rough(4);
    // 13 Rhythm
    F("Beatdrop", 13).W(54).Fx(WA);
    F("Bassline", 13).W(50).Sq(.8f).Sl(.15f).Scan(50, 14, 0, 1e5f);
    F("Tempo Tap", 13).W(48).Sl(.1f).Fx(BO);
    F("Synth Pop", 13).W(56).Fx(OU).Caps(1);
    F("Groove Machine", 13).W(58).Fx(SH);
    F("Equalizer", 13).Pix(70, 110, 2);
    F("Vinyl Spin", 13).W(40).Cal(30, .35f).Fx(TA | WA);
    F("Dancefloor", 13).Pix(100, 100, 1).Caps(1).Sl(.2f);
    F("Metronome", 13).W(44).Sqn().Sq(1).Caps(2).Fx(Z0);
    F("Encore Beat", 13).W(46).Contrast(.35f).Sl(.2f).Fx(SP);
    // 14 Retro Arcade
    F("Insert Coin", 14).Pix(100, 100, 0);
    F("Hi-Score", 14).Pix(120, 100, 0).Caps(2);
    F("Cabinet", 14).Pix(100, 100, 0).Sl(.25f);
    F("Phosphor", 14).Pix(100, 100, 1);
    F("Attract Mode", 14).W(46).Sqn().Sq(1).Scan(40, 12, 0, 1e5f).Caps(2);
    F("Vector Rider", 14).W(20).Wid(1.2f).Caps(2);
    F("Two Player", 14).Pix(100, 100, 2);
    F("Bonus Stage", 14).W(52).Sq(.8f).Fx(SH).Caps(2);
    F("Game Over", 14).Pix(90, 130, 0).Caps(2).Sq(.8f);
    F("Joystick", 14).W(58).Sq(1).Fx(OU).Caps(2);
    // 15 Western
    F("Dusty Trail", 15).W(48).Rev(.4f).Ser(1);
    F("Saloon Door", 15).W(52).Rev(.35f).Ser(1).Fx(IN).Caps(2);
    F("Wanted Poster", 15).W(56).Ser(1).Dist(.8f).Caps(2);
    F("Gold Rush", 15).W(46).Contrast(.4f).Ser(2).Fx(SH).Caps(1);
    F("Tumbleweed", 15).W(44).Rough(8).Wob(9);
    F("Sheriff Star", 15).W(56).Ser(1).Fx(OU).Caps(2);
    F("Rattlesnake", 15).W(42).Cal(35, .3f).Fx(TA | SP);
    F("Railroad Spike", 15).W(44).Sqn().Ser(1).Wid(.75f).Caps(2);
    F("High Noon", 15).W(50).Rev(.4f).Ser(1).Wid(.7f).Caps(2);
    F("Branding Iron", 15).W(54).Rough(7).Fx(IN);
}
