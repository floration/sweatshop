// models.h - which models there are, in meters, looking along +z (so +x is the figure's left). Soldiers, weapons, hands, vehicles and gear are sculpted
// by tools/*.py and come out of baked.h; nature, houses and machines come from ggscapes (scapes.h); the tower, the cable and small things are made here.
#pragma once
#include "world.h"
#include "feel.h"
#include "guns.h"
#include "looks.h"
#include "trades.h"
#include <array>
#include "baked.h"

enum Mesh {
    M_SOLDIER0, M_SOLDIER1, M_SOLDIER2,
    M_PACK0, M_PACK1, M_PACK2, M_PACK3, M_PACK4,
    M_G_RIFLE0, M_G_RIFLE1, M_G_RIFLE2, M_G_SMG, M_G_DMR, M_G_LONG, M_G_HEAVY, M_G_SCATTER, M_G_PISTOL, M_G_TUBE, M_G_TOOL,
    M_A_DOT, M_A_SCOPE, M_A_SUPP,
    M_HANDR, M_HANDL, M_HANDP, M_GRIPR, M_GRIPL, M_GRIPP, M_FIST,
    M_TANK, M_TANKTUR, M_TANKGUN, M_BUGGY, M_BUGGYGUN, M_SHIP, M_FAN, M_APC, M_RAMP, M_APCGUN, M_WHEELS, M_WHEELB,
    M_POINT, M_SENTRY, M_SENTRYGUN, M_NADE, M_ROCKET, M_POD, M_BAKED,
    M_DEBRIS = M_BAKED, M_CASE, M_LASER, M_KIT0, M_PART0 = M_KIT0 + KINDS * 3, M_THROW0 = M_PART0 + GUNUPS * 3, M_DART = M_THROW0 + THROWS, M_AP, M_SPEC0 = M_AP + 5, M_HURDLE0 = M_SPEC0 + KITS * SPECIALS, 
    M_HULL0 = M_HURDLE0 + HURDLES, M_ADD0 = M_HULL0 + 15, M_ROCKETS0 = M_ADD0 + 15, M_BACK0 = M_ROCKETS0 + 3, M_TOPGUN = M_BACK0 + BACKS, M_FLAKGUN, M_DOORGUN, M_ROTOR, M_WHEELQ, M_GIANT0, M_STILT0 = M_GIANT0 + 9 * (GPARTS + 1), // machines.h
    M_WORK0 = M_STILT0 + 2, M_CSPEC0 = M_WORK0 + WORKS, M_GEAR0 = M_CSPEC0 + CRAFTS * SPECIALS, M_SENSOR = M_GEAR0 + JOBS * 3, M_LIMB0, M_HALL0 = M_LIMB0 + 3, M_PROP0 = M_HALL0 + 5,
    M_SITE0 = M_PROP0 + P_KINDS, M_SCAPE0 = M_SITE0 + K_KINDS, M_COUNT = M_SCAPE0 + SCAPES // from M_SCAPE0 on: what ggscapes grew, each in three finenesses
};
static const char* const BAKED[M_BAKED] = { "M_SOLDIER0", "M_SOLDIER1", "M_SOLDIER2",
    "M_PACK0", "M_PACK1", "M_PACK2", "M_PACK3", "M_PACK4",
    "M_G_RIFLE0", "M_G_RIFLE1", "M_G_RIFLE2", "M_G_SMG", "M_G_DMR", "M_G_LONG", "M_G_HEAVY", "M_G_SCATTER", "M_G_PISTOL", "M_G_TUBE", "M_G_TOOL",
    "M_A_DOT", "M_A_SCOPE", "M_A_SUPP",
    "M_HANDR", "M_HANDL", "M_HANDP", "M_GRIPR", "M_GRIPL", "M_GRIPP", "M_FIST",
    "M_TANK", "M_TANKTUR", "M_TANKGUN", "M_BUGGY", "M_BUGGYGUN", "M_SHIP", "M_FAN", "M_APC", "M_RAMP", "M_APCGUN", "M_WHEELS", "M_WHEELB",
    "M_POINT", "M_SENTRY", "M_SENTRYGUN", "M_NADE", "M_ROCKET", "M_POD" };
