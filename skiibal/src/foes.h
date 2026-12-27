// foes.h - the big cast: everybody past the first fourteen. The Christmas crew, the odd skiers, the animals, the contraptions and
// the bosses. This part is who they are (one table), and what the rest of the game asks about any enemy: is it a boss, does it
// soak up damage, does it stand on the snow. foeai.h is what they do, models_foe.h draws them. Included by game.h.
#pragma once

enum {
    F_ELF = E_WOLF + 1, F_DEER, F_GINGER, F_SANTA, F_KRAMPUS,
    F_PATROL, F_TANDEM, F_SHIELD, F_TEACH, F_PUPIL, F_BIATH, F_GUNSLED, F_TOWER, F_ROPER, F_JUMPER, F_GLIDER, F_LIFTER,
    F_EAGLE, F_MOLE, F_SNOWMAN, F_GOLEM, F_CLIMBER, F_GOAT, F_BEAR, F_CANNON, F_WORM, F_LIFTOP,
    F_MIRROR, F_BOB, F_CURLER, F_SKATER, F_DRUMMER, F_THIEF, F_FLAG, F_FAKER, F_SURFER, F_LUMBER, F_FISHER, F_OWNER, F_CATAPULT,
    F_BAT, F_OWL, F_MOOSE, F_WISP, F_SNAKE, F_DRONE, F_GONDOLA,
    F_TWIN, F_DRAGON, F_PLOW, F_CHAMP, F_FACE, F_END };
