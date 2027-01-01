// sites.h - the bases. Each layout is written once and gives three things: what you see, what you bump into, and where the control points are.
// Everything is in meters around the middle of the site; +z is its front.
#pragma once
#include "mold.h"
#include "scapes.h"

struct Box { // what stops feet and shots: a block that may be turned about the vertical
    vec3 c, h;
    float yaw, co, si;
    bool floor; // low enough to step on: walkers' maps ignore it
};
enum { K_PUMP, K_WRECK, K_LIGHT, K_PLUG, K_HOME, K_CAMP, K_FACTORY, K_MINE, K_LAUNCH, K_CABLE, K_TOWN, K_RAIL, K_PLAIN, K_CARGO, K_YARD, K_BUNKER, K_KINDS }; // refinery, depot, relay, the core, a fortress, a landing camp ...
static const char* const KINDNAME[K_KINDS] = { "REFINERY", "DEPOT", "RELAY", "THE CORE", "FORTRESS", "LANDING", "FACTORY", "PIT", "LAUNCH FIELD", "CABLE STATION", "TOWN", "RAIL YARD", "FIELD POST", "CARGO STATION", "CONTAINER YARD", "REDOUBT" };

static const vec3 CONC = { .40f, .39f, .37f }, CONCD = { .27f, .27f, .265f }, SHEETC = { .33f, .355f, .36f }, SAND = { .42f, .37f, .28f }, DARKM = { .10f, .105f, .11f }, METAL = { .24f, .25f, .26f }, RUSTY = { .27f, .13f, .075f }, YEL = { .70f, .48f, .05f }, OLIVE = { .17f, .19f, .12f }, LAMP = { 1, .86f, .66f }, WINDOW = { .05f, .08f, .10f };

struct SiteGeo {
    Forge f;
    std::vector<Box> box;
    std::vector<vec3> beacon, pad, spawn;
    struct Deco { // something from ggscapes that stands here
        int s;
        vec3 p;
        float yaw, k;
    };
    struct Field { // an exit of the spawn room: only the owner's people pass
        vec3 c;
        float yaw, w, h;
    };
    std::vector<Deco> deco;
    std::vector<Field> field;
    Box room = {};              // the inside of the spawn room
    vec3 power = { 0, 0, 0 }, store = { 0, 0, 0 }, dock = { 0, 0, 0 }; // where the lights are cut, where supply lies, where trucks unload
    bool lit = false;           // has a power room
    u32 r = 1;
    static constexpr float WALL = 94;

