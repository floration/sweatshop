// game.h - two people in the dark with six bullets each. Everything you do makes a sound; the sounds are the game.
#pragma once
#include "arena.h"
#include "net.h"

enum Ev { E_STEP, E_SHOT, E_RICO, E_WHIZ, E_DRY, E_SHELL, E_OPEN, E_CLOSE, E_PING, E_TOSS, E_CLACK, E_BREATH, E_THUD, E_ALARM, E_COUNT };
struct SoundEv { u8 type, owner, var, mat; vec3 pos; float loud; };
enum Mode { MV_SNEAK, MV_WALK, MV_RUN };
static const float SPEED[3] = { 1.55f, 3.1f, 5.4f }, STRIDE[3] = { 0.62f, 0.86f, 1.4f }, STEP_LOUD[3] = { 0.045f, 0.3f, 0.85f };
static const float MAT_LOUD[4] = { 1.0f, 1.9f, 1.7f, 2.1f };
static const float EYE = 1.62f, RADIUS = 0.34f, BODY_R = 0.36f, BODY_H = 1.84f;
static const int CHAMBERS = 6, STONES = 2, WIN_SCORE = 5;
static const float FIRE_GAP = 0.5f, OPEN_T = 0.55f, SHELL_T = 0.42f, PING_CD = 6.0f, PING_RANGE = 26, PING_SPEED = 28, ROUND_ALARM = 90, ALARM_EVERY = 10, READY_T = 3.0f, REVEAL_T = 4.5f;
enum Role { R_SOLO, R_HOST, R_CLIENT, R_BOTS };
enum Phase { PH_WAIT, PH_READY, PH_LIVE, PH_REVEAL, PH_OVER };
static const int SKILLS = 3; static const char* SKILL_NAME[SKILLS] = { "half-deaf", "keen", "bat" };
static const float SK_SIGMA[SKILLS] = { 1.9f, 1.0f, 0.5f }, SK_REACT[SKILLS] = { .8f, .5f, .28f }, SK_AIM[SKILLS] = { .075f, .042f, .022f }, SK_HEAR[SKILLS] = { 1.8f, 1.0f, .65f }, SK_TURN[SKILLS] = { 3.5f, 5.5f, 8.0f };

struct Cmd { float fwd, side, yaw, pitch; int mode; bool fire, reload, ping, toss; };

struct Player {
    bool used, alive, bot, remote; char name[16];
    vec3 pos, vel; float yaw, pitch; int mode; float stepAcc; int ammo; float fireT; bool reloading; float shellT, pingT; int stones; float runT, windT, breathT; int foot, kills;
    vec3 netPos; float netYaw, netPitch; bool moving;
};
struct Stone { vec3 pos, vel; int owner; float restT; bool live; };
struct PingFx { vec3 o; float t; int owner; };
struct FlashFx { vec3 pos; int owner; bool shown; };

struct Game;
struct Bot {
    vec3 est; float conf, estAge; int goal, path; float Dg[GN * GN]; float listenT, aimT, relocT, stuckT, thinkT, sinceMove; vec3 lastPos; u32 rng; int skill; bool engaged, restore, init; float lostT, ry, rp;
    Cmd cmd;
    void reset(int sk, u32 seed) { memset(this, 0, sizeof *this); skill = sk; rng = seed | 1; goal = -1; }
    void hear(Game& g, int self, const SoundEv& e);
    void think(Game& g, int self, float dt);
    void setGoal(Game& g, int c);
};

struct Game {
    Arena ar; Player pl[2]; std::vector<Stone> stones; std::vector<PingFx> pings; std::vector<FlashFx> flashes; std::vector<SoundEv> sounds; Bot bot[2];
    int role, me, phase, round, score[2], roundWinner, matchWinner, preset, skill; u32 seed; float phaseT, roundT, alarmT, time; bool active; int killer;
    float D[2][GN * GN]; int fieldCell[2]; char myName[16]; char status[96]; float statusT;
    // net
    Socket sock; Link link; sockaddr_in peer; bool connecting; double lastSend, lastHello, joinStart; double sentAt;
    float acc; int ticks;

