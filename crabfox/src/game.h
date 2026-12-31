// game.h - CRABFOX: the crab flies forward forever over a sunset sea. Enemies arrive in formations, hold station a fixed
// distance ahead, throw bullet patterns at you, then peel off one by one and dive at you.
// Rail space: the crab lives on the plane z = 0, the camera sits behind it at +z looking down -z, the world scrolls toward +z.
#pragma once
#include <algorithm>
#include "models.h"
#include "audio.h"

static const float CAM_BACK = 5.4f, CAM_UP = 1.55f, CAM_FOLLOW_X = .6f, CAM_FOLLOW_Y = .72f;
static const float PX = 8.5f, PY0 = -4.2f, PY1 = 5.2f, SEA_Y = -9.0f;
static const float HIT_RX = .74f, HIT_RY = .38f;   // the crab's hitbox against bullets: an ellipse over most of the shell (not the legs or claws)
// goochie: 3 shells max for now; upgrades bought later raise it (so it's a variable, not a constant)
static int MAX_HP = 3;
#define START_HP MAX_HP
static const float ROLL_T = .5f, ROLL_CD = .35f;   // ROLL_CD: the least gap between two rolls
// goochie: rolls come out of a segmented charge bar (more uses later). Each roll spends a segment; they refill slowly, one at a time.
static const int ROLL_SEGS = 3; static const float ROLL_REGEN = 7.0f;   // seconds per segment
static const vec3 LASER_COL = { .35f, 1.0f, .55f };

// goochie: a selection of enemies for each island. The first five are the originals; the rest are grouped by island.
// New ones go on the end so saved levels keep their kinds (a level stores the ET number).
enum ET { E_DART, E_SPIN, E_JELLY, E_LANCE, E_HEAVY,
    E_PIRANHA, E_URCHIN, E_EEL, E_HERMIT,      // the sea
    E_FROG, E_WASP, E_BEETLE, E_TOAD,          // the jungle
    E_SCORP, E_LOCUST, E_VULTURE, E_CACTUS,    // the desert
    E_BAT, E_YETI, E_SPIDER, E_FOX,            // the ice
    E_RAT, E_PIGEON, E_LIGHT, E_TAXI,          // the big city
    E_SPRITE, E_MOTH, E_CROW, E_HARPY,         // the clouds
    E_MITE, E_DRONE, E_NEBULA, E_ROCKCRAB,     // space
    // the second batch (goochie: "more enemy types that fit the themes"), two more for every island
    E_ANGLER, E_MANTIS, E_TOUCAN, E_SNAPPER, E_TUMBLE, E_SCARAB, E_PENGUIN, E_ICICLE,
    E_COPTER, E_BOOMBOX, E_PUFFBALL, E_KITE, E_UFO, E_COMET,
    E_MONKEY,                                  // goochie: monkeys in the jungle
    E_FLYMONKEY,                               // goochie: flying monkeys in the cloud world
    E_NT };
enum Entry { EN_FAR, EN_LEFT, EN_RIGHT, EN_TOP, EN_SEA, EN_NT };
// how a kind shoots: an aimed fan, a spiral, a ring you can fly through, a straight burst, the boss, or not at all (it rams you)
// FB_WALL: a whole sheet of shots with one gap where you were (the big slow ones)
// goochie: more shapes, bullet-hell style (blooms, stars, sweeping blades, sprinklers, corkscrews, shots that hang then rush):
// FB_FLOWER: petals of nested shots blooming outward     FB_STAR: a five-pointed star that grows as it flies
// FB_BLADE: a flat sweeping arc you go over or under      FB_SURGE: a cloud of shots that hangs, then rushes at you
// FB_ORBIT: two rings curling opposite ways, a lattice    FB_CROSS: a rotating sprinkler, four streams
// FB_TWIN: two spirals turning against each other         FB_HELIX: a double corkscrew aimed right at you
enum { FB_FAN, FB_SPIRAL, FB_RING, FB_BURST, FB_BOSS, FB_NONE, FB_WALL, FB_FLOWER, FB_STAR, FB_BLADE, FB_SURGE, FB_ORBIT, FB_CROSS, FB_TWIN, FB_HELIX };
// dive: how soon after arriving it peels off to dive (x the usual hold), spd: how fast it dives, n0 + up to nr-1 more in a group,
// entry: the way it always comes in (-1: whatever the level says), evade: weaves side to side while it holds station
struct ETInfo { const char* name; float r; float hp; int score; vec3 shot; vec3 body; float scale; int base; float dive, spd; int n0, nr, entry; bool evade; };
static const ETInfo ETI[E_NT] = {
    { "DARTS",    2.3f, 5,   100, { 1.0f, .42f, .18f }, { .86f, .87f, .92f }, 1.55f, FB_FAN,    1, 1, 5, 3, -1, false },
    { "SPINNERS", 2.5f, 8,   150, { 1.0f, .30f, .90f }, { .60f, .40f, .80f }, 1.45f, FB_SPIRAL, 1, 1, 3, 2, -1, false },
    { "JELLIES",  2.5f, 9,   200, { .35f, .90f, 1.0f }, { .98f, .48f, .78f }, 1.45f, FB_RING,   1, 1, 3, 2, -1, false },
    { "LANCERS",  2.1f, 5,   150, { 1.0f, .92f, .20f }, { 1.0f, .82f, .18f }, 1.45f, FB_BURST,  1, 1, 4, 3, -1, false },
    { "BIG PUFFDAR", 6.2f, 150, 3000, { 1.0f, .55f, .15f }, { .88f, .52f, .20f }, 1.35f, FB_BOSS, 1, 1, 1, 1, -1, false },
    { "PIRANHAS", 1.9f, 3,   80,  { 1.0f, .35f, .25f }, { .70f, .40f, .45f }, 1.40f, FB_NONE,  .25f, 1.3f, 6, 3, -1, false },   // charge straight at you
    { "SEA URCHINS", 2.3f, 9, 160, { .85f, .35f, 1.0f }, { .32f, .18f, .42f }, 1.40f, FB_STAR, 1, .8f, 3, 2, EN_SEA, false },   // needles every way, in a star
    { "EELS",     2.0f, 6,   150, { .55f, 1.0f, 1.0f }, { .22f, .45f, .35f }, 1.40f, FB_HELIX,  1, 1.1f, 4, 2, -1, false },   // electric corkscrews
    { "HERMIT CRABS", 2.4f, 22, 300, { 1.0f, .60f, .30f }, { .90f, .72f, .52f }, 1.45f, FB_FLOWER, 1.4f, .8f, 3, 2, -1, false },   // a heavy shell: slow, tough, blooms of shots
    { "POISON FROGS", 1.9f, 5, 120, { .50f, 1.0f, .30f }, { .15f, .80f, .35f }, 1.40f, FB_FAN,  1, 1, 5, 2, -1, false },   // poison spit
    { "GIANT WASPS", 2.0f, 4, 130, { 1.0f, .85f, .20f }, { 1.0f, .78f, .12f }, 1.40f, FB_BURST, .5f, 1.3f, 4, 3, -1, false },   // fast, stings early
    { "THORN BEETLES", 2.3f, 20, 250, { .80f, .50f, 1.0f }, { .30f, .24f, .40f }, 1.45f, FB_NONE, .8f, 1.05f, 3, 2, -1, false },   // armoured, rolls at you
    { "SPORE TOADS", 2.3f, 10, 200, { .90f, .60f, 1.0f }, { .80f, .35f, .28f }, 1.40f, FB_SURGE, 1, 1, 3, 2, -1, false },   // poison spore clouds: hang, then rush
    { "SCORPIONS", 2.1f, 6,   120, { 1.0f, .55f, .20f }, { .78f, .52f, .26f }, 1.40f, FB_TWIN,  1, 1, 4, 2, -1, false },   // claws and a sting, twin spirals
    { "LOCUSTS",  1.6f, 2,   60,  { .80f, 1.0f, .30f }, { .58f, .64f, .24f }, 1.25f, FB_NONE,  .4f, 1.2f, 8, 4, -1, false },   // a swarm
    { "VULTURES", 2.4f, 7,   180, { 1.0f, .40f, .30f }, { .30f, .22f, .20f }, 1.45f, FB_FAN,  .3f, 1.35f, 3, 2, EN_TOP, false },   // drop out of the sky
    { "CACTUS CRAWLERS", 2.2f, 10, 180, { .60f, 1.0f, .40f }, { .30f, .60f, .30f }, 1.40f, FB_STAR, 1, .9f, 3, 2, -1, false },   // shoots its needles in a star
    { "FROST BATS", 2.0f, 4, 120, { .60f, .90f, 1.0f }, { .35f, .38f, .58f }, 1.40f, FB_BURST, .7f, 1.1f, 5, 2, -1, false },   // ice shards
    { "SNOWBALL YETIS", 2.5f, 24, 300, { .80f, .95f, 1.0f }, { .92f, .95f, 1.0f }, 1.45f, FB_NONE, .9f, 1.0f, 2, 2, -1, false },   // rolls up and charges
    { "CRYSTAL SPIDERS", 2.2f, 8, 180, { .50f, .90f, 1.0f }, { .55f, .85f, 1.0f }, 1.40f, FB_ORBIT, 1, 1, 3, 2, -1, false },   // freezing webs: a curling lattice
    { "ARCTIC FOXES", 2.0f, 5, 150, { 1.0f, .70f, .40f }, { .95f, .95f, 1.0f }, 1.40f, FB_FAN, .6f, 1.25f, 4, 2, -1, true },   // quick, dodgy
    { "SEWER RATS", 1.9f, 4, 100, { 1.0f, .55f, .30f }, { .50f, .45f, .42f }, 1.40f, FB_FAN, .7f, 1.2f, 5, 3, EN_SEA, true },   // scurry about, then bite
    { "PIGEON BANDITS", 2.1f, 5, 140, { 1.0f, .85f, .40f }, { .55f, .58f, .68f }, 1.40f, FB_FAN, .3f, 1.35f, 4, 2, EN_TOP, false },   // dive-bomb from above
    { "TRAFFIC LIGHTS", 2.3f, 12, 220, { 1.0f, .25f, .20f }, { .22f, .24f, .20f }, 1.45f, FB_BLADE, 1.2f, .8f, 2, 2, -1, false },   // a warning, then a sweeping bar of shots
    { "TAXIS", 2.6f, 20, 280, { 1.0f, .85f, .20f }, { 1.0f, .80f, .12f }, 1.45f, FB_NONE, .7f, 1.35f, 2, 2, EN_FAR, false },   // honk honk: ram you
    { "WIND SPRITES", 1.8f, 4, 110, { .70f, 1.0f, .90f }, { .75f, 1.0f, .95f }, 1.35f, FB_ORBIT, 1, 1, 5, 3, -1, true },   // little magic swirls
    { "SKY MOTHS", 2.2f, 7, 160, { 1.0f, .90f, .60f }, { .90f, .82f, .62f }, 1.40f, FB_FLOWER, 1, 1, 3, 2, -1, false },   // dust blooms
    { "STORM CROWS", 2.1f, 6, 160, { .80f, .80f, 1.0f }, { .16f, .16f, .24f }, 1.40f, FB_HELIX, .8f, 1.15f, 4, 2, -1, false },   // lightning corkscrews
    { "HARPIES", 2.4f, 9, 220, { 1.0f, .50f, .70f }, { .85f, .55f, .70f }, 1.45f, FB_FAN, .35f, 1.4f, 3, 2, EN_TOP, false },   // dives at you
    { "STAR MITES", 1.5f, 2, 60, { .90f, .60f, 1.0f }, { .70f, .40f, .95f }, 1.20f, FB_NONE, .4f, 1.25f, 9, 4, -1, true },   // a swarm
    { "CRYSTAL DRONES", 2.1f, 8, 180, { .60f, 1.0f, .90f }, { .55f, 1.0f, .85f }, 1.40f, FB_CROSS, 1, 1, 3, 2, -1, false },   // laser shards, a spinning cross
    { "NEBULA JELLIES", 2.5f, 10, 220, { 1.0f, .50f, .95f }, { .65f, .40f, 1.0f }, 1.45f, FB_ORBIT, 1, 1, 3, 2, -1, false },   // energy pulses, curling
    { "ASTEROID CRABS", 2.5f, 24, 320, { 1.0f, .55f, .25f }, { .50f, .46f, .44f }, 1.45f, FB_SURGE, 1.3f, .85f, 2, 2, EN_FAR, false },   // a rock with claws, gravel that hangs then rushes
    { "ANGLERFISH", 2.4f, 14, 260, { 1.0f, .95f, .50f }, { .25f, .22f, .32f }, 1.45f, FB_WALL, 1.3f, .9f, 2, 2, -1, false },   // a lure in the dark, then a wall of light
    { "MANTIS SHRIMP", 2.0f, 7, 180, { 1.0f, .50f, .80f }, { .30f, .85f, .60f }, 1.40f, FB_NONE, .3f, 1.5f, 4, 2, -1, true },   // jinks about, then punches through you
    { "TOUCANS", 2.1f, 5, 130, { 1.0f, .60f, .10f }, { .08f, .08f, .10f }, 1.40f, FB_BLADE, .6f, 1.2f, 4, 2, EN_TOP, false },   // seed sweeps from the canopy
    { "SNAPPER PODS", 2.3f, 10, 200, { .90f, .40f, 1.0f }, { .85f, .20f, .30f }, 1.45f, FB_FLOWER, 1, .9f, 3, 2, EN_SEA, false },   // man-eating flowers, pollen blooms
    { "TUMBLEWEEDS", 2.0f, 3, 70, { .90f, .80f, .50f }, { .70f, .58f, .38f }, 1.30f, FB_NONE, .5f, 1.25f, 6, 4, EN_LEFT, true },   // bounce in on the wind
    { "GOLDEN SCARABS", 2.4f, 16, 280, { 1.0f, .85f, .30f }, { 1.0f, .75f, .20f }, 1.45f, FB_WALL, 1.2f, .9f, 2, 2, -1, false },   // temple guardians
    { "PENGUIN BOMBERS", 2.0f, 5, 140, { .60f, .85f, 1.0f }, { .10f, .10f, .15f }, 1.40f, FB_SURGE, .35f, 1.4f, 4, 2, EN_TOP, false },   // belly-flop dive bombers: snowballs hang, then drop on you
    { "ICICLE WRAITHS", 2.3f, 12, 240, { .70f, .95f, 1.0f }, { .75f, .92f, 1.0f }, 1.45f, FB_WALL, 1.2f, .9f, 2, 2, -1, true },   // walls of falling ice
    { "NEWS COPTERS", 2.3f, 9, 200, { 1.0f, .90f, .50f }, { .90f, .25f, .20f }, 1.45f, FB_CROSS, 1, 1, 3, 2, -1, true },   // searchlight, then the rotor sprays
    { "BOOMBOXES", 2.3f, 11, 220, { 1.0f, .40f, .90f }, { .20f, .20f, .25f }, 1.45f, FB_RING, 1, .9f, 3, 2, -1, false },   // the bass drops in rings
    { "PUFFBALLS", 2.3f, 6, 150, { 1.0f, .80f, .95f }, { 1.0f, .80f, .90f }, 1.40f, FB_RING, .6f, 1.1f, 3, 2, -1, false },   // swell up and burst into rings
    { "KITE RAYS", 2.3f, 6, 160, { .60f, .80f, 1.0f }, { .45f, .55f, .95f }, 1.45f, FB_BLADE, .8f, 1.2f, 4, 2, -1, true },   // gliding manta kites, sweeping wings
    { "UFO SAUCERS", 2.4f, 10, 230, { .50f, 1.0f, .50f }, { .75f, .78f, .85f }, 1.45f, FB_TWIN, 1, 1, 3, 2, -1, true },   // tractor beams and twin ray spirals
    { "COMET MOTHS", 2.0f, 5, 150, { .60f, .80f, 1.0f }, { .85f, .90f, 1.0f }, 1.40f, FB_BURST, .4f, 1.4f, 4, 2, EN_FAR, false },   // fast, trailing stardust
    { "COCONUT MONKEYS", 2.1f, 6, 150, { .85f, .60f, .30f }, { .55f, .35f, .20f }, 1.45f, FB_FAN, .8f, 1.15f, 4, 3, EN_TOP, true },   // swing down from the canopy, pelting coconuts
    { "FLYING MONKEYS", 2.3f, 7, 170, { .95f, .95f, 1.0f }, { .48f, .50f, .62f }, 1.45f, FB_BURST, .5f, 1.3f, 4, 3, EN_TOP, true } };   // swoop out of the clouds, lobbing cloud-puffs
// a level's enemy kind (the boss isn't one you can pick), its name, and stepping through them in the editor
static int fixKind(int a) { a = a < 0 ? 0 : a >= E_NT ? E_NT - 1 : a; return a == E_HEAVY ? E_DART : a; }
static const char* enemyKindName(int a) { return ETI[fixKind(a)].name; }
static int stepKind(int a, int r) { a = fixKind(a); do { a = (a + r + E_NT) % E_NT; } while (a == E_HEAVY); return a; }

enum Form { F_LINE, F_V, F_ARC, F_GRID, F_CIRCLE, F_COLUMN, F_DIAMOND, F_WAVE, F_NF };
static const char* FORM_NAME[F_NF] = { "LINE", "V", "ARC", "GRID", "RING", "COLUMN", "DIAMOND", "WAVE" };
enum ES { ES_ENTER, ES_HOLD, ES_WIND, ES_DIVE };

