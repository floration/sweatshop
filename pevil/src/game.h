// game.h - all of the game's state in one place.
#pragma once
#include "font.h"
#include "audio.h"

static const int TN = 257;                 // terrain vertices per side
static const float TS = 2.0f;              // metres between them
static const float HALF = (TN - 1) * TS * 0.5f;   // the map runs -HALF..HALF
static const float EDGE = HALF - 22;       // how far anything may walk
static const int CN = 128;                 // corruption cells per side
static const float CS = HALF * 2 / CN;     // metres per corruption cell
static const float CELL = 0.85f;           // one block of the abomination

// ---------------------------------------------------------------- the abomination's parts
enum PartT { P_CORE, P_BONE, P_MUSCLE, P_LIGAMENT, P_GUT, P_LEG, P_CLAW, P_JAW, P_TENTACLE, P_HORN, P_SPINE, P_EYE, P_COUNT };
struct PartInfo { const char* name; const char* desc; int cost; float hp, mass; bool block; vec3 col; };
static const PartInfo PI_[P_COUNT] = {
    { "HEART",    "THE CORE. IF IT BURSTS, IT ALL DIES.",               0, 90, 2.0f, true,  { .62f, .08f, .1f } },
    { "BONE",     "HARD BLOCK. TAKES LESS DAMAGE.",                     2, 60, 1.2f, true,  { .88f, .83f, .7f } },
    { "MUSCLE",   "BLOCK. MORE POWER: FASTER LEGS, FASTER STRIKES.",    3, 35, 1.0f, true,  { .72f, .16f, .14f } },
    { "LIGAMENT", "CHEAP LIGHT BLOCK. FRAGILE.",                        1, 15, 0.3f, true,  { .9f, .75f, .72f } },
    { "GUT SACK", "BLOCK. CARRIES 6 MORE SKULLS.",                      4, 30, 1.0f, true,  { .8f, .66f, .35f } },
    { "LEG",      "WALKS. MORE LEGS, STEADIER AND FASTER.",             4, 30, 0.8f, false, { .55f, .14f, .16f } },
    { "CLAW",     "QUICK SLASHES, MEDIUM REACH.",                       5, 30, 0.7f, false, { .85f, .8f, .7f } },
    { "JAW",      "SLOW BITE. HUGE DAMAGE. EATING HEALS.",              6, 35, 0.9f, false, { .6f, .12f, .15f } },
    { "TENTACLE", "LONG WHIPPING REACH.",                               6, 25, 0.8f, false, { .5f, .2f, .4f } },
    { "HORN",     "GORES AND SMASHES WHEN YOU LUNGE.",                  3, 40, 0.6f, false, { .9f, .86f, .75f } },
    { "SPINES",   "HURTS ANYTHING THAT GETS CLOSE.",                    4, 25, 0.5f, false, { .25f, .15f, .15f } },
    { "EYE",      "WATCHES. EACH EYE: +10% DAMAGE.",                    2, 10, 0.2f, false, { .95f, .92f, .85f } },
};
static const int NPAINT = 9;
static const vec3 PAINT[NPAINT] = { {1,1,1}, {.75f,.12f,.1f}, {.92f,.8f,.72f}, {.42f,.16f,.48f}, {.42f,.55f,.18f}, {.13f,.1f,.1f}, {.9f,.72f,.18f}, {.22f,.3f,.65f}, {.95f,.4f,.55f} };
static const char* PAINTN[NPAINT] = { "NATURAL", "RAW", "PALE", "BRUISE", "ROT", "CHAR", "BILE", "VEIN", "PINK" };
static const int DIRS[6][3] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
static inline vec3 dirV(int d) { return V((float)DIRS[d][0], (float)DIRS[d][1], (float)DIRS[d][2]); }

struct BPart { int t, x, y, z, dir, paint; };
struct LivePart {
    float hp, maxHp, hurt, cd, anim, phase; bool alive;
    vec3 foot, from, to; float stepT; bool stepping, touching; int group;   // legs
    vec3 aim; bool hasAim;                                                  // weapons and eyes
    vec3 wc, knee;                                                          // world centre this frame; a leg's knee
};
static const int BX = 5, BYLO = -3, BYHI = 4;   // the build volume: x,z in -BX..BX
static const float L1 = 2.15f, L2 = 2.45f;     // leg segments
static const float KS = CELL / 0.6f;           // appendage size scale
static const float LEGOUT = 2.4f, HIPH = 2.05f;   // where a resting foot sits, how high the hips ride

