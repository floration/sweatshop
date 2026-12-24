#pragma once
// Theme 1: the humans hiding from the giant spider. They are 3x5 pixels, and everything of theirs moves at a speed that
// suits that size: they jog, float when they fall, lob grenades in long slow arcs, fire rockets the spider can outrun and
// machine guns whose bullets can be seen coming. Some wear jetpacks. They camp around fires and live in huts.
static const float G_HUMAN = 0.06f, G_LOB = 0.016f;
static const int MARK = 72;   // ticks the corners around a new rocket or grenade turn: three turns
static const int HUMAN_DMG = 10;   // times 3 for a rocket, 7 or 4 for a grenade, 1 for a bullet; you have HP_MAX (1000) health
enum { SH_ROCKET, SH_GRENADE, SH_BULLET, SHOTS };
static int g_swats, g_live[SHOTS], g_bursts;   // shot out of the air; how many are flying; how many machine guns are firing

static void puff(float x, float y, float r, bool dig) {
    if (dig) { debris(x, y, r, 4, 0.8f); carveDisc(x, y, r); burnDisc(x, y, r + 2); lightDisc(x, y, r + 12); }
    g_booms.push_back({ x, y, r + 1.5f, 0 }); sfx(S_BOOM, .22f, 2.f);
}
// Knocks every shot in a circle out of the air. Rockets and grenades go off right there, which humans close by don't survive.
static int swatShots(float x, float y, float r) {
    int n = 0;
    for (size_t i = 0; i < g_shots.size(); i++) {
        Shot& s = g_shots[i]; if (s.life <= 0 || dist(s.x, s.y, x, y) > r) continue; s.life = 0; if (s.kind == SH_BULLET) { sparks(s.x, s.y, 2, YELLOW); continue; } n++; g_swats++; puff(s.x, s.y, 2.5f, false); sparks(s.x, s.y, 5, YELLOW);
        for (auto& e : g_en) if (e.hp > 0 && !e.hut && dist(e.x, e.y, s.x, s.y) < 7) hurtEnemy(e, 10, 0, -.4f);
    }
    return n;
}

// ---- huts: wooden cover with people inside. They fall down when shot often enough, blown up or stepped on ----
static void breakHut(int i) {
    Hut& h = g_huts[i]; if (h.hp <= 0) return; h.hp = 0; sfx(S_BOOM, .5f, 1.5f); sfx(S_DIG, .8f, .7f);
    for (int k = 0; k < 34; k++) g_bits.push_back({ h.x + rnd(-8, 8), h.y + rnd(-9, 5), rnd(-1.1f, 1.1f), rnd(-1.8f, .2f), 45 + (int)rnd(0, 45), k % 4 ? k & 1 ? TK(4) : TK(5) : TK(6), k % 3 ? 1 : 2 });
    for (auto& e : g_en) if (e.hut == i + 1) { e.hut = 0; e.x = h.x + rnd(-6, 6); e.y = h.y + 3; e.stun = 20 + (int)rnd(0, 20); e.vx = rnd(-.5f, .5f); e.vy = -rnd(.3f, .9f); if (e.hp > 0) { e.state = HUNT; e.t = 0; e.cool = 60 + (int)rnd(0, 160); } }
}
static bool hitHut(float x, float y, int dmg) {
    for (size_t i = 0; i < g_huts.size(); i++) {
        Hut& h = g_huts[i]; if (h.hp <= 0 || fabsf(x - h.x) > 8 || y < h.y - 8 || y > h.y + 5 || g_fog.get(fl(h.x), fl(h.y))) continue;
        h.shake = 6; for (int k = 0; k < 4; k++) g_bits.push_back({ x, y, rnd(-.8f, .8f), rnd(-1.1f, .1f), 25 + (int)rnd(0, 20), k & 1 ? TK(4) : TK(6), 1 });
        for (auto& e : g_en) if (e.hut == (int)i + 1 && e.state == IDLE) wakeCave(e.cave);
        if ((h.hp -= dmg) <= 0) { h.hp = 1; breakHut((int)i); } return true;
    }
    return false;
}

