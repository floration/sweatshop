// models.h - every machine, soldier and building, in meters, looking along +z. Moving parts are models of their own; scene.h puts them together.
#pragma once
#include "mold.h"
#include "grow.h"

enum Mesh {
    M_HAULER, M_HAULARM, M_ORELOAD, M_FLUXLOAD,
    M_RIFLE, M_LANCER, M_MENDER, M_THIGH, M_SHIN,
    M_WHIPPET, M_WHEEL, M_WHIPGUN,
    M_ANVIL, M_ANVILTUR, M_ANVILGUN,
    M_LONGBOW, M_LONGCRADLE, M_LONGGUN, M_SPADE,
    M_STILT, M_STILTHIP, M_STILTSHIN,
    M_SHRIKE, M_FAN, M_PELICAN,
    M_HALL, M_DISH, M_FARM, M_WHEAT, M_SAILS, M_REFINERY, M_PUMP, M_BARRACKS, M_FACTORY, M_CRANE, M_AIRFIELD, M_LAB, M_LABRING, M_TURRET, M_TURRETGUN,
    M_ORE0, M_ORE1, M_ORE2, M_VENT, M_DRONE, M_SCAFFOLD, M_ROCKET, M_SHELL, M_FLAG, M_CHUNK, M_BLOCK, M_HULL,
    M_PROP0, M_PROPEND = M_PROP0 + 5,
    M_COUNT = M_PROPEND
};
struct MeshRange {
    u32 first, count;
    float reach;
};

