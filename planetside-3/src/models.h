// models.h - fighters, machines, weapons, hands and what grows in the basin, in meters, looking along +z (so +x is the figure's left).
#pragma once
#include "world.h"

enum Mesh {
    M_SOLDIER0, M_SOLDIER1, M_SOLDIER2, M_THIGH0, M_THIGH1, M_THIGH2, M_SHIN0, M_SHIN1, M_SHIN2,
    M_PACK0, M_PACK1, M_PACK2, M_PACK3, M_PACK4,
    M_G_RIFLE, M_G_LONG, M_G_HEAVY, M_G_SCATTER, M_G_PISTOL, M_G_TUBE, M_G_TOOL,
    M_HANDR, M_HANDL,
    M_CRAB, M_CRABTUR, M_CRABGUN, M_LEGA, M_LEGB, M_SKIFF, M_SKIFFGUN, M_RAY, M_RAYWING, M_SHELL,
    M_BEACON, M_SENTRY, M_SENTRYGUN, M_NADE, M_ROCKET, M_DEBRIS,
    M_PROP0, M_SITE0 = M_PROP0 + P_KINDS, M_COUNT = M_SITE0 + SITES
};
static const int STEPS = 12, POSES = 14, CROWD_LODS = 4; // a whole fighter in one piece, for the crowd: twelve steps, standing, fallen
struct MeshRange {
    u32 first, count;
    float reach;
};
static const vec3 FOREGRIP = { 0, .035f, .27f }; // on every weapon, measured from the grip

