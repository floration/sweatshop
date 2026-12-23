// rules.h - every number and name in the game. The simulation, the bots, the help texts and the menus all read from here.
#pragma once
#include "base.h"

static const int TPS = 16; // ticks per second. A power of two, so DT is exact
static const float DT = 1.0f / TPS;
static const int PLAYERS = 4;

enum Kind : u8 {
    K_NONE,
    U_HAULER, U_RIFLE, U_LANCER, U_MENDER, U_WHIPPET, U_ANVIL, U_LONGBOW, U_STILT, U_SHRIKE, U_PELICAN,
    B_HALL, B_FARM, B_REFINERY, B_BARRACKS, B_FACTORY, B_AIRFIELD, B_LAB, B_TURRET,
    R_ORE, R_VENT,
    K_COUNT
};
static inline bool isUnit(int k) { return k >= U_HAULER && k <= U_PELICAN; }
static inline bool isBuilding(int k) { return k >= B_HALL && k <= B_TURRET; }
static inline bool isRes(int k) { return k == R_ORE || k == R_VENT; }

enum { A_LIGHT = 1, A_ARMORED = 2, A_STRUCT = 4, A_AIR = 8, A_BIO = 16, A_MECH = 32 };
enum { HIT_GROUND = 1, HIT_AIR = 2 };
enum { SHOT_BULLET, SHOT_ROCKET, SHOT_SHELL, SHOT_ARC, SHOT_BEAM, SHOT_BOMB, SHOT_BOLT };

