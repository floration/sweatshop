// glizzy_play.h - Glizzy's World of Rizz & Holes, the rules: the courses, the ball, what is in its way, and who has how much rizz left.
// No window, no picture and no sound in here, so the self test can play it. x goes right, y goes away from us, z goes up, 1 is one yard.
//
// As in the space golf of 1995: pull back from the ball and let go. Every hole gives you its par in rizz, every putt costs 1, what is left
// goes with you to the next hole. At 0 the evening is over. A hole can have more than one map: the cup of the first leads to the second.
#pragma once

namespace gz {
static const float BALL_R = .12f, RAIL_H = .20f, CUP_R = .19f, GRAV = 9.f, FRICTION = 2.3f, VMAX = 9.5f; static const int HOLES = 9, MAXP = 4;
struct P3 { float x, y, z; };

// ------------------------------------------------------------------ the ground: flat pieces with any corners, tilted or not
enum Ground { CARPET, ICE, BELT };
struct Piece {
    std::vector<P3> v; int kind = CARPET; bool air = false; int open = 0; float bx = 0, by = 0, gx = 0, gy = 0, c = 0;      // air: a bridge, one can go under it. open: edges without a rail, one bit each. bx, by: where a belt goes
    float z(float x, float y) const { return gx * x + gy * y + c; }
    bool in(float x, float y) const { const int n = (int)v.size(); for (int i = 0; i < n; i++) { const P3 &a = v[i], &b = v[(i + 1) % n]; if ((b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x) < -1e-4f) return false; } return true; }
    void plane() { const P3 a = v[0], b = v[1]; for (size_t i = 2; i < v.size(); i++) { const P3 q = v[i]; const float d = (b.x - a.x) * (q.y - a.y) - (b.y - a.y) * (q.x - a.x); if (fabsf(d) < 1e-4f) continue; gx = ((b.z - a.z) * (q.y - a.y) - (q.z - a.z) * (b.y - a.y)) / d; gy = ((q.z - a.z) * (b.x - a.x) - (b.z - a.z) * (q.x - a.x)) / d; c = a.z - gx * a.x - gy * a.y; return; } }
};
struct Wall { float x0, y0, x1, y1, nx, ny, z0, z1; int of; bool rail, air; };      // along an edge of piece `of`. z0, z1: how high the ground is at its ends. Without a rail it only stops who comes from below

// ------------------------------------------------------------------ what stands, rolls and turns on it
enum { POT, SPIT, TRAIN, CAR, GUARD, DOOR, PIPE, CHAIN, PUDDLE };
struct Thing { int k; float x, y; float a = 0, b = 0, c = 1, r = .3f, hx = .5f, hy = .3f, h = .7f, z = 0, z2 = 0; int n = 3; };
//   POT     a shisha, r wide: the ball bounces off faster than it came
//   SPIT    turns c radians per second, n knives from a to r. With hx > 0 there is a kebab in the middle, hx wide
//   TRAIN, CAR, GUARD   a box of 2 hx by 2 hy that goes from x, y to x + a, y + b and back, c seconds each way. A guard sends you back to the tee
//   DOOR    the same box, but it stands: open for a seconds, closed for b
//   PIPE    what falls in comes out at a, b, in direction c (radians)
//   CHAIN   gold, worth 1 rizz.  PUDDLE   apple molasses, r wide
struct Map {
    std::vector<Piece> p; std::vector<Wall> w; std::vector<Thing> th; std::vector<P3> way; P3 tee = {}, cup = {}; int look = 0; bool inv = false;      // way: from the tee to the cup, for the self test. inv: hills pull instead of push
    int add(std::vector<P3> v, int open = 0, int kind = CARPET) { Piece q; q.v = std::move(v); q.open = open; q.kind = kind; q.plane(); p.push_back(q); return (int)p.size() - 1; }
    int flat(float x0, float y0, float x1, float y1, float z = 0, int open = 0) { return add({ { x0, y0, z }, { x1, y0, z }, { x1, y1, z }, { x0, y1, z } }, open); }      // edges: 1 front, 2 right, 4 back, 8 left
    int rampX(float x0, float y0, float x1, float y1, float a, float b, int open = 0) { return add({ { x0, y0, a }, { x1, y0, b }, { x1, y1, b }, { x0, y1, a } }, open); }
    int rampY(float x0, float y0, float x1, float y1, float a, float b, int open = 0) { return add({ { x0, y0, a }, { x1, y0, a }, { x1, y1, b }, { x0, y1, b } }, open); }
    int belt(float x0, float y0, float x1, float y1, float bx, float by, float z = 0) { const int i = flat(x0, y0, x1, y1, z); p[i].kind = BELT; p[i].bx = bx; p[i].by = by; return i; }
    int find(float x, float y, float z, float tol) const { int o = -1; for (int i = 0; i < (int)p.size(); i++) if (p[i].in(x, y)) { const float d = fabsf(p[i].z(x, y) - z); if (d < tol) tol = d, o = i; } return o; }
    float top(float x, float y) const { float o = -9; for (auto& q : p) if (q.in(x, y)) o = std::max(o, q.z(x, y)); return o < -8 ? 0 : o; }
    void at(P3& q) const { q.z = top(q.x, q.y); }
    void walls() {
        for (int i = 0; i < (int)p.size(); i++) {
            const Piece& q = p[i]; const int n = (int)q.v.size(); for (int e = 0; e < n; e++) {
                const P3 a = q.v[e], b = q.v[(e + 1) % n]; const float len = hypotf(b.x - a.x, b.y - a.y), ux = (b.x - a.x) / len, uy = (b.y - a.y) / len; struct Next { float s0, s1; int j; }; std::vector<Next> nb; std::vector<float> cut = { 0, len };
                for (int j = 0; j < (int)p.size(); j++) if (j != i) { const int m = (int)p[j].v.size(); for (int f = 0; f < m; f++) { const P3 c = p[j].v[f], d = p[j].v[(f + 1) % m]; if (fabsf((c.x - a.x) * uy - (c.y - a.y) * ux) > .01f || fabsf((d.x - a.x) * uy - (d.y - a.y) * ux) > .01f) continue; const float s1 = (c.x - a.x) * ux + (c.y - a.y) * uy, s0 = (d.x - a.x) * ux + (d.y - a.y) * uy; if (s1 - s0 < .02f || s1 < .01f || s0 > len - .01f) continue; nb.push_back({ std::max(0.f, s0), std::min(len, s1), j }); cut.push_back(nb.back().s0); cut.push_back(nb.back().s1); } }
                std::sort(cut.begin(), cut.end()); for (size_t k = 0; k + 1 < cut.size(); k++) {
                    const float s0 = cut[k], s1 = cut[k + 1]; if (s1 - s0 < .02f) continue; const float x0 = a.x + ux * s0, y0 = a.y + uy * s0, x1 = a.x + ux * s1, y1 = a.y + uy * s1, z0 = q.z(x0, y0), z1 = q.z(x1, y1); bool same = false, cliff = false;
                    for (auto& o : nb) if (o.s0 < s0 + .01f && o.s1 > s1 - .01f) { const float d0 = p[o.j].z(x0, y0) - z0, d1 = p[o.j].z(x1, y1) - z1; if (fabsf(d0) < .03f && fabsf(d1) < .03f) same = true; else if (d0 + d1 > 0 && !p[o.j].air) cliff = true; }
                    if (same) continue; w.push_back({ x0, y0, x1, y1, uy, -ux, z0, z1, i, !cliff && !(q.open >> e & 1), q.air });
                } } }
        at(tee); at(cup); for (auto& t : th) { t.z = top(t.x, t.y); if (t.k == PIPE) t.z2 = top(t.a, t.b); } if (way.empty()) way = { tee, cup }; else { for (auto& q : way) if (q.z == 0) at(q); way.insert(way.begin(), tee); way.push_back(cup); }
    }
};
static void spot(const Thing& q, float t, float& x, float& y, float& vx, float& vy) { x = q.x; y = q.y; vx = vy = 0; if (q.k != TRAIN && q.k != CAR && q.k != GUARD) return; const float w = PI_ / q.c, f = .5f - .5f * cosf(w * t), df = .5f * w * sinf(w * t); x += q.a * f; y += q.b * f; vx = q.a * df; vy = q.b * df; }
static bool shutNow(const Thing& q, float t) { return fmodf(t, q.a + q.b) > q.a; }

// ------------------------------------------------------------------ the nine holes
enum Look_ { LAWN, STATION, GRILL, SKY_, ROAD_, LOUNGE, CLUB, TILES, KITCHEN };
struct Hole { const char* name; int par; const char* tip; std::vector<Map> m; };
static std::vector<Hole> course() {
    std::vector<Hole> H; auto add = [&](const char* n, int par, const char* tip, std::vector<Map> m) { for (auto& q : m) q.walls(); H.push_back({ n, par, tip, std::move(m) }); };
    {   // a hump, a hole that is not the hole, and a kiosk that is always open
        Map a; a.look = LAWN; a.tee = { 8.6f, 1.2f, 0 }; a.cup = { 1.5f, 7.4f, 0 }; a.add({ { 1, 0, 0 }, { 4, 0, 0 }, { 4, 3, 0 }, { 0, 3, 0 }, { 0, 1, 0 } }); a.rampX(4, 0, 5, 3, 0, .32f); a.rampX(5, 0, 6, 3, .32f, 0); a.flat(6, 0, 10, 3); a.flat(0, 3, 4, 6); a.flat(6, 3, 10, 6); a.flat(0, 6, 4, 9); a.rampX(4, 6, 5, 9, 0, .32f); a.rampX(5, 6, 6, 9, .32f, 0); a.add({ { 6, 6, 0 }, { 10, 6, 0 }, { 10, 8, 0 }, { 9, 9, 0 }, { 6, 9, 0 } });
        a.th = { { CHAIN, 8.8f, 7.4f } }; a.way = { { 2.4f, 1.6f, 0 } }; add("KIOSK STARS", 4, "Click the ball, pull back, let go.", { a });
    }
    {   // the line that is always late
        Map a; a.look = STATION; a.tee = { 1.2f, 1.2f, 0 }; a.cup = { 2, 8.2f, 0 }; a.flat(0, 0, 10, 2.4f); a.belt(7, 2.4f, 10, 5, 0, 1.8f); a.belt(0, 2.4f, 2.6f, 5, 0, -2.4f); a.flat(0, 5, 10, 9.4f); a.th = { { TRAIN, 2, 6.3f, 6, 0, 3.2f, .3f, 1.2f, .36f, .8f }, { CHAIN, 9.2f, 8.6f } }; a.way = { { 8.5f, 1.4f, 0 }, { 8.5f, 7.4f, 0 } };
        add("SUBWAY TRAX", 5, "The belts go one way. The train does not.", { a });
    }
    {   // he has been turning since 1987
        Map a; a.look = GRILL; a.tee = { 4.5f, .9f, 0 }; a.cup = { 4.5f, 8.1f, 0 }; a.add({ { 2.5f, 0, 0 }, { 6.5f, 0, 0 }, { 9, 2.5f, 0 }, { 9, 6.5f, 0 }, { 6.5f, 9, 0 }, { 2.5f, 9, 0 }, { 0, 6.5f, 0 }, { 0, 2.5f, 0 } }); a.th = { { SPIT, 4.5f, 4.5f, .5f, 0, .9f, 2.7f, .52f }, { CHAIN, .7f, 4.5f }, { POT, 7.3f, 6.6f, 0, 0, 1, .32f } }; a.way = { { 8, 4.5f, 0 } };
        add("KEBAB NEBULA", 4, "With everything? Wait for the knives.", { a });
    }
    {   // gravity has read it the wrong way around
        Map a; a.look = SKY_; a.inv = true; a.tee = { 1.2f, 1.4f, 0 }; a.cup = { 8.7f, 1.4f, 0 }; a.flat(0, 0, 2.6f, 5.6f); a.rampX(2.6f, 0, 5, 5.6f, 0, .75f); a.rampX(5, 0, 7.4f, 5.6f, .75f, 0); a.flat(7.4f, 0, 10, 5.6f); a.add({ { 0, 5.6f, 0 }, { 2.6f, 5.6f, 0 }, { 7.4f, 5.6f, 0 }, { 10, 5.6f, 0 }, { 10, 8, 0 }, { 9, 9, 0 }, { 1, 9, 0 }, { 0, 8, 0 } }); a.th = { { CHAIN, 5, 4.9f }, { POT, 5, 7.3f, 0, 0, 1, .36f } }; a.way = {};
        add("UPSIDE DOWNTOWN", 4, "The ball rolls up the hills. Nobody knows why.", { a });
    }
    {   // the tunnel is short and has a car in it, the bridge is long and has a view
        Map a; a.look = ROAD_; a.tee = { 1.2f, 1, 0 }; a.cup = { 8.7f, 8.4f, 0 }; a.flat(0, 0, 10, 2.2f); a.rampY(8, 2.2f, 10, 5, 0, .9f); a.flat(8, 5, 10, 7, .9f); a.flat(2, 5, 8, 7, .9f); a.p.back().air = true; a.flat(0, 5, 2, 7, .9f, 4); a.flat(3.8f, 2.2f, 6.2f, 7.2f); a.flat(0, 7.2f, 10, 9.6f); a.p[4].v[2].y = a.p[4].v[3].y = 7.2f; a.p[2].v[2].y = a.p[2].v[3].y = 7.2f; a.p[3].v[2].y = a.p[3].v[3].y = 6.8f;
        a.th = { { CAR, 4.6f, 3.4f, 0, 3.8f, 2.1f, .3f, .36f, .72f, .5f }, { CHAIN, 1, 5.7f } }; a.way = { { 5, 1.2f, 0 }, { 5, 8.2f, 0 } }; add("RING ROAD OF SATURN", 5, "Tunnel or bridge. The car has a good stereo.", { a });
    }
    {   // it smells of apples
        Map a; a.look = LOUNGE; a.tee = { 1.8f, 8, 0 }; a.cup = { 8.3f, 8, 0 }; a.add({ { 1.2f, 0, 0 }, { 4.2f, 0, 0 }, { 4.2f, 3, 0 }, { 0, 3, 0 }, { 0, 1.2f, 0 } }); a.flat(0, 3, 4.2f, 9.4f); a.flat(4.2f, 0, 5.8f, 3); a.add({ { 5.8f, 0, 0 }, { 8.8f, 0, 0 }, { 10, 1.2f, 0 }, { 10, 3, 0 }, { 5.8f, 3, 0 } }); a.flat(5.8f, 3, 10, 9.4f);
        a.th = { { PUDDLE, 2.2f, 4.6f, 0, 0, 1, .85f }, { PUDDLE, 7.2f, 4.4f, 0, 0, 1, .8f }, { POT, 8.4f, 5.9f, 0, 0, 1, .36f }, { POT, 6.7f, 6.7f, 0, 0, 1, .36f }, { POT, 5, 1.9f, 0, 0, 1, .32f }, { CHAIN, 9.3f, 2 } }; a.way = { { 2.6f, 1.4f, 0 }, { 7.4f, 1.4f, 0 } }; add("SHISHA FOG", 5, "Apple molasses. The ball loves it there.", { a });
    }
    {   // it is not about the shoes. It is about the shoes
        Map a; a.look = CLUB; a.tee = { 8.6f, 1, 0 }; a.cup = { 2.4f, 8.6f, 0 }; a.add({ { 0, 0, 0 }, { 10, 0, 0 }, { 10, 4.6f, 0 }, { 0, 4.6f, 0 } }); a.flat(3.8f, 4.6f, 6.2f, 6); a.add({ { 1, 6, 0 }, { 9, 6, 0 }, { 9, 8.4f, 0 }, { 8, 9.6f, 0 }, { 2, 9.6f, 0 }, { 1, 8.4f, 0 } }, 0, ICE);
        a.th = { { GUARD, 4.2f, 4.1f, 1.6f, 0, 1.5f, .3f, .34f, .24f, 1.5f }, { DOOR, 5, 5.3f, 3.2f, 1.6f, 1, .3f, 1.2f, .12f, .9f }, { POT, 2.4f, 2.6f, 0, 0, 1, .3f }, { CHAIN, 8, 7.2f } }; a.way = { { 5, 2.4f, 0 }, { 5, 7, 0 } }; add("NOT TONIGHT", 6, "Past the man, then the door. Wet floor inside.", { a });
    }
    {   // three ways out of the station, two of them are wrong. Then the last bus, which has left
        Map a; a.look = TILES; a.tee = { 1.2f, .9f, 0 }; a.cup = { 8.6f, 8.2f, 0 }; a.flat(0, 0, 10, 2.2f); a.rampY(3.6f, 2.2f, 6.4f, 3, 0, .24f); a.rampY(3.6f, 3, 6.4f, 3.8f, .24f, 0); a.flat(3.6f, 3.8f, 6.4f, 5); a.flat(0, 2.2f, 3.6f, 5); a.flat(6.4f, 2.2f, 10, 5); a.flat(0, 6.4f, 10, 9.4f, .8f);
        a.th = { { PIPE, 1.4f, 4.2f, 9.3f, .8f, PI_ }, { PIPE, 5, 4.4f, 6.6f, 7.2f, .5f }, { PIPE, 8.6f, 4.2f, .8f, 8.6f, 0 }, { PUDDLE, 4.4f, 8.4f, 0, 0, 1, .7f }, { CHAIN, 9.3f, 2.8f }, { POT, 7.5f, 2, 0, 0, 1, .3f } }; a.way = { { 5, 2, 0 }, { 5, 4.4f, 0 }, { 6.6f, 7.2f, 0 } };
        Map b; b.look = TILES; b.tee = { 4.5f, .9f, 0 }; b.cup = { 7.6f, 8.8f, 0 }; b.flat(3, 0, 6, 2.6f); b.rampY(3, 2.6f, 6, 4.4f, 0, .62f, 4); b.flat(1, 6, 9, 9.8f, .1f, 1); b.th = { { CHAIN, 1.8f, 9 }, { POT, 5, 8.6f, 0, 0, 1, .34f } }; b.way = { { 4.5f, 7, 0 } }; add("WORM HOLE STATION", 6, "Three pipes. The one behind the bump is good.", { a, b });
    }
    {   // she has called eleven times
        Map a; a.look = KITCHEN; a.tee = { 1.2f, 1, 0 }; a.cup = { 8.8f, 8.4f, 0 }; a.flat(0, 0, 10, 2); a.belt(0, 2, 10, 4, -2.0f, 0); a.flat(0, 4, 10, 5.4f); a.belt(0, 5.4f, 10, 7.4f, 2.0f, 0); a.flat(0, 7.4f, 10, 9.4f); a.th = { { TRAIN, 2, 4.7f, 6, 0, 2.6f, .3f, 1.0f, .32f, .7f }, { CHAIN, .8f, 8.6f }, { POT, 7, 8.2f, 0, 0, 1, .3f } }; a.way = { { 4, 4.7f, 0 } };
        Map b; b.look = KITCHEN; b.tee = { 4.5f, .9f, 0 }; b.cup = { 4.5f, 5, .5f }; b.add({ { 2, 0, 0 }, { 7, 0, 0 }, { 9, 2.4f, 0 }, { 6.1f, 3.4f, 0 }, { 2.9f, 3.4f, 0 }, { 0, 2.4f, 0 } }); b.add({ { 9, 2.4f, 0 }, { 9, 7.6f, 0 }, { 6.1f, 6.6f, 0 }, { 6.1f, 3.4f, 0 } }); b.add({ { 9, 7.6f, 0 }, { 7, 9.6f, 0 }, { 2, 9.6f, 0 }, { 0, 7.6f, 0 }, { 2.9f, 6.6f, 0 }, { 6.1f, 6.6f, 0 } }); b.add({ { 0, 7.6f, 0 }, { 0, 2.4f, 0 }, { 2.9f, 3.4f, 0 }, { 2.9f, 6.6f, 0 } });
        b.add({ { 2.9f, 3.4f, 0 }, { 6.1f, 3.4f, 0 }, { 5.3f, 4.2f, .34f }, { 3.7f, 4.2f, .34f } }); b.add({ { 6.1f, 3.4f, 0 }, { 6.1f, 6.6f, 0 }, { 5.3f, 5.8f, .34f }, { 5.3f, 4.2f, .34f } }); b.add({ { 6.1f, 6.6f, 0 }, { 2.9f, 6.6f, 0 }, { 3.7f, 5.8f, .34f }, { 5.3f, 5.8f, .34f } }); b.add({ { 2.9f, 6.6f, 0 }, { 2.9f, 3.4f, 0 }, { 3.7f, 4.2f, .34f }, { 3.7f, 5.8f, .34f } }); b.flat(3.7f, 4.2f, 5.3f, 5.8f, .34f);
        b.th = { { SPIT, 4.5f, 5, 2.1f, 0, .75f, 3.3f, 0, .3f, .3f, 0, 0, 4 }, { CHAIN, 4.5f, 8.9f }, { POT, 1.3f, 7.2f, 0, 0, 1, .32f }, { POT, 7.7f, 7.2f, 0, 0, 1, .32f } }; b.way = {}; add("MOM IS CALLING", 6, "Dinner is ready. You have two maps to get home.", { a, b });
    }
    return H;
}

// ------------------------------------------------------------------ the ball
enum Ev { E_RAIL = 1, E_LAND = 2, E_POT = 4, E_CUP = 8, E_PIPE = 16, E_OUT = 32, E_CHAIN = 64, E_GONE = 128, E_NOPE = 256, E_TRAIN = 512, E_KNIFE = 1024, E_FLY = 2048, E_LIP = 4096, E_DOOR = 8192, E_STICK = 16384 };
struct Ball {
    enum St { REST, ROLL, IN_CUP, PIPED, GONE, BACK }; St st = REST; float x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, t = 0, hold = 0, roll = 0, ox = 0, oy = 0; int on = -1, pipe = -1, pot = -1; bool chain = false;      // on: the piece it lies on, -1 in the air. pot: the one it hit last
    float speed() const { return hypotf(vx, vy); }
    void tee(const Map& m) { const bool c = chain; const float now = t; *this = Ball(); chain = c; t = now; x = m.tee.x; y = m.tee.y; z = m.tee.z; on = m.find(x, y, z, .1f); }
    void putt(float ang, float power) { const float s = VMAX * clampv(power, 0.f, 1.f); vx = cosf(ang) * s; vy = sinf(ang) * s; vz = 0; st = ROLL; roll = 0; ox = x; oy = y; }
    // away from something that moves with ux, uy, along n
    bool bounce(float nx, float ny, float give, float ux = 0, float uy = 0) { const float v = (vx - ux) * nx + (vy - uy) * ny; if (v >= 0) return false; vx -= (1 + give) * v * nx; vy -= (1 + give) * v * ny; return v < -.25f; }
    int box(const Thing& q, float X, float Y, float ux, float uy) { const float dx = x - X, dy = y - Y, ex = q.hx + BALL_R - fabsf(dx), ey = q.hy + BALL_R - fabsf(dy); if (ex <= 0 || ey <= 0 || z > q.z + q.h || z < q.z - .4f) return 0; if (ex < ey) { const float n = dx < 0 ? -1.f : 1.f; x += n * ex; return bounce(n, 0, .55f, ux, uy) ? 2 : 1; } const float n = dy < 0 ? -1.f : 1.f; y += n * ey; return bounce(0, n, .55f, ux, uy) ? 2 : 1; }
    int things(const Map& m) {
        int e = 0; for (int i = 0; i < (int)m.th.size(); i++) {
            const Thing& q = m.th[i]; const float dx = x - q.x, dy = y - q.y, d = hypotf(dx, dy) + 1e-5f; const bool level = z < q.z + q.h && z > q.z - .4f;
            if (q.k == POT) { if (!level || d > q.r + BALL_R) continue; x = q.x + dx / d * (q.r + BALL_R); y = q.y + dy / d * (q.r + BALL_R); if (bounce(dx / d, dy / d, .9f)) { const float s = speed(), k = std::max(s, 3.4f) / (s + .001f); vx *= k; vy *= k; pot = i; e |= E_POT; } }
            else if (q.k == SPIT) {
                if (q.hx > 0 && level && d < q.hx + BALL_R) { x = q.x + dx / d * (q.hx + BALL_R); y = q.y + dy / d * (q.hx + BALL_R); if (bounce(dx / d, dy / d, .7f)) e |= E_RAIL; }
                if (z < q.z + .7f) for (int k = 0; k < q.n; k++) { const float a = q.c * t + k * TAU / q.n, ca = cosf(a), sa = sinf(a), u = clampv(dx * ca + dy * sa, q.a, q.r), px = q.x + ca * u, py = q.y + sa * u, ex = x - px, ey = y - py, l = hypotf(ex, ey) + 1e-5f; if (l > BALL_R + .07f) continue; const float nx = ex / l, ny = ey / l; x = px + nx * (BALL_R + .07f); y = py + ny * (BALL_R + .07f); if (bounce(nx, ny, .7f, -sa * u * q.c, ca * u * q.c)) e |= E_KNIFE; }
            }
            else if (q.k == TRAIN || q.k == CAR || q.k == GUARD) { float X, Y, ux, uy; spot(q, t, X, Y, ux, uy); const int h = box(q, X, Y, ux, uy); if (h && q.k == GUARD) { st = BACK; hold = 1.1f; vx = vy = 0; return e | E_NOPE; } if (h == 2) e |= E_TRAIN; }
            else if (q.k == DOOR) { if (shutNow(q, t) && box(q, q.x, q.y, 0, 0) == 2) e |= E_DOOR; }
            else if (q.k == PIPE) { if (st == ROLL && on >= 0 && d < .24f) { st = PIPED; pipe = i; hold = .75f; return e | E_PIPE; } }
            else if (q.k == CHAIN) { if (!chain && d < .42f && fabsf(z - q.z) < .5f) { chain = true; e |= E_CHAIN; } }
        } return e;
    }
    int step(const Map& m, float dt) {                      // one 240th of a second. Gives back what happened
        t += dt; int e = 0; if (st == PIPED) { if ((hold -= dt) > 0) return 0; const Thing& q = m.th[pipe]; x = q.a; y = q.b; z = q.z2; on = m.find(x, y, z, .1f); vx = cosf(q.c) * 3.2f; vy = sinf(q.c) * 3.2f; st = ROLL; return E_OUT; }
        if (st == BACK) { if ((hold -= dt) <= 0) tee(m); return 0; } if (st == IN_CUP || st == GONE) { hold += dt; return 0; }
        if (st == REST) { const float a = vx, b = vy; e = things(m); if (st != REST) return e; if (hypotf(vx - a, vy - b) > .05f) st = ROLL, roll = 0; else vx = vy = 0; return e; }
        roll += dt; hold += dt; if (on >= 0) {
            const Piece& q = m.p[on]; const float s = 1 + q.gx * q.gx + q.gy * q.gy, g = m.inv ? -GRAV : GRAV; float ax = -g * q.gx / s, ay = -g * q.gy / s, fr = q.kind == ICE ? .55f : q.kind == BELT ? 3.2f : FRICTION; for (auto& p : m.th) if (p.k == PUDDLE && hypotf(x - p.x, y - p.y) < p.r) { if (fr < 5 && speed() > 1) e |= E_STICK; fr = 11; }
            const float rx = vx - q.bx, ry = vy - q.by, r = hypotf(rx, ry), sl = hypotf(ax, ay), dec = fr * dt; if (r <= dec && sl < fr) { vx = q.bx; vy = q.by; if (q.kind != BELT) { st = REST; vx = vy = 0; return e; } } else { const float k = r > 0 ? std::max(0.f, 1 - dec / r) : 0; vx = q.bx + rx * k + ax * dt; vy = q.by + ry * k + ay * dt; }
            const float up = vx * q.gx + vy * q.gy; x += vx * dt; y += vy * dt; if (q.in(x, y)) z = q.z(x, y);
            else { const float want = z + up * dt; const int to = m.find(x, y, want, .07f); if (to < 0) { on = -1; vz = up; z = want; e |= E_FLY; } else { const float nu = vx * m.p[to].gx + vy * m.p[to].gy; if (up - nu > 1.5f) { on = -1; vz = up; z = want + .004f; e |= E_FLY; } else { on = to; z = m.p[to].z(x, y); } } }
        } else {
            const float oz = z; vz -= GRAV * dt; x += vx * dt; y += vy * dt; z += vz * dt; int to = -1; float h = -99; for (int i = 0; i < (int)m.p.size(); i++) if (m.p[i].in(x, y)) { const float s = m.p[i].z(x, y); if (oz >= s - .05f && z <= s && s > h) h = s, to = i; }
            if (to >= 0) { const Piece& q = m.p[to]; const float g = vx * q.gx + vy * q.gy, n = vz - g; z = h; if (n < -1.4f) e |= E_LAND; if (n < -1.8f) { vz = g - n * .38f; vx *= .93f; vy *= .93f; } else { on = to; vz = 0; } } if (z < -5) { st = GONE; hold = 0; return e | E_GONE; }
        }
        for (auto& w : m.w) { const float ex = w.x1 - w.x0, ey = w.y1 - w.y0, k = clampv(((x - w.x0) * ex + (y - w.y0) * ey) / (ex * ex + ey * ey), 0.f, 1.f), dx = x - w.x0 - ex * k, dy = y - w.y0 - ey * k, d2 = dx * dx + dy * dy; if (d2 >= BALL_R * BALL_R) continue; const float g = w.z0 + (w.z1 - w.z0) * k; if (z >= g + (w.rail ? RAIL_H : -.02f) || (w.air && z < g - .45f)) continue; if (!w.rail && dx * w.nx + dy * w.ny < 0 && z > g - .06f) continue; const float d = sqrtf(d2); float nx = d > 1e-4f ? dx / d : -w.nx, ny = d > 1e-4f ? dy / d : -w.ny; x = w.x0 + ex * k + nx * BALL_R; y = w.y0 + ey * k + ny * BALL_R; if (bounce(nx, ny, .74f)) e |= E_RAIL; }
        if (on >= 0 && !m.p[on].in(x, y)) { const int to = m.find(x, y, z, .12f); if (to >= 0) on = to, z = m.p[to].z(x, y); } e |= things(m); if (st != ROLL) return e;
        if (on >= 0) { const float dx = m.cup.x - x, dy = m.cup.y - y, d = hypotf(dx, dy), s = speed(); if (fabsf(z - m.cup.z) < .1f) { if (d < CUP_R && s < 6.2f) { st = IN_CUP; hold = 0; return e | E_CUP; } if (d < CUP_R && hold > .3f) { hold = 0; on = -1; vz = 1.6f; vx *= .8f; vy *= .8f; e |= E_LIP; } else if (d < .34f && s < 2.6f && d > .01f) { vx += dx / d * 5 * dt; vy += dy / d * 5 * dt; } } }
        // it lies somewhere and only shivers, or it goes around for ever
        if (roll > .8f) { const float k = floorf(roll / .8f), was = floorf((roll - dt) / .8f); if (k != was) { if (on >= 0 && hypotf(x - ox, y - oy) < .06f) { st = REST; vx = vy = 0; } ox = x; oy = y; } } if (roll > 16 && on >= 0) st = REST, vx = vy = 0; return e;
    }
};

// ------------------------------------------------------------------ who has how much rizz
struct Game {
    const std::vector<Hole>& H; int players = 1, who = 0, hole = 0, map = 0, strokes = 0, rizz[MAXP] = {}, total[MAXP] = {}, card[MAXP][HOLES] = {}, saved = 0; bool out[MAXP] = {}, practice = false, got = false; Ball b; float left = 0;
    Game(const std::vector<Hole>& h, int n, int from = -1) : H(h), players(n) { practice = from >= 0; hole = practice ? from : 0; arrive(); }
    const Map& m() const { return H[hole].m[map]; } bool canPutt() const { return b.st == Ball::REST && rizz[who] > 0; } bool lastMap() const { return map + 1 >= (int)H[hole].m.size(); }
    void arrive() { map = strokes = 0; saved = rizz[who]; got = false; rizz[who] = (practice ? 0 : rizz[who]) + H[hole].par; b.chain = false; b.tee(m()); }
    void putt(float ang, float power) { rizz[who]--; strokes++; total[who]++; b.putt(ang, power); }
    int step(float dt) { left += dt; int e = 0; for (; left >= 1 / 240.f; left -= 1 / 240.f) { const int q = b.step(m(), 1 / 240.f); if (q & E_CHAIN) rizz[who]++, got = true; e |= q; } if (b.st == Ball::GONE && b.hold > .5f) b.tee(m()); return e; }
    bool holed() const { return b.st == Ball::IN_CUP && b.hold > .9f; } bool broke() const { return b.st == Ball::REST && rizz[who] <= 0; }
    void nextMap() { map++; b.chain = false; b.tee(m()); }
    // the hole is over for this player. true: somebody plays on
    bool next() { card[who][hole] = strokes; if (broke()) { out[who] = true; card[who][hole] = -strokes; } if (practice) return false; for (;;) { if (++who >= players) who = 0, hole++; if (hole >= HOLES) { hole = HOLES - 1; who = 0; return false; } bool any = false; for (int i = 0; i < players; i++) any |= !out[i]; if (!any) { who = 0; return false; } if (!out[who]) { arrive(); return true; } } }
};
}
