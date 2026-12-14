// Game data: stats, classes, items (tiers, rarities, affixes, uniques), pets and every enemy with its bullet patterns.
#pragma once
#include "draw.h"

enum { S_HP, S_MP, S_ATT, S_DEF, S_SPD, S_DEX, S_VIT, S_WIS, NSTAT };
static const char* STATN[NSTAT] = {"HP", "MP", "ATT", "DEF", "SPD", "DEX", "VIT", "WIS"};
static const char* STATLONG[NSTAT] = {"Life", "Mana", "Attack", "Defense", "Speed", "Dexterity", "Vitality", "Wisdom"};
static const Col STATCOL[NSTAT] = {rgba(.95f, .3f, .3f), rgba(.3f, .55f, 1), rgba(.75f, .35f, .95f), rgba(.15f, .15f, .2f),
                                   rgba(.3f, .85f, .4f), rgba(1, .6f, .15f), rgba(.95f, .15f, .2f), rgba(.35f, .85f, .95f)};

// ---------------- classes ----------------
enum { WT_SWORD, WT_BOW, WT_STAFF, WT_DAGGER, WT_WAND, WT_AXE, NWT };
enum { AR_HEAVY, AR_LEATHER, AR_ROBE };
static const int NCLASS = 6;
struct ClassDef {
  const char* name; const char* blurb; Col body, trim; int ar;
  short base[NSTAT], cap[NSTAT], gain[NSTAT]; int fame;
};
// weapon type == ability type == class index
static const ClassDef CLASSES[NCLASS] = {
  {"Knight", "Sword and plate. Shield Bash stuns everything in front of you.", rgba(.78f, .8f, .86f), rgba(.25f, .42f, .85f), AR_HEAVY,
   {200, 100, 15, 0, 7, 10, 10, 10}, {770, 252, 50, 40, 50, 50, 75, 50}, {28, 5, 1, 1, 1, 1, 1, 1}, 0},
  {"Ranger", "Piercing triple arrows from far away. Quiver fires a heavy bolt.", rgba(.3f, .55f, .3f), rgba(.65f, .45f, .25f), AR_LEATHER,
   {100, 100, 12, 0, 12, 12, 12, 10}, {700, 252, 75, 25, 50, 50, 40, 50}, {25, 8, 1, 0, 1, 1, 1, 1}, 0},
  {"Mage", "Twin waving bolts. Spellbook bursts a ring of magic where you aim.", rgba(.45f, .3f, .75f), rgba(.95f, .8f, .3f), AR_ROBE,
   {100, 100, 12, 0, 10, 15, 12, 12}, {670, 385, 75, 25, 50, 75, 40, 60}, {22, 12, 1, 0, 1, 1, 1, 1}, 0},
  {"Rogue", "Fast daggers. Cloak makes you invisible to monsters.", rgba(.28f, .28f, .32f), rgba(.75f, .2f, .25f), AR_LEATHER,
   {150, 100, 10, 0, 15, 15, 10, 10}, {720, 252, 50, 25, 75, 75, 40, 50}, {25, 8, 1, 0, 1, 1, 1, 1}, 40},
  {"Priest", "Long wand bolts. Tome heals you and everyone near you.", rgba(.92f, .9f, .82f), rgba(.95f, .75f, .25f), AR_ROBE,
   {100, 100, 12, 0, 12, 12, 10, 15}, {670, 385, 50, 25, 55, 55, 40, 75}, {22, 12, 1, 0, 1, 1, 1, 1}, 120},
  {"Berserker", "Cleaving axe swings. War Helm sends you and allies into a frenzy.", rgba(.7f, .25f, .2f), rgba(.55f, .5f, .45f), AR_HEAVY,
   {200, 100, 15, 0, 7, 10, 10, 10}, {770, 252, 75, 25, 50, 50, 75, 50}, {28, 5, 1, 0, 1, 1, 1, 1}, 250},
};
static const char* WEAPON_N[NWT] = {"Sword", "Bow", "Staff", "Dagger", "Wand", "Axe"};
static const char* ABIL_N[NWT] = {"Shield", "Quiver", "Spellbook", "Cloak", "Tome", "War Helm"};
static const char* ARMOR_N[3] = {"Plate", "Leathers", "Robe"};
static const char* TIER_METAL[12] = {"Rusty", "Iron", "Steel", "Tempered", "Runed", "Gilded", "Starforged", "Voidsteel", "Sunfire", "Eclipse", "Primal", "Mythic"};
static const char* TIER_SOFT[12] = {"Tattered", "Woven", "Fine", "Hunter's", "Runed", "Gilded", "Starwoven", "Voidtouched", "Sunfire", "Eclipse", "Primal", "Mythic"};
static const char* RING_GEM[6] = {"Copper", "Silver", "Jade", "Sapphire", "Ruby", "Diamond"};

// ---------------- items ----------------
enum { K_NONE, K_WEAPON, K_ABILITY, K_ARMOR, K_RING, K_STATPOT, K_EGG, K_HPPOT, K_MPPOT };
enum { R_COMMON, R_UNCOMMON, R_RARE, R_EPIC, R_LEGEND, NRAR };
static const char* RAR_N[NRAR] = {"Common", "Uncommon", "Rare", "Epic", "Legendary"};
static const Col RCOL[NRAR] = {rgba(.82f, .82f, .82f), rgba(.35f, .9f, .4f), rgba(.35f, .62f, 1), rgba(.78f, .42f, 1), rgba(1, .62f, .15f)};
static const int TIERCAP[9] = {0, 11, 6, 11, 5, 0, 0, 0, 0};

struct Item {
  uint8_t kind, sub, tier, rar;
  uint8_t aff[3]; int8_t val[3];
  uint8_t uniq, pad;  // uniq: 0 none, else 1 + index into UNIQ
};
static inline bool itemEmpty(const Item& it) { return it.kind == K_NONE; }

enum { FX_PIERCE = 1, FX_WAVE = 2, FX_HOMING = 4, FX_BOOMER = 8, FX_LIFESTEAL = 16, FX_BIG = 32, FX_EXPLODE = 64, FX_CRIT = 128, FX_CHAIN = 256 };
struct UniqueDef { const char* name; uint8_t kind, sub; uint32_t fx; short stat[NSTAT]; const char* desc; const char* lore; };
static const UniqueDef UNIQ[] = {
  {"Tidebreaker", K_WEAPON, WT_SWORD, FX_WAVE | FX_PIERCE | FX_BIG, {0, 0, 4, 0, 0, 0, 0, 0}, "Three huge piercing tidal crescents", "The sea remembers every shore it took."},
  {"Hailstorm", K_WEAPON, WT_BOW, FX_PIERCE, {0, 0, 0, 0, 0, 4, 0, 0}, "Five arrows; every 3rd volley calls hail at the cursor", "Its string is a frozen cloud."},
  {"Orrery Staff", K_WEAPON, WT_STAFF, FX_HOMING, {0, 20, 0, 0, 0, 0, 0, 3}, "Star-bolts that curve toward enemies in sight", "Seven worlds turn at its crown."},
  {"Twin Fangs", K_WEAPON, WT_DAGGER, FX_LIFESTEAL | FX_CRIT, {0, 0, 0, 0, 4, 0, 0, 0}, "Two blades; hits heal you; 25% critical hits", "One bites. The other drinks."},
  {"Lantern of Ending", K_WEAPON, WT_WAND, FX_BIG | FX_PIERCE | FX_EXPLODE, {0, 0, 5, 0, 0, 0, 0, 0}, "Huge skulls that explode on impact", "It lights the way out of the world."},
  {"Gravecleaver", K_WEAPON, WT_AXE, FX_BOOMER | FX_PIERCE, {40, 0, 0, 0, 0, 0, 0, 0}, "Spinning axes fly out and return", "Forged to dig graves, not fill them."},
  {"Aegis of Dawn", K_ABILITY, 0, 0, {60, 0, 0, 5, 0, 0, 0, 0}, "Bash heals you and erupts in holy light", "Sunrise, held in one hand."},
  {"Stormquiver", K_ABILITY, 1, 0, {0, 0, 4, 0, 0, 4, 0, 0}, "Three bolts that arc lightning between foes", "Thunder waits inside, impatient."},
  {"Comet Codex", K_ABILITY, 2, 0, {0, 40, 0, 0, 0, 0, 0, 4}, "Thirty-two bolt burst and a rain of comets", "The last page is a night sky."},
  {"Veil of Nothing", K_ABILITY, 3, 0, {0, 0, 0, 0, 6, 4, 0, 0}, "Longer cloak, faster while hidden", "Wear it and the world forgets you."},
  {"Tome of Rebirth", K_ABILITY, 4, 0, {40, 0, 0, 0, 0, 0, 4, 4}, "Huge heal, wide reach, brief invulnerability", "Every page is a second chance."},
  {"Warhorn Helm", K_ABILITY, 5, 0, {40, 0, 5, 0, 0, 0, 0, 0}, "Frenzy also boosts damage", "The horn was blown once. The war ended."},
  {"Phoenix Mantle", K_ARMOR, AR_HEAVY, 0, {80, 0, 0, 4, 0, 0, 12, 0}, "Burning aura; once every 2 min you rise from death", "Ash is only a beginning."},
  {"Shadowweave", K_ARMOR, AR_LEATHER, 0, {0, 0, 0, 0, 8, 8, 0, 0}, "20% chance to evade any hit", "Stitched from the gaps between moments."},
  {"Starwoven Robe", K_ARMOR, AR_ROBE, 0, {0, 60, 4, 0, 0, 0, 0, 10}, "Three stars orbit you and burn what they touch", "Woven from falling stars."},
  {"Band of the Hoard", K_RING, 255, 0, {30, 30, 4, 4, 4, 4, 4, 4}, "A little of everything, and better loot", "It wants more. So do you."},
  {"Bloodstone Ring", K_RING, 255, FX_LIFESTEAL, {120, 0, 3, 0, 0, 0, 3, 0}, "Hits heal you", "Warm to the touch. Always."},
};
static const int NUNIQ = sizeof(UNIQ) / sizeof(UNIQ[0]);

