// game.h - rope physics, five weapons, enemies and their bosses, upgrades and score.
#pragma once
#include "audio.h"
#include "models.h"
#include "perks.h"

// ------------------------------------------------------------------ upgrades. Cost grows by `grow` each level.
enum Up { U_JUMP, U_RATE, U_DMG, U_MOVE, U_ROPE, U_WIRE, U_HP, U_PET, U_DASH, U_SPLIT, U_BOUNCE, U_THROW, U_COUNT };
struct UpDef {
    const char* name;
    const char* what;
    int cost;
    float grow;
    int max;
};
static const UpDef UPS[U_COUNT] = {
    // priced to run out around the last stage, not the third
    { "air jump", "+1 jump in mid-air", 900, 3.0f, 3 },
    { "fire rate", "+18% speed, bigger magazine", 700, 1.58f, 10 },
    { "damage", "+25% with every weapon", 700, 1.5f, 12 },
    { "move speed", "+12% run, air and swing speed", 500, 1.75f, 6 },
    { "rope", "+16 m of line, reels 30% faster", 700, 2.0f, 4 },
    { "live wire", "your rope burns what it touches", 1200, 2.1f, 4 },
    { "health", "+25 health, 5% less damage taken", 700, 1.62f, 10 },
    { "sidekick", "a tame gnat that shoots for you", 1500, 2.6f, 3 },
    { "air dash", "shift to dash, recharges faster", 1500, 2.5f, 3 },
    { "burst rounds", "shots splash, blasts hit wider", 2000, 2.3f, 4 },
    { "ricochet", "shots jump to the next enemy", 1500, 2.3f, 4 },
    { "slingshot", "let go of a hooked enemy to hurl it", 1000, 2.3f, 3 },
};

// One weapon a run. The revolver is yours from the start, the others hang in the tree (perks.h).
enum Weapon { W_REVOLVER, W_RIFLE, W_SHIELD, W_MISSILE, W_SHOTGUN, W_COUNT };
static const int WPERK[W_COUNT] = { -1, P_RIFLE, P_SHIELD, P_MISSILE, P_SHOTGUN };
static const char* WNAME[W_COUNT] = { "revolver", "rifle", "shield", "missiles", "shotgun" };
// Ordinary enemies come in the order the levels introduce them. Each has a boss version that ends its level; the bell's is the keeper.
enum EType {
    E_GNAT,
    E_WASP,
    E_SOWER,
    E_LANCER,
    E_SHEPHERD,
    E_HIVE,
    E_SHEARS,
    E_BELL,
    E_MOTHER,
    E_HORNET,
    E_GARDENER,
    E_FURNACE,
    E_KING,
    E_QUEEN,
    E_TAILOR,
    E_KEEPER,
    E_TWIN,
    E_STORM,
    E_SWARM,
    E_MAW,
    E_DRONE,
    E_MINE,
    E_CAR,
    E_THIEF,
    E_TYPES
};
static const int REGULAR = 8, SECRETS = 4;
struct EDef {
    const char* name;
    int mesh;
    float hp, rad, scale;
    int score;
    float dmg;
    bool big, upright;
    const char* tip;
    int base;
    bool boss;
    float tr, tg, tb;
};
static const EDef EDEF[E_TYPES] = {
    { "gnat", M_GNAT, 34, .85f, 1.15f, 100, 7, false, false, "gnat: hovers and shoots", E_GNAT, false, 1, 1, 1 },
    { "wasp", M_WASP, 22, .70f, 1.20f, 80, 12, false, false, "wasp: flies into you and bursts", E_WASP, false, 1, 1, 1 },
    { "sower", M_SOWER, 75, .95f, 1.25f, 200, 0, false, false, "sower: leaves mines in your way", E_SOWER, false, 1, 1, 1 },
    { "lancer", M_LANCER, 60, .90f, 1.30f, 160, 20, false, false, "lancer: watch for the beam, then move", E_LANCER, false, 1, 1,
      1 },
    { "shepherd", M_SHEPHERD, 80, 1.1f, 1.25f, 260, 0, false, false, "shepherd: shields the others. kill it first", E_SHEPHERD,
      false, 1, 1, 1 },
    { "hive", M_HIVE, 190, 1.5f, 1.45f, 350, 0, true, true, "hive: lets out wasps until it dies", E_HIVE, false, 1, 1, 1 },
    { "shears", M_SHEARS, 30, .80f, 1.10f, 140, 0, false, false, "shears: cuts your rope", E_SHEARS, false, 1, 1, 1 },
    { "bell", M_BELL, 260, 1.7f, 1.50f, 450, 11, true, true, "bell: slow, tough, fires in rings", E_BELL, false, 1, 1, 1 },
    { "the gnat mother", M_MOTHER, 550, 2.9f, 3.4f, 2500, 8, true, false, "after her ring she is open. go over it or under it",
      E_GNAT, true, 1.3f, 1.2f, 1.1f },
    { "the hornet", M_HORNET, 800, 2.3f, 3.2f, 2500, 28, true, false, "make it dive into a wall, then hit it", E_WASP, true, 1.3f,
      1.2f, 1.1f },
    { "the gardener", M_GARDENER, 900, 2.9f, 3.1f, 3000, 0, true, false, "armoured. shoot its mines when it is among them",
      E_SOWER, true, 1.2f, 1.3f, 1.1f },
    { "the furnace", M_FURNACE, 850, 2.6f, 3.1f, 3500, 26, true, false, "the beam goes round. go over it or under it", E_LANCER,
      true, 1.3f, 1.1f, 1.0f },
    { "the shepherd king", M_KING, 950, 3.0f, 3.3f, 3500, 10, true, false, "kill all four guards and it is open", E_SHEPHERD,
      true, 1.2f, 1.2f, 1.3f },
    { "the queen", M_QUEEN, 850, 4.0f, 3.2f, 4000, 10, true, true, "she opens only to let them out. hit her then", E_HIVE, true,
      1.3f, 1.1f, 1.2f },
    { "the tailor", M_TAILOR, 1050, 2.4f, 3.1f, 4000, 22, true, false, "it cuts ropes. dodge its dash and it is open", E_SHEARS,
      true, 1.2f, 1.2f, 1.2f },
    { "the keeper", M_KEEPER, 1300, 5.4f, 5.6f, 12000, 15, true, true, "open just after it rings. clear the ring", E_KEEPER, true,
      1, 1, 1 },
    { "the twins", M_TWIN, 900, 2.6f, 2.7f, 8000, 12, true, true, "kill both within 8 s. stay off the line between", E_TWIN, true,
      1, 1, 1 },
    { "the storm", M_STORM, 2300, 4.6f, 4.6f, 12000, 10, true, true, "wait for the eye to open", E_STORM, true, 1, 1, 1 },
    { "the swarm", M_SWARM, 1900, 3.6f, 3.6f, 12000, 10, true, true, "under four drones and the heart is open", E_SWARM, true, 1,
      1, 1 },
    { "the maw", M_MAW, 2500, 6.0f, 6.0f, 15000, 44, true, false, "open while it breathes in. don't get eaten", E_MAW, true, 1, 1,
      1 },
    { "drone", M_GNAT, 30, .60f, .75f, 40, 5, false, false, "", E_DRONE, false, 1.6f, .7f, 1.7f },
    { "mine", M_MINE, 6, .75f, 1.00f, 10, 16, false, true, "", E_MINE, false, 1, 1, 1 },
    { "car", M_CAR, 40, 1.9f, 1.25f, 200, 18, false, false, "", E_CAR, false, 1, 1, 1 },
    { "thief", M_WASP, 240, 1.1f, 1.9f, 1500, 0, true, false, "the thief: it only runs. bring it down before it's gone", E_THIEF,
      false, 2.4f, 1.6f, .5f },
};

// ------------------------------------------------------------------ levels. Each is a district (THEMES in land.h) that brings in one new enemy
// Every stage is a short script of acts, and no two scripts are alike. Threat goes up after each act and carries on from one stage
// to the next.
static const int LEVELS = 8, ENDLESS = 8, SECRET = 9, STEP_SECS = 60;
// HUNT: stay alive while they come. RACE: fly through the rings. CHASE: catch the thief. BEACON: stay close to it until it burns.
// BOSS: this stage's. DUO: this stage's with the last one's.
enum ActKind { A_HUNT, A_RACE, A_CHASE, A_BEACON, A_BOSS, A_DUO };
// Things the city does to everybody in it. EV_ANY: one of them, picked by the world's seed.
enum Event { EV_NONE, EV_METEOR, EV_TRAFFIC, EV_GALE, EV_DARK, EV_COUNT, EV_ANY = EV_COUNT };
static const char* EVNAME[EV_COUNT] = { "", "meteor shower", "rush hour", "gale", "blackout" };
static const char* EVTIP[EV_COUNT] = { "", "leave the marks. they hurt enemies too", "dodge it, shoot it, or hook a ride",
                                       "hang on to something", "only they still glow" };
struct ActDef {
    int kind, ev;
    float secs;
};
static const int MAX_ACTS = 5, RINGS = 8;
struct StageDef {
    int n;
    ActDef a[MAX_ACTS];
};
static const StageDef STAGES[LEVELS] = {
    { 3, { { A_HUNT, EV_NONE, 40 }, { A_RACE, EV_NONE, 55 }, { A_BOSS, EV_NONE, 0 } } },
    { 3, { { A_HUNT, EV_NONE, 25 }, { A_HUNT, EV_TRAFFIC, 45 }, { A_BOSS, EV_NONE, 0 } } },
    { 3, { { A_CHASE, EV_NONE, 45 }, { A_HUNT, EV_METEOR, 45 }, { A_BOSS, EV_NONE, 0 } } },
    { 4, { { A_HUNT, EV_NONE, 20 }, { A_BEACON, EV_NONE, 25 }, { A_BOSS, EV_NONE, 0 }, { A_HUNT, EV_ANY, 35 } } },
    { 4, { { A_HUNT, EV_NONE, 25 }, { A_BOSS, EV_NONE, 0 }, { A_HUNT, EV_TRAFFIC, 40 }, { A_RACE, EV_NONE, 50 } } },
    { 4, { { A_HUNT, EV_GALE, 45 }, { A_CHASE, EV_NONE, 45 }, { A_BEACON, EV_ANY, 25 }, { A_BOSS, EV_NONE, 0 } } },
    { 3, { { A_HUNT, EV_DARK, 45 }, { A_RACE, EV_DARK, 50 }, { A_DUO, EV_NONE, 0 } } },
    { 4, { { A_HUNT, EV_METEOR, 40 }, { A_BEACON, EV_GALE, 25 }, { A_HUNT, EV_ANY, 40 }, { A_DUO, EV_NONE, 0 } } },
};
static const float BEACON_R = 32, PURSE_K = 1.35f; // PURSE_K: stages are short, so what you can spend comes in faster than score
struct LevelDef {
    int threat, purse;
};
static const LevelDef LV[10] = {
    // purse: what you get to spend if you practise this level on its own
    { 1, 0 },       { 5, 25000 },   { 9, 65000 },   { 13, 150000 }, { 17, 250000 },
    { 21, 370000 }, { 25, 510000 }, { 29, 680000 }, { 1, 0 }, // endless: one map, starting from nothing
    { 32, 850000 }, // the hollow, where the secret bosses wait: as hard as the end of the campaign
};
enum RunKind { RUN_CAMPAIGN, RUN_PRACTICE, RUN_ENDLESS, RUN_SECRET };

struct Enemy {
    int type, id;
    vec3 pos, vel, face;
    float hp, maxHp, fire, charge, flash, age, blind, seed, warp, ramT;
    bool elite, dead, minion, shield;
    vec3 aim;
    int burst;
    int mode, link;
    float modeT, open, aux;
    bool revived;
    float flung;
    int dashed;
}; // revived: called back by its twin, so it has already been paid for. flung: hurled off the end of your rope for this much longer. dashed: the last dash that hit it
struct Meteor {
    vec3 from, at, n;
    float t, dur;
}; // comes up out of the clouds and lands at `at` when t reaches dur
struct Bolt {
    vec3 p, v;
    float life, dmg, size, home;
};
struct Wave {
    vec3 c, n, col;
    float r, sp, maxR, band, dmg;
    bool hit;
}; // a ring that grows from a boss; it hurts only near its own plane
struct Missile {
    vec3 p, v;
    int target;
    float age, puff, k;
}; // k: how much harder than usual it hits
struct Orb {
    vec3 p, v;
    float age;
    int hp;
};
struct Trail {
    vec3 a, b;
    float age, life;
    int kind;
}; // 0 your tracer, 1 lancer beam, 2 heavy round, 3 pellet
struct Part {
    vec3 p, v;
    float age, life, size, grow, grav;
    vec3 col;
    float a, add;
};
struct Pop {
    char s[40];
    float age;
    vec3 col;
    int big;
};
struct Glow {
    vec3 p;
    float age, life, size;
    vec3 col;
};

// Tricks: things done in the air that chain together. Touch the ground or get hit and the chain is over.
enum Trick { T_WALL, T_SLING, T_AIRKILL, T_SWINGKILL, T_MULTI, T_ROCKET, T_CLOSE, T_WRAP, T_COUNT };
static const char* TNAME[T_COUNT] = { "wall jump",  "slingshot",   "air kill",   "swing kill",
                                      "multi kill", "rocket jump", "close call", "round the corner" };
static const int TPTS[T_COUNT] = {
    20, 15, 10, 10, 40, 30, 60, 10
}; // score only: tricks never pay into what you can spend, so the upgrade pace stays as it was

struct Cmd {
    float fwd, side, yaw, pitch;
    bool jump, jumpHit, fire, fireHit, hook, dash, slide, reload;
    bool hookAimSet;
    vec3 hookAim;
};

struct Player {
    vec3 pos, vel;
    float yaw, pitch, hp;
    bool ground;
    float groundT, airT, wallT;
    vec3 wallN;
    int jumps;
    float dashCd, dashT;
    float nextFire, reloadT, kick, hurtT, shake, landDip, step;
    int ammo, missiles, weapon;
    float lungeCd, guard, blockFx, stam, breakT;
    bool hooked, flying;
    vec3 anchor;
    float rope, hookT, hookDist, hookCd, hookHeld;
    int hookEnemy;
    vec3 hookN;
    bool reeling;
    float coyote, jumpBuf, fireFx, mantleT, invuln, fireBuf;
    vec3 wraps[8], wrapN[8];
    int nWrap; // where the line bends round a corner: wraps[0] is the hook itself, p.anchor the bend nearest you
};

struct Game {
    Land land;
    Audio* au;
    Player p;
    std::vector<Enemy> en;
    std::vector<Bolt> bolts;
    std::vector<Wave> waves;
    vec3 pAcc, pLastVel;
    std::vector<Orb> orbs;
    std::vector<Missile> rockets;
    int lock;
    std::vector<Trail> trails;
    std::vector<Part> parts;
    std::vector<Pop> pops;
    std::vector<Glow> glows;
    int up[U_COUNT];
    long long score, purse, spent;
    float now, flow, bestFlow, spawnT, threatT;
    int threat, kills, killBy[E_TYPES], nextId, shots, hits, falls;
    bool running, dead;
    float lived, deadT, dmgIn;
    vec3 hurtFrom;
    char deathBy[24];
    int level, startLevel, threatBase;
    bool gate, cleared, bossOut;
    vec3 gatePos;
    float levelT, banner;
    long long bonus;
    u32 runSeed;
    bool seen[E_TYPES];
    float airTotal, dist, topSpeed, hitMark, killMark, threatFlash;
    bool worldDirty;
    bool aimOk;
    vec3 aimPt;
    bool canBuy;
    int wardens;
    int tipQ[4], tipN;
    float tipT;
    std::vector<Meteor> meteors;
    int act, ev, ringN, thief, evLast, petN; // act: where we are in the stage's script. ev: what the city is doing right now
    bool actOn;
    float actT, evT, evNext, dark, gust, windT, charge, wireT, petFire[3]; // charge: how far the beacon is lit
    vec3 ringPos, ringNext, ringDir, beaconPos, windDir, windOff, petPos[3];
    int run, secret, intro, introSpawns, bossSeq, secretMask, secretShown, steps, bossesAlive, bossTip;
    float bossTipT; // secretMask: which secret bosses you have beaten (they join endless)
    float stall;
    bool bossDue; // stall: how long threat has been held still by a boss or an open gate. bossDue: endless owes you a boss
    int chain, chainBest, lastTrick, trickShow, wrapsMade, unwraps, tricks; // chain: tricks in a row
    float chainT, trickT, lastKillT, slowT;                                 // slowT: the slow moment after a boss falls
    long long chainPts, trickPts;
    int trickBy[T_COUNT];
    int perk[P_COUNT];             // the tree as it was when this run began. all zero: a run that starts everybody level
    int crowns, crownsNew, bossSeen; // crowns: found this run. crownsNew: not written down yet. bossSeen: who has ever paid you
    u32 paid;                      // what has already paid in this campaign, so that going back to a gate can't make it pay twice
    int gift2, gift;                      // the upgrades the last gate gave you, or -1
    float spiteAt, hurtAt;         // when you last hit back, and when you last got hurt
    int dashN;                     // which dash this is, so that each one hits each enemy once

    Game() {
        au = 0;
        memset(perk, 0, sizeof perk);
        crowns = crownsNew = bossSeen = 0;
        paid = 0;
        gift = gift2 = -1;
        spiteAt = hurtAt = -9;
        dashN = 0;
        memset((void*)&p, 0, sizeof p);
        memset(up, 0, sizeof up);
        score = purse = spent = 0;
        now = 0;
        running = dead = false;
        worldDirty = false;
        threat = 1;
        flow = 0;
        aimOk = false;
        hitMark = killMark = threatFlash = 0;
        canBuy = false;
        nextId = 1;
        level = startLevel = 0;
        runSeed = 0;
        run = RUN_CAMPAIGN;
        secret = intro = introSpawns = bossSeq = secretMask = secretShown = steps = bossesAlive = 0;
        memset(seen, 0, sizeof seen);
        gate = cleared = false;
        tipN = 0;
        tipT = 0;
        stall = 0;
        bossDue = false;
        chain = chainBest = tricks = wrapsMade = unwraps = 0;
        lastTrick = trickShow = -1;
        chainT = trickT = slowT = 0;
        lastKillT = -9;
        chainPts = 0;
        petN = 0;
        clearActs();
    }
    void clearActs() {
        act = ringN = 0;
        ev = evLast = EV_NONE;
        thief = -1;
        actOn = false;
        actT = evT = evNext = dark = gust = windT = charge = wireT = 0;
        ringPos = ringNext = ringDir = beaconPos = windDir = windOff = V(0, 0, 0);
        meteors.clear();
    }
    vec3 eye() const { return p.pos + V(0, 1.62f, 0); }
    vec3 mid() const { return p.pos + V(0, 1.0f, 0); }
    vec3 look() const { return dirFrom(p.yaw, p.pitch); }
    vec3 right() const { return V(cosf(p.yaw), 0, sinf(p.yaw)); }
    // Endless takes the caps off. Past the normal limit, whatever would break the physics grows ever more slowly; the rest just grows.
    float soft(int u) const {
        int n = up[u], m = UPS[u].max;
        return n <= m ? (float)n : m + 1.5f * logf(1 + (n - m) / 1.5f);
    }
    float maxHp() const { return 100.0f + 25 * up[U_HP] + 10 * perk[P_SKIN]; }
    int pockets(int n) const { return perk[P_MAG] ? n + (n + 1) / 3 : n; }
    int magSize() const {
        return pockets(p.weapon == W_REVOLVER ? 6 + up[U_RATE] / 2 : p.weapon == W_SHOTGUN ? 5 + up[U_RATE] / 2 : 30 + 5 * up[U_RATE]);
    }
    // Nobody clicks faster than about six times a second. Past that, fire rate makes each revolver round hit harder instead.
    float revRaw() const { return .26f / (1 + .18f * soft(U_RATE)); }
    float revGap() const { return tmax(1 / 6.0f, revRaw()); }
    float revDmg() const { return dmg() * 3.3f * revGap() / revRaw(); }
    // The shield has no trigger or magazine, so those upgrades do something else for it.
    float lungeTime() const { return tmax(.30f, 1.5f * 7.5f / rateRaw()) * (perk[P_QUICK] ? .75f : 1); }
    float guardK() const { return (1 + .15f * soft(U_RATE)) * 110 * eDmg() * (perk[P_MAG] ? 1.33f : 1); }
    const char* upName(int u) const {
        if (p.weapon == W_SHIELD) {
            if (u == U_RATE) return "shield arm";
            if (u == U_SPLIT) return "shockwave";
            if (u == U_BOUNCE) return "arc";
        }
        return UPS[u].name;
    }
    const char* upWhat(int u) const {
        if (p.weapon == W_SHIELD) {
            if (u == U_RATE) return "harder rams, a tougher guard";
            if (u == U_SPLIT) return "rams hit everything close by";
            if (u == U_BOUNCE) return "rams jump to the next enemy";
        }
        if (p.weapon == W_MISSILE && u == U_BOUNCE) return "blasts jump to the next enemy";
        return UPS[u].what;
    }
    float pumpGap() const { return tmax(.18f, .78f / (1 + .15f * soft(U_RATE))); }
    int rack() const { return pockets(4 + up[U_RATE] / 2); }
    float rateRaw() const { return 7.5f * (1 + .18f * up[U_RATE]); }
    float rate() const { return tmin(rateRaw(), 30.0f); }
    float dmg() const { return 12 * (1 + .25f * up[U_DMG]) * rateRaw() / rate(); }
    float moveK() const { return (1 + .12f * soft(U_MOVE)) * (perk[P_RUSH] && p.hp < maxHp() / 3 ? 1.2f : 1); }
    float reach() const { return tmin(84.0f + 16 * soft(U_ROPE) + 20 * perk[P_LONG], 200.0f); }
    float reelK() const { return 1 + .30f * soft(U_ROPE) + .25f * perk[P_WINCH]; }
    float reloadTime() const { return 1.25f / (1 + .075f * soft(U_RATE)); }
    float dashTime() const {
        return .45f + 1.75f * powf(.72f, up[U_DASH] - 1.0f);
    } // never shorter than twice the time a dash protects you
    float armor() const { return powf(.95f, (float)up[U_HP]); }
    bool uncapped() const { return run == RUN_ENDLESS; }
    static bool isBoss(int t) { return EDEF[t].boss; }
    float mult() const { return 1 + floorf(flow * 4) / 4; }
    float flowTop() const { return perk[P_HIGH] ? 7.0f : 5.0f; }
    void addFlow(float f) { flow = tmin(flowTop(), flow + f * (1 + .2f * perk[P_TAIL])); }
    int cost(int u) const { return (int)(costAt(u, up[u]) * (1 - .08 * perk[P_HAGGLE]) / 10 + .5) * 10; }
    static int costAt(int u, int n) {
        int m = UPS[u].max;
        double c = UPS[u].cost * pow((double)UPS[u].grow, tmin(n, m)) * pow(1.18, tmax(0, n - m));
        return c > 2e9 ? 2000000000 : (int)(c / 10) * 10;
    }
    bool maxed(int u) const { return !uncapped() && up[u] >= UPS[u].max; }
    int over() const { return uncapped() ? tmax(0, threat - 14) : 0; }
    float eHp() const { return (1 + .09f * (threat - 1) + .003f * (threat - 1) * (threat - 1)) * powf(1.07f, (float)over()); }
    float eDmg() const { return (1 + .05f * (threat - 1)) * powf(1.045f, (float)over()); }
    float ePay() const { return (1 + .05f * (threat - 1)) * powf(1.05f, (float)over()); }
    float ePace() const { return 1 + .035f * tmin(threat - 1, 22); }
    void snd(int id, vec3 at, float g, float ref, float rate = 1) {
        if (au) au->at(id, delta(at, eye()), right(), g, ref, rate);
    }
    void ui(int id, float g, float rate = 1) {
        if (au) au->ui(id, g, rate);
    }
    void pop(vec3 c, int big, const char* f, ...) {
        Pop q;
        va_list a;
        va_start(a, f);
        vsnprintf(q.s, sizeof q.s, f, a);
        va_end(a);
        q.age = 0;
        q.col = c;
        q.big = big;
        if (pops.size() > 6) pops.erase(pops.begin());
        pops.push_back(q);
    }

