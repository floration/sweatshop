// booby_play.h - the rules of Boobies: how the bird flies, dives and comes up again, where the fish are, and who is good at it.
// Everything is measured in the dots of its small picture, 312 x 200. No drawing in here.
#pragma once

namespace bb {
static const int W = 312, H = 200, SEA = 78, FLOOR = 184, BIRDS = 5, CLIFF = 50, CLIFF_TOP = 50;
static const Pt SLING = { 44, 37 };
static const float PULL = 32, SPEED = 215, GRAV = 170, FLOAT_UP = 150, REACH = 9.5f, STING = 9;
static const float LOW = -20 * PI_ / 180, HIGH = 88 * PI_ / 180;                     // the angles the sling can do

enum State { WAIT, AIR, WATER, AFLOAT, GONE };
struct Bird { State st = WAIT; float x = SLING.x, y = SLING.y, vx = 0, vy = 0; int ate = 0; bool stung = false; };
enum Ev { SPLASH, EAT, BONK, STUNG, UP, AWAY, ROCK };
struct Event { Ev e; float x, y; int n; };

// one bird, for a moment. Tells what happened to it, except for fish
static int move(Bird& b, float dt) {
    if (b.st == AIR) {
        b.vy += GRAV * dt; b.x += b.vx * dt; b.y += b.vy * dt;
        if (b.x > W + 16) { b.st = GONE; return AWAY; }
        if (b.x < CLIFF && b.y > CLIFF_TOP - 5 && b.vy > 0) { b.st = GONE; b.y = CLIFF_TOP - 5; return ROCK; }
        if (b.y >= SEA && b.vy > 0) { b.st = WATER; b.vx *= .86f; b.vy *= .92f; return SPLASH; }
    } else if (b.st == WATER) {
        b.vy -= FLOAT_UP * dt; b.vx *= expf(-(b.stung ? 4.f : .75f) * dt); b.vy *= expf(-.15f * dt); if (b.stung) b.vy = std::max(b.vy, -46.f);
        b.x += b.vx * dt; b.y += b.vy * dt; int e = -1;
        if (b.y > FLOOR - 5) { b.y = FLOOR - 5; b.vy = -fabsf(b.vy) * .25f; b.vx *= .5f; e = BONK; }
        if (b.x > W - 7) { b.x = W - 7; b.vx = -fabsf(b.vx) * .4f; }
        if (b.y <= SEA + 1 && b.vy < 0) { b.y = SEA; b.vx = 0; b.st = AFLOAT; e = UP; }
        return e;
    }
    return -1;
}
static Bird shoot(float angle, float power) { Bird b; b.st = AIR; b.vx = cosf(angle) * SPEED * power; b.vy = -sinf(angle) * SPEED * power; return b; }

// a school swims to and fro together, so one good moment is a good moment for all of it
struct School { float a = 0, w = 1, p = 0; };
struct Fish { int kind = 0; float x = 0, y = 0; int school = 0; bool eaten = false; };
struct Dive { float angle = 0, power = 0; };

struct Game {
    int level = 1, birds = BIRDS, left = 0; float t = 0; std::vector<Fish> fish; std::vector<School> schools; std::vector<Pt> jelly;
    std::vector<Dive> answer;                              // how the ocean was made: these dives eat everything
    Bird b; std::vector<Bird> resting; std::vector<Event> ev; float acc = 0;

    Pt at(int i) const { const Fish& f = fish[i]; const School& s = schools[f.school]; return { f.x + s.a * sinf(s.w * t + s.p), f.y + 1.4f * sinf(t * 1.7f + i * 1.3f) }; }
    bool looksRight(int i) const { const School& s = schools[fish[i].school]; return s.a < .5f ? (i + level) & 1 : cosf(s.w * t + s.p) > 0; }
    Pt jellyAt(int i) const { return { jelly[i].x, jelly[i].y + 3 * sinf(t * 1.1f + i * 2.f) }; }