// ---------------- pets ----------------
static const int NPET = 4;
static const char* PET_N[NPET] = {"Sprite", "Wisp", "Fang", "Ember"};
static const char* PET_D[NPET] = {"Heals your HP", "Restores your MP", "Bites nearby enemies", "Spits fire, heals a little"};
static const Col PET_COL[NPET] = {rgba(.5f, 1, .6f), rgba(.45f, .7f, 1), rgba(.85f, .8f, .7f), rgba(1, .5f, .2f)};
static const int PET_MAXLV[NRAR] = {20, 40, 60, 80, 100};
struct Pet { uint8_t has, species, rar, level; float xp; };
static inline float petXpNeed(int lv) { return 20.0f + lv * 8.0f; }

// ---------------- enemies ----------------
enum { AI_WANDER, AI_CHASE, AI_ORBIT, AI_STILL, AI_CHARGE, AI_FLEE };
// Attack patterns. Bullets: AIM (fan at you), RING, SPIRAL, RAND. Area attacks:
//  LOB   a bomb arcs to where you stand and blasts (rad); n > 0 also bursts n bullets when it lands
//  ZONE  n warning circles appear on and around you, then erupt
//  NOVA  a shockwave ring expands to `range` at `spd`; n gaps let you slip through
//  BEAM  n warning lines (fanned by spread) become lasers of half-width rad
//  POOL  a lobbed glob leaves a lingering puddle that hurts (and maybe slows) while you stand in it
//  SUMMON calls n minions (host only)
enum { P_AIM, P_RING, P_SPIRAL, P_RAND, P_LOB, P_ZONE, P_NOVA, P_BEAM, P_POOL, P_SUMMON };
enum { BF_WAVE = 1, BF_ACCEL = 2, BF_CURVE = 4, BF_SLOW = 8, BF_BIG = 16, BF_SPLIT = 32, BF_RETURN = 64, BF_HOME = 128 };
// projectile looks (8x8 sprites)
enum { PJ_ORB, PJ_SHARD, PJ_STAR, PJ_FIRE, PJ_BUBBLE, PJ_BONE, PJ_LEAF, PJ_ROCK, PJ_ICE, PJ_SPORE, PJ_SKULL, PJ_BLADE, PJ_NEEDLE, PJ_VENOM,
       PJ_ARROW, PJ_DAGGER, PJ_AXE, PJ_BOLT, NPJ };
