// models.h - every model, built in code when the game starts, in the manner of OPERAND: matte chamfered machines, bone and gray hulls, azure roofs,
// hazard yellow, dark buttresses with small lit windows. The worker is OPERAND's soldier at .56 of his size, the hauler and the ore are its own too.
// One tile is 1 unit, y is up, fronts look toward +z. own() parts take their color from the instance.
#pragma once
#include "mold.h"
#include "themes.h"
#include "workers.h"

enum {
    M_LADDER, M_LADDER7 = M_LADDER + 6, M_GOAL, M_GOAL7 = M_GOAL + 6, M_EDGE, M_EDGE7 = M_EDGE + 6, M_RING, M_PLAIN, M_PLAIN7 = M_PLAIN + 6, M_BEAM2, M_BEAM3, M_PLATE, M_PAD, M_SLAB, M_FILL,   // ladders, goals, and the line round a ladder that can be picked up, of 1 to 7 tiles
    M_SAWBED, M_BLADE, M_WELDBED, M_CLAMP, M_LEVER, M_HANDLE,
    M_BODY, M_HEAD, M_ARMU, M_ARMF, M_HAND, M_THIGH, M_SHIN, M_FOOT, M_WORKER, M_WORKER2, M_WHEAD, M_WARMU, M_WARMF, M_WHAND, M_WTHIGH, M_WSHIN, M_WFOOT, M_WREST,   // the man of the jobs, and those of the warehouse (workers.h)
    M_TILE, M_WALL, M_ROOFBOX, M_HOUSE, M_HRIB, M_ROOF, M_WINDOW, M_GATE, M_PIPES, M_HULL, M_RIB, M_CORNER, M_FPOST, M_FARM, M_CRATES,
    M_LAMP, M_BULB, M_CAT, M_BANNER, M_AGAVE, M_ORE, M_ROCK, M_STACK, M_HAULER, M_RIM, M_RIMRIB,
    M_STEP, M_REBAR, M_LOW, M_LOW3 = M_LOW + 2, M_PILLAR, M_RAWWALL, M_CHIMNEY, M_SCAFFOLD, M_CONSOLE, M_STAGE, M_COLUMN, M_BARS,   // the test rooms are a building site
    M_THEME, M_THEME9 = M_THEME + theme::COUNT * TH_N - 1, M_DISPLAY, M_LEVEL, M_LEVEL3 = M_LEVEL + 3, M_FILLS, M_FILLS9 = M_FILLS + theme::warehouse::NFILL * 3 - 1, M_HOLESIDE, M_HOLE, M_POST, M_STICK, M_TERMINAL, M_CABINET, M_CONVEYOR, M_COMPRESSOR, // the other looks for them (themes.h); the display on a lever and what it shows; what nobody can stand on in the warehouse; a gap in its floor; the machines round about
    M_GRASS, M_WATER, M_SKY, M_MARK, M_N
};
enum { KMARK = 50, KDOT, KCROSS, KSQUARE, KPUFF, KTILE = 41, KICE = 62, KLAND = 60, KWATER, KSKY = 75 };