static const int F_FIRST = F_ELF, NFOE = F_END - F_FIRST;
// how they're built. SKI: a person on two feet, in the skier's body with other clothes on; without it they have a body of their own.
// TOUGH: wears a health bar down. METAL: sparks. DRY: comes apart without blood. FLY: nothing on the ground can touch it.
// SMALL: doesn't count towards the crowd. PART: only ever turns up with somebody else
enum { FB_SKI = 1, FB_BOSS = 2, FB_TOUGH = 4, FB_METAL = 8, FB_DRY = 16, FB_FLY = 32, FB_SMALL = 64, FB_PART = 128 };
// where they turn up. NIGHT after dark, LAKE when there's one coming, CAVE inside one, AVAL with an avalanche, LIFT needs the lift, XMAS the Christmas ones,
// CABIN and SHOT have their own way in, ICE also down in the hollow glacier, LATE only once the run is over time
enum { WH_ANY = 0, WH_NIGHT = 1, WH_LAKE = 2, WH_CAVE = 4, WH_AVAL = 8, WH_LIFT = 16, WH_XMAS = 32, WH_OWN = 64, WH_ICE = 128, WH_LATE = 256 };
struct FoeDef { const char* name; const char* hint; float hp, sc; int fl; float from; int where; vec3 jacket, pants, hat; };   // from: minutes into a run
static const FoeDef FOES[NFOE] = {
    { "ELVES", "SHOOT THE PRESENTS", 1, 0.74f, FB_SKI, 0.3f, WH_XMAS | WH_ICE, { 0.10f, 0.50f, 0.16f }, { 0.75f, 0.10f, 0.10f }, { 0.80f, 0.08f, 0.08f } },
    { "REINDEER", "THEY CHARGE", 1, 1, 0, 0.8f, WH_XMAS, { 0.40f, 0.27f, 0.17f }, { 0.78f, 0.70f, 0.60f }, { 0.75f, 0.62f, 0.45f } },
    { "GINGERBREAD MEN", "EAT THEM UP CLOSE", 1, 0.95f, FB_SKI | FB_DRY, 0.5f, WH_XMAS | WH_ICE, { 0.62f, 0.36f, 0.15f }, { 0.62f, 0.36f, 0.15f }, { 0.97f, 0.96f, 0.93f } },
    { "SANTA", "SHOOT THE SACK FOR AMMO", 1, 1.9f, FB_BOSS, 0, WH_XMAS, { 0.72f, 0.05f, 0.06f }, { 0.72f, 0.05f, 0.06f }, { 0.72f, 0.05f, 0.06f } },
    { "KRAMPUS", "JUMP THE CHAIN", 1, 2.1f, FB_SKI | FB_BOSS, 0, WH_XMAS | WH_ICE, { 0.17f, 0.12f, 0.10f }, { 0.13f, 0.09f, 0.08f }, { 0.55f, 0.10f, 0.08f } },
    { "SKI PATROL", "SHOOT THEM BEFORE THE REVIVE", 1, 1, FB_SKI, 2.0f, WH_ICE, { 0.85f, 0.08f, 0.08f }, { 0.12f, 0.12f, 0.14f }, { 0.95f, 0.95f, 0.95f } },
    { "TANDEM PAIR", "DROP ONE, THE OTHER PANICS", 1, 1, FB_SKI, 1.2f, WH_ICE, { 0.10f, 0.62f, 0.72f }, { 0.12f, 0.16f, 0.30f }, { 0.95f, 0.62f, 0.10f } },
    { "SHIELD SKIER", "SHOOT THE FEET", 1, 1.05f, FB_SKI, 2.6f, WH_ICE, { 0.36f, 0.30f, 0.24f }, { 0.22f, 0.20f, 0.20f }, { 0.55f, 0.42f, 0.20f } },
    { "SKI SCHOOL", "GET THE INSTRUCTOR FIRST", 1, 1.02f, FB_SKI, 1.5f, WH_ICE, { 0.90f, 0.10f, 0.12f }, { 0.10f, 0.10f, 0.12f }, { 0.95f, 0.95f, 0.95f } },
    { "BEGINNER", "", 1, 0.86f, FB_SKI | FB_SMALL | FB_PART, 0, WH_ICE, { 0.98f, 0.80f, 0.10f }, { 0.20f, 0.30f, 0.60f }, { 0.20f, 0.55f, 0.90f } },
    { "BIATHLETE", "FIVE SHOTS, LYING DOWN", 1, 1, FB_SKI, 3.0f, WH_ICE, { 0.12f, 0.30f, 0.75f }, { 0.12f, 0.30f, 0.75f }, { 0.95f, 0.95f, 0.97f } },
    { "SNOWBALL MACHINE GUN", "SHOOT THE ONES TOWING IT", 9, 1.2f, FB_TOUGH | FB_METAL, 4.0f, WH_ICE, { 0.34f, 0.38f, 0.24f }, { 0.20f, 0.20f, 0.20f }, { 0.30f, 0.32f, 0.20f } },
    { "TOWER", "", 1, 1, FB_SKI | FB_PART | FB_SMALL, 0, WH_ICE, { 0.34f, 0.38f, 0.24f }, { 0.24f, 0.26f, 0.18f }, { 0.30f, 0.32f, 0.20f } },
    { "CLOTHESLINERS", "JUMP THE ROPE", 1, 1, FB_SKI, 2.2f, WH_ICE, { 0.96f, 0.36f, 0.62f }, { 0.96f, 0.36f, 0.62f }, { 0.15f, 0.85f, 0.80f } },
    { "SKI JUMPER", "LOOK UP", 1, 1, FB_SKI | FB_FLY, 1.8f, WH_ANY, { 0.95f, 0.85f, 0.10f }, { 0.95f, 0.85f, 0.10f }, { 0.10f, 0.12f, 0.55f } },
    { "PARAGLIDER", "SHOOT THE CANOPY", 1, 1.6f, FB_FLY, 3.4f, WH_ANY, { 0.90f, 0.32f, 0.10f }, { 0.12f, 0.12f, 0.16f }, { 0.12f, 0.55f, 0.85f } },
    { "CHAIRLIFT GANG", "CUT THE CABLE", 3, 1.5f, FB_FLY | FB_TOUGH, 2.8f, WH_LIFT, { 0.30f, 0.18f, 0.42f }, { 0.12f, 0.12f, 0.14f }, { 0.92f, 0.78f, 0.12f } },
    { "EAGLE", "IT DROPS PEOPLE ON YOU", 2, 1.4f, FB_FLY, 3.8f, WH_ANY, { 0.30f, 0.20f, 0.13f }, { 0.94f, 0.93f, 0.90f }, { 0.96f, 0.72f, 0.12f } },
    { "SNOW MOLE", "MOVE OFF THE HUMP", 1, 1.1f, 0, 2.4f, WH_ANY, { 0.20f, 0.17f, 0.17f }, { 0.86f, 0.52f, 0.48f }, { 0.95f, 0.45f, 0.48f } },
    { "LIVING SNOWMEN", "THE HEAD IS A BOMB", 1, 1, FB_DRY, 1.0f, WH_ANY, { 0.98f, 0.99f, 1.0f }, { 0.08f, 0.08f, 0.10f }, { 0.75f, 0.12f, 0.12f } },
    { "ICE GOLEM", "THE PIECES KEEP COMING", 14, 1.7f, FB_TOUGH | FB_DRY, 5.0f, WH_ICE, { 0.55f, 0.80f, 0.95f }, { 0.36f, 0.62f, 0.82f }, { 0.75f, 0.95f, 1.2f } },
    { "FROZEN MOUNTAINEERS", "JUMP TO SHAKE THEM OFF", 1, 1, FB_SKI, 2.8f, WH_ICE, { 0.42f, 0.40f, 0.33f }, { 0.34f, 0.30f, 0.25f }, { 0.50f, 0.42f, 0.32f } },
    { "MOUNTAIN GOATS", "THEY SHOVE YOU OFF YOUR LINE", 1, 1, 0, 1.6f, WH_ANY, { 0.86f, 0.83f, 0.76f }, { 0.95f, 0.93f, 0.88f }, { 0.28f, 0.24f, 0.20f } },
    { "BEAR", "DON'T SHOOT NEAR IT", 24, 1.5f, FB_TOUGH, 4.4f, WH_ANY, { 0.27f, 0.17f, 0.10f }, { 0.42f, 0.29f, 0.18f }, { 0.12f, 0.09f, 0.07f } },
    { "RUNAWAY SNOW CANNON", "IT BLOWS UP NICELY", 9, 1.5f, FB_TOUGH | FB_METAL, 3.2f, WH_ANY, { 0.95f, 0.72f, 0.08f }, { 0.16f, 0.16f, 0.18f }, { 0.50f, 0.52f, 0.56f } },
    { "THE AVALANCHE WORM", "KEEP OFF THE CRACKS", 1, 2.4f, FB_BOSS | FB_FLY, 0, WH_ANY, { 0.80f, 0.86f, 0.93f }, { 0.55f, 0.42f, 0.48f }, { 0.60f, 0.10f, 0.14f } },
    { "THE LIFT OPERATOR", "SHOOT OUT THE LEGS", 1, 2.6f, FB_BOSS | FB_METAL | FB_FLY, 0, WH_ANY, { 0.80f, 0.14f, 0.10f }, { 0.45f, 0.47f, 0.52f }, { 0.95f, 0.75f, 0.10f } },
    { "MIRROR SKIER", "STEER IT INTO A TREE", 1, 1, FB_SKI | FB_DRY, 4.2f, WH_ANY, { 0.62f, 0.68f, 0.78f }, { 0.55f, 0.60f, 0.70f }, { 0.75f, 0.82f, 0.95f } },
    { "BOBSLEIGH TEAM", "EVERY HEAD SLOWS IT DOWN", 4, 1.4f, FB_TOUGH, 3.6f, WH_ICE, { 0.10f, 0.45f, 0.30f }, { 0.95f, 0.80f, 0.12f }, { 0.95f, 0.95f, 0.97f } },
    { "CURLERS", "SHOOT THE STONES BACK", 1, 1, FB_SKI, 2.0f, WH_ICE, { 0.78f, 0.10f, 0.12f }, { 0.12f, 0.12f, 0.14f }, { 0.95f, 0.95f, 0.95f } },
    { "FIGURE SKATER", "SHOOT BETWEEN THE SPINS", 1, 1, FB_SKI, 0.5f, WH_LAKE, { 0.70f, 0.20f, 0.80f }, { 0.85f, 0.70f, 0.60f }, { 0.96f, 0.80f, 0.30f } },
    { "DRUMMER", "EVERYBODY THROWS FASTER", 1, 1, FB_SKI, 3.0f, WH_ICE, { 0.72f, 0.10f, 0.14f }, { 0.94f, 0.94f, 0.92f }, { 0.08f, 0.08f, 0.10f } },
    { "THIEF", "CHASE YOUR GUN", 1, 1, FB_SKI, 4.0f, WH_ICE, { 0.10f, 0.10f, 0.12f }, { 0.10f, 0.10f, 0.12f }, { 0.10f, 0.10f, 0.12f } },
    { "FLAG BEARER", "SKI THROUGH THE FLAGS", 1, 1, FB_SKI, 4.6f, WH_ICE, { 0.95f, 0.95f, 0.95f }, { 0.55f, 0.10f, 0.55f }, { 0.55f, 0.10f, 0.55f } },
    { "FAKE GATE CREW", "WRONG COLOR, WRONG GATE", 1, 1, FB_SKI, 3.4f, WH_ANY, { 0.55f, 0.56f, 0.60f }, { 0.30f, 0.30f, 0.34f }, { 0.95f, 0.45f, 0.75f } },
    { "AVALANCHE SURFER", "", 1, 1, FB_SKI | FB_FLY, 0, WH_AVAL, { 0.10f, 0.75f, 0.70f }, { 0.95f, 0.50f, 0.15f }, { 0.92f, 0.82f, 0.45f } },
    { "LUMBERJACKS", "TIMBER", 1, 1.12f, FB_SKI, 1.4f, WH_ANY, { 0.75f, 0.10f, 0.08f }, { 0.20f, 0.26f, 0.42f }, { 0.25f, 0.20f, 0.16f } },
    { "ICE FISHER", "SHOOT THE LINE", 1, 1, FB_SKI, 0.5f, WH_LAKE, { 0.24f, 0.34f, 0.26f }, { 0.28f, 0.24f, 0.18f }, { 0.55f, 0.32f, 0.14f } },
    { "ANGRY CABIN OWNER", "YOU WOKE SOMEBODY", 1, 1.05f, FB_SKI, 0, WH_OWN, { 0.52f, 0.20f, 0.22f }, { 0.70f, 0.68f, 0.62f }, { 0.52f, 0.20f, 0.22f } },
    { "SNOWBALL CATAPULT", "IT ONLY GETS BIGGER", 10, 1.7f, FB_TOUGH, 4.8f, WH_ANY, { 0.45f, 0.30f, 0.17f }, { 0.24f, 0.22f, 0.20f }, { 0.55f, 0.12f, 0.10f } },
    { "BATS", "", 1, 0.6f, FB_FLY | FB_SMALL, 0, WH_OWN | WH_ICE, { 0.16f, 0.12f, 0.13f }, { 0.30f, 0.17f, 0.18f }, { 0.9f, 0.3f, 0.15f } },
    { "OWL", "IT WANTS YOUR LAMP", 1, 0.9f, FB_FLY, 0.5f, WH_NIGHT, { 0.86f, 0.84f, 0.80f }, { 0.52f, 0.44f, 0.36f }, { 0.98f, 0.76f, 0.10f } },
    { "MOOSE", "HOLD JUMP TO DUCK UNDER", 20, 1.8f, FB_TOUGH, 1.0f, WH_ANY, { 0.24f, 0.15f, 0.10f }, { 0.52f, 0.44f, 0.36f }, { 0.66f, 0.54f, 0.38f } },
    { "FROST WISPS", "DON'T TOUCH THE LIGHTS", 1, 0.6f, FB_FLY | FB_DRY | FB_SMALL, 0.8f, WH_NIGHT | WH_ICE, { 0.35f, 0.80f, 1.6f }, { 0.6f, 1.2f, 1.8f }, { 1, 1, 1 } },
    { "SNOW SNAKE", "GRIND IT WHILE IT SLEEPS", 12, 1.4f, FB_TOUGH, 3.8f, WH_ANY, { 0.86f, 0.90f, 0.95f }, { 0.35f, 0.50f, 0.68f }, { 0.85f, 0.12f, 0.12f } },
    { "DRONE SWARM", "SHOOT A HOLE IN THE WALL", 1, 0.55f, FB_FLY | FB_DRY | FB_METAL | FB_SMALL, 5.0f, WH_ANY, { 0.20f, 0.21f, 0.24f }, { 0.45f, 0.47f, 0.52f }, { 2.4f, 0.3f, 0.15f } },
    { "ROGUE GONDOLA", "MIND THE PASSENGERS", 18, 1.9f, FB_TOUGH | FB_METAL, 5.5f, WH_ANY, { 0.86f, 0.16f, 0.12f }, { 0.94f, 0.94f, 0.92f }, { 0.95f, 0.75f, 0.12f } },
    { "THE TWIN SLALOMERS", "SHOOT THE GLOWING ONE", 1, 1.35f, FB_SKI | FB_BOSS, 0, WH_ICE, { 0.95f, 0.95f, 0.98f }, { 0.12f, 0.12f, 0.16f }, { 1.0f, 0.72f, 0.18f } },
    { "THE ICE DRAGON", "SHOOT THE WINGS", 1, 2.6f, FB_BOSS | FB_FLY, 0, WH_ANY, { 0.42f, 0.66f, 0.84f }, { 0.82f, 0.92f, 0.98f }, { 0.20f, 0.34f, 0.52f } },
    { "THE SNOWPLOW KING", "LAND ON THE BACK", 1, 2.6f, FB_BOSS | FB_METAL, 0, WH_ANY, { 0.95f, 0.45f, 0.05f }, { 0.14f, 0.14f, 0.16f }, { 1.0f, 0.78f, 0.15f } },
    { "THE OLD CHAMPION", "ONLY TRICKS CAN BEAT HIM", 1, 1.15f, FB_SKI | FB_BOSS, 0, WH_ANY, { 0.55f, 0.75f, 1.0f }, { 0.45f, 0.62f, 0.9f }, { 0.8f, 0.92f, 1.0f } },
    { "THE MOUNTAIN ITSELF", "GO IN. SHOOT THE EYES", 1, 5.0f, FB_BOSS | FB_FLY, 0, WH_LATE, { 0.42f, 0.43f, 0.47f }, { 0.90f, 0.93f, 0.97f }, { 2.6f, 0.5f, 0.1f } } };