struct Enemy {
    int type, group, idx, state; float t, hp, maxhp, r, flash, spin;
    vec3 p, v, face, spawn, ctrl, lock; float enterDelay, enterDur, diveDelay, speed;
    float fireCd, burstCd, phase, phase2, patT; int burst, pat; bool alive; bool waved = false;   // waved: the flash wave already hit it
    float seen = 0;   // seconds since it came into view (drives the "new contact" bracket)
    int vol = -1, volN = 0, volKey = 0, volCyc = -1;   // a volley streamed over many frames (spinner spirals, lancer bursts): its id, shots so far, which one is green
};
struct Group { int form, n, killed, escaped, type, entry; vec3 base, center; float t, hold, sway; bool active, heavy; };
struct Bullet { vec3 p, v, col; float r, curl, accel, maxS, age; bool grazed; float fade = 0; bool hard = false; int ring = -1; int vol = -1; bool key = false; float popT = 0; bool magma = false; };   // magma: the golem's hot rocks   // popT > 0: popped, blinking white and harmless, then gone   // fade > 0: dying, harmless, dissolving away
// goochie: every shot is red and can't be popped, except that each group fired (a volley) has one random key shot, red too
// but glowing: laser it and the whole group blinks white for a moment (harmless) and is gone. Flying through a jelly's ring still pays a bonus.
static const float POP_BLINK_T = .32f;
static const vec3 SHOT_KEY = { .25f, 1.0f, .30f }, SHOT_RED = { 1.0f, .10f, .08f };
struct RingGate { int id; float prevZ; bool first; };
// ---- the Pillar Straits run along the floor of a canyon (goochie): its walls slope up to the left and right of the lane.
// mz is the map z (world z minus the scroll), so the rock is fixed to the ground as it streams past.
static const float CANYON_IN = 13, CANYON_OUT = 80, CANYON_H = 62;
static float cnHash(int a, int b) { u32 h = (u32)a * 374761393u + (u32)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
static float cnNoise(float x, float y) {   // smooth value noise
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = cnHash(ix, iy), b = cnHash(ix + 1, iy), c = cnHash(ix, iy + 1), d = cnHash(ix + 1, iy + 1);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float canyonY(float x, float mz) {
    float side = x < 0 ? 37.0f : 0.0f, u = clampf((fabsf(x) - CANYON_IN) / (CANYON_OUT - CANYON_IN), 0, 1);
    float rough = cnNoise(mz * .07f + side, u * 5) * .65f + cnNoise(mz * .21f + side, u * 13 + 9) * .35f;
    // goochie: the foot eases out of the flat floor, no crease where the wall starts
    float ease = u / (u + .14f) * 1.14f;
    return SEA_Y + (powf(u, 1.4f) * CANYON_H + (rough - .5f) * 9 * powf(u, .7f)) * ease;
}
static const float BULLET_FADE_T = .22f;
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float smoothstepf(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
struct Particle { vec3 p, v, col; float life, max, size, drag, grav, a; int shape; };
struct Debris { vec3 p, v, axis, col; float ang, spin, life, size; };
struct Beam { vec3 a, b, col; float life, max, w; bool bolt = false; int shape = 1; };   // shape: G_BEAM (glow) or G_SOLIDBEAM   // bolt: a bit of lightning (no glow blobs at the ends)
// goochie: M2's zap: a thick yellow beam wrapped in lightning that blasts bullets away. Its energy never refills on its own:
// every kill tops it up
static const float ZAP_COST = .02f,   // goochie: ~2/7 of what it was, so it drains slower
 ZAP_KILL = .12f, ZAP_CD = .11f;
static const vec3 ZAP_COL = { 1.0f, .88f, .22f };
struct Prop { int type; vec3 p; float h; u32 seed; bool uw; bool chest = false; };   // chest: a treasure chest sits on top (no coral cap)
// a treasure chest on a reef top. state 0 shut, 1 open with the coin rising and spinning, 2 the coin flying to you, 3 done
struct Chest { vec3 p, coinP, coinFrom; float hp = 3, openT = 0, flyT = 0, flash = 0; int state = 0; u32 seed = 0; };
static const float CHEST_S = 2.7f;
static const int CHESTS_PER_LEVEL = 3;
struct Shaft { vec3 p; float w, a, slant; };   // a god ray hanging from the surface
static const float SURF_Y = 34;   // the water's surface in level 1
// ---- the levels. 0 the Coral Deep (formations and Big Puffdar), 1 the Pillar Straits (rows of stone pillars to fly through).
// Between them the crab flies through the loading box: black, stars, a neon grid floor, wireframes.
enum { PH_PLAY, PH_OUT, PH_LOAD, PH_IN };   // playing, the level just ended (fading out), in the loading box, fading into the next
static const char* LEVEL_NAME[2] = { "CORAL DEEP", "PILLAR STRAITS" };
// goochie: the level banner is the level's name over an ocean quote (instead of "LEVEL 1" over the name), one picked at random
static const char* OCEAN_QUOTE[] = {
    "\"The cure for anything is salt water\"", "\"We are tied to the ocean\"", "\"The sea, the great unifier\"",
    "\"The voice of the sea speaks to the soul\"", "\"The ocean stirs the heart\"", "\"Deep waters run quiet\"" };   // short: one line at banner size
static const char* oceanQuote() { return OCEAN_QUOTE[(size_t)(rand() % (int)(sizeof OCEAN_QUOTE / sizeof *OCEAN_QUOTE))]; }
static const char* MEDAL_NAME[5] = { "NO MEDAL", "BRONZE", "SILVER", "GOLD", "PLATINUM" };   // platinum: every last jelly
static const float LOAD_T = 7.5f;
static const int DEEP_SITES = 10;   // jelly formations in the Coral Deep, one every JELLY_GAP of travel
static const float JELLY_GAP = 300;
// friendly jellies: never shoot, one hit (or a touch) collects them. state 0 floating, 1 flying to you, 2 counted
struct Pick { vec3 p, from; float t = 0, flyT = 0, ph = 0; int state = 0; };
// the pillar run: rows of SLOTS slots across the lane, at most 4 pillars a row (goochie). Each pillar is as wide as the
// crab (~2.3 with its claws). Four slots in the 17-wide lane: a full row is a wall (two pillars side by side leave
// a 1.95 gap, narrower than the crab), and one empty slot is a gap of about 6 units to steer through.
static const int SLOTS = 4;
static const float SLOT_W = 2 * PX / SLOTS, PILLAR_R = 1.15f, CRAB_HW = 1.0f, RUN_Z = 400;
// where a collectible jelly turns up: d is how far along the level, then it appears far ahead at (x, y)
struct JSpawn { float d, x, y; };
struct Pillar { vec3 p; float r, hp, maxhp, flash; bool brk, hit; u32 seed; float top = PILLAR_TOP; };   // top: how tall, for shots
struct Row { float d; u8 kind[SLOTS]; bool jelly, fin; int jslot; float jy; };   // kind 0 open, 1 stone, 2 breakable
struct Popup { vec3 p; char txt[24]; float life; vec3 col; bool arc = false; float age = 0, vx = 0, sx = -1e9f, sy = 0; };   // arc: thrown in an arch on screen until it falls off (enemy kill points)
struct TLight { vec3 p, col; float r, life, max; };
struct Input { float mx, my; bool fire, roll; vec3 aim; bool fire2 = false, super = false; };   // super: Q, the flash wave   // fire2: M2, the zap beam
#include "leveldef.h"   // levels made in the editor: keyframes on a timeline
#include "jungle.h"   // goochie: concept looks for the jungle island's levels
#include "islands.h"  // goochie: and a theme for every level of the other islands
static const float RUN_Z_DODGE = RUN_Z;
#include "jungle_dodge.h"   // goochie: things to steer round on the jungle's ground levels
#include "hazard_models.h"  // goochie: the fifteen things that turn up in the lane
#include "golem_model.h"    // and the volcano's boss
// any creature's model by its kind (the game, and the bestiary's preview). idx staggers their animations; rage: Big Puffdar's anger
static void drawFoe(std::vector<Vtx>& o, int type, const Xf& x, float time, int idx, float fl, float rage) {
    switch (type) {
    case E_DART: drawDart(o, x, time + idx, fl); break;
    case E_SPIN: drawSpinner(o, x, time + idx, fl); break;
    case E_JELLY: drawJelly(o, x, time + idx * .7f, fl); break;
    case E_LANCE: drawLancer(o, x, time + idx, fl); break;
    case E_PIRANHA: drawPiranha(o, x, time + idx, fl); break;
    case E_URCHIN: drawUrchin(o, x, time + idx, fl); break;
    case E_EEL: drawEel(o, x, time + idx, fl); break;
    case E_HERMIT: drawHermit(o, x, time + idx, fl); break;
    case E_FROG: drawFrog(o, x, time + idx, fl); break;
    case E_WASP: drawWasp(o, x, time + idx, fl); break;
    case E_BEETLE: drawBeetle(o, x, time + idx, fl); break;
    case E_TOAD: drawToad(o, x, time + idx, fl); break;
    case E_SCORP: drawScorpion(o, x, time + idx, fl); break;
    case E_LOCUST: drawLocust(o, x, time + idx * .37f, fl); break;
    case E_VULTURE: drawVulture(o, x, time + idx, fl); break;
    case E_CACTUS: drawCactus(o, x, time + idx, fl); break;
    case E_BAT: drawBat(o, x, time + idx * .6f, fl); break;
    case E_YETI: drawYeti(o, x, time + idx, fl); break;
    case E_SPIDER: drawSpider(o, x, time + idx, fl); break;
    case E_FOX: drawFox(o, x, time + idx, fl); break;
    case E_RAT: drawRat(o, x, time + idx, fl); break;
    case E_PIGEON: drawPigeon(o, x, time + idx, fl); break;
    case E_LIGHT: drawTrafficLight(o, x, time + idx * .8f, fl); break;
    case E_TAXI: drawTaxi(o, x, time + idx, fl); break;
    case E_SPRITE: drawSprite(o, x, time + idx, fl); break;
    case E_MOTH: drawMoth(o, x, time + idx, fl); break;
    case E_CROW: drawCrow(o, x, time + idx, fl); break;
    case E_HARPY: drawHarpy(o, x, time + idx, fl); break;
    case E_MITE: drawMite(o, x, time + idx * .37f, fl); break;
    case E_DRONE: drawDrone(o, x, time + idx, fl); break;
    case E_NEBULA: drawNebula(o, x, time + idx * .7f, fl); break;
    case E_ROCKCRAB: drawRockCrab(o, x, time + idx, fl); break;
    case E_ANGLER: drawAngler(o, x, time + idx, fl); break;
    case E_MANTIS: drawMantis(o, x, time + idx, fl); break;
    case E_TOUCAN: drawToucan(o, x, time + idx, fl); break;
    case E_SNAPPER: drawSnapper(o, x, time + idx, fl); break;
    case E_TUMBLE: drawTumbleweed(o, x, time + idx * .7f, fl); break;
    case E_SCARAB: drawScarab(o, x, time + idx, fl); break;
    case E_PENGUIN: drawPenguin(o, x, time + idx, fl); break;
    case E_ICICLE: drawIcicle(o, x, time + idx, fl); break;
    case E_COPTER: drawCopter(o, x, time + idx, fl); break;
    case E_BOOMBOX: drawBoombox(o, x, time + idx, fl); break;
    case E_PUFFBALL: drawPuffball(o, x, time + idx, fl); break;
    case E_KITE: drawKite(o, x, time + idx, fl); break;
    case E_UFO: drawUfo(o, x, time + idx, fl); break;
    case E_COMET: drawComet(o, x, time + idx, fl); break;
    case E_MONKEY: drawMonkey(o, x, time + idx * 1.3f, fl); break;
    case E_FLYMONKEY: drawFlyMonkey(o, x, time + idx * 1.1f, fl); break;
    default: drawHeavy(o, x, time, fl, rage); break;
    }
}

// ---- comms: the squad talks to you over the radio, portrait in a box at the top
enum Who { W_BARN, W_SHRIMP, W_OCTA, W_YOU, W_PUFFDAR, W_N };
static const char* WHO_NAME[W_N] = { "CMDR BARNACLE", "SHRIMPY", "OCTAVIA", "CRABFOX", "BIG PUFFDAR" };
static const vec3 WHO_COL[W_N] = { { 1, .45f, .30f }, { 1, .60f, .75f }, { .72f, .55f, 1 }, { 1, .62f, .25f }, { 1, .75f, .20f } };
static const float WHO_PITCH[W_N] = { .62f, 1.45f, 1.15f, .95f, .5f };
struct Line { int who; const char* t; };
#define NL(a) (int)(sizeof(a) / sizeof(a[0]))
static const Line INTRO[] = {
    { W_BARN, "Crabfox, come in. The Puffdar Armada is massing in the Coral Deep. This is not a drill." },
    { W_SHRIMP, "bro wake up stop gooning and skibidi the baddies bruh" },
    { W_YOU, "i was NOT gooning i was resting my eyestalks" },
    { W_OCTA, "chat is this real theres like a thousand gulls out there and they ALL got rizz" },
    { W_SHRIMP, "no cap if you drop a single shell im posting it in the group chat" },
    { W_PUFFDAR, "puffdar armada to little crab youre cooked turn back to ohio" },
    { W_OCTA, "not him yapping on OUR frequency the audacity the delulu" },
    { W_BARN, "I don't understand a word these kids say. WASD to fly, mouse to aim, hold the button to fire." },
    { W_BARN, "And SPACE to barrel roll, son. Nothing can touch you while you spin." },
    { W_OCTA, "and the glowy blue jellies are friends shoot them to collect them all for a gold medal" },
    { W_SHRIMP, "lock in crabfox its giving main character GO GO GO" } };
static const Line L_HURT[] = { { W_SHRIMP, "bro took an L" }, { W_SHRIMP, "you got cooked fr thats crazy" }, { W_OCTA, "ur aura is in the negatives rn" }, { W_BARN, "Watch your shell, Crabfox!" },
    { W_OCTA, "that was so not skibidi of you" }, { W_SHRIMP, "minus 500 aura bro is NOT him" }, { W_OCTA, "crabfox respectfully what was that" } };
static const Line L_LOW[] = { { W_BARN, "Your shell's cracking! Roll, son, ROLL!" }, { W_OCTA, "this is NOT the vibe youre about to get unalived in game" }, { W_SHRIMP, "bro is one tap its so joever" } };
static const Line L_CLEAR[] = { { W_SHRIMP, "W crab W crab absolute W" }, { W_OCTA, "slay ate and left no crumbs" }, { W_SHRIMP, "plus 1000 aura fr fr" }, { W_BARN, "Good shooting! Whatever 'rizz' is, you have it." },
    { W_OCTA, "that whole formation got ratioed" }, { W_SHRIMP, "sheeesh skibidi sigma crab behaviour" }, { W_OCTA, "they were NOT built for this" } };
static const Line L_DIVE[] = { { W_SHRIMP, "caught him in 4k" }, { W_OCTA, "he tried to kamikaze and got humbled" }, { W_SHRIMP, "bro really thought he ate" } };
static const Line L_CHAIN[] = { { W_SHRIMP, "the chain is chaining sigma grindset" }, { W_OCTA, "x8 crabfox youre actually cracked" }, { W_BARN, "Steady hands! Keep that chain going!" } };
static const Line L_GRAZE[] = { { W_OCTA, "the way youre grazing those bullets mewing level max" }, { W_SHRIMP, "bro is dodging like he owes them money" }, { W_OCTA, "skin of your shell so unserious love that" } };
static const Line L_IDLE[] = { { W_SHRIMP, "is this lowkey the best day of my life or what" }, { W_OCTA, "fanum tax on every gull you drop thats the rule" }, { W_BARN, "In my day we flew uphill both ways. Over water." },
    { W_SHRIMP, "mom said its my turn on the crab after this" }, { W_OCTA, "the sunset is so aesthetic rn anyway kill everything" }, { W_SHRIMP, "what if we kissed on the sea stack we are at war" },
    { W_BARN, "Shrimpy, get off the comms and do your homework." }, { W_OCTA, "the gulls rizzed up the jellies ecosystem is cooked" } };
static const Line L_BOSS[] = { { W_PUFFDAR, "hello little crab im the final boss of this ocean mog me if you can" }, { W_SHRIMP, "bro is NOT the final boss hes literally a balloon" } };
static const Line L_BOSSDEAD[] = { { W_OCTA, "BIG PUFFDAR got popped lmaooo" }, { W_SHRIMP, "hes so deflated rn skull emoji skull emoji" }, { W_BARN, "Splendid! That's how we did it in my day." } };
static const Line L_PILLARS[] = { { W_BARN, "Level two, Crabfox. The Pillar Straits. Steer through the gaps between the columns." },
    { W_OCTA, "the cracked orange ones break if you shoot them bestie the grey ones do NOT" }, { W_SHRIMP, "and grab the jellies bro gold medal or its so over" } };
static const Line L_DEEP2[] = { { W_BARN, "Back to the Coral Deep, Crabfox. They've brought friends this time." }, { W_SHRIMP, "round two lets gooo the puffdars are mad fr" } };
static const Line L_DODGEHIT[] = { { W_SHRIMP, "bro it was RIGHT THERE" }, { W_OCTA, "that was standing still crabfox" }, { W_BARN, "Eyes front, son. Go round it, not through it." } };   // into something on a jungle level
static const Line L_THIEF[] = { { W_OCTA, "that monkey has a CHEST get him" }, { W_SHRIMP, "bro is stealing on our own server" }, { W_BARN, "Stop that monkey! That's our pension fund!" } };
static const Line L_SPLIT[] = { { W_BARN, "Path splits! Green is quiet. Red has gold." }, { W_OCTA, "green is safe red is rich pick your vibe" } };
static const Line L_STAMPEDE[] = { { W_SHRIMP, "yo why is the ground shaking" }, { W_BARN, "Stampede! Stay up, let them do the work." } };
static const Line L_GOLEM[] = { { W_BARN, "Good grief, a golem! Shoot the diamond!" }, { W_SHRIMP, "bro is covering it with one hand hes shy" } };
static const Line L_GOLEMRAGE[] = { { W_OCTA, "he is NOT okay he is crashing out" }, { W_SHRIMP, "bro started throwing the furniture" } };
static const Line L_GOLEMDEAD[] = { { W_OCTA, "diamond hands couldnt hold" }, { W_SHRIMP, "he got turned into gravel no cap" }, { W_BARN, "Outstanding! Mind the lava on your way out." } };
static const Line L_PILLARHIT[] = { { W_SHRIMP, "bro hit a WALL in 4k" }, { W_OCTA, "the pillar was standing still crabfox" }, { W_BARN, "It's a rock, son. They don't move. Go round." }, { W_SHRIMP, "you got rock blocked lmao" } };
static const Line L_BREAK[] = { { W_SHRIMP, "rock got obliterated" }, { W_OCTA, "demolition era" }, { W_SHRIMP, "that pillar is in pieces fr" } };
static const Line L_FINAL[] = { { W_BARN, "Last stretch! One gap a row, and it's plugged with the cracked stuff. Blast your way through!" } };
static const Line L_JELLY[] = { { W_OCTA, "jelly secured cutest little guy" }, { W_SHRIMP, "gotta collect em all fr" }, { W_OCTA, "squishy friend acquired" }, { W_SHRIMP, "jelly in the bag no cap" } };
static const Line L_JELLYALL[] = { { W_OCTA, "EVERY jelly bestie thats a gold medal" }, { W_SHRIMP, "full jelly clear gold crab gold crab" } };
static const Line L_LOAD[] = { { W_OCTA, "why is it so dark in here are we in the loading screen" }, { W_SHRIMP, "bro we are literally inside the matrix rn" }, { W_BARN, "Hold steady, Crabfox. Next sector loading." } };
static const Line L_CHEST[] = { { W_SHRIMP, "yo a TREASURE chest that coin is bussin" }, { W_OCTA, "gold coin acquired we are so rich rn" }, { W_BARN, "Pirate gold! Hands off, that's going in the pension fund." }, { W_SHRIMP, "drip secured fr fr" }, { W_OCTA, "shiny coin era" } };
static const Line L_CHEST3[] = { { W_OCTA, "all three coins bestie you are literally him" }, { W_SHRIMP, "full treasure clear no cap the crab is rich" } };
static const Line L_DEAD[] = { { W_SHRIMP, "nahhh bro fell off" }, { W_OCTA, "its so over we are never back" }, { W_BARN, "CRABFOX! ...Somebody fetch the butter." }, { W_SHRIMP, "crabfox has left the chat" } };

struct Game {
    Audio* au = nullptr; bool god = false, demo = false;
    // a leg comes off for every heart lost (goochie), and grows back when health mends. lost: the ones sinking away
    struct LostLeg { vec3 p, v, axis; float ang, spin, life, side; };
    int legMask = 63; std::vector<LostLeg> lostLegs; float bubbleAcc = 0, flowK = 1;
    bool islandWings = false;   // flying a cloud island level: the crab keeps the wings it grew for the trip up (goochie)
    bool forceWings = false;   // the crab grows its wings from the second time round (level 3 on); the debug menu can show them early
    vec3 pp, pv, legDrag = V(0, 0, .22f); float rollCharge = (float)ROLL_SEGS; float zap = 1, zapCd = 0, zapFlash = 0; bool waveOn = false; float waveZ = 0, waveT = 0; float rollA, pitchA, yawA, rollT, rollCd, rollDir, invuln, hurtT, fireCd, clawOpen[2]; int hp, claw; bool alive; float deadT;
    vec3 cam, aim; float shake, flash; int aimHit;
    int look = 0;   // goochie: 1..7 draws one of the jungle concepts (jungle.h) instead of the sea, 8.. the other islands' (islands.h)
    float testProg = -1;   // the self-test's say on how far through the level we are
    float prog() const { return testProg >= 0 ? testProg : script ? clampf(scriptT / tmax(1.0f, script->length), 0, 1) : .5f; }   // 0..1: the islands' skies and landmarks move with it
    void lookSky(FrameDesc& F) const { if (look >= ISL_LOOK0) islandLookSky(F, look, prog(), time); else jungleLookSky(F, look); }
    float time, scroll, speed, diff;
    std::vector<Enemy> en; std::vector<Group> gr; std::vector<Bullet> bu; std::vector<Particle> pa; std::vector<Debris> de; std::vector<Beam> be;
    std::vector<Prop> props; std::vector<Popup> pops; std::vector<TLight> tl; std::vector<vec3> streaks; std::vector<Shaft> shafts;
    std::vector<Chest> chests; float chestAt[CHESTS_PER_LEVEL] = {}, chestDist = 0; int chestNext = 0, coins = 0, aimChest = -1;
    bool impactRings = false;   // debug (F1): rings on the player's plane where incoming bullets will cross it
    bool mystic = false;   // goochie: the title screen's demo: a dreamy night-time sea, glowing (set after reset by toTitle)
    int level = 0; float uw = 1, shaftAcc = 0, dark = 0;   // both levels are under water (uw 1); level 1, the Pillar Straits, is deeper and darker (dark 1)
    int loop = 0, phase = PH_PLAY; float phT = 0, vd = 0, fadeK = 1;   // loop: times round both levels. vd 1 in the loading box
    std::vector<Pick> picks; int pickGot = 0, pickTotal = 0, pickSpawned = 0, aimPick = -1; float pickDist = 0;
    std::vector<JSpawn> jsp; int jNext = 0;   // the level's jelly formations, laid out when it starts
    std::vector<Pillar> pils; std::vector<Row> rows; int rowNext = 0, finalRow = 0, aimPil = -1, hurtBy = 0; float runDist = 0;
    char resName[48] = "CORAL DEEP"; bool resChests = true;   // the finished level's name and whether it had treasure (goochie: editor/jungle levels too)
    int resLevel = 0, resGot = 0, resTotal = 0, resCoins = 0, resMedal = 0, resShown = 0; long long resBonus = 0; bool resMedalSnd = false; float blipCd = 0;   // the last level's results card
    // PLATINUM for all of them, GOLD for 80%, SILVER for half, BRONZE for a quarter
    static int medalFor(int got, int total) { if (total <= 0) return 0; if (got >= total) return 4; if (got * 5 >= total * 4) return 3; if (got * 2 >= total) return 2; if (got * 4 >= total) return 1; return 0; }
    // the card's count-up: a few jellies tick up one by one; lots of them start slow and speed up, all done in ~3 s
    float countDur() const { return resGot <= 12 ? resGot * .14f : tmin(3.2f, 1.8f + resGot * .008f); }
    int shownAt(float t) const {
        if (resGot <= 0) return 0; float u = clampf((t - .9f) / tmax(.01f, countDur()), 0, 1);
        if (resGot > 12) u = powf(u, 2.2f); return tmin(resGot, (int)(u * resGot + (u >= 1 ? .5f : 0)));
    }
    float medalAt() const { return .9f + countDur() + .45f; }   // when the count-up has finished and the medal lands
    // the box holds the card until it's all been shown and then until you press something (goochie). readyAt: when a press
    // is taken; boxEnd: once pressed, when the box fades out (0 = still waiting). autoGo: the self-test presses by itself
    float readyAt() const { return tmax(2.5f, medalAt() + (resMedal == 4 ? 1.6f : 1.0f)); }
    bool boxGo = false; static inline bool autoGo = false; float boxEnd = 0;
    float boxLen() const { return boxEnd > 0 ? boxEnd : 1e9f; }
    // goochie: once the card's clicked away the crab charges up (a rainbow glow outline) for LAUNCH_CHARGE s, then shoots
    // off towards the horizon for LAUNCH_DASH s before the box fades. goAt: phT at the click (-1: not yet)
    static constexpr float LAUNCH_CHARGE = 1.4f, LAUNCH_DASH = 1.0f;
    float goAt = -1;
    float launchCharge() const { if (phase != PH_LOAD || goAt < 0) return 0; float t = phT - goAt; return t >= LAUNCH_CHARGE ? 1.0f : smoothstepf(0, LAUNCH_CHARGE, t); }
    float launchDash() const { if (phase != PH_LOAD || goAt < 0) return 0; return tmax(0.0f, phT - goAt - LAUNCH_CHARGE); }   // seconds into the dash
    vec3 launchOff() const {
        float c = launchCharge(), d = launchDash(); if (c <= 0) return V(0, 0, 0);
        vec3 sh = V(sinf(time * 71) * .05f, sinf(time * 53 + 1) * .04f, 0) * c * (d > 0 ? 0.0f : 1.0f);   // shaking with it
        return sh + V(0, d * d * 6 + d * .8f, -(d * d * d * 140 + d * d * 60 + d * 6)) + V(0, 0, .35f * c * (d > 0 ? tmax(0.0f, 1 - d * 6) : 1.0f));   // a little pull back first, then away
    }
    float spawnT, nextHeavy, propAcc, archAcc, streakAcc, eshotSnd, grazeSnd, hitSnd; int wave;
    long long score, best; int mult, kills, grazes; float multT;
    char banner[80]; float bannerT; vec3 bannerCol; char sub[80];
    char note[64] = {}, noteSub[64] = {}; float noteT = 0; vec3 noteCol = { 1, 1, 1 };   // small notices on the left, under the chain ("FORMATION CLEAR")
    // an editor-made level (goochie): its keyframes fire as scriptT passes them, instead of the Coral Deep's spawner or the
    // Pillar Straits' rows. mapRun: started from the world map, so once the results box is clicked away it's back to the map
    // (mapDone) instead of on to the next level
    const LevelDef* script = nullptr; float scriptT = 0; size_t scriptNext = 0; bool mapRun = false, mapDone = false;
    int bulletsPopped = 0; float redP = 0; bool forceHard = false; int curRing = -1, ringNext = 0, ringsThrough = 0; std::vector<RingGate> rg;
    // how far through this loop's levels you are, for the HUD's stage bar: level + how far into it (0..1)
    float stageProgress() const {
        if (script) return phase == PH_PLAY || phase == PH_IN ? clampf(scriptT / tmax(1.0f, script->length), 0, 1) : 1.0f;   // one level, start to end
        if (phase == PH_LOAD || phase == PH_IN) return (float)level;
        if (phase == PH_OUT) return (float)level + 1;
        float f = 0;
        if (level == 0) f = clampf(pickDist / (150 + DEEP_SITES * JELLY_GAP), 0, .96f);   // the last stretch is Big Puffdar
        else if (!rows.empty()) f = clampf(runDist / tmax(1.0f, rows.back().d), 0, 1);
        return level + f;
    }
    int chestTotal() const { if (!script) return CHESTS_PER_LEVEL; int n = 0; for (const LvEvent& e : script->ev) if (e.type == EV_CHEST) n++; return n; }
    void notice(const char* b, vec3 col, const char* s = "") { snprintf(note, sizeof note, "%s", b); snprintf(noteSub, sizeof noteSub, "%s", s); noteT = 2.6f; noteCol = col; }
    std::vector<Line> comms; float commT = 0, chatterCd = 0, idleCd = 0; bool intro = false; int lastTyped = 0;
    static constexpr float TYPE_CPS = 42;
    float commDur(const Line& l) const { return strlen(l.t) / TYPE_CPS + 1.9f; }
    void comm(const Line& l) { comms.push_back(l); }
    void commNow(const Line* p, int n, bool all = false) {   // interrupts whatever is being said
        if (demo || intro) return; comms.clear(); commT = 0; lastTyped = 0; if (all) for (int i = 0; i < n; i++) comm(p[i]); else comm(p[rndi(n)]); chatterCd = 8;
    }
    bool chatter(const Line* p, int n, float chance) {
        if (demo || intro || !comms.empty() || chatterCd > 0 || rnd() > chance) return false; comm(p[rndi(n)]); chatterCd = 7; return true;
    }
    void startIntro() { comms.clear(); for (int i = 0; i < NL(INTRO); i++) comm(INTRO[i]); intro = true; commT = 0; lastTyped = 0; }
    void endIntro() { intro = false; comms.clear(); commT = 0; spawnT = .8f; idleCd = 30; startLevel(); say(LEVEL_NAME[0], V(.45f, .9f, 1), oceanQuote()); bannerT = 3.2f; snd(S_START, .4f); }

    // ---------------------------------------------------------------- level flow
    // set up whatever `level` needs: jellies, chests and the boss timer for the deep; the pillar layout for the straits
    void startLevel() {
        phase = PH_PLAY; phT = 0; vd = 0; picks.clear(); pickGot = pickSpawned = 0; pickDist = 0; pils.clear(); rows.clear(); rowNext = 0; runDist = 0;
        jsp.clear(); jNext = 0;
        if (script) {   // an editor level: nothing laid out, the keyframes bring it all; from scriptT on (the editor can start part-way)
            scriptNext = 0; while (scriptNext < script->ev.size() && script->ev[scriptNext].t < scriptT) scriptNext++;
            pickTotal = 0; for (size_t i = scriptNext; i < script->ev.size(); i++) if (script->ev[i].type == EV_JELLY) pickTotal += script->ev[i].a == 0 ? 1 : tmax(1, script->ev[i].b);
            chests.clear(); chestDist = 0; chestNext = CHESTS_PER_LEVEL; coins = 0; nextHeavy = 1e9f;
        } else if (level == 0) {
            for (int k = 0; k < DEEP_SITES; k++) { float x0 = rnd(-6, 6); addJellies(150 + k * JELLY_GAP, 60, x0, clampf(x0 + rnd(-6, 6), -6.5f, 6.5f)); }
            pickTotal = (int)jsp.size(); nextHeavy = time + 70; spawnT = 1.5f;
            chests.clear(); chestDist = 0; chestNext = 0; coins = 0;   // three chests, somewhere in each third of the Coral Deep
            for (int k = 0; k < CHESTS_PER_LEVEL; k++) chestAt[k] = 250 + k * 900 + rnd(0, 500);
        } else buildRun();
    }
    // the Pillar Straits: one pillar a row to start, then two, three... breakable ones come in, and the last rows have a single
    // gap with a breakable pillar plugging it. Jellies float in a gap every third row.
    // a jelly formation somewhere in [d0, d0 + len] of the level, drifting from x0 toward x1: a broken line (some links
    // missing), a ring facing you, or a loose cluster
    void addJellies(float d0, float len, float x0, float x1) {
        float r = rnd(), y = rnd(-1.5f, 2.5f);
        if (r < .55f) {   // a dashed line, running down the lane and across it
            int n = 6 + rndi(5); float y1 = clampf(y + rnd(-3, 3), -3.2f, 4.2f);
            for (int k = 0; k < n; k++) { if (k > 0 && k < n - 1 && rnd() < .3f) continue; float u = n > 1 ? k / (n - 1.0f) : 0; jsp.push_back({ d0 + u * len, x0 + (x1 - x0) * u, y + (y1 - y) * u }); }
        } else if (r < .8f) {   // a ring
            int n = 8; float cx = (x0 + x1) * .5f, cy = clampf(y, -1.6f, 2.6f), rr = 2.4f, ph = rnd(0, 6.28f);
            for (int k = 0; k < n; k++) { float a = ph + k * 2 * PI / n; jsp.push_back({ d0 + len * .5f, cx + cosf(a) * rr, cy + sinf(a) * rr }); }
        } else {   // a cluster
            int n = 5 + rndi(3); float cx = (x0 + x1) * .5f;
            for (int k = 0; k < n; k++) jsp.push_back({ d0 + len * .5f + rnd(-5, 5), clampf(cx + rnd(-1.8f, 1.8f), -PX, PX), clampf(y + rnd(-1.6f, 1.6f), PY0 + .5f, PY1 - .5f) });
        }
        std::sort(jsp.begin(), jsp.end(), [](const JSpawn& a, const JSpawn& b) { return a.d < b.d; });
    }
    void buildRun() {
        rows.clear(); float d = 40; int gap = rndi(SLOTS);
        const int N = 40; finalRow = 34;
        for (int i = 0; i < N; i++) {
            Row r; r.d = d; memset(r.kind, 0, sizeof r.kind); r.jelly = false; r.fin = i >= finalRow; r.jslot = 0; r.jy = 0;
            int stones, brk;   // never more than 4 a row; 4 is a full wall
            if (i < 6) { stones = 1; brk = 0; } else if (i < 12) { stones = 2; brk = 0; } else if (i < 18) { stones = 1; brk = 1; }
            else if (i < 24) { stones = 2; brk = 1; } else if (i < finalRow) { stones = 3; brk = 0; } else { stones = 3; brk = 1; }
            if (stones + brk >= SLOTS - 1) {   // one way through: the gap wanders at most two slots a row
                gap = clampi(gap + rndi(5) - 2, 0, SLOTS - 1);
                for (int k = 0; k < SLOTS; k++) if (k != gap) r.kind[k] = 1;
                if (r.fin) r.kind[gap] = 2;   // the only way through is plugged with breakable rock
                else for (int b = 0; b < brk; b++) { int k = clampi(gap + (rnd() < .5f ? -1 : 1) * (1 + b), 0, SLOTS - 1); if (k == gap) k = gap == 0 ? 1 : gap - 1; r.kind[k] = 2; }   // a shortcut next to the gap
            } else {
                int order[SLOTS]; for (int k = 0; k < SLOTS; k++) order[k] = k;
                for (int k = SLOTS - 1; k > 0; k--) { int j = rndi(k + 1); int t = order[k]; order[k] = order[j]; order[j] = t; }
                for (int k = 0; k < stones; k++) r.kind[order[k]] = 1;
                for (int k = 0; k < brk; k++) r.kind[order[stones + k]] = 2;
                gap = order[SLOTS - 1];   // an open slot to steer the next tight row from
            }
            r.jslot = gap; rows.push_back(r);
            d += i < 6 ? 85.0f : i < 24 ? 75.0f : i < finalRow ? 70.0f : 92.0f;
        }
        // jellies between the rows, leading from one row's way through to the next one's (about 3 gaps in 4 get some)
        for (int i = 0; i + 1 < N; i++) if (rnd() < .75f) {
            float sp = rows[i + 1].d - rows[i].d; addJellies(rows[i].d + 12, sp - 24, slotX(rows[i].jslot), slotX(rows[i + 1].jslot)); }
        pickTotal = (int)jsp.size();
    }
    static float slotX(int k) { return -PX + (k + .5f) * SLOT_W; }
    void spawnRow(const Row& r) {
        for (int k = 0; k < SLOTS; k++) if (r.kind[k]) { Pillar q; q.p = V(slotX(k), SEA_Y, -RUN_Z); q.r = PILLAR_R; q.brk = r.kind[k] == 2; q.hp = q.maxhp = 5.0f + loop * 2; q.flash = 0; q.hit = false; q.seed = rnd32(g_rng); if (look == 1 && lagoonWet(q.p.x, q.p.z - scroll, 2.4f)) stackSeed(q); if (jungleGround(look)) q.top = jungleDodgeTop(look, q.seed); pils.push_back(q); }
    }
    // goochie: a few things to steer round on the jungle's ground levels. One or two at a time, well apart, the same ones every
    // time you play a level. Never more than two of the four slots, so there's always a wide way through. A level with
    // pillar rows of its own from the editor keeps just those.
    float dodgeNext = 1e9f; u32 dodgeRng = 1; int dodgeLast = -1, dodgeN = 0;
    void dodgeReset(float t0) {
        dodgeNext = 1e9f; dodgeLast = -1; dodgeN = 0; if (!script || !jungleGround(look)) return;
        for (const LvEvent& e : script->ev) if (e.type == EV_PILLARS) return;
        dodgeRng = 2166136261u; for (const char* c = script->name; *c; c++) dodgeRng = (dodgeRng ^ (u8)*c) * 16777619u; dodgeRng |= 1; for (int i = 0; i < 8; i++) rnd32(dodgeRng);
        dodgeNext = t0 + 3 + rnd01(dodgeRng) * 2;
    }
    void addDodge(int k, float z) { Pillar q; q.p = V(slotX(k) + (rnd01(dodgeRng) - .5f) * 1.2f, SEA_Y, -RUN_Z - z); q.r = PILLAR_R; q.brk = false; q.hp = q.maxhp = 5; q.flash = 0; q.hit = false; q.seed = rnd32(dodgeRng); q.top = jungleDodgeTop(look, q.seed); if (look == 1) dryDodge(q); pils.push_back(q); dodgeN++; }
    // goochie: Palm Beach's stand on dry sand: further along until clear of the pools (nudged sideways a little too)
    void dryDodge(Pillar& q) const { const float x0 = q.p.x, z0 = q.p.z; for (int i = 0; i <= 45; i++) for (int s = 0; s < 3; s++) { float x = x0 + (s == 0 ? 0 : s == 1 ? .8f : -.8f), z = z0 - i * 2; if (!lagoonWet(x, z - scroll, 3.2f)) { q.p.x = x; q.p.z = z; return; } } stackSeed(q); }
    static void stackSeed(Pillar& q) { while (jungleDodgeKind(q.seed)) q.seed = q.seed * 16777619u + 1; }   // the sea stack rather than palms, for a spot in the water
    void updateDodge() {
        if (scriptT < dodgeNext) return; dodgeNext = scriptT + 7.5f + rnd01(dodgeRng) * 4;
        for (const LvEvent& e : script->ev) if (e.type == EV_GOLEM && scriptT > e.t - 9.5f) { dodgeNext = 1e9f; return; }   // the golem brings its own
        for (const Haz& h : hz) if (hazInLane(h.k) && h.p.z - (h.k == HZ_SPLIT ? SPLIT_L : 0) < -RUN_Z + 50) { dodgeNext = scriptT + .5f; return; }
        if (scriptT > script->length - (look == 1 ? 11.5f : 9.5f)) { dodgeNext = 1e9f; return; }   // it would only get here after the end
        bool no[SLOTS] = {}; int open = 0;   // not on top of a jellyfish formation (those turn up 100 nearer, a moment later)
        for (const LvEvent& e : script->ev) if (e.type == EV_JELLY && e.t > scriptT - .5f && e.t < scriptT + (look == 1 ? 4.5f : 3.2f)) for (int k = 0; k < SLOTS; k++) if (fabsf(slotX(k) - e.x) < PILLAR_R + (e.a == 2 ? 3.4f : 2.4f)) no[k] = true;
        for (int k = 0; k < SLOTS; k++) if (!no[k]) open++;
        if (!open) { dodgeNext = scriptT + 2; return; }
        float roll = rnd01(dodgeRng); int a = 0; for (int i = 0; i < 40; i++) { a = (int)(rnd01(dodgeRng) * SLOTS) & 3; if (rnd01(dodgeRng) < .5f) a = 1 + (a & 1); if (!no[a] && (a != dodgeLast || open == 1)) break; }   // mostly toward the middle, so you do have to move
        if (no[a]) return; addDodge(a, 0); dodgeLast = a; if (roll < .6f || open < 2) return;
        int b = a; for (int i = 0; i < 40 && (b == a || no[b]); i++) b = (int)(rnd01(dodgeRng) * SLOTS) & 3;
        if (b != a && !no[b]) addDodge(b, roll < .8f ? rnd01(dodgeRng) * 2 : 38 + rnd01(dodgeRng) * 10);   // a pair side by side, or one after the other
    }
    void endLevel() {   // the level's done: tally the jellies, fade out, then into the loading box
        if (phase != PH_PLAY) return;
        phase = PH_OUT; phT = 0;
        snprintf(resName, sizeof resName, "%s", script ? script->name : LEVEL_NAME[level]); resChests = level == 0 || (script && chestTotal() > 0);
        resLevel = level; resGot = pickGot; resTotal = pickTotal; resCoins = coins; resMedal = medalFor(pickGot, pickTotal); resShown = 0; resMedalSnd = false;
        static const long long MB[5] = { 0, 2000, 5000, 10000, 25000 }; resBonus = MB[resMedal] * (loop + 1); score += resBonus;
        for (size_t i = 0; i < en.size(); i++) if (en[i].alive) killEnemy((int)i, false);   // whatever's left of the formation goes up with it
        for (Bullet& b : bu) if (b.fade == 0) b.fade = .001f;
        stk.clear(); gsch.clear();
    }
#include "hazards.h"
#include "golem.h"
    void enterBox() {
        hz.clear(); hazNext = 1e9f; golReset();
        phase = PH_LOAD; phT = 0; vd = 1; uw = 0;
        int next = (level + 1) % 2; if (next == 0) loop++; level = next;   // the music crossfades to the next level's theme in here
        en.clear(); gr.clear(); bu.clear(); pils.clear(); picks.clear(); chests.clear(); loose.clear(); shafts.clear(); props.clear(); pops.clear();
        for (float z = -420; z < 0; z += 16) spawnProp(z);
        invuln = 1e6f; commNow(L_LOAD, NL(L_LOAD)); chatterCd = 1e6f; boxGo = false; boxEnd = 0; goAt = -1; chargeAcc = 0;
    }
    float chargeAcc = 0;
    static vec3 rainbow(float h) { h = (h - floorf(h)) * 6; return V(clampf(fabsf(h - 3) - 1, 0, 1), clampf(2 - fabsf(h - 2), 0, 1), clampf(2 - fabsf(h - 4), 0, 1)); }
    void leaveBox() {
        vd = 0; uw = look ? 0.0f : 1.0f; dark = level == 1 && !look ? 1.0f : 0.0f; startLevel(); phase = PH_IN; phT = 0;
        props.clear(); for (float z = -420; z < 0; z += 16) spawnProp(z); archAcc = 500;
        shafts.clear(); for (float z = -400; z < 0; z += 22) spawnShaft(z);
        say(script ? script->name : LEVEL_NAME[level], level == 0 && !look ? V(.45f, .9f, 1) : V(1, .55f, .15f), look ? "" : oceanQuote()); bannerT = 3.2f; snd(S_START, .4f);
        if (script) {} else if (level == 1) commNow(L_PILLARS, NL(L_PILLARS), true); else commNow(L_DEEP2, NL(L_DEEP2), true);
        chatterCd = 6; boxEnd = 0; goAt = -1;
        invuln = 1.5f;
    }
    // the title screen's test tiles. 0: the Coral Deep, 1: the Pillar Straits, 2: the transition, starting the moment Big
    // Puffdar pops (he flies in with the intro skipped, gets fast-forwarded onto his station, then goes up)
    void testJump(int which) {
        intro = false; comms.clear(); commT = 0; spawnT = .8f; idleCd = 30;
        if (which == 0) { endIntro(); return; }
        if (which == 1) { level = 1; leaveBox(); return; }
        endIntro(); Audio* a = au; au = nullptr; spawnHeavy();
        Input idle; idle.mx = idle.my = 0; idle.fire = false; idle.roll = false; idle.aim = V(0, 0, -1);
        for (int k = 0; k < 270; k++) { invuln = 5; update(1 / 60.0f, idle); }
        bu.clear(); au = a; invuln = 1.5f; comms.clear();
        // as if you'd had a perfect level: every jelly and every chest, so the card shows the platinum trophy (goochie)
        picks.clear(); jNext = (int)jsp.size(); pickSpawned = pickGot = pickTotal; chests.clear(); coins = CHESTS_PER_LEVEL;
        for (size_t i = 0; i < en.size(); i++) if (en[i].alive && en[i].type == E_HEAVY) { killEnemy((int)i, true); break; }
    }
    void updateFlow(float dt) {
        phT += dt;
        if (phase == PH_OUT) { fadeK = 1 - smooth(0, 1, (phT - 1.8f) / .7f); if (phT >= 2.5f) enterBox(); }
        else if (phase == PH_LOAD) {
            if (phT >= readyAt() && boxEnd <= 0 && (boxGo || autoGo || demo)) { goAt = phT; boxEnd = phT + LAUNCH_CHARGE + LAUNCH_DASH; snd(S_UI, .4f); snd(S_HEAL, .45f, 0, .7f); }
            boxGo = false;
            if (goAt >= 0) {   // the charge-up: rainbow motes; then the launch: a bang and a burst
                float tt = phT - goAt, prev = tt - dt; vec3 cp = pp + launchOff();
                if (tt < LAUNCH_CHARGE) { chargeAcc += dt * (6 + 30 * launchCharge()); while (chargeAcc >= 1) { chargeAcc -= 1; spark(cp, rainbow(rnd(0, 1)), 1, 3 + 5 * launchCharge()); } }
                if (prev < LAUNCH_CHARGE * .5f && tt >= LAUNCH_CHARGE * .5f) snd(S_HEAL, .4f, 0, 1.1f);
                if (prev < LAUNCH_CHARGE && tt >= LAUNCH_CHARGE) { snd(S_START, .6f, 0, 1.25f); snd(S_CLEAR, .5f, 0, 1.4f); flash = .4f; shake = tmax(shake, .3f);
                    for (int k = 0; k < 6; k++) spark(cp, rainbow(k / 6.0f), 10, 14); }
            }
            float bl = boxLen(); fadeK = smooth(0, 1, phT / .5f) * (1 - smooth(0, 1, (phT - (bl - .6f)) / .6f));
            int sh = shownAt(phT); blipCd -= dt;
            if (sh > resShown) { resShown = sh; if (blipCd <= 0 || sh == resGot) { snd(S_BLIP, .3f, 0, 1.2f + tmin(1.6f, sh / (float)tmax(1, resGot) * 1.4f)); blipCd = .045f; } }
            if (!resMedalSnd && phT >= medalAt()) { resMedalSnd = true;
                if (resMedal == 4) {   // every jelly: a big pop, a flash, a burst round the crab
                    snd(S_CLEAR, .8f); snd(S_HEAL, .6f, 0, 1.7f); snd(S_START, .5f, 0, 1.3f); flash = .55f; shake = tmax(shake, .35f);
                    spark(pp, V(.75f, .95f, 1), 40, 14); spark(pp, V(1, .6f, .95f), 24, 10); spark(pp, V(1, .9f, .5f), 24, 12);
                } else if (resMedal > 0) { snd(S_CLEAR, .6f); snd(S_HEAL, .5f, 0, .9f + resMedal * .2f); } else snd(S_HURT, .3f, 0, 1.4f); }
            if (phT >= bl) { if (mapRun) { mapDone = true; phT = bl; } else leaveBox(); }   // from the world map: back to it
        } else if (phase == PH_IN) { fadeK = smooth(0, 1, phT / .8f); if (phT >= .8f) phase = PH_PLAY; }
        else fadeK = 1;
    }

    // ---------------------------------------------------------------- friendly jellies
    void spawnPick(vec3 p) { Pick k; k.p = p; k.ph = rnd(0, 6.28f); picks.push_back(k); pickSpawned++; }
    void collectPick(int i) {
        Pick& k = picks[i]; if (k.state != 0) return; k.state = 1; k.flyT = 0; k.from = k.p;
        spark(k.p, V(.5f, 1, .95f), 14, 7); snd(S_HEAL, .45f, k.p.x / 20, 1.5f + pickGot * .05f);
    }
    int pickRay(vec3 o, vec3 d, float* tOut) const {
        int best_ = -1; float bt = 1e9f;
        for (size_t i = 0; i < picks.size(); i++) { const Pick& k = picks[i]; if (k.state != 0 || k.p.z > cam.z - 1) continue; vec3 oc = o - k.p; float r = 1.5f;
            float b = dot(oc, d), c = dot(oc, oc) - r * r, h = b * b - c; if (h < 0) continue; float t = -b - sqrtf(h); if (t > 0 && t < bt) { bt = t; best_ = (int)i; } }
        if (tOut) *tOut = bt; return best_;
    }
    void updatePicks(float dt, float dz) {
        if (phase == PH_PLAY && !intro && !demo) {   // the level's formations, as you reach them
            float far_ = level == 0 ? 300 : RUN_Z; float at = level == 0 ? (pickDist += dz) : runDist + dz;   // (the run's distance moves on in updatePillars)
            while (jNext < (int)jsp.size() && at >= jsp[jNext].d) { const JSpawn& s = jsp[jNext]; spawnPick(V(s.x, s.y, -far_ - (at - s.d))); jNext++; }
        }
        for (size_t i = 0; i < picks.size();) {
            Pick& k = picks[i]; k.t += dt;
            if (k.state == 0) { k.p.z += dz; if (alive && len(k.p - pp) < 1.7f) collectPick((int)i); }
            if (k.state == 1) {   // zips into you
                k.flyT += dt; float u = smooth(0, 1, k.flyT / .35f); k.p = mix(k.from, pp, u);
                if (k.flyT >= .35f) { k.state = 2; pickGot++; score += 500LL * (loop + 1); { char n_[32], s_[32]; snprintf(n_, sizeof n_, "JELLY %d/%d", pickGot, pickTotal); snprintf(s_, sizeof s_, "+%lld", 500LL * (loop + 1)); notice(n_, V(.5f, 1, .95f), s_); } spark(pp, V(.5f, 1, .95f), 10, 5);
                    if (pickGot >= pickTotal) commNow(L_JELLYALL, NL(L_JELLYALL)); else chatter(L_JELLY, NL(L_JELLY), .35f); }
            }
            if (k.state == 2 || (k.state == 0 && k.p.z > cam.z + 3)) { picks[i] = picks.back(); picks.pop_back(); } else i++;
        }
    }

    // ---------------------------------------------------------------- pillars
    int pillarRay(vec3 o, vec3 d, float* tOut) const {   // vertical cylinders, from the sea up
        int best_ = -1; float bt = 1e9f; float a = d.x * d.x + d.z * d.z; if (a < 1e-8f) { if (tOut) *tOut = bt; return -1; }
        for (size_t i = 0; i < pils.size(); i++) { const Pillar& q = pils[i]; if (q.p.z > cam.z - 1) continue;
            float ox = o.x - q.p.x, oz = o.z - q.p.z, b = ox * d.x + oz * d.z, c = ox * ox + oz * oz - q.r * q.r, h = b * b - a * c; if (h < 0) continue;
            float t = (-b - sqrtf(h)) / a; if (t <= 0) continue; float y = o.y + d.y * t; if (y < SEA_Y || y > SEA_Y + q.top) continue;
            if (t < bt) { bt = t; best_ = (int)i; } }
        if (tOut) *tOut = bt; return best_;
    }
    void smashPillar(int i, vec3 at) {
        Pillar q = pils[i]; pils[i] = pils.back(); pils.pop_back();
        explode(V(q.p.x, at.y, q.p.z), false, V(.8f, .58f, .38f));
        for (int k = 0; k < 22; k++) { Debris d; d.p = V(q.p.x + rnd(-.6f, .6f), at.y + rnd(-6, 8), q.p.z + rnd(-.6f, .6f)); d.v = V(rnd(-9, 9), rnd(-2, 10), rnd(-4, 8)); d.axis = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); d.ang = 0; d.spin = rnd(2, 8); d.life = rnd(1.4f, 2.6f); d.size = rnd(.3f, .8f); d.col = mix(V(.80f, .58f, .38f), V(.60f, .40f, .26f), rnd()); de.push_back(d); }
        for (int k = 0; k < 12; k++) { Particle p; p.p = V(q.p.x, at.y + rnd(-4, 4), q.p.z); p.v = V(rnd(-5, 5), rnd(-2, 5), rnd(-2, 5)); p.col = V(.75f, .62f, .5f); p.life = p.max = rnd(.8f, 1.6f); p.size = rnd(1, 2.2f); p.drag = 1.5f; p.grav = -1; p.a = .45f; p.shape = G_SOFT; pa.push_back(p); }   // dust
        long long pts = 300LL * mult; score += pts; popup(V(q.p.x, at.y + 1.5f, q.p.z), V(1, .75f, .4f), "%lld", pts); chatter(L_BREAK, NL(L_BREAK), .3f);
    }
    void hitPillar(int i, vec3 at) {
        Pillar& q = pils[i];
        if (!q.brk) { spark(at, V(.8f, .75f, .7f), 2, 4); if (hitSnd <= 0) { snd(S_HIT, .12f, at.x / 20, .55f); hitSnd = .07f; } return; }   // grey stone just shrugs it off
        q.hp -= 1; q.flash = .06f; spark(at, V(1, .6f, .25f), 4, 7); if (hitSnd <= 0) { snd(S_HIT, .2f, at.x / 20, .75f); hitSnd = .05f; }
        if (q.hp <= 0) smashPillar(i, at);
    }
    void updatePillars(float dt, float dz) {
        if (level == 1 && !script && phase == PH_PLAY && !demo) {
            runDist += dz;
            while (rowNext < (int)rows.size() && runDist >= rows[rowNext].d) { if (rowNext == finalRow) commNow(L_FINAL, NL(L_FINAL)); spawnRow(rows[rowNext]); rowNext++; }
        }
        bool ahead = false;
        for (size_t i = 0; i < pils.size();) {
            Pillar& q = pils[i]; q.p.z += dz; q.flash -= dt; if (q.p.z < 2) ahead = true;
            if (!q.hit && alive && fabsf(q.p.z) < q.r + .5f && fabsf(pp.x - q.p.x) < q.r + CRAB_HW) {   // rock is rock: a barrel roll won't get you through it
                q.hit = true;
                if (invuln <= 0 && !god) { hurtBy = 1; pv.x += (pp.x < q.p.x ? -1.0f : 1.0f) * 12; hurtPlayer(); }
                if (q.brk) { smashPillar((int)i, pp); continue; }
            }
            if (q.p.z > cam.z + 20) { pils[i] = pils.back(); pils.pop_back(); } else i++;
        }
        if (level == 1 && !script && phase == PH_PLAY && !demo && rowNext >= (int)rows.size() && !ahead) endLevel();
    }
    void advanceComm() {   // finish typing, or skip to the next line
        if (comms.empty()) return; float full = strlen(comms[0].t) / TYPE_CPS; if (commT < full) commT = full; else commT = commDur(comms[0]);
    }
    void updateComms(float dt) {
        chatterCd -= dt; idleCd -= dt;
        if (idleCd <= 0 && alive && !demo) { idleCd = chatter(L_IDLE, NL(L_IDLE), 1) ? rnd(28, 45) : 4; }
        if (comms.empty()) return;
        commT += dt; const Line& l = comms[0]; int typed = tmin((int)strlen(l.t), (int)(commT * TYPE_CPS));
        for (int i = lastTyped; i < typed; i++) if (i % 2 == 0 && l.t[i] != ' ') { snd(S_BLIP, .13f, 0, WHO_PITCH[l.who] * rnd(.92f, 1.08f)); break; }
        lastTyped = typed;
        if (commT >= commDur(l)) { comms.erase(comms.begin()); commT = 0; lastTyped = 0; if (comms.empty() && intro) endIntro(); }
    }

    void reset() {
        mystic = false; pp = V(0, -1, 0); pv = V(0, 0, 0); rollA = pitchA = yawA = 0; rollT = 0; rollCd = 0; rollDir = 1; rollCharge = (float)ROLL_SEGS; zap = 1; zapCd = 0; zapFlash = 0; waveOn = false; invuln = 1.5f; hurtT = 0; fireCd = 0; clawOpen[0] = clawOpen[1] = 0; hp = START_HP; claw = 0; alive = true; deadT = 0; legMask = 63; lostLegs.clear();
        aim = V(0, 0, -1); shake = flash = 0; aimHit = -1; time = 0; scroll = 0; speed = 46; diff = 1; flowK = 1;
        en.clear(); gr.clear(); loose.clear(); bu.clear(); pa.clear(); de.clear(); be.clear(); pops.clear(); tl.clear(); streaks.clear();
        spawnT = 2.0f; nextHeavy = 85; streakAcc = 0; eshotSnd = grazeSnd = hitSnd = 0; wave = 0;
        score = 0; mult = 1; kills = grazes = 0; multT = 0; banner[0] = sub[0] = 0; bannerT = 0; note[0] = noteSub[0] = 0; noteT = 0; rg.clear(); ringsThrough = bulletsPopped = 0;
        comms.clear(); commT = 0; chatterCd = 0; idleCd = 30; intro = false; lastTyped = 0;
        script = nullptr; scriptT = 0; scriptNext = 0; mapRun = mapDone = false;
        look = 0; level = 0; loop = 0; phase = PH_PLAY; phT = 0; vd = 0; fadeK = 1; uw = 1; dark = 0; shafts.clear(); shaftAcc = 0; for (float z = -400; z < 0; z += 22) spawnShaft(z);
        props.clear(); propAcc = archAcc = 0; for (float z = -420; z < 0; z += 16) spawnProp(z); archAcc = 500;
        chests.clear(); chestDist = 0; chestNext = 0; coins = 0; aimChest = -1; for (int k = 0; k < CHESTS_PER_LEVEL; k++) chestAt[k] = 1e9f;   // placed when the level starts
        picks.clear(); pickGot = pickSpawned = 0; pickTotal = 0; pickDist = 0; jsp.clear(); jNext = 0; aimPick = -1; pils.clear(); rows.clear(); rowNext = 0; runDist = 0; aimPil = -1; hurtBy = 0;
        hazReset(0); golReset(); updateCam(0);
    }
    void say(const char* b, vec3 col, const char* s = "") { snprintf(banner, sizeof banner, "%s", b); snprintf(sub, sizeof sub, "%s", s); bannerT = 2.6f; bannerCol = col; }
    void snd(int id, float g, float pan = 0, float rate = 1) { if (au && !demo) au->play(id, g, pan, rate); }

    // ---------------------------------------------------------------- scenery
    void spawnProp(float z) {
        if (vd > 0) {   // the loading box: wireframes standing on the grid, and others floating, spinning
            Prop p; p.seed = rnd32(g_rng); p.uw = false; float side = rnd() < .5f ? -1.0f : 1.0f;
            if (rnd() < .5f) { p.type = 3; p.h = rnd(2.5f, 8); p.p = V(side * rnd(14, 70), SEA_Y + p.h, z); }
            else { p.type = 4; p.h = rnd(1.2f, 4.5f); p.p = V(side * rnd(11, 60), rnd(3, 30), z); if (p.p.y > 16) p.p.x = rnd(-50, 50); }
            props.push_back(p); return;
        }
        float r = rnd(); float side = rnd() < .5f ? -1.0f : 1.0f; Prop p; p.seed = rnd32(g_rng); p.h = 0; p.uw = true;   // every level is under water now
        if (r < .55f) { p.type = 0; p.p = V(side * rnd(30, 95), SEA_Y, z); p.h = p.uw ? rnd(8, 26) : rnd(12, 42); }
        else if (r < .85f) { p.type = 1; p.p = V(side * rnd(14, 45), SEA_Y, z); }
        else return;
        if (level == 1) { p.p.x = side * rnd(14, 60); p.p.y = canyonY(p.p.x, z - scroll) - .5f; if (p.type == 0) p.h *= .6f; }   // on the canyon's slopes
        props.push_back(p);
    }
    // a low reef close to the lane with a chest on top
    void spawnChest(float z, float x = 0) {
        float side = rnd() < .5f ? -1.0f : 1.0f; Prop p; p.type = 0; p.uw = true; p.chest = true; p.seed = rnd32(g_rng);
        p.p = V(x != 0 ? x : side * rnd(15, 23), SEA_Y, z); p.h = rnd(5, 10); props.push_back(p);
        Chest c; c.seed = p.seed; c.p = V(p.p.x, reefTop(p.p, p.h, p.seed), z); c.coinP = c.p; chests.push_back(c);
    }
    void hitChest(int i, vec3 at) {
        Chest& c = chests[i]; if (c.state != 0) return; c.hp -= 1; c.flash = .07f; spark(at, V(1, .85f, .3f), 4, 7);
        if (hitSnd <= 0) { snd(S_HIT, .2f, at.x / 20, .8f); hitSnd = .05f; }
        if (c.hp > 0) return;
        c.state = 1; c.openT = 0; vec3 top = c.p + V(0, CHEST_S, 0);
        for (int k = 0; k < 40; k++) { Particle q; q.p = top; q.v = norm(V(rnd(-1, 1), rnd(.4f, 1.6f), rnd(-1, 1))) * rnd(3, 11); q.col = mix(V(1, .8f, .25f), V(1, 1, .7f), rnd()); q.life = q.max = rnd(.5f, 1.2f); q.size = rnd(.2f, .55f); q.drag = 2; q.grav = -6; q.a = 1; q.shape = G_SOFT; pa.push_back(q); }
        TLight L; L.p = top; L.col = V(1, .75f, .3f) * 3.5f; L.r = 30; L.life = L.max = .7f; tl.push_back(L);
        snd(S_HEAL, .5f, c.p.x / 25, 1.3f); popup(top + V(0, 1.5f, 0), V(1, .85f, .3f), "TREASURE");
    }
    int chestRay(vec3 o, vec3 d, float* tOut) const {   // shut chests only, as a sphere round the box
        int best_ = -1; float bt = 1e9f;
        for (size_t i = 0; i < chests.size(); i++) { const Chest& c = chests[i]; if (c.state != 0 || c.p.z > cam.z - 1) continue; float r = 1.15f * CHEST_S; vec3 oc = o - (c.p + V(0, .6f * CHEST_S, 0));
            float b = dot(oc, d), cc = dot(oc, oc) - r * r, h = b * b - cc; if (h < 0) continue; float t = -b - sqrtf(h); if (t > 0 && t < bt) { bt = t; best_ = (int)i; } }
        if (tOut) *tOut = bt; return best_;
    }
    void updateChests(float dt, float dz) {
        if (level == 0 && !script && !intro && !demo && chestNext < CHESTS_PER_LEVEL && (chestDist += dz) >= chestAt[chestNext]) { spawnChest(-420); chestNext++; }
        for (size_t i = 0; i < chests.size();) {
            Chest& c = chests[i]; c.p.z += dz; c.coinFrom.z += dz; c.flash -= dt;
            if (c.state == 1) {   // the lid flies open, the coin rises out spinning and hangs there a moment
                c.openT += dt; float u = smooth(0, 1, (c.openT - .1f) / .9f);
                c.coinP = c.p + V(0, CHEST_S * (.55f + 1.9f * u) + sinf(c.openT * 3) * .15f * u, 0);
                if (rnd() < dt * 14) spark(c.coinP + V(rnd(-1, 1), rnd(-1, 1), 0) * .9f, V(1, .9f, .5f), 1, 1.5f);
                if (c.openT > 1.9f) { c.state = 2; c.flyT = 0; c.coinFrom = c.coinP; snd(S_DIVE, .25f, c.p.x / 25, 1.8f); }
            } else if (c.state == 2) {   // then zips over to you
                c.flyT += dt; float u = smooth(0, 1, c.flyT / .55f);
                c.coinP = mix(c.coinFrom, pp, u) + V(0, sinf(u * PI) * 3, 0);
                if (c.flyT >= .55f) { c.state = 3; coins++; long long pts = 2500LL * coins; score += pts; popup(pp + V(0, 1.2f, 0), V(1, .85f, .3f), "+%lld", pts);
                    snd(S_HEAL, .6f, 0, 1.6f); spark(pp, V(1, .85f, .3f), 14, 6);
                    if (coins >= chestTotal()) commNow(L_CHEST3, NL(L_CHEST3)); else chatter(L_CHEST, NL(L_CHEST), .9f); }
            }
            if (c.p.z > cam.z + 40 && c.state != 1 && c.state != 2) { chests[i] = chests.back(); chests.pop_back(); } else i++;
        }
    }
    // goochie: in the canyon the surface sits well above the wall tops (they reach SEA_Y + CANYON_H + ~5), so they never touch it
    float surfY() const { return level == 1 ? SEA_Y + CANYON_H + 15 : SURF_Y; }
    void spawnShaft(float z) { for (int k = 0; k < 2; k++) { Shaft s; s.p = V(rnd(-80, 80), surfY(), z + rnd(-10, 10)); s.w = rnd(2.5f, 8); s.a = rnd(.16f, .38f); s.slant = rnd(4, 12); shafts.push_back(s); } }
    void updateScenery(float dt) {
        float dz = speed * flowK * dt;
        propAcc += dz; while (propAcc > 16) { propAcc -= 16; spawnProp(-420); }
        updateChests(dt, dz);
        updatePicks(dt, dz); updatePillars(dt, dz);
        archAcc += dz; if (archAcc > 1100 && vd <= 0) { archAcc = 0; Prop p; p.type = 2; p.p = V(rnd(-4, 4), SEA_Y, -420); p.h = 0; p.seed = rnd32(g_rng); p.uw = true; props.push_back(p); }
        uw = vd <= 0 && !look ? tmin(1.0f, uw + dt / 3) : tmax(0.0f, uw - dt / 3);   // the jungle looks are above water
        dark = damp(dark, (level == 1 && vd <= 0 && !look) ? 1.0f : 0.0f, 1.5f, dt);
        shaftAcc += dz; while (shaftAcc > 22) { shaftAcc -= 22; if (vd <= 0) spawnShaft(-400); }
        for (size_t i = 0; i < shafts.size();) { shafts[i].p.z += dz; if (shafts[i].p.z > cam.z + 30) { shafts[i] = shafts.back(); shafts.pop_back(); } else i++; }
        for (size_t i = 0; i < props.size();) { props[i].p.z += dz; if (props[i].p.z > cam.z + 40) { props[i] = props.back(); props.pop_back(); } else i++; }
        streakAcc += dt; while (streakAcc > .025f) { streakAcc -= .025f; float x = rnd(-45, 45), y = rnd(-8, 22); if (fabsf(x) < 6 && y < 8) continue; streaks.push_back(V(x, y, -220)); }
        for (size_t i = 0; i < streaks.size();) { streaks[i].z += dz * 1.5f; if (streaks[i].z > cam.z) { streaks[i] = streaks.back(); streaks.pop_back(); } else i++; }
    }

    // ---------------------------------------------------------------- the player
    Xf crabXf() const { Xf x = xfAt(pp); x = xfRot(x, V(0, 1, 0), yawA); x = xfRot(x, V(1, 0, 0), pitchA); x = xfRot(x, V(0, 0, 1), rollA); return x; }
    bool vulnerable() const { return alive && invuln <= 0 && rollT <= 0 && !god; }
    void updateCam(float dt) {
        shake = tmax(0.0f, shake - dt * 2.2f); float s = shake * shake;
        cam = V(pp.x * CAM_FOLLOW_X + rnd(-1, 1) * s * .35f, pp.y * CAM_FOLLOW_Y + CAM_UP + rnd(-1, 1) * s * .35f, CAM_BACK);
    }
    void updatePlayer(float dt, const Input& in) {
        rollCd -= dt; invuln -= dt; hurtT -= dt; fireCd -= dt; zapCd -= dt; zapFlash = tmax(0.0f, zapFlash - dt); for (int i = 0; i < 2; i++) clawOpen[i] = tmax(0.0f, clawOpen[i] - dt * 7);
        if (!alive) { deadT += dt; return; }
        vec3 want = V(in.mx, in.my, 0) * 15.0f;
        rollCharge = tmin((float)ROLL_SEGS, rollCharge + dt / ROLL_REGEN);
        if (in.roll && rollCd <= 0 && rollT <= 0 && rollCharge >= 1) { rollT = ROLL_T; rollCd = ROLL_CD; rollCharge -= 1; rollDir = in.mx < -.1f ? -1.0f : in.mx > .1f ? 1.0f : (rnd() < .5f ? -1.0f : 1.0f); pv.x += rollDir * 14; snd(S_ROLL, .5f, rollDir * .4f); }
        if (rollT > 0) { rollT -= dt; want = want * 1.4f; }
        pv = damp(pv, want, 9, dt); pp += pv * dt;
        {   // the legs trail against your motion (and always a bit backward, swimming forward), lagging a little behind it
            vec3 tgt = V(clampf(-pv.x * .055f, -.75f, .75f), clampf(-pv.y * .04f, -.35f, .5f), .22f + clampf(fabsf(pv.x) + fabsf(pv.y), 0, 14) * .012f);
            legDrag = damp(legDrag, tgt, 7, dt);
        }
        updateLegs(dt);
        if (pp.x < -PX) { pp.x = -PX; pv.x = 0; } if (pp.x > PX) { pp.x = PX; pv.x = 0; }
        if (pp.y < PY0) { pp.y = PY0; pv.y = 0; } if (pp.y > PY1) { pp.y = PY1; pv.y = 0; }
        float barrel = rollT > 0 ? -rollDir * 2 * PI * smooth(0, 1, 1 - rollT / ROLL_T) : 0;
        rollA = damp(rollA, -pv.x * .05f, 10, dt);
        pitchA = damp(pitchA, pv.y * .035f, 10, dt);
        yawA = damp(yawA, -in.aim.x * .25f, 8, dt);
        curBarrel = barrel;
    }
    float curBarrel = 0;
    // keep as many legs on as there are hearts: knock off a random one per heart lost, regrow a random one per heart mended
    void updateLegs(float dt) {
        int have = 0; for (int b = 0; b < 6; b++) if (legMask & (1 << b)) have++;
        int want = clampi(hp * 2, 0, 6);   // two legs per shell, so the starting 3 shells keep all six
        while (have > want) {
            int k = rndi(have), b = 0; for (; b < 6; b++) if (legMask & (1 << b)) { if (k-- == 0) break; }
            legMask &= ~(1 << b); have--;
            float s = b >= 3 ? 1.0f : -1.0f; Xf cx = crabDrawXf();
            LostLeg L; L.p = cx(V(s * .78f, -.10f, -.05f + (b % 3) * .26f)); L.v = pv * .3f + V(s * rnd(3, 6), rnd(2, 4), rnd(6, 10));
            L.axis = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); L.ang = 0; L.spin = rnd(6, 12); L.life = 2.5f;
            L.side = s;   // it points out the side it came off
            lostLegs.push_back(L);
            for (int j = 0; j < 4; j++) { Particle q; q.p = L.p; q.v = V(rnd(-2, 2), rnd(0, 3), rnd(-1, 3)); q.col = V(.75f, .9f, 1); q.life = q.max = .6f; q.size = .25f; q.drag = 1; q.grav = -4; q.a = .7f; q.shape = G_SOFT; pa.push_back(q); }   // a puff of bubbles
        }
        while (have < want) { int k = rndi(6 - have), b = 0; for (; b < 6; b++) if (!(legMask & (1 << b))) { if (k-- == 0) break; } legMask |= 1 << b; have++; }
        // bubble trails (goochie): little strings of bubbles peel off the claw tips, the back corners of the shell and the
        // feet that are still on, stream back past you and wobble upward. Under water only.
        if (alive && uw > .5f && vd <= 0) {
            bubbleAcc += dt; Xf cx = crabDrawXf();
            while (bubbleAcc > .03f) { bubbleAcc -= .03f;
                vec3 at; int pick = rndi(10);
                if (pick < 3) at = crabClawTip(pick & 1) + V(0, 0, .5f);
                else if (pick < 6) at = V((pick & 1) ? .62f : -.62f, .12f, .62f);
                else { int b = rndi(6); if (!(legMask & (1 << b))) continue; float s = b >= 3 ? 1.0f : -1.0f, z = -.05f + (b % 3) * .26f;
                    at = V(s * 1.40f, -.48f, z + .14f) + legDrag * (1 + (b % 3) * .25f); }
                Particle q; q.p = cx(at) + V(rnd(-.05f, .05f), rnd(-.05f, .05f), 0); q.v = pv * .2f + V(rnd(-.3f, .3f), rnd(.2f, .9f), rnd(14, 20));
                q.col = V(.75f, .95f, 1); q.life = q.max = rnd(.45f, .8f); q.size = rnd(.07f, .15f); q.drag = .8f; q.grav = 2.5f; q.a = .75f; q.shape = G_RING; pa.push_back(q); }
        }
        for (size_t i = 0; i < lostLegs.size();) { LostLeg& L = lostLegs[i]; L.life -= dt; L.v.y -= 6 * dt; L.v = L.v * (1 - tmin(1.0f, 1.2f * dt)); L.v.z += 10 * dt; L.p += L.v * dt; L.ang += L.spin * dt;
            if (L.life <= 0 || L.p.y < SEA_Y) { lostLegs[i] = lostLegs.back(); lostLegs.pop_back(); continue; } i++; }
    }
    Xf crabDrawXf() const { Xf x = xfAt(pp + launchOff()); x = xfRot(x, V(0, 1, 0), yawA); x = xfRot(x, V(1, 0, 0), pitchA); x = xfRot(x, V(0, 0, 1), rollA + curBarrel); return x; }
    void hurtPlayer() {
        hp--; invuln = 1.8f; hurtT = .5f; shake = tmin(1.6f, shake + .9f); mult = 1; multT = 0; snd(S_HURT, .8f, pp.x / 12);
        for (int i = 0; i < 6; i++) { Debris d; d.p = pp; d.v = V(rnd(-6, 6), rnd(2, 8), rnd(-2, 4)); d.axis = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); d.ang = 0; d.spin = rnd(5, 12); d.life = 1.5f; d.size = .14f; d.col = V(.93f, .32f, .12f); de.push_back(d); }
        for (Bullet& b : bu) if (b.p.z > -16 && b.fade == 0) { spark(b.p, b.col, 2, 3); b.fade = .001f; }   // a breather
        if (hp <= 0) { alive = false; deadT = 0; explode(pp, true, V(1, .4f, .1f)); snd(S_OVER, .8f); if (score > best) best = score; commNow(L_DEAD, NL(L_DEAD)); }
        else if (hp == 2) commNow(L_LOW, NL(L_LOW)); else if (hurtBy == 1) { chatterCd = 0; if (jungleGround(look)) chatter(L_DODGEHIT, NL(L_DODGEHIT), .9f); else chatter(L_PILLARHIT, NL(L_PILLARHIT), .9f); }
        else if (!chatter(L_HURT, NL(L_HURT), .8f) && comms.empty()) { chatterCd = 0; chatter(L_HURT, NL(L_HURT), .5f); }
        hurtBy = 0;
    }
    int raycast(vec3 o, vec3 d, float* tOut) const {
        int best_ = -1; float bt = 1e9f;
        for (size_t i = 0; i < en.size(); i++) { const Enemy& e = en[i]; if (!e.alive || e.p.z > cam.z - 1) continue; vec3 oc = o - e.p; float b = dot(oc, d), c = dot(oc, oc) - e.r * e.r, h = b * b - c; if (h < 0) continue;
            float t = -b - sqrtf(h); if (t < 0) t = -b + sqrtf(h); if (t > 0 && t < bt) { bt = t; best_ = (int)i; } }
        if (tOut) *tOut = bt; return best_;
    }
    void fire(const Input& in) {
        float t = 1e9f, tc = 1e9f, tj = 1e9f, tp = 1e9f; aimHit = raycast(cam, in.aim, &t); aimChest = chestRay(cam, in.aim, &tc); aimPick = pickRay(cam, in.aim, &tj); aimPil = pillarRay(cam, in.aim, &tp);
        float th = 1e9f, tg = 1e9f; aimHaz = hazRay(cam, in.aim, &th, &aimHazSub); aimGol = golemRay(cam, in.aim, &tg);
        if (aimHit < 0) t = 1e9f; if (aimChest < 0) tc = 1e9f; if (aimPick < 0) tj = 1e9f; if (aimPil < 0) tp = 1e9f; if (aimHaz < 0) th = 1e9f; if (!aimGol) tg = 1e9f;
        float bt = tmin(tmin(tmin(t, tc), tmin(tj, tp)), tmin(th, tg));   // whatever the beam meets first takes it
        if (bt >= 1e9f) { aimHit = aimChest = aimPick = aimPil = aimHaz = -1; aimGol = 0; }
        else { if (t != bt) aimHit = -1; if (tc != bt) aimChest = -1; if (tj != bt) aimPick = -1; if (tp != bt) aimPil = -1; if (th != bt) aimHaz = -1; if (tg != bt) aimGol = 0; t = bt; }
        hazLocked = hazLock();
        if (alive && in.fire2 && zapCd <= 0 && zap >= ZAP_COST) zapFire(in, bt < 1e9f ? t : 300);
        if (!alive || !in.fire || fireCd > 0) return;
        fireCd = .085f; claw ^= 1; clawOpen[claw] = 1;
        vec3 tip = crabDrawXf()(crabClawTip(claw)), end = bt < 1e9f ? cam + in.aim * t : cam + in.aim * 300;
        if (aimChest >= 0) hitChest(aimChest, end);
        if (aimPick >= 0) collectPick(aimPick);
        if (aimPil >= 0) hitPillar(aimPil, end);
        shootSpecial(1, end, false);
        Beam b; b.a = tip; b.b = end; b.col = LASER_COL; b.life = b.max = .09f; b.w = .16f; be.push_back(b);
        TLight L; L.p = tip; L.col = LASER_COL * 2.5f; L.r = 7; L.life = L.max = .06f; tl.push_back(L);
        snd(S_LASER, .16f, tip.x / 12, rnd(.95f, 1.05f));
        if (aimHit >= 0) damageEnemy(aimHit, 1, end);
        // goochie: the M1 laser no longer touches bullets: that's the zap's job now
    }
    // the things in the lane and the golem take a hit
    void shootSpecial(float dmg, vec3 at, bool zapped) {
        if (aimHaz >= 0) hitHaz(aimHaz, aimHazSub, dmg, at, zapped);
        if (aimGol == 1) hitGolem(dmg, at); else if (aimGol >= 3) hitGolHead(aimGol - 3, dmg, at);
        else if (aimGol == 2) { spark(at, V(1, .6f, .3f), 2, 5); if (hitSnd <= 0) { snd(S_HIT, .12f, at.x / 20, .5f); hitSnd = .07f; } }   // just rock
    }
    // goochie: Q, the FLASH WAVE: only with a full ZAP bar (it spends all of it). A white flash, then a huge glowing wall rushes
    // away down the lane; everything it passes is gone: every bullet, every enemy (big bosses just take a heavy blow)
    void startWave() {
        zap = 0; waveOn = true; waveZ = pp.z - 1; waveT = 0; for (Enemy& e : en) e.waved = false; gol.waved = false;
        flash = tmax(flash, .6f); shake = tmin(1.6f, shake + 1.0f); invuln = tmax(invuln, .6f);
        snd(S_BIGBOOM, .9f, 0, .8f); snd(S_CLEAR, .6f, 0, 1.3f);
        notice("FLASH WAVE", V(1, .95f, .5f), "everything goes");
        TLight L; L.p = pp; L.col = V(1, .95f, .7f) * 5; L.r = 90; L.life = L.max = .6f; tl.push_back(L);
    }
    void updateWave(float dt) {
        if (!waveOn) return;
        waveT += dt; float sp = 70 + 260 * tmin(1.0f, waveT * 1.5f); waveZ -= sp * dt;
        for (Bullet& q : bu) if (q.fade == 0 && q.popT <= 0 && q.p.z > waveZ) { q.popT = POP_BLINK_T; spark(q.p, V(1, 1, .8f), 2, 6); score += 5 * mult; bulletsPopped++; }
        for (size_t i = 0; i < en.size(); i++) { Enemy& e = en[i]; if (!e.alive || e.p.z <= waveZ || e.p.z > cam.z) continue;
            if (e.waved) continue; e.waved = true;
            bool big = e.type == E_HEAVY || e.maxhp >= 40; damageEnemy((int)i, big ? e.maxhp * .35f : e.hp + 999, e.p); }
        if (gol.on && !gol.waved && gol.at.z > waveZ) { gol.waved = true; gol.flash = .15f; hitGolem(gol.maxhp * .1f / (gol.rage ? .6f : 1.0f), golDia()); for (int i = 0; i < 3; i++) hitGolHead(i, 99, gol.head[i].p); }
        for (int i = (int)hz.size() - 1; i >= 0; i--) if (!hz[i].dead && hz[i].p.z > waveZ && hz[i].p.z < -2) { int k = hz[i].k; if (k == HZ_COCO || k == HZ_THIEF || k == HZ_VINES) { if (k == HZ_VINES) memset(hz[i].cell, 0, sizeof hz[i].cell); else hitHaz(i, 0, 99, hz[i].p, true); } else if (k == HZ_TOTEM) { hitHaz(i, 1, 99, hz[i].p, true); hitHaz(i, 2, 99, hz[i].p, true); } }
        if (waveZ < -340) waveOn = false;
    }
    // M2: the zap. A thick yellow beam to whatever the aim meets, wrapped in crackling lightning; it hits harder than the
    // laser and blasts every bullet along it (red ones too), plus a key shot's whole group
    void zapFire(const Input& in, float tEnd) {
        zap -= ZAP_COST; zapCd = ZAP_CD; claw ^= 1; clawOpen[claw] = 1;
        vec3 tip = crabDrawXf()(crabClawTip(claw)), end = cam + in.aim * tEnd;
        if (aimChest >= 0) hitChest(aimChest, end);
        if (aimPick >= 0) collectPick(aimPick);
        if (aimPil >= 0) hitPillar(aimPil, end);
        shootSpecial(3, end, true);
        Beam b; b.a = tip; b.b = end; b.col = V(1, .72f, .04f); b.life = b.max = .14f; b.w = 1.1f; be.push_back(b);   // the glow round it
        Beam c = b; c.col = V(1, .84f, .12f); c.w = .62f; c.shape = G_SOLIDBEAM; be.push_back(c);   // the solid yellow beam
        vec3 d = end - tip; float L = len(d); d = d * (1 / tmax(L, .001f));
        vec3 u = cross(d, V(0, 1, 0)); u = len(u) < .01f ? V(1, 0, 0) : norm(u); vec3 v = cross(u, d);
        int N = clampi((int)(L / 2.2f), 6, 40);
        for (int s = 0; s < 3; s++) {   // three strands of lightning twisting round it
            float a = rnd(0, 6.28f); vec3 prev = tip;
            for (int i = 1; i <= N; i++) { a += rnd(-1.6f, 1.6f); float f = i / (float)N, r = (i == N ? .4f : rnd(1.0f, 2.2f)) * (.4f + .6f * tmin(1.0f, f * 6));
                vec3 p = tip + d * (L * f) + (u * cosf(a) + v * sinf(a)) * r;
                Beam z; z.a = prev; z.b = p; z.col = s == 0 ? V(.55f, .75f, 1) : V(1, .9f, .3f); z.life = z.max = rnd(.1f, .14f); z.w = .15f; z.bolt = true; z.shape = G_SOLIDBEAM; be.push_back(z); prev = p; } }
        TLight Lt; Lt.p = tip; Lt.col = ZAP_COL * 3.5f; Lt.r = 11; Lt.life = Lt.max = .1f; tl.push_back(Lt);
        TLight Le = Lt; Le.p = end; Le.r = 9; tl.push_back(Le);
        spark(end, ZAP_COL, 4, 8);
        snd(S_LASER, .3f, tip.x / 12, rnd(.5f, .58f));
        if (aimHit >= 0) damageEnemy(aimHit, 3, end);
        int popped = 0; int hitVol[8]; int nv = 0;
        for (Bullet& q : bu) { if (q.fade > 0 || q.popT > 0) continue; vec3 oc = q.p - cam; float tt = dot(oc, in.aim); if (tt < 0 || tt > tEnd) continue;
            if (len(oc - in.aim * tt) < q.r + 1.1f) { q.popT = POP_BLINK_T; spark(q.p, ZAP_COL, 6, 7); score += 5 * mult; popped++; if (q.key && q.vol >= 0 && nv < 8) hitVol[nv++] = q.vol; } }
        for (Bullet& q : bu) { if (q.fade > 0 || q.popT > 0 || q.vol < 0) continue; bool in_ = false; for (int i = 0; i < nv; i++) in_ |= q.vol == hitVol[i]; if (!in_) continue;
            q.popT = POP_BLINK_T; score += 5 * mult; popped++; }
        if (popped) { bulletsPopped += popped; snd(S_GRAZE, .3f, 0, 1.6f); }
    }

    // ---------------------------------------------------------------- effects
    void spark(vec3 p, vec3 col, int n, float sp) {
        for (int i = 0; i < n; i++) { Particle q; q.p = p; q.v = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))) * rnd(.3f, 1) * sp; q.col = col; q.life = q.max = rnd(.2f, .45f); q.size = rnd(.15f, .35f); q.drag = 3; q.grav = 0; q.a = 1; q.shape = G_SOFT; pa.push_back(q); }
    }
    void explode(vec3 p, bool big, vec3 col) {
        int n = big ? 90 : 26; float sp = big ? 22.0f : 10.0f;
        for (int i = 0; i < n; i++) { Particle q; q.p = p; q.v = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))) * rnd(.2f, 1) * sp; q.col = mix(V(1, .75f, .3f), col, rnd(0, .6f)); q.life = q.max = rnd(.35f, big ? 1.4f : .8f); q.size = rnd(.3f, big ? 1.2f : .6f); q.drag = 2.5f; q.grav = -3; q.a = 1; q.shape = G_SOFT; pa.push_back(q); }
        Particle f; f.p = p; f.v = V(0, 0, 0); f.col = V(1, .8f, .5f); f.life = f.max = big ? .45f : .25f; f.size = big ? 12.0f : 4.0f; f.drag = 0; f.grav = 0; f.a = 1; f.shape = G_SOFT; pa.push_back(f);
        for (int i = 0; i < (big ? 16 : 6); i++) { Debris d; d.p = p; d.v = norm(V(rnd(-1, 1), rnd(-.3f, 1), rnd(-1, 1))) * rnd(4, big ? 20.0f : 12.0f); d.axis = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); d.ang = 0; d.spin = rnd(4, 14); d.life = rnd(1.0f, 2.2f); d.size = rnd(.12f, big ? .6f : .3f); d.col = col * rnd(.5f, 1); de.push_back(d); }
        TLight L; L.p = p; L.col = V(1, .6f, .3f) * (big ? 4.0f : 2.5f); L.r = big ? 70.0f : 26.0f; L.life = L.max = big ? .8f : .35f; tl.push_back(L);
        float near_ = 1 / (1 + len(p - cam) * .04f); shake = tmin(1.6f, shake + (big ? 1.3f : .3f) * near_);
        snd(big ? S_BIGBOOM : S_BOOM, (big ? .9f : .45f) * (.4f + .6f * near_), p.x / 25, rnd(.9f, 1.1f));
    }
    void popup(vec3 p, vec3 col, const char* f, ...) { Popup q; va_list a; va_start(a, f); vsnprintf(q.txt, sizeof q.txt, f, a); va_end(a); q.p = p; q.col = col; q.life = 1.1f; pops.push_back(q); }

    // ---------------------------------------------------------------- enemies
    void damageEnemy(int i, float dmg, vec3 at) {
        Enemy& e = en[i]; e.hp -= dmg; e.flash = .07f; spark(at, V(.5f, 1, .6f), 3, 6);
        if (hitSnd <= 0) { snd(S_HIT, .18f, at.x / 20); hitSnd = .05f; }
        if (e.hp <= 0) killEnemy(i, true);
    }
    void killEnemy(int i, bool byPlayer) {
        Enemy& e = en[i]; if (!e.alive) return; e.alive = false; Group& g = gr[e.group];
        if (e.type == E_MONKEY && e.state != ES_DIVE) dropLiana(e);
        explode(e.p, e.type == E_HEAVY, ETI[e.type].body);
        if (!byPlayer) { g.escaped++; return; }
        g.killed++; kills++;
        if (!waveOn) { if (zap < 1) zapFlash = .35f; zap = tmin(1.0f, zap + ZAP_KILL); }   // goochie: kills charge the zap (not the flash wave's own kills)
        int oldMult = mult; mult = multT > 0 ? tmin(mult + 1, 8) : tmax(mult, 1); multT = 2.5f; if (mult == 8 && oldMult < 8) chatter(L_CHAIN, NL(L_CHAIN), .8f);
        bool diving = e.state == ES_DIVE || e.state == ES_WIND; long long pts = (long long)ETI[e.type].score * mult * (diving ? 2 : 1); score += pts;
        popup(e.p + V(0, e.r, 0), diving ? V(1, .5f, .9f) : V(1, .95f, .6f), diving ? "%lld x2" : "%lld", pts);
        { Popup& q = pops.back(); q.arc = true; q.life = 3; q.vx = (rnd() < .5f ? -1 : 1) * rnd(.25f, .5f); }   // goochie: kill points fly off in an arch
        if (diving && e.type != E_HEAVY) chatter(L_DIVE, NL(L_DIVE), .25f);
        if (e.type == E_HEAVY) {
            int healed = tmin(2, MAX_HP - hp); hp += healed; snd(S_HEAL, .6f);
            int nb = 0; for (Bullet& b : bu) if (b.fade == 0) { spark(b.p, b.col, 1, 2); nb++; b.fade = .001f; } score += nb * 10;
            notice("BIG PUFFDAR POPPED", V(1, .8f, .3f), healed ? "shell mended" : "bullets cleared"); flash = .5f; commNow(L_BOSSDEAD, NL(L_BOSSDEAD));
            if (level == 0 && !demo && !script) endLevel();   // popping Big Puffdar ends the Coral Deep (an editor level ends at its END keyframe)
        }
        if (g.killed == g.n && g.n > 1) { long long bonus = 250LL * g.n * mult; score += bonus; char b[64]; snprintf(b, sizeof b, "+%lld", bonus); notice("FORMATION CLEAR", V(.5f, 1, .7f), b); snd(S_CLEAR, .5f); if (e.type != E_HEAVY) chatter(L_CLEAR, NL(L_CLEAR), .75f); }
    }
    static vec3 formOffset(int form, int i, int n, float t) { return formOffset0(form, i, n, t) * 1.55f; }
    static vec3 formOffset0(int form, int i, int n, float t) {
        float c = i - (n - 1) * .5f;
        switch (form) {
        case F_LINE: return V(c * 4.4f, 0, 0);
        case F_V: { int k = (i + 1) / 2; float s = i == 0 ? 0.0f : (i & 1) ? -1.0f : 1.0f; return V(s * k * 3.8f, k * 1.7f, -k * 2.5f); }
        case F_ARC: { float a = (n > 1 ? i / (float)(n - 1) - .5f : 0) * 2.3f; return V(sinf(a) * 12, 5 - cosf(a) * 5, 0); }
        case F_GRID: { int cols = (n + 1) / 2, r = i / cols, cc = i % cols; return V((cc - (cols - 1) * .5f) * 4.6f, r * 4.2f - 2, r * -3.0f); }
        case F_CIRCLE: { float a = i * 2 * PI / n + t * .7f; return V(cosf(a) * 7.5f, sinf(a) * 5.0f, 0); }
        case F_COLUMN: return V(sinf(t * 1.2f + i * .7f) * 2.5f, c * 3.0f, 0);
        case F_DIAMOND: { static const float D[9][2] = { {0,4}, {-4,0}, {4,0}, {0,-4}, {0,0}, {-8,0}, {8,0}, {0,8}, {0,-8} }; int k = i % 9; return V(D[k][0], D[k][1] * .8f, 0); }
        case F_WAVE: return V(c * 3.8f, sinf(t * 2 + i * .8f) * 2.2f, 0);
        }
        return V(0, 0, 0);
    }
    vec3 station(const Enemy& e) const {
        const Group& g = gr[e.group];
        if (e.type == E_HEAVY) return g.center + V(0, sinf(time * .8f) * .6f, 0);
        vec3 s = g.heavy ? g.center + formOffset(g.form, e.idx, g.n - 1, g.t) + V(0, 11, 12) : g.center + formOffset(g.form, e.idx, g.n, g.t);
        if (e.type != E_HEAVY) s += V(sinf(time * 1.3f + e.idx) * .4f, cosf(time * 1.7f + e.idx * 1.3f) * .3f, 0);
        if (ETI[e.type].evade && e.type != E_MONKEY) s += V(sinf(time * 2.6f + e.idx * 2.1f) * 2.6f, sinf(time * 3.3f + e.idx) * .8f, 0);   // the foxes dart about
        return s;
    }
    // goochie: coconut monkeys swing on lianas hung from somewhere up out of sight above their place in the formation. They
    // come sweeping down from one side on them, swing to and fro while they throw, and let go to dive at you
    static constexpr float LIANA = 44;
    vec3 lianaTop(const Enemy& e) const { return station(e) + V(0, LIANA, 0); }
    float lianaAng(const Enemy& e, float at) const {
        float a = .20f * sinf(at * 1.75f + e.idx * .45f); if (e.state != ES_ENTER) return a;
        float u = smooth(0, 1, (e.t + (at - time) - e.enterDelay) / e.enterDur), sd = (e.group & 1) ? 1.0f : -1.0f; return a * u + sd * 1.6f * (1 - u); }
    vec3 lianaPos(const Enemy& e) const { float a = lianaAng(e, time); return lianaTop(e) + V(sinf(a), -cosf(a), 0) * LIANA; }
    struct Loose { vec3 top; float a, av, t; u32 seed; };   // a liana nobody's holding: swings on for a moment and is drawn up out of sight
    std::vector<Loose> loose;
    void dropLiana(const Enemy& e) { if (e.state == ES_ENTER && e.t < e.enterDelay) return; Loose l; l.top = lianaTop(e); vec3 d = e.p - l.top; l.a = atan2f(d.x, -d.y); l.av = (lianaAng(e, time + .02f) - lianaAng(e, time - .02f)) / .04f; l.t = 0; l.seed = (u32)(e.idx * 7 + e.group * 13); loose.push_back(l); }
    void addGroup(int type, int n, int form, int entry, vec3 base, float hold, bool heavy) {
        if (!heavy) { hold *= ETI[type].dive; if (ETI[type].entry >= 0) entry = ETI[type].entry; }
        Group g; g.form = form; g.n = n; g.killed = g.escaped = 0; g.type = type; g.entry = entry; g.base = base; g.center = base; g.t = 0; g.hold = hold; g.sway = heavy ? 2.0f : rnd(2, 5); g.active = true; g.heavy = heavy;
        int gi = (int)gr.size(); gr.push_back(g); float hpK = 1 + (diff - 1) * (heavy ? .25f : .15f);
        for (int i = 0; i < n; i++) {
            Enemy e; memset(&e, 0, sizeof e); e.type = heavy && i == 0 ? E_HEAVY : type; e.group = gi; e.idx = heavy ? (i == 0 ? 0 : i - 1) : i; e.state = ES_ENTER; e.t = 0; e.alive = true;
            e.maxhp = e.hp = ETI[e.type].hp * hpK; e.r = ETI[e.type].r; e.enterDelay = (heavy && i == 0) ? .6f : e.idx * .14f; e.enterDur = e.type == E_HEAVY ? 3.2f : rnd(1.9f, 2.3f);
            e.diveDelay = e.type == E_HEAVY ? 0 : e.idx * .45f + rnd(0, .3f); e.fireCd = rnd(.3f, 1.2f); e.phase = rnd(0, 6.28f); e.face = V(0, 0, 1);
            vec3 st = e.type == E_HEAVY ? base : base + formOffset(form, e.idx, heavy ? n - 1 : n, 0); float sgn = rnd() < .5f ? -1.0f : 1.0f;
            int ent = e.type == E_HEAVY ? EN_FAR : entry;
            switch (ent) {
            case EN_FAR: e.spawn = st + V(0, 4, -150); e.ctrl = (st + e.spawn) * .5f + V(sgn * 14, 8, 0); break;
            case EN_LEFT: e.spawn = V(-75, st.y + 6, st.z - 20); e.ctrl = V(-8, st.y - 5, st.z + 14); break;
            case EN_RIGHT: e.spawn = V(75, st.y + 6, st.z - 20); e.ctrl = V(8, st.y - 5, st.z + 14); break;
            case EN_TOP: e.spawn = V(st.x * 1.6f, 48, st.z - 10); e.ctrl = V(st.x, st.y + 3, st.z + 18); break;
            default: e.spawn = V(st.x, SEA_Y - 5, st.z + 4); e.ctrl = V(st.x, st.y - 4, st.z + 10); break;
            }
            e.p = e.spawn; en.push_back(e);
        }
        if (heavy) { gr[gi].n = n; }
    }
    void spawnGroup() {
        wave++;
        // the Coral Deep: the originals, and the sea's own creatures joining in as you go deeper
        int pool[10]; int np = 0; pool[np++] = E_DART; if (time > 8) pool[np++] = E_PIRANHA; if (time > 14) pool[np++] = E_SPIN; if (time > 22) pool[np++] = E_URCHIN;
        if (time > 30) pool[np++] = E_JELLY; if (time > 34) pool[np++] = E_MANTIS; if (time > 38) pool[np++] = E_EEL; if (time > 46) pool[np++] = E_LANCE; if (time > 56) pool[np++] = E_HERMIT; if (time > 66) pool[np++] = E_ANGLER;
        int type = rnd() < .4f ? pool[np - 1] : pool[rndi(np)];
        int n = ETI[type].n0 + rndi(ETI[type].nr); n += (int)tmin(3.0f, (diff - 1) / 2);
        int form = rndi(F_NF); if (form == F_DIAMOND) n = tmin(n, 9); if (form == F_CIRCLE && n < 4) n = 4;
        int entry = rndi(EN_NT);
        vec3 base = V(rnd(-6, 6), rnd(1, 5), -rnd(40, 48));
        float hold = rnd(6.5f, 9) - tmin((diff - 1) * .35f, 2.5f);
        addGroup(type, n, form, entry, base, hold, false);
        (void)FORM_NAME;   // waves arrive unannounced (goochie)
    }
    void spawnHeavy() {
        wave++; addGroup(E_DART, 5, F_LINE, EN_TOP, V(0, 3, -60), 22, true); say("!! BIG PUFFDAR !!", V(1, .4f, .2f), "it doesn't like you"); snd(S_WARN, .5f); commNow(L_BOSS, NL(L_BOSS), true);
    }
    // ---- editor levels: start one (t0: from part-way along its timeline), and run its keyframes
    void startScripted(const LevelDef* d, float t0 = 0) {
        en.clear(); gr.clear(); bu.clear(); pils.clear(); picks.clear(); chests.clear(); loose.clear();
        // goochie: themes 2..8 are the jungle looks (jungle.h): played as an above-water level 0 drawn as that look
        // 9.. are the other islands' levels (islands.h)
        look = d->theme >= 2 ? clampi(d->theme - 1, 1, THEME_N - 2) : 0; testProg = -1;
        script = d; scriptT = t0; level = look ? 0 : clampi(d->theme, 0, 1); intro = false; comms.clear(); commT = 0; spawnT = .8f; idleCd = 30; leaveBox(); golReset(); hazReset(t0); dodgeReset(t0);
    }
    void fireEvent(const LvEvent& e) {
        switch (e.type) {
        case EV_ENEMY: wave++; addGroup(fixKind(e.a), clampi(e.b, 1, 14), clampi(e.c, 0, F_NF - 1), clampi(e.d, 0, EN_NT - 1), V(clampf(e.x, -12, 12), clampf(e.y, -3, 8), -44), rnd(6.5f, 9) - tmin((diff - 1) * .35f, 2.5f), false); break;
        case EV_BOSS: spawnHeavy(); break;
        case EV_JELLY: {   // a jellyfish formation, far ahead, drifting in toward you
            int n = e.a == 0 ? 1 : clampi(e.b, 1, 16); const float z0 = -300;
            for (int k = 0; k < n; k++) { vec3 p = V(e.x, e.y, z0);
                if (e.a == 1) p.z -= k * 6;
                else if (e.a == 2) { float a = k * 2 * PI / n; p.x += cosf(a) * 2.4f; p.y += sinf(a) * 2.4f; }
                else if (e.a == 3) { p.x += rnd(-1.8f, 1.8f); p.y += rnd(-1.6f, 1.6f); p.z += rnd(-5, 5); }
                p.x = clampf(p.x, -PX, PX); p.y = clampf(p.y, PY0 + .3f, PY1 - .3f); spawnPick(p); }
        } break;
        case EV_CHEST: spawnChest(-420, e.x); break;
        case EV_PILLARS: { Row r; memset(&r, 0, sizeof r); for (int k = 0; k < SLOTS; k++) r.kind[k] = (u8)tmin(2, pillarSlot(e.a, k)); spawnRow(r); } break;
        case EV_TALK: { Line l = { clampi(e.a, 0, W_N - 1), e.text }; comm(l); } break;
        case EV_BANNER: say(e.text, V(1, .55f, .15f), ""); bannerT = 3; break;
        case EV_SPAWN: addHaz(clampi(e.a, 0, HZ_N - 1), e.x); break;
        case EV_GOLEM: spawnGolem(); break;
        case EV_END: endLevel(); break;
        }
    }
    void updateScript(float dt) {
        if (!script || demo || intro || phase != PH_PLAY || !alive) return;
        if (gol.on) return;   // the level's clock waits while the golem's up
        scriptT += dt;
        while (scriptNext < script->ev.size() && script->ev[scriptNext].t <= scriptT) { fireEvent(script->ev[scriptNext++]); if (gol.on) return; }
        updateHazSpawner(); updateDodge();
        if (phase == PH_PLAY && scriptT >= script->length) { bool any = false; for (const Enemy& e : en) if (e.alive) any = true; if (!any) endLevel(); }   // past the end and nothing left: done
    }
    void spawner(float dt) {
        int active = 0; bool heavyUp = false; for (Group& g : gr) if (g.active) { active++; if (g.heavy) heavyUp = true; }
        spawnT -= dt;
        // Big Puffdar comes once every jelly of the level has had its chance
        if (time >= nextHeavy && pickSpawned >= pickTotal && active <= 1 && !heavyUp) { spawnHeavy(); nextHeavy = time + 80; spawnT = 7; return; }
        int maxG = diff < 1.8f ? 1 : diff < 3.2f ? 2 : 3;
        if (active == 0 && spawnT > 1.2f) spawnT = 1.2f;
        if (spawnT <= 0 && active < maxG && !heavyUp) { spawnGroup(); spawnT = tmax(3.5f, 9.0f - diff * 1.0f); }
    }

    // ---- bullet patterns
    void shoot(vec3 p, vec3 dir, float sp, vec3 col, float r, float curl = 0, float accel = 0, float maxS = 40) {
        if (bu.size() > 2500) return; Bullet b; b.p = p + dir * 1.0f; b.v = dir * sp; b.r = r; b.curl = curl; b.accel = accel; b.maxS = maxS; b.age = 0; b.grazed = false; (void)col;
        b.vol = curVol; if (streamE) { b.vol = streamE->vol; b.key = streamE->volN++ == streamE->volKey; }
        // goochie: level 1 was too hard with everything unpoppable, so the old odds are back: besides the key, each shot can
        // be popped on its own unless it rolls hard (redP: few early on, most from the boss and in later levels). All look red.
        b.hard = !b.key && (forceHard || rnd() < redP); b.col = SHOT_RED; b.ring = curRing; bu.push_back(b);
    }
    // a volley fired all at once: everything shot between begin and end is one group, and one of them, at random, turns green
    int curVol = -1, volNext = 0; size_t volStart = 0; Enemy* streamE = nullptr;
    void beginVolley() { curVol = volNext++; volStart = bu.size(); }
    void endVolley() { size_t n = bu.size() - volStart; if (n > 0) { Bullet& k = bu[volStart + tmin(n - 1, (size_t)(rnd() * n))]; k.key = true; k.hard = false; } curVol = -1; }
    // a volley streamed over many frames: the green one is picked by count, somewhere in the first `expect` shots
    void startStream(Enemy& e, int expect) { e.vol = volNext++; e.volN = 0; e.volKey = tmin(expect - 1, (int)(rnd() * expect)); }
    static vec3 coneDir(vec3 axis, float ang, float cone) {
        vec3 R = norm(cross(axis, V(0, 1, 0))), U = cross(R, axis); return norm(axis * cosf(cone) + (R * cosf(ang) + U * sinf(ang)) * sinf(cone));
    }
    void fan(vec3 p, vec3 aimD, int n, float spread, float sp, vec3 col, float r) {
        vec3 R = norm(cross(aimD, V(0, 1, 0)));
        beginVolley(); for (int k = 0; k < n; k++) { float a = (k - (n - 1) * .5f) * spread; shoot(p, norm(aimD * cosf(a) + R * sinf(a)), sp, col, r); } endVolley();
    }
    void ring(vec3 p, vec3 axis, int n, float cone, float ph, float sp, vec3 col, float r, float curl = 0, float sp2 = 0) {
        beginVolley(); for (int k = 0; k < n; k++) shoot(p, coneDir(axis, ph + k * 2 * PI / n, cone), (sp2 > 0 && (k & 1)) ? sp2 : sp, col, r, curl); endVolley();
    }
    void wall(float z, float sp, vec3 col) {   // a sheet of bullets with one hole, where you are now
        float gx = pp.x + rnd(-1.2f, 1.2f), gy = pp.y + rnd(-1, 1); beginVolley();
        for (float x = -11; x <= 11.01f; x += 2.0f) for (float y = -5.5f; y <= 6.6f; y += 2.0f) { float dx = x - gx, dy = y - gy; if (dx * dx + dy * dy < 2.7f * 2.7f) continue; shoot(V(x, y, z), V(0, 0, 1), sp, col, .48f); }
        endVolley();
    }
    // seconds until this enemy next opens fire (0 while it's firing, big if it won't), mirroring enemyFire's timers
    float fireIn(const Enemy& e) const {
        if (!alive || e.state != ES_HOLD) return 99;
        float rate = tmin(1 + (diff - 1) * .12f, 2.0f), wait = tmax(0.0f, .5f - e.t);
        switch (ETI[e.type].base) {
        case FB_FAN: case FB_RING: case FB_WALL: case FB_FLOWER: case FB_STAR: case FB_BLADE: case FB_SURGE: case FB_ORBIT: return wait + tmax(0.0f, e.fireCd) / rate;
        case FB_CROSS: case FB_TWIN: case FB_HELIX: { if (wait > 0) return wait; float CY = ETI[e.type].base == FB_HELIX ? 3.2f : 3.6f, ON = ETI[e.type].base == FB_HELIX ? 1.8f : 2.4f, cyc = fmodf(e.patT, CY); return cyc < ON ? 99 : CY - cyc; }
        case FB_BURST: return e.burst > 0 ? 99 : wait + tmax(0.0f, e.fireCd) / rate;   // only the warning before, not the whole burst
        case FB_SPIRAL: { if (wait > 0) return wait; float cyc = fmodf(e.patT, 3.6f); return cyc < 2.4f ? 99 : 3.6f - cyc; }
        default: return 99;   // Big Puffdar never stops
        }
    }
    void enemyShotSound(vec3 p) { if (eshotSnd <= 0) { snd(S_ESHOT, .10f, p.x / 20, rnd(.9f, 1.15f)); eshotSnd = .07f; } }
    void enemyFire(Enemy& e, float dt) {
        float rate = tmin(1 + (diff - 1) * .12f, 2.0f), sp = tmin(1 + (diff - 1) * .05f, 1.45f);
        vec3 aimD = norm(pp - e.p), col = ETI[e.type].shot; float pt0 = e.patT; e.patT += dt;
        auto crossed = [&](float x) { return pt0 < x && e.patT >= x; };
        e.fireCd -= dt * rate;
        // how many of its shots can't be popped: few early on, most from the boss and from enemies in later levels
        redP = e.type == E_HEAVY ? tmin(.85f, .6f + .1f * loop) : tmin(.8f, .12f + .12f * level + .45f * loop);
        switch (ETI[e.type].base) {
        case FB_FAN: if (e.fireCd <= 0) { fan(e.p, aimD, diff > 3 ? 5 : 3, .085f, 14 * sp, col, .40f); e.fireCd = rnd(1.5f, 2.1f); enemyShotSound(e.p); } break;
        case FB_SPIRAL: { float cyc = fmodf(e.patT, 3.6f); if (cyc < 2.4f) { e.burstCd -= dt * rate; if (e.burstCd <= 0) { e.burstCd = .12f; e.phase += .45f; int arms = diff > 2.5f ? 3 : 2; vec3 ax = norm(mix(V(0, 0, 1), aimD, .7f));
              int cn = (int)(e.patT / 3.6f); if (cn != e.volCyc) { e.volCyc = cn; startStream(e, 15 * arms); }   // each spiral is one group
              streamE = &e; for (int k = 0; k < arms; k++) shoot(e.p, coneDir(ax, e.phase + k * 2 * PI / arms, .13f), 12 * sp, col, .40f); streamE = nullptr; enemyShotSound(e.p); } } } break;
        case FB_RING: if (e.fireCd <= 0) { int n = tmin(10 + (int)(diff * 2), 22); vec3 ax = norm(mix(V(0, 0, 1), aimD, .5f));
            forceHard = true; curRing = ringNext++; rg.push_back({ curRing, -1e9f, true }); ring(e.p, ax, n, .16f, rnd(0, 6.28f), 10.5f * sp, col, .42f, (e.burst & 1) ? .7f : -.7f); forceHard = false; curRing = -1; e.burst++; e.fireCd = 2.3f; enemyShotSound(e.p); } break;
        case FB_BURST:
            if (e.fireCd <= 0 && e.burst == 0) { e.burst = 5 + (diff > 3 ? 2 : 0); e.burstCd = 0; e.lock = aimD; startStream(e, e.burst); }   // each burst is one group
            if (e.burst > 0) { e.burstCd -= dt; if (e.burstCd <= 0) { streamE = &e; shoot(e.p, e.lock, 21 * sp, col, .32f); streamE = nullptr; e.burstCd = .075f; e.burst--; enemyShotSound(e.p); if (e.burst == 0) e.fireCd = 2.0f; } }
            break;
        case FB_WALL: if (e.fireCd <= 0) { wall(e.p.z + 3, 10 * sp, col); e.fireCd = rnd(4.2f, 5.2f); enemyShotSound(e.p); } break;
        case FB_FLOWER: if (e.fireCd <= 0) {   // petals: a fast tip, two slower sides, a slow heart, so each petal opens out as it flies
            int pet = diff > 2.5f ? 6 : 5; vec3 ax = norm(mix(V(0, 0, 1), aimD, .5f)); float ph = rnd(0, 6.28f); beginVolley();
            for (int k = 0; k < pet; k++) for (int j = 0; j < 4; j++) { float a = ph + k * 2 * PI / pet + (j == 1 ? -.16f : j == 2 ? .16f : 0);
                shoot(e.p, coneDir(ax, a, j == 3 ? .09f : j == 0 ? .2f : .16f), (j == 0 ? 11.5f : j == 3 ? 8.0f : 9.8f) * sp, col, .40f); }
            endVolley(); e.fireCd = 2.6f; enemyShotSound(e.p); } break;
        case FB_STAR: if (e.fireCd <= 0) {   // a ring whose shots fly wider and faster at five points: a star that grows
            int n = diff > 2.5f ? 40 : 30; vec3 ax = norm(mix(V(0, 0, 1), aimD, .5f)); float ph = rnd(0, 6.28f); beginVolley();
            for (int k = 0; k < n; k++) { float a = k * 2 * PI / n, pk = fabsf(cosf(a * 2.5f)), f = .5f + .5f * pk * pk * pk; shoot(e.p, coneDir(ax, ph + a, .08f + .16f * f), 10.5f * sp * (.75f + .25f * f), col, .38f); }
            endVolley(); e.fireCd = 2.8f; enemyShotSound(e.p); } break;
        case FB_BLADE: if (e.fireCd <= 0) {   // a flat sweeping bar of shots: flat ones you go over or under, upright ones you sidestep
            vec3 hs = norm(cross(aimD, V(0, 1, 0))), side = (e.burst & 1) ? norm(cross(hs, aimD)) : hs; int n = 19; beginVolley();
            for (int k = 0; k < n; k++) { float a = (k - (n - 1) * .5f) * .07f; shoot(e.p, norm(aimD * cosf(a) + side * sinf(a)), 12 * sp, col, .38f); }
            endVolley(); e.burst++; e.fireCd = 2.2f; enemyShotSound(e.p); } break;
        case FB_SURGE: if (e.fireCd <= 0) {   // a loose cloud that drifts out slowly, hangs, then rushes at you
            int n = diff > 2.5f ? 16 : 12; beginVolley();
            for (int k = 0; k < n; k++) shoot(e.p, coneDir(aimD, rnd(0, 6.28f), rnd(.04f, .3f)), 2.2f, col, .44f, 0, 9 * sp, 20 * sp);
            endVolley(); e.fireCd = 2.6f; enemyShotSound(e.p); } break;
        case FB_ORBIT: if (e.fireCd <= 0) {   // two rings curling opposite ways: they cross into a lattice
            int n = tmin(8 + (int)(diff * 1.5f), 16); vec3 ax = norm(mix(V(0, 0, 1), aimD, .5f)); float ph = rnd(0, 6.28f);
            ring(e.p, ax, n, .2f, ph, 9.5f * sp, col, .40f, 1.1f); ring(e.p, ax, n, .2f, ph + PI / n, 9.5f * sp, col, .40f, -1.1f); e.fireCd = 2.8f; enemyShotSound(e.p); } break;
        case FB_CROSS: case FB_TWIN: case FB_HELIX: {   // streams over a couple of seconds: a spinning sprinkler, twin counter-spirals, a corkscrew at you
            int b = ETI[e.type].base; float CY = b == FB_HELIX ? 3.2f : 3.6f, ON = b == FB_HELIX ? 1.8f : 2.4f, cyc = fmodf(e.patT, CY);
            if (cyc < ON) { e.burstCd -= dt * rate; if (e.burstCd <= 0) {
                vec3 ax = norm(mix(V(0, 0, 1), aimD, b == FB_HELIX ? 1.0f : .7f)); int cn = (int)(e.patT / CY); float step = b == FB_CROSS ? .1f : b == FB_TWIN ? .13f : .06f;
                if (cn != e.volCyc) { e.volCyc = cn; startStream(e, (int)(ON / step) * (b == FB_HELIX ? 2 : 4)); }
                streamE = &e;
                if (b == FB_CROSS) { e.phase += .14f; for (int k = 0; k < 4; k++) shoot(e.p, coneDir(ax, e.phase + k * PI * .5f, .17f), 11 * sp, col, .38f); }
                else if (b == FB_TWIN) { e.phase += .38f; e.phase2 -= .38f; for (int k = 0; k < 2; k++) { shoot(e.p, coneDir(ax, e.phase + k * PI, .14f), 11 * sp, col, .38f); shoot(e.p, coneDir(ax, e.phase2 + k * PI, .14f), 11 * sp, col, .38f); } }
                else { e.phase += .75f; for (int k = 0; k < 2; k++) shoot(e.p, coneDir(ax, e.phase + k * PI, .07f), 15 * sp, col, .34f); }
                streamE = nullptr; e.burstCd = step; enemyShotSound(e.p); } } } break;
        case FB_BOSS: {
            const float PL = 4.4f; if (e.patT >= PL) { e.patT -= PL; pt0 -= PL; e.pat = (e.pat + 1) % 4; e.volCyc = -1; }
            bool rage = e.hp < e.maxhp * .4f;
            if (e.pat == 0) { e.burstCd -= dt * rate; if (e.burstCd <= 0 && e.patT < 3.6f) { e.burstCd = rage ? .055f : .075f; e.phase += .30f; e.phase2 -= .30f;
                if (e.volCyc != 0) { e.volCyc = 0; startStream(e, 150); }   // the whole double spiral is one group
                streamE = &e; for (int k = 0; k < 2; k++) { shoot(e.p, coneDir(V(0, 0, 1), e.phase + k * PI, .19f), 11 * sp, V(1, .55f, .15f), .44f); shoot(e.p, coneDir(V(0, 0, 1), e.phase2 + k * PI, .19f), 11 * sp, V(1, .85f, .2f), .44f); } streamE = nullptr; enemyShotSound(e.p); } }
            if (e.pat == 1) { if (crossed(.2f) || crossed(1.7f) || (rage && crossed(3.2f))) { wall(e.p.z + 6, 12 * sp, V(.35f, .55f, 1)); enemyShotSound(e.p); } }
            if (e.pat == 2) { for (int k = 0; k < 4; k++) if (crossed(.3f + k * .8f)) { ring(e.p, V(0, 0, 1), rage ? 30 : 24, .21f, k * .13f, 9 * sp, V(.4f, 1, .5f), .42f, 0, 13 * sp); enemyShotSound(e.p); } }
            if (e.pat == 3) { for (int k = 0; k < 7; k++) if (crossed(.2f + k * .5f)) { fan(e.p + V(0, .5f, 2.5f), aimD, rage ? 9 : 7, .07f, 16 * sp, V(1, .3f, .25f), .40f); enemyShotSound(e.p); } }
        } break;
        }
    }
    void updateEnemies(float dt) {
        for (Group& g : gr) if (g.active) { g.t += dt; g.center = g.base + V(sinf(g.t * .4f) * g.sway, sinf(g.t * .55f) * 1.0f, 0); }
        for (size_t i = 0; i < en.size(); i++) {
            Enemy& e = en[i]; if (!e.alive) continue; e.t += dt; e.flash -= dt; e.spin += dt; Group& g = gr[e.group];
            if (!(e.state == ES_ENTER && e.t < e.enterDelay)) e.seen += dt;
            vec3 st = station(e), prev = e.p, faceT = V(0, 0, 1);
            if (e.state == ES_ENTER) {
                float u = smooth(0, 1, (e.t - e.enterDelay) / e.enterDur);
                if (e.type == E_MONKEY) { if (u > 0) e.p = lianaPos(e); faceT = norm(V(pp.x, pp.y, cam.z) - e.p); }
                else if (u > 0) { float a = 1 - u; e.p = e.spawn * (a * a) + e.ctrl * (2 * a * u) + st * (u * u); if (len(e.p - prev) > 1e-4f) faceT = norm(e.p - prev); }
                if (prev.y < SEA_Y && e.p.y >= SEA_Y) for (int k = 0; k < 14; k++) { Particle q; q.p = V(e.p.x, SEA_Y, e.p.z); q.v = V(rnd(-4, 4), rnd(6, 14), rnd(-3, 3)); q.col = V(.7f, .9f, 1); q.life = q.max = rnd(.5f, 1); q.size = rnd(.3f, .7f); q.drag = .5f; q.grav = -25; q.a = .8f; q.shape = G_SOFT; pa.push_back(q); }
                if (u >= 1) { e.state = ES_HOLD; e.t = 0; }
            } else if (e.state == ES_HOLD) {
                e.p = e.type == E_MONKEY ? lianaPos(e) : damp(e.p, st, 6, dt); faceT = norm(V(pp.x, pp.y, cam.z) - e.p) ;
                if (e.t > .5f && alive) enemyFire(e, dt);
                if (e.t > g.hold + e.diveDelay && !demo) { e.state = ES_WIND; e.t = 0; snd(S_DIVE, e.type == E_HEAVY ? .6f : .25f, e.p.x / 20, e.type == E_HEAVY ? .5f : 1); }
            } else if (e.state == ES_WIND) {
                e.p = (e.type == E_MONKEY ? lianaPos(e) : st) + V(rnd(-1, 1), rnd(-1, 1), 0) * .15f; faceT = norm(pp - e.p);
                if (e.t > (e.type == E_HEAVY ? 1.2f : .55f)) { if (e.type == E_MONKEY) dropLiana(e); e.state = ES_DIVE; e.t = 0; e.v = norm(pp - e.p) * 8; e.speed = 8; if (ETI[e.type].base == FB_FAN || ETI[e.type].base == FB_BURST) shoot(e.p, norm(pp - e.p), 18, ETI[e.type].shot, .4f); }
            } else {
                vec3 want = norm(pp - e.p); e.speed = tmin(e.speed + 45 * dt, ((e.type == E_HEAVY ? 26.0f : 36.0f) + diff * 2) * ETI[e.type].spd);
                vec3 d = norm(e.v); if (e.p.z < -7) d = norm(mix(d, want, tmin(1.0f, 2.6f * dt))); e.v = d * e.speed; e.p += e.v * dt; faceT = d;
                if (prev.z < 0 && e.p.z >= 0) { float f = -prev.z / (e.p.z - prev.z); vec3 x = prev + (e.p - prev) * f; float dx = x.x - pp.x, dy = x.y - pp.y;
                    if (sqrtf(dx * dx + dy * dy) < e.r * .65f + .55f && alive) { if (vulnerable()) hurtPlayer(); killEnemy((int)i, false); continue; } }
                if (e.p.z > cam.z + 3) { e.alive = false; g.escaped++; continue; }
            }
            e.face = norm(damp(e.face, faceT, 6, dt));
        }
        for (size_t i = 0; i < loose.size();) { Loose& l = loose[i]; l.t += dt; l.av += (-3.1f * sinf(l.a) - .5f * l.av) * dt; l.a += l.av * dt; if (l.t > 2.2f) { loose[i] = loose.back(); loose.pop_back(); } else i++; }
        for (Group& g : gr) if (g.active && g.killed + g.escaped >= g.n) g.active = false;
        if (en.size() > 64) { std::vector<Enemy> keep; keep.reserve(en.size()); for (Enemy& e : en) if (e.alive) keep.push_back(e); en.swap(keep); }
    }
    void updateBullets(float dt) {
        bool hurt = false;
        for (size_t i = 0; i < bu.size();) {
            Bullet& b = bu[i]; vec3 prev = b.p; b.age += dt;
            if (b.curl != 0) { float a = b.curl * dt, c = cosf(a), s = sinf(a); float x = b.v.x * c - b.v.y * s, y = b.v.x * s + b.v.y * c; b.v.x = x; b.v.y = y; }
            if (b.accel != 0) { float s = len(b.v), ns = clampf(s + b.accel * dt, 2, b.maxS); b.v = b.v * (ns / tmax(s, 1e-4f)); }
            b.p += b.v * dt; bool kill = false;
            if (b.fade > 0) { b.fade += dt / BULLET_FADE_T; if (b.fade >= 1) { bu[i] = bu.back(); bu.pop_back(); } else i++; continue; }
            if (b.popT > 0) { b.popT -= dt; if (b.popT <= 0) { spark(b.p, V(1, 1, 1), 3, 4); bu[i] = bu.back(); bu.pop_back(); } else i++; continue; }   // popped: harmless while it blinks
            if (prev.z < 0 && b.p.z >= 0 && alive) { float f = -prev.z / (b.p.z - prev.z); vec3 x = prev + (b.p - prev) * f; float dx = x.x - pp.x, dy = x.y - pp.y, d = sqrtf(dx * dx + dy * dy);
                // goochie: the hitbox is an ellipse over most of the shell (it was a small .3 circle in the middle), turned with the crab's roll
                float ra = -(rollA + curBarrel), cr = cosf(ra), sr = sinf(ra), lx = dx * cr - dy * sr, ly = dx * sr + dy * cr;
                float br = b.r * .8f, ex = lx / (HIT_RX + br), ey = ly / (HIT_RY + br);
                if (ex * ex + ey * ey < 1) { if (vulnerable() && !hurt) { hurt = true; kill = true; } }
                else if (d < 1.7f && !b.grazed) { b.grazed = true; grazes++; score += 10 * mult; if (grazes % 25 == 0) chatter(L_GRAZE, NL(L_GRAZE), .7f); spark(x, V(.8f, .9f, 1), 2, 3); if (grazeSnd <= 0) { snd(S_GRAZE, .2f, x.x / 10); grazeSnd = .04f; } } }
            if (kill || b.p.z > .3f || b.age > 14 || fabsf(b.p.x) > 90 || fabsf(b.p.y) > 70) b.fade = .001f;   // dissolve rather than pop
            i++;
        }
        // the jellies' red rings: when one reaches you and you're inside it, that's a bonus
        for (size_t k = 0; k < rg.size();) {
            RingGate& G_ = rg[k]; vec3 c = V(0, 0, 0); int n = 0;
            for (const Bullet& b : bu) if (b.ring == G_.id) { c += b.p; n++; }
            if (n < 3) { rg[k] = rg.back(); rg.pop_back(); continue; }
            c = c * (1.0f / n); float R = 0; for (const Bullet& b : bu) if (b.ring == G_.id) R += sqrtf((b.p.x - c.x) * (b.p.x - c.x) + (b.p.y - c.y) * (b.p.y - c.y)); R /= n;
            bool crossedNow = !G_.first && G_.prevZ < 0 && c.z >= 0; G_.first = false; G_.prevZ = c.z;
            if (crossedNow) {
                float dx = pp.x - c.x, dy = pp.y - c.y;
                if (alive && !hurt && phase == PH_PLAY && dx * dx + dy * dy < R * R * .8f) {
                    ringsThrough++; long long bonus = 300LL * mult; score += bonus; char s[32]; snprintf(s, sizeof s, "+%lld", bonus);
                    notice("RING BONUS", V(1, .45f, .35f), s); popup(pp + V(0, 1.2f, -2), V(1, .5f, .4f), "RING +%lld", bonus); snd(S_CLEAR, .35f, pp.x / 12, 1.25f);
                    for (const Bullet& b : bu) if (b.ring == G_.id) spark(b.p, V(1, .6f, .4f), 2, 4);
                }
                rg[k] = rg.back(); rg.pop_back(); continue;
            }
            k++;
        }
        if (hurt) hurtPlayer();
    }
    void updateFx(float dt) {
        for (size_t i = 0; i < pa.size();) { Particle& q = pa[i]; q.life -= dt; if (q.life <= 0) { pa[i] = pa.back(); pa.pop_back(); continue; } q.v = q.v * expf(-q.drag * dt); q.v.y += q.grav * dt; q.p += q.v * dt; i++; }
        for (size_t i = 0; i < de.size();) { Debris& d = de[i]; d.life -= dt; d.v.y -= 22 * dt; d.p += d.v * dt; d.ang += d.spin * dt;
            if (d.p.y < SEA_Y) { for (int k = 0; k < 3; k++) { Particle q; q.p = d.p; q.v = V(rnd(-2, 2), rnd(3, 8), rnd(-2, 2)); q.col = V(.75f, .9f, 1); q.life = q.max = .5f; q.size = .3f; q.drag = .5f; q.grav = -20; q.a = .7f; q.shape = G_SOFT; pa.push_back(q); } d.life = 0; }
            if (d.life <= 0) { de[i] = de.back(); de.pop_back(); continue; } i++; }
        for (size_t i = 0; i < be.size();) { be[i].life -= dt; if (be[i].life <= 0) { be[i] = be.back(); be.pop_back(); continue; } i++; }
        for (size_t i = 0; i < tl.size();) { tl[i].life -= dt; if (tl[i].life <= 0) { tl[i] = tl.back(); tl.pop_back(); continue; } i++; }
        for (size_t i = 0; i < pops.size();) { pops[i].life -= dt; pops[i].age += dt; if (!pops[i].arc) pops[i].p.y += dt * 1.5f; if (pops[i].life <= 0) { pops[i] = pops.back(); pops.pop_back(); continue; } i++; }
    }
    void update(float dt, const Input& in) {
        if (mystic) { en.clear(); bu.clear(); picks.clear(); chests.clear(); }   // goochie: the title has no one but the crab
        // the loading box drifts by slowly (goochie); dead, the level eases to a stop (goochie: "stop scrolling the level when you die")
        flowK = !alive && !mystic ? damp(flowK, 0.0f, 4.0f, dt) : damp(flowK, phase == PH_LOAD ? .3f : flowBoost > 0 ? 1.4f : 1.0f, 2.5f, dt);   // flowBoost: through a speed ring
        time += dt; diff = 1 + time / 45; scroll += speed * flowK * dt; eshotSnd -= dt; grazeSnd -= dt; hitSnd -= dt; bannerT -= dt; noteT -= dt; flash = tmax(0.0f, flash - dt * 2);
        multT -= dt; if (multT <= 0) mult = 1;
        updatePlayer(dt, in); updateCam(dt); aim = in.aim; fire(in);
        if (in.super && alive && !waveOn && zap >= 1) startWave();
        updateWave(dt);
        if (!demo && alive && !intro && phase == PH_PLAY && level == 0 && !script) spawner(dt);
        updateScript(dt);
        updateFlow(dt); updateComms(dt);
        updateHaz(dt); updateGolem(dt); updateEnemies(dt); updateBullets(dt); updateFx(dt); updateScenery(dt);
        if (au) { au->intensity = clampf((float)bu.size() / 120.0f + (alive ? .2f : 0), 0, 1); au->deep = level == 0 && !look ? 1.0f : 0.0f; }
    }

    // ---------------------------------------------------------------- drawing
    void draw(FrameDesc& F) {
        F.cam = cam; F.scroll = scroll; F.uw = uw;
        std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow;
        if (look >= ISL_LOOK0 && vd <= .5f) drawIslandLook(F, look, scroll, time, cam, prog());
        else if (look && vd <= .5f) drawJungleLook(F, look, scroll, time, cam);   // a jungle look instead of the sea (not in the loading box)
        else if (vd > .5f) {   // the loading box: a black floor ruled with a neon grid that rushes at you
            sheet(o, SEA_Y - .03f, -1100, cam.z + 5, 1400, M_EMIT);   // (sheet's vertices are black: an unlit black floor)
            const float GS = 8; float off = fmodf(scroll, GS);
            const vec3 TEAL = V(.1f, .95f, .85f), NAVY = V(.12f, .22f, .75f);   // goochie: a glowing teal grid and a navy horizon glow
            for (float x = -128; x <= 128.01f; x += GS) { beam(g, V(x, SEA_Y, -420), V(x, SEA_Y, cam.z + 2), .07f, TEAL, .7f, cam); beam(g, V(x, SEA_Y + .02f, -420), V(x, SEA_Y + .02f, cam.z + 2), .45f, TEAL, .16f, cam); }
            for (float z = -416 + off; z < cam.z + 2; z += GS) { beam(g, V(-130, SEA_Y, z), V(130, SEA_Y, z), .07f, TEAL, .65f, cam); beam(g, V(-130, SEA_Y + .02f, z), V(130, SEA_Y + .02f, z), .45f, TEAL, .15f, cam); }
            for (int k = 0; k < 5; k++)   // the horizon: a bright core with wider, fainter bands of navy glow above it
                beam(g, V(-900, SEA_Y + .1f + k * 7.0f, -430), V(900, SEA_Y + .1f + k * 7.0f, -430), 4.0f + k * 14.0f, NAVY, .7f / (1 + k * 1.6f), cam);
        } else {   // the sea (or, in level 1, the sea bed: the shader blends them by uw)
            float z0 = -1100, z1 = cam.z + 5, x = 1400; sheet(o, level == 1 ? SEA_Y - 1.5f : SEA_Y, z0, z1, x, M_OCEAN);   // (level 1 has its own floor just above it)
            if (level == 1) {   // the canyon: lit rock in strata, their slopes catching the caustics
                // goochie: the floor and both walls are one continuous mesh, so there's no seam: the rippled sand runs up the foot
                // of the slope and thins out into the rock along an uneven line (each vertex carries how much rock it is)
                const float S = 5; const int NU = 16, NF = 4, NC = 2 * NU + NF + 1;
                struct CV { vec3 p, n, c; float rock; }; static CV rowA[NC], rowB[NC];
                auto fill = [&](CV* row, float mz) {
                    for (int i = 0; i < NC; i++) {
                        float x, u = 0;
                        if (i < NU) { u = (float)(NU - i) / NU; x = -(CANYON_IN + powf(u, 1.2f) * (CANYON_OUT - CANYON_IN)); }
                        else if (i <= NU + NF) x = -CANYON_IN + 2 * CANYON_IN * (i - NU) / NF;
                        else { u = (float)(i - NU - NF) / NU; x = CANYON_IN + powf(u, 1.2f) * (CANYON_OUT - CANYON_IN); }
                        float sd = x < 0 ? -1.0f : 1.0f, y = canyonY(x, mz); CV& c = row[i]; c.p = V(x, y, mz + scroll);
                        c.n = norm(V(canyonY(x - .7f, mz) - canyonY(x + .7f, mz), 1.4f, (canyonY(x, mz - .5f) - canyonY(x, mz + .5f)) * 1.4f));
                        float band = sinf(y * .55f + cnNoise(mz * .05f + sd * 11, y * .1f) * 4) * .5f + .5f;   // strata
                        c.c = mix(V(.12f, .15f, .30f), V(.22f, .25f, .40f), band) * (.85f + .3f * cnNoise(mz * .3f, u * 20 + sd * 5));
                        float drift = cnNoise(mz * .06f + sd * 23, 3.5f) * 8 + cnNoise(mz * .19f + sd * 7, u * 6) * 4;   // sand banked higher here, lower there
                        c.rock = u <= 0 ? 0 : smoothstepf(0, 17, y - SEA_Y + 4 - drift) * smoothstepf(0, .3f, u);
                    } };
                float mz0 = floorf((-300 - scroll) / S) * S, mz1 = cam.z + 5 - scroll; CV *ra = rowA, *rb = rowB; fill(ra, mz0);
                auto put = [&](const CV& c) { vtxN(o, c.p, c.n, c.c, M_SANDROCK); o.back().pad = (i8)(c.rock * 127); };
                for (float mz = mz0; mz < mz1; mz += S) {
                    fill(rb, mz + S);
                    for (int i = 0; i + 1 < NC; i++) { put(ra[i]); put(ra[i + 1]); put(rb[i + 1]); put(ra[i]); put(rb[i + 1]); put(rb[i]); }
                    CV* t = ra; ra = rb; rb = t; }
            }
            if (uw > .01f) sheet(o, surfY() + (1 - uw) * (1 - uw) * 600, z0, z1, x, M_SURF);   // the underside of the surface, floating away as you rise
        }
        for (const Prop& p : props) {
            if (look && vd <= .5f && !p.chest) continue;   // the jungle draws its own scenery; treasure reefs stay
            if (p.type >= 3) {   // loading-box wireframes
                static const vec3 NEON[4] = { { .2f, 1, 1 }, { 1, .25f, .9f }, { .55f, 1, .3f }, { 1, .85f, .3f } };
                vec3 col = NEON[p.seed % 4]; int kind = (int)((p.seed >> 3) % 6); float sp = .3f + hashf(p.seed, 1, 1) * .6f;
                Xf x = xfAt(p.p + V(0, p.type == 4 ? sinf(time * 1.1f + p.seed % 7) * 1.2f : 0, 0), p.h);
                x = xfRot(x, V(0, 1, 0), time * sp + p.seed % 11);
                if (p.type == 4) x = xfRot(x, V(1, 0, 0), time * sp * .7f + p.seed % 5);
                drawWire(g, kind, x, col, .85f, cam, time + p.seed % 9);
                continue;
            }
            if (p.uw) { if (p.type == 0) drawReef(o, g, p.p, p.h, p.seed, time, !p.chest); else if (p.type == 1) drawAnemone(o, g, p.p, time, p.seed); else drawArch(o, p.p, p.seed, true, time); }
            else { if (p.type == 0) drawStack(o, p.p, p.h, p.seed); else if (p.type == 1) drawBuoy(o, g, p.p, time, p.seed); else drawArch(o, p.p, p.seed); }
        }
        for (const Chest& c : chests) {
            if (mystic) break;
            float lid = c.state == 0 ? 0.0f : smooth(0, 1, c.openT / .3f) + (c.state == 1 ? sinf(tmin(c.openT, .6f) * 18) * .12f * (1 - tmin(c.openT / .6f, 1.0f)) : 0);
            if (c.state > 1) lid = 1;
            drawChest(o, g, c.p, CHEST_S, lid, c.flash > 0, time + (c.seed & 255) * .1f, c.state == 0);
            if (c.state == 1 || c.state == 2) drawCoin(o, g, c.coinP, CHEST_S * .62f, time * 5.5f);
        }
        for (const Pillar& q : pils) if (q.p.z > -RUN_Z - 30) if (look >= ISL_LOOK0) islPillar(o, g, look, q.p, q.r, q.seed, q.brk, q.flash, time); else if (jungleGround(look)) jungleDodge(o, g, look, q.p, q.r, q.top, q.seed, q.brk, q.flash, time, cam); else drawPillar(o, g, q.p, q.r, q.seed, q.brk, q.flash, q.hp / q.maxhp, time, cam);
        if (!mystic) { for (const Haz& h : hz) drawHaz(F, h, look, time, cam); drawGolem(F); }
        for (const Pick& k : picks) { if (mystic) break; float s = k.state == 1 ? 1 - .6f * smooth(0, 1, k.flyT / .35f) : 1.0f; drawPickJelly(o, g, k.p + V(0, k.state == 0 ? sinf(k.t * 2 + k.ph) * .3f : 0, 0), time, s * .85f, k.ph); }
        if (uw > .01f) for (const Shaft& s : shafts) {   // god rays: long soft beams slanting down from the surface, breathing slowly
            float br = s.a * uw * (1 - .65f * dark) * (.7f + .3f * sinf(time * .8f + s.p.x * .1f));
            beam(g, s.p, V(s.p.x + s.slant, SEA_Y, s.p.z + s.slant * .3f), s.w, mystic ? V(.55f, .6f, 1) : V(.55f, .9f, 1), mystic ? br * 1.4f : br, cam, G_SHAFT);
        }
        if (mystic) {   // goochie: the title's dreamy night sea: drifting spirit lights that rise and sway with soft halos and
                        // little trails, bioluminescent motes everywhere, glowing blooms on the sand, a pale moon glow from above
            static const vec3 SPC[4] = { { .35f, 1, .85f }, { .55f, .7f, 1 }, { .85f, .55f, 1 }, { 1, .75f, .95f } };
            // goochie: every particle is the water's own colour, a little brighter, small, rising like bubbles, and kept out
            // to the sides (off the middle of the screen where the title and its text sit)
            vec3 wc = F.fogCol * 2.2f + V(.10f, .14f, .22f);
            auto side = [&](float h, float w) { float s = h < .5f ? -1.0f : 1.0f; return s * (w * .28f + fabsf(h - .5f) * 2 * w * .72f); };   // |x| from w*.28 out to w
            for (int i = 0; i < 90; i++) {   // glowing bubbles rising from the sea bed, wobbling
                float sp = .6f + hashf(i, 2, 71) * .8f, f = fmodf(time * sp * .09f + hashf(i, 1, 71), 1.0f);
                float z = cam.z - 10 - hashf(i, 4, 71) * 100, x = side(hashf(i, 3, 71), 22 + (cam.z - z) * .55f);
                vec3 p = V(x + sinf(time * 2.2f + i) * .35f, SEA_Y + f * 32, z);
                float a = smooth(0, .1f, f) * (1 - smooth(.8f, 1, f)), r = .12f + hashf(i, 5, 71) * .16f;
                sprite(g, p, r, G_RING, wc * 1.3f, .7f * a); sprite(g, p, r * 2.5f, G_SOFT, wc, .35f * a); }
            for (int i = 0; i < 200; i++) {   // tiny specks drifting up
                float f = fmodf(time * (.03f + hashf(i, 8, 72) * .04f) + hashf(i, 6, 72), 1.0f), z = cam.z - 4 - hashf(i, 7, 72) * 90;
                float x = side(hashf(i, 5, 72), 18 + (cam.z - z) * .5f), tw = .55f + .45f * sinf(time * (1.2f + hashf(i, 8, 72) * 2.5f) + i);
                sprite(g, V(x + sinf(time * .3f + i) * .6f, SEA_Y + .5f + f * 26, z), .06f + .04f * tw, G_SOFT, wc * 1.2f, tw * (1 - smooth(.85f, 1, f))); }
            sprite(g, V(0, SEA_Y + 120, cam.z - 260), 90, G_SOFT, V(.5f, .55f, 1), .35f);   // the moon's glow through the water
            // goochie: vibey: big bioluminescent jellies drifting through, slowly pulsing, haloed in colour
            for (int i = 0; i < 0; i++) {   // goochie: no jellies on the title (only the crab)
                float f = fmodf(time * .03f + i / 7.0f, 1.0f), sd = (i & 1) ? 1.0f : -1.0f, jz = cam.z - 130 + f * 90, x = sd * ((cam.z - jz) * .75f + 8 + hashf(i, 1, 74) * 10);   // out at the screen's sides
                vec3 p = V(x + sinf(time * .25f + i) * 3, SEA_Y + 8 + hashf(i, 2, 74) * 16 + sinf(time * .7f + i * 2) * 1.5f, jz);
                float a = smooth(0, .15f, f) * (1 - smooth(.85f, 1, f)), pu = .7f + .3f * sinf(time * 1.6f + i * 1.3f); vec3 c = SPC[(i + 2) & 3];
                drawPickJelly(o, g, p, time * .6f + i, 1.5f + hashf(i, 3, 74) * .8f, i * 1.7f);
                (void)c; sprite(g, p, 5, G_SOFT, wc, .30f * a * pu); sprite(g, p, 11, G_SOFT, wc, .10f * a * pu); }
            // coloured lights drifting round the crab, so it's lit by the glow
            for (int k = 0; k < 3; k++) { float an = time * .5f + k * 2.094f; vec3 c = SPC[k];
                vec3 lp = pp + V(cosf(an) * 4.5f, 1.5f + sinf(time * .8f + k) * 1.5f, sinf(an) * 3.0f - 1);
                jLight(F, lp, 9, c * (.55f + .2f * sinf(time * 1.3f + k))); sprite(g, lp, .15f, G_SOFT, wc * 1.4f, .8f); sprite(g, lp, .7f, G_SOFT, wc, .45f); }
        }
        for (const vec3& s : streaks) {   // speed streaks in the air, rising bubbles under water
            if (uw < .99f) beam(g, s, s + V(0, 0, 7), .05f, V(.8f, .85f, 1), .22f * (1 - uw), cam);
            if (uw > .01f) sprite(g, s + V(sinf(time * 3 + s.x) * .3f, fmodf(time * 2.5f + s.x * 7.3f, 6.0f), 0), .13f + fmodf(s.x * 13.7f, .12f), G_RING, V(.75f, .95f, 1), .55f * uw);
        }
        if (!mystic) for (const Loose& l : loose) { float n = LIANA * (1 - .75f * smooth(.5f, 2.2f, l.t)); drawLiana(o, l.top, l.top + V(sinf(l.a), -cosf(l.a), 0) * n, V(-l.av * 5, 0, 0), .27f, 5.5f, time, l.seed); }
        for (const Enemy& e : en) {
            if (!e.alive || mystic) continue; if (e.state == ES_ENTER && e.t < e.enterDelay) continue;
            float fl = e.flash > 0 ? 1.0f : 0.0f; if (e.state == ES_WIND && fmodf(e.t, .12f) < .06f) fl = .7f;
            Xf x = xfLook(e.p, e.face, ETI[e.type].scale);
            if (e.type == E_MONKEY) {   // on its liana: leaning along it, the loose end trailing below its hand
                bool hang = e.state != ES_DIVE;
                if (hang) { vec3 top = lianaTop(e), d = top - e.p; float av = (lianaAng(e, time + .02f) - lianaAng(e, time - .02f)) / .04f; x = xfRot(x, V(0, 0, 1), -atan2f(d.x, d.y));
                    drawLiana(o, top, x(MONKEY_GRIP), V(-av * 5, 0, 0), .27f, 5.5f, time, (u32)(e.idx * 7 + e.group * 13)); }
                drawMonkey(o, x, time + e.idx * 1.3f, fl, hang);
            } else drawFoe(o, e.type, x, time, e.idx, fl, e.hp < e.maxhp * .4f ? 1.0f : 0.0f);
            if (e.state == ES_WIND || e.state == ES_DIVE) sprite(g, e.p, e.r * 1.2f, G_RING, V(1, .2f, .2f), .5f + .5f * sinf(time * 30));
        }
        if (alive) {
            bool blink = invuln > 0 && fmodf(invuln, .14f) < .06f && phase != PH_LOAD && phase != PH_IN && phase != PH_OUT;   // safe in the box and the fades, but no blinking there
            if (!blink) { CrabPose P; P.t = time; P.clawL = clawOpen[0]; P.clawR = clawOpen[1]; P.wing = 1; P.legs = 1; P.hurt = hurtT > .3f ? 1.0f : 0.0f; P.drag = legDrag; P.legMask = legMask; P.wings = loop >= 1 || forceWings || islandWings; size_t n0 = o.size(); Xf cx = crabDrawXf(); drawCrab(o, g, cx, P, cam);
                float chg = mystic ? .75f : launchCharge(), dsh = mystic ? 0.0f : launchDash();   // goochie: the title crab wears the launch's rainbow outline
                if (chg > 0) {   // the launch: a rainbow glow outline. A copy of the crab, swollen about its middle, then pushed straight
                    // back from the camera (scaling about the eye keeps it on the same pixels) so only its rim shows round the crab
                    size_t n1 = o.size(); vec3 cc = cx.o; float grow = 1 + .10f * chg + .03f * sinf(time * 22) * chg, back = 1.5f;
                    for (size_t i = n0; i < n1; i++) { Vtx v = o[i]; vec3 p = V(v.x, v.y, v.z), q = cc + (p - cc) * grow; q = cam + (q - cam) * back;
                        vec3 rc = rainbow(atan2f(p.y - cc.y, p.x - cc.x) / 6.2832f + p.z * .25f - time * 1.6f) * (.55f + .45f * chg);
                        v.x = q.x; v.y = q.y; v.z = q.z; v.r = c8(rc.x); v.g = c8(rc.y); v.b = c8(rc.z); v.m = M_EMIT; o.push_back(v); }
                    for (int k = 0; k < 6; k++) { float a = k / 6.0f * 6.2832f + time * 3; sprite(g, cc + V(cosf(a) * 1.1f, sinf(a) * .6f, 0), 1.3f * chg, G_SOFT, rainbow(k / 6.0f - time * .5f), .28f * chg); }
                    sprite(g, cc, 3.2f * chg, G_SOFT, rainbow(-time * .8f), .22f * chg);
                    if (dsh > 0) for (int k = 0; k < 6; k++) {   // a rainbow streak stretched out behind it as it goes
                        vec3 off = V((k - 2.5f) * .16f, .1f, 0); taper(g, cc + off, cc + off + V(0, -dsh * 1.5f, 4 + dsh * 70), .14f, .02f, rainbow(k / 6.0f), .8f, cam); }
                } }
        for (const LostLeg& L : lostLegs) { Xf x = xfRot(xfAt(L.p), L.axis, L.ang); x = xfRot(x, V(0, 1, 0), L.side < 0 ? PI : 0.0f); drawLooseLeg(o, x); }
            // goochie: no more pink soft-spot dot: the whole shell is the hitbox now
        }
        for (const Bullet& b : bu) {   // a matcap sphere, a soft halo in its shot colour, and a short streak behind it
            float vis = (1 - b.fade) * (1 - smoothstepf(0, 2.5f, b.p.z)); if (vis <= .01f) continue;   // dying ones dissolve, and everything fades as it passes you
            if (b.magma && b.popT <= 0) {   // goochie: hot magma balls: a tumbling black rock, glowing through its cracks, fire trailing off it
                size_t s0 = o.size(); iRock(o, b.p, V(1, 1, 1) * (b.r * 1.05f), (u32)(b.v.x * 97 + 500), V(.25f, .18f, .17f), V(.5f, .26f, .16f), .7f, 7, 5, b.age * 5); if (vis < 1) for (size_t k = s0; k < o.size(); k++) o[k].pad = (i8)((1 - vis) * 127);
                float fl = .8f + .2f * sinf(b.age * 25); sprite(g, b.p, b.r * 2.6f, G_SOFT, V(1, .45f, .08f), .8f * vis * fl); sprite(g, b.p + V(0, 0, b.r), b.r * 1.0f, G_SOFT, V(1, .85f, .4f), .7f * vis); vec3 d = b.v * (1 / tmax(.1f, len(b.v)));
                taper(g, b.p, b.p - d * 6, b.r * 1.3f, .05f, V(1, .4f, .06f), .8f * vis, cam); for (int k = 0; k < 4; k++) { float f = fmodf(b.age * 2.2f + k * .25f, 1.0f); sprite(g, b.p - d * (f * 5) + V(sinf(k * 9 + b.age * 7), cosf(k * 5 + b.age * 6), 0) * (.5f * f), b.r * (1.1f - .8f * f), G_SOFT, mix(V(1, .75f, .3f), V(.9f, .2f, .05f), f), (1 - f) * .8f * vis); } continue; }
            float rr = b.r * .82f * (.7f + .3f * vis);
            // popped: blinking white, harmless, until it's gone
            if (b.popT > 0) { if (fmodf(b.popT, .08f) < .045f) { sphere(o, b.p, rr * 1.1f, V(1, 1, 1), M_EMIT, 0); sprite(g, b.p, b.r * 3.0f, G_SOFT, V(1, 1, 1), .6f); } continue; }
            // all red in goochie's red-magenta ball matcap (layer 1, untinted); the group's key shot is red too but glows, a big pulsing halo
            // goochie: the poppable ones pulsate (the ball swells and shrinks) and glow; the key that pops its whole group
            // glows hotter still, with a white-hot heart, so the three kinds read apart: plain red, pulsing glow, blazing key
            float kp = .5f + .5f * sinf(b.age * 12 + b.r * 50);
            sphere(o, b.p, b.hard ? rr : rr * (1 + .18f * kp), V(1, 1, 1), M_CAP1, 1 - vis);
            if (b.hard) sprite(g, b.p, b.r * 2.2f, G_SOFT, V(1, .08f, .06f), .34f * vis);
            else {
                sprite(g, b.p, b.r * (2.8f + 1.0f * kp) * (b.key ? 1.35f : 1), G_SOFT, V(1, .25f, .12f), (.45f + .35f * kp) * vis);
                sprite(g, b.p, b.r * (1.2f + .4f * kp), G_SOFT, b.key ? V(1, .95f, .8f) : V(1, .55f, .3f), (b.key ? .7f : .35f + .25f * kp) * vis);
            }
            float sp = len(b.v); if (sp > .5f) {   // one tapered streak, as wide as the ball where it leaves it
                vec3 tail = b.p - b.v * (tmin(.26f, 6.5f / sp));
                taper(g, b.p, tail, rr * .98f, b.r * .02f, V(1, .06f, .05f), vis, cam); }
            if (b.fade > 0) continue;
            if (impactRings && b.p.z < 0 && b.v.z > 0) { float tc = -b.p.z / b.v.z; if (tc < .9f) { vec3 x = b.p + b.v * tc; float dx = x.x - pp.x, dy = x.y - pp.y; if (dx * dx + dy * dy < 36) sprite(g, V(x.x, x.y, 0), .5f, G_RING, b.col, (1 - tc / .9f) * .55f); } }
        }
        if (waveOn) {   // goochie: the flash wave: a shimmering wall of light with rings round its heart, rushing away down the lane
            float a = clampf(1 - (-waveZ - 140) / 200, 0, 1) * tmin(1.0f, waveT * 8); vec3 c0 = V(pp.x * .5f, pp.y, waveZ);
            float ra = a * clampf(1 - waveT * 3.5f, 0, 1);   // goochie: the circles fade out fast so you can see again
            sprite(g, c0, 46, G_SOFT, V(1, .95f, .8f), .45f * ra);
            sprite(g, c0, 34, G_RING, V(1, .95f, .55f), ra); sprite(g, c0, 46, G_RING, V(.65f, .85f, 1), ra * .8f); sprite(g, c0, 60, G_RING, V(.8f, .7f, 1), ra * .5f);
            // goochie: rainbow, like the scoreboard's title: the hue rolls through the bands as they go
            auto rainbow = [](float h) { h = h - floorf(h); float r = clampf(fabsf(h * 6 - 3) - 1, 0, 1), gg = clampf(2 - fabsf(h * 6 - 2), 0, 1), b = clampf(2 - fabsf(h * 6 - 4), 0, 1); return V(r, gg, b); };
            float hw = 40 + (cam.z - waveZ) * 1.25f;   // reaching right out past both edges of the screen, however far off it is
            for (int k = 0; k < 22; k++) { float y = pp.y - 16 + k * 1.5f + sinf(time * 9 + k * 1.7f) * .4f, w = .5f + .3f * sinf(time * 13 + k);
                vec3 col = rainbow(k / 22.0f + time * .9f);
                beam(g, V(cam.x - hw, y, waveZ + sinf(k * 2.3f) * 1.5f), V(cam.x + hw, y, waveZ + sinf(k * 1.1f) * 1.5f), w, col, a * .55f, cam); }
            for (int k = 0; k < 14; k++) { float x = -48 + k * 7.4f + sinf(time * 7 + k) * 1.2f;
                beam(g, V(x, pp.y - 18, waveZ), V(x + sinf(time * 11 + k * 3) * 2, pp.y + 18, waveZ), .35f, mix(V(.85f, .95f, 1), rainbow(k / 14.0f - time * .7f), .5f), a * .4f * clampf(1 - waveT * 2, .3f, 1), cam); } }
        for (const Beam& b : be) { float k = b.life / b.max; beam(g, b.a, b.b, b.w * (.6f + .4f * k), b.col, b.shape == G_SOLIDBEAM ? tmin(1.0f, k * 1.6f) : k, cam, b.shape); if (b.bolt) continue;
            sprite(g, b.a, (.35f * k + .1f) * (b.w > .3f ? 3.0f : 1.0f), G_SOFT, b.col, k); sprite(g, b.b, .6f * k * (b.w > .3f ? 3.0f : 1.0f), G_SOFT, b.col, k); }
        for (const Particle& q : pa) { float k = q.life / q.max; sprite(g, q.p, q.size * (.4f + .6f * k), q.shape, q.col, q.a * k); }
        for (const Debris& d : de) { Xf x = xfRot(xfAt(d.p), d.axis, d.ang); box(o, x, V(0, 0, 0), V(d.size, d.size * .7f, d.size), d.col); }
        for (const TLight& L : tl) { Light l; l.pos = L.p; l.radius = L.r; l.col = L.col * (L.life / L.max); F.lights.push_back(l); }
    }
};
