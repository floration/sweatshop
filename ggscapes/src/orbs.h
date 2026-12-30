// orbs.h - more suns, planets and moons in a sky. Up to eight, drawn in order: the first of all is the sky's own sun, the last one stands in
// front of everything. shaders/orbs.glsl draws them. Suns shine on the land and on the planets, so phases and eclipses come by themselves.
#pragma once
#include "base.h"
#include <initializer_list>
#include <utility>

enum { ORB_SUN, ORB_ROCK, ORB_MOON, ORB_GAS, ORB_WORLD, ORB_LAVA, ORB_HOLE, ORB_KINDS };
enum { OB_KIND, OB_AZ, OB_EL, OB_SIZE, OB_LIGHT, OB_GLOW, OB_AIR, OB_DARK, OB_TILT, OB_TIP, OB_RING, OB_SPIN, OB_SEED, OB_N };
static const int MAXORB = 8;
static const float SUN_SIZE = 9.6f; // degrees across, as in hangtown
struct Orb {
    float v[OB_N];
    vec3 a, b; // its two colors
};
static const char* const ORB_NAME[ORB_KINDS] = { "sun", "rocky planet", "moon", "gas giant", "living world", "lava world", "black hole" };
struct OrbKnob {
    const char* name;
    float lo, hi, step;
};
static const OrbKnob ORB_KNOB[OB_N] = {
    { "kind", 0, ORB_KINDS - 1, 1 }, { "direction", -180, 180, .5f }, { "height", -40, 90, .5f }, { "size, degrees", .5f, 90, .5f }, { "light it gives", 0, 1.5f, .01f },
    { "glow around it", 0, 1, .01f }, { "faded by the air", 0, 1, .01f }, { "brightness of its night", 0, 1, .01f }, { "tilt", -90, 90, 1 }, { "leaning to you", -90, 90, 1 },
    { "rings", 0, 3, .05f }, { "spin, degrees a second", 0, 20, .1f }, { "seed", 1, 999, 1 },
};
static vec3 orbRgb(u32 c) { return V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f); }
static Orb newOrb(int kind, float az, float el, float size, u32 seed = 7) {
    static const float D[ORB_KINDS][OB_N] = {
        // kind, direction, height, size, light, glow, air, night, tilt, lean, rings, spin
        { 0, 0, 0, 6, .45f, .5f, 0, 0, 0, 0, 0, 1 },          { 1, 0, 0, 14, 0, .15f, .12f, .02f, 12, 10, 0, .5f }, { 2, 0, 0, 8, 0, 0, .10f, .02f, 0, 0, 0, 0 },
        { 3, 0, 0, 26, 0, .25f, .12f, .02f, 18, 12, 0, 1 }, { 4, 0, 0, 16, 0, .7f, .10f, .02f, 20, 8, 0, .5f },    { 5, 0, 0, 12, 0, .4f, .08f, .04f, 8, 0, 0, .3f },
        { 6, 0, 0, 12, .35f, .8f, 0, 0, 14, 9, 3, 4 },
    };
    static const u32 C[ORB_KINDS][2] = { { 0xffe9c0, 0xff9040 }, { 0xc08a62, 0x6c4a3c }, { 0xc8c6c0, 0x807e7c }, { 0xe8d2a8, 0xa8643c }, { 0x1c4f8c, 0x5c8444 }, { 0xff6a1c, 0x2c2220 }, { 0xffc478, 0xd84c1c } };
    Orb o;
    memset((void*)&o, 0, sizeof o);
    memcpy(o.v, D[kind], sizeof o.v);
    o.v[OB_AZ] = az;
    o.v[OB_EL] = el;
    o.v[OB_SIZE] = size;
    o.v[OB_SEED] = (float)seed;
    o.a = orbRgb(C[kind][0]);
    o.b = orbRgb(C[kind][1]);
    return o;
}
// How much of a disc is hidden behind another one. r: as seen, in radians.
static float discHidden(vec3 a, float ra, vec3 b, float rb) {
    float d = atan2f(len(cross(a, b)), dot(a, b));
    if (ra < 1e-5f) return d < rb ? 1.0f : 0.0f;
    if (d >= ra + rb) return 0;
    if (d <= rb - ra) return 1;
    if (d <= ra - rb) return rb * rb / (ra * ra);
    float x = clampf((d * d + ra * ra - rb * rb) / (2 * d * ra), -1, 1), y = clampf((d * d + rb * rb - ra * ra) / (2 * d * rb), -1, 1);
    float k = (-d + ra + rb) * (d + ra - rb) * (d - ra + rb) * (d + ra + rb);
    return clampf((ra * ra * acosf(x) + rb * rb * acosf(y) - .5f * sqrtf(tmax(k, 0.0f))) / (PI * ra * ra), 0, 1);
}
static vec3 orbDir(const Orb& o) { return dirFrom(o.v[OB_AZ] * PI / 180, o.v[OB_EL] * PI / 180); }