namespace models {
static const vec3 BONE = { .66f, .64f, .59f }, GRAY = { .40f, .41f, .42f }, DARK = { .13f, .135f, .15f }, STEEL = { .52f, .54f, .57f }, HAZARD = { .92f, .62f, .08f }, RUBBER = { .07f, .07f, .075f }, GLASS = { .06f, .10f, .13f }, SOIL = { .20f, .14f, .09f };
static const vec3 WARM = { 1, .72f, .38f }, CYAN = { .35f, .95f, 1 }, FLUX = { .30f, 1, .62f };

// ---- soldiers. Their models begin at the hip; the legs are drawn apart so they can walk
static void limb(Forge& f, vec3 a, vec3 b, vec3 c, float r) { // shoulder, elbow, wrist, and a mitten that closes round a grip
    f.paint(DARK);
    f.capsule(a, b, r, r * .85f, 8);
    f.own();
    f.cyl(mix(a, b, .30f), mix(a, b, .80f), r * 1.32f, r * 1.12f, 8, .015f); // a plate, like the one on the forearm
    f.paint(GRAY);
    f.capsule(b, c, r * .95f, r * .8f, 8);
    f.paint(BONE);
    f.cyl(mix(b, c, .18f), mix(b, c, .82f), r * 1.25f, r * 1.1f, 8, .015f);
    f.paint(RUBBER);
    f.ball(c, V(r * 1.05f, r * 1.15f, r * 1.2f), 8, 6);
}
static void trunk(Forge& f, bool big) {
    const float k = big ? 1.12f : 1;
    f.paint(DARK);
    f.taper(V(0, .02f, 0), V(.34f * k, .20f, .26f), .92f, .92f, 0, .04f); // hips
    f.cyl(V(0, .08f, 0), V(0, .30f, .0f), .145f * k, .17f * k, 10, 0);    // belly
    f.paint(RUBBER);
    for (int i = 0; i < 3; i++) f.ring(V(0, .14f + i * .06f, 0), V(0, 1, 0), .15f * k + i * .008f, .018f, 14, 5);
    f.paint(HAZARD);
    f.box(V(0, .055f, .13f), V(.10f, .07f, .05f), .012f);
    f.paint(GRAY);
    f.both([&](float s) { f.box(V(s * .16f * k, .05f, .02f), V(.09f, .13f, .14f), .02f); }); // pouches
    f.paint(BONE);
    f.side({ { -.17f, .30f }, { .13f, .28f }, { .21f, .40f }, { .20f, .56f }, { .08f, .66f }, { -.14f, .66f }, { -.20f, .50f } }, -.235f * k, .235f * k, .05f); // chest
    f.own();
    f.side({ { .17f, .40f }, { .235f, .43f }, { .225f, .55f }, { .14f, .60f } }, -.15f * k, .15f * k, .02f); // plate
    f.paint(DARK);
    f.cyl(V(0, .64f, -.01f), V(0, .74f, .005f), .09f, .08f, 10, 0);
    f.ring(V(0, .665f, -.01f), V(0, 1, 0), .115f * k, .035f, 16, 6);
    f.own();
    f.both([&](float s) { // shoulders
        f.at(V(s * .30f * k, .575f, -.01f), 0, [&] { f.ball(V(0, 0, 0), V(.125f * k, .125f * k, .145f * k), 12, 5, -.35f, PI / 2); });
    });
    f.paint(DARK);
    f.both([&](float s) { f.ring(V(s * .30f * k, .535f, -.01f), V(0, 1, 0), .112f * k, .018f, 14, 5); });
}
static void helmet(Forge& f, vec3 glow, float k = 1) { // smooth shell, a cheek guard, one wide visor
    const vec3 c = V(0, .86f, .01f);
    f.own();
    f.ball(c + V(0, .015f, -.015f), V(.135f, .14f, .155f) * 1 * k, 14, 7, -.25f, PI / 2);
    f.paint(BONE);
    f.side({ { -.13f, .76f }, { .09f, .745f }, { .165f, .80f }, { .16f, .84f }, { -.15f, .87f } }, -.125f * k, .125f * k, .03f);
    f.paint(GLASS, 80);
    f.side({ { .06f, .82f }, { .165f, .83f }, { .17f, .885f }, { .12f, .925f }, { .04f, .92f } }, -.112f * k, .112f * k, .02f);
    f.paint(glow, 127);
    f.box(V(0, .872f, .172f), V(.15f, .016f, .012f), 0);
    f.paint(DARK);
    f.both([&](float s) { f.cyl(V(s * .125f, .845f, -.03f), V(s * .155f, .845f, -.03f), .045f, .035f, 10, .01f); });
}
static void rifleman(Forge& f) {
    trunk(f, false);
    helmet(f, CYAN);
    f.paint(GRAY);
    f.box(V(0, .50f, -.24f), V(.30f, .30f, .13f), .035f); // pack
    f.paint(BONE);
    f.both([&](float s) { f.cyl(V(s * .09f, .37f, -.33f), V(s * .09f, .60f, -.33f), .045f, .045f, 10, .015f); });
    f.paint(DARK);
    f.pipe(V(.13f, .62f, -.24f), V(.13f, 1.0f, -.27f), .008f, 5);
    limb(f, V(.30f, .54f, 0), V(.36f, .32f, .06f), V(.13f, .34f, .27f), .062f);
    limb(f, V(-.30f, .54f, 0), V(-.31f, .36f, .20f), V(-.0f, .38f, .52f), .062f);
    // rifle, held across
    f.at(V(.07f, .39f, .20f), -.10f, [&] {
        f.paint(DARK);
        f.side({ { -.20f, -.03f }, { .34f, -.03f }, { .36f, .05f }, { -.18f, .06f } }, -.026f, .026f, .012f);
        f.side({ { -.42f, -.09f }, { -.18f, -.02f }, { -.18f, .05f }, { -.42f, .04f } }, -.022f, .022f, .012f);
        f.side({ { .06f, -.18f }, { .13f, -.17f }, { .14f, -.02f }, { .05f, -.02f } }, -.018f, .018f, .008f);
        f.side({ { -.06f, -.14f }, { .0f, -.13f }, { .02f, -.02f }, { -.05f, -.02f } }, -.018f, .018f, .008f);
        f.paint(BONE);
        f.box(V(0, .025f, .42f), V(.05f, .055f, .26f), .012f);
        f.paint(STEEL, 40);
        f.muzzle(V(0, .02f, .54f), V(0, .02f, .76f), .018f, .010f, 8);
        f.paint(CYAN, 127);
        f.box(V(0, .085f, .02f), V(.02f, .03f, .08f), 0);
    });
}
static void lancer(Forge& f) {
    trunk(f, true);
    helmet(f, WARM, 1.06f);
    f.paint(GRAY);
    f.box(V(-.02f, .48f, -.26f), V(.36f, .36f, .16f), .04f);
    f.paint(HAZARD); // spare rockets
    for (int i = 0; i < 3; i++) {
        const float x = -.13f + i * .11f;
        f.paint(BONE);
        f.cyl(V(x, .34f, -.36f), V(x, .64f, -.36f), .044f, .044f, 10, .006f);
        f.paint(HAZARD);
        f.cyl(V(x, .64f, -.36f), V(x, .74f, -.36f), .044f, .012f, 10, 0);
    }
    f.paint(DARK);
    f.box(V(-.02f, .44f, -.36f), V(.36f, .05f, .11f), .012f);
    limb(f, V(.335f, .54f, 0), V(.42f, .40f, .12f), V(.31f, .56f, .30f), .070f);
    limb(f, V(-.335f, .54f, 0), V(-.28f, .38f, .25f), V(.10f, .54f, .42f), .070f);
    // launcher on the right shoulder
    f.at(V(.27f, .72f, .0f), 0, [&] {
        f.own();
        f.cyl(V(0, 0, -.46f), V(0, 0, .30f), .088f, .088f, 14, .01f);
        f.paint(DARK);
        f.muzzle(V(0, 0, .28f), V(0, 0, .62f), .102f, .075f, 14);
        f.cyl(V(0, 0, -.45f), V(0, 0, -.60f), .085f, .125f, 14, 0);
        f.ring(V(0, 0, -.12f), V(0, 0, 1), .094f, .015f, 16, 5);
        f.ring(V(0, 0, .16f), V(0, 0, 1), .094f, .015f, 16, 5);
        f.box(V(.02f, -.13f, .30f), V(.045f, .14f, .06f), .012f);
        f.paint(GRAY);
        f.box(V(-.13f, .03f, .20f), V(.07f, .09f, .20f), .015f);
        f.paint(WARM, 127);
        f.box(V(-.13f, .03f, .302f), V(.045f, .055f, .01f), 0);
    });
}
static void mender(Forge& f) {
    trunk(f, false);
    helmet(f, FLUX);
    f.paint(BONE); // two tanks and a mast with a lamp
    f.both([&](float s) { f.capsule(V(s * .10f, .34f, -.27f), V(s * .10f, .62f, -.27f), .085f, .085f, 12); });
    f.paint(FLUX, 127);
    f.both([&](float s) { f.ring(V(s * .10f, .48f, -.27f), V(0, 1, 0), .086f, .012f, 16, 5); });
    f.paint(DARK);
    f.box(V(0, .36f, -.26f), V(.12f, .12f, .10f), .02f);
    f.path({ V(0, .62f, -.27f), V(0, 1.02f, -.30f), V(0, 1.14f, -.18f) }, .018f, 6);
    f.paint(BONE);
    f.cyl(V(0, 1.15f, -.20f), V(0, 1.12f, -.10f), .055f, .075f, 12, .01f);
    f.paint(FLUX, 127);
    f.cyl(V(0, 1.122f, -.105f), V(0, 1.115f, -.085f), .06f, .05f, 12, 0);
    limb(f, V(.30f, .54f, 0), V(.36f, .33f, .08f), V(.17f, .36f, .33f), .060f);
    limb(f, V(-.30f, .54f, 0), V(-.36f, .33f, .08f), V(-.17f, .36f, .33f), .060f);
    f.paint(GRAY); // the projector, both mittens on its side grips
    f.cyl(V(0, .36f, .20f), V(0, .36f, .42f), .085f, .105f, 14, .015f);
    f.paint(DARK);
    f.pipe(V(-.19f, .36f, .33f), V(.19f, .36f, .33f), .02f, 6);
    f.muzzle(V(0, .36f, .40f), V(0, .36f, .52f), .115f, .085f, 16);
    f.paint(FLUX, 127);
    f.cyl(V(0, .36f, .38f), V(0, .36f, .43f), .08f, .08f, 14, 0);
}
static void thigh(Forge& f) { // hangs down .44 from the hip
    f.paint(DARK);
    f.capsule(V(0, 0, 0), V(0, -.44f, 0), .088f, .068f, 10);
    f.own();
    f.taper(V(0, -.17f, .035f), V(.15f, .26f, .13f), 1.12f, 1.1f, 0, .03f);
}
static void shin(Forge& f) { // .47 down to the sole
    f.paint(BONE);
    f.ball(V(0, .0f, .045f), V(.075f, .085f, .055f), 10, 6);
    f.paint(DARK);
    f.capsule(V(0, 0, 0), V(0, -.36f, 0), .066f, .058f, 10);
    f.paint(GRAY);
    f.taper(V(0, -.21f, .012f), V(.135f, .25f, .155f), 1.0f, .95f, 0, .03f);
    f.paint(DARK);
    f.side({ { -.11f, -.47f }, { .17f, -.47f }, { .185f, -.42f }, { .08f, -.35f }, { -.09f, -.35f } }, -.068f, .068f, .02f);
    f.paint(RUBBER);
    f.box(V(0, -.462f, .03f), V(.15f, .03f, .30f), .01f);
}

// ---- hauler: a cab on tracks with a bin behind and a cutter in front
static void hauler(Forge& f) {
    f.both([&](float s) { f.track(s * .52f, .26f, -.52f, .50f, .0f, .20f); });
    f.paint(DARK);
    f.box(V(0, .34f, 0), V(.80f, .20f, 1.36f), .04f);
    f.own();
    f.side({ { -.02f, .42f }, { .62f, .42f }, { .72f, .56f }, { .60f, .78f }, { .42f, 1.16f }, { .02f, 1.18f }, { -.06f, .80f } }, -.36f, .36f, .05f); // cab
    f.paint(GLASS, 80);
    f.side({ { .50f, .80f }, { .655f, .80f }, { .47f, 1.12f }, { .36f, 1.10f } }, -.30f, .30f, .02f);
    f.both([&](float s) { f.side({ { .10f, .80f }, { .50f, .80f }, { .36f, 1.09f }, { .10f, 1.09f } }, s * .33f, s * .375f, .012f); });
    f.paint(BONE); // bin
    f.side({ { -.80f, .46f }, { -.12f, .46f }, { -.10f, .86f }, { -.90f, .86f } }, -.42f, .42f, .03f);
    f.paint(DARK);
    f.box(V(0, .855f, -.49f), V(.68f, .03f, .62f), .01f);
    f.paint(HAZARD);
    f.both([&](float s) { f.box(V(s * .43f, .84f, -.50f), V(.05f, .07f, .82f), .015f); });
    f.box(V(0, .84f, -.91f), V(.90f, .07f, .05f), .015f);
    f.paint(DARK);
    f.cyl(V(.27f, 1.12f, -.02f), V(.27f, 1.36f, -.04f), .04f, .04f, 8, .01f); // exhaust
    f.paint(WARM, 127);
    f.both([&](float s) { f.box(V(s * .25f, .61f, .715f), V(.11f, .06f, .03f), .01f); });
    f.paint(HAZARD, 127);
    f.cyl(V(-.2f, 1.18f, .15f), V(-.2f, 1.25f, .15f), .05f, .04f, 10, .01f);
}
static void haulArm(Forge& f) { // turns up and down at its foot
    f.paint(HAZARD);
    f.both([&](float s) { f.side({ { -.05f, -.05f }, { .30f, .10f }, { .50f, .0f }, { .46f, -.07f }, { .29f, .02f }, { .02f, -.09f } }, s * .20f, s * .26f, .015f); });
    f.paint(DARK);
    f.pipe(V(-.27f, 0, 0), V(.27f, 0, 0), .045f, 8);
    f.paint(STEEL, 40); // the cutting drum
    f.cyl(V(-.32f, -.04f, .52f), V(.32f, -.04f, .52f), .13f, .13f, 14, .02f);
    for (int i = 0; i < 24; i++) {
        float a = i * 2.4f, x = -.28f + .56f * (i / 23.0f);
        vec3 d = V(0, cosf(a), sinf(a)), c = V(x, -.04f, .52f);
        f.cyl(c + d * .11f, c + d * .20f, .035f, .006f, 5, 0);
    }
}
static void oreLoad(Forge& f) {
    u32 r = 77;
    for (int i = 0; i < 11; i++) {
        vec3 c = V((rnd01(r) - .5f) * .5f, .06f + rnd01(r) * .09f, (rnd01(r) - .5f) * .46f);
        f.paint(mix(V(.72f, .17f, .03f), V(.95f, .36f, .07f), rnd01(r)), 40);
        f.at(c, rnd01(r) * 6, [&] { f.taper(V(0, 0, 0), V(.17f, .16f, .17f) * (.8f + rnd01(r) * .6f), .6f, .7f, .02f, .03f); }, rnd01(r));
    }
}
static void fluxLoad(Forge& f) {
    f.paint(GRAY);
    f.both([&](float s) {
        f.cyl(V(s * .17f, .0f, -.12f), V(s * .17f, .34f, -.12f), .13f, .13f, 12, .02f);
        f.cyl(V(s * .17f, .0f, .14f), V(s * .17f, .34f, .14f), .13f, .13f, 12, .02f);
    });
    f.paint(FLUX, 127);
    f.both([&](float s) {
        f.ring(V(s * .17f, .18f, -.12f), V(0, 1, 0), .13f, .022f, 14, 5);
        f.ring(V(s * .17f, .18f, .14f), V(0, 1, 0), .13f, .022f, 14, 5);
    });
}

// ---- whippet: a low buggy on four wheels
static void whippet(Forge& f) {
    f.paint(DARK);
    f.box(V(0, .46f, 0), V(.96f, .16f, 2.5f), .05f);
    f.own();
    f.side({ { -1.30f, .52f }, { 1.05f, .46f }, { 1.52f, .52f }, { 1.46f, .64f }, { .55f, .84f }, { -.10f, .90f }, { -1.35f, .86f } }, -.50f, .50f, .06f);
    f.paint(GLASS, 80);
    f.side({ { .72f, .80f }, { .10f, 1.16f }, { -.35f, 1.16f }, { -.55f, .88f } }, -.36f, .36f, .05f);
    f.paint(BONE);
    f.box(V(0, 1.165f, -.14f), V(.60f, .05f, .46f), .02f);
    f.side({ { -1.40f, .82f }, { -.55f, .84f }, { -.62f, 1.05f }, { -1.28f, 1.02f } }, -.34f, .34f, .04f); // engine
    f.paint(DARK);
    for (int i = 0; i < 4; i++) f.box(V(0, 1.05f, -.74f - i * .14f), V(.50f, .035f, .07f), .01f);
    f.both([&](float s) {
        f.path({ V(s * .24f, .92f, -1.25f), V(s * .30f, .96f, -1.48f), V(s * .30f, 1.12f, -1.62f) }, .05f, 8); // exhausts
        f.paint(GRAY); // mudguards and arms
        f.side({ { .62f, .80f }, { .76f, 1.02f }, { 1.10f, 1.06f }, { 1.40f, .86f }, { 1.34f, .80f }, { 1.08f, .97f }, { .82f, .94f } }, s * .62f, s * .98f, .02f);
        f.side({ { -1.42f, .84f }, { -1.26f, 1.08f }, { -.92f, 1.08f }, { -.70f, .84f }, { -.77f, .80f }, { -.95f, .99f }, { -1.22f, .99f }, { -1.35f, .80f } }, s * .62f, s * 1.0f, .02f);
        f.paint(DARK);
        f.pipe(V(s * .40f, .52f, 1.0f), V(s * .72f, .44f, 1.02f), .05f, 7);
        f.pipe(V(s * .40f, .62f, .92f), V(s * .72f, .50f, 1.0f), .035f, 7);
        f.pipe(V(s * .40f, .54f, -1.02f), V(s * .72f, .48f, -1.05f), .06f, 7);
    });
    f.paint(WARM, 127);
    f.both([&](float s) { f.box(V(s * .30f, .60f, 1.47f), V(.18f, .05f, .05f), .015f); });
    f.paint(V(1, .12f, .08f), 127);
    f.both([&](float s) { f.box(V(s * .36f, .74f, -1.35f), V(.14f, .05f, .03f), .01f); });
    f.paint(DARK);
    f.box(V(0, .42f, 1.44f), V(1.1f, .07f, .10f), .025f);
}
static void whipGun(Forge& f) { // sits on the roof
    f.paint(DARK);
    f.cyl(V(0, 0, 0), V(0, .10f, 0), .20f, .16f, 14, .02f);
    f.paint(GRAY);
    f.side({ { -.30f, .10f }, { .22f, .10f }, { .30f, .18f }, { .20f, .30f }, { -.24f, .32f } }, -.13f, .13f, .03f);
    f.own();
    f.both([&](float s) { f.box(V(s * .19f, .21f, -.06f), V(.09f, .16f, .30f), .025f); });
    f.paint(STEEL, 40);
    f.both([&](float s) { f.muzzle(V(s * .06f, .20f, .22f), V(s * .06f, .20f, .92f), .034f, .018f, 10); });
    f.paint(DARK);
    f.both([&](float s) { f.cyl(V(s * .06f, .20f, .26f), V(s * .06f, .20f, .52f), .05f, .05f, 10, .01f); });
}

// ---- anvil: the tank
static void anvil(Forge& f) {
    f.both([&](float s) { f.track(s * 1.08f, .56f, -1.42f, 1.42f, 0, .38f); });
    f.paint(DARK);
    f.box(V(0, .56f, 0), V(1.7f, .46f, 3.3f), .06f);
    f.paint(BONE);
    f.side({ { -1.82f, .66f }, { 1.60f, .56f }, { 1.98f, .74f }, { 1.05f, 1.12f }, { -1.75f, 1.14f }, { -1.92f, .92f } }, -.86f, .86f, .07f); // hull
    f.own();
    f.both([&](float s) { // skirts
        f.side({ { -1.86f, .74f }, { 1.72f, .74f }, { 1.90f, .84f }, { 1.46f, 1.02f }, { -1.80f, 1.02f } }, s * .84f, s * 1.40f, .04f);
        for (int i = 0; i < 4; i++) f.taper(V(s * 1.385f, .60f, -1.22f + i * .80f), V(.06f, .40f, .74f), 1, 1, 0, .025f);
    });
    f.paint(DARK);
    for (int i = 0; i < 6; i++) f.box(V(0, 1.15f, -1.60f + i * .15f), V(1.1f, .035f, .08f), .012f); // grille
    f.both([&](float s) {
        f.cyl(V(s * .62f, .98f, -1.80f), V(s * .62f, .98f, -2.04f), .10f, .11f, 10, .02f);
        f.paint(WARM, 127);
        f.box(V(s * .62f, .87f, 1.67f), V(.18f, .07f, .06f), .015f);
        f.paint(DARK);
        f.box(V(s * .62f, .945f, 1.60f), V(.26f, .05f, .20f), .015f);
    });
    f.paint(STEEL, 40);
    f.both([&](float s) { f.path({ V(s * .35f, .66f, 1.86f), V(s * .35f, .60f, 2.02f), V(s * .20f, .60f, 2.02f), V(s * .20f, .66f, 1.86f) }, .03f, 6); });
    f.paint(GRAY);
    f.cyl(V(0, 1.10f, -.12f), V(0, 1.19f, -.12f), .82f, .80f, 24, .02f);
}
static void anvilTurret(Forge& f) { // turns on the ring
    f.own();
    f.side({ { -1.08f, .04f }, { .74f, .04f }, { .96f, .20f }, { .62f, .50f }, { -.86f, .54f }, { -1.16f, .34f } }, -.62f, .62f, .08f);
    f.both([&](float s) { // cheeks
        f.at(V(s * .60f, .25f, .18f), s * .18f, [&] { f.taper(V(0, 0, 0), V(.34f, .38f, 1.02f), .62f, .8f, -.05f, .05f); });
    });
    f.paint(BONE);
    f.cyl(V(-.24f, .50f, -.30f), V(-.24f, .60f, -.30f), .24f, .21f, 16, .03f); // hatch
    f.box(V(.30f, .56f, -.34f), V(.32f, .10f, .46f), .03f);
    f.paint(DARK);
    f.box(V(0, .28f, -1.16f), V(.98f, .30f, .20f), .04f); // rack
    f.box(V(0, .22f, .84f), V(.50f, .34f, .30f), .05f);
    f.pipe(V(.44f, .54f, -.86f), V(.44f, 1.34f, -1.0f), .012f, 5);
    f.paint(GLASS, 80);
    f.box(V(.30f, .57f, -.09f), V(.22f, .07f, .05f), .01f);
    f.paint(STEEL, 40);
    f.both([&](float s) { // smoke pots
        for (int i = 0; i < 3; i++) f.cyl(V(s * (.70f + i * .0f), .40f + i * .0f, .06f - i * .15f), V(s * .86f, .50f, .10f - i * .15f), .045f, .045f, 8, .01f);
    });
}
static void anvilGun(Forge& f) { // slides back when it fires
    f.paint(GRAY);
    f.cyl(V(0, .22f, .80f), V(0, .22f, 1.32f), .15f, .12f, 14, .02f);
    f.paint(STEEL, 40);
    f.cyl(V(0, .22f, 1.28f), V(0, .22f, 2.55f), .082f, .070f, 14, 0);
    f.paint(BONE);
    f.cyl(V(0, .22f, 1.72f), V(0, .22f, 2.06f), .112f, .112f, 14, .02f);
    f.paint(DARK);
    f.muzzle(V(0, .22f, 2.50f), V(0, .22f, 2.86f), .125f, .06f, 14);
    f.both([&](float s) { f.box(V(s * .11f, .22f, 2.68f), V(.06f, .10f, .16f), .015f); });
}

// ---- longbow: a gun carriage that digs in
static void longbow(Forge& f) {
    f.both([&](float s) { f.track(s * .86f, .44f, -1.20f, 1.30f, 0, .32f); });
    f.paint(DARK);
    f.box(V(0, .52f, 0), V(1.35f, .40f, 3.0f), .05f);
    f.own();
    f.side({ { .70f, .66f }, { 1.66f, .60f }, { 1.78f, .78f }, { 1.52f, 1.34f }, { 1.14f, 1.46f }, { .74f, 1.42f } }, -.74f, -.08f, .06f); // cab on one side
    f.paint(GLASS, 80);
    f.side({ { 1.50f, .98f }, { 1.70f, 1.00f }, { 1.56f, 1.30f }, { 1.42f, 1.34f } }, -.66f, -.16f, .02f);
    f.side({ { 1.0f, 1.02f }, { 1.44f, 1.02f }, { 1.38f, 1.32f }, { 1.0f, 1.34f } }, -.76f, -.70f, .01f);
    f.paint(BONE);
    f.side({ { -1.55f, .66f }, { .72f, .66f }, { .70f, .90f }, { -1.50f, .92f } }, -.80f, .80f, .05f); // deck
    f.side({ { .72f, .66f }, { 1.62f, .60f }, { 1.60f, .92f }, { .72f, .98f } }, .06f, .74f, .05f);
    f.paint(HAZARD);
    f.both([&](float s) { f.box(V(s * .815f, .78f, -.42f), V(.03f, .12f, 1.9f), .01f); });
    f.paint(DARK);
    f.box(V(.40f, 1.03f, 1.15f), V(.48f, .16f, .66f), .03f);
    f.cyl(V(0, .88f, -.45f), V(0, 1.0f, -.45f), .62f, .58f, 20, .03f);
    f.paint(WARM, 127);
    f.both([&](float s) { f.box(V(s * .52f, .72f, 1.74f), V(.18f, .07f, .05f), .012f); });
}
static void longCradle(Forge& f) { // turns on the deck
    f.paint(GRAY);
    f.both([&](float s) { f.side({ { -.55f, 0 }, { .42f, 0 }, { .26f, .50f }, { .06f, .72f }, { -.16f, .72f }, { -.40f, .40f } }, s * .24f, s * .40f, .04f); });
    f.box(V(0, .08f, -.06f), V(.80f, .14f, 1.0f), .03f);
    f.own();
    f.both([&](float s) { f.box(V(s * .47f, .40f, -.10f), V(.13f, .44f, .56f), .04f); });
    f.paint(DARK);
    f.pipe(V(-.46f, .56f, -.04f), V(.46f, .56f, -.04f), .10f, 12);
}
static void longGun(Forge& f) { // lies along +z, turns at 0
    f.paint(BONE);
    f.side({ { -.95f, -.17f }, { .62f, -.17f }, { .74f, 0 }, { .62f, .17f }, { -.95f, .19f }, { -1.10f, 0 } }, -.19f, .19f, .05f);
    f.paint(DARK);
    f.cyl(V(0, 0, -1.02f), V(0, 0, -1.24f), .16f, .13f, 12, .03f);
    f.both([&](float s) { f.cyl(V(s * .11f, .24f, -.60f), V(s * .11f, .24f, .90f), .055f, .055f, 10, .01f); });
    f.paint(STEEL, 40);
    f.cyl(V(0, 0, .66f), V(0, 0, 3.0f), .115f, .085f, 16, 0);
    f.paint(GRAY);
    f.ring(V(0, 0, 1.15f), V(0, 0, 1), .12f, .025f, 18, 6);
    f.ring(V(0, 0, 1.95f), V(0, 0, 1), .11f, .025f, 18, 6);
    f.own();
    f.cyl(V(0, 0, 2.30f), V(0, 0, 2.55f), .125f, .125f, 16, .02f);
    f.paint(DARK);
    f.muzzle(V(0, 0, 2.95f), V(0, 0, 3.42f), .155f, .075f, 16);
}
static void spade(Forge& f) { // folds out from the side at 0 and reaches the ground 1.0 out, .75 down
    f.paint(HAZARD);
    f.side({ { 0, .06f }, { .98f, -.50f }, { 1.0f, -.62f }, { .90f, -.62f }, { 0, -.10f } }, -.08f, .08f, .02f);
    f.paint(STEEL, 40);
    f.pipe(V(0, -.02f, .20f), V(0, -.42f, .80f), .035f, 8);
    f.paint(DARK);
    f.taper(V(0, -.66f, .97f), V(.42f, .12f, .42f), .6f, .6f, 0, .03f);
}

// ---- stilt: a body the size of a van on four long legs
static void stilt(Forge& f) { // its middle is between the hips
    f.paint(DARK);
    f.cyl(V(0, -.42f, 0), V(0, -.12f, 0), .55f, .80f, 20, .05f);
    f.paint(BONE);
    f.side({ { -1.42f, .04f }, { 1.05f, -.16f }, { 1.72f, .06f }, { 1.76f, .30f }, { .95f, .74f }, { -.55f, .88f }, { -1.50f, .58f } }, -.72f, .72f, .12f);
    f.own();
    f.side({ { -1.30f, .66f }, { .82f, .74f }, { .60f, .92f }, { -.50f, 1.06f }, { -1.24f, .86f } }, -.50f, .50f, .07f); // shell
    f.both([&](float s) { f.at(V(s * .80f, .30f, -.10f), 0, [&] { f.side({ { -1.05f, -.18f }, { .95f, -.22f }, { 1.20f, .02f }, { .70f, .30f }, { -.90f, .34f } }, -.11f, .11f, .05f); }); });
    f.paint(GLASS, 80);
    f.side({ { 1.30f, .16f }, { 1.79f, .15f }, { 1.72f, .36f }, { 1.20f, .56f } }, -.50f, .50f, .04f);
    f.paint(V(1, .35f, .18f), 127); // three eyes
    for (int i = -1; i <= 1; i++) f.cyl(V(i * .27f, .22f, 1.76f), V(i * .27f, .22f, 1.82f), .055f, .045f, 10, 0);
    f.paint(DARK);
    for (int i = 0; i < 5; i++) f.box(V(0, .36f + .0f * i, -1.50f), V(.80f - i * .1f, .04f, .06f), .01f), f.box(V(0, .18f + i * .08f, -1.50f), V(.84f, .035f, .10f), .01f);
    f.both([&](float s) { f.cyl(V(s * .36f, .72f, -1.10f), V(s * .42f, 1.18f, -1.34f), .11f, .09f, 10, .02f); });
    // the cutter hangs under the nose
    f.paint(GRAY);
    f.cyl(V(0, -.22f, .62f), V(0, -.52f, .74f), .22f, .20f, 14, .03f);
    f.paint(DARK);
    f.cyl(V(0, -.56f, .40f), V(0, -.56f, 1.36f), .20f, .16f, 14, .03f);
    f.paint(STEEL, 40);
    for (int i = 0; i < 3; i++) f.ring(V(0, -.56f, 1.42f + i * .14f), V(0, 0, 1), .17f - i * .02f, .03f, 18, 6);
    f.muzzle(V(0, -.56f, 1.34f), V(0, -.56f, 1.86f), .085f, .05f, 12);
    f.paint(V(1, .35f, .18f), 127);
    f.cyl(V(0, -.56f, 1.70f), V(0, -.56f, 1.80f), .05f, .05f, 10, 0);
}
static void stiltHip(Forge& f) { // 2.5 along +z
    f.paint(DARK);
    f.ball(V(0, 0, 0), V(.30f, .30f, .30f), 14, 8);
    f.pipe(V(0, -.10f, .1f), V(0, -.10f, 2.3f), .07f, 8);
    f.paint(BONE);
    f.side({ { .10f, -.10f }, { 1.2f, -.16f }, { 2.36f, -.10f }, { 2.42f, .10f }, { 1.3f, .24f }, { .16f, .18f } }, -.16f, .16f, .05f);
    f.own();
    f.side({ { .40f, .16f }, { 1.3f, .21f }, { 1.9f, .14f }, { 1.7f, .27f }, { .7f, .30f } }, -.20f, .20f, .03f);
    f.paint(STEEL, 40);
    f.cyl(V(-.24f, 0, 2.5f), V(.24f, 0, 2.5f), .19f, .19f, 14, .03f);
}
static void stiltShin(Forge& f) { // 3.3 along +z to the toe
    f.paint(GRAY);
    f.side({ { -.12f, -.12f }, { .9f, -.17f }, { 2.9f, -.06f }, { 2.9f, .06f }, { .9f, .15f }, { -.12f, .12f } }, -.12f, .12f, .04f);
    f.paint(STEEL, 40);
    f.pipe(V(0, .20f, .10f), V(0, .12f, 1.5f), .05f, 8);
    f.own();
    f.side({ { .55f, -.20f }, { 1.6f, -.17f }, { 1.5f, -.09f }, { .5f, -.10f } }, -.15f, .15f, .02f);
    f.paint(DARK);
    f.cyl(V(0, 0, 2.85f), V(0, 0, 3.12f), .10f, .24f, 12, .02f);
    f.cyl(V(0, 0, 3.12f), V(0, 0, 3.30f), .30f, .26f, 12, .04f);
}

// ---- aircraft
static void fan(Forge& f) { // one propeller, 1 m in radius
    f.paint(DARK);
    f.cyl(V(0, -.10f, 0), V(0, .12f, 0), .15f, .09f, 12, .03f);
    f.paint(GRAY);
    for (int i = 0; i < 5; i++) {
        float a = i * 2 * PI / 5;
        f.at(V(0, 0, 0), a, [&] {
            vec3 c[8];
            for (int k = 0; k < 8; k++) {
                float z = k & 4 ? .97f : .10f, w = k & 4 ? .10f : .08f, t = k & 4 ? .03f : .07f;
                float x = (k & 1 ? 1 : -1) * w;
                c[k] = V(x, (k & 2 ? .012f : -.012f) - x * t / w, z);
            }
            f.hexa(c, 0);
        });
    }
}
static void duct(Forge& f, vec3 c, float R, float h) { // a ring round a fan, open above and below
    f.turned(c - V(0, h * .5f, 0), c + V(0, h * .5f, 0), { { R * 1.03f, 0 }, { R * 1.15f, h * .25f }, { R * 1.18f, h * .7f }, { R * 1.10f, h }, { R * 1.04f, h * .96f }, { R * 1.03f, 0 } }, 26);
}
static void shrike(Forge& f) {
    f.own();
    f.side({ { -1.10f, .02f }, { .60f, -.20f }, { 1.45f, -.06f }, { 1.52f, .06f }, { .72f, .34f }, { -.40f, .42f }, { -1.20f, .26f } }, -.36f, .36f, .09f);
    f.paint(GLASS, 80);
    f.side({ { 1.24f, .06f }, { .70f, .39f }, { .06f, .50f }, { -.10f, .36f }, { .60f, .10f } }, -.25f, .25f, .06f);
    f.paint(BONE);
    f.side({ { -2.05f, .16f }, { -1.0f, .06f }, { -.96f, .28f }, { -2.02f, .30f } }, -.13f, .13f, .04f); // tail
    f.both([&](float s) {
        f.own();
        f.at(V(s * .10f, .26f, -1.86f), 0, [&] {
            vec3 c[8];
            for (int k = 0; k < 8; k++) c[k] = V(s * (k & 2 ? .52f : 0) + (k & 1 ? .025f : -.025f), k & 2 ? .52f : 0, (k & 4 ? .22f : -.24f) - (k & 2 ? .14f : 0));
            f.hexa(c, .012f);
        });
        f.paint(GRAY); // arms to the fans
        f.at(V(0, .16f, -.02f), 0, [&] { f.side({ { -.30f, -.05f }, { .34f, -.05f }, { .30f, .06f }, { -.26f, .08f } }, s * .32f, s * .68f, .025f); });
        f.paint(BONE);
        duct(f, V(s * 1.30f, .16f, 0), .60f, .30f);
        f.paint(DARK);
        f.box(V(s * 1.30f, .05f, 0), V(1.18f, .05f, .07f), .012f);
        // guns under the chin
        f.paint(DARK);
        f.box(V(s * .24f, -.22f, .62f), V(.13f, .13f, .50f), .03f);
        f.paint(STEEL, 40);
        f.muzzle(V(s * .24f, -.23f, .84f), V(s * .24f, -.23f, 1.42f), .035f, .018f, 10);
        f.paint(CYAN, 127);
        f.box(V(s * .372f, .10f, -.62f), V(.02f, .06f, .36f), 0);
    });
    f.paint(V(1, .2f, .1f), 127);
    f.cyl(V(0, .30f, -1.98f), V(0, .36f, -1.98f), .03f, .02f, 8, 0);
}
static void pelican(Forge& f) { // fat, with a bill
    f.paint(BONE);
    f.side({ { -1.70f, .20f }, { -.90f, -.30f }, { .90f, -.38f }, { 1.62f, -.14f }, { 1.66f, .08f }, { 1.02f, .58f }, { -.40f, .72f }, { -1.60f, .56f } }, -.62f, .62f, .14f);
    f.own();
    f.side({ { -1.45f, .50f }, { .75f, .62f }, { .40f, .80f }, { -.60f, .86f }, { -1.40f, .70f } }, -.44f, .44f, .06f);
    f.paint(GLASS, 80);
    f.side({ { 1.10f, .18f }, { 1.70f, .06f }, { 1.52f, .26f }, { 1.04f, .60f }, { .80f, .60f } }, -.46f, .46f, .05f);
    f.paint(GRAY);
    f.side({ { -3.0f, .46f }, { -1.5f, .22f }, { -1.5f, .56f }, { -2.96f, .66f } }, -.22f, .22f, .05f);
    f.own();
    f.side({ { -3.05f, .60f }, { -2.45f, .60f }, { -2.80f, 1.42f }, { -3.12f, 1.42f } }, -.05f, .05f, .02f);
    f.box(V(0, .62f, -2.82f), V(1.9f, .07f, .46f), .025f);
    f.paint(DARK); // the bay, with bombs showing
    f.box(V(0, -.36f, .0f), V(.74f, .10f, 1.5f), .03f);
    f.paint(HAZARD);
    for (int i = 0; i < 4; i++) f.capsule(V((i & 1 ? .17f : -.17f), -.42f, -.42f + (i / 2) * .72f), V((i & 1 ? .17f : -.17f), -.42f, -.10f + (i / 2) * .72f), .10f, .07f, 10);
    f.both([&](float s) {
        f.paint(GRAY);
        f.at(V(0, .50f, .0f), 0, [&] { f.side({ { -.52f, -.08f }, { .60f, -.08f }, { .52f, .07f }, { -.44f, .09f } }, s * .55f, s * 1.10f, .03f); });
        f.paint(BONE);
        duct(f, V(s * 1.95f, .50f, 0), .92f, .40f);
        f.paint(DARK);
        f.box(V(s * 1.95f, .36f, 0), V(1.8f, .07f, .09f), .015f);
        f.box(V(s * 1.95f, .36f, 0), V(.09f, .07f, 1.8f), .015f);
        f.paint(s > 0 ? V(.2f, 1, .3f) : V(1, .2f, .15f), 127);
        f.box(V(s * 3.03f, .55f, 0), V(.05f, .06f, .14f), .01f);
    });
}

// ---- buildings. Their floor is at 0 and a foundation goes 2.5 m down, for slopes
static void pad(Forge& f, float r, int n, float turn = 0) {
    f.paint(V(.30f, .30f, .31f));
    Xf old = f.m;
    f.at(V(0, 0, 0), turn, [&] { f.lathe({ { r * .96f, -2.5f }, { r, -.0f }, { r, .20f }, { r - .16f, .32f }, { 0, .32f } }, n); });
    f.m = old;
}
static void windows(Forge& f, vec3 a, vec3 b, int n, float w, float h, vec3 out, vec3 glow) {
    vec3 s = norm(b - a), u = V(0, 1, 0);
    for (int i = 0; i < n; i++) {
        vec3 c = mix(a, b, (i + .5f) / n);
        f.paint(DARK);
        f.quad(c - s * (w * .5f + .07f) - u * (h * .5f + .07f) + out * .02f, c + s * (w * .5f + .07f) - u * (h * .5f + .07f) + out * .02f, c + s * (w * .5f + .07f) + u * (h * .5f + .07f) + out * .02f, c - s * (w * .5f + .07f) + u * (h * .5f + .07f) + out * .02f, out);
        f.paint(glow, 127);
        f.quad(c - s * (w * .5f) - u * (h * .5f) + out * .04f, c + s * (w * .5f) - u * (h * .5f) + out * .04f, c + s * (w * .5f) + u * (h * .5f) + out * .04f, c - s * (w * .5f) + u * (h * .5f) + out * .04f, out);
    }
}
static void gate(Forge& f, vec3 c, float w, float h, float yaw) { // a roller door with a striped frame, facing out
    f.at(c, yaw, [&] {
        f.paint(DARK);
        f.box(V(0, h * .5f, 0), V(w + .5f, h + .3f, .30f), .05f);
        f.paint(GRAY);
        for (int i = 0; i < 6; i++) f.box(V(0, h * (i + .5f) / 6, .14f), V(w, h / 6 * .84f, .10f), .02f);
        f.paint(HAZARD);
        f.both([&](float s) { f.box(V(s * (w * .5f + .14f), h * .5f, .17f), V(.16f, h, .10f), .02f); });
        f.paint(WARM, 127);
        f.box(V(0, h + .05f, .19f), V(w * .5f, .08f, .06f), .01f);
    });
}
static void hall(Forge& f) {
    pad(f, 6.6f, 8, PI / 8);
    f.paint(BONE); // eight-sided keep
    f.at(V(0, .3f, 0), PI / 8, [&] {
        f.lathe({ { 5.3f, 0 }, { 5.3f, .5f }, { 4.7f, .9f }, { 4.45f, 3.0f }, { 4.7f, 3.25f }, { 4.7f, 3.6f }, { 4.1f, 3.9f }, { 0, 3.9f } }, 8);
        f.own();
        f.lathe({ { 4.52f, 2.2f }, { 4.66f, 2.25f }, { 4.62f, 2.75f }, { 4.46f, 2.8f } }, 8);
        f.paint(GRAY);
        f.lathe({ { 2.9f, 3.9f }, { 2.7f, 5.5f }, { 3.0f, 5.75f }, { 3.0f, 6.1f }, { 2.5f, 6.4f }, { 0, 6.4f } }, 8);
    });
    for (int i = 0; i < 8; i++) { // buttresses on the corners
        float a = (i + .5f) * PI / 4;
        f.at(V(sinf(a) * 4.75f, .3f, cosf(a) * 4.75f), a, [&] {
            f.own();
            f.side({ { -.35f, 0 }, { .95f, 0 }, { .75f, .8f }, { .28f, 3.5f }, { -.35f, 3.9f } }, -.32f, .32f, .07f);
            f.paint(DARK);
            f.box(V(0, 3.75f, .05f), V(.44f, .24f, .70f), .05f);
        });
    }
    for (int i = 0; i < 4; i++) {
        float a = i * PI / 2;
        gate(f, V(sinf(a) * 4.62f, .3f, cosf(a) * 4.62f), 2.0f, 1.7f, a);
        float b = a + PI / 4;
        vec3 o = V(sinf(b), 0, cosf(b)), s = V(cosf(b), 0, -sinf(b)), c = o * 4.28f + V(0, 2.0f, 0);
        windows(f, c - s * 1.2f, c + s * 1.2f, 3, .5f, .42f, norm(o + V(0, .12f, 0)), WARM);
        c = V(sinf(a), 0, cosf(a)) * 2.66f + V(0, 5.0f, 0), s = V(cosf(a), 0, -sinf(a));
        windows(f, c - s * .9f, c + s * .9f, 2, .55f, .5f, V(sinf(a), .1f, cosf(a)), CYAN);
    }
    f.paint(DARK);
    f.cyl(V(0, 6.7f, 0), V(0, 7.4f, 0), .5f, .4f, 14, .05f); // the dish turns on this
    f.paint(BONE); // silos on the shoulders
    for (int i = 0; i < 2; i++) {
        float a = PI / 4 + i * PI, x = sinf(a) * 3.45f, z = cosf(a) * 3.45f;
        f.capsule(V(x, 4.0f, z), V(x, 5.2f, z), .62f, .62f, 14);
        f.paint(HAZARD);
        f.ring(V(x, 4.75f, z), V(0, 1, 0), .63f, .06f, 18, 6);
        f.paint(BONE);
    }
    f.paint(DARK);
    f.path({ V(-2.6f, 4.2f, 2.3f), V(-2.6f, 5.0f, 2.3f), V(-1.6f, 5.0f, 1.4f) }, .14f, 8);
    f.path({ V(2.6f, 4.2f, -2.3f), V(2.6f, 5.0f, -2.3f), V(1.6f, 5.0f, -1.4f) }, .14f, 8);
}
static void dish(Forge& f) {
    f.paint(GRAY);
    f.cyl(V(0, 0, 0), V(0, .5f, 0), .30f, .22f, 12, .04f);
    f.both([&](float s) { f.box(V(s * .22f, .74f, -.16f), V(.10f, .80f, .26f), .03f); });
    f.paint(DARK);
    f.cyl(V(-.30f, 1.02f, -.16f), V(.30f, 1.02f, -.16f), .10f, .10f, 12, .02f);
    f.cyl(V(0, 1.02f, -.20f), V(0, 1.14f, .22f), .15f, .24f, 12, .02f);
    f.at(V(0, 1.18f, .34f), 0, [&] { // clear of its brackets, or they show through the bowl
        f.paint(BONE);
        f.turned(V(0, 0, -.12f), V(0, 0, 1), { { 0, 0 }, { .6f, .10f }, { 1.15f, .36f }, { 1.5f, .70f }, { 1.54f, .70f }, { 1.18f, .30f }, { .6f, .02f }, { 0, -.08f } }, 28);
        f.paint(DARK);
        for (int i = 0; i < 3; i++) {
            float a = i * 2 * PI / 3;
            f.pipe(V(cosf(a) * 1.2f, sinf(a) * 1.2f, .30f), V(0, 0, 1.25f), .03f, 5);
        }
        f.paint(V(1, .25f, .15f), 127);
        f.ball(V(0, 0, 1.27f), V(.09f, .09f, .09f), 10, 6);
    }, .45f);
}
static void farm(Forge& f) { // a barn, a silo and a windmill beside the field. The field is at -z and x, see scene.h
    f.paint(SOIL);
    f.lathe({ { 5.2f, -2.5f }, { 5.4f, -.0f }, { 5.3f, .12f }, { 0, .14f } }, 28);
    f.paint(V(.15f, .10f, .07f)); // furrows
    for (int i = 0; i < 9; i++) {
        float x = -4.4f + i * .85f, hz = sqrtf(tmax(0.0f, 4.9f * 4.9f - x * x)), z1 = x > .3f ? 0.1f : hz;
        if (x > 3.0f) z1 = -.6f;
        f.box(V(x, .16f, (-hz + z1) * .5f), V(.34f, .16f, hz + z1), .06f);
    }
    f.paint(V(.44f, .36f, .27f)); // fence
    for (int i = 0; i < 22; i++) {
        float a = i * 2 * PI / 22, b = (i + 1) * 2 * PI / 22;
        if (i > 2 && i < 5) continue; // the way in
        vec3 p = V(cosf(a) * 5.1f, 0, sinf(a) * 5.1f), q = V(cosf(b) * 5.1f, 0, sinf(b) * 5.1f);
        f.box(p + V(0, .40f, 0), V(.12f, .80f, .12f), .02f);
        if (i == 2) continue;
        f.pipe(p + V(0, .36f, 0), q + V(0, .36f, 0), .035f, 5);
        f.pipe(p + V(0, .66f, 0), q + V(0, .66f, 0), .035f, 5);
    }
    f.box(V(cosf(5 * 2 * PI / 22) * 5.1f, .40f, sinf(5 * 2 * PI / 22) * 5.1f), V(.12f, .80f, .12f), .02f);
    f.at(V(2.1f, .12f, 2.0f), PI / 4, [&] { // barn with a bent roof
        f.paint(BONE);
        f.at(V(0, 0, 0), 0, [&] { f.box(V(0, .75f, 0), V(2.0f, 1.5f, 2.6f), .05f); });
        f.at(V(0, 1.45f, 0), PI / 2, [&] {
            f.paint(BONE);
            f.side({ { -.98f, 0 }, { .98f, 0 }, { .72f, .70f }, { 0, 1.06f }, { -.72f, .70f } }, -1.28f, 1.28f, .02f);
            f.own();
            f.side({ { 1.16f, -.12f }, { 1.20f, -.02f }, { .80f, .80f }, { .70f, .72f } }, -1.48f, 1.48f, .02f);
            f.side({ { -1.16f, -.12f }, { -1.20f, -.02f }, { -.80f, .80f }, { -.70f, .72f } }, -1.48f, 1.48f, .02f);
            f.side({ { .82f, .74f }, { .78f, .82f }, { 0, 1.20f }, { 0, 1.09f } }, -1.48f, 1.48f, .02f);
            f.side({ { -.82f, .74f }, { -.78f, .82f }, { 0, 1.20f }, { 0, 1.09f } }, -1.48f, 1.48f, .02f);
        });
        f.paint(DARK);
        f.box(V(0, .62f, 1.29f), V(1.1f, 1.24f, .08f), .02f);
        f.paint(BONE);
        f.box(V(0, .62f, 1.345f), V(.06f, 1.2f, .04f), 0);
        f.both([&](float s) { f.box(V(s * .27f, .62f, 1.345f), V(.44f, .06f, .04f), 0); });
        f.paint(WARM, 127);
        f.box(V(0, 1.85f, 1.29f), V(.34f, .34f, .06f), .02f);
    });
    f.paint(STEEL, 40); // silo
    f.cyl(V(3.75f, .1f, .35f), V(3.75f, 3.0f, .35f), .68f, .68f, 20, .02f);
    f.paint(GRAY);
    for (int i = 0; i < 5; i++) f.ring(V(3.75f, .55f + i * .55f, .35f), V(0, 1, 0), .685f, .028f, 22, 5);
    f.own();
    f.ball(V(3.75f, 3.0f, .35f), V(.72f, .55f, .72f), 20, 6, 0);
    f.paint(GRAY); // the mill's tower
    for (int i = 0; i < 4; i++) {
        float a = PI / 4 + i * PI / 2;
        f.pipe(V(.15f + cosf(a) * .55f, .1f, 4.1f + sinf(a) * .55f), V(.15f + cosf(a) * .12f, 3.6f, 4.1f + sinf(a) * .12f), .05f, 6);
        for (int k = 0; k < 3; k++) {
            float y = .5f + k * 1.0f, q = .52f - k * .125f, b = a + PI / 2;
            f.pipe(V(.15f + cosf(a) * q, y, 4.1f + sinf(a) * q), V(.15f + cosf(b) * q, y, 4.1f + sinf(b) * q), .03f, 5);
        }
    }
    f.paint(DARK);
    f.box(V(.15f, 3.68f, 4.05f), V(.26f, .24f, .60f), .04f);
}
static void wheat(Forge& f) { // one patch, about 1 m, grows by being stretched
    u32 r = 9;
    for (int i = 0; i < 34; i++) {
        float x = (rnd01(r) - .5f) * .62f, z = (rnd01(r) - .5f) * 1.0f, h = .85f + rnd01(r) * .3f, a = rnd01(r) * 6.28f, lean = .07f;
        vec3 b = V(x, 0, z), t = V(x + cosf(a) * lean, h * .78f, z + sinf(a) * lean), e = V(x + cosf(a) * lean * 2, h, z + sinf(a) * lean * 2), s = V(-sinf(a), 0, cosf(a));
        f.paint(V(.62f, .60f, .30f));
        f.team = true;
        f.tri(b - s * .014f, b + s * .014f, t, V(0, 1, .3f));
        f.paint(V(1, .92f, .62f));
        f.team = true;
        f.quad(t - s * .032f, t + s * .032f, e + s * .012f, e - s * .012f, V(0, 1, .3f));
        f.quad(t - V(cosf(a), 0, sinf(a)) * .032f, t + V(cosf(a), 0, sinf(a)) * .032f, e + s * .012f, e - s * .012f, V(0, 1, .3f));
    }
}
static void sails(Forge& f) { // turns round z
    f.paint(DARK);
    f.cyl(V(0, 0, 0), V(0, 0, .26f), .12f, .08f, 10, .02f);
    f.own();
    for (int i = 0; i < 10; i++) {
        float a = i * 2 * PI / 10, c = cosf(a), s = sinf(a);
        vec3 d = V(c, s, 0), t = V(-s, c, 0), z = V(0, 0, .10f);
        vec3 q[8];
        for (int k = 0; k < 8; k++) {
            float l = k & 2 ? 1.05f : .22f, w = k & 2 ? .20f : .07f;
            q[k] = d * l + (t + z) * ((k & 1 ? 1 : -1) * w) + V(0, 0, .16f + (k & 4 ? .012f : -.012f));
        }
        f.hexa(q, 0);
    }
    f.paint(GRAY);
    f.ring(V(0, 0, .16f), V(0, 0, 1), .80f, .02f, 30, 5);
}
static void refinery(Forge& f) { // stands over the vent
    pad(f, 3.9f, 12);
    f.paint(BONE);
    f.lathe({ { 2.5f, .3f }, { 2.6f, .5f }, { 2.5f, 1.3f }, { 1.9f, 1.8f }, { 1.5f, 2.0f }, { 1.4f, 3.0f }, { 1.55f, 3.1f }, { 1.55f, 3.3f }, { 1.1f, 3.4f } }, 20);
    f.paint(FLUX, 127);
    f.cyl(V(0, 3.0f, 0), V(0, 3.3f, 0), 1.12f, 1.12f, 20, 0);
    f.own();
    f.lathe({ { 2.56f, .72f }, { 2.70f, .76f }, { 2.68f, 1.12f }, { 2.52f, 1.16f } }, 20);
    for (int i = 0; i < 3; i++) { // tanks with pipes to the middle
        float a = PI / 6 + i * 2 * PI / 3, x = cosf(a) * 2.95f, z = sinf(a) * 2.95f;
        f.paint(GRAY);
        f.capsule(V(x, .75f, z), V(x, 2.2f, z), .62f, .62f, 16);
        f.paint(HAZARD);
        f.ring(V(x, 1.5f, z), V(0, 1, 0), .63f, .05f, 20, 6);
        f.paint(DARK);
        f.path({ V(x, 2.7f, z), V(x, 3.05f, z), V(cosf(a) * 1.4f, 3.05f, sinf(a) * 1.4f) }, .12f, 8);
        f.path({ V(x * 1.0f, .6f, z), V(cosf(a) * 2.2f, .6f, sinf(a) * 2.2f) }, .14f, 8);
        f.paint(FLUX, 127);
        f.at(V(x, 0, z), PI / 2 - a, [&] { f.box(V(0, 1.45f, .62f), V(.10f, .8f, .04f), .01f); });
    }
    for (int i = 0; i < 3; i++) gate(f, V(cosf(PI / 2 + i * 2 * PI / 3) * 2.66f, .3f, sinf(PI / 2 + i * 2 * PI / 3) * 2.66f), .9f, 1.0f, -i * 2 * PI / 3);
}
static void pump(Forge& f) { // goes up and down in the refinery's throat
    f.paint(DARK);
    f.cyl(V(0, -.8f, 0), V(0, .6f, 0), .34f, .34f, 14, .03f);
    f.own();
    f.lathe({ { 0, .5f }, { .8f, .5f }, { .95f, .62f }, { .95f, .84f }, { .6f, 1.0f }, { 0, 1.0f } }, 18);
}
static void barracks(Forge& f) {
    pad(f, 5.3f, 8, PI / 8);
    // a long vaulted hall with a lower wing on either side
    f.paint(BONE);
    f.at(V(0, .3f, 0), PI / 2, [&] { f.side({ { -1.75f, 0 }, { 1.75f, 0 }, { 1.75f, 1.7f }, { 1.30f, 2.6f }, { .50f, 3.05f }, { -.50f, 3.05f }, { -1.30f, 2.6f }, { -1.75f, 1.7f } }, -3.8f, 3.8f, .08f); });
    f.own(); // ribs
    f.at(V(0, .3f, 0), PI / 2, [&] {
        for (int i = 0; i < 4; i++) {
            float x = -3.5f + i * 2.33f;
            f.side({ { -1.95f, 0 }, { 1.95f, 0 }, { 1.95f, 1.75f }, { 1.45f, 2.75f }, { .55f, 3.25f }, { -.55f, 3.25f }, { -1.45f, 2.75f }, { -1.95f, 1.75f } }, x - .22f, x + .22f, .05f);
        }
    });
    f.both([&](float s) {
        f.paint(GRAY);
        f.taper(V(s * 2.95f, 1.15f, -.5f), V(2.0f, 1.7f, 4.6f), .86f, .95f, 0, .08f);
        f.paint(DARK);
        f.box(V(s * 2.95f, 2.06f, -1.6f), V(1.1f, .28f, 1.1f), .05f);
        f.cyl(V(s * 2.95f, 2.0f, .6f), V(s * 2.95f, 2.3f, .6f), .45f, .45f, 14, .05f);
        windows(f, V(s * 3.90f, 1.25f, -2.4f), V(s * 3.90f, 1.25f, 1.4f), 4, .55f, .45f, V(s, .1f, 0), WARM);
        f.paint(HAZARD); // sandbag wall by the door
        f.paint(V(.50f, .44f, .32f));
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < 4 - k; i++) f.ball(V(s * (1.75f + i * .46f + k * .23f), .48f + k * .24f, 4.35f - i * .12f), V(.27f, .15f, .19f), 8, 6);
    });
    gate(f, V(0, .3f, 3.86f), 1.8f, 1.8f, 0);
    f.at(V(0, 0, 0), PI, [&] { gate(f, V(0, .3f, 3.86f), 1.4f, 1.3f, 0); });
    f.paint(DARK); // mast with a banner
    f.pipe(V(1.55f, 3.0f, -3.2f), V(1.55f, 6.2f, -3.2f), .06f, 8);
    f.own();
    f.box(V(1.55f, 5.45f, -3.78f), V(.04f, 1.2f, 1.05f), .01f);
    f.paint(BONE);
    for (int i = 0; i < 2; i++) { // two chevrons
        const float y = 5.18f + i * .30f;
        f.side({ { -4.12f, y }, { -3.78f, y + .24f }, { -3.78f, y + .40f }, { -4.12f, y + .16f } }, 1.52f, 1.58f, .005f);
        f.side({ { -3.44f, y }, { -3.78f, y + .24f }, { -3.78f, y + .40f }, { -3.44f, y + .16f } }, 1.52f, 1.58f, .005f);
    }
    f.paint(CYAN, 127);
    f.box(V(0, 2.75f, 4.12f), V(.9f, .12f, .06f), .02f);
}
static void factory(Forge& f) {
    pad(f, 6.3f, 8, PI / 8);
    f.paint(BONE);
    f.box(V(0, 1.85f, -.7f), V(7.4f, 3.1f, 6.4f), .10f);
    f.paint(DARK);
    f.box(V(0, .55f, -.7f), V(7.7f, .5f, 6.7f), .08f);
    f.at(V(0, 3.38f, -.7f), 0, [&] { // saw-tooth roof with lit windows
        for (int i = 0; i < 3; i++) {
            float z = -3.1f + i * 2.12f;
            f.own();
            f.side({ { z, 0 }, { z + 2.06f, 0 }, { z + 2.06f, .22f }, { z + .25f, 1.35f }, { z, 1.35f } }, -3.6f, 3.6f, .05f);
            windows(f, V(3.2f, .68f, z), V(-3.2f, .68f, z), 6, .85f, .75f, V(0, 0, -1), WARM);
        }
    });
    gate(f, V(-1.15f, .3f, 2.56f), 3.4f, 2.5f, 0);
    f.paint(GRAY); // office beside the gate
    f.box(V(2.55f, 1.15f, 3.1f), V(2.0f, 1.8f, 1.6f), .07f);
    f.own();
    f.box(V(2.55f, 2.12f, 3.1f), V(2.2f, .18f, 1.8f), .05f);
    windows(f, V(1.75f, 1.35f, 3.90f), V(3.35f, 1.35f, 3.90f), 2, .55f, .5f, V(0, 0, 1), WARM);
    f.paint(GRAY); // stacks
    for (int i = 0; i < 2; i++) {
        float x = 4.45f, z = -3.0f + i * 1.7f;
        f.lathe({}, 3);
        f.at(V(x, 0, z), 0, [&] { f.lathe({ { .72f, .3f }, { .62f, 1.2f }, { .44f, 5.4f }, { .54f, 5.55f }, { .54f, 5.85f }, { .38f, 5.85f }, { .36f, 5.2f }, { 0, 5.2f } }, 16); });
    }
    f.paint(HAZARD);
    for (int i = 0; i < 2; i++) f.ring(V(4.45f, 4.8f, -3.0f + i * 1.7f), V(0, 1, 0), .475f, .07f, 20, 6);
    f.paint(DARK);
    f.both([&](float s) { f.path({ V(s * 3.7f, 1.0f, -2.6f), V(s * 4.1f, 1.0f, -2.6f), V(s * 4.1f, 2.7f, -2.6f), V(s * 3.7f, 2.7f, -2.6f) }, .13f, 8); });
    f.paint(STEEL, 40); // the rail for the crane
    f.box(V(-4.35f, 3.3f, .3f), V(.22f, .22f, 7.6f), .03f);
    f.paint(GRAY);
    for (int i = 0; i < 3; i++) f.box(V(-4.35f, 1.75f, -2.9f + i * 3.2f), V(.26f, 3.0f, .26f), .04f);
}
static void crane(Forge& f) { // runs along the factory's rail
    f.paint(HAZARD);
    f.box(V(0, .22f, 0), V(.50f, .30f, .8f), .05f);
    f.side({ { -.18f, .30f }, { .18f, .30f }, { .12f, 1.1f }, { -.12f, 1.1f } }, -.18f, .18f, .03f);
    f.box(V(.30f, 1.15f, 0), V(1.9f, .18f, .22f), .03f);
    f.paint(DARK);
    f.box(V(-.72f, 1.10f, 0), V(.4f, .42f, .5f), .05f);
    f.pipe(V(-.45f, 1.1f, 0), V(-.45f, .5f, 0), .02f, 5);
    f.pipe(V(1.12f, 1.1f, 0), V(1.12f, .45f, 0), .02f, 5);
    f.box(V(1.12f, .36f, 0), V(.22f, .20f, .22f), .04f);
}
static void airfield(Forge& f) {
    pad(f, 6.1f, 24);
    f.paint(V(.19f, .20f, .22f)); // landing deck, toward the front
    f.at(V(0, .30f, 1.1f), 0, [&] { f.lathe({ { 4.4f, 0 }, { 4.4f, .28f }, { 4.25f, .36f }, { 0, .36f } }, 32); });
    f.own();
    f.at(V(0, .665f, 1.1f), 0, [&] { f.lathe({ { 3.9f, 0 }, { 3.5f, 0 } }, 32); });
    f.paint(BONE);
    f.box(V(-.75f, .675f, 1.1f), V(.42f, .02f, 2.6f), 0);
    f.box(V(.75f, .675f, 1.1f), V(.42f, .02f, 2.6f), 0);
    f.box(V(0, .675f, 1.1f), V(1.1f, .02f, .42f), 0);
    f.paint(CYAN, 127);
    for (int i = 0; i < 16; i++) {
        float a = i * 2 * PI / 16;
        f.cyl(V(cosf(a) * 4.12f, .62f, 1.1f + sinf(a) * 4.12f), V(cosf(a) * 4.12f, .74f, 1.1f + sinf(a) * 4.12f), .07f, .05f, 8, 0);
    }
    f.paint(BONE); // tower
    f.at(V(-2.9f, .3f, -3.4f), 0, [&] {
        f.lathe({ { 1.25f, 0 }, { 1.15f, .4f }, { .72f, 1.2f }, { .66f, 4.3f }, { 1.05f, 4.8f }, { 0, 4.8f } }, 16);
        f.paint(GLASS, 80);
        f.lathe({ { 1.05f, 4.8f }, { 1.32f, 5.65f }, { 0, 5.65f } }, 10);
        f.own();
        f.lathe({ { 1.55f, 5.62f }, { 1.55f, 5.80f }, { 1.2f, 6.0f }, { 0, 6.05f } }, 10);
        f.paint(DARK);
        for (int i = 0; i < 10; i++) {
            float a = i * 2 * PI / 10;
            f.pipe(V(cosf(a) * 1.06f, 4.8f, sinf(a) * 1.06f), V(cosf(a) * 1.33f, 5.65f, sinf(a) * 1.33f), .035f, 5);
        }
        f.pipe(V(0, 6.0f, 0), V(0, 7.2f, 0), .035f, 5);
        f.paint(V(1, .2f, .12f), 127);
        f.ball(V(0, 7.22f, 0), V(.08f, .08f, .08f), 8, 6);
    });
    f.at(V(2.0f, .66f, -3.35f), 0, [&] { // hangar, level with the deck
        f.paint(GRAY);
        f.box(V(0, -.18f, 0), V(3.7f, .38f, 2.9f), .03f);
        f.at(V(0, 0, 0), PI / 2, [&] { f.side({ { -1.7f, 0 }, { 1.7f, 0 }, { 1.65f, .9f }, { 1.2f, 1.8f }, { .5f, 2.25f }, { -.5f, 2.25f }, { -1.2f, 1.8f }, { -1.65f, .9f } }, -1.3f, 1.3f, .06f); });
        f.own();
        f.at(V(0, 0, 0), PI / 2, [&] { f.side({ { -1.85f, 0 }, { 1.85f, 0 }, { 1.80f, 1.0f }, { 1.3f, 1.95f }, { .55f, 2.42f }, { -.55f, 2.42f }, { -1.3f, 1.95f }, { -1.80f, 1.0f } }, -1.55f, -1.15f, .05f); });
        gate(f, V(0, 0, 1.60f), 1.9f, 1.4f, 0);
    });
    f.paint(HAZARD);
    f.both([&](float s) { f.capsule(V(s * 5.0f, .8f, -1.6f), V(s * 5.0f, .8f, -.2f), .36f, .36f, 12); });
}
static void lab(Forge& f) {
    pad(f, 4.9f, 6);
    f.paint(BONE);
    f.lathe({ { 3.7f, .3f }, { 3.8f, .5f }, { 3.6f, 1.6f }, { 3.75f, 1.75f }, { 3.75f, 2.0f }, { 3.1f, 2.3f }, { 0, 2.3f } }, 24);
    f.own();
    f.lathe({ { 3.72f, .72f }, { 3.84f, .76f }, { 3.80f, 1.0f }, { 3.68f, 1.04f } }, 24);
    for (int i = 0; i < 12; i++) {
        float a = i * 2 * PI / 12;
        vec3 o = V(sinf(a), 0, cosf(a)), s = V(cosf(a), 0, -sinf(a)), c = o * 3.66f + V(0, 1.36f, 0);
        if (i) windows(f, c - s * .4f, c + s * .4f, 1, .7f, .34f, o, CYAN);
    }
    f.paint(GLASS, 80); // dome
    f.ball(V(0, 2.3f, 0), V(2.3f, 2.2f, 2.3f), 24, 7, 0);
    f.paint(GRAY);
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3;
        vec3 was = V(cosf(a) * 2.34f, 2.3f, sinf(a) * 2.34f);
        for (int k = 1; k <= 7; k++) {
            float b = k * PI / 2 / 7;
            vec3 p = V(cosf(a) * cosf(b) * 2.34f, 2.3f + sinf(b) * 2.24f, sinf(a) * cosf(b) * 2.34f);
            f.pipe(was, p, .055f, 6);
            was = p;
        }
    }
    f.ring(V(0, 2.36f, 0), V(0, 1, 0), 2.36f, .12f, 32, 8);
    f.paint(V(.75f, .5f, 1), 127);
    f.ball(V(0, 4.75f, 0), V(.26f, .26f, .26f), 12, 8);
    f.paint(DARK);
    f.cyl(V(0, 4.45f, 0), V(0, 4.6f, 0), .30f, .22f, 12, .03f);
    for (int i = 0; i < 3; i++) { // capacitors
        float a = PI / 6 + i * 2 * PI / 3, x = cosf(a) * 4.0f, z = sinf(a) * 4.0f;
        f.paint(GRAY);
        f.cyl(V(x, .3f, z), V(x, 1.6f, z), .34f, .28f, 14, .04f);
        f.paint(STEEL, 40);
        for (int k = 0; k < 4; k++) f.ring(V(x, 1.7f + k * .17f, z), V(0, 1, 0), .24f - k * .03f, .06f, 14, 6);
        f.paint(V(.75f, .5f, 1), 127);
        f.ball(V(x, 2.45f, z), V(.15f, .15f, .15f), 10, 6);
    }
    gate(f, V(0, .3f, 3.80f), 1.3f, 1.1f, 0);
}
static void labRing(Forge& f) { // turns round the dome, tilted
    f.paint(STEEL, 40);
    f.ring(V(0, 0, 0), V(0, 1, 0), 3.0f, .09f, 48, 8);
    f.paint(V(.75f, .5f, 1), 127);
    for (int i = 0; i < 3; i++) {
        float a = i * 2 * PI / 3;
        f.ball(V(cosf(a) * 3.0f, 0, sinf(a) * 3.0f), V(.2f, .2f, .2f), 10, 8);
    }
}
static void turret(Forge& f) {
    pad(f, 2.2f, 8, PI / 8);
    f.paint(BONE);
    f.at(V(0, 0, 0), PI / 8, [&] { f.lathe({ { 1.7f, .3f }, { 1.6f, .7f }, { 1.05f, 1.2f }, { .95f, 2.4f }, { 1.2f, 2.7f }, { 1.2f, 2.9f }, { 0, 2.9f } }, 8); });
    f.own();
    for (int i = 0; i < 4; i++) f.at(V(0, 0, 0), i * PI / 2, [&] { f.side({ { .85f, .30f }, { 1.85f, .30f }, { 1.75f, .55f }, { 1.12f, 1.3f }, { 1.02f, 2.3f }, { .85f, 2.3f } }, -.22f, .22f, .05f); });
    f.paint(DARK);
    f.cyl(V(0, 2.88f, 0), V(0, 3.05f, 0), .8f, .72f, 18, .03f);
}
static void turretGun(Forge& f) {
    f.paint(DARK);
    f.cyl(V(0, 0, 0), V(0, .2f, 0), .55f, .50f, 16, .03f);
    f.own();
    f.side({ { -.85f, .18f }, { .55f, .18f }, { .85f, .40f }, { .55f, .82f }, { -.60f, .92f }, { -.95f, .60f } }, -.42f, .42f, .09f);
    f.paint(GRAY);
    f.both([&](float s) {
        f.side({ { -.55f, .26f }, { .50f, .26f }, { .60f, .50f }, { .40f, .74f }, { -.45f, .74f } }, s * .42f, s * .68f, .05f);
        f.paint(STEEL, 40);
        f.muzzle(V(s * .55f, .50f, .45f), V(s * .55f, .50f, 1.75f), .085f, .045f, 12);
        f.paint(DARK);
        f.cyl(V(s * .55f, .50f, .55f), V(s * .55f, .50f, .95f), .125f, .115f, 12, .02f);
        f.paint(GRAY);
    });
    f.paint(CYAN, 127);
    f.box(V(0, .56f, .76f), V(.36f, .08f, .06f), .01f);
}

