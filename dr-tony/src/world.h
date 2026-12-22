#pragma once
// The simulation: tiles, Dr. Tony, critters, bosses. All integers (1 pixel = 256), no globals, so a solver can copy a World and play it.
enum Tile : u8 { T_AIR, T_GROUND, T_PLAT, T_BRICK, T_BAG, T_USED, T_HARD, T_CRACK, T_SPIKE, T_BEATA, T_BEATB, T_FLIPA, T_FLIPB, T_VAC0, T_VAC1, T_VAC2, T_VAC3, T_JELLY, T_CONVL, T_CONVR, T_ICE, T_LOLLI, T_VINE,
    T_WATER, T_WTOP, T_LAVA, T_LTOP, T_SYRUP, T_S45U, T_S45D, T_S22U0, T_S22U1, T_S22D0, T_S22D1, T_WIND, T_BAGF, T_BAGB, T_BAGM, T_BAGT, T_N };
enum EType : u8 { E_NONE, E_BLORB, E_BOING, E_SHELLY, E_PUFF, E_PRICK, E_KABOO, E_FLUT, E_FISH, E_SPIT, E_DOZER, E_STAMP, E_POPPER, E_GUM, E_JELLYF, E_PLATH, E_PLATV, E_PLATC, E_PLATF, E_GURNEY,
    E_TONIC, E_STICKER, E_BELL, E_GOAL, E_PIP, E_NEST, E_SWITCH, E_BUBBLE, E_SHOT, E_BOSS, E_N };
enum { ST_GRUMPY, ST_CURED, ST_HELD, ST_THROWN, ST_SLIDE };
enum { B_L = 1, B_R = 2, B_U = 4, B_D = 8, B_JUMP = 16, B_RUN = 32, B_TWIRL = 64 };
enum Snd { SN_JUMP, SN_TWIRL, SN_BOP, SN_CURE, SN_LOLLI, SN_BREAK, SN_BUMP, SN_KICK, SN_BOING, SN_HURT, SN_DIE, SN_TONIC, SN_STICKER, SN_BELL, SN_GOAL, SN_BOOM, SN_BUBBLE, SN_FIZZ, SN_SPLASH, SN_STAMP, SN_POP, SN_SWITCH, SN_PIP, SN_FLIP, SN_BOSSHIT, SN_MOVE, SN_OK, SN_WAKE, SN_CANNON, SN_SKID, SN_SECRET, SN_N };
enum { FX_DUST, FX_STARS, FX_BREAK, FX_SPLASH, FX_BOOM, FX_SPARK, FX_HEART, FX_BUBBLE, FX_ZZZ };
struct Fx { virtual void sound(int s) = 0; virtual void part(int k, int x, int y) = 0; virtual ~Fx() {} };

static const int EW[E_N] = { 0, 14, 14, 14, 14, 14, 14, 14, 14, 14, 20, 30, 16, 12, 14, 48, 48, 40, 32, 48, 14, 14, 14, 16, 12, 24, 28, 12, 10, 36 };
static const int EH[E_N] = { 0, 13, 13, 13, 14, 13, 14, 12, 11, 14, 14, 30, 16, 12, 16, 10, 10, 10, 10, 14, 15, 14, 20, 112, 12, 20, 18, 12, 10, 34 };
struct Ent { int x, y; int vx, vy; int hx, hy; int t; s16 a, b; u8 type, state; s8 dir; bool awake, dead, ground; };
struct Grid { int w, h; std::vector<u8> t; };
struct Player { int x, y, vx, vy, meter, inv, fuel, deadT, coyote, jbuf, anim, puffT, chain, spinT, shotT; s16 hold, ride; s8 dir; u8 health, tonic, prev; bool ground, twirl, crouch, swim, climb, slide, slope, fizzOn, skid; };

struct World {
    std::shared_ptr<Grid> g; std::vector<Ent> e; Player p; int frame = 0, camx = 0, camy = 0, lollis = 0, winT = 0, theme = 0, beat = 96, autoScroll = 0, startX = 0, startY = 0, bossHp = 0, goalScore = 0; u8 stickers = 0, vac = 0; bool flip = false, secret = false, check = false, switched = false; int checkX = 0, checkY = 0; Fx* fx = 0;
    Rng rng{ 7 };
    u8 at(int x, int y) const { if (x < 0 || x >= g->w) return T_HARD; if (y < 0 || y >= g->h) return T_AIR; return g->t[y * g->w + x]; }
    void set(int x, int y, u8 v) { if (x < 0 || y < 0 || x >= g->w || y >= g->h) return; if (g.use_count() > 1) g = std::make_shared<Grid>(*g); g->t[y * g->w + x] = v; }
    void snd(int s) { if (fx) fx->sound(s); }
    void part(int k, int x, int y) { if (fx) fx->part(k, x, y); }
    bool beatA() const { return (frame / beat & 1) == 0; }
};
static bool isBag(u8 t) { return t == T_BAG || (t >= T_BAGF && t <= T_BAGT); }
static bool isSlope(u8 t) { return t >= T_S45U && t <= T_S22D1; }
static bool isWater(u8 t) { return t == T_WATER || t == T_WTOP; }
static bool isLava(u8 t) { return t == T_LAVA || t == T_LTOP; }
static bool solidT(const World& w, u8 t) {
    switch (t) { case T_GROUND: case T_BRICK: case T_BAG: case T_BAGF: case T_BAGB: case T_BAGM: case T_BAGT: case T_USED: case T_HARD: case T_CRACK: case T_SPIKE: case T_JELLY: case T_CONVL: case T_CONVR: case T_ICE: case T_SYRUP: return true;
    case T_BEATA: return w.beatA(); case T_BEATB: return !w.beatA(); case T_FLIPA: return !w.flip; case T_FLIPB: return w.flip; case T_VAC0: case T_VAC1: case T_VAC2: case T_VAC3: return w.vac >> (t - T_VAC0) & 1; } return false;
}
static int slopeOff(u8 t, int fx) { switch (t) { case T_S45U: return 15 - fx; case T_S45D: return fx; case T_S22U0: return 15 - fx / 2; case T_S22U1: return 7 - fx / 2; case T_S22D0: return fx / 2; case T_S22D1: return 8 + fx / 2; } return 0; }

