// defs.h - every item, station module, recipe, technology and planet in SPAK.
#pragma once
#include "base.h"

enum Item { I_NONE, I_IRON_ORE, I_COPPER_ORE, I_SILICATE, I_ICE, I_IRON, I_COPPER, I_SILICON, I_WATER, I_OXYGEN, I_HYDROGEN, I_FOOD,
            I_BEAM, I_CIRCUIT, I_HULL, I_CELL, I_CPU, I_FUEL, I_DATA_A, I_DATA_B, I_DATA_C, I_SATELLITE, I_LANDER, I_HE3, I_RARE, I_WARPCORE, I_COUNT };
enum Shape { SH_ROCK, SH_PLATE, SH_CAN, SH_CRATE, SH_CHIP, SH_ORB, SH_BIG };
struct ItemDef { const char* name; vec3 col; int shape; float emis; };
static const ItemDef ITEMS[I_COUNT] = {
    { "-", {0,0,0}, SH_CRATE, 0 },
    { "Iron Ore", {0.45f,0.33f,0.27f}, SH_ROCK, 0 },
    { "Copper Ore", {0.30f,0.55f,0.45f}, SH_ROCK, 0 },
    { "Silicate", {0.62f,0.58f,0.50f}, SH_ROCK, 0 },
    { "Ice", {0.70f,0.88f,1.00f}, SH_ROCK, 0.15f },
    { "Iron Plate", {0.62f,0.64f,0.68f}, SH_PLATE, 0 },
    { "Copper", {0.95f,0.52f,0.28f}, SH_PLATE, 0 },
    { "Silicon", {0.30f,0.32f,0.45f}, SH_PLATE, 0 },
    { "Water", {0.20f,0.50f,1.00f}, SH_CAN, 0.3f },
    { "Oxygen", {0.85f,0.92f,1.00f}, SH_CAN, 0.3f },
    { "Hydrogen", {1.00f,0.45f,0.25f}, SH_CAN, 0.3f },
    { "Food", {0.40f,0.85f,0.30f}, SH_CRATE, 0.1f },
    { "Steel Beam", {0.42f,0.45f,0.50f}, SH_PLATE, 0 },
    { "Circuit", {0.20f,0.75f,0.35f}, SH_CHIP, 0.6f },
    { "Hull Panel", {0.85f,0.86f,0.88f}, SH_PLATE, 0 },
    { "Solar Cell", {0.15f,0.25f,0.75f}, SH_CHIP, 0.3f },
    { "Processor", {0.25f,0.85f,1.00f}, SH_CHIP, 1.0f },
    { "Fuel Cell", {1.00f,0.70f,0.15f}, SH_CAN, 0.8f },
    { "Data Core A", {0.25f,0.55f,1.00f}, SH_ORB, 1.5f },
    { "Data Core B", {0.30f,1.00f,0.45f}, SH_ORB, 1.5f },
    { "Data Core C", {0.85f,0.35f,1.00f}, SH_ORB, 1.5f },
    { "Satellite", {0.90f,0.80f,0.40f}, SH_BIG, 0.2f },
    { "Lander", {0.95f,0.40f,0.30f}, SH_BIG, 0.2f },
    { "Helium-3", {0.70f,1.00f,0.90f}, SH_CAN, 1.0f },
    { "Rare Metal", {0.75f,0.55f,0.95f}, SH_ROCK, 0.4f },
    { "Warp Core", {0.40f,0.90f,1.00f}, SH_ORB, 3.0f },
};

enum BType { B_NONE, B_CORE, B_TUBE, B_TRUSS, B_ROUTER, B_SORTER, B_SUBSTATION, B_SOLAR, B_BATTERY, B_DRONEBAY, B_REFINERY, B_FAB, B_ELECTRO,
             B_HYDRO, B_HAB, B_STORAGE, B_LAB, B_LAUNCH, B_DOCK, B_FUSION, B_GATE, B_DEFLECTOR, B_COUNT };   // new types go at the end: saves store them by number
enum Cat { C_LOGI, C_POWER, C_PROD, C_CREW, C_SCI, C_SPACE, C_COUNT };
static const char* CAT_NAMES[C_COUNT] = { "Logistics", "Power", "Production", "Crew", "Science", "Space" };
static const vec3 CAT_COL[C_COUNT] = { {0.30f,0.85f,1.0f}, {1.0f,0.80f,0.25f}, {1.0f,0.52f,0.20f}, {0.40f,1.0f,0.50f}, {0.75f,0.45f,1.0f}, {1.0f,0.35f,0.35f} };
struct Cost { int item, n; };
struct BDef { const char* name; const char* desc; int w, h; int cat; Cost cost[4]; float power, gen; int crew; int tech; };