    void makeWorld(u32 seed, int theme) {
        if (seed == land.seed && theme == land.theme && !land.shapes.empty()) return;
        land.generate(seed, theme);
        worldDirty = true;
        LOG("world %u, %s: %d towns, %d roads, %d buildings, %u solids, %u things", seed, land.th->name, land.nTown, land.nRoad,
            land.nBuild, (u32)land.shapes.size(), (u32)land.things.size());
    }
    void start(u32 seed, int from, int kind = RUN_CAMPAIGN, int weapon = W_RIFLE, int secretId = 0) {
        run = from == ENDLESS ? RUN_ENDLESS : from == SECRET ? RUN_SECRET : kind;
        secret = secretId;
        secretShown = 0;
        memset(up, 0, sizeof up);
        memset(killBy, 0, sizeof killBy);
        memset((void*)&p, 0, sizeof p);
        pops.clear();
        score = spent = 0;
        purse = LV[from].purse;
        now = 0;
        flow = bestFlow = 0;
        kills = shots = hits = falls = wardens = 0;
        dead = false;
        running = true;
        lived = deadT = dmgIn = airTotal = dist = topSpeed = 0;
        deathBy[0] = 0;
        chainBest = tricks = wrapsMade = unwraps = 0;
        trickPts = 0;
        memset(trickBy, 0, sizeof trickBy);
        up[U_JUMP] = perk[P_JUMP];
        up[U_DASH] = perk[P_DASH];
        up[U_WIRE] = perk[P_WIRE];
        up[U_PET] = perk[P_PET];
        if (run != RUN_PRACTICE) purse += PURSE_PERK * perk[P_PURSE];
        crowns = crownsNew = 0;
        paid = 0;
        gift = gift2 = -1;
        spiteAt = hurtAt = -9;
        dashN = 0;
        p.hp = maxHp();
        p.weapon = weapon;
        runSeed = seed;
        startLevel = from;
        enter(from);
    }
    void enter(int lv) { // a new district: everything stays with you except where you are
        level = lv;
        makeWorld(runSeed + lv * 7919, lv);
        steps = 0;
        clearActs();
        introSpawns = 0;
        bossesAlive = 0;
        if (lv == ENDLESS) {
            intro = 1;
            bossSeq = 0;
        }
        en.clear();
        bolts.clear();
        waves.clear();
        orbs.clear();
        rockets.clear();
        lock = -1;
        trails.clear();
        parts.clear();
        glows.clear();
        spawnT = 2.5f;
        threatT = 0;
        threat = threatBase = LV[lv].threat;
        stall = 0;
        bossDue = false;
        gate = cleared = bossOut = false;
        levelT = 0;
        banner = 3.5f;
        tipN = 0;
        tipT = 0;
        bonus = 0;
        hitMark = killMark = threatFlash = 0;
        canBuy = false;
        float hp = p.hp;
        int wp = p.weapon;
        memset((void*)&p, 0, sizeof p);
        p.hp = hp;
        p.weapon = wp;
        p.stam = 1;
        p.missiles = rack();
        p.pos = land.start + V(0, .1f, 0);
        p.ammo = magSize();
        p.hookEnemy = -1;
        float best = -1e9f;
        for (int i = 0; i < 48; i++) {
            float a = i * PI / 24;
            Hit h;
            float open = land.cast(eye(), dirFrom(a, .05f), 90, h) ? h.t : 90;
            bool up_ = land.cast(eye(), dirFrom(a, .40f), reach() * .8f, h) && h.t > 14;
            float s = open + (up_ ? 120 : 0);
            if (s > best) {
                best = s;
                p.yaw = a;
            }
        }
        p.yaw = wrapAngle(p.yaw);
        p.pitch = .40f; // face open air with something to throw a rope at
        chain = 0;
        chainT = trickT = slowT = 0;
        lastTrick = trickShow = -1;
        chainPts = 0;
        lastKillT = -9;
        if (au) {
            au->jungle.wantStyle = lv;
            au->jungle.wantSeed = runSeed + lv * 7919;
        }
        LOG("%.0fs enters level %d, score %lld, purse %lld", now, lv + 1, score, purse);
    }
    void finish() {
        cleared = true;
        if (perk[P_INTEREST]) purse += purse / 100 * 10;
        bonus = level == SECRET ? 25000LL : 1000LL * (level + 1);
        score += bonus;
        purse += bonus;
        gift = gift2 = -1;
        for (int g = 0; g < perk[P_GIFT] + perk[P_GIFT2] && run == RUN_CAMPAIGN && level < LEVELS; g++) { // one level of something you haven't filled up
            int can[U_COUNT], n = 0;
            for (int u = 0; u < U_COUNT; u++)
                if (!maxed(u)) can[n++] = u;
            if (n) up[(g ? gift2 : gift) = can[rnd32(g_rng) % n]]++;
        }
        p.hp = perk[P_PATCH] ? maxHp() : tmin(maxHp(), p.hp + maxHp() * .5f);
        ui(S_LEVEL, .5f, 1.3f);
        LOG("%.0fs clears level %d in %.0fs, threat %d, hp %.0f, score %lld", now, level + 1, levelT, threat, p.hp, score);
    }
    void openGate() {
        if (gate) return;
        for (int ring = 0; ring < 4 && !gate; ring++)
            for (int k = 0; k < 160 && !gate; k++) {
                float a = rnd(-PI, PI), L = rnd(100, 150) - ring * 22;
                vec3 q = p.pos + V(sinf(a) * L, 0, -cosf(a) * L);
                q.y = rnd(2, 30);
                if (land.freeAt(q, 8 - ring * 1.2f)) {
                    gatePos = canon(q);
                    gate = true;
                }
            }
        if (!gate) {
            gatePos = canon(p.pos + V(0, 14, 0));
            gate = true;
        }
        ui(S_LEVEL, .5f, 1.5f);
        pop(V(1, .68f, .26f), 1, "the gate is open");
        if (au) au->jungle.sting = true;
    }
    bool buy(int u) {
        if (maxed(u) || purse < cost(u)) {
            ui(S_NO, .35f);
            return false;
        }
        int c = cost(u);
        purse -= c;
        spent += c;
        up[u]++;
        if (u == U_HP) p.hp = tmin(maxHp(), p.hp + 25);
        ui(S_BUY, .4f);
        LOG("%.0fs bought %s %d for %d", now, UPS[u].name, up[u], c);
        return true;
    }

