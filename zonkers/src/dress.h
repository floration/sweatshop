// dress.h - the last pass over a grown world: everything that makes it look lived in. It uses its own random numbers, so the hills,
// roads and buildings of a seed are the same with or without it. Big things (tanks, cranes) are solid, a rope also catches on
// balconies, fire escapes, billboards and dead trees, and the small stuff is only there to be looked at.
#pragma once
#include "land.h"
// Still written for the hanging world: Land::flip() turns whatever this puts down the right way up afterwards.

struct Dressing { // how likely a wall, a roof or a street is to have one
    float balcony, planter, ac, escape, shop, bill, tank, fence;
    int lines;                      // strings between buildings
    float lantern, laundry;         // what share of them carries lamps or washing
    int cranes, green;              // green: how many tries at small plants and stones
    float dead, shroom, vine, junk; // junk: crates and drums rather than benches
};
static const Dressing DRESS[10] = {
    //  balc plant  ac   esc  shop  bill  tank fence lines lant laun cranes green dead shroom vine junk
    { .30f, .60f, .15f, .10f, .55f, .02f, .25f, .75f, 60, .35f, .45f, 0, 5200, .00f, .00f, .06f, .05f }, // the neighbourhood
    { .50f, .55f, .20f, .45f, .70f, .06f, .45f, .40f, 130, .45f, .35f, 0, 3600, .00f, .00f, .10f, .15f }, // old town
    { .35f, .60f, .10f, .05f, .40f, .00f, .15f, .50f, 50, .70f, .10f, 0, 5200, .00f, .00f, .12f, .02f }, // the park
    { .05f, .05f, .45f, .50f, .15f, .22f, .55f, .10f, 90, .12f, .05f, 7, 3000, .03f, .00f, .04f, .90f }, // the works
    { .40f, .15f, .60f, .35f, .85f, .45f, .60f, .05f, 110, .40f, .10f, 3, 2400, .00f, .00f, .03f, .20f }, // downtown
    { .20f, .25f, .10f, .10f, .30f, .02f, .20f, .30f, 40, .30f, .20f, 0, 5000, .14f, .00f, .30f, .30f }, // the teeth
    { .40f, .35f, .35f, .30f, .45f, .12f, .35f, .30f, 90, .40f, .35f, 2, 4200, .03f, .00f, .16f, .30f }, // the loose end
    { .30f, .10f, .55f, .50f, .40f, .30f, .60f, .10f, 120, .20f, .10f, 5, 3800, .05f, .00f, .30f, .60f }, // the root
    { .35f, .35f, .35f, .30f, .50f, .18f, .40f, .30f, 90, .40f, .25f, 2, 4200, .03f, .00f, .15f, .25f }, // endless
    { .10f, .00f, .10f, .20f, .05f, .00f, .20f, .10f, 30, .00f, .10f, 0, 5000, .22f, .30f, .40f, .30f }, // the hollow
};