    Game() { ticks = 0; active = false; connecting = false; role = R_SOLO; me = 0; strcpy(myName, "you"); status[0] = 0; statusT = 0; link.reset(); acc = 0; time = 0; }
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(status, sizeof status, f, a); va_end(a); statusT = 4; LOG("status: %s", status); }
    Player& my() { return pl[me]; }
    vec3 eye(const Player& p) const { return p.pos + V(0, EYE, 0); }
    bool online() const { return role == R_HOST || role == R_CLIENT; }

    void initPlayer(int i, const char* name, bool isBot, bool remote) { Player& p = pl[i]; memset(&p, 0, sizeof p); p.used = true; p.bot = isBot; p.remote = remote; snprintf(p.name, 16, "%s", name); }
    void placeForRound(int i) {
        Player& p = pl[i]; int side = (i + round) & 1; p.pos = ar.spawnPos(side); p.yaw = ar.spawnYaw(side); p.pitch = 0; p.vel = V(0, 0, 0); p.alive = true; p.ammo = CHAMBERS; p.fireT = 0; p.reloading = false; p.pingT = 0; p.stones = STONES;
        p.runT = p.windT = p.breathT = 0; p.stepAcc = 0; p.netPos = p.pos; p.netYaw = p.yaw; p.netPitch = 0; fieldCell[i] = -1;
    }
    void setArena(int pr, u32 sd) { preset = pr; seed = sd; ar.generate(pr, sd); fieldCell[0] = fieldCell[1] = -1; }
    void beginRound() {
        stones.clear(); pings.clear(); flashes.clear(); for (int i = 0; i < 2; i++) if (pl[i].used) { placeForRound(i); if (pl[i].bot) bot[i].reset(skill, seed * 31 + round * 7 + i + 1); }
        phase = PH_READY; phaseT = READY_T; roundT = 0; alarmT = ROUND_ALARM; roundWinner = -1; killer = -1; updateFields(true); netRound();
    }
    void newMatch() { score[0] = score[1] = 0; round = 0; matchWinner = -1; pl[0].kills = pl[1].kills = 0; beginRound(); }
    void startSolo(int pr, u32 sd, int sk) { leave(); role = R_SOLO; me = 0; skill = sk; setArena(pr, sd); initPlayer(0, myName, false, false); initPlayer(1, "the other", true, false); active = true; newMatch(); }
    void startBots(int pr, u32 sd, int sk) { leave(); role = R_BOTS; me = 0; skill = sk; setArena(pr, sd); initPlayer(0, "west", true, false); initPlayer(1, "east", true, false); active = true; newMatch(); }

    void updateFields(bool force = false) { for (int i = 0; i < 2; i++) { if (!pl[i].used) continue; int c = ar.cellOf(pl[i].pos); if (force || c != fieldCell[i]) { fieldCell[i] = c; ar.field(c, D[i]); } } }

    // ---------------------------------------------------------------- sounds
    void emit(int type, int owner, vec3 pos, float loud, int mat = 0, int var = 0, bool replicate = false) {
        SoundEv e; e.type = (u8)type; e.owner = (u8)owner; e.pos = pos; e.loud = loud; e.mat = (u8)mat; e.var = (u8)var; sounds.push_back(e);
        for (int k = 0; k < 2; k++) if (pl[k].used && pl[k].bot && pl[k].alive && k != owner) bot[k].hear(*this, k, e);
        if (replicate && online() && owner == me && link.used) { Msg m; m.w8(N_SOUND); m.w8(type); m.w8(var); m.w8(mat); m.wv(pos); m.wf(loud); link.push(m); }
    }

    // ---------------------------------------------------------------- the revolver
    static float rayCylinder(vec3 o, vec3 d, vec3 c, float r, float h, float maxT) {
        float ox = o.x - c.x, oz = o.z - c.z, a = d.x * d.x + d.z * d.z; if (a < 1e-9f) return -1; float b = ox * d.x + oz * d.z, cc = ox * ox + oz * oz - r * r, disc = b * b - a * cc; if (disc < 0) return -1;
        float s = sqrtf(disc), t = (-b - s) / a; if (t < 0) t = (-b + s) / a; if (t < 0 || t > maxT) return -1; float y = o.y + d.y * t - c.y; return y >= 0 && y <= h ? t : -1;
    }
    // forced: -1 work it out here, 0/1 the shooter's machine already decided
    void resolveShot(int i, vec3 o, vec3 d, int forced) {
        int j = 1 - i; vec3 n; float tw = ar.ray(o, d, 90, &n); float te = pl[j].used && pl[j].alive ? rayCylinder(o, d, pl[j].pos, BODY_R, BODY_H, tw) : -1; bool hit = forced < 0 ? te >= 0 : forced == 1;
        emit(E_SHOT, i, o, 1.0f); FlashFx f; f.pos = o + d * tmin(0.55f, tw - 0.12f); f.owner = i; f.shown = false; flashes.push_back(f);
        if (online() && i == me && link.used) { Msg m; m.w8(N_SHOT); m.wv(o); m.wv(d); m.w8(hit ? 1 : 0); link.push(m); }
        if (hit && pl[j].alive) { kill(j, i); return; }
        vec3 hp = o + d * (tw - 0.04f); emit(E_RICO, i, hp, 0.45f, ar.matAt(hp));
        if (pl[j].used && pl[j].alive) { vec3 hc = pl[j].pos + V(0, 1.5f, 0); float t = clampf(dot(hc - o, d), 0, tw); vec3 cp = o + d * t; float dd = len(cp - hc); if (dd < 1.7f) emit(E_WHIZ, i, cp, 0.4f); }
    }
    void kill(int v, int k) {
        if (!pl[v].alive) return; pl[v].alive = false; emit(E_THUD, v, pl[v].pos + V(0, .3f, 0), 0.6f, ar.matAt(pl[v].pos)); killer = k; LOG("round %d: %s killed %s", round + 1, pl[k].name, pl[v].name);
        if (role == R_CLIENT) { phase = PH_REVEAL; phaseT = 99; return; }   // the host has the last word on the score
        pl[k].kills++; score[k]++; roundWinner = k; phase = PH_REVEAL; phaseT = REVEAL_T; if (score[k] >= WIN_SCORE) matchWinner = k; netRound();
    }

    // ---------------------------------------------------------------- one player, one tick
    void act(int i, const Cmd& c, float dt) {
        Player& p = pl[i]; if (!p.used || p.remote) return; p.yaw = c.yaw; p.pitch = clampf(c.pitch, -1.45f, 1.45f); if (!p.alive) return;
        bool frozen = phase != PH_LIVE && phase != PH_WAIT; vec3 f = V(sinf(p.yaw), 0, -cosf(p.yaw)), r = rightOf(p.yaw), wish = f * c.fwd + r * c.side; float wl = len(wish); if (wl > 1) wish = wish * (1 / wl);
        int mode = clampi(c.mode, 0, 2); if (mode == MV_RUN && c.fwd <= 0) mode = MV_WALK; float sp = frozen ? 0 : SPEED[mode]; vec3 tv = wish * sp; p.vel.x = damp(p.vel.x, tv.x, 11, dt); p.vel.z = damp(p.vel.z, tv.z, 11, dt);
        vec3 np = p.pos + p.vel * dt; ar.collide(np, RADIUS); vec3 mv = np - p.pos; p.pos = np; float spd = len2d(mv) / dt; p.mode = mode; p.moving = spd > 0.4f;
        if (p.moving) { p.stepAcc += len2d(mv); float st = STRIDE[mode]; if (p.stepAcc >= st) { p.stepAcc -= st; int m = ar.matAt(p.pos); vec3 foot = p.pos + rightOf(p.yaw) * ((p.foot & 1) ? .13f : -.13f); foot.y = 0.03f;
                float loud = STEP_LOUD[mode] * MAT_LOUD[m] * clampf(spd / SPEED[mode], .6f, 1.1f); emit(E_STEP, i, foot, loud, m, p.foot % STEP_VARS_G[m], true); p.foot++; } }
        else p.stepAcc = tmin(p.stepAcc, STRIDE[mode] * 0.55f);
        // running winds you; winded, you breathe loud enough to be heard a few metres off
        if (p.moving && mode == MV_RUN) { p.runT += dt; if (p.runT > 2.0f) p.windT = tmin(7.0f, p.windT + dt * 1.4f); } else { p.runT = tmax(0.0f, p.runT - dt); p.windT = tmax(0.0f, p.windT - dt * (p.moving ? .6f : 1.0f)); }
        if (p.windT > 0) { p.breathT -= dt; if (p.breathT <= 0) { p.breathT = 1.45f; emit(E_BREATH, i, eye(p) + f * 0.1f, 0.05f + 0.02f * p.windT, 0, 0, true); } } else p.breathT = 0;
        p.fireT = tmax(0.0f, p.fireT - dt); p.pingT = tmax(0.0f, p.pingT - dt);
        if (frozen && phase != PH_WAIT) return;
        if (p.reloading) { p.shellT -= dt; if (p.shellT <= 0) { p.ammo++; emit(E_SHELL, i, eye(p) + f * 0.35f + V(0, -.45f, 0), 0.07f, 0, 0, true); if (p.ammo >= CHAMBERS) { p.reloading = false; emit(E_CLOSE, i, eye(p) + f * 0.35f + V(0, -.45f, 0), 0.09f, 0, 0, true); } else p.shellT = SHELL_T; } }
        if (phase != PH_LIVE) return;
        if (c.reload && !p.reloading && p.ammo < CHAMBERS) { p.reloading = true; p.shellT = OPEN_T; emit(E_OPEN, i, eye(p) + f * 0.35f + V(0, -.45f, 0), 0.08f, 0, 0, true); }
        if (c.fire && p.fireT <= 0) {
            if (p.reloading) { p.reloading = false; emit(E_CLOSE, i, eye(p) + f * 0.35f + V(0, -.45f, 0), 0.09f, 0, 0, true); }
            if (p.ammo <= 0) { p.fireT = 0.25f; emit(E_DRY, i, eye(p) + f * 0.4f + V(0, -.3f, 0), 0.05f, 0, 0, true); }
            else { p.ammo--; p.fireT = FIRE_GAP; resolveShot(i, eye(p), dirFrom(p.yaw, p.pitch), -1); }
        }
        if (c.ping && p.pingT <= 0) doPing(i, false);
        if (c.toss && p.stones > 0) { p.stones--; vec3 d = dirFrom(p.yaw, p.pitch); Stone s; s.pos = eye(p) + d * 0.4f; s.vel = d * 11 + V(0, 2.6f, 0) + p.vel * .5f; s.owner = i; s.restT = 0; s.live = true; stones.push_back(s); emit(E_TOSS, i, s.pos, 0.04f);
            if (online() && i == me && link.used) { Msg m; m.w8(N_TOSS); m.wv(s.pos); m.wv(s.vel); link.push(m); } }
    }
    static const int STEP_VARS_G[4];
    void doPing(int i, bool alarm) {
        Player& p = pl[i]; p.pingT = PING_CD; PingFx f; f.o = eye(p); f.t = 0; f.owner = i; pings.push_back(f); emit(E_PING, i, f.o, alarm ? 1.0f : 0.85f, 0, alarm ? 1 : 0, false);
        if (online() && i == me && link.used) { Msg m; m.w8(N_PING); m.wv(f.o); m.w8(alarm ? 1 : 0); link.push(m); }
    }
    void stepStones(float dt) {
        for (size_t k = 0; k < stones.size();) { Stone& s = stones[k]; s.vel.y -= 9.8f * dt; vec3 np = s.pos + s.vel * dt; float sp = len(s.vel); bool hit = false; int hm = M_CONCRETE;
            if (ar.wallAt(np.x, np.z)) { if (ar.wallAt(np.x, s.pos.z)) s.vel.x = -s.vel.x; if (ar.wallAt(s.pos.x, np.z)) s.vel.z = -s.vel.z; if (!ar.wallAt(np.x, s.pos.z) && !ar.wallAt(s.pos.x, np.z)) { s.vel.x = -s.vel.x; s.vel.z = -s.vel.z; } s.vel = s.vel * 0.5f; np = s.pos; hit = true; hm = M_CONCRETE; }
            if (np.y > CEIL - 0.06f) { np.y = CEIL - 0.06f; s.vel.y = -fabsf(s.vel.y) * 0.5f; hit = true; }
            if (np.y < 0.06f) { np.y = 0.06f; hm = ar.matAt(np); if (s.vel.y < -0.8f) hit = true; s.vel.y = -s.vel.y * (hm == M_WATER ? 0.0f : 0.38f); s.vel.x *= hm == M_WATER ? 0.1f : 0.62f; s.vel.z *= hm == M_WATER ? 0.1f : 0.62f; }
            if (hit && sp > 1.2f) emit(E_CLACK, s.owner, np, clampf(sp / 10, 0.15f, 1) * 0.8f, hm);
            s.pos = np; if (s.pos.y < 0.07f && len(s.vel) < 0.4f) { s.restT += dt; s.vel = V(0, 0, 0); } if (s.restT > 1.5f) { stones[k] = stones.back(); stones.pop_back(); } else k++; }
    }

    // ---------------------------------------------------------------- the round
    void tick(float dt, const Cmd* mine) {
        time += dt;
        for (int i = 0; i < 2; i++) { if (!pl[i].used) continue; if (pl[i].remote) { Player& p = pl[i]; vec3 d = p.netPos - p.pos; if (len(d) > 4) p.pos = p.netPos; else p.pos = p.pos + d * tmin(1.0f, dt * 14); p.yaw += wrapAngle(p.netYaw - p.yaw) * tmin(1.0f, dt * 14); p.pitch = p.netPitch; continue; }
            if (pl[i].bot) { bot[i].think(*this, i, dt); act(i, bot[i].cmd, dt); } else if (i == me && mine) act(i, *mine, dt); }
        updateFields();
        stepStones(dt);
        for (size_t k = 0; k < pings.size();) { pings[k].t += dt; if (pings[k].t * PING_SPEED > PING_RANGE + 6) { pings[k] = pings.back(); pings.pop_back(); } else k++; }
        if (role == R_CLIENT) { if (phase == PH_READY) phaseT = tmax(0.0f, phaseT - dt); if (phase == PH_LIVE) roundT += dt; return; }
        if (phase == PH_READY) { phaseT -= dt; if (phaseT <= 0) { phase = PH_LIVE; roundT = 0; netRound(); } }
        else if (phase == PH_LIVE) {
            roundT += dt; alarmT -= dt;
            if (alarmT <= 0) { alarmT = ALARM_EVERY; emit(E_ALARM, 255, V(ARENA / 2, CEIL, ARENA / 2), 1.0f); for (int i = 0; i < 2; i++) if (pl[i].used && pl[i].alive && !pl[i].remote) doPing(i, true); if (online()) { Msg m; m.w8(N_ALARM); link.push(m); } }
        }
        else if (phase == PH_REVEAL) { phaseT -= dt; if (phaseT <= 0) { if (matchWinner >= 0) { phase = PH_OVER; phaseT = 0; netRound(); } else { round++; beginRound(); } } }
    }
    void update(float dt, const Cmd* mine) {
        if (statusT > 0) statusT -= dt;
        netPoll(dt); if (!active) return;
        const float STEP = 1.0f / 120; acc += tmin(dt, 0.1f); Cmd local = {}; if (mine) local = *mine;
        while (acc >= STEP) { acc -= STEP; tick(STEP, mine ? &local : 0); local.fire = local.reload = local.ping = local.toss = false; ticks++; }   // buttons act once
    }

    // ---------------------------------------------------------------- network
    enum NetEv { N_SOUND = 1, N_SHOT, N_TOSS, N_PING, N_ROUND, N_ALARM };
    void netRound() {
        if (role != R_HOST || !link.used) return; Msg m; m.w8(N_ROUND); m.w8(round); m.w8(phase); m.w8(score[0]); m.w8(score[1]); m.w8(roundWinner + 1); m.w8(matchWinner + 1); m.w8((pl[0].alive ? 1 : 0) | (pl[1].alive ? 2 : 0)); m.wf(phaseT); link.push(m);
    }
    void host(int pr, u32 sd) {
        leave(); if (!sock.start(NET_PORT, g_netLoopback)) { say("could not open port %d (already hosting?)", NET_PORT); return; }
        role = R_HOST; me = 0; skill = 1; setArena(pr, sd); initPlayer(0, myName, false, false); pl[1].used = false; active = true; score[0] = score[1] = 0; round = 0; matchWinner = -1;
        stones.clear(); pings.clear(); placeForRound(0); phase = PH_WAIT; updateFields(true); say("hosting on port %d - waiting for someone", NET_PORT);
    }
    void join(const char* ip) {
        leave(); if (!resolveHost(ip, peer)) { say("cannot find %s", ip); return; } if (!sock.start(0, g_netLoopback)) { say("no network"); return; }
        role = R_CLIENT; me = 1; connecting = true; joinStart = lastHello = -1; say("calling %s ...", ip);
    }
    void leave() {
        if (sock.open && link.used) { Msg m; m.w32(NET_MAGIC); m.w8(P_BYE); for (int i = 0; i < 3; i++) sock.send(link.addr, m); }
        sock.close(); link.reset(); connecting = false; active = false; acc = 0;
    }
    void sendData() {
        Msg m; m.w32(NET_MAGIC); m.w8(P_DATA); m.w32(link.lastIn); Player& p = pl[me]; m.wv(p.pos); m.wf(p.yaw); m.wf(p.pitch); m.w8(p.alive ? 1 : 0); link.writeEvents(m); sock.send(link.addr, m);
    }
    void onEvent(Msg& e) {
        int other = 1 - me; int t = e.r8();
        if (t == N_SOUND) { int ty = e.r8(), var = e.r8(), mat = e.r8(); vec3 p = e.rv(); float l = e.rf(); if (e.bad || ty >= E_COUNT || mat > 3) return; emit(ty, other, p, clampf(l, 0, 1.5f), mat, var); }
        else if (t == N_SHOT) { vec3 o = e.rv(), d = e.rv(); int h = e.r8(); if (e.bad || !active) return; resolveShot(other, o, norm(d), h ? 1 : 0); }
        else if (t == N_TOSS) { vec3 p = e.rv(), v = e.rv(); if (e.bad) return; Stone s; s.pos = p; s.vel = v; s.owner = other; s.restT = 0; s.live = true; stones.push_back(s); emit(E_TOSS, other, p, 0.04f); }
        else if (t == N_PING) { vec3 o = e.rv(); int al = e.r8(); if (e.bad) return; PingFx f; f.o = o; f.t = 0; f.owner = other; pings.push_back(f); emit(E_PING, other, o, al ? 1.0f : 0.85f, 0, al); }
        else if (t == N_ALARM) { emit(E_ALARM, 255, V(ARENA / 2, CEIL, ARENA / 2), 1.0f); if (pl[me].alive) doPing(me, true); }
        else if (t == N_ROUND && role == R_CLIENT) {
            int rd = e.r8(), ph = e.r8(), s0 = e.r8(), s1 = e.r8(), rw = e.r8() - 1, mw = e.r8() - 1, al = e.r8(); float pt = e.rf(); if (e.bad || ph > PH_OVER) return;
            bool fresh = ph == PH_READY && (phase != PH_READY || rd != round); round = rd; if (fresh) { stones.clear(); pings.clear(); flashes.clear(); placeForRound(0); placeForRound(1); updateFields(true); }
            phase = ph; phaseT = pt; score[0] = s0; score[1] = s1; roundWinner = rw; matchWinner = mw; pl[0].alive = (al & 1) != 0; pl[1].alive = (al & 2) != 0; if (ph == PH_REVEAL && rw >= 0) killer = rw; if (ph == PH_LIVE) roundT = 0;
        }
    }
    void netPoll(float dt) {
        (void)dt; if (!sock.open) return; double now = nowSec(); sockaddr_in from; Msg m;
        if (role == R_CLIENT && connecting) {
            if (joinStart < 0) joinStart = now; if (now - lastHello > 0.4) { lastHello = now; Msg h; h.w32(NET_MAGIC); h.w8(P_HELLO); h.w8(NET_VERSION); h.wstr(myName); sock.send(peer, h); }
            if (now - joinStart > 8) { leave(); say("nobody answered"); return; }
        }
        while (sock.recv(from, m)) {
            if (m.r32() != NET_MAGIC || m.bad) continue; int type = m.r8();
            if (role == R_HOST) {
                if (type == P_HELLO) { int ver = m.r8(); char nm[16]; m.rstr(nm); if (m.bad) continue;
                    if (ver != NET_VERSION) { Msg r; r.w32(NET_MAGIC); r.w8(P_REFUSE); r.w8(0); sock.send(from, r); continue; }
                    if (link.used && !sameAddr(link.addr, from)) { Msg r; r.w32(NET_MAGIC); r.w8(P_REFUSE); r.w8(1); sock.send(from, r); continue; }
                    bool fresh = !link.used; if (fresh) { link.reset(); link.used = true; link.addr = from; initPlayer(1, nm[0] ? nm : "them", false, true); say("%s walked in", pl[1].name); }
                    link.lastRecv = now; Msg w; w.w32(NET_MAGIC); w.w8(P_WELCOME); w.w8(preset); w.w32(seed); w.wstr(myName); sock.send(from, w); if (fresh) newMatch(); continue; }
                if (!link.used || !sameAddr(from, link.addr)) continue;
            } else {
                if (!sameAddr(from, peer)) continue;
                if (type == P_REFUSE) { int why = m.r8(); leave(); say(why ? "that game is full" : "different version of hearsay"); return; }
                if (type == P_WELCOME && connecting) { int pr = m.r8(); u32 sd = m.r32(); char nm[16]; m.rstr(nm); if (m.bad || pr >= PRESETS) continue; connecting = false; setArena(pr, sd); initPlayer(0, nm[0] ? nm : "them", false, true); initPlayer(1, myName, false, false);
                    link.reset(); link.used = true; link.addr = from; link.lastRecv = now; active = true; round = -1; phase = PH_WAIT; placeForRound(0); placeForRound(1); updateFields(true); say("in %s with %s", ARENA_NAME[pr], pl[0].name); continue; }
                if (!link.used) continue;
            }
            if (type == P_BYE) { char nm[16]; snprintf(nm, 16, "%s", pl[1 - me].name); if (role == R_HOST) { link.reset(); pl[1].used = false; phase = PH_WAIT; placeForRound(0); say("%s left - waiting again", nm); } else { leave(); say("%s left", nm); } return; }
            if (type != P_DATA) continue;
            link.lastRecv = now; link.ack(m.r32()); vec3 p = m.rv(); float y = m.rf(), pi = m.rf(); int al = m.r8(); if (m.bad) continue; (void)al;
            Player& o = pl[1 - me]; o.netPos = p; o.netYaw = y; o.netPitch = clampf(pi, -1.5f, 1.5f);
            link.readEvents(m, [&](Msg& e) { onEvent(e); });
        }
        if (link.used) { if (now - link.lastRecv > 6) { const char* who = pl[1 - me].name; char nm[16]; snprintf(nm, 16, "%s", who); if (role == R_HOST) { link.reset(); pl[1].used = false; phase = PH_WAIT; placeForRound(0); say("lost %s - waiting again", nm); } else { leave(); say("lost the connection"); } return; }
            if (now - lastSend > 1.0 / 30) { lastSend = now; sendData(); } }
    }
};
const int Game::STEP_VARS_G[4] = { 3, 2, 2, 2 };