static inline bool isFoe(int t) { return t >= F_FIRST; }
static inline const FoeDef& foeOf(int t) { return FOES[t - F_FIRST]; }
static inline bool foeIs(int t, int fl) { return isFoe(t) && (foeOf(t).fl & fl) != 0; }
static inline bool isBoss(int t) { return t == E_YETI || t == E_KING || foeIs(t, FB_BOSS); }
static inline bool isRare(int t) { return t >= E_SLED && t <= E_WOLF; }            // rare.h: snowmobile, helicopter, piste basher, snow leopard, wolves
static inline bool isMach(int t) { return t >= E_SLED && t <= E_GROOM; }
static inline bool isMetal(int t) { return isMach(t) || foeIs(t, FB_METAL); }       // sparks, not blood
static inline bool isBeast(int t) { return t == E_CAT || t == E_WOLF; }
static inline bool ownBody(int t) { return isRare(t) || (isFoe(t) && !foeIs(t, FB_SKI)); }   // not a person on two feet
static inline bool offGround(int t) { return t == E_HELI || foeIs(t, FB_FLY); }     // nothing that happens on the snow gets it
static inline bool tough(int t) { return isBoss(t) || isMach(t) || foeIs(t, FB_TOUGH); }   // wears a health bar down instead of dying to one good hit
static inline bool runsOn(int t) { return t == E_YETI || t == F_KRAMPUS; }          // on feet, not skis
static inline bool standsBy(int t) { return t == E_BLOCKER || t == E_SNIPER || t == F_FISHER || t == F_OWNER || t == F_LUMBER; }
static inline bool boardsOn(int t) { return t == E_BOARD || t == F_SURFER; }
static inline bool crowds(int t) { return !isRare(t) && t != E_RIVAL && !isBoss(t) && !foeIs(t, FB_SMALL); }   // counts towards how many are about
static const char* rareName(int t) { return isFoe(t) ? foeOf(t).name : t == E_SLED ? "SNOWMOBILE" : t == E_HELI ? "HELICOPTER" : t == E_GROOM ? "PISTE BASHER" : t == E_CAT ? "SNOW LEOPARD" : "WOLF PACK"; }
static inline float enScale(int t) { return isFoe(t) ? foeOf(t).sc : t == E_SLED ? 1.15f : t == E_HELI || t == E_GROOM ? 2.0f : t == E_CAT ? 0.8f : t == E_WOLF ? 0.7f :t == E_LOBBER ? 1.25f : t == E_BLOCKER ? 1.3f : t == E_YETI ? 2.7f : t == E_KING ? 2.2f : 1.0f; }
static const char* bossName(int t) { return isFoe(t) ? foeOf(t).name : t == E_YETI ? "THE YETI" : "THE MOUNTAIN KING"; }
static const char* bossTitle(const Enemy& e) { static char b[64]; if (!e.elite) return bossName(e.type); const char* n = bossName(e.type); snprintf(b, sizeof b, "THE ELITE %s", strncmp(n, "THE ", 4) ? n : n + 4); return b; }

