// models.h - which models there are, in meters, looking along +z (so +x is the figure's left). Soldiers, weapons, hands, vehicles and gear are sculpted
// by tools/*.py and come out of baked.h; what stands about in the basin is made here.
#pragma once
#include "world.h"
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
    M_DEBRIS = M_BAKED, M_PROP0, M_SITE0 = M_PROP0 + P_KINDS, M_COUNT = M_SITE0 + SITES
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
static const vec3 GRIP = { -.12f, .575f, .36f }, ARMAT = { .190f, .535f, -.005f }, NECK = { 0, .60f, -.005f }; // the weapon's grip; the left shoulder before the turn
static const vec3 WRIST_R = { .0062f, -.0029f, -.0856f }, WRIST_L = { .056f, -.052f, -.0407f }, WRIST_P = { .0683f, -.0169f, -.0574f }; // from the grip, from the left hand's place, from the pistol's grip
static Xf twist() { return aimXf(V(0, 0, 0), TWIST); }
