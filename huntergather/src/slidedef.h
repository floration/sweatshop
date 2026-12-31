// slidedef.h - how the sliding feels, and the seven courses. Everything to tune about the slides is in this file.
// A course is written down from top to bottom: go() adds a piece, and what follows it (ramps, coins, things in the way, traps) stands on that piece.
// There are no walls. One can fall off everywhere, except in the tunnels, where the rock holds one back.
#pragma once
#include "pack.h"

// ------------------------------------------------------------------ how it feels. Meters and seconds
struct SlideFeel {
    float gravity = 22;          // pulls down the slope and out of the air
    float drag1 = 0.20f, drag2 = 0.0115f;      // what slows one down: with the speed, and with its square
    float push = 2.6f, brake = 11;      // forward and back on the stick
    float turn = 2.9f, grip = 25;       // how fast one can turn at low speed (radians a second), and the sideways pull that limits it at high speed. More grip: tighter turns
    float answer = 11, letGo = 7;       // how quickly the turn builds up, and how long it goes on after letting go. Less letGo: more slidey
    float scrub = 1.1f;          // what a full turn costs
    float airTurn = 0.45f;       // how much of the steering is left in the air
    float bounce = 0.30f;        // off the walls of a tunnel
    float pad = 20, padTop = 29;        // what a boost pad adds, and up to which speed
    float loopPull = 0.35f, loopLeast = 12, loopSide = 7.5f;      // upside down: how much of gravity is left, the least speed, and how fast one moves sideways
    float topPush = 0.45f, topGrip = 0.16f, topDrag = 0.07f;      // what the last level of the skill adds or takes away
};
static SlideFeel SL;
static constexpr float SL_STEP = 0.5f /* between two points of the curve */, SL_BODY = 0.38f, SL_RIM = 0.75f /* flying higher than this one goes over the foot of a tunnel's wall */, SL_CUT = 45 /* further ahead than this one may not land */, SL_REACH = 1.15f /* a coin this near is taken */, SL_START = 5.4f /* where one begins */, SL_TAPER = 9 /* so long a second way takes to get as wide as it is, and to get narrow again */;

