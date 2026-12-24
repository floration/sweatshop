#pragma once
// The acid spray: single green pixels that fly, stick to whatever they hit, sit there fizzing for a moment, then eat their
// way down through the earth and drip out of whatever they made a hole in. Rock is the one thing they can't eat: they run off it.
enum { A_FLY, A_GROUND, A_ENEMY, A_HUT };
struct Acid { float x, y, vx, vy; int on, who, wait, eat, cling, life, punch, age; signed char cx, cy; u8 seed; };   // cx, cy: the side it clings to. On an enemy or a hut vx, vy is where on it
static std::vector<Acid> g_acid; static int g_spray;   // ticks of spraying left
static const int SPRAY = 30, PER_TICK = 6;
static const int PUNCH = 7;   // pixels of earth a drop fresh out of the spray cuts through before it sticks; one less for every 8 ticks in the air
static u32 acidColor(int k) { static const u32 T0[4] = { CREAM, MINT, GREEN, TEAL }; return g_theme ? ACID_PAL[k & 3] : T0[k & 3]; }

// One spray is a sweep on the side the mouse was on when it started: from straight down, past level, to 60 degrees up
static const float ARC_UP = 60 * PI / 180; static int g_spraySide = 1;
static float sprayAngle() { float a = lerpf(PI / 2, -ARC_UP, tclamp((SPRAY - g_spray) / (SPRAY - 1.f), 0.f, 1.f)); return g_spraySide > 0 ? a : PI - a; }
// While it lasts the eyes and the head follow the sweep instead of the mouse; digging and everything else still go by the mouse
struct SprayAim { float a, x, y; SprayAim() : a(g_aim), x(g_mx), y(g_my) { if (g_spray > 0 && !g_me.dead) { g_aim = wrapAngle(sprayAngle()); g_mx = g_me.x + cosf(g_aim) * 90; g_my = g_me.y + sinf(g_aim) * 90; } } ~SprayAim() { g_aim = a; g_mx = x; g_my = y; } };
static void startSpray() { g_spray = SPRAY; g_spraySide = cosf(g_aim) >= 0 ? 1 : -1; }

static void sprayTick() {
    Mole& m = g_me; if (g_spray <= 0 || m.dead) { g_spray = 0; return; } SprayAim sweep; if (g_spray-- % 7 == 0) sfx(S_SPIT, .5f, 1.5f);
    for (int k = 0; k < PER_TICK && g_acid.size() < 1500; k++) {
        float a = g_aim, x = m.x + cosf(a) * 8, y = m.y + sinf(a) * 8; if (g_theme) { int i = g_rope.on ? 1 : k & 1; muzzle(i, x, y); g_kick[i] = tmax(g_kick[i], .45f); } else if (g_solid.get(fl(x), fl(y))) { x = m.x; y = m.y; }
        a += rnd(-.07f, .07f); float v = rnd(3.8f, 5.2f); Acid d = {}; d.x = x; d.y = y; d.vx = cosf(a) * v + m.vx * .5f; d.vy = sinf(a) * v; d.punch = PUNCH + (int)rnd(0, 4); d.on = A_FLY; d.who = -1; d.wait = 25+ (int)rnd(0, 40); d.eat = 11 + (int)rnd(0, 13); d.life = 520 + (int)rnd(0, 160); d.seed = (u8)rnd(0, 255); g_acid.push_back(d);
    }
}
static void letGo(Acid& d) { d.on = A_FLY; d.who = -1; d.punch = 0; d.vx = rnd(-.15f, .15f); d.vy = .1f; d.wait = 3 + (int)rnd(0, 8); }
static bool earth(int x, int y) { return g_solid.get(x, y) && !g_hard.get(x, y); }
static void melt(int x, int y, float r) { carveDisc((float)x, (float)y, r); burnDisc((float)x, (float)y, r + 1.2f); if (rnd() < .25f) lightDisc((float)x, (float)y, 12); if (rnd() < .12f) g_bits.push_back({ (float)x, y - 1.f, rnd(-.3f, .3f), rnd(-.8f, -.3f), 10 + (int)rnd(0, 10), acidColor(rnd() < .5f ? 0 : 2), 1 }); }

