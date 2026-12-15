// data.h - every table in the game: materials, machines and their recipes, tools, rigs, crew, technologies and sites.
// All the balance numbers live here.
#pragma once
#include "base.h"

// ------------------------------------------------------------------ materials
enum Item {
    DIRT, CLAY, SAND, GRAVEL, STONE, COAL, CU_ORE, SN_ORE, FE_ORE, AG_ORE, AU_ORE, GEM_RAW, BAUXITE, PT_ORE, U_ORE, MANTLE, COREMET,
    CU_CON, SN_CON, FE_CON, AG_CON, AU_CON, PT_CON, AL_CON, U_CON,
    CU_BAR, SN_BAR, FE_BAR, AG_BAR, AU_BAR, PT_BAR, AL_BAR,
    CU_PURE, AG_PURE, AU_PURE, PT_PURE,
    BRICK, GLASS, CUT_STONE, COKE, BRONZE, STEEL, WIRE, GEM_CUT, FUEL_ROD,
    N_ITEMS
};
enum Cat { C_RAW, C_CON, C_BAR, C_PURE, C_MAT };
struct ItemDef { const char* name; double price; u32 col; int cat; const char* desc; };
static const ItemDef ITEMS[N_ITEMS] = {
    { "Dirt",          1.5,   0x7a5537, C_RAW, "Plain dirt. Sells for pennies, sieves into better things." },
    { "Clay",          3,     0xb0694e, C_RAW, "Fire it in a kiln for bricks." },
    { "Sand",          2.5,   0xdcc382, C_RAW, "Melts into glass in a kiln." },
    { "Gravel",        2,     0x8c877d, C_RAW, "Road fill. Cheap and heavy." },
    { "Stone",         4,     0x9a9aa0, C_RAW, "Cut it into building blocks." },
    { "Coal",          12,    0x3c3c44, C_RAW, "Fuel for kilns, furnaces and steam engines." },
    { "Copper Ore",    20,    0x3ca078, C_RAW, "Green malachite. Crush, then smelt." },
    { "Tin Ore",       24,    0x8a7e74, C_RAW, "Cassiterite. Tin hardens copper into bronze." },
    { "Iron Ore",      14,    0xa84632, C_RAW, "Haematite. Needs a blast furnace and coke." },
    { "Silver Ore",    90,    0xbec3cd, C_RAW, "Argentite. Smelts in a bloomery." },
    { "Gold Ore",      400,   0xf0c83c, C_RAW, "Quartz threaded with gold." },
    { "Rough Gems",    1200,  0x78c8e6, C_RAW, "Uncut stones. A lapidary multiplies their worth." },
    { "Bauxite",       30,    0xc86e46, C_RAW, "Aluminium's ore. Needs the Hall process." },
    { "Platinum Ore",  2000,  0xd2d7e1, C_RAW, "Rare and stubborn. Blast furnace work." },
    { "Uranium Ore",   600,   0x96dc50, C_RAW, "Pitchblende. Crush it to yellowcake." },
    { "Mantle Rock",   25,    0x5a8c46, C_RAW, "Peridotite from below the crust. Crush for gems and metal." },
    { "Core Metal",    80,    0xb4a08c, C_RAW, "Iron-nickel from the heart of the world." },
    { "Copper Conc.",  44,    0x50c896, C_CON, "Crushed, washed copper ore." },
    { "Tin Conc.",     52,    0xa89a8c, C_CON, "Crushed, washed tin ore." },
    { "Iron Conc.",    30,    0xc85a40, C_CON, "Crushed, washed iron ore." },
    { "Silver Conc.",  200,   0xd2d7e1, C_CON, "Crushed, washed silver ore." },
    { "Gold Dust",     900,   0xffd850, C_CON, "Panned and crushed gold." },
    { "Platinum Conc.",4400,  0xe1e6f0, C_CON, "Platinum group concentrate." },
    { "Alumina",       66,    0xe6d2c8, C_CON, "Refined bauxite, ready for the arc smelter." },
    { "Yellowcake",    1300,  0xe6dc3c, C_CON, "Uranium concentrate." },
    { "Copper Bar",    90,    0xdc7846, C_BAR, "Bloomery copper." },
    { "Tin Bar",       110,   0xbeb9b4, C_BAR, "Soft white tin." },
    { "Pig Iron",      70,    0x78787d, C_BAR, "Blast furnace iron." },
    { "Silver Bar",    420,   0xe1e6eb, C_BAR, "Crude silver." },
    { "Gold Bar",      1900,  0xffc832, C_BAR, "Crude gold." },
    { "Platinum Bar",  9000,  0xe6ebf5, C_BAR, "Crude platinum." },
    { "Aluminium",     200,   0xc8d2dc, C_BAR, "Light metal from the arc smelter." },
    { "Pure Copper",   140,   0xff8c50, C_PURE, "Electrolytic copper, 99.99%." },
    { "Fine Silver",   650,   0xf5faff, C_PURE, "Electrolytic silver." },
    { "Fine Gold",     2900,  0xffe064, C_PURE, "Four nines gold." },
    { "Fine Platinum", 14000, 0xffffff, C_PURE, "Refined platinum." },
    { "Bricks",        9,     0xb4503c, C_MAT, "Builds kilns, furnaces, bunkhouses." },
    { "Glass",         14,    0x96dcdc, C_MAT, "For labs and refineries." },
    { "Cut Stone",     10,    0xb4b4aa, C_MAT, "Dressed blocks for widening mines." },
    { "Coke",          30,    0x504646, C_MAT, "Baked coal. Blast furnaces need it." },
    { "Bronze",        140,   0xc8913c, C_MAT, "Copper and tin. Tools and gears." },
    { "Steel",         160,   0x8ca0b4, C_MAT, "The backbone of every big machine." },
    { "Wire",          130,   0xe6823c, C_MAT, "Copper wire for anything electric." },
    { "Cut Gems",      4000,  0x8cf0ff, C_MAT, "Faceted stones." },
    { "Fuel Rods",     12000, 0x8cff64, C_MAT, "Reactor fuel." },
};

