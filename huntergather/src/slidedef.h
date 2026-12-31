// slidedef.h - how the sliding feels, and the six courses. Everything to tune about the slides is in this file.
// A course is written down from top to bottom: go() adds a piece, and what follows it (ramps, coins, things in the way) stands on that piece.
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
    float bounce = 0.30f;        // off the rims
    float pad = 20, padTop = 29;        // what a boost pad adds, and up to which speed
    float loopPull = 0.35f, loopLeast = 12, loopSide = 7.5f;      // upside down: how much of gravity is left, the least speed, and how fast one moves sideways
    float topPush = 0.45f, topGrip = 0.16f, topDrag = 0.07f;      // what the last level of the skill adds or takes away
};
static SlideFeel SL;
static constexpr float SL_STEP = 0.5f /* between two points of the curve */, SL_BODY = 0.38f, SL_RIM = 0.75f /* flying higher than this one goes over the rim */, SL_CUT = 45 /* further ahead than this one may not land */, SL_REACH = 1.15f /* a coin this near is taken */, SL_START = 5.4f /* where one begins */;

// ------------------------------------------------------------------ what a course is made of
enum { RIM_L = 1, RIM_R = 2, RIM_LR = 3, SL_GAP = 4 /* nothing there */, SL_LOOP = 8 /* over the top and round */, SL_TWIST = 16 /* a corkscrew */, SL_PIPE = 32 /* with high walls */ };
struct SlPiece { float len, turn /* degrees, to the right */, drop /* down per meter ahead */, hw /* half as wide */; int f; };
// where something is: the piece, how far along it (0 to 1), and across, from -1 the left edge to 1 the right one. on: 0 the course, 1 + n the road n
struct SlRamp { int p; float at, len, u0, u1, h; int on; }; struct SlBlock { int p; float at, u, r; }; struct SlMud { int p; float a, b, u0, u1; };
struct SlCoin { int p; float at, u, h; int on, slot; };      // coins with the same slot on two ways count as one, so every way has as many to offer
// a second way: a chain of places, each so many meters beside the middle of the course and so many above it
static constexpr float BESIDE = 100;      // edge to edge with the course, -BESIDE on the left
struct SlVia { int p; float at, u, h; }; enum { WAY_FORK, WAY_ISLE /* something to land on in a gap */, WAY_SECRET /* straight ahead through a wall, with a star at its end */ };
struct SlRoad { int kind; float hw; int rims; std::vector<SlVia> v; }; struct SlTunnel { int from, to; };
struct SlideDef {
    const char *name = "", *line = "", *hard = ""; u32 color = 0; int level = 0 /* 0 easy to 5 */; std::vector<SlPiece> way; std::vector<SlRamp> ramps; std::vector<SlBlock> blocks; std::vector<SlMud> mud, pads; std::vector<SlRoad> roads; std::vector<SlCoin> coins; std::vector<SlTunnel> tunnels; std::vector<int> checks; /* pieces at the start of which one goes on after a fall */ float rival[5] = {}; int rivalCoins[5] = {}; int slots = 0;
    int last() const { return (int)way.size() - 1; }
    int go(float len, float turn, float drop, float hw, int f = RIM_LR) { way.push_back({ len, turn, drop, hw, f }); return last(); }
    int loop(float r, int side, float hw) { return go(2 * PI * r, (float)side, 0, hw, RIM_LR | SL_LOOP); }      // comes out beside where it went in
    int twist(float len, int side, float hw) { return go(len, (float)side, 0.12f, hw, RIM_LR | SL_TWIST); }
    void check() { checks.push_back(last()); }
    void ramp(float at, float len, float u0, float u1, float h, int on = 0) { ramps.push_back({ last(), at, len, u0, u1, h, on }); }
    void block(float at, float u, float r) { blocks.push_back({ last(), at, u, r }); }
    void coin(float at, float u, float h = 0.75f) { coins.push_back({ last(), at, u, h, 0, slots++ }); }
    void coinOn(int road, int p, float at, float u, float h, int slot) { coins.push_back({ p, at, u, h, 1 + road, slot }); }
    int road(int kind, float hw, int rims, std::vector<SlVia> v) { roads.push_back({ kind, hw, rims, v }); return (int)roads.size() - 1; }
    void isles(float hw, std::vector<SlVia> v) { for (size_t i = 0; i + 1 < v.size(); i += 2) road(WAY_ISLE, hw, 0, { v[i], v[i + 1] }); }
    void townsfolk(float a, float b, float c, float d, float e, int ca, int cb, int cc, int cd, int ce) { const float t[5] = { a, b, c, d, e }; const int n[5] = { ca, cb, cc, cd, ce }; for (int i = 0; i < 5; i++) { rival[i] = t[i]; rivalCoins[i] = n[i]; } }
};
static const int SLIDES = 6, SL_COINS = 10, SL_RIVALS = 5; static const char* SL_RIVAL[SL_RIVALS] = { "Marlo", "Zara", "Tomas", "Inga", "Rocco" };
static const int SL_ORDER[SLIDES] = { 0, 3, 1, 5, 2, 4 };      // from easy to hard, as they stand in the menu. The numbers themselves are in the saves
enum { SL_WOOD, SL_BOG, SL_ICE, SL_SAND, SL_FIRE, SL_REEF };