enum Tech { T_ROUTING, T_MAGTUBE, T_BATTERY, T_HAB, T_MICRO, T_REFINE, T_DRONES, T_LAUNCH, T_CREW, T_LIFE, T_FREIGHT, T_DEEP, T_EXOTIC, T_FUSION, T_FAB2, T_WARP, T_SHIELD, T_UPGRADE, T_COUNT };   // new techs go at the end (saves)

static const BDef BLD[B_COUNT] = {
    { "-", "", 1, 1, 0, {}, 0, 0, 0, -1 },
    { "Command Core", "The heart of the station. Stores everything that reaches it, keeps 4 crew alive and makes a little power. Can feed one item type back out.", 3, 3, C_CREW, {}, 0, 120, 0, -1 },
    { "Mag Tube", "Carries items. Drag to lay a line. Items go into whatever the tube points at.", 1, 1, C_LOGI, { {I_IRON,1} }, 0, 0, 0, -1 },
    { "Truss", "Structure. Connects modules so crew can reach them.", 1, 1, C_LOGI, { {I_IRON,1} }, 0, 0, 0, -1 },
    { "Router", "Hands items out evenly to every tube leaving it.", 1, 1, C_LOGI, { {I_IRON,2}, {I_CIRCUIT,1} }, 0, 0, 0, T_ROUTING },
    { "Sorter", "The chosen item goes straight on, everything else turns left or right.", 1, 1, C_LOGI, { {I_IRON,2}, {I_CIRCUIT,2} }, 0, 0, 0, T_ROUTING },
    { "Substation", "Power node. Powers modules within 4 cells and links to other nodes within 9.", 1, 1, C_POWER, { {I_BEAM,2}, {I_COPPER,2} }, 0, 0, 0, -1 },
    { "Solar Array", "Tracking wings: 100 kW in sunlight, nothing in the planet's shadow.", 3, 3, C_POWER, { {I_SILICON,6}, {I_BEAM,4}, {I_CIRCUIT,2} }, 0, 100, 0, -1 },
    { "Battery Bank", "Stores 40 MJ of surplus for the eclipse.", 2, 2, C_POWER, { {I_IRON,4}, {I_COPPER,4}, {I_CIRCUIT,2} }, 0, 0, 0, T_BATTERY },
    { "Drone Bay", "Mining drones strip passing asteroids. Pick the ore to target.", 3, 3, C_PROD, { {I_BEAM,8}, {I_CIRCUIT,4} }, 45, 0, 0, -1 },
    { "Refinery", "Smelts ore into plates and melts ice into water. Picks its recipe from what arrives.", 2, 2, C_PROD, { {I_IRON,10}, {I_CIRCUIT,2} }, 50, 0, 0, -1 },
    { "Fabricator", "Assembles components. Pick a recipe.", 3, 3, C_PROD, { {I_BEAM,6}, {I_CIRCUIT,6} }, 75, 0, 1, -1 },
    { "Electrolyzer", "Splits water into oxygen and hydrogen.", 2, 2, C_CREW, { {I_BEAM,6}, {I_COPPER,4}, {I_CIRCUIT,2} }, 60, 0, 0, -1 },
    { "Hydroponics", "Grows food from water under grow lights.", 2, 3, C_CREW, { {I_BEAM,6}, {I_SILICON,4} }, 40, 0, 1, -1 },
    { "Habitat Ring", "A spinning ring with gravity: beds for 6 more crew.", 3, 3, C_CREW, { {I_HULL,6}, {I_BEAM,4}, {I_CIRCUIT,2} }, 30, 0, 0, T_HAB },
    { "Storage Silo", "Adds 600 to station storage. Can feed one item type back out.", 2, 2, C_LOGI, { {I_BEAM,6} }, 0, 0, 0, -1 },
    { "Research Lab", "Turns data cores into research.", 3, 3, C_SCI, { {I_HULL,4}, {I_CIRCUIT,8} }, 60, 0, 1, -1 },
    { "Launch Bay", "Launches satellites and planetary landers. Needs fuel cells.", 3, 3, C_SPACE, { {I_HULL,10}, {I_CPU,6} }, 50, 0, 2, T_LAUNCH },
    { "Docking Port", "Freighters from your outposts unload here.", 2, 3, C_SPACE, { {I_HULL,8}, {I_CPU,4} }, 30, 0, 1, T_FREIGHT },
    { "Fusion Reactor", "1.5 MW, burns a Helium-3 canister every 12 s.", 4, 4, C_POWER, { {I_HULL,20}, {I_CPU,10}, {I_RARE,10} }, 0, 1500, 2, T_FUSION },
    { "Warp Gate", "Feed it 50 Warp Cores and open a road to the stars.", 5, 5, C_SPACE, { {I_HULL,40}, {I_CPU,20}, {I_RARE,20} }, 400, 0, 4, T_WARP },
    { "Deflector", "Projects a field that shields every module within 6 cells from debris storms. Draws full power only during a storm.", 2, 2, C_POWER, { {I_BEAM,6}, {I_CIRCUIT,4}, {I_HULL,2} }, 40, 0, 0, T_SHIELD },
};

