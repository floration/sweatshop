// props.h - everything about the game that can be changed: enemies, weapons, items, recipes, you, drones, lightning, hail.
// RULE: no numbers like that in the game's code. A new one gets a place in one of these structs and a line in the table under it, and with that
// alone it is on the editor's pages, in world.txt, in the saved layout and in undo. Leave the keys (second column) alone once they're out: worlds use them.
#pragma once
#include "items.h"
#include <stddef.h>
#include <string>

enum { K_NUM, K_PCT, K_INT, K_YES, K_LIST, K_ITEM };   // the first two are kept as floats (a percentage as 0..1), the rest as ints. K_ITEM: lo says where it has to be worn (WT_), 0 anything, -1 weapons only
struct Tune { const char *group, *key, *label; int kind; size_t at; float lo, hi, step; const char* unit; const char* const* names; };   // group: the heading it stands under; a digit in front puts it on that page

// ------------------------------------------------------------------ enemies
enum { MD_SOLDIER, MD_MASKED, MD_ORANGE, MD_WHITE, MD_WARDEN, MD_N }; static const char* MODEL_NAME[] = { "soldier", "masked man", "orange hazmat", "white hazmat", "iron warden", 0 };
enum { BH_SOLDIER, BH_PHASER, BH_N }; static const char* BEHAVE_NAME[] = { "soldier", "phasing", 0 };
static const char* WEAR_NAME[] = { "head", "body", "shirt", "hands", "legs", "socks", "feet", "neck" };
struct EnemyP {
    int model = MD_SOLDIER, behave = BH_SOLDIER; float hp = 88;
    int wear[8] = { I_GASMASK, -1, -1, -1, I_PANTS, -1, I_BOOTS, -1 }; float wearLeft = .15f;
    int gun[4] = { W_SMG, -1, -1, -1 }, gunW[4] = { 1, 1, 1, 1 }, lock = 1; float ammoP = .7f, ammoK = .8f; int carry[3] = { -1, -1, -1 }, carryN[3] = { 1, 1, 1 }; float carryP[3] = { 1, 1, 1 }; int lootLo = 1, lootHi = 3;
    float dmg = 1, spread = 1, pause = 1, react = .35f, aim = .45f, duck = .38f, prone = .30f;
    float walk = 1.9f, run = 5.4f, runIn = 4.8f, turn = 7, stance = 4;
    float patrol = 6, patrolIn = 3; int hold = 0; float closer = 3.5f, dist = 14, aside = 8, lost = 14, lostIn = 25, call = 18;
    float see = 62, fov = 150, notice = 1, crouched = .5f, near_ = 1.5f, sneak = 0, steps = 12, running = 22, shots = 65, booms = 70;
    float stayLo = 1.6f, stayHi = 2.0f, side = 4.4f, ahead = 4.5f, phase = .24f; int throws = 1; float nade = 40, nadeR = 5; int stabs = 1; float backAt = 8.5f, gone = .28f, knife = .75f, reach = 1.9f, glide = 6.2f, stab = 999;
    float rate = 1; int burstLo = 0, burstHi = 0; float shotV = 1, boom = 1;
    int headOnly = 0; float down = 0, backUp = .3f, console = 2.2f;
    int charges = 0; float chgLo = 7, chgHi = 12, chgNear = 5, chgFar = 34, wind = 1.4f, rush = 14, rushFar = 28, ram = 999, arc = 18, arcGap = .4f, arcLife = 4, arcR = .9f;
};
#define T_(kind, f, group, key, label, lo, hi, step, unit) { group, key, label, kind, offsetof(TT, f), lo, hi, step, unit, 0 }
#define TL(f, group, key, label, names) { group, key, label, K_LIST, offsetof(TT, f), 0, 0, 1, "", names }
typedef EnemyP TT_e;
#define TT TT_e
static const Tune ENEMY_T[] = {
    TL(model, "1what they are", "model", "looks like", MODEL_NAME), TL(behave, "1what they are", "behavior", "fights like", BEHAVE_NAME), T_(K_NUM, hp, "1what they are", "health", "health", 1, 20000, 1, ""),
    T_(K_ITEM, wear[0], "1what they wear", "wear_head", "head", WT_HEAD, 0, 1, ""), T_(K_ITEM, wear[1], "1what they wear", "wear_body", "body", WT_BODY, 0, 1, ""), T_(K_ITEM, wear[2], "1what they wear", "wear_shirt", "shirt", WT_SHIRT, 0, 1, ""), T_(K_ITEM, wear[3], "1what they wear", "wear_hands", "hands", WT_HANDS, 0, 1, ""), T_(K_ITEM, wear[4], "1what they wear", "wear_legs", "legs", WT_LEGS, 0, 1, ""), T_(K_ITEM, wear[5], "1what they wear", "wear_socks", "socks", WT_SOCKS, 0, 1, ""), T_(K_ITEM, wear[6], "1what they wear", "wear_feet", "feet", WT_FEET, 0, 1, ""), T_(K_ITEM, wear[7], "1what they wear", "wear_neck", "neck", WT_NECK, 0, 1, ""),
    T_(K_PCT, wearLeft, "1what they wear", "wear_loot", "each can be looted", 0, 1, .05f, "%"),
    T_(K_ITEM, gun[0], "1weapon, one of these", "weapon_1", "weapon", -1, 0, 1, ""), T_(K_INT, gunW[0], "1weapon, one of these", "weapon_1_chance", "   chance", 0, 20, 1, ""), T_(K_ITEM, gun[1], "1weapon, one of these", "weapon_2", "or", -1, 0, 1, ""), T_(K_INT, gunW[1], "1weapon, one of these", "weapon_2_chance", "   chance", 0, 20, 1, ""),
    T_(K_ITEM, gun[2], "1weapon, one of these", "weapon_3", "or", -1, 0, 1, ""), T_(K_INT, gunW[2], "1weapon, one of these", "weapon_3_chance", "   chance", 0, 20, 1, ""), T_(K_ITEM, gun[3], "1weapon, one of these", "weapon_4", "or", -1, 0, 1, ""), T_(K_INT, gunW[3], "1weapon, one of these", "weapon_4_chance", "   chance", 0, 20, 1, ""), T_(K_YES, lock, "1weapon, one of these", "weapon_locked", "locked to its owner", 0, 1, 1, ""),
    T_(K_PCT, ammoP, "1in their pockets", "rounds_chance", "rounds for it: chance", 0, 1, .05f, "%"), T_(K_PCT, ammoK, "1in their pockets", "rounds_most", "   up to, of a magazine", 0, 5, .1f, "%"),
    T_(K_ITEM, carry[0], "1in their pockets", "carry_1", "also carries", 0, 0, 1, ""), T_(K_INT, carryN[0], "1in their pockets", "carry_1_most", "   up to", 1, 30, 1, ""), T_(K_PCT, carryP[0], "1in their pockets", "carry_1_chance", "   chance", 0, 1, .05f, "%"), T_(K_ITEM, carry[1], "1in their pockets", "carry_2", "also carries", 0, 0, 1, ""), T_(K_INT, carryN[1], "1in their pockets", "carry_2_most", "   up to", 1, 30, 1, ""), T_(K_PCT, carryP[1], "1in their pockets", "carry_2_chance", "   chance", 0, 1, .05f, "%"),
    T_(K_ITEM, carry[2], "1in their pockets", "carry_3", "also carries", 0, 0, 1, ""), T_(K_INT, carryN[2], "1in their pockets", "carry_3_most", "   up to", 1, 30, 1, ""), T_(K_PCT, carryP[2], "1in their pockets", "carry_3_chance", "   chance", 0, 1, .05f, "%"), T_(K_INT, lootLo, "1in their pockets", "things_least", "random things, at least", 0, 12, 1, ""), T_(K_INT, lootHi, "1in their pockets", "things_most", "   at most", 0, 12, 1, ""),

    T_(K_PCT, dmg, "2shooting", "damage", "damage, of the weapon's", 0, 5, .05f, "%"), T_(K_PCT, spread, "2shooting", "inaccuracy", "inaccuracy", 0, 5, .05f, "%"), T_(K_PCT, pause, "2shooting", "pauses", "pauses between bursts", .1f, 5, .05f, "%"), T_(K_NUM, react, "2shooting", "reaction", "time to react to you", 0, 5, .05f, " s"), T_(K_NUM, aim, "2shooting", "aiming", "time to aim", 0, 5, .05f, " s"), T_(K_PCT, duck, "2shooting", "duck", "ducks to shoot", 0, 1, .05f, "%"), T_(K_PCT, prone, "2shooting", "prone", "lies down to shoot", 0, 1, .05f, "%"), T_(K_NUM, reach, "2shooting", "knife_reach", "a knife reaches", .5f, 6, .1f, " m"),
    T_(K_PCT, rate, "2shooting", "shot_gap", "time between shots", .1f, 5, .05f, "%"), T_(K_INT, burstLo, "2shooting", "burst_least", "shots in a burst, 0 as usual", 0, 100, 1, ""), T_(K_INT, burstHi, "2shooting", "burst_most", "   at most", 0, 100, 1, ""), T_(K_PCT, shotV, "2shooting", "rocket_speed", "rockets, grenades: speed", .1f, 5, .05f, "%"), T_(K_PCT, boom, "2shooting", "rocket_radius", "   radius", .1f, 5, .05f, "%"),
    T_(K_NUM, walk, "2speed", "walk_speed", "patrolling", 0, 15, .1f, " m/s"), T_(K_NUM, run, "2speed", "run_speed", "running outside", 0, 20, .1f, " m/s"), T_(K_NUM, runIn, "2speed", "run_speed_inside", "running inside", 0, 20, .1f, " m/s"), T_(K_NUM, turn, "2speed", "turn_speed", "turning", .5f, 20, .5f, ""), T_(K_NUM, stance, "2speed", "duck_speed", "ducking and getting up", .5f, 15, .5f, ""),
    T_(K_NUM, patrol, "2where they go", "patrol", "walks around, outside", 0, 80, 1, " m"), T_(K_NUM, patrolIn, "2where they go", "patrol_inside", "walks around, inside", 0, 30, 1, " m"), T_(K_YES, hold, "2where they go", "stays", "never leaves their place", 0, 1, 1, ""), T_(K_NUM, dist, "2where they go", "distance", "comes no closer than", 0, 60, 1, " m"), T_(K_NUM, closer, "2where they go", "closer", "steps closer by, at most", 0, 20, .5f, " m"), T_(K_NUM, aside, "2where they go", "aside", "   and aside by, at most", 0, 30, .5f, " m"), T_(K_NUM, lost, "2where they go", "gives_up", "gives up after, outside", 0, 120, 1, " s"), T_(K_NUM, lostIn, "2where they go", "gives_up_inside", "gives up after, inside", 0, 120, 1, " s"),
    T_(K_NUM, stayLo, "4phasing (masked man)", "stands_least", "stands still, at least", .2f, 10, .1f, " s"), T_(K_NUM, stayHi, "4phasing (masked man)", "stands_most", "   at most", .2f, 10, .1f, " s"), T_(K_NUM, side, "4phasing (masked man)", "phase_side", "phases to the side", 0, 15, .1f, " m"), T_(K_NUM, ahead, "4phasing (masked man)", "phase_closer", "   and closer by", 0, 15, .1f, " m"), T_(K_NUM, phase, "4phasing (masked man)", "phase_time", "   which takes", .05f, 2, .01f, " s"), T_(K_YES, throws, "4phasing (masked man)", "grenades", "throws grenades", 0, 1, 1, ""), T_(K_NUM, nade, "4phasing (masked man)", "grenade_damage", "   damage", 0, 500, 5, ""), T_(K_NUM, nadeR, "4phasing (masked man)", "grenade_radius", "   radius", .5f, 20, .5f, " m"),
    T_(K_YES, stabs, "4phasing (masked man)", "stabs", "stabs you from behind", 0, 1, 1, ""), T_(K_NUM, backAt, "4phasing (masked man)", "behind_from", "   once closer than", 1, 40, .5f, " m"), T_(K_NUM, gone, "4phasing (masked man)", "gone_time", "   gone for", .05f, 3, .01f, " s"), T_(K_NUM, knife, "4phasing (masked man)", "knife_time", "   then knife comes down after", .1f, 5, .05f, " s"), T_(K_NUM, glide, "4phasing (masked man)", "follow_speed", "   follows you at", 0, 15, .1f, " m/s"), T_(K_NUM, stab, "4phasing (masked man)", "knife_damage", "   knife damage", 0, 999, 1, ""),
    T_(K_YES, headOnly, "4taking hits (iron warden)", "head_only", "only the head can be hurt", 0, 1, 1, ""), T_(K_NUM, down, "4taking hits (iron warden)", "stun_time", "drained: kneels for (0 dies)", 0, 60, .5f, " s"), T_(K_PCT, backUp, "4taking hits (iron warden)", "stun_health", "   then gets up with health", .01f, 1, .05f, "%"), T_(K_NUM, console, "4taking hits (iron warden)", "stun_knife_reach", "   knife in the back from", .5f, 6, .1f, " m"),
    T_(K_YES, charges, "4charging (iron warden)", "charges", "charges at you", 0, 1, 1, ""), T_(K_NUM, chgLo, "4charging (iron warden)", "charge_least", "again after, at least", 0, 60, .5f, " s"), T_(K_NUM, chgHi, "4charging (iron warden)", "charge_most", "   at most", 0, 60, .5f, " s"), T_(K_NUM, chgNear, "4charging (iron warden)", "charge_from", "when you're further than", 0, 60, 1, " m"), T_(K_NUM, chgFar, "4charging (iron warden)", "charge_to", "   and closer than", 0, 100, 1, " m"), T_(K_NUM, wind, "4charging (iron warden)", "charge_up", "charges up for", .1f, 10, .1f, " s"), T_(K_NUM, rush, "4charging (iron warden)", "charge_speed", "runs at", 1, 40, .5f, " m/s"), T_(K_NUM, rushFar, "4charging (iron warden)", "charge_length", "   this far", 1, 120, 1, " m"), T_(K_NUM, ram, "4charging (iron warden)", "charge_damage", "   damage if it hits you", 0, 999, 1, ""),
    T_(K_NUM, arc, "4charging (iron warden)", "sparks_damage", "electricity: damage", 0, 999, 1, ""), T_(K_NUM, arcGap, "4charging (iron warden)", "sparks_gap", "   again every", .05f, 5, .05f, " s"), T_(K_NUM, arcLife, "4charging (iron warden)", "sparks_time", "   stays for", 0, 60, .5f, " s"), T_(K_NUM, arcR, "4charging (iron warden)", "sparks_radius", "   reaches", .2f, 6, .1f, " m"),

    T_(K_NUM, see, "3seeing", "sight", "sees you from", 0, 200, 1, " m"), T_(K_NUM, fov, "3seeing", "sight_angle", "how wide they look", 10, 360, 5, " deg"), T_(K_PCT, notice, "3seeing", "notice", "how fast they notice", .1f, 5, .05f, "%"), T_(K_PCT, crouched, "3seeing", "notice_crouched", "   when you crouch", 0, 1, .05f, "%"), T_(K_NUM, call, "3seeing", "calls", "alarms friends within", 0, 150, 1, " m"),
    T_(K_NUM, near_, "3feels and hears you within", "senses", "whatever you do", 0, 40, .5f, " m"), T_(K_NUM, sneak, "3feels and hears you within", "hears_sneaking", "your steps, crouched", 0, 60, .5f, " m"), T_(K_NUM, steps, "3feels and hears you within", "hears_walking", "your steps, walking", 0, 80, .5f, " m"), T_(K_NUM, running, "3feels and hears you within", "hears_running", "your steps, running", 0, 100, .5f, " m"), T_(K_NUM, shots, "3feels and hears you within", "hears_shots", "your shots", 0, 250, 1, " m"), T_(K_NUM, booms, "3feels and hears you within", "hears_explosions", "explosions, lightning", 0, 250, 1, " m") };
