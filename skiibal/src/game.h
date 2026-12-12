// game.h - the run: skiing and tricks, the rifle, the skiers that come out of the trees to snowball you, gore, and the
// combo/score rules. Everything here is simulated at a fixed 120 Hz.
#pragma once
#include "world.h"
#include "audio.h"
#include <unordered_set>

static Audio g_au;

// ---------------------------------------------------------------- tuning
static const float GRAV = 9.8f, BALLG = 7.0f, COMBO_T = 3.2f, BOLT_T = 0.36f, RELOAD_T = 1.1f, MAXHP = 100;
static const int MAG = 5;

struct Input { float steer, spinIn, flipIn; bool tuck, brake, jump, grab, fire, scope, reload; };

struct Player {
    vec3 pos, vel; float heading, spin, flip, roll, spinV, flipV;
    float lookYaw, lookPitch, residYaw, residPitch, residRoll;
    bool ground; float airT, grabT, airMaxY;
    float hp, hurtT, crashT, crashSpin; bool dead; float deadT;
    int ammo; float boltT, reloadT, zoom, recoil;
    float tuckK, carve; u32 lastCloseTree; float startZ; float aliveT;
    float jumpBuf, coyote;
};
struct Enemy {
    vec3 pos, vel; float heading, lean, vy, dhdt; int type; bool air, alive;
    float throwT, windT; int volley; float lat, fwd, wob, chainT; vec3 chainDir; vec3 jacket, pants, hat; u32 id; float anim, hitT;
};
struct Ball { vec3 p, v; float life; bool whiz; float dmg; };
struct Gib { vec3 p, v, w; vec3 ax[3]; vec3 half; vec3 col; float life, bleed; int kind; };
struct Part { vec3 p, v; float life, max, size; vec3 col; int kind; };    // 0 blood 1 snow 2 mist 3 spark 4 chip
struct Decal { vec3 p, n; float size, rot; vec3 col; };
struct Tracer { vec3 a, b; float t; };
struct Popup { char s[64]; float t; vec3 col; int size; };
struct Splat { float x, y, r, t; };

struct Score {
    long long total, pending, bestCombo; int mult; float comboT; int kills, streak, bestStreak, shots, hits, heads, tricks;
};

static int g_state = 0; enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_OVER };
static Player P; static Score S;
static std::vector<Enemy> EN; static std::vector<Ball> BALLS; static std::vector<Gib> GIBS; static std::vector<Part> PARTS; static std::vector<Tracer> TRACERS;
static std::vector<Popup> POPS; static std::vector<Splat> SPLATS;
static Decal DECALS[1400]; static int g_decalN = 0, g_decalAt = 0;
static std::unordered_set<u32> g_deadSnowmen;
static float g_spawnT = 3, g_playT = 0, g_hitstop = 0, g_shake = 0, g_red = 0, g_white = 0, g_hitmark = 0, g_headmark = 0, g_slowmo = 1;
static bool g_god = false, g_attract = false; static u32 g_enemyId = 1;
static float g_runSpeedMax = 0, g_lastKillDist = 0;
static float g_rush = 0, g_fovKick = 0, g_dip = 0;   // speed-feel: boost glow, FOV punch, landing camera dip
static long long g_best = 0;

// ---------------------------------------------------------------- helpers
static vec3 rndSphere() { for (;;) { vec3 v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); float l = dot(v, v); if (l > 0.01f && l <= 1) return v; } }
static float raySphere(vec3 o, vec3 d, vec3 c, float r) { vec3 m = o - c; float b = dot(m, d), cc = dot(m, m) - r * r; if (cc > 0 && b > 0) return -1; float disc = b * b - cc; if (disc < 0) return -1; float t = -b - sqrtf(disc); return t < 0 ? 0 : t; }
static vec3 flatv(vec3 v) { return V(v.x, 0, v.z); }
static void bodyBasis(float yaw, float flip, float roll, vec3& F, vec3& R, vec3& U) {
    vec3 F0 = V(sinf(yaw), 0, cosf(yaw)), R0 = V(cosf(yaw), 0, -sinf(yaw)), U0 = V(0, 1, 0);
    vec3 F1 = F0 * cosf(flip) + U0 * sinf(flip), U1 = U0 * cosf(flip) - F0 * sinf(flip);
    R = R0 * cosf(roll) + U1 * sinf(roll); U = U1 * cosf(roll) - R0 * sinf(roll); F = F1;
}
static void playerBasis(vec3& F, vec3& R, vec3& U) { bodyBasis(P.heading + P.spin + P.residYaw, P.flip + P.residPitch, P.roll + P.residRoll, F, R, U); }
static vec3 listenerRight() { vec3 F, R, U; playerBasis(F, R, U); return R; }
static void sfxAt(int id, vec3 p, float gain, float ref, float rate = 1) { g_au.at(id, p - (P.pos + V(0, 1.5f, 0)), listenerRight(), gain, ref, rate); }

static void popup(const char* s, vec3 col, int size = 1) { if (!g_attract) LOG("  %s", s); Popup p; snprintf(p.s, sizeof p.s, "%s", s); p.t = 0; p.col = col; p.size = size; POPS.insert(POPS.begin(), p); if (POPS.size() > 7) POPS.pop_back(); }
static const vec3 C_GOLD = { 1.0f, 0.82f, 0.25f }, C_RED = { 1.0f, 0.25f, 0.2f }, C_WHITE = { 1, 1, 1 }, C_CYAN = { 0.4f, 0.95f, 1.0f }, C_PINK = { 1.0f, 0.45f, 0.8f }, C_GREEN = { 0.5f, 1.0f, 0.45f };

// every scoring move kicks you downhill a little harder: the better you play, the faster you go
static void rush(float dv) {
    if (P.crashT > 0 || P.dead) return;
    vec3 h = flatv(P.vel); float s = len(h); if (s < 1) return;
    float add = dv * clampf((64 - len(P.vel)) / 18, 0, 1); P.vel = P.vel + h * (add / s);
    g_rush = tmin(1.0f, g_rush + dv * 0.12f); g_fovKick = tmin(16.0f, g_fovKick + dv * 1.8f);
    if (dv >= 2.5f) g_au.ui(S_WHIZ, 0.3f, 0.75f);
}
static void event(const char* name, int pts, vec3 col, int multAdd = 1) {
    if (g_attract) return;
    rush(1.0f + tmin(multAdd, 4) * 0.9f);
    S.pending += pts; S.mult = tmin(99, S.mult + multAdd); S.comboT = COMBO_T;
    char b[80]; snprintf(b, sizeof b, "%s +%d", name, pts); popup(b, col);
    g_au.ui(S_COMBO, 0.32f, 1 + tmin(S.mult, 24) * 0.045f);
}
static void bank() {
    if (S.pending > 0 && S.mult > 0) {
        long long v = S.pending * S.mult; S.total += v; if (v > S.bestCombo) S.bestCombo = v;
        char b[64]; snprintf(b, sizeof b, "+%lld", v); popup(b, C_GOLD, 2); g_au.ui(S_BANK, 0.45f, v > 5000 ? 0.85f : 1.0f);
        if (v >= 3000) g_au.jungle.sting = true;
    }
    S.pending = 0; S.mult = 0; S.comboT = 0;
}
static void dropCombo(const char* why) {
    if (S.pending > 0) { popup(why, C_RED, 1); g_au.ui(S_DROP, 0.45f); }
    S.pending = 0; S.mult = 0; S.comboT = 0;
}