struct Recipe { const char* name; int bt; Cost in[3]; Cost out[2]; float time; int tech; };
static const Recipe RECIPES[] = {
    { "Mine Iron Ore", B_DRONEBAY, {}, { {I_IRON_ORE,1} }, 2.0f, -1 },
    { "Mine Copper Ore", B_DRONEBAY, {}, { {I_COPPER_ORE,1} }, 2.0f, -1 },
    { "Mine Silicate", B_DRONEBAY, {}, { {I_SILICATE,1} }, 2.0f, -1 },
    { "Harvest Ice", B_DRONEBAY, {}, { {I_ICE,1} }, 2.0f, -1 },
    { "Iron Plate", B_REFINERY, { {I_IRON_ORE,1} }, { {I_IRON,1} }, 1.6f, -1 },
    { "Copper", B_REFINERY, { {I_COPPER_ORE,1} }, { {I_COPPER,1} }, 1.6f, -1 },
    { "Silicon", B_REFINERY, { {I_SILICATE,1} }, { {I_SILICON,1} }, 2.0f, -1 },
    { "Water", B_REFINERY, { {I_ICE,1} }, { {I_WATER,1} }, 1.0f, -1 },
    { "Electrolysis", B_ELECTRO, { {I_WATER,1} }, { {I_OXYGEN,1}, {I_HYDROGEN,1} }, 2.0f, -1 },
    { "Food", B_HYDRO, { {I_WATER,1} }, { {I_FOOD,1} }, 4.0f, -1 },
    { "Steel Beam", B_FAB, { {I_IRON,2} }, { {I_BEAM,1} }, 2.0f, -1 },
    { "Circuit", B_FAB, { {I_COPPER,1}, {I_SILICON,1} }, { {I_CIRCUIT,2} }, 2.5f, -1 },
    { "Hull Panel", B_FAB, { {I_BEAM,2}, {I_COPPER,1} }, { {I_HULL,1} }, 3.0f, -1 },
    { "Solar Cell", B_FAB, { {I_SILICON,2}, {I_CIRCUIT,1} }, { {I_CELL,1} }, 3.0f, -1 },
    { "Data Core A", B_FAB, { {I_CIRCUIT,1}, {I_IRON,1} }, { {I_DATA_A,1} }, 3.0f, -1 },
    { "Processor", B_FAB, { {I_CIRCUIT,3}, {I_COPPER,1} }, { {I_CPU,1} }, 4.0f, T_MICRO },
    { "Data Core B", B_FAB, { {I_CPU,1}, {I_HULL,1} }, { {I_DATA_B,2} }, 6.0f, T_MICRO },
    { "Fuel Cell", B_FAB, { {I_HYDROGEN,2}, {I_OXYGEN,1}, {I_IRON,1} }, { {I_FUEL,1} }, 2.5f, T_LAUNCH },
    { "Satellite", B_FAB, { {I_HULL,4}, {I_CPU,2}, {I_CELL,2} }, { {I_SATELLITE,1} }, 10.0f, T_LAUNCH },
    { "Lander", B_FAB, { {I_HULL,6}, {I_CPU,2}, {I_FUEL,4} }, { {I_LANDER,1} }, 12.0f, T_FREIGHT },
    { "Data Core C", B_FAB, { {I_HE3,1}, {I_RARE,1}, {I_CPU,1} }, { {I_DATA_C,2} }, 8.0f, T_EXOTIC },
    { "Warp Core", B_FAB, { {I_RARE,5}, {I_HE3,5}, {I_CPU,4} }, { {I_WARPCORE,1} }, 20.0f, T_WARP },
};
static const int NRECIPES = sizeof RECIPES / sizeof RECIPES[0];

