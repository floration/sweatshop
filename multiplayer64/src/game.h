// game.h - rules, movement, ballistics, bots, and multiplayer. Knows nothing about Vulkan or windows on screen.
#pragma once
#include "net.h"
#include "audio.h"
#include "world.h"
#include "tune.h"
// The party: every round is one of these, picked at random from the pool. Last one standing gets a star.
enum Mode { MODE_MURK, MODE_POTARK, MODE_SKI, MODE_TOWER, MODE_TRAIN, MODE_LOT, MODE_MOON, MODE_FIST, MODE_CAGE, MODE_DARK, MODE_JUNGLE, MODE_RING, MODE_COUNT };
static const char* MODE_NAME[MODE_COUNT] = { "MURK", "INFINIGIB", "SLOPE", "SPIRES", "FREIGHT", "POP-A-LOT", "MOONS", "PUNCHBOWL", "HITBOX", "BLACKOUT", "CANOPY", "BULLSEYE" };   // the code's comments still use some first names: infinigib was potark, slope skiibal, pop-a-lot poplot, hitbox panoptik
// POPLOT: a parking lot that repeats forever, 500 balloons over it, submachine guns. Nobody dies: most points when the balloons (or the time) run out wins.
enum { BAL_WHITE, BAL_RED, BAL_TEAL, BAL_GOLD };
static const int BAL_PTS[4] = { 1, 5, 10, 50 };
struct Balloon { vec3 p; float ph; u8 kind; bool alive; };
struct Knife { vec3 p, v; int owner; float age, stuck; bool live; };   // stuck > 0: in the ground or a car, fading
struct Disc { vec3 n, d; float a, h0, age, snd; int owner; };   // moons: a frisbee on its way round the moon: out along d, turned by a about n. h0: the height it was thrown at
// FREIGHT: a cargo train that loops the whole 512 m map, rolling through the desert. Only the ground and scenery move:
// the cars stay put in the world, so the shader and the scenery slide the desert past at this speed (m/s, toward +z).
static const float TRAIN_SPEED = 22, TRAIN_X = 256, TRAIN_HW = 2.0f, CAR_WIDE = TRAIN_HW / 1.55f;   // TRAIN_HW: half the width of a car's top. The car meshes are 1.55 and get stretched to it
static const float LOT_C = 270;   // poplot: the middle of the starting ring (x and z), in an aisle
enum RoundState { RS_LOBBY, RS_INTRO, RS_PLAY, RS_RESULT, RS_MATCHEND };

enum { W_RIFLE, W_PISTOL, W_REVOLVER, W_MP5, W_KNIFE, W_ROCKET, W_RAIL, W_COUNT };   // the first four fire bullets; the rest are CTF's knives, rocket launcher and rail gun
struct WeaponDef { const char* name; float v0, drag, interval; int mag; float reload, hip, kick; };
static const WeaponDef WPN[W_COUNT] = {
    { "VIGIL RIFLE",     430, 0.00090f, 1.15f, 5, 2.9f, 0.030f, 0.105f },   // bolt action, thermal scope, zeroed at 100 m
    { "G17",             375, 0.00140f, 0.22f, 17, 1.375f, 0.012f, 0.05f },   // glock 17: 17 rounds, about 4-5 aimed shots a second, a light snap per shot
    { "REVOLVER",        360, 0.00140f, 0.48f, 6, 2.3f, 0.012f, 0.09f },     // the old six-shooter (ctf scout)
    { "MP5",             400, 0.00160f, 0.075f, 30, 2.2f, 0.020f, 0.022f },  // fully automatic (ctf soldier)
    { "KNIVES",          34, 0, 0.45f, 0, 0, 0, 0 },                          // ctf sniper's sidearm: thrown, no reload
    { "ROCKETS",         48, 0, 1.1f, 1, 0, 0, 0.09f },                       // ctf tank: skiibal's launcher
    { "RAIL GUN",        0, 0, 3.0f, 1, 0, 0, 0.1f },                         // ctf tank: one shot, 3 s to charge
};
static const int W_BULLETS = 4; static const float WDMG[W_BULLETS] = { 100, 34, 100, 20 };   // ctf damage per bullet
// CTF: green (you) against red, four classes, the same looping map copied out like a checkerboard: each copy's flag belongs to one team
enum { CL_SNIPER, CL_SCOUT, CL_SOLDIER, CL_TANK, CL_COUNT };
static const char* CLASS_NAME[CL_COUNT] = { "sniper", "scout", "soldier", "tank" };
static const int CL_PRIM[CL_COUNT] = { W_RIFLE, W_REVOLVER, W_MP5, W_ROCKET }, CL_SEC[CL_COUNT] = { W_KNIFE, W_REVOLVER, W_MP5, W_RAIL };
static const float CL_HP[CL_COUNT] = { 80, 80, 100, 200 };
static const int CTF_CAPS = 3; static const float CTF_RESPAWN = 4.0f;
static bool g_ctfOn = false; static int g_teamOf[8] = { 0 };   // for the picture: team colours instead of slot colours
static const float GRAV = 9.81f, RESPAWN = 3.0f, ROUND_PAUSE = 9.0f; static const int TABLE_N = 80; static const float TABLE_STEP = 5;
// What killed you, when it was not a bullet. Shares the number with the weapon in kill messages.
enum { C_LIGHTNING = 2, C_WIRE, C_ACID, C_DRONE, C_FALL, C_RAIL, C_CRASH, C_GREN, C_DEBUG, C_ROCKET, C_TRAIN, C_KNIFE, C_REVOLVER, C_MP5, C_STOMP, C_SNOWBALL, C_LAVA, C_SHOT, C_DISC, C_ORBIT, C_VOID, C_COUNT };
static const char* CAUSE_NAME[C_COUNT] = { "rifle", "pistol", "lightning", "barbed wire", "acid", "drone", "the drop", "rail", "the mountain", "grenade", "debug (K)", "rocket", "off the train", "knife", "revolver", "mp5", "flattened", "snowball", "lava", "caught one", "frisbee", "into orbit", "the void" };
static inline int wcause(int w) { return w == W_REVOLVER ? C_REVOLVER : w == W_MP5 ? C_MP5 : w; }
static const float GRAPPLE = 75, HOOK_SPEED = 260, SKI_DASH = 9.5f, MAX_SPEED = 22, BOLT_R = 6.5f, BOLT_WARN = 4.0f, DRONE_R = 5.0f;

struct Ballistics {   // how far below the bore line the bullet is, and when, every 5 m
    float drop[W_BULLETS][TABLE_N], time[W_BULLETS][TABLE_N], zero;
    static void step(vec3& p, vec3& v, float k, float dt) { float s = len(v); vec3 a = v * (-k * s) + V(0, -GRAV, 0); p += v * dt + a * (0.5f * dt * dt); v += a * dt; }
    void build() {
        for (int w = 0; w < W_BULLETS; w++) { vec3 p = V(0, 0, 0), v = V(0, 0, -WPN[w].v0); float t = 0; drop[w][0] = time[w][0] = 0; for (int i = 1; i < TABLE_N; i++) { while (-p.z < i * TABLE_STEP) { step(p, v, WPN[w].drag, 0.0005f); t += 0.0005f; } drop[w][i] = atan2f(-p.y, -p.z); time[w][i] = t; } }
        zero = dropAt(W_RIFLE, 100);
    }
    static float look(const float* a, float d) { float x = clampf(d / TABLE_STEP, 0, TABLE_N - 1.001f); int i = (int)x; return lerpf(a[i], a[i + 1], x - i); }
    float dropAt(int w, float d) const { return look(drop[w & 3], d); } float timeAt(int w, float d) const { return look(time[w & 3], d); }
};

struct Cmd { float fwd, side; bool sprint, jump, fire, scope, reload, ski, hook, reel; int stance, weapon; float yaw, pitch;
    float up, rollIn, dyaw, dpitch; bool boost, jumpHeld, gren; };   // gren: ctf, throw a grenade   // up/rollIn/dyaw/dpitch/boost: potark flight; jumpHeld: the skis' charged jump

struct Brain { int mode; float modeT; vec3 goal; int target; float see[MAXP], onT, lostT, offY, offP, scanYaw, scanDir, scanW, react, senseT, strafe, strafeT, stuckT; vec3 last, lastSeen; int wantStance; bool sprint; float cool; int fromIsl; float hookT, groundY; };
enum { B_ROAM, B_SCAN, B_FIGHT, B_HUNT };

struct Snap { double t; vec3 pos; float yaw, pitch; };

struct Player {
    bool used, bot, alive, remote; char name[16]; vec3 pos, vel; float yaw, pitch, stanceF; int stance, weapon; bool scoped, aiming, grounded;   // scoped: rifle glass; aiming: pistol sights
   
    int ammo[W_COUNT]; float nextFire, reloadT, switchT, heat; int kills, deaths; float respawnT, phase, stepAcc, kickAnim, boltT; float swayT, breath; bool holding;
    float airF, landF, fallV; vec3 leanV;                                // the body's animation: off the ground 0..1, knees giving after a landing 0..1, how fast it was falling, the speed it leans by
    float deadT; vec3 deathDir; float bornT; Brain b; Snap snaps[12]; int snapN; double clock; bool clockOk; bool fireLatch;
    float hp, calmT, hookCd, rope, wireT, acidT, skiT; bool hooked, skiing, hazSent; vec3 anchor;
    bool flying, reeling; float hookFly, hookDist, hookHeld, dashCd, bloom;   // flying: the hook is still on its way out   // hp only matters to hazards: a bullet still kills outright
    // the party
    int stars, rkills; bool inRound; float roll;
    int pts;                                                             // poplot: balloon points this round (the host's count is the real one)
    bool airJumped, jet;                                                 // spires: the double jump is spent until you land; the jetpack is burning (sent, so everyone sees it)
    int lastHit; float lastHitT;                                         // freight: who batted you last, and when (they get the kill if you fall)
    float skiYaw, charge, crashT; bool charging, tuck, braking;         // skiibal: the way the skis point, the jump being wound up
    Xf ori; float boostCd, railT, zoomF; vec3 thrustV;                    // potark: the ship's own axes (x right, y up, z back)
    vec3 upV; float fuel; int home;                                      // moons: the body's up (away from the moon underfoot), jetpack fuel 0..1, the moon you're on (-1 in space)
    int fistS; bool guard; float guardF, fistGo; vec3 fistP, fistD;       // punchbowl: the glove (0 home, 1 flying out, 2 coming back), blocking, how far out it's gone, where it is and its heading
    int team, cls, grens, tx, tz; float maxHp, chargeT, groundT, jetCd, grenCd, landT, prevX, prevZ; bool catapult;   // ctf: side, class, grenades left, which copy of the map you're in, scout's charge, soldier's jet, tank's leap
};

struct Bolt { vec3 pos; float t, crackT; bool struck; u32 seed; int owner; };   // owner: ctf scout's grenade (-1: the sky)       // t < 0: the air is crackling, t >= 0: it has struck
struct Drone { int id, mode, target; vec3 pos, vel; float t, life, buzzT, sendT, spin; };   // mode 0 patrol, 1 locked on, 2 diving

struct Bullet { vec3 pos, vel; int owner, weapon; float age, dist; bool live, auth, heard; vec3 visOff; float deadAge; int np; struct { vec3 p; float t; } path[72]; };
struct Part { vec3 p, v; float age, life, size, grow, grav; vec3 col; float a, add, heat; bool chunky; int kind; float rot, rotV; };   // kind: 0 plain, 1 a tumbling branch, 2 a clump of snow, 3 an ember streak, 5 confetti   // chunky: an opaque low-res blob that shrinks away instead of fading
struct Flash { vec3 p; float age, size; };
// ragdoll: 15 points held together by sticks (verlet). 0 pelvis 1 neck 2 head, 3-5 left hip/knee/foot, 6-8 right, 9-11 left shoulder/elbow/hand, 12-14 right
enum { RAG_N = 15, RAG_B = 26 };
static const int RAG_BONE[RAG_B][2] = { {0,1},{1,2},{0,3},{0,6},{3,6},{3,4},{4,5},{6,7},{7,8},{1,9},{1,12},{9,12},{9,10},{10,11},{12,13},{13,14},{3,9},{6,12},{3,12},{6,9},{2,9},{2,12},{0,9},{0,12},{3,5},{6,8} };   // the last two only stop a knee folding flat
struct Rag { vec3 p[RAG_N], o[RAG_N]; float rest[RAG_B]; float still, orbit; bool on; };   // orbit > 0: moons, going round for ever this high up
struct Corpse { Player pl; float age; Rag rag; int who; };
struct Gib { vec3 p, v, w; Xf m; int mesh, who; float age, bleed; bool rest; };   // m: orientation only, p is the centre
struct Feed { char a[16], b[16]; int weapon; float dist, age; bool mine; };

enum EvType { E_NAME = 1, E_LEAVE, E_FIRE, E_HIT, E_KILL, E_SPAWN, E_RESET, E_HAZARD, E_BOLT, E_DRONE, E_BOOM, E_DRONEHIT, E_RAIL, E_GREN, E_GKILL, E_BAT, E_KNIFE, E_POP, E_SMASH, E_PUNCH, E_PUNCHHIT, E_DISC, E_DISCHIT, E_VOID };
struct Gren { vec3 p, v; int owner; float age; bool rocket; int kind; };   // kind: 0 grenade, 1 rocket, 2 ctf lightning grenade        // spires: a grenade in flight; skiibal: a rocket (no drop). Either goes off on whatever it touches
struct Orb { vec3 c; float r, yaw; int mesh; vec3 tint; };          // potark: a floating rock
struct Rail { vec3 a, d; float len, age; int owner; };              // potark: a rail shot, a straight line through the wrapped cube
enum Role { R_SOLO, R_HOST, R_CLIENT };

static const char* BOT_NAMES[] = { "ash", "sleet", "mourn", "rust", "vesper", "pale", "cinder", "lull", "wane", "gloam", "silt", "tarn", "dirge", "ember", "fallow" };

static inline float eyeHeight(float s) { return s < 1 ? lerpf(1.64f, 1.10f, s) : lerpf(1.10f, 0.36f, s - 1); }

struct Game {
    World world; Ballistics bal; Audio* au; Player pl[MAXP]; int me; Role role; float now; bool active, autoplay; int nbots, skill, scoreLimit; int phase, winner; float phaseT;
    std::vector<Bullet> bullets; std::vector<Part> parts; std::vector<Flash> flashes; std::vector<Corpse> corpses; std::vector<Gib> gibs; std::vector<Feed> feed; vec3 blastAt[6]; float blastT[6] = { -99, -99, -99, -99, -99, -99 }; int blastN = 0;
    int killer; float killedDist; float recoil, recoilYaw = 0, shake, hitMark; char status[96]; float statusT; float lastKillDist;
    Socket sock; Link link[MAXP]; double netClock, netNext, helloNext; bool connecting, lost; bool worldDirty; u32 statShots, statHits; u32 rngSpawn; char myName[16]; float joinT;
    int mapId, killCause, droneSeq, causeN[C_COUNT]; std::vector<Bolt> bolts; std::vector<Drone> drones; float boltNext, droneNext, skyNext, envFlash, hurt, statik, zap, rainAmt; bool hazards;
    // the party: the host runs the rounds, everybody else follows what its packets say
    int mode = MODE_MURK, rstate = RS_LOBBY, roundNo = -1, roundWinner = -1, matchWinner = -1, lastMode = -1, startCount = 0; float rT = 0, playT = 0; u32 roundSeed = 1; bool graceDone = false;
    float cubeL = 64, slope = 0; std::vector<Orb> orbs; std::vector<Rail> rails; char banner[64] = ""; float bannerT = 0;
    vec3 murkC = { 256, 0, 256 }; std::vector<Gren> grens; float towerTop = 0, towerR = 16; vec3 towerC = { 256, 0, 256 }; int towerN = 2; int bag[MODE_COUNT]; int bagN = 0;
    std::vector<Balloon> balloons; std::vector<Knife> knives; struct Pop { vec3 p; int pts; float age; }; std::vector<Pop> pops;   // poplot
    bool ctf = false; int ctfCls = 0, ctfWant = -1, caps[2] = { 0, 0 }, flagSt[2] = { 0, 0 }, flagBy[2] = { -1, -1 }, ctfWinner = -1; vec3 flagAt[2]; float flagT[2] = { 0, 0 };   // ctf: flag 0 green, 1 red; state 0 home, 1 carried, 2 dropped

