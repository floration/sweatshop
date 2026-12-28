// game.h - the run: skiing and tricks, the rifle, the skiers that come out of the trees to snowball you, gore, and the
// combo/score rules. Everything here is simulated at a fixed 120 Hz.
#pragma once
#include "world.h"
#include "audio.h"
#include "gear.h"
#include <unordered_set>

static Audio g_au;

// ---------------------------------------------------------------- run perks: every boss you kill drops one, you pick from three
// Each can be taken more than once (up to its max); they last the run.
enum { PK_HP, PK_HANDS, PK_POCKETS, PK_VAMP, PK_HANG, PK_BANG, PK_KNEES, PK_ADREN, PK_COLD, PK_WIND, PK_COUNT };
struct PerkDef { const char* name; const char* l1; const char* l2; int max; };
static const PerkDef PERKS[PK_COUNT] = {
    { "THICK SKIN",   "+25% max health,",           "and it fills up now",           3 },
    { "QUICK HANDS",  "reloads and the rifle bolt", "20% faster",                     3 },
    { "DEEP POCKETS", "+50% spare ammo and fuel,",  "and every gun topped up now",   2 },
    { "BLOODTHIRST",  "every kill gives back",      "+5 more health",                3 },
    { "HANG TIME",    "the combo bar lasts",        "35% longer",                     3 },
    { "BIG BANG",     "RPG blasts reach",           "30% further",                    2 },
    { "IRON KNEES",   "landings hurt far less and", "you can land a lot more crooked", 1 },
    { "ADRENALINE",   "+15% points on",             "everything",                     3 },
    { "COLD BLOODED", "snowballs and hits",          "hurt 20% less",                  3 },
    { "DEEP BREATH",  "health comes back sooner",   "and 50% faster",                 2 } };
static int g_perk[PK_COUNT] = {}; static bool g_perkPending = false;

// ---------------------------------------------------------------- tuning
// every number here lives in tune.h now, so the settings screen can change it while you play
#define GRAV T_GRAV
#define BALLG T_BALLG
#define COMBO_T (T_COMBOT * (1 + 0.35f * g_perk[PK_HANG]))
#define HANDS_K powf(0.8f, (float)g_perk[PK_HANDS])
#define BOLT_T (T_RIFLEBOLT * HANDS_K)
#define RELOAD_T (T_RIFLERELOAD * HANDS_K)
#define MAXHP (T_HP * (1 + 0.25f * g_perk[PK_HP]))
#define MAG ((int)T_RIFLEMAG)
#define AXE_T T_AXET
// the arsenal: 1 rifle, 2 AK, 3 RPG, 4 flamethrower, 5 axe
enum { W_RIFLE, W_MINI, W_RPG, W_FLAME, W_SAW, W_COUNT };
struct WDef { const char* name; int mag; float cycle, reload, adsFov; };
static WDef WD[W_COUNT] = { { "RIFLE", 5, 0.36f, 1.1f, 0 }, { "MINIGUN", 300, 0.034f, 1.8f, 58 }, { "RPG", 1, 0.25f, 1.15f, 56 },
                            { "FLAMER", 0, 0, 0, 0 }, { "CHAINSAW", 0, 0, 0, 0 } };
static void syncWeapons() {
    WD[W_RIFLE].mag = MAG; WD[W_RIFLE].cycle = BOLT_T; WD[W_RIFLE].reload = RELOAD_T;
    WD[W_MINI].mag = (int)T_AKMAG; WD[W_MINI].cycle = T_AKRATE; WD[W_MINI].reload = T_AKRELOAD * HANDS_K;
    WD[W_RPG].mag = (int)T_RPGMAG; WD[W_RPG].reload = T_RPGRELOAD * HANDS_K;
}
// n things scaled by a slider, rounding the fraction at random so 0.5x of 3 still sometimes gives 2
static int fxN(float n, float k) { float f = n * k; int i = (int)f; if ((float)(rand() % 1000) / 1000.0f < f - i) i++; return i; }

struct Input { float steer, airIn, flipIn; bool tuck, brake, jump, grab, fire, scope, reload; bool jumpHeld, charge; float push, notch; };   // charge: a human (hold space to charge the jump, release to go); the autopilot just presses. push: W / S, +1 / -1. notch: clicks of the wheel in the air, + a backflip

static float g_turnSens = 1;   // the player's own left / right sensitivity (options): how hard A and D turn you, and push you in the air. The autopilot doesn't use it

// a spring chasing a target: w how fast, z how much it's damped (under 1 it overshoots a little, which is what makes things look alive)
struct Spr { float x, v; void to(float target, float w, float z, float dt) { v += (w * w * (target - x) - 2 * z * w * v) * dt; x += v * dt; } };
struct EAnim { Spr cr, ln, tw, pt, hd, air; float fol, slam, gait, lastVy; bool was; };   // crouch, lean, twist, pitch, head, in the air; following a throw through, a slam. See anim.h
struct Player {
    vec3 pos, vel; float heading, flip, roll, flipV;
    float lookYaw, lookPitch, residYaw, residPitch, residRoll;
    bool ground; float airT, grabT, airMaxY;
    float hp, hurtT, crashT, crashSpin; bool dead; float deadT; float stumbleT, stumbleK;
    float boltT, reloadT, zoom, recoil;
    float tuckK, carve; u32 lastCloseTree; float startZ; float aliveT;
    float jumpBuf, coyote;
    float jumpCharge, jumpPow; bool charging, stomp;          // tap = a hop, hold = a full jump; stomp: driving down
    int mag[W_COUNT], weapon, lastWeapon; float switchT, heat, swingT, flameSnd, bloom; bool overheat, flameOn, rocketJ;
    float mgSpin, mgBarrel, mgSnd; int mgBurstKills;          // minigun: barrel spin 0..1, barrel angle, kills this burst
    float sawRev, sawSnd, sawHitT; bool sawHeld, sawWas;     // chainsaw: revs 0..1
    float res[W_COUNT];                                       // spare ammo: rounds / rockets / seconds of fuel (the rifle never runs out)
    bool grind; Rail rail; float railU, railV, railLat, railUp, railM, railCd, railSnd;   // sliding a rail: where along it, how fast, easing onto it, metres so far
    float slideT, iceK;                                       // edges knocked loose by a gun going off sideways; on lake ice 0..1
    vec3 trk, trkS; bool trkOn; float lastZ, lastX, treeLean; u32 lastBush;                        // ski tracks; last tick's spot (for the gates)
    float push, flipWant, flipT;                              // W / S: how much faster or slower you're going for it (-0.15..0.15). The wheel: flip still to come, and the wait before you straighten up
};
static Player P;
// ---- ammo: the rifle is bottomless; everything else runs dry and kills fill it back up
static bool g_attract = false;
static bool ammoFree() { return T_AMMOON < 0.5f || g_attract; }
static float resMax(int w) { return (w == W_MINI ? T_MINIRES : w == W_RPG ? T_RPGRES : w == W_FLAME ? T_FLFUEL : w == W_SAW ? T_SAWFUEL : 0) * (1 + 0.5f * g_perk[PK_POCKETS]); }
static bool fuelW(int w) { return w == W_FLAME || w == W_SAW; }
static bool outOf(int w) { if (w == W_RIFLE || ammoFree()) return false; return fuelW(w) ? P.res[w] <= 0 : P.mag[w] <= 0 && P.res[w] < 1; }
static float g_ammoFlash = 0;
struct Enemy {
    vec3 pos, vel; float heading, lean, vy, dhdt; int type; bool air, alive;
    float throwT, windT; int volley; float lat, fwd, wob, chainT; vec3 chainDir; vec3 jacket, pants, hat; u32 id; float anim, hitT;
    float hp, burnT, flinch;
    int mode; float modeT, minD, maxHp; int atk; vec3 spot;   // mode 0 normal, 1 winding up (charge / aim), 2 charging, 3 crouching for a ground pound, 4 in the air for one. spot: where blockers and snipers plant
    bool elite; int armor, cur;                                // elites: armour that soaks the first killing blow. cur: the boss move under way
    vec3 trk, trkS; bool trkOn;                                 // the end of the tracks he's leaving
    EAnim an;
    vec3 up; float pit, rol, spin, sndT; bool wild;             // the rare ones: how they sit on the slope, a rotor or a track going round, their noise. wild: the mountain set him alight, not you
    int who, nFlip, nSpin, tricks; long long score; float popT, fallT, airLen, airNow, flip, flipV, spinV; bool grab, bail;   // a rival (rival.h): which one, and the trick they're in the middle of (spin is theirs too)
    mutable int part; int st; u32 link, held; float ta, tb, lie, lg[4]; vec3 v2; bool told;   // the big cast (foes.h). part: what the last shot hit. st, ta, tb, v2: whatever that kind needs. link: whose partner. held: in whose claws. lie: how flat on the snow, 0..1. lg: legs, wings or eyes that have health of their own
};
// who's who: skiers, boarders and lobbers pace you and throw; rammers charge you down; blockers plant themselves on the run
// ahead; snipers stand on the treeline with a laser and a fast ice ball; and every kilometre a boss
enum { E_SKIER, E_BOARD, E_LOBBER, E_RAMMER, E_BLOCKER, E_SNIPER, E_YETI, E_KING, E_RIVAL, E_SLED, E_HELI, E_GROOM, E_CAT, E_WOLF };
#include "foes.h"   // and the other fifty: who they are, and what anybody wants to know about an enemy
// a boss's ground pound: a ring of snow rolling out across the slope. Be in the air when it reaches you
struct Wave { vec3 c; float r, maxR; bool hit, passed; };
static std::vector<Wave> WAVES;
static int g_guardQ = 0; static vec3 g_guardAt; static bool g_eliteTold = false; static float g_jumpAt = -9, g_stompAt = -99; static int g_taps = 0;   // royal guards waiting to be called in (spawned after the enemy loop)
// what the mountain is up to right now, if anything (events.h)
enum { EV_AVAL, EV_FIRE, EV_METEOR, EV_STORM, EV_QUAKE, EV_VOLC, EV_COUNT }; static const int EV_REG = EV_VOLC;   // (the volcano is a rare one: the rest take turns)
struct Happening { int kind; float t, dur, z, z1, sp, cd, snd, hurtCd, end; bool caught, close, burned; int hops, last; };   // z: the front of an avalanche, or where a fire starts (z1: ends). end: seconds since it was over, fading out
static Happening HV = { -1 }; static float g_evT = 95, g_rareT = 42; static int g_rareN = 0, g_rareLast = -1, g_evN = 0;
struct Rocket { vec3 p, v; float life, age; vec3 off; };   // off: from where it flies to where your tube is on the screen; fades as it goes
struct Ball { vec3 p, v; float life; bool whiz; float dmg; float rad; int kind; };   // kind 0 snow, 1 ice (sniper), 2 boulder (boss)
struct Gib { vec3 p, v, w; vec3 ax[3]; vec3 half; vec3 col; float life, bleed; int kind; };
struct Part { vec3 p, v; float life, max, size; vec3 col; int kind; };    // 0 blood 1 snow 2 mist 3 spark 4 chip 5 fire 6 smoke 7 just the light of a flash 8 flamer jet
struct Decal { vec3 p, n; float size, rot; vec3 col; };
struct Tracer { vec3 a, b; float t; };
struct Popup { char s[64]; float t; vec3 col; int size; };
struct Splat { float x, y, r, t; };

struct Score {
    long long total, pending, bestCombo; int mult; float comboT; int kills, streak, bestStreak, shots, hits, heads, tricks;
};

static int g_state = 0; enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_OVER };
static Score S;
static std::vector<Enemy> EN; static std::vector<Ball> BALLS; static std::vector<Gib> GIBS; static std::vector<Part> PARTS; static std::vector<Tracer> TRACERS;
static std::vector<Popup> POPS; static std::vector<Splat> SPLATS; static std::vector<Rocket> ROCKETS;
static Decal DECALS[1400]; static int g_decalN = 0, g_decalAt = 0;
static std::unordered_set<u32> g_deadSnowmen;
static float g_spawnT = 3, g_playT = 0, g_hitstop = 0, g_shake = 0, g_red = 0, g_white = 0, g_hitmark = 0, g_headmark = 0, g_slowmo = 1;
static bool g_god = false; static u32 g_enemyId = 1;
static float g_runSpeedMax = 0, g_lastKillDist = 0;
static float g_rush = 0, g_fovKick = 0, g_dip = 0;   // speed-feel: boost glow, FOV punch, landing camera dip
// Your hands are seen through a lens of their own, so the gun is the same size and shape whatever the field of view is doing. Things that
// leave the gun fly through the world, though, so they have to start where the gun LOOKS like it is: gunWorld takes a spot by the gun
// (metres right, up and ahead of the eye) to the place in the world that lands on the same pixel. drawGun keeps g_muz and g_port up to date
static float g_gunFov = 84; static vec3 g_muz = { 0.19f, -0.15f, 1.2f }, g_port = { 0.2f, -0.14f, 0.5f };
static float gunSpread(const Cam& c) { return tanf(c.fov * PI / 360) / tanf(g_gunFov * PI / 360); }
static vec3 gunWorld(const Cam& c, vec3 v) { const float k = gunSpread(c); return c.eye + c.r * (v.x * k) + c.u * (v.y * k) + c.f * v.z; }
static float g_bullet = 0, g_bannerT = 9; static char g_banner[64] = ""; static vec3 g_bannerCol = { 1, 1, 1 };   // special kills: slow-mo and a big banner
// difficulty: HARD is the game as tuned on the sliders; NORMAL and EASY scale the enemies down from there
struct Diff { const char* name; float dmg, throwR, aim, count, stumble, regen, bossHp, tell, bossGap, ammo; };
static const Diff DIFFS[3] = {
    { "EASY",   0.45f, 0.55f, 1.6f,  0.6f, 0.4f, 2.0f, 0.6f, 1.6f, 1.5f, 1.6f },
    { "NORMAL", 0.7f,  0.78f, 1.25f, 0.8f, 0.7f, 1.4f, 0.8f, 1.25f, 1.25f, 1.1f },
    { "HARD",   1.0f,  1.0f,  1.0f,  1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.7f } };   // last column: ammo from kills (and what you start with)
static int g_diff = 1; static long long g_bestM[NMTN][3] = {};   // one for every mountain and difficulty
#define g_bests g_bestM[g_mtn]
static long long g_style = 0;   // your points from tricks, rails and gates alone: what a rival is measured against
// the daily mountain: everyone gets the same one today (the date is the seed), with its own BEST that starts over at midnight
static bool g_daily = false; static int g_dailyDate = 0; static long long g_dailyBests[3] = { 0, 0, 0 };
static int todayKey() { SYSTEMTIME st; GetLocalTime(&st); return st.wYear * 10000 + st.wMonth * 100 + st.wDay; }
static bool dailyRoll() { int t = todayKey(); if (t == g_dailyDate) return false; g_dailyDate = t; for (auto& b : g_dailyBests) b = 0; return true; }
static long long& curBest() { return g_daily ? g_dailyBests[g_diff] : g_bests[g_diff]; }   // the BEST for this mode and difficulty
// a run played with the game's own sliders moved (see tunesChanged) doesn't count towards BEST; g_newBest: this run set one
static bool g_runTuned = false, g_newBest = false;
#define DF DIFFS[g_diff]
// a kill tops up the OTHER weapons a little (a boss, a lot): the gun that got it gets nothing back, so rifle kills feed the
// big guns and the big guns burn it. Harder difficulties give less.
static int killWeapon(int cause) { return cause == 8 ? W_MINI : cause == 3 ? W_RPG : cause == 4 ? W_FLAME : cause == 5 ? W_SAW : -1; }
static void ammoFromKill(float k, int from = -1) {
    if (ammoFree()) return; k *= T_AMMOKILL * DF.ammo;
    for (int w = 1; w < W_COUNT; w++) if (w != from) P.res[w] = tmin(resMax(w), P.res[w] + resMax(w) * k);
    g_ammoFlash = 1;
}
static float g_bossFree = 999;   // seconds since the last boss was gone
// peace and war: nobody throws anything until you start it. Go long enough without a fight and they settle down again.
static bool g_atWar = false; static float g_warT = 999, g_war = 0; static float g_nextBossT = 180; /* seconds of play */ static int g_bossN = 0; static int g_zone = -1;
struct RepEv { u32 key; float t; }; static RepEv g_rep[64]; static int g_repAt = 0;   // recent scoring moves, to spot repeats

// ---------------------------------------------------------------- helpers
static vec3 rndSphere() { for (;;) { vec3 v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); float l = dot(v, v); if (l > 0.01f && l <= 1) return v; } }
static float raySphere(vec3 o, vec3 d, vec3 c, float r) { vec3 m = o - c; float b = dot(m, d), cc = dot(m, m) - r * r; if (cc > 0 && b > 0) return -1; float disc = b * b - cc; if (disc < 0) return -1; float t = -b - sqrtf(disc); return t < 0 ? 0 : t; }
static vec3 flatv(vec3 v) { return V(v.x, 0, v.z); }
// gravity in the air gets heavier the faster you're going, so a jump at speed doesn't sail for ever
static float airGrav(vec3 v) { float k = clampf((len(flatv(v)) - T_AIRGRAV0) / tmax(1.0f, T_AIRGRAV1 - T_AIRGRAV0), 0, 1); return GRAV * (1 + (T_AIRGRAVX - 1) * k); }
// recoil: every shot shoves you the other way (minigun = thruster, RPG = a kick, rifle = a nudge). In the air that's all there is to
// it. On the snow the push runs along the slope: fired sideways it breaks your edges loose and slides you, fired behind you it drives you
// on, and fired ahead it brakes you a little, but never to a stop. A rocket fired at your feet lifts you right off them
static void airKick(vec3 dir, float k) {
    if (P.dead || P.crashT > 0) return;
    if (!P.ground) { P.vel = P.vel - dir * (k * T_RECOILAIR); return; }
    const float g = k * T_RECOILGND, sp = len(P.vel); if (g <= 0) return;
    const float ahead = sp <= 0 ? 0 : clampf((sp - 14) / 14, 0, 1) * 0.22f, behind = clampf((T_RUSHCAP - sp) / 18, 0, 1) * 0.6f;
    if (P.grind) { const float a = -(dir.x * P.rail.dx + dir.z * P.rail.dz) * g; P.railV = tmax(4.0f, P.railV + a * (a < 0 ? ahead : behind)); return; }
    vec3 push = dir * -g; push.y = tmin(push.y, 9.0f); if (k >= 6 && push.y > 3) { P.vel = P.vel + push; P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; P.pos.y += 0.04f; P.airMaxY = P.pos.y; return; }
    const vec3 n = groundN(P.pos.x, P.pos.z); push = push - n * dot(push, n); const vec3 f0 = V(sinf(P.heading), 0, cosf(P.heading)), f = norm(f0 - n * dot(f0, n)); const float a = dot(push, f); const vec3 side = push - f * a;
    P.vel = P.vel + f * (a * (a < 0 ? ahead : behind)) + side; P.slideT = tmin(0.45f, P.slideT + len(side) * 0.16f);
}
static void bodyBasis(float yaw, float flip, float roll, vec3& F, vec3& R, vec3& U) {
    vec3 F0 = V(sinf(yaw), 0, cosf(yaw)), R0 = V(cosf(yaw), 0, -sinf(yaw)), U0 = V(0, 1, 0);
    vec3 F1 = F0 * cosf(flip) + U0 * sinf(flip), U1 = U0 * cosf(flip) - F0 * sinf(flip);
    R = R0 * cosf(roll) + U1 * sinf(roll); U = U1 * cosf(roll) - R0 * sinf(roll); F = F1;
}
static void playerBasis(vec3& F, vec3& R, vec3& U) { bodyBasis(P.heading + P.residYaw, P.flip + P.residPitch, P.roll + P.residRoll, F, R, U); }
static bool flippingNow() { return fabsf(wrapAngle(P.flip)) > 0.7f || fabsf(P.flipV) > 3; }
#include "anim.h"
static vec3 listenerRight() { vec3 F, R, U; playerBasis(F, R, U); return R; }
static void sfxAt(int id, vec3 p, float gain, float ref, float rate = 1) { g_au.at(id, p - (P.pos + V(0, 1.5f, 0)), listenerRight(), gain, ref, rate); }

static void popup(const char* s, vec3 col, int size = 1) { if (!g_attract) LOG("  %s", s); Popup p; snprintf(p.s, sizeof p.s, "%s", s); p.t = 0; p.col = col; p.size = size; POPS.insert(POPS.begin(), p); if (POPS.size() > 7) POPS.pop_back(); }
static const vec3 C_GOLD = { 1.0f, 0.82f, 0.25f }, C_RED = { 1.0f, 0.25f, 0.2f }, C_WHITE = { 1, 1, 1 }, C_CYAN = { 0.4f, 0.95f, 1.0f }, C_PINK = { 1.0f, 0.45f, 0.8f }, C_GREEN = { 0.5f, 1.0f, 0.45f };

static int g_gatesHit = 0, g_gatesMiss = 0, g_grinds = 0, g_perfects = 0; static float g_grindM = 0;
#include "progress.h"   // the ski pass: xp, levels, goals, medals

// every scoring move kicks you downhill a little harder: the better you play, the faster you go
static void rush(float dv) {
    if (P.crashT > 0 || P.dead) return;
    vec3 h = flatv(P.vel); float s = len(h); if (s < 1) return;
    float add = dv * T_RUSH * clampf((T_RUSHCAP - len(P.vel)) / 18, 0, 1); P.vel = P.vel + h * (add / s);
    g_rush = tmin(1.0f, g_rush + dv * 0.12f); g_fovKick = tmin(T_FOVKICKMAX, g_fovKick + dv * T_FOVKICK);
    if (dv >= 2.5f) g_au.ui(S_WHIZ, 0.3f, 0.75f);
}
// going fast pays: every point is worth more the faster you're moving when you earn it
static float speedMul() {
    float kmh = len(P.vel) * 3.6f; if (P.crashT > 0 || P.dead) return 1;
    return (1 + clampf((kmh - T_SPDPTS0) / tmax(1.0f, T_SPDPTS1 - T_SPDPTS0), 0, 1) * (T_SPDPTSX - 1)) * (P.hp < MAXHP * 0.3f ? GM.lowHp : 1.0f);
}
static void event(const char* name, int pts, vec3 col, int multAdd = 1) {
    if (g_attract) return;
    goalCount(name); rush(1.0f + tmin(multAdd, 4) * 0.9f);
    pts = (int)(pts * T_PTS * speedMul() * (1 + 0.15f * g_perk[PK_ADREN]));
    // doing the same thing again within the window buys less and less combo time (and after a couple, no multiplier):
    // keep a combo alive by mixing it up, not by farming one move
    u32 key = 2166136261u; for (const char* c = name; *c && !(c[0] == ' ' && c[1] == '+'); c++) key = (key ^ (u8)*c) * 16777619u;
    int reps = 0; for (int i = 0; i < 64; i++) if (g_rep[i].key == key && g_playT - g_rep[i].t < T_REPWIN) reps++;
    g_rep[g_repAt] = { key, g_playT }; g_repAt = (g_repAt + 1) & 63;
    if (reps >= 3) multAdd = 0; else if (reps >= 1) multAdd = tmin(multAdd, 1);
    float give = COMBO_T * powf(T_REPKEEP, (float)reps);
    // the points themselves land in your score straight away; the combo only holds the multiplier bonus on top,
    // so a wipeout (or dying) can only ever cost you the bonus, never what you already earned
    S.total += pts; S.pending += pts; S.mult = tmin(99, S.mult + multAdd); S.comboT = tmax(S.comboT, give);
    char b[80]; if (reps > 0) { snprintf(b, sizeof b, "%s +%d  (again x%d)", name, pts, reps + 1); col = mix(col, V(0.6f, 0.6f, 0.65f), tmin(0.75f, reps * 0.3f)); } else snprintf(b, sizeof b, "%s +%d", name, pts);
    popup(b, col);
    g_au.ui(S_COMBO, 0.32f, 1 + tmin(S.mult, 24) * 0.045f);
}
static void styleEvent(const char* name, int pts, vec3 col, int multAdd = 1) { const long long was = S.total; event(name, pts, col, multAdd); g_style += S.total - was; }   // (what counts against a rival)
static void bank() {
    if (S.pending > 0 && S.mult > 0) {
        long long v = S.pending * S.mult; S.total += v - S.pending; if (v > S.bestCombo) S.bestCombo = v;
        char b[64]; snprintf(b, sizeof b, "+%lld", v); popup(b, C_GOLD, 2); g_au.ui(S_BANK, 0.45f, v > 5000 ? 0.85f : 1.0f);
        if (v >= 3000 && g_atWar) g_au.jungle.sting = true;
    }
    S.pending = 0; S.mult = 0; S.comboT = 0;
}
static void dropCombo(const char* why) {
    if (S.pending > 0 && S.mult > 1) { popup(why, C_RED, 1); g_au.ui(S_DROP, 0.45f); }
    S.pending = 0; S.mult = 0; S.comboT = 0;
}
// you pulled the trigger: now it's a fight
static void provoke() {
    g_warT = 0; if (g_atWar || g_attract) return;
    g_atWar = true; popup("NOW THEY'RE ANGRY", C_RED, 2); g_au.jungle.sting = true;
    for (auto& e : EN) e.throwT = tmin(e.throwT, rnd(0.6f, 1.6f));
}
// the hard ones: a rocket into a man in mid-air, cutting a man down while you're both flying, big collaterals.
// Slow-mo, a banner, a sting in the music, your weapon refilled and some health back.
static bool g_noRefill = false;   // set while the mountain is the one getting a special (a tree on a boss): no ammo for it
static void special(const char* name, int pts, int lvl, vec3 col) {
    if (g_attract) return;
    if (g_noRefill) { event(name, pts, col, 1 + lvl); snprintf(g_banner, sizeof g_banner, "%s", name); g_bannerT = 0; g_bannerCol = col; g_au.ui(S_SPECIAL, 0.85f); return; }
    event(name, pts, col, 1 + lvl);
    snprintf(g_banner, sizeof g_banner, "%s", name); g_bannerT = 0; g_bannerCol = col;
    g_bullet = tmax(g_bullet, T_SPECIAL * (0.7f + 0.3f * lvl)); g_white = tmax(g_white, 0.35f); g_fovKick = tmin(T_FOVKICKMAX + 6, g_fovKick + 6);
    g_au.ui(S_SPECIAL, 0.85f); g_au.jungle.sting = true;
    P.hp = tmin(MAXHP, P.hp + 8.0f * lvl + 6); int w = P.weapon; if (WD[w].mag > 0) { P.mag[w] = WD[w].mag; P.reloadT = 0; } P.heat = 0; P.overheat = false;
    if (w != W_RIFLE) P.res[w] = tmin(resMax(w), P.res[w] + resMax(w) * 0.5f);   // and half a load of spares for what's in your hands
    ammoFromKill(1.5f);
    popup("REFILLED + HEALTH", C_GREEN);
}