namespace make {
static const vec3 BONE = { .66f, .64f, .59f }, GRAY = { .40f, .41f, .42f }, DARK = { .13f, .135f, .15f }, STEEL = { .52f, .54f, .57f }, HAZARD = { .92f, .62f, .08f }, RUBBER = { .07f, .07f, .075f }, GLASS = { .06f, .10f, .13f };
static const vec3 WARM = { 1, .72f, .38f }, CYAN = { .35f, .95f, 1 }, AZURE = { .10f, .42f, .95f }, VERMILION = { .92f, .20f, .10f }, FUR = { .93f, .40f, .06f };
static M34 man(float yoff = 0) { return mS(.644f, .56f, .59f) * mT(0, yoff, 0); }

// ---- a ladder of L tiles, two rungs a tile, so a head fits between them. The blue end is at 0, the red one at L-1. The rails take the instance's color
template <int L> static void ladder(Forge& f) {
    const float HX = L * .5f - .04f, M = (L - 1) * .5f; f.both([&](float s) {
        const float z = s * .24f; f.own(); f.box(V(M, 0, z), V(2 * (HX - .33f), .066f, .040f), .008f);
        for (int e = 0; e < 2; e++) { const float d = e ? 1.f : -1.f; const vec3 c = e ? VERMILION : AZURE; f.paint(c); f.box(V(M + d * (HX - .17f), 0, z), V(.34f, .068f, .044f), .008f); f.paint(e ? V(1, .22f, .10f) : V(.20f, .70f, 1), 127); f.box(V(M + d * (HX - .17f), .035f, z), V(.24f, .006f, .016f), 0); f.paint(DARK); f.box(V(M + d * (HX - .34f), 0, z), V(.035f, .069f, .045f), .005f); f.box(V(M + d * HX, 0, z), V(.036f, .078f, .054f), .008f); }
        f.paint(DARK); for (int k = 1; k < 2 * L - 1; k++) f.box(V(k * .5f - .25f, 0, z), V(.050f, .068f, .044f), .005f);
    });
    for (int k = 0; k < 2 * L; k++) { const float x = k * .5f - .25f; if (k == 0) f.paint(AZURE); else if (k == 2 * L - 1) f.paint(VERMILION); else f.paint(STEEL, 40); f.pipe(V(x, 0, -.225f), V(x, 0, .225f), .018f, 10); }
}

// ---- the worker. His body begins at the hip
static void body(Forge& f) {
    f.m = man(); f.paint(DARK); f.taper(V(0, .02f, 0), V(.34f, .20f, .26f), .92f, .92f, 0, .04f); f.cyl(V(0, .08f, 0), V(0, .30f, 0), .145f, .17f, 10, 0);
    f.paint(RUBBER); for (int i = 0; i < 3; i++) f.ring(V(0, .14f + i * .06f, 0), V(0, 1, 0), .15f + i * .008f, .018f, 14, 5); f.paint(HAZARD); f.box(V(0, .055f, .13f), V(.10f, .07f, .05f), .012f);
    f.paint(GRAY); f.both([&](float s) { f.box(V(s * .16f, .05f, .02f), V(.09f, .13f, .14f), .02f); });
    f.paint(BONE); f.side({ { -.17f, .30f }, { .13f, .28f }, { .21f, .40f }, { .20f, .56f }, { .08f, .66f }, { -.14f, .66f }, { -.20f, .50f } }, -.235f, .235f, .05f);
    f.own(); f.side({ { .17f, .40f }, { .235f, .43f }, { .225f, .55f }, { .14f, .60f } }, -.15f, .15f, .02f); f.paint(DARK); f.cyl(V(0, .64f, -.01f), V(0, .74f, .005f), .09f, .08f, 10, 0); f.ring(V(0, .665f, -.01f), V(0, 1, 0), .115f, .035f, 16, 6);
    f.own(); f.both([&](float s) { f.ball(V(s * .30f, .575f, -.01f), V(.125f, .125f, .145f), 12, 5, -.35f, PI / 2); }); f.paint(DARK); f.both([&](float s) { f.ring(V(s * .30f, .535f, -.01f), V(0, 1, 0), .112f, .018f, 14, 5); });
    f.paint(GRAY); f.box(V(0, .48f, -.24f), V(.30f, .30f, .13f), .035f); f.paint(BONE); f.both([&](float s) { f.cyl(V(s * .09f, .34f, -.33f), V(s * .09f, .58f, -.33f), .045f, .045f, 10, .015f); });
}
static void head(Forge& f) {   // the neck at the origin; the helmet is half as big again as a soldier's, to be seen from above
    f.m = mS(.86f) * mT(0, -.71f, 0); f.own(); f.ball(V(0, .875f, -.005f), V(.135f, .14f, .155f), 18, 8, -.25f, PI / 2); f.paint(BONE); f.side({ { -.13f, .76f }, { .09f, .745f }, { .165f, .80f }, { .16f, .84f }, { -.15f, .87f } }, -.125f, .125f, .03f);
    f.box(V(0, 1.000f, -.01f), V(.036f, .042f, .10f), .010f); f.paint(GLASS, 80); f.side({ { .06f, .82f }, { .165f, .83f }, { .17f, .885f }, { .12f, .925f }, { .04f, .92f } }, -.112f, .112f, .02f); f.paint(CYAN, 127); f.box(V(0, .872f, .172f), V(.15f, .016f, .012f), 0);
    f.paint(DARK); f.both([&](float s) { f.cyl(V(s * .125f, .845f, -.03f), V(s * .155f, .845f, -.03f), .045f, .035f, 10, .01f); });
}
static void armU(Forge& f) { f.paint(DARK); f.capsule(V(0, 0, 0), V(0, .17f, 0), .035f, .030f, 8); f.own(); f.cyl(V(0, .045f, 0), V(0, .135f, 0), .046f, .040f, 8, .008f); }
static void armF(Forge& f) { f.paint(GRAY); f.capsule(V(0, 0, 0), V(0, .15f, 0), .033f, .027f, 8); f.paint(BONE); f.cyl(V(0, .030f, 0), V(0, .125f, 0), .043f, .037f, 8, .008f); }
// the right glove round a rail: wrist at the origin, the rail runs along z through (0, .065, 0). Palm outside, four fingers over the top and down inside, thumb underneath
static void hand(Forge& f) {
    f.paint(RUBBER); f.cyl(V(0, -.018f, 0), V(.024f, .026f, 0), .030f, .030f, 8, .004f); f.box(V(.037f, .062f, 0), V(.026f, .082f, .084f), .008f); f.own(); f.box(V(.053f, .066f, 0), V(.010f, .050f, .062f), .004f); f.paint(RUBBER);
    for (int i = 0; i < 4; i++) { const float z = -.0315f + i * .021f, l = i == 0 || i == 3 ? .038f : .046f; f.box(V(.004f, .1125f, z), V(.076f, .017f, .0185f), .005f); f.box(V(-.0325f, .108f - l * .5f, z), V(.016f, l, .0185f), .005f); }
    f.box(V(.004f, .0195f, -.030f), V(.060f, .018f, .024f), .005f); f.box(V(-.0325f, .0320f, -.030f), V(.016f, .036f, .024f), .005f);
}
static void thigh(Forge& f) { f.m = mS(.62f, .56f, .62f); f.paint(DARK); f.capsule(V(0, 0, 0), V(0, -.44f, 0), .088f, .068f, 10); f.own(); f.taper(V(0, -.17f, .035f), V(.15f, .26f, .13f), 1.12f, 1.1f, 0, .03f); }
static void shin(Forge& f) { f.m = mS(.62f, .56f, .62f); f.paint(BONE); f.ball(V(0, 0, .045f), V(.075f, .085f, .055f), 10, 6); f.paint(DARK); f.capsule(V(0, 0, 0), V(0, -.36f, 0), .066f, .058f, 10); f.paint(GRAY); f.taper(V(0, -.20f, .012f), V(.135f, .25f, .155f), 1, .95f, 0, .03f); }
static void foot(Forge& f) { f.m = mS(.66f, .56f, .62f); f.paint(DARK); f.side({ { -.11f, -.11f }, { .17f, -.11f }, { .185f, -.06f }, { .08f, .02f }, { -.09f, .02f } }, -.068f, .068f, .02f); f.paint(RUBBER); f.box(V(0, -.102f, .03f), V(.15f, .03f, .30f), .01f); }

// ---- buildings
static void windows(Forge& f, vec3 a, vec3 b, int n, float w, float h, vec3 out, vec3 glow, float rim = .025f) {
    vec3 s = norm(b - a), u = V(0, 1, 0); for (int i = 0; i < n; i++) { vec3 c = mixv(a, b, (i + .5f) / n); f.paint(DARK); f.box(c + out * .006f, V(fabsf(s.x) * (w + rim * 2) + fabsf(s.z) * .024f, h + rim * 2, fabsf(s.z) * (w + rim * 2) + fabsf(s.x) * .024f), .005f); vec3 p = c + out * .020f; f.paint(glow, 127); f.quad(p - s * (w * .5f) - u * (h * .5f), p + s * (w * .5f) - u * (h * .5f), p + s * (w * .5f) + u * (h * .5f), p - s * (w * .5f) + u * (h * .5f), out); }
}
static void tile(Forge& f) { f.own(); f.quad(V(-.5f, 0, -.5f), V(.5f, 0, -.5f), V(.5f, 0, .5f), V(-.5f, 0, .5f), V(0, 1, 0)); for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, -.6f, .5f), V(-.5f, -.6f, .5f), V(0, 0, 1)); }); }
static void wall(Forge& f) {   // a block of the inner buildings, exactly 1 high
    f.paint(BONE); f.box(V(0, .46f, 0), V(1, .92f, 1), .010f); f.paint(DARK); f.box(V(0, .05f, 0), V(1.018f, .10f, 1.018f), .010f); f.own(); f.box(V(0, .945f, 0), V(1.02f, .09f, 1.02f), .016f); for (int i = 0; i < 4; i++) f.box(V(-.375f + i * .25f, .99f, 0), V(.028f, .026f, .97f), .006f);
}
static void roofBox(Forge& f) { f.paint(DARK); f.box(V(0, 1.035f, 0), V(.46f, .09f, .46f), .016f); f.paint(GRAY); f.ring(V(0, 1.082f, 0), V(0, 1, 0), .15f, .018f, 20, 6); for (int i = 0; i < 3; i++) f.at(V(0, 1.082f, 0), i * PI / 3, [&] { f.box(V(0, 0, 0), V(.028f, .010f, .29f), .003f); }); }
static void house(Forge& f) { f.paint(BONE); f.box(V(0, 1, 0), V(1, 2, 1), .010f); f.paint(DARK); f.box(V(0, .09f, 0), V(1.018f, .18f, 1.018f), .012f); f.paint(GRAY); f.box(V(0, 1.02f, 0), V(1.014f, .06f, 1.014f), .010f); }
static void houseRib(Forge& f) { f.own(); f.box(V(-.5f, 1.0f, 0), V(.13f, 2.0f, 1.03f), .020f); f.paint(HAZARD); f.box(V(-.5f, .22f, 0), V(.135f, .05f, 1.034f), .008f); }
static void roof(Forge& f) {   // one saw tooth, its lit window toward -x
    f.m = mRY(PI / 2); f.own(); f.side({ { -.50f, 2.0f }, { .50f, 2.0f }, { .50f, 2.12f }, { -.36f, 2.66f }, { -.50f, 2.66f } }, -.60f, .60f, .022f); f.m = mI(); windows(f, V(-.5f, 2.42f, -.55f), V(-.5f, 2.42f, .55f), 3, .27f, .28f, V(-1, 0, 0), WARM);
}
static void window(Forge& f) { windows(f, V(-.33f, 0, 0), V(.33f, 0, 0), 2, .19f, .16f, V(0, 0, 1), WARM); }
static void gate(Forge& f) {   // a roller door with a striped frame
    f.paint(DARK); f.box(V(0, .355f, .004f), V(.70f, .71f, .034f), .010f); f.paint(GRAY); for (int i = 0; i < 6; i++) f.box(V(0, .055f + i * .098f, .020f), V(.50f, .084f, .020f), .006f); f.both([&](float s) { for (int k = 0; k < 6; k++) { f.paint(k & 1 ? DARK : HAZARD); f.box(V(s * .295f, .055f + k * .098f, .022f), V(.056f, .097f, .020f), .003f); } }); f.paint(WARM, 127); f.box(V(0, .665f, .024f), V(.32f, .032f, .014f), 0);
}
static void pipes(Forge& f) { f.paint(DARK); f.both([&](float s) { f.path({ V(s * .10f - .02f, .12f, .030f), V(s * .10f - .02f, .60f, .030f), V(s * .30f, .70f, .030f), V(s * .30f, .82f, .030f), V(s * .30f, .82f, -.02f) }, .022f, 8); f.box(V(s * .30f, .82f, .006f), V(.075f, .075f, .016f), .004f); }); f.paint(HAZARD); f.both([&](float s) { f.ring(V(s * .10f - .02f, .40f, .030f), V(0, 1, 0), .024f, .007f, 12, 5); }); }
// ---- the hull round the yard
static void hull(Forge& f) {   // runs along x
    f.own(); f.side({ { -.46f, .08f }, { .46f, .08f }, { .46f, .84f }, { .36f, 1.0f }, { -.36f, 1.0f }, { -.46f, .84f } }, -.5f, .5f, .010f); f.paint(DARK); f.box(V(0, .06f, 0), V(1, .12f, .99f), .010f); f.paint(V(.30f, .31f, .33f)); f.both([&](float s) { f.box(V(0, .52f, s * .463f), V(1, .035f, .012f), .003f); });
}
static void rib(Forge& f) { f.paint(V(.17f, .175f, .195f)); f.both([&](float s) { f.taper(V(0, .52f, s * .455f), V(.30f, 1.04f, .12f), .80f, 1, 0, .016f); }); f.taper(V(0, 1.02f, 0), V(.26f, .09f, 1.03f), .9f, 1, 0, .016f); f.both([&](float s) { f.paint(V(1, .85f, .60f), 127); f.box(V(0, .66f, s * .513f), V(.085f, .20f, .012f), 0); }); }
static void corner(Forge& f) { f.paint(V(.17f, .175f, .195f)); f.taper(V(0, .54f, 0), V(1.02f, 1.08f, 1.02f), .92f, .92f, 0, .035f); f.paint(GRAY); f.box(V(0, 1.085f, 0), V(.62f, .05f, .62f), .016f); f.paint(CYAN, 127); f.cyl(V(0, 1.10f, 0), V(0, 1.14f, 0), .085f, .070f, 14, .008f); f.paint(DARK); f.ring(V(0, 1.115f, 0), V(0, 1, 0), .105f, .018f, 18, 6); }
static void rim(Forge& f) { f.own(); f.side({ { -.30f, -.10f }, { .30f, -.10f }, { .30f, .26f }, { .20f, .36f }, { -.20f, .36f }, { -.30f, .26f } }, -.5f, .5f, .010f); f.box(V(0, -1.35f, 0), V(1, 2.5f, .50f), .010f); f.paint(DARK); f.box(V(0, -.20f, 0), V(1, .10f, .64f), .010f); }
static void rimRib(Forge& f) { f.paint(V(.17f, .175f, .195f)); f.box(V(0, .15f, 0), V(.34f, .52f, .76f), .030f); f.box(V(0, -1.3f, 0), V(.30f, 2.6f, .62f), .030f); f.both([&](float s) { f.paint(s > 0 ? V(1, .85f, .60f) : V(.55f, .85f, 1), 127); f.box(V(0, .20f, s * .383f), V(.10f, .20f, .012f), 0); }); f.paint(V(1, .85f, .60f), 127); f.box(V(0, .413f, 0), V(.07f, .012f, .24f), 0); }