// ------------------------------------------------------------------ the courses
static SlideDef slLumber() {
    SlideDef D; D.name = "Lumber Run"; D.line = "Polished boards on tall stilts, with a rail almost all the way and one loop near the end."; D.hard = "Easy"; D.color = 0xe0a42c; D.level = 0;
    D.go(12, 0, .02f, 3.2f); D.go(34, 0, .30f, 3.2f); D.check(); D.go(40, 80, .24f, 3.2f);
    D.go(30, 0, .28f, 3.2f); D.check(); D.ramp(.35f, 5, -.45f, .45f, 1.2f); D.coin(.80f, 0, 2.6f);
    D.go(50, -150, .22f, 3.4f); D.go(22, 0, .30f, 3.2f); D.check();
    D.go(34, 95, .22f, 3.0f, RIM_L); D.coin(.50f, .88f);
    D.go(62, 0, .30f, 3.2f); D.check(); D.ramp(.08f, 5, -1, -.30f, 1.3f); D.ramp(.66f, 5, .30f, 1, 1.3f); D.coin(.285f, -.72f, 2.5f); D.coin(.865f, .72f, 2.5f);
    D.go(88, 310, .25f, 3.2f); D.coin(.55f, -.90f, .95f);
    const int l = D.go(54, 0, .22f, 2.6f); D.check(); D.coin(.58f, -.75f); { const int r = D.road(WAY_FORK, 1.05f, 0, { { l, .03f, BESIDE, 0 }, { l, .25f, BESIDE, 0 }, { l, .46f, BESIDE, 1.5f }, { l, .70f, BESIDE, 1.5f }, { l, .97f, .4f, .12f } }); D.coinOn(r, l, .58f, 0, .75f, 5); }
    D.go(30, -90, .22f, 3.0f); D.go(30, 90, .22f, 3.0f); D.block(.45f, .15f, .55f); D.coin(.62f, .15f);
    D.go(20, 0, .34f, 3.2f); D.check(); D.ramp(.70f, 5.5f, -1, 1, 1.4f); D.go(7, 0, .32f, 3.2f, RIM_LR | SL_GAP); D.go(20, 0, .28f, 3.2f); D.coin(.12f, .55f, 2.2f);
    D.go(46, -165, .22f, 3.2f); D.go(26, 0, .26f, 3.0f); D.check(); D.pads.push_back({ D.last(), .30f, .62f, -.5f, .5f }); D.loop(6.5f, 1, 2.6f); D.coin(.50f, .62f, .9f);
    for (int i = 0; i < 2; i++) { D.go(9, 0, .06f, 3.0f); D.go(9, 0, .52f, 3.0f); } D.coin(.55f, -.7f, 1.5f); D.go(28, 0, 0, 4.2f); D.townsfolk(62, 55, 49.5f, 44.5f, 40.5f, 2, 4, 5, 7, 9); return D; }