// ---- the rest
static void ore(Forge& f, u32 seed) { // a heap of copper-colored crystal, growing out of rubble
    u32 r = seed * 7919 + 13;
    f.paint(V(.23f, .19f, .17f));
    for (int i = 0; i < 9; i++) {
        float a = rnd01(r) * 6.28f, d = .5f + rnd01(r) * .8f, s = .35f + rnd01(r) * .35f;
        f.at(V(cosf(a) * d, .02f, sinf(a) * d), rnd01(r) * 6, [&] { f.taper(V(0, 0, 0), V(s * 1.5f, s, s * 1.2f), .6f, .6f, .05f, s * .2f); }, rnd01(r) * .5f);
    }
    for (int i = 0; i < 8; i++) {
        float a = i * 2.4f + rnd01(r), d = i ? .25f + rnd01(r) * .55f : 0, h = i ? .7f + rnd01(r) * .9f : 2.0f, w = h * .16f + .07f;
        vec3 b = V(cosf(a) * d, -.1f, sinf(a) * d), up = norm(V(cosf(a) * d * .8f, 1, sinf(a) * d * .8f));
        f.paint(mix(V(.72f, .17f, .03f), V(.95f, .36f, .07f), rnd01(r)), 40);
        Xf old = f.m;
        f.m = mul(f.m, Forge::along(b, b + up));
        const int n = 6;
        vec3 tip = V((rnd01(r) - .5f) * w, h, (rnd01(r) - .5f) * w);
        for (int k = 0; k < n; k++) {
            float p = k * 2 * PI / n, q = (k + 1) * 2 * PI / n;
            vec3 A = V(cosf(p) * w * .8f, 0, sinf(p) * w * .8f), B = V(cosf(q) * w * .8f, 0, sinf(q) * w * .8f), C = V(cosf(p) * w, h * .72f, sinf(p) * w), D = V(cosf(q) * w, h * .72f, sinf(q) * w);
            f.quad(A, B, D, C, A + B);
            f.tri(C, D, tip, C + D);
        }
        f.m = old;
    }
}
static void vent(Forge& f) {
    u32 r = 5;
    f.paint(V(.22f, .20f, .21f));
    for (int ring = 0; ring < 3; ring++)
        for (int i = 0; i < 13; i++) {
            float a = (i + ring * .5f) * 2 * PI / 13, d = 2.7f - ring * .62f, s = .75f - ring * .1f;
            f.at(V(cosf(a) * d, ring * .28f - .05f, sinf(a) * d), PI / 2 - a, [&] { f.taper(V(0, 0, 0), V(s * 1.6f, s * (.8f + rnd01(r) * .7f), s * 1.3f), .6f, .5f, -.15f, .10f); });
        }
    f.paint(FLUX, 127);
    f.lathe({ { 1.15f, .30f }, { .9f, .42f }, { 0, .46f } }, 16);
    f.paint(V(.35f, .55f, .42f), 40);
    for (int i = 0; i < 7; i++) {
        float a = i * .9f, d = 1.9f + rnd01(r) * .6f;
        f.cyl(V(cosf(a) * d, .2f, sinf(a) * d), V(cosf(a) * d * 1.12f, .9f + rnd01(r) * .5f, sinf(a) * d * 1.12f), .13f, .01f, 5, 0);
    }
}
static void drone(Forge& f) { // how the others see a commander
    f.own();
    f.ball(V(0, 0, 0), V(.62f, .42f, .62f), 24, 8, .12f, PI / 2);
    f.paint(BONE);
    f.ball(V(0, -.04f, 0), V(.62f, .40f, .62f), 24, 8, -PI / 2, -.10f);
    f.paint(DARK);
    f.ring(V(0, .01f, 0), V(0, 1, 0), .60f, .06f, 32, 8);
    f.paint(GLASS, 80);
    f.cyl(V(0, -.02f, .48f), V(0, -.02f, .68f), .24f, .20f, 18, .03f);
    f.paint(CYAN, 127);
    f.cyl(V(0, -.02f, .66f), V(0, -.02f, .70f), .10f, .08f, 14, 0);
    for (int i = 0; i < 3; i++) {
        float a = PI / 3 + i * 2 * PI / 3; // one behind, two beside, none in front of the lens
        f.paint(GRAY);
        f.at(V(0, 0, 0), a, [&] { f.side({ { .55f, -.05f }, { 1.05f, .06f }, { 1.10f, .14f }, { .55f, .08f } }, -.06f, .06f, .02f); });
        f.paint(DARK);
        f.cyl(V(sinf(a) * 1.08f, -.10f, cosf(a) * 1.08f), V(sinf(a) * 1.08f, .22f, cosf(a) * 1.08f), .16f, .13f, 12, .03f);
        f.paint(CYAN, 127);
        f.cyl(V(sinf(a) * 1.08f, -.13f, cosf(a) * 1.08f), V(sinf(a) * 1.08f, -.09f, cosf(a) * 1.08f), .10f, .12f, 12, 0);
    }
    f.paint(DARK);
    f.pipe(V(.15f, .38f, -.2f), V(.15f, .85f, -.3f), .012f, 5);
}
static void scaffold(Forge& f) { // 1 m wide and high, stretched to fit
    f.paint(HAZARD);
    const int n = 10;
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n;
        vec3 p = V(cosf(a), 0, sinf(a)), q = V(cosf(b), 0, sinf(b));
        f.pipe(p, p + V(0, 1, 0), .012f, 5);
        for (int k = 1; k <= 3; k++) f.pipe(p + V(0, k / 3.0f, 0), q + V(0, k / 3.0f, 0), .009f, 4);
        f.pipe(p + V(0, (i & 1) / 3.0f, 0), q + V(0, (i & 1) / 3.0f + 1 / 3.0f, 0), .007f, 4);
    }
}
static void rocket(Forge& f) {
    f.paint(HAZARD);
    f.cyl(V(0, 0, -.30f), V(0, 0, .18f), .07f, .07f, 10, 0);
    f.paint(DARK);
    f.cyl(V(0, 0, .18f), V(0, 0, .40f), .07f, .01f, 10, 0);
    f.box(V(0, 0, -.28f), V(.30f, .015f, .12f), 0);
    f.box(V(0, 0, -.28f), V(.015f, .30f, .12f), 0);
}
static void shell(Forge& f) {
    f.paint(V(1, .7f, .3f), 127);
    f.capsule(V(0, 0, -.35f), V(0, 0, .2f), .06f, .11f, 10);
}
static void flag(Forge& f) {
    f.paint(BONE);
    f.pipe(V(0, 0, 0), V(0, 2.6f, 0), .035f, 6);
    f.own();
    f.tri(V(0, 2.6f, 0), V(0, 1.8f, 0), V(0, 2.2f, 1.1f), V(1, 0, 0));
    f.tri(V(0, 2.6f, 0), V(0, 1.8f, 0), V(0, 2.2f, 1.1f), V(-1, 0, 0));
    f.cyl(V(0, 0, 0), V(0, .08f, 0), .3f, .25f, 12, .02f);
}
static void chunk(Forge& f) {
    f.paint(GRAY);
    f.taper(V(0, 0, 0), V(.5f, .3f, .4f), .6f, .7f, .06f, .05f);
}

