// gear.h - what you're wearing. Six slots (skis, boots, bindings, a weapon kit and two perks); everything is there to pick from the
// start, and everything that isn't a perk costs you something. A build comes down to one struct of multipliers, GM, and the macros at the
// bottom quietly put those into the numbers the rest of the game already reads. Included by game.h.
#pragma once

struct Mods {
    float drag = 1, turn = 1, grip = 1, ice = 1, jump = 1, charge = 1, flip = 1, trick = 1, landHurt = 1, landFlip = 1, stompR = 1, recoilG = 1, recoilA = 1, drift = 1, crashT = 1, rail = 1;
    int rifleMag = 0, rpgMag = 0; float bolt = 1, reload = 1, spare = 1, start = 1, miniMag = 1, miniSpread = 1, rpgRad = 1, rpgSpare = 1, sawFuel = 1, sawReach = 1, flRange = 1;
    float regen = 1, killHp = 0, combo = 1, ammo = 1, smash = 0, close = 1, lowHp = 1, trickAmmo = 0, icefuse = 1; bool second = false;
};
static Mods GM;
struct GearItem { const char *name, *good, *bad; void (*f)(Mods&); };
static const int GSLOTS = 6; static const char* GSLOT[GSLOTS] = { "SKIS", "BOOTS", "BINDINGS", "WEAPON KIT", "PERK 1", "PERK 2" };
static const GearItem G_SKIS[] = {
    { "ALL-MOUNTAIN", "do everything", "nothing special", [](Mods&) {} },
    { "DOWNHILL RACERS", "much faster", "slower to turn and to flip", [](Mods& m) { m.drag *= 0.74f; m.turn *= 0.84f; m.flip *= 0.85f; } },
    { "TWIN TIPS", "fast flips, tricks pay a third more, stickier rails", "a bit slower", [](Mods& m) { m.flip *= 1.3f; m.trick *= 1.35f; m.rail *= 1.6f; m.drag *= 1.12f; } },
    { "POWDER FATS", "soft landings, a bigger stomp", "slower, vague edges", [](Mods& m) { m.landHurt *= 1.4f; m.stompR *= 1.4f; m.drag *= 1.15f; m.grip *= 0.8f; } },
    { "ICE BLADES", "bite hard, even on lake ice", "hard landings hurt sooner", [](Mods& m) { m.grip *= 1.4f; m.turn *= 1.1f; m.ice *= 4.5f; m.landHurt *= 0.8f; } } };
static const GearItem G_BOOTS[] = {
    { "SOFT SHELLS", "comfortable", "nothing special", [](Mods&) {} },
    { "SPRING HEELS", "a third more jump, quicker to charge", "slower to turn", [](Mods& m) { m.jump *= 1.32f; m.charge *= 0.65f; m.turn *= 0.90f; } },
    { "RACE SHELLS", "sharp turns", "less jump", [](Mods& m) { m.turn *= 1.25f; m.jump *= 0.85f; } },
    { "SHOCK BOOTS", "land from anywhere, square or not", "less jump, slow flips", [](Mods& m) { m.landHurt *= 1.7f; m.landFlip *= 1.35f; m.jump *= 0.9f; m.flip *= 0.9f; } } };
static const GearItem G_BINDS[] = {
    { "STANDARD", "hold", "nothing special", [](Mods&) {} },
    { "BOLTED DOWN", "guns barely push you", "wipeouts take longer", [](Mods& m) { m.recoilG *= 0.25f; m.recoilA *= 0.4f; m.crashT *= 1.5f; } },
    { "QUICK RELEASE", "up from a wipeout in half the time", "landings must be squarer", [](Mods& m) { m.crashT *= 0.45f; m.landFlip *= 0.75f; } },
    { "LOOSE SCREWS", "every gun is an engine, more air control", "less grip", [](Mods& m) { m.recoilG *= 2.0f; m.recoilA *= 1.8f; m.drift *= 1.3f; m.grip *= 0.8f; } } };
static const GearItem G_KITS[] = {
    { "STANDARD ISSUE", "one of everything", "nothing special", [](Mods&) {} },
    { "MARKSMAN", "rifle: 8 rounds, a quicker bolt", "half the spares for the rest", [](Mods& m) { m.rifleMag += 3; m.bolt *= 0.78f; m.spare *= 0.5f; } },
    { "GUNNER", "minigun: belt of 450, tighter, more ammo to start", "heavy: slower turns, 3 rifle rounds", [](Mods& m) { m.miniMag *= 1.5f; m.miniSpread *= 0.55f; m.start *= 2.5f; m.rifleMag -= 2; m.turn *= 0.92f; } },
    { "DEMOLITION", "RPG: 2 rockets a load, bigger blast", "slower rifle and reloads", [](Mods& m) { m.rpgMag += 1; m.rpgRad *= 1.25f; m.rpgSpare *= 1.6f; m.bolt *= 1.35f; m.reload *= 1.2f; } },
    { "LUMBERJACK", "saw and flamer reach further, twice the fuel", "slower rifle, smaller belt", [](Mods& m) { m.sawFuel *= 2; m.sawReach *= 1.3f; m.flRange *= 1.3f; m.bolt *= 1.35f; m.miniMag *= 0.6f; } } };