static void acidTick() {
    sprayTick(); if (g_acid.empty()) return;
    // only what is around the flying drops can be hit
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto& d : g_acid) if (d.on == A_FLY) { x0 = tmin(x0, d.x); x1 = tmax(x1, d.x); y0 = tmin(y0, d.y); y1 = tmax(y1, d.y); }
    static std::vector<int> men, huts, load, weight; men.clear(); huts.clear(); load.assign(g_en.size(), 0); weight.assign(g_huts.size(), 0);
    for (size_t i = 0; i < g_en.size(); i++) { const Enemy& e = g_en[i]; if (e.hp > 0 && !e.hut && e.x > x0 - 16 && e.x < x1 + 16 && e.y > y0 - 16 && e.y < y1 + 16) men.push_back((int)i); }
    for (size_t i = 0; i < g_huts.size(); i++) { const Hut& h = g_huts[i]; if (h.hp > 0 && h.x > x0 - 20 && h.x < x1 + 20 && h.y > y0 - 20 && h.y < y1 + 20 && !g_fog.get(fl(h.x), fl(h.y))) huts.push_back((int)i); }
    size_t n = 0; int fizz = 0;
    for (size_t i = 0; i < g_acid.size(); i++) {
        Acid d = g_acid[i]; if (--d.life <= 0 || d.eat <= 0) continue;
        if (d.on == A_FLY) {
            if (++d.age % 8 == 0 && d.punch > 0) d.punch--; d.vy = tmin(d.vy + .1f, 4.5f); int k = tmax(1, (int)ceilf(tmax(fabsf(d.vx), fabsf(d.vy)))); if (d.vx || d.vy > 1) swatShots(d.x, d.y, 3);
            for (int q = 0; q < k && d.on == A_FLY; q++) {
                float ox = d.x, oy = d.y; d.x += d.vx / k; d.y += d.vy / k;
                for (int w : men) if (dist(d.x, d.y, g_en[w].x, g_en[w].y) < EK[g_en[w].kind].hw + 2) { d.on = A_ENEMY; d.who = w; d.vx = (d.x - g_en[w].x) * .6f; d.vy = (d.y - g_en[w].y) * .8f; d.life = tmin(d.life, 120); break; }
                if (d.on == A_FLY) for (int w : huts) { const Hut& h = g_huts[w]; if (fabsf(d.x - h.x) < 7 && d.y > h.y - 7 && d.y < h.y + 5) { d.on = A_HUT; d.who = w; d.vx = d.x - h.x; d.vy = d.y - h.y; break; } }
                if (d.on != A_FLY || !g_solid.get(fl(d.x), fl(d.y))) continue;
                if (d.punch > 0 && earth(fl(d.x), fl(d.y))) { d.punch--; melt(fl(d.x), fl(d.y), 1); continue; }   // still fast: straight through
                int hx = fl(d.x), hy = fl(d.y), px = fl(ox), py = fl(oy); d.cx = (signed char)tclamp(hx - px, -1, 1); d.cy = (signed char)tclamp(hy - py, -1, 1); d.x = px + .5f; d.y = py + .5f; d.on = A_GROUND; d.cling = d.cy > 0 ? 0 : 2 + (int)rnd(0, 3);
            }
            if (d.x < 1 || d.x > WW - 2 || d.y > WH - 2) continue;
        } else if (d.on == A_ENEMY) {
            if (d.who < 0 || d.who >= (int)g_en.size() || g_en[d.who].hp <= 0) letGo(d); else { const Enemy& e = g_en[d.who]; d.x = e.x + d.vx; d.y = e.y + d.vy; load[d.who]++; fizz++; }
        } else if (d.on == A_HUT) {
            if (g_huts[d.who].hp <= 0) letGo(d); else { const Hut& h = g_huts[d.who]; d.x = h.x + d.vx; d.y = h.y + d.vy; weight[d.who]++; fizz++; }
        } else {
            int x = fl(d.x), y = fl(d.y); bool under = g_solid.get(x, y + 1);
            if (!under && !g_solid.get(x + d.cx, y + d.cy)) letGo(d);   // what it sat on is gone
            else if (--d.wait <= 0) {
                fizz++; d.wait = 5 + (d.seed & 7);
                if (under && earth(x, y + 1)) { melt(x, y + 1, 1.5f); d.y += 1; d.eat--; d.cx = 0; d.cy = 1; }
                else if (!under) { if (d.cling-- > 0 && earth(x + d.cx, y + d.cy)) { melt(x + d.cx, y + d.cy, 1.5f); d.eat--; if (d.cx && !g_solid.get(x, y + 1)) d.y += 1; } else letGo(d); }   // on a wall or a ceiling: a few bites, then it drips
                else {   // rock: it runs off to the side, eating any earth in the way
                    int s = d.seed & 1 ? 1 : -1; if (g_hard.get(x + s, y)) { d.seed ^= 1; d.life -= 25; } else { if (g_solid.get(x + s, y)) { melt(x + s, y, 1.5f); d.eat--; } d.x += s; d.life -= 6; d.cx = 0; d.cy = 1; }
                }
            }
        }
        g_acid[n++] = d;
    }
    g_acid.resize(n); if (fizz && g_tick % 16 == 0) sfx(S_SPIT, tmin(.22f, .06f + fizz * .004f), 2.8f);
    if (g_tick % 15 == 0) {
        for (size_t i = 0; i < load.size(); i++) if (load[i] && g_en[i].hp > 0) { int was = g_en[i].stun; hurtEnemy(g_en[i], load[i] * 2, 0, 0); g_en[i].stun = was; }   // it burns, but they can still run
        for (size_t i = 0; i < weight.size(); i++) if (weight[i] && g_huts[i].hp > 0) hitHut(g_huts[i].x + rnd(-6, 6), g_huts[i].y - 2, 1 + weight[i] / 8);
    }
}
static void acidRemap(const std::vector<int>& to) { for (auto& d : g_acid) if (d.on == A_ENEMY) { if (d.who < (int)to.size() && to[d.who] >= 0) d.who = to[d.who]; else letGo(d); } }

