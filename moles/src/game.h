#pragma once
// The rules: one mole, its weapons and tools, and what lives in the caves. Everything runs in real time, 60 ticks a second.
static float G_MOLE = 0.18f;   // the archipelago changes it
static const float ROPE_MAX = 280, G_SHOT = 0.12f, REACH = 110;
static const int DIRT_MAX = 6000;

struct Mole { float x, y, vx, vy; int hp, face; bool ground, knock, dead; float step, dig, ang, walk; int flash, inv; };
struct Proj { int kind; float x, y, vx, vy, rot; int age, fuse; bool drilling; int owner, id; };   // kind: a weapon, or 100 for a bomblet; owner, id: only in the archipelago
struct Bit { float x, y, vx, vy; int life; u32 c; int size; };
struct Boom { float x, y, r; int t; };
struct Pop { float x, y; int t; u32 c; char s[24]; };
struct Grub { float x, y, vy; bool loose, gone; int heal; };
struct Crate { float x, y, vy; bool open; };
struct Spit { float x, y, vx, vy; int life; };
enum { IDLE, ALERT, HUNT };
struct Enemy { int kind, cave; float x, y, vx, vy, hx, hy; int hp, state, t, face, cool, flash, stun, leap; bool hang; float ang, step, thread; int run, think, stand, burst, hut, out; bool jet, sees; };   // from run on: humans. hut: which one it is in, from 1; out: when it comes out
struct Camp { float x, y; }; struct Hut { float x, y; int hp, look, shake; };   // a tent and a fire; a hut, 15x11 around its middle
struct Shot { static const int TRAIL = 14; int kind; float x, y, vx, vy, ang, ph; int age, life, jink; float tx[TRAIL], ty[TRAIL]; };   // what humans shoot
struct Kind { const char* name; int hp, hw, hh, dmg; float speed; };
static const Kind EK[KINDS] = { { "Beetle", 30, 6, 4, 9, 0.95f }, { "Bat", 18, 4, 4, 7, 1.8f }, { "Bone Spider", 38, 6, 5, 8, 0.8f }, { "Weasel", 110, 6, 5, 18, 1.3f }, { "Rocketeer", 5, 1, 2, 3, 0.3f }, { "Grenadier", 5, 1, 2, 7, 0.34f }, { "Gunner", 5, 1, 2, 1, 0.32f } };
struct Input { int mx = 0; bool up = false, down = false, jump = false, fire = false, press = false, release = false, dig = false, alt = false; float tx = 0, ty = 0; int sel = -1; };

static Mole g_me0, *g_meP = &g_me0;
#define g_me (*g_meP)   // in the archipelago: one of the players in match.h
static float g_homeX, g_homeY;
static std::vector<Enemy> g_en; static std::vector<Proj> g_proj; static std::vector<Bit> g_bits; static std::vector<Boom> g_booms; static std::vector<Pop> g_pops;
static std::vector<Grub> g_grubs; static std::vector<Crate> g_crates; static std::vector<Spit> g_spits; static std::vector<Shot> g_shots; static std::vector<Camp> g_camps; static std::vector<Hut> g_huts;
static int swatShots(float x, float y, float r); static bool hitHut(float x, float y, int dmg); static void breakHut(int i);
static int g_ammo[WEAPONS], g_cool[WEAPONS], g_dirt, g_wep, g_tick, g_deadT, g_found, g_cleared, g_kills, g_msgT, g_lastReveal; static char g_msg[64];
static float g_aim, g_power, g_camX, g_camY, g_shake, g_mx, g_my;   // g_mx, g_my: where the mole points, in the world
static bool g_charging, g_spent, g_packing; static float g_packX, g_packY;
static struct { bool on; float len; std::vector<float> x, y, side; } g_rope;
static struct { bool on; float x, y, dx, dy, left; } g_auger;
static int g_dugTotal;

