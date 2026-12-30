// career.h - what there is to do in every zone. Two of a zone's three goals open the next one. Only a jump he walks away from counts.
#pragma once
#include "world.h"

enum GoalKind { G_NONE, G_LAND, G_RINGS, G_GATES, G_CLOSE, G_SPOT, G_TRICKS, G_EXIT, G_FEATHER, G_MEDAL, G_STUNT };      // STUNT: n turns of a trick in one go, and with a ring that one too, in the same jump. They are marked with a star
struct Goal { int kind; int n; int trick = -1, ring = -1; };
static const int GOALS = 4, GOALS_TO_OPEN = 2;
static const Goal g_goals[][GOALS] = {
    { { G_LAND, 0 }, { G_RINGS, 2 }, { G_GATES, 0 }, { G_STUNT, 5, 0 } },            // PATCHWORK VALLEY
    { { G_RINGS, 2 }, { G_CLOSE, 6 }, { G_EXIT, 0 }, { G_STUNT, 4, 4, FK_CANYON } },            // RED WALL
    { { G_RINGS, 3 }, { G_SPOT, 15 }, { G_TRICKS, 2 } },          // GULL FJORD
    { { G_RINGS, 4 }, { G_GATES, 0 }, { G_CLOSE, 10 } },          // WHITE WALL
    { { G_RINGS, 4 }, { G_FEATHER, 0 }, { G_MEDAL, 3 } },         // NEON DUSK
    { { G_RINGS, 4 }, { G_CLOSE, 30 }, { G_TRICKS, 4 } },         // BASE CLIFF
    { { G_RINGS, 5 }, { G_CLOSE, 30 }, { G_MEDAL, 3 } },          // LONG SHELF
    { { G_RINGS, 8 }, { G_SPOT, 5 }, { G_MEDAL, 4 } },            // WHITEOUT
    { { G_TRICKS, 12 }, { G_STUNT, 8, 1 }, { G_STUNT, 5, 5 }, { G_RINGS, 4 } },            // PLUMB LINE
};
static_assert(sizeof g_goals / sizeof g_goals[0] == NLEVELS, "every zone needs its goals");

static int openedBy(int z) { return z == PLUMB ? 1 : z - 1; }      // whose goals open it. The trick wall comes early, right after RED WALL
static int goalCount(int zone) { int n = 0; while (n < GOALS && g_goals[zone][n].kind) n++; return n; }
static const char* const TRICK_NAME[6] = { "FRONT FLIP", "BACKFLIP", "BARREL ROLL", "HALF TWIST", "GAINER", "STANDING TWIST" };
static void timesName(char* s, size_t n, int k) { static const char* const N[6] = { "", "", "DOUBLE ", "TRIPLE ", "QUADRUPLE ", "QUINTUPLE " }; if (k < 6) snprintf(s, n, "%s", N[k < 0 ? 0 : k]); else snprintf(s, n, "%dX ", k); }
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
    case G_STUNT: { char x[20]; timesName(x, sizeof x, g.n); snprintf(s, n, "%s%s%s%s", x, TRICK_NAME[g.trick], g.ring >= 0 ? " + " : "", g.ring >= 0 ? findName(zone, g.ring) : ""); break; }
    default: snprintf(s, n, "EARN %s", M[g.n]); break;
    }
}
