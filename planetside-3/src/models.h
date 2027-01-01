// models.h - which models there are, in meters, looking along +z (so +x is the figure's left). Soldiers, weapons, hands, vehicles and gear are sculpted
// by tools/*.py and come out of baked.h; what stands about in the basin is made here.
#pragma once
#include "world.h"
#include "feel.h"
#include "guns.h"
#include "looks.h"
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
    M_DEBRIS = M_BAKED, M_CASE, M_LASER, M_KIT0, M_PART0 = M_KIT0 + KINDS * 3, M_THROW0 = M_PART0 + GUNUPS * 3, M_DART = M_THROW0 + THROWS, M_AP, M_SPEC0, M_HURDLE0 = M_SPEC0 + KITS * SPECIALS, M_PROP0 = M_HURDLE0 + HURDLES, M_SITE0 = M_PROP0 + P_KINDS, M_COUNT = M_SITE0 + SITES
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
static void prop(Forge& f, int k, const Pak& pak) {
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
static void all(Builder& b, const World& w) {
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
    for (int k = 0; k < P_KINDS; k++) prop(f, k, pak), put(M_PROP0 + k);
    for (int i = 0; i < SITES; i++) b.add(M_SITE0 + i, w.geo[i].f);
    b.sheet = std::move(pak.sheet);
}
}