static inline int fl(float v) { return (int)floorf(v); }
static float dist(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
static bool pathClear(float ax, float ay, float bx, float by) { float d = dist(ax, ay, bx, by); return d < 1 || rayGround(ax, ay, (bx - ax) / d, (by - ay) / d, d) < 0; }
static void say(const char* s) { snprintf(g_msg, sizeof g_msg, "%s", s); g_msgT = 150; }
static void pop(float x, float y, u32 c, const char* s) { Pop p = { x, y, 0, c, "" }; snprintf(p.s, sizeof p.s, "%s", s); g_pops.push_back(p); }

static void debris(float x, float y, float r, int n, float sp) {
    for (int i = 0; i < n && g_bits.size() < 900; i++) {
        float a = rnd(0, TAU), d = sqrtf(rnd()) * r; int px = fl(x + cosf(a) * d), py = fl(y + sinf(a) * d);
        if (!g_solid.get(px, py) || g_hard.get(px, py)) continue;
        float v = rnd(0.3f, 1) * sp; g_bits.push_back({ (float)px, (float)py, cosf(a) * v, sinf(a) * v - sp * 0.5f, 40 + (int)rnd(0, 50), g_col[py][wrapX(px)], rnd() < 0.3f ? 2 : 1 });
    }
}
static void sparks(float x, float y, int n, u32 c) { for (int i = 0; i < n; i++) g_bits.push_back({ x, y, rnd(-1.6f, 1.6f), rnd(-2.2f, 0.4f), 12 + (int)rnd(0, 14), c, 1 }); }

static void hurtMe(int d) {
    Mole& m = g_me; if (m.dead || d <= 0 || g_isles) return; m.hp -= d; m.flash = 8; sfx(S_HURT, .8f); pop(m.x, m.y - 20, PINK, fmt("-%d", d).c_str());
    if (m.hp <= 0) { m.hp = 0; m.dead = true; g_deadT = 0; g_rope.on = g_auger.on = g_charging = g_packing = false; sfx(S_DIE); g_shake = 8; for (int i = 0; i < 40; i++) g_bits.push_back({ m.x, m.y, rnd(-2, 2), rnd(-3.4f, 0), 60, i % 3 ? BLUE : PEACH, 2 }); }
}
// Weapons and digging are paid for with health. That can't kill you: a shot you can't afford doesn't happen, and digging is free at 1
static bool canPay(int w) { return g_me.hp > WCOST[w]; }
static bool pay(int w) { if (!canPay(w)) return false; g_me.hp -= WCOST[w]; return true; }
static void bite(int d, float fromX) {   // contact and spit: a moment of safety after each
    Mole& m = g_me; if (m.inv || m.dead) return; m.inv = 42; hurtMe(d); g_shake = tmax(g_shake, 4.f); if (!g_rope.on) { m.vx = m.x >= fromX ? 2.1f : -2.1f; m.vy = -1.7f; m.knock = true; m.ground = false; }
}
static void wakeCave(int c) { for (auto& e : g_en) if (e.cave == c && e.state == IDLE && e.hp > 0) { e.state = ALERT; e.t = -(int)rnd(0, e.kind >= ENEMIES ? 50.f : 14.f); } }
static void hurtEnemy(Enemy& e, int d, float kx, float ky) {
    if (e.hp <= 0 || d <= 0) return; e.hp -= d; e.flash = 6; e.hang = false; float w = e.kind == E_WEASEL ? 0.35f : 1; e.vx += kx * w; e.vy += ky * w; e.stun = tmax(e.stun, (int)(12 * w)); e.leap = 0;
    if (e.state == IDLE) wakeCave(e.cave); if (e.hp > 0) { sfx(S_BOUNCE, .8f, .7f); return; }
    static const u32 GORE[ENEMIES] = { MINT, ORCHID, CREAM, PEACH };
    g_kills++; if (e.kind >= ENEMIES) { sfx(S_DIE, .3f, 2.6f); if (e.jet) { g_booms.push_back({ e.x, e.y, 6, 0 }); sfx(S_BOOM, .3f, 1.8f); sparks(e.x, e.y, 10, YELLOW); } for (int i = 0; i < 9; i++) g_bits.push_back({ e.x + rnd(-1, 1), e.y + rnd(-2, 2), rnd(-.7f, .7f) + kx * .15f, rnd(-1.3f, .1f), 40 + (int)rnd(0, 40), i % 3 ? PINK : CREAM, 1 }); }   // humans leave nothing behind
    else { sfx(S_DIE, .7f, e.kind == E_WEASEL ? .7f : 1.5f); for (int i = 0; i < 26; i++) g_bits.push_back({ e.x + rnd(-5, 5), e.y + rnd(-4, 4), rnd(-1.8f, 1.8f) + kx * .3f, rnd(-2.6f, .4f), 50 + (int)rnd(0, 40), i % 4 ? GORE[e.kind] : PINK, i % 3 ? 1 : 2 });
    if (e.kind == E_WEASEL || rnd() < 0.34f) g_grubs.push_back({ e.x, e.y, -1.5f, true, false, e.kind == E_WEASEL ? 40 : 12 }); }
    Cave& c = g_caves[e.cave]; if (--c.left == 0) { g_cleared++; say(g_cleared == (int)g_caves.size() ? "Every cave is clear. The hill is yours!" : "Cave cleared"); sfx(S_WIN, .6f); }
}
static int enemyAt(float x, float y, float r) { for (size_t i = 0; i < g_en.size(); i++) if (g_en[i].hp > 0 && !g_en[i].hut && dist(x, y, g_en[i].x, g_en[i].y) < r + EK[g_en[i].kind].hw - 3) return (int)i; return -1; }

static void blast(float x, float y, float r, float dmg, float push) {
    debris(x, y, r, (int)(r * r * 0.12f), 1.5f + r * 0.05f);
    carveDisc(x, y, r); burnDisc(x, y, r + 4); lightDisc(x, y, r + 24);
    g_booms.push_back({ x, y, r, 0 }); g_shake = tmin(14.f, g_shake + r * 0.2f); sfx(r > 40 ? S_BIGBOOM : S_BOOM, tclamp(r / 32, .35f, 1.f), tclamp(30 / r, .7f, 1.8f));
    float R = r * 1.6f + 8; auto hit = [&](float px, float py, float& dx, float& dy) { float d = dist(px, py, x, y); if (d >= R) return 0.f; dx = d > 0.5f ? (px - x) / d : 0; dy = d > 0.5f ? (py - y) / d : -1; return tmin(1.f, (1 - d / R) * 1.35f); };
    float dx, dy, k; Mole& m = g_me; swatShots(x, y, R); for (size_t i = 0; i < g_huts.size(); i++) if (dist(g_huts[i].x, g_huts[i].y, x, y) < R + 5) breakHut((int)i);
    if (!m.dead && (k = hit(m.x, m.y, dx, dy)) > 0) { m.vx += dx * push * k; m.vy += dy * push * k - push * 0.35f * k; m.knock = true; m.ground = false; g_rope.on = false; hurtMe((int)(dmg * 0.45f * k + 0.5f)); }
    for (size_t i = 0; i < g_en.size(); i++) if (g_en[i].hp > 0 && (k = hit(g_en[i].x, g_en[i].y, dx, dy)) > 0) hurtEnemy(g_en[i], (int)(dmg * k + 1), dx * push * k * .7f, (dy - 0.35f) * push * k * .7f);
}

// Moves the mole with its 13x13 bitmap, one pixel at a time. Bits of the result: 1 hit sideways, 2 hit up or down.
static int moveMole(Mole& m, float dx, float dy) {
    int n = tmax(1, (int)ceilf(tmax(fabsf(dx), fabsf(dy)))), hit = 0; dx /= n; dy /= n;
    for (int i = 0; i < n; i++) {
        if (!(hit & 1) && dx) { if ((!g_isles && (m.x + dx < 12 || m.x + dx > WW - 12)) || bodyHit(fl(m.x + dx), fl(m.y))) hit |= 1; else m.x += dx; }
        if (!(hit & 2) && dy) { if (bodyHit(fl(m.x), fl(m.y + dy))) hit |= 2; else m.y += dy; }
    }
    return hit;
}
static void walkMole(Mole& m, int dir) {
    m.face = dir; m.walk += 1.25f;
    while (m.walk >= 1) {
        m.walk -= 1; int ix = fl(m.x) + dir, iy = fl(m.y), up = 0; if (!g_isles && (ix < 12 || ix > WW - 12)) return; while (up <= 5 && bodyHit(ix, iy - up)) up++;
        if (up > 5) return;
        m.x += dir; m.y -= up; m.step += 0.22f;
        if (!up) for (int d = 0; d < 5 && !bodyHit(ix, fl(m.y) + 1); d++) m.y += 1;
        if (!bodyHit(ix, fl(m.y) + 1)) { m.ground = false; m.vx = dir * 1.1f; return; }
    }
}

// ---- the rope: a list of anchors; the line wraps around whatever corner gets in its way ----
static void ropeShoot(Mole& m) {
    float c = cosf(g_aim), s = sinf(g_aim), t = rayGround(m.x + c * 7, m.y + s * 7, c, s, ROPE_MAX); sfx(S_ROPE);
    if (t < 0) { for (int i = 0; i < 10; i++) g_bits.push_back({ m.x + c * i * 20, m.y + s * i * 20, 0, 0, 10, CREAM, 1 }); return; }
    g_rope.on = true; g_rope.x = { m.x + c * (t + 8) }; g_rope.y = { m.y + s * (t + 8) }; g_rope.side = { 0 }; g_rope.len = t + 7; m.ground = false; m.knock = false;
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
        float pull = tmin(d - g_rope.len, 3.f); nx = m.x + m.vx - ux * pull; ny = m.y + m.vy - uy * pull;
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
    int n = carveDisc(hx, hy, 8.7f); g_dirt = tmin(DIRT_MAX, g_dirt + n); g_dugTotal += n;
    static int strokes; if (n && ++strokes >= DIG_STROKE) { strokes = 0; if (m.hp > 1) m.hp--; }
    if (n && g_tick % 7 == 0) sfx(S_DIG);
    if (!n && g_tick % 9 == 0 && g_hard.countBox(fl(hx) - 6, fl(hy) - 6, 13, 13)) { sparks(hx + c * 5, hy + s * 5, 4, YELLOW); sfx(S_BOUNCE, .5f, 1.6f); }
    if (g_tick % 10 == 0) { int e = enemyAt(m.x + c * 13, m.y + s * 13, 11); if (e >= 0) hurtEnemy(g_en[e], 8, c * 1.8f, s * 1.8f - .6f); hitHut(m.x + c * 13, m.y + s * 13, 4); }   // claws hurt
    swatShots(m.x + c * 13, m.y + s * 13, 9);
    m.dig += 0.09f; m.face = c >= 0 ? 1 : -1;
    // paws only hold on to earth: at the sides or above when climbing, anywhere otherwise
    if (g_solid.countBox(ix - 10, iy - 10, 21, s < -0.3f ? 14 : 21) == 0) return;
    handled = true; m.vx = m.vy = 0; float sp = n > 0 ? 1.1f : 1.45f, ox = m.x, oy = m.y; moveMole(m, c * sp, s * sp);
    // stopped by a rock: feel for the nearer way around it and shuffle sideways
    if ((m.x - ox) * c + (m.y - oy) * s < 0.3f) for (int k = 1; k <= 16; k++) {
        int side = 0; for (int q = -1; q <= 1; q += 2) if (!side && !bodyHit(fl(m.x - s * k * q + c * 2), fl(m.y + c * k * q + s * 2), g_hard)) side = q;
        if (!side) continue; carveDisc(m.x - s * side, m.y + c * side, 8.7f); moveMole(m, -s * side, c * side); break;
    }
    m.ground = bodyHit(fl(m.x), fl(m.y) + 1);
    m.ang = m.face > 0 ? g_aim : (g_aim > 0 ? PI - g_aim : -PI - g_aim); m.ang = tclamp(m.ang, -1.45f, 1.45f);
}

static void tickMole(const Input& in) {
    Mole& m = g_me; if (m.flash) m.flash--; if (m.inv) m.inv--; if (m.dead) return;
    if (in.dig && !g_rope.on && !(m.knock && m.inv > 30)) { bool h = false; digTick(m, h); if (h) { m.knock = false; return; } } else m.dig = -1;
    if (g_rope.on) { m.dig = -1; ropeTick(m, in); return; }
    if (m.dig < 0) m.ang *= 0.7f;
    m.ground = bodyHit(fl(m.x), fl(m.y) + 1);
    if (m.ground && !m.knock && m.vy >= 0) {
        m.vx = m.vy = 0;
        if (in.jump) { m.vy = -3.7f; m.vx = in.mx * 1.7f; m.ground = false; sfx(S_JUMP); }
        else if (in.mx) { walkMole(m, in.mx); return; }
        else { m.step = 0; return; }
    }
    m.step = 0; m.vy = tmin(m.vy + G_MOLE, 11.f); if (in.mx && !m.knock) m.vx = tclamp(m.vx + in.mx * 0.09f, -2.4f, 2.4f);
    float sx = m.vx, sy = m.vy; int hit = moveMole(m, m.vx, m.vy);
    if (hit & 1) m.vx = -sx * 0.4f;
    if (hit & 2) {
        if (sy > 8.f) hurtMe((int)((sy - 8.f) * 9) + 3);
        if (sy > 1.5f) sfx(S_LAND, tmin(1.f, sy / 6));
        m.vy = 0; if (sy > 0) { m.vx = 0; m.knock = false; }
    }
}

// ---- shots ----
static float shotSpeed(float p) { return 1.6f + p * 9.4f; }
// Theme 1: the spider shoots out of its eye sockets. Both eyes look at the cursor; while it hangs, the first follows the web.
static int g_eye;   // the one that fires next
static float eyeAim(int i, float& ex, float& ey) {
    // the centipede has one mouth instead, and hangs by its neck
    Mole& m = g_me; if (!g_hero) eyeAt(i, m.x, m.y, m.face, m.ang, ex, ey); else if (!i && g_rope.on) { ex = m.x; ey = m.y - 2; } else mouthAt(m.x, m.y, g_aim, ex, ey); float d = tmax(dist(m.x, m.y, g_mx, g_my), 60.f), tx = m.x + cosf(g_aim) * d, ty = m.y + sinf(g_aim) * d;
    if (!i && g_rope.on) { tx = g_rope.x.back(); ty = g_rope.y.back(); } return atan2f(ty - ey, tx - ex);
}
// Where a shot leaves eye i, and its direction. With the eye pressed into the earth it is the last free spot on the way there
static float muzzle(int i, float& x, float& y) {
    float ex, ey, a = eyeAim(i, ex, ey), px = g_me.x, py = g_me.y; x = px; y = py;
    for (int k = 1; k <= 20; k++) { float u = lerpf(px, ex, k / 20.f), v = lerpf(py, ey, k / 20.f); if (g_solid.get(fl(u), fl(v))) return a; x = u; y = v; }
    return a;
}
static float fireEye(float& x, float& y) { int i = g_rope.on ? 1 : g_eye; float a = muzzle(i, x, y); g_kick[i] = 1; g_eye ^= 1; return a; }
static void launch(int kind, float p) {
    Mole& m = g_me; float a = g_aim, mx = m.x + cosf(a) * 8, my = m.y + sinf(a) * 8; if (g_theme) a = fireEye(mx, my); float c = cosf(a), s = sinf(a), v = shotSpeed(p);
    Proj q = {}; q.kind = kind; q.x = mx; q.y = my; q.vx = c * v; q.vy = s * v; q.fuse = kind == W_ACORN ? 120 : kind == W_SEED ? 100 : kind == W_TNT ? 180 : 1200;
    if (g_solid.get(fl(q.x), fl(q.y))) { q.x = m.x; q.y = m.y; }
    g_proj.push_back(q); sfx(S_SHOOT, 1, kind == W_DRILL ? .7f : 1.f);
}
static void pepper() {
    Mole& m = g_me; sfx(S_SHOTGUN, .8f); g_shake = tmax(g_shake, 2.5f);
    float ox[2], oy[2], oa[2]; if (g_theme) for (int i = 0; i < 2; i++) { oa[i] = muzzle(i && !g_rope.on ? 0 : 1, ox[i], oy[i]); g_kick[i && !g_rope.on ? 0 : 1] = 1; }   // both eyes at once
    for (int k = 0; k < 5; k++) {
        float a = (g_theme ? oa[k & 1] : g_aim) + (k - 2) * 0.05f + rnd(-.015f, .015f), c = cosf(a), s = sinf(a), x = g_theme ? ox[k & 1] : m.x + c * 6, y = g_theme ? oy[k & 1] : m.y + s * 6;
        for (float t = 0; t < 230; t += 1) {
            x += c; y += s; if ((int)t % 16 == k) g_bits.push_back({ x, y, c * 0.4f, s * 0.4f, 7, YELLOW, 1 }); swatShots(x, y, 3.5f);
            int who = enemyAt(x, y, 6); if (who >= 0) { hurtEnemy(g_en[who], 5, c * 0.7f, s * 0.7f - 0.2f); break; } if (g_theme && hitHut(x, y, 1)) break;
            if (g_solid.get(fl(x), fl(y))) { debris(x, y, 5, 8, 1.6f); carveDisc(x, y, 3.5f); lightDisc(x, y, 22); burnDisc(x, y, 5); break; }
        }
    }
}
#include "acid.h"
static void useWeapon(const Input& in) {
    Mole& m = g_me; int& am = g_ammo[g_wep]; if (!in.fire) g_spent = false;
    if (!am || !canPay(g_wep)) { g_charging = false; if (in.press) { sfx(S_BOUNCE, .5f, .5f); pop(m.x, m.y - 20, CREAM, am ? "too weak" : "empty"); } return; }
    switch (g_wep) {
    case W_ACID: if (in.press && !g_cool[W_ACID]) { pay(W_ACID); startSpray(); g_cool[W_ACID] = WCOOL[W_ACID]; } break;
    case W_TURNIP: case W_ACORN: case W_DRILL: case W_SEED:
        if (in.fire && !g_charging && !g_spent && !g_cool[g_wep]) { g_charging = true; g_power = 0; }
        if (g_charging) { g_power += 1 / 45.f; if (in.release || !in.fire || g_power >= 1) { g_charging = false; g_spent = in.fire; pay(g_wep); launch(g_wep, tclamp(g_power, 0.12f, 1.f)); if (am > 0) am--; g_cool[g_wep] = WCOOL[g_wep]; } }
        break;
    case W_PEPPER: if (in.fire && !g_cool[g_wep]) { pay(g_wep); pepper(); g_cool[g_wep] = WCOOL[g_wep]; } break;
    case W_TNT: if (in.press && !g_cool[g_wep]) { pay(W_TNT); launch(W_TNT, 0); am--; g_cool[g_wep] = WCOOL[g_wep]; } break;
    case W_AUGER: if (in.press && !g_auger.on) { pay(W_AUGER); float x = m.x, y = m.y, a = g_theme ? fireEye(x, y) : g_aim; g_auger = { true, x, y, cosf(a), sinf(a), 190 }; am--; } break;
    case W_ROPE: if (in.press) { if (g_rope.on) g_rope.on = false; else { ropeShoot(m); if (g_theme) g_kick[0] = 1; } } break;
    case W_PACK: {
        if (!in.fire) { g_packing = false; break; }
        float d = dist(in.tx, in.ty, m.x, m.y), k = d > REACH ? REACH / d : 1, x = m.x + (in.tx - m.x) * k, y = m.y + (in.ty - m.y) * k;
        if (!g_packing) { g_packX = x; g_packY = y; g_packing = true; }
        auto stamp = [&](bool on) { bodyStamp(g_occ, fl(m.x), fl(m.y), on); if (g_theme && g_hero) for (int i = 1; i < SEGS; i++) bodyStamp(g_occ, fl(g_body.s[i].x), fl(g_body.s[i].y), on); for (auto& e : g_en) if (e.hp > 0) bodyStamp(g_occ, fl(e.x), fl(e.y), on); };
        stamp(true); int n = fillCapsule(g_packX, g_packY, x, y, 5, g_dirt); stamp(false);
        g_dirt -= n; if (n && g_tick % 4 == 0) sfx(S_PACK); g_packX = x; g_packY = y; break; }
    }
}
static void augerTick() {
    if (!g_auger.on) return;
    if (g_tick % 5 == 0) sfx(S_DRILL);
    debris(g_auger.x, g_auger.y, 9, 9, 1.8f); float nx = g_auger.x + g_auger.dx * 4, ny = g_auger.y + g_auger.dy * 4;
    g_dirt = tmin(DIRT_MAX, g_dirt + carveCapsule(g_auger.x, g_auger.y, nx, ny, 9)); lightDisc(nx, ny, 28); g_auger.x = nx; g_auger.y = ny; g_auger.left -= 4;
    if (g_tick % 3 == 0) { int e = enemyAt(nx, ny, 12); if (e >= 0) hurtEnemy(g_en[e], 14, g_auger.dx * 2, g_auger.dy * 2 - .5f); hitHut(nx, ny, 9); }
    if (g_hard.get(fl(nx + g_auger.dx * 7), fl(ny + g_auger.dy * 7))) { sparks(nx, ny, 20, YELLOW); sfx(S_BOUNCE, 1, 1.5f); g_auger.on = false; }
    if (g_auger.left <= 0) g_auger.on = false;
}
static void explode(const Proj& p) {
    switch (p.kind) {
    case W_TURNIP: blast(p.x, p.y, 28, 46, 4.6f); break;
    case W_ACORN: blast(p.x, p.y, 34, 58, 5.2f); break;
    case W_DRILL: blast(p.x, p.y, 28, 60, 5); break;
    case W_TNT: blast(p.x, p.y, 62, 130, 8.f); break;
    case W_SEED: blast(p.x, p.y, 16, 22, 3); for (int i = 0; i < 6; i++) { Proj b = {}; b.kind = 100; b.x = p.x; b.y = p.y - 4; b.vx = (i - 2.5f) * 0.75f + rnd(-.2f, .2f); b.vy = rnd(-4.2f, -2.8f); b.fuse = 400; g_proj.push_back(b); } break;
    default: blast(p.x, p.y, 19, 32, 3.2f); break;
    }
}
static void tickIsles(Input in); static void fxTick(); static void newIsles(uint32_t seed);   // isleplay.h, match.h
static bool flyProj(Proj& p) {   // true when the shot is finished
    p.age++; if (--p.fuse <= 0) return true;
    bool contact = p.kind == W_TURNIP || p.kind == W_DRILL || p.kind == 100;
    if (p.drilling) {
        for (int k = 0; k < 2; k++) {
            p.x += p.vx * 1.3f; p.y += p.vy * 1.3f;
            if (g_hard.get(fl(p.x + p.vx * 4), fl(p.y + p.vy * 4)) || enemyAt(p.x, p.y, 9) >= 0) return true;
            if (k == 0) debris(p.x, p.y, 6, 5, 1.3f); carveDisc(p.x, p.y, 5.5f); lightDisc(p.x, p.y, 24); if (g_tick % 5 == 0 && !k) sfx(S_DRILL);
        }
        return false;
    }
    p.vy += G_SHOT; int n = tmax(1, (int)ceilf(tmax(fabsf(p.vx), fabsf(p.vy))));
    for (int i = 0; i < n; i++) {
        float ox = p.x, oy = p.y; p.x += p.vx / n; p.y += p.vy / n;
        if (contact && (enemyAt(p.x, p.y, 8) >= 0 || swatShots(p.x, p.y, 7) || hitHut(p.x, p.y, 1))) return true;
        if (!g_solid.get(fl(p.x), fl(p.y))) continue;
        if (p.kind == W_DRILL && !g_hard.get(fl(p.x), fl(p.y))) { float l = dist(0, 0, p.vx, p.vy); p.vx /= l; p.vy /= l; p.drilling = true; p.fuse = 75; return false; }
        if (contact) return true;
        float nx, ny; groundNormal(fl(p.x), fl(p.y), nx, ny); p.x = ox; p.y = oy;
        float vn = p.vx * nx + p.vy * ny, b = p.kind == W_TNT ? 0.1f : 0.52f; if (vn > 0) vn = -vn * 0.2f;
        float tx = p.vx - vn * nx, ty = p.vy - vn * ny, fr = p.kind == W_TNT ? 0.3f : 0.82f;
        if (fabsf(vn) > 0.8f) sfx(S_BOUNCE, tmin(1.f, fabsf(vn) * .3f));
        p.vx = tx * fr - vn * nx * b; p.vy = ty * fr - vn * ny * b; break;
    }
    return p.x < -300 || p.x > WW + 300 || p.y > WH + 50;
}
static void tickProjs() {
    std::vector<Proj> now; now.swap(g_proj);
    for (auto& p : now) {
        bool done = flyProj(p); p.rot += p.vx * 0.09f;
        if (p.kind == W_TURNIP && p.age % 3 == 0) g_bits.push_back({ p.x, p.y, rnd(-.2f, .2f), rnd(-.4f, 0), 16, WHITE, 2 });
        if ((p.kind == W_ACORN || p.kind == W_SEED || p.kind == W_TNT) && p.fuse % 30 == 0 && p.fuse) sfx(S_TICK);
        if (p.kind == W_TNT && p.age % 4 == 0) g_bits.push_back({ p.x + 7, p.y - 4, rnd(-.6f, .6f), rnd(-1.2f, -.2f), 12, p.age & 4 ? YELLOW : PINK, 1 });
        if (!done) g_proj.push_back(p); else if (p.x > -200 && p.x < WW + 200) explode(p);
    }
}

// ---- finding the mole: distances spread out from it over 8x8 cells of open, seen ground ----
#define CY FLOWH   // Windows has a type called CY
static const int CX = WW0 / 8, CY = WHMAX / 8, FAR_ = 9999;
static short g_flow[CY][CX];
static void buildFlow() {
    for (auto& r : g_flow) for (auto& c : r) c = FAR_;
    static int q[CX * CY]; int a = 0, b = 0, sx = tclamp(fl(g_me.x) / 8, 0, CX - 1), sy = tclamp(fl(g_me.y) / 8, 0, CY - 1); g_flow[sy][sx] = 0; q[b++] = sy * CX + sx;
    while (a < b) {
        int c = q[a++], x = c % CX, y = c / CX, d = g_flow[y][x]; if (d > 90) break; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) { int u = x + DX[k], v = y + DY[k]; if (u < 0 || v < 0 || u >= CX || v >= CY || g_flow[v][u] != FAR_) continue; if (g_solid.countBox(u * 8, v * 8, 8, 8) > 14 || g_fog.countBox(u * 8, v * 8, 8, 8)) continue; g_flow[v][u] = d + 1; q[b++] = v * CX + u; }
    }
}
static bool flowDir(float x, float y, float& ox, float& oy) {
    int cx = tclamp(fl(x) / 8, 0, CX - 1), cy = tclamp(fl(y) / 8, 0, CY - 1), best = FAR_, bx = cx, by = cy;
    for (int s = 0; s < 3; s++) { int px = bx, py = by; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int u = px + i, v = py + j; if (u < 0 || v < 0 || u >= CX || v >= CY) continue; if (g_flow[v][u] < best) { best = g_flow[v][u]; bx = u; by = v; } } }
    if (best >= FAR_) return false; float dx = bx * 8 + 4 - x, dy = by * 8 + 4 - y, l = tmax(0.5f, dist(0, 0, dx, dy)); ox = dx / l; oy = dy / l; return true;
}

