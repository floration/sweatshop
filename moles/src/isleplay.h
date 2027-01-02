#pragma once
// Up to eight centipedes against each other. This file has what one of them can do; match.h has the match,
// the bots' brains are in bots.h, the drawing is in isledraw.h.
//   Eating     as long as Space or the right mouse button is held and there is soil in reach. The more soil goes through its mouth,
//              the faster it gets, and the faster it is, the wider it turns.
//   In the air it keeps all of its speed. Whoever goes on holding on the way into soil goes on eating at the speed they arrive with.
//   Weapons    shotgun, rocket, grenade, railgun. All the numbers are right below. Your own shots only push you.
// Left and right the map goes on forever: it repeats every WW pixels, see wrapX() in terrain.h.
static const float EAT0 = 1.1f, EATMAX = 6.6f;   // pixels a tick: the slowest eating, and six times that
static const float GAIN = (EATMAX - EAT0) / 10400;   // speed for every pixel of soil eaten: full after about 600 pixels of fresh tunnel
static const float G_ISLE = .14f, ROCKET_AIR = 14, ROCKET_SOIL = 10, LOB = 8.5f, EAT_R = 8.7f, BORE_R = 5.5f;
static const int FUSE = 120, SAFE = 75, RESPAWN = 100;   // ticks: until a grenade goes off, nobody can hurt you after a start, dead
static const int RELOAD[WEAPONS] = { 15, 60, 60, 90, 3 }, DRAW = 9;   // ticks: 250 ms, 1 s, 1 s, 1500 ms, 50 ms; and 150 ms to change to another weapon
static const int HEALTH = 100, HEALTH_MAX = 200, HEART = 100, HEART_BACK = 600;   // what the heart gives, the most one can have, and after how many frames of the host (30 a second) it is back
static const int HEAL = 50, HEAL_BACK = 450, BOOST_MAX = 4, SPEED_BACK = 900;   // the vial: 50 health, but never above HEALTH. The spur: x1 more top speed until death, four times at most, so x10
static const float HEART_R = 26;   // how close any part of a body has to come to them: as far as their ring reaches
static const float DROP_V = 13, DROP_G = .35f;   // coming in from above the map: how fast at most, and how much faster every tick
static const int PELLETS = 5, SHOTGUN = 25, BLAST = 50, RAIL = 50, LASER = 5;   // damage: 25 for everybody at least one of the five spines hits, no matter which or how many; 50 for a direct hit or the middle of a blast; 50
static int g_spines;   // how many of the last shotgun's spines hit somebody, for the self-test
static const float PELLET_WAY = 1101, RAIL_WAY = 734, LASER_WAY = 367, RAIL_R = 4.5f;   // the laser reaches from the middle of the screen to its corner, the railgun twice as far, the spines of the shotgun x1.5 as far as the railgun
static const float PELLET_R = 5.5f;   // a spine cuts through soil all the way it flies, a tunnel that wide
// What the railgun shoots is a centipede: it winds a little, differently with every shot, in long waves of 64 to 360 pixels, and it starts straight at the
// mouth. That is the shape it burns into the ground and the one that is drawn; whom it hits is decided on the straight line. ph: where the wave starts
// how far the rail's body is off its straight line, t pixels from the mouth. Three long waves laid over each other; their lengths,
// strengths and starts all come from the shot's one number ph (made from the Op's own fields), so every PC bends it the same way
static float railOff(float t, float ph) {
    const int k = (int)(ph * (255 / TAU) + .5f); auto R = [&](int i) { return (hash2(k, i * 7919 + 13) & 1023) / 1023.f; };
    const float a = sinf(t * (TAU / (110 + 90 * R(0))) + TAU * R(1)) * (2.2f + 1.6f * R(2));
    const float b = sinf(t * (TAU / (190 + 170 * R(3))) + TAU * R(4)) * (1.6f + 2 * R(5));
    const float c = sinf(t * (TAU / (64 + 40 * R(6))) + TAU * R(7)) * (.5f + 1.1f * R(8));
    return (a + b + c) * sat(t / 18); }
static void railAt(float x, float y, float c, float s, float t, float ph, float& X, float& Y) { const float o = railOff(t, ph); X = x + c * t - s * o; Y = y + s * t + c * o; }
static const float BOOM_R[2] = { 28, 32 };   // the radius of the hole a rocket and a grenade make
static const float KNOCK = 7.5f, KNOCK_UP = 3.5f; static const int STUN = 18;   // what a full hit by a blast does to the speed, and for how long nobody can hold on to soil after it
static float blastR(int kind) { return BOOM_R[kind] * 1.6f + 8; }   // how far it hurts
// The damage of a blast over the way from its middle (0) to its rim (1): it loses a fifth over the first two thirds, then it drops to nothing
static int blastDmg(float u) { if (u >= 1) return 0; float k = u * 1.5f; if (k <= 1) return (int)(BLAST * (1 - .2f * k * k) + .5f); k = (u - 2 / 3.f) * 3; return (int)(BLAST * .8f * (1 - k * k * (3 - 2 * k)) + .5f); }