#undef TT

struct EnemyD { std::string name, about; EnemyP p; };
static std::vector<EnemyD> defaultEnemies() {
    std::vector<EnemyD> v(6); v[0].name = "smg soldier"; v[1].name = "rifleman"; v[1].p.gun[0] = W_RIFLE; v[2].name = "masked man"; EnemyP& m = v[2].p; m.model = MD_MASKED; m.behave = BH_PHASER; m.hp = 180; for (int& w : m.wear) w = -1; m.gun[0] = W_KNIFE; m.carry[0] = I_GREN; m.carryN[0] = 2; m.lootLo = 2; m.sneak = 3; m.turn = 9;
    v[3].name = "orange hazmat"; EnemyP& o = v[3].p; o.model = MD_ORANGE; o.wear[3] = I_GLOVES; o.wear[4] = -1; o.gunW[0] = 3; o.gun[1] = W_RIFLE; v[4].name = "white hazmat"; EnemyP& w = v[4].p; w.model = MD_WHITE; w.wear[3] = I_GLOVES; w.wear[4] = -1; w.gun[1] = W_RIFLE;
    v[5].name = "iron warden"; EnemyP& b = v[5].p; b.model = MD_WARDEN; b.hp = 1600; for (int& q : b.wear) q = -1; b.wear[6] = I_BOOTS; b.gun[0] = W_ROCKET; b.ammoP = 1; b.ammoK = 3; b.lootLo = 3; b.lootHi = 5; b.dmg = .5f; b.pause = .5f; b.duck = b.prone = 0; b.rate = .7f; b.burstLo = 4; b.burstHi = 6; b.shotV = .55f; b.boom = .5f; b.walk = 1.1f; b.run = 2.6f; b.runIn = 2.2f; b.turn = 4; b.patrol = 4; b.lost = 25; b.headOnly = 1; b.down = 8; b.charges = 1; return v; }