// ------------------------------------------------------------------ what a course is made of
enum { RIM_L = 1, RIM_R = 2, RIM_LR = 3 /* a wall on that side: only in tunnels */, SL_GAP = 4 /* nothing there */, SL_LOOP = 8 /* over the top and round */, SL_TWIST = 16 /* a corkscrew */, SL_PIPE = 32 /* like a trough */ };
struct SlPiece { float len, turn /* degrees, to the right */, drop /* down per meter ahead */, hw /* half as wide */; int f; };
// where something is: the piece, how far along it (0 to 1), and across, from -1 the left edge to 1 the right one. on: 0 the course, 1 + n the road n
struct SlRamp { int p; float at, len, u0, u1, h; int on; }; struct SlBlock { int p; float at, u, r; int kind; /* 0 hard, 1 somebody asleep */ }; struct SlMud { int p; float a, b, u0, u1; bool spill; };
enum { TRAP_BREAK, TRAP_THROW, TRAP_FALL }; struct SlTrap { int p, kind; float at, len, u0, u1; };
struct SlCoin { int p; float at, u, h; int on, slot; };      // coins with the same slot on two ways count as one. The harder way always has one more than the part it leaves out, so nobody gets all ten the easy way
// a second way: a chain of places, each so many meters beside the middle of the course and so many above it. It has to begin and end with two places that are BESIDE: there its ground is the ground of the course, only wider
static constexpr float BESIDE = 100;      // edge to edge with the course, -BESIDE on the left
struct SlVia { int p; float at, u, h; }; enum { WAY_FORK, WAY_ISLE /* something to land on in a gap */, WAY_SECRET /* through a wall that looks like any other, with a star at its end */ };
// a secret leaves the strip "from" at its first place, turned by so many degrees. gap: so far through the air, -1 as far as the tunnel it starts in goes; open: so far on a bare plank to the wall; fall: how much lower it begins
struct SlRoad { int kind; float hw; std::vector<SlVia> v; int from = 0; float turn = 0, gap = -1, open = 0, fall = 0, bow = 1.05f /* how wide its bend is */; }; struct SlTunnel { int from, to; };
struct SlideDef {
    const char *name = "", *line = "", *hard = ""; u32 color = 0; int level = 0 /* 0 easy to 5 */; std::vector<SlPiece> way; std::vector<SlRamp> ramps; std::vector<SlBlock> blocks; std::vector<SlMud> mud, pads; std::vector<SlTrap> traps; std::vector<SlRoad> roads; std::vector<SlCoin> coins; std::vector<SlTunnel> tunnels; std::vector<int> checks; /* pieces at the start of which one goes on after a fall */ float rival[5] = {}; int rivalCoins[5] = {}; int slots = 0, coil = -1 /* the piece that winds around something tall */;
    int last() const { return (int)way.size() - 1; }
    int go(float len, float turn, float drop, float hw, int f = 0) { way.push_back({ len, turn, drop, hw, f }); return last(); }
    int loop(float r, int side, float hw) { return go(2 * PI * r * 1.35f, (float)side, 0, hw, SL_LOOP); }      // comes out beside and ahead of where it went in. Longer than a circle: it bends gently at both ends
    int twist(float len, int side, float hw) { return go(len, (float)side, 0.12f, hw, SL_TWIST); }
    void check() { checks.push_back(last()); }
    void ramp(float at, float len, float u0, float u1, float h, int on = 0) { ramps.push_back({ last(), at, len, u0, u1, h, on }); }
    // everything one runs into throws one to the side
    void block(float at, float u, float r) { blocks.push_back({ last(), at, u, r, 0 }); }
    void nap(float at, float u, float r) { blocks.push_back({ last(), at, u, r, 1 }); }
    void loose(float at, float len, float u0, float u1) { traps.push_back({ last(), TRAP_BREAK, at, len, u0, u1 }); }      // floor that drops shortly after somebody touches it
    void thrower(float at) { traps.push_back({ last(), TRAP_THROW, at, 0, 0, 0 }); }      // somebody aims at where one is, a second before one gets there
    void falls(float at, int side, float to) { traps.push_back({ last(), TRAP_FALL, at, 0, (float)side, to }); }      // something tall on that side comes down across the course, as far as to
    void spill(float a, float b, float u0, float u1) { mud.push_back({ last(), a, b, u0, u1, true }); }      // one spins and cannot steer
    void bog(float a, float b, float u0, float u1) { mud.push_back({ last(), a, b, u0, u1, false }); }      // only slow
    void coin(float at, float u, float h = 0.75f) { coins.push_back({ last(), at, u, h, 0, slots++ }); }
    void coinOn(int road, int p, float at, float u, float h, int slot) { coins.push_back({ p, at, u, h, 1 + road, slot }); }
    void only(int road, int p, float at, float u, float h = 0.75f) { coinOn(road, p, at, u, h, slots++); }      // the one more on the hard way
    int road(int kind, float hw, std::vector<SlVia> v) { roads.push_back({ kind, hw, v }); return (int)roads.size() - 1; }
    int secret(int from, float turn, float gap, float open, float fall, float hw, std::vector<SlVia> v, float bow = 1.05f) { roads.push_back({ WAY_SECRET, hw, v, from, turn, gap, open, fall, bow }); return (int)roads.size() - 1; }
    void isles(float hw, std::vector<SlVia> v) { for (size_t i = 0; i + 1 < v.size(); i += 2) road(WAY_ISLE, hw, { v[i], v[i + 1] }); }
    void dunes(int n, float hw, float low = .02f, float steep = .54f) { for (int i = 0; i < n; i++) { go(9, 0, low, hw); go(9, 0, steep, hw); } }      // every crest throws one up a little
    void pad(float a, float b, float w = .5f) { pads.push_back({ last(), a, b, -w, w, false }); }
    void townsfolk(float a, float b, float c, float d, float e, int ca, int cb, int cc, int cd, int ce) { const float t[5] = { a, b, c, d, e }; const int n[5] = { ca, cb, cc, cd, ce }; for (int i = 0; i < 5; i++) { rival[i] = t[i]; rivalCoins[i] = n[i]; } }
};
static const int SLIDES = 7, SL_COINS = 10, SL_RIVALS = 5; static const char* SL_RIVAL[SL_RIVALS] = { "Marlo", "Zara", "Tomas", "Inga", "Rocco" };
static const int SL_ORDER[SLIDES] = { 0, 3, 1, 6, 5, 2, 4 };      // from easy to hard, as they stand in the menu. The numbers themselves are in the saves
enum { SL_WOOD, SL_BOG, SL_ICE, SL_SAND, SL_FIRE, SL_REEF, SL_JUNGLE };