// ---- what lives in the caves ----
static int moveEnemy(Enemy& e, float dx, float dy) {
    const Kind& K = EK[e.kind]; int n = tmax(1, (int)ceilf(tmax(fabsf(dx), fabsf(dy)))), hit = 0; dx /= n; dy /= n;
    for (int i = 0; i < n; i++) {
        if (!(hit & 1) && dx) { if (e.x + dx < 12 || e.x + dx > WW - 12 || boxHit(fl(e.x + dx), fl(e.y), K.hw, K.hh)) hit |= 1; else e.x += dx; }
        if (!(hit & 2) && dy) { if (boxHit(fl(e.x), fl(e.y + dy), K.hw, K.hh)) hit |= 2; else e.y += dy; }
    }
    return hit;
}
static void fallEnemy(Enemy& e) { e.vy = tmin(e.vy + G_MOLE, 8.f); int h = moveEnemy(e, e.vx, e.vy); if (h & 1) e.vx *= -.3f; if (h & 2) { if (e.vy > 0) e.vx *= .6f; e.vy = 0; } }
#include "humans.h"
static void tickEnemy(Enemy& e) {
    if (e.kind >= ENEMIES) { tickHuman(e); return; }
    const Kind& K = EK[e.kind]; Mole& m = g_me; e.t++; if (e.cool) e.cool--; if (e.flash) e.flash--; int ix = fl(e.x), iy = fl(e.y); bool bat = e.kind == E_BAT;
    float dx = m.x - e.x, dy = m.y - e.y, d = tmax(1.f, dist(0, 0, dx, dy)); bool fog = g_fog.get(ix, iy);
    if (boxHit(ix, iy, K.hw, K.hh) && e.t % 6 == 0) carveDisc(e.x, e.y, 6);   // never stay stuck in the earth
    if (!m.dead && d < 9 + K.hw && !fog && !e.stun && e.state != IDLE) { if (!m.inv) { bite(K.dmg, e.x); e.vx = -dx / d * 2; e.vy = -dy / d * 1.5f; e.leap = 0; if (bat) e.stun = 16; } }
    if (e.stun) { e.stun--; if (bat) { e.vx *= .95f; e.vy *= .95f; moveEnemy(e, e.vx, e.vy); } else fallEnemy(e); return; }
    if (e.state == IDLE) {
        if (e.hang && !g_solid.countBox(ix - 3, fl(e.y - e.thread) - 4, 7, 5)) e.hang = false;
        if (bat && !e.hang) { e.vx = 0; if (moveEnemy(e, 0, -1.2f) & 2) { e.hang = true; e.thread = 5; } }   // flutters up and settles
        else if (!e.hang) { e.vx = 0; fallEnemy(e); if (e.kind == E_BEETLE && e.t % 300 < 90 && g_solid.countBox(ix + e.face * 7, iy + 5, 2, 6)) { if (moveEnemy(e, e.face * .3f, 0)) e.face = -e.face; e.step += .1f; } else if (e.kind == E_BEETLE && e.t % 300 == 95) e.face = -e.face; }
        if (!fog && !m.dead && d < 420) { wakeCave(e.cave); e.state = ALERT; e.t = tmin(e.t, 0); }
        return;
    }
    if (e.state == ALERT) { if (e.t == 1) sfx(S_ALERT, .5f, bat ? 1.7f : e.kind == E_WEASEL ? .6f : 1.f); if (dx) e.face = dx > 0 ? 1 : -1; if (!bat && !e.hang) { e.vx = 0; fallEnemy(e); } if (e.t > 24) { e.state = HUNT; e.t = 0; e.hang = false; e.cool = tmax(e.cool, 20); } return; }
    if (m.dead || (d > 640 && e.t > 200)) { e.state = IDLE; e.t = 300; return; }
    if (dx) e.face = dx > 0 ? 1 : -1;
    bool los = d < 260 && pathClear(e.x, e.y, m.x, m.y); float wx = dx / d, wy = dy / d; bool way = los || flowDir(e.x, e.y, wx, wy);
    if (bat) {
        e.step += .3f; e.ang = 0; if (!way) { wx = sinf(e.t * .03f + e.hx); wy = cosf(e.t * .041f) * .6f; }
        e.vx += wx * .11f + sinf(e.t * .13f + e.hy) * .05f; e.vy += wy * .11f + cosf(e.t * .17f) * .06f; float s = dist(0, 0, e.vx, e.vy); if (s > K.speed) { e.vx *= K.speed / s; e.vy *= K.speed / s; }
        int h = moveEnemy(e, e.vx, e.vy); if (h & 1) e.vx *= -.4f; if (h & 2) e.vy *= -.4f; return;
    }
    bool touch = g_solid.countBox(ix - K.hw - 3, iy - K.hh - 3, 2 * K.hw + 7, 2 * K.hh + 7) > 0;
    if (e.leap) { if (++e.leap > 8 && touch) e.leap = 0; fallEnemy(e); return; }
    if (!touch) { e.ang *= .9f; fallEnemy(e); return; }
    // crawlers hold on to any surface, floor, wall or ceiling, and turn their belly to it
    float nx = 0, ny = -1; nx = (float)(g_solid.countBox(ix - 11, iy - 9, 11, 19) - g_solid.countBox(ix + 1, iy - 9, 11, 19)); ny = (float)(g_solid.countBox(ix - 11, iy - 9, 23, 9) - g_solid.countBox(ix - 11, iy + 1, 23, 9)); float nl = tmax(1.f, dist(0, 0, nx, ny)); nx /= nl; ny /= nl;
    e.ang += wrapAngle(atan2f(nx, -ny) - e.ang) * .16f;
    if (los && !e.cool) {
        if (e.kind == E_SPIDER && d < 230) { float t = d / 2.9f; g_spits.push_back({ e.x + wx * 7, e.y + wy * 7, wx * 2.9f, wy * 2.9f - t * .02f, 150 }); sfx(S_SPIT, .6f); e.cool = 95; }
        else if (e.kind == E_BEETLE && d < 64) { e.vx = wx * 2.9f; e.vy = wy * 2.4f - 1.4f; e.leap = 1; e.cool = 85; return; }
        else if (e.kind == E_WEASEL && d < 125 && d > 24) { e.vx = wx * 4.4f; e.vy = wy * 3.6f - 1.6f; e.leap = 1; e.cool = 100; sfx(S_ALERT, .4f, .8f); return; }
    }
    if (e.kind == E_SPIDER && los && d < 120) { wx = d < 70 ? -wx : 0; wy = d < 70 ? -wy : 0; }
    if (!way) {   // no way through: weasels dig one, the rest pace about
        if (e.kind == E_WEASEL && d < 300) { carveDisc(e.x + wx * 5, e.y + wy * 5, 9.2f); if (e.t % 8 == 0) { debris(e.x + wx * 6, e.y + wy * 6, 8, 5, 1.2f); sfx(S_DIG, .5f, .8f); } moveEnemy(e, wx * .5f, wy * .5f); e.step += .15f; return; }
        wx = sinf(e.t * .012f + e.hx) > 0 ? .4f : -.4f; wy = 0;
    }
    float out = wx * nx + wy * ny; if (out > 0) { wx -= nx * out; wy -= ny * out; } wx -= nx * .22f; wy -= ny * .22f;
    e.vx = lerpf(e.vx, wx * K.speed, .25f); e.vy = lerpf(e.vy, wy * K.speed, .25f); float ox = e.x, oy = e.y; int h = moveEnemy(e, e.vx, e.vy);
    if (h && dist(ox, oy, e.x, e.y) < .35f * K.speed) { if (h & 1) moveEnemy(e, 0, moveEnemy(e, 0, ny < .3f ? -1.f : 1.f) ? (ny < .3f ? 1.f : -1.f) : 0); else moveEnemy(e, wx > 0 ? 1.f : -1.f, 0); }
    e.step += dist(ox, oy, e.x, e.y) * .35f;
}