// ------------------------------------------------------------------ weapons, items
typedef WpnDef TT_w;
#define TT TT_w
static const Tune WPN_T[] = {
    T_(K_NUM, dmg, "1in your hands", "damage", "damage", 0, 1000, 1, ""), T_(K_INT, mag, "1in your hands", "magazine", "rounds in a magazine", 0, 200, 1, ""), T_(K_NUM, gap, "1in your hands", "gap", "time between shots", .02f, 5, .005f, " s"), T_(K_NUM, reload, "1in your hands", "reload", "reloading takes", 0, 10, .05f, " s"), T_(K_YES, autoFire, "1in your hands", "automatic", "keeps firing while held", 0, 1, 1, ""), T_(K_NUM, spread, "1in your hands", "spread", "spread", 0, .3f, .0002f, ""), T_(K_NUM, kick, "1in your hands", "recoil", "recoil", 0, .3f, .001f, ""), T_(K_NUM, radius, "1in your hands", "radius", "explosion's radius", 0, 30, .5f, " m"), T_(K_NUM, fly, "1in your hands", "flight", "grenade's or rocket's speed", 0, 150, 1, " m/s"), T_(K_PCT, loud, "1in your hands", "loudness", "how loud it is", 0, 3, .05f, "%"), T_(K_INT, pick, "1in your hands", "found_rounds", "rounds next to a found one", 0, 200, 1, ""),
    T_(K_NUM, fDmg, "2in an enemy's hands", "enemy_damage", "damage", 0, 1000, 1, ""), T_(K_NUM, fSpread, "2in an enemy's hands", "enemy_spread", "spread", 0, .5f, .001f, ""), T_(K_INT, lo, "2in an enemy's hands", "enemy_burst_least", "shots in a burst, at least", 1, 100, 1, ""), T_(K_INT, hi, "2in an enemy's hands", "enemy_burst_most", "   at most", 1, 100, 1, ""), T_(K_NUM, fGap, "2in an enemy's hands", "enemy_gap", "time between shots", .02f, 5, .01f, " s"), T_(K_NUM, fPause, "2in an enemy's hands", "enemy_pause", "pause between bursts", 0, 10, .05f, " s"), T_(K_INT, sets, "2in an enemy's hands", "enemy_bursts", "bursts before moving, up to", 1, 20, 1, ""), T_(K_NUM, fAim, "2in an enemy's hands", "enemy_aim", "extra time to aim", 0, 5, .05f, " s") };