    // ------------------------------------------------------------------ effects
    void spark(vec3 at, vec3 n, int k, vec3 col, float sp) {
        for (int i = 0; i < k; i++) {
            Part q = {};
            q.p = at;
            q.v = n * rnd(.3f, 1) * sp + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (sp * .6f);
            q.life = rnd(.12f, .45f);
            q.size = rnd(.02f, .05f);
            q.grav = 14;
            q.col = col;
            q.add = 1;
            q.a = 1;
            parts.push_back(q);
        }
    }
    void dust(vec3 at, vec3 n, int k, vec3 col, float s) {
        for (int i = 0; i < k; i++) {
            Part q = {};
            q.p = at;
            q.v = n * rnd(.5f, 3) + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1));
            q.life = rnd(.35f, .9f);
            q.size = s * rnd(.5f, 1);
            q.grow = s * 2.5f;
            q.col = col;
            q.a = .45f;
            parts.push_back(q);
        }
    }
    void boom(vec3 at, float s) {
        Glow g = { at, 0, .28f, 2.6f * s, V(1.3f, .95f, .5f) };
        glows.push_back(g);
        spark(at, V(0, 0, 0), (int)(16 * s), V(1, .85f, .4f), 13 * s);
        dust(at, V(0, .3f, 0), (int)(9 * s), V(.26f, .24f, .28f), .55f * s);
        for (int i = 0; i < 9 * s; i++) {
            Part q = {};
            q.p = at;
            q.v = V(rnd(-1, 1), rnd(-.5f, 1), rnd(-1, 1)) * (11 * s);
            q.life = rnd(.6f, 1.5f);
            q.size = rnd(.05f, .16f) * s;
            q.grav = 20;
            q.col = V(.13f, .14f, .17f);
            q.a = 1;
            parts.push_back(q);
        }
        snd(S_BOOM, at, .9f * s, 26, rnd(.85f, 1.15f) / sqrtf(s));
    }

    // ------------------------------------------------------------------ crowns: what bosses leave behind for the tree. Nothing else has any
    void addCrowns(int n) {
        crowns += n;
        crownsNew += n;
        pop(V(1, .86f, .24f), 1, "+%d crown%s", n, n == 1 ? "" : "s");
        ui(S_BUY, .5f, .8f);
        LOG("%.0fs +%d crowns, %d this run", now, n, crowns);
    }
    bool payOnce(int bit) { // campaigns can be carried on from a gate, so everything in them pays once a run
        if (run != RUN_CAMPAIGN) return true;
        if (paid >> bit & 1) return false;
        paid |= 1u << bit;
        return true;
    }
    void bossPays(int t) {
        if (run == RUN_PRACTICE) return;
        bool main = level < LEVELS && t == E_MOTHER + level, secretOne = level == SECRET;
        if (!payOnce(secretOne ? 24 : main ? level : 8 + level % 8)) return;
        if (!main && !secretOne) {
            addCrowns(1);
            return;
        }
        bool first = !(bossSeen >> (t - E_MOTHER) & 1);
        bossSeen |= 1 << (t - E_MOTHER);
        addCrowns(secretOne ? (first ? SECRET_FIRST : SECRET_CROWNS) : bossCrowns(level) * (first ? 2 : 1) + perk[P_TOLL]);
    }
    void scavenge() { // kills in the air reload a little; the shield gets its lunge back
        if (p.weapon == W_SHIELD)
            p.lungeCd = 0;
        else if (p.weapon == W_MISSILE)
            p.missiles = tmin(rack(), p.missiles + 1);
        else
            p.ammo = tmin(magSize(), p.ammo + (p.weapon == W_RIFLE ? 4 : 1));
    }
    void spite() {
        if (now - spiteAt < .6f) return;
        spiteAt = now;
        Glow g = { mid(), 0, .22f, 7, V(1.2f, .35f, .25f) };
        glows.push_back(g);
        for (size_t q = 0; q < en.size(); q++)
            if (!en[q].dead && en[q].type != E_MINE && en[q].type != E_CAR &&
                len(delta(center(en[q]), mid())) < 12 + EDEF[en[q].type].rad)
                damage(q, dmg() * 4, en[q].pos, V(0, 0, 0));
    }

    void comet() { // whatever you dash through
        for (size_t q = 0; q < en.size(); q++) {
            Enemy& e = en[q];
            if (e.dead || e.warp > 0 || e.dashed == dashN || e.type == E_MINE || e.type == E_CAR) continue;
            if (len(delta(center(e), mid())) > EDEF[e.type].rad + 3.2f) continue;
            e.dashed = dashN;
            spark(center(e), V(0, 0, 0), 14, V(1, .7f, .3f), 12);
            snd(S_CLANG, center(e), .6f, 30, .8f);
            damage(q, dmg() * 7, center(e), norm(p.vel));
        }
    }
    void cannonball(float v) { // landing hard
        float R = 8 + tmin(v, 60.0f) * .1f;
        Glow g = { p.pos, 0, .25f, R * .6f, V(1.2f, .8f, .4f) };
        glows.push_back(g);
        dust(p.pos, V(0, .4f, 0), 26, V(.7f, .64f, .58f), .8f);
        snd(S_BOOM, p.pos, .7f, 26, .8f);
        for (size_t q = 0; q < en.size(); q++)
            if (!en[q].dead && en[q].type != E_MINE && en[q].type != E_CAR && len(delta(center(en[q]), p.pos)) < R + EDEF[en[q].type].rad)
                damage(q, dmg() * v * .3f, en[q].pos, V(0, .5f, 0));
    }

    // ------------------------------------------------------------------ hurting things
    bool covered(vec3 from) const {
        return p.weapon == W_SHIELD && p.breakT <= 0 && dot(norm(delta(from, eye())), look()) > .35f;
    }
    // heavy: rings, beams, dives and bites. Holding the shield up halves those; it doesn't make them go away. Everything you block with it
    // held up wears the guard down, and a broken guard is no guard at all for a second and a half.
    void hurt(float d, vec3 from, const char* by, bool heavy = false) {
        if (dead || p.invuln > 0) return;
        if (strcmp(by, "the sky") && covered(from)) {
            bool held = p.guard > .5f;
            if (held) p.stam -= d / guardK();
            d *= heavy ? (held ? .5f : .75f) : held ? .05f : .35f;
            if (p.stam <= 0) {
                p.stam = 0;
                p.breakT = 1.5f;
                pop(V(1, .55f, .4f), 0, "guard broken");
                snd(S_BITE, from, .8f, 40, .6f);
            }
            p.blockFx = 1;
            ui(S_CLANG, .3f, rnd(1.2f, 1.5f));
            spark(eye() + look() * .9f, look(), 8, V(1, .85f, .5f), 8);
            if (d < 1.5f) return;
        }
        if (heavy && perk[P_BRACED]) d *= .75f;
        if (perk[P_ZONE] && mult() >= 6) d *= .75f;
        d *= armor();
        p.hp -= d;
        dmgIn += d;
        p.hurtT = 1;
        p.shake = tmin(1.0f, p.shake + .25f + d * .015f);
        hurtFrom = from;
        flow = tmax(0.0f, flow - (perk[P_CLING] ? .125f : .25f));
        hurtAt = now;
        endChain();
        ui(S_HURT, .5f, rnd(.9f, 1.1f));
        if (p.hp <= 0) {
            p.hp = 0;
            dead = true;
            deadT = 0;
            letGo(false);
            snprintf(deathBy, sizeof deathBy, "%s", by);
            ui(S_DEAD, .8f);
            LOG("dead at %.0fs by %s: score %lld, threat %d, kills %d", now, by, score, threat, kills);
        } else if (perk[P_SPITE] && d > 2)
            spite();
    }
    void damage(size_t i, float d, vec3 at, vec3 dir) {
        Enemy& e = en[i];
        if (e.dead || e.warp > .35f) return;
        float weak = weakness(e);
        d *= weak;
        if (perk[P_PIERCE] && weak < 1) d *= 1.5f;
        if (perk[P_FIRST] && e.hp >= e.maxHp) d *= 1.5f;
        if (perk[P_HOT] && mult() >= 4) d *= 1.15f;
        if (perk[P_GRUDGE] && now - hurtAt < 4) d *= 1.3f;
        if (perk[P_CORNER] && p.hp < maxHp() / 3) d *= 1.4f;
        if (perk[P_HUNTER] && isBoss(e.type)) d *= 1.2f;
        if (e.shield && e.type != E_MINE) {
            d *= e.type == E_KING ? .3f : .15f;
            spark(at, -dir, 5, V(.4f, .8f, 1), 7);
        }
        if (isBoss(e.type)) {
            int a = (int)(e.hp / e.maxHp * 8), b = (int)((e.hp - d) / e.maxHp * 8);
            if (b < a && e.hp > d)
                for (int q = 0; q < 2; q++) {
                    Orb o = { at, V(rnd(-6, 6), rnd(2, 8), rnd(-6, 6)), 0, (int)(5 + maxHp() * .03f) };
                    orbs.push_back(o);
                }
        }
        e.hp -= d;
        e.flash = e.shield ? .3f : 1;
        e.vel += dir * (d * .12f / EDEF[e.type].scale);
        hitMark = 1;
        if (e.hp > 0) {
            ui(S_HIT, .18f, rnd(.95f, 1.1f));
            return;
        }
        e.dead = true;
        const EDef& k = EDEF[e.type];
        if (e.type == E_MINE) {
            blowMine(i, true);
            return;
        }
        if (dead) {
            boom(e.pos, 1);
            return;
        } // the run is over and its score is written down
        kills++;
        killBy[e.type]++;
        killMark = 1;
        bool air = !p.ground;
        if (air) addFlow(.12f + (p.hooked ? .06f : 0));
        if (air && perk[P_SCAV]) scavenge();
        if (air && perk[P_LEECH]) p.hp = tmin(maxHp(), p.hp + 2);
        if (!e.revived && (!e.minion || isBoss(e.type))) {
            if (now - lastKillT < .6f)
                trick(T_MULTI);
            else if (air)
                trick(p.hooked ? T_SWINGKILL : T_AIRKILL);
            lastKillT = now;
        }
        int pts = (int)(k.score * (e.elite ? 2 + 2 * perk[P_BOUNTY] : 1) * (e.minion ? .3f : 1) *
                            (e.revived        ? 0
                             : isBoss(e.type) ? 1 + perk[P_TROPHY]
                                              : stallPay()) *
                            (ev && perk[P_STORM] ? 1.5f : 1) * mult() * ePay() / 10 +
                        .5f) *
                  10;
        score += pts;
        purse += (int)(pts / mult() * PURSE_K / 10 + .5f) * 10;
        const float fuel = perk[P_FUEL] ? 12.0f : 7.0f, fire = perk[P_FUEL] ? 1.5f : 1.0f;
        if (e.type == E_CAR) // full of fuel: whatever flies next to it goes too
            for (size_t q = 0; q < en.size(); q++)
                if (q != i && !en[q].dead && en[q].type != E_CAR && len(delta(center(en[q]), e.pos)) < fuel + EDEF[en[q].type].rad)
                    damage(q, isBoss(en[q].type) ? en[q].maxHp * .03f * fire : 70 * eHp() * fire, en[q].pos, V(0, 0, 0));
        if (pts)
            pop(e.elite || k.big ? V(1, .68f, .26f) : V(.99f, .95f, .86f), k.big, "+%d %s%s", pts, e.elite ? "elite " : "",
                k.name);
        ui(S_KILL, .3f, 1 + .06f * tmin(flow * 2, 10.0f));
        bool boss = isBoss(e.type);
        boom(e.pos, k.rad > 5 ? 4.5f : boss ? 3.0f : k.big ? 1.7f : 1.0f);
        if (boss) {
            p.shake = 1;
            slowT = 1.6f;
            if (perk[P_FEAST]) p.hp = maxHp();
            LOG("%.0fs %s down", now, k.name);
            bool twin = false; // the twins pay once, when neither is left
            for (size_t q = 0; q < en.size(); q++) twin = twin || (e.type == E_TWIN && !en[q].dead && en[q].type == E_TWIN);
            if (!twin) bossPays(e.type);
            int others = 0;
            for (size_t q = 0; q < en.size(); q++) others += !en[q].dead && isBoss(en[q].type);
            if (run != RUN_ENDLESS && !others)
                for (size_t q = 0; q < en.size(); q++)
                    if (!en[q].dead) {
                        en[q].dead = true;
                        boom(en[q].pos, .8f);
                    }
            if (run == RUN_ENDLESS && e.type >= E_MOTHER && e.type <= E_KEEPER && e.type - E_MOTHER + 1 == intro &&
                intro < REGULAR) {
                intro++;
                introSpawns = 0;
                pop(V(.74f, 1, .22f), 1, "new: %s", EDEF[intro - 1].name);
            }
        }
        int n = boss ? (e.revived ? 3 : 12) : k.big ? 4 : rnd() < (e.minion ? .12f : .34f) ? 1 : 0;
        if (p.hp < maxHp() * .35f && !boss) n++;
        for (int q = 0; q < n; q++) {
            Orb o = { e.pos, V(rnd(-6, 6), rnd(2, 8), rnd(-6, 6)), 0, (int)(5 + maxHp() * .03f) };
            orbs.push_back(o);
        }
        (void)at;
    }
    float stallPay() const {
        return clampf(1 - (stall - 60) / 60, 0, 1);
    } // while threat stands still, small fry pay in full for a minute, then less and less
    float weakness(const Enemy& e) const { // bosses are armoured except in the moment their trick leaves them open
        if (!isBoss(e.type) || e.type == E_TWIN) return 1;
        if (e.type == E_KING || e.type == E_SWARM) return e.shield ? 1.0f : 2.0f;
        if (e.type == E_GARDENER) return .35f;
        return e.open > 0 ? 2.5f : .5f;
    }
    void blowMine(size_t i, bool shot) {
        vec3 c = en[i].pos;
        en[i].dead = true;
        boom(c, 1.3f);
        float L = len(delta(mid(), c));
        if (L < 5 && !shot) {
            hurt(EDEF[E_MINE].dmg * eDmg() * (1 - L / 9), c, "a mine");
            p.vel += norm(delta(mid(), c)) * 9;
        }
        for (size_t q = 0; q < en.size(); q++)
            if (q != i && !en[q].dead && en[q].type != E_KEEPER && len(delta(center(en[q]), c)) < 5.5f + EDEF[en[q].type].rad) {
                if (en[q].type == E_MINE) {
                    if (en[q].age > .3f) en[q].hp = -1, en[q].charge = 9;
                } else if (shot) {
                    if (en[q].type == E_GARDENER) {
                        en[q].warp = 0;
                        en[q].hp -= en[q].maxHp * .085f;
                        en[q].flash = 1;
                        boom(center(en[q]), 1.2f);
                        if (en[q].hp <= 0) damage(q, 1, c, V(0, 0, 0));
                    } else
                        damage(q, isBoss(en[q].type) ? en[q].maxHp * .045f : 40 * eHp(), c, V(0, 0, 0));
                }
            }
    }
    // The shield hits as hard as you are fast. Double the speed, four times the damage; kill it and you keep going.
    float ramDamage(float closing) const { return dmg() * sqrtf(rateRaw() / 7.5f) * closing * closing * .01f; }
    void ram(size_t i, vec3 d, float closing) {
        Enemy& e = en[i];
        float q = ramDamage(closing);
        e.ramT = .35f;
        p.blockFx = 1;
        p.invuln = tmax(p.invuln, .18f);
        p.shake = tmax(p.shake, .25f + closing * .01f);
        vec3 c = center(e);
        spark(c - d * EDEF[e.type].rad, -d, 14, V(1, .85f, .5f), 6 + closing * .3f);
        snd(S_CLANG, c, .9f, 30, clampf(1.25f - closing * .010f, .6f, 1.2f));
        if (p.hookEnemy == e.id) letGo(false);
        if (e.type == E_MINE) {
            blowMine(i, true);
            p.vel += V(0, 3, 0);
            return;
        }
        e.vel += d * (closing * .5f / EDEF[e.type].scale);
        damage(i, q, c, d);
        if (up[U_SPLIT]) {
            float R = 5 + 1.2f * soft(U_SPLIT);
            Glow g = { c, 0, .18f, R * .6f, V(.9f, .6f, .3f) };
            glows.push_back(g);
            for (size_t k = 0; k < en.size(); k++)
                if (k != i && !en[k].dead && len(delta(center(en[k]), c)) < R + EDEF[en[k].type].rad)
                    damage(k, q * (.2f + .12f * up[U_SPLIT]), c, d);
        }
        if (up[U_BOUNCE]) arcs(c, (int)i, q * .6f, up[U_BOUNCE]);
        if (en[i].dead) {
            p.vel = p.vel * 1.06f + V(0, 2, 0);
            addFlow(.08f);
        } else {
            float in = dot(p.vel, d);
            if (in > 0) p.vel += d * (-in * 1.55f);
            p.vel.y = tmax(p.vel.y, 0.0f) + 7;
        }
        p.jumps = 0;
    }
    // Jumps from enemy to enemy, n times, weaker each time. skip: the one it starts from.
    void arcs(vec3 from, int skip, float amt, int n) {
        int done[8], nd = 0;
        n = tmin(n, 6);
        if (skip >= 0) done[nd++] = skip;
        for (int k = 0; k < n; k++) {
            int best = -1;
            float bl = 16 + 2.0f * tmin(n, 4);
            for (size_t i = 0; i < en.size(); i++) {
                if (en[i].dead || en[i].warp > .35f || en[i].type == E_CAR || en[i].type == E_MINE) continue;
                bool had = false;
                for (int q = 0; q < nd; q++) had = had || done[q] == (int)i;
                float L = had ? 1e9f : len(delta(center(en[i]), from));
                if (L < bl && land.sees(from, center(en[i]))) {
                    bl = L;
                    best = (int)i;
                }
            }
            if (best < 0) return;
            vec3 d = delta(center(en[best]), from), to = from + d;
            Trail t = { from, to, 0, .12f, 2 };
            trails.push_back(t);
            spark(to, -norm(d), 4, V(1, .9f, .5f), 7);
            damage(best, amt, to, norm(d));
            done[nd++] = best;
            from = to;
            amt *= .75f;
        }
    }
    void blast(vec3 at, float k = 1) {
        float R = 5.2f + .7f * soft(U_SPLIT);
        boom(at, 1.5f);
        int hit = -1;
        for (size_t i = 0; i < en.size(); i++)
            if (!en[i].dead) {
                float L = tmax(0.0f, len(delta(center(en[i]), at)) - EDEF[en[i].type].rad);
                if (L < R) {
                    hit = (int)i;
                    damage(i, dmg() * 6.0f * k * (1 - .5f * L / R), at, norm(delta(center(en[i]), at)));
                }
            }
        if (up[U_BOUNCE]) arcs(at - norm(delta(at, eye())) * .5f, hit, dmg() * 3.0f, up[U_BOUNCE]);
        vec3 d = delta(mid(), at);
        float L = len(d);
        if (L < R) {
            p.vel += norm(d + V(0, .6f, 0)) * (17 * (1 - .5f * L / R));
            p.ground = false;
            p.shake = tmax(p.shake, .5f);
            if (d.y < -.3f) trick(T_ROCKET);
        } // yes, you can rocket jump
    }
    int pickTarget(vec3 o, vec3 d, float cone, float range) const {
        int best = -1;
        float bs = 1e9f;
        for (size_t i = 0; i < en.size(); i++) {
            const Enemy& e = en[i];
            if (e.dead || e.warp > 0 || e.type == E_MINE || e.type == E_CAR) continue;
            vec3 v = delta(center(e), o);
            float L = len(v);
            if (L > range || L < .5f) continue;
            float a = acosf(clampf(dot(v, d) / L, -1, 1)) - EDEF[e.type].rad / L;
            if (a > cone) continue;
            float s = a * 60 + L * .12f;
            if (s < bs && land.sees(o, center(e))) {
                bs = s;
                best = e.id;
            }
        }
        return best;
    }
    void launch() {
        p.nextFire = now + .42f * 7.5f / rate();
        p.missiles--;
        shots++;
        p.kick = 1.4f;
        p.fireFx = 1;
        vec3 o = eye() + right() * .22f - cross(right(), look()) * .16f + look() * .8f;
        Missile m;
        m.p = land.freeAt(o, .15f) ? o : eye();
        m.v = look() * 30 + p.vel * .6f + cross(right(), look()) * 3.0f;
        m.target = lock;
        m.age = m.puff = 0;
        m.k = lastK();
        rockets.push_back(m);
        ui(S_ROCKET, .5f, rnd(.95f, 1.05f));
        if (p.missiles <= 0) startReload();
    }
    void flyRockets(float dt) {
        for (size_t i = 0; i < rockets.size();) {
            Missile& m = rockets[i];
            m.age += dt;
            int t = -1;
            for (size_t k = 0; k < en.size(); k++)
                if (en[k].id == m.target && !en[k].dead) t = (int)k;
            float sp = tmin(len(m.v) + 70 * dt, 82.0f);
            vec3 d = norm(m.v);
            if (t < 0) {
                m.target = pickTarget(m.p, d, .75f, 55);
            } else if (m.age > .10f) {
                vec3 to = delta(center(en[t]), m.p);
                float L = len(to);
                vec3 w = norm(to + en[t].vel * (L / sp));
                float a = acosf(clampf(dot(d, w), -1, 1)), turn = (3.5f + 4.5f * tmin(1.0f, m.age)) * dt;
                d = a <= turn || a < .001f ? w : norm(mix(d, w, turn / a));
                if (a > .9f) sp = tmax(34.0f, sp - 130 * dt);
            }
            m.v = d * sp;
            m.puff -= dt;
            if (m.puff <= 0) {
                m.puff = .016f;
                Part q = {};
                q.p = m.p - d * .5f;
                q.v = V(rnd(-.6f, .6f), rnd(-.3f, .6f), rnd(-.6f, .6f));
                q.life = rnd(.5f, .9f);
                q.size = .11f;
                q.grow = .55f;
                q.col = V(.86f, .80f, .74f);
                q.a = .38f;
                parts.push_back(q);
            }
            float L = sp * dt;
            Hit h;
            bool hit = land.cast(m.p, d, L, h) || m.age > 5;
            vec3 at = m.p + d * (hit && m.age <= 5 ? h.t : 0);
            if (!hit)
                for (size_t k = 0; k < en.size(); k++)
                    if (!en[k].dead) {
                        vec3 c = delta(center(en[k]), m.p);
                        float s = clampf(dot(c, d), 0, L);
                        if (len(c - d * s) < EDEF[en[k].type].rad + 1.2f || meshHit(en[k], m.p, d, L) >= 0) {
                            hit = true;
                            at = m.p + d * s;
                            break;
                        }
                    }
            if (hit) {
                vec3 a = at - d * .2f;
                float hard = m.k;
                rockets[i] = rockets.back();
                rockets.pop_back();
                blast(a, hard);
                continue;
            }
            m.p = canon(m.p + d * L);
            i++;
        }
    }
    static float raySphere(vec3 o, vec3 d, vec3 c, float r) {
        vec3 m = o - c;
        float b = dot(m, d), q = dot(m, m) - r * r;
        if (q > 0 && b > 0) return -1;
        float D = b * b - q;
        if (D < 0) return -1;
        return tmax(0.0f, -b - sqrtf(D));
    }
    // Where an enemy's model is and which way it is turned: the renderer draws this, and shots are tested against it.
    Xf pose(const Enemy& e) const {
        const EDef& k = EDEF[e.type];
        float s = tmax(.02f, k.scale * (e.elite ? 1.18f : 1) * (e.warp > 0 ? 1 - e.warp / .7f : 1));
        Xf m = xfLook(e.pos, yawOf(e.face), k.upright ? 0 : pitchOf(e.face));
        if (k.base == E_GNAT || k.base == E_SHEARS || k.base == E_SHEPHERD || k.base == E_DRONE) {
            float b = clampf(dot(e.vel, m.x) * .04f, -.5f, .5f);
            m.x = rotAxis(m.x, m.z, -b);
            m.y = rotAxis(m.y, m.z, -b);
        }
        if (k.upright) {
            float a = e.age * (k.rad > 3 ? .35f : .8f) * (e.type == E_STORM ? 3 : 1);
            vec3 u = norm(V(e.vel.x * .02f, 1, e.vel.z * .02f));
            m.y = u;
            m.x = norm(cross(u, V(sinf(a), 0, cosf(a))));
            m.z = cross(m.x, m.y);
        }
        if (k.base == E_WASP && !(e.type == E_HORNET && e.mode == 2)) {
            float a = e.age * (k.boss ? 2.5f : 6);
            m.x = rotAxis(m.x, m.z, a);
            m.y = rotAxis(m.y, m.z, a);
        }
        m.x = m.x * s;
        m.y = m.y * s;
        m.z = m.z * s;
        return m;
    }
    // Distance to the first triangle of the model along a line, or -1.
    float meshHit(const Enemy& e, vec3 o, vec3 d, float maxT) const {
        const ModelBuilder& mb = models();
        int id = EDEF[e.type].mesh;
        Xf m = pose(e);
        float s2 = dot(m.x, m.x);
        vec3 r = delta(o, e.pos);
        float t0 = raySphere(r, d, V(0, 0, 0), mb.reach[id] * sqrtf(s2));
        if (t0 < 0 || t0 > maxT) return -1;
        vec3 lo = V(dot(r, m.x), dot(r, m.y), dot(r, m.z)) * (1 / s2), ld = V(dot(d, m.x), dot(d, m.y), dot(d, m.z)) * (1 / s2);
        float best = maxT;
        bool got = false;
        for (u32 i = 0; i + 2 < mb.range[id].count; i += 3) {
            const Vtx* q = &mb.v[mb.range[id].first + i];
            vec3 a = V(q[0].p[0], q[0].p[1], q[0].p[2]), e1 = V(q[1].p[0], q[1].p[1], q[1].p[2]) - a,
                 e2 = V(q[2].p[0], q[2].p[1], q[2].p[2]) - a;
            vec3 h = cross(ld, e2);
            float det = dot(e1, h);
            if (fabsf(det) < 1e-12f) continue;
            float inv = 1 / det;
            vec3 w = lo - a;
            float u = dot(w, h) * inv;
            if (u < 0 || u > 1) continue;
            vec3 g = cross(w, e1);
            float v = dot(ld, g) * inv;
            if (v < 0 || u + v > 1) continue;
            float t = dot(e2, g) * inv;
            if (t >= 0 && t <= best) {
                best = t;
                got = true;
            }
        }
        return got ? best : -1;
    }
    // Small ones are hit a little generously. On a boss the ball is smaller than the body, and everything that sticks out counts.
    float hitRay(const Enemy& e, vec3 o, vec3 d, float maxT) const {
        const EDef& k = EDEF[e.type];
        vec3 c = o + delta(center(e), o);
        float L = len(c - o), t = raySphere(o, d, c, k.rad * (k.boss ? .80f : 1.08f) + .12f + L * .0035f),
              m = meshHit(e, o, d, maxT);
        if (t > maxT) t = -1;
        return m < 0 ? t : t < 0 ? m : tmin(t, m);
    }
    // How far past an enemy's body a shot may go by and still count, in metres. Kinds: 1 rifle, 2 revolver, 3 a shotgun pellet.
    static float nearMiss(int kind, float L, int type) {
        float w = kind == 2 ? .75f + .026f * L : kind == 3 ? .30f + .008f * L : .60f + .020f * L;
        return tmin(w * (type == E_MINE || type == E_CAR || EDEF[type].boss ? .5f : 1), L * .2f);
    }
    // Who a shot along this line hits, or -1. Whatever is dead on the line comes first; if that is nobody, the closest near miss that
    // you can see. best is the distance to the wall going in and to the hit coming out, at is where it lands.
    int findHit(vec3 o, vec3 d, int kind, float& best, vec3& at) const {
        int who = -1;
        float range = best;
        for (size_t i = 0; i < en.size(); i++)
            if (!en[i].dead) {
                float t = hitRay(en[i], o, d, best);
                if (t >= 0 && t < best) {
                    best = t;
                    who = (int)i;
                }
            }
        at = o + d * best;
        if (who >= 0) return who;
        float least = 1;
        for (size_t i = 0; i < en.size(); i++) {
            const Enemy& e = en[i];
            if (e.dead || e.warp > .35f) continue;
            float rad = EDEF[e.type].rad;
            vec3 c = delta(center(e), o);
            float along = dot(c, d);
            if (along <= 0 || along > (kind == 3 ? 95 : 230)) continue;
            vec3 off = d * along - c;
            float side = len(off), miss = tmax(0.0f, side - rad) / nearMiss(kind, along, e.type);
            if (miss >= least) continue;
            vec3 q = c + off * (tmin(side, rad * .7f) / tmax(side, .01f)) - d * (rad * .5f);
            if (!land.sees(o, o + q)) continue;
            least = miss;
            who = (int)i;
            at = o + q;
            range = len(q);
        }
        best = range;
        return who;
    }
    // One bullet's worth. Shotgun pellets lose bite with distance.
    void hitscan(vec3 d, float range, float amt, int kind) {
        vec3 o = eye(), at;
        Hit h;
        float best = land.cast(o, d, range, h) ? h.t : range;
        bool wall = best < range;
        int who = findHit(o, d, kind, best, at);
        if (kind == 3) amt *= 1 - clampf((best - 12) / 48, 0, .75f);
        vec3 mz = o + right() * .16f - cross(right(), look()) * .13f + look() * .75f;
        Trail t = { mz, at, 0, kind == 3 ? .06f : kind == 2 ? .13f : .09f, kind == 1 ? 0 : kind };
        trails.push_back(t);
        if (who >= 0) {
            hits++;
            spark(at, -d, kind == 3 ? 3 : 6, V(1, .9f, .5f), 8);
            damage(who, amt, at, d);
        } else if (wall) {
            spark(at, h.n, 3, V(1, .8f, .45f), 6);
            if (kind != 3) dust(at, h.n, 2, V(.60f, .52f, .46f), .14f);
        }
        if (up[U_SPLIT] && (who >= 0 || wall)) {
            float R = 2.2f + .8f * soft(U_SPLIT);
            Glow g = { at, 0, .12f, R * .5f, V(.9f, .5f, .2f) };
            glows.push_back(g);
            for (size_t i = 0; i < en.size(); i++)
                if ((int)i != who && !en[i].dead && len(delta(center(en[i]), at)) < R + EDEF[en[i].type].rad)
                    damage(i, amt * (.2f + .12f * up[U_SPLIT]) * (kind == 3 ? .35f : 1), at, d);
        }
        // off an enemy it jumps on; off a wall it finds one enemy, if there is one near
        if (up[U_BOUNCE] && (who >= 0 || wall) && (kind != 3 || rnd() < .34f))
            arcs(at - d * .3f, who, amt * .6f, who >= 0 ? up[U_BOUNCE] : 1);
    }
    vec3 spread(float s) { return V(rndGauss(), rndGauss(), rndGauss()) * s; }
    // Last word: the end of a magazine hits harder. Asked after the round has left it.
    float lastK() const {
        int left = p.weapon == W_MISSILE ? p.missiles : p.ammo;
        return perk[P_LAST] && left < (p.weapon == W_RIFLE ? 5 : 1) ? 3.0f : 1.0f;
    }
    void shoot() { // rifle: fast, light, forgiving
        p.nextFire += 1 / rate();
        p.ammo--;
        shots++;
        p.kick = 1;
        p.fireFx = 1;
        hitscan(norm(look() + spread(.0035f)), 230, dmg() * 1.35f * lastK(), 1);
        ui(S_SHOT, .42f, rnd(.95f, 1.06f));
        if (p.ammo <= 0) startReload();
    }
    void shootRevolver() { // one heavy, dead-straight round a click
        p.nextFire = now + revGap();
        p.ammo--;
        shots++;
        p.kick = 1.7f;
        p.fireFx = 1;
        hitscan(norm(look() + spread(.0012f)), 260, revDmg() * lastK(), 2);
        ui(S_SHOT, .60f, rnd(.70f, .76f));
        if (p.ammo <= 0) startReload();
    }
    void shootShotgun() { // nine pellets, and a kick that throws you backwards. point it down and fly
        p.nextFire = now + pumpGap();
        p.ammo--;
        shots++;
        p.kick = 2.4f;
        p.fireFx = 1;
        vec3 f = look(), u = norm(cross(f, V(0.01f, 1, 0.02f))), w = cross(u, f);
        for (int q = 0; q < 9; q++) {
            float a = 2 * PI * (q + rnd()) / 9, r = .075f * sqrtf(rnd(.15f, 1));
            hitscan(norm(f + (u * cosf(a) + w * sinf(a)) * r), 95, dmg() * lastK(), 3);
        }
        p.vel += f * -(p.ground ? 3.5f : 11.5f);
        if (f.y < -.45f) {
            p.ground = false;
            p.vel.y = tmax(p.vel.y, 7.0f);
        }
        p.shake = tmax(p.shake, .3f);
        ui(S_SHOT, .75f, rnd(.50f, .55f));
        snd(S_BOOM, eye() + f * 2, .25f, 10, 1.6f);
        if (p.ammo <= 0) startReload();
    }
    float reloadNow() const {
        return reloadTime() * (perk[P_QUICK] ? .7f : 1) * (p.weapon == W_MISSILE ? 1.7f : p.weapon == W_SHOTGUN ? 1.3f : p.weapon == W_REVOLVER ? .9f : 1);
    }
    void startReload() {
        if (p.reloadT > 0 || p.weapon == W_SHIELD || (p.weapon != W_MISSILE ? p.ammo >= magSize() : p.missiles >= rack())) return;
        p.reloadT = reloadNow();
        ui(S_RELOAD, .35f, .95f / reloadNow());
    }
    vec3 center(const Enemy& e) const {
        return EDEF[e.type].base == E_LANCER ? e.pos + V(0, .96f * EDEF[e.type].scale, 0) : e.pos;
    }

    // ------------------------------------------------------------------ the rope
    bool findHook(vec3 o, vec3 d, vec3& pt, vec3& n,
                  int& enemy) { // straight ahead first, then a widening cone, so a near miss still bites
        float R = reach();
        enemy = -1;
        Hit h;
        float best = R;
        bool got = land.cast(o, d, R, h, true);
        if (got) {
            best = h.t;
            pt = o + d * h.t;
            n = h.n;
        }
        float ea = .045f;
        for (size_t i = 0; i < en.size(); i++)
            if (!en[i].dead) {
                vec3 c = delta(center(en[i]), o);
                float L = len(c);
                if (L > best || L < 4 || en[i].type == E_MINE) continue;
                float a = acosf(clampf(dot(c, d) / L, -1, 1)) - EDEF[en[i].type].rad / L;
                if (a < ea) {
                    ea = a;
                    enemy = en[i].id;
                    pt = o + c;
                    n = -d;
                    got = true;
                }
            }
        if (got) return true;
        vec3 u = norm(cross(d, V(0.01f, 1, 0.02f))), w = cross(u, d);
        for (int ring = 1; ring <= 5; ring++) {
            float a = ring * .032f, bt = R;
            for (int k = 0; k < 8 + ring * 2; k++) {
                float q = 2 * PI * k / (8 + ring * 2);
                vec3 e = norm(d + (u * cosf(q) + w * sinf(q)) * tanf(a));
                if (land.cast(o, e, R, h, true) && h.t < bt && h.t > 5) {
                    bt = h.t;
                    pt = o + e * h.t;
                    n = h.n;
                    got = true;
                }
            }
            if (got) return true;
        }
        return false;
    }
    void throwHook(vec3 d) {
        vec3 pt, n;
        int e;
        p.hookCd = .12f;
        if (!findHook(eye(), d, pt, n, e)) {
            ui(S_DRY, .3f);
            return;
        }
        p.flying = true;
        p.hookT = 0;
        p.nWrap = 0;
        p.anchor = canon(pt);
        p.hookN = n;
        p.hookEnemy = e;
        p.hookDist = len(delta(pt, eye()));
        ui(S_HOOK, .4f, rnd(.95f, 1.05f));
    }
    void letGo(bool boost) {
        if (p.hooked && boost) {
            float s = len(p.vel);
            if (s > 4) p.vel = p.vel * (perk[P_CATAPULT] ? 1.15f : 1.05f);
            p.vel.y += 2.2f;
            ui(S_LETGO, .25f);
            if (s > 28) trick(T_SLING);
            if (up[U_THROW] && p.hookEnemy >= 0) // slingshot: it goes where you look
                for (size_t i = 0; i < en.size(); i++) {
                    Enemy& e = en[i];
                    if (e.id != p.hookEnemy || e.dead || e.warp > 0 || isBoss(e.type) || e.type == E_CAR) continue;
                    e.vel = look() * 58;
                    e.flung = 1.6f;
                    e.link = 0;
                    ui(S_DASH, .45f, .8f);
                }
        }
        p.hooked = p.flying = p.reeling = false;
        p.nWrap = 0;
        p.hookEnemy = -1;
        p.hookCd = .08f;
    }

    // ------------------------------------------------------------------ tricks. Each one pays more the longer the chain; the same trick twice running doesn't grow it.
    void trick(int t) {
        if (dead) return;
        if (chainT <= 0) {
            chain = 0;
            chainPts = 0;
            lastTrick = -1;
        }
        if (t != lastTrick && ++chain % 5 == 0 && perk[P_ENCORE]) {
            p.hp = tmin(maxHp(), p.hp + 5);
            p.ammo = magSize();
            p.missiles = rack();
            p.reloadT = p.lungeCd = 0;
            ui(S_RELOAD, .35f, 1.3f);
        }
        chain = tmax(chain, 1);
        chainT = perk[P_CHAIN] ? 5.0f : 3.0f;
        lastTrick = t;
        trickShow = t;
        trickT = 1.4f;
        tricks++;
        trickBy[t]++;
        int k = tmin(chain, 5);
        long long pts = (long long)(TPTS[t] * k * stallPay() * mult() * ePay() / 10 + .5f) *
                        10; // farming a stalled level pays nothing, as with kills
        score += pts;
        chainPts += pts;
        trickPts += pts;
        if (perk[P_SHOW]) purse += (long long)(pts / mult());
        if (perk[P_SHAVE] && t == T_CLOSE) slowT = tmax(slowT, .8f);
        chainBest = tmax(chainBest, chain);
        addFlow(.015f * k);
        if (chain >= 2) ui(S_ORB, .12f, 1 + .08f * tmin(chain, 8));
    }
    void endChain() {
        if (chain >= 3 && !dead) pop(V(.74f, 1, .22f), 0, "chain of %d: +%lld", chain, chainPts);
        chain = 0;
        chainT = 0;
        chainPts = 0;
        lastTrick = -1;
    }
    float slowK() const {
        return slowT <= 0 ? 1.0f : lerpf(1.0f, .22f, smooth(0, .4f, slowT));
    } // how fast time runs: slow for a moment after a boss falls
    // The line catches on corners. When something comes between you and the hook the rope bends there, and comes free again when you swing back.
    void wrapRope() {
        vec3 m = mid(), d = delta(p.anchor, m);
        float L = len(d);
        Hit h;
        if (p.nWrap < 8 && L > 2.5f && land.cast(m, d * (1 / L), L - .4f, h) && h.t > 1.0f) {
            vec3 w = canon(m + d * (h.t / L) + h.n * .3f), a = delta(p.anchor, w), b = delta(m, w), n = cross(a, b);
            float nl = len(n);
            if (nl > 1e-3f) {
                p.wraps[p.nWrap] = p.anchor;
                p.wrapN[p.nWrap] = n * (1 / nl);
                p.nWrap++;
                p.rope = tmax(2.2f, p.rope - len(a));
                p.anchor = w;
                wrapsMade++;
                snd(S_BITE, w, .35f, 25, 1.4f);
                trick(T_WRAP);
                return;
            }
        }
        if (p.nWrap > 0) {
            vec3 prev = p.wraps[p.nWrap - 1], a = delta(prev, p.anchor), b = delta(m, p.anchor);
            if (dot(cross(a, b), p.wrapN[p.nWrap - 1]) < 0 && land.sees(m, prev)) {
                p.rope += len(a);
                p.anchor = prev;
                p.nWrap--;
                unwraps++;
            }
        }
    }

    // ------------------------------------------------------------------ what some upgrades do on their own
    void liveWire(float dt) { // everything the line passes through takes a jolt, several times a second
        wireT -= dt;
        if (wireT > 0) return;
        wireT = .15f;
        vec3 a = mid(), r = delta(p.anchor, a);
        float R = 1.2f + .4f * soft(U_WIRE), LL = tmax(dot(r, r), .01f);
        for (size_t i = 0; i < en.size(); i++) {
            Enemy& e = en[i];
            if (e.dead || e.warp > .35f || e.type == E_CAR) continue;
            vec3 c = delta(center(e), a);
            float t = clampf(dot(c, r) / LL, 0, 1);
            if (len(c - r * t) > R + EDEF[e.type].rad) continue;
            vec3 at = a + r * t;
            spark(at, V(0, 0, 0), 5, V(.5f, .8f, 1.2f), 9);
            damage(i, dmg() * .30f * up[U_WIRE], at, V(0, 0, 0));
        }
    }
    void pets(float dt) { // sidekicks fly beside you and shoot at whatever is nearest
        int n = tmin(up[U_PET], 3);
        for (int i = 0; i < n; i++) {
            static const float SIDE[3] = { .95f, -.95f, PI }; // at the edges of your view, never in the middle of it
            vec3 want = eye() + dirFrom(p.yaw + SIDE[i] + .08f * sinf(now * 1.3f + i), 0) * 2.8f + V(0, .7f + .2f * sinf(now * 2.3f + i), 0);
            if (i >= petN) {
                petPos[i] = want;
                petFire[i] = .5f + .2f * i;
            }
            vec3 d = delta(want, petPos[i]);
            petPos[i] = len(d) > 25 ? canon(want) : canon(petPos[i] + d * (1 - expf(-14 * dt)));
            petFire[i] -= dt;
            if (petFire[i] > 0) continue;
            petFire[i] = .2f;
            int best = -1;
            float bl = 60;
            for (size_t k = 0; k < en.size(); k++) {
                if (en[k].dead || en[k].warp > 0 || en[k].type == E_CAR || en[k].type == E_MINE) continue;
                float L = len(delta(center(en[k]), petPos[i]));
                if (L < bl && land.sees(petPos[i], center(en[k]))) {
                    bl = L;
                    best = (int)k;
                }
            }
            if (best < 0) continue;
            petFire[i] = .6f;
            vec3 to = delta(center(en[best]), petPos[i]);
            Trail t = { petPos[i], petPos[i] + to, 0, .08f, 3 };
            trails.push_back(t);
            snd(S_BOLT, petPos[i], .25f, 12, 1.7f);
            damage(best, dmg() * .8f * (1 + .25f * tmax(0, up[U_PET] - 3)), petPos[i] + to, norm(to));
        }
        petN = n;
    }
    // Hurled off the rope: flies until it meets something, and both are sorry.
    bool tumble(size_t i, float dt) {
        Enemy& e = en[i];
        if (e.flung <= 0) return false;
        e.flung -= dt;
        float L = len(e.vel) * dt, rad = EDEF[e.type].rad;
        vec3 d = norm(e.vel), c = center(e);
        Hit h;
        bool hit = e.flung <= 0 || land.cast(c, d, L + rad, h);
        for (size_t q = 0; q < en.size() && !hit; q++)
            if (q != i && !en[q].dead && en[q].warp <= 0 && len(delta(center(en[q]), c)) < rad + EDEF[en[q].type].rad + 1.2f) hit = true;
        e.pos = canon(e.pos + d * L);
        e.face = norm(e.face + right() * (dt * 14));
        if (!hit) return true;
        e.flung = 0;
        c = center(e);
        boom(c, 1.4f);
        float amt = dmg() * 6 * up[U_THROW];
        for (size_t q = 0; q < en.size(); q++)
            if (!en[q].dead && (q == i || len(delta(center(en[q]), c)) < 6.5f + EDEF[en[q].type].rad)) damage(q, amt, c, d);
        return true;
    }

    // ------------------------------------------------------------------ you
    void movePlayer(const Cmd& c, float dt) {
        p.yaw = wrapAngle(c.yaw);
        p.pitch = clampf(c.pitch, -1.54f, 1.54f);
        p.dashCd = tmax(0.0f, p.dashCd - dt);
        p.dashT = tmax(0.0f, p.dashT - dt);
        p.hookCd = tmax(0.0f, p.hookCd - dt);
        p.invuln = tmax(0.0f, p.invuln - dt);
        p.wallT = tmax(0.0f, p.wallT - dt);
        p.mantleT = tmax(0.0f, p.mantleT - dt);
        p.jumpBuf = c.jumpHit ? .12f : tmax(0.0f, p.jumpBuf - dt);
        p.coyote = p.ground ? .12f : tmax(0.0f, p.coyote - dt);
        vec3 f = dirFrom(p.yaw, 0), r = right(), w = f * c.fwd + r * c.side;
        float wl = len(w);
        if (wl > 1) w = w * (1 / wl);
        wl = tmin(wl, 1.0f);
        // rope
        if (c.hook && !p.hooked && !p.flying && p.hookCd <= 0 && p.hookHeld <= 0) {
            throwHook(c.hookAimSet ? c.hookAim : look());
            p.hookHeld = p.flying ? 1.0f : .18f;
        }
        if (!c.hook) {
            if (p.hooked || p.flying) letGo(true);
            p.hookHeld = 0;
        } else if (!p.hooked && !p.flying)
            p.hookHeld = tmax(0.0f, p.hookHeld - dt); // hold the button over nothing and it keeps trying
        int he = -1;
        if (p.hookEnemy >= 0) {
            for (size_t i = 0; i < en.size(); i++)
                if (en[i].id == p.hookEnemy && !en[i].dead) he = (int)i;
            if (he < 0 && (p.hooked || p.flying))
                letGo(true);
            else if (he >= 0)
                p.anchor = canon(center(en[he]));
        }
        if (p.flying) {
            p.hookT += dt;
            if (p.hookT * 260 >= p.hookDist) {
                p.flying = false;
                p.hooked = true;
                p.rope = len(delta(p.anchor, mid()));
                p.jumps = 0;
                vec3 d = norm(delta(p.anchor, mid()));
                p.vel += d * 7;
                if (p.ground) {
                    p.vel.y = tmax(p.vel.y, 5.0f);
                    p.ground = false;
                }
                snd(S_BITE, p.anchor, .8f, 40, rnd(.95f, 1.05f));
                spark(p.anchor, p.hookN, 8, V(1, .8f, .4f), 7);
            }
        }
        // jumping: ground, then off a wall, then air jumps. While on the rope space reels you in instead.
        p.reeling = p.hooked && c.jump;
        if (p.jumpBuf > 0 && !p.hooked) {
            if (p.coyote > 0) {
                p.vel.y = 10.2f;
                p.ground = false;
                p.coyote = p.jumpBuf = 0;
                ui(S_JUMP, .3f);
            } else if (p.wallT > 0) {
                p.vel = p.vel - p.wallN * tmin(0.0f, dot(p.vel, p.wallN)) + p.wallN * 8.5f;
                p.vel.y = tmax(p.vel.y + 4, 9.8f);
                p.wallT = 0;
                p.jumpBuf = 0;
                trick(T_WALL);
                ui(S_JUMP, .32f, 1.15f);
                dust(mid() - p.wallN * .4f, p.wallN, 4, V(.7f, .64f, .58f), .15f);
            } else if (p.jumps < up[U_JUMP]) {
                p.jumps++;
                p.vel.y = tmax(p.vel.y, 0.0f) * .4f + 10.5f;
                vec3 h = V(p.vel.x, 0, p.vel.z);
                float s = len(h);
                if (wl > .1f) {
                    vec3 t = mix(h, w * tmax(s, 8.0f), .55f);
                    p.vel.x = t.x;
                    p.vel.z = t.z;
                }
                p.jumpBuf = 0;
                ui(S_JUMP, .35f, 1.25f + .1f * p.jumps);
                dust(p.pos, V(0, -1, 0), 7, V(.95f, .90f, .84f), .22f);
            }
        }
        if (c.dash && up[U_DASH] && p.dashCd <= 0) {
            vec3 d = wl > .1f ? norm(w + V(0, look().y * .5f * (c.fwd > 0 ? 1 : 0), 0)) : look();
            float s = tmax(dot(p.vel, d), 0.0f);
            p.vel = d * (tmax(s, 12.0f) + 14) + V(0, 2, 0);
            p.dashCd = dashTime();
            p.dashT = .2f;
            p.invuln = .22f;
            p.ground = false;
            dashN++;
            ui(S_DASH, .45f);
        }
        if (perk[P_COMET] && p.dashT > 0) comet();
        if (p.ground) {
            float sp = 9.5f * moveK();
            vec3 h = V(p.vel.x, 0, p.vel.z);
            float s = len(h);
            if (c.slide) {
                h = h * expf(-.35f * dt);
            } else {
                float k = s > sp * 1.15f ? 3.0f : 11.0f;
                h = mix(w * sp, h, expf(-k * dt));
            }
            p.vel.x = h.x;
            p.vel.z = h.z;
            p.vel.y -= 22 * dt;
        } else {
            float acc = (p.hooked ? 17.0f : 24.0f) * moveK(), lim = (p.hooked ? 26.0f : 11.0f) * moveK();
            if (wl > .05f) {
                vec3 d = norm(w);
                float add = clampf(lim - dot(p.vel, d), 0, acc * dt);
                p.vel += d * add;
            }
            p.vel.y -= (p.hooked ? 19.0f : 21.0f) * dt;
            float s = len(p.vel), top = 44 * (1 + .06f * soft(U_MOVE)) * (perk[P_SWIFT] ? 1.12f : 1);
            if (s > top) p.vel = p.vel * (1 - (1 - top / s) * (1 - expf(-2.2f * dt)));
        }
        if (p.hooked && he < 0) wrapRope();
        if (p.hooked) {
            vec3 d = delta(p.anchor, mid());
            float L = len(d);
            d = d * (1 / tmax(L, .01f));
            float pull = p.reeling ? 34 * reelK() : 9;
            p.vel += d * (pull * dt);
            float rs = p.reeling ? 17 * reelK() : 2.5f;
            p.rope = tmin(p.rope, tmax(2.2f, L));
            p.rope = tmax(2.2f, p.rope - rs * dt);
            bool tow = he >= 0 && en[he].type == E_CAR; // a car doesn't notice you: swing under it and go where it goes
            if (up[U_WIRE]) liveWire(dt);
            if (L > p.rope) {
                float out = -dot(tow ? p.vel - en[he].vel : p.vel, d);
                if (out > 0) p.vel += d * out;
                float tight = tmin(L - p.rope, rs * dt * 2 + (L - p.rope) * .3f);
                p.vel += d * (tight * 2.0f);
            }
            if (tow) {
                if (L < 3.6f) { // reeled all the way in: off the top of it
                    p.vel = en[he].vel + V(0, 13, 0);
                    letGo(false);
                }
            } else if (he >= 0 && en[he].dead)
                letGo(false);
            else if (he >= 0) {
                Enemy& e = en[he];
                {
                    vec3 rv = p.vel - e.vel;
                    float rs2 = len(rv), k = p.reeling ? 7.5f : 4.0f;
                    if (rs2 > 1) p.vel = e.vel + mix(d * rs2, rv, expf(-k * dt));
                } // a line on something alive pulls you in instead of swinging you round it
                if (e.type != E_LANCER && !isBoss(e.type)) e.vel += d * (-14 * dt);
                if (p.weapon != W_SHIELD && L < 3.4f + EDEF[e.type].rad) {
                    p.vel = p.vel * .55f + V(0, 9, 0);
                    damage(he, dmg() * 2.5f, center(e), d);
                    letGo(false);
                }
            } else if (L < 2.4f && p.reeling)
                p.vel = p.vel * expf(-6 * dt);
        }
        // move in small steps so nothing is ever tunnelled through
        float sp = len(p.vel);
        int n = (int)ceilf(sp * dt / .22f);
        n = tmax(1, tmin(n, 30));
        bool was = p.ground;
        p.ground = false;
        float vy0 = p.vel.y;
        for (int i = 0; i < n; i++) {
            p.pos += p.vel * (dt / n);
            for (int b = 0; b < 3; b++) {
                float y = b == 0 ? .42f : b == 1 ? .95f : 1.5f;
                vec3 q = p.pos + V(0, y, 0);
                vec3 q0 = q;
                land.push(q, .42f, [&](vec3 m) {
                    float v = dot(p.vel, m);
                    if (v < 0) p.vel += m * -v;
                    if (m.y > .62f)
                        p.ground = true;
                    else if (fabsf(m.y) < .55f) {
                        p.wallT = .16f;
                        p.wallN = m;
                        if (c.fwd > 0 && p.mantleT <= 0 && b < 2 && dot(f, m) < -.3f) {
                            Hit h;
                            vec3 o = p.pos + f * .95f + V(0, 2.1f, 0);
                            if (land.freeAt(o, .3f) && land.cast(o, V(0, -1, 0), 2.0f, h) && h.n.y > .7f && h.t < 1.95f) {
                                p.vel.y = tmax(p.vel.y, 8.2f);
                                p.vel += f * 2;
                                p.mantleT = .35f;
                            }
                        }
                    }
                });
                p.pos += q - q0;
            }
        }
        if (was && !p.ground && vy0 <= 0.5f && !p.hooked) {
            Hit h;
            if (land.cast(p.pos + V(0, .5f, 0), V(0, -1, 0), .85f, h) && h.n.y > .7f) {
                p.pos.y -= h.t - .5f;
                p.ground = true;
                p.vel.y = 0;
            }
        } // stick to slopes
        if (p.ground) {
            if (!was) {
                float v = -vy0;
                if (v > 5) {
                    ui(S_LAND, clampf(v / 30, .1f, .6f));
                    p.landDip = tmin(1.0f, v / 26);
                }
                if (perk[P_CANNON] && v > 18) cannonball(v);
            }
            p.jumps = 0;
            p.groundT += dt;
            p.airT = 0;
            p.step += len(V(p.vel.x, 0, p.vel.z)) * dt;
            if (p.step > 2.6f && !c.slide) {
                p.step = 0;
                ui(S_STEP, .16f, rnd(.85f, 1.15f));
            }
            if (!perk[P_LAND])
                flow = 0;
            else
                flow = was ? tmax(0.0f, flow - dt * 1.5f) : flow * .8f;
            endChain();
        } else {
            p.groundT = 0;
            p.airT += dt;
            airTotal += dt;
            if (perk[P_REGROW] && p.hp < maxHp() * .5f) p.hp += dt * 1.2f;
            if (sp > 9) addFlow(dt * .055f);
        }
        bestFlow = tmax(bestFlow, flow);
        if (p.pos.y < FALL_Y) {
            falls++;
            dust(p.pos, V(0, 1, 0), 24, V(1, .92f, .84f), 1.6f);
            p.pos.y = FALL_Y;
            letGo(false);
            p.vel = V(p.vel.x * .35f, perk[P_DRAFT] ? 66.0f : 58.0f, p.vel.z * .35f);
            p.jumps = 0;
            ui(S_FALL, .8f);
            hurt(perk[P_DRAFT] ? 11.0f : 22.0f, p.pos - V(0, 10, 0), "the sky");
            p.invuln = .8f;
        } // the updraft throws you back, for a price
        dist += len(p.vel) * dt;
        topSpeed = tmax(topSpeed, len(p.vel));
        p.pos = canon(p.pos);
        // weapons
        p.fireBuf = c.fireHit ? .14f : tmax(0.0f, p.fireBuf - dt);
        if (p.breakT > 0)
            p.breakT = tmax(0.0f, p.breakT - dt);
        else
            p.stam = tmin(1.0f, p.stam + dt * .30f);
        p.lungeCd = tmax(0.0f, p.lungeCd - dt);
        p.blockFx = tmax(0.0f, p.blockFx - dt * 4);
        p.guard = damp(p.guard, p.weapon == W_SHIELD && c.fire ? 1.0f : 0.0f, 16, dt);
        lock = p.weapon == W_MISSILE ? pickTarget(eye(), look(), .42f, 150) : -1;
        if (p.reloadT > 0) {
            p.reloadT -= dt;
            if (p.reloadT <= 0) {
                p.reloadT = 0;
                if (p.weapon == W_MISSILE)
                    p.missiles = rack();
                else
                    p.ammo = magSize();
            }
        } else if (c.reload)
            startReload();
        else if (p.weapon == W_REVOLVER) {
            if (p.fireBuf > 0 && now >= p.nextFire) {
                p.fireBuf = 0;
                if (p.ammo > 0)
                    shootRevolver();
                else
                    startReload();
            }
        } else if (p.weapon == W_SHOTGUN) {
            if ((c.fire || p.fireBuf > 0) && now >= p.nextFire) {
                p.fireBuf = 0;
                if (p.ammo > 0)
                    shootShotgun();
                else
                    startReload();
            }
        } else if (p.weapon == W_RIFLE) {
            if (c.fire && now >= p.nextFire) {
                if (now - p.nextFire > .1f) p.nextFire = now;
                for (int q = 0; q < 4 && now >= p.nextFire && p.ammo > 0; q++) shoot();
                if (p.ammo <= 0) startReload();
            }
        } else if (p.weapon == W_MISSILE) {
            if (c.fire && now >= p.nextFire) {
                if (p.missiles > 0)
                    launch();
                else
                    startReload();
            }
        }
        if (p.weapon == W_SHIELD) {
            vec3 lk = look();
            if (c.fireHit && p.lungeCd <= 0) {
                p.lungeCd = lungeTime();
                float in = dot(p.vel, lk);
                p.vel += lk * tmax(9.0f, 21 - tmax(in, 0.0f));
                p.vel.y += 1.5f;
                p.ground = false;
                ui(S_DASH, .4f, 1.15f);
            }
            for (size_t i = 0; i < en.size(); i++) {
                Enemy& e = en[i];
                e.ramT = tmax(0.0f, e.ramT - dt);
                if (e.dead || e.warp > 0 || e.ramT > 0) continue;
                vec3 d = delta(center(e), mid());
                float L = len(d);
                if (L > EDEF[e.type].rad + 3.0f + len(p.vel) * dt) continue;
                d = d * (1 / tmax(L, .01f));
                if (dot(d, lk) < .15f) continue;
                vec3 rv = p.vel - e.vel;
                float cl = dot(rv, d), hit = tmax(cl, len(rv) * .85f);
                if (cl > 1.5f && hit > 8) ram(i, d, hit);
            }
        }
    }

    // ------------------------------------------------------------------ them
    void introduce(int type) {
        if (!seen[type] && EDEF[type].tip[0]) {
            seen[type] = true;
            if (isBoss(type)) {
                bossTip = type;
                bossTipT = 7;
            } else {
                if (tipN < 4) tipQ[tipN++] = type;
            }
        }
    }
    bool spawnAt(int type, vec3 at, vec3 v, bool minion) {
        if (en.size() > 70) return false;
        Enemy e = {};
        e.type = type;
        e.id = nextId++;
        e.seed = rnd(0, 100);
        e.minion = minion;
        e.pos = canon(at);
        e.vel = v;
        e.maxHp = e.hp = EDEF[type].hp * (type == E_MINE ? 1 : eHp());
        e.fire = rnd(1, 2);
        e.face = e.aim = norm(v);
        en.push_back(e);
        return true;
    }
    bool spawn(int type, bool elite) {
        Enemy e = {};
        e.type = type;
        e.id = nextId++;
        e.elite = elite;
        e.seed = rnd(0, 100);
        bool ok = false;
        vec3 fv = norm(V(p.vel.x, 0, p.vel.z));
        float bias = len(p.vel) > 8 ? yawOf(fv) : p.yaw;
        if (type == E_LANCER) {
            for (int k = 0; k < 60 && !ok; k++) {
                vec3 q = land.perch[rnd32(g_rng) % land.perch.size()];
                vec3 d = delta(q, p.pos);
                float L = len(d);
                if (L < 28 || L > 105) continue;
                if (!land.freeAt(q + V(0, 1.45f, 0), 1.0f)) continue;
                bool used = false;
                for (size_t i = 0; i < en.size(); i++)
                    if (len(delta(en[i].pos, q)) < 6) used = true;
                if (used) continue;
                e.pos = q;
                ok = true;
            }
        } else
            for (int k = 0; k < 60 && !ok; k++) {
                float a = bias + rnd(-1.5f, 1.5f), L = rnd(48, 95);
                vec3 q = p.pos + V(sinf(a) * L, rnd(-14, 24), -cosf(a) * L);
                q.y = clampf(q.y, -40, 62);
                if (land.freeAt(q, EDEF[type].rad * 1.4f + .6f)) {
                    e.pos = canon(q);
                    ok = true;
                }
            }
        if (!ok) return false;
        introduce(type);
        e.maxHp = e.hp = EDEF[type].hp * (isBoss(type) ? bossHpK() : eHp()) * (elite ? 2.2f : 1);
        e.mode = isBoss(type) ? 4 : 0;
        e.fire = rnd(1.2f, 2.6f);
        e.warp = .7f;
        e.face = norm(delta(p.pos, e.pos));
        e.aim = e.face;
        en.push_back(e);
        Glow g = { center(e), 0, .7f, 3.0f * EDEF[type].scale, V(.5f, .8f, .2f) };
        glows.push_back(g);
        snd(S_WARP, e.pos, .5f, 25, isBoss(type) ? .5f : 1.1f);
        return true;
    }
    void fireBolt(vec3 from, vec3 d, float sp, float dm, float size, float home = 0) {
        Bolt b = { from, d * sp, 5, dm, size, home };
        if (bolts.size() < 500) bolts.push_back(b);
    }
    void think(size_t i, float dt) {
        Enemy& e = en[i];
        e.age += dt;
        e.flash = tmax(0.0f, e.flash - dt * 9);
        if (e.warp > 0) {
            e.warp -= dt;
            e.shield = (e.type == E_KING || e.type == E_SWARM) && e.mode != 1;
            return;
        }
        if (tumble(i, dt)) return;
        const EDef& k = EDEF[e.type];
        vec3 c = center(e), to = delta(mid(), c);
        float L = len(to);
        vec3 d = to * (1 / tmax(L, .01f));
        if (e.type == E_CAR) { // drives its lane and stops for nobody
            e.ramT = tmax(0.0f, e.ramT - dt);
            e.vel = e.aim * 27;
            e.pos = canon(e.pos + e.vel * dt);
            e.face = e.aim;
            if (L < 2.6f && e.ramT <= 0 && !dead && p.hookEnemy != e.id) {
                e.ramT = 1;
                hurt(k.dmg * eDmg(), c, "a car");
                p.vel = e.vel * 1.1f + V(0, 8, 0);
            }
            for (size_t q = 0; q < en.size(); q++)
                if (!en[q].dead && en[q].type != E_CAR && en[q].type != E_MINE && !isBoss(en[q].type) && en[q].warp <= 0 &&
                    len(delta(center(en[q]), c)) < 2 + EDEF[en[q].type].rad)
                    damage(q, 90 * eHp(), c, e.aim);
            Hit h;
            if (e.age > 9 || land.cast(c, e.aim, 3, h)) {
                e.dead = true;
                if (e.age <= 9) boom(c, 1.2f);
            }
            return;
        }
        bool see = L < 150 && land.sees(c, mid());
        e.blind = see ? 0 : e.blind + dt;
        float pace = ePace() * (e.elite ? 1.2f : 1), dm = k.dmg * eDmg() * (e.elite ? 1.35f : 1);
        if (e.type == E_MINE) {
            e.vel = e.vel * expf(-3 * dt);
            e.pos = canon(e.pos + e.vel * dt + V(0, sinf(e.age * 2 + e.seed) * .2f * dt, 0));
            if (e.charge >= 9) {
                blowMine(i, true);
                return;
            }
            if (e.age > .8f && L < (e.link ? 5.0f : 3.4f) && !dead) {
                if (e.charge == 0) snd(S_CHARGE, c, .5f, 12, 2.2f);
                e.charge += dt * (e.link ? 30 : 4);
                e.flash = 1;
                if (e.charge > 1) blowMine(i, false);
            } else if (e.charge > 0) {
                e.charge += dt * 4;
                if (e.charge > 1) blowMine(i, false);
            }
            if (e.age > 22) e.dead = true;
            return;
        }
        bool tied =
            e.link && (e.type == E_GNAT || e.type == E_DRONE); // a guard or a drone goes where its boss goes, however far you are
        if (!tied && ((e.blind > 9 && L > 45) || L > 175)) {
            if (k.boss || k.big) {
                for (int q = 0; q < 30; q++) {
                    float a = rnd(-PI, PI);
                    vec3 n = p.pos + V(sinf(a) * 60, rnd(0, 20), -cosf(a) * 60);
                    n.y = clampf(n.y, -35, 55);
                    if (land.freeAt(n, k.rad * 1.4f)) {
                        for (size_t z = 0; z < en.size(); z++)
                            if (!en[z].dead && en[z].link == e.id && (en[z].type == E_GNAT || en[z].type == E_DRONE)) {
                                en[z].pos = canon(n + delta(en[z].pos, e.pos));
                                en[z].blind = 0;
                                en[z].warp = .7f;
                            }
                        e.pos = canon(n);
                        e.blind = 0;
                        e.warp = .7f;
                        break;
                    }
                }
            } else {
                e.dead = true;
                spawnT = tmin(spawnT, .3f);
            }
            return;
        } // lost you: it will be back somewhere better
        if (e.type == E_LANCER) {
            vec3 want = norm(to + p.vel * .04f);
            float turn = e.charge > .80f ? 0 : 5.0f * pace;
            e.aim = norm(mix(e.aim, want, 1 - expf(-turn * dt)));
            e.face = e.aim;
            if (e.charge > 0) {
                if (e.charge < .80f && !see) {
                    e.charge = 0;
                    e.fire = .8f;
                } else {
                    e.charge += dt / (1.25f / pace);
                    if (e.charge >= 1) {
                        e.charge = 0;
                        e.fire = rnd(1.6f, 2.6f) / pace;
                        vec3 o = c + e.aim * 1.6f;
                        Hit h;
                        float T = land.cast(o, e.aim, 170, h) ? h.t : 170;
                        vec3 m = o + delta(mid(), o);
                        vec3 a = m - V(0, .6f, 0), b = m + V(0, .6f, 0);
                        float bt = clampf(dot(m - o, e.aim), 0, T);
                        vec3 q = o + e.aim * bt;
                        vec3 cl = V(m.x, clampf(q.y, a.y, b.y), m.z);
                        if (len(cl - q) < .62f) hurt(dm, o, "lancer");
                        Trail t = { o, o + e.aim * T, 0, .28f, 1 };
                        trails.push_back(t);
                        snd(S_LASER, o, .8f, 45, rnd(.95f, 1.05f));
                        if (T < 170) spark(o + e.aim * T, h.n, 10, V(.8f, 1, .3f), 9);
                    }
                }
            } else {
                e.fire -= dt;
                if (e.fire <= 0 && see && L < 125) {
                    e.charge = .001f;
                    snd(S_CHARGE, c, .5f, 30, pace);
                }
            }
            return;
        }
        vec3 goal = V(0, 0, 0);
        float maxV = 12, acc = 16;
        if (e.type == E_GNAT) {
            float R = 17 + fmodf(e.seed, 9.0f);
            vec3 sd = norm(cross(d, V(0, 1, 0)));
            float s = fmodf(e.seed, 2.0f) < 1 ? 1.0f : -1.0f;
            goal = d * ((L - R) * .9f) + sd * (s * 7 * sinf(e.age * .7f + e.seed)) +
                   V(0, 2.5f * sinf(e.age * 1.3f + e.seed) + (to.y > -2 ? 2.0f : 0), 0) + p.vel * .35f;
            maxV = (L > 45 ? 25 : 14) * sqrtf(pace);
            acc = 26;
            e.fire -= dt;
            if (e.fire <= 0 && see && L < 75) {
                float sp = 34 * sqrtf(pace);
                vec3 a = norm(to + p.vel * (L / sp * rnd(.35f, .95f)) + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (L * .035f));
                fireBolt(c + a * 1.1f, a, sp, dm, .22f);
                snd(S_BOLT, c, .4f, 22, rnd(.9f, 1.1f));
                e.burst++;
                e.fire = (threat >= 6 && e.burst % 3 ? .16f : rnd(1.5f, 2.4f) / pace);
            }
        }
        if (e.type == E_WASP) {
            goal = d * 60 + p.vel * .5f;
            maxV = (21 + 1.1f * tmin(threat, 16)) * (e.elite ? 1.15f : 1);
            acc = 34 * pace;
            if (L < 2.3f) {
                e.dead = true;
                boom(c, 1.2f);
                hurt(dm, c, "wasp");
                p.vel += d * 9 + V(0, 4, 0);
                return;
            }
        }
        if (e.type == E_THIEF) { // away from you, round whatever is in the way, slower when it thinks it has lost you
            vec3 away = -d, flat = norm(V(away.x, 0, away.z)), sd = V(-flat.z, 0, flat.x);
            vec3 want = flat + sd * (.8f * sinf(e.age * .9f + e.seed)) + V(0, (14 - e.pos.y) * .02f + .25f * sinf(e.age * 1.7f), 0);
            Hit h;
            if (land.cast(c, norm(want), 26, h)) want = want + h.n * (1.6f * (1 - h.t / 30)) + sd * (sinf(e.seed) > 0 ? .8f : -.8f);
            goal = norm(want) * 60;
            maxV = L < 30 ? 27.0f : L < 60 ? 22.0f : 12.0f;
            acc = 44;
        }
        if (e.type == E_SHEARS) { // goes for the rope, not for you
            e.fire -= dt;
            if (p.hooked && e.fire <= 0) {
                vec3 a = mid(), r = delta(p.anchor, a), m = c - a;
                m = delta(c, a);
                float RL = tmax(len(r), .1f), t = clampf(dot(m, r) / (RL * RL), .18f, .92f);
                vec3 q = r * t - m;
                float D = len(q);
                goal = q * 4 + p.vel * .8f;
                maxV = (25 + .5f * tmin(threat, 20)) * (e.elite ? 1.2f : 1);
                acc = 46;
                e.aim = q * (1 / tmax(D, .01f));
                if (D < 1.5f) {
                    if (e.charge == 0) snd(S_CHARGE, c, .6f, 25, 1.9f);
                    e.charge += dt / .42f;
                    e.flash = .5f + .5f * sinf(e.age * 50);
                    if (e.charge >= 1) {
                        letGo(false);
                        p.hookCd = .25f;
                        p.hookHeld = .25f;
                        e.charge = 0;
                        e.fire = 3.2f / pace;
                        spark(c, V(0, 0, 0), 14, V(1, .8f, .4f), 9);
                        snd(S_BITE, c, 1, 40, 1.5f);
                        pop(V(.74f, 1, .22f), 0, "rope cut");
                        flow = tmax(0.0f, flow - .15f);
                    }
                } else
                    e.charge = tmax(0.0f, e.charge - dt * 2);
            } else {
                e.charge = 0;
                vec3 sd = norm(cross(d, V(0, 1, 0)));
                goal = d * ((L - 15) * 1.2f) + sd * (9 * sinf(e.age * .9f + e.seed)) + V(0, 5, 0) + p.vel * .6f;
                maxV = 21;
                acc = 28;
            }
        }
        if (e.type == E_SOWER) { // gets in front of you and drops things
            vec3 pv = V(p.vel.x, p.vel.y * .3f, p.vel.z);
            float pl = len(pv);
            vec3 ah = pl > 5 ? pv * (1 / pl) : look();
            vec3 want = to + ah * (26 + pl * .5f) + V(0, 2, 0);
            goal = want * 1.1f + p.vel * .7f;
            maxV = 27 * sqrtf(pace);
            acc = 32;
            e.fire -= dt;
            if (e.fire <= 0 && L < 70 && see) {
                e.fire = 1.7f / pace;
                int m = 0;
                for (size_t q = 0; q < en.size(); q++) m += en[q].type == E_MINE;
                if (m < 22) {
                    vec3 at = c + V(0, -1.3f, 0), v = V(rnd(-3, 3), -2, rnd(-3, 3));
                    snd(S_DRY, c, .7f, 20, .6f);
                    spawnAt(E_MINE, at, v, true);
                    return;
                }
            }
        }
        if (e.type == E_HIVE) { // keeps its distance and keeps hatching
            vec3 sd = norm(cross(d, V(0, 1, 0)));
            goal = d * ((L - 46) * .5f) + sd * (4 * sinf(e.age * .3f + e.seed)) + V(0, (to.y + 6) * .4f, 0);
            maxV = L > 80 ? 18.0f : 7.0f;
            acc = 10;
            e.fire -= dt;
            if (e.fire <= 0 && L < 110) {
                e.fire = 4.6f / pace;
                int m = 0;
                for (size_t q = 0; q < en.size(); q++) m += en[q].minion && en[q].type == E_WASP;
                if (m < 4 + threat / 8) {
                    vec3 at = c;
                    snd(S_WARP, c, .6f, 30, 1.8f);
                    e.flash = 1;
                    for (int q = 0; q < 2; q++) {
                        float a = rnd(0, 2 * PI);
                        vec3 o = V(cosf(a), .3f, sinf(a));
                        spawnAt(E_WASP, at + o * 2.4f, o * 9, true);
                    }
                    return;
                }
            }
        }
        if (e.type == E_SHEPHERD) { // stands behind the flock
            vec3 cen = V(0, 0, 0);
            int m = 0;
            for (size_t q = 0; q < en.size() && m < 3 + (e.elite ? 2 : 0); q++)
                if (q != i && !en[q].dead && en[q].type != E_MINE && en[q].type != E_CAR && en[q].type != E_THIEF &&
                    EDEF[en[q].type].base != E_SHEPHERD && !isBoss(en[q].type)) {
                    vec3 o = delta(center(en[q]), c);
                    if (len(o) < 38) {
                        en[q].shield = true;
                        cen += o;
                        m++;
                    }
                }
            if (m) cen = cen * (1.0f / m);
            goal = (m ? cen - d * 11 : d * (L - 34)) * 1.1f +
                   d * (L < 24   ? -16.0f
                        : L > 52 ? 14.0f
                                 : 0) +
                   V(0, 2 * sinf(e.age + e.seed), 0) + p.vel * .4f;
            maxV = (L > 60 ? 24 : 14) * sqrtf(pace);
            acc = 22;
        }
        if (e.type == E_KEEPER) { // three moods, depending on how much of it is left
            float q = e.hp / e.maxHp;
            int mood = q > .66f ? 0 : q > .33f ? 1 : 2;
            goal = d * ((L - 32) * .6f) + norm(cross(d, V(0, 1, 0))) * (6 * sinf(e.age * .25f)) + V(0, (to.y + 8) * .5f, 0) +
                   p.vel * .25f;
            maxV = L > 75 ? 24.0f : 9.0f;
            acc = 13;
            e.fire -= dt;
            if (e.fire <= 0 && see) {
                int b = e.burst++;
                vec3 u = norm(cross(d, V(.02f, 1, .01f))), w = cross(u, d);
                float sp = 27 * sqrtf(pace);
                vec3 ld = norm(lead(c, sp, k.rad) + spread(.02f + .045f * (1 - tmin(1.0f, threat / 16.0f))));
                if (mood == 0 || b % 3 == 0) {
                    int n = 12 + mood * 3;
                    fireBolt(c + ld * k.rad, ld, sp, dm, .34f);
                    for (int z = 0; z < n; z++) {
                        float a = 2 * PI * z / n + b * .31f;
                        vec3 v = norm(ld + (u * cosf(a) + w * sinf(a)) * (.12f + .05f * (z & 1)));
                        fireBolt(c + v * k.rad, v, sp, dm, .34f);
                    }
                    e.fire = (1.25f - .2f * mood) / pace;
                } else if (b % 3 == 1) {
                    for (int z = 0; z < 5 + mood * 2; z++) {
                        vec3 v = norm(to + p.vel * (L / (sp * 1.5f) * (.2f + .2f * z)));
                        fireBolt(c + v * k.rad, v, sp * 1.5f, dm, .28f);
                    }
                    e.fire = .9f / pace;
                } else {
                    e.fire = 1.6f / pace;
                    snd(S_WARP, c, .8f, 60, .7f);
                    int kind = mood == 1 ? E_SHEARS : (b / 3) % 2 ? E_SOWER : E_WASP;
                    int al = 0;
                    for (size_t z = 0; z < en.size(); z++) al += en[z].minion && en[z].type != E_MINE;
                    if (al < 6) {
                        vec3 at = c;
                        float rd = k.rad;
                        spawnAt(kind, at + u * (rd + 2), u * 12, true);
                        spawnAt(kind, at - u * (rd + 2), u * -12, true);
                        return;
                    }
                }
                snd(S_BOLT, c, .9f, 45, .5f);
            }
        }
        if (e.type == E_BELL) {
            goal = d * ((L - 20) * .7f) + V(0, (to.y + 4) * .5f, 0);
            maxV = (L > 60 ? 19 : 7.5f) * sqrtf(pace);
            acc = 10;
            e.fire -= dt;
            if (e.fire <= 0 && see) {
                vec3 u = norm(cross(d, V(0.02f, 1, 0.01f))), w = cross(u, d);
                float sp = 23 * sqrtf(pace), ph = e.burst * .35f;
                vec3 ld = norm(to + p.vel * (L / sp * .6f));
                for (int q = 0; q < 8; q++) {
                    float a = 2 * PI * q / 8 + ph;
                    vec3 v = norm(ld + (u * cosf(a) + w * sinf(a)) * .11f);
                    fireBolt(c + v * k.rad, v, sp, dm, .28f);
                }
                fireBolt(c + ld * k.rad, ld, sp * 1.15f, dm, .3f);
                snd(S_BOLT, c, .8f, 35, .55f);
                e.fire = 2.5f / pace;
                e.burst++;
            }
        }
        if (k.boss || e.type == E_DRONE || (e.type == E_GNAT && e.link)) {
            if (bossBrain(i, dt, goal, maxV, acc)) return;
            if (k.boss && e.blind > 2.5f) {
                goal = to + V(0, 4, 0);
                maxV = tmax(maxV, 22.0f);
                acc = tmax(acc, 18.0f);
            }
        } // a boss that has lost sight of you comes and finds you
        vec3 g;
        float gl;
        vec3 wv = goal;
        float wl = len(wv);
        if (wl > maxV) wv = wv * (maxV / wl);
        if (!see && e.type != E_WASP && e.type != E_SHEARS)
            wv += V(0, (e.pos.y > 10 ? -1 : 1) * 5.0f, 0) + norm(cross(d, V(0, 1, 0))) * (sinf(e.seed * 7 + e.age * .4f) * 9);
        g = wv - e.vel;
        gl = len(g);
        if (p.hooked && p.hookEnemy == e.id && !k.boss) acc *= .35f;
        if (gl > acc * dt) g = g * (acc * dt / gl);
        e.vel += g;
        for (size_t j = 0; j < en.size(); j++)
            if (j != i && !en[j].dead) {
                vec3 s = delta(e.pos, en[j].pos);
                float q = len(s), m = k.rad + EDEF[en[j].type].rad + .8f;
                if (q < m && q > .01f) e.vel += s * ((m - q) / q * 12 * dt);
            }
        vec3 q = e.pos + e.vel * dt;
        bool hitw = false;
        land.push(q, k.rad * .9f, [&](vec3 n) {
            float v = dot(e.vel, n);
            if (v < 0) e.vel += n * (-v * 1.4f);
            hitw = true;
        });
        if (hitw && (e.type == E_WASP || e.type == E_SHEARS)) {
            vec3 s = norm(cross(d, V(0, 1, 0)));
            e.vel += s * (sinf(e.seed) > 0 ? 22 * dt : -22 * dt) + V(0, -14 * dt, 0);
        }
        if (q.y < -55) e.vel.y += 30 * dt;
        e.pos = canon(q);
        vec3 fw = k.base == E_WASP || k.base == E_SOWER || k.base == E_THIEF ? (len(e.vel) > .5f ? norm(e.vel) : d)
                  : e.type == E_HORNET                            ? e.aim
                  : e.type == E_FURNACE && e.mode                 ? dirFrom(e.aim.x, e.aim.y)
                  : e.type == E_SHEARS && p.hooked && e.fire <= 0 ? e.aim
                                                                  : d;
        e.face = norm(mix(e.face, fw, 1 - expf(-8 * dt)));
    }
    // ------------------------------------------------------------------ the bosses. Each one is its enemy, grown up, with one idea of its own.
    int countWhere(int type, int link) const {
        int n = 0;
        for (size_t q = 0; q < en.size(); q++) n += !en[q].dead && en[q].type == type && (link < 0 || en[q].link == link);
        return n;
    }
    void ringAt(vec3 c, vec3 d, vec3 ld, int n, float spread, float sp, float dm, float size, float ph) {
        fireBolt(c + ld * 1.5f, ld, sp, dm, size);
        vec3 u = norm(cross(d, V(.02f, 1, .01f))), w = cross(u, d);
        for (int q = 0; q < n; q++) {
            float a = 2 * PI * q / n + ph;
            vec3 v = norm(ld + (u * cosf(a) + w * sinf(a)) * spread);
            fireBolt(c + v * 1.5f, v, sp, dm, size);
        }
    }
    // Aim at where you will be, counting the way you are turning. Circling a boss at a steady speed is exactly what this hits.
    vec3 ahead(vec3 m,
               float t) const { // where you'll be in t seconds: if you're turning, carry the turn on round the circle you're on
        vec3 v = p.vel, a = pAcc;
        float v2 = dot(v, v), a2 = dot(a, a);
        if (v2 < 9 || a2 < 4) return m + v * t + a * (.5f * t * t);
        vec3 an = v * (dot(a, v) / v2), ac = a - an;
        float c2 = dot(ac, ac);
        if (c2 < 4) return m + v * t + a * (.5f * t * t);
        vec3 toC = ac * (v2 / c2);
        float R = len(toC);
        if (R > 400) return m + v * t + a * (.5f * t * t);
        vec3 r0 = toC * -1.0f, n = norm(cross(r0, v));
        float w = sqrtf(v2) / R * t;
        vec3 along = an * (.5f * t * t);
        return m + toC + r0 * cosf(w) + cross(n, r0) * sinf(w) + along;
    }
    vec3 lead(vec3 from, float sp, float muzzle = 0) const {
        vec3 m = delta(mid(), from);
        float t = tmax(0.0f, len(m) - muzzle) / sp;
        for (int q = 0; q < 4; q++) t = tmax(0.0f, len(ahead(m, t)) - muzzle) / sp;
        return norm(ahead(m, t));
    } // muzzle: shots start this far out from the centre
    float power() const {
        return (1 + .25f * soft(U_DMG)) * sqrtf(1 + .18f * soft(U_RATE)) * (1 + .08f * up[U_SPLIT]) * (1 + .08f * up[U_PET]);
    } // how hard you hit, against a fresh start
    float bossHpK() const {
        return powf(power(), .75f) * (uncapped() ? sqrtf(eHp()) : 1 + .03f * (threat - 1));
    } // bosses keep up with your upgrades
    void wave(vec3 c, vec3 n, float sp, float maxR, float band, float dm, vec3 col) {
        Wave w = { c, norm(n), col, 0, sp, maxR, band, dm, false };
        if (waves.size() < 24) waves.push_back(w);
        snd(S_BOOM, c, .9f, 120, .42f);
    }
    void tickWaves(float dt) {
        for (size_t i = 0; i < waves.size();) {
            Wave& w = waves[i];
            float r0 = w.r;
            w.r += w.sp * dt;
            if (!w.hit && !dead) {
                vec3 m = delta(mid(), w.c);
                float h = dot(m, w.n);
                vec3 pl = m - w.n * h;
                float R = len(pl);
                if (R > r0 - 1.0f && R < w.r + 1.0f) {
                    if (fabsf(h) < w.band) {
                        w.hit = true;
                        hurt(w.dmg, w.c, "a ring", true);
                        p.vel += pl * (9 / tmax(R, .1f)) + w.n * (h > 0 ? 3.0f : -3.0f);
                    } else if (fabsf(h) < w.band + 2.5f) {
                        w.hit = true;
                        trick(T_CLOSE);
                    }
                }
            }
            if (w.r > w.maxR) {
                waves[i] = waves.back();
                waves.pop_back();
            } else
                i++;
        }
    }
    vec3 tilted(float a, float tilt) const { return norm(V(cosf(a) * tilt, 1, sinf(a) * tilt)); }
    vec3 atYou(vec3 c) const {
        vec3 d = norm(delta(mid(), c)), sd = norm(cross(d, V(0, 1, 0)));
        return norm(cross(sd, d));
    } // a ring whose plane runs through you
    bool beamHits(vec3 o, vec3 b, float T, float r) const {
        vec3 m = delta(mid(), o);
        float along = clampf(dot(m, b), 0, T);
        return len(m - b * along) < r;
    }
    int find(int id) const {
        for (size_t q = 0; q < en.size(); q++)
            if (!en[q].dead && en[q].id == id) return (int)q;
        return -1;
    }

    // ------------------------------------------------------------------ the bosses. Each one is its enemy grown up, with one trick that circling won't beat,
    // and one moment it leaves itself open. Outside that moment they're armoured. Returns true when it has moved itself.
    bool bossBrain(size_t i, float dt, vec3& goal, float& maxV, float& acc) {
        Enemy& e = en[i];
        const EDef& k = EDEF[e.type];
        vec3 c = center(e), to = delta(mid(), c);
        float L = len(to);
        vec3 d = to * (1 / tmax(L, .01f)), sd = norm(cross(d, V(0, 1, 0)));
        bool see = L < 170 && land.sees(c, mid());
        float pace = ePace(), dm = k.dmg * eDmg(), hp = e.hp / e.maxHp, sp = 27 * sqrtf(pace);
        vec3 ld = norm(lead(c, sp, k.rad) +
                       spread(.02f + .045f * (1 - tmin(1.0f, threat / 16.0f)))); // good aim, not perfect, and worse early on
        e.modeT -= dt;
        e.open = tmax(0.0f, e.open - dt);
        e.fire -= dt;
        const vec3 LIMEC = V(.75f, 1.0f, .25f), HOT = V(1.0f, .55f, .2f), ICE = V(.5f, .85f, 1.0f), VIO = V(.8f, .45f, 1.0f);
        auto tell = [&](float before) {
            if (e.modeT < before && e.modeT > 0) e.flash = tmax(e.flash, .5f + .5f * sinf(e.age * 40));
        };
        switch (e.type) {
        case E_GNAT: { // a shepherd king's guard: circles its king on a tether you can see. stuck out of your sight, it goes back to its king
            int kg = find(e.link);
            if (kg < 0) {
                e.link = 0;
                return false;
            }
            if (e.blind > 6) {
                e.blind = 0;
                e.warp = .7f;
                e.vel = V(0, 0, 0);
                e.pos = canon(en[kg].pos + norm(delta(mid(), en[kg].pos)) * 6);
                return true;
            }
            float a = e.age * 1.3f + e.seed;
            vec3 want = delta(en[kg].pos + V(cosf(a) * 9, 2 * sinf(a * 1.7f), sinf(a) * 9), e.pos);
            goal = want * 3;
            maxV = 30;
            acc = 60;
            return false;
        }
        case E_MOTHER: { // fans of fire, and every few seconds a ring of her young you have to clear. after the ring she is open
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 5;
            }
            goal = d * ((L - 30) * .7f) + sd * (10 * sinf(e.age * .4f)) + V(0, (to.y + 6) * .5f, 0) + p.vel * .3f;
            maxV = L > 70 ? 26.0f : 12.0f;
            acc = 14;
            tell(1.0f);
            if (e.fire <= 0 && see && e.open <= 0) {
                int n = hp < .5f ? 7 : 5;
                for (int q = 0; q < n; q++) {
                    float a = (q - (n - 1) * .5f) * .07f;
                    vec3 v = norm(ld + sd * a);
                    fireBolt(c + v * k.rad, v, sp * 1.15f, dm, .3f);
                }
                snd(S_BOLT, c, .8f, 40, .6f);
                e.fire = 1.3f / pace;
            }
            if (e.modeT <= 0) {
                e.modeT = hp < .5f ? 6.5f : 8.5f;
                wave(c, atYou(c), 24, 80, 2.2f, dm * 1.5f, LIMEC);
                if (hp < .5f) wave(c, tilted(e.age, .55f), 20, 80, 2.2f, dm * 1.5f, LIMEC);
                e.open = 3;
                if (countWhere(E_GNAT, -1) < 6)
                    for (int q = 0; q < 3; q++) {
                        float a = 2 * PI * q / 3;
                        vec3 o = V(cosf(a), .2f, sinf(a));
                        spawnAt(E_GNAT, c + o * (k.rad + 2), o * 10, true);
                    }
            }
            return false;
        }
        case E_HORNET: { // it reads where you're going and dives there. make it hit a wall and it's dazed and open
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 2.4f;
            }
            if (e.mode == 0) {
                goal = d * ((L - 34) * .8f) + sd * 14 + V(0, (to.y + 5) * .5f, 0) + p.vel * .5f;
                maxV = 24;
                acc = 30;
                float ds = (44 + 12 * (1 - hp)) * sqrtf(pace);
                e.aim = lead(c, ds);
                tell(.8f);
                if (e.fire <= 0 && see && e.modeT > 1) {
                    for (int q = -1; q <= 1; q++) {
                        vec3 v = norm(ld + sd * (q * .05f));
                        fireBolt(c + v * k.rad, v, sp, dm * .5f, .26f);
                    }
                    e.fire = 1.6f / pace;
                }
                if (e.modeT <= 0 && see) {
                    e.mode = 1;
                    e.modeT = 1.6f;
                    e.aux = ds;
                    snd(S_DASH, c, 1, 60, .5f);
                }
            } else if (e.mode == 1) {
                e.vel = e.aim * e.aux;
                if (L < k.rad + 1.4f) {
                    hurt(dm, c, k.name, true);
                    p.vel += e.aim * 16 + V(0, 6, 0);
                    e.mode = 0;
                    e.modeT = 2.0f;
                } else if (e.modeT <= 0) {
                    if (hp < .5f && !(e.burst++ & 1)) {
                        e.aim = lead(c, e.aux);
                        e.modeT = 1.3f;
                        snd(S_DASH, c, 1, 60, .6f);
                    } else {
                        e.mode = 2;
                        e.modeT = e.open = .9f;
                    }
                }
                e.pos = canon(e.pos + e.vel * dt);
                bool hitw = false;
                vec3 q = e.pos;
                land.push(q, k.rad * .9f, [&](vec3) { hitw = true; });
                if (hitw) {
                    e.mode = 2;
                    e.modeT = e.open = 2.8f;
                    e.vel = e.aim * -6;
                    boom(c + e.aim * k.rad, 1.2f);
                    p.shake = tmax(p.shake, .35f);
                    pop(V(1, .68f, .26f), 0, "dazed");
                }
                e.pos = canon(q);
                e.face = e.aim;
                return true;
            } else {
                goal = V(0, -2, 0);
                maxV = 3;
                acc = 6;
                if (e.modeT <= 0) {
                    e.mode = 0;
                    e.modeT = hp < .5f ? 1.6f : 2.2f;
                }
            }
            return false;
        }
        case E_GARDENER: { // armoured. it fences your path with mines and keeps some round itself. its own mines are what hurt it
            vec3 pv = V(p.vel.x, p.vel.y * .3f, p.vel.z);
            float pl = len(pv);
            vec3 ah = pl > 5 ? pv * (1 / pl) : look();
            goal = to + ah * (30 + pl * .4f) + V(0, 3, 0) + p.vel * .6f;
            maxV = 22 * sqrtf(pace);
            acc = 20;
            if (e.fire <= 0 && L < 110) {
                e.fire = (hp < .5f ? 2.4f : 3.2f) / pace;
                if (countWhere(E_MINE, -1) < 34) {
                    vec3 fw = pl > 5 ? pv * (1 / pl) : look(), side = norm(cross(fw, V(0, 1, 0))),
                         at = mid() + ahead(V(0, 0, 0), 1.4f);
                    for (int q = -2; q <= 2; q++) {
                        vec3 m = at + side * (q * 4.5f) + V(0, (q & 1) ? 2.5f : -1.0f, 0);
                        if (land.freeAt(m, 1) && spawnAt(E_MINE, m, V(0, -.2f, 0), true)) en.back().link = en[i].id;
                    }
                    for (int q = 0; q < 3; q++) {
                        float a = 2 * PI * q / 3 + e.age;
                        vec3 o = V(cosf(a), rnd(-.3f, .3f), sinf(a));
                        spawnAt(E_MINE, c + o * (k.rad + 2.5f), o * 3, true);
                    }
                    snd(S_DRY, c, .9f, 30, .5f);
                }
                if (see)
                    for (int q = -1; q <= 1; q++) {
                        vec3 v = norm(ld + sd * (q * .07f));
                        fireBolt(c + v * k.rad, v, sp, 9 * eDmg(), .28f);
                    }
            }
            return false;
        }
        case E_FURNACE: { // a lighthouse: the beam goes all the way round, faster than you can run. go over or under. every two turns it vents and is open
            if (e.mode == 4) {
                e.mode = 0;
                e.aim = V(yawOf(d) + 2.2f, pitchOf(d), 0);
                e.aux = 0;
                e.burst = 0;
            }
            goal = d * ((L - 40) * .5f) + V(0, (to.y + 4) * .4f, 0);
            maxV = L > 80 ? 16.0f : 5.0f;
            acc = 8;
            e.charge = tmax(0.0f, e.charge - dt);
            if (e.mode == 0) {
                if (fmodf(e.aux, 3 * PI) + fabsf(1.8f + .6f * (1 - hp)) * dt >= 3 * PI) e.burst ^= 2;
                float w = (1.8f + .6f * (1 - hp)) * ((e.burst ^ (e.burst >> 1)) & 1 ? -1.0f : 1.0f);
                e.aim.x += w * dt;
                e.aux += fabsf(w) * dt;
                e.aim.y = pitchOf(d) + .03f * sinf(e.age * .9f);
                vec3 b = dirFrom(e.aim.x, e.aim.y), o = c + b * k.rad;
                e.face = b;
                Hit h;
                float T = land.cast(o, b, 160, h) ? h.t : 160;
                Trail t = { o, o + b * T, 0, dt * 1.6f, 4 };
                trails.push_back(t);
                if (e.charge <= 0 && beamHits(o, b, T, 1.3f)) {
                    e.charge = .7f;
                    hurt(dm, o, k.name, true);
                }
                if (e.fire <= 0 && see) {
                    vec3 v = lead(c, 60 * sqrtf(pace), k.rad);
                    fireBolt(c + v * k.rad, v, 60 * sqrtf(pace), dm * .4f, .3f);
                    e.fire = 1.5f / pace;
                }
                if (e.aux > 6 * PI) {
                    e.mode = 1;
                    e.modeT = e.open = 3.2f;
                    e.burst++;
                    snd(S_RELOAD, c, 1, 80, .5f);
                    pop(V(1, .68f, .26f), 0, "it's venting");
                }
            } else {
                e.face = norm(mix(e.face, d, 1 - expf(-3 * dt)));
                e.flash = tmax(e.flash, .3f);
                if (e.modeT < .9f) {
                    vec3 b = dirFrom(e.aim.x, e.aim.y);
                    Trail t = { c + b * k.rad, c + b * (k.rad + 40), 0, dt * 1.6f, 1 };
                    trails.push_back(t);
                }
                if (e.modeT <= 0) {
                    e.mode = 0;
                    e.aux = 0;
                    snd(S_LASER, c, 1, 90, .6f);
                }
            }
            return false;
        }
        case E_KING: { // four guards circle it on tethers. while one lives, it can't be hurt. kill the last and it's open for seven seconds
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 0;
                e.aux = 1;
            }
            int guard = 0;
            for (size_t q = 0; q < en.size(); q++) guard += !en[q].dead && en[q].link == e.id && en[q].type == E_GNAT;
            e.shield = guard > 0 && e.mode == 0;
            if (e.mode == 0 && e.aux > 0) {
                e.aux = 0;
                for (int q = 0; q < 4; q++) {
                    float a = 2 * PI * q / 4;
                    vec3 o = V(cosf(a), .2f, sinf(a));
                    if (spawnAt(E_GNAT, c + o * 9, o * 4, true)) {
                        en.back().link = en[i].id;
                        en.back().maxHp = en.back().hp = EDEF[E_GNAT].hp * eHp();
                    }
                }
                return false;
            }
            if (e.mode == 0 && guard == 0) {
                e.mode = 1;
                e.modeT = e.open = 7;
                wave(c, atYou(c), 20, 60, 2.0f, dm, ICE);
                pop(V(1, .68f, .26f), 0, "the king is open");
                snd(S_CLANG, c, 1, 90, .5f);
            }
            if (e.mode == 1 && e.modeT <= 0) {
                e.mode = 0;
                e.aux = 1;
            }
            goal = d * ((L - 30) * .6f) + sd * (8 * sinf(e.age * .35f)) + V(0, (to.y + 4) * .4f, 0) + p.vel * .4f;
            maxV = 16 * sqrtf(pace);
            acc = 16;
            if (e.fire <= 0 && see) {
                vec3 u = sd, w = norm(cross(u, ld));
                int gap = rnd32(g_rng) % 7;
                for (int a = 0; a < 7; a++)
                    for (int b = 0; b <= 1; b++)
                        if (a != gap) {
                            vec3 v = norm(ld + u * ((a - 3) * .065f) + w * ((b - .5f) * .07f));
                            fireBolt(c + v * k.rad, v, sp * .85f, dm * .5f, .3f);
                        }
                e.fire = 3.2f / pace;
                snd(S_BOLT, c, .8f, 50, .6f);
            }
            return false;
        }
        case E_QUEEN: { // shut tight, except when she lets out her wasps with a ring. that's when you hit her
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 4;
            }
            goal = d * ((L - 32) * .6f) + sd * (5 * sinf(e.age * .3f)) + V(0, (to.y + 6) * .4f, 0);
            maxV = L > 70 ? 20.0f : 8.0f;
            acc = 10;
            tell(.9f);
            if (e.modeT <= 0) {
                e.modeT = hp < .5f ? 5.5f : 6.5f;
                e.open = 3.6f;
                wave(c, atYou(c), 22, 80, 2.2f, dm * 1.3f, HOT);
                if (hp < .5f) wave(c, tilted(e.age, .6f), 18, 80, 2.2f, dm * 1.3f, HOT);
                if (countWhere(E_WASP, -1) < 9) {
                    int n = hp < .5f ? 5 : 4;
                    for (int q = 0; q < n; q++) {
                        float a = 2 * PI * q / n;
                        vec3 o = V(cosf(a), .3f, sinf(a));
                        spawnAt(E_WASP, c + o * (k.rad + 1.5f), o * 11, true);
                    }
                }
                snd(S_WARP, c, 1, 60, .6f);
            }
            if (e.fire <= 0 && see && e.open <= 0) {
                ringAt(c, d, ld, 8, .12f, sp, dm, .3f, e.age);
                e.fire = 2.6f / pace;
                snd(S_BOLT, c, .7f, 40, .6f);
            }
            return false;
        }
        case E_TAILOR: { // it goes for your rope, with a warning you can see. off the rope, it dashes at where you'll be. dodge it and it's open
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 2;
            }
            if (p.hooked && e.mode != 1) {
                vec3 a = mid(), r = delta(p.anchor, a), m = delta(c, a);
                float RL = tmax(len(r), .1f), t = clampf(dot(m, r) / (RL * RL), .1f, .95f);
                vec3 q = r * t - m;
                float D = len(q);
                goal = q * 4 + p.vel * .9f;
                maxV = 34 * sqrtf(pace);
                acc = 60;
                if (D < k.rad + 3) {
                    if (e.charge == 0) snd(S_CHARGE, c, 1, 60, 1.4f);
                    e.charge += dt / .8f;
                    e.flash = .5f + .5f * sinf(e.age * 50);
                    if (e.charge >= 1) {
                        letGo(false);
                        p.hookCd = .35f;
                        p.hookHeld = .35f;
                        e.charge = 0;
                        spark(c, V(0, 0, 0), 20, V(1, .8f, .4f), 11);
                        snd(S_BITE, c, 1, 50, 1.2f);
                        pop(V(.74f, 1, .22f), 0, "rope cut");
                        e.mode = 0;
                        e.modeT = .6f;
                    }
                } else
                    e.charge = tmax(0.0f, e.charge - dt * 2);
                return false;
            }
            e.charge = 0;
            if (e.mode == 0) {
                goal = d * ((L - 18) * 1.2f) + sd * (10 * sinf(e.age * .8f)) + V(0, 3, 0) + p.vel * .7f;
                maxV = 26;
                acc = 36;
                tell(.6f);
                if (e.modeT <= 0 && see && L < 50) {
                    e.mode = 1;
                    e.modeT = .9f;
                    e.aim = lead(c, 44 * sqrtf(pace));
                    snd(S_DASH, c, 1, 50, .7f);
                }
            } else if (e.mode == 1) {
                goal = e.aim * 90;
                maxV = 44 * sqrtf(pace);
                acc = 160;
                if (L < k.rad + 1.3f) {
                    hurt(dm, c, k.name, true);
                    p.vel += e.aim * 14 + V(0, 5, 0);
                    e.mode = 0;
                    e.modeT = 2.4f;
                } else if (e.modeT <= 0) {
                    e.mode = 2;
                    e.modeT = e.open = 1.8f;
                    pop(V(1, .68f, .26f), 0, "missed. it's open");
                }
            } else {
                goal = V(0, -1, 0);
                maxV = 4;
                acc = 10;
                if (e.modeT <= 0) {
                    e.mode = 0;
                    e.modeT = hp < .5f ? 1.6f : 2.4f;
                }
            }
            return false;
        }
        case E_KEEPER: { // on top of its moods: it rings. clear the ring and for a moment it's open
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 4;
            }
            float q2 = hp;
            int mood = q2 > .66f ? 0 : q2 > .33f ? 1 : 2;
            tell(1.0f);
            if (e.modeT <= 0) {
                e.modeT = 8.0f - 1.5f * mood;
                wave(c, atYou(c), 22, 90, 2.4f, dm * 1.6f, VIO);
                if (mood >= 1) wave(c, tilted(e.age, .5f), 19, 90, 2.4f, dm * 1.6f, VIO);
                if (mood == 2) wave(c, tilted(e.age + 2, -.5f), 16, 90, 2.4f, dm * 1.6f, VIO);
                e.open = 2.4f;
            }
            return false;
        }
        case E_TWIN: { // two of them, around you. a beam joins them now and then: stay off the line. kill one and the other calls it back
            int sib = find(e.link);
            float side = e.seed > 50 ? 1.0f : -1.0f, ang = e.age * .32f + (side > 0 ? 0 : 2.44f);
            e.charge = tmax(0.0f, e.charge - dt);
            vec3 want = delta(p.pos + V(sinf(ang) * 30, 9 + 4 * sinf(e.age * .5f + e.seed), cosf(ang) * 30), e.pos);
            goal = want * 1.2f + p.vel * .5f;
            maxV = 28;
            acc = 24;
            if (sib < 0 && e.mode != 1) {
                e.mode = 1;
                e.modeT = 8;
                pop(V(.74f, 1, .22f), 1, "it's calling the other one back");
            }
            if (e.mode == 1) {
                e.flash = .3f + .3f * sinf(e.age * 12);
                goal = goal * .3f;
                if (sib >= 0)
                    e.mode = 0;
                else if (e.modeT <= 0) {
                    if (spawnAt(E_TWIN, c + sd * 8, sd * 6, false)) {
                        Enemy& n = en.back();
                        Enemy& me = en[i];
                        n.maxHp = me.maxHp;
                        n.hp = n.maxHp * .5f;
                        n.link = me.id;
                        n.revived = true;
                        n.age = me.age;
                        n.seed = me.seed > 50 ? 10.0f : 90.0f;
                        n.warp = .7f;
                        n.mode = 0;
                        me.link = n.id;
                        me.mode = 0;
                        pop(V(.74f, 1, .22f), 1, "too slow");
                        snd(S_WARP, c, 1, 80, .5f);
                    }
                    return false;
                }
            }
            if (side > 0 && sib >= 0) {
                float ph = fmodf(e.age, 6.0f);
                vec3 o = c, b = delta(center(en[sib]), c);
                float T = len(b);
                b = b * (1 / tmax(T, .01f));
                if (ph > .8f && ph < 1.6f) {
                    Trail t = { o, o + b * T, 0, dt * 1.6f, 1 };
                    trails.push_back(t);
                } else if (ph >= 1.6f && ph < 3.6f) {
                    Trail t = { o, o + b * T, 0, dt * 1.6f, 4 };
                    trails.push_back(t);
                    if (e.charge <= 0 && beamHits(o, b, T, 1.4f)) {
                        e.charge = .8f;
                        hurt(dm * 1.5f, o, k.name, true);
                    }
                }
            }
            if (e.fire <= 0 && see) {
                float phase = fmodf(e.age + (side > 0 ? 0 : 2.0f), 4.0f);
                if (phase < 2.0f) {
                    vec3 v = norm(ld + spread(.02f));
                    fireBolt(c + v * k.rad, v, sp * 1.1f, dm, .26f);
                    snd(S_BOLT, c, .4f, 30, 1.2f);
                    e.fire = .18f / pace;
                } else
                    e.fire = .2f;
            }
            return false;
        }
        case E_STORM: { // fills the sky, aimed at where you'll be. every ten seconds it rings, goes quiet, and its eye opens
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 5.5f;
                e.aux = 9;
            }
            goal = d * ((L - 48) * .4f) + V(0, (to.y + 10) * .4f, 0);
            maxV = L > 90 ? 16.0f : 4.0f;
            acc = 6;
            e.aux -= dt;
            if (e.aux <= 0) {
                e.aux = 10;
                e.open = 3.4f;
                wave(c, atYou(c), 24, 90, 2.4f, dm * 1.4f, ICE);
                wave(c, tilted(e.age, .7f), 20, 90, 2.4f, dm * 1.4f, ICE);
                snd(S_CLANG, c, 1, 100, .4f);
            }
            if (e.aux < 1.0f) e.flash = tmax(e.flash, .5f + .5f * sinf(e.age * 40));
            if (e.modeT <= 0) {
                e.mode = (e.mode + 1) % 3;
                e.modeT = 5.5f;
                e.burst = 0;
            }
            if (e.fire <= 0 && see && e.open <= 0) {
                if (e.mode == 0) {
                    for (int a = 0; a < 3; a++) {
                        float q = e.age * 1.9f + a * 2 * PI / 3;
                        vec3 u = norm(cross(d, V(.02f, 1, .01f))), w = cross(u, d),
                             v = norm(ld * .9f + (u * cosf(q) + w * sinf(q)) * .45f);
                        fireBolt(c + v * k.rad, v, 19 * sqrtf(pace), dm, .3f);
                    }
                    e.fire = .09f;
                } else if (e.mode == 1) {
                    ringAt(c, d, ld, 18, .16f, sp * .9f, dm, .3f, e.burst * .4f);
                    ringAt(c, d, ld, 9, .07f, sp, dm, .3f, e.burst * .4f);
                    e.burst++;
                    e.fire = .85f / pace;
                    snd(S_BOLT, c, .9f, 60, .45f);
                } else {
                    vec3 u = norm(cross(d, V(.02f, 1, .01f))), w = cross(u, d);
                    int gap = rnd32(g_rng) % 5;
                    for (int a = 0; a < 5; a++)
                        for (int b = 0; b < 5; b++)
                            if (a != gap && b != gap) {
                                vec3 v = norm(ld + (u * (a - 2.0f) + w * (b - 2.0f)) * .05f);
                                fireBolt(c + v * k.rad, v, sp * .8f, dm, .32f);
                            }
                    e.fire = 1.4f / pace;
                    snd(S_BOLT, c, .9f, 60, .4f);
                }
            }
            return false;
        }
        case E_SWARM: { // a heart in a cloud of drones that dive at you. under four drones and the heart is open until it rebuilds
            bool fresh = e.mode == 4;
            if (fresh) {
                e.mode = 0;
                e.modeT = 0;
                e.aux = 5;
            } // it has to let its drones out before it can have lost them
            int drones = countWhere(E_DRONE, e.id);
            e.shield = fresh || (drones >= 4 && e.open <= 0);
            if (drones < 4 && e.mode == 0 && !fresh) {
                e.mode = 1;
                e.open = 6;
                wave(c, atYou(c), 20, 60, 2.0f, dm, HOT);
                pop(V(1, .68f, .26f), 0, "the heart is open");
            }
            if (e.mode == 1 && e.open <= 0) {
                e.mode = 0;
                e.modeT = 0;
            }
            if (e.mode == 0 && e.modeT <= 0) {
                e.modeT = 8;
                int add = drones < 10 ? 10 - drones : 0;
                for (int q = 0; q < tmin(add, 6); q++) {
                    float a = rnd(0, 2 * PI);
                    vec3 o = V(cosf(a), rnd(-.4f, .4f), sinf(a));
                    if (spawnAt(E_DRONE, c + o * (k.rad + 2), o * 12, true)) en.back().link = en[i].id;
                }
                snd(S_WARP, c, .8f, 60, .7f);
            }
            e.aux -= dt;
            if (e.aux <= 0 && see) {
                e.aux = (hp < .5f ? 3.5f : 5.0f) / pace;
                int n = 0;
                for (size_t q = 0; q < en.size() && n < 2; q++)
                    if (!en[q].dead && en[q].type == E_DRONE && en[q].link == e.id && en[q].mode == 0) {
                        en[q].mode = 1;
                        en[q].modeT = 1.4f;
                        en[q].aim = lead(center(en[q]), 40);
                        n++;
                    }
            }
            goal = d * ((L - 40) * .5f) + sd * (8 * sinf(e.age * .3f)) + V(0, (to.y + 7) * .4f, 0);
            maxV = L > 80 ? 18.0f : 7.0f;
            acc = 9;
            if (e.fire <= 0 && see) {
                ringAt(c, d, ld, e.shield ? 6 : 10, .12f, sp, dm, .3f, e.age);
                e.fire = (e.shield ? 2.6f : 1.8f) / pace;
                snd(S_BOLT, c, .7f, 40, .6f);
            }
            return false;
        }
        case E_DRONE: { // circles its heart, takes shots, and now and then dives at you
            int core = find(e.link);
            if (core < 0 && e.link) {
                e.dead = true;
                boom(e.pos, .6f);
                return true;
            }
            if (e.mode == 1) {
                e.vel = e.aim * 40 * sqrtf(pace);
                if (L < k.rad + 1.2f) {
                    hurt(dm * 2, c, "a drone");
                    e.dead = true;
                    boom(e.pos, .8f);
                    return true;
                }
                if (e.modeT <= 0) e.mode = 0;
                e.pos = canon(e.pos + e.vel * dt);
                e.face = e.aim;
                e.flash = .6f;
                return true;
            }
            vec3 hub = core >= 0 ? en[core].pos : p.pos;
            float R = core >= 0 ? EDEF[E_SWARM].rad + 6 + fmodf(e.seed, 7.0f) : 22,
                  a = e.age * (1.1f + fmodf(e.seed, .6f)) + e.seed;
            vec3 want = delta(hub + V(cosf(a) * R, sinf(a * 1.7f) * 4, sinf(a) * R), e.pos);
            goal = want * 2.5f + sd * (6 * sinf(e.age * 5 + e.seed));
            maxV = 30;
            acc = 50;
            if (e.fire <= 0 && see && L < 80) {
                vec3 v = norm(lead(c, 30 * sqrtf(pace), 1) + spread(.015f));
                fireBolt(c + v, v, 30 * sqrtf(pace), dm, .2f);
                e.fire = rnd(2.0f, 3.2f) / pace;
                snd(S_BOLT, c, .3f, 20, 1.4f);
            }
            return false;
        }
        case E_MAW: { // follows you with slow seeking shots. every so often it breathes in hard: that's when it's open, and when it eats
            if (e.mode == 4) {
                e.mode = 0;
                e.modeT = 5;
            }
            if (e.mode == 0) {
                goal = d * ((L - 30) * .5f) + V(0, (to.y + 4) * .4f, 0);
                maxV = 8;
                acc = 8;
                e.face = norm(mix(e.face, d, 1 - expf(-2 * dt)));
                tell(.9f);
                if (e.fire <= 0 && see) {
                    for (int q = -2; q <= 2; q++) {
                        vec3 v = norm(d + sd * (q * .25f) + V(0, .15f, 0));
                        fireBolt(c + v * k.rad, v, 18 * sqrtf(pace), dm * .3f, .42f, 2.4f);
                    }
                    e.fire = 2.4f / pace;
                    snd(S_BOLT, c, .8f, 50, .5f);
                }
                if (e.modeT <= 0 && L < 100) {
                    e.mode = 1;
                    e.modeT = hp < .5f ? 4.2f : 3.5f;
                    snd(S_WARP, c, 1, 90, .35f);
                }
            } else if (e.mode == 1) {
                e.open = .2f;
                goal = V(0, 0, 0);
                maxV = 2;
                acc = 6;
                e.face = norm(mix(e.face, d, 1 - expf(-6 * dt)));
                if (L < 100 && !dead) {
                    float pull = (hp < .5f ? 30.0f : 24.0f) * (1 - L / 120);
                    p.vel += -d * (pull * dt);
                }
                if (L < k.rad + 2.2f && !dead) {
                    hurt(dm, c, k.name, true);
                    p.vel = d * 30 + V(0, 10, 0);
                    letGo(false);
                    e.mode = 2;
                    e.modeT = 2.0f;
                    boom(c - d * k.rad, 1.5f);
                } else if (e.modeT <= 0) {
                    e.mode = 2;
                    e.modeT = 1.2f;
                    wave(c, atYou(c), 26, 80, 2.4f, dm * .6f, VIO);
                    wave(c, tilted(e.age, .6f), 22, 80, 2.4f, dm * .6f, VIO);
                    p.vel += d * 8;
                }
            } else {
                goal = V(0, 0, 0);
                maxV = 3;
                acc = 6;
                if (e.modeT <= 0) {
                    e.mode = 0;
                    e.modeT = hp < .5f ? 4.5f : 6.0f;
                }
            }
            return false;
        }
        default: return false;
        }
    }
    bool spawnBoss(int t) {
        seen[t] = false;
        if (!spawn(t, false)) return false;
        wardens++;
        if (au) au->jungle.sting = true;
        LOG("%.0fs %s arrives, threat %d", now, EDEF[t].name, threat);
        if (t == E_TWIN && spawn(t, false)) {
            Enemy& a = en[en.size() - 2];
            Enemy& b = en.back();
            a.link = b.id;
            b.link = a.id;
            a.seed = 90;
            b.seed = 10;
        }
        return true;
    }
    // One for each enemy in turn, then the secret ones you have beaten, then more than one at a time. False if there was no room for any:
    // then nothing moves on, and it is tried again next frame.
    bool endlessBosses() {
        if (bossSeq < REGULAR) {
            bool ok = false;
            for (int q = 0; q < 8 && !ok; q++) ok = spawnBoss(E_MOTHER + bossSeq);
            if (ok) bossSeq++;
            return ok;
        }
        for (int s2 = 0; s2 < SECRETS; s2++)
            if ((secretMask >> s2 & 1) && !(secretShown >> s2 & 1)) {
                if (!spawnBoss(E_TWIN + s2)) return false;
                secretShown |= 1 << s2;
                return true;
            }
        int list[12], n = 0;
        for (int t = E_MOTHER; t <= E_KEEPER; t++) list[n++] = t;
        for (int s2 = 0; s2 < SECRETS; s2++)
            if (secretMask >> s2 & 1) list[n++] = E_TWIN + s2;
        int many = tmin(4, 2 + (bossSeq - REGULAR) / 3), got = 0;
        for (int q = 0; q < many; q++) got += spawnBoss(list[rnd32(g_rng) % n]);
        if (got) bossSeq++;
        return got > 0;
    }
    void stepThreat() {
        threat++;
        steps++;
        threatT = 0;
        threatFlash = 1;
        ui(S_LEVEL, .4f, 1 + .02f * threat);
        LOG("%.0fs level %d threat %d: score %lld, hp %.0f/%.0f, kills %d", now, level + 1, threat, score, p.hp, maxHp(), kills);
    }
    // ------------------------------------------------------------------ what the city does
    void startEvent(int kind, float secs) {
        ev = kind;
        evT = secs;
        evNext = 1.5f;
        if (!kind) return;
        evLast = kind;
        float a = rnd(-PI, PI);
        windDir = V(sinf(a), 0, cosf(a));
        windT = 12;
        pop(V(1, .68f, .26f), 1, "%s", EVNAME[kind]);
        pop(V(.99f, .95f, .86f), 0, "%s", EVTIP[kind]);
        ui(S_LEVEL, .4f, .7f);
        LOG("%.0fs event: %s for %.0f s", now, EVNAME[kind], secs);
    }
    int anyEvent(u32 salt) const {
        int k = 1 + hash2(runSeed, level + 31, salt) % (EV_COUNT - 1);
        return k == evLast ? 1 + k % (EV_COUNT - 1) : k;
    }
    void convoy() { // five cars nose to tail down a lane that is clear from end to end and passes close to you
        for (int k = 0; k < 40; k++) {
            float a = rnd(-PI, PI), b = a + PI + rnd(-.35f, .35f);
            vec3 q = p.pos + V(sinf(a) * 100, 0, cosf(a) * 100), d = V(sinf(b), 0, cosf(b)), s = V(d.z, 0, -d.x);
            q.y = clampf(p.pos.y + rnd(-4, 10), -20, 40);
            Hit h;
            bool ok = land.freeAt(q, 3);
            for (int c = 0; c < 4 && ok; c++)
                ok = !land.cast(canon(q - d * 66 + s * (c & 1 ? 2.2f : -2.2f) + V(0, c & 2 ? 1.6f : -1.6f, 0)), d, 250, h);
            if (!ok) continue;
            for (int c = 0; c < 5; c++)
                if (spawnAt(E_CAR, q - d * (c * 15.0f), d * 27, true)) {
                    en.back().warp = .7f;
                    en.back().aim = en.back().face = d;
                }
            snd(S_WARP, q, .5f, 60, .5f);
            return;
        }
    }
    void meteor() {
        bool mine = rnd() < .3f; // some of them are meant for you, if you keep going the way you are going
        float a = rnd(-PI, PI), r = mine ? rnd(0, 2) : 34 * sqrtf(rnd());
        vec3 aim = p.pos + V(p.vel.x, 0, p.vel.z) * 1.8f + V(sinf(a) * r, mine ? 1.0f : 8.0f, cosf(a) * r), from = aim + V(rnd(-45, 45), 0, rnd(-45, 45));
        from.y = CLOUDS + 10;
        vec3 d = norm(aim - from);
        Hit h;
        if (!land.cast(canon(from), d, 260, h)) return;
        Meteor m = { from, from + d * h.t, h.n, 0, h.t / 62 };
        meteors.push_back(m);
    }
    void tickMeteors(float dt) {
        for (size_t i = 0; i < meteors.size();) {
            Meteor& m = meteors[i];
            float was = m.t;
            m.t += dt;
            vec3 a = m.from + (m.at - m.from) * (was / m.dur), b = m.from + (m.at - m.from) * tmin(1.0f, m.t / m.dur);
            vec3 r = b - a, w = delta(mid(), a);
            float t = clampf(dot(w, r) / tmax(dot(r, r), 1e-4f), 0, 1);
            if (len(w - r * t) < 2.8f && !dead) {
                m.at = a; // flew right into you: it goes off here
                m.t = m.dur;
            }
            if (m.t < m.dur) {
                i++;
                continue;
            }
            vec3 at = canon(m.at + m.n * .5f);
            meteors[i] = meteors.back();
            meteors.pop_back();
            boom(at, 2.4f);
            float L = len(delta(mid(), at));
            if (L < 8 && !dead) {
                hurt(20 * eDmg() * (1 - L / 11), at, "a meteor", true);
                p.vel += norm(delta(mid(), at)) * 14;
            }
            for (size_t q = 0; q < en.size(); q++)
                if (!en[q].dead && len(delta(center(en[q]), at)) < 9 + EDEF[en[q].type].rad)
                    damage(q, isBoss(en[q].type) ? en[q].maxHp * .04f : 90 * eHp(), at, V(0, 0, 0));
        }
    }
    void tickEvent(float dt) {
        if (ev && (evT -= dt) <= 0) ev = EV_NONE;
        dark = damp(dark, ev == EV_DARK ? 1.0f : 0.0f, 1.6f, dt);
        gust = damp(gust, ev == EV_GALE ? .65f + .35f * sinf(now * 1.1f) : 0.0f, 2, dt);
        evNext -= dt;
        if (ev == EV_METEOR && evNext <= 0) {
            evNext = rnd(.35f, .8f);
            meteor();
        }
        if (ev == EV_TRAFFIC && evNext <= 0) {
            evNext = rnd(3.0f, 4.5f);
            if (countWhere(E_CAR, -1) < 16) convoy();
        }
        if (ev == EV_GALE && (windT -= dt) <= 0) {
            windT = 12;
            float a = atan2f(windDir.x, windDir.z) + (rnd() < .5f ? 1.0f : -1.0f) * rnd(1.2f, 2.4f);
            windDir = V(sinf(a), 0, cosf(a));
            pop(V(1, .68f, .26f), 0, "the wind turns");
        }
        if (gust > .02f) { // pushes towards its own speed, so it never adds up without end
            windOff += windDir * (30 * gust * dt);
            vec3 w = windDir * (tmax(0.0f, 24 * gust - dot(p.vel, windDir)) * .7f * dt);
            if (!p.ground) p.vel += w;
            for (size_t i = 0; i < en.size(); i++)
                if (en[i].type != E_CAR && en[i].type != E_LANCER && !isBoss(en[i].type)) en[i].vel += windDir * (9 * gust * dt);
        }
        tickMeteors(dt);
    }

    // ------------------------------------------------------------------ a stage is a script of acts
    ActDef actNow() const {
        ActDef a = STAGES[level < LEVELS ? level : 0].a[tmin(act, MAX_ACTS - 1)];
        if (a.ev == EV_ANY) a.ev = 1 + hash2(runSeed, level + 31, act) % (EV_COUNT - 1);
        return a;
    }
    float actFrac() const { // how far along this act is, 0 to 1
        ActDef a = actNow();
        if (a.kind == A_RACE) return ringN / (float)RINGS;
        if (a.kind == A_BEACON) return clampf(charge, 0, 1);
        return a.secs > 0 ? clampf(actT / a.secs, 0, 1) : 0;
    }
    bool target(vec3& at) const { // where this act wants you
        if (gate) {
            at = gatePos;
            return true;
        }
        if (level >= LEVELS || !actOn) return false;
        int k = actNow().kind;
        if (k == A_RACE) at = ringPos;
        if (k == A_BEACON) at = beaconPos;
        if (k == A_CHASE) {
            int t = find(thief);
            if (t < 0) return false;
            at = en[t].pos;
        }
        return k == A_RACE || k == A_BEACON || k == A_CHASE;
    }
    bool openSpot(vec3 from, vec3 dir, float turn, float lo, float hi, float rad, vec3& out) {
        float a0 = atan2f(dir.x, dir.z);
        for (int k = 0; k < 200; k++) {
            float w = 1 + k / 60, a = a0 + rnd(-turn, turn) * w, L = rnd(lo, hi) / (1 + k / 90 * .4f);
            vec3 q = from + V(sinf(a) * L, 0, cosf(a) * L);
            q.y = clampf(from.y + rnd(-14, 16), 2, 34);
            if (!land.freeAt(q, rad) || (k < 150 && !land.sees(from, q))) continue;
            out = canon(q);
            return true;
        }
        out = canon(from + V(0, from.y > 20 ? -12.0f : 12.0f, 0));
        return false;
    }
    void nextRing() {
        ringPos = ringNext;
        ringDir = norm(ringDir * .3f + norm(delta(ringPos, p.pos)));
        openSpot(ringPos, ringDir, .75f, 40, 58, 6.5f, ringNext);
    }
    void reward(int pts, const char* what) { // finishing something pays like kills do, and heals a little
        int v = (int)(pts * (perk[P_COURIER] ? 1.5f : 1) * ePay() / 10 + .5f) * 10;
        score += v;
        purse += (long long)(v * PURSE_K);
        p.hp = tmin(maxHp(), p.hp + maxHp() * .15f);
        pop(V(1, .68f, .26f), 1, "%s +%d", what, v);
        ui(S_LEVEL, .5f, 1.4f);
        LOG("%.0fs %s: +%d after %.0f s, %d rings", now, what, v, actT, ringN);
    }
    bool beginAct() { // false: no room for it right now, ask again
        ActDef a = actNow();
        vec3 f = dirFrom(p.yaw, 0);
        if (a.kind == A_BOSS || a.kind == A_DUO) {
            if (!spawnBoss(E_MOTHER + level)) return false;
            if (a.kind == A_DUO && level) spawnBoss(E_MOTHER + level - 1);
        } else if (a.kind == A_CHASE) {
            if (!spawn(E_THIEF, false)) return false;
            thief = en.back().id;
            pop(V(1, .68f, .26f), 1, "stop, thief");
        } else if (a.kind == A_RACE) {
            ringN = 0;
            ringDir = f;
            openSpot(p.pos + V(0, 3, 0), f, .8f, 35, 50, 6.5f, ringNext);
            nextRing();
            pop(V(1, .68f, .26f), 1, "race: through the rings");
        } else if (a.kind == A_BEACON) {
            charge = 0;
            openSpot(p.pos + V(0, 3, 0), f, 1.6f, 50, 85, 9, beaconPos);
            pop(V(1, .68f, .26f), 1, "light the beacon");
            pop(V(.99f, .95f, .86f), 0, "stay close to it");
        }
        startEvent(a.ev, a.ev ? tmax(a.secs, 30.0f) + 15 : 0);
        actT = 0;
        LOG("%.0fs level %d act %d: kind %d", now, level + 1, act + 1, a.kind);
        return true;
    }
    bool actDone(bool fight, float dt) {
        ActDef a = actNow();
        if (a.kind == A_BOSS || a.kind == A_DUO) return !fight;
        if (!fight) actT += dt;
        if (a.kind == A_HUNT) return actT >= a.secs;
        if (a.kind == A_RACE) {
            if (len(delta(ringPos, mid())) < 7) {
                ringN++;
                spark(ringPos, V(0, 0, 0), 30, V(1, .7f, .3f), 16);
                ui(S_ORB, .5f, 1 + .07f * ringN);
                addFlow(.1f);
                if (ringN >= RINGS) {
                    reward(1200, "all the rings");
                    return true;
                }
                nextRing();
            }
            if (actT < a.secs) return false;
            if (ringN) reward(90 * ringN, "out of time");
            return true;
        }
        if (a.kind == A_CHASE) {
            int t = find(thief);
            if (t < 0) {
                reward(perk[P_THIEF] ? 1800 : 600, "got it back");
                return true;
            }
            if (actT < a.secs) return false;
            en[t].dead = true;
            boom(en[t].pos, .6f);
            pop(V(1, .55f, .4f), 1, "it got away");
            return true;
        }
        bool in = len(delta(beaconPos, mid())) < BEACON_R;
        charge = clampf(charge + (in ? dt / a.secs : actT < 60 ? -dt * .15f / a.secs : 0), 0, 1);
        if (charge < 1) return false;
        boom(beaconPos, 2);
        for (size_t q = 0; q < en.size(); q++) // it burns everything near it
            if (!en[q].dead && !isBoss(en[q].type) && len(delta(center(en[q]), beaconPos)) < BEACON_R + 10)
                damage(q, 80 * eHp(), beaconPos, V(0, 0, 0));
        reward(900, "the beacon burns");
        return true;
    }
    void director(float dt) {
        levelT += dt;
        int alive = 0, by[E_TYPES] = {};
        bossesAlive = 0;
        for (size_t i = 0; i < en.size(); i++) {
            if (en[i].dead) continue;
            by[en[i].type]++;
            if (!en[i].minion) alive++;
            if (isBoss(en[i].type)) bossesAlive++;
        }
        bool fight = bossesAlive > 0;
        tickEvent(dt);
        if (!fight && level >= ENDLESS) threatT += dt;
        int kind = level < LEVELS && !gate ? actNow().kind : -1;
        float was = stall;
        stall = fight || gate || (kind == A_BEACON && actT > 50) ? stall + dt : 0;
        if (was < 60 && stall >= 60)
            pop(V(1, .55f, .4f), 0,
                gate ? "the gate is waiting. kills pay less and less" : "finish it. small kills pay less and less");
        if (level == ENDLESS && threatT >= STEP_SECS && !fight && !bossDue) {
            stepThreat();
            bossDue = threat % 2 == 0;
            if (!bossDue) startEvent(anyEvent(threat), 40);
        }
        if (bossDue && !fight && endlessBosses()) bossDue = false;
        if (kind >= 0) {
            if (!actOn)
                actOn = beginAct();
            else if (actDone(fight, dt)) {
                actOn = false;
                if (act + 1 >= STAGES[level].n) {
                    ev = EV_NONE;
                    openGate();
                } else {
                    act++;
                    stepThreat();
                }
            }
        }
        if (level == SECRET && !gate) {
            if (!bossOut && levelT > 4.0f) {
                spawnBoss(E_TWIN + secret);
                bossOut = countWhere(E_TWIN + secret, -1) > 0;
            } else if (bossOut && !fight)
                openGate();
        }
        if (gate && len(delta(gatePos, mid())) < 6.5f) {
            finish();
            return;
        }
        spawnT -= dt;
        int cap = level == SECRET ? 3 : tmin(4 + threat * 2 / 3, 20);
        if (kind == A_RACE || kind == A_CHASE) cap = tmax(3, cap / 2);
        if (fight && level != SECRET) cap = level == ENDLESS ? 6 : 5;
        if (spawnT > 0 || alive - bossesAlive >= cap) return;
        // Stage one would be gnats and nothing else, so its second act lets in wasps.
        int pool = level == 0         ? (act ? 2 : 1)
                   : level < ENDLESS  ? level + 1
                   : level == ENDLESS ? intro
                                      : REGULAR,
            newest = level < ENDLESS    ? level
                     : level == ENDLESS ? intro - 1
                                        : -1;
        float w[REGULAR], tot = 0;
        for (int t = 0; t < REGULAR; t++) {
            int most = t == E_WASP       ? 3 + threat / 5
                       : t == E_LANCER   ? 1 + threat / 3
                       : t == E_SHEARS   ? 1 + threat / 5
                       : t == E_SOWER    ? 1 + threat / 7
                       : t == E_HIVE     ? 1 + threat / 9
                       : t == E_SHEPHERD ? 1 + threat / 9
                       : t == E_BELL     ? 1 + threat / 5
                                         : 99;
            w[t] = t < pool && by[t] < most ? (t == newest ? 1.3f : .7f) : 0;
            if (t == E_SHEPHERD && alive < 3) w[t] = 0;
        }
        if (newest >= 0 && introSpawns < 3 && w[newest] > 0)
            for (int t = 0; t < REGULAR; t++)
                if (t != newest) w[t] = 0; // a new enemy shows up on its own first, when it can
        for (int t = 0; t < REGULAR; t++) tot += w[t];
        spawnT = tmax(.35f, 2.4f - .12f * threat) * rnd(.7f, 1.3f);
        if (level == SECRET) spawnT *= 2.5f;
        if (tot <= 0) return;
        float q = rnd() * tot;
        int t = 0;
        while (t < REGULAR - 1 && (q -= w[t]) > 0) t++;
        if (w[t] > 0 && spawn(t, rnd() < clampf((threat - 5) * .022f, 0, .35f)) && t == newest)
            introSpawns++;
    }

    void update(const Cmd& c, float dt) {
        if (!running || cleared) return;
        now += dt;
        banner = tmax(0.0f, banner - dt);
        chainT = tmax(0.0f, chainT - dt);
        trickT = tmax(0.0f, trickT - dt);
        if (chainT <= 0 && chain) endChain();
        bossTipT = tmax(0.0f, bossTipT - dt);
        if (tipN) {
            tipT += dt;
            if (tipT > 4.5f) {
                tipT = 0;
                tipN--;
                for (int i = 0; i < tipN; i++) tipQ[i] = tipQ[i + 1];
            }
        }
        hitMark = tmax(0.0f, hitMark - dt * 7);
        killMark = tmax(0.0f, killMark - dt * 3);
        threatFlash = tmax(0.0f, threatFlash - dt * .4f);
        p.hurtT = tmax(0.0f, p.hurtT - dt * 1.8f);
        p.shake = tmax(0.0f, p.shake - dt * 2.2f);
        p.kick = tmax(0.0f, p.kick - dt * 11);
        p.fireFx = tmax(0.0f, p.fireFx - dt * 22);
        p.landDip = tmax(0.0f, p.landDip - dt * 3.5f);
        if (!dead) {
            lived = now;
            movePlayer(c, dt);
            if (dt > 0) {
                vec3 a = (p.vel - pLastVel) * (1 / dt);
                if (len(a) > 200) a = V(0, 0, 0);
                pAcc = pAcc + (a - pAcc) * (1 - expf(-5 * dt));
            }
            pLastVel = p.vel;
            tickWaves(dt);
            vec3 n;
            int e;
            aimOk = !p.hooked && findHook(eye(), look(), aimPt, n, e);
            if (up[U_PET]) pets(dt);
            director(dt);
        } else {
            deadT += dt;
            p.vel.y -= 12 * dt;
            p.vel = p.vel * expf(-.6f * dt);
            p.pos += p.vel * dt;
            vec3 q = p.pos + V(0, .6f, 0), o = q;
            land.push(q, .4f, [&](vec3 m) {
                float v = dot(p.vel, m);
                if (v < 0) p.vel += m * -v;
                p.vel = p.vel * .96f;
            });
            p.pos = canon(p.pos + q - o);
            if (p.pos.y < FALL_Y) {
                p.pos.y = FALL_Y;
                p.vel = V(p.vel.x, 0, p.vel.z) * .9f;
            }
        }
        en.reserve(tmax(en.size() + 48, (size_t)128));
        for (size_t i = 0; i < en.size(); i++) en[i].shield = false;
        for (size_t i = 0; i < en.size(); i++)
            if (!en[i].dead && EDEF[en[i].type].base == E_SHEPHERD) think(i, dt);
        for (size_t i = 0; i < en.size(); i++)
            if (!en[i].dead && EDEF[en[i].type].base != E_SHEPHERD) think(i, dt);
        for (size_t i = 0; i < en.size();)
            if (en[i].dead) {
                en[i] = en.back();
                en.pop_back();
            } else
                i++;
        for (size_t i = 0; i < bolts.size();) {
            Bolt& b = bolts[i];
            b.life -= dt;
            if (b.home > 0 && b.life > 1.5f) {
                float sp = len(b.v);
                vec3 want = norm(delta(mid(), b.p)), cur = b.v * (1 / tmax(sp, .01f));
                b.v = norm(cur + (want - cur) * tmin(1.0f, b.home * dt)) * sp;
            }
            vec3 d = b.v * dt;
            float L = len(d);
            bool gone = b.life <= 0;
            if (!gone && !dead) {
                vec3 m = b.p + delta(mid(), b.p);
                float t = clampf(dot(m - b.p, d) / tmax(L * L, 1e-6f), 0, 1);
                vec3 q = b.p + d * t;
                vec3 cl = V(m.x, clampf(q.y, m.y - .6f, m.y + .6f), m.z);
                if (len(cl - q) < .42f + b.size) {
                    hurt(b.dmg, b.p - d * 20, "a bolt");
                    gone = true;
                    spark(q, V(0, 0, 0), 8, V(.8f, 1, .3f), 8);
                }
            }
            Hit h;
            if (!gone && land.cast(b.p, d * (1 / tmax(L, 1e-6f)), L, h)) {
                gone = true;
                spark(b.p, h.n, 4, V(.7f, 1, .25f), 5);
            }
            b.p += d;
            if (gone) {
                bolts[i] = bolts.back();
                bolts.pop_back();
            } else
                i++;
        }
        for (size_t i = 0; i < orbs.size();) {
            Orb& o = orbs[i];
            o.age += dt;
            vec3 d = delta(mid(), o.p);
            float L = len(d);
            if (o.age > .5f)
                o.v = mix(d * ((24 + 30 * o.age) / tmax(L, .5f)), o.v, expf(-4 * dt));
            else
                o.v = o.v * expf(-3 * dt);
            o.p += o.v * dt;
            bool got = L < 1.5f && !dead;
            if (got) {
                p.hp = tmin(maxHp(), p.hp + o.hp * (perk[P_SWEET] ? 1.5f : 1));
                ui(S_ORB, .22f);
            }
            if (got || o.age > 12) {
                orbs[i] = orbs.back();
                orbs.pop_back();
            } else
                i++;
        }
        flyRockets(dt);
        for (size_t i = 0; i < trails.size();) {
            trails[i].age += dt;
            if (trails[i].age > trails[i].life) {
                trails[i] = trails.back();
                trails.pop_back();
            } else
                i++;
        }
        for (size_t i = 0; i < glows.size();) {
            glows[i].age += dt;
            if (glows[i].age > glows[i].life) {
                glows[i] = glows.back();
                glows.pop_back();
            } else
                i++;
        }
        for (size_t i = 0; i < pops.size();) {
            pops[i].age += dt;
            if (pops[i].age > 2.2f)
                pops.erase(pops.begin() + i);
            else
                i++;
        }
        if (parts.size() > 1400) parts.erase(parts.begin(), parts.begin() + (parts.size() - 1400));
        for (size_t i = 0; i < parts.size();) {
            Part& q = parts[i];
            q.age += dt;
            if (q.age > q.life) {
                parts[i] = parts.back();
                parts.pop_back();
                continue;
            }
            q.v.y -= q.grav * dt;
            q.v = q.v * expf(-1.5f * dt);
            q.p += q.v * dt;
            i++;
        }
        canBuy = false;
        for (int u = 0; u < U_COUNT; u++)
            if (!maxed(u) && purse >= cost(u)) canBuy = true;
        if (au) {
            au->speed = tmax(clampf(len(p.vel) / 42, 0, 1), gust * .9f);
            au->reel = p.reeling ? 1.0f : 0;
            int near_n = 0;
            for (size_t i = 0; i < en.size(); i++) near_n += en[i].type != E_MINE && len(delta(en[i].pos, p.pos)) < 60;
            au->intensity =
                dead ? .05f
                     : clampf(.10f + .07f * near_n + .25f * p.hurtT + (bossesAlive ? .4f : 0) + .05f * tmin(chain, 6), 0, 1);
            au->jungle.threat = clampf((threat - 1) / 19.0f, 0, 1);
        }
    }

    // ------------------------------------------------------------------ autopilot: used for balance runs and automated tests
    struct Auto {
        float hookFor, wait;
        vec3 dir;
        int only;
    } bot;
    void autopilot(Cmd& c, float dt, float skill) {
        memset((void*)&c, 0, sizeof c);
        c.yaw = p.yaw;
        c.pitch = p.pitch;
        int t = -1;
        float bd = 1e9f;
        for (size_t i = 0; i < en.size(); i++)
            if (!en[i].dead && en[i].warp <= 0 && en[i].type != E_CAR) {
                vec3 d = delta(center(en[i]), eye());
                float L = len(d), s = L *
                                      (en[i].type == E_WASP                                 ? .5f
                                       : en[i].type == E_SHEPHERD || en[i].type == E_SHEARS ? .6f
                                       : en[i].type == E_THIEF                              ? .3f
                                       : en[i].type == E_MINE                               ? 2.5f
                                                                                            : 1) *
                                      (en[i].shield ? 1.6f : 1);
                if (s < bd && L < 110 && land.sees(eye(), center(en[i]))) {
                    bd = s;
                    t = (int)i;
                }
            }
        if (t >= 0) {
            vec3 d = delta(center(en[t]), eye());
            float wob = (1 - skill) * .06f;
            float wy = yawOf(d) + sinf(now * 2.3f) * wob, wp = pitchOf(d) + sinf(now * 3.1f) * wob * .7f,
                  k = 1 - expf(-(4 + 9 * skill) * dt);
            c.yaw = p.yaw + wrapAngle(wy - p.yaw) * k;
            c.pitch = p.pitch + (wp - p.pitch) * k;
            float e = acosf(clampf(dot(look(), norm(d)), -1, 1));
            c.fire = e < .05f + EDEF[en[t].type].rad / tmax(len(d), 1.0f);
            if (p.weapon == W_SHOTGUN) c.fire = c.fire && len(d) < 32;
            if (p.weapon == W_REVOLVER) c.fireHit = c.fire;
        } else {
            c.yaw = p.yaw + sinf(now * .5f) * dt;
            c.pitch = p.pitch * expf(-2 * dt);
        }
        c.fwd = 1;
        c.side = sinf(now * .9f) * .6f;
        vec3 aimAt = V(0, 0, 0);
        bool gate = target(aimAt); // from here on: anywhere this act wants us, not only the gate
        vec3 gd = gate ? delta(aimAt, mid()) : V(0, 0, 0);
        if (gate) {
            vec3 g2 = norm(V(gd.x, 0, gd.z));
            float b = wrapAngle(yawOf(g2) - c.yaw);
            c.fwd = cosf(b);
            c.side = sinf(b);
        }
        bot.wait -= dt;
        bot.hookFor -= dt;
        if (p.hooked || p.flying) {
            c.hook = bot.hookFor > 0 && !(p.hooked && delta(p.anchor, mid()).y < -2);
            c.jump = p.pos.y < 12 || p.vel.y < -6;
            if (gate && len(gd) < 45 && p.hooked && dot(norm(p.vel), norm(gd)) > .8f) c.hook = false;
            if (!c.hook) bot.wait = rnd(.05f, .5f);
        } else if (bot.wait <= 0 && (p.vel.y < 4 || p.ground)) {
            float by = -1e9f;
            vec3 h = norm(V(p.vel.x, 0, p.vel.z));
            if (p.ground || len(p.vel) < 3) h = dirFrom(rnd(-PI, PI), 0);
            if (gate) h = norm(gd + V(rnd(-20, 20), 0, rnd(-20, 20)));
            for (int k = 0; k < 14; k++) {
                vec3 d = norm(h + V(rnd(-.8f, .8f), rnd(.25f, 1.6f), rnd(-.8f, .8f)));
                Hit q;
                if (!land.cast(eye(), d, reach(), q) || q.t < 10) continue;
                float s = q.t * .3f + d.y * 12 + dot(d, h) * 14 - fabsf((eye() + d * q.t).y - 45) * .2f;
                if (s > by) {
                    by = s;
                    bot.dir = d;
                }
            }
            if (by > -1e8f) {
                c.hook = true;
                c.hookAimSet = true;
                c.hookAim = bot.dir;
                bot.hookFor = rnd(.9f, 2.2f);
                p.hookHeld = 0;
            } else if (p.ground)
                c.jumpHit = true;
        }
        if (p.weapon == W_SHIELD && t >= 0 && !gate) {
            vec3 d = delta(center(en[t]), eye());
            if (!p.hooked && !p.flying && len(d) < reach() - 4 && en[t].type != E_MINE) {
                c.hook = true;
                c.hookAimSet = true;
                c.hookAim = norm(d);
                bot.hookFor = 3;
                p.hookHeld = 0;
            }
            if (p.hookEnemy >= 0) {
                c.hook = true;
                c.jump = true;
                c.fwd = 1;
                c.side = 0;
            }
            c.fireHit = len(d) < 14;
            c.fire = true;
        }
        if (!p.hooked && p.pos.y < -20 && p.jumps < up[U_JUMP]) c.jumpHit = true;
        if (up[U_DASH] && rnd() < .01f) c.dash = true;
        int cheap = -1;
        for (int u = 0; u < U_COUNT; u++)
            if (!maxed(u) && (cheap < 0 || cost(u) < cost(cheap))) cheap = u;
        if (cheap >= 0 && purse >= cost(cheap)) buy(cheap);
    }
};