struct Hit { bool l = false, r = false, up = false, dn = false, slope = false; int ftx = -1, fty = -1, utx = -1, uty = -1; };
static Hit moveBox(const World& w, int& x, int& y, int& vx, int& vy, int bw, int bh, bool wasGround, bool drop, bool mint) {
    Hit h; int cx = (x >> 8) + bw / 2, feet = (y >> 8) + bh; bool onS = isSlope(w.at(cx >> 4, (feet - 1) >> 4)) || (wasGround && isSlope(w.at(cx >> 4, feet >> 4)));
    x += vx; int top = (y >> 8) >> 4, bot = ((y + bh * 256 - 1 >> 8) - (onS ? 9 : 0)) >> 4;
    if (vx > 0) { int tx = ((x >> 8) + bw - 1) >> 4; for (int r = top; r <= bot; r++) if (solidT(w, w.at(tx, r))) { x = (tx * 16 - bw) * 256; vx = 0; h.r = true; h.utx = tx; h.uty = r; break; } }
    else if (vx < 0) { int tx = (x >> 8) >> 4; for (int r = top; r <= bot; r++) if (solidT(w, w.at(tx, r))) { x = (tx * 16 + 16) * 256; vx = 0; h.l = true; h.utx = tx; h.uty = r; break; } }
    int prevFeet = y + bh * 256; y += vy; cx = (x >> 8) + bw / 2;
    if (vy < 0) {
        int ty = (y >> 8) >> 4, l = (x >> 8) + 1, r = (x >> 8) + bw - 2; bool cl = solidT(w, w.at(l >> 4, ty)), cr = solidT(w, w.at(r >> 4, ty)), cc = solidT(w, w.at(cx >> 4, ty));
        if (cl && !cc && !cr && 16 - (l & 15) <= 5) { x = ((l >> 4) * 16 + 16) * 256; cl = false; } if (cr && !cc && !cl && (r & 15) <= 4) { x = ((r >> 4) * 16 - bw) * 256; cr = false; }
        if (cl || cr || cc) { y = (ty * 16 + 16) * 256; vy = 0; h.up = true; h.utx = (cc ? cx : cl ? l : r) >> 4; h.uty = ty; }
    } else {
        int f = y + bh * 256; bool found = false;
        for (int k = -1; k <= 1 && !found; k++) {
            int ty = ((f - 1) >> 12) + k, tx = cx >> 4; u8 t = w.at(tx, ty); if (!isSlope(t)) continue; int surf = (ty * 16 + slopeOff(t, cx & 15)) * 256;
            if ((f >= surf && prevFeet <= surf + 14 * 256) || (wasGround && f < surf && surf - f <= 7 * 256)) { y = surf - bh * 256; vy = 0; h.dn = h.slope = true; h.ftx = tx; h.fty = ty; found = true; }
            else if (k <= 0 && f < surf) found = true;
        }
        if (!found) {
            int ty = (f - 1) >> 12, best = 99; int px[3] = { cx, (x >> 8) + 1, (x >> 8) + bw - 2 };
            for (int i = 0; i < 3; i++) { u8 t = w.at(px[i] >> 4, ty); bool one = t == T_PLAT || (mint && (t == T_WTOP || t == T_LTOP)); if (solidT(w, t) || (one && !drop && prevFeet <= ty * 4096)) { if (h.dn && t != T_SPIKE) continue; if (h.dn && best == 0) continue; best = i; y = (ty * 16 - bh) * 256; h.dn = true; h.ftx = px[i] >> 4; h.fty = ty; if (i == 0) break; } }
            if (h.dn) vy = 0;
        }
    }
    return h;
}
static bool overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) { return ax < bx + bw * 256 && bx < ax + aw * 256 && ay < by + bh * 256 && by < ay + ah * 256; }
static int plH(const Player& p) { return p.health > 1 && !p.crouch ? 25 : 15; }
static const int PW = 12;
static bool isCritter(int t) { return t >= E_BLORB && t <= E_DOZER; }
static bool spiky(const Ent& e) { return e.type == E_PRICK || e.type == E_SPIT || e.type == E_JELLYF || e.type == E_FISH; }
static bool carryable(const Ent& e) { return e.state == ST_CURED && (e.type == E_BLORB || e.type == E_BOING || e.type == E_SHELLY || e.type == E_PUFF || e.type == E_KABOO || e.type == E_PIP); }
static Ent mkEnt(int type, int x, int y, int a = 0, int b = 0) { Ent e = {}; e.type = (u8)type; e.x = e.hx = x * 256; e.y = e.hy = y * 256; e.a = (s16)a; e.b = (s16)b; e.dir = -1; if (type == E_PIP) e.state = ST_CURED; return e; }

