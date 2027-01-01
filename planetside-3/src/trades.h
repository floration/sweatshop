// trades.h - the tables of everything that is not a gun: the ten classes and their abilities, what hangs on the belt, the nine kinds of vehicle each army
// builds its own way, the nine giants and the pieces they are made of, what a mason builds, and the five parts a vehicle can be made better in.
#pragma once
#include "looks.h"

// ---- the armies: one is the middle, one fast but weak, one strong but slow. People, vehicles and abilities alike (guns have their own list, MAKE)
struct Army { float hp, speed, wait, last; };
static const Army ARMY[3] = { { 1.15f, .85f, 1.15f, 1.15f }, { .85f, 1.15f, .85f, .85f }, { 1, 1, 1, 1 } };

// ---- classes, in the order of the first ten kinds of gun: a class's own gun is the kind with its number, the second one KD_TUBED + its number
enum { J_RIFLE, J_RECON, J_JUMP, J_MEDIC, J_ENGI, J_HEAVY, J_SABO, J_SHIELD, J_CREWMAN, J_MASON, JOBS };
struct Trade {
    const char *name, *text, *power, *ptext, *how; // ptext: what the ability does; its %.3g is how long, which each army has its own number for. how: what ends it, what to know
    float last, wait; // how long the ability runs, and until it can be used again
    const char *also, *atext; // what this class can do besides, always. %s: the key that chooses what to build
};
static const Trade TRADE[JOBS] = {
    { "RIFLEMAN", "The plain soldier. Good at everything, best at nothing.", "RUSH", "You run x1.3 and reload x1.5 as fast for %.3g seconds.", "Good for crossing open ground, or for a reload in the middle of a fight.", 6, 24, 0, 0 },
    { "RECON", "Sees first and is not seen.", "CLOAK", "You are nearly invisible for %.3g seconds. Bots farther than 7 m away do not see you.", "Ends at once when you shoot, strike or get hit.", 9, 22, 0, 0 },
    { "AIRBORNE", "Comes over the wall, not through the gate.", "JUMP PACK", "Throws you into the air where you look, at 15 m a second.", "Look up to get onto roofs and walls, look ahead to cross a gap.", 0, 9, "JETS", "Hold it in the air to fly for 1.8 seconds. They fill up again while you stand on something." },
    { "MEDIC", "Brings people back.", "HEALING WAVE", "Plus 55 health for you and everybody of your army within 9 m, at once.", "Not through walls. It does not bring back the dead, your tool does.", 0, 20, "HEALING TOOL", "Hold fire on a soldier up to 7 m away: 34 health a second. On a dead one for 1.3 seconds: back alive. On nobody: 12 a second for you." },
    { "ENGINEER", "Machines, power rooms, and a gun that stands watch.", "SENTRY GUN", "Puts a gun in front of you that shoots at enemies within 46 m by itself.", "Stands for 150 seconds and has 260 health. You have one: a new one replaces it.", 0, 30, "REPAIR TOOL", "Hold fire next to a vehicle of your army: 75 health a second. You also turn the power of a base back on in 5 seconds, others need 15." },
    { "HEAVY", "The wall that walks.", "EXTRA SHIELD", "Fills up your shield and puts 90 more on top, for %.3g seconds.", "What is left of the 90 fades when the time is over.", 8, 26, 0, 0 },
    { "SABOTEUR", "Wears the wrong colors. Opens locks from behind.", "DISGUISE", "Enemy bots farther than 6 m away take you for one of theirs, for %.3g seconds.", "Ends at once when you shoot or get hit.", 20, 30, "HIJACK", "Hold it for 5 seconds beside a slow or standing enemy vehicle: the crew is out and it is yours. Other classes can only steal empty ones." },
    { "SHIELD BEARER", "Stands in front so that others can stand behind.", "PLANTED SHIELD", "Puts a wall of light in front of you, 5 m wide, for %.3g seconds. It stops 900 damage.", "Your army shoots through it, enemies do not. You have one: a new one replaces it.", 16, 24, 0, 0 },
    { "CREWMAN", "Nobody else gets as much out of a vehicle.", "QUICK REPAIR", "The vehicle you sit in or stand beside gets 45 health a second, for %.3g seconds.", "Works while you drive and shoot. Not for giants. In a gunship you have it instead of flares.", 8, 25, 0, 0 },
    { "MASON", "Builds what others hide behind.", "BUILDING FRENZY", "You build x3 as fast for %.3g seconds.", "Begin something big with your tool, press this, and keep building.", 10, 30, "BUILDING TOOL", "Hold fire to build. %s chooses between 7 things, from a low wall to a bunker. Material comes back by itself, x3 as fast in a base of yours." },
};
static int jobLevel(int j) { return KINDLEVEL[j]; }
static const int CLASSCOST = 3000, CRAFTCOST = 3000; // another army's version, once, for ever

