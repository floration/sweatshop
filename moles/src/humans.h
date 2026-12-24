#pragma once
// Theme 1: the humans hiding from the giant spider. They are 3x5 pixels, and everything of theirs moves at a speed that
// suits that size: they jog, float when they fall, lob grenades in long slow arcs and fire rockets the spider can outrun.
static const float G_HUMAN = 0.06f, G_LOB = 0.016f;
struct Camp { float x, y; }; static std::vector<Camp> g_camps;   // a tent and a fire
static int g_swats;   // rockets and grenades shot out of the air

static void puff(float x, float y, float r, bool dig) {
    if (dig) { debris(x, y, r, 4, 0.8f); carveDisc(x, y, r); burnDisc(x, y, r + 2); lightDisc(x, y, r + 12); }
    g_booms.push_back({ x, y, r + 1.5f, 0 }); sfx(S_BOOM, .22f, 2.f);
}
// Knocks every rocket and grenade in a circle out of the air. They go off right there, which humans close by don't survive.
static int swatShots(float x, float y, float r) {
    int n = 0;
    for (size_t i = 0; i < g_shots.size(); i++) {
        Shot& s = g_shots[i]; if (s.life <= 0 || dist(s.x, s.y, x, y) > r) continue; s.life = 0; n++; g_swats++; puff(s.x, s.y, 2.5f, false); sparks(s.x, s.y, 5, YELLOW);
        for (auto& e : g_en) if (e.hp > 0 && dist(e.x, e.y, s.x, s.y) < 7) hurtEnemy(e, 10, 0, -.4f);
    }
    return n;
}

static void fireRocket(const Enemy& e) {
    Shot s = {}; s.kind = 0; s.x = e.x + e.face * 2; s.y = e.y - 2; s.ang = -PI / 2 + e.face * 0.7f + rnd(-.5f, .5f); s.ph = rnd(0, TAU); s.life = 640; s.jink = 20 + (int)rnd(0, 30); for (int i = 0; i < Shot::TRAIL; i++) { s.tx[i] = s.x; s.ty[i] = s.y; }
    g_shots.push_back(s); sfx(S_SHOOT, .3f, 2.4f); for (int i = 0; i < 3; i++) g_bits.push_back({ e.x - e.face * 2, e.y - 1, -e.face * rnd(.2f, .6f), rnd(-.2f, .1f), 14, CREAM, 1 });
}
static void throwGrenade(const Enemy& e) {
    Shot s = {}; s.kind = 1; s.x = e.x; s.y = e.y - 3; float dx = g_me.x - s.x, dy = g_me.y - s.y, T = tclamp(dist(0, 0, dx, dy) * 0.95f, 45.f, 150.f); s.vx = dx / T * rnd(.9f, 1.1f); s.vy = dy / T - 0.5f * G_LOB * T; s.life = (int)T + 50; for (int i = 0; i < Shot::TRAIL; i++) { s.tx[i] = s.x; s.ty[i] = s.y; }
    g_shots.push_back(s); sfx(S_JUMP, .2f, 2.2f);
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
    if (!m.dead && dist(s.x, s.y, m.x, m.y) < 8) { hurtMe(3); g_shake = tmax(g_shake, 1.5f); return true; }
    return g_solid.get(fl(s.x), fl(s.y));
}
static bool flyGrenade(Shot& s) {   // true when it goes off
    Mole& m = g_me; s.vy += G_LOB; float ox = s.x, oy = s.y; s.x += s.vx; s.y += s.vy;
    if (g_solid.get(fl(s.x), fl(s.y))) { float nx, ny; groundNormal(fl(s.x), fl(s.y), nx, ny); s.x = ox; s.y = oy; float v = tmin(0.f, s.vx * nx + s.vy * ny); s.vx = (s.vx - v * nx) * .7f - v * nx * .4f; s.vy = (s.vy - v * ny) * .7f - v * ny * .4f; }
    float d = dist(s.x, s.y, m.x, m.y); if (d > 8.5f && s.life > 1) return false;
    if (!m.dead && d < 16) { hurtMe(d < 10 ? 7 : 4); g_shake = tmax(g_shake, 2.5f); } return true;
}
static void tickShots() {
    size_t n = 0;
    for (size_t i = 0; i < g_shots.size(); i++) {
        Shot s = g_shots[i]; if (s.life <= 0) continue; s.life--; s.age++; if (s.age & 1) { for (int k = Shot::TRAIL - 1; k > 0; k--) { s.tx[k] = s.tx[k - 1]; s.ty[k] = s.ty[k - 1]; } s.tx[0] = s.x; s.ty[0] = s.y; }
        if (s.kind ? flyGrenade(s) : flyRocket(s) || s.life <= 0) { puff(s.x, s.y, s.kind ? 5.f : 2.5f, true); continue; }
        if (s.x > 0 && s.x < WW && s.y > -200 && s.y < WH) g_shots[n++] = s;
    }
    g_shots.resize(n);
    for (auto& c : g_camps) for (int k = 0; k < 2 && !boxHit(fl(c.x), fl(c.y) + 1, 4, 2); k++) c.y += 1;
}