// ---- the spider's feet: each holds on to a spot in the world until the body has moved too far, then takes a step ----
struct Foot { float x, y, sx, sy, tx, ty, u; }; static Foot g_foot[8]; static int g_deepest;
static bool foothold(int i, float& ox, float& oy) {
    Mole& m = g_me; int side = i < 4 ? -1 : 1; float dx = side * LEG_X[i & 3] + tclamp(m.vx * 3, -5.f, 5.f), dy = 7, l = dist(0, 0, dx, dy), t = rayGround(m.x, m.y, dx / l, dy / l, l * 1.15f);
    if (t >= 0) { ox = m.x + dx / l * t; oy = m.y + dy / l * t; return true; }
    t = rayGround(m.x + dx, m.y + dy, 0, 1, 11); if (t >= 0) { ox = m.x + dx; oy = m.y + dy + t; return true; }
    t = rayGround(m.x, m.y, side * 0.95f, -0.3f - (i & 1) * 0.3f, 17); if (t >= 0) { ox = m.x + side * 0.95f * t; oy = m.y - (0.3f + (i & 1) * 0.3f) * t; return true; }
    ox = m.x + dx * 0.8f; oy = m.y + 9 - (i & 3) * 1.5f + sinf(g_tick * 0.2f + i * 2) * 1.5f; return false;   // nothing in reach: dangle
}
static void footTick() {
    for (int i = 0; i < 8; i++) {
        Foot& f = g_foot[i]; float x, y; bool hold = foothold(i, x, y);
        if (dist(f.x, f.y, g_me.x, g_me.y) > 34) { f = { x, y, x, y, x, y, 1 }; continue; }
        if (!hold) { f.x += (x - f.x) * 0.3f; f.y += (y - f.y) * 0.3f; f.tx = f.x; f.ty = f.y; f.u = 1; continue; }
        const Foot& n = g_foot[i ^ 1]; float off = dist(f.tx, f.ty, x, y); bool gone = !g_solid.countBox(fl(f.tx) - 1, fl(f.ty) - 1, 3, 3);
        if (f.u >= 1 && (gone || off > 11 || (off > 6 && n.u >= 1))) { f.sx = f.x; f.sy = f.y; f.tx = x; f.ty = y; f.u = 0; }
        if (f.u < 1) { f.u = tmin(1.f, f.u + 0.17f); if (off > 9) { f.tx = x; f.ty = y; } f.x = lerpf(f.sx, f.tx, f.u); f.y = lerpf(f.sy, f.ty, f.u) - sinf(f.u * PI) * 4; }
    }
}
static int hudZone() { if (g_isles) return 0; return zoneHere(g_camX + W / 2, g_camY + H / 2); }
static void zoneTick() { int z = zoneHere(g_me.x, g_me.y); if (z > g_deepest) { g_deepest = z; say(ZONE_NAME[z]); sfx(S_REVEAL, .5f, 1.4f); } }

