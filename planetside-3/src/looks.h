// looks.h - what opens when, what it costs, and how a gun can be painted.
// A level opens a kind of gun. Your army's version comes free with it, the other two armies' cost UNLOCK once, ever.
// Seventeen skins fit every gun, bought gun by gun. Every kind has two special ones on top: a paint of their own and a piece that is added to the gun
// (addons.h). Skins are only looks. The patterns themselves are in shaders/mesh.frag.
#pragma once
#include "guns.h"

static const int KITS = KINDS * 3, UNLOCK = 2000;
static const int KINDLEVEL[KINDS] = { 1, 16, 20, 4, 10, 12, 24, 28, 34, 8, 1, 7, 17, 1, 11, 21, 14, 33, 36, 19, 29, 26, 38, 39, 42, 22, 1 };
static bool paysLevel(int r) { return r == 41 || r == 43 || r == 44 || (r >= 46 && r <= 49); } // levels that open nothing bring 1000 credits
static const int PARTCOST[5] = { 60, 110, 190, 310, 450 }; // each level of one of the five parts: 1120 a part, 5600 a gun

enum { PT_NONE, PT_PLAIN, PT_CAMO, PT_SPLINTER, PT_TIGER, PT_DIGITAL, PT_BANDS, PT_BRUSHED, PT_PATINA, PT_CARBON, PT_STRIPES, PT_CONTOUR, PT_CRACKS, PT_SCALES, PT_FADE, PT_SPECKLE }; // as in mesh.frag
enum { FN_MATTE, FN_SATIN, FN_GLOSS, FN_METAL };
struct Look {
    const char* name;
    int pat;
    vec3 a, b;
    int finish;
    bool glow; // b shines
};
static const int LOOKS = 18, CHEAP = 9, SPECIALS = 2, ALLLOOKS = LOOKS + SPECIALS; // 0 is the paint it came with; the cheap ones end before CHEAP
static const Look LOOK[LOOKS] = {
    { "FACTORY", PT_NONE, { 0, 0, 0 }, { 0, 0, 0 }, 0, false },
    { "SAND", PT_PLAIN, { .42f, .31f, .18f }, { .10f, .075f, .05f }, FN_MATTE, false },
    { "SNOW", PT_PLAIN, { .66f, .68f, .70f }, { .16f, .18f, .20f }, FN_MATTE, false },
    { "NIGHT", PT_PLAIN, { .022f, .023f, .027f }, { .05f, .05f, .055f }, FN_MATTE, false },
    { "FIELD GREEN", PT_PLAIN, { .075f, .115f, .045f }, { .03f, .035f, .025f }, FN_MATTE, false },
    { "CLAY", PT_PLAIN, { .20f, .085f, .050f }, { .06f, .045f, .04f }, FN_MATTE, false },
    { "SLATE", PT_PLAIN, { .10f, .145f, .20f }, { .035f, .04f, .05f }, FN_SATIN, false },
    { "WOODLAND", PT_CAMO, { .10f, .15f, .055f }, { .17f, .10f, .045f }, FN_MATTE, false },
    { "DUNES", PT_CAMO, { .44f, .32f, .18f }, { .22f, .125f, .065f }, FN_MATTE, false },
    { "SPLINTER", PT_SPLINTER, { .42f, .45f, .47f }, { .09f, .12f, .16f }, FN_MATTE, false },
    { "TIGER STRIPE", PT_TIGER, { .30f, .20f, .07f }, { .022f, .022f, .02f }, FN_MATTE, false },
    { "DIGITAL", PT_DIGITAL, { .17f, .20f, .18f }, { .05f, .065f, .06f }, FN_MATTE, false },
    { "HAZARD", PT_BANDS, { .04f, .04f, .042f }, { .62f, .38f, .03f }, FN_SATIN, false },
    { "BARE STEEL", PT_BRUSHED, { .46f, .47f, .49f }, { .12f, .12f, .125f }, FN_METAL, false },
    { "OLD COPPER", PT_PATINA, { .36f, .19f, .11f }, { .11f, .21f, .17f }, FN_METAL, false },
    { "CARBON", PT_CARBON, { .07f, .07f, .075f }, { .34f, .03f, .025f }, FN_GLOSS, false },
    { "TWO STRIPES", PT_STRIPES, { .035f, .075f, .20f }, { .70f, .70f, .68f }, FN_GLOSS, false },
    { "CONTOUR", PT_CONTOUR, { .03f, .05f, .048f }, { .30f, .56f, .42f }, FN_SATIN, false },
};
static const Look SPECIAL[KINDS][SPECIALS] = {
    { { "FIRST IN", PT_BANDS, { .10f, .10f, .10f }, { .55f, .06f, .035f }, FN_SATIN, false }, { "LONG WEEK", PT_CAMO, { .25f, .22f, .16f }, { .09f, .08f, .06f }, FN_MATTE, false } },
    { { "HOLD YOUR BREATH", PT_FADE, { .05f, .06f, .07f }, { .46f, .50f, .52f }, FN_MATTE, false }, { "FIVE LEFT", PT_CONTOUR, { .09f, .06f, .035f }, { .62f, .42f, .16f }, FN_SATIN, false } },
    { { "HAIL", PT_SPECKLE, { .08f, .12f, .15f }, { .66f, .70f, .72f }, FN_SATIN, false }, { "KILN", PT_CRACKS, { .05f, .035f, .03f }, { 1, .25f, .04f }, FN_MATTE, true } },
    { { "THREE KNOCKS", PT_STRIPES, { .30f, .035f, .03f }, { .66f, .62f, .52f }, FN_GLOSS, false }, { "PULSE", PT_CONTOUR, { .03f, .035f, .045f }, { .10f, .85f, .55f }, FN_SATIN, true } },
    { { "DOOR OPENER", PT_BRUSHED, { .40f, .38f, .36f }, { .16f, .05f, .03f }, FN_METAL, false }, { "SADDLE", PT_PLAIN, { .20f, .09f, .035f }, { .40f, .28f, .12f }, FN_SATIN, false } },
    { { "THRESHOLD", PT_SPLINTER, { .15f, .16f, .15f }, { .05f, .055f, .05f }, FN_MATTE, false }, { "DRAG CHAIN", PT_PATINA, { .32f, .30f, .28f }, { .26f, .095f, .035f }, FN_METAL, false } },
    { { "NO WITNESS", PT_TIGER, { .05f, .055f, .065f }, { .012f, .012f, .015f }, FN_MATTE, false }, { "COLD ROOM", PT_FADE, { .55f, .60f, .64f }, { .05f, .12f, .22f }, FN_SATIN, false } },
    { { "HEAVY HAND", PT_BRUSHED, { .22f, .21f, .20f }, { .42f, .30f, .12f }, FN_METAL, false }, { "OATH", PT_SCALES, { .12f, .03f, .03f }, { .04f, .012f, .012f }, FN_GLOSS, false } },
    { { "SKYWARD", PT_STRIPES, { .45f, .48f, .50f }, { .70f, .20f, .03f }, FN_SATIN, false }, { "CROSSWIND", PT_SPLINTER, { .22f, .32f, .42f }, { .56f, .60f, .62f }, FN_MATTE, false } },
    { { "CARPENTER", PT_TIGER, { .36f, .19f, .07f }, { .17f, .075f, .03f }, FN_SATIN, false }, { "PRESSURE", PT_BANDS, { .36f, .37f, .36f }, { .50f, .05f, .035f }, FN_GLOSS, false } },
    { { "NIGHT SHIFT", PT_DIGITAL, { .045f, .05f, .065f }, { .016f, .017f, .024f }, FN_MATTE, false }, { "ROADSIDE", PT_PATINA, { .42f, .40f, .36f }, { .20f, .075f, .03f }, FN_METAL, false } },
    { { "STATIC", PT_SPECKLE, { .03f, .032f, .04f }, { .20f, .65f, 1 }, FN_SATIN, true }, { "RUSH HOUR", PT_BANDS, { .58f, .56f, .50f }, { .03f, .03f, .032f }, FN_GLOSS, false } },
    { { "STEADY NOW", PT_CARBON, { .09f, .10f, .10f }, { .52f, .36f, .06f }, FN_GLOSS, false }, { "QUIET HILL", PT_CAMO, { .17f, .20f, .09f }, { .30f, .25f, .13f }, FN_MATTE, false } },
    { { "MATCHSTICK", PT_FADE, { .58f, .46f, .28f }, { .52f, .05f, .025f }, FN_SATIN, false }, { "KEEPSAKE", PT_BRUSHED, { .52f, .51f, .48f }, { .22f, .13f, .065f }, FN_METAL, false } },
    { { "SIXTH DAY", PT_PATINA, { .48f, .46f, .42f }, { .11f, .085f, .06f }, FN_METAL, false }, { "RATTLE", PT_SCALES, { .36f, .28f, .14f }, { .11f, .075f, .035f }, FN_SATIN, false } },
    { { "SPITFIRE", PT_CRACKS, { .035f, .03f, .03f }, { 1, .42f, .06f }, FN_MATTE, true }, { "SPARE CHANGE", PT_SPECKLE, { .12f, .13f, .13f }, { .58f, .36f, .16f }, FN_METAL, false } },
    { { "SECOND OPINION", PT_DIGITAL, { .30f, .26f, .17f }, { .12f, .11f, .08f }, FN_MATTE, false }, { "THUNDERHEAD", PT_CONTOUR, { .06f, .07f, .09f }, { .44f, .52f, .62f }, FN_SATIN, false } },
    { { "TOW ROPE", PT_BANDS, { .34f, .21f, .04f }, { .04f, .04f, .04f }, FN_SATIN, false }, { "PLATE CUTTER", PT_BRUSHED, { .32f, .33f, .35f }, { .05f, .10f, .20f }, FN_METAL, false } },
    { { "SAME TO YOU", PT_STRIPES, { .030f, .030f, .034f }, { .56f, .05f, .04f }, FN_GLOSS, false }, { "FULL HOUSE", PT_SCALES, { .55f, .54f, .50f }, { .20f, .03f, .03f }, FN_GLOSS, false } },
    { { "HOUSE CALL", PT_BANDS, { .62f, .64f, .64f }, { .46f, .04f, .035f }, FN_SATIN, false }, { "SOFT HANDS", PT_FADE, { .22f, .36f, .33f }, { .58f, .62f, .58f }, FN_SATIN, false } },
    { { "PILOT LIGHT", PT_CRACKS, { .04f, .045f, .06f }, { .12f, .45f, 1 }, FN_MATTE, true }, { "OVEN DOOR", PT_PATINA, { .24f, .23f, .23f }, { .24f, .08f, .03f }, FN_METAL, false } },
    { { "SHIFT BELL", PT_STRIPES, { .05f, .16f, .15f }, { .58f, .50f, .32f }, FN_SATIN, false }, { "HARD HAT", PT_SPECKLE, { .60f, .38f, .03f }, { .07f, .06f, .05f }, FN_GLOSS, false } },
    { { "FULL QUIVER", PT_TIGER, { .19f, .12f, .055f }, { .06f, .038f, .02f }, FN_SATIN, false }, { "LAST LEAF", PT_CAMO, { .36f, .15f, .03f }, { .13f, .12f, .035f }, FN_MATTE, false } },
    { { "LIGHTNING ROD", PT_CRACKS, { .04f, .045f, .07f }, { .45f, .65f, 1 }, FN_SATIN, true }, { "CATTLE GATE", PT_BANDS, { .10f, .10f, .095f }, { .58f, .55f, .46f }, FN_MATTE, false } },
    { { "FAR SIGHT", PT_CONTOUR, { .05f, .07f, .04f }, { .50f, .58f, .28f }, FN_SATIN, false }, { "TALON", PT_SCALES, { .20f, .17f, .13f }, { .06f, .05f, .04f }, FN_SATIN, false } },
    { { "KNOCK TWICE", PT_BANDS, { .55f, .53f, .48f }, { .52f, .17f, .02f }, FN_MATTE, false }, { "WRECKING CREW", PT_SPLINTER, { .44f, .27f, .04f }, { .09f, .08f, .07f }, FN_SATIN, false } },
    { { "BIG SUNDAY", PT_STRIPES, { .48f, .46f, .38f }, { .10f, .15f, .10f }, FN_GLOSS, false }, { "FAREWELL", PT_FADE, { .07f, .065f, .06f }, { .50f, .16f, .05f }, FN_MATTE, false } },
};
extern const Look& rareLook(int id, int army); // gold and the final skins, see trades.h
static const Look& lookAt(int kind, int id, int army = 0) { return id < LOOKS ? LOOK[id] : id < ALLLOOKS ? SPECIAL[kind][id - LOOKS] : rareLook(id, army); }
static int lookCost(int id) { return !id ? 0 : id < CHEAP ? 500 : id < LOOKS ? 2000 : 10000; }
static u32 lookBits(int kind, int id, int army = 0) { // all of it in one number for the card: pattern, finish, shine, two colors of 12 bits
    if (!id) return 0;
    const Look& q = lookAt(kind, id, army);
    auto c = [](vec3 v) { auto f = [](float x) { return (u32)(sqrtf(clampf(x, 0, 1)) * 15 + .5f); }; return f(v.x) << 8 | f(v.y) << 4 | f(v.z); };
    return (u32)q.pat | (u32)q.finish << 4 | (u32)q.glow << 6 | c(q.a) << 8 | c(q.b) << 20;
}