// ---------------------------------------------------------------- particles, decals, gore
static void decal(vec3 p, float size, vec3 col) {
    Decal& d = DECALS[g_decalAt]; g_decalAt = (g_decalAt + 1) % 1400; if (g_decalN < 1400) g_decalN++;
    d.p = V(p.x, meshH(p.x, p.z) + 0.05f, p.z); d.n = groundN(p.x, p.z); d.size = size; d.rot = rnd(0, 2 * PI); d.col = col;
}
static vec3 bloodCol() { float k = rnd(0.55f, 1.0f); return V(0.55f * k + 0.08f, 0.02f * k, 0.03f * k); }
static void part(vec3 p, vec3 v, float life, float size, vec3 col, int kind) { if (PARTS.size() > 4000) return; Part q = { p, v, life, life, size, col, kind }; PARTS.push_back(q); }
static void snowPuff(vec3 p, vec3 v, int n, float spread, float size = 0.25f) { for (int i = 0; i < n; i++) part(p, v + rndSphere() * spread + V(0, rnd(0, spread * 0.6f), 0), rnd(0.4f, 1.0f), size * rnd(0.6f, 1.4f), V(0.95f, 0.97f, 1.0f) * rnd(0.88f, 1.0f), 1); }
static void addGib(vec3 p, vec3 v, vec3 half, vec3 col, int kind, float bleed) {
    if (GIBS.size() > 500) GIBS.erase(GIBS.begin(), GIBS.begin() + 40);
    Gib g; g.p = p; g.v = v; g.w = rndSphere() * rnd(6, 22); g.ax[0] = V(1, 0, 0); g.ax[1] = V(0, 1, 0); g.ax[2] = V(0, 0, 1); g.half = half; g.col = col; g.life = 40; g.bleed = bleed; g.kind = kind; GIBS.push_back(g);
}
// a man into a mass of blood and bones
static void gore(const Enemy& e, vec3 dir, bool head, float power) {
    float sc = e.type == 2 ? 1.25f : 1.0f; vec3 base = e.pos, vel = e.vel * 0.85f; vec3 bone = V(0.93f, 0.90f, 0.80f);
    auto kick = [&](float k) { return vel + dir * (rnd(5, 13) * k * power) + rndSphere() * rnd(3, 9) * k + V(0, rnd(3, 8) * k, 0); };
    addGib(base + V(0, 1.62f, 0) * sc, kick(head ? 1.6f : 1.0f), V(0.12f, 0.13f, 0.14f) * sc, bone, 1, 1.5f);                                     // skull
    addGib(base + V(0, 1.10f, 0) * sc, kick(0.8f), V(0.045f, 0.30f, 0.045f) * sc, bone, 2, 1.0f);                                                   // spine
    for (int i = 0; i < 4; i++) addGib(base + V(0, 1.0f + i * 0.08f, 0) * sc, kick(1.0f), V(0.17f, 0.025f, 0.07f) * sc, bone, 3, 0.4f);           // ribs
    for (int i = 0; i < 2; i++) addGib(base + V(i ? 0.12f : -0.12f, 0.5f, 0) * sc, kick(0.9f), V(0.04f, 0.24f, 0.04f) * sc, bone, 2, 0.8f);       // femurs
    for (int i = 0; i < 2; i++) addGib(base + V(i ? 0.3f : -0.3f, 1.2f, 0) * sc, kick(1.1f), V(0.03f, 0.17f, 0.03f) * sc, bone, 2, 0.6f);         // arms
    addGib(base + V(0, 0.95f, 0) * sc, kick(0.7f), V(0.14f, 0.09f, 0.12f) * sc, V(0.75f, 0.70f, 0.62f), 3, 1.0f);                                  // pelvis
    for (int i = 0; i < 10; i++) { float s = rnd(0.05f, 0.13f) * sc; addGib(base + V(rnd(-.2f, .2f), rnd(0.5f, 1.6f), rnd(-.2f, .2f)) * sc, kick(1.2f), V(s, s * rnd(0.6f, 1.2f), s), bloodCol() * 1.3f, 4, 2.0f); }
    for (int i = 0; i < 3; i++) addGib(base + V(0, 1.1f, 0) * sc, kick(1.0f), V(0.16f, 0.11f, 0.03f) * sc, e.jacket, 5, 0.5f);                    // jacket
    addGib(base + V(0, 1.78f, 0) * sc, kick(1.4f) + V(0, 4, 0), V(0.13f, 0.07f, 0.13f) * sc, e.hat, 6, 0);                                         // beanie
    for (int i = 0; i < (e.type == 1 ? 1 : 2); i++) addGib(base + V(i ? 0.15f : -0.15f, 0.05f, 0), vel * 1.05f + V(rnd(-3, 3), rnd(4, 9), rnd(-3, 3)) + dir * 4,
        e.type == 1 ? V(0.2f, 0.025f, 0.7f) : V(0.05f, 0.02f, 0.85f), e.type == 1 ? V(0.15f, 0.9f, 0.4f) : V(0.95f, 0.8f, 0.15f), 7, 0);             // skis / board
    for (int i = 0; i < 140; i++) part(base + V(rnd(-.2f, .2f), rnd(0.4f, 1.7f), rnd(-.2f, .2f)) * sc, kick(rnd(0.6f, 1.5f)), rnd(0.8f, 2.2f), rnd(0.05f, 0.13f), bloodCol(), 0);
    for (int i = 0; i < 22; i++) part(base + V(0, rnd(0.8f, 1.6f), 0) * sc + rndSphere() * 0.4f, vel * 0.9f + dir * rnd(1, 5) + rndSphere() * 4.5f, rnd(0.25f, 0.6f), rnd(0.10f, 0.26f), bloodCol() * rnd(0.8f, 1.5f), 2);
    for (int i = 0; i < 6; i++) addGib(base + V(rnd(-.2f, .2f), rnd(0.6f, 1.5f), rnd(-.2f, .2f)) * sc, vel * 0.9f + dir * rnd(2, 6) + rndSphere() * 4 + V(0, rnd(2, 6), 0), V(0.025f, rnd(0.08f, 0.16f), 0.025f) * sc, bone, 2, 0.3f);   // splinters
    for (int i = 0; i < 16; i++) { float a = rnd(0, 2 * PI), r = rnd(0, 1.6f); decal(base + V(cosf(a) * r, 0, sinf(a) * r) + flatv(dir) * rnd(0, 2.5f), rnd(0.25f, 0.6f), bloodCol()); }
}

static void killEnemy(Enemy& e, vec3 dir, bool head, int cause, float power = 1);
static void hurtPlayer(float dmg, const char* why);