static const GearItem G_PERKS[] = {
    { "NONE", "travel light", "", [](Mods&) {} },
    { "SECOND WIND", "the first thing that kills you doesn't", "", [](Mods& m) { m.second = true; } },
    { "SHOWOFF", "every trick loads ammo into the big guns", "", [](Mods& m) { m.trickAmmo += 1.2f; } },
    { "VAMPIRE", "kills heal you a lot", "you barely heal by yourself", [](Mods& m) { m.killHp += 9; m.regen *= 0.25f; } },
    { "HOT STREAK", "combos last half as long again", "", [](Mods& m) { m.combo *= 1.5f; } },
    { "MAGPIE", "twice the ammo from kills", "", [](Mods& m) { m.ammo *= 2; } },
    { "BULLDOZER", "go through trees without slowing or bleeding", "", [](Mods& m) { m.smash = 1; } },
    { "DAREDEVIL", "close calls pay x4, all points x1.5 when nearly dead", "", [](Mods& m) { m.close *= 4; m.lowHp *= 1.5f; } },
    { "LIGHT FEET", "bridges and ice hold twice as long", "", [](Mods& m) { m.icefuse *= 2; } } };
#define GN(a) (int)(sizeof(a) / sizeof(a[0]))
static const GearItem* gearList(int slot, int& n) { switch (slot) { case 0: n = GN(G_SKIS); return G_SKIS; case 1: n = GN(G_BOOTS); return G_BOOTS; case 2: n = GN(G_BINDS); return G_BINDS; case 3: n = GN(G_KITS); return G_KITS; default: n = GN(G_PERKS); return G_PERKS; } }
static int g_gear[GSLOTS] = { 0, 0, 0, 0, 1, 2 }, g_windLeft = 0;
static const GearItem& gearOf(int slot) { int n; const GearItem* l = gearList(slot, n); return l[g_gear[slot] % n]; }
static Mods modsOf() { Mods m; for (int i = 0; i < GSLOTS; i++) if (i != 5 || g_gear[5] != g_gear[4]) gearOf(i).f(m); return m; }
static void setGear(int slot, int v) { int n; gearList(slot, n); g_gear[slot] = ((v % n) + n) % n; if (slot >= 4 && g_gear[4] == g_gear[5] && g_gear[slot]) g_gear[slot] = (g_gear[slot] + 1) % n; }

// (inside its own macro a name means the plain slider value again)
#define T_DRAG (T_DRAG * GM.drag)
#define T_TURN (T_TURN * GM.turn)
#define T_GRIP (T_GRIP * GM.grip)
#define T_JUMP (T_JUMP * GM.jump)
#define T_JUMPCHARGE (T_JUMPCHARGE * GM.charge)
#define T_FLIP (T_FLIP * GM.flip)
#define T_TRICKPTS (T_TRICKPTS * GM.trick)
#define T_LANDHURT (T_LANDHURT * GM.landHurt)
#define T_LANDFLIP (T_LANDFLIP * GM.landFlip)
#define T_STOMPR (T_STOMPR * GM.stompR)
#define T_RECOILAIR (T_RECOILAIR * GM.recoilA)
#define T_RECOILGND (T_RECOILGND * GM.recoilG)
#define T_AIRSTEER (T_AIRSTEER * GM.drift)
#define T_AIRDRIFT (T_AIRDRIFT * GM.drift)
#define T_CRASHT (T_CRASHT * GM.crashT)
#define T_RAILASSIST (T_RAILASSIST * GM.rail)
#define T_RIFLEMAG tmax(1.0f, T_RIFLEMAG + GM.rifleMag)
#define T_RIFLEBOLT (T_RIFLEBOLT * GM.bolt)
#define T_RIFLERELOAD (T_RIFLERELOAD * GM.reload)
#define T_AKRELOAD (T_AKRELOAD * GM.reload)
#define T_AKMAG (T_AKMAG * GM.miniMag)
#define T_AKSPREAD (T_AKSPREAD * GM.miniSpread)
#define T_AKADS (T_AKADS * GM.miniSpread)
#define T_MINIRES (T_MINIRES * GM.spare)
#define T_AMMOSTART (T_AMMOSTART * GM.start)
#define T_RPGMAG (T_RPGMAG + GM.rpgMag)
#define T_RPGRES (T_RPGRES * GM.spare * GM.rpgSpare)
#define T_RPGRAD (T_RPGRAD * GM.rpgRad)
#define T_FLFUEL (T_FLFUEL * GM.spare * GM.sawFuel)
#define T_SAWFUEL (T_SAWFUEL * GM.spare * GM.sawFuel)
#define T_AXEREACH (T_AXEREACH * GM.sawReach)
#define T_FLRANGE (T_FLRANGE * GM.flRange)
#define T_REGEN (T_REGEN * GM.regen)
#define T_COMBOT (T_COMBOT * GM.combo)
#define T_AMMOKILL (T_AMMOKILL * GM.ammo)
#define T_SMASHKEEP (T_SMASHKEEP + (1.2f - T_SMASHKEEP) * GM.smash)
#define T_SMASHDMG (T_SMASHDMG * (1 - GM.smash))
#define T_CLOSEPTS (T_CLOSEPTS * GM.close)
