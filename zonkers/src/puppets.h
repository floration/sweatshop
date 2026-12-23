// puppets.h - puts the parts of every creature together and moves them. The game, the menus and the test pictures all use this,
// so what is checked in the pictures is what walks around.
#pragma once
#include "render.h"

enum Foe {
    E_GNASHER, // wind-up teeth. there are always more
    E_BOOKBAT,
    E_POPPER,
    E_CONE,
    E_GNOME,
    E_BROLLY,
    E_TROLLEY,
    E_RINGER,
    E_HOOVER,
    E_BOOMLOON,
    E_TV,
    E_WASHER,
    E_LAMPER,
    E_VAN, // from here on: bosses
    E_CLOCK,
    E_KING,
    E_HOUSE,
    E_COUNT
};
static const int BOSS0 = E_VAN;

static Inst makeInst(const Xf& m, vec3 tint, float mat, float flash, float texel, float seed) {
    Inst i = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z },
               { tint.x, tint.y, tint.z, 1 },
               { mat, flash, texel, seed } };
    return i;
}
static Xf scaled(Xf m, vec3 s) {
    m.x = m.x * s.x;
    m.y = m.y * s.y;
    m.z = m.z * s.z;
    return m;
}
static Xf turned(vec3 t, float yaw = 0, float pitch = 0, float roll = 0) { // roll > 0 lifts the right side
    Xf m = xfLook(t, yaw, pitch);
    vec3 k = m.z;
    m.x = rotAxis(m.x, k, roll);
    m.y = rotAxis(m.y, k, roll);
    return m;
}
static Xf standing(vec3 t, vec3 up, vec3 fwd) { // y along up, -z as close to fwd as that allows
    Xf m;
    m.y = norm(up);
    m.x = cross(fwd, m.y);
    m.x = len(m.x) < 1e-3f ? norm(cross(V(.3f, .1f, 1), m.y)) : norm(m.x);
    m.z = cross(m.x, m.y);
    m.t = t;
    return m;
}

struct Puppet {
    int kind;
    vec3 pos; // where it touches the ground, or its middle if it flies
    float yaw, pitch, size;
    float walk;     // how far its legs have got, in radians
    float act;      // 0..1: winding up for what it does
    float fat;      // hoover: how much it has swallowed; king: how angry
    float flash, t; // t: its own clock
    float squash;   // > 0 flat, < 0 stretched
    int n;          // cones in the stack, color of a balloon
    bool alt;       // gnome: watched. brolly: folded. tv: about to vanish
    bool elite;
    vec3 aim;
};
static const vec3 BALLOONS[6] = { { .95f, .24f, .28f }, { .28f, .58f, .95f }, { 1.0f, .78f, .20f }, { .45f, .82f, .40f }, { .85f, .45f, .90f }, { 1.0f, .52f, .20f } };
static const float CROWN_Y[E_COUNT] = { 1.05f, .16f, .66f, .60f, 1.30f, .42f, 1.06f, .98f, 1.60f, .55f, 1.05f, 1.42f, 4.0f, 2.9f, 5.5f, 1.05f, 9.6f };

