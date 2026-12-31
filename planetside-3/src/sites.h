// sites.h - the bases. Each layout is written once and gives three things: what you see, what you bump into, and where the control points are.
// Everything is in meters around the middle of the site; +z is its front.
#pragma once
#include "mold.h"

struct Box { // what stops feet and shots: a block that may be turned about the vertical
    vec3 c, h;
    float yaw, co, si;
    bool floor; // low enough to step on: walkers' maps ignore it
};
enum { K_PUMP, K_WRECK, K_LIGHT, K_PLUG, K_HOME, K_KINDS }; // refinery, depot, relay, the core, a home base

static const vec3 CONC = { .40f, .39f, .37f }, CONCD = { .27f, .27f, .265f }, SHEETC = { .33f, .355f, .36f }, SAND = { .42f, .37f, .28f }, DARKM = { .10f, .105f, .11f }, METAL = { .24f, .25f, .26f }, RUSTY = { .27f, .13f, .075f }, YEL = { .70f, .48f, .05f }, OLIVE = { .17f, .19f, .12f }, LAMP = { 1, .86f, .66f }, WINDOW = { .05f, .08f, .10f };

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
    // steel columns through a wall, a dark strip along its top; nothing in front of a door in the middle
    void frameWall(P2 a, P2 b, float h, float t, float step, float door = 0) {
        const float dx = b.x - a.x, dz = b.y - a.y, l = sqrtf(dx * dx + dz * dz), yaw = atan2f(dx, dz);
        const int n = tmax(1, (int)(l / step + .5f));
        for (int i = 0; i <= n; i++) {
            const float k = (float)i / n;
            if (door > 0 && fabsf(k - .5f) * l < door / 2 + .3f) continue;
            f.paint(METAL, MT_STEEL);
            f.at(V(a.x + dx * k, 0, a.y + dz * k), yaw, [&] { f.box(V(0, h / 2 - .5f, 0), V(t + .30f, h + 1, .34f), .03f), f.box(V(0, .25f, 0), V(t + .62f, .5f, .62f), .05f); });
        }
        f.paint(DARKM, MT_HULL);
        f.at(V((a.x + b.x) / 2, h, (a.y + b.y) / 2), yaw, [&] { f.box(V(0, 0, 0), V(t + .36f, .34f, l + .3f), .04f); });
    }
    // a wall with a doorway in its middle
    void doorWall(P2 a, P2 b, float h, float door, float doorH, float t = .8f) {
        float dx = b.x - a.x, dz = b.y - a.y, l = sqrtf(dx * dx + dz * dz), k = door / 2 / l;
        P2 p = { a.x + dx * (.5f - k), a.y + dz * (.5f - k) }, q = { a.x + dx * (.5f + k), a.y + dz * (.5f + k) };
        wall(a, p, -1, h, t), wall(q, b, -1, h, t), wall(p, q, doorH, h, t);
        vec3 keep = f.col;
        int mat = f.mat;
        f.own(MT_HULL);
        wall({ p.x, p.y }, { q.x, q.y }, doorH - .25f, doorH + .30f, t + .3f); // the lintel carries the owner's color
        const float yaw = atan2f(dx, dz);
        f.paint(YEL, MT_HAZARD);
        for (P2 e : { p, q }) f.at(V(e.x, doorH / 2 - .2f, e.y), yaw, [&] { f.box(V(0, 0, 0), V(t + .22f, doorH, .20f), .03f); });
        f.paint(LAMP, MT_GLOW);
        for (int s = -1; s <= 1; s += 2) f.at(V((a.x + b.x) / 2, doorH + .55f, (a.y + b.y) / 2), yaw, [&] { f.box(V(s * (t / 2 + .12f), 0, 0), V(.12f, .14f, tmin(2.4f, door * .5f)), .02f); });
        frameWall(a, b, h, t, 4.2f, door);
        f.paint(keep, mat);
    }
    // steps from a point upward, each a block down to the ground
    void stairs(vec3 at, float yaw, float width, float top) {
        int n = (int)ceilf(top / .4f);
        const vec3 d = V(sinf(yaw), 0, cosf(yaw)), side = V(cosf(yaw), 0, -sinf(yaw));
        for (int i = 0; i < n; i++) {
            float y = (i + 1) * top / n;
            vec3 p = at + d * (i * .75f);
            f.paint(METAL, MT_TREAD);
            solid(V(p.x, (y - 1) / 2, p.z), V(width, y + 1, .77f), yaw, .02f);
            f.paint(YEL, MT_PLAIN);
            f.at(V(p.x, y, p.z), yaw, [&] { f.box(V(0, .004f, -.35f), V(width, .02f, .06f), .004f); });
        }
        f.paint(METAL, MT_STEEL); // rails
        for (int s = -1; s <= 1; s += 2) {
            const vec3 a = at + side * (s * (width / 2 - .05f)) + V(0, top / n, 0), b = a + d * ((n - 1) * .75f) + V(0, top - top / n, 0);
            f.pipe(a + V(0, 1.0f, 0), b + V(0, 1.0f, 0), .035f, 6), f.pipe(a + V(0, .55f, 0), b + V(0, .55f, 0), .022f, 5);
            for (int i = 0; i <= 6; i++) f.pipe(mix(a, b, i / 6.0f), mix(a, b, i / 6.0f) + V(0, 1, 0), .03f, 6);
        }
    }
    void tank(vec3 at, float rad, float h, vec3 col) { // for fuel
        f.paint(col, MT_HULL);
        f.cyl(at - V(0, 1, 0), at + V(0, h, 0), rad, rad, 32, .4f);
        f.paint(CONCD, MT_CONCRETE);
        f.cyl(at - V(0, 1, 0), at + V(0, .5f, 0), rad + .45f, rad + .35f, 32, .1f);
        f.paint(METAL, MT_STEEL);
        for (float y = h * .3f; y < h; y += h * .3f) f.ring(at + V(0, y, 0), V(0, 1, 0), rad + .02f, .10f, 32, 6);
        f.own(MT_HULL);
        f.turned(at + V(0, h * .68f, 0), at + V(0, h * .68f + 1.0f, 0), { { rad + .03f, 0 }, { rad + .05f, 0 }, { rad + .05f, 1 }, { rad + .03f, 1 } }, 32);
        f.paint(METAL, MT_STEEL); // a rail round the top, a ladder, valves
        for (float y : { .55f, 1.05f }) f.ring(at + V(0, h + y, 0), V(0, 1, 0), rad - .35f, .035f, 32, 5);
        for (int i = 0; i < 16; i++) {
            const float a = i * PI / 8;
            f.pipe(at + V(sinf(a) * (rad - .35f), h, cosf(a) * (rad - .35f)), at + V(sinf(a) * (rad - .35f), h + 1.05f, cosf(a) * (rad - .35f)), .035f, 5);
        }
        for (int s = -1; s <= 1; s += 2) f.pipe(at + V(s * .28f, 0, rad + .22f), at + V(s * .28f, h + 1, rad + .22f), .035f, 6);
        for (float y = .4f; y < h + 1; y += .42f) f.pipe(at + V(-.28f, y, rad + .22f), at + V(.28f, y, rad + .22f), .022f, 5);
        f.cyl(at + V(0, h - .1f, 0), at + V(0, h + .7f, 0), .7f, .6f, 16, .08f);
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
                const float l = sqrtf((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y)), yaw = atan2f(q.x - p.x, q.y - p.y);
                f.paint(CONC, MT_CONCRETE);
                wall(p, q, -3, h, 1.0f);
                f.at(V((p.x + q.x) / 2, 0, (p.y + q.y) / 2), yaw, [&] {
                    f.paint(CONCD, MT_CONCRETE);
                    f.taper(V(0, .1f, 0), V(2.0f, 1.4f, l), .55f, 1, 0, .08f); // a wide foot
                    for (int k = -1; k <= 1; k++) f.box(V(0, h / 2, k * l * .32f), V(1.35f, h + .2f, .55f), .08f);
                    f.paint(METAL, MT_STEEL);
                    f.box(V(0, h + .06f, 0), V(1.2f, .14f, l), .03f);
                    for (int k = -3; k <= 3; k++) f.beam(V(0, h, k * l * .15f), V(.45f, h + 1.0f, k * l * .15f), .05f, .05f, .01f); // wire on top
                    for (int k = 1; k <= 3; k++) f.pipe(V(.15f * k, h + .33f * k, -l * .47f), V(.15f * k, h + .33f * k, l * .47f), .014f, 4);
                });
            }
            for (float a : { a0, a1 }) { // gate posts with a lamp
                vec3 p = V(sinf(a) * rad, 0, cosf(a) * rad);
                f.paint(CONC, MT_CONCRETE);
                solid(p + V(0, h * .5f, 0), V(2, h + 2, 2), a, .15f);
                f.at(p, a, [&] {
                    f.own(MT_HULL);
                    f.box(V(0, h * .8f, 0), V(2.1f, .8f, 2.1f), .05f);
                    f.paint(YEL, MT_HAZARD);
                    f.box(V(0, .6f, 0), V(2.08f, 1.0f, 2.08f), .05f);
                    f.paint(METAL, MT_STEEL);
                    f.cyl(V(0, h + 1, 0), V(0, h + 3.2f, 0), .10f, .08f, 8, .02f);
                    for (int s = -1; s <= 1; s += 2) f.box(V(0, h + 3.1f, s * .55f), V(.30f, .36f, .62f), .05f);
                    f.paint(LAMP, MT_GLOW);
                    for (int s = -1; s <= 1; s += 2) f.box(V(0, h + 3.05f, s * .87f), V(.24f, .26f, .04f), .01f);
                });
            }
        }
    }
    void crate(vec3 at, float s, float yaw) {
        const bool own = rnd01(r) < .25f;
        if (own) f.own(MT_HULL, .9f);
        else f.paint(rnd01(r) < .5f ? OLIVE : V(.25f, .26f, .27f), MT_HULL);
        solid(at + V(0, s * .5f, 0), V(s * .96f, s * .96f, s * .96f), yaw, .04f);
        f.at(at + V(0, s * .5f, 0), yaw, [&] {
            f.paint(DARKM, MT_STEEL); // a frame of angles, latches, a stencil
            for (int a = -1; a <= 1; a += 2)
                for (int b = -1; b <= 1; b += 2) f.box(V(a * s * .455f, 0, b * s * .455f), V(s * .11f, s, s * .11f), .015f), f.box(V(0, a * s * .455f, b * s * .455f), V(s, s * .11f, s * .11f), .015f), f.box(V(a * s * .455f, b * s * .455f, 0), V(s * .11f, s * .11f, s), .015f);
            f.paint(METAL, MT_STEEL);
            for (int a = -1; a <= 1; a += 2) f.box(V(a * s * .25f, s * .28f, s * .5f), V(s * .10f, s * .16f, .05f), .01f);
            f.paint(V(.55f, .53f, .48f));
            f.stencil("A7", V(-s * .26f, -s * .26f, s * .485f), V(1, 0, 0), V(0, 1, 0), s * .26f);
        });
    }
    void container(vec3 at, float yaw, vec3 col, const char* n) { // six meters long
        f.paint(col, MT_SHEET);
        solid(at + V(0, 1.3f, 0), V(2.44f, 2.6f, 6.06f), yaw, .03f);
        f.at(at, yaw, [&] {
            f.paint(col * .7f, MT_STEEL);
            for (int a = -1; a <= 1; a += 2) {
                for (int b = -1; b <= 1; b += 2) f.box(V(a * 1.18f, 1.3f, b * 2.98f), V(.17f, 2.66f, .17f), .02f);
                for (float y : { .08f, 2.54f }) f.box(V(a * 1.19f, y, 0), V(.14f, .17f, 6.1f), .02f), f.box(V(0, y, a * 3.0f), V(2.44f, .17f, .14f), .02f);
            }
            f.paint(METAL, MT_STEEL); // doors
            f.box(V(0, 1.3f, 3.05f), V(.05f, 2.3f, .03f), .005f);
            for (float x : { -.85f, -.35f, .35f, .85f }) f.pipe(V(x, .2f, 3.08f), V(x, 2.42f, 3.08f), .022f, 6), f.box(V(x, 1.05f, 3.10f), V(.22f, .05f, .03f), .005f);
            f.paint(V(.62f, .60f, .55f));
            f.stencil(n, V(1.226f, 1.7f, .9f), V(0, 0, -1), V(0, 1, 0), .5f), f.stencil(n, V(-1.226f, 1.7f, -.9f), V(0, 0, 1), V(0, 1, 0), .5f);
        });
    }
    void barrier(vec3 at, float yaw, float w) { // poured concrete to crouch behind
        f.paint(CONC, MT_CONCRETE);
        f.at(at, yaw, [&] {
            const int n = tmax(1, (int)(w / 2.1f + .5f));
            for (int i = 0; i < n; i++) {
                const float x = (i - (n - 1) / 2.0f) * w / n;
                f.paint(CONC, MT_CONCRETE);
                f.taper(V(x, .12f, 0), V(w / n - .05f, .55f, .80f), 1, .62f, 0, .04f), f.taper(V(x, .68f, 0), V(w / n - .05f, .66f, .46f), 1, .62f, 0, .04f);
                f.paint(YEL, MT_HAZARD);
                f.box(V(x, .93f, 0), V(w / n - .10f, .10f, .37f), .02f);
            }
        });
        hit(at + V(0, .3f, 0), V(w, 1.4f, .7f), yaw);
    }
    void bags(vec3 at, float yaw, float w) { // sandbags to crouch behind
        f.at(at, yaw, [&] {
            for (int y = 0; y < 4; y++)
                for (int i = 0; i < (int)(w / .62f); i++) {
                    float k = .86f + .2f * rnd01(r);
                    f.paint(V(.36f, .31f, .22f) * k, MT_BURLAP);
                    Xf old = f.m;
                    f.m = mul(f.m, Xf{ V(0, 0, 1), V(1, 0, 0), V(0, 1, 0), V(-w / 2 + .31f + i * .62f + (y & 1 ? .22f : 0), .10f + y * .235f, (rnd01(r) - .5f) * .05f) });
                    f.loft({ { -.33f, 0, 0, .13f, .05f, 2.4f }, { -.27f, 0, 0, .25f, .115f, 2.8f }, { 0, 0, 0, .28f, .135f, 2.8f }, { .27f, 0, 0, .25f, .115f, 2.8f }, { .33f, 0, 0, .13f, .05f, 2.4f } }, 10);
                    f.m = old;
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
            const float kind = rnd01(r);
            if (kind < .3f) bags(p, yaw, 4.2f);
            else if (kind < .6f) barrier(p, yaw, 4.2f);
            else {
                crate(p, 1.7f, yaw);
                if (rnd01(r) < .6f) crate(p + V(cosf(yaw) * 1.9f, 0, -sinf(yaw) * 1.9f), 1.25f, yaw + .3f);
            }
        }
    }
    void unit(vec3 at, float yaw, float s) { // a cooling unit on a roof
        f.at(at, yaw, [&] {
            f.paint(SHEETC, MT_HULL);
            f.box(V(0, .6f * s, 0), V(2.0f * s, 1.2f * s, 1.5f * s), .06f);
            f.paint(DARKM, MT_GUN);
            f.cyl(V(0, 1.19f * s, 0), V(0, 1.28f * s, 0), .55f * s, .55f * s, 18, .03f);
            for (int i = 0; i < 6; i++) f.box(V(0, (.25f + i * .15f) * s, .76f * s), V(1.6f * s, .06f * s, .04f), .01f);
        });
    }
    void hut(vec3 at, float yaw) { // where fighters come from: three walls and a roof
        auto put = [&](vec3 c, vec3 s) {
            vec3 q = V(c.x * cosf(yaw) + c.z * sinf(yaw), c.y, -c.x * sinf(yaw) + c.z * cosf(yaw));
            solid(at + q, s, yaw, .08f);
        };
        f.paint(SAND, MT_SHEET);
        put(V(0, 1.7f, -4), V(12, 5.4f, .7f)), put(V(-6, 1.7f, 0), V(.7f, 5.4f, 8.7f)), put(V(6, 1.7f, 0), V(.7f, 5.4f, 8.7f));
        f.own(MT_HULL);
        put(V(0, 4.6f, .4f), V(13.4f, .5f, 10.2f));
        f.at(at, yaw, [&] {
            f.paint(LAMP, MT_GLOW);
            f.box(V(0, 4.31f, 0), V(6, .08f, .35f), .02f);
            f.paint(METAL, MT_STEEL);
            for (int s = -1; s <= 1; s += 2)
                for (float z : { -4.2f, 0.0f, 4.35f }) f.box(V(s * 6, 2.0f, z), V(.95f, 5.0f, .30f), .03f);
            for (int i = -2; i <= 2; i++) f.box(V(i * 2.9f, 4.30f, .4f), V(.18f, .26f, 9.9f), .02f);
            f.paint(DARKM, MT_TECH); // racks along the back
            for (int i = -2; i <= 2; i++) f.box(V(i * 2.1f, 1.15f, -3.35f), V(1.7f, 2.3f, .55f), .05f);
            f.paint(YEL, MT_HAZARD);
            f.box(V(0, 4.62f, 5.52f), V(12.6f, .30f, .06f), .01f);
            f.paint(V(.62f, .60f, .55f));
            f.stencil("DECK", V(-1.5f, 2.7f, -3.64f), V(1, 0, 0), V(0, 1, 0), 1.0f);
            unit(V(-3, 4.8f, -2), 0, .9f);
        });
        for (int i = 0; i < 6; i++) {
            vec3 c = V(-4 + (i % 3) * 4.0f, 0, i / 3 * 3.0f - 1);
            spawn.push_back(at + V(c.x * cosf(yaw) + c.z * sinf(yaw), .1f, -c.x * sinf(yaw) + c.z * cosf(yaw)));
        }
    }
    void padAt(vec3 at) { // where machines are made
        pad.push_back(at);
        f.paint(CONCD, MT_CONCRETE);
        f.cyl(at - V(0, .6f, 0), at + V(0, .10f, 0), 7, 7, 32, .05f);
        f.paint(YEL, MT_HAZARD);
        f.turned(at + V(0, .10f, 0), at + V(0, .13f, 0), { { 6.7f, 0 }, { 6.7f, .03f }, { 6.1f, .03f }, { 6.1f, 0 } }, 40);
        f.own(MT_PLAIN);
        for (int i = 0; i < 4; i++) f.at(at, i * PI / 2 + PI / 4, [&] { f.box(V(0, .11f, 4.4f), V(.5f, .05f, 2.0f), .01f); });
        f.box(at + V(0, .11f, 0), V(.45f, .05f, 3.0f), .01f), f.box(at + V(0, .11f, 0), V(3.0f, .052f, .45f), .01f);
        for (int i = 0; i < 12; i++) f.at(at, i * PI / 6, [&] {
            f.paint(METAL, MT_STEEL);
            f.cyl(V(0, .08f, 6.88f), V(0, .20f, 6.88f), .13f, .10f, 8, .02f);
            f.own(MT_GLOW);
            f.ball(V(0, .21f, 6.88f), V(.07f, .05f, .07f), 8, 4, 0);
        });
    }

    void pump() { // a refinery: a hall with two turbines, tanks and pipes on both sides
        beacon = { V(0, 0, 0), V(38, 0, 14), V(-38, 0, 14) };
        padAt(V(0, 0, 44));
        f.paint(SHEETC, MT_SHEET);
        doorWall({ -17, 12 }, { 17, 12 }, 8, 9, 4.6f), doorWall({ 17, -12 }, { -17, -12 }, 8, 9, 4.6f);
        doorWall({ -17, -12 }, { -17, 12 }, 8, 8, 4.6f), doorWall({ 17, 12 }, { 17, -12 }, 8, 8, 4.6f);
        f.paint(CONCD, MT_CONCRETE);
        solid(V(0, 8.3f, 7.6f), V(35.6f, .6f, 10), 0, .08f), solid(V(0, 8.3f, -7.6f), V(35.6f, .6f, 10), 0, .08f);
        for (int i = -3; i <= 3; i++) {
            f.paint(METAL, MT_STEEL);
            f.box(V(i * 5.0f, 7.8f, 0), V(.35f, .5f, 24), .03f);
            f.paint(CONC, MT_CONCRETE);
            for (int s = -1; s <= 1; s += 2) f.box(V(i * 5.0f, 9.0f, s * 12.4f), V(1.9f, 1.0f, .5f), .08f); // parapet
        }
        f.paint(LAMP, MT_GLOW);
        for (int i = -1; i <= 1; i++)
            for (int s = -1; s <= 1; s += 2) f.box(V(i * 10.0f + 2.5f, 7.92f, s * 6.5f), V(3.2f, .08f, .35f), .02f);
        unit(V(8, 8.6f, 7), 0, 1), unit(V(-10, 8.6f, -7), PI, 1.1f), unit(V(-5, 8.6f, -7.4f), PI, 1.1f);
        for (int s = -1; s <= 1; s += 2) { // the turbines
            const vec3 c = V(s * 10.0f, 0, 0);
            f.paint(CONCD, MT_CONCRETE);
            f.cyl(c - V(0, .5f, 0), c + V(0, .4f, 0), 2.4f, 2.3f, 8, .08f);
            f.paint(METAL, MT_HULL);
            f.cyl(c + V(0, .3f, 0), c + V(0, 3.3f, 0), 1.95f, 1.95f, 28, .12f);
            f.own(MT_HULL);
            f.cyl(c + V(0, 1.5f, 0), c + V(0, 2.1f, 0), 2.0f, 2.0f, 28, .04f);
            f.paint(DARKM, MT_TECH);
            f.cyl(c + V(0, 3.2f, 0), c + V(0, 4.3f, 0), 1.5f, 1.1f, 20, .1f);
            f.paint(METAL, MT_STEEL);
            f.pipe(c + V(0, 4, 0), c + V(0, 8, 0), .5f, 14);
            for (int i = 0; i < 12; i++) f.at(c, i * PI / 6, [&] { f.cyl(V(0, 3.25f, 1.75f), V(0, 3.42f, 1.75f), .10f, .09f, 6, 0); });
            f.box(c + V(0, 1.2f, 1.95f), V(1.3f, 1.4f, .35f), .04f);
            f.paint(V(.2f, .9f, .6f), MT_GLOW);
            for (int i = 0; i < 3; i++) f.box(c + V(-.35f + i * .35f, 1.55f, 2.14f), V(.18f, .10f, .02f), .004f);
            hit(V(s * 10.0f, 2, 0), V(3.6f, 5, 3.6f)), hit(V(s * 10.0f, 2, 0), V(3.6f, 5, 3.6f), PI / 4);
            tank(V(s * 36.0f, 0, -24), 6.5f, 11, s > 0 ? V(.50f, .49f, .46f) : V(.36f, .38f, .36f));
            f.paint(V(.30f, .31f, .31f), MT_STEEL);
            f.path({ V(s * 36.0f, 9.2f, -17.6f), V(s * 36.0f, 9.2f, -6), V(s * 17.5f, 6.4f, -6) }, .45f, 14), f.path({ V(s * 34.6f, 9.4f, -17.6f), V(s * 34.6f, 9.4f, -7.4f), V(s * 17.5f, 6.9f, -7.4f) }, .28f, 12);
            for (float z : { -14.0f, -9.0f }) f.ring(V(s * 36.0f, 9.2f, z), V(0, 0, 1), .50f, .11f, 14, 6);
            f.beam(V(s * 35.3f, 0, -9.5f), V(s * 35.3f, 9.0f, -9.5f), .35f, .35f, .04f);
            hit(V(s * 35.3f, 4, -9.5f), V(.5f, 10, .5f));
            for (int a = -1; a <= 1; a += 2) // shelter over the outer points
                for (int b = -1; b <= 1; b += 2) {
                    f.paint(METAL, MT_STEEL);
                    solid(V(s * 38.0f + a * 5.5f, 2.2f, 14 + b * 5.5f), V(.6f, 6.4f, .6f), 0, .06f);
                    f.beam(V(s * 38.0f + a * 5.5f, 3.9f, 14 + b * 5.5f), V(s * 38.0f + a * 3.8f, 5.3f, 14 + b * 5.5f), .2f, .2f, .03f), f.beam(V(s * 38.0f + a * 5.5f, 3.9f, 14 + b * 5.5f), V(s * 38.0f + a * 5.5f, 5.3f, 14 + b * 3.8f), .2f, .2f, .03f);
                    f.paint(YEL, MT_HAZARD);
                    f.box(V(s * 38.0f + a * 5.5f, .7f, 14 + b * 5.5f), V(.68f, 1.2f, .68f), .04f);
                }
            f.own(MT_HULL);
            solid(V(s * 38.0f, 5.5f, 14), V(13.5f, .45f, 13.5f), 0, .08f);
            f.paint(LAMP, MT_GLOW);
            f.box(V(s * 38.0f, 5.24f, 14), V(.35f, .08f, 5), .02f);
            bags(V(s * 38.0f, 0, 22.5f), 0, 5), barrier(V(s * 46.5f, 0, 14), PI / 2, 5);
        }
        for (int s = -1; s <= 1; s += 2) { // flare stacks behind
            f.paint(METAL, MT_STEEL);
            f.cyl(V(s * 20.0f, -1, -30), V(s * 20.0f, 22, -30), .8f, .55f, 16, .05f);
            f.paint(V(.60f, .16f, .10f), MT_HULL);
            for (float y : { 15.0f, 19.0f }) f.cyl(V(s * 20.0f, y, -30), V(s * 20.0f, y + 1.6f, -30), .70f, .66f, 16, .02f);
            hit(V(s * 20.0f, 9, -30), V(1.5f, 22, 1.5f));
        }
        stairs(V(-21.2f, 0, -13.8f), PI / 2, 2.4f, 8.6f);
        hut(V(0, 0, -46), 0);
        ringWall(66, 4.2f, 5, 22);
        cover(12, 20, 60);
    }
    void wreck() { // a depot: two long halls end to end with a yard between them, containers all round
        beacon = { V(-2, 0, 0), V(-31, 0, 0), V(32, 0, 27) };
        padAt(V(0, 0, 45));
        const float hw = 10.5f, top = 9.3f;
        for (int side = -1; side <= 1; side += 2)
            for (int i = -9; i <= 8; i++) {
                float x0 = i * 6.0f, x1 = x0 + 6;
                if (x0 >= -12 && x1 <= 12) continue; // the yard
                bool door = i == -5 || i == 4;
                P2 a = { x0, side * hw }, b = { x1, side * hw };
                f.paint(i < 0 ? SHEETC : SAND * .9f, MT_SHEET);
                wall(a, b, door ? 4.5f : -2, top, .5f);
                f.paint(METAL, MT_STEEL); // columns
                f.box(V(x0, top * .5f, side * hw), V(.40f, top + .2f, .95f), .03f), f.box(V(x0, .3f, side * hw), V(.7f, .8f, 1.2f), .05f);
                if (door) {
                    f.paint(YEL, MT_HAZARD);
                    f.box(V((x0 + x1) / 2, 4.55f, side * hw), V(6, .35f, .72f), .03f);
                    f.paint(LAMP, MT_GLOW);
                    f.box(V((x0 + x1) / 2, 4.95f, side * (hw + .36f)), V(2.2f, .16f, .12f), .02f);
                } else {
                    f.paint(WINDOW, MT_GLASS);
                    f.box(V((x0 + x1) / 2, 6.2f, side * hw), V(3.6f, .9f, .58f), .02f);
                }
                f.own(MT_HULL);
                f.box(V((x0 + x1) / 2, top - .75f, side * (hw + .06f)), V(5.6f, .7f, .50f), .03f);
            }
        for (int s = -1; s <= 1; s += 2) { // the far ends
            f.paint(s < 0 ? SHEETC : SAND * .9f, MT_SHEET);
            doorWall({ s * 54.0f, -hw }, { s * 54.0f, hw }, top, 7, 4.6f, .5f);
            f.paint(METAL, MT_STEEL); // the open ends toward the yard
            f.box(V(s * 12.0f, 7.75f, 0), V(.5f, .7f, 21.6f), .05f);
            f.paint(YEL, MT_HAZARD);
            f.box(V(s * 11.72f, 7.75f, 0), V(.06f, .45f, 20.4f), .01f);
            for (int e = -1; e <= 1; e += 2) f.box(V(s * 12.0f, 1.2f, e * hw), V(.62f, 2.0f, 1.05f), .04f);
        }
        for (int i = -9; i <= 8; i++) { // the roof one can walk on
            float x = i * 6.0f + 3, w = hw * 2 - .3f;
            if (fabsf(x) < 12) continue;
            f.paint(CONCD * (.94f + .12f * rnd01(r)), MT_CONCRETE);
            if (i == -4 || i == 5) { // hatches let the light in
                solid(V(x, 8.2f, w * .36f), V(6.05f, .4f, w * .28f), 0, .03f), solid(V(x, 8.2f, -w * .36f), V(6.05f, .4f, w * .28f), 0, .03f);
                f.paint(YEL, MT_HAZARD);
                for (int s = -1; s <= 1; s += 2) f.box(V(x, 8.42f, s * w * .225f), V(6, .06f, .3f), .01f);
            } else solid(V(x, 8.2f, 0), V(6.05f, .4f, w), 0, .03f);
            f.paint(METAL, MT_STEEL); // girders below
            f.box(V(x - 3, 7.75f, 0), V(.25f, .5f, w), .03f);
            if (i & 1) f.paint(LAMP, MT_GLOW), f.box(V(x, 7.95f, 0), V(.35f, .08f, 4), .02f);
        }
        f.paint(SHEETC, MT_HULL); // the control room on top
        solid(V(-42, 11.4f, 0), V(11, 6, 11), 0, .15f);
        f.paint(WINDOW, MT_GLASS);
        for (int s = -1; s <= 1; s += 2) f.box(V(-42 + s * 5.5f, 12.7f, 0), V(.12f, 1.5f, 9.4f), .03f), f.box(V(-42, 12.7f, s * 5.5f), V(9.4f, 1.5f, .12f), .03f);
        f.paint(METAL, MT_STEEL);
        for (int s = -1; s <= 1; s += 2)
            for (int k = -2; k <= 2; k++) f.box(V(-42 + s * 5.52f, 12.7f, k * 2.3f), V(.20f, 1.6f, .14f), .02f), f.box(V(-42 + k * 2.3f, 12.7f, s * 5.52f), V(.14f, 1.6f, .20f), .02f);
        f.own(MT_HULL);
        f.box(V(-42, 14.5f, 0), V(12, .4f, 12), .08f);
        f.paint(METAL, MT_STEEL);
        f.cyl(V(-44, 14.6f, 2), V(-44, 23, 2), .16f, .08f, 10, .02f), f.pipe(V(-39.5f, 14.6f, -3), V(-39.5f, 19, -3), .06f, 8);
        for (float y : { 17.0f, 19.0f, 21.0f }) f.pipe(V(-45.1f, y, 2), V(-42.9f, y, 2), .04f, 6);
        f.paint(V(1, .08f, .04f), MT_GLOW);
        f.ball(V(-44, 23.1f, 2), V(.12f, .14f, .12f), 10, 6);
        unit(V(-22, 8.4f, 5), 0, 1.1f), unit(V(30, 8.4f, -4), .0f, 1.2f), unit(V(46, 8.4f, 3), PI / 2, 1.1f);
        stairs(V(4.4f, 0, -6.5f), -PI / 2, 2.4f, 8.4f);
        barrier(V(5, 0, 7), .3f, 5), bags(V(32, 0, 35), 0, 5), bags(V(40, 0, 27), PI / 2, 5);
        f.paint(CONC, MT_CONCRETE);
        wall({ 25, 22 }, { 25, 31 }, -1, 2.6f);
        const vec3 BLUE = V(.07f, .16f, .27f), RED = V(.34f, .09f, .06f), GREEN = V(.10f, .20f, .13f), GREY = V(.30f, .31f, .31f); // the yard
        container(V(29, 0, -26), PI / 2, RED, "H4X"), container(V(29, 0, -28.6f), PI / 2, BLUE, "KN7"), container(V(29.6f, 2.62f, -27.3f), PI / 2, GREY, "223");
        container(V(-26, 0, -30), .12f, GREEN, "D19"), container(V(-22.9f, 0, -30.4f), .12f, GREY, "804");
        container(V(-33, 0, 28), PI / 2 + .1f, BLUE, "L55"), container(V(-34, 0, 34), PI / 2, RED, "T20");
        container(V(48, 0, 38), .7f, GREEN, "V88");
        hut(V(0, 0, -50), 0);
        cover(11, 22, 62);
    }
    void light() { // a relay: a tower with a stair round it, radar on top, two low barracks
        beacon = { V(0, 0, 17), V(-38, 0, -4), V(38, 0, -4) };
        padAt(V(0, 0, 44));
        const float top = 28;
        for (int i = 0; i < 7; i++) {
            float y0 = i * 4.0f, y1 = y0 + 4;
            f.paint(i & 1 ? CONC : CONC * .93f, MT_CONCRETE);
            f.cyl(V(0, i ? y0 : -2, 0), V(0, y1, 0), 5.6f - i * .14f, 5.6f - (i + 1) * .14f, 32, .02f);
            f.paint(METAL, MT_STEEL);
            f.ring(V(0, y1, 0), V(0, 1, 0), 5.6f - (i + 1) * .14f, .12f, 32, 6);
            for (int k = 0; k < 4; k++) f.at(V(0, y0 + 2.2f, 0), k * PI / 2 + i * .7f, [&] {
                f.paint(WINDOW, MT_GLASS), f.box(V(0, 0, 5.52f - i * .14f), V(.5f, 1.3f, .16f), .03f);
                f.paint(METAL, MT_STEEL), f.box(V(0, .75f, 5.55f - i * .14f), V(.75f, .14f, .3f), .02f);
            });
        }
        f.own(MT_HULL);
        for (float y : { 12.0f, 24.0f }) f.turned(V(0, y, 0), V(0, y + 1.6f, 0), { { 5.65f - y * .035f, 0 }, { 5.65f - y * .035f, 1.6f }, { 5.4f - y * .035f, 1.6f } }, 32);
        for (int i = 0; i < 4; i++) hit(V(0, top / 2, 0), V(10.6f, top + 2, 4.4f), i * PI / 4);
        const int n = 72;
        const float da = .158f;
        for (int i = 0; i < n; i++) { // the stair winds round the outside
            float a = i * da, y = (i + 1) * top / n;
            vec3 p = V(sinf(a) * 6.9f, y - .2f, cosf(a) * 6.9f);
            f.paint(METAL, MT_TREAD);
            solid(p, V(1.5f, .4f, 3.2f), a, .03f);
            if (i % 3 == 0) {
                f.paint(METAL, MT_STEEL);
                f.pipe(V(sinf(a) * 8.4f, y, cosf(a) * 8.4f), V(sinf(a) * 8.4f, y + 1.05f, cosf(a) * 8.4f), .05f, 6);
                float b = (i + 3) * da;
                if (i + 3 < n)
                    for (float u : { .55f, 1.05f }) f.pipe(V(sinf(a) * 8.4f, y + u, cosf(a) * 8.4f), V(sinf(b) * 8.4f, y + u + 3 * top / n, cosf(b) * 8.4f), u > 1 ? .05f : .03f, 6);
                f.beam(V(sinf(a) * 5.2f, y - 1.5f, cosf(a) * 5.2f), V(sinf(a) * 8.0f, y - .35f, cosf(a) * 8.0f), .14f, .14f, .02f);
            }
        }
        const float end = (n - 1) * da;
        for (int i = 1; i < 14; i++) { // the gallery leaves a gap where the stair comes up
            float a = end + .28f + i * (2 * PI - 1.15f) / 14;
            f.paint(METAL, MT_TREAD);
            solid(V(sinf(a) * 6.7f, top - .2f, cosf(a) * 6.7f), V(3.4f, .4f, 5.0f), a, .02f);
            f.paint(METAL, MT_STEEL);
            f.pipe(V(sinf(a) * 9.1f, top, cosf(a) * 9.1f), V(sinf(a) * 9.1f, top + 1.1f, cosf(a) * 9.1f), .06f, 6);
            const float b = a + (2 * PI - 1.15f) / 14;
            if (i < 13)
                for (float u : { .55f, 1.1f }) f.pipe(V(sinf(a) * 9.1f, top + u, cosf(a) * 9.1f), V(sinf(b) * 9.1f, top + u, cosf(b) * 9.1f), .04f, 6);
        }
        f.paint(SHEETC, MT_HULL); // the room at the top, eight sided, with windows all round
        f.cyl(V(0, top - .2f, 0), V(0, top + 1.3f, 0), 3.0f, 3.0f, 8, .08f);
        f.paint(WINDOW, MT_GLASS);
        f.cyl(V(0, top + 1.2f, 0), V(0, top + 2.9f, 0), 2.8f, 2.95f, 8, .02f);
        f.paint(METAL, MT_STEEL);
        for (int i = 0; i < 8; i++) f.beam(V(cosf(i * PI / 4) * 2.88f, top + 1.2f, sinf(i * PI / 4) * 2.88f), V(cosf(i * PI / 4) * 3.02f, top + 2.95f, sinf(i * PI / 4) * 3.02f), .16f, .16f, .02f);
        f.own(MT_HULL);
        f.cyl(V(0, top + 2.85f, 0), V(0, top + 3.35f, 0), 3.5f, 3.3f, 8, .08f);
        hit(V(0, top + 2, 0), V(4.6f, 5, 4.6f));
        f.paint(METAL, MT_STEEL); // a mast with bars, two dishes
        f.cyl(V(0, top + 3.3f, 0), V(0, top + 14, 0), .28f, .12f, 12, .03f);
        for (int i = 0; i < 4; i++) f.at(V(0, top + 6.5f + i * 2, 0), i * .8f, [&] { f.pipe(V(-1.4f + i * .25f, 0, 0), V(1.4f - i * .25f, 0, 0), .05f, 6), f.pipe(V(-1.4f + i * .25f, -.5f, 0), V(-1.4f + i * .25f, .5f, 0), .03f, 5), f.pipe(V(1.4f - i * .25f, -.5f, 0), V(1.4f - i * .25f, .5f, 0), .03f, 5); });
        for (int s = -1; s <= 1; s += 2) f.at(V(s * 1.5f, top + 4.7f, 0), s * 1.1f, [&] {
            f.paint(V(.55f, .55f, .53f), MT_HULL);
            Xf old = f.m;
            f.m = mul(f.m, Xf{ V(1, 0, 0), V(0, 0, 1), V(0, -1, 0), V(0, 0, .3f) });
            f.lathe({ { .12f, 0 }, { .82f, .18f }, { 1.50f, .72f }, { 1.45f, .75f }, { .8f, .26f }, { .12f, .12f } }, 26);
            f.m = old;
            f.paint(METAL, MT_STEEL);
            f.pipe(V(0, 0, .3f), V(0, 0, 1.7f), .05f, 6), f.pipe(V(0, -1.4f, -.1f), V(0, 0, .3f), .10f, 8);
        }, .25f);
        for (int s = -1; s <= 1; s += 2) { // barracks
            float x = s * 38.0f;
            f.paint(SAND, MT_SHEET);
            doorWall({ x - 8, 3 }, { x + 8, 3 }, 5, 6, 3.8f, .6f), doorWall({ x + 8, -11 }, { x - 8, -11 }, 5, 6, 3.8f, .6f);
            doorWall({ x - 8, -11 }, { x - 8, 3 }, 5, 5, 3.8f, .6f), wall({ x + 8, 3 }, { x + 8, -11 }, -1, 5, .6f);
            frameWall({ x + 8, 3 }, { x + 8, -11 }, 5, .6f, 4.2f);
            f.paint(CONCD, MT_CONCRETE);
            solid(V(x, 5.3f, -4), V(17.2f, .5f, 15.2f), 0, .08f);
            f.own(MT_HULL);
            for (int e = -1; e <= 1; e += 2) f.box(V(x, 5.75f, -4 + e * 7.4f), V(17.0f, .5f, .3f), .04f), f.box(V(x + e * 8.4f, 5.75f, -4), V(.3f, .5f, 14.6f), .04f);
            f.paint(LAMP, MT_GLOW);
            f.box(V(x, 5.02f, -4), V(6, .08f, .35f), .02f);
            unit(V(x + 4, 5.55f, -8), 0, 1), unit(V(x - 3, 5.55f, -1), PI / 2, .8f);
            f.paint(METAL, MT_STEEL);
            f.pipe(V(x - 6, 5.5f, -9), V(x - 6, 9.5f, -9), .05f, 6);
            bags(V(x - s * 13, 0, 8), s * .5f, 5);
        }
        barrier(V(5, 0, 24), .2f, 5), bags(V(-7, 0, 23), -.3f, 5);
        hut(V(0, 0, -46), 0);
        ringWall(68, 4.6f, 4, 24);
        cover(12, 22, 62);
    }
    void plug() { // the core: a round platform with a reactor in its middle that throws its light into the sky
        for (int i = 0; i < 3; i++) beacon.push_back(V(sinf(i * 2 * PI / 3) * 23, 1.2f, cosf(i * 2 * PI / 3) * 23));
        auto disc = [&](float rad, float top) {
            for (int i = 0; i < 8; i++) hit(V(0, top / 2 - 1, 0), V(rad * 1.96f, top + 2, rad * .40f), i * PI / 8, true);
        };
        f.paint(CONCD, MT_CONCRETE);
        f.lathe({ { 36, -2 }, { 36, .4f }, { 33.6f, .4f }, { 33.6f, .8f }, { 31.2f, .8f }, { 31.2f, 1.2f }, { 26, 1.2f } }, 72);
        f.paint(METAL, MT_TREAD);
        f.lathe({ { 26, 1.2f }, { 9, 1.2f } }, 72);
        f.paint(CONC, MT_CONCRETE);
        f.lathe({ { 9, 1.2f }, { 0, 1.2f } }, 72);
        disc(36, .4f), disc(33.6f, .8f), disc(31.2f, 1.2f);
        f.paint(YEL, MT_HAZARD);
        for (float q : { 30.6f, 9.4f }) f.lathe({ { q + .3f, 1.2f }, { q + .3f, 1.23f }, { q - .3f, 1.23f }, { q - .3f, 1.2f } }, 72);
        f.own(MT_GLOW, .8f);
        f.lathe({ { 26.15f, 1.2f }, { 26.15f, 1.24f }, { 25.9f, 1.24f }, { 25.9f, 1.2f } }, 72);
        for (int i = 0; i < 12; i++) f.at(V(0, 1.2f, 0), i * PI / 6, [&] { // ducts from the rim to the middle
            f.paint(DARKM, MT_HULL);
            f.box(V(0, .02f, 17.5f), V(.8f, .10f, 15.5f), .03f);
        });
        f.paint(CONC, MT_CONCRETE); // the reactor
        f.cyl(V(0, 1, 0), V(0, 2.6f, 0), 6.6f, 6.0f, 12, .2f);
        f.paint(METAL, MT_HULL);
        f.lathe({ { 5.2f, 2.5f }, { 5.0f, 4.6f }, { 3.4f, 5.4f }, { 3.4f, 6.4f }, { 2.6f, 6.9f }, { 0, 6.9f } }, 32);
        for (int i = 0; i < 4; i++) hit(V(0, 2.4f, 0), V(12, 4.4f, 4.8f), i * PI / 4);
        for (int i = 0; i < 2; i++) hit(V(0, 14, 0), V(8.6f, 22, 5), i * PI / 2);
        f.own(MT_GLOW);
        f.cyl(V(0, 6.8f, 0), V(0, 21.2f, 0), 1.35f, 1.35f, 24, .05f);
        for (int i = 0; i < 6; i++) { // coils
            const float y = 8.0f + i * 2.4f;
            f.paint(METAL, MT_STEEL);
            f.ring(V(0, y, 0), V(0, 1, 0), 2.35f, .42f, 32, 10);
            f.paint(V(.40f, .19f, .08f), MT_STEEL);
            f.ring(V(0, y, 0), V(0, 1, 0), 2.35f, .48f, 32, 4);
        }
        for (int i = 0; i < 4; i++) f.at(V(0, 0, 0), i * PI / 2 + PI / 4, [&] { // four legs that hold the head
            f.paint(DARKM * 1.4f, MT_HULL);
            f.side({ { 2.9f, 21.8f }, { 3.6f, 22.4f }, { 4.6f, 21.0f }, { 5.1f, 6.0f }, { 6.2f, 1.0f }, { 4.6f, 1.0f }, { 3.7f, 6.0f }, { 3.5f, 19.6f } }, -.55f, .55f, .08f);
            f.own(MT_ARMOR);
            f.box(V(0, 12.5f, 4.92f), V(.8f, 7, .35f), .05f);
            f.paint(YEL, MT_HAZARD);
            f.box(V(0, 3.4f, 5.72f), V(1.2f, 1.2f, .7f), .05f);
        });
        f.paint(METAL, MT_HULL);
        f.lathe({ { 0, 21.0f }, { 3.2f, 21.0f }, { 4.0f, 21.8f }, { 4.0f, 23.2f }, { 3.0f, 24.2f }, { 2.0f, 24.2f }, { 1.7f, 23.2f }, { 0, 23.2f } }, 32);
        f.own(MT_GLOW);
        f.cyl(V(0, 23.1f, 0), V(0, 23.4f, 0), 1.65f, 1.65f, 24, .05f);
        for (int i = 0; i < 6; i++) { // blast walls on the platform
            float a = i * PI / 3 + PI / 6;
            vec3 p = V(sinf(a) * 23, 1.2f, cosf(a) * 23);
            f.at(p, a + PI / 2, [&] {
                f.paint(CONC, MT_CONCRETE);
                f.taper(V(0, 1.05f, 0), V(2.1f, 2.3f, 6.8f), .5f, .96f, 0, .10f);
                f.paint(YEL, MT_HAZARD);
                f.box(V(0, 2.05f, 0), V(1.22f, .22f, 6.6f), .03f);
                f.own(MT_HULL);
                for (int s = -1; s <= 1; s += 2) f.box(V(0, 1.0f, s * 2.6f), V(1.75f, 1.1f, .55f), .05f);
            });
            hit(p + V(0, 1.1f, 0), V(1.9f, 2.4f, 6.8f), a + PI / 2);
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
    void home() { // a hangar, four pads, fuel, and pylons that keep strangers out
        beacon = { V(0, 0, 20) };
        f.paint(SHEETC, MT_SHEET);
        for (int s = -1; s <= 1; s += 2) wall({ s * 27.0f, -34 }, { s * 27.0f, 4 }, -2, 13, 1.2f);
        wall({ -27, -34 }, { 27, -34 }, -2, 13, 1.2f);
        auto arc = [](int k, float z) {
            const float a = PI * k / 14;
            return V(cosf(a) * 27, 13 + sinf(a) * 9, z);
        };
        for (int i = 0; i < 7; i++) { // a vault of ribs
            float z = -33 + i * 6.2f;
            f.paint(METAL, MT_STEEL);
            for (int k = 0; k < 14; k++) f.beam(arc(k, z), arc(k + 1, z), .7f, .5f, .04f);
            for (int s = -1; s <= 1; s += 2) f.box(V(s * 27.0f, 6, z), V(1.9f, 14.5f, .6f), .05f);
        }
        f.paint(SHEETC * .9f, MT_SHEET);
        for (int k = 0; k < 14; k++) {
            vec3 A = arc(k, 0), B = arc(k + 1, 0);
            f.quad(A + V(0, 0, -34), B + V(0, 0, -34), B + V(0, 0, 4), A + V(0, 0, 4), (A + B) * .5f - V(0, 13, 0));
            f.tri(V(0, 13, -34.3f), A + V(0, 0, -34.3f), B + V(0, 0, -34.3f), V(0, 0, -1)), f.tri(V(0, 13, -33.7f), A + V(0, 0, -33.7f), B + V(0, 0, -33.7f), V(0, 0, 1));
        }
        f.own(MT_HULL); // the mouth in the crew's color
        for (int k = 0; k < 14; k++) f.beam(arc(k, 4.3f), arc(k + 1, 4.3f), 1.1f, 1.5f, .05f);
        for (int s = -1; s <= 1; s += 2) f.box(V(s * 27.0f, 6, 4.4f), V(1.6f, 14.5f, 1.2f), .06f);
        hit(V(0, 19, -15), V(48, 5, 38));
        f.paint(YEL, MT_HAZARD);
        for (int s = -1; s <= 1; s += 2) f.box(V(s * 27.0f, 1.2f, 4.5f), V(1.7f, 2.4f, 1.26f), .04f);
        f.paint(LAMP, MT_GLOW);
        for (int i = 0; i < 4; i++) f.box(V(0, 20.5f, -30 + i * 9.0f), V(14, .15f, .7f), .03f);
        f.paint(DARKM * 1.5f, MT_TECH);
        for (int i = -4; i <= 4; i++) f.box(V(i * 5.4f, 2.4f, -33.0f), V(4.6f, 5.4f, .7f), .06f);
        for (int i = 0; i < 12; i++) spawn.push_back(V(-16.5f + (i % 6) * 6.6f, .1f, -26 + i / 6 * 6.0f));
        for (int s = -1; s <= 1; s += 2) {
            padAt(V(s * 15.0f, 0, 30)), padAt(V(s * 34.0f, 0, 40));
            tank(V(s * 42.0f, 0, -14), 5.5f, 11, V(.44f, .44f, .42f));
            container(V(s * 32.5f, 0, -24), 0, s > 0 ? V(.07f, .16f, .27f) : V(.34f, .09f, .06f), s > 0 ? "LK2" : "B30");
        }
        for (int i = 0; i < 6; i++) { // the pylons
            float a = i * PI / 3 + PI / 6;
            vec3 p = V(sinf(a) * 72, 0, cosf(a) * 72);
            f.paint(CONC, MT_CONCRETE);
            solid(p + V(0, 3, 0), V(3, 8, 3), a, .3f);
            f.at(p, a, [&] {
                f.paint(METAL, MT_HULL);
                f.taper(V(0, 11.5f, 0), V(1.8f, 9, 1.8f), .45f, .45f, 0, .10f);
                f.own(MT_HULL);
                f.box(V(0, 6.2f, 0), V(3.1f, .9f, 3.1f), .08f);
                f.paint(METAL, MT_STEEL);
                for (int k = 0; k < 3; k++) f.ring(V(0, 16.2f + k * 1.1f, 0), V(0, 1, 0), 1.0f, .13f, 20, 8);
                f.own(MT_GLOW);
                f.cyl(V(0, 15.8f, 0), V(0, 19, 0), .42f, .42f, 14, .06f);
            });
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