// ---- one thing on the belt
enum { GD_FRAG, GD_SMOKE, GD_ROCKET, GD_SENSOR, GD_HOOK, GADGETS };
static const struct { const char *name, *text; int level, many; float back; } GADGET[GADGETS] = {
    { "FRAG GRENADES", "Burst after 2 seconds. 125 damage in the middle", 1, 2, 18 },
    { "SMOKE", "A cloud for 8 seconds. Nobody sees through it", 2, 2, 16 },
    { "ROCKET LAUNCHER", "420 damage to a vehicle, one rocket at a time. In your fourth slot", 25, 3, 20 },
    { "MOTION SENSOR", "Shows every enemy within 45 m, for 60 seconds", 13, 1, 40 },
    { "GRAPPLING HOOK", "Pulls you to what you aim at, up to 60 m", 32, 2, 12 },
};

// ---- what a mason puts up. Half sizes of its blocks, and how long one pair of hands needs
enum { W_LOW, W_HIGH, W_RAMP, W_NEST, W_TOWER, W_BUNKER, W_TRAPS, WORKS };
struct Work { const char *name, *text; float secs, stuff, hp; vec3 half; };
static const Work WORK[WORKS] = {
    { "LOW WALL", "To crouch behind", 3, 10, 500, { 1.6f, .55f, .22f } },
    { "HIGH WALL", "With a slit to shoot through", 6, 20, 900, { 1.8f, 1.3f, .24f } },
    { "RAMP", "Up to 2.4 m", 4, 15, 600, { 1.2f, 1.2f, 2.4f } },
    { "SANDBAG NEST", "Three sides of cover", 8, 30, 1000, { 2.0f, .6f, 1.6f } },
    { "WATCHTOWER", "A platform 5 m up, with a ladder of steps", 15, 45, 1200, { 1.9f, 3.1f, 1.9f } },
    { "BUNKER", "Walls and a roof", 20, 60, 2600, { 2.6f, 1.35f, 2.2f } },
    { "VEHICLE TRAP", "Crossed girders. Wheels and tracks get no further", 5, 20, 800, { 2.6f, .8f, .7f } },
};

// ---- vehicles: nine kinds, each in three versions
enum { C_QUAD, C_BUGGY, C_TRUCK, C_TANK, C_DROP, C_APC, C_SHIP, C_ARTY, C_INTER, CRAFTS, C_GIANT = CRAFTS, MACHINES = CRAFTS + 9 };
static const char* const CRAFTTYPE[CRAFTS] = { "QUAD BIKE", "BUGGY", "TRUCK", "TANK", "DROPSHIP", "CARRIER", "GUNSHIP", "ROCKET TRUCK", "INTERCEPTOR" }; // the same word in every menu, whatever each army calls its own
enum { BK_TROOPS, BK_SUPPLY, BK_FLAK, BACKS }; // the three backs of the truck
static const char* const BACKNAME[BACKS] = { "TROOPS", "SUPPLY", "FLAK" };
static const int SEATS = 14, GPARTS = 8;
struct Craft {
    const char* name[3];
    const char* text;
    float hp, cost, speed;
    float rad, mid; // how wide it is for others, and how high its middle is
    vec3 half;      // the block people, walls and explosions meet; shots hit the model itself (shape.h)
    int gun, gun2, seats, level;
    const char* part; // the fifth thing that can be made better
};
enum { V_GUN, V_GUN2, V_ARMOR, V_ENGINE, V_OWN, VPARTS };
static const struct { const char* name; float step; } VPART[VPARTS] = { { "MAIN GUN", .05f }, { "SECOND GUN", .05f }, { "ARMOR", .05f }, { "ENGINE", .04f }, { "", .10f } };
static const int VPARTCOST[5] = { 80, 160, 300, 440, 620 }, GIANTK = 3; // 1600 a part, 8000 a vehicle; a giant's cost times 2.5
static int vpartCost(int kind, int level) { return kind >= C_GIANT ? VPARTCOST[level] * 5 / 2 : VPARTCOST[level]; }
static bool isAir(int k) { return k == C_DROP || k == C_SHIP || k == C_INTER || k == C_GIANT + 5 || k == C_GIANT + 6 || k == C_GIANT + 8; }
static bool isGiant(int k) { return k >= C_GIANT; }