// What somebody did to the world. Numbers as they go over the wire (1/16 pixel), so that the ground comes out the same on every PC.
// Lines through the air can start above the map, so the shotgun and the railgun have ay in 1/8 pixel from 1024 above it, and
// their ends as a way from there (px, py)
enum { OP_EAT, OP_BORE, OP_ROCKET, OP_GRENADE, OP_SHOTGUN, OP_RAIL, OP_LASER, OP_SHOOT, OP_LOB, OP_DROWN, OPS };
struct Op { u8 k = 0; u16 ax = 0, ay = 0, bx = 0, by = 0; u8 n = 0, who[PLAYERS] = {}, dmg[PLAYERS] = {}, dug = 0; short px[PELLETS] = {}, py[PELLETS] = {}; };   // who was hit, and how hard; dug: which pellets ended in soil
static bool opHits(int k) { return k >= OP_ROCKET && k <= OP_LASER; }
static int opRays(int k) { return k == OP_SHOTGUN ? PELLETS : k == OP_RAIL || k == OP_LASER ? 1 : 0; }
static bool opDug(int k) { return k == OP_SHOTGUN || k == OP_ROCKET || k == OP_GRENADE || k == OP_LASER || k == OP_RAIL; }   // dug goes along: which pellets ended in soil; for a blast the way it was flying, in 256ths of a turn; for the laser whether it ended in soil
static int opWeapon(int k) { return k == OP_SHOTGUN ? W_SHOTGUN : k == OP_RAIL ? W_RAIL : k == OP_LASER ? W_LASER : k == OP_GRENADE ? W_GRENADE : W_ROCKET; }
static float opY(const Op& o) { return opRays(o.k) ? o.ay / 8.f - 1024 : o.ay / 16.f; }
struct ShotW { u8 id, kind; u16 x; short y; u8 ang, fuse; };   // a shot in the air
struct Part { u8 life = 0, flags = 0, dig = 0; u16 seq = 0, x = 0, aim = 0; short y = 0, vx = 0, vy = 0, cx = 0, cy = 0; std::vector<ShotW> shots; std::vector<Op> ops; };   // what one player says 30 times a second. cx, cy: the corner of their picture
enum { PF_EAT = 1, PF_DEAD = 2, PF_RIGHT = 4 };
struct Brain { float gx, gy, a, sa, sd, lx, ly; int since, seen, fireT, still, foe, steer, want; bool sink, heart; int item; };   // want: the weapon it has picked; heart: on the way to it; item: the same for g_items, counted from 1
struct Flying { ShotW w; float x, y, tx, ty; };
struct Pl {
    bool in = false, mine = false, bot = false, gone = true; char name[16] = ""; Mole m = {}; Crawler body = {}; float aim = 0, mx = 0, my = 0, kick = 0, camX = 0, camY = 0, top = 0;   // mine: worked out on this PC. gone: waiting for a new start
    int wep = W_ROCKET, cool[WEAPONS] = {}, draw = 0, stun = 0, idle = 99, deadT = 0, safe = 0, how = 0, frags = 0, deaths = 0, hpHost = 100, boost = 0, spit = 0; float drop = 0, heat = 0; u8 life = 0, nextId = 0; std::vector<Op> ops;   // draw: ticks until the weapon just taken is ready. boost: spurs taken in this life. drop: still falling in, down to this height; 0: landed. spit: the weapon of the last shot. heat: the speed, in times the slowest, as its legs show it
    Part last; float fx = 0, fy = 0, tx = 0, ty = 0; int bt = 0; std::vector<Flying> shots;   // somebody else's: on the way from f to t
    Brain b = {}; u8 style = ST_BONE;   // style: what they have picked, as the host says
};
static int styleOf(const Pl& p) { return p.style < STYLES ? p.style : ST_BONE; }   // the only place that decides what somebody looks like. A map with a style of its own would go in here
static Pl g_pl[PLAYERS]; static int g_self = 0; static bool g_regen = true;   // g_regen: the self-test can keep the ground from growing back
static double g_lap;   // what has been taken off every position so far, so that the numbers stay small: always whole maps. The background counts it in
enum { BY_LAKE = WEAPONS, BY_NOTHING };   // what killed somebody: one of the weapons, or these
static bool g_heartOn = true; static int g_heartT = 0;   // is the heart there; the host counts until it is back

static float speedOf(const Mole& m) { return sqrtf(m.vx * m.vx + m.vy * m.vy); }
static float eatMax(const Pl& p) { return EATMAX + p.boost * EAT0; }   // the top speed of eating
static float eatTurn(float sp) { return tmin(PI, .62f / sp * tmax(1.f, sp / EATMAX)); }   // how far it can turn in a tick. Above x6 that doesn't get any less
static float nearX(float x, float to) { return x + WW * floorf((to - x) / WW + .5f); }   // the copy of x that is closest
static float apart(float ax, float ay, float bx, float by) { return dist(nearX(ax, bx), ay, bx, by); }
static u16 w16(float x) { return (u16)(int)floorf(wrapX(fl(x)) * 16 + (x - floorf(x)) * 16); }
static u16 h16(float y) { return (u16)tclamp((int)floorf(y * 16), 0, 65535); }
static void sfxAt(int id, float vol, float pitch, float x, float y) { float v = vol * tclamp(1.15f - apart(x, y, g_camX + W / 2, g_camY + H / 2) / 650, 0.f, 1.f); if (v > .03f) sfx(id, v, pitch); }
static bool inSight(float x, float y, float m = 60) { if (g_headless) return false; x = nearX(x, g_camX + W / 2); return x > g_camX - m && x < g_camX + W + m && y > g_camY - m && y < g_camY + H + m; }
static const u32* lakePal() { return SKYCOL[g_isleTint]; }

