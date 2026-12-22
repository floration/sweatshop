// cars.h - every car in the game (all invented), as numbers: the shape its body is lofted from and how it drives.
// carmesh.h turns the shape into triangles. z runs forward from the middle of the car, t runs 0 at the nose to 1 at the tail.
#pragma once
#include "render.h"

struct BodySpec {
    float L, W, H, clr, zf, zr, rf, rr, tw;                    // size, ground clearance, axle positions, wheel radii, tyre width
    float top[6][2];                                          // bonnet and boot line: t, height
    float cowl, roofF, roofP, roofR, deck, roofRy;             // greenhouse stations (t), height at the roof's rear edge
    float planN, planNL, planT, planTL, n, ng, gb, tum, fb, rb, flare, lean;   // plan taper nose/tail, squareness, cabin width, tumblehome, fender bumps
    int head, tail, grille; float hy, ty; bool mid, vents, scoop, blackRoof; int exhaust; float bp;   // lamp styles and heights, engine behind the seats, side vents, bonnet scoop, B pillar
};
enum { TIERS = 5, NCARS = 16, NTRAFFIC = 6 };
struct CarDef { const char* maker; const char* name; int year, tier, level, price; float vmax, accel, grip, nitro, tough, mass; int cyl; BodySpec b; const char* blurb; float paint[3]; int rim; };
static const char* TIERNAME[TIERS] = { "CLASSIC", "SPORT", "SUPER", "HYPER", "NEXT GEN" };
static const char* TIERYEARS[TIERS] = { "1969 - 1989", "2002 - 2008", "2012 - 2015", "2017 - 2021", "2024 - 2027" };