// ------------------------------------------------------------------ the courses
static SlideDef slLumber() {
    SlideDef D; D.name = "Lumber Run"; D.line = "Polished boards on tall stilts, and nobody ever put up a rail. Mind the beavers."; D.hard = "Easy"; D.color = 0xe0a42c; D.level = 0;
    D.go(12, 0, .02f, 3.2f); D.go(34, 0, .30f, 3.2f); D.check(); D.nap(.62f, .30f, .62f); D.go(40, 80, .24f, 3.2f);
    D.go(30, 0, .28f, 3.2f); D.check(); D.ramp(.35f, 5, -.45f, .45f, 1.2f); D.coin(.80f, 0, 2.6f);
    D.go(50, -150, .22f, 3.4f); D.go(22, 0, .30f, 3.2f); D.check(); D.falls(.72f, -1, .10f);
    D.go(34, 95, .22f, 3.0f); D.coin(.50f, .88f);
    D.go(62, 0, .30f, 3.2f); D.check(); D.ramp(.08f, 5, -1, -.30f, 1.3f); D.ramp(.66f, 5, .30f, 1, 1.3f); D.coin(.285f, -.72f, 2.5f); D.spill(.44f, .51f, -1, .05f); D.coin(.865f, .72f, 2.5f);
    D.go(88, 310, .25f, 3.2f); D.loose(.27f, 5, -1, 0); D.coin(.55f, -.90f, .95f); D.nap(.80f, .15f, .62f);
    // the high boards along the side
    const int l = D.go(74, 0, .22f, 2.6f); D.check(); D.thrower(.34f); D.coin(.52f, -.75f); { const int r = D.road(WAY_FORK, 1.05f, { { l, .03f, BESIDE, 0 }, { l, .19f, BESIDE, 0 }, { l, .42f, 5.0f, 1.5f }, { l, .62f, 5.0f, 1.5f }, { l, .82f, BESIDE, 0 }, { l, .98f, BESIDE, 0 } }); D.coinOn(r, l, .42f, 0, .75f, 5); D.only(r, l, .60f, 0); }
    D.go(30, -90, .22f, 3.0f); D.go(30, 90, .22f, 3.0f); D.block(.45f, .15f, .55f);
    D.go(20, 0, .34f, 3.2f); D.check(); D.ramp(.70f, 5.5f, -1, 1, 1.4f); D.go(7, 0, .32f, 3.2f, SL_GAP); D.go(20, 0, .28f, 3.2f); D.coin(.12f, .55f, 2.2f);
    D.go(46, -165, .22f, 3.2f); D.loose(.45f, 5, .05f, 1); D.go(34, 0, .28f, 3.0f); D.check(); D.pad(.24f, .50f); D.loop(6.5f, 1, 2.6f); D.coin(.50f, .62f, .9f);
    D.go(16, 0, .24f, 3.0f); D.dunes(2, 3.0f, .06f, .52f); D.coin(.55f, -.7f, 1.5f); D.go(28, 0, 0, 4.2f);
    // the secret: where the big turn to the left begins one flies straight on, into the end of a huge log
    { const int r = D.secret(0, 14, 15.5f, 0, 3.0f, 1.9f, { { 10, .40f, 0, 0 }, { 14, .05f, BESIDE, 0 }, { 14, .70f, BESIDE, 0 } }, .6f); D.coinOn(r, 14, .16f, 0, .75f, 7); }
    D.townsfolk(68, 60, 54, 49.5f, 45, 1, 3, 5, 7, 9); return D; }