static void splash(float x, float power) {
    sfxAt(S_SPLASH, tclamp(power / 6, .4f, 1.f), tclamp(1.5f - power * .06f, .7f, 1.5f), x, LAKE); if (!inSight(x, LAKE)) return; int n = (int)(14 + power * 9); x = nearX(x, g_camX);
    for (int i = 0; i < n; i++) g_bits.push_back({ x + rnd(-7, 7), LAKE - 2.f, rnd(-1.f, 1.f) * (.5f + power * .16f), -rnd(.6f, 1.6f + power * .5f), 40 + (int)rnd(0, 50), lakePal()[i % 7 == 0 ? 9 : 5 + i % 4], i % 4 ? 1 : 2 });
}
// ---- what is left of somebody ----
enum { GIB_SKULL, GIB_BONE, GIB_RIB, GIB_MEAT }; struct Gib { float x, y, vx, vy, rot, vr, r; int kind, slot, life, style = ST_BONE, part = 0; }; static std::vector<Gib> g_gibs;   // part: which segment it was
static void gib(Pl& p, float fromX, float fromY) {   // flies apart, away from the blast
    if (!inSight(p.m.x, p.m.y, 200)) return; sfxAt(S_DIE, 1, .7f, p.m.x, p.m.y); int slot = (int)(&p - g_pl); fromX = nearX(fromX, p.m.x); const u32* S = monoPal();   // what is left of somebody has no color
    for (int i = 0; i < SEGS; i++) {
        const Seg& q = p.body.s[i]; float dx = q.x - fromX, dy = q.y - fromY, d = tmax(6.f, sqrtf(dx * dx + dy * dy)), k = 5.5f * (1 - tmin(d, 90.f) / 130);
        auto fly = [&](int kind, float r, float sp) { Gib g = { q.x, q.y, p.m.vx * .45f + dx / d * k * sp + rnd(-1.5f, 1.5f), p.m.vy * .45f + dy / d * k * sp - rnd(.4f, 2.8f), rnd(0, TAU), rnd(-.35f, .35f), r, kind, slot, 260 + (int)rnd(0, 160) }; g.style = styleReady(styleOf(p)) ? styleOf(p) : ST_BONE; g.part = i - 1; if (kind != GIB_BONE || !g.style || g.part < STN[g.style]) g_gibs.push_back(g); };
        if (!i) fly(GIB_SKULL, 7, .8f); else { fly(GIB_BONE, 4.2f - 1.9f * i * i * i / 4913.f, 1); if (i % 2) fly(GIB_RIB, rnd(3, 5), 1.3f); if (i % 3 == 0) fly(GIB_MEAT, rnd(1.6f, 3), 1.2f); }
        for (int n = 0; n < 7; n++) g_bits.push_back({ q.x + rnd(-3, 3), q.y + rnd(-3, 3), p.m.vx * .3f + dx / d * k * .7f + rnd(-1.8f, 1.8f), p.m.vy * .3f + dy / d * k * .7f - rnd(0, 2.6f), 50 + (int)rnd(0, 70), S[7 + n % 4], n % 3 ? 1 : 2 });
    }
}
static void gibTick() {
    size_t n = 0; for (size_t i = 0; i < g_gibs.size(); i++) {
        Gib g = g_gibs[i]; g.vy = tmin(g.vy + .16f, 9.f); float ox = g.x, oy = g.y; g.x += g.vx; g.y += g.vy; g.rot += g.vr; if (g.kind == GIB_MEAT && g.life % 5 == 0 && fabsf(g.vx) + fabsf(g.vy) > 1) g_bits.push_back({ g.x, g.y, 0, 0, 30, monoPal()[8], 1 });
        if (g_solid.get(fl(g.x), fl(g.y + 1))) {
            float nx, ny; groundNormal(fl(g.x), fl(g.y), nx, ny); g.x = ox; g.y = oy; float vn = g.vx * nx + g.vy * ny;
            if (vn < 0) { float tx = g.vx - vn * nx, ty = g.vy - vn * ny, b = vn < -.7f ? .42f : 0; g.vx = tx * .78f - vn * nx * b; g.vy = ty * .78f - vn * ny * b; g.vr = g.vx * .12f; } else { g.vx *= .8f; g.vy *= .5f; g.vr *= .7f; }
        }
        if (g.y > LAKE) { if (g.kind < GIB_RIB) splash(g.x, .6f); continue; } if (--g.life > 0) g_gibs[n++] = g;
    } g_gibs.resize(n);
}
// ---- what somebody did, done to the ground of this PC; fx: with everything one can see and hear. Returns the soil that came out ----
static void fling(Pl& p, float dx, float dy, float push, float up, int stun) {   // what it was doing before hardly counts, so that one hit after the other keeps somebody in the air
    Mole& m = p.m; if (!p.in || !p.mine || m.dead || p.safe) return; m.vx = m.vx * .35f + dx * push; m.vy = m.vy * .35f + dy * push - up; m.ground = false; p.stun = tmax(p.stun, stun); if (bodyHit(fl(m.x), fl(m.y) + 1) && m.vy < 0 && !bodyHit(fl(m.x), fl(m.y) - 1)) m.y -= 1;
}
static void shove(Pl& shooter, const Op& o, float x, float y) {   // a blast: everybody it has hurt is thrown away from it, hard. Whoever fired it gets a push
    for (int j = 0; j < o.n; j++) { Pl& p = g_pl[o.who[j]]; Mole& m = p.m; float bx = nearX(x, m.x), d = dist(m.x, m.y, bx, y), k = .45f + .55f * tmin(1.f, o.dmg[j] / (float)BLAST); fling(p, d > 2 ? (m.x - bx) / d : 0, d > 2 ? (m.y - y) / d : -1, KNOCK * k, KNOCK_UP * k, STUN); }
    Mole& m = shooter.m; if (!shooter.in || !shooter.mine || m.dead) return; float R = blastR(o.k - OP_ROCKET), bx = nearX(x, m.x), d = dist(m.x, m.y, bx, y); if (d >= R) return;
    float dx = d > .5f ? (m.x - bx) / d : 0, dy = d > .5f ? (m.y - y) / d : -1, k = tmin(1.f, (1 - d / R) * 1.35f), push = 5; m.vx += dx * push * k; m.vy += dy * push * k - push * .2f * k;
}
// The hole a blast tears into the ground: a ragged middle, and shards that are thrown out of it to all sides, bent and of different
// lengths, up to x1.6 longer the way the shot was flying (a), with thin cracks between them. Everything about it comes from the
// numbers of its Op (seed), so it is the same hole on every PC. Whom a blast hurts has nothing to do with this shape (blastR, blastDmg)
static int carveBlast(float x, float y, float r, float a, u32 seed) {
    auto h = [&](int i, int k) { return (hash2((int)(seed & 0xFFFF) + i * 977, (int)(seed >> 16) + k * 131) & 0xFFFF) / 65535.f; };
    int n = carveDisc(x, y, r * .72f); burnDisc(x, y, r * .72f + 5); const int N = 12;
    for (int i = 0; i < N; i++) {   // lumps on the rim of the middle, so that it isn't round
        const float b = i * TAU / N + h(i, 0) * .4f, d = r * (.5f + .2f * h(i, 1)); n += carveDisc(x + cosf(b) * d, y + sinf(b) * d, r * (.22f + .16f * h(i, 2))); }
    // a hairline: many short steps that jitter like a tear, never a straight piece, thinner towards its end. It keeps going outward,
    // and a fork leaves it at a small angle and also runs outward, so that no two of them ever box anything in
    auto hair = [&](float px, float py, float b, float L, int id, bool fork, auto& self) -> void {
        const int steps = tmax(3, (int)(L / 3)); const float turn = (h(id, 30) - .5f) * .05f;
        for (int k = 0; k < steps; k++) { b += (h(id, 31 + k % 60) - .5f) * .75f + turn; const float st = 2.2f + 1.6f * h(id, 100 + k % 60), qx = px + cosf(b) * st, qy = py + sinf(b) * st; n += carveCapsule(px, py, qx, qy, k * 3 < steps ? 1.2f : .8f);
            if (fork && k == steps / 3 + (int)(h(id, 29) * 3)) self(qx, qy, b + (h(id, 28) < .5f ? 1 : -1) * (.3f + .3f * h(id, 27)), L * (.35f + .3f * h(id, 26)), id + 64, false, self);
            px = qx; py = qy; } };
    for (int i = 0; i < N; i++) {   // the shards: they bend a little with every piece and thin out to a point, and some tear on as a hairline
        if (h(i, 3) < .2f) continue; float b = a + (i + h(i, 4) * .8f) * TAU / N; const float fwd = tmax(0.f, cosf(b - a)), L = r * (.75f + .55f * h(i, 5)) * (1 + .6f * fwd * fwd); float w = r * (.10f + .11f * h(i, 6)), px = x + cosf(b) * r * .5f, py = y + sinf(b) * r * .5f;
        for (int k = 0; k < 7; k++) { b += (h(i, 7 + k) - .5f) * .3f; const float qx = px + cosf(b) * L / 7, qy = py + sinf(b) * L / 7; n += carveCapsule(px, py, qx, qy, tmax(w, .8f)); if (k == 2) burnDisc(qx, qy, w + 4); px = qx; py = qy; w *= .74f; }
        if (h(i, 20) < .55f) hair(px, py, b, r * (.25f + .7f * h(i, 21)) * (1 + .5f * fwd), i + 200, h(i, 22) < .5f, hair); }
    for (int i = 0; i < 4; i++) {   // and a few hairlines of their own, from the rim
        if (h(i, 12) < .25f) continue; const float b = a + (i + h(i, 13)) * TAU / 4, fwd = tmax(0.f, cosf(b - a)); hair(x + cosf(b) * r * .8f, y + sinf(b) * r * .8f, b, r * (.3f + .9f * h(i, 14) * h(i, 15)) * (1 + .5f * fwd), i + 400, true, hair); }
    return n;
}
static int shortWay(int d) { const int w = WW * 16; d = (d + w / 2) % w; return (d < 0 ? d + w : d) - w / 2; }   // the way around the map that is shorter, in 1/16 pixel
static int doOp(Pl& p, const Op& o, bool fx) {
    float x = o.ax / 16.f, y = opY(o), dx = shortWay(o.bx - o.ax) / 16.f, by = o.by / 16.f, X = nearX(x, g_camX + W / 2); bool seen = fx && inSight(x, y); int n = 0, slot = (int)(&p - g_pl); const u32* S = HUE_PAL[slot];
    switch (o.k) {
    case OP_EAT: if (seen && (g_tick & 1) == 0) debris(X + dx, by, 9, 4 + (int)(fabsf(dx) * .3f), 2); n = carveCapsule(x, y, x + dx, by, EAT_R); if (n && seen && g_tick % 5 == 0) sfxAt(S_DIG, .9f, 1.2f, x, y); break;
    case OP_BORE: if (seen) debris(X + dx, by, 6, 5, 1.6f); n = carveCapsule(x, y, x + dx, by, BORE_R); if (n && fx && g_tick % 4 < 2) sfxAt(S_DRILL, .8f, 1, x, y); break;
    case OP_ROCKET: case OP_GRENADE: {
        float r = BOOM_R[o.k - OP_ROCKET]; if (seen) { debris(X, y, r, (int)(r * r * .12f), 1.5f + r * .05f); sparks(X, y, 14, S); g_booms.push_back({ X, y, r, 0, slot }); g_shake = tmin(14.f, g_shake + r * .2f * sat(1.3f - apart(x, y, g_camX + W / 2, g_camY + H / 2) / 330)); }
        n = carveBlast(x, y, r, o.dug * (TAU / 256), hash2(o.ax, o.ay)); if (fx) { sfxAt(S_BOOM, 1, 1, x, y); shove(p, o, x, y); } break; }
    case OP_SHOTGUN:
        for (int i = 0; i < PELLETS; i++) {
            float ex = o.px[i] / 16.f, ey = o.py[i] / 16.f, l = tmax(1.f, dist(0, 0, ex, ey)); const float cx = ex / l, cy = ey / l; if (fx && !g_headless && g_nails.size() < 400) g_nails.push_back({ X, y, cx, cy, l, 0, slot });
            if (fx) for (float t = 6; t < l; t += 16) if (inSight(x + cx * t, y + cy * t, 10)) debris(X + cx * t, y + cy * t, 5, 2, 1.5f);
            n += carveCapsule(x, y, x + ex, y + ey, PELLET_R); for (float t = 0; t <= l; t += 9) burnDisc(x + cx * t, y + cy * t, PELLET_R + 2.5f); if (fx && inSight(x + ex, y + ey)) sparks(X + ex, y + ey, 3, S); }
        if (fx) { p.kick = 1; p.spit = W_SHOTGUN; sfxAt(S_SHOTGUN, .8f, 1, x, y); if (&p == &g_pl[g_self]) g_shake = tmax(g_shake, 2.5f); for (int j = 0; j < o.n; j++) { Pl& v = g_pl[o.who[j]]; float l = tmax(1.f, dist(0, 0, o.px[2], o.py[2])), k = o.dmg[j] / (float)SHOTGUN; fling(v, o.px[2] / l, o.py[2] / l, 2.6f * k, .8f * k, 0); } } break;
    case OP_RAIL: {
        float ex = o.px[0] / 16.f, ey = o.py[0] / 16.f, l = tmax(1.f, dist(0, 0, ex, ey)); if (fx) for (float t = 0; t < l; t += 6) if (inSight(x + ex * t / l, y + ey * t / l, 10)) debris(X + ex * t / l, y + ey * t / l, 4, 2, 1.4f);
        // the hole has the shape of what flew: its winding body, and at the far end the head with its two fangs
        const float c = ex / l, s = ey / l, ph = (hash2(o.ax + o.dug * 65537, o.px[0] * 31 + o.py[0]) & 255) / 255.f * TAU; float ax = x, ay = y;
        for (float t = 5;; t += 5) { const float u = tmin(t, l); float bx, by; railAt(x, y, c, s, u, ph, bx, by); n += carveCapsule(ax, ay, bx, by, RAIL_R); burnDisc(bx, by, RAIL_R + 2.5f); ax = bx; ay = by; if (u >= l) break; }
        const float K = RAIL_HEAD; n += carveDisc(ax + c * 3 * K, ay + s * 3 * K, 7 * K); burnDisc(ax + c * 4 * K, ay + s * 4 * K, 10 * K);
        for (int sd = -1; sd <= 1; sd += 2) { const float fx0 = ax + c * 6 * K - s * sd * 6 * K, fy0 = ay + s * 6 * K + c * sd * 6 * K, gx = ax + c * 14.5f * K - s * sd * 9.5f * K, gy = ay + s * 14.5f * K + c * sd * 9.5f * K, hx = ax + c * 21 * K - s * sd * 2.5f * K, hy = ay + s * 21 * K + c * sd * 2.5f * K; n += carveCapsule(fx0, fy0, gx, gy, 2.6f); n += carveCapsule(gx, gy, hx, hy, 1.8f); }
        if (!fx) break; if (!g_headless) g_beams.push_back({ X, y, ex, ey, 0, slot, ph }); p.kick = 1; p.spit = W_RAIL; sfxAt(S_RAIL, 1, 1, x, y); if (&p == &g_pl[g_self]) g_shake = tmax(g_shake, 4.f); for (int j = 0; j < o.n; j++) fling(g_pl[o.who[j]], ex / l, ey / l, 3.5f, .8f, 0); break; }
    case OP_LASER: {   // a thin ray that ends at the first thing in its way. It leaves the ground as it is, only scorched
        const float ex = o.px[0] / 16.f, ey = o.py[0] / 16.f; if (o.dug) burnDisc(x + ex, y + ey, 3); if (!fx) break; if (!g_headless && g_rays.size() < 200) g_rays.push_back({ X, y, ex, ey, 0, slot, o.dug != 0 });
        if (inSight(x + ex, y + ey) && (o.dug || o.n)) sparks(X + ex, y + ey, 2, S); p.kick = 1; p.spit = W_LASER; sfxAt(S_TICK, .7f, .55f + (g_tick % 3) * .04f, x, y); break; }
    case OP_SHOOT: case OP_LOB: if (fx) { p.kick = 1; p.spit = o.k == OP_LOB ? W_GRENADE : W_ROCKET; sfxAt(S_SHOOT, 1, o.k == OP_LOB ? .55f : .8f, x, y); } break;
    }
    return n;
}
static int act(Pl& p, const Op& o) { int n = doOp(p, o, true); if (p.ops.size() < 60) p.ops.push_back(o); return n; }   // done here now, and told to everybody else
static Op lineOp(int k, float ax, float ay, float bx, float by) { Op o; o.k = (u8)k; o.ax = w16(ax); o.ay = opRays(k) ? (u16)tclamp((int)floorf((ay + 1024) * 8), 0, 65535) : h16(ay); o.bx = w16(bx); o.by = h16(by); return o; }

