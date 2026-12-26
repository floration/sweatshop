// hoover_play.h - the rules of Hoover!, without a window: how it slides, what it sucks up, and when the floor is clean.
#pragma once
#include "hoover_kitchen.h"

enum { HI_TURBO, HI_SPRING, HI_BAG, HI_ALL };                // what lies around and helps: keys A, S and D
enum { HE_BUMP, HE_CRUMB, HE_ITEM, HE_TURBO, HE_JUMP, HE_LAND, HE_BAG, HE_FULL, HE_EMPTY, HE_SOCK, HE_WIGGLE, HE_FREE, HE_SPLASH, HE_JAM, HE_RAIN, HE_TEN, HE_LAST, HE_WIN, HE_ORANGE };
struct HvEvent { int what; float power; };

struct HvGame {
    static constexpr float DT = 1 / 120.f, TURBO = 8, JUMP = 1.95f, FALL = 12; static const int CRUMB = 10, SOCK = 80, WIGGLES = 6;   // CRUMB, SOCK: as much work as that many cells
    enum { WAIT, PLAY, WIN };
    struct Crumb { float x, y, z, vz, r, turn; int kind; }; struct Sock { float x, y; }; struct Item { float x, y, t; int what; };

    const HvKitchen* k; Rng g; int st = WAIT; std::vector<u8> dust, ground; std::vector<Crumb> crumbs; std::vector<Sock> socks; std::vector<Item> items; std::vector<HvEvent> ev;
    float x = HvKitchen::START_X, y = HvKitchen::START_Y, z = 0, yaw = PI_, vx = 0, vy = 0, vz = 0, turn = 0, clock = 0, spun = 0;
    float ox = 3.9f, oy = 3.2f, ovx = 0, ovy = 0, oturn = 0;   // an orange. It has nothing to do with the job
    int total = 1, left = 1, have[HI_ALL] = { 1, 1, 0 }, wiggle = 0, lastSide = 0, rains = 0, tens = 0; float bag = 0, room = 1, turbo = 0, nextItem = 12, near_ = 0, pace = 0; bool gas = false, back = false, wet = false, last = false, full = false; int steer = 0;   // steer: 1 is left
    V2 rest = { 0, 0 };                                      // the nearest dirt, for the end

    // This is the shareware version, so there is one level, and it is always the same one: the same dirt, crumbs, socks and items. Also
    // what turns up later comes at the same time in the same place, whatever one does; every one of those things has dice of its own
    static const int LEVEL = 5; int drops = 0;               // LEVEL: another number is another layout. drops: how many items have turned up
    explicit HvGame(const HvKitchen* K) : k(K), g(LEVEL) {
        const int n = HGX * HGY; dust.assign(n, 0); ground = k->ground; total = 0; const float a = g.r(0, 90), b = g.r(0, 90);
        for (int i = 0; i < n; i++) if (k->reach[i]) { const V2 p = k->mid(i); const float t = std::max(fabsf(p.x - k->TX) - k->THX, fabsf(p.y - k->TY) - k->THY); dust[i] = (u8)clampv(120 + 170 * pfbm(p.x * 1.7f + a, p.y * 1.7f + b, 4096, 4096, 71, 4) + (t < 0 ? 45 : 0), 110.f, 255.f); total++; }
        room = total * .44f; for (int i = 0; i < 26; i++) { V2 c = any(.0f, g); const int kind = g.i(4), m = 4 + g.i(9); for (int j = 0; j < m; j++) { const float w = g.r(0, TAU), r = .30f * g.f(); crumb(c.x + r * cosf(w), c.y + r * sinf(w), 0, kind, g); } }
        for (int i = 0; i < 40; i++) { const float px = k->TX + g.r(-1.0f, 1.0f), py = k->TY + g.r(-.7f, .7f); crumb(px, py, 0, 0, g); }
        for (int i = 0; i < 3; i++) { const V2 p = any(.12f, g); socks.push_back({ p.x, p.y }); total += SOCK; } left = total; for (int i = 0; i < 3; i++) item(i);
    }
    V2 any(float free, Rng& g) const { for (int i = 0; i < 4000; i++) { const int c = g.i(HGX * HGY); if (!k->open[c]) continue; const V2 p = k->mid(c); if (hypotf(p.x - k->START_X, p.y - k->START_Y) > .7f && (free <= 0 || k->gap(p.x, p.y) > HBODY + free)) return p; } return { 3.9f, 3.4f }; }
    void crumb(float a, float b, float h, int kind, Rng& g) { if (a < 0 || b < 0 || a >= HROOM_X || b >= HROOM_Y || !k->reach[k->cell(a, b)] || k->gap(a, b) < .02f) return; static const float R[] = { .008f, .0085f, .012f, .011f }; crumbs.push_back({ a, b, h, 0, R[kind] * g.r(.7f, 1.35f), g.r(0, TAU), kind }); total += CRUMB; left += CRUMB; }
    void item(int what) { Rng g(LEVEL * 1000 + 500 + drops++); const V2 p = any(.10f, g); items.push_back({ p.x, p.y, g.r(0, 5), what }); }
    void tell(int e, float p = 1) { if (ev.size() < 64 || e == HE_WIN) ev.push_back({ e, p }); }
    void start() { st = PLAY; }
    // 1000 is clean, and nothing less than everything is 1000
    int permille() const { return left <= 0 ? 1000 : std::min(999, (int)((total - left) * 1000.0 / total)); }
    float suck() const { return wiggle ? 0 : (turbo > 0 ? 3.f : 1.f) * mixf(1, .28f, smooth(.80f, 1, bag)); }
    void took(int n) { left -= n; bag = std::min(1.f, bag + n / room); if (bag >= 1 && !full) { full = true; tell(HE_FULL); } }