static size_t g_first;   // the first enemy of the cave being filled, in theme 1
static bool caveSpot(uint32_t& s, const Cave& c, bool up, int hw, int hh, float& ox, float& oy) {
    for (int t = 0; t < 60; t++) {
        const Disc& d = c.d[xrand(s) % c.d.size()]; int x = fl(d.x + frange(s, -.7f, .7f) * d.r), y = fl(d.y + (g_theme ? frange(s, -.7f, .3f) * d.r : 0)); if (boxHit(x, y, hw, hh) || !g_fog.get(x, y)) continue;
        while (!boxHit(x, y + (up ? -1 : 1), hw, hh) && y > 0 && y < WH) y += up ? -1 : 1; bool ok = true; for (size_t i = g_first; i < g_en.size(); i++) if (dist(g_en[i].x, g_en[i].y, (float)x, (float)y) < (g_theme ? 4 : 18)) ok = false;
        if (ok) { ox = x; oy = y; return true; }
    }
    return false;
}
static void respawn() { Mole m = {}; m.x = g_homeX; m.y = g_homeY; m.hp = HP_MAX; m.dig = -1; m.face = 1; g_me = m; g_spray = 0; g_rope.on = g_auger.on = g_charging = g_packing = false; g_spits.clear(); g_shots.clear(); for (int i = 0; i < 12 && bodyHit(fl(g_me.x), fl(g_me.y)); i++) carveDisc(g_me.x, g_me.y, 9); lightDisc(g_me.x, g_me.y, SIGHT); }
static void newGame(uint32_t seed) {
    if (g_isles) { newIsles(seed); return; }
    G_MOLE = .18f; genMap(seed); uint32_t s = seed * 7331u | 1; xrand(s); xrand(s); g_rng = seed * 48271u | 1;
    g_en.clear(); g_proj.clear(); g_acid.clear(); g_bits.clear(); g_booms.clear(); g_pops.clear(); g_grubs.clear(); g_crates.clear(); g_spits.clear(); g_camps.clear(); g_huts.clear(); g_swats = g_bursts = 0; g_first = 0; memset(g_live, 0, sizeof g_live);
    int x = WW / 2; while (g_solid.get(x, g_surf[x] - 6) || !g_solid.get(x, g_surf[x] + 1)) x += 9; int y = g_surf[x] - 40; while (!bodyHit(x, y + 1)) y++; g_homeX = x; g_homeY = y; respawn();
    for (size_t c = 0; c < g_caves.size(); c++) {
        Cave& cv = g_caves[c]; float deep = tclamp((cv.d[0].y - g_surf[tclamp(fl(cv.d[0].x), 0, WW - 1)] - 80) / (g_theme ? WH * .7f : 1000.f), 0.f, 1.f); int n = 2 + (int)(deep * 3.4f + frand(s) * 1.3f); bool boss = deep > .3f && frand(s) < .25f + deep * .5f;
        if (g_theme) {   // humans: some at home in huts, many huddled around a fire, the rest hiding wherever there is a floor
            g_first = g_en.size(); size_t h0 = g_huts.size(); int want = tclamp((int)cv.d.size() - 2, 2, 5); for (int t = 0; t < 60 && (int)(g_huts.size() - h0) < want; t++) { Hut h = {}; if (!caveSpot(s, cv, false, 7, 5, h.x, h.y) || g_fog.countBox(fl(h.x) - 9, fl(h.y) - 13, 19, 13) < 247) continue; bool ok = true; for (size_t i = h0; i < g_huts.size(); i++) ok &= dist(h.x, h.y, g_huts[i].x, g_huts[i].y) > 24; if (ok) { h.hp = 9; h.look = xrand(s) & 7; g_huts.push_back(h); } }
            int huts = (int)(g_huts.size() - h0); Camp k[2] = {}; int camps = 0, men = 30 + (int)(deep * 22 + frand(s) * 8); for (int i = 0; i < 1 + (cv.d.size() > 5); i++) if (caveSpot(s, cv, false, 9, 2, k[camps].x, k[camps].y)) g_camps.push_back(k[camps++]);
            for (int i = 0; i < men; i++) {
                static const int WHO[10] = { E_GUNNER, E_GUNNER, E_ROCKETEER, E_GRENADIER, E_GUNNER, E_ROCKETEER, E_GRENADIER, E_GUNNER, E_ROCKETEER, E_GRENADIER };
                Enemy e = {}; int q0 = men - 1 - i; e.kind = WHO[i % 10]; e.jet = e.kind != E_GRENADIER && (q0 < 4 || frand(s) < .08f + deep * .2f); e.out = 40 + xrand(s) % 60; e.cave = (int)c; e.hp = EK[e.kind].hp; e.face = xrand(s) & 1 ? 1 : -1; e.t = xrand(s) % 300; bool ok = false;
                if (i < huts * 4) { const Hut& h = g_huts[h0 + i % huts]; e.hut = (int)h0 + i % huts + 1; e.x = h.x; e.y = h.y + 3; e.out += i / huts * 50; g_en.push_back(e); cv.left++; continue; }
                for (int t = 0; t < 12 && !ok && camps && i % 3; t++) { const Camp& q = k[i % camps]; int x = fl(q.x + frange(s, -44, 44)), y = fl(q.y) - 6; if (boxHit(x, y, 1, 2) || !g_fog.get(x, y)) continue; for (int f = 0; f < 30 && !boxHit(x, y + 1, 1, 2); f++) y++; ok = boxHit(x, y + 1, 1, 2); e.x = (float)x; e.y = (float)y; for (auto& o : g_en) if (dist(o.x, o.y, e.x, e.y) < 4) ok = false; }
                if (!ok && !caveSpot(s, cv, false, 1, 2, e.x, e.y)) continue; e.hx = e.x; e.hy = e.y; g_en.push_back(e); cv.left++;
            }
            for (int i = 0; i < 3; i++) { Crate b = {}; if (caveSpot(s, cv, false, 7, 5, b.x, b.y)) g_crates.push_back(b); }
            continue;
        }
        for (int i = 0; i < n; i++) {
            float r = frand(s); Enemy e = {}; e.kind = boss && !i ? E_WEASEL : r < .45f ? E_BEETLE : r < .45f + .3f || deep < .1f ? E_BAT : E_SPIDER; const Kind& K = EK[e.kind]; e.cave = (int)c; e.hp = K.hp; e.face = xrand(s) & 1 ? 1 : -1; e.t = xrand(s) % 300;
            bool up = e.kind == E_BAT || (e.kind == E_SPIDER && (xrand(s) & 1)); if (!caveSpot(s, cv, up, K.hw, K.hh, e.x, e.y)) continue;
            if (up) { e.hang = true; e.thread = K.hh + 1; if (e.kind == E_SPIDER) for (int q = 0; q < 16 && !boxHit(fl(e.x), fl(e.y) + 3, K.hw, K.hh); q++) { e.y++; e.thread++; } }
            e.hx = e.x; e.hy = e.y; g_en.push_back(e); cv.left++;
        }
        Crate k = {}; if (caveSpot(s, cv, false, 7, 5, k.x, k.y)) g_crates.push_back(k);
    }
    if (!g_theme) for (int i = 0; i < 1500 && g_grubs.size() < 34; i++) { int x = 60 + (int)(frand(s) * (WW - 120)), y = g_surf[x] + 40 + (int)(frand(s) * (WH - 420)); if (y < WH - 60 && g_solid.countBox(x - 7, y - 5, 15, 11) == 165 && !g_hard.countBox(x - 9, y - 9, 19, 19)) g_grubs.push_back({ (float)x, (float)y, 0, false, false, 20 }); }
    memcpy(g_ammo, WAMMO, sizeof WAMMO); memset(g_cool, 0, sizeof g_cool); g_dirt = 1500; g_wep = W_PEPPER; g_found = g_cleared = g_kills = g_msgT = g_dugTotal = 0; g_lastReveal = -999; g_shake = 0; g_spent = false; g_aim = 0; g_deepest = 0; buildFlow(); footTick(); layBody(g_body, g_me.x, g_me.y, 1);
    g_camX = tclamp(g_me.x - W / 2, 0.f, (float)WW - W); g_camY = tclamp(g_me.y - H / 2, -200.f, (float)WH - H);
}