// ---------------------------------------------------------------- ski tracks: everyone on the snow leaves them
struct Track { vec3 a, b, sa, sb; vec3 n; float w; };          // from a to b, sa/sb the sideways direction at each end; w > 0 one wide groove, 0 a pair of skis
static const int TRACKS = 3000; static Track TRK[TRACKS]; static int g_trkN = 0, g_trkAt = 0;
static void trackStep(vec3 pos, float yaw, bool down, float wide, vec3& last, vec3& lastS, bool& on) {
    if (!down) { on = false; return; }
    if (on) { vec3 d = flatv(pos - last); float l = len(d); if (l < 1.5f) return; if (l > 8) on = false; }
    vec3 n = groundN(pos.x, pos.z), r = V(cosf(yaw), 0, -sinf(yaw)); r = norm(r - n * dot(r, n)); vec3 p = V(pos.x, meshH(pos.x, pos.z) + 0.05f, pos.z);
    if (on) { Track t = { last, p, lastS, r, n, wide }; TRK[g_trkAt] = t; g_trkAt = (g_trkAt + 1) % TRACKS; g_trkN = tmin(g_trkN + 1, TRACKS); }
    last = p; lastS = r; on = true;
}
static std::vector<vec3> g_terrDirty;   // spots where a shadow has gone: the drawing re-shades the snow there

// ---------------------------------------------------------------- slalom: how the course you're on is going
static struct Course { int k, chain, hit; u8 st[8]; float t; } g_course = { -1 };   // st: 0 to come, 1 through, 2 missed
static float g_zoneT = 9;   // since the last change of zone: its name shows at the top for a moment

// ---------------------------------------------------------------- particles, decals, gore
static void decal(vec3 p, float size, vec3 col) {
    if (T_DECALS < 1 && (float)(rand() % 1000) / 1000.0f >= T_DECALS) return;
    if (T_DECALS > 1) size *= sqrtf(T_DECALS);
    Decal& d = DECALS[g_decalAt]; g_decalAt = (g_decalAt + 1) % 1400; if (g_decalN < 1400) g_decalN++;
    d.p = V(p.x, meshH(p.x, p.z) + 0.05f, p.z); d.n = groundN(p.x, p.z); d.size = size; d.rot = rnd(0, 2 * PI); d.col = col;
}
static vec3 bloodCol() { float k = rnd(0.55f, 1.0f); return V(0.55f * k + 0.08f, 0.02f * k, 0.03f * k); }
static void part(vec3 p, vec3 v, float life, float size, vec3 col, int kind) { if (PARTS.size() > (size_t)T_PARTMAX) return; Part q = { p, v, life, life, size, col, kind }; PARTS.push_back(q); }
static void snowPuff(vec3 p, vec3 v, int n, float spread, float size = 0.25f) { n = fxN((float)n, T_SNOWFX); for (int i = 0; i < n; i++) part(p, v + rndSphere() * spread + V(0, rnd(0, spread * 0.6f), 0), rnd(0.4f, 1.0f), size * rnd(0.6f, 1.4f), V(0.95f, 0.97f, 1.0f) * rnd(0.88f, 1.0f), 1); }
static void addGib(vec3 p, vec3 v, vec3 half, vec3 col, int kind, float bleed) {
    if (GIBS.size() > (size_t)T_GIBMAX) GIBS.erase(GIBS.begin(), GIBS.begin() + tmin((int)GIBS.size(), 40));
    Gib g; g.p = p; g.v = v; g.w = rndSphere() * rnd(6, 22); g.ax[0] = V(1, 0, 0); g.ax[1] = V(0, 1, 0); g.ax[2] = V(0, 0, 1); g.half = half; g.col = col; g.life = T_GIBLIFE; g.bleed = bleed; g.kind = kind; GIBS.push_back(g);
}
// a man into a mass of blood and bones
static bool g_goreBurnt = false;
// what each weapon does to a body: how many flesh chunks of which size, and how tightly the mess follows the hit
// causes: 0 rifle, 1 chain reaction, 2 tree, 3 rpg, 4 fire, 5 chainsaw, 6 falling tree, 7 bowled over, 8 minigun
struct GoreProf { int medLo, medHi, big, huge; float spread, speed; };
static GoreProf goreProf(int cause) {
    switch (cause) {
    case 3: case 1: return { 10, 20, 0, 0, 0.55f, 1.35f };   // explosion: a burst of medium chunks blown away from the blast
    case 5:         return { 0, 0, 2, 0, 0.30f, 0.75f };     // chainsaw: cut in two, both halves thrown along the cut
    case 4:         return { 5, 10, 1, 0, 0.85f, 0.85f };    // fire: it pops, every which way
    case 8:         return { 3, 5, 1, 0, 0.30f, 1.0f };      // minigun: shredded out the back
    case 0:         return { 0, 0, 0, 1, 0.14f, 1.15f };     // sniper: one huge piece punched straight out the far side
    default:        return { 4, 6, 1, 0, 0.5f, 0.9f };       // trees, bowling, whatever else
    }
}
static int g_goreCause = 0;
static void foeBits(const Enemy& e, vec3 dir, float power);   // foeai.h
static void gore(const Enemy& e, vec3 dir, bool head, float power) {
    if (foeIs(e.type, FB_DRY)) { foeBits(e, dir, power); return; }   // (nothing in there to bleed)
    size_t g0 = GIBS.size(), p0 = PARTS.size(); power *= T_GOREPOW;
    GoreProf gp = goreProf(g_goreCause);
    float sc = enScale(e.type); vec3 base = e.pos, vel = e.vel * 0.85f; vec3 bone = V(0.93f, 0.90f, 0.80f);
    dir = norm(dir + V(0, 0.001f, 0));
    // everything leaves in a cone round the hit direction: tight for a bullet, wide for a blast, nearly round for fire
    float spread = clampf(1.0f - (1.0f - gp.spread) * T_GOREDIR, 0.05f, 1.0f);
    auto cone = [&]() { return norm(dir + rndSphere() * (spread * 2.2f) + V(0, 0.001f, 0)); };
    auto kick = [&](float k) { return vel + cone() * (rnd(6, 14) * k * power * gp.speed) + V(0, rnd(1.5f, 5) * k * T_GOREPOW, 0); };
    for (int r = 0, rn_ = fxN(1, T_GIBS); r < rn_; r++) {   // the skeleton (more than one at high settings, for the mess)
    addGib(base + V(0, 1.62f, 0) * sc, kick(head ? 1.6f : 1.0f), V(0.12f, 0.13f, 0.14f) * sc, bone, 1, 1.5f);                                     // skull
    addGib(base + V(0, 1.10f, 0) * sc, kick(0.8f), V(0.045f, 0.30f, 0.045f) * sc, bone, 2, 1.0f);                                                   // spine
    for (int i = 0; i < 4; i++) addGib(base + V(0, 1.0f + i * 0.08f, 0) * sc, kick(1.0f), V(0.17f, 0.025f, 0.07f) * sc, bone, 3, 0.4f);           // ribs
    for (int i = 0; i < 2; i++) addGib(base + V(i ? 0.12f : -0.12f, 0.5f, 0) * sc, kick(0.9f), V(0.04f, 0.24f, 0.04f) * sc, bone, 2, 0.8f);       // femurs
    for (int i = 0; i < 2; i++) addGib(base + V(i ? 0.3f : -0.3f, 1.2f, 0) * sc, kick(1.1f), V(0.03f, 0.17f, 0.03f) * sc, bone, 2, 0.6f);         // arms
    addGib(base + V(0, 0.95f, 0) * sc, kick(0.7f), V(0.14f, 0.09f, 0.12f) * sc, V(0.75f, 0.70f, 0.62f), 3, 1.0f);                                  // pelvis
    }
    {   // the flesh chunks, per weapon
        auto meat = [&](float s0, float s1, float k, float bleed) { float s = rnd(s0, s1) * sc * T_CHUNKSZ; vec3 c = mix(bloodCol() * 1.3f, V(0.62f, 0.2f, 0.2f), rnd(0, 0.35f));
            addGib(base + V(rnd(-.2f, .2f), rnd(0.6f, 1.5f), rnd(-.2f, .2f)) * sc, kick(k), V(s, s * rnd(0.7f, 1.1f), s * rnd(0.8f, 1.2f)), c, 4, bleed); };
        int nMed = fxN((float)(gp.medLo + rand() % (gp.medHi - gp.medLo + 1)), T_CHUNKS);
        for (int i = 0; i < nMed; i++) meat(0.10f, 0.15f, 1.15f, 2.0f);
        for (int i = 0, n = fxN((float)gp.big, T_CHUNKS); i < n; i++) meat(0.22f, 0.28f, 0.9f, 3.0f);
        for (int i = 0, n = fxN((float)gp.huge, T_CHUNKS); i < n; i++) meat(0.36f, 0.42f, 0.95f, 4.5f);
    }
    for (int i = 0; i < 3; i++) addGib(base + V(0, 1.1f, 0) * sc, kick(1.0f), V(0.16f, 0.11f, 0.03f) * sc, e.jacket, 5, 0.5f);                    // jacket
    addGib(base + V(0, 1.78f, 0) * sc, kick(1.4f) + V(0, 4, 0), V(0.13f, 0.07f, 0.13f) * sc, e.hat, 6, 0);                                         // beanie
    for (int i = 0; i < (runsOn(e.type) || ownBody(e.type) || e.type == F_FISHER || e.type == F_OWNER || e.type == F_LUMBER || e.type == F_SKATER ? 0 : e.type == 1 ? 1 : 2); i++) addGib(base + V(i ? 0.15f : -0.15f, 0.05f, 0), vel * 1.05f + V(rnd(-3, 3), rnd(4, 9), rnd(-3, 3)) + dir * 4,
        e.type == 1 ? V(0.2f, 0.025f, 0.7f) : V(0.05f, 0.02f, 0.85f), e.type == 1 ? V(0.15f, 0.9f, 0.4f) : V(0.95f, 0.8f, 0.15f), 7, 0);             // skis / board
    for (int i = 0, nb = fxN(140, T_BLOOD); i < nb; i++) part(base + V(rnd(-.2f, .2f), rnd(0.4f, 1.7f), rnd(-.2f, .2f)) * sc, kick(rnd(0.6f, 1.5f)), rnd(0.8f, 2.2f), rnd(0.05f, 0.13f), bloodCol(), 0);
    for (int i = 0, nb = fxN(22, T_BLOOD); i < nb; i++) part(base + V(0, rnd(0.8f, 1.6f), 0) * sc + rndSphere() * 0.4f, vel * 0.9f + cone() * rnd(2, 7) * gp.speed + rndSphere() * 1.5f, rnd(0.25f, 0.6f), rnd(0.10f, 0.26f), bloodCol() * rnd(0.8f, 1.5f), 2);
    if (gp.spread < 0.4f) for (int i = 0, nb = fxN(16, T_BLOOD); i < nb; i++)   // a bullet or a blade: a little back-spatter out of the entry side, the bulk out the exit
        part(base + V(0, rnd(0.9f, 1.5f), 0) * sc, vel - dir * rnd(1.5f, 4) + rndSphere() * 1.2f, rnd(0.3f, 0.7f), rnd(0.04f, 0.09f), bloodCol(), 0);
    for (int i = 0, ns = fxN(6, T_GIBS); i < ns; i++) addGib(base + V(rnd(-.2f, .2f), rnd(0.6f, 1.5f), rnd(-.2f, .2f)) * sc, vel * 0.9f + cone() * rnd(3, 8) * gp.speed + V(0, rnd(1, 4), 0), V(0.025f, rnd(0.08f, 0.16f), 0.025f) * sc, bone, 2, 0.3f);   // splinters
    for (int i = 0; i < 16; i++) { float a = rnd(0, 2 * PI), r = rnd(0, 1.6f * spread + 0.3f) * sqrtf(tmax(1.0f, T_BLOOD)); decal(base + V(cosf(a) * r, 0, sinf(a) * r) + flatv(dir) * rnd(0, 5.0f * (1.2f - spread)) * gp.speed, rnd(0.25f, 0.6f), bloodCol()); }   // the stain streaks off the way it went
    if (g_goreBurnt) {   // cooked: everything charred, and it smokes
        auto ch = [](vec3 c) { return mix(c * 0.3f, V(0.07f, 0.05f, 0.04f), 0.55f); };
        for (size_t i = g0; i < GIBS.size(); i++) { GIBS[i].col = GIBS[i].kind == 7 ? GIBS[i].col * 0.4f : ch(GIBS[i].col); GIBS[i].bleed *= 0.3f; }
        for (size_t i = p0; i < PARTS.size(); i++) PARTS[i].col = ch(PARTS[i].col);
        for (int i = 0; i < 26; i++) part(base + V(rnd(-.3f, .3f), rnd(0.4f, 1.8f), rnd(-.3f, .3f)) * sc, vel * 0.7f + rndSphere() * 3 + V(0, 2, 0), rnd(0.4f, 0.8f), rnd(0.2f, 0.4f), V(1.6f, rnd(0.6f, 1.0f), 0.2f), 5);
        for (int i = 0; i < 16; i++) part(base + V(0, rnd(0.6f, 1.8f), 0) * sc, vel * 0.5f + rndSphere() * 2 + V(0, 2.5f, 0), rnd(1.2f, 2.4f), rnd(0.3f, 0.6f), V(0.18f, 0.16f, 0.15f), 6);
    }
}

static bool killEnemy(Enemy& e, vec3 dir, bool head, int cause, float power = 1);   // false: a boss took the hit and is still standing
static bool gorgeRescue();   // hazards.h
static void hurtPlayer(float dmg, const char* why); static void stumble(float k, vec3 from);

// ---------------------------------------------------------------- trees coming down
static void woodChips(vec3 p, vec3 away, int n) { for (int i = 0; i < n; i++) part(p + rndSphere() * 0.2f, away * rnd(2, 6) + rndSphere() * 3 + V(0, rnd(1, 4), 0), rnd(0.6f, 1.3f), rnd(0.03f, 0.07f), V(0.55f, 0.4f, 0.24f) * rnd(0.7f, 1.1f), 4); }
static void fellTree(const Tree& t, vec3 push, bool score = true) {
    if (g_felled.count(t.id)) return;
    vec3 d = flatv(push); float l = len(d); d = l > 1e-3f ? d * (1.0f / l) : V(rnd(-1, 1), 0, 1); d = norm(d + V(rnd(-0.2f, 0.2f), 0, rnd(-0.2f, 0.2f)));
    Felled f = { t.x, t.z, t.h, d, 0, false }; g_felled[t.id] = f; g_treeDmg.erase(t.id); g_terrDirty.push_back(V(t.x, 0, t.z));
    vec3 base = V(t.x, t.y + 0.8f, t.z);
    woodChips(base, d, 22); sfxAt(S_TREE, base, 1.0f, 18, 0.55f); sfxAt(S_CHOP, base, 0.6f, 15, 0.5f);
    for (int i = 0; i < 30; i++) part(V(t.x, t.y + t.h * rnd(0.3f, 0.9f), t.z) + rndSphere() * t.h * 0.15f, d * rnd(1, 3) + rndSphere() * 1.5f, rnd(0.8f, 1.6f), rnd(0.15f, 0.35f), V(0.95f, 0.97f, 1.0f), 1);   // snow off the branches
    if (score && len(base - P.pos) < 120 && !g_attract) event("TIMBERRR", 50, V(0.75f, 0.55f, 0.3f));
}
// hits on a standing tree add up; enough of them and it goes over
static void damageTree(const Tree& t, float dmg, vec3 push, vec3 at) {
    if (g_felled.count(t.id)) return;
    float& hp = g_treeDmg[t.id]; hp += dmg; woodChips(at, push * -0.5f, 8);
    if (hp >= 1.0f) fellTree(t, push);
}
static void updateFelled(float dt) {
    for (auto it = g_felled.begin(); it != g_felled.end();) {
        Felled& f = it->second; f.t += dt;
        if (!f.landed && f.t > 1.05f) {   // it hits the snow: a thud, a wall of powder, and anyone under it is done
            f.landed = true; vec3 b = V(f.x, groundH(f.x, f.z), f.z);
            sfxAt(S_LAND, b + f.dir * f.h * 0.5f, 1.0f, 25, 0.6f); sfxAt(S_CRASH, b + f.dir * f.h * 0.5f, 0.5f, 20, 0.7f);
            if (len(b - P.pos) < 40) g_shake = tmax(g_shake, 0.5f);
            for (int i = 0; i < 8; i++) { vec3 p = b + f.dir * (f.h * (0.2f + i * 0.1f)); p.y = groundH(p.x, p.z) + 0.5f; snowPuff(p, V(0, 2, 0), 8, 3, 0.35f); }
            int n = 0;
            for (auto& e : EN) { if (!e.alive || (e.type == E_RIVAL && e.fallT > 0)) continue; /* (the tree a rival just skied into has done enough) */ vec3 r = flatv(e.pos - b); float a = dot(r, f.dir); if (a < 0.5f || a > f.h) continue; if (len(r - f.dir * a) < 1.6f * enScale(e.type)) { if (killEnemy(e, V(0, -1, 0) + f.dir * 0.3f, false, 6, 1.1f)) { n++; if (!g_attract) event("FLATTENED", 260, V(0.75f, 0.55f, 0.3f)); } } }
            if (n > 0) { g_hitmark = 0.25f; g_au.ui(S_KILL, 0.8f); }
            if (f.wild && !P.dead) { vec3 r = flatv(P.pos - b); const float a = dot(r, f.dir); if (a > 0.5f && a < f.h && len(r - f.dir * a) < 1.2f && P.pos.y < groundH(P.pos.x, P.pos.z) + 2.0f) { popup("A TREE CAME DOWN ON YOU", C_RED, 1); hurtPlayer(14, "COMBO FLATTENED"); stumble(0.8f, f.dir); } }
        }
        if (f.t > 8 && (P.pos.z - f.z > 260 || fabsf(P.pos.x - f.x) > 300)) it = g_felled.erase(it); else ++it;
    }
}

// ---------------------------------------------------------------- spawning
// how far through a "full run" you are, 0..1: the cast, the numbers, the throw rate and the aim all ramp with it
static float runProg() { return clampf(g_playT / (tmax(1.0f, T_RUNMIN) * 60), 0, 1); }
// and once that's over it goes on getting worse, for ever: 1 until then, a bit more every minute after. Nobody skis for ever
static float overK() { return 1 + T_OVERTIME * tmax(0.0f, g_playT / 60 - T_RUNMIN); }
static bool g_overTold = false;
static int g_seenKinds = 0;
static void spawnEnemy(int force = -1) {
    Enemy e = {}; float p = runProg(); vec3 fh = norm(flatv(P.vel)); if (len(flatv(P.vel)) < 3) fh = V(sinf(P.heading), 0, cosf(P.heading));
    // who: the cast grows over the run (18 min by default: boarders ~1, rammers ~2, blockers ~4, snipers ~6, lobbers ~8 min).
    // A new kind turns up as the very next spawn after it unlocks, so you always meet it
    int type = E_SKIER; float r = rnd();
    static const float UNLOCK[5] = { 0.05f, 0.12f, 0.22f, 0.33f, 0.45f }; static const int KIND[5] = { E_BOARD, E_RAMMER, E_BLOCKER, E_SNIPER, E_LOBBER };
    if (g_attract) type = r < 0.3f ? E_BOARD : E_SKIER;
    else if (force < 0) {
        bool fresh = false; for (int i = 0; i < 5; i++) if (p >= UNLOCK[i] && !(g_seenKinds & (1 << i))) { g_seenKinds |= 1 << i; type = KIND[i]; fresh = true; break; }
        if (!fresh) {
            if (r < 0.22f && p >= UNLOCK[0]) type = E_BOARD;
            else if (r < 0.36f && p >= UNLOCK[1]) type = E_RAMMER;
            else if (r < 0.47f && p >= UNLOCK[2]) type = E_BLOCKER;
            else if (r < 0.57f && p >= UNLOCK[3]) type = E_SNIPER;
            else if (r < 0.72f && p >= UNLOCK[4]) type = E_LOBBER;
        }
    }
    if (force >= 0) type = force;
    int side = rnd() < 0.5f ? -1 : 1; float ahead = isBoss(type) ? rnd(70, 95) : type == E_SNIPER ? rnd(150, 190) : type == E_BLOCKER ? rnd(110, 140) : rnd(-5, 85);
    vec3 at = P.pos + fh * ahead; float z = at.z; float x = pathX(z) + side * (type == E_SNIPER ? rnd(24, 34) : rnd(32, 50));
    if (const Site* s = caveIn(z, 30)) x = pathX(z) + side * (caveW(*s, z) - 2.0f);   // in a cave there's nowhere else
    for (int tries = 0; tries < 8; tries++) {   // not inside a trunk
        bool clear = true; forTrees(x, z, 2.5f, [&](const Tree& t) { float dx = t.x - x, dz = t.z - z; if (dx * dx + dz * dz < 2.0f) clear = false; });
        if (clear) break; x += side * 1.7f; z += rnd(-2, 2);
    }
    const Site* hs = HOLLOW && type != E_SNIPER && (force < 0 || isBoss(type)) ? caveIn(z) : 0; const float hu = hs ? side * rnd(2, caveW(*hs, z) - 7) : 0; if (hs) x = pathX(z) + hu;
    e.pos = V(x, groundH(x, z), z); e.vel = flatv(P.vel) * 0.7f; e.heading = atan2f(fh.x, fh.z); e.alive = true; e.id = g_enemyId++;
    if (hs) {   // in the hollow glacier they drop in through the ceiling
        const float top = caveY(z) + caveCeil(hu, caveW(*hs, z), caveH(*hs, z)); e.pos.y = tmax(e.pos.y, tmin(e.pos.y + 13, top - 2.6f * enScale(type))); e.air = true; e.vy = -2;
        for (int i = 0; i < 14; i++) part(V(x, tmin(top - 0.5f, e.pos.y + 4), z) + rndSphere() * 1.2f, rndSphere() * 3, rnd(0.6f, 1.2f), rnd(0.05f, 0.14f), V(0.70f, 0.90f, 1.0f), 4); if (!g_attract) sfxAt(S_ICE, e.pos, 0.8f, 18, rnd(0.8f, 1.1f)); }
    e.type = type;
    e.lat = (rnd(8, 22) + (e.type == 2 ? 6 : 0)) * side; e.fwd = rnd(-18, 32); e.wob = rnd(0, 10); e.throwT = rnd(1.5f, 3.0f);
    static const vec3 J[6] = { { 0.9f, 0.15f, 0.1f }, { 1.0f, 0.5f, 0.05f }, { 0.55f, 0.2f, 0.75f }, { 0.1f, 0.6f, 0.75f }, { 0.95f, 0.85f, 0.1f }, { 0.9f, 0.3f, 0.55f } };
    e.jacket = e.type == 1 ? V(0.25f, 0.75f, 0.2f) : e.type == 2 ? V(0.45f, 0.12f, 0.5f) : J[e.id % 6];
    e.pants = e.type == 2 ? V(0.12f, 0.12f, 0.14f) : V(0.15f, 0.17f, 0.25f) * rnd(0.8f, 1.3f); e.hat = J[(e.id * 7 + 3) % 6];
    e.hp = e.type == 2 ? T_LOBHP : T_ENHP;
    switch (e.type) {
    case E_RAMMER: e.jacket = V(0.1f, 0.1f, 0.12f); e.pants = V(0.08f, 0.08f, 0.1f); e.hat = V(0.95f, 0.1f, 0.08f); e.lat = rnd(10, 18) * side; e.fwd = rnd(-20, 10); break;   // black with a red helmet
    case E_BLOCKER: e.jacket = V(1.0f, 0.45f, 0.02f); e.pants = V(0.2f, 0.2f, 0.22f); e.hat = V(0.95f, 0.95f, 0.1f); e.hp = T_LOBHP * 1.5f;   // hi-vis, plants itself on the run ahead
        e.spot = V(pathX(z) + rnd(-7, 7), 0, z); break;
    case E_SNIPER: e.jacket = V(0.86f, 0.89f, 0.92f); e.pants = V(0.8f, 0.83f, 0.86f); e.hat = V(0.85f, 0.88f, 0.9f); e.spot = V(x, 0, z); e.throwT = rnd(0.5f, 1.5f); break;   // white camo on the treeline
    case E_YETI: e.jacket = V(0.93f, 0.94f, 0.97f); e.pants = V(0.88f, 0.9f, 0.94f); e.hat = V(0.55f, 0.62f, 0.75f); break;
    case E_KING: e.jacket = V(0.55f, 0.08f, 0.12f); e.pants = V(0.15f, 0.1f, 0.25f); e.hat = V(1.0f, 0.8f, 0.15f); break;
    case E_SLED: { static const vec3 C[4] = { { 0.95f, 0.42f, 0.04f }, { 0.12f, 0.62f, 0.30f }, { 0.82f, 0.10f, 0.10f }, { 0.14f, 0.36f, 0.85f } }; e.jacket = C[e.id & 3]; e.pants = V(0.14f, 0.14f, 0.17f); e.hat = V(0.92f, 0.92f, 0.90f); e.hp = 15 * T_RAREHP; e.lat = rnd(8, 14) * side; e.fwd = rnd(6, 22); break; }
    case E_HELI: e.jacket = V(0.78f, 0.10f, 0.08f); e.pants = V(0.92f, 0.92f, 0.92f); e.hat = V(0.15f, 0.16f, 0.18f); e.hp = 36 * T_RAREHP; break;
    case E_GROOM: e.jacket = V(0.80f, 0.13f, 0.08f); e.pants = V(0.95f, 0.62f, 0.08f); e.hat = V(0.95f, 0.75f, 0.10f); e.hp = 46 * T_RAREHP; e.lat = 0; break;
    case E_CAT: e.jacket = V(0.80f, 0.77f, 0.70f); e.pants = V(0.92f, 0.90f, 0.86f); e.hat = V(0.17f, 0.15f, 0.14f); e.lat = rnd(14, 20) * side; e.fwd = rnd(8, 24); break;
    case E_WOLF: { static const vec3 C[4] = { { 0.40f, 0.40f, 0.43f }, { 0.60f, 0.57f, 0.52f }, { 0.22f, 0.22f, 0.25f }, { 0.50f, 0.44f, 0.38f } }; e.jacket = C[e.id & 3]; e.pants = mix(e.jacket, V(0.90f, 0.88f, 0.84f), 0.6f); e.hat = e.jacket * 0.45f; e.lat = rnd(9, 15) * side; e.fwd = rnd(-8, 14); break; }
    default: if (isFoe(e.type)) { const FoeDef& d = foeOf(e.type); e.jacket = d.jacket; e.pants = d.pants; e.hat = d.hat; e.hp = d.hp * (tough(e.type) && e.type != F_LIFTER && e.type != F_BOB ? T_RAREHP * DF.bossHp : 1.0f); e.lat = rnd(7, 16) * side; e.fwd = rnd(-6, 24); }
    }
    if (isBoss(e.type)) { e.hp = e.maxHp = T_BOSSHP * DF.bossHp * (1 + 0.25f * g_bossN); e.lat = 0; e.fwd = 30; e.throwT = 2.0f; }
    // elites, late in the run: armour that takes the first killing blow; elite bosses get double health and new moves
    float mins = g_playT / 60.0f;
    if (!g_attract && mins >= T_ELITESTART) {
        if (isBoss(e.type)) { e.elite = true; e.hp = e.maxHp = e.hp * T_ELITEBOSSHP; }
        else if (tough(e.type)) { if (e.type != F_LIFTER && e.type != F_BOB) e.hp *= 1.4f; }   // (machines just get tougher, and nobody makes armour for a wolf)
        else if (!isRare(e.type) && !isFoe(e.type) && rnd() < T_ELITEMAX * clampf((mins - T_ELITESTART) / tmax(0.01f, T_ELITEFULL - T_ELITESTART), 0, 1)) { e.elite = true; e.armor = 1; }
    }
    e.maxHp = tmax(e.maxHp, e.hp);
    EN.push_back(e);
}

