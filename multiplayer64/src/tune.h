// tune.h - every number on the debug panel (F1, after sean goochie's pro grappler 2). Each one belongs to the whole
// party or to one game. "net" numbers change the rules, so the host's values are sent to everybody; the rest are yours.
#pragma once
#include "base.h"

enum { G_ALL, G_MURK, G_POTARK, G_SKI, G_TOWER, G_TRAIN, G_LOT, G_COUNT };
static const char* GROUP_NAME[G_COUNT] = { "PARTY", "MURK", "POTARK", "SKIIBAL", "SPIRES", "FREIGHT", "POPLOT" };
struct Param { const char* name; float v, def, mn, mx, step; const char* fmt; int grp; bool net; };

enum PId {
    T_STARS, T_INTRO, T_RESULT, T_STATIC, T_GRACE, T_POOL_MURK, T_POOL_POTARK, T_POOL_SKI, T_POOL_TOWER, T_POOL_TRAIN, T_POOL_LOT, T_BOTAIM, T_BOTREACT, T_BOTS_PER_ROUND, T_BOT_PEACE, T_BOT_ICONS,
    T_M_TIME, T_M_SPEED, T_M_WALK, T_M_GRAV, T_M_JUMP, T_M_FOG, T_M_LIGHT, T_M_LIGHTGAP, T_M_DRONES, T_M_WIRE, T_M_ACID, T_M_POOLS, T_M_ROPE,
    T_P_TIME, T_P_SIZE, T_P_ROCKS, T_P_THRUST, T_P_DRAG, T_P_BOOST, T_P_BOOSTCD, T_P_RELOAD, T_P_RANGE, T_P_TURN, T_P_FOG, T_P_ZOOM, T_P_COPIES,
    T_S_TIME, T_S_SLOPE, T_S_GRAV, T_S_MAX, T_S_GRIP, T_S_CARVE, T_S_TURNMAX, T_S_DRAG, T_S_TUCK, T_S_BRAKE, T_S_JUMPMIN, T_S_JUMPMAX, T_S_CHARGE,
    T_S_TREES, T_S_ROCKS, T_S_RAMPS, T_S_CRASH, T_S_BOLT, T_S_RSPEED, T_S_RKILLR,T_S_FOG, T_S_RUNW,
    T_T_TIME, T_T_HEIGHT, T_T_SIZE, T_T_GAP, T_T_SPEED, T_T_GRAV, T_T_RELOAD, T_T_KILLR, T_T_PUSHR, T_T_PUSH, T_T_FOG,
    T_R_TIME, T_R_RATE, T_R_REACH, T_R_PUSH, T_R_LIFT, T_R_WIND, T_R_FOG,
    T_L_TIME, T_L_RATE, T_L_SPEED, T_L_GRAV, T_L_FOG, T_L_PUSH,
    T_COUNT
};
static Param P[T_COUNT] = {
    { "stars to win",        9, 9, 1, 30, 1, "%.0f", G_ALL, true },
    { "match intro s",       6, 6, 0, 15, .5f, "%.1f", G_ALL, true },
    { "scoreboard s",        3, 3, .5f, 15, .5f, "%.1f", G_ALL, true },
    { "tv static s",         1.1f, 1.1f, .3f, 3, .1f, "%.1f", G_ALL, true },
    { "spawn grace s",       1, 1, .25f, 5, .25f, "%.2f", G_ALL, true },
    { "pool: murk",          1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: potark",        1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: skiibal",       1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: spires",        1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: freight",       1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "pool: poplot",        1, 1, 0, 1, 1, "%.0f", G_ALL, true },
    { "bot aim error x",     3, 3, .2f, 10, .1f, "%.1f", G_ALL, true },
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
    { "rocket speed",        48, 48, 10, 150, 1, "%.0f", G_SKI, true },
    { "rocket kill radius",  2.6f, 2.6f, .5f, 8, .1f, "%.1f", G_SKI, true },
    { "fog distance",        75, 75, 8, 200, 1, "%.0f", G_SKI, true },
    { "run width (next)",    150, 150, 40, 400, 10, "%.0f", G_SKI, true },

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

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_TRAIN, true },
    { "bat swing s",         .55f, .55f, .1f, 3, .05f, "%.2f", G_TRAIN, true },
    { "bat reach",           2.5f, 2.5f, 1, 6, .1f, "%.1f", G_TRAIN, true },
    { "bat push",            13, 13, 0, 50, .5f, "%.1f", G_TRAIN, true },
    { "bat lift",            5.5f, 5.5f, 0, 20, .5f, "%.1f", G_TRAIN, true },
    { "wind in the air",     3, 3, 0, 20, .5f, "%.1f", G_TRAIN, true },
    { "fog distance",        75, 75, 10, 200, 5, "%.0f", G_TRAIN, true },

    { "time limit s",        90, 90, 20, 900, 10, "%.0f", G_LOT, true },
    { "knife throw s",       .3f, .3f, .05f, 2, .05f, "%.2f", G_LOT, true },
    { "knife speed",         36, 36, 5, 120, 1, "%.0f", G_LOT, true },
    { "knife gravity",       6, 6, 0, 30, .5f, "%.1f", G_LOT, true },
    { "fog distance",        70, 70, 10, 200, 5, "%.0f", G_LOT, true },
    { "knife knockback",     9, 9, 0, 40, .5f, "%.1f", G_LOT, true },
};
static inline float T(int i) { return P[i].v; }
static inline bool TB(int i) { return P[i].v > .5f; }
static int netParamCount() { int n = 0; for (int i = 0; i < T_COUNT; i++) n += P[i].net; return n; }
