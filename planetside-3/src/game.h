// game.h - the war: fighters, machines, shots, control points, your fireteam, orders and support, and the heads of everyone who is not you.
// Runs 60 times a second, with or without a picture. A beacon in here is what the player knows as a control point.
#pragma once
#include "models.h"
#include "gang.h"
#include "feel.h"
#include "day.h"
#include "trades.h"
#include "medals.h"
#include "shape.h"

static const float DT = 1 / 60.0f, TIDE = 30 * 60; // a battle ends when somebody holds WIN bases, takes the fortress, keeps the core for COREHOLD seconds, or after TIDE
static const int WIN = 7;
static const float COREHOLD = 300;
static const char* const CREW[CREWS] = { "HALDEN CORPS", "VERDANT LINE", "NORTH ACCORD" };
static const char* JOBN(int j) { return TRADE[j].name; }
static const char* const CREWTEXT[CREWS] = { "The company that built the tower and wants what is up there. Strong and slow: health and armor x1.15, running x0.85.", "The people whose land it was built on. Fast and light: running x1.15, health and armor x0.85.", "Sent to keep the peace, and stayed. Exact in everything, no weakness and no excess." };
static const vec3 CREWCOL[CREWS] = { { 1.0f, .27f, .22f }, { .24f, .82f, .36f }, { .34f, .62f, 1.0f } };
enum { G_RIFLE0, G_RIFLE1, G_RIFLE2, G_LONG, G_HEAVY, G_SCATTER, G_PISTOL, G_TUBE, G_TOOL, G_TANK, G_BUGGY, G_SHIP, G_ROCKETS, G_APC, G_SENTRY, G_NADE, G_SMG, G_DMR, G_KNIFE, G_SHELLS, G_SMOKE, G_FLASH, G_ATNADE, G_MINE,
    G_TOP, G_FLAKT, G_DOOR, G_ARTY, G_AIRGUN, G_BROAD, G_RAIL, G_BEAM, G_DRONE, G_TOWER, G_RAMMED, G_KIT0, GUNS = G_KIT0 + KINDS * 3 }; // then the armory of guns.h: every kind three times, Halden, Verdant, Accord
struct Gun {
    const char* name;
    int mesh;
    float dmg, rate, mag, reload, speed, fall, hip, aim, kick, zoom;
    int pellets;
    bool hold;                       // keeps firing while the button is down
    float splash, blast, keep;       // radius, damage in its middle; share of the damage left at long range
    float armor;                     // against machines
    int kind = -1, army = 0;         // one of guns.h
    u32 trait = 0;                   // how it works, see TR_
    float life = 0, heft = 1;
};
static const Gun OLDGUN[G_KIT0] = {
    { "HC-7 MAUL", M_G_RIFLE0, 27, 8.4f, 30, 2.1f, 520, 6, 1.9f, .20f, .74f, 1.35f, 1, true, 0, 0, .62f, .05f },
    { "V9 THRESHER", M_G_RIFLE1, 18.5f, 13.2f, 48, 2.0f, 560, 6, 2.0f, .26f, .46f, 1.35f, 1, true, 0, 0, .55f, .05f },
    { "NA-4 LANCET", M_G_RIFLE2, 22, 10.4f, 36, 1.8f, 640, 0, 2.0f, .16f, .54f, 1.35f, 1, true, 0, 0, .60f, .05f },
    { "L96 VIGIL", M_G_LONG, 95, 1.05f, 6, 2.6f, 820, 5, 4.5f, .0f, 3.0f, 5.0f, 1, false, 0, 0, .95f, .08f },
    { "M60K ANVIL", M_G_HEAVY, 20, 12, 90, 3.9f, 520, 6, 2.8f, .38f, .56f, 1.25f, 1, true, 0, 0, .60f, .06f },
    { "S12 BREACHER", M_G_SCATTER, 16, 2.0f, 8, 2.4f, 380, 6, 3.0f, 2.2f, 2.8f, 1.15f, 9, false, 0, 0, .25f, .05f },
    { "P20 SIDEARM", M_G_PISTOL, 32, 5.2f, 14, 1.4f, 440, 6, 1.3f, .25f, 1.2f, 1.25f, 1, false, 0, 0, .5f, .05f },
    { "RL-80 HAMMER", M_G_TUBE, 420, 1, 1, 3.4f, 95, 3, 1.6f, .1f, 3, 1.4f, 1, false, 4.5f, 85, 1, 1 },
    { "FIELD TOOL", M_G_TOOL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.1f, 0, true, 0, 0, 1, 0 },
    { "120 MM CANNON", 0, 480, .42f, 1, 0, 210, 6, 0, 0, 0, 1.8f, 1, true, 6.0f, 110, 1, 1 },
    { "TWIN GUNS", 0, 19, 11, 1, 0, 420, 5, .5f, .5f, 0, 1.4f, 1, true, 0, 0, .7f, .22f },
    { "WING CANNONS", 0, 24, 11, 1, 0, 480, 3, .45f, .45f, 0, 1.4f, 1, true, 1.2f, 6, .8f, .30f },
    { "ROCKET PODS", 0, 150, 1.6f, 1, 0, 130, 2, .5f, .5f, 0, 1.4f, 1, true, 4.0f, 70, 1, .8f },
    { "ROOF GUN", 0, 24, 6, 1, 0, 380, 6, .7f, .7f, 0, 1.3f, 1, true, 0, 0, .7f, .15f },
    { "SENTRY", 0, 11, 8, 1, 0, 380, 6, 1.0f, 1.0f, 0, 1, 1, true, 0, 0, .7f, .10f },
    { "GRENADE", 0, 0, 0, 0, 0, 24, 16, 0, 0, 0, 1, 1, false, 6.5f, 125, 1, .6f },
    { "K9 WASP", M_G_SMG, 17.5f, 15, 40, 1.6f, 440, 6, 1.4f, .42f, .38f, 1.25f, 1, true, 0, 0, .40f, .04f },
    { "D14 LONGBOW", M_G_DMR, 48, 4.2f, 15, 2.2f, 620, 5, 3.0f, .08f, 1.3f, 1.8f, 1, false, 0, 0, .85f, .07f },
    { "RIFLE BUTT", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 0, 0, 1, 0 },
    { "ARTILLERY", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 7.0f, 130, 1, .8f },
    { "SMOKE", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 0, 0, 1, 0 },
    { "FLASH", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 0, 0, 1, 0 },
    { "ANTI-TANK GRENADE", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 3.0f, 60, 1, 1 },
    { "MINE", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 3.5f, 150, 1, 1 },
    { "TURNING GUN", 0, 22, 10, 1, 0, 480, 5, .6f, .6f, 0, 1.5f, 1, true, 0, 0, .7f, .20f },
    { "TRUCK FLAK", 0, 16, 6, 1, 0, 360, 2, .5f, .5f, 0, 1.5f, 1, true, 2.6f, 26, 1, .6f },
    { "DOOR GUN", 0, 20, 12, 1, 0, 460, 5, .8f, .8f, 0, 1.3f, 1, true, 0, 0, .7f, .18f },
    { "ROCKET SALVO", 0, 120, 3, 1, 0, 95, 9.8f, 1.1f, 1.1f, 0, 1.2f, 1, true, 7.0f, 130, 1, .8f },
    { "NOSE GUNS", 0, 30, 14, 1, 0, 620, 2, .3f, .3f, 0, 1.3f, 1, true, 0, 0, .8f, .55f },
    { "GIANT'S CANNON", 0, 260, .6f, 1, 0, 190, 6, .7f, .7f, 0, 1.6f, 1, true, 7.0f, 140, 1, 1 },
    { "RAIL GUN", 0, 2200, .03f, 1, 0, 1400, 0, 0, 0, 0, 3, 1, true, 16, 420, 1, 1 },
    { "BEAM", 0, 170, 1, 1, 0, 1, 0, 0, 0, 0, 1.6f, 1, true, 0, 0, 1, 1 },
    { "DRONE", 0, 30, 1.4f, 1, 0, 17, 0, 6, 6, 0, 1.4f, 1, true, 2.4f, 55, 1, .5f },
    { "TOWER STRIKE", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 30, 900, 1, 1.5f },
    { "RUN OVER", 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, false, 0, 0, 1, 0 },
};
static std::array<Gun, GUNS> makeGuns() {
    std::array<Gun, GUNS> o{};
    for (int i = 0; i < G_KIT0; i++) o[i] = OLDGUN[i];
    for (int i : { (int)G_RIFLE0, (int)G_RIFLE1, (int)G_RIFLE2, (int)G_SMG, (int)G_DMR, (int)G_HEAVY, (int)G_SCATTER }) o[i].trait = TR_PARTS;
    o[G_SCATTER].trait |= TR_PUMP, o[G_LONG].trait = TR_BOLT | TR_SCOPED, o[G_PISTOL].trait = TR_HANDY, o[G_TUBE].trait = TR_ROCKET | TR_NOCASE, o[G_ROCKETS].trait = TR_ROCKET;
    o[G_FLAKT].trait = TR_FLAK | TR_LOB, o[G_ARTY].trait = TR_ROCKET, o[G_ARTY].life = 24, o[G_BROAD].trait = TR_LOB, o[G_BROAD].life = 6, o[G_DRONE].trait = TR_ROCKET, o[G_DRONE].life = 14, o[G_RAIL].life = 2;
    o[G_PISTOL].heft = .75f, o[G_SMG].heft = .8f, o[G_DMR].heft = 1.2f, o[G_LONG].heft = 1.4f, o[G_HEAVY].heft = 1.6f, o[G_TUBE].heft = 1.5f;
    for (int k = 0; k < KINDS; k++)
        for (int a = 0; a < 3; a++) {
            const Kind& K = KIND[k];
            const Make& M = MAKE[a];
            Gun& g = o[G_KIT0 + k * 3 + a];
            g.name = K.gun[a], g.mesh = M_KIT0 + k * 3 + a, g.dmg = K.dmg * M.dmg, g.rate = K.rate * M.rate, g.reload = K.reload * M.reload, g.speed = K.speed * M.speed, g.fall = K.fall * M.fall;
            g.mag = K.mag <= 2 ? K.mag : a == 1 ? ceilf(K.mag * M.mag) : floorf(K.mag * M.mag + .5f);
            g.hip = K.hip * M.hip, g.aim = K.aim * M.aim, g.kick = K.kick * M.kick, g.zoom = K.zoom, g.pellets = K.pellets, g.hold = K.hold, g.splash = K.splash, g.blast = K.blast * M.dmg, g.keep = K.keep, g.armor = K.armor;
            g.kind = k, g.army = a, g.trait = K.trait, g.life = K.life, g.heft = K.heft * (a == 0 ? 1.1f : a == 1 ? .92f : 1);
        }
    return o;
}
static const std::array<Gun, GUNS> GUN = makeGuns();
static bool is(int gun, u32 trait) { return gun >= 0 && (GUN[gun].trait & trait) != 0; }
static bool carried(int gun) { return gun >= G_KIT0 || (gun >= 0 && OLDGUN[gun].mesh && gun != G_TOOL); } // can be held by a person, and lost
// five things to carry: the class's gun, one for everybody, a pistol, the tool of medics, engineers and masons, and the rocket launcher if that is the gadget
enum { SL_CLASS, SL_GUN, SL_PISTOL, SL_TOOL, SL_TUBE, SLOTS };
static int carries(int job, int kind) { // which slot of this class a kind of gun goes into, or -1
    if (kind == job || kind == KD_TUBED + job) return SL_CLASS;
    if (kind == KD_CARBINE || kind == KD_SMG || kind == KD_MARKSMAN) return SL_GUN;
    if (kind == KD_LIGHT || kind == KD_REVOLVER || kind == KD_MPISTOL) return SL_PISTOL;
    return kind == KD_ROCKET ? SL_TUBE : -1;
}
static bool hasTool(int job) { return job == J_MEDIC || job == J_ENGI || job == J_MASON; }
static const Craft CRAFT[MACHINES] = { CRAFT_LIST };
static const char* craftName(int kind, int army) { return CRAFT[kind].name[kind >= C_GIANT ? giantArmy(kind) : army]; }
enum { U_MAG, U_HANDS, U_SKIN, U_LEGS, U_FUEL, U_CHEAP, U_TOOL, U_POCKETS, UPS };
struct Up {
    const char* name;
    const char* text;
    int cost;
};
static const Up UP[UPS] = { { "EXTENDED MAGAZINES", "Shots in a magazine x1.25", 150 }, { "FAST HANDS", "Reload time x0.75", 200 }, { "SHIELD PLATES", "Plus 20 shield", 250 }, { "RUNNING GEAR", "Sprint speed x1.1", 200 }, { "SPARE CELLS", "Ability recharge x1.33, jump fuel x1.33", 250 }, { "MOTOR POOL", "Vehicle cost x0.75", 300 }, { "BETTER TOOL", "Heal and repair speed x1.5", 150 }, { "GRENADE BELT", "Plus 2 grenades", 200 } };
// parts for whatever you carry in the first slot: one sight and one barrel at a time
enum { A_SCOPE, A_SUPP, A_COMP, A_LONG, PARTS };
static const Up PART[PARTS] = { { "SCOPE", "Zoom 2.5x instead of a red dot", 150 }, { "SUPPRESSOR", "They notice you from x0.6 the distance. Damage x0.9", 200 }, { "COMPENSATOR", "Recoil x0.55", 200 }, { "LONG BARREL", "Bullet speed x1.3, spread x0.7", 250 } };
// what the magazine is filled with. Bought once like the parts (bits PARTS and up of Cfg::parts), for every gun it fits, and each pays for what it does
enum { AM_PLAIN, AM_PIERCE, AM_HOLLOW, AM_SHOCK, AM_FIRE, AM_BURST, AMMOS };
static const struct Ammo {
    const char* name;
    const char* text;
    int cost;
    float people, machine, shield, flesh; // all multiply the damage: to people, to vehicles, and then to the shield and to the health under it
    vec3 color;                           // of the line it draws
} AMMO[AMMOS] = {
    { "STANDARD", "Nothing special, nothing given up", 0, 1, 1, 1, 1, { 1, 1, 1 } },
    { "PIERCING", "Damage to vehicles x3, to people x0.85", 300, .85f, 3, 1, 1, { 1, .78f, .25f } },
    { "HOLLOW POINT", "Damage to health x1.3, to shields x0.75", 300, 1, 1, .75f, 1.3f, { 1, .45f, .62f } },
    { "SHOCK", "Damage to shields x1.5, to health x0.9", 300, 1, 1, 1.5f, .9f, { .35f, .85f, 1 } },
    { "INCENDIARY", "Damage x0.85. Burns people for 24 more over 3 seconds", 300, .85f, .85f, 1, 1, { 1, .38f, .08f } },
    { "EXPLOSIVE", "Damage x0.8. Enemies within 1.5 m of the hit take half of it too", 300, .8f, .8f, 1, 1, { 1, .92f, .55f } } };
static bool ammoFits(int gun, int a) { // piercing goes into all that shoots, the others only into plain bullets, nails and darts
    if (a == AM_PLAIN) return true;
    if (gun == G_SENTRY || gun == G_TOOL || is(gun, TR_BATON)) return false;
    return a == AM_PIERCE || (GUN[gun].splash <= 0 && !is(gun, TR_FLAME) && !is(gun, TR_LOCK));
}
static float ammoDamage(const Ammo& a, float shield, float d) { // what a hit of d comes to on somebody with this much shield left
    d *= a.people;
    const float s = tmin(d, shield / a.shield); // the part of it that the shield stops
    return s * a.shield + (d - s) * a.flesh;
}
// upgrades of one gun: five levels of each, bought gun by gun. Every level adds `step` to a factor that begins at 1
enum { T_DMG, T_RATE, T_KICK, T_SPREAD, T_MAG, T_RELOAD, T_HANDLE, TUNES };
static const int TUNEMAX = 5; // prices are in looks.h, they are paid by the part
static const int PARTOF[GUNUPS][2] = { { T_SPREAD, T_SPREAD }, { T_RATE, T_RATE }, { T_MAG, T_RELOAD }, { T_KICK, T_HANDLE }, { T_DMG, T_DMG } }; // what each of a gun's five parts makes better
static const struct { const char* name; float step; } TUNE[TUNES] = { { "DAMAGE", .06f }, { "FIRE RATE", .04f }, { "RECOIL", -.10f }, { "SPREAD", -.10f }, { "MAGAZINE", .15f }, { "RELOAD", -.08f }, { "HANDLING", -.10f } };
static const int OLDONES = 10, OLDGUNS[OLDONES] = { G_RIFLE0, G_RIFLE1, G_RIFLE2, G_SMG, G_DMR, G_LONG, G_HEAVY, G_SCATTER, G_PISTOL, G_TUBE }; // what the bots carry
static float tuned(int t, int level) { return 1 + TUNE[t].step * level; }
static bool tunes(int gun, int t) { return GUN[gun].mag > 1 || (t != T_RATE && t != T_MAG && t != T_SPREAD); } // what holds one shot has no rate and no magazine
static bool takesUp(int gun, int part) { return !is(gun, TR_BATON) && (tunes(gun, PARTOF[part][0]) || tunes(gun, PARTOF[part][1])); }
static float weight(int gun) { // seconds until it is up, roughly: to the eye, or out of the bag
    return GUN[gun].heft;
}

static const int RANKS = 50;
static int xpFor(int rank) { return 250 * (rank - 1) * (rank + 2); } // everything it takes to get there: 1000, 2500, 4500 ...
static int rankOf(int xp) {
    int r = 1;
    while (r < RANKS && xp >= xpFor(r + 1)) r++;
    return r;
}
static const char* rankName(int r) {
    static const char* const N[10] = { "RECRUIT", "PRIVATE", "CORPORAL", "SERGEANT", "LIEUTENANT", "CAPTAIN", "MAJOR", "COLONEL", "GENERAL", "MARSHAL" };
    return N[tmin(9, (r - 1) / 5)];
}
// orders: three at a time, a new one for each that is done
enum { O_KILL, O_HEAD, O_POINT, O_BASE, O_REVIVE, O_WRECK, O_NADE, O_ASSIST, O_SUPPORT, O_CRAFT, O_KINDS };
struct Order {
    int kind = 0, need = 0, have = 0;
};
static const struct { const char* text; int lo, hi, step, xp; } ORDER[O_KINDS] = { { "Take out %d enemies", 10, 25, 5, 40 }, { "Make %d head shots", 3, 8, 1, 110 }, { "Turn %d control points", 2, 5, 1, 180 }, { "Help take %d bases", 1, 2, 1, 600 }, { "Revive %d of your own", 3, 6, 1, 130 }, { "Destroy %d vehicles", 1, 3, 1, 400 }, { "Take out %d with grenades", 2, 5, 1, 160 }, { "Make %d assists", 4, 10, 2, 70 }, { "Call support %d times", 2, 4, 1, 150 }, { "Take out %d from a vehicle", 5, 12, 1, 70 } };
// support, called from the sky and paid with supply
enum { B_SHELLS, B_SCAN, B_POD, CALLS, B_TOWER = CALLS };
static const struct { const char* name; const char* text; int cost, rank; } CALL[CALLS] = { { "ARTILLERY", "12 shells where you look", 220, 20 }, { "SCAN", "Shows enemies within 130 m for 20 s", 80, 4 }, { "SUPPLY POD", "Heals, and gives grenades back, for 40 s", 120, 10 } };
static int callsAt(int prestige) { return prestige >= 5 ? 3 : prestige >= 1 ? 2 : 1; } // how many of them you may have at once
static const int MATES = 5; // in your fireteam

struct Ctl { // what somebody wants to do this moment, person or not
    float fwd = 0, side = 0, up = 0, yaw = 0, pitch = 0; // side: + is to the right
    bool fire = false, alt = false, aim = false, jump = false, sprint = false, reload = false, power = false, nade = false, use = false, crouch = false, knife = false, under = false; // under: the grenade tube below the barrel
    bool nade2 = false, hold = false, spot = false; // the second gadget; the use key held down; mark what you look at
    int slot = -1;
};
static const int ENDLESS = -1000;
struct Fighter {
    bool alive = false, person = false, ground = true;
    int crew = 0, job = 0, squad = 0, ride = -1, slot = 0, name = 0, killer = -1;
    vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }, old = { 0, 0, 0 };
    float yaw = 0, pitch = 0, oldYaw = 0, hp = 0, shield = 0, calm = 0, cool = 0, reload = 0, ammo[SLOTS] = {}, bloom = 0, flash = 0, stride = 0, pace = 0, crouch = 0;
    float power = 0, active = 0, fuel = 1, body = 0, wait = 0, revive = 0, loud = 0, nadeCool = 0, swap = 0;
    int nades = 2, primary = 0, kills = 0, deaths = 0;
    float score = 0;
    bool fired = false, was = false; // trigger held on the last tick
    // the head of a bot
    float think = 0, seen = 0, wander = 0, stuck = 0, jig = 0, skill = .5f;
    int foe = -1, foeCraft = -1, goal = -1, friend_ = -1;
    vec3 spot = { 0, 0, 0 }, mark = { 0, 0, 0 }; // where to stand by the beacon; the next place to walk to
    Ctl c;
    // several helpers work on the fighters at once: each fighter has its own dice, and what would touch others waits in here
    u32 dice = 1;
    int at = -1;      // the base it stands in
    float fall = 0;   // damage from a landing
    int markAge = 0;
    bool wedged = false, bail = false, jammed = false;
    bool halts = false;               // a bot: its mark is where it wants to stand, not only a place on the way
    bool mate = false, sharp = false; // one of your fireteam; carries a scope
    float mine = 0, knife = 0, lost = 0; // how much of its harm was your doing; time until the next stab; seconds a mate has been out of touch
    int salvo = 0, held = -1, clips = 0; // shots of a burst still to come; a gun from the ground instead of your own, and the magazines left for it
    float stun = 0, tube = 0, rest = 0;  // cannot move or shoot; until the next grenade from under the barrel; lies on cover
    int chair = 0;                       // which seat of the machine, 0 drives
    float safe = 0, shown = 0;           // cannot be hurt yet; your side sees where it is
    int marked = -1;                     // who pointed it out
    int gad = GD_FRAG, gad2 = -1, nades2 = 0; // what hangs on the belt
    float back = 0, back2 = 0;           // until one more of it is there
    int second = 0;                      // a bot: 1 with the second gun of its class
    int beside_ = -1;                    // a bot on foot: the vehicle it has to walk round
    int errand = 0;                      // a bot: 1 is after the power switch of the base it goes to
    int via = 0, route = 0;              // a bot: 0 straight in, else the flank it walks to first, plus 1. route: how it came, kept after it got there
    float wall = 0;                      // seconds of building that are still in its hands (bots)
    int gone_ = 0;                       // limbs lost, for the picture: bits of the bones
    vec3 push = { 0, 0, 0 };             // which way the last hit shoved it
    int hits = 0, shots = 0;             // for the war report
    int doll = 0;                        // its bones in Game::doll once it has fallen, plus one
};
struct Machine {
    bool alive = false, parked = false;
    int kind = 0, crew = 0, driver = -1;
    vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }, old = { 0, 0, 0 };
    float yaw = 0, pitch = 0, roll = 0, oldYaw = 0, tyaw = 0, tpitch = 0, hp = 0, cool = 0, cool2 = 0, walk = 0, empty = 0, flash = 0, age = 0, boost = 1, stuck = 0, back = 0;
    float steer = 0, lean = 0, ramp = 0, trod = 0; // front wheels; nose up when it pulls away; how far an APC's ramp is down
    int make = 0, owner = -1;              // whose model it is, whatever side drives it now; who called it
    int seat[SEATS];                       // everybody but the driver (seat[0] is not used)
    int back_ = BK_TROOPS;                 // the truck: what it carries
    float load = 0, leaveT = 0;            // supply on board; a bot's transport leaves when this is over
    int from = -1, dest = -1, run = 0;     // the bases of its trip. run: 0 a free machine, 1 on its way, 2 coming home
    float gyaw = 0, gpitch = 0, gcool = 0; // the second gun
    float power = 0, shown = 0, heat = 0;  // the engine of an aircraft; your side sees it; flares or smoke ready again
    float part[GPARTS] = {};               // a giant's pieces
    u8 lvl[VPARTS] = {}, skin = 0;
    vec3 aim = { 0, 0, 0 }, beam = { 0, 0, 0 }; // what artillery and giants shoot at; where the lighthouse's beam is
    float act = 0, ammo = 0, phase = 0;    // giants: the time of what they do; rockets left in the launcher; steps, drill, beam
    vec3 was = { 0, 0, 0 };                // where it was some seconds ago, to notice that it gets nowhere
    float wasT = 0;
    Machine() { for (int& k : seat) k = -1; }
    int riders() const { int n = driver >= 0; for (int k : seat) n += k >= 0; return n; }
};
struct Screen { // a shield bearer's wall of light
    vec3 p;
    float yaw, hp, t;
    int crew, by;
    float flash;
};
struct Sensor { vec3 p; int by, crew; float t; };
struct Made { // something a mason builds or has built
    int kind, crew, by;
    vec3 p;
    float yaw, hp, done;
    std::vector<int> box;
    float flash;
};
struct Stain { vec3 p, n; float r, t; }; // blood on the ground
struct Chunk_ { vec3 p, v; float yaw, spin, t; int what, crew; vec3 n = { 0, 1, 0 }; }; // a piece of somebody, for a while
struct Sentry {
    bool alive = false;
    int crew = 0, owner = -1, foe = -1;
    vec3 p = { 0, 0, 0 };
    float yaw = 0, pitch = 0, hp = 0, cool = 0, think = 0, age = 0;
};
struct Shot {
    vec3 p, v;
    int gun, crew, owner, craft; // craft: the machine it came from, which it cannot hit
    float life, gone;
    bool near_;
    float k = 1; // times the gun's damage
    int lock = -1;      // the machine it follows
    int ammo = 0;       // which of AMMO it is
    int prey = -1;      // the person a drone is after
};
struct Drop { // a gun whose owner fell
    vec3 p;
    float yaw, t, ammo;
    int gun;
};
struct Cloud { // smoke
    vec3 p;
    float t;
};
struct Trap { // a mine
    vec3 p;
    int by, crew;
    float t;
};
struct Trail { // the line one of your shots has drawn through the air, fading after it is gone
    vec3 a, b;
    float gone, t;
    int gun, ammo;
};
struct Burn { // somebody your incendiary rounds have set on fire
    int who, gun, left; // left: how many more times it hurts
    float next;
};
struct Mark { // what you have just done to somebody: a number over them that adds up while you keep hitting
    int kind, id; // 0 a fighter, 1 a machine, 2 a sentry
    vec3 p;
    float n, t, pop;
    bool head, dead;
};
static const float HITTIME = .28f, TRAILTIME = .30f;
struct Support { // something called from above: shells still to fall, a pod on its way down or on the ground
    int kind, by, crew, left;
    vec3 p;
    float t;
};
struct Post { // a beacon
    int owner = -1, who = -1;
    float hold = 0; // 0..1, how firmly
    int count[CREWS] = {};
};
struct Hold { // a base
    int owner = -1;
    float timer[CREWS] = {};
    int count[CREWS] = {};
    float hot = 0; // how much fighting there is
    float cut = 0, work = 0; // work: 0..1, how far somebody is with the power switch; cut: 1 the power is off, nobody can deploy here
    float store = 2000, truck = 0; // supply in the base; seconds until the next truck is asked for
    int alarm = 0; // who is at the switch right now, plus one
};
struct Puff {
    vec3 p, v;
    float t, life, s0, s1, r, g, b, a;
    int shape;
    float glow, drag, rise;
};
struct Flare { // light without a lamp: a shot, an explosion
    vec3 p, col;
    float radius, t, life;
};
struct Cue {
    int id;
    vec3 p;
    float gain, rate;
    bool here;
    float wait = 0; // seconds until it is heard
    vec3 v = { 0, 0, 0 }; // whatever makes it is on the move
};
struct Feed {
    int a, b, gun; // fighters
    float t;
    bool head;
};
struct News {
    char s[80];
    int crew;
    float t;
};
struct Pop {
    char s[48];
    float t;
    int n;
};
// the guns come first, S_AUTO is what vehicles and sentries fire; S_FAR and S_FARBOOM are what is left of them over a few hundred meters
enum { S_R0, S_R1, S_R2, S_SMG, S_DMR, S_LONG, S_HEAVY, S_SCATTER, S_PISTOL, S_SUPP, S_AUTO, S_CANNON, S_TUBE, S_FAR, S_BOOM, S_BIGBOOM, S_FARBOOM, S_TAIL, S_HIT, S_HEAD, S_KILL, S_HURT, S_STEP, S_JUMP, S_LAND, S_MAGOUT, S_MAGIN, S_BOLT, S_PUMP, S_CASE, S_SWAP, S_AIM, S_EMPTY, S_BURN, S_MEND, S_FADE, S_SKIN, S_CLANG, S_DIRT, S_WALK, S_HUM, S_FLY, S_CLICK, S_NO, S_BUY, S_TAKEN, S_LOST, S_BEACON, S_TICK, S_WIN, S_DOWN, S_SPAWN, S_WHIZ, S_ZAP, S_FIZZ, S_LOCK, S_KIT0, S_COUNT = S_KIT0 + KINDS * 3 }; // S_KIT0: the armory, in the order of its guns