// ---------------------------------------------------------------- the player
static bool spared() {   // SECOND WIND: the first thing that would have killed you doesn't
    if (g_windLeft <= 0) return false; g_windLeft--; P.hp = 35; P.hurtT = 0; snprintf(g_banner, sizeof g_banner, "SECOND WIND"); g_bannerT = 0; g_bannerCol = C_GREEN; g_bullet = tmax(g_bullet, 0.8f); g_white = tmax(g_white, 0.5f); g_au.ui(S_SPECIAL, 0.8f, 1.2f); return true;
}
static const char* g_crashWhy = "";   // the last thing you hit (the ride test reads it)
static void crash(const char* why, float dmg) {
    if (P.stomp) g_stompAt = g_playT; P.stomp = false; P.charging = false;
    if (P.crashT > 0) return;
    g_crashWhy = why; P.push = P.flipWant = P.flipT = 0;
    P.rocketJ = false; P.crashT = T_CRASHT; P.crashSpin = (rnd() < 0.5f ? -1.0f : 1.0f) * T_CRASHROLL * (PI / 180) * 3.2f; P.vel = P.vel * 0.5f; g_rush = 0; g_fovKick = 0; g_shake = tmax(g_shake, 1.2f); g_red = tmax(g_red, 0.5f);
    if (!g_god && !g_attract && P.hp - dmg <= 0) bank(); else dropCombo("COMBO LOST"); popup(why, C_RED, 2); g_au.ui(S_CRASH, 0.8f); snowPuff(P.pos + V(0, 0.5f, 0), P.vel * 0.5f, 40, 4, 0.35f);
    if (!g_god && !g_attract) { P.hp -= dmg; P.hurtT = 0; if (P.hp <= 0 && !spared()) { P.hp = 0; P.dead = true; P.deadT = 0; g_au.ui(S_OVER, 0.7f); } }
}
// a stumble: the little brother of a wipeout. The view lurches, your steering goes loose for a moment and you
// lose a sliver of speed, but you stay on your feet and keep your line
static void stumble(float k, vec3 from) {
    if (P.dead || P.crashT > 0 || T_STUMBLE <= 0) return;
    k = clampf(k * T_STUMBLE, 0, 2);
    (void)from;   // no lurch, no loss of control: it just costs you speed and the combo
    P.vel = P.vel * (1 - clampf(T_STUMBLESPD * DF.stumble * k, 0, 0.6f));
    if (S.pending > 0) dropCombo("COMBO LOST");
    g_rush = 0; g_dip = tmax(g_dip, 0.1f + 0.1f * k); g_shake = tmax(g_shake, 0.4f + 0.3f * k);
    if (P.ground && len(P.vel) > 5) snowPuff(P.pos + V(0, 0.2f, 0), P.vel * 0.3f, (int)(10 + 20 * k), 2.5f, 0.3f);
}
static void hurtPlayer(float dmg, const char* why) {
    g_red = tmax(g_red, 0.75f); g_shake = tmax(g_shake, 0.7f); g_au.ui(S_HURT, 0.6f); g_au.ui(S_SNOWHIT, 0.7f);
    for (int i = 0; i < 4; i++) { Splat s = { rnd(80, 560.0f), rnd(50, 310.0f), rnd(25, 70), 0 }; SPLATS.push_back(s); }
    if (g_god || g_attract) return;
    dmg *= DF.dmg * overK() * powf(0.8f, (float)g_perk[PK_COLD]);
    if (P.hp - dmg <= 0) bank();   // going out on a combo still pays it
    else if (S.pending > 0) dropCombo(why);
    P.hp -= dmg; P.hurtT = 0;   // enemies hurt you, they never take your speed
    if (P.hp <= 0 && !spared()) { P.hp = 0; P.dead = true; P.deadT = 0; P.crashT = 3; P.crashSpin = T_CRASHROLL * (PI / 180) * 4.5f; g_au.ui(S_OVER, 0.7f); popup("WIPED OUT", C_RED, 2); }
}
// the body has just been re-pointed (locking onto a rail, a wipeout, getting up after one). d is how far
// the old facing was from the new heading. Any half-turn in that goes into your look direction, so the view and the
// crosshair stay exactly where you had them; only the little leftover swings back smoothly.
static void keepView(float d) {
    d = wrapAngle(d); float s = fabsf(d) > PI / 2 ? (d > 0 ? PI : -PI) : 0.0f;
    P.lookYaw = wrapAngle(P.lookYaw + s); P.residYaw = wrapAngle(d - s);
}
static bool g_perfect = false;
static void land() {
    vec3 n = groundN(P.pos.x, P.pos.z); float impact = -dot(P.vel, n);
    const float knees = g_perk[PK_KNEES] ? 1.35f : 1.0f, hurtAt = T_LANDHURT * (g_perk[PK_KNEES] ? 1.8f : 1.0f);   // IRON KNEES
    vec3 vh = flatv(P.vel); float velYaw = len(vh) > 1 ? atan2f(vh.x, vh.z) : P.heading, fl = wrapAngle(P.flip);
    bool clean = P.stomp || fabsf(fl) < tmin(3.1f, T_LANDFLIP * knees);   // a stomp always lands on its feet
    if (P.stomp) impact = tmin(impact, hurtAt * 0.9f);                     // and the legs take it
    P.vel = P.vel - n * dot(P.vel, n); P.pos.y = groundH(P.pos.x, P.pos.z); P.ground = true;
    float air = P.airT;
    // a proper trick set down dead square: nothing lost in the landing, and a kick out of it
    g_perfect = !P.stomp && air > 0.5f && fabsf(P.flip) > 4 && fabsf(fl) < T_PERFECT && impact <= hurtAt;
    // drifting a bit sideways, the skis keep pointing where they were and the edges bring you round: the view doesn't move. Only
    // when you're going somewhere else entirely (a rocket blew you there) do they turn to follow
    if (fabsf(wrapAngle(P.heading - velYaw)) > 1.2f) { keepView(P.heading - velYaw); P.heading = velYaw; }
    P.residPitch = fl; P.flip = P.flipV = 0;
    if (air > 0.3f && !clean) { P.airT = 0; crash("WIPEOUT", 18); return; }
    g_au.ui(S_LAND, clampf(0.2f + impact * 0.04f, 0.1f, 0.8f), 1.0f);
    g_dip = tmax(g_dip, clampf(impact * 0.028f, 0.04f, 0.45f)); g_shake = tmax(g_shake, clampf(impact * 0.035f, 0, 0.5f));
    snowPuff(P.pos, P.vel * 0.4f, (int)clampf(impact * 3, 4, 40), 2.5f, 0.3f);
    if (impact > hurtAt) { P.vel = P.vel * 0.8f; if (!g_god && !g_attract) { P.hp -= (impact - hurtAt) * 2.5f; P.hurtT = 0; g_red = tmax(g_red, 0.4f);
        if (P.hp <= 0 && !spared()) { P.hp = 0; bank(); P.dead = true; P.deadT = 0; P.crashT = 3; P.crashSpin = T_CRASHROLL * (PI / 180) * 4.5f; g_au.ui(S_OVER, 0.7f); popup("BROKE EVERYTHING", C_RED, 2); } } g_shake = tmax(g_shake, 0.6f); }
    else if (!g_perfect) P.vel = P.vel * (1 - tmin(0.15f, impact * 0.008f));
    P.airT = 0;
}
// the trick, scored on landing (the flip is read before land() clears it)
static void scoreTrick(float flipTot, float air, float grabT) {
    if (air < 0.35f) return;
    int flips = (int)floorf(fabsf(flipTot) / (2 * PI) + 0.5f);
    char name[64] = ""; int pts = 0, parts = 0;
    if (flips > 0) {
        static const char* M[5] = { "", "", "DOUBLE ", "TRIPLE ", "QUAD " }; strcat(name, M[tmin(flips, 4)]); strcat(name, flipTot > 0 ? "BACKFLIP" : "FRONTFLIP");
        pts += 600 * flips + 300 * flips * (flips - 1); parts += flips;
    }
    if (grabT > 0.25f) { if (name[0]) strcat(name, " + "); strcat(name, "MUTE GRAB"); pts += 80 + (int)(grabT * 220); parts++; }
    if (air > 1.6f) { if (name[0]) strcat(name, " + "); strcat(name, "BIG AIR"); pts += (int)(air * 120); parts++; }
    if (!parts && air > 0.8f) { strcpy(name, "AIR"); pts = (int)(air * 70); parts = 1; }
    if (!parts) return;
    S.tricks++; styleEvent(name, (int)(pts * T_TRICKPTS), C_CYAN, parts); if (GM.trickAmmo > 0 && !g_attract && (flips > 0 || grabT > 0.25f)) ammoFromKill(GM.trickAmmo * parts); g_au.ui(S_TRICK, 0.45f, 1 + tmin(parts, 6) * 0.04f);
}
static void doLanding() {
    float flipTot = P.flip, air = P.airT, grab = P.grabT;
    bool wasCrash = P.crashT > 0, stomp = P.stomp;
    if ((stomp || P.vel.y < -15) && iceAt(P.pos.x, P.pos.z)) { Hole h = { P.pos.x, P.pos.z, stomp ? 3.0f : 2.2f, 0.45f, 0 }; HOLES.push_back(h); }   // come down that hard and the ice goes, just after you've left
    land(); if (P.stomp) g_stompAt = g_playT; P.stomp = false;
    if (P.crashT > 0 && !wasCrash) return;
    scoreTrick(flipTot, air, grab);
    if (g_perfect && !P.dead) { g_perfects++; styleEvent("PERFECT LANDING", (int)T_PERFPTS, C_GOLD, 2); snowPuff(P.pos, P.vel * 0.5f, 30, 4, 0.3f); }
    if (stomp && !P.dead) {   // STOMP: a burst of snow off the landing that flattens anyone close
        snowPuff(P.pos, V(0, 2, 0), 70, 9, 0.5f); for (int i = 0; i < 40; i++) { float a = i * (2 * PI / 40); part(P.pos + V(sinf(a), 0.2f, cosf(a)) * 0.8f, V(sinf(a), 0.3f, cosf(a)) * rnd(10, 16) + P.vel * 0.5f, 0.45f, 0.35f, V(0.95f, 0.97f, 1), 1); }
        g_au.ui(S_BOOM, 0.7f, 0.7f); g_shake = tmax(g_shake, 0.9f); g_dip = tmax(g_dip, 0.35f);
        int n = 0;
        for (auto& e : EN) { if (!e.alive) continue; vec3 d = e.pos - P.pos; if (len(d) < T_STOMPR * (isBoss(e.type) ? 1.5f : 1.0f) && fabsf(d.y) < 3 && !e.held) { e.part = 0; if (killEnemy(e, norm(flatv(d) + V(0, 1.2f, 0)), false, 7, 1.5f)) n++; } }
        if (!g_attract) { if (n >= 2) { char b[32]; snprintf(b, sizeof b, "STOMPED x%d", n); special(b, 500 * n, n - 1, C_GOLD); } else event(n ? "STOMPED" : "STOMP", n ? 300 : 60, C_GOLD); }
    }
    if (P.rocketJ && air > 0.4f) event("ROCKET JUMP", 250, C_PINK);
    P.rocketJ = false;
}

