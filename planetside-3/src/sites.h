// sites.h - the strongholds. Each layout is written once and gives three things: what you see, what you bump into, and where the beacons are.
// Everything is in meters around the middle of the site; +z is its front.
#pragma once
#include "mold.h"

struct Box { // what stops feet and shots: a block that may be turned about the vertical
    vec3 c, h;
    float yaw, co, si;
    bool floor; // low enough to step on: walkers' maps ignore it
};
enum { K_PUMP, K_WRECK, K_LIGHT, K_PLUG, K_HOME, K_KINDS };

static const vec3 CREAM = { .74f, .68f, .58f }, CONCRETE = { .50f, .47f, .42f }, RUST = { .42f, .19f, .11f }, RUSTDARK = { .22f, .11f, .08f }, BRONZE = { .55f, .36f, .17f }, VERDI = { .22f, .46f, .40f }, IRON = { .20f, .20f, .21f }, STEEL = { .52f, .54f, .57f }, INKY = { .07f, .07f, .08f }, WOOD = { .33f, .22f, .14f }, LAMP = { 1, .80f, .50f };

struct SiteGeo {
    Forge f;
    std::vector<Box> box;
    std::vector<vec3> beacon, pad, spawn;
    u32 r = 1;

    void hit(vec3 c, vec3 s, float yaw = 0, bool floor = false) { box.push_back({ c, s * .5f, yaw, cosf(yaw), sinf(yaw), floor }); }
    void solid(vec3 c, vec3 s, float yaw = 0, float bev = .06f, bool floor = false) {
        f.at(c, yaw, [&] { f.box(V(0, 0, 0), s, bev); });
        hit(c, s, yaw, floor);
    }
    // a wall from a to b on the ground, y0 to y1
    void wall(P2 a, P2 b, float y0, float y1, float t = .8f) {
        float dx = b.x - a.x, dz = b.y - a.y, l = sqrtf(dx * dx + dz * dz);
        solid(V((a.x + b.x) / 2, (y0 + y1) / 2, (a.y + b.y) / 2), V(t, y1 - y0, l), atan2f(dx, dz));
    }
    // a wall with a doorway in its middle
    void doorWall(P2 a, P2 b, float h, float door, float doorH, float t = .8f) {
        float dx = b.x - a.x, dz = b.y - a.y, l = sqrtf(dx * dx + dz * dz), k = door / 2 / l;
        P2 p = { a.x + dx * (.5f - k), a.y + dz * (.5f - k) }, q = { a.x + dx * (.5f + k), a.y + dz * (.5f + k) };
        wall(a, p, -1, h, t), wall(q, b, -1, h, t), wall(p, q, doorH, h, t);
        vec3 keep = f.col;
        int mat = f.mat;
        f.own();
        wall({ p.x, p.y }, { q.x, q.y }, doorH - .25f, doorH + .05f, t + .3f); // the lintel carries the owner's color
        f.paint(keep, mat);
    }
    // steps from a point upward, each a block down to the ground
    void stairs(vec3 at, float yaw, float width, float top) {
        int n = (int)ceilf(top / .4f);
        for (int i = 0; i < n; i++) {
            float y = (i + 1) * top / n;
            vec3 d = V(sinf(yaw), 0, cosf(yaw));
            vec3 p = at + d * (i * .75f);
            solid(V(p.x, (y - 1) / 2, p.z), V(width, y + 1, .77f), yaw, .02f);
        }
    }
    void tank(vec3 at, float rad, float h, vec3 col) {
        f.paint(col);
        f.cyl(at - V(0, 1, 0), at + V(0, h, 0), rad, rad, 28, .4f);
        f.paint(IRON, 40);
        for (float y = h * .2f; y < h; y += h * .3f) f.ring(at + V(0, y, 0), V(0, 1, 0), rad, .16f, 28, 6);
        f.own();
        f.cyl(at + V(0, h * .60f, 0), at + V(0, h * .60f + 1.0f, 0), rad + .07f, rad + .07f, 28, .02f);
        for (int i = 0; i < 4; i++) hit(at + V(0, h / 2, 0), V(rad * 1.96f, h + 2, rad * .78f), i * PI / 4);
    }
    // the wall round a site, with openings to every side
    void ringWall(float rad, float h, int gates, float gap) {
        const int per = 4;
        for (int g = 0; g < gates; g++) {
            float a0 = 2 * PI * g / gates + gap / rad / 2, a1 = 2 * PI * (g + 1) / gates - gap / rad / 2;
            for (int i = 0; i < per; i++) {
                float a = lerpf(a0, a1, (float)i / per), b = lerpf(a0, a1, (i + 1.0f) / per);
                P2 p = { sinf(a) * rad, cosf(a) * rad }, q = { sinf(b) * rad, cosf(b) * rad };
                f.paint(CREAM * .92f);
                float hh = h * (.72f + .28f * rnd01(r));
                wall(p, q, -3, hh, 1.1f);
                f.paint(CONCRETE);
                f.at(V((p.x + q.x) / 2, hh, (p.y + q.y) / 2), atan2f(q.x - p.x, q.y - p.y), [&] { f.box(V(0, .1f, 0), V(1.5f, .3f, sqrtf((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y)) + .3f), .06f); });
            }
            for (float a : { a0, a1 }) { // gate posts with a lamp
                vec3 p = V(sinf(a) * rad, 0, cosf(a) * rad);
                f.paint(CONCRETE);
                solid(p + V(0, h * .5f, 0), V(2, h + 2, 2), a, .15f);
                f.own();
                f.at(p, a, [&] { f.box(V(0, h * .8f, 0), V(2.1f, .8f, 2.1f), .05f); });
                f.paint(LAMP, 127);
                f.ball(p + V(0, h + 1.35f, 0), V(.38f, .38f, .38f), 10, 6);
            }
        }
    }
    void crate(vec3 at, float s, float yaw) {
        f.paint(rnd01(r) < .5f ? WOOD : V(.28f, .36f, .36f));
        solid(at + V(0, s * .5f, 0), V(s, s, s), yaw, .05f);
        f.at(at + V(0, s * .5f, 0), yaw, [&] {
            f.paint(IRON, 40);
            for (int sx = -1; sx <= 1; sx += 2) f.box(V(sx * s * .32f, 0, 0), V(.10f, s * 1.03f, s * 1.03f), .01f);
        });
    }
    void bags(vec3 at, float yaw, float w) { // sandbags to crouch behind
        f.at(at, yaw, [&] {
            for (int y = 0; y < 3; y++)
                for (int i = 0; i < (int)(w / .7f); i++) {
                    float k = .86f + .2f * rnd01(r);
                    f.paint(V(.60f, .50f, .36f) * k);
                    f.box(V(-w / 2 + .35f + i * .7f + (y & 1 ? .2f : 0), .17f + y * .33f, 0), V(.74f, .36f, .62f), .12f);
                }
        });
        hit(at + V(0, .3f, 0), V(w, 1.4f, .7f), yaw);
    }
    void cover(int n, float r0, float r1) { // crates and bags where nothing else stands
        for (int i = 0, tries = 0; i < n && tries < 400; tries++) {
            float a = rnd01(r) * 2 * PI, q = lerpf(r0, r1, rnd01(r)), yaw = rnd01(r) * PI;
            vec3 p = V(sinf(a) * q, 0, cosf(a) * q);
            bool ok = true;
            for (const Box& b : box) {
                vec3 d = p - b.c;
                float x = d.x * b.co - d.z * b.si, z = d.x * b.si + d.z * b.co;
                if (fabsf(x) < b.h.x + 6 && fabsf(z) < b.h.z + 6) ok = false;
            }
            for (vec3 b : beacon) ok = ok && len(p - b) > 6;
            for (vec3 b : pad) ok = ok && len(p - b) > 13;
            if (!ok) continue;
            i++;
            if (rnd01(r) < .5f) bags(p, yaw, 4.2f);
            else {
                crate(p, 1.7f, yaw);
                if (rnd01(r) < .6f) crate(p + V(cosf(yaw) * 1.9f, 0, -sinf(yaw) * 1.9f), 1.25f, yaw + .3f);
            }
        }
    }
    void hut(vec3 at, float yaw) { // where fighters come from: three walls and a roof
        Xf old = f.m;
        size_t n = box.size();
        auto put = [&](vec3 c, vec3 s) {
            vec3 q = V(c.x * cosf(yaw) + c.z * sinf(yaw), c.y, -c.x * sinf(yaw) + c.z * cosf(yaw));
            solid(at + q, s, yaw, .08f);
        };
        f.paint(CREAM);
        put(V(0, 1.7f, -4), V(12, 5.4f, .7f)), put(V(-6, 1.7f, 0), V(.7f, 5.4f, 8.7f)), put(V(6, 1.7f, 0), V(.7f, 5.4f, 8.7f));
        f.own();
        put(V(0, 4.6f, .4f), V(13.4f, .5f, 10.2f));
        f.paint(LAMP, 127);
        f.at(at, yaw, [&] { f.box(V(0, 4.3f, 0), V(6, .08f, .5f), .02f); });
        f.m = old;
        (void)n;
        for (int i = 0; i < 6; i++) {
            vec3 c = V(-4 + (i % 3) * 4.0f, 0, i / 3 * 3.0f - 1);
            spawn.push_back(at + V(c.x * cosf(yaw) + c.z * sinf(yaw), .1f, -c.x * sinf(yaw) + c.z * cosf(yaw)));
        }
    }
    void padAt(vec3 at) { // where machines are made
        pad.push_back(at);
        f.paint(CONCRETE * .8f);
        f.cyl(at - V(0, .6f, 0), at + V(0, .10f, 0), 7, 7, 32, .05f);
        f.own();
        f.ring(at + V(0, .10f, 0), V(0, 1, 0), 6.2f, .13f, 40, 6);
        for (int i = 0; i < 4; i++) f.at(at, i * PI / 2, [&] { f.box(V(0, .11f, 4.6f), V(.5f, .08f, 2.0f), .02f); });
    }