static SlideDef slBog() {
    SlideDef D; D.name = "The Bog Gut"; D.line = "Wet, narrow, and somebody left the stumps in. An old root leads across for those who can balance."; D.hard = "Tricky"; D.color = 0x4fb06a; D.level = 2;
    D.go(12, 0, .02f, 3.0f); D.go(26, 0, .30f, 2.8f); D.check(); D.nap(.70f, -.35f, .62f); const int t = D.go(34, -110, .26f, 2.7f); D.tunnels.push_back({ t, t + 1 });
    D.go(26, 0, .28f, 2.7f); D.check(); D.block(.50f, 0, .5f); D.go(36, 130, .25f, 2.7f); D.loose(.20f, 4, -1, 0); D.coin(.52f, .90f);
    D.go(20, 0, .34f, 2.7f); D.check(); D.ramp(.68f, 5.5f, -1, 1, 1.4f); D.go(7, 0, .32f, 2.7f, SL_GAP); D.go(26, 0, .28f, 2.7f); D.coin(.10f, .60f, 2.4f);
    D.go(60, -230, .26f, 2.6f); D.coin(.42f, -.88f); D.spill(.68f, .74f, 0, 1);
    // the root: high and narrow. The course below it winds between stumps
    const int a = D.go(42, 0, .26f, 2.7f); D.check(); D.thrower(.72f); const int b = D.go(40, 55, .25f, 2.6f); D.block(.45f, -.15f, .5f); D.coin(.58f, -.85f); const int c = D.go(40, -55, .25f, 2.6f); D.block(.45f, .2f, .5f); D.coin(.58f, .85f); const int d = D.go(34, 0, .27f, 2.8f);
    { const int r = D.road(WAY_FORK, 1.25f, { { a, .10f, -BESIDE, 0 }, { a, .60f, -BESIDE, 0 }, { b, .25f, -8, 1.8f }, { b, .75f, -10, 3.4f }, { c, .45f, -9, 3.0f }, { d, .06f, -5.6f, .8f }, { d, .40f, -BESIDE, 0 }, { d, .84f, -BESIDE, 0 } }); D.coinOn(r, b, .40f, 0, .75f, 3); D.coinOn(r, b, .95f, 0, .75f, 4); D.only(r, c, .62f, 0); }
    const int s = D.go(42, 0, .30f, 2.6f); D.check(); D.tunnels.push_back({ s, s }); for (float q : { 0.0f, 1.0f, 2.0f }) D.block(.25f + .27f * q, q == 1 ? .42f : -.40f, .5f); D.coin(.60f, .52f);
    D.go(72, 280, .27f, 2.6f); D.bog(.2f, .32f, -1, .1f); D.coin(.62f, .90f); D.falls(.82f, -1, .0f);
    D.go(14, 0, .28f, 2.8f); D.check(); D.go(46, 25, .26f, 3.6f, SL_PIPE); D.coin(.30f, -.86f, .8f); D.go(26, -20, .24f, 1.5f);
    D.go(44, -130, .25f, 2.6f); D.check(); D.nap(.50f, .25f, .62f); D.dunes(2, 2.7f, .04f, .52f);
    // big lily pads across the open water
    D.go(38, 0, .36f, 2.6f); D.check(); D.pad(.45f, .68f, .6f); { const int g = D.go(35, 0, .42f, 2.6f, SL_GAP); D.isles(1.7f, { { g, .14f, .6f, -.5f }, { g, .42f, .6f, .4f }, { g, .57f, -.7f, -.5f }, { g, .86f, -.7f, .4f } }); }
    D.go(28, 0, .30f, 2.7f); D.check(); D.loose(.45f, 5, -.25f, 1); D.go(66, -230, .26f, 2.6f); D.thrower(.30f); D.bog(.55f, .68f, -.1f, 1); const int e = D.go(36, 0, .28f, 2.7f); D.check(); D.tunnels.push_back({ e, e }); D.block(.35f, -.40f, .5f); D.block(.68f, .40f, .5f); D.go(44, 120, .25f, 2.7f); D.coin(.55f, .90f);
    D.secret(2, 45, 12, 0, 2.6f, 1.8f, { { 24, .286f, 0, 0 }, { 26, .242f, BESIDE, 0 }, { 26, .439f, BESIDE, 0 } }, 1.7f);      // off the side of the first lily pad
    D.go(22, 0, .22f, 2.8f); D.go(28, 0, 0, 4.0f); D.townsfolk(84, 74, 66, 60, 55, 1, 3, 5, 7, 9); return D; }

static SlideDef slIce() {
    SlideDef D; D.name = "Cold Shoulder"; D.line = "Bare ice, floes to land on, seals that do not wake up, and somewhere a wall that sounds hollow."; D.hard = "Mean"; D.color = 0x3fa9dc; D.level = 4;
    D.go(12, 0, .02f, 2.8f); D.go(28, 0, .36f, 2.5f); D.check(); D.go(28, 110, .30f, 2.4f); D.nap(.55f, -.30f, .60f); D.go(24, 0, .34f, 1.7f); D.check();
    D.go(28, -130, .30f, 2.4f); D.go(20, 0, .40f, 2.3f); D.check(); D.ramp(.70f, 5.5f, -1, 1, 1.4f); D.go(8, 0, .36f, 2.3f, SL_GAP); D.go(26, 0, .30f, 2.3f); D.coin(.12f, -.60f, 2.4f); D.falls(.80f, 1, .0f);
    D.go(88, 320, .28f, 2.3f); D.check(); D.coin(.45f, .90f); D.loose(.70f, 4, -1, 0);
    // straight on after the loop: a ramp, and a wall of thin ice
    const int t = D.go(44, 0, .32f, 2.5f); D.check(); D.block(.20f, -.35f, .45f); D.block(.42f, .40f, .45f); D.coin(.44f, .92f); D.ramp(.80f, 6, .02f, 1, 2.0f); const int u = D.go(26, -120, .28f, 2.4f); D.tunnels.push_back({ t, u }); D.coin(.55f, -.86f); D.go(26, 120, .28f, 2.3f); D.coin(.5f, .90f);
    D.go(36, 0, .30f, 1.4f); D.check(); D.coin(.5f, 0); const int e = D.go(44, 0, .36f, 2.4f); D.check(); D.thrower(.44f); D.pad(.52f, .74f, .6f);
    { const int r = D.secret(0, 0, -1, 0, 0, 1.9f, { { t, .95f, .9f, .9f }, { e, .06f, BESIDE, 0 }, { e, .34f, BESIDE, 0 } }); D.coinOn(r, u, .85f, .6f, .75f, 3); D.coinOn(r, u + 1, .55f, -.7f, .75f, 4); D.coinOn(r, u + 2, .02f, .7f, .75f, 5); D.only(r, u + 2, .42f, -.6f); }
    const int g = D.go(35, 0, .42f, 2.3f, SL_GAP); D.isles(1.5f, { { g, .14f, -.7f, -.5f }, { g, .42f, -.7f, .4f }, { g, .57f, .9f, -.5f }, { g, .86f, .9f, .4f } }); D.only(2, g, .72f, 0);
    D.go(26, 0, .32f, 2.5f); D.check(); D.go(84, -290, .28f, 2.2f); D.spill(.30f, .35f, 0, 1); D.coin(.60f, -.90f); D.go(22, 0, .38f, 1.7f); D.check(); D.go(9, 0, .10f, 2.0f); D.go(9, 0, .55f, 2.0f);
    D.go(34, 0, .32f, 2.3f); D.check(); D.twist(56, -1, 2.2f); D.go(26, 0, .30f, 2.3f); D.check(); D.thrower(.75f); D.go(84, 280, .29f, 2.3f); D.nap(.42f, -.30f, .60f); D.go(24, 0, .40f, 2.3f); D.check(); D.ramp(.73f, 5.5f, -1, 1, 1.4f); D.go(8, 0, .36f, 2.3f, SL_GAP); D.go(28, 0, .30f, 2.3f); D.coin(.10f, .60f, 2.4f); D.loose(.55f, 5, -1, .25f);
    D.go(40, 0, .32f, 1.5f); D.check(); D.go(62, -170, .28f, 2.3f); D.check(); D.falls(.45f, 1, .0f); D.go(28, 0, .34f, 1.6f); D.go(64, 190, .28f, 2.3f); D.check(); D.thrower(.40f); D.dunes(2, 2.3f, .04f, .54f); D.go(26, 0, .26f, 2.4f); D.nap(.4f, 0, .55f); D.go(30, 0, 0, 4.0f); D.townsfolk(98, 87, 78, 70, 64, 0, 2, 4, 6, 9); return D; }

