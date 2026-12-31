// models.h - soldiers, vehicles, weapons, gloves and what stands about in the basin, in meters, looking along +z (so +x is the figure's left).
#pragma once
#include "world.h"

enum Mesh {
    M_SOLDIER0, M_SOLDIER1, M_SOLDIER2, M_THIGH0, M_THIGH1, M_THIGH2, M_SHIN0, M_SHIN1, M_SHIN2, M_UPARM0, M_UPARM1, M_UPARM2, M_FORE0, M_FORE1, M_FORE2,
    M_PACK0, M_PACK1, M_PACK2, M_PACK3, M_PACK4,
    M_G_RIFLE0, M_G_RIFLE1, M_G_RIFLE2, M_G_SMG, M_G_DMR, M_G_LONG, M_G_HEAVY, M_G_SCATTER, M_G_PISTOL, M_G_TUBE, M_G_TOOL,
    M_A_DOT, M_A_SCOPE, M_A_SUPP,
    M_HANDR, M_HANDL, M_GRIPR, M_GRIPL, M_FIST,
    M_TANK, M_TANKTUR, M_TANKGUN, M_BUGGY, M_BUGGYGUN, M_SHIP, M_FAN, M_APC, M_RAMP, M_APCGUN, M_WHEELS, M_WHEELB,
    M_POINT, M_SENTRY, M_SENTRYGUN, M_NADE, M_ROCKET, M_DEBRIS, M_POD,
    M_PROP0, M_SITE0 = M_PROP0 + P_KINDS, M_COUNT = M_SITE0 + SITES
};
static const int STEPS = 12, POSES = 14, CROWD_LODS = 4; // a whole fighter in one piece, for the crowd: twelve steps, standing, fallen
struct MeshRange {
    u32 first, count;
    float reach;
};
static const vec3 FOREGRIP = { 0, .035f, .27f }; // on every weapon, measured from the grip
static const float RAIL = .098f, OPTIC = .040f;  // how high the rail is above the grip, and the middle of a sight above the rail

