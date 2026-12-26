// quarter_level.h - the part of the Blue Mesa Research Facility that Dr. Pruitt still uses: the tram, the lobby, two corridors, his office.
// Meters. x goes east, y north, z up. The tram comes from the west and stops at x = 0.
// The textures are in quarter_tex.h, how the light gets around is in quarter_light.h, and quarter_view.h paints it.
//
//   y 27  +--------------+           office, he sits at (5.4, 24) and looks south, through the window
//   y 22  |corridor B    |
//   y 20  +--+-----------+
//         |A |   10 m
//   y 10  +--+
//         |lobby|  y 5.6
//         |platform| y 2.4        one walks on a grating, below it is a pit with a red lamp
//   ======== tram ========  y 0
#pragma once
#include "quarter_light.h"

struct QlLevel : QuadWorld {
    static constexpr float TRAM_FROM = -53, HALF = 1.2f, SIT_X = 5.4f, SIT_Y = 24.0f, EYE_UP = 1.50f, EYE_SIT = 1.18f, HEAL_Y = 12.9f, POWER_Y = 17.7f;   // HEAL, POWER: the boxes on the east wall of corridor A
    struct Hole { char side; float a, b, z0, z1; };          // side: n, s, e or w; from a to b along the wall
    struct Slide { size_t q0, q1, ob; float x, y, how = 0; V3 way; std::vector<V3> was; }; std::vector<Slide> doors;
    std::vector<V2> off; std::vector<std::vector<u32>> map; QlDetail detail; QlLight sun; u32 hall[21] = {}, hallA[21] = {};   // for every quad: where its texture begins, and the light on it. hall, hallA: how bright it is along the corridors, every half meter
    size_t tram0 = 0, tram1 = 0; std::vector<V3> tramWas; std::vector<size_t> safe, burnt; std::atomic<int> done{ 0 }; const int all = QX_ALL + 3;