// ---------------------------------------------------------------- spawning
static void spawnEnemy() {
    Enemy e = {}; float distKm = (P.pos.z - P.startZ) / 1000.0f; vec3 fh = norm(flatv(P.vel)); if (len(flatv(P.vel)) < 3) fh = V(sinf(P.heading), 0, cosf(P.heading));
    int side = rnd() < 0.5f ? -1 : 1; float ahead = rnd(-5, 85);
    vec3 at = P.pos + fh * ahead; float z = at.z; float x = pathX(z) + side * rnd(32, 50);
    for (int tries = 0; tries < 8; tries++) {   // not inside a trunk
        bool clear = true; forTrees(x, z, 2.5f, [&](const Tree& t) { float dx = t.x - x, dz = t.z - z; if (dx * dx + dz * dz < 2.0f) clear = false; });
        if (clear) break; x += side * 1.7f; z += rnd(-2, 2);
    }
    e.pos = V(x, groundH(x, z), z); e.vel = flatv(P.vel) * 0.7f; e.heading = atan2f(fh.x, fh.z); e.alive = true; e.id = g_enemyId++;
    e.type = 0; float r = rnd(); if (distKm > 0.35f && r < 0.3f) e.type = 1; if (distKm > 0.9f && r > 0.78f) e.type = 2;
    e.lat = (rnd(8, 22) + (e.type == 2 ? 6 : 0)) * side; e.fwd = rnd(-18, 32); e.wob = rnd(0, 10); e.throwT = rnd(1.5f, 3.0f);
    static const vec3 J[6] = { { 0.9f, 0.15f, 0.1f }, { 1.0f, 0.5f, 0.05f }, { 0.55f, 0.2f, 0.75f }, { 0.1f, 0.6f, 0.75f }, { 0.95f, 0.85f, 0.1f }, { 0.9f, 0.3f, 0.55f } };
    e.jacket = e.type == 1 ? V(0.25f, 0.75f, 0.2f) : e.type == 2 ? V(0.45f, 0.12f, 0.5f) : J[e.id % 6];
    e.pants = e.type == 2 ? V(0.12f, 0.12f, 0.14f) : V(0.15f, 0.17f, 0.25f) * rnd(0.8f, 1.3f); e.hat = J[(e.id * 7 + 3) % 6];
    EN.push_back(e);
}

// ---------------------------------------------------------------- the player
static void crash(const char* why, float dmg) {
    if (P.crashT > 0) return;
    P.crashT = 1.0f; P.crashSpin = rnd() < 0.5f ? -8.5f : 8.5f; P.vel = P.vel * 0.5f; g_rush = 0; g_fovKick = 0; g_shake = tmax(g_shake, 1.2f); g_red = tmax(g_red, 0.5f);
    dropCombo("COMBO LOST"); popup(why, C_RED, 2); g_au.ui(S_CRASH, 0.8f); snowPuff(P.pos + V(0, 0.5f, 0), P.vel * 0.5f, 40, 4, 0.35f);
    if (!g_god && !g_attract) { P.hp -= dmg; P.hurtT = 0; if (P.hp <= 0) { P.hp = 0; P.dead = true; P.deadT = 0; g_au.ui(S_OVER, 0.7f); } }
}
static void hurtPlayer(float dmg, const char* why) {
    g_red = tmax(g_red, 0.75f); g_shake = tmax(g_shake, 0.7f); g_au.ui(S_HURT, 0.6f); g_au.ui(S_SNOWHIT, 0.7f);
    for (int i = 0; i < 4; i++) { Splat s = { rnd(80, 560.0f), rnd(50, 310.0f), rnd(25, 70), 0 }; SPLATS.push_back(s); }
    if (g_god || g_attract) return;
    if (S.pending > 0) dropCombo(why);
    P.hp -= dmg; P.hurtT = 0; P.vel = P.vel * 0.93f;
    if (P.hp <= 0) { P.hp = 0; P.dead = true; P.deadT = 0; P.crashT = 3; P.crashSpin = 6; g_au.ui(S_OVER, 0.7f); popup("WIPED OUT", C_RED, 2); }
}
static const char* spinName(int halfs) { static char b[16]; snprintf(b, sizeof b, "%d", halfs * 180); return b; }
static void land() {
    vec3 n = groundN(P.pos.x, P.pos.z); float impact = -dot(P.vel, n);
    vec3 vh = flatv(P.vel); float velYaw = len(vh) > 1 ? atan2f(vh.x, vh.z) : P.heading + P.spin;
    float body = P.heading + P.spin, dy = wrapAngle(body - velYaw), fl = wrapAngle(P.flip); bool sw = fabsf(dy) > PI / 2;
    float yawErr = sw ? PI - fabsf(dy) : fabsf(dy);
    bool clean = fabsf(fl) < 1.0f && yawErr < 0.9f;
    P.vel = P.vel - n * dot(P.vel, n); P.pos.y = groundH(P.pos.x, P.pos.z); P.ground = true;
    float air = P.airT;
    if (air > 0.3f && !clean) {
        P.heading = velYaw; P.residYaw = wrapAngle(body - velYaw); P.spin = 0; P.residPitch = fl; P.flip = 0; P.spinV = P.flipV = 0; P.airT = 0;
        crash("WIPEOUT", 18); return;
    }
    P.residYaw = wrapAngle(body - velYaw); P.heading = velYaw; P.residPitch = fl; P.spin = 0; P.flip = 0; P.spinV = P.flipV = 0;
    g_au.ui(S_LAND, clampf(0.2f + impact * 0.04f, 0.1f, 0.8f), 1.0f);
    g_dip = tmax(g_dip, clampf(impact * 0.028f, 0.04f, 0.45f)); g_shake = tmax(g_shake, clampf(impact * 0.035f, 0, 0.5f));
    snowPuff(P.pos, P.vel * 0.4f, (int)clampf(impact * 3, 4, 40), 2.5f, 0.3f);
    if (impact > 15) { P.vel = P.vel * 0.8f; if (!g_god && !g_attract) { P.hp -= (impact - 15) * 2.5f; P.hurtT = 0; g_red = tmax(g_red, 0.4f); } g_shake = tmax(g_shake, 0.6f); }
    else P.vel = P.vel * (1 - tmin(0.15f, impact * 0.008f));
    P.airT = 0;
}
// the trick, scored on landing (spin and flip are read before land() clears them)
static void scoreTrick(float spinTot, float flipTot, float air, float grabT, bool sw) {
    if (air < 0.35f) return;
    int halfs = (int)floorf(fabsf(spinTot) / PI + 0.5f), flips = (int)floorf(fabsf(flipTot) / (2 * PI) + 0.5f);
    char name[64] = ""; int pts = 0, parts = 0;
    if (halfs > 0) { strcat(name, spinName(halfs)); pts += halfs * halfs * 60 + halfs * 90; parts++; }
    if (flips > 0) {
        if (name[0]) strcat(name, " ");
        static const char* M[5] = { "", "", "DOUBLE ", "TRIPLE ", "QUAD " }; strcat(name, M[tmin(flips, 4)]); strcat(name, flipTot > 0 ? "BACKFLIP" : "FRONTFLIP");
        pts += 600 * flips + 300 * flips * (flips - 1); parts += flips;
    }
    if (grabT > 0.25f) { if (name[0]) strcat(name, " + "); strcat(name, "MUTE GRAB"); pts += 80 + (int)(grabT * 220); parts++; }
    if (sw && halfs > 0) { strcat(name, " SWITCH"); pts += 100; }
    if (air > 1.6f) { if (name[0]) strcat(name, " + "); strcat(name, "BIG AIR"); pts += (int)(air * 120); parts++; }
    if (!parts && air > 0.8f) { strcpy(name, "AIR"); pts = (int)(air * 70); parts = 1; }
    if (!parts) return;
    S.tricks++; event(name, pts, C_CYAN, parts); g_au.ui(S_TRICK, 0.45f, 1 + tmin(parts, 6) * 0.04f);
}
static void doLanding() {
    float spinTot = P.spin, flipTot = P.flip, air = P.airT, grab = P.grabT; float body = P.heading + P.spin; vec3 vh = flatv(P.vel);
    float velYaw = len(vh) > 1 ? atan2f(vh.x, vh.z) : body; bool sw = fabsf(wrapAngle(body - velYaw)) > PI / 2;
    bool wasCrash = P.crashT > 0;
    land();
    if (P.crashT > 0 && !wasCrash) return;
    scoreTrick(spinTot, flipTot, air, grab, sw);
}