namespace models {
static const vec3 GUNM = { .050f, .052f, .057f }, POLY = { .085f, .088f, .092f }, TAN = { .30f, .24f, .16f }, GRAYM = { .20f, .21f, .22f }, BLACK = { .030f, .030f, .032f }, STEELC = { .42f, .43f, .45f }, WHITEP = { .62f, .62f, .60f }, GLOVE = { .055f, .055f, .058f };
static const vec3 CLOTHES[3] = { { .33f, .25f, .15f }, { .17f, .20f, .10f }, { .13f, .155f, .20f } };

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
static Xf nose(vec3 p) { return { V(1, 0, 0), V(0, 0, 1), V(0, -1, 0), p }; } // for lofts that run forward: a ring's y is then forward and its z is down

// ---- soldiers. The body begins at the hip; above the waist it is turned, the left shoulder forward, as one stands behind a rifle
static const float TWIST = -.5f, UPARM = .30f, FOREARM = .28f, THIGH = .44f, SHIN = .50f;
static const vec3 GRIP = { -.12f, .575f, .36f }, ARMAT = { .205f, .535f, -.005f }; // the weapon's grip; the left shoulder before the turn
static const vec3 WRIST_R = { -.036f, -.060f, -.073f }, WRIST_L = { .032f, -.052f, -.073f }; // from the grip, and from FOREGRIP
static Xf twist() { return aimXf(V(0, 0, 0), TWIST); }

static void head(Forge& f, int crew) {
    const Xf old = f.m;
    f.m = mul(old, aimXf(V(0, -.020f, .012f), 0));
    f.paint(crew == 2 ? BLACK * 1.6f : CLOTHES[crew] * .55f, MT_CLOTH);
    f.loft({ { .57f, 0, -.01f, .070f, .068f, 2 }, { .64f, 0, .0f, .062f, .064f, 2 }, { .71f, 0, .01f, .064f, .070f, 2 } }, 14);
    if (crew == 0) { // Halden: a closed heavy helmet with a slit
        f.paint(POLY, MT_GUN);
        f.loft({ { .660f, 0, .028f, .060f, .072f, 2.6f }, { .695f, 0, .020f, .088f, .104f, 2.8f }, { .800f, 0, .008f, .108f, .124f, 2.8f } }, 18);
        f.own();
        f.loft({ { .795f, 0, -.004f, .117f, .134f, 2.7f }, { .850f, 0, -.006f, .120f, .137f, 2.7f }, { .897f, 0, -.008f, .106f, .122f, 2.6f }, { .930f, 0, -.010f, .074f, .090f, 2.4f }, { .944f, 0, -.010f, .030f, .040f, 2 } }, 20);
        f.plate(V(0, .708f, .122f), .150f, .074f, .032f, 1.22f, .050f, .007f); // jaw
        f.plate(V(0, .826f, .137f), .205f, .036f, .030f, .95f, .058f, .007f);  // brow
        f.box(V(0, .925f, -.02f), V(.034f, .022f, .17f), .007f);
        f.plate(V(0, .745f, -.122f), .20f, .11f, .024f, 1, -.05f, .008f);
        f.paint(V(.55f, .26f, .03f), MT_GLASS);
        f.plate(V(0, .782f, .124f), .186f, .042f, .020f, 1, .056f, .004f);
        f.paint(BLACK, MT_GUN);
        for (int i = -1; i <= 1; i++) f.box(V(i * .026f, .700f, .140f - abs(i) * .009f), V(.013f, .034f, .008f), .002f);
        f.both([&](float s) {
            f.paint(GRAYM, MT_GUN);
            f.cyl(V(s * .100f, .772f, -.012f), V(s * .130f, .772f, -.012f), .043f, .036f, 14, .006f);
            f.paint(STEELC, MT_STEEL);
            f.cyl(V(s * .128f, .772f, -.012f), V(s * .135f, .772f, -.012f), .016f, .014f, 8, .002f);
        });
    } else if (crew == 1) { // Verdant: open helmet, goggles, mask
        f.paint(CLOTHES[1] * .7f, MT_CLOTH);
        f.loft({ { .660f, 0, .022f, .050f, .064f, 2.2f }, { .695f, 0, .018f, .076f, .096f, 2.3f }, { .745f, 0, .012f, .086f, .108f, 2.3f }, { .800f, 0, .006f, .090f, .110f, 2.3f }, { .850f, 0, .0f, .086f, .100f, 2.2f } }, 18);
        f.paint(TAN * .8f, MT_BURLAP); // a scarf
        f.loft({ { .572f, 0, .010f, .108f, .098f, 2.2f }, { .610f, 0, .016f, .104f, .100f, 2.2f }, { .652f, 0, .018f, .080f, .086f, 2.2f } }, 14);
        f.own();
        f.loft({ { .800f, 0, -.010f, .112f, .130f, 2.4f }, { .850f, 0, -.010f, .117f, .135f, 2.4f }, { .895f, 0, -.012f, .103f, .120f, 2.3f }, { .930f, 0, -.014f, .070f, .086f, 2.2f }, { .943f, 0, -.014f, .026f, .036f, 2 } }, 20);
        f.plate(V(0, .772f, -.118f), .190f, .080f, .024f, 1, -.045f, .008f);
        f.both([&](float s) {
            f.own();
            f.box(V(s * .106f, .782f, -.034f), V(.022f, .066f, .10f), .009f);
            f.paint(BLACK, MT_RUBBER);
            f.cyl(V(s * .084f, .752f, -.004f), V(s * .114f, .752f, -.004f), .036f, .032f, 14, .006f); // headset
            f.box(V(s * .118f, .832f, -.004f), V(.010f, .016f, .12f), .002f);
            f.paint(CLOTHES[1] * .4f, MT_CLOTH);
            f.beam(V(s * .100f, .770f, .036f), V(s * .034f, .664f, .068f), .013f, .005f, .001f); // chin strap
        });
        f.paint(BLACK, MT_RUBBER);
        f.plate(V(0, .776f, .110f), .172f, .064f, .034f, 1, .046f, .009f);
        f.path({ V(.092f, .742f, .02f), V(.070f, .712f, .085f), V(.022f, .706f, .118f) }, .0042f, 6);
        f.paint(V(.10f, .20f, .10f), MT_GLASS);
        f.plate(V(0, .777f, .122f), .150f, .044f, .018f, 1, .040f, .005f);
        f.paint(GUNM, MT_GUN);
        f.box(V(0, .872f, .118f), V(.036f, .040f, .026f), .005f), f.box(V(0, .888f, .134f), V(.022f, .020f, .024f), .004f);
        f.box(V(0, .862f, -.146f), V(.070f, .044f, .024f), .006f);
    } else { // Accord: a sealed helmet with a full visor
        f.paint(POLY, MT_GUN);
        f.loft({ { .655f, 0, .012f, .064f, .074f, 2.3f }, { .700f, 0, .008f, .092f, .106f, 2.4f }, { .780f, 0, -.004f, .108f, .118f, 2.4f } }, 18);
        f.own();
        f.loft({ { .770f, 0, -.020f, .112f, .112f, 2.3f }, { .835f, 0, -.018f, .117f, .120f, 2.3f }, { .890f, 0, -.018f, .102f, .110f, 2.2f }, { .928f, 0, -.020f, .068f, .080f, 2.1f }, { .942f, 0, -.022f, .024f, .034f, 2 } }, 20);
        f.box(V(0, .912f, -.012f), V(.042f, .030f, .16f), .010f);
        f.plate(V(0, .690f, .106f), .130f, .056f, .030f, 1.2f, .046f, .008f);
        f.plate(V(0, .735f, -.112f), .180f, .10f, .022f, 1, -.045f, .008f);
        f.paint(V(.05f, .10f, .17f), MT_GLASS);
        f.ball(V(0, .790f, .030f), V(.097f, .078f, .104f), 22, 14);
        f.both([&](float s) {
            f.own();
            f.box(V(s * .112f, .775f, -.018f), V(.020f, .080f, .11f), .008f);
            f.own(MT_GLOW);
            f.box(V(s * .1215f, .790f, -.018f), V(.004f, .010f, .050f), .001f);
        });
        f.paint(BLACK, MT_GUN);
        f.pipe(V(.112f, .82f, -.060f), V(.116f, .99f, -.085f), .0032f, 5);
    }
    f.m = old;
}
static void soldier(Forge& f, int crew) {
    const vec3 cl = CLOTHES[crew];
    const float wide = crew == 0 ? 1.06f : crew == 2 ? .95f : 1;
    f.paint(cl, MT_CAMO);
    f.loft({ { -.125f, 0, 0, .070f, .070f, 2.2f }, { -.085f, 0, -.004f, .135f, .102f, 2.5f }, { -.02f, 0, -.004f, .162f, .118f, 2.6f }, { .06f, 0, 0, .156f, .114f, 2.5f }, { .125f, 0, 0, .152f, .110f, 2.4f }, { .160f, 0, 0, .134f, .096f, 2.2f } }, 20);
    f.paint(GUNM, MT_CLOTH);
    f.loft({ { .050f, 0, 0, .165f, .123f, 2.7f }, { .098f, 0, 0, .161f, .120f, 2.7f } }, 20);
    f.paint(GRAYM, MT_GUN);
    f.box(V(0, .074f, .124f), V(.050f, .036f, .014f), .004f);
    f.both([&](float s) { // on the belt: magazines in front, a bag and a bottle behind
        f.paint(cl * .62f, MT_CLOTH);
        f.at(V(s * .100f, .040f, .124f), s * .35f, [&] { f.box(V(0, 0, 0), V(.056f, .096f, .042f), .009f), f.box(V(0, .036f, .004f), V(.060f, .034f, .044f), .006f); });
        f.at(V(s * .158f, .030f, .046f), s * 1.25f, [&] { f.box(V(0, 0, 0), V(.060f, .092f, .046f), .010f), f.box(V(0, .036f, .004f), V(.064f, .030f, .048f), .006f); });
        f.at(V(s * .110f, .028f, -.128f), PI - s * .3f, [&] { f.box(V(0, 0, 0), V(.105f, .110f, .062f), .014f), f.box(V(0, .030f, .006f), V(.110f, .050f, .062f), .010f); });
    });
    const Xf old = f.m;
    f.m = mul(old, twist());
    f.paint(cl, MT_CAMO);
    f.loft({ { .115f, 0, 0, .154f, .112f, 2.4f }, { .220f, 0, 0, .160f * wide, .116f, 2.4f }, { .340f, 0, 0, .180f * wide, .122f, 2.5f }, { .460f, 0, -.004f, .194f * wide, .124f, 2.6f }, { .535f, 0, -.008f, .182f * wide, .106f, 2.5f }, { .585f, 0, -.010f, .120f, .080f, 2.2f }, { .620f, 0, -.008f, .072f, .066f, 2 } }, 22);
    f.paint(crew == 1 ? cl * .55f : GUNM * 1.2f, MT_CLOTH); // the carrier
    f.loft({ { .140f, 0, 0, .170f * wide, .126f, 2.7f }, { .330f, 0, 0, .189f * wide, .134f, 2.8f }, { .455f, 0, -.002f, .186f * wide, .134f, 2.9f }, { .505f, 0, -.004f, .150f * wide, .120f, 2.8f } }, 22);
    f.own(); // plates
    f.plate(V(0, .412f, .140f), .285f * wide, .195f, .044f, .80f, .034f, .014f);
    f.plate(V(0, .400f, -.142f), .290f * wide, .220f, .040f, .84f, -.030f, .014f);
    f.own(MT_ARMOR, .78f);
    if (crew != 1) f.plate(V(0, .262f, .132f), .225f * wide, .086f, .034f, 1.10f, .034f, .010f);
    f.both([&](float s) {
        f.own(MT_ARMOR, .78f);
        f.at(V(s * .184f * wide, .290f, 0), s * PI / 2, [&] { f.taper(V(0, 0, 0), V(.150f, .140f, .026f), .85f, 1, 0, .009f); });
        f.paint(GUNM, MT_CLOTH);
        f.beam(V(s * .100f, .490f, .140f), V(s * .092f, .592f, .040f), .052f, .020f, .005f), f.beam(V(s * .092f, .592f, .044f), V(s * .092f, .592f, -.050f), .052f, .020f, .005f), f.beam(V(s * .092f, .592f, -.046f), V(s * .100f, .490f, -.136f), .052f, .020f, .005f);
        f.paint(GRAYM, MT_GUN);
        f.box(V(s * .103f, .508f, .136f), V(.044f, .024f, .014f), .003f);
    });
    if (crew == 0) { // a high collar
        f.own();
        f.loft({ { .560f, 0, -.004f, .128f, .104f, 2.6f }, { .640f, 0, -.004f, .142f, .122f, 2.6f }, { .640f, 0, -.004f, .128f, .108f, 2.6f }, { .560f, 0, -.004f, .116f, .092f, 2.6f } }, 20, false);
    } else if (crew == 1) { // magazines across the belly
        for (int i = -1; i <= 1; i++) {
            f.paint(cl * .62f, MT_CLOTH);
            f.box(V(i * .068f, .250f, .146f - abs(i) * .008f), V(.060f, .110f, .038f), .009f);
            f.paint(GUNM, MT_GUN);
            f.box(V(i * .068f, .312f, .146f - abs(i) * .008f), V(.046f, .040f, .022f), .005f);
        }
    } else {
        f.own(MT_GLOW);
        f.box(V(.074f, .455f, .162f), V(.040f, .006f, .006f), .001f);
    }
    f.paint(GUNM, MT_GUN); // radio
    f.box(V(.118f, .400f, .166f - .020f), V(.044f, .086f, .034f), .006f);
    f.path({ V(.128f, .440f, .150f), V(.150f, .540f, .120f), V(.150f, .600f, .060f) }, .0045f, 5);
    f.pipe(V(.106f, .440f, .150f), V(.110f, .530f, .152f), .0050f, 6);
    f.paint(WHITEP, MT_PLAIN);
    f.stencil(crew == 0 ? "H" : crew == 1 ? "V" : "A", V(-.014f, .420f, .1605f), V(1, 0, 0), V(0, 1, 0), .046f);
    f.m = old;
    head(f, crew);
}
static void limbs(Forge& t, Forge& s, Forge& u, Forge& a, int crew) { // thigh, shin, upper arm, forearm. They hang down from their joint; +x is the outside
    const vec3 cl = CLOTHES[crew];
    const float k = crew == 0 ? 1.06f : crew == 2 ? .95f : 1;
    t.paint(cl, MT_CAMO);
    t.loft({ { -.475f, 0, .002f, .040f, .044f, 2 }, { -.440f, 0, .004f, .066f * k, .070f * k, 2.2f }, { -.340f, 0, .004f, .070f * k, .076f * k, 2.2f }, { -.180f, 0, 0, .084f * k, .094f * k, 2.3f }, { -.040f, 0, -.004f, .092f * k, .104f * k, 2.3f }, { .040f, 0, -.004f, .074f * k, .086f * k, 2.2f } }, 16);
    t.own();
    t.at(V(0, -.195f, .100f * k), 0, [&] { t.plate(V(0, 0, 0), .124f, .200f, .022f, 1.10f, .026f, .008f); }, -.09f);
    t.paint(cl * .62f, MT_CLOTH);
    t.box(V(.092f * k, -.200f, -.006f), V(.046f, .140f, .100f), .012f), t.box(V(.095f * k, -.148f, -.006f), V(.050f, .044f, .106f), .008f);
    t.paint(GUNM, MT_CLOTH);
    t.loft({ { -.262f, 0, 0, .083f * k, .092f * k, 2.3f }, { -.240f, 0, 0, .085f * k, .094f * k, 2.3f } }, 16);
    s.paint(cl, MT_CAMO);
    s.loft({ { -.330f, 0, -.004f, .052f * k, .058f * k, 2 }, { -.300f, 0, -.004f, .066f * k, .074f * k, 2.2f }, { -.160f, 0, -.010f, .066f * k, .076f * k, 2.2f }, { -.040f, 0, -.002f, .062f * k, .068f * k, 2.2f }, { .035f, 0, 0, .050f * k, .056f * k, 2 } }, 16);
    s.own(); // knee and shin
    s.plate(V(0, .005f, .076f), .116f, .110f, .032f, .84f, .032f, .012f);
    s.plate(V(0, -.165f, .076f), .112f, .200f, .020f, 1.12f, .032f, .007f);
    s.paint(GUNM, MT_CLOTH);
    s.loft({ { -.052f, 0, 0, .068f * k, .074f * k, 2.2f }, { -.032f, 0, 0, .068f * k, .074f * k, 2.2f } }, 14);
    s.paint(BLACK * 1.5f, MT_CLOTH); // boots
    s.loft({ { -.450f, 0, .004f, .050f, .070f, 2.6f }, { -.400f, 0, -.004f, .052f, .066f, 2.4f }, { -.330f, 0, -.006f, .056f, .064f, 2.2f }, { -.285f, 0, -.006f, .061f, .069f, 2.2f } }, 14);
    s.side({ { -.082f, -.478f }, { .165f, -.478f }, { .182f, -.452f }, { .150f, -.418f }, { .060f, -.385f }, { -.060f, -.385f }, { -.088f, -.430f } }, -.050f, .050f, .016f);
    s.paint(BLACK, MT_RUBBER);
    s.side({ { -.094f, -.500f }, { .150f, -.500f }, { .192f, -.482f }, { .186f, -.466f }, { -.092f, -.466f } }, -.056f, .056f, .006f);
    for (int i = 0; i < 4; i++) s.box(V(0, -.330f - i * .022f, .064f - i * .001f), V(.052f, .006f, .012f), .002f); // laces
    u.paint(cl, MT_CAMO);
    u.loft({ { -.330f, 0, 0, .032f, .034f, 2 }, { -.295f, 0, 0, .051f * k, .054f * k, 2.1f }, { -.180f, 0, 0, .059f * k, .063f * k, 2.1f }, { -.060f, 0, 0, .066f * k, .070f * k, 2.2f }, { .020f, 0, 0, .060f * k, .066f * k, 2.1f }, { .055f, -.006f, 0, .032f, .036f, 2 } }, 14);
    u.own(); // the shoulder plate
    const float w = crew == 0 ? 1.22f : crew == 2 ? 1.0f : .9f;
    u.at(V(.080f * k, -.030f, 0), PI / 2, [&] { u.plate(V(0, 0, 0), .150f * w, .150f * w, .022f, .74f, .046f * w * w, .008f); }, .20f);
    if (crew == 0) u.at(V(.080f, -.140f, 0), PI / 2, [&] { u.plate(V(0, 0, 0), .152f, .070f, .020f, 1, .048f, .007f); });
    u.paint(crew == 1 ? cl * .4f : GUNM, MT_RUBBER);
    u.ball(V(.008f, -.296f, -.030f), V(.046f, .058f, .036f), 12, 8);
    a.paint(cl, MT_CAMO);
    a.loft({ { -.235f, 0, 0, .035f, .036f, 2.1f }, { -.140f, 0, 0, .047f * k, .049f * k, 2.1f }, { -.040f, 0, 0, .055f * k, .056f * k, 2.1f }, { .030f, 0, 0, .044f * k, .046f * k, 2 } }, 14);
    a.own(MT_ARMOR, .85f);
    a.at(V(.053f * k, -.115f, 0), PI / 2, [&] { a.plate(V(0, 0, 0), .078f, .150f, .016f, 1.15f, .021f, .006f); }, -.08f);
    a.paint(GLOVE, MT_CLOTH);
    a.loft({ { -.292f, 0, 0, .027f, .030f, 2.2f }, { -.250f, 0, 0, .034f, .036f, 2.2f }, { -.205f, 0, 0, .040f, .041f, 2.2f } }, 14);
}
static void pack(Forge& f, int job) { // what each trade carries; in the turned frame of the chest
    const Xf old = f.m;
    f.m = mul(old, twist());
    const float z = -.166f;
    if (job == 0) { // recon: a slim radio, folded whips, a rolled net
        f.paint(POLY, MT_GUN);
        f.box(V(0, .400f, z - .030f), V(.200f, .240f, .062f), .014f);
        f.paint(GUNM, MT_TECH);
        f.box(V(0, .420f, z - .063f), V(.150f, .150f, .010f), .003f);
        f.paint(BLACK, MT_GUN);
        f.pipe(V(-.075f, .500f, z - .030f), V(-.105f, 1.04f, z - .090f), .0045f, 5), f.pipe(V(-.045f, .500f, z - .030f), V(-.050f, .84f, z - .070f), .0045f, 5);
        f.paint(TAN * .7f, MT_BURLAP);
        f.cyl(V(-.140f, .250f, z - .042f), V(.140f, .250f, z - .042f), .046f, .046f, 14, .012f);
    } else if (job == 1) { // airborne: two burners with intakes
        f.paint(GUNM, MT_GUN);
        f.box(V(0, .410f, z - .024f), V(.170f, .260f, .052f), .014f);
        f.both([&](float s) {
            f.own();
            f.loft({ { .270f, s * .092f, z - .062f, .056f, .056f, 2.4f }, { .400f, s * .092f, z - .066f, .064f, .064f, 2.6f }, { .520f, s * .092f, z - .056f, .058f, .054f, 2.6f }, { .560f, s * .092f, z - .046f, .042f, .036f, 2.4f } }, 16);
            f.paint(BLACK, MT_GUN);
            f.box(V(s * .092f, .546f, z - .070f), V(.070f, .030f, .044f), .006f);
            f.paint(STEELC * .7f, MT_STEEL);
            f.turned(V(s * .092f, .275f, z - .062f), V(s * .098f, .175f, z - .078f), { { .036f, 0 }, { .040f, .03f }, { .056f, .10f }, { .050f, .10f }, { .034f, .03f }, { 0, .03f } }, 16);
            f.own(MT_ARMOR, .8f);
            f.at(V(s * .158f, .410f, z - .070f), s * .5f, [&] { f.side({ { -.045f, .14f }, { .030f, .11f }, { .030f, -.12f }, { -.070f, -.17f } }, -.007f, .007f, .003f); });
        });
    } else if (job == 2) { // medic: a pale case with a cross, bottles below
        f.paint(WHITEP, MT_ARMOR);
        f.box(V(0, .425f, z - .046f), V(.250f, .230f, .092f), .020f);
        f.paint(V(.10f, .85f, .62f), MT_GLOW);
        f.box(V(0, .430f, z - .093f), V(.022f, .084f, .006f), .001f), f.box(V(0, .430f, z - .093f), V(.084f, .022f, .006f), .001f);
        f.both([&](float s) {
            f.paint(V(.10f, .36f, .33f), MT_ARMOR);
            f.capsule(V(s * .070f, .235f, z - .046f), V(s * .070f, .300f, z - .046f), .038f, .038f, 12);
            f.paint(GUNM, MT_CLOTH);
            f.box(V(s * .090f, .425f, z - .047f), V(.026f, .236f, .097f), .006f);
        });
    } else if (job == 3) { // engineer: a tool chest, a coil of cable, a folded sentry leg
        f.paint(V(.62f, .40f, .06f), MT_ARMOR);
        f.box(V(0, .385f, z - .056f), V(.270f, .220f, .110f), .016f);
        f.paint(BLACK, MT_GUN);
        f.box(V(0, .445f, z - .058f), V(.276f, .014f, .114f), .004f), f.box(V(-.07f, .445f, z - .114f), V(.030f, .040f, .008f), .002f), f.box(V(.07f, .445f, z - .114f), V(.030f, .040f, .008f), .002f);
        f.ring(V(0, .345f, z - .118f), V(0, 0, 1), .046f, .011f, 18, 7), f.ring(V(0, .345f, z - .132f), V(0, 0, 1), .042f, .010f, 18, 7);
        f.paint(STEELC * .8f, MT_STEEL);
        f.pipe(V(.162f, .270f, z - .040f), V(.162f, .640f, z - .040f), .011f, 8), f.box(V(.162f, .650f, z - .040f), V(.030f, .060f, .022f), .005f);
    } else { // heavy: an ammunition drum and big shoulders
        f.paint(POLY, MT_GUN);
        f.box(V(0, .400f, z - .030f), V(.250f, .280f, .064f), .016f);
        f.own(MT_ARMOR, .8f);
        f.cyl(V(-.118f, .390f, z - .104f), V(.118f, .390f, z - .104f), .100f, .100f, 20, .014f);
        f.paint(STEELC * .7f, MT_STEEL);
        for (int i = -1; i <= 1; i++) f.ring(V(i * .075f, .390f, z - .104f), V(1, 0, 0), .101f, .0055f, 20, 5);
        f.both([&](float s) {
            f.own();
            f.at(V(s * .212f, .592f, -.010f), s * PI / 2, [&] { f.taper(V(0, 0, 0), V(.215f, .052f, .150f), .84f, .70f, -.02f, .016f); }, -.28f);
        });
    }
    f.m = old;
}

// ---- weapons: the grip is at the origin, the right side is -x
static void grip(Forge& f) {
    f.paint(BLACK * 1.3f, MT_RUBBER);
    f.side({ { -.034f, -.080f }, { .008f, -.084f }, { .022f, .034f }, { -.016f, .034f } }, -.0150f, .0150f, .006f);
    f.paint(GUNM, MT_GUN);
    f.path({ V(0, .020f, .024f), V(0, -.012f, .034f), V(0, -.012f, .074f), V(0, .020f, .086f) }, .0034f, 6);
    f.paint(STEELC * .6f, MT_STEEL);
    f.beam(V(0, .022f, .048f), V(0, -.004f, .044f), .0050f, .0060f, .001f);
}
static void magazine(Forge& f, float z, float y, int n, float bend, float wide, float deep, vec3 col) { // curved, ribbed, going down from y
    const Xf old = f.m;
    f.m = mul(f.m, Xf{ V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, y, z) });
    for (int i = 0; i < n; i++) {
        f.paint(col, MT_GUN);
        f.box(V(0, -.011f, 0), V(wide, .0235f, deep), .003f);
        if (i) f.box(V(0, -.011f, 0), V(wide + .0024f, .006f, deep - .014f), .001f);
        f.m = mul(f.m, aimXf(V(0, -.022f, 0), 0, bend));
    }
    f.paint(BLACK, MT_RUBBER);
    f.box(V(0, -.004f, 0), V(wide + .004f, .011f, deep + .005f), .003f);
    f.m = old;
}
static void barrel(Forge& f, float y, float z0, float z1, float r, int brake = 1) {
    f.paint(STEELC * .35f, MT_STEEL);
    f.muzzle(V(0, y, z0), V(0, y, z1 - .005f), r, r * .55f, 14);
    f.paint(GUNM, MT_GUN);
    if (!brake) return;
    const float b = z1 - .062f;
    f.muzzle(V(0, y, b), V(0, y, z1), r * 1.65f, r * .7f, 14);
    f.paint(BLACK, MT_GUN);
    for (int i = 0; i < 3; i++)
        for (int s = -1; s <= 1; s += 2) f.box(V(s * r * 1.45f, y + .001f, b + .014f + i * .015f), V(r * .6f, r * 1.3f, .007f), .001f);
}
static void handguard(Forge& f, float z0, float z1, float y0, float y1, float w, bool own) { // the hand holds it round z .27
    if (own) f.own(MT_GUN);
    else f.paint(POLY, MT_GUN);
    const float zm = (z0 + z1) / 2, l = z1 - z0;
    f.side({ { z0, y0 }, { z1 - .012f, y0 + .004f }, { z1, y0 + .016f }, { z1, y1 - .004f }, { z1 - .008f, y1 }, { z0, y1 } }, -w / 2, w / 2, .0055f);
    f.paint(BLACK, MT_GUN);
    const int n = (int)(l / .034f);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < n; i++) f.box(V(s * (w / 2 - .0010f), y1 - .017f, zm + (i - (n - 1) / 2.0f) * .034f), V(.004f, .010f, .022f), .0015f);
}
static void bipod(Forge& f, float z, float y, bool down = false) {
    f.paint(GUNM, MT_STEEL);
    f.box(V(0, y, z), V(.030f, .016f, .022f), .003f);
    for (int s = -1; s <= 1; s += 2) f.beam(V(s * .013f, y - .004f, z), down ? V(s * .10f, y - .20f, z + .03f) : V(s * .015f, y - .010f, z - .16f), .008f, .008f, .002f);
}
static void stock(Forge& f, float back, float lo, float hi, bool own) { // a frame with an open middle, a cheek rest and a pad
    f.paint(GUNM, MT_GUN);
    f.cyl(V(0, .066f, -.07f), V(0, .066f, back + .03f), .0135f, .0135f, 12, .002f);
    if (own) f.own(MT_GUN);
    else f.paint(POLY, MT_GUN);
    f.side({ { -.115f, .058f }, { back + .02f, .050f }, { back, .056f }, { back, hi }, { -.120f, hi - .004f } }, -.0150f, .0150f, .005f);
    f.beam(V(0, .054f, -.125f), V(0, lo + .012f, back + .014f), .020f, .014f, .003f), f.box(V(0, (lo + hi) / 2, back + .010f), V(.026f, hi - lo, .022f), .005f);
    f.paint(BLACK, MT_RUBBER);
    f.box(V(0, (lo + hi) / 2, back - .006f), V(.031f, hi - lo + .006f, .014f), .005f);
}
static void gun(Forge& f, int m) {
    grip(f);
    auto port = [&](float z, float y, float w) { // where the cases fly out, and the handle
        f.paint(STEELC * .55f, MT_STEEL);
        f.box(V(-w - .0006f, y, z), V(.003f, .015f, .046f), .001f);
        f.paint(GUNM, MT_GUN);
        f.box(V(-w - .003f, y - .013f, z), V(.006f, .006f, .052f), .001f), f.cyl(V(-w, y + .004f, z - .046f), V(-w - .020f, y + .004f, z - .046f), .0045f, .0055f, 8, .001f);
        f.box(V(w + .002f, .032f, .012f), V(.005f, .007f, .018f), .001f);
    };
    if (m == M_G_RIFLE0) { // Halden: square and thick
        f.paint(GUNM, MT_GUN);
        f.side({ { -.085f, .026f }, { .140f, .026f }, { .150f, .092f }, { -.080f, .092f }, { -.100f, .072f } }, -.0220f, .0220f, .005f);
        f.own(MT_GUN);
        f.side({ { -.030f, .056f }, { .100f, .056f }, { .125f, .088f }, { -.060f, .088f } }, -.0240f, .0240f, .0025f);
        handguard(f, .145f, .400f, .012f, .090f, .0460f, false);
        f.own(MT_GUN);
        f.side({ { .345f, .020f }, { .405f, .030f }, { .405f, .088f }, { .355f, .088f } }, -.0250f, .0250f, .004f);
        barrel(f, .062f, .39f, .575f, .0115f);
        f.paint(GUNM, MT_GUN);
        f.rail(RAIL, -.075f, .395f);
        magazine(f, .100f, .030f, 6, -.085f, .0270f, .062f, POLY * .8f);
        stock(f, -.225f, -.022f, .092f, true);
        port(.030f, .066f, .0235f);
    } else if (m == M_G_RIFLE1) { // Verdant: short, the magazine behind the grip
        f.paint(CLOTHES[1] * .9f, MT_GUN);
        f.side({ { -.225f, -.022f }, { -.060f, .012f }, { .020f, .024f }, { .150f, .024f }, { .165f, .088f }, { -.200f, .090f }, { -.232f, .080f } }, -.0205f, .0205f, .006f);
        f.own(MT_GUN);
        f.side({ { -.190f, .050f }, { -.060f, .056f }, { -.045f, .084f }, { -.190f, .084f } }, -.0225f, .0225f, .0025f);
        handguard(f, .160f, .345f, .012f, .086f, .0430f, false);
        barrel(f, .060f, .34f, .500f, .0100f);
        f.paint(GUNM, MT_GUN);
        f.rail(RAIL, -.050f, .340f);
        f.box(V(0, .091f, .145f), V(.013f, .008f, .39f), .002f);
        magazine(f, -.115f, .004f, 6, -.070f, .0250f, .056f, BLACK * 1.6f);
        f.paint(BLACK, MT_RUBBER);
        f.box(V(0, .030f, -.236f), V(.034f, .118f, .016f), .006f);
        port(-.120f, .064f, .0220f);
    } else if (m == M_G_RIFLE2) { // Accord: long, smooth, a shrouded barrel
        f.paint(GRAYM * 1.6f, MT_GUN);
        f.side({ { -.090f, .028f }, { .150f, .022f }, { .180f, .080f }, { .120f, .092f }, { -.070f, .092f }, { -.105f, .070f } }, -.0200f, .0200f, .008f);
        handguard(f, .165f, .420f, .014f, .084f, .0430f, true);
        f.paint(GUNM, MT_GUN);
        f.muzzle(V(0, .062f, .405f), V(0, .062f, .600f), .0185f, .0065f, 16);
        for (int i = 0; i < 4; i++) f.ring(V(0, .062f, .450f + i * .036f), V(0, 0, 1), .0186f, .0016f, 16, 5);
        f.rail(RAIL, -.070f, .410f);
        f.box(V(0, .091f, .17f), V(.013f, .008f, .48f), .002f);
        magazine(f, .100f, .028f, 5, -.02f, .0240f, .058f, GRAYM);
        f.own(MT_GLOW);
        f.box(V(.0205f, .050f, .080f), V(.002f, .005f, .050f), .0005f), f.box(V(-.0205f, .050f, .110f), V(.002f, .005f, .030f), .0005f);
        stock(f, -.230f, -.010f, .092f, false);
        port(.020f, .070f, .0212f);
    } else if (m == M_G_SMG) {
        f.paint(GUNM, MT_GUN);
        f.side({ { -.080f, .026f }, { .170f, .026f }, { .175f, .092f }, { -.080f, .092f } }, -.0200f, .0200f, .006f);
        handguard(f, .175f, .330f, .012f, .086f, .0420f, true);
        barrel(f, .062f, .325f, .420f, .0100f, 0);
        f.muzzle(V(0, .062f, .33f), V(0, .062f, .425f), .0175f, .0065f, 14);
        f.rail(RAIL, -.070f, .320f);
        magazine(f, .108f, .030f, 7, -.030f, .0220f, .036f, BLACK * 1.6f);
        f.paint(POLY, MT_GUN); // a wire stock
        for (int s = -1; s <= 1; s += 2) f.beam(V(s * .012f, .078f, -.07f), V(s * .012f, .070f, -.215f), .006f, .009f, .002f);
        f.paint(BLACK, MT_RUBBER);
        f.box(V(0, .040f, -.222f), V(.032f, .090f, .016f), .005f);
        port(.020f, .066f, .0205f);
    } else if (m == M_G_DMR) {
        f.paint(TAN * .75f, MT_GUN);
        f.side({ { -.090f, .026f }, { .150f, .024f }, { .165f, .092f }, { -.080f, .092f }, { -.105f, .070f } }, -.0215f, .0215f, .006f);
        handguard(f, .160f, .450f, .012f, .086f, .0440f, false);
        f.own(MT_GUN);
        f.box(V(0, .066f, .425f), V(.0475f, .028f, .030f), .003f);
        barrel(f, .062f, .44f, .720f, .0110f);
        f.paint(GUNM, MT_GUN);
        f.rail(RAIL, -.075f, .440f);
        f.box(V(0, .091f, .18f), V(.013f, .008f, .50f), .002f);
        magazine(f, .105f, .028f, 4, 0, .0270f, .074f, POLY * .8f);
        bipod(f, .420f, .006f);
        stock(f, -.240f, -.024f, .096f, false);
        port(.030f, .066f, .0225f);
    } else if (m == M_G_LONG) {
        f.paint(TAN * .62f, MT_GUN);
        f.side({ { -.110f, .064f }, { -.080f, .020f }, { .130f, .014f }, { .440f, .022f }, { .450f, .052f }, { -.090f, .066f } }, -.0230f, .0230f, .007f);
        f.paint(GUNM, MT_GUN);
        f.side({ { -.100f, .056f }, { .200f, .056f }, { .215f, .080f }, { .190f, .092f }, { -.090f, .092f } }, -.0190f, .0190f, .005f);
        f.rail(RAIL, -.090f, .210f, .019f);
        f.paint(STEELC * .30f, MT_STEEL);
        f.muzzle(V(0, .072f, .20f), V(0, .072f, .870f), .0130f, .0065f, 14);
        for (int i = 0; i < 6; i++) f.box(V(0, .072f, .30f + i * .06f), V(.0275f, .004f, .045f), .001f);
        f.paint(GUNM, MT_GUN);
        f.box(V(0, .072f, .845f), V(.038f, .026f, .075f), .005f);
        f.paint(BLACK, MT_GUN);
        for (int i = 0; i < 3; i++) f.box(V(0, .072f, .825f + i * .020f), V(.0395f, .014f, .009f), .001f);
        f.paint(GUNM, MT_GUN); // scope
        f.turned(V(0, .138f, -.115f), V(0, .138f, .215f), { { .016f, 0 }, { .021f, 0 }, { .021f, .045f }, { .0145f, .065f }, { .0145f, .22f }, { .0255f, .265f }, { .0255f, .33f }, { .021f, .33f } }, 20);
        f.cyl(V(0, .150f, .050f), V(0, .168f, .050f), .0115f, .0105f, 12, .002f), f.cyl(V(-.012f, .138f, .050f), V(-.030f, .138f, .050f), .0110f, .0100f, 12, .002f);
        for (float z : { -.010f, .095f }) f.box(V(0, .116f, z), V(.022f, .032f, .020f), .004f);
        f.paint(V(.05f, .16f, .20f), MT_GLASS);
        f.cyl(V(0, .138f, .206f), V(0, .138f, .210f), .0225f, .0225f, 18, 0), f.cyl(V(0, .138f, -.112f), V(0, .138f, -.108f), .018f, .018f, 18, 0);
        magazine(f, .108f, .022f, 3, 0, .0270f, .080f, GUNM);
        bipod(f, .420f, .016f);
        f.paint(STEELC * .7f, MT_STEEL); // bolt
        f.cyl(V(-.018f, .072f, -.030f), V(-.046f, .052f, -.038f), .0045f, .0045f, 8, 0), f.ball(V(-.050f, .049f, -.039f), V(.009f, .009f, .009f), 10, 7);
        f.paint(TAN * .62f, MT_GUN);
        f.side({ { -.100f, .064f }, { -.100f, .034f }, { -.215f, -.028f }, { -.240f, -.026f }, { -.240f, .066f } }, -.0170f, .0170f, .006f);
        f.box(V(0, .082f, -.170f), V(.024f, .026f, .100f), .008f);
        f.paint(BLACK, MT_RUBBER);
        f.box(V(0, .022f, -.248f), V(.034f, .104f, .016f), .005f);
    } else if (m == M_G_HEAVY) {
        f.paint(GUNM, MT_GUN);
        f.side({ { -.110f, .024f }, { .190f, .024f }, { .200f, .094f }, { -.100f, .094f }, { -.120f, .076f } }, -.0290f, .0290f, .006f);
        f.own(MT_GUN);
        f.box(V(0, .084f, .040f), V(.050f, .018f, .230f), .005f);
        handguard(f, .195f, .400f, .012f, .082f, .0470f, false);
        f.paint(GUNM, MT_GUN); // the jacket and what cools it
        f.muzzle(V(0, .064f, .38f), V(0, .064f, .600f), .0210f, .012f, 16);
        f.paint(BLACK, MT_GUN);
        for (int i = 0; i < 6; i++)
            for (int a = 0; a < 6; a++) f.box(V(cosf(a * PI / 3) * .0205f, .064f + sinf(a * PI / 3) * .0205f, .415f + i * .028f), V(.006f, .006f, .016f), .001f);
        barrel(f, .064f, .58f, .700f, .0120f);
        f.paint(GUNM, MT_GUN);
        f.rail(RAIL, -.090f, .180f);
        f.own(MT_GUN, .8f); // the box with the belt
        f.box(V(.004f, -.048f, .118f), V(.082f, .106f, .120f), .010f);
        f.paint(V(.50f, .34f, .12f), MT_STEEL);
        for (int i = 0; i < 6; i++) f.cyl(V(.020f + i * .004f, .012f + i * .009f, .092f), V(.020f + i * .004f, .012f + i * .009f, .140f), .0046f, .0030f, 8, .001f);
        bipod(f, .400f, .004f);
        f.path({ V(-.028f, .092f, .165f), V(-.050f, .128f, .170f), V(-.050f, .128f, .245f) }, .0065f, 8);
        stock(f, -.235f, -.030f, .094f, false);
        port(.030f, .062f, .0305f);
    } else if (m == M_G_SCATTER) {
        f.paint(GUNM, MT_GUN);
        f.side({ { -.090f, .026f }, { .155f, .026f }, { .160f, .092f }, { -.070f, .092f }, { -.105f, .072f } }, -.0205f, .0205f, .007f);
        f.rail(RAIL, -.065f, .150f);
        f.own(MT_GUN); // the pump
        f.side({ { .185f, .014f }, { .345f, .014f }, { .355f, .030f }, { .345f, .058f }, { .185f, .058f } }, -.0235f, .0235f, .007f);
        f.paint(BLACK, MT_GUN);
        for (int i = 0; i < 7; i++) f.box(V(0, .035f, .200f + i * .022f), V(.0485f, .030f, .006f), .001f);
        f.paint(STEELC * .33f, MT_STEEL);
        f.muzzle(V(0, .074f, .15f), V(0, .074f, .560f), .0150f, .0110f, 16), f.cyl(V(0, .040f, .15f), V(0, .040f, .500f), .0130f, .0130f, 14, .003f);
        f.paint(GUNM, MT_GUN);
        f.box(V(0, .060f, .470f), V(.034f, .056f, .016f), .004f);
        for (int i = 0; i < 5; i++) f.box(V(0, .092f, .195f + i * .040f), V(.022f, .005f, .026f), .002f);
        f.box(V(0, .094f, .545f), V(.006f, .012f, .010f), .001f);
        f.paint(V(.50f, .07f, .05f), MT_GUN); // spare shells on its side
        for (int i = 0; i < 5; i++) f.cyl(V(.0265f, .040f, .005f + i * .024f), V(.0265f, .082f, .005f + i * .024f), .0092f, .0092f, 10, .002f);
        stock(f, -.230f, -.022f, .090f, true);
        port(.040f, .066f, .0215f);
    } else if (m == M_G_PISTOL) {
        f.paint(POLY, MT_GUN);
        f.side({ { -.030f, .022f }, { .170f, .024f }, { .172f, .042f }, { -.035f, .044f } }, -.0125f, .0125f, .003f);
        f.own(MT_GUN, .8f);
        f.side({ { -.046f, .042f }, { .178f, .042f }, { .180f, .066f }, { .172f, .073f }, { -.042f, .073f } }, -.0140f, .0140f, .004f);
        f.paint(BLACK, MT_GUN);
        for (int i = 0; i < 6; i++) f.box(V(0, .056f, -.036f + i * .0065f), V(.0290f, .024f, .0026f), .0005f);
        f.paint(STEELC * .6f, MT_STEEL);
        f.box(V(-.0125f, .064f, .055f), V(.006f, .014f, .040f), .001f);
        f.muzzle(V(0, .057f, .16f), V(0, .057f, .195f), .0085f, .0055f, 12);
        f.paint(GUNM, MT_GUN);
        f.box(V(0, .076f, -.032f), V(.022f, .010f, .010f), .001f), f.box(V(0, .078f, .166f), V(.005f, .012f, .008f), .001f), f.box(V(0, .016f, .125f), V(.020f, .016f, .052f), .003f);
        f.paint(V(.2f, 1, .3f), MT_GLOW);
        f.ball(V(0, .0815f, .161f), V(.0018f, .0018f, .0012f), 6, 4);
    } else if (m == M_G_TUBE) {
        f.own(MT_GUN, .9f);
        f.turned(V(0, .105f, -.36f), V(0, .105f, .520f), { { .046f, 0 }, { .058f, 0 }, { .058f, .05f }, { .045f, .09f }, { .045f, .78f }, { .053f, .82f }, { .053f, .88f }, { .044f, .88f }, { .044f, .60f }, { 0, .60f } }, 22);
        f.paint(GUNM, MT_GUN);
        for (float z : { -.16f, .10f, .40f }) f.turned(V(0, .105f, z), V(0, .105f, z + .030f), { { .044f, 0 }, { .050f, 0 }, { .050f, .03f }, { .044f, .03f } }, 22);
        f.paint(V(.12f, .13f, .09f), MT_ARMOR); // the head of the rocket
        f.turned(V(0, .105f, .40f), V(0, .105f, .600f), { { .040f, 0 }, { .040f, .13f }, { .030f, .165f }, { .008f, .20f }, { 0, .20f } }, 20);
        f.paint(POLY, MT_GUN);
        f.side({ { .185f, .010f }, { .350f, .010f }, { .365f, .066f }, { .170f, .066f } }, -.0220f, .0220f, .006f);
        f.box(V(0, .050f, .030f), V(.030f, .036f, .170f), .006f), f.box(V(0, .040f, -.170f), V(.030f, .060f, .100f), .010f);
        f.box(V(.058f, .148f, .080f), V(.036f, .062f, .110f), .007f); // the sight, on the left
        f.paint(V(.05f, .16f, .20f), MT_GLASS);
        f.box(V(.058f, .175f - .012f, .136f), V(.026f, .026f, .004f), .002f), f.box(V(.058f, .163f, .024f), V(.022f, .022f, .004f), .002f);
        f.paint(V(.70f, .48f, .05f), MT_HAZARD);
        f.turned(V(0, .105f, .24f), V(0, .105f, .275f), { { .0455f, 0 }, { .0455f, .035f } }, 22);
    } else { // the tool of medics and engineers
        f.paint(WHITEP * .8f, MT_GUN);
        f.side({ { -.090f, .026f }, { .140f, .020f }, { .175f, .040f }, { .165f, .092f }, { -.040f, .098f }, { -.100f, .070f } }, -.0290f, .0290f, .010f);
        f.own(MT_GUN);
        f.side({ { -.020f, .046f }, { .110f, .044f }, { .115f, .078f }, { -.030f, .082f } }, -.0310f, .0310f, .003f);
        handguard(f, .165f, .350f, .012f, .080f, .0430f, false);
        f.paint(GUNM, MT_GUN);
        f.turned(V(0, .054f, .34f), V(0, .054f, .430f), { { .018f, 0 }, { .024f, .02f }, { .030f, .09f }, { .025f, .09f }, { .010f, .03f }, { 0, .03f } }, 18);
        f.paint(V(.30f, .95f, .75f), MT_GLOW);
        f.ball(V(0, .054f, .395f), V(.010f, .010f, .012f), 12, 8);
        f.box(V(0, .096f, .050f), V(.030f, .006f, .060f), .001f);
        f.paint(BLACK, MT_RUBBER);
        f.path({ V(.022f, .050f, .145f), V(.036f, .020f, .200f), V(.030f, .020f, .330f), V(.016f, .040f, .370f) }, .0055f, 8);
    }
}
static void optics(Forge& dot_, Forge& scope, Forge& supp) { // the foot of a sight stands on the rail, its middle OPTIC above it
    dot_.paint(GUNM, MT_GUN);
    dot_.box(V(0, .006f, 0), V(.028f, .014f, .060f), .003f);
    dot_.both([&](float s) { dot_.box(V(s * .0205f, .036f, .008f), V(.0045f, .052f, .026f), .0015f); });
    dot_.box(V(0, .0625f, .008f), V(.0455f, .0045f, .026f), .0015f), dot_.box(V(0, .013f, .008f), V(.0455f, .0060f, .026f), .0015f);
    dot_.box(V(-.020f, .010f, -.010f), V(.012f, .014f, .020f), .003f);
    dot_.paint(V(1, .10f, .05f), MT_GLOW);
    dot_.ball(V(0, OPTIC, .008f), V(.0010f, .0010f, .0004f), 8, 5);
    scope.paint(GUNM, MT_GUN);
    scope.turned(V(0, OPTIC, -.075f), V(0, OPTIC, .100f), { { .014f, 0 }, { .0195f, 0 }, { .0195f, .035f }, { .0155f, .05f }, { .0155f, .11f }, { .0225f, .14f }, { .0225f, .175f }, { .017f, .175f } }, 18);
    scope.box(V(0, .013f, 0), V(.026f, .028f, .060f), .004f), scope.cyl(V(0, OPTIC + .012f, .010f), V(0, OPTIC + .026f, .010f), .009f, .008f, 12, .002f);
    scope.paint(V(.05f, .16f, .20f), MT_GLASS);
    scope.cyl(V(0, OPTIC, .092f), V(0, OPTIC, .096f), .0195f, .0195f, 16, 0), scope.cyl(V(0, OPTIC, -.072f), V(0, OPTIC, -.068f), .0165f, .0165f, 16, 0);
    supp.paint(GUNM * .8f, MT_GUN);
    supp.muzzle(V(0, 0, -.045f), V(0, 0, .135f), .0205f, .0060f, 16);
    supp.paint(POLY, MT_GUN);
    for (int i = 0; i < 4; i++) supp.ring(V(0, 0, -.020f + i * .038f), V(0, 0, 1), .0206f, .0014f, 16, 5);
}
static void fingers(Forge& f, std::initializer_list<vec3> l, float r) {
    f.path(l, r, 9);
    f.ball(*l.begin(), V(r, r, r), 9, 6), f.ball(*(l.end() - 1), V(r, r, r), 9, 6);
}
static void hands(Forge& r, Forge& l, bool sleeves) {
    // the right one, closed round the grip: palm outside and behind, fingers round the front, thumb over the left side
    r.paint(GLOVE, MT_CLOTH);
    r.ball(V(-.026f, -.016f, -.016f), V(.018f, .044f, .032f), 14, 9), r.ball(V(-.006f, -.016f, -.036f), V(.026f, .043f, .017f), 14, 9);
    for (int i = 0; i < 3; i++) {
        float y = -.006f - i * .0235f, z = -i * .004f;
        fingers(r, { V(-.036f, y, -.008f + z), V(-.031f, y, .030f + z), V(-.004f, y, .038f + z), V(.024f, y, .026f + z), V(.026f, y, .004f + z) }, .0112f);
    }
    fingers(r, { V(-.036f, .018f, .000f), V(-.031f, .021f, .034f), V(-.010f, .014f, .050f) }, .0100f); // on the trigger
    fingers(r, { V(-.004f, .018f, -.040f), V(.024f, .024f, -.020f), V(.027f, .024f, .014f) }, .0120f);
    r.capsule(V(-.022f, -.040f, -.036f), V(-.040f, -.066f, -.080f), .030f, .032f, 14);
    r.own(MT_GUN); // knuckles
    for (int i = 0; i < 4; i++) r.box(V(-.046f, .017f - i * .0225f, .004f - i * .003f), V(.010f, .018f, .026f), .004f);
    r.at(V(-.045f, -.020f, -.024f), -PI / 2, [&] { r.taper(V(0, 0, 0), V(.040f, .058f, .012f), .9f, 1, 0, .005f); });
    // the left one, under the barrel: palm below, fingers up the far side, thumb up the near one
    l.paint(GLOVE, MT_CLOTH);
    l.ball(V(.006f, -.034f, -.004f), V(.032f, .014f, .044f), 14, 9);
    for (int i = 0; i < 4; i++) {
        float z = .034f - i * .0232f;
        fingers(l, { V(-.006f, -.036f, z), V(-.030f, -.028f, z), V(-.036f, -.002f, z), V(-.030f, .020f, z) }, .0106f);
    }
    fingers(l, { V(.022f, -.034f, -.012f), V(.036f, -.014f, .010f), V(.034f, .012f, .028f) }, .0118f);
    l.capsule(V(.014f, -.038f, -.036f), V(.036f, -.055f, -.080f), .028f, .032f, 14);
    l.own(MT_GUN);
    for (int i = 0; i < 4; i++) l.box(V(-.022f, -.045f, .034f - i * .0232f), V(.024f, .010f, .018f), .004f);
    if (!sleeves) return;
    auto sleeve = [](Forge& f, vec3 a, vec3 b, float side) { // wrist to elbow, with a strap and a guard on the outside
        const vec3 d = norm(b - a);
        f.paint(GLOVE, MT_CLOTH);
        f.turned(a - d * .03f, a + d * .035f, { { 0, 0 }, { .030f, 0 }, { .036f, .02f }, { .041f, .065f }, { 0, .065f } }, 18);
        f.paint(BLACK, MT_RUBBER);
        f.turned(a - d * .004f, a + d * .016f, { { .034f, 0 }, { .0385f, .003f }, { .0400f, .017f }, { .036f, .02f } }, 18);
        f.paint(V(.17f, .16f, .13f), MT_CAMO);
        f.turned(a + d * .028f, b, { { 0, 0 }, { .039f, 0 }, { .043f, .015f }, { .042f, .05f }, { .047f, .12f }, { .054f, .20f }, { .058f, .32f } }, 20);
        const Xf old = f.m;
        f.m = mul(f.m, Forge::along(a, b));
        f.own(MT_ARMOR, .9f);
        vec3 out = norm(V(dot(V(side, .55f, 0), f.m.x), 0, dot(V(side, .55f, 0), f.m.z)));
        const Xf t = { cross(V(0, 1, 0), out), V(0, 1, 0), out, out * .0545f + V(0, .145f, 0) };
        f.m = mul(f.m, mul(t, aimXf(V(0, 0, 0), 0, -.062f)));
        f.plate(V(0, 0, 0), .076f, .170f, .012f, 1.20f, .018f, .005f);
        f.paint(GUNM, MT_GUN);
        f.box(V(0, -.050f, .007f), V(.030f, .012f, .006f), .002f);
        f.m = old;
    };
    sleeve(r, V(-.045f, -.073f, -.092f), V(-.130f, -.200f, -.400f), -1);
    sleeve(l, V(.043f, -.060f, -.092f), V(.180f, -.190f, -.400f), 1);
}
static void fist(Forge& f) { // hangs from the wrist: a hand half closed, +x is its back
    f.paint(GLOVE, MT_CLOTH);
    f.ball(V(0, -.040f, .002f), V(.020f, .044f, .040f), 12, 8);
    for (int i = 0; i < 4; i++) {
        float z = .032f - i * .021f;
        fingers(f, { V(.004f, -.070f, z), V(-.006f, -.100f, z), V(-.030f, -.096f, z) }, .0105f);
    }
    fingers(f, { V(-.006f, -.026f, .036f), V(-.022f, -.056f, .046f) }, .0115f);
}