static void liftFog() {
    int n = openCaves();
    if (n) for (size_t i = 0; i < g_caves.size(); i++) if (g_caves[i].lift == 1) {   // just broken into: the rest of the wall caves in
        float x = 0, y = 0; int k = openPassage((int)i, g_me.x, g_me.y, &x, &y); if (!k) continue;
        g_dirt = tmin(DIRT_MAX, g_dirt + k); lightDisc(x, y, 28); debris(x, y, 16, 30, 1.6f); sfx(S_DIG);
    }
    dissolveFog(); if (!n) return;
    if (g_tick - g_lastReveal > 45) { sfx(S_REVEAL, .8f); g_shake = tmax(g_shake, 2.f); } g_lastReveal = g_tick;
    for (auto& c : g_caves) if (!c.found) { c.found = c.lift > 0; if (c.found) { g_found++; if (c.left) say(g_theme ? "Humans are hiding in here" : "Something lives in here..."); else { g_cleared++; say("An empty cave"); } } }
}
static void openCrate(Crate& c) {
    c.open = true; sfx(S_WIN, .4f, 1.5f); int w = W_DRILL + xrand(g_rng) % 4, n = w == W_DRILL ? 3 : w == W_AUGER ? 3 : w == W_SEED ? 2 : 1; g_ammo[w] += n; pop(c.x, c.y - 16, YELLOW,fmt("+%d %s", n, (g_theme ? WNAME_B : WNAME)[w]).c_str());
    g_dirt = tmin(DIRT_MAX, g_dirt + 800); sparks(c.x, c.y - 4, 14, YELLOW);
}
static void tickGame(Input in) {
    if (g_isles) { tickIsles(in); return; }
    g_tick++; Mole& m = g_me; if (m.dead) { float x = in.tx, y = in.ty; in = Input(); in.tx = x; in.ty = y; g_deadT++; }
    for (float& k : g_kick) k = k < .05f ? 0 : k * .82f;
    for (int& c : g_cool) if (c) c--; if (g_msgT) g_msgT--;
    g_mx = in.tx; g_my = in.ty; g_aim = atan2f(in.ty - m.y, in.tx - m.x);
    if (in.sel >= 0 && in.sel < WEAPONS && in.sel != g_wep) { g_wep = in.sel; g_packing = g_charging = false; g_spent = in.fire; sfx(S_CLICK); }
    if (!m.dead) {
        if (g_rope.on && in.jump) { g_rope.on = false; m.vy -= 1.2f; in.jump = false; }
        if (!in.dig && !in.mx && fabsf(cosf(g_aim)) > 0.1f && m.ground) m.face = cosf(g_aim) > 0 ? 1 : -1;
        useWeapon(in);
    }
    tickMole(in); if (g_theme) { if (g_hero) crawl(g_body, m.x, m.y, m.face); else footTick(); zoneTick(); } lightDisc(m.x, m.y, SIGHT); augerTick(); tickProjs(); acidTick(); liftFog(); if (g_tick % 10 == 0) buildFlow();
    for (size_t i = 0; i < g_en.size(); i++) if (g_en[i].hp > 0 && (g_en[i].state != IDLE || dist(m.x, m.y, g_en[i].x, g_en[i].y) < 700)) tickEnemy(g_en[i]);
    if (g_theme) tickShots();
    size_t n = 0; static std::vector<int> to; to.assign(g_en.size(), -1); for (size_t i = 0; i < g_en.size(); i++) if (g_en[i].hp > 0) { to[i] = (int)n; if (n != i) g_en[n] = g_en[i]; n++; } if (n != g_en.size()) { g_en.resize(n); acidRemap(to); }
    n = 0; for (auto& s : g_spits) {
        s.vy += .04f; bool gone = --s.life <= 0; for (int k = 0; k < 3 && !gone; k++) { s.x += s.vx / 3; s.y += s.vy / 3; if (g_solid.get(fl(s.x), fl(s.y))) gone = true; else if (!m.dead && dist(s.x, s.y, m.x, m.y) < 8) { bite(8, s.x - s.vx * 5); gone = true; } }
        if (gone) sparks(s.x, s.y, 7, CYAN); else g_spits[n++] = s;
    } g_spits.resize(n);
    for (auto& g : g_grubs) if (!g.gone) { if (g.loose) { g.vy = tmin(g.vy + .15f, 4.f); if (g_solid.get(fl(g.x), fl(g.y + g.vy) + 3)) g.vy = 0; else g.y += g.vy; } if (!m.dead && m.hp < HP_MAX && dist(m.x, m.y, g.x, g.y) < 13) { g.gone = true; int h = tmin(g.heal, HP_MAX - m.hp); m.hp += h; sfx(S_EAT); pop(m.x, m.y - 20, MINT,fmt("+%d", h).c_str()); } }
    for (auto& c : g_crates) { if (!boxHit(fl(c.x), fl(c.y) + 1, 7, 5)) { c.vy = tmin(c.vy + G_MOLE, 6.f); for (int k = 0; k <= (int)c.vy && !boxHit(fl(c.x), fl(c.y) + 1, 7, 5); k++) c.y += 1; } else c.vy = 0; if (!c.open && !m.dead && !g_fog.get(fl(c.x), fl(c.y)) && dist(m.x, m.y, c.x, c.y) < 14) openCrate(c); }
    fxTick();
    g_shake *= 0.88f; float tx = m.x + (in.tx - g_camX - W / 2) * 0.4f, ty = m.y - 6 + (in.ty - g_camY - H / 2) * 0.4f;
    g_camX = tclamp(g_camX + (tx - W / 2 - g_camX) * .1f, 0.f, (float)WW - W); g_camY = tclamp(g_camY + (ty - H / 2 - g_camY) * .1f, -200.f, (float)WH - H);
}