    // Every ocean is made backwards: first a few dives, then the fish are put where those went through.
    void make(int n) {
        level = n; Rng r((u64)n * 7919 + 23); birds = BIRDS; t = 0; b = Bird(); resting.clear(); ev.clear();
        for (;;) {
            fish.clear(); schools.clear(); jelly.clear(); answer.clear(); std::vector<Pt> ways; const int want = n < 3 ? 2 : n < 7 ? 3 : 4;
            for (int tries = 0; tries < 600 && (int)schools.size() < want; tries++) {
                const Dive d = { r.r(-5, 80) * PI_ / 180, r.r(.35f, 1) }; std::vector<Pt> way; Bird q = shoot(d.angle, d.power); float deep = 0; bool ok = true;
                for (int i = 0; i < 1200 && (q.st == AIR || q.st == WATER); i++) { const int e = move(q, 1 / 120.f); if (e == BONK) ok = false; if (q.st == WATER) { way.push_back({ q.x, q.y }); deep = std::max(deep, q.y); } }
                if (!ok || q.st != AFLOAT || deep < SEA + 26 || q.x > W - 16 || way.size() < 60) continue;
                const float a = n < 3 ? 0 : std::min(16.f, 3.f * (n - 2)) * r.r(.6f, 1); const int many = 2 + r.i(n < 4 ? 2 : 3), kind = r.i(5); std::vector<Fish> add;
                for (int i = 0; i < many; i++) {
                    const Pt p = way[(size_t)((.20f + .60f * i / std::max(1, many - 1)) * (way.size() - 1))]; ok &= p.y > SEA + 13 && p.x - a > CLIFF + 14 && p.x + a < W - 9;
                    for (auto* v : { &fish, &add }) for (auto& f : *v) ok &= hypotf(f.x - p.x, f.y - p.y) > 15;
                    add.push_back({ kind, p.x, p.y, (int)schools.size(), false });
                }
                if (!ok) continue;
                fish.insert(fish.end(), add.begin(), add.end()); schools.push_back({ a, r.r(.8f, 1.3f), r.r(0, TAU) }); answer.push_back(d); ways.insert(ways.end(), way.begin(), way.end());
            }
            if ((int)schools.size() < want) continue;
            const int stings = n < 4 ? 0 : std::min(4, (n - 2) / 2);
            for (int tries = 0; tries < 500 && (int)jelly.size() < stings; tries++) {
                const Pt p = { r.r(84, W - 14), r.r(SEA + 18, FLOOR - 20) }; bool ok = true; for (auto& q : ways) ok &= hypotf(p.x - q.x, p.y - q.y) > 20; for (auto& f : fish) ok &= hypotf(p.x - f.x, p.y - f.y) > 17 + schools[f.school].a; for (auto& q : jelly) ok &= hypotf(p.x - q.x, p.y - q.y) > 24; if (ok) jelly.push_back(p);
            }
            left = (int)fish.size(); return;
        }
    }
    bool ready() const { return b.st == WAIT && birds > 0 && left > 0; }
    bool busy() const { return b.st == AIR || b.st == WATER; }
    bool won() const { return left == 0 && !busy(); }
    bool lost() const { return left > 0 && birds == 0 && !busy(); }
    void launch(const Dive& d) { if (!ready()) return; b = shoot(d.angle, d.power); birds--; acc = 0; }
    void next() { if (b.st == AFLOAT) resting.push_back(b); if (b.st != WAIT) b = Bird(); }      // the next one climbs into the sling
    void tick(float dt) {
        t += dt; if (!busy()) return; const int e = move(b, dt); if (e >= 0) ev.push_back({ (Ev)e, b.x, b.y, b.ate }); if (b.st != WATER || b.stung) return;
        for (size_t i = 0; i < fish.size(); i++) if (!fish[i].eaten) { const Pt p = at((int)i); if (hypotf(p.x - b.x, p.y - b.y) < REACH) { fish[i].eaten = true; left--; b.ate++; ev.push_back({ EAT, p.x, p.y, b.ate }); } }
        for (size_t i = 0; i < jelly.size(); i++) { const Pt p = jellyAt((int)i); if (hypotf(p.x - b.x, p.y - b.y) < STING) { b.stung = true; ev.push_back({ STUNG, b.x, b.y, 0 }); return; } }
    }
    void step(float dt) { acc += dt; while (acc >= 1 / 120.f) { acc -= 1 / 120.f; tick(1 / 120.f); } }
};

// ---- for the tests: how many fish a dive would get, and a player with a steady or a less steady hand
static int worth(Game g, const Dive& d) { g.launch(d); const int had = g.left; for (int i = 0; i < 900 && g.busy(); i++) { g.tick(1 / 90.f); } return had - g.left; }
static int playWhole(Game& g, float shake, Rng& r) {           // returns how many fish are left
    while (g.birds > 0 && g.left > 0) {
        Dive best; int most = -1; for (int k = 0; k < 420; k++) { const Dive d = { r.r(0, 80) * PI_ / 180, r.r(.35f, 1) }; const int n = worth(g, d); if (n > most) { most = n; best = d; } }
        best.angle += shake * r.r(-1, 1) * 3 * PI_ / 180; best.power = clampv(best.power + shake * r.r(-1, 1) * .035f, .2f, 1.f); g.launch(best); while (g.busy()) g.tick(1 / 120.f); g.next();
    }
    return g.left;
}
}
