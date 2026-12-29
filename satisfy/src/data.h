// data.h - every block, item, recipe, stratum, monster and boss in the game, as plain tables.
#pragma once
#include "base.h"

// The world is 256 x 256 and 8192 deep. y = 8192 is ground level, y = 0 is the bottom.
static const int WX = 256, SURF = 8192, LAYERS = 259, WTOP = LAYERS * 32;

enum { F_SOLID = 1, F_RAY = 2, F_CUT = 4, F_LIQ = 8, F_MODEL = 16, F_OPAQUE = 32, F_ORE = 64, F_MACH = 128, F_SOFT = 256, F_CROSS = 512 };
enum { FULL = F_SOLID | F_RAY | F_OPAQUE, PLANT = F_MODEL | F_CROSS | F_SOFT };

enum Block : u8 {
    AIR, SKYAIR, GRASS, DIRT, SAND,
    STONE, LIME, FROST, BONEBED, GEODE, BASALT, RUIN, VOIDROCK,
    GRAVEL, MYCEL, ICE, FOSSIL, CRYSTAL, MAGMA, RUINLAMP, FLESH,
    O_COAL, O_COPPER, O_IRON, O_SILVER, O_GOLD, O_COBALT, O_EMBER, O_VOID, O_HEART,
    SEAL, BOTTOM, LOG_, LEAVES, PLANK, BRICK, GLASS, WATER, LAVA, MUSHSTEM, MUSHCAP, TILLED,
    WHEAT0, WHEAT1, WHEAT2, WHEAT3, POT0, POT1, POT2, POT3, GCAP0, GCAP1, GCAP2, GCAP3,
    TALLGRASS, FLOWER, GLOWCAP, SHARD, BONEPILE, LIFE,
    TORCH, LAMP, LADDER, CHEST, BENCH, FURNACE, ANVIL, BED, ALTAR,
    BELT, DRILL1, DRILL2, DRILL3, SMELTER, GENERATOR, SOLAR, GEOTHERM, PYLON, TURRET, ASSEMBLER, FARMER, SCAFFOLD, CONDENSER, CLIMATE, CAMPFIRE, FROSTLAMP, OFFERING, SAPLING, STORECORE, TERMINAL, IMPORTER, EXPORTER,   // saves store these numbers: only ever add at the end
    // running water by depth (1 is a film, 7 is nearly full), falling water, then the same for lava. WATER and LAVA are the sources they run from.
    WF1, WF7 = WF1 + 6, WFALL, LF1, LF3 = LF1 + 2, LFALL,
    DOOR, DOOROPEN, HATCH, HATCHOPEN, FENCE, TILE, SPONGE, COLLECTOR, MBLOCK, MBLOCK_END = MBLOCK + 7, FORESTER,
    B_COUNT,
    // From 128 up: more building blocks, then a bottom and a top half slab of everything in SLABP. Items from 128 up are other things, so
    // these blocks have item numbers of their own at the end of the item list (itemOf, blockOf).
    XB = 128, BRICKS = XB, BRICKS_END = BRICKS + 6, POLISH, POLISH_END = POLISH + 7, PILLAR, PILLAR_END = PILLAR + 7, CLAYBRICK, SANDSTONE, PANEL, THATCH, GLOWBRICK, BONEBLOCK, PANES,
    SLAB, NSLAB = 31, TSLAB = SLAB + NSLAB, XB_END = TSLAB + NSLAB
};
static const u8 SLABP[NSLAB] = { PLANK, STONE, LIME, FROST, BONEBED, GEODE, BASALT, RUIN, VOIDROCK, BRICK, BRICKS, BRICKS + 1, BRICKS + 2, BRICKS + 3, BRICKS + 4, BRICKS + 5, BRICKS + 6,
    POLISH, POLISH + 1, POLISH + 2, POLISH + 3, POLISH + 4, POLISH + 5, POLISH + 6, POLISH + 7, TILE, CLAYBRICK, SANDSTONE, PANEL, THATCH, BONEBLOCK };
static inline bool isBlk(int b) { return b < B_COUNT || (b >= XB && b < XB_END); }
static inline bool isSlab(int b) { return b >= SLAB && b < TSLAB; }
static inline bool isTopSlab(int b) { return b >= TSLAB && b < XB_END; }
static inline bool isHalf(int b) { return b >= SLAB && b < XB_END; }
static inline int fullOf(int b) { return isSlab(b) ? SLABP[b - SLAB] : isTopSlab(b) ? SLABP[b - TSLAB] : b; }
// The part of its block a solid block fills, from bottom to top.
static inline float loOf(int b) { return isTopSlab(b) ? 0.5f : 0.0f; }
static inline float hiOf(int b) { return isSlab(b) ? 0.5f : 1.0f; }
static inline bool isWater(int b) { return b == WATER || (b >= WF1 && b <= WFALL); }
static inline bool isLava(int b) { return b == LAVA || (b >= LF1 && b <= LFALL); }
static inline bool isDoor(int b) { return b == DOOR || b == DOOROPEN; }
// Which liquid a block belongs to (0 for none), how strong it runs (sources and falls are strongest), and how high it stands in its block.
static inline u8 liqOf(int b) { return isWater(b) ? WATER : isLava(b) ? LAVA : AIR; }
static inline int liqLvl(int b) { return b >= WF1 && b <= WF7 ? b - WF1 + 1 : b >= LF1 && b <= LF3 ? b - LF1 + 1 : isWater(b) ? 8 : 4; }
static inline float liqH(int b) { return b >= WF1 && b <= WF7 ? (b - WF1 + 1) / 8.0f : b >= LF1 && b <= LF3 ? (b - LF1 + 1) / 4.0f : 1.0f; }

enum Item : u16 {
    I_NONE = 0, I_GEL = 128, I_COAL,
    I_ORE, I_ORE_END = I_ORE + 7, I_BAR, I_BAR_END = I_BAR + 7,
    I_WHEAT, I_SEEDS, I_POTATO, I_MUSHROOM, I_MEAT, I_STEAK, I_BREAD, I_BAKED, I_STEW, I_PIE,
    I_BONE, I_FANG, I_GEAR, I_CIRCUIT, I_CRYSTAL,
    I_PICK, I_PICK_END = I_PICK + 8, I_SWORD, I_SWORD_END = I_SWORD + 8,
    I_HELM, I_HELM_END = I_HELM + 7, I_MAIL, I_MAIL_END = I_MAIL + 7, I_LEGS, I_LEGS_END = I_LEGS + 7,
    I_HOE, I_BOW, I_CROSSBOW, I_REPEATER, I_ARROW, I_GRAPPLE, I_JETPACK, I_DYNAMITE, I_MEGABOMB,
    I_SPORESLING, I_RIMESTAFF, I_BONERANG, I_PRISM, I_CINDER, I_RIVET,
    I_ELEVATOR, I_RECALL, I_HEAL, I_DIGPOT, I_STONEPOT,
    I_RELIC, I_RELIC_END = I_RELIC + 7,
    I_FLASK, I_WATER, I_TEA, I_ICEWATER, I_APPLE, I_COAT, I_VEST,
    I_CANTEEN, I_CANTEEN_FULL = I_CANTEEN + 5, I_PACK, I_MASK, I_LUNCHBOX, I_THERMOS, I_SUIT, I_JUICE, I_BROTH, I_FROZEN, I_SALAD, I_RATION,
    I_REMOTE, I_BUCKET, I_WATERBUCKET, I_LAVABUCKET,
    I_XB, I_XB_END = I_XB + (TSLAB - XB) - 1,   // the blocks from 128 up. A top slab is the same item as the bottom one
    I_COUNT
};
static_assert(B_COUNT <= 128 && XB_END <= 255 && I_XB <= 320, "block and item pictures share one texture array (art.h)");
static inline int itemOf(int b) { return b < XB ? b : I_XB + (isTopSlab(b) ? b - NSLAB : b) - XB; }
static inline int blockOf(int id) { return id < 128 ? id : id >= I_XB && id <= I_XB_END ? XB + id - I_XB : 0; }

struct BlockDef { const char* name; float hard; u8 tier; u16 fl; u16 drop; u32 col, col2, emit; };
static BlockDef BD[256];