// ---------------------------------------------------------------- things they leave lying (or rolling) about
enum { PR_PRESENT, PR_STONE, PR_FLAG, PR_GATE, PR_GIANT, PR_HEAD, PR_CHUNK, PR_HOLE, PR_COAL, PR_WALL, PR_ICE };
struct Prop { int kind; vec3 p, v; float r, t, life; u32 owner; float a; int n; bool hit; };   // t: age. life: when it's gone (or goes off). a: which way it points, or how far it has rolled
static std::vector<Prop> PROPS;
static bool propShootable(int k) { return k != PR_HOLE && k != PR_COAL && k != PR_WALL && k != PR_ICE; }
static float propR(const Prop& p) { return p.kind == PR_FLAG || p.kind == PR_GATE ? 0.9f : p.kind == PR_PRESENT ? 0.40f : p.r + 0.12f; }
static vec3 propMid(const Prop& p) { return p.p + V(0, p.kind == PR_FLAG || p.kind == PR_GATE ? 1.3f : p.kind == PR_PRESENT ? 0.28f : p.r, 0); }

// ---------------------------------------------------------------- what they're doing to you
static float g_gunIce = 0, g_lampOut = 0, g_foeFog = 0, g_drum = 0; static int g_stolen = -1, g_clings = 0;   // seconds your gun is frozen, seconds your lamp is out, how white it is, a drum near by (0..1); the gun somebody ran off with
static float g_dark = 0;                                                              // how much it is night (daynight.h keeps it): some only come out after dark
static u64 g_foeSeen = 0;                                                            // the ones you've met, ever: they only introduce themselves once
static struct DeadMan { int type; float t; } g_deadMan = { -1, 0 };                    // the last skier you dropped: the patrol can still bring him back
static struct FoeTest { int kind, st; } g_foeTest = { -1, 0 };                         // (the self-test's portraits hold everybody still)