#undef TT
typedef ItemDef TT_i;
#define TT TT_i
static const Tune ITEM_T[] = {
    T_(K_INT, stack, "1the thing itself", "stack", "fit in one place", 1, 999, 1, ""), T_(K_INT, armor, "1the thing itself", "armor", "less damage while worn", 0, 100, 1, "%"), T_(K_INT, heal, "1the thing itself", "heals", "heals", 0, 500, 1, ""),
    T_(K_INT, lies, "1finding it", "lies_around", "lies around: chance", 0, 100, 1, ""), T_(K_INT, liesN, "1finding it", "lies_around_most", "   up to", 1, 60, 1, ""), T_(K_INT, pocket, "1finding it", "in_pockets", "random thing in pockets: chance", 0, 100, 1, ""), T_(K_INT, pocketN, "1finding it", "in_pockets_most", "   up to", 1, 60, 1, "") };
#undef TT
typedef Recipe TT_r;
#define TT TT_r
static const Tune RECIPE_T[] = { T_(K_ITEM, a, "1recipe", "this", "this", 0, 0, 1, ""), T_(K_ITEM, b, "1recipe", "and", "and this", 0, 0, 1, ""), T_(K_ITEM, out, "1recipe", "makes", "makes", 0, 0, 1, ""), T_(K_INT, n, "1recipe", "many", "   how many", 1, 60, 1, ""), T_(K_ITEM, keep, "1recipe", "stays", "only a tool, isn't used up", 0, 0, 1, "") };
#undef TT