// ------------------------------------------------------------------ technologies
enum Tech {
    T_SIFT, T_BARROW, T_KILN, T_MASON, T_TIMBER, T_STAMP, T_LEDGER, T_BLOOM, T_DRAFT, T_BLASTING, T_FOREMAN, T_RAILS, T_COKE, T_BRONZE, T_HOUSING,
    T_BLAST, T_STEEL, T_GEMS, T_RAILROAD, T_HEADFRAME, T_STEAM, T_SLIDERULE, T_CONVEYOR, T_STEAMSHOVEL, T_WIRE, T_FLOTATION, T_DYNAMITE, T_TELEGRAPH,
    T_ELECTRO, T_LIGHT, T_PNEUMATIC, T_DEEPSHAFT, T_HALL, T_HYDRAULIC, T_BUCKETWHEEL, T_GLOBAL, T_COMPUTER, T_AUTOMATION, T_FISSION, T_SUPERDEEP,
    T_TBM, T_PLASMA, T_GEOTHERM, T_EXCHANGE, T_AI, T_MANTLEDRILL, T_VONNEUMANN, T_FUSION, T_SHIELD, T_GRAVITON, T_CORETAP, T_SINGULARITY,
    N_TECH
};
struct Amt { int item; double n; };
struct TechDef { const char* name; double rp; double cash; Amt mat; int pre[2]; const char* desc; };
static const TechDef TECHS[N_TECH] = {
    { "Sifting",            2,     0,     {0,0},           {-1,-1}, "Build sieves: dirt into sand, gravel and gold dust." },
    { "Wheelbarrows",       3,     0,     {0,0},           {-1,-1}, "Haulers move 50% more." },
    { "Fire Clay",          4,     0,     {0,0},           {-1,-1}, "Build kilns: clay to bricks, sand to glass." },
    { "Stonecutting",       8,     0,     {0,0},           {-1,-1}, "Build stonecutters: stone to cut stone." },
    { "Timbering",          12,    50,    {0,0},           {T_MASON,-1}, "Shore up shafts. Opens deeper layers and the Hill Quarry." },
    { "Stamp Mill",         20,    100,   {BRICK,10},      {T_KILN,-1}, "Build stamp mills: crush ore into concentrate." },
    { "Bookkeeping",        25,    200,   {0,0},           {-1,-1}, "Hire brokers. Each one auto-sells a commodity." },
    { "Bloomery",           35,    300,   {BRICK,30},      {T_STAMP,-1}, "Build bloomeries: smelt copper, tin, silver and gold." },
    { "Drafting Tables",    50,    500,   {GLASS,20},      {T_KILN,-1}, "Build research labs that turn materials into research." },
    { "Blasting Powder",    60,    800,   {COAL,40},       {T_TIMBER,-1}, "Miners dig 50% faster. Opens harder rock." },
    { "Supervision",        80,    1000,  {0,0},           {T_LEDGER,-1}, "Hire foremen: +8% to all mining and machines each." },
    { "Mine Rails",         100,   1500,  {CU_BAR,10},     {T_BARROW,T_BLOOM}, "Haulers push carts: hauling x2." },
    { "Coking",             120,   2000,  {BRICK,60},      {T_BLOOM,-1}, "Build coke ovens: coal to coke." },
    { "Bronze Casting",     150,   2500,  {SN_BAR,10},     {T_BLOOM,-1}, "Build foundries and cast bronze." },
    { "Company Town",       150,   3000,  {CUT_STONE,50},  {T_FOREMAN,-1}, "Bunkhouses hold five times the crew." },
    { "Blast Furnace",      300,   6000,  {COKE,30},       {T_COKE,-1}, "Build blast furnaces: iron and platinum." },
    { "Bessemer Steel",     600,   12000, {FE_BAR,50},     {T_BLAST,T_BRONZE}, "Foundries make steel from pig iron and coke." },
    { "Gem Cutting",        800,   15000, {BRONZE,20},     {T_STAMP,T_BRONZE}, "Build lapidaries: rough gems to cut gems." },
    { "Railroad",           1000,  25000, {STEEL,100},     {T_RAILS,T_STEEL}, "Bigger markets: prices hold up 8x better." },
    { "Headframe & Cage",   1200,  30000, {STEEL,80},      {T_TIMBER,T_STEEL}, "Hauling x2. Opens deep layers and the Mountain Lode." },
    { "Steam Power",        1500,  40000, {STEEL,100},     {T_STEEL,-1}, "Build steam engines that burn coal for power." },
    { "Slide Rules",        2000,  50000, {BRONZE,50},     {T_DRAFT,-1}, "Engineers and labs research twice as fast." },
    { "Conveyor Belts",     2500,  80000, {STEEL,200},     {T_STEAM,-1}, "Each operator runs two machines. Hauling x1.5." },
    { "Steam Shovel",       3000,  100000,{STEEL,200},     {T_STEAM,-1}, "Build steam shovels in your mines." },
    { "Wire Drawing",       3500,  120000,{CU_BAR,200},    {T_STEAM,-1}, "Build wire mills." },
    { "Froth Flotation",    4000,  150000,{GLASS,200},     {T_STAMP,T_STEAM}, "Stamp mills recover 50% more concentrate." },
    { "Dynamite",           5000,  200000,{COKE,300},      {T_BLASTING,T_STEAM}, "Miners dig twice as fast. Opens very hard rock." },
    { "Telegraph",          6000,  300000,{WIRE,200},      {T_WIRE,-1}, "Markets x8 deeper. Each broker handles 3 commodities." },
    { "Electrolysis",       8000,  400000,{WIRE,300},      {T_WIRE,-1}, "Build electro-refineries: crude bars to pure metal." },
    { "Electric Lighting",  10000, 500000,{GLASS,500},     {T_WIRE,-1}, "Miners work 50% faster underground." },
    { "Pneumatics",         15000, 800000,{STEEL,500},     {T_STEAM,T_WIRE}, "Unlocks the jackhammer." },
    { "Deep Shafts",        25000, 1.5e6, {STEEL,1000},    {T_HEADFRAME,T_ELECTRO}, "Hauling x2. Opens the deep layers." },
    { "Hall Process",       40000, 3e6,   {WIRE,1000},     {T_ELECTRO,-1}, "Build arc smelters: aluminium. Opens the Desert Basin." },
    { "Hydraulics",         70000, 8e6,   {AL_BAR,300},    {T_PNEUMATIC,T_HALL}, "Unlocks the hydraulic drill." },
    { "Bucket-Wheel",       1e5,   1.5e7, {STEEL,3000},    {T_STEAMSHOVEL,T_HYDRAULIC}, "Build bucket-wheel excavators." },
    { "Global Trade",       1.5e5, 3e7,   {BRONZE,3000},   {T_TELEGRAPH,T_RAILROAD}, "Markets x20 deeper." },
    { "Computers",          2.5e5, 6e7,   {WIRE,5000},     {T_SLIDERULE,T_HALL}, "Research x5. Each broker handles 10 commodities." },
    { "Automation",         4e5,   1.2e8, {AL_BAR,3000},   {T_COMPUTER,T_CONVEYOR}, "Each operator runs five times as many machines. Hauling x2." },
    { "Nuclear Fission",    8e5,   3e8,   {STEEL,20000},   {T_COMPUTER,-1}, "Fuel fabricators and fission reactors." },
    { "Superdeep Boring",   1.5e6, 8e8,   {STEEL,40000},   {T_DEEPSHAFT,T_BUCKETWHEEL}, "Opens the deepest layers of every claim." },
    { "Tunnel Boring",      3e6,   2e9,   {AL_BAR,20000},  {T_BUCKETWHEEL,T_FISSION}, "Build tunnel boring machines." },
    { "Plasma Cutting",     5e6,   5e9,   {PT_PURE,100},   {T_FISSION,-1}, "Unlocks the plasma lance." },
    { "Geothermal Taps",    8e6,   4e9, {STEEL,1e5},     {T_SUPERDEEP,-1}, "Build geothermal plants: free power." },
    { "Commodity Exchange", 1.2e7, 1e10, {AU_PURE,1000},  {T_GLOBAL,T_COMPUTER}, "Markets x50 deeper." },
    { "Machine Minds",      2e7,   3e10, {GEM_CUT,2000},  {T_AUTOMATION,T_COMPUTER}, "Research x20. Operators run ten times as many machines." },
    { "Mantle Drill",       4e7,   8e10, {PT_PURE,2000},  {T_TBM,T_GEOTHERM}, "Build mantle drills. Opens the Continental Crust." },
    { "Self-Replication",   1e8,   4e11, {GEM_CUT,2e4},   {T_AI,T_MANTLEDRILL}, "Replicator diggers that build copies of themselves." },
    { "Fusion Power",       2e8,   5e12,  {FUEL_ROD,500},  {T_AI,T_FISSION}, "Build fusion tori." },
    { "Thermal Shielding",  4e8,   2e13,  {PT_PURE,5e4},   {T_GEOTHERM,T_PLASMA}, "Dig through molten rock: opens the mantle." },
    { "Graviton Lensing",   8e8,   1e14,  {GEM_CUT,1e5},   {T_FUSION,-1}, "Unlocks the graviton spade." },
    { "Core Tap",           2e9,   1e16,  {FUEL_ROD,1e4},  {T_VONNEUMANN,T_SHIELD}, "Opens the outer core." },
    { "Singularity Pick",   6e9,   1e19,  {GEM_CUT,1e7},   {T_CORETAP,T_GRAVITON}, "The last tool. Replicators breed twice as fast. Opens the inner core." },
};

