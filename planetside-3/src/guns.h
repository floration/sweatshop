// guns.h - the armory of LAST ASCENT: 27 kinds of weapon, and what each army makes of them: 81 guns with a name, numbers and a model of their own.
// A kind says how a gun works. Halden makes it strong and slow, Verdant fast and weak with big magazines, the Accord exact.
// Everybody carries them in the war, the ten old ones are only on the testing range. What opens when and what it costs is in looks.h, their shapes are in gunsmith.h.
#pragma once
#include "base.h"

enum {
    KD_ASSAULT, KD_SNIPER, KD_GRENADES, KD_BURST, KD_SHOTGUN, KD_MACHINE, KD_SILENT, KD_CANNON, KD_FLAK, KD_NAIL, // one for each class
    KD_CARBINE, KD_SMG, KD_MARKSMAN, KD_LIGHT, KD_REVOLVER, KD_MPISTOL,                                           // for everybody
    KD_TUBED, KD_HEAVY, KD_TWINS, KD_DART, KD_FLAME, KD_RIVET, KD_CROSSBOW, KD_BATON, KD_GUIDED, KD_BREACH,        // the second ones of the classes
    KD_ROCKET, KINDS
};
enum : u32 {
    TR_PUMP = 1, TR_BOLT = 2, TR_ROCKET = 4, TR_PARTS = 8, TR_HANDY = 16, TR_NOCASE = 32, TR_BURST = 64, TR_HUSH = 128, TR_FLAK = 256, TR_STEADY = 512, TR_TWIN = 1024,
    TR_HEAL = 2048, TR_RIVET = 4096, TR_FLAME = 8192, TR_BATON = 1 << 14, TR_LOCK = 1 << 15, TR_BREACH = 1 << 16, TR_TUBE = 1 << 17, TR_SCOPED = 1 << 18,
    TR_FULL = 1 << 19, // what it hits takes the whole damage, although the shot also bursts
    TR_AIR = 1 << 20,  // driven by gas or a string: no fire at the muzzle
    TR_LOB = 1 << 21   // a shell you can see fly
};
struct Kind {
    const char* name;
    const char* who;
    const char* text;
    float dmg, rate, mag, reload, speed, fall, hip, aim, kick, zoom;
    int pellets;
    bool hold;
    float splash, blast, keep, armor;
    u32 trait;
    float life, heft; // seconds a shot flies, 0 for the usual; how slowly it comes up
    const char* gun[3];
};
static const Kind KIND[KINDS] = {
    { "ASSAULT RIFLE", "Rifleman", "Does everything well enough.", 22, 10.4f, 36, 1.8f, 640, 5, 2.0f, .18f, .56f, 1.35f, 1, true, 0, 0, .60f, .05f, TR_PARTS, 0, 1, { "HC-7 MAUL", "V9 THRESHER", "NA-4 LANCET" } },
    { "SNIPER RIFLE", "Recon", "One shot to the head, or two to the body.", 125, 1.05f, 6, 2.6f, 820, 5, 4.5f, 0, 3.0f, 5, 1, false, 0, 0, .95f, .08f, TR_BOLT | TR_SCOPED, 0, 1.4f, { "HT-96 GAVEL", "V20 KESTREL", "NA-11 MERIDIAN" } },
    { "GRENADE LAUNCHER", "Airborne", "Shells in an arc that burst over 4 m. Aim high.", 40, 1.6f, 6, 2.9f, 48, 12, 1.5f, .3f, 2.2f, 1.2f, 1, false, 4, 110, 1, .6f, TR_LOB, 6, 1.3f, { "HT-40 QUARRY", "V40 HOPPER", "NA-40 PARABOLA" } },
    { "BURST RIFLE", "Medic", "Three shots with every pull.", 30, 7.3f, 30, 1.8f, 660, 5, 2.0f, .12f, .60f, 1.5f, 1, false, 0, 0, .70f, .05f, TR_PARTS | TR_BURST, 0, 1, { "HC-3 TRIAD", "V3 STACCATO", "NA-3 CADENCE" } },
    { "SHOTGUN", "Engineer", "Nine pellets. Ends it in a doorway.", 16, 2, 8, 2.4f, 380, 6, 3.0f, 2.2f, 2.8f, 1.15f, 9, false, 0, 0, .25f, .05f, TR_PARTS | TR_PUMP, 0, 1.05f, { "HT-12 RAMROD", "V12 SCYTHE", "NA-12 APERTURE" } },
    { "MACHINE GUN", "Heavy", "Keeps a whole street down.", 20, 12, 90, 3.9f, 560, 6, 2.8f, .36f, .56f, 1.25f, 1, true, 0, 0, .60f, .06f, TR_PARTS, 0, 1.6f, { "HT-60 FOUNDRY", "V60 HARVESTER", "NA-60 LITANY" } },
    { "SILENCED RIFLE", "Saboteur", "Nobody hears where it came from. Slow bullets.", 24, 9, 28, 1.7f, 360, 7, 1.8f, .16f, .42f, 1.4f, 1, true, 0, 0, .50f, .04f, TR_PARTS | TR_HUSH, 0, .9f, { "HT-5 GRAVEL", "V5 HUSH", "NA-5 VESPER" } },
    { "HAND CANNON", "Shield Bearer", "Three hits, from a gun for one hand.", 62, 2.6f, 6, 1.7f, 480, 6, 1.6f, .2f, 2.4f, 1.3f, 1, false, 0, 0, .55f, .10f, TR_HANDY, 0, .95f, { "HT-50 SLEDGE", "V50 STAG", "NA-50 VERDICT" } },
    { "FLAK GUN", "Crewman", "Bursts beside aircraft and tears them up. Weak on people.", 12, 5, 16, 2.8f, 330, 3, 2.2f, .4f, 1.0f, 1.5f, 1, true, 2.6f, 24, 1, .5f, TR_FLAK | TR_LOB, 0, 1.5f, { "HT-88 CINDER", "V88 STARLING", "NA-88 CORONA" } },
    { "NAIL GUN", "Mason", "Very quick, and no use past 35 m.", 15, 16, 50, 1.7f, 150, 4, 1.9f, .5f, .22f, 1.2f, 1, true, 0, 0, .50f, .08f, TR_AIR | TR_NOCASE, .25f, .8f, { "HT-6 TENPENNY", "V6 BRIAR", "NA-6 PLUMB" } },

    { "CARBINE", "Everybody", "A short rifle, quick to bring up.", 25, 9.6f, 30, 1.7f, 560, 6, 1.7f, .24f, .60f, 1.3f, 1, true, 0, 0, .50f, .05f, TR_PARTS, 0, .85f, { "HC-2 HATCHET", "V2 SICKLE", "NA-2 STILETTO" } },
    { "SUBMACHINE GUN", "Everybody", "Deadly up close, weak at 50 m.", 17.5f, 15, 40, 1.6f, 440, 6, 1.4f, .42f, .38f, 1.25f, 1, true, 0, 0, .40f, .04f, TR_PARTS, 0, .8f, { "HT-9 PICKAXE", "V7 HORNET", "NA-9 SWIFT" } },
    { "MARKSMAN RIFLE", "Everybody", "Three hits at any distance.", 58, 3.6f, 12, 2.2f, 700, 5, 3.0f, .06f, 1.4f, 1.8f, 1, false, 0, 0, .90f, .07f, TR_PARTS, 0, 1.2f, { "HT-14 CLEAVER", "V14 SHRIKE", "NA-14 AZIMUTH" } },
    { "LIGHT PISTOL", "Everybody", "Out of the bag at once.", 24, 8, 16, 1.2f, 440, 6, 1.2f, .25f, .8f, 1.25f, 1, false, 0, 0, .50f, .04f, TR_HANDY, 0, .65f, { "HT-1 STUB", "V1 FINCH", "NA-1 MINUET" } },
    { "REVOLVER", "Everybody", "Six heavy shots. Make them count.", 70, 2.2f, 6, 2.2f, 500, 6, 1.8f, .12f, 2.6f, 1.35f, 1, false, 0, 0, .65f, .08f, TR_HANDY | TR_NOCASE, 0, .85f, { "HT-44 BOAR", "V44 RATTLER", "NA-44 ORBIT" } },
    { "MACHINE PISTOL", "Everybody", "Empties itself in a second and a half.", 15, 17, 24, 1.3f, 400, 6, 1.9f, .6f, .46f, 1.2f, 1, true, 0, 0, .40f, .04f, TR_HANDY, 0, .7f, { "HT-8 RATCHET", "V8 LOCUST", "NA-8 FLICKER" } },

    { "GRENADE TUBE RIFLE", "Rifleman 2", "A rifle with a grenade under it, every 4 seconds.", 22, 10.4f, 24, 1.9f, 620, 5, 2.1f, .20f, .58f, 1.35f, 1, true, 0, 0, .60f, .05f, TR_PARTS | TR_TUBE, 0, 1.15f, { "HC-7G MORTAR", "V9G SOWER", "NA-4G ZENITH" } },
    { "ANTI-VEHICLE RIFLE", "Recon 2", "Made to stop vehicles. Only steady when you crouch or rest it.", 150, 1, 1, 2.0f, 900, 3, 7, 0, 4.5f, 4, 1, false, 0, 0, 1, 1.6f, TR_BOLT | TR_SCOPED | TR_STEADY, 0, 1.7f, { "HT-20 DERRICK", "V25 PLOW", "NA-20 OBELISK" } },
    { "TWIN PISTOLS", "Airborne 2", "One in each hand. Just as good in the air.", 14, 24, 56, 2.3f, 400, 6, 2.0f, 1.5f, .30f, 1.1f, 1, true, 0, 0, .35f, .04f, TR_HANDY | TR_TWIN, 0, .8f, { "HT-22 KNUCKLES", "V22 SWARM", "NA-22 GEMINI" } },
    { "DART RIFLE", "Medic 2", "Each dart heals a friend by 35. Weak on enemies.", 12, 4, 12, 1.8f, 260, 5, 1.2f, .05f, .30f, 2, 1, false, 0, 0, 1, .02f, TR_PARTS | TR_HEAL | TR_AIR | TR_NOCASE, 0, .9f, { "HT-31 TONIC", "V31 NETTLE", "NA-31 REMEDY" } },
    { "FLAMETHROWER", "Heavy 2", "Clears a room. Reaches 10 m.", 9, 20, 100, 3.2f, 22, 3, 5, 4, .06f, 1.1f, 1, true, 0, 0, 1, .15f, TR_FLAME | TR_AIR | TR_NOCASE, .48f, 1.4f, { "HT-70 FURNACE", "V70 WILDFIRE", "NA-70 ARGON" } },
    { "RIVET GUN", "Engineer 2", "Slow bolts through armor. Each one repairs your own vehicles by 60.", 45, 1.5f, 12, 2.3f, 120, 5, 1.4f, .15f, 1.8f, 1.3f, 1, false, 0, 0, 1, 1.5f, TR_RIVET | TR_AIR | TR_NOCASE, 0, 1.1f, { "HT-18 GIRDER", "V18 TINKER", "NA-18 SUTURE" } },
    { "CROSSBOW", "Saboteur 2", "Silent. One bolt, with a small charge on it.", 110, 1, 1, 2.0f, 110, 7, 1.6f, .05f, .9f, 2, 1, false, 2, 60, 1, .5f, TR_PARTS | TR_HUSH | TR_AIR | TR_NOCASE | TR_FULL | TR_LOB, 0, 1, { "HT-15 WINDLASS", "V15 POACHER", "NA-15 VECTOR" } },
    { "SHOCK BATON", "Shield Bearer 2", "Reaches 2.6 m and stuns for 1.2 seconds.", 45, 1.8f, 1, .5f, 1, 0, 0, 0, .8f, 1, 1, true, 0, 0, 1, 0, TR_BATON | TR_HANDY | TR_AIR | TR_NOCASE, 0, .6f, { "HT-33 LIVEWIRE", "V33 EEL", "NA-33 ARC" } },
    { "GUIDED LAUNCHER", "Crewman 2", "Aim at a vehicle for a second and it follows it. Nothing for people.", 320, 1, 1, 3.6f, 75, 0, 1.6f, .1f, 2.6f, 1.6f, 1, false, 2.4f, 10, 1, 1, TR_ROCKET | TR_LOCK | TR_NOCASE, 8, 1.5f, { "HT-77 HOUND", "V77 FALCON", "NA-77 LODESTAR" } },
    { "BREACHING LAUNCHER", "Mason 2", "x3 damage to what others built. Weak on people.", 160, 1.4f, 2, 3.0f, 80, 4, 1.8f, .3f, 2.8f, 1.2f, 1, false, 3, 50, 1, .4f, TR_ROCKET | TR_BREACH | TR_NOCASE, 5, 1.4f, { "HT-35 BATTERAM", "V35 MOLE", "NA-35 KEYSTONE" } },
    { "ROCKET LAUNCHER", "Gadget", "One rocket against anything.", 420, 1, 1, 3.4f, 95, 3, 1.6f, .1f, 3, 1.4f, 1, false, 4.5f, 85, 1, 1, TR_ROCKET | TR_NOCASE, 5, 1.5f, { "HT-80 PILEDRIVER", "V80 SLINGSHOT", "NA-80 METEOR" } },
};
// an army's own numbers: times what the kind has
struct Make { float dmg, rate, mag, reload, speed, fall, hip, aim, kick; };
static const Make MAKE[3] = { { 1.15f, .85f, .85f, 1.18f, .90f, 1, 1.05f, 1.1f, 1.15f }, { .85f, 1.15f, 1.25f, .87f, 1, 1, 1, 1.1f, .90f }, { 1, 1, 1, 1, 1.05f, .5f, .85f, .75f, .85f } };

// the five parts of a gun that can be made better. Each is seen on the gun, and bigger with every level
enum { UP_BARREL, UP_BOLT, UP_MAG, UP_STOCK, UP_AMMO, GUNUPS };
static const struct { const char* name; const char* text; } GUNUP[GUNUPS] = { { "BARREL", "Spread" }, { "BOLT", "Fire rate" }, { "MAGAZINE", "Shots and reload" }, { "STOCK", "Recoil and handling" }, { "AMMO", "Damage" } };
// what can be thrown
enum { TH_FRAG, TH_SMOKE, TH_FLASH, TH_TANK, TH_MINE, THROWS };
static const struct { const char* name; const char* text; } THROW[THROWS] = { { "FRAG", "Bursts after 2 seconds" }, { "SMOKE", "A cloud for 8 seconds. Nobody sees through it" }, { "FLASH", "Whoever sees it cannot shoot for 4 seconds" }, { "ANTI-TANK", "Bursts on contact. 500 damage to a vehicle" }, { "MINE", "Waits for feet or wheels" } };