static const int NSTRATA = 8;
struct Strata { const char* name; int top; u8 stone, alt; u32 fog, amb; const char* boss; const char* hint; };
static const Strata ST[NSTRATA] = {
    { "The Overburden",   0,    STONE,    GRAVEL,   0x16140f, 0x2a2620, "OLD MOLE",         "It heard you digging." },
    { "The Rot Gardens",  400,  LIME,     MYCEL,    0x0d1a14, 0x1c3428, "SPOREMOTHER",      "Everything down here is breathing." },
    { "The Frostvein",    1000, FROST,    ICE,      0x101c28, 0x243a4c, "RIME WORM",        "The cold comes from below, not above." },
    { "The Bone Beds",    1800, BONEBED,  FOSSIL,   0x1e1710, 0x3a2e20, "THE FOSSIL KING",  "Something enormous died here. Twice." },
    { "The Geode",        2800, GEODE,    CRYSTAL,  0x180f26, 0x34224c, "PRISM WARDEN",     "The walls are looking back." },
    { "The Furnace",      4000, BASALT,   MAGMA,    0x260c05, 0x4a1c0c, "CINDER WYRM",      "Your boots are softening." },
    { "The Works",        5400, RUIN,     RUINLAMP, 0x10181a, 0x26383a, "THE FOREMAN",      "Someone dug this deep before. They clocked in and never left." },
    { "The Gullet",       6800, VOIDROCK, FLESH,    0x1c0510, 0x3c1024, "THE HUNGER",       "This is not a hole. It is a throat." } };
// Air temperature of each layer in Celsius. Bare skin copes with 5 to 32.
static const float AIRTEMP[NSTRATA] = { 14, 22, -14, 10, 22, 46, 34, 40 }; static const float SAFE_LO = 5, SAFE_HI = 32;
static inline int strataTop(int i) { return i >= NSTRATA ? SURF : ST[i].top; }
static inline int strataAt(int depth) { for (int i = NSTRATA - 1; i > 0; i--) if (depth >= ST[i].top) return i; return 0; }

static const char* METAL[9] = { "Wooden", "Copper", "Iron", "Silver", "Gold", "Cobalt", "Ember", "Voidsteel", "Heartstone" };
static const u32 METALC[9] = { 0x9a6b3c, 0xd9793f, 0xc9c4bd, 0xdfeaf2, 0xf4c93a, 0x3f74e8, 0xff6a24, 0x8a5cd6, 0xff3d6e };

enum Kind : u8 { K_MISC, K_BLOCK, K_PICK, K_SWORD, K_HELM, K_MAIL, K_LEGS, K_FOOD, K_HOE, K_GUN, K_ARROW, K_BOMB, K_ELEV, K_POTION, K_SEED, K_RELIC, K_TOOL, K_GEAR };
struct ItemDef { std::string name; int stack; u8 kind; int val; u32 col; std::string desc; };
static ItemDef ID[I_COUNT];

struct Stack { u16 id; u16 n; };
struct Recipe { u16 out; int n; u8 station; Stack in[4]; };
static std::vector<Recipe> RC;

// Ranged weapons: damage, cooldown, projectile kind, speed.
struct GunDef { u16 id; float dmg, cd; int proj; float speed; bool ammo; };
enum { P_ARROW, P_SPORE, P_ICE, P_BONE, P_PRISM, P_FIRE, P_RIVET, P_TURRET, P_ACID, P_ROCK, P_ORB, P_LASER, P_BOMB, P_MEGA };
static const GunDef GUNS[] = {
    { I_BOW, 11, 0.55f, P_ARROW, 34, true }, { I_CROSSBOW, 30, 0.6f, P_ARROW, 46, true }, { I_REPEATER, 34, 0.17f, P_ARROW, 54, true },
    { I_SPORESLING, 17, 0.32f, P_SPORE, 24, false }, { I_RIMESTAFF, 27, 0.4f, P_ICE, 32, false }, { I_BONERANG, 42, 0.5f, P_BONE, 26, false },
    { I_PRISM, 22, 0.12f, P_PRISM, 70, false }, { I_CINDER, 95, 0.65f, P_FIRE, 30, false }, { I_RIVET, 38, 0.09f, P_RIVET, 80, false } };

// Monsters. shape picks the body and the brain.
enum Shape { SH_SLIME, SH_WALKER, SH_BAT, SH_SPIDER, SH_WORM, SH_EYE, SH_GOLEM, SH_PIG, SH_BIRD, SH_BMOLE, SH_BSPORE, SH_BWORM, SH_BKING, SH_BPRISM, SH_BFORE, SH_BHUNGER, SH_CRAB, SH_HOUND, SH_JELLY, SH_CUBE, SH_PLANT, SH_WISP };
// Newer bodies borrow the way an older one moves and fights.
static inline int brainOf(int sh) { return sh == SH_CRAB || sh == SH_PLANT ? SH_WALKER : sh == SH_HOUND ? SH_SPIDER : sh == SH_JELLY ? SH_EYE : sh == SH_CUBE ? SH_SLIME : sh == SH_WISP ? SH_BAT : sh; }
// What makes one special: comes in threes, blows up, vanishes and reappears, has armor in front, bursts into two others (kid),
// poses as an ore block, gets up again once, repairs its friends, and bites that chill, overheat or dry you out.
enum Trait { T_PACK = 1, T_BOOM = 2, T_BLINK = 4, T_SHIELD = 8, T_SPLIT = 16, T_MIMIC = 32, T_RISE = 64, T_HEAL = 128, T_CHILL = 256, T_HEAT = 512, T_DRY = 1024 };
struct MobDef { const char* name; int shape; float hp, dmg, speed, size; u32 c1, c2; int strata; int shot; u16 drop; float dropP; int trait, kid; };
enum { M_PIG, M_BIRD, M_NSLIME, M_ZOMBIE, M_SLIME, M_BAT, M_CRAWLER, M_SPORELING, M_FUNGOID, M_PUFFER, M_FROSTWALK, M_ICEBAT, M_SKELETON, M_BONEWORM, M_FOSSILITE,
    M_SHARDLING, M_GAZER, M_CRYSGOLEM, M_MAGMASLIME, M_IMP, M_LAVAWORM, M_DRONE, M_SENTRY, M_SCRAPPER, M_LEECH, M_WATCHER, M_MAW,
    M_GLOOMHOUND, M_WILLOWISP, M_ROCKCRAB, M_MINERAT, M_OREMIMIC, M_SPITCAP, M_BLOATER, M_DEWTICK, M_FROSTHOUND, M_DRIFT, M_SLEETLING, M_RIMEJELLY, M_GRAVECRAB, M_RISER,
    M_PRISMWISP, M_GEOMIMIC, M_BLOOM, M_EMBERHOUND, M_BOMBLING, M_SLAGCRAB, M_GUARD, M_MENDER, M_GUTHOUND, M_TONGUE, M_BROODSAC,
    M_BOSS, M_COUNT = M_BOSS + 8 };