namespace models {
static const vec3 BONE = { .74f, .70f, .62f }, DARK = { .10f, .10f, .11f }, GRAY = { .33f, .34f, .35f }, RUBBER = { .05f, .05f, .055f }, CLAY = { .56f, .27f, .16f }, KELP = { .13f, .20f, .13f }, PAPER = { .95f, .86f, .74f }, SKIN = { .13f, .12f, .12f };

struct Builder {
    std::vector<Vtx> v;
    MeshRange range[M_COUNT] = {}, crowd[CROWD_LODS][CREWS * POSES] = {};
    void add(int m, const Forge& f) {
        MeshRange r = { (u32)v.size(), (u32)f.v.size(), 0 };
        for (const Vtx& q : f.v) r.reach = tmax(r.reach, sqrtf(q.p[0] * q.p[0] + q.p[1] * q.p[1] + q.p[2] * q.p[2]));
        v.insert(v.end(), f.v.begin(), f.v.end());
        range[m] = r;
    }
};
// where a joint goes when a limb of lengths a and b has to reach from p to q, bending toward `to`
static vec3 joint(vec3 p, vec3 q, float a, float b, vec3 to) {
    vec3 d = q - p;
    float l = clampf(len(d), fabsf(a - b) + .01f, a + b - .001f);
    d = norm(d);
    float x = (a * a - b * b + l * l) / (2 * l), y = sqrtf(tmax(0.0f, a * a - x * x));
    vec3 s = norm(to - d * dot(to, d));
    return p + d * x + s * y;
}

// ---- fighters. The model begins at the hip and already holds its weapon: the grip is at GRIP, the other hand at GRIP + FOREGRIP
static const vec3 GRIP = { -.11f, .37f, .27f };
static void arm(Forge& f, float side, vec3 hand, int crew) {
    vec3 sh = V(side * .235f, .53f, -.01f), el = joint(sh, hand, .31f, .30f, V(side * .75f, -1, -.15f));
    f.paint(crew == 1 ? KELP : DARK);
    f.capsule(sh, el, .062f, .052f, 10), f.capsule(el, hand + norm(el - hand) * .05f, .050f, .040f, 10);
    f.paint(crew == 0 ? CLAY : crew == 1 ? BRONZE : BONE, crew == 1 ? 40 : 0);
    f.cyl(mix(el, hand, .15f), mix(el, hand, .72f), .066f, .054f, 10, .012f);
    f.paint(SKIN);
    f.ball(hand, V(.046f, .05f, .052f), 10, 7);
    for (int i = 0; i < 3; i++) f.capsule(hand + V(side * .03f, .018f - i * .022f, .02f), hand + V(-side * .018f, .018f - i * .022f, .045f), .013f, .012f, 6);
}
static void soldier(Forge& f, int crew) {
    const float k = crew == 0 ? 1.14f : crew == 2 ? .92f : 1;
    f.paint(DARK);
    f.taper(V(0, .02f, 0), V(.33f * k, .20f, .24f), .92f, .92f, 0, .04f);
    f.cyl(V(0, .08f, 0), V(0, .32f, 0), .145f * k, .165f * k, 12, 0);
    f.paint(WOOD);
    f.cyl(V(0, .055f, 0), V(0, .115f, 0), .182f * k, .176f * k, 14, .01f);
    for (int s = -1; s <= 1; s += 2) f.box(V(s * .185f * k, .04f, .03f), V(.08f, .13f, .13f), .02f);
    if (crew == 0) { // Kilnguard: thick fired clay, a stove for a helmet
        f.paint(CLAY);
        f.lathe({ { .15f, .24f }, { .225f, .32f }, { .255f, .44f }, { .235f, .56f }, { .14f, .64f }, { 0, .65f } }, 18);
        f.own();
        f.side({ { .20f, .34f }, { .272f, .40f }, { .262f, .50f }, { .20f, .56f } }, -.12f, .12f, .02f);
        for (int s = -1; s <= 1; s += 2) {
            f.own();
            f.ball(V(s * .29f, .555f, -.01f), V(.125f, .105f, .135f), 14, 8, -.3f);
            f.paint(BONE);
            f.ring(V(s * .29f, .535f, -.01f), V(0, 1, 0), .122f, .014f, 16, 5);
        }
        f.paint(CLAY);
        f.lathe({ { .115f, .64f }, { .150f, .68f }, { .155f, .80f }, { .135f, .90f }, { .06f, .945f }, { 0, .95f } }, 18);
        f.paint(BONE);
        f.ring(V(0, .685f, 0), V(0, 1, 0), .150f, .018f, 20, 6);
        f.paint(DARK);
        f.box(V(0, .79f, .115f), V(.20f, .075f, .10f), .02f);
        f.paint(V(1, .50f, .12f), 127);
        f.box(V(0, .795f, .164f), V(.155f, .022f, .012f), .004f);
        for (int i = -1; i <= 1; i++) f.box(V(i * .035f, .735f, .152f), V(.014f, .04f, .012f), .003f);
    } else if (crew == 1) { // Wrackborn: divers, hung with dried kelp
        f.paint(KELP * 1.3f);
        f.lathe({ { .15f, .24f }, { .19f, .34f }, { .215f, .48f }, { .20f, .58f }, { .12f, .635f }, { 0, .64f } }, 16);
        f.own();
        f.side({ { .15f, .36f }, { .225f, .40f }, { .225f, .53f }, { .14f, .58f } }, -.14f, .14f, .02f);
        f.paint(BRONZE, 40);
        f.lathe({ { .20f, .585f }, { .235f, .60f }, { .20f, .64f }, { .12f, .665f } }, 20);
        f.ball(V(0, .79f, 0), V(.165f, .165f, .165f), 20, 14);
        f.ring(V(0, .80f, .135f), V(0, 0, 1), .088f, .020f, 20, 7);
        for (int s = -1; s <= 1; s += 2) f.ring(V(s * .148f, .80f, .01f), V(1, 0, 0), .052f, .014f, 14, 6);
        f.paint(V(.35f, 1, .62f) * .8f, 80);
        f.ball(V(0, .80f, .130f), V(.082f, .082f, .045f), 16, 8);
        u32 r = 77;
        for (int i = 0; i < 13; i++) { // strands from the shoulders
            float a = PI * (.50f + 1.0f * i / 12) + PI * .0f, l = .34f + .30f * rnd01(r);
            vec3 o = V(cosf(a - PI) * -.225f, .60f, sinf(a) * .13f - .06f);
            if (i & 1) f.own();
            else f.paint(KELP * (1.2f + .8f * rnd01(r)));
            vec3 e = o + V(o.x * .35f, -l, -.05f - .05f * rnd01(r));
            f.hexaStrip(o, e, .055f, .012f);
        }
    } else { // Rose Lantern: tall and thin, a paper lamp for a head
        f.paint(BONE);
        f.lathe({ { .13f, .26f }, { .165f, .36f }, { .185f, .50f }, { .17f, .58f }, { .08f, .64f }, { 0, .645f } }, 14);
        f.own();
        f.side({ { .12f, .31f }, { .19f, .38f }, { .195f, .53f }, { .12f, .585f } }, -.105f, .105f, .02f);
        for (int s = -1; s <= 1; s += 2) {
            f.own();
            f.at(V(s * .245f, .575f, -.01f), 0, [&] { f.taper(V(0, 0, 0), V(.17f, .055f, .20f), .7f, .7f, 0, .02f); });
            for (int i = 0; i < 2; i++) f.hexaStrip(V(s * (.05f + i * .085f), .10f, -.13f), V(s * (.07f + i * .13f), -.46f, -.24f), .095f, .014f); // coat tails
        }
        f.paint(DARK);
        f.cyl(V(0, .62f, 0), V(0, .70f, 0), .052f, .048f, 10, 0);
        f.cyl(V(0, .685f, 0), V(0, .71f, 0), .095f, .095f, 16, .008f), f.cyl(V(0, .985f, 0), V(0, 1.01f, 0), .085f, .085f, 16, .008f);
        f.ring(V(0, 1.035f, 0), V(0, 0, 1), .032f, .008f, 14, 5);
        f.paint(V(1, .46f, .42f), 127);
        f.cyl(V(0, .72f, 0), V(0, .97f, 0), .070f, .070f, 12, .02f);
        f.paint(PAPER);
        for (int i = 0; i < 12; i++) { // the ribs of the shade, light between them
            float a = 2 * PI * i / 12;
            vec3 d = V(sinf(a), 0, cosf(a));
            f.path({ d * .085f + V(0, .71f, 0), d * .128f + V(0, .785f, 0), d * .128f + V(0, .905f, 0), d * .078f + V(0, .985f, 0) }, .0115f, 5);
        }
        f.ring(V(0, .845f, 0), V(0, 1, 0), .131f, .010f, 24, 5);
    }
    arm(f, -1, GRIP + V(0, -.035f, -.01f), crew);
    arm(f, 1, GRIP + FOREGRIP + V(.012f, -.045f, 0), crew);
}
static void leg(Forge& t, Forge& s, int crew) { // both hang down from their joint
    const float k = crew == 0 ? 1.12f : crew == 2 ? .88f : 1;
    t.paint(crew == 1 ? KELP * 1.2f : DARK);
    t.capsule(V(0, 0, 0), V(0, -.44f, 0), .088f * k, .066f * k, 10);
    t.own();
    t.side({ { .045f, -.08f }, { .098f, -.12f }, { .088f, -.34f }, { .04f, -.38f } }, -.05f * k, .05f * k, .012f);
    s.paint(crew == 1 ? KELP * 1.2f : DARK);
    s.capsule(V(0, 0, 0), V(0, -.36f, 0), .064f * k, .050f * k, 10);
    s.paint(crew == 0 ? CLAY : crew == 1 ? BRONZE : BONE, crew == 1 ? 40 : 0);
    s.ball(V(0, .0f, .035f), V(.058f * k, .066f, .05f), 10, 7);
    s.cyl(V(0, -.09f, .005f), V(0, -.31f, .005f), .074f * k, .062f * k, 10, .012f);
    s.paint(RUBBER);
    s.side({ { -.10f, -.50f }, { .19f, -.50f }, { .185f, -.445f }, { .08f, -.375f }, { -.07f, -.35f }, { -.11f, -.42f } }, -.058f * k, .058f * k, .018f);
}
static void pack(Forge& f, int job) { // what each trade carries on its back
    f.paint(GRAY);
    if (job == 0) { // skimmer: a slim box and two whips
        f.box(V(0, .42f, -.23f), V(.22f, .30f, .09f), .03f);
        f.paint(DARK);
        f.pipe(V(-.08f, .55f, -.24f), V(-.12f, 1.06f, -.30f), .007f, 5), f.pipe(V(-.05f, .55f, -.24f), V(-.06f, .90f, -.28f), .007f, 5);
        f.paint(V(.5f, .9f, 1), 127);
        f.box(V(.05f, .50f, -.278f), V(.05f, .02f, .01f), .002f);
    } else if (job == 1) { // kite: two burners and folded wings
        for (int s = -1; s <= 1; s += 2) {
            f.paint(STEEL, 40);
            f.cyl(V(s * .10f, .22f, -.26f), V(s * .10f, .60f, -.24f), .068f, .060f, 12, .02f);
            f.paint(DARK);
            f.cyl(V(s * .10f, .22f, -.26f), V(s * .10f, .13f, -.27f), .045f, .065f, 12, 0);
            f.own();
            f.at(V(s * .20f, .44f, -.27f), 0, [&] { f.side({ { -.05f, .22f }, { .02f, .20f }, { .01f, -.30f }, { -.10f, -.44f } }, s * .0f, s * .035f, .008f); });
        }
        f.paint(GRAY);
        f.box(V(0, .42f, -.21f), V(.16f, .26f, .07f), .02f);
    } else if (job == 2) { // mender: two flasks of brine
        for (int s = -1; s <= 1; s += 2) {
            f.paint(BONE);
            f.cyl(V(s * .085f, .26f, -.25f), V(s * .085f, .33f, -.25f), .074f, .074f, 14, .01f), f.cyl(V(s * .085f, .55f, -.25f), V(s * .085f, .62f, -.25f), .074f, .045f, 14, .01f);
            f.paint(V(.35f, 1, .85f) * .8f, 127);
            f.cyl(V(s * .085f, .33f, -.25f), V(s * .085f, .55f, -.25f), .060f, .060f, 14, 0);
        }
        f.paint(GRAY);
        f.box(V(0, .42f, -.20f), V(.22f, .28f, .05f), .02f);
    } else if (job == 3) { // rigger: a tool chest and a spanner
        f.paint(Forge::HAZE());
        f.box(V(0, .40f, -.27f), V(.34f, .28f, .17f), .02f);
        f.paint(DARK);
        f.box(V(0, .46f, -.27f), V(.345f, .02f, .175f), .004f);
        f.path({ V(-.08f, .54f, -.27f), V(-.08f, .59f, -.27f), V(.08f, .59f, -.27f), V(.08f, .54f, -.27f) }, .012f, 6);
        f.paint(STEEL, 40);
        f.cyl(V(.20f, .28f, -.27f), V(.20f, .66f, -.27f), .016f, .016f, 8, 0);
        f.ring(V(.20f, .70f, -.27f), V(0, 0, 1), .034f, .013f, 10, 6);
    } else { // breaker: a drum of shells
        f.paint(DARK);
        f.cyl(V(-.17f, .40f, -.27f), V(.17f, .40f, -.27f), .135f, .135f, 20, .02f);
        f.paint(BRONZE, 40);
        for (int i = -2; i <= 2; i++) f.ring(V(i * .065f, .40f, -.27f), V(1, 0, 0), .137f, .010f, 20, 5);
        f.own();
        for (int s = -1; s <= 1; s += 2) f.at(V(s * .30f, .60f, -.02f), 0, [&] { f.taper(V(0, 0, 0), V(.20f, .10f, .26f), .8f, .8f, 0, .03f); });
    }
}

// ---- weapons: the grip is at the origin
static void grip(Forge& f) {
    f.paint(RUBBER);
    f.at(V(0, -.018f, -.002f), 0, [&] { f.side({ { -.030f, -.062f }, { .010f, -.066f }, { .022f, .045f }, { -.016f, .045f } }, -.0155f, .0155f, .005f); });
    f.paint(DARK);
    f.path({ V(0, .012f, .026f), V(0, -.010f, .060f), V(0, .014f, .082f) }, .0035f, 6);
    f.box(V(0, .012f, .046f), V(.005f, .026f, .006f), .001f);
}
static void guard(Forge& f) { // where the other hand goes
    f.paint(DARK);
    f.box(FOREGRIP, V(.044f, .046f, .17f), .010f);
    for (int i = -3; i <= 3; i++) f.box(FOREGRIP + V(0, 0, i * .022f), V(.047f, .049f, .006f), .002f);
}
static void sight(Forge& f, float z, float y) { // an open ring to look through
    f.paint(DARK);
    f.box(V(0, y - .022f, z), V(.022f, .018f, .05f), .003f);
    f.ring(V(0, y + .012f, z), V(0, 0, 1), .0215f, .0032f, 20, 6);
    f.paint(V(1, .75f, .25f), 127);
    f.ball(V(0, y + .012f, z), V(.0012f, .0012f, .0012f), 6, 4);
}
static void gun(Forge& f, int m) {
    grip(f);
    if (m == M_G_RIFLE) {
        f.paint(GRAY);
        f.side({ { -.10f, .030f }, { .19f, .030f }, { .20f, .078f }, { .10f, .092f }, { -.08f, .092f }, { -.11f, .070f } }, -.023f, .023f, .006f);
        guard(f);
        f.own();
        f.side({ { .02f, .050f }, { .16f, .052f }, { .15f, .078f }, { .03f, .078f } }, -.0255f, .0255f, .002f);
        f.paint(STEEL, 40);
        f.muzzle(V(0, .062f, .20f), V(0, .062f, .56f), .0105f, .006f, 12);
        f.paint(DARK);
        f.cyl(V(0, .062f, .47f), V(0, .062f, .545f), .0165f, .0165f, 12, .003f);
        f.at(V(0, 0, 0), 0, [&] { f.side({ { .075f, .030f }, { .125f, .030f }, { .150f, -.085f }, { .105f, -.092f } }, -.0135f, .0135f, .004f); });
        f.paint(GRAY);
        f.side({ { -.10f, .080f }, { -.10f, .040f }, { -.29f, -.018f }, { -.30f, .070f } }, -.0165f, .0165f, .006f);
        f.paint(RUBBER);
        f.box(V(0, .026f, -.302f), V(.034f, .096f, .014f), .004f);
        sight(f, .045f, .112f);
        f.paint(DARK);
        f.box(V(0, .088f, .43f), V(.006f, .05f, .008f), .001f);
    } else if (m == M_G_LONG) {
        f.paint(WOOD * 1.15f);
        f.side({ { -.12f, .066f }, { -.10f, .026f }, { -.34f, -.030f }, { -.35f, .062f } }, -.018f, .018f, .007f);
        f.side({ { -.08f, .024f }, { .38f, .024f }, { .38f, .058f }, { -.08f, .058f } }, -.021f, .021f, .006f);
        guard(f);
        f.paint(GRAY);
        f.box(V(0, .072f, .06f), V(.040f, .034f, .26f), .006f);
        f.paint(STEEL, 40);
        f.muzzle(V(0, .072f, .19f), V(0, .072f, .86f), .0115f, .0065f, 12);
        f.paint(DARK);
        f.box(V(0, .072f, .845f), V(.034f, .022f, .06f), .004f);
        f.cyl(V(0, .122f, -.07f), V(0, .122f, .17f), .0165f, .0165f, 16, .002f), f.cyl(V(0, .122f, .13f), V(0, .122f, .20f), .018f, .026f, 16, .002f), f.cyl(V(0, .122f, -.10f), V(0, .122f, -.05f), .022f, .018f, 16, .002f);
        f.box(V(0, .098f, .0f), V(.012f, .03f, .02f), .002f), f.box(V(0, .098f, .12f), V(.012f, .03f, .02f), .002f);
        f.own();
        f.cyl(V(0, .122f, .035f), V(0, .122f, .075f), .0195f, .0195f, 16, .002f);
        f.paint(V(.2f, .5f, .6f), 80);
        f.cyl(V(0, .122f, .2005f), V(0, .122f, .2025f), .023f, .023f, 16, 0), f.cyl(V(0, .122f, -.1005f), V(0, .122f, -.1025f), .018f, .018f, 16, 0);
        f.paint(DARK);
        f.box(V(0, .0f, .10f), V(.026f, .06f, .07f), .004f);
    } else if (m == M_G_HEAVY) {
        f.paint(GRAY);
        f.box(V(0, .064f, .05f), V(.066f, .078f, .34f), .010f);
        guard(f);
        f.own();
        f.box(V(0, .108f, .03f), V(.05f, .016f, .25f), .005f);
        f.paint(DARK); // a jacket with slots over the barrel
        f.muzzle(V(0, .070f, .22f), V(0, .070f, .52f), .026f, .014f, 14);
        f.paint(STEEL, 40);
        f.muzzle(V(0, .070f, .40f), V(0, .070f, .66f), .013f, .007f, 12);
        for (int i = 0; i < 5; i++) f.ring(V(0, .070f, .28f + i * .05f), V(0, 0, 1), .027f, .0035f, 14, 5);
        f.paint(BRONZE, 40);
        f.cyl(V(-.055f, -.028f, .115f), V(.055f, -.028f, .115f), .064f, .064f, 20, .008f);
        f.paint(DARK);
        f.cyl(V(-.058f, -.028f, .115f), V(.058f, -.028f, .115f), .022f, .022f, 12, .004f);
        f.side({ { -.12f, .090f }, { -.12f, .036f }, { -.29f, -.010f }, { -.30f, .082f } }, -.020f, .020f, .008f);
        sight(f, .02f, .138f);
    } else if (m == M_G_SCATTER) {
        f.paint(WOOD);
        f.side({ { -.08f, .070f }, { -.07f, .024f }, { -.29f, -.036f }, { -.30f, .050f } }, -.019f, .019f, .008f);
        f.box(FOREGRIP + V(0, 0, 0), V(.050f, .040f, .17f), .012f);
        f.paint(GRAY);
        f.box(V(0, .056f, .05f), V(.046f, .060f, .24f), .008f);
        f.own();
        f.box(V(0, .056f, .03f), V(.049f, .020f, .10f), .003f);
        f.paint(STEEL, 40);
        for (int s = -1; s <= 1; s += 2) f.muzzle(V(s * .0145f, .074f, .16f), V(s * .0145f, .074f, .52f), .0150f, .0108f, 14);
        f.paint(DARK);
        f.box(V(0, .074f, .505f), V(.066f, .036f, .014f), .004f);
        f.paint(V(1, .75f, .25f), 127);
        f.ball(V(0, .096f, .505f), V(.004f, .004f, .004f), 8, 5);
    } else if (m == M_G_PISTOL) {
        f.paint(GRAY);
        f.side({ { -.045f, .030f }, { .175f, .030f }, { .175f, .070f }, { -.040f, .072f } }, -.0145f, .0145f, .004f);
        f.own();
        f.side({ { .06f, .038f }, { .15f, .038f }, { .15f, .060f }, { .06f, .060f } }, -.0155f, .0155f, .002f);
        f.paint(STEEL, 40);
        f.muzzle(V(0, .052f, .17f), V(0, .052f, .20f), .010f, .006f, 12);
        f.paint(DARK);
        f.box(V(0, .078f, -.03f), V(.018f, .010f, .010f), .001f), f.box(V(0, .078f, .165f), V(.005f, .012f, .008f), .001f);
    } else if (m == M_G_TUBE) {
        f.paint(VERDI);
        f.turned(V(0, .10f, -.38f), V(0, .10f, .58f), { { .040f, 0 }, { .062f, 0 }, { .046f, .10f }, { .046f, .80f }, { .058f, .96f }, { .040f, .96f }, { .040f, 0 } }, 20);
        guard(f);
        f.own();
        f.cyl(V(0, .10f, .02f), V(0, .10f, .12f), .0485f, .0485f, 20, .003f);
        f.paint(BRONZE, 40);
        for (float z : { -.18f, .20f, .44f }) f.ring(V(0, .10f, z), V(0, 0, 1), .047f, .006f, 20, 6);
        f.paint(DARK);
        f.box(V(0, .043f, .0f), V(.026f, .03f, .12f), .005f);
        f.box(V(.052f, .15f, .10f), V(.016f, .05f, .05f), .004f);
        f.ring(V(.040f, .175f, .10f), V(0, 0, 1), .020f, .003f, 16, 5);
    } else { // the tool of menders and riggers: a tuning fork that pours light
        f.paint(BONE);
        f.side({ { -.07f, .024f }, { .17f, .024f }, { .20f, .062f }, { .06f, .100f }, { -.07f, .086f } }, -.030f, .030f, .010f);
        f.own();
        f.side({ { -.02f, .044f }, { .12f, .044f }, { .12f, .062f }, { -.02f, .074f } }, -.0325f, .0325f, .003f);
        guard(f);
        f.paint(STEEL, 40);
        for (int s = -1; s <= 1; s += 2) f.path({ V(s * .012f, .058f, .18f), V(s * .034f, .058f, .23f), V(s * .034f, .058f, .43f) }, .0075f, 8);
        f.paint(V(.45f, 1, .85f), 127);
        f.ball(V(0, .058f, .25f), V(.014f, .014f, .014f), 12, 8);
    }
}
static void fingers(Forge& f, std::initializer_list<vec3> l, float r) {
    f.path(l, r, 9);
    f.ball(*l.begin(), V(r, r, r), 9, 6), f.ball(*(l.end() - 1), V(r, r, r), 9, 6);
}
static void hands(Forge& r, Forge& l) {
    // the right one, closed round the grip: palm outside and behind, fingers round the front, thumb over the left side
    r.paint(SKIN);
    r.ball(V(-.026f, -.016f, -.016f), V(.018f, .044f, .032f), 14, 9), r.ball(V(-.006f, -.016f, -.036f), V(.026f, .043f, .017f), 14, 9);
    for (int i = 0; i < 3; i++) {
        float y = -.004f - i * .0235f, z = -i * .004f;
        fingers(r, { V(-.036f, y, -.008f + z), V(-.031f, y, .030f + z), V(-.004f, y, .038f + z), V(.024f, y, .026f + z), V(.026f, y, .004f + z) }, .0112f);
    }
    fingers(r, { V(-.036f, .018f, .000f), V(-.030f, .022f, .036f), V(-.008f, .018f, .052f) }, .0105f);
    fingers(r, { V(-.004f, .018f, -.040f), V(.024f, .024f, -.020f), V(.027f, .024f, .014f) }, .0122f);
    r.capsule(V(-.022f, -.040f, -.036f), V(-.050f, -.080f, -.110f), .030f, .034f, 14);
    r.paint(BONE);
    r.cyl(V(-.047f, -.075f, -.100f), V(-.056f, -.088f, -.126f), .041f, .043f, 16, .006f);
    r.own();
    r.cyl(V(-.054f, -.085f, -.120f), V(-.130f, -.200f, -.400f), .040f, .060f, 16, 0);
    // the left one, under the barrel: palm below, fingers up the far side, thumb up the near one
    l.paint(SKIN);
    l.ball(V(.006f, -.034f, -.004f), V(.032f, .014f, .044f), 14, 9);
    for (int i = 0; i < 4; i++) {
        float z = .034f - i * .0232f;
        fingers(l, { V(-.006f, -.036f, z), V(-.030f, -.028f, z), V(-.036f, -.002f, z), V(-.030f, .020f, z) }, .0108f);
    }
    fingers(l, { V(.022f, -.034f, -.012f), V(.036f, -.014f, .010f), V(.034f, .012f, .028f) }, .0120f);
    l.capsule(V(.014f, -.038f, -.036f), V(.050f, -.066f, -.110f), .028f, .034f, 14);
    l.paint(BONE);
    l.cyl(V(.047f, -.063f, -.103f), V(.058f, -.072f, -.128f), .041f, .043f, 16, .006f);
    l.own();
    l.cyl(V(.056f, -.070f, -.122f), V(.180f, -.190f, -.400f), .040f, .060f, 16, 0);
}

// ---- machines, shaped after what used to live here
static void crab(Forge& b, Forge& t, Forge& g, Forge& a, Forge& c) {
    b.own(); // the shell: a wide dome with a notched rim
    b.at(V(0, 1.75f, 0), 0, [&] { b.ball(V(0, 0, 0), V(2.55f, 1.05f, 2.05f), 32, 9, 0); });
    b.paint(BONE);
    for (int i = 0; i < 26; i++) {
        float p = 2 * PI * i / 26;
        b.at(V(sinf(p) * 2.52f, 1.72f, cosf(p) * 2.02f), p, [&] { b.taper(V(0, 0, .02f), V(.50f, .30f, .34f), .8f, .6f, 0, .05f); });
    }
    b.paint(GRAY);
    b.at(V(0, 1.7f, 0), 0, [&] { b.ball(V(0, 0, 0), V(2.35f, .62f, 1.9f), 28, 6, -PI / 2, 0); });
    b.paint(DARK);
    b.box(V(0, 1.55f, 1.86f), V(1.5f, .34f, .5f), .08f);
    b.paint(V(1, .85f, .5f), 127);
    for (int s = -1; s <= 1; s += 2) b.ball(V(s * .55f, 1.58f, 2.10f), V(.12f, .12f, .06f), 12, 8);
    for (int s = -1; s <= 1; s += 2) { // small claws, for clearing the way
        b.paint(GRAY);
        b.capsule(V(s * 1.5f, 1.45f, 1.7f), V(s * 1.75f, 1.15f, 2.75f), .20f, .17f, 10);
        b.own();
        b.at(V(s * 1.72f, 1.12f, 2.75f), -s * .35f, [&] {
            b.ball(V(0, 0, .25f), V(.32f, .26f, .46f), 14, 9);
            b.taper(V(s * .12f, .02f, .86f), V(.20f, .20f, .72f), .7f, .9f, 0, .05f);
            b.taper(V(-s * .17f, -.02f, .78f), V(.13f, .15f, .56f), .7f, .9f, 0, .04f);
        });
        b.paint(DARK);
        for (int i = -1; i <= 1; i++) b.ball(V(s * 2.05f, 1.62f, i * 1.25f), V(.34f, .30f, .34f), 12, 8);
        b.cyl(V(s * .8f, 2.2f, -1.72f), V(s * .85f, 2.75f, -1.95f), .13f, .15f, 10, .02f);
    }
    t.paint(GRAY);
    t.cyl(V(0, -.15f, 0), V(0, .16f, 0), 1.05f, 1.0f, 28, .05f);
    t.own();
    t.side({ { -1.25f, .15f }, { .95f, .12f }, { 1.15f, .42f }, { .55f, .84f }, { -.95f, .88f }, { -1.35f, .55f } }, -.78f, .78f, .14f);
    t.paint(BONE);
    for (int s = -1; s <= 1; s += 2) t.side({ { -.9f, .25f }, { .6f, .25f }, { .5f, .62f }, { -.8f, .66f } }, s * .76f, s * .95f, .05f);
    t.paint(DARK);
    t.cyl(V(-.35f, .82f, -.45f), V(-.35f, .98f, -.45f), .30f, .27f, 18, .03f);
    t.pipe(V(.5f, .8f, -.9f), V(.55f, 2.3f, -1.1f), .015f, 5);
    t.box(V(.36f, .92f, .15f), V(.30f, .20f, .30f), .04f);
    t.paint(V(.3f, .6f, .7f), 80);
    t.box(V(.36f, .93f, .31f), V(.22f, .11f, .02f), .005f);
    g.paint(GRAY);
    g.ball(V(0, 0, .05f), V(.32f, .30f, .32f), 16, 10);
    g.own();
    g.cyl(V(0, 0, .2f), V(0, 0, 1.0f), .22f, .19f, 18, .03f);
    g.paint(STEEL, 40);
    g.muzzle(V(0, 0, .9f), V(0, 0, 3.0f), .125f, .08f, 18);
    g.paint(DARK);
    g.muzzle(V(0, 0, 2.62f), V(0, 0, 3.08f), .19f, .085f, 18);
    g.cyl(V(0, 0, 1.75f), V(0, 0, 2.15f), .165f, .165f, 18, .03f);
    // legs run along +y from their joint
    a.paint(GRAY);
    a.cyl(V(0, 0, 0), V(0, 1.55f, 0), .21f, .17f, 12, .04f);
    a.own();
    a.taper(V(0, .82f, .10f), V(.40f, 1.05f, .26f), .8f, .8f, 0, .06f);
    a.paint(DARK);
    a.cyl(V(-.24f, 1.55f, 0), V(.24f, 1.55f, 0), .22f, .22f, 14, .04f);
    c.paint(BONE);
    c.turned(V(0, 0, 0), V(0, 2.45f, 0), { { 0, 0 }, { .17f, 0 }, { .24f, .35f }, { .15f, 1.5f }, { .055f, 2.38f }, { 0, 2.45f } }, 12);
    c.paint(IRON, 40);
    c.ring(V(0, 1.45f, 0), V(0, 1, 0), .16f, .035f, 14, 6);
}
static void skiff(Forge& f, Forge& g) {
    f.own();
    f.side({ { -1.9f, .55f }, { 1.6f, .42f }, { 2.55f, .66f }, { 1.5f, .92f }, { -1.7f, 1.02f }, { -2.15f, .80f } }, -.52f, .52f, .14f);
    f.paint(BONE);
    f.side({ { -1.6f, .38f }, { 1.5f, .30f }, { 1.8f, .46f }, { -1.7f, .56f } }, -.42f, .42f, .06f);
    f.paint(V(.04f, .09f, .12f), 80);
    f.at(V(0, .93f, .1f), 0, [&] { f.ball(V(0, 0, 0), V(.42f, .52f, .98f), 20, 9, 0); });
    f.paint(GRAY);
    f.ring(V(0, .95f, .1f), V(0, 1, 0), .46f, .05f, 24, 6);
    for (int s = -1; s <= 1; s += 2)
        for (int e = -1; e <= 1; e += 2) { // four fans on long arms, like something that walks on water
            vec3 c = V(s * 1.45f, .52f, e * 1.45f);
            f.paint(GRAY);
            f.path({ V(s * .45f, .72f, e * .7f), V(s * 1.0f, .92f, e * 1.15f), c }, .075f, 10);
            f.own();
            f.ring(c, V(0, 1, 0), .50f, .085f, 28, 8);
            f.paint(DARK);
            for (int k = 0; k < 5; k++) f.at(c, k * 2 * PI / 5, [&] { f.box(V(0, 0, .24f), V(.13f, .02f, .44f), .005f); });
            f.ball(c, V(.10f, .07f, .10f), 12, 6);
            f.paint(V(.5f, .9f, 1), 127);
            f.ring(c - V(0, .08f, 0), V(0, 1, 0), .47f, .022f, 28, 5);
        }
    f.paint(V(1, .85f, .5f), 127);
    for (int s = -1; s <= 1; s += 2) f.ball(V(s * .22f, .68f, 2.12f), V(.08f, .06f, .10f), 10, 6);
    f.paint(DARK);
    f.cyl(V(0, 1.0f, -1.25f), V(0, 1.42f, -1.25f), .09f, .07f, 12, .02f);
    g.paint(GRAY);
    g.box(V(0, 0, 0), V(.24f, .22f, .55f), .04f);
    g.own();
    g.box(V(0, .13f, -.02f), V(.16f, .05f, .40f), .02f);
    for (int s = -1; s <= 1; s += 2) {
        g.paint(STEEL, 40);
        g.muzzle(V(s * .07f, 0, .25f), V(s * .07f, 0, 1.1f), .032f, .018f, 12);
        g.paint(BRONZE, 40);
        g.cyl(V(s * .13f, -.04f, -.05f), V(s * .25f, -.04f, -.05f), .13f, .13f, 16, .02f);
    }
}
static void ray(Forge& f, Forge& w) { // the wing model is the left one, from its root outward along +x
    f.own();
    f.at(V(0, 0, 0), 0, [&] { f.ball(V(0, 0, .2f), V(.95f, .52f, 2.5f), 26, 14); });
    f.paint(BONE);
    f.at(V(0, -.12f, .15f), 0, [&] { f.ball(V(0, 0, 0), V(.90f, .48f, 2.35f), 24, 8, -PI / 2, -.05f); });
    f.paint(V(.04f, .09f, .12f), 80);
    f.ball(V(0, .30f, 1.25f), V(.46f, .36f, .95f), 20, 12);
    f.paint(GRAY); // the horns
    for (int s = -1; s <= 1; s += 2) {
        f.capsule(V(s * .55f, -.05f, 2.0f), V(s * .62f, -.12f, 2.85f), .16f, .09f, 10);
        f.paint(STEEL, 40);
        f.muzzle(V(s * .62f, -.14f, 2.8f), V(s * .62f, -.14f, 3.45f), .05f, .028f, 12);
        f.paint(DARK);
        f.cyl(V(s * .55f, .12f, -1.4f), V(s * .50f, .12f, -2.3f), .30f, .22f, 18, .03f);
        f.paint(V(.55f, .9f, 1), 127);
        f.cyl(V(s * .50f, .12f, -2.29f), V(s * .50f, .12f, -2.33f), .17f, .17f, 18, 0);
        f.paint(GRAY);
    }
    f.paint(DARK);
    for (int i = 0; i < 6; i++) f.capsule(V(0, .05f + i * .02f, -2.2f - i * .42f), V(0, .07f + i * .02f, -2.62f - i * .42f), .13f - i * .018f, .112f - i * .018f, 10);
    f.own();
    f.side({ { -2.2f, .15f }, { -1.5f, .30f }, { -2.35f, 1.05f }, { -2.75f, 1.0f } }, -.04f, .04f, .015f);
    // the wing: a swept, tapered blade that droops a little, dark above the rim and pale below
    const int N = 12;
    auto edge = [](float t) { // chord front and back, and height, along the span
        float x = t * 4.6f;
        return std::vector<vec3>{ V(x, -.55f * t * t, 1.55f - 2.05f * powf(t, 1.5f)), V(x, -.55f * t * t, -1.35f + .55f * t - .75f * sinf(t * PI) * -.35f) };
    };
    for (int i = 0; i < N; i++) {
        float t0 = (float)i / N, t1 = (i + 1.0f) / N;
        auto A = edge(t0), B = edge(t1);
        float h0 = .20f * (1 - t0) + .015f, h1 = .20f * (1 - t1) + .015f;
        vec3 am = mix(A[0], A[1], .38f), bm = mix(B[0], B[1], .38f), up = V(0, 1, 0);
        w.own();
        w.quad(A[0], B[0], bm + up * h1, am + up * h0, up), w.quad(am + up * h0, bm + up * h1, B[1], A[1], up);
        w.paint(BONE);
        w.quad(A[0], B[0], bm - up * h1, am - up * h0, -up), w.quad(am - up * h0, bm - up * h1, B[1], A[1], -up);
        w.paint(GRAY);
        w.capsule(A[0], B[0], .055f, .055f, 6);
    }
    w.paint(V(1, .85f, .5f), 127);
    w.ball(V(4.6f, -.55f, -.55f), V(.08f, .06f, .22f), 10, 6);
}
static void shell(Forge& f) { // a nautilus on tracks: it carries fighters to the front
    for (int s = -1; s <= 1; s += 2) f.track(s * 1.75f, .75f, -2.3f, 2.3f, 0, .52f);
    f.paint(GRAY);
    f.side({ { -2.9f, .8f }, { 2.7f, .7f }, { 3.4f, 1.25f }, { 2.4f, 1.75f }, { -2.7f, 1.75f }, { -3.1f, 1.3f } }, -1.36f, 1.36f, .16f);
    // the spiral: rings of growing size, striped as the living one was
    const int N = 64;
    const float turns = 2 * PI * 1.45f;
    auto at = [&](int i, float& rad) {
        float a = turns * i / N, q = 2.05f * expf(-.235f * a);
        rad = q * .70f;
        return V(0, 2.95f + sinf(a + .15f) * q * 1.02f, -.15f + cosf(a + .15f) * q * 1.02f);
    };
    for (int i = 0; i < N; i++) {
        float r0, r1;
        vec3 p = at(i, r0), q = at(i + 1, r1), d = norm(q - p), out = norm(p - V(0, 2.95f, -.15f)), side = cross(d, out);
        if (i < 34 && (i / 3) % 2 == 0) f.own();
        else f.paint(BONE);
        const int K = 18;
        auto P = [&](vec3 c, float r, int k) {
            float a = 2 * PI * k / K;
            return c + out * (cosf(a) * r) + side * (sinf(a) * r * 1.12f);
        };
        vec3 o2 = norm(q - V(0, 2.95f, -.15f));
        auto Q = [&](int k) {
            float a = 2 * PI * k / K;
            vec3 s2 = cross(d, o2);
            return q + o2 * (cosf(a) * r1) + s2 * (sinf(a) * r1 * 1.12f);
        };
        for (int k = 0; k < K; k++) f.quad(P(p, r0, k), P(p, r0, k + 1), Q(k + 1), Q(k), (P(p, r0, k) + P(p, r0, k + 1)) * .5f - p);
    }
    float r0;
    vec3 m = at(0, r0);
    f.paint(BRONZE, 40);
    {   // the lip follows the mouth exactly
        float r1;
        vec3 d = norm(at(1, r1) - m), out = norm(m - V(0, 2.95f, -.15f)), side = cross(d, out);
        const int K = 36;
        auto L = [&](int k) { return m + out * (cosf(2 * PI * k / K) * r0) + side * (sinf(2 * PI * k / K) * r0 * 1.12f); };
        for (int k = 0; k < K; k++) f.capsule(L(k), L(k + 1), .13f, .13f, 8);
    }
    // what carries the shell: a saddle under its coil and two props under the lip
    f.paint(DARK);
    f.box(V(0, 1.86f, -.15f), V(1.15f, .46f, 1.25f), .08f);
    f.paint(BRONZE, 40);
    for (int s = -1; s <= 1; s += 2) {
        f.capsule(V(s * 1.18f, 1.66f, 1.15f), m + V(s * r0 * 1.12f, 0, 0), .10f, .10f, 10);
        f.capsule(V(s * 1.18f, 1.66f, 2.05f), m + V(s * r0 * 1.12f, 0, 0), .10f, .10f, 10);
    }
    f.paint(LAMP * .9f, 127);
    f.at(m + V(0, .02f, .06f), 0, [&] { f.ball(V(0, 0, 0), V(1.25f, .10f, 1.2f), 24, 6); });
    f.paint(DARK);
    f.box(V(0, 1.32f, 3.0f), V(1.7f, .30f, .4f), .06f);
    f.paint(V(1, .85f, .5f), 127);
    for (int s = -1; s <= 1; s += 2) f.ball(V(s * 1.0f, 1.25f, 3.2f), V(.15f, .13f, .10f), 12, 8);
}

static void beacon(Forge& f) {
    f.paint(CONCRETE);
    f.cyl(V(0, -.6f, 0), V(0, .28f, 0), 1.1f, .85f, 24, .06f);
    f.paint(BRONZE, 40);
    f.cyl(V(0, .28f, 0), V(0, 2.6f, 0), .16f, .11f, 14, .03f);
    f.ring(V(0, .60f, 0), V(0, 1, 0), .30f, .04f, 24, 7);
    for (int i = 0; i < 3; i++) f.pipe(V(sinf(i * 2.094f) * .14f, .6f, cosf(i * 2.094f) * .14f), V(sinf(i * 2.094f) * .30f, .6f, cosf(i * 2.094f) * .30f), .025f, 6);
    f.ring(V(0, 3.15f, 0), V(0, 0, 1), .56f, .055f, 32, 8), f.ring(V(0, 3.15f, 0), V(1, 0, 0), .56f, .055f, 32, 8);
    Vtx tint = { { 0, 0, 0 }, { 0, 0, 0, 127 }, { 255, 255, 255, 0 } };
    size_t a = f.v.size();
    f.own();
    f.ball(V(0, 3.15f, 0), V(.36f, .36f, .36f), 20, 12);
    for (size_t i = a; i < f.v.size(); i++) f.v[i].n[3] = tint.n[3]; // glows in the holder's color
}
static void sentry(Forge& f, Forge& g) {
    f.paint(GRAY);
    for (int i = 0; i < 3; i++) f.path({ V(0, .55f, 0), V(sinf(i * 2.094f) * .34f, .42f, cosf(i * 2.094f) * .34f), V(sinf(i * 2.094f) * .55f, 0, cosf(i * 2.094f) * .55f) }, .04f, 8);
    f.own();
    f.cyl(V(0, .48f, 0), V(0, .72f, 0), .17f, .14f, 16, .03f);
    g.own();
    g.ball(V(0, .10f, 0), V(.24f, .19f, .27f), 16, 10);
    g.paint(STEEL, 40);
    for (int s = -1; s <= 1; s += 2) g.muzzle(V(s * .09f, .08f, .18f), V(s * .09f, .08f, .66f), .028f, .016f, 10);
    g.paint(V(1, .5f, .2f), 127);
    g.ball(V(0, .16f, .23f), V(.045f, .04f, .03f), 10, 6);
}

// ---- what the sea left standing
static void branch(Forge& f, u32& r, vec3 p, vec3 d, float l, float rad, int depth, vec3 lo, vec3 hi) {
    vec3 q = p + d * l;
    f.paint(mix(hi, lo, clampf(depth / 4.0f, 0, 1)));
    f.capsule(p, q, rad, rad * .74f, depth > 2 ? 10 : 7);
    if (!depth) return;
    int n = depth > 3 ? 3 : 2 + (rnd01(r) < .4f);
    float a0 = rnd01(r) * 2 * PI;
    vec3 x = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(d, x);
    for (int i = 0; i < n; i++) {
        float a = a0 + 2 * PI * i / n + (rnd01(r) - .5f), s = .50f + .35f * rnd01(r);
        vec3 e = norm(d + (x * cosf(a) + y * sinf(a)) * s + V(0, .22f, 0));
        branch(f, r, q, e, l * (.66f + .2f * rnd01(r)), rad * .72f, depth - 1, lo, hi);
    }
}
static void prop(Forge& f, int k) {
    u32 r = 900 + k * 17;
    if (k == P_CORAL0) branch(f, r, V(0, -1, 0), norm(V(.06f, 1, .04f)), 5.0f, .85f, 5, V(.62f, .27f, .22f), V(.94f, .66f, .52f));
    if (k == P_CORAL1) { // a fan
        for (int i = -4; i <= 4; i++) {
            float a = i * .24f;
            vec3 p = V(0, 1.5f, 0), d = V(sinf(a), cosf(a), 0);
            float l = 6.2f - fabsf((float)i) * .45f;
            f.paint(mix(V(.72f, .50f, .16f), V(.92f, .76f, .42f), fabsf((float)i) / 4));
            f.capsule(p, p + d * l * .55f, .34f, .22f, 8), f.capsule(p + d * l * .55f, p + d * l + V(0, 0, .3f * (i & 1 ? 1 : -1)), .22f, .10f, 8);
            for (int s = 1; s < 7; s++) {
                float t = .22f + s * .12f, b = a + .24f;
                if (i < 4) f.capsule(p + d * l * t, p + V(sinf(b), cosf(b), 0) * (6.2f - fabsf(i + 1.0f) * .45f) * (t + .03f), .09f, .09f, 6);
            }
        }
        f.paint(V(.60f, .40f, .14f));
        f.cyl(V(0, -1.5f, 0), V(0, 1.8f, 0), .75f, .42f, 14, .1f);
    }
    if (k == P_CORAL2) { // brain coral
        const int N = 44, R = 22;
        auto P = [&](int i, int j) {
            float a = 2 * PI * (i % N) / N, b = -.35f + (PI / 2 + .35f) * j / R;
            vec3 d = V(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b));
            float w = sinf(d.x * 9 + 3 * sinf(d.z * 6)) * sinf(d.z * 8 + 2.4f * sinf(d.y * 7 + d.x * 4));
            return V(d.x * 2.6f, d.y * 2.4f + .5f, d.z * 2.5f) * (1 + .045f * tanhf(w * 3));
        };
        for (int j = 0; j < R; j++)
            for (int i = 0; i < N; i++) {
                vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1), m = (a + b + c + d) * .25f;
                float deep = len(V(m.x / 2.6f, (m.y - .5f) / 2.4f, m.z / 2.5f));
                f.paint(mix(V(.24f, .33f, .27f), V(.66f, .72f, .50f), smooth(.96f, 1.05f, deep)));
                f.quad(a, b, c, d, m - V(0, .5f, 0));
            }
    }
    if (k == P_ROCK0 || k == P_ROCK1) {
        vec3 c[8];
        for (int s = 0; s < 3; s++) {
            vec3 o = k == P_ROCK0 ? V((s - 1) * 1.4f, .4f - s * .2f, (s & 1) * .6f) : V((s - 1) * .5f, 1.6f - s * 1.0f, (s & 1) * .5f), z = k == P_ROCK0 ? V(2.4f - s * .3f, 2.3f - s * .4f, 2.0f) : V(1.7f, 3.4f - s * .9f, 1.6f);
            for (int i = 0; i < 8; i++) c[i] = o + V((i & 1 ? 1 : -1) * z.x * (.62f + .38f * rnd01(r)) * (i & 2 ? .72f : 1), (i & 2 ? 1 : -1) * z.y * (.8f + .3f * rnd01(r)), (i & 4 ? 1 : -1) * z.z * (.62f + .38f * rnd01(r)) * (i & 2 ? .72f : 1));
            f.paint(mix(V(.30f, .20f, .16f), V(.50f, .36f, .27f), rnd01(r)));
            f.hexa(c, .34f);
        }
    }
    if (k == P_KELP) { // dry stalks with ragged leaves
        for (int s = 0; s < 5; s++) {
            vec3 p = V((rnd01(r) - .5f) * 3, -.5f, (rnd01(r) - .5f) * 3), d = norm(V((rnd01(r) - .5f) * .4f, 1, (rnd01(r) - .5f) * .4f));
            float l = 3.5f + 3 * rnd01(r);
            vec3 c = mix(V(.30f, .27f, .12f), V(.46f, .40f, .18f), rnd01(r));
            for (int i = 0; i < 6; i++) {
                vec3 q = p + d * (l / 6);
                f.paint(c);
                f.capsule(p, q, .075f - i * .009f, .066f - i * .009f, 6);
                if (i) {
                    float a = rnd01(r) * 2 * PI;
                    f.paint(c * (1.1f + .4f * rnd01(r)));
                    f.hexaStrip(p, p + V(sinf(a) * 1.0f, -.35f - .5f * rnd01(r), cosf(a) * 1.0f), .24f, .02f);
                    f.ball(p, V(.12f, .15f, .12f), 8, 6);
                }
                p = q, d = norm(d + V((rnd01(r) - .5f) * .35f, -.03f, (rnd01(r) - .5f) * .35f));
            }
        }
    }
    if (k == P_RIBS) { // something very large died here
        f.paint(V(.86f, .82f, .72f));
        for (int i = 0; i < 9; i++) {
            float z = -9 + i * 2.2f, q = 3.6f * sinf(PI * (i + 1.3f) / 11) + .5f;
            f.ball(V(0, .4f + q * .10f, z), V(.55f, .5f, .75f), 10, 7);
            for (int s = -1; s <= 1; s += 2) {
                vec3 a = V(s * .3f, .5f, z), b = V(s * q * .9f, q * .75f, z + .3f), c = V(s * q * 1.05f, q * 1.6f, z + .5f), d = V(s * q * .55f, q * 2.25f, z + .4f);
                f.capsule(a, b, .26f, .23f, 8), f.capsule(b, c, .23f, .19f, 8), f.capsule(c, d, .19f, .08f, 8);
            }
        }
        f.at(V(0, .9f, 12.6f), 0, [&] {
            f.side({ { -2.2f, -1.2f }, { 3.8f, -1.1f }, { 3.6f, -.4f }, { .6f, 1.2f }, { -1.6f, 1.6f }, { -2.4f, .4f } }, -1.35f, 1.35f, .4f);
            f.paint(V(.16f, .12f, .10f));
            for (int s = -1; s <= 1; s += 2) f.ball(V(s * 1.3f, .35f, -.3f), V(.14f, .42f, .5f), 12, 8);
        });
    }
    if (k == P_ANCHOR) {
        f.paint(RUST);
        f.at(V(0, 0, 0), .4f, [&] {
            f.cyl(V(0, -.6f, 0), V(.8f, 6.4f, 0), .34f, .26f, 12, .05f);
            f.ring(V(.9f, 7.1f, 0), V(0, 0, 1), .62f, .13f, 24, 8);
            f.capsule(V(.65f, 5.4f, -1.9f), V(.65f, 5.4f, 1.9f), .17f, .17f, 10);
            for (int s = -1; s <= 1; s += 2) {
                f.capsule(V(0, -.1f, 0), V(s * 1.9f, .8f, 0), .34f, .27f, 10), f.capsule(V(s * 1.9f, .8f, 0), V(s * 2.6f, 2.5f, 0), .27f, .12f, 10);
                f.taper(V(s * 2.3f, 1.9f, 0), V(.8f, 1.1f, .22f), .3f, 1, 0, .05f);
            }
        });
    }
}