// ---- getting around ----
static bool gripping(const Mole& m, float s) { return g_solid.countBox(fl(m.x) - 10, fl(m.y) - 10, 21, s < -.3f ? 14 : 21) > 0; }
static void eatTick(Pl& p) {
    Mole& m = p.m; float sp = speedOf(m), a = sp > .3f ? atan2f(m.vy, m.vx) : p.aim; if (dist(p.mx, p.my, m.x, m.y) > 8) { float turn = sp < 1.6f ? PI : eatTurn(sp); a += tclamp(wrapAngle(p.aim - a), -turn, turn); }
    if (sp < EAT0) sp = EAT0; float c = cosf(a), s = sinf(a), ox = m.x, oy = m.y;
    int n = act(p, lineOp(OP_EAT, m.x + c * 2, m.y + s * 2, m.x + c * (sp + 5), m.y + s * (sp + 5)));
    if (n) { p.idle = 0; const float most = eatMax(p); sp = sp < most ? tmin(most, sp + n * GAIN) : lerpf(sp, most, .03f); }
    else if (++p.idle > 10 && sp > 1.45f) sp = tmax(1.45f, sp * .985f);   // nothing left to eat here: it slowly loses its momentum
    moveMole(m, c * sp, s * sp); float got = dist(ox, oy, m.x, m.y);
    if (got < sp * .4f) { sp = tmax(EAT0, sp * .55f); if (bodyHit(fl(m.x), fl(m.y))) act(p, lineOp(OP_EAT, m.x, m.y, m.x, m.y)); }   // the ground grew over it
    m.vx = c * sp; m.vy = s * sp; m.dig = tmax(m.dig, 0.f) + .07f + sp * .02f; m.face = c >= 0 ? 1 : -1; m.ground = false; m.ang = 0; p.top = tmax(p.top, sp);
}
static void flyTick(Pl& p, const Input& in) {   // in the air, or on foot
    Mole& m = p.m; m.ground = bodyHit(fl(m.x), fl(m.y) + 1); m.ang = 0;
    if (m.ground && m.vy >= 0) {
        m.vy = 0; if (in.up) { m.vy = -3.4f; if (in.mx && fabsf(m.vx) < 1.7f) m.vx = in.mx * 1.7f; m.ground = false; sfxAt(S_JUMP, 1, 1, m.x, m.y); }
        else {
            float v = m.vx * .94f; if (fabsf(v) < 1.3f) { m.vx = 0; if (in.mx) walkMole(m, in.mx); return; }   // it slides until it is slow enough to walk
            float x = m.x; m.walk += fabsf(v) - 1.25f; walkMole(m, v > 0 ? 1 : -1); m.vx = fabsf(m.x - x) < .5f && fabsf(v) >= 2 ? 0 : v; return;
        }
    }
    m.vy = tmin(m.vy + G_ISLE, 11.f); if (in.mx && m.vx * in.mx < 2.6f) { m.vx += in.mx * .09f; }
    if (fabsf(m.vx) > .4f) m.face = m.vx > 0 ? 1 : -1;
    float sx = m.vx, sy = m.vy; int hit = moveMole(m, m.vx, m.vy); if (hit & 1) m.vx = -sx * .4f;
    if (hit & 2) { if (fabsf(sy) > 1.5f) sfxAt(S_LAND, tmin(1.f, fabsf(sy) / 6), 1, m.x, m.y); m.vy = 0; }
}
static void drown(Pl& p) {
    Mole& m = p.m; splash(m.x, speedOf(m)); m.dead = true; p.how = BY_LAKE; p.deadT = 0; m.vx *= .25f; m.vy = tmin(m.vy * .25f, 1.6f); m.dig = -1; Op o; o.k = OP_DROWN; act(p, o);
}

