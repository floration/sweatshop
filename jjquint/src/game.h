// game.h - JJQUINT rules: a floating party arena, players with pop guns, and a stream of five-second microgames.
// Fail a microgame, lose a life. Every few games the tempo goes up. Last one standing wins.
//
// Netcode in one paragraph: the host owns the clock, which microgame is on, its random seed, the lives and the scores.
// Everything a microgame does (balloons, sweepers, cannonballs, falling tiles, the boss) is a pure function of
// (id, seed, time), so clients compute it themselves and only the host's clock has to travel. Each player's own
// movement is simulated by whoever controls it and reported; things that can be contested (who popped the balloon,
// who hit whom, boss damage) go to the host as acknowledged events and the host decides.
#pragma once
#include "net.h"

static const float ARENA_R = 15.0f, GRAV = 20, WALK = 7.5f, JUMPV = 7.2f, PRAD = .4f, STEPH = .55f;
static inline float eyeH(bool c) { return c ? .85f : 1.55f; }
static inline float bodyH(bool c) { return c ? 1.05f : 1.8f; }

enum { MG_SHOOT, MG_HOLD, MG_JUMP, MG_DUCK, MG_FRAG, MG_RING, MG_TILES, MG_FREEZE, MG_MOVE, MG_CATCH, MG_DODGE, MG_FIND, MG_CLIMB, MG_ONESHOT, MG_COLOR, MG_SPAM, MG_BOSS, MG_COUNT };
enum { K_ACHIEVE, K_SURVIVE, K_END };
struct MicroInfo { const char* word; const char* hint; float dur; int kind; bool pvp; };
static const MicroInfo MICRO[MG_COUNT] = {
    { "SHOOT!", "pop a balloon", 5, K_ACHIEVE, false }, { "DON'T SHOOT!", "keep your finger off it", 4, K_SURVIVE, false },
    { "JUMP!", "hop over the sweeper", 5.5f, K_SURVIVE, false }, { "DUCK!", "crouch under the sweeper", 5.5f, K_SURVIVE, false },
    { "FRAG!", "hit another player", 5, K_ACHIEVE, true }, { "GET IN!", "be inside the circle", 4.5f, K_END, false },
    { "STAY ON!", "don't fall", 6, K_SURVIVE, false }, { "FREEZE!", "don't move a muscle", 4, K_SURVIVE, false },
    { "KEEP MOVING!", "the floor is lava", 4.5f, K_SURVIVE, false }, { "CATCH!", "grab a falling star", 5, K_ACHIEVE, false },
    { "DODGE!", "cannonballs", 5.5f, K_SURVIVE, false }, { "FIND IT!", "shoot a golden bell", 5.5f, K_ACHIEVE, false },
    { "CLIMB!", "be on top at the end", 6, K_END, false }, { "ONE SHOT!", "one bullet, one pigeon", 4.5f, K_ACHIEVE, false },
    { "STAND ON", "the right colour", 4.5f, K_END, false }, { "SHOOT x12!", "mash that trigger", 4, K_ACHIEVE, false },
    { "BOSS!", "everybody shoot the big head", 22, K_ACHIEVE, false } };
static const char* COLNAME[4] = { "RED!", "BLUE!", "GREEN!", "YELLOW!" };
static const float COLRGB[4][3] = { { 1, .22f, .25f }, { .2f, .45f, 1 }, { .25f, .9f, .3f }, { 1, .85f, .1f } };
static const char* BOTNAMES[8] = { "Bloop", "Zizi", "Mungo", "Pip", "Kek", "Wobb", "Tako", "Fizz" };
static const int SPAM_N = 12, BOSS_EVERY = 15, LEVEL_EVERY = 5, START_LIVES = 4;

static inline float hr(u32 seed, int k) { u32 s = seed * 2654435761u + (u32)k * 40503u + 0x9E3779B9u; s ^= s >> 15; s *= 0x2c1b3c6du; s ^= s >> 12; s *= 0x297a2d39u; s ^= s >> 15; return (s >> 8) * (1.0f / 16777216.0f); }

// ------------------------------------------------------------------ microgame objects, all pure functions of (state, time)
struct MState { int id; u32 seed; float speed; int nPart; };
struct Box { vec3 lo, hi; };
struct Tgt { vec3 p; float r; };