// where this jump comes down: the arc run forward with the same air physics. kind 0 clean snow, 1 a hard (hurting) landing,
// 2 something solid there (a tree, a rock, a cabin)
static bool predictLanding(vec3& at, int& kind) {
    if (P.ground || P.dead || P.crashT > 0) return false;
    vec3 p = P.pos, v = P.vel; const float dt = 1.0f / 40;
    for (int i = 0; i < 320; i++) {
        v.y -= (P.rocketJ ? GRAV : airGrav(v)) * dt; v = v * (1 - T_AIRDRAG * len(v) * dt); p = p + v * dt;
        if (inGorge(p.x, p.y, p.z)) { kind = 2; const Site& s = siteAt(p.z); at = V(p.x, s.yb, s.z + GORGEW + 2); return true; }   // short of the far side
        float h = groundH(p.x, p.z); if (p.y > h) continue;
        at = V(p.x, h, p.z); vec3 n = groundN(p.x, p.z); kind = (P.stomp ? 0 : -dot(v, n) > T_LANDHURT * (g_perk[PK_KNEES] ? 1.8f : 1.0f) ? 1 : 0);
        bool solid = false;
        forTrees(p.x, p.z, 3.0f, [&](const Tree& t) { float dx = t.x - p.x, dz = t.z - p.z; if (dx * dx + dz * dz < (t.r + 0.8f) * (t.r + 0.8f)) solid = true; });
        forRocks(p.x, p.z, 7, [&](const Rock& r) { float dx = r.x - p.x, dz = r.z - p.z, rr = r.s * 1.05f + 0.7f; if (dx * dx + dz * dz < rr * rr) solid = true; });
        { Cabin c; if (cabinNear(p.x, p.z, c, 1.2f)) solid = true; }
        if (solid) kind = 2;
        return true;
    }
    return false;
}
// ---------------------------------------------------------------- grinding: drop onto a rail (or ski up its ramp) and you lock on
static float railSlope(const Rail& r, float u) { return (railY(r, u + 0.6f) - railY(r, u - 0.6f)) / 1.2f; }
static bool tryRail(bool air) {
    if (P.grind || P.railCd > 0 || P.dead || P.crashT > 0) return false;
    bool got = false; vec3 vh = flatv(P.vel); float sp = len(vh); if (sp < 5) return false;
    auto onto = [&](const Feature& f) { for (int i = 0; i < f.nRail && !got; i++) {
        const Rail& r = f.r[i]; float u, lat; railUV(r, P.pos.x, P.pos.z, u, lat); if (u < 0 || u > r.len - 2 || fabsf(lat) > T_RAILASSIST) continue;
        float along = vh.x * r.dx + vh.z * r.dz, ry = railY(r, u), sl = railSlope(r, u);
        if (air) { if (along < sp * 0.8f || P.vel.y - along * sl > 1.0f || P.pos.y > ry + 0.12f || P.pos.y < ry - 0.7f) continue; }   // coming down onto it
        else if (along < sp * 0.93f || fabsf(lat) > (u < 6 ? T_RAILASSIST * 0.8f : 0.45f)) continue;                                  // up the ramp, or along it
        got = true; vec3 T = norm(V(r.dx, sl, r.dz)); float yaw = atan2f(r.dx, r.dz), flip = P.flip, airT = P.airT, grab = P.grabT;
        keepView(P.heading - yaw); P.residPitch = wrapAngle(P.flip); P.heading = yaw; P.flip = P.flipV = 0; P.airT = P.grabT = 0;
        if (P.stomp) { P.stomp = false; g_stompAt = g_playT; } P.rocketJ = false;
        P.grind = true; P.ground = true; P.rail = r; P.railU = u; P.railLat = lat; P.railUp = P.pos.y - ry; P.railM = 0; P.railSnd = 0; P.railV = tmax(5.0f, dot(P.vel, T)); P.vel = T * P.railV;
        g_au.ui(S_BOLT, 0.35f, 0.8f); g_dip = tmax(g_dip, 0.1f);
        if (air) scoreTrick(flip, airT, grab);
    } };
    forFeatures(P.pos.z - 42, P.pos.z + 1, onto);
    if (!got) for (auto& e : EN) if (e.alive && e.type == F_SNAKE && e.st == 0) { Feature f = {}; f.nRail = 1; f.r[0] = snakeRail(e); onto(f); }   // that one's a snake. You don't know that yet
    return got;
}
static void endGrind() {
    if (!P.grind) return; P.grind = false; P.railCd = 0.35f; if (P.railM < 4) return;
    g_grinds++; g_grindM += P.railM; char b[40]; snprintf(b, sizeof b, "GRIND +%dm", (int)P.railM); styleEvent(b, (int)(P.railM * T_GRINDPTS), V(0.7f, 0.85f, 1.0f), 2);
}
static void grindStep(float dt, const Input& in) {
    const Rail& r = P.rail; float sl = railSlope(r, P.railU), k = sqrtf(1 + sl * sl);
    P.railV += (-GRAV * sl / k - T_RAILDRAG - T_DRAG * P.railV * P.railV) * dt; P.railV = tmax(4.0f, P.railV);
    P.railU += P.railV / k * dt; P.railM += P.railV * dt; P.railLat *= expf(-dt * 12); P.railUp *= expf(-dt * 14);
    vec3 right = V(r.dz, 0, -r.dx), T = norm(V(r.dx, sl, r.dz));
    P.pos = V(r.x + r.dx * P.railU, railY(r, P.railU) + P.railUp, r.z + r.dz * P.railU) + right * P.railLat; P.vel = T * P.railV;
    P.roll += (sinf(P.aliveT * 7) * 0.05f - P.roll) * tmin(1.0f, dt * 10);
    if (rnd() < 0.6f) part(P.pos + right * rnd(-0.2f, 0.2f), P.vel * 0.45f + right * rnd(-3, 3) + V(0, rnd(0.5f, 3), 0), rnd(0.12f, 0.35f), 0.035f, V(1.6f, 1.1f, 0.45f), 3);
    P.railSnd -= dt; if (P.railSnd <= 0) { P.railSnd = 0.13f; g_au.ui(S_GRIND, 0.22f, 0.8f + P.railV * 0.012f + rnd(-0.03f, 0.03f)); }
    bool jump = P.jumpBuf > 0;
    if (jump) { P.jumpBuf = 0; P.vel = P.vel + V(0, T_JUMP * P.jumpPow + 0.6f, 0) + right * (in.steer * 3.0f); g_au.ui(S_JUMP, 0.45f); }   // A / D as you jump picks the side
    if (jump || P.railU > r.len - 0.1f) { endGrind(); P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; P.airMaxY = P.pos.y; if (jump) P.coyote = 0; }
}
// ---------------------------------------------------------------- slalom: between the poles counts; each one in a row pays more and shoves you on
static void gateStep() {
    float z0 = P.lastZ, x0 = P.lastX, z = P.pos.z; P.lastZ = z; P.lastX = P.pos.x; if (z <= z0 || z - z0 > 3 || P.dead) return;
    const Feature& f = featureOf((int)floorf(z / FSEG)); if (!f.nGate) return;
    if (g_course.k != f.k) { g_course = Course(); g_course.k = f.k; }
    for (int i = 0; i < f.nGate; i++) {
        const Gate& g = f.g[i]; if (g.z <= z0 || g.z > z || g_course.st[i]) continue;
        float x = lerpf(x0, P.pos.x, (g.z - z0) / (z - z0)); g_course.t = 0;
        if (fabsf(x - g.x) > GATEW + 0.2f || P.crashT > 0) {
            g_course.st[i] = 2; g_gatesMiss++; if (g_course.chain > 0 && !g_attract) popup("GATE MISSED", V(0.7f, 0.7f, 0.75f)); g_course.chain = 0; continue; }
        g_course.st[i] = 1; g_course.chain++; g_course.hit++; g_gatesHit++;
        for (int s = -1; s <= 1; s += 2) snowPuff(V(g.x + s * GATEW, groundH(g.x + s * GATEW, g.z) + 0.3f, g.z), P.vel * 0.2f, 8, 2.5f, 0.25f);
        char b[40]; snprintf(b, sizeof b, "GATE %d", g_course.chain); styleEvent(b, (int)(T_GATEPTS * g_course.chain), P.ground ? C_CYAN : C_PINK);
        if (g_course.hit == f.nGate && !g_attract) { styleEvent("CLEAN COURSE", (int)(T_GATEPTS * 20), C_GOLD, 3); g_au.ui(S_STREAK, 0.5f); g_fovKick = tmin(T_FOVKICKMAX, g_fovKick + 5); }
    }
}
#include "cave.h"   // icicles, wall rides
#include "lava.h"   // pits, streams, lava caves
static void updatePlayer(float dt, const Input& in) {
    P.aliveT += dt; P.hurtT += dt; P.railCd = tmax(0.0f, P.railCd - dt); P.treeLean = tmax(0.0f, P.treeLean - dt * 0.3f);
    if (P.stumbleT > 0) P.stumbleT -= dt; else P.stumbleK = tmax(0.0f, P.stumbleK - dt * 4);
    P.residYaw *= expf(-dt * T_LANDSWING); P.residPitch *= expf(-dt * T_LANDSWING); P.residRoll *= expf(-dt * T_LANDSWING * 0.75f);
    if (!P.dead && P.hurtT > 3.0f - 0.9f * g_perk[PK_WIND] && P.hp < MAXHP) P.hp = tmin(MAXHP, P.hp + T_REGEN * DF.regen * (1 + 0.5f * g_perk[PK_WIND]) * dt);
    // the rifle's clock
    // the weapon's clock
    int w = P.weapon; const WDef& wd = WD[w];
    P.recoil *= expf(-dt * 9); P.bloom *= expf(-dt * 4); if (P.boltT > 0) { P.boltT -= dt; } if (P.switchT > 0) P.switchT -= dt; if (P.swingT > 0) P.swingT -= dt;
    g_ammoFlash = tmax(0.0f, g_ammoFlash - dt * 1.5f);
    if (P.reloadT > 0) { P.reloadT -= dt; if (P.reloadT <= 0) {
        if (w == W_RIFLE || ammoFree()) P.mag[w] = wd.mag;
        else { int take = tmin(wd.mag - P.mag[w], (int)P.res[w]); P.mag[w] += take; P.res[w] -= (float)take; }   // reloads come out of the spares
        g_au.ui(S_MAGIN, 0.4f, w == W_RPG ? 0.7f : 1.0f); } }
    bool spares = w == W_RIFLE || ammoFree() || P.res[w] >= 1;
    if (wd.mag > 0 && spares && !P.dead && P.reloadT <= 0 && P.switchT <= 0 && P.mag[w] < wd.mag && (in.reload || (P.mag[w] == 0 && P.boltT <= 0))) { P.reloadT = wd.reload; g_au.ui(S_MAGOUT, 0.4f, w == W_RPG ? 0.7f : 1.0f); }
    if (!P.flameOn) { P.heat = tmax(0.0f, P.heat - dt * T_FLCOOL * (P.overheat ? 0.7f : 1.0f)); if (P.overheat && P.heat < 0.3f) P.overheat = false; }
    P.flameOn = false;
    bool canAim = w == W_RIFLE || w == W_MINI || w == W_RPG;
    float zt = in.scope && canAim && P.reloadT <= 0 && P.switchT <= 0 && P.crashT <= 0 && !P.dead ? 1.0f : 0.0f; P.zoom += (zt - P.zoom) * tmin(1.0f, dt * 14);

    vec3 n = groundN(P.pos.x, P.pos.z); float speed = len(P.vel);
    P.carve = 0;
    if (P.crashT > 0 || P.dead) {
        // tumbling: no control, the body rolls, the snow slows you
        P.grind = false;
        P.crashT -= dt; if (P.dead) P.deadT += dt;
        P.roll += P.crashSpin * dt; P.crashSpin *= expf(-dt * 3.2f);   // a lurch onto your side, not a barrel roll
        P.flip *= expf(-dt * 5);   // and whatever flip you went down in eases out instead of hanging there
        P.vel.y -= GRAV * dt; P.pos = P.pos + P.vel * dt; float h = groundH(P.pos.x, P.pos.z);
        if (P.pos.y <= h) { P.pos.y = h; P.vel = P.vel - n * dot(P.vel, n); float s = len(P.vel); if (s > 0) P.vel = P.vel * (tmax(0.0f, s - 9 * dt) / s); P.ground = true; }
        if (speed > 4 && rnd() < 0.5f) snowPuff(P.pos + V(0, 0.3f, 0), P.vel * 0.3f, 1, 1.5f, 0.3f);
        if (P.crashT <= 0 && !P.dead) {
            vec3 vh = flatv(P.vel); float vy = len(vh) > 2 ? atan2f(vh.x, vh.z) : atan2f(pathX(P.pos.z + 20) - P.pos.x, 20.0f);
            keepView(P.heading + P.residYaw - vy); P.heading = vy; P.residPitch = wrapAngle(P.flip); P.flip = 0; P.residRoll = wrapAngle(P.roll); P.roll = 0; P.crashT = 0;
        }
        goto hits;   // still solid while you tumble: no sliding into cabins and rocks
    }
    P.tuckK += ((in.tuck ? 1.0f : 0.0f) - P.tuckK) * tmin(1.0f, dt * 12);
    // jump buffering + coyote time: a press just before the lip or just after it still counts
    // tap space for a hop, hold it and let go for a full jump; in the air, press it to STOMP straight down
    if (P.ground) P.coyote = T_COYOTE; else P.coyote -= dt;
    {   bool canJump = P.ground || P.coyote > 0, go = false;
        if (!in.charge) { if (in.jump) { go = true; P.jumpPow = 1; } }   // the autopilot: a press is a full jump
        else if (in.jump && !canJump && P.airT > 0.12f && !P.stomp && P.crashT <= 0 && !P.dead
                 && g_playT - g_stompAt > T_STOMPCD && P.pos.y - groundH(P.pos.x, P.pos.z) > T_STOMPMIN) {
            // no hop-stomp spam: it needs real air, and a rest between
            P.stomp = true; P.vel.y = tmin(P.vel.y, -T_STOMPV); P.flipV = 0; P.charging = false;
            g_au.ui(S_WHIZ, 0.6f, 0.6f); g_fovKick = tmin(T_FOVKICKMAX + 6, g_fovKick + 4);
        }
        // the charge survives the little hops off bumps at speed (it used to restart from zero on every one, so you only ever got the tap);
        // let go while briefly airborne and the jump is buffered for the landing
        else if (in.jumpHeld && (P.charging || canJump)) { if (!P.charging) { P.charging = true; P.jumpCharge = 0; } P.jumpCharge += dt; }
        else if (P.charging || (in.jump && !in.jumpHeld && canJump)) {   // let go (or a tap too quick to see held): jump, as big as the charge
            float k = clampf(P.jumpCharge / tmax(0.01f, T_JUMPCHARGE), 0, 1); P.jumpPow = T_JUMPTAP + (1 - T_JUMPTAP) * k; P.charging = false; go = true;
            if (k > 0.8f) g_taps = -99; else if (++g_taps == 3 && !g_attract) popup("HOLD SPACE, THEN LET GO: MUCH HIGHER", C_CYAN, 1);   // (three little hops in a row, and never a real one: once a run)
        }
        if (!in.jumpHeld && !go) P.charging = false;
        if (go) { P.jumpBuf = T_JUMPBUF > 0 ? T_JUMPBUF : dt * 0.5f; g_jumpAt = g_playT; } else P.jumpBuf -= dt;
    }
    if (!P.ground && P.jumpBuf > 0 && P.coyote > 0) {
        P.vel.y = tmax(P.vel.y, 0.0f) + T_JUMP * P.jumpPow + 0.2f; P.jumpBuf = 0; P.coyote = 0; g_au.ui(S_JUMP, 0.45f); snowPuff(P.pos, P.vel * 0.2f, 10, 1.5f);
    }
    // W / S: a little faster or slower than the mountain has you going, 15% at the most. Your speed is scaled by exactly what the
    // factor changed by, so letting go gives back what it took and nothing can add up from jump to jump. On the snow S is the brake
    if (!P.grind) {
        float to = clampf(in.push, -1, 1) * T_PUSH; if (P.ground && in.brake) to = tmin(P.push, 0.0f);
        const float was = P.push; P.push += clampf(to - was, -T_PUSHRATE * dt, T_PUSHRATE * dt);
        const float k = (1 + P.push) / (1 + was); P.vel.x *= k; P.vel.z *= k; if (P.ground) P.vel.y *= k;
    }
    if (P.ground || P.grind || P.stomp) P.flipWant = P.flipT = 0;
    if (P.grind) grindStep(dt, in);
    else if (P.ground) {
        vec3 g = V(0, -GRAV, 0), gt = g - n * dot(g, n);
        // on lake ice the skis still turn but hardly anything holds: you keep going where you were going. A gun fired sideways does the same for a moment
        const float ice = iceAt(P.pos.x, P.pos.z) ? 1.0f : caveIce(P.pos.x, P.pos.z) ? (caveRiver(siteAt(P.pos.z), P.pos.z) ? 0.75f : 0.35f) : 0.0f; P.iceK += (ice - P.iceK) * tmin(1.0f, dt * 8);   // (the walls of a cave are only glazed: you can hold an edge on them)
 P.slideT = tmax(0.0f, P.slideT - dt);
        const float bite = lerpf(1.0f, tmin(1.0f, 0.15f * GM.ice), P.iceK) * (P.slideT > 0 ? 0.35f : 1.0f);
        float turn = (T_TURN - tmin(T_TURN * 0.3f, speed * T_TURNLOSS)) * (in.brake ? 1.25f : 1.0f) * (in.charge ? g_turnSens : 1.0f);
        P.heading += in.steer * turn * dt * (1 - 0.65f * P.stumbleK);   // stumbling: the edges barely bite
        if (P.stumbleT > 0) P.heading += sinf(P.aliveT * 23) * 0.9f * P.stumbleK * dt;    // and the skis wobble
        vec3 f = V(sinf(P.heading), 0, cosf(P.heading)); f = norm(f - n * dot(f, n)); vec3 side = norm(cross(n, f));
        P.vel = P.vel + gt * dt;
        float vf = dot(P.vel, f), vs = dot(P.vel, side);
        // backwards is just forwards the other way round: if you're sliding tail-first the skis swap ends (the body turns round smoothly)
        if (vf < -2.5f) { P.heading = wrapAngle(P.heading + PI); P.lookYaw = wrapAngle(P.lookYaw - PI); /* the view stays put */ f = f * -1.0f; side = side * -1.0f; vf = -vf; vs = -vs; }
        float grip = (in.brake ? T_GRIP * 1.4f : T_GRIP) * bite; float nvs = vs * expf(-grip * dt); float lost = fabsf(vs - nvs);
        // the sideways speed the edges bite off is redirected along the skis, but only ever as energy, never more:
        // carving can keep your speed through a turn, it can't add to it (the old linear version pumped speed out of thin air)
        { float k = in.brake ? 0.1f : T_CARVEKEEP, e = vf * vf + (vs * vs - nvs * nvs) * k; vf = (vf >= 0 ? 1 : -1) * sqrtf(tmax(0.0f, e)); }
        vs = nvs; P.carve = tmin(1.0f, lost * 12);
        // no tuck: speed comes from the mountain (W only adds its 15%, above). (You still skate on your own when nearly stopped, so a flat never strands you.)
        const float bk = lerpf(1.0f, tmin(1.0f, 0.3f * GM.ice), P.iceK);
        float c = T_DRAG * (1 - 0.5f * P.iceK) + (in.brake ? 0.012f * T_BRAKE / 6.5f * bk : 0), fr = T_FRICT * (1 - 0.8f * P.iceK) + (in.brake ? T_BRAKE * bk : 0);
        c /= (1 + P.push) * (1 + P.push);   // (so the speed it settles at moves by the same 15%)
        float drag = (c * speed * speed + fr) * dt; vf = vf >= 0 ? tmax(0.0f, vf - drag) : tmin(0.0f, vf + drag);
        if (!in.brake && vf < T_SKATESPD) vf += T_SKATEACC * dt;   // skate when slow
        P.vel = f * vf + side * vs;
        P.roll += (-in.steer * tmin(1.0f, speed / 18) * 0.3f - P.roll) * tmin(1.0f, dt * 13);
        if (P.jumpBuf > 0) { P.jumpBuf = 0; P.coyote = 0; P.vel = P.vel + n * (T_JUMP * P.jumpPow) + V(0, 0.8f * P.jumpPow, 0); P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; g_au.ui(S_JUMP, 0.45f); snowPuff(P.pos, P.vel * 0.2f, 10, 1.5f); g_dip = tmax(g_dip, 0.12f); }
        P.pos = P.pos + P.vel * dt;
        float h = groundH(P.pos.x, P.pos.z);
        if (P.ground) {
            // the snow is dropping away faster than gravity and your legs can follow: you're off. (It used to take a 3 cm step in
            // one tick, so nothing but a kicker's lip ever threw you - you were glued over every crest.)
            vec3 n2 = groundN(P.pos.x, P.pos.z); float away = dot(P.vel, n2);
            if (P.pos.y > h + 0.03f || away > (GRAV + T_LEGS) * dt) { P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; P.airMaxY = P.pos.y; }
            else { P.pos.y = h; P.vel = P.vel - n2 * away; tryRail(false); }
        }
        // spray when carving hard
        if (P.carve > 0.3f && speed > 8 && rnd() < P.carve) { vec3 R0 = V(cosf(P.heading), 0, -sinf(P.heading)); part(P.pos + R0 * (in.steer > 0 ? -0.4f : 0.4f), P.vel * 0.6f + R0 * (in.steer > 0 ? -3.0f : 3.0f) + V(0, rnd(1, 3), 0), rnd(0.3f, 0.7f), rnd(0.1f, 0.25f), V(0.96f, 0.98f, 1), 1); }
    } else {
        P.airT += dt; P.vel.y -= (P.rocketJ ? GRAV : airGrav(P.vel)) * dt; float s2 = speed; P.vel = P.vel * (1 - T_AIRDRAG * s2 * dt);
        if (P.stomp) {   // driving down: no more flipping (you can still drift), and the body squares itself up for a clean landing
            P.flip += (roundf(P.flip / (2 * PI)) * 2 * PI - P.flip) * tmin(1.0f, dt * 12);
            if (rnd() < 0.5f) part(P.pos + V(rnd(-.3f, .3f), 0.5f, rnd(-.3f, .3f)), P.vel * 0.3f + V(0, 6, 0), 0.3f, 0.2f, V(0.95f, 0.97f, 1), 1);
        }
        // A / D slide you sideways, to pick where you come down. They never turn you: you keep facing the way you took off, let go
        // and you keep the drift you have, and it's only ever a change of direction, never extra speed
        if (in.airIn != 0) {
            const vec3 right = V(cosf(P.heading), 0, -sinf(P.heading)); vec3 h = flatv(P.vel); const float s = clampf(in.airIn, -1, 1), fs = len(h), lat = dot(h, right), cap = tmax(3.0f, tmin(T_AIRDRIFT, fs * 0.6f));
            float to = lat + s * T_AIRSTEER * (in.charge ? g_turnSens : 1.0f) * dt; if (s > 0) to = tmin(to, tmax(lat, cap)); else to = tmax(to, tmin(lat, -cap));
            h = h + right * (to - lat); h = h * tmin(1.0f, tmax(fs, 4.0f) / tmax(len(h), 0.01f)); P.vel.x = h.x; P.vel.z = h.z;
        }
        // the wheel: every notch is a sixth of a flip still to come, two whole ones ahead at the most (past that whole turns are dropped, never part of one); the other way cancels what's left.
        // Stop near enough upright and you straighten up by yourself, so being a notch out isn't a wipeout
        if (in.notch != 0 && !P.stomp) { const float a = in.notch * T_NOTCH * (PI / 180); if (a * P.flipWant < 0) P.flipWant = 0; P.flipWant += a; while (fabsf(P.flipWant) > 4 * PI + 0.1f) P.flipWant -= P.flipWant > 0 ? 2 * PI : -2 * PI; P.flipT = 0.2f; }
        else if (P.flipT > 0 && fabsf(P.flipWant) < 0.1f) { P.flipT -= dt; const float off = wrapAngle(P.flip); if (P.flipT <= 0 && fabsf(off) < 1.3f) P.flipWant = -off; }
        const float fv = in.flipIn != 0 ? in.flipIn * T_FLIP : clampf(P.flipWant * 12, -T_FLIP, T_FLIP);
        P.flipV = P.stomp ? 0.0f : P.flipV + (fv - P.flipV) * tmin(1.0f, dt * T_AIRRESP);
        P.flip += P.flipV * dt; if (in.flipIn == 0 && P.flipWant != 0) P.flipWant -= P.flipV * dt; P.roll *= expf(-dt * 4);
        if (in.grab) P.grabT += dt;
        P.pos = P.pos + P.vel * dt; P.airMaxY = tmax(P.airMaxY, P.pos.y);
        if (!tryRail(true) && P.pos.y <= groundH(P.pos.x, P.pos.z)) {
            if (!inGorge(P.pos.x, P.pos.y, P.pos.z)) doLanding();
            else {   // into the wall of a gorge. If it was the far one and only just short, your skis catch the edge and you scramble over
                const Site& s = siteAt(P.pos.z); const float lip = s.z + GORGEW + 3, hl = landH(P.pos.x, lip);
                if (P.pos.z > s.z && hl - P.pos.y < 2.2f) { P.pos.z = lip; P.pos.y = hl + 0.05f; P.vel.y = tmax(P.vel.y, 0.0f); P.vel = P.vel * 0.8f; g_shake = tmax(g_shake, 0.8f); snowPuff(P.pos, P.vel * 0.3f, 30, 3, 0.3f); g_au.ui(S_LAND, 0.8f, 0.8f); }
            }
        }
    }
hits:
    gorgeRescue();
    { float into; const int t = caveHold(P.pos, P.vel, 0.4f, 2.5f, into); if (t) { const float h = groundH(P.pos.x, P.pos.z); if (P.ground || P.pos.y < h) P.pos.y = h; caveTouch(t, into); } }
    // things you can hit. Every one of them is solid all the time: you're pushed back out and lose the speed going into it
    // (only the first hit while upright is a crash)
    { bool tumbling = P.crashT > 0 || P.dead;
    auto solid = [&](vec3 out, float pen) { P.pos.x += out.x * pen; P.pos.z += out.z * pen; float into = dot(P.vel, out); if (into < 0) P.vel = P.vel - out * into; };
    float spd = len(P.vel);
    forTrees(P.pos.x, P.pos.z, 4.5f, [&](const Tree& t) {
        if (P.pos.y > t.y + t.h * 0.95f) return;
        float dx = P.pos.x - t.x, dz = P.pos.z - t.z, d = sqrtf(dx * dx + dz * dz), rr = t.r + 0.4f;
        if (tumbling) { if (d < rr) solid(d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0), rr - d + 0.02f); return; }
        if (d < rr) {
            vec3 out = d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0);
            sfxAt(S_TREE, V(t.x, P.pos.y + 1, t.z), 0.9f, 10); for (int i = 0; i < 20; i++) part(V(t.x, P.pos.y + rnd(1, 4), t.z) + out * 0.5f, rndSphere() * 4 + V(0, -1, 0), rnd(0.6f, 1.4f), rnd(0.1f, 0.3f), V(0.95f, 0.97f, 1), 1);
            if (spd > T_SMASHSPD) {
                // fast enough to go straight through it: the tree goes over, you lose most of your speed and a little health, nothing else
                fellTree(t, P.vel, false); float head = clampf(dot(norm(flatv(P.vel)), out * -1.0f), 0, 1);   // 1 = dead centre
                P.vel = P.vel * tmax(0.0f, T_SMASHKEEP - 0.2f * head); g_rush = 0; g_fovKick = 0;
                g_shake = tmax(g_shake, 0.9f); g_red = tmax(g_red, 0.2f); g_dip = tmax(g_dip, 0.25f); g_hitstop = tmax(g_hitstop, 0.05f);
                g_au.ui(S_CRASH, 0.45f, 1.3f); popup("SMASHED THROUGH", V(0.9f, 0.7f, 0.5f));
                if (!g_god && !g_attract) { P.hp -= T_SMASHDMG * (0.4f + 0.6f * head); P.hurtT = 0; if (P.hp <= 0 && !spared()) { P.hp = 0; P.dead = true; P.deadT = 0; P.crashT = 3; P.crashSpin = T_CRASHROLL * (PI / 180) * 4.5f; g_au.ui(S_OVER, 0.7f); } }
            } else {   // too slow to smash it: keep leaning on it for a moment and over it goes, so a trunk can never pin you
                solid(out, rr - d + 0.05f); P.treeLean += 0.06f; if (P.treeLean > 0.6f) { P.treeLean = 0; fellTree(t, out * -1.0f, false); }
            }
        } else if (d < rr + 1.5f && spd > 17 && t.id != P.lastCloseTree && P.pos.y < t.y + t.h * 0.6f) { P.lastCloseTree = t.id; event("CLOSE CALL", (int)T_CLOSEPTS, C_GREEN); }
    });
    forRocks(P.pos.x, P.pos.z, 7, [&](const Rock& r) {   // sized to the whole drawn boulder, corners and all
        float dx = P.pos.x - r.x, dz = P.pos.z - r.z, d = sqrtf(dx * dx + dz * dz), rr = r.s * 1.05f + 0.35f;
        if (d < rr && P.pos.y < r.y + r.s * 1.0f) { solid(d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0), rr - d + 0.05f); if (spd > 7 && !tumbling) crash("ROCK!", 20); }
    });
    { int k = (int)floorf(P.pos.z / LAMPS); for (int kk = k - 1; kk <= k + 1; kk++) for (int s = -1; s <= 1; s += 2) { Lamp l; if (!lampAt(kk, s, l)) continue;   // lamp posts
        float dx = P.pos.x - l.x, dz = P.pos.z - l.z, d = sqrtf(dx * dx + dz * dz);
        if (d < 0.6f && P.pos.y < l.y + 4.5f) { solid(d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0), 0.62f - d); if (!tumbling) { sfxAt(S_TREE, P.pos, 0.8f, 10, 1.4f); if (spd > 7) crash("LAMP POST!", 18); } } } }
    { int k = (int)floorf(P.pos.z / LOGS); for (int kk = k - 1; kk <= k + 1; kk++) { Log g; if (!logAt(kk, g)) continue;   // logs: hit one on the ground and you go over it
        vec3 ax = V(cosf(g.yaw), 0, -sinf(g.yaw)), rel = V(P.pos.x - g.x, 0, P.pos.z - g.z); float along = dot(rel, ax); vec3 perp = rel - ax * along; float pd = len(perp);
        if (fabsf(along) > g.half + 0.3f) continue; float top = g.y + 2 * g.r;
        if (pd < g.r + 0.4f && P.pos.y < top - 0.15f) {   // hit it and it splinters: you go down (if you were quick) but you're never left stuck behind it
            g_brokenLogs.push_back(kk); if (g_brokenLogs.size() > 48) g_brokenLogs.erase(g_brokenLogs.begin());
            sfxAt(S_TREE, P.pos, 0.9f, 10, 0.8f); g_shake = tmax(g_shake, 0.5f);
            for (int i = 0; i < 26; i++) { float u = rnd(-1, 1); part(V(g.x, g.y + g.r, g.z) + ax * (u * g.half), rndSphere() * 5 + V(0, 3, 0) + P.vel * 0.3f, rnd(0.6f, 1.6f), rnd(0.08f, 0.25f), i & 1 ? V(0.38f, 0.26f, 0.16f) : V(0.95f, 0.97f, 1), 1); }
            if (!tumbling) { if (spd > 9) crash("LOG!", 18); else { P.vel = P.vel * 0.6f; popup("LOG SMASHED", V(0.9f, 0.7f, 0.5f)); } } continue; }
        else if (pd < 2.5f && !P.ground && !tumbling && P.pos.y > top - 0.15f && g.id != P.lastCloseTree) { P.lastCloseTree = g.id; event("LOG HOP", 80, C_GREEN); } } }
    { int k = (int)floorf(P.pos.z / PYL + 0.5f); float pz = k * PYL, px = liftX(pz), dx = P.pos.x - px, dz = P.pos.z - pz, d = sqrtf(dx * dx + dz * dz);
      if (d < 0.95f && P.pos.y < groundH(px, pz) + PYLH) { solid(d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0), 0.97f - d); if (!tumbling) { sfxAt(S_TREE, V(px, P.pos.y + 1, pz), 0.8f, 10, 0.6f); crash("LIFT TOWER!", 25); } } }
    forOvers(P.pos.z - 2 * OVS, P.pos.z + OVS, [&](const Over& o) { for (int i = 0; i < o.n; i++) {   // the poles that hold up whatever crosses the run (the wires never snag you)
        const float dx = P.pos.x - o.p[i].x, dz = P.pos.z - o.p[i].z, d = sqrtf(dx * dx + dz * dz), r = o.kind == OV_PHONE ? 0.65f : o.kind == OV_LIFT ? 0.95f : 2.0f;
        if (d < r && P.pos.y < o.p[i].y + o.h[i] * (o.kind == OV_POWER ? 0.5f : 1.0f)) { solid(d > 1e-3f ? V(dx / d, 0, dz / d) : V(1, 0, 0), r + 0.02f - d); if (!tumbling) { sfxAt(S_TREE, P.pos, 0.8f, 10, o.kind == OV_PHONE ? 1.0f : 0.6f); if (spd > 7) crash(o.kind == OV_PHONE ? "TELEPHONE POLE!" : o.kind == OV_LIFT ? "LIFT TOWER!" : "PYLON!", 22); } } } });
    for (int it = 0; it < 2; it++) { Cabin c; const float M = 0.7f;  // cabins: a solid box right up to the roof ridge, with room for your head
      if (cabinNear(P.pos.x, P.pos.z, c, M) && P.pos.y < c.y + 5.6f) {
        float ox = P.pos.x - c.x, oz = P.pos.z - c.z, px = c.hw + M - fabsf(ox), pz = c.hd + M - fabsf(oz);
        if (px < pz) solid(V(ox > 0 ? 1.0f : -1.0f, 0, 0), px); else solid(V(0, 0, oz > 0 ? 1.0f : -1.0f), pz);
        if (!tumbling && it == 0) { sfxAt(S_TREE, P.pos, 0.9f, 10, 0.5f); if (spd > 7) crash("CABIN!", 25); } } }
    if (P.ground || tumbling) { float h = groundH(P.pos.x, P.pos.z); if (P.pos.y < h) P.pos.y = h; }   // pushed out onto a different bit of slope
    }
    { int k = (int)floorf(P.pos.z / SMC); for (int kk = k - 1; kk <= k + 1; kk++) { Snowman m; if (!snowmanAt(kk, m) || g_deadSnowmen.count(m.id)) continue;
        float dx = P.pos.x - m.x, dz = P.pos.z - m.z; if (dx * dx + dz * dz < 1.0f && P.pos.y < m.y + 1.8f) { g_deadSnowmen.insert(m.id); snowPuff(V(m.x, m.y + 0.9f, m.z), P.vel * 0.6f, 50, 4, 0.35f); g_au.ui(S_PUFF, 0.6f); event("SNOWMAN SMASH", 60, C_WHITE); } } }
    // chevron boards splinter and saplings shed their snow: soft things, no harm done
    { int k = (int)floorf(P.pos.z / SIGNS); for (int kk = k - 1; kk <= k + 1; kk++) { Sign s; if (!signAt(kk, s) || g_deadSnowmen.count(s.id)) continue;
        if (fabsf(P.pos.x - s.x) < 1.1f && fabsf(P.pos.z - s.z) < 0.7f && P.pos.y < s.y + 1.9f) { g_deadSnowmen.insert(s.id); woodChips(V(s.x, s.y + 1.1f, s.z), norm(P.vel + V(0, 0.01f, 0)), 24); sfxAt(S_TREE, P.pos, 0.7f, 10, 1.5f); event("SIGN SMASH", 40, V(1.0f, 0.6f, 0.2f)); } } }
    if (P.ground && len(P.vel) > 6) forBushes(P.pos.x, P.pos.z, 1.0f, [&](const Bush& b) { float dx = P.pos.x - b.x, dz = P.pos.z - b.z;
        if (b.id != P.lastBush && dx * dx + dz * dz < 0.7f) { P.lastBush = b.id; snowPuff(V(b.x, b.y + 0.5f, b.z), P.vel * 0.5f, 12, 2, 0.2f); sfxAt(S_PUFF, P.pos, 0.35f, 10, 1.4f); } });
    gateStep(); g_course.t += dt;
    trackStep(P.pos, P.heading, P.ground && !P.grind && P.crashT <= 0, 0, P.trk, P.trkS, P.trkOn);
    { int zn = zoneAt(P.pos.z + 30); if (zn != g_zone) { if (g_zone >= 0 && !g_attract && !HOLLOW) g_zoneT = 0; g_zone = zn; } g_zoneT += dt; }   // a new stretch of mountain
    // combo clock: frozen in the air, as it should be
    if (S.mult > 0 && P.ground && !P.grind && P.crashT <= 0) { S.comboT -= dt; if (S.comboT <= 0) bank(); }
    { const float s = len(P.vel), top = T_MAXSPD * (1 + tmax(0.0f, P.push)); if (s > top) P.vel = P.vel * (top / s); }   // hard ceiling so nothing can ever run away again
    g_runSpeedMax = tmax(g_runSpeedMax, len(P.vel));
}