// ---- shooting ----
static Shot& newShot(int kind, float x, float y, int life) { Shot s = {}; s.kind = kind; s.x = x; s.y = y; s.life = life; for (int i = 0; i < Shot::TRAIL; i++) { s.tx[i] = x; s.ty[i] = y; } g_shots.push_back(s); g_live[kind]++; return g_shots.back(); }
static void fireRocket(const Enemy& e) {
    Shot& s = newShot(SH_ROCKET, e.x + e.face * 2, e.y - 2, 640); s.ang = -PI / 2 + e.face * 0.7f + rnd(-.5f, .5f); s.ph = rnd(0, TAU); s.jink = 20 + (int)rnd(0, 30);
    sfx(S_SHOOT, .3f, 2.4f); for (int i = 0; i < 3; i++) g_bits.push_back({ e.x - e.face * 2, e.y - 1, -e.face * rnd(.2f, .6f), rnd(-.2f, .1f), 14, CREAM, 1 });
}
static void throwGrenade(const Enemy& e) {
    float dx = g_me.x - e.x, dy = g_me.y - e.y + 3, T = tclamp(dist(0, 0, dx, dy) * 0.95f, 45.f, 150.f); Shot& s = newShot(SH_GRENADE, e.x, e.y - 3, (int)T + 50); s.vx = dx / T * rnd(.9f, 1.1f); s.vy = dy / T - 0.5f * G_LOB * T; sfx(S_JUMP, .2f, 2.2f);
}
static void fireBullet(const Enemy& e) {   // aimed at where the spider is now, so walking away from a burst works
    float x = e.x + e.face * 3, y = e.y - 1, a = atan2f(g_me.y - y, g_me.x - x) + rnd(-.09f, .09f); Shot& s = newShot(SH_BULLET, x, y, 230); s.vx = cosf(a) * 1.7f; s.vy = sinf(a) * 1.7f; sfx(S_SHOTGUN, .12f, 2.6f);
}
// Rockets steer for the spider, around corners too, but they can't turn sharply, they wobble on two rhythms at once and
// every so often one kicks off to the side and has to find its way back.
static bool flyRocket(Shot& s) {   // true when it hits something
    Mole& m = g_me; float dx = m.x - s.x, dy = m.y - s.y, d = tmax(1.f, dist(0, 0, dx, dy)), wx = dx / d, wy = dy / d;
    if (!m.dead && s.age > 14 && (pathClear(s.x, s.y, m.x, m.y) || flowDir(s.x, s.y, wx, wy))) s.ang += tclamp(wrapAngle(atan2f(wy, wx) - s.ang), -.058f, .058f);
    s.ang += sinf(s.age * .23f + s.ph) * .085f + sinf(s.age * .071f + s.ph * 2.3f) * .045f;
    if (--s.jink <= 0) { s.ang += rnd(.5f, 1.3f) * (rnd() < .5f ? -1 : 1); s.jink = 22 + (int)rnd(0, 46); }
    float c = cosf(s.ang), n = sinf(s.ang); if (d > 16) { float t = rayGround(s.x, s.y, c, n, 9); if (t >= 0) { float nx, ny; groundNormal(fl(s.x + c * t), fl(s.y + n * t), nx, ny); s.ang += c * ny - n * nx > 0 ? .15f : -.15f; } }
    float sp = tmin(.35f + s.age * .02f, .85f) * (1 + .4f * sinf(s.age * .11f + s.ph * 3)); s.vx = cosf(s.ang) * sp; s.vy = sinf(s.ang) * sp; s.x += s.vx; s.y += s.vy;
    if (!m.dead && dist(s.x, s.y, m.x, m.y) < 8) { hurtMe(3 * HUMAN_DMG); g_shake = tmax(g_shake, 1.5f); return true; }
    return g_solid.get(fl(s.x), fl(s.y));
}
static bool flyGrenade(Shot& s) {   // true when it goes off
    Mole& m = g_me; s.vy += G_LOB; float ox = s.x, oy = s.y; s.x += s.vx; s.y += s.vy;
    if (g_solid.get(fl(s.x), fl(s.y))) { float nx, ny; groundNormal(fl(s.x), fl(s.y), nx, ny); s.x = ox; s.y = oy; float v = tmin(0.f, s.vx * nx + s.vy * ny); s.vx = (s.vx - v * nx) * .7f - v * nx * .4f; s.vy = (s.vy - v * ny) * .7f - v * ny * .4f; }
    float d = dist(s.x, s.y, m.x, m.y); if (d > 8.5f && s.life > 1) return false;
    if (!m.dead && d < 16) { hurtMe((d < 10 ? 7 : 4) * HUMAN_DMG); g_shake = tmax(g_shake, 2.5f); } return true;
}
static bool flyBullet(Shot& s) {   // true when it is gone; bullets don't dig
    Mole& m = g_me; for (int k = 0; k < 2; k++) { s.x += s.vx / 2; s.y += s.vy / 2; if (!m.dead && dist(s.x, s.y, m.x, m.y) < 7) { hurtMe(HUMAN_DMG); return true; } if (g_solid.get(fl(s.x), fl(s.y))) { sparks(s.x - s.vx, s.y - s.vy, 2, CREAM); return true; } } return false;
}
static void tickShots() {
    size_t n = 0; memset(g_live, 0, sizeof g_live);
    for (size_t i = 0; i < g_shots.size(); i++) {
        Shot s = g_shots[i]; if (s.life <= 0) continue; s.life--; s.age++; if (s.age & 1) { for (int k = Shot::TRAIL - 1; k > 0; k--) { s.tx[k] = s.tx[k - 1]; s.ty[k] = s.ty[k - 1]; } s.tx[0] = s.x; s.ty[0] = s.y; }
        if (s.kind == SH_BULLET) { if (flyBullet(s) || s.life <= 0) continue; }
        else if ((s.kind == SH_GRENADE ? flyGrenade(s) : flyRocket(s)) || s.life <= 0) { puff(s.x, s.y, s.kind ? 5.f : 2.5f, true); continue; }
        if (s.x > 0 && s.x < WW && s.y > -200 && s.y < WH) { g_shots[n++] = s; g_live[s.kind]++; }
    }
    g_shots.resize(n); g_bursts = 0; for (auto& e : g_en) g_bursts += e.burst > 0;
    for (auto& c : g_camps) for (int k = 0; k < 2 && !boxHit(fl(c.x), fl(c.y) + 1, 4, 2); k++) c.y += 1;
    for (size_t i = 0; i < g_huts.size(); i++) {
        Hut& h = g_huts[i]; if (h.hp <= 0) continue; if (h.shake) h.shake--; for (int k = 0; k < 2 && !boxHit(fl(h.x), fl(h.y) + 1, 7, 5); k++) h.y += 1;
        if (!g_me.dead && fabsf(g_me.x - h.x) < 12 && fabsf(g_me.y - h.y) < 12 && !g_fog.get(fl(h.x), fl(h.y))) breakHut((int)i);
    }
}