// ---------------------------------------------------------------- the other one, when it is a bot
// It only knows what it hears (with an error that grows with distance and around corners) and what a muzzle flash
// or its own sonar shows it. It stops to listen, creeps when close, shoots at what it is sure of, then moves.
void Bot::setGoal(Game& g, int c) { if (c < 0 || g.ar.wall[c]) return; goal = c; g.ar.field(c, Dg); stuckT = 0; }
void Bot::hear(Game& g, int self, const SoundEv& e) {
    if (e.owner == self || e.owner > 1) return; if (e.type == E_WHIZ && e.owner != self) { relocT = tmax(relocT, 1.2f); }
    Player& p = g.pl[self]; vec3 ear = g.eye(p); float straight = len(e.pos - ear); bool direct = g.ar.sees(ear, e.pos); float path = g.D[self][g.ar.cellOf(e.pos)]; float dist = direct ? straight : tmax(straight, path);
    float level = e.loud / tmax(dist, 0.6f) * (direct ? 1.0f : 0.45f); if (level < 0.009f * SK_HEAR[skill]) return;
    if (e.type == E_RICO || e.type == E_WHIZ) return;   // those say where the bullet went, not where the shooter is
    float sigma = SK_SIGMA[skill] * (0.3f + dist * 0.055f) * (direct ? 1.0f : 1.8f) * (e.type == E_SHOT || e.type == E_PING ? 0.55f : 1.0f);
    bool flash = e.type == E_SHOT && g.ar.sees(ear, e.pos + V(0, -.3f, 0)); if (flash) sigma = 0.15f + dist * 0.01f;
    vec3 guess = e.pos + V(gauss(rng) * sigma, 0, gauss(rng) * sigma); guess.y = 0; float w = clampf(level * 25, 0.35f, 1.0f);
    if (conf < 0.12f || estAge > 2.5f) est = guess; else est = mix(est, guess, w * 0.75f);
    float c = clampf(0.3f + level * 10, 0, 1); if (flash) c = 1; if (e.type == E_SHOT && direct) c = tmax(c, 0.8f); conf = tmax(conf * 0.7f, c); estAge = 0; lostT = 0;
    if (e.type == E_PING && dist < PING_RANGE && direct) relocT = tmax(relocT, 1.4f);   // they just saw me
}
void Bot::think(Game& g, int self, float dt) {
    Player& p = g.pl[self]; int foe = 1 - self; Player& o = g.pl[foe]; Cmd& c = cmd; c.fwd = c.side = 0; c.fire = c.reload = c.ping = c.toss = false; if (c.mode < 0 || c.mode > 2) c.mode = MV_WALK; if (!p.alive) return;
    if (restore) { c.yaw = ry; c.pitch = rp; restore = false; } if (!init) { c.yaw = p.yaw; init = true; } estAge += dt; conf *= expf(-dt / 2.8f); aimT = tmax(0.0f, aimT - dt * 0.5f); listenT -= dt; relocT -= dt;
    vec3 eye = g.eye(p);
    // my own sonar: when the ring reaches them and nothing is in the way, I know exactly where they are
    for (size_t k = 0; k < g.pings.size(); k++) { const PingFx& f = g.pings[k]; if (f.owner != self || !o.alive) continue; float d = len(o.pos + V(0, 1, 0) - f.o), r0 = (f.t - dt) * PING_SPEED, r1 = f.t * PING_SPEED; if (d >= r0 && d < r1 && d < PING_RANGE && g.ar.sees(f.o, o.pos + V(0, 1, 0))) { est = o.pos; est.y = 0; conf = 1; estAge = 0; } }
    if (g.phase != PH_LIVE) { c.yaw = p.yaw; c.pitch = 0; return; }
    vec3 tgt = est + V(0, 1.15f, 0), to = tgt - eye; float dEst = len2d(to);
    bool canSee = conf > 0.5f && dEst < 34 && g.ar.sees(eye, tgt) && p.ammo > 0;
    auto turnTo = [&](float yaw, float pitch, float rate) { float dy = wrapAngle(yaw - c.yaw), m = rate * dt; c.yaw += clampf(dy, -m, m); c.pitch += clampf(pitch - c.pitch, -m, m); };
    auto walkTo = [&](int mode) {
        if (goal < 0) return false; int cur = g.ar.cellOf(p.pos); if (cur == goal) return false; int nx = g.ar.downhill(cur, Dg); if (nx == cur) { goal = -1; return false; }
        vec3 aim = g.ar.center(nx); int nn = g.ar.downhill(nx, Dg); if (nn != nx && g.ar.sees(p.pos + V(0, .5f, 0), g.ar.center(nn) + V(0, .5f, 0))) aim = mix(aim, g.ar.center(nn), 0.5f);
        vec3 d = aim - p.pos; d.y = 0; float want = yawOf(d), rel = wrapAngle(want - c.yaw); c.fwd = cosf(rel); c.side = sinf(rel); c.mode = mode; return true; };
    sinceMove += dt; if (len2d(p.pos - lastPos) > 0.4f) { lastPos = p.pos; sinceMove = 0; }
    if (sinceMove > 2.5f && goal >= 0 && listenT <= 0) { setGoal(g, rnd32(rng) % (GN * GN)); sinceMove = 0; }

    if (canSee && relocT < 0.6f) {   // engage: stand still (silent), line up, fire once sure
        engaged = true; float wy = yawOf(to), wp = pitchOf(to); turnTo(wy, wp, SK_TURN[skill]); float err = fabsf(wrapAngle(wy - c.yaw)) + fabsf(wp - c.pitch);
        if (err < 0.12f) aimT += dt * 1.5f; c.mode = MV_SNEAK;
        if (aimT > SK_REACT[skill] && p.fireT <= 0) {   // the hand shakes: this one command carries the error, the next looks where it meant to
            ry = c.yaw; rp = c.pitch; restore = true; c.yaw += gauss(rng) * SK_AIM[skill] * (1 + dEst * 0.02f); c.pitch += gauss(rng) * SK_AIM[skill] * 0.6f; c.fire = true; aimT = 0; conf *= 0.55f;
            int pick = -1; for (int k = 0; k < 40; k++) { int cand = g.ar.cellOf(p.pos + V(rnd01(rng) * 12 - 6, 0, rnd01(rng) * 12 - 6)); if (!g.ar.wall[cand] && cand != g.ar.cellOf(p.pos)) { pick = cand; break; } } if (pick >= 0) { setGoal(g, pick); relocT = 1.8f; } }
        return;
    }
    engaged = false;
    if (p.ammo < CHAMBERS && !p.reloading && (p.ammo == 0 || conf < 0.25f) && relocT <= 0) c.reload = true;
    if (relocT > 0 && goal >= 0) { if (walkTo(MV_RUN)) { float wy = yawOf(to); if (conf > .3f) turnTo(wy, 0, SK_TURN[skill] * .5f); else turnTo(c.yaw + c.side * 0.8f, 0, 3); } return; }
    if (conf > 0.2f) {   // go and find it: creep in close, keep the gun on where it should be
        int ec = g.ar.cellOf(est); if (ec != goal) setGoal(g, ec); bool moving = walkTo(dEst < 12 ? MV_SNEAK : MV_WALK); turnTo(yawOf(to), pitchOf(to) * .5f, SK_TURN[skill] * 0.6f);
        if (!moving) { conf *= 0.5f; listenT = 1.5f + rnd01(rng) * 1.5f; }
        return;
    }
    // nothing to go on: wander, stop to listen, sometimes ping, sometimes throw a stone somewhere to see what moves
    if (listenT > 0) { c.fwd = c.side = 0; turnTo(c.yaw + 0.6f * dt * 5, 0, 1.2f); return; }
    lostT += dt;
    if (lostT > 9 && p.pingT <= 0 && rnd01(rng) < dt * 0.25f) { c.ping = true; lostT = 4; }
    if (p.stones > 0 && rnd01(rng) < dt * 0.02f) { c.toss = true; c.pitch = 0.25f; }
    if (goal < 0 || !walkTo(MV_WALK)) { int pick = -1; for (int k = 0; k < 50 && pick < 0; k++) { int cand = rnd32(rng) % (GN * GN); if (!g.ar.wall[cand] && g.D[self][cand] > 10 && g.D[self][cand] < 1e8f) pick = cand; } if (pick >= 0) setGoal(g, pick); listenT = rnd01(rng) < 0.5f ? 1 + rnd01(rng) * 2.5f : 0; return; }
    if (c.fwd != 0 || c.side != 0) { float wy = c.yaw + atan2f(c.side, c.fwd); turnTo(wy, 0, 3.0f); }
}