static int targetCount(const MState& m) {
    switch (m.id) { case MG_SHOOT: return tmin(12, tmax(3, m.nPart + 2)); case MG_CATCH: return tmax(1, (m.nPart * 2 + 2) / 3); case MG_FIND: return tmax(1, (m.nPart + 1) / 2); case MG_ONESHOT: return tmin(10, m.nPart + 1); default: return 0; }
}
static bool targetAt(const MState& m, int k, float t, Tgt& o) {
    u32 s = m.seed;
    switch (m.id) {
    case MG_SHOOT: { float a = hr(s, k * 3) * 2 * PI + t * .18f * ((k & 1) ? 1 : -1), r = 3 + hr(s, k * 3 + 1) * 9.5f, y = 2.2f + hr(s, k * 3 + 2) * 3.5f + sinf(t * 1.7f + k) * .6f; o.p = V(cosf(a) * r, y, sinf(a) * r); o.r = .7f; return true; }
    case MG_CATCH: { float a = hr(s, k * 3) * 2 * PI, r = 2.5f + hr(s, k * 3 + 1) * 10, ts = hr(s, k * 3 + 2) * 1.0f; float y = tmax(.7f, 16 - 7.5f * tmax(0.0f, t - ts)); o.p = V(cosf(a) * r, y, sinf(a) * r); o.r = .8f; return true; }
    case MG_FIND: { float a = hr(s, k * 4) * 2 * PI + sinf(t * .8f + k) * .05f, r = 17 + hr(s, k * 4 + 1) * 7, y = -3 + hr(s, k * 4 + 2) * 12; if (hr(s, k * 4 + 3) < .25f) { r = hr(s, k * 4 + 1) * 4; y = 13 + hr(s, k * 4 + 2) * 4; }
        o.p = V(cosf(a) * r, y + sinf(t * 2 + k) * .2f, sinf(a) * r); o.r = .55f; return true; }
    case MG_ONESHOT: { float ts = .2f + hr(s, k * 5) * 1.6f, du = 2.6f, u = (t - ts) / du; if (u < 0 || u > 1) return false; float a = hr(s, k * 5 + 1) * 2 * PI, b = a + PI + (hr(s, k * 5 + 2) - .5f) * 1.4f, h = 6 + hr(s, k * 5 + 3) * 5;
        vec3 A = V(cosf(a) * 21, 1, sinf(a) * 21), B = V(cosf(b) * 21, 1, sinf(b) * 21); o.p = mix(A, B, u) + V(0, h * 4 * u * (1 - u), 0); o.r = .8f; return true; }
    }
    return false;
}
static bool targetsShootable(int id) { return id == MG_SHOOT || id == MG_FIND || id == MG_ONESHOT; }
// sweepers for JUMP and DUCK: two arms through the middle
static float barAngle(const MState& m, float t) { return hr(m.seed, 1) * 2 * PI + (hr(m.seed, 2) < .5f ? 1 : -1) * 1.55f * t; }
static void barHeight(int id, float& y0, float& y1) { if (id == MG_JUMP) { y0 = .05f; y1 = .5f; } else { y0 = 1.18f; y1 = 1.55f; } }
// GET IN
static void ringAt(const MState& m, float t, vec3& c, float& r) { float a = hr(m.seed, 3) * 2 * PI, d = hr(m.seed, 4) * 9 + 1; c = V(cosf(a) * d + sinf(t * .9f) * .8f, 0, sinf(a) * d + cosf(t * .7f) * .8f); r = 3.4f - 1.9f * clampf(t / MICRO[MG_RING].dur, 0, 1); }
// STAY ON: a grid of tiles that fall one by one
static const float TILE = 2.5f; static const int TGRID = 12;
static bool tileCell(int k, vec3& c) { int i = k % TGRID, j = k / TGRID; c = V((i - TGRID / 2 + .5f) * TILE, 0, (j - TGRID / 2 + .5f) * TILE); return sqrtf(c.x * c.x + c.z * c.z) < ARENA_R - .8f; }
static float tileDrop(const MState& m, int k) { return .9f + hr(m.seed, 100 + k) * 7.2f; }
// DODGE
static const int NBALLS = 18;
static bool ballAt(const MState& m, int k, float t, vec3& p) {
    float ts = .4f + k * (MICRO[MG_DODGE].dur - 1.6f) / NBALLS + hr(m.seed, 200 + k) * .3f; float a = hr(m.seed, 220 + k) * 2 * PI; vec3 from = V(cosf(a) * 20, 0, sinf(a) * 20);
    float ta = hr(m.seed, 240 + k) * 2 * PI, tr = hr(m.seed, 260 + k) * 11; vec3 to = V(cosf(ta) * tr, 0, sinf(ta) * tr); float y = hr(m.seed, 280 + k) < .3f ? .35f : hr(m.seed, 280 + k) > .8f ? 1.45f : .9f;
    vec3 d = norm(to - from); float u = (t - ts) * 15; if (u < 0 || u > 42) return false; p = from + d * u; p.y = y; return true;
}
// CLIMB: staircases of boxes
static int stairCount(const MState& m) { return m.nPart > 4 ? 4 : 3; }
static Box stairBox(const MState& m, int s, int i) {   // 7 steps, the last one a wide landing
    float a = hr(m.seed, 300) * 2 * PI + s * 2 * PI / stairCount(m); vec3 base = V(cosf(a) * 4, 0, sinf(a) * 4), out = V(cosf(a), 0, sinf(a)), tg = V(-out.z, 0, out.x); vec3 c = base + tg * (i * 1.25f) + out * (i * .35f);
    float w = i == 6 ? 1.4f : .9f, top = .5f * (i + 1); Box b; b.lo = V(c.x - w, 0, c.z - w); b.hi = V(c.x + w, top, c.z + w); return b;
}
// STAND ON <colour>
static float colorRot(const MState& m, float t) { return hr(m.seed, 400) * 2 * PI + (hr(m.seed, 401) < .5f ? 1 : -1) * .55f * t; }
static int colorTarget(const MState& m) { return (int)(hr(m.seed, 402) * 4) & 3; }
static int colorSector(const MState& m, float t, vec3 p) { float a = atan2f(p.z, p.x) - colorRot(m, t); a = fmodf(a, 2 * PI); if (a < 0) a += 2 * PI; return (int)(a / (PI / 2)) & 3; }
// BOSS
static vec3 bossPos(float t) { return V(cosf(t * .33f) * 7, 8.5f + sinf(t * .9f) * 1.2f, sinf(t * .33f) * 7); }
static const float BOSS_R = 2.6f; static const int ORB_RINGS = 10, ORBS = 12;
static bool orbAt(int j, int i, float t, vec3& p) {
    float tj = 2.5f + j * 1.9f, u = t - tj; if (u < 0 || u > 6) return false; vec3 o = bossPos(tj); float a = i * 2 * PI / ORBS + j * .37f; p = o + V(cosf(a), 0, sinf(a)) * (2 + u * 4.2f); p.y = tmax(1.0f, o.y - u * 2.8f); return true;
}
static int bossMaxHP(int nPart) { return 25 + 18 * nPart; }

// ------------------------------------------------------------------ players
struct Inp { vec3 wish; bool jump, crouch, fire, fireHeld; float yaw, pitch; };
struct Player {
    bool used, bot, inMicro, crouch, ground, fallen, hostWon, lf, lw, lok; char name[16]; int lives, score; u8 res;
    vec3 p, v; float yaw, pitch;
    u32 stSeq; int shots, hitsTaken; vec3 anchor; float slowT, invulT, fireCd;
    u8 shotSeq, knockSeq, knockSeen; vec3 shotEnd, knockV; float damage;
    int link; double heard;
    float bThinkT, bFireT, bJumpT; int bTgt; vec3 bGoal; float bErrY, bErrP, bWander;
    vec3 rp; float ryaw, rpitch, hurtT, winT; u8 shotSeen; bool wasGround;
};

enum Phase { PH_READY, PH_INTRO, PH_PLAY, PH_RESULT, PH_SPEEDUP, PH_OVER };
enum Role { R_LOCAL, R_HOST, R_CLIENT };
enum GEv { GE_SHOT, GE_POP, GE_HIT, GE_JUMP, GE_LAND, GE_FALL, GE_OUCH, GE_BOSSHIT, GE_PHASE, GE_RESULT, GE_TICK, GE_TILE };
struct GEvent { int type; vec3 p, q; int a, b; };
enum { EV_POP = 1, EV_HIT, EV_DMG };

struct Game {
    Player pl[MAXP]; int me, role, phase, id, level, nPart, winner, bossHP, bossMax, botSkill, lastId, tickSeen; u32 seq, seed, popped, localPopped, rng; float speed, phT0; double now; bool active, connecting, autoplay;
    std::vector<GEvent> ev; char status[96]; float statusT;
    // net
    Socket sock; Link lk[MAXP]; Link up; sockaddr_in hostAddr; float sendT, helloT; double lastHeard; int netBytesIn;
    u8 bag[MG_COUNT]; int bagN;