// ---- how they move ----
static void fallHuman(Enemy& e) { e.vy = tmin(e.vy + G_HUMAN, 2.2f); int h = moveEnemy(e, e.vx, e.vy); if (h & 1) e.vx = 0; if (h & 2) { if (e.vy > 0) e.vx = 0; e.vy = 0; } }
static bool jog(Enemy& e, float v) {   // false when something is in the way
    const Kind& K = EK[e.kind]; int ix = fl(e.x + v), iy = fl(e.y), up = 0; if (ix < 12 || ix > WW - 12) return false; while (up < 4 && boxHit(ix, iy - up, K.hw, K.hh)) up++;
    if (up > 3) return false; e.x += v; e.y -= up; e.step += fabsf(v); for (int k = 0; k < 3 && !up && !boxHit(ix, fl(e.y) + 1, K.hw, K.hh); k++) e.y += 1; return true;
}
// Jetpacks hover around the spot (hx, hy) next to the spider, pick a new one every second or two and follow it into tunnels.
static void flyHuman(Enemy& e, float dx, float dy, float d) {
    if (--e.think <= 0) { e.think = 60 + (int)rnd(0, 90); e.hx = rnd(65, 165) * (rnd() < (dx < 0 ? .75f : .25f) ? 1 : -1); e.hy = -rnd(5, 85); }
    float wx = dx + e.hx, wy = dy + e.hy, l; if (!e.sees && !flowDir(e.x, e.y, wx, wy)) { wx = sinf(e.t * .02f + e.hy); wy = cosf(e.t * .031f); } if (d < 50) { wx = -dx; wy = -dy; }
    l = tmax(1.f, dist(0, 0, wx, wy)); float k = tmin(1.f, l / 14) * .035f; if (!e.sees) k = .035f; e.vx = (e.vx + wx / l * k) * .975f; e.vy = (e.vy + wy / l * k + sinf(e.t * .13f + e.hx) * .012f) * .975f;
    float s = dist(0, 0, e.vx, e.vy); if (s > .8f) { e.vx *= .8f / s; e.vy *= .8f / s; } int h = moveEnemy(e, e.vx, e.vy); if (h & 1) e.vx *= -.6f; if (h & 2) e.vy *= -.6f; if (h && e.sees) e.think = tmin(e.think, 12);
    e.face = dx > 0 ? 1 : -1;
}
// Shoots if it can. Only so many rockets, grenades and machine guns at once, more further down.
static bool attack(Enemy& e, float d) {
    int zone = zoneHere(e.x, e.y); float wx, wy;
    if (e.burst > 0) { if (e.t % 7 == 0) { fireBullet(e); if (--e.burst == 0) e.cool = 190 + (int)rnd(0, 200) - zone * 9; } return true; }
    if (e.cool) return false; bool go = false;
    if (e.kind == E_ROCKETEER) go = d < 360 && g_live[SH_ROCKET] < 6 + zone * 3 / 2 && (e.sees || flowDir(e.x, e.y, wx, wy));
    else if (e.kind == E_GRENADIER) go = e.sees && d < 150 && g_live[SH_GRENADE] < 3 + zone / 2;
    else go = e.sees && d < 240 && g_bursts < 2 + zone / 3;
    if (!go) { e.cool = 10 + (int)rnd(0, 30); return false; }
    e.face = g_me.x > e.x ? 1 : -1; e.stand = 24;
    if (e.kind == E_GUNNER) { e.burst = 5 + (int)rnd(0, 4); g_bursts++; return true; }
    if (e.kind == E_ROCKETEER) fireRocket(e); else throwGrenade(e); e.cool = 230 + (int)rnd(0, 200) - zone * 9; return true;
}
static void tickHuman(Enemy& e) {
    const Kind& K = EK[e.kind]; Mole& m = g_me; e.t++; if (e.cool) e.cool--; if (e.flash) e.flash--;
    if (e.hut) { const Hut& h = g_huts[e.hut - 1]; e.x = h.x + (e.kind - E_GRENADIER); e.y = h.y + 3; }
    int ix = fl(e.x), iy = fl(e.y); bool fog = g_fog.get(ix, iy); float dx = m.x - e.x, dy = m.y - e.y, d = tmax(1.f, dist(0, 0, dx, dy));
    if (e.hut) {   // at home: they come running out one after the other
        if (e.state == IDLE) { if (!fog && !m.dead && d < 420) wakeCave(e.cave); } else if (e.t > e.out) { e.hut = 0; e.state = HUNT; e.t = 0; e.cool = 30 + (int)rnd(0, 150); e.run = rnd() < .5f ? 1 : -1; e.think = 40; sfx(S_ALERT, .15f, 2.4f); } return;
    }
    if (boxHit(ix, iy, K.hw, K.hh)) { int k = 1; while (k < 5 && boxHit(ix, iy - k, K.hw, K.hh)) k++; if (k < 5) e.y -= k; else if (e.t % 6 == 0) carveDisc(e.x, e.y, 4); }
    if (!m.dead && !fog && (d < 9 || (d < 150 && underBody(e.x, e.y)))) { hurtEnemy(e, 99, 0, 0); return; }   // stepped on
    if (e.stun) { e.stun--; e.burst = 0; fallHuman(e); return; }
    if (e.state == HUNT && (m.dead || (d > 640 && e.t > 200))) { e.state = IDLE; e.t = 0; e.burst = 0; return; }
    if (e.state == HUNT && e.t % 6 == 0) e.sees = d < 360 && pathClear(e.x, e.y - 1, m.x, m.y);
    if (e.jet && e.state == HUNT) { attack(e, d); flyHuman(e, dx, dy, d); return; }
    bool ground = boxHit(ix, fl(e.y) + 1, K.hw, K.hh); if (!ground || e.vy < 0) { fallHuman(e); return; } e.vx = e.vy = 0;
    if (e.state == IDLE) { if (!fog && !m.dead && d < 420) wakeCave(e.cave); return; }
    if (e.state == ALERT) { if (e.t == 1) sfx(S_ALERT, .12f, 2.2f); e.face = dx > 0 ? 1 : -1; if (e.t > 30) { e.state = HUNT; e.t = (int)rnd(0, 6); e.cool = 20 + (int)rnd(0, 260); } return; }
    bool panic = d < 80; if (!panic || e.burst) if (attack(e, d)) return; if (e.stand) { e.stand--; if (!panic) return; }
    // run from the spider when it is close; otherwise shuffle about, those with a short range toward it
    if (panic) e.run = dx > 0 ? -1 : 1; else if (--e.think <= 0) { e.think = 50 + (int)rnd(0, 90); e.run = (int)rnd(0, 3) - 1; if (e.kind != E_ROCKETEER && d > 130 && e.sees) e.run = dx > 0 ? 1 : -1; }
    if (!e.run) { e.face = dx > 0 ? 1 : -1; return; } e.face = e.run;
    if (!panic && rayGround(e.x + e.run * 3, e.y + 2, 0, 1, 14) < 0) { e.run = -e.run; return; }   // not over an edge, unless it has to
    if (!jog(e, e.run * K.speed * (panic ? 1.7f : 1.f))) { if (panic) { e.vx = e.run * .5f; e.vy = -1.15f; moveEnemy(e, 0, -1); } else e.run = -e.run; }
}