static const MobDef MD[M_COUNT] = {
    { "Hog",            SH_PIG,    18, 0,  1.6f, 0.9f,  0xd98a86, 0xa85f5c, -1, -1, I_MEAT, 1 },
    { "Cluckbird",      SH_BIRD,   8,  0,  1.8f, 0.5f,  0xe8e2d2, 0xd84a32, -1, -1, I_MEAT, 1 },
    { "Dusk Slime",     SH_SLIME,  26, 9,  3.4f, 0.9f,  0x4a62b8, 0x2c3a78, -2, -1, I_GEL, 1 },
    { "Night Walker",   SH_WALKER, 40, 12, 2.7f, 1.0f,  0x57704f, 0x3a3650, -2, -1, I_FANG, 0.4f },
    { "Loam Slime",     SH_SLIME,  22, 7,  3.0f, 0.8f,  0x8fae3f, 0x566b22, 0, -1, I_GEL, 1 },
    { "Pit Bat",        SH_BAT,    16, 7,  5.0f, 0.5f,  0x4b3a40, 0x7d5a52, 0, -1, I_FANG, 0.4f },
    { "Tunnel Spider",  SH_SPIDER, 30, 9,  3.8f, 0.9f,  0x3a3330, 0xc23b2a, 0, -1, I_FANG, 0.7f },
    { "Sporeling",      SH_SLIME,  42, 11, 3.6f, 0.9f,  0x4fc78a, 0xd46a9a, 1, -1, I_GEL, 1 },
    { "Fungoid",        SH_WALKER, 60, 14, 2.6f, 1.0f,  0xd8cfae, 0xc24a5c, 1, -1, I_MUSHROOM, 1 },
    { "Puffer",         SH_EYE,    38, 12, 2.6f, 0.9f,  0xb08ad0, 0x6affb0, 1, P_SPORE, I_GEL, 1 },
    { "Rimewalker",     SH_WALKER, 88, 18, 2.9f, 1.05f, 0xa8d8ee, 0x4f7fa6, 2, P_ICE, I_CRYSTAL, 0.5f },
    { "Icicle Bat",     SH_BAT,    52, 15, 6.0f, 0.55f, 0xcdefff, 0x6fa8d0, 2, -1, I_FANG, 0.6f },
    { "Digger's Bones", SH_WALKER, 120, 22, 3.2f, 1.0f, 0xe6dcc0, 0x5a4a38, 3, P_BONE, I_BONE, 1 },
    { "Boneworm",       SH_WORM,   150, 24, 6.0f, 0.8f, 0xd8c8a0, 0x8a3f30, 3, -1, I_BONE, 1 },
    { "Fossilite",      SH_SPIDER, 110, 24, 4.8f, 1.2f, 0xb09a74, 0x40e0c0, 3, -1, I_BONE, 1 },
    { "Shardling",      SH_SPIDER, 160, 29, 5.4f, 1.0f, 0x9a6cf0, 0xff9cf4, 4, -1, I_CRYSTAL, 1 },
    { "Gazer",          SH_EYE,    170, 28, 3.6f, 1.1f, 0xc9b2ff, 0x40c8ff, 4, P_PRISM, I_CRYSTAL, 1 },
    { "Geode Golem",    SH_GOLEM,  330, 40, 2.3f, 1.5f, 0x5a4a78, 0xd070ff, 4, -1, I_CRYSTAL, 1 },
    { "Magma Slime",    SH_SLIME,  230, 36, 4.4f, 1.1f, 0xff7a20, 0x8a2408, 5, -1, I_GEL, 1 },
    { "Cinder Imp",     SH_BAT,    190, 36, 6.4f, 0.8f, 0xd83a1c, 0xffc040, 5, P_FIRE, I_COAL, 1 },
    { "Slagworm",       SH_WORM,   380, 44, 7.0f, 1.0f, 0x3a2622, 0xff5a10, 5, -1, I_COAL, 1 },
    { "Shift Drone",    SH_EYE,    290, 44, 5.0f, 0.9f, 0x8fa4a6, 0xff4030, 6, P_LASER, I_CIRCUIT, 0.6f },
    { "Night Shift",    SH_WALKER, 420, 50, 3.6f, 1.1f, 0x6a7a7a, 0xf0b030, 6, P_RIVET, I_GEAR, 0.8f },
    { "Scrapper",       SH_GOLEM,  800, 62, 3.0f, 1.6f, 0x7a5a3c, 0x50e0ff, 6, -1, I_GEAR, 1 },
    { "Gulletworm",     SH_WORM,   760, 66, 8.0f, 1.2f, 0xc04060, 0xffe0d0, 7, -1, I_FANG, 1 },
    { "Watcher",        SH_EYE,    560, 60, 5.2f, 1.2f, 0xf0dcd0, 0xc01840, 7, P_ACID, I_GEL, 1 },
    { "Swallower",      SH_SLIME,  900, 72, 5.6f, 1.6f, 0x8a1c3c, 0xffd0a0, 7, -1, I_GEL, 1 },
    { "Gloom Hound",    SH_HOUND,  24, 8,  4.4f, 0.9f,  0x34304a, 0x9ab0ff, -2, -1, I_FANG, 0.4f, T_PACK },
    { "Will-o'-Wisp",   SH_WISP,   24, 10, 4.8f, 0.6f,  0x80ffd0, 0x40a0ff, -2, -1, I_COAL, 1, T_BLINK },
    { "Rock Crab",      SH_CRAB,   34, 9,  2.4f, 0.9f,  0x8a8680, 0xd88a50, 0, -1, STONE, 1, T_SHIELD },
    { "Mine Rat",       SH_HOUND,  10, 5,  4.4f, 0.5f,  0x6a5648, 0xe0a0a0, 0, -1, I_MEAT, 0.4f, T_PACK },
    { "Ore Mimic",      SH_CUBE,   40, 11, 3.4f, 0.95f, 0xd9793f, 0xffe0a0, 0, -1, I_ORE, 1, T_MIMIC },
    { "Spitcap",        SH_PLANT,  48, 12, 0,    1.0f,  0x5a8a4a, 0xc060d0, 1, P_SPORE, I_MUSHROOM, 1 },
    { "Bloater",        SH_JELLY,  30, 26, 3.0f, 1.0f,  0x9ac050, 0xe8ff70, 1, -1, I_GEL, 1, T_BOOM },
    { "Dew Tick",       SH_SPIDER, 40, 11, 4.4f, 0.7f,  0x3c6a60, 0x70e0ff, 1, -1, I_FANG, 0.7f, T_DRY },
    { "Frost Hound",    SH_HOUND,  48, 14, 5.2f, 1.0f,  0xb8d4e8, 0x40a0ff, 2, -1, I_FANG, 0.5f, T_PACK | T_CHILL },
    { "Drift Slime",    SH_SLIME,  86, 17, 3.6f, 1.2f,  0xe4f2fc, 0x88b8dc, 2, -1, I_GEL, 1, T_SPLIT, M_SLEETLING },
    { "Sleetling",      SH_SLIME,  32, 11, 4.4f, 0.6f,  0xa0d0f0, 0x5080b0, 2, -1, I_GEL, 0.5f, T_CHILL },
    { "Rime Jelly",     SH_JELLY,  70, 17, 2.8f, 1.1f,  0x90d8ff, 0xe0f8ff, 2, P_ICE, I_CRYSTAL, 0.5f },
    { "Grave Crab",     SH_CRAB,   150, 25, 3.0f, 1.2f, 0xd8ccaa, 0x7a4a38, 3, -1, I_BONE, 1, T_SHIELD },
    { "Restless Bones", SH_WALKER, 90, 23, 3.7f, 0.95f, 0xc8b890, 0x6a3a30, 3, -1, I_BONE, 1, T_RISE },
    { "Prism Wisp",     SH_WISP,   130, 28, 5.8f, 0.7f, 0xff90f0, 0x90d0ff, 4, -1, I_CRYSTAL, 1, T_BLINK },
    { "Geode Mimic",    SH_CUBE,   230, 34, 4.4f, 0.95f, 0x3f74e8, 0xffd0ff, 4, -1, I_ORE + 4, 1, T_MIMIC },
    { "Crystal Bloom",  SH_PLANT,  180, 27, 0,   1.2f,  0x7a50c0, 0xff9cf4, 4, P_PRISM, I_CRYSTAL, 1 },
    { "Ember Hound",    SH_HOUND,  150, 32, 6.0f, 1.1f, 0x3a2420, 0xff8020, 5, -1, I_COAL, 1, T_PACK | T_HEAT },
    { "Bombling",       SH_WALKER, 170, 70, 4.2f, 0.75f, 0x5a4a44, 0xffa030, 5, -1, I_DYNAMITE, 0.35f, T_BOOM },
    { "Slag Crab",      SH_CRAB,   320, 40, 3.5f, 1.3f, 0x4a322c, 0xff6a18, 5, -1, I_COAL, 1, T_SHIELD | T_HEAT },
    { "Safety Officer", SH_WALKER, 460, 54, 3.2f, 1.15f, 0x707c84, 0xf0c030, 6, -1, I_GEAR, 1, T_SHIELD },
    { "Mender",         SH_EYE,    230, 34, 4.6f, 0.8f, 0xb8c8c0, 0x50ff90, 6, -1, I_CIRCUIT, 1, T_HEAL },
    { "Gut Hound",      SH_HOUND,  380, 56, 6.8f, 1.2f, 0xa03048, 0xffe0a0, 7, -1, I_FANG, 1, T_PACK | T_DRY },
    { "Tongue",         SH_PLANT,  620, 60, 0,   1.5f,  0xd05068, 0xffc0a0, 7, P_ACID, I_GEL, 1 },
    { "Brood Sac",      SH_JELLY,  560, 60, 3.0f, 1.6f, 0xb04060, 0xffb060, 7, -1, I_GEL, 1, T_SPLIT, M_GUTHOUND },
    { "OLD MOLE",        SH_BMOLE,   620,   16, 7.0f, 3.0f, 0x5a4636, 0xe0a090, 0, P_ROCK, 0, 0 },
    { "SPOREMOTHER",     SH_BSPORE,  850, 20, 3.4f, 3.4f, 0xc24a7c, 0x60ffa8, 1, P_SPORE, 0, 0 },
    { "RIME WORM",       SH_BWORM,   1900,  28, 11.0f, 1.9f, 0xa8e0ff, 0x3a70b0, 2, P_ICE, 0, 0 },
    { "THE FOSSIL KING", SH_BKING,   3000,  32, 5.0f, 3.4f, 0xe8dcb8, 0x40ffd0, 3, P_BONE, 0, 0 },
    { "PRISM WARDEN",    SH_BPRISM,  4600,  42, 6.0f, 3.0f, 0xb080ff, 0xffffff, 4, P_PRISM, 0, 0 },
    { "CINDER WYRM",     SH_BWORM,   7200,  54, 14.0f, 2.3f, 0x4a2018, 0xff7010, 5, P_FIRE, 0, 0 },
    { "THE FOREMAN",     SH_BFORE,   10500, 64, 6.5f, 4.0f, 0x66787a, 0xffb020, 6, P_RIVET, 0, 0 },
    { "THE HUNGER",      SH_BHUNGER, 17000, 80, 6.0f, 6.5f, 0x9a1c40, 0xfff0d8, 7, P_ACID, 0, 0 } };