struct Game {
    const World* w = 0;
    static const int HASH = 432, SQUADS = 24, HUNTERS = 6; // no more than HUNTERS bots aim at a person at once
    static constexpr float HC = 12.0f, FLIGHT = 260.0f;
    std::vector<Fighter> f;
    std::vector<Machine> m;
    std::vector<Sentry> s;
    std::vector<Shot> shot;
    std::vector<Post> post;
    std::vector<Puff> puff;
    std::vector<Flare> flare;
    std::vector<Cue> cue;
    std::vector<Feed> feed;
    std::vector<News> news;
    std::vector<Pop> pop;
    std::vector<Trail> trail;
    std::vector<Mark> mark;
    std::vector<Drop> drop;
    std::vector<Cloud> cloud;
    std::vector<Trap> trap;
    int toss = 0;                          // what you throw: TH_
    int ammoType = AM_PLAIN;               // what your guns are loaded with, if it fits them
    std::vector<Burn> burns;
    int lockOn = -1;                       // the vehicle your launcher looks at, and for how long
    float lockT = 0, blind = 0;            // blind: a flash, 1 is all white
    Hold hold[SITES];
    int coreBy = -1; // who keeps the core of the tower, and for how long
    float coreT = 0;
    Sky sky;          // the weather and the hour over this map, made anew ten times a second
    double dayClock = 9 * 60; // the war's clock: a day of 24 hours is 1440 of its seconds
    int weather = -1; // for the pictures of the tests: always this one
    int me = -1, myRow = 0;
    // what you bring along and what you have done; the app keeps it from war to war
    int xp = 0, sight = 0, barrel = 0, streak = 0, bestStreak = 0, chain = 0, tally[8] = {}; // tally: kills, deaths, heads, points, bases, revives, vehicles, wins, for the card at the end
    Order todo[3];
    float chainT = 0, scan = 0, alertT = 200, callWait = 0;
    int alert = -1;       // the base where everything counts double
    int order = 0;        // your fireteam: 0 follows, 1 goes to orderAt
    vec3 orderAt = { 0, 0, 0 };
    float shellT[CREWS] = { 30, 45, 60 };
    std::vector<Support> sup;
    float supply = 0, clock = 0, respawn = 0, over = 0, credits = 0, hitMark = 0, killMark = 0, headMark = 0, hurt = 0, shake = 0, kickP = 0, kickY = 0;
    vec3 hurtFrom = { 0, 0, 0 }, ear = { 0, 0, 0 };
    int winner = -1, wins[CREWS] = {};
    bool ups[UPS] = {}, quiet = false;
    u8 lvl[GUNS][TUNES] = {};              // how far your guns are upgraded
    u8 skinOf[GUNS] = {};                  // the skin each of them wears, see looks.h
    int kit[SLOTS] = { -1, -1, -1, -1, -1 }; // the guns you chose to arrive with
    int gad[2] = { GD_FRAG, -1 };          // your gadgets; the second from the first prestige on
    u8 vlvl[MACHINES][VPARTS] = {}, vskin[3][MACHINES] = {}, jobSkin[JOBS] = {}; // your vehicles' parts and skins, your armor's skin
    bool final_[FINALS] = {};              // what of your army's final skin you wear
    int prestige = 0, perk[PICKS] = {}, command_ = 0; // command_: how many groups listen to you, see GROUPS
    int getUp = 0;                         // you are down: 0 a medic can come, 1 one has been there and it is your choice, 2 you want to go elsewhere
    bool leaveMe(int i) const { return i == me && getUp; } // no work for a medic
    void stand() { // you take it: up again where you fell
        if (me < 0 || f[me].alive || getUp != 1 || f[me].body <= 0) return;
        Fighter& o = f[me];
        const int pr = o.primary;
        rise(me, o.p, o.yaw, o.job);
        o.primary = pr, o.hp = 70, o.shield = 0, getUp = 0;
    }
    int calls = 0;                         // bits: the support you picked, see CALL
    int second = -1;                       // the ability you borrowed (ninth prestige)
    float power2 = 0, active2 = 0;
    bool gore = true;
    int count[COUNTS] = {};                // everything counted about you, see medals.h
    int medalNew = -1, medalNewStep = 0;   // for the picture: what you just got, and for how long it is shown
    float medalT = 0;
    int mateJob[MATES] = { J_MEDIC, J_HEAVY, J_ENGI, J_JUMP, J_RIFLE };
    bool struck = false;                   // the tower strike was used in this battle
    std::vector<int> tags;                 // the commanders whose tags you took: the number of the name times 4, plus the army
    std::vector<int> wrecks;               // giants you helped to bring down
    int gunKills[GUNS] = {};               // in this battle
    char turning[96] = {};                 // the moment that turned the battle
    float turnT = 0;
    // orders
    struct Cmd { int kind = -1, site = -1; vec3 at = { 0, 0, 0 }; float t = 0, held = 0; } cmd[GROUPS];
    // what is put up, thrown down and lies about
    std::vector<Screen> screen;
    std::vector<Sensor> sensor;
    std::vector<Made> made;
    std::vector<Stain> stain;
    std::vector<Chunk_> bits;
    int work = W_LOW;                      // what your mason builds next
    float workYaw = 0, stuff = 100;
    vec3 workAt = { 0, 0, 0 };
    bool workOk = false;
    float hookT = 0;                       // you hang on the hook
    vec3 hookAt = { 0, 0, 0 };
    float stealT = 0;                      // how far you are with somebody else's vehicle, and which one
    int stealAt = -1;
    int giantUsed[CREWS] = {};             // giants this battle
    bool noHome[CREWS] = {};               // an army that has lost its home gets none of them, and half the supply
    float fund[CREWS] = {};                // what the generals have saved up for one
    float leapT = 0, airT = 9, eyeT = 0;   // a jump asked for just before you land, or just after an edge, still counts. eyeT: how far the sight is up, 1 is ready
    bool leapt = false, lostHead = false;
    int lostGun = -1; // what got you the last time, and from how far
    float lostFar = 0;
    float press = 0, sinceShot = 9;        // a pull of the trigger is remembered for a moment
    bool load = false;                     // you asked for a reload: it starts as soon as the gun lets it
    int burst = 0;                         // shots since you last let go: the recoil follows a path
    int aim_[CREWS][3] = {}; // sites: first choice, second, the one to defend
    int front[CREWS][SQUADS] = {}; // the base each squad is sent to
    static const int ROUTES = World::FLANKS + 1;
    float routeWorth[CREWS][SITES][ROUTES] = {}, routeLoss[CREWS][SITES][ROUTES] = {}; // what a commander thinks of every way into a base, and who fell on it lately
    float planT[CREWS] = {};
    bool rushed[CREWS] = {}; // somebody else keeps the core: that comes first
    float aimAge[CREWS] = {};
    u32 r = 12345;
    struct Body { // a fighter as the others see it: where it was when the tick began
        vec3 p;
        int k;
    };
    struct Crowd { // one crew on foot (and its fallen), sorted by squares of the land
        std::vector<int> first;
        std::vector<Body> b;
    } crowd[CREWS];
    std::vector<int> hunted, fill;
    // how your gun feels, and the testing range: a flat place, targets in front of you, no war
    float feel[FEELS];
    float ready = 0;       // seconds until the gun is up after a sprint
    bool range = false, rangeShoot = false, rangeFound = false, peace = false; // peace: nothing to shoot at either, the trophy hall
    int rangeGun = -1;     // what you hold there instead of your class's weapon
    vec3 rangeAt = { 0, 0, 0 };
    float rangeYaw = 0;
    // you alone: climbing, sliding, and a reload that remembers what was done
    float climbT = 0, climbAll = 1, slideT = 0, slideWait = 0;
    vec3 climbFrom = { 0, 0, 0 }, climbTo = { 0, 0, 0 }, climbGo = { 0, 0, 0 }, lastAt = { 0, 0, 0 };
    bool slid = false, jetWait = false, loadEmpty = false;
    int kept[SLOTS] = {}; // for every weapon: 0 nothing begun, 1 the magazine is out, 2 the new one is in and only the bolt is missing
    void calmDown() { climbT = slideT = slideWait = 0, hookT = 0, slid = jetWait = false; for (int& k : kept) k = 0; }
    Game() { for (int i = 0; i < FEELS; i++) feel[i] = KNOB[i].set[FP_WAS]; }
    std::mutex pen; // sounds and sparks may come from several helpers
    int stat[8] = {}, per = 0, wars = 0;
    long long tick = 0;

    static u32*& dice() { // the dice in use: a fighter's own while many think at once, else the war's
        static thread_local u32* d = 0;
        return d;
    }
    struct Roll {
        Roll(u32& d) { dice() = &d; }
        ~Roll() { dice() = 0; }
    };
    float R() {
        u32* d = dice();
        return rnd01(d ? *d : r);
    }
    float R(float a, float b) { return a + (b - a) * R(); }
    float Gs() { return (R() + R() + R() - 1.5f) * 1.15f; }
    void sound(int id, vec3 p, float gain = 1, float rate = 1, vec3 v = { 0, 0, 0 }) {
        if (quiet) return;
        float d = len(p - ear);
        if (d > 420 || gain * 13 / (13 + d) < .012f) return;
        std::lock_guard<std::mutex> l(pen);
        if (cue.size() < 1500) cue.push_back({ id, p, gain, rate, false, 0, v }); // the loudest are picked later
    }
    void tell(int id, float gain = 1, float rate = 1, float wait = 0) {
        if (!quiet) cue.push_back({ id, V(0, 0, 0), gain, rate, true, wait });
    }
    void announce(int crew, const char* fmt, ...) {
        News n;
        va_list a;
        va_start(a, fmt);
        vsnprintf(n.s, sizeof n.s, fmt, a);
        va_end(a);
        n.crew = crew, n.t = 0;
        news.push_back(n);
        if (news.size() > 4) news.erase(news.begin());
    }
    bool canDo(int order_) const { // nobody is asked for what their rank has not opened yet
        const int r_ = rankOf(xp);
        if (order_ == O_SUPPORT) return calls != 0;
        if (order_ == O_REVIVE) return r_ >= opensAt(jobLevel(J_MEDIC), prestige);
        if (order_ == O_CRAFT) return r_ >= opensAt(CRAFT[C_BUGGY].level, prestige); // the first one with a gun
        return true;
    }
    void newOrder(int k) {
        for (int tries = 0; tries < 30; tries++) {
            Order o;
            o.kind = (int)(R() * O_KINDS) % O_KINDS;
            bool twice = false;
            for (int j = 0; j < 3; j++) twice = twice || (j != k && todo[j].need > 0 && todo[j].kind == o.kind);
            if (twice || !canDo(o.kind) || (o.kind == todo[k].kind && todo[k].need > 0)) continue;
            const auto& d = ORDER[o.kind];
            o.need = d.lo + (int)(R() * ((d.hi - d.lo) / d.step + 1)) * d.step;
            o.need = tmin(d.hi, o.need);
            todo[k] = o;
            return;
        }
    }
    void did(int kind) { // you: one step further on the orders that ask for it
        if (range) return;
        for (int k = 0; k < 3; k++) {
            Order& o = todo[k];
            if (o.kind != kind || o.need <= 0 || ++o.have < o.need) continue;
            const float x = (float)(o.need * ORDER[kind].xp);
            newOrder(k);
            earn(me, x, "ORDER DONE"), credits += 25, tell(S_BUY, .7f);
        }
    }
    const char* opened(int k) const { // all that this level brings, with your prestiges
        static char s[96];
        const char* a = opened1(k);
        for (int i = 0; i < CALLS; i++)
            if (opensAt(CALL[i].rank, prestige) == k) {
                if (!a) return CALL[i].name;
                snprintf(s, sizeof s, "%s AND %s", a, CALL[i].name);
                return s;
            }
        return a;
    }
    const char* opened1(int k) const {
        static char s[64];
        for (int i = 0; i < JOBS; i++) if (opensAt(jobLevel(i), prestige) == k) return TRADE[i].name;
        for (int i = 0; i < KINDS; i++) if (opensAt(KINDLEVEL[i], prestige) == k && k > 1) return KIND[i].name;
        for (int i = 0; i < MACHINES; i++) if (opensAt(CRAFT[i].level, prestige) == k && (i < CRAFTS || me < 0 || giantArmy(i) == f[me].crew)) return craftName(i, me >= 0 ? f[me].crew : 0);
        for (int i = 0; i < GADGETS; i++) if (opensAt(GADGET[i].level, prestige) == k && k > 1) return GADGET[i].name;
        for (int i = 0; i < GROUPS; i++) if (GROUPLEVEL[i] == k && command_ <= i) { snprintf(s, sizeof s, "COMMAND OF YOUR %s", GROUPNAME[i]); return s; }
        return 0;
    }
    void tally_(int n, int by = 1) { // one more of something: it may be enough for a medal
        if (range || tutor >= 0) return;
        int was[MEDALS];
        for (int i = 0; i < MEDALS; i++) was[i] = medalStep(i, count);
        if (n == N_STREAK) count[n] = tmax(count[n], by);
        else count[n] += by;
        for (int i = 0; i < MEDALS; i++) {
            const int s = medalStep(i, count);
            if (s <= was[i]) continue;
            static const char* const M[3] = { "BRONZE", "SILVER", "GOLD" };
            medalNew = i, medalNewStep = s, medalT = 6, credits += MEDALPAY[s - 1], got[i] = (u8)s, tell(S_TAKEN, .7f, 1.4f);
            if (me >= 0) announce(f[me].crew, "%s MEDAL: %s  +%d CREDITS", M[s - 1], MEDAL[i].name, MEDALPAY[s - 1]);
        }
    }
    u8 got[MEDALS] = {}; // medals of this battle, for the report
    int tutor = -1;      // the step of the first mission, -1 none
    int tutorAt = 0, tutorCrew = 0; // its base, and whose first mission it is
    void earn(int i, float n, const char* why) {
        if (i == me && alert >= 0 && flat(f[i].p - w->site[alert].p) < 150) n *= 2;
        f[i].score += n;
        if (i != me || range) return; // practice earns nothing
        const int was = rankOf(xp);
        xp += (int)n;
        for (int k = was + 1; k <= rankOf(xp); k++) { // and what it opens
            const int pay = paysLevel(k) ? 1100 : 100;
            const char* open = opened(k);
            for (int g = 0; g < GROUPS; g++)
                if (k >= GROUPLEVEL[g]) command_ = tmax(command_, g + 1);
            announce(f[me].crew, open && strstr(open, " AND ") ? "RANK %d: %s OPEN  +%d CREDITS" : open ? "RANK %d: %s OPENS  +%d CREDITS" : "RANK %d: %s  +%d CREDITS", k, open ? open : rankName(k), pay);
            credits += pay, tell(S_TAKEN, .6f, 1.25f);
        }
        credits += n / 7;
        Pop p;
        snprintf(p.s, sizeof p.s, "%s", why);
        p.t = 0, p.n = (int)n;
        pop.push_back(p);
        if (pop.size() > 6) pop.erase(pop.begin());
    }
    void spark(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int shape, float glow, float drag = 1, float rise = 0) {
        if (quiet) return;
        float d = len(p - ear);
        if (d > 700 || (d > 160 && s1 < .6f)) return;
        std::lock_guard<std::mutex> l(pen);
        if (puff.size() > (d < 60 ? 5000u : d < 160 ? 3500u : 2200u)) return; // what is close always finds room
        puff.push_back({ p, v, 0, life, s0, s1, c.x, c.y, c.z, a, shape, glow, drag, rise });
    }
    float dark() const { return 1 - smooth(.25f, .85f, sky.dim); } // 0 by day, 1 at night and in the blackest storms
    void flareUp(vec3 p, float radius, vec3 col, float life) { // lights up what is around it for a moment; only for the picture
        if (quiet || len(p - ear) > tmin(1200.0f, radius * 45)) return;
        std::lock_guard<std::mutex> l(pen);
        if (flare.size() < 500) flare.push_back({ p, col, radius, 0, life });
    }