// vmax km/h, accel m/s2 off the line, grip m/s2 in a corner, nitro strength, toughness, tonnes, cylinders (0 = electric)
static const CarDef CARS[NCARS] = {
 { "KESSAI", "HACHI 86", 1986, 0, 1, 0, 212, 8.6f, 19.5f, 1.00f, 0.92f, 0.95f, 4,
   { 4.20f,1.66f,1.32f,0.15f, 1.30f,-1.12f, 0.300f,0.300f,0.20f, {{0,.68f},{.02f,.75f},{.28f,.87f},{.72f,.93f},{.97f,.92f},{1,.86f}}, .29f,.43f,.55f,.70f,.93f,1.25f, .84f,.10f,.86f,.10f, 5.2f,4.0f,.86f,.17f, .000f,.000f,.020f,.04f, 1,1,0, .60f,.74f, false,false,false,false,1,.56f },
   "Light, square and happiest going sideways. Everybody's first getaway car.", { .80f,.80f,.78f }, 0 },
 { "BRANNOCK", "MAULER 427", 1969, 0, 5, 18000, 228, 9.8f, 17.8f, 1.05f, 1.15f, 1.55f, 8,
   { 4.75f,1.90f,1.31f,0.16f, 1.45f,-1.32f, 0.335f,0.345f,0.24f, {{0,.70f},{.025f,.83f},{.33f,.95f},{.70f,.98f},{.95f,1.00f},{1,.88f}}, .36f,.47f,.57f,.67f,.88f,1.25f, .90f,.07f,.90f,.08f, 4.6f,3.6f,.84f,.20f, .020f,.045f,.020f,-.06f, 0,0,0, .70f,.80f, false,false,true,false,2,.60f },
   "Seven liters of bad decisions. Corners are somebody else's problem.", { .72f,.10f,.04f }, 1 },
 { "ADLER", "930 K", 1989, 0, 9, 34000, 246, 10.4f, 20.0f, 1.00f, 1.00f, 1.25f, 6,
   { 4.30f,1.82f,1.30f,0.14f, 1.22f,-1.10f, 0.318f,0.325f,0.25f, {{0,.52f},{.04f,.63f},{.27f,.83f},{.70f,.92f},{.90f,.80f},{1,.62f}}, .29f,.43f,.52f,.66f,.955f,1.20f, .80f,.16f,.80f,.14f, 3.3f,2.9f,.82f,.24f, .060f,.080f,.030f,.02f, 6,1,4, .66f,.68f, false,false,false,false,2,.57f },
   "Engine in the wrong place, everything else exactly right.", { .93f,.72f,.08f }, 2 },
 { "KESSAI", "TSURUGI R", 2002, 1, 14, 58000, 262, 11.4f, 21.6f, 1.12f, 1.05f, 1.55f, 6,
   { 4.60f,1.80f,1.35f,0.14f, 1.42f,-1.25f, 0.330f,0.330f,0.25f, {{0,.62f},{.03f,.74f},{.30f,.90f},{.70f,.97f},{.96f,1.00f},{1,.90f}}, .31f,.44f,.54f,.67f,.87f,1.29f, .86f,.10f,.88f,.09f, 4.2f,3.5f,.85f,.20f, .025f,.030f,.030f,.00f, 2,2,1, .66f,.82f, false,false,false,false,2,.57f },
   "A straight six with twin turbos and a fan club.", { .06f,.12f,.52f }, 3 },
 { "BRANNOCK", "STALWART GT", 2007, 1, 18, 76000, 270, 12.0f, 20.2f, 1.08f, 1.25f, 1.75f, 8,
   { 4.78f,1.92f,1.38f,0.15f, 1.48f,-1.24f, 0.350f,0.355f,0.27f, {{0,.72f},{.025f,.86f},{.32f,1.00f},{.70f,1.04f},{.95f,1.06f},{1,.92f}}, .35f,.47f,.56f,.67f,.88f,1.31f, .90f,.07f,.92f,.07f, 4.4f,3.5f,.84f,.19f, .030f,.050f,.025f,-.05f, 0,0,1, .74f,.86f, false,false,true,false,2,.59f },
   "Supercharged, two tonnes, no apologies.", { .60f,.62f,.64f }, 1 },
 { "HALCYON", "MERLIN V8", 2008, 1, 22, 98000, 284, 12.2f, 22.4f, 1.10f, 1.05f, 1.60f, 8,
   { 4.70f,1.92f,1.27f,0.13f, 1.44f,-1.26f, 0.345f,0.350f,0.27f, {{0,.52f},{.04f,.68f},{.33f,.88f},{.72f,.95f},{.95f,.94f},{1,.80f}}, .35f,.49f,.58f,.70f,.93f,1.18f, .78f,.17f,.84f,.12f, 3.5f,2.9f,.80f,.24f, .045f,.065f,.030f,.03f, 2,3,2, .64f,.78f, false,true,false,false,2,.62f },
   "Dressed for dinner. Late for it, too.", { .03f,.13f,.10f }, 4 },
 { "ADLER", "BLITZ S", 2012, 2, 26, 140000, 304, 13.8f, 24.4f, 1.12f, 1.05f, 1.45f, 6,
   { 4.50f,1.90f,1.28f,0.12f, 1.28f,-1.17f, 0.345f,0.355f,0.29f, {{0,.50f},{.04f,.62f},{.27f,.84f},{.70f,.95f},{.92f,.86f},{1,.70f}}, .28f,.43f,.52f,.66f,.95f,1.19f, .80f,.16f,.82f,.12f, 3.3f,2.9f,.81f,.25f, .060f,.085f,.035f,.02f, 6,3,3, .67f,.76f, false,true,false,false,2,.57f },
   "The old recipe, sharpened for forty years.", { .78f,.80f,.82f }, 2 },
 { "VANTORA", "SAETTA", 2013, 2, 30, 170000, 318, 14.6f, 25.2f, 1.15f, 0.92f, 1.40f, 8,
   { 4.53f,1.95f,1.20f,0.115f, 1.35f,-1.28f, 0.345f,0.360f,0.30f, {{0,.42f},{.04f,.56f},{.20f,.75f},{.60f,.90f},{.93f,.92f},{1,.76f}}, .22f,.41f,.49f,.61f,.91f,1.12f, .74f,.18f,.84f,.10f, 3.6f,2.9f,.78f,.27f, .060f,.075f,.030f,.06f, 2,2,3, .60f,.76f, true,true,false,false,2,.55f },
   "Red, loud and allergic to speed limits.", { .74f,.03f,.025f }, 4 },
 { "KESSAI", "RAIJIN", 2015, 2, 34, 200000, 322, 15.4f, 25.0f, 1.18f, 1.10f, 1.70f, 6,
   { 4.71f,1.92f,1.36f,0.125f, 1.45f,-1.30f, 0.355f,0.360f,0.29f, {{0,.60f},{.035f,.74f},{.31f,.92f},{.70f,1.00f},{.95f,1.02f},{1,.90f}}, .32f,.46f,.55f,.69f,.91f,1.28f, .86f,.11f,.88f,.09f, 4.0f,3.3f,.82f,.22f, .040f,.050f,.035f,.00f, 3,2,3, .70f,.84f, false,true,false,false,2,.59f },
   "Four driven wheels and a grudge against physics.", { .30f,.31f,.34f }, 3 },
 { "HALCYON", "KESTREL", 2017, 3, 38, 270000, 342, 17.0f, 27.0f, 1.15f, 0.95f, 1.30f, 8,
   { 4.55f,1.95f,1.185f,0.11f, 1.34f,-1.30f, 0.350f,0.365f,0.31f, {{0,.40f},{.045f,.54f},{.20f,.74f},{.60f,.90f},{.92f,.91f},{1,.78f}}, .20f,.40f,.48f,.60f,.92f,1.10f, .70f,.20f,.84f,.10f, 3.2f,2.7f,.76f,.29f, .070f,.080f,.035f,.08f, 3,3,3, .60f,.80f, true,true,false,true,2,.54f },
   "Built by people who weigh the screws.", { .90f,.30f,.02f }, 5 },
 { "VANTORA", "FURIA SV", 2019, 3, 42, 340000, 356, 17.8f, 27.4f, 1.20f, 1.00f, 1.55f, 12,
   { 4.80f,2.03f,1.13f,0.105f, 1.42f,-1.32f, 0.355f,0.370f,0.33f, {{0,.36f},{.05f,.50f},{.24f,.73f},{.60f,.87f},{.95f,.94f},{1,.80f}}, .19f,.42f,.48f,.58f,.93f,1.06f, .74f,.17f,.90f,.07f, 5.0f,3.8f,.74f,.33f, .035f,.045f,.030f,.10f, 5,5,3, .56f,.80f, true,true,false,false,2,.54f },
   "Twelve cylinders, doors that point at the sky.", { .30f,.62f,.02f }, 5 },
 { "BRANNOCK", "CYCLONE ZR", 2021, 3, 46, 390000, 362, 18.6f, 27.8f, 1.22f, 1.12f, 1.60f, 8,
   { 4.65f,2.02f,1.225f,0.11f, 1.38f,-1.34f, 0.355f,0.370f,0.32f, {{0,.42f},{.045f,.58f},{.23f,.79f},{.60f,.95f},{.94f,1.00f},{1,.86f}}, .21f,.41f,.49f,.60f,.90f,1.14f, .78f,.15f,.92f,.07f, 4.4f,3.4f,.76f,.29f, .055f,.065f,.030f,.06f, 3,0,3, .64f,.84f, true,true,false,false,4,.55f },
   "They moved the engine. Then they apologized to nobody.", { .02f,.20f,.70f }, 4 },
 { "VOLTA", "ARC RS", 2024, 4, 50, 520000, 382, 22.5f, 28.6f, 1.10f, 1.15f, 2.05f, 0,
   { 4.75f,2.00f,1.28f,0.115f, 1.52f,-1.46f, 0.365f,0.370f,0.31f, {{0,.52f},{.035f,.66f},{.22f,.84f},{.60f,.99f},{.94f,1.03f},{1,.90f}}, .20f,.38f,.50f,.66f,.94f,1.22f, .78f,.16f,.88f,.09f, 3.3f,2.7f,.82f,.25f, .045f,.060f,.025f,.05f, 4,4,4, .67f,.90f, false,false,false,true,0,.55f },
   "No gears, no noise, no mercy off the line.", { .83f,.86f,.90f }, 6 },
 { "ADLER", "ZENIT H", 2025, 4, 54, 620000, 396, 21.8f, 30.4f, 1.25f, 1.08f, 1.50f, 8,
   { 4.66f,2.04f,1.155f,0.10f, 1.40f,-1.36f, 0.360f,0.375f,0.34f, {{0,.40f},{.045f,.53f},{.20f,.74f},{.60f,.90f},{.94f,.92f},{1,.78f}}, .19f,.40f,.48f,.59f,.95f,1.07f, .74f,.17f,.86f,.10f, 3.4f,2.8f,.74f,.31f, .080f,.090f,.040f,.07f, 5,4,3, .60f,.82f, true,true,false,true,2,.54f },
   "Hybrid endurance racer that somehow wears license plates.", { .92f,.92f,.90f }, 6 },
 { "VANTORA", "TEMPESTA", 2026, 4, 57, 760000, 408, 22.6f, 30.8f, 1.30f, 1.02f, 1.52f, 12,
   { 4.82f,2.06f,1.12f,0.095f, 1.46f,-1.36f, 0.362f,0.378f,0.35f, {{0,.34f},{.05f,.48f},{.22f,.71f},{.60f,.87f},{.95f,.93f},{1,.80f}}, .17f,.40f,.47f,.58f,.95f,1.04f, .72f,.18f,.88f,.09f, 4.2f,3.2f,.72f,.34f, .070f,.075f,.035f,.10f, 5,5,3, .55f,.82f, true,true,false,true,4,.53f },
   "Three motors and a V12, all shouting at once.", { .35f,.02f,.42f }, 5 },
 { "NYX", "ONE", 2027, 4, 60, 1000000, 428, 25.5f, 32.0f, 1.35f, 1.10f, 1.70f, 0,
   { 4.62f,2.02f,1.09f,0.09f, 1.42f,-1.40f, 0.362f,0.378f,0.34f, {{0,.36f},{.05f,.50f},{.18f,.70f},{.58f,.86f},{.94f,.88f},{1,.78f}}, .145f,.37f,.46f,.60f,.97f,1.03f, .68f,.21f,.82f,.13f, 3.0f,2.6f,.72f,.33f, .090f,.100f,.040f,.09f, 4,4,4, .57f,.80f, true,true,false,true,0,.54f },
   "Nineteen hundred horsepower and not one of them breathes.", { .015f,.017f,.022f }, 6 },
};
// How each body is styled. rnd: fillet size, 0 knife-edged to 1 pebble. crF/crR: how far the fenders and hips stand up. chF/chR:
// height of the waist crease at the nose and tail (0..1). cut: how deep the flank is hollowed. dome: bonnet bulge. sweep/vee: the
// nose curving or pointing back at its corners, metres. trim: 1 black bumpers and lower half, 2 chrome bumpers.
struct Shape { float rnd, crF, crR, chF, chR, cut, dome, sweep, vee; int trim, louvers; bool tailBlack; };
static const Shape SHAPES[NCARS] = {
   { .02f, .010f,.010f, .66f,.68f, .012f, .012f, .03f,.05f, 1,0,false },   // Hachi 86: a folded paper box
   { .10f, .045f,.085f, .66f,.74f, .030f, .040f, .02f,.07f, 2,0,true },    // Mauler: coke-bottle hips, chrome, a hard front edge
   { 1.0f, .060f,.050f, .60f,.62f, .000f, .000f, .16f,.00f, 0,0,false },   // 930 K: round on purpose
   { .22f, .030f,.050f, .64f,.72f, .022f, .015f, .12f,.03f, 0,0,false },
   { .06f, .050f,.080f, .68f,.76f, .036f, .045f, .03f,.08f, 0,0,true },    // Stalwart: slabs and creases
   { .85f, .050f,.060f, .62f,.66f, .010f, .010f, .19f,.03f, 0,0,false },   // Merlin: a grand tourer, all curves
   { .70f, .060f,.050f, .60f,.66f, .012f, .000f, .18f,.00f, 0,0,false },
   { .34f, .060f,.060f, .58f,.70f, .060f, .010f, .18f,.06f, 0,0,false },
   { .05f, .040f,.060f, .66f,.76f, .040f, .030f, .05f,.12f, 0,0,true },    // Raijin: chiselled out of a block
   { .40f, .080f,.070f, .56f,.70f, .085f, .000f, .20f,.05f, 0,0,true },
   { .015f,.070f,.050f, .58f,.76f, .095f, .020f, .00f,.26f, 0,4,true },    // Furia: a wedge made of triangles
   { .05f, .060f,.070f, .60f,.76f, .085f, .025f, .06f,.17f, 0,3,true },
   { .28f, .050f,.050f, .56f,.68f, .040f, .010f, .18f,.04f, 0,0,true },
   { .16f, .100f,.080f, .56f,.70f, .100f, .000f, .14f,.10f, 0,0,true },
   { .015f,.080f,.060f, .56f,.78f, .110f, .030f, .00f,.27f, 0,5,true },    // Tempesta: sharper still
   { .03f, .080f,.050f, .54f,.74f, .090f, .015f, .05f,.20f, 0,0,true },    // One: stealth facets
};
static const char* COPNAME[NCARS] = { "PATROL HACHI", "HIGHWAY MAULER", "930 K PURSUIT", "TSURUGI UNIT", "STALWART PPV", "MERLIN PURSUIT", "BLITZ INTERCEPTOR", "SAETTA RAPID RESPONSE", "RAIJIN ENFORCER", "KESTREL INTERCEPTOR", "FURIA SPEED ENFORCEMENT", "CYCLONE ENFORCER", "ARC SILENT PURSUIT", "ZENIT UNDERCOVER", "TEMPESTA SPECIAL UNIT", "NYX ONE BLACK UNIT" };

