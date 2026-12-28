// career.h - what there is to do in every zone. Two of a zone's three goals open the next one. Only a jump he walks away from counts.
#pragma once
#include "world.h"

enum GoalKind { G_LAND, G_RINGS, G_GATES, G_CLOSE, G_SPOT, G_TRICKS, G_EXIT, G_FEATHER, G_MEDAL };
struct Goal { int kind; int n; };
static const int GOALS = 3, GOALS_TO_OPEN = 2;
static const Goal g_goals[][GOALS] = {
    { { G_LAND, 0 }, { G_RINGS, 2 }, { G_GATES, 0 } },            // PATCHWORK VALLEY
    { { G_RINGS, 2 }, { G_CLOSE, 6 }, { G_EXIT, 0 } },            // RED WALL
    { { G_RINGS, 3 }, { G_SPOT, 15 }, { G_TRICKS, 2 } },          // GULL FJORD
    { { G_RINGS, 4 }, { G_GATES, 0 }, { G_CLOSE, 10 } },          // WHITE WALL
    { { G_RINGS, 4 }, { G_FEATHER, 0 }, { G_MEDAL, 3 } },         // NEON DUSK
    { { G_RINGS, 4 }, { G_CLOSE, 30 }, { G_TRICKS, 4 } },         // BASE CLIFF
    { { G_RINGS, 5 }, { G_CLOSE, 30 }, { G_MEDAL, 3 } },          // LONG SHELF
    { { G_RINGS, 8 }, { G_SPOT, 5 }, { G_MEDAL, 4 } },            // WHITEOUT
};
static_assert(sizeof g_goals / sizeof g_goals[0] == NLEVELS, "every zone needs its goals");

static void goalText(char* s, size_t n, int zone, int i, int found) {
    const Goal& g = g_goals[zone][i]; static const char* const M[5] = { "", "BRONZE", "SILVER", "GOLD", "ACE" };
    switch (g.kind) {
    case G_LAND: snprintf(s, n, "LAND IN ONE PIECE"); break;
    case G_RINGS: snprintf(s, n, "COLLECT %d RINGS  %d/%d", g.n, tmin(found, g.n), g.n); break;
    case G_GATES: snprintf(s, n, "ALL %d GATES IN ONE JUMP", g_levels[zone].gates); break;
    case G_CLOSE: snprintf(s, n, "%d S CLOSE TO THE GROUND", g.n); break;
    case G_SPOT: snprintf(s, n, "LAND WITHIN %d M OF THE CENTER", g.n); break;
    case G_TRICKS: snprintf(s, n, "%d TRICKS IN ONE JUMP", g.n); break;
    case G_EXIT: snprintf(s, n, "A PERFECT EXIT"); break;
    case G_FEATHER: snprintf(s, n, "A FEATHER LANDING"); break;
    default: snprintf(s, n, "EARN %s", M[g.n]); break;
    }
}