// ---- low things, crates, the place it has to go
static void fencePost(Forge& f) { f.paint(DARK); f.cyl(V(0, 0, 0), V(0, .50f, 0), .045f, .040f, 10, .008f); f.box(V(0, .025f, 0), V(.17f, .05f, .17f), .012f); f.own(); f.cyl(V(0, .47f, 0), V(0, .54f, 0), .056f, .046f, 10, .012f); }
static void fenceArm(Forge& f) { f.paint(BONE); for (float y : { .19f, .39f }) f.box(V(.26f, y, 0), V(.50f, .062f, .030f), .008f); f.paint(DARK); f.box(V(.5f, .24f, 0), V(.050f, .48f, .056f), .010f); }
static void crystal(Forge& f, u32& r, vec3 b, vec3 up, float h, float w) { f.paint(mixv(V(.72f, .17f, .03f), V(.95f, .36f, .07f), rnd01(r)), 40); M34 old = f.m; f.m = f.m * Forge::along(b, b + up); vec3 tip = V((rnd01(r) - .5f) * w, h, (rnd01(r) - .5f) * w); for (int k = 0; k < 6; k++) { float p = k * PI / 3, q = (k + 1) * PI / 3; vec3 A = V(cosf(p) * w * .8f, 0, sinf(p) * w * .8f), B = V(cosf(q) * w * .8f, 0, sinf(q) * w * .8f), C = V(cosf(p) * w, h * .72f, sinf(p) * w), D = V(cosf(q) * w, h * .72f, sinf(q) * w); f.quad(A, B, D, C, A + B); f.tri(C, D, tip, C + D); } f.m = old; }
static void crates(Forge& f) {   // a bin of ore on a skid
    f.paint(DARK); f.both([&](float s) { f.box(V(s * .28f, .035f, 0), V(.16f, .07f, .86f), .012f); }); f.box(V(0, .10f, 0), V(.88f, .07f, .88f), .014f); f.paint(BONE); f.box(V(0, .47f, 0), V(.82f, .70f, .82f), .020f);
    for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.paint(GRAY); for (int i = -1; i <= 1; i++) f.box(V(i * .20f, .46f, .412f), V(.05f, .60f, .030f), .008f); f.paint(HAZARD); f.box(V(.395f, .47f, .395f), V(.115f, .80f, .115f), .016f); f.box(V(0, .845f, .400f), V(.80f, .075f, .085f), .014f); f.paint(DARK); f.box(V(.395f, .20f, .395f), V(.120f, .08f, .120f), .012f); f.box(V(.395f, .72f, .395f), V(.120f, .05f, .120f), .012f); });
    f.paint(V(.12f, .09f, .08f)); f.box(V(0, .80f, 0), V(.74f, .06f, .74f), 0); u32 r = 91; for (int i = 0; i < 15; i++) { float a = i * 2.4f, d = i ? .10f + .22f * rnd01(r) : 0, h = i ? .17f + .14f * rnd01(r) : .33f; crystal(f, r, V(cosf(a) * d, .78f, sinf(a) * d), norm(V(cosf(a) * d * 1.8f, 1, sinf(a) * d * 1.8f)), h, .040f + .045f * rnd01(r) + (i ? 0 : .02f)); }
}
template <int L> static void goal(Forge& f) {   // the ladder's own outline, projected on the ground
    const float M = (L - 1) * .5f; f.own(127); f.both([&](float s) { f.box(V(M, .006f, s * .24f), V(L - .08f, .008f, .050f), 0); f.box(V(M, .006f, s * .43f), V(L - .06f, .008f, .026f), 0); f.box(V(M + s * (L * .5f - .03f), .006f, 0), V(.026f, .008f, .886f), 0); }); for (int k = 0; k < 2 * L; k++) f.box(V(k * .5f - .25f, .006f, 0), V(.036f, .008f, .44f), 0);
}
// the same ladder, all of it in the instance's color: for the rooms
template <int L> static void plainLadder(Forge& f) {
    const float HX = L * .5f - .04f, M = (L - 1) * .5f; f.own(); f.both([&](float s) { f.box(V(M, 0, s * .24f), V(2 * HX, .066f, .040f), .008f); f.box(V(M + s * HX, 0, .24f), V(.036f, .078f, .054f), .008f); f.box(V(M + s * HX, 0, -.24f), V(.036f, .078f, .054f), .008f); }); for (int k = 0; k < 2 * L; k++) { const float x = k * .5f - .25f; f.pipe(V(x, 0, -.225f), V(x, 0, .225f), .018f, 10); }
}
// its silhouette, a little wider all round and flat. The ladder lies in it, so that only a thin line along every rail and rung is left
template <int L> static void edge(Forge& f) {
    const float W = .019f, HX = L * .5f - .04f, M = (L - 1) * .5f; f.own(127); f.both([&](float s) { f.box(V(M, .018f, s * .24f), V(2 * (HX + .018f + W), .004f, .044f + 2 * W), 0); }); for (int k = 0; k < 2 * L; k++) f.box(V(k * .5f - .25f, .003f, 0), V(.036f + 2 * W, .004f, .44f), 0);
}
static void ring(Forge& f) { f.own(127); f.ring(V(0, .012f, 0), V(0, 1, 0), .365f, .017f, 40, 6); }   // where a man has to stand in the rooms: the circle and nothing else
template <int L> static void beam(Forge& f) {   // a long container on the same yellow frame as the bins, along x, its first tile at the origin
    const float M = (L - 1) * .5f, W = L - .12f; f.paint(DARK); for (int i = 0; i < 2 * L; i++) f.box(V(i * .5f - .25f, .035f, 0), V(.16f, .07f, .84f), .012f); f.box(V(M, .10f, 0), V(W, .07f, .88f), .014f); f.paint(BONE); f.box(V(M, .47f, 0), V(W - .06f, .70f, .80f), .020f);
    f.both([&](float s) {
        f.paint(GRAY); for (int i = 0; i < 5 * L - 2; i++) { const float x = i * .2f - .20f; if (x < L - .72f) f.box(V(x, .46f, s * .405f), V(.05f, .58f, .030f), .008f); } f.paint(HAZARD); f.box(V(M, .845f, s * .398f), V(W - .03f, .075f, .085f), .014f); f.box(V(M, .165f, s * .400f), V(W - .03f, .055f, .080f), .010f); f.box(V(M + s * (W * .5f - .042f), .845f, 0), V(.085f, .075f, .80f), .014f);
        f.both([&](float e) { const float x = M + e * (W * .5f - .045f); f.paint(HAZARD); f.box(V(x, .47f, s * .395f), V(.115f, .80f, .115f), .016f); f.paint(DARK); f.box(V(x, .20f, s * .395f), V(.120f, .08f, .120f), .012f); f.box(V(x, .72f, s * .395f), V(.120f, .05f, .120f), .012f); });
        f.paint(DARK); f.both([&](float e) { f.box(V(M + e * (W * .5f - .028f), .46f, s * .16f), V(.020f, .54f, .26f), .006f); f.paint(STEEL, 40); f.pipe(V(M + e * (W * .5f - .012f), .26f, s * .07f), V(M + e * (W * .5f - .012f), .66f, s * .07f), .012f, 6); f.paint(DARK); });
    });
    f.paint(V(.20f, .21f, .22f)); f.box(V(M, .835f, 0), V(W - .10f, .05f, .74f), .006f); f.paint(GRAY); for (int i = 0; i < 4 * L - 1; i++) f.box(V(i * .25f - .25f, .865f, 0), V(.040f, .020f, .66f), .005f);
}
static void plate(Forge& f) { f.paint(DARK); f.lathe({ { .43f, 0 }, { .43f, .016f }, { .41f, .026f }, { .30f, .026f }, { .30f, 0 } }, 28); f.own(127); f.ring(V(0, .024f, 0), V(0, 1, 0), .365f, .017f, 32, 6); }   // the ring in the floor
static void pad(Forge& f) { f.paint(V(.30f, .31f, .33f)); f.lathe({ { .295f, -.06f }, { .295f, .040f }, { .275f, .056f }, { 0, .056f } }, 28); f.paint(GRAY); for (int k = 0; k < 6; k++) f.at(V(0, .056f, 0), k * PI / 3, [&] { f.box(V(0, 0, .215f), V(.060f, .012f, .075f), .004f); }); }   // what goes down under a weight
static void slab(Forge& f) {   // a gate: a block one tile big whose top is at 0. It sinks into the ground
    f.paint(V(.24f, .25f, .27f)); f.box(V(0, -.50f, 0), V(.94f, .98f, .94f), .020f); f.paint(DARK); f.box(V(0, -.010f, 0), V(.99f, .020f, .99f), .006f); f.box(V(0, -.95f, 0), V(.98f, .10f, .98f), .010f);
    for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.paint(GRAY); f.box(V(0, -.50f, .470f), V(.56f, .64f, .030f), .010f); f.paint(DARK); f.box(V(.465f, -.50f, .465f), V(.075f, .97f, .075f), .012f); f.own(127); f.box(V(0, -.30f, .488f), V(.44f, .050f, .010f), 0); f.box(V(0, -.70f, .488f), V(.44f, .050f, .010f), 0); f.box(V(0, .002f, .425f), V(.90f, .010f, .040f), 0); });
    f.paint(GRAY); f.box(V(0, .002f, 0), V(.62f, .012f, .62f), .004f);
}
// machines on the line between two tiles. The line runs along z, the ladder comes along x, its rails at z = -.24 and .24
static void sawBed(Forge& f) {   // a slot between two striped rails, a lamp at each end
    f.paint(RUBBER); f.box(V(0, .004f, 0), V(.10f, .012f, .96f), 0); f.both([&](float s) { for (int k = 0; k < 12; k++) { f.paint(k & 1 ? DARK : HAZARD); f.box(V(s * .085f, .010f, -.44f + k * .08f), V(.075f, .024f, .080f), 0); } f.paint(DARK); f.box(V(0, .018f, s * .445f), V(.25f, .040f, .085f), .010f); f.paint(V(1, .16f, .05f), 127); f.box(V(0, .040f, s * .445f), V(.14f, .008f, .036f), 0); });
}
static void blade(Forge& f) {   // one round blade standing on its edge, its axle at the origin
    f.paint(STEEL, 40); f.cyl(V(-.009f, 0, 0), V(.009f, 0, 0), .125f, .125f, 28, .003f); for (int k = 0; k < 18; k++) { const float a = k * 2 * PI / 18, c = cosf(a), s = sinf(a), c2 = cosf(a + .22f), s2 = sinf(a + .22f); f.quad(V(-.009f, c * .120f, s * .120f), V(-.009f, c2 * .120f, s2 * .120f), V(-.009f, c2 * .152f, s2 * .152f), V(-.009f, c2 * .152f, s2 * .152f), V(-1, 0, 0)); f.quad(V(.009f, c * .120f, s * .120f), V(.009f, c2 * .120f, s2 * .120f), V(.009f, c2 * .152f, s2 * .152f), V(.009f, c2 * .152f, s2 * .152f), V(1, 0, 0)); f.quad(V(-.009f, c * .120f, s * .120f), V(.009f, c * .120f, s * .120f), V(.009f, c2 * .152f, s2 * .152f), V(-.009f, c2 * .152f, s2 * .152f), V(0, c, s)); }
    f.paint(VERMILION); f.both([&](float s) { f.cyl(V(s * .008f, 0, 0), V(s * .013f, 0, 0), .070f, .066f, 18, .002f); }); f.paint(DARK); f.cyl(V(-.016f, 0, 0), V(.016f, 0, 0), .022f, .022f, 10, .002f);
}
static void weldBed(Forge& f) {   // a lit seam between two dark rails
    f.paint(DARK); f.box(V(0, .006f, 0), V(.26f, .018f, .96f), .004f); f.own(127); f.box(V(0, .018f, 0), V(.030f, .008f, .90f), 0); f.both([&](float s) { f.paint(GRAY); f.box(V(s * .090f, .018f, 0), V(.045f, .012f, .94f), .003f); });
}
static void clamp(Forge& f) {   // two electrodes that close on the rails from outside
    f.both([&](float s) { f.paint(DARK); f.box(V(0, .035f, s * .420f), V(.24f, .070f, .110f), .012f); f.paint(BONE); f.box(V(0, .078f, s * .405f), V(.17f, .030f, .080f), .010f); f.paint(V(.72f, .34f, .12f), 40); f.both([&](float e) { f.cyl(V(e * .045f, .050f, s * .370f), V(e * .030f, .046f, s * .300f), .017f, .009f, 10, .003f); }); f.own(127); f.box(V(0, .095f, s * .405f), V(.10f, .008f, .026f), 0); });
}
// a lever for the test rooms: its box sits on a wall at z = 0 and looks toward +z. The handle turns round x in the middle of the slot
static void lever(Forge& f) {
    f.paint(DARK); f.box(V(0, 0, .035f), V(.40f, .56f, .070f), .014f); f.paint(BONE); f.both([&](float s) { f.box(V(s * .115f, 0, .080f), V(.110f, .48f, .040f), .010f); }); f.paint(RUBBER); f.box(V(0, 0, .072f), V(.090f, .46f, .012f), 0); f.own(127); f.both([&](float s) { f.box(V(s * .185f, 0, .074f), V(.018f, .50f, .010f), 0); }); f.paint(HAZARD); for (int k = 0; k < 4; k++) f.both([&](float s) { f.box(V(s * .115f, -.165f + k * .11f, .101f), V(.070f, .018f, .006f), 0); });
}
static void handle(Forge& f) { f.paint(DARK); f.cyl(V(-.060f, 0, 0), V(.060f, 0, 0), .042f, .042f, 14, .006f); f.paint(STEEL, 40); f.pipe(V(0, 0, 0), V(0, 0, .27f), .020f, 10); f.own(); f.ball(V(0, 0, .30f), V(.062f, .062f, .062f), 16, 10); }
static void fill(Forge& f) {   // a sunken block seen from above: its lid level with the ground, ore packed round it
    f.paint(V(.12f, .09f, .08f)); f.box(V(0, -.33f, 0), V(1.0f, .60f, 1.0f), .012f); f.paint(HAZARD); for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.box(V(0, -.030f, .405f), V(.89f, .050f, .080f), .010f); }); f.paint(V(.36f, .37f, .38f)); f.box(V(0, -.040f, 0), V(.74f, .050f, .74f), .006f); f.paint(V(.22f, .23f, .24f)); for (int i = 0; i < 4; i++) f.box(V(-.27f + i * .18f, -.012f, 0), V(.045f, .016f, .64f), .004f);
}