static SlideDef slBog() {
    SlideDef D; D.name = "The Bog Gut"; D.line = "Wet, narrow, and somebody left the stumps in. An old root leads across for those who can balance."; D.hard = "Tricky"; D.color = 0x4fb06a; D.level = 2;
    D.go(12, 0, .02f, 3.0f); D.go(26, 0, .30f, 2.8f); D.check(); const int t = D.go(34, -110, .26f, 2.7f); D.tunnels.push_back({ t, t + 1 });
    D.go(26, 0, .28f, 2.7f); D.check(); D.block(.50f, 0, .5f); D.coin(.56f, .84f); D.go(36, 130, .25f, 2.7f, RIM_L); D.coin(.52f, .90f);
    D.go(20, 0, .34f, 2.7f); D.check(); D.ramp(.68f, 5.5f, -1, 1, 1.4f); D.go(7, 0, .32f, 2.7f, RIM_LR | SL_GAP); D.go(26, 0, .28f, 2.7f); D.coin(.10f, .60f, 2.4f);
    D.go(60, -230, .26f, 2.6f, RIM_R); D.coin(.42f, -.88f);
    // the root: high, narrow, no rim. The course below it winds between stumps
    const int a = D.go(34, 0, .26f, 2.7f); D.check(); const int b = D.go(38, 55, .25f, 2.6f); D.block(.45f, -.15f, .5f); D.coin(.58f, -.85f); const int c = D.go(38, -55, .25f, 2.6f); D.block(.45f, .2f, .5f); D.coin(.58f, .85f); const int d = D.go(30, 0, .27f, 2.8f);
    { const int r = D.road(WAY_FORK, 1.25f, 0, { { a, .15f, -BESIDE, 0 }, { a, .42f, -BESIDE, 0 }, { b, .15f, -7.5f, 1.8f }, { b, .75f, -10, 3.4f }, { c, .45f, -9, 3.0f }, { d, .10f, -5.5f, .8f }, { d, .48f, -.6f, .14f }, { d, .82f, 0, .12f } }); D.coinOn(r, b, .55f, 0, .75f, 4); D.coinOn(r, c, .50f, 0, .75f, 5); }
    const int s = D.go(42, 0, .30f, 2.6f); D.check(); D.tunnels.push_back({ s, s }); for (float q : { 0.0f, 1.0f, 2.0f }) D.block(.25f + .27f * q, q == 1 ? .42f : -.40f, .5f); D.coin(.60f, .52f);
    D.go(72, 280, .27f, 2.6f, RIM_L); D.mud.push_back({ D.last(), .2f, .32f, -1, .1f }); D.coin(.62f, .90f);
    D.go(14, 0, .28f, 2.8f); D.check(); D.go(46, 25, .26f, 3.6f, RIM_LR | SL_PIPE); D.coin(.30f, -.86f, .8f); D.coin(.74f, .86f, .8f); D.go(24, -20, .24f, 1.5f, 0);
    D.go(38, -120, .25f, 2.6f, RIM_R); D.check(); D.go(24, 0, .22f, 2.8f); D.block(.4f, 0, .5f); D.go(28, 0, 0, 4.0f); D.townsfolk(60, 53, 47, 42.5f, 38.8f, 1, 3, 5, 7, 9); return D; }