// ---- drawing ----
static int g_scrX, g_scrY;
static void barBox(int x, int y, int w, int h) { rectFill(x, y, w, h, INK); rectLine(x, y, w, h, GRAPE); }
#include "isleplay.h"
#include "bots.h"
#include "match.h"
#include "isledraw.h"
static void drawWorld(float time) {
    SprayAim sweep;
    int sx = fl(g_camX + sinf(time * 71) * g_shake), sy = fl(g_camY + cosf(time * 83) * g_shake); if (!g_isles) sx = tclamp(sx, 0, WW - W); sy = tmin(sy, WH - H); g_scrX = sx; g_scrY = sy; Mole& m = g_me;
    if (g_isles) isleSky(sx, sy, time); else if (sy < 560) drawSky(sx, sy, time); else rectFill(0, 0, W, H, INK);
    bool night = g_theme && sy < g_lith; if (night) readSky();
    drawGround(sx, sy, time); if (night) moonlight(sx, sy);
    for (auto& g : g_grubs) if (!g.gone && (g.loose || g_seeAll || !g_dark.get(fl(g.x), fl(g.y))) && fabsf(g.x - sx - W / 2) < W / 2 + 10 && fabsf(g.y - sy - H / 2) < H / 2 + 10) drawWorm(g.x - sx, g.y - sy, hash2(fl(g.x), 3) & 1 ? 1 : -1, time + (hash2(fl(g.x), 9) & 255) * 0.1f, g.heal > 20 ? 1.35f : g.heal < 20 ? 0.8f : 1);
    for (auto& c : g_camps) if (!fogged(c.x, c.y) && fabsf(c.x - sx - W / 2) < W / 2 + 20 && fabsf(c.y - sy - H / 2) < H / 2 + 20) drawCamp(c.x - sx, c.y - sy, time);
    for (size_t i = 0; i < g_huts.size(); i++) { const Hut& h = g_huts[i]; if (h.hp <= 0 || fogged(h.x, h.y) || fabsf(h.x - sx - W / 2) > W / 2 + 20 || fabsf(h.y - sy - H / 2) > H / 2 + 30) continue; bool lit = false; for (auto& e : g_en) lit |= e.hut == (int)i + 1; drawHut(h, fl(h.x) - sx, fl(h.y) - sy, time + i, lit, true); }
    for (auto& c : g_crates) if (!fogged(c.x, c.y)) drawCrate(c.x - sx, c.y - sy, c.open, time);
    if (g_rope.on) {
        float hx = m.x, hy = m.y; if (g_theme) eyeAim(0, hx, hy); g_rope.x.push_back(hx); g_rope.y.push_back(hy);   // the web comes out of the first eye
        for (size_t i = 1; i < g_rope.x.size(); i++) { float ax = g_rope.x[i - 1] - sx, ay = g_rope.y[i - 1] - sy, bx = g_rope.x[i] - sx, by = g_rope.y[i] - sy; lineThick(ax, ay, bx, by, 3, INK); lineThick(ax, ay, bx, by, 1.4f, CREAM); }
        g_rope.x.pop_back(); g_rope.y.pop_back(); circleFill(g_rope.x[0] - sx, g_rope.y[0] - sy, 2.6f, MINT);
    }
    for (auto& e : g_en) {
        if (e.hp <= 0 || fogged(e.x, e.y)) continue; float x = floorf(e.x) - sx, y = floorf(e.y) - sy; if (x < -20 || y < -20 || x > W + 20 || y > H + 20) continue;
        if (e.kind >= ENEMIES) { if (!e.hut) drawHuman(e, fl(x), fl(y)); continue; }
        if (e.hang && e.kind == E_SPIDER) rectFill(fl(x) - 1, fl(y - e.thread), 1, (int)e.thread, WHITE);
        drawCritter(e.kind, x, y + (e.hang && e.kind == E_SPIDER ? sinf(time * 2 + e.hx) : 0), e.face, e.ang, e.kind == E_BAT && e.state == IDLE ? time * 30 : e.step * 2, e.state == IDLE || e.hang, e.flash > 2);
        if (e.state == ALERT) textC(fl(x), fl(y) - 22, "!", g_tick & 4 ? PINK : YELLOW);
        if (e.state == IDLE && e.kind == E_WEASEL) textC(fl(x) + 12 + (int)(sinf(time * 2) * 2), fl(y) - 18, "z", SKY);
        if (e.hp < EK[e.kind].hp) { int w = 18, f = tmax(1, e.hp * (w - 2) / EK[e.kind].hp); rectFill(fl(x) - w / 2, fl(y) - 14, w, 4, INK); rectFill(fl(x) - w / 2 + 1, fl(y) - 13, f, 2, PINK); }
    }
    for (auto& c : g_caves) if (c.lift && c.lift <= LIFT_TICKS) drawFog(sx, sy, time, &c);
    for (auto& s : g_spits) { circleFill(s.x - sx, s.y - sy, 3.2f, INK); circleFill(s.x - sx, s.y - sy, 2.3f, CYAN); }
    if (g_isles) drawPlayers(sx, sy);
    else if (!m.dead && !(m.inv && (m.inv / 4 & 1))) {
        float x = floorf(m.x) - sx, y = floorf(m.y) - sy;
        if (g_theme && g_hero) drawCentipede(g_body, (float)sx, (float)sy, true, g_aim, tmax(tmax(g_kick[0], g_kick[1]), g_charging ? .25f + g_power * .75f : m.dig >= 0 ? .5f + .5f * sinf(m.dig * TAU) : 0.f), tmax(g_kick[0], g_kick[1]), g_tick % 190 < 6, m.flash > 4, g_tick / 60.f);
        else if (g_theme) { float f[16]; for (int i = 0; i < 8; i++) { f[i * 2] = g_foot[i].x - m.x; f[i * 2 + 1] = g_foot[i].y - m.y; } float ex, ey, gun[2] = { eyeAim(0, ex, ey), eyeAim(1, ex, ey) }; drawSpider(x, y - (m.step != 0) * fabsf(sinf(m.step * 1.5f)), m.face, m.ang, f, m.dig, g_aim, g_tick % 190 < 6, m.flash > 4, gun);
            if (g_rope.on) { eyeAim(0, ex, ey); float bx = g_rope.x.back() - sx, by = g_rope.y.back() - sy; lineThick(ex - sx, ey - sy, bx, by, 3, INK); lineThick(ex - sx, ey - sy, bx, by, 1.4f, CREAM); } }   // the web in front of the skull
        else drawMole(x, y, m.face, m.ang, m.step, m.dig, g_aim, g_tick % 190 < 6, m.flash > 4);
        if (!g_theme && m.dig < 0 && !(g_wep == W_ROPE && g_rope.on)) drawItem(g_wep, x + cosf(g_aim) * 10, y + 1 + sinf(g_aim) * 10, g_aim, (float)g_tick);
    }
    if (g_auger.on) drawItem(W_AUGER, g_auger.x - sx, g_auger.y - sy, atan2f(g_auger.dy, g_auger.dx), (float)g_tick);
    if (!g_isles) for (auto& p : g_proj) {
        if (g_theme && p.kind != 100 && p.age < 3) continue;   // still in the muzzle flash
        float x = p.x - sx, y = p.y - sy; bool fuse = p.kind == W_ACORN || p.kind == W_SEED || p.kind == W_TNT;
        if (p.kind == 100) { circleFill(x, y, 3.2f, INK); circleFill(x, y, 2.2f, YELLOW); }
        else drawItem(p.kind, x, y - (p.kind == W_TNT ? 2 : 0), p.kind == W_TNT ? 0 : fuse ? p.rot : atan2f(p.vy, p.vx), (float)g_tick);
        if (fuse) textC(fl(x), fl(y) - 20, fmt("%d", (p.fuse + 59) / 60).c_str(), YELLOW);
    }
    for (auto& b : g_bits) rectFill(fl(b.x) - sx, fl(b.y) - sy, b.size, b.size, b.c);
    drawAcid(sx, sy);
    for (auto& b : g_booms) {
        float x = b.x - sx, y = b.y - sy, t = b.t / 26.f;
        // the fireball steps through flat colors, then breaks up into dots
        static const u32 FIRE[8] = { WHITE, YELLOW, CREAM, PEACH, PINK, ROSE, PURPLE, GRAPE };
        if (b.t < 4) { circleFill(x, y, b.r * 1.08f, b.t & 2 ? YELLOW : WHITE); continue; }
        for (int i = 0; i < 9; i++) { uint32_t h = hash2(i, (int)b.x); float a = (h & 1023) / 163.f, d = b.r * (0.25f + ((h >> 10) & 255) / 400.f) * (0.7f + t * 0.8f), r = b.r * (0.52f - t * 0.56f) * (0.7f + ((h >> 18) & 63) / 100.f); if (r > 0.6f) circleBlend(x + cosf(a) * d, y + sinf(a) * d - t * 9, r, FIRE[tmin(7, (int)(t * 9) + (i & 1))], t < 0.5f ? 1.f : 1.5f - t); }
        if (t < 0.5f) ring(x, y, b.r * (1 + t), 2, b.t & 2 ? YELLOW : WHITE, 1 - t);
    }
    for (auto& s : g_shots) if (s.life > 0) drawShot(s, sx, sy);
    for (auto& p : g_pops) textC(fl(p.x) - sx, fl(p.y) - sy, p.s, p.c);
    if (g_isles) drawLake(sx, sy, time);
    if (g_theme) paintWorld(sx, sy);
}
static int slotX(int i) { return W / 2 - WEAPONS * 15 + i * 30; }
static void drawHud() {
    if (g_isles) { isleHud(); return; }
    Mole& m = g_me; barBox(8, 8, 152, 13); int w = m.hp > 0 ? tmax(1, m.hp * 150 / HP_MAX) : 0; if (w > 0) { rectFill(9, 9, w, 11, m.hp > HP_MAX * 3 / 10 || g_tick / 10 & 1 ? PINK : WHITE); rectBlend(9, 13, w, 3, PURPLE, 0.25f); rectBlend(9, 16, w, 4, PURPLE, 0.5f); } textC(84, 10, fmt("%d", m.hp).c_str(), WHITE);
    std::string s = fmt("Caves %d of %d", g_cleared, (int)g_caves.size()); textC(W - 8 - textW(s.c_str()) / 2, 10, s.c_str(), YELLOW); int dm = tmax(0, (fl(m.y) - fl(g_homeY)) / 10); s = fmt("%d m deep", dm); textC(W - 8 - textW(s.c_str()) / 2, 25, s.c_str(), WHITE);
    if (g_msgT) textC(W / 2, 46, g_msg, g_msgT > 140 && (g_msgT & 2) ? WHITE : YELLOW);
    int y0 = H - 34;
    for (int i = 0; i < WEAPONS; i++) {
        int x = slotX(i); bool sel = i == g_wep, has = g_ammo[i] != 0; barBox(x, y0, 29, 29); if (sel) { rectFill(x + 1, y0 + 1, 27, 27, PURPLE); rectBlend(x + 1, y0 + 1, 27, 27, GRAPE, 0.5f); rectLine(x, y0, 29, 29, YELLOW); }
        drawItem(i, x + 15, y0 + 15, i == W_TNT || i == W_SEED || i == W_PACK ? 0 : -0.6f, 0); if (!has || !canPay(i)) rectBlend(x + 1, y0 + 1, 27, 27, INK, 0.75f);
        if (g_cool[i] && WCOOL[i]) { int h = 27 * g_cool[i] / WCOOL[i]; rectBlend(x + 1, y0 + 28 - h, 27, h, INK, 0.5f); }
        text(x + 3, y0 + 3, fmt("%d", (i + 1) % 10).c_str(), sel ? YELLOW : BLUE);
        if (g_ammo[i] > 0) { s = fmt("%d", g_ammo[i]); text(x + 27 - textW(s.c_str()), y0 + 18, s.c_str(), WHITE); }
    }
    textC(W / 2, y0 - 13, (g_theme ? WNAME_B : WNAME)[g_wep], WHITE);
    barBox(8, H - 16, 150, 11); int dw = g_dirt * 148 / DIRT_MAX; for (int j = 0; j < 9; j++) for (int i = 0; i < dw; i++) pset(9 + i, H - 15 + j, g_theme ? TK((packedB(i, j + 40) & 7) + 1) : LAYER[L_PACKED].col[pattern(P_BRICK, i, j, 0)]); textC(8 + textW("Dirt") / 2, H - 28, "Dirt", CREAM);
    // small map: a dot is a 24x24 block, brightness from its popcount
    // (the tall map shows only the part around the spider, with a gauge of all ten layers beside it)
    int mw = WW / 24, mh = 1536 / 24, mx0 = W - mw - 8, my0 = H - mh - 8, j0 = tclamp(fl(m.y) / 24 - mh / 2, 0, WH / 24 - mh); barBox(mx0 - 2, my0 - 2, mw + 4, mh + 4);
    if (g_theme) {
        int gx = mx0 - 11; barBox(gx - 1, my0 - 2, 7, mh + 4); for (int k = 0; k < mh; k++) { int z = k * ZONES / mh; rectFill(gx, my0 + k, 5, 1, TK(z == g_deepest ? 5 : z < g_deepest ? 3 + (z & 1) : 1 + (z & 1))); }
        int y = my0 + tclamp(fl(m.y) * mh / WH, 0, mh - 1); rectFill(gx - 2, y - 1, 9, 3, TK(0)); rectFill(gx - 1, y, 7, 1, TK(7));
    }
    for (int row = 0; row < mh; row++) for (int i = 0; i < mw; i++) {
        int j = row + j0, n = 0, f = 0; for (int q = 2; q < 24; q += 5) { u64 hide = g_hide.get64(i * 24, j * 24 + q); n += popc((g_solid.get64(i * 24, j * 24 + q) | hide) & 0xFFFFFF); f += popc(g_fog.get64(i * 24, j * 24 + q) & ~hide & 0xFFFFFF); } bool back = g_back.get(i * 24 + 12, j * 24 + 12);
        int l = g_lay[j * 24 + 12][i * 24 + 12]; const u32* lc = LAYER[l < L_PLANT ? l : 0].col; u32 c = f > 40 ? INK : n > 40 && (g_dark.get(i * 24 + 12, j * 24 + 12) || g_hide.get(i * 24 + 12, j * 24 + 12)) ? SLATE : n > 40 ? lc[n > 84 ? 0 : 1] : back ? WHITE : NAVY; FB[(my0 + row) * W + mx0 + i] = c;
    }
    for (auto& e : g_en) if (e.state != IDLE && fl(e.y) / 24 - j0 < mh - 1) rectFill(mx0 + fl(e.x) / 24, my0 + tmax(0, fl(e.y) / 24 - j0), 2, 2, PINK);
    { int x = mx0 + tclamp(fl(m.x) / 24, 1, mw - 2), y = my0 + tclamp(fl(m.y) / 24 - j0, 1, mh - 2); rectFill(x - 1, y - 1, 3, 3, INK); pset(x, y, g_tick / 12 & 1 ? WHITE : HAT); }
    if (m.dead) return;
    float x = m.x - g_scrX, y = m.y - g_scrY, c = cosf(g_aim), sn = sinf(g_aim), mx = g_mx - g_scrX, my = g_my - g_scrY;
    static const u32 PW[5] = { WHITE, YELLOW, PEACH, PINK, ROSE };
    if (g_theme && (g_charging || g_wep == W_AUGER)) { float a = muzzle(g_rope.on ? 1 : g_eye, x, y); c = cosf(a); sn = sinf(a); x -= g_scrX + c * 2; y -= g_scrY + sn * 2; }   // from the eye that is up next
    if (g_charging) for (int i = 0; i < 14 * g_power; i++) circleFill(x + c * (16 + i * 4), y + sn * (16 + i * 4), 1.5f + i * 0.3f, PW[tmin(4, i / 3)]);
    if (g_wep == W_PACK) { for (int i = 0; i < 60; i++) pset(fl(x + cosf(i * TAU / 60) * REACH), fl(y + sinf(i * TAU / 60) * REACH), WHITE); float d = dist(mx, my, x, y), k = d > REACH ? REACH / d : 1; ring(x + (mx - x) * k, y + (my - y) * k, 6, 1.2f, WHITE); }
    if (g_wep == W_AUGER && !g_auger.on) for (int i = 14; i < 190; i += 7) rectFill(fl(x + c * i), fl(y + sn * i), 2, 2, WHITE);
    if (g_wep == W_ROPE && !g_rope.on) { float t = rayGround(m.x + c * 7, m.y + sn * 7, c, sn, ROPE_MAX); if (t > 0) { for (float i = 14; i < t + 7; i += 9) pset(fl(x + c * i), fl(y + sn * i), WHITE); ring(x + c * (t + 7), y + sn * (t + 7), 4, 1.2f, CYAN); } }
}
static void drawCursor(int x, int y) {
    for (int p = 0; p < 2; p++) { u32 c = p ? WHITE : INK; int o = p ? 0 : 1; rectFill(x - 7 - o, y - o, 5 + 2 * o, 1 + 2 * o, c); rectFill(x + 3 - o, y - o, 5 + 2 * o, 1 + 2 * o, c); rectFill(x - o, y - 7 - o, 1 + 2 * o, 5 + 2 * o, c); rectFill(x - o, y + 3 - o, 1 + 2 * o, 5 + 2 * o, c); }
}