// ---------------------------------------------------------------- enemies
// side: metres to one side of where he'd aim (a boss fans a volley out). kind 0 snowball, 1 sniper's ice ball, 2 boss boulder
static void enemyThrow(Enemy& e, float side = 0, int kind = 0) {
    vec3 F0 = V(sinf(e.heading), 0, cosf(e.heading)), R0 = V(F0.z, 0, -F0.x); float sc = enScale(e.type);
    e.an.fol = isBoss(e.type) ? 0.5f : 0.35f;
    vec3 from = e.pos + V(0, 1.9f * sc, 0) + R0 * 0.3f * sc; if (isMach(e.type)) { const FootRig g = rareRig(e); from = e.type == E_SLED ? rigAt(g, 0.3f, 2.0f, -0.9f) : e.type == E_HELI ? rigAt(g, 0, 0.55f, 2.3f) : rigAt(g, 0, 4.6f, -0.6f); }
    else if (isFoe(e.type) && ownBody(e.type)) { const FootRig g = rareRig(e); const float h = e.type == F_GLIDER ? 0.4f : e.type == F_LIFTER ? 0.9f : e.type == F_GUNSLED ? 1.35f : e.type == F_DRAGON ? 0.9f : e.type == F_LIFTOP ? liftopH(e) : e.type == F_GONDOLA ? 1.9f : e.type == F_SANTA ? 2.6f : e.type == F_SNAKE ? 0.9f : 1.2f; from = rigAt(g, e.type == F_GONDOLA ? (e.volley & 1 ? 1.4f : -1.4f) : 0.0f, h, e.type == F_DRAGON ? 3.6f : 0.5f); if (e.type == F_GUNSLED) { from = rigAt(g, 0, 1.35f, -0.5f); from = from + norm(P.pos + V(0, 1, 0) - from) * 1.5f; } }
    vec3 tgt = P.pos + V(0, 1.0f, 0);
    float spd = kind == 1 ? T_SNIPSPD : kind == 2 ? 24.0f : 30.0f;
    float d = len(tgt - from), t = kind == 1 ? clampf(d / spd, 0.08f, 3.0f) : clampf(d / spd, 0.35f, 2.4f);
    float err = (0.9f + d * 0.03f) * (1.2f - 0.5f * runProg()) * T_ENAIM * DF.aim;
    if (e.type == E_SLED) err *= 1.7f;   // (standing up on the back of a snowmobile)
    if (kind == 1) err *= 0.3f; if (isBoss(e.type)) err *= 0.7f; err *= 1 + 1.5f * g_storm;   // (nobody can see a thing in a whiteout)
    vec3 pR = norm(V(P.vel.z, 0, -P.vel.x) + V(0.001f, 0, 0));
    vec3 pred = tgt + flatv(P.vel) * t + V(rnd(-1, 1), rnd(-0.4f, 0.6f), rnd(-1, 1)) * err + pR * side;
    if (isMach(e.type) && P.ground) pred.y += groundH(P.pos.x + P.vel.x * t, P.pos.z + P.vel.z * t) - groundH(P.pos.x, P.pos.z);   // the machines' crews allow for the slope
    Ball b; b.p = from; b.v = (pred - from) * (1.0f / t) + V(0, 0.5f * BALLG * t, 0); b.life = 5; b.whiz = false; b.kind = kind;
    b.dmg = kind == 1 ? T_SNIPDMG : kind == 2 ? T_BOSSDMG * 1.7f : isBoss(e.type) ? T_BOSSDMG : e.type == E_LOBBER ? T_LOBDMG : T_BALLDMG; b.rad = kind == 2 ? 0.6f : kind == 1 ? 0.1f : 0;
    BALLS.push_back(b);
    if (kind == 1) { sfxAt(S_RIFLE, from, 0.45f, 40, 1.5f); for (int i = 0; i < 10; i++) part(from + rndSphere() * 0.3f, rndSphere() * 2, rnd(0.3f, 0.6f), 0.12f, V(0.75f, 0.9f, 1.0f), 2); }
    else sfxAt(S_THROW, from, kind == 2 ? 1.0f : 0.5f, 12 * sc, (kind == 2 ? 0.55f : 1.0f) * rnd(0.9f, 1.15f));
}
// the mountain did it, not you: skiing into a tree (2), under a falling one (6), or caught in one of its events (9). No ammo for those
static inline bool envKill(int cause) { return cause == 2 || cause == 6 || cause == 9; }
#include "rareai.h"   // what the machines and animals do, and what becomes of them
#include "weak.h"     // where it pays to shoot them, and the card that says so
#include "foeai.h"    // and the big cast
static int g_cracks = 0;   // elite armour broken, ever (the rifle counts how many one shot cracked)
static char g_rivEnd[48] = "";   // how the last rival went (for the log)
static bool killEnemy(Enemy& e, vec3 dir, bool head, int cause, float power) {
    if (!e.alive) return false;
    if (e.type == E_RIVAL) snprintf(g_rivEnd, sizeof g_rivEnd, "cause %d, power %.1f", cause, power);
    if (!g_attract && !envKill(cause)) provoke();
    g_goreCause = cause;
    if (isMach(e.type)) return hitMachine(e, dir, head, cause, power);
    if (isFoe(e.type)) { const int r = hitFoe(e, dir, head, cause, power); if (r < 2) return r == 1; }
    if (isBoss(e.type)) {   // a boss soaks it up: each weapon takes a fixed bite, the minigun brings his health down itself
        if (e.hp > 0) e.hp -= cause == 0 ? (head ? 16.0f : 7.0f) : cause == 3 ? 7 + 12 * clampf((power - 1.4f) / 0.9f, 0, 1) : cause == 5 ? 4.5f : cause == 6 ? 14.0f : cause == 1 ? 5.0f : 3.0f;
        if (e.hp > 0) {
            e.flinch = 1; g_hitmark = tmax(g_hitmark, 0.18f); float sc = enScale(e.type); vec3 at = e.pos + V(0, 1.2f * sc, 0);
            sfxAt(S_FLESH, at, 0.9f, 30, rnd(0.6f, 0.75f)); for (int k = 0, m = fxN(30, T_BLOOD); k < m; k++) part(at + rndSphere() * 0.5f * sc, e.vel * 0.8f + dir * rnd(2, 7) + rndSphere() * 4, rnd(0.6f, 1.4f), rnd(0.06f, 0.14f), bloodCol(), 0);
            return false;
        }
        // down he goes
        e.alive = false; gore(e, dir, head, power * 1.6f); gore(e, V(0, 1, 0), true, 2.2f);
        sfxAt(S_GIB, e.pos + V(0, 2, 0), 1.4f, 60, 0.6f); sfxAt(S_BOOM, e.pos + V(0, 2, 0), 0.8f, 60, 0.7f);
        if (!g_attract) {
            char b[48]; snprintf(b, sizeof b, "%s IS DEAD", bossTitle(e)); g_noRefill = envKill(cause); special(b, 4000 + 1500 * g_bossN, 3, V(1.0f, 0.85f, 0.3f)); g_noRefill = false;
            P.hp = MAXHP; S.kills++; g_runBosses++; goalCount("BOSS"); g_hitstop = tmax(g_hitstop, 0.25f); if (T_PERKS > 0.5f) g_perkPending = true; g_shake = tmax(g_shake, 1.6f); if (!envKill(cause)) ammoFromKill(15);
        }
        return true;
    }
    if (e.elite && e.armor == 0 && e.hitT > 0) return false;   // just lost his armour: a beat before the next blow can land
    if (e.armor > 0) {   // an elite: the armour takes this one, flies off in pieces, and he's still coming
        e.armor--; e.hitT = 0.3f; e.hp = e.maxHp; e.burnT = 0; e.chainT = 0; e.flinch = 1; e.mode = 0; e.windT = 0;
        float sc = enScale(e.type); vec3 at = e.pos + V(0, 1.2f * sc, 0);
        for (int i = 0; i < 6; i++) addGib(at + rndSphere() * 0.3f, e.vel * 0.8f + norm(dir + rndSphere() * 0.8f) * rnd(5, 11) + V(0, rnd(2, 5), 0), V(rnd(0.08f, 0.16f), rnd(0.06f, 0.12f), 0.02f) * sc, i < 2 ? V(1.0f, 0.78f, 0.2f) : V(0.3f, 0.32f, 0.36f), 5, 0);
        for (int i = 0; i < 26; i++) part(at, rndSphere() * rnd(4, 12) + dir * 4, rnd(0.15f, 0.4f), 0.05f, V(1.0f, 0.85f, 0.4f), 3);   // sparks
        for (int k = 0, m = fxN(12, T_BLOOD); k < m; k++) part(at + rndSphere() * 0.3f, e.vel * 0.8f + dir * rnd(2, 6) + rndSphere() * 3, rnd(0.5f, 1.1f), rnd(0.05f, 0.1f), bloodCol(), 0);
        sfxAt(S_CHOP, at, 1.0f, 30, rnd(1.6f, 1.9f)); sfxAt(S_TREE, at, 0.6f, 30, 1.8f);
        g_hitmark = tmax(g_hitmark, 0.2f); g_shake = tmax(g_shake, 0.25f);
        if (!g_attract) { event("ARMOUR CRACKED", 60, V(1.0f, 0.8f, 0.3f), 0); if (!envKill(cause)) ammoFromKill(0.5f, killWeapon(cause)); }   // half a kill's worth
        g_cracks++;
        return false;
    }
    e.alive = false;
    if (!g_attract) g_au.jungle.killHits = 1;   // the kill lands on the drums
    gore(e, dir, head, power); if (isFoe(e.type)) foeGone(e, cause); else if (e.type <= E_SNIPER && !e.held) { g_deadMan.type = e.type; g_deadMan.t = g_playT; }
    if (e.elite && !g_attract) { event("ELITE DOWN", 220, C_GOLD); if (!envKill(cause)) ammoFromKill(1, killWeapon(cause)); }
    if (!foeIs(e.type, FB_DRY)) { sfxAt(S_GIB, e.pos + V(0, 1, 0), 1.0f, 25, rnd(0.9f, 1.1f)); sfxAt(S_BONES, e.pos + V(0, 1, 0), 0.6f, 15, rnd(0.9f, 1.2f)); }
    if (!g_attract) { g_hitstop = tmax(g_hitstop, 0.055f); }
    g_shake = tmax(g_shake, 0.35f);
    for (auto& o : EN) if (o.alive && &o != &e && o.chainT <= 0 && !(e.type == F_TANDEM && o.link == e.id) && !(e.type == F_TEACH && o.link == e.id) && !(e.type == F_DRONE && rnd() < 0.7f)) { vec3 d = o.pos - e.pos; if (len(d) < 4.8f) { o.chainT = rnd(0.10f, 0.2f); o.wild = envKill(cause); o.chainDir = norm(d + V(0, 0.5f, 0)); } }
    if (!g_attract) { S.kills++; { static const char* BY[W_COUNT] = { "BY RIFLE", "BY MINIGUN", "BY RPG", "BY FLAMER", "BY SAW" }; goalCount(envKill(cause) ? "BY NATURE" : BY[tmax(0, killWeapon(cause))]); } if (P.hp < MAXHP) P.hp = tmin(MAXHP, P.hp + 4 + 5.0f * g_perk[PK_VAMP] + (envKill(cause) ? 0.0f : GM.killHp)); if (e.type == E_RIVAL && !envKill(cause)) event("SORE LOSER", 150, V(1.0f, 0.62f, 0.90f)); if (!envKill(cause)) ammoFromKill(1, killWeapon(cause)); }
    return true;
}
#include "rival.h"   // the ones who are only here to ski
#include "foeboss.h"
#include "foespawn.h"
static void updateEnemies(float dt) {
    vec3 pf = flatv(P.vel); if (len(pf) < 3) pf = V(sinf(P.heading), 0, cosf(P.heading)); pf = norm(pf); vec3 pr = V(pf.z, 0, -pf.x);
    float prog = runProg(), mins = g_playT / 60.0f, rateMul = (1 + 1.6f * prog) * overK(), pspeed = len(flatv(P.vel));
    // peace and war
    bool bossUp = false; for (auto& e : EN) if (e.alive && isBoss(e.type)) bossUp = true;
    g_warT += dt;
    if (T_PEACE < 0.5f && !g_attract) g_atWar = true;
    else if (!g_atWar && !g_attract && S.kills > 0 && overK() > 1) { g_atWar = true; g_warT = 0; }   // overtime: whoever started this doesn't get to rest any more
    else if (g_atWar && T_CALMT > 0 && g_warT > T_CALMT * (1 + 2 * prog) && !bossUp && overK() <= 1) { g_atWar = false; if (!g_attract) popup("THEY'VE CALMED DOWN", V(0.6f, 0.85f, 1.0f), 1); }
    g_war += ((g_atWar ? 1.0f : 0.0f) - g_war) * tmin(1.0f, dt * (g_atWar ? 3.0f : 0.35f));
    bool war = g_atWar && !P.dead && g_state != ST_OVER;
    if (!g_eliteTold && !g_attract && !P.dead && g_playT >= T_ELITESTART * 60) {
        g_eliteTold = true; snprintf(g_banner, sizeof g_banner, "ELITES"); g_bannerT = 0; g_bannerCol = V(1.0f, 0.8f, 0.3f); g_au.ui(S_SPECIAL, 0.7f, 0.7f);
        popup("ARMOURED ONES NOW. TWO HITS EACH", V(1.0f, 0.8f, 0.3f), 1);
    }
    if (!g_overTold && !g_attract && !P.dead && overK() > 1) {
        g_overTold = true; snprintf(g_banner, sizeof g_banner, "OVERTIME"); g_bannerT = 0; g_bannerCol = C_RED; g_au.ui(S_SPECIAL, 0.8f, 0.5f); popup("IT ONLY GETS WORSE FROM HERE", C_RED, 1);
    }
    // a boss every kilometre
    // ...and never sooner than T_BOSSGAP seconds after the last one was dealt with
    if (bossUp) g_bossFree = 0; else g_bossFree += dt;
    if (!g_attract && g_playT >= g_nextBossT && !P.dead && !bossUp && HV.kind < 0 && g_bossFree >= T_BOSSGAP * DF.bossGap) {
        // late in the run (the last quarter) they come together
        int t = nextBoss(); bool pair = prog >= 0.75f && !isFoe(t);
        if (isFoe(t)) { spawnFoe(t); foeHello(t); if (t == F_FACE) EN.back().tb = 0.5f; } else spawnEnemy(t); g_bossN++;
        if (pair) { spawnEnemy(t == E_YETI ? E_KING : E_YETI); Enemy& b2 = EN.back(); b2.fwd = 46; b2.lat = 16; EN[EN.size() - 2].lat = -10;
            for (size_t k = EN.size() - 2; k < EN.size(); k++) { EN[k].hp *= 0.7f; EN[k].maxHp *= 0.7f; }   /* two at once: each a bit less */ b2.pos.x += 6; b2.pos.z += 15; b2.pos.y = groundH(b2.pos.x, b2.pos.z); }
        bool elite = EN.back().elite;
        snprintf(g_banner, sizeof g_banner, "%s", pair ? (elite ? "BOTH OF THEM. ELITE" : "BOTH OF THEM") : bossTitle(EN.back())); g_bannerT = 0; g_bannerCol = elite ? V(1.0f, 0.8f, 0.3f) : V(0.75f, 0.88f, 1.0f); g_au.ui(S_SPECIAL, 0.7f, 0.55f);
        if (elite) popup("ELITE: MORE HEALTH, NEW MOVES", V(1.0f, 0.8f, 0.3f), 1);
        g_au.jungle.sting = true;   // the music turns to face him (and goes half-time while he's up)
        if (isFoe(t)) { if (foeOf(t).hint[0]) popup(foeOf(t).hint, C_FOE, 1); } else popup(pair ? "THE YETI AND THE KING, TOGETHER" : g_atWar ? "A BOSS HAS COME FOR YOU" : "A BOSS IS FOLLOWING YOU. LEAVE IT ALONE, OR DON'T", V(0.75f, 0.88f, 1.0f), 1);
        g_nextBossT = tmax(g_nextBossT + tmax(12.0f, T_BOSSMIN * 60), g_playT + 30);
    }
    (void)mins; g_foeWar = war; g_pf = pf; g_pr = pr; foeTick(dt); rateMul *= g_drum > 0 ? 1.5f : 1.0f;
    for (auto& e : EN) {
        if (!e.alive) continue;
        if (e.held) { e.wob += dt; e.anim += dt; e.hitT -= dt; bringDown(e, dt); continue; }   // an eagle has him
        if (e.chainT > 0) { e.chainT -= dt; if (e.chainT <= 0) { if (killEnemy(e, e.chainDir, false, e.wild ? 9 : 1, 1.3f) && !g_attract) event("CHAIN REACTION", 220, C_PINK); if (!e.alive) continue; } }
        e.wob += dt; e.anim += dt; e.hitT -= dt; e.flinch = tmax(0.0f, e.flinch - dt * 4);
        if (e.burnT > 0 && tough(e.type)) {   // a boss (or a machine) just burns, and keeps coming
            e.burnT -= dt; if (isFoe(e.type)) { e.part = 0; const float g = e.type == F_CHAMP ? 0.0f : foeGuard(e, V(0, -1, 0), 4); if (g > 0) foeHurt(e, (isBoss(e.type) ? 5.0f : e.type == F_LIFTER ? 0.8f : 5.0f) * g * dt, V(0, 1, 0), 4); } else e.hp -= 5 * dt;
            if (rnd() < 0.9f) part(e.pos + V(rnd(-.6f, .6f), rnd(0.5f, e.type == E_SLED ? 2.0f : isMach(e.type) ? 3.0f : 4.5f), rnd(-.6f, .6f)), e.vel * 0.85f + V(rnd(-1, 1), rnd(1.5f, 3.5f), rnd(-1, 1)), rnd(0.3f, 0.6f), rnd(0.2f, 0.45f), V(1.6f, rnd(0.5f, 0.95f), 0.15f), 5);
            if (e.hp <= 0) { g_goreBurnt = true; killEnemy(e, norm(flatv(e.pos - P.pos) + V(0, 1.2f, 0)), false, e.wild ? 9 : 4, 1.0f); g_goreBurnt = false; if (!e.alive) continue; }
        } else if (e.burnT > 0) {   // on fire: flailing, no throwing, spreading it to anyone close, then he goes up
            e.burnT -= dt; e.windT = 0; e.throwT = tmax(e.throwT, 1.0f); e.mode = 0;
            if (rnd() < 0.8f) part(e.pos + V(rnd(-.25f, .25f), rnd(0.3f, 1.9f), rnd(-.25f, .25f)), e.vel * 0.85f + V(rnd(-1, 1), rnd(1.5f, 3.5f), rnd(-1, 1)), rnd(0.25f, 0.55f), rnd(0.15f, 0.3f), V(1.6f, rnd(0.5f, 0.95f), 0.15f), 5);
            if (rnd() < 0.3f) part(e.pos + V(0, rnd(1.2f, 2.0f), 0), e.vel * 0.6f + V(rnd(-.5f, .5f), rnd(1.5f, 2.5f), rnd(-.5f, .5f)), rnd(0.8f, 1.4f), rnd(0.15f, 0.28f), V(0.42f, 0.4f, 0.39f), 6);
            for (auto& o : EN) if (o.alive && &o != &e && o.burnT <= 0 && len(o.pos - e.pos) < T_BURNSPREAD) { o.burnT = T_BURN * 1.13f; o.wild = e.wild; sfxAt(S_IGNITE, o.pos, 0.6f, 15); }
            if (e.burnT <= 0) { g_goreBurnt = true; bool k = killEnemy(e, norm(flatv(e.pos - P.pos) + V(0, 1.2f, 0)), false, e.wild ? 9 : 4, 0.8f); g_goreBurnt = false; if (k && !g_attract) event("TORCHED", 160, V(1, 0.55f, 0.1f)); if (k) continue; }
        }
        if (!offGround(e.type) && inGorge(e.pos.x, e.pos.y, e.pos.z) && e.pos.y < landH(e.pos.x, e.pos.z) - 7) {   // down a gorge
            if (isBoss(e.type)) { e.air = true; e.vy = 19; }   // it would take more than that
            else if (rivalFromGorge(e)) continue;
            else { e.armor = 0; e.hitT = 0; e.hp = 0; const bool near_ = len(e.pos - P.pos) < 120; if (killEnemy(e, V(0, 1, 0), false, 9, 0.7f) && near_ && !g_attract) event("INTO THE GORGE", 150, C_CYAN); continue; } }
        if (e.type == E_RIVAL) { rivalStep(e, dt); continue; }
        if (isFoe(e.type)) { e.sndT -= dt; foeStep(e, dt); continue; }
        if (e.type == E_GROOM) { const Site& s = siteAt(e.pos.z + 30); if (s.kind == H_BRIDGE) e.lat = clampf(e.lat, -1.5f, 1.5f); }   // (it knows where the bridges are)
        const bool rare = isRare(e.type); if (rare) { rareNoise(e, dt); if (e.type == E_HELI) { heliStep(e, dt, war, pf, pr); continue; } if (e.type == E_GROOM) { groomStep(e, dt, war); continue; } }
        bool boss = isBoss(e.type), planted = e.type == E_BLOCKER || e.type == E_SNIPER; float sc = enScale(e.type);
        float maxS = (e.type == 1 ? 56.0f : e.type == 2 ? 46.0f : e.type == E_RAMMER ? 60.0f : e.type == E_SLED ? 68.0f : e.type == E_CAT ? 62.0f : e.type == E_WOLF ? 58.0f : boss ? 74.0f : 51.0f) * T_ENSPEED;
        float lat = e.lat + 4 * sinf(e.wob * 0.6f + (float)(e.id % 7)), fw = e.fwd + 6 * sinf(e.wob * 0.37f + (float)(e.id % 5));
        if (boss) { lat = e.lat + 11 * sinf(e.wob * 0.45f); fw = (e.fwd - 6) + 10 * sinf(e.wob * 0.3f); }   // a pair keeps apart: the second one wider and further ahead
        else if (!war) { lat *= 1.6f; fw += 6; }   // keeping a polite distance
        if (rare && e.anim > (war ? 90.0f : 50.0f) && e.mode == 0) fw = -260;   // had enough: it drops back into the trees
        vec3 toP = flatv(P.pos - e.pos); float dP = len(toP);
        if (e.modeT > 0) e.modeT -= dt;
        vec3 target = P.pos + pr * lat + pf * fw; { float px = pathX(target.z); target.x = clampf(target.x, px - 17, px + 17); }   // out of the trees and onto the run
        if (planted) target = e.spot; else if (e.mode == 2) target = P.pos + flatv(P.vel) * 0.3f;   // charging: straight at you
        vec3 to = flatv(target - e.pos);
        vec3 vh = flatv(e.vel);
        vec3 want;
        if (planted) { float tl = len(to); want = tl > 1.2f ? to * (tmin(28.0f, tl * 1.5f) / tl) : V(0, 0, 0); }
        else if (e.mode == 2) { float tl = len(to); want = to * ((pspeed + T_RAMSPD * (boss ? 0.8f : 1.0f)) / tmax(tl, 0.01f)); }
        else { vec3 corr = to * 0.85f; float cl = len(corr); if (cl > 24) corr = corr * (24 / cl); want = flatv(P.vel) + corr; if (e.mode == 1 && (e.type == E_RAMMER || rare)) want = want * 0.85f; }
        // ski round the trees, keep apart from each other and from you
        vec3 vd = len(vh) > 1 ? norm(vh) : pf; vec3 vr = V(vd.z, 0, -vd.x);
        bool killed = false;
        float look = 7 + len(vh) * 0.55f;
        forTrees(e.pos.x, e.pos.z, look + 2, [&](const Tree& t) {
            if (killed) return; vec3 d = V(t.x - e.pos.x, 0, t.z - e.pos.z); float dist = len(d);
            if (boss) { if (dist < t.r + 0.5f * sc) fellTree(t, vh, false); return; }   // bosses go straight through the forest
            if (dist < t.r + 0.3f && e.pos.y < t.y + t.h * 0.9f) {
                if (!rare && len(vh) > 16 && rnd() < T_TIMBER) { killed = true; if (t.r < 0.5f) fellTree(t, vh, false); return; }   // sometimes the forest wins (and a thin one comes down with him)
                vec3 out = dist > 1e-3f ? d * (-1.0f / dist) : V(1, 0, 0); e.pos = e.pos + out * (t.r + 0.35f - dist); vh = vh * 0.5f + out * 3; return;
            }
            float ah = dot(d, vd); if (ah < -1 || ah > look) return; float lt = dot(d, vr);
            if (fabsf(lt) < 2.8f) want = want + vr * ((lt > 0 ? -1.0f : 1.0f) * (look + 1 - ah) * (2.0f + len(vh) * 0.08f));
        });
        if (killed) { sfxAt(S_TREE, e.pos + V(0, 1, 0), 0.9f, 15); if (killEnemy(e, vd, false, 2, 0.6f)) { if (!g_attract && len(e.pos - P.pos) < 90) event("TIMBER!", 60, C_GREEN); continue; } }
        for (auto& o : EN) if (&o != &e && o.alive && !offGround(o.type)) { vec3 d = flatv(e.pos - o.pos); float l = len(d); if (l < 4 && l > 1e-3f) want = want + d * ((4 - l) * 2.5f / l); }
        { vec3 d = flatv(e.pos - P.pos); float l = len(d); if (l < 4.5f && l > 1e-3f) want = want + d * ((4.5f - l) * 3.0f / l); }
        float wl = len(want); float cap = e.mode == 2 ? pspeed + T_RAMSPD + 4 : planted ? 30.0f : tmin(maxS, pspeed + T_ENCATCH + (boss ? 10 : 0)); if (wl > cap) want = want * (cap / wl);
        vec3 dv = want - vh; float dl = len(dv), acc = T_ENACC * dt * (e.mode == 2 ? 2.6f : boss ? 1.6f : 1.0f); if (dl > acc) dv = dv * (acc / dl);
        vh = vh + dv; e.lean += ((-dot(dv, vr) / tmax(dt, 1e-4f)) * 0.02f - e.lean) * tmin(1.0f, dt * 5); e.lean = clampf(e.lean, -0.5f, 0.5f);
        if (e.burnT > 0) e.lean = sinf(e.anim * 19) * 0.45f; else if (e.flinch > 0) e.lean += sinf(e.anim * 40) * e.flinch * 0.5f;
        float oldH = groundH(e.pos.x, e.pos.z);
        if (!e.air) { const Site& s = siteAt(e.pos.z); if (s.kind == H_BRIDGE && e.pos.z > s.z - GORGEW - 5 && e.pos.z < s.z - GORGEW - 2.5f && len(vh) > 17 && gorgeCut(s, e.pos.x, s.z) > 5) { float y; if (!deckAt(e.pos.x, s.z - GORGEW + 2, y) || brGone(s.k)) { e.air = true; e.vy = e.dhdt + 7.5f; e.pos.y = oldH + 0.03f; } } }   // no bridge under him: he jumps it, if he's quick enough
        e.pos.x += vh.x * dt; e.pos.z += vh.z * dt; caveKeep(e, vh); e.vel.x = vh.x; e.vel.z = vh.z;
        float h = groundH(e.pos.x, e.pos.z), dhdt = (h - oldH) / dt;
        if (!e.air) { if (dhdt < e.dhdt - GRAV * dt * 2.5f && len(vh) > 12) { e.air = true; e.vy = e.dhdt; e.pos.y = oldH + e.vy * dt; } else { e.pos.y = h; e.vy = clampf(dhdt, -60.0f, 30.0f); } e.dhdt = tmin(dhdt, 7.0f); }   // (the side of a kicker is a step, not a launch pad)
        if (e.air) { e.vy -= GRAV * dt; e.pos.y += e.vy * dt; if (e.pos.y <= h && !inGorge(e.pos.x, e.pos.y, e.pos.z)) { e.pos.y = h; e.air = false; e.dhdt = tmin(dhdt, 7.0f); if (len(e.pos - P.pos) < 60) snowPuff(e.pos, e.vel * 0.3f, 8, 1.5f); } }
        if (e.mode == 4 && !e.air) {   // the ground pound lands: a ring of snow rolls out from him
            Wave w; w.c = e.pos; w.r = 1.5f * sc; w.maxR = 70; w.hit = w.passed = false; WAVES.push_back(w); LOG("ground pound at %.1f", g_playT);
            e.mode = 0; e.throwT = rnd(1.6f, 2.4f); e.an.slam = 0.7f;
            snowPuff(e.pos, V(0, 0, 0), 80, 9, 0.6f); sfxAt(S_BOOM, e.pos, 1.3f, 120, 0.45f); sfxAt(S_TREE, e.pos, 1.0f, 80, 0.5f);
            if (!g_attract) { g_au.ui(S_BOOM, 0.9f, 0.35f); popup("JUMP!", C_CYAN, 2); }   // the slam you can't miss: a deep boom and a call
            if (len(e.pos - P.pos) < 90) g_shake = tmax(g_shake, 1.2f);
        }
        e.vel.y = e.air ? e.vy : clampf(dhdt, -60.0f, 30.0f);
        if (len(vh) > 2) { float th = atan2f(vh.x, vh.z); e.heading += wrapAngle(th - e.heading) * tmin(1.0f, dt * 6); }
        else if (dP > 0.5f) { float th = atan2f(toP.x, toP.z); e.heading += wrapAngle(th - e.heading) * tmin(1.0f, dt * 4); }   // standing: face you
        trackStep(e.pos, e.heading, !e.air && len(vh) > 1.5f, e.type == E_BOARD ? 0.15f : e.type == E_YETI ? 0.4f : e.type == E_SLED ? 0.30f : isBeast(e.type) ? 0.10f : 0.0f, e.trk, e.trkS, e.trkOn);
        animEnemy(e, dt);
        // snow spray off the skis
        if (len(vh) > 15 && !e.air && rnd() < 0.25f && len(e.pos - P.pos) < 80) part(e.pos, e.vel * 0.5f + V(rnd(-1, 1), rnd(0.5f, 2), rnd(-1, 1)), rnd(0.3f, 0.6f), rnd(0.1f, 0.2f), V(0.96f, 0.98f, 1), 1);
        // bodies in the way: ski into a man standing on the run and you either bowl him over or bounce off him
        bool justCracked = e.elite && e.armor == 0 && e.hitT > -1.0f;   // you just bounced off his armour: a second to get clear before he can hurt you again
        if (planted && !justCracked && dP < 1.1f * sc && P.pos.y < e.pos.y + 1.8f * sc && P.crashT <= 0 && !P.dead) {
            float sp = len(P.vel);
            // you always go straight through: he's bowled over, you take a knock, your speed is untouched
            if (sp > 4 && e.elite && e.armor > 0) {   // an armoured one: you crack him and bounce, he stays up for now
                killEnemy(e, norm(flatv(P.vel) + V(0, 0.6f, 0)), false, 7, 1.5f);
                if (!g_attract) { hurtPlayer(T_BLOCKDMG * 0.5f, "BLOCKED!"); stumble(0.8f, e.pos - P.pos); }
                continue;
            }
            if (sp > 4) { if (killEnemy(e, norm(flatv(P.vel) + V(0, 0.6f, 0)), false, 7, 1.5f) && !g_attract) { hurtPlayer(T_BLOCKDMG * (sp > 28 ? 0.35f : 1.0f), "BLOCKED!"); stumble(sp > 28 ? 0.45f : 0.8f, e.pos - P.pos); event("BOWLED OVER", 260, C_GOLD); } continue; }   // the knock first, so the kill starts the new combo
        }
        // attacks, only once there's a fight on
        float d = len(P.pos - e.pos);
        bool front = dot(flatv(e.pos - P.pos), pf) > -10;
        if (e.mode == 3 && e.modeT <= 0) { e.mode = 4; e.air = true; e.vy = 13; e.pos.y += 0.05f; sfxAt(S_WHIZ, e.pos + V(0, 2, 0), 1.0f, 40, 0.4f); }   // up he goes
        if (e.mode == 1 && e.modeT <= 0) {   // wind-up over
            if (e.type == E_SNIPER) { enemyThrow(e, 0, 1); e.mode = 0; e.throwT = rnd(2.4f, 4.0f); }
            else { e.mode = 2; e.modeT = boss ? 2.6f : 2.2f; e.minD = 1e9f; e.cur = 0; if (!isBeast(e.type)) sfxAt(S_WHIZ, e.pos + V(0, 1, 0), 0.9f, 20, boss ? 0.5f : 0.8f); }
        }
        if (e.mode == 2) {   // charging
            e.minD = tmin(e.minD, dP);
            if (isBeast(e.type) && e.cur == 0 && dP < 10 && !e.air) { e.cur = 1; e.air = true; e.vy = e.dhdt + 4.8f;   /* (up from the slope, whichever way that's going) */ e.pos.y += 0.05f; sfxAt(S_GROWL, e.pos + V(0, 1, 0), 1.0f, 18, e.type == E_CAT ? 1.35f : 1.7f); }   // the pounce
            const float hs = tmax(1.0f, sc); bool hit = dP < 1.5f * hs && fabsf(P.pos.y - e.pos.y) < 1.8f * hs && !P.dead && P.crashT <= 0;
            bool past = e.minD < dP - 4 && dP > 6;   // came close, now going away: missed
            if (hit) {
                static char why[48]; snprintf(why, sizeof why, boss ? "FLATTENED BY %s" : e.type == E_SLED ? "RUN OVER!" : e.type == E_CAT ? "MAULED!" : e.type == E_WOLF ? "BITTEN!" : "RAMMED!", bossName(e.type));
                // a hard knock sideways and a lot of damage, but you keep skiing at the same speed
                { popup(why, C_RED, e.type == E_WOLF ? 1 : 2); hurtPlayer(boss ? T_BOSSRAM : e.type == E_SLED ? T_SLEDDMG : e.type == E_CAT ? T_CATDMG : e.type == E_WOLF ? T_WOLFDMG : T_RAMDMG, why); stumble(boss ? 1.4f : e.type == E_WOLF ? 0.4f : 1.0f, toP * -1.0f); }
                e.mode = 0; e.throwT = rnd(3.5f, 5.0f); g_shake = tmax(g_shake, 1.4f);
            } else if (e.modeT <= 0 || past) {
                e.mode = 0; e.throwT = boss ? rnd(1.4f, 2.4f) : rnd(3.0f, 5.0f);
                if (e.minD < 6 * sc && !P.dead && !g_attract) event(boss ? "DODGED THE BOSS" : "DODGED", boss ? 400 : 150, C_CYAN);
            }
        }
        if (e.windT > 0) {
            e.windT -= dt;
            if (e.windT <= 0) {
                int mv = boss ? e.cur : -1;
                int kind = boss && e.type == E_YETI && (mv == 2 || mv == 4) ? 2 : 0;
                float side = mv == 0 ? (e.volley - 3) * 3.0f : mv == 4 && e.type == E_KING ? (e.volley - 7) * 2.6f : mv == 4 ? (e.volley - 2) * 5.0f : 0;
                enemyThrow(e, side, kind);
                if (--e.volley > 0) e.windT = mv == 4 ? (e.type == E_YETI ? 0.4f : 0.07f) : boss && e.type == E_KING && mv == 2 ? 0.11f : 0.16f;
                else e.throwT = boss ? rnd(1.3f, 2.2f) : rnd(2.0f, 3.8f) * (e.type == 1 ? 1.4f : 1.0f);
            }
        } else if (war && e.burnT <= 0 && e.mode == 0) {
            e.throwT -= dt * (boss ? 1.0f : rateMul * T_ENTHROW) * DF.throwR;
            if (e.throwT <= 0) {
                if (boss && d < 110) {   // a boss works through his moves: a fanned volley, a charge, then his special
                    int a = e.atk++ % (e.elite ? 5 : 3); e.cur = a;
                    if (a == 0) { e.windT = 0.7f; e.volley = 5; }
                    else if (a == 1) { e.mode = 1; e.modeT = 0.9f * DF.tell; }
                    else if (a == 2 && e.type == E_YETI) { e.windT = 1.0f; e.volley = 1; }    // a boulder
                    else if (a == 2) { e.windT = 0.6f; e.volley = 8; }                          // the king's barrage
                    // the elite moves
                    else if (a == 3 && e.type == E_YETI) { e.mode = 3; e.modeT = 1.0f * DF.tell; sfxAt(S_SWING, e.pos + V(0, 2, 0), 1.0f, 40, 0.35f); if (!g_attract) popup("GROUND POUND - JUMP!", V(0.75f, 0.88f, 1.0f), 1); }
                    else if (a == 3 && [] { int g = 0; for (auto& o : EN) if (o.alive && o.elite && o.type == E_RAMMER) g++; return g >= 2 || (int)EN.size() >= (int)T_ENMAX; }()) { e.cur = 4; e.windT = 0.7f; e.volley = 14; }   // guard already out: royal hail instead
                    else if (a == 3) { g_guardQ += 2; g_guardAt = e.pos; e.throwT = 1.5f; sfxAt(S_SPECIAL, e.pos + V(0, 2, 0), 0.8f, 60, 0.45f); if (!g_attract) popup("THE KING CALLS HIS GUARD", V(1.0f, 0.8f, 0.3f), 1); }
                    else if (e.type == E_YETI) { e.windT = 1.0f; e.volley = 3; }    // an avalanche: three boulders, fanned
                    else { e.windT = 0.7f; e.volley = 14; }                         // royal hail: a wide, fast sweep
                }
                else if (e.type == E_RAMMER) { if (dP < 55 && dP > 7) { e.mode = 1; e.modeT = 0.6f * DF.tell; sfxAt(S_SWING, e.pos + V(0, 1, 0), 0.6f, 15, 0.6f); } }
                else if (e.type == E_SLED) {   // the man on the back throws twice, then the driver has a go
                    if (e.atk % 3 == 2) { if (dP < 60 && dP > 7) { e.atk++; e.mode = 1; e.modeT = 0.8f * DF.tell; sfxAt(S_ENGINE, e.pos, 1.2f, 25, 2.6f); } }
                    else if (d > 6 && d < 80) { e.atk++; e.windT = 0.45f; e.volley = 4; } }
                else if (isBeast(e.type)) { if (dP < 48 && dP > 5) { e.mode = 1; e.modeT = (e.type == E_CAT ? 0.8f : 0.5f) * DF.tell; sfxAt(S_GROWL, e.pos + V(0, 1, 0), 0.9f, 22, e.type == E_CAT ? 0.95f : 1.3f); } }
                else if (e.type == E_SNIPER) { if (d < 175 && d > 18) { e.mode = 1; e.modeT = T_SNIPAIM * DF.tell; } }
                else if (e.type == E_BLOCKER) { if (d < 70 && d > 6 && front) { e.windT = 0.45f; e.volley = 2; } }
                else if (!boss && d > 6 && d < 75) { e.windT = 0.45f; e.volley = e.type == 2 ? 3 : 1; }
            }
        }
    }
    foeCalls(); updateProps(dt);
    // the king's guard: armoured rammers, called in beside him
    while (g_guardQ > 0) {
        g_guardQ--; spawnEnemy(E_RAMMER); Enemy& gd = EN.back(); gd.elite = true; gd.armor = 1;
        float s = (g_guardQ & 1) ? -1.0f : 1.0f; gd.pos = g_guardAt + pr * (s * rnd(5, 9)) + pf * rnd(-3, 3); gd.pos.y = groundH(gd.pos.x, gd.pos.z);
        gd.lat = s * rnd(6, 12); gd.fwd = rnd(5, 20); gd.throwT = rnd(0.8f, 1.6f); gd.vel = flatv(P.vel);
        snowPuff(gd.pos, V(0, 0, 0), 30, 4, 0.4f);
    }
    // ground pound shockwaves: a low wall of snow rolling outwards. Be off the ground when it reaches you
    for (size_t i = 0; i < WAVES.size();) {
        Wave& w = WAVES[i]; float r0 = w.r; w.r += 16 * dt;
        float pd = len(flatv(P.pos - w.c));
        if (!w.passed && pd >= r0 - 1.2f && pd <= w.r + 1.2f) {
            float above = P.pos.y - groundH(P.pos.x, P.pos.z);
            bool jumped = g_playT - g_jumpAt < 0.25f || P.jumpBuf > 0;   // a jump pressed just as it arrives counts
            if (above < 0.6f && !jumped && !P.dead && !g_attract) { w.passed = true; hurtPlayer(T_WAVEDMG, "SHOCKWAVE"); stumble(0.8f, P.pos - w.c); popup("SHOCKWAVE", C_RED, 2); g_shake = tmax(g_shake, 1.0f); }
            else if (!P.dead && !g_attract) { w.passed = true; event("JUMPED THE WAVE", 350, C_CYAN); }
        }
        // the visible wall: a ring of flying snow (only the part near you)
        for (int k = 0; k < 18; k++) {
            float a = rnd(0, 2 * PI); vec3 at = w.c + V(sinf(a), 0, cosf(a)) * w.r; if (len(flatv(at - P.pos)) > 90) continue; at.y = groundH(at.x, at.z);
            part(at + V(0, rnd(0, 0.6f), 0), V(sinf(a), 0, cosf(a)) * rnd(3, 8) + V(0, rnd(2, 5), 0), rnd(0.25f, 0.45f), rnd(0.25f, 0.5f), V(0.95f, 0.97f, 1.0f), 1);
        }
        if (w.r > w.maxR) { WAVES[i] = WAVES.back(); WAVES.pop_back(); } else i++;
    }
    // the ones that fell behind or wandered off go home (bosses only if you really lose them)
    for (auto& e : EN) if (e.alive && !inContest(e)) { vec3 d = e.pos - P.pos; float lim = isBoss(e.type) ? 500.0f : isFoe(e.type) ? 90.0f : 140.0f; if (dot(flatv(d), pf) < -lim || len(d) > lim + (e.type == E_HELI ? 220.0f : isFoe(e.type) ? 190.0f : 100.0f)) { e.alive = false; if (isRare(e.type) && !g_attract) LOG("rare gone: %s after %.0f s, %.0f m away (%.0f %.0f %.0f), hp %.0f", rareName(e.type), e.anim, len(d), d.x, d.y, d.z, e.hp); } }
    EN.erase(std::remove_if(EN.begin(), EN.end(), [](const Enemy& e) { return !e.alive; }), EN.end());
    // more of them the further down you get
    rareSpawns(dt, bossUp); rivalsUpdate(dt, bossUp); foeSpawns(dt, bossUp);
    // Only the ones close enough to matter count, and the emptier it is round you the sooner the next ones come: somebody who shoots fast
    // meets more of them instead of clearing the mountain. While a boss is up, part of the crowd stays out of it
    int alive = 0, all = 0; for (auto& e : EN) if (crowds(e.type)) { all++; alive += len(e.pos - P.pos) < 100; }
    bossUp = false; for (auto& e : EN) if (isBoss(e.type)) bossUp = true;
    const float crowd = (T_ENBASE + mins * T_ENPERMIN) * DF.count * (bossUp ? T_ENBOSS : 1.0f); const int maxEn = tmin((int)T_ENMAX, (int)(crowd + 0.5f));
    if (g_attract) { alive = all; }
    g_spawnT -= dt * lerpf(T_ENEMPTY, 1, clampf(alive / tmax(1.0f, maxEn * 0.7f), 0, 1)); if (g_spawnT <= 0 && alive < maxEn && all < maxEn + 6 && !P.dead && (deepIn(P.pos.z + 60) || !caveIn(P.pos.z + 40, 55))) {   // (nobody steps out of a wall of ice)
        spawnEnemy(); g_spawnT = T_ENSPAWN * (1 - 0.5f * prog) * rnd(0.7f, 1.3f);
        if (!g_attract && g_playT > 45 && rnd() < T_ENSQUAD) {   // and his friends, out of the same trees
            const vec3 at = EN.back().pos; const bool roof = EN.back().air, far_ = EN.back().type == E_SNIPER || EN.back().type == E_BLOCKER; const int more = tmin(maxEn - alive - 1, prog > 0.4f && rnd() < 0.5f ? 2 : 1);
            for (int i = 0; i < more && !roof && !far_; i++) { spawnEnemy(prog > 0.05f && rnd() < 0.4f ? E_BOARD : E_SKIER); Enemy& e = EN.back(); if (e.air) continue; const float s = e.lat < 0 ? -1.0f : 1.0f, s0 = at.x < pathX(at.z) ? -1.0f : 1.0f; e.lat *= s * s0; e.pos = V(at.x + s0 * 2.0f * (i + 1), 0, at.z - 4.0f * (i + 1)); e.pos.y = groundH(e.pos.x, e.pos.z); } } }
}