struct Def {
    const char *name, *blurb;
    int ore, grain, flux, supply;
    float time;    // seconds to make
    float hp, armor, radius, speed, sight;
    int cls;
    float range, dmg, bonus; // bonus against bonusCls
    int bonusCls;
    float cd, splash;
    int hits, shot;
    float turn;    // radians a second
    int from, needs;
};
static const Def DEF[K_COUNT] = {
    { "", "" },
    { "Hauler", "Digs, carries, builds and repairs.", 50, 0, 0, 1, 11, 45, 0, .75f, 8.2f, 20, A_LIGHT | A_MECH, 1.6f, 5, 0, 0, 1.2f, 0, HIT_GROUND, SHOT_BOLT, 9, B_HALL, 0 },
    { "Rifleman", "Cheap and quick to train. Shoots air too.", 50, 10, 0, 1, 14, 52, 0, .55f, 6.6f, 24, A_LIGHT | A_BIO, 14, 6, 0, 0, .62f, 0, HIT_GROUND | HIT_AIR, SHOT_BULLET, 12, B_BARRACKS, 0 },
    { "Lancer", "Rockets that crack armor and aircraft.", 75, 25, 0, 2, 20, 85, 0, .65f, 5.9f, 24, A_BIO, 17, 12, 15, A_ARMORED, 1.5f, 0, HIT_GROUND | HIT_AIR, SHOT_ROCKET, 10, B_BARRACKS, 0 },
    { "Mender", "Keeps soldiers alive. Cannot fight.", 50, 40, 0, 1, 20, 65, 0, .55f, 6.6f, 24, A_LIGHT | A_BIO, 9, 0, 0, 0, .25f, 0, 0, SHOT_BEAM, 12, B_BARRACKS, 0 },
    { "Whippet", "Fast raider. Shreds haulers and riflemen.", 75, 0, 25, 2, 18, 95, 0, 1.15f, 12.5f, 28, A_LIGHT | A_MECH, 13, 9, 8, A_LIGHT, .85f, 0, HIT_GROUND, SHOT_BULLET, 6, B_FACTORY, 0 },
    { "Anvil", "Battle tank. Takes hits, breaks armor.", 150, 0, 75, 3, 30, 215, 1, 1.6f, 6.4f, 26, A_ARMORED | A_MECH, 16.5f, 18, 12, A_ARMORED, 1.25f, 1.6f, HIT_GROUND, SHOT_SHELL, 3.2f, B_FACTORY, 0 },
    { "Longbow", "Siege gun. Deploy it to fire, far outranges turrets.", 150, 0, 110, 3, 36, 115, 0, 1.5f, 5.4f, 26, A_ARMORED | A_MECH, 36, 42, 20, A_STRUCT, 3.0f, 4.0f, HIT_GROUND, SHOT_ARC, 3, B_FACTORY, B_LAB },
    { "Stilt", "Tall walker with a cutting beam. Hits ground and air.", 300, 60, 225, 6, 55, 500, 2, 2.0f, 5.6f, 30, A_ARMORED | A_MECH, 20, 34, 0, 0, 1.4f, 2.6f, HIT_GROUND | HIT_AIR, SHOT_BEAM, 2.4f, B_FACTORY, B_LAB },
    { "Shrike", "Gunship. Goes anywhere, hits anything.", 125, 0, 90, 2, 30, 140, 0, 1.4f, 11, 30, A_LIGHT | A_AIR | A_MECH, 14, 11, 0, 0, .75f, 0, HIT_GROUND | HIT_AIR, SHOT_BOLT, 5, B_AIRFIELD, 0 },
    { "Pelican", "Bomber. Flattens buildings and crowds.", 150, 0, 160, 3, 40, 200, 1, 1.9f, 8.8f, 26, A_ARMORED | A_AIR | A_MECH, 5, 48, 30, A_STRUCT, 2.4f, 4.6f, HIT_GROUND, SHOT_BOMB, 2.6f, B_AIRFIELD, B_LAB },
    // buildings
    { "Hall", "Trains haulers, takes in ore and flux.", 400, 0, 0, 0, 65, 1900, 1, 6.6f, 0, 30, A_ARMORED | A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { "Farm", "Feeds 8, grows grain. Cut it ripe by hand for more.", 90, 0, 0, 0, 18, 380, 0, 5.4f, 0, 18, A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { "Refinery", "Goes on a vent. Three haulers keep it busy.", 75, 0, 0, 0, 20, 480, 1, 3.8f, 0, 18, A_ARMORED | A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { "Barracks", "Trains soldiers. They eat grain.", 150, 0, 0, 0, 36, 1200, 1, 5.2f, 0, 22, A_ARMORED | A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { "Factory", "Builds vehicles. They burn flux.", 150, 0, 75, 0, 42, 1450, 1, 6.2f, 0, 22, A_ARMORED | A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, B_BARRACKS },
    { "Airfield", "Builds aircraft.", 150, 0, 100, 0, 42, 950, 1, 6.0f, 0, 24, A_ARMORED | A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, B_FACTORY },
    { "Lab", "Upgrades, and the big machines.", 125, 25, 50, 0, 40, 750, 1, 4.8f, 0, 22, A_ARMORED | A_STRUCT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, B_FACTORY },
    { "Turret", "Shoots at everything that comes close.", 110, 0, 0, 0, 20, 480, 1, 2.2f, 0, 26, A_ARMORED | A_STRUCT, 20, 15, 0, 0, .8f, 0, HIT_GROUND | HIT_AIR, SHOT_BOLT, 7, 0, B_BARRACKS },
    { "Ore", "Haulers dig it. Runs out.", 0, 0, 0, 0, 0, 1, 0, 1.3f, 0, 0, 0 },
    { "Vent", "Build a refinery on it.", 0, 0, 0, 0, 0, 1, 0, 3.0f, 0, 0, 0 },
};

// upgrades, researched at a lab
enum { UP_WEAPONS, UP_PLATING, UP_SEED, UP_MOTORS, UP_COUNT };
struct UpDef {
    const char *name, *blurb;
    int max, ore, grain, flux; // times the level
    float time;
};
static const UpDef UPS[UP_COUNT] = {
    { "Weapons", "+12% damage for everything, three times over.", 3, 100, 0, 100, 60 },
    { "Plating", "+1 armor for units and buildings, three times over.", 3, 100, 0, 100, 60 },
    { "Better seed", "Farms ripen a third faster.", 1, 100, 50, 0, 45 },
    { "Motors", "Every unit moves 12% faster.", 1, 100, 0, 100, 55 },
};
static const int Q_UP = 64; // in a building's queue: Q_UP + upgrade

// what the commander can do in person. Costs charge, which fills by itself
enum { P_OVERCLOCK, P_MEND, P_SCAN, P_BARRAGE, P_COUNT };
struct PowDef {
    const char *name, *blurb;
    float cost, radius;
};
static const PowDef POW[P_COUNT] = {
    { "Overclock", "The building you look at works 60% faster for 20 seconds.", 25, 0 },
    { "Mend", "Repairs and heals everyone of yours in the circle.", 35, 9 },
    { "Scan", "Shows a piece of ground for 10 seconds.", 30, 24 },
    { "Barrage", "Shells from orbit after two seconds. Hits everyone there.", 70, 7 },
};
static const float CHARGE_RATE = .75f, POWER_REACH = 130;

static const int SUPPLY_MAX = 160, HALL_FEEDS = 14, FARM_FEEDS = 8;
static const float RIPE_TIME = 42, RIPE_WINDOW = 9;
static const int FARM_YIELD = 22;
static const int ORE_LOAD = 6, FLUX_LOAD = 5;
static const float DIG_TIME = 2.2f, PUMP_TIME = 1.7f;
static const int ORE_FIELD = 1350, ORE_RICH = 1800, FLUX_VENT = 2600;
static const float COLLAPSE_AT = 23 * 60.0f, MATCH_END = 29.5f * 60.0f;
static const float AIR_HIGH = 9;

static const vec3 TEAMCOL[PLAYERS] = { { .10f, .42f, .95f }, { .92f, .20f, .10f }, { .96f, .66f, .06f }, { .58f, .22f, .90f } };
static const char* const COLNAME[PLAYERS] = { "Azure", "Vermilion", "Amber", "Violet" };