    void use(int what) {
        if (st != PLAY || have[what] < 1) return; if (what == HI_SPRING && z > 0) return; if (what == HI_BAG && bag < .05f) return; have[what]--;
        if (what == HI_TURBO) { turbo = TURBO; tell(HE_TURBO); } else if (what == HI_SPRING) { vz = JUMP; z = .001f; tell(HE_JUMP); if (wiggle) free_(); } else { bag = 0; full = false; tell(HE_BAG); }
    }
    void free_() { wiggle = 0; took(SOCK); tell(HE_FREE); }
    void clean() {
        const float R = turbo > 0 ? .33f : HREACH, s = suck() * DT; if (s <= 0 || z > .05f) return; const int c = (int)(R / HCELL) + 1, cx = (int)(x / HCELL), cy = (int)(y / HCELL); static const float RATE[] = { 2600, 1050, 2000, 330 };
        for (int j = std::max(0, cy - c); j <= std::min(HGY - 1, cy + c); j++) for (int i = std::max(0, cx - c); i <= std::min(HGX - 1, cx + c); i++) {
            const int q = j * HGX + i; if (!dust[q]) continue; const float dx = (i + .5f) * HCELL - x, dy = (j + .5f) * HCELL - y; if (dx * dx + dy * dy > R * R) continue; const int kind = ground[q]; if (kind == HF_JAM && !((i + j + (int)(clock * 60)) & 3)) tell(HE_JAM);
            const float take = RATE[kind] * s; int d = (int)take + ((hash2(q, (int)(clock * 120), 3) & 255) < (take - (int)take) * 256); if (dust[q] > d) { dust[q] = (u8)(dust[q] - d); continue; }
            dust[q] = 0; if (kind == HF_WET || kind == HF_JAM) { if (kind == HF_WET) tell(HE_SPLASH); ground[q] = HF_TILE; } took(1);
        }
        for (size_t i = 0; i < crumbs.size();) { const Crumb& q = crumbs[i]; if (q.z < .05f && hypotf(q.x - x, q.y - y) < R - .005f) { tell(HE_CRUMB, q.r * 80); took(CRUMB); crumbs[i] = crumbs.back(); crumbs.pop_back(); } else i++; }
        for (size_t i = 0; i < socks.size() && !wiggle; i++) if (hypotf(socks[i].x - x, socks[i].y - y) < .20f) { socks.erase(socks.begin() + i); wiggle = WIGGLES; lastSide = 0; tell(HE_SOCK); }
    }
    void move() {
        const int here = ground[k->cell(x, y)]; const bool air = z > .02f; if (here == HF_WET && !wet && !air) tell(HE_SPLASH, 2); wet = here == HF_WET;
        if (steer && steer != lastSide && wiggle) { if (lastSide) { wiggle--; tell(HE_WIGGLE); if (!wiggle) free_(); } lastSide = steer; }
        turn += (steer * 2.7f - turn) * std::min(1.f, 9 * DT); yaw += turn * DT; const float c = cosf(yaw), s = sinf(yaw); float a = vx * c + vy * s, b = vy * c - vx * s;   // a: ahead, b: sideways
        const float push = (gas ? 3.1f : 0) - (back ? 2.3f : 0), k1 = air ? .1f : wet ? .35f : here == HF_RUG ? 2.5f : here == HF_JAM ? 3.4f : 1.55f, k2 = air ? .1f : wet ? .35f : here == HF_RUG ? 6.f : 3.4f;
        if (!air) a += push * (turbo > 0 ? 1.55f : 1) * (wiggle ? .45f : 1) * (wet ? .55f : 1) * DT; a -= a * k1 * DT; b -= b * k2 * DT; vx = a * c - b * s; vy = a * s + b * c; x += vx * DT; y += vy * DT; pace = a;
        if (z > 0) { vz -= FALL * DT; z += vz * DT; if (z <= 0) { z = vz = 0; tell(HE_LAND); } }
        auto hit = [&](float d, V2 n) { if (d >= HBODY) return; x += n.x * (HBODY - d); y += n.y * (HBODY - d); const float v = vx * n.x + vy * n.y; if (v >= 0) return; vx -= 1.5f * v * n.x; vy -= 1.5f * v * n.y; if (v < -.25f) tell(HE_BUMP, sat(-v / 2)); };
        for (int i = 0; i < 2; i++) { hit(x, { 1, 0 }); hit(HROOM_X - x, { -1, 0 }); hit(y, { 0, 1 }); hit(HROOM_Y - y, { 0, -1 }); for (auto& q : k->obs) if (z < q.top) { V2 n; const float d = hvObDist(q, x, y, n); hit(d, n); } }
    }
    void orange() {
        const float r = .038f, dx = ox - x, dy = oy - y, l = std::max(1e-4f, hypotf(dx, dy)); if (l < HBODY + r && z < .06f) { const V2 n = { dx / l, dy / l }; ox = x + n.x * (HBODY + r); oy = y + n.y * (HBODY + r); const float v = (vx - ovx) * n.x + (vy - ovy) * n.y; if (v > 0) { ovx += 1.7f * v * n.x; ovy += 1.7f * v * n.y; if (v > .3f) tell(HE_ORANGE, sat(v)); } }
        ovx -= ovx * .55f * DT; ovy -= ovy * .55f * DT; ox += ovx * DT; oy += ovy * DT; oturn += hypotf(ovx, ovy) * DT * 20;
        auto hit = [&](float d, V2 n) { if (d >= r) return; ox += n.x * (r - d); oy += n.y * (r - d); const float v = ovx * n.x + ovy * n.y; if (v < 0) { ovx -= 1.6f * v * n.x; ovy -= 1.6f * v * n.y; } }; hit(ox, { 1, 0 }); hit(HROOM_X - ox, { -1, 0 }); hit(oy, { 0, 1 }); hit(HROOM_Y - oy, { 0, -1 }); for (auto& q : k->obs) { V2 n; const float d = hvObDist(q, ox, oy, n); hit(d, n); }
    }
    void around() {                                          // the slower things
        for (size_t i = 0; i < items.size();) { items[i].t += DT; if (hypotf(items[i].x - x, items[i].y - y) < .21f && have[items[i].what] < 9) { have[items[i].what]++; tell(HE_ITEM, (float)items[i].what); items.erase(items.begin() + i); } else i++; }
        nextItem -= DT; if (nextItem <= 0) { nextItem = 22; if (items.size() < 4) item(drops % HI_ALL); else drops++; }
        if (bag > .02f && hypotf(x - k->CAN_X, y - k->CAN_Y) < k->CAN_R + HBODY + .05f) { bag = 0; full = false; tell(HE_EMPTY); }
        for (auto& c : crumbs) if (c.z > 0) { c.vz -= 7 * DT; c.z += c.vz * DT; if (c.z <= 0) { c.z = 0; c.vz = 0; } }
        // Somebody is eating at the table. There is nobody at the table
        static const float WHEN[] = { 45, 100, 160 }; if (rains < 3 && clock > WHEN[rains] && permille() < 880) { rains++; tell(HE_RAIN, (float)rains); Rng g(LEVEL * 1000 + 900 + rains); const float a = k->TX + g.r(-.9f, .9f), b = k->TY + (g.i(2) ? .55f : -.55f); for (int i = 0; i < 16; i++) crumb(a + g.r(-.22f, .22f), b + g.r(-.16f, .16f), k->TOP + g.r(0, .5f), 0, g); }
        const int p = permille(); if (p / 100 > tens) { tens = p / 100; if (p < 1000) tell(HE_TEN, (float)tens); }
        near_ -= DT; if (p >= 960 && near_ <= 0) { near_ = .2f; if (!last) { last = true; tell(HE_LAST); } seek(); }
    }
    void seek() { float best = 1e9f; auto look = [&](float a, float b) { const float d = hypotf(a - x, b - y); if (d < best) { best = d; rest = { a, b }; } }; for (int i = 0; i < HGX * HGY; i++) if (dust[i]) { const V2 p = k->mid(i); look(p.x, p.y); } for (auto& c : crumbs) look(c.x, c.y); for (auto& s : socks) look(s.x, s.y); }
    void step(float dt) {
        if (st != PLAY) return; spun += dt;
        while (spun >= DT && st == PLAY) { spun -= DT; clock += DT; turbo = std::max(0.f, turbo - DT); move(); clean(); orange(); around(); if (left <= 0) { st = WIN; vx = vy = 0; tell(HE_WIN); } }
    }
    static bool letters(float X, float Y) {                  // what the mat at the door says
        static const char* const L[] = { "###.###..###.#.#.###.#.#", "#...#.#..#.#.#.#.#.#.#.#", "#.#.#.#..###.###.###.###", "#.#.#.#..#.#.###.#.#..#.", "###.###..#.#.#.#.#.#..#." }; const int i = (int)floorf((5.38f - X) / .028f), j = (int)floorf((Y - .24f) / .02f); return i >= 0 && i < 24 && j >= 0 && j < 5 && L[j][i] == '#';
    }
};
// A patient one for the tests: always to the nearest dirt, on the shortest way
struct HvBot {
    std::vector<int> from; std::vector<int> way; float think = 0, stuck = 0; int side = 1;
    void drive(HvGame& b, float dt) {
        const HvKitchen& K = *b.k; think -= dt; b.gas = b.back = false; b.steer = 0; if (b.wiggle) { stuck += dt; if (stuck > .09f) { stuck = 0; side = -side; } b.steer = side; return; } if (b.have[HI_TURBO]) b.use(HI_TURBO); if (b.bag > .85f && b.have[HI_BAG]) b.use(HI_BAG);
        if (think <= 0 || way.empty()) {
            think = .25f; const int n = HGX * HGY; from.assign(n, -1); std::vector<int> q; int s = K.cell(b.x, b.y); if (!K.open[s]) { float best = 9; for (int i = 0; i < n; i++) if (K.open[i]) { const V2 p = K.mid(i); const float d = hypotf(p.x - b.x, p.y - b.y); if (d < best) { best = d; s = i; } } }
            // where it wants to be: first in the middle of the dirt, and when there is no such place left, wherever it can reach some
            const bool home = b.bag > .97f; std::vector<u8> want(n, 0); auto mark = [&](float x, float y, float r) { const int m = (int)(r / HCELL) + 1, u = (int)(x / HCELL), v = (int)(y / HCELL); for (int j = std::max(0, v - m); j <= std::min(HGY - 1, v + m); j++) for (int i = std::max(0, u - m); i <= std::min(HGX - 1, u + m); i++) if (hypotf((i + .5f) * HCELL - x, (j + .5f) * HCELL - y) <= r) want[j * HGX + i] = 1; };
            if (home) mark(K.CAN_X, K.CAN_Y, K.CAN_R + HBODY + .04f); else { bool any_ = false; for (int i = 0; i < n; i++) if (b.dust[i] && K.open[i]) want[i] = 1, any_ = true; if (!any_) for (int i = 0; i < n; i++) if (b.dust[i]) { const V2 p = K.mid(i); mark(p.x, p.y, HREACH - .029f); } for (auto& r : b.crumbs) mark(r.x, r.y, .2f); for (auto& r : b.socks) mark(r.x, r.y, .18f); }
            auto good = [&](int c) { return want[c] != 0; }; q.push_back(s); from[s] = s; int hit = -1; for (size_t i = 0; i < q.size() && hit < 0; i++) { const int c = q[i]; if (good(c)) { hit = c; break; } for (int d : { 1, -1, HGX, -HGX, HGX + 1, HGX - 1, 1 - HGX, -1 - HGX }) { const int e = c + d; if (e < 0 || e >= n || from[e] >= 0 || !K.open[e] || abs(e % HGX - c % HGX) > 1) continue; from[e] = c; q.push_back(e); } }
            way.clear(); if (hit >= 0) for (int c = hit; ; c = from[c]) { way.push_back(c); if (c == from[c]) break; }
        }
        if (way.empty()) return; const V2 to = K.mid(way[way.size() > 7 ? way.size() - 7 : 0]); float a = atan2f(to.y - b.y, to.x - b.x) - b.yaw; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; b.steer = a > .12f ? 1 : a < -.12f ? -1 : 0; b.gas = fabsf(a) < .7f && b.pace < 1.5f; b.back = fabsf(a) > 1.2f && b.pace > .25f;
    }
};