// ---- what waits at the end of a job
static void lamp(Forge& f) { f.paint(DARK); f.lathe({ { .13f, 0 }, { .13f, .03f }, { .10f, .06f }, { .05f, .09f }, { 0, .09f } }, 16); f.pipe(V(0, .05f, 0), V(0, .74f, 0), .030f, 10); f.paint(HAZARD); f.ring(V(0, .30f, 0), V(0, 1, 0), .032f, .012f, 16, 6); f.ring(V(0, .38f, 0), V(0, 1, 0), .032f, .012f, 16, 6); f.paint(BONE); f.cyl(V(0, .72f, 0), V(0, .79f, 0), .070f, .105f, 14, .012f); f.lathe({ { 0, .955f }, { .125f, .955f }, { .135f, .975f }, { .125f, .995f }, { .06f, 1.045f }, { 0, 1.045f } }, 16); f.paint(DARK); for (int k = 0; k < 4; k++) { float a = k * PI / 2 + PI / 4; f.pipe(V(cosf(a) * .092f, .78f, sinf(a) * .092f), V(cosf(a) * .092f, .965f, sinf(a) * .092f), .010f, 6); } f.pipe(V(0, 1.04f, 0), V(0, 1.12f, 0), .010f, 6); }
static void bulb(Forge& f) { f.own(80); f.ball(V(0, .87f, 0), V(.066f, .084f, .066f), 16, 10); }
static void cat(Forge& f) {   // somebody built it. It sits, looking toward +z
    f.paint(BONE); f.taper(V(0, .135f, .005f), V(.150f, .215f, .175f), .66f, .60f, .012f, .022f); f.paint(FUR); f.taper(V(0, .150f, -.032f), V(.162f, .200f, .125f), .66f, .62f, .020f, .022f); f.both([&](float s) { f.ball(V(s * .072f, .062f, -.020f), V(.040f, .062f, .078f), 12, 8); });
    f.both([&](float s) { f.paint(BONE); f.box(V(s * .036f, .078f, .088f), V(.034f, .135f, .036f), .008f); f.paint(DARK); f.box(V(s * .036f, .013f, .098f), V(.046f, .026f, .064f), .008f); f.box(V(s * .082f, .013f, .045f), V(.044f, .026f, .080f), .008f); });
    f.paint(DARK); f.cyl(V(0, .235f, .012f), V(0, .275f, .018f), .040f, .038f, 10, 0); f.paint(HAZARD); f.ring(V(0, .243f, .013f), V(0, 1, 0), .046f, .010f, 16, 6);
    // a wide low head, a flat face, ears out at the corners, whiskers
    f.paint(FUR); f.ball(V(0, .325f, .018f), V(.108f, .074f, .080f), 14, 8); f.paint(BONE); f.both([&](float s) { f.ball(V(s * .022f, .300f, .080f), V(.030f, .023f, .024f), 10, 6); }); f.paint(DARK); f.box(V(0, .315f, .101f), V(.020f, .013f, .012f), .004f); f.both([&](float s) { for (int k = 0; k < 2; k++) f.pipe(V(s * .040f, .302f - k * .010f, .088f), V(s * .135f, .310f - k * .026f, .066f), .0026f, 4); });
    f.both([&](float s) { f.paint(GLASS, 80); f.ball(V(s * .045f, .341f, .078f), V(.027f, .024f, .016f), 14, 8); f.paint(CYAN, 127); f.ball(V(s * .045f, .341f, .088f), V(.018f, .017f, .010f), 12, 6); f.paint(DARK); f.box(V(s * .045f, .341f, .097f), V(.006f, .026f, .006f), .001f); });
    f.both([&](float s) { M34 old = f.m; f.m = f.m * mT(s * .066f, .378f, .008f) * mRZ(-s * .24f); f.paint(FUR); f.taper(V(0, .022f, 0), V(.070f, .066f, .034f), .12f, .45f, 0, .004f); f.paint(DARK); f.taper(V(0, .018f, .016f), V(.040f, .044f, .008f), .14f, 1, -.007f, 0); f.m = old; });
    f.paint(DARK); f.path({ V(.02f, .032f, -.085f), V(.105f, .030f, -.105f), V(.150f, .028f, -.045f), V(.150f, .028f, .040f), V(.120f, .028f, .090f) }, .017f, 8); f.paint(FUR); f.capsule(V(.150f, .028f, .030f), V(.118f, .028f, .096f), .023f, .017f, 8);
}
static void banner(Forge& f) {   // hangs from y = 0 down, on the face at z = 0
    f.paint(DARK); f.pipe(V(-.49f, 0, .055f), V(.49f, 0, .055f), .018f, 8); f.both([&](float s) { f.box(V(s * .42f, 0, .025f), V(.03f, .03f, .06f), .004f); }); f.own(); f.box(V(0, -.27f, .055f), V(.80f, .54f, .014f), .004f); f.paint(BONE); f.m = mRY(PI / 2);
    for (int i = 0; i < 2; i++) { const float y = -.41f + i * .16f; f.side({ { -.24f, y }, { 0, y + .15f }, { 0, y + .235f }, { -.24f, y + .085f } }, -.070f, -.060f, .001f); f.side({ { .24f, y }, { 0, y + .15f }, { 0, y + .235f }, { .24f, y + .085f } }, -.070f, -.060f, .001f); } f.m = mI(); f.box(V(0, -.525f, .055f), V(.80f, .03f, .018f), .004f);
}