static const int STEPS = 12, POSES = 14, CROWD_LODS = 4; // a whole fighter in one piece, for the crowd: twelve steps, standing, fallen
struct MeshRange {
    u32 first, count;
    float reach;
};
static const vec3 FOREGRIP = { 0, .035f, .27f }; // on every weapon, measured from the grip
static const float RAIL = .098f, OPTIC = .040f;  // how high the rail is above the grip, and the middle of a sight above the rail
struct Fit { // what has to be known about a gun's shape to hold it, aim it and screw something on
    vec3 tip = { 0, .054f, .43f };     // where the barrel ends
    float sight = RAIL + OPTIC;        // how high the eye is when you aim
    bool rail = false, handy = false, tube = false, made = false; // takes a sight; a pistol; on the shoulder; from gunsmith.h
    vec3 laser = { .034f, .072f, .31f };
    vec3 mag = { 0, -.13f, .11f }, butt = { 0, .033f, -.24f }; // the foot of the magazine, the end of the stock
    float tilt = 0, deep = .06f, wide = .0125f, side = .019f, bore = .016f, front = .09f; // front: where the left hand's part ends
};
static Fit FIT[M_COUNT];

namespace models {
static const vec3 GUNM = { .050f, .052f, .057f }, STEELC = { .42f, .43f, .45f }, WHITEP = { .62f, .62f, .60f };
static const vec3 CLOTHES[3] = { { .33f, .25f, .15f }, { .17f, .20f, .10f }, { .13f, .155f, .20f } }; // what the sleeves of your own hands are dyed

struct Builder {
    std::vector<Vtx> v;
    std::vector<Sheet> sheet;
    MeshRange range[M_COUNT] = {}, low[2][M_COUNT] = {}, crowd[CROWD_LODS][CREWS * POSES] = {}; // low: coarser ones that came with the model
    MeshRange put(const std::vector<Vtx>& a) {
        MeshRange r = { (u32)v.size(), (u32)a.size(), 0 };
        for (const Vtx& q : a) r.reach = tmax(r.reach, sqrtf(q.p[0] * q.p[0] + q.p[1] * q.p[1] + q.p[2] * q.p[2]));
        v.insert(v.end(), a.begin(), a.end());
        return r;
    }
    void add(int m, const Forge& f) { range[m] = put(f.v); }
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

// ---- soldiers, as tools/soldiers.py makes them: the origin at the hip, the arms hanging out at 45 degrees. Above the waist the game turns them, the left
// shoulder forward, as one stands behind a rifle
enum { B_HIP, B_CHEST, B_HEAD, B_ARML, B_FOREL, B_ARMR, B_FORER, B_LEGL, B_SHINL, B_FOOTL, B_LEGR, B_SHINR, B_FOOTR, BONES };
static const float TWIST = -.5f, UPARM = .30f, FOREARM = .28f, THIGH = .44f, SHIN = .42f, ANKLE = .08f, R2 = .70710678f;
static const vec3 GRIP = { -.130f, .590f, .345f }, ARMAT = { .190f, .535f, -.005f }, NECK = { 0, .60f, -.005f }; // the weapon's grip; the left shoulder before the turn
static const vec3 WRIST_R = { .0062f, -.0029f, -.0856f }, WRIST_L = { .056f, -.052f, -.0407f }, WRIST_P = { .0683f, -.0169f, -.0574f }; // from the grip, from the left hand's place, from the pistol's grip
static Xf twist() { return aimXf(V(0, 0, 0), TWIST); }
static Xf hang(vec3 a, vec3 b, vec3 fwd) { // y from b up to a, for a limb that hangs from a
    vec3 y = norm(a - b), x = norm(cross(y, fwd));
    return { x, y, cross(x, y), a };
}
static Xf leg(vec3 a, vec3 b) { // the same for legs: they swing about the x axis, however high the knee comes
    vec3 y = norm(a - b), z = norm(cross(V(1, 0, 0), y));
    return { cross(y, z), y, z, a };
}
static Xf undo(const Xf& m) {
    Xf r = { V(m.x.x, m.y.x, m.z.x), V(m.x.y, m.y.y, m.z.y), V(m.x.z, m.y.z, m.z.z), V(0, 0, 0) };
    r.t = -rot(r, m.t);
    return r;
}
struct Rest { // from the soldier as sculpted into each bone's own place
    Xf arm, fore, leg, shin, foot, head; // left; the right side is its mirror image
    Rest(float s) {
        const vec3 S = V(s * ARMAT.x, ARMAT.y, ARMAT.z), D = V(s * R2, -R2, 0), F = V(0, 0, 1), H = V(s * .105f, 0, 0), K = H - V(0, THIGH, 0), A = K - V(0, SHIN, 0);
        arm = undo(hang(S, S + D * UPARM, F)), fore = undo(hang(S + D * UPARM, S + D * (UPARM + FOREARM), F));
        leg = undo(models::leg(H, K)), shin = undo(models::leg(K, A));
        foot = undo({ V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), A }), head = undo({ V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), NECK });
    }
};