static SlideDef slIce() {
    SlideDef D; D.name = "Cold Shoulder"; D.line = "Bare ice, hardly a rim, floes to land on, and a wall that sounds hollow."; D.hard = "Mean"; D.color = 0x3fa9dc; D.level = 4;
    D.go(12, 0, .02f, 2.8f); D.go(28, 0, .36f, 2.5f); D.check(); D.go(28, 110, .30f, 2.4f, RIM_L); D.go(24, 0, .34f, 1.7f, 0); D.check(); D.coin(.5f, -.80f);
    D.go(28, -130, .30f, 2.4f, RIM_R); D.go(20, 0, .40f, 2.3f); D.check(); D.ramp(.70f, 5.5f, -1, 1, 1.4f); D.go(8, 0, .36f, 2.3f, RIM_LR | SL_GAP); D.go(26, 0, .30f, 2.3f); D.coin(.12f, -.60f, 2.4f);
    D.go(70, 320, .30f, 2.3f, RIM_L); D.check(); D.coin(.45f, .90f);
    // straight on after the loop: a ramp, and a wall of thin ice
    const int t = D.go(44, 0, .32f, 2.5f); D.check(); D.block(.20f, -.35f, .45f); D.block(.42f, .40f, .45f); D.coin(.44f, .92f); D.ramp(.80f, 6, .02f, 1, 2.0f); const int u = D.go(26, -120, .28f, 2.4f); D.tunnels.push_back({ t, u }); D.coin(.55f, -.86f); D.go(26, 120, .28f, 2.3f, RIM_L); D.coin(.5f, .90f);
    D.go(36, 0, .30f, 1.4f, 0); D.check(); D.coin(.5f, 0); const int e = D.go(40, 0, .36f, 2.4f); D.check(); D.pads.push_back({ e, .50f, .72f, -.6f, .6f }); 
    { const int r = D.road(WAY_SECRET, 1.9f, RIM_LR, { { t, .95f, .9f, .9f }, { e, .04f, BESIDE, .1f }, { e, .28f, .5f, .14f }, { e, .46f, 0, .12f } }); D.coinOn(r, u, .85f, .6f, .75f, 4); D.coinOn(r, u + 1, .85f, -.7f, .75f, 5); D.coinOn(r, u + 2, .18f, .7f, .75f, 6); }
    const int g = D.go(35, 0, .42f, 2.3f, SL_GAP); D.isles(1.5f, { { g, .14f, -.7f, -.5f }, { g, .42f, -.7f, .4f }, { g, .57f, .9f, -.5f }, { g, .86f, .9f, .4f } }); D.coinOn(2, g, .72f, 0, .75f, D.slots++);
    D.go(26, 0, .32f, 2.5f); D.check(); D.go(66, -290, .30f, 2.2f, RIM_R); D.coin(.60f, -.90f); D.go(22, 0, .38f, 1.7f, 0); D.check(); D.go(9, 0, .10f, 2.0f, 0); D.go(9, 0, .55f, 2.0f, 0); D.coin(.35f, .5f, 1.7f);
    D.go(32, 140, .28f, 2.3f, RIM_L); D.check(); D.go(22, 0, .26f, 2.4f); D.block(.4f, 0, .45f); D.go(30, 0, 0, 4.0f); D.townsfolk(62, 54, 47, 41, 35.8f, 0, 2, 4, 6, 9); return D; }

static SlideDef slSand() {
    SlideDef D; D.name = "Sand Trap"; D.line = "Down through an old tomb: one big loop, dunes to hop over and a passage on the side."; D.hard = "Fair"; D.color = 0xd9843b; D.level = 1;
    D.go(12, 0, .02f, 3.1f); D.go(30, 0, .30f, 3.0f); D.check(); D.go(44, 120, .25f, 3.0f); D.coin(.55f, -.88f);
    D.go(28, 0, .30f, 2.9f); D.check(); D.pads.push_back({ D.last(), .40f, .70f, -.5f, .5f }); D.loop(7, -1, 2.7f); D.coin(.36f, -.70f, .9f); D.go(18, 0, .24f, 2.9f); D.check();
    // over the dunes: every crest throws one up a little
    for (int i = 0; i < 4; i++) { D.go(9, 0, .02f, 2.9f); D.go(9, 0, .54f, 2.9f); if (i == 1) D.coin(.45f, .62f, 1.6f); if (i == 3) D.coin(.45f, -.62f, 1.6f); }
    const int a = D.go(34, 0, .26f, 2.9f); D.check(); const int b = D.go(44, -70, .25f, 2.8f); D.block(.40f, .30f, .6f); D.coin(.62f, .86f); const int c = D.go(44, 70, .25f, 2.8f); D.block(.40f, -.30f, .6f); D.coin(.62f, -.86f); const int d = D.go(30, 0, .27f, 2.9f); D.tunnels.push_back({ b, c });
    { const int r = D.road(WAY_FORK, 1.6f, RIM_LR, { { a, .12f, BESIDE, 0 }, { a, .42f, BESIDE, 0 }, { b, .12f, 9, -.6f }, { b, .75f, 12.5f, 1.2f }, { c, .40f, 11.5f, 2.4f }, { c, .90f, 8.5f, 1.6f }, { d, .48f, .6f, .14f }, { d, .85f, 0, .12f } }); D.coinOn(r, b, .60f, -.75f, .75f, 4); D.coinOn(r, c, .60f, .75f, .75f, 5); }
    D.go(96, -330, .25f, 2.9f, RIM_R); D.check(); D.coin(.52f, -.90f); D.go(20, 0, .34f, 2.9f); D.check(); D.ramp(.70f, 5.5f, -1, 1, 1.4f); D.go(8, 0, .32f, 2.9f, RIM_LR | SL_GAP); D.go(24, 0, .28f, 2.9f); D.coin(.10f, -.60f, 2.3f);
    D.go(44, -30, .26f, 3.8f, RIM_LR | SL_PIPE); D.check(); D.coin(.34f, .87f, .8f); D.go(40, 130, .23f, 2.9f, RIM_L); D.check(); D.coin(.50f, .90f); D.go(20, 0, .22f, 3.0f); D.go(28, 0, 0, 4.2f); D.townsfolk(60, 53, 47.5f, 42.8f, 39.2f, 1, 3, 5, 7, 9); return D; }