static void updatePlayer(float dt, const Input& in) {
    P.aliveT += dt; P.hurtT += dt;
    P.residYaw *= expf(-dt * 8); P.residPitch *= expf(-dt * 8); P.residRoll *= expf(-dt * 6);
    if (!P.dead && P.hurtT > 3.0f && P.hp < MAXHP) P.hp = tmin(MAXHP, P.hp + 5 * dt);
    // the rifle's clock
    P.recoil *= expf(-dt * 9); if (P.boltT > 0) { P.boltT -= dt; }
    if (P.reloadT > 0) { P.reloadT -= dt; if (P.reloadT <= 0) { P.ammo = MAG; g_au.ui(S_MAGIN, 0.4f); } }
    if (!P.dead && P.reloadT <= 0 && P.ammo < MAG && (in.reload || (P.ammo == 0 && P.boltT <= 0))) { P.reloadT = RELOAD_T; g_au.ui(S_MAGOUT, 0.4f); }
    float zt = in.scope && P.reloadT <= 0 && P.crashT <= 0 && !P.dead ? 1.0f : 0.0f; P.zoom += (zt - P.zoom) * tmin(1.0f, dt * 14);

    vec3 n = groundN(P.pos.x, P.pos.z); float speed = len(P.vel);
    P.carve = 0;
    if (P.crashT > 0 || P.dead) {
        // tumbling: no control, the body rolls, the snow slows you
        P.crashT -= dt; if (P.dead) P.deadT += dt;
        P.roll += P.crashSpin * dt; P.crashSpin *= expf(-dt * 2.2f);
        P.vel.y -= GRAV * dt; P.pos = P.pos + P.vel * dt; float h = groundH(P.pos.x, P.pos.z);
        if (P.pos.y <= h) { P.pos.y = h; P.vel = P.vel - n * dot(P.vel, n); float s = len(P.vel); if (s > 0) P.vel = P.vel * (tmax(0.0f, s - 9 * dt) / s); P.ground = true; }
        if (speed > 4 && rnd() < 0.5f) snowPuff(P.pos + V(0, 0.3f, 0), P.vel * 0.3f, 1, 1.5f, 0.3f);
        if (P.crashT <= 0 && !P.dead) {
            vec3 vh = flatv(P.vel); float vy = len(vh) > 2 ? atan2f(vh.x, vh.z) : atan2f(pathX(P.pos.z + 20) - P.pos.x, 20.0f);
            P.residYaw = wrapAngle(P.heading + P.spin - vy); P.heading = vy; P.spin = 0; P.residPitch = wrapAngle(P.flip); P.flip = 0; P.residRoll = wrapAngle(P.roll); P.roll = 0; P.crashT = 0;
        }
        return;
    }
    P.tuckK += ((in.tuck ? 1.0f : 0.0f) - P.tuckK) * tmin(1.0f, dt * 12);
    // jump buffering + coyote time: a press just before the lip or just after it still counts
    if (in.jump) P.jumpBuf = 0.14f; else P.jumpBuf -= dt;
    if (P.ground) P.coyote = 0.11f; else P.coyote -= dt;
    if (!P.ground && P.jumpBuf > 0 && P.coyote > 0) {
        P.vel.y = tmax(P.vel.y, 0.0f) + 6.8f; P.jumpBuf = 0; P.coyote = 0; g_au.ui(S_JUMP, 0.45f); snowPuff(P.pos, P.vel * 0.2f, 10, 1.5f);
    }
    if (P.ground) {
        vec3 g = V(0, -GRAV, 0), gt = g - n * dot(g, n);
        float turn = (2.7f - tmin(0.8f, speed * 0.014f)) * (in.brake ? 1.25f : 1.0f);
        P.heading += in.steer * turn * dt;
        vec3 f = V(sinf(P.heading), 0, cosf(P.heading)); f = norm(f - n * dot(f, n)); vec3 side = norm(cross(n, f));
        P.vel = P.vel + gt * dt;
        float vf = dot(P.vel, f), vs = dot(P.vel, side);
        float grip = in.brake ? 12.0f : 8.5f; float nvs = vs * expf(-grip * dt); float lost = fabsf(vs - nvs);
        vf += (vf >= 0 ? 1 : -1) * lost * (in.brake ? 0.1f : 0.62f); vs = nvs; P.carve = tmin(1.0f, lost * 12);
        float c = 0.0023f - 0.0010f * P.tuckK + (in.brake ? 0.012f : 0), fr = 0.3f + (in.brake ? 6.5f : 0);
        float drag = (c * speed * speed + fr) * dt; vf = vf >= 0 ? tmax(0.0f, vf - drag) : tmin(0.0f, vf + drag);
        if (in.tuck && vf < 17) vf += 8.0f * dt;   // skate when slow
        P.vel = f * vf + side * vs;
        P.roll += (-in.steer * tmin(1.0f, speed / 18) * 0.3f - P.roll) * tmin(1.0f, dt * 13);
        if (P.jumpBuf > 0) { P.jumpBuf = 0; P.coyote = 0; P.vel = P.vel + n * 6.6f + V(0, 0.8f, 0); P.ground = false; P.airT = 0; P.spin = P.flip = 0; P.grabT = 0; g_au.ui(S_JUMP, 0.45f); snowPuff(P.pos, P.vel * 0.2f, 10, 1.5f); g_dip = tmax(g_dip, 0.12f); }
        P.pos = P.pos + P.vel * dt;
        float h = groundH(P.pos.x, P.pos.z);
        if (P.ground) {
            if (P.pos.y > h + 0.03f) { P.ground = false; P.airT = 0; P.spin = P.flip = 0; P.grabT = 0; P.airMaxY = P.pos.y; }
            else { P.pos.y = h; vec3 n2 = groundN(P.pos.x, P.pos.z); P.vel = P.vel - n2 * dot(P.vel, n2); }
        }
        // spray when carving hard
        if (P.carve > 0.3f && speed > 8 && rnd() < P.carve) { vec3 R0 = V(cosf(P.heading), 0, -sinf(P.heading)); part(P.pos + R0 * (in.steer > 0 ? -0.4f : 0.4f), P.vel * 0.6f + R0 * (in.steer > 0 ? -3.0f : 3.0f) + V(0, rnd(1, 3), 0), rnd(0.3f, 0.7f), rnd(0.1f, 0.25f), V(0.96f, 0.98f, 1), 1); }
    } else {
        P.airT += dt; P.vel.y -= GRAV * dt; float s2 = speed; P.vel = P.vel * (1 - 0.0016f * s2 * dt);
        P.spinV += (in.spinIn * 8.0f - P.spinV) * tmin(1.0f, dt * 24); P.flipV += (in.flipIn * 7.0f - P.flipV) * tmin(1.0f, dt * 24);
        P.spin += P.spinV * dt; P.flip += P.flipV * dt; P.roll *= expf(-dt * 4);
        if (in.grab) P.grabT += dt;
        P.pos = P.pos + P.vel * dt; P.airMaxY = tmax(P.airMaxY, P.pos.y);
        if (P.pos.y <= groundH(P.pos.x, P.pos.z)) doLanding();
    }
    // things you can hit
    float spd = len(P.vel);
    forTrees(P.pos.x, P.pos.z, 4.5f, [&](const Tree& t) {
        if (P.pos.y > t.y + t.h * 0.95f || P.crashT > 0) return;
        float dx = P.pos.x - t.x, dz = P.pos.z - t.z, d = sqrtf(dx * dx + dz * dz), rr = t.r + 0.4f;
        if (d < rr) {
            vec3 out = d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0); P.pos = P.pos + out * (rr - d + 0.05f);
            sfxAt(S_TREE, V(t.x, P.pos.y + 1, t.z), 0.9f, 10); for (int i = 0; i < 20; i++) part(V(t.x, P.pos.y + rnd(1, 4), t.z) + out * 0.5f, rndSphere() * 4 + V(0, -1, 0), rnd(0.6f, 1.4f), rnd(0.1f, 0.3f), V(0.95f, 0.97f, 1), 1);
            if (spd > 7) crash("TREE!", 25); else P.vel = P.vel - out * tmin(0.0f, dot(P.vel, out));
        } else if (d < rr + 1.5f && spd > 17 && t.id != P.lastCloseTree && P.pos.y < t.y + t.h * 0.6f) { P.lastCloseTree = t.id; event("CLOSE CALL", 40, C_GREEN); }
    });
    forRocks(P.pos.x, P.pos.z, 4, [&](const Rock& r) {
        if (P.crashT > 0) return; float dx = P.pos.x - r.x, dz = P.pos.z - r.z, d = sqrtf(dx * dx + dz * dz), rr = r.s * 0.85f + 0.3f;
        if (d < rr && P.pos.y < r.y + r.s * 0.75f) { vec3 out = d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0); P.pos = P.pos + out * (rr - d + 0.05f); if (spd > 7) crash("ROCK!", 20); }
    });
    { int k = (int)floorf(P.pos.z / PYL + 0.5f); float pz = k * PYL, px = liftX(pz), dx = P.pos.x - px, dz = P.pos.z - pz, d = sqrtf(dx * dx + dz * dz);
      if (d < 0.9f && P.pos.y < groundH(px, pz) + PYLH && P.crashT <= 0) { vec3 out = d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0); P.pos = P.pos + out * (0.95f - d); sfxAt(S_TREE, V(px, P.pos.y + 1, pz), 0.8f, 10, 0.6f); crash("LIFT TOWER!", 25); } }
    { Cabin c; if (cabinNear(P.pos.x, P.pos.z, c, 0.4f) && P.pos.y < c.y + 4.5f && P.crashT <= 0) {
        float ox = P.pos.x - c.x, oz = P.pos.z - c.z, px = c.hw + 0.4f - fabsf(ox), pz = c.hd + 0.4f - fabsf(oz);
        if (px < pz) P.pos.x += (ox > 0 ? px : -px); else P.pos.z += (oz > 0 ? pz : -pz); sfxAt(S_TREE, P.pos, 0.9f, 10, 0.5f); if (spd > 7) crash("CABIN!", 25); } }
    { int k = (int)floorf(P.pos.z / SMC); for (int kk = k - 1; kk <= k + 1; kk++) { Snowman m; if (!snowmanAt(kk, m) || g_deadSnowmen.count(m.id)) continue;
        float dx = P.pos.x - m.x, dz = P.pos.z - m.z; if (dx * dx + dz * dz < 1.0f && P.pos.y < m.y + 1.8f) { g_deadSnowmen.insert(m.id); snowPuff(V(m.x, m.y + 0.9f, m.z), P.vel * 0.6f, 50, 4, 0.35f); g_au.ui(S_PUFF, 0.6f); event("SNOWMAN SMASH", 60, C_WHITE); } } }
    // combo clock: frozen in the air, as it should be
    if (S.mult > 0 && P.ground && P.crashT <= 0) { S.comboT -= dt; if (S.comboT <= 0) bank(); }
    g_runSpeedMax = tmax(g_runSpeedMax, spd);
}