static void hurt(World& w, bool kill = false) {
    Player& p = w.p; if (p.deadT || w.winT) return; if (!kill && p.inv > 0) return;
    if (kill || p.health <= 1) { p.deadT = 1; p.vx = 0; p.vy = -1300; p.hold = -1; w.snd(SN_DIE); return; }
    if (p.tonic) p.tonic = 0; else { p.health = 1; if (!p.crouch) p.y += 10 * 256; } p.inv = 110; w.snd(SN_HURT);
}
static void popEnt(World& w, Ent& e, int lollis) { if (e.dead) return; e.dead = true; w.lollis += lollis; w.part(FX_STARS, (e.x >> 8) + EW[e.type] / 2, (e.y >> 8) + EH[e.type] / 2); w.snd(SN_CURE); }
static void breakTile(World& w, int tx, int ty) { w.set(tx, ty, T_AIR); w.part(FX_BREAK, tx * 16 + 8, ty * 16 + 8); w.snd(SN_BREAK); }
static void openBag(World& w, int tx, int ty) {
    u8 t = w.at(tx, ty); w.set(tx, ty, T_USED); if (t == T_BAG) { w.lollis++; w.part(FX_SPARK, tx * 16 + 8, ty * 16 - 6); w.snd(SN_LOLLI); return; }
    int k = t == T_BAGF ? 1 : t == T_BAGB ? 2 : t == T_BAGM ? 3 : 0; if (w.p.health < 2) k = 0; Ent e = mkEnt(E_TONIC, tx * 16 + 1, ty * 16 - 15, k); e.vy = -500; e.awake = true; w.e.push_back(e); w.snd(SN_POP);
}
static void boom(World& w, int cx, int cy) {
    w.snd(SN_BOOM); w.part(FX_BOOM, cx, cy); const int R = 44;
    for (int ty = (cy - R) >> 4; ty <= (cy + R) >> 4; ty++) for (int tx = (cx - R) >> 4; tx <= (cx + R) >> 4; tx++) { u8 t = w.at(tx, ty); if (t == T_CRACK || t == T_BRICK) { breakTile(w, tx, ty); } }
    for (auto& e : w.e) if (!e.dead && isCritter(e.type) && abs((e.x >> 8) + 7 - cx) < R && abs((e.y >> 8) + 7 - cy) < R) popEnt(w, e, 1);
    if (abs((w.p.x >> 8) + 6 - cx) < R - 14 && abs((w.p.y >> 8) + 10 - cy) < R - 10) hurt(w);
}
// a thrown or sliding critter bumps into the others
static void bowl(World& w, size_t self) {
    Ent& a = w.e[self]; for (size_t i = 0; i < w.e.size(); i++) { Ent& b = w.e[i]; if (i == self || b.dead || !b.awake) continue;
        if (b.type == E_BOSS) { if (b.state == 0 && b.t >= 0 && overlap(a.x, a.y, EW[a.type], EH[a.type], b.x, b.y, EW[E_BOSS], EH[E_BOSS])) { b.b--; b.state = 9; b.t = 0; popEnt(w, a, 1); w.snd(SN_BOSSHIT); return; } continue; }
        if (!isCritter(b.type) || b.state != ST_GRUMPY) continue; if (overlap(a.x, a.y, EW[a.type], EH[a.type], b.x, b.y, EW[b.type], EH[b.type])) { popEnt(w, b, 1); if (a.type != E_SHELLY && a.type != E_KABOO && a.type != E_PIP) { popEnt(w, a, 0); return; } } }
}
static bool ledgeAhead(const World& w, const Ent& e) { int fx = (e.x >> 8) + (e.dir > 0 ? EW[e.type] : -1), fy = (e.y >> 8) + EH[e.type] + 4; for (int k = 0; k < 2; k++) { u8 t = w.at(fx >> 4, (fy >> 4) + k); if (solidT(w, t) || t == T_PLAT || isSlope(t)) return false; } return true; }
#include "boss.h"