enum { SH_BLOB, SH_CRAB, SH_BIRD, SH_BEAST, SH_HUMAN, SH_GOLEM, SH_WISP, SH_EYE, SH_SPIKE, SH_SERPENT, SH_TREE };
struct Atk { uint8_t pat, n; float spread, spd, dmg, range, cd; uint8_t fx, phase, proj; float rad; };
static const int NATK = 4;
struct EnemyDef {
  const char* name; uint8_t level, shape; Col col; float size, hpMul, def, spd; uint8_t ai; float aggro;
  Atk a[NATK]; uint8_t boss;  // boss: 0 no, 1 biome boss, 2 dungeon boss, 3 world event
  int8_t group;               // realm biome or 10+dungeon type
};
static const float HP_T[9] = {70, 170, 330, 600, 1000, 1600, 2500, 3800, 5500};
static const float DMG_T[9] = {10, 16, 24, 34, 46, 60, 76, 94, 115};
static const float XP_T[9] = {10, 20, 34, 55, 85, 125, 175, 235, 310};
// (the attacks written inline below are placeholders; initEnemyAttacks() installs the real ones from EATK)
#define A(p, n, sp, spd, dm, rg, cd, fx, ph) {p, n, sp, spd, dm, rg, cd, fx, ph, PJ_ORB, 0}
#define NOA {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
static EnemyDef ED[] = {
  // 0 shoreline
  {"Sand Crab", 0, SH_CRAB, rgba(.92f, .5f, .32f), .4f, 1, 0, 1.5f, AI_WANDER, 7, {A(P_AIM, 1, 0, 6, 1, 5, 1.2f, 0, 0), NOA, NOA}, 0, 0},
  {"Gull", 0, SH_BIRD, rgba(.93f, .93f, .96f), .35f, .7f, 0, 3.5f, AI_ORBIT, 7, {A(P_AIM, 1, 0, 8, .8f, 5, .9f, 0, 0), NOA, NOA}, 0, 0},
  {"Shore Slime", 0, SH_BLOB, rgba(.4f, .82f, .86f), .45f, 1.2f, 0, 1.2f, AI_CHASE, 7, {A(P_RING, 6, 0, 5, 1, 4, 1.6f, 0, 0), NOA, NOA}, 0, 0},
  {"Driftwood Golem", 0, SH_GOLEM, rgba(.62f, .47f, .32f), 1.0f, 14, 2, 1.0f, AI_CHASE, 10,
   {A(P_AIM, 3, 15, 7, 1.4f, 7, 1.0f, 0, 0), A(P_RING, 12, 0, 5, 1.2f, 6, 2.5f, 0, 0), A(P_SPIRAL, 4, 0, 6, 1, 6, .25f, 0, 1)}, 1, 0},
  // 4 meadows
  {"Goblin Scout", 1, SH_HUMAN, rgba(.45f, .72f, .3f), .42f, 1, 0, 2.5f, AI_CHASE, 8, {A(P_AIM, 1, 0, 9, 1, 6, .9f, 0, 0), NOA, NOA}, 0, 1},
  {"Bumble Swarm", 1, SH_WISP, rgba(1, .85f, .2f), .3f, .6f, 0, 3.6f, AI_ORBIT, 8, {A(P_RAND, 2, 0, 6, .7f, 4, .6f, 0, 0), NOA, NOA}, 0, 1},
  {"Mossling", 1, SH_BLOB, rgba(.32f, .62f, .26f), .5f, 1.4f, 0, 1, AI_WANDER, 8, {A(P_RING, 8, 0, 5, 1, 4.5f, 1.8f, 0, 0), NOA, NOA}, 0, 1},
  {"Tusked Boar", 1, SH_BEAST, rgba(.58f, .42f, .3f), .5f, 1.6f, 0, 2, AI_CHARGE, 8, {A(P_AIM, 3, 20, 8, 1.1f, 4, 1.4f, 0, 0), NOA, NOA}, 0, 1},
  {"Hedge Knight", 1, SH_HUMAN, rgba(.25f, .55f, .22f), .9f, 15, 4, 1.6f, AI_ORBIT, 11,
   {A(P_AIM, 3, 12, 9, 1.4f, 7, .8f, 0, 0), A(P_RING, 10, 0, 6, 1.2f, 7, 2.2f, 0, 0), A(P_SPIRAL, 3, 0, 7, 1, 7, .18f, 0, 1)}, 1, 1},
  // 9 mirelands
  {"Bog Toad", 2, SH_BLOB, rgba(.38f, .52f, .26f), .45f, 1.2f, 0, 1, AI_WANDER, 8, {A(P_AIM, 3, 25, 5, 1, 5, 1.5f, BF_SLOW, 0), NOA, NOA}, 0, 2},
  {"Mire Leech", 2, SH_SERPENT, rgba(.42f, .26f, .32f), .35f, .9f, 0, 3, AI_CHASE, 8, {A(P_AIM, 1, 0, 8, 1, 5, .7f, BF_WAVE, 0), NOA, NOA}, 0, 2},
  {"Swamp Hag", 2, SH_HUMAN, rgba(.52f, .36f, .58f), .45f, 1.3f, 0, 1.5f, AI_WANDER, 8, {A(P_SPIRAL, 2, 0, 5.5f, 1, 6, .25f, 0, 0), NOA, NOA}, 0, 2},
  {"Will-o'-Wisp", 2, SH_WISP, rgba(.6f, 1, .7f), .3f, .7f, 0, 3, AI_ORBIT, 8, {A(P_RAND, 3, 0, 7, .8f, 5, .8f, 0, 0), NOA, NOA}, 0, 2},
  {"The Mire Mother", 2, SH_BLOB, rgba(.3f, .45f, .2f), 1.2f, 16, 5, .9f, AI_CHASE, 11,
   {A(P_RING, 16, 0, 4.5f, 1.2f, 7, 1.8f, BF_SLOW, 0), A(P_AIM, 5, 10, 8, 1.3f, 8, 1.1f, 0, 0), A(P_SPIRAL, 4, 0, 5, 1, 7, .2f, 0, 1)}, 1, 2},
  // 14 old forest
  {"Timber Wolf", 3, SH_BEAST, rgba(.52f, .52f, .54f), .45f, 1, 0, 3.6f, AI_CHASE, 8, {A(P_AIM, 1, 0, 10, 1.1f, 4.5f, .8f, 0, 0), NOA, NOA}, 0, 3},
  {"Sapling Treant", 3, SH_TREE, rgba(.32f, .52f, .22f), .55f, 2, 4, .6f, AI_WANDER, 8, {A(P_RING, 8, 0, 6, 1, 5, 1.4f, 0, 0), NOA, NOA}, 0, 3},
  {"Bandit Archer", 3, SH_HUMAN, rgba(.58f, .36f, .2f), .42f, 1, 0, 2, AI_CHASE, 9, {A(P_AIM, 3, 8, 11, 1.1f, 8, 1.2f, 0, 0), NOA, NOA}, 0, 3},
  {"Spore Cap", 3, SH_BLOB, rgba(.82f, .3f, .3f), .45f, 1.2f, 0, 1.2f, AI_WANDER, 8, {A(P_RAND, 6, 0, 4, 1, 4, 1.2f, BF_WAVE, 0), NOA, NOA}, 0, 3},
  {"Elder Stag", 3, SH_BEAST, rgba(.78f, .66f, .45f), 1.1f, 16, 6, 2.4f, AI_CHARGE, 11,
   {A(P_AIM, 5, 12, 10, 1.3f, 7, 1.0f, 0, 0), A(P_SPIRAL, 5, 0, 7, 1, 8, .22f, 0, 0), A(P_RING, 20, 0, 8, 1.4f, 9, 2.5f, BF_ACCEL, 1)}, 1, 3},
  // 19 dunes
  {"Dune Scorpion", 4, SH_CRAB, rgba(.86f, .7f, .3f), .45f, 1.1f, 0, 2.6f, AI_CHASE, 8, {A(P_AIM, 2, 10, 10, 1, 5, .8f, 0, 0), NOA, NOA}, 0, 4},
  {"Dust Devil", 4, SH_SPIKE, rgba(.86f, .76f, .56f), .45f, .9f, 0, 3, AI_ORBIT, 8, {A(P_SPIRAL, 3, 0, 7, .9f, 5, .2f, 0, 0), NOA, NOA}, 0, 4},
  {"Sand Wyrm", 4, SH_SERPENT, rgba(.76f, .6f, .36f), .55f, 2, 0, 3, AI_CHARGE, 8, {A(P_RING, 10, 0, 7, 1.1f, 6, 1.6f, 0, 0), NOA, NOA}, 0, 4},
  {"Tomb Mummy", 4, SH_HUMAN, rgba(.86f, .83f, .66f), .45f, 1.6f, 5, 1.2f, AI_WANDER, 8, {A(P_AIM, 5, 12, 7, 1, 7, 1.6f, 0, 0), NOA, NOA}, 0, 4},
  {"The Sunken King", 4, SH_HUMAN, rgba(.96f, .8f, .3f), 1.0f, 18, 8, 1.4f, AI_ORBIT, 12,
   {A(P_AIM, 7, 9, 11, 1.3f, 8, 1.0f, 0, 0), A(P_RING, 24, 0, 5, 1.2f, 9, 2.0f, BF_CURVE, 0), A(P_SPIRAL, 6, 0, 8, 1, 8, .15f, 0, 1)}, 1, 4},
  // 24 frostreach
  {"Frost Wolf", 5, SH_BEAST, rgba(.82f, .9f, .96f), .45f, 1, 0, 3.8f, AI_CHASE, 8, {A(P_AIM, 2, 6, 11, 1.1f, 5, .7f, 0, 0), NOA, NOA}, 0, 5},
  {"Ice Elemental", 5, SH_SPIKE, rgba(.5f, .8f, 1), .5f, 1.5f, 6, 1.2f, AI_WANDER, 8, {A(P_RING, 12, 0, 7, 1, 6, 1.5f, 0, 0), NOA, NOA}, 0, 5},
  {"Yeti", 5, SH_GOLEM, rgba(.92f, .93f, .96f), .65f, 2.5f, 4, 2.4f, AI_CHARGE, 8, {A(P_AIM, 5, 15, 9, 1.3f, 5, 1.3f, 0, 0), NOA, NOA}, 0, 5},
  {"Snow Wraith", 5, SH_WISP, rgba(.72f, .82f, 1), .4f, .9f, 0, 3.2f, AI_ORBIT, 8, {A(P_AIM, 3, 10, 9, 1, 7, .9f, BF_WAVE | BF_SLOW, 0), NOA, NOA}, 0, 5},
  {"Winter Matriarch", 5, SH_SPIKE, rgba(.62f, .86f, 1), 1.1f, 18, 10, 1.2f, AI_CHASE, 12,
   {A(P_RING, 18, 0, 6, 1.2f, 9, 1.6f, BF_SLOW, 0), A(P_AIM, 5, 8, 12, 1.4f, 9, .9f, 0, 0), A(P_SPIRAL, 6, 0, 7, 1, 9, .12f, BF_CURVE, 1)}, 1, 5},
  // 29 badlands
  {"Rock Golem", 6, SH_GOLEM, rgba(.62f, .47f, .42f), .65f, 2.6f, 10, .8f, AI_WANDER, 8, {A(P_RING, 14, 0, 6, 1.2f, 6, 1.8f, 0, 0), NOA, NOA}, 0, 6},
  {"Carrion Vulture", 6, SH_BIRD, rgba(.42f, .32f, .32f), .4f, 1, 0, 4, AI_ORBIT, 9, {A(P_AIM, 3, 12, 11, 1, 6, .9f, 0, 0), NOA, NOA}, 0, 6},
  {"Canyon Raider", 6, SH_HUMAN, rgba(.76f, .42f, .26f), .45f, 1.3f, 4, 2.6f, AI_CHASE, 9, {A(P_AIM, 3, 6, 13, 1.1f, 8, .9f, 0, 0), NOA, NOA}, 0, 6},
  {"Basilisk", 6, SH_SERPENT, rgba(.42f, .62f, .36f), .5f, 1.8f, 0, 2, AI_WANDER, 8, {A(P_SPIRAL, 4, 0, 7, 1, 7, .18f, 0, 0), NOA, NOA}, 0, 6},
  {"Canyon Tyrant", 6, SH_BEAST, rgba(.72f, .36f, .26f), 1.2f, 20, 12, 2.2f, AI_CHARGE, 12,
   {A(P_AIM, 9, 7, 12, 1.3f, 9, 1.0f, 0, 0), A(P_RING, 20, 0, 7, 1.2f, 9, 1.8f, BF_ACCEL, 0), A(P_SPIRAL, 8, 0, 8, 1, 9, .14f, 0, 1)}, 1, 6},
  // 34 ashlands
  {"Magma Imp", 7, SH_HUMAN, rgba(.96f, .36f, .16f), .4f, 1, 0, 3.6f, AI_ORBIT, 9, {A(P_AIM, 3, 10, 12, 1, 7, .7f, 0, 0), NOA, NOA}, 0, 7},
  {"Cinder Drake", 7, SH_BIRD, rgba(.86f, .26f, .16f), .55f, 1.8f, 0, 3, AI_CHASE, 9, {A(P_AIM, 5, 8, 11, 1.1f, 7, 1.0f, BF_WAVE, 0), NOA, NOA}, 0, 7},
  {"Obsidian Sentinel", 7, SH_EYE, rgba(.3f, .24f, .36f), .6f, 3, 15, 0, AI_STILL, 10,
   {A(P_SPIRAL, 4, 0, 8, 1.2f, 9, .12f, 0, 0), A(P_AIM, 1, 0, 15, 1.5f, 10, 1.2f, 0, 0), NOA}, 0, 7},
  {"Ash Wraith", 7, SH_WISP, rgba(.55f, .5f, .5f), .45f, 1.2f, 0, 3.4f, AI_ORBIT, 9, {A(P_RAND, 4, 0, 8, 1, 7, .8f, BF_CURVE, 0), NOA, NOA}, 0, 7},
  {"Ember Lord", 7, SH_SPIKE, rgba(1, .45f, .1f), 1.3f, 22, 15, 1.4f, AI_CHASE, 12,
   {A(P_RING, 24, 0, 7, 1.2f, 10, 1.5f, BF_CURVE, 0), A(P_AIM, 7, 8, 13, 1.4f, 10, .8f, 0, 0), A(P_SPIRAL, 6, 0, 9, 1.1f, 10, .1f, 0, 1)}, 1, 7},
  // 39 world event
  {"The Hollow Sun", 8, SH_EYE, rgba(1, .8f, .3f), 2.0f, 60, 20, .8f, AI_CHASE, 15,
   {A(P_RING, 32, 0, 6, 1.1f, 12, 1.4f, BF_CURVE, 0), A(P_AIM, 9, 6, 13, 1.3f, 12, .7f, 0, 0), A(P_SPIRAL, 8, 0, 9, 1, 12, .08f, 0, 1)}, 3, 7},
  // 40 sunken grotto
  {"Grotto Crab", 3, SH_CRAB, rgba(.3f, .72f, .8f), .45f, 1.2f, 2, 2.2f, AI_CHASE, 9, {A(P_AIM, 2, 10, 9, 1, 6, .9f, 0, 0), NOA, NOA}, 0, 10},
  {"Deep Eel", 3, SH_SERPENT, rgba(.2f, .5f, .62f), .4f, 1, 0, 3.2f, AI_ORBIT, 9, {A(P_AIM, 1, 0, 10, 1, 6, .6f, BF_WAVE, 0), NOA, NOA}, 0, 10},
  {"Coral Turret", 3, SH_SPIKE, rgba(.96f, .46f, .52f), .5f, 2, 5, 0, AI_STILL, 9, {A(P_RING, 8, 0, 6, 1, 7, 1.2f, 0, 0), NOA, NOA}, 0, 10},
  {"Grotto Leviathan", 3, SH_SERPENT, rgba(.2f, .62f, .72f), 1.4f, 22, 6, 1.6f, AI_ORBIT, 14,
   {A(P_RING, 16, 0, 6, 1.2f, 9, 1.6f, BF_WAVE, 0), A(P_AIM, 5, 10, 10, 1.3f, 9, 1.0f, 0, 0), A(P_SPIRAL, 4, 0, 7, 1, 9, .15f, 0, 1)}, 2, 10},
  // 44 barrow tomb
  {"Skeleton", 5, SH_HUMAN, rgba(.9f, .88f, .82f), .42f, 1.2f, 3, 2.4f, AI_CHASE, 9, {A(P_AIM, 1, 0, 11, 1, 6, .7f, 0, 0), NOA, NOA}, 0, 11},
  {"Bone Archer", 5, SH_HUMAN, rgba(.72f, .7f, .62f), .42f, 1, 0, 2, AI_CHASE, 10, {A(P_AIM, 3, 7, 12, 1, 9, 1.1f, 0, 0), NOA, NOA}, 0, 11},
  {"Tomb Spirit", 5, SH_WISP, rgba(.5f, .92f, .72f), .4f, .9f, 0, 3, AI_ORBIT, 9, {A(P_RAND, 4, 0, 7, 1, 6, .8f, BF_CURVE, 0), NOA, NOA}, 0, 11},
  {"Barrow Lich", 5, SH_HUMAN, rgba(.52f, .3f, .72f), 1.1f, 24, 10, 1.4f, AI_CHASE, 14,
   {A(P_SPIRAL, 6, 0, 7, 1, 9, .12f, 0, 0), A(P_AIM, 7, 8, 11, 1.3f, 9, 1.0f, 0, 0), A(P_RING, 24, 0, 6, 1.2f, 10, 1.8f, BF_ACCEL, 1)}, 2, 11},
  // 48 frost hollow
  {"Ice Shard", 7, SH_SPIKE, rgba(.62f, .9f, 1), .4f, 1, 0, 3.4f, AI_ORBIT, 9, {A(P_AIM, 3, 8, 12, 1, 7, .8f, 0, 0), NOA, NOA}, 0, 12},
  {"Frost Knight", 7, SH_HUMAN, rgba(.62f, .76f, .92f), .5f, 2, 12, 2, AI_CHASE, 9, {A(P_AIM, 5, 10, 10, 1.2f, 6, 1.2f, BF_SLOW, 0), NOA, NOA}, 0, 12},
  {"Glacier Eye", 7, SH_EYE, rgba(.52f, .82f, 1), .55f, 2.5f, 8, 0, AI_STILL, 10, {A(P_RING, 12, 0, 7, 1, 8, 1.3f, 0, 0), NOA, NOA}, 0, 12},
  {"Rime Wyrm", 7, SH_SERPENT, rgba(.62f, .86f, 1), 1.4f, 26, 14, 1.8f, AI_ORBIT, 14,
   {A(P_RING, 20, 0, 7, 1.2f, 10, 1.5f, BF_SLOW, 0), A(P_AIM, 7, 7, 13, 1.4f, 10, .9f, 0, 0), A(P_SPIRAL, 6, 0, 8, 1, 10, .1f, BF_CURVE, 1)}, 2, 12},
  // 52 magma core
  {"Lava Slug", 8, SH_BLOB, rgba(1, .42f, .12f), .5f, 2, 4, 1.4f, AI_CHASE, 9, {A(P_RING, 10, 0, 6, 1.1f, 6, 1.4f, 0, 0), NOA, NOA}, 0, 13},
  {"Fire Spirit", 8, SH_WISP, rgba(1, .62f, .22f), .4f, 1.2f, 0, 3.4f, AI_ORBIT, 9, {A(P_AIM, 3, 10, 12, 1.1f, 7, .7f, BF_WAVE, 0), NOA, NOA}, 0, 13},
  {"Forge Golem", 8, SH_GOLEM, rgba(.36f, .31f, .31f), .7f, 3, 18, 1, AI_WANDER, 9, {A(P_AIM, 5, 12, 10, 1.3f, 7, 1.4f, 0, 0), NOA, NOA}, 0, 13},
  {"Forgeheart", 8, SH_GOLEM, rgba(1, .52f, .22f), 1.5f, 30, 18, 1.2f, AI_CHASE, 14,
   {A(P_RING, 28, 0, 7, 1.2f, 11, 1.4f, BF_CURVE, 0), A(P_AIM, 9, 6, 14, 1.4f, 11, .8f, 0, 0), A(P_SPIRAL, 8, 0, 9, 1.1f, 11, .08f, 0, 1)}, 2, 13},
  // 56 realm event champions (boss 4, group 20)
  {"Gilded Caravan", 5, SH_BEAST, rgba(1, .78f, .3f), 1.0f, 10, 8, 1.7f, AI_FLEE, 14, {NOA, NOA, NOA}, 4, 20},
  {"Star Shard", 5, SH_SPIKE, rgba(.78f, .7f, 1), .9f, 6, 6, 0, AI_STILL, 13, {NOA, NOA, NOA}, 4, 20},
  {"Warband Chieftain", 6, SH_HUMAN, rgba(.72f, .3f, .22f), 1.1f, 14, 8, 2.0f, AI_CHASE, 13, {NOA, NOA, NOA}, 4, 20},
  {"Void Rift", 6, SH_EYE, rgba(.5f, .2f, .75f), 1.2f, 12, 6, 0, AI_STILL, 13, {NOA, NOA, NOA}, 4, 20},
  // 60 the Sovereign's Keep (final dungeon)
  {"Keep Sentinel", 8, SH_GOLEM, rgba(.45f, .45f, .55f), .7f, 3, 18, 1, AI_WANDER, 9, {NOA, NOA, NOA}, 0, 14},
  {"Void Knight", 8, SH_HUMAN, rgba(.4f, .25f, .55f), .5f, 2.2f, 14, 2.4f, AI_CHASE, 9, {NOA, NOA, NOA}, 0, 14},
  {"Shade", 8, SH_WISP, rgba(.45f, .3f, .65f), .4f, 1.2f, 0, 3.6f, AI_ORBIT, 9, {NOA, NOA, NOA}, 0, 14},
  {"The Hollow Sovereign", 8, SH_HUMAN, rgba(.6f, .3f, .9f), 1.6f, 70, 22, 1.6f, AI_ORBIT, 16, {NOA, NOA, NOA}, 2, 14},
};
#undef A
#undef NOA
static const int NED = sizeof(ED) / sizeof(ED[0]);
static const int EVENT_BOSS = 39;
static_assert(sizeof(ED) / sizeof(ED[0]) <= 64, "compendium bitsets hold 64 monsters");
// realm event champions and the final dungeon's boss
enum { EVT_CARAVAN = 56, EVT_SHARD = 57, EVT_CHIEF = 58, EVT_RIFT = 59, EB_SOVEREIGN = 63 };
// loot tier a boss counts as (event champions count as dungeon bosses, the shards a bit less)
static inline int bossTier(int type) { int b = ED[type].boss; return b == 4 ? (type == EVT_SHARD ? 1 : 2) : b; }