// ---------------------------------------------------------------- enemies
static void enemyThrow(Enemy& e) {
    vec3 F0 = V(sinf(e.heading), 0, cosf(e.heading)), R0 = V(F0.z, 0, -F0.x); float sc = e.type == 2 ? 1.25f : 1.0f;
    vec3 from = e.pos + V(0, 1.9f * sc, 0) + R0 * 0.3f; vec3 tgt = P.pos + V(0, 1.0f, 0);
    float d = len(tgt - from), t = clampf(d / 30.0f, 0.35f, 2.1f);
    float distKm = (P.pos.z - P.startZ) / 1000.0f; float err = (0.9f + d * 0.03f) * (1.2f - tmin(0.5f, distKm * 0.15f));
    vec3 pred = tgt + flatv(P.vel) * t + V(rnd(-1, 1), rnd(-0.4f, 0.6f), rnd(-1, 1)) * err;
    Ball b; b.p = from; b.v = (pred - from) * (1.0f / t) + V(0, 0.5f * BALLG * t, 0); b.life = 4; b.whiz = false; b.dmg = e.type == 2 ? 17.0f : 12.0f;
    BALLS.push_back(b); sfxAt(S_THROW, from, 0.5f, 12, rnd(0.9f, 1.15f));
}
static void killEnemy(Enemy& e, vec3 dir, bool head, int cause, float power) {
    if (!e.alive) return; e.alive = false;
    gore(e, dir, head, power);
    sfxAt(S_GIB, e.pos + V(0, 1, 0), 1.0f, 25, rnd(0.9f, 1.1f)); sfxAt(S_BONES, e.pos + V(0, 1, 0), 0.6f, 15, rnd(0.9f, 1.2f));
    if (!g_attract) { g_hitstop = tmax(g_hitstop, 0.055f); }
    g_shake = tmax(g_shake, 0.35f);
    for (auto& o : EN) if (o.alive && &o != &e && o.chainT <= 0) { vec3 d = o.pos - e.pos; if (len(d) < 4.8f) { o.chainT = rnd(0.10f, 0.2f); o.chainDir = norm(d + V(0, 0.5f, 0)); } }
    if (!g_attract) { S.kills++; if (P.hp < MAXHP) P.hp = tmin(MAXHP, P.hp + 4); }
    (void)cause;
}
static void updateEnemies(float dt) {
    vec3 pf = flatv(P.vel); if (len(pf) < 3) pf = V(sinf(P.heading), 0, cosf(P.heading)); pf = norm(pf); vec3 pr = V(pf.z, 0, -pf.x);
    float distKm = (P.pos.z - P.startZ) / 1000.0f, rateMul = 1 + tmin(1.6f, distKm * 0.35f + g_playT / 240.0f), pspeed = len(flatv(P.vel));
    for (auto& e : EN) {
        if (!e.alive) continue;
        if (e.chainT > 0) { e.chainT -= dt; if (e.chainT <= 0) { killEnemy(e, e.chainDir, false, 1, 1.3f); if (!g_attract) event("CHAIN REACTION", 220, C_PINK); continue; } }
        e.wob += dt; e.anim += dt; e.hitT -= dt;
        float maxS = e.type == 1 ? 56.0f : e.type == 2 ? 46.0f : 51.0f;
        float lat = e.lat + 4 * sinf(e.wob * 0.6f + (float)(e.id % 7)), fw = e.fwd + 6 * sinf(e.wob * 0.37f + (float)(e.id % 5));
        vec3 target = P.pos + pr * lat + pf * fw; { float px = pathX(target.z); target.x = clampf(target.x, px - 17, px + 17); }   // out of the trees and onto the run
        vec3 to = flatv(target - e.pos);
        vec3 vh = flatv(e.vel);
        vec3 corr = to * 0.85f; float cl = len(corr); if (cl > 24) corr = corr * (24 / cl);
        vec3 want = flatv(P.vel) + corr;
        // ski round the trees, keep apart from each other and from you
        vec3 vd = len(vh) > 1 ? norm(vh) : pf; vec3 vr = V(vd.z, 0, -vd.x);
        bool killed = false;
        float look = 7 + len(vh) * 0.55f;
        forTrees(e.pos.x, e.pos.z, look + 2, [&](const Tree& t) {
            if (killed) return; vec3 d = V(t.x - e.pos.x, 0, t.z - e.pos.z); float dist = len(d);
            if (dist < t.r + 0.3f && e.pos.y < t.y + t.h * 0.9f) {
                if (len(vh) > 16 && rnd() < 0.35f) { killed = true; return; }   // sometimes the forest wins
                vec3 out = dist > 1e-3f ? d * (-1.0f / dist) : V(1, 0, 0); e.pos = e.pos + out * (t.r + 0.35f - dist); vh = vh * 0.5f + out * 3; return;
            }
            float ah = dot(d, vd); if (ah < -1 || ah > look) return; float lt = dot(d, vr);
            if (fabsf(lt) < 2.8f) want = want + vr * ((lt > 0 ? -1.0f : 1.0f) * (look + 1 - ah) * (2.0f + len(vh) * 0.08f));
        });
        if (killed) { sfxAt(S_TREE, e.pos + V(0, 1, 0), 0.9f, 15); killEnemy(e, vd, false, 2, 0.6f); if (!g_attract && len(e.pos - P.pos) < 90) event("TIMBER!", 60, C_GREEN); continue; }
        for (auto& o : EN) if (&o != &e && o.alive) { vec3 d = flatv(e.pos - o.pos); float l = len(d); if (l < 4 && l > 1e-3f) want = want + d * ((4 - l) * 2.5f / l); }
        { vec3 d = flatv(e.pos - P.pos); float l = len(d); if (l < 6 && l > 1e-3f) want = want + d * ((6 - l) * 3.0f / l); }
        float wl = len(want); float cap = tmin(maxS, pspeed + 14); if (wl > cap) want = want * (cap / wl);
        vec3 dv = want - vh; float dl = len(dv), acc = 13 * dt; if (dl > acc) dv = dv * (acc / dl);
        vh = vh + dv; e.lean += ((-dot(dv, vr) / tmax(dt, 1e-4f)) * 0.02f - e.lean) * tmin(1.0f, dt * 5); e.lean = clampf(e.lean, -0.5f, 0.5f);
        float oldH = groundH(e.pos.x, e.pos.z);
        e.pos.x += vh.x * dt; e.pos.z += vh.z * dt; e.vel.x = vh.x; e.vel.z = vh.z;
        float h = groundH(e.pos.x, e.pos.z), dhdt = (h - oldH) / dt;
        if (!e.air) { if (dhdt < e.dhdt - GRAV * dt * 2.5f && len(vh) > 12) { e.air = true; e.vy = e.dhdt; e.pos.y = oldH + e.vy * dt; } else { e.pos.y = h; e.vy = dhdt; } e.dhdt = dhdt; }
        if (e.air) { e.vy -= GRAV * dt; e.pos.y += e.vy * dt; if (e.pos.y <= h) { e.pos.y = h; e.air = false; e.dhdt = dhdt; if (len(e.pos - P.pos) < 60) snowPuff(e.pos, e.vel * 0.3f, 8, 1.5f); } }
        e.vel.y = e.air ? e.vy : dhdt;
        if (len(vh) > 2) { float th = atan2f(vh.x, vh.z); e.heading += wrapAngle(th - e.heading) * tmin(1.0f, dt * 6); }
        // snow spray off the skis
        if (len(vh) > 15 && !e.air && rnd() < 0.25f && len(e.pos - P.pos) < 80) part(e.pos, e.vel * 0.5f + V(rnd(-1, 1), rnd(0.5f, 2), rnd(-1, 1)), rnd(0.3f, 0.6f), rnd(0.1f, 0.2f), V(0.96f, 0.98f, 1), 1);
        // throwing
        float d = len(P.pos - e.pos);
        if (e.windT > 0) {
            e.windT -= dt;
            if (e.windT <= 0) { enemyThrow(e); if (--e.volley > 0) e.windT = 0.16f; else e.throwT = rnd(2.0f, 3.8f) * (e.type == 1 ? 1.4f : 1.0f); }
        } else if (!P.dead && g_state != ST_OVER) {
            e.throwT -= dt * rateMul;
            if (e.throwT <= 0 && d > 6 && d < 75) { e.windT = 0.45f; e.volley = e.type == 2 ? 3 : 1; }
        }
    }
    // the ones that fell behind or wandered off go home
    for (auto& e : EN) if (e.alive) { vec3 d = e.pos - P.pos; if (dot(flatv(d), pf) < -140 || len(d) > 240) e.alive = false; }
    EN.erase(std::remove_if(EN.begin(), EN.end(), [](const Enemy& e) { return !e.alive; }), EN.end());
    // more of them the further down you get
    int alive = (int)EN.size(); int maxEn = tmin(14, 3 + (int)(distKm * 3.5f + g_playT / 35.0f));
    g_spawnT -= dt; if (g_spawnT <= 0 && alive < maxEn && !P.dead) { spawnEnemy(); g_spawnT = tmax(0.7f, 4.0f - distKm * 1.1f - g_playT / 110.0f) * rnd(0.7f, 1.3f); }
}