static SlideDef slSand() {
    SlideDef D; D.name = "Sand Trap"; D.line = "Down through an old tomb: one big loop, dunes to hop over, a passage on the side, and an audience with good aim."; D.hard = "Fair"; D.color = 0xd9843b; D.level = 1;
    D.go(12, 0, .02f, 3.1f); D.go(30, 0, .30f, 3.0f); D.check(); D.nap(.65f, -.30f, .62f); D.go(44, 120, .25f, 3.0f); D.coin(.55f, -.88f); D.thrower(.85f);
    D.go(34, 0, .30f, 2.9f); D.check(); D.pad(.30f, .56f); D.loop(7, -1, 2.7f); D.coin(.36f, -.70f, .9f); D.go(24, 0, .26f, 2.9f); D.check(); D.falls(.70f, 1, .0f);
    D.dunes(4, 2.9f); D.coin(.45f, -.62f, 1.6f);
    const int a = D.go(42, 0, .26f, 2.9f); D.check(); const int b = D.go(46, -70, .25f, 2.8f); D.block(.40f, .30f, .6f); D.coin(.62f, .86f); const int c = D.go(46, 70, .25f, 2.8f); D.block(.40f, -.30f, .6f); D.coin(.62f, -.86f); const int d = D.go(34, 0, .27f, 2.9f); D.tunnels.push_back({ b, c });
    { const int r = D.road(WAY_FORK, 1.6f, { { a, .10f, BESIDE, 0 }, { a, .58f, BESIDE, 0 }, { b, .20f, 9, -.6f }, { b, .75f, 12.5f, 1.2f }, { c, .40f, 11.5f, 2.4f }, { c, .88f, 8.5f, 1.4f }, { d, .40f, BESIDE, 0 }, { d, .84f, BESIDE, 0 } }); D.coinOn(r, b, .35f, -.75f, .75f, 3); D.coinOn(r, b, .85f, .75f, .75f, 4); D.only(r, c, .60f, -.75f); }
    D.go(96, -330, .25f, 2.9f); D.check(); D.loose(.24f, 5, 0, 1); D.coin(.67f, -.90f); D.nap(.78f, .20f, .62f); D.go(20, 0, .34f, 2.9f); D.check(); D.ramp(.70f, 5.5f, -1, 1, 1.4f); D.go(8, 0, .32f, 2.9f, SL_GAP); D.go(24, 0, .28f, 2.9f); D.coin(.10f, -.60f, 2.3f);
    D.go(70, 215, .26f, 2.9f); D.check(); D.thrower(.35f); D.spill(.62f, .68f, -1, 0); const int p = D.go(34, 0, .28f, 2.0f); D.check(); D.tunnels.push_back({ p + 1, p + 2 }); D.go(44, -30, .26f, 3.8f, SL_PIPE); D.check(); D.coin(.34f, .87f, .8f); D.go(30, 0, .28f, 2.9f); D.block(.40f, .35f, .6f); D.dunes(2, 2.9f);
    D.go(44, 130, .23f, 2.9f); D.check(); D.coin(.50f, .90f); D.go(20, 0, .22f, 3.0f); D.go(28, 0, 0, 4.2f);
    { const int r2 = D.secret(1, 24, 0, 17, .02f, .90f, { { b, .724f, .8f, -.045f }, { 18, .375f, BESIDE, 0 }, { 18, .510f, BESIDE, 0 } }); D.coinOn(r2, b, .98f, 0, .75f, 4); D.coinOn(r2, 18, .10f, 0, .75f, 5); }      // from the passage on the side onto a plank that ends at a rock
    D.townsfolk(79, 70, 63, 57, 52.5f, 1, 3, 5, 7, 9); return D; }