static const float SWORDDMG[9] = { 8, 12, 18, 25, 35, 48, 66, 92, 130 };
static const float PICKSPD[10] = { 0.8f, 1.7f, 2.6f, 3.6f, 4.8f, 6.4f, 8.4f, 11, 14.5f, 21 };
static const int ARMOR[3][8] = { { 4, 7, 11, 15, 20, 26, 33, 44 }, { 6, 11, 17, 23, 31, 40, 50, 66 }, { 5, 9, 13, 18, 24, 31, 39, 52 } };

static void bd(int id, const char* n, float hard, int tier, int fl, int drop, u32 c, u32 c2, u32 emit = 0) { BlockDef& b = BD[id]; b.name = n; b.hard = hard; b.tier = (u8)tier; b.fl = (u16)fl; b.drop = (u16)(drop < 0 ? id : drop); b.col = c; b.col2 = c2; b.emit = emit; }
static void it(int id, const std::string& n, int stack, int kind, int val, u32 col, const std::string& d) { ItemDef& i = ID[id]; i.name = n; i.stack = stack; i.kind = (u8)kind; i.val = val; i.col = col; i.desc = d; }
static void rc(int out, int n, int st, int a, int an, int b = 0, int bn = 0, int c = 0, int cn = 0, int d = 0, int dn = 0) {
    Recipe r = {}; r.out = (u16)out; r.n = n; r.station = (u8)st; int v[8] = { a, an, b, bn, c, cn, d, dn }; for (int i = 0; i < 4; i++) { r.in[i].id = (u16)v[i * 2]; r.in[i].n = (u16)v[i * 2 + 1]; } RC.push_back(r);
}