// the guns of machines, by the numbers of game.h's list; -1 none
#define CRAFT_LIST                                                                                                                                                                                                                       \
    { { "HT-4 MULE", "V1 GRASSHOPPER", "NA-10 GLIDE" }, "Two people, four wheels, very fast. No gun.", 320, 50, 25, 1.2f, .75f, { .75f, .75f, 1.25f }, -1, -1, 2, 3, "SUSPENSION" },                                                          \
    { { "HT-6 JACKAL", "V6 MAYFLY", "NA-16 SKATE" }, "Twin guns on four fast wheels. Thin skin. SHIFT boosts.", 560, 100, 27, 1.7f, 1.0f, { 1.15f, 1.05f, 2.25f }, G_BUGGY, -1, 2, 6, "BOOST" },                                         \
    { { "HT-8 OX", "V8 CARAVAN", "NA-18 TRANSIT" }, "Takes twelve people, 500 supply, or a flak gun to where they are needed.", 950, 150, 19, 2.2f, 1.6f, { 1.42f, 1.5f, 3.6f }, -1, G_FLAKT, 12, 9, "LOAD BED" },                     \
    { { "HT-2 ANVIL", "V3 BADGER", "NA-12 MERIDIAN" }, "A 120 mm cannon and thick plates. Climbs steep ground.", 1900, 350, 10.5f, 2.35f, 1.45f, { 1.8f, 1.35f, 3.35f }, G_TANK, G_TOP, 2, 18, "SMOKE LAUNCHER" },                      \
    { { "HT-30 BARGE", "V30 PELICAN", "NA-30 STRATUS" }, "Fourteen people through the air. Heavy, slow to turn, guns only in the doors.", 900, 250, 36, 3.4f, 0, { 2.3f, 1.7f, 6.2f }, -1, G_DOOR, 14, 23, "LANDING GEAR" },              \
    { { "HT-10 GARRISON", "V10 BURROW", "NA-20 HAVEN" }, "Parked, its ramp opens and your side can deploy at it.", 1700, 250, 12, 2.6f, 1.5f, { 1.75f, 1.5f, 3.45f }, G_APC, -1, 8, 27, "DEPLOYING" },                                       \
    { { "HT-64 VULTURE", "V64 HERON", "NA-64 EQUINOX" }, "Cannons and rockets on the nose, a turning gun for the second seat.", 760, 300, 40, 2.3f, 0, { 1.5f, 1.2f, 3.4f }, G_SHIP, G_TOP, 2, 31, "FLARES" },                         \
    { { "HT-90 AVALANCHE", "V90 THUNDERHEAD", "NA-90 EPICYCLE" }, "Twelve rockets, 120 to 900 m. Has to stand still to fire.", 820, 350, 12, 2.5f, 1.7f, { 1.6f, 1.7f, 3.9f }, G_ARTY, -1, 1, 35, "LAUNCHER" },                          \
    { { "HT-70 PIKE", "V70 SWALLOW", "NA-70 PERIHELION" }, "Cannot hover. Made to take others out of the sky.", 430, 300, 78, 2.6f, 0, { 2.8f, .8f, 3.4f }, G_AIRGUN, -1, 1, 37, "AFTERBURNER" },                                         \
    { { "HT-200 IRONCLAD", "", "" }, "Land battleship. Three rows of cannons on six tracks.", 26000, 3000, 4.2f, 17, 8, { 9, 9, 24 }, G_BROAD, -1, 1, 50, "FIRE CONTROL" },                                                              \
    { { "HT-210 DOORKNOCKER", "", "" }, "Siege ram. Your side deploys behind its plate.", 24000, 3000, 5.0f, 14, 6, { 7.5f, 7, 18 }, G_BROAD, -1, 1, 40, "PLOW" },                                                                       \
    { { "HT-220 LONG ARM", "", "" }, "Rail gun on tracks. Stands still for a while, then hits a base from 900 m.", 22000, 3000, 3.6f, 15, 7, { 7, 9, 26 }, G_RAIL, -1, 1, 45, "LOADER" },                                                 \
    { { "", "V200 TAPROOT", "" }, "Drilling machine. Goes down here and comes up beside a base, with everybody behind it.", 20000, 3000, 6.0f, 13, 5, { 6, 6, 20 }, G_BROAD, -1, 1, 40, "DRILL" },                                        \
    { { "", "V210 STILT", "" }, "Six legs. Steps over walls and canyons and shoots down into them.", 22000, 3000, 7.0f, 14, 17, { 8, 7, 11 }, G_BROAD, -1, 1, 50, "LEGS" },                                                              \
    { { "", "V220 HIVE", "" }, "Swarm mother. Sends out small drones that look for people.", 18000, 3000, 8, 16, 0, { 11, 6, 15 }, G_DRONE, -1, 1, 45, "HATCHERY" },                                                                     \
    { { "", "", "NA-200 SOLSTICE" }, "Flying carrier. Your side jumps from it over whatever it flies to.", 20000, 3000, 9, 22, 0, { 14, 5, 27 }, G_BROAD, -1, 1, 40, "HANGARS" },                                                         \
    { { "", "", "NA-210 HALO" }, "Shield fortress. Nothing shoots through its dome from outside.", 21000, 3000, 4.5f, 14, 7, { 9, 8, 9 }, G_BROAD, -1, 1, 50, "DOME" },                                                                  \
    { { "", "", "NA-220 LIGHTHOUSE" }, "Tower ship with one slow, sweeping beam.", 19000, 3000, 7, 13, 0, { 7, 15, 7 }, G_BEAM, -1, 1, 45, "LENS" },

