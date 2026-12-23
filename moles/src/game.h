#pragma once
// The rules: moles, weapons, tools, turns and the CPU player. Runs at a fixed 60 ticks a second.
static const float G_MOLE = 0.18f, G_SHOT = 0.12f, WIND_K = 0.035f, ROPE_MAX = 280, REACH = 110;
static const int PER_TEAM = 4, NM = PER_TEAM * 2, TURN_TICKS = 45 * 60, RETREAT_TICKS = 4 * 60, SUDDEN_ROUND = 17;
static const char* const TEAM_NAME[2] = { "Marigold", "Cornflower" };
static const char* const MOLE_NAME[NM] = { "Digby", "Nibs", "Truffle", "Dot", "Velvet", "Clod", "Burrow", "Pip" };

struct Mole { float x, y, vx, vy; int hp, pend, team, face; bool dead, ground, knock; float step, dig, ang, walk; int flash, dying; const char* name; };
struct Proj { int kind; float x, y, vx, vy, rot; int age, fuse, owner; bool drilling; };   // kind: a weapon, or 100 for a bomblet
struct Bit { float x, y, vx, vy; int life; u32 c; int size; };
struct Boom { float x, y, r; int t; };
struct Pop { float x, y; int t; u32 c; char s[16]; };
struct Grub { float x, y; bool gone; };
struct Grave { float x, y, vy; int team; };
struct Input { int mx = 0; bool up = false, down = false, jump = false, fire = false, press = false, release = false, dig = false, skip = false; float tx = 0, ty = 0; int sel = -1; };
enum { PH_READY, PH_TURN, PH_RETREAT, PH_SETTLE, PH_DAMAGE, PH_OVER };

static Mole g_m[NM];
static std::vector<Proj> g_proj; static std::vector<Bit> g_bits; static std::vector<Boom> g_booms; static std::vector<Pop> g_pops; static std::vector<Grub> g_grubs; static std::vector<Grave> g_graves;
static int g_ammo[2][WEAPONS], g_dirt[2], g_last[2];
static int g_phase, g_pt, g_turnT, g_act, g_team, g_round, g_wep, g_winner, g_shotsLeft, g_tick;
static bool g_cpu[2];
static float g_wind, g_aim, g_power, g_water, g_waterTo, g_camX, g_camY, g_shake, g_mx, g_my;   // g_mx, g_my: where the active mole points, in the world
static bool g_charging, g_packing; static float g_packX, g_packY;
static struct { bool on; float len; std::vector<float> x, y, side; } g_rope;
static struct { bool on; float x, y, dx, dy, left; } g_auger;
static int g_dugTotal;