// ------------------------------------------------------------------ machines and recipes
enum Mach { M_SIEVE, M_KILN, M_MASON, M_CRUSHER, M_FURNACE, M_COKE, M_BLAST, M_FOUNDRY, M_LAPIDARY, M_LAB, M_STEAM, M_WIREMILL, M_REFINERY, M_ARC, M_FUELFAB, M_REACTOR, M_GEO, M_FUSION, N_MACH };
struct MachDef { const char* name; const char* desc; int tech; double cash; Amt mat[2]; float speed; float powerUse; float powerGen; };
static const MachDef MACHS[N_MACH] = {
    { "Sieve",           "A wooden frame and a mesh. Shake dirt through it.",           T_SIFT,     40,    {{0,0},{0,0}},                     0.6f, 0, 0 },
    { "Kiln",            "Fires clay into bricks and sand into glass. Burns coal.",      T_KILN,     200,   {{0,0},{0,0}},                     0.4f, 0, 0 },
    { "Stonecutter",     "Saws and chisels. Stone into cut stone.",                      T_MASON,    350,   {{BRICK,20},{0,0}},                0.4f, 0, 0 },
    { "Stamp Mill",      "Iron stamps pound ore into concentrate.",                      T_STAMP,    900,   {{BRICK,40},{0,0}},                0.35f, 0, 0 },
    { "Bloomery",        "A clay chimney furnace for the softer metals. Burns coal.",    T_BLOOM,    2000,  {{BRICK,80},{CUT_STONE,20}},       0.25f, 0, 0 },
    { "Coke Oven",       "Bakes coal into hot, clean coke.",                             T_COKE,     3500,  {{BRICK,120},{0,0}},               0.3f, 0, 0 },
    { "Blast Furnace",   "Iron and platinum, fired with coke.",                          T_BLAST,    15000, {{BRICK,300},{CUT_STONE,150}},     0.3f, 0, 0 },
    { "Foundry",         "Alloys: bronze, and steel once you know how.",                 T_BRONZE,   9000,  {{BRICK,200},{CUT_STONE,50}},      0.5f, 0, 0 },
    { "Lapidary",        "Grinds rough stones into faceted gems.",                       T_GEMS,     25000, {{GLASS,60},{BRONZE,40}},          0.12f, 0, 0 },
    { "Research Lab",    "Burns through materials to make research points.",            T_DRAFT,    5000,  {{GLASS,50},{CUT_STONE,50}},       0.5f, 0, 0 },
    { "Steam Engine",    "Burns coal, makes 10 power.",                                  T_STEAM,    30000, {{BRONZE,100},{STEEL,100}},        1.0f, 0, 10 },
    { "Wire Mill",       "Draws copper into wire. Uses 3 power.",                        T_WIRE,     40000, {{STEEL,150},{0,0}},               0.5f, 3, 0 },
    { "Electro-Refinery","Plates crude bars into pure metal. Uses 12 power.",            T_ELECTRO,  150000,{{GLASS,300},{WIRE,200}},          0.3f, 12, 0 },
    { "Arc Smelter",     "Aluminium from alumina, steel from ore. Uses 50 power.",       T_HALL,     2.5e6, {{STEEL,800},{WIRE,600}},          0.5f, 50, 0 },
    { "Fuel Fabricator", "Packs yellowcake into fuel rods. Uses 80 power.",              T_FISSION,  6e7,   {{STEEL,3000},{AL_BAR,500}},       0.06f, 80, 0 },
    { "Fission Reactor", "Burns fuel rods, makes 2,500 power.",                          T_FISSION,  2.5e8, {{STEEL,8000},{GLASS,3000}},       1.0f, 0, 2500 },
    { "Geothermal Plant","Taps the planet's heat. 40,000 power, no fuel.",               T_GEOTHERM, 8e9,   {{STEEL,3e4},{WIRE,1e4}},          1.0f, 0, 40000 },
    { "Fusion Torus",    "A bottled star. 5 million power, no fuel.",                    T_FUSION,   3e12,  {{PT_PURE,5000},{AL_BAR,1e5}},     1.0f, 0, 5e6 },
};
struct RecipeDef { int mach; Amt in[3]; Amt out[3]; int tech; double rp; };
static const RecipeDef RECIPES[] = {
    { M_SIEVE,    {{DIRT,1}},                        {{SAND,.35},{GRAVEL,.25},{AU_CON,.0015}}, -1, 0 },
    { M_KILN,     {{CLAY,1},{COAL,.1}},              {{BRICK,1}},                    -1, 0 },
    { M_KILN,     {{SAND,1},{COAL,.15}},             {{GLASS,.8}},                   -1, 0 },
    { M_MASON,    {{STONE,1}},                       {{CUT_STONE,.8}},               -1, 0 },
    { M_CRUSHER,  {{CU_ORE,1}},                      {{CU_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{SN_ORE,1}},                      {{SN_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{FE_ORE,1}},                      {{FE_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{AG_ORE,1}},                      {{AG_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{AU_ORE,1}},                      {{AU_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{PT_ORE,1}},                      {{PT_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{BAUXITE,1}},                     {{AL_CON,.5}},                  -1, 0 },
    { M_CRUSHER,  {{U_ORE,1}},                       {{U_CON,.5}},                   -1, 0 },
    { M_CRUSHER,  {{MANTLE,1}},                      {{GEM_RAW,.01},{PT_CON,.004},{FE_CON,.08}}, -1, 0 },
    { M_CRUSHER,  {{COREMET,1}},                     {{FE_CON,.6},{PT_CON,.02},{AU_CON,.01}}, -1, 0 },
    { M_FURNACE,  {{CU_CON,1},{COAL,.5}},            {{CU_BAR,.8}},                  -1, 0 },
    { M_FURNACE,  {{SN_CON,1},{COAL,.5}},            {{SN_BAR,.8}},                  -1, 0 },
    { M_FURNACE,  {{AG_CON,1},{COAL,.5}},            {{AG_BAR,.8}},                  -1, 0 },
    { M_FURNACE,  {{AU_CON,1},{COAL,.5}},            {{AU_BAR,.8}},                  -1, 0 },
    { M_COKE,     {{COAL,1}},                        {{COKE,.6}},                    -1, 0 },
    { M_BLAST,    {{FE_CON,1},{COKE,.4}},            {{FE_BAR,.9}},                  -1, 0 },
    { M_BLAST,    {{PT_CON,1},{COKE,.5}},            {{PT_BAR,.8}},                  -1, 0 },
    { M_FOUNDRY,  {{CU_BAR,.9},{SN_BAR,.1}},         {{BRONZE,1}},                   T_BRONZE, 0 },
    { M_FOUNDRY,  {{FE_BAR,1},{COKE,.2}},            {{STEEL,1}},                    T_STEEL, 0 },
    { M_LAPIDARY, {{GEM_RAW,1}},                     {{GEM_CUT,.5}},                 -1, 0 },
    { M_LAB,      {{GLASS,.2},{CUT_STONE,.2}},       {},                             -1, 2 },
    { M_LAB,      {{CU_PURE,.1},{GLASS,.3}},         {},                             T_ELECTRO, 8 },
    { M_LAB,      {{WIRE,.3},{AL_BAR,.2}},           {},                             T_HALL, 60 },
    { M_LAB,      {{GEM_CUT,.05},{PT_PURE,.05}},     {},                             T_PLASMA, 800 },
    { M_LAB,      {{FUEL_ROD,.02},{GEM_CUT,.2}},     {},                             T_FUSION, 2e4 },
    { M_STEAM,    {{COAL,.25}},                      {},                             -1, 0 },
    { M_WIREMILL, {{CU_BAR,1}},                      {{WIRE,1}},                     -1, 0 },
    { M_WIREMILL, {{CU_PURE,1}},                     {{WIRE,1.3}},                   T_ELECTRO, 0 },
    { M_REFINERY, {{CU_BAR,1}},                      {{CU_PURE,.95}},                -1, 0 },
    { M_REFINERY, {{AG_BAR,1}},                      {{AG_PURE,.95}},                -1, 0 },
    { M_REFINERY, {{AU_BAR,1}},                      {{AU_PURE,.95}},                -1, 0 },
    { M_REFINERY, {{PT_BAR,1}},                      {{PT_PURE,.95}},                -1, 0 },
    { M_ARC,      {{AL_CON,1}},                      {{AL_BAR,.5}},                  -1, 0 },
    { M_ARC,      {{FE_CON,1}},                      {{STEEL,.7}},                   -1, 0 },
    { M_FUELFAB,  {{U_CON,1}},                       {{FUEL_ROD,.2}},                -1, 0 },
    { M_REACTOR,  {{FUEL_ROD,.002}},                 {},                             -1, 0 },
};
static const int N_RECIPES = sizeof RECIPES / sizeof RECIPES[0];

// ------------------------------------------------------------------ tools (yours, and the standard issue for your miners)
struct ToolDef { const char* name; double power; double cash; Amt mat[2]; int tech; };
static const ToolDef TOOLS[] = {
    { "Bare Hands",       0.25, 0,      {{0,0},{0,0}},               -1 },
    { "Garden Trowel",    0.6,  6,      {{0,0},{0,0}},               -1 },
    { "Spade",            1.5,  45,     {{0,0},{0,0}},               -1 },
    { "Copper Pick",      4,    400,    {{CU_BAR,10},{0,0}},         T_BLOOM },
    { "Bronze Pick",      10,   3000,   {{BRONZE,25},{0,0}},         T_BRONZE },
    { "Steel Pick",       25,   20000,  {{STEEL,60},{0,0}},          T_STEEL },
    { "Jackhammer",       80,   2.5e5,  {{STEEL,200},{WIRE,80}},     T_PNEUMATIC },
    { "Hydraulic Drill",  300,  5e6,    {{STEEL,800},{AL_BAR,300}},  T_HYDRAULIC },
    { "Plasma Lance",     2000, 3e8,    {{PT_PURE,500},{AL_BAR,5000}}, T_PLASMA },
    { "Graviton Spade",   3e4,  1e11,   {{GEM_CUT,5e4},{0,0}},       T_GRAVITON },
    { "Singularity Pick", 1e6,  1e14,   {{FUEL_ROD,1e5},{0,0}},      T_SINGULARITY },
};
static const int N_TOOLS = sizeof TOOLS / sizeof TOOLS[0];

// ------------------------------------------------------------------ rigs: big machines that dig and haul on their own
enum Rig { R_SHOVEL, R_BUCKET, R_TBM, R_MANTLE, R_REPL, N_RIG };
struct RigDef { const char* name; double rate; double power; double cash; Amt mat[2]; int tech; double growth; const char* desc; };
static const RigDef RIGS[N_RIG] = {
    { "Steam Shovel",   300,  6,    8e4,  {{STEEL,150},{BRONZE,50}},  T_STEAMSHOVEL, 1.3, "Digs and loads 300 t/s. Uses 6 power." },
    { "Bucket-Wheel",   8000, 120,  6e6,  {{STEEL,2500},{WIRE,600}},  T_BUCKETWHEEL, 1.3, "A rotating wheel of buckets. 8,000 t/s, 120 power." },
    { "Boring Machine", 2e5,  2000, 5e8,  {{STEEL,3e4},{AL_BAR,6000}},T_TBM,         1.3, "Tunnel boring machine. 200,000 t/s, 2,000 power." },
    { "Mantle Drill",   1e7,  1e5,  2e11, {{STEEL,1e6},{PT_PURE,2e4}},T_MANTLEDRILL, 1.3, "Drills through anything. 10M t/s, 100,000 power." },
    { "Replicator",     1e9,  0,    1e14, {{GEM_CUT,1e6},{0,0}},      T_VONNEUMANN,  10,  "Digs 1B t/s, needs no power, and builds copies of itself. The fleet works every claim." },
};

// ------------------------------------------------------------------ crew
enum Role { CR_MINER, CR_HAULER, CR_OPERATOR, CR_ENGINEER, CR_BROKER, CR_FOREMAN, N_ROLE };
struct RoleDef { const char* name; double hire; double growth; double wage; int tech; const char* desc; };
static const RoleDef ROLES[N_ROLE] = {
    { "Miner",    8,   1.04, 0.04, -1,        "Digs with your standard-issue tool. Five can work each mine face." },
    { "Hauler",   6,   1.04, 0.03, -1,        "Carries spoil to the surface. Deep layers are slower to haul." },
    { "Operator", 20,  1.05, 0.08, -1,        "Runs a machine." },
    { "Engineer", 50,  1.10, 0.25, -1,        "Makes research points." },
    { "Broker",   150, 1.25, 0.5,  T_LEDGER,  "Auto-sells commodities you mark AUTO in the market." },
    { "Foreman",  800, 1.30, 1.5,  T_FOREMAN, "+8% to all digging and machines. One per 15 crew." },
};

// ------------------------------------------------------------------ sites
struct LayerDef { const char* name; double mass; float hard; Amt comp[8]; double cash; Amt mat[2]; int tech; };
struct SiteDef { const char* name; const char* desc; double price; int tech; int faces; int nl; u32 sky, grass; double rpPerTon; LayerDef L[4]; };
static const SiteDef SITES[] = {
    { "Backyard", "Your own back garden. Everyone starts somewhere.", 0, -1, 1, 3, 0x5a8cc8, 0x4c8a3a, 0, {
        { "Topsoil", 300, 1.0f, {{DIRT,78},{CLAY,12},{SAND,7},{GRAVEL,3}}, 0, {}, -1 },
        { "Subsoil", 3000, 1.4f, {{CLAY,36},{DIRT,30},{SAND,14},{GRAVEL,12},{STONE,6},{COAL,2}}, 120, {}, -1 },
        { "Bedrock", 30000, 2.5f, {{STONE,55},{COAL,22},{CU_ORE,13},{GRAVEL,6},{SN_ORE,4}}, 1500, {{BRICK,40}}, T_TIMBER } } },
    { "Creek Claim", "A gravel creek with tin in the bars and a glint of gold.", 2500, T_SIFT, 2, 3, 0x6c9ad0, 0x5a9a48, 0, {
        { "Streambed", 8000, 1.2f, {{GRAVEL,44},{SAND,38},{CLAY,8},{SN_ORE,7},{AU_ORE,2},{GEM_RAW,0.2}}, 0, {}, -1 },
        { "Clay Bank", 60000, 1.6f, {{CLAY,52},{SAND,14},{COAL,16},{SN_ORE,11},{CU_ORE,6},{AU_ORE,0.8}}, 6000, {{BRICK,80}}, T_TIMBER },
        { "Granite Shelf", 4e5, 3.0f, {{STONE,52},{SN_ORE,14},{CU_ORE,18},{COAL,9},{AG_ORE,3},{AU_ORE,1.5},{GEM_RAW,0.4}}, 5e4, {{CUT_STONE,200}}, T_BLASTING } } },
    { "Hill Quarry", "Coal measures over ironstone. Proper industry.", 4e4, T_TIMBER, 3, 4, 0x7a9ec0, 0x6a8a40, 0, {
        { "Overburden", 1e5, 1.3f, {{DIRT,45},{STONE,35},{CLAY,10},{COAL,10}}, 0, {}, -1 },
        { "Coal Measures", 6e5, 2.0f, {{COAL,50},{STONE,30},{FE_ORE,15},{CLAY,5}}, 1e5, {{CUT_STONE,300}}, T_BLASTING },
        { "Ironstone", 4e6, 3.0f, {{FE_ORE,40},{STONE,34},{COAL,13},{CU_ORE,10},{AG_ORE,2.5},{AU_ORE,0.4}}, 1e6, {{STEEL,300}}, T_HEADFRAME },
        { "Deep Granite", 2.5e7, 5.0f, {{STONE,48},{FE_ORE,20},{CU_ORE,20},{AG_ORE,7},{AU_ORE,2},{GEM_RAW,0.6},{PT_ORE,0.1}}, 1.5e7, {{STEEL,2000}}, T_DEEPSHAFT } } },
    { "Mountain Lode", "Silver veins and a gold reef under a granite peak.", 2.5e6, T_HEADFRAME, 4, 4, 0x8cb4dc, 0x7a8a6a, 0, {
        { "Talus", 2e6, 2.5f, {{STONE,68},{CU_ORE,12},{FE_ORE,10},{AG_ORE,5},{GRAVEL,5}}, 0, {}, -1 },
        { "Silver Vein", 1.5e7, 3.5f, {{STONE,44},{AG_ORE,20},{CU_ORE,25},{AU_ORE,4},{GEM_RAW,0.8},{SN_ORE,6}}, 1.2e7, {{STEEL,1000}}, T_DYNAMITE },
        { "Gold Reef", 1e8, 5.0f, {{STONE,58},{AU_ORE,10},{AG_ORE,12},{CU_ORE,16},{GEM_RAW,2},{PT_ORE,0.4}}, 2e8, {{STEEL,5000},{WIRE,2000}}, T_DEEPSHAFT },
        { "Kimberlite Pipe", 6e8, 8.0f, {{STONE,68},{GEM_RAW,12},{PT_ORE,1.5},{AU_ORE,3},{FE_ORE,12},{COAL,3.5}}, 1.2e9, {{STEEL,2e4}}, T_SUPERDEEP } } },
    { "Desert Basin", "Dunes over laterite, and something warm further down.", 3e8, T_HALL, 6, 4, 0xe0b080, 0xc8a064, 0, {
        { "Dunes", 5e7, 1.0f, {{SAND,85},{GRAVEL,12},{CLAY,3}}, 0, {}, -1 },
        { "Laterite", 4e8, 2.5f, {{BAUXITE,50},{CLAY,25},{FE_ORE,20},{SAND,5}}, 6e8, {{STEEL,1e4}}, -1 },
        { "Uranium Roll", 3e9, 4.0f, {{U_ORE,8},{STONE,55},{CU_ORE,25},{BAUXITE,8},{AU_ORE,2},{AG_ORE,2}}, 6e9, {{AL_BAR,3000}}, T_FISSION },
        { "Shield Rock", 2e10, 7.0f, {{STONE,60},{CU_ORE,15},{FE_ORE,15},{PT_ORE,3},{U_ORE,3},{GEM_RAW,4}}, 8e10, {{STEEL,5e4}}, T_SUPERDEEP } } },
    { "Continental Crust", "Every continent, all at once. Bring something that breeds.", 1e12, T_MANTLEDRILL, 12, 3, 0x3c5a8c, 0x4a6a3a, 1e-7, {
        { "Sedimentary Cover", 2e12, 3.0f, {{STONE,40},{SAND,20},{CLAY,15},{COAL,10},{FE_ORE,10},{CU_ORE,5}}, 0, {}, -1 },
        { "Upper Crust", 8e18, 6.0f, {{STONE,60},{FE_ORE,12},{CU_ORE,10},{BAUXITE,10},{AU_ORE,0.5},{AG_ORE,1},{PT_ORE,0.3},{GEM_RAW,1}}, 5e13, {{GEM_CUT,1e5}}, T_VONNEUMANN },
        { "Lower Crust", 1.8e19, 10.0f, {{STONE,55},{FE_ORE,20},{MANTLE,15},{PT_ORE,0.6},{GEM_RAW,2},{AU_ORE,0.4}}, 1e16, {{PT_PURE,1e6}}, T_SHIELD } } },
    { "Upper Mantle", "Hot plastic rock, 35 to 660 km down.", 1e17, T_SHIELD, 20, 2, 0x2a2440, 0x6a3a2a, 1e-8, {
        { "Lithosphere Root", 2e20, 12.0f, {{MANTLE,86},{FE_ORE,7},{GEM_RAW,3},{PT_ORE,1},{AU_ORE,0.3}}, 0, {}, -1 },
        { "Asthenosphere", 8e20, 15.0f, {{MANTLE,88},{FE_ORE,6},{GEM_RAW,3},{PT_ORE,1.2}}, 1e19, {{FUEL_ROD,1e6}}, -1 } } },
    { "Lower Mantle", "Crushed by the weight of everything above.", 1e20, T_SHIELD, 20, 2, 0x201830, 0x7a3020, 1e-8, {
        { "Transition Zone", 4e20, 18.0f, {{MANTLE,88},{FE_ORE,6},{GEM_RAW,4},{PT_ORE,1.5}}, 0, {}, -1 },
        { "Deep Mantle", 2.6e21, 25.0f, {{MANTLE,85},{FE_ORE,8},{GEM_RAW,4},{PT_ORE,2}}, 1e22, {{GEM_CUT,1e9}}, T_VONNEUMANN } } },
    { "Outer Core", "A sea of liquid iron the size of Mars.", 1e23, T_CORETAP, 30, 1, 0x180c10, 0xc86020, 1e-9, {
        { "Liquid Iron Sea", 1.84e21, 30.0f, {{COREMET,90},{PT_ORE,4},{AU_ORE,3},{U_ORE,1}}, 0, {}, -1 } } },
    { "Inner Core", "A solid iron ball hotter than the Sun's surface.", 1e25, T_SINGULARITY, 30, 1, 0x100808, 0xffc860, 1e-9, {
        { "Iron Heart", 9.7e19, 50.0f, {{COREMET,94},{PT_ORE,4},{AU_ORE,2}}, 0, {}, -1 } } },
};
static const int N_SITES = sizeof SITES / sizeof SITES[0];
static double earthMass() { static double m = 0; if (m == 0) for (int s = 0; s < N_SITES; s++) for (int l = 0; l < SITES[s].nl; l++) m += SITES[s].L[l].mass; return m; }