// ---- vehicles
static void lamp(Forge& f, vec3 p, float r, vec3 c = V(1, .92f, .75f)) {
    f.paint(BLACK, MT_GUN);
    f.turned(p - V(0, 0, .10f), p + V(0, 0, .02f), { { 0, 0 }, { r * .8f, 0 }, { r * 1.2f, .06f }, { r * 1.2f, .12f }, { r, .12f }, { r, .09f } }, 14);
    f.paint(c, MT_GLOW);
    f.cyl(p - V(0, 0, .02f), p + V(0, 0, .005f), r, r * .9f, 14, .004f);
}
static void tank(Forge& b, Forge& t, Forge& g) {
    for (int s = -1; s <= 1; s += 2) b.track(s * 1.40f, .60f, -2.40f, 2.40f, 0, .46f);
    b.own(MT_HULL, .72f);
    b.side({ { -2.95f, .55f }, { -2.6f, .42f }, { 2.55f, .42f }, { 3.10f, .82f }, { 2.6f, 1.06f }, { -3.0f, 1.06f } }, -1.06f, 1.06f, .05f);
    b.own(MT_HULL);
    b.side({ { -3.10f, 1.00f }, { 2.85f, .98f }, { 3.16f, 1.06f }, { 2.20f, 1.48f }, { -2.85f, 1.52f }, { -3.18f, 1.30f } }, -1.72f, 1.72f, .06f);
    b.both([&](float s) {
        for (int i = 0; i < 5; i++) { // skirts
            b.own(i & 1 ? MT_HULL : MT_ARMOR, i & 1 ? .92f : 1);
            const float z = 2.10f - i * 1.06f;
            b.at(V(s * 1.80f, i == 0 ? .90f : .80f, z), 0, [&] { b.taper(V(0, 0, 0), V(.075f, i == 0 ? .46f : .64f, 1.02f), 1, 1, 0, .022f); });
            b.paint(GUNM, MT_STEEL);
            b.bolts(V(s * 1.838f, 1.02f, z - .4f), V(s * 1.838f, 1.02f, z + .4f), 4, V(s, 0, 0), .028f);
        }
        lamp(b, V(s * 1.36f, 1.20f, 2.92f), .085f);
        b.paint(GUNM, MT_GUN);
        b.path({ V(s * 1.52f, 1.08f, 2.95f), V(s * 1.52f, 1.36f, 2.98f), V(s * 1.18f, 1.36f, 2.98f), V(s * 1.18f, 1.08f, 2.95f) }, .018f, 6);
        b.paint(STEELC * .5f, MT_STEEL); // tow hooks and cable
        b.ring(V(s * .72f, .74f, 3.06f), V(1, 0, 0), .085f, .028f, 14, 6);
        b.path({ V(s * 1.66f, 1.53f, 1.9f), V(s * 1.60f, 1.55f, .8f), V(s * 1.66f, 1.55f, -.6f), V(s * 1.60f, 1.55f, -1.7f) }, .022f, 6);
        b.own(MT_ARMOR, .9f); // boxes along the deck
        b.box(V(s * 1.42f, 1.60f, -2.15f), V(.50f, .24f, 1.10f), .04f);
        b.paint(GUNM, MT_GUN);
        b.box(V(s * 1.42f, 1.64f, -1.60f), V(.08f, .06f, .02f), .006f), b.box(V(s * 1.42f, 1.64f, -2.30f), V(.52f, .02f, .03f), .006f);
        b.paint(STEELC * .4f, MT_STEEL);
        b.cyl(V(s * .95f, 1.22f, -3.05f), V(s * .95f, 1.26f, -3.30f), .12f, .13f, 14, .01f);
        b.paint(BLACK, MT_GUN);
        b.cyl(V(s * .95f, 1.26f, -3.29f), V(s * .95f, 1.26f, -3.305f), .10f, .10f, 14, 0);
        b.paint(V(1, .06f, .03f), MT_GLOW);
        b.box(V(s * 1.50f, 1.18f, -3.17f), V(.16f, .05f, .03f), .006f);
    });
    b.at(V(0, 1.285f, 2.68f), 0, [&] { // blocks on the slope in front
        for (int j = 0; j < 2; j++)
            for (int i = 0; i < 5; i++) {
                b.own(MT_ARMOR, .90f);
                b.box(V((i - 2) * .54f, .045f, -.24f + j * .46f), V(.50f, .10f, .42f), .02f);
            }
    }, -.415f);
    b.paint(GUNM, MT_TECH); // the engine under its grilles
    b.box(V(0, 1.525f, -2.05f), V(1.9f, .05f, 1.25f), .015f);
    b.paint(BLACK, MT_GUN);
    for (int i = 0; i < 9; i++) b.box(V(0, 1.56f, -2.58f + i * .13f), V(1.86f, .03f, .05f), .008f);
    b.own(MT_HULL, .9f);
    b.cyl(V(0, 1.44f, 1.75f), V(0, 1.54f, 1.75f), .34f, .30f, 18, .03f);
    b.paint(V(.04f, .07f, .09f), MT_GLASS);
    b.box(V(0, 1.56f, 1.98f), V(.26f, .07f, .06f), .01f);
    b.paint(WHITEP, MT_PLAIN);
    b.stencil("23", V(.95f, .78f, -2.995f), V(-1, 0, 0), V(0, 1, 0), .22f);

    t.paint(GUNM, MT_STEEL);
    t.cyl(V(0, -.06f, 0), V(0, .14f, 0), 1.02f, 1.02f, 32, .02f);
    auto wedge = [&](float x0, float x1, float y0, float y1, float zf0, float zf1, float zb0, float zb1, float nip, float bev) {
        vec3 c[8];
        for (int i = 0; i < 8; i++) {
            const bool top = i & 2, front = i & 4;
            c[i] = V((i & 1 ? 1 : -1) * (top ? x1 : x0) * (front ? nip : 1), top ? y1 : y0, front ? (top ? zf1 : zf0) : (top ? zb1 : zb0));
        }
        t.hexa(c, bev);
    };
    t.own(MT_HULL);
    wedge(1.26f, .92f, .10f, .80f, 1.42f, .80f, -1.55f, -1.42f, .66f, .06f);
    t.own(MT_ARMOR);
    t.both([&](float s) { // cheeks
        vec3 c[8] = { V(s * .34f, .14f, 1.36f), V(s * 1.02f, .14f, 1.06f), V(s * .34f, .74f, .92f), V(s * .90f, .74f, .72f), V(s * .34f, .20f, 1.78f), V(s * .92f, .20f, 1.42f), V(s * .34f, .70f, 1.12f), V(s * .84f, .70f, .96f) };
        t.hexa(c, .035f);
        t.at(V(s * 1.16f, .43f, -.32f), s * PI / 2, [&] { t.box(V(0, 0, 0), V(1.30f, .44f, .10f), .03f); }, .42f);
        t.paint(GUNM, MT_GUN); // smoke launchers
        for (int i = 0; i < 4; i++) t.muzzle(V(s * (1.10f + .02f * i), .58f, .55f - i * .13f), V(s * (1.32f + .02f * i), .74f, .66f - i * .13f), .052f, .036f, 12);
        t.own(MT_ARMOR);
    });
    t.paint(GUNM, MT_GUN); // the basket behind, with what a crew takes along
    for (float y : { .24f, .52f }) t.path({ V(-1.10f, y, -1.45f), V(-1.05f, y, -2.05f), V(1.05f, y, -2.05f), V(1.10f, y, -1.45f) }, .022f, 6);
    for (int i = -3; i <= 3; i++) t.pipe(V(i * .34f, .24f, -2.05f), V(i * .34f, .52f, -2.05f), .016f, 6);
    t.box(V(0, .23f, -1.78f), V(2.1f, .02f, .56f), .005f);
    t.paint(TAN * .6f, MT_BURLAP);
    t.cyl(V(-.95f, .37f, -1.72f), V(.10f, .37f, -1.72f), .125f, .125f, 14, .04f);
    t.paint(CLOTHES[1], MT_ARMOR);
    for (int i = 0; i < 2; i++) t.box(V(.38f + i * .30f, .42f, -1.76f), V(.20f, .36f, .34f), .04f);
    t.own(MT_HULL, .92f); // hatches and eyes
    t.cyl(V(-.42f, .76f, -.45f), V(-.42f, .92f, -.45f), .36f, .32f, 20, .04f), t.cyl(V(.42f, .76f, -.50f), V(.42f, .83f, -.50f), .32f, .30f, 20, .03f);
    t.paint(V(.04f, .08f, .10f), MT_GLASS);
    for (int i = 0; i < 6; i++) t.at(V(-.42f + sinf(i * PI / 3) * .33f, .87f, -.45f + cosf(i * PI / 3) * .33f), i * PI / 3, [&] { t.box(V(0, 0, 0), V(.16f, .06f, .04f), .01f); });
    t.own(MT_ARMOR);
    t.box(V(.46f, .92f, .36f), V(.36f, .28f, .40f), .04f);
    t.paint(V(.10f, .05f, .02f), MT_GLASS);
    t.box(V(.46f, .94f, .565f), V(.26f, .16f, .02f), .005f);
    t.paint(GUNM, MT_GUN); // a small machine gun on top
    t.cyl(V(-.42f, .92f, -.14f), V(-.42f, 1.10f, -.14f), .04f, .04f, 10, 0), t.box(V(-.42f, 1.14f, -.14f), V(.12f, .13f, .50f), .02f), t.muzzle(V(-.42f, 1.15f, .10f), V(-.42f, 1.15f, .72f), .022f, .012f, 10), t.box(V(-.54f, 1.12f, -.18f), V(.12f, .16f, .22f), .015f);
    t.pipe(V(.80f, .74f, -1.20f), V(.86f, 2.35f, -1.42f), .010f, 5), t.pipe(V(-.80f, .74f, -1.20f), V(-.84f, 1.95f, -1.36f), .010f, 5);
    t.paint(WHITEP, MT_PLAIN);
    g.own(MT_ARMOR);
    g.box(V(0, 0, .10f), V(.62f, .50f, .56f), .08f);
    g.paint(GUNM, MT_STEEL);
    g.cyl(V(0, 0, .34f), V(0, 0, .60f), .20f, .18f, 20, .03f);
    g.own(MT_HULL, .85f);
    g.cyl(V(0, 0, .55f), V(0, 0, 1.95f), .135f, .120f, 20, .02f);
    g.paint(GUNM, MT_HULL);
    g.turned(V(0, 0, 1.95f), V(0, 0, 2.50f), { { .115f, 0 }, { .165f, .06f }, { .165f, .47f }, { .110f, .55f } }, 20);
    g.own(MT_HULL, .85f);
    g.cyl(V(0, 0, 2.48f), V(0, 0, 3.75f), .108f, .098f, 20, .01f);
    g.paint(GUNM, MT_STEEL);
    g.muzzle(V(0, 0, 3.66f), V(0, 0, 4.14f), .155f, .068f, 20);
    g.paint(BLACK, MT_GUN);
    for (int i = 0; i < 2; i++) g.box(V(0, 0, 3.82f + i * .16f), V(.330f, .13f, .08f), .01f);
    g.paint(GUNM, MT_GUN);
    g.muzzle(V(-.22f, .06f, .3f), V(-.22f, .06f, .78f), .026f, .014f, 10);
}
static void buggy(Forge& f, Forge& g, Forge& w) {
    w.wheel(V(0, 0, 0), .47f, .32f, 18);
    f.paint(POLY, MT_HULL); // the tray everything stands on
    f.side({ { -1.95f, .46f }, { 1.85f, .46f }, { 2.10f, .62f }, { 2.00f, .74f }, { -2.05f, .74f } }, -.60f, .60f, .03f);
    f.own(MT_HULL);
    f.side({ { .92f, .72f }, { 2.12f, .66f }, { 2.22f, .84f }, { 1.95f, .98f }, { 1.00f, 1.14f }, { .86f, 1.10f } }, -.60f, .60f, .035f);
    f.side({ { -2.10f, .74f }, { -1.00f, .74f }, { -1.00f, 1.14f }, { -1.90f, 1.10f }, { -2.16f, .92f } }, -.62f, .62f, .035f);
    f.both([&](float s) {
        f.own(MT_ARMOR);
        for (int e = -1; e <= 1; e += 2) { // over the wheels
            const float z = e * 1.42f;
            f.side({ { z - .62f, .90f }, { z - .52f, 1.02f }, { z - .28f, 1.12f }, { z + .28f, 1.12f }, { z + .52f, 1.02f }, { z + .62f, .90f }, { z + .30f, 1.04f }, { z - .30f, 1.04f } }, s * .60f, s * 1.10f, .014f);
            f.paint(GUNM, MT_STEEL);
            f.beam(V(s * .50f, .62f, z - .18f), V(s * .86f, .50f, z), .06f, .05f, .01f), f.beam(V(s * .50f, .62f, z + .18f), V(s * .86f, .50f, z), .06f, .05f, .01f);
            f.paint(V(.55f, .10f, .05f), MT_STEEL);
            f.cyl(V(s * .52f, 1.00f, z), V(s * .80f, .56f, z), .045f, .045f, 10, .01f);
            f.own(MT_ARMOR);
        }
        f.side({ { -.95f, .56f }, { .78f, .56f }, { .86f, .92f }, { .30f, .98f }, { -.20f, .84f }, { -.90f, .98f } }, s * .66f, s * .74f, .02f); // half doors
        lamp(f, V(s * .42f, .84f, 2.18f), .075f);
        f.paint(V(1, .06f, .03f), MT_GLOW);
        f.box(V(s * .46f, .94f, -2.14f), V(.20f, .05f, .03f), .006f);
        f.paint(GUNM, MT_GUN); // cage
        f.path({ V(s * .60f, 1.08f, .92f), V(s * .56f, 1.78f, .42f), V(s * .56f, 1.82f, -.78f), V(s * .60f, 1.10f, -1.30f) }, .034f, 8);
        f.pipe(V(s * .56f, 1.82f, -.72f), V(s * .60f, .80f, -.72f), .030f, 8);
        f.paint(GUNM, MT_CLOTH); // seats
        f.side({ { -.52f, .74f }, { .02f, .74f }, { .04f, .84f }, { -.38f, .86f }, { -.50f, 1.38f }, { -.62f, 1.38f } }, s * .08f, s * .52f, .035f);
    });
    f.paint(GUNM, MT_GUN);
    for (float z : { .42f, -.20f, -.78f }) f.pipe(V(-.56f, 1.80f, z), V(.56f, 1.80f, z), .030f, 8);
    f.box(V(0, .98f, .78f), V(1.10f, .22f, .20f), .03f);
    f.ring(V(.30f, 1.06f, .58f), V(0, .5f, -1), .16f, .016f, 20, 6), f.pipe(V(.30f, 1.06f, .58f), V(.30f, .96f, .78f), .018f, 6);
    f.own(MT_ARMOR);
    f.box(V(0, 1.84f, -.50f), V(1.00f, .05f, .66f), .015f);
    f.paint(GUNM, MT_STEEL);
    f.cyl(V(0, 1.84f, -.50f), V(0, 1.96f, -.50f), .20f, .16f, 18, .02f);
    f.paint(V(.05f, .08f, .10f), MT_GLASS); // a low windscreen
    f.beam(V(0, 1.10f, .90f), V(0, 1.44f, .68f), 1.04f, .020f, .004f);
    f.paint(GUNM, MT_TECH);
    f.box(V(0, 1.15f, -1.45f), V(.90f, .10f, .72f), .02f);
    f.paint(BLACK, MT_GUN);
    f.path({ V(-.70f, .62f, 2.10f), V(-.62f, .70f, 2.34f), V(.62f, .70f, 2.34f), V(.70f, .62f, 2.10f) }, .045f, 8);
    f.path({ V(-.50f, .72f, 2.34f), V(-.46f, .98f, 2.28f), V(.46f, .98f, 2.28f), V(.50f, .72f, 2.34f) }, .026f, 8);
    f.pipe(V(.55f, 1.10f, -1.80f), V(.60f, 2.60f, -2.05f), .009f, 5);
    f.at(V(0, 1.28f, -1.98f), PI / 2, [&] { f.wheel(V(0, 0, 0), .40f, .24f, 14); });
    f.paint(CLOTHES[1], MT_ARMOR);
    f.box(V(-.42f, 1.28f, -1.56f), V(.18f, .34f, .30f), .03f), f.box(V(.42f, 1.28f, -1.56f), V(.18f, .34f, .30f), .03f);
    f.paint(WHITEP, MT_PLAIN);
    f.stencil("07", V(-.18f, 1.084f, 1.35f), V(1, 0, 0), V(0, .166f, -.986f), .26f);
    // twin guns behind a shield
    g.paint(GUNM, MT_GUN);
    g.box(V(0, 0, 0), V(.30f, .20f, .52f), .03f);
    g.cyl(V(0, -.30f, 0), V(0, -.06f, 0), .07f, .09f, 14, .01f);
    g.own(MT_ARMOR);
    g.both([&](float s) {
        g.at(V(s * .30f, .06f, .30f), s * .30f, [&] { g.taper(V(0, 0, 0), V(.38f, .52f, .035f), .84f, 1, 0, .010f); }, .12f);
        g.paint(GUNM, MT_STEEL);
        g.muzzle(V(s * .085f, .02f, .24f), V(s * .085f, .02f, 1.18f), .030f, .016f, 12);
        g.paint(BLACK, MT_GUN);
        g.muzzle(V(s * .085f, .02f, .30f), V(s * .085f, .02f, .82f), .042f, .032f, 12);
        g.own(MT_ARMOR, .8f);
        g.box(V(s * .27f, -.02f, -.05f), V(.18f, .26f, .30f), .02f);
    });
    g.paint(V(.10f, .05f, .02f), MT_GLASS);
    g.box(V(0, .15f, .22f), V(.10f, .07f, .06f), .01f);
}
static void ship(Forge& f, Forge& w) {
    const Xf old = f.m;
    f.own(MT_HULL);
    f.m = mul(old, nose(V(0, 0, 0)));
    f.loft({ { -2.75f, 0, -.22f, .36f, .30f, 3 }, { -2.10f, 0, -.12f, .62f, .52f, 3.4f }, { -1.00f, 0, -.06f, .82f, .70f, 3.8f }, { .40f, 0, -.02f, .84f, .70f, 3.8f }, { 1.40f, 0, .10f, .66f, .54f, 3.2f }, { 2.40f, 0, .20f, .42f, .34f, 2.8f }, { 3.05f, 0, .24f, .20f, .18f, 2.4f }, { 3.20f, 0, .24f, .06f, .06f, 2 } }, 26);
    f.paint(V(.03f, .05f, .07f), MT_GLASS); // two seats under one canopy
    f.loft({ { .20f, 0, -.52f, .34f, .16f, 2.4f }, { .70f, 0, -.60f, .46f, .34f, 2.5f }, { 1.30f, 0, -.46f, .46f, .40f, 2.5f }, { 1.90f, 0, -.22f, .38f, .34f, 2.4f }, { 2.40f, 0, -.04f, .24f, .20f, 2.2f } }, 20);
    f.m = old;
    f.paint(GUNM, MT_GUN);
    for (float z : { .72f, 1.32f, 1.92f }) { // frames of the canopy
        const float y = z < 1 ? .60f : z < 1.5f ? .455f : .215f, rx = z < 1 ? .470f : z < 1.5f ? .470f : .388f, ry = z < 1 ? .350f : z < 1.5f ? .408f : .348f;
        for (int i = 0; i < 10; i++) {
            float a = PI * i / 10, b = PI * (i + 1) / 10;
            f.beam(V(cosf(a) * rx, y + sinf(a) * ry, z), V(cosf(b) * rx, y + sinf(b) * ry, z), .030f, .030f, .006f);
        }
    }
    f.own(MT_HULL, .9f); // tail
    f.side({ { -4.60f, .20f }, { -2.40f, -.05f }, { -2.40f, .52f }, { -4.60f, .44f } }, -.15f, .15f, .04f);
    f.both([&](float s) {
        f.own(MT_ARMOR);
        vec3 c[8]; // tail fins
        for (int i = 0; i < 8; i++) {
            const bool top = i & 2, front = i & 4;
            c[i] = V(s * (top ? 1.05f : .10f) + (i & 1 ? .035f : -.035f), top ? 1.35f : .34f, front ? (top ? -4.45f : -3.75f) : (top ? -4.95f : -4.62f));
        }
        f.hexa(c, .02f);
        for (int i = 0; i < 8; i++) { // stub wings
            const bool out = i & 1, front = i & 4;
            c[i] = V(s * (out ? 2.05f : .70f), (i & 2 ? .09f : -.09f) * (out ? .7f : 1) + (out ? .28f : .18f), front ? (out ? .42f : .85f) : (out ? -.46f : -1.05f));
        }
        f.own(MT_HULL, .95f);
        f.hexa(c, .03f);
        f.paint(GUNM, MT_STEEL);
        f.cyl(V(s * 1.95f, .28f, -.02f), V(s * 2.30f, .28f, -.02f), .15f, .12f, 14, .02f);
        // a gun pod inside, rockets outside
        f.own(MT_ARMOR, .85f);
        f.box(V(s * .98f, -.14f, .10f), V(.26f, .30f, 1.30f), .05f);
        f.paint(GUNM, MT_STEEL);
        f.muzzle(V(s * .98f, -.16f, .70f), V(s * .98f, -.16f, 1.95f), .050f, .026f, 14), f.muzzle(V(s * .98f, -.16f, .74f), V(s * .98f, -.16f, 1.30f), .075f, .055f, 14);
        f.paint(CLOTHES[1] * .8f, MT_ARMOR);
        f.cyl(V(s * 1.48f, -.16f, -.55f), V(s * 1.48f, -.16f, .80f), .19f, .19f, 18, .03f);
        f.paint(BLACK, MT_GUN);
        for (int i = 0; i < 7; i++) {
            const float a = i * PI / 3, q = i < 6 ? .112f : 0;
            f.cyl(V(s * 1.48f + cosf(a) * q, -.16f + sinf(a) * q, .795f), V(s * 1.48f + cosf(a) * q, -.16f + sinf(a) * q, .808f), .042f, .042f, 10, 0);
        }
        f.paint(GUNM, MT_GUN);
        f.box(V(s * .98f, .08f, .05f), V(.08f, .16f, .60f), .015f), f.box(V(s * 1.48f, .10f, .05f), V(.08f, .20f, .60f), .015f);
        // engines beside the spine
        f.own(MT_HULL, .9f);
        f.at(V(0, 0, 0), 0, [&] { f.m = mul(f.m, nose(V(s * .56f, .52f, 0))); f.loft({ { -2.50f, 0, .10f, .20f, .20f, 2.2f }, { -1.80f, 0, .02f, .27f, .26f, 2.8f }, { -.60f, 0, 0, .27f, .26f, 3 }, { -.30f, 0, 0, .22f, .21f, 3 } }, 18); });
        f.paint(BLACK, MT_GUN);
        f.box(V(s * .56f, .52f, -.32f), V(.34f, .30f, .06f), .02f);
        f.paint(STEELC * .5f, MT_STEEL);
        f.turned(V(s * .56f, .42f, -2.42f), V(s * .56f, .42f, -2.74f), { { .17f, 0 }, { .20f, .04f }, { .16f, .32f }, { .13f, .32f }, { .15f, .06f }, { 0, .06f } }, 18);
        f.paint(V(1, .55f, .20f), MT_GLOW);
        f.cyl(V(s * .56f, .42f, -2.47f), V(s * .56f, .42f, -2.49f), .12f, .12f, 16, 0);
        // skids
        f.paint(GUNM, MT_GUN);
        f.path({ V(s * .95f, -1.18f, 1.60f), V(s * .95f, -1.31f, 1.35f), V(s * .95f, -1.31f, -1.60f) }, .045f, 8);
        f.pipe(V(s * .95f, -1.31f, .85f), V(s * .52f, -.55f, .75f), .040f, 8), f.pipe(V(s * .95f, -1.31f, -1.05f), V(s * .52f, -.55f, -.95f), .040f, 8);
        f.paint(s > 0 ? V(.1f, 1, .2f) : V(1, .1f, .05f), MT_GLOW);
        f.ball(V(s * 1.06f, 1.37f, -4.72f), V(.03f, .03f, .05f), 8, 6);
    });
    f.paint(GUNM, MT_GUN); // the eye under the nose
    f.ball(V(0, -.50f, 2.30f), V(.17f, .17f, .17f), 16, 10);
    f.paint(V(.10f, .05f, .02f), MT_GLASS);
    f.ball(V(0, -.53f, 2.40f), V(.10f, .10f, .10f), 14, 9);
    f.paint(WHITEP, MT_PLAIN);
    f.stencil("41", V(.845f, -.10f, .10f), V(0, 0, -1), V(0, 1, 0), .34f), f.stencil("41", V(-.845f, -.10f, -.40f), V(0, 0, 1), V(0, 1, 0), .34f);
    // a fan in its duct, hung at its hub
    w.own(MT_HULL);
    w.lathe({ { .93f, -.20f }, { 1.02f, -.22f }, { 1.08f, .04f }, { 1.04f, .20f }, { .95f, .24f }, { .90f, .16f }, { .93f, -.20f } }, 32);
    w.paint(GUNM, MT_STEEL);
    w.lathe({ { 0, -.20f }, { .16f, -.18f }, { .19f, .02f }, { .14f, .16f }, { 0, .22f } }, 18);
    for (int i = 0; i < 4; i++) w.at(V(0, -.14f, 0), i * PI / 2, [&] { w.box(V(0, 0, .54f), V(.05f, .10f, .78f), .012f); });
    w.paint(BLACK * 1.4f, MT_GUN);
    for (int i = 0; i < 7; i++) w.at(V(0, .06f, 0), i * 2 * PI / 7, [&] {
        vec3 c[8];
        for (int k = 0; k < 8; k++) {
            const bool out = k & 4;
            const float a = out ? .30f : .75f, u = (k & 1 ? .5f : -.5f) * (out ? .17f : .13f), h = (k & 2 ? .008f : -.008f);
            c[k] = V(u * cosf(a) - h * sinf(a), u * sinf(a) + h * cosf(a), out ? .87f : .14f);
        }
        w.hexa(c, .003f);
    });
}
static void carrier(Forge& f, Forge& r, Forge& g, Forge& w) {
    w.wheel(V(0, 0, 0), .56f, .42f, 20);
    f.own(MT_HULL, .75f);
    f.side({ { -3.20f, .82f }, { -2.90f, .62f }, { 2.70f, .62f }, { 3.30f, 1.02f }, { 3.10f, 1.22f }, { -3.30f, 1.22f } }, -.96f, .96f, .05f);
    f.own(MT_HULL);
    vec3 c[8]; // sloped sides, a long nose
    for (int i = 0; i < 8; i++) c[i] = V((i & 1 ? 1 : -1) * (i & 2 ? 1.12f : 1.52f), i & 2 ? 2.36f : 1.16f, i & 4 ? (i & 2 ? 1.95f : 3.25f) : (i & 2 ? -3.10f : -3.36f));
    f.hexa(c, .07f);
    f.both([&](float s) {
        f.own(MT_ARMOR, .95f);
        for (int i = 0; i < 4; i++) { // plates on the flank; they lean with it
            f.at(V(s * 1.36f, 1.78f, -2.55f + i * 1.22f), s * PI / 2, [&] { f.box(V(0, 0, 0), V(1.12f, .84f, .08f), .025f); }, .322f);
            f.paint(GUNM, MT_STEEL);
            f.bolts(V(s * 1.52f, 1.46f, -2.98f + i * 1.22f), V(s * 1.52f, 1.46f, -2.12f + i * 1.22f), 4, V(s, .3f, 0), .028f);
            f.own(MT_ARMOR, .95f);
        }
        f.own(MT_HULL, .85f); // guards over the wheels
        for (int i = 0; i < 4; i++) f.box(V(s * 1.30f, 1.20f, -2.25f + i * 1.50f), V(.66f, .07f, 1.36f), .02f);
        f.paint(GUNM, MT_STEEL);
        for (int i = 0; i < 4; i++) f.beam(V(s * .85f, .80f, -2.25f + i * 1.50f), V(s * 1.10f, .56f, -2.25f + i * 1.50f), .16f, .12f, .02f);
        lamp(f, V(s * 1.18f, 1.42f, 3.08f), .085f);
        f.paint(V(1, .06f, .03f), MT_GLOW);
        f.box(V(s * 1.36f, 1.36f, -3.36f), V(.10f, .22f, .03f), .006f);
        f.paint(V(.04f, .07f, .09f), MT_GLASS); // windows
        f.at(V(s * .50f, 1.93f, 2.46f), 0, [&] { f.box(V(0, 0, 0), V(.72f, .36f, .06f), .02f); }, .83f);
        f.paint(GUNM, MT_GUN);
        f.box(V(s * 1.02f, 2.42f, -1.60f), V(.06f, .07f, 2.60f), .015f), f.box(V(s * 1.44f, 1.66f, 2.05f), V(.10f, .24f, .18f), .02f); // rails, mirrors
        f.paint(STEELC * .4f, MT_STEEL);
        f.ring(V(s * .70f, .92f, 3.24f), V(1, 0, 0), .09f, .028f, 14, 6);
        f.paint(BLACK, MT_GUN); // inside, seen when the ramp is down
        f.box(V(s * .84f, 1.62f, -3.372f), V(.05f, 1.40f, .03f), .005f);
        f.paint(V(1, .82f, .50f), MT_GLOW);
        f.box(V(s * .55f, 2.10f, -3.375f), V(.50f, .06f, .02f), .005f);
    });
    f.paint(BLACK, MT_TECH);
    f.box(V(0, 1.55f, -3.362f), V(1.60f, 1.36f, .03f), .005f);
    f.own(MT_HULL, .92f);
    f.cyl(V(.45f, 2.34f, 1.35f), V(.45f, 2.44f, 1.35f), .32f, .29f, 18, .03f), f.cyl(V(0, 2.34f, -.10f), V(0, 2.52f, -.10f), .56f, .50f, 24, .04f);
    f.paint(GUNM, MT_TECH);
    f.box(V(-.52f, 2.38f, 1.25f), V(.70f, .06f, .80f), .02f);
    f.paint(TAN * .6f, MT_BURLAP);
    f.cyl(V(-.80f, 2.50f, -1.55f), V(.80f, 2.50f, -1.55f), .13f, .13f, 12, .04f);
    f.paint(CLOTHES[1], MT_ARMOR);
    f.box(V(-.45f, 2.50f, -2.30f), V(.60f, .28f, .80f), .04f), f.box(V(.42f, 2.46f, -2.20f), V(.70f, .20f, .60f), .04f);
    f.paint(GUNM, MT_GUN);
    f.cyl(V(.85f, 2.36f, -2.75f), V(.85f, 3.55f, -2.75f), .05f, .035f, 10, .01f);
    f.own(MT_GLOW);
    f.cyl(V(.85f, 3.55f, -2.75f), V(.85f, 3.72f, -2.75f), .07f, .07f, 12, .01f);
    f.paint(WHITEP, MT_PLAIN);
    f.stencil("116", V(1.465f, 1.62f, -.52f), V(0, 0, -1), V(-.316f, .949f, 0), .36f), f.stencil("116", V(-1.465f, 1.62f, -1.48f), V(0, 0, 1), V(.316f, .949f, 0), .36f);
    // the ramp hangs from its lower edge and stands up when shut
    r.own(MT_HULL);
    r.box(V(0, .74f, 0), V(1.72f, 1.48f, .11f), .03f);
    r.paint(GUNM, MT_TREAD);
    r.box(V(0, .74f, .052f), V(1.56f, 1.36f, .02f), .005f);
    r.paint(V(.70f, .48f, .05f), MT_HAZARD);
    r.box(V(0, 1.43f, .0f), V(1.70f, .09f, .118f), .01f);
    r.paint(GUNM, MT_STEEL);
    r.cyl(V(-.80f, .02f, 0), V(.80f, .02f, 0), .06f, .06f, 12, .01f);
    g.paint(GUNM, MT_GUN); // a gun nobody has to stick a head out for
    g.cyl(V(0, -.34f, 0), V(0, -.08f, 0), .22f, .16f, 18, .02f);
    g.own(MT_ARMOR);
    g.taper(V(0, .06f, -.05f), V(.56f, .40f, .80f), .76f, .84f, -.04f, .05f);
    g.paint(GUNM, MT_STEEL);
    g.muzzle(V(0, .04f, .30f), V(0, .04f, 1.42f), .040f, .021f, 14);
    g.paint(BLACK, MT_GUN);
    g.muzzle(V(0, .04f, .30f), V(0, .04f, .90f), .058f, .044f, 14);
    g.own(MT_ARMOR, .8f);
    g.box(V(.38f, .02f, -.05f), V(.20f, .28f, .46f), .03f);
    g.paint(V(.10f, .05f, .02f), MT_GLASS);
    g.box(V(-.32f, .16f, .28f), V(.14f, .14f, .05f), .015f);
    g.paint(GUNM, MT_GUN);
    g.box(V(-.32f, .16f, .12f), V(.18f, .20f, .28f), .025f);
}