// ---------------------------------------------------------------- snowballs, gibs, particles
static void updateBalls(float dt) {
    vec3 pc = P.pos + V(0, 1.0f, 0);
    for (size_t i = 0; i < BALLS.size();) {
        Ball& b = BALLS[i]; bool dead = false; b.v.y -= BALLG * dt; vec3 old = b.p; b.p = b.p + b.v * dt; b.life -= dt;
        // swept hit against the player (a capsule from knees to head)
        vec3 seg = b.p - old; float sl = dot(seg, seg); float t = sl > 1e-6f ? clampf(dot(pc - old, seg) / sl, 0, 1) : 0; vec3 cp = old + seg * t; vec3 dd = cp - pc; dd.y *= 0.6f;
        if (!P.dead && len(dd) < 0.85f) { snowPuff(cp, P.vel * 0.8f, 18, 3, 0.25f); hurtPlayer(b.dmg, "COMBO SPLATTED"); dead = true; }
        if (!dead && !b.whiz && len(b.p - pc) < 4.5f && dot(b.v - P.vel, pc - b.p) < 0) { b.whiz = true; sfxAt(S_WHIZ, b.p, 0.5f, 4); }
        if (!dead && b.p.y < meshH(b.p.x, b.p.z)) { snowPuff(b.p, V(0, 1, 0), 6, 2); if (len(b.p - pc) < 40) sfxAt(S_SNOWHIT, b.p, 0.35f, 6, 1.3f); dead = true; }
        if (!dead) forTrees(b.p.x, b.p.z, 2, [&](const Tree& tr) { if (dead) return; float dx = b.p.x - tr.x, dz = b.p.z - tr.z; if (dx * dx + dz * dz < tr.r * tr.r && b.p.y < tr.y + tr.h) { dead = true; snowPuff(b.p, V(0, 0, 0), 8, 2); } });
        if (b.life <= 0) dead = true;
        if (dead) { BALLS[i] = BALLS.back(); BALLS.pop_back(); } else i++;
    }
}
static void updateFx(float dt) {
    for (size_t i = 0; i < GIBS.size();) {
        Gib& g = GIBS[i]; g.life -= dt; g.v.y -= GRAV * dt; g.p = g.p + g.v * dt;
        float wl = len(g.w); if (wl > 1e-3f) { vec3 a = g.w * (1.0f / wl); for (int k = 0; k < 3; k++) g.ax[k] = rotAxis(g.ax[k], a, wl * dt); g.ax[0] = norm(g.ax[0]); g.ax[2] = norm(cross(g.ax[0], g.ax[1])); g.ax[1] = cross(g.ax[2], g.ax[0]); }
        float r = tmin(g.half.x, tmin(g.half.y, g.half.z)) + 0.02f, gh = meshH(g.p.x, g.p.z);
        if (g.p.y - r < gh) {
            vec3 n = groundN(g.p.x, g.p.z); float vn = dot(g.v, n);
            if (vn < 0) { float imp = -vn; g.v = g.v - n * (vn * 1.35f); g.v = g.v * 0.72f; g.w = g.w * 0.6f; if (g.bleed > 0 && imp > 2.5f) { decal(g.p, rnd(0.25f, 0.5f) * tmin(1.0f, g.bleed), bloodCol()); g.bleed -= 0.15f; } }
            g.p.y = gh + r; float s = len(g.v); if (s > 0) g.v = g.v * (tmax(0.0f, s - 2.0f * dt) / s); g.w = g.w * expf(-dt * 3);
        }
        if (g.bleed > 0 && rnd() < 0.3f) part(g.p, g.v * 0.5f + rndSphere() * 0.6f, rnd(0.5f, 1.0f), rnd(0.04f, 0.08f), bloodCol(), 0);
        g.bleed -= dt * 0.25f;
        if (g.life <= 0 || P.pos.z - g.p.z > 170 || fabsf(P.pos.x - g.p.x) > 250) { GIBS[i] = GIBS.back(); GIBS.pop_back(); } else i++;
    }
    for (size_t i = 0; i < PARTS.size();) {
        Part& p = PARTS[i]; p.life -= dt; bool dead = p.life <= 0;
        switch (p.kind) {
        case 0: p.v.y -= GRAV * dt; p.v = p.v * (1 - 0.6f * dt); p.p = p.p + p.v * dt; if (p.p.y < meshH(p.p.x, p.p.z)) { if (rnd() < 0.55f) decal(p.p, p.size * rnd(2.0f, 4.5f), p.col); dead = true; } break;
        case 1: p.v.y -= 2.5f * dt; p.v = p.v * (1 - 2.2f * dt); p.p = p.p + p.v * dt; break;
        case 2: p.v = p.v * (1 - 2.5f * dt); p.v.y -= 0.6f * dt; p.p = p.p + p.v * dt; p.size += dt * 0.9f; break;
        case 3: p.p = p.p + p.v * dt; break;
        case 4: p.v.y -= GRAV * dt; p.p = p.p + p.v * dt; if (p.p.y < meshH(p.p.x, p.p.z)) dead = true; break;
        }
        if (dead) { PARTS[i] = PARTS.back(); PARTS.pop_back(); } else i++;
    }
    for (size_t i = 0; i < TRACERS.size();) { TRACERS[i].t += dt; if (TRACERS[i].t > 0.22f) { TRACERS[i] = TRACERS.back(); TRACERS.pop_back(); } else i++; }
    for (auto& p : POPS) p.t += dt; while (!POPS.empty() && POPS.back().t > 2.6f) POPS.pop_back();
    for (size_t i = 0; i < SPLATS.size();) { SPLATS[i].t += dt; if (SPLATS[i].t > 1.6f) { SPLATS[i] = SPLATS.back(); SPLATS.pop_back(); } else i++; }
}

