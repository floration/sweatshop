// game.h - rules, movement, ballistics, bots, and multiplayer. Knows nothing about Vulkan or windows on screen.
#pragma once
#include "net.h"
#include "audio.h"
#include "world.h"

enum { W_RIFLE, W_PISTOL };
struct WeaponDef { const char* name; float v0, drag, interval; int mag; float reload, hip, kick; };
static const WeaponDef WPN[2] = {
    { "VIGIL RIFLE",   430, 0.00090f, 1.15f, 5,  2.9f, 0.030f, 0.050f },   // bolt action, thermal scope, zeroed at 100 m
    { "TALLOW PISTOL", 300, 0.00150f, 0.17f, 12, 1.5f, 0.011f, 0.022f },
};
static const float GRAV = 9.81f, RESPAWN = 3.0f, ROUND_PAUSE = 9.0f; static const int TABLE_N = 80; static const float TABLE_STEP = 5;

struct Ballistics {   // how far below the bore line the bullet is, and when, every 5 m
    float drop[2][TABLE_N], time[2][TABLE_N], zero;
    static void step(vec3& p, vec3& v, float k, float dt) { float s = len(v); vec3 a = v * (-k * s) + V(0, -GRAV, 0); p += v * dt + a * (0.5f * dt * dt); v += a * dt; }
    void build() {
        for (int w = 0; w < 2; w++) { vec3 p = V(0, 0, 0), v = V(0, 0, -WPN[w].v0); float t = 0; drop[w][0] = time[w][0] = 0; for (int i = 1; i < TABLE_N; i++) { while (-p.z < i * TABLE_STEP) { step(p, v, WPN[w].drag, 0.0005f); t += 0.0005f; } drop[w][i] = atan2f(-p.y, -p.z); time[w][i] = t; } }
        zero = dropAt(W_RIFLE, 100);
    }
    static float look(const float* a, float d) { float x = clampf(d / TABLE_STEP, 0, TABLE_N - 1.001f); int i = (int)x; return lerpf(a[i], a[i + 1], x - i); }
    float dropAt(int w, float d) const { return look(drop[w], d); } float timeAt(int w, float d) const { return look(time[w], d); }
};

struct Cmd { float fwd, side; bool sprint, jump, fire, scope, reload; int stance, weapon; float yaw, pitch; };

struct Brain { int mode; float modeT; vec3 goal; int target; float see[MAXP], onT, lostT, offY, offP, scanYaw, scanDir, scanW, react, senseT, strafe, strafeT, stuckT; vec3 last, lastSeen; int wantStance; bool sprint; float cool; };
enum { B_ROAM, B_SCAN, B_FIGHT, B_HUNT };

struct Snap { double t; vec3 pos; float yaw, pitch; };

struct Player {
    bool used, bot, alive, remote; char name[16]; vec3 pos, vel; float yaw, pitch, stanceF; int stance, weapon; bool scoped, aiming, grounded;   // scoped: rifle glass; aiming: pistol sights
   
    int ammo[2]; float nextFire, reloadT, switchT, heat; int kills, deaths; float respawnT, phase, stepAcc, kickAnim, boltT; float swayT, breath; bool holding;
    float deadT; vec3 deathDir; float bornT; Brain b; Snap snaps[12]; int snapN; double clock; bool clockOk; bool fireLatch;
};

struct Bullet { vec3 pos, vel; int owner, weapon; float age, dist; bool live, auth, heard; vec3 visOff; float deadAge; int np; struct { vec3 p; float t; } path[72]; };
struct Part { vec3 p, v; float age, life, size, grow, grav; vec3 col; float a, add, heat; };
struct Flash { vec3 p; float age, size; };
struct Corpse { Player pl; float age; };
struct Feed { char a[16], b[16]; int weapon; float dist, age; bool mine; };

enum EvType { E_NAME = 1, E_LEAVE, E_FIRE, E_HIT, E_KILL, E_SPAWN, E_RESET };
enum Role { R_SOLO, R_HOST, R_CLIENT };

static const char* BOT_NAMES[] = { "ash", "sleet", "mourn", "rust", "vesper", "pale", "cinder", "lull", "wane", "gloam", "silt", "tarn", "dirge", "ember", "fallow" };

static inline float eyeHeight(float s) { return s < 1 ? lerpf(1.64f, 1.10f, s) : lerpf(1.10f, 0.36f, s - 1); }

struct Game {
    World world; Ballistics bal; Audio* au; Player pl[MAXP]; int me; Role role; float now; bool active, autoplay; int nbots, skill, scoreLimit; int phase, winner; float phaseT;
    std::vector<Bullet> bullets; std::vector<Part> parts; std::vector<Flash> flashes; std::vector<Corpse> corpses; std::vector<Feed> feed;
    int killer; float killedDist; float recoil, shake, hitMark; char status[96]; float statusT; float lastKillDist;
    Socket sock; Link link[MAXP]; double netClock, netNext, helloNext; bool connecting, lost; bool worldDirty; u32 statShots, statHits; u32 rngSpawn; char myName[16]; float joinT;