// ---- round about
static void agave(Forge& f) { u32 r = 4; for (int i = 0; i < 15; i++) { float a = i * 2.4f, t = i / 14.0f, l = .34f - .10f * t, up = .30f + 1.05f * t, w = .050f; vec3 d = V(cosf(a), 0, sinf(a)), s = V(-sinf(a), 0, cosf(a)), m = d * (l * .5f * cosf(up)) + V(0, l * .5f * sinf(up) + .03f, 0), e = d * (l * cosf(up * .8f)) + V(0, l * sinf(up) * .86f, 0), n = norm(V(0, 1, 0) - d * .3f); f.paint(mixv(V(.13f, .25f, .24f), V(.27f, .42f, .39f), rnd01(r))); f.quad(d * .02f - s * w * .5f, d * .02f + s * w * .5f, m + s * w, m, n - s * .6f); f.quad(d * .02f + s * w * .5f, d * .02f - s * w * .5f, m - s * w, m, n + s * .6f); f.tri(m, m + s * w, e, n - s * .6f); f.tri(m, m - s * w, e, n + s * .6f); } }
static void ore(Forge& f) { u32 r = 7932; f.paint(V(.23f, .19f, .17f)); for (int i = 0; i < 9; i++) { float a = rnd01(r) * 6.28f, d = .5f + rnd01(r) * .8f, s = .35f + rnd01(r) * .35f; f.at(V(cosf(a) * d, .02f, sinf(a) * d), rnd01(r) * 6, [&] { f.taper(V(0, 0, 0), V(s * 1.5f, s, s * 1.2f), .6f, .6f, .05f, s * .2f); }, rnd01(r) * .5f); } for (int i = 0; i < 8; i++) { float a = i * 2.4f + rnd01(r), d = i ? .25f + rnd01(r) * .55f : 0, h = i ? .7f + rnd01(r) * .9f : 2.0f; crystal(f, r, V(cosf(a) * d, -.1f, sinf(a) * d), norm(V(cosf(a) * d * .8f, 1, sinf(a) * d * .8f)), h, h * .16f + .07f); } }
static void rock(Forge& f) { u32 r = 5; for (int i = 0; i < 4; i++) { f.paint(mixv(V(.36f, .27f, .19f), V(.52f, .40f, .28f), rnd01(r))); float s = i ? .18f + rnd01(r) * .16f : .46f; f.at(V(i ? cosf(i * 2.2f) * .36f : 0, s * .30f, i ? sinf(i * 2.2f) * .34f : 0), rnd01(r) * 6, [&] { f.taper(V(0, 0, 0), V(s * 1.4f, s, s), .62f, .55f, s * .08f, s * .16f); }, rnd01(r) * .3f); } }
static void stack(Forge& f) { f.paint(GRAY); f.lathe({ { .30f, 0 }, { .26f, .35f }, { .175f, 2.35f }, { .215f, 2.42f }, { .215f, 2.55f }, { .15f, 2.55f }, { .14f, 2.3f }, { 0, 2.3f } }, 18); f.paint(HAZARD); f.ring(V(0, 2.12f, 0), V(0, 1, 0), .188f, .028f, 22, 6); f.paint(DARK); f.lathe({ { .42f, 0 }, { .42f, .07f }, { .38f, .11f }, { 0, .11f } }, 8); }
static void hauler(Forge& f) {   // with a full bin and its cutter down
    f.m = mS(.62f); f.both([&](float s) { f.track(s * .52f, .26f, -.52f, .50f, .0f, .20f); }); f.paint(DARK); f.box(V(0, .34f, 0), V(.80f, .20f, 1.36f), .04f); f.own(); f.side({ { -.02f, .42f }, { .62f, .42f }, { .72f, .56f }, { .60f, .78f }, { .42f, 1.16f }, { .02f, 1.18f }, { -.06f, .80f } }, -.36f, .36f, .05f);
    f.paint(GLASS, 80); f.side({ { .50f, .80f }, { .655f, .80f }, { .47f, 1.12f }, { .36f, 1.10f } }, -.30f, .30f, .02f); f.both([&](float s) { f.side({ { .10f, .80f }, { .50f, .80f }, { .36f, 1.09f }, { .10f, 1.09f } }, s * .33f, s * .375f, .012f); }); f.paint(BONE); f.side({ { -.80f, .46f }, { -.12f, .46f }, { -.10f, .86f }, { -.90f, .86f } }, -.42f, .42f, .03f); f.paint(DARK); f.box(V(0, .855f, -.49f), V(.68f, .03f, .62f), .01f);
    f.paint(HAZARD); f.both([&](float s) { f.box(V(s * .43f, .84f, -.50f), V(.05f, .07f, .82f), .015f); }); f.box(V(0, .84f, -.91f), V(.90f, .07f, .05f), .015f); f.paint(DARK); f.cyl(V(.27f, 1.12f, -.02f), V(.27f, 1.36f, -.04f), .04f, .04f, 8, .01f); f.paint(WARM, 127); f.both([&](float s) { f.box(V(s * .25f, .61f, .715f), V(.11f, .06f, .03f), .01f); }); f.paint(HAZARD, 127); f.cyl(V(-.2f, 1.18f, .15f), V(-.2f, 1.25f, .15f), .05f, .04f, 10, .01f);
    M34 old = f.m; f.m = old * mT(0, .84f, -.49f); u32 r = 77; for (int i = 0; i < 11; i++) { vec3 c = V((rnd01(r) - .5f) * .5f, .06f + rnd01(r) * .09f, (rnd01(r) - .5f) * .46f); f.paint(mixv(V(.72f, .17f, .03f), V(.95f, .36f, .07f), rnd01(r)), 40); float k = .8f + rnd01(r) * .6f; f.at(c, rnd01(r) * 6, [&] { f.taper(V(0, 0, 0), V(.17f, .16f, .17f) * k, .6f, .7f, .02f, .03f); }, rnd01(r)); }
    f.m = old * mT(0, .44f, .60f) * mRX(.10f); f.paint(HAZARD); f.both([&](float s) { f.side({ { -.05f, -.05f }, { .30f, .10f }, { .50f, .0f }, { .46f, -.07f }, { .29f, .02f }, { .02f, -.09f } }, s * .20f, s * .26f, .015f); }); f.paint(DARK); f.pipe(V(-.27f, 0, 0), V(.27f, 0, 0), .045f, 8); f.paint(STEEL, 40); f.cyl(V(-.32f, -.04f, .52f), V(.32f, -.04f, .52f), .13f, .13f, 14, .02f); for (int i = 0; i < 24; i++) { float a = i * 2.4f, x = -.28f + .56f * (i / 23.0f); vec3 d = V(0, cosf(a), sinf(a)), c = V(x, -.04f, .52f); f.cyl(c + d * .11f, c + d * .20f, .035f, .006f, 5, 0); }
}
}