static inline int fl(float v) { return (int)floorf(v); }
static float dist(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
static Mole& me() { return g_m[g_act]; }
static bool canAct() { return g_phase == PH_TURN || g_phase == PH_RETREAT; }

static void debris(float x, float y, float r, int n, float sp) {
    for (int i = 0; i < n && g_bits.size() < 900; i++) {
        float a = rnd(0, TAU), d = sqrtf(rnd()) * r; int px = fl(x + cosf(a) * d), py = fl(y + sinf(a) * d);
        if (!g_solid.get(px, py) || g_hard.get(px, py)) continue;
        float v = rnd(0.3f, 1) * sp; g_bits.push_back({ (float)px, (float)py, cosf(a) * v, sinf(a) * v - sp * 0.5f, 40 + (int)rnd(0, 50), g_col[py][px], rnd() < 0.3f ? 2 : 1 });
    }
}
static void sparks(float x, float y, int n, u32 c) { for (int i = 0; i < n; i++) g_bits.push_back({ x, y, rnd(-1.6f, 1.6f), rnd(-2.2f, 0.4f), 12 + (int)rnd(0, 14), c, 1 }); }

static void hurt(int i, int d) {
    Mole& m = g_m[i]; if (m.dead || d <= 0) return; m.pend += d; m.flash = 8; sfx(S_HURT, .8f);
    if (i == g_act && canAct()) { g_phase = PH_SETTLE; g_pt = 0; g_charging = false; g_rope.on = false; }
}
static void blast(float x, float y, float r, float dmg, float push) {
    debris(x, y, r, (int)(r * r * 0.12f), 1.5f + r * 0.05f);
    carveDisc(x, y, r); burnDisc(x, y, r + 4);
    g_booms.push_back({ x, y, r, 0 }); g_shake = tmin(14.f, g_shake + r * 0.2f); sfx(r > 40 ? S_BIGBOOM : S_BOOM, tclamp(r / 32, .35f, 1.f), tclamp(30 / r, .7f, 1.8f));
    float R = r * 1.6f + 8;
    for (int i = 0; i < NM; i++) {
        Mole& m = g_m[i]; if (m.dead) continue; float d = dist(m.x, m.y, x, y); if (d >= R) continue; float k = tmin(1.f, (1 - d / R) * 1.35f);
        float dx = d > 0.5f ? (m.x - x) / d : 0, dy = d > 0.5f ? (m.y - y) / d : -1;
        m.vx += dx * push * k; m.vy += dy * push * k - push * 0.35f * k; m.knock = true; m.ground = false; hurt(i, (int)(dmg * k + 0.5f));
        if (i == g_act) g_rope.on = false;
    }
}

// Moves a mole with its 13x13 bitmap, one pixel at a time. Bits of the result: 1 hit sideways, 2 hit up or down.
static int moveMole(Mole& m, float dx, float dy) {
    int n = tmax(1, (int)ceilf(tmax(fabsf(dx), fabsf(dy)))), hit = 0; dx /= n; dy /= n;
    for (int i = 0; i < n; i++) {
        if (!(hit & 1) && dx) { if (bodyHit(fl(m.x + dx), fl(m.y))) hit |= 1; else m.x += dx; }
        if (!(hit & 2) && dy) { if (bodyHit(fl(m.x), fl(m.y + dy))) hit |= 2; else m.y += dy; }
    }
    return hit;
}
static void walkMole(Mole& m, int dir) {
    m.face = dir; m.walk += 1.15f;
    while (m.walk >= 1) {
        m.walk -= 1; int ix = fl(m.x) + dir, iy = fl(m.y), up = 0; while (up <= 5 && bodyHit(ix, iy - up)) up++;
        if (up > 5) return;
        m.x += dir; m.y -= up; m.step += 0.22f;
        if (!up) for (int d = 0; d < 5 && !bodyHit(ix, fl(m.y) + 1); d++) m.y += 1;
        if (!bodyHit(ix, fl(m.y) + 1)) { m.ground = false; m.vx = dir * 1.0f; return; }
    }
}

// ---- the rope: a list of anchors; the line wraps around whatever corner gets in its way ----
static void ropeShoot(Mole& m) {
    float c = cosf(g_aim), s = sinf(g_aim), t = rayGround(m.x + c * 7, m.y + s * 7, c, s, ROPE_MAX); sfx(S_ROPE);
    if (t < 0) { for (int i = 0; i < 10; i++) g_bits.push_back({ m.x + c * i * 20, m.y + s * i * 20, 0, 0, 10, C(196, 146, 92), 1 }); return; }
    g_rope.on = true; g_rope.x = { m.x + c * (t + 8) }; g_rope.y = { m.y + s * (t + 8) }; g_rope.side = { 0 }; g_rope.len = t + 7; m.ground = false;
}
static float ropeCross(float x, float y) {   // distance of the mole from the line through the last two anchors, signed
    size_t n = g_rope.x.size(); float ax = g_rope.x[n - 2], ay = g_rope.y[n - 2], bx = g_rope.x[n - 1], by = g_rope.y[n - 1], l = tmax(0.5f, dist(ax, ay, bx, by));
    return ((bx - ax) * (y - by) - (by - ay) * (x - bx)) / l;
}
static void ropeTick(Mole& m, const Input& in) {
    if (g_solid.countBox(fl(g_rope.x.back()) - 2, fl(g_rope.y.back()) - 2, 5, 5) == 0) { g_rope.on = false; return; }
    float ax = g_rope.x.back(), ay = g_rope.y.back(), d = tmax(1.f, dist(m.x, m.y, ax, ay)), ux = (m.x - ax) / d, uy = (m.y - ay) / d;
    if (in.up) g_rope.len = tmax(10.f, g_rope.len - 1.9f);
    if (in.down) g_rope.len = tmin(ROPE_MAX, g_rope.len + 1.9f);
    m.vy += G_MOLE;
    if (in.mx) { m.face = in.mx; float tx = -uy, ty = ux; if (tx * in.mx < 0) { tx = -tx; ty = -ty; } if (uy > 0.1f) { m.vx += tx * 0.085f; m.vy += ty * 0.085f; } }
    m.vx *= 0.996f; m.vy *= 0.996f;
    float nx = m.x + m.vx, ny = m.y + m.vy; d = dist(nx, ny, ax, ay);
    if (d > g_rope.len) {
        ux = (nx - ax) / d; uy = (ny - ay) / d; float vr = m.vx * ux + m.vy * uy; if (vr > 0) { m.vx -= vr * ux; m.vy -= vr * uy; }
        float pull = tmin(d - g_rope.len, 4.f); nx = m.x + m.vx - ux * tmin(pull, 3.f); ny = m.y + m.vy - uy * tmin(pull, 3.f);
    }
    int hit = moveMole(m, nx - m.x, ny - m.y);
    if (hit & 1) { if (fabsf(m.vx) > 1.5f) sfx(S_LAND, .5f); m.vx *= -0.55f; }
    if (hit & 2) { if (fabsf(m.vy) > 1.5f) sfx(S_LAND, .5f); m.vy *= -0.45f; m.vx *= 0.96f; }
    d = dist(m.x, m.y, ax, ay); if (hit && d > g_rope.len + 6) g_rope.len = tmin(d, ROPE_MAX);
    float sp = dist(0, 0, m.vx, m.vy); if (sp > 9) { m.vx *= 9 / sp; m.vy *= 9 / sp; }
    // unwrap when the mole swings back past the corner, wrap when something is in the way
    size_t n = g_rope.x.size();
    if (n > 1 && ropeCross(m.x, m.y) * g_rope.side[n - 1] < -1.0f) { g_rope.len += dist(g_rope.x[n - 2], g_rope.y[n - 2], ax, ay); g_rope.x.pop_back(); g_rope.y.pop_back(); g_rope.side.pop_back(); }
    else if (n < 24) {
        ax = g_rope.x.back(); ay = g_rope.y.back(); d = dist(m.x, m.y, ax, ay); ux = (ax - m.x) / tmax(d, 1.f); uy = (ay - m.y) / tmax(d, 1.f);
        float t = d > 14 ? rayGround(m.x + ux * 5, m.y + uy * 5, ux, uy, d - 5 - 7) : -1;
        if (t >= 0) {
            float px = m.x + ux * (t + 5.5f), py = m.y + uy * (t + 5.5f), rest = dist(px, py, ax, ay), cr = (px - ax) * m.vy - (py - ay) * m.vx;
            g_rope.x.push_back(px); g_rope.y.push_back(py); g_rope.side.push_back(cr >= 0 ? 1.f : -1.f); g_rope.len = tmax(8.f, g_rope.len - rest);
        }
    }
    m.ang = tclamp(m.vx * 0.08f * m.face, -0.5f, 0.5f);
}

static void digTick(Mole& m, bool& handled) {
    float c = cosf(g_aim), s = sinf(g_aim), hx = m.x + c * 5, hy = m.y + s * 5; int ix = fl(m.x), iy = fl(m.y);
    if ((g_tick & 3) == 0) debris(hx, hy, 9, 5, 1.2f);
    int n = carveDisc(hx, hy, 8.7f); g_dirt[m.team] = tmin(6000, g_dirt[m.team] + n); g_dugTotal += n;
    if (n && g_tick % 7 == 0) sfx(S_DIG);
    if (!n && g_tick % 9 == 0 && g_hard.countBox(fl(hx) - 6, fl(hy) - 6, 13, 13)) { sparks(hx + c * 5, hy + s * 5, 4, C(255, 232, 150)); sfx(S_BOUNCE, .5f, 1.6f); }
    m.dig += 0.09f; m.face = c >= 0 ? 1 : -1;
    // paws only hold on to earth: at the sides or above when climbing, anywhere otherwise
    if (g_solid.countBox(ix - 10, iy - 10, 21, s < -0.3f ? 14 : 21) == 0) return;
    handled = true; m.vx = m.vy = 0; m.knock = false; float sp = n > 0 ? 1.05f : 1.35f, ox = m.x, oy = m.y; moveMole(m, c * sp, s * sp);
    // stopped by a rock: feel for the nearer way around it and shuffle sideways
    if ((m.x - ox) * c + (m.y - oy) * s < 0.3f) for (int k = 1; k <= 16; k++) {
        int side = 0; for (int q = -1; q <= 1; q += 2) if (!side && !bodyHit(fl(m.x - s * k * q + c * 2), fl(m.y + c * k * q + s * 2), g_hard)) side = q;
        if (!side) continue; carveDisc(m.x - s * side, m.y + c * side, 8.7f); moveMole(m, -s * side, c * side); break;
    }
    m.ground = bodyHit(fl(m.x), fl(m.y) + 1);
    m.ang = m.face > 0 ? g_aim : (g_aim > 0 ? PI - g_aim : -PI - g_aim); m.ang = tclamp(m.ang, -1.45f, 1.45f);
}

static void tickMole(int i, const Input& in) {
    Mole& m = g_m[i]; if (m.dead) return; bool act = i == g_act && canAct();
    if (m.flash) m.flash--;
    if (m.y > g_water + 5) {
        m.dead = true; m.hp = 0; sfx(S_SPLASH); for (int k = 0; k < 24; k++) g_bits.push_back({ m.x + rnd(-6, 6), g_water, rnd(-1.2f, 1.2f), rnd(-3.4f, -1), 40, C(190, 230, 232), 1 });
        Pop p = { m.x, g_water - 14, 0, TEAM_COL[m.team], "glub" }; g_pops.push_back(p);
        if (act) { g_phase = PH_SETTLE; g_pt = 0; g_charging = false; g_rope.on = false; } return;
    }
    if (act && in.dig && !g_rope.on) { bool h = false; digTick(m, h); if (h) return; } else m.dig = -1;
    if (act && g_rope.on) { m.dig = -1; ropeTick(m, in); return; }
    if (m.dig < 0) m.ang *= 0.7f;
    m.ground = bodyHit(fl(m.x), fl(m.y) + 1);
    if (m.ground && !m.knock && m.vy >= 0) {
        m.vx = m.vy = 0;
        if (act && in.jump) { m.vy = -3.7f; m.vx = in.mx * 1.7f; m.ground = false; sfx(S_JUMP); }
        else if (act && in.mx) { walkMole(m, in.mx); return; }
        else { m.step = 0; return; }
    }
    m.step = 0; m.vy += G_MOLE; if (act && in.mx && !m.knock) m.vx = tclamp(m.vx + in.mx * 0.05f, -2.4f, 2.4f);
    float sx = m.vx, sy = m.vy; int hit = moveMole(m, m.vx, m.vy);
    if (hit & 1) m.vx = -sx * 0.4f;
    if (hit & 2) {
        if (sy > 6.6f) hurt(i, (int)((sy - 6.6f) * 9) + 2);
        if (sy > 1.5f) sfx(S_LAND, tmin(1.f, sy / 6));
        if (m.knock) { m.vy = -sy * 0.36f; m.vx *= 0.62f; if (fabsf(m.vy) < 0.7f && fabsf(m.vx) < 0.5f) { m.knock = false; m.vx = m.vy = 0; } }
        else { m.vy = 0; if (sy > 0) m.vx = 0; }
    }
    if (m.knock) m.ang += m.vx * 0.05f * m.face;
}

// ---- shots ----
static float shotSpeed(float p) { return 1.6f + p * 9.4f; }
static void launch(int kind, float p) {
    Mole& m = me(); float c = cosf(g_aim), s = sinf(g_aim), v = shotSpeed(p);
    Proj q = {}; q.kind = kind; q.x = m.x + c * 8; q.y = m.y + s * 8; q.vx = c * v; q.vy = s * v; q.owner = g_act; q.fuse = kind == W_ACORN ? 180 : kind == W_SEED ? 150 : kind == W_TNT ? 270 : 1200;
    if (g_solid.get(fl(q.x), fl(q.y))) { q.x = m.x; q.y = m.y; }
    g_proj.push_back(q); sfx(S_SHOOT, 1, kind == W_DRILL ? .7f : 1.f);
}
static void fired() { g_phase = PH_RETREAT; g_pt = 0; }
static void pepper() {
    Mole& m = me(); sfx(S_SHOTGUN); g_shake = tmax(g_shake, 3.f);
    for (int k = 0; k < 5; k++) {
        float a = g_aim + (k - 2) * 0.045f, c = cosf(a), s = sinf(a), x = m.x + c * 8, y = m.y + s * 8;
        for (float t = 0; t < 420; t += 1) {
            x += c; y += s; int who = -1; for (int i = 0; i < NM; i++) if (i != g_act && !g_m[i].dead && dist(x, y, g_m[i].x, g_m[i].y) < 7.5f) who = i;
            if ((int)t % 16 == k) g_bits.push_back({ x, y, c * 0.4f, s * 0.4f, 7, C(255, 214, 120), 1 });
            if (who >= 0) { Mole& h = g_m[who]; h.vx += c * 1.0f; h.vy += s * 1.0f - 0.5f; h.knock = true; hurt(who, 6); break; }
            if (g_solid.get(fl(x), fl(y))) { debris(x, y, 7, 14, 1.6f); carveDisc(x, y, 6.5f); burnDisc(x, y, 8); break; }
        }
    }
}
static void useWeapon(const Input& in) {
    Mole& m = me(); int& am = g_ammo[m.team][g_wep]; bool turn = g_phase == PH_TURN;
    bool tool = g_wep >= W_AUGER; if (g_auger.on || (!turn && !tool)) { g_charging = false; return; }
    if (!am) { if (in.press) sfx(S_BOUNCE, .5f, .5f); return; }
    switch (g_wep) {
    case W_TURNIP: case W_ACORN: case W_DRILL: case W_SEED:
        if (in.press) { g_charging = true; g_power = 0; }
        if (g_charging) { g_power += 1 / 66.f; if (in.release || !in.fire || g_power >= 1) { g_charging = false; if (g_power < 0.07f) break; launch(g_wep, tmin(g_power, 1.f)); if (am > 0) am--; fired(); } }
        break;
    case W_PEPPER:
        if (in.press) { if (!g_shotsLeft) { g_shotsLeft = 2; am--; } pepper(); if (g_phase == PH_TURN && --g_shotsLeft == 0) fired(); }
        break;
    case W_TNT: if (in.press) { launch(W_TNT, 0); am--; fired(); } break;
    case W_AUGER:
        if (in.press) { g_auger = { true, m.x, m.y, cosf(g_aim), sinf(g_aim), 190 }; am--; } break;
    case W_ROPE: if (in.press) { if (g_rope.on) g_rope.on = false; else ropeShoot(m); } break;
    case W_PACK: {
        if (!in.fire) { g_packing = false; break; }
        float d = dist(in.tx, in.ty, m.x, m.y), k = d > REACH ? REACH / d : 1, x = m.x + (in.tx - m.x) * k, y = m.y + (in.ty - m.y) * k;
        if (!g_packing) { g_packX = x; g_packY = y; g_packing = true; }
        for (auto& o : g_m) if (!o.dead) bodyStamp(g_occ, fl(o.x), fl(o.y), true);
        int n = fillCapsule(g_packX, g_packY, x, y, 5, g_dirt[m.team]);
        for (auto& o : g_m) if (!o.dead) bodyStamp(g_occ, fl(o.x), fl(o.y), false);
        g_dirt[m.team] -= n; if (n && g_tick % 4 == 0) sfx(S_PACK); g_packX = x; g_packY = y; break; }
    }
}
static void augerTick() {
    if (!g_auger.on) return;
    if (g_tick % 5 == 0) sfx(S_DRILL);
    debris(g_auger.x, g_auger.y, 9, 9, 1.8f); float nx = g_auger.x + g_auger.dx * 4, ny = g_auger.y + g_auger.dy * 4;
    g_dirt[g_team] = tmin(6000, g_dirt[g_team] + carveCapsule(g_auger.x, g_auger.y, nx, ny, 9)); g_auger.x = nx; g_auger.y = ny; g_auger.left -= 4;
    if (g_hard.get(fl(nx + g_auger.dx * 7), fl(ny + g_auger.dy * 7))) { sparks(nx, ny, 20, C(255, 232, 150)); sfx(S_BOUNCE, 1, 1.5f); g_auger.on = false; }
    if (g_auger.left <= 0 || ny > WH) g_auger.on = false;
}

static int moleAt(float x, float y, float r, int skip) { for (int i = 0; i < NM; i++) if (i != skip && !g_m[i].dead && dist(x, y, g_m[i].x, g_m[i].y) < r) return i; return -1; }
static void explode(const Proj& p) {
    switch (p.kind) {
    case W_TURNIP: blast(p.x, p.y, 31, 48, 5.2f); break;
    case W_ACORN: blast(p.x, p.y, 34, 50, 5.6f); break;
    case W_DRILL: blast(p.x, p.y, 28, 46, 5); break;
    case W_TNT: blast(p.x, p.y, 62, 78, 8.5f); break;
    case W_SEED: blast(p.x, p.y, 16, 16, 3); for (int i = 0; i < 6; i++) { Proj b = {}; b.kind = 100; b.x = p.x; b.y = p.y - 4; b.vx = (i - 2.5f) * 0.75f + rnd(-.2f, .2f); b.vy = rnd(-4.2f, -2.8f); b.owner = -1; b.fuse = 400; g_proj.push_back(b); } break;
    default: blast(p.x, p.y, 19, 22, 3.2f); break;
    }
}
// one tick of flight, shared by the game and the CPU's planning (which passes live = false and changes nothing).
// returns true when the shot is finished
static bool flyProj(Proj& p, bool live) {
    p.age++; if (--p.fuse <= 0) return true;
    bool contact = p.kind == W_TURNIP || p.kind == W_DRILL || p.kind == 100;
    if (p.drilling) {
        for (int k = 0; k < 2; k++) {
            p.x += p.vx * 1.3f; p.y += p.vy * 1.3f;
            if (g_hard.get(fl(p.x + p.vx * 4), fl(p.y + p.vy * 4)) || moleAt(p.x, p.y, 9, p.age < 14 ? p.owner : -1) >= 0) return true;
            if (live) { if (k == 0) debris(p.x, p.y, 6, 5, 1.3f); carveDisc(p.x, p.y, 5.5f); if (g_tick % 5 == 0 && !k) sfx(S_DRILL); }
        }
        return p.y > g_water;
    }
    p.vy += G_SHOT; if (p.kind == W_TURNIP) p.vx += g_wind * WIND_K;
    int n = tmax(1, (int)ceilf(tmax(fabsf(p.vx), fabsf(p.vy))));
    for (int i = 0; i < n; i++) {
        float ox = p.x, oy = p.y; p.x += p.vx / n; p.y += p.vy / n;
        if (contact && moleAt(p.x, p.y, 8, p.age < 12 ? p.owner : -1) >= 0) return true;
        if (!g_solid.get(fl(p.x), fl(p.y))) continue;
        if (p.kind == W_DRILL && !g_hard.get(fl(p.x), fl(p.y))) { float l = dist(0, 0, p.vx, p.vy); p.vx /= l; p.vy /= l; p.drilling = true; p.fuse = 75; return false; }
        if (contact) return true;
        float nx, ny; groundNormal(fl(p.x), fl(p.y), nx, ny); p.x = ox; p.y = oy;
        float vn = p.vx * nx + p.vy * ny, b = p.kind == W_TNT ? 0.1f : 0.52f; if (vn > 0) vn = -vn * 0.2f;
        float tx = p.vx - vn * nx, ty = p.vy - vn * ny, fr = p.kind == W_TNT ? 0.3f : 0.82f;
        if (live && fabsf(vn) > 0.8f) sfx(S_BOUNCE, tmin(1.f, fabsf(vn) * .3f));
        p.vx = tx * fr - vn * nx * b; p.vy = ty * fr - vn * ny * b; break;
    }
    return p.y > g_water + 20 || p.x < -300 || p.x > WW + 300;
}
static void tickProjs() {
    std::vector<Proj> now; now.swap(g_proj);
    for (auto& p : now) {
        bool done = flyProj(p, true); p.rot += p.vx * 0.09f;
        if (p.kind == W_TURNIP && p.age % 3 == 0) g_bits.push_back({ p.x, p.y, rnd(-.2f, .2f), rnd(-.4f, 0), 16, C(240, 236, 226), 2 });
        if ((p.kind == W_ACORN || p.kind == W_SEED || p.kind == W_TNT) && p.fuse % 60 == 0 && p.fuse) sfx(S_TICK);
        if (p.kind == W_TNT && p.age % 4 == 0) g_bits.push_back({ p.x + 7, p.y - 4, rnd(-.6f, .6f), rnd(-1.2f, -.2f), 12, C(255, 226, 120), 1 });
        if (!done) { g_proj.push_back(p); continue; }
        if (p.y > g_water) { sfx(S_SPLASH, .5f); continue; }
        if (p.x < -200 || p.x > WW + 200) continue;
        explode(p);
    }
}

// ---- the CPU ----
static struct { int st, t, tries, wep; float ang, pow; bool ready; float tx, ty; } g_ai;
static bool pathClear(float ax, float ay, float bx, float by) { float d = dist(ax, ay, bx, by); return rayGround(ax, ay, (bx - ax) / d, (by - ay) / d, d) < 0; }
static float shotScore(float x, float y, float r) {
    float best = 1e9f, bad = 0;
    for (auto& o : g_m) if (!o.dead) { float d = dist(x, y, o.x, o.y); if (o.team != g_team) best = tmin(best, d - (o.hp < 40 ? 4 : 0)); else if (d < r * 1.6f + 10) bad += (r * 1.6f + 10 - d) * (&o == &me() ? 3.f : 2.f); }
    return best + bad;
}
static float aiThink() {
    Mole& m = me(); float best = 1e9f; int nw = 0, ws[4]; ws[nw++] = W_TURNIP; ws[nw++] = W_ACORN; if (g_ammo[g_team][W_DRILL]) ws[nw++] = W_DRILL; if (g_ammo[g_team][W_SEED]) ws[nw++] = W_SEED;
    float keep = g_aim;
    for (int k = 0; k < nw; k++) for (int a = 0; a < 44; a++) for (int q = 1; q <= 9; q++) {
        float ang = a * TAU / 44, pw = q / 9.0f, v = shotSpeed(pw); Proj p = {}; p.kind = ws[k]; p.x = m.x + cosf(ang) * 8; p.y = m.y + sinf(ang) * 8; p.vx = cosf(ang) * v; p.vy = sinf(ang) * v; p.owner = g_act;
        if (g_solid.get(fl(p.x), fl(p.y))) { p.x = m.x; p.y = m.y; }
        p.fuse = p.kind == W_ACORN ? 180 : p.kind == W_SEED ? 150 : 700; while (!flyProj(p, false)); if (p.y > g_water) continue;
        float s = shotScore(p.x, p.y, p.kind == W_SEED ? 44 : 31) + (p.kind == W_ACORN ? 3 : p.kind == W_DRILL ? 5 : p.kind == W_SEED ? 6 : 0) + rnd(0, 6);
        if (s < best) { best = s; g_ai.wep = ws[k]; g_ai.ang = ang; g_ai.pow = pw; }
    }
    if (g_ammo[g_team][W_PEPPER]) for (auto& o : g_m) if (!o.dead && o.team != g_team && dist(m.x, m.y, o.x, o.y) < 170 && pathClear(m.x, m.y, o.x, o.y)) { best = 0; g_ai.wep = W_PEPPER; g_ai.ang = atan2f(o.y - m.y, o.x - m.x); g_ai.pow = 0; }
    g_ai.ang += rnd(-0.022f, 0.022f); g_ai.pow = tclamp(g_ai.pow + rnd(-0.014f, 0.014f), 0.1f, 1.f); g_aim = keep; return best;
}
static Input aiInput() {
    Input in; Mole& m = me(); g_ai.t++; float want = g_aim;
    if (g_phase == PH_RETREAT) { in.tx = g_mx; in.ty = g_my; return in; }
    switch (g_ai.st) {
    case 0: if (g_ai.t > 45 && m.ground) { float s = aiThink(); if (s < 24 || g_ai.tries >= 4) { g_ai.st = 2; if (s > 500) in.skip = true; } else {
                g_ai.st = 1; g_ai.tries++; float bd = 1e9f; for (auto& o : g_m) if (!o.dead && o.team != g_team) { float d = dist(m.x, m.y, o.x, o.y); if (d < bd) { bd = d; g_ai.tx = o.x; g_ai.ty = o.y; } } } g_ai.t = 0; }
            if (g_ai.t > 400) { g_ai.t = 46; g_ai.tries++; if (g_ai.tries > 6) in.skip = true; } break;
    case 1: in.dig = g_ai.t > 10; want = atan2f(g_ai.ty - m.y, g_ai.tx - m.x); if (g_ai.t > 200 || dist(m.x, m.y, g_ai.tx, g_ai.ty) < 60 || m.y > g_water - 40) { g_ai.st = 0; g_ai.t = 0; } break;
    case 2: want = g_ai.ang; in.sel = g_ai.wep; if (g_ai.t > 40) { g_ai.st = 3; g_ai.t = 0; g_aim = want; } break;
    case 3: want = g_ai.ang; if (g_ai.wep == W_PEPPER) in.press = g_ai.t % 40 == 1; else { in.press = g_ai.t == 1; in.fire = g_power < g_ai.pow || g_ai.t == 1; } break;
    }
    float a = g_ai.st == 3 ? want : g_aim + wrapAngle(want - g_aim) * 0.16f; in.tx = m.x + cosf(a) * 70; in.ty = m.y + sinf(a) * 70; return in;
}

// ---- turns ----
static int aliveOn(int t) { int n = 0; for (auto& m : g_m) n += !m.dead && m.team == t; return n; }
static int teamHp(int t) { int n = 0; for (auto& m : g_m) if (!m.dead && m.team == t) n += tmax(0, m.hp); return n; }
static void nextTurn() {
    g_rope.on = false; g_auger.on = false; g_charging = g_packing = false; g_shotsLeft = 0; int a = aliveOn(0), b = aliveOn(1);
    if (!a || !b) { g_phase = PH_OVER; g_winner = a ? 0 : b ? 1 : -1; g_pt = 0; sfx(S_WIN); return; }
    g_team ^= 1; int i = g_last[g_team]; do i = (i + 1) % PER_TEAM; while (g_m[g_team * PER_TEAM + i].dead);
    g_last[g_team] = i; g_act = g_team * PER_TEAM + i; g_round++; g_phase = PH_READY; g_pt = 0; g_turnT = TURN_TICKS; g_wind = rnd(-1, 1); if (g_ammo[g_team][g_wep] == 0) g_wep = W_TURNIP;
    if (g_round >= SUDDEN_ROUND) g_waterTo -= 26;
    g_aim = me().face > 0 ? -0.4f : PI + 0.4f; g_ai = {}; sfx(S_TURN);
}
static bool settled() {
    if (!g_proj.empty() || g_auger.on || fabsf(g_water - g_waterTo) > 1) return false;
    for (auto& m : g_m) if (!m.dead && (m.knock || !bodyHit(fl(m.x), fl(m.y) + 1))) return false; return true;
}
static bool g_dealt;
static void tickPhase(const Input& in) {
    g_pt++;
    switch (g_phase) {
    case PH_READY: if (g_pt > 70) { g_phase = PH_TURN; g_pt = 0; } break;
    case PH_TURN: if (--g_turnT <= 0 || in.skip) { g_phase = PH_SETTLE; g_pt = 0; g_charging = false; g_rope.on = false; } else if (g_turnT <= 300 && g_turnT % 60 == 0) sfx(S_TICK); break;
    case PH_RETREAT: if (g_pt > RETREAT_TICKS) { g_phase = PH_SETTLE; g_pt = 0; g_rope.on = false; } break;
    case PH_SETTLE:
        if ((g_pt > 20 && settled()) || g_pt > 1200) {
            bool any = false; for (auto& m : g_m) if (!m.dead && m.pend) { any = true; Pop p = { m.x, m.y - 24, 0, TEAM_COL[m.team] }; snprintf(p.s, sizeof p.s, "-%d", m.pend); g_pops.push_back(p); m.hp -= m.pend; m.pend = 0; }
            g_phase = PH_DAMAGE; g_pt = any ? 0 : 60; g_dealt = false;
        } break;
    case PH_DAMAGE:
        if (g_pt < 70) break;
        for (auto& m : g_m) if (!m.dead && m.hp <= 0) {   // one at a time
            m.dead = true; g_graves.push_back({ m.x, m.y, 0, m.team }); sfx(S_DIE); blast(m.x, m.y + 2, 17, 15, 3); g_phase = PH_SETTLE; g_pt = -30; return;
        }
        nextTurn(); break;
    }
}

static bool findSpot(uint32_t& s, bool under, int side, float& ox, float& oy) {
    for (int t = 0; t < 4000; t++) {
        int half = (WW - 480) / 2, x = 240 + side * half + (int)(frand(s) * half), top = g_surf[x], y = under ? top + 40 + (int)(frand(s) * 260) : top - 60;
        if (y > WH - 90 || bodyHit(x, y)) continue; while (y < WH - 80 && !bodyHit(x, y + 1)) y++;
        if (y >= WH - 80 || (under && y < top + 30)) continue; bool ok = true;
        for (auto& m : g_m) if (!m.dead && dist(m.x, m.y, (float)x, (float)y) < (t < 2000 ? 100 : 40)) ok = false;
        if (ok) { ox = x; oy = y; return true; }
    }
    return false;
}
static void newMatch(uint32_t seed, bool cpu0, bool cpu1) {
    genMap(seed); uint32_t s = seed * 7331u | 1; xrand(s); xrand(s); g_rng = seed * 48271u | 1;
    g_proj.clear(); g_bits.clear(); g_booms.clear(); g_pops.clear(); g_grubs.clear(); g_graves.clear(); g_cpu[0] = cpu0; g_cpu[1] = cpu1;
    g_water = g_waterTo = WH - 34; for (auto& m : g_m) m.dead = true;
    for (int i = 0; i < NM; i++) {
        // the two teams are mixed over both halves of the map, half of each starting underground
        Mole m = {}; m.team = i / PER_TEAM; m.name = MOLE_NAME[i]; m.hp = 100; m.dig = -1; bool under = (i & 1) != 0; int side = (i / 2 + m.team) & 1;
        if (!findSpot(s, under, side, m.x, m.y) && !findSpot(s, false, side, m.x, m.y)) { m.x = 300.f + i * 180; m.y = 20; }
        m.face = m.x < WW / 2 ? 1 : -1; g_m[i] = m;
    }
    for (int i = 0; i < 400 && g_grubs.size() < 9; i++) { int x = 220 + (int)(frand(s) * (WW - 440)), y = g_surf[x] + 40 + (int)(frand(s) * 280); if (y < WH - 90 && g_solid.countBox(x - 7, y - 5, 15, 11) == 165 && !g_hard.countBox(x - 9, y - 9, 19, 19)) g_grubs.push_back({ (float)x, (float)y, false }); }
    for (int t = 0; t < 2; t++) { memcpy(g_ammo[t], WAMMO, sizeof WAMMO); g_dirt[t] = 1500; g_last[t] = PER_TEAM - 1; }
    g_team = xrand(s) & 1; g_round = 0; g_wep = 0; g_act = 0; g_shake = 0; g_winner = -1; g_dugTotal = 0; nextTurn(); g_camX = me().x - W / 2; g_camY = me().y - H / 2;
}

static void tickGame(Input in) {
    g_tick++; bool act = canAct(); if (!act) in = Input();
    else if (g_cpu[g_team]) in = aiInput();
    if (act) {
        Mole& m = me(); g_mx = in.tx; g_my = in.ty; g_aim = atan2f(in.ty - m.y, in.tx - m.x);
        if (in.sel >= 0 && in.sel < WEAPONS && in.sel != g_wep && !g_charging && !g_shotsLeft) { g_wep = in.sel; g_packing = false; sfx(S_CLICK); }
        if (g_rope.on && in.jump) { g_rope.on = false; m.vy -= 1.2f; in.jump = false; }
        if (!in.dig && !in.mx && fabsf(cosf(g_aim)) > 0.1f && m.ground) m.face = cosf(g_aim) > 0 ? 1 : -1;
        useWeapon(in);
    }
    for (int i = 0; i < NM; i++) tickMole(i, in);
    augerTick(); tickProjs();
    if (g_water > g_waterTo) g_water = tmax(g_waterTo, g_water - 0.25f);
    for (auto& g : g_grubs) if (!g.gone) for (auto& m : g_m) if (!m.dead && dist(m.x, m.y, g.x, g.y) < 12) { g.gone = true; m.hp += 20; sfx(S_EAT); Pop p = { m.x, m.y - 24, 0, C(180, 236, 130), "+20" }; g_pops.push_back(p); break; }
    for (auto& g : g_graves) { if (!g_solid.get(fl(g.x), fl(g.y) + 7) && g.y < g_water) { g.vy += G_MOLE; for (int k = 0; k < (int)g.vy + 1 && !g_solid.get(fl(g.x), fl(g.y) + 7); k++) g.y += 1; } else g.vy = 0; }
    size_t n = 0; for (auto& b : g_bits) { b.x += b.vx; b.y += b.vy; if (b.vx || b.vy) b.vy += 0.09f; if (--b.life > 0 && !(b.vy > 0 && b.life < 60 && g_solid.get(fl(b.x), fl(b.y)))) g_bits[n++] = b; } g_bits.resize(n);
    n = 0; for (auto& b : g_booms) if (++b.t < 26) g_booms[n++] = b; g_booms.resize(n);
    n = 0; for (auto& p : g_pops) if (++p.t < 80) { p.y -= p.t < 40 ? 0.4f : 0.1f; g_pops[n++] = p; } g_pops.resize(n);
    g_shake *= 0.88f; tickPhase(in);
    // camera: shots first, then whoever is getting hurt, then the mole in charge
    float tx = me().x, ty = me().y - 10, k = 0.09f; bool human = act && !g_cpu[g_team];
    if (g_auger.on) { tx = g_auger.x; ty = g_auger.y; }
    else if (!g_proj.empty()) { tx = g_proj.back().x; ty = g_proj.back().y; k = 0.16f; }
    else if (human) { tx += (in.tx - g_camX - W / 2) * 0.55f; ty += (in.ty - g_camY - H / 2) * 0.55f; }
    else if (g_phase == PH_SETTLE || g_phase == PH_DAMAGE) for (auto& m : g_m) if (!m.dead && (m.pend || m.hp <= 0 || m.knock)) { tx = m.x; ty = m.y; break; }
    g_camX = tclamp(g_camX + (tx - W / 2 - g_camX) * k, -60.f, (float)WW - W + 60); g_camY = tclamp(g_camY + (ty - H / 2 - g_camY) * k, -260.f, (float)WH - H);
}

// ---- drawing ----
static int g_scrX, g_scrY; static bool g_help = false;
static void barBox(int x, int y, int w, int h) { rectFill(x, y, w, h, C(52, 36, 50)); rectLine(x, y, w, h, INK); rectFill(x + 1, y + 1, w - 2, 1, C(98, 70, 78)); }
static void drawWorld(float time) {
    int sx = fl(g_camX + sinf(time * 71) * g_shake), sy = fl(g_camY + cosf(time * 83) * g_shake); sy = tmin(sy, WH - H + 12); g_scrX = sx; g_scrY = sy;
    drawSky(sx, sy, time); drawGround(sx, sy, g_water, time);
    for (auto& g : g_grubs) if (!g.gone) for (int i = 0; i < 13; i++) { float x = g.x - 6 + i - sx, y = g.y + sinf(i * 0.7f + time * 5) * 2 - sy; rectFill(fl(x), fl(y) - 1, 1, 3, i % 4 == 3 ? C(206, 96, 116) : C(250, 154, 158)); pset(fl(x), fl(y) + 2, INK); pset(fl(x), fl(y) - 2, INK); }
    for (auto& g : g_graves) { int x = fl(g.x) - sx, y = fl(g.y) - sy; rectFill(x - 2, y - 6, 5, 14, INK); rectFill(x - 6, y - 3, 13, 5, INK); rectFill(x - 1, y - 5, 3, 12, C(214, 178, 128)); rectFill(x - 5, y - 2, 11, 3, C(236, 204, 156)); circleFill(x, y - 1, 2, TEAM_COL[g.team]); }
    if (g_rope.on) {
        g_rope.x.push_back(me().x); g_rope.y.push_back(me().y);
        for (size_t i = 1; i < g_rope.x.size(); i++) { float ax = g_rope.x[i - 1] - sx, ay = g_rope.y[i - 1] - sy, bx = g_rope.x[i] - sx, by = g_rope.y[i] - sy; lineThick(ax, ay, bx, by, 3, INK); lineThick(ax, ay, bx, by, 1.4f, C(212, 160, 100)); }
        g_rope.x.pop_back(); g_rope.y.pop_back(); circleFill(g_rope.x[0] - sx, g_rope.y[0] - sy, 2.6f, C(236, 204, 156));
    }
    bool act = canAct();
    for (int i = 0; i < NM; i++) {
        Mole& m = g_m[i]; if (m.dead) continue; bool a = i == g_act && act; float x = floorf(m.x) - sx, y = floorf(m.y) - sy;
        drawMole(x, y, m.face, m.ang, m.team, m.step, a && m.dig >= 0 ? m.dig : -1, g_aim, (g_tick + i * 53) % 190 < 6, m.flash > 4);
        if (a && m.dig < 0 && !(g_wep == W_ROPE && g_rope.on)) drawItem(g_wep, x + cosf(g_aim) * 10, y + 1 + sinf(g_aim) * 10, g_aim, (float)g_tick);
    }
    if (g_auger.on) drawItem(W_AUGER, g_auger.x - sx, g_auger.y - sy, atan2f(g_auger.dy, g_auger.dx), (float)g_tick);
    for (auto& p : g_proj) {
        float x = p.x - sx, y = p.y - sy;
        if (p.kind == 100) { circleFill(x, y, 3.2f, INK); circleFill(x, y, 2.2f, C(246, 226, 142)); }
        else drawItem(p.kind, x, y - (p.kind == W_TNT ? 2 : 0), p.kind == W_TNT ? 0 : p.kind == W_ACORN || p.kind == W_SEED ? p.rot : atan2f(p.vy, p.vx), (float)g_tick);
        if (p.kind == W_ACORN || p.kind == W_SEED || p.kind == W_TNT) textO(fl(x), fl(y) - 20, fmt("%d", (p.fuse + 59) / 60).c_str(), C(255, 240, 200));
        if (y < -4) { int ax = tclamp(fl(x), 8, W - 8); triFill(ax - 5, 26, ax + 5, 26, ax, 19, C(255, 240, 200)); }
    }
    for (auto& b : g_bits) rectFill(fl(b.x) - sx, fl(b.y) - sy, b.size, b.size, b.c);
    for (auto& b : g_booms) {
        float x = b.x - sx, y = b.y - sy, t = b.t / 26.f;
        if (b.t < 4) { circleFill(x, y, b.r * 1.08f, C(255, 250, 226)); continue; }
        for (int i = 0; i < 9; i++) { uint32_t h = hash2(i, (int)b.x); float a = (h & 1023) / 163.f, d = b.r * (0.25f + ((h >> 10) & 255) / 400.f) * (0.7f + t * 0.8f), r = b.r * (0.52f - t * 0.56f) * (0.7f + ((h >> 18) & 63) / 100.f); if (r > 0.6f) circleFill(x + cosf(a) * d, y + sinf(a) * d - t * 9, r, t < 0.34f ? C(255, 206, 84) : t < 0.55f ? C(240, 124, 54) : t < 0.75f ? C(122, 74, 84) : C(86, 58, 78)); }
        if (t < 0.5f) ring(x, y, b.r * (1 + t), 2, C(255, 240, 200));
    }
}
static void drawLabels() {
    for (int i = 0; i < NM; i++) {
        Mole& m = g_m[i]; if (m.dead) continue; int x = fl(m.x) - g_scrX, y = fl(m.y) - g_scrY; if (y > H - 36) continue; if (i == g_act && g_phase == PH_TURN && (g_charging || m.dig >= 0)) continue;
        textO(x, y - 23, fmt("%d", tmax(0, m.hp)).c_str(), TEAM_COL[m.team]); if (i != g_act || g_phase == PH_READY) textO(x, y - 35, m.name, C(250, 240, 222));
        if (i == g_act && g_phase == PH_READY) { int b = y - 46 - (int)(fabsf(sinf(g_tick * 0.1f)) * 6); triFill(x - 6, b, x + 6, b, x, b + 7, INK); triFill(x - 4, b + 1, x + 4, b + 1, x, b + 5, TEAM_COL[m.team]); }
    }
    for (auto& p : g_pops) textO(fl(p.x) - g_scrX, fl(p.y) - g_scrY, p.s, p.c);
}
static int slotX(int i) { return W / 2 - WEAPONS * 15 + i * 30; }
static void drawHud(int hoverX, int hoverY) {
    bool act = canAct(), human = act && !g_cpu[g_team];
    // team health
    for (int t = 0; t < 2; t++) {
        int x = t ? W - 158 : 8, w = tclamp(teamHp(t) * 150 / (PER_TEAM * 100), 0, 150); barBox(x, 18, 150, 9); if (w > 2) { int bx = t ? x + 150 - w : x; rectFill(bx + 1, 19, w - 2, 7, TEAM_DARK[t]); rectFill(bx + 1, 19, w - 2, 3, TEAM_COL[t]); }
        const char* n = TEAM_NAME[t]; text(t ? W - 8 - textW(n) : 8, 6, n, TEAM_COL[t]);
    }
    // clock and wind
    barBox(W / 2 - 62, 5, 124, 22); int secs = g_phase == PH_RETREAT ? (RETREAT_TICKS - g_pt + 59) / 60 : (g_turnT + 59) / 60;
    textC(W / 2 - 42, 12, fmt("%d", tmax(0, secs)).c_str(), g_phase == PH_RETREAT ? C(255, 140, 110) : secs <= 5 ? C(255, 110, 100) : C(255, 244, 220));
    int cx = W / 2 + 18, ww = (int)(fabsf(g_wind) * 36); rectFill(cx - 38, 12, 77, 9, INK); rectFill(cx, 11, 1, 11, C(230, 214, 196));
    for (int i = 2; i < ww; i++) { int ph = (i + (int)(g_tick / 3) * 7) & 7, h = 3; rectFill(g_wind > 0 ? cx + i : cx - i, 13 + 3 - h, 1, h * 2 + 1, ph < 3 ? C(236, 250, 250) : C(120, 184, 206)); }
    if (g_phase == PH_OVER) return;
    // weapons
    int y0 = H - 34;
    for (int i = 0; i < WEAPONS; i++) {
        int x = slotX(i); bool sel = i == g_wep, has = g_ammo[g_team][i] != 0; barBox(x, y0, 29, 29); if (sel) { rectFill(x + 1, y0 + 1, 27, 27, C(116, 78, 72)); rectLine(x, y0, 29, 29, C(255, 226, 150)); }
        drawItem(i, x + 15, y0 + 15, i == W_TNT || i == W_SEED || i == W_PACK ? 0 : -0.6f, 0); if (!has) rectBlend(x + 1, y0 + 1, 27, 27, C(40, 28, 42), 0.75f);
        glyphs(x + 3, y0 + 3, fmt("%d", i + 1).c_str(), sel ? C(255, 226, 150) : C(166, 140, 140), 1);
        if (g_ammo[g_team][i] > 0) { std::string s = fmt("%d", g_ammo[g_team][i]); text(x + 27 - textW(s.c_str()), y0 + 18, s.c_str(), C(255, 250, 230)); }
    }
    int show = g_wep; for (int i = 0; i < WEAPONS; i++) if (hoverX >= slotX(i) && hoverX < slotX(i) + 29 && hoverY >= y0) show = i;
    textO(W / 2, y0 - 13, WNAME[show], C(255, 244, 220));
    // earth in the bag
    barBox(8, H - 16, 150, 11); int dw = g_dirt[g_team] * 148 / 6000; rectFill(9, H - 15, dw, 9, C(150, 97, 62)); rectFill(9, H - 15, dw, 3, C(190, 134, 88)); text(8, H - 28, "Dirt", C(236, 204, 156));
    // small map: each dot is a 16x16 block, brightness from its popcount
    int mx0 = W - 128, my0 = H - 53; barBox(mx0 - 2, my0 - 2, 124, 49);
    for (int j = 0; j < 45; j++) for (int i = 0; i < 120; i++) {
        int n = popc(g_solid.get64(i * 16, j * 16 + 3) & 0xFFFF) + popc(g_solid.get64(i * 16, j * 16 + 11) & 0xFFFF); bool back = g_back.get(i * 16 + 8, j * 16 + 8);
        u32 c = n > 24 ? C(158, 106, 68) : n > 10 ? C(116, 76, 58) : j * 16 + 8 > g_water ? C(60, 130, 170) : back ? C(66, 42, 54) : C(136, 182, 200); if (n > 10 && g_hard.get(i * 16 + 8, j * 16 + 8)) c = C(120, 126, 148); FB[(my0 + j) * W + mx0 + i] = c;
    }
    for (int i = 0; i < NM; i++) if (!g_m[i].dead) { int x = mx0 + tclamp((int)g_m[i].x / 16, 1, 118), y = my0 + tclamp((int)g_m[i].y / 16, 1, 43); rectFill(x - 1, y - 1, 3, 3, INK); rectFill(x - (i == g_act), y - (i == g_act), i == g_act ? 3 : 1, i == g_act ? 3 : 1, i == g_act && (g_tick / 12 & 1) ? C(255, 255, 255) : TEAM_COL[g_m[i].team]); }
    Mole& m = me();
    if (act && !m.dead) {
        float x = m.x - g_scrX, y = m.y - g_scrY, c = cosf(g_aim), s = sinf(g_aim);
        if (g_charging) for (int i = 0; i < 16 * g_power; i++) circleFill(x + c * (16 + i * 4), y + s * (16 + i * 4), 1.5f + i * 0.32f, C(255, 236 - i * 11, 120 - i * 4));
        if (human) {
            float mx = g_mx - g_scrX, my = g_my - g_scrY;
            if (g_wep == W_PACK) { for (int i = 0; i < 60; i++) pset(fl(x + cosf(i * TAU / 60) * REACH), fl(y + sinf(i * TAU / 60) * REACH), C(255, 236, 190)); float d = dist(mx, my, x, y), k = d > REACH ? REACH / d : 1; ring(x + (mx - x) * k, y + (my - y) * k, 6, 1.2f, C(255, 236, 190)); }
            if (g_wep == W_AUGER && !g_auger.on) for (int i = 14; i < 190; i += 7) rectFill(fl(x + c * i), fl(y + s * i), 2, 2, C(255, 236, 190));
            if (g_wep == W_ROPE && !g_rope.on) { float t = rayGround(m.x + c * 7, m.y + s * 7, c, s, ROPE_MAX); if (t > 0) { for (float i = 14; i < t + 7; i += 9) pset(fl(x + c * i), fl(y + s * i), C(255, 236, 190)); ring(x + c * (t + 7), y + s * (t + 7), 4, 1.2f, C(180, 236, 130)); } }
        }
    }
    if (g_phase == PH_READY) {
        std::string s = fmt("%s's turn", me().name); textO(W / 2, 52, s.c_str(), TEAM_COL[g_team], 2);
        if (g_round >= SUDDEN_ROUND) textO(W / 2, 78, "The ground water is rising!", C(150, 226, 240));
    }
}
static void drawCursor(int x, int y) {
    for (int p = 0; p < 2; p++) { u32 c = p ? C(255, 250, 230) : INK; int o = p ? 0 : 1; rectFill(x - 7 - o, y - o, 5 + 2 * o, 1 + 2 * o, c); rectFill(x + 3 - o, y - o, 5 + 2 * o, 1 + 2 * o, c); rectFill(x - o, y - 7 - o, 1 + 2 * o, 5 + 2 * o, c); rectFill(x - o, y + 3 - o, 1 + 2 * o, 5 + 2 * o, c); }
}