// ---------------------------------------------------------------- snowballs, gibs, particles
static void updateBalls(float dt) {
    vec3 pc = P.pos + V(0, 1.0f, 0);
    for (size_t i = 0; i < BALLS.size();) {
        Ball& b = BALLS[i]; bool dead = false; b.v.y -= BALLG * dt; vec3 old = b.p; b.p = b.p + b.v * dt; b.life -= dt;
        // swept hit against the player (a capsule from knees to head)
        vec3 seg = b.p - old; float sl = dot(seg, seg); float t = sl > 1e-6f ? clampf(dot(pc - old, seg) / sl, 0, 1) : 0; vec3 cp = old + seg * t; vec3 dd = cp - pc; dd.y *= 0.6f;
        if (!P.dead && len(dd) < 0.85f + b.rad) { snowPuff(cp, P.vel * 0.8f, 18, 3, 0.25f); hurtPlayer(b.dmg, "COMBO SPLATTED"); stumble(b.kind == 2 ? 1.0f : b.kind == 1 ? 0.5f : 0.3f, b.v - P.vel); dead = true; if (b.kind >= 4) sfxAt(b.kind == 4 ? S_ICE : S_CHOP, cp, 0.8f, 10, 1.3f); }
        if (!dead && !b.whiz && len(b.p - pc) < 4.5f && dot(b.v - P.vel, pc - b.p) < 0) { b.whiz = true; sfxAt(S_WHIZ, b.p, 0.5f, 4); }
        if (b.kind == 5 && rnd() < 0.5f) part(b.p, b.v * 0.6f, rnd(0.2f, 0.4f), rnd(0.1f, 0.2f), V(1.6f, rnd(0.5f, 0.9f), 0.15f), 5);
        if (!dead && b.p.y < meshH(b.p.x, b.p.z) + b.rad * 0.5f) { if (b.kind == 5) coalAt(b.p); snowPuff(b.p, V(0, 1, 0), b.kind == 2 ? 40 : 6, b.kind == 2 ? 5.0f : 2.0f); if (len(b.p - pc) < 40) sfxAt(S_SNOWHIT, b.p, 0.35f, 6, 1.3f); dead = true; }
        if (!dead && caveSolid(b.p)) { snowPuff(old, V(0, -1, 0), b.kind == 2 ? 30 : 6, 2.0f); dead = true; }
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
    if (rnd() < 0.3f * tmin(1.0f, T_SNOWFX) && !caveIn(P.pos.z + 25, 25)) {   // spindrift: the wind drags loose snow along the ground
        vec3 a = P.pos + V(rnd(-28, 24), 0, rnd(2, 48)); a.y = groundH(a.x, a.z) + rnd(0.05f, 0.35f); float s = (groundH(a.x + 2, a.z + 0.6f) - groundH(a.x, a.z)) / 2;
        part(a, V(6, 6 * s + 0.9f, 1.8f), rnd(0.8f, 1.6f), rnd(0.03f, 0.08f), V(0.97f, 0.98f, 1.0f), 1);
    }
    for (size_t i = 0; i < PARTS.size();) {
        Part& p = PARTS[i]; p.life -= dt; bool dead = p.life <= 0;
        switch (p.kind) {
        case 0: p.v.y -= GRAV * dt; p.v = p.v * (1 - 0.6f * dt); p.p = p.p + p.v * dt; if (p.p.y < meshH(p.p.x, p.p.z)) { if (rnd() < 0.55f * tmax(1.0f, T_DECALS)) decal(p.p, p.size * rnd(2.0f, 4.5f), p.col); dead = true; } break;
        case 1: p.v.y -= 2.5f * dt; p.v = p.v * (1 - 2.2f * dt); p.p = p.p + p.v * dt; break;
        case 2: p.v = p.v * (1 - 2.5f * dt); p.v.y -= 0.6f * dt; p.p = p.p + p.v * dt; p.size += dt * 0.9f; break;
        case 3: case 7: p.p = p.p + p.v * dt; break;
        case 4: p.v.y -= GRAV * dt; p.p = p.p + p.v * dt; if (p.p.y < meshH(p.p.x, p.p.z)) dead = true; break;
        case 8: { const vec3 w = P.vel * 0.85f; p.v = w + (p.v - w) * (1 - 1.7f * dt); p.v.y += 1.6f * dt; p.p = p.p + p.v * dt; p.size += dt * 0.9f; } break;   // the flamer's jet: it slows against your own rush, so it goes where you point it at any speed
        case 5: p.v = p.v * (1 - 2.2f * dt); p.v.y += 3.5f * dt; p.p = p.p + p.v * dt; p.size += dt * 0.9f; break;
        case 6: p.v = p.v * (1 - 1.3f * dt); p.v.y += 0.9f * dt; p.p = p.p + p.v * dt; p.size += dt * 0.8f; break;
        }
        if (dead) { PARTS[i] = PARTS.back(); PARTS.pop_back(); } else i++;
    }
    for (size_t i = 0; i < TRACERS.size();) { TRACERS[i].t += dt; TRACERS[i].a += P.vel * dt; if (TRACERS[i].t > 0.22f) { TRACERS[i] = TRACERS.back(); TRACERS.pop_back(); } else i++; }
    for (auto& p : POPS) p.t += dt; while (!POPS.empty() && POPS.back().t > 2.6f) POPS.pop_back();
    for (size_t i = 0; i < SPLATS.size();) { SPLATS[i].t += dt; if (SPLATS[i].t > 1.6f) { SPLATS[i] = SPLATS.back(); SPLATS.pop_back(); } else i++; }
}

// ---------------------------------------------------------------- the rifle
static bool rayTerrain(vec3 o, vec3 d, float maxT, float& tHit) {
    float t = 0.3f, step = 1.0f;
    for (; t < maxT; t += step) {
        vec3 p = o + d * t; if (p.y < groundH(p.x, p.z) || caveSolid(p)) {
            float a = t - step, b = t; for (int i = 0; i < 10; i++) { float m = (a + b) * 0.5f; vec3 qq = o + d * m; if (qq.y < groundH(qq.x, qq.z) || caveSolid(qq)) b = m; else a = m; }
            tHit = b; return true;
        }
        step = tmin(0.8f + t * 0.012f, caveIn(p.z, 6) ? 1.1f : 99.0f);   // (short steps past ice, so nothing thin is stepped over)
    }
    return false;
}
static bool rayTrees(vec3 o, vec3 d, float maxT, float& tHit, Tree* hitTree = nullptr) {
    float best = maxT; bool got = false;
    for (float t = 0; t < best; t += TC * 0.75f) {
        vec3 p = o + d * t; if (p.y - groundH(p.x, p.z) > 22) continue;
        forTrees(p.x, p.z, TC * 0.8f, [&](const Tree& tr) {
            float ox = o.x - tr.x, oz = o.z - tr.z, a = d.x * d.x + d.z * d.z; if (a < 1e-6f) return;
            float b = ox * d.x + oz * d.z, c = ox * ox + oz * oz - tr.r * tr.r, disc = b * b - a * c; if (disc < 0) return;
            float th = (-b - sqrtf(disc)) / a; if (th < 0 || th >= best) return; float y = o.y + d.y * th; if (y < tr.y - 0.5f || y > tr.y + tr.h * 0.85f) return;
            best = th; got = true; if (hitTree) *hitTree = tr;
        });
    }
    tHit = best; return got;
}
static void fireRifle(vec3 eye, vec3 dir, vec3 muzzle) {
    P.mag[W_RIFLE]--; P.boltT = BOLT_T; P.recoil = 1; airKick(dir, 2.5f); g_shake = tmax(g_shake, 0.25f); S.shots++; provoke();
    g_au.ui(S_RIFLE, 0.85f, rnd(0.96f, 1.04f)); g_au.add(S_BOLT, 0.35f, 0.35f, 1, 1, 0.22f);
    for (int i = 0; i < 6; i++) part(muzzle + dir * (0.08f + i * 0.12f), P.vel, 0.045f, 0.10f - i * 0.013f, V(1.0f, 0.92f - i * 0.05f, 0.6f - i * 0.08f), 7);   // (lights up the snow; the flash you see is on the gun)
    float tT = 600, tTr = 600; Tree htree; bool hT = rayTerrain(eye, dir, 600, tT); float lim = hT ? tT : 600; bool hTr = rayTrees(eye, dir, lim, tTr, &htree);
    float block = hTr ? tTr : lim;
    // what it went through
    struct Hit { float t; Enemy* e; bool head; }; std::vector<Hit> hits;
    for (auto& e : EN) {
        if (!e.alive) continue; bool head = false; float bt = hitEnemy(e, eye, dir, 0.27f, head);
        if (bt < block) { Hit h = { bt, &e, head }; hits.push_back(h); }
    }
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.t < b.t; });
    if (T_RIFLEPIERCE < 0.5f && hits.size() > 1) hits.resize(1);
    bool sniped = false;
    for (size_t i = 0; i < BALLS.size();) { float t = raySphere(eye, dir, BALLS[i].p, 0.55f); if (t >= 0 && t < block) { snowPuff(BALLS[i].p, V(0, 0, 0), 25, 4, 0.3f); sfxAt(S_PUFF, BALLS[i].p, 0.7f, 15); BALLS[i] = BALLS.back(); BALLS.pop_back(); sniped = true; if (!g_attract) event("SNOWBALL SNIPED", 90, C_WHITE); } else i++; }
    { int k = (int)floorf(eye.z / SMC); for (int kk = k - 2; kk <= k + 6; kk++) { Snowman m; if (!snowmanAt(kk, m) || g_deadSnowmen.count(m.id)) continue; float t = raySphere(eye, dir, V(m.x, m.y + 0.9f, m.z), 0.75f);
        if (t >= 0 && t < block) { g_deadSnowmen.insert(m.id); snowPuff(V(m.x, m.y + 1, m.z), dir * 6, 60, 5, 0.4f); for (int i = 0; i < 3; i++) part(V(m.x, m.y + 1.4f, m.z), dir * 5 + rndSphere() * 4 + V(0, 4, 0), 3, 0.1f, V(1, 0.45f, 0.05f), 4); sfxAt(S_PUFF, V(m.x, m.y, m.z), 0.8f, 20); if (!g_attract) event("SNOWMAN", 40, C_WHITE); sniped = true; } } }
    if (caveShot(eye, dir, hits.empty() ? block : tmin(block, hits[0].t))) sniped = true;   // down comes an icicle
    if (propShot(eye, dir, hits.empty() ? block : tmin(block, hits[0].t))) sniped = true;   // presents, stones, flags
    int n = (int)hits.size(), nBoss = 0, cr0 = g_cracks; const bool flipping = flippingNow();
    for (int i = 0; i < n; i++) {
        Enemy& e = *hits[i].e; bool head = hits[i].head; float dist = hits[i].t; bool eAir = e.air;
        if (!killEnemy(e, dir, head, 0, head ? 1.3f : 1.0f)) { nBoss++; continue; }
        if (g_attract) continue;
        if (eAir && !P.ground && P.airT > 0.15f) { special(head ? "DOGFIGHT HEADSHOT" : "DOGFIGHT", head ? 1100 : 800, 2, C_CYAN); continue; }   // both of you flying
        char nm[96]; int pts = (int)(head ? T_HEADPTS : T_KILLPTS); strcpy(nm, head ? "HEADSHOT" : "KILL"); if (head) S.heads++;
        if (eAir) { strcat(nm, " +SKY"); pts += 150; }
        if (!P.ground && P.airT > 0.15f) { strcat(nm, " +AIR"); pts += 100; }
        if (flipping) { strcat(nm, " +FLIP"); pts += 220; }
        if (dist > 90) { strcat(nm, " +LONG"); pts += 150; } else if (dist < 7) { strcat(nm, " +CLOSE"); pts += 60; }
        if (P.crashT > 0) { strcat(nm, " +TUMBLE"); pts += 300; }
        event(nm, pts, head ? C_GOLD : C_RED);
    }
    if (n > 0) { g_hitmark = 0.25f; if (hits[0].head) { g_headmark = 0.35f; g_au.ui(S_HEAD, 0.45f); } g_au.ui(S_KILL, 0.9f, n > 1 ? 0.85f : 1.0f); g_white = tmax(g_white, 0.05f + 0.05f * n); }
    // a kill puts the round straight back in and racks the next one fast: never miss and you never reload
    // cracking an elite's armour counts as half a kill: the round comes back, the bolt is halfway quick, half a body for collaterals
    int nCrack = g_cracks - cr0;
    if (n - nBoss > 0 || nCrack > 0) {
        if (T_RIFLEREFUND > 0.5f) P.mag[W_RIFLE] = tmin(P.mag[W_RIFLE] + 1, WD[W_RIFLE].mag);
        P.boltT = BOLT_T * (n - nBoss > 0 ? T_RIFLEKILLBOLT : 0.5f * (1 + T_RIFLEKILLBOLT)); g_au.ui(S_MAGOUT, 0.3f, 1.5f);
    }
    { int nk = n - nBoss + nCrack / 2; if (nk >= 2 && !g_attract) { char b[40]; snprintf(b, sizeof b, nk >= 3 ? "MEGA COLLATERAL x%d" : "COLLATERAL x%d", nk); special(b, 400 * (nk - 1) * (nk - 1), nk - 1, C_PINK); g_hitstop = tmax(g_hitstop, 0.12f); } }
    if (!g_attract) {
        if (n > 0 || sniped) {
            S.hits++; S.streak++; S.bestStreak = tmax(S.bestStreak, S.streak);
            int s = S.streak; if (s == 3 || s == 5 || s == 8 || (s >= 10 && s % 5 == 0)) { char b[40]; snprintf(b, sizeof b, "%d IN A ROW", s); event(b, 60 * s, C_GOLD); g_au.ui(S_STREAK, 0.45f); }
        } else { if (S.streak >= 3) popup("STREAK BROKEN", V(0.7f, 0.7f, 0.75f)); S.streak = 0; }
    }
    vec3 end = eye + dir * (n > 0 ? tmax(block, hits.back().t) : block);
    if (block < 600) end = eye + dir * block;
    Tracer tr = { muzzle, end, 0 }; TRACERS.push_back(tr);
    if (hTr && tTr <= lim) { for (int i = 0; i < 14; i++) part(end - dir * 0.3f, rndSphere() * 4 - dir * 3 + V(0, 2, 0), rnd(0.5f, 1.0f), rnd(0.025f, 0.05f), V(0.35f, 0.24f, 0.14f), 4); snowPuff(end, V(0, -1, 0), 10, 2); damageTree(htree, T_RIFLETREE, dir, end); }
    if (n > 0) g_lastKillDist = hits[0].t;
    else if (hT) snowPuff(end, V(0, 2, 0) - dir * 2, 16, 2.5f, 0.3f);
}