static SlideDef slFire() {
    SlideDef D; D.name = "Hot Seat"; D.line = "Burnt rock over a glowing drop. Narrow, broken in two places, and it turns one upside down."; D.hard = "Brutal"; D.color = 0xd1443c; D.level = 5;
    D.go(12, 0, .02f, 2.7f); D.go(28, 0, .34f, 2.4f); D.check(); D.go(30, -120, .30f, 2.4f, RIM_R); D.coin(.55f, -.88f); D.go(26, 0, .32f, 1.3f, 0); D.check(); D.go(38, 0, .38f, 2.4f); D.check(); D.pads.push_back({ D.last(), .45f, .70f, -.6f, .6f });
    int g = D.go(52, 0, .44f, 2.4f, SL_GAP); D.isles(1.45f, { { g, .09f, 0, -.5f }, { g, .28f, 0, .4f }, { g, .39f, 1.2f, -.5f }, { g, .58f, 1.2f, .4f }, { g, .69f, -.2f, -.5f }, { g, .90f, -.2f, .4f } }); D.coinOn(1, g, .49f, 0, .75f, D.slots++);
    D.go(26, 0, .30f, 2.5f); D.check(); D.twist(46, 1, 2.2f); D.coin(.50f, -.5f, .8f); D.go(18, 0, .28f, 2.4f); D.check(); D.go(58, 250, .28f, 2.2f, RIM_L); D.coin(.55f, .90f);
    // the ledge along the wall is shorter and has nothing to hold on to
    const int a = D.go(32, 0, .28f, 2.4f); D.check(); const int b = D.go(36, 65, .28f, 2.2f); D.block(.50f, .1f, .5f); D.coin(.60f, -.85f); const int c = D.go(36, -65, .28f, 2.2f); D.block(.42f, -.3f, .45f); D.coin(.60f, .85f); const int d = D.go(30, 0, .30f, 2.4f); D.tunnels.push_back({ b, c });
    { const int r = D.road(WAY_FORK, .95f, 0, { { a, .10f, BESIDE, 0 }, { a, .45f, BESIDE, 0 }, { b, .12f, 8.5f, 1.6f }, { b, .80f, 11.5f, 3.0f }, { c, .45f, 10, 2.8f }, { d, .10f, 6, 1.0f }, { d, .50f, .5f, .14f }, { d, .85f, 0, .12f } }); D.coinOn(r, b, .60f, 0, .75f, 4); D.coinOn(r, c, .55f, 0, .75f, 5); }
    D.go(40, 0, .30f, 2.3f, 0); D.check(); D.block(.25f, -.4f, .42f); D.block(.52f, .42f, .42f); D.block(.79f, -.4f, .42f); D.coin(.55f, -.72f); D.go(34, 0, .38f, 2.3f); D.check(); D.pads.push_back({ D.last(), .30f, .55f, -.6f, .6f }); D.ramp(.835f, 5.5f, -1, 1, .6f);
    g = D.go(24, 0, .40f, 2.3f, SL_GAP); D.isles(1.1f, { { g, .28f, -1.3f, -.4f }, { g, .68f, -1.3f, .6f } }); D.coinOn(D.roads.size() - 1, g, .5f, .2f, .75f, D.slots++);
    D.go(24, 0, .32f, 2.4f); D.check(); D.go(60, -260, .30f, 2.2f, RIM_R); D.coin(.52f, -.90f); D.go(24, 0, .32f, 1.3f, 0); D.check(); D.coin(.45f, .3f); D.go(20, 0, .26f, 2.5f); D.go(30, 0, 0, 4.0f); D.townsfolk(64, 56, 49.5f, 44, 39, 0, 1, 3, 6, 8); return D; }