// giants come apart: a piece has its own health, and the heart can only be hurt when everything else is gone
enum { GP_GUN, GP_MOVE, GP_OWN, GP_HEART };
struct Piece { const char* name; vec3 c, h; float share; int what; }; // as the machine's own space sees it, share of its health
static const Piece PIECE[9][GPARTS] = {
    { { "FRONT TURRET", { 0, 14.2f, 14 }, { 4.2f, 2.6f, 5 }, .13f, GP_GUN }, { "MIDDLE TURRET", { 0, 18.4f, 3 }, { 4, 2.4f, 4.6f }, .13f, GP_GUN }, { "REAR TURRET", { 0, 14.2f, -15 }, { 4.2f, 2.6f, 5 }, .13f, GP_GUN }, { "LEFT TRACKS", { 8.6f, 2.6f, 0 }, { 2.4f, 2.7f, 22 }, .13f, GP_MOVE }, { "RIGHT TRACKS", { -8.6f, 2.6f, 0 }, { 2.4f, 2.7f, 22 }, .13f, GP_MOVE }, { "BRIDGE", { 0, 23, -5 }, { 3.4f, 4, 3.6f }, .10f, GP_OWN }, { "REACTOR", { 0, 8, -6 }, { 5, 4, 8 }, .25f, GP_HEART }, { 0, {}, {}, 0, 0 } },
    { { "RAM", { 0, 5.5f, 19 }, { 7.6f, 5, 2.6f }, .28f, GP_OWN }, { "LEFT GUN", { 6.4f, 10.5f, 6 }, { 1.8f, 1.8f, 3 }, .10f, GP_GUN }, { "RIGHT GUN", { -6.4f, 10.5f, 6 }, { 1.8f, 1.8f, 3 }, .10f, GP_GUN }, { "LEFT TRACKS", { 7, 2.2f, 0 }, { 2, 2.3f, 16 }, .13f, GP_MOVE }, { "RIGHT TRACKS", { -7, 2.2f, 0 }, { 2, 2.3f, 16 }, .13f, GP_MOVE }, { "ENGINE", { 0, 8, -12 }, { 4.6f, 4, 5 }, .26f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
    { { "RAIL", { 0, 15, 12 }, { 2.4f, 2.6f, 20 }, .26f, GP_GUN }, { "LEFT COILS", { 4.6f, 11, -2 }, { 1.6f, 3, 7 }, .11f, GP_OWN }, { "RIGHT COILS", { -4.6f, 11, -2 }, { 1.6f, 3, 7 }, .11f, GP_OWN }, { "LEFT TRACKS", { 6.6f, 2.4f, 0 }, { 2, 2.4f, 22 }, .13f, GP_MOVE }, { "RIGHT TRACKS", { -6.6f, 2.4f, 0 }, { 2, 2.4f, 22 }, .13f, GP_MOVE }, { "CAPACITOR", { 0, 8.5f, -18 }, { 4.4f, 4, 5.4f }, .26f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
    { { "DRILL HEAD", { 0, 5.5f, 20 }, { 5, 5, 6 }, .28f, GP_MOVE }, { "LEFT GUN", { 5.4f, 9.5f, 4 }, { 1.6f, 1.6f, 2.6f }, .10f, GP_GUN }, { "RIGHT GUN", { -5.4f, 9.5f, 4 }, { 1.6f, 1.6f, 2.6f }, .10f, GP_GUN }, { "FRONT HATCH", { 5.4f, 4, -4 }, { 1.4f, 2.6f, 4 }, .11f, GP_OWN }, { "REAR HATCH", { -5.4f, 4, -4 }, { 1.4f, 2.6f, 4 }, .11f, GP_OWN }, { "BOILER", { 0, 6, -14 }, { 4.6f, 4.6f, 6 }, .30f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
    { { "HEAD GUNS", { 0, 15.5f, 12.5f }, { 3.4f, 2.4f, 4 }, .20f, GP_GUN }, { "BELLY GUN", { 0, 10, 2 }, { 2, 1.8f, 3 }, .10f, GP_GUN }, { "FRONT LEGS", { 0, 9, 9 }, { 13, 8, 2.4f }, .13f, GP_MOVE }, { "MIDDLE LEGS", { 0, 9, 0 }, { 14, 8, 2.4f }, .13f, GP_MOVE }, { "REAR LEGS", { 0, 9, -9 }, { 13, 8, 2.4f }, .13f, GP_MOVE }, { "FURNACE", { 0, 19, -6 }, { 4.4f, 4, 5 }, .31f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
    { { "LEFT HATCHERY", { 9.5f, 0, 4 }, { 3.4f, 3.4f, 6 }, .15f, GP_GUN }, { "RIGHT HATCHERY", { -9.5f, 0, 4 }, { 3.4f, 3.4f, 6 }, .15f, GP_GUN }, { "TAIL HATCHERY", { 0, 1, -14 }, { 4, 3, 4 }, .14f, GP_GUN }, { "LEFT FANS", { 12, 3, -6 }, { 4, 1.4f, 4.6f }, .12f, GP_MOVE }, { "RIGHT FANS", { -12, 3, -6 }, { 4, 1.4f, 4.6f }, .12f, GP_MOVE }, { "QUEEN", { 0, -1, 8 }, { 4.4f, 4.4f, 6 }, .32f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
    { { "LEFT BATTERY", { 11.5f, 2, 12 }, { 2, 1.8f, 4 }, .10f, GP_GUN }, { "RIGHT BATTERY", { -11.5f, 2, 12 }, { 2, 1.8f, 4 }, .10f, GP_GUN }, { "LEFT LIFTERS", { 13, -2, -12 }, { 3.6f, 2.6f, 7 }, .15f, GP_MOVE }, { "RIGHT LIFTERS", { -13, -2, -12 }, { 3.6f, 2.6f, 7 }, .15f, GP_MOVE }, { "TOWER", { -6.5f, 9, -4 }, { 2.4f, 4.6f, 5 }, .10f, GP_OWN }, { "HANGAR", { 0, -3.6f, 20 }, { 6, 2.2f, 6 }, .14f, GP_OWN }, { "CORE", { 0, -3, -16 }, { 5, 3, 6 }, .26f, GP_HEART }, { 0, {}, {}, 0, 0 } },
    { { "FIRST PYLON", { 0, 11, 8 }, { 1.8f, 6, 1.8f }, .15f, GP_OWN }, { "SECOND PYLON", { 7, 11, -4 }, { 1.8f, 6, 1.8f }, .15f, GP_OWN }, { "THIRD PYLON", { -7, 11, -4 }, { 1.8f, 6, 1.8f }, .15f, GP_OWN }, { "GUNS", { 0, 5.5f, 10 }, { 4, 1.6f, 1.8f }, .13f, GP_GUN }, { "HOVER RING", { 0, 1.6f, 0 }, { 10, 1.5f, 10 }, .14f, GP_MOVE }, { "GENERATOR", { 0, 8, 0 }, { 3.4f, 4, 3.4f }, .28f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
    { { "LENS", { 0, -11, 0 }, { 3, 3, 3 }, .24f, GP_GUN }, { "UPPER RING", { 0, 9, 0 }, { 7.5f, 1.4f, 7.5f }, .16f, GP_MOVE }, { "LOWER RING", { 0, -4, 0 }, { 7.5f, 1.4f, 7.5f }, .16f, GP_MOVE }, { "MIRRORS", { 0, 3, 0 }, { 5, 2.2f, 5 }, .14f, GP_OWN }, { "STAR", { 0, 15, 0 }, { 3.4f, 4, 3.4f }, .30f, GP_HEART }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 }, { 0, {}, {}, 0, 0 } },
};
static int giantOf(int army, int n) { return C_GIANT + army * 3 + n; }
static int giantArmy(int kind) { return (kind - C_GIANT) / 3; }

// ---- skins of vehicles and of soldiers: the seventeen of the guns, and two special ones each that add a piece (see machines.h and gear.h)
static const Look CRAFTSPECIAL[CRAFTS][SPECIALS] = {
    { { "MAIL ROUTE", PT_STRIPES, { .44f, .30f, .05f }, { .05f, .05f, .055f }, FN_GLOSS, false }, { "SCRAP RACE", PT_PATINA, { .32f, .30f, .28f }, { .25f, .09f, .035f }, FN_METAL, false } },
    { { "SHARK", PT_FADE, { .30f, .34f, .37f }, { .07f, .09f, .11f }, FN_SATIN, false }, { "HOT ROD", PT_CRACKS, { .035f, .03f, .03f }, { 1, .34f, .05f }, FN_GLOSS, true } },
    { { "LONG HAUL", PT_STRIPES, { .11f, .15f, .20f }, { .60f, .56f, .46f }, FN_GLOSS, false }, { "FIELD KITCHEN", PT_CAMO, { .24f, .22f, .15f }, { .10f, .09f, .06f }, FN_MATTE, false } },
    { { "OLD GUARD", PT_BRUSHED, { .34f, .32f, .29f }, { .10f, .06f, .04f }, FN_METAL, false }, { "HEDGE", PT_CAMO, { .14f, .17f, .06f }, { .07f, .09f, .035f }, FN_MATTE, false } },
    { { "RESCUE", PT_BANDS, { .62f, .63f, .62f }, { .55f, .09f, .03f }, FN_SATIN, false }, { "NIGHT FREIGHT", PT_SPECKLE, { .025f, .028f, .04f }, { .35f, .55f, .80f }, FN_SATIN, true } },
    { { "HOMESTEAD", PT_TIGER, { .30f, .21f, .11f }, { .12f, .07f, .035f }, FN_MATTE, false }, { "SIEGE YEAR", PT_PATINA, { .24f, .24f, .24f }, { .20f, .08f, .035f }, FN_METAL, false } },
    { { "WASP", PT_BANDS, { .05f, .05f, .05f }, { .62f, .42f, .03f }, FN_GLOSS, false }, { "STORM CROW", PT_SCALES, { .05f, .055f, .07f }, { .015f, .016f, .022f }, FN_SATIN, false } },
    { { "ORGAN", PT_BRUSHED, { .46f, .36f, .18f }, { .14f, .09f, .05f }, FN_METAL, false }, { "HAILSTONE", PT_DIGITAL, { .50f, .53f, .55f }, { .20f, .24f, .28f }, FN_MATTE, false } },
    { { "RED LINE", PT_STRIPES, { .50f, .50f, .49f }, { .50f, .03f, .025f }, FN_GLOSS, false }, { "COMET", PT_CONTOUR, { .03f, .035f, .06f }, { .30f, .65f, 1 }, FN_SATIN, true } },
};
static const Look JOBSPECIAL[JOBS][SPECIALS] = {
    { { "FIRST WAVE", PT_BANDS, { .16f, .15f, .13f }, { .45f, .06f, .035f }, FN_MATTE, false }, { "VETERAN", PT_PATINA, { .28f, .27f, .25f }, { .16f, .07f, .035f }, FN_METAL, false } },
    { { "TALL GRASS", PT_CAMO, { .22f, .21f, .08f }, { .10f, .11f, .045f }, FN_MATTE, false }, { "ONE BREATH", PT_FADE, { .05f, .055f, .065f }, { .32f, .35f, .38f }, FN_MATTE, false } },
    { { "FREE FALL", PT_STRIPES, { .46f, .47f, .47f }, { .56f, .20f, .03f }, FN_SATIN, false }, { "KITE", PT_CONTOUR, { .05f, .09f, .15f }, { .45f, .55f, .62f }, FN_SATIN, false } },
    { { "NIGHT WARD", PT_BANDS, { .58f, .60f, .60f }, { .10f, .36f, .33f }, FN_SATIN, false }, { "LAST RITES", PT_SPLINTER, { .06f, .06f, .065f }, { .42f, .40f, .36f }, FN_MATTE, false } },
    { { "OVERTIME", PT_BANDS, { .48f, .29f, .03f }, { .05f, .05f, .05f }, FN_SATIN, false }, { "SPARE PARTS", PT_BRUSHED, { .38f, .38f, .38f }, { .20f, .10f, .05f }, FN_METAL, false } },
    { { "BOILERPLATE", PT_PATINA, { .30f, .29f, .28f }, { .26f, .10f, .04f }, FN_METAL, false }, { "SLEDGE", PT_SCALES, { .10f, .10f, .11f }, { .035f, .035f, .04f }, FN_SATIN, false } },
    { { "NOBODY", PT_FADE, { .035f, .037f, .042f }, { .10f, .105f, .115f }, FN_MATTE, false }, { "WIRE", PT_CRACKS, { .04f, .045f, .05f }, { .10f, .80f, .50f }, FN_MATTE, true } },
    { { "GATEKEEPER", PT_BRUSHED, { .42f, .33f, .16f }, { .11f, .08f, .05f }, FN_METAL, false }, { "STANDARD", PT_STRIPES, { .30f, .04f, .035f }, { .58f, .55f, .47f }, FN_GLOSS, false } },
    { { "TEST PILOT", PT_STRIPES, { .56f, .55f, .50f }, { .09f, .16f, .30f }, FN_SATIN, false }, { "GREASE", PT_SPECKLE, { .15f, .13f, .10f }, { .04f, .035f, .03f }, FN_SATIN, false } },
    { { "FOREMAN", PT_PLAIN, { .55f, .36f, .03f }, { .12f, .11f, .10f }, FN_GLOSS, false }, { "STONECUTTER", PT_SPECKLE, { .34f, .33f, .31f }, { .16f, .155f, .15f }, FN_MATTE, false } },
};
static const Look GOLDLOOK = { "GOLD", PT_BRUSHED, { .83f, .58f, .16f }, { .42f, .25f, .05f }, FN_METAL, false }; // a prestige pays for one of these
enum { LK_GOLD = ALLLOOKS, LK_FINAL, LOOKIDS }; // after all others: gold, and the army's final skin
static const Look& finalLook(int army);
const Look& rareLook(int id, int army) { return id == LK_GOLD ? GOLDLOOK : finalLook(army); }
static const int FINALCOST = 100000;
enum { FC_VEHICLES, FC_WEAPONS, FC_BUILDINGS, FC_SELF, FINALS };
static const char* const FINALNAME[3] = { "WHITE HEAT", "LIVING COVER", "EDGE OF LIGHT" };
static const char* const FINALKIND[FINALS] = { "VEHICLES", "WEAPONS", "BUILDINGS", "SOLDIER" };
static const Look FINALLOOK[3] = { { "WHITE HEAT", PT_CRACKS, { .06f, .035f, .03f }, { 1, .48f, .12f }, FN_METAL, true }, { "LIVING COVER", PT_CAMO, { .10f, .26f, .07f }, { .25f, .62f, .18f }, FN_SATIN, true }, { "EDGE OF LIGHT", PT_CONTOUR, { .05f, .07f, .11f }, { .45f, .80f, 1 }, FN_GLOSS, true } };
static const Look& finalLook(int army) { return FINALLOOK[army]; }
static u32 bitsOf(const Look& q) {
    if (q.pat == PT_NONE) return 0;
    auto c = [](vec3 v) { auto f = [](float x) { return (u32)(sqrtf(clampf(x, 0, 1)) * 15 + .5f); }; return f(v.x) << 8 | f(v.y) << 4 | f(v.z); };
    return (u32)q.pat | (u32)q.finish << 4 | (u32)q.glow << 6 | c(q.a) << 8 | c(q.b) << 20;
}
static const Look& anyLook(const Look* special, int id, int army) { return id < LOOKS ? LOOK[id] : id < ALLLOOKS ? special[id - LOOKS] : id == LK_GOLD ? GOLDLOOK : FINALLOOK[army]; }

// ---- prestige
static const int PRESTIGES = 10;
static int opensAt(int level, int prestige) { // every prestige up to the seventh takes an eighth of it off
    const int k = tmin(prestige, 7);
    return tmax(1, (level * (8 - k) + 7) / 8);
}
static const struct { const char *name, *text; } REWARD[PRESTIGES] = {
    { "SECOND BELT", "Carry two gadgets, and pick two kinds of support" }, { "COMMAND VEHICLE", "Your fireteam deploys at any vehicle you drive" }, { "HAND PICKED", "Choose the class of your fireteam" },
    { "TOWER STRIKE", "Once a battle a piece of the tower falls where you point" }, { "BOTH GUNS", "Carry both guns of your class, and have all three kinds of support" }, { "DROP POD", "Deploy anywhere within 500 m of a base of yours" },
    { "VETERAN COMPANY", "Your 25 shoot like veterans and wear your skin" }, { "TWO GIANTS", "Your army gets two giants a battle" }, { "SECOND ABILITY", "Borrow one from any class you own" }, { "GENERAL", "Gold armor, and giants cost x0.5" },
};
enum { PK_RATE, PK_RELOAD, PK_AIM, PK_RECOIL, PK_RUN, PK_SHIELD, PK_WAIT, PK_ARMOR, PK_VGUN, PK_SUPPLY, PICKS };
static const char* const PICKNAME[PICKS] = { "FIRE RATE", "RELOAD SPEED", "AIMING SPEED", "RECOIL", "RUNNING SPEED", "SHIELD", "ABILITY WAIT", "VEHICLE ARMOR", "VEHICLE GUNS", "SUPPLY" };

// ---- command: how many listen to you, and from which level on. Once earned it stays
static const int GROUPS = 4, GROUPLEVEL[GROUPS] = { 5, 15, 30, 50 }, GROUPSIZE[GROUPS] = { 5, 25, 100, 1 << 30 }, GROUPPAY[GROUPS] = { 25, 100, 250, 500 };
static const char* const GROUPNAME[GROUPS] = { "FIRETEAM", "PLATOON", "COMPANY", "ARMY" };
enum { OR_FOLLOW, OR_GO, OR_TAKE, OR_HOLD, OR_RIDE, OR_GUARD, OR_KINDS };
static const char* const ORDERNAME[OR_KINDS] = { "FOLLOW ME", "GO THERE", "TAKE THE BASE", "HOLD THE BASE", "GET IN", "GUARD THE TRUCKS" };