// The real attacks: B(pattern, n, spread deg, speed, dmg x tier, range, cooldown, flags, rage-only, projectile, radius)
#define B(p, n, sp, spd, dm, rg, cd, fx, ph, pj, rd) {p, n, sp, spd, dm, rg, cd, fx, ph, pj, rd}
#define NOB {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
static const Atk EATK[][NATK] = {
  // 0 shoreline
  {B(P_AIM, 1, 0, 6, 1, 5, 1.2f, 0, 0, PJ_BUBBLE, 0), B(P_AIM, 2, 26, 5, .8f, 4, 2.4f, 0, 0, PJ_NEEDLE, 0), NOB, NOB},                         // Sand Crab
  {B(P_AIM, 1, 0, 8, .8f, 5, .9f, 0, 0, PJ_SHARD, 0), B(P_LOB, 0, 0, 0, 1.2f, 5, 3.6f, 0, 0, PJ_ROCK, .9f), NOB, NOB},                         // Gull
  {B(P_RING, 6, 0, 5, 1, 4, 1.6f, 0, 0, PJ_BUBBLE, 0), B(P_POOL, 0, 0, 0, .35f, 5, 4.5f, BF_SLOW, 0, PJ_BUBBLE, 1.0f), NOB, NOB},              // Shore Slime
  {B(P_AIM, 3, 15, 7, 1.4f, 7, 1.0f, 0, 0, PJ_SHARD, 0), B(P_LOB, 8, 0, 6, 1.5f, 7, 2.6f, 0, 0, PJ_ROCK, 1.4f),
   B(P_NOVA, 3, 0, 5, 1.3f, 7, 3.8f, 0, 0, 0, 0), B(P_SPIRAL, 4, 0, 6, 1, 6, .25f, 0, 1, PJ_LEAF, 0)},                                        // Driftwood Golem
  // 4 meadows
  {B(P_AIM, 1, 0, 9, 1, 6, .9f, 0, 0, PJ_ARROW, 0), B(P_AIM, 3, 22, 7, .7f, 4, 2.4f, 0, 0, PJ_NEEDLE, 0), NOB, NOB},                         // Goblin Scout
  {B(P_RAND, 2, 0, 6, .7f, 4, .6f, 0, 0, PJ_NEEDLE, 0), B(P_AIM, 1, 0, 4, 1, 5, 3, BF_HOME, 0, PJ_NEEDLE, 0), NOB, NOB},                        // Bumble Swarm
  {B(P_RING, 8, 0, 5, 1, 4.5f, 1.8f, 0, 0, PJ_LEAF, 0), B(P_ZONE, 1, 0, 0, 1.2f, 6, 3.2f, 0, 0, PJ_SPORE, 1.0f), NOB, NOB},                     // Mossling
  {B(P_AIM, 3, 20, 8, 1.1f, 4, 1.4f, 0, 0, PJ_SHARD, 0), B(P_NOVA, 2, 0, 6, 1.1f, 3.2f, 3.2f, 0, 0, 0, 0), NOB, NOB},                         // Tusked Boar
  {B(P_AIM, 3, 12, 9, 1.4f, 7, .8f, 0, 0, PJ_BLADE, 0), B(P_BEAM, 1, 0, 0, 1.6f, 9, 3.4f, 0, 0, 0, .35f),
   B(P_ZONE, 4, 0, 0, 1.4f, 8, 3.0f, 0, 0, PJ_LEAF, 1.2f), B(P_SPIRAL, 3, 0, 7, 1, 7, .18f, 0, 1, PJ_LEAF, 0)},                               // Hedge Knight
  // 9 mirelands
  {B(P_AIM, 3, 25, 5, 1, 5, 1.5f, BF_SLOW, 0, PJ_BUBBLE, 0), B(P_POOL, 0, 0, 0, .45f, 6, 4.2f, BF_SLOW, 0, PJ_VENOM, 1.3f), NOB, NOB},         // Bog Toad
  {B(P_AIM, 1, 0, 8, 1, 5, .7f, BF_WAVE, 0, PJ_VENOM, 0), B(P_AIM, 5, 14, 6, .7f, 4, 2.6f, 0, 0, PJ_NEEDLE, 0), NOB, NOB},                    // Mire Leech
  {B(P_SPIRAL, 2, 0, 5.5f, 1, 6, .25f, 0, 0, PJ_SKULL, 0), B(P_ZONE, 3, 0, 0, 1.1f, 7, 3.6f, 0, 0, PJ_VENOM, 1.0f), NOB, NOB},                // Swamp Hag
  {B(P_RAND, 3, 0, 7, .8f, 5, .8f, 0, 0, PJ_STAR, 0), B(P_AIM, 1, 0, 4.5f, 1.3f, 6, 2.6f, BF_HOME, 0, PJ_ORB, 0), NOB, NOB},                   // Will-o'-Wisp
  {B(P_RING, 16, 0, 4.5f, 1.2f, 7, 1.8f, BF_SLOW, 0, PJ_BUBBLE, 0), B(P_POOL, 0, 0, 0, .6f, 8, 2.4f, BF_SLOW, 0, PJ_VENOM, 1.7f),
   B(P_LOB, 6, 0, 6, 1.4f, 8, 2.2f, 0, 0, PJ_VENOM, 1.3f), B(P_SUMMON, 2, 0, 0, 0, 8, 7, 0, 1, 0, 0)},                                       // Mire Mother
  // 14 old forest
  {B(P_AIM, 1, 0, 10, 1.1f, 4.5f, .8f, 0, 0, PJ_SHARD, 0), B(P_AIM, 2, 40, 9, .8f, 3.5f, 2.0f, 0, 0, PJ_BLADE, 0), NOB, NOB},                 // Timber Wolf
  {B(P_RING, 8, 0, 6, 1, 5, 1.4f, 0, 0, PJ_LEAF, 0), B(P_ZONE, 1, 0, 0, 1.3f, 6, 3.4f, 0, 0, PJ_LEAF, 1.1f), NOB, NOB},                        // Sapling Treant
  {B(P_AIM, 3, 8, 11, 1.1f, 8, 1.2f, 0, 0, PJ_ARROW, 0), B(P_AIM, 1, 0, 15, 1.8f, 9, 3.2f, 0, 0, PJ_NEEDLE, 0), NOB, NOB},                    // Bandit Archer
  {B(P_RAND, 6, 0, 4, 1, 4, 1.2f, BF_WAVE, 0, PJ_SPORE, 0), B(P_POOL, 0, 0, 0, .45f, 5, 5, BF_SLOW, 0, PJ_SPORE, 1.2f), NOB, NOB},            // Spore Cap
  {B(P_AIM, 5, 12, 10, 1.3f, 7, 1.0f, 0, 0, PJ_SHARD, 0), B(P_NOVA, 3, 0, 7, 1.5f, 8, 3.2f, 0, 0, 0, 0),
   B(P_ZONE, 5, 0, 0, 1.3f, 8, 3.4f, 0, 0, PJ_LEAF, 1.1f), B(P_RING, 20, 0, 8, 1.4f, 9, 2.5f, BF_ACCEL, 1, PJ_LEAF, 0)},                     // Elder Stag
  // 19 dunes
  {B(P_AIM, 2, 10, 10, 1, 5, .8f, 0, 0, PJ_NEEDLE, 0), B(P_POOL, 0, 0, 0, .5f, 5, 3.8f, 0, 0, PJ_VENOM, 1.0f), NOB, NOB},                     // Dune Scorpion
  {B(P_SPIRAL, 3, 0, 7, .9f, 5, .2f, 0, 0, PJ_STAR, 0), B(P_NOVA, 4, 0, 5, 1, 4, 3.4f, 0, 0, 0, 0), NOB, NOB},                                // Dust Devil
  {B(P_RING, 10, 0, 7, 1.1f, 6, 1.6f, 0, 0, PJ_ROCK, 0), B(P_LOB, 6, 0, 6, 1.2f, 6, 3.4f, 0, 0, PJ_ROCK, 1.1f), NOB, NOB},                     // Sand Wyrm
  {B(P_AIM, 5, 12, 7, 1, 7, 1.6f, 0, 0, PJ_SHARD, 0), B(P_AIM, 1, 0, 4, 1.3f, 7, 3.2f, BF_SPLIT, 0, PJ_SKULL, 0), NOB, NOB},                   // Tomb Mummy
  {B(P_AIM, 7, 9, 11, 1.3f, 8, 1.0f, 0, 0, PJ_BLADE, 0), B(P_RING, 24, 0, 5, 1.2f, 9, 2.0f, BF_CURVE, 0, PJ_STAR, 0),
   B(P_BEAM, 3, 35, 0, 1.6f, 10, 3.6f, 0, 0, 0, .35f), B(P_SPIRAL, 6, 0, 8, 1, 8, .15f, 0, 1, PJ_ORB, 0)},                                   // The Sunken King
  // 24 frostreach
  {B(P_AIM, 2, 6, 11, 1.1f, 5, .7f, 0, 0, PJ_ICE, 0), B(P_AIM, 3, 30, 8, .8f, 4, 2.0f, BF_SLOW, 0, PJ_ICE, 0), NOB, NOB},                       // Frost Wolf
  {B(P_RING, 12, 0, 7, 1, 6, 1.5f, 0, 0, PJ_ICE, 0), B(P_ZONE, 3, 0, 0, 1.2f, 7, 3.2f, BF_SLOW, 0, PJ_ICE, 1.0f), NOB, NOB},                   // Ice Elemental
  {B(P_AIM, 5, 15, 9, 1.3f, 5, 1.3f, 0, 0, PJ_ORB, 0), B(P_LOB, 6, 0, 6, 1.4f, 6, 3.0f, BF_SLOW, 0, PJ_ROCK, 1.3f), NOB, NOB},                 // Yeti
  {B(P_AIM, 3, 10, 9, 1, 7, .9f, BF_WAVE | BF_SLOW, 0, PJ_ICE, 0), B(P_AIM, 1, 0, 5, 1.2f, 7, 2.8f, BF_HOME, 0, PJ_SKULL, 0), NOB, NOB},       // Snow Wraith
  {B(P_RING, 18, 0, 6, 1.2f, 9, 1.6f, BF_SLOW, 0, PJ_ICE, 0), B(P_ZONE, 6, 0, 0, 1.4f, 9, 2.8f, BF_SLOW, 0, PJ_ICE, 1.1f),
   B(P_NOVA, 4, 0, 6, 1.4f, 9, 4.0f, BF_SLOW, 0, 0, 0), B(P_SPIRAL, 6, 0, 7, 1, 9, .12f, BF_CURVE, 1, PJ_STAR, 0)},                          // Winter Matriarch
  // 29 badlands
  {B(P_RING, 14, 0, 6, 1.2f, 6, 1.8f, 0, 0, PJ_ROCK, 0), B(P_LOB, 0, 0, 0, 1.6f, 7, 3.4f, 0, 0, PJ_ROCK, 1.5f), NOB, NOB},                     // Rock Golem
  {B(P_AIM, 3, 12, 11, 1, 6, .9f, 0, 0, PJ_BONE, 0), B(P_AIM, 1, 0, 9, 1.3f, 6, 2.4f, BF_RETURN, 0, PJ_BONE, 0), NOB, NOB},                    // Carrion Vulture
  {B(P_AIM, 3, 6, 13, 1.1f, 8, .9f, 0, 0, PJ_ARROW, 0), B(P_LOB, 8, 0, 7, 1.3f, 7, 3.2f, 0, 0, PJ_FIRE, 1.2f), NOB, NOB},                      // Canyon Raider
  {B(P_SPIRAL, 4, 0, 7, 1, 7, .18f, 0, 0, PJ_VENOM, 0), B(P_BEAM, 1, 0, 0, 1.4f, 8, 4.0f, BF_SLOW, 0, 0, .3f), NOB, NOB},                     // Basilisk
  {B(P_AIM, 9, 7, 12, 1.3f, 9, 1.0f, 0, 0, PJ_BLADE, 0), B(P_NOVA, 3, 0, 8, 1.5f, 10, 3.0f, 0, 0, 0, 0),
   B(P_LOB, 10, 0, 7, 1.5f, 9, 2.6f, 0, 0, PJ_ROCK, 1.6f), B(P_SPIRAL, 8, 0, 8, 1, 9, .14f, 0, 1, PJ_BONE, 0)},                              // Canyon Tyrant
  // 34 ashlands
  {B(P_AIM, 3, 10, 12, 1, 7, .7f, 0, 0, PJ_FIRE, 0), B(P_POOL, 0, 0, 0, .55f, 7, 3.2f, 0, 0, PJ_FIRE, 1.1f), NOB, NOB},                       // Magma Imp
  {B(P_AIM, 5, 8, 11, 1.1f, 7, 1.0f, BF_WAVE, 0, PJ_FIRE, 0), B(P_BEAM, 1, 0, 0, 1.6f, 8, 3.6f, 0, 0, 0, .4f), NOB, NOB},                     // Cinder Drake
  {B(P_SPIRAL, 4, 0, 8, 1.2f, 9, .12f, 0, 0, PJ_SHARD, 0), B(P_BEAM, 4, 90, 0, 1.6f, 10, 4.2f, 0, 0, 0, .35f), NOB, NOB},                     // Obsidian Sentinel
  {B(P_RAND, 4, 0, 8, 1, 7, .8f, BF_CURVE, 0, PJ_SKULL, 0), B(P_ZONE, 2, 0, 0, 1.3f, 8, 3.0f, 0, 0, PJ_FIRE, 1.0f), NOB, NOB},                // Ash Wraith
  {B(P_RING, 24, 0, 7, 1.2f, 10, 1.5f, BF_CURVE, 0, PJ_FIRE, 0), B(P_ZONE, 6, 0, 0, 1.5f, 10, 2.6f, 0, 0, PJ_FIRE, 1.2f),
   B(P_BEAM, 2, 180, 0, 1.8f, 11, 3.6f, 0, 0, 0, .45f), B(P_SPIRAL, 6, 0, 9, 1.1f, 10, .1f, 0, 1, PJ_STAR, 0)},                             // Ember Lord
  // 39 world event
  {B(P_RING, 32, 0, 6, 1.1f, 12, 1.4f, BF_CURVE, 0, PJ_STAR, 0), B(P_BEAM, 6, 60, 0, 2.0f, 13, 4.2f, 0, 0, 0, .45f),
   B(P_ZONE, 8, 0, 0, 1.6f, 12, 2.4f, 0, 0, PJ_FIRE, 1.3f), B(P_NOVA, 4, 0, 6, 1.6f, 12, 3.0f, 0, 1, 0, 0)},                                // The Hollow Sun
  // 40 sunken grotto
  {B(P_AIM, 2, 10, 9, 1, 6, .9f, 0, 0, PJ_BUBBLE, 0), B(P_AIM, 1, 0, 7, 1.2f, 6, 2.5f, BF_RETURN, 0, PJ_NEEDLE, 0), NOB, NOB},                 // Grotto Crab
  {B(P_AIM, 1, 0, 10, 1, 6, .6f, BF_WAVE, 0, PJ_ORB, 0), B(P_BEAM, 1, 0, 0, 1.3f, 7, 4.0f, 0, 0, 0, .3f), NOB, NOB},                         // Deep Eel
  {B(P_RING, 8, 0, 6, 1, 7, 1.2f, 0, 0, PJ_NEEDLE, 0), B(P_LOB, 6, 0, 6, 1.2f, 8, 3.0f, 0, 0, PJ_BUBBLE, 1.0f), NOB, NOB},                     // Coral Turret
  {B(P_RING, 16, 0, 6, 1.2f, 9, 1.6f, BF_WAVE, 0, PJ_BUBBLE, 0), B(P_NOVA, 3, 0, 6, 1.4f, 10, 3.2f, 0, 0, 0, 0),
   B(P_POOL, 0, 0, 0, .7f, 10, 2.8f, BF_SLOW, 0, PJ_BUBBLE, 1.6f), B(P_SPIRAL, 4, 0, 7, 1, 9, .15f, 0, 1, PJ_ORB, 0)},                       // Grotto Leviathan
  // 44 barrow tomb
  {B(P_AIM, 1, 0, 11, 1, 6, .7f, 0, 0, PJ_BONE, 0), B(P_AIM, 1, 0, 8, 1.1f, 6, 2.4f, BF_RETURN, 0, PJ_BONE, 0), NOB, NOB},                    // Skeleton
  {B(P_AIM, 3, 7, 12, 1, 9, 1.1f, 0, 0, PJ_ARROW, 0), B(P_ZONE, 3, 0, 0, 1.2f, 9, 3.4f, 0, 0, PJ_ARROW, .9f), NOB, NOB},                      // Bone Archer
  {B(P_RAND, 4, 0, 7, 1, 6, .8f, BF_CURVE, 0, PJ_SKULL, 0), B(P_AIM, 1, 0, 5, 1.3f, 7, 3.0f, BF_HOME, 0, PJ_SKULL, 0), NOB, NOB},              // Tomb Spirit
  {B(P_SPIRAL, 6, 0, 7, 1, 9, .12f, 0, 0, PJ_SKULL, 0), B(P_AIM, 3, 15, 6, 1.4f, 9, 2.4f, BF_SPLIT, 0, PJ_SKULL, 0),
   B(P_ZONE, 5, 0, 0, 1.4f, 10, 3.0f, 0, 0, PJ_SKULL, 1.2f), B(P_SUMMON, 2, 0, 0, 0, 10, 7, 0, 1, 0, 0)},                                   // Barrow Lich
  // 48 frost hollow
  {B(P_AIM, 3, 8, 12, 1, 7, .8f, 0, 0, PJ_ICE, 0), B(P_NOVA, 2, 0, 6, 1.1f, 5, 3.6f, BF_SLOW, 0, 0, 0), NOB, NOB},                            // Ice Shard
  {B(P_AIM, 5, 10, 10, 1.2f, 6, 1.2f, BF_SLOW, 0, PJ_ICE, 0), B(P_BEAM, 1, 0, 0, 1.4f, 7, 3.6f, BF_SLOW, 0, 0, .35f), NOB, NOB},              // Frost Knight
  {B(P_RING, 12, 0, 7, 1, 8, 1.3f, 0, 0, PJ_ICE, 0), B(P_BEAM, 4, 90, 0, 1.5f, 9, 4.4f, BF_SLOW, 0, 0, .35f), NOB, NOB},                      // Glacier Eye
  {B(P_RING, 20, 0, 7, 1.2f, 10, 1.5f, BF_SLOW, 0, PJ_ICE, 0), B(P_LOB, 8, 0, 6, 1.5f, 10, 2.6f, BF_SLOW, 0, PJ_ICE, 1.4f),
   B(P_BEAM, 3, 30, 0, 1.6f, 11, 3.8f, BF_SLOW, 0, 0, .4f), B(P_SPIRAL, 6, 0, 8, 1, 10, .1f, BF_CURVE, 1, PJ_STAR, 0)},                      // Rime Wyrm
  // 52 magma core
  {B(P_RING, 10, 0, 6, 1.1f, 6, 1.4f, 0, 0, PJ_FIRE, 0), B(P_POOL, 0, 0, 0, .7f, 6, 4.0f, 0, 0, PJ_FIRE, 1.3f), NOB, NOB},                    // Lava Slug
  {B(P_AIM, 3, 10, 12, 1.1f, 7, .7f, BF_WAVE, 0, PJ_FIRE, 0), B(P_AIM, 1, 0, 6, 1.4f, 7, 2.8f, BF_SPLIT, 0, PJ_FIRE, 0), NOB, NOB},           // Fire Spirit
  {B(P_AIM, 5, 12, 10, 1.3f, 7, 1.4f, 0, 0, PJ_ROCK, 0), B(P_NOVA, 3, 0, 6, 1.5f, 6, 3.4f, 0, 0, 0, 0), NOB, NOB},                           // Forge Golem
  {B(P_RING, 28, 0, 7, 1.2f, 11, 1.4f, BF_CURVE, 0, PJ_FIRE, 0), B(P_LOB, 10, 0, 7, 1.6f, 11, 2.4f, 0, 0, PJ_FIRE, 1.5f),
   B(P_BEAM, 4, 90, 0, 1.8f, 12, 3.8f, 0, 0, 0, .45f), B(P_SPIRAL, 8, 0, 9, 1.1f, 11, .08f, 0, 1, PJ_STAR, 0)},                             // Forgeheart
  // 56 realm event champions
  {B(P_RING, 10, 0, 5, .8f, 6, 2.6f, 0, 0, PJ_STAR, 0), NOB, NOB, NOB},                                                                       // Gilded Caravan
  {B(P_RING, 12, 0, 6, 1, 9, 1.8f, BF_CURVE, 0, PJ_STAR, 0), B(P_ZONE, 3, 0, 0, 1.3f, 13, 3.0f, 0, 0, PJ_STAR, 1.1f), NOB, NOB},             // Star Shard
  {B(P_AIM, 5, 14, 9, 1.2f, 8, 1.0f, 0, 0, PJ_AXE, 0), B(P_SUMMON, 3, 0, 0, 0, 10, 8, 0, 0, 0, 0),
   B(P_LOB, 6, 0, 6, 1.3f, 9, 3.0f, 0, 0, PJ_ROCK, 1.4f), B(P_RING, 16, 0, 6, 1.1f, 9, 2.2f, 0, 1, PJ_AXE, 0)},                            // Warband Chieftain
  {B(P_SUMMON, 2, 0, 0, 0, 12, 6, 0, 0, 0, 0), B(P_SPIRAL, 3, 0, 6, 1, 10, .22f, 0, 0, PJ_SKULL, 0),
   B(P_BEAM, 2, 180, 0, 1.4f, 10, 4.5f, 0, 0, 0, .35f), B(P_RING, 14, 0, 6, 1.1f, 10, 2.4f, BF_CURVE, 1, PJ_SKULL, 0)},                    // Void Rift
  // 60 the Sovereign's Keep
  {B(P_AIM, 5, 12, 10, 1.3f, 7, 1.3f, 0, 0, PJ_ROCK, 0), B(P_NOVA, 3, 0, 6, 1.5f, 6, 3.4f, 0, 0, 0, 0), NOB, NOB},                         // Keep Sentinel
  {B(P_AIM, 3, 12, 12, 1.2f, 7, .8f, 0, 0, PJ_BLADE, 0), B(P_BEAM, 1, 0, 0, 1.4f, 8, 3.6f, 0, 0, 0, .35f), NOB, NOB},                       // Void Knight
  {B(P_RAND, 4, 0, 8, 1, 7, .8f, BF_CURVE, 0, PJ_SKULL, 0), B(P_AIM, 1, 0, 6, 1.3f, 8, 2.6f, BF_HOME, 0, PJ_SKULL, 0), NOB, NOB},          // Shade
  {B(P_RING, 18, 0, 7, 1.2f, 12, 1.4f, BF_CURVE, 0, PJ_STAR, 0), B(P_BEAM, 4, 90, 0, 1.8f, 13, 4.0f, 0, 0, 0, .45f),
   B(P_ZONE, 5, 0, 0, 1.6f, 13, 2.6f, 0, 1, PJ_SKULL, 1.3f), B(P_SPIRAL, 4, 0, 8, 1.1f, 12, .16f, 0, 1, PJ_STAR, 0)},                      // The Hollow Sovereign
};
#undef B
#undef NOB
static void initEnemyAttacks() {
  int n = (int)(sizeof(EATK) / sizeof(EATK[0]));
  for (int i = 0; i < NED && i < n; i++) for (int k = 0; k < NATK; k++) ED[i].a[k] = EATK[i][k];
  // Fairness pass: every pattern must leave a way out. Rules, applied to all monsters:
  //  - shots never outrun you badly (players move 4-9.6 tiles/s)
  //  - aimed fans have gaps wider than your body and don't cover more than ~80 degrees
  //  - rings leave room to slip through a few tiles out; curving rings all turn the same way (a rotating ring)
  //  - spirals are arms you can walk between, not a solid stream
  for (int i = 0; i < NED; i++) {
    bool boss = ED[i].boss != 0;
    for (int k = 0; k < NATK; k++) {
      Atk& a = ED[i].a[k];
      if (!a.n && a.pat != P_LOB && a.pat != P_POOL) continue;
      if (a.spd > 0) a.spd = std::min(a.spd * 0.85f, boss ? 8.5f : 9.5f);
      switch (a.pat) {
        case P_AIM:
          if (a.n > 1) {
            a.spread = std::max(a.spread, boss ? 17.0f : 15.0f);
            int maxN = std::max(1, (int)(80.0f / a.spread) + 1);
            if (a.n > maxN) a.n = (uint8_t)maxN;
          }
          break;
        case P_RING: if (a.n > 18) a.n = 18; break;
        case P_RAND: if (a.n > 4) a.n = 4; break;
        case P_SPIRAL:
          if (a.n > 4) a.n = 4;
          a.cd = std::max(a.cd, boss ? 0.16f : 0.2f);
          break;
        case P_ZONE: if (a.n > 5) a.n = 5; break;
        case P_BEAM: if (a.n > 4) { a.n = 4; a.spread = 90; } break;
        case P_LOB: if (a.n > 8) a.n = 8; break;
      }
    }
  }
}
// how big monsters look (in tiles) and how big they are to your shots
static inline float enemyDrawTiles(int t) { return ED[t].boss ? 1.3f + ED[t].size * 0.85f : 0.72f + ED[t].size * 0.55f; }
static inline float enemyHitR(int t) { return ED[t].boss ? enemyDrawTiles(t) * 0.36f : ED[t].size * 0.5f + 0.05f; }
static int bossOfGroup(int g) { for (int i = 0; i < NED; i++) if (ED[i].group == g && ED[i].boss && ED[i].boss != 3) return i; return 0; }
static int randomOfGroup(int g, Rng* r = 0) {
  int ids[8], n = 0;
  for (int i = 0; i < NED; i++) if (ED[i].group == g && !ED[i].boss && n < 8) ids[n++] = i;
  if (!n) return 0;
  return ids[r ? r->i(n) : irand(n)];
}
// bosses were tuned for perfect-accuracy homing weapons; these values suit aiming by hand
static inline float enemyMaxHp(int t) {
  float k = ED[t].boss == 3 ? 0.5f : ED[t].boss ? (ED[t].level >= 5 ? 0.6f : 0.75f) : 1.0f;
  return HP_T[ED[t].level] * ED[t].hpMul * k;
}
static inline int enemyXp(int t) { return (int)(XP_T[ED[t].level] * (ED[t].boss ? ED[t].hpMul * 0.9f : ED[t].hpMul)); }