    Game() { memset(pl, 0, sizeof pl); active = connecting = autoplay = false; me = -1; role = R_LOCAL; botSkill = 1; statusT = 0; status[0] = 0; ev.clear(); for (int i = 0; i < MAXP; i++) lk[i].reset(); up.reset(); }
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(status, sizeof status, f, a); va_end(a); statusT = 4; LOG("%s", status); }
    void emit(int type, vec3 p, vec3 q = V(0, 0, 0), int a = 0, int b = 0) { GEvent e = { type, p, q, a, b }; if (ev.size() < 512) ev.push_back(e); }
    MState ms() const { MState m = { id, seed, speed, nPart }; return m; }
    float introDur() const { return id == MG_BOSS ? 2.2f : tmax(.75f, 1.25f / speed); }
    float playDur() const { return id == MG_BOSS ? MICRO[id].dur : MICRO[id].dur / speed; }
    float resultDur() const { return tmax(1.0f, 1.7f / speed); }
    float microT() const { if (phase == PH_PLAY) return (float)(now - phT0) * (id == MG_BOSS ? 1 : speed); if (phase == PH_RESULT) return MICRO[id].dur; return 0; }
    bool floorOn() const { return !(id == MG_TILES && (phase == PH_INTRO || phase == PH_PLAY)); }
    int alive() const { int n = 0; for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].lives > 0) n++; return n; }
    int count() const { int n = 0; for (int i = 0; i < MAXP; i++) if (pl[i].used) n++; return n; }
    bool controls(int i) const { return i == me || (role != R_CLIENT && pl[i].bot); }

    void solids(std::vector<Box>& out) const {
        out.clear(); MState m = ms(); float t = microT(); bool live = phase == PH_INTRO || phase == PH_PLAY || phase == PH_RESULT;
        if (!live) return;
        if (id == MG_JUMP || id == MG_DUCK) { Box b = { V(-1, 0, -1), V(1, 2.4f, 1) }; out.push_back(b); }
        if (id == MG_CLIMB) for (int s = 0; s < stairCount(m); s++) for (int i = 0; i < 7; i++) out.push_back(stairBox(m, s, i));
        if (id == MG_TILES && phase != PH_RESULT) for (int k = 0; k < TGRID * TGRID; k++) { vec3 c; if (!tileCell(k, c) || t >= tileDrop(m, k)) continue; Box b = { V(c.x - TILE * .5f + .06f, -.5f, c.z - TILE * .5f + .06f), V(c.x + TILE * .5f - .06f, 0, c.z + TILE * .5f - .06f) }; out.push_back(b); }
    }

    // ---------------------------------------------------------------- setup
    void clearPlayers() { for (int i = 0; i < MAXP; i++) { memset(&pl[i], 0, sizeof(Player)); pl[i].link = -1; } }
    void spawn(int i, bool ring) { Player& P = pl[i]; float a = i * 2 * PI / MAXP + (ring ? 0 : hr(seq + 77, i) * 1.5f), r = ring ? 7.5f : 3 + hr(seq + 91, i) * 8; P.p = V(cosf(a) * r, 0, sinf(a) * r); P.v = V(0, 0, 0); P.yaw = atan2f(-P.p.x, P.p.z); P.pitch = 0; P.fallen = false; P.rp = P.p; P.ryaw = P.yaw; P.crouch = false; }
    int addPlayer(const char* name, bool bot) { for (int i = 0; i < MAXP; i++) if (!pl[i].used) { Player& P = pl[i]; memset(&P, 0, sizeof P); P.used = true; P.bot = bot; P.link = -1; snprintf(P.name, 16, "%.15s", name); P.lives = phase == PH_OVER ? 0 : START_LIVES; P.bErrY = P.bErrP = 0; spawn(i, true); P.knockSeen = P.knockSeq; return i; } return -1; }
    void resetMatch() { seq = 0; level = 0; speed = 1; id = MG_SHOOT; lastId = -1; popped = localPopped = 0; winner = -1; bagN = 0; nPart = 1; bossHP = bossMax = 0; tickSeen = -1;
        for (int i = 0; i < MAXP; i++) if (pl[i].used) { Player& P = pl[i]; P.lives = START_LIVES; P.score = 0; P.res = 0; P.inMicro = false; P.damage = 0; spawn(i, true); } phase = PH_READY; phT0 = (float)now; emit(GE_PHASE, V(0, 0, 0), V(0, 0, 0), PH_READY); }
    void start(int role_, int bots, const char* name) {
        leave(); clearPlayers(); role = role_; now = 0; rng = (u32)GetTickCount() * 2654435761u | 1; seed = rng; phase = PH_READY; active = true;
        if (role == R_HOST) { if (!sock.start(NET_PORT)) { say("could not open UDP port %d (already hosting?)", NET_PORT); active = false; return; } say("hosting on UDP port %d", NET_PORT); }
        me = name ? addPlayer(name, false) : -1; for (int b = 0; b < bots; b++) addPlayer(BOTNAMES[(b + (rng >> 3)) % 8], true); resetMatch();
    }
    void rematch() { if (role == R_CLIENT) return; for (int i = 0; i < MAXP; i++) if (pl[i].used) pl[i].lives = START_LIVES; resetMatch(); }
    void startJoin(const char* addr, const char* name) {
        leave(); clearPlayers(); role = R_CLIENT; now = 0; me = -1; phase = PH_READY; if (!resolveHost(addr, hostAddr)) { say("can't find host '%s'", addr); return; }
        if (!sock.start(0)) { say("could not open a UDP socket"); return; } snprintf(pl[0].name, 16, "%.15s", name); connecting = true; helloT = 0; lastHeard = 0; up.reset(); say("calling %s ...", addr);
    }
    void leave() {
        if (sock.open) { Msg m; m.w32(NET_MAGIC); m.w8(P_BYE); if (role == R_CLIENT) sock.send(hostAddr, m); else for (int i = 0; i < MAXP; i++) if (lk[i].used) sock.send(lk[i].addr, m); }
        sock.close(); for (int i = 0; i < MAXP; i++) lk[i].reset(); active = connecting = false; ev.clear();
    }

    // ---------------------------------------------------------------- flow (host / local)
    int forceId = -1;   // tests and screenshots
    int pickMicro() {
        if (forceId >= 0 && forceId < MG_COUNT) return forceId;
        if (seq % BOSS_EVERY == BOSS_EVERY - 1) return MG_BOSS;
        int people = 0; for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].lives > 0) people++;
        for (int tries = 0; tries < 64; tries++) { if (bagN == 0) { for (int k = 0; k < MG_BOSS; k++) bag[bagN++] = (u8)k; } int j = rndi(rng, bagN); int c = bag[j]; bag[j] = bag[--bagN]; if (c == lastId || (MICRO[c].pvp && people < 2)) continue; return c; }
        return MG_SHOOT;
    }
    void setPhase(int p) { phase = p; phT0 = (float)now; emit(GE_PHASE, V(0, 0, 0), V(0, 0, 0), p); }
    void startMicro() {
        seq++; id = pickMicro(); lastId = id; seed = rnd32(rng); popped = 0; nPart = 0; for (int i = 0; i < MAXP; i++) { Player& P = pl[i]; P.inMicro = P.used && P.lives > 0; P.res = 0; P.hostWon = false; if (P.inMicro) nPart++; }
        if (id == MG_BOSS) { bossMax = bossHP = bossMaxHP(nPart); } setPhase(PH_INTRO);
    }
    void endMicro() {
        int kind = MICRO[id].kind; int topDmg = -1; float best = 0;
        for (int i = 0; i < MAXP; i++) { Player& P = pl[i]; if (!P.used || !P.inMicro) continue; bool ok;
            if (kind == K_ACHIEVE) ok = (P.hostWon || (id == MG_SPAM && P.lw && P.stSeq == seq)) && !P.lf; else if (kind == K_SURVIVE) ok = !P.lf; else ok = P.lok && !P.lf && P.stSeq == seq;
            P.res = ok ? 1 : 2; if (ok) P.score += id == MG_BOSS ? 3 : 1; else P.lives = tmax(0, P.lives - 1);
            if (id == MG_BOSS && P.damage > best) { best = P.damage; topDmg = i; } emit(GE_RESULT, P.p, V(0, 0, 0), i, ok); }
        if (topDmg >= 0 && bossHP <= 0) pl[topDmg].score += 2;
        for (int i = 0; i < MAXP; i++) pl[i].damage = 0;
        setPhase(PH_RESULT);
    }
    bool matchOver() { int total = count(), al = alive(); if (total >= 2) return al <= 1; return al == 0; }
    void hostFlow() {
        float el = (float)(now - phT0);
        switch (phase) {
        case PH_READY: if (el > 3) startMicro(); break;
        case PH_INTRO: if (el > introDur()) setPhase(PH_PLAY); break;
        case PH_PLAY: if (el > playDur()) endMicro(); break;
        case PH_RESULT: if (el > resultDur()) { if (matchOver()) { winner = -1; int bs = -1; for (int i = 0; i < MAXP; i++) if (pl[i].used) { int s = pl[i].score + (pl[i].lives > 0 ? 1000 : 0); if (s > bs) { bs = s; winner = i; } } setPhase(PH_OVER); }
                else if (seq % LEVEL_EVERY == 0 && speed < 2.2f) { level++; speed = tmin(2.2f, 1 + .14f * level); setPhase(PH_SPEEDUP); } else startMicro(); } break;
        case PH_SPEEDUP: if (el > 2.0f) startMicro(); break;
        case PH_OVER: if (autoplay && el > 6) rematch(); break;
        }
    }
    // contested things, decided here
    void claim(int i, int k) { if (phase != PH_PLAY || k < 0 || k >= targetCount(ms()) || (popped >> k & 1) || !pl[i].inMicro) return; popped |= 1u << k; pl[i].hostWon = true; Tgt t; if (targetAt(ms(), k, microT(), t)) emit(GE_POP, t.p, V(0, 0, 0), id, i); }
    void hitPlayer(int a, int v, vec3 dir) {
        if (v < 0 || v >= MAXP || !pl[v].used || a == v) return; Player& V_ = pl[v]; dir.y = 0; dir = norm(dir); V_.knockSeq++; V_.knockV = dir * 7.5f + V(0, 3.8f, 0);
        if (id == MG_FRAG && phase == PH_PLAY && pl[a].inMicro && V_.lives > 0) pl[a].hostWon = true;
    }
    void bossDamage(int i, int n) { if (id != MG_BOSS || phase != PH_PLAY || bossHP <= 0) return; bossHP -= n; pl[i].damage += n; if (bossHP <= 0) { bossHP = 0; for (int k = 0; k < MAXP; k++) if (pl[k].inMicro) pl[k].hostWon = true; emit(GE_BOSSHIT, bossPos(microT()), V(0, 0, 0), 1); endMicro(); } }

    // ---------------------------------------------------------------- one player's body
    void movePlayer(int i, const Inp& in, float dt, const std::vector<Box>& sol) {
        Player& P = pl[i]; bool ghost = P.lives <= 0 && phase != PH_READY;
        if (P.knockSeq != P.knockSeen) { P.knockSeen = P.knockSeq; if (!ghost) { P.v = P.v + P.knockV; P.ground = false; P.hurtT = .4f; if (i == me) emit(GE_OUCH, P.p); } }
        P.yaw = in.yaw; P.pitch = in.pitch;
        if (ghost) { P.crouch = false; vec3 w = in.wish * 12; if (in.jump || in.fireHeld) w.y += 8; if (in.crouch) w.y -= 8; P.v = w; P.p += P.v * dt; P.p.y = clampf(P.p.y, -6, 30); P.fallen = false; return; }
        if (P.fallen) { P.v = V(0, 0, 0); return; }
        P.crouch = in.crouch; float spd = P.crouch ? 3.6f : WALK; vec3 w = in.wish * spd; float k = P.ground ? 14.0f : 2.2f;
        P.v.x = damp(P.v.x, w.x, k, dt); P.v.z = damp(P.v.z, w.z, k, dt);
        if (in.jump && P.ground) { P.v.y = JUMPV; P.ground = false; emit(GE_JUMP, P.p, V(0, 0, 0), i); }
        P.v.y -= GRAV * dt; bool was = P.ground; float fallV = P.v.y;
        int n = (int)ceilf(len(P.v) * dt / .25f); n = tmax(1, tmin(n, 8)); float h = bodyH(P.crouch); P.ground = false;
        for (int s = 0; s < n; s++) { P.p += P.v * (dt / n);
            float rr = sqrtf(P.p.x * P.p.x + P.p.z * P.p.z); if (floorOn() && rr < ARENA_R && P.p.y < .01f && P.p.y > -.7f) { P.p.y = 0; if (P.v.y < 0) P.v.y = 0; P.ground = true; }
            for (size_t b = 0; b < sol.size(); b++) { const Box& B = sol[b]; if (!(P.p.x + PRAD > B.lo.x && P.p.x - PRAD < B.hi.x && P.p.z + PRAD > B.lo.z && P.p.z - PRAD < B.hi.z && P.p.y < B.hi.y + .01f && P.p.y + h > B.lo.y)) continue;
                float upd = B.hi.y - P.p.y; if (upd <= STEPH && P.v.y <= 1) { P.p.y = B.hi.y; if (P.v.y < 0) P.v.y = 0; P.ground = true; continue; }
                float d[4] = { B.hi.x - (P.p.x - PRAD), (P.p.x + PRAD) - B.lo.x, B.hi.z - (P.p.z - PRAD), (P.p.z + PRAD) - B.lo.z }; float down = P.p.y + h - B.lo.y; int m = 0; for (int q = 1; q < 4; q++) if (d[q] < d[m]) m = q;
                if (down < d[m] && P.v.y > 0) { P.p.y = B.lo.y - h; P.v.y = 0; continue; }
                if (m == 0) { P.p.x += d[0]; if (P.v.x < 0) P.v.x = 0; } else if (m == 1) { P.p.x -= d[1]; if (P.v.x > 0) P.v.x = 0; } else if (m == 2) { P.p.z += d[2]; if (P.v.z < 0) P.v.z = 0; } else { P.p.z -= d[3]; if (P.v.z > 0) P.v.z = 0; } } }
        if (P.ground && !was && fallV < -6) emit(GE_LAND, P.p, V(0, 0, 0), i);
        if (P.p.y < -3 && P.p.y - P.v.y * dt >= -3) emit(GE_FALL, P.p, V(0, 0, 0), i);
        if (P.p.y < -30) { P.p.y = -30; P.v = V(0, 0, 0); P.fallen = true; }
    }
    static bool raySphere(vec3 o, vec3 d, vec3 c, float r, float& t) { vec3 oc = o - c; float b = dot(oc, d), cc = dot(oc, oc) - r * r, h = b * b - cc; if (h < 0) return false; h = sqrtf(h); float t0 = -b - h; if (t0 < 0) t0 = -b + h; if (t0 < 0) return false; t = t0; return true; }
    static bool rayBox(vec3 o, vec3 d, const Box& b, float& t) { float t0 = 0, t1 = 1e9f; for (int a = 0; a < 3; a++) { float oo = comp(o, a), dd = comp(d, a), lo = comp(b.lo, a), hi = comp(b.hi, a); if (fabsf(dd) < 1e-7f) { if (oo < lo || oo > hi) return false; continue; } float u = (lo - oo) / dd, w = (hi - oo) / dd; if (u > w) { float q = u; u = w; w = q; } t0 = tmax(t0, u); t1 = tmin(t1, w); if (t0 > t1) return false; } t = t0; return true; }
    // kind: 0 world/nothing, 1 target, 2 player, 3 boss
    int rayCast(vec3 o, vec3 d, int self, float& tHit, int& idx, const std::vector<Box>& sol) const {
        tHit = 90; idx = -1; int kind = 0; float t;
        if (floorOn() && d.y < 0 && o.y > 0) { t = -o.y / d.y; vec3 h = o + d * t; if (h.x * h.x + h.z * h.z < ARENA_R * ARENA_R && t < tHit) tHit = t; }
        for (size_t b = 0; b < sol.size(); b++) if (rayBox(o, d, sol[b], t) && t < tHit) tHit = t;
        if ((phase == PH_PLAY) && targetsShootable(id)) { MState m = ms(); float mt = microT(); int n = targetCount(m); for (int k = 0; k < n; k++) { if ((popped | localPopped) >> k & 1) continue; Tgt g; if (targetAt(m, k, mt, g) && raySphere(o, d, g.p, g.r, t) && t < tHit) { tHit = t; kind = 1; idx = k; } } }
        if (id == MG_BOSS && phase == PH_PLAY && bossHP > 0 && raySphere(o, d, bossPos(microT()), BOSS_R, t) && t < tHit) { tHit = t; kind = 3; idx = 0; }
        for (int i = 0; i < MAXP; i++) { const Player& P = pl[i]; if (i == self || !P.used || P.lives <= 0 || P.fallen) continue; float hs = P.crouch ? .6f : 1;
            if (raySphere(o, d, P.p + V(0, .62f * hs, 0), .46f, t) && t < tHit) { tHit = t; kind = 2; idx = i; } if (raySphere(o, d, P.p + V(0, 1.42f * hs - (P.crouch ? .0f : 0), 0), .38f, t) && t < tHit) { tHit = t; kind = 2; idx = i; } }
        return kind;
    }
    vec3 eyePos(int i) const { return pl[i].p + V(0, eyeH(pl[i].crouch), 0); }
    void fire(int i, const std::vector<Box>& sol) {
        Player& P = pl[i]; if (P.lives <= 0 || P.fallen) return; bool inPlay = phase == PH_PLAY && P.inMicro;
        if (inPlay && id == MG_ONESHOT && P.shots >= 1) return;
        P.fireCd = (inPlay && id == MG_SPAM) ? .07f : .15f; if (inPlay) P.shots++;
        if (inPlay && id == MG_HOLD) P.lf = true;
        vec3 o = eyePos(i), d = dirFrom(P.yaw, P.pitch); float t; int idx; int k = rayCast(o, d, i, t, idx, sol); vec3 hit = o + d * t;
        P.shotSeq++; P.shotEnd = hit; P.shotSeen = P.shotSeq; emit(GE_SHOT, o, hit, i, k);
        if (k == 1) { if (role == R_CLIENT) { localPopped |= 1u << idx; Msg e; e.w8(EV_POP); e.w16((int)seq); e.w8(idx); up.push(e); Tgt g; if (targetAt(ms(), idx, microT(), g)) emit(GE_POP, g.p, V(0, 0, 0), id, i); } else claim(i, idx); }
        if (k == 2) { emit(GE_HIT, hit, V(0, 0, 0), i, idx); if (role == R_CLIENT) { Msg e; e.w8(EV_HIT); e.w16((int)seq); e.w8(idx); e.wv(d); up.push(e); } else hitPlayer(i, idx, d); }
        if (k == 3) { emit(GE_BOSSHIT, hit, V(0, 0, 0), 0); if (role == R_CLIENT) { Msg e; e.w8(EV_DMG); e.w16((int)seq); e.w8(1); up.push(e); } else bossDamage(i, 1); }
    }
    void knock(int i, vec3 v) { Player& P = pl[i]; P.v = P.v + v; P.ground = false; P.hurtT = .4f; if (i == me) emit(GE_OUCH, P.p); }
    // the rules of the current microgame, judged by whoever controls this player
    void judge(int i, float dt, const std::vector<Box>& sol) {
        Player& P = pl[i]; (void)sol;
        if (P.stSeq != seq) { P.stSeq = seq; P.lf = P.lw = P.lok = false; P.shots = P.hitsTaken = 0; P.anchor = V(0, -999, 0); P.slowT = 0; P.invulT = 0; if (i == me) localPopped = 0; }
        if ((phase == PH_INTRO || phase == PH_READY) && (P.fallen || P.p.y < -2.5f) && P.lives > 0) spawn(i, false);
        if (phase != PH_PLAY || !P.inMicro || P.lives <= 0) return;
        MState m = ms(); float t = microT(); bool was = P.lf; P.invulT -= dt;
        if (P.p.y < -2.5f) P.lf = true;
        float h = bodyH(P.crouch);
        switch (id) {
        case MG_JUMP: case MG_DUCK: { float rr = sqrtf(P.p.x * P.p.x + P.p.z * P.p.z); if (rr < 1.1f || rr > ARENA_R + 1.5f) break; float a = atan2f(P.p.z, P.p.x), b = barAngle(m, t); float da = fabsf(wrapAngle(2 * (a - b))) * .5f; float y0, y1; barHeight(id, y0, y1);
            if (da * rr < .25f + PRAD && P.p.y < y1 && P.p.y + h > y0) { if (!P.lf) { vec3 tg = V(-sinf(b), 0, cosf(b)); knock(i, tg * (hr(m.seed, 2) < .5f ? 6.f : -6.f) + V(0, 3, 0)); } P.lf = true; } break; }
        case MG_FREEZE: if (t > .7f) { if (P.anchor.y < -900) P.anchor = P.p; else { vec3 d = P.p - P.anchor; if (d.x * d.x + d.z * d.z > .3f * .3f || fabsf(d.y) > .3f) P.lf = true; } } break;
        case MG_MOVE: if (t > .6f) { float s = sqrtf(P.v.x * P.v.x + P.v.z * P.v.z); if (s < 2.5f) P.slowT += dt; else P.slowT = 0; if (P.slowT > .3f) P.lf = true; } break;
        case MG_CATCH: { int n = targetCount(m); for (int k = 0; k < n; k++) { if ((popped | (i == me ? localPopped : 0)) >> k & 1) continue; Tgt g; if (!targetAt(m, k, t, g)) continue; vec3 d = g.p - (P.p + V(0, h * .5f, 0)); if (d.x * d.x + d.z * d.z < 1.2f * 1.2f && fabsf(d.y) < h * .5f + .8f) {
                if (role == R_CLIENT) { if (!P.lw) { localPopped |= 1u << k; P.lw = true; Msg e; e.w8(EV_POP); e.w16((int)seq); e.w8(k); up.push(e); emit(GE_POP, g.p, V(0, 0, 0), id, i); } } else if (!P.hostWon) claim(i, k); } } break; }
        case MG_DODGE: for (int k = 0; k < NBALLS; k++) { vec3 b; if (!ballAt(m, k, t, b)) continue; vec3 d = b - P.p; float yy = clampf(b.y - P.p.y, 0, h); d.y = b.y - (P.p.y + yy); if (len(d) < .55f + PRAD) { if (!P.lf) { vec3 dir = norm(V(d.x, 0, d.z)) * -1; knock(i, dir * 8 + V(0, 4, 0)); } P.lf = true; } } break;
        case MG_RING: { vec3 c; float r; ringAt(m, t, c, r); float dx = P.p.x - c.x, dz = P.p.z - c.z; P.lok = dx * dx + dz * dz < r * r && P.p.y < 1.5f && P.p.y > -.5f; break; }
        case MG_CLIMB: P.lok = P.p.y > 3.3f; break;
        case MG_COLOR: { float rr = sqrtf(P.p.x * P.p.x + P.p.z * P.p.z); P.lok = rr < ARENA_R && P.p.y < .3f && P.p.y > -.3f && colorSector(m, t, P.p) == colorTarget(m); break; }
        case MG_SPAM: P.lw = P.shots >= SPAM_N; break;
        case MG_BOSS: if (P.invulT <= 0) for (int j = 0; j < ORB_RINGS && P.invulT <= 0; j++) for (int q = 0; q < ORBS; q++) { vec3 o; if (!orbAt(j, q, t, o)) continue; vec3 d = o - P.p; float yy = clampf(o.y - P.p.y, 0, h); d.y = o.y - (P.p.y + yy); if (len(d) < .55f + PRAD) { P.hitsTaken++; P.invulT = 1; vec3 dir = norm(V(-d.x, 0, -d.z)); knock(i, dir * 7 + V(0, 4, 0)); if (P.hitsTaken >= 3) P.lf = true; break; } } break;
        }
        if (P.lf && !was && i == me) emit(GE_RESULT, P.p, V(0, 0, 0), i, 0);
        if (role != R_CLIENT && P.lf) P.res = 2;
    }

    // ---------------------------------------------------------------- bots (host only)
    void aimAt(Player& B, vec3 target, float dt, float rate) { vec3 d = target - (B.p + V(0, eyeH(B.crouch), 0)); float wy = atan2f(d.x, -d.z), wp = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)); wy += B.bErrY; wp += B.bErrP;
        float dy = wrapAngle(wy - B.yaw); float st = rate * dt; B.yaw = wrapAngle(B.yaw + clampf(dy * tmin(1.0f, dt * 12), -st, st)); B.pitch = clampf(B.pitch + clampf((wp - B.pitch) * tmin(1.0f, dt * 12), -st, st), -1.4f, 1.4f); }
    float aimErr(const Player& B, vec3 target) const { vec3 d = norm(target - (B.p + V(0, eyeH(B.crouch), 0))); return acosf(clampf(dot(d, dirFrom(B.yaw, B.pitch)), -1, 1)); }
    vec3 goTo(const Player& B, vec3 g, float slow = 1) const { vec3 d = g - B.p; d.y = 0; float l = len(d); if (l < .25f) return V(0, 0, 0); return d * (1 / l) * tmin(1.0f, l / slow); }
    void bot(int i, float dt, Inp& in, bool& fire, const std::vector<Box>& sol) {
        Player& B = pl[i]; float sk = (float)botSkill; MState m = ms(); float t = microT(); in.wish = V(0, 0, 0); in.jump = in.crouch = false; fire = false; float turn = 3 + 3.5f * sk;
        B.bThinkT -= dt; if (B.bThinkT <= 0) { B.bThinkT = rnd(.3f, .8f); float e = (2 - sk) * .045f + .01f; B.bErrY = rnd(-e, e); B.bErrP = rnd(-e, e); B.bWander = rnd(0, 2 * PI); }
        if (B.lives <= 0) { in.yaw = B.yaw + dt * .3f; in.pitch = 0; in.wish = goTo(B, V(cosf(B.bWander) * 10, 6, sinf(B.bWander) * 10)); return; }
        bool play = phase == PH_PLAY && B.inMicro; vec3 wander = V(cosf(B.bWander) * 6, 0, sinf(B.bWander) * 6); in.wish = goTo(B, wander, 3) * .5f;
        auto shootAt = [&](vec3 tp, float tol, vec3 nowP = V(0, -999, 0)) { aimAt(B, tp, dt, turn); if (aimErr(B, nowP.y > -900 ? nowP : tp) < tol && B.bFireT <= 0) { fire = true; B.bFireT = .25f + (2 - sk) * .25f + rnd(0, .2f); } };
        B.bFireT -= dt;
        // now and then a bot simply gets it wrong, like people do
        bool blunder = hr(seed, i * 13 + 5) < (sk < 1 ? .3f : sk < 2 ? .12f : .02f) && MICRO[id].kind != K_ACHIEVE && t > MICRO[id].dur * .3f;
        if (blunder && play) { in.wish = goTo(B, wander, 2); if (id == MG_HOLD && t > 1.5f) fire = true; if (id == MG_MOVE || id == MG_FREEZE) in.wish = id == MG_MOVE ? V(0, 0, 0) : goTo(B, V(0, 0, 0)); aimAt(B, B.p + in.wish * 5 + V(0, 1.5f, 0), dt, turn * .5f); in.yaw = B.yaw; in.pitch = B.pitch; return; }
        if (phase == PH_INTRO || phase == PH_PLAY) switch (id) {
        case MG_SHOOT: case MG_FIND: case MG_ONESHOT: { if (!play || B.hostWon) break; int n = targetCount(m), best = -1; float bd = 1e9f; for (int k = 0; k < n; k++) { if (popped >> k & 1) continue; Tgt g; if (!targetAt(m, k, t, g)) continue; float d = aimErr(B, g.p) * 10 + len(g.p - B.p) * .1f; if (d < bd) { bd = d; best = k; } }
            if (best >= 0) { Tgt g, g0; targetAt(m, best, t + .08f * speed, g); targetAt(m, best, t, g0); float d = len(g0.p - B.p); shootAt(g.p, tmin(.08f, (g0.r * .8f) / tmax(d, 1.0f)) * (sk >= 2 ? 1 : sk >= 1 ? 1.4f : 2.2f), g0.p); } break; }
        case MG_HOLD: if (play && sk < 1 && hr(seed, i) < .2f && t > 1) fire = true; in.wish = V(0, 0, 0); aimAt(B, V(0, 2, 0), dt, turn); break;
        case MG_FRAG: case MG_BOSS: { if (!play) break; if (id == MG_BOSS) { shootAt(bossPos(t), .08f); in.wish = goTo(B, V(cosf(t * .5f + i) * 9, 0, sinf(t * .5f + i) * 9), 2); break; }
            if (B.hostWon) break; int best = -1; float bd = 1e9f; for (int k = 0; k < MAXP; k++) { if (k == i || !pl[k].used || pl[k].lives <= 0) continue; float d = len(pl[k].p - B.p); if (d < bd) { bd = d; best = k; } } if (best >= 0) { shootAt(pl[best].p + V(0, 1, 0), .05f); in.wish = goTo(B, pl[best].p, 4) * .6f; } break; }
        case MG_JUMP: case MG_DUCK: { float rr = sqrtf(B.p.x * B.p.x + B.p.z * B.p.z); if (rr < 3) in.wish = norm(V(B.p.x, 0, B.p.z)); if (rr > ARENA_R - 2) in.wish = norm(V(-B.p.x, 0, -B.p.z)); if (!play && phase != PH_INTRO) break;
            float a = atan2f(B.p.z, B.p.x); float tn = t; int hitN = 0; for (int s = 0; s < 12; s++) { float tt = tn + s * .04f; float da = fabsf(wrapAngle(2 * (a - barAngle(m, tt)))) * .5f; if (da * rr < .25f + PRAD + .2f) { hitN = s; break; } if (s == 11) hitN = -1; }
            float lead = id == MG_JUMP ? .16f : .35f; if (hitN >= 0 && hitN * .04f < lead + (B.bErrY * 3)) { if (id == MG_JUMP) in.jump = !(sk < 1 && hr(seed + i, (int)(t * 2)) < .3f); else in.crouch = true; } if (id == MG_DUCK && sk >= 2) in.crouch = true; break; }
        case MG_RING: { vec3 c; float r; ringAt(m, tmin(t + .5f, MICRO[id].dur), c, r); in.wish = goTo(B, c, 1); break; }
        case MG_TILES: { int bestK = -1; float bs = -1e9f; for (int k = 0; k < TGRID * TGRID; k++) { vec3 c; if (!tileCell(k, c)) continue; float dr = tileDrop(m, k); if (dr <= t + .3f) continue; float s = (sk >= 1 ? dr * 2 : hr(seed + i, k) * 10) - len(c - B.p) * .35f; if (s > bs) { bs = s; bestK = k; } } if (bestK >= 0) { vec3 c; tileCell(bestK, c); in.wish = goTo(B, c, 1); } break; }
        case MG_FREEZE: in.wish = (sk < 1 && hr(seed, i + 9) < .25f && t > 1.5f) ? goTo(B, V(0, 0, 0)) : V(0, 0, 0); break;
        case MG_MOVE: { vec3 r = B.p; r.y = 0; float l = len(r); vec3 tg = l > .1f ? V(-r.z, 0, r.x) * (1 / l) : V(1, 0, 0); in.wish = norm(tg + (l > 9 ? r * (-.1f) : l < 4 ? r * .1f : V(0, 0, 0))); if (sk < 1 && hr(seed, i + 3) < .25f && t > 2) in.wish = V(0, 0, 0); break; }
        case MG_CATCH: { if (B.hostWon) break; int n = targetCount(m), best = -1; float bd = 1e9f; for (int k = 0; k < n; k++) { if (popped >> k & 1) continue; Tgt g; targetAt(m, k, t, g); float d = len(V(g.p.x - B.p.x, 0, g.p.z - B.p.z)) * (1 + (k % 3) * (2 - sk) * .3f); if (d < bd) { bd = d; best = k; } } if (best >= 0) { Tgt g; targetAt(m, best, t, g); in.wish = goTo(B, g.p, .5f); aimAt(B, g.p, dt, turn); } break; }
        case MG_DODGE: { vec3 push = V(0, 0, 0); for (int k = 0; k < NBALLS; k++) { vec3 b0, b1; if (!ballAt(m, k, t, b0) || !ballAt(m, k, t + .05f, b1)) continue; vec3 dv = (b1 - b0) * 20; vec3 rel = B.p - b0; rel.y = 0; vec3 dd = norm(V(dv.x, 0, dv.z)); float along = dot(rel, dd); if (along < 0 || along > 8 + sk * 4) continue; vec3 side = rel - dd * along; float sd = len(side); if (sd < 1.6f) push += (sd > .05f ? side * (1 / sd) : V(-dd.z, 0, dd.x)) * (1.6f - sd); if (b0.y < .5f && along < 2.2f && sd < 1) in.jump = sk > 0; }
            if (len(push) > .05f && (sk > 0 || hr(seed + i, (int)t) < .5f)) in.wish = norm(push); else in.wish = goTo(B, V(0, 0, 0), 4) * .3f; break; }
        case MG_CLIMB: { int s = i % stairCount(m); int step = (int)clampf(floorf(B.p.y / .5f + .05f) + 1, 0, 6); if (B.p.y < .1f) step = 0; Box b = stairBox(m, s, step); vec3 c = (b.lo + b.hi) * .5f; if (B.p.y > 3.3f) { Box tb = stairBox(m, s, 6); c = (tb.lo + tb.hi) * .5f; } in.wish = goTo(B, c, .4f); if (sk >= 1 && step > 0 && B.ground && len(V(c.x - B.p.x, 0, c.z - B.p.z)) < 1.4f && hr(seed + i, (int)(t * 3)) < .1f) in.jump = true; break; }
        case MG_COLOR: { float a = colorRot(m, tmin(MICRO[id].dur, t + .5f)) + (colorTarget(m) + .5f) * PI / 2; if (sk < 1 && hr(seed, i + 5) < .3f) a += PI / 2; in.wish = goTo(B, V(cosf(a) * 7, 0, sinf(a) * 7), 1); break; }
        case MG_SPAM: if (play && B.shots < SPAM_N + 2) { aimAt(B, V(0, 3, 0), dt, turn); if (B.bFireT <= 0) { fire = true; B.bFireT = .08f + (2 - sk) * .1f + rnd(0, .05f); } } break;
        }
        float rr = sqrtf(B.p.x * B.p.x + B.p.z * B.p.z); if (rr > ARENA_R - 1.5f && dot(in.wish, V(B.p.x, 0, B.p.z)) > 0) in.wish = in.wish - V(B.p.x, 0, B.p.z) * (dot(in.wish, V(B.p.x, 0, B.p.z)) / (rr * rr)) - V(B.p.x, 0, B.p.z) * (.3f / rr);
        if (!(id == MG_SHOOT || id == MG_FIND || id == MG_ONESHOT || id == MG_FRAG || id == MG_BOSS || id == MG_CATCH || id == MG_HOLD || id == MG_SPAM) || !(phase == PH_PLAY || phase == PH_INTRO)) { if (len(in.wish) > .1f) aimAt(B, B.p + in.wish * 5 + V(0, 1.5f, 0), dt, turn * .5f); }
        in.yaw = B.yaw; in.pitch = B.pitch; (void)sol;
    }

    // ---------------------------------------------------------------- tick
    void update(float dt, const Inp* in) {
        if (!active && !connecting) return;
        netRecv();
        if (role == R_CLIENT) { lastHeard += dt; if (lastHeard > 6) { say(active ? "lost the host" : "no answer from the host"); leave(); return; } }
        if (!active) { if (connecting) netSend(dt); return; }
        now += dt; if (statusT > 0) statusT -= dt;
        if (role != R_CLIENT) hostFlow();
        std::vector<Box> sol; solids(sol);
        for (int i = 0; i < MAXP; i++) { Player& P = pl[i]; if (!P.used || !controls(i)) continue; Inp x; bool f = false;
            if (i == me && !P.bot && !autoplay) { if (!in) continue; x = *in; f = x.fire || (x.fireHeld && !(id == MG_ONESHOT)); } else bot(i, dt, x, f, sol);
            if (P.fireCd > 0) P.fireCd -= dt; movePlayer(i, x, dt, sol); if (f && P.fireCd <= 0) fire(i, sol); judge(i, dt, sol); }
        // countdown ticks in the last seconds
        if (phase == PH_PLAY && id != MG_BOSS) { int left = (int)ceilf(playDur() - (float)(now - phT0)); if (left != tickSeen && left <= 3 && left > 0) { tickSeen = left; emit(GE_TICK, V(0, 0, 0), V(0, 0, 0), left); } } else tickSeen = -1;
        // other people's shots and smoothing for drawing
        for (int i = 0; i < MAXP; i++) { Player& P = pl[i]; if (!P.used) continue; if (!controls(i)) { if (P.shotSeq != P.shotSeen) { P.shotSeen = P.shotSeq; emit(GE_SHOT, P.p + V(0, eyeH(P.crouch), 0), P.shotEnd, i, 0); } float k = 1 - expf(-dt * 18); P.rp = P.rp + (P.p - P.rp) * k; P.ryaw = P.ryaw + wrapAngle(P.yaw - P.ryaw) * k; P.rpitch += (P.pitch - P.rpitch) * k; if (len(P.p - P.rp) > 6) P.rp = P.p; }
            else { P.rp = P.p; P.ryaw = P.yaw; P.rpitch = P.pitch; } P.hurtT = tmax(0.0f, P.hurtT - dt); }
        netSend(dt);
    }

    // ---------------------------------------------------------------- network
    void writePlayer(Msg& m, int i) { const Player& P = pl[i]; m.w8(i); m.w8((P.used ? 1 : 0) | (P.bot ? 2 : 0) | (P.inMicro ? 4 : 0) | (P.crouch ? 8 : 0) | (P.ground ? 16 : 0) | (P.fallen ? 32 : 0)); m.wstr(P.name); m.w8(P.lives); m.w16(P.score); m.w8(P.res);
        m.wv(P.p); m.wv(P.v); m.wf(P.yaw); m.wf(P.pitch); m.w8(P.shotSeq); m.wv(P.shotEnd); m.w8(P.knockSeq); m.wv(P.knockV); }
    void netSend(float dt) {
        if (role == R_LOCAL || !sock.open) return; sendT -= dt; if (sendT > 0) return; sendT = 1 / 30.0f;
        if (role == R_CLIENT) {
            Msg m; m.w32(NET_MAGIC);
            if (connecting && !active) { helloT -= 1 / 30.0f; if (helloT > 0) return; helloT = .5f; m.w8(P_HELLO); m.w8(NET_VERSION); m.wstr(pl[0].name); sock.send(hostAddr, m); return; }
            if (me < 0) return; const Player& P = pl[me]; m.w8(P_DATA); m.w8(me); m.w32(up.lastIn); m.w16((int)P.stSeq); m.w8((P.lf ? 1 : 0) | (P.lw ? 2 : 0) | (P.lok ? 4 : 0) | (P.crouch ? 8 : 0) | (P.ground ? 16 : 0) | (P.fallen ? 32 : 0));
            m.wv(P.p); m.wv(P.v); m.wf(P.yaw); m.wf(P.pitch); m.w8(P.shotSeq); m.wv(P.shotEnd); m.w8(P.knockSeen); up.writeEvents(m, 1300); sock.send(hostAddr, m); return;
        }
        for (int c = 0; c < MAXP; c++) { if (!lk[c].used) continue; Msg m; m.w32(NET_MAGIC); m.w8(P_DATA); m.w8(c); m.w32(lk[c].lastIn); m.wf((float)now); m.w8(phase); m.wf(phT0); m.w8(id); m.w16((int)seq); m.w32(seed); m.wf(speed); m.w8(nPart); m.w32(popped); m.w16(tmax(0, bossHP)); m.w16(bossMax); m.w8(level); m.w8(winner + 1);
            int n = count(); m.w8(n); for (int i = 0; i < MAXP; i++) if (pl[i].used) writePlayer(m, i); sock.send(lk[c].addr, m); }
    }
    void netRecv() {
        if (!sock.open) return; sockaddr_in from; Msg m; double tNow = now;
        for (int guard = 0; guard < 400 && sock.recv(from, m); guard++) {
            if (m.r32() != NET_MAGIC || m.bad) continue; int type = m.r8();
            if (role == R_CLIENT) { if (!sameAddr(from, hostAddr)) continue; lastHeard = 0;   // seconds of silence, counted in update()
                if (type == P_REFUSE) { int why = m.r8(); say(why == 1 ? "host is full" : "host runs a different version"); connecting = false; active = false; sock.close(); return; }
                if (type == P_BYE) { say("the host left"); leave(); return; }
                if (type == P_WELCOME) { int s = m.r8(); if (!m.bad && s < MAXP) { me = s; } continue; }
                if (type == P_DATA) readSnapshot(m); continue; }
            // host
            int slot = -1; for (int i = 0; i < MAXP; i++) if (lk[i].used && sameAddr(lk[i].addr, from)) slot = i;
            if (type == P_HELLO) { int ver = m.r8(); char nm[16]; m.rstr(nm); if (m.bad) continue; Msg r; r.w32(NET_MAGIC);
                if (ver != NET_VERSION) { r.w8(P_REFUSE); r.w8(2); sock.send(from, r); continue; }
                if (slot < 0) { int s = addPlayer(nm[0] ? nm : "guest", false); if (s < 0) { for (int i = MAXP - 1; i >= 0 && s < 0; i--) if (pl[i].bot) { pl[i].used = false; s = addPlayer(nm[0] ? nm : "guest", false); } }
                    if (s < 0) { r.w8(P_REFUSE); r.w8(1); sock.send(from, r); continue; } lk[s].reset(); lk[s].used = true; lk[s].addr = from; lk[s].player = s; pl[s].link = s; slot = s; say("%s joined", pl[s].name); if (phase != PH_OVER && phase != PH_READY) pl[s].lives = START_LIVES; }
                lk[slot].lastRecv = tNow; r.w8(P_WELCOME); r.w8(slot); sock.send(from, r); continue; }
            if (slot < 0) continue; lk[slot].lastRecv = tNow;
            if (type == P_BYE) { say("%s left", pl[slot].name); pl[slot].used = false; lk[slot].reset(); continue; }
            if (type == P_DATA) { int s = m.r8(); u32 ack = m.r32(); int sq = m.r16(); int fl = m.r8(); vec3 p = m.rv(), v = m.rv(); float yw = m.rf(), pt = m.rf(); int ss = m.r8(); vec3 se = m.rv(); int kn = m.r8(); if (m.bad || s != slot) continue; (void)ack; (void)kn;
                Player& P = pl[slot]; P.p = p; P.v = v; P.yaw = yw; P.pitch = clampf(pt, -1.6f, 1.6f); P.crouch = fl & 8; P.ground = (fl & 16) != 0; P.fallen = (fl & 32) != 0; P.shotSeq = (u8)ss; P.shotEnd = se;
                if ((u32)sq == (seq & 0xffff)) { P.stSeq = seq; if (fl & 1) P.lf = true; P.lw = (fl & 2) != 0; P.lok = (fl & 4) != 0; if (P.lf && phase == PH_PLAY) P.res = 2; }
                lk[slot].readEvents(m, [&](Msg& e) { int t = e.r8(); int esq = e.r16(); if (e.bad) return; bool cur = (u32)esq == (seq & 0xffff);
                    if (t == EV_POP) { int k = e.r8(); if (!e.bad && cur) claim(slot, k); }
                    if (t == EV_HIT) { int v_ = e.r8(); vec3 d = e.rv(); if (!e.bad) hitPlayer(slot, v_, d); }
                    if (t == EV_DMG) { int n = e.r8(); if (!e.bad && cur) bossDamage(slot, tmin(n, 3)); } }); }
        }
        if (role != R_CLIENT) for (int i = 0; i < MAXP; i++) if (lk[i].used && now - lk[i].lastRecv > 6) { say("%s timed out", pl[i].name); pl[i].used = false; lk[i].reset(); }
    }
    void readSnapshot(Msg& m) {
        int you = m.r8(); u32 ack = m.r32(); float hnow = m.rf(); int ph = m.r8(); float pt0 = m.rf(); int mid = m.r8(); int sq = m.r16(); u32 sd = m.r32(); float sp = m.rf(); int np = m.r8(); u32 pop = m.r32(); int bh = m.r16(), bm = m.r16(); int lv = m.r8(); int win = m.r8() - 1; int n = m.r8();
        if (m.bad || you >= MAXP || mid >= MG_COUNT || ph > PH_OVER || n > MAXP) return; up.ack(ack);
        bool first = !active; if (first) { active = true; connecting = false; now = hnow; say("joined the party"); }
        if (fabs(now - hnow) > .25) now = hnow; else now += (hnow - now) * .1;
        me = you; if (ph != phase) emit(GE_PHASE, V(0, 0, 0), V(0, 0, 0), ph); u32 nseq = (seq & ~0xffffu) | (u32)sq; if (nseq < seq && seq - nseq > 0x8000) nseq += 0x10000;
        phase = ph; phT0 = pt0; id = mid; if (nseq != seq) { localPopped = 0; } seq = nseq; seed = sd; speed = clampf(sp, .5f, 3); nPart = np; u32 newly = pop & ~popped & ~localPopped;
        if (newly && phase == PH_PLAY) for (int k = 0; k < 32; k++) if (newly >> k & 1) { Tgt g; if (targetAt(ms(), k, microT(), g)) emit(GE_POP, g.p, V(0, 0, 0), id, -1); }
        popped = pop; bossHP = bh; bossMax = bm; level = lv; winner = win;
        bool seen[MAXP] = {}; for (int k = 0; k < n; k++) { int i = m.r8(); int fl = m.r8(); char nm[16]; m.rstr(nm); int lives = m.r8(), score = m.r16(), res = m.r8(); vec3 p = m.rv(), v = m.rv(); float yw = m.rf(), pc = m.rf(); int ss = m.r8(); vec3 se = m.rv(); int kn = m.r8(); vec3 kv = m.rv(); if (m.bad || i >= MAXP) return;
            Player& P = pl[i]; seen[i] = true; bool fresh = !P.used; P.used = true; P.bot = (fl & 2) != 0; P.inMicro = (fl & 4) != 0; memcpy(P.name, nm, 16); if (P.res != res && res && i != me) emit(GE_RESULT, P.p, V(0, 0, 0), i, res == 1);
            if (i == me && P.res != res && res == 1 && phase == PH_RESULT) emit(GE_RESULT, P.p, V(0, 0, 0), i, 1); if (i == me && res == 2 && P.res != 2 && phase == PH_RESULT && !P.lf) emit(GE_RESULT, P.p, V(0, 0, 0), i, 0);
            P.lives = lives; P.score = score; P.res = (u8)res; P.knockV = kv;
            if (i != me) { P.p = p; P.v = v; P.yaw = yw; P.pitch = pc; P.crouch = (fl & 8) != 0; P.ground = (fl & 16) != 0; P.fallen = (fl & 32) != 0; P.shotSeq = (u8)ss; P.shotEnd = se; P.knockSeq = (u8)kn; if (fresh) { P.rp = p; P.shotSeen = P.shotSeq; } }
            else { if (fresh || first) { P.p = p; P.yaw = yw; P.knockSeen = (u8)kn; P.shotSeen = P.shotSeq; } P.knockSeq = (u8)kn; } }
        for (int i = 0; i < MAXP; i++) if (!seen[i]) pl[i].used = false;
    }
};