    void pump() {
        beacon = { V(0, 0, 0), V(38, 0, 14), V(-38, 0, 14) };
        padAt(V(0, 0, 44));
        f.paint(CREAM);
        doorWall({ -17, 12 }, { 17, 12 }, 8, 9, 4.6f), doorWall({ 17, -12 }, { -17, -12 }, 8, 9, 4.6f);
        doorWall({ -17, -12 }, { -17, 12 }, 8, 8, 4.6f), doorWall({ 17, 12 }, { 17, -12 }, 8, 8, 4.6f);
        f.paint(CONCRETE);
        solid(V(0, 8.3f, 7.6f), V(35.6f, .6f, 10), 0, .08f), solid(V(0, 8.3f, -7.6f), V(35.6f, .6f, 10), 0, .08f);
        for (int i = -3; i <= 3; i++) {
            f.paint(RUST);
            f.box(V(i * 5.0f, 7.8f, 0), V(.35f, .5f, 24), .03f);
            f.paint(CREAM * .85f);
            for (int s = -1; s <= 1; s += 2) f.box(V(i * 5.0f, 9.0f, s * 12.4f), V(1.6f, 1.0f, .5f), .08f); // parapet
        }
        for (int s = -1; s <= 1; s += 2) { // the two pumps
            f.paint(BRONZE, 40);
            f.cyl(V(s * 10.0f, -.5f, 0), V(s * 10.0f, 3.2f, 0), 2.1f, 2.1f, 24, .2f);
            f.ball(V(s * 10.0f, 3.2f, 0), V(2.0f, 1.2f, 2.0f), 24, 8, 0);
            f.paint(VERDI);
            f.ring(V(s * 10.0f, .6f, 0), V(0, 1, 0), 2.15f, .18f, 24, 6), f.ring(V(s * 10.0f, 2.7f, 0), V(0, 1, 0), 2.15f, .18f, 24, 6);
            f.paint(IRON, 40);
            f.pipe(V(s * 10.0f, 4, 0), V(s * 10.0f, 8, 0), .5f, 12);
            hit(V(s * 10.0f, 2, 0), V(3.6f, 5, 3.6f)), hit(V(s * 10.0f, 2, 0), V(3.6f, 5, 3.6f), PI / 4);
            tank(V(s * 36.0f, 0, -24), 6.5f, 11, s > 0 ? RUST : VERDI);
            f.paint(RUST);
            f.path({ V(s * 36.0f, 9.2f, -17.6f), V(s * 36.0f, 9.2f, -6), V(s * 17.5f, 6.4f, -6) }, .55f, 12);
            f.paint(CONCRETE); // shelter over the outer beacons
            for (int a = -1; a <= 1; a += 2)
                for (int b = -1; b <= 1; b += 2) solid(V(s * 38.0f + a * 5.5f, 2.2f, 14 + b * 5.5f), V(.9f, 6.4f, .9f), 0, .08f);
            f.own();
            solid(V(s * 38.0f, 5.5f, 14), V(13.5f, .45f, 13.5f), 0, .08f);
            bags(V(s * 38.0f, 0, 22.5f), 0, 5), bags(V(s * 46.5f, 0, 14), PI / 2, 5);
        }
        f.paint(CONCRETE);
        stairs(V(-21.2f, 0, -13.8f), PI / 2, 2.4f, 8.6f);
        hut(V(0, 0, -46), 0);
        ringWall(66, 4.2f, 5, 22);
        cover(12, 20, 60);
    }
    void wreck() {
        beacon = { V(-2, 0, 0), V(-31, 0, 0), V(32, 0, 27) };
        padAt(V(0, 0, 45));
        auto half = [](float x) { return 10.5f * (1 - powf(fabsf(x) / 60, 3)); };
        for (int side = -1; side <= 1; side += 2)
            for (int i = -9; i <= 8; i++) {
                float x0 = i * 6.0f, x1 = x0 + 6;
                if (x0 >= -12 && x1 <= 12) continue; // broken in two
                bool door = i == -5 || i == 4;
                P2 a = { x0, side * half(x0) }, b = { x1, side * half(x1) };
                float top = 9 + 2.2f * smooth(20, 56, x1);
                f.paint(i & 1 ? RUST : RUST * .82f);
                wall(a, b, door ? 4.5f : -2, top, .5f);
                f.paint(RUSTDARK); // ribs, and the flare of the hull above the deck
                f.taper(V(x0, top * .5f, side * (half(x0) - .5f)), V(.45f, top, .9f), 1, 1.4f, 0, .03f);
                f.own();
                f.at(V((x0 + x1) / 2, top - 1.1f, side * (half((x0 + x1) / 2) + .28f)), atan2f(b.x - a.x, b.y - a.y), [&] { f.box(V(0, 0, 0), V(.14f, .7f, 5.9f), .02f); });
            }
        f.paint(WOOD);
        for (int i = -9; i <= 8; i++) {
            float x = i * 6.0f + 3;
            if (fabsf(x) < 12) continue;
            float w = tmin(half(x - 3), half(x + 3)) * 2 - .3f;
            f.paint(WOOD * (.85f + .3f * rnd01(r)));
            if (i == -4 || i == 5) { // hatches let the light in
                solid(V(x, 8.2f, w * .36f), V(6.05f, .4f, w * .28f), 0, .03f), solid(V(x, 8.2f, -w * .36f), V(6.05f, .4f, w * .28f), 0, .03f);
            } else solid(V(x, 8.2f, 0), V(6.05f, .4f, w), 0, .03f);
        }
        for (int s = -1; s <= 1; s += 2) { // torn plates where it broke
            f.paint(RUSTDARK);
            for (int i = 0; i < 5; i++) f.at(V(s * 12.2f, 3 + i * 1.3f, (i - 2) * 4.2f), 0, [&] { f.taper(V(0, 0, 0), V(.25f, 3.2f + rnd01(r) * 2, 1.4f), .3f, .2f, (rnd01(r) - .5f) * 1.6f, .02f); });
        }
        f.paint(CREAM); // the bridge
        solid(V(-42, 11.4f, 0), V(11, 6, 11), 0, .2f);
        f.paint(INKY, 80);
        f.box(V(-36.4f, 12.8f, 0), V(.2f, 1.4f, 9.2f), .03f), f.box(V(-42, 12.8f, 5.45f), V(9, 1.4f, .2f), .03f), f.box(V(-42, 12.8f, -5.45f), V(9, 1.4f, .2f), .03f);
        f.own();
        f.cyl(V(-44, 14, 0), V(-44.6f, 20, 0), 2.1f, 1.9f, 20, .1f);
        f.paint(INKY);
        f.cyl(V(-44.6f, 20, 0), V(-44.7f, 21, 0), 1.95f, 1.95f, 20, .05f);
        f.paint(IRON, 40); // a mast that fell across the sand
        f.cyl(V(16, 9, -4), V(24, .3f, -44), .5f, .22f, 10, 0);
        f.paint(RUST * .9f);
        stairs(V(4.4f, 0, -6.5f), -PI / 2, 2.4f, 8.4f);
        bags(V(5, 0, 7), .3f, 5), bags(V(32, 0, 35), 0, 5), bags(V(40, 0, 27), PI / 2, 5);
        f.paint(CONCRETE);
        wall({ 25, 22 }, { 25, 31 }, -1, 2.6f);
        hut(V(0, 0, -50), 0);
        cover(13, 22, 62);
    }
    void light() {
        beacon = { V(0, 0, 17), V(-38, 0, -4), V(38, 0, -4) };
        padAt(V(0, 0, 44));
        const float top = 28;
        for (int i = 0; i < 7; i++) { // striped tower
            float y0 = i * 4.0f, y1 = y0 + 4;
            if (i & 1) f.own();
            else f.paint(CREAM);
            f.cyl(V(0, i ? y0 : -2, 0), V(0, y1, 0), 5.6f - i * .14f, 5.6f - (i + 1) * .14f, 32, .02f);
        }
        for (int i = 0; i < 4; i++) hit(V(0, top / 2, 0), V(10.6f, top + 2, 4.4f), i * PI / 4);
        const int n = 72;
        const float da = .158f;
        for (int i = 0; i < n; i++) { // the stair winds round the outside
            float a = i * da, y = (i + 1) * top / n;
            vec3 p = V(sinf(a) * 6.9f, y - .2f, cosf(a) * 6.9f);
            f.paint(i & 1 ? CONCRETE : CONCRETE * .9f);
            solid(p, V(1.5f, .4f, 3.2f), a, .03f);
            if (i % 3 == 0) {
                f.paint(IRON, 40);
                f.pipe(V(sinf(a) * 8.4f, y, cosf(a) * 8.4f), V(sinf(a) * 8.4f, y + 1.05f, cosf(a) * 8.4f), .05f, 6);
                float b = (i + 3) * da;
                if (i + 3 < n) f.pipe(V(sinf(a) * 8.4f, y + 1.05f, cosf(a) * 8.4f), V(sinf(b) * 8.4f, y + 1.05f + 3 * top / n, cosf(b) * 8.4f), .05f, 6);
            }
        }
        const float end = (n - 1) * da;
        for (int i = 1; i < 14; i++) { // the gallery leaves a gap where the stair comes up
            float a = end + .28f + i * (2 * PI - 1.15f) / 14;
            f.paint(CONCRETE);
            solid(V(sinf(a) * 6.7f, top - .2f, cosf(a) * 6.7f), V(3.4f, .4f, 5.0f), a, .02f);
            f.paint(IRON, 40);
            f.pipe(V(sinf(a) * 9.1f, top, cosf(a) * 9.1f), V(sinf(a) * 9.1f, top + 1.1f, cosf(a) * 9.1f), .06f, 6);
        }
        f.paint(IRON);
        f.cyl(V(0, top - .2f, 0), V(0, top + .9f, 0), 3.2f, 3.2f, 24, .1f);
        f.paint(LAMP, 127);
        f.cyl(V(0, top + 1.2f, 0), V(0, top + 3.6f, 0), 1.1f, 1.1f, 20, .3f);
        f.paint(IRON, 40);
        for (int i = 0; i < 8; i++) f.pipe(V(sinf(i * PI / 4) * 2.9f, top + .8f, cosf(i * PI / 4) * 2.9f), V(sinf(i * PI / 4) * 2.9f, top + 4.4f, cosf(i * PI / 4) * 2.9f), .09f, 6);
        f.own();
        f.lathe({ { 3.7f, top + 4.3f }, { 3.5f, top + 4.8f }, { 1.6f, top + 6.4f }, { .3f, top + 7.0f }, { .12f, top + 9 }, { 0, top + 9 } }, 24);
        hit(V(0, top + 2, 0), V(4.6f, 5, 4.6f));
        for (int s = -1; s <= 1; s += 2) { // the keepers' houses
            float x = s * 38.0f;
            f.paint(CREAM);
            doorWall({ x - 8, 3 }, { x + 8, 3 }, 5, 6, 3.8f, .6f), doorWall({ x + 8, -11 }, { x - 8, -11 }, 5, 6, 3.8f, .6f);
            doorWall({ x - 8, -11 }, { x - 8, 3 }, 5, 5, 3.8f, .6f), wall({ x + 8, 3 }, { x + 8, -11 }, -1, 5, .6f);
            f.paint(RUST);
            f.at(V(x, 5, -4), PI / 2, [&] { f.side({ { -9.5f, -.1f }, { 9.5f, -.1f }, { 0, 5.2f } }, -8.0f, 8.0f, .08f); });
            hit(V(x, 5.8f, -4), V(16.4f, 1.8f, 14.4f)), hit(V(x, 7.9f, -4), V(9, 3, 14.4f));
            f.paint(CONCRETE);
            f.box(V(x + 4, 9.5f, -8), V(1.5f, 4, 1.5f), .08f);
            bags(V(x - s * 13, 0, 8), s * .5f, 5);
        }
        bags(V(5, 0, 24), .2f, 5), bags(V(-7, 0, 23), -.3f, 5);
        hut(V(0, 0, -46), 0);
        ringWall(68, 4.6f, 4, 24);
        cover(12, 22, 62);
    }
    void link(vec3 c, float yaw, float R, float th) { // one ring of the great chain, longer than wide
        f.at(c, yaw, [&] {
            const int n = 28;
            for (int i = 0; i < n; i++) {
                auto P = [&](int k) {
                    float a = 2 * PI * k / n;
                    return V(cosf(a) * R, sinf(a) * R + (sinf(a) > 0 ? 1 : -1) * (fabsf(sinf(a)) > .02f ? R * .45f : 0), 0);
                };
                f.capsule(P(i), P(i + 1), th, th, 10);
            }
        });
    }
    void plug() {
        for (int i = 0; i < 3; i++) beacon.push_back(V(sinf(i * 2 * PI / 3) * 23, 1.2f, cosf(i * 2 * PI / 3) * 23));
        auto disc = [&](float rad, float top) {
            for (int i = 0; i < 8; i++) hit(V(0, top / 2 - 1, 0), V(rad * 1.96f, top + 2, rad * .40f), i * PI / 8, true);
        };
        f.paint(BRONZE, 40);
        f.lathe({ { 36, -2 }, { 36, .4f }, { 33.6f, .4f }, { 33.6f, .8f }, { 31.2f, .8f }, { 31.2f, 1.2f }, { 0, 1.2f } }, 72);
        disc(36, .4f), disc(33.6f, .8f), disc(31.2f, 1.2f);
        f.paint(VERDI);
        for (float q : { 30.0f, 17.0f, 10.0f }) f.ring(V(0, 1.2f, 0), V(0, 1, 0), q, .16f, 72, 6);
        for (int i = 0; i < 24; i++) {
            float a = 2 * PI * i / 24;
            f.cyl(V(sinf(a) * 27.5f, 1.2f, cosf(a) * 27.5f), V(sinf(a) * 27.5f, 1.45f, cosf(a) * 27.5f), .55f, .45f, 8, .05f);
        }
        f.paint(BRONZE * .8f, 40);
        f.cyl(V(0, 1, 0), V(0, 4.5f, 0), 6.5f, 5, 40, .4f);
        for (int i = 0; i < 4; i++) hit(V(0, 2.4f, 0), V(12, 4.4f, 4.8f), i * PI / 4);
        hit(V(0, 14, 0), V(19, 20, 3.4f));
        link(V(0, 14.0f, 0), 0, 7.6f, 1.5f);
        f.paint(IRON, 40); // and up it goes, to whoever holds the other end
        float y = 14;
        for (int i = 1; i < 40; i++) {
            y += 17.6f;
            link(V(sinf(i * .35f) * i * .10f, y, cosf(i * .35f) * i * .10f), i & 1 ? PI / 2 : 0, 7.0f, 1.35f);
        }
        for (int i = 0; i < 6; i++) { // broken pipes to hide behind
            float a = i * PI / 3 + PI / 6;
            vec3 p = V(sinf(a) * 23, 1.2f, cosf(a) * 23);
            f.paint(i & 1 ? VERDI : RUST);
            f.at(p, a + PI / 2, [&] {
                f.turned(V(0, 1.1f, -3.4f), V(0, 1.1f, 3.4f), { { 1.0f, 0 }, { 1.2f, 0 }, { 1.2f, 6.8f }, { 1.0f, 6.8f }, { 1.0f, 0 } }, 20);
            });
            hit(p + V(0, 1.1f, 0), V(2.2f, 2.4f, 6.8f), a + PI / 2);
        }
        for (int i = 0; i < 3; i++) { // shelters outside the rim, one toward each crew
            float a = i * 2 * PI / 3 + PI / 3;
            vec3 p = V(sinf(a) * 55, 0, cosf(a) * 55);
            hut(p, a + PI);
            float b = i * 2 * PI / 3;
            padAt(V(sinf(b) * 56, 0, cosf(b) * 56));
        }
        cover(14, 40, 68);
    }
    void home() {
        beacon = { V(0, 0, 20) };
        f.paint(CREAM);
        for (int s = -1; s <= 1; s += 2) wall({ s * 27.0f, -34 }, { s * 27.0f, 4 }, -2, 13, 1.2f);
        wall({ -27, -34 }, { 27, -34 }, -2, 13, 1.2f);
        f.own();
        for (int i = 0; i < 7; i++) { // a vault of ribs
            float z = -33 + i * 6.2f;
            for (int k = 0; k < 14; k++) {
                float a = PI * k / 14, b = PI * (k + 1) / 14;
                f.capsule(V(cosf(a) * 27, 13 + sinf(a) * 9, z), V(cosf(b) * 27, 13 + sinf(b) * 9, z), .45f, .45f, 6);
            }
        }
        f.paint(CREAM * .9f);
        for (int k = 0; k < 14; k++) {
            float a = PI * k / 14, b = PI * (k + 1) / 14;
            vec3 A = V(cosf(a) * 27, 13 + sinf(a) * 9, 0), B = V(cosf(b) * 27, 13 + sinf(b) * 9, 0);
            f.quad(A + V(0, 0, -34), B + V(0, 0, -34), B + V(0, 0, 4), A + V(0, 0, 4), (A + B) * .5f - V(0, 13, 0));
        }
        hit(V(0, 19, -15), V(48, 5, 38));
        f.paint(LAMP, 127);
        for (int i = 0; i < 4; i++) f.box(V(0, 20.5f, -30 + i * 9.0f), V(14, .15f, .7f), .03f);
        for (int i = 0; i < 12; i++) spawn.push_back(V(-16.5f + (i % 6) * 6.6f, .1f, -26 + i / 6 * 6.0f));
        for (int s = -1; s <= 1; s += 2) {
            padAt(V(s * 15.0f, 0, 30)), padAt(V(s * 34.0f, 0, 40));
            tank(V(s * 42.0f, 0, -14), 5.5f, 13, s > 0 ? VERDI : RUST);
        }
        for (int i = 0; i < 6; i++) { // the pylons of the shore battery
            float a = i * PI / 3 + PI / 6;
            vec3 p = V(sinf(a) * 72, 0, cosf(a) * 72);
            f.paint(CONCRETE);
            solid(p + V(0, 3, 0), V(3, 8, 3), a, .3f);
            f.paint(BRONZE, 40);
            f.cyl(p + V(0, 7, 0), p + V(0, 17, 0), .8f, .4f, 12, .1f);
            f.own();
            f.ball(p + V(0, 18, 0), V(1.5f, 1.5f, 1.5f), 16, 10);
        }
        cover(8, 30, 62);
    }
    void make(int kind, u32 seed) {
        r = seed * 7919 + 13;
        if (kind == K_PUMP) pump();
        if (kind == K_WRECK) wreck();
        if (kind == K_LIGHT) light();
        if (kind == K_PLUG) plug();
        if (kind == K_HOME) home();
    }
};