inline void Land::dress() {
    const Dressing& D = DRESS[theme];
    const size_t LIMIT = 13500; // the self-test makes sure this many can be drawn
    u32 keep = r;
    r = seed * 2654435761u + 977u * (u32)theme + 40503u;
    if (!r) r = 1;
    static const vec3 DOORS[6] = { { .58f, .24f, .20f }, { .24f, .38f, .42f }, { .34f, .42f, .28f },
                                   { .80f, .60f, .28f }, { .36f, .27f, .22f }, { .72f, .70f, .64f } };
    static const vec3 CLOTH[5] = { { .74f, .28f, .24f }, { .24f, .46f, .50f }, { .86f, .60f, .24f }, { .36f, .48f, .32f }, { .52f, .34f, .50f } };
    static const vec3 BLOOM[6] = { { .92f, .46f, .40f }, { .96f, .88f, .72f }, { .92f, .70f, .30f }, { .78f, .52f, .76f }, { .95f, .62f, .60f }, { .60f, .62f, .88f } };
    static const vec3 LIGHTS[4] = { { 1, .80f, .46f }, { 1, .62f, .40f }, { 1, .88f, .68f }, { .95f, .60f, .55f } };
    auto put = [&](int mesh, vec3 p, float yaw, vec3 s, vec3 tint, float bound, bool flip, float see = 0, float pitch = 0, float tex = 0) {
        if (things.size() >= LIMIT) return;
        thing(mesh, MAT_MODEL, p, yaw, s, tint, bound, tex, flip);
        things.back().see = see;
        things.back().pitch = pitch;
    };
    auto away = [&](vec3 p, float d) { return len(delta(p, start)) > d; };
    // a spot on a wall: side 0 and 1 are the long faces (local z), 2 and 3 the others; u runs along it, out is how far off it
    auto wall = [&](const Block& b, int side, float u, float out, vec3& p, vec3& n) {
        float c = cosf(b.yaw), s = sinf(b.yaw);
        vec3 ax = V(c, 0, s), az = V(-s, 0, c);
        n = side == 0 ? az : side == 1 ? -az : side == 2 ? ax : -ax;
        p = V(b.x, 0, b.z) + n * ((side < 2 ? b.hd : b.hw) + out) + (side < 2 ? ax : az) * u;
    };
    // the same grid of windows the facade shader draws
    auto cols = [](float hu) { return tmax(1, (int)floorf((hu * 2 - 1.2f) / 2.4f)); };
    auto colU = [&](float hu, int i) { return -hu + .6f + (hu * 2 - 1.2f) / cols(hu) * (i + .5f); };

    for (size_t bi = 0; bi < blocks.size(); bi++) {
        const Block b = blocks[bi];
        int fs = b.front > 0 ? 0 : 1, rows = (int)((b.top - b.bot) / 3.4f);
        float L = b.top - b.bot, doorU = 0;
        vec3 p, n;
        if (b.tier == 0) { // the way in, on the side that faces the road
            bool shop = !b.house && b.hw > 3.0f && chance(D.shop);
            float side = chance(.5f) ? 1.0f : -1.0f;
            if (shop) {
                wall(b, fs, side * (b.hw - 2.6f), 0, p, n);
                p.y = tmin(ceil_(p.x, p.z), ceil_(p.x + n.x, p.z + n.z));
                if (p.y - 3.5f > b.bot && freeAt(p + n * 1.1f - V(0, 2.2f, 0), .7f)) put(M_SHOP, p, yawOf(n), V(1, 1, 1), CLOTH[rnd32(r) % 5], 4, true, 170);
            }
            doorU = shop ? -side * (b.hw - 1.3f) : rr(-.4f, .4f) * b.hw;
            if (!shop || b.hw > 4.2f) {
                wall(b, fs, doorU, 0, p, n);
                p.y = tmin(ceil_(p.x, p.z), ceil_(p.x + n.x, p.z + n.z));
                if (p.y - 2.7f > b.bot && freeAt(p + n * .9f - V(0, 1.5f, 0), .5f)) put(M_DOOR, p, yawOf(n), V(1, 1, 1), DOORS[rnd32(r) % 6], 3, true, 120);
            }
        }
        if (b.house) {
            float c = cosf(b.yaw), s = sinf(b.yaw), sx = chance(.5f) ? 1.0f : -1.0f, q = rr(.35f, .55f), lx = sx * q * b.hw, lz = rr(-.6f, .6f) * b.hd;
            put(M_CHIMNEY, V(b.x + c * lx - s * lz, b.bot - b.rh * (1 - q), b.z + s * lx + c * lz), b.yaw, V(1, 1, 1),
                chance(.5f) ? V(.60f, .34f, .27f) : V(.62f, .58f, .54f), 2.2f, true, 150);
            if (chance(D.fence)) {
                float out = rr(1.9f, 2.6f);
                vec3 paint = chance(.6f) ? V(.90f, .87f, .80f) : V(.55f, .42f, .31f);
                for (int k = 0; k < (int)((b.hw * 2 + 3) / 2.4f); k++) {
                    float u = -b.hw - 1.5f + 1.2f + k * 2.4f;
                    if (fabsf(u - doorU) < 1.6f) continue; // the gate
                    wall(b, fs, u, out, p, n);
                    if (samp(road, p.x, p.z) < 4.9f) continue;
                    p.y = ceil_(p.x, p.z);
                    if (freeAt(p - V(0, .8f, 0), .5f)) put(M_FENCE, p, yawOf(n), V(1, 1, 1), paint, 1.6f, true);
                }
            }
            for (int k = 0; k < 3; k++) {
                int sd = (int)(rnd32(r) % 4);
                wall(b, sd, rr(-.8f, .8f) * (sd < 2 ? b.hw : b.hd), .6f, p, n);
                p.y = ceil_(p.x, p.z) + .05f;
                float g = rr(.8f, 1.3f);
                if (freeAt(p - V(0, .6f, 0), .4f)) put(M_BUSH, p, rr(0, 6.28f), V(g, g, g), V(1, 1, 1) * rr(.85f, 1.15f), 1.3f, true);
            }
        } else {
            box(V(b.x, b.bot + .40f, b.z), V(b.hw + .17f, .15f, b.hd + .17f), b.yaw, MAT_MODEL, b.tint * 1.12f, false); // cornice
            if (L > 8) box(V(b.x, b.top - 3.4f, b.z), V(b.hw + .09f, .10f, b.hd + .09f), b.yaw, MAT_MODEL, b.tint * .86f, false);
        }
        for (int k = 0; k < 2; k++) // drainpipes
            if (chance(.45f)) {
                int sd = (int)(rnd32(r) % 4);
                float hu = sd < 2 ? b.hw : b.hd;
                wall(b, sd, (chance(.5f) ? 1 : -1) * (hu - .32f), 0, p, n);
                p.y = b.top;
                put(M_PIPE, p, yawOf(n), V(1, L, 1), b.tint * rr(.6f, .8f), L, false, 110);
            }
        if (chance(D.balcony) && rows > 1) { // a column of balconies
            int sd = chance(.6f) ? fs : (int)(rnd32(r) % 4);
            float hu = sd < 2 ? b.hw : b.hd, u = colU(hu, (int)(rnd32(r) % cols(hu)));
            int step = 1 + (int)(rnd32(r) % 2), made = 0;
            if (hu > 1.5f)
                for (int k = 1; k < rows && made < 6; k += step) {
                    wall(b, sd, u, 0, p, n);
                    p.y = b.top - 3.4f * k - .05f;
                    if (!freeAt(p + n * .75f - V(0, .5f, 0), .6f)) continue;
                    put(M_BALCONY, p, yawOf(n), V(1, 1, 1), b.tint * .95f, 1.7f, true, 140);
                    softBox(p + n * .5f - V(0, .42f, 0), V(1.1f, .55f, .5f), yawOf(n));
                    made++;
                }
        }
        if (chance(D.escape) && rows > 2) {
            int sd = fs ^ 1;
            if (chance(.5f)) sd = 2 + (int)(rnd32(r) & 1);
            float hu = sd < 2 ? b.hw : b.hd;
            if (hu > 2.0f) {
                float u = rr(-1, 1) * (hu - 1.8f);
                vec3 c = b.tint * .3f + V(.12f, .10f, .10f);
                for (int k = 1; k < rows && k < 9; k++) {
                    wall(b, sd, u, 0, p, n);
                    p.y = b.top - 3.4f * k;
                    if (!freeAt(p + n * .8f - V(0, 1.5f, 0), .7f)) break;
                    put(M_ESCAPE, p, yawOf(n), V(1, 1, 1), c, 3.7f, true, 130);
                    softBox(p + n * .6f - V(0, .45f, 0), V(1.5f, .55f, .55f), yawOf(n));
                }
            }
        }
        for (int k = 0, m = tmin(rows, 5); k < m; k++) { // things under windows
            bool ac = chance(D.ac), pl = !ac && chance(D.planter * .7f);
            if (!ac && !pl) continue;
            int sd = pl && chance(.6f) ? fs : (int)(rnd32(r) % 4), row = 1 + (int)(rnd32(r) % tmax(1, rows - 1));
            float hu = sd < 2 ? b.hw : b.hd;
            if (hu < 1.3f || row >= rows) continue;
            wall(b, sd, colU(hu, (int)(rnd32(r) % cols(hu))), 0, p, n);
            p.y = b.top - 3.4f * row - (ac ? .06f : .42f);
            if (!freeAt(p + n * .5f - V(0, .3f, 0), .3f)) continue;
            if (ac)
                put(M_AC, p, yawOf(n), V(1, 1, 1), V(1, 1, 1) * rr(.8f, 1), .95f, true, 80);
            else
                put(M_PLANTER, p, yawOf(n), V(1, 1, 1), BLOOM[rnd32(r) % 6], .95f, true, 80);
        }
        if (!b.house && L > 10 && chance(D.bill)) {
            int sd = (int)(rnd32(r) % 4);
            float hu = sd < 2 ? b.hw : b.hd;
            if (hu > 3.0f) {
                wall(b, sd, rr(-1, 1) * (hu - 2.8f), 0, p, n);
                p.y = rr(b.bot + 3, b.top - 6);
                if (freeAt(p + n * 1.4f, 1.1f)) {
                    static const vec3 AD[5] = { { 1, .50f, .38f }, { .38f, .78f, .84f }, { 1, .74f, .34f }, { .86f, .50f, .80f }, { .56f, .68f, 1 } };
                    put(M_BILL, p, yawOf(n), V(1, 1, 1), AD[rnd32(r) % 5], 3.2f, false, 200);
                    softBox(p + n * .35f, V(2.6f, 1.6f, .4f), yawOf(n));
                }
            }
        }
        if (!b.house && b.last && !b.roofed) { // what stands on the roof, and so hangs under it
            float c = cosf(b.yaw), s = sinf(b.yaw);
            bool along = b.hw > b.hd;
            float big = tmax(b.hw, b.hd);
            auto onRoof = [&](float u, float v) { return V(b.x + c * u - s * v, b.bot, b.z + s * u + c * v); };
            if (big > 2.7f && tmin(b.hw, b.hd) > 1.4f && chance(D.tank)) {
                p = onRoof(along ? big - 1.45f : 0, along ? 0 : big - 1.45f);
                if (away(p, 9) && freeAt(p - V(0, 2.6f, 0), 1.6f)) {
                    put(M_TANK, p, rr(0, 6.28f), V(1, 1, 1), chance(.6f) ? V(.58f, .42f, .30f) : V(.50f, .52f, .52f), 4.7f, true, 200, 0, .8f);
                    Shape t = {};
                    t.c = p - V(0, 2.2f, 0);
                    t.h = V(.95f, 2.25f, .95f);
                    t.yaw = b.yaw;
                    t.rad = 1.35f;
                    addShape(t);
                }
            }
            if (big > 2.5f && tmin(b.hw, b.hd) > 1.1f && chance(.35f + D.ac * .6f))
                put(M_VENT, onRoof(along ? 1.3f - big : 0, along ? 0 : 1.3f - big), b.yaw + (along ? 0 : PI / 2), V(1, 1, 1), V(.66f, .65f, .62f), 1.9f, true, 130);
            if (chance(.4f)) put(M_DISH, onRoof((chance(.5f) ? 1 : -1) * (b.hw - .5f), (chance(.5f) ? 1 : -1) * (b.hd - .5f)), rr(0, 6.28f), V(1, 1, 1), V(.86f, .85f, .82f), 1.4f, true, 110);
        } else if (!b.house && !b.last && bi + 1 < blocks.size()) { // the step where a tower narrows
            const Block& u = blocks[bi + 1];
            float c = cosf(b.yaw), s = sinf(b.yaw), sx = chance(.5f) ? 1.0f : -1.0f, sz = chance(.5f) ? 1.0f : -1.0f;
            if (b.hw - u.hw > 2.1f && chance(.6f)) {
                float x = sx * (b.hw - 1.0f), z = rr(-.7f, .7f) * tmax(0.0f, b.hd - 1);
                put(M_VENT, V(b.x + c * x - s * z, b.bot, b.z + s * x + c * z), b.yaw + PI / 2, V(.9f, .9f, .9f), V(.66f, .65f, .62f), 1.9f, true, 130);
            }
            if (b.hw - u.hw > 1.0f && b.hd - u.hd > 1.0f && chance(.5f)) {
                float x = -sx * (b.hw - .5f), z = sz * (b.hd - .5f);
                put(M_DISH, V(b.x + c * x - s * z, b.bot, b.z + s * x + c * z), rr(0, 6.28f), V(1, 1, 1), V(.86f, .85f, .82f), 1.4f, true, 110);
            }
        }
    }
    for (size_t i = 0; i < walks.size(); i++) put(M_WALK, V(walks[i].x, walks[i].y, walks[i].z), walks[i].yaw, V(walks[i].hw * 2, 1, 1), V(1, 1, 1), walks[i].hw + 1.6f, false, 190);

    // --- streets
    static u8 used[128 * 128];
    memset(used, 0, sizeof used);
    static int marks[128 * 128];
    memset(marks, 0, sizeof marks);
    std::vector<vec3> lines;
    for (size_t i = 0; i < roads.size(); i++)
        for (size_t k = 1; k + 2 < roads[i].size(); k++) {
            vec3 a = roads[i][k], e = roads[i][k + 1], t = norm(V(e.x - a.x, 0, e.z - a.z)), m = (a + e) * .5f;
            float d = samp(town, m.x, m.z);
            u8& cell = used[((int)(wrapPos(m.z) / 4) & 127) * 128 + ((int)(wrapPos(m.x) / 4) & 127)];
            if (cell) continue; // two roads share this bit
            cell = 1;
            bool near2 = false; // where roads run together, only the first gets a line
            int cx = (int)(wrapPos(m.x) / 4) & 127, cz = (int)(wrapPos(m.z) / 4) & 127;
            for (int q = 0; q < 9 && !near2; q++) {
                int c = marks[((cz + q / 3 - 1) & 127) * 128 + ((cx + q % 3 - 1) & 127)];
                if (c) near2 = len(delta(lines[c - 1], V(m.x, lines[c - 1].y, m.z))) < 3.4f;
            }
            if (d > .34f && !near2) {
                lines.push_back(canon(m));
                marks[cz * 128 + cx] = (int)lines.size();
                vec3 p0 = m - t * .85f, p1 = m + t * .85f;
                p0.y = ceil_(p0.x, p0.z);
                p1.y = ceil_(p1.x, p1.z);
                vec3 f = norm(p1 - p0);
                put(M_CUBE, (p0 + p1) * .5f, yawOf(f), V(.15f, .07f, 1.7f), V(.86f, .80f, .64f), .9f, false, 85, pitchOf(f));
            }
            float sd = (k & 1) ? 1.0f : -1.0f;
            vec3 n = V(-t.z, 0, t.x) * sd;
            if (d > .36f && k % 5 == 4 && chance(.16f)) { // parked
                vec3 w = m + n * 2.35f;
                w.y = ceil_(w.x, w.z);
                static const vec3 VP[4] = { { .86f, .82f, .72f }, { .40f, .56f, .58f }, { .74f, .40f, .30f }, { .56f, .60f, .46f } };
                put(M_VAN, w, atan2f(t.z, t.x) + (sd > 0 ? PI / 2 : -PI / 2), V(1, 1, 1), VP[rnd32(r) % 4], 3.1f, true, 170);
                softBox(w - V(0, 1.05f, 0), V(1.0f, 1.1f, 2.5f), atan2f(t.z, t.x) + PI / 2);
                shapes.back().tag = TAG_CAR;
                continue;
            }
            if (d < .30f || k % 5 == 2 || !chance(.55f)) continue; // k % 5 == 2 is where the lamps are
            vec3 q = m + n * rr(4.7f, 5.0f);
            if (samp(road, q.x, q.z) < 4.35f) continue;
            q.y = ceil_(q.x, q.z);
            if (!freeAt(q - V(0, 1, 0), .7f)) continue;
            float face = yawOf(-n), u = rnd01(r);
            if (chance(D.junk)) {
                if (u < .5f)
                    put(M_CRATE, q, rr(0, 6.28f), V(1, 1, 1), V(1, 1, 1) * rr(.8f, 1.05f), 1.7f, true);
                else
                    put(M_DRUMS, q, rr(0, 6.28f), V(1, 1, 1), chance(.5f) ? V(.36f, .48f, .52f) : V(.60f, .32f, .25f), 1.7f, true);
            } else if (u < .30f)
                put(M_BENCH, q, face, V(1, 1, 1), V(.60f, .43f, .29f), 1.2f, true);
            else if (u < .52f)
                put(M_BIN, q, face, V(1, 1, 1), V(.34f, .42f, .36f), .9f, true, 75);
            else if (u < .66f)
                put(M_HYDRANT, q, face, V(1, 1, 1), chance(.7f) ? V(.78f, .30f, .24f) : V(.86f, .70f, .30f), .8f, true, 75);
            else if (u < .78f)
                put(M_POST, q, face, V(1, 1, 1), V(.70f, .28f, .24f), 1.4f, true);
            else
                put(M_SIGNPOST, q, atan2f(t.z, t.x) + PI / 2, V(1, 1, 1), chance(.6f) ? V(.74f, .28f, .24f) : V(.28f, .46f, .56f), 2.7f, true);
        }

    // --- strung from wall to wall
    std::vector<int> low0;
    for (size_t i = 0; i < blocks.size(); i++)
        if (blocks[i].tier == 0) low0.push_back((int)i);
    for (int i = 0, made = 0; i < 12000 && made < D.lines && low0.size() > 2; i++) {
        const Block &a = blocks[low0[rnd32(r) % low0.size()]], &b = blocks[low0[rnd32(r) % low0.size()]];
        vec3 d = V(wrapDelta(b.x - a.x), 0, wrapDelta(b.z - a.z));
        float C = len(d);
        if (&a == &b || C < 11 || C > 40) continue;
        float y0 = tmax(a.bot, b.bot) + 2.5f, y1 = tmin(a.top, b.top) - 4;
        if (y1 < y0) continue;
        d = d * (1 / C);
        auto edge = [&](const Block& q) { // from the middle of a building to its wall, along d
            float x = fabsf(d.x * cosf(q.yaw) + d.z * sinf(q.yaw)), z = fabsf(-d.x * sinf(q.yaw) + d.z * cosf(q.yaw));
            return tmin(x > 1e-4f ? q.hw / x : 1e9f, z > 1e-4f ? q.hd / z : 1e9f);
        };
        float ea = edge(a), L = C - ea - edge(b);
        if (L < 4 || L > 30) continue;
        float ya = rr(y0, y1), yb = clampf(ya + rr(-3, 3), y0, y1);
        vec3 p = V(a.x, ya, a.z) + d * ea, q = V(p.x, yb, p.z) + d * L, w = q - p;
        bool ok = true;
        for (int k = 1; k < 6 && ok; k++) ok = freeAt(p + w * (k / 6.0f) - V(0, .8f, 0), .8f);
        if (!ok) continue;
        float u = rnd01(r), T = len(w);
        bool lamp = u < D.lantern, wash = !lamp && u < D.lantern + D.laundry && T < 20;
        put(lamp ? M_LANTERNS : wash ? M_LAUNDRY : M_WIRE, p, yawOf(w), V(1, 1, T), lamp ? LIGHTS[rnd32(r) % 4] : V(1, 1, 1), T + 2, false,
            lamp ? 190.0f : 110.0f, pitchOf(w));
        made++;
    }

    // --- cranes: solid, and a fine thing to swing from
    for (int i = 0, made = 0; i < 1500 && made < D.cranes; i++) {
        vec3 p = V(rr(0, WORLD), 0, rr(0, WORLD));
        if (samp(town, p.x, p.z) < .38f || samp(road, p.x, p.z) < 7) continue;
        p.y = ceil_(p.x, p.z);
        float yaw = rr(0, 6.28f);
        vec3 f = dirFrom(yaw, 0);
        if (!away(p, 40)) continue;
        bool ok = true;
        for (int k = 1; k < 7 && ok; k++) ok = freeAt(p - V(0, k * 4.0f, 0), 1.9f);
        for (int k = -3; k < 7 && ok; k++) ok = freeAt(p + f * (k * 3.2f) - V(0, 24.7f, 0), 1.9f);
        if (!ok) continue;
        vec3 paint = chance(.6f) ? V(.86f, .58f, .22f) : V(.72f, .34f, .26f);
        put(M_CRANE, p, yaw, V(1, 1, 1), paint, 36, true, 252);
        Shape m = {};
        m.c = p - V(0, 11.5f, 0);
        m.h = V(.66f, 13, .66f);
        m.yaw = yaw;
        m.rad = .94f;
        addShape(m);
        m.c = p + f * 5.5f - V(0, 24.7f, 0);
        m.h = V(.52f, .52f, 14.5f);
        m.rad = 14.6f;
        addShape(m);
        put(M_HOOKLINE, p + f * 13 - V(0, 24.2f, 0), yaw, V(1, 1, 1), V(1, 1, 1), 8.5f, false, 200);
        beacons.push_back(canon(p - V(0, 28.7f, 0)));
        made++;
    }

    // --- islands: grass on top, roots below, and a lid on the hut
    for (size_t i = 0; i < isles.size(); i++) {
        const Isle& s = isles[i];
        for (int k = 0, m = (int)(s.R * 1.6f); k < m; k++) {
            float a = rr(0, 6.28f), q = s.R * sqrtf(rnd01(r)) * .88f, g = rr(.8f, 1.5f), u = rnd01(r);
            vec3 p = s.p + V(cosf(a) * q, 0, sinf(a) * q);
            if (s.hut > 0 && q < s.hut * 1.5f) continue;
            if (theme == 9 && u < .3f)
                put(M_SHROOM, p, a, V(g, g, g), V(1, 1, 1), 1.9f * g, false);
            else if (u < .55f)
                put(M_TUFT, p, a, V(g, g, g) * 1.3f, V(1, 1, 1) * rr(.85f, 1.15f), .9f, false, 70);
            else if (u < .72f)
                put(M_FLOWER, p, a, V(g, g, g), BLOOM[rnd32(r) % 6], .8f, false, 70);
            else if (u < .88f)
                put(M_BUSH, p, a, V(g, g, g) * .9f, V(1, 1, 1) * rr(.85f, 1.15f), 1.3f, false);
            else
                put(M_STONE, p, a, V(g, g, g), V(.56f, .48f, .43f), 1.0f, false);
        }
        float g = s.R * .8f;
        put(M_ROOTS, s.p - V(0, s.L * .45f, 0), rr(0, 6.28f), V(g, s.L * rr(.8f, 1.1f), g), V(1, 1, 1), s.L * 1.2f + 1, false, 130);
        for (int k = 0; k < 3; k++)
            if (chance(.35f + D.vine)) {
                float a = rr(0, 6.28f), y = rr(.05f, .3f), q = s.R * lerpf(1, .16f, y);
                float v = rr(2, 5);
                put(M_VINE, s.p + V(cosf(a) * q, -s.L * y, sinf(a) * q), a, V(1.2f, v, 1.2f), V(1, 1, 1) * rr(.85f, 1.15f), v, false, 100);
            }
        if (s.hut > 0) {
            float h = s.hut + .35f;
            thing(M_ROOF, MAT_MODEL, s.p + V(0, 3.08f, 0), s.yaw, V(h, 1.7f, h), V(.62f, .33f, .26f), h * 2, 1.2f, true);
            for (int k = 0; k < 3; k++) {
                Shape t = {};
                t.c = s.p + V(0, 3.1f + 1.7f * (k + .5f) / 3, 0);
                t.h = V(h * (1 - (k + .5f) / 3), .28f, h);
                t.yaw = s.yaw;
                t.rad = sqrtf(t.h.x * t.h.x + t.h.z * t.h.z);
                if (away(t.c, 5)) addShape(t);
            }
            vec3 n = dirFrom(s.yaw, 0);
            put(M_DOOR, s.p + n * s.hut, s.yaw, V(1, 1, 1), DOORS[rnd32(r) % 6], 3, false, 120);
        }
    }

    // --- whatever grows by itself, thickest last so that a full world loses grass before anything else
    for (int i = 0; i < D.green && things.size() < LIMIT; i++) {
        vec3 p = V(rr(0, WORLD), 0, rr(0, WORLD));
        float t = samp(town, p.x, p.z), w = samp(wood, p.x, p.z), u = rnd01(r), a = rr(0, 6.28f), g = rr(.8f, 1.4f);
        if (samp(road, p.x, p.z) < (t > .4f ? 5.8f : 4.6f) || (t > .52f && !chance(.25f))) continue;
        p.y = ceil_(p.x, p.z);
        if (!freeAt(p - V(0, .9f, 0), .6f)) continue;
        bool steep = ceilN(p.x, p.z).y > -.76f;
        vec3 stone = V(.56f, .48f, .43f) * rr(.8f, 1.12f), leaf = V(1, 1, 1) * rr(.82f, 1.18f);
        if (u < D.shroom) {
            float q = g * rr(.8f, 2.2f);
            put(M_SHROOM, p + V(0, .1f, 0), a, V(q, q, q), V(1, 1, 1), 1.9f * q, true, 160);
        } else if ((u -= D.shroom) < D.dead) {
            put(M_DEAD, p + V(0, .2f, 0), a, V(g, g, g), V(1, 1, 1) * rr(.8f, 1.1f), 5 * g, true);
            softBox(p - V(0, 2.6f * g, 0), V(.7f, 2.2f, .7f) * g, 0);
        } else if ((u -= D.dead) < D.vine) {
            float v = rr(2, 7);
            put(M_VINE, p, a, V(1.5f, v, 1.5f), leaf, v, false, 110);
        } else if (steep || (u = rnd01(r)) < .12f) {
            float q = steep ? g * rr(.8f, 2.4f) : g * .8f;
            put(M_STONE, p, a, V(q, q, q), stone, 1.0f * q, true);
        } else if (w > .42f && u < .16f)
            put(M_STUMP, p, a, V(1, 1, 1), leaf, 1.6f, true);
        else if (u < (w > .42f ? .42f : .28f))
            put(M_BUSH, p + V(0, .05f, 0), a, V(g, g, g) * (w > .42f ? 1.3f : 1.0f), leaf, 1.4f, true);
        else if (u < (w > .42f ? .52f : .50f))
            put(M_FLOWER, p, a, V(g, g, g) * 1.2f, BLOOM[rnd32(r) % 6], .8f, true, 70);
        else
            for (int k = 0; k < 3; k++) {
                vec3 q = p + V(rr(-1.2f, 1.2f), 0, rr(-1.2f, 1.2f));
                q.y = ceil_(q.x, q.z);
                put(M_TUFT, q, a + k, V(g, g, g) * rr(.9f, 1.5f), leaf, .9f, true, 70);
            }
    }
    r = keep;
}