struct TechDef { const char* name; const char* desc; int units; int packs; float unitTime; int pre[2]; int col, row; };   // packs: 1 A, 2 B, 4 C
static const TechDef TECHS[T_COUNT] = {
    { "Routing", "Router and Sorter modules.", 10, 1, 8, { -1, -1 }, 0, 0 },
    { "Mag Tubes II", "Every tube moves items twice as fast.", 25, 1, 8, { T_ROUTING, -1 }, 1, 0 },
    { "Batteries", "Battery Bank: ride out the eclipse.", 15, 1, 8, { -1, -1 }, 0, 1 },
    { "Habitation", "Habitat Ring: room for more crew.", 25, 1, 8, { -1, -1 }, 0, 2 },
    { "Microfabrication", "Processor and Data Core B recipes.", 30, 1, 10, { -1, -1 }, 0, 3 },
    { "Refining II", "Refineries work 50% faster.", 20, 3, 12, { T_MICRO, -1 }, 1, 3 },
    { "Drone Swarms", "Drone Bays mine 60% faster.", 20, 3, 12, { T_MICRO, -1 }, 1, 4 },
    { "Orbital Launch", "Launch Bay, Fuel Cell and Satellite recipes.", 30, 3, 12, { T_MICRO, -1 }, 2, 3 },
    { "Crew Training", "Crewed modules work 25% faster.", 25, 3, 12, { T_HAB, T_MICRO }, 1, 2 },
    { "Life Support II", "Crew use 35% less oxygen, food and water.", 25, 3, 12, { T_HAB, T_MICRO }, 2, 2 },
    { "Interplanetary Freight", "Docking Port and Lander recipe. Build outposts on other worlds.", 40, 3, 14, { T_LAUNCH, -1 }, 3, 3 },
    { "Deep Survey", "Survey satellites can find the outer worlds.", 30, 3, 14, { T_LAUNCH, -1 }, 3, 4 },
    { "Exotic Matter", "Data Core C recipe from Helium-3 and rare metals.", 40, 3, 14, { T_FREIGHT, -1 }, 4, 3 },
    { "Fusion Power", "Fusion Reactor: 1.5 MW from Helium-3.", 40, 7, 16, { T_EXOTIC, -1 }, 5, 3 },
    { "Nano Assemblers", "Fabricators work 50% faster.", 40, 7, 16, { T_EXOTIC, -1 }, 5, 4 },
    { "Warp Theory", "Warp Core recipe and the Warp Gate.", 80, 7, 20, { T_FUSION, -1 }, 6, 3 },
    { "Deflectors", "Deflector module: shields nearby modules from debris storms.", 15, 1, 8, { T_BATTERY, -1 }, 1, 1 },
    { "Module Upgrades", "Upgrade production modules and labs to Mk II: 50% faster for 30% more power.", 30, 3, 12, { T_REFINE, -1 }, 2, 4 },
};

enum Sat { S_SURVEY, S_SOLAR, S_COMMS, S_COUNT };
static const char* SAT_NAMES[S_COUNT] = { "Survey Satellite", "Solar Relay", "Comms Relay" };
static const char* SAT_DESC[S_COUNT] = { "Maps the system: each one reveals more worlds and sends a trickle of research.", "Beams 100 kW to the station, day and night.", "Research +15% and freighters 15% faster (up to 4)." };

// Mk II upgrade: what it costs and which modules take it
static const Cost UPGRADE_COST[2] = { {I_CPU,4}, {I_HULL,4} };
static inline bool upgradable(int type) { return type == B_DRONEBAY || type == B_REFINERY || type == B_FAB || type == B_ELECTRO || type == B_HYDRO || type == B_LAB; }

struct PlanetDef { const char* name; const char* desc; float orbit, size, speed; vec3 col; int res[3]; int survey; bool deep; bool rings; };
static const int NPLANETS = 6;
static const PlanetDef PLANETS[NPLANETS] = {
    { "Terra", "Home. Your station circles it every few minutes.", 9.0f, 0.75f, 0.10f, {0.25f,0.45f,0.85f}, { 0, 0, 0 }, 0, false, false },
    { "Luna", "Terra's grey moon. Its regolith is full of Helium-3.", 0, 0.28f, 0.0f, {0.6f,0.6f,0.6f}, { I_HE3, I_SILICATE, I_ICE }, 1, false, false },
    { "Vesta Belt", "A rubble belt of metal-rich rocks.", 15.0f, 0.35f, 0.05f, {0.55f,0.45f,0.38f}, { I_IRON_ORE, I_COPPER_ORE, I_RARE }, 1, false, false },
    { "Ares", "Rust-red, dry, rich in rare metals under the dust.", 12.5f, 0.55f, 0.07f, {0.85f,0.35f,0.18f}, { I_RARE, I_ICE, I_SILICATE }, 2, false, false },
    { "Kronos", "A ringed gas giant. Skim hydrogen and Helium-3 from its clouds.", 21.0f, 1.6f, 0.025f, {0.85f,0.70f,0.45f}, { I_HYDROGEN, I_HE3, I_NONE }, 3, true, true },
    { "Nyx", "A frozen moon at the edge of the system.", 27.0f, 0.45f, 0.015f, {0.6f,0.8f,0.95f}, { I_ICE, I_RARE, I_HE3 }, 4, true, false },
};