// ---- the building site of the test rooms. Its concrete is lighter the higher it is, in layers half a tile thick: smooth is for standing on, broken is not
namespace make {
static const vec3 RAW = { .46f, .45f, .42f }, RUST = { .30f, .13f, .07f }, WHITE = { .80f, .79f, .75f }, PLANK = { .52f, .36f, .19f };
static const vec3 TALLEST = { .87f, .87f, .85f };
static void step(Forge& f) { f.own(110); f.box(V(0, .5f, 0), V(.985f, 1, .985f), .010f); f.paint(V(.055f, .056f, .060f)); for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.quad(V(-.415f, 1.004f, .39f), V(.415f, 1.004f, .39f), V(.415f, 1.004f, .415f), V(-.415f, 1.004f, .415f), V(0, 1, 0)); }); }   // a block to stand on, exactly 1 high: smooth, with a thin line round its top
// a low wall H halves high, broken off on top. Its edge is the same all round, so that it can be turned
template <int H> static void low(Forge& f) {
    const float t = H * .5f, e = t - .09f; const int N = 7; u32 r = 40 + H * 7; float y[N + 1][N + 1]; for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) { const float q = rnd01(r); y[i][j] = i && j && i < N && j < N ? e - .055f + q * .085f : e; } auto P = [&](int i, int j) { return V(i / (float)N - .5f, y[i][j], j / (float)N - .5f); }; const vec3 up = V(0, 1, 0);
    f.own(110); for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { if (rnd01(r) < .5f) { f.tri(P(i, j), P(i + 1, j), P(i + 1, j + 1), up); f.tri(P(i, j), P(i + 1, j + 1), P(i, j + 1), up); } else { f.tri(P(i, j), P(i + 1, j), P(i, j + 1), up); f.tri(P(i + 1, j), P(i + 1, j + 1), P(i, j + 1), up); } }
    for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, e, .5f), V(-.5f, e, .5f), V(0, 0, 1)); });
}
static void rebar(Forge& f) { const float e = -.15f; f.paint(RUST); f.path({ V(-.22f, e, -.16f), V(-.21f, -.045f, -.16f), V(-.04f, -.018f, -.23f) }, .017f, 7); f.path({ V(.18f, e, .06f), V(.19f, -.05f, .06f), V(.27f, -.018f, .21f) }, .017f, 7); }   // out of some of those tops. They end at 0, where a ladder lies
static void lip(Forge& f, float w, float y) { f.own(); for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.box(V(0, y - .02f, w * .5f - .018f), V(w + .012f, .06f, .05f), .003f); }); }   // one thin line round the top. It turns red while a ladder is about
static void tops(Forge& f, float r, float y, float up) { f.paint(RUST); int q = 0; f.both([&](float s) { f.both([&](float u) { const float l = up * (q & 1 ? .75f : 1.f); f.path({ V(s * r, y - .05f, u * r), V(s * r, y + l * .6f, u * r), V(s * r + (q & 1 ? .05f : -.04f), y + l, u * r + (q & 2 ? .05f : -.06f)) }, .019f, 7); q++; }); }); }
static void pillar(Forge& f) { f.paint(TALLEST, 110); f.box(V(0, .07f, 0), V(1, .14f, 1), .02f); f.box(V(0, .95f, 0), V(.82f, 1.82f, .82f), .045f); lip(f, .82f, 1.86f); tops(f, .22f, 1.86f, .34f); }
static void rawWall(Forge& f) { f.paint(TALLEST, 110); f.box(V(0, .93f, 0), V(1, 1.86f, 1), .012f); lip(f, 1.0f, 1.86f); tops(f, .27f, 1.86f, .28f); }
static void chimney(Forge& f) {
    f.paint(RAW, 100); f.box(V(0, .10f, 0), V(1, .20f, 1), .02f); f.paint(V(.40f, .17f, .10f)); f.lathe({ { .46f, .18f }, { .38f, 1.95f }, { .43f, 1.98f }, { .43f, 2.10f }, { .30f, 2.10f }, { .28f, 1.60f }, { 0, 1.60f } }, 24); f.paint(V(.26f, .10f, .06f)); for (int k = 0; k < 9; k++) { const float y = .34f + k * .13f; f.ring(V(0, y, 0), V(0, 1, 0), .457f - (y - .18f) * .0452f, .007f, 24, 4); }
    f.own(); f.lathe({ { .42f, 2.05f }, { .438f, 2.05f }, { .438f, 2.112f }, { .385f, 2.112f }, { .385f, 2.09f } }, 24);
}
static void brace(Forge& f, float w, float y0, float y1) { for (int k = 0; k < 4; k++) f.at(V(0, 0, 0), k * PI / 2, [&] { f.pipe(V(-w, y0, w), V(w, y1, w), .016f, 6); }); }
static void deck(Forge& f, float y) { for (int k = 0; k < 4; k++) { f.paint(PLANK * (k & 1 ? .82f : 1.f)); f.box(V(0, y, -.345f + k * .23f), V(.98f, .035f, .215f), .006f); } }
static void scaffold(Forge& f) {   // boards at every height, so that nothing gets through
    f.paint(STEEL, 40); f.both([&](float s) { f.both([&](float e) { f.pipe(V(s * .44f, 0, e * .44f), V(s * .44f, 2.12f, e * .44f), .026f, 8); f.paint(DARK); f.box(V(s * .44f, .015f, e * .44f), V(.12f, .03f, .12f), .004f); f.paint(STEEL, 40); }); }); for (float y : { .47f, .97f, 1.47f, 1.86f }) { f.paint(STEEL, 40); f.both([&](float s) { f.pipe(V(-.5f, y - .04f, s * .44f), V(.5f, y - .04f, s * .44f), .018f, 6); f.pipe(V(s * .44f, y - .04f, -.5f), V(s * .44f, y - .04f, .5f), .018f, 6); }); deck(f, y); }
    f.paint(STEEL, 40); brace(f, .44f, .06f, .95f); brace(f, .44f, .95f, 1.85f); lip(f, .99f, 1.895f);
}
static void console(Forge& f) {   // the lever lies on top at .74, inside a frame that is as high as a shoulder and can carry a ladder
    f.paint(DARK); f.box(V(0, .04f, 0), V(.92f, .08f, .92f), .012f); f.paint(BONE); f.box(V(0, .37f, 0), V(.80f, .62f, .80f), .03f); f.own(127); f.box(V(0, .52f, 0), V(.812f, .035f, .812f), 0); f.paint(DARK); f.box(V(0, .695f, 0), V(.84f, .05f, .84f), .010f); f.own();
    f.both([&](float s) { f.both([&](float e) { f.pipe(V(s * .46f, 0, e * .46f), V(s * .46f, .97f, e * .46f), .026f, 8); f.ball(V(s * .46f, .972f, e * .46f), V(.028f, .028f, .028f), 8, 6); }); f.pipe(V(-.46f, .975f, s * .46f), V(.46f, .975f, s * .46f), .025f, 8); f.pipe(V(s * .46f, .975f, -.46f), V(s * .46f, .975f, .46f), .025f, 8); });
}
static void stage(Forge& f) {   // a scaffold against the outside of the slab. Its boards are below the edge
    f.paint(STEEL, 40); f.both([&](float s) { f.both([&](float e) { f.pipe(V(s * .5f, -1.8f, e * .36f), V(s * .5f, -.12f, e * .36f), .022f, 7); }); f.pipe(V(-.5f, -.20f, s * .36f), V(.5f, -.20f, s * .36f), .016f, 6); f.pipe(V(-.5f, -1.0f, s * .36f), V(.5f, -1.0f, s * .36f), .016f, 6); }); f.pipe(V(-.5f, -1.7f, .37f), V(.5f, -.45f, .37f), .015f, 6); f.both([&](float s) { f.pipe(V(s * .5f, -.45f, -.42f), V(s * .5f, -.45f, .42f), .016f, 6); });
    for (int k = 0; k < 3; k++) { f.paint(PLANK * (k & 1 ? .80f : 1.f)); f.box(V(0, -.42f, -.23f + k * .23f), V(.99f, .035f, .215f), .006f); }
}
static void column(Forge& f) { f.paint(RAW * .8f, 100); f.box(V(0, -1.2f, 0), V(.46f, 1.3f, .46f), .03f); }
static void bars(Forge& f) { u32 r = 31; f.paint(PLANK); f.both([&](float s) { f.box(V(s * .55f, .05f, 0), V(.10f, .10f, .62f), .01f); }); f.paint(RUST); for (int i = 0; i < 16; i++) { const int row = i < 7 ? 0 : i < 12 ? 1 : 2, k = i - (row == 0 ? 0 : row == 1 ? 7 : 12), n = row == 0 ? 7 : row == 1 ? 5 : 4; const float z = (k - (n - 1) * .5f) * .075f, o = (rnd01(r) - .5f) * .16f; f.pipe(V(-1 + o, .13f + row * .06f, z), V(1 + o, .13f + row * .06f, z + (rnd01(r) - .5f) * .03f), .028f, 6); } }
}