// ---- weapons ----
// where a shot leaves, and its direction. With the mouth in the earth it is the last free spot on the way there
static float mouth(Pl& p, float a, float& x, float& y) {
    Mole& m = p.m; float ex, ey; mouthAt(m.x, m.y, a, ex, ey); float d = p.bot ? 200.f : tmax(dist(m.x, m.y, p.mx, p.my), 60.f); x = m.x; y = m.y;
    for (int k = 1; k <= 20; k++) { float u = lerpf(m.x, ex, k / 20.f), v = lerpf(m.y, ey, k / 20.f); if (g_solid.get(fl(u), fl(v))) break; x = u; y = v; }
    return atan2f(m.y + sinf(a) * d - y, m.x + cosf(a) * d - x);
}
static float bodyDist(const Pl& p, float x, float y) { x = nearX(x, p.m.x); float d = dist(x, y, p.m.x, p.m.y) - 3; for (int i = 1; i < SEGS; i++) d = tmin(d, dist(x, y, p.body.s[i].x, p.body.s[i].y)); return d; }
static int hitWho(float x, float y, float r, int owner) { for (int i = 0; i < PLAYERS; i++) { Pl& p = g_pl[i]; if (i == owner || !p.in || p.m.dead) continue; if (apart(x, y, p.m.x, p.m.y) < 140 && bodyDist(p, x, y) < r) return i; } return -1; }
static void addHit(Op& o, int who, int dmg) { o.who[o.n] = (u8)who; o.dmg[o.n++] = (u8)dmg; }
static void fireShotgun(Pl& p, float a) {   // five spines in a fan. Each goes through soil and ends at the first centipede it meets, or in the lake
    int me = (int)(&p - g_pl), hits[PLAYERS] = {}; float x0, y0; a = mouth(p, a, x0, y0); Op o = lineOp(OP_SHOTGUN, x0, y0, x0, y0);
    for (int k = 0; k < PELLETS; k++) {
        float b = a + (k - PELLETS / 2) * .05f + rnd(-.015f, .015f), c = cosf(b), s = sinf(b), x = x0, y = y0;
        for (float t = 0; t < PELLET_WAY; t += 1) { x += c; y += s; int who = hitWho(x, y, 6, me); if (who >= 0) { hits[who]++; break; } if (y >= LAKE) { splash(x, .5f); break; } }
        o.px[k] = (short)fl((x - x0) * 16); o.py[k] = (short)fl((y - y0) * 16);
    }
    g_spines = 0; for (int i = 0; i < PLAYERS; i++) if (hits[i]) { g_spines += hits[i]; addHit(o, i, SHOTGUN); } act(p, o);
}
static void fireRail(Pl& p, float a) {   // through everything: soil, and everybody in the way
    int me = (int)(&p - g_pl); float x, y; a = mouth(p, a, x, y); float c = cosf(a), s = sinf(a), l = RAIL_WAY; if (s > 0 && y + s * l > LAKE) { l = tmax(0.f, (LAKE - y) / s); splash(x + c * l, 5); }
    Op o = lineOp(OP_RAIL, x, y, x, y); o.px[0] = (short)fl(c * l * 16); o.py[0] = (short)fl(s * l * 16); o.dug = (u8)(hash2(g_tick, me * 977 + o.px[0]) >> 8);
    for (int i = 0; i < PLAYERS; i++) { Pl& v = g_pl[i]; if (i == me || !v.in || v.m.dead) continue; float ox = nearX(x, v.m.x); bool hit = false; for (int k = 0; k < SEGS && !hit; k++) { float sx = k ? v.body.s[k].x : v.m.x, sy = k ? v.body.s[k].y : v.m.y, t = tclamp((sx - ox) * c + (sy - y) * s, 0.f, l); hit = dist(sx, sy, ox + c * t, y + s * t) < (k ? 6 : 9); } if (hit) addHit(o, i, RAIL); }
    act(p, o);
}
static void fireLaser(Pl& p, float a) {   // a ray that ends at the first thing it meets: somebody, soil or the lake
    int me = (int)(&p - g_pl); float x0, y0; a = mouth(p, a, x0, y0); const float c = cosf(a), s = sinf(a); float x = x0, y = y0; Op o = lineOp(OP_LASER, x0, y0, x0, y0);
    for (float t = 0; t < LASER_WAY; t += 1) { x += c; y += s; int who = hitWho(x, y, 6, me); if (who >= 0) { addHit(o, who, LASER); break; } if (g_solid.get(fl(x), fl(y))) { o.dug = 1; break; } if (y >= LAKE) break; }
    o.px[0] = (short)fl((x - x0) * 16); o.py[0] = (short)fl((y - y0) * 16); act(p, o);
}
static void shoot(Pl& p, int w, float a) {
    p.cool[w] = RELOAD[w]; if (w == W_SHOTGUN) { fireShotgun(p, a); return; } if (w == W_RAIL) { fireRail(p, a); return; } if (w == W_LASER) { fireLaser(p, a); return; }
    Mole& m = p.m; float x, y; a = mouth(p, a, x, y); Proj q = {}; q.kind = w; q.x = x; q.y = y; q.owner = (int)(&p - g_pl); q.id = ++p.nextId; float v = w == W_ROCKET ? ROCKET_AIR : LOB; q.vx = cosf(a) * v; q.vy = sinf(a) * v;
    if (w == W_GRENADE) { q.vx += m.vx * .5f; q.vy += m.vy * .5f; q.fuse = FUSE; } else q.fuse = 100;
    g_proj.push_back(q); act(p, lineOp(w == W_GRENADE ? OP_LOB : OP_SHOOT, x, y, x, y));
}
static void goOff(const Proj& q, int direct) {
    Pl& p = g_pl[q.owner]; int kind = q.kind == W_GRENADE; Op o = lineOp(OP_ROCKET + kind, q.x, q.y, q.x, q.y); float R = blastR(kind); o.dug = (u8)(int)floorf((fabsf(q.vx) + fabsf(q.vy) > 1 ? atan2f(q.vy, q.vx) : -PI / 2) / TAU * 256 + 256.5f);   // which way it was flying; one that lay still blows upward
    for (int i = 0; i < PLAYERS; i++) { Pl& v = g_pl[i]; if (i == q.owner || !v.in || v.m.dead) continue; int dmg = i == direct ? BLAST : blastDmg(tmax(0.f, bodyDist(v, q.x, q.y)) / R); if (dmg > 0) addHit(o, i, dmg); }
    act(p, o);
}
static bool flyRocket(Proj& p) {   // straight through soil, in a faint arc through the air; true when it is gone
    p.age++; if ((p.fuse -= p.drilling ? 3 : 1) <= 0) { goOff(p, -1); return true; }
    float l = tmax(.01f, dist(0, 0, p.vx, p.vy)), c = p.vx / l, s = p.vy / l, x0 = p.x, y0 = p.y; bool in = g_solid.get(fl(p.x + c * 9), fl(p.y + s * 9)); if (p.drilling && !in) in = g_solid.countBox(fl(p.x + c * 8) - 10, fl(p.y + s * 8) - 10, 21, 21) > 90;   // its own hole reaches a little ahead of it
    p.drilling = in; float sp = in ? ROCKET_SOIL : ROCKET_AIR;
    for (int i = 0; i < (int)sp; i++) { p.x += c; p.y += s; int who = hitWho(p.x, p.y, 8, p.owner); if (who >= 0) { goOff(p, who); return true; } if (p.y >= LAKE) { splash(p.x, 8); p.y = LAKE; goOff(p, -1); return true; } }
    if (g_solid.countBox(fl(tmin(x0, p.x)) - 6, fl(tmin(y0, p.y)) - 6, 27, 27)) act(g_pl[p.owner], lineOp(OP_BORE, x0, y0, p.x + c * 2, p.y + s * 2));
    p.vx = c * sp; p.vy = s * sp + (in ? 0 : G_SHOT * .5f); return false;
}
static bool flyGrenade(Proj& p) {   // bounces until its time is up; a centipede in the way sets it off at once
    p.age++; if (--p.fuse <= 0) { goOff(p, -1); return true; } p.vy += G_ISLE; p.rot += p.vx * .09f; int n = tmax(1, (int)ceilf(tmax(fabsf(p.vx), fabsf(p.vy))));
    for (int i = 0; i < n; i++) {
        float ox = p.x, oy = p.y; p.x += p.vx / n; p.y += p.vy / n; int who = hitWho(p.x, p.y, 8, p.owner); if (who >= 0) { goOff(p, who); return true; } if (p.y >= LAKE) { splash(p.x, 2); return true; }
        if (!g_solid.get(fl(p.x), fl(p.y))) continue;
        float nx, ny; groundNormal(fl(p.x), fl(p.y), nx, ny); p.x = ox; p.y = oy; float vn = p.vx * nx + p.vy * ny; if (vn > 0) vn = -vn * .2f; float tx = p.vx - vn * nx, ty = p.vy - vn * ny;
        if (fabsf(vn) > .8f) sfxAt(S_BOUNCE, tmin(1.f, fabsf(vn) * .3f), 1, p.x, p.y); p.vx = tx * .86f - vn * nx * .58f; p.vy = ty * .86f - vn * ny * .58f; break;
    }
    return false;
}
// Smoke behind a shot, in the colors of its owner: small puffs that grow together, painted like the clouds of the sky (drawSmoke in isledraw.h).
// vx, vy: how far the shot came in this tick
static void trail(int kind, int slot, float x, float y, float vx, float vy, int age) {
    if (!inSight(x, y, 90) || g_puffs.size() > 2400) return; x = nearX(x, g_camX + W / 2); const bool rocket = kind == W_ROCKET; float l = sqrtf(vx * vx + vy * vy);
    if (l < 1.5f) { if (!rocket && age % 5 == 0) g_puffs.push_back({ x + rnd(-1, 1), y - 3, rnd(-.1f, .1f), -rnd(.15f, .3f), rnd(1.4f, 2.4f), 0, 14 + (int)rnd(0, 8), slot }); return; }   // a grenade that lies there
    float c = vx / l, s = vy / l; const int n = rocket ? 5 : 3;
    for (int i = 0; i < n; i++) {
        float t = (i + rnd()) / n * l + (rocket ? 4 : 3), o = rnd(-1, 1) * (rocket ? 3.4f : 2.f), r = rnd() < .35f ? rnd(1.5f, 2.6f) : rocket ? rnd(3.4f, 6.2f) : rnd(2.6f, 4.4f);
        g_puffs.push_back({ x - c * t - s * o, y - s * t + c * o, rnd(-.12f, .12f) - c * .15f, rnd(-.22f, .02f) - s * .15f, r, 0, (rocket ? 30 : 22) + (int)rnd(0, 18), slot });
    }
}
static void tickArms() {
    std::vector<Proj> now; now.swap(g_proj);
    for (auto& q : now) { bool gone = q.kind == W_GRENADE ? flyGrenade(q) : flyRocket(q); if (gone) continue; trail(q.kind, q.owner, q.x, q.y, q.vx, q.vy, q.age); if (q.kind == W_GRENADE && q.fuse % 30 == 0) sfxAt(S_TICK, 1, 1, q.x, q.y); g_proj.push_back(q); }
}
static const float NAIL_V = 70;   // pixels a tick, to look at only: they have hit at once
static const int NAIL_SMOKE = 26;   // ticks until the thin smoke behind a spine is gone
static void fxTick() {
    size_t n = 0; for (auto& b : g_bits) { b.x += b.vx; b.y += b.vy; if (b.vx || b.vy) b.vy += 0.09f; if (--b.life > 0 && !(b.vy > 0 && b.life < 60 && g_solid.get(fl(b.x), fl(b.y))) && !(b.vy > 0 && b.y > LAKE)) g_bits[n++] = b; } g_bits.resize(n);
    n = 0; for (auto& b : g_puffs) { b.x += b.vx; b.y += b.vy; b.vx *= .94f; b.vy = b.vy * .94f - .004f; if (++b.t < b.life) g_puffs[n++] = b; } g_puffs.resize(n);
    n = 0; for (auto& b : g_booms) if (++b.t < 26) g_booms[n++] = b; g_booms.resize(n);
    n = 0; for (auto& b : g_nails) if (++b.t < b.len / NAIL_V + 1 + NAIL_SMOKE) g_nails[n++] = b; g_nails.resize(n);
    n = 0; for (auto& b : g_beams) if (++b.t < 30) g_beams[n++] = b; g_beams.resize(n);
    n = 0; for (auto& b : g_rays) if (++b.t < 5) g_rays[n++] = b; g_rays.resize(n);
    n = 0; for (auto& p : g_flashes) if (++p.t < FLASH_LIFE) g_flashes[n++] = p; g_flashes.resize(n);
}

