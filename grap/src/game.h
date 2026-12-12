// game.h - the rules: altars, towers, effigies, turns, scoring, bots, and host/client networking.
#pragma once
#include "physics.h"
#include "net.h"
#include "themes.h"

enum Kind { K_ALTAR, K_PILLAR, K_STONE, K_RUST, K_BONE, K_VOLATILE, K_SOUL, K_EFFIGY, K_BALL, K_BOMB, K_SKULL, K_COUNT };
struct KindInfo { const char* name; int points; float density, fric, rest; };
static const KindInfo KINDS[K_COUNT] = {
    { "altar", 0, 0, .75f, .1f }, { "pillar", 0, 0, .6f, .1f }, { "stone", 10, 10.0f, .65f, .06f }, { "rust", 25, 22.0f, .55f, .04f }, { "bone", 15, 5.0f, .6f, .15f },
    { "volatile", 30, 8.0f, .6f, .08f }, { "soul", 60, 10.0f, .5f, .1f }, { "effigy", 100, 5.0f, .7f, .05f }, { "iron", 0, 0, .5f, .12f }, { "hellfire", 0, 0, .5f, .2f }, { "skull", 0, 0, .5f, .35f } };
static inline bool isBlock(int k) { return k >= K_STONE && k <= K_EFFIGY; }
static inline bool isShot(int k) { return k >= K_BALL; }

enum Ammo { A_BALL, A_BOMB, A_SKULLS, A_COUNT };
struct AmmoInfo { const char* name; const char* desc; };
static const AmmoInfo AMMO[A_COUNT] = { { "iron", "a ball of black iron" }, { "hellfire", "bursts on impact" }, { "skull volley", "three skulls, spread" } };

enum Mode { MODE_SOLO, MODE_VERSUS };
enum Role { R_LOCAL, R_HOST, R_CLIENT };
enum Phase { PH_AIM, PH_FLIGHT, PH_RESULT, PH_OVER };
enum GEType { GE_IMPACT, GE_BOOM, GE_SCORE, GE_THROW, GE_TURN, GE_BELL, GE_FUSE, GE_VANISH, GE_FAIL };
struct GEvent { int type; vec3 p; float a; int b, c; };
struct Aim { bool aiming; vec3 o, d; float pow; int ammo; };

struct Player { bool used, bot, human, remote; char name[16]; int score, throwsLeft, ammo[A_COUNT]; Aim aim; };

static const float ALTAR = 5.5f, STEP = 1 / 240.0f;
static const vec3 EFF_HE = { 0.2f, 0.42f, 0.2f };
static const char* PLAYER_NAMES[MAXP] = { "", "", "", "", "", "", "", "" };
static const char* BOT_NAMES[8] = { "the deacon", "mother rot", "lord ashen", "the hollow", "saint gutter", "old gallows", "the tithe", "sister wax" };

// events that must arrive (host -> client unless noted)
enum EvType { EV_LEVEL = 1, EV_BODY, EV_PLAYER, EV_YOU, EV_DEAD, EV_FX, EV_BANNER, EV_THROW /* client -> host */, EV_STATE };

struct Game {
    Phys ph; int mode = MODE_SOLO, role = R_LOCAL; bool active = false;
    Player pl[MAXP]; int turn = 0, me = 0, phase = PH_AIM, lastThrower = 0; float phaseT = 0, now = 0, acc = 0;
    int theme = 0, themePick = -1;
    int rite = 1, riteScore0 = 0, seed = 1, throwsEach = 6, nbots = 1, humans = 1, botSkill = 1; int effLeft = 0, blocksLeft = 0;
    int turnFalls = 0, turnPoints = 0; bool turnEffigy = false; float turnTimer = 0;
    char banner[48]; float bannerT = 0; int bannerCol = 0; char status[96]; float statusT = 0;
    std::vector<GEvent> ev; std::vector<u8> claimed; bool autoplay = false;
    float botT = 0; vec3 botAimFrom, botAimTo; vec3 botVel; int botAmmo = 0; bool botReady = false;
    // network
    Socket sock; Link link[MAXP]; sockaddr_in hostAddr; bool connecting = false; float connT = 0, sendT = 0; double netClock = 0; u32 cursor[MAXP]; std::vector<Impact> outImpacts;
    std::vector<vec3> netP; std::vector<quat> netQ; std::vector<u8> known; bool throwSent = false; Aim myAim; int myAimTurn = -1;