// ---------------------------------------------------------------- the rest of the arsenal
static void killScore(const char* base, int pts, bool head, float dist, vec3 col, bool enemyAir = false) {
    if (g_attract) return;
    char nm[80]; snprintf(nm, sizeof nm, "%s", base); if (head) S.heads++;
    if (!P.ground && P.airT > 0.15f) { strcat(nm, " +AIR"); pts += 100; }
    if (P.grind) { strcat(nm, " +GRIND"); pts += 180; }
    if (enemyAir) { strcat(nm, " +SKY"); pts += 150; }
    if (P.rocketJ && !P.ground) { strcat(nm, " +ROCKET RIDE"); pts += 300; }
    if (flippingNow()) { strcat(nm, " +FLIP"); pts += 220; }
    if (dist > 90) { strcat(nm, " +LONG"); pts += 150; }
    if (P.crashT > 0) { strcat(nm, " +TUMBLE"); pts += 300; }
    event(nm, pts, col);
}
static void shotStreak(bool hit) {
    if (g_attract) return;
    if (hit) { S.hits++; S.streak++; S.bestStreak = tmax(S.bestStreak, S.streak); int s = S.streak;
        if (s == 3 || s == 5 || s == 8 || (s >= 10 && s % 5 == 0)) { char b[40]; snprintf(b, sizeof b, "%d IN A ROW", s); event(b, 60 * s, C_GOLD); g_au.ui(S_STREAK, 0.45f); } }
    else { if (S.streak >= 3) popup("STREAK BROKEN", V(0.7f, 0.7f, 0.75f)); S.streak = 0; }
}
static void killFx(int n, bool head) {
    if (n <= 0) return;
    g_hitmark = 0.25f; if (head) { g_headmark = 0.35f; g_au.ui(S_HEAD, 0.45f); } g_au.ui(S_KILL, 0.9f, n > 1 ? 0.85f : 1.0f); g_white = tmax(g_white, 0.05f + 0.05f * n);
}
static void ignite(Enemy& e) { if (e.burnT > 0) return; e.burnT = T_BURN; e.wild = false; sfxAt(S_IGNITE, e.pos + V(0, 1, 0), 0.8f, 15, rnd(0.9f, 1.1f)); }

// minigun: hold to spin the barrels up, then a wall of lead. Rounds go through people; a body shot or two drops a man,
// a headshot always does. Mow down enough in one burst for SHREDDER.
static void fireMini(vec3 eye, vec3 dir0, vec3 muzzle) {
    P.mag[W_MINI]--; airKick(dir0, 0.32f); P.boltT = WD[W_MINI].cycle; P.recoil = tmax(P.recoil, 0.35f); g_shake = tmax(g_shake, 0.1f); provoke();
    float spread = T_AKADS + T_AKSPREAD * (1 - P.zoom) + P.bloom * 0.012f; P.bloom = tmin(1.0f, P.bloom + 0.05f);
    P.lookPitch = clampf(P.lookPitch + T_AKCLIMB * (1 - P.zoom * 0.5f), -1.45f, 1.45f); P.lookYaw += rnd(-0.0025f, 0.0025f);
    vec3 dir = norm(dir0 + rndSphere() * spread);
    g_au.ui(S_MINI, 0.42f, rnd(0.93f, 1.07f));
    for (int i = 0; i < 4; i++) part(muzzle + dir * (0.05f + i * 0.09f) + rndSphere() * 0.02f, P.vel, 0.03f, 0.09f - i * 0.016f, V(1.0f, 0.85f - i * 0.06f, 0.4f), 7);   // (the brass comes out of the gun itself: anim.h)
    float tT = 400, tTr = 400; Tree htree; bool hT = rayTerrain(eye, dir, 400, tT); float lim = hT ? tT : 400; bool hTr = rayTrees(eye, dir, lim, tTr, &htree); float block = hTr ? tTr : lim;
    struct Hit { float t; Enemy* e; bool head; }; Hit hits[16]; int nh = 0;
    for (auto& e : EN) {
        if (!e.alive || nh >= 16) continue; bool head = false; float bt = hitEnemy(e, eye, dir, 0.26f, head);
        if (bt < block) hits[nh++] = { bt, &e, head };
    }
    std::sort(hits, hits + nh, [](const Hit& a, const Hit& b) { return a.t < b.t; }); if (T_MGPIERCE < 0.5f && nh > 1) nh = 1;
    float stop = nh > 0 && T_MGPIERCE < 0.5f ? hits[0].t : block;
    for (size_t i = 0; i < BALLS.size();) { float t = raySphere(eye, dir, BALLS[i].p, 0.55f); if (t >= 0 && t < stop) { snowPuff(BALLS[i].p, V(0, 0, 0), 20, 4, 0.3f); sfxAt(S_PUFF, BALLS[i].p, 0.6f, 15); BALLS[i] = BALLS.back(); BALLS.pop_back(); if (!g_attract) event("SNOWBALL SNIPED", 90, C_WHITE); } else i++; }
    caveShot(eye, dir, nh ? tmin(stop, hits[0].t) : stop); propShot(eye, dir, nh ? tmin(stop, hits[0].t) : stop);
    vec3 end = eye + dir * stop;
    if (rnd() < 0.55f) { Tracer tr = { muzzle, end, 0.08f }; TRACERS.push_back(tr); }
    int kills = 0;
    for (int i = 0; i < nh; i++) {
        Enemy& e = *hits[i].e; bool head = hits[i].head; vec3 hp = eye + dir * hits[i].t; const float bite = head ? (isMetal(e.type) || foeIs(e.type, FB_TOUGH | FB_BOSS) ? 2 * T_AKBODY : T_AKHEAD) : T_AKBODY;
        if (isFoe(e.type)) { const float g = foeGuard(e, dir, 8); if (g <= 0) { foeBlock(e, dir, 8); continue; } if (tough(e.type)) foeHurt(e, bite * g, dir, 8); else e.hp -= bite; } else e.hp -= bite;
        if (e.hp <= 0) { bool air = e.air; if (!killEnemy(e, dir, head, 8, head ? 1.2f : 0.95f)) continue; kills++; killFx(1, head); killScore(head ? "HEADSHOT" : "SHREDDED", head ? 200 : 90, head, hits[i].t, head ? C_GOLD : C_RED, air); g_lastKillDist = hits[i].t;
            P.mgBurstKills++; if (P.mgBurstKills == 4) special("SHREDDER", 600, 1, C_PINK); else if (P.mgBurstKills == 8) special("MEAT GRINDER", 1500, 2, C_PINK); }
        else {
            if (isMetal(e.type) || foeIs(e.type, FB_DRY)) { e.flinch = 0.6f; g_hitmark = tmax(g_hitmark, 0.12f); sfxAt(S_CHOP, hp, 0.4f, 20, rnd(1.7f, 2.2f)); for (int k = 0; k < 4; k++) part(hp, e.vel * 0.9f - dir * rnd(2, 6) + rndSphere() * 5, rnd(0.12f, 0.3f), 0.035f, V(1.0f, 0.85f, 0.4f), 3); continue; }   // sparks, not blood
            e.flinch = 1; e.vel = e.vel + flatv(dir) * 2.0f; g_hitmark = tmax(g_hitmark, 0.12f); sfxAt(S_FLESH, hp, 0.6f, 20, rnd(0.9f, 1.15f));
            for (int k = 0, m = fxN(14, T_BLOOD); k < m; k++) part(hp, e.vel * 0.8f + dir * rnd(2, 6) + rndSphere() * 2.5f, rnd(0.5f, 1.2f), rnd(0.04f, 0.09f), bloodCol(), 0);
        }
    }
    if (kills >= 2 && !g_attract) { char b[40]; snprintf(b, sizeof b, "COLLATERAL x%d", kills); special(b, 300 * (kills - 1), kills - 1, C_PINK); }
    if (nh == 0 || T_MGPIERCE > 0.5f) {
        if (hTr && tTr <= block + 0.01f) { for (int i = 0; i < 6; i++) part(end - dir * 0.3f, rndSphere() * 3 - dir * 2 + V(0, 1.5f, 0), rnd(0.4f, 0.8f), rnd(0.02f, 0.04f), V(0.35f, 0.24f, 0.14f), 4); damageTree(htree, T_AKTREE, dir, end); }
        else if (hT && rnd() < 0.6f) snowPuff(end, V(0, 2, 0) - dir * 2, 6, 2.0f, 0.22f);
    }
}