static void stepEnt(World& w, size_t i) {
    Ent& e = w.e[i]; Player& p = w.p; int pcx = (p.x >> 8) + PW / 2, pcy = (p.y >> 8) + plH(p) / 2, ew = EW[e.type], eh = EH[e.type], ecx = (e.x >> 8) + ew / 2, ecy = (e.y >> 8) + eh / 2;
    if (!e.awake) { if (abs(ecx - pcx) < 232 + (e.type >= E_PLATH && e.type <= E_PLATC ? 60 : 0) && abs(ecy - pcy) < 220) { e.awake = true; if (isCritter(e.type)) e.dir = pcx < ecx ? -1 : 1; } else return; }
    e.t++;
    auto walk = [&](int sp, int grav, bool turnLedge) {
        if (turnLedge && e.ground && ledgeAhead(w, e)) e.dir = -e.dir; e.vx = sp * e.dir; e.vy = tmin(e.vy + grav, 1024); Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, e.ground, false, false); e.ground = h.dn; if (h.l) e.dir = 1; if (h.r) e.dir = -1; return h; };
    if (e.state == ST_HELD && e.type != E_BOSS) return;
    if (isCritter(e.type) || e.type == E_PIP) {
        if ((e.y >> 8) > w.g->h * 16 + 8) { if (e.type == E_PIP) { e.x = e.hx; e.y = e.hy; e.vx = e.vy = 0; e.state = ST_CURED; } else e.dead = true; return; }
        u8 mid = w.at(ecx >> 4, ecy >> 4); if (isLava(mid) && e.type != E_SPIT) { if (e.type == E_PIP) { e.x = e.hx; e.y = e.hy; e.vx = e.vy = 0; } else popEnt(w, e, 0); return; }
        if (e.state == ST_SLIDE) {
            e.vx = 900 * e.dir; e.vy = tmin(e.vy + 96, 1024); int s = e.vx; Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, e.ground, false, false); e.ground = h.dn; if (h.l || h.r) { u8 t = w.at(h.utx, h.uty); if (t == T_BRICK) { breakTile(w, h.utx, h.uty); e.vx = s; if (w.at(h.utx, h.uty - 1) == T_BRICK) breakTile(w, h.utx, h.uty - 1); } else { e.dir = h.l ? 1 : -1; if (isBag(t)) openBag(w, h.utx, h.uty); else if (abs(ecx - pcx) < 200) w.snd(SN_BUMP); } } bowl(w, i); return; }
        if (e.state == ST_CURED || e.state == ST_THROWN) {
            if (e.type == E_KABOO && ++e.a > 150) { e.dead = true; boom(w, ecx, ecy); return; }
            if (e.type == E_FLUT || e.type == E_FISH || e.type == E_SPIT || e.type == E_PRICK || e.type == E_DOZER) { popEnt(w, e, 1); return; }
            bool wat = isWater(mid); e.vy = tmin(e.vy + (e.type == E_PUFF ? 10 : wat ? 20 : 64), e.type == E_PUFF ? 90 : wat ? 200 : 1024); Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, e.ground, false, false);
            if (h.dn) { if (e.type != E_BOING && e.state == ST_THROWN && !e.ground) e.vy = -200; e.vx = e.vx * 3 / 4; if (abs(e.vx) < 30) { e.vx = 0; if (e.state == ST_THROWN) e.state = ST_CURED; } } if (h.l || h.r) e.vx = -e.vx / 2; e.ground = h.dn;
            if (w.at(h.ftx, h.fty) == T_CONVL && h.dn) e.x -= 256; if (w.at(h.ftx, h.fty) == T_CONVR && h.dn) e.x += 256;
            if (e.state == ST_THROWN) { if (h.up && isBag(w.at(h.utx, h.uty))) openBag(w, h.utx, h.uty); if (h.up && w.at(h.utx, h.uty) == T_BRICK) breakTile(w, h.utx, h.uty); bowl(w, i); }
            return; }
        switch (e.type) {
        case E_BLORB: walk(110, 64, false); break;
        case E_BOING: { if (e.ground) { e.vx = 0; if (e.t % 60 == 0) { e.dir = pcx < ecx ? -1 : 1; e.vy = -900; e.ground = false; } } int s = e.ground ? 0 : 200 * e.dir; e.vx = s; e.vy = tmin(e.vy + 60, 1024); Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, e.ground, false, false); e.ground = h.dn; } break;
        case E_SHELLY: walk(90, 64, true); break;
        case E_PRICK: walk(120, 64, true); break;
        case E_KABOO: walk(140, 64, true); break;
        case E_PUFF: e.y = e.hy + (int)(sinf(e.t * .035f) * 22 * 256); if (e.a) e.x = e.hx + (int)(sinf(e.t * .02f) * e.a * 256); break;
        case E_FLUT: e.x += 150 * e.dir; e.y = e.hy + (int)(sinf(e.t * .06f) * 18 * 256); if (abs(e.x - e.hx) > 90 * 256) e.dir = e.x > e.hx ? -1 : 1; break;
        case E_FISH: e.x += 170 * e.dir; e.y = e.hy + (int)(sinf(e.t * .05f) * 6 * 256); if (abs(e.x - e.hx) > 70 * 256 || solidT(w, w.at(((e.x >> 8) + (e.dir > 0 ? ew : 0)) >> 4, ecy >> 4))) e.dir = e.x > e.hx ? -1 : 1; break;
        case E_SPIT: { int c = e.t % 130; if (c < 60) { e.y = e.hy; e.vy = -1500; if (c == 59) w.snd(SN_SPLASH); } else { e.y += e.vy; e.vy += 44; if (e.y > e.hy) e.y = e.hy; } } break;
        case E_DOZER: if (!e.a) { if (e.t % 50 == 0) w.part(FX_ZZZ, ecx, e.y >> 8); if (abs(ecx - pcx) < 100 && abs(ecy - pcy) < 56 && abs(p.vx) > 400) { e.a = 1; e.b = 40; w.snd(SN_WAKE); } e.vy = tmin(e.vy + 64, 1024); e.vx = 0; Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, e.ground, false, false); e.ground = h.dn; }
            else if (e.b > 0) { e.b--; if (e.b == 0) e.dir = pcx < ecx ? -1 : 1; } else { walk(500, 64, true); if (++e.a > 200) { e.a = 0; } } break;
        }
    } else switch (e.type) {
        case E_STAMP: { int c = e.b; if (c == 0) { if (abs(ecx - pcx) < 40 && pcy > (e.y >> 8)) { e.b = 1; e.a = 0; } } else if (c == 1) { if (++e.a > 14) { e.b = 2; e.vy = 200; } } else if (c == 2) { e.vy = tmin(e.vy + 110, 1500); e.vx = 0; Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, false, false, false); if (h.dn || (e.y >> 8) > w.g->h * 16) { e.b = 3; e.a = 0; w.snd(SN_STAMP); w.part(FX_DUST, ecx, (e.y >> 8) + eh); } } else if (c == 3) { if (++e.a > 45) e.b = 4; } else { e.y -= 200; if (e.y <= e.hy) { e.y = e.hy; e.b = 0; } } } break;
        case E_POPPER: if (e.t % (e.a ? e.a : 140) == 70 && abs(ecx - pcx) > 36) { Ent g = mkEnt(E_GUM, (e.x >> 8) + 2, (e.y >> 8) + 1); g.dir = pcx < ecx ? -1 : 1; g.vx = g.dir * 420; g.awake = true; w.part(FX_DUST, ecx, ecy); w.snd(SN_CANNON); w.e.push_back(g); } break;
        case E_GUM: e.x += e.vx; if (e.t > 400) e.dead = true; break;
        case E_JELLYF: e.y = e.hy + (int)(sinf(e.t * .03f) * (e.a ? e.a : 20) * 256); break;
        case E_PLATH: case E_PLATV: case E_PLATC: case E_PLATF: case E_GURNEY: {
            int ox = e.x, oy = e.y;
            if (e.type == E_PLATH) e.x = e.hx + (int)(sinf((w.frame + e.b) * .018f) * e.a * 256); else if (e.type == E_PLATV) e.y = e.hy + (int)(sinf((w.frame + e.b) * .02f) * e.a * 256);
            else if (e.type == E_PLATC) { float q = (w.frame + e.b) * .018f; e.x = e.hx + (int)(cosf(q) * e.a * 256); e.y = e.hy + (int)(sinf(q) * e.a * 256); }
            else if (e.type == E_PLATF) { if (e.state) { e.a++; if (e.a > 24) { e.vy = tmin(e.vy + 30, 900); e.y += e.vy; } if (e.a > 200) { e.x = e.hx; e.y = e.hy; e.a = 0; e.vy = 0; e.state = 0; } } }
            else { if (e.state) { e.vx = tmin(e.vx + 12, 460); e.vy = 0; e.x += e.vx; if ((e.x >> 8) > e.a * 16) { e.vx = 0; e.x = e.a * 16 * 256; e.b++; if (e.b > 240 && abs(ecx - pcx) > 300) { e.x = e.hx; e.state = 0; e.b = 0; } } else if (p.ride != (int)i) { if (++e.b > 200) { e.x = e.hx; e.vx = 0; e.state = 0; e.b = 0; } } else e.b = 0; } }
            e.vx = e.x - ox; int dy = e.y - oy; if (p.ride == (int)i && !p.deadT) { p.x += e.vx; p.y += dy; if (dy > 0) p.y += 0; }
            // carry the cured critters that sit on top
        } break;
        case E_TONIC: e.vy = tmin(e.vy + 40, 700); if (e.t > 12) { e.vx = e.vx ? e.vx : 0; } { Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, ew, eh, e.ground, false, false); e.ground = h.dn; } break;
        case E_BUBBLE: if (e.t < 26) { e.x += e.vx; if (solidT(w, w.at(ecx >> 4, ecy >> 4))) { e.dead = true; w.snd(SN_POP); } } else e.y -= 20; if (e.t > 190) { e.dead = true; w.snd(SN_POP); } for (auto& c : w.e) if (!c.dead && c.awake && &c != &e && (isCritter(c.type) || c.type == E_JELLYF) && c.state == ST_GRUMPY && overlap(e.x, e.y, ew, eh, c.x, c.y, EW[c.type], EH[c.type])) { popEnt(w, c, 1); e.dead = true; break; } break;
        case E_SHOT: e.x += e.vx; e.y += e.vy; if (e.a) e.vy += 36; if (e.t > 300 || (e.y >> 8) > w.g->h * 16) e.dead = true; break;
        case E_BOSS: stepBoss(w, i); break;
    }
}