    Player& cur() { return pl[turn]; }
    bool authoritative() const { return role != R_CLIENT; }
    bool myTurn() const { if (!active || phase != PH_AIM) return false; const Player& p = pl[turn]; if (!p.used || p.bot || p.throwsLeft <= 0) return false; if (role == R_CLIENT) return turn == me; if (role == R_HOST) return turn == me; return p.human; }
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(status, sizeof status, f, a); va_end(a); statusT = 5; LOG("status: %s", status); }
    void push(int type, vec3 p, float a = 0, int b = 0, int c = 0) { GEvent e = { type, p, a, b, c }; ev.push_back(e); if (role == R_HOST && type != GE_IMPACT) { Msg m; m.w8(EV_FX); m.w8(type); m.wv(p); m.wf(a); m.w8(b); m.w8(c); broadcast(m); } }
    void setBanner(int col, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(banner, sizeof banner, f, a); va_end(a); bannerT = 3.2f; bannerCol = col; if (role == R_HOST) { Msg m; m.w8(EV_BANNER); m.w8(col); int k = (int)strlen(banner); m.w8(k); m.raw(banner, k); broadcast(m); } }

    // ------------------------------------------------------------------ level building (pure integer randomness, so it is the same everywhere)
    u32 gs;
    int put(int kind, vec3 c, vec3 he) { Body o = Phys::makeBox(c, he, qident(), KINDS[kind].density); o.kind = kind; o.fric = KINDS[kind].fric; o.rest = KINDS[kind].rest; o.asleep = o.invM > 0; o.sleepT = 1; return ph.add(o); }
    int blockKind(int bias = 0) { int r = rndi(gs, 100) + bias; return r < 58 ? K_STONE : r < 72 ? K_RUST : r < 87 ? K_BONE : r < 95 ? K_VOLATILE : K_SOUL; }
    void effigy(float x, float y, float z) { put(K_EFFIGY, V(x, y + EFF_HE.y, z), EFF_HE); }
    void spire(float x, float z, int lv) {
        float y = 0; if (rndi(gs, 2)) put(K_SOUL, V(x, 0.2f, z), V(.2f, .2f, .2f));
        for (int L = 0; L < lv; L++) { int k = blockKind(); for (int s = -1; s <= 1; s += 2) { if (L % 2 == 0) put(k, V(x, y + .25f, z + s * .5f), V(.75f, .25f, .25f)); else put(k, V(x + s * .5f, y + .25f, z), V(.25f, .25f, .75f)); } y += .5f; }
        put(rndi(gs, 3) ? K_STONE : K_RUST, V(x, y + .1f, z), V(.75f, .1f, .75f)); effigy(x, y + .2f, z);
    }
    void ziggurat(float x, float z, int n) {
        for (int L = 0; L < n; L++) { int m = n - L; for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) { bool core = L == 0 && i == m / 2 && j == m / 2; put(core ? K_VOLATILE : blockKind(), V(x + (i - (m - 1) * .5f) * .6f, .3f + L * .6f, z + (j - (m - 1) * .5f) * .6f), V(.3f, .3f, .3f)); } }
        effigy(x, n * .6f, z);
    }
    void wall(float x, float z, int w, int h, bool alongX) {
        auto P = [&](int k, float a, float y, float ha) { if (alongX) put(k, V(x + a, y, z), V(ha, .25f, .25f)); else put(k, V(x, y, z + a), V(.25f, .25f, ha)); };
        for (int r = 0; r < h; r++) { float y = .25f + r * .5f; if (r % 2 == 0) for (int i = 0; i < w; i++) P(blockKind(), (i - (w - 1) * .5f), y, .5f); else { for (int i = 0; i < w - 1; i++) P(blockKind(), (i - (w - 2) * .5f), y, .5f); P(blockKind(), -w * .5f + .25f, y, .25f); P(blockKind(), w * .5f - .25f, y, .25f); } }
        float top = h * .5f; for (int i = 0; i < w; i += 2) { float a = (i - (w - 1) * .5f); if (alongX) effigy(x + a, top, z); else effigy(x, top, z + a); }
    }
    void gate(float x, float z, int h, bool alongX) {
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < h; i++) { int k = blockKind(); if (alongX) put(k, V(x + s * 1.2f, .3f + i * .6f, z), V(.3f, .3f, .3f)); else put(k, V(x, .3f + i * .6f, z + s * 1.2f), V(.3f, .3f, .3f)); }
        float y = h * .6f; if (alongX) put(K_RUST, V(x, y + .15f, z), V(1.6f, .15f, .35f)); else put(K_RUST, V(x, y + .15f, z), V(.35f, .15f, 1.6f));
        for (int s = -1; s <= 1; s += 2) { if (alongX) effigy(x + s * .65f, y + .3f, z); else effigy(x, y + .3f, z + s * .65f); }
        put(K_VOLATILE, V(x, y + .3f + .2f, z), V(.2f, .2f, .2f));
    }
    void crypt(float x, float z) {
        put(K_SOUL, V(x + .6f, .2f, z + .6f), V(.2f, .2f, .2f)); effigy(x - .3f, 0, z - .2f);
        for (int L = 0; L < 3; L++) { float y = .25f + L * .5f; put(blockKind(), V(x, y, z - 1.2f), V(1.4f, .25f, .2f)); put(blockKind(), V(x, y, z + 1.2f), V(1.4f, .25f, .2f)); put(blockKind(), V(x - 1.2f, y, z), V(.2f, .25f, 1.0f)); put(blockKind(), V(x + 1.2f, y, z), V(.2f, .25f, 1.0f)); }
        put(K_BONE, V(x, 1.65f, z), V(1.4f, .15f, 1.4f)); effigy(x + .5f, 1.8f, z); effigy(x - .5f, 1.8f, z);
    }
    void tombs(float x, float z, int n, bool alongX) {
        for (int i = 0; i < n; i++) { float a = (i - (n - 1) * .5f) * 1.1f; vec3 c = alongX ? V(x + a, .55f, z) : V(x, .55f, z + a); put(rndi(gs, 4) ? K_STONE : K_BONE, c, alongX ? V(.32f, .55f, .1f) : V(.1f, .55f, .32f)); vec3 e = alongX ? V(c.x, 0, z + .5f) : V(x + .5f, 0, c.z); effigy(e.x, 0, e.z); }
    }
    void structure(int t, float x, float z, int size) {
        bool ax = rndi(gs, 2) != 0;
        switch (t % 6) { case 0: spire(x, z, 4 + size * 2 + rndi(gs, 3)); break; case 1: ziggurat(x, z, 3 + tmin(size, 2)); break; case 2: wall(x, z, 3, 3 + size + rndi(gs, 2), ax); break;
            case 3: gate(x, z, 2 + size + rndi(gs, 2), ax); break; case 4: crypt(x, z); break; default: tombs(x, z, 3, ax); break; }
    }
    void buildLevel() {
        ph.clear(); gs = (u32)seed * 2654435761u + 977u; if (!gs) gs = 1; for (int i = 0; i < 4; i++) rnd32(gs);
        theme = themePick >= 0 ? themePick % NTHEME : mode == MODE_SOLO ? ((rite - 1) / 2) % NTHEME : (int)(((u32)seed >> 3) % NTHEME);
        put(K_ALTAR, V(0, -1.5f, 0), V(ALTAR, 1.5f, ALTAR));
        for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) { float h = 1.6f + rndi(gs, 5) * .45f; put(K_PILLAR, V(sx * (ALTAR - .45f), h, sz * (ALTAR - .45f)), V(.45f, h, .45f)); }
        if (mode == MODE_SOLO) {
            static const int PLAN[8][3] = { { 0, -1, -1 }, { 2, -1, -1 }, { 3, -1, -1 }, { 1, 5, -1 }, { 4, -1, -1 }, { 0, 3, -1 }, { 2, 1, 0 }, { 4, 0, 5 } };
            int r = rite - 1, size = tmin(r / 3, 2); if (r < 8) { int n = 0; for (int i = 0; i < 3; i++) if (PLAN[r][i] >= 0) n++; for (int i = 0; i < 3; i++) if (PLAN[r][i] >= 0) { float x = n == 1 ? 0 : n == 2 ? (i ? 2.2f : -2.2f) : (i - 1) * 3.4f; structure(PLAN[r][i], x, n == 3 ? (i == 1 ? -2.0f : 1.4f) : 0, size); } }
            else { int n = 2 + rndi(gs, 2); int slot[9] = { 0,1,2,3,4,5,6,7,8 }; for (int i = 0; i < 9; i++) { int j = i + rndi(gs, 9 - i); int t = slot[i]; slot[i] = slot[j]; slot[j] = t; } for (int i = 0; i < n; i++) structure(rndi(gs, 6), (slot[i] % 3 - 1) * 3.4f, (slot[i] / 3 - 1) * 3.4f, size); }
        } else {
            int n = 4 + rndi(gs, 2); int slot[9] = { 0,1,2,3,4,5,6,7,8 }; for (int i = 0; i < 9; i++) { int j = i + rndi(gs, 9 - i); int t = slot[i]; slot[i] = slot[j]; slot[j] = t; }
            for (int i = 0; i < n; i++) structure(rndi(gs, 6), (slot[i] % 3 - 1) * 3.4f, (slot[i] / 3 - 1) * 3.4f, rndi(gs, 2));
        }
        claimed.assign(ph.b.size(), 0); countLeft();
        LOG("level: mode %d rite %d seed %d, %d bodies, %d effigies", mode, rite, seed, (int)ph.b.size(), effLeft);
    }
    void countLeft() { effLeft = blocksLeft = 0; for (size_t i = 0; i < ph.b.size(); i++) { const Body& o = ph.b[i]; if (!o.alive || (i < claimed.size() && claimed[i])) continue; if (o.kind == K_EFFIGY) effLeft++; else if (isBlock(o.kind)) blocksLeft++; } }

    // ------------------------------------------------------------------ starting and stopping
    void resetPlayers() { for (int i = 0; i < MAXP; i++) { memset(&pl[i], 0, sizeof pl[i]); } }
    void givePlayer(int i, const char* name, bool bot, bool human) { Player& p = pl[i]; memset(&p, 0, sizeof p); p.used = true; p.bot = bot; p.human = human; snprintf(p.name, 16, "%s", name); refill(p); }
    void refill(Player& p) { if (mode == MODE_SOLO) { int t = tmax(3, effLeft - effLeft / 3 + 2); p.throwsLeft = t; p.ammo[A_BALL] = 99; p.ammo[A_BOMB] = 1 + rite / 4; p.ammo[A_SKULLS] = 1 + rite / 3; } else { p.throwsLeft = throwsEach; p.ammo[A_BALL] = 99; p.ammo[A_BOMB] = 2; p.ammo[A_SKULLS] = 2; } }
    void beginCommon() { active = true; phase = PH_AIM; phaseT = 0; now = 0; acc = 0; ev.clear(); bannerT = 0; turnFalls = turnPoints = 0; botReady = false; botT = 0; throwSent = false; turnTimer = 0; }
    void startSolo(int r, const char* name) { leave(); mode = MODE_SOLO; role = R_LOCAL; rite = r; seed = 1000 + r * 77; buildLevel(); resetPlayers(); givePlayer(0, name, false, true); me = 0; turn = 0; lastThrower = 0; beginCommon(); riteScore0 = 0; setBanner(0, "rite %d", rite); push(GE_BELL, V(0, 0, 0)); }
    void nextRite() { int sc = pl[0].score; rite++; seed = 1000 + rite * 77; buildLevel(); refill(pl[0]); pl[0].score = sc; riteScore0 = sc; beginCommon(); setBanner(0, "rite %d", rite); push(GE_BELL, V(0, 0, 0)); }
    void retryRite() { int sc = riteScore0; buildLevel(); refill(pl[0]); pl[0].score = sc; beginCommon(); setBanner(0, "rite %d", rite); push(GE_BELL, V(0, 0, 0)); }
    void startVersus(u32 sd, int nHumans, int bots, const char* name, bool host) {
        leave(); mode = MODE_VERSUS; role = host ? R_HOST : R_LOCAL; seed = (int)(sd % 1000000u); buildLevel(); resetPlayers(); int k = 0;
        if (host) { if (!sock.start(NET_PORT)) { say("cannot open UDP port %d (is another copy hosting?)", NET_PORT); role = R_LOCAL; return; } for (int i = 0; i < MAXP; i++) link[i].reset(); givePlayer(k++, name, false, true); }
        else for (int i = 0; i < nHumans && k < MAXP; i++) { char n[16]; if (i == 0) snprintf(n, 16, "%s", name); else snprintf(n, 16, "player %d", i + 1); givePlayer(k++, n, false, true); }
        for (int i = 0; i < bots && k < MAXP; i++) givePlayer(k++, BOT_NAMES[(sd + i) % 8], true, false);
        me = 0; turn = 0; lastThrower = 0; beginCommon(); setBanner(0, "feed the pit"); push(GE_BELL, V(0, 0, 0)); if (host) { say("hosting on UDP port %d", NET_PORT); netClock = 0; }
    }
    void rematch() { u32 s = (u32)seed * 7919u + 13; seed = (int)(s % 1000000u); buildLevel(); for (int i = 0; i < MAXP; i++) if (pl[i].used) { pl[i].score = 0; refill(pl[i]); } turn = 0; while (!pl[turn].used) turn = (turn + 1) % MAXP; beginCommon(); setBanner(0, "feed the pit"); push(GE_BELL, V(0, 0, 0)); if (role == R_HOST) sendWorldAll(); }
    void startJoin(const char* addr, const char* name) {
        leave(); if (!resolveHost(addr, hostAddr)) { say("cannot find %s", addr); return; } if (!sock.start(0)) { say("cannot open a socket"); return; }
        role = R_CLIENT; mode = MODE_VERSUS; connecting = true; connT = 0; for (int i = 0; i < MAXP; i++) link[i].reset(); link[0].used = true; link[0].addr = hostAddr; resetPlayers(); snprintf(pl[0].name, 16, "%s", name); ph.clear(); netP.clear(); netQ.clear(); known.clear(); claimed.clear(); me = -1; say("calling %s ...", addr);
    }
    void leave() {
        if (sock.open) { Msg m; m.w32(NET_MAGIC); m.w8(P_BYE); if (role == R_CLIENT) sock.send(hostAddr, m); else for (int i = 1; i < MAXP; i++) if (link[i].used) sock.send(link[i].addr, m); }
        sock.close(); active = false; connecting = false; role = R_LOCAL; for (int i = 0; i < MAXP; i++) link[i].reset();
    }

    // ------------------------------------------------------------------ throwing
    void doThrow(int who, int ammo, vec3 o, vec3 vel) {
        Player& p = pl[who]; if (ammo < 0 || ammo >= A_COUNT || p.ammo[ammo] <= 0) ammo = A_BALL; float s = len(vel); if (s > 46) vel = vel * (46 / s); if (len(o) > 45) o = norm(o) * 45;
        p.ammo[ammo]--; p.throwsLeft--; lastThrower = who; phase = PH_FLIGHT; phaseT = 0; turnFalls = turnPoints = 0; turnEffigy = false;
        auto spawn = [&](int kind, vec3 at, vec3 v, float r, float mass) { Body b = Phys::makeSphere(at, r, mass); b.kind = kind; b.v = v; b.fric = KINDS[kind].fric; b.rest = KINDS[kind].rest; b.lastHitBy = who; b.w = V(rnd(-3, 3), rnd(-3, 3), rnd(-3, 3)); int id = ph.add(b); claimed.push_back(0); if (role == R_HOST) sendBodyAll(id); return id; };
        vec3 d = norm(vel); vec3 at = o + d * 0.8f;
        if (ammo == A_BALL) spawn(K_BALL, at, vel, .34f, 12.0f);
        else if (ammo == A_BOMB) { int id = spawn(K_BOMB, at, vel, .3f, 5.0f); ph.b[id].fuse = 5; }
        else { vec3 r = norm(cross(d, V(0, 1, 0))), u = cross(r, d); for (int i = -1; i <= 1; i++) spawn(K_SKULL, at + r * (i * .35f), norm(d + r * (i * .07f) + u * (i == 0 ? .03f : -.01f)) * s, .22f, 3.0f); }
        push(GE_THROW, o, s, ammo); p.aim.aiming = false; if (role == R_HOST) sendPlayerAll(who);
    }
    static bool solveLaunch(vec3 from, vec3 to, float s, vec3& vel, bool high) {
        vec3 d = to - from; float h = d.y, D = sqrtf(d.x * d.x + d.z * d.z), g = 9.81f; if (D < .1f) return false; float s2 = s * s, disc = s2 * s2 - g * (g * D * D + 2 * h * s2); if (disc < 0) return false;
        float th = atanf((s2 + (high ? 1 : -1) * sqrtf(disc)) / (g * D)); vec3 hz = V(d.x / D, 0, d.z / D); vel = hz * (cosf(th) * s) + V(0, sinf(th) * s, 0); return true;
    }
    void botThink(float dt) {   // choose a victim, swing the aim across to it, throw
        Player& p = cur(); if (!botReady) {
            int best = -1; float bs = -1; for (size_t i = 0; i < ph.b.size(); i++) { const Body& o = ph.b[i]; if (!o.alive || !isBlock(o.kind) || claimed[i]) continue; float v = (float)KINDS[o.kind].points * (1 + o.p.y * .3f) * rnd(.5f, 1.5f); if (v > bs) { bs = v; best = (int)i; } }
            if (best < 0) { botReady = true; botVel = V(0, 10, -10); botAimFrom = V(0, 6, 14); return; }
            vec3 t = ph.b[best].p; float yaw = rnd(-PI, PI); vec3 from = V(sinf(yaw) * 14, 5.5f + rnd(0, 3), cosf(yaw) * 14); float sk = botSkill == 0 ? .09f : botSkill == 1 ? .045f : .018f; vec3 aimAt = t + V(rnd(-1, 1), rnd(-.2f, .6f), rnd(-1, 1)) * (sk * 14);
            bool ok = false; for (float s = 20; s <= 44 && !ok; s += 2) ok = solveLaunch(from + norm(aimAt - from) * .8f, aimAt, s, botVel, false); if (!ok) botVel = norm(aimAt - from) * 30;
            botAmmo = A_BALL; if (p.ammo[A_BOMB] > 0 && rndi(g_rng, 4) == 0) botAmmo = A_BOMB; else if (p.ammo[A_SKULLS] > 0 && rndi(g_rng, 5) == 0) botAmmo = A_SKULLS;
            botAimFrom = from; botAimTo = norm(botVel); botReady = true; botT = 0; p.aim.d = norm(V(-from.x, -2, -from.z)); }
        botT += dt; p.aim.aiming = true; p.aim.o = botAimFrom; p.aim.ammo = botAmmo; float k = smooth(0.2f, 1.4f, botT); p.aim.d = norm(mix(p.aim.d, botAimTo, tmin(1.0f, dt * 4 + k * .1f))); p.aim.pow = clampf((len(botVel) - 14) / 28, 0, 1) * k;
        if (botT > 1.9f) { doThrow(turn, botAmmo, botAimFrom, botVel); botReady = false; }
    }

    // ------------------------------------------------------------------ the authoritative simulation
    void claim(int i, bool slain) {
        Body& o = ph.b[i]; if (claimed[i]) return; claimed[i] = 1; int who = lastThrower; int pts = KINDS[o.kind].points; if (pl[who].used) pl[who].score += pts; turnPoints += pts; turnFalls++; if (o.kind == K_EFFIGY && !turnEffigy) { turnEffigy = true; setBanner(1, "sacrifice accepted"); }
        push(GE_SCORE, o.p, (float)pts, who, o.kind); if (slain) { o.alive = false; if (role == R_HOST) { Msg m; m.w8(EV_DEAD); m.w16(i); broadcast(m); } wakeNear(o.p, 1.6f); }
        if (role == R_HOST) sendPlayerAll(who);
    }
    void wakeNear(vec3 p, float r) { for (size_t j = 0; j < ph.b.size(); j++) if (ph.b[j].alive && len(ph.b[j].p - p) < r + 1) ph.wake((int)j); }
    void boom(vec3 p, float R, float J) { ph.explode(p, R, J, lastThrower); push(GE_BOOM, p, R); for (size_t j = 0; j < ph.b.size(); j++) { Body& o = ph.b[j]; if (o.alive && o.kind == K_VOLATILE && !claimed[j] && o.fuse <= 0 && len(o.p - p) < R * .8f) { o.fuse = 0.12f + rnd() * .1f; push(GE_FUSE, o.p); } } }
    void simStep() {
        for (size_t i = 0; i < ph.b.size(); i++) ph.b[i].hitImp = 0;
        ph.step(STEP); for (size_t i = 0; i < ph.impacts.size(); i++) { const Impact& m = ph.impacts[i]; push(GE_IMPACT, m.p, m.speed, ph.b[m.a].kind, ph.b[m.b].kind); if (role == R_HOST && outImpacts.size() < 24) outImpacts.push_back(m); }
        if (claimed.size() < ph.b.size()) claimed.resize(ph.b.size(), 0);
        for (size_t i = 0; i < ph.b.size(); i++) { Body& o = ph.b[i];
            if (o.flash > 0) o.flash -= STEP * 4;
            if (o.kind == K_VOLATILE && o.alive && !claimed[i]) { if (o.fuse <= 0 && o.hitImp > 3.5f) { o.fuse = 0.18f; push(GE_FUSE, o.p); } if (o.fuse > 0) { o.fuse -= STEP; if (o.fuse <= 0) { claim((int)i, true); boom(o.p, 3.0f, 15.0f); } } }
            if (o.kind == K_BOMB && o.alive) { o.fuse -= STEP; if (o.touched && o.fuse > 0.04f) o.fuse = 0.04f; if (o.fuse <= 0) { o.alive = false; if (role == R_HOST) { Msg m; m.w8(EV_DEAD); m.w16((int)i); broadcast(m); } boom(o.p, 3.4f, 21.0f); } }
            if (!isBlock(o.kind) || claimed[i]) continue;
            if (!o.alive || o.p.y < -2.2f) { claim((int)i, false); continue; }
            if (o.kind == K_EFFIGY && o.R.c[1].y < 0.4f) claim((int)i, true);   // knocked over: it crumbles
        }
    }
    void endTurn() {
        for (size_t i = 0; i < ph.b.size(); i++) { Body& o = ph.b[i]; if (o.alive && isShot(o.kind)) { o.alive = false; push(GE_VANISH, o.p, o.r); wakeNear(o.p, o.r + .3f); if (role == R_HOST) { Msg m; m.w8(EV_DEAD); m.w16((int)i); broadcast(m); } } }
        if (turnFalls >= 3) { int bonus = turnPoints * tmin(10, turnFalls - 2) / 10; pl[lastThrower].score += bonus; static const char* W[4] = { "carnage", "massacre", "damnation", "apocalypse" }; int w = turnFalls >= 12 ? 3 : turnFalls >= 8 ? 2 : turnFalls >= 5 ? 1 : 0; setBanner(2, "%s +%d", W[w], bonus); }
        else if (turnFalls == 0) setBanner(3, "the pit starves");
        countLeft(); if (role == R_HOST) sendPlayerAll(lastThrower);
        if (mode == MODE_SOLO) {
            if (effLeft == 0) { int b = pl[0].throwsLeft * 50; pl[0].score += b; setBanner(1, "rite complete +%d", b); phase = PH_RESULT; phaseT = 0; push(GE_BELL, V(0, 0, 0), 1); return; }
            if (pl[0].throwsLeft <= 0) { setBanner(3, "the rite failed"); phase = PH_OVER; phaseT = 0; push(GE_FAIL, V(0, 0, 0)); return; }
            phase = PH_AIM; phaseT = 0; return;
        }
        nextTurn();
    }
    void nextTurn() {
        countLeft(); int n = 0; for (int k = 1; k <= MAXP; k++) { int i = (turn + k) % MAXP; if (pl[i].used && pl[i].throwsLeft > 0) { turn = i; n = 1; break; } }
        if (!n || (effLeft == 0 && blocksLeft < 4)) { int w = -1; for (int i = 0; i < MAXP; i++) if (pl[i].used && (w < 0 || pl[i].score > pl[w].score)) w = i; phase = PH_OVER; phaseT = 0; if (w >= 0) setBanner(1, "%s is exalted", pl[w].name); push(GE_BELL, V(0, 0, 0), 1); return; }
        phase = PH_AIM; phaseT = 0; turnTimer = 0; botReady = false; push(GE_TURN, V(0, 0, 0), 0, turn);
    }

    void update(float dt, const Aim* local, bool fire) {
        now += dt; if (bannerT > 0) bannerT -= dt; if (statusT > 0) statusT -= dt; phaseT += dt;
        if (role != R_LOCAL) netUpdate(dt);
        if (!active) return;
        if (role == R_CLIENT) { clientSmooth(dt); if (local) { myAim = *local; if (myTurn() && fire && !throwSent) { Msg m; m.w8(EV_THROW); m.w8(local->ammo); m.wv(local->o); m.wv(local->d * (14 + 28 * local->pow)); link[0].push(m); throwSent = true; } } return; }
        // local or host: run the world
        if (phase == PH_AIM) {
            Player& p = cur(); turnTimer += dt;
            if (!p.used || p.throwsLeft <= 0) { if (mode == MODE_VERSUS) nextTurn(); }
            else if (p.bot || (autoplay && p.human)) botThink(dt);
            else if (local && myTurn()) { p.aim = *local; if (fire) doThrow(turn, local->ammo, local->o, local->d * (14 + 28 * local->pow)); }
            if (role == R_HOST && phase == PH_AIM && turn != me && !p.bot && turnTimer > 45) { setBanner(3, "%s hesitated", p.name); p.throwsLeft--; nextTurn(); }
        }
        acc += dt; int n = 0; while (acc >= STEP && n < 16) { simStep(); acc -= STEP; n++; } if (acc > STEP) acc = 0;
        if (phase == PH_FLIGHT && ((phaseT > 1.2f && ph.settled(0.35f)) || phaseT > 9)) endTurn();
        if (phase == PH_RESULT && phaseT > 3.5f && mode == MODE_SOLO) nextRite();
    }

    // ------------------------------------------------------------------ networking
    void broadcast(const Msg& m) { if (role != R_HOST) return; for (int i = 1; i < MAXP; i++) if (link[i].used) link[i].push(m); }
    void bodyMsg(Msg& m, int id) { const Body& o = ph.b[id]; m.w8(EV_BODY); m.w16(id); m.w8(o.kind); m.w8(o.shape | (o.alive && !(id < (int)claimed.size() && claimed[id] && o.kind == K_EFFIGY) ? 2 : 0)); m.wv(o.he); m.wv(o.p); m.wf(o.q.x); m.wf(o.q.y); m.wf(o.q.z); m.wf(o.q.w); }
    void sendBodyAll(int id) { Msg m; bodyMsg(m, id); broadcast(m); }
    void playerMsg(Msg& m, int i) { const Player& p = pl[i]; m.w8(EV_PLAYER); m.w8(i); m.w8((p.used ? 1 : 0) | (p.bot ? 2 : 0)); m.wstr(p.name); m.w32((u32)p.score); m.w8(p.throwsLeft); for (int a = 0; a < A_COUNT; a++) m.w8(p.ammo[a]); }
    void sendPlayerAll(int i) { Msg m; playerMsg(m, i); broadcast(m); }
    void sendWorld(Link& L) { Msg m; m.w8(EV_LEVEL); m.w32((u32)seed); m.w16((int)ph.b.size()); m.w8(throwsEach); m.w8(theme); L.push(m); for (size_t i = 0; i < ph.b.size(); i++) { Msg b; bodyMsg(b, (int)i); L.push(b); } for (int i = 0; i < MAXP; i++) { Msg p; playerMsg(p, i); L.push(p); } }
    void sendWorldAll() { for (int i = 1; i < MAXP; i++) if (link[i].used) sendWorld(link[i]); }
    static void wq(Msg& m, float v, float s) { m.w16((int)(i16)clampf(v * s, -32767, 32767)); }

    void hostRecv() {
        sockaddr_in from; Msg m; while (sock.recv(from, m)) { if (m.r32() != NET_MAGIC) continue; int t = m.r8(); int li = -1; for (int i = 1; i < MAXP; i++) if (link[i].used && sameAddr(link[i].addr, from)) li = i;
            if (t == P_HELLO) { int ver = m.r8(); char nm[16]; m.rstr(nm); if (m.bad) continue; if (ver != NET_VERSION) { Msg r; r.w32(NET_MAGIC); r.w8(P_REFUSE); r.w8(1); sock.send(from, r); continue; }
                if (li < 0) { for (int i = 1; i < MAXP; i++) if (!pl[i].used) { li = i; break; } if (li < 0) for (int i = 1; i < MAXP; i++) if (pl[i].bot) { li = i; break; }
                    if (li < 0) { Msg r; r.w32(NET_MAGIC); r.w8(P_REFUSE); r.w8(2); sock.send(from, r); continue; }
                    bool wasTurn = li == turn; link[li].reset(); link[li].used = true; link[li].addr = from; link[li].lastRecv = netClock; int least = 99; for (int i = 0; i < MAXP; i++) if (pl[i].used && i != li) least = tmin(least, pl[i].throwsLeft); givePlayer(li, nm[0] ? nm : "stranger", false, false); pl[li].remote = true; if (least < 99) pl[li].throwsLeft = least;
                    cursor[li] = 0; Msg y; y.w8(EV_YOU); y.w8(li); link[li].push(y); sendWorld(link[li]); sendPlayerAll(li); setBanner(0, "%s joins the rite", pl[li].name); if (wasTurn && phase == PH_AIM) { botReady = false; turnTimer = 0; } }
                Msg r; r.w32(NET_MAGIC); r.w8(P_WELCOME); r.w8(li); sock.send(from, r); continue; }
            if (li < 0) continue; Link& L = link[li]; L.lastRecv = netClock;
            if (t == P_BYE) { dropClient(li, "left"); continue; }
            if (t != P_DATA) continue; u32 ack = m.r32(); if (m.bad) continue; L.ack(ack);
            L.readEvents(m, [&](Msg& e) { int et = e.r8(); if (et == EV_THROW) { int a = e.r8(); vec3 o = e.rv(), v = e.rv(); if (!e.bad && turn == li && phase == PH_AIM && pl[li].throwsLeft > 0) doThrow(li, a, o, v); } });
            if (m.bad) continue; Aim a; a.aiming = m.r8() != 0; a.o = m.rv(); a.d = m.rv(); a.pow = clampf(m.rf(), 0, 1); a.ammo = m.r8() % A_COUNT; if (!m.bad && turn == li && phase == PH_AIM) { a.d = norm(a.d); pl[li].aim = a; }
        }
    }
    void dropClient(int li, const char* why) { setBanner(3, "%s %s", pl[li].name, why); link[li].reset(); pl[li].used = false; sendPlayerAll(li); if (turn == li && phase == PH_AIM) nextTurn(); }
    void hostSend() {
        for (int li = 1; li < MAXP; li++) { Link& L = link[li]; if (!L.used) continue; Msg m; m.w32(NET_MAGIC); m.w8(P_DATA); m.w32(L.lastIn); L.writeEvents(m, 760);
            m.w8(turn); m.w8(phase); m.wf(phaseT); m.w8(me); const Aim& a = pl[turn].aim; m.w8(a.aiming && phase == PH_AIM); m.wv(a.o); m.wv(a.d); m.wf(a.pow); m.w8(a.ammo);
            int ni = tmin((int)outImpacts.size(), 10); m.w8(ni); for (int i = 0; i < ni; i++) { const Impact& im = outImpacts[i]; wq(m, im.p.x, 64); wq(m, im.p.y, 64); wq(m, im.p.z, 64); m.w8((int)clampf(im.speed * 8, 0, 255)); m.w8(ph.b[im.a].kind); m.w8(ph.b[im.b].kind); }
            int at = m.n; m.w8(0); int cnt = 0, N = (int)ph.b.size();
            // moving bodies first (round robin), then a few resting ones so nothing drifts
            for (int pass = 0; pass < 2; pass++) { int quota = pass == 0 ? 999 : 8; for (int k = 0; k < N && quota > 0 && m.n + 17 < 1300; k++) { int i = (int)((cursor[li] + k) % N); const Body& o = ph.b[i]; if (!o.alive || o.invM == 0) continue; bool mv = !o.asleep; if ((pass == 0) != mv) continue;
                    m.w16(i); m.w8(o.asleep ? 1 : 0); wq(m, o.p.x, 256); wq(m, o.p.y, 256); wq(m, o.p.z, 256); wq(m, o.q.x, 32767); wq(m, o.q.y, 32767); wq(m, o.q.z, 32767); wq(m, o.q.w, 32767); cnt++; quota--; if (pass == 1) cursor[li] = (u32)(i + 1); } }
            m.d[at] = (u8)cnt; sock.send(L.addr, m);
            if (netClock - L.lastRecv > 10) dropClient(li, "lost the thread"); }
        outImpacts.clear();
    }
    void clientRecv() {
        sockaddr_in from; Msg m; while (sock.recv(from, m)) { if (!sameAddr(from, hostAddr) || m.r32() != NET_MAGIC) continue; int t = m.r8(); link[0].lastRecv = netClock;
            if (t == P_WELCOME) { int s = m.r8(); if (!m.bad && s < MAXP) { if (connecting) LOG("welcomed as player %d", s); connecting = false; me = s; } continue; }
            if (t == P_REFUSE) { int why = m.r8(); say(why == 1 ? "the host runs a different version" : "the rite is full"); leave(); return; }
            if (t == P_BYE) { say("the host ended the rite"); leave(); return; }
            if (t != P_DATA) continue; u32 ack = m.r32(); if (m.bad) continue; link[0].ack(ack);
            link[0].readEvents(m, [&](Msg& e) { clientEvent(e); }); if (m.bad) continue;
            int tu = m.r8(), phz = m.r8(); float pt = m.rf(); m.r8(); Aim a; a.aiming = m.r8() != 0; a.o = m.rv(); a.d = m.rv(); a.pow = m.rf(); a.ammo = m.r8() % A_COUNT; if (m.bad) continue;
            if (tu < MAXP) { if (tu != turn || phz != phase) throwSent = false; turn = tu; phase = phz; phaseT = pt; if (turn != me) pl[turn].aim = a; }
            int ni = m.r8(); for (int i = 0; i < ni && !m.bad; i++) { vec3 p; p.x = m.rs16() / 64.0f; p.y = m.rs16() / 64.0f; p.z = m.rs16() / 64.0f; float s = m.r8() / 8.0f; int ka = m.r8(), kb = m.r8(); if (!m.bad) { GEvent g = { GE_IMPACT, p, s, ka % K_COUNT, kb % K_COUNT }; ev.push_back(g); } }
            int nb = m.r8(); for (int i = 0; i < nb && !m.bad; i++) { int id = m.r16(); int fl = m.r8(); vec3 p; p.x = m.rs16() / 256.0f; p.y = m.rs16() / 256.0f; p.z = m.rs16() / 256.0f; quat q; q.x = m.rs16() / 32767.0f; q.y = m.rs16() / 32767.0f; q.z = m.rs16() / 32767.0f; q.w = m.rs16() / 32767.0f;
                if (m.bad || id >= (int)ph.b.size() || !known[id]) continue; netP[id] = p; netQ[id] = qnorm(q); ph.b[id].asleep = (fl & 1) != 0; }
        }
    }
    void clientEvent(Msg& e) {
        int t = e.r8();
        if (t == EV_YOU) { int s = e.r8(); if (s < MAXP) me = s; }
        else if (t == EV_LEVEL) { seed = (int)e.r32(); int n = e.r16(); throwsEach = e.r8(); int th = e.r8(); if (e.bad || n > 4000) return; theme = th % NTHEME; ph.clear(); ph.b.resize(n); netP.assign(n, V(0, 0, 0)); netQ.assign(n, qident()); known.assign(n, 0); claimed.assign(n, 0); for (int i = 0; i < n; i++) { memset(&ph.b[i], 0, sizeof(Body)); ph.b[i].q = qident(); ph.b[i].R = qmat(ph.b[i].q); }
            active = true; phase = PH_AIM; bannerT = 0; throwSent = false; LOG("client: level seed %d with %d bodies", seed, n); }
        else if (t == EV_BODY) { int id = e.r16(), kind = e.r8(), fl = e.r8(); vec3 he = e.rv(), p = e.rv(); quat q; q.x = e.rf(); q.y = e.rf(); q.z = e.rf(); q.w = e.rf(); if (e.bad || kind >= K_COUNT || id >= 4000) return;
            if (id >= (int)ph.b.size()) { ph.b.resize(id + 1); netP.resize(id + 1); netQ.resize(id + 1); known.resize(id + 1, 0); claimed.resize(id + 1, 0); }
            Body o; if ((fl & 1) == SH_SPHERE) o = Phys::makeSphere(p, tmax(he.x, .01f), 1); else o = Phys::makeBox(p, V(tmax(he.x, .01f), tmax(he.y, .01f), tmax(he.z, .01f)), qnorm(q), KINDS[kind].density); o.q = qnorm(q); o.R = qmat(o.q); o.kind = kind; o.alive = (fl & 2) != 0; o.asleep = true; ph.b[id] = o; netP[id] = p; netQ[id] = o.q; known[id] = 1; }
        else if (t == EV_PLAYER) { int i = e.r8(), fl = e.r8(); char nm[16]; e.rstr(nm); int sc = (int)e.r32(), th = e.r8(); int am[A_COUNT]; for (int a = 0; a < A_COUNT; a++) am[a] = e.r8(); if (e.bad || i >= MAXP) return; Player& p = pl[i]; p.used = fl & 1; p.bot = (fl & 2) != 0; p.human = !p.bot; snprintf(p.name, 16, "%s", nm); p.score = sc; p.throwsLeft = th; for (int a = 0; a < A_COUNT; a++) p.ammo[a] = am[a]; }
        else if (t == EV_DEAD) { int id = e.r16(); if (!e.bad && id < (int)ph.b.size()) ph.b[id].alive = false; }
        else if (t == EV_FX) { GEvent g; g.type = e.r8(); g.p = e.rv(); g.a = e.rf(); g.b = e.r8(); g.c = e.r8(); if (!e.bad) { ev.push_back(g); if (g.type == GE_TURN) throwSent = false; } }
        else if (t == EV_BANNER) { int c = e.r8(), k = e.r8(); if (k > 46) return; char b[48]; e.get(b, k); b[k] = 0; if (!e.bad) { memcpy(banner, b, k + 1); bannerCol = c; bannerT = 3.2f; } }
    }
    void clientSmooth(float dt) {
        float k = 1 - expf(-dt * 18); for (size_t i = 0; i < ph.b.size() && i < netP.size(); i++) { if (!known[i]) continue; Body& o = ph.b[i]; if (o.invM == 0) continue; if (len(netP[i] - o.p) > 3) { o.p = netP[i]; o.q = netQ[i]; } else { o.p = mix(o.p, netP[i], k); o.q = qslerp(o.q, netQ[i], k); } o.R = qmat(o.q); }
    }
    void netUpdate(float dt) {
        netClock += dt; sendT += dt; bool tick = sendT >= 1 / 30.0f; if (tick) sendT = 0;
        if (role == R_HOST) { hostRecv(); if (tick) hostSend(); return; }
        clientRecv(); if (role != R_CLIENT) return;
        if (connecting) { connT += dt; if (tick) { Msg m; m.w32(NET_MAGIC); m.w8(P_HELLO); m.w8(NET_VERSION); m.wstr(pl[0].name); sock.send(hostAddr, m); } if (connT > 12) { say("nobody answered (is UDP port %d open on the host?)", NET_PORT); leave(); } return; }
        if (tick) { Msg m; m.w32(NET_MAGIC); m.w8(P_DATA); m.w32(link[0].lastIn); link[0].writeEvents(m, 1200); m.w8(myAim.aiming && myTurn()); m.wv(myAim.o); m.wv(myAim.d); m.wf(myAim.pow); m.w8(myAim.ammo); sock.send(hostAddr, m); }
        if (netClock - link[0].lastRecv > 10) { say("lost the host"); leave(); }
    }
};