    // ---- the lay of the war
    bool reach(int crew, int site) const { // may this crew take it? Only next to ground it already holds
        if (w->site[site].home >= 0) return false;
        if (tutor >= 0) return site == tutorAt && (crew == keeper || crew == tutorCrew); // the first mission is about one base and two armies
        if (w->site[site].kind == K_HOME) { // the fortress: only when everything around it is lost
            for (int i = 1; i < w->bases; i++)
                if (hold[i].owner == keeper && crew != keeper) return false;
        }
        if (keeper >= 0 && crew == w->map && keeper != crew) // those who want their home back come in behind the fortress
            for (int k : w->site[0].link) if (k == site) return true;
        if (w->site[site].kind == K_PLUG) { // the core opens for whoever holds three of the six around it
            int n = 0;
            for (int i = 1; i <= 6; i++) n += hold[i].owner == crew;
            return n >= 3;
        }
        for (int k : w->site[site].link)
            if (hold[k].owner == crew) return true;
        return false;
    }
    int owned(int crew) const {
        int n = 0;
        for (int i = 0; i < w->bases; i++) n += hold[i].owner == crew;
        return n;
    }
    int camp(int crew) const { return w->bases + crew; } // where an army comes in
    float costOf(int kind, int crew, bool mine) const { // a refinery makes everything on wheels and wings cheaper
        bool oil = false;
        for (int i = 0; i < w->bases; i++) oil = oil || (hold[i].owner == crew && w->site[i].kind == K_PUMP);
        return CRAFT[kind].cost * (oil && kind < CRAFTS ? .75f : 1) * (mine && ups[U_CHEAP] ? .75f : 1) * (mine ? 1 - .01f * perk[PK_SUPPLY] : 1) * (mine && kind >= C_GIANT && prestige >= 10 ? .5f : 1);
    }
    signed char given[SITES] = {}; // who holds what when the battle begins, if `dealt`; else everybody what lies next to its camp
    bool dealt = false;
    bool out[CREWS] = {}; // has no map left: takes no part any more
    int keeper = -1;      // on a home map: who holds the fortress when the battle begins
    void deal() {
        for (int i = 0; i < SITES; i++) hold[i] = Hold();
        keeper = MAPDEF[w->map].design != D_HOME ? -1 : dealt && given[0] >= 0 ? given[0] : w->map;
        for (int k = 0; k < 3; k++) hold[camp(k)].owner = k;
        if (dealt) for (int i = 0; i < w->bases; i++) hold[i].owner = given[i];
        else if (MAPDEF[w->map].design == D_HOME) for (int i = 0; i < w->bases; i++) hold[i].owner = w->map;
        else for (int n = 0; n < 3; n++) // three each in turns, the nearest first, the rest belongs to nobody
            for (int k = 0; k < 3; k++) {
                int best = -1;
                for (int i = 0; i < w->bases; i++)
                    if (hold[i].owner < 0 && w->site[i].kind != K_PLUG && (best < 0 || flat(w->site[i].p - w->site[camp(k)].p) < flat(w->site[best].p - w->site[camp(k)].p))) best = i;
                hold[best].owner = k;
            }
        for (int i = 0; i < w->bases; i++) hold[i].store = 2000;
        coreBy = -1, coreT = 0;
        for (size_t b = 0; b < post.size(); b++) post[b] = Post(), post[b].owner = hold[w->beaconSite[b]].owner, post[b].hold = post[b].owner >= 0 ? 1.0f : 0;
        for (int c = 0; c < CREWS; c++) aimAge[c] = planT[c] = 1e9f, rushed[c] = false;
        memset(routeLoss, 0, sizeof routeLoss), memset(front, 0, sizeof front);
        clock = 0, over = 0, winner = -1;
    }
    int many() const { return tmin(8, 1 + per / 750); } // machines and sentries grow slower than the crews, and not for ever: everybody looks through all of them
    World* land() const { return const_cast<World*>(w); } // for what changes the world: trees that fall, walls that go up. Never while many helpers look at it
    int levelled() const {
        int n = 0;
        while (n < GROUPS && rankOf(xp) >= GROUPLEVEL[n]) n++;
        return n;
    }
    int hpMax(const Fighter& q) const { return (int)(100 * ARMY[q.crew].hp + .5f); }
    float pk(int k) const { return 1 + .01f * perk[k]; } // what your prestiges gave you, one in a hundred each
#include "giants.inl"
#include "supply.inl"
#include "works.inl"
#include "ragdoll.inl"
    void start(const World& world, u32 seed, int per_, int crew) { // crew: yours, or -1 to only watch
        w = &world, r = seed | 1, per = per_, wars++;
        for (Crowd& c : crowd) c.first.clear(), c.b.clear(); // they point at people of the last war
        for (Made& q : made) for (int b : q.box) land()->fell(b);
        made.clear(), screen.clear(), sensor.clear(), stain.clear(), bits.clear(), stuff = 100, struck = false, turnT = 0, turning[0] = 0, stealAt = -1, stealT = 0, power2 = active2 = 0;
        for (Cmd& q : cmd) q = Cmd();
        for (int& n : giantUsed) n = 0;
        for (float& n : fund) n = 0;
        for (int& n : gunKills) n = 0;
        memset(got, 0, sizeof got), rideAt.clear(), truckT[0] = 5, truckT[1] = 8, truckT[2] = 11;
        f.assign((size_t)per * CREWS, Fighter()), m.assign(48 * many(), Machine()), s.assign(64 * many(), Sentry());
        shot.clear(), puff.clear(), flare.clear(), cue.clear(), feed.clear(), news.clear(), pop.clear(), trail.clear(), mark.clear(), nade.clear(), sup.clear(), drop.clear(), cloud.clear(), trap.clear(), doll.clear();
        lockOn = -1, lockT = blind = 0, toss = range ? toss : 0, ammoType = AM_PLAIN, burns.clear();
        streak = bestStreak = chain = order = 0, chainT = scan = callWait = 0, alert = -1, alertT = 200;
        for (int& t : tally) t = 0;
        for (int& n : wins) n = 0;
        for (int c = 0; c < CREWS; c++) shellT[c] = 30 + 15.0f * c;
        hitMark = killMark = headMark = hurt = shake = kickP = kickY = press = since = 0, sinceShot = 9, burst = 0, load = false;
        post.assign(world.beacon.size(), Post());
        hunted.assign(f.size(), 0);
        deal();
        me = -1;
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            q.crew = (int)i / per, q.squad = (int)(i % per) * SQUADS / per, q.name = (int)(hash2((int)i, 3, seed) % (4096 * 24)), q.dice = hash2((int)i, 7, seed) | 1;
            q.skill = R(.15f, .95f), q.think = R() * .4f, q.wait = R(0, 9);
        }
        if (crew >= 0) {
            me = crew * per, f[me].person = true, f[me].wait = 0;
            for (int k = 1; k <= MATES && k < per; k++) f[me + k].skill = .8f, f[me + k].squad = 0;
            for (int k = MATES + 1; k <= 25 && k < per; k++) f[me + k].skill = prestige >= 7 ? .95f : tmax(f[me + k].skill, .45f + .05f * prestige); // smarter with every prestige
            command_ = tmax(command_, levelled());
        }
        respawn = 0, ready = 0;
        sky = day::at(dayClock, w->map, w->site[0].p.y, 0, weather);
        if (range) { // only the targets
            findRange();
            for (float& t : shellT) t = 1e9f;
            for (size_t i = 0; i < f.size(); i++)
                if ((int)i != me) spawnBot((int)i);
            return;
        }
        for (int i = 0; i < 40; i++) command(DT * 60);
        for (size_t i = 0; i < f.size(); i++)
            if ((int)i != me) spawnBot((int)i);
        gang().run((int)f.size(), 32, [&](int i) { // the war was already going when you arrived
            Fighter& q = f[i];
            if (i == me || !q.alive || q.ride >= 0) return;
            Roll own(q.dice);
            if (R() > .7f || q.mate) return;
            vec3 p = q.p;
            int n = (int)R(5, 300);
            for (int k = 0; k < n && flat(p - world.beacon[q.goal]) > 70; k++) {
                if (q.via && flat(p - world.target[viaWay(q)]) < 45) q.via = 0;
                p = world.toward(p, q.via ? viaWay(q) : q.goal, 3);
            }
            p += V(R(-1.4f, 1.4f), 0, R(-1.4f, 1.4f));
            p.y = world.heightAt(p.x, p.z);
            q.p = q.old = p;
        });
    }
    // ---- the testing range
    vec3 rangeSpot(float far_, float side) const {
        const vec3 fw = aimDir(rangeYaw, 0), rt = V(-fw.z, 0, fw.x);
        vec3 p = rangeAt + fw * far_ + rt * side;
        p.y = w->heightAt(p.x, p.z);
        return p;
    }
    void findRange() { // the flattest 200 m of the basin with nothing in the way and no base near
        if (rangeFound) return;
        rangeFound = true;
        float best = 1e9f;
        vec3 at = V(0, w->heightAt(0, 0), 0);
        float yaw = 0;
        for (float x = -2240; x <= 2240; x += 56)
            for (float z = -2240; z <= 2240; z += 56) {
                const float y = w->heightAt(x, z);
                bool no = w->solidAt(x, z, 4);
                for (int i = 0; i < w->sites && !no; i++) no = flat(V(x, 0, z) - w->site[i].p) < 190;
                if (no) continue;
                for (int k = 0; k < 12; k++) {
                    rangeAt = V(x, y, z), rangeYaw = k * PI / 6;
                    float off = 0;
                    for (float d = -5; d <= 215 && off < best; d += 10)
                        for (float s = -14; s <= 14; s += 14) {
                            off = tmax(off, fabsf(rangeSpot(d, s).y - y));
                        }
                    if (off >= best) continue;
                    const vec3 e = rangeAt + V(0, 1.5f, 0);
                    bool open = true;
                    for (int s = 0; s < STANDS && open; s++)
                        for (int j = -1; j <= 1 && open; j++) {
                            const vec3 p = rangeSpot(STAND[s].far_, STAND[s].side + j * STAND[s].run);
                            open = !w->solidAt(p.x, p.z, .8f) && w->clear(e, p + V(0, .6f, 0));
                        }
                    if (open) best = off, at = rangeAt, yaw = rangeYaw;
                }
            }
        rangeAt = at, rangeYaw = yaw;
        LOG("range: at %.0f, %.0f, facing %.0f degrees, %.1f m from level", at.x, at.z, yaw * 180 / PI, best);
    }
    int rangeFoe() const { return (f[me].crew + 1) % CREWS; }
    void spawnTarget(int i) {
        Fighter& q = f[i];
        const int k = i - rangeFoe() * per;
        if (peace) { q.wait = 1e9f; return; }
        if (i == me + 1) { // one of yours, hurt: for what heals
            q.mate = false, rise(i, rangeSpot(13, 10), rangeYaw + PI, J_MEDIC), q.hp = 35, q.shield = 0, q.goal = 0, q.wander = 0;
            return;
        }
        if (k < 0 || k >= STANDS) { q.wait = 1e9f; return; }
        q.primary = 1, q.goal = 0;
        rise(i, rangeSpot(STAND[k].far_, STAND[k].side), rangeYaw + PI, J_JUMP);
        q.goal = 0, q.wander = 0;
    }
    void target(int i) { // stands at its place or walks to and fro, and shoots at you if that is switched on
        Fighter& q = f[i];
        if (q.crew != rangeFoe()) { // the hurt one stands still, and is never well for long
            q.c = Ctl(), q.c.yaw = rangeYaw + PI, q.shield = 0, q.calm = 0;
            if (q.hp > 99 && (q.wander += DT) > 3) q.hp = 35, q.wander = 0;
            return;
        }
        const Stand& S = STAND[i - rangeFoe() * per];
        const vec3 fw = aimDir(rangeYaw, 0), rt = V(-fw.z, 0, fw.x), rel = q.p - rangeAt;
        const float side = dot(rel, rt) - S.side;
        vec3 want = fw * clampf(S.far_ - dot(rel, fw), -1, 1);
        if (S.run > 0) {
            if (q.wander == 0 || side > S.run || side < -S.run) q.wander = side > 0 ? -1.0f : 1.0f;
            want += rt * q.wander;
        } else want += rt * clampf(-side, -1, 1);
        if (S.run <= 0 && len(want) < .35f) want = V(0, 0, 0);
        const vec3 to = eye(f[me]) - V(0, .35f, 0) - eye(q);
        q.c = Ctl();
        q.c.yaw = aimYaw(to), q.c.pitch = asinf(clampf(to.y / tmax(len(to), .1f), -1, 1));
        const vec3 a = aimDir(q.c.yaw, 0);
        q.c.fwd = dot(want, a), q.c.side = dot(want, V(-a.z, 0, a.x));
        q.c.crouch = S.low && (tick / 120 & 1);
        if (rangeShoot && S.armed && f[me].alive && since > 2 && !smoked(eye(q), eye(f[me]))) {
            q.c.yaw += Gs() * .045f, q.c.pitch += Gs() * .045f;
            q.c.fire = (tick + i * 47) % 210 < 20;
        }
    }
    const char* nameOf(int i) const { return i < 0 ? "" : i == me ? "You" : nameFrom(f[i].name); }
    static const char* nameFrom(int n) {
        static const char* const A[64] = { "Bram", "Odile", "Marcus", "Dario", "Maud", "Owen", "Elena", "Victor", "Ines", "Garrick", "Nadia", "Dov", "Lotte", "Felix", "Mirek", "Carla", "Oskar", "Nell", "Hugo", "Bastian", "Ruth", "Simon", "Ilka", "Anton", "Teodor", "Greer", "Anselm", "Paul", "Vesna", "Corwin", "Diane", "Adam", "Juno", "Karl", "Sabine", "Roman", "Etta", "Lorne", "Isaac", "Marguerite", "Leon", "Irina", "Kasper", "Bea", "Tomas", "Laura", "Iver", "Helen", "Silas", "Petra", "Grant", "Noor", "Emeric", "Dora", "Stefan", "Hilde", "Clement", "Rasmus", "Thea", "Conrad", "Olwen", "Jory", "Amira", "Knut" };
        static const char* const B[64] = { "Salter", "Palmer", "Underhill", "Kranz", "Orlov", "Draper", "Holloway", "Novak", "Barnes", "Cole", "Farrow", "Grubb", "Lang", "Spindler", "Mercer", "Tarr", "Weir", "Sanders", "Shaw", "Buckley", "Ellis", "Harrow", "Keller", "Lowe", "Meyer", "Nettles", "Planck", "Quinn", "Rudd", "Silva", "Talbot", "Ursin", "Vane", "Wick", "Bellamy", "Corbin", "Drake", "Emmerich", "Flint", "Gallo", "Hatcher", "Ingram", "Jensen", "Keane", "Lindqvist", "Marlow", "Nagel", "Okafor", "Pritchard", "Rivera", "Sloane", "Thorne", "Vetter", "Whelan", "Yates", "Amari", "Brandt", "Clay", "Dunn", "Fenwick", "Gaskell", "Hempel", "Ironside", "Joyce" };
        static char s[4][40];
        static int k = 0;
        k = (k + 1) & 3;
        const int mid = n >> 12; // thousands of people: most need a letter in the middle
        if (mid) snprintf(s[k], sizeof s[k], "%s %c. %s", A[n & 63], 'A' + mid, B[n >> 6 & 63]);
        else snprintf(s[k], sizeof s[k], "%s %s", A[n & 63], B[n >> 6 & 63]);
        return s[k];
    }
    int gunOf(const Fighter& q, int slot) const {
        if (slot == 0 && q.held >= 0) return q.held;
        if (slot == 0 && range && q.person && rangeGun >= 0) return rangeGun;
        if (q.person && !range && slot != SL_TOOL && kit[slot] >= 0 && (slot || GUN[kit[0]].kind % KD_TUBED == q.job)) return kit[slot];
        if (slot == 0 && range && !q.person) { // the targets hold something else each, to be picked up
            static const int HAS[8] = { KD_ASSAULT, KD_BURST, KD_SMG, KD_CARBINE, KD_MACHINE, KD_MARKSMAN, KD_SHOTGUN, KD_SILENT };
            return G_KIT0 + HAS[(&q - f.data()) % 8] * 3 + q.crew;
        }
        static const int OWN[3] = { KD_CARBINE, KD_SMG, KD_MARKSMAN };
        const int kind = slot == SL_CLASS ? q.second && !q.person ? KD_TUBED + q.job : q.job : slot == SL_GUN ? OWN[q.primary % 3] : slot == SL_PISTOL ? KD_LIGHT : slot == SL_TUBE ? KD_ROCKET : -1;
        return kind < 0 ? G_TOOL : G_KIT0 + kind * 3 + q.crew;
    }
    bool has(const Fighter& q, int slot) const { // is there anything in this slot?
        if (slot == SL_TOOL) return hasTool(q.job);
        if (slot == SL_TUBE) return q.gad == GD_ROCKET || q.gad2 == GD_ROCKET;
        if (range && q.person && slot == SL_GUN) return false;
        return slot >= 0 && slot < SLOTS;
    }
    int beltOfC(const Fighter& q, int what) const { return q.gad == what ? q.nades : q.gad2 == what ? q.nades2 : 0; }
    int& beltOf(Fighter& q, int what) const { return q.gad == what ? q.nades : q.nades2; }
    float magOf(const Fighter& q, int slot) const {
        const int gun = gunOf(q, slot);
        return q.person ? myMag(gun, q.held == gun ? 0 : lvl[gun][T_MAG]) : GUN[gun].mag;
    }
    float myMag(int gun, int level) const { // always rounded up
        const float n = GUN[gun].mag;
        return n > 1 ? ceilf(n * (ups[U_MAG] ? 1.25f : 1) * tuned(T_MAG, level) - .01f) : n;
    }
    float tune(const Fighter& q, int gun, int t) const { return q.person && q.held != gun ? tuned(t, lvl[gun][t]) : 1; } // a gun from the ground is as its owner had it
    float reloadOf(const Fighter& q, int gun) const { return GUN[gun].reload * (q.person && ups[U_HANDS] ? .75f : 1) / (q.person ? pk(PK_RELOAD) : 1) / (q.job == J_RIFLE && q.active > 0 ? 1.5f : 1) * tune(q, gun, T_RELOAD) * own(q, F_RELOAD); }
    float own(const Fighter& q, int k) const { return q.person ? feel[k] : 1; } // for what the feel multiplies
    float spreadOf(const Fighter& q, int gun, bool aims) const { // degrees
        const Gun& g = GUN[gun];
        const float move = q.pace > 2 ? .45f : 0, air = q.ground || g.trait & TR_TWIN ? 0 : .8f;
        const float sp = aims ? g.aim * (q.person && q.bloom < .05f && g.pellets < 2 ? .5f : 1) + (move + air) * .35f + q.bloom * .35f : g.hip * (1 - .3f * q.crouch) + move + air + q.bloom;
        const float loose = g.trait & TR_STEADY && q.rest <= 0 && q.crouch < .8f ? aims ? 2.2f : 4.0f : 0; // too heavy to hold still
        return (sp + loose) * (q.rest > 0 ? .6f : 1) * (barrelOf(q) == 1 + A_LONG ? .7f : 1) * tune(q, gun, T_SPREAD) * (aims ? g.pellets > 1 ? 1 : own(q, F_LUCK) : own(q, F_HIP)); // a shotgun's pellets never all go through one hole
    }
    static bool takesParts(int gun) { return is(gun, TR_PARTS); }
    bool glass(const Fighter& q) const { return is(gunOf(q, q.slot), TR_SCOPED) || scoped(q); } // you look through a scope, not over the gun
    bool scoped(const Fighter& q) const { return q.person && sight == 1 && q.slot <= SL_GUN && takesParts(gunOf(q, q.slot)); }
    int barrelOf(const Fighter& q) const { return q.person && q.slot <= SL_GUN && (takesParts(gunOf(q, q.slot)) || is(gunOf(q, q.slot), TR_SCOPED)) ? barrel : 0; } // 0, or 1 + which part
    float zoomOf(const Fighter& q) const { return scoped(q) ? 2.5f : GUN[gunOf(q, q.slot)].zoom; }
    float maxShield(const Fighter& q) const { return 60 * (q.person ? pk(PK_SHIELD) : 1) + (q.person && ups[U_SKIN] ? 20.0f : 0); }
    int groupOf(int i) const { // which of your groups somebody belongs to: 0 your fireteam .. 3 the rest of your army, -1 none that listens
        if (me < 0 || command_ <= 0 || i <= me || i >= (f[me].crew + 1) * per) return -1;
        for (int g = 0; g < command_; g++)
            if (i - me <= GROUPSIZE[g]) return g;
        return -1;
    }
    void give(int g, int kind) { // an order of yours, about what you look at
        if (g >= command_) { tell(S_NO, .5f), announce(f[me].crew, "%s: FROM RANK %d ON", GROUPNAME[g], GROUPLEVEL[g]); return; }
        const int crew = f[me].crew;
        Cmd& q = cmd[g];
        q = Cmd(), q.kind = kind, q.at = pointed(900);
        if (kind == OR_TAKE || kind == OR_HOLD) { // the base you look at most nearly, that can be taken or is yours
            const vec3 d = aimDir(f[me].yaw, 0);
            float best = -1e9f;
            for (int i = 0; i < w->bases; i++) {
                if ((kind == OR_HOLD) != (hold[i].owner == crew) || (kind == OR_TAKE && !reach(crew, i))) continue;
                const vec3 to = w->site[i].p - f[me].p;
                const float v = flat(to) < 130 ? 3 : dot(norm(V(to.x, 0, to.z)), d) - flat(to) / 4000;
                if (v > best) best = v, q.site = i;
            }
            if (q.site < 0) { q.kind = -1, tell(S_NO, .5f), announce(crew, "NO BASE THERE FOR THAT"); return; }
            if (g == 3) aim_[crew][kind == OR_TAKE ? 0 : 2] = q.site, aimAge[crew] = 0;
        }
        if (kind == OR_FOLLOW) q.kind = -1;
        order = g == 0 ? (kind == OR_FOLLOW || kind == OR_RIDE ? 0 : 1) : order;
        if (g == 0) orderAt = q.site >= 0 ? w->site[q.site].p : q.at;
        if (kind == OR_RIDE) callRide();
        tell(S_TICK, .8f), tell(S_BEACON, .25f, 1.6f);
        if (q.site >= 0) announce(crew, "%s: %s %s", GROUPNAME[g], kind == OR_TAKE ? "TAKE" : "HOLD", w->site[q.site].name);
        else announce(crew, "%s: %s", GROUPNAME[g], ORDERNAME[kind]);
        for (int k = 1; k < tmin(per, tmin(GROUPSIZE[g], 2000) + 1) && me + k < (crew + 1) * per; k++)
            if (groupOf(me + k) == g) f[me + k].markAge = 0, f[me + k].lost = 0, f[me + k].goal = -1;
    }
    void order_(int g) { // the short key: your fireteam goes where you look, or comes back to you
        give(g, order && g == 0 ? OR_FOLLOW : OR_GO);
    }
    void workedOut(int g) {
        if (me < 0) return;
        earn(me, (float)GROUPPAY[g], "ORDER WORKED OUT"), tally_(N_ORDER), cmd[g] = Cmd();
        if (g == 0) order = 0;
    }
    void rise(int i, vec3 p, float yaw, int job) {
        Fighter& q = f[i];
        q.alive = true, q.p = q.old = p, q.v = V(0, 0, 0), q.yaw = q.oldYaw = yaw, q.pitch = 0, q.job = job, q.hp = (float)hpMax(q), q.shield = maxShield(q), q.ride = -1, q.slot = 0, q.chair = 0, q.errand = 0, q.gone_ = 0, q.shown = 0, q.push = V(0, 0, 0);
        q.safe = range || !war() ? 0 : 3.0f;
        q.calm = 9, q.cool = .4f, q.reload = 0, q.power = 0, q.active = 0, q.fuel = 1, q.body = 0, q.revive = 0, q.bloom = 0, q.flash = 0, q.foe = q.foeCraft = q.friend_ = -1, q.stuck = 0, q.goal = -1, q.via = q.route = 0, q.markAge = 0, q.fall = 0, q.wedged = q.bail = q.jammed = false, q.killer = -1, q.swap = .3f, q.mine = q.knife = q.lost = 0, q.salvo = 0, q.held = -1, q.stun = q.tube = q.rest = 0;
        if (q.person && !range) q.gad = gad[0], q.gad2 = prestige >= 1 ? gad[1] : -1;
        else if (!q.person) q.gad = job == J_HEAVY || job == J_CREWMAN || (q.name & 7) == 0 ? GD_ROCKET : GD_FRAG, q.gad2 = -1;
        q.nades = GADGET[q.gad].many + (q.person && ups[U_POCKETS] && q.gad <= GD_ROCKET ? 2 : 0), q.nades2 = q.gad2 >= 0 ? GADGET[q.gad2].many : 0, q.back = q.back2 = 0;
        if (range && q.person) q.nades = 2;
        for (int k = 0; k < SLOTS; k++) q.ammo[k] = k == SL_TOOL ? 0 : magOf(q, k);
        if (!q.person && (job == J_JUMP || job == J_CREWMAN)) q.slot = SL_GUN;
        if (i == me) {
            calmDown(), lastAt = p;
            tell(S_SPAWN), hurt = 0, since = 0, load = false, leapT = eyeT = press = 0, airT = 9, leapt = false,streak = chain = 0, order = 0;
            for (int k = 1; k <= MATES && k < per && command_ > 0; k++) // a fresh start together
                if (f[me + k].mate = !range, f[me + k].alive && f[me + k].ride < 0 && flat(f[me + k].p - p) > 30) f[me + k].alive = false, f[me + k].body = 0, f[me + k].wait = 0;
                else if (!f[me + k].alive) f[me + k].wait = 0;
        }
    }
    int buildAt(int kind, int crew, int site, vec3 near_, bool yours = false) { // a machine on a free pad
        const Site& st = w->site[site];
        int slot = -1;
        for (size_t i = 0; i < m.size(); i++)
            if (!m[i].alive) { slot = (int)i; break; }
        if (slot < 0) return -1;
        float best = 1e9f;
        vec3 at = st.p;
        for (vec3 p : st.pad) {
            bool busy = false;
            for (const Machine& o : m) busy = busy || (o.alive && flat(o.p - p) < 6.5f);
            if (!busy && flat(p - near_) < best) best = flat(p - near_), at = p;
        }
        if (best > 1e8f && yours) // never turned away because bots are parked there: next to the pad will do
            for (vec3 c : st.pad)
                for (int k = 0; k < 24; k++) {
                    const float a = k % 12 * PI / 6, d = k < 12 ? 10.0f : 18.0f;
                    vec3 p = c + V(sinf(a) * d, 0, cosf(a) * d);
                    p.y = w->heightAt(p.x, p.z);
                    bool busy = fabsf(p.y - c.y) > 2 || w->normalAt(p.x, p.z).y < .9f || w->solidAt(p.x, p.z, 3.4f);
                    for (const Machine& o : m) busy = busy || (o.alive && flat(o.p - p) < 6.5f);
                    if (!busy && flat(p - near_) < best) best = flat(p - near_), at = p;
                }
        if (best > 1e8f) return -1;
        Machine& o = m[slot];
        o = Machine();
        o.alive = true, o.kind = kind, o.crew = o.make = crew, o.p = at + V(0, isAir(kind) ? CRAFT[kind].half.y + .4f : .1f, 0), o.old = o.p;
        if (yours) o.owner = me, memcpy(o.lvl, vlvl[kind], sizeof o.lvl), o.skin = vskin[crew][kind];
        o.hp = hpOf(o), o.from = site, o.ammo = 12;
        if (isGiant(kind)) fit(o), o.aim = o.beam = o.p + V(0, 0, 90);
        o.yaw = o.oldYaw = o.tyaw = aimYaw(at - st.p);
        return slot;
    }
    int countCraft(int crew, int kind) const {
        int n = 0;
        for (const Machine& o : m) n += o.alive && o.crew == crew && o.kind == kind;
        return n;
    }
    void board(int i, int k) {
        f[i].ride = k, f[i].chair = 0, m[k].driver = i, m[k].empty = 0;
        if (i == me) m[k].run = 0, m[k].leaveT = 0; // at your wheel it has no errand of its own any more
        f[i].yaw = m[k].tyaw = m[k].yaw;
        f[i].v = V(0, 0, 0);
    }
    int freeSeat(const Machine& o) const { // 0 the wheel, then the others; -1 none
        if (o.driver < 0) return 0;
        for (int c = 1; c < seatsOf(o); c++) if (o.seat[c] < 0) return c;
        return -1;
    }
    bool sit(int i, int k, int chair) { // not at the wheel
        if (chair <= 0) { board(i, k); return true; }
        if (chair >= SEATS || m[k].seat[chair] >= 0) return false;
        f[i].ride = k, f[i].chair = chair, m[k].seat[chair] = i, f[i].v = V(0, 0, 0), m[k].empty = 0;
        f[i].yaw = m[k].yaw;
        return true;
    }
    void unseat(int i) {
        Fighter& q = f[i];
        if (q.ride < 0) return;
        Machine& o = m[q.ride];
        if (o.driver == i) o.driver = -1;
        for (int& s_ : o.seat) if (s_ == i) s_ = -1;
        q.ride = -1, q.chair = 0, q.via = q.route = 0;
    }
    int seatsOf(const Machine& o) const { return o.kind == C_TRUCK && o.back_ == BK_SUPPLY ? 2 : o.kind == C_TRUCK && o.back_ == BK_FLAK ? 3 : CRAFT[o.kind].seats; }
    float upg(const Machine& o, int part) const { return 1 + VPART[part].step * o.lvl[part]; }
    float hpOf(const Machine& o) const { return CRAFT[o.kind].hp * (o.kind < CRAFTS ? ARMY[o.make].hp : 1) * upg(o, V_ARMOR) * (o.owner == me && me >= 0 ? pk(PK_ARMOR) : 1); }
    void leave(int i) {
        Fighter& q = f[i];
        if (q.ride < 0) return;
        Machine& o = m[q.ride];
        q.p = o.p + V(0, CRAFT[o.kind].mid * 2, 0); // hemmed in on all sides: onto the roof
        for (int k = 0; k < 8; k++) { // left, right, then whichever way is open
            static const float TURN[8] = { 0, PI, PI / 2, -PI / 2, PI / 4, -PI / 4, PI * .75f, -PI * .75f };
            const float a = o.yaw - PI / 2 + TURN[k];
            vec3 p = o.p + V(sinf(a), 0, cosf(a)) * (edge(o, a) + .8f + (q.chair & 3) * .8f);
            p.y = tmax(isAir(o.kind) ? o.p.y - 1 : o.p.y, w->heightAt(p.x, p.z));
            vec3 was = p;
            if (!w->clear(o.p + V(0, 1.6f, 0), p + V(0, 1.6f, 0)) || w->shove(was, .36f, 1.8f)) continue;
            q.p = p;
            break;
        }
        q.old = q.p, q.v = isAir(o.kind) ? o.v * .5f : o.v, q.ground = false;
        unseat(i);
    }
    static bool opensRamp(int kind) { return kind == C_APC || kind == C_GIANT + 1 || kind == C_GIANT + 3 || kind == C_GIANT + 6; } // people can deploy at these
    bool spawnsAt(int crew, int site) const { return hold[site].owner == crew && hold[site].cut < 1; }
    int nearestSpawn(int crew, vec3 to, vec3& p, float& yaw) { // the closest own ground: a base with its lights on, or something parked that lets people out
        float best = 1e9f;
        int at = camp(crew);
        for (int i = 0; i < w->sites; i++)
            if (spawnsAt(crew, i) && flat(w->site[i].p - to) < best) best = flat(w->site[i].p - to), at = i;
        p = spawnSpot(at, crew);
        yaw = aimYaw(w->site[at].p - p);
        for (const Machine& o : m)
            if (o.alive && o.crew == crew && opensRamp(o.kind) && o.parked && flat(o.p - to) + 25 < best) {
                vec3 s;
                if (!beside(o, s)) continue;
                best = flat(o.p - to), p = s, yaw = aimYaw(to - p), at = -1;
            }
        return at;
    }
    vec3 spawnSpot(int site, int crew) { // of its places the one with the fewest enemies near
        const std::vector<vec3>& sp = w->site[site].spawn;
        vec3 best = sp[(size_t)(R() * sp.size()) % sp.size()];
        float b = 1e9f;
        for (int k = 0; k < 4; k++) {
            const vec3 p = sp[(size_t)(R() * sp.size()) % sp.size()];
            float v = R() * .5f;
            for (int c = 0; c < CREWS && !crowd[0].first.empty(); c++)
                if (c != crew) eachOf(c, p, 25, [&](const Body& e) { v += f[e.k].alive && len(e.p - p) < 25 ? 1 : 0; });
            if (v < b) b = v, best = p;
        }
        return best;
    }
    bool beside(const Machine& o, vec3& p) { // a free spot to appear at next to a parked carrier, never in a wall or down a cliff
        const float from = R() * 2 * PI;
        if (o.kind == C_GIANT + 6) { p = o.p + V(sinf(from) * 9, -7, cosf(from) * 9); return true; } // out of the hangar, and down
        for (int k = 0; k < 12; k++) {
            const float a = from + k * 2.4f;
            const float out = isGiant(o.kind) ? tmax(CRAFT[o.kind].rad, edge(o, a)) + 3 : tmax(5.0f, edge(o, a) + 1);
            vec3 t = o.p + V(sinf(a) * out, 0, cosf(a) * out);
            t.y = w->floorAt(t + V(0, 1, 0), .4f);
            vec3 was = t;
            if (isAir(o.kind) && fabsf(w->normalAt(t.x, t.z).y) > .8f && !w->shove(was, .5f, 1.8f)) { p = t; return true; }
            if (fabsf(t.y - o.p.y) > (isGiant(o.kind) ? 5 : 2.5f) || w->shove(was, .5f, 1.8f) || !w->clear(o.p + V(0, 2.2f, 0), t + V(0, 1.4f, 0))) continue;
            p = t;
            return true;
        }
        return false;
    }
    int goalFor(Fighter& q) {
        int site = front[q.crew][q.squad];
        const int g = groupOf((int)(&q - f.data()));
        if (g >= 0 && g < 3) { // you have said where
            const Cmd& o = cmd[g];
            if ((o.kind == OR_TAKE || o.kind == OR_HOLD) && o.site >= 0) site = o.site;
            if (o.kind == OR_GUARD) { for (int i = 0; i < w->bases; i++) if (hold[i].owner == q.crew && (hold[site].owner != q.crew || hold[i].store < hold[site].store)) site = i; }
            if (o.kind == OR_GO) { for (int i = 0; i < w->bases; i++) if (flat(w->site[i].p - o.at) < flat(w->site[site].p - o.at)) site = i; }
        }
        q.errand = !q.mate && w->site[site].lit && hold[site].owner >= 0 && ((hold[site].owner != q.crew && hold[site].cut < 1 && R() < (q.job == J_SABO ? .5f : .10f)) || (hold[site].owner == q.crew && (hold[site].cut > 0 || hold[site].work > 0) && R() < (q.job == J_ENGI ? .6f : .12f))) ? 1 : 0;
        const Site& st = w->site[site];
        if (!st.beacons) return 0;
        int b = st.beacon0 + (int)(R() * st.beacons) % st.beacons;
        for (int k = 0; k < 2; k++) // rather one that is not theirs yet
            if (post[b].owner == q.crew && post[b].hold >= 1) b = st.beacon0 + (int)(R() * st.beacons) % st.beacons;
        return b;
    }
    int viaWay(const Fighter& q) const { return w->flankWay(w->beaconSite[q.goal], q.via - 1); }
    // which way into the base: 25 who start at the same place choose the same one, and the next 25 another
    void wayIn(int i) {
        Fighter& q = f[i];
        q.via = q.route = 0;
        if (q.mate || q.goal < 0 || tutor >= 0) return;
        const int s_ = w->beaconSite[q.goal], g = i % per / 25;
        const vec3 c = w->site[s_].p;
        const float d = flat(q.p - c);
        if (s_ >= w->bases || hold[s_].owner == q.crew || d < 450) return;
        float best = routeWorth[q.crew][s_][0] * (.35f + .65f * (hash2(g * 8, s_, 77 + q.crew) % 1000) / 1000.0f);
        for (int k = 0; k < World::FLANKS; k++) {
            if (!w->flankOk[(size_t)s_ * World::FLANKS + k]) continue;
            const int b = w->flankWay(s_, k);
            const float far_ = (flat(q.p - w->target[b]) + 340) / d; // how much longer than straight in
            if (far_ > 1.6f || w->way[b][(size_t)World::navAt(q.p.z) * World::NAV + World::navAt(q.p.x)] == 255) continue;
            const float v = routeWorth[q.crew][s_][k + 1] / far_ * (.35f + .65f * (hash2(g * 8 + k + 1, s_, 77 + q.crew) % 1000) / 1000.0f);
            if (v > best) best = v, q.via = q.route = k + 1;
        }
    }
    void routes() { // once a second: the more already take a way, and the more fell on it, the less the next ones like it
        static int on[CREWS][SITES][ROUTES], all[CREWS][SITES];
        memset(on, 0, sizeof on), memset(all, 0, sizeof all);
        for (const Fighter& q : f)
            if (q.alive && q.goal >= 0 && q.ride < 0) { const int s_ = w->beaconSite[q.goal]; on[q.crew][s_][q.route]++, all[q.crew][s_]++; }
        for (int c = 0; c < CREWS; c++)
            for (int s_ = 0; s_ < SITES; s_++)
                for (int k = 0; k < ROUTES; k++) {
                    float& l = routeLoss[c][s_][k];
                    l *= .985f;
                    routeWorth[c][s_][k] = 1 / (1 + 7.0f * on[c][s_][k] / (20.0f + all[c][s_])) / (1 + 1.5f * l / (10.0f + on[c][s_][k]));
                }
    }
    // your fireteam: where each belongs, and a quiet way to bring somebody there who is dead or far behind
    vec3 teamAt(int i) const {
        static const P2 PLACE[MATES] = { { -3.4f, -2.4f }, { 3.4f, -2.4f }, { -6.4f, -4.6f }, { 6.4f, -4.6f }, { .2f, -6.4f } };
        const P2 o = PLACE[(i - me - 1) % MATES];
        if (order == 1) return orderAt + V(o.x * 1.1f, 0, o.y + 4.5f);
        const vec3 fw = aimDir(f[me].yaw, 0), rt = V(-fw.z, 0, fw.x);
        return f[me].p + rt * o.x + fw * o.y;
    }
    bool behindYou(vec3& p) { // a spot at your back where nobody saw anything happen
        const Fighter& a = f[me];
        const vec3 fw = aimDir(a.yaw, 0), rt = V(-fw.z, 0, fw.x);
        for (int k = 0; k < 6; k++) {
            vec3 t = a.p - fw * R(11, 24) + rt * R(-9, 9);
            t.y = w->floorAt(t + V(0, 2, 0), .36f);
            if (fabsf(t.y - a.p.y) > 5 || w->shut[(size_t)World::navAt(t.z) * World::NAV + World::navAt(t.x)] || w->solidAt(t.x, t.z, .5f)) continue;
            p = t;
            return true;
        }
        return false;
    }
    void spawnMate(int i) {
        static const int USUAL[MATES] = { J_MEDIC, J_HEAVY, J_ENGI, J_JUMP, J_RIFLE };
        Fighter& q = f[i];
        const Fighter& a = f[me];
        vec3 p;
        q.wait = .7f;
        if (a.alive && a.ride >= 0 && a.chair == 0 && prestige >= 2 && m[a.ride].riders() < seatsOf(m[a.ride])) { // your command vehicle: they start in its seats
            rise(i, m[a.ride].p, a.yaw, prestige >= 3 ? mateJob[(i - me - 1) % MATES] : USUAL[(i - me - 1) % MATES]), q.goal = goalFor(q), sit(i, a.ride, freeSeat(m[a.ride]));
            return;
        }
        if (!a.alive || a.ride >= 0 || !a.ground) return; // they wait for you
        if (since < 3) { // you just arrived, and they with you
            p = a.p + V(R(-8, 8), 0, R(-8, 8)), p.y = w->floorAt(p + V(0, .5f, 0), .36f);
            if (flat(p - a.p) < 2.6f || dot(p - a.p, aimDir(a.yaw, 0)) > .5f || fabsf(p.y - a.p.y) > .7f || w->solidAt(p.x, p.z, .5f) || !w->lane(a.p, p)) { q.wait = .1f; return; }
        } else if (!behindYou(p)) return;
        const int job = prestige >= 3 ? mateJob[(i - me - 1) % MATES] : USUAL[(i - me - 1) % MATES];
        q.primary = job == J_ENGI ? 1 : 0, q.second = 0;
        rise(i, p, a.yaw, job);
        q.goal = goalFor(q);
    }
    float since = 0; // seconds since you deployed
    void spawnBot(int i) {
        Fighter& q = f[i];
        if (range) { spawnTarget(i); return; }
        if (out[q.crew]) { q.wait = 1e6f; return; }
        q.mate = me >= 0 && command_ > 0 && i > me && i <= me + MATES;
        if (q.mate) { spawnMate(i); return; }
        int b = goalFor(q);
        vec3 p, to = w->beacon[b];
        float yaw, x = R();
        int site = nearestSpawn(q.crew, to, p, yaw);
        static const float SHARE[JOBS] = { .24f, .07f, .10f, .14f, .09f, .12f, .05f, .07f, .05f, .07f };
        int job = 0;
        while (job < JOBS - 1 && (x -= SHARE[job]) > 0) job++;
        const float pr = R();
        q.primary = pr < .5f ? 0 : pr < .8f ? 1 : 2;
        q.second = R() < .12f && job != J_RECON && job != J_MEDIC && job != J_SHIELD && job != J_CREWMAN && job != J_MASON && job != J_SABO;
        for (int k = 0; k < 4; k++) { // nobody appears inside somebody else
            vec3 t = p + V(R(-3, 3), 0, R(-3, 3));
            t.y = w->floorAt(t + V(0, .3f, 0), .36f);
            if (w->solidAt(t.x, t.z, .5f) || fabsf(t.y - p.y) > .6f) continue;
            p = t;
            break;
        }
        rise(i, p, yaw, job);
        q.goal = b, wayIn(i);
        if (site >= 0) transport(i, site, p);
    }
    void command(float dt) { // each crew's own mind: where to push, where to hold
        routes();
        for (int c = 0; c < CREWS; c++) {
            aimAge[c] += dt, planT[c] += dt;
            const bool rush = coreBy >= 0 && coreBy != c; // whoever keeps the core wins: get them out of there
            if (rush != rushed[c]) rushed[c] = rush, aimAge[c] = 1e9f;
            bool bad = hold[aim_[c][0]].owner == c || !reach(c, aim_[c][0]);
            if (!bad && aimAge[c] < 150) continue;
            aimAge[c] = 0;
            float best[2] = { -1e9f, -1e9f };
            int at[2] = { -1, -1 };
            for (int i = 0; i < w->bases; i++) {
                if (hold[i].owner == c || !reach(c, i)) continue;
                float v = R() * 1.6f + hold[i].timer[c] * 2 + (hold[i].owner < 0 ? .5f : 0) + (w->site[i].kind == K_PLUG || w->site[i].kind == K_HOME ? 3.0f : 0) + (me >= 0 && f[me].crew == c && command_ >= GROUPS && cmd[3].kind == OR_TAKE && cmd[3].site == i ? 100.0f : 0) + (hold[i].owner >= 0 ? .16f * (owned(hold[i].owner) - 3) : 0) + (i == aim_[c][0] ? -.5f : 0);
                if (hold[i].owner >= 0 && coreBy < 0 && owned(hold[i].owner) >= WIN - 2) v += 1.2f * (owned(hold[i].owner) - WIN + 3);
                if (rush) v += i == 0 ? 6.0f : i <= 6 && !reach(c, 0) ? 2.5f : 0; // the core itself, or the third base that opens it
                if (v > best[0]) best[1] = best[0], at[1] = at[0], best[0] = v, at[0] = i;
                else if (v > best[1]) best[1] = v, at[1] = i;
            }
            if (at[0] < 0) { // nothing to take: whatever of its own lies nearest to the others
                at[0] = camp(c);
                for (int i = 0; i < w->bases; i++)
                    if (hold[i].owner == c && (at[0] >= w->bases || R() < .3f)) at[0] = i;
            }
            if (at[1] < 0) at[1] = at[0];
            aim_[c][0] = at[0], aim_[c][1] = at[1], planT[c] = 1e9f;
            if (me >= 0 && f[me].crew == c && hold[at[0]].owner != c) announce(c, "ORDERS: TAKE %s", w->site[at[0]].name);
        }
        for (int c = 0; c < CREWS; c++) {
            float best = 0;
            int at = aim_[c][0];
            if (me >= 0 && f[me].crew == c && command_ >= GROUPS && cmd[3].kind == OR_HOLD && cmd[3].site >= 0) best = 40, at = cmd[3].site;
            for (int i = 0; i < w->bases; i++) {
                if (hold[i].owner != c) continue;
                float v = 0;
                for (int e = 0; e < CREWS; e++)
                    if (e != c) v += hold[i].timer[e] * 20 + hold[i].count[e];
                if (v > best + 2) best = v, at = i;
            }
            aim_[c][2] = at;
            // a third push where the orders say, some take the second choice, some hold; the rest keep every other front alive
            int more[SITES], n = 0;
            for (int i = 0; i < w->bases; i++) {
                if (i == aim_[c][0]) continue;
                bool edge = hold[i].owner != c && reach(c, i);
                if (hold[i].owner == c)
                    for (int e = 0; e < CREWS; e++) edge = edge || (e != c && reach(e, i));
                if (edge) more[n++] = i;
            }
            if (tutor >= 0) { for (int q = 0; q < SQUADS; q++) front[c][q] = q < 8 ? aim_[c][0] : q < 13 ? aim_[c][1] : q < 16 || !n ? at : more[q % n]; continue; }
            // Squads go out one by one, each to where one more is worth the most. A base with enough people on the way is worth little to the next squad
            if (planT[c] < 10) continue;
            planT[c] = 0;
            float worth[SITES] = {}, need[SITES] = {};
            int sent[SITES] = {};
            const bool mine = me >= 0 && f[me].crew == c && command_ >= GROUPS;
            for (int i = 0; i < w->bases; i++) {
                int foes = 0;
                float timer = 0;
                bool edge = false;
                for (int e = 0; e < CREWS; e++) if (e != c) foes += hold[i].count[e], timer = tmax(timer, hold[i].timer[e]), edge = edge || reach(e, i);
                if (hold[i].owner == c) {
                    if (!edge && foes < 3) continue;
                    worth[i] = .35f + tmin(1.6f, foes * 12.0f / per) + (timer > 0 ? 1.0f : 0) + (i == 0 && coreBy == c ? 1.8f : 0) + (mine && cmd[3].kind == OR_HOLD && cmd[3].site == i ? 8.0f : 0);
                    need[i] = clampf(1.2f * foes, per * .03f, per * .18f); // a crowd is not answered with a bigger crowd
                } else if (reach(c, i)) {
                    const int has_ = hold[i].owner >= 0 ? owned(hold[i].owner) : 0;
                    worth[i] = 1 + (MAPDEF[w->map].design != D_CORE && MAPDEF[w->map].design != D_HOME && has_ >= WIN - 2 ? .9f * (has_ - WIN + 3) : 0) // somebody is about to win: everyone goes for them
                        + (rushed[c] && i > 0 && i <= 6 && !reach(c, 0) ? 1.6f : 0) + (i == aim_[c][0] ? 1.2f : i == aim_[c][1] ? .5f : 0) + (rushed[c] && i == 0 ? 2.5f : 0) + (mine && cmd[3].kind == OR_TAKE && cmd[3].site == i ? 8.0f : 0);
                    need[i] = clampf(1.3f * foes, per * .08f, per * .18f);
                }
            }
            int open_ = 0;
            for (int i = 0; i < w->bases; i++) open_ += worth[i] > 0;
            const int cap = tmax(8, (SQUADS + open_ - 1) / tmax(1, open_)); // a third of the army at one base is enough, unless you order more or the core is at stake
            const float men = per / (float)SQUADS;
            for (int q = 0; q < SQUADS; q++) {
                int to = at;
                float top = 0;
                for (int i = 0; i < w->bases; i++) {
                    if (worth[i] <= 0 || sent[i] >= (worth[i] > 8 ? SQUADS : i == 0 && coreBy >= 0 ? cap + 4 : cap)) continue;
                    const float v = worth[i] / (1 + 1.2f * sent[i] * men / need[i]) * (front[c][q] == i ? 1.6f : 1); // marching to and fro takes nothing
                    if (v > top) top = v, to = i;
                }
                front[c][q] = to;
                if (to < w->bases) sent[to]++;
            }
        }
    }

    // ---- guns on the ground, and smoke
    void letFall(const Fighter& q) {
        const int gun = gunOf(q, 0);
        if (quiet || !carried(gun) || flat(q.p - ear) > 180) return; // further away nobody would ever come for it
        if (drop.size() >= (range ? 10 : 60)) drop.erase(drop.begin());
        vec3 p = q.p + V(R(-.4f, .4f), .4f, R(-.4f, .4f));
        p.y = w->floorAt(p, .1f) + .035f;
        drop.push_back({ p, R(-PI, PI), 30, q.ammo[0], gun });
    }
    int lying(const Fighter& q) const { // the gun at your feet
        int best = -1;
        float b = 2.2f;
        for (size_t i = 0; i < drop.size(); i++)
            if (len(drop[i].p - q.p) < b) b = len(drop[i].p - q.p), best = (int)i;
        return best;
    }
    void take(int i, int k) { // it takes the place of your first weapon, until you die or its magazines are empty
        Fighter& q = f[i];
        const Drop d = drop[k];
        const int had = q.held;
        const float left = q.ammo[0];
        drop[k] = drop.back(), drop.pop_back();
        if (had >= 0) drop.push_back({ d.p, d.yaw, 30, left, had });
        q.held = d.gun, q.clips = 2, q.slot = 0, q.reload = 0, q.salvo = 0, q.ammo[0] = tmin(d.ammo, GUN[d.gun].mag), q.swap = .34f * weight(d.gun);
        if (i == me) kept[0] = 0, load = false, press = 0, tell(S_SWAP, .8f);
    }
    void shed(Fighter& q) { // back to your own
        q.held = -1, q.ammo[0] = magOf(q, 0), q.swap = .34f * weight(gunOf(q, 0)), q.salvo = 0, q.reload = 0;
        if (q.person) kept[0] = 0, load = false;
    }
    bool smoked(vec3 a, vec3 b) const { // is there smoke between them?
        for (const Cloud& q : cloud) {
            const vec3 d = b - a, c = q.p + V(0, 1.2f, 0);
            if (len(a + d * clampf(dot(c - a, d) / tmax(.01f, dot(d, d)), 0, 1) - c) < 3.2f) return true;
        }
        return false;
    }

    // ---- getting hurt
    float farOf(int by, int gun, vec3 p) const { // how far away whatever got you stood: a sentry is not where its owner is
        if (by < 0 || gun == G_MINE) return 0;
        float b = 1e9f;
        if (gun == G_SENTRY) for (const Sentry& q : s) if (q.owner == by && len(q.p - p) < b) b = len(q.p - p);
        return b < 1e8f ? b : len(f[by].p - p);
    }
    void die(int i, int by, int gun, bool head_) {
        Fighter& q = f[i];
        if (!q.alive) return;
        if (q.ride >= 0) q.p = m[q.ride].p, unseat(i), q.ground = false;
        letFall(q);
        torn(i, by, gun, head_);
        q.alive = false, q.body = gore ? 24.0f : 14.0f, q.wait = range ? 1.6f : R(5, 10), q.deaths++, q.killer = by, q.active = 0, q.revive = 0, q.flash = 0;
        collapse(i, by, head_);
        sound(S_DOWN, q.p + V(0, 1, 0), .7f, R(.9f, 1.1f));
        spark(q.p + V(0, 1.1f, 0), V(0, .6f, 0), .7f, .2f, 1.1f, CREWCOL[q.crew], .5f, 3, 0, 3);
        stat[0]++;
        if (by >= 0 && by != i && f[by].crew != q.crew) {
            if (!q.person && q.goal >= 0) routeLoss[q.crew][w->beaconSite[q.goal]][q.route] += 1; // their commander remembers where
            f[by].kills++;
            earn(by, head_ ? 150.0f : 100.0f, head_ ? "HEAD SHOT" : "KILL");
            if (by == me) {
                killMark = .5f, tell(S_KILL, 1), tally[0]++, streak++, bestStreak = tmax(bestStreak, streak);
                chain = chainT > 0 ? chain + 1 : 1, chainT = 4.5f;
                static const char* const M[4] = { "DOUBLE KILL", "TRIPLE KILL", "QUAD KILL", "RAMPAGE" };
                if (chain > 1) earn(me, tmin(5, chain) * 25.0f, M[tmin(chain, 5) - 2]), tell(S_HEAD, .5f, .8f + .1f * tmin(chain, 6));
                if (streak % 5 == 0) {
                    char s[48];
                    snprintf(s, sizeof s, "%d WITHOUT DYING", streak);
                    earn(me, 20.0f * tmin(streak, 25), s);
                }
                if (gun >= 0) gunKills[gun]++;
                tally_(N_KILL), tally_(N_STREAK, streak);
                if (f[me].ride < 0 && gun >= G_KIT0 && len(q.p - f[me].p) > 100) earn(me, 50, "LONG SHOT"), tally_(N_FAR);
                if (gun == G_KNIFE) earn(me, 50, "UP CLOSE");
                if (gun == G_KNIFE || is(gun, TR_BATON)) tally_(N_KNIFE);
                if (q.shown > 0) tally_(N_SPOT);
                if (officer(i) && !range) { // the tags of a commander, for the wall at home
                    tags.push_back(q.name * 4 + q.crew), tally_(N_TAGS), earn(me, 200, officer(i) > 1 ? "GENERAL DOWN" : "COMMANDER DOWN");
                    if (officer(i) > 1) turn("%s TOOK OUT THE GENERAL OF THE %s", "YOU", CREW[q.crew]);
                }
                did(O_KILL);
                if (head_) did(O_HEAD), tally[2]++, tally_(N_HEAD);
                if (gun == G_NADE) did(O_NADE), tally_(N_NADE);
                if (f[me].ride >= 0) did(O_CRAFT);
            } else if (me >= 0 && q.mine >= 30 && f[by].crew == f[me].crew) earn(me, 50, "ASSIST"), did(O_ASSIST), tally_(N_ASSIST);
            else if (me >= 0 && q.marked == me && q.shown > 0 && f[by].crew == f[me].crew) earn(me, 20, "SPOTTED"), tally_(N_SPOT);
        }
        q.mine = 0;
        if (i == me) tally[1]++, tally_(N_DEATH);
        if (feed.size() > 5) feed.erase(feed.begin());
        if ((me >= 0 && (by == me || i == me)) || (by >= 0 && !quiet && flat(q.p - ear) < 140)) feed.push_back({ by, i, gun, 0, head_ });
        if (i == me) respawn = 5, getUp = 0,lostGun = gun, lostHead = head_, lostFar = farOf(by, gun, q.p), shake = .6f, tell(S_LOST, .5f);
    }
    void landed(int kind, int id, vec3 p, float n, bool head_, bool dead) { // you hit something: the cross in the middle, the sound, the number
        hitMark = HITTIME;
        if (head_) headMark = HITTIME;
        if (kind) tell(S_HIT, .75f * feel[F_HITS], .7f);
        else tell(head_ ? S_HEAD : S_HIT, .9f * feel[F_HITS]);
        for (Mark& q : mark)
            if (q.kind == kind && q.id == id && !q.dead) { q.p = p, q.n += n, q.t = 0, q.pop = 1, q.head = head_, q.dead = dead; return; }
        if (mark.size() >= 24) mark.erase(mark.begin());
        mark.push_back({ kind, id, p, n, 0, 1, head_, dead });
    }
    void wound(int i, float dmg, int by, int gun, vec3 from, bool head_ = false) {
        Fighter& q = f[i];
        if (!q.alive || q.ride >= 0 || q.safe > 0) return;
        if (by >= 0 && by != i && f[by].crew == q.crew) return;
        q.push = norm(q.p + V(0, 1, 0) - from) * tmin(6.0f, dmg * .05f);
        if (q.person && by >= 0 && !f[by].person) dmg *= .52f; // you are one of thousands, but it is your evening
        q.calm = 0, q.flash = tmax(q.flash, by == me && me >= 0 && i != me ? .24f : .12f); // over .12 it lights up: that was you
        if ((q.job == J_RECON || q.job == J_SABO) && q.active > 0) q.active = tmin(q.active, .3f);
        float a = tmin(q.shield, dmg);
        q.shield -= a, q.hp -= dmg - a;
        if (dmg - a > 4) bleed(q, from, dmg - a);
        const bool mine_ = me >= 0 && by == me && i != me; // behind the title there is no you, and a fall is nobody's doing: both are -1
        if (mine_ && feel[F_STAGGER] > 0) { // pushed the way the shot went
            const vec3 d = V(q.p.x - f[me].p.x, 0, q.p.z - f[me].p.z);
            q.v += d * (2.4f * feel[F_STAGGER] * tmin(2.0f, dmg / 25) / tmax(len(d), .1f));
        }
        if (mine_) q.mine += dmg, landed(0, i, q.p, dmg, head_, q.hp <= 0);
        if (i == me) hurt = tmin(1.0f, hurt + dmg * .012f), hurtFrom = from, shake = tmax(shake, tmin(.5f, dmg * .008f)), tell(S_HURT, .5f, R(.9f, 1.1f));
        if (by >= 0 && !q.person && q.foe < 0 && f[by].alive && R() < .7f && !(f[by].person && hunted[by] >= HUNTERS)) q.foe = by, q.seen = 0, hunted[by]++;
        if (q.hp <= 0) die(i, by, gun, head_);
    }
    void wreckIt(int k, int by, int gun) {
        Machine& o = m[k];
        if (!o.alive) return;
        o.alive = false;
        int d = o.driver;
        vec3 c = o.p + V(0, CRAFT[o.kind].mid, 0);
        boom(c, isGiant(o.kind) ? 6.0f : o.kind == C_QUAD ? 1.5f : 2.2f);
        if (isGiant(o.kind)) fallen(k, by);
        for (int s_ : o.seat) { // those in the back may still get out, not so much from the sky
            if (s_ < 0) continue;
            leave(s_);
            f[s_].safe = 0;
            if (isAir(o.kind) ? R() < .75f : R() < .3f) f[s_].hp = 0, die(s_, by, gun, false);
            else f[s_].hp = tmax(8.0f, f[s_].hp - 45);
        }
        if (d >= 0) unseat(d), f[d].ground = false, f[d].p = o.p, f[d].hp = 0, die(d, by, gun, false);
        for (int i = 0; i < 10; i++) spark(c, V(R(-9, 9), R(5, 16), R(-9, 9)), R(1, 2.2f), .35f, .2f, V(.12f, .10f, .09f), 1, 7, 0, .2f, -14);
        for (Fighter& q : f)
            if (q.alive && q.ride < 0 && len(q.p - o.p) < 5) wound((int)(&q - f.data()), 70, by, gun, c);
        if (by >= 0 && f[by].crew != o.crew) {
            earn(by, isGiant(o.kind) ? 2000.0f : 250.0f, isGiant(o.kind) ? "GIANT DESTROYED" : "VEHICLE DESTROYED");
            if (by == me) did(O_WRECK), tally[6]++, tally_(N_WRECK);
            if (by == me && isAir(o.kind)) tally_(N_AIR);
        }
    }
    void dent(int k, float dmg, int by, int gun, vec3 at) {
        Machine& o = m[k];
        if (!o.alive || (by >= 0 && f[by].crew == o.crew)) return;
        if (isGiant(o.kind)) { hurtGiant(k, dmg, by, gun, at); return; }
        o.hp -= dmg, o.flash = .10f;
        if (by == me && me >= 0 && dmg >= .5f) landed(1, k, o.p, dmg, false, o.hp <= 0);
        if (o.driver == me && me >= 0) hurt = tmin(.6f, hurt + dmg * .0012f), hurtFrom = at;
        if (dmg > 60) sound(S_CLANG, at, 1, R(.8f, 1));
        if (o.driver >= 0 && !f[o.driver].person && by >= 0 && f[o.driver].foe < 0) f[o.driver].foe = by;
        if (o.hp <= 0) wreckIt(k, by, gun);
    }
    void boom(vec3 p, float k) {
        sound(k > 1.6f ? S_BIGBOOM : S_BOOM, p, tmin(1.6f, .6f + k * .4f), R(.88f, 1.12f));
        flareUp(p + V(0, .5f + .5f * k, 0), 12 + 9 * k, V(1, .60f, .28f) * (5 + k), .30f + .14f * k);
        spark(p, V(0, 0, 0), .13f, 1.2f * k, 3.4f * k, V(1, .75f, .38f), 1, 0, 3.0f);
        for (int i = 0; i < 9; i++) spark(p, V(R(-1, 1), R(-.2f, 1.2f), R(-1, 1)) * (4.5f * k), R(.25f, .5f), .5f * k, 1.2f * k, V(1, R(.35f, .6f), .12f), .9f, 3, 1.6f, 5);
        for (int i = 0; i < 9; i++) spark(p + V(R(-1, 1), R(0, 1), R(-1, 1)) * (.6f * k), V(R(-1, 1), R(.2f, 1.4f), R(-1, 1)) * (2.8f * k), R(1.2f, 2.8f), .8f * k, 2.9f * k, V(.30f, .26f, .23f) * R(.7f, 1.2f), .55f, 3, 0, 2, .9f);
        for (int i = 0; i < 10; i++) spark(p, V(R(-1, 1), R(.3f, 1.5f), R(-1, 1)) * (9 * k), R(.4f, .9f), .05f, .02f, V(1, .7f, .3f), 1, 0, 2.5f, .6f, -14);
        if (me >= 0) {
            float d = len(p - ear);
            shake = tmax(shake, clampf(.7f * k / (1 + d * .16f), 0, .8f));
        }
    }
    void blast(vec3 p, float rad, float dmg, int by, int crew, int gun) {
        const float reach_ = rad + 1.2f;
        each(p, reach_ + 1, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || q.ride >= 0 || (q.crew == crew && i != by)) return;
            vec3 c = q.p + V(0, .95f, 0);
            float d = len(c - p);
            if (d > reach_) return;
            if (d > 1.2f && w->cast(p + V(0, .15f, 0), c - p) < .97f) return;
            float k = 1 - clampf((d - 1) / reach_, 0, .85f);
            wound(i, dmg * k * (i == by ? .5f : 1), by, gun, p);
            q.v += norm(c - p) * (4 * k);
        });
        toss_(p, rad);
        for (Made& q : made) // what a mason built comes down
            if (q.crew != crew && q.done >= 1 && len(q.p - p) < rad + 3) q.hp -= dmg * (is(gun, TR_BREACH) ? 3 : 1) * .8f * (1 - clampf((len(q.p - p) - 3) / rad, 0, .85f)), q.flash = .15f;
        for (Screen& q : screen)
            if (q.crew != crew && len(q.p - p) < rad + 1.5f) q.hp -= dmg * .7f, q.flash = .2f;
        for (size_t i = 0; i < m.size(); i++)
            if (m[i].alive && m[i].crew != crew) {
                if (len(m[i].p - p) > CRAFT[m[i].kind].half.z + rad + 30) continue;
                const float d = gapTo(m[i], p); // from its side, not from its middle
                if (isGiant(m[i].kind)) { if (d < rad) dent((int)i, dmg * .5f, by, gun, p); continue; }
                if (d < rad && (d < .5f || w->clear(p + V(0, .15f, 0), m[i].p + V(0, CRAFT[m[i].kind].mid + .4f, 0)))) dent((int)i, dmg * .6f * (1 - clampf(d / rad, 0, 1)), by, gun, p);
            }
        for (Sentry& q : s) {
            if (!q.alive || q.crew == crew) continue;
            const vec3 c = q.p + V(0, .7f, 0);
            const float d = len(c - p);
            if (d < rad && (d < 1.2f || w->clear(p + V(0, .15f, 0), c))) chip(q, dmg * (is(gun, TR_BREACH) ? 3 : 1) * (1 - clampf((d - 1) / rad, 0, .85f)), by);
        }
    }
    void chip(Sentry& q, float dmg, int by) {
        q.hp -= dmg;
        if (by == me && me >= 0 && dmg >= .5f) landed(2, (int)(&q - s.data()), q.p, dmg, false, q.hp <= 0);
    }

    // ---- who is near
    static int hashAt(float x) { return tmin(HASH - 1, tmax(0, (int)((x + World::HALF) / HC))); }
    void rehash() { // each crew on its own, so looking for enemies never wades through friends
        fill.resize(f.size());
        for (int c = 0; c < CREWS; c++) {
            Crowd& q = crowd[c];
            q.first.assign(HASH * HASH + 1, 0);
            const int lo = c * per, hi = lo + per;
            int n = 0;
            for (int i = lo; i < hi; i++) {
                const Fighter& e = f[i];
                fill[i] = (e.alive ? e.ride < 0 : e.body > 0) ? hashAt(e.p.z) * HASH + hashAt(e.p.x) : -1;
                if (fill[i] >= 0) q.first[fill[i] + 1]++, n++;
            }
            for (int k = 0; k < HASH * HASH; k++) q.first[k + 1] += q.first[k];
            q.b.resize(n);
            for (int i = hi - 1; i >= lo; i--)
                if (fill[i] >= 0) q.b[--q.first[fill[i] + 1]] = { f[i].p, i }; // the ends slide down and become the beginnings
            for (int k = 0; k < HASH * HASH; k++) q.first[k] = q.first[k + 1];
            q.first[HASH * HASH] = n;
        }
        std::fill(hunted.begin(), hunted.end(), 0);
        for (const Fighter& e : f)
            if (e.alive && !e.person && e.foe >= 0) hunted[e.foe]++;
    }
    template <class F> void eachOf(int c, vec3 p, float rad, F fn) const { // one crew's bodies in the squares around p
        const Crowd& q = crowd[c];
        const int i0 = hashAt(p.x - rad), i1 = hashAt(p.x + rad);
        for (int j = hashAt(p.z - rad); j <= hashAt(p.z + rad); j++)
            for (int k = q.first[j * HASH + i0], e = q.first[j * HASH + i1 + 1]; k < e; k++)
                if (fabsf(q.b[k].p.x - p.x) < rad + 1 && fabsf(q.b[k].p.z - p.z) < rad + 1) fn(q.b[k]);
    }
    template <class F> void each(vec3 p, float rad, F fn) const {
        if (crowd[0].first.empty()) return; // before the first tick
        for (int c = 0; c < CREWS; c++) eachOf(c, p, rad, [&](const Body& b) { fn(b.k); });
    }

    struct Near4 {
        float v[4] = { 1e9f, 1e9f, 1e9f, 1e9f };
        int k[4] = { -1, -1, -1, -1 }, c[4] = { -1, -1, -1, -1 };
        void put(float x, int who, int craft) {
            for (int j = 0; j < 4; j++)
                if (x < v[j]) {
                    for (int l = 3; l > j; l--) v[l] = v[l - 1], k[l] = k[l - 1], c[l] = c[l - 1];
                    v[j] = x, k[j] = who, c[j] = craft;
                    return;
                }
        }
    };
    // the best four enemies on foot, square ring by square ring outward, until nothing further out can be better.
    // worth(k, distance) must not be less than half the distance
    template <class F> void nearest(Near4& o, vec3 p, float see, int crew, F worth) const {
        const int ci = hashAt(p.x), cj = hashAt(p.z), top = (int)ceilf(see / HC);
        for (int r = 0; r <= top; r++) {
            if ((r - 1) * HC * .5f > o.v[3]) return;
            for (int j = tmax(0, cj - r); j <= tmin(HASH - 1, cj + r); j++) {
                const bool edge = j == cj - r || j == cj + r;
                for (int i = ci - r; i <= ci + r; i += edge ? 1 : tmax(1, 2 * r)) {
                    if (i < 0 || i >= HASH) continue;
                    for (int c = 0; c < CREWS; c++) {
                        if (c == crew) continue;
                        const Crowd& q = crowd[c];
                        for (int k = q.first[j * HASH + i], e = q.first[j * HASH + i + 1]; k < e; k++) {
                            float d = len(q.b[k].p - p);
                            if (d >= see || d * .5f >= o.v[3] || !f[q.b[k].k].alive) continue;
                            float v = worth(q.b[k].k, d);
                            if (v < 1e8f) o.put(v, q.b[k].k, -1);
                        }
                    }
                }
            }
        }
    }

    // ---- shooting
    void fire(int gun, vec3 p, vec3 d, int by, int crew, int craft, float spread, float k = 1, float fast = 1) {
        const Gun& g = GUN[gun];
        vec3 x = norm(cross(d, fabsf(d.y) > .95f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(x, d);
        for (int i = 0; i < g.pellets; i++) {
            float a = R() * 2 * PI, q = sqrtf(R()) * spread * PI / 180;
            vec3 e = norm(d + x * (cosf(a) * q) + y * (sinf(a) * q));
            shot.push_back({ p, e * (g.speed * fast), gun, crew, by, craft, g.life > 0 ? g.life : gun == G_TUBE || gun == G_TANK || gun == G_ROCKETS ? 5.0f : tmin(3.0f, tmin(2.0f, 650 / g.speed) / tmin(1.0f, fast)), 0, false, k });
            if (by == me && me >= 0 && craft < 0) shot.back().ammo = ammoFits(gun, ammoType) ? ammoType : AM_PLAIN, shot.back().lock = g.trait & TR_LOCK && lockT >= 1 ? lockOn : -1;
        }
        const bool air = (g.trait & TR_AIR) != 0, hush = (g.trait & TR_HUSH) != 0;
        if (by >= 0 && !hush) f[by].loud = 2.5f;
        if (by >= 0) f[by].shots++;
        if (g.trait & TR_FLAME && tick % 12 > 2) return; // one long roar, not twenty small ones
        const int id = g.kind >= 0 ? S_KIT0 + gun - G_KIT0 : gun <= G_RIFLE2 ? S_R0 + gun : gun == G_SMG ? S_SMG : gun == G_LONG ? S_LONG : gun == G_DMR ? S_DMR : gun == G_HEAVY ? S_HEAVY : gun == G_SCATTER ? S_SCATTER : gun == G_TANK || gun == G_BROAD || gun == G_RAIL ? S_CANNON : gun == G_TUBE || gun == G_ROCKETS || gun == G_ARTY || gun == G_DRONE ? S_TUBE : gun == G_PISTOL ? S_PISTOL : S_AUTO;
        const float rate = gun == G_SENTRY ? 1.35f : gun == G_BUGGY ? 1.1f : 1;
        if (by == me && me >= 0 && gun != G_SENTRY) { // your own: right at your ear, with its echo from the hills
            const bool supp = craft < 0 && barrelOf(f[me]) == 1 + A_SUPP && !air && !hush, hushed = supp || air || hush;
            const float big = g.kind >= 0 ? g.pellets > 1 || g.trait & TR_BOLT ? 1.2f : g.trait & TR_ROCKET ? 1 : g.trait & TR_HANDY && g.dmg < 40 ? .55f : .75f : gun == G_TANK ? 1.5f : gun == G_LONG || gun == G_SCATTER ? 1.2f : gun == G_TUBE ? 1 : gun == G_PISTOL || gun == G_SMG ? .55f : .75f;
            const bool foot = craft < 0;
            tell(supp ? S_SUPP : id, .95f, (supp ? 1 : rate) * R(.98f, 1.02f) * (foot ? feel[F_PITCH] : 1)), tell(S_TAIL, (hushed ? .12f : .55f) * big * (foot ? feel[F_ECHO] : 1), R(.95f, 1.05f) / (.6f + .4f * big));
            if (foot && !air && feel[F_BASS] > 0) tell(S_FAR, (hushed ? .3f : .9f) * feel[F_BASS], R(.96f, 1.04f) * feel[F_PITCH]); // the low thump that carries furthest
        } else sound(id, p, gun == G_TANK ? 1.9f : air || hush ? .3f : .8f, rate * R(.95f, 1.05f));
        const bool cannon = gun == G_TANK || gun == G_BROAD || gun == G_RAIL;
        if ((by != me || craft >= 0) && !air && !hush) flareUp(p + d * .5f, cannon ? 30.0f : 9 + 2 * tmin(2.0f, g.kick), V(1, .70f, .36f) * (cannon ? 6.5f : 3.2f), cannon ? .16f : .07f); // your own is lit by Hold1::draw
        if ((by != me || craft >= 0) && !air && !hush) spark(p + d * .1f, V(0, 0, 0), .05f, gun == G_TANK ? 1.4f : .22f, gun == G_TANK ? 2.4f : .34f, V(1, .8f, .45f), 1, 0, 2.5f);
    }
    void hitDust(vec3 p, vec3 n, bool dirt) {
        if (len(p - ear) < 90) { // chips fly and a thin column stands up where it struck
            for (int i = 0; i < 3; i++) spark(p, n * R(2, 5) + V(R(-2, 2), R(1, 3.5f), R(-2, 2)), R(.25f, .5f), .022f, .012f, dirt ? V(.40f, .33f, .25f) : V(.42f, .40f, .38f), .9f, 3, 0, .6f, -14);
            spark(p + n * .08f, n * 3.2f + V(0, .6f, 0), R(.35f, .6f), .05f, R(.35f, .5f), dirt ? V(.56f, .47f, .36f) : V(.58f, .56f, .53f), .55f, 3, 0, 5);
        }
        for (int i = 0; i < 2; i++) spark(p, n * R(1, 3) + V(R(-1, 1), R(0, 1), R(-1, 1)), R(.3f, .7f), .06f, R(.3f, .6f), dirt ? V(.62f, .52f, .40f) : V(.55f, .52f, .48f), .5f, 3, 0, 3);
        spark(p, n * 3 + V(R(-2, 2), R(0, 2), R(-2, 2)), .25f, .035f, .01f, V(1, .8f, .4f), 1, 0, 2.5f, 1, -9);
    }
    struct Way { // what a shot runs into during this tick
        vec3 n;
        float t;
        int who, mach, sen;
        float wall;
        int scr; // a wall of light
    };
    std::vector<Way> ways;
    void trace(int i) { // looks at everything and changes only the shot, so many can be done at once
        Shot& q = shot[i];
        const Gun& g = GUN[q.gun];
        q.v.y -= g.fall * DT;
        vec3 d = q.v * DT, n = V(0, 1, 0);
        float t = w->cast(q.p, d, &n);
        for (int k = 0; k < w->sites; k++) { // nothing is shot into a spawn room, nor out of one
            const Box& r_ = w->site[k].room;
            if (fabsf(r_.c.x - q.p.x) > 90 || fabsf(r_.c.z - q.p.z) > 90) continue;
            if (World::inside(r_, q.p)) t = 0;
            else World::hitBox(r_, q.p, d, t, n);
        }
        int scr = -1;
        for (size_t k = 0; k < screen.size(); k++) {
            if (screen[k].crew == q.crew || len(screen[k].p - q.p) > 30) continue;
            const Screen& e = screen[k];
            if (World::hitBox({ e.p + V(0, 1.3f, 0), V(2.5f, 1.35f, .10f), e.yaw, cosf(e.yaw), sinf(e.yaw), false }, q.p, d, t, n)) scr = (int)k;
        }
        const float wall = t;
        int who = -1, mach = -1, sen = -1;
        const float dd = dot(d, d), half = sqrtf(dd) * .5f + 1;
        const vec3 mid = q.p + d * .5f;
        const bool heals = (g.trait & TR_HEAL) != 0, mends = (g.trait & TR_RIVET) != 0;
        const float wide = g.trait & TR_FLAME ? .8f : .36f;
        for (int crew = 0; crew < CREWS; crew++) {
            if (crew == q.crew && !heals) continue;
            eachOf(crew, mid, half, [&](const Body& b) {
                const Fighter& e = f[b.k];
                if (!e.alive || e.ride >= 0 || (crew == q.crew && (b.k == q.owner || e.hp >= hpMax(e)))) return;
                float a = clampf(dot(e.p + V(0, 1, 0) - q.p, d) / dd, 0, 1); // nearest to the upright axis
                vec3 h = q.p + d * a;
                float dy = clampf(h.y, e.p.y + .15f, e.p.y + 1.72f - e.crouch * .5f) - h.y;
                float dx = e.p.x - h.x, dz = e.p.z - h.z;
                if (dx * dx + dz * dz + dy * dy < wide * wide && a < t) t = a, who = b.k;
                if (b.k == me && !q.near_ && dx * dx + dz * dz < 9 && q.owner != me) q.near_ = true, sound(S_WHIZ, h, .5f, .8f + .5f * ((i * 37) % 64) / 64, norm(d) * 60);
            });
        }
        for (size_t k = 0; k < m.size(); k++) {
            const Machine& e = m[k];
            if (!e.alive || (int)k == q.craft || (e.crew == q.crew && !(mends && e.hp < hpOf(e)))) continue;
            const Craft& K = CRAFT[e.kind];
            const float far2 = K.half.z + 26;
            if (fabsf(e.p.x - mid.x) > far2 || fabsf(e.p.z - mid.z) > far2) continue;
            vec3 no = n;
            float a = t;
            if (isGiant(e.kind) ? giantHit(e, q.p, d, a, no) : hitCraft(e, q.p, d, a))
                if (a < t) t = a, mach = (int)k, who = -1, scr = -1;
        }
        for (size_t k = 0; k < s.size(); k++)
            if (s[k].alive && (s[k].crew != q.crew || (mends && s[k].hp < 260)) && fabsf(s[k].p.x - mid.x) < half && fabsf(s[k].p.z - mid.z) < half) {
                vec3 c = s[k].p + V(0, .6f, 0) - q.p;
                float a = clampf(dot(c, d) / dd, 0, 1);
                if (len(c - d * a) < .5f && a < t) t = a, sen = (int)k, mach = who = -1;
            }
        ways[i] = { n, t, who, mach, sen, wall, who >= 0 || mach >= 0 || sen >= 0 ? -1 : scr };
    }
    static constexpr float LINE_ = 90; // so many meters of its way your shot leaves behind as a line
    static float lineOf(int gun) { return is(gun, TR_AIR) ? 4 : LINE_; } // what flies slowly leaves only a short one
    bool ownLine(const Shot& q) const { return me >= 0 && q.owner == me && q.gun != G_SENTRY && GUN[q.gun].splash <= 2 && !is(q.gun, TR_FLAME); }
    void strike(vec3 at, vec3 n, bool flesh, bool metal) { // where your own shot ended, big enough to see from far away
        const float d = len(at - ear), s = .16f + d * .0075f;
        spark(at + n * .06f, V(0, 0, 0), .11f, s, s * 1.7f, flesh ? V(1, .30f, .20f) : metal ? V(1, .85f, .55f) : V(1, .72f, .36f), 1, 0, flesh ? 2.2f : 2.8f);
        if (flesh) for (int k = 0; k < 7; k++) spark(at, n * R(1, 4) + V(R(-2.4f, 2.4f), R(0, 3), R(-2.4f, 2.4f)), R(.3f, .6f), .05f + d * .0008f, .18f + d * .004f, V(.55f, .07f, .05f), .85f, 3, 0, 3, -6);
        else if (metal) flareUp(at + n * .3f, 4, V(1, .75f, .40f) * 1.6f, .10f);
        if (flesh) return;
        if (metal) for (int k = 0; k < 9; k++) spark(at, n * R(3, 9) + V(R(-5, 5), R(0, 6), R(-5, 5)), R(.2f, .5f), .04f + d * .0008f, .015f, V(1, .75f, .35f), 1, 0, 3, 1, -14);
        else spark(at + n * .1f, n * 2.2f + V(0, .8f, 0), .8f, .10f + d * .002f, .55f + d * .007f, V(.62f, .55f, .45f), .65f, 3, 0, 3);
    }
    void steerShots() { // rockets that follow, and flak that bursts when it is close enough
        for (Shot& q : shot) {
            if (q.lock >= 0 && m[q.lock].alive) {
                const Machine& o = m[q.lock];
                const vec3 d = norm(q.v), to = norm(o.p + V(0, CRAFT[o.kind].mid, 0) - q.p);
                const float off = acosf(clampf(dot(d, to), -1, 1));
                q.v = norm(mix(d, to, tmin(1.0f, 2.2f * DT / tmax(off, .001f)))) * len(q.v);
            }
            if (q.gun == G_DRONE && q.prey >= 0) { // a drone: not fast, but it does not give up
                if (!f[q.prey].alive || f[q.prey].ride >= 0) { q.prey = -1; continue; }
                const vec3 to = f[q.prey].p + V(0, 1.2f, 0) - q.p;
                const float l = len(to);
                q.v = norm(mix(norm(q.v), norm(to + V(0, l > 14 ? 6.0f : 0, 0)), tmin(1.0f, 3.0f * DT))) * GUN[G_DRONE].speed;
            }
            if (is(q.gun, TR_FLAK))
                for (size_t k = 0; k < m.size(); k++) {
                    const Machine& o = m[k];
                    if (!o.alive || !isAir(o.kind) || o.crew == q.crew || len(o.p - q.p) > CRAFT[o.kind].half.z + 20 || gapTo(o, q.p) > 3) continue;
                    boom(q.p, .6f), dent((int)k, 45 * q.k * GUN[q.gun].dmg / KIND[KD_FLAK].dmg, q.owner, q.gun, q.p), q.life = -1;
                    break;
                }
        }
    }
    void ignite(int who, int gun) { // hit again while burning: it begins anew, two fires do not add up
        if (!f[who].alive || f[who].safe > 0) return;
        for (Burn& b : burns) if (b.who == who) { b.left = 6, b.gun = gun; return; }
        burns.push_back({ who, gun, 6, .5f });
    }
    void burning() { // 4 damage every half second, six times
        for (size_t i = 0; i < burns.size(); i++) {
            Burn& b = burns[i];
            const Fighter& q = f[b.who];
            if (q.alive && q.ride < 0 && b.left > 0) {
                if (!quiet && len(q.p - ear) < 200) { // flames that cover what is behind them: light alone is lost on sand at noon
                    const vec3 p = q.p + V(R(-.28f, .28f), R(.2f, 1.6f), R(-.28f, .28f));
                    if (tick % 2 == 0) spark(p, q.v * .6f + V(0, R(1, 2.2f), 0), R(.25f, .5f), .30f, .10f, V(1, R(.22f, .45f), .03f), .95f, 3, 0);
                    if (tick % 4 == 0) spark(p, q.v * .6f + V(0, R(1, 2), 0), R(.2f, .35f), .20f, .05f, V(1, .6f, .15f), .9f, 3, 1.5f);
                    if (tick % 7 == 0) spark(q.p + V(0, 1.8f, 0), V(R(-.3f, .3f), 1.6f, R(-.3f, .3f)), 1.1f, .2f, .7f, V(.12f, .11f, .10f), .45f, 3, 0);
                }
                if ((b.next -= DT) > 0) continue;
                b.next += .5f, b.left--;
                wound(b.who, 4, me, b.gun, q.p);
                f[b.who].flash = tmin(f[b.who].flash, .10f); // the flames show it, no white flash
                if (q.alive && b.left > 0) continue;
            }
            burns[i] = burns.back(), burns.pop_back(), i--;
        }
    }
    void moveShots() {
        steerShots();
        ways.resize(shot.size());
        gang().run((int)shot.size(), 48, [&](int i) { trace(i); });
        for (size_t i = 0; i < shot.size(); i++) {
            Shot& q = shot[i];
            if (q.life < 0) { shot[i] = shot.back(), shot.pop_back(), ways[i] = ways[shot.size()], i--; continue; } // has burst
            const Gun& g = GUN[q.gun];
            const bool flame = (g.trait & TR_FLAME) != 0, whole = !g.splash || g.trait & TR_FULL;
            const vec3 d = q.v * DT, n = ways[i].n;
            int who = ways[i].who, mach = ways[i].mach, sen = ways[i].sen;
            float t = ways[i].t;
            if ((who >= 0 && !f[who].alive) || (mach >= 0 && !m[mach].alive) || (sen >= 0 && !s[sen].alive)) t = ways[i].wall, who = mach = sen = -1; // another shot was first: this one flies on, as far as the next wall
            q.gone += len(d) * t;
            vec3 at = q.p + d * t;
            const float far_ = lerpf(1, g.keep, smooth(25, 130, q.gone));
            const bool own = ownLine(q);
            if (own && !quiet && (t < 1 || q.life <= DT)) trail.push_back({ at - norm(d) * tmin(q.gone, lineOf(q.gun)), at, q.gone, 0, q.gun, q.ammo });
            if (t < 1 && own && !quiet) strike(at, who >= 0 ? -norm(d) : mach >= 0 || sen >= 0 ? -norm(d) : n, who >= 0 && f[who].crew != q.crew, mach >= 0 || sen >= 0);
            if (t < 1) {
                if (who >= 0 && f[who].crew == q.crew) { // a healing dart
                    f[who].hp = tmin((float)hpMax(f[who]), f[who].hp + 35 * q.k), mended(q.owner, 10), sound(S_MEND, at, .7f, 1.2f);
                    for (int k = 0; k < 8; k++) spark(f[who].p + V(R(-.4f, .4f), R(.3f, 1.6f), R(-.4f, .4f)), V(0, R(.5f, 1.3f), 0), R(.4f, .8f), .07f, .02f, V(.4f, 1, .7f), 1, 0, 2);
                } else if ((mach >= 0 && m[mach].crew == q.crew) || (sen >= 0 && s[sen].crew == q.crew)) { // a rivet where it belongs
                    float& hp = mach >= 0 ? m[mach].hp : s[sen].hp;
                    hp = tmin(mach >= 0 ? hpOf(m[mach]) : 260.0f, hp + 60 * q.k), earn(q.owner, 5, "REPAIRED"), sound(S_CLANG, at, .6f, 1.5f);
                    for (int k = 0; k < 8; k++) spark(at, norm(d) * -R(1, 4) + V(R(-2, 2), R(0, 3), R(-2, 2)), R(.2f, .5f), .05f, .01f, V(1, .8f, .4f), 1, 0, 3, 1, -9);
                } else if (who >= 0) {
                    bool hd = at.y > f[who].p.y + 1.48f - f[who].crouch * .5f && whole && !flame;
                    const float full = g.dmg * q.k * (whole ? 1 : .4f) * (g.trait & TR_LOCK ? .1f : g.trait & TR_BREACH ? .35f : 1) * far_ * (hd ? q.owner == me && me >= 0 && q.craft < 0 ? feel[F_HEAD] : 1.75f : 1);
                    wound(who, q.ammo ? ammoDamage(AMMO[q.ammo], f[who].shield, full) : full, q.owner, q.gun, at - d, hd);
                    if (q.ammo == AM_FIRE) ignite(who, q.gun);
                    if (q.ammo == AM_SHOCK && f[who].shield > 0) for (int k = 0; k < 5; k++) spark(at, V(R(-3, 3), R(-1, 3), R(-3, 3)), R(.1f, .25f), .05f, .01f, V(.5f, .9f, 1), 1, 0, 4, 2);
                    spark(at, -norm(d) * 2, .22f, .10f, .28f, mix(V(1, 1, 1), CREWCOL[f[who].crew], .6f), .9f, 0, 1.6f);
                    if (q.owner == me)
                        for (int k = 0; k < 4; k++) spark(at, norm(d) * -R(1, 3) * 1.0f + V(R(-1.6f, 1.6f), R(0, 2), R(-1.6f, 1.6f)), R(.2f, .4f), .05f, R(.12f, .3f), V(.45f, .12f, .09f), .7f, 3, 0, 3, -4);
                } else if (mach >= 0) {
                    dent(mach, g.dmg * g.armor * q.k * AMMO[q.ammo].machine * far_, q.owner, q.gun, at);
                    if (!flame) hitDust(at, -norm(d), false);
                } else if (sen >= 0) {
                    chip(s[sen], g.dmg * q.k * (g.trait & TR_BREACH ? 3 : 1) * far_, q.owner);
                    if (!flame) hitDust(at, -norm(d), false);
                } else if (ways[i].scr >= 0 && ways[i].scr < (int)screen.size()) {
                    Screen& e = screen[ways[i].scr];
                    e.hp -= g.dmg * q.k, e.flash = .2f, sound(S_ZAP, at, .25f, 1.6f);
                    for (int k = 0; k < 5; k++) spark(at, n * R(1, 4) + V(R(-2, 2), R(-2, 2), R(-2, 2)), R(.1f, .3f), .05f, .01f, CREWCOL[e.crew], 1, 0, 4, 2);
                } else if (flame) {
                    if (R() < .5f) spark(at + n * .15f, n * .6f + V(0, 1.2f, 0), R(.4f, .9f), .35f, .10f, V(1, R(.4f, .6f), .12f), .9f, 3, 1.8f, 1);
                } else {
                    hitDust(at + n * .03f, n, at.y < w->heightAt(at.x, at.z) + .1f);
                    if (!made.empty() && !g.splash) chipMade(at, q.crew, g.dmg * q.k * (g.armor > .5f ? 1 : .12f));
                    if (!g.splash && R() < .25f) sound(S_DIRT, at, .4f, R(.8f, 1.2f));
                }
                if (q.ammo == AM_BURST) { // a small charge in every bullet
                    const vec3 e = at - norm(d) * .15f;
                    const float part = .5f * AMMO[AM_BURST].people * g.dmg * q.k * far_;
                    const int by = q.owner, crew = q.crew, gun = q.gun;
                    each(e, 1.5f, [&](int o) {
                        if (o == who || f[o].crew == crew || !f[o].alive || f[o].ride >= 0) return;
                        const vec3 c = f[o].p + V(0, clampf(e.y - f[o].p.y, .2f, 1.6f), 0);
                        if (len(c - e) < 1.5f && w->clear(e, c)) wound(o, part, by, gun, e);
                    });
                    if (!quiet) {
                        flareUp(e, 7.5f, V(1, .66f, .30f) * 4, .16f);
                        spark(e, V(0, 0, 0), .12f, .35f, 1.1f, V(1, .72f, .32f), 1, 0, 3);
                        for (int k = 0; k < 2; k++) spark(e, V(R(-1, 1), R(.3f, 1.4f), R(-1, 1)), R(.4f, .7f), .25f, .8f, V(.34f, .31f, .28f), .5f, 3, 0, 2);
                    }
                }
                if (g.splash > 0) {
                    vec3 e = at - norm(d) * .15f;
                    if (g.splash > 2) boom(e, g.splash * .22f);
                    blast(e, g.splash, g.blast * q.k, q.owner, q.crew, q.gun);
                }
                shot[i] = shot.back(), shot.pop_back(), ways[i] = ways[shot.size()], i--;
                continue;
            }
            q.p = q.p + d, q.life -= DT;
            if (flame && !quiet && (tick + i) % 2 == 0) {
                const float u = clampf(q.gone / 9, 0, 1);
                spark(q.p, q.v * .35f + V(R(-.5f, .5f), R(.2f, 1.2f), R(-.5f, .5f)), .16f + .22f * u, .10f + .35f * u, .22f + .75f * u, q.gone < 2 && g.army == 2 ? V(.5f, .6f, 1) : V(1, R(.38f, .56f), .10f), .34f, 3, .75f - .15f * u, 2);
                if (R() < .12f * u) spark(q.p, V(0, 1.6f, 0), 1.1f, .4f, 1.2f, V(.13f, .11f, .10f), .4f, 3, 0, 1, .6f);
            }
            if (g.trait & TR_LOB && g.splash > 2 && !quiet && tick % 2 == 0) spark(q.p, V(0, .1f, 0), .5f, .05f, .22f, V(.75f, .73f, .70f), .28f, 3, 0, 1);
            if (g.trait & TR_ROCKET && !quiet) spark(q.p, V(R(-.4f, .4f), R(-.2f, .5f), R(-.4f, .4f)), .8f, .12f, .55f, V(.7f, .66f, .6f), .45f, 3, 0, 1);
            if (q.life <= 0) shot[i] = shot.back(), shot.pop_back(), ways[i] = ways[shot.size()], i--;
        }
    }
    vec3 eye(const Fighter& q) const { return q.p + V(0, 1.62f - q.crouch * .55f, 0); }
    vec3 ahead(const Fighter& q, vec3 d, float far_) const { // where a shot or a throw begins: never on the other side of the wall you stand against
        const vec3 e = eye(q);
        return w->clear(e, e + d * far_) ? e + d * far_ : e;
    }

    // ---- on foot
    static bool sprints(const Fighter& q) { return q.c.sprint && q.c.fwd > .3f && !q.c.aim && !q.c.fire && q.crouch < .3f; }
    // is there an edge in front of you that your hands can reach? Then the way over it, or onto it, is planned
    bool grabEdge(const Fighter& q) {
        const vec3 fw = aimDir(q.yaw, 0);
        for (float far_ : { .45f, .65f, .85f }) {
            const vec3 a = q.p + fw * far_;
            float top = 1e9f;
            for (int id : w->cell(a.x, a.z)) {
                const Box& b = w->box[id];
                const float y = b.c.y + b.h.y;
                if (y < q.p.y + .66f || y > q.p.y + 2.25f || y >= top) continue;
                const vec3 o = World::toBox(b, a - b.c);
                if (fabsf(o.x) < b.h.x && fabsf(o.z) < b.h.z && w->room(a, .25f, y + .03f, y + 1.1f)) top = y;
            }
            if (top > 1e8f || !w->room(q.p, .25f, q.p.y + 1, top + 1.15f)) continue;
            vec3 to = a;
            bool over = false;
            for (float e = far_ + .1f; e < far_ + 1.5f; e += .1f) { // something thin is left behind at once
                const vec3 b = q.p + fw * e;
                if (!w->room(b, .25f, top + .03f, top + 1.1f)) break;
                const float y = w->floorAt(V(b.x, top, b.z), .36f, .1f);
                if (y > top - .45f || !w->room(b, .37f, y + .62f, top + 1.1f)) continue;
                if (y > q.p.y - 1.6f) to = b, over = true; // but nobody jumps off a roof by mistake
                break;
            }
            if (!over) {
                const vec3 b = q.p + fw * (far_ + .4f);
                if (w->floorAt(V(b.x, top, b.z), .2f, .1f) > top - .1f && w->room(b, .34f, top + .05f, top + 1.1f)) to = b;
            }
            climbFrom = q.p, climbTo = V(to.x, top + .02f, to.z);
            climbGo = fw * (over ? clampf(flat(q.v), 3.5f, 6.5f) : 1.5f);
            climbT = climbAll = (.20f + .20f * (top - q.p.y)) * feel[F_VAULT];
            return true;
        }
        return false;
    }
    void walk(int i) { // changes nobody but the walker
        Fighter& q = f[i];
        const Ctl& c = q.c;
        const bool person = q.person;
        q.yaw = c.yaw, q.pitch = clampf(c.pitch, -1.5f, 1.5f);
        if (person) {
            if (len(q.p - lastAt) > 1) climbT = slideT = 0; // you were put somewhere else
            lastAt = q.p, slideWait -= DT;
            if (!c.jump) jetWait = false;
            const bool asks = c.jump && !q.was && q.ground && c.fwd > .2f, hangs = !q.ground && leapt && c.fwd > .5f && !(q.job == J_JUMP && c.jump);
            if (climbT <= 0 && (asks || hangs) && grabEdge(q)) slideT = 0, sound(S_JUMP, q.p, .35f, .8f);
            if (climbT > 0) {
                climbT = tmax(0.0f, climbT - DT);
                const float u = 1 - climbT / climbAll, h = smooth(.30f, 1, u);
                q.p = V(lerpf(climbFrom.x, climbTo.x, h), lerpf(climbFrom.y, climbTo.y, smooth(0, .65f, u)), lerpf(climbFrom.z, climbTo.z, h));
                q.v = V(0, 0, 0), q.ground = false, q.pace = 2, q.was = c.jump, jetWait = c.jump, leapT = 0, leapt = true, airT = 9, lastAt = q.p;
                q.crouch = approach(q.crouch, 1, DT * 6);
                if (climbT <= 0) q.v = climbGo, sound(S_LAND, q.p, .3f, 1.3f);
                return;
            }
        }
        const bool under = person && q.crouch > .1f && !w->room(q.p, .2f, q.p.y + 1.15f, q.p.y + 1.75f); // no room to stand up
        q.crouch = approach(q.crouch, (c.crouch && q.ground) || slideT > 0 || under ? 1.0f : 0.0f, DT * 7);
        vec3 fw = aimDir(q.yaw, 0), rt = V(-fw.z, 0, fw.x), want = fw * c.fwd + rt * c.side;
        float l = len(want);
        if (l > 1) want = want * (1 / l);
        const bool sprint = sprints(q);
        float sp = sprint ? 7.7f * (person && ups[U_LEGS] ? 1.1f : 1) : c.aim ? 3.1f : 5.2f;
        sp *= 1 - .5f * q.crouch;
        const float legs = ARMY[q.crew].speed * (q.job == J_HEAVY || q.job == J_SHIELD ? .94f : 1) * (q.job == J_RIFLE && q.active > 0 ? 1.3f : 1) * (person ? pk(PK_RUN) : 1);
        sp *= legs;
        want = want * (sp * own(q, F_WALK));
        float grip = q.ground ? person ? feel[F_GRIP] : 13.0f : 2.6f;
        if (person) { // crouch while you run: down on one leg, fast at first
            const float full = 7.7f * (ups[U_LEGS] ? 1.1f : 1) * legs * feel[F_WALK], now = flat(q.v);
            if (!c.crouch) slid = false;
            if (c.crouch && !slid && q.ground) {
                slid = true;
                if (slideT <= 0 && now > full * .78f) {
                    const float s = slideWait <= 0 ? tmax(now, full * 1.28f) : now; // no faster and faster by doing it again and again
                    q.v.x *= s / now, q.v.z *= s / now, slideT = 1, sound(S_DIRT, q.p, .9f, .6f);
                }
            }
        }
        const bool slides = person && slideT > 0;
        if (slides) {
            float s = flat(q.v);
            vec3 d = V(q.v.x, 0, q.v.z) * (1 / tmax(s, .01f));
            const vec3 dn = w->normalAt(q.p.x, q.p.z);
            d = norm(d + want * (.16f * DT)); // you can lean it a little to one side
            s -= 7 / feel[F_SLIDE] * DT;
            if (q.p.y < w->heightAt(q.p.x, q.p.z) + .1f) s += 16 * dn.y * (dn.x * d.x + dn.z * d.z) * DT; // further down a slope, not far up one
            s = tmin(s, 15.0f), q.v.x = d.x * s, q.v.z = d.z * s;
            if (tick % 4 == 0) spark(q.p + V(0, .1f, 0), V(R(-.5f, .5f), R(.3f, .9f), R(-.5f, .5f)), .6f, .10f, .55f, V(.60f, .52f, .40f), .30f, 3, 0, 2);
            if (s < 3.4f || !c.crouch || !q.ground) slideT = 0, slideWait = 1;
        } else q.v.x += (want.x - q.v.x) * tmin(1.0f, grip * DT), q.v.z += (want.z - q.v.z) * tmin(1.0f, grip * DT);
        bool leap = c.jump && q.ground && !q.was;
        if (person) {
            leapT = c.jump && !q.was ? .13f : leapT - DT, airT = q.ground ? 0 : airT + DT;
            if (q.ground) leapt = false;
            leap = leapT > 0 && (q.ground || (airT < .10f && !leapt && q.v.y < .5f));
            if (leap) leapT = 0, leapt = true;
        }
        if (leap && slides) slideT = 0, slideWait = 1;
        if (leap) q.v.y = 5.6f, q.ground = false, sound(S_JUMP, q.p, .35f);
        else if (q.job == J_JUMP && c.jump && !(person && jetWait) && !q.ground && q.fuel > 0 && q.v.y < 5.5f) {
            q.v.y += (16 + 9) * DT, q.fuel -= DT / (person && ups[U_FUEL] ? 2.4f : 1.8f);
            q.v.x += want.x * .8f * DT, q.v.z += want.z * .8f * DT;
            if (tick % 3 == 0) spark(q.p + V(0, 1.1f, 0) - fw * .25f, V(R(-.5f, .5f), -5, R(-.5f, .5f)), .28f, .13f, .05f, V(.5f, .85f, 1), 1, 0, 2);
            if (tick % 9 == 0) sound(S_BURN, q.p, .45f, R(.9f, 1.1f), q.v);
        }
        if (q.ground) q.fuel = tmin(1.0f, q.fuel + DT * .55f);
        q.was = c.jump;
        q.v.y -= 16 * DT;
        if (i == me && hookT > 0) { // the rope pulls
            const vec3 to = hookAt - (q.p + V(0, 1.2f, 0));
            hookT -= DT, q.v = mix(q.v, norm(to) * 21, .16f), q.ground = false, airT = 9, leapt = true;
            if (len(to) < 1.7f) hookT = 0, q.v = norm(to) * 4 + V(0, 5.5f, 0);
        }
        vec3 n = w->normalAt(q.p.x, q.p.z);
        vec3 p = q.p + q.v * DT;
        if (!person) { // bodies keep out of each other; people are not pushed about, bots make room for them
            vec3 out = V(0, 0, 0);
            for (int e = 0; e < CREWS; e++)
                eachOf(e, q.old, 0, [&](const Body& b) {
                    vec3 a = q.old - b.p;
                    float z = a.x * a.x + a.z * a.z;
                    const float room = f[b.k].goal == q.goal || f[b.k].crew != q.crew ? .85f : .5f; // whoever goes somewhere else is let through, or a doorway fills up from both sides
                    if (b.k == i || z > room * room || fabsf(a.y) > 1.5f || !f[b.k].alive) return;
                    if (z < 1e-4f) a = V(sinf(i * 2.4f), 0, cosf(i * 2.4f)), z = 1; // exactly on top of each other
                    float l = sqrtf(z);
                    out += V(a.x, 0, a.z) * ((room - tmin(l, room * .8f)) / l);
                });
            if (me >= 0 && f[me].alive && f[me].ride < 0 && f[me].crew == q.crew) { // your own side does not stand in your face
                const vec3 a = V(q.old.x - f[me].old.x, 0, q.old.z - f[me].old.z);
                const float z = flat(a);
                if (z < 1.9f && z > .02f && fabsf(q.old.y - f[me].old.y) < 1.5f) out += a * ((1.9f - z) / z);
            }
            float l = flat(out);
            if (l > .01f) p += out * (tmin(l * 5, 3.0f) / l * DT);
        }
        vec3 carried = V(0, 0, 0);
        const float roof = m.empty() ? -1e9f : bump(i, p, carried);
        if (person || made.empty() || !throughOwn(q, p)) w->shove(p, .36f, 1.8f); // bots step through what their own side has built
        if (q.at >= 0 && hold[q.at].owner != q.crew && w->site[q.at].home != q.crew) { // the doors of a spawn room know who you are
            const Box& r_ = w->site[q.at].room;
            if (World::inside(r_, p + V(0, 1, 0), .35f)) {
                if (!World::inside(r_, q.p + V(0, 1, 0), .35f)) p.x = q.p.x, p.z = q.p.z, q.v.x = q.v.z = 0;
                else { // it changed hands while somebody was in it: out of the nearest door
                    vec3 out = r_.c;
                    for (const auto& d : w->site[q.at].field) if (flat(d.c - p) < flat(out - p) || flat(out - r_.c) < .1f) out = d.c;
                    const vec3 o = norm(V(out.x - r_.c.x, 0, out.z - r_.c.z));
                    p.x = out.x + o.x * 1.2f, p.z = out.z + o.z * 1.2f;
                }
            }
        }
        if (q.v.y > 0) {
            float top = w->ceilAt(q.p, 1.8f);
            if (p.y + 1.8f > top) p.y = tmin(p.y, tmax(q.p.y, top - 1.8f)), q.v.y = 0;
        }
        float fl = w->floorAt(V(p.x, tmax(p.y, q.p.y), p.z), .36f), land = w->heightAt(p.x, p.z);
        if (fl <= land + .02f && n.y < .60f && land > q.p.y + .002f && q.ground) { // too steep to walk up
            vec3 dn = norm(V(n.x, 0, n.z));
            float up = q.v.x * dn.x + q.v.z * dn.z;
            if (up < 0) q.v.x -= dn.x * up, q.v.z -= dn.z * up;
            p = q.p + V(dn.x, 0, dn.z) * (2 * DT);
            fl = w->floorAt(V(p.x, q.p.y, p.z), .36f);
        }
        fl = tmax(fl, roof);
        const float vy = q.v.y;
        if (p.y <= fl || (q.ground && vy <= 0 && p.y < fl + .45f)) {
            if (!q.ground && vy < -14) q.fall = (-vy - 14) * 11, sound(S_LAND, p, .8f, .8f);
            else if (!q.ground && vy < -4) sound(S_LAND, p, .4f);
            const float down = flat(p - q.p) * (fl > land + .02f ? .8f : 1.5f) + .035f; // your eyes glide down steps as they glide up them
            p.y = q.ground && fl > p.y && fl - q.p.y > .15f ? tmin(fl, q.p.y + 5 * DT) : person && q.ground && q.p.y - fl > down ? q.p.y - down : fl;
            q.v.y = 0, q.ground = true;
        } else q.ground = false;
        const float gone = flat(p - q.p - carried);
        q.p = p;
        if (person) lastAt = p;
        if (slides && gone / DT < flat(q.v) * .4f) slideT = 0, slideWait = 1, q.v.x *= .2f, q.v.z *= .2f; // against a wall
        q.pace = lerpf(q.pace, gone / DT, .2f);
        float was = q.stride;
        if (!slides) q.stride += gone * (sprint ? 1.75f : 2.1f);
        if (q.ground && (int)(q.stride / PI) != (int)(was / PI) && q.pace > 1.5f && (i == me || len(q.p - ear) < 30)) sound(S_STEP, q.p, i == me ? .28f : .22f, R(.8f, 1.2f), q.v);
    }
    void hands_(int i, bool sprint) {
        Fighter& q = f[i];
        const Ctl& c = q.c;
        int gun = gunOf(q, q.slot);
        if (q.safe > 0 && (c.fire || c.nade || c.power || c.knife)) q.safe = 0;
        if (i == me && hookT > 0 && c.jump && !q.was) hookT = 0;
        if (c.slot >= 0 && has(q, c.slot) && c.slot != q.slot) {
            q.slot = c.slot, gun = gunOf(q, q.slot), q.swap = .34f * weight(gun) * tune(q, gun, T_HANDLE), q.reload = 0, q.fired = true;
            if (i == me) press = 0, load = kept[q.slot] > 0, tell(S_SWAP, .5f); // what was begun goes on
        }
        const Gun& g = GUN[gun];
        const bool person = q.person, pump = (g.trait & TR_PUMP) != 0, bolted = (g.trait & TR_BOLT) != 0;
        q.cool = tmax(-DT, q.cool - DT), q.swap -= DT, q.nadeCool -= DT, q.tube -= DT; // what is left of a tick counts for the next shot
        q.bloom = approach(q.bloom, 0, DT * 3.2f);
        const bool climbs = i == me && climbT > 0;
        if (climbs) q.swap = tmax(q.swap, .10f); // both hands on the wall
        if (i == me) q.rest = !climbs && !sprint && leans(q) ? tmin(1.0f, tmax(0.0f, q.rest) + DT * 7) : q.rest - DT * 7;
        if (sprint || q.reload > 0 || q.swap > 0) q.salvo = 0;
        if (i == me && c.fire && !q.fired && q.reload > 0 && q.ammo[q.slot] > 0 && (pump || !kept[q.slot])) q.reload = 0, load = false; // a pull of the trigger stops it, as long as the gun can fire
        if (q.reload > 0 && !climbs) {
            const float all = reloadOf(q, gun), a = 1 - q.reload / all, full = magOf(q, q.slot);
            q.reload -= DT;
            const float b = 1 - q.reload / all;
            float& have = q.ammo[q.slot];
            if (i == me) { // each move of it counts, and can be heard, when the hands make it
                int& k = kept[q.slot];
                auto now = [&](float x) { return a < x && b >= x; };
                if (now(.14f)) {
                    tell(S_MAGOUT, .6f);
                    if (!pump) have = tmin(have, 1.0f), k = 1; // the one in the barrel stays
                }
                if (pump) {
                    for (float x : { .30f, .42f, .54f, .66f })
                        if (now(x)) tell(S_MAGIN, .45f, 1.25f * R(.96f, 1.04f)), have = tmin(full, have + ceilf(full / 4));
                } else if (now(.60f)) {
                    tell(S_MAGIN, .75f), k = loadEmpty ? 2 : 0;
                    if (!loadEmpty) have = full;
                }
                if (now(.84f) && loadEmpty) tell(pump || bolted ? S_PUMP : S_BOLT, .7f), have = full, k = 0;
                if (now(.68f) && !loadEmpty) q.reload = all * .12f; // one was still in the barrel: no need to work the bolt
            }
            if (q.reload <= 0) {
                have = full;
                if (q.held >= 0 && q.slot == 0) q.clips--;
                if (q.slot == SL_TUBE) beltOf(q, GD_ROCKET)--;
                if (i == me) kept[q.slot] = 0;
            }
        }
        if (i == me) {
            press -= DT, sinceShot += DT;
            ready = sprint ? feel[F_READY] * weight(gun) : tmax(0.0f, ready - DT);
            if (c.fire && !q.fired) press = .16f + clampf(tmax(ready, tmax(q.cool, q.swap)), 0, 1.0f); // longer while the gun is on its way up or between two shots
            eyeT = c.aim && q.reload <= 0 && q.swap <= 0 ? tmin(1.0f, eyeT + DT * pk(PK_AIM) / (feel[F_AIM] * weight(gun) * tune(q, gun, T_HANDLE))) : 0;
            if (sinceShot > .30f) burst = 0;
        }
        if (gun == G_TOOL) {
            if (c.fire && q.swap <= 0) tool(i);
        } else if (g.trait & TR_BATON) {
            if (c.fire && q.cool <= 0 && q.swap <= 0 && !climbs) q.cool = 1 / (g.rate * tune(q, gun, T_RATE)), zap(i, gun);
        } else {
            const bool last = q.held >= 0 && q.slot == 0 && q.clips <= 0; // a gun from the ground, and nothing left to put in
            if (last && q.ammo[0] <= 0) shed(q);
            const bool dry = q.slot == SL_TUBE && beltOf(q, GD_ROCKET) <= 0; // rockets come back with time
            const bool room = q.ammo[q.slot] < magOf(q, q.slot) && !last && !dry;
            if (i == me) load = (load || c.reload) && room && q.reload <= 0;
            if (((i == me ? load : c.reload) && room) || (q.ammo[q.slot] <= 0 && !dry))
                if (q.reload <= 0 && q.cool <= 0 && (i != me || (q.swap <= 0 && q.knife <= .35f && !climbs))) {
                    q.reload = reloadOf(q, gun);
                    if (i == me) { // goes on where it was left; a shotgun only takes as many shells as are missing
                        const int k = kept[q.slot], n = (int)ceilf((magOf(q, q.slot) - q.ammo[q.slot]) / ceilf(magOf(q, q.slot) / 4));
                        loadEmpty = q.ammo[q.slot] <= 0;
                        q.reload *= 1 - (pump ? n < 4 ? .22f + .12f * (4 - n) : 0.0f : k == 2 ? .64f : k == 1 ? .26f : 0.0f);
                    }
                }
            const bool pull = q.salvo > 0 || (i == me ? (g.hold ? c.fire : press > 0) : c.fire && (g.hold || !q.fired));
            if (pull && q.cool <= 0 && q.reload <= 0 && q.swap <= 0 && !sprint && (i != me || ready <= 0) && q.ammo[q.slot] > 0) {
                float pause = 1 / (g.rate * tune(q, gun, T_RATE) * own(q, F_RATE) * (person ? pk(PK_RATE) : 1));
                if (g.trait & TR_BURST) q.salvo = q.salvo > 0 ? q.salvo - 1 : 2, pause *= 7.3f * (q.salvo > 0 ? 1 / 15.0f : .28f); // three at once, then a breath
                q.cool += pause, q.ammo[q.slot] -= 1;
                if (q.ammo[q.slot] <= 0) q.salvo = 0;
                vec3 d = aimDir(q.yaw, q.pitch), from = ahead(q, d, .45f);
                const int part = barrelOf(q);
                fire(gun, from, d, i, q.crew, -1, spreadOf(q, gun, i == me ? eyeT >= 1 : c.aim), (part == 1 + A_SUPP ? .9f : 1) * tune(q, gun, T_DMG) * own(q, F_DMG), (part == 1 + A_LONG ? 1.3f : 1) * own(q, F_SPEED));
                q.bloom = tmin(q.bloom + .28f, 2.0f);
                if ((q.job == J_RECON || q.job == J_SABO) && q.active > 0) q.active = tmin(q.active, .2f);
                if (!quiet && !(g.trait & TR_NOCASE) && len(q.p - ear) < 25) { // the empty case, out to the right
                    const vec3 rt = V(-cosf(q.yaw), 0, sinf(q.yaw)), up = V(0, 1, 0);
                    spark(from + d * .26f + rt * (i == me && c.aim ? .045f : .19f) - up * (i == me && c.aim ? .075f : .13f), rt * R(1.8f, 2.8f) + up * R(1.6f, 2.6f) + q.v + d * R(-.5f, .3f), 1.0f, pump || g.splash > 0 ? 1.4f : g.heft > 1.15f ? 1.0f : g.heft < .84f ? .5f : .7f, 1, V(1, 1, 1), 1, 8, 0, .3f, -13);
                }
                if (i == me) {
                    // it climbs, less with the first shot, and wanders to the sides on a path that is always the same for a gun
                    const float k = g.kick * (c.aim ? .8f : 1) * (part == 1 + A_COMP ? .55f : 1) * tune(q, gun, T_KICK) / pk(PK_RECOIL) * (1 - .2f * q.crouch) * (q.rest > 0 ? .5f : 1);
                    kickP += k * feel[F_CLIMB] * .0125f * (burst ? tmin(1.15f, .85f + burst * .05f) : .8f) * R(.92f, 1.08f), kickY += k * feel[F_SIDE] * .0062f * (sinf(burst * .62f + gun * 1.7f) + R(-.35f, .35f));
                    burst++, sinceShot = 0, press = 0, shake = tmax(shake, tmin(.34f, .10f + g.kick * .07f) * sqrtf(feel[F_SHAKE])); // what is seen goes with its square
                    if (!(g.trait & TR_NOCASE)) tell(S_CASE, .16f, R(.9f, 1.15f), R(.45f, .6f));
                    if (pump || (bolted && g.mag > 1)) tell(S_PUMP, .6f, 1, bolted ? .34f : .16f);
                    if (part != 1 + A_SUPP && !(g.trait & (TR_AIR | TR_HUSH))) spark(from + d * .55f - V(0, .06f, 0), d * 2.5f + V(0, .4f, 0), .45f, .05f, .30f, V(.62f, .60f, .57f), .13f, 3, 0, 5);
                    if (q.ammo[q.slot] <= 0) tell(S_EMPTY, .5f, .8f, .03f);
                }
            } else if (c.fire && !q.fired && i == me && (q.reload > 0 || sprint)) tell(S_EMPTY, .25f);
        }
        q.fired = c.fire;
        if (c.under && g.trait & TR_TUBE && q.tube <= 0 && q.reload <= 0 && q.swap <= 0 && !sprint && !climbs) { // the grenade under the barrel
            const vec3 d = aimDir(q.yaw, q.pitch);
            q.tube = 4, fire(G_KIT0 + KD_GRENADES * 3 + g.army, ahead(q, d, .45f), d, i, q.crew, -1, .4f);
            if (i == me) kickP += .03f, shake = tmax(shake, .25f), sinceShot = 0;
        }
        q.knife -= DT;
        if (c.knife && q.knife <= 0) stab(i);
        // what hangs on the belt: it comes back with time, at a base of your own x3 as fast
        const float refill = DT * (q.at >= 0 && hold[q.at].owner == q.crew ? 3 : 1);
        if (!range && q.nades < GADGET[q.gad].many + (person && ups[U_POCKETS] && q.gad <= GD_ROCKET ? 2 : 0) && (q.back += refill) > GADGET[q.gad].back) q.back = 0, q.nades++;
        if (q.gad2 >= 0 && q.nades2 < GADGET[q.gad2].many && (q.back2 += refill) > GADGET[q.gad2].back) q.back2 = 0, q.nades2++;
        if ((c.nade || c.nade2) && !range && q.nadeCool <= 0) gadget(i, c.nade2 ? 1 : 0);
        if (c.nade && range && q.nades > 0 && q.nadeCool <= 0) {
            static const float FUSE[THROWS] = { 2.2f, 1.3f, 1.4f, 4, 8 };
            const int kind = i == me ? toss : TH_FRAG;
            q.nades--, q.nadeCool = 1.2f;
            vec3 d = aimDir(q.yaw, clampf(q.pitch + .18f, -1.4f, 1.4f));
            nade.push_back({ ahead(q, d, .6f), d * (kind == TH_MINE ? 6.0f : 19.0f) + q.v * .6f, i, q.crew, FUSE[kind], kind });
            sound(S_JUMP, q.p, .4f, 1.5f);
        }
        // the ability of each class
        const Army& A = ARMY[q.crew];
        q.power = tmax(0.0f, q.power - DT * (person && ups[U_FUEL] ? 1.33f : 1) * (person ? pk(PK_WAIT) : 1));
        if (q.active > 0) q.active -= DT;
        if (c.power && q.power <= 0) {
            const float last = TRADE[q.job].last * A.last, wait = TRADE[q.job].wait * A.wait;
            if (q.job == J_RIFLE) q.active = last, q.power = wait, sound(S_SKIN, q.p, .5f, 1.3f);
            if (q.job == J_RECON) q.active = last, q.power = wait, sound(S_FADE, q.p, .6f);
            if (q.job == J_JUMP) q.v = aimDir(q.yaw, tmax(.12f, q.pitch)) * 15 + V(0, 2, 0), q.ground = false, q.p.y += .1f, q.power = wait, sound(S_BURN, q.p, 1, .7f);
            if (q.job == J_HEAVY) q.shield = maxShield(q) + 90, q.active = last, q.power = wait, sound(S_SKIN, q.p, .7f);
            if (q.job == J_SABO) q.active = last, q.power = wait, sound(S_FADE, q.p, .4f, .7f);
            if (q.job == J_SHIELD && plant(i, last)) q.power = wait;
            if (q.job == J_CREWMAN) q.active = last, q.power = wait, sound(S_MEND, q.p, .7f, .7f);
            if (q.job == J_MASON) q.active = last, q.power = wait, sound(S_CLANG, q.p, .6f, 1.3f);
            if (q.job == J_MEDIC) {
                q.power = wait, sound(S_MEND, q.p, .9f, .8f);
                spark(q.p + V(0, .3f, 0), V(0, 0, 0), .6f, 1, 9, V(.35f, 1, .8f), .7f, 1, 1.4f);
                eachOf(q.crew, q.p, 9, [&](const Body& b) {
                    const int k = b.k;
                    Fighter& e = f[k];
                    if (e.crew != q.crew || len(e.p - q.p) > 9 || !e.alive || (k != i && !w->clear(eye(q), e.p + V(0, 1, 0)))) return;
                    if (e.hp < 70 && k != i) mended(i, 15);
                    e.hp = tmin((float)hpMax(e), e.hp + 55);
                });
            }
            if (q.job == J_ENGI) {
                vec3 at = q.p + aimDir(q.yaw, 0) * 1.6f;
                at.y = w->floorAt(at + V(0, .6f, 0), .3f);
                bool built = false;
                if (fabsf(at.y - q.p.y) < 1.2f && w->clear(q.p + V(0, .9f, 0), at + V(0, .9f, 0))) {
                    int k = -1;
                    for (size_t j = 0; j < s.size(); j++)
                        if (s[j].alive && s[j].owner == i) k = (int)j; // the old one is packed up
                    for (size_t j = 0; j < s.size() && k < 0; j++)
                        if (!s[j].alive) k = (int)j;
                    for (size_t j = 0; j < s.size() && k < 0 && i == me; j++)
                        if (s[j].crew == q.crew) k = (int)j; // never turned away because bots have put up too many
                    if (k >= 0) s[k] = Sentry(), s[k].alive = true, s[k].crew = q.crew, s[k].owner = i, s[k].p = at, s[k].yaw = q.yaw, s[k].hp = 260, q.power = wait, built = true, sound(S_SKIN, at, .7f, 1.4f);
                }
                if (!built && i == me) tell(S_NO, .5f), announce(q.crew, "NO ROOM FOR A SENTRY HERE");
            }
        }
        if (i == me) borrowed(c);
        works_(i);
    }
    bool plant(int i, float last) { // a shield bearer's wall of light
        const Fighter& q = f[i];
        vec3 at = q.p + aimDir(q.yaw, 0) * 1.7f;
        at.y = w->floorAt(at + V(0, .8f, 0), .3f);
        if (fabsf(at.y - q.p.y) > 1.3f) return false;
        for (size_t k = 0; k < screen.size(); k++) if (screen[k].by == i) screen[k] = screen.back(), screen.pop_back(), k--;
        screen.push_back({ at, q.yaw, 900, last, q.crew, i, 0 }), sound(S_SKIN, at, .8f, .8f);
        return true;
    }
    static const int TH_SENSOR = THROWS; // thrown like the others, but it is not one of the range's
    struct Nade {
        vec3 p, v;
        int by, crew;
        float t;
        int kind = TH_FRAG;
    };
    std::vector<Nade> nade;
    bool leans(const Fighter& q) const { // is there cover in front of you, just below your eyes, to lay the gun on?
        if (!q.ground || q.pace > 1.6f || fabsf(q.pitch) > .6f) return false;
        const vec3 e = eye(q), fw = aimDir(q.yaw, 0);
        for (float far_ : { .45f, .65f, .9f }) {
            const vec3 a = q.p + fw * far_;
            for (int id : w->cell(a.x, a.z)) {
                const Box& b = w->box[id];
                const float y = b.c.y + b.h.y;
                if (y < e.y - .75f || y > e.y - .05f) continue;
                const vec3 o = World::toBox(b, a - b.c);
                if (fabsf(o.x) < b.h.x && fabsf(o.z) < b.h.z) return true;
            }
        }
        return false;
    }
    void zap(int i, int gun) { // the shock baton
        Fighter& q = f[i];
        const vec3 e = eye(q), d = aimDir(q.yaw, q.pitch);
        const float k = tune(q, gun, T_DMG) * own(q, F_DMG);
        sound(S_JUMP, q.p, .5f, 1.5f);
        if (i == me) sinceShot = 0, shake = tmax(shake, .12f);
        int who = -1;
        float b = 2.6f;
        for (int c = 0; c < CREWS; c++)
            if (c != q.crew) eachOf(c, q.p, 3, [&](const Body& z) {
                const Fighter& o = f[z.k];
                if (!o.alive || o.ride >= 0) return;
                const vec3 to = o.p + V(0, 1.1f, 0) - e;
                const float l = len(to);
                if (l < b && dot(to, d) > l * .6f && w->clear(e, e + to)) b = l, who = z.k;
            });
        vec3 at = e + d * 1.4f;
        if (who >= 0) at = f[who].p + V(0, 1.2f, 0), f[who].stun = tmax(f[who].stun, 1.2f), wound(who, GUN[gun].dmg * k, i, gun, q.p);
        else
            for (Sentry& o : s)
                if (o.alive && o.crew != q.crew && len(o.p + V(0, .6f, 0) - e) < 2.8f && dot(norm(o.p + V(0, .6f, 0) - e), d) > .6f) { at = o.p + V(0, .7f, 0), chip(o, GUN[gun].dmg * k, i), who = 0; break; }
        sound(S_ZAP, at, who >= 0 ? 1 : .35f, R(.9f, 1.1f));
        for (int j = 0; j < (who >= 0 ? 16 : 3); j++) spark(at, V(R(-4, 4), R(-2, 4), R(-4, 4)), R(.08f, .25f), .05f, .01f, V(.55f, .8f, 1), 1, 0, 4, 2);
    }
    void dazzle(vec3 p) { // a flash: whoever sees it can do nothing for 4 seconds
        sound(S_BOOM, p, .7f, 1.9f);
        spark(p, V(0, 0, 0), .18f, 2, 5, V(1, 1, 1), 1, 0, 5);
        for (int k = 0; k < 14; k++) spark(p, V(R(-9, 9), R(0, 9), R(-9, 9)), R(.2f, .5f), .05f, .01f, V(1, 1, .9f), 1, 0, 4, 2);
        each(p, 13, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || q.ride >= 0) return;
            const vec3 e = eye(q);
            if (len(e - p) > 12 || !w->clear(p + V(0, .15f, 0), e) || smoked(p, e)) return;
            if (i != me) { q.stun = 4; return; }
            const float see = dot(norm(p - e), aimDir(q.yaw, q.pitch));
            if (see > .2f) blind = 1.6f;
        });
    }
    void hitTank(int k, vec3 at, float dmg, int by, int gun) { dent(k, dmg, by, gun, at); }
    void traps() {
        for (size_t i = 0; i < trap.size(); i++) {
            Trap q = trap[i];
            trap[i].t += DT;
            bool go = false;
            int craft = -1;
            if (q.t > .8f) {
                for (int c = 0; c < CREWS && !go; c++)
                    if (c != q.crew) eachOf(c, q.p, 2, [&](const Body& b) { go = go || (f[b.k].alive && f[b.k].ride < 0 && len(f[b.k].p - q.p) < 1.3f); });
                for (size_t k = 0; k < m.size() && craft < 0; k++)
                    if (m[k].alive && m[k].crew != q.crew && !isAir(m[k].kind) && fabsf(m[k].p.y - q.p.y) < 4 && gapTo(m[k], q.p + V(0, .4f, 0)) < .6f) craft = (int)k, go = true;
            }
            if (!go && q.t < 120) continue;
            trap[i] = trap.back(), trap.pop_back(), i--;
            if (!go) continue;
            boom(q.p + V(0, .2f, 0), 1.5f);
            if (craft >= 0) hitTank(craft, q.p, 600, q.by, G_MINE);
            blast(q.p + V(0, .3f, 0), GUN[G_MINE].splash, GUN[G_MINE].blast, q.by, q.crew, G_MINE);
        }
        for (size_t i = 0; i < cloud.size(); i++) {
            Cloud& q = cloud[i];
            if ((q.t += DT) < 7 && tick % 4 == 0) spark(q.p + V(R(-1.8f, 1.8f), R(.2f, 2.4f), R(-1.8f, 1.8f)), V(R(-.3f, .3f), R(0, .25f), R(-.3f, .3f)), 2.2f, 1.1f, 2.5f, V(.70f, .71f, .72f) * R(.85f, 1.05f), .85f, 3, 0, .5f);
            if (q.t > 8) cloud[i] = cloud.back(), cloud.pop_back(), i--;
        }
        for (size_t i = 0; i < drop.size(); i++)
            if ((drop[i].t -= DT) <= 0) drop[i] = drop.back(), drop.pop_back(), i--;
    }
    void stab(int i) { // 70 from the front, 500 in the back
        Fighter& q = f[i];
        if (i == me && q.reload > 0) load = true; // the reload goes on after it
        q.knife = .8f, q.reload = 0, q.active = q.job == J_RECON ? tmin(q.active, .2f) : q.active;
        sound(S_JUMP, q.p, .5f, 1.9f);
        const vec3 e = eye(q), d = aimDir(q.yaw, q.pitch);
        int best = -1;
        float b = 2.4f;
        for (int c = 0; c < CREWS; c++)
            if (c != q.crew) eachOf(c, q.p, 3, [&](const Body& z) {
                const Fighter& o = f[z.k];
                if (!o.alive || o.ride >= 0) return;
                const vec3 to = o.p + V(0, 1.1f, 0) - e;
                const float l = len(to);
                if (l < b && dot(to, d) > l * .55f && w->clear(e, e + to)) b = l, best = z.k;
            });
        if (best < 0) return;
        const bool back = fabsf(wrapAngle(f[best].yaw - q.yaw)) < 1.1f;
        const vec3 at = f[best].p + V(0, 1.2f, 0);
        sound(S_DIRT, at, 1, .7f), spark(at, -d, .25f, .1f, .3f, mix(V(1, 1, 1), CREWCOL[f[best].crew], .6f), .9f, 0, 1.6f);
        wound(best, back ? 500.0f : 70.0f, i, G_KNIFE, q.p);
    }
    // ---- support from the sky
    vec3 pointed(float most) const { // the ground you look at
        const Fighter& q = f[me];
        const vec3 e = q.ride >= 0 ? m[q.ride].p + V(0, CRAFT[m[q.ride].kind].half.y * 2 + 2, 0) : eye(q), d = aimDir(q.yaw, q.pitch) * most;
        vec3 p = e + d * (w->cast(e, d) * .995f);
        p.y = w->floorAt(p + V(0, .3f, 0), .3f);
        return p;
    }
    int storeNear(vec3 p, int crew) const { // the own base that pays for what you call
        int b = camp(crew);
        for (int i = 0; i < w->bases; i++) if (hold[i].owner == crew && flat(w->site[i].p - p) < flat(w->site[b].p - p)) b = i;
        return b;
    }
    bool called(int k) const { return hold[storeNear(f[me].p, f[me].crew)].store >= CALL[k].cost && callWait <= 0 && (calls >> k & 1); }
    void call(int k) {
        if (!called(k)) { tell(S_NO, .5f); return; }
        const int crew = f[me].crew;
        static const float WAIT[CALLS] = { 75, 45, 60 };
        hold[storeNear(f[me].p, crew)].store -= CALL[k].cost, callWait = WAIT[k], tell(S_SKIN, .5f, 1.3f), did(O_SUPPORT);
        if (k == B_SCAN) { scan = 20, announce(crew, "SCAN RUNNING"); return; }
        if (k == B_SHELLS) sup.push_back({ k, me, crew, 12, pointed(260), 2.6f }), announce(crew, "SHELLS ON THE WAY");
        if (k == B_POD) sup.push_back({ k, me, crew, 0, pointed(40), -2.2f }), announce(crew, "SUPPLY POD COMING DOWN");
    }
    float podHeight(const Support& q) const { return q.t < 0 ? q.t * q.t * 24 : 0; } // it falls from 116 m and brakes
    void supports() {
        for (int c = 0; c < CREWS; c++) // every side's own guns: a few shells on the outskirts of what it attacks
            if ((shellT[c] -= DT) < 0) {
                shellT[c] = R(24, 44);
                const Site& st = w->site[aim_[c][R() < .6f ? 0 : 1]];
                if (st.home >= 0) continue;
                const float a = R() * 2 * PI, d = R(20, 95);
                sup.push_back({ B_SHELLS, -1, c, 6, V(st.p.x + sinf(a) * d, st.p.y, st.p.z + cosf(a) * d), .5f });
            }
        for (size_t i = 0; i < sup.size(); i++) {
            Support& q = sup[i];
            if (q.kind == B_TOWER) { // a hall of steel, burning, out of the sky
                q.t -= DT;
                const vec3 at = q.p + V(.25f, 1, .1f) * (tmax(0.0f, q.t) * 190);
                for (int k = 0; k < 3; k++) spark(at + V(R(-6, 6), R(-6, 6), R(-6, 6)), V(R(-3, 3), 9, R(-3, 3)), R(1.5f, 3), 4, 11, k ? V(.12f, .11f, .10f) : V(1, .5f, .2f), .8f, 3, k ? 0.0f : 3.0f, 1);
                if (tick % 20 == 0) sound(S_FLY, mix(ear, at, .2f), 1.5f, .35f);
                if (q.t > 0) continue;
                const Support o = q;
                sup[i] = sup.back(), sup.pop_back(), i--;
                for (int k = 0; k < 14; k++) { const float a = R() * 2 * PI, d = sqrtf(R()) * 26; boom(o.p + V(sinf(a) * d, R(0, 5), cosf(a) * d), R(2.5f, 6)); }
                blast(o.p + V(0, 2, 0), GUN[G_TOWER].splash, GUN[G_TOWER].blast, o.by, o.crew, G_TOWER), land()->crush(o.p, 24), shake = tmax(shake, clampf(1.3f - flat(o.p - ear) / 500, 0, 1));
                continue;
            }
            if (q.kind == B_SHELLS) {
                if ((q.t -= DT) > 0) continue;
                q.t = R(.28f, .6f);
                const float a = R() * 2 * PI, d = sqrtf(R()) * 13;
                vec3 p = V(q.p.x + sinf(a) * d, 0, q.p.z + cosf(a) * d);
                p.y = tmax(w->heightAt(p.x, p.z), q.p.y - 30);
                p = p + V(0, 90, 0), p = p + V(0, -90, 0) * w->cast(p, V(0, -90, 0)) + V(0, .2f, 0);
                boom(p, 1.9f), blast(p, GUN[G_SHELLS].splash, GUN[G_SHELLS].blast * (q.by < 0 ? .7f : 1), q.by, q.crew, G_SHELLS);
                spark(p + V(0, 34, 0), V(0, -60, 0), .3f, .25f, .25f, V(1, .7f, .35f), 1, 0, 3, 0);
                if (--q.left > 0) { if (q.left % 3 == 0) sound(S_WHIZ, q.p + V(0, 8, 0), 1.6f, .35f); continue; }
            } else {
                const float was = q.t;
                q.t += DT;
                if (q.t < 0) {
                    if (tick % 3 == 0) spark(q.p + V(0, podHeight(q), 0), V(R(-1, 1), -9, R(-1, 1)), .5f, .5f, 1.4f, V(1, .6f, .25f), 1, 0, 2.2f);
                    continue;
                }
                if (was < 0) {
                    sound(S_CLANG, q.p, 1.4f, .7f);
                    for (int k = 0; k < 16; k++) spark(q.p + V(0, .2f, 0), V(R(-5, 5), R(.3f, 1.5f), R(-5, 5)), R(.8f, 1.8f), .5f, 2.4f, V(.42f, .37f, .30f), .5f, 3, 0, 2.5f, .3f);
                }
                const bool beat = tick % 60 == 0;
                eachOf(q.crew, q.p, 7, [&](const Body& b) {
                    Fighter& e = f[b.k];
                    if (!e.alive || flat(e.p - q.p) > 7) return;
                    e.hp = tmin((float)hpMax(e), e.hp + 22 * DT), e.shield = tmin(maxShield(e), e.shield + 14 * DT);
                    if (beat && b.k == me) {
                        if (e.nades < GADGET[e.gad].many) e.nades++, tell(S_MAGIN, .5f);
                    }
                    if (beat && q.by == me && b.k != me && e.hp < 95) earn(me, 5, "SUPPLIED");
                });
                if (q.t < 40) continue;
            }
            sup[i] = sup.back(), sup.pop_back(), i--;
        }
    }
    void tool(int i) {
        Fighter& q = f[i];
        const float k = (q.person && ups[U_TOOL] ? 1.5f : 1) * DT;
        vec3 e = eye(q), d = aimDir(q.yaw, q.pitch), at = e + d * 2;
        bool did = false;
        if (q.job == J_MEDIC) {
            int best = -1;
            float b = .80f;
            eachOf(q.crew, q.p, 8, [&](const Body& z) {
                const int j = z.k;
                const Fighter& o = f[j];
                if (j == i || o.crew != q.crew || o.ride >= 0 || (!o.alive && leaveMe(j)) || (o.alive ? o.hp >= hpMax(o) : o.body < 1)) return;
                vec3 to = o.p + V(0, o.alive ? 1.0f : .3f, 0) - e;
                float l = len(to), a = dot(to, d) / tmax(l, .1f) + (o.alive ? 0 : .1f) + (l < 2.5f ? .1f : 0);
                if (l < 7 && a > b && w->clear(e, o.p + V(0, o.alive ? 1.0f : .6f, 0))) b = a, best = j;
            });
            if (best >= 0) {
                Fighter& o = f[best];
                at = o.p + V(0, o.alive ? 1.0f : .3f, 0), did = true;
                if (o.alive) {
                    float was = o.hp;
                    o.hp = tmin((float)hpMax(o), o.hp + 34 * k);
                    if (floorf(was / 34) != floorf(o.hp / 34)) mended(i, 10);
                } else {
                    o.revive += k * .75f;
                    if (o.revive >= 1) {
                        vec3 p = o.p;
                        int job = o.job, pr = o.primary;
                        if (best == me) getUp = 1, o.revive = 0, tell(S_MEND, .8f, 1.3f); // nobody is pulled off the map: you say when
                        else rise(best, p, o.yaw, job), o.primary = pr, o.hp = 70, o.shield = 0;
                        if (i == me) this->did(O_REVIVE), tally[5]++, tally_(N_REVIVE);
                        earn(i, 75, "REVIVED"), sound(S_MEND, p, .8f, 1.3f), stat[1]++;
                    }
                }
            } else if (q.hp < hpMax(q)) q.hp = tmin((float)hpMax(q), q.hp + 12 * k), did = true, at = e + d * .7f - V(0, .3f, 0);
        } else if (q.job == J_MASON) did = raise_(i, k, at);
        if (q.job == J_ENGI || (q.job == J_MASON && !did && !q.person)) {
            int best = -1;
            float b = 6.5f;
            for (size_t j = 0; j < m.size(); j++) {
                const Machine& o = m[j];
                if (!o.alive || o.crew != q.crew || o.hp >= hpOf(o)) continue;
                float l = gapTo(o, e);
                if (l < b && l < 4) b = l, best = (int)j;
            }
            if (best >= 0) {
                Machine& o = m[best];
                float was = o.hp;
                o.hp = tmin(hpOf(o), o.hp + 75 * k), did = true, at = mix(e, o.p + V(0, CRAFT[o.kind].mid, 0), .6f);
                if (isGiant(o.kind)) mendGiant(o, 75 * k);
                if (floorf(was / 150) != floorf(o.hp / 150)) { earn(i, 10, "REPAIRED"); if (i == me) tally_(N_REPAIR); }
            }
            for (Sentry& o : s)
                if (!did && o.alive && o.crew == q.crew && len(o.p - q.p) < 4 && o.hp < 260) o.hp = tmin(260.0f, o.hp + 60 * k), did = true, at = o.p + V(0, .6f, 0);
        }
        if (did && !quiet) {
            vec3 a = e + d * .7f + V(-d.z, 0, d.x) * .18f - V(0, .22f, 0);
            for (int j = 0; j < 2; j++) spark(mix(a, at, R()), V(R(-.3f, .3f), R(-.1f, .5f), R(-.3f, .3f)), .25f, .06f, .02f, q.job == J_MEDIC ? V(.4f, 1, .8f) : V(1, .75f, .3f), 1, 0, 2);
            if (tick % 16 == 0) sound(S_MEND, q.p, .3f, R(.95f, 1.05f));
        }
    }
    void moveNades() {
        for (size_t i = 0; i < nade.size(); i++) {
            Nade& q = nade[i];
            q.t -= DT, q.v.y -= 16 * DT;
            vec3 d = q.v * DT, n;
            float t = w->cast(q.p, d, &n);
            for (int k = 0; k < w->sites; k++) { // no throwing into a spawn room either
                const Box& r_ = w->site[k].room;
                if (fabsf(r_.c.x - q.p.x) < 30 && fabsf(r_.c.z - q.p.z) < 30 && !World::inside(r_, q.p)) World::hitBox(r_, q.p, d, t, n);
            }
            if (t < 1 && q.kind == TH_SENSOR) { // it sticks where it lands
                for (size_t k = 0; k < sensor.size(); k++) if (sensor[k].by == q.by) sensor[k] = sensor.back(), sensor.pop_back(), k--;
                sensor.push_back({ q.p + d * t + n * .05f, q.by, q.crew, 60 }), sound(S_BOLT, q.p, .7f, 1.5f);
                nade[i] = nade.back(), nade.pop_back(), i--;
                continue;
            }
            if (t < 1) {
                q.p = q.p + d * tmax(0.0f, t - .05f) + n * .03f;
                float a = dot(q.v, n);
                q.v = (q.v - n * a) * .62f - n * (a * .38f);
                if (q.kind == TH_TANK) q.t = 0;
                if (q.kind == TH_MINE && n.y > .6f) {
                    if (trap.size() >= 40) trap.erase(trap.begin());
                    trap.push_back({ q.p, q.by, q.crew, 0 }), sound(S_BOLT, q.p, .6f, .8f);
                    nade[i] = nade.back(), nade.pop_back(), i--;
                    continue;
                }
            } else q.p = q.p + d;
            int craft = -1;
            if (q.kind == TH_TANK)
                for (size_t k = 0; k < m.size() && craft < 0; k++)
                    if (m[k].alive && m[k].crew != q.crew && gapTo(m[k], q.p) < .35f) craft = (int)k, q.t = 0;
            if (q.t <= 0) {
                const Nade o = q;
                const int gun = o.kind == TH_TANK ? G_ATNADE : o.kind == TH_MINE ? G_MINE : G_NADE;
                if (o.kind == TH_SMOKE) cloud.push_back({ o.p, 0 }), sound(S_FIZZ, o.p, 1);
                else if (o.kind == TH_FLASH) dazzle(o.p);
                else {
                    boom(o.p, 1.3f);
                    if (craft >= 0) hitTank(craft, o.p, 500, o.by, G_ATNADE);
                    blast(o.p, GUN[gun].splash, GUN[gun].blast, o.by, o.crew, gun);
                }
                nade[i] = nade.back(), nade.pop_back(), i--;
            }
        }
    }

    // ---- machines
    vec3 muzzle(const Machine& o, bool other = false) const {
        const Xf x = aimXf(o.p, o.yaw, o.pitch, o.roll);
        const float side = ((tick / 5) & 1) == (other ? 1 : 0) ? 1.0f : -1.0f;
        if (o.kind == C_SHIP) return mul(x, other ? V(side * 1.48f, -.16f, 1.2f) : V(side * .98f, -.16f, 2.1f));
        if (o.kind == C_INTER) return mul(x, V(side * .62f, -.22f, 3.6f));
        if (o.kind == C_ARTY) return mul(mul(x, aimXf(V(0, 2.3f, -1.4f), o.tyaw - o.yaw, o.tpitch)), V((float)(tick % 3 - 1) * .55f, .35f, 2.2f));
        float p;
        const Xf u = onHull(o, p);
        if (o.kind == C_TANK) return mul(mul(u, aimXf(V(0, .42f, 1.15f), 0, p)), V(0, 0, 4.3f));
        return mul(mul(u, aimXf(V(0, 0, 0), 0, p)), o.kind == C_BUGGY ? V(side * .085f, .02f, 1.3f) : V(0, .04f, 1.5f));
    }
    static vec3 mount2(const Machine& o) { // where the gun of the second seat turns, as the hull sees it
        const float s = wrapAngle(o.gyaw - o.yaw) > 0 ? 1.0f : -1.0f; // the door on that side
        return o.kind == C_TANK ? V(-.62f, 2.62f, -.35f) : o.kind == C_SHIP ? V(0, -.95f, 2.0f) : o.kind == C_DROP ? V(s * 2.05f, -.15f, 1.6f) : V(0, 2.75f, -1.7f);
    }
    vec3 muzzle2(const Machine& o) const { return mul(aimXf(o.p, o.yaw, o.pitch, o.roll), mount2(o)) + aimDir(o.gyaw, o.gpitch) * (o.kind == C_TRUCK ? 2.1f : 1.25f); }
    vec3 outside(const Machine& o, vec3 at) const { // a barrel poked through a wall does not shoot behind it
        const vec3 root = V(o.p.x, at.y, o.p.z);
        return w->clear(root, at) ? at : root;
    }
    static Xf onHull(const Machine& o, float& pitch) { // the turning part of a vehicle: its yaw as the hull sees it, and the gun's pitch
        const Xf x = aimXf(o.p, o.yaw, o.pitch, o.roll);
        const vec3 d = aimDir(o.tyaw, o.tpitch), l = V(dot(d, x.x), dot(d, x.y), dot(d, x.z));
        pitch = asinf(clampf(l.y, -1, 1));
        return mul(x, aimXf(o.kind == C_TANK ? V(0, 1.62f, 0) : o.kind == C_BUGGY ? V(0, 2.22f, -.5f) : V(0, 2.86f, -.1f), aimYaw(l)));
    }
    float power(const Machine& o, int part) const { return upg(o, part) * (o.owner == me && me >= 0 ? pk(PK_VGUN) : 1); } // times a gun's damage