// ------------------------------------------------------------------ you and the world's dangers
struct GameP {
    float hp = 100, run = 8, walk = 3.8f, crouch = .45f, zoom = .5f, jump = 5.2f, armor = .40f, head = 3, back = 200, self = .45f;
    int gear[EQ_N] = { -1, -1, W_PISTOL, W_KNIFE, -1, -1, -1, I_TSHIRT, -1, -1, -1, -1, I_PANTS, I_SOCKS, I_SNEAKERS }, bag[5] = { I_9MM, I_BANDAGE, -1, -1, -1 }, bagN[5] = { 68, 2, 1, 1, 1 };
    float inside = .28f, bolt = .35f;
    float dSpeed = 9, dDive = 25, dSee = 45, dWait = .75f, dDmg = 95, dR = 5, dShot = 27, dLo = 5, dHi = 10;
    float sWarn = 2.5f, sR = 5, sYou = 70, sThem = 200, hLo = 4, hHi = 7, hGapLo = .6f, hGapHi = 1.6f;
    int junk = 3, junkT = 5, junkR = 3; float meds = .55f; int suits = 1;
};
typedef GameP TT_g;
#define TT TT_g
#define GEAR(i, s, l, wt) T_(K_ITEM, gear[i], "1you start with", "start_" s, l, wt, 0, 1, "")
#define BAGS(i, s) T_(K_ITEM, bag[i], "1in the bag", "bag_" s, "in the bag", 0, 0, 1, ""), T_(K_INT, bagN[i], "1in the bag", "bag_" s "_many", "   how many", 1, 200, 1, "")
static const Tune GAME_T[] = {
    T_(K_NUM, hp, "1you", "health", "health", 1, 1000, 1, ""), T_(K_NUM, run, "1you", "run_speed", "running", 1, 25, .1f, " m/s"), T_(K_NUM, walk, "1you", "walk_speed", "walking (shift)", .5f, 25, .1f, " m/s"), T_(K_PCT, crouch, "1you", "crouch_speed", "crouched, of running", .05f, 1, .05f, "%"), T_(K_PCT, zoom, "1you", "zoom_speed", "aiming, of running", .05f, 1, .05f, "%"), T_(K_NUM, jump, "1you", "jump", "jump", 0, 20, .1f, " m/s"), T_(K_PCT, armor, "1you", "armor_most", "armor stops, at most", 0, 1, .05f, "%"), T_(K_NUM, head, "1you", "head_shots", "shots to a head hurt times", 1, 20, .5f, ""), T_(K_NUM, back, "1you", "knife_unseen", "knife, on who hasn't seen you", 0, 1000, 5, ""), T_(K_PCT, self, "1you", "own_explosions", "your own explosions hurt you", 0, 1, .05f, "%"),
    GEAR(0, "1", "weapon 1", -1), GEAR(1, "2", "weapon 2", -1), GEAR(2, "3", "weapon 3 (short)", -1), GEAR(3, "4", "weapon 4 (short)", -1), GEAR(4, "head", "head", WT_HEAD), GEAR(5, "neck", "neck", WT_NECK), GEAR(6, "body", "body", WT_BODY), GEAR(7, "shirt", "shirt", WT_SHIRT), GEAR(8, "hands", "hands", WT_HANDS), GEAR(9, "wrist", "wrist", WT_WRIST), GEAR(10, "ring", "ring", WT_RING), GEAR(11, "ring_2", "other ring", WT_RING), GEAR(12, "legs", "legs", WT_LEGS), GEAR(13, "socks", "socks", WT_SOCKS), GEAR(14, "feet", "feet", WT_FEET),
    BAGS(0, "1"), BAGS(1, "2"), BAGS(2, "3"), BAGS(3, "4"), BAGS(4, "5"),
    T_(K_PCT, inside, "2sounds", "sounds_inside", "carry this far inside", 0, 2, .02f, "%"), T_(K_PCT, bolt, "2sounds", "lightning_loudness", "lightning, of an explosion", 0, 2, .05f, "%"),
    T_(K_NUM, dSpeed, "2drones", "drone_speed", "searching", 1, 40, .5f, " m/s"), T_(K_NUM, dDive, "2drones", "drone_dive", "diving at you", 1, 80, .5f, " m/s"), T_(K_NUM, dSee, "2drones", "drone_sight", "see you from", 0, 150, 1, " m"), T_(K_NUM, dWait, "2drones", "drone_wait", "hang there before they dive", 0, 5, .05f, " s"), T_(K_NUM, dDmg, "2drones", "drone_damage", "damage to you", 0, 1000, 1, ""), T_(K_NUM, dR, "2drones", "drone_radius", "explosion's radius", .5f, 30, .5f, " m"), T_(K_NUM, dShot, "2drones", "drone_shot_damage", "damage when shot down", 0, 1000, 1, ""), T_(K_NUM, dLo, "2drones", "drone_next_least", "the next one after, at least", 0, 120, 1, " s"), T_(K_NUM, dHi, "2drones", "drone_next_most", "   at most", 0, 240, 1, " s"),
    T_(K_NUM, sWarn, "2lightning", "lightning_warning", "warns you for", .2f, 10, .1f, " s"), T_(K_NUM, sR, "2lightning", "lightning_radius", "radius", .5f, 30, .5f, " m"), T_(K_NUM, sYou, "2lightning", "lightning_damage", "damage to you", 0, 1000, 1, ""), T_(K_NUM, sThem, "2lightning", "lightning_damage_enemies", "damage to enemies", 0, 1000, 1, ""),
    T_(K_NUM, hLo, "2rock hail", "hail_damage_least", "a rock hurts, at least", 0, 200, 1, ""), T_(K_NUM, hHi, "2rock hail", "hail_damage_most", "   at most", 0, 200, 1, ""), T_(K_NUM, hGapLo, "2rock hail", "hail_gap_least", "one hits you every, at least", .05f, 20, .05f, " s"), T_(K_NUM, hGapHi, "2rock hail", "hail_gap_most", "   at most", .05f, 20, .05f, " s"),
    T_(K_INT, junk, "2things lying around", "junk_buildings", "around every building", 0, 40, 1, ""), T_(K_INT, junkT, "2things lying around", "junk_tunnels", "in every tunnel", 0, 40, 1, ""), T_(K_INT, junkR, "2things lying around", "junk_rooms", "in every room, up to", 0, 20, 1, ""), T_(K_PCT, meds, "2things lying around", "room_supplies", "rooms with medicine or rounds", 0, 1, .05f, "%"), T_(K_YES, suits, "2things lying around", "hail_suits", "a hail suit near every hail zone", 0, 1, 1, "") };
