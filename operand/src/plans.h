// plans.h - what a bot from the lab can set out to do. By the book is what everybody knows; the others are ideas. How often a bot leaves
// the book is its creativity, how well the idea fits the match is its intellect, and how much of it gets done is its hands.
#pragma once
#include "sim.h"

enum { PL_BOOK, PL_RUSH, PL_GREED, PL_AIR, PL_SIEGE, PL_RAID, PL_SWARM, PL_GIANTS, PL_FORWARD, PLANS };
struct Plan {
    const char *name, *how;
    int bar, fac, air;             // buildings for every Hall
    float crew, hall, need, early; // times the usual: haulers, how soon another Hall, how big an army sets out, how soon the first one
    int turrets;                   // more or fewer than usual
    float raid;                    // raiding parties a minute, on top of what creativity brings
    float w[U_PELICAN + 1];        // what to train
};
static const Plan PLAN[PLANS] = {
    //                                                                  bar fac air crew  hall  need  early turr raid          rifle lancer mender whippet anvil longbow stilt shrike pelican
    { "By the book", "a bit of everything", 2, 2, 1, 1, 1, 1, 1, 0, 0, { 0, 0, .50f, .35f, .15f, .20f, .50f, .18f, .12f, .75f, .25f } },
    { "Early rush", "soldiers at the door before the second Hall", 3, 1, 0, .75f, .5f, .40f, .50f, -2, 0, { 0, 0, .80f, .16f, .04f, .60f, .40f, 0, 0, 1, 0 } },
    { "Big economy", "Halls first, the army later", 1, 1, 0, 1.15f, 1.7f, 1.35f, 1.2f, 1, 0, { 0, 0, .45f, .40f, .15f, .15f, .55f, .15f, .15f, .75f, .25f } },
    { "Air force", "Shrikes and Pelicans", 1, 1, 3, 1, 1, .8f, 1, 0, .3f, { 0, 0, .60f, .30f, .10f, .40f, .50f, .10f, 0, .68f, .32f } },
    { "Siege", "Longbows, well guarded", 1, 3, 0, 1, 1, 1, 1.1f, 1, 0, { 0, 0, .45f, .40f, .15f, .05f, .45f, .45f, .05f, 1, 0 } },
    { "Hit and run", "fast troops at the haulers", 1, 2, 1, 1, 1.1f, 1.1f, 1, 0, 1.0f, { 0, 0, .75f, .20f, .05f, .75f, .25f, 0, 0, .95f, .05f } },
    { "Human wave", "soldiers and more soldiers", 5, 0, 0, 1, 1, .8f, .9f, -1, 0, { 0, 0, .60f, .25f, .15f, .40f, .60f, 0, 0, 1, 0 } },
    { "Giants", "hold out until the Stilts walk", 1, 3, 1, 1, 1.1f, 1.2f, 1.3f, 2, 0, { 0, 0, .25f, .55f, .20f, .05f, .20f, .10f, .65f, .30f, .70f } },
    { "Forward base", "a Barracks on the enemy's doorstep", 2, 2, 0, .9f, .7f, .55f, .6f, -1, 0, { 0, 0, .60f, .30f, .10f, .40f, .50f, .10f, 0, 1, 0 } },
};

// how one kind does against another, money for money: above 0 it wins
static float matchup(int a, int b) {
    const Def &x = DEF[a], &y = DEF[b];
    auto hurts = [](const Def& p, const Def& q) { // damage a second
        if (!(p.hits & (q.cls & A_AIR ? HIT_AIR : HIT_GROUND)) || p.dmg <= 0) return 0.0f;
        return tmax(.5f, p.dmg + (q.cls & p.bonusCls ? p.bonus : 0) - q.armor) / p.cd * (p.splash > 0 ? 1.3f : 1);
    };
    const float mine = hurts(x, y) / y.hp, his = hurts(y, x) / x.hp;
    if (mine <= 0) return his > 0 ? -1.5f : 0;
    if (his <= 0) return 1.5f;
    const float cx = (float)(x.ore + x.grain + x.flux), cy = (float)(y.ore + y.grain + y.flux);
    return clampf((mine / his) * (cy * cy) / (cx * cx) - 1, -1.0f, 1.5f);
}