static SlideDef slFire() {
    SlideDef D; D.name = "Hot Seat"; D.line = "Burnt rock over a glowing drop. Narrow, broken in two places, and the locals throw fire."; D.hard = "Brutal"; D.color = 0xd1443c; D.level = 5;
    D.go(12, 0, .02f, 2.7f); D.go(28, 0, .34f, 2.4f); D.check(); D.thrower(.75f); D.go(30, -120, .30f, 2.4f); D.coin(.55f, -.88f); D.go(26, 0, .32f, 1.3f); D.check(); D.go(38, 0, .38f, 2.4f); D.check(); D.pad(.45f, .70f, .6f);
    int g = D.go(52, 0, .44f, 2.4f, SL_GAP); D.isles(1.45f, { { g, .09f, 0, -.5f }, { g, .28f, 0, .4f }, { g, .39f, 1.2f, -.5f }, { g, .58f, 1.2f, .4f }, { g, .69f, -.2f, -.5f }, { g, .90f, -.2f, .4f } }); D.only(1, g, .49f, 0);
    D.go(26, 0, .30f, 2.5f); D.check(); D.falls(.75f, -1, .05f); D.twist(56, 1, 2.2f); D.coin(.50f, -.5f, .8f); D.go(26, 0, .28f, 2.4f); D.check(); D.loose(.45f, 5, -.25f, 1); D.go(58, 250, .28f, 2.2f); D.thrower(.32f); D.coin(.55f, .90f);
    // the ledge along the wall is shorter and very narrow
    const int a = D.go(42, 0, .28f, 2.4f); D.check(); const int b = D.go(38, 65, .28f, 2.2f); D.block(.50f, .1f, .5f); D.coin(.60f, -.85f); const int c = D.go(38, -65, .28f, 2.2f); D.block(.42f, -.3f, .45f); D.coin(.60f, .85f); const int d = D.go(34, 0, .30f, 2.4f); D.tunnels.push_back({ b, c });
    { const int r = D.road(WAY_FORK, .95f, { { a, .10f, BESIDE, 0 }, { a, .60f, BESIDE, 0 }, { b, .22f, 8.5f, 1.6f }, { b, .80f, 11.5f, 3.0f }, { c, .45f, 10, 2.8f }, { d, .06f, 6, .9f }, { d, .42f, BESIDE, 0 }, { d, .84f, BESIDE, 0 } }); D.coinOn(r, b, .42f, 0, .75f, 4); D.coinOn(r, b, .95f, 0, .75f, 5); D.only(r, c, .62f, 0); }
    D.go(40, 0, .30f, 2.3f); D.check(); D.block(.25f, -.4f, .42f); D.nap(.52f, .42f, .55f); D.block(.79f, -.4f, .42f); D.go(34, 0, .38f, 2.3f); D.check(); D.pad(.30f, .55f, .6f); D.ramp(.835f, 5.5f, -1, 1, .6f);
    g = D.go(24, 0, .40f, 2.3f, SL_GAP); D.isles(1.1f, { { g, .28f, -1.3f, -.4f }, { g, .68f, -1.3f, .6f } }); D.only((int)D.roads.size() - 1, g, .5f, .2f);
    D.go(24, 0, .32f, 2.4f); D.check(); D.go(60, -260, .30f, 2.2f); D.thrower(.25f); D.coin(.52f, -.90f); D.go(24, 0, .32f, 1.3f); D.check();
    D.go(34, 0, .34f, 2.4f); D.check(); D.pad(.22f, .50f); D.loop(6.5f, 1, 2.3f); D.coin(.60f, -.64f, .9f); D.go(26, 0, .28f, 2.4f); D.check(); D.falls(.48f, -1, .05f); D.go(78, 300, .28f, 2.2f); D.spill(.25f, .30f, -1, 0); D.block(.50f, -.25f, .42f); D.thrower(.78f); D.go(30, 0, .32f, 1.4f); D.check(); D.dunes(2, 2.3f, .04f, .54f); D.go(24, 0, .38f, 2.3f); D.check(); D.ramp(.73f, 5.5f, -1, 1, 1.4f); D.go(9, 0, .36f, 2.3f, SL_GAP); D.go(28, 0, .30f, 2.3f); D.loose(.60f, 5, -1, .25f);
    D.go(56, -150, .28f, 2.2f); D.check(); D.nap(.50f, .25f, .55f); D.go(30, 0, .34f, 1.3f); D.go(62, 200, .28f, 2.2f); D.check(); D.thrower(.35f); D.falls(.75f, 1, .0f); D.go(28, 0, .32f, 2.3f); D.block(.35f, .4f, .42f); D.block(.75f, -.4f, .42f); D.go(22, 0, .26f, 2.5f); D.go(30, 0, 0, 4.0f); D.secret(0, 14, 14.5f, 0, 3.0f, 1.9f, { { 32, .357f, 0, 0 }, { 35, .34f, -BESIDE, 0 }, { 35, .82f, -BESIDE, 0 } }, 1.7f); /* straight on where the course turns left */ D.townsfolk(108, 95, 85, 77, 70, 0, 1, 3, 6, 8); return D; }