static void landed(Pl& p) {
    Mole& m = p.m; p.drop = 0; sfxAt(S_LAND, 1, .6f, m.x, m.y); sfxAt(S_BOUNCE, .6f, .5f, m.x, m.y); if (&p == &g_pl[g_self]) g_shake = tmax(g_shake, 6.f); if (!inSight(m.x, m.y)) return;
    float x = nearX(m.x, g_camX + W / 2); debris(x - 7, m.y + 9, 8, 34, 2.4f); debris(x + 7, m.y + 9, 8, 34, 2.4f); sparks(x, m.y + 4, 16, HUE_PAL[&p - g_pl]);
}
static void dropFx(const Pl& p) {   // what comes off somebody who falls in
    if (!inSight(p.m.x, p.m.y)) return; const u32* S = HUE_PAL[&p - g_pl]; float x = nearX(p.m.x, g_camX + W / 2); for (int i = 0; i < 3; i++) g_bits.push_back({ x + rnd(-6, 6), p.m.y - rnd(0, 16), rnd(-.3f, .3f), -rnd(.2f, 1.2f), 10 + (int)rnd(0, 16), S[7 + xrand(g_rng) % 4], i ? 1 : 2 });
}
static const int PANIC = 25;   // with this much health or less the legs of the health bar twitch and the heartbeat is heard, more and more towards 0
static float panicOf(const Pl& p) { return p.in && !p.m.dead && p.m.hp > 0 && p.m.hp <= PANIC ? .4f + .6f * (1 - p.m.hp / (float)PANIC) : 0; }
// How fast somebody is can be seen on the body: the legs glow from the tail on, and at the top speed it leaves thin streaks behind, each
// a few pixels long, along the way it is going. They stay where they were left and get shorter
static void heatTick(Pl& p) {
    if (g_headless) return; const float sp = p.m.dead ? 0 : speedOf(p.m); p.heat += (sp / EAT0 - p.heat) * .15f; if (p.m.dead || p.drop > 0 || sp < eatMax(p) - .08f || !inSight(p.m.x, p.m.y, 120)) return; const u32* S = HUE_PAL[&p - g_pl];
    const float c = p.m.vx / sp, s = p.m.vy / sp; for (int i = 0; i < 3; i++) {
        const Seg& q = p.body.s[xrand(g_rng) % SEGS]; float o = rnd(-7, 7), len = rnd(3, 8); Bit b = { nearX(q.x, g_camX + W / 2) - s * o, q.y + c * o, 0, 0, 6 + (int)rnd(0, 7), S[xrand(g_rng) % 3 ? 11 : 0], 1 }; b.tx = -c * len; b.ty = -s * len; g_bits.push_back(b); }
}
// One tick of somebody who is worked out on this PC. arms: may they shoot
static void tickPl(Pl& p, const Input& in, bool arms) {
    Mole& m = p.m; p.kick = p.kick < .05f ? 0 : p.kick * .82f; for (int& c : p.cool) if (c) c--; if (p.draw) p.draw--; if (p.stun) p.stun--; if (p.safe) p.safe--; if (m.flash) m.flash--; p.mx = in.tx; p.my = in.ty; p.aim = atan2f(in.ty - m.y, in.tx - m.x);
    if (in.sel >= 0 && in.sel < WEAPONS && in.sel != p.wep) { p.wep = in.sel; p.draw = DRAW; if (&p == &g_pl[g_self]) sfx(S_CLICK, .7f); }
    if (m.dead) {   // sinking, or in pieces
        if (p.how != BY_LAKE) return; m.vx *= .97f; m.vy += (.42f - m.vy) * .05f; m.x += m.vx; m.y = tmin(m.y + m.vy, (float)WH); if (g_tick % 9 == 0 && inSight(m.x, LAKE)) g_bits.push_back({ m.x + rnd(-5, 5), LAKE - 1.f, 0, -.25f, 9, lakePal()[7], 1 }); crawl(p.body, m.x, m.y, m.face); return;
    }
    if (p.drop > 0) {   // straight down through the air, until the place to start from is there. Whoever is already eating goes right on into the ground with that speed
        m.vx = 0; m.vy = tmin(m.vy + DROP_G, DROP_V); m.dig = -1; m.y += m.vy; dropFx(p); if (m.y >= p.drop) { m.y = p.drop; landed(p); } crawl(p.body, m.x, m.y, m.face); return; }
    float sp = speedOf(m); if (in.dig && !p.stun && (gripping(m, sp > 2 ? m.vy / sp : sinf(p.aim)) || bodyHit(fl(m.x + m.vx), fl(m.y + m.vy)))) eatTick(p); else { m.dig = -1; p.idle = 99; flyTick(p, in); }
    if (arms && in.fire && !p.draw && !p.cool[p.wep]) shoot(p, p.wep, p.bot ? p.b.sa : p.aim);
    if (m.y > LAKE + 3) drown(p); crawl(p.body, m.x, m.y, m.face);
}
// Somebody else: between the last two things that were heard of them
static void glidePl(Pl& p) {
    Mole& m = p.m; p.kick = p.kick < .05f ? 0 : p.kick * .82f; if (p.safe) p.safe--; if (m.flash) m.flash--; p.bt++; float u = tmin(1.f, p.bt * .5f); m.x = lerpf(p.fx, p.tx, u); m.y = lerpf(p.fy, p.ty, u); if (p.drop > 0) { dropFx(p); if (m.y >= p.drop - 10) landed(p); } if (!m.dead || p.how == BY_LAKE) crawl(p.body, m.x, m.y, m.face);
    for (auto& f : p.shots) { float ox = f.x, oy = f.y; if (p.bt < 3) { float k = p.bt == 1 ? .5f : 1; f.x += (f.tx - f.x) * k; f.y += (f.ty - f.y) * k; } trail(f.w.kind, (int)(&p - g_pl), f.x, f.y, f.x - ox, f.y - oy, g_tick); }
}