    void model(int s, vec3 at, float yaw = 0, float k = 1) {
        deco.push_back({ s, at, yaw, k });
        const float co = cosf(yaw), si = sinf(yaw);
        for (const auto& l : scapes().lump[s]) hit(at + V(l.c.x * co + l.c.z * si, l.c.y, -l.c.x * si + l.c.z * co) * k, l.h * (2 * k), yaw);
    }
    // the same with its long side along x (or along z)
    void lay(int s, vec3 at, bool alongX, bool turned_ = false, float k = 1) {
        const vec3 d = scapes().hi[s] - scapes().lo[s];
        model(s, at, ((d.x > d.z) == alongX ? 0 : PI / 2) + (turned_ ? PI : 0), k);
    }
    bool open_(vec3 p, float room_) const { // nothing stands here yet
        for (const Box& b : box) {
            const vec3 d = p - b.c;
            const float x = d.x * b.co - d.z * b.si, z = d.x * b.si + d.z * b.co;
            if (fabsf(x) < b.h.x + room_ && fabsf(z) < b.h.z + room_) return false;
        }
        for (vec3 b : beacon) if (flat_(p - b) < room_ + 7) return false;
        for (vec3 b : pad) if (flat_(p - b) < room_ + 8) return false;
        return flat_(p - store) > room_ + 9 && flat_(p - power) > room_ + 9 && flat_(p - dock) > room_ + 8;
    }
    static float flat_(vec3 d) { return sqrtf(d.x * d.x + d.z * d.z); }
    // what every base has: a spawn room no enemy can enter, a power room, a store, two pads and a wall with gates
    void anatomy(bool wall_ = true, bool power_ = true) {
        const vec3 c = V(0, 0, -76);
        const float w = 18, d = 13, h = 5;
        f.paint(SHEETC, MT_HULL);
        doorWall({ c.x - w / 2, c.z + d / 2 }, { c.x + w / 2, c.z + d / 2 }, h, 5, 3.4f, .7f), wall({ c.x - w / 2, c.z - d / 2 }, { c.x + w / 2, c.z - d / 2 }, -1, h, .7f);
        doorWall({ c.x - w / 2, c.z - d / 2 }, { c.x - w / 2, c.z + d / 2 }, h, 5, 3.4f, .7f), doorWall({ c.x + w / 2, c.z - d / 2 }, { c.x + w / 2, c.z + d / 2 }, h, 5, 3.4f, .7f);
        f.own(MT_HULL);
        solid(c + V(0, h + .25f, 0), V(w + 1.4f, .5f, d + 1.4f), 0, .08f);
        f.paint(METAL, MT_STEEL);
        for (int s = -1; s <= 1; s += 2) f.box(c + V(0, h + .7f, s * d / 2), V(w, .4f, .4f), .05f), f.box(c + V(s * w / 2, h + .7f, 0), V(.4f, .4f, d), .05f);
        unit(c + V(-4, h + .5f, 1), 0, 1.1f), unit(c + V(4, h + .5f, -2), PI, 1.1f);
        f.cyl(c + V(0, h + .5f, 0), c + V(0, h + 9, 0), .14f, .07f, 10, .02f);
        f.own(MT_GLOW), f.ball(c + V(0, h + 9.1f, 0), V(.22f, .22f, .22f), 12, 8);
        f.paint(DARKM, MT_TECH); // lockers
        for (int i = -3; i <= 3; i++) f.box(c + V(i * 2.3f, 1.2f, -d / 2 + .75f), V(2.0f, 2.4f, .6f), .05f);
        hit(c + V(0, 1.2f, -d / 2 + .75f), V(16, 2.4f, .6f));
        f.paint(LAMP, MT_GLOW);
        for (int s = -1; s <= 1; s += 2) f.box(c + V(s * 4.5f, h - .06f, 0), V(3, .1f, .4f), .02f);
        room = { c + V(0, h / 2 - .2f, 0), V(w / 2 + .2f, h / 2 + .6f, d / 2 + .2f), 0, 1, 0, false };
        field = { { c + V(0, 0, d / 2), 0, 5, 3.4f }, { c + V(-w / 2, 0, 0), PI / 2, 5, 3.4f }, { c + V(w / 2, 0, 0), PI / 2, 5, 3.4f } };
        for (int i = 0; i < 12; i++) spawn.push_back(c + V(-6.0f + (i % 6) * 2.4f, .1f, i / 6 * 3.0f - 1.6f));
        if (power_) { // the generator, and the switch in front of it
            const vec3 q = V(26, 0, -48);
            lit = true, power = q + V(0, 0, 1.6f);
            f.paint(CONC, MT_CONCRETE);
            doorWall({ q.x - 6, q.z + 5.5f }, { q.x + 6, q.z + 5.5f }, 4.6f, 5, 3.4f, .6f), wall({ q.x - 6, q.z - 5.5f }, { q.x + 6, q.z - 5.5f }, -1, 4.6f, .6f);
            doorWall({ q.x - 6, q.z - 5.5f }, { q.x - 6, q.z + 5.5f }, 4.6f, 5, 3.4f, .6f), wall({ q.x + 6, q.z - 5.5f }, { q.x + 6, q.z + 5.5f }, -1, 4.6f, .6f);
            f.paint(CONCD, MT_CONCRETE);
            solid(q + V(0, 4.85f, 0), V(13.2f, .5f, 12.2f), 0, .08f);
            f.paint(YEL, MT_HAZARD);
            f.box(q + V(0, 5.15f, 5.9f), V(12.4f, .5f, .3f), .04f);
            f.paint(METAL, MT_HULL); // the machine itself
            solid(q + V(0, .9f, -2.9f), V(8, 1.9f, 2.6f), 0, .12f);
            f.paint(DARKM, MT_TECH);
            f.box(q + V(-2, 2.2f, -2.9f), V(2.4f, 1.0f, 2.0f), .08f);
            for (int i = 0; i < 3; i++) f.ring(q + V(1.0f + i * .9f, 1.9f, -2.9f), V(1, 0, 0), .85f, .16f, 20, 8);
            f.own(MT_GLOW), f.pipe(q + V(.6f, 1.9f, -2.9f), q + V(3.3f, 1.9f, -2.9f), .42f, 14);
            f.paint(METAL, MT_STEEL);
            solid(q + V(0, .55f, -.3f), V(1.5f, 1.3f, .5f), 0, .05f); // the switch
            f.paint(V(.95f, .45f, .08f), MT_GLOW), f.box(q + V(0, 1.0f, -.03f), V(1.1f, .3f, .04f), .01f);
            f.paint(METAL, MT_STEEL), f.path({ q + V(3.5f, 2, -3.6f), q + V(3.5f, 4.2f, -3.6f), q + V(3.5f, 4.2f, 4.6f) }, .16f, 10), f.path({ q + V(-3.5f, 2, -3.6f), q + V(-3.5f, 4.2f, -3.6f), q + V(-3.5f, 4.2f, 4.6f) }, .16f, 10);
            f.paint(LAMP, MT_GLOW), f.box(q + V(0, 4.54f, 1), V(3, .1f, .4f), .02f);
        }
        {   // the store: a roof on posts, shelves, pallets, a yellow square for the truck
            const vec3 q = V(-26, 0, -48);
            store = q, dock = q + V(0, 0, 13);
            f.paint(METAL, MT_STEEL);
            for (int a = -1; a <= 1; a += 2)
                for (int b = -1; b <= 1; b += 2) solid(q + V(a * 6.5f, 2.3f, b * 5.0f), V(.45f, 6, .45f), 0, .04f);
            f.paint(SHEETC, MT_SHEET);
            solid(q + V(0, 5.2f, 0), V(14.4f, .35f, 11.6f), 0, .05f);
            wall({ q.x - 6.5f, q.z - 5 }, { q.x + 6.5f, q.z - 5 }, -1, 5, .4f);
            f.own(MT_HULL), f.box(q + V(0, 4.9f, 5.8f), V(14, .7f, .2f), .03f);
            f.paint(METAL, MT_STEEL);
            for (int i = -1; i <= 1; i++) {
                for (float y : { .5f, 1.5f, 2.5f }) f.box(q + V(i * 4.1f, y, -3.6f), V(3.6f, .08f, 1.3f), .01f);
                for (int s = -1; s <= 1; s += 2) f.box(q + V(i * 4.1f + s * 1.8f, 1.5f, -3.6f), V(.1f, 3.2f, 1.3f), .01f);
                hit(q + V(i * 4.1f, 1.4f, -3.6f), V(3.8f, 3.2f, 1.4f));
                for (int k = 0; k < 5; k++) {
                    const float s = .55f + .3f * rnd01(r);
                    f.paint(k & 1 ? OLIVE : V(.30f, .28f, .22f), MT_HULL), f.box(q + V(i * 4.1f - 1.2f + (k % 3) * 1.2f, (k < 3 ? .54f : 1.54f) + s / 2, -3.6f), V(s * 1.2f, s, .9f), .04f);
                }
            }
            crate(q + V(-4.2f, 0, .6f), 1.5f, .1f), crate(q + V(-4.4f, 1.5f, .5f), 1.1f, .5f), crate(q + V(4.3f, 0, .2f), 1.6f, -.2f);
            f.paint(YEL, MT_HAZARD);
            for (int s = -1; s <= 1; s += 2) f.box(dock + V(s * 3.4f, .03f, 0), V(.35f, .08f, 9), .01f), f.box(dock + V(0, .03f, s * 4.5f), V(7, .08f, .35f), .01f);
        }
        padAt(V(-32, 0, -74)), padAt(V(32, 0, -74));
        if (wall_) ringWall(WALL, 4.6f, 4, 26);
    }
    // a building one can walk through: a door in every side, a roof, lamps
    void hall(vec3 c, float w, float d, float h, vec3 col, int mat = MT_SHEET, float door = 6) {
        f.paint(col, mat);
        const float x0 = c.x - w / 2, x1 = c.x + w / 2, z0 = c.z - d / 2, z1 = c.z + d / 2, dh = tmin(4.2f, h - 1);
        doorWall({ x0, z1 }, { x1, z1 }, h, door, dh, .6f), doorWall({ x1, z0 }, { x0, z0 }, h, door, dh, .6f);
        doorWall({ x0, z0 }, { x0, z1 }, h, tmin(door, d * .5f), dh, .6f), doorWall({ x1, z1 }, { x1, z0 }, h, tmin(door, d * .5f), dh, .6f);
        f.paint(CONCD, MT_CONCRETE);
        solid(V(c.x, h + .25f, c.z), V(w + 1.2f, .5f, d + 1.2f), 0, .08f);
        f.own(MT_HULL);
        for (int s = -1; s <= 1; s += 2) f.box(V(c.x, h + .72f, c.z + s * d / 2), V(w, .5f, .35f), .04f), f.box(V(c.x + s * w / 2, h + .72f, c.z), V(.35f, .5f, d), .04f);
        for (float x = x0 + 5; x < x1 - 3; x += 7) {
            f.paint(METAL, MT_STEEL), f.box(V(x, h - .25f, c.z), V(.3f, .5f, d), .03f);
            f.paint(LAMP, MT_GLOW), f.box(V(x + 2, h - .06f, c.z), V(.4f, .1f, tmin(4.0f, d * .4f)), .02f);
        }
        unit(V(c.x + w * .25f, h + .5f, c.z - d * .2f), 0, 1.1f);
        if (w > 20) unit(V(c.x - w * .28f, h + .5f, c.z + d * .2f), PI / 2, 1);
    }
    void shelter(vec3 c, float s = 11) { // a roof on four posts over a control point
        for (int a = -1; a <= 1; a += 2)
            for (int b = -1; b <= 1; b += 2) {
                f.paint(METAL, MT_STEEL);
                solid(c + V(a * s / 2, 2.2f, b * s / 2), V(.6f, 6.4f, .6f), 0, .06f);
                f.beam(c + V(a * s / 2, 3.9f, b * s / 2), c + V(a * (s / 2 - 1.7f), 5.3f, b * s / 2), .2f, .2f, .03f), f.beam(c + V(a * s / 2, 3.9f, b * s / 2), c + V(a * s / 2, 5.3f, b * (s / 2 - 1.7f)), .2f, .2f, .03f);
                f.paint(YEL, MT_HAZARD), f.box(c + V(a * s / 2, .7f, b * s / 2), V(.68f, 1.2f, .68f), .04f);
            }
        f.own(MT_HULL);
        solid(c + V(0, 5.5f, 0), V(s + 2.5f, .45f, s + 2.5f), 0, .08f);
        f.paint(LAMP, MT_GLOW), f.box(c + V(0, 5.24f, 0), V(.35f, .08f, 5), .02f);
    }
    void bunker(vec3 c, float w = 15, float d = 12) { // thick sloped concrete with slits
        f.paint(CONC, MT_CONCRETE);
        const float h = 3.9f;
        auto side_ = [&](float a) { // a wall with a door, and a foot of concrete left and right of it
            const float l = a == 0 || a == PI ? w : d, o = (a == 0 || a == PI ? d : w) / 2, co = cosf(a), si = sinf(a);
            auto P = [&](float x, float z) { return P2{ c.x + x * co + z * si, c.z - x * si + z * co }; };
            f.paint(CONC, MT_CONCRETE);
            doorWall(P(-l / 2, o), P(l / 2, o), h, 5, 3.2f, 1.1f);
            f.paint(CONC, MT_CONCRETE);
            for (int s = -1; s <= 1; s += 2) f.at(c, a, [&] { f.taper(V(s * (l / 4 + 1.6f), 1.2f, o + .8f), V(l / 2 - 3.0f, 2.6f, 1.7f), 1, .15f, -.7f, .08f); });
        };
        for (int i = 0; i < 4; i++) side_(i * PI / 2);
        f.paint(CONCD, MT_CONCRETE);
        solid(c + V(0, h + .5f, 0), V(w + 2.6f, 1.0f, d + 2.6f), 0, .25f);
        f.own(MT_HULL);
        for (int s = -1; s <= 1; s += 2) f.box(c + V(0, h + .5f, s * (d / 2 + 1.34f)), V(w * .5f, .5f, .1f), .02f);
        f.paint(LAMP, MT_GLOW), f.box(c + V(0, h - .05f, 0), V(4, .1f, .4f), .02f);
    }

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
            if (!ok || flat_(p - dock) < 10 || fabsf(p.x) < 5) continue; // the way through the front gate stays open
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
            unit(V(-3, 4.8f, -2), 0, .9f);
        });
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
        anatomy();
        cover(15, 24, 84);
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
        container(V(49, 0, -26), PI / 2, RED, "H4X"), container(V(49, 0, -28.6f), PI / 2, BLUE, "KN7"), container(V(49.6f, 2.62f, -27.3f), PI / 2, GREY, "223");
        container(V(-46, 0, -30), .12f, GREEN, "D19"), container(V(-42.9f, 0, -30.4f), .12f, GREY, "804");
        container(V(-33, 0, 28), PI / 2 + .1f, BLUE, "L55"), container(V(-34, 0, 34), PI / 2, RED, "T20");
        container(V(48, 0, 38), .7f, GREEN, "V88");
        anatomy();
        cover(14, 24, 84);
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
        anatomy();
        cover(15, 24, 84);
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
            if (i == 1) continue; // that is where the spawn room is
            float a = i * 2 * PI / 3 + PI / 3;
            vec3 p = V(sinf(a) * 55, 0, cosf(a) * 55);
            hut(p, a + PI);
        }
        padAt(V(0, 0, 58));
        anatomy(false);
        cover(18, 42, 88);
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
        for (int s = -1; s <= 1; s += 2) {
            padAt(V(s * 15.0f, 0, 30)), padAt(V(s * 34.0f, 0, 40));
            tank(V(s * 42.0f, 0, -14), 5.5f, 11, V(.44f, .44f, .42f));
            container(V(s * 32.5f, 0, -24), 0, s > 0 ? V(.07f, .16f, .27f) : V(.34f, .09f, .06f), s > 0 ? "LK2" : "B30");
        }
        beacon.push_back(V(-58, 0, 22)), beacon.push_back(V(58, 0, 22)), beacon.push_back(V(0, 0, -12)); // a fortress has four
        bunker(V(-58, 0, 22)), bunker(V(58, 0, 22));
        anatomy(false);
        ringWall(WALL, 7.5f, 4, 22);
        for (int i = 0; i < 4; i++) { // a tower in every corner
            const float a = i * PI / 2 + PI / 4;
            model(S_watch, V(sinf(a) * 84, 0, cosf(a) * 84), a);
        }
        cover(12, 46, 84);
    }
    void camp() { // where an army lands that holds nothing here: nobody can take it
        beacon = { V(0, 0, 0) };
        anatomy(false, false);
        for (int s = -1; s <= 1; s += 2) {
            padAt(V(s * 20.0f, 0, 34)), padAt(V(s * 44.0f, 0, 8));
            model(S_watch, V(s * 62.0f, 0, 46), 0);
            lay(S_containers, V(s * 66.0f, 0, -30), false);
            hut(V(s * 40.0f, 0, -24), s * -PI / 2);
            barrier(V(s * 30.0f, 0, 62), 0, 8.4f), barrier(V(s * 56.0f, 0, 66), s * .4f, 8.4f);
        }
        model(S_satdish, V(-52, 0, -60), .6f), model(S_genset, V(50, 0, -64), .4f);
        cover(10, 24, 84);
    }
    void factory() { // three halls and the chimneys between them
        beacon = { V(0, 0, 2), V(-44, 0, 28), V(44, 0, 28) };
        padAt(V(0, 0, 52));
        hall(V(0, 0, 2), 34, 24, 9, SHEETC, MT_SHEET, 8);
        hall(V(-44, 0, 28), 20, 16, 6, V(.33f, .17f, .12f), MT_CONCRETE), hall(V(44, 0, 28), 20, 16, 6, V(.33f, .17f, .12f), MT_CONCRETE);
        lay(S_sawtooth, V(-62, 0, -16), false);
        model(S_chimney, V(52, 0, -8)), model(S_chimney, V(63, 0, -22), 1);
        lay(S_boiler, V(60, 0, 6), false), lay(S_conveyor, V(24, 0, 30), false);
        for (int s = -1; s <= 1; s += 2) { // the crane that runs through the big hall
            f.paint(YEL, MT_HULL), f.box(V(s * 8.0f, 7.4f, 2), V(.8f, .9f, 23), .06f);
            f.paint(METAL, MT_STEEL), f.pipe(V(s * 8.0f, 7.0f, -3), V(s * 8.0f, 4.6f, -3), .05f, 6), f.box(V(s * 8.0f, 4.4f, -3), V(.5f, .6f, .5f), .08f);
            f.paint(DARKM, MT_TECH), solid(V(s * 12.0f, .9f, -4), V(3.2f, 2.0f, 2.0f), 0, .08f), solid(V(s * 12.0f, .9f, 8), V(3.2f, 2.0f, 2.0f), 0, .08f);
        }
        model(S_genset, V(-20, 0, 34), .3f), model(S_drums, V(18, 0, 26), .8f), model(S_goods, V(-14, 0, 24), .2f), model(S_goods, V(66, 0, 44), 1.2f);
        anatomy();
        cover(13, 22, 84);
    }
    void mine() { // the floor of an open pit
        beacon = { V(0, 0, 4), V(-46, 0, 20), V(44, 0, 26) };
        padAt(V(0, 0, 50));
        bunker(V(0, 0, 4)), shelter(V(-46, 0, 20)), shelter(V(44, 0, 26));
        lay(S_digger, V(-58, 0, -14), false), lay(S_dumper, V(24, 0, -14), true), lay(S_dumper, V(64, 0, 2), false, true);
        lay(S_conveyor, V(-24, 0, 24), false), lay(S_conveyor, V(-22, 0, -16), true), model(S_rig, V(62, 0, -28));
        model(S_boiler, V(24, 0, 44), .2f), model(S_drums, V(14, 0, 22), 0), model(S_genset, V(-16, 0, 34), 1.3f);
        for (int i = 0; i < 6; i++) { // what was dug up
            const float a = i * 1.05f + .35f;
            const vec3 p = V(sinf(a) * 76, 0, cosf(a) * 76);
            if (open_(p, 6)) model(i & 1 ? S_granite : S_granite2, p, a, 1.4f);
        }
        anatomy();
        cover(14, 22, 84);
    }
    void launch() { // a rocket that never left
        beacon = { V(0, 0, -14), V(-46, 0, 16), V(46, 0, 16) };
        padAt(V(0, 0, 66));
        model(S_launchpad, V(0, 0, 26)), model(S_launcher, V(0, scapes().hi[S_launchpad].y * .5f, 26));
        bunker(V(0, 0, -14)), hall(V(-46, 0, 16), 18, 16, 6, WHITE_()), hall(V(46, 0, 16), 18, 16, 6, WHITE_());
        model(S_fuel, V(-34, 0, 48), .4f), model(S_fuel, V(34, 0, 48), -.4f), model(S_domes, V(64, 0, -14)), model(S_satdish, V(-62, 0, -12), .5f);
        lay(S_pipes, V(-60, 0, 42), false), model(S_genset, V(20, 0, -26), .2f);
        anatomy();
        cover(13, 24, 84);
    }
    static vec3 WHITE_() { return V(.50f, .51f, .50f); }
    void cable() { // where the great cable was held: winches, a switchyard, masts
        beacon = { V(0, 0, 4), V(-42, 0, 24), V(42, 0, 24) };
        padAt(V(0, 0, 46));
        hall(V(0, 0, 4), 30, 22, 8, CONC, MT_CONCRETE, 8);
        for (int s = -1; s <= 1; s += 2) { // two drums the size of a house
            const vec3 c = V(s * 9.0f, 4.0f, 4);
            f.paint(METAL, MT_STEEL), f.cyl(c - V(1.6f, 0, 0), c + V(1.6f, 0, 0), 1.9f, 1.9f, 28, .05f);
            f.paint(YEL, MT_HULL);
            for (int e = -1; e <= 1; e += 2) f.cyl(c + V(e * 1.9f - .15f, 0, 0), c + V(e * 1.9f + .15f, 0, 0), 2.9f, 2.9f, 32, .05f), f.box(c + V(e * 2.5f, -2.2f, 0), V(.7f, 3.6f, 2.6f), .06f);
            f.paint(DARKM, MT_RUBBER);
            for (int k = -2; k <= 2; k++) f.ring(c + V(k * .6f, 0, 0), V(1, 0, 0), 2.15f, .30f, 28, 8);
            hit(c - V(0, 1, 0), V(6, 6, 5.6f));
        }
        shelter(V(-42, 0, 24)), shelter(V(42, 0, 24));
        lay(S_substation, V(58, 0, -12), false), model(S_lattice, V(-60, 0, -14), .4f), model(S_relay, V(-64, 0, 48));
        lay(S_pipes, V(-20, 0, 34), true), model(S_genset, V(22, 0, 30), .1f), model(S_drums, V(-22, 0, -16), .7f);
        anatomy();
        cover(13, 22, 84);
    }
    void town() { // streets, and three squares with a control point each
        beacon = { V(0, 0, 0), V(-46, 0, 18), V(46, 0, 22) };
        padAt(V(0, 0, 62));
        shelter(V(-46, 0, 18), 9), shelter(V(46, 0, 22), 9), shelter(V(0, 0, 0), 9);
        anatomy(false);
        auto fits = [&](int s, vec3 p, float yaw) {
            const vec3 a = scapes().lo[s], b = scapes().hi[s];
            const float hx = (b.x - a.x) / 2 + 2.5f, hz = (b.z - a.z) / 2 + 2.5f;
            const bool side_ = fabsf(sinf(yaw)) > .7f;
            const vec3 h = side_ ? V(hz, 0, hx) : V(hx, 0, hz);
            for (const Box& o : box)
                if (fabsf(o.c.x - p.x) < h.x + fabsf(o.co) * o.h.x + fabsf(o.si) * o.h.z && fabsf(o.c.z - p.z) < h.z + fabsf(o.si) * o.h.x + fabsf(o.co) * o.h.z) return false;
            auto far_ = [&](vec3 q, float m) { return fabsf(q.x - p.x) > h.x + m || fabsf(q.z - p.z) > h.z + m; };
            for (vec3 q : beacon) if (!far_(q, 9)) return false;
            for (vec3 q : pad) if (!far_(q, 8)) return false;
            return far_(power, 9) && far_(store, 9) && far_(dock, 8) && far_(V(0, 0, -76), 15);
        };
        static const int HOUSE[10] = { S_townhouse, S_townhouse2, S_ruin, S_townhouse, S_ruin2, S_townhouse2, S_bombed, S_flats, S_townhouse, S_block };
        for (int ring = 0; ring < 2; ring++) // along the streets first, then what still finds room
            for (int j = -4; j <= 4; j++)
                for (int i = -4; i <= 4; i++) {
                    const vec3 p = V(i * 21.0f + (ring ? 10 : 0), 0, j * 19.0f + (ring ? 9 : 4));
                    if (flat_(p) > 96) continue;
                    const int s = HOUSE[hash2(i, j, r + ring) % 10];
                    const float yaw = (hash2(j, i, r + 5) & 3) * PI / 2;
                    if (fits(s, p, yaw)) model(s, p, yaw);
                    else if (fits(S_ruin, p, yaw)) model(S_ruin, p, yaw);
                }
        for (int i = 0; i < 9; i++) {
            const float a = i * .7f + .2f, d = 26 + (i % 3) * 20.0f;
            const vec3 p = V(sinf(a) * d, 0, cosf(a) * d);
            if (open_(p, 2.5f)) model(i % 3 == 0 ? S_carwreck : i % 3 == 1 ? S_lamp : S_rubblewall, p, a * 2);
        }
        cover(10, 20, 84);
    }
    void rail() { // four tracks, and trains that will not run again
        beacon = { V(0, 0, 2), V(-46, 0, 30), V(46, 0, 30) };
        padAt(V(0, 0, 60));
        for (float z : { -22.0f, 14.0f, 20.0f, 44.0f }) {
            f.paint(V(.20f, .185f, .17f), MT_ROCK), f.taper(V(0, 0, z), V(176, .30f, 3.9f), 1, .72f, 0, .02f);
            for (float x = -86; x <= 86; x += 1.6f) f.paint(V(.15f, .11f, .08f), MT_BARK), f.box(V(x, .17f, z), V(.26f, .14f, 2.5f), .01f);
            f.paint(METAL, MT_STEEL);
            for (int s = -1; s <= 1; s += 2) f.box(V(0, .31f, z + s * .74f), V(176, .16f, .09f), .01f);
        }
        hall(V(0, 0, 2), 30, 15, 7, V(.30f, .22f, .16f), MT_SHEET, 7), shelter(V(-46, 0, 31), 10), shelter(V(46, 0, 31), 10);
        auto train = [&](float z, float x, std::initializer_list<int> cars) {
            for (int s : cars) {
                const vec3 d = scapes().hi[s] - scapes().lo[s];
                const float l = tmax(d.x, d.z);
                lay(s, V(x + l / 2, .3f, z), true), x += l + 1.2f;
            }
        };
        train(-22, -84, { S_engine, S_coalcar, S_coalcar, S_tankcar }), train(14, 24, { S_tankcar, S_tankcar, S_coalcar }), train(20, -84, { S_coalcar, S_coalcar }), train(44, 16, { S_engine, S_tankcar, S_coalcar });
        model(S_watch, V(-30, 0, 56), 0), model(S_goods, V(20, 0, 30), .1f), model(S_goods, V(-18, 0, 32), 1.4f), model(S_lamp, V(-16, 0, -14)), model(S_lamp, V(16, 0, -14));
        anatomy();
        cover(12, 22, 84);
    }
    void plain() { // a post in the open: a bunker, two shelters, sandbags and wire
        beacon = { V(0, 0, 0), V(-44, 0, 22), V(44, 0, 22) };
        padAt(V(0, 0, 50));
        bunker(V(0, 0, 0), 17, 13), shelter(V(-44, 0, 22)), shelter(V(44, 0, 22));
        model(S_watch, V(-24, 0, 36), 0), model(S_watch, V(26, 0, -16), PI), model(S_satdish, V(62, 0, -10), 2), model(S_truckwreck, V(-62, 0, -12), .7f), model(S_carwreck, V(60, 0, 48), 2.2f), model(S_drums, V(-26, 0, -12));
        for (int i = 0; i < 12; i++) {
            const float a = i * PI / 6 + .26f;
            bags(V(sinf(a) * 27, 0, cosf(a) * 27), a, 6.2f);
        }
        for (int s = -1; s <= 1; s += 2)
            for (int i = -1; i <= 1; i++) bags(V(s * 44.0f + i * 9, 0, 34 - abs(i) * 4.0f), i * .5f, 5.6f);
        anatomy();
        cover(15, 32, 84);
    }
    void stack(vec3 at, bool alongX, int high, u32 seed) {
        static const vec3 C[5] = { { .07f, .16f, .27f }, { .34f, .09f, .06f }, { .10f, .20f, .13f }, { .30f, .31f, .31f }, { .42f, .26f, .07f } };
        static const char* const N[6] = { "H4X", "KN7", "223", "D19", "L55", "T20" };
        for (int i = 0; i < high; i++) container(at + V(0, i * 2.62f, 0), (alongX ? PI / 2 : 0) + ((int)(hash2(i, 3, seed) % 5) - 2) * .02f, C[hash2(i, 1, seed) % 5], N[hash2(i, 2, seed) % 6]);
    }
    void cargo() { // the great crane, and what it never unloaded
        beacon = { V(0, 0, 36), V(-50, 0, 30), V(50, 0, 30) }; // the first in front of the crane: what hangs and lies under it leaves no way in
        padAt(V(0, 0, 66));
        lay(S_boxcrane, V(0, 0, 8), true);
        shelter(V(-50, 0, 30)), shelter(V(50, 0, 30));
        for (int i = -2; i <= 2; i++)
            for (int s = -1; s <= 1; s += 2)
                if (i && open_(V(i * 9.0f, 0, 8 + s * 11.0f), 3.2f)) stack(V(i * 9.0f, 0, 8 + s * 11.0f), false, 1 + (i + 2 + (s > 0)) % 3, i * 7 + s + 40);
        lay(S_containers, V(-64, 0, -8), false), lay(S_containers, V(62, 0, -10), false, true), model(S_goods, V(-26, 0, 46), .3f), model(S_truckwreck, V(28, 0, 50), 1.9f);
        anatomy();
        cover(12, 24, 84);
    }
    void yard() { // containers in rows, three high, lanes between them
        beacon = { V(0, 0, 0), V(-42, 0, 22), V(42, 0, 22) };
        padAt(V(0, 0, 58));
        hall(V(0, 0, 0), 20, 16, 6.5f, V(.42f, .26f, .07f));
        shelter(V(-42, 0, 22)), shelter(V(42, 0, 22));
        model(S_crane, V(64, 0, -8), .5f);
        for (int j = -2; j <= 5; j++)
            for (int i = -6; i <= 6; i++) {
                const vec3 p = V(i * 12.0f + (j & 1 ? 4 : 0), 0, j * 9.0f + 2);
                if (flat_(p) < 88 && hash2(i, j, 77) % 10 < 7 && open_(p, 3.4f)) stack(p, true, 1 + hash2(i, j, 78) % 3, i * 31 + j);
            }
        anatomy();
        cover(8, 22, 84);
    }
    void redoubt() { // three bunkers among craters and broken walls
        beacon = { V(0, 0, 6), V(-42, 0, 28), V(42, 0, 28) };
        padAt(V(0, 0, 54));
        for (vec3 b : beacon) bunker(b);
        static const int BROKEN[6] = { S_bombed, S_ruin, S_ruin2, S_rubblewall, S_truckwreck, S_granite };
        for (int i = 0; i < 16; i++) {
            const float a = i * .8f, d = 26 + (i * 17) % 56;
            const vec3 p = V(sinf(a) * d, 0, cosf(a) * d);
            const int s = BROKEN[i % 6];
            const vec3 q = scapes().hi[s] - scapes().lo[s];
            if (open_(p, tmax(q.x, q.z) / 2 + 2)) model(s, p, a);
        }
        for (int i = 0; i < 8; i++) {
            const float a = i * PI / 4;
            if (open_(V(sinf(a) * 22, 0, 6 + cosf(a) * 22), 2)) bags(V(sinf(a) * 22, 0, 6 + cosf(a) * 22), a, 5.6f);
        }
        anatomy(false);
        cover(14, 24, 84);
    }
    void make(int kind, u32 seed) {
        r = seed * 7919 + 13;
        if (kind == K_PUMP) pump();
        if (kind == K_WRECK) wreck();
        if (kind == K_LIGHT) light();
        if (kind == K_PLUG) plug();
        if (kind == K_HOME) home();
        if (kind == K_CAMP) camp();
        if (kind == K_FACTORY) factory();
        if (kind == K_MINE) mine();
        if (kind == K_LAUNCH) launch();
        if (kind == K_CABLE) cable();
        if (kind == K_TOWN) town();
        if (kind == K_RAIL) rail();
        if (kind == K_PLAIN) plain();
        if (kind == K_CARGO) cargo();
        if (kind == K_YARD) yard();
        if (kind == K_BUNKER) redoubt();
    }
};