static void all(Builder& b, const World& w) {
    Forge f[5];
    auto put = [&](int m, Forge& q) { b.add(m, q), q = Forge(); };
    for (int c = 0; c < 3; c++) soldier(f[0], c), leg(f[1], f[2], c), put(M_SOLDIER0 + c, f[0]), put(M_THIGH0 + c, f[1]), put(M_SHIN0 + c, f[2]);
    for (int k = 0; k < 5; k++) pack(f[0], k), put(M_PACK0 + k, f[0]);
    for (int k = M_G_RIFLE; k <= M_G_TOOL; k++) gun(f[0], k), put(k, f[0]);
    hands(f[0], f[1]), put(M_HANDR, f[0]), put(M_HANDL, f[1]);
    crab(f[0], f[1], f[2], f[3], f[4]), put(M_CRAB, f[0]), put(M_CRABTUR, f[1]), put(M_CRABGUN, f[2]), put(M_LEGA, f[3]), put(M_LEGB, f[4]);
    skiff(f[0], f[1]), put(M_SKIFF, f[0]), put(M_SKIFFGUN, f[1]);
    ray(f[0], f[1]), put(M_RAY, f[0]), put(M_RAYWING, f[1]);
    shell(f[0]), put(M_SHELL, f[0]);
    beacon(f[0]), put(M_BEACON, f[0]);
    sentry(f[0], f[1]), put(M_SENTRY, f[0]), put(M_SENTRYGUN, f[1]);
    f[0].paint(GRAY), f[0].ball(V(0, 0, 0), V(.055f, .07f, .055f), 12, 8), f[0].own(), f[0].cyl(V(0, -.015f, 0), V(0, .015f, 0), .058f, .058f, 12, 0), put(M_NADE, f[0]);
    f[0].paint(BRONZE, 40), f[0].turned(V(0, 0, -.3f), V(0, 0, .3f), { { 0, 0 }, { .05f, 0 }, { .06f, .4f }, { 0, .6f } }, 10), put(M_ROCKET, f[0]);
    f[0].paint(DARK), f[0].taper(V(0, 0, 0), V(.5f, .12f, .7f), .6f, .7f, .05f, .02f), put(M_DEBRIS, f[0]);
    for (int k = 0; k < P_KINDS; k++) prop(f[0], k), put(M_PROP0 + k, f[0]);
    for (int i = 0; i < SITES; i++) b.add(M_SITE0 + i, w.geo[i].f);
}
}