// ---- the ground grows back ----
// Wherever nobody is looking, it is at once as it was in the beginning. What somebody sees reaches VM pixels past the edges of their
// screen and has round corners. In the last BAND pixels before its end the soil grows into everything a disc of CUT pixels
// doesn't fit into: that rounds the corners of every tunnel that is cut off there, so that nobody finds a straight cut when they come back.
static const int VM = 46, VROUND = 120, BAND = 17, CUT = 7; struct View { int x, y; };   // the upper left corner of the screen
static int viewEdge(int y) { static signed char wob[1024]; static bool made = false; if (!made) { made = true; for (int i = 0; i < 1024; i++) wob[i] = (signed char)((vnoise(i / 7.f, 3.3f, 501) - .5f) * 14); } return wob[y & 1023]; }
static void viewRow(const View& v, int y, int in, u64* mask) {   // in: this much smaller
    int hh = H / 2 + VM - in, hw = W / 2 + VM - in, r = VROUND - in, dy = abs(y - v.y - H / 2); if (dy > hh) return; int cut = 0; if (dy > hh - r) { float e = (float)(dy - (hh - r)); cut = r - (int)sqrtf(r * (float)r - e * e); }
    int c = v.x + W / 2, w = viewEdge(y); spanWords(c - hw + cut + w, c + hw - cut + w, [&](int i, u64 m) { mask[i] |= m; });
}
static void growBack(const View* v, int n) {
    if (!g_regen) return; static Mask thin; static u32 done[LV_MAXH][WWMAX / 64 + 2], pass = 0; pass++; struct Hit { int y, w; u64 d, fill; }; static std::vector<Hit> hits; hits.clear(); const int words = WW / 64;
    for (int y = 0; y < LAKE; y++) {
        u64 see[WWMAX / 64 + 2] = {}, in[WWMAX / 64 + 2] = {}; bool any = false; for (int i = 0; i < n; i++) if (abs(y - v[i].y - H / 2) <= H / 2 + VM) { any = true; viewRow(v[i], y, 0, see); viewRow(v[i], y, BAND, in); }
        u64 *s = g_solid.r[y], *b = g_burn.r[y]; const u64* o = g_orig.r[y];
        for (int w = 1; w <= words; w++) { s[w] |= o[w] & ~see[w]; if (!g_headless) b[w] &= see[w]; if (any) if (u64 d = o[w] & ~s[w] & ~in[w]) hits.push_back({ y, w, d, 0 }); }
    }
    static const int HALF[CUT + 1] = { 7, 7, 7, 6, 6, 5, 4, 2 };
    auto fits = [&](int y, int w) {   // the middles of the discs that fit
        if (y < 0 || y >= WH) return; w = w < 1 ? words : w > words ? 1 : w; if (done[y][w] == pass) return; done[y][w] = pass; u64 a = ~0ull; int x = (w - 1) * 64;
        for (int j = -CUT; j <= CUT && a; j++) { int h = HALF[abs(j)]; for (int k = -h; k <= h && a; k++) a &= ~g_solid.get64(x + k, y + j); } thin.r[y][w] = a; };
    for (auto& h : hits) { for (int j = -CUT; j <= CUT; j++) for (int q = -1; q <= 1; q++) fits(h.y + j, h.w + q); u64 a = 0; int x = (h.w - 1) * 64; for (int j = -CUT; j <= CUT; j++) { int q = HALF[abs(j)]; for (int k = -q; k <= q; k++) a |= thin.get64(x + k, h.y + j); } h.fill = h.d & ~a; }
    for (auto& h : hits) g_solid.r[h.y][h.w] |= h.fill;
}