// RPG: a slow rocket that blows a hole in the run. Stand too close and it throws you (ROCKET JUMP on a clean landing).
static void fireRPG(vec3 eye, vec3 dir, vec3 from, vec3 muzzle) {   // from: where it really flies from. muzzle: where the tube looks like it is
    P.mag[W_RPG]--; airKick(dir, 9.0f); P.boltT = WD[W_RPG].cycle; P.recoil = 1.4f; g_shake = tmax(g_shake, 0.45f); S.shots++; provoke();
    g_au.ui(S_RPG, 0.8f, rnd(0.95f, 1.05f));
    const vec3 side = muzzle - from; Rocket r = { from, P.vel + dir * T_RPGSPD, 4.0f * 70 / tmax(T_RPGSPD, 20.0f) + 1.0f, 0, side - dir * dot(side, dir) }; ROCKETS.push_back(r);
    for (int i = 0; i < 14; i++) part(eye - dir * 0.8f + rndSphere() * 0.3f, P.vel - dir * rnd(4, 9) + rndSphere() * 2, rnd(0.5f, 1.0f), rnd(0.2f, 0.4f), V(0.75f, 0.75f, 0.78f), 6);   // backblast
    for (int i = 0; i < 6; i++) part(muzzle + dir * (i * 0.15f), P.vel, 0.05f, 0.16f - i * 0.02f, V(1.0f, 0.8f, 0.4f), 7);
}
static void boomFx(vec3 at, float X) {   // the bang itself, X times the size of a rocket's
    float dl = len(at - P.pos), XS = sqrtf(tmax(X, 0.0f));
    sfxAt(S_BOOM, at, 1.4f, 45, rnd(0.92f, 1.05f));
    g_shake = tmax(g_shake, 1.5f * clampf(1.2f - dl / 70, 0.2f, 1.0f)); g_white = tmax(g_white, clampf(0.45f - dl / 200, 0.05f, 0.45f));
    for (int i = 0, m = fxN(46, X * T_FIREFX); i < m; i++) part(at + rndSphere() * 1.2f * XS, rndSphere() * rnd(4, 11) * XS + V(0, 3, 0), rnd(0.35f, 0.8f), rnd(0.4f, 0.9f) * XS, V(1.7f, rnd(0.6f, 1.1f), 0.2f), 5);
    for (int i = 0, m = fxN(34, X * T_SMOKE); i < m; i++) part(at + rndSphere() * 1.5f * XS + V(0, 1, 0), rndSphere() * rnd(2, 5) * XS + V(0, 2.5f, 0), rnd(1.6f, 3.2f), rnd(0.4f, 0.8f) * XS, V(0.4f, 0.39f, 0.38f) * rnd(0.8f, 1.3f), 6);
    for (int i = 0, m = fxN(30, X); i < m; i++) part(at, rndSphere() * rnd(10, 26) * XS + V(0, 6, 0), rnd(0.2f, 0.5f), 0.05f, V(1.0f, 0.8f, 0.4f), 3);
    for (int i = 0, m = fxN(24, X); i < m; i++) part(at, rndSphere() * rnd(5, 14) * XS + V(0, rnd(4, 10), 0), rnd(1, 2), rnd(0.05f, 0.12f), V(0.12f, 0.1f, 0.09f), 4);
    snowPuff(at, V(0, 4, 0), fxN(60, X), 7 * XS, 0.45f);
    if (at.y - groundH(at.x, at.z) < 2) for (int i = 0; i < 6; i++) decal(at + V(rnd(-1.5f, 1.5f), 0, rnd(-1.5f, 1.5f)) * XS, rnd(0.8f, 1.6f) * XS, V(0.07f, 0.065f, 0.06f));
}
static void explode(vec3 at, Enemy* direct) {
    if (iceAt(at.x, at.z) && at.y < groundH(at.x, at.z) + 2) { Hole h = { at.x, at.z, 3.6f, 0.02f, 0 }; HOLES.push_back(h); }   // a hole in the lake
    caveBoom(at, 15); propBoom(at, 6); const float bang = 1 + 0.3f * g_perk[PK_BANG]; boomFx(at, T_EXPLFX * bang); const float KR = T_RPGRAD * bang;   // the kill radius
    int n = 0, cr0 = g_cracks; bool any = false;
    for (auto& e : EN) {
        if (!e.alive) continue; vec3 d = e.pos + V(0, 1, 0) - at; float l = len(d); e.part = 0;
        if (l < KR * tmin(2.6f, enScale(e.type)) || &e == direct) { bool eAir = e.air; any = true; if (!killEnemy(e, norm(d + V(0, 2, 0)), false, 3, (&e == direct ? 2.3f : 1.4f + (KR - tmin(l, KR)) * 0.9f / KR))) { if (tough(e.type)) ignite(e); continue; } n++;
            if (!g_attract) {
                bool meAir = !P.ground && P.airT > 0.15f;
                if (&e == direct && eAir) special(meAir ? "SKY TO SKY AIRSHOT" : "AIRSHOT", meAir ? 1600 : 1000, meAir ? 3 : 2, C_CYAN);   // a rocket into a flying man
                else if (&e == direct && meAir) special("AIR STRIKE", 650, 1, V(1.0f, 0.6f, 0.2f));                                         // a direct hit fired from the air
                else if (&e == direct) killScore("DIRECT HIT", 300, false, len(e.pos - P.pos), C_GOLD, eAir);
                else killScore("BLASTED", 160, false, len(e.pos - P.pos), V(1, 0.55f, 0.1f), eAir); } }
        else if (l < T_RPGFIRE * bang) { ignite(e); }
    }
    for (size_t i = 0; i < BALLS.size();) { if (len(BALLS[i].p - at) < 9) { snowPuff(BALLS[i].p, V(0, 0, 0), 10, 3); BALLS[i] = BALLS.back(); BALLS.pop_back(); } else i++; }
    { int k = (int)floorf(at.z / SMC); for (int kk = k - 1; kk <= k + 1; kk++) { Snowman m; if (snowmanAt(kk, m) && !g_deadSnowmen.count(m.id) && len(V(m.x, m.y + 1, m.z) - at) < 8) { g_deadSnowmen.insert(m.id); snowPuff(V(m.x, m.y + 1, m.z), V(0, 6, 0), 60, 6, 0.4f); if (!g_attract) event("SNOWMAN", 40, C_WHITE); } } }
    killFx(n, false);
    { std::vector<Tree> down; forTrees(at.x, at.z, T_RPGTREES, [&](const Tree& t) { if (len(V(t.x - at.x, 0, t.z - at.z)) < T_RPGTREES && at.y < t.y + t.h) down.push_back(t); });
      for (auto& t : down) fellTree(t, V(t.x - at.x, 0, t.z - at.z)); }
    n += (g_cracks - cr0) / 2;   // cracked armour: half a body each
    if (n >= 2 && !g_attract) { char b[40]; snprintf(b, sizeof b, "MULTI BLAST x%d", n); if (n >= 3) special(b, 350 * (n - 1) * (n - 1), n - 2, C_PINK); else event(b, 300, C_PINK, 1); g_hitstop = tmax(g_hitstop, 0.12f); g_au.jungle.sting = true; }
    else if (n == 1 && !g_attract) g_hitstop = tmax(g_hitstop, 0.07f);
    shotStreak(any);
    // the blast throws you too
    vec3 pd = P.pos + V(0, 0.8f, 0) - at; float pl = len(pd);
    float PR = tmax(0.5f, KR * 7 / 7.5f);
    if (pl < PR && !P.dead) {
        float k = 1 - pl / PR; vec3 push = norm(pd + V(0, 1.5f, 0)) * (T_RPGPUSH * k); P.vel = P.vel + push;
        if (P.ground && push.y > 2) { P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; P.airMaxY = P.pos.y; P.pos.y += 0.05f; }
        if (!P.ground && P.crashT <= 0) P.rocketJ = true;
        g_red = tmax(g_red, 0.3f * k); if (!g_god && !g_attract) { P.hp -= T_RPGSELF * k; P.hurtT = 0; if (P.hp <= 0 && !spared()) { P.hp = 0; P.dead = true; P.deadT = 0; P.crashT = 3; P.crashSpin = T_CRASHROLL * (PI / 180) * 4.5f; g_au.ui(S_OVER, 0.7f); popup("SELF-DESTRUCTED", C_RED, 2); } }
    }
}
static void updateRockets(float dt) {
    for (size_t i = 0; i < ROCKETS.size();) {
        Rocket& r = ROCKETS[i]; r.life -= dt; r.age += dt; r.v.y -= 1.2f * dt; vec3 old = r.p; r.p = r.p + r.v * dt;
        if (r.age > 0.12f) { if (rnd() < 0.9f * T_SMOKE) part(old + r.off * expf(-r.age * 7), r.v * 0.05f + rndSphere() * 0.6f, rnd(0.6f, 1.2f), rnd(0.1f, 0.18f), V(0.85f, 0.85f, 0.87f), 6); part(old + r.off * expf(-r.age * 7), r.v * 0.2f, 0.06f, 0.12f, V(1.7f, 1.0f, 0.4f), 5); }
        const bool rock = caveSolid(r.p); if (rock) r.p = old; bool boom = rock || r.life <= 0 || r.p.y < groundH(r.p.x, r.p.z); Enemy* direct = 0;
        if (!boom) forTrees(r.p.x, r.p.z, 2, [&](const Tree& t) { float dx = r.p.x - t.x, dz = r.p.z - t.z; if (dx * dx + dz * dz < (t.r + 0.15f) * (t.r + 0.15f) && r.p.y < t.y + t.h * 0.85f) boom = true; });
        if (!boom) for (auto& e : EN) { if (!e.alive) continue;
            if (isFoe(e.type) && ownBody(e.type)) { if (len(e.pos - r.p) > foeReach(e.type) + 8) continue; Sph s[MAXSPH]; const int n = rareShapes(e, s); const vec3 seg = r.p - old; const float sl = dot(seg, seg); for (int i = 0; i < n && !boom; i++) { const float t = sl > 1e-6f ? clampf(dot(s[i].p - old, seg) / sl, 0, 1) : 0; if (len(old + seg * t - s[i].p) < s[i].r + 0.6f) { boom = true; direct = &e; r.p = old + seg * t; } } if (boom) break; continue; }   // (their own shape: a wing, a leg, a canopy)
            float sc = enScale(e.type); vec3 c = e.pos + V(0, 1.0f * sc, 0);
            vec3 seg = r.p - old; float sl = dot(seg, seg); float t = sl > 1e-6f ? clampf(dot(c - old, seg) / sl, 0, 1) : 0; float md = len(old + seg * t - c); if (md < T_RPGFUSE * sc) { boom = true; if (md < 1.8f * sc || e.air) direct = &e; /* the fuse goes off ~2 m out, so "direct" is whoever set it off up close (or anyone flying) */ r.p = old + seg * t; break; } }   // proximity fuse
        if (boom) { vec3 at = r.p; if (at.y < groundH(at.x, at.z)) at.y = groundH(at.x, at.z) + 0.3f; ROCKETS[i] = ROCKETS.back(); ROCKETS.pop_back(); explode(at, direct); }
        else i++;
    }
}

#include "events.h"   // the mountain itself turning on you, and what's left of the machines
#include "hazards.h"  // bridges, lake ice and trains

// flamethrower: hold it down. Anyone in the stream catches; burning men set off their neighbours and then go up.
static void fireFlame(vec3 eye, vec3 dir, vec3 muzzle, float dt) {
    P.flameOn = true; P.heat += dt * T_FLHEAT; P.recoil = tmax(P.recoil, 0.12f); provoke(); airKick(dir, 6.0f * dt);
    if (P.heat >= 1) { P.heat = 1; P.overheat = true; popup("OVERHEAT", V(1, 0.5f, 0.2f)); g_au.ui(S_DRY, 0.6f, 0.5f); g_au.ui(S_PUFF, 0.4f, 0.6f); }
    P.flameSnd -= dt; if (P.flameSnd <= 0) { P.flameSnd = 0.1f; g_au.ui(S_FLAME, 0.42f, rnd(0.9f, 1.1f)); }
    for (int i = 0, m = fxN(3, T_FIREFX); i < m; i++) {
        float s = rnd(19, 27) * T_FLRANGE / 18; vec3 v = P.vel + norm(dir + rndSphere() * 0.07f) * s;
        part(muzzle + dir * rnd(0, 0.3f), v, rnd(0.45f, 0.7f), rnd(0.07f, 0.14f), V(1.8f, rnd(0.75f, 1.15f), 0.3f), 8);
    }
    if (rnd() < 0.15f * T_SMOKE) part(muzzle + dir * 7, P.vel + dir * 14 + V(0, 2, 0), rnd(0.6f, 1.0f), rnd(0.12f, 0.22f), V(0.55f, 0.53f, 0.52f), 6);
    float tT = T_FLRANGE; bool hT = rayTerrain(eye, dir, T_FLRANGE, tT); float reach = hT ? tT + 1.5f : T_FLRANGE;
    for (auto& e : EN) {
        if (!e.alive) continue; vec3 to = e.pos + V(0, 1, 0) - eye; float d = len(to); if (d > reach + 1) continue;
        if (dot(to * (1.0f / tmax(d, 0.01f)), dir) > (d < 4 ? 0.55f : T_FLCONE)) { bool was = e.burnT > 0; ignite(e); if (!was && !g_attract) { g_hitmark = tmax(g_hitmark, 0.12f); } }
    }
    for (size_t i = 0; i < BALLS.size();) { vec3 to = BALLS[i].p - eye; float d = len(to);
        if (d < reach && dot(to * (1.0f / tmax(d, 0.01f)), dir) > 0.9f) { part(BALLS[i].p, V(0, 2, 0), 0.8f, 0.4f, V(0.85f, 0.88f, 0.92f), 6); BALLS[i] = BALLS.back(); BALLS.pop_back(); if (!g_attract) event("MELTED", 40, V(1, 0.55f, 0.1f)); } else i++; }
    { int k = (int)floorf(eye.z / SMC); for (int kk = k - 1; kk <= k + 1; kk++) { Snowman m; if (!snowmanAt(kk, m) || g_deadSnowmen.count(m.id)) continue; vec3 to = V(m.x, m.y + 0.9f, m.z) - eye; float d = len(to);
        if (d < reach && dot(to * (1.0f / d), dir) > 0.9f) { g_deadSnowmen.insert(m.id); part(V(m.x, m.y + 1, m.z), V(0, 2, 0), 1.6f, 1.2f, V(0.85f, 0.88f, 0.92f), 6); snowPuff(V(m.x, m.y + 0.5f, m.z), V(0, 1, 0), 30, 2); if (!g_attract) event("SNOWMAN MELTED", 60, C_WHITE); } } }
}

// the chainsaw: hold it down. Anyone within reach in front of you comes apart; a man ahead within lunging range pulls
// you into him when you pull the trigger. Cut a flying man while you're flying for SKY CARVER.
static int g_sawChain = 0; static float g_sawChainT = 0, g_sawLungeT = 0;
static void sawLunge(vec3 dir) {
    if (g_sawLungeT > 0) return; g_sawLungeT = 0.6f;
    vec3 fh = flatv(dir); float fl = len(fh); if (fl < 0.1f) return; fh = fh * (1.0f / fl);
    Enemy* best = 0; float bd = T_AXELUNGER;
    for (auto& e : EN) { if (!e.alive) continue; vec3 to = flatv(e.pos - P.pos); float d = len(to); if (d < bd && d > 0.1f && dot(to * (1.0f / d), fh) > 0.75f) { bd = d; best = &e; } }
    if (best) provoke();
    if (best && bd > 3) { vec3 to = flatv(best->pos + best->vel * 0.15f - P.pos); P.vel = P.vel + norm(to) * (tmin(T_AXELUNGE, bd * 1.1f) * clampf((T_MAXSPD * 0.8f - len(P.vel)) / 12, 0, 1)); g_fovKick = tmin(T_FOVKICKMAX, g_fovKick + 5); g_au.ui(S_SWING, 0.6f, 0.8f); }
}
static void sawTick(vec3 eye, vec3 dir, vec3 camR, bool held, float dt) {
    g_sawLungeT -= dt; g_sawChainT -= dt; if (g_sawChainT <= 0) g_sawChain = 0;
    bool on = P.weapon == W_SAW && !P.dead && P.switchT <= 0;
    if (on && held && !ammoFree()) { if (P.res[W_SAW] <= 0) { P.res[W_SAW] = 0; held = false; } else P.res[W_SAW] -= dt; }   // revving burns fuel; dry, it just idles
    float want = on ? (held ? 1.0f : 0.18f) : 0.0f; P.sawRev += (want - P.sawRev) * tmin(1.0f, dt / tmax(T_AXET, 0.01f) * 2.5f);
    if (on) { P.sawSnd -= dt; if (P.sawSnd <= 0) { P.sawSnd = 0.075f; g_au.ui(S_SAW, 0.18f + 0.32f * P.sawRev, 0.75f + 0.95f * P.sawRev); } }
    if (!on || !held || P.sawRev < 0.55f) return;
    P.recoil = tmax(P.recoil, 0.08f); g_shake = tmax(g_shake, 0.06f);
    vec3 fh = flatv(dir); float fl = len(fh); if (fl < 0.1f) return; fh = fh * (1.0f / fl);
    int n = 0;
    for (auto& e : EN) {
        if (!e.alive) continue; float sc = enScale(e.type); vec3 chest = e.pos + V(0, 1.1f * sc, 0), headP = e.pos + V(0, 1.62f * sc, 0);
        vec3 to = chest - (P.pos + V(0, 1, 0)); float d = len(to); vec3 th = flatv(to); float tl = len(th);
        if (d > T_AXEREACH || (tl > 0.5f && dot(th * (1.0f / tl), fh) < 0.3f)) continue;
        bool head = dot(norm(headP - eye), dir) > dot(norm(chest - eye), dir) + 0.02f; bool eAir = e.air, meAir = !P.ground && P.airT > 0.15f;
        vec3 cut = norm(camR * (rnd() < 0.5f ? -1.0f : 1.0f) + fh * 0.5f + V(0, 0.5f, 0));
        if (tough(e.type)) { if (e.hitT > 0) continue; e.hitT = 0.11f; }  // grinding into a boss: a bite every tenth of a second
        bool died = killEnemy(e, cut, head, 5, 1.3f);
        sfxAt(S_SAWCUT, chest, 1.0f, 10, rnd(0.9f, 1.1f)); sfxAt(S_CHOP, chest, 0.6f, 10, rnd(0.9f, 1.1f));
        if (!died) { g_shake = tmax(g_shake, 0.4f); continue; }
        n++;
        for (int i = 0, m = fxN(40, T_BLOOD); i < m; i++) part(chest + rndSphere() * 0.2f, (eye - chest) * rnd(0.5f, 1.6f) + rndSphere() * 4 + V(0, 2, 0), rnd(0.4f, 1.0f), rnd(0.05f, 0.12f), bloodCol(), 0);   // into your face
        if (g_attract) continue;
        if (eAir && meAir) special(head ? "SKY DECAPITATION" : "SKY CARVER", head ? 1500 : 1200, 3, C_CYAN);
        else killScore(head ? "DECAPITATED" : "SAWN IN HALF", head ? 320 : 240, false, d, head ? C_GOLD : C_RED, eAir);
        g_sawChain++; g_sawChainT = 0.9f;
        if (g_sawChain == 2) special("DOUBLE CARVE", 600, 1, C_PINK); else if (g_sawChain == 3) special("MASSACRE", 1200, 2, C_PINK); else if (g_sawChain > 3) special("MASSACRE", 600 * g_sawChain, 2, C_PINK);
    }
    if (n > 0) { killFx(n, false); g_hitstop = tmax(g_hitstop, 0.08f + 0.03f * n); g_shake = tmax(g_shake, 0.7f); g_red = tmax(g_red, 0.15f); }
    else {   // no man in reach: rip through a trunk
        Tree best; float bd = 2.8f; bool got = false;
        forTrees(P.pos.x, P.pos.z, 3.5f, [&](const Tree& t) { vec3 to = V(t.x - P.pos.x, 0, t.z - P.pos.z); float d = len(to) - t.r; if (d < bd && d > -1 && dot(to, fh) > 0) { bd = d; best = t; got = true; } });
        if (got && !g_felled.count(best.id)) {
            vec3 at = V(best.x, P.pos.y + 1.0f, best.z) - fh * best.r; float& hp = g_treeDmg[best.id]; hp += T_AXETREE * dt;
            if (rnd() < 0.7f) woodChips(at, fh * -1.0f + camR * rnd(-1, 1), 2); g_shake = tmax(g_shake, 0.2f);
            if (rnd() < dt * 8) sfxAt(S_CHOP, at, 0.35f, 10, rnd(1.3f, 1.6f));
            if (hp >= 1) fellTree(best, fh);
        }
    }
    for (size_t i = 0; i < BALLS.size();) { vec3 to = BALLS[i].p - (P.pos + V(0, 1.2f, 0)); float d = len(to);
        if (d < 3.4f && dot(flatv(to), fh) > 0) { snowPuff(BALLS[i].p, fh * 8, 25, 4, 0.3f); g_au.ui(S_SNOWHIT, 0.6f, 1.4f); BALLS[i] = BALLS.back(); BALLS.pop_back(); if (!g_attract) event("SHREDDED SNOWBALL", 120, C_WHITE); } else i++; }
}
static void selectWeapon(int w) {
    if (w < 0 || w >= W_COUNT || w == P.weapon || P.dead) return;
    if (w == g_stolen) { if (POPS.empty() || strcmp(POPS[0].s, "THE THIEF HAS IT")) { popup("THE THIEF HAS IT", C_FOE, 1); g_au.ui(S_DRY, 0.4f); } return; }
    if (!weaponOpen(w)) { char b[48]; snprintf(b, sizeof b, "%s: LEVEL %d", WD[w].name, unlockLvl(U_GUN, w)); if (POPS.empty() || strcmp(POPS[0].s, b)) { popup(b, V(0.7f, 0.78f, 0.86f), 1); g_au.ui(S_DRY, 0.4f); } return; }
    P.lastWeapon = P.weapon; P.weapon = w; P.switchT = 0.22f; P.reloadT = 0; P.boltT = 0; P.swingT = 0; P.zoom = 0; P.bloom = 0;
    g_au.ui(S_SWITCH, 0.45f, 0.9f + w * 0.05f);
}
// called every sim step: fires whatever is in your hands
static void weaponStep(const Cam& c, bool& pendFire, bool held, float dt) {
    syncWeapons(); int w = P.weapon; bool scoped = P.zoom > 0.6f;
    vec3 muzzle = gunWorld(c, g_muz);    if (w == W_RIFLE && scoped) muzzle = c.eye - c.u * 0.05f + c.f * 0.5f;
    bool live = !P.dead && g_state != ST_OVER && P.switchT <= 0 && P.reloadT <= 0 && g_gunIce <= 0;   // (frozen solid: a frost wisp got to it)
    sawTick(c.eye, c.f, c.r, (held || pendFire) && live, dt);
    // the minigun's barrels spin up while the trigger is down and wind down after
    { bool spinUp = w == W_MINI && held && live && P.mag[W_MINI] > 0;
      if (spinUp) P.mgSpin = T_MGSPIN <= 0.001f ? 1.0f : tmin(1.0f, P.mgSpin + dt / T_MGSPIN); else P.mgSpin = tmax(0.0f, P.mgSpin - dt / 0.7f);
      P.mgBarrel += P.mgSpin * dt * 45; if (!held || w != W_MINI) P.mgBurstKills = 0;
      if (w == W_MINI && P.mgSpin > 0.03f) { P.mgSnd -= dt; if (P.mgSnd <= 0) { P.mgSnd = 0.085f; g_au.ui(S_SPIN, 0.12f + 0.16f * P.mgSpin, 0.45f + 0.75f * P.mgSpin); } } }
    if (!live) { if (P.reloadT > 0 || P.dead || g_gunIce > 0) pendFire = false; return; }
    bool autoW = w == W_MINI || w == W_FLAME;
    bool want = autoW ? (held || pendFire) : pendFire;
    // out of everything for this one: a dry click, a nudge, and the rifle comes back up
    if ((want || (w == W_SAW && pendFire)) && outOf(w) && P.mag[w] <= 0) {
        pendFire = false; g_au.ui(S_DRY, 0.5f); popup("EMPTY - KILLS REFILL IT", V(1, 0.5f, 0.3f), 1);
        int keep = P.lastWeapon; selectWeapon(W_RIFLE); P.lastWeapon = keep != w && keep != W_RIFLE ? keep : W_RIFLE; return; }   // Q doesn't bring the empty one straight back
    if (w == W_SAW) { if (pendFire) sawLunge(c.f); pendFire = false; return; }
    if (!want || P.boltT > 0) return;
    if (w == W_MINI && P.mag[w] > 0 && P.mgSpin < 1) { if (!held) pendFire = false; return; }   // still spinning up
    pendFire = false;
    if (w == W_FLAME) { if (!P.overheat) { fireFlame(c.eye, c.f, muzzle, dt); if (!ammoFree()) P.res[W_FLAME] = tmax(0.0f, P.res[W_FLAME] - dt); } return; }
    if (P.mag[w] <= 0) { g_au.ui(S_DRY, 0.5f); P.boltT = 0.25f; return; }
    if (w == W_RIFLE) fireRifle(c.eye, c.f, muzzle);
    else if (w == W_MINI) fireMini(c.eye, c.f, muzzle);
    else if (w == W_RPG) fireRPG(c.eye, c.f, c.eye + c.f * 1.23f + c.r * (0.048f * (1 - P.zoom)) - c.u * (0.042f - 0.027f * P.zoom), muzzle);
}

// ---------------------------------------------------------------- run lifecycle
// the three on offer: never one you've maxed, never the same one twice
static int g_perkOffer[3] = { -1, -1, -1 };
static int rollPerks() {
    int pool[PK_COUNT], n = 0; for (int i = 0; i < PK_COUNT; i++) if (g_perk[i] < PERKS[i].max && (i != PK_BANG || weaponOpen(W_RPG)) && (i != PK_POCKETS || anyGun())) pool[n++] = i;   // (nothing for guns you haven't got)

    for (int i = 0; i < 3; i++) { if (n == 0) { g_perkOffer[i] = -1; continue; } int j = (int)(rnd() * n) % n; g_perkOffer[i] = pool[j]; pool[j] = pool[--n]; }
    return g_perkOffer[0] >= 0 ? (g_perkOffer[2] >= 0 ? 3 : g_perkOffer[1] >= 0 ? 2 : 1) : 0;
}
static void takePerk(int k) {
    if (k < 0 || k >= PK_COUNT || g_perk[k] >= PERKS[k].max) return;
    g_perk[k]++; syncWeapons();
    if (k == PK_HP) P.hp = MAXHP;
    if (k == PK_POCKETS) for (int w = 1; w < W_COUNT; w++) { P.res[w] = resMax(w); if (WD[w].mag > 0) P.mag[w] = WD[w].mag; }
    char b[64]; snprintf(b, sizeof b, "%s%s", PERKS[k].name, g_perk[k] > 1 ? (g_perk[k] > 2 ? " III" : " II") : ""); popup(b, C_GOLD, 2);
    g_au.ui(S_SPECIAL, 0.6f, 1.25f); LOG("perk %s (%d)", PERKS[k].name, g_perk[k]);
}
static void resetRun(bool attract) {
    GM = attract ? Mods() : modsWorn(); g_runBosses = 0; g_windLeft = GM.second ? 1 : 0; memset(g_perk, 0, sizeof g_perk); g_perkPending = false; syncWeapons(); g_bullet = 0; g_bannerT = 9; g_sawChain = 0; resetEvents(); resetLava(); resetHazards(); resetRivals(); resetFoes(); resetLessons(); g_taps = 0; g_jumpAt = -9;
    g_atWar = false; g_warT = 999; g_war = 0; g_nextBossT = T_BOSSMIN * 60; g_bossN = 0; g_bossFree = 999; g_seenKinds = 0; g_zone = -1; memset(g_rep, 0, sizeof g_rep); g_repAt = 0; g_attract = attract; g_runTuned = !attract && tunesChanged(); g_newBest = false; goalsBegin(!attract && !g_runTuned);
    if (g_daily && !attract) dailyRoll();
    g_seed = attract ? 7 : g_daily ? (hash2(g_dailyDate, 31, 0x5eedu) | 1u) : (u32)(GetTickCount() * 2654435761u) | 1u;
    if (g_daily && !attract) g_rng = hash2(g_dailyDate, 37, 0xda11u) | 1u;   // same opening too: the same first skiers out of the same trees
    PA = PlayerAnim(); P = Player(); P.pos = V(pathX(0), groundH(pathX(0), 0), 0); P.heading = atan2f(pathX(20) - pathX(0), 20.0f); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 8; P.ground = true;
    P.lastZ = P.pos.z; P.lastX = P.pos.x; g_course = Course(); g_course.k = -1; g_trkN = g_trkAt = 0; g_terrDirty.clear(); g_gatesHit = g_gatesMiss = g_grinds = g_perfects = 0; g_grindM = 0; g_perfect = false; g_zoneT = 9;
    P.hp = MAXHP; for (int i = 0; i < W_COUNT; i++) { P.mag[i] = WD[i].mag; P.res[i] = resMax(i) * clampf(T_AMMOSTART * DF.ammo, 0, 1); } g_ammoFlash = 0; P.lastWeapon = W_RIFLE; for (int w = W_COUNT - 1; w > 0; w--) if (weaponOpen(w)) P.lastWeapon = w; P.startZ = P.pos.z; P.hurtT = 10;
    S = Score(); EN.clear(); ROCKETS.clear(); g_felled.clear(); g_treeDmg.clear(); BALLS.clear(); GIBS.clear(); PARTS.clear(); TRACERS.clear(); POPS.clear(); SPLATS.clear(); g_decalN = g_decalAt = 0; g_deadSnowmen.clear(); WAVES.clear(); g_brokenLogs.clear(); g_guardQ = 0; g_eliteTold = g_overTold = false; g_jumpAt = -9; g_stompAt = -99;
    g_spawnT = attract ? 1.5f : 2.5f; g_playT = 0; g_hitstop = 0; g_shake = 0; g_red = g_white = 0; g_slowmo = 1; g_runSpeedMax = 0;
    static const int STY[5] = { 3, 4, 5, 7, 8 }; g_au.jungle.wantStyle = STY[(g_seed >> 3) % 5]; g_au.jungle.wantSeed = g_seed ^ 0x5eed;
}