struct Builder {
    std::vector<Vtx> v;
    MeshRange range[M_COUNT];
    u32 fixed;
    void add(int id, void (*fn)(Forge&)) {
        Forge f;
        fn(f);
        add(id, f.v.data(), f.v.size(), 1);
    }
    void add(int id, const Vtx* p, size_t n, float s) {
        MeshRange r = { (u32)v.size(), (u32)n, 0 };
        for (size_t i = 0; i < n; i++) {
            Vtx q = p[i];
            q.p[0] *= s, q.p[1] *= s, q.p[2] *= s;
            r.reach = tmax(r.reach, len(V(q.p[0], q.p[1], q.p[2])));
            v.push_back(q);
        }
        range[id] = r;
    }
    void build() {
        memset(range, 0, sizeof range);
        static const struct {
            int id;
            void (*f)(Forge&);
        } L[] = {
            { M_HAULER, hauler }, { M_HAULARM, haulArm }, { M_ORELOAD, oreLoad }, { M_FLUXLOAD, fluxLoad }, { M_RIFLE, rifleman }, { M_LANCER, lancer }, { M_MENDER, mender }, { M_THIGH, thigh }, { M_SHIN, shin },
            { M_WHIPPET, whippet }, { M_WHEEL, [](Forge& f) { f.wheel(V(0, 0, 0), .44f, .34f); } }, { M_WHIPGUN, whipGun }, { M_ANVIL, anvil }, { M_ANVILTUR, anvilTurret }, { M_ANVILGUN, anvilGun },
            { M_LONGBOW, longbow }, { M_LONGCRADLE, longCradle }, { M_LONGGUN, longGun }, { M_SPADE, spade }, { M_STILT, stilt }, { M_STILTHIP, stiltHip }, { M_STILTSHIN, stiltShin }, { M_SHRIKE, shrike }, { M_FAN, fan }, { M_PELICAN, pelican },
            { M_HALL, hall }, { M_DISH, dish }, { M_FARM, farm }, { M_WHEAT, wheat }, { M_SAILS, sails }, { M_REFINERY, refinery }, { M_PUMP, pump }, { M_BARRACKS, barracks }, { M_FACTORY, factory }, { M_CRANE, crane }, { M_AIRFIELD, airfield }, { M_LAB, lab }, { M_LABRING, labRing }, { M_TURRET, turret }, { M_TURRETGUN, turretGun },
            { M_ORE0, [](Forge& f) { ore(f, 1); } }, { M_ORE1, [](Forge& f) { ore(f, 2); } }, { M_ORE2, [](Forge& f) { ore(f, 3); } }, { M_VENT, vent }, { M_DRONE, drone }, { M_SCAFFOLD, scaffold }, { M_ROCKET, rocket }, { M_SHELL, shell }, { M_FLAG, flag }, { M_CHUNK, chunk },
            { M_BLOCK, [](Forge& f) { f.own(); f.box(V(0, 0, 0), V(1, 1, 1), 0); } },
        };
        for (auto& l : L) add(l.id, l.f);
        fixed = (u32)v.size();
    }
    // the theme's trees and rocks, grown by ggscapes
    void props(const char* const* names) {
        v.resize(fixed);
        for (int i = 0; i < 5; i++) {
            const grow::Preset* p = grow::preset(names[i]);
            if (!p) {
                LOG("ggscapes has no %s", names[i]);
                continue;
            }
            grow::VtxP g = grow::growNow(grow::madeOf(*p, 7 + i), false);
            float s = 1, top = .01f;
            for (const Vtx& q : *g) top = tmax(top, q.p[1]);
            static const float TALL[5] = { 9, 10, 3.2f, .8f, .7f }; // small worlds want small trees
            if (top > TALL[i]) s = TALL[i] / top;
            add(M_PROP0 + i, g->data(), g->size(), s);
        }
    }
};
} // namespace models