static SlideDef slReef() {
    SlideDef D; D.name = "Soggy Bottom"; D.line = "Under water, but only just. A corkscrew, a loop and two coral pipes with coins up on their sides."; D.hard = "Lively"; D.color = 0xc9588f; D.level = 3;
    D.go(12, 0, .02f, 3.0f); D.go(28, 0, .32f, 2.8f); D.check(); D.nap(.65f, .30f, .60f); D.go(60, 200, .27f, 2.7f); D.loose(.25f, 5, -1, 0); D.coin(.55f, .90f); D.go(28, 0, .28f, 2.7f); D.check(); D.twist(56, -1, 2.4f); D.coin(.50f, .55f, .8f);
    D.go(24, 0, .28f, 2.8f); D.check(); D.falls(.70f, 1, .0f); D.go(50, -40, .27f, 3.7f, SL_PIPE); D.coin(.30f, .87f, .8f);
    const int a = D.go(42, 0, .27f, 2.8f); D.check(); D.thrower(.70f); const int b = D.go(56, 100, .26f, 2.6f); D.block(.34f, -.35f, .55f); D.block(.60f, .35f, .55f); D.coin(.62f, -.80f); const int c = D.go(40, 0, .27f, 2.7f);
    { const int r = D.road(WAY_FORK, 1.3f, { { a, .10f, -BESIDE, 0 }, { a, .60f, -BESIDE, 0 }, { b, .22f, -8.5f, 1.2f }, { b, .55f, -10.5f, 2.6f }, { b, .88f, -8, 1.8f }, { c, .42f, -BESIDE, 0 }, { c, .84f, -BESIDE, 0 } }); D.coinOn(r, b, .40f, .6f, .75f, 3); D.only(r, b, .78f, .6f); }
    D.go(24, 0, .36f, 2.7f); D.check(); D.pad(.15f, .45f); D.ramp(.76f, 5.5f, -1, 1, .6f); const int g = D.go(24, 0, .40f, 2.7f, SL_GAP); D.isles(1.6f, { { g, .27f, 1.0f, -.4f }, { g, .70f, 1.0f, .6f } }); D.only(1, g, .5f, .3f);
    D.go(32, 0, .30f, 2.7f); D.check(); D.loop(6.2f, 1, 2.4f); D.coin(.62f, .66f, .9f); D.go(24, 0, .26f, 2.7f); D.check(); D.go(80, -290, .27f, 2.6f); D.spill(.25f, .31f, 0, 1); D.coin(.55f, -.90f); D.nap(.80f, .20f, .60f);
    D.go(30, 0, .28f, 1.5f); D.check(); D.dunes(2, 2.7f); D.go(70, 245, .26f, 2.7f); D.check(); D.thrower(.25f); D.block(.45f, .25f, .55f);
    D.go(38, 0, .36f, 2.7f); D.check(); D.pad(.45f, .68f, .6f); { const int g2 = D.go(35, 0, .42f, 2.7f, SL_GAP); D.isles(1.8f, { { g2, .10f, -.3f, -.5f }, { g2, .42f, -.3f, .4f }, { g2, .56f, .6f, -.5f }, { g2, .88f, .6f, .4f } }); }
    D.go(28, 0, .30f, 2.7f); D.check(); D.falls(.70f, -1, .0f); D.go(54, 40, .27f, 3.7f, SL_PIPE); D.coin(.60f, -.87f, .8f); D.go(24, 0, .28f, 2.7f); D.check(); D.loose(.40f, 5, -.25f, 1); D.go(60, -170, .25f, 2.7f); D.coin(.55f, -.90f); D.nap(.80f, .10f, .60f);
    { const int r = D.secret(1, -24, 0, 17, .02f, .80f, { { b, .733f, -.65f, -.045f }, { 10, .25f, -BESIDE, 0 }, { 10, .792f, -BESIDE, 0 } }); D.coinOn(r, c, .30f, 0, .75f, 4); }      // from the branch onto a narrower one
    D.go(20, 0, .22f, 2.9f); D.go(28, 0, 0, 4.0f); D.townsfolk(92, 82, 73, 66, 61, 1, 3, 5, 7, 9); return D; }

