// perks.h - the tree: what you keep for good. Bosses drop amber, amber buys what hangs here, and dying takes none of it back.
#pragma once

// The order is the order in the save file, so add new ones at the end.
enum Perk {
    P_RIFLE,
    P_SHIELD,
    P_MISSILE,
    P_SHOTGUN,
    P_ENDLESS,
    P_SCAV,
    P_HUNTER,
    P_JUMP,
    P_DASH,
    P_LAND,
    P_WIRE,
    P_DRAFT,
    P_PET,
    P_SKIN,
    P_PATCH,
    P_SWEET,
    P_CORNER,
    P_SPITE,
    P_PURSE,
    P_HAGGLE,
    P_STORM,
    P_GIFT,
    P_THIEF,
    P_TOLL,
    P_COUNT
};
struct PerkDef {
    const char* name;
    const char* what;
    int parent, col, row; // parent: -1 hangs from the root. col 0 to 8, row 1 to 4: where it is drawn
    int max, cost[3];
};
static const PerkDef PERKS[P_COUNT] = {
    { "rifle", "a weapon. hold to fire, fast and forgiving", -1, 1, 1, 1, { 2 } },
    { "shield", "a weapon. hits as hard as you are going", P_RIFLE, 0, 2, 1, { 2 } },
    { "missiles", "a weapon. they chase what you look at", P_RIFLE, 1, 2, 1, { 3 } },
    { "shotgun", "a weapon. nine pellets, and the kick makes you fly", P_MISSILE, 1, 3, 1, { 4 } },
    { "endless", "a mode. one map, no gate, no cap on upgrades", P_SHIELD, 0, 3, 1, { 3 } },
    { "scavenger", "kills in the air put rounds back in the gun", P_RIFLE, 2, 2, 1, { 3 } },
    { "giant killer", "you hit bosses 20% harder", P_SHOTGUN, 1, 4, 1, { 6 } },
    { "spring heels", "every run starts with an air jump", -1, 3, 1, 1, { 2 } },
    { "first dash", "every run starts with the air dash", P_JUMP, 3, 2, 1, { 4 } },
    { "soft landing", "the ground takes your flow slowly, not all at once", P_JUMP, 4, 2, 1, { 4 } },
    { "hot rope", "every run starts with live wire", P_DASH, 3, 3, 1, { 6 } },
    { "updraft", "the clouds cost half and throw you higher", P_LAND, 4, 3, 1, { 3 } },
    { "old friend", "every run starts with a sidekick", P_WIRE, 3, 4, 1, { 8 } },
    { "thick skin", "+10 health", -1, 5, 1, 3, { 1, 2, 3 } },
    { "patched up", "every gate heals you all the way", P_SKIN, 5, 2, 1, { 4 } },
    { "sweet tooth", "health pickups heal half as much again", P_SKIN, 6, 2, 1, { 3 } },
    { "cornered", "under a third of your health you hit 40% harder", P_PATCH, 5, 3, 1, { 5 } },
    { "spite", "when you get hurt, everything close by gets hurt", P_SWEET, 6, 3, 1, { 4 } },
    { "savings", "+800 to spend at the start of a run", -1, 7, 1, 3, { 1, 2, 3 } },
    { "haggler", "upgrades cost 8% less", P_PURSE, 7, 2, 2, { 3, 5 } },
    { "storm chaser", "kills pay half more while the city acts up", P_PURSE, 8, 2, 1, { 3 } },
    { "parting gift", "a free upgrade at every gate", P_HAGGLE, 7, 3, 1, { 6 } },
    { "thief's cut", "every thief you catch drops an amber", P_STORM, 8, 3, 1, { 3 } },
    { "toll", "each stage's boss drops one more amber", P_THIEF, 8, 4, 1, { 6 } },
};
static const int PURSE_PERK = 800;
// What a stage's boss drops: 1 in the first half, 2 in the second, twice that the first time you ever bring it down. Its companion at
// the end of stages 7 and 8, and every boss in endless: 1. Secret bosses: 10 the first time, 3 after that.
static inline int bossAmber(int stage) {
    return stage < 4 ? 1 : 2;
}
static const int SECRET_AMBER = 3, SECRET_FIRST = 10;