struct Beast {
    std::vector<BPart> bp; std::vector<LivePart> lp;
    vec3 pos, vel; float yaw, pitch, roll, bob, rideH, lungeT, lungeCd, roarCd, deadT, crawlPh; bool dead; int skulls, curGroup;
    float mass, power, speed, turn, radius, damageMul, atkSpeed; int legs, walkers, carry, muscles, eyes; float hpNow, hpMax;
    Xf B;   // body to world
};

// ---------------------------------------------------------------- the human world
enum HumanT { H_VILLAGER, H_SPEAR, H_ARCHER, H_KNIGHT };
enum HState { HS_IDLE, HS_FLEE, HS_FIGHT, HS_MARCH, HS_COWER, HS_SIEGE };
struct Human {
    int type, state, village, band; vec3 p, goal, push; float yaw, hp, maxHp, t, atk, stun, anim, deadT, fall, speed, scream, hitCd; bool alive, headless;
};
struct Hut { vec3 p; float yaw, w, d, h, hp, maxHp, fallT; int village; bool alive, stone; };
struct Tree { vec3 p; float s, yaw; int kind; };
struct Village { vec3 c; char name[32]; bool razed, castle; float spawnT; int node; int huts; };
struct Node { vec3 p; float hp, maxHp, r, maxR, hurtT; bool alive; int village; };   // node 0 is the Pit
struct Chunk { int mesh; vec3 p, v, axis, scale, col; float ang, angv, life, wet; bool rest; };
struct Particle { vec3 p, v, col; float life, maxLife, size; int kind; };   // kind 0 blood, 1 dust, 2 spark, 3 smoke, 4 glow
struct Splat { vec3 p, col; float r, life; };
struct Pickup { vec3 p, v; float t; bool alive; };
struct Arrow { vec3 p, v; float life; bool alive, stuck; };
struct Msg { char s[96]; float t; vec3 col; };

enum Mode { MD_TITLE, MD_BUILD, MD_RAID, MD_WIN, MD_LOSE };

struct Game {
    // world
    float h[TN * TN]; vec3 nrm[TN * TN]; float corr[CN * CN]; std::vector<u32> tcol; u32 tver; float corrT, colT;
    std::vector<Tree> trees; std::vector<Village> vil; std::vector<Hut> huts; std::vector<Node> nodes; std::vector<Human> men;
    std::vector<Chunk> chunks; std::vector<Particle> parts; std::vector<Splat> splats; std::vector<Pickup> skullsOnGround; std::vector<Arrow> arrows;
    Msg msgs[6]; int nmsg;
    Beast b; int bank, deposited, kills, razedCount, partsLost; float warT, time, playT, shake, hurtFlash, flashKill;
    // modes and camera
    Mode mode; bool paused, bigMap; float camYaw, camPitch, camDist, buildYaw, buildPitch, buildDist, modeT;
    vec3 camPos, camR, camU, camF; float tx, ty;
    // build tool
    int tool; int paintSel; bool painting, mirror; int hovCell[3], hovDir, hovPart; bool hovValid, hovRemove;
    char tip[128]; float tipT;
    // input
    bool key[256], keyHit[256]; float mx, my, mdx, mdy, wheel; bool lmb, rmb, lmbHit, rmbHit, rmbUp, lmbUp; float rmbDrag; bool captured;
    Audio au; Renderer rr; FrameDesc fd; Ui ui;
};
static Game G;

static void msg(vec3 col, const char* f, ...) {
    Msg m; va_list a; va_start(a, f); vsnprintf(m.s, sizeof m.s, f, a); va_end(a); m.t = 0; m.col = col;
    if (G.nmsg == 6) { for (int i = 0; i < 5; i++) G.msgs[i] = G.msgs[i + 1]; G.nmsg = 5; } G.msgs[G.nmsg++] = m;
}
static void sfx(int id, vec3 p, float gain = 1, float rate = 1) { G.au.at(id, p - G.camPos, G.camR, gain, 14, rate * rnd(0.94f, 1.06f)); }
static void hurtHuman(Human& m, float dmg, vec3 dir);
static void damageHut(Hut& h, float dmg, vec3 at);
static void hitBeast(vec3 from, float dmg);
static void razeVillage(int v);