// ---------------- derived item stats ----------------
struct WeaponStats { float dmin, dmax; int shots; float spread, speed, range, rate, size; uint32_t fx; uint8_t proj; };
static WeaponStats weaponStats(const Item& it) {
  WeaponStats w = {};
  float t = it.tier, avg = 0;
  switch (it.sub) {
    case WT_SWORD: avg = 32 + 13 * t; w.shots = 1; w.speed = 12; w.range = 3.6f; w.rate = 1.0f; w.size = .22f; w.proj = PJ_BLADE; break;
    case WT_BOW: avg = 18 + 7.5f * t; w.shots = 3; w.spread = 8; w.speed = 14; w.range = 7.2f; w.rate = 1.0f; w.size = .14f; w.fx = FX_PIERCE; w.proj = PJ_ARROW; break;
    case WT_STAFF: avg = 25 + 10 * t; w.shots = 2; w.speed = 11; w.range = 7.0f; w.rate = 1.0f; w.size = .17f; w.fx = FX_WAVE | FX_PIERCE; w.proj = PJ_ORB; break;
    case WT_DAGGER: avg = 28 + 11.5f * t; w.shots = 1; w.speed = 15; w.range = 4.6f; w.rate = 1.15f; w.size = .14f; w.proj = PJ_DAGGER; break;
    case WT_WAND: avg = 33 + 12.5f * t; w.shots = 1; w.speed = 16; w.range = 7.4f; w.rate = .95f; w.size = .16f; w.proj = PJ_BOLT; break;
    default: avg = 22 + 9 * t; w.shots = 3; w.spread = 14; w.speed = 11; w.range = 3.4f; w.rate = .9f; w.size = .2f; w.proj = PJ_AXE; break;
  }
  if (it.uniq) {
    const UniqueDef& u = UNIQ[it.uniq - 1];
    w.fx |= u.fx;
    switch (it.sub) {
      case WT_SWORD: w.shots = 3; w.spread = 12; w.size = .34f; w.range = 4.4f; w.fx &= ~FX_WAVE; break;
      case WT_BOW: w.shots = 5; w.spread = 6; w.proj = PJ_ICE; break;
      case WT_DAGGER: w.shots = 2; w.spread = 6; avg *= 0.75f; break;
      case WT_WAND: avg *= 1.15f; w.size = .3f; w.proj = PJ_SKULL; break;
      case WT_AXE: w.range = 4.4f; w.speed = 9; break;
      case WT_STAFF: w.range = 7.6f; w.proj = PJ_STAR; if (u.fx & FX_HOMING) { w.fx &= ~(FX_PIERCE | FX_WAVE); avg *= 0.9f; } break;
    }
    avg *= 1.15f;
  }
  w.dmin = avg * 0.8f; w.dmax = avg * 1.2f;
  return w;
}
static inline float abilityCost(const Item& it) {
  float t = it.tier;
  switch (it.sub) {
    case 0: return 35 + 3 * t; case 1: return 30 + 3 * t; case 2: return 45 + 4 * t;
    case 3: return 35; case 4: return 45 + 3 * t; default: return 40 + 2 * t;
  }
}
static inline float armorDef(const Item& it) {
  float d = 3 + 2.2f * it.tier;
  return it.sub == AR_HEAVY ? d * 1.25f : it.sub == AR_ROBE ? d * 0.6f : d;
}
// total stat bonus this item gives when equipped
static void itemBonus(const Item& it, int out[NSTAT]) {
  if (it.kind == K_ARMOR) {
    out[S_DEF] += (int)armorDef(it);
    if (it.sub == AR_ROBE) out[S_MP] += 15 + 8 * it.tier;
    if (it.sub == AR_LEATHER) out[S_DEX] += it.tier / 3;
    if (it.sub == AR_HEAVY) out[S_HP] += 5 * it.tier;
  }
  if (it.kind == K_RING && it.sub < NSTAT) {
    if (it.sub == S_HP || it.sub == S_MP) out[it.sub] += (it.tier + 1) * 20;
    else out[it.sub] += 2 + (int)(it.tier * 1.5f);
  }
  if (it.kind == K_ABILITY) { out[S_MP] += 0; }
  for (int k = 0; k < 3; k++) if (it.aff[k] && it.aff[k] <= NSTAT) out[it.aff[k] - 1] += it.val[k] * ((it.aff[k] - 1) <= S_MP ? 5 : 1);
  if (it.uniq) for (int s = 0; s < NSTAT; s++) out[s] += UNIQ[it.uniq - 1].stat[s];
}
static void itemName(const Item& it, char* out, int cap) {
  int t = it.tier;
  if (it.uniq) { snprintf(out, cap, "%s", UNIQ[it.uniq - 1].name); return; }
  switch (it.kind) {
    case K_WEAPON: {
      bool metal = it.sub == WT_SWORD || it.sub == WT_DAGGER || it.sub == WT_AXE;
      snprintf(out, cap, "%s %s", (metal ? TIER_METAL : TIER_SOFT)[t], WEAPON_N[it.sub]); break;
    }
    case K_ABILITY: {
      bool metal = it.sub == 0 || it.sub == 5;
      snprintf(out, cap, "%s %s", (metal ? TIER_METAL : TIER_SOFT)[t], ABIL_N[it.sub]); break;
    }
    case K_ARMOR: snprintf(out, cap, "%s %s", (it.sub == AR_HEAVY ? TIER_METAL : TIER_SOFT)[t], ARMOR_N[it.sub]); break;
    case K_RING: snprintf(out, cap, "%s Ring of %s", RING_GEM[clampi(t, 0, 5)], STATLONG[it.sub < NSTAT ? it.sub : 0]); break;
    case K_STATPOT: snprintf(out, cap, "Potion of %s", STATLONG[it.sub]); break;
    case K_EGG: snprintf(out, cap, "%s %s Egg", RAR_N[it.rar], PET_N[it.sub]); break;
    case K_HPPOT: snprintf(out, cap, "Health Potion"); break;
    case K_MPPOT: snprintf(out, cap, "Mana Potion"); break;
    default: snprintf(out, cap, "?"); break;
  }
}
static inline int itemSlotFor(const Item& it) {
  switch (it.kind) { case K_WEAPON: return 0; case K_ABILITY: return 1; case K_ARMOR: return 2; case K_RING: return 3; }
  return -1;
}
static inline bool canEquip(int cls, const Item& it) {
  switch (it.kind) {
    case K_WEAPON: case K_ABILITY: return it.sub == cls;
    case K_ARMOR: return it.sub == CLASSES[cls].ar;
    case K_RING: return true;
  }
  return false;
}
// value used by pets when fed
static inline float itemFeedValue(const Item& it) {
  if (it.kind == K_STATPOT) return 120;
  if (it.kind == K_EGG) return 60.0f * (it.rar + 1);
  if (it.kind == K_HPPOT || it.kind == K_MPPOT) return 6;
  return (it.tier + 1) * (it.rar + 1) * 12.0f;
}