static void point(Forge& f) { // a control point: a console, a mast, a lamp in the holder's color
    f.paint(V(.36f, .35f, .33f), MT_CONCRETE);
    f.cyl(V(0, -.8f, 0), V(0, .16f, 0), 1.45f, 1.38f, 8, .05f);
    f.paint(V(.70f, .48f, .05f), MT_HAZARD);
    f.cyl(V(0, .14f, 0), V(0, .20f, 0), 1.16f, 1.12f, 8, .02f);
    f.paint(GRAYM, MT_TECH);
    f.cyl(V(0, .18f, 0), V(0, 1.05f, 0), .56f, .50f, 6, .04f);
    for (int i = 0; i < 3; i++) f.at(V(0, 0, 0), i * 2 * PI / 3, [&] {
        f.own(MT_ARMOR);
        f.taper(V(0, .64f, .60f), V(.52f, .92f, .16f), .92f, .7f, -.08f, .03f);
        f.paint(GUNM, MT_GUN);
        f.at(V(0, 1.12f, .55f), 0, [&] { f.box(V(0, 0, 0), V(.50f, .34f, .06f), .015f); }, .7f);
        f.own(MT_GLOW, .55f);
        f.at(V(0, 1.12f, .55f), 0, [&] { f.box(V(0, .0f, .034f), V(.40f, .24f, .006f), .002f); }, .7f);
        f.paint(GUNM, MT_STEEL);
        f.beam(V(0, 1.05f, .30f), V(0, 2.30f, .07f), .06f, .05f, .01f);
    });
    f.paint(GRAYM, MT_STEEL);
    f.cyl(V(0, 1.0f, 0), V(0, 2.75f, 0), .11f, .085f, 14, .02f);
    f.paint(GUNM, MT_GUN);
    f.cyl(V(0, 2.72f, 0), V(0, 2.84f, 0), .34f, .30f, 16, .03f), f.cyl(V(0, 3.46f, 0), V(0, 3.58f, 0), .30f, .34f, 16, .03f);
    for (int i = 0; i < 4; i++) f.pipe(V(cosf(i * PI / 2) * .27f, 2.8f, sinf(i * PI / 2) * .27f), V(cosf(i * PI / 2) * .27f, 3.5f, sinf(i * PI / 2) * .27f), .02f, 6);
    f.pipe(V(0, 3.56f, 0), V(0, 4.7f, 0), .018f, 6);
    f.own(MT_GLOW);
    f.cyl(V(0, 2.84f, 0), V(0, 3.46f, 0), .20f, .20f, 16, .02f);
}
static void sentry(Forge& f, Forge& g) {
    f.paint(GUNM, MT_GUN);
    for (int i = 0; i < 3; i++) {
        const float a = i * 2 * PI / 3 + PI;
        const vec3 d = V(sinf(a), 0, cosf(a));
        f.beam(V(0, .50f, 0) + d * .08f, d * .52f + V(0, .04f, 0), .055f, .045f, .01f), f.beam(V(0, .24f, 0) + d * .05f, d * .32f + V(0, .20f, 0), .03f, .03f, .006f);
        f.box(d * .54f + V(0, .025f, 0), V(.13f, .05f, .13f), .015f);
    }
    f.cyl(V(0, .18f, 0), V(0, .56f, 0), .055f, .055f, 12, .01f);
    f.own(MT_ARMOR);
    f.cyl(V(0, .52f, 0), V(0, .66f, 0), .15f, .12f, 16, .02f);
    g.own(MT_ARMOR);
    g.taper(V(0, .10f, -.06f), V(.24f, .22f, .46f), .80f, .80f, 0, .03f);
    g.both([&](float s) { g.at(V(s * .20f, .10f, .16f), s * .35f, [&] { g.taper(V(0, 0, 0), V(.20f, .34f, .024f), .84f, 1, 0, .007f); }); });
    g.paint(GUNM, MT_STEEL);
    for (int s = -1; s <= 1; s += 2) g.muzzle(V(s * .05f, .08f, .15f), V(s * .05f, .08f, .70f), .022f, .012f, 12);
    g.paint(BLACK, MT_GUN);
    g.box(V(0, .08f, .30f), V(.17f, .07f, .16f), .015f), g.box(V(-.19f, .06f, -.10f), V(.12f, .20f, .24f), .02f);
    g.paint(V(1, .16f, .06f), MT_GLOW);
    g.box(V(0, .225f, .13f), V(.10f, .024f, .02f), .004f);
}
static void pod(Forge& f) { // supplies from above
    f.own(MT_HULL);
    f.lathe({ { .42f, 0 }, { .52f, .20f }, { .54f, 1.10f }, { .44f, 1.42f }, { .16f, 1.58f }, { 0, 1.60f } }, 8);
    f.paint(GUNM, MT_STEEL);
    f.lathe({ { 0, -.06f }, { .34f, -.06f }, { .44f, .06f }, { .42f, .14f } }, 8);
    for (int i = 0; i < 4; i++) f.at(V(0, 0, 0), i * PI / 2 + PI / 4, [&] {
        f.paint(GUNM, MT_GUN);
        f.beam(V(0, .60f, .50f), V(0, .02f, .92f), .08f, .06f, .015f), f.box(V(0, .02f, .94f), V(.22f, .05f, .22f), .015f);
        f.own(MT_GLOW);
        f.box(V(0, .92f, .515f), V(.10f, .20f, .02f), .004f);
    });
}