// The ready-made skies that come with company. Gives how many, or 0. sun: direction, height, size and strength of the sky's own sun
static int orbsOf(const char* sky, Orb* o, float sun[4]) {
    int n = 0;
    auto put = [&](Orb q, std::initializer_list<std::pair<int, float>> set, u32 a = 0, u32 b = 0) {
        for (auto& s : set) q.v[s.first] = s.second;
        if (a) q.a = orbRgb(a);
        if (b) q.b = orbRgb(b);
        o[n++] = q;
    };
    auto own = [&](float az, float el, float size, float strength) {
        sun[0] = az;
        sun[1] = el;
        sun[2] = size;
        sun[3] = strength;
    };
    auto is = [&](const char* w) { return !strcmp(sky, w); };
    if (is("two suns")) {
        own(20, 24, 8, .8f);
        put(newOrb(ORB_SUN, 2, 13, 4.5f, 3), { { OB_LIGHT, .45f } }, 0xffb878, 0xff6a30);
    } else if (is("ringed giant")) {
        own(-32, 12, 5, 1);
        put(newOrb(ORB_GAS, 18, 20, 26, 12), { { OB_RING, 2.1f }, { OB_TILT, 24 }, { OB_TIP, 16 } });
        put(newOrb(ORB_MOON, -9, 25, 4, 5), {});
    } else if (is("red giant")) {
        own(12, 16, 0, .35f);
        put(newOrb(ORB_SUN, 12, 16, 46, 4), { { OB_LIGHT, .55f }, { OB_GLOW, .7f } }, 0xff9a50, 0xc8301a);
        put(newOrb(ORB_ROCK, -2, 11, 3, 8), {});
    } else if (is("earthrise")) {
        own(-70, 30, 4, 1);
        put(newOrb(ORB_WORLD, 22, 10, 14, 21), { { OB_AIR, 0 } });
    } else if (is("crowded sky")) {
        own(-34, 9, 5, 1);
        put(newOrb(ORB_WORLD, 38, 24, 10, 31), {});
        put(newOrb(ORB_GAS, 14, 13, 20, 33), { { OB_TILT, -20 } }, 0x9cc4d8, 0x3c6c9c);
        put(newOrb(ORB_LAVA, -4, 26, 6, 35), {});
        put(newOrb(ORB_ROCK, -17, 17, 5, 36), { { OB_RING, 1.9f }, { OB_TILT, -30 }, { OB_TIP, 20 } });
        put(newOrb(ORB_MOON, 27, 7, 3, 37), {});
    } else if (is("eclipse")) {
        own(14, 17, 9, 1);
        put(newOrb(ORB_MOON, 14, 17, 9.4f, 6), { { OB_DARK, 0 }, { OB_AIR, 0 } });
    } else if (is("another sun")) {
        own(25, 34, 5, 1);
        put(newOrb(ORB_SUN, 6, 11, 12, 9), { { OB_LIGHT, .3f }, { OB_GLOW, .6f } }, 0x9cf4e8, 0x2a9ca8);
        put(newOrb(ORB_GAS, 42, 9, 13, 10), { { OB_RING, 2.2f }, { OB_TILT, -22 }, { OB_TIP, 13 } }, 0xd8a0e8, 0x6c3a9c);
    } else if (is("nebula")) {
        own(-58, 34, 3, 1);
        put(newOrb(ORB_ROCK, 24, 17, 9, 14), { { OB_AIR, 0 }, { OB_RING, 2 }, { OB_TILT, 26 }, { OB_TIP, 14 } }, 0x9c88b4, 0x4c4468);
    } else if (is("the red planet")) { // Phobos and Deimos, larger than life
        own(-30, 38, 4, 1);
        put(newOrb(ORB_MOON, 14, 24, 3.5f, 5), { { OB_AIR, .35f } }, 0xc0a890, 0x84705c);
        put(newOrb(ORB_MOON, 30, 15, 1.5f, 9), { { OB_AIR, .35f } }, 0xc8b8a0, 0x8c7c68);
    } else if (is("over the rings")) {
        own(-62, 26, 3, 1);
        put(newOrb(ORB_GAS, 14, 22, 52, 41), { { OB_AIR, 0 }, { OB_RING, 2.35f }, { OB_TILT, 20 }, { OB_TIP, 11 } }, 0xecd8b0, 0xb08858);
        put(newOrb(ORB_MOON, -26, 30, 4, 5), { { OB_AIR, 0 } });
        put(newOrb(ORB_LAVA, -13, 17, 2.5f, 8), { { OB_AIR, 0 } });
    } else if (is("black hole")) {
        own(8, 24, 0, 1);
        put(newOrb(ORB_HOLE, 8, 21, 15, 3), { { OB_LIGHT, .55f } });
        put(newOrb(ORB_WORLD, -24, 14, 4, 18), { { OB_AIR, 0 } });
    } else if (is("beyond every evening")) {
        own(3, 13, 4, .5f);
        put(newOrb(ORB_GAS, 33, 30, 23, 41), { { OB_AIR, .22f }, { OB_RING, 2.0f }, { OB_TILT, 24 }, { OB_TIP, 13 }, { OB_GLOW, .3f }, { OB_DARK, .5f } }, 0xf4c0c8, 0x7c5cb0);
        put(newOrb(ORB_WORLD, -34, 34, 13, 21), { { OB_AIR, .22f }, { OB_GLOW, .8f }, { OB_DARK, .4f } });
        put(newOrb(ORB_MOON, -14, 25, 4, 5), { { OB_AIR, .2f }, { OB_DARK, .4f } }, 0xffe4d8, 0xb890a8);
        put(newOrb(ORB_SUN, -56, 17, 3, 9), { { OB_LIGHT, .14f }, { OB_GLOW, .4f } }, 0xa8f4f0, 0x2a9ca8);
    }
    return n;
}
// A handful that nobody planned.
static int orbsAtRandom(u32 seed, float az, Orb* o) {
    u32 r = hash2((int)seed, 5, 77) | 1;
    auto in = [&](float a, float b) { return lerpf(a, b, rnd01(r)); };
    int n = 1 + (int)in(0, 4.99f);
    for (int i = 0; i < n; i++) {
        int kind = in(0, 1) < .22f ? ORB_SUN : tmin(ORB_KINDS - 1, 1 + (int)in(0, 4.99f));
        float big = i ? in(2, 9) : in(9, 34);
        o[i] = newOrb(kind, floorf(az + in(-50, 50)), floorf(in(7, 34)), floorf((kind == ORB_SUN ? big * .6f : big) * 2 + 1) * .5f, 1 + rnd32(r) % 999);
        Orb& q = o[i];
        if (q.v[OB_AZ] > 180) q.v[OB_AZ] -= 360;
        if (q.v[OB_AZ] < -180) q.v[OB_AZ] += 360;
        q.v[OB_TILT] = floorf(in(-40, 40));
        q.v[OB_TIP] = floorf(in(-20, 25));
        if (kind == ORB_GAS ? in(0, 1) < .6f : kind == ORB_ROCK && in(0, 1) < .3f) q.v[OB_RING] = in(1.6f, 2.5f);
        if (kind == ORB_LAVA || kind == ORB_MOON) continue;
        vec3 t = V(in(.75f, 1.2f), in(.75f, 1.2f), in(.75f, 1.2f)); // leave the colors believable
        for (vec3* c : { &q.a, &q.b }) *c = V(clampf(c->x * t.x, 0, 1), clampf(c->y * t.y, 0, 1), clampf(c->z * t.z, 0, 1));
    }
    return n;
}