static void drawAcid(int sx, int sy) {
    for (auto& d : g_acid) {
        int x = fl(d.x) - sx, y = fl(d.y) - sy; if (x < 0 || y < 0 || x >= W || y >= H || fogged(d.x, d.y)) continue;
        if (d.on == A_FLY) { for (int i = 3; i > 0; i--) if (i < 3 || d.seed & 4) pset(fl(d.x - d.vx * i * .3f) - sx, fl(d.y - d.vy * i * .3f) - sy, acidColor(i == 1 ? 2 : 3)); pset(x, y, acidColor(d.seed & 3 ? 1 : 0)); continue; }
        int k = d.life < 60 ? 2 + (d.life / 6 & 1) : 1 + (((g_tick + d.seed * 5) / 9) & 1); if ((g_tick / 5 + d.seed) % 23 == 0) k = 0; pset(x, y, acidColor(k));
        if (d.on != A_GROUND) continue;
        if (!g_solid.get(fl(d.x), fl(d.y) + 1)) { int l = tclamp(3 - d.wait / 12, 0, 3); for (int i = 1; i <= l && !g_solid.get(fl(d.x), fl(d.y) + i); i++) pset(x, y + i, acidColor(i == l ? 1 : 2)); }   // a drip getting longer
        else if (g_solid.get(fl(d.x), fl(d.y) + 1) && (d.seed & 3) == 0) pset(x + (d.seed & 4 ? 1 : -1), y + 1, acidColor(3));   // it soaks in
    }
}