static void fallHuman(Enemy& e) { e.vy = tmin(e.vy + G_HUMAN, 2.2f); int h = moveEnemy(e, e.vx, e.vy); if (h & 1) e.vx = 0; if (h & 2) { if (e.vy > 0) e.vx = 0; e.vy = 0; } }
static bool jog(Enemy& e, float v) {   // false when something is in the way
    const Kind& K = EK[e.kind]; int ix = fl(e.x + v), iy = fl(e.y), up = 0; if (ix < 12 || ix > WW - 12) return false; while (up < 4 && boxHit(ix, iy - up, K.hw, K.hh)) up++;
    if (up > 3) return false; e.x += v; e.y -= up; e.step += fabsf(v); for (int k = 0; k < 3 && !up && !boxHit(ix, fl(e.y) + 1, K.hw, K.hh); k++) e.y += 1; return true;
}
static void tickHuman(Enemy& e) {
    const Kind& K = EK[e.kind]; Mole& m = g_me; e.t++; if (e.cool) e.cool--; if (e.flash) e.flash--; int ix = fl(e.x), iy = fl(e.y); bool fog = g_fog.get(ix, iy);
    float dx = m.x - e.x, dy = m.y - e.y, d = tmax(1.f, dist(0, 0, dx, dy));
    if (boxHit(ix, iy, K.hw, K.hh)) { int k = 1; while (k < 5 && boxHit(ix, iy - k, K.hw, K.hh)) k++; if (k < 5) e.y -= k; else if (e.t % 6 == 0) carveDisc(e.x, e.y, 4); }
    if (!m.dead && !fog && d < 9) { hurtEnemy(e, 99, 0, 0); return; }   // stepped on
    bool ground = boxHit(ix, fl(e.y) + 1, K.hw, K.hh); if (e.stun) { e.stun--; fallHuman(e); return; }
    if (!ground || e.vy < 0) { fallHuman(e); return; } e.vx = e.vy = 0;
    if (e.state == IDLE) { if (!fog && !m.dead && d < 420) wakeCave(e.cave); return; }
    if (e.state == ALERT) { if (e.t == 1) sfx(S_ALERT, .25f, 2.2f); e.face = dx > 0 ? 1 : -1; if (e.t > 30) { e.state = HUNT; e.t = 0; e.cool = 20 + (int)rnd(0, 200); } return; }
    if (m.dead || (d > 640 && e.t > 200)) { e.state = IDLE; e.t = 0; return; }
    if (e.stand) { e.stand--; return; }
    bool los = d < 360 && pathClear(e.x, e.y - 1, m.x, m.y); float wx, wy; int zone = zoneHere(e.x, e.y);
    if (!e.cool && e.kind == E_ROCKETEER && d < 360 && (int)g_shots.size() < 10 + zone * 2 && (los || flowDir(e.x, e.y, wx, wy))) { e.face = dx > 0 ? 1 : -1; fireRocket(e); if (zone > 4) fireRocket(e); e.cool = 230 + (int)rnd(0, 200) - zone * 9; e.stand = 24; return; }
    if (!e.cool && e.kind == E_GRENADIER && los && d < 150) { e.face = dx > 0 ? 1 : -1; throwGrenade(e); e.cool = 210 + (int)rnd(0, 180) - zone * 9; e.stand = 24; return; }
    // run from the spider when it is close; otherwise shuffle about, grenadiers toward throwing range
    bool panic = d < 80; if (panic) e.run = dx > 0 ? -1 : 1; else if (--e.think <= 0) { e.think = 50 + (int)rnd(0, 90); e.run = (int)rnd(0, 3) - 1; if (e.kind == E_GRENADIER && d > 130 && los) e.run = dx > 0 ? 1 : -1; }
    if (!e.run) { e.face = dx > 0 ? 1 : -1; return; } e.face = e.run;
    if (!panic && rayGround(e.x + e.run * 3, e.y + 2, 0, 1, 14) < 0) { e.run = -e.run; return; }   // not over an edge, unless it has to
    if (!jog(e, e.run * K.speed * (panic ? 1.7f : 1.f))) { if (panic) { e.vx = e.run * .5f; e.vy = -1.15f; moveEnemy(e, 0, -1); } else e.run = -e.run; }
}