// Behind the houses and in the streets. This runs after flip(), so here up is up.
inline void Land::yards() {
    u32 keep = r;
    r = seed * 1103515245u + 12345u + (u32)theme * 77u;
    if (!r) r = 1;
    static const vec3 PAINT[5] = { { .80f, .26f, .22f }, { .24f, .48f, .66f }, { .90f, .70f, .26f }, { .36f, .58f, .38f }, { .88f, .86f, .80f } };
    auto put = [&](int mesh, vec3 p, float yaw, vec3 tint, float bound, float see) {
        p.y = ground(p.x, p.z);
        thing(mesh, MAT_MODEL, p, yaw, V(1, 1, 1), tint, bound);
        things.back().see = see;
    };
    for (size_t i = 0; i < blocks.size(); i++) {
        const Block b = blocks[i];
        if (b.tier || (!b.house && !chance(.25f))) continue;
        float c = cosf(b.yaw), s = sinf(b.yaw);
        vec3 ax = V(c, 0, s), back = V(-s, 0, c) * (b.front > 0 ? -1.0f : 1.0f);
        for (int k = 0; k < 4; k++) {
            float u = rr(-1.1f, 1.1f) * b.hw, off = b.hd + rr(2.2f, 5.5f);
            vec3 p = V(b.x, 0, b.z) + ax * u + back * off;
            if (k == 3) p = V(b.x, 0, b.z) + ax * ((chance(.5f) ? 1 : -1) * (b.hw + rr(2, 3.5f))) - back * (b.hd * .5f); // beside the house
            float yaw = atan2f(back.x, -back.z) + rr(-.5f, .5f), q = rnd01(r);
            if (k == 3) {
                if (chance(.35f) && openAt(p, 1.0f)) put(M_HOOP, p, atan2f(-back.x, back.z), V(1, 1, 1), 3.8f, 130);
                continue;
            }
            if (q < .22f) {
                if (openAt(p, .8f)) put(M_GRILL, p, yaw, PAINT[rnd32(r) % 5], 1.4f, 95);
            } else if (q < .40f) {
                if (openAt(p, 1.5f)) put(M_POOL, p, yaw, PAINT[rnd32(r) % 3], 1.6f, 95);
            } else if (q < .58f) {
                if (openAt(p, 1.3f)) put(M_PICNIC, p, yaw, V(1, 1, 1) * rr(.8f, 1.1f), 1.5f, 110);
            } else if (q < .72f) {
                if (openAt(p, 1.7f)) put(M_SWING, p, yaw, PAINT[rnd32(r) % 5], 2.6f, 130);
            } else if (b.house && openAt(p, 1.2f))
                put(M_SPRINK, p, yaw, V(1, 1, 1), 3.5f, 60);
        }
    }
    int holes = 0;
    for (size_t i = 0; i < roads.size(); i++)
        for (size_t k = 3; k + 3 < roads[i].size(); k += 6) {
            vec3 a = roads[i][k], t = norm(roads[i][k + 1] - roads[i][k - 1]), n = V(-t.z, 0, t.x);
            if (samp(town, a.x, a.z) < .34f) continue;
            if (chance(.32f) && holes < 90) {
                vec3 p = a + n * rr(-1.4f, 1.4f);
                put(M_MANHOLE, p, rr(0, 6.28f), V(1, 1, 1), .7f, 70);
                things.back().p.y += .015f;
                holes++;
            } else if (chance(.10f)) {
                vec3 p = a + n * ((chance(.5f) ? 1 : -1) * 3.2f);
                if (walk(p.x, p.z)) put(M_CONES, p, atan2f(n.x, -n.z), V(1, 1, 1), 1.6f, 100);
            }
        }
    r = keep;
}