struct Models {
    std::vector<MV> v; std::vector<u32> ix; struct Rng2 { u32 o0, on, g0, gn, l0, ln; } m[M_N] = {}; std::string wrong;
    void put(int id, const std::vector<MV>& pv, const std::vector<u32>& o, const std::vector<u32>& g) { u32 base = (u32)v.size(); v.insert(v.end(), pv.begin(), pv.end()); Rng2 r = {}; r.o0 = (u32)ix.size(); r.on = (u32)o.size(); for (u32 i : o) ix.push_back(i + base); r.g0 = (u32)ix.size(); r.gn = (u32)g.size(); for (u32 i : g) ix.push_back(i + base); r.l0 = r.o0; r.ln = r.on; m[id] = r; }
    template<class F> void add(int id, F f) { MB b; f(b); put(id, b.v, b.ix, b.gx); }
    void forge(int id, void (*fn)(Forge&)) { Forge f; fn(f); std::vector<u32> o(f.v.size()); for (u32 i = 0; i < o.size(); i++) o[i] = i; for (const MV& q : f.v) if (!(fabsf(q.p.x) < 50 && fabsf(q.p.y) < 50 && fabsf(q.p.z) < 50)) wrong = fmt("model %d has a point nowhere", id); put(id, f.v, o, std::vector<u32>()); }
    void build() {
        v.clear(); ix.clear(); wrong.clear(); static const struct { int id; void (*f)(Forge&); } L[] = {
            { M_LADDER, make::ladder<1> }, { M_LADDER + 1, make::ladder<2> }, { M_LADDER + 2, make::ladder<3> }, { M_LADDER + 3, make::ladder<4> }, { M_LADDER + 4, make::ladder<5> }, { M_LADDER + 5, make::ladder<6> }, { M_LADDER7, make::ladder<7> }, { M_GOAL, make::goal<1> }, { M_GOAL + 1, make::goal<2> }, { M_GOAL + 2, make::goal<3> }, { M_GOAL + 3, make::goal<4> }, { M_GOAL + 4, make::goal<5> }, { M_GOAL + 5, make::goal<6> }, { M_GOAL7, make::goal<7> }, { M_RING, make::ring }, { M_PLAIN, make::plainLadder<1> }, { M_PLAIN + 1, make::plainLadder<2> }, { M_PLAIN + 2, make::plainLadder<3> }, { M_PLAIN + 3, make::plainLadder<4> }, { M_PLAIN + 4, make::plainLadder<5> }, { M_PLAIN + 5, make::plainLadder<6> }, { M_PLAIN7, make::plainLadder<7> }, { M_EDGE, make::edge<1> }, { M_EDGE + 1, make::edge<2> }, { M_EDGE + 2, make::edge<3> }, { M_EDGE + 3, make::edge<4> }, { M_EDGE + 4, make::edge<5> }, { M_EDGE + 5, make::edge<6> }, { M_EDGE7, make::edge<7> },
            { M_SAWBED, make::sawBed }, { M_BLADE, make::blade }, { M_WELDBED, make::weldBed }, { M_CLAMP, make::clamp }, { M_LEVER, make::lever }, { M_HANDLE, make::handle }, { M_BEAM2, make::beam<2> }, { M_BEAM3, make::beam<3> }, { M_PLATE, make::plate }, { M_PAD, make::pad }, { M_SLAB, make::slab }, { M_FILL, make::fill },{ M_BODY, make::body }, { M_HEAD, make::head }, { M_ARMU, make::armU }, { M_ARMF, make::armF }, { M_HAND, make::hand }, { M_THIGH, make::thigh }, { M_SHIN, make::shin }, { M_FOOT, make::foot }, { M_TILE, make::tile }, { M_WALL, make::wall }, { M_ROOFBOX, make::roofBox }, { M_HOUSE, make::house }, { M_HRIB, make::houseRib }, { M_ROOF, make::roof }, { M_WINDOW, make::window }, { M_GATE, make::gate }, { M_PIPES, make::pipes },
            { M_HULL, make::hull }, { M_RIB, make::rib }, { M_CORNER, make::corner }, { M_FPOST, make::fencePost }, { M_FARM, make::fenceArm }, { M_CRATES, make::crates },{ M_LAMP, make::lamp }, { M_BULB, make::bulb }, { M_CAT, make::cat }, { M_BANNER, make::banner }, { M_AGAVE, make::agave }, { M_ORE, make::ore }, { M_ROCK, make::rock }, { M_STACK, make::stack }, { M_HAULER, make::hauler }, { M_RIM, make::rim }, { M_RIMRIB, make::rimRib },
            { M_STEP, make::step }, { M_REBAR, make::rebar },{ M_LOW, make::low<1> }, { M_LOW + 1, make::low<2> }, { M_LOW3, make::low<3> }, { M_PILLAR, make::pillar }, { M_RAWWALL, make::rawWall }, { M_CHIMNEY, make::chimney }, { M_SCAFFOLD, make::scaffold }, { M_CONSOLE, make::console }, { M_STAGE, make::stage }, { M_COLUMN, make::column }, { M_BARS, make::bars } };
        for (auto& l : L) forge(l.id, l.f);
        for (int i = M_WORKER; i <= M_WREST; i++) forge(i, worker::PARTS[i - M_WORKER]);
        for (int i = M_DISPLAY; i <= M_COMPRESSOR; i++) forge(i, theme::warehouse::PROPS[i - M_DISPLAY]);
        for (int t = 0; t < theme::COUNT; t++) for (int k = 0; k < TH_N; k++) forge(M_THEME + t * TH_N + k, theme::MAKE[t][k] ? theme::MAKE[t][k] : theme::MAKE[t][THAT]);
        add(M_GRASS, [](MB& b) { b.mat(1, 0, KLAND); b.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, 0, -.5f), V(-.5f, 0, -.5f)); });
        add(M_WATER, [](MB& b) { b.mat(.06f, 0, KWATER); b.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, 0, -.5f), V(-.5f, 0, -.5f)); });
        add(M_SKY, [](MB& b) { b.mat(1, 0, KSKY); b.ball(V(0, 0, 0), 90, 24); });
        add(M_MARK, [](MB& b) { b.mat(1, 0, K_GLASS); b.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, 0, -.5f), V(-.5f, 0, -.5f)); });
        for (int i = 0; i < M_N; i++) if (!m[i].on && !m[i].gn) wrong = fmt("model %d is empty", i);
    }
};