#undef TT
static GameP GP;   // the ones being played with. WPN, ITEM and RECIPE (game.h, items.h) are the same for the others
template<int N> static constexpr int countOf(const Tune (&)[N]) { return N; }

// ------------------------------------------------------------------ one of them as words, and back
static float& tuneF(void* p, const Tune& t) { return *(float*)((u8*)p + t.at); }
static int& tuneI(void* p, const Tune& t) { return *(int*)((u8*)p + t.at); }
static bool tuneIsF(const Tune& t) { return t.kind <= K_PCT; }
static bool tuneSame(const void* a, const void* b, const Tune& t) { return !memcmp((const u8*)a + t.at, (const u8*)b + t.at, 4); }
static std::string neat(float v) { char b[32]; snprintf(b, 32, fabsf(v) >= 100 ? "%.3f" : "%.4f", v); char* e = b + strlen(b); while (e[-1] == '0') *--e = 0; if (e[-1] == '.') *--e = 0; return !strcmp(b, "-0") ? "0" : b; }
static std::string tuneText(const void* p, const Tune& t) {   // what goes into the files
    if (t.kind == K_NUM) return neat(tuneF((void*)p, t)); if (t.kind == K_PCT) return neat(tuneF((void*)p, t) * 100); int v = tuneI((void*)p, t); if (t.kind == K_ITEM) return v < 0 ? "nothing" : ITEM0[v].name; if (t.kind == K_LIST) return t.names[v]; return std::to_string(v); }