static SlideDef slJungle() {
    SlideDef D; D.name = "Vine Line"; D.line = "Round the trunk of the oldest tree there is, up through the leaves, and under fire from the monkeys."; D.hard = "Wild"; D.color = 0x2f9d5c; D.level = 2;
    D.go(12, 0, .02f, 3.1f); D.go(30, 0, .30f, 2.9f); D.check(); D.thrower(.70f); D.go(52, -150, .26f, 2.8f); D.coin(.55f, -.88f);
    D.go(26, 0, .32f, 2.8f); D.check(); D.ramp(.74f, 5.5f, -1, 1, 1.4f); D.go(8, 0, .32f, 2.8f, SL_GAP); D.go(30, 0, .28f, 2.8f); D.coin(.10f, .60f, 2.3f); D.nap(.75f, -.25f, .62f);
    D.coil = D.go(122, 440, .27f, 2.8f); D.check(); D.thrower(.16f); D.coin(.30f, .90f); D.loose(.50f, 5, -1, 0); D.coin(.74f, .90f); D.thrower(.90f);
    D.go(28, 0, .28f, 2.7f); D.check(); D.falls(.70f, 1, .0f); D.go(36, 0, .28f, 1.4f);
    // up through the leaves: a branch, high and narrow
    const int a = D.go(42, 0, .27f, 2.8f); D.check(); const int b = D.go(48, 60, .26f, 2.7f); D.block(.35f, -.3f, .5f); D.coin(.62f, .85f); const int c = D.go(48, -60, .26f, 2.7f); D.nap(.40f, .3f, .60f); D.coin(.62f, -.85f); const int d = D.go(36, 0, .27f, 2.8f);
    { const int r = D.road(WAY_FORK, 1.2f, { { a, .10f, -BESIDE, 0 }, { a, .60f, -BESIDE, 0 }, { b, .22f, -9, 1.4f }, { b, .75f, -11.5f, 3.6f }, { c, .45f, -10, 3.2f }, { d, .05f, -6.2f, .9f }, { d, .40f, -BESIDE, 0 }, { d, .84f, -BESIDE, 0 } }); D.coinOn(r, b, .40f, 0, .75f, 4); D.coinOn(r, b, .95f, 0, .75f, 5); D.only(r, c, .60f, 0); }
    D.go(40, 0, .36f, 2.8f); D.check(); D.pad(.45f, .68f, .6f); { const int g = D.go(35, 0, .42f, 2.8f, SL_GAP); D.isles(1.65f, { { g, .14f, .7f, -.5f }, { g, .42f, .7f, .4f }, { g, .57f, -.7f, -.5f }, { g, .86f, -.7f, .4f } }); }
    D.go(28, 0, .30f, 2.8f); D.check(); D.falls(.70f, -1, .0f); D.go(64, -230, .27f, 2.7f); D.spill(.28f, .34f, 0, 1); D.coin(.55f, -.90f); D.thrower(.85f); D.go(34, 0, .30f, 2.8f); D.check(); D.pad(.22f, .50f); D.loop(6.5f, -1, 2.6f); D.coin(.50f, .62f, .9f); D.go(26, 0, .26f, 2.8f); D.check(); D.loose(.45f, 5, -.25f, 1);
    const int p = D.go(46, 30, .26f, 3.7f, SL_PIPE); D.tunnels.push_back({ p, p }); D.coin(.55f, -.87f, .8f); D.go(44, 130, .25f, 2.8f); D.check(); D.thrower(.45f); D.go(20, 0, .22f, 2.9f); D.go(28, 0, 0, 4.2f); D.secret(2, 45, 12, 0, 2.6f, 1.8f, { { 14, .286f, 0, 0 }, { 16, .25f, BESIDE, 0 }, { 16, .453f, BESIDE, 0 } }, 1.7f); /* off the side of the first floating trunk */ D.townsfolk(82, 72, 65, 58.5f, 53.5f, 1, 3, 5, 7, 9); return D; }

static const SlideDef& slideDef(int k) { static const SlideDef D[SLIDES] = { slLumber(), slBog(), slIce(), slSand(), slFire(), slReef(), slJungle() }; return D[k]; }