    Game() { memset(pl, 0, sizeof pl); me = 0; role = R_SOLO; now = 0; active = autoplay = false; nbots = 7; skill = 1; scoreLimit = 25; phase = winner = 0; phaseT = 0; recoil = shake = hitMark = 0; status[0] = 0; statusT = 0; netClock = netNext = helloNext = 0; connecting = lost = worldDirty = false; statShots = statHits = 0; au = 0; killer = -1; killedDist = lastKillDist = 0; joinT = 0; strcpy(myName, "player"); for (int i = 0; i < MAXP; i++) link[i].reset();
        mapId = MAP_HILLS; killCause = 0; droneSeq = 0; boltNext = 6; droneNext = 12; skyNext = 4; envFlash = hurt = statik = zap = 0; rainAmt = 1; hazards = true; memset(causeN, 0, sizeof causeN); }
    Player& my() { return pl[me]; }
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(status, sizeof status, f, a); va_end(a); statusT = 4; LOG("status: %s", status); }
    bool spacey() const { return mode == MODE_POTARK || mode == MODE_MOON; }   // the looping cube, no world down
    vec3 eye(const Player& p) const { return mode == MODE_POTARK ? p.pos : mode == MODE_MOON ? p.pos + p.upV * .72f : p.pos + V(0, eyeHeight(p.stanceF), 0); }
    vec3 earRight() const { return spacey() ? pl[me].ori.x : V(cosf(pl[me].yaw), 0, sinf(pl[me].yaw)); }
    void sound(int id, vec3 at, float gain, float ref, float rate = 1) { if (au) au->at(id, dlt(at, eye(pl[me])), earRight(), gain, ref, rate); }

    // ---------------------------------------------------------------- session
    void setWorld(u32 seed, int map = -1) { if (map >= 0) mapId = map % MAP_COUNT; world.generate(seed, mapId); worldDirty = true; }
    void menuWorld() {   // the title screen and lobby: a dead flat snowfield, nothing on it
        setWorldSize(512); mapId = MAP_FROST; world.seed = 1998; world.map = MAP_FROST; for (int i = 0; i < HN * HN; i++) world.h[i] = 0; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear();
        for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear(); worldDirty = true; }
    void clearMatch() { bullets.clear(); parts.clear(); flashes.clear(); corpses.clear(); gibs.clear(); feed.clear(); bolts.clear(); drones.clear(); rails.clear(); grens.clear(); knives.clear(); discs.clear(); pops.clear(); balls.clear(); ballN = 0; for (int i = 0; i < MAXP; i++) cshots[i].clear(); suddenOn = false; phase = 0; winner = -1; phaseT = 0; killer = -1; boltNext = 6; droneNext = 10; }
    void initPlayer(int i, const char* name, bool bot, bool remote) { Player& p = pl[i]; memset((void*)&p, 0, sizeof p); p.used = true; p.bot = bot; p.remote = remote; snprintf(p.name, sizeof p.name, "%s", name); p.b.target = -1; p.respawnT = 0.1f + i * 0.05f; p.breath = 1; p.hp = 100; }
    void addBots(int n) { u32 r = world.seed * 31 + 7; int s = rnd32(r) % 15; for (int i = 0, k = 0; i < MAXP && k < n; i++) if (!pl[i].used) { initPlayer(i, BOT_NAMES[(s + k) % 15], true, false); k++; } }
    void startLocal(bool host, u32 seed) {
        leave(); role = host ? R_HOST : R_SOLO; clearMatch(); mode = MODE_MURK; menuWorld(); (void)seed; memset((void*)pl, 0, sizeof pl); me = 0; initPlayer(0, myName, false, false); addBots(tmin(nbots, MAXP - 1));
        if (host) { if (!sock.start(NET_PORT)) { say("could not open UDP port %d - playing offline", NET_PORT); role = R_SOLO; } else say("hosting on UDP port %d", NET_PORT); } active = true; lost = false;
        if (ctf) ctfTeams(); roundNo = -1; lastMode = -1; matchWinner = roundWinner = -1; rstate = RS_LOBBY; rT = 0; if (role == R_SOLO) beginRound();   // bots only: straight in. Hosting: a lobby until the host starts it
    }
    bool startJoin(const char* where) {
        leave(); sockaddr_in a; if (!resolveHost(where, a)) { say("cannot find \"%s\"", where); return false; } if (!sock.start(0)) { say("could not open a network socket"); return false; }
        role = R_CLIENT; link[0].reset(); link[0].addr = a; link[0].used = true; connecting = true; lost = false; helloNext = 0; joinT = 0; say("calling %s ...", where); return true;
    }
    void leave() { if (sock.open) { Msg m; m.w32(NET_MAGIC); m.w8(P_BYE); for (int i = 0; i < MAXP; i++) if (link[i].used) for (int k = 0; k < 3; k++) sock.send(link[i].addr, m); } sock.close(); for (int i = 0; i < MAXP; i++) link[i].reset(); active = connecting = false; role = R_SOLO; }

    // ---------------------------------------------------------------- spawning and dying
    vec3 pickSpawn(int self) {
        if (ctf) return ctfSpawn(self); if (mode == MODE_RING) return ringSpawn(self); if (mode == MODE_JUNGLE) return jungleSpawn(self); if (mode == MODE_DARK) return darkSpawn(self); if (mode == MODE_CAGE) return cageSpawn(self); if (mode == MODE_FIST) return fistSpawn(self); if (mode == MODE_SKI) return skiSpawn(self); if (mode == MODE_POTARK) return cubeSpawn(self); if (mode == MODE_TOWER) return towerSpawn(self); if (mode == MODE_MURK) return murkSpawn(self); if (mode == MODE_TRAIN) return trainSpawn(self); if (mode == MODE_LOT) return lotSpawn(self); if (mode == MODE_MOON) return moonSpawn(self);
        vec3 best = V(0, 0, 0); float bs = -1; for (int k = 0; k < 40; k++) { float x = rnd() * WORLD, z = rnd() * WORLD; vec3 p;
            if (!world.isl.empty()) { const Island& s = world.isl[rnd32(g_rng) % world.isl.size()]; float a = rnd(0, 2 * PI), d = sqrtf(rnd()) * s.r * .7f; p = canon(s.pos + V(cosf(a) * d, 0, sinf(a) * d)); p.y = world.floorAt(p + V(0, .5f, 0)); }
            else { if (world.normal(x, z).y < 0.88f || world.poolAt(V(x, world.height(x, z), z)) >= 0) continue; p = V(x, world.height(x, z), z); }
            vec3 q = p; world.collide(q, 0.6f); if (len(delta(q, p)) > 0.01f) continue;
            float md = 105; for (int i = 0; i < MAXP; i++) if (i != self && pl[i].used && pl[i].alive) md = tmin(md, len(delta(pl[i].pos, p))); md += rnd(0, 30); if (md > bs) { bs = md; best = p; } } if (bs < 0) best = !world.isl.empty() ? world.isl[0].pos : V(8, world.height(8, 8), 8); return best;
    }
    void doSpawn(int i, vec3 pos, float yaw) { Player& p = pl[i]; p.alive = true; p.hp = 100; p.calmT = 9; p.hooked = p.skiing = p.hazSent = p.flying = p.reeling = false; p.hookCd = .3f; p.hookHeld = p.dashCd = p.bloom = 0; p.pos = canon(pos); p.vel = V(0, 0, 0); p.yaw = yaw; p.pitch = 0; p.stance = 0; p.stanceF = 0; p.weapon = W_RIFLE; p.scoped = p.aiming = false; for (int w = 0; w < W_COUNT; w++) p.ammo[w] = WPN[w].mag; p.reloadT = p.switchT = p.heat = p.kickAnim = p.boltT = 0; p.nextFire = now + 0.4f; p.bornT = now; p.snapN = 0; p.breath = 1; p.grounded = true; memset(&p.b, 0, sizeof p.b); p.b.target = -1; p.b.goal = p.pos; p.b.groundY = p.pos.y; p.b.fromIsl = -1; p.fireLatch = true; if (i == me && au) { au->ui(S_SPAWN, 0.5f); recoil = 0; }
        p.pos = can(pos); p.skiYaw = yaw; p.charge = 0; p.charging = p.tuck = p.braking = false; p.crashT = 0; p.ori = xfLook(V(0, 0, 0), yaw, 0); p.boostCd = 0; p.railT = .6f; p.zoomF = 0; p.roll = 0; p.thrustV = V(0, 0, 0); p.inRound = true; p.lastHit = -1; p.lastHitT = -99; p.airJumped = p.jet = false; p.upV = V(0, 1, 0); p.fuel = 1; p.home = -1; p.fistS = 0; p.guard = false; p.guardF = p.fistGo = 0; if (mode == MODE_CAGE) cageOf[i] = cageNear(p.pos); /* whichever cage you were put in is yours */ if (mode == MODE_LOT) p.weapon = W_MP5; if (mode == MODE_DARK) p.weapon = W_REVOLVER; if (mode == MODE_MOON) moonPlace(i, yaw); if (mode == MODE_JUNGLE) { p.grounded = false; p.airF = 1; p.pitch = -.5f; } /* canopy: you start in the air, looking down */ if (ctf) ctfLoadout(i); }
    void spawnOwned(int i) { vec3 p = pickSpawn(i); float y = mode == MODE_SKI ? PI : rnd(-PI, PI); if (mode == MODE_FIST) y = yawOf(V(p.x - FIST_C, 0, p.z - FIST_C)); /* backs to each other */ if (mode == MODE_CAGE) y = yawOf(V(CAGE_C - p.x, 0, CAGE_C - p.z)); /* everyone facing the middle, and each other */ if (mode == MODE_DARK) y = yawOf(V(DARK_C - p.x, 0, DARK_C - p.z)); if (mode == MODE_RING) y = yawOf(V(RING_C - p.x, 0, RING_C - p.z)); if (ctf) { vec3 d = delta(V(128, 0, 128), p); y = yawOf(V(d.x, 0, d.z)); } if (mode == MODE_TOWER) { vec3 d = delta(towerC, p); y = yawOf(V(d.x, 0, d.z)); } if (mode == MODE_TRAIN) y = (slotOf(i) & 1) ? 0 : PI; if (mode == MODE_LOT) { vec3 d = delta(p, V(LOT_C, 0, LOT_C)); y = yawOf(V(d.x, 0, d.z)); }   // poplot: a ring, everyone facing out
        doSpawn(i, p, y); Msg m; m.w8(E_SPAWN); m.w8(i); m.wv(p); m.wf(y); m.w16(roundNo); emitEvent(m, -1); }
    bool mine(int i) const { return i == me || (pl[i].bot && role != R_CLIENT); }

    // ---------------------------------------------------------------- gore: blood, ragdolls, gibs. All of it is local decoration
    void noteBlast(vec3 at) { blastAt[blastN] = at; blastT[blastN] = now; blastN = (blastN + 1) % 6; }
    void blood(vec3 at, vec3 dir, int n, float spread) {   // chunky red pixels that arc, land and stay a while
        for (int i = 0; i < n; i++) { Part q = {}; q.p = at + V(rnd(-.12f, .12f), rnd(-.2f, .2f), rnd(-.12f, .12f)); vec3 r = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); q.v = dir * rnd(.3f, 1.1f) + r * (rnd(.5f, 3) * spread) + V(0, rnd(0, 2.5f), 0);
            q.life = rnd(2.5f, 6); q.size = rnd(.03f, .075f); q.grav = spacey() ? 0.0f : 9.81f; float s = rnd(.65f, 1.1f); q.col = V(.40f, .025f, .02f) * s; q.a = 1; q.heat = .8f; q.chunky = true; parts.push_back(q); }
    }
    void ragInit(Rag& r, const Player& p, vec3 push, float spin) {
        static const vec3 L[RAG_N] = { V(0,.92f,0), V(0,1.52f,0), V(0,1.76f,-.02f), V(-.095f,.88f,0), V(-.11f,.47f,-.03f), V(-.12f,.05f,0), V(.095f,.88f,0), V(.11f,.47f,-.03f), V(.12f,.05f,0),
            V(-.215f,1.40f,0), V(-.26f,1.13f,-.02f), V(-.27f,.86f,-.06f), V(.215f,1.40f,0), V(.26f,1.13f,-.02f), V(.27f,.86f,-.06f) };
        static const float W[RAG_N] = { .6f, 1, 1.1f, .5f, .3f, .15f, .5f, .3f, .15f, .95f, .8f, .7f, .95f, .8f, .7f };   // how hard a bullet shoves each point: high and hard, the legs stay put
        for (int b = 0; b < RAG_B; b++) r.rest[b] = len(L[RAG_BONE[b][1]] - L[RAG_BONE[b][0]]);
        Xf R = xfLook(p.pos, p.yaw, 0); bool prone = p.stanceF > 1.5f, blast = spin > 3; const float h = 1 / 120.0f;
        for (int i = 0; i < RAG_N; i++) { vec3 q = L[i]; if (prone) { vec3 e = q - V(0, .92f, 0); q = V(q.x, .14f + e.z * .5f, -e.y); } else if (p.stanceF > .5f) q.y = q.y * .72f + .04f;
            r.p[i] = mul(R, q); vec3 v = p.vel * .8f + push * (blast ? rnd(.75f, 1.2f) : W[i]) + V(rnd(-1, 1), rnd(-.3f, 1), rnd(-1, 1)) * (spin * .3f); r.o[i] = r.p[i] - v * h; }
        r.still = r.orbit = 0; r.on = true;
    }
    void ragStep(Rag& r, float dt) {
        if (r.still > 1.2f || r.p[0].y < -160) return; int n = clampf(ceilf(dt * 120), 1, 4); float h = dt / n, mv = 0;
        float gz = spacey() ? 0.0f : 9.81f;   // the cube has no down: the dead drift
        for (int s = 0; s < n; s++) {
            if (r.orbit > 0 && !orbs.empty()) {   // catapulted off the moon: up to its height, then round and round it, tumbling
                vec3 m = V(0, 0, 0), v = V(0, 0, 0); for (int i = 0; i < RAG_N; i++) { m += r.p[i] * (1.0f / RAG_N); v += (r.p[i] - r.o[i]) * (1 / (h * RAG_N)); } vec3 d = dlt(m, orbs[0].c); float L = tmax(len(d), 1.0f); vec3 u = d * (1 / L), vt = v - u * dot(v, u); float sp = len(vt); vec3 go = sp > .3f ? vt * (1 / sp) : norm(cross(u, V(.3f, 1, .2f)));
                vec3 a = u * ((orbs[0].r + r.orbit - L) * 1.6f - dot(v, u) * 1.5f - sp * sp / L) + go * ((10 - sp) * 1.2f); for (int i = 0; i < RAG_N; i++) r.p[i] += a * (h * h); r.still = 0; }
            for (int i = 0; i < RAG_N; i++) { bool goo = mode == MODE_FIST && r.p[i].y < -.05f; /* in the acid: thick, and slow to sink */ vec3 v = (r.p[i] - r.o[i]) * (goo ? .88f : .998f); r.o[i] = r.p[i]; r.p[i] = r.p[i] + v + V(0, (goo ? -gz * .12f : -gz) * h * h, 0); }
            for (int it = 0; it < 6; it++) for (int b = 0; b < RAG_B; b++) { int a = RAG_BONE[b][0], c = RAG_BONE[b][1]; vec3 d = r.p[c] - r.p[a]; float l = len(d), want = r.rest[b]; if (b >= 24) { want *= .6f; if (l >= want) continue; } if (l < 1e-5f) continue; vec3 k = d * ((l - want) / l * .5f); r.p[a] = r.p[a] + k; r.p[c] = r.p[c] - k; }
            for (int i = 0; i < RAG_N; i++) {
                float rad = i == 2 ? .12f : (i == 0 || i == 1) ? .1f : .06f;
                if (mode == MODE_MOON) { vec3 pull = V(0, 0, 0); for (size_t k = 0; k < orbs.size(); k++) { vec3 d = dlt(r.p[i], orbs[k].c); float L = len(d), R = orbs[k].r + rad; if (r.orbit <= 0 && L > 1e-4f) pull = pull - d * (T(T_O_GRAV) * .8f / L);   // the moon pulls the dead down too, and they lie on it
                        if (L < R && L > 1e-4f) { vec3 nn = d * (1 / L); r.p[i] = r.p[i] + nn * (R - L); vec3 v = r.p[i] - r.o[i]; float vn = dot(v, nn); vec3 vt = v - nn * vn; r.o[i] = r.p[i] - vt * .55f - nn * (vn < 0 ? vn * -.15f : vn); } }
                    r.p[i] = r.p[i] + pull * (h * h); continue; }
                vec3 c = canon(r.p[i]), c0 = c; world.collide(c, rad); r.p[i] = r.p[i] + (c - c0);
                float fl = world.floorAt(c + V(0, .3f, 0)); if (r.p[i].y < fl + rad) { r.p[i].y = fl + rad; float fx = r.p[i].x - r.o[i].x, fz = r.p[i].z - r.o[i].z; r.o[i].x = r.p[i].x - fx * .55f; r.o[i].z = r.p[i].z - fz * .55f; float vy = r.p[i].y - r.o[i].y; if (vy < 0) r.o[i].y = r.p[i].y + vy * .15f; }
            }
        }
        for (int i = 0; i < RAG_N; i++) mv += len(r.p[i] - r.o[i]); if (mv / n < .004f) r.still += dt; else r.still = 0;
    }
    void gibBurst(const Player& p, vec3 push, int who) {   // torn apart: a skull, the limbs, loose bones, and a lot of blood
        static const int M[13] = { M_SKULL, M_UARM, M_UARM, M_LARM, M_LARM, M_THIGH, M_THIGH, M_SHIN, M_SHIN, M_BONE, M_BONE, M_BONE, M_BONE };
        static const float Y[13] = { 1.7f, 1.35f, 1.35f, 1.1f, 1.1f, .75f, .75f, .35f, .35f, 1.2f, 1.0f, .9f, 1.3f };
        for (int i = 0; i < 13; i++) { Gib g = {}; g.mesh = M[i]; g.who = who; g.p = p.pos + V(rnd(-.25f, .25f), Y[i], rnd(-.25f, .25f)); vec3 r = norm(V(rnd(-1, 1), rnd(-.2f, 1), rnd(-1, 1)));
            g.v = p.vel * .5f + push * rnd(.5f, 1.25f) + r * rnd(2.5f, 7) + V(0, rnd(1, 4), 0); g.w = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))) * rnd(5, 16); g.m = xfLook(V(0, 0, 0), rnd(-PI, PI), rnd(-1.5f, 1.5f)); g.bleed = rnd(1.2f, 2.8f); if (gibs.size() >= 90) gibs.erase(gibs.begin()); gibs.push_back(g); }
    }
    void gibStep(float dt) {
        for (size_t i = 0; i < gibs.size();) { Gib& g = gibs[i]; g.age += dt; if (g.age > 40 || g.p.y < -160) { gibs.erase(gibs.begin() + i); continue; }
            if (!g.rest) { g.v.y -= (spacey() ? 0.0f : 9.81f) * dt; if (mode == MODE_MOON) { g.v = g.v + moonPull(g.p) * dt; int hm = -1; vec3 nn; if (moonHit(g.p, .08f, hm, nn)) { float vn = dot(g.v, nn); if (vn < 0) g.v = (g.v - nn * vn * 1.3f) * .6f; g.w = g.w * .7f; } } g.p = g.p + g.v * dt; float wl = len(g.w); if (wl > 1e-3f) { vec3 ax = g.w * (1 / wl); float a = wl * dt; g.m.x = rotAxis(g.m.x, ax, a); g.m.y = rotAxis(g.m.y, ax, a); g.m.z = rotAxis(g.m.z, ax, a); }
                float fl = world.floorAt(canon(g.p) + V(0, .3f, 0)) + .06f; if (g.p.y < fl) { g.p.y = fl; if (g.v.y < -1.5f) { g.v.y = -g.v.y * .3f; g.v.x *= .6f; g.v.z *= .6f; g.w = g.w * .6f; } else { g.v.y = 0; float k = expf(-7 * dt); g.v.x *= k; g.v.z *= k; g.w = g.w * k; if (len(g.v) < .15f) g.rest = true; } }
                if (g.bleed > 0 && (g.bleed -= dt) > 0 && rnd() < dt * 40) { Part q = {}; q.p = g.p; q.v = g.v * .2f + V(rnd(-.4f, .4f), rnd(0, .6f), rnd(-.4f, .4f)); q.life = rnd(2.5f, 5); q.size = rnd(.03f, .06f); q.grav = spacey() ? 0.0f : 9.81f; q.col = V(.38f, .025f, .02f) * rnd(.7f, 1.05f); q.a = 1; q.heat = .8f; q.chunky = true; parts.push_back(q); } }
            i++; }
    }
    void applyKill(int v, int k, int weapon, vec3 dir, float dist) {
        if (v < 0 || v >= MAXP || !pl[v].used || !pl[v].alive) return; Player& p = pl[v]; p.alive = false; p.scoped = p.aiming = false; p.respawnT = RESPAWN; p.deathDir = norm(V(dir.x, 0, dir.z)); p.deadT = 0; p.deaths++;
        if (k >= 0 && k < MAXP && pl[k].used) { if (k != v) { pl[k].kills++; pl[k].rkills++; } }
        vec3 at = p.pos + V(0, eyeHeight(p.stanceF) * 0.8f, 0);
        // blasts throw the body: away from the nearest fresh explosion or strike, and now and then tear it apart
        bool blast = weapon == C_DRONE || weapon == C_LIGHTNING || weapon == C_GREN || weapon == C_ROCKET; vec3 push = V(dir.x, 0, dir.z) * (weapon == W_RIFLE ? 3.2f : 2.2f) + V(0, .4f, 0); float spin = 1.5f;
        if (blast) { vec3 away = V(rnd(-1, 1), 0, rnd(-1, 1)); float bd = 1e9f; for (int b = 0; b < 6; b++) if (now - blastT[b] < 1.5f) { vec3 e = delta(p.pos + V(0, .9f, 0), blastAt[b]); float l = len(e); if (l < bd) { bd = l; away = e; } }
            away.y = 0; away = len(away) > .01f ? norm(away) : V(1, 0, 0); push = away * (weapon == C_LIGHTNING ? 6.5f : 10.0f) + V(0, weapon == C_LIGHTNING ? 7.5f : 6.0f, 0); spin = 5; p.deathDir = away; }
        u32 gh = (u32)v * 2654435761u ^ (u32)p.deaths * 40503u; gh ^= gh >> 13; gh *= 0x5bd1e995u; gh ^= gh >> 15;   // the same roll on every machine
        bool gib = blast && (gh % 100) < 22;
        if (weapon == C_TRAIN) { push = V(p.vel.x * .5f, 2.5f, TRAIN_SPEED * .9f); spin = 7; p.deathDir = V(0, 0, 1); gib = (gh % 100) < 30; }   // hit the desert at 80 km/h: flung away down the line, now and then in pieces
        if (weapon == C_SNOWBALL) { push = V(rnd(-3, 3), 6, 18); spin = 7; p.deathDir = V(0, 0, 1); gib = (gh % 100) < 35; sound(S_THUD, at, 2.0f, 30, .5f); if (v == me) shake = 2; }   // bowled off down the hill
        if (weapon == C_SHOT) { push = V(rnd(-3, 3), 2.5f, rnd(-3, 3)); spin = 2.5f; sound(S_ZAP, at, .9f, 16, 1.3f); if (v == me) shake = 1.4f; Flash fl = { at, 0, .8f }; flashes.push_back(fl); }   // panoptik: one touch
        if (weapon == C_LAVA) { sound(S_SIZZLE, at, 1.5f, 30, .6f); for (int q = 0; q < 40; q++) { Part e = {}; e.p = p.pos + V(rnd(-.5f, .5f), .2f, rnd(-.5f, .5f)); e.v = V(rnd(-4, 4), rnd(3, 10), rnd(-4, 4)); e.life = rnd(.5f, 1.4f); e.size = .06f; e.grav = 9.81f; e.col = V(1.7f, .7f, .15f); e.add = 1; e.a = 1; e.heat = 1; e.kind = 3; parts.push_back(e); } }
        if (mode == MODE_MOON) { bool up = weapon == C_ORBIT; at = p.pos; push = up ? dir * 9.0f + p.upV * 21.0f : dir * 5.0f + p.upV * 1.5f; spin = up ? 5.0f : 1.5f; p.deathDir = norm(dir);   // a frisbee: knocked off your feet, or, on the way up, off the moon
            sound(S_POP, at, 1.2f, 16, up ? .5f : .8f); if (up) { sound(S_BOOM, at, .8f, 24, 1.5f); sound(S_DASH, at, 1.3f, 24, .45f); if (v == me) shake = 2.2f; for (int q = 0; q < 26; q++) { Part w = {}; vec3 r = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); r = r - p.upV * dot(r, p.upV); w.p = p.pos - p.upV * .8f; w.v = norm(r) * rnd(2, 6) + p.upV * rnd(0, 1.5f); w.life = rnd(.5f, 1.1f); w.size = .12f; w.grow = 1.2f; w.col = V(.78f, .76f, .74f); w.a = .5f; w.heat = .2f; parts.push_back(w); } } }   // a ring of dust where you left the ground
        else if (mode == MODE_POTARK) { push = dir * 4.0f; p.deathDir = norm(dir); Flash fl = { at, 0, 1.2f }; flashes.push_back(fl); gib = true; push = dir * 6.0f; }   // a rail: every kill blows the body apart, the pieces drifting off down the shot
        else if (weapon == W_RIFLE && mode == MODE_SKI) gib = (gh % 100) < 12;
        if (gib) { if (mode == MODE_POTARK) { Player q = p; q.pos = p.pos - V(0, .9f, 0); gibBurst(q, push, v); } else gibBurst(p, push, v); }   /* potark's men are stored by their middle, not their feet */
        else { Corpse c; c.pl = p; if (mode == MODE_SKI) { c.pl.vel = untilt(p.vel); push = push + untilt(p.vel) * .3f; } if (mode == MODE_POTARK) c.pl.pos = p.pos - V(0, .9f, 0); vec3 bodyUp = p.upV; if (mode == MODE_MOON) { c.pl.pos = p.pos - bodyUp * .9f; c.pl.yaw = 0; c.pl.vel = p.vel; } c.age = 0; c.who = v; ragInit(c.rag, c.pl, push, spin); if (weapon == C_ORBIT) c.rag.orbit = 6.0f + (gh >> 8) % 6;
            if (mode == MODE_MOON) { Xf B; B.y = norm(bodyUp); B.x = norm(p.ori.x - B.y * dot(p.ori.x, B.y)); B.z = cross(B.x, B.y); vec3 o = c.pl.pos; for (int q = 0; q < RAG_N; q++) { vec3 a = rot(B, c.rag.p[q] - o), vv = c.rag.p[q] - c.rag.o[q]; c.rag.p[q] = o + a; c.rag.o[q] = o + a - vv; } }   /* stood up off the moon, not the world */ if (corpses.size() >= 24) corpses.erase(corpses.begin()); corpses.push_back(c); }
        if (mode == MODE_FIST && weapon == C_ACID) fistSplash(p.pos, true); else if (weapon == C_VOID) voidGulp(p.pos); else   /* the acid keeps the blood, and so does the void */
        blood(at, blast ? push * .4f : dir * 3.5f, gib ? 160 : blast ? 50 : 34, gib ? 1.6f : .8f);
        sound(S_FLESH, at, 1.0f, 10); Feed f = {}; snprintf(f.a, 16, "%s", k >= 0 && k < MAXP ? pl[k].name : "?"); snprintf(f.b, 16, "%s", p.name); f.weapon = weapon; f.dist = dist; f.mine = (k == me || v == me); if (feed.size() > 5) feed.erase(feed.begin()); feed.push_back(f);
        if (k == me && v != me) { hitMark = 1; lastKillDist = dist; statHits++; if (au) au->ui(S_KILL, 0.35f); } if (v == me) { killer = k >= 0 && k < MAXP ? k : -1; killCause = weapon; killedDist = dist; if (au) au->ui(S_DEATH, 0.7f); }
        p.hooked = p.flying = p.reeling = false; causeN[weapon < C_COUNT ? weapon : 0]++; LOG("kill: %s -> %s, %s, %.0f m, at %.1f s", f.a, f.b, CAUSE_NAME[weapon < C_COUNT ? weapon : 0], dist, now);
    }
    void hostKill(int v, int k, int weapon, vec3 dir, float dist) { if (v < 0 || v >= MAXP || !pl[v].used || !pl[v].alive || phase) return; applyKill(v, k, weapon, dir, dist); Msg m; m.w8(E_KILL); m.w8(v); m.w8(k); m.w8(weapon); m.wv(dir); m.wf(dist); m.w16(roundNo); emitEvent(m, -1); }
    void resetRound() { clearMatch(); for (int i = 0; i < MAXP; i++) if (pl[i].used) { pl[i].kills = pl[i].deaths = 0; pl[i].alive = false; pl[i].respawnT = 0.3f + rnd() * 0.5f; } }

    // ---------------------------------------------------------------- shooting
    void muzzleOf(const Player& p, int idx, vec3& m, vec3& dir) const { dir = dirFrom(p.yaw, p.pitch); vec3 r = V(cosf(p.yaw), 0, sinf(p.yaw)), u = cross(r, dir); bool mid = p.scoped || p.aiming; m = eye(p) + r * (mid ? 0.0f : 0.14f) - u * (mid ? (p.weapon == W_RIFLE ? 0.09f : 0.03f) : 0.13f) + dir * (p.weapon == W_RIFLE ? 1.0f : 0.6f); (void)idx; }
    void spawnBullet(int owner, int weapon, vec3 from, vec3 dir, bool auth) {
        Player& p = pl[owner]; Bullet b; memset((void*)&b, 0, sizeof b); b.pos = from; b.vel = dir * WPN[weapon].v0; b.owner = owner; b.weapon = weapon; b.live = true; b.auth = auth; b.heard = owner == me; vec3 mz, md; muzzleOf(p, owner, mz, md); b.visOff = delta(mz, from); b.path[0].p = from + b.visOff; b.path[0].t = 0; b.np = 1; if (bullets.size() < 400) bullets.push_back(b);
        p.heat = tmin(1.0f, p.heat + (weapon == W_RIFLE ? 0.34f : 0.12f)); p.kickAnim = 1; if (weapon == W_RIFLE) p.boltT = 0.95f; p.bloom = tmin(2.5f, p.bloom + (weapon == W_PISTOL ? 0.55f : weapon == W_MP5 ? 0.22f : 0)); Flash f = { from + b.visOff, 0, weapon == W_RIFLE ? 1.0f : 0.9f }; if (mode == MODE_DARK) { float t = world.trace(from, b.visOff * 1.3f, false, 0); if (t <= 1) f.p = from + b.visOff * (tmax(0.0f, t * 1.3f - .3f)); } /* blackout: never let the light end up inside a wall */ flashes.push_back(f);
        for (int i = 0; i < 7; i++) { Part q = {}; q.p = from + b.visOff; q.v = dir * rnd(1, 5) + V(rnd(-.5f, .5f), rnd(0, .6f), rnd(-.5f, .5f)); q.life = rnd(.5f, 1.3f); q.size = .06f; q.grow = .5f; q.grav = -.25f; q.col = V(.46f, .46f, .44f); q.a = .16f; q.heat = .3f; parts.push_back(q); }
        if (owner == me) { if (au) { au->ui(weapon == W_RIFLE ? S_RIFLE : S_PISTOL, weapon == W_RIFLE ? 1.0f : 0.95f, rnd(.97f, 1.03f)); if (weapon == W_RIFLE) au->add(S_BOLT, .22f, .3f, .8f, 1, 0.38f); } } else sound(weapon == W_RIFLE ? S_RIFLE : S_PISTOL, from, weapon == W_RIFLE ? 1.4f : 1.25f, weapon == W_RIFLE ? 70.0f : 60.0f, rnd(.95f, 1.05f));
        if (role != R_CLIENT && mode != MODE_LOT) for (int i = 0; i < MAXP; i++) if (i != owner && pl[i].used && pl[i].alive && (pl[i].bot || (i == me && autoplay))) { if (mode == MODE_DARK) darkHear(i, owner, from); else botHear(i, owner, from, weapon); }
    }
    bool holdFire(int i) const { return pl[i].bot && TB(T_BOT_PEACE); }   // debug: bots never pull the trigger
    bool tryFire(int i, float sway) {
        Player& p = pl[i]; if (holdFire(i) || !p.alive || now < p.nextFire || p.reloadT > 0 || p.switchT > 0 || phase) return false; int w = p.weapon; if (p.ammo[w] <= 0) { if (i == me && au) au->ui(S_DRY, 0.4f); p.nextFire = now + 0.25f; startReload(i); return false; }
        if (mode != MODE_SKI) p.ammo[w]--; p.nextFire = now + (mode == MODE_SKI ? T(T_S_BOLT) : mode == MODE_LOT ? T(T_L_RATE) : WPN[w].interval);   /* skiibal: never runs dry */ float sp = p.scoped && w == W_RIFLE ? 0.00015f : WPN[w].hip * (p.stanceF > 0.8f ? 0.6f : 1.0f) + len(V(p.vel.x, 0, p.vel.z)) * 0.0035f; if (p.aiming) sp *= 0.3f; if (!p.grounded) sp += 0.03f; if (w == W_PISTOL || w == W_MP5) sp += p.bloom * 0.02f;
        (void)sp; float yaw = p.yaw, pit = p.pitch + (w == W_RIFLE ? bal.zero : 0);   /* no spread: every shot goes exactly down the crosshair, moving or not */ (void)sway; vec3 d = dirFrom(yaw, pit), e = eye(p); if (mode == MODE_SKI) d = untilt(d); if (w == W_RIFLE && p.scoped && mode != MODE_SKI) { d = dirFrom(p.yaw, p.pitch); hitscan(i, e, d); } else spawnBullet(i, w, e, d, true); if (i == me) statShots++;
        Msg m; m.w8(E_FIRE); m.w8(i); m.w8(w); m.wv(e); m.wv(d); emitEvent(m, -1); return true;
    }
    // the rifle fired through the scope: hitscan, dead straight down the crosshair, no drop. A spent tracer is left along the line
    void hitscan(int i, vec3 e, vec3 d) {
        size_t n0 = bullets.size(); spawnBullet(i, W_RIFLE, e, d, false);
        const float R = 450; bool ground = false; float t = world.trace(e, d * R, false, 0), L = t <= 1 ? t * R : R; if (t <= 1) world.trace(e, d * R, false, &ground); int who = -1;
        for (float s = 0; s < L && who < 0; s += 15) { float seg = tmin(15.0f, L - s), bt = 1; int w = hitPlayer(canon(e + d * s), d * seg, i, bt); if (w >= 0) { who = w; L = s + seg * bt; } }
        vec3 end = e + d * L; if (bullets.size() > n0) { Bullet& b = bullets.back(); b.live = false; b.pos = canon(end); b.dist = L; b.path[1].p = end; b.path[1].t = 0; b.np = 2; }
        if (who >= 0) { if (role == R_CLIENT) { if (i == me) { Msg m; m.w8(E_HIT); m.w8(who); m.w8(W_RIFLE); m.wv(d); m.wf(L); m.w16(roundNo); emitEvent(m, -1); } } else if (ctf) ctfDamage(who, i, WDMG[W_RIFLE], W_RIFLE, d); else hostKill(who, i, W_RIFLE, d, L); }
        else if (t <= 1 && L < R) impact(canon(end), d, ground);
    }
    void startReload(int i) { Player& p = pl[i]; int w = p.weapon; if (p.reloadT > 0 || p.switchT > 0 || p.ammo[w] >= WPN[w].mag) return; p.reloadT = WPN[w].reload; p.scoped = false; if (i == me && au) { au->ui(S_MAGOUT, 0.35f); au->add(S_MAGIN, .3f, .3f, .9f, 1, WPN[w].reload * 0.62f); if (w == W_RIFLE) au->add(S_BOLT, .22f, .28f, .8f, 1, WPN[w].reload * 0.76f); } else sound(S_MAGOUT, p.pos, .3f, 4); }

    // Body as a capsule plus a head. Prone bodies lie along the ground behind the eyes.
    void hull(const Player& p, vec3& a, vec3& b, float& r, vec3& head, float& hr) const {
        float s = p.stanceF; vec3 f = dirFrom(p.yaw, 0); head = eye(p) + V(0, 0.04f, 0); hr = 0.155f; r = 0.25f;
        if (s <= 1) { a = p.pos + V(0, 0.26f, 0); b = p.pos + V(0, lerpf(1.34f, 0.82f, s), 0); }
        else { float t = s - 1; vec3 tail = p.pos - f * 1.35f; tail.y = (!world.isl.empty() ? p.pos.y : world.height(tail.x, tail.z)) + 0.2f; a = mix(p.pos + V(0, 0.26f, 0), tail, t); b = mix(p.pos + V(0, 0.82f, 0), p.pos - f * 0.2f + V(0, 0.24f, 0), t); r = lerpf(0.25f, 0.22f, t); }
    }
    static float segSeg(vec3 p, vec3 d, vec3 a, vec3 b, float& t) {   // closest distance between p..p+d and a..b, t along the first
        vec3 e = b - a, w = p - a; float A = dot(d, d), E = dot(e, e), F = dot(e, w), C = dot(d, w), B = dot(d, e), den = A * E - B * B, s; t = den > 1e-9f ? clampf((B * F - C * E) / den, 0, 1) : 0; s = E > 1e-9f ? (B * t + F) / E : 0; if (s < 0) { s = 0; t = A > 1e-9f ? clampf(-C / A, 0, 1) : 0; } else if (s > 1) { s = 1; t = A > 1e-9f ? clampf((B - C) / A, 0, 1) : 0; } return len(p + d * t - (a + e * s));
    }
    int hitPlayer(vec3 p, vec3 d, int skip, float& bestT) const {
        int who = -1; for (int i = 0; i < MAXP; i++) { const Player& q = pl[i]; if (i == skip || !q.used || !q.alive) continue; vec3 rel = delta(q.pos, p); if (dot(rel, rel) > 400) continue; vec3 a, b, h; float r, hr; hull(q, a, b, r, h, hr); vec3 sh = p + rel - q.pos; a += sh; b += sh; h += sh; float t;
            if (segSeg(p, d, a, b, t) < r && t < bestT) { bestT = t; who = i; } if (segSeg(p, d, h, h + V(0, 0.001f, 0), t) < hr && t < bestT) { bestT = t; who = i; } } return who;
    }
    void impact(vec3 p, vec3 dir, bool ground) {
        bool ice = world.map == MAP_FROST; vec3 n = ground ? (!world.isl.empty() ? -dir : world.normal(p.x, p.z)) : -dir; for (int i = 0; i < 14; i++) { Part q = {}; q.p = p + n * 0.05f; q.v = n * rnd(1, 5) + V(rnd(-1.5f, 1.5f), rnd(0, 2), rnd(-1.5f, 1.5f)); q.life = rnd(.35f, 1.0f); q.size = rnd(.03f, .09f); q.grow = .45f; q.grav = 6; q.col = ice ? V(.55f, .62f, .70f) : ground ? V(.12f, .11f, .095f) : V(.28f, .28f, .27f); q.a = .7f; q.heat = .2f; parts.push_back(q); }
        for (int i = 0; i < 5; i++) { Part q = {}; q.p = p + n * 0.05f; q.v = n * rnd(2, 7) + V(rnd(-3, 3), rnd(0, 3), rnd(-3, 3)); q.life = rnd(.1f, .4f); q.size = .018f; q.grav = 9; q.col = V(1, .62f, .25f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); } sound(ground ? S_THUD : S_STONE, p, .6f, 8, rnd(.85f, 1.15f));
    }
    void stepBullets(float dt) {
        for (size_t i = 0; i < bullets.size();) {
            Bullet& b = bullets[i]; if (!b.live) { b.deadAge += dt; if (b.deadAge > 1.4f) { bullets[i] = bullets.back(); bullets.pop_back(); continue; } i++; continue; }
            vec3 was = b.pos; float left = dt; while (left > 1e-6f && b.live) {
                float h = tmin(left, 1.0f / 240); left -= h; vec3 p0 = b.pos; Ballistics::step(b.pos, b.vel, WPN[b.weapon].drag, h); b.age += h; vec3 d = b.pos - p0; float L = len(d), t = world.trace(p0, d, false, 0), bt = tmin(t, 1.0f); bool ground = false; if (t <= 1) world.trace(p0, d, false, &ground);
                int v = hitPlayer(p0, d, b.owner, bt); vec3 dir = d * (1 / tmax(L, 1e-6f));
                int dh = -1; float dt_ = bt; for (size_t k = 0; k < drones.size(); k++) { vec3 q = p0 + delta(drones[k].pos, p0); float tt; if (segSeg(p0, d, q, q + V(0, .001f, 0), tt) < .42f && tt < dt_) { dt_ = tt; dh = (int)k; } }
                if (dh >= 0) { b.pos = p0 + d * dt_; b.dist += L * dt_; b.live = false; int id = drones[dh].id; impact(b.pos, dir, false); if (b.auth) { if (role == R_CLIENT) { Msg m; m.w8(E_DRONEHIT); m.w8(id); emitEvent(m, -1); } else boom(dh, 1); } break; }
                if (!b.heard && pl[me].alive) { float ct; vec3 e = p0 + delta(eye(pl[me]), p0); float cd = segSeg(p0, d, e, e + V(0, .001f, 0), ct); if (cd < 9 && ct > 0 && ct < 1) { b.heard = true; vec3 at = p0 + d * ct; if (len(b.vel) > 343) sound(S_CRACK, at, 1.5f, 6, rnd(.9f, 1.1f)); else sound(S_WHIZ, at, 1.0f, 4, rnd(.9f, 1.1f)); if (cd < 2.5f && mode != MODE_LOT) shake = tmax(shake, .5f); } }
                if (v >= 0 || t <= 1) { float ft = v >= 0 ? bt : t; b.pos = p0 + d * ft; b.dist += L * ft; b.live = false; if (v >= 0) { if (mode == MODE_LOT) lotShove(v, b.owner, b.pos, dir); else if (b.auth) { if (role == R_CLIENT) { Msg m; m.w8(E_HIT); m.w8(v); m.w8(b.weapon); m.wv(dir); m.wf(b.dist); m.w16(roundNo); emitEvent(m, -1); } else if (ctf) ctfDamage(v, b.owner, WDMG[b.weapon & 3], wcause(b.weapon), dir); else hostKill(v, b.owner, wcause(b.weapon), dir, b.dist); } } else impact(b.pos, dir, ground); }
                else b.dist += L;
                if (b.dist > (mode == MODE_LOT ? 140.0f : 450.0f) || b.pos.y < -80) b.live = false;
            }
            if (mode == MODE_LOT && b.auth) lotBullet(b.owner, was, b.pos);   // poplot: every balloon along the way pops
            vec3 vis = b.pos + b.visOff * tmax(0.0f, 1 - b.dist / 30); if (b.np < 72 && (len(vis - b.path[b.np - 1].p) > 7 || !b.live)) { b.path[b.np].p = vis; b.path[b.np].t = b.age; b.np++; } i++;
        }
    }

    // ---------------------------------------------------------------- movement
    void move(int i, const Cmd& c, float dt) {
        Player& p = pl[i]; p.yaw = wrapAngle(c.yaw); p.pitch = clampf(c.pitch, -1.5f, 1.5f); p.stance = c.stance; p.stanceF = approach(p.stanceF, (float)c.stance, dt * (c.stance == 2 || p.stanceF > 1 ? 2.0f : 4.0f));
        if (c.weapon != p.weapon && p.switchT <= 0) { p.weapon = c.weapon; p.switchT = 0.42f; p.reloadT = 0; p.scoped = false; p.nextFire = tmax(p.nextFire, now + 0.4f); if (i == me && au) au->ui(S_MAGIN, .2f, 1.3f); }
        p.switchT = tmax(0.0f, p.switchT - dt); if (p.reloadT > 0) { p.reloadT -= dt; if (p.reloadT <= 0) { p.reloadT = 0; p.ammo[p.weapon] = WPN[p.weapon].mag; } } if (c.reload) startReload(i);
        bool sc = c.scope && p.weapon == W_RIFLE && p.switchT <= 0 && p.reloadT <= 0 && !(c.sprint && c.fwd > 0 && c.stance == 0 && !p.scoped); if (sc && !p.scoped && i == me && au) au->ui(S_SCOPE, 0.3f); p.scoped = sc;
        p.aiming = c.scope && (p.weapon == W_PISTOL || p.weapon == W_REVOLVER || p.weapon == W_MP5) && p.switchT <= 0 && p.reloadT <= 0 && !(c.sprint && c.fwd > 0 && c.stance == 0 && !p.aiming);
        bool sprint = c.sprint && c.fwd > 0.1f && c.stance == 0 && !p.scoped && !p.aiming; float sp = p.stanceF > 1 ? lerpf(2.1f, 0.9f, p.stanceF - 1) : lerpf(sprint ? T(T_M_WALK) * 1.535f : T(T_M_WALK), 2.1f, p.stanceF); if (p.scoped) sp *= 0.45f; if (p.aiming) sp *= 0.65f;
        if (ctf) { if (p.cls == CL_TANK) sp = tmin(sp, 6.0f); if (p.chargeT > 0) sp *= 1.7f; }   /* the tank plods; a charged scout flies */
        vec3 f = dirFrom(p.yaw, 0), r = V(cosf(p.yaw), 0, sinf(p.yaw)), w = f * c.fwd + r * c.side; float wl = len(w); if (wl > 1) w = w * (1 / wl); w = w * sp;
        const bool isles = !world.isl.empty(), ice = isles && mode != MODE_RING; /* bullseye's pads are islands too, but not slippery ones */ vec3 n = world.surfNormal(p.pos + V(0, .2f, 0)); float snag = world.wireNear(p.pos); if (snag > 0) w = w * (1 - .75f * snag);
        bool skiStart = c.ski && !p.skiing; p.skiing = c.ski; /* nothing takes your skis off: not the rope, not the scope */ float hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z);
        // shift, Tribes style: press it slow and you dash forward onto your skis, hold it and you ski. space jumps
        p.dashCd -= dt; if (skiStart && p.grounded && !p.hooked && p.alive && hs < SKI_DASH && p.dashCd <= 0) {
            vec3 dd = wl > .01f ? norm(V(w.x, 0, w.z)) : f;
            float keep = tmax(0.0f, p.vel.x * dd.x + p.vel.z * dd.z), s = keep + 7.5f; p.vel.x = dd.x * s; p.vel.z = dd.z * s; p.vel.y = tmax(p.vel.y, 0.0f) + 1.8f; p.dashCd = .9f; if (i == me) { if (au) au->ui(S_DASH, .5f, rnd(.95f, 1.05f)); shake = tmax(shake, .25f); } else sound(S_DASH, p.pos, .6f, 10);
            p.grounded = false; hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z);
        }
        if (c.jump && p.grounded && !p.hooked && p.stanceF < .6f && p.alive) { p.vel.y = tmax(p.vel.y, 0.0f) + T(T_M_JUMP); p.grounded = false; if (i == me && au) au->ui(S_DASH, .18f, 1.5f); }
        if (p.bot && ice && p.grounded && !p.hooked && (wl > .01f || hs > .5f)) {   // bots don't walk off edges
            vec3 ah = p.pos + (wl > .01f ? norm(w) * 1.3f : V(0, 0, 0)) + V(p.vel.x, 0, p.vel.z) * .45f; if (world.below(ah + V(0, .5f, 0)) < p.pos.y - 2) { w = V(0, 0, 0); p.vel.x *= expf(-12 * dt); p.vel.z *= expf(-12 * dt); } }
        if (p.grounded && p.skiing) {        // skis: the slope pulls, almost nothing holds you back, you can only steer and skate a little
            p.vel.x += n.x * n.y * GRAV * 1.15f * dt; p.vel.z += n.z * n.y * GRAV * 1.15f * dt; float dr = expf(-.05f * dt); p.vel.x *= dr; p.vel.z *= dr;
            if (wl > .01f) { vec3 wd = norm(w); float along = p.vel.x * wd.x + p.vel.z * wd.z; if (along < 7.5f) { p.vel.x += wd.x * 4 * dt; p.vel.z += wd.z * 4 * dt; } if (hs > 2) { vec3 side = V(-p.vel.z / hs, 0, p.vel.x / hs); float st = (wd.x * side.x + wd.z * side.z) * hs * 1.6f * dt; p.vel.x += side.x * st; p.vel.z += side.z * st; } }
            float nh = sqrtf(n.x * n.x + n.z * n.z);
            if (n.y < .5f && nh > 1e-3f) {   // steeper than 60 degrees: the skis can't climb it. Kill the uphill part and let it shove you back down
                vec3 up = V(-n.x / nh, 0, -n.z / nh); float climb = p.vel.x * up.x + p.vel.z * up.z; if (climb > 0) { p.vel.x -= up.x * climb; p.vel.z -= up.z * climb; }
                p.vel.x -= up.x * 14 * dt; p.vel.z -= up.z * 14 * dt; p.vel.y = tmin(p.vel.y, 0.0f);
            } else p.vel.y = -(n.x * p.vel.x + n.z * p.vel.z) / tmax(n.y, .5f);   // follow the ground, so a crest or a ramp throws you
        } else if (p.grounded) {
            float up = -(n.x * w.x + n.z * w.z) / tmax(n.y, 0.2f); if (up > 0 && !ice) w = w * (1 / (1 + up * 0.14f));       // hills cost you
            float k = ice ? (p.bot ? 6.0f : 1.7f) : 11.0f; p.vel.x = damp(p.vel.x, w.x, k, dt); p.vel.z = damp(p.vel.z, w.z, k, dt);   // ice: you slide
            if (n.y < 0.62f) { p.vel.x += n.x * 14 * dt; p.vel.z += n.z * 14 * dt; }
        } else if (wl > .01f) {             // air: steer, but nothing bleeds your speed away. On the rope you can pump the swing
            vec3 wd = norm(w); float along = p.vel.x * wd.x + p.vel.z * wd.z, add = clampf((p.hooked ? 14.0f : tmax(sp, 4.0f)) - along, 0, (p.hooked ? 9.0f : 5.0f) * dt); p.vel.x += wd.x * add; p.vel.z += wd.z * add;
        }
        // the rope (hangtown's): hold to throw, it flies out, bites and yanks you toward it. Hold space to reel in hard, let go to fling off
        p.hookCd -= dt; p.reeling = p.hooked && c.reel;
        if (c.hook && !p.hooked && !p.flying && p.hookCd <= 0 && p.hookHeld <= 0 && p.alive && TB(T_M_ROPE)) { throwHook(i); p.hookHeld = p.flying ? 1.0f : .18f; }
        if (!c.hook) { if (p.hooked || p.flying) letGo(i, true); p.hookHeld = 0; } else if (!p.hooked && !p.flying) p.hookHeld = tmax(0.0f, p.hookHeld - dt);   // hold it over nothing and it keeps trying
        if (p.flying) { p.hookFly += dt; if (p.hookFly * HOOK_SPEED >= p.hookDist) { p.flying = false; p.hooked = true; vec3 d = delta(p.anchor, p.pos + V(0, 1, 0)); p.rope = tmax(2.2f, len(d)); d = norm(d); p.vel += d * 6; if (p.grounded && d.y > (p.skiing ? .5f : -.2f)) { p.vel.y = tmax(p.vel.y, 3.5f); p.grounded = false; } p.b.hookT = 0; sound(S_STONE, p.anchor, .7f, 14, 1.3f);
            for (int k = 0; k < 8; k++) { Part q = {}; q.p = p.anchor; q.v = V(rnd(-3, 3), rnd(0, 4), rnd(-3, 3)); q.life = rnd(.1f, .35f); q.size = .018f; q.grav = 9; q.col = V(1, .8f, .4f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); } } }
        if (p.hooked) { vec3 d = delta(p.anchor, p.pos + V(0, 1, 0)); float L = len(d); d = d * (1 / tmax(L, .01f)); float pull = p.reeling ? 22.0f : 4.5f, rs = p.reeling ? 16.0f : 1.5f; p.vel += d * (pull * dt);
            p.rope = tmin(p.rope, tmax(2.2f, L)); p.rope = tmax(2.2f, p.rope - rs * dt);   // the line only ever gets shorter: swing in and it takes up the slack
            if (L > p.rope) { float out = -dot(p.vel, d); if (out > 0) p.vel += d * out; float tight = tmin(L - p.rope, rs * dt * 2 + (L - p.rope) * .3f); p.vel += d * (tight * 2.0f); }
            if (p.reeling && p.grounded && d.y > (p.skiing ? .5f : .2f)) { p.vel.y = tmax(p.vel.y, 2.0f); p.grounded = false; } if (L < 2.4f && p.reeling) p.vel = p.vel * expf(-6 * dt); }
        p.vel.y -= T(T_M_GRAV) * (p.hooked ? .92f : 1.0f) * dt; float vs = len(p.vel), cap = speedCap(p); if (vs > cap) p.vel = p.vel * (cap / vs); vec3 pre = p.pos; p.pos += p.vel * dt;
        if (p.hooked) { vec3 rel = delta(p.pos + V(0, 1, 0), p.anchor); float L = len(rel); if (L > p.rope + .6f && L > 1e-3f) { vec3 u = rel * (1 / L); p.pos = p.pos - u * (L - p.rope - .6f); float vr = dot(p.vel, u); if (vr > 0) p.vel = p.vel - u * vr; } }
        if (p.hooked && c.reel && ice && len(delta(p.anchor, p.pos + V(0, 1, 0))) < 2.8f) for (size_t k = 0; k < world.isl.size(); k++) {   // reeled in to a rim: climb over it
            const Island& s = world.isl[k]; vec3 a = delta(p.anchor, s.pos); float ah = sqrtf(a.x * a.x + a.z * a.z); if (ah > s.r + .6f || a.y > .3f || a.y < -(s.h * .3f + 1.2f)) continue;
            float in = (tmin(ah, s.r) - .9f) / tmax(ah, .1f); vec3 np = s.pos + V(a.x * in, 0, a.z * in), dirIn = ah > .1f ? V(-a.x / ah, 0, -a.z / ah) : V(0, 0, 0); p.pos = canon(np); p.vel = V(p.vel.x * .3f, 0, p.vel.z * .3f) + dirIn * 2; p.hooked = false; p.grounded = true; p.hookCd = .3f; sound(S_THUD, p.pos, .5f, 6); break;
        }
        if (mode == MODE_JUNGLE && p.hooked && c.reel && len(delta(p.anchor, p.pos + V(0, 1, 0))) < 3.4f && !limbClimb(i)) p.vel = p.vel * expf(-3 * dt);   // canopy: reeled in to a branch, over the top of it
        if (p.hooked) {   // a very short line snaps off, so it never pins you in place (or drags on your skis)
            vec3 d = delta(p.anchor, p.pos + V(0, 1, 0)); float L = len(d), away = -dot(p.vel, d) / tmax(L, .01f);
            if ((L < 2.6f && !(ice && p.reeling)) || (p.grounded && L < 6 && away > .5f)) { letGo(i, false); p.hookCd = .25f; if (i == me && au) au->ui(S_MAGOUT, .2f, 1.3f); }
        }
        world.collide(p.pos, 0.34f); vec3 pn; if (isles && world.islandPush(p.pos, .34f, pn)) { float vn = dot(p.vel, pn); if (vn < 0) p.vel = p.vel - pn * vn; }
        for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].alive) { vec3 d = -delta(pl[j].pos, p.pos); float l = sqrtf(d.x * d.x + d.z * d.z); if (l < 0.6f && l > 1e-4f && fabsf(d.y) < 1.5f) { p.pos.x += d.x / l * (0.6f - l) * 0.5f; p.pos.z += d.z / l * (0.6f - l) * 0.5f; } }
        float fl = world.floorAt(p.pos + V(0, 0.2f, 0)); bool was = p.grounded;
        if (p.skiing && was) {   // skis don't climb anything steeper than 60 degrees: a rise that sharp is a wall, so stop against it instead of riding up
            vec3 mv = delta(p.pos, pre); float dh = sqrtf(mv.x * mv.x + mv.z * mv.z), rise = fl - pre.y;
            if (rise > .06f && rise > dh * 1.73f && dh > 1e-4f) { vec3 u = V(mv.x / dh, 0, mv.z / dh); float into = p.vel.x * u.x + p.vel.z * u.z; if (into > 0) { p.vel.x -= u.x * into; p.vel.z -= u.z * into; } p.pos.x = pre.x; p.pos.z = pre.z; p.pos = canon(p.pos); fl = world.floorAt(p.pos + V(0, 0.2f, 0)); }
        }
        if (p.pos.y <= fl + 0.001f || (was && p.vel.y <= 0 && p.pos.y < fl + 0.35f) || (was && p.skiing && p.pos.y < fl + 0.07f)) { if (!was && p.vel.y < -4) { sound(S_THUD, p.pos, .5f, 6); if (i == me) shake = .3f; } p.pos.y = fl; p.vel.y = 0; p.grounded = true; } else p.grounded = false;
        p.pos = canon(p.pos); anim(i, dt);
    }
    void bodyTick(Player& p, float dt) {   // what the pose needs to remember: the air, the landing, the lean. Only for the picture
        bool on = p.grounded || mode == MODE_POTARK || (p.remote && mode != MODE_MOON && p.pos.y - world.below(p.pos + V(0, .5f, 0)) < .12f); float vy = mode == MODE_MOON ? dot(p.vel, p.upV) : p.vel.y;
        if (on && p.airF > .5f && p.fallV < -2.5f) p.landF = tmax(p.landF, clampf(-p.fallV / 11, .25f, 1)); p.fallV = on ? 0.0f : tmin(vy, p.fallV);
        p.airF = damp(p.airF, on ? 0.0f : 1.0f, on ? 20.0f : 9.0f, dt); p.landF = damp(p.landF, 0, 7, dt); p.leanV = mix(p.vel, p.leanV, expf(-7 * dt));
        if (mode == MODE_MOON && p.grounded) { float s = len(p.vel); p.phase += (s > 5 ? 5 + (s - 5) * .45f : s) * dt * lerpf(3.3f, 1.9f, smooth(1.5f, 6, s)); }   // anim() is for the flat games
    }
    void anim(int i, float dt) {   // shared by local and remote bodies
        Player& p = pl[i]; float s = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z); if (spacey()) return;
        bool onGround = p.grounded || (p.remote && p.pos.y - world.below(p.pos + V(0, .5f, 0)) < .35f);
        if (p.alive && p.skiing && onGround && s > 2.5f) {   // a trail of brown dust kicked up behind the skis, thicker the faster you go
            p.skiT -= dt; while (p.skiT <= 0) { p.skiT += tmax(.012f, .06f - s * .0022f); vec3 back = V(-p.vel.x / s, 0, -p.vel.z / s), side = V(-back.z, 0, back.x);
                for (int k = 0; k < 2; k++) { Part q = {}; float sd = (k ? .16f : -.16f) + rnd(-.06f, .06f); q.p = p.pos + side * sd + back * rnd(0, .3f) + V(0, .06f, 0); q.v = back * (s * rnd(.08f, .2f)) + side * (sd * rnd(2, 5)) + V(0, rnd(.3f, .9f) + s * .03f, 0);
                    q.life = rnd(.7f, 1.4f) + s * .02f; q.size = rnd(.07f, .12f); q.grow = rnd(.5f, .9f) + s * .03f; q.grav = .6f; float sh = rnd(.85f, 1.15f); q.col = (mode == MODE_SKI ? V(.80f, .84f, .90f) : V(.27f, .23f, .19f)) * sh; if (mode == MODE_SKI) q.v = untilt(q.v); q.a = 1; q.heat = .03f; q.chunky = true; parts.push_back(q); } }
        } else p.skiT = 0;
        if (p.skiing || (!p.grounded && p.hooked)) s = 0; p.heat = tmax(0.0f, p.heat - dt * 0.07f); p.bloom = tmax(0.0f, p.bloom - dt * 1.2f); p.kickAnim = tmax(0.0f, p.kickAnim - dt * 5); p.boltT = tmax(0.0f, p.boltT - dt); p.phase += (s > 5 ? 5 + (s - 5) * .45f : s) * dt * (p.stanceF > 1.3f ? 3.0f : lerpf(lerpf(3.3f, 1.9f, smooth(1.5f, 6, s)), 3.6f, tmin(1.0f, p.stanceF)));   // fast runners lengthen their stride instead of pedalling
        if (p.grounded || p.remote) p.stepAcc += s * dt; float stride = s > 5 ? 2.2f : 1.5f; if (p.stepAcc > stride) { p.stepAcc = 0; float g = s > 5 ? 0.75f : p.stanceF > 0.5f ? 0.12f : 0.36f; if (i == me) { if (au) au->ui(S_STEP0 + (rnd32(g_rng) % 3), g * 0.3f, rnd(.85f, 1.15f)); } else sound(S_STEP0 + (rnd32(g_rng) % 3), p.pos, g, mode == MODE_DARK ? 10.0f : 5.0f, rnd(.85f, 1.15f)); /* blackout: footsteps are all you have */ }
    }
    bool findHook(vec3 o, vec3 d, vec3& pt) const {   // straight ahead first, then a widening cone, so a near miss still bites
        float t = world.trace(o, d * GRAPPLE, false, 0); if (t <= 1) { pt = o + d * (GRAPPLE * t - .02f); return true; }
        vec3 u = norm(cross(d, V(0.01f, 1, 0.02f))), w = cross(u, d); bool got = false;
        for (int ring = 1; ring <= 5; ring++) { float a = ring * .032f, bt = 2; for (int k = 0; k < 8 + ring * 2; k++) { float q = 2 * PI * k / (8 + ring * 2); vec3 e = norm(d + (u * cosf(q) + w * sinf(q)) * tanf(a)); float h = world.trace(o, e * GRAPPLE, false, 0); if (h <= 1 && h < bt && h * GRAPPLE > 5) { bt = h; pt = o + e * (GRAPPLE * h - .02f); got = true; } } if (got) return true; }
        return false;
    }
    bool hookAim(const Player& p, vec3& pt) const { return findHook(eye(p), dirFrom(p.yaw, p.pitch), pt); }
    void throwHook(int i) {
        Player& p = pl[i]; vec3 e = eye(p), pt; p.hookCd = .12f; if (!findHook(e, dirFrom(p.yaw, p.pitch), pt)) { if (i == me && au) au->ui(S_DRY, .3f, .8f); return; }
        p.flying = true; p.hookFly = 0; p.anchor = canon(pt); p.hookDist = len(delta(pt, e));
        if (i == me && au) au->ui(S_HOOK, .45f, rnd(.95f, 1.05f)); else sound(S_HOOK, e, .5f, 12);
    }
    void letGo(int i, bool boost) { Player& p = pl[i]; if (p.hooked && boost && !p.grounded) { float s = len(p.vel); if (s > 4) p.vel = p.vel * 1.05f; p.vel.y += 2.0f; if (i == me && au) au->ui(S_MAGOUT, .2f, .7f); } p.hooked = p.flying = p.reeling = false; p.hookCd = .08f; }
    vec3 swayOf(const Player& p) const { (void)p; return V(0, 0, 0); }   // no scope sway either: the crosshair holds dead still
    vec3 swayOfOld(const Player& p) const { float a = p.stanceF < 1 ? lerpf(0.0042f, 0.0020f, p.stanceF) : lerpf(0.0020f, 0.0006f, p.stanceF - 1); if (p.holding && p.breath > 0) a *= 0.12f; else if (p.breath < 0.25f) a *= 1.8f; a *= 1 + len(V(p.vel.x, 0, p.vel.z)) * 1.2f; float t = p.swayT; return V(a * (sinf(t * 1.1f) + 0.5f * sinf(t * 2.3f + 1)), a * (sinf(t * 1.7f + 2) + 0.4f * sinf(t * 3.1f)), 0); }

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
            if (rate > 0 && !world.sees(e, e + d)) rate = 0; b.see[j] = clampf(b.see[j] + (rate > 0 ? rate / (REACT[skill] * T(T_BOTREACT)) : -0.9f) * dt, 0, 1.2f); if (b.see[j] >= 1 && L < bs) { bs = L; best = j; }
        }
        if (best >= 0 && (b.target < 0 || b.see[b.target] < 0.5f)) { b.target = best; b.mode = B_FIGHT; b.onT = 0; static const float E0[3] = { .10f, .065f, .04f }; float a = rnd(0, 2 * PI), m = E0[skill] * T(T_BOTAIM) * rnd(.6f, 1.2f); b.offY = cosf(a) * m; b.offP = sinf(a) * m * 0.6f; b.react = rnd(.15f, .4f) * (1.6f - skill * .4f) * T(T_BOTREACT); b.strafe = rnd() < .5f ? -1.0f : 1.0f; b.strafeT = rnd(.4f, 1.2f); b.lostT = 0; }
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
                float tt = p.weapon == W_RIFLE && p.scoped ? 0.0f : bal.timeAt(p.weapon, L); vec3 a = d + (seen ? V(q.vel.x, 0, q.vel.z) * tt : V(0, 0, 0)); static const float TAU[3] = { .95f, .6f, .38f }, FLOOR[3] = { .0042f, .0024f, .0013f }; float k = expf(-dt / (TAU[skill] * T(T_BOTREACT))); b.offY *= k; b.offP *= k; float fl = FLOOR[skill] * (p.weapon == W_PISTOL ? 4.0f : 1.0f) * T(T_BOTAIM);
                float ny = fl * sinf(now * 2.1f + i * 3), np = fl * sinf(now * 2.9f + i * 5); wy = yawOf(a) + b.offY + ny; wp = pitchOf(a) + (p.weapon == W_RIFLE && p.scoped ? 0.0f : bal.dropAt(p.weapon, L) - (p.weapon == W_RIFLE ? bal.zero : 0)) + b.offP + np; turn = 9; float er = fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch), off = sqrtf(b.offY * b.offY + b.offP * b.offP), size = 0.30f / tmax(L, 1.0f);
                if (seen && b.onT > b.react && er < size * 0.8f + .001f && off < size * 2.2f && (p.weapon == W_PISTOL || p.scoped || L < 22)) wantFire = true;
                b.strafeT -= dt; if (b.strafeT < 0) { b.strafe = rnd() < .3f ? 0 : -b.strafe; if (b.strafe == 0) b.strafe = rnd() < .5f ? 1.0f : -1.0f; b.strafeT = rnd(.5f, 1.6f); } if (p.weapon == W_PISTOL) { c.side = b.strafe; c.stance = 0; c.fwd = L > 20 ? .6f : 0; } else c.stance = tmax(1, p.stance);
            }
        } else if (b.mode == B_SCAN) {   // go low, shoulder the thermal, sweep the fog
            c.weapon = W_RIFLE; c.scope = true; c.stance = b.wantStance; float rate = 0.22f * (skill * .25f + .8f); b.scanYaw += b.scanDir * rate * dt; b.offY += b.scanDir * rate * dt; if (fabsf(b.offY) > b.scanW) b.scanDir = b.offY > 0 ? -1.0f : 1.0f; wy = b.scanYaw; vec3 f = dirFrom(wy, 0); vec3 e = eye(p); float hz = -0.4f; for (float d = 20; d < 200; d += 15) { vec3 q = e + f * d; hz = tmax(hz, (world.below(q) + 0.9f - e.y) / d); } wp = clampf(atanf(hz), -.35f, .5f) - .012f; if (!world.isl.empty()) wp = -.03f + .03f * sinf(now * .4f + i); if (b.modeT <= 0) { b.mode = B_ROAM; b.modeT = 0; b.goal = p.pos; }
        } else {                         // roam or hunt
            vec3 d = delta(b.goal, p.pos); d.y = 0; float L = len(d); if (L < 4 || b.modeT <= 0) { if (b.mode == B_HUNT || (b.goal.x != p.pos.x && rnd() < .65f && b.cool < 0)) { b.mode = B_SCAN; b.modeT = rnd(6, 14); b.scanYaw = p.yaw; b.offY = 0; b.scanW = rnd(.6f, 1.6f); b.scanDir = rnd() < .5f ? 1.0f : -1.0f; b.wantStance = rnd() < .35f ? 2 : 1; b.cool = 20; }
                else { b.mode = B_ROAM; float a = rnd(-PI, PI), r = rnd(40, 130); vec3 g = V(0, -99, 0); for (int k = 0; k < 4; k++) { float aa = a + rnd(-.8f, .8f); vec3 q = p.pos + V(sinf(aa) * r, 0, -cosf(aa) * r); q.y = world.height(q.x, q.z); if (q.y > g.y) g = q; } if (rnd() < .6f) { int t = rnd32(g_rng) % MAXP; for (int k = 0; k < MAXP; k++, t = (t + 1) % MAXP) if (t != i && pl[t].used && pl[t].alive) { vec3 to = delta(pl[t].pos, p.pos); float far_ = tmin(1.0f, 130 / tmax(len(to), 1.0f)); g = p.pos + to * far_ + V(rnd(-45, 45), 0, rnd(-45, 45)); r = len(to) * far_ + 20; break; } } /* a rumour of where someone was, not a fix */ b.goal = !world.isl.empty() ? frostGoal(g) : canon(g); b.modeT = r / 3 + 4; b.sprint = rnd() < .3f; } }
            d = delta(b.goal, p.pos); d.y = 0; wy = yawOf(d) + sinf(now * .7f + i) * .45f; float diff = wrapAngle(yawOf(d) - p.yaw); c.fwd = cosf(diff); c.side = sinf(diff); if (b.strafeT > 0 && b.strafe != 0) { b.strafeT -= dt; c.side = b.strafe; } c.stance = 0; c.sprint = b.sprint; c.weapon = b.mode == B_HUNT && len(d) < 60 ? W_PISTOL : p.weapon; if (p.ammo[p.weapon] < (p.weapon == W_RIFLE ? 2 : 5)) c.reload = true; b.stuckT += dt; if (b.stuckT > 1) { b.stuckT = 0; if (len(delta(p.pos, b.last)) < 0.7f) { b.strafe = rnd() < .5f ? 1.0f : -1.0f; b.strafeT = 1.2f; c.jump = true; } b.last = p.pos; }
        }
        vec3 away = hazardAway(p.pos); if (dot(away, away) > 1e-4f) { float diff = wrapAngle(yawOf(away) - p.yaw); c.fwd = cosf(diff); c.side = sinf(diff); c.stance = 0; c.sprint = true; c.scope = false; wantFire = false; }
        if (!world.isl.empty()) frostNav(i, c, wy, wp, turn, dt);
        float dy = wrapAngle(wy - p.yaw), dp = wp - p.pitch, mt = turn * dt, g = 1 - expf(-14 * dt); c.yaw = p.yaw + clampf(dy * g, -mt, mt); c.pitch = p.pitch + clampf(dp * g, -mt, mt); move(i, c, dt); if (wantFire && tryFire(i, 0)) { b.react = 0.1f; b.onT = 0; float a = rnd(0, 2 * PI), m = p.weapon == W_RIFLE ? .012f : .018f; b.offY += cosf(a) * m; b.offP += fabsf(sinf(a)) * m; }
    }

    vec3 frostGoal(vec3 g) {
        int best = 0; float bd = 1e9f; for (size_t k = 0; k < world.isl.size(); k++) { vec3 d = delta(world.isl[k].pos, g); float l = d.x * d.x + d.z * d.z; if (l < bd) { bd = l; best = (int)k; } }
        const Island& s = world.isl[best]; float a = rnd(0, 2 * PI), r = sqrtf(rnd()) * s.r * .6f; return canon(s.pos + V(cosf(a) * r, 0, sinf(a) * r));
    }
    vec3 hazardAway(vec3 p) const {   // which way a sensible man would step to get out of trouble
        vec3 a = V(0, 0, 0);
        for (size_t k = 0; k < bolts.size(); k++) if (bolts[k].t < 0) { vec3 d = delta(p, bolts[k].pos); float h = sqrtf(d.x * d.x + d.z * d.z); if (h < BOLT_R + 2.5f) a += (h > .1f ? V(d.x / h, 0, d.z / h) : V(1, 0, 0)); }
        for (size_t k = 0; k < world.pools.size(); k++) { vec3 d = delta(p, world.pools[k].pos); float h = sqrtf(d.x * d.x + d.z * d.z); if (h < world.pools[k].r + 1.2f && fabsf(d.y) < 1.5f) a += (h > .1f ? V(d.x / h, 0, d.z / h) : V(1, 0, 0)); }
        return a;
    }
    // Frost bots cross the gaps on the rope: aim at the next island toward the goal, reel in, let go over its top.
    void frostNav(int i, Cmd& c, float& wy, float& wp, float& turn, float dt) {
        Player& p = pl[i]; Brain& b = p.b; vec3 e = eye(p); int here = p.grounded ? world.islandUnder(p.pos + V(0, .3f, 0)) : -1;
        if (p.grounded) { b.groundY = p.pos.y; if (here >= 0) b.fromIsl = here; }
        if (p.flying) { c.hook = true; c.fwd = c.side = 0; c.fire = false; return; }
        if (p.hooked) {
            b.hookT += dt; c.hook = true; c.reel = true; vec3 to = delta(p.anchor, p.pos); float diff = wrapAngle(yawOf(to) - p.yaw); c.fwd = cosf(diff); c.side = sinf(diff); c.sprint = false; c.scope = false; c.fire = false;
            int u = world.islandUnder(p.pos + V(0, .5f, 0)); if ((u >= 0 && u != b.fromIsl && p.pos.y > world.isl[u].pos.y - .3f) || b.hookT > 6 || (p.rope < 2.2f && p.grounded)) c.hook = false; return;
        }
        bool falling = !p.grounded && p.pos.y < b.groundY - 3; int want = -1;
        if (falling) { b.fromIsl = -1; float bd = 1e9f; for (size_t k = 0; k < world.isl.size(); k++) { const Island& s = world.isl[k]; vec3 d = delta(s.pos, p.pos); float hd = sqrtf(d.x * d.x + d.z * d.z); if (d.y < -1 || hd > 62) continue; float sc = hd + fabsf(d.y) * .5f + (hd < s.r + 1 ? 80 : 0); if (sc < bd) { bd = sc; want = (int)k; } } }
        else if ((b.mode == B_ROAM || b.mode == B_HUNT) && here >= 0 && p.grounded) {
            int g = world.islandUnder(b.goal + V(0, .6f, 0)); if (g < 0) { b.goal = frostGoal(b.goal); g = world.islandUnder(b.goal + V(0, .6f, 0)); } if (g < 0 || g == here) return; float bd = len(delta(world.isl[g].pos, p.pos));
            for (size_t k = 0; k < world.isl.size(); k++) { if ((int)k == here) continue; const Island& s = world.isl[k]; vec3 d = delta(s.pos, p.pos); float hd = sqrtf(d.x * d.x + d.z * d.z); if (hd - s.r > 46 || hd > 64 || d.y > 28) continue; float rest = len(delta(world.isl[g].pos, s.pos)); if (rest < bd) { bd = rest; want = (int)k; } }
        }
        if (want < 0) return;
        const Island& s = world.isl[want]; vec3 d = delta(s.pos, p.pos); float hd = tmax(.1f, sqrtf(d.x * d.x + d.z * d.z)); vec3 at = s.pos - V(d.x / hd, 0, d.z / hd) * (s.r * .96f) - V(0, .35f, 0), ad = delta(at, e); /* the near rim: reel in and climb over */ float L = len(ad);
        c.fwd = c.side = 0; c.scope = false; c.sprint = false; c.fire = false; wy = yawOf(ad); wp = pitchOf(ad); turn = 8;
        if (fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch) < .06f) { float t = world.trace(e, ad * (1 / tmax(L, 1.0f)) * GRAPPLE, false, 0); if (t <= 1 && t * GRAPPLE > L * .75f) c.hook = true; else if (!falling) { c.fwd = 1; wp = 0; } }
    }

    // ---------------------------------------------------------------- hazards. The host decides when and where; every machine hurts only its own men.
    void hurtMine(int i, float dmg, int cause) {
        Player& p = pl[i]; if (!p.alive || dmg <= 0 || phase) return; if (ctf) { ctfDamage(i, -1, dmg, cause, V(0, 0, 1)); return; } p.hp = 0; p.calmT = 0;   /* the party rule: any kind of damage kills you */ if (i == me) hurt = tmin(1.0f, hurt + dmg / 45); if (p.hp > 0 && rnd() < dmg / 25) blood(p.pos + V(0, 1.1f, 0), V(0, 0, 0), (int)clampf(dmg * .3f, 4, 18), .6f);
        if (p.hp > 0 || p.hazSent) return; p.hazSent = true;
        if (role != R_CLIENT) hostKill(i, -1, cause, V(0, 0, 1), 0); else if (i == me) { Msg m; m.w8(E_HAZARD); m.w8(cause); m.w16(roundNo); emitEvent(m, -1); }
    }
    void addBolt(vec3 at, float warn, u32 seed, int owner = -1) { Bolt b; b.pos = canon(at); b.t = -warn; b.crackT = 0; b.struck = false; b.seed = seed; b.owner = owner; bolts.push_back(b); }
    void strike(Bolt& b) {
        b.struck = true; noteBlast(b.pos - V(0, .5f, 0)); vec3 eyeP = eye(pl[me]); float d = len(delta(b.pos, eyeP)); envFlash = tmax(envFlash, clampf(1.3f - d / 260, .35f, 1.0f)); if (d < 25) shake = tmax(shake, 1.0f - d / 30);
        sound(S_ZAP, b.pos, 2.0f, 30); sound(S_THUNDER, b.pos, 1.6f, 120, rnd(.9f, 1.1f));
        for (int k = 0; k < 40; k++) { Part q = {}; q.p = b.pos + V(rnd(-.3f, .3f), .1f, rnd(-.3f, .3f)); q.v = V(rnd(-6, 6), rnd(2, 9), rnd(-6, 6)); q.life = rnd(.3f, 1.0f); q.size = .03f; q.grav = 9; q.col = V(.9f, .95f, 1.3f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
        for (int k = 0; k < 18; k++) { Part q = {}; q.p = b.pos + V(rnd(-1, 1), rnd(0, .6f), rnd(-1, 1)); q.v = V(rnd(-1, 1), rnd(.5f, 2.5f), rnd(-1, 1)); q.life = rnd(1.5f, 3.5f); q.size = .25f; q.grow = 1.6f; q.grav = -.3f; q.col = V(.2f, .2f, .2f); q.a = .35f; q.heat = .5f; parts.push_back(q); }
        for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && mine(i)) { vec3 r = delta(pl[i].pos, b.pos); if (r.x * r.x + r.z * r.z < BOLT_R * BOLT_R && r.y < 30 && r.y > -3) { if (ctf) ctfDamage(i, b.owner, 666, C_LIGHTNING, V(0, 0, 1)); else hurtMine(i, 1000, C_LIGHTNING); } }
    }
    void droneMove(Drone& d, float dt) {
        float cruise = world.height(d.pos.x, d.pos.z) + 16; if (!world.isl.empty()) { int k = world.islandUnder(V(d.pos.x, 1000, d.pos.z)); cruise = k >= 0 ? world.isl[k].pos.y + 17 : tmax(d.pos.y, 20.0f); }   // frost: ride over whichever island is below
        if (d.mode == 2 && d.target >= 0 && d.target < MAXP && pl[d.target].alive) { const Player& t = pl[d.target]; vec3 aim = t.pos + V(0, 1.0f, 0) + t.vel * .2f, want = norm(delta(aim, d.pos)) * 25; d.vel = d.vel + (want - d.vel) * tmin(1.0f, 3.2f * dt); }
        else if (d.mode == 1) { d.vel = d.vel * expf(-4 * dt); }
        else { float h = sqrtf(d.vel.x * d.vel.x + d.vel.z * d.vel.z); if (h < 1) { d.vel.x = 9; d.vel.z = 0; } else { d.vel.x *= 9 / h; d.vel.z *= 9 / h; } d.vel.y = clampf((cruise - d.pos.y) * 1.5f, -14, 9.0f); }   // a fresh one drops out of the sky fast, then levels off
        d.pos = canon(d.pos + d.vel * dt); d.spin += dt * (d.mode == 2 ? 90.0f : 60.0f);
    }
    void droneBeep(const Drone& d) { if (!au) return; float hd = len(delta(d.pos, eye(pl[me]))); if (hd > 45) return; float g = 1 - hd / 45; sound(S_UI, d.pos, 1.3f * g, 8, 3.6f); float v = .5f * g * g; au->add(S_UI, v, v, 1, 4.4f, .13f + hd / 343); }   // two shrill pips: it has seen someone
    void sendDrone(const Drone& d) { Msg m; m.w8(E_DRONE); m.w8(d.id); m.w8(d.mode); m.w8(d.target < 0 ? 255 : d.target); m.wv(d.pos); m.wv(d.vel); emitEvent(m, -1); }
    void boom(int k, int kind) {   // kind 0 it hit something, 1 shot down, 2 flew off
        Drone d = drones[k]; drones.erase(drones.begin() + k);
        if (role != R_CLIENT) { Msg m; m.w8(E_BOOM); m.w8(d.id); m.w8(kind); m.wv(d.pos); emitEvent(m, -1); }
        explode(d.pos, kind);
    }
    void explode(vec3 at, int kind) {
        if (kind == 2) return; noteBlast(at); float big = kind == 0 ? 1.0f : .6f; Flash f = { at, 0, 3.0f * big }; flashes.push_back(f); sound(S_BOOM, at, 1.6f * big, 50, kind ? 1.3f : 1.0f);
        for (int i = 0; i < (int)(50 * big); i++) { Part q = {}; q.p = at; q.v = V(rnd(-1, 1), rnd(-.6f, 1), rnd(-1, 1)) * rnd(3, 14); q.life = rnd(.2f, .7f); q.size = .03f; q.grav = 9; q.col = V(1.4f, .8f, .3f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
        for (int i = 0; i < (int)(24 * big); i++) { Part q = {}; q.p = at + V(rnd(-.5f, .5f), rnd(-.5f, .5f), rnd(-.5f, .5f)); q.v = V(rnd(-2, 2), rnd(-.5f, 2), rnd(-2, 2)); q.life = rnd(1.5f, 3); q.size = .3f; q.grow = 1.4f; q.grav = -.2f; q.col = V(.13f, .12f, .11f); q.a = .55f; q.heat = .6f; parts.push_back(q); }
        float R = DRONE_R * big; for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && mine(i)) { float d = len(delta(pl[i].pos + V(0, .9f, 0), at)); if (d < R) { float fo = 1 - (d - 1.8f * big) / (R - 1.8f * big); hurtMine(i, d < 1.8f * big ? (ctf ? 200.0f : 1000.0f) : (ctf ? 100.0f : 160 * big) * fo, C_DRONE); } }   /* ctf: 200 on top of you, 100 falling to 0 at the edge */
        float d = len(delta(at, eye(pl[me]))); if (d < 30) shake = tmax(shake, 1 - d / 30);
    }
    void stepHazards(float dt) {
        bool host = role != R_CLIENT, hills = world.map == MAP_HILLS; int alive = 0; for (int i = 0; i < MAXP; i++) alive += pl[i].used && pl[i].alive;
        envFlash = tmax(0.0f, envFlash - dt * 4.5f); hurt = tmax(0.0f, hurt - dt * .8f); statik = 0; zap = 0; bool storm = mode == MODE_MURK && sudden(); rainAmt = hills ? 1.0f + (storm ? .9f * tmin(1.0f, suddenT() / 3) : 0.0f) : 0.0f;   // storm: sudden death. Bolts everywhere, three drones each, a sky that never stops
        if (host && hazards && !phase && active) {
            if (hills && TB(T_M_LIGHT) && (boltNext -= dt) <= 0) {   // lightning picks a spot, often near somebody
                boltNext = rnd(.6f, 1.4f) * T(T_M_LIGHTGAP) / (storm ? tmax(1.0f, T(T_M_STORM)) : 1.0f); vec3 at = V(rnd() * WORLD, 0, rnd() * WORLD); int t = rnd32(g_rng) % MAXP;
                if (rnd() < .65f) for (int k = 0; k < MAXP; k++, t = (t + 1) % MAXP) if (pl[t].used && pl[t].alive) { float a = rnd(0, 2 * PI), r = rnd(0, 16); at = pl[t].pos + V(cosf(a) * r, 0, sinf(a) * r); break; }
                at = canon(at); at.y = world.height(at.x, at.z); u32 s = rnd32(g_rng); addBolt(at, BOLT_WARN, s); Msg m; m.w8(E_BOLT); m.wv(at); m.w32(s); emitEvent(m, -1);
            }
            int players = 0; for (int i = 0; i < MAXP; i++) players += pl[i].used;   // one drone per player; a lost one is replaced 5-10 s later, dropping out of the sky
            if (storm) players *= (int)T(T_M_SWARM);
            if ((int)drones.size() >= players || !TB(T_M_DRONES)) droneNext = storm ? rnd(.5f, 1.5f) : rnd(5, 10);
            else if ((droneNext -= dt) <= 0) {
                droneNext = storm ? rnd(.25f, .7f) : rnd(5, 10); Drone d = {}; d.id = (droneSeq = (droneSeq + 1) & 255); float a = rnd(0, 2 * PI); vec3 c = V(rnd() * WORLD, 0, rnd() * WORLD); int t = rnd32(g_rng) % MAXP;
                for (int k = 0; k < MAXP; k++, t = (t + 1) % MAXP) if (pl[t].used && pl[t].alive) { float b = rnd(0, 2 * PI), r = rnd(45, 110); c = pl[t].pos + V(cosf(b) * r, 0, sinf(b) * r); a = b + PI + rnd(-.6f, .6f); break; }   // somewhere near somebody, heading their way
                d.pos = canon(c); d.pos.y = (!world.isl.empty() ? c.y + 17 : world.height(d.pos.x, d.pos.z) + 16) + 70; d.vel = V(cosf(a) * 9, -12, sinf(a) * 9); d.target = -1; drones.push_back(d); sendDrone(d);
            }
        }
        for (size_t k = 0; k < bolts.size();) {
            Bolt& b = bolts[k]; float was = b.t; b.t += dt;
            if (b.t < 0) {   // the warning: static in the air, sparks crawling over the ground
                vec3 r = delta(pl[me].pos, b.pos); float hd = sqrtf(r.x * r.x + r.z * r.z);
                if (pl[me].alive && hd < BOLT_R) statik = tmax(statik, clampf(1 + b.t / BOLT_WARN * .6f, .3f, 1));
                if (pl[me].alive && r.y < 30 && r.y > -6) {   // the screen charging up: nothing at the start of the windup, full white-teal fizz just before it hits; dead centre the most, fading out to nothing at 2.2x the kill radius
                    float pr = clampf(1 + b.t / BOLT_WARN, 0, 1), nr = 1 - clampf(hd / (BOLT_R * 2.2f), 0, 1); nr = nr * nr * (3 - 2 * nr);
                    zap = tmax(zap, powf(pr, 2.2f) * nr); }
                b.crackT -= dt; if (b.crackT <= 0) { b.crackT = rnd(.05f, .16f) * (1 + b.t / BOLT_WARN * .6f); float a = rnd(0, 2 * PI), rr = sqrtf(rnd()) * BOLT_R; vec3 q = b.pos + V(cosf(a) * rr, 0, sinf(a) * rr); q.y = world.height(q.x, q.z); sound(S_CRACKLE, q, .55f, 7, rnd(.8f, 1.3f));
                    for (int j = 0; j < 3; j++) { Part s = {}; s.p = q + V(rnd(-.4f, .4f), .05f, rnd(-.4f, .4f)); s.v = V(rnd(-.4f, .4f), rnd(1, 3), rnd(-.4f, .4f)); s.life = rnd(.1f, .3f); s.size = .02f; s.grav = -1; s.col = V(.55f, .65f, 1.1f); s.add = 1; s.a = 1; s.heat = .8f; parts.push_back(s); } }
            } else if (was < 0) strike(b);
            if (b.t > 1.2f) { bolts.erase(bolts.begin() + k); continue; } k++;
        }
        if (hills && (skyNext -= dt) <= 0) { skyNext = storm ? rnd(.5f, 1.6f) : rnd(5, 16); float d = storm ? rnd(350, 1400) : rnd(500, 2500); envFlash = tmax(envFlash, clampf(600 / d, .12f, .45f)); if (au) au->add(S_THUNDER, .5f * 600 / d, .5f * 600 / d, clampf(400 / d, .05f, .4f), rnd(.7f, .95f), d / 343); }
        for (size_t k = 0; k < drones.size();) {
            Drone& d = drones[k]; vec3 prev = d.pos; droneMove(d, dt); d.t += dt; d.life += dt;
            d.buzzT -= dt; if (d.buzzT <= 0) { float rate = d.mode == 2 ? 1.6f : d.mode == 1 ? 1.35f : 1.15f; d.buzzT = .26f / rate * .78f; /* overlap the takes: a gap between them turns the buzz into beeps */ float hd = len(delta(d.pos, eye(pl[me]))), reach = d.mode == 2 ? 70.0f : 55.0f;   // a small machine: clear when it's overhead (it cruises ~17 m up), gone past ~55 m
                if (hd < reach) { float fall = 1 - hd / reach; sound(S_BUZZ, d.pos, (d.mode == 2 ? 1.6f : 1.1f) * fall * fall * .8f, 12, rate); } }
            if (host) {
                int kind = -1;
                if (d.mode == 0) { if (d.life > 110) kind = 2; else if (fmodf(d.t, .25f) < dt) for (int j = 0; j < MAXP; j++) { if (!pl[j].used || !pl[j].alive) continue; vec3 r = delta(eye(pl[j]) - V(0, .3f, 0), d.pos); float h = sqrtf(r.x * r.x + r.z * r.z); if (r.y < -1.5f && h < -r.y * .8f + 3 && len(r) < 45 && world.sees(d.pos, d.pos + r)) { d.mode = 1; d.target = j; d.t = 0; sendDrone(d); droneBeep(d); break; } } }
                else if (d.target < 0 || !pl[d.target].used || !pl[d.target].alive) { d.mode = 0; d.target = -1; d.t = 0; sendDrone(d); }
                else if (d.mode == 1) { if (d.t > .75f) { d.mode = 2; d.t = 0; sendDrone(d); } }
                else {
                    if ((d.sendT -= dt) <= 0) { d.sendT = .15f; sendDrone(d); }
                    float gt = world.trace(prev, delta(d.pos, prev), false, 0); if (gt <= 1) d.pos = canon(prev + delta(d.pos, prev) * gt);
                    if (gt <= 1 || len(delta(pl[d.target].pos + V(0, 1, 0), d.pos)) < 1.4f || d.t > 7) kind = 0;
                }
                if (kind >= 0) { boom((int)k, kind); continue; }
            }
            k++;
        }
        for (int i = 0; i < MAXP; i++) {   // the slow hazards: wire, acid, the drop, and healing when nothing is hurting you
            Player& p = pl[i]; if (!p.used || !p.alive || !mine(i)) continue; p.calmT += dt; if (p.calmT > 4) p.hp = tmin(ctf ? p.maxHp : 100.0f, p.hp + 14 * dt);
            float sn = TB(T_M_WIRE) ? world.wireNear(p.pos) : 0; if (sn > 0) { hurtMine(i, 30 * sn * dt, C_WIRE); p.wireT -= dt; if (p.wireT <= 0) { p.wireT = rnd(.25f, .45f); sound(S_WIRE, p.pos + V(0, .6f, 0), .7f, 6, rnd(.85f, 1.2f)); } }
            int pk = TB(T_M_ACID) ? world.poolAt(p.pos) : -1; if (pk >= 0) { hurtMine(i, 42 * dt, C_ACID); p.acidT -= dt; if (p.acidT <= 0) { p.acidT = rnd(.2f, .35f); sound(S_SIZZLE, p.pos, .8f, 6, rnd(.9f, 1.1f)); } }
            if (p.pos.y < -95) hurtMine(i, 1000, C_FALL);
        }
        for (size_t k = 0; k < world.pools.size(); k++) { const Pool& o = world.pools[k]; if (len(delta(o.pos, pl[me].pos)) > 40 || rnd() > dt * o.r * 1.5f) continue; float a = rnd(0, 2 * PI), r = sqrtf(rnd()) * o.r * .9f; Part q = {}; q.p = o.pos + V(cosf(a) * r, .05f, sinf(a) * r); q.p.y = world.height(q.p.x, q.p.z) + .06f; q.v = V(0, rnd(.1f, .4f), 0); q.life = rnd(.6f, 1.4f); q.size = .05f; q.grow = .3f; q.grav = 0; q.col = V(.25f, .55f, .08f); q.a = .5f; q.add = 1; q.heat = .7f; parts.push_back(q); }
    }

    // ---------------------------------------------------------------- network
    void emitEvent(const Msg& m, int exceptLink) { if (role == R_SOLO) return; if (role == R_CLIENT) { if (link[0].used && !connecting) link[0].push(m); return; } for (int i = 1; i < MAXP; i++) if (i != exceptLink && link[i].used) link[i].push(m); }
    void writeState(Msg& m, int i) { Player& p = pl[i]; m.w8(i); m.w8(p.stance | (p.weapon & 1) << 2 | (p.scoped ? 8 : 0) | (p.reloadT > 0 ? 16 : 0) | (p.grounded ? 32 : 0) | (p.hooked ? 64 : 0) | (p.skiing ? 128 : 0)); m.wv(p.pos); m.w16((int)(wrapAngle(p.yaw) / PI * 32000)); m.w16((int)(clampf(p.pitch, -1.6f, 1.6f) * 20000)); m.w16((int)(wrapAngle(p.roll) / PI * 32000)); m.w8((p.tuck ? 1 : 0) | (p.charging ? 2 : 0) | (p.guard ? 4 : 0) | (p.jet ? 8 : 0)); if (p.hooked) m.wv(p.anchor); }
    void readState(Msg& m, double t, int only) {   // only >= 0: the sender may speak for that slot and no other
        int i = m.r8(), f = m.r8(); vec3 pos = m.rv(); float yaw = (int16_t)m.r16() * PI / 32000, pit = (int16_t)m.r16() / 20000.0f, rl = (int16_t)m.r16() * PI / 32000; int xf = m.r8(); vec3 anc = V(0, 0, 0); if (f & 64) anc = m.rv(); if (!m.bad && i < MAXP && i != me && (only < 0 || i == only)) { pl[i].hooked = (f & 64) != 0; pl[i].anchor = canon(anc); pl[i].skiing = (f & 128) != 0; pl[i].roll = rl; pl[i].tuck = (xf & 1) != 0; pl[i].charging = (xf & 2) != 0; pl[i].guard = (xf & 4) != 0; pl[i].jet = (xf & 8) != 0; } if (m.bad || i >= MAXP || (only >= 0 && i != only) || i == me || !pl[i].used || !pl[i].remote) return; Player& p = pl[i]; pos = can(pos); if (p.snapN && t <= p.snaps[p.snapN - 1].t) return;
        p.stance = tmin(f & 3, 2); p.weapon = mode == MODE_LOT ? (int)W_MP5 : mode == MODE_DARK ? (int)W_REVOLVER : (f >> 2 & 1); p.scoped = (f & 8) != 0; p.reloadT = f & 16 ? 1.0f : 0; p.grounded = (f & 32) != 0; if (p.snapN == 12) { memmove(p.snaps, p.snaps + 1, sizeof(Snap) * 11); p.snapN = 11; } Snap s = { t, pos, yaw, pit }; p.snaps[p.snapN++] = s; double off = netClock - t; if (!p.clockOk || fabs(off - p.clock) > 0.5) { p.clock = off; p.clockOk = true; } else p.clock += (off - p.clock) * (off < p.clock ? 0.2 : 0.01);
    }
    void interpolate(int i, float dt) {
        Player& p = pl[i]; if (p.alive && p.snapN) { double t = netClock - p.clock - 0.10; vec3 old = p.pos; const Snap* s = p.snaps; int n = p.snapN; if (t <= s[0].t) { p.pos = s[0].pos; p.yaw = s[0].yaw; p.pitch = s[0].pitch; } else if (t >= s[n - 1].t) { p.pos = s[n - 1].pos; p.yaw = s[n - 1].yaw; p.pitch = s[n - 1].pitch; } else for (int k = 0; k + 1 < n; k++) if (t < s[k + 1].t) { float a = (float)((t - s[k].t) / (s[k + 1].t - s[k].t)); p.pos = can(s[k].pos + dlt(s[k + 1].pos, s[k].pos) * a); p.yaw = wrapAngle(s[k].yaw + wrapAngle(s[k + 1].yaw - s[k].yaw) * a); p.pitch = lerpf(s[k].pitch, s[k + 1].pitch, a); break; }
            vec3 v = dlt(p.pos, old) * (1 / tmax(dt, 1e-4f)); if (mode == MODE_SKI) v.y -= slope * v.z; if (len(v) < 60) p.vel = mix(p.vel, v, tmin(1.0f, dt * 12)); if (mode == MODE_POTARK) remoteOri(p); if (mode == MODE_MOON) moonRemote(i, dt); } p.stanceF = approach(p.stanceF, (float)p.stance, dt * (p.stance == 2 || p.stanceF > 1 ? 2.0f : 4.0f)); anim(i, dt);
    }
    void onEvent(Msg& e, int from) {   // from: link index on the host (the sender's slot), 0 on a client
        int t = e.r8(); bool host = role == R_HOST;
        if (t == E_NAME && !host) { int i = e.r8(), bot = e.r8(); char nm[16]; e.rstr(nm); if (e.bad || i >= MAXP) return; if (i == me) { snprintf(pl[i].name, 16, "%s", nm); return; } initPlayer(i, nm, bot != 0, true); }
        else if (t == E_LEAVE && !host) { int i = e.r8(); if (!e.bad && i < MAXP && i != me) { say("%s left", pl[i].name); pl[i].used = pl[i].alive = false; } }
        else if (t == E_FIRE) { int i = e.r8(), w = e.r8() & 1; if (mode == MODE_LOT) w = W_MP5; if (mode == MODE_DARK) w = W_REVOLVER; vec3 o = e.rv(), d = e.rv(); if (e.bad || i >= MAXP || !pl[i].used || i == me || (host && i != from) || len(d) < .5f) return; pl[i].weapon = w; spawnBullet(i, w, canon(o), norm(d), false); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_HIT && host) { int v = e.r8(), w = e.r8(); vec3 d = e.rv(); float L = e.rf(); int rn = e.r16(); if (w == W_REVOLVER && mode == MODE_DARK) w = C_REVOLVER; else if (w != W_RIFLE && w != W_PISTOL && w != C_RAIL && w != C_KNIFE) return; if (e.bad || rn != (roundNo & 0xffff) || v >= MAXP || v == from || !pl[v].used || !pl[from].used) return; hostKill(v, from, w, norm(d), clampf(L, 0, 900)); }
        else if (t == E_KILL && !host) { int v = e.r8(), k = e.r8(), w = e.r8(); vec3 d = e.rv(); float L = e.rf(); int rn = e.r16(); if (w >= C_COUNT) w = 0; if (!e.bad && rn == (roundNo & 0xffff)) applyKill(v, k, w, norm(d), L); }
        else if (t == E_HAZARD && host) { int c = e.r8(); int rn = e.r16(); if (!e.bad && rn == (roundNo & 0xffff) && c >= C_LIGHTNING && c < C_COUNT && c != C_RAIL && c != C_GREN && c != C_DEBUG && c != C_ROCKET && c != C_TRAIN && from > 0 && from < MAXP) hostKill(from, -1, c, V(0, 0, 1), 0); }
        else if (t == E_RAIL) { int i = e.r8(); vec3 a = e.rv(), d = e.rv(); float L = e.rf(); if (e.bad || i >= MAXP || !pl[i].used || i == me || (host && i != from) || len(d) < .5f) return; addRail(i, a, norm(d), clampf(L, 0, 900)); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_GREN) { int i = e.r8(); vec3 a = e.rv(), v = e.rv(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || i >= MAXP || !pl[i].used || i == me || (host && i != from)) return; addGren(i, a, v); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_GKILL && host) { int k = e.r8(); vec3 d = e.rv(); int rn = e.r16(); if (!e.bad && rn == (roundNo & 0xffff) && from > 0 && from < MAXP) hostKill(from, k < MAXP ? k : -1, mode == MODE_SKI || mode == MODE_JUNGLE ? C_ROCKET : mode == MODE_TRAIN ? C_TRAIN : mode == MODE_FIST ? C_ACID : C_GREN, d, 0); }
        else if (t == E_PUNCH) { int i = e.r8(); vec3 a = e.rv(), d = e.rv(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || mode != MODE_FIST || i >= MAXP || !pl[i].used || i == me || (host && i != from) || len(d) < .5f) return; startFist(i, a, norm(d)); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_PUNCHHIT) { int i = e.r8(), v = e.r8(), bl = e.r8(); vec3 imp = e.rv(), at = e.rv(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || mode != MODE_FIST || i >= MAXP || v >= MAXP || !pl[i].used || !pl[v].used || i == me || i == v || (host && i != from) || len(imp) > 280) return;
            fistLand(i, v, bl != 0, imp, at); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_BAT) { int i = e.r8(), n = e.r8(); int vs[MAXP]; vec3 im[MAXP]; if (n > MAXP) n = MAXP; for (int q = 0; q < n; q++) { vs[q] = e.r8(); im[q] = e.rv(); } int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || i >= MAXP || !pl[i].used || i == me || (host && i != from)) return;
            pl[i].kickAnim = 1; sound(S_DASH, pl[i].pos, .5f, 14, .55f); for (int q = 0; q < n; q++) if (vs[q] < MAXP && pl[vs[q]].used) { batFx(vs[q]); if (mine(vs[q])) batHit(vs[q], im[q], i); }
            if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_KNIFE) { int i = e.r8(); vec3 a = e.rv(), v = e.rv(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || i >= MAXP || !pl[i].used || i == me || (host && i != from)) return; addKnife(i, a, v); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_DISC) { int i = e.r8(); vec3 n = e.rv(), d = e.rv(); float h0 = e.rf(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || mode != MODE_MOON || i >= MAXP || !pl[i].used || i == me || (host && i != from) || len(n) < .5f || len(d) < .5f) return; addDisc(i, n, d, h0); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_DISCHIT && host) { int k = e.r8(), up = e.r8(); vec3 d = e.rv(); int rn = e.r16(); if (!e.bad && rn == (roundNo & 0xffff) && mode == MODE_MOON && from > 0 && from < MAXP) hostKill(from, k < MAXP ? k : -1, up ? C_ORBIT : C_DISC, norm(d), 0); }
        else if (t == E_VOID && host) { int k = e.r8(); int rn = e.r16(); if (!e.bad && rn == (roundNo & 0xffff) && mode == MODE_JUNGLE && from > 0 && from < MAXP) hostKill(from, k < MAXP ? k : -1, C_VOID, V(0, 0, 1), 0); }
        else if (t == E_POP) {   // a client's knife went through these (host: check they're still up, score them, tell everyone); from the host: these are gone, popped by i
            int i = e.r8(), n = e.r8(); int ids[64]; if (n > 64) n = 64; for (int q = 0; q < n; q++) ids[q] = e.r16(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || mode != MODE_LOT || i >= MAXP || !pl[i].used) return;
            if (host) { if (i != from) return; int ok[64], k = 0; for (int q = 0; q < n; q++) if (ids[q] < (int)balloons.size() && balloons[ids[q]].alive) { ok[k++] = ids[q]; popBalloon(ids[q], i); } if (k) sendPops(i, ok, k); }
            else for (int q = 0; q < n; q++) if (ids[q] < (int)balloons.size() && balloons[ids[q]].alive) popBalloon(ids[q], i); }
        else if (t == E_SMASH) {   // skiibal: a rocket took out these trees / rocks (decided by whoever fired it); the host passes it on
            int i = e.r8(), n = e.r8(); int ids[64]; if (n > 64) n = 64; for (int q = 0; q < n; q++) ids[q] = e.r16(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || mode != MODE_SKI || i >= MAXP || !pl[i].used || (host && i != from)) return;
            for (int q = 0; q < n; q++) smashProp(ids[q]); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_BOLT && !host) { vec3 at = e.rv(); u32 s = e.r32(); if (!e.bad && bolts.size() < 40) addBolt(at, BOLT_WARN, s); }
        else if (t == E_DRONE && !host) { int id = e.r8(), mo = e.r8(), tg = e.r8(); vec3 p = e.rv(), v = e.rv(); if (e.bad || mo > 2) return; int k = -1; for (size_t j = 0; j < drones.size(); j++) if (drones[j].id == id) k = (int)j; if (k < 0) { if (drones.size() >= 32) return; Drone d = {}; d.id = id; drones.push_back(d); k = (int)drones.size() - 1; } Drone& d = drones[k]; if (mo == 1 && d.mode == 0) { d.pos = canon(p); droneBeep(d); } d.mode = mo; d.target = tg < MAXP ? tg : -1; d.pos = canon(p); d.vel = v; }
        else if (t == E_BOOM && !host) { int id = e.r8(), kind = e.r8(); vec3 p = e.rv(); if (e.bad) return; for (size_t j = 0; j < drones.size(); j++) if (drones[j].id == id) { drones.erase(drones.begin() + j); break; } explode(canon(p), kind > 2 ? 2 : kind); }
        else if (t == E_DRONEHIT && host) { int id = e.r8(); if (e.bad) return; for (size_t j = 0; j < drones.size(); j++) if (drones[j].id == id) { boom((int)j, 1); break; } }
        else if (t == E_SPAWN) { int i = e.r8(); vec3 p = e.rv(); float y = e.rf(); int rn = e.r16(); if (e.bad || rn != (roundNo & 0xffff) || i >= MAXP || !pl[i].used || i == me || (host && i != from)) return; doSpawn(i, p, y); if (host) { Msg m; m.raw(e.d, e.n); emitEvent(m, from); } }
        else if (t == E_RESET && !host) resetRound();
    }
    void nameMsg(Msg& m, int i) { m.w8(E_NAME); m.w8(i); m.w8(pl[i].bot); m.wstr(pl[i].name); }
    void dropPlayer(int i, const char* why) { if (!link[i].used) return; say("%s %s", pl[i].name, why); link[i].reset(); pl[i].used = pl[i].alive = false; Msg m; m.w8(E_LEAVE); m.w8(i); emitEvent(m, i); }
    void hostHello(const sockaddr_in& from, Msg& m) {
        int ver = m.r8(); char nm[16]; m.rstr(nm); if (m.bad) return; int slot = -1; for (int i = 1; i < MAXP; i++) if (link[i].used && sameAddr(link[i].addr, from)) slot = i;
        Msg o; o.w32(NET_MAGIC); if (ver != NET_VERSION) { o.w8(P_REFUSE); o.wstr("other version"); sock.send(from, o); return; }
        if (slot < 0) { for (int i = 1; i < MAXP && slot < 0; i++) if (!pl[i].used) slot = i; if (slot < 0) for (int i = 1; i < MAXP && slot < 0; i++) if (pl[i].used && pl[i].bot) { slot = i; Msg l; l.w8(E_LEAVE); l.w8(i); emitEvent(l, -1); } if (slot < 0) { o.w8(P_REFUSE); o.wstr("server full"); sock.send(from, o); return; }
            if (!nm[0]) strcpy(nm, "player"); initPlayer(slot, nm, false, true); Link& k = link[slot]; k.reset(); k.used = true; k.addr = from; k.player = slot; k.lastRecv = netClock; say("%s joined", nm); Msg a; nameMsg(a, slot); emitEvent(a, slot); for (int i = 0; i < MAXP; i++) if (i != slot && pl[i].used) { Msg b; nameMsg(b, i); k.push(b); if (pl[i].alive) { Msg s; s.w8(E_SPAWN); s.w8(i); s.wv(pl[i].pos); s.wf(pl[i].yaw); s.w16(roundNo); k.push(s); } }
            for (size_t j = 0; j < drones.size(); j++) { const Drone& d = drones[j]; Msg s; s.w8(E_DRONE); s.w8(d.id); s.w8(d.mode); s.w8(d.target < 0 ? 255 : d.target); s.wv(d.pos); s.wv(d.vel); k.push(s); } }
        o.w8(P_WELCOME); o.w8(slot); o.w32(world.seed); o.w8(scoreLimit); o.w8(world.map); sock.send(from, o);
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
                else if (t == P_WELCOME && connecting) { int slot = m.r8(); u32 seed = m.r32(); int lim = m.r8(), map = m.r8(); if (m.bad || slot >= MAXP) continue; (void)seed; (void)map; connecting = false; clearMatch(); memset((void*)pl, 0, sizeof pl); me = slot; scoreLimit = lim; initPlayer(me, myName, false, false); roundNo = -1; rstate = RS_LOBBY; active = true; say("connected"); }
                else if (t == P_DATA && !connecting) { double st = m.r32() * 0.001; link[0].ack(m.r32()); readRound(m); int n = m.r8(); int sc[MAXP][5], ns = 0; for (int i = 0; i < n && i < MAXP && !m.bad; i++) { sc[ns][0] = m.r8(); sc[ns][1] = m.r8(); sc[ns][2] = m.r8(); sc[ns][3] = m.r8(); sc[ns][4] = m.r16(); ns++; } int k = m.r8(); for (int i = 0; i < k && !m.bad; i++) readState(m, st, -1); link[0].readEvents(m, [&](Msg& e) { onEvent(e, 0); }); if (!m.bad) for (int i = 0; i < ns; i++) if (sc[i][0] < MAXP) { pl[sc[i][0]].stars = sc[i][1]; pl[sc[i][0]].rkills = sc[i][2]; pl[sc[i][0]].inRound = sc[i][3] != 0; pl[sc[i][0]].pts = sc[i][4]; } }
            }
        }
        if (role == R_CLIENT) {
            if (connecting) { joinT += dt; if (netClock >= helloNext) { helloNext = netClock + 0.4; Msg h; h.w32(NET_MAGIC); h.w8(P_HELLO); h.w8(NET_VERSION); h.wstr(myName); sock.send(link[0].addr, h); } if (joinT > 8) { say("no answer"); lost = true; } } else if (netClock - link[0].lastRecv > 8) { say("lost the host"); lost = true; }
        } else for (int i = 1; i < MAXP; i++) if (link[i].used && netClock - link[i].lastRecv > 8) dropPlayer(i, "timed out");
        if (netClock >= netNext && active) {
            netNext = netClock + 1.0 / 40; u32 ms = (u32)(netClock * 1000);
            if (role == R_CLIENT && !connecting) { Msg o; o.w32(NET_MAGIC); o.w8(P_DATA); o.w32(ms); o.w32(link[0].lastIn); writeState(o, me); link[0].writeEvents(o); sock.send(link[0].addr, o); }
            if (role == R_HOST) for (int l = 1; l < MAXP; l++) if (link[l].used) { Msg o; o.w32(NET_MAGIC); o.w8(P_DATA); o.w32(ms); o.w32(link[l].lastIn); writeRound(o); int c = 0; for (int i = 0; i < MAXP; i++) c += pl[i].used; o.w8(c); for (int i = 0; i < MAXP; i++) if (pl[i].used) { o.w8(i); o.w8(pl[i].stars); o.w8(tmin(pl[i].rkills, 255)); o.w8(pl[i].inRound ? 1 : 0); o.w16(tmin(pl[i].pts, 65535)); } c = 0; for (int i = 0; i < MAXP; i++) c += pl[i].used && pl[i].alive && i != l; o.w8(c); for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && i != l) writeState(o, i); link[l].writeEvents(o); sock.send(link[l].addr, o); }
        }
    }

    // ---------------------------------------------------------------- one frame
    void update(float dt, Cmd* local) {
        now += dt; netPump(dt); if (lost) { leave(); return; } statusT = tmax(0.0f, statusT - dt); hitMark = tmax(0.0f, hitMark - dt * 1.6f); shake = tmax(0.0f, shake - dt * 2.5f);
        for (size_t i = 0; i < feed.size();) { feed[i].age += dt; if (feed[i].age > 7) feed.erase(feed.begin() + i); else i++; }
        if (active) for (int i = 0; i < MAXP; i++) {
            Player& p = pl[i]; if (!p.used) continue; if (!p.alive) { p.deadT += dt; if (ctf && mine(i) && rstate == RS_PLAY && p.deadT > CTF_RESPAWN) spawnOwned(i); continue; } if (p.remote) { interpolate(i, dt); continue; }   // no respawns: you wait for the next round
            if (rstate == RS_INTRO) { p.vel = mode == MODE_SKI ? V(0, 0, SKI_START_SPEED) : V(0, 0, 0); /* skiibal: held at the line, but already carrying speed down the hill for when it goes live */ if (local && i == me && !autoplay) { if (mode == MODE_POTARK) cubeLook(i, *local, dt); else if (mode == MODE_MOON) moonLook(i, local->dyaw, local->dpitch); else { p.yaw = wrapAngle(local->yaw); p.pitch = clampf(local->pitch, -1.5f, 1.5f); } } continue; }   // held at the start line
            if (p.bot || (i == me && autoplay)) { if (ctf) ctfBot(i, dt); else if (mode == MODE_SKI) skiBot(i, dt); else if (mode == MODE_POTARK) cubeBot(i, dt); else if (mode == MODE_TOWER) towerBot(i, dt); else if (mode == MODE_TRAIN) trainBot(i, dt); else if (mode == MODE_LOT) lotBot(i, dt); else if (mode == MODE_MOON) moonBot(i, dt); else if (mode == MODE_FIST) fistBot(i, dt); else if (mode == MODE_CAGE) cageBot(i, dt); else if (mode == MODE_DARK) darkBot(i, dt); else if (mode == MODE_JUNGLE) jungleBot(i, dt); else if (mode == MODE_RING) ringBot(i, dt); else botThink(i, dt); p.swayT += dt; continue; }
            if (local && ctf) { p.swayT += dt; ctfLocal(i, *local, dt); continue; }
            if (local && mode != MODE_MURK) { p.swayT += dt; if (mode == MODE_SKI) skiLocal(i, *local, dt); else if (mode == MODE_TOWER) towerLocal(i, *local, dt); else if (mode == MODE_TRAIN) trainLocal(i, *local, dt); else if (mode == MODE_LOT) lotLocal(i, *local, dt); else if (mode == MODE_MOON) moonLocal(i, *local, dt); else if (mode == MODE_FIST) fistMove(i, *local, dt); else if (mode == MODE_CAGE) cageLocal(i, *local, dt); else if (mode == MODE_DARK) darkLocal(i, *local, dt); else if (mode == MODE_JUNGLE) jungleLocal(i, *local, dt); else if (mode == MODE_RING) ringLocal(i, *local, dt); else cubeLocal(i, *local, dt); continue; }
            if (local) { p.swayT += dt; bool hold = p.scoped && local->sprint; p.holding = hold && p.breath > 0; p.breath = clampf(p.breath + (p.holding ? -dt / 4.5f : dt / 5), 0, 1); move(i, *local, dt); bool trig = local->fire && !p.fireLatch; if (!local->fire) p.fireLatch = false; if (trig) { p.fireLatch = true; vec3 sw = V(0, 0, 0); if (p.scoped) sw = swayOf(p); float y = p.yaw, pt = p.pitch; p.yaw += sw.x; p.pitch += sw.y; bool f = tryFire(i, 0); p.yaw = y; p.pitch = pt; if (f) { recoil += WPN[p.weapon].kick * (p.stanceF > 1.5f ? .55f : p.stanceF > .5f ? .8f : 1.0f); recoilYaw += WPN[p.weapon].kick * rnd(-.35f, .35f); shake = tmax(shake, p.weapon == W_RIFLE ? .7f : .6f); } } }
        }
        for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive) bodyTick(pl[i], dt);
        if (mode == MODE_MURK) stepHazards(dt); else { envFlash = tmax(0.0f, envFlash - dt * 4.5f); hurt = tmax(0.0f, hurt - dt * .8f); statik = 0; zap = 0; rainAmt = 0; }
        stepRound(dt); suddenStep(dt); stepRails(dt); stepGrens(dt); if (ctf) ctfStep(dt);
        if (mode == MODE_TOWER && rstate == RS_PLAY) for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && mine(i) && pl[i].pos.y < world.height(pl[i].pos.x, pl[i].pos.z) + .3f) hurtMine(i, 1000, C_LAVA);   // in the lava: with a jetpack, falling off isn't the end until you touch it
        if (mode == MODE_LOT) lotStep(dt);       // the +points floating up (the bullets do the popping, in stepBullets)
        if (mode == MODE_MOON) moonStep(dt);     // the frisbees
        if (mode == MODE_FIST) fistStep(dt);     // the gloves in flight, and the acid
        if (mode == MODE_CAGE) cageStep(dt);     // the shots
        if (mode == MODE_DARK) darkStep(dt);     // the lamps
        if (mode == MODE_JUNGLE) jungleStep(dt); // the void
        if (mode == MODE_RING) ringStep(dt);     // the rim falling away
        if (mode == MODE_TRAIN) trainStep(dt);  // falls, and the desert carrying off whatever lands on it
        stepBullets(dt); for (size_t i = 0; i < flashes.size();) { flashes[i].age += dt; if (flashes[i].age > (mode == MODE_DARK ? 1.2f : 0.35f)) { flashes[i] = flashes.back(); flashes.pop_back(); } else i++; }
        gibStep(dt);
        for (size_t i = 0; i < corpses.size();) { corpses[i].age += dt; if (corpses[i].rag.on) ragStep(corpses[i].rag, dt); if (corpses[i].age > 40) corpses.erase(corpses.begin() + i); else i++; }
        if (parts.size() > 1500) parts.erase(parts.begin(), parts.begin() + (parts.size() - 1500)); for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.age += dt; if (p.age > p.life) { parts[i] = parts.back(); parts.pop_back(); continue; } p.v.y -= p.grav * dt; if (mode == MODE_MOON && p.chunky) { p.v = p.v + moonPull(p.p) * dt; int hm; vec3 nn; if (moonHit(p.p, .02f, hm, nn)) { float vn = dot(p.v, nn); if (vn < 0) p.v = (p.v - nn * vn) * .3f; } } p.v = p.v * expf((p.chunky && p.grav > 5 ? -.3f : -1.8f) * dt);   /* blood flies; smoke and dust hang */ p.p += p.v * dt; if (p.grav > 0) { float h = world.below(p.p); if (p.p.y < h) { p.p.y = h + .01f; p.v = V(0, 0, 0); if (p.kind == 5) { p.rot += p.rotV * p.age; p.rotV = 0; } } } if (mode == MODE_TRAIN && p.p.y < .3f) p.p.z += TRAIN_SPEED * dt; i++; }
    }

#include "modes.inl"   // the party rounds, skiibal and potark: more members of Game
#include "sudden.inl"  // sudden death in every game, skiibal's snowballs, spires' jetpacks
#include "fist.inl"    // punchbowl: boxing gloves on an island in the acid
#include "cage.inl"    // panoptik: a bullet hell in a ring of laser cages
#include "dark.inl"    // blackout: revolvers in a room lit only by muzzle flashes
#include "jungle.inl"  // canopy: grapples and rockets in the trees over a void
#include "ring.inl"    // bullseye: a race to the middle over eight identical slices of platforms
#include "ctf.inl"  // capture the flag on murk's map, copied out like a checkerboard
};
