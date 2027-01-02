// tune.h - every number on the debug panel (F1, after sean goochie's pro grappler 2). Each one belongs to the whole
// party or to one game. "net" numbers change the rules, so the host's values are sent to everybody; the rest are yours.
#pragma once
#include "base.h"

enum { G_ALL, G_MURK, G_POTARK, G_SKI, G_TOWER, G_TRAIN, G_LOT, G_MOON, G_FIST, G_CAGE, G_DARK, G_JUNGLE, G_RING, G_COUNT };
static const char* GROUP_NAME[G_COUNT] = { "PARTY", "MURK", "INFINIGIB", "SLOPE", "SPIRES", "FREIGHT", "POP-A-LOT", "MOONS", "PUNCHBOWL", "HITBOX", "BLACKOUT", "CANOPY", "BULLSEYE" };
struct Param { const char* name; float v, def, mn, mx, step; const char* fmt; int grp; bool net; };

enum PId {
    T_STARS, T_INTRO, T_RESULT, T_STATIC, T_GRACE, T_SUDDEN, T_POOL_MURK, T_POOL_POTARK, T_POOL_SKI, T_POOL_TOWER, T_POOL_TRAIN, T_POOL_LOT, T_POOL_MOON, T_POOL_FIST, T_POOL_CAGE, T_POOL_DARK, T_POOL_JUNGLE, T_POOL_RING, T_BOTAIM, T_BOTREACT, T_BOTS_PER_ROUND, T_BOT_PEACE, T_BOT_ICONS,
    T_M_TIME, T_M_SPEED, T_M_WALK, T_M_GRAV, T_M_JUMP, T_M_FOG, T_M_LIGHT, T_M_LIGHTGAP, T_M_DRONES, T_M_WIRE, T_M_ACID, T_M_POOLS, T_M_ROPE, T_M_STORM, T_M_SWARM,
    T_P_TIME, T_P_SIZE, T_P_ROCKS, T_P_THRUST, T_P_DRAG, T_P_BOOST, T_P_BOOSTCD, T_P_RELOAD, T_P_RANGE, T_P_TURN, T_P_FOG, T_P_ZOOM, T_P_COPIES, T_P_SUDDEN,
    T_S_TIME, T_S_SLOPE, T_S_GRAV, T_S_MAX, T_S_GRIP, T_S_CARVE, T_S_TURNMAX, T_S_DRAG, T_S_TUCK, T_S_BRAKE, T_S_JUMPMIN, T_S_JUMPMAX, T_S_CHARGE,
    T_S_TREES, T_S_ROCKS, T_S_RAMPS, T_S_CRASH, T_S_BOLT, T_S_RSPEED, T_S_RKILLR,T_S_FOG, T_S_RUNW, T_S_BALLS,
    T_T_TIME, T_T_HEIGHT, T_T_SIZE, T_T_GAP, T_T_SPEED, T_T_GRAV, T_T_RELOAD, T_T_KILLR, T_T_PUSHR, T_T_PUSH, T_T_FOG, T_T_JET, T_T_FUEL, T_T_REFUEL, T_T_SINK,
    T_R_TIME, T_R_RATE, T_R_REACH, T_R_PUSH, T_R_LIFT, T_R_WIND, T_R_FOG, T_R_GUST,
    T_L_TIME, T_L_RATE, T_L_FOG, T_L_PUSH,
    T_O_TIME, T_O_RADIUS, T_O_GRAV, T_O_JUMP, T_O_WALK, T_O_KSPEED, T_O_HEIGHT, T_O_RATE, T_O_FOG, T_O_SHRINK, T_O_WARN,
    T_B_TIME, T_B_SIZE, T_B_GROW, T_B_REACH, T_B_SPEED, T_B_BACK, T_B_COOL, T_B_PUSH, T_B_LIFT, T_B_ARC, T_B_WALK, T_B_FOG, T_B_DASH, T_B_STEER, T_B_TURN, T_B_SUDDEN,
    T_C_TIME, T_C_SIZE, T_C_HEIGHT, T_C_GAP, T_C_WALK, T_C_HIT, T_C_SPEED, T_C_RATE, T_C_RAMP, T_C_WARN, T_C_FREEZE, T_C_FOG, T_C_SUDDEN,
    T_D_TIME, T_D_SIZE, T_D_GROW, T_D_STUFF, T_D_LIGHTS, T_D_WALK, T_D_FLASH, T_D_STROBE,
    T_J_TIME, T_J_DROP, T_J_GAP, T_J_BOLT, T_J_RSPEED, T_J_KILLR, T_J_PUSHR, T_J_PUSH, T_J_FOG, T_J_RISE,
    T_G_TIME, T_G_RADIUS, T_G_FOG, T_G_FALL,
    T_COUNT
};
static Param P[T_COUNT] = {
    { "stars to win",        9, 9, 1, 30, 1, "%.0f", G_ALL, true },
    { "match intro s",       6, 6, 0, 15, .5f, "%.1f", G_ALL, true },
    { "scoreboard s",        3, 3, .5f, 15, .5f, "%.1f", G_ALL, true },
    { "tv station s",        2.2f, 2.2f, .5f, 6, .1f, "%.1f", G_ALL, true },   // READY? FIGHT! between games
    { "spawn grace s",       1, 1, .25f, 5, .25f, "%.2f", G_ALL, true },
    { "sudden death after s", 30, 30, 5, 900, 5, "%.0f", G_ALL, true },   // past a game's time limit: never
    { "pool: murk",         1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: infinigib",     1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: slope",         1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: spires",        1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: freight",       1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: pop-a-lot",       1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: moons",         1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: punchbowl",     1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: hitbox",     1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: blackout",      1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: canopy",        1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: bullseye",      1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "bot aim error x",    3, 3, .2f, 10, .1f, "%.1f", G_ALL, true },
    { "bot reaction x",      2.5f, 2.5f, .2f, 8, .1f, "%.1f", G_ALL, true },
    { "bots (next game)",    7, 7, 0, 7, 1, "%.0f", G_ALL, false },
    { "bots hold fire",      0, 0, 0, 1, 1, "%.0f", G_ALL, true },
    { "bot markers",         0, 0, 0, 1, 1, "%.0f", G_ALL, false },

    { "time limit s",        100, 100, 20, 900, 10, "%.0f", G_MURK, true },
    { "top speed",           22, 22, 5, 60, 1, "%.0f", G_MURK, true },
    { "walk speed",          8, 8, 1, 16, .1f, "%.1f", G_MURK, true },
    { "gravity",             9.81f, 9.81f, 1, 30, .1f, "%.2f", G_MURK, true },
    { "jump speed",          5.2f, 5.2f, 1, 15, .1f, "%.1f", G_MURK, true },
    { "fog distance",        75, 75, 8, 200, 1, "%.0f", G_MURK, true },
    { "lightning",           1, 1, 0, 1, 1, "%.0f", G_MURK, true },
    { "lightning gap s",     5.2f, 5.2f, 1, 30, .5f, "%.1f", G_MURK, true },
    { "drones",              1, 1, 0, 1, 1, "%.0f", G_MURK, true },
    { "barbed wire",         1, 1, 0, 1, 1, "%.0f", G_MURK, true },
    { "acid",                1, 1, 0, 1, 1, "%.0f", G_MURK, true },
    { "acid pools (next)",   26, 26, 0, 80, 1, "%.0f", G_MURK, true },
    { "rope",                1, 1, 0, 1, 1, "%.0f", G_MURK, true },
    { "sudden: lightning x", 10, 10, 1, 30, 1, "%.0f", G_MURK, true },
    { "sudden: drones each", 3, 3, 1, 3, 1, "%.0f", G_MURK, true },

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_POTARK, true },
    { "cube size (next)",    64, 64, 24, 200, 4, "%.0f", G_POTARK, true },
    { "rocks (next)",        16, 16, 0, 60, 1, "%.0f", G_POTARK, true },
    { "thrust",              30, 30, 4, 120, 1, "%.0f", G_POTARK, true },
    { "drag",                1.2f, 1.2f, 0, 6, .05f, "%.2f", G_POTARK, true },
    { "boost",               18, 18, 0, 60, 1, "%.0f", G_POTARK, true },
    { "boost cooldown s",    1.6f, 1.6f, 0, 10, .1f, "%.1f", G_POTARK, true },
    { "rail reload s",       1.1f, 1.1f, .1f, 5, .05f, "%.2f", G_POTARK, true },
    { "rail range",          220, 220, 20, 800, 10, "%.0f", G_POTARK, true },
    { "turn speed",          1, 1, .2f, 4, .1f, "%.1f", G_POTARK, false },
    { "fog distance",        75, 75, 10, 300, 5, "%.0f", G_POTARK, true },
    { "zoom",                .45f, .45f, .1f, 1, .05f, "%.2f", G_POTARK, false },
    { "copies drawn",        2, 2, 1, 4, 1, "%.0f", G_POTARK, false },
    { "sudden: rail rate x", 4, 4, 1, 10, .5f, "%.1f", G_POTARK, true },

    { "time limit s",        110, 110, 20, 900, 10, "%.0f", G_SKI, true },
    { "slope",               .32f, .32f, .05f, .9f, .01f, "%.2f", G_SKI, true },
    { "gravity",             9.81f, 9.81f, 1, 30, .1f, "%.2f", G_SKI, true },
    { "max speed",           44, 44, 10, 120, 1, "%.0f", G_SKI, true },
    { "edge grip",           5.5f, 5.5f, .5f, 20, .25f, "%.2f", G_SKI, true },
    { "carve rate",          1.9f, 1.9f, .3f, 6, .1f, "%.1f", G_SKI, true },
    { "max turn from downhill (deg)", 70, 70, 10, 180, 5, "%.0f", G_SKI, true },
    { "air drag",            .0016f, .0016f, 0, .02f, .0002f, "%.4f", G_SKI, true },
    { "tuck drag x",         .45f, .45f, .05f, 1, .05f, "%.2f", G_SKI, true },
    { "brake",               9, 9, 0, 40, .5f, "%.1f", G_SKI, true },
    { "jump min",            3.2f, 3.2f, 0, 20, .1f, "%.1f", G_SKI, true },
    { "jump max",            7.5f, 7.5f, 0, 25, .1f, "%.1f", G_SKI, true },
    { "jump charge s",       .3f, .3f, .05f, 2, .05f, "%.2f", G_SKI, true },
    { "trees (next)",        1400, 1400, 0, 4000, 50, "%.0f", G_SKI, true },
    { "rocks (next)",        160, 160, 0, 800, 10, "%.0f", G_SKI, true },
    { "kickers (next)",      40, 40, 0, 200, 5, "%.0f", G_SKI, true },
    { "crash speed",         5, 5, 0, 40, .5f, "%.1f", G_SKI, true },
    { "rocket reload s",     1.1f, 1.1f, .1f, 4, .05f, "%.2f", G_SKI, true },
    { "rocket velocity",     95, 95, 10, 250, 1, "%.0f", G_SKI, true },   // renamed from "rocket speed" so an old saved 48 doesn't win
    { "rocket kill radius",  2.6f, 2.6f, .5f, 8, .1f, "%.1f", G_SKI, true },
    { "fog distance",        75, 75, 8, 200, 1, "%.0f", G_SKI, true },
    { "run width (next)",    150, 150, 40, 400, 10, "%.0f", G_SKI, true },
    { "sudden: snowball gap s", 1.5f, 1.5f, .3f, 10, .1f, "%.1f", G_SKI, true },   // each rolls for 20 s

    { "time limit s",        80, 80, 20, 900, 10, "%.0f", G_TOWER, true },
    { "tower height",        40, 40, 8, 150, 2, "%.0f", G_TOWER, true },
    { "tower half width",    2.6f, 2.6f, 1, 10, .2f, "%.1f", G_TOWER, true },
    { "gap between towers",  18, 18, 4, 60, 1, "%.0f", G_TOWER, true },
    { "grenade speed",       40, 40, 5, 90, 1, "%.0f", G_TOWER, true },
    { "grenade gravity",     12, 12, 1, 40, .5f, "%.1f", G_TOWER, true },
    { "launcher reload s",   .8f, .8f, .1f, 5, .05f, "%.2f", G_TOWER, true },
    { "kill radius",         2.4f, 2.4f, .5f, 10, .1f, "%.1f", G_TOWER, true },
    { "blast push radius",   6.5f, 6.5f, 1, 20, .5f, "%.1f", G_TOWER, true },
    { "blast push",          13, 13, 0, 50, 1, "%.0f", G_TOWER, true },
    { "fog distance",        75, 75, 10, 200, 5, "%.0f", G_TOWER, true },
    { "jetpack thrust",      26, 26, 12, 80, 1, "%.0f", G_TOWER, true },
    { "jetpack fuel s",      2.4f, 2.4f, .2f, 20, .1f, "%.1f", G_TOWER, true },
    { "jetpack refuel s",    1.6f, 1.6f, .1f, 20, .1f, "%.1f", G_TOWER, true },
    { "sudden: sink speed",  4, 4, .5f, 15, .25f, "%.2f", G_TOWER, true },

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_TRAIN, true },
    { "bat swing s",         .55f, .55f, .1f, 3, .05f, "%.2f", G_TRAIN, true },
    { "bat reach",           2.5f, 2.5f, 1, 6, .1f, "%.1f", G_TRAIN, true },
    { "bat push",            13, 13, 0, 50, .5f, "%.1f", G_TRAIN, true },
    { "bat lift",            5.5f, 5.5f, 0, 20, .5f, "%.1f", G_TRAIN, true },
    { "wind in the air",     3, 3, 0, 20, .5f, "%.1f", G_TRAIN, true },
    { "fog distance",        75, 75, 10, 200, 5, "%.0f", G_TRAIN, true },
    { "sudden: crosswind",   6, 6, 0, 30, .5f, "%.1f", G_TRAIN, true },

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_LOT, true },
    { "smg shot gap s",      .075f, .075f, .03f, 1, .005f, "%.3f", G_LOT, true },
    { "fog distance",        70, 70, 10, 200, 5, "%.0f", G_LOT, true },
    { "bullet knockback",    2, 2, 0, 20, .25f, "%.2f", G_LOT, true },

    { "time limit s",        100, 100, 20, 900, 10, "%.0f", G_MOON, true },
    { "moon radius for 8 (next)", 40, 40, 5, 80, 1, "%.0f", G_MOON, true },   // this and the speed were renamed when the moon doubled, so an old saved 20 and 12 aren't loaded
    { "pull",                8, 8, 1, 30, .5f, "%.1f", G_MOON, true },
    { "jump speed",          5.3f, 5.3f, 1, 15, .1f, "%.1f", G_MOON, true },
    { "walk speed",          5.5f, 5.5f, 1, 15, .1f, "%.1f", G_MOON, true },
    { "frisbee speed m/s",   24, 24, 2, 60, .5f, "%.1f", G_MOON, true },
    { "frisbee height",      .7f, .7f, .1f, 2, .05f, "%.2f", G_MOON, true },
    { "throw every s",       1.6f, 1.6f, .1f, 5, .05f, "%.2f", G_MOON, true },
    { "fog distance",        150, 150, 10, 400, 5, "%.0f", G_MOON, true },
    { "sudden: it shrinks to x", .6f, .6f, .2f, 1, .05f, "%.2f", G_MOON, true },
    { "warning range m",     30, 30, 0, 150, 1, "%.0f", G_MOON, true },   // how near a frisbee you can't see has to be before a wedge points at it (0: never). 30 m is a second and a quarter

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_FIST, true },
    { "island radius, 2 players (next)", 10, 10, 5, 40, .5f, "%.1f", G_FIST, true },   // both renamed when the islands shrank for the dash, so an old saved 12 and 1.5 aren't loaded
    { "+ radius per extra player (next)", 1.2f, 1.2f, 0, 6, .1f, "%.1f", G_FIST, true },   // 2: 10 m, 3: 11.2, 4: 12.4, 5: 13.6, 6: 14.8, 7: 16, 8: 17.2
    { "punch reach",         13, 13, 2, 60, .5f, "%.1f", G_FIST, true },
    { "punch speed",         38, 38, 5, 120, 1, "%.0f", G_FIST, true },
    { "glove return speed",  28, 28, 23, 120, 1, "%.0f", G_FIST, true },   // never slower than a body can fly, or it can't catch you up
    { "punch cooldown s",    .12f, .12f, 0, 3, .02f, "%.2f", G_FIST, true },
    { "knockback",           14, 14, 0, 40, .5f, "%.1f", G_FIST, true },
    { "knockback lift",      5.5f, 5.5f, 0, 20, .5f, "%.1f", G_FIST, true },
    { "front block arc deg", 100, 100, 20, 360, 10, "%.0f", G_FIST, true },   // a block only covers the front: half of this to each side. (Renamed from "block arc (deg)" so an old saved 180 isn't loaded)
    { "blocking walk x",     .6f, .6f, .1f, 1, .05f, "%.2f", G_FIST, true },
    { "fog distance",        42, 42, 10, 200, 2, "%.0f", G_FIST, true },
    { "dash speed",          13, 13, 2, 22, .5f, "%.1f", G_FIST, true },   // its cooldown is a full punch's: out, back and the punch cooldown
    { "glove follows aim",   16, 16, 0, 60, 1, "%.0f", G_FIST, true },   // how hard it bends toward the crosshair in flight, per second (0: straight)
    { "glove max turn deg/s", 100, 100, 0, 720, 10, "%.0f", G_FIST, true },   // a full punch flies about a third of a second, so this is about 34 degrees of bend at most
    { "sudden: knockback x", 3, 3, 1, 6, .25f, "%.2f", G_FIST, true },

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_CAGE, true },
    { "cage size (next)",    11, 11, 6, 20, .5f, "%.1f", G_CAGE, true },
    { "cage height (next)",  5, 5, 3, 12, .5f, "%.1f", G_CAGE, true },
    { "gap between cages (next)", 1.5f, 1.5f, 0, 10, .5f, "%.1f", G_CAGE, true },
    { "move speed",          6, 6, 2, 12, .25f, "%.2f", G_CAGE, true },
    { "your hitbox radius",  .16f, .16f, .02f, .5f, .02f, "%.2f", G_CAGE, true },   // smaller than you look, as in any bullet hell
    { "ball speed",          3, 3, 1, 20, .25f, "%.2f", G_CAGE, true },   // at the start; it climbs with the heat
    { "shots x",             1, 1, .2f, 5, .1f, "%.1f", G_CAGE, true },
    { "ramp s",              30, 30, 5, 200, 5, "%.0f", G_CAGE, true },   // seconds per step of heat
    { "telegraph s",         .65f, .65f, .2f, 2, .05f, "%.2f", G_CAGE, true },
    { "aim freeze s",        .32f, .32f, .05f, 1, .02f, "%.2f", G_CAGE, true },
    { "fog distance",        62, 62, 10, 200, 2, "%.0f", G_CAGE, true },
    { "sudden: extra heat",  1, 1, 0, 5, .25f, "%.2f", G_CAGE, true },

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_DARK, true },
    { "room size, 2 players (next)", 16, 16, 12, 48, 2, "%.0f", G_DARK, true },
    { "+ size per extra player (next)", 2, 2, 0, 6, .5f, "%.1f", G_DARK, true },   // 2: 16 m, 8: 28 m
    { "things per 100 sq m (next)", 2.6f, 2.6f, 0, 6, .2f, "%.1f", G_DARK, true },   // pillars, walls and crates
    { "lights stay on s",    2, 2, 0, 10, .25f, "%.2f", G_DARK, true },   // nobody can fire until they go out
    { "run speed",           5.2f, 5.2f, 2, 12, .2f, "%.1f", G_DARK, true },
    { "flash brightness",    1, 1, .2f, 4, .1f, "%.1f", G_DARK, true },
    { "sudden: strobe rate x", 1, 1, .2f, 4, .1f, "%.1f", G_DARK, true },

    { "time limit s",        100, 100, 20, 900, 10, "%.0f", G_JUNGLE, true },
    { "start height (next)", 92, 92, 40, 160, 2, "%.0f", G_JUNGLE, true },   // above the void. The top branches are 14 m below it
    { "gap between branches (next)", 6, 6, 3, 20, .5f, "%.1f", G_JUNGLE, true },   // up each trunk
    { "rocket reload s",     1.1f, 1.1f, .1f, 4, .05f, "%.2f", G_JUNGLE, true },
    { "rocket velocity",     70, 70, 10, 250, 1, "%.0f", G_JUNGLE, true },
    { "rocket kill radius",  1.9f, 1.9f, .5f, 8, .1f, "%.1f", G_JUNGLE, true },
    { "blast push radius",   7, 7, 1, 20, .5f, "%.1f", G_JUNGLE, true },
    { "blast push",          15, 15, 0, 50, 1, "%.0f", G_JUNGLE, true },
    { "fog distance",        36, 36, 8, 200, 1, "%.0f", G_JUNGLE, true },
    { "sudden: void rises m/s", 1.6f, 1.6f, .2f, 10, .1f, "%.1f", G_JUNGLE, true },

    { "time limit s",        75, 75, 20, 900, 5, "%.0f", G_RING, true },
    { "start ring radius (next)", 84, 84, 40, 110, 2, "%.0f", G_RING, true },   // how far the start pads are from the middle
    { "fog distance",        130, 130, 30, 300, 5, "%.0f", G_RING, true },
    { "sudden: rim falls in m/s", 3.2f, 3.2f, .5f, 12, .1f, "%.1f", G_RING, true },
};
static inline float T(int i) { return P[i].v; }
static inline bool TB(int i) { return P[i].v > .5f; }
static int netParamCount() { int n = 0; for (int i = 0; i < T_COUNT; i++) n += P[i].net; return n; }