    // ---- what rooms are made of
    void shift(float u, float v) { off.resize(quads.size(), V2{ 0, 0 }); off.back() = { u, v }; }   // the last quad: its texture begins there
    void block(float x0, float y0, float x1, float y1, float z0, float z1) { boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, z0, z1, 1, 0 }); if (z0 < 1.5f) solid(x0, y0, x1, y1, z1); }
    // the inside of one side of a room, with holes for doors and windows. One texture is as high as the room, and it goes on above the doors
    void side(char s, float x0, float y0, float x1, float y1, float z0, float z1, int t, float size, const std::vector<Hole>& holes) {
        const bool ns = s == 'n' || s == 's'; const float from = ns ? x0 : y0, to = ns ? x1 : y1, T = .2f, high = t == QX_CONC || t == QX_ROCK ? size : z1 - z0;
        auto part = [&](float a, float b, float c, float d) {   // a to b along the wall, c to d up
            if (b - a < .01f || d - c < .01f) return; const V3 up = { 0, 0, d - c }; const float su = (b - a) / size, sv = (d - c) / high; const int n = std::max(1, (int)ceilf((b - a) / 9));
            for (int i = 0; i < n; i++) {
                const float p = a + (b - a) * i / n, q = a + (b - a) * (i + 1) / n; const bool back = s == 's' || s == 'e';   // on two sides left is right
                if (s == 'n') quad({ p, y1, c }, { q - p, 0, 0 }, up, t, su / n, sv); if (s == 's') quad({ q, y0, c }, { p - q, 0, 0 }, up, t, su / n, sv); if (s == 'e') quad({ x1, q, c }, { 0, p - q, 0 }, up, t, su / n, sv); if (s == 'w') quad({ x0, p, c }, { 0, q - p, 0 }, up, t, su / n, sv);
                shift((back ? to - q : p - from) / size, (c - z0) / high);
            }
            if (s == 'n') block(a, y1, b, y1 + T, c, d); if (s == 's') block(a, y0 - T, b, y0, c, d); if (s == 'e') block(x1, a, x1 + T, b, c, d); if (s == 'w') block(x0 - T, a, x0, b, c, d);
        };
        float at = from; for (auto& h : holes) if (h.side == s) { part(at, h.a, z0, z1); part(h.a, h.b, z0, h.z0); part(h.a, h.b, h.z1, z1); at = h.b; } part(at, to, z0, z1);
    }
    void sides(float x0, float y0, float x1, float y1, float z0, float z1, int wall, float size, const std::vector<Hole>& holes) { for (char s : { 'n', 's', 'e', 'w' }) side(s, x0, y0, x1, y1, z0, z1, wall, size, holes); }
    void flat(float x0, float y0, float x1, float y1, float z, int t, float size, bool up, bool holds = true) {   // holds: no light gets through
        const int n = std::max(1, (int)ceilf((x1 - x0) / 8)), m = std::max(1, (int)ceilf((y1 - y0) / 8)); const float a = (x1 - x0) / n, b = (y1 - y0) / m; if (holds) boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, up ? z - .3f : z, up ? z : z + .3f, 1, 0 });
        for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) { const float X = x0 + i * a, Y = y0 + j * b; if (up) quad({ X, Y, z }, { a, 0, 0 }, { 0, b, 0 }, t, a / size, b / size); else quad({ X, Y + b, z }, { a, 0, 0 }, { 0, -b, 0 }, t, a / size, b / size); shift(i * a / size, j * b / size); }
    }
    void room(float x0, float y0, float x1, float y1, float z0, float z1, int wall, int floor_, int ceil_, float size, const std::vector<Hole>& holes) { sides(x0, y0, x1, y1, z0, z1, wall, size, holes); flat(x0, y0, x1, y1, z0, floor_, 2.4f, true); flat(x0, y0, x1, y1, z1, ceil_, 2.4f, false); }
    // what one sees inside a hole through a wall that runs east to west: its floor, its ceiling, and two sides
    void through(float x0, float x1, float y0, float y1, float z0, float z1, int t) { quad({ x0, y0, z0 }, { x1 - x0, 0, 0 }, { 0, y1 - y0, 0 }, t, x1 - x0, .2f); quad({ x0, y1, z1 }, { x1 - x0, 0, 0 }, { 0, y0 - y1, 0 }, t, x1 - x0, .2f); quad({ x0, y0, z0 }, { 0, y1 - y0, 0 }, { 0, 0, z1 - z0 }, t, .2f, z1 - z0); quad({ x1, y1, z0 }, { 0, y0 - y1, 0 }, { 0, 0, z1 - z0 }, t, .2f, z1 - z0); }
    void hang(V2 a, V2 b, float z, float h, int t, bool glow = false) { quad({ a.x, a.y, z }, { b.x - a.x, b.y - a.y, 0 }, { 0, 0, h }, t, 1, 1, glow); }
    void thing(float x0, float y0, float z0, float x1, float y1, float z1, int t, float size, int side_ = -1, int front = 0) { box(x0, y0, z0, x1, y1, z1, t, size, side_, front); if (z0 < 1) solid(x0, y0, x1, y1, z1); }
    void crate(float x, float y, float z, float s) { thing(x, y, z, x + s, y + s, z + s, QX_CRATE, s); }
    void sliding(float x0, float x1, float y, float h) {     // a door that goes up, seen from both sides
        Slide d; d.q0 = quads.size(); quad({ x0, y, 0 }, { x1 - x0, 0, 0 }, { 0, 0, h }, QX_DOOR, 1, 1); quad({ x1, y + .06f, 0 }, { x0 - x1, 0, 0 }, { 0, 0, h }, QX_DOOR, 1, 1); d.q1 = quads.size(); d.ob = obs.size(); solid(x0, y, x1, y + .06f, 9); d.x = (x0 + x1) / 2; d.y = y; d.way = { 0, 0, h - .04f }; doors.push_back(d);
    }
    void tube(V3 a, int axis, float l, float r, int t, int sides_ = 8) {   // from a along x, y or z. Pipes had eight sides then
        const V3 A = { axis == 0 ? 1.f : 0.f, axis == 1 ? 1.f : 0.f, axis == 2 ? 1.f : 0.f }, e1 = axis == 0 ? V3{ 0, 1, 0 } : axis == 1 ? V3{ 0, 0, 1 } : V3{ 1, 0, 0 }, e2 = hvCross(A, e1); const int n = std::max(1, (int)ceilf(l / 7)); const float d = l / n;
        for (int s = 0; s < n; s++) for (int i = 0; i < sides_; i++) { auto at = [&](int j) { const float w = (j + .5f) * TAU / sides_; return a + A * (d * s) + e1 * (r * cosf(w)) + e2 * (r * sinf(w)); }; const V3 p = at(i), q = at(i + 1); quad(p, q - p, A * d, t, 1.f / sides_, d / 1.6f); shift((float)i / sides_, d * s / 1.6f); }
        const V3 m = a + A * (l / 2), h = V3{ r, r, r } * .7f + A * (l / 2 - r * .7f); boxes.push_back({ m.x, m.y, h.x, h.y, m.z - h.z, m.z + h.z, 1, 0 });
    }
    void pipe(V3 a, int axis, float l, float r, int t, float every) { tube(a, axis, l, r, t); const V3 A = { axis == 0 ? 1.f : 0.f, axis == 1 ? 1.f : 0.f, axis == 2 ? 1.f : 0.f }; for (float s = every / 2; s < l; s += every) tube(a + A * (s - .07f), axis, .14f, r * 1.22f, QX_TRIM); }   // with collars
    void rail(float x0, float x1, float y, float z) {        // along x
        tube({ x0, y, z + 1.0f }, 0, x1 - x0, .036f, QX_RAIL, 6); tube({ x0, y, z + .55f }, 0, x1 - x0, .020f, QX_RAIL, 6); const int n = std::max(1, (int)roundf((x1 - x0) / .8f)); for (int i = 0; i <= n; i++) { const float x = mixf(x0 + .03f, x1 - .03f, i / (float)n); box(x - .026f, y - .026f, z, x + .026f, y + .026f, z + 1.0f, QX_RAIL, .6f); } solid(x0, y - .03f, x1, y + .03f, z + 1);
    }
    void doorway(char s, float at, float a, float b, float h) {   // a door that stays shut, in the wall at `at`, with a frame around it
        const float F = .08f, D = .07f; if (s == 's') { hang({ b, at + .02f }, { a, at + .02f }, 0, h, QX_SHUT); box(a - F, at, 0, a, at + D, h + F, QX_TRIM, .5f); box(b, at, 0, b + F, at + D, h + F, QX_TRIM, .5f); box(a, at, h, b, at + D, h + F, QX_TRIM, .5f); return; }
        const float x0 = s == 'w' ? at : at - D, x1 = x0 + D; if (s == 'w') hang({ at + .02f, a }, { at + .02f, b }, 0, h, QX_SHUT); else hang({ at - .02f, b }, { at - .02f, a }, 0, h, QX_SHUT); box(x0, a - F, 0, x1, a, h + F, QX_TRIM, .5f); box(x0, b, 0, x1, b + F, h + F, QX_TRIM, .5f); box(x0, a, h, x1, b, h + F, QX_TRIM, .5f);
    }
    // ---- lamps. Every light has something it comes from
    static C4 color(int t, float k) { const C4 c = t == QX_LAMP ? C4{ .90f, 1.f, .93f, 1 } : t == QX_WARM ? C4{ 1.f, .66f, .33f, 1 } : t == QX_COOL ? C4{ .42f, .86f, 1.f, 1 } : C4{ 1.f, .15f, .09f, 1 }; return mulc(c, k); }
    void lamp(int t, float x, float y, float z, float hx, float hy, float k, int kind = QlLamp::PANEL) {   // in a frame under the ceiling
        box(x - hx - .07f, y - hy - .07f, z - .10f, x + hx + .07f, y + hy + .07f, z, QX_TRIM, .7f); quad({ x - hx, y + hy, z - .106f }, { 2 * hx, 0, 0 }, { 0, -2 * hy, 0 }, t, 1, 1, true); sun.lamps.push_back({ { x, y, z - .13f }, color(t, k), { 0, 0, -1 }, kind, std::min(hx, hy) + .08f });
    }
    void sconce(int t, float x, float y, float z, V3 way, float k) {   // on a wall that looks along way. It shines down and makes a bright spot next to itself
        const bool ns = fabsf(way.y) > .5f; const float a = .20f, d = .13f, x0 = ns ? x - a : std::min(x, x + way.x * d), x1 = ns ? x + a : std::max(x, x + way.x * d), y0 = ns ? std::min(y, y + way.y * d) : y - a, y1 = ns ? std::max(y, y + way.y * d) : y + a; box(x0, y0, z, x1, y1, z + .16f, QX_TRIM, .5f); const float e = .025f;
        quad({ x0 + e, y1 - e, z - .005f }, { x1 - x0 - 2 * e, 0, 0 }, { 0, y0 - y1 + 2 * e, 0 }, t, 1, 1, true); const V3 u = hvCross({ 0, 0, 1 }, way), c = V3{ x, y, z + .03f } + way * (d + .004f); quad(c - u * (a - e), u * (2 * (a - e)), { 0, 0, .10f }, t, 1, 1, true); sun.lamps.push_back({ V3{ x, y, z - .04f } + way * (d + .05f), color(t, k), norm(way * .5f + V3{ 0, 0, -1 }), QlLamp::BULB, .08f });
    }
    void bulb(V3 at, C4 c, float wide) { sun.lamps.push_back({ at, c, { 0, 0, 1 }, QlLamp::BULB, wide }); }

    void build() {
        eyeTop = 1.7f; eyeLow = 1.0f; lid = QX_METAL; tunnel(); caves(); platform(); lobby(); corridorA(); corridorB(); office(); tram();
        off.resize(quads.size(), V2{ 0, 0 }); for (auto& d : doors) for (size_t i = d.q0; i < d.q1; i++) d.was.push_back(quads[i].o);
    }
    static constexpr float WEST = -58, EAST = 6, S = 2.2f, D = -.9f, H = 3.6f;   // the tunnel
    void tunnel() {                                          // old concrete, a pipe along it, and a warm lamp from time to time
        std::vector<Hole> h; for (float x : { -50.f, -38.f, -26.f, -14.f }) h.push_back({ 'n', x - 3, x + 3, D, 2.9f }); h.push_back({ 'n', -2.6f, 2.6f, -.15f, 2.8f });
        room(WEST, -S, EAST, S, D, H, QX_CONC, QX_TRACK, QX_CONC, 3.2f, h); for (size_t i = 0; i < quads.size(); i++) if (quads[i].tex == QX_TRACK) { quads[i].su = 8 / 2.f; quads[i].sv = 1; off[i] = { 0, 0 }; }
        for (float x = -54; x < 4; x += 8) if (x != -30) lamp(QX_WARM, x, 0, H, .55f, .30f, x == -46 ? 8.f : 15.f);
        for (float x : { -56.f, -44.f, -32.f, -20.f, -8.f }) { thing(x - .3f, -S, D, x + .3f, -S + .40f, H, QX_CONC, 3.2f); thing(x - .3f, S - .40f, D, x + .3f, S, H, QX_CONC, 3.2f); box(x - .3f, -S, H - .40f, x + .3f, S, H, QX_CONC, 3.2f); box(x - .31f, -S + .39f, H - .43f, x + .31f, S - .39f, H - .39f, QX_HAZARD, .8f); }
        pipe({ WEST, -S + .30f, 2.72f }, 0, EAST - WEST, .20f, QX_PIPE, 4); pipe({ WEST, -S + .16f, 2.34f }, 0, EAST - WEST, .09f, QX_GREEN, 6);
        hang({ -4.6f, S - .02f }, { -3.0f, S - .02f }, 1.2f, 1.0f, QX_OFFICES); sconce(QX_RED, 3.6f, S, 2.2f, { 0, -1, 0 }, 2.6f); sconce(QX_COOL, -20, -S + .40f, 1.7f, { 0, 1, 0 }, 2.2f); sconce(QX_RED, -32, -S + .40f, 1.7f, { 0, 1, 0 }, 3.2f);
    }
    void caves() {                                           // four of them beside the tunnel
        for (int i = 0; i < 4; i++) {
            const float x = -50.f + 12 * i, y = S + .2f, b = y + 4.2f; room(x - 3, y, x + 3, b, D, 2.9f, i == 1 ? QX_WALLC : i == 3 ? QX_WALLB : QX_ROCK, QX_SLAB, i & 1 ? QX_CEIL : QX_ROCK, 3.8f, { { 's', x - 3, x + 3, D, 2.9f } }); through(x - 3, x + 3, S, y, D, 2.9f, QX_TRIM);
            if (i == 0) { thing(x - 2.2f, y + 1.2f, D, x + 2.2f, y + 3.4f, .1f, QX_METAL, 1); quad({ x - 2.0f, y + 1.4f, .11f }, { 4, 0, 0 }, { 0, 1.8f, 0 }, QX_GOO, 2, 1, true); for (float z : { .85f, 1.4f }) pipe({ x - 3, b - .24f, z }, 0, 6, .16f, QX_PIPE, 2); bulb({ x, y + 2.3f, .35f }, { 1.6f, 3.2f, .5f, 1 }, .7f); lamp(QX_WARM, x - 1.8f, y + 3.2f, 2.9f, .25f, .25f, 3.5f); }   // the soup of level 2
            if (i == 1) { hang({ x - 1.6f, b - .02f }, { x + 1.6f, b - .02f }, -.1f, 2.4f, QX_LOGO); for (float q : { -2.4f, 2.4f }) barrel(x + q, y + 2.6f, .36f, D, .2f, QX_BARREL, 2); lamp(QX_LAMP, x, y + 3.1f, 2.9f, .9f, .22f, 11); sconce(QX_COOL, x - 3, y + 1.6f, 1.6f, { 1, 0, 0 }, 2.6f); sconce(QX_COOL, x + 3, y + 1.6f, 1.6f, { -1, 0, 0 }, 2.6f); }
            if (i == 2) { for (int j = 0; j < 7; j++) { static const float B[7][3] = { { -2.1f, 1.2f, 0 }, { -1.2f, 1.5f, 0 }, { -.3f, 1.1f, 0 }, { -1.7f, 1.4f, 1 }, { -.8f, 1.3f, 1 }, { 1.4f, 2.4f, 0 }, { 2.2f, 1.8f, 0 } }; barrel(x + B[j][0], y + B[j][1], .38f, D + B[j][2] * 1.12f, D + (B[j][2] + 1) * 1.12f - .01f, QX_BARREL, 2); } thing(x + .4f, y + 3, D, x + 2, y + 4, .5f, QX_CRATE, 1.4f); lamp(QX_WARM, x + .4f, y + 1.7f, 2.9f, .3f, .3f, 11); sconce(QX_RED, x + 1.5f, b, 1.7f, { 0, -1, 0 }, 3); }
            if (i == 3) { for (int j = 0; j < 3; j++) { const float a = x - 2.4f + j * 1.7f; thing(a, y + 2.4f, D, a + 1.3f, y + 3.2f, -.15f, QX_WOOD, 1.5f); box(a + .3f, y + 2.6f, -.15f, a + 1.0f, y + 3.1f, .42f, QX_CABINET, 1, 0, QX_SCREEN); } hang({ x - 2, b - .02f }, { x + 2, b - .02f }, .7f, 1.5f, QX_BOARD); lamp(QX_LAMP, x - 1.2f, y + 1.8f, 2.9f, .9f, .22f, 9); lamp(QX_LAMP, x + 1.4f, y + 2.8f, 2.9f, .9f, .22f, 5); }
        }
    }
    void platform() {
        // the ledge in front of it, with a railing where the tram has no door
        box(-2.6f, HALF + .05f, -.16f, 2.6f, 2.4f, 0, QX_TREAD, 1.2f); quad({ -2.6f, HALF + .06f, .004f }, { 5.2f, 0, 0 }, { 0, .22f, 0 }, QX_HAZARD, 5.2f, .22f); solid(-2.85f, HALF, -2.6f, S, 9); solid(2.6f, HALF, 2.85f, S, 9); rail(-2.58f, -.92f, 1.42f, 0); rail(.92f, 2.58f, 1.42f, 0);
        const std::vector<Hole> h = { { 's', -2.6f, 2.6f, 0, 2.8f }, { 'n', -.75f, .75f, 0, 2.2f } }; sides(-3, 2.4f, 3, 5.4f, 0, 3, QX_WALLD, 3, h); flat(-3, 2.4f, 3, 5.4f, 3, QX_CEIL, 2.4f, false); flat(-3, 2.4f, 3, 5.4f, 0, QX_GRATE, 1.5f, true, false); through(-2.6f, 2.6f, 2.2f, 2.4f, 0, 2.8f, QX_TRIM);
        const float P = -1.5f; sides(-3, 2.4f, 3, 5.4f, P, 0, QX_CONC, 3.2f, {}); flat(-3, 2.4f, 3, 5.4f, P, QX_SLAB, 2.4f, true); pipe({ -3, 3.1f, P + .35f }, 0, 6, .22f, QX_PIPE, 2); pipe({ -3, 4.9f, P + .60f }, 0, 6, .12f, QX_GREEN, 3); sconce(QX_RED, 2.0f, 5.4f, P + 1.05f, { 0, -1, 0 }, 3.4f); sconce(QX_RED, -3, 3.9f, P + 1.05f, { 1, 0, 0 }, 2.4f);   // the pit
        for (float x : { -2.95f, 0.f }) quad({ x, 3.88f, -.012f }, { 2.95f, 0, 0 }, { 0, .10f, 0 }, QX_TRIM, 3, .1f);   // what the grating lies on
        box(-3, 4.72f, 2.46f, 3, 5.4f, 3, QX_DUCT, 1.1f); hang({ -1.9f, 4.715f }, { -1.0f, 4.715f }, 2.54f, .38f, QX_VENT); box(-3, 2.4f, 2.74f, 3, 2.62f, 3, QX_TRIM, .6f); lamp(QX_LAMP, -1.2f, 3.6f, 3, .75f, .18f, 9); lamp(QX_LAMP, 1.6f, 3.6f, 3, .75f, .18f, 3);
        box(-.95f, 5.32f, 0, -.75f, 5.4f, 2.4f, QX_HAZARD, .8f); box(.75f, 5.32f, 0, .95f, 5.4f, 2.4f, QX_HAZARD, .8f); box(-.75f, 5.32f, 2.2f, .75f, 5.4f, 2.4f, QX_HAZARD, .8f);
        hang({ -2.8f, 5.38f }, { -1.2f, 5.38f }, 1.0f, 1.2f, QX_LOGO); safe.push_back(quads.size()); hang({ 1.2f, 5.38f }, { 2.7f, 5.38f }, 1.0f, 1.2f, QX_SAFE); crate(2.15f, 4.50f, 0, .8f); through(-.75f, .75f, 5.4f, 5.6f, 0, 2.2f, QX_TRIM); sliding(-.75f, .75f, 5.47f, 2.2f);
    }
    void lobby() {                                           // with the guard
        room(-3, 5.6f, 3, 9.6f, 0, 3, QX_WALLC, QX_TILE, QX_CEIL, 3, { { 's', -.75f, .75f, 0, 2.2f }, { 'n', -.95f, .95f, 0, 2.4f } }); through(-.95f, .95f, 9.6f, 9.8f, 0, 2.4f, QX_TRIM);
        box(-3, 7.36f, 2.62f, 3, 7.84f, 3, QX_DUCT, .8f); thing(2.72f, 9.30f, 0, 3, 9.6f, 3, QX_CONC, 3.2f); box(-3, 5.6f, 2.78f, 3, 5.82f, 3, QX_TRIM, .6f); lamp(QX_LAMP, .9f, 8.7f, 3, .20f, .55f, 9); lamp(QX_LAMP, .3f, 6.6f, 3, .20f, .50f, 5); lamp(QX_WARM, -1.9f, 7.0f, 3, .22f, .22f, 12, QlLamp::SPOT); sconce(QX_COOL, -3, 9.0f, 2.05f, { 1, 0, 0 }, 2.4f); sconce(QX_COOL, 3, 8.3f, 2.45f, { -1, 0, 0 }, 2.0f);
        thing(-1.75f, 6.6f, 0, -1.25f, 8.4f, 1.02f, QX_METAL, 1.2f); box(-1.79f, 6.56f, 1.02f, -1.21f, 8.44f, 1.07f, QX_WOOD, 1.4f); thing(-3, 8.2f, 0, -1.75f, 8.4f, 1.02f, QX_METAL, 1.2f); box(-3, 8.16f, 1.02f, -1.79f, 8.44f, 1.07f, QX_WOOD, 1.4f); box(-1.68f, 7.7f, 1.07f, -1.34f, 8.15f, 1.41f, QX_CABINET, 1, 3, QX_SCREEN);
        thing(2.0f, 6.0f, 0, 2.9f, 7.0f, 1.95f, QX_METAL, 1, 3, QX_VENDING); bulb({ 1.75f, 6.5f, 1.3f }, { 1.0f, .55f, .40f, 1 }, .2f); hang({ 2.98f, 8.9f }, { 2.98f, 7.7f }, 1.0f, 1.4f, QX_POSTER1); hang({ -2.9f, 9.58f }, { -1.3f, 9.58f }, 1.3f, .55f, QX_OFFICES); hang({ 1.35f, 9.58f }, { 2.45f, 9.58f }, 1.25f, 1.1f, QX_LAMBDA); crate(-2.95f, 5.65f, 0, .8f); crate(-2.80f, 5.72f, .8f, .6f);   // nobody knows what is in them
    }
    void corridorA() {                                       // straight north. Three lamps, and none of them agrees with the others
        room(-1.1f, 9.8f, 1.1f, 19.8f, 0, 2.7f, QX_WALLA, QX_SLAB, QX_CEIL, 2.7f, { { 's', -.95f, .95f, 0, 2.4f }, { 'n', -1.1f, 1.1f, 0, 2.7f } }); through(-1.1f, 1.1f, 19.8f, 20.f, 0, 2.7f, QX_TRIM); box(.56f, 9.8f, 2.30f, 1.1f, 19.8f, 2.7f, QX_DUCT, .85f); for (float y : { 10.7f, 15.6f }) hang({ .555f, y + .7f }, { .555f, y }, 2.35f, .30f, QX_VENT);
        pipe({ -.99f, 9.8f, 2.48f }, 1, 10, .085f, QX_GREEN, 3.4f); pipe({ -1.03f, 9.8f, 2.30f }, 1, 10, .045f, QX_PIPE, 2.6f); lamp(QX_LAMP, -.12f, 11.7f, 2.7f, .16f, .60f, 8); lamp(QX_LAMP, -.12f, 15.0f, 2.7f, .16f, .60f, 2.6f); lamp(QX_WARM, -.12f, 18.5f, 2.7f, .20f, .20f, 8, QlLamp::BULB); sconce(QX_RED, -1.1f, 16.5f, 2.20f - .02f, { 1, 0, 0 }, .9f);
        for (float y : { 10.2f, 13.70f, 17.05f }) { for (float x : { -1.1f, .98f }) box(x, y, 0, x + .12f, y + .22f, 2.70f, QX_CONC, 2.4f); box(-1.1f, y, 2.52f, 1.1f, y + .22f, 2.70f, QX_CONC, 2.4f); } quad({ -1.1f, 9.82f, .004f }, { 2.2f, 0, 0 }, { 0, .22f, 0 }, QX_HAZARD, 2.2f, .22f); quad({ -1.1f, 19.56f, .004f }, { 2.2f, 0, 0 }, { 0, .22f, 0 }, QX_HAZARD, 2.2f, .22f);
        for (float y : { 11.0f, 16.0f }) { doorway('w', -1.1f, y, y + 1, 2.1f); doorway('e', 1.1f, y, y + 1, 2.1f); } hang({ 1.08f, 15.2f }, { 1.08f, 14.2f }, .95f, 1.2f, QX_POSTER2); burnt.push_back(quads.size()); hang({ -1.085f, 12.6f }, { -1.085f, 15.1f }, .05f, 2.5f, QX_CLEAR);
        box(1.0f, HEAL_Y - .21f, .95f, 1.1f, HEAL_Y + .21f, 1.55f, QX_METAL, 1, 3, QX_HEAL); box(1.0f, POWER_Y - .21f, .95f, 1.1f, POWER_Y + .21f, 1.55f, QX_METAL, 1, 3, QX_POWER);
    }
    void corridorB() {                                       // to the east. The window of the office is in its north wall
        room(-1.1f, 20, 10, 22.2f, 0, 2.7f, QX_WALLB, QX_SLAB, QX_CEIL, 2.7f, { { 's', -1.1f, 1.1f, 0, 2.7f }, { 'n', 3.8f, 7.0f, .98f, 2.15f }, { 'n', 8.1f, 9.2f, 0, 2.1f } }); through(3.8f, 7.0f, 22.2f, 22.4f, .98f, 2.15f, QX_TRIM); through(8.1f, 9.2f, 22.2f, 22.4f, 0, 2.1f, QX_TRIM); sliding(8.1f, 9.2f, 22.27f, 2.1f);
        box(-1.1f, 21.78f, 2.34f, 10, 22.2f, 2.7f, QX_DUCT, .85f); hang({ 2.2f, 21.775f }, { 2.9f, 21.775f }, 2.38f, .28f, QX_VENT); pipe({ 1.1f, 20.12f, 2.50f }, 0, 8.9f, .09f, QX_PIPE, 3); pipe({ 1.1f, 20.07f, 2.33f }, 0, 8.9f, .045f, QX_GREEN, 2.3f);
        lamp(QX_WARM, 0, 21.0f, 2.7f, .25f, .25f, 7, QlLamp::BULB); lamp(QX_LAMP, 2.6f, 20.95f, 2.7f, .60f, .16f, 3.5f); lamp(QX_LAMP, 5.6f, 20.95f, 2.7f, .60f, .16f, 8.5f); sconce(QX_RED, 10, 21.1f, 2.05f, { -1, 0, 0 }, 3.2f); lamp(QX_WARM, 8.65f, 21.0f, 2.7f, .20f, .20f, 4, QlLamp::SPOT);
        for (float x : { 3.35f, 7.70f }) { box(x, 20, 2.52f, x + .22f, 22.2f, 2.70f, QX_CONC, 2.4f); box(x, 20, 0, x + .22f, 20.12f, 2.70f, QX_CONC, 2.4f); box(x, 22.08f, 0, x + .22f, 22.2f, 2.70f, QX_CONC, 2.4f); }
        hang({ -1.08f, 20.4f }, { -1.08f, 21.9f }, 1.1f, 1.1f, QX_LOGO); doorway('s', 20, 3.75f, 4.75f, 2.1f); burnt.push_back(quads.size()); hang({ 7.65f, 20.015f }, { 5.0f, 20.015f }, .05f, 2.3f, QX_CLEAR); hang({ 1.4f, 22.18f }, { 3.0f, 22.18f }, 1.2f, .6f, QX_OFFICES); hang({ 9.98f, 21.7f }, { 9.98f, 20.5f }, .55f, 1.4f, QX_POSTER1); crate(1.6f, 20.03f, 0, .7f); crate(1.66f, 20.05f, .7f, .55f); crate(9.35f, 21.55f, 0, .6f);
    }
    void office() {
        room(2.6f, 22.4f, 9.8f, 27, 0, 2.7f, QX_WALLB, QX_CARPET, QX_CEIL, 2.7f, { { 's', 3.8f, 7.0f, .98f, 2.15f }, { 's', 8.1f, 9.2f, 0, 2.1f } }); box(2.6f, 25.5f, 2.34f, 9.8f, 26.0f, 2.7f, QX_DUCT, .9f); lamp(QX_LAMP, 5.0f, 24.3f, 2.7f, .75f, .20f, 7); lamp(QX_LAMP, 8.2f, 24.3f, 2.7f, .75f, .20f, 2.4f); lamp(QX_WARM, 5.3f, 26.5f, 2.7f, .20f, .20f, 6, QlLamp::BULB);
        box(4.2f, 22.42f, .70f, 6.6f, 23.35f, .76f, QX_WOOD, 1.2f); thing(4.25f, 22.45f, 0, 4.85f, 23.3f, .70f, QX_CABINET, .7f, 2, QX_CABINET); thing(5.95f, 22.45f, 0, 6.55f, 23.3f, .70f, QX_CABINET, .7f, 2, QX_CABINET); solid(4.2f, 22.4f, 6.6f, 23.35f, .76f);
        for (int i = 0; i < 4; i++) thing(2.65f, 23.2f + i * .62f, 0, 3.25f, 23.78f + i * .62f, 1.35f, QX_CABINET, 1.35f, 1, QX_CABINET); hang({ 4.2f, 26.98f }, { 6.4f, 26.98f }, 1.0f, 1.2f, QX_BOARD); hang({ 9.78f, 25.9f }, { 9.78f, 24.9f }, .75f, 1.2f, QX_POSTER2); thing(8.8f, 26.1f, 0, 9.7f, 26.9f, .8f, QX_CRATE, .8f);
        // the chair: a seat on one leg, and its back
        box(5.15f, 23.78f, .44f, 5.65f, 24.26f, .52f, QX_SEAT, .5f); box(5.17f, 24.24f, .62f, 5.63f, 24.30f, 1.12f, QX_SEAT, .5f); box(5.36f, 23.98f, .08f, 5.44f, 24.06f, .44f, QX_TRIM, 1); box(5.36f, 24.20f, .48f, 5.44f, 24.25f, .66f, QX_TRIM, 1); box(5.16f, 23.98f, .03f, 5.64f, 24.06f, .08f, QX_TRIM, 1); box(5.36f, 23.78f, .03f, 5.44f, 24.26f, .08f, QX_TRIM, 1);
    }
    void tram() {                                            // where it stops
        tram0 = quads.size(); const float W = 2.1f; box(-W, -HALF, -.14f, W, HALF, 0, QX_TREAD, 1); eyeTop = 9; box(-W, -HALF, 2.35f, W, HALF, 2.5f, QX_METAL, 1.2f); eyeTop = 1.7f;
        for (float x : { -W, W - .1f }) { box(x, -HALF, 0, x + .1f, HALF, .85f, QX_HAZARD, 1.2f); for (float y : { -HALF, HALF - .1f }) box(x, y, .85f, x + .1f, y + .1f, 2.35f, QX_TRIM, 1); } box(-W, -HALF, 0, W, -HALF + .06f, .85f, QX_METAL, 1.2f); for (float x : { -W, .75f }) box(x, HALF - .06f, 0, x + W - .75f, HALF, .85f, QX_METAL, 1.2f);
        for (float x : { -.80f, .72f }) box(x, HALF - .08f, .0f, x + .08f, HALF, 2.35f, QX_HAZARD, .5f); box(-W + .1f, -HALF + .06f, .0f, -W + .6f, HALF - .5f, .46f, QX_SEAT, .8f); quad({ -.5f, .3f, 2.345f }, { 1, 0, 0 }, { 0, -.6f, 0 }, QX_WARM, 1, 1, true); sun.lamps.push_back({ { 0, 0, 2.3f }, color(QX_WARM, 2.8f), { 0, 0, -1 }, QlLamp::PANEL, .3f }); hang({ -.75f, -HALF + .07f }, { -1.7f, -HALF + .07f }, .1f, .68f, QX_LOGO); tram1 = quads.size();
        solid(-W, -HALF - .2f, W, -HALF + .06f, 9); solid(-W - .1f, -HALF, -W + .55f, HALF, 9); solid(W - .1f, -HALF, W + .1f, HALF, 9); solid(-W, HALF - .08f, -.75f, HALF + .05f, 9); solid(.75f, HALF - .08f, W, HALF + .05f, 9); for (size_t i = tram0; i < tram1; i++) tramWas.push_back(quads[i].o);
    }

    // the light on somebody who stands there, 0x808080 is as bright as the picture itself
    u32 light(float x, float y) const { const C4 c = sun.full({ x, y, 1.1f }, { 0, 0, 1 }, 4); auto q = [](float v) { return std::max(.24f, v * .85f + .10f); }; return QlLight::pack({ q(c.r), q(c.g), q(c.b), 1 }); }
    u32 lightNear(float x, float y) const { return y > 19.9f ? hall[clampv((int)(x * 2 + .5f), 0, 20)] : y > 9.6f ? hallA[clampv((int)((y - 9.8f) * 2 + .5f), 0, 20)] : light(x, y); }   // the same, but quick
    void make(const QlSigns& W) {
        tex.resize(QX_ALL); pRows(QX_ALL, [&](int t) { qxMake(tex[t], t, W); ++done; }); detail.make(); build(); ++done; sun.boxes = boxes; map.resize(quads.size()); pRows((int)quads.size(), [&](int i) { sun.bake(quads[i], map[i]); }); for (int i = 0; i <= 20; i++) { hall[i] = light(i * .5f, 21.2f); hallA[i] = light(0, 9.8f + i * .5f); } done += 2;
    }

    // ---- what changes
    void setDay(int day) { for (size_t i : safe) quads[i].tex = QX_SAFE + day; for (size_t i : burnt) quads[i].tex = day >= 3 ? QX_BURNT : QX_CLEAR; for (auto& d : doors) open(d, 0); }
    void tramAt(float x) { for (size_t i = tram0; i < tram1; i++) quads[i].o = tramWas[i - tram0] + V3{ x, 0, 0 }; }
    void open(Slide& s, float how) { s.how = how; for (size_t i = s.q0; i < s.q1; i++) quads[i].o = s.was[i - s.q0] + s.way * how; obs[s.ob].top = how > .85f ? -9.f : 9.f; }
};