static const BodySpec TRAFFIC[NTRAFFIC] = {
   { 4.65f,1.80f,1.45f,0.19f, 1.40f,-1.35f, 0.32f,0.32f,0.20f, {{0,.68f},{.03f,.80f},{.25f,.98f},{.72f,1.04f},{.96f,1.06f},{1,.92f}}, .25f,.39f,.52f,.68f,.86f,1.39f, .86f,.10f,.88f,.09f, 4.0f,3.6f,.88f,.16f, 0,0,.01f,.0f, 2,3,1, .74f,.86f, false,false,false,false,1,.54f },
   { 4.05f,1.75f,1.50f,0.18f, 1.25f,-1.25f, 0.31f,0.31f,0.19f, {{0,.70f},{.03f,.82f},{.20f,1.00f},{.72f,1.06f},{.97f,1.00f},{1,.92f}}, .20f,.36f,.52f,.84f,.99f,1.42f, .84f,.12f,.92f,.05f, 3.8f,3.8f,.89f,.13f, 0,0,.01f,.0f, 2,3,1, .78f,.90f, false,false,false,false,1,.54f },
   { 4.75f,1.95f,1.76f,0.24f, 1.42f,-1.40f, 0.37f,0.37f,0.24f, {{0,.86f},{.03f,1.00f},{.22f,1.14f},{.72f,1.18f},{.97f,1.14f},{1,1.04f}}, .22f,.36f,.55f,.88f,.99f,1.70f, .88f,.09f,.93f,.05f, 4.6f,4.4f,.90f,.12f, 0,0,.02f,.0f, 1,3,0, .90f,1.00f, false,false,false,false,1,.52f },
   { 5.60f,1.98f,1.80f,0.27f, 1.80f,-1.70f, 0.39f,0.39f,0.25f, {{0,.92f},{.025f,1.08f},{.24f,1.18f},{.54f,1.18f},{.97f,1.14f},{1,1.06f}}, .24f,.33f,.42f,.52f,.565f,1.74f, .92f,.06f,.96f,.04f, 5.4f,4.6f,.88f,.12f, 0,0,.02f,.0f, 1,1,0, .95f,1.00f, false,false,false,false,1,.43f },
   { 5.10f,1.98f,2.05f,0.22f, 1.60f,-1.45f, 0.34f,0.34f,0.21f, {{0,.80f},{.03f,.98f},{.12f,1.18f},{.72f,1.24f},{.98f,1.22f},{1,1.10f}}, .115f,.27f,.50f,.92f,.997f,2.00f, .88f,.08f,.96f,.03f, 5.0f,5.4f,.94f,.08f, 0,0,.0f,.0f, 1,1,0, .84f,1.05f, false,false,false,false,1,.40f },
   { 7.20f,2.30f,2.35f,0.36f, 2.55f,-2.10f, 0.46f,0.46f,0.28f, {{0,1.00f},{.02f,1.20f},{.07f,1.36f},{.24f,1.38f},{.97f,.80f},{1,.74f}}, .065f,.15f,.22f,.285f,.31f,2.28f, .92f,.04f,.98f,.02f, 6.0f,6.0f,.95f,.05f, 0,0,.0f,.0f, 1,1,0, .90f,.66f, false,false,false,false,0,.21f },
};
static const Shape TSHAPES[NTRAFFIC] = {
   { .16f, .010f,.015f, .66f,.70f, .015f, .010f, .10f,.03f, 0,0,false }, { .24f, .010f,.010f, .64f,.70f, .015f, .000f, .11f,.02f, 0,0,false }, { .08f, .020f,.020f, .66f,.70f, .018f, .020f, .06f,.03f, 1,0,false },
   { .06f, .020f,.010f, .68f,.70f, .018f, .030f, .04f,.03f, 1,0,false }, { .14f, .000f,.000f, .55f,.55f, .012f, .000f, .08f,.02f, 1,0,false }, { .04f, .000f,.000f, .62f,.62f, .000f, .000f, .02f,.02f, 1,0,false },
};
static const float TRAFMASS[NTRAFFIC] = { 1.4f, 1.1f, 2.0f, 2.2f, 2.4f, 6.5f };