// ---- drawing: single pixels in the shades of the layer ----
static void drawHuman(const Enemy& e, int x, int y) {
    bool flash = e.flash > 2, aim = e.cool < 30, air = e.jet && e.state == HUNT && !e.stun; int face = e.face, f = (int)(e.step * 1.05f) & 1;
    u32 HEAD = TK(7), BODY = flash ? TK(7) : TK(6), LEGS = flash ? TK(7) : TK(5), GEAR = TK(5);
    if (e.state == IDLE) { pset(x, y, HEAD); rectFill(x - 1, y + 1, 2, 2, BODY); pset(x + face, y + 2, LEGS); if (e.jet) rectFill(x - face * 2, y + 1, 1, 2, TK(4)); return; }   // crouched
    pset(x, y - 2, HEAD); rectFill(x, y - 1, 1, 2, BODY);
    if (air) { pset(x, y + 1, LEGS); pset(x - face, y + 2, LEGS); } else { pset(x - (f ? 0 : 1), y + 1, LEGS); pset(x + (f ? 0 : 1), y + 1, LEGS); pset(x - 1, y + 2, LEGS); if (!f) pset(x + 1, y + 2, LEGS); }
    if (e.jet) { rectFill(x - face * 2, y - 2, 1, 3, TK(4)); rectFill(x - face, y - 1, 1, 2, TK(5)); if (air) { int k = (g_tick / 3 + x) & 3; pset(x - face * 2, y + 1, TK(7)); pset(x - face * 2, y + 2, TK(k ? 6 : 7)); if (k > 1) pset(x - face * 2 - (k == 3), y + 3, TK(5)); if (k == 2) pset(x - face * 2, y + 4, TK(4)); } }
    if (e.kind == E_ROCKETEER) { pset(x + face, y - 1, GEAR); pset(x + face * 2, y - (aim ? 2 : 1), GEAR); }
    else if (e.kind == E_GUNNER) { rectFill(tmin(x + face, x + face * 3), y - 1, 3, 1, GEAR); pset(x + face, y, GEAR); if (e.burst && e.t % 7 < 3) { pset(x + face * 4, y - 1, TK(7)); pset(x + face * 5, y - 1 - (e.t & 1), TK(7)); } }
    else { if (!e.jet) pset(x - face, y, BODY); pset(x + face, aim ? y - 3 : y - 1, HEAD); }
    if (e.state == ALERT && (g_tick & 8) && e.out % 3 == 0) { rectFill(x, y - 8, 1, 3, HEAD); pset(x, y - 4, HEAD); }
}
static void drawCamp(float cx, float cy, float t) {
    int x = fl(cx), y = fl(cy) + 2; for (int j = 0; j < 6; j++) { int w = j + 1; rectFill(x - 8 - w / 2 - 1, y - 5 + j, w + 2, 1, TK(j < 1 ? 6 : 4)); rectFill(x - 8 - w / 4, y - 5 + j, tmax(1, w / 2), 1, j > 1 ? TK(1) : TK(5)); }
    glow(x + 3.f, y - 1.f, 11 + sinf(t * 9 + cx) * 1.5f, TK(5), 0.5f); rectFill(x + 2, y, 3, 1, TK(3)); int k = (int)(t * 9 + cx) & 3; pset(x + 3, y - 1, TK(7)); pset(x + 2 + (k & 1), y - 1, TK(6)); pset(x + 3 + (k == 2), y - 2, TK(7)); if (k != 1) pset(x + 3 - (k == 3), y - 3, TK(6));
}
// A hut on stilts: plank walls, a shaggy roof, a door and a window that is lit while somebody is home. wx, wy: where the
// middle is in the world, for the stilts (0: draw short ones)
static void drawHut(const Hut& h, int x, int y, float t, bool lit, bool world) {
    if (h.shake) x += h.shake & 2 ? 1 : -1; bool flip = h.look & 1; int d = flip ? -1 : 1;
    for (int i = -6; i <= 6; i += 6) { int n = world ? 6 : 8; if (world) { while (n < 18 && !g_solid.get(fl(h.x) + i, fl(h.y) + n)) n++; if (n == 18) continue; } for (int k = 6; k < n; k++) pset(x + i, y + k, TK(4)); }   // none where a ledge ends
    rectFill(x - 7, y - 2, 15, 8, TK(0)); for (int j = -1; j <= 5; j++) for (int i = -6; i <= 6; i++) pset(x + i, y + j, j == 5 ? TK(5) : (i + 6) % 3 == 0 ? TK(2) : ((i + 6) / 3 + j) % 5 == 0 ? TK(3) : TK(4));
    if (h.look & 2) { rectFill(x + 4 * d, y - 11, 2, 5, TK(3)); if (lit) for (int k = 0; k < 4; k++) { float q = fmodf(t * 5 + k * 3.5f, 14); pset(x + 4 * d + fl(sinf(q * .6f + k) * q * .2f), y - 12 - (int)q, TK(q < 5 ? 5 : q < 10 ? 4 : 3)); } }
    for (int j = 0; j < 7; j++) { int w = 2 + j + j / 3; for (int i = -w - 1; i <= w + 1; i++) pset(x + i, y - 8 + j, TK(0)); for (int i = -w; i <= w; i++) { uint32_t q = hash2(i + 40, j + h.look * 9) & 7; if (j == 6 && q < 2) continue; pset(x + i, y - 8 + j, TK(j == 0 ? 7 : q < 2 ? 4 : i * d < -w / 3 ? 6 : 5)); } }
    rectFill(x - 4 * d - 1, y, 3, 5, lit ? TK(1) : TK(0)); pset(x - 4 * d + 1, y + 2, TK(6)); rectFill(x + 3 * d - 1, y + 1, 3, 2, lit ? TK(7) : TK(1)); if (lit) pset(x + 3 * d, y + 1, TK(5));
}
// The four corners of a square around everything that explodes, for as long as it flies: three turns while they close in, then still
static void drawMark(const Shot& s, int sx, int sy) {
    if (s.kind == SH_BULLET) return; int ix = fl(s.x) - sx, iy = fl(s.y) - sy;
    if (s.age >= MARK) { for (int j = -1; j <= 1; j += 2) for (int i = -1; i <= 1; i += 2) { pset(ix + i * 5, iy + j * 5, TK(7)); pset(ix + i * 4, iy + j * 5, TK(7)); pset(ix + i * 5, iy + j * 4, TK(7)); } return; }
    float t = s.age / (float)MARK, a = PI / 4 + t * 3 * TAU, r = 7.07f * (1.7f - .7f * tmin(1.f, t * 2)), x = ix + .5f, y = iy + .5f;
    for (int k = 0; k < 4; k++) { float cx = cosf(a + k * PI / 2), cy = sinf(a + k * PI / 2); for (int e = -1; e <= 1; e += 2) { float nx = cosf(a + (k + e) * PI / 2) - cx, ny = sinf(a + (k + e) * PI / 2) - cy; for (int i = 0; i < 2; i++) pset(fl(x + cx * r + nx * i * .71f), fl(y + cy * r + ny * i * .71f), TK(7)); } }
}
// Every shot blinks between two colors: shades of the layer, or finished pixels. rate: how often a second, 0 for not at all
struct Blink { u32 a, b; float rate; }; static const float RATE_MAX = 20;
static const Blink BLINK0[SHOTS] = { { PURE, RAW(0xff252b), 8 }, { PURE, RAW(0xff252b), 5 }, { TK(7), RAW(0xff252b), 10 } }; static Blink g_blink[SHOTS] = { BLINK0[0], BLINK0[1], BLINK0[2] };
static u32 blinkColor(const Shot& s) { const Blink& b = g_blink[s.kind]; float r = b.rate * (s.kind == SH_GRENADE && s.life < 60 ? 1.5f : 1.f), p = s.age * r / 60; return p - floorf(p) < .5f ? b.a : b.b; }   // a grenade about to go off hurries
static void drawShot(const Shot& s, int sx, int sy) {
    static const int FADE[Shot::TRAIL] = { 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2 };
    if (s.kind == SH_ROCKET) for (int i = Shot::TRAIL - 1; i >= 0; i--) if (i < 5 || ((i + s.age / 2) & 1)) pset(fl(s.tx[i]) - sx, fl(s.ty[i]) - sy, TK(FADE[i]));
    if (s.kind == SH_BULLET) pset(fl(s.x - s.vx) - sx, fl(s.y - s.vy) - sy, TK(5));
    drawMark(s, sx, sy); pset(fl(s.x) - sx, fl(s.y) - sy, blinkColor(s));
}