#include "drive.inl"
#include "hull.inl"
    void drive(int k) {
        Machine& o = m[k];
        const Craft& K = CRAFT[o.kind];
        o.age += DT, o.cool -= DT, o.cool2 -= DT, o.gcool -= DT, o.shown -= DT, o.heat = tmax(0.0f, o.heat - DT * upg(o, V_OWN)), o.boost = tmin(1.0f, o.boost + DT * .2f * upg(o, V_OWN));
        Ctl c;
        if (o.driver >= 0) c = f[o.driver].c, o.empty = 0;
        else {
            c.yaw = o.tyaw, c.pitch = o.tpitch;
            if (o.riders()) o.empty = 0;
            if ((o.empty += DT) > (isGiant(o.kind) ? 1e9f : 75.0f)) { o.alive = false; return; }
        }
        seats_(k);
        if (!o.alive) return;
        if (isGiant(o.kind)) { driveGiant(k, c); return; }
        if (isAir(o.kind)) { fly(k, c); return; }
        const float turn = o.kind == C_TANK ? 1.7f : o.kind == C_ARTY ? .9f : 4.0f, motor = upg(o, V_ENGINE) * ARMY[o.make].speed;
        o.tyaw += clampf(wrapAngle(c.yaw - o.tyaw), -turn * DT, turn * DT);
        o.tpitch = clampf(approach(o.tpitch, c.pitch, turn * DT), -.35f, o.kind == C_ARTY ? 1.35f : .9f);
        vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x), g = w->normalAt(o.p.x, o.p.z);
        {
            vec3 want = fw * c.fwd + rt * c.side;
            float l = len(want);
            if (l > 1) want = want * (1 / l);
            // the hull turns to where you want to go: tracks on the spot, wheels only while they roll. Away from the nose means reverse
            const vec3 hd0 = aimDir(o.yaw, 0);
            const float go = dot(o.v, hd0), top = K.speed * motor * (o.kind == C_BUGGY ? (c.sprint && o.boost > .05f ? 1.4f : 1) : c.sprint ? 1.25f : 1) * (w->bareAt(o.p.x, o.p.z) == 2 && o.kind != C_TANK ? 1.15f : 1); // roads are quicker
            const bool light = o.kind == C_BUGGY || o.kind == C_QUAD;
            float gas = 0;
            o.steer = approach(o.steer, 0, DT * 3);
            if (l > .1f) {
                float e = wrapAngle(atan2f(want.x, want.z) - o.yaw);
                const bool back = fabsf(e) > (o.kind == C_TANK ? PI / 2 : 2.2f) && go < 6;
                if (back) e = wrapAngle(e + PI);
                const float turns = o.kind == C_TANK ? 1.3f : (light ? 2.6f : 1.5f) * clampf(fabsf(go) / 5, .12f, 1) / (1 + tmax(0.0f, fabsf(go) - 12) * .02f);
                const float by = clampf(e, -turns * DT, turns * DT);
                o.yaw += by, o.steer = approach(o.steer, clampf(e * (back ? -1.4f : 1.4f), -.55f, .55f), DT * 6);
                gas = (back ? -.5f : tmax(o.kind == C_TANK ? 0.0f : .35f, cosf(e))) * tmin(1.0f, l);
                if (o.kind == C_BUGGY && c.sprint && !back) o.boost = tmax(0.0f, o.boost - DT * .5f);
            }
            const vec3 hd1 = aimDir(o.yaw, 0), hr1 = V(-hd1.z, 0, hd1.x);
            const float side_ = dot(o.v, hr1), along = dot(o.v, hd1), pull = light ? 1.5f : 1.9f;
            const float a1 = along + (gas * top - along) * tmin(1.0f, (fabsf(gas) < .05f ? 2.6f : pull) * DT), s1 = side_ * (1 - tmin(1.0f, (light ? 5.0f : 11.0f) * DT)); // a buggy slides a little
            want = hd1 * a1 + hr1 * s1;
            o.v.x = want.x, o.v.z = want.z;
            o.lean = lerpf(o.lean, clampf((a1 - along) / DT * .006f, -.06f, .06f), .08f);
            const float steep = o.kind == C_TANK ? .58f : .66f;
            vec3 p = o.p + V(o.v.x, 0, o.v.z) * DT;
            if ((o.kind == C_TANK || o.kind == C_APC || o.kind == C_ARTY) && flat(o.v) > 2) {
                int what = -1;
                const bool under_ = land()->crush(p, K.rad * 1.1f, &what), ahead_ = land()->crush(p + hd1 * ((along < 0 ? -1 : 1) * (K.half.z - K.half.x + .3f)), K.half.x * 1.3f, &what);
                if (under_ || ahead_) sound(what < 0 ? S_CLANG : S_DIRT, p, 1, .5f), o.v.x *= .85f, o.v.z *= .85f;
            }
            bool wall_ = false;
            rounds(o, [&](float ahead_, float r_) { // its whole length keeps out of walls
                const vec3 c0 = p + hd1 * ahead_ + V(0, sinf(o.pitch) * ahead_, 0);
                vec3 c1 = c0;
                if (w->shove(c1, r_, 3, o.kind == C_TANK ? .9f : .7f)) p.x += c1.x - c0.x, p.z += c1.z - c0.z, wall_ = true;
            });
            if (wall_) o.v.x *= .96f, o.v.z *= .96f;
            runOver(k, 9);
            for (size_t j = 0; j < m.size(); j++)
                if ((int)j != k && m[j].alive && !isAir(m[j].kind) && fabsf(p.y - m[j].p.y) < 3 && !under(m[j]) && flat(p - m[j].p) < K.half.z + CRAFT[m[j].kind].half.z + 2) {
                    const vec3 other = aimDir(m[j].yaw, 0);
                    rounds(o, [&](float a0, float r0) {
                        rounds(m[j], [&](float a1, float r1) {
                            const vec3 d = p + hd1 * a0 - m[j].p - other * a1;
                            const float a = r0 + r1 + .1f, q = flat(d);
                            if (q <= .01f) { p.x += ((int)j < k ? .1f : -.1f) * hr1.x, p.z += ((int)j < k ? .1f : -.1f) * hr1.z; return; } // exactly in each other
                            if (q < a) p.x += d.x / q * (a - q) * .5f, p.z += d.z / q * (a - q) * .5f;
                        });
                    });
                }
            vec3 n = w->normalAt(p.x, p.z);
            float land_ = w->floorAt(V(p.x, o.p.y, p.z), .3f, o.kind == C_TANK ? .9f : .7f);
            if (n.y < steep && land_ > o.p.y) p.x = o.p.x, p.z = o.p.z, o.v.x *= .5f, o.v.z *= .5f, land_ = tmin(land_, o.p.y);
            o.v.y -= 16 * DT;
            p.y = o.p.y + o.v.y * DT;
            const bool air = p.y > land_ + .5f;
            if (p.y < land_) p.y = lerpf(p.y, land_, .5f), o.v.y = clampf((land_ - o.p.y) / DT, 0, 5.0f) * (flat(o.v) > 14 ? 1 : 0); // fast over a crest it leaves the ground
            else if (!air && o.v.y <= 0 && flat(o.v) < 14) p.y = lerpf(p.y, land_, .3f), o.v.y = 0;
            o.walk += dot(p - o.p, hd1);
            if (!quiet && flat(o.v) > 4 && !air && (tick + k) % (light ? 5 : 7) == 0) { // dust, snow, mud, whatever lies here
                const vec3 dust = V(sky.pal[0][3], sky.pal[1][3], sky.pal[2][3]);
                for (int s = -1; s <= 1; s += 2) spark(p - hd1 * (K.rad * 1.05f) + hr1 * (s * 1.0f) + V(0, .25f, 0), V(R(-.8f, .8f), R(.5f, 1.4f), R(-.8f, .8f)) + o.v * .15f, R(.9f, 1.7f), .4f, 1.5f + flat(o.v) * .05f, dust, .34f * (1 - .8f * sky.wx[1][2]), 3, 0, 1.6f, .3f);
            }
            o.p = p;
            vec3 hd = aimDir(o.yaw, 0);
            const float ease = air ? .015f : .10f;
            o.pitch = lerpf(o.pitch, atan2f(-dot(g, hd), g.y) + o.lean, ease);
            o.roll = lerpf(o.roll, atan2f(dot(g, V(hd.z, 0, -hd.x)), g.y) * -1, ease);
        }
        if (o.kind == C_APC) {
            bool now = flat(o.v) < .8f && o.age > 4 / upg(o, V_OWN);
            if (now && !o.parked && o.driver == me && me >= 0) announce(o.crew, "RAMP DOWN: YOUR SIDE CAN DEPLOY HERE");
            o.parked = now, o.ramp = approach(o.ramp, now ? 1.0f : 0.0f, DT * 1.2f);
        }
        if (o.driver >= 0) {
            Fighter& q = f[o.driver];
            if (c.power && o.kind == C_TANK && o.heat <= 0) { // smoke, all round
                o.heat = 25, sound(S_FIZZ, o.p, 1.2f, .8f);
                for (int j = 0; j < 4; j++) { const float a = o.yaw + PI / 4 + j * PI / 2; cloud.push_back({ o.p + V(sinf(a) * 5, .2f, cosf(a) * 5), 0 }); }
            }
            if (o.kind == C_TANK && fabsf(o.walk - o.trod) > 1.1f) o.trod = o.walk, sound(S_WALK, o.p, .38f, R(1.3f, 1.6f), o.v);
            if (tick % 20 == k % 20) sound(S_HUM, o.p, o.kind == C_TANK ? .7f : .55f, (o.kind == C_TANK ? .45f : o.kind == C_APC ? .6f : .8f) + len(o.v) * .012f, o.v);
            if (o.kind == C_ARTY) salvo(k, c);
            else if (c.fire && o.cool <= 0 && K.gun >= 0) {
                const Gun& G = GUN[K.gun];
                o.cool = 1 / G.rate;
                fire(K.gun, outside(o, muzzle(o)), aimDir(o.tyaw, o.tpitch), o.driver, o.crew, k, G.aim, power(o, V_GUN));
                if (o.kind == C_TANK) {
                    o.v -= aimDir(o.tyaw, 0) * 1.6f, o.pitch += .03f * cosf(wrapAngle(o.tyaw - o.yaw));
                    if (o.driver == me) shake = tmax(shake, .35f);
                }
            }
        }
        ends(k);
    }
    void ends(int k) { // what every machine does last: it smokes when it is nearly done for
        Machine& o = m[k];
        const Craft& K = CRAFT[o.kind];
        if (o.flash > 0) o.flash -= DT;
        if (o.hp < hpOf(o) * .35f && tick % 7 == 0) spark(o.p + V(R(-.6f, .6f), K.mid + .6f, R(-.6f, .6f)), V(R(-.5f, .5f), 2, R(-.5f, .5f)), 1.6f, .3f, 1.5f, V(.10f, .09f, .09f), .5f, 3, 0, 1, .5f);
    }
    void sentries() {
        for (Sentry& q : s) {
            if (!q.alive) continue;
            q.age += DT, q.cool -= DT;
            if (q.hp <= 0 || q.age > 150 || q.owner < 0) {
                q.alive = false;
                if (q.hp <= 0) boom(q.p + V(0, .5f, 0), .6f);
                continue;
            }
            if (range && q.crew != f[me].crew) { q.age = 0; continue; } // only there to be shot at
            vec3 e = q.p + V(0, .85f, 0);
            if ((q.think -= DT) <= 0) {
                q.think = .3f, q.foe = -1;
                Near4 best;
                nearest(best, q.p, 46, q.crew, [&](int k, float d) { return unseen(f[k], d) ? 1e9f : d; });
                for (int j = 0; j < 4 && q.foe < 0 && best.k[j] >= 0; j++)
                    if (w->clear(e, f[best.k[j]].p + V(0, 1.1f, 0))) q.foe = best.k[j];
            }
            if (q.foe < 0 || !f[q.foe].alive) {
                q.yaw += .5f * DT;
                continue;
            }
            vec3 d = f[q.foe].p + V(0, 1.0f, 0) + f[q.foe].v * (len(f[q.foe].p - q.p) / 380) - e;
            float ty = aimYaw(d), er = wrapAngle(ty - q.yaw);
            q.yaw += clampf(er, -3.5f * DT, 3.5f * DT), q.pitch = lerpf(q.pitch, asinf(clampf(d.y / len(d), -1, 1)), .2f);
            if (fabsf(er) < .08f && q.cool <= 0) {
                q.cool = 1 / GUN[G_SENTRY].rate;
                fire(G_SENTRY, e + aimDir(q.yaw, q.pitch) * .75f, aimDir(q.yaw, q.pitch), q.owner, q.crew, -1, 1.1f);
            }
        }
    }

    // ---- everyone who is not you
    bool unseen(const Fighter& o, float d) const { // cloaked, in the wrong colors, or just out of the spawn room
        return o.safe > 0 || (o.active > 0 && ((o.job == J_RECON && d > 7) || (o.job == J_SABO && d > 6)));
    }
    void look(int i) { // choose somebody to shoot at
        Fighter& q = f[i];
        const bool up = q.ride >= 0;
        const float see = (q.job == J_RECON && !up ? 170.0f : up ? 150.0f : 95.0f) * sky.sight;
        vec3 e = up ? m[q.ride].p + V(0, 2.8f, 0) : eye(q);
        Near4 best;
        nearest(best, q.p, see, q.crew, [&](int k, float d) {
            const Fighter& o = f[k];
            if (o.person && d > see * .6f && o.ride < 0 && barrelOf(o) == 1 + A_SUPP) return 1e9f;
            if (unseen(o, d) || (up && m[q.ride].kind == C_INTER)) return 1e9f;
            if (o.person && k != q.foe && hunted[k] >= HUNTERS) return 1e9f; // enough of them are after this one
            return d * (o.shown > 0 ? .7f : 1) * (k == q.foe ? .6f : 1 + .06f * tmin(hunted[k], 20)) * (1 + .15f * fabsf(wrapAngle(aimYaw(o.p - q.p) - q.yaw)));
        });
        const bool tube = !up && has(q, SL_TUBE) && beltOfC(q, GD_ROCKET) + (int)q.ammo[SL_TUBE] > 0, flak = (!up && q.job == J_CREWMAN) || (up && m[q.ride].kind == C_TRUCK);
        const bool heavy = up && (m[q.ride].kind == C_TANK || m[q.ride].kind == C_SHIP || m[q.ride].kind == C_INTER || isGiant(m[q.ride].kind));
        for (size_t k = 0; k < m.size(); k++) {
            const Machine& o = m[k];
            if (!o.alive || o.crew == q.crew || o.driver < 0 || (up && m[q.ride].kind == C_INTER && !isAir(o.kind))) continue;
            float d = len(o.p - q.p) - (isGiant(o.kind) ? 30 : 0);
            bool soft = o.kind == C_BUGGY || o.kind == C_QUAD || o.kind == C_TRUCK || (isAir(o.kind) && !isGiant(o.kind));
            if (d > see * (isAir(o.kind) || isGiant(o.kind) ? 2.0f : 1.4f) || !(soft || tube || heavy || (flak && isAir(o.kind)))) continue;
            if (flak && isAir(o.kind)) d *= .4f;
            best.put(d * (tube || heavy ? .45f : 1.5f), -1, (int)k);
        }
        int foe = -1, craft = -1;
        for (int j = 0; j < 4 && foe < 0 && craft < 0; j++) {
            if (best.v[j] > 1e8f) break;
            vec3 to = best.k[j] >= 0 ? f[best.k[j]].p + V(0, 1.2f, 0) : m[best.c[j]].p + V(0, CRAFT[m[best.c[j]].kind].mid + .4f, 0);
            if (w->clear(e, to) && !smoked(e, to)) foe = best.k[j], craft = best.c[j];
        }
        if (foe != q.foe || craft != q.foeCraft) q.seen = 0;
        q.foe = foe, q.foeCraft = craft;
    }
    void mind(int i) { // a few times a second: goals and who to look after
        Fighter& q = f[i];
        q.think = R(.28f, .46f);
        if (q.ride >= 0 && q.chair > 1 && q.goal >= 0) return; // just sits there
        look(i);
        const int was = q.goal >= 0 ? w->beaconSite[q.goal] : -1;
        if (q.goal < 0 || R() < .03f || (w->beaconSite[q.goal] != front[q.crew][q.squad] && R() < .06f)) q.goal = goalFor(q), q.wander = 0;
        else if (post[q.goal].owner == q.crew && post[q.goal].hold >= 1 && flat(q.p - w->beacon[q.goal]) < 14 && R() < .10f) q.goal = goalFor(q), q.wander = 0;
        if (w->beaconSite[q.goal] != was) { if (q.ride < 0) wayIn(i); else q.via = q.route = 0; }
        if (q.wander <= 0) {
            float a = R() * 2 * PI, d = R(1.5f, 9), wide = tmin(34.0f, 6 + sqrtf((float)per) * .6f); // a big crowd needs more ground than the ring round the beacon
            q.spot = V(sinf(a) * d, 0, cosf(a) * d), q.wander = R(2, 6);
            if (wide > 14 && R() < .6f) {
                d = R(9, wide);
                vec3 o = V(sinf(a) * d, 0, cosf(a) * d), b = w->beacon[q.goal];
                if (!w->shut[(size_t)World::navAt(b.z + o.z) * World::NAV + World::navAt(b.x + o.x)] && w->openLine(b, b + o) && w->lane(b, b + o)) q.spot = o, q.wander = R(5, 14);
            }
        }
        q.friend_ = -1;
        if (q.ride < 0 && q.job == J_MEDIC) {
            float b = 24;
            eachOf(q.crew, q.p, 24, [&](const Body& e) {
                const int k = e.k;
                const Fighter& o = f[k];
                if (k == i || o.ride >= 0 || (!o.alive && leaveMe(k))) return;
                bool need = o.alive ? o.hp < 60 : o.body > (gore ? 14 : 4);
                float d = len(o.p - q.p) * (o.alive ? 1.2f : 1);
                if (need && d < b && fabsf(o.p.y - q.p.y) < 3) b = d, q.friend_ = k;
            });
            if (q.friend_ >= 0 && !w->clear(eye(q), f[q.friend_].p + V(0, .8f, 0))) q.friend_ = -1;
        }
    }
    void botFoot(int i) {
        Fighter& q = f[i];
        Ctl& c = q.c;
        Ctl z;
        z.yaw = q.yaw, z.pitch = q.pitch;
        c = z;
        if (q.via && (q.mate || flat(w->target[viaWay(q)] - q.p) < 45 || w->way[viaWay(q)][(size_t)World::navAt(q.p.z) * World::NAV + World::navAt(q.p.x)] == 255)) q.via = 0, q.markAge = 0; // round the side: from here straight in
        const int goes = q.via ? viaWay(q) : q.errand ? w->powerWay(w->beaconSite[q.goal]) : q.goal;
        vec3 goal = w->target[goes];
        const float away = flat(goal - q.p);
        if (q.wall > 0) { // busy building: down on one knee until it stands
            q.wall -= DT, c.slot = SL_TOOL, c.fire = true, c.crouch = true, q.markAge = 0;
            if (q.foe < 0) return;
            q.wall = 0;
        }
        if (--q.markAge <= 0 || flat(q.mark - q.p) < 1.2f) { // finding the way is the dear part: a few times a second is enough
            const vec3 about = q.errand ? V(0, 0, 0) : q.spot;
            const float sr = flat(about);
            const bool there = q.via ? false : q.errand ? away < 6 : (away < 15 && !q.mate) || (away < sr + 8 && w->lane(q.p, goal + about));
            vec3 to = there ? goal + about : w->toward(q.p, goes);
            if (there && flat(to - q.p) > 1 && w->shut[(size_t)World::navAt(to.z) * World::NAV + World::navAt(to.x)]) q.wander = 0, to = w->toward(q.p, goes);
            if (!there && !q.mate && (!q.errand || q.via) && away > 60) { // nobody marches in single file: everyone swings out to the sides in a rhythm of their own
                const float a = aimYaw(to - q.p) + .75f * sinf(tick * DT * .13f + i * 2.4f), l_ = clampf(flat(to - q.p), 6, 14);
                const vec3 at = q.p + V(sinf(a) * l_, 0, cosf(a) * l_);
                if (w->way[goes][(size_t)World::navAt(at.z) * World::NAV + World::navAt(at.x)] != 255 && w->openLine(q.p, at) && w->lane(q.p, at)) to = at;
            }
            q.mark = to, q.markAge = 5 + (i & 3), q.halts = there || q.mate;
            if (q.mate && me >= 0 && f[me].alive && f[me].ride < 0) { // your fireteam goes where you say
                vec3 at = teamAt(i);
                if (w->shut[(size_t)World::navAt(at.z) * World::NAV + World::navAt(at.x)] || !w->lane(order ? orderAt : f[me].p, at)) at = order ? orderAt : f[me].p;
                const float l = flat(at - q.p);
                if (l < 70 && w->lane(q.p, at)) q.mark = at;
                else if (l < 200) { // round the corner: by way of the control point nearest to there
                    int b = 0;
                    for (size_t k = 1; k < w->beacon.size(); k++)
                        if (flat(w->beacon[k] - at) < flat(w->beacon[b] - at)) b = (int)k;
                    q.mark = w->toward(q.p, b);
                }
            }
        }
        vec3 to = q.mark;
        q.wander -= DT, q.jig -= DT;
        if (q.friend_ >= 0) to = f[q.friend_].p;
        vec3 d = to - q.p;
        float l = flat(d), face = l > .5f ? aimYaw(d) : q.yaw, look_ = 0;
        // a place on the way is walked to, not nearly to: toward() names the same one again until you are there, and whole companies stood still a meter short of it
        vec3 mv = l > (q.friend_ >= 0 ? 2.6f : q.halts ? 1.2f : .15f) ? V(d.x / l, 0, d.z / l) : V(0, 0, 0);
        const int gun = gunOf(q, q.slot);
        bool fight = q.foe >= 0 && f[q.foe].alive;
        const bool hunt = q.foeCraft >= 0 && m[q.foeCraft].alive;
        const int main_ = q.job == J_JUMP || q.job == J_CREWMAN ? SL_GUN : SL_CLASS; // a grenade launcher or a flak gun is not for every day
        c.slot = main_;
        if (q.errand && away < 5 && !fight) mv = V(0, 0, 0), c.crouch = true; // at the switch: ground() does the rest
        if (q.friend_ >= 0 && l < 6 && (!fight || !f[q.friend_].alive)) {
            c.slot = SL_TOOL, face = aimYaw(d), look_ = atan2f(-1.2f, tmax(l, .5f)), c.fire = gun == G_TOOL;
        } else if (fight || hunt) {
            vec3 at, v;
            if (fight) at = f[q.foe].p + V(0, 1.12f, 0), v = f[q.foe].v;
            else at = m[q.foeCraft].p + V(0, CRAFT[m[q.foeCraft].kind].mid, 0), v = m[q.foeCraft].v;
            const Gun& g = GUN[gun];
            const u32 how = g.trait;
            const bool shot_ = g.pellets > 1 || how & TR_FLAME, lobs = (how & TR_LOB) != 0, baton = (how & TR_BATON) != 0;
            if (hunt && !fight) {
                if (isAir(m[q.foeCraft].kind) && q.job == J_CREWMAN) c.slot = SL_CLASS;
                else if (has(q, SL_TUBE) && (q.ammo[SL_TUBE] > 0 || beltOfC(q, GD_ROCKET) > 0)) c.slot = SL_TUBE;
            } else if (q.job == J_JUMP && flat(at - q.p) > 18 && flat(at - q.p) < 70 && (i + tick / 400) % 3 == 0) c.slot = SL_CLASS;
            vec3 e = eye(q);
            float dist = len(at - e), fly = g.speed > 0 ? dist / g.speed : 0;
            q.seen += DT;
            // the aim wanders less the longer the target stays in sight
            float miss = (.052f - .030f * q.skill) * (1 + 1.6f * expf(-q.seen * 1.4f)) * (1 + len(v) * .035f);
            float tt = tick * DT * 1.7f + i * 2.4f;
            at += v * fly + V(0, .5f * g.fall * fly * fly, 0);
            at += V(sinf(tt * 1.3f), .6f * sinf(tt * 1.9f + 1), sinf(tt * 1.1f + 2)) * (miss * dist);
            vec3 a = at - e;
            face = aimYaw(a), look_ = asinf(clampf(a.y / tmax(len(a), .1f), -1, 1));
            float off = fabsf(wrapAngle(face - q.yaw)), range = how & TR_FLAME ? 11.0f : shot_ ? 26.0f : lobs ? 80.0f : q.job == J_RECON || hunt ? 180.0f : 95.0f;
            bool ready = q.seen > .55f - .35f * q.skill;
            // short bursts from far away
            bool burst = dist < 25 || fmodf(tick * DT + i * .37f, 1.3f) < .75f || !g.hold;
            c.fire = ready && off < .07f && dist < range && burst && (g.hold || !q.fired);
            c.aim = dist > 18;
            if (q.slot == SL_TUBE && fight) c.fire = false;
            if (baton) c.fire = dist < 2.3f && !q.fired;
            if (dist < 60) { // side steps while still pressing on
                vec3 s1 = V(-a.z, 0, a.x) * (1 / tmax(flat(a), .1f));
                float k = sinf(tick * DT * 1.1f + i * 1.7f) > 0 ? 1.0f : -1.0f;
                vec3 step = s1 * (k * .8f) + mv * (away > 13 || q.mate ? .75f : .35f) + ((shot_ || baton) && dist > (shot_ ? 9 : 1.5f) ? norm(V(a.x, 0, a.z)) * .7f : V(0, 0, 0));
                vec3 nx = q.p + step * 2.2f;
                if (!w->shut[(size_t)World::navAt(nx.z) * World::NAV + World::navAt(nx.x)]) mv = step;
                if (q.jig <= 0) q.jig = R(1.5f, 5), c.jump = R() < .35f;
            }
            if (dist < 26 && dist > 9 && q.nades > 0 && R() < .0016f) c.nade = true;
        } else {
            c.sprint = q.mate ? l > 7 : l > 6 || away > 15;
            if (q.mate && l < 2 && me >= 0) face = f[me].yaw + ((i - me) & 1 ? .7f : -.7f) * ((i - me) * .4f); // each watches a side
            if (R() < .003f && away < 40 && q.job == J_ENGI) c.power = true;
        }
        if (q.job == J_JUMP && !q.ground && q.fuel > .1f && q.jig > .8f && fight) c.jump = true;
        if (fight && R() < .004f) c.power = q.job != J_RECON && q.job != J_SABO && q.job != J_MASON;
        if ((q.job == J_RECON || q.job == J_SABO) && away < 160 && !fight && R() < .004f) c.power = true;
        if (q.job == J_MASON && !fight && q.at >= 0 && q.calm > 4 && away < 60 && R() < .0008f) botWall(i);
        if (q.job == J_MEDIC && q.hp < 55 && q.power <= 0) c.power = true;
        // stuck against something: step aside, hop
        if (flat(mv) > .3f && q.pace < .7f) q.stuck += DT;
        else q.stuck = tmax(0.0f, q.stuck - DT * 2);
        if (q.stuck > .6f) {
            float a = (i & 1 ? 1 : -1) * (q.stuck > 2 ? 1.9f : 1.0f);
            mv = V(mv.x * cosf(a) + mv.z * sinf(a), 0, -mv.x * sinf(a) + mv.z * cosf(a));
            c.jump = fmodf(q.stuck, .7f) < .05f;
            if (q.stuck > 4) {
                q.stuck = 0, q.wedged = true;
            }
        }
        if (q.ammo[q.slot] < magOf(q, q.slot) * .4f && !fight) c.reload = true;
        float turn = (fight || hunt ? 5.5f + 4 * q.skill : 6.0f) * DT;
        c.yaw = q.yaw + clampf(wrapAngle(face - q.yaw), -turn, turn);
        c.pitch = q.pitch + clampf(look_ - q.pitch, -turn, turn);
        vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x);
        c.fwd = dot(mv, fw), c.side = dot(mv, rt);
    }
    void botCraft(int i) {
        Fighter& q = f[i];
        Machine& o = m[q.ride];
        Ctl& c = q.c;
        Ctl z;
        z.yaw = q.yaw, z.pitch = q.pitch;
        c = z;
        if (q.chair) { botSeat(i); return; }
        if (isGiant(o.kind)) { botGiant(i); return; }
        if (o.run || o.kind == C_QUAD || o.kind == C_TRUCK || o.kind == C_DROP || o.kind == C_ARTY || o.kind == C_INTER) { trip(i); return; }
        const Site& st = w->site[w->beaconSite[q.goal]];
        vec3 goal = st.p;
        float away = flat(goal - o.p), t = tick * DT;
        vec3 to = goal, mv = V(0, 0, 0);
        bool fight = q.foe >= 0 && f[q.foe].alive, hunt = q.foeCraft >= 0 && m[q.foeCraft].alive;
        vec3 at = goal, v = V(0, 0, 0);
        if (hunt) at = m[q.foeCraft].p + V(0, CRAFT[m[q.foeCraft].kind].mid, 0), v = m[q.foeCraft].v;
        else if (fight) at = f[q.foe].p + V(0, o.kind == C_TANK ? .3f : 1.0f, 0), v = f[q.foe].v;
        float face = q.yaw, look_ = 0;
        const Gun& g = GUN[CRAFT[o.kind].gun];
        if (fight || hunt) {
            vec3 e = o.kind == C_SHIP ? o.p : muzzle(o) - aimDir(o.tyaw, o.tpitch);
            float dist = len(at - e), fly = dist / g.speed, tt = t * 1.9f + i;
            q.seen += DT;
            at += v * fly + V(0, .5f * g.fall * fly * fly, 0) + V(sinf(tt), .4f * sinf(tt * 1.4f), sinf(tt * .8f + 2)) * (dist * (.030f - .016f * q.skill));
            vec3 a = at - e;
            face = aimYaw(a), look_ = asinf(clampf(a.y / tmax(len(a), .1f), -1, 1));
            c.fire = q.seen > .6f && fabsf(wrapAngle(face - o.tyaw)) < .06f && fabsf(look_ - o.tpitch) < .08f && dist < 190 && fmodf(t + i, 2.6f) < 1.7f + (o.kind == C_TANK ? 1 : 0);
        }
        if (o.kind == C_SHIP) {
            float a = t * .16f + i * 1.3f, rad = 62 + 26 * sinf(t * .21f + i);
            float hgt = w->heightAt(o.p.x, o.p.z), ahead = tmax(w->heightAt(o.p.x + o.v.x * 1.6f, o.p.z + o.v.z * 1.6f), w->heightAt(o.p.x + o.v.x * 3.2f, o.p.z + o.v.z * 3.2f));
            bool dive = (fight || hunt) && fmodf(t * .11f + i * .37f, 1.0f) < .62f && o.p.y > tmax(hgt, ahead) + 16;
            to = away > 170 ? goal : goal + V(sinf(a) * rad, 0, cosf(a) * rad);
            float want = tmax(hgt, ahead) + 42 + 12 * sinf(t * .3f + i * 2) + (st.kind == K_LIGHT && away < 150 ? 20 : 0);
            vec3 d = to - o.p;
            float side = 0;
            if (dive) {
                c.fwd = len(at - o.p) > 75 ? .35f : -.35f, side = sinf(t * .5f + i) > 0 ? .9f : -.9f;
                c.alt = c.fire && len(at - o.p) < 120;
                look_ = (look_ + c.fwd * .27f) / .85f; // what the nose loses to going forward
            } else {
                face = aimYaw(d), look_ = 0, c.fwd = away > 170 ? 1 : .55f, c.fire = false;
            }
            c.side = side, c.up = clampf((want - o.p.y) * .12f, -1, 1);
            if (w->map == MAP_CORE && flat(o.p) < 210 && !dive) face = aimYaw(V(o.p.z, 0, -o.p.x)), c.fwd = .7f; // round the foot of the tower
        } else {
            float halt = o.kind == C_TANK ? (fight || hunt ? 82.0f : 46.0f) : o.kind == C_APC ? 112.0f : 0;
            if (hold[w->beaconSite[q.goal]].owner == q.crew && o.kind != C_APC) halt = tmin(halt, 50.0f);
            if (o.kind == C_BUGGY && away < 125) {
                float a = t * .17f * (i & 1 ? 1 : -1) + i;
                to = goal + V(sinf(a), 0, cosf(a)) * (96 + 12 * sinf(t * .4f + i));
            } else to = w->toward(o.p, q.goal, 7);
            vec3 d = to - o.p;
            if (away > halt && flat(d) > 1) mv = around(o, V(d.x, 0, d.z) * (1 / flat(d)), i);
            if (flat(mv) > .3f && flat(o.v) < 1.2f) o.stuck += DT;
            else o.stuck = tmax(0.0f, o.stuck - DT);
            if (o.stuck > 2.2f) o.back = 1.6f, o.stuck = 0, q.jammed = true;
            if (o.back > 0) o.back -= DT, mv = V(-mv.z * (i & 1 ? 1 : -1) - mv.x, 0, mv.x * (i & 1 ? 1 : -1) - mv.z) * .7f;
            if (!fight && !hunt) face = flat(mv) > .1f ? aimYaw(mv) : aimYaw(goal - o.p);
            c.sprint = !fight && away > 160;
        }
        float turn = 3.2f * DT;
        c.yaw = q.yaw + clampf(wrapAngle(face - q.yaw), -turn, turn), c.pitch = q.pitch + clampf(look_ - q.pitch, -turn, turn);
        if (o.kind != C_SHIP) {
            vec3 fw = aimDir(c.yaw, 0), rt = V(-fw.z, 0, fw.x);
            c.fwd = dot(mv, fw), c.side = dot(mv, rt);
        }
        if (o.hp < hpOf(o) * .12f && o.kind != C_SHIP) q.bail = true;
    }

    // ---- beacons and bases
    void ground() {
        for (Post& q : post) q.count[0] = q.count[1] = q.count[2] = 0;
        for (Hold& q : hold) q.count[0] = q.count[1] = q.count[2] = 0;
        gang().run((int)f.size(), 256, [&](int k) {
            Fighter& q = f[k];
            q.at = -1;
            if (!q.alive) return;
            for (int i = 0; i < w->sites && q.at < 0; i++)
                if (flat(q.p - w->site[i].p) < 112) q.at = i;
        });
        lights();
        for (const Fighter& q : f) {
            if (q.at < 0) continue;
            const Site& st = w->site[q.at];
            hold[q.at].count[q.crew]++;
            if (q.ride < 0)
                for (int b = st.beacon0; b < st.beacon0 + st.beacons; b++)
                    if (flat(q.p - w->beacon[b]) < 10.5f && fabsf(q.p.y - w->beacon[b].y) < 5) post[b].count[q.crew]++;
        }
        for (size_t b = 0; b < post.size(); b++) {
            Post& q = post[b];
            const int at = w->beaconSite[b];
            if (w->site[at].home >= 0) continue;
            int best = -1, n = 0, second = 0;
            for (int c = 0; c < CREWS; c++) {
                int k = hold[at].owner == c || reach(c, at) ? q.count[c] : 0;
                if (k > n) second = n, n = k, best = c;
                else second = tmax(second, k);
            }
            q.who = n > second ? best : -1;
            if (q.who < 0) continue;
            float d = tmin(5, n - second) * DT * .075f + DT * .05f;
            if (q.owner == q.who) q.hold = tmin(1.0f, q.hold + d);
            else {
                q.hold -= d;
                if (q.hold <= 0) {
                    q.owner = q.who, q.hold = .02f;
                        each(w->beacon[b], 11, [&](int k) {
                            if (!f[k].alive || f[k].ride >= 0 || f[k].crew != q.who || flat(f[k].p - w->beacon[b]) >= 10.5f) return;
                            earn(k, 100, "POINT TURNED");
                            if (k == me) did(O_POINT), tally[3]++, tally_(N_POINT);
                        });
                    sound(S_BEACON, w->beacon[b] + V(0, 3, 0), 1.2f, q.who == (me >= 0 ? f[me].crew : 0) ? 1.0f : .75f);
                }
            }
        }
        for (int i = 0; i < w->bases; i++) {
            const Site& st = w->site[i];
            Hold& h = hold[i];
            if (st.home >= 0 || winner >= 0) continue;
            int n[CREWS] = {};
            for (int b = st.beacon0; b < st.beacon0 + st.beacons; b++)
                if (post[b].owner >= 0) n[post[b].owner]++;
            for (int c = 0; c < CREWS; c++) {
                bool run = c != h.owner && n[c] * 2 > st.beacons && reach(c, i);
                h.timer[c] = run ? h.timer[c] + DT / (n[c] == st.beacons ? 40.0f : 65.0f) : tmax(0.0f, h.timer[c] - DT / 30);
                if (h.timer[c] < 1) continue;
                int was = h.owner;
                h.owner = c, h.store *= .5f, h.cut = h.work = 0, h.alarm = 0; // half of what lay there is left
                if (me >= 0 && owned(c) == WIN - 1 && c == f[me].crew) turn("%s FELL, AND ONE MORE WOULD DO", st.name);
                else turn("%s TOOK %s", CREW[c], st.name);
                for (int g = 0; g < command_ && me >= 0; g++)
                    if (cmd[g].kind == OR_TAKE && cmd[g].site == i && f[me].crew == c) workedOut(g);
                for (float& t : h.timer) t = 0;
                for (int b = st.beacon0; b < st.beacon0 + st.beacons; b++) post[b].owner = c, post[b].hold = 1;
                stat[4]++;
                announce(c, "%s TAKES %s", CREW[c], st.name);
                for (size_t k = 0; k < f.size(); k++)
                    if (f[k].alive && f[k].crew == c && flat(f[k].p - st.p) < 120) {
                        earn((int)k, 300, "BASE TAKEN");
                        if ((int)k == me) did(O_BASE), tally[4]++, tally_(N_BASE);
                    }
                if (me >= 0 && f[me].crew == c) tell(S_TAKEN, .8f);
                else if (me >= 0 && f[me].crew == was) tell(S_LOST, .8f);
                break;
            }
        }
        for (size_t i = 0; i < f.size(); i++) { // the guns of a landing keep strangers out
            const Fighter& q = f[i];
            if (!q.alive || q.at < w->bases) continue;
            const Site& st = w->site[q.at];
            if (st.home == q.crew || flat(q.p - st.p) > 92) continue;
            if (q.ride >= 0) { if (q.chair == 0) dent(q.ride, 260 * DT, -1, -1, st.p); }
            else wound((int)i, 45 * DT, -1, -1, st.p);
        }
        if (winner < 0 && tutor < 0) { // the first mission ends by its own steps
            clock += DT;
            int lead = 0;
            long long worth[CREWS] = {}; // bases first. When time runs out at a tie: control points held, then kills
            for (const Post& q : post)
                if (q.owner >= 0) worth[q.owner] += 1000000000ll;
            if (clock > TIDE)
                for (const Fighter& q : f) worth[q.crew] += q.kills;
            for (int c = 1; c < CREWS; c++)
                if (owned(c) > owned(lead) || (owned(c) == owned(lead) && worth[c] > worth[lead])) lead = c;
            const int won = decided();
            if (won >= 0) lead = won;
            else if (clock > TIDE && MAPDEF[w->map].design == D_HOME) lead = keeper; // a home that did not fall was held
            if (won >= 0 || clock > TIDE) {
                winner = lead, over = 20, wins[lead]++;
                announce(lead, "%s WINS THE BATTLE", CREW[lead]);
                if (me >= 0) {
                    tell(f[me].crew == lead ? S_WIN : S_LOST, 1);
                    if (f[me].crew == lead) tally[7]++, tally_(N_WIN);
                    tally_(N_BATTLE);
                    earn(me, f[me].crew == lead ? 1500.0f : 500.0f, f[me].crew == lead ? "BATTLE WON" : "BATTLE FOUGHT");
                }
            }
            // now and then everything at one contested base counts double
            if ((alertT -= DT) <= 0) {
                if (alert >= 0) alert = -1, alertT = 150, announce(-1, "ALERT OVER");
                else {
                    int best = -1, most = 20;
                    for (int i = 0; i < w->bases; i++) {
                        const int* n = hold[i].count;
                        const int fight = n[0] + n[1] + n[2] - tmax(n[0], tmax(n[1], n[2]));
                        if (w->site[i].home < 0 && fight > most) most = fight, best = i;
                    }
                    alertT = best >= 0 ? 180.0f : 15.0f;
                    if (best >= 0) alert = best, announce(-1, "ALERT: %s. ALL POINTS THERE x2 FOR 3:00", w->site[best].name), tell(S_BEACON, .5f, .7f);
                }
            }
        } else if ((over -= DT) <= 0 && me < 0) { // behind the title it goes on by itself; for you the app opens the report
            deal(), announce(-1, "A NEW BATTLE BEGINS"), alert = -1, alertT = 200;
            for (int& t : tally) t = 0;
            for (Fighter& q : f) q.score = 0, q.kills = q.deaths = 0;
        }
    }

    void lock() { // aim a guided launcher at a vehicle for a second and its rocket will follow it
        blind = tmax(0.0f, blind - DT * .45f);
        const int was = lockOn;
        int best = -1;
        if (me >= 0 && f[me].alive && f[me].ride < 0 && f[me].c.aim && is(gunOf(f[me], f[me].slot), TR_LOCK)) {
            const Fighter& q = f[me];
            const vec3 e = eye(q), d = aimDir(q.yaw, q.pitch);
            float b = .993f;
            for (size_t k = 0; k < m.size(); k++) {
                const Machine& o = m[k];
                if (!o.alive || o.crew == q.crew) continue;
                const vec3 to = o.p + V(0, CRAFT[o.kind].mid + .4f, 0) - e;
                const float l = len(to), a = dot(to, d) / tmax(l, .1f) + ((int)k == was ? .003f : 0);
                if (l < 400 && a > b && w->clear(e, e + to) && !smoked(e, e + to)) b = a, best = (int)k;
            }
        }
        if (best != was || best < 0) lockT = 0;
        lockOn = best;
        if (best < 0) return;
        const float t = lockT;
        lockT = tmin(1.0f, lockT + DT);
        if (t < 1 && lockT >= 1) tell(S_LOCK, .7f, 1.5f);
        else if (lockT < 1 && (int)(t * 5) != (int)(lockT * 5)) tell(S_LOCK, .35f);
    }

    // ---- one sixtieth of a second. `my` is what you want to do
    void step(const Ctl& my) {
        tick++;
        for (Fighter& q : f) q.old = q.p, q.oldYaw = q.yaw;
        for (Machine& o : m) o.old = o.p, o.oldYaw = o.yaw;
        rehash();
        if (range && peace) { // nobody else is here
        } else if (range) { // a parked carrier to shoot at, always there and always whole
            Machine& o = m[0];
            if (!o.alive) o = Machine(), o.alive = true, o.kind = C_APC, o.crew = o.make = rangeFoe(), o.hp = hpOf(o), o.p = o.old = rangeSpot(42, -19), o.yaw = o.oldYaw = o.tyaw = rangeYaw + PI / 2;
            o.empty = 0;
            Machine& air = m[1]; // a gunship that hangs in the air
            if (!air.alive && (air.back += DT) > 2) air = Machine(), air.alive = true, air.kind = C_SHIP, air.crew = air.make = rangeFoe(), air.hp = hpOf(air), air.power = 1, air.yaw = air.oldYaw = air.tyaw = rangeYaw + PI * .6f;
            if (air.alive) air.p = rangeSpot(100, -34) + V(4 * sinf(tick * DT * .4f), 28 + sinf(tick * DT * .9f), 0), air.roll = .05f * sinf(tick * DT * .6f);
            Machine& own = m[2]; // a tank of yours that needs repair
            if (!own.alive) own = Machine(), own.alive = true, own.kind = C_TANK, own.crew = own.make = f[me].crew, own.hp = hpOf(own) * .4f, own.p = own.old = rangeSpot(17, 19), own.yaw = own.oldYaw = own.tyaw = rangeYaw - PI / 2;
            own.empty = 0;
            if (own.hp >= hpOf(own) && (own.stuck += DT) > 3) own.hp = hpOf(own) * .4f, own.stuck = 0;
            Sentry& post_ = s[0]; // and a sentry of theirs
            if (!post_.alive && (post_.think += DT) > 2) post_ = Sentry(), post_.alive = true, post_.crew = rangeFoe(), post_.owner = rangeFoe() * per, post_.hp = 260, post_.p = rangeSpot(20, 10), post_.yaw = rangeYaw + PI;
            if (f[me].alive) f[me].nades = tmax(f[me].nades, 2);
        } else if (tick % 60 == 0) command(1);
        if (tick % 6 == 0) {
            sky = range ? day::at(peace ? 17.2 * 60 : 11 * 60, w->map, w->site[0].p.y, 0, W_PUFFS) : day::at(dayClock, w->map, w->site[0].p.y, tick * DT, weather);
        }
        if (!range) dayClock += DT;
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            if (!q.alive) {
                q.body -= DT;
                q.revive = tmax(0.0f, q.revive - DT * .1f);
                if (q.body > 0 && !q.ground) { // shot in the air or blown out of a gunship: down to the ground
                    q.v.y = tmax(-30.0f, tmin(q.v.y, 0.0f) - 16 * DT), q.p.y += q.v.y * DT;
                    const float fl = w->floorAt(q.p, .36f);
                    if (q.p.y <= fl) q.p.y = fl, q.v = V(0, 0, 0), q.ground = true;
                }
                if ((int)i == me) {
                    respawn -= DT;
                    continue;
                }
                if ((q.wait -= DT) <= 0) spawnBot((int)i);
                continue;
            }
            q.calm += DT, q.loud -= DT, q.shown -= DT;
            if (q.flash > 0) q.flash -= DT;
            if (q.safe > 0 && !(q.at >= 0 && World::inside(w->site[q.at].room, q.p + V(0, 1, 0)))) q.safe -= DT; // it only runs out once you are through the door
            if (q.calm > 5 && q.shield < maxShield(q)) q.shield = tmin(maxShield(q), q.shield + 22 * DT);
            if (q.shield > maxShield(q) && q.active <= 0) q.shield = tmax(maxShield(q), q.shield - 40 * DT);
            if (q.calm > 11 && q.hp < hpMax(q)) q.hp = tmin((float)hpMax(q), q.hp + 6 * DT);
            if ((int)i == me) q.c = my;
        }
        // First everybody thinks at once: they look at each other and change only themselves. Then everybody walks at once.
        // What touches others (shooting, healing, climbing out) follows one after the other, always in the same order.
        gang().run((int)f.size(), 24, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || i == me) return;
            Roll own(q.dice);
            if (range) { target(i); return; }
            if ((q.think -= DT) <= 0 || q.goal < 0) mind(i);
            if (q.ride >= 0) botCraft(i);
            else botFoot(i);
        });
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            if (q.bail) q.bail = false, leave((int)i);
            if (q.jammed) {
                q.jammed = false, stat[3]++;
                Machine* o = q.ride >= 0 && q.chair == 0 ? &m[q.ride] : 0;
                vec3 to = o ? o->p : V(0, 0, 0);
                if (o && !isAir(o->kind) && !isGiant(o->kind) && (me < 0 || flat(o->p - ear) > 90))
                    for (int n = 0; n < 5 && w->freed(to, o->run && o->dest >= 0 ? w->dockWay(o->run == 2 && o->from >= 0 ? o->from : o->dest) : q.goal >= 0 ? q.goal : 0); n++) {
                        bool taken = false; // never into another one: then a little further on
                        for (const Machine& e : m) taken = taken || (e.alive && &e != o && flat(e.p - to) < 7);
                        if (!taken) { o->p = o->old = to, o->v = V(0, 0, 0), o->back = 0, o->was = V(0, 0, 0); break; }
                    }
            }
            if (!q.wedged) continue;
            q.wedged = false, stat[2]++, q.markAge = 0;
            if (me < 0 || flat(q.p - ear) > 70) { // only where you cannot see it
                if (q.alive && q.ride < 0 && w->freed(q.p, q.goal)) q.old = q.p, q.v = V(0, 0, 0);
            } else q.goal = goalFor(q);
        }
        gang().run((int)f.size(), 24, [&](int i) {
            Fighter& q = f[i];
            if (!q.alive || q.ride >= 0) return;
            if (q.stun > 0) { // stands there, and can do nothing
                const float yaw = i == me ? q.c.yaw : q.yaw, pitch = i == me ? q.c.pitch : q.pitch;
                q.stun -= DT, q.c = Ctl(), q.c.yaw = yaw, q.c.pitch = pitch;
                if (tick % 20 == i % 20) spark(q.p + V(R(-.4f, .4f), R(.6f, 1.8f), R(-.4f, .4f)), V(0, .5f, 0), .2f, .06f, .01f, V(.6f, .8f, 1), 1, 0, 3);
            }
            Roll own(q.dice);
            walk(i);
        });
        for (size_t i = 0; i < f.size(); i++) {
            Fighter& q = f[i];
            if (q.fall > 0) {
                float d = q.fall;
                q.fall = 0, wound((int)i, d, -1, -1, q.p);
            }
            if (q.alive && q.ride < 0) hands_((int)i, sprints(q));
        }
        for (size_t k = 0; k < m.size(); k++)
            if (m[k].alive && !(range && k == 1)) drive((int)k);
            else if (m[k].flash > 0) m[k].flash -= DT;
        sentries();
        moveShots();
        burning();
        moveNades();
        traps();
        lock();
        supports();
        works();
        dolls();
        if (!range) ground(), supplies(), steal();
        if (me >= 0) {
            const Fighter& q = f[me];
            since += DT, chainT -= DT, scan -= DT, callWait -= DT;
            if (chainT <= 0) chain = 0;
            for (int k = 1; k <= MATES && !range && q.alive && q.ride < 0 && since > 3; k++) { // whoever lost you catches up out of sight
                Fighter& e = f[me + k];
                if (!e.alive || !e.mate) continue;
                if (e.ride >= 0) { if (e.chair) leave(me + k); continue; } // you got out, and so do they
                const vec3 to = e.p - q.p, from = order ? orderAt : q.p;
                e.lost = flat(e.p - from) > 75 || e.stuck > 2 ? e.lost + DT : 0;
                vec3 p;
                if (e.lost > 5 && dot(norm(to), aimDir(q.yaw, 0)) < .3f && !order && q.ground && behindYou(p)) e.p = e.old = p, e.v = V(0, 0, 0), e.lost = 0, e.markAge = 0, e.stuck = 0;
            }
            if (q.alive && q.ride >= 0 && q.chair == 0 && tick % 30 == 0 && len(m[q.ride].v) < 4 && m[q.ride].kind != C_ARTY) callRide(); // whoever of your fireteam is near gets in
            supply = hold[storeNear(q.p, q.crew)].store, medalT -= DT, turnT -= DT;
            hitMark -= DT, killMark -= DT, headMark -= DT, hurt = tmax(0.0f, hurt - DT * .5f), shake = tmax(0.0f, shake - DT * 1.4f);
            (void)q;
        }
        for (size_t i = 0; i < flare.size(); i++)
            if ((flare[i].t += DT) >= flare[i].life) flare[i] = flare.back(), flare.pop_back(), i--;
        for (size_t i = 0; i < puff.size(); i++) {
            Puff& q = puff[i];
            q.t += DT;
            if (q.t >= q.life) {
                puff[i] = puff.back(), puff.pop_back(), i--;
                continue;
            }
            q.v = q.v * (1 - tmin(1.0f, q.drag * DT)), q.v.y += q.rise * DT, q.p += q.v * DT;
        }
        for (size_t i = 0; i < trail.size(); i++)
            if ((trail[i].t += DT) > TRAILTIME) trail[i] = trail.back(), trail.pop_back(), i--;
        for (size_t i = 0; i < mark.size(); i++) {
            mark[i].pop = tmax(0.0f, mark[i].pop - DT * 7);
            if ((mark[i].t += DT) > 1.1f) mark.erase(mark.begin() + i), i--;
        }
        for (size_t i = 0; i < feed.size(); i++)
            if ((feed[i].t += DT) > 6) feed.erase(feed.begin() + i), i--;
        for (size_t i = 0; i < news.size(); i++)
            if ((news[i].t += DT) > 6) news.erase(news.begin() + i), i--;
        for (size_t i = 0; i < pop.size(); i++)
            if ((pop[i].t += DT) > 3) pop.erase(pop.begin() + i), i--;
    }
    // the machine you could climb into from here
    int within(int i) const {
        const Fighter& q = f[i];
        int at = -1;
        float b = 2.4f;
        for (size_t k = 0; k < m.size(); k++)
            if (m[k].alive && m[k].crew == q.crew && !under(m[k]) && flat(m[k].p - q.p) < CRAFT[m[k].kind].half.z + 12 && seatFor(i, m[k]) >= 0) {
                const float d = gapTo(m[k], q.p + V(0, 1, 0));
                if (d < b) b = d, at = (int)k;
            }
        return at;
    }
};