static SlideDef slReef() {
    SlideDef D; D.name = "Soggy Bottom"; D.line = "Under water, but only just. A corkscrew, a loop and a coral pipe with coins up on its walls."; D.hard = "Lively"; D.color = 0xc9588f; D.level = 3;
    D.go(12, 0, .02f, 3.0f); D.go(28, 0, .32f, 2.8f); D.check(); D.go(60, 200, .27f, 2.7f, RIM_L); D.coin(.55f, .90f); D.go(24, 0, .28f, 2.7f); D.check(); D.twist(46, -1, 2.4f); D.coin(.50f, .55f, .8f);
    D.go(18, 0, .28f, 2.8f); D.check(); D.go(50, -40, .27f, 3.7f, RIM_LR | SL_PIPE); D.coin(.30f, .87f, .8f); D.coin(.72f, -.87f, .8f);
    const int a = D.go(34, 0, .27f, 2.8f); D.check(); const int b = D.go(56, 100, .26f, 2.6f); D.block(.34f, -.35f, .55f); D.block(.60f, .35f, .55f); D.coin(.62f, -.80f); const int c = D.go(30, 0, .27f, 2.7f);
    { const int r = D.road(WAY_FORK, 1.3f, RIM_L, { { a, .10f, -BESIDE, 0 }, { a, .42f, -BESIDE, 0 }, { b, .18f, -8.5f, 1.2f }, { b, .55f, -10.5f, 2.6f }, { b, .88f, -8.5f, 2.0f }, { c, .45f, -.6f, .14f }, { c, .82f, 0, .12f } }); D.coinOn(r, b, .60f, .6f, .75f, 4); }
    D.go(24, 0, .36f, 2.7f); D.check(); D.pads.push_back({ D.last(), .15f, .45f, -.5f, .5f }); D.ramp(.76f, 5.5f, -1, 1, .6f); const int g = D.go(24, 0, .40f, 2.7f, SL_GAP); D.isles(1.6f, { { g, .27f, 1.0f, -.4f }, { g, .70f, 1.0f, .6f } }); D.coinOn(1, g, .5f, .3f, .75f, D.slots++);
    D.go(26, 0, .30f, 2.7f); D.check(); D.loop(6, 1, 2.4f); D.coin(.62f, .66f, .9f); D.go(16, 0, .26f, 2.7f); D.check(); D.go(80, -290, .27f, 2.6f, RIM_R); D.coin(.55f, -.90f);
    D.go(30, 0, .28f, 1.5f, RIM_L); D.check(); D.coin(.5f, .75f); for (int i = 0; i < 2; i++) { D.go(9, 0, .02f, 2.7f); D.go(9, 0, .54f, 2.7f); } D.coin(.45f, .6f, 1.6f); D.go(40, 120, .24f, 2.7f, RIM_L); D.check(); D.go(20, 0, .22f, 2.9f); D.go(28, 0, 0, 4.0f); D.townsfolk(63, 55.5f, 50, 45.8f, 42, 1, 3, 5, 7, 9); return D; }

static const SlideDef& slideDef(int k) { static const SlideDef D[SLIDES] = { slLumber(), slBog(), slIce(), slSand(), slFire(), slReef() }; return D[k]; }