    Game() { memset(pl, 0, sizeof pl); me = 0; role = R_SOLO; now = 0; active = autoplay = false; nbots = 7; skill = 1; scoreLimit = 25; phase = winner = 0; phaseT = 0; recoil = shake = hitMark = 0; status[0] = 0; statusT = 0; netClock = netNext = helloNext = 0; connecting = lost = worldDirty = false; statShots = statHits = 0; au = 0; killer = -1; killedDist = lastKillDist = 0; joinT = 0; strcpy(myName, "player"); for (int i = 0; i < MAXP; i++) link[i].reset(); }
    Player& my() { return pl[me]; }
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(status, sizeof status, f, a); va_end(a); statusT = 4; LOG("status: %s", status); }
    vec3 eye(const Player& p) const { return p.pos + V(0, eyeHeight(p.stanceF), 0); }
    vec3 earRight() const { return V(cosf(pl[me].yaw), 0, sinf(pl[me].yaw)); }
    void sound(int id, vec3 at, float gain, float ref, float rate = 1) { if (au) au->at(id, delta(at, eye(pl[me])), earRight(), gain, ref, rate); }

    // ---------------------------------------------------------------- session
    void setWorld(u32 seed) { world.generate(seed); worldDirty = true; }
    void clearMatch() { bullets.clear(); parts.clear(); flashes.clear(); corpses.clear(); feed.clear(); phase = 0; winner = -1; phaseT = 0; killer = -1; }
    void initPlayer(int i, const char* name, bool bot, bool remote) { Player& p = pl[i]; memset((void*)&p, 0, sizeof p); p.used = true; p.bot = bot; p.remote = remote; snprintf(p.name, sizeof p.name, "%s", name); p.b.target = -1; p.respawnT = 0.1f + i * 0.05f; p.breath = 1; }
    void addBots(int n) { u32 r = world.seed * 31 + 7; int s = rnd32(r) % 15; for (int i = 0, k = 0; i < MAXP && k < n; i++) if (!pl[i].used) { initPlayer(i, BOT_NAMES[(s + k) % 15], true, false); k++; } }
    void startLocal(bool host, u32 seed) {
        leave(); role = host ? R_HOST : R_SOLO; clearMatch(); setWorld(seed); memset((void*)pl, 0, sizeof pl); me = 0; initPlayer(0, myName, false, false); addBots(tmin(nbots, MAXP - 1));
        if (host) { if (!sock.start(NET_PORT)) { say("could not open UDP port %d - playing offline", NET_PORT); role = R_SOLO; } else say("hosting on UDP port %d", NET_PORT); } active = true; lost = false;
    }
    bool startJoin(const char* where) {
        leave(); sockaddr_in a; if (!resolveHost(where, a)) { say("cannot find \"%s\"", where); return false; } if (!sock.start(0)) { say("could not open a network socket"); return false; }
        role = R_CLIENT; link[0].reset(); link[0].addr = a; link[0].used = true; connecting = true; lost = false; helloNext = 0; joinT = 0; say("calling %s ...", where); return true;
    }
    void leave() { if (sock.open) { Msg m; m.w32(NET_MAGIC); m.w8(P_BYE); for (int i = 0; i < MAXP; i++) if (link[i].used) for (int k = 0; k < 3; k++) sock.send(link[i].addr, m); } sock.close(); for (int i = 0; i < MAXP; i++) link[i].reset(); active = connecting = false; role = R_SOLO; }

    // ---------------------------------------------------------------- spawning and dying
    vec3 pickSpawn(int self) {
        vec3 best = V(0, 0, 0); float bs = -1; for (int k = 0; k < 40; k++) { float x = rnd() * WORLD, z = rnd() * WORLD; if (world.normal(x, z).y < 0.88f) continue; vec3 p = V(x, world.height(x, z), z), q = p; world.collide(q, 0.6f); if (len(delta(q, p)) > 0.01f) continue;
            float md = 105; for (int i = 0; i < MAXP; i++) if (i != self && pl[i].used && pl[i].alive) md = tmin(md, len(delta(pl[i].pos, p))); md += rnd(0, 30); if (md > bs) { bs = md; best = p; } } if (bs < 0) best = V(8, world.height(8, 8), 8); return best;
    }
    void doSpawn(int i, vec3 pos, float yaw) { Player& p = pl[i]; p.alive = true; p.pos = canon(pos); p.vel = V(0, 0, 0); p.yaw = yaw; p.pitch = 0; p.stance = 0; p.stanceF = 0; p.weapon = W_RIFLE; p.scoped = p.aiming = false; for (int w = 0; w < 2; w++) p.ammo[w] = WPN[w].mag; p.reloadT = p.switchT = p.heat = p.kickAnim = p.boltT = 0; p.nextFire = now + 0.4f; p.bornT = now; p.snapN = 0; p.breath = 1; p.grounded = true; memset(&p.b, 0, sizeof p.b); p.b.target = -1; p.b.goal = p.pos; p.fireLatch = true; if (i == me && au) { au->ui(S_SPAWN, 0.5f); recoil = 0; } }
    void spawnOwned(int i) { vec3 p = pickSpawn(i); float y = rnd(-PI, PI); doSpawn(i, p, y); Msg m; m.w8(E_SPAWN); m.w8(i); m.wv(p); m.wf(y); emitEvent(m, -1); }
    bool mine(int i) const { return i == me || (pl[i].bot && role != R_CLIENT); }

    void applyKill(int v, int k, int weapon, vec3 dir, float dist) {
        if (v < 0 || v >= MAXP || !pl[v].used || !pl[v].alive) return; Player& p = pl[v]; p.alive = false; p.scoped = p.aiming = false; p.respawnT = RESPAWN; p.deathDir = norm(V(dir.x, 0, dir.z)); p.deadT = 0; p.deaths++;
        if (k >= 0 && k < MAXP && pl[k].used) { if (k != v) pl[k].kills++; }
        Corpse c; c.pl = p; c.age = 0; if (corpses.size() >= 24) corpses.erase(corpses.begin()); corpses.push_back(c);
        vec3 at = p.pos + V(0, eyeHeight(p.stanceF) * 0.8f, 0); for (int i = 0; i < 26; i++) { Part q = {}; q.p = at + V(rnd(-.12f, .12f), rnd(-.15f, .15f), rnd(-.12f, .12f)); q.v = dir * rnd(0.5f, 5) + V(rnd(-1.3f, 1.3f), rnd(-.4f, 2.2f), rnd(-1.3f, 1.3f)); q.life = rnd(.5f, 1.1f); q.size = rnd(.025f, .07f); q.grow = 0.15f; q.grav = 7; q.col = V(.11f, .025f, .02f); q.a = .9f; q.heat = .85f; parts.push_back(q); }
        sound(S_FLESH, at, 1.0f, 10); Feed f = {}; snprintf(f.a, 16, "%s", k >= 0 && k < MAXP ? pl[k].name : "?"); snprintf(f.b, 16, "%s", p.name); f.weapon = weapon; f.dist = dist; f.mine = (k == me || v == me); if (feed.size() > 5) feed.erase(feed.begin()); feed.push_back(f);
        if (k == me && v != me) { hitMark = 1; lastKillDist = dist; statHits++; if (au) au->ui(S_KILL, 0.35f); } if (v == me) { killer = k; killedDist = dist; if (au) au->ui(S_DEATH, 0.7f); }
        LOG("kill: %s -> %s, %s, %.0f m", f.a, f.b, WPN[weapon & 1].name, dist);
        if (role != R_CLIENT && k >= 0 && k < MAXP && pl[k].kills >= scoreLimit && phase == 0) { phase = 1; winner = k; phaseT = ROUND_PAUSE; LOG("round won by %s", pl[k].name); }
    }
    void hostKill(int v, int k, int weapon, vec3 dir, float dist) { if (!pl[v].used || !pl[v].alive || phase) return; applyKill(v, k, weapon, dir, dist); Msg m; m.w8(E_KILL); m.w8(v); m.w8(k); m.w8(weapon); m.wv(dir); m.wf(dist); emitEvent(m, -1); }
    void resetRound() { clearMatch(); for (int i = 0; i < MAXP; i++) if (pl[i].used) { pl[i].kills = pl[i].deaths = 0; pl[i].alive = false; pl[i].respawnT = 0.3f + rnd() * 0.5f; } }

    // ---------------------------------------------------------------- shooting
    void muzzleOf(const Player& p, int idx, vec3& m, vec3& dir) const { dir = dirFrom(p.yaw, p.pitch); vec3 r = V(cosf(p.yaw), 0, sinf(p.yaw)), u = cross(r, dir); bool mid = p.scoped || p.aiming; m = eye(p) + r * (mid ? 0.0f : 0.14f) - u * (mid ? (p.weapon == W_RIFLE ? 0.09f : 0.03f) : 0.13f) + dir * (p.weapon == W_RIFLE ? 1.0f : 0.6f); (void)idx; }
    void spawnBullet(int owner, int weapon, vec3 from, vec3 dir, bool auth) {
        Player& p = pl[owner]; Bullet b; memset((void*)&b, 0, sizeof b); b.pos = from; b.vel = dir * WPN[weapon].v0; b.owner = owner; b.weapon = weapon; b.live = true; b.auth = auth; b.heard = owner == me; vec3 mz, md; muzzleOf(p, owner, mz, md); b.visOff = delta(mz, from); b.path[0].p = from + b.visOff; b.path[0].t = 0; b.np = 1; if (bullets.size() < 400) bullets.push_back(b);
        p.heat = tmin(1.0f, p.heat + (weapon == W_RIFLE ? 0.34f : 0.12f)); p.kickAnim = 1; if (weapon == W_RIFLE) p.boltT = 0.95f; Flash f = { from + b.visOff, 0, weapon == W_RIFLE ? 1.0f : 0.6f }; flashes.push_back(f);
        for (int i = 0; i < 7; i++) { Part q = {}; q.p = from + b.visOff; q.v = dir * rnd(1, 5) + V(rnd(-.5f, .5f), rnd(0, .6f), rnd(-.5f, .5f)); q.life = rnd(.5f, 1.3f); q.size = .06f; q.grow = .5f; q.grav = -.25f; q.col = V(.46f, .46f, .44f); q.a = .16f; q.heat = .3f; parts.push_back(q); }
        if (owner == me) { if (au) { au->ui(weapon == W_RIFLE ? S_RIFLE : S_PISTOL, weapon == W_RIFLE ? 0.95f : 0.65f, rnd(.97f, 1.03f)); if (weapon == W_RIFLE) au->add(S_BOLT, .22f, .3f, .8f, 1, 0.38f); } } else sound(weapon == W_RIFLE ? S_RIFLE : S_PISTOL, from, weapon == W_RIFLE ? 1.4f : 0.9f, weapon == W_RIFLE ? 70.0f : 40.0f, rnd(.95f, 1.05f));
        if (role != R_CLIENT) for (int i = 0; i < MAXP; i++) if (i != owner && pl[i].used && pl[i].alive && (pl[i].bot || (i == me && autoplay))) botHear(i, owner, from, weapon);
    }
    bool tryFire(int i, float sway) {
        Player& p = pl[i]; if (!p.alive || now < p.nextFire || p.reloadT > 0 || p.switchT > 0 || phase) return false; int w = p.weapon; if (p.ammo[w] <= 0) { if (i == me && au) au->ui(S_DRY, 0.4f); p.nextFire = now + 0.25f; startReload(i); return false; }
        p.ammo[w]--; p.nextFire = now + WPN[w].interval; float sp = p.scoped && w == W_RIFLE ? 0.00015f : WPN[w].hip * (p.stanceF > 0.8f ? 0.6f : 1.0f) + len(V(p.vel.x, 0, p.vel.z)) * 0.0035f; if (p.aiming) sp *= 0.3f; if (!p.grounded) sp += 0.03f;
        float yaw = p.yaw + rndGauss() * sp * 0.6f, pit = p.pitch + rndGauss() * sp * 0.6f + (w == W_RIFLE ? bal.zero : 0); (void)sway; vec3 d = dirFrom(yaw, pit), e = eye(p); spawnBullet(i, w, e, d, true); if (i == me) statShots++;
        Msg m; m.w8(E_FIRE); m.w8(i); m.w8(w); m.wv(e); m.wv(d); emitEvent(m, -1); return true;
    }
    void startReload(int i) { Player& p = pl[i]; int w = p.weapon; if (p.reloadT > 0 || p.switchT > 0 || p.ammo[w] >= WPN[w].mag) return; p.reloadT = WPN[w].reload; p.scoped = false; if (i == me && au) { au->ui(S_MAGOUT, 0.35f); au->add(S_MAGIN, .3f, .3f, .9f, 1, WPN[w].reload * 0.62f); if (w == W_RIFLE) au->add(S_BOLT, .22f, .28f, .8f, 1, WPN[w].reload * 0.76f); } else sound(S_MAGOUT, p.pos, .3f, 4); }

    // Body as a capsule plus a head. Prone bodies lie along the ground behind the eyes.
    void hull(const Player& p, vec3& a, vec3& b, float& r, vec3& head, float& hr) const {
        float s = p.stanceF; vec3 f = dirFrom(p.yaw, 0); head = eye(p) + V(0, 0.04f, 0); hr = 0.155f; r = 0.25f;
        if (s <= 1) { a = p.pos + V(0, 0.26f, 0); b = p.pos + V(0, lerpf(1.34f, 0.82f, s), 0); }
        else { float t = s - 1; vec3 tail = p.pos - f * 1.35f; tail.y = world.height(tail.x, tail.z) + 0.2f; a = mix(p.pos + V(0, 0.26f, 0), tail, t); b = mix(p.pos + V(0, 0.82f, 0), p.pos - f * 0.2f + V(0, 0.24f, 0), t); r = lerpf(0.25f, 0.22f, t); }
    }
    static float segSeg(vec3 p, vec3 d, vec3 a, vec3 b, float& t) {   // closest distance between p..p+d and a..b, t along the first
        vec3 e = b - a, w = p - a; float A = dot(d, d), E = dot(e, e), F = dot(e, w), C = dot(d, w), B = dot(d, e), den = A * E - B * B, s; t = den > 1e-9f ? clampf((B * F - C * E) / den, 0, 1) : 0; s = E > 1e-9f ? (B * t + F) / E : 0; if (s < 0) { s = 0; t = A > 1e-9f ? clampf(-C / A, 0, 1) : 0; } else if (s > 1) { s = 1; t = A > 1e-9f ? clampf((B - C) / A, 0, 1) : 0; } return len(p + d * t - (a + e * s));
    }
    int hitPlayer(vec3 p, vec3 d, int skip, float& bestT) const {
        int who = -1; for (int i = 0; i < MAXP; i++) { const Player& q = pl[i]; if (i == skip || !q.used || !q.alive) continue; vec3 rel = delta(q.pos, p); if (dot(rel, rel) > 400) continue; vec3 a, b, h; float r, hr; hull(q, a, b, r, h, hr); vec3 sh = p + rel - q.pos; a += sh; b += sh; h += sh; float t;
            if (segSeg(p, d, a, b, t) < r && t < bestT) { bestT = t; who = i; } if (segSeg(p, d, h, h + V(0, 0.001f, 0), t) < hr && t < bestT) { bestT = t; who = i; } } return who;
    }
    void impact(vec3 p, vec3 dir, bool ground) {
        vec3 n = ground ? world.normal(p.x, p.z) : -dir; for (int i = 0; i < 14; i++) { Part q = {}; q.p = p + n * 0.05f; q.v = n * rnd(1, 5) + V(rnd(-1.5f, 1.5f), rnd(0, 2), rnd(-1.5f, 1.5f)); q.life = rnd(.35f, 1.0f); q.size = rnd(.03f, .09f); q.grow = .45f; q.grav = 6; q.col = ground ? V(.12f, .11f, .095f) : V(.28f, .28f, .27f); q.a = .7f; q.heat = .2f; parts.push_back(q); }
        for (int i = 0; i < 5; i++) { Part q = {}; q.p = p + n * 0.05f; q.v = n * rnd(2, 7) + V(rnd(-3, 3), rnd(0, 3), rnd(-3, 3)); q.life = rnd(.1f, .4f); q.size = .018f; q.grav = 9; q.col = V(1, .62f, .25f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); } sound(ground ? S_THUD : S_STONE, p, .6f, 8, rnd(.85f, 1.15f));
    }
    void stepBullets(float dt) {
        for (size_t i = 0; i < bullets.size();) {
            Bullet& b = bullets[i]; if (!b.live) { b.deadAge += dt; if (b.deadAge > 1.4f) { bullets[i] = bullets.back(); bullets.pop_back(); continue; } i++; continue; }
            float left = dt; while (left > 1e-6f && b.live) {
                float h = tmin(left, 1.0f / 240); left -= h; vec3 p0 = b.pos; Ballistics::step(b.pos, b.vel, WPN[b.weapon].drag, h); b.age += h; vec3 d = b.pos - p0; float L = len(d), t = world.trace(p0, d, false, 0), bt = tmin(t, 1.0f); bool ground = false; if (t <= 1) world.trace(p0, d, false, &ground);
                int v = hitPlayer(p0, d, b.owner, bt); vec3 dir = d * (1 / tmax(L, 1e-6f));
                if (!b.heard && pl[me].alive) { float ct; vec3 e = p0 + delta(eye(pl[me]), p0); float cd = segSeg(p0, d, e, e + V(0, .001f, 0), ct); if (cd < 9 && ct > 0 && ct < 1) { b.heard = true; vec3 at = p0 + d * ct; if (len(b.vel) > 343) sound(S_CRACK, at, 1.5f, 6, rnd(.9f, 1.1f)); else sound(S_WHIZ, at, 1.0f, 4, rnd(.9f, 1.1f)); if (cd < 2.5f) shake = tmax(shake, .5f); } }
                if (v >= 0 || t <= 1) { float ft = v >= 0 ? bt : t; b.pos = p0 + d * ft; b.dist += L * ft; b.live = false; if (v >= 0) { if (b.auth) { if (role == R_CLIENT) { Msg m; m.w8(E_HIT); m.w8(v); m.w8(b.weapon); m.wv(dir); m.wf(b.dist); emitEvent(m, -1); } else hostKill(v, b.owner, b.weapon, dir, b.dist); } } else impact(b.pos, dir, ground); }
                else b.dist += L;
                if (b.dist > 450 || b.pos.y < -80) b.live = false;
            }
            vec3 vis = b.pos + b.visOff * tmax(0.0f, 1 - b.dist / 30); if (b.np < 72 && (len(vis - b.path[b.np - 1].p) > 7 || !b.live)) { b.path[b.np].p = vis; b.path[b.np].t = b.age; b.np++; } i++;
        }
    }

    // ---------------------------------------------------------------- movement
    void move(int i, const Cmd& c, float dt) {
        Player& p = pl[i]; p.yaw = wrapAngle(c.yaw); p.pitch = clampf(c.pitch, -1.5f, 1.5f); p.stance = c.stance; p.stanceF = approach(p.stanceF, (float)c.stance, dt * (c.stance == 2 || p.stanceF > 1 ? 2.0f : 4.0f));
        if (c.weapon != p.weapon && p.switchT <= 0) { p.weapon = c.weapon; p.switchT = 0.42f; p.reloadT = 0; p.scoped = false; p.nextFire = tmax(p.nextFire, now + 0.4f); if (i == me && au) au->ui(S_MAGIN, .2f, 1.3f); }
        p.switchT = tmax(0.0f, p.switchT - dt); if (p.reloadT > 0) { p.reloadT -= dt; if (p.reloadT <= 0) { p.reloadT = 0; p.ammo[p.weapon] = WPN[p.weapon].mag; } } if (c.reload) startReload(i);
        bool sc = c.scope && p.weapon == W_RIFLE && p.switchT <= 0 && p.reloadT <= 0 && !(c.sprint && c.fwd > 0 && c.stance == 0 && !p.scoped); if (sc && !p.scoped && i == me && au) au->ui(S_SCOPE, 0.3f); p.scoped = sc;
        p.aiming = c.scope && p.weapon == W_PISTOL && p.switchT <= 0 && p.reloadT <= 0 && !(c.sprint && c.fwd > 0 && c.stance == 0 && !p.aiming);
        bool sprint = c.sprint && c.fwd > 0.1f && c.stance == 0 && !p.scoped && !p.aiming; float sp = p.stanceF > 1 ? lerpf(2.1f, 0.9f, p.stanceF - 1) : lerpf(sprint ? 6.6f : 4.3f, 2.1f, p.stanceF); if (p.scoped) sp *= 0.45f; if (p.aiming) sp *= 0.65f;
        vec3 f = dirFrom(p.yaw, 0), r = V(cosf(p.yaw), 0, sinf(p.yaw)), w = f * c.fwd + r * c.side; float wl = len(w); if (wl > 1) w = w * (1 / wl); w = w * sp; vec3 n = world.normal(p.pos.x, p.pos.z);
        float up = -(n.x * w.x + n.z * w.z) / tmax(n.y, 0.2f); if (up > 0 && p.grounded) w = w * (1 / (1 + up * 0.14f));       // hills cost you
        float k = p.grounded ? 11.0f : 1.2f; p.vel.x = damp(p.vel.x, w.x, k, dt); p.vel.z = damp(p.vel.z, w.z, k, dt);
        if (p.grounded && n.y < 0.62f) { p.vel.x += n.x * 14 * dt; p.vel.z += n.z * 14 * dt; } if (c.jump && p.grounded && p.stanceF < 0.6f) { p.vel.y = 4.6f; p.grounded = false; }
        p.vel.y -= GRAV * dt; p.pos += p.vel * dt; world.collide(p.pos, 0.34f); for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].alive) { vec3 d = -delta(pl[j].pos, p.pos); float l = sqrtf(d.x * d.x + d.z * d.z); if (l < 0.6f && l > 1e-4f && fabsf(d.y) < 1.5f) { p.pos.x += d.x / l * (0.6f - l) * 0.5f; p.pos.z += d.z / l * (0.6f - l) * 0.5f; } }
        float fl = world.floorAt(p.pos + V(0, 0.2f, 0)); bool was = p.grounded; if (p.pos.y <= fl + 0.001f || (was && p.vel.y <= 0 && p.pos.y < fl + 0.35f)) { if (!was && p.vel.y < -4) { sound(S_THUD, p.pos, .5f, 6); if (i == me) shake = .3f; } p.pos.y = fl; p.vel.y = 0; p.grounded = true; } else p.grounded = false;
        p.pos = canon(p.pos); anim(i, dt);
    }
    void anim(int i, float dt) {   // shared by local and remote bodies
        Player& p = pl[i]; float s = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z); p.heat = tmax(0.0f, p.heat - dt * 0.07f); p.kickAnim = tmax(0.0f, p.kickAnim - dt * 5); p.boltT = tmax(0.0f, p.boltT - dt); p.phase += s * dt * (p.stanceF > 1.3f ? 3.0f : lerpf(1.9f, 2.6f, tmin(1.0f, p.stanceF))) * (s > 5 ? 0.8f : 1.0f);
        if (p.grounded || p.remote) p.stepAcc += s * dt; float stride = s > 5 ? 2.2f : 1.5f; if (p.stepAcc > stride) { p.stepAcc = 0; float g = s > 5 ? 0.75f : p.stanceF > 0.5f ? 0.12f : 0.36f; if (i == me) { if (au) au->ui(S_STEP0 + (rnd32(g_rng) % 3), g * 0.3f, rnd(.85f, 1.15f)); } else sound(S_STEP0 + (rnd32(g_rng) % 3), p.pos, g, 5, rnd(.85f, 1.15f)); }
    }
    vec3 swayOf(const Player& p) const { float a = p.stanceF < 1 ? lerpf(0.0042f, 0.0020f, p.stanceF) : lerpf(0.0020f, 0.0006f, p.stanceF - 1); if (p.holding && p.breath > 0) a *= 0.12f; else if (p.breath < 0.25f) a *= 1.8f; a *= 1 + len(V(p.vel.x, 0, p.vel.z)) * 1.2f; float t = p.swayT; return V(a * (sinf(t * 1.1f) + 0.5f * sinf(t * 2.3f + 1)), a * (sinf(t * 1.7f + 2) + 0.4f * sinf(t * 3.1f)), 0); }

    // ---------------------------------------------------------------- bots. They get the same fog and the same scope as you.
    void botHear(int i, int who, vec3 at, int weapon) {
        Player& p = pl[i]; Brain& b = p.b; float d = len(delta(at, p.pos)); if (d > (weapon == W_RIFLE ? 260.0f : 130.0f) || (b.mode == B_FIGHT && b.target >= 0) || rnd() < 0.25f) return; (void)who; float e = 4 + d * 0.10f; b.lastSeen = canon(at + V(rnd(-e, e), 0, rnd(-e, e))); vec3 to = delta(b.lastSeen, p.pos);
        if (d > 70 && rnd() < 0.65f) { b.mode = B_SCAN; b.scanYaw = yawOf(to); b.scanW = 0.22f; b.modeT = rnd(5, 9); b.scanDir = 1; b.wantStance = rnd() < 0.4f ? 2 : 1; } else { b.mode = B_HUNT; b.goal = b.lastSeen; b.modeT = rnd(10, 18); b.sprint = rnd() < 0.5f; }
    }
    void botSense(int i, float dt) {
        Player& p = pl[i]; Brain& b = p.b; vec3 e = eye(p); static const float REACT[3] = { 1.7f, 1.0f, 0.6f }; int best = -1; float bs = 1e9f;
        for (int j = 0; j < MAXP; j++) {
            if (j == i || !pl[j].used || !pl[j].alive) { b.see[j] = 0; continue; } vec3 d = delta(eye(pl[j]) - V(0, 0.15f, 0), e); float L = len(d); float ang = acosf(clampf(dot(d, dirFrom(p.yaw, p.pitch)) / tmax(L, .01f), -1, 1)), rate = 0;
            float clear = 43 - 12 * tmin(1.0f, pl[j].stanceF * 0.5f); bool facing = dot(dirFrom(pl[j].yaw, 0), d) < -0.5f * L; if (facing) clear = tmax(clear, 56.0f - 6 * pl[j].stanceF);   // eyes carry a little further
            if (L < clear && ang < 0.95f) rate = lerpf(3.2f, 0.9f, L / clear); else if (L < 5) rate = 1.5f; if (p.scoped && L < 225 && ang < 0.075f) rate = tmax(rate, lerpf(3.0f, 1.3f, L / 225)); if (b.target == j && p.scoped && L < 225 && ang < 0.2f) rate = tmax(rate, 1.5f);
            if (rate > 0 && !world.sees(e, e + d)) rate = 0; b.see[j] = clampf(b.see[j] + (rate > 0 ? rate / REACT[skill] : -0.9f) * dt, 0, 1.2f); if (b.see[j] >= 1 && L < bs) { bs = L; best = j; }
        }
        if (best >= 0 && (b.target < 0 || b.see[b.target] < 0.5f)) { b.target = best; b.mode = B_FIGHT; b.onT = 0; static const float E0[3] = { .10f, .065f, .04f }; float a = rnd(0, 2 * PI), m = E0[skill] * rnd(.6f, 1.2f); b.offY = cosf(a) * m; b.offP = sinf(a) * m * 0.6f; b.react = rnd(.15f, .4f) * (1.6f - skill * .4f); b.strafe = rnd() < .5f ? -1.0f : 1.0f; b.strafeT = rnd(.4f, 1.2f); b.lostT = 0; }
    }
    void botThink(int i, float dt) {
        Player& p = pl[i]; Brain& b = p.b; Cmd c; memset(&c, 0, sizeof c); c.yaw = p.yaw; c.pitch = p.pitch; c.weapon = p.weapon; c.stance = p.stance; b.modeT -= dt; b.senseT -= dt; b.cool -= dt; if (b.senseT <= 0) { b.senseT += 0.1f + 0.002f * i; if (b.senseT < 0) b.senseT = 0.1f; botSense(i, 0.1f); }
        float wy = p.yaw, wp = 0, turn = 3.2f; bool wantFire = false;
        if (b.mode == B_FIGHT) {
            int t = b.target; if (t < 0 || !pl[t].used || !pl[t].alive) { b.target = -1; b.mode = B_SCAN; b.modeT = rnd(1.5f, 4); b.scanYaw = p.yaw; b.scanW = .7f; b.scanDir = 1; b.wantStance = p.stance; }
            else {
                Player& q = pl[t]; vec3 e = eye(p), aim = q.pos + V(0, eyeHeight(q.stanceF) * (q.stanceF > 1.5f ? .85f : .72f), 0); vec3 d = delta(aim, e); float L = len(d); bool seen = b.see[t] > 0.55f; if (seen) { b.lostT = 0; b.lastSeen = q.pos; b.onT += dt; } else { b.lostT += dt; d = delta(b.lastSeen + V(0, 1, 0), e); L = len(d); }
                if (b.lostT > 2.2f) { b.mode = B_HUNT; b.goal = b.lastSeen; b.modeT = rnd(8, 14); b.target = -1; b.sprint = true; }
                int want = L > 38 ? W_RIFLE : L < 30 ? W_PISTOL : p.weapon; if (p.ammo[want] == 0 && p.ammo[1 - want] > 0 && L < 60) want = 1 - want; c.weapon = want; c.scope = p.weapon == W_RIFLE && L > 22;
                float tt = bal.timeAt(p.weapon, L); vec3 a = d + (seen ? V(q.vel.x, 0, q.vel.z) * tt : V(0, 0, 0)); static const float TAU[3] = { .95f, .6f, .38f }, FLOOR[3] = { .0042f, .0024f, .0013f }; float k = expf(-dt / TAU[skill]); b.offY *= k; b.offP *= k; float fl = FLOOR[skill] * (p.weapon == W_PISTOL ? 4.0f : 1.0f);
                float ny = fl * sinf(now * 2.1f + i * 3), np = fl * sinf(now * 2.9f + i * 5); wy = yawOf(a) + b.offY + ny; wp = pitchOf(a) + bal.dropAt(p.weapon, L) - (p.weapon == W_RIFLE ? bal.zero : 0) + b.offP + np; turn = 9; float er = fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch), off = sqrtf(b.offY * b.offY + b.offP * b.offP), size = 0.30f / tmax(L, 1.0f);
                if (seen && b.onT > b.react && er < size * 0.8f + .001f && off < size * 2.2f && (p.weapon == W_PISTOL || p.scoped || L < 22)) wantFire = true;
                b.strafeT -= dt; if (b.strafeT < 0) { b.strafe = rnd() < .3f ? 0 : -b.strafe; if (b.strafe == 0) b.strafe = rnd() < .5f ? 1.0f : -1.0f; b.strafeT = rnd(.5f, 1.6f); } if (p.weapon == W_PISTOL) { c.side = b.strafe; c.stance = 0; c.fwd = L > 20 ? .6f : 0; } else c.stance = tmax(1, p.stance);
            }
        } else if (b.mode == B_SCAN) {   // go low, shoulder the thermal, sweep the fog
            c.weapon = W_RIFLE; c.scope = true; c.stance = b.wantStance; float rate = 0.22f * (skill * .25f + .8f); b.scanYaw += b.scanDir * rate * dt; b.offY += b.scanDir * rate * dt; if (fabsf(b.offY) > b.scanW) b.scanDir = b.offY > 0 ? -1.0f : 1.0f; wy = b.scanYaw; vec3 f = dirFrom(wy, 0); vec3 e = eye(p); float hz = -0.4f; for (float d = 20; d < 200; d += 15) { vec3 q = e + f * d; hz = tmax(hz, (world.height(q.x, q.z) + 0.9f - e.y) / d); } wp = clampf(atanf(hz), -.35f, .5f) - .012f; if (b.modeT <= 0) { b.mode = B_ROAM; b.modeT = 0; b.goal = p.pos; }
        } else {                         // roam or hunt
            vec3 d = delta(b.goal, p.pos); d.y = 0; float L = len(d); if (L < 4 || b.modeT <= 0) { if (b.mode == B_HUNT || (b.goal.x != p.pos.x && rnd() < .65f && b.cool < 0)) { b.mode = B_SCAN; b.modeT = rnd(6, 14); b.scanYaw = p.yaw; b.offY = 0; b.scanW = rnd(.6f, 1.6f); b.scanDir = rnd() < .5f ? 1.0f : -1.0f; b.wantStance = rnd() < .35f ? 2 : 1; b.cool = 20; }
                else { b.mode = B_ROAM; float a = rnd(-PI, PI), r = rnd(40, 130); vec3 g = V(0, -99, 0); for (int k = 0; k < 4; k++) { float aa = a + rnd(-.8f, .8f); vec3 q = p.pos + V(sinf(aa) * r, 0, -cosf(aa) * r); q.y = world.height(q.x, q.z); if (q.y > g.y) g = q; } if (rnd() < .6f) { int t = rnd32(g_rng) % MAXP; for (int k = 0; k < MAXP; k++, t = (t + 1) % MAXP) if (t != i && pl[t].used && pl[t].alive) { vec3 to = delta(pl[t].pos, p.pos); float far_ = tmin(1.0f, 130 / tmax(len(to), 1.0f)); g = p.pos + to * far_ + V(rnd(-45, 45), 0, rnd(-45, 45)); r = len(to) * far_ + 20; break; } } /* a rumour of where someone was, not a fix */ b.goal = canon(g); b.modeT = r / 3 + 4; b.sprint = rnd() < .3f; } }
            d = delta(b.goal, p.pos); d.y = 0; wy = yawOf(d) + sinf(now * .7f + i) * .45f; float diff = wrapAngle(yawOf(d) - p.yaw); c.fwd = cosf(diff); c.side = sinf(diff); if (b.strafeT > 0 && b.strafe != 0) { b.strafeT -= dt; c.side = b.strafe; } c.stance = 0; c.sprint = b.sprint; c.weapon = b.mode == B_HUNT && len(d) < 60 ? W_PISTOL : p.weapon; if (p.ammo[p.weapon] < (p.weapon == W_RIFLE ? 2 : 5)) c.reload = true; b.stuckT += dt; if (b.stuckT > 1) { b.stuckT = 0; if (len(delta(p.pos, b.last)) < 0.7f) { b.strafe = rnd() < .5f ? 1.0f : -1.0f; b.strafeT = 1.2f; c.jump = true; } b.last = p.pos; }
        }
        float dy = wrapAngle(wy - p.yaw), dp = wp - p.pitch, mt = turn * dt, g = 1 - expf(-14 * dt); c.yaw = p.yaw + clampf(dy * g, -mt, mt); c.pitch = p.pitch + clampf(dp * g, -mt, mt); move(i, c, dt); if (wantFire && tryFire(i, 0)) { b.react = 0.1f; b.onT = 0; float a = rnd(0, 2 * PI), m = p.weapon == W_RIFLE ? .012f : .018f; b.offY += cosf(a) * m; b.offP += fabsf(sinf(a)) * m; }
    }

    // ---------------------------------------------------------------- network
    void emitEvent(const Msg& m, int exceptLink) { if (role == R_SOLO) return; if (role == R_CLIENT) { if (link[0].used && !connecting) link[0].push(m); return; } for (int i = 1; i < MAXP; i++) if (i != exceptLink && link[i].used) link[i].push(m); }
    void writeState(Msg& m, int i) { Player& p = pl[i]; m.w8(i); m.w8(p.stance | p.weapon << 2 | (p.scoped ? 8 : 0) | (p.reloadT > 0 ? 16 : 0) | (p.grounded ? 32 : 0)); m.wv(p.pos); m.w16((int)(wrapAngle(p.yaw) / PI * 32000)); m.w16((int)(p.pitch * 20000)); }
    void readState(Msg& m, double t, int only) {   // only >= 0: the sender may speak for that slot and no other
        int i = m.r8(), f = m.r8(); vec3 pos = m.rv(); float yaw = (int16_t)m.r16() * PI / 32000, pit = (int16_t)m.r16() / 20000.0f; if (m.bad || i >= MAXP || (only >= 0 && i != only) || i == me || !pl[i].used || !pl[i].remote) return; Player& p = pl[i]; pos = canon(pos); if (p.snapN && t <= p.snaps[p.snapN - 1].t) return;
        p.stance = tmin(f & 3, 2); p.weapon = f >> 2 & 1; p.scoped = (f & 8) != 0; p.reloadT = f & 16 ? 1.0f : 0; p.grounded = (f & 32) != 0; if (p.snapN == 12) { memmove(p.snaps, p.snaps + 1, sizeof(Snap) * 11); p.snapN = 11; } Snap s = { t, pos, yaw, pit }; p.snaps[p.snapN++] = s; double off = netClock - t; if (!p.clockOk || fabs(off - p.clock) > 0.5) { p.clock = off; p.clockOk = true; } else p.clock += (off - p.clock) * (off < p.clock ? 0.2 : 0.01);
    }
    void interpolate(int i, float dt) {
        Player& p = pl[i]; if (p.alive && p.snapN) { double t = netClock - p.clock - 0.10; vec3 old = p.pos; const Snap* s = p.snaps; int n = p.snapN; if (t <= s[0].t) { p.pos = s[0].pos; p.yaw = s[0].yaw; p.pitch = s[0].pitch; } else if (t >= s[n - 1].t) { p.pos = s[n - 1].pos; p.yaw = s[n - 1].yaw; p.pitch = s[n - 1].pitch; } else for (int k = 0; k + 1 < n; k++) if (t < s[k + 1].t) { float a = (float)((t - s[k].t) / (s[k + 1].t - s[k].t)); p.pos = canon(s[k].pos + delta(s[k + 1].pos, s[k].pos) * a); p.yaw = wrapAngle(s[k].yaw + wrapAngle(s[k + 1].yaw - s[k].yaw) * a); p.pitch = lerpf(s[k].pitch, s[k + 1].pitch, a); break; }
            vec3 v = delta(p.pos, old) * (1 / tmax(dt, 1e-4f)); if (len(v) < 15) p.vel = mix(p.vel, v, tmin(1.0f, dt * 12)); } p.stanceF = approach(p.stanceF, (float)p.stance, dt * (p.stance == 2 || p.stanceF > 1 ? 2.0f : 4.0f)); anim(i, dt);
    }
    void onEvent(Msg& e, int from) {   // from: link index on the host (the sender's slot), 0 on a client
        int t = e.r8(); bool host = role == R_HOST;
        if (t == E_NAME && !host) { int i = e.r8(), bot = e.r8(); char nm[16]; e.rstr(nm); if (e.bad || i >= MAXP) return; if (i == me) { snprintf(pl[i].name, 16, "%s", nm); return; } initPlayer(i, nm, bot != 0, true); }
        else if (t == E_LEAVE && !host) { int i = e.r8(); if (!e.bad && i < MAXP && i != me) { say("%s left", pl[i].name); pl[i].used = pl[i].alive = false; } }
        else if (t == E_FIRE) { int i = e.r8(), w = e.r8() & 1; vec3 o = e.rv(), d = e.rv(); if (e.bad || i >= MAXP || !pl[i].used || i == me || (host && i != from) || len(d) < .5f) return; pl[i].weapon = w; spawnBullet(i, w, canon(o), norm(d), false); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_HIT && host) { int v = e.r8(), w = e.r8() & 1; vec3 d = e.rv(); float L = e.rf(); if (e.bad || v >= MAXP || v == from || !pl[v].used || !pl[from].used) return; hostKill(v, from, w, norm(d), clampf(L, 0, 450)); }
        else if (t == E_KILL && !host) { int v = e.r8(), k = e.r8(), w = e.r8() & 1; vec3 d = e.rv(); float L = e.rf(); if (!e.bad) applyKill(v, k, w, norm(d), L); }
        else if (t == E_SPAWN) { int i = e.r8(); vec3 p = e.rv(); float y = e.rf(); if (e.bad || i >= MAXP || !pl[i].used || i == me || (host && i != from)) return; doSpawn(i, p, y); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_RESET && !host) resetRound();
    }
    void nameMsg(Msg& m, int i) { m.w8(E_NAME); m.w8(i); m.w8(pl[i].bot); m.wstr(pl[i].name); }
    void dropPlayer(int i, const char* why) { if (!link[i].used) return; say("%s %s", pl[i].name, why); link[i].reset(); pl[i].used = pl[i].alive = false; Msg m; m.w8(E_LEAVE); m.w8(i); emitEvent(m, i); }
    void hostHello(const sockaddr_in& from, Msg& m) {
        int ver = m.r8(); char nm[16]; m.rstr(nm); if (m.bad) return; int slot = -1; for (int i = 1; i < MAXP; i++) if (link[i].used && sameAddr(link[i].addr, from)) slot = i;
        Msg o; o.w32(NET_MAGIC); if (ver != NET_VERSION) { o.w8(P_REFUSE); o.wstr("other version"); sock.send(from, o); return; }
        if (slot < 0) { for (int i = 1; i < MAXP && slot < 0; i++) if (!pl[i].used) slot = i; if (slot < 0) for (int i = 1; i < MAXP && slot < 0; i++) if (pl[i].used && pl[i].bot) { slot = i; Msg l; l.w8(E_LEAVE); l.w8(i); emitEvent(l, -1); } if (slot < 0) { o.w8(P_REFUSE); o.wstr("server full"); sock.send(from, o); return; }
            if (!nm[0]) strcpy(nm, "player"); initPlayer(slot, nm, false, true); Link& k = link[slot]; k.reset(); k.used = true; k.addr = from; k.player = slot; k.lastRecv = netClock; say("%s joined", nm); Msg a; nameMsg(a, slot); emitEvent(a, slot); for (int i = 0; i < MAXP; i++) if (i != slot && pl[i].used) { Msg b; nameMsg(b, i); k.push(b); if (pl[i].alive) { Msg s; s.w8(E_SPAWN); s.w8(i); s.wv(pl[i].pos); s.wf(pl[i].yaw); k.push(s); } } }
        o.w8(P_WELCOME); o.w8(slot); o.w32(world.seed); o.w8(scoreLimit); sock.send(from, o);
    }
    void netPump(float dt) {
        netClock += dt; if (!sock.open) return; sockaddr_in from; Msg m; int guard = 0;
        while (guard++ < 400 && sock.recv(from, m)) {
            if (m.r32() != NET_MAGIC) continue; int t = m.r8(); if (m.bad) continue;
            if (role == R_HOST) {
                if (t == P_HELLO) { hostHello(from, m); continue; } int s = -1; for (int i = 1; i < MAXP; i++) if (link[i].used && sameAddr(link[i].addr, from)) s = i; if (s < 0) continue; link[s].lastRecv = netClock; if (t == P_BYE) { dropPlayer(s, "left"); continue; }
                if (t == P_DATA) { double st = m.r32() * 0.001; link[s].ack(m.r32()); readState(m, st, s); link[s].readEvents(m, [&](Msg& e) { onEvent(e, s); }); }
            } else if (role == R_CLIENT && sameAddr(from, link[0].addr)) {
                link[0].lastRecv = netClock; if (t == P_REFUSE && connecting) { char r[16]; m.rstr(r); say("refused: %s", r); lost = true; } else if (t == P_BYE) { say("host closed the game"); lost = true; }
                else if (t == P_WELCOME && connecting) { int slot = m.r8(); u32 seed = m.r32(); int lim = m.r8(); if (m.bad || slot >= MAXP) continue; connecting = false; clearMatch(); memset((void*)pl, 0, sizeof pl); me = slot; scoreLimit = lim; setWorld(seed); initPlayer(me, myName, false, false); active = true; say("connected"); }
                else if (t == P_DATA && !connecting) { double st = m.r32() * 0.001; link[0].ack(m.r32()); phase = m.r8(); winner = m.r8(); phaseT = m.rf(); int n = m.r8(); int sc[MAXP][3], ns = 0; for (int i = 0; i < n && i < MAXP && !m.bad; i++) { sc[ns][0] = m.r8(); sc[ns][1] = m.r16(); sc[ns][2] = m.r16(); ns++; } int k = m.r8(); for (int i = 0; i < k && !m.bad; i++) readState(m, st, -1); link[0].readEvents(m, [&](Msg& e) { onEvent(e, 0); }); if (!m.bad) for (int i = 0; i < ns; i++) if (sc[i][0] < MAXP) { pl[sc[i][0]].kills = sc[i][1]; pl[sc[i][0]].deaths = sc[i][2]; } }
            }
        }
        if (role == R_CLIENT) {
            if (connecting) { joinT += dt; if (netClock >= helloNext) { helloNext = netClock + 0.4; Msg h; h.w32(NET_MAGIC); h.w8(P_HELLO); h.w8(NET_VERSION); h.wstr(myName); sock.send(link[0].addr, h); } if (joinT > 8) { say("no answer"); lost = true; } } else if (netClock - link[0].lastRecv > 8) { say("lost the host"); lost = true; }
        } else for (int i = 1; i < MAXP; i++) if (link[i].used && netClock - link[i].lastRecv > 8) dropPlayer(i, "timed out");
        if (netClock >= netNext && active) {
            netNext = netClock + 1.0 / 40; u32 ms = (u32)(netClock * 1000);
            if (role == R_CLIENT && !connecting) { Msg o; o.w32(NET_MAGIC); o.w8(P_DATA); o.w32(ms); o.w32(link[0].lastIn); writeState(o, me); link[0].writeEvents(o); sock.send(link[0].addr, o); }
            if (role == R_HOST) for (int l = 1; l < MAXP; l++) if (link[l].used) { Msg o; o.w32(NET_MAGIC); o.w8(P_DATA); o.w32(ms); o.w32(link[l].lastIn); o.w8(phase); o.w8(winner); o.wf(phaseT); int c = 0; for (int i = 0; i < MAXP; i++) c += pl[i].used; o.w8(c); for (int i = 0; i < MAXP; i++) if (pl[i].used) { o.w8(i); o.w16(pl[i].kills); o.w16(pl[i].deaths); } c = 0; for (int i = 0; i < MAXP; i++) c += pl[i].used && pl[i].alive && i != l; o.w8(c); for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && i != l) writeState(o, i); link[l].writeEvents(o); sock.send(link[l].addr, o); }
        }
    }

    // ---------------------------------------------------------------- one frame
    void update(float dt, Cmd* local) {
        now += dt; netPump(dt); if (lost) { leave(); return; } statusT = tmax(0.0f, statusT - dt); hitMark = tmax(0.0f, hitMark - dt * 1.6f); shake = tmax(0.0f, shake - dt * 2.5f);
        for (size_t i = 0; i < feed.size();) { feed[i].age += dt; if (feed[i].age > 7) feed.erase(feed.begin() + i); else i++; }
        if (active) for (int i = 0; i < MAXP; i++) {
            Player& p = pl[i]; if (!p.used) continue; if (!p.alive) { p.deadT += dt; if (mine(i)) { p.respawnT -= dt; if (p.respawnT <= 0 && !phase) spawnOwned(i); } continue; } if (p.remote) { interpolate(i, dt); continue; }
            if (p.bot || (i == me && autoplay)) { botThink(i, dt); p.swayT += dt; continue; }
            if (local) { p.swayT += dt; bool hold = p.scoped && local->sprint; p.holding = hold && p.breath > 0; p.breath = clampf(p.breath + (p.holding ? -dt / 4.5f : dt / 5), 0, 1); move(i, *local, dt); bool trig = local->fire && !p.fireLatch; if (!local->fire) p.fireLatch = false; if (trig) { p.fireLatch = true; vec3 sw = V(0, 0, 0); if (p.scoped) sw = swayOf(p); float y = p.yaw, pt = p.pitch; p.yaw += sw.x; p.pitch += sw.y; bool f = tryFire(i, 0); p.yaw = y; p.pitch = pt; if (f) { recoil += WPN[p.weapon].kick * (p.stanceF > 1.5f ? .55f : p.stanceF > .5f ? .8f : 1.0f); shake = tmax(shake, .35f); } } }
        }
        if (role != R_CLIENT && phase) { phaseT -= dt; if (phaseT <= 0) { resetRound(); Msg m; m.w8(E_RESET); emitEvent(m, -1); } }
        stepBullets(dt); for (size_t i = 0; i < flashes.size();) { flashes[i].age += dt; if (flashes[i].age > 0.35f) { flashes[i] = flashes.back(); flashes.pop_back(); } else i++; }
        for (size_t i = 0; i < corpses.size();) { corpses[i].age += dt; if (corpses[i].age > 40) corpses.erase(corpses.begin() + i); else i++; }
        if (parts.size() > 1500) parts.erase(parts.begin(), parts.begin() + (parts.size() - 1500)); for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.age += dt; if (p.age > p.life) { parts[i] = parts.back(); parts.pop_back(); continue; } p.v.y -= p.grav * dt; p.v = p.v * expf(-1.8f * dt); p.p += p.v * dt; if (p.grav > 0) { float h = world.height(p.p.x, p.p.z); if (p.p.y < h) { p.p.y = h + .01f; p.v = V(0, 0, 0); } } i++; }
    }
};