// ---- where each legendary comes from ----
// Each legendary belongs to one or more bosses (ED indices). The boss drops it; the regular monsters of that
// boss's biome / dungeon can drop it too, much more rarely. World-event loot only comes from the event itself.
enum { EB_DRIFT = 3, EB_HEDGE = 8, EB_MIRE = 13, EB_STAG = 18, EB_KING = 23, EB_MATRI = 28, EB_TYRANT = 33, EB_EMBER = 38,
       EB_SUN = 39, EB_LEVI = 43, EB_LICH = 47, EB_RIME = 51, EB_FORGE = 55 };
static const int8_t UNIQ_SRC[][3] = {
  {EB_LEVI, EB_DRIFT, -1},    // Tidebreaker
  {EB_MATRI, EB_RIME, -1},    // Hailstorm
  {EB_SUN, EB_EMBER, -1},     // Orrery Staff
  {EB_TYRANT, -1, -1},        // Twin Fangs
  {EB_LICH, -1, -1},          // Lantern of Ending
  {EB_LICH, EB_STAG, -1},     // Gravecleaver
  {EB_HEDGE, EB_SUN, -1},     // Aegis of Dawn
  {EB_KING, -1, -1},          // Stormquiver
  {EB_SUN, EB_FORGE, -1},     // Comet Codex
  {EB_MIRE, -1, -1},          // Veil of Nothing
  {EB_STAG, -1, -1},          // Tome of Rebirth
  {EB_TYRANT, -1, -1},        // Warhorn Helm
  {EB_FORGE, EB_EMBER, -1},   // Phoenix Mantle
  {EB_MIRE, EB_LEVI, -1},     // Shadowweave
  {EB_RIME, EB_KING, -1},     // Starwoven Robe
  {EB_DRIFT, EB_HEDGE, -1},   // Band of the Hoard
  {EB_MATRI, EB_FORGE, -1},   // Bloodstone Ring
};
static_assert(sizeof(UNIQ_SRC) / sizeof(UNIQ_SRC[0]) == sizeof(UNIQ) / sizeof(UNIQ[0]), "every legendary needs a source");
// realm event champions and the Hollow Sovereign can drop any legendary
static inline bool anyLegendSrc(int boss) { return boss >= 0 && boss < NED && (ED[boss].boss == 4 || boss == EB_SOVEREIGN); }
static inline bool uniqFrom(int u, int boss) { if (anyLegendSrc(boss)) return true; for (int k = 0; k < 3; k++) if (UNIQ_SRC[u][k] == boss) return true; return false; }
// the biome / dungeon boss whose legendaries a regular monster can drop (-1: none)
static int regionBoss(int type) {
  if (ED[type].boss) return type;
  for (int e = 0; e < NED; e++) if ((ED[e].boss == 1 || ED[e].boss == 2) && ED[e].group == ED[type].group) return e;
  return -1;
}
static int legendsFor(int src, int* out) {
  int b = regionBoss(src), n = 0;
  if (b < 0) return 0;
  for (int u = 0; u < NUNIQ; u++) if (uniqFrom(u, b)) out[n++] = u;
  return n;
}
static float legendWeight(int boost, float* total) {
  float b = (float)boost;
  float wL = 0.6f + 1.6f * b, wE = 3 + 3.5f * b, wR = 10 + 5 * b, wU = 26, wC = 60 - 4 * b;
  if (wC < 15) wC = 15;
  *total = wL + wE + wR + wU + wC; return wL;
}
static int rollRarity(Rng& r, int boost) {
  float b = (float)boost;
  float wL = 0.6f + 1.6f * b, wE = 3 + 3.5f * b, wR = 10 + 5 * b, wU = 26, wC = 60 - 4 * b;
  if (wC < 15) wC = 15;
  float tot = wL + wE + wR + wU + wC, x = r.f() * tot;
  if ((x -= wL) < 0) return R_LEGEND;
  if ((x -= wE) < 0) return R_EPIC;
  if ((x -= wR) < 0) return R_RARE;
  if ((x -= wU) < 0) return R_UNCOMMON;
  return R_COMMON;
}
// loot level ~ 0..11. cls >= 0 biases half of the drops toward that class.
// src: the monster type that dropped it (its legendaries come from its boss's table); -1 = any legendary
static Item rollItem(Rng& r, float lootLv, int boost, int cls, int src = -1) {
  Item it = {};
  float k = r.f();
  it.kind = k < 0.32f ? K_WEAPON : k < 0.47f ? K_ABILITY : k < 0.76f ? K_ARMOR : K_RING;
  bool mine = cls >= 0 && r.f() < 0.55f;
  if (it.kind == K_WEAPON || it.kind == K_ABILITY) it.sub = mine ? cls : r.i(NWT);
  if (it.kind == K_ARMOR) it.sub = mine ? CLASSES[cls].ar : r.i(3);
  if (it.kind == K_RING) it.sub = r.i(NSTAT);
  it.rar = (uint8_t)rollRarity(r, boost);
  int naff = it.rar == R_LEGEND ? 2 : it.rar;
  if (it.rar == R_LEGEND) {
    int cand[NUNIQ], nc = 0;
    if (src >= 0) {
      // a legendary from this monster's table, leaning toward ones your class can use
      int all[NUNIQ], na = legendsFor(src, all);
      if (mine) for (int i = 0; i < na; i++) {
        Item t = {}; t.kind = UNIQ[all[i]].kind; t.sub = UNIQ[all[i]].sub == 255 ? 0 : UNIQ[all[i]].sub;
        if (canEquip(cls, t)) cand[nc++] = all[i];
      }
      if (!nc) { memcpy(cand, all, sizeof(int) * na); nc = na; }
    } else {
      for (int u = 0; u < NUNIQ; u++)
        if (UNIQ[u].kind == it.kind && (UNIQ[u].sub == it.sub || UNIQ[u].sub == 255)) cand[nc++] = u;
    }
    if (nc) {
      const UniqueDef& U = UNIQ[cand[r.i(nc)]];
      it.uniq = (uint8_t)(1 + (&U - UNIQ));
      it.kind = U.kind;
      it.sub = U.sub == 255 ? (uint8_t)r.i(NSTAT) : U.sub;
    } else { it.rar = R_EPIC; naff = 3; }
  }
  float tf = lootLv + r.f() * 1.6f - 1.0f;
  if (it.kind == K_ABILITY) tf *= 0.55f;
  if (it.kind == K_RING) tf *= 0.45f;
  it.tier = (uint8_t)clampi((int)floorf(tf + 0.5f), 0, TIERCAP[it.kind]);
  for (int a = 0; a < naff && a < 3; a++) {
    int st = r.i(NSTAT);
    bool dup = false;
    for (int b = 0; b < a; b++) if (it.aff[b] == st + 1) dup = true;
    if (dup) { a--; continue; }
    it.aff[a] = (uint8_t)(st + 1);
    it.val[a] = (int8_t)(1 + r.i(2 + it.tier / 2) + (it.rar >= R_EPIC ? 1 : 0));
  }
  return it;
}
// reroll an item's bonus stats (rarity affixes); keep = index of one affix to leave untouched, or -1
static void rerollAffixes(Rng& r, Item& it, int keep) {
  int naff = 0; for (int a = 0; a < 3; a++) if (it.aff[a]) naff = a + 1;
  for (int a = 0; a < naff; a++) {
    if (a == keep) continue;
    for (int tries = 0; tries < 50; tries++) {
      int st = r.i(NSTAT);
      bool dup = false;
      for (int b = 0; b < naff; b++) if (b != a && (b < a || b == keep) && it.aff[b] == st + 1) dup = true;
      if (dup) continue;
      it.aff[a] = (uint8_t)(st + 1);
      it.val[a] = (int8_t)(1 + r.i(2 + it.tier / 2) + (it.rar >= R_EPIC ? 1 : 0));
      break;
    }
  }
}
static Item makeStatPot(int stat) { Item it = {}; it.kind = K_STATPOT; it.sub = (uint8_t)stat; it.rar = R_RARE; return it; }
static Item makeEgg(Rng& r, int boost) { Item it = {}; it.kind = K_EGG; it.sub = (uint8_t)r.i(NPET); it.rar = (uint8_t)rollRarity(r, boost + 1); return it; }
static Item makeStarter(int kind, int sub) { Item it = {}; it.kind = (uint8_t)kind; it.sub = (uint8_t)sub; return it; }
static inline int itemBest(const Item& it) { return it.kind ? it.rar : -1; }