// ---- drawing: single pixels in the shades of the layer ----
static void drawHuman(int kind, int x, int y, int face, float step, int state, bool aim, bool flash) {
    u32 HEAD = TK(7), BODY = flash ? TK(7) : TK(6), LEGS = flash ? TK(7) : TK(5), GEAR = TK(5); int f = (int)(step * .35f) & 1;
    if (state == IDLE) { pset(x, y, HEAD); rectFill(x - 1, y + 1, 2, 2, BODY); pset(x + face, y + 2, LEGS); return; }   // crouched
    pset(x, y - 2, HEAD); rectFill(x, y - 1, 1, 2, BODY); pset(x - (f ? 0 : 1), y + 1, LEGS); pset(x + (f ? 0 : 1), y + 1, LEGS); pset(x - 1, y + 2, LEGS); if (!f) pset(x + 1, y + 2, LEGS);
    if (kind == E_ROCKETEER) { pset(x + face, y - 1, GEAR); pset(x + face * 2, y - (aim ? 2 : 1), GEAR); } else { pset(x - face, y, BODY); pset(x + face, aim ? y - 3 : y - 1, HEAD); }
    if (state == ALERT && (g_tick & 8)) { rectFill(x, y - 8, 1, 3, HEAD); pset(x, y - 4, HEAD); }
}
static void drawCamp(float cx, float cy, float t) {
    int x = fl(cx), y = fl(cy) + 2; for (int j = 0; j < 6; j++) { int w = j + 1; rectFill(x - 8 - w / 2 - 1, y - 5 + j, w + 2, 1, TK(j < 1 ? 6 : 4)); rectFill(x - 8 - w / 4, y - 5 + j, tmax(1, w / 2), 1, j > 1 ? TK(1) : TK(5)); }
    glow(x + 3.f, y - 1.f, 11 + sinf(t * 9 + cx) * 1.5f, TK(5), 0.5f); rectFill(x + 2, y, 3, 1, TK(3)); int k = (int)(t * 9 + cx) & 3; pset(x + 3, y - 1, TK(7)); pset(x + 2 + (k & 1), y - 1, TK(6)); pset(x + 3 + (k == 2), y - 2, TK(7)); if (k != 1) pset(x + 3 - (k == 3), y - 3, TK(6));
}
static void drawShot(const Shot& s, int sx, int sy) {
    static const int FADE[Shot::TRAIL] = { 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2 };
    if (!s.kind) for (int i = Shot::TRAIL - 1; i >= 0; i--) if (i < 5 || ((i + s.age / 2) & 1)) pset(fl(s.tx[i]) - sx, fl(s.ty[i]) - sy, TK(FADE[i]));
    pset(fl(s.x) - sx, fl(s.y) - sy, s.kind && s.life < 60 && (s.life & 4) ? TK(4) : TK(7));
}