static void bounceP(World& w, u8 btn, int lo = -800, int hi = -1250) { w.p.vy = btn & B_JUMP || (btn & B_TWIRL) ? hi : lo; w.p.ground = false; w.p.ride = -1; w.p.fuel = 50; w.p.coyote = 0; }
static void touchEnts(World& w, u8 btn) {
    Player& p = w.p; int ph = plH(p); bool runEdge = (btn & B_RUN) && !(p.prev & B_RUN);
    for (size_t i = 0; i < w.e.size(); i++) {
        Ent& e = w.e[i]; if (e.dead || !e.awake || (e.state == ST_HELD && e.type != E_BOSS) || p.deadT) continue; int ew = EW[e.type], eh = EH[e.type]; if (!overlap(p.x, p.y, PW, ph, e.x, e.y, ew, eh)) continue;
        int feet = p.y + ph * 256; bool above = p.vy > 0 && feet - e.y < 11 * 256 + tmax(0, p.vy);
        if (e.type == E_PIP || isCritter(e.type)) {
            if (e.state == ST_GRUMPY) {
                if (p.slide && !spiky(e)) { popEnt(w, e, 1); continue; }
                if (above && !p.swim && (!spiky(e) || p.twirl)) {
                    p.y = e.y - ph * 256; if (p.twirl) { bounceP(w, btn, -700, -1150); if (spiky(e)) w.snd(SN_BOING); else popEnt(w, e, 1); }
                    else { bounceP(w, btn); p.chain++; w.lollis += tmin(p.chain, 5) - 1; e.state = ST_CURED; e.vx = 0; e.vy = 0; e.a = 0; e.t = 0; w.snd(SN_BOP); w.part(FX_HEART, (e.x >> 8) + 7, e.y >> 8); }
                    continue; }
                if (p.inv <= 0) hurt(w); continue; }
            if (e.state == ST_THROWN && e.t < 12) continue;
            if (e.state == ST_SLIDE) { if (above) { e.state = ST_CURED; e.vx = 0; bounceP(w, btn); w.snd(SN_BOP); } continue; }
            if (e.type == E_BOING && above && e.state == ST_CURED) { p.y = e.y - ph * 256; bounceP(w, btn, -1450, -1950); p.twirl = false; e.t = 0; w.snd(SN_BOING); continue; }
            if (carryable(e) && (btn & B_RUN) && p.hold < 0 && !p.climb && e.t > 6) { p.hold = (s16)i; e.state = ST_HELD; if (e.type == E_PUFF) p.puffT = 260; if (e.type == E_PIP) w.snd(SN_PIP); continue; }
            if (e.type == E_SHELLY && !(btn & B_RUN) && e.t > 10) { e.state = ST_SLIDE; e.dir = p.x < e.x ? 1 : -1; e.t = 0; w.snd(SN_KICK); continue; }
            continue; }
        switch (e.type) {
        case E_STAMP: if (above || (p.vy >= 0 && feet - e.y < 9 * 256)) { p.y = e.y - ph * 256; if (p.vy > 0) p.vy = 0; p.ground = true; } else if (e.b == 2 && p.y > e.y) hurt(w); else { if (p.x + PW * 128 < e.x + ew * 128) p.x = e.x - PW * 256; else p.x = e.x + ew * 256; p.vx = 0; } break;
        case E_POPPER: if (above) { p.y = e.y - ph * 256; p.vy = 0; p.ground = true; } else { p.x = p.x < e.x ? e.x - PW * 256 : e.x + ew * 256; p.vx = 0; } break;
        case E_GUM: if (above) { bounceP(w, btn); popEnt(w, e, 1); } else hurt(w); break;
        case E_JELLYF: case E_SHOT: if (above && p.twirl && !p.swim) bounceP(w, btn, -700, -1150); else hurt(w); break;
        case E_BUBBLE: if (above && e.t > 14) { p.y = e.y - ph * 256; bounceP(w, btn, -900, -1350); e.dead = true; w.snd(SN_BUBBLE); w.part(FX_BUBBLE, (e.x >> 8) + 6, (e.y >> 8) + 6); } break;
        case E_TONIC: if (e.t < 14) break; e.dead = true; w.snd(SN_TONIC); if (p.health < 2) { p.health = 2; p.y -= 10 * 256; } if (e.a) p.tonic = (u8)e.a; p.inv = tmax(p.inv, 30); w.part(FX_SPARK, (p.x >> 8) + 6, (p.y >> 8) + 8); break;
        case E_STICKER: e.dead = true; w.stickers |= 1 << e.a; w.snd(SN_STICKER); w.part(FX_STARS, (e.x >> 8) + 7, (e.y >> 8) + 7); break;
        case E_BELL: if (!e.state) { e.state = 1; e.t = 0; w.check = true; w.checkX = (e.x >> 8); w.checkY = (e.y >> 8) + eh; w.snd(SN_BELL); w.part(FX_SPARK, (e.x >> 8) + 7, (e.y >> 8)); if (p.health < 2) { p.health = 2; p.y -= 10 * 256; } } break;
        case E_GOAL: if (!w.winT) { int merc = 50 + (int)(50 * sinf(w.frame * .045f)); w.goalScore = merc; e.state = 1; e.b = (s16)merc; w.winT = 1; w.snd(SN_GOAL); w.lollis += merc / 5; } break;
        case E_NEST: if (p.hold >= 0 && w.e[p.hold].type == E_PIP && !w.winT) { w.e[p.hold].dead = true; p.hold = -1; w.secret = true; w.winT = 1; e.state = 1; w.snd(SN_SECRET); } break;
        case E_SWITCH: if (above && !e.state) { e.state = 1; w.switched = true; w.vac |= 1 << e.a; w.winT = 1; w.snd(SN_SWITCH); p.vy = -600; } break;
        case E_BOSS: touchBoss(w, i, btn, above); break;
        }
    }
    (void)runEdge;
}