// ---------------------------------------------------------------- the rifle
static bool rayTerrain(vec3 o, vec3 d, float maxT, float& tHit) {
    float t = 0.3f, step = 1.0f;
    for (; t < maxT; t += step) {
        vec3 p = o + d * t; if (p.y < groundH(p.x, p.z)) {
            float a = t - step, b = t; for (int i = 0; i < 10; i++) { float m = (a + b) * 0.5f; vec3 qq = o + d * m; if (qq.y < groundH(qq.x, qq.z)) b = m; else a = m; }
            tHit = b; return true;
        }
        step = 0.8f + t * 0.012f;
    }
    return false;
}
static bool rayTrees(vec3 o, vec3 d, float maxT, float& tHit) {
    float best = maxT; bool got = false;
    for (float t = 0; t < best; t += TC * 0.75f) {
        vec3 p = o + d * t; if (p.y - groundH(p.x, p.z) > 22) continue;
        forTrees(p.x, p.z, TC * 0.8f, [&](const Tree& tr) {
            float ox = o.x - tr.x, oz = o.z - tr.z, a = d.x * d.x + d.z * d.z; if (a < 1e-6f) return;
            float b = ox * d.x + oz * d.z, c = ox * ox + oz * oz - tr.r * tr.r, disc = b * b - a * c; if (disc < 0) return;
            float th = (-b - sqrtf(disc)) / a; if (th < 0 || th >= best) return; float y = o.y + d.y * th; if (y < tr.y - 0.5f || y > tr.y + tr.h * 0.85f) return;
            best = th; got = true;
        });
    }
    tHit = best; return got;
}
static void fireRifle(vec3 eye, vec3 dir, vec3 muzzle) {
    P.ammo--; P.boltT = BOLT_T; P.recoil = 1; g_shake = tmax(g_shake, 0.25f); S.shots++;
    g_au.ui(S_RIFLE, 0.85f, rnd(0.96f, 1.04f)); g_au.add(S_BOLT, 0.35f, 0.35f, 1, 1, 0.22f);
    for (int i = 0; i < 6; i++) part(muzzle + dir * (0.08f + i * 0.12f), P.vel, 0.045f, 0.10f - i * 0.013f, V(1.0f, 0.92f - i * 0.05f, 0.6f - i * 0.08f), 3);
    float tT = 600, tTr = 600; bool hT = rayTerrain(eye, dir, 600, tT); float lim = hT ? tT : 600; bool hTr = rayTrees(eye, dir, lim, tTr);
    float block = hTr ? tTr : lim;
    // what it went through
    struct Hit { float t; Enemy* e; bool head; }; std::vector<Hit> hits;
    for (auto& e : EN) {
        if (!e.alive) continue; float sc = e.type == 2 ? 1.25f : 1.0f; float bt = 1e9f; bool head = false;
        float th = raySphere(eye, dir, e.pos + V(0, 1.62f * sc, 0), 0.27f * sc); if (th >= 0) { bt = th; head = true; }
        static const float BY[3] = { 0.55f, 0.95f, 1.25f }, BR[3] = { 0.34f, 0.38f, 0.36f };
        for (int k = 0; k < 3; k++) { float t = raySphere(eye, dir, e.pos + V(0, BY[k] * sc, 0), BR[k] * sc); if (t >= 0 && t < bt - 0.15f) { bt = t; head = false; } }
        if (bt < block) { Hit h = { bt, &e, head }; hits.push_back(h); }
    }
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.t < b.t; });
    bool sniped = false;
    for (size_t i = 0; i < BALLS.size();) { float t = raySphere(eye, dir, BALLS[i].p, 0.55f); if (t >= 0 && t < block) { snowPuff(BALLS[i].p, V(0, 0, 0), 25, 4, 0.3f); sfxAt(S_PUFF, BALLS[i].p, 0.7f, 15); BALLS[i] = BALLS.back(); BALLS.pop_back(); sniped = true; if (!g_attract) event("SNOWBALL SNIPED", 90, C_WHITE); } else i++; }
    { int k = (int)floorf(eye.z / SMC); for (int kk = k - 2; kk <= k + 6; kk++) { Snowman m; if (!snowmanAt(kk, m) || g_deadSnowmen.count(m.id)) continue; float t = raySphere(eye, dir, V(m.x, m.y + 0.9f, m.z), 0.75f);
        if (t >= 0 && t < block) { g_deadSnowmen.insert(m.id); snowPuff(V(m.x, m.y + 1, m.z), dir * 6, 60, 5, 0.4f); for (int i = 0; i < 3; i++) part(V(m.x, m.y + 1.4f, m.z), dir * 5 + rndSphere() * 4 + V(0, 4, 0), 3, 0.1f, V(1, 0.45f, 0.05f), 4); sfxAt(S_PUFF, V(m.x, m.y, m.z), 0.8f, 20); if (!g_attract) event("SNOWMAN", 40, C_WHITE); sniped = true; } } }
    int n = (int)hits.size(); bool spinning = fabsf(wrapAngle(P.spin)) > 0.7f || fabsf(wrapAngle(P.flip)) > 0.7f || fabsf(P.spinV) > 3 || fabsf(P.flipV) > 3;
    for (int i = 0; i < n; i++) {
        Enemy& e = *hits[i].e; bool head = hits[i].head; float dist = hits[i].t;
        killEnemy(e, dir, head, 0, head ? 1.3f : 1.0f);
        if (g_attract) continue;
        char nm[64]; int pts = head ? 250 : 100; strcpy(nm, head ? "HEADSHOT" : "KILL"); if (head) S.heads++;
        if (!P.ground && P.airT > 0.15f) { strcat(nm, " +AIR"); pts += 100; }
        if (spinning) { strcat(nm, " +SPIN"); pts += 220; }
        if (dist > 90) { strcat(nm, " +LONG"); pts += 150; } else if (dist < 7) { strcat(nm, " +CLOSE"); pts += 60; }
        if (P.crashT > 0) { strcat(nm, " +TUMBLE"); pts += 300; }
        event(nm, pts, head ? C_GOLD : C_RED);
    }
    if (n > 0) { g_hitmark = 0.25f; if (hits[0].head) { g_headmark = 0.35f; g_au.ui(S_HEAD, 0.45f); } g_au.ui(S_KILL, 0.9f, n > 1 ? 0.85f : 1.0f); g_white = tmax(g_white, 0.05f + 0.05f * n); }
    if (n >= 2 && !g_attract) { char b[40]; snprintf(b, sizeof b, "COLLATERAL x%d", n); event(b, 350 * (n - 1), C_PINK, n - 1); g_hitstop = tmax(g_hitstop, 0.12f); g_au.jungle.sting = true; }
    if (!g_attract) {
        if (n > 0 || sniped) {
            S.hits++; S.streak++; S.bestStreak = tmax(S.bestStreak, S.streak);
            int s = S.streak; if (s == 3 || s == 5 || s == 8 || (s >= 10 && s % 5 == 0)) { char b[40]; snprintf(b, sizeof b, "%d IN A ROW", s); event(b, 60 * s, C_GOLD); g_au.ui(S_STREAK, 0.45f); }
        } else { if (S.streak >= 3) popup("STREAK BROKEN", V(0.7f, 0.7f, 0.75f)); S.streak = 0; }
    }
    vec3 end = eye + dir * (n > 0 ? tmax(block, hits.back().t) : block);
    if (block < 600) end = eye + dir * block;
    Tracer tr = { muzzle, end, 0 }; TRACERS.push_back(tr);
    if (hTr && tTr <= lim) { for (int i = 0; i < 14; i++) part(end - dir * 0.3f, rndSphere() * 4 - dir * 3 + V(0, 2, 0), rnd(0.5f, 1.0f), rnd(0.025f, 0.05f), V(0.35f, 0.24f, 0.14f), 4); snowPuff(end, V(0, -1, 0), 10, 2); }
    if (n > 0) g_lastKillDist = hits[0].t;
    else if (hT) snowPuff(end, V(0, 2, 0) - dir * 2, 16, 2.5f, 0.3f);
}

// ---------------------------------------------------------------- run lifecycle
static void resetRun(bool attract) {
    g_attract = attract; g_seed = attract ? 7 : (u32)(GetTickCount() * 2654435761u) | 1u;
    P = Player(); P.pos = V(pathX(0), groundH(pathX(0), 0), 0); P.heading = atan2f(pathX(20) - pathX(0), 20.0f); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 8; P.ground = true;
    P.hp = MAXHP; P.ammo = MAG; P.startZ = P.pos.z; P.hurtT = 10;
    S = Score(); EN.clear(); BALLS.clear(); GIBS.clear(); PARTS.clear(); TRACERS.clear(); POPS.clear(); SPLATS.clear(); g_decalN = g_decalAt = 0; g_deadSnowmen.clear();
    g_spawnT = attract ? 1.5f : 2.5f; g_playT = 0; g_hitstop = 0; g_shake = 0; g_red = g_white = 0; g_slowmo = 1; g_runSpeedMax = 0;
    static const int STY[5] = { 3, 4, 5, 7, 8 }; g_au.jungle.wantStyle = STY[(g_seed >> 3) % 5]; g_au.jungle.wantSeed = g_seed ^ 0x5eed;
}