// ---- what stands about in the basin
static void branch(Forge& f, u32& r, vec3 p, vec3 d, float l, float rad, int depth) { // a tree that died standing
    vec3 q = p + d * l;
    const Xf old = f.m;
    f.m = mul(f.m, Forge::along(p, q)); // the bark runs along
    f.paint(mix(V(.30f, .27f, .23f), V(.17f, .14f, .115f), clampf(depth / 4.0f, 0, 1)), MT_BARK);
    f.lathe({ { rad * 1.03f, -rad * .25f }, { rad * .95f, l * .35f }, { rad * .78f, l * .8f }, { rad * .70f, l } }, depth > 3 ? 11 : depth > 1 ? 7 : 5);
    f.m = old;
    if (!depth) return;
    const int n = depth > 3 ? 3 : 2 + (rnd01(r) < .35f);
    const float a0 = rnd01(r) * 2 * PI;
    vec3 x = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(d, x);
    for (int i = 0; i < n; i++) {
        const float a = a0 + 2 * PI * i / n + (rnd01(r) - .5f), s = i ? .45f + .50f * rnd01(r) : .18f;
        vec3 e = norm(d + (x * cosf(a) + y * sinf(a)) * s + V(0, .12f, 0));
        branch(f, r, q - d * (rad * .3f), e, l * (.60f + .28f * rnd01(r)), rad * (i ? .55f : .72f), depth - 1);
    }
}
static void rock(Forge& f, vec3 c, vec3 size, u32 seed, vec3 col, int n = 22) { // a boulder: a ball cut by planes, then roughened
    u32 r = seed;
    vec3 cut[11];
    float at[11];
    for (int i = 0; i < 11; i++) cut[i] = norm(V(rnd01(r) * 2 - 1, rnd01(r) * 1.7f - .7f, rnd01(r) * 2 - 1)), at[i] = .60f + .28f * rnd01(r);
    const float ph = rnd01(r) * 9;
    auto P = [&](float a, float b) {
        vec3 d = V(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b));
        float l = 1;
        for (int i = 0; i < 11; i++) {
            float k = dot(d, cut[i]);
            if (k > .05f) l = tmin(l, at[i] / k);
        }
        l *= 1 + .035f * sinf(d.x * 11 + ph + 3 * sinf(d.y * 7)) + .03f * sinf(d.z * 13 + ph * 2 + 2 * sinf(d.x * 9));
        return c + V(d.x * size.x, d.y * size.y, d.z * size.z) * l;
    };
    auto N = [&](float a, float b) {
        const float e = .05f, bb = clampf(b, -1.45f, 1.45f);
        vec3 q = cross(P(a + e, bb) - P(a - e, bb), P(a, bb + e) - P(a, bb - e)), o = P(a, bb) - c;
        return norm(dot(q, o) < 0 ? -q : q);
    };
    f.paint(col, MT_ROCK);
    const int m = n / 2;
    for (int j = 0; j < m; j++)
        for (int i = 0; i < n; i++) {
            float a0 = 2 * PI * i / n, a1 = 2 * PI * (i + 1) / n, b0 = -.9f + (PI / 2 + .9f) * j / m, b1 = -.9f + (PI / 2 + .9f) * (j + 1) / m;
            f.smoothQuad(P(a0, b0), N(a0, b0), P(a1, b0), N(a1, b0), P(a1, b1), N(a1, b1), P(a0, b1), N(a0, b1));
        }
}
static void prop(Forge& f, int k) {
    u32 r = 900 + k * 17;
    const vec3 stone = V(.34f, .30f, .26f);
    if (k == P_TREE) {
        branch(f, r, V(0, -1, 0), norm(V(.05f, 1, .04f)), 4.2f, .46f, 6);
        for (int i = 0; i < 5; i++) { // roots
            float a = i * 1.26f + .4f;
            f.paint(V(.17f, .14f, .115f), MT_BARK);
            f.capsule(V(sinf(a) * .25f, .55f, cosf(a) * .25f), V(sinf(a) * 1.5f, -.35f, cosf(a) * 1.5f), .24f, .10f, 8);
        }
    }
    if (k == P_MAST) { // a lattice mast with a dish
        const float H = 13;
        f.paint(V(.38f, .37f, .35f), MT_CONCRETE);
        f.box(V(0, -.6f, 0), V(2.6f, 1.8f, 2.6f), .08f);
        auto W = [&](float y) { return lerpf(.82f, .26f, y / H); };
        f.paint(V(.40f, .38f, .36f), MT_STEEL);
        for (int c = 0; c < 4; c++) {
            const float sx = c & 1 ? 1.0f : -1.0f, sz = c & 2 ? 1.0f : -1.0f;
            f.beam(V(sx * W(0), .2f, sz * W(0)), V(sx * W(H), H, sz * W(H)), .10f, .10f, .015f);
        }
        for (int i = 0; i < 9; i++) {
            const float y0 = .5f + i * 1.38f, y1 = y0 + 1.38f, a = W(y0), b = W(y1);
            for (int s = 0; s < 4; s++) f.at(V(0, 0, 0), s * PI / 2, [&] {
                f.beam(V(-a, y0, a), V(a, y0, a), .05f, .05f, .008f);
                f.beam(V(i & 1 ? -a : a, y0, a), V(i & 1 ? b : -b, y1, b), .045f, .045f, .008f);
            });
        }
        f.paint(WHITEP, MT_HULL);
        f.at(V(0, 9.6f, .55f), 0, [&] { f.m = mul(f.m, nose(V(0, 0, 0))); f.lathe({ { .10f, 0 }, { .62f, .14f }, { 1.08f, .50f }, { 1.05f, .52f }, { .60f, .20f }, { .10f, .10f } }, 22); }, .25f);
        f.paint(GUNM, MT_GUN);
        f.pipe(V(0, 9.7f, .6f), V(0, 9.95f, 1.35f), .03f, 6), f.box(V(.55f, 1.2f, .75f), V(.60f, 1.1f, .35f), .04f);
        f.pipe(V(0, H, 0), V(0, H + 2.4f, 0), .03f, 6);
        f.paint(V(1, .08f, .04f), MT_GLOW);
        f.ball(V(0, H + 2.4f, 0), V(.07f, .09f, .07f), 10, 7);
    }
    if (k == P_BOULDER) rock(f, V(0, 1.0f, 0), V(2.7f, 2.6f, 2.5f), 31, stone, 28), rock(f, V(2.3f, .3f, 1.2f), V(1.0f, .9f, 1.1f), 77, stone * .92f, 16), rock(f, V(-1.7f, .1f, 1.9f), V(.8f, .7f, .7f), 78, stone * 1.05f, 14);
    if (k == P_ROCK0) rock(f, V(0, .7f, 0), V(3.2f, 2.5f, 2.3f), 5, stone * 1.05f, 26), rock(f, V(1.9f, .3f, .7f), V(1.6f, 1.5f, 1.5f), 6, stone * .95f, 18), rock(f, V(-2.4f, 0, -.9f), V(1.1f, .9f, 1.0f), 7, stone, 14);
    if (k == P_ROCK1) rock(f, V(0, 2.2f, 0), V(2.0f, 4.2f, 1.9f), 11, stone * .95f, 26), rock(f, V(.9f, .8f, .9f), V(1.4f, 2.4f, 1.3f), 12, stone * 1.05f, 18);
    if (k == P_SCRUB) { // dry grass and thorn
        for (int s = 0; s < 6; s++) {
            const vec3 o = V((rnd01(r) - .5f) * 4, -.1f, (rnd01(r) - .5f) * 4);
            const vec3 c = mix(V(.30f, .26f, .13f), V(.19f, .20f, .09f), rnd01(r));
            for (int i = 0; i < 26; i++) {
                const float a = rnd01(r) * 2 * PI, l = .45f + .75f * rnd01(r), q = .12f + .55f * rnd01(r);
                const vec3 b = o + V(sinf(a), 0, cosf(a)) * (.25f * rnd01(r)), m = b + V(sinf(a) * q * .35f, l * .6f, cosf(a) * q * .35f), e = b + V(sinf(a) * q, l, cosf(a) * q), sd = V(cosf(a), 0, -sinf(a)) * (.022f + .02f * rnd01(r)), n = norm(V(-sinf(a) * .5f, 1, -cosf(a) * .5f));
                f.paint(c * (.75f + .5f * rnd01(r)));
                f.smoothQuad(b - sd, n, b + sd, n, m + sd * .7f, n, m - sd * .7f, n);
                f.put(m - sd * .7f, n), f.put(m + sd * .7f, n), f.put(e, n);
            }
        }
    }
    if (k == P_WRECK) { // a burnt out tank, its turret knocked aside
        Forge a, t, g;
        tank(a, t, g);
        auto burn = [&](Forge& q, const Xf& at) {
            for (Vtx v : q.v) {
                vec3 p = mul(at, V(v.p[0], v.p[1], v.p[2])), n = rot(at, V(v.n[0], v.n[1], v.n[2]));
                const float h = .5f + .5f * sinf(p.x * 2.3f + 2 * sinf(p.z * 1.7f + p.y * 2));
                vec3 c = mix(V(.045f, .040f, .038f), V(.20f, .095f, .050f), h * h);
                if (v.n[3] >= MT_GLASS) c = V(.02f, .02f, .02f), v.n[3] = MT_PLAIN;
                v.p[0] = p.x, v.p[1] = p.y, v.p[2] = p.z, v.n[0] = (int8_t)n.x, v.n[1] = (int8_t)n.y, v.n[2] = (int8_t)n.z;
                v.c[0] = (u8)(c.x * 255), v.c[1] = (u8)(c.y * 255), v.c[2] = (u8)(c.z * 255), v.c[3] = v.c[3] == 64 || v.c[3] == 191 ? 191 : 255;
                f.v.push_back(v);
            }
        };
        const Xf hull = aimXf(V(0, -.35f, 0), 0, -.05f, .10f), tur = aimXf(V(.35f, 1.22f, -.45f), .7f, .10f, .16f);
        burn(a, hull), burn(t, tur), burn(g, mul(tur, aimXf(V(0, .42f, 1.15f), 0, -.16f)));
        for (int i = 0; i < 9; i++) {
            const float q = rnd01(r) * 2 * PI, d = 2.6f + 2.2f * rnd01(r);
            f.paint(V(.10f, .06f, .045f), MT_HULL);
            f.at(V(sinf(q) * d, .08f, cosf(q) * d), rnd01(r) * 6, [&] { f.taper(V(0, 0, 0), V(.3f + .5f * rnd01(r), .06f, .25f + .5f * rnd01(r)), .6f, .7f, .05f, .01f); }, (rnd01(r) - .5f) * .6f);
        }
    }
    if (k == P_TRAP) { // crossed girders against vehicles
        for (int i = 0; i < 3; i++) {
            const float o = (i - 1) * 2.6f, y = rnd01(r) * 2;
            f.at(V(o, .95f, (i & 1) * .9f), y, [&] {
                static const vec3 D[3] = { { .78f, .62f, 0 }, { -.42f, .62f, .67f }, { -.42f, .62f, -.67f } };
                for (const vec3& d : D) {
                    f.paint(V(.17f, .11f, .08f), MT_STEEL);
                    const vec3 a = d * -1.65f, b = d * 1.65f;
                    f.beam(a, b, .05f, .24f, .008f);
                    const Xf old = f.m;
                    f.m = mul(f.m, Forge::along(a, b));
                    for (int s = -1; s <= 1; s += 2) f.box(V(0, 1.65f, s * .12f), V(.22f, 3.3f, .035f), .008f);
                    f.m = old;
                }
            });
        }
    }
}