static void step(World& w, u8 btn) {
    Player& p = w.p; w.frame++; p.anim++;
    if (p.deadT) { p.deadT++; if (p.deadT > 24) { p.y += p.vy; p.vy = tmin(p.vy + 60, 1200); } return; }
    if (w.winT) { w.winT++; btn = 0; }
    u8 edge = btn & ~p.prev; bool jh = btn & (B_JUMP | B_TWIRL); int ph = plH(p); if (p.inv > 0) p.inv--; if (p.shotT > 0) p.shotT--;
    int cx = (p.x >> 8) + PW / 2, cy = (p.y >> 8) + ph / 2; u8 mid = w.at(cx >> 4, cy >> 4), foot = w.at(cx >> 4, ((p.y >> 8) + ph + 2) >> 4);
    bool wasSwim = p.swim; p.swim = isWater(mid); if (p.swim != wasSwim) { w.snd(SN_SPLASH); w.part(FX_SPLASH, cx, (cy >> 4) * 16); if (!p.swim && p.vy < 0 && (btn & B_JUMP)) p.vy = -1180; }
    if (edge & (B_JUMP | B_TWIRL)) p.jbuf = 6; else if (p.jbuf > 0) p.jbuf--;
    if (p.ground) p.coyote = 6; else if (p.coyote > 0) p.coyote--;
    // vines
    if (!p.climb && mid == T_VINE && (btn & B_U) && p.hold < 0) { p.climb = true; p.vx = p.vy = 0; p.twirl = false; p.fuel = 50; }
    if (p.climb) {
        p.x = (((cx >> 4) * 16 + 8 - PW / 2) * 256 + p.x * 3) / 4; p.vx = 0; p.vy = btn & B_U ? -300 : btn & B_D ? 380 : 0; if (btn & B_L) p.dir = -1; if (btn & B_R) p.dir = 1;
        if (p.vy < 0 && w.at(cx >> 4, ((p.y >> 8) + ph / 2 - 4) >> 4) != T_VINE) p.vy = 0;
        if (edge & B_JUMP) { p.climb = false; p.vy = -1200; p.vx = p.dir * 300; if (!(btn & (B_L | B_R))) p.vx = 0; w.snd(SN_JUMP); p.jbuf = 0; } else if (mid != T_VINE) p.climb = false;
        Hit h = moveBox(w, p.x, p.y, p.vx, p.vy, PW, ph, false, true, false); p.ground = false; if (h.dn && (btn & B_D)) p.climb = false; p.prev = btn; touchEnts(w, btn); return; }
    // left and right
    bool ice = p.ground && foot == T_ICE && p.tonic != 3, syr = p.ground && foot == T_SYRUP; bool run = btn & B_RUN; int want = (btn & B_R ? 1 : 0) - (btn & B_L ? 1 : 0); u8 slopeT = p.slope ? foot : 0; if (p.slope && !isSlope(slopeT)) slopeT = w.at(cx >> 4, ((p.y >> 8) + ph - 1) >> 4);
    bool wasCr = p.crouch; if (p.ground || p.swim) { bool c = (btn & B_D) && !p.swim; if (!c && p.crouch && p.health > 1) { for (int k = 0; k < 2; k++) if (solidT(w, w.at(((p.x >> 8) + 1 + k * (PW - 3)) >> 4, ((p.y >> 8) - 10) >> 4))) c = true; } p.crouch = c; }
    if (p.health > 1 && wasCr != p.crouch) p.y += p.crouch ? 10 * 256 : -10 * 256; ph = plH(p);
    p.slide = p.ground && p.crouch && (isSlope(slopeT) || (p.slide && abs(p.vx) > 200)); if (p.slide && isSlope(slopeT)) { int d = slopeT == T_S45U || slopeT == T_S22U0 || slopeT == T_S22U1 ? -1 : 1; p.vx = tclamp(p.vx + d * 40, -900, 900); }
    if (p.crouch && p.ground) want = 0; int top = p.swim ? 380 : syr ? 230 : run ? (p.meter >= 70 ? 768 : 576) : 320, acc = ice ? 10 : p.swim ? 14 : 24, fr = ice ? 4 : p.slide ? 3 : p.crouch ? 12 : 20; p.skid = false;
    if (want) { p.dir = (s8)want; if (p.vx * want < 0) { acc = ice ? 14 : p.ground ? 56 : 44; if (p.ground && abs(p.vx) > 300) { p.skid = true; if (w.frame % 6 == 0) { w.part(FX_DUST, cx, (p.y >> 8) + ph); w.snd(SN_SKID); } } } if (p.vx * want < top) p.vx = want > 0 ? tmin(p.vx + acc, top) : tmax(p.vx - acc, -top); else if (p.ground && !p.slide) p.vx -= want * tmin(12, abs(p.vx) - top); }
    else if (p.ground || p.swim) p.vx = p.vx > 0 ? tmax(0, p.vx - fr) : tmin(0, p.vx + fr);
    if (p.ground) { if (run && abs(p.vx) >= 560 && want) p.meter = tmin(p.meter + 2, 112); else p.meter = tmax(p.meter - 2, 0); } else if (abs(p.vx) < 400) p.meter = tmax(p.meter - 1, 0);
    // jumping
    if (p.swim) { if (edge & (B_JUMP | B_TWIRL)) { p.vy = tmax(p.vy - 620, -720); w.snd(SN_BUBBLE); w.part(FX_BUBBLE, cx, cy); } p.vy = tmin(p.vy + 26, btn & B_D ? 520 : 260); p.ground = false; p.twirl = false; p.fuel = 50; p.jbuf = 0; }
    else if (p.jbuf > 0 && (p.ground || p.coyote > 0)) { p.twirl = (btn & B_TWIRL) && p.hold < 0; int sp = abs(p.vx); p.vy = p.twirl ? -(1200 + sp / 5) : -(1280 + sp / 4); if (syr) p.vy = p.vy * 3 / 4; p.jbuf = 0; p.coyote = 0; p.ground = false; p.ride = -1; p.slide = false; w.flip = !w.flip; w.snd(p.twirl ? SN_TWIRL : SN_JUMP); }
    else if (!p.ground) {
        int g = jh ? 48 : 96, mx = 1024; if (p.tonic == 1 && !p.twirl) { if ((edge & B_JUMP) && p.fuel > 0) p.fizzOn = true; if (!(btn & B_JUMP) || p.fuel <= 0) p.fizzOn = false; if (p.fizzOn) { p.fuel--; g = 0; p.vy = tmax(p.vy - 70, -420); if (p.fuel % 5 == 0) { w.snd(SN_FIZZ); w.part(FX_BUBBLE, cx, (p.y >> 8) + ph); } } }
        if (p.hold >= 0 && w.e[p.hold].type == E_PUFF && p.vy > -200) { g = 14; mx = 200; }
        p.vy = tmin(p.vy + g, mx); }
    else p.vy = 96;
    if (mid == T_WIND || foot == T_WIND) p.vy = tmax(p.vy - 150, -760);
    // move
    if (foot == T_CONVL && p.ground) p.x -= 200; if (foot == T_CONVR && p.ground) p.x += 200;
    bool wasG = p.ground; int fall = p.vy; int nvx = p.vx; bool dropT = (btn & B_D) && (edge & B_JUMP);
    Hit h = moveBox(w, p.x, p.y, nvx, p.vy, PW, ph, wasG && fall >= 0, dropT, p.tonic == 3 && abs(p.vx) > 200); if (h.l || h.r) { if ((h.l && p.vx < 0) || (h.r && p.vx > 0)) p.vx = 0; if (w.at(h.utx, h.uty) == T_SPIKE) hurt(w); }
    p.ground = h.dn; p.slope = h.slope; if (p.x < 0) { p.x = 0; p.vx = tmax(p.vx, 0); }
    if (h.up) { u8 t = w.at(h.utx, h.uty); if (isBag(t)) openBag(w, h.utx, h.uty); else if (t == T_BRICK && p.health > 1) breakTile(w, h.utx, h.uty); else if (t == T_SPIKE) hurt(w); else w.snd(SN_BUMP);
        for (auto& c : w.e) if (!c.dead && c.awake && isCritter(c.type) && c.state == ST_GRUMPY && abs((c.x >> 8) + 7 - h.utx * 16 - 8) < 14 && abs((c.y >> 8) + EH[c.type] - h.uty * 16) < 4) popEnt(w, c, 1); }
    if (h.dn) {
        u8 t = w.at(h.ftx, h.fty); p.fuel = 50; p.fizzOn = false; p.chain = 0;
        if (t == T_SPIKE) { if (p.twirl) { bounceP(w, btn, -700, -1150); w.snd(SN_BOING); } else hurt(w); }
        else if (t == T_JELLY) { p.vy = jh ? -1850 : -1150; p.ground = false; p.twirl = false; w.snd(SN_BOING); w.part(FX_SPLASH, h.ftx * 16 + 8, h.fty * 16); }
        else if (p.twirl && t == T_BRICK) { int l = ((p.x >> 8) + 1) >> 4, r = ((p.x >> 8) + PW - 2) >> 4; for (int q = l; q <= r; q++) if (w.at(q, h.fty) == T_BRICK) breakTile(w, q, h.fty); bounceP(w, btn, -400, -700); }
        else { if (!wasG && fall > 700) w.part(FX_DUST, (p.x >> 8) + 6, (p.y >> 8) + ph); p.twirl = false; } }
    // platforms
    p.ride = -1; if (p.vy >= 0 && !dropT) for (size_t i = 0; i < w.e.size(); i++) { Ent& e = w.e[i]; if (e.dead || !e.awake || e.type < E_PLATH || e.type > E_GURNEY) continue; int feet = p.y + ph * 256; if (p.x + PW * 256 > e.x && p.x < e.x + EW[e.type] * 256 && feet >= e.y - 128 && feet <= e.y + 7 * 256 + fall) { p.y = e.y - ph * 256; p.vy = 0; p.ground = true; p.twirl = false; p.ride = (s16)i; p.fuel = 50; p.chain = 0; if (e.type >= E_PLATF && !e.state) { e.state = 1; if (e.type == E_PLATF) e.a = 0; } break; } }
    // tiles we stand in
    for (int ty = (p.y >> 8) >> 4; ty <= ((p.y >> 8) + ph - 1) >> 4; ty++) for (int tx = (p.x >> 8) >> 4; tx <= ((p.x >> 8) + PW - 1) >> 4; tx++) { u8 t = w.at(tx, ty); if (t == T_LOLLI) { w.set(tx, ty, T_AIR); w.lollis++; w.snd(SN_LOLLI); w.part(FX_SPARK, tx * 16 + 8, ty * 16 + 8); } else if (isLava(t) && (p.y >> 8) + ph > ty * 16 + 5 && (t == T_LAVA || p.tonic != 3)) hurt(w, true); }
    if ((p.y >> 8) > w.g->h * 16 + 16) hurt(w, true);
    // carrying
    if (p.hold >= 0) {
        Ent& c = w.e[p.hold]; if (c.dead) p.hold = -1; else {
            if (c.type == E_KABOO && ++c.a > 150) { c.dead = true; p.hold = -1; boom(w, (c.x >> 8) + 7, (c.y >> 8) + 7); }
            else if (c.type == E_PUFF && --p.puffT <= 0) { popEnt(w, c, 0); p.hold = -1; }
            else { c.x = p.x + (p.dir > 0 ? 9 : -11) * 256; c.y = p.y + (ph - EH[c.type] - 2) * 256; if (c.type == E_PUFF) { c.x = p.x - 256; c.y = p.y - 13 * 256; } c.dir = p.dir;
                if (!(btn & B_RUN) || (w.winT > 0)) { bool blocked = solidT(w, w.at((c.x >> 8) + (p.dir > 0 ? 13 : 0) >> 4, (c.y >> 8) + 6 >> 4)); if (blocked) c.x = p.x - 256; c.t = 0; p.hold = -1;
                    if (btn & B_U) { c.state = ST_THROWN; c.vy = -1500; c.vx = p.vx / 2; } else if (btn & B_D) { c.state = ST_CURED; c.vx = 0; c.vy = 0; } else if (c.type == E_SHELLY) { c.state = ST_SLIDE; } else { c.state = ST_THROWN; c.vx = p.dir * (c.type == E_PIP ? 300 : 650) + p.vx / 2; c.vy = -350; } if (btn != 0 || !w.winT) w.snd(SN_KICK); } } } }
    if (p.tonic == 2 && (edge & B_RUN) && p.hold < 0 && p.shotT <= 0) { int n = 0; for (auto& e : w.e) n += e.type == E_BUBBLE && !e.dead; if (n < 2) { Ent b = mkEnt(E_BUBBLE, (p.x >> 8) + (p.dir > 0 ? 12 : -12), (p.y >> 8) + ph / 2 - 4); b.vx = p.dir * 700 + p.vx / 2; b.awake = true; b.dir = p.dir; w.e.push_back(b); p.shotT = 10; w.snd(SN_BUBBLE); } }
    // puzzle critters (b = 77) come back once you have walked off, so a wasted one never locks a secret
    size_t n = w.e.size(); for (size_t i = 0; i < n; i++) { Ent& e = w.e[i]; if (!e.dead) stepEnt(w, i); else if (e.b == 77 && w.frame % 16 == 0 && abs(e.hx - p.x) > 236 * 256) { int hx = e.hx >> 8, hy = e.hy >> 8, t = e.type; e = mkEnt(t, hx, hy, 0, 77); } }
    while (w.e.size() > 8 && w.e.back().dead && w.e.back().type >= E_GUM && (w.e.back().type == E_GUM || w.e.back().type == E_SHOT || w.e.back().type == E_BUBBLE || w.e.back().type == E_TONIC)) w.e.pop_back();
    if (!w.winT) touchEnts(w, btn);
    // camera
    int tx = (p.x >> 8) + 6 - W / 2 + p.dir * 24, ty = (p.y >> 8) + ph - H * 5 / 8; if (w.autoScroll) { w.camx = tmin(w.frame * w.autoScroll / 256, w.g->w * 16 - W); if ((p.x >> 8) < w.camx) { p.x = w.camx * 256; if (solidT(w, w.at(((p.x >> 8) + PW - 1) >> 4, cy >> 4))) hurt(w, true); } if ((p.x >> 8) > w.camx + W - 14) p.x = (w.camx + W - 14) * 256; }
    else { int d = tx - w.camx; w.camx += tclamp(d / 12 + (d > 0) - (d < 0), -5, 5); if ((p.x >> 8) - w.camx > W - 130) w.camx = (p.x >> 8) - W + 130; if ((p.x >> 8) - w.camx < 118) w.camx = (p.x >> 8) - 118; }
    int dy = ty - w.camy; if (p.ground || dy > 40 || dy < -60 || p.climb || p.swim) w.camy += tclamp(dy / 10, -5, 5); if ((p.y >> 8) - w.camy > H - 60) w.camy = (p.y >> 8) - H + 60; if ((p.y >> 8) - w.camy < 24) w.camy = (p.y >> 8) - 24;
    w.camx = tclamp(w.camx, 0, tmax(0, w.g->w * 16 - W)); w.camy = tclamp(w.camy, 0, tmax(0, w.g->h * 16 - H)); p.prev = btn;
}
static void snapCam(World& w) { w.camx = tclamp((w.p.x >> 8) - W / 2 + 24, 0, tmax(0, w.g->w * 16 - W)); w.camy = tclamp((w.p.y >> 8) + 20 - H * 5 / 8, 0, tmax(0, w.g->h * 16 - H)); }