template <class F> static void puppet(const Puppet& p, F add) { // add(mesh, transform, tint, material)
    const vec3 W = V(1, 1, 1);
    const float T = p.t, S = p.size, sq = clampf(p.squash, -.6f, .6f);
    Xf B = scaled(xfLook(p.pos, p.yaw, p.pitch), V(S * (1 + sq * .4f), S * (1 - sq), S * (1 + sq * .4f)));
    auto part = [&](int mesh, const Xf& parent, vec3 t, float yaw = 0, float pitch = 0, float roll = 0, vec3 s = V(1, 1, 1), vec3 tint = V(1, 1, 1), int mat = MAT_TOY) {
        Xf m = mul(parent, turned(t, yaw, pitch, roll));
        add(mesh, scaled(m, s), tint, mat);
        return m;
    };
    float sw = sinf(p.walk), cw = cosf(p.walk);
    switch (p.kind) {
    case E_GNASHER:
    case E_KING: {
        bool king = p.kind == E_KING;
        float bob = fabsf(cw) * .07f, chat = king ? .10f + .45f * p.act + .04f * sinf(T * 9) : .06f + .30f * fabsf(sinf(T * 11)) + .3f * p.act;
        Xf m = mul(B, turned(V(0, .62f + bob, .22f), 0, -.05f + chat * .25f, sw * .10f));
        part(Z_TEETH_TOP, m, V(0, .02f, 0), 0, chat);
        part(Z_TEETH_LOW, m, V(0, -.02f, 0), 0, -chat * .55f);
        part(Z_KEY, m, V(0, -.05f, .02f), 0, 0, T * (king ? 3.0f : 7.0f), V(1, 1, 1) * 1.15f);
        for (int s = -1; s <= 1; s += 2) {
            float a = p.walk + (s > 0 ? PI : 0), lift = tmax(0.0f, cosf(a)) * .15f;
            part(Z_SHOE, B, V(s * .17f, .107f + lift, -.05f + sinf(a) * .20f), s * .10f, lift * 1.6f);
        }
        if (king) part(Z_CROWN, m, V(0, .28f + chat * .30f, -.18f), 0, chat * .8f, .06f, V(.50f, .55f, .50f));
        break;
    }
    case E_BOOKBAT: {
        Xf m = part(Z_BOOK, B, V(0, 0, 0), 0, 0, sinf(T * 3) * .15f);
        float f = sinf(p.walk) * .75f + .22f;
        part(Z_BOOKWING, m, V(.045f, .01f, 0), 0, 0, f);
        part(Z_BOOKWING, m, V(-.045f, .01f, 0), 0, 0, -f, V(-1, 1, 1));
        break;
    }
    case E_POPPER: {
        Xf m = part(Z_TOASTER, B, V(0, 0, 0), 0, 0, sinf(T * 30) * .03f * p.act);
        for (int s = -1; s <= 1; s += 2) part(Z_TOAST, m, V(0, .52f + .10f * p.act + .02f * sinf(T * 5 + s), s * .085f), 0, 0, 0, V(1, 1, .8f));
        break;
    }
    case E_CONE: {
        float lean = sinf(p.walk) * .06f;
        Xf m = mul(B, turned(V(0, 0, 0), 0, 0, lean));
        for (int k = 0; k < tmax(1, p.n); k++) m = part(Z_CONE, m, V(0, k ? .17f : 0, 0), k ? sinf(T * 2.3f + k * 2) * .35f : 0, 0, lean * 1.4f);
        break;
    }
    case E_GNOME:
        if (p.alt)
            part(Z_GNOME, B, V(0, 0, 0), 0, 0, 0, W, W, MAT_STONE);
        else
            part(Z_GNOMEMAD, B, V(0, fabsf(sw) * .10f, 0), 0, -.12f, sw * .13f);
        break;
    case E_BROLLY:
        if (p.alt) {
            Xf m = standing(p.pos, p.aim, V(sinf(p.yaw), 0, -cosf(p.yaw)));
            add(Z_BROLLYSHUT, scaled(m, W * S), W, MAT_TOY);
        } else
            part(Z_BROLLY, B, V(0, 0, 0), 0, sinf(T * 2.1f) * .10f - .4f * p.act, sinf(T * 1.7f) * .14f, V(1 - .35f * p.act, 1 + .2f * p.act, 1 - .35f * p.act));
        break;
    case E_TROLLEY: {
        Xf m = part(Z_TROLLEY, B, V(0, 0, 0), 0, p.act * .10f, sinf(T * 34) * .02f * (p.act + .3f));
        for (int k = 0; k < 4; k++) part(Z_CASTER, m, V((k & 1 ? 1 : -1) * .215f, .168f, k & 2 ? .30f : -.42f), sinf(T * 13 + k * 2) * .5f);
        break;
    }
    case E_RINGER: {
        Xf m = mul(B, turned(V(0, fabsf(sw) * .06f, 0), 0, 0, sw * .16f));
        part(Z_RINGER, m, V(0, 0, 0));
        part(Z_BELLS, m, V(sinf(T * 60) * .012f * (1 + p.act), fabsf(sinf(T * 47)) * .012f, 0), 0, 0, sinf(T * 60) * .05f * (.3f + p.act));
        break;
    }
    case E_HOOVER: {
        Xf m = part(Z_HOOVER, B, V(0, 0, 0), sinf(T * 1.9f) * .10f, 0);
        float g = 1 + p.fat * .9f + .05f * sinf(T * 9);
        Xf b = mul(m, standing(V(0, .50f, .32f + p.fat * .10f), V(0, .80f, .36f), V(0, 0, -1)));
        add(Z_HOOVERBAG, scaled(b, V(g, .82f, g)), W, MAT_TOY);
        break;
    }
    case E_BOOMLOON: {
        Xf m = part(Z_BALLOON, B, V(0, 0, 0), 0, sinf(T * 1.3f) * .06f, sinf(T * 1.1f) * .08f, V(1, 1, 1) * (1 + .12f * p.act), BALLOONS[p.n % 6]);
        if (!p.alt) part(Z_BOMB, m, V(0, -1.60f, 0), 0, sinf(T * 1.9f) * .12f, sinf(T * 1.6f) * .12f);
        break;
    }
    case E_TV: {
        float w = p.alt ? .25f : 1;
        Xf m = mul(B, turned(V(0, fabsf(cw) * .05f, 0), 0, 0, sw * .05f));
        vec3 on = p.act > .02f ? mix(V(.40f, .62f, .75f), V(1.0f, .25f, .22f), p.act) : V(.42f, .66f, .80f) * (.85f + .15f * sinf(T * 23));
        part(Z_TV, m, V(0, 0, 0), 0, 0, 0, V(w, 1 + (1 - w), w));
        part(Z_SCREEN, m, V(0, 0, 0), 0, 0, 0, V(w, 1 + (1 - w), w), on);
        for (int k = 0; k < 4; k++) {
            float a = p.walk * 1.5f + (k == 0 || k == 3 ? 0 : PI);
            part(Z_PEG, B, V((k & 1 ? 1 : -1) * .36f * w, .31f + tmax(0.0f, cosf(a)) * .06f, (k & 2 ? 1 : -1) * .2f), 0, sinf(a) * .45f, (k & 1 ? 1 : -1) * .12f);
        }
        break;
    }
    case E_WASHER: {
        float sh = .02f + .05f * p.act;
        Xf m = part(Z_WASHER, B, V(sinf(T * 41) * sh, 0, cosf(T * 37) * sh), 0, 0, sinf(T * 29) * sh * .7f);
        part(Z_DRUM, m, V(0, .70f, -.49f), 0, 0, T * (3 + 14 * p.act));
        break;
    }
    case E_LAMPER: {
        Xf m = part(Z_LAMPER, B, V(0, 1.12f + sinf(p.walk * 2) * .06f, 0), 0, -.05f + sinf(T * 1.4f) * .05f, sinf(p.walk) * .05f);
        for (int k = 0; k < 3; k++) {
            float a = p.walk + k * 2.094f;
            part(Z_LEG, m, V(0, 0, 0), k * 2.094f + PI / 3 + sinf(a) * .28f, tmax(0.0f, cosf(a)) * .22f);
        }
        break;
    }
    case E_VAN: {
        Xf m = part(Z_VAN, B, V(0, fabsf(sinf(T * 9)) * .02f, 0), 0, p.act * .06f, sinf(T * 5) * .012f);
        for (int k = 0; k < 4; k++) part(Z_WHEEL, B, V((k & 1 ? 1 : -1) * .98f, .46f, k & 2 ? 1.65f : -1.60f), 0, -p.walk);
        part(Z_SCOOP, m, V(0, 2.62f, .5f), sinf(T * .8f) * .4f, sinf(T * 5) * .05f, sinf(T * 3.4f) * .07f, V(1, 1, 1) * 1.15f);
        break;
    }
    case E_CLOCK: {
        Xf m = part(Z_CLOCK, B, V(0, fabsf(sw) * .22f, 0), sw * .10f, 0, sw * .11f);
        part(Z_PENDULUM, m, V(0, 3.12f, -.46f), 0, 0, sinf(T * 3.2f) * .24f);
        break;
    }
    case E_HOUSE: {
        const float H = 4.75f - 1.1f * sq;
        Xf ground = scaled(xfLook(p.pos, p.yaw, 0), W * S);
        Xf m = mul(ground, turned(V(0, H + sinf(p.walk * 2) * .12f, 0), 0, sinf(p.walk) * .025f + p.act * .05f, cosf(p.walk) * .03f));
        add(Z_HOUSE, m, W, MAT_TOY);
        part(Z_JAW, m, V(0, .25f, -3.74f), 0, -.12f - .85f * p.act);
        for (int k = 0; k < 4; k++) {
            float sx = k & 1 ? 1.0f : -1.0f, sz = k & 2 ? 1.0f : -1.0f, a = p.walk + (k == 0 || k == 3 ? 0 : PI);
            vec3 hip = mul(m, V(sx * 3.4f, -.35f, sz * 2.7f)), foot = mul(ground, V(sx * 4.6f, tmax(0.0f, cosf(a)) * 1.0f, sz * 3.2f + sinf(a) * 1.1f));
            vec3 out = rot(ground, V(sx, .25f, sz * .25f)), d = foot + V(0, .06f * S, 0) - hip;
            float a3 = 3.0f * S, L = tmin(len(d), a3 * 1.995f), x = L * .5f, h = sqrtf(tmax(0.0f, a3 * a3 - x * x));
            d = norm(d);
            vec3 knee = hip + d * x + norm(out - d * dot(out, d)) * h, f = rot(ground, V(sx * .4f, 0, -1));
            add(Z_THIGH, scaled(standing(hip, hip - knee, f), W * S), W, MAT_TOY);
            add(Z_SHIN, scaled(standing(knee, knee - hip - d * L, f), W * S), W, MAT_TOY);
        }
        break;
    }
    }
    if (p.elite && p.kind < BOSS0) {
        float c = p.kind == E_LAMPER ? 1.0f : p.kind == E_GNASHER ? .5f : p.kind == E_WASHER ? .9f : .55f, y = CROWN_Y[p.kind] + (p.kind == E_CONE ? (p.n - 1) * .17f : 0);
        if (p.kind == E_BROLLY && p.alt) return;
        part(Z_CROWN, B, V(0, y + .10f + .03f * sinf(T * 3), p.kind == E_GNASHER ? -.05f : p.kind == E_HOOVER ? .5f : 0), T * .6f, 0, .08f, V(c, c, c));
    }
}
static const float FOE_TALL[E_COUNT] = { 1.1f, .5f, .7f, .7f, 1.35f, 1.2f, 1.2f, 1.0f, 1.65f, 1.5f, 1.65f, 1.45f, 4.8f, 5.2f, 5.9f, 1.3f, 15 };