static void tower(Forge& f) { // six feet on a ring of 150 m lean together into a shaft, which breaks off 3 km up
    const vec3 skin = V(.30f, .31f, .33f), dark = V(.10f, .105f, .115f);
    for (int i = 0; i < 6; i++) f.at(V(0, 0, 0), i * PI / 3, [&] {
        auto out = [](float y) { return y < 190 ? 150 - y * .367f : 80.3f - 46 * smooth(190, 620, y); }; // how far from the middle a foot is at this height
        f.paint(V(.36f, .35f, .34f), MT_CONCRETE), f.taper(V(0, 1, 150), V(38, 22, 44), .8f, .8f, -2, .8f);
        float was = -4;
        static const float Y[] = { 24, 54, 84, 114, 144, 174, 214, 264, 324, 394, 474, 560, 650 };
        int n = 0;
        for (float y : Y) { // armored sections, each a little narrower, with a dark seam between
            const float w0 = lerpf(26, 15, clampf(was / 300, 0, 1)) - was * .006f, w1 = lerpf(26, 15, clampf(y / 300, 0, 1)) - y * .006f;
            const vec3 a = V(0, was, out(was)), b = V(0, y - 1.6f, out(y - 1.6f));
            f.paint(dark, MT_STEEL), f.beam(a, V(0, y, out(y)), w0 * .74f, w0 * .8f, .5f);
            const Xf old = f.m;
            f.m = mul(f.m, Forge::along(a, b));
            f.paint(n & 1 ? skin : skin * .86f, MT_HULL), f.taper(V(0, len(b - a) / 2, 0), V(w0, len(b - a), w0 * 1.1f), w1 / w0, w1 / w0, 0, 1.1f);
            f.paint(dark * 1.3f, MT_ARMOR);
            for (int s = -1; s <= 1; s += 2) f.box(V(s * w0 * .25f, len(b - a) / 2, 0), V(w0 * .10f, len(b - a) * .8f, w0 * 1.14f), .2f);
            if (n < 7 && !(n & 1)) f.paint(V(1, .16f, .06f), MT_GLOW), f.both([&](float s) { f.ball(V(s * w0 * .5f, len(b - a) * .9f, w0 * .5f), V(.8f, .8f, .8f), 8, 6); });
            f.m = old;
            was = y, n++;
        }
        for (float y : { 92.0f, 180.0f, 290.0f, 430.0f }) { // braces to the next foot
            const float o = out(y), c = cosf(PI / 3), s = sinf(PI / 3);
            f.paint(dark * 1.5f, MT_STEEL), f.beam(V(0, y, o), V(s * o, y, c * o), 7, 9, .5f);
            f.beam(V(0, y - 34, out(y - 34)), V(s * o, y, c * o), 3.2f, 3.2f, .3f);
        }
    });
    u32 r = 31;
    const int N = 24;
    float R = 44;
    for (int i = 0; i < 26; i++) { // the shaft
        const float y0 = 560 + i * 92.0f, y1 = y0 + 92, r1 = R * .985f;
        f.paint(dark, MT_STEEL), f.turned(V(0, y0, 0), V(0, y0 + 8, 0), { { R * .93f, 0 }, { R * .93f, 8 } }, N);
        f.paint(i % 4 == 3 ? V(.42f, .20f, .09f) : i & 1 ? skin : skin * .88f, MT_HULL);
        f.turned(V(0, y0 + 8, 0), V(0, y1, 0), { { R * .90f, 0 }, { R, 2 }, { r1, 82 }, { r1 * .90f, 84 } }, N);
        for (int k = 0; k < 6; k++) { // rails for the cars that once went up
            const float a = k * PI / 3;
            f.paint(dark * 1.6f, MT_ARMOR), f.beam(V(sinf(a) * (R + 2), y0, cosf(a) * (R + 2)), V(sinf(a) * (r1 + 2), y1, cosf(a) * (r1 + 2)), 5, 5, .4f);
        }
        if (i % 3 == 1) {
            f.paint(skin * .7f, MT_ARMOR), f.turned(V(0, y1 - 16, 0), V(0, y1 - 4, 0), { { R, 0 }, { R + 11, 4 }, { R + 11, 8 }, { R, 12 } }, N);
            for (int k = 0; k < 6; k++) f.paint(V(1, .16f, .06f), MT_GLOW), f.ball(V(sinf(k * PI / 3 + .5f) * (R + 11.5f), y1 - 10, cosf(k * PI / 3 + .5f) * (R + 11.5f)), V(1.8f, 1.8f, 1.8f), 8, 6);
        }
        R = r1;
    }
    for (int k = 0; k < 30; k++) { // torn open at the top
        const float a = k * 2 * PI / 30 + rnd01(r) * .1f, up = 40 + 190 * rnd01(r) * rnd01(r), y = 560 + 26 * 92.0f;
        const vec3 p = V(sinf(a) * R * .94f, y - 6, cosf(a) * R * .94f), q = p + V(sinf(a) * (rnd01(r) * 26 - 6), up, cosf(a) * (rnd01(r) * 26 - 6));
        f.paint(k & 1 ? dark * 1.4f : V(.20f, .11f, .07f), MT_STEEL), f.hexaStrip(p, q, 6 + 6 * rnd01(r), 2.2f);
    }
    f.paint(V(.05f, .05f, .05f), MT_STEEL), f.turned(V(0, 560 + 26 * 92.0f - 20, 0), V(0, 560 + 26 * 92.0f - 18, 0), { { 0, 0 }, { R * .95f, 0 } }, N);
}
// ---- what ggscapes does not have: the cable, the broken tower it once held up, posts along the roads, and what earlier battles left
static void prop(Forge& f, int k, const Pak& pak) {
    u32 r = 900 + k * 17;
    if (k == P_CABLE) { // 42 m of it, lying along z: strands twisted round a core, under a skin that has burst in places
        const float L = CABLE_L / 2 + .6f, R = CABLE_R;
        f.paint(V(.085f, .088f, .095f), MT_RUBBER);
        f.turned(V(0, 0, -L), V(0, 0, L), { { R * .84f, 0 }, { R * .84f, 2 * L } }, 36);
        for (int i = 0; i < 18; i++) { // the strands
            const float a = i * 2 * PI / 18;
            vec3 was;
            for (int s = 0; s <= 10; s++) {
                const float t = s / 10.0f, q = a + t * 2 * PI * 3 / 18;
                const vec3 p = V(cosf(q) * R * .87f, sinf(q) * R * .87f, lerpf(-L, L, t));
                f.paint(i % 6 == 0 ? V(.30f, .13f, .06f) : V(.24f, .25f, .27f), MT_STEEL);
                if (s) f.cyl(was, p, 1.55f, 1.55f, 9, 0);
                was = p;
            }
        }
        for (int i = -1; i <= 1; i++) { // bands that hold it together
            f.paint(V(.36f, .35f, .33f), MT_ARMOR);
            f.turned(V(0, 0, i * 15.0f - 1.3f), V(0, 0, i * 15.0f + 1.3f), { { R * .9f, 0 }, { R * 1.00f, 0 }, { R * 1.02f, .25f }, { R * 1.02f, 2.35f }, { R * 1.00f, 2.6f }, { R * .9f, 2.6f } }, 40);
            f.paint(V(.9f, .62f, .10f), MT_HAZARD);
            f.turned(V(0, 0, i * 15.0f - .5f), V(0, 0, i * 15.0f + .5f), { { R * 1.022f, 0 }, { R * 1.028f, .05f }, { R * 1.028f, .95f }, { R * 1.022f, 1 } }, 40);
            for (int b = 0; b < 12; b++) {
                const float a = (b + .5f) * PI / 6;
                f.paint(V(.20f, .20f, .21f), MT_STEEL);
                f.cyl(V(cosf(a) * R * 1.0f, sinf(a) * R * 1.0f, i * 15.0f + .95f), V(cosf(a) * R * 1.05f, sinf(a) * R * 1.05f, i * 15.0f + .95f), .30f, .26f, 6, .04f);
            }
        }
        for (int i = 0; i < 7; i++) { // wires that came loose
            const float a = .3f + i * .41f, z = -L + 4 + i * 5.6f;
            const vec3 p = V(cosf(a) * R, sinf(a) * R, z), q = p + V(cosf(a) * 2.5f, 1.4f + rnd01(r), 1.5f), e = q + V(cosf(a) * 2.2f, -2.6f, 2.6f);
            f.paint(V(.13f, .09f, .07f), MT_RUBBER), f.path({ p, q, e }, .11f, 6);
        }
    }
    if (k == P_POST) { // beside a road
        f.paint(V(.10f, .10f, .11f), MT_RUBBER), f.cyl(V(0, -.3f, 0), V(0, .12f, 0), .14f, .12f, 10, .02f);
        f.paint(V(.62f, .62f, .60f), MT_HULL), f.taper(V(0, .58f, 0), V(.13f, 1.0f, .07f), .85f, .85f, 0, .012f);
        f.paint(V(.07f, .07f, .075f), MT_HULL), f.box(V(0, .90f, 0), V(.125f, .17f, .074f), .008f);
        for (int s = -1; s <= 1; s += 2) f.paint(V(1, .50f, .10f), MT_GLOW), f.box(V(0, .90f, s * .038f), V(.06f, .10f, .008f), .002f);
    }
    if (k == P_TOWER) tower(f);
    if (k == P_WRECK) { // a burnt out tank, its turret knocked aside
        auto burn = [&](const char* name, const Xf& at) {
            for (Vtx v : pak.find(name).v[1]) {
                vec3 p = mul(at, V(v.p[0], v.p[1], v.p[2])), n = rot(at, V(v.n[0], v.n[1], v.n[2]));
                const float h = .5f + .5f * sinf(p.x * 2.3f + 2 * sinf(p.z * 1.7f + p.y * 2));
                const vec3 c = v.n[3] >= MT_GLOW ? V(.02f, .02f, .02f) : mix(V(.045f, .040f, .038f), V(.20f, .095f, .050f), h * h);
                v.n[3] = MT_HULL;
                v.p[0] = p.x, v.p[1] = p.y, v.p[2] = p.z, v.n[0] = (int8_t)n.x, v.n[1] = (int8_t)n.y, v.n[2] = (int8_t)n.z;
                v.c[0] = (u8)(c.x * 255), v.c[1] = (u8)(c.y * 255), v.c[2] = (u8)(c.z * 255), v.c[3] = 255, v.u[0] = v.u[1] = 0;
                f.v.push_back(v);
            }
        };
        const Xf hull = aimXf(V(0, -.35f, 0), 0, -.05f, .10f), tur = aimXf(V(.35f, 1.22f, -.45f), .7f, .10f, .16f);
        burn("M_TANK", hull), burn("M_TANKTUR", tur), burn("M_TANKGUN", mul(tur, aimXf(V(0, .42f, 1.15f), 0, -.16f)));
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

}
#include "gunsmith.h"
namespace models {
#include "machines.h"
static void all(Builder& b) {
    for (int m = M_G_RIFLE0; m <= M_G_SCATTER; m++) FIT[m].rail = m != M_G_LONG; // the ten guns that came first
    FIT[M_G_RIFLE0].tip = V(0, .062f, .575f), FIT[M_G_RIFLE1].tip = V(0, .060f, .500f), FIT[M_G_RIFLE2].tip = V(0, .062f, .600f), FIT[M_G_SMG].tip = V(0, .062f, .425f), FIT[M_G_DMR].tip = V(0, .062f, .720f);
    FIT[M_G_LONG].tip = V(0, .072f, .870f), FIT[M_G_HEAVY].tip = V(0, .064f, .700f), FIT[M_G_SCATTER].tip = V(0, .074f, .560f), FIT[M_G_PISTOL].tip = V(0, .057f, .195f), FIT[M_G_TUBE].tip = V(0, .105f, .60f);
    FIT[M_G_PISTOL].handy = true, FIT[M_G_PISTOL].sight = .0825f, FIT[M_G_PISTOL].laser = V(0, .018f, .12f), FIT[M_G_TUBE].tube = true, FIT[M_G_TUBE].sight = .163f, FIT[M_G_TUBE].laser = V(.055f, .10f, .20f);
    smithy(b);
    Pak pak;
    pak.open();
    for (int m = 0; m < M_BAKED; m++) {
        PakModel p = pak.find(BAKED[m]);
        if (m == M_G_PISTOL) { // the rails its slide runs on: without them you look through between slide and frame
            Forge rail;
            rail.paint(GUNM, MT_GUN), rail.box(V(0, .0450f, .061f), V(.0190f, .0100f, .200f), .001f);
            for (auto& v : p.v) v.insert(v.end(), rail.v.begin(), rail.v.end());
        }
        b.range[m] = b.put(p.v[0]), b.low[0][m] = b.put(p.v[1]), b.low[1][m] = b.put(p.v[2]);
        b.low[0][m].reach = b.low[1][m].reach = b.range[m].reach;
    }
    Forge f;
    auto put = [&](int m) { b.add(m, f), f = Forge(); };
    f.paint(V(.09f, .085f, .08f), MT_HULL), f.taper(V(0, 0, 0), V(.5f, .08f, .7f), .6f, .7f, .05f, .02f), put(M_DEBRIS);
    f.paint(V(.62f, .43f, .16f), MT_GUN), f.lathe({ { .0f, 0 }, { .0058f, 0 }, { .0058f, .003f }, { .0050f, .005f }, { .0054f, .007f }, { .0054f, .036f }, { .0034f, .041f }, { .0034f, .048f }, { .0f, .046f } }, 14), put(M_CASE); // an empty cartridge
    // a laser on the side of the rail: what a gun gets for its third level of spread
    f.paint(GUNM, MT_GUN), f.box(V(0, 0, 0), V(.022f, .026f, .072f), .004f), f.box(V(.013f, 0, 0), V(.008f, .014f, .034f), .002f);
    f.paint(V(.18f, .18f, .19f), MT_STEEL), f.pipe(V(0, .002f, .034f), V(0, .002f, .046f), .0075f, 12);
    f.paint(V(1, .10f, .05f), MT_GLOW), f.ball(V(0, .002f, .046f), V(.0045f, .0045f, .002f), 10, 6), put(M_LASER);
    for (int k = 0; k < HURDLES; k++) { // the walls of the testing range
        for (int i = 0; i < HURDLE[k].n; i++) {
            const Block& q = HURDLE[k].b[i];
            f.paint(CONC, MT_CONCRETE), f.box(V(q.x, q.y, q.z), V(q.w, q.h, q.d), .03f);
        }
        const Block& q = HURDLE[k].b[0];
        f.paint(YEL, MT_HAZARD); // its edge, which is what you reach for
        for (int s = -1; s <= 1; s += 2) f.box(V(q.x, q.y + q.h / 2 - .07f, q.z + s * (q.d / 2 + .004f)), V(k == 2 ? 1.6f : q.w - .08f, .10f, .012f), .004f);
        put(M_HURDLE0 + k);
    }
    for (int m = M_G_RIFLE0; m <= M_G_TUBE; m++) LOG("  %s: %d triangles in your hands, %d and %d further away", BAKED[m] + 4, (int)b.range[m].count / 3, (int)b.low[0][m].count / 3, (int)b.low[1][m].count / 3);
    allMachines(b);
    for (int k = 0; k < P_KINDS; k++) prop(f, k, pak), put(M_PROP0 + k);
    SiteGeo* geo = World::geos();
    for (int i = 0; i < K_KINDS; i++) b.add(M_SITE0 + i, geo[i].f);
    for (int i = 0; i < SCAPES; i++) {
        b.range[M_SCAPE0 + i] = b.put(scapes().model[i][0]), b.low[0][M_SCAPE0 + i] = b.put(scapes().model[i][1]), b.low[1][M_SCAPE0 + i] = b.put(scapes().model[i][2]);
        b.low[0][M_SCAPE0 + i].reach = b.low[1][M_SCAPE0 + i].reach = b.range[M_SCAPE0 + i].reach;
        for (auto& v : scapes().model[i]) std::vector<Vtx>().swap(v);
    }
    b.sheet = std::move(pak.sheet);
}
}