static void all(Builder& b, const World& w) {
    Forge f[5];
    auto put = [&](int m, Forge& q) { b.add(m, q), q = Forge(); };
    for (int c = 0; c < 3; c++) soldier(f[0], c), limbs(f[1], f[2], f[3], f[4], c), put(M_SOLDIER0 + c, f[0]), put(M_THIGH0 + c, f[1]), put(M_SHIN0 + c, f[2]), put(M_UPARM0 + c, f[3]), put(M_FORE0 + c, f[4]);
    for (int k = 0; k < 5; k++) pack(f[0], k), put(M_PACK0 + k, f[0]);
    for (int k = M_G_RIFLE0; k <= M_G_TOOL; k++) gun(f[0], k), put(k, f[0]);
    optics(f[0], f[1], f[2]), put(M_A_DOT, f[0]), put(M_A_SCOPE, f[1]), put(M_A_SUPP, f[2]);
    hands(f[0], f[1], true), put(M_HANDR, f[0]), put(M_HANDL, f[1]);
    hands(f[0], f[1], false), put(M_GRIPR, f[0]), put(M_GRIPL, f[1]);
    fist(f[0]), put(M_FIST, f[0]);
    tank(f[0], f[1], f[2]), put(M_TANK, f[0]), put(M_TANKTUR, f[1]), put(M_TANKGUN, f[2]);
    buggy(f[0], f[1], f[2]), put(M_BUGGY, f[0]), put(M_BUGGYGUN, f[1]), put(M_WHEELS, f[2]);
    ship(f[0], f[1]), put(M_SHIP, f[0]), put(M_FAN, f[1]);
    carrier(f[0], f[1], f[2], f[3]), put(M_APC, f[0]), put(M_RAMP, f[1]), put(M_APCGUN, f[2]), put(M_WHEELB, f[3]);
    point(f[0]), put(M_POINT, f[0]);
    sentry(f[0], f[1]), put(M_SENTRY, f[0]), put(M_SENTRYGUN, f[1]);
    pod(f[0]), put(M_POD, f[0]);
    f[0].paint(CLOTHES[1], MT_ARMOR), f[0].ball(V(0, 0, 0), V(.040f, .050f, .040f), 14, 9), f[0].paint(GUNM, MT_GUN), f[0].cyl(V(0, .040f, 0), V(0, .072f, 0), .016f, .014f, 10, .003f), f[0].box(V(.018f, .045f, 0), V(.008f, .060f, .014f), .002f), put(M_NADE, f[0]);
    f[0].paint(CLOTHES[1], MT_ARMOR), f[0].turned(V(0, 0, -.35f), V(0, 0, .35f), { { 0, 0 }, { .040f, 0 }, { .040f, .48f }, { .030f, .58f }, { 0, .70f } }, 12), f[0].paint(GUNM, MT_GUN);
    for (int i = 0; i < 4; i++) f[0].box(V(cosf(i * PI / 2) * .06f, sinf(i * PI / 2) * .06f, -.28f), V(i & 1 ? .006f : .07f, i & 1 ? .07f : .006f, .11f), .002f);
    put(M_ROCKET, f[0]);
    f[0].paint(V(.09f, .085f, .08f), MT_HULL), f[0].taper(V(0, 0, 0), V(.5f, .08f, .7f), .6f, .7f, .05f, .02f), put(M_DEBRIS, f[0]);
    for (int k = 0; k < P_KINDS; k++) prop(f[0], k), put(M_PROP0 + k, f[0]);
    for (int i = 0; i < SITES; i++) b.add(M_SITE0 + i, w.geo[i].f);
}
}