static void initData() {
    bd(AIR, "Air", 0, 0, 0, 0, 0, 0); bd(SKYAIR, "Air", 0, 0, 0, 0, 0, 0);
    bd(GRASS, "Grass", 0.35f, 0, FULL, DIRT, 0x6fae3c, 0x4d8a2a); bd(DIRT, "Dirt", 0.32f, 0, FULL, -1, 0x7a5537, 0x5e3f28); bd(SAND, "Sand", 0.3f, 0, FULL, -1, 0xdcc88a, 0xc4ab68);
    float h = 0.95f; const char* sn[8] = { "Stone", "Rotstone", "Froststone", "Bonebed", "Geode Rock", "Basalt", "Old Plating", "Gullet Rock" };
    u32 sc[8] = { 0x80807e, 0x8b9478, 0x86a2b8, 0xb39e7a, 0x54466e, 0x3e3836, 0x5c6b6c, 0x4c2436 }, sc2[8] = { 0x64645f, 0x6a7658, 0x688299, 0x8c7857, 0x3c3152, 0x282322, 0x434f51, 0x341626 };
    for (int i = 0; i < 8; i++) { bd(STONE + i, sn[i], h, i ? i + 1 : 1, FULL, -1, sc[i], sc2[i]); h *= 1.36f; }
    bd(GRAVEL, "Gravel", 0.5f, 0, FULL, -1, 0x8c8478, 0x665f55); bd(MYCEL, "Glowmoss", 0.9f, 2, FULL, -1, 0x3f7a58, 0x7dffb0, 0x164a30);
    bd(ICE, "Blue Ice", 1.2f, 3, FULL, -1, 0xa6dcf6, 0x7cbce4); bd(FOSSIL, "Fossil", 2.0f, 4, FULL, I_BONE, 0xe2d6b4, 0x8c7857);
    bd(CRYSTAL, "Violet Crystal", 2.6f, 5, FULL, I_CRYSTAL, 0xa56cff, 0xf0c8ff, 0x6a38c0); bd(MAGMA, "Magma Crust", 3.4f, 6, FULL, -1, 0x4a2a22, 0xff7a1c, 0xa03a08);
    bd(RUINLAMP, "Work Light", 4.0f, 7, FULL, -1, 0x5c6b6c, 0xffe6a0, 0xc09a50); bd(FLESH, "Gullet Flesh", 5.0f, 8, FULL, -1, 0x9c3450, 0x6e1f36);
    bd(O_COAL, "Coal Ore", 1.1f, 1, FULL | F_ORE, I_COAL, 0x80807e, 0x1c1c20);
    h = 1.2f; for (int i = 0; i < 8; i++) { static std::string on[8]; on[i] = std::string(METAL[i + 1]) + " Ore"; bd(O_COPPER + i, on[i].c_str(), h, i + 1, FULL | F_ORE, I_ORE + i, sc[i], METALC[i + 1], i >= 4 ? shade(METALC[i + 1], 0.35f) & 0xffffff : 0); h *= 1.36f; }
    bd(SEAL, "Seal", 3, 99, FULL, 0, 0x2a2c34, 0xd8b04a, 0x30240c); bd(BOTTOM, "The Bottom", 99, 99, FULL, 0, 0x101014, 0x24242c);
    bd(LOG_, "Log", 0.6f, 0, FULL, -1, 0x6b4a2c, 0x4e341d); bd(LEAVES, "Leaves", 0.12f, 0, F_SOLID | F_RAY | F_CUT, -1, 0x4f8f34, 0x386d24); bd(PLANK, "Planks", 0.5f, 0, FULL, -1, 0xb0824c, 0x8a6236);
    bd(BRICK, "Stone Brick", 1.3f, 1, FULL, -1, 0x8a8782, 0x55524e); bd(GLASS, "Glass", 0.2f, 0, F_SOLID | F_RAY | F_CUT, -1, 0xd8f2f6, 0xffffff); bd(WATER, "Water", 0, 99, F_LIQ | F_RAY, 0, 0x2c6cc8, 0x5a9ae8); bd(LAVA, "Lava", 0, 99, F_LIQ | F_RAY, 0, 0xff6a10, 0xffd040, 0xff7a24);
    bd(MUSHSTEM, "Giant Stem", 0.5f, 0, FULL, I_MUSHROOM, 0xe0d8c0, 0xb8ad90); bd(MUSHCAP, "Giant Cap", 0.4f, 0, FULL, I_MUSHROOM, 0xc8425a, 0xffe8d0, 0x401018); bd(TILLED, "Tilled Soil", 0.3f, 0, FULL, DIRT, 0x4e3422, 0x38241a);
    for (int i = 0; i < 4; i++) { bd(WHEAT0 + i, "Wheat", 0.05f, 0, PLANT, i == 3 ? I_WHEAT : I_SEEDS, 0xd8b848, 0x7aa83c); bd(POT0 + i, "Potato Plant", 0.05f, 0, PLANT, I_POTATO, 0x4f9a3c, 0xb48a50); bd(GCAP0 + i, "Glowcap Crop", 0.05f, 0, PLANT, I_MUSHROOM, 0x60e0b0, 0xe8e0d0, i == 3 ? 0x208060 : 0x0c3024); }
    bd(TALLGRASS, "Tall Grass", 0.04f, 0, PLANT, 0, 0x7cbc44, 0x568f2e); bd(FLOWER, "Flower", 0.04f, 0, PLANT, I_SEEDS, 0xf0d040, 0xe85a7a); bd(GLOWCAP, "Glowcap", 0.05f, 0, PLANT, I_MUSHROOM, 0x60e0b0, 0xe8e0d0, 0x2aa078);
    bd(SHARD, "Crystal Shard", 0.3f, 0, PLANT, I_CRYSTAL, 0xc090ff, 0xffffff, 0x7040c0); bd(BONEPILE, "Bone Pile", 0.2f, 0, PLANT, I_BONE, 0xe6dcc0, 0xa89878); bd(LIFE, "Life Crystal", 0.6f, 0, F_MODEL | F_CROSS | F_SOLID, 0, 0xff4a70, 0xffc0d0, 0xc02848);
    bd(TORCH, "Torch", 0.05f, 0, F_MODEL | F_SOFT, -1, 0xffb040, 0x8a6236, 0xffb060); bd(LAMP, "Lamp", 0.4f, 0, FULL, -1, 0xfff0c0, 0x5c5c60, 0xfff0d0); bd(LADDER, "Ladder", 0.15f, 0, F_MODEL | F_SOFT, -1, 0xb0824c, 0x8a6236);
    bd(CHEST, "Chest", 0.6f, 0, FULL | F_MACH, -1, 0xa06a34, 0xe0b84a); bd(BENCH, "Workbench", 0.5f, 0, FULL, -1, 0xb0824c, 0x6b4a2c); bd(FURNACE, "Furnace", 0.9f, 0, FULL, -1, 0x74726e, 0xff8a30, 0x80400c); bd(ANVIL, "Anvil", 0.9f, 0, FULL, -1, 0x4c4e56, 0x8a8e98); bd(BED, "Bed", 0.4f, 0, F_SOLID | F_MODEL, -1, 0xc23b3b, 0xf0ece0);
    bd(ALTAR, "Altar", 99, 99, FULL, 0, 0x3a3c46, 0xffcc50, 0xc08a20);
    int M = FULL | F_MACH; bd(BELT, "Conveyor", 0.2f, 0, F_MODEL | F_MACH, -1, 0x44484c, 0xe8b830);
    bd(DRILL1, "Auto-Drill Mk1", 0.6f, 0, M, -1, 0xd9793f, 0x55524e); bd(DRILL2, "Auto-Drill Mk2", 0.6f, 0, M, -1, 0xf4c93a, 0x55524e); bd(DRILL3, "Auto-Drill Mk3", 0.6f, 0, M, -1, 0x8a5cd6, 0x55524e);
    bd(SMELTER, "Auto-Smelter", 0.6f, 0, M, -1, 0x9a5a48, 0xffa040, 0x803808); bd(GENERATOR, "Coal Generator", 0.6f, 0, M, -1, 0x5a6a5a, 0xf0b030, 0x402c08); bd(SOLAR, "Solar Panel", 0.4f, 0, F_SOLID | F_MODEL | F_MACH, -1, 0x24489a, 0xa8c8f0); bd(GEOTHERM, "Geothermal Tap", 0.6f, 0, M, -1, 0x7a3a24, 0xffc040, 0x803808);
    bd(PYLON, "Power Pylon", 0.3f, 0, F_SOLID | F_MODEL | F_MACH, -1, 0x9aa0a6, 0x60d0ff, 0x103848); bd(TURRET, "Turret", 0.6f, 0, F_SOLID | F_MODEL | F_MACH, -1, 0x707880, 0xff5040); bd(ASSEMBLER, "Assembler", 0.6f, 0, M, -1, 0x4a6a9a, 0xd0e0f0); bd(FARMER, "Auto-Farmer", 0.6f, 0, M, -1, 0x5a9a4a, 0xe8d8a0); bd(SCAFFOLD, "Scaffold", 0.1f, 0, F_SOLID | F_RAY | F_CUT, -1, 0xc8a060, 0x8a6236); bd(CONDENSER, "Condenser", 0.6f, 0, M, -1, 0x4a7a8a, 0x60c8ff, 0x0c2c40); bd(CLIMATE, "Climate Unit", 0.6f, 0, M, -1, 0xb8bcc0, 0xff7040, 0x203038);
    bd(CAMPFIRE, "Campfire", 0.2f, 0, PLANT, -1, 0xff8a28, 0x6b4a2c, 0xffa050); bd(FROSTLAMP, "Frost Lantern", 0.4f, 0, FULL, -1, 0x6ab4dc, 0x2c5a84, 0x1c4460); bd(OFFERING, "Offering Bowl", 0.6f, 0, FULL, -1, 0x6c6470, 0xa82840, 0x200408); bd(SAPLING, "Sapling", 0.05f, 0, PLANT, -1, 0x5fa83c, 0x6b4a2c);
    bd(STORECORE, "Storage Core", 0.6f, 0, M, -1, 0x3a4664, 0x70e0ff, 0x1c5070); bd(TERMINAL, "Terminal", 0.6f, 0, M, -1, 0x5a6478, 0x70ffb0, 0x184830); bd(IMPORTER, "Import Port", 0.4f, 0, M, -1, 0x4c5668, 0x60a8ff); bd(EXPORTER, "Export Port", 0.4f, 0, M, -1, 0x4c5668, 0xffa848);
    for (int i = WF1; i <= LFALL; i++) { bool hot = i >= LF1; bd(i, hot ? "Running Lava" : "Running Water", 0, 99, F_LIQ | F_RAY, 0, BD[hot ? LAVA : WATER].col, BD[hot ? LAVA : WATER].col2, hot ? BD[LAVA].emit : 0); }
    bd(DOOR, "Door", 0.4f, 0, F_SOLID | F_MODEL, -1, 0xa06a34, 0x6a4420); bd(DOOROPEN, "Open Door", 0.4f, 0, F_MODEL, DOOR, 0xa06a34, 0x6a4420); bd(HATCH, "Hatch", 0.4f, 0, F_SOLID | F_MODEL, -1, 0xb0824c, 0x4c4e56); bd(HATCHOPEN, "Open Hatch", 0.4f, 0, F_MODEL, HATCH, 0xb0824c, 0x4c4e56); bd(FENCE, "Fence", 0.3f, 0, F_SOLID | F_MODEL, -1, 0xb0824c, 0x8a6236);
    bd(TILE, "Stone Tile", 1.3f, 1, FULL, -1, 0xa8a49c, 0x6e6a66); bd(SPONGE, "Sponge", 0.2f, 0, FULL, -1, 0xe8cc58, 0xa8862c); bd(COLLECTOR, "Collector", 0.6f, 0, M, -1, 0x5a6478, 0xc890ff);
    for (int i = 0; i < 8; i++) { static std::string mn[8]; mn[i] = std::string(METAL[i + 1]) + " Block"; bd(MBLOCK + i, mn[i].c_str(), 1.6f, 1, FULL, -1, METALC[i + 1], shade(METALC[i + 1], 0.6f) & 0xffffff, i == 5 || i == 7 ? shade(METALC[i + 1], 0.35f) & 0xffffff : 0); }

    bd(FORESTER, "Auto-Forester", 0.6f, 0, M, -1, 0x7a5a34, 0x8fd860);
    static std::string xn[256]; auto xb = [&](int b, const std::string& n, float hard, int tier, int fl, u32 c, u32 c2, u32 emit = 0) { xn[b] = n; bd(b, xn[b].c_str(), hard, tier, fl, itemOf(b), c, c2, emit); };
    for (int i = 0; i < 8; i++) { if (i) xb(BRICKS + i - 1, std::string(sn[i]) + " Brick", 1.4f, 1, FULL, shade(sc[i], 1.12f) & 0xffffff, shade(sc2[i], 0.85f) & 0xffffff); xb(POLISH + i, "Polished " + std::string(sn[i]), 1.3f, 1, FULL, shade(sc[i], 1.14f) & 0xffffff, sc2[i]); xb(PILLAR + i, std::string(sn[i]) + " Pillar", 1.3f, 1, FULL, shade(sc[i], 1.12f) & 0xffffff, shade(sc2[i], 0.85f) & 0xffffff); }
    xb(CLAYBRICK, "Red Brick", 1.2f, 1, FULL, 0xa8553c, 0xc8b8a0); xb(SANDSTONE, "Sandstone", 0.9f, 1, FULL, 0xdcc48a, 0xb0905a); xb(PANEL, "Wood Panel", 0.5f, 0, FULL, 0x94683a, 0x5e4022); xb(THATCH, "Thatch", 0.2f, 0, FULL, 0xd8b85c, 0x927428); xb(GLOWBRICK, "Glow Brick", 1.3f, 1, FULL, 0x4c5a58, 0x74ffc8, 0x3cb088); xb(BONEBLOCK, "Bone Block", 0.8f, 0, FULL, 0xe8dec4, 0xa89878); xb(PANES, "Window Panes", 0.25f, 0, F_SOLID | F_RAY | F_CUT, 0x8a6236, 0xd8f2f6);
    for (int i = 0; i < NSLAB; i++) { const BlockDef p = BD[SLABP[i]]; for (int b : { SLAB + i, TSLAB + i }) xb(b, std::string(SLABP[i] == PLANK ? "Plank" : SLABP[i] == BONEBLOCK ? "Bone" : p.name) + " Slab", tmin(p.hard, 1.4f), tmin((int)p.tier, 1), FULL, p.col, p.col2); }

    for (int i = 2; i < B_COUNT; i++) it(i, BD[i].name, 999, K_BLOCK, i, BD[i].col, "");
    for (int b = XB; b < TSLAB; b++) it(itemOf(b), BD[b].name, 999, K_BLOCK, b, BD[b].col, isSlab(b) ? "Half a block. Aim at the upper half of a wall or at a ceiling to hang it high. Two make a whole block again. You walk up them without jumping." : "");
    ID[FORESTER].desc = "Plants saplings and fells grown trees within 5 blocks, on dirt that touches a water source. Keeps 16 saplings and hands the rest to belts and chests. 3 power."; ID[itemOf(GLOWBRICK)].desc = "Gives off a soft green light."; ID[itemOf(PANES)].desc = "Glass in a wooden frame. Lets light through.";
    ID[TORCH].desc = "Light. Monsters won't spawn near it."; ID[LADDER].desc = "Climb with W or Space. Placing one on a ladder extends it downward."; ID[CHEST].desc = "30 slots. Belts leading away from it take items out."; ID[BENCH].desc = "Stand near it to craft tools and furniture."; ID[FURNACE].desc = "Stand near it to smelt bars and cook."; ID[ANVIL].desc = "Stand near it to work metal and build machines."; ID[BED].desc = "Use it to set your respawn point. Skips the night on the surface.";
    ID[BELT].desc = "Moves items the way you face when placing it. Look steeply up or down to place a vertical lift."; ID[DRILL1].desc = "Bores a 3x3 shaft straight down and sifts ore out of the rock. Digs down through the Bone Beds. 4 power."; ID[DRILL2].desc = "Bores a 5x5 shaft. Digs down through the Furnace. 8 power."; ID[DRILL3].desc = "Bores a 7x7 shaft through anything but a seal. 16 power.";
    ID[SMELTER].desc = "1 ore becomes 1 bar, no coal. 3 power."; ID[GENERATOR].desc = "Burns coal for 12 power. Feed it by hand or belt."; ID[SOLAR].desc = "4 power in daylight. Needs open sky."; ID[GEOTHERM].desc = "30 power, forever. Only works deeper than 4000."; ID[PYLON].desc = "Powers machines within 8 blocks. Links to pylons within 40."; ID[TURRET].desc = "Shoots monsters within 18 blocks. 2 power."; ID[ASSEMBLER].desc = "Crafts one recipe over and over from what you feed it. 3 power."; ID[FARMER].desc = "Harvests and replants crops within 4 blocks. Water under it reaches the whole field. 2 power."; ID[SCAFFOLD].desc = "Cheap, light, breaks instantly.";
    ID[STORECORE].desc = "Joins every chest on its power network into one storage. 6 power."; ID[TERMINAL].desc = "See, search, take, store and craft from the whole storage. Needs a Storage Core on the network. 1 power."; ID[IMPORTER].desc = "Belts, drills, farmers and smelters touching it feed the storage. 1 power."; ID[EXPORTER].desc = "Feeds one item you pick from storage into the belts and machines touching it. 1 power.";
    ID[DOOR].desc = "Two blocks tall. Right click opens and shuts it. Keeps monsters and water out."; ID[HATCH].desc = "A lid for your hole. Right click opens and shuts it. Water can't get through. Put it on top of a ladder and you can climb through."; ID[FENCE].desc = "Joins up with fences and walls beside it."; ID[TILE].desc = "Smooth flooring."; ID[SPONGE].desc = "Place it to soak up all the water within 6 blocks. Pick it up and use it again."; ID[COLLECTOR].desc = "Picks up everything lying within 6 blocks and hands it to belts, chests and import ports touching it. 2 power."; for (int i = 0; i < 8; i++) ID[MBLOCK + i].desc = "Nine bars in one block. Craft it back into bars anywhere.";
    ID[SAPLING].desc ="Grows into a tree at any depth. Plant it on dirt, grass or glowmoss with a water source touching that block, 5 open blocks above, and sky, a lamp or a torch for light. Falls out of leaves."; ID[OFFERING].desc ="The hole craves something new every day. Feed it here for bars, supplies and a blessing: faster digging and richer ore for 8 minutes.";
    ID[CAMPFIRE].desc ="Warms the air by 30 C within 4 blocks, and cooks food and drinks. Monsters won't spawn near it."; ID[FROSTLAMP].desc = "Cools the air by 22 C within 4 blocks. No power needed.";
    ID[CONDENSER].desc ="Fills empty flasks with water out of the air, at any depth. 3 power."; ID[CLIMATE].desc = "Keeps the air within 10 blocks at a comfortable 20 C, in ice or fire. 4 power."; ID[ICE].desc = "Melt it at a furnace for water, or drop it in a flask to keep cool."; ID[LAMP].desc = "Bright. Crops grow under it."; ID[GLASS].desc = "Lets light through.";
    it(I_GEL, "Gel", 999, K_MISC, 0, 0x8fd06a, "Sticky and flammable."); it(I_COAL, "Coal", 999, K_MISC, 0, 0x2c2c32, "Fuel for furnaces and generators.");
    for (int i = 0; i < 8; i++) { std::string m = METAL[i + 1]; u32 c = METALC[i + 1];
        it(I_ORE + i, m + " Ore", 999, K_MISC, i, c, "Smelt it into bars."); it(I_BAR + i, m + " Bar", 999, K_MISC, i, c, "");
        char b[96]; snprintf(b, sizeof b, "+%d armor", ARMOR[0][i]); it(I_HELM + i, m + " Helmet", 1, K_HELM, i, c, std::string(b) + ". Has a lamp."); snprintf(b, sizeof b, "+%d armor", ARMOR[1][i]); it(I_MAIL + i, m + " Mail", 1, K_MAIL, i, c, b); snprintf(b, sizeof b, "+%d armor", ARMOR[2][i]); it(I_LEGS + i, m + " Greaves", 1, K_LEGS, i, c, b); }
    for (int i = 0; i < 9; i++) { char b[128]; snprintf(b, sizeof b, i < 8 ? "Dig power %d. Can dig %s." : "Dig power %d. Digs anything.", i + 1, i < 8 ? ST[i].name : ""); it(I_PICK + i, std::string(METAL[i]) + " Pick", 1, K_PICK, i + 1, METALC[i], std::string(b) + (i >= 3 ? " F toggles 3x3 digging." : "")); snprintf(b, sizeof b, "%d damage", (int)SWORDDMG[i]); it(I_SWORD + i, std::string(METAL[i]) + " Sword", 1, K_SWORD, i, METALC[i], b); }
    it(I_WHEAT, "Wheat", 999, K_MISC, 0, 0xe0c050, "Bake it into bread."); it(I_SEEDS, "Wheat Seeds", 999, K_SEED, WHEAT0, 0xa8b850, "Plant on tilled soil. Needs water within 4 blocks, and sky or a lamp."); it(I_POTATO, "Potato", 999, K_SEED, POT0, 0xb48a50, "Plant it, or bake it. Needs water within 4 blocks, and sky or a lamp."); it(I_MUSHROOM, "Glowcap", 999, K_SEED, GCAP0, 0x60e0b0, "Plant on tilled soil with water within 4 blocks. Grows in the dark.");
    it(I_MEAT, "Raw Meat", 999, K_FOOD, 10, 0xd0606a, "+10 food. Cook it first."); it(I_STEAK, "Steak", 999, K_FOOD, 40, 0x8a4a2c, "+40 food"); it(I_BREAD, "Bread", 999, K_FOOD, 35, 0xc88c44, "+35 food"); it(I_BAKED, "Baked Potato", 999, K_FOOD, 28, 0xc8a058, "+28 food"); it(I_STEW, "Glowcap Stew", 999, K_FOOD, 60, 0x50b090, "+60 food, heals 40"); it(I_PIE, "Miner's Pie", 999, K_FOOD, 100, 0xd8a040, "+100 food, heals 60, dig speed for 3 min");
    it(I_BONE, "Bone", 999, K_MISC, 0, 0xe6dcc0, ""); it(I_FANG, "Fang", 999, K_MISC, 0, 0xf0ead8, ""); it(I_GEAR, "Gear", 999, K_MISC, 0, 0xb0aca4, "A machine part."); it(I_CIRCUIT, "Circuit", 999, K_MISC, 0, 0x3c9a5a, "A machine part."); it(I_CRYSTAL, "Crystal Shard", 999, K_MISC, 0, 0xc090ff, "It hums.");
    it(I_HOE, "Hoe", 1, K_HOE, 0, 0xb0824c, "Right click dirt or grass to till it."); it(I_BOW, "Bow", 1, K_GUN, 0, 0xb0824c, "11 damage. Uses arrows."); it(I_CROSSBOW, "Crossbow", 1, K_GUN, 1, 0xdfeaf2, "30 damage. Uses arrows."); it(I_REPEATER, "Repeater", 1, K_GUN, 2, 0x3f74e8, "34 damage, very fast. Uses arrows."); it(I_ARROW, "Arrow", 999, K_ARROW, 0, 0xd8d0c0, "");
    it(I_GRAPPLE, "Grapple", 1, K_TOOL, 0, 0xb0aca4, "Press Q to fire it. Works from the bag."); it(I_JETPACK, "Jetpack", 1, K_TOOL, 1, 0x8a5cd6, "Hold Space in the air. Works from the bag."); it(I_DYNAMITE, "Dynamite", 99, K_BOMB, 0, 0xd8382c, "Clears a big hole. Seals and rock too hard for your best pick survive."); it(I_MEGABOMB, "Hole Maker", 99, K_BOMB, 1, 0xff9030, "Straight down. 7 wide, 32 deep. Stand back.");
    it(I_SPORESLING, "Spore Slinger", 1, K_GUN, 3, 0x60ffa8, "17 damage. Bursts. No ammo."); it(I_RIMESTAFF, "Rime Staff", 1, K_GUN, 4, 0xa8e0ff, "27 damage. Slows. No ammo."); it(I_BONERANG, "Kingsbone", 1, K_GUN, 5, 0xe8dcb8, "42 damage. Goes through everything."); it(I_PRISM, "Prism Ray", 1, K_GUN, 6, 0xc9a2ff, "22 damage, rapid beam. No ammo."); it(I_CINDER, "Cinder Cannon", 1, K_GUN, 7, 0xff7010, "95 damage. Explodes. No ammo."); it(I_RIVET, "Rivet Gun", 1, K_GUN, 8, 0xffb020, "38 damage, absurdly fast. No ammo.");
    it(I_ELEVATOR, "Elevator", 9, K_ELEV, 0, 0xb0aca4, "Place it in a 3x3 shaft. Stand on it: R rides up, F rides down. C calls it to you."); it(I_RECALL, "Recall Flask", 99, K_POTION, 0, 0x60c0ff, "Takes you home. Use one again at home to go back down."); it(I_HEAL, "Healing Flask", 99, K_POTION, 1, 0xff4060, "Heals 80. H drinks one. You can take one every 8 seconds."); it(I_DIGPOT, "Digger's Brew", 99, K_POTION, 2, 0xe0a030, "+40% dig speed for 4 min."); it(I_STONEPOT, "Stoneskin Brew", 99, K_POTION, 3, 0xa0a0a0, "+30 armor for 4 min.");
    const char* rn[8] = { "Mole's Claw", "Spore Bladder", "Rime Heart", "Fossil Fist", "Warden's Lens", "Cinder Scale", "Foreman's Badge", "Crown of the Hole" };
    const char* rd[8] = { "Relic. Dig 25% faster.", "Relic. No fall damage. Hold Space to float.", "Relic. +40 max health and faster healing.", "Relic. +30% damage.", "Relic. Nearby ore glows through the rock.", "Relic. Lava can't hurt you.", "Relic. Machines run twice as fast.", "Relic. The hole is satisfied. Double-tap Space to fly." };
    u32 rcx[8] = { 0xe0a090, 0x60ffa8, 0xa8e0ff, 0xe8dcb8, 0xc9a2ff, 0xff7010, 0xffb020, 0xff3d6e };
    for (int i = 0; i < 8; i++) it(I_RELIC + i, rn[i], 1, K_RELIC, i, rcx[i], rd[i]);

    it(I_FLASK, "Empty Flask", 99, K_TOOL, 2, 0xb0824c, "Right click water to fill it."); it(I_WATER, "Water Flask", 99, K_POTION, 4, 0x4a9cf0, "+45 water. You keep the flask."); it(I_TEA, "Glowcap Tea", 99, K_POTION, 5, 0xe09040, "+55 water and some greens. Keeps the cold off for 4 min."); it(I_ICEWATER, "Ice Water", 99, K_POTION, 6, 0xb8f0ff, "+55 water. Keeps the heat off for 4 min.");
    it(I_APPLE, "Apple", 999, K_FOOD, 12, 0xe04838, "+12 food, +8 water. Falls out of leaves."); it(I_COAT, "Padded Coat", 1, K_GEAR, 0, 0x9a7048, "Gear. Keeps you warm down to -20 C."); it(I_VEST, "Cooling Vest", 1, K_GEAR, 1, 0x70c8f0, "Gear. Keeps you cool up to 50 C.");
    for (int i = 0; i < 6; i++) it(I_CANTEEN + i, i ? "Canteen (" + std::to_string(i) + " of 5)" : std::string("Canteen (empty)"), 1, i ? K_POTION : K_TOOL, i ? 7 : 5, 0x7a9a6a, "Five drinks, +40 water each. Right click water to fill it to the top.");
    it(I_PACK, "Hydration Pack", 1, K_GEAR, 2, 0x4a8ad0, "Gear. Drinks from your canteen or water flasks by itself when you're under 40."); it(I_MASK, "Still Mask", 1, K_GEAR, 3, 0xe0b848, "Gear. Catches your breath, so thirst builds half as fast."); it(I_LUNCHBOX, "Lunchbox", 1, K_GEAR, 4, 0xd05840, "Gear. Eats cooked food from your bag by itself, picking what your diet is short of.");
    it(I_THERMOS, "Thermos", 1, K_GEAR, 5, 0xb8c4cc, "Gear. Warming and cooling drinks last twice as long."); it(I_SUIT, "Climate Suit", 1, K_GEAR, 6, 0xf08030, "Gear. Coat and vest in one: good from -20 C to 57 C.");
    it(I_JUICE, "Apple Juice", 99, K_POTION, 8, 0xe8a030, "+50 water and plenty of greens."); it(I_BROTH, "Hot Broth", 99, K_POTION, 9, 0xb05a28, "+45 water, +25 food and protein. Keeps the cold off for 4 min.");
    it(I_FROZEN, "Frozen Apple", 999, K_FOOD, 12, 0x90c8f0, "+12 food, +20 water. Keeps the heat off for 2 min."); it(I_SALAD, "Glowcap Salad", 999, K_FOOD, 25, 0x58c878, "+25 food, mostly greens. No fire needed."); it(I_RATION, "Ration Bar", 999, K_FOOD, 50, 0xb88848, "+50 food and a bit of everything. Made for long digs.");
    it(I_REMOTE, "Remote Terminal", 1, K_TOOL, 6, 0x70ffb0, "Press T to open your storage from any depth. Works from the bag. A full charge lasts 100 seconds. Refills near a powered terminal."); it(I_BUCKET, "Bucket", 16, K_TOOL, 7, 0xb0aca4, "Right click still water or lava to scoop it up. Running water has to be scooped where it starts."); it(I_WATERBUCKET, "Water Bucket", 16, K_TOOL, 8, 0x4a9cf0, "Right click to pour. It runs 7 blocks and down any drop. Turns lava to basalt."); it(I_LAVABUCKET, "Lava Bucket", 16, K_TOOL, 9, 0xff7a20, "Right click to pour. Mind your feet.");
    // stations: 0 by hand, then the block id of the bench you must stand near
    rc(PLANK, 4, 0, LOG_, 1); rc(BENCH, 1, 0, PLANK, 8); rc(TORCH, 4, 0, PLANK, 1, I_COAL, 1); rc(TORCH, 3, 0, PLANK, 1, I_GEL, 1); rc(LADDER, 6, 0, PLANK, 2); rc(SCAFFOLD, 8, 0, PLANK, 2);
    rc(I_PICK, 1, BENCH, PLANK, 6); rc(I_SWORD, 1, BENCH, PLANK, 5); rc(FURNACE, 1, BENCH, STONE, 20, PLANK, 4); rc(CHEST, 1, BENCH, PLANK, 10); rc(I_HOE, 1, BENCH, PLANK, 5, STONE, 2); rc(I_BOW, 1, BENCH, PLANK, 8, I_FANG, 2); rc(I_ARROW, 20, BENCH, PLANK, 2, STONE, 2); rc(BED, 1, BENCH, PLANK, 12, LEAVES, 12); rc(BRICK, 8, BENCH, STONE, 8);
    for (int i = 0; i < 8; i++) { if (i < 2) rc(I_BAR + i, 1, FURNACE, I_ORE + i, 2, I_COAL, 1); else rc(I_BAR + i, 1, FURNACE, I_ORE + i, 3, I_COAL, 1); }
    rc(I_STEAK, 1, FURNACE, I_MEAT, 1); rc(I_BREAD, 1, FURNACE, I_WHEAT, 3); rc(I_BAKED, 1, FURNACE, I_POTATO, 1); rc(I_STEW, 1, FURNACE, I_MUSHROOM, 3, I_POTATO, 1); rc(I_PIE, 1, FURNACE, I_STEAK, 1, I_BAKED, 1, I_WHEAT, 2); rc(GLASS, 4, FURNACE, SAND, 4);
    rc(ANVIL, 1, BENCH, I_BAR, 5, STONE, 10);
    for (int i = 0; i < 8; i++) { int extra = i == 4 ? I_CRYSTAL : i == 3 ? I_BONE : i == 6 ? I_GEAR : 0; int en = extra ? 4 : 0;
        rc(I_PICK + i + 1, 1, ANVIL, I_BAR + i, 8, PLANK, 3, extra, en); rc(I_SWORD + i + 1, 1, ANVIL, I_BAR + i, 7, PLANK, 2, extra, en); rc(I_HELM + i, 1, ANVIL, I_BAR + i, 8, i < 2 ? TORCH : (int)LAMP, 1); rc(I_MAIL + i, 1, ANVIL, I_BAR + i, 14); rc(I_LEGS + i, 1, ANVIL, I_BAR + i, 11); }
    rc(I_GEAR, 2, ANVIL, I_BAR + 1, 1); rc(I_CIRCUIT, 1, ANVIL, I_BAR, 2, I_GEL, 1); rc(LAMP, 4, ANVIL, GLASS, 2, I_BAR, 1, I_COAL, 2);
    rc(I_GRAPPLE, 1, ANVIL, I_BAR + 1, 6, I_FANG, 4, I_GEAR, 1); rc(I_CROSSBOW, 1, ANVIL, I_BAR + 2, 8, PLANK, 8, I_GEAR, 2); rc(I_REPEATER, 1, ANVIL, I_BAR + 4, 12, I_GEAR, 6, I_CRYSTAL, 6); rc(I_JETPACK, 1, ANVIL, I_BAR + 6, 14, I_BAR + 5, 10, I_CIRCUIT, 10);
    rc(I_DYNAMITE, 3, BENCH, I_COAL, 4, I_GEL, 3, SAND, 2); rc(I_DYNAMITE, 2, BENCH, I_COAL, 5, I_GEL, 3); rc(I_MEGABOMB, 1, ANVIL, I_DYNAMITE, 8, I_GEAR, 1, I_CIRCUIT, 1);
    rc(I_ELEVATOR, 1, ANVIL, I_BAR + 1, 8, PLANK, 10, I_GEAR, 4); rc(BELT, 8, ANVIL, I_BAR, 1, I_GEAR, 1); rc(DRILL1, 1, ANVIL, I_BAR + 1, 8, I_GEAR, 6, I_CIRCUIT, 2); rc(DRILL2, 1, ANVIL, DRILL1, 1, I_BAR + 3, 10, I_CRYSTAL, 4, I_CIRCUIT, 4); rc(DRILL3, 1, ANVIL, DRILL2, 1, I_BAR + 6, 10, I_BAR + 5, 6, I_CIRCUIT, 8);
    rc(GENERATOR, 1, ANVIL, I_BAR + 1, 6, I_GEAR, 4, FURNACE, 1); rc(PYLON, 2, ANVIL, I_BAR, 2, I_BAR + 1, 1); rc(SMELTER, 1, ANVIL, FURNACE, 1, I_BAR + 1, 5, I_CIRCUIT, 2); rc(ASSEMBLER, 1, ANVIL, I_BAR + 2, 6, I_GEAR, 6, I_CIRCUIT, 4); rc(FARMER, 1, ANVIL, I_BAR + 1, 5, I_HOE, 1, I_CIRCUIT, 2); rc(TURRET, 1, ANVIL, I_BAR + 2, 6, I_GEAR, 3, I_CIRCUIT, 2); rc(SOLAR, 1, ANVIL, GLASS, 6, I_BAR + 2, 3, I_CIRCUIT, 2); rc(GEOTHERM, 1, ANVIL, I_BAR + 5, 8, I_BAR + 1, 10, I_CIRCUIT, 5);
    rc(I_HEAL, 1, BENCH, I_MUSHROOM, 2, I_GEL, 2); rc(I_RECALL, 2, BENCH, I_MUSHROOM, 2, I_COAL, 2, I_FANG, 1); rc(I_DIGPOT, 1, BENCH, I_MUSHROOM, 2, I_ORE, 2, I_POTATO, 1); rc(I_STONEPOT, 1, BENCH, I_MUSHROOM, 2, I_ORE + 1, 2, I_BONE, 1);
    // assemblers remember recipes by number: only ever add at the end
    rc(I_FLASK, 2, 0, PLANK, 3); rc(I_WATER, 1, FURNACE, I_FLASK, 1, ICE, 1); rc(I_TEA, 1, FURNACE, I_WATER, 1, I_MUSHROOM, 2); rc(I_ICEWATER, 1, 0, I_WATER, 1, ICE, 1); rc(I_COAT, 1, BENCH, I_FANG, 6, LEAVES, 20, I_GEL, 4); rc(I_VEST, 1, ANVIL, I_BAR + 2, 8, ICE, 10, I_CIRCUIT, 2);
    rc(CONDENSER, 1, ANVIL, I_BAR + 1, 5, GLASS, 4, I_GEAR, 2, I_CIRCUIT, 2); rc(CLIMATE, 1, ANVIL, I_BAR + 2, 8, ICE, 8, I_GEAR, 4, I_CIRCUIT, 3);
    rc(CAMPFIRE, 1, 0, LOG_, 3, STONE, 4); rc(FROSTLAMP, 1, BENCH, ICE, 6, GLASS, 2, I_CRYSTAL, 2); rc(I_CANTEEN, 1, ANVIL, I_BAR + 1, 4, I_GEL, 2); rc(I_PACK, 1, ANVIL, I_FLASK, 2, I_BAR + 1, 6, I_GEAR, 2, I_GEL, 4); rc(I_MASK, 1, ANVIL, I_BAR + 3, 6, GLASS, 2, I_CIRCUIT, 2); rc(I_LUNCHBOX, 1, ANVIL, I_BAR, 8, I_GEAR, 2, PLANK, 4);
    rc(I_THERMOS, 1, ANVIL, I_BAR + 2, 5, GLASS, 2, I_FLASK, 1); rc(I_SUIT, 1, ANVIL, I_COAT, 1, I_VEST, 1, I_BAR + 5, 10, I_CIRCUIT, 6); rc(I_JUICE, 1, 0, I_WATER, 1, I_APPLE, 3); rc(I_BROTH, 1, FURNACE, I_WATER, 1, I_MEAT, 2, I_POTATO, 1); rc(I_FROZEN, 2, 0, I_APPLE, 2, ICE, 1); rc(I_SALAD, 1, 0, I_MUSHROOM, 2, I_APPLE, 1); rc(I_RATION, 3, BENCH, I_STEAK, 2, I_WHEAT, 4, I_APPLE, 3); rc(OFFERING, 1, BENCH, STONE, 12, I_GEL, 3);
    rc(STORECORE, 1, ANVIL, I_BAR + 2, 10, I_CIRCUIT, 8, I_GEAR, 4, I_CRYSTAL, 4); rc(TERMINAL, 1, ANVIL, I_BAR + 2, 4, I_CIRCUIT, 4, GLASS, 2); rc(IMPORTER, 2, ANVIL, I_BAR + 1, 4, I_GEAR, 2, I_CIRCUIT, 1); rc(EXPORTER, 2, ANVIL, I_BAR + 1, 4, I_GEAR, 2, I_CIRCUIT, 2); rc(I_REMOTE, 1, ANVIL, TERMINAL, 1, I_BAR + 4, 6, I_CIRCUIT, 10, I_CRYSTAL, 8); rc(I_BUCKET, 1, ANVIL, I_BAR + 1, 3);
    rc(DOOR, 1, BENCH, PLANK, 6); rc(HATCH, 1, BENCH, PLANK, 4); rc(FENCE, 4, BENCH, PLANK, 3); rc(TILE, 4, BENCH, BRICK, 4); rc(SPONGE, 1, BENCH, I_GEL, 6, LEAVES, 6); rc(COLLECTOR, 1, ANVIL, CHEST, 1, I_BAR + 1, 5, I_GEAR, 2, I_CIRCUIT, 2);
    for (int i = 0; i < 8; i++) { rc(MBLOCK + i, 1, 0, I_BAR + i, 9); rc(I_BAR + i, 9, 0, MBLOCK + i, 1); }
    rc(FORESTER, 1, ANVIL, I_BAR + 1, 6, I_GEAR, 3, I_CIRCUIT, 2, PLANK, 8);
    for (int i = 0; i < 8; i++) { if (i) rc(itemOf(BRICKS + i - 1), 8, BENCH, STONE + i, 8); rc(itemOf(POLISH + i), 4, BENCH, STONE + i, 4); rc(itemOf(PILLAR + i), 2, BENCH, itemOf(POLISH + i), 2); }
    rc(itemOf(CLAYBRICK), 4, FURNACE, DIRT, 4); rc(itemOf(SANDSTONE), 4, BENCH, SAND, 4); rc(itemOf(PANEL), 4, BENCH, PLANK, 4); rc(itemOf(THATCH), 4, BENCH, I_WHEAT, 2, LEAVES, 2); rc(itemOf(GLOWBRICK), 4, BENCH, BRICK, 4, I_MUSHROOM, 1); rc(itemOf(BONEBLOCK), 2, BENCH, I_BONE, 4); rc(itemOf(PANES), 4, BENCH, GLASS, 4, PLANK, 1);
    for (int i = 0; i < NSLAB; i++) rc(itemOf(SLAB + i), 2, BENCH, itemOf(SLABP[i]), 1);
}
// What a food does for you: protein, grain, greens, and water.
struct Meal { float n[3], water; };
static Meal mealOf(int id) { switch (id) { case I_MEAT: return { { 8, 0, 0 }, 0 }; case I_STEAK: return { { 35, 0, 0 }, 0 }; case I_BREAD: return { { 0, 35, 0 }, 0 }; case I_BAKED: return { { 0, 25, 10 }, 0 }; case I_STEW: return { { 8, 10, 35 }, 15 }; case I_PIE: return { { 35, 35, 20 }, 0 }; case I_APPLE: return { { 0, 0, 18 }, 8 }; case I_TEA: return { { 0, 0, 12 }, 0 }; case I_JUICE: return { { 0, 0, 40 }, 0 }; case I_BROTH: return { { 25, 8, 0 }, 0 }; case I_FROZEN: return { { 0, 0, 18 }, 20 }; case I_SALAD: return { { 0, 0, 45 }, 5 }; case I_RATION: return { { 22, 22, 22 }, 0 }; } return { { 0, 0, 0 }, 0 }; }
static const char* NUTN[3] = { "Protein", "Grain", "Greens" };
static const GunDef* gunOf(int id) { for (auto& g : GUNS) if (g.id == id) return &g; return 0; }