static std::string tuneShow(const void* p, const Tune& t) { std::string s = tuneText(p, t); if (t.kind == K_NUM || t.kind == K_INT || t.kind == K_PCT) s += t.unit; return s; }   // and onto the screen
static int itemCalled(const std::string& s) { for (int i = 0; i < I_N; i++) if (s == ITEM0[i].name) return i; return -1; }
static void tuneClamp(void* p, const Tune& t) {
    if (tuneIsF(t)) { float& v = tuneF(p, t); if (!(fabsf(v) < 1e9f)) v = t.lo; v = clampf(v, t.lo, t.hi); return; } int& v = tuneI(p, t); if (t.kind == K_ITEM) { bool ok = v >= 0 && v < I_N && (t.lo == 0 || (t.lo < 0 ? v < W_N : ITEM0[v].worn == (int)t.lo && v >= W_N)); if (!ok) v = -1; return; }
    int hi = (int)t.hi; if (t.kind == K_LIST) for (hi = 0; t.names[hi + 1];) hi++; v = (int)clampf((float)v, t.lo, (float)hi); }
static bool tuneRead(const Tune* T, int n, void* p, const std::string& key, const std::string& v) {
    for (int i = 0; i < n; i++) if (key == T[i].key) { const Tune& t = T[i]; if (t.kind == K_NUM) tuneF(p, t) = (float)atof(v.c_str()); else if (t.kind == K_PCT) tuneF(p, t) = (float)atof(v.c_str()) / 100; else if (t.kind == K_ITEM) tuneI(p, t) = itemCalled(v); else if (t.kind == K_LIST) { for (int k = 0; t.names[k]; k++) if (v == t.names[k]) tuneI(p, t) = k; } else tuneI(p, t) = atoi(v.c_str()); tuneClamp(p, t); return true; } return false; }
static std::string tuneAll(const Tune* T, int n, const void* p, const void* normal, const char* pad = "") { std::string o; for (int i = 0; i < n; i++) if (!normal || tuneText(p, T[i]) != tuneText(normal, T[i])) o += pad + std::string(T[i].key) + " " + tuneText(p, T[i]) + "\n"; return o; }   // normal: only what's different from that
static int armorOf(const EnemyP& p, const ItemDef* it) { int n = 0; for (int w : p.wear) if (w >= 0) n += it[w].armor; return n; }
