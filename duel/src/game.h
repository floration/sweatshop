// The duel itself: Quake 3 style player movement, three two-mode weapons that share ammo and refire, projectiles,
// splash damage and knockback, items, gibs and sparks, and the practice bot.
#pragma once

// ---- network hooks (net.h) ----------------------------------------------------------------------------------------
enum { EV_PROJ = 1, EV_EXPLODE, EV_RAIL, EV_SHOT, EV_DMG, EV_DIED, EV_ITEM, EV_SND };
static bool netLive();
static void netEvent(int type, const void* d, int len);

// ---- definitions --------------------------------------------------------------------------------------------------
static const float GRAV = 800, MAXSPD = 320, GROUNDACCEL = 10, AIRACCEL = 1, FRICTION = 6, STOPSPD = 100, JUMPV = 270, STEPH = 18;
static const float TICK = 1.0f / 125.0f;
static const float DUCKSCALE = 0.25f;
// CPM (promode) physics
static const float CPM_ACCEL = 15, CPM_FRICTION = 8, CPM_AIRSTOPACCEL = 2.5f, CPM_STRAFEACCEL = 70, CPM_WISHSPEED = 30,
                   CPM_AIRCONTROL = 150, CPM_JUMPZ = 100;
static int gPhys = 0;  // 0 VQ3, 1 CPM
// the ability set (goochie): 0 QFUSION (jump on its own key, dash / walljump on another, Warfork's rules),
// 1 CUTEFUSION (dash, bunny jump and walljump all on the dash key; see cfAbilities)
static int gAbil = 0;

enum { AT_LASER, AT_RAIL, AT_ROCKET, AT_GRENADE, AT_PLASMA, AT_SHOTGUN, AT_BOLT, AT_PISTOL, AT_N };
static const char* AT_NAME[] = {"SHAFT", "RAIL", "ROCKET", "GRENADE", "PLASMA", "SHOTGUN", "RAIL BOLT", "PISTOL"};
// Five separate guns (goochie split the old pairs up), each with its own ammo and refire timer, and each with a
// STRONG fire (attack 1, mouse 1: what the gun always did) and a WEAK fire (attack 2):
//   LASER    both: the lightning beam (no second mode was asked for)
//   RAIL     strong: the hitscan rail          weak: a fast straight bolt (projectile)
//   ROCKET   strong: the rocket                weak: a grenade (the grenade launcher is gone as a gun)
//   PLASMA   strong: plasma that ricochets     weak: plain plasma
//   SHOTGUN  strong: tight fixed pattern       weak: the old wide spread, same pattern
//   PISTOL   both: hitscan, no tracer, a 7-round magazine with endless spare ammo. Emptying it starts a reload;
//            you can switch away while it reloads (it keeps reloading) but can't switch to it until it's done.
// Every number here can be tuned live in the F2 weapon panel (saved to the cfg), so these are variables.
enum { W_LASER, W_RAIL, W_ROCKET, W_PLASMA, W_SHOTGUN, W_PISTOL, NW };
struct WeapDef { const char* name; const char* a1; const char* a2; int maxAmmo, startAmmo, pickup; int cost[2]; float refire[2]; float col[3]; };
static WeapDef WD[NW] = {
  {"SHAFT", "SHAFT", "PULL", 200, 100, 60, {1, 1}, {0.05f, 0.05f}, {0.937f, 0.675f, 0.157f}},  // goochie's gun colours: laser #efac28
  {"RAIL", "RAIL", "BOLT", 25, 10, 10, {1, 1}, {1.5f, 0.5f}, {0.235f, 0.624f, 0.612f}},  // rail #3c9f9c
  {"ROCKET", "ROCKET", "GRENADE", 50, 20, 10, {1, 1}, {0.8f, 0.8f}, {0.937f, 0.227f, 0.047f}},  // rocket #ef3a0c
  {"PLASMA", "RICOCHET", "PLASMA", 200, 100, 60, {1, 1}, {0.1f, 0.1f}, {0.443f, 0.678f, 0.216f}},  // plasma #71ad37
  {"SHOTGUN", "SPREAD", "TIGHT", 25, 10, 10, {1, 1}, {0.9f, 1.25f}, {0.937f, 0.412f, 0.184f}},  // goochie: wide (fire) 0.9 s, tight (alt fire) 1.25 s, swapped; shotgun #ef692f
  {"PISTOL", "PISTOL", "PISTOL", 7, 7, 0, {1, 1}, {0.5f, 0.5f}, {0.937f, 0.718f, 0.459f}},  // pistol #efb775
};
// goochie: every gun has endless ammo (no ammo is spent, ammo boxes are gone); the pistol keeps its 7-round
// magazine and reload. The 100-damage hits were toned down to 80.
static bool infiniteAmmo(int w) { return w != W_PISTOL; }
static float LASER_RANGE = 768;
static float LASER_DMG = 7, RAIL_DMG = 80, PELLET_DMG = 5;
static float PISTOL_DMG = 25, PISTOL_MAG = 7, PISTOL_RELOAD = 1.5f;
static int pistolMag() { return std::max(1, (int)(PISTOL_MAG + 0.5f)); }
// the projectiles: speed, direct hit damage, splash damage, splash radius, lifetime (s)
enum { PJ_ROCKET, PJ_GRENADE, PJ_PLASMA, PJ_PLASMA_R, PJ_BOLT, NPJ };
struct ProjDef { float speed, direct, splash, radius, life; };
static ProjDef PD[NPJ] = {
  {1200, 80, 80, 120, 8},    // rocket (goochie: 1200 u/s)
  {1050, 80, 80, 150, 2.5f},  // grenade (life = fuse); goochie: flies further (was 700)
  {2000, 20, 15, 20, 8},     // plasma (weak)
  {2000, 20, 15, 20, 8},     // ricochet plasma (strong)
  {3000, 40, 0, 20, 3},      // rail bolt (weak rail)
};
// the shotgun's fixed pattern (goochie's drawing): the centre, a ring of 8 and a ring of 14, as fractions of the
// spread radius (x right, y up). Weak fire scales it to the old spread, strong fire to a much tighter one.
static const float SHOT_PAT[][2] = {
  {0, 0},
  {0, 0.540f}, {0.437f, 0.383f}, {0.548f, 0}, {0.437f, -0.385f}, {0, -0.525f}, {-0.433f, -0.385f}, {-0.548f, 0}, {-0.433f, 0.383f},
  {0, 1.0f}, {0.486f, 0.887f}, {0.865f, 0.593f}, {1.0f, 0.176f}, {1.0f, -0.242f}, {0.829f, -0.600f}, {0.486f, -0.869f},
  {0, -0.970f}, {-0.484f, -0.869f}, {-0.827f, -0.600f}, {-0.998f, -0.242f}, {-0.998f, 0.176f}, {-0.859f, 0.593f}, {-0.484f, 0.887f},
};
static const int PELLETS = (int)(sizeof SHOT_PAT / sizeof SHOT_PAT[0]);
static float PELLET_SPREAD = 0.085f, PELLET_SPREAD_TIGHT = 0.03f;
static float PLASMA_BOUNCES = 3;  // how many walls the strong plasma ricochets off

struct Cmd { float fwd, side; bool jump, a1, a2, crouch, special; };  // special: Warfork's dash / walljump button
enum { PK_NONE, PK_LOCAL, PK_BOT, PK_REMOTE };
struct Player {
  int kind;
  bool alive;
  V3 pos, vel, prevPos;
  float yaw, pitch;
  bool onGround, ducked;
  float knockT, jumpTime, viewH;
  // Warfork dash / walljump state (gs_pmove.c): cooldown timers in seconds and the pm_flags bits
  float dashT, wjT;
  float hurtT, regenAcc; bool regen;  // health regen: time since last hurt, fractional health, regenerating now
  V3 groundN;  // the floor's normal while on the ground (slopes)
  bool dashing, wjing, wjCount, specialHeld;
  // CUTEFUSION (one key): cfMode 0 dash / 1 bunny (what holding the key into a landing does), cfPrev the key last
  // frame. dashFlight: in the air from a dash (stairs then launch you up the flight like a ramp)
  int cfMode; bool cfPrev, cfLive, dashFlight;  // cfLive: the key has been used since you were last on the ground
  int health, armorItem, ammo[NW], weapon;  // armorItem: the gItems index of the armour held (-1 none)
  bool has[NW];  // goochie: you spawn with only the pistol; the map's weapon pickups give the rest
  float cd[NW], cdMax[NW], switchT, decayT, respawnT, flashT, kickT, stepSmooth, landDip;
  bool laserOn;
  V3 laserEnd;
  int frags, deaths;
  Cmd cmd;
  float col[3];
  double netT;
  V3 netPos, netVel;
  float bob, bobAmt;
  float dmgDealt, dmgTaken;
  int shots, hits;
};
static Player P[2];
static float gTime = 0;
static const int MATCH_SECONDS = 600;  // the HUD clock counts down from this, 1 per second
static double gNow = 0;  // real time in seconds

// hist: where the projectile has been (oldest first), for its trail ribbon
static const int PHIST = 28;
struct Proj { int kind; int owner; uint16_t id; V3 pos, prev, vel; float life; bool auth, on, rest; V3 hist[PHIST]; int nh; int bounces; };
static std::vector<Proj> gProj;
// a dead projectile's trail, left hanging to fade out
struct TrailRibbon { std::vector<V3> pts; int kind; float life, max; int owner = 0; };
static std::vector<TrailRibbon> gTrailRibbons;
static void projHist(Proj& pr) {
  if (pr.nh > 0 && len(pr.pos - pr.hist[pr.nh - 1]) < 10) return;
  if (pr.nh == PHIST) { memmove(pr.hist, pr.hist + 1, sizeof(V3) * (PHIST - 1)); pr.nh--; }
  pr.hist[pr.nh++] = pr.pos;
}
static uint16_t gProjId = 1;

enum { PT_SPARK, PT_SMOKE, PT_FLASH, PT_GIB, PT_DOT, PT_BLOOD, PT_BLOODS, PT_ESPARK, PT_PLUS };  // PLUS: regen  // BLOOD: hitscan stream, BLOODS: splash
// hist / nh / ht: blood drops remember where they were (newest first, every BLOOD_TRAIL_DT) for their trails
static const int BLOOD_TRAIL_N = 7;
static const float BLOOD_TRAIL_DT = 0.016f;
// PT_ESPARK: an explosion spark (goochie: with a trail): a spark that also remembers ESPARK_TRAIL_N past points
static const int ESPARK_TRAIL_N = 12;
static const float ESPARK_TRAIL_DT = 0.016f;
static const int PART_HIST_N = ESPARK_TRAIL_N > BLOOD_TRAIL_N ? ESPARK_TRAIL_N : BLOOD_TRAIL_N;
struct Part { int kind; V3 p, v, prev; float life, max, size; float c[3]; V3 hist[PART_HIST_N]; int nh; float ht; };
static std::vector<Part> gParts;
struct Trail { V3 a, b; float life, max, w; float c[3]; bool solid = false; };  // solid: opaque (the rail)
static std::vector<Trail> gTrails;
struct DLight { V3 p; float r; float c[3]; float t, dur; };
static DLight gLight = {{0, 0, 0}, 0, {0, 0, 0}, 0, 1};

enum { IT_HEALTH, IT_MEGA, IT_RA, IT_YA, IT_AMMO0, IT_AMMO1, IT_AMMO2, IT_HEALTH5, IT_GA, IT_SHARD, IT_N };
static bool itemIsAmmo(int t) { return t >= IT_AMMO0 && t <= IT_AMMO2; }
static bool itemIsHealth(int t) { return t == IT_HEALTH || t == IT_MEGA || t == IT_HEALTH5; }
// the three ammo boxes (the maps' old weapon pairs) each refill two, one and two of the five guns
static const int AMMO_GUNS[3][2] = {{W_LASER, W_RAIL}, {W_ROCKET, -1}, {W_PLASMA, W_SHOTGUN}};
static const int AMMO_COLW[3] = {W_RAIL, W_ROCKET, W_PLASMA};  // whose colour the box glows in
// ARMOR (goochie): no armour points any more. An armour is a powerup you hold until you die: green 30%, yellow 50%,
// red 70% of every hit is soaked. A held armour isn't on the map and doesn't respawn; on death it drops where you
// died, lies there for ARMOR_DROP_T (anyone can grab it), then goes back to its own spot. Picking up an armour no
// better than the one you hold only takes it off the map (it respawns as usual).
// holder: the player holding it (-1 none); dropT > 0: lying where its holder died; home: its spawn spot.
// gun: a weapon pickup that gives that one gun (W_ index); -1 = the type's AMMO_GUNS group (the fallback room)
struct Item { int type; V3 pos; bool up; float respawnT; V3 home; int holder; float dropT; int gun = -1; };
static const float ARMOR_DROP_T = 3.0f;
static int armorTier(int t) { return t == IT_GA ? 1 : t == IT_YA ? 2 : t == IT_RA ? 3 : 0; }
static float armorProt(int t) { return t == IT_GA ? 0.3f : t == IT_YA ? 0.5f : t == IT_RA ? 0.7f : 0.0f; }
static std::vector<Item> gItems;

// HUD feedback
static float gHitT = 0, gHurtT = 0, gMsgT = 0;
static int gHitAccum = 0;
static char gMsg[96] = "";
struct Feed { char s[96]; float t; };
static std::vector<Feed> gFeed;
static int gBotMode = 1;  // 0 off, 1 dummy, 2 fighter, 3 still (stands), 4 jumper (hops in place)
static const int BOT_MODES = 5;

static void centerMsg(const char* s) { snprintf(gMsg, sizeof gMsg, "%s", s); gMsgT = 2.0f; }
static void feed(const char* s) {
  Feed f; snprintf(f.s, sizeof f.s, "%s", s); f.t = 5.0f;
  gFeed.push_back(f);
  if (gFeed.size() > 5) gFeed.erase(gFeed.begin());
}
// OPTIONS > PLAYER NAME: yours (letters, digits, - _ and ., up to 15; saved as "name"), sent to the other side
// in every state packet; gPeerName is theirs (empty until one arrives). Shown on the scoreboard.
static char gName[16] = "PLAYER";
static char gPeerName[16] = "";
static const char* pname(int i) { return i == 0 ? "YOU" : P[1].kind == PK_BOT ? "BOT" : gPeerName[0] ? gPeerName : "ENEMY"; }

static const V3 PMAX_DUCK = {15 * PSCALE, 15 * PSCALE, 16 * PSCALE};
static const float VIEWH_DUCK = 12 * PSCALE;
static V3 pmaxs(const Player& p) { return p.ducked ? PMAX_DUCK : PMAX; }
static V3 eyePos(const Player& p) { return p.pos + V3{0, 0, p.ducked ? VIEWH_DUCK : VIEWH}; }
static bool playerBox(int i, V3& mn, V3& mx) {
  const Player& p = P[i];
  if (p.kind == PK_NONE || !p.alive) return false;
  mn = p.pos + PMIN; mx = p.pos + pmaxs(p);
  return true;
}
static bool playerCapsule(int i, V3& a, V3& b, float& r) {
  const Player& p = P[i];
  if (p.kind == PK_NONE || !p.alive) return false;
  float h = gHitH * (pmaxs(p).z - PMIN.z) / (PMAX.z - PMIN.z);  // crouching shrinks it like the box
  r = minf(gHitR, h * 0.5f);
  float z0 = p.pos.z + PMIN.z + gHitZ;
  a = {p.pos.x, p.pos.y, z0 + r};
  b = {p.pos.x, p.pos.y, z0 + h - r};
  return true;
}

// ---- effects ------------------------------------------------------------------------------------------------------
static void part(int kind, V3 p, V3 v, float life, float size, float r, float g, float b) {
  if (gParts.size() > 6000) return;
  Part x = {kind, p, v, p, life, life, size, {r, g, b}, {}, 0, 0};
  gParts.push_back(x);
}
// impact lights (explosions, rail / laser / plasma hits) are drawn at DL_IMPACT of their radius (goochie: much smaller)
static const float DL_IMPACT = 0.35f;
static void flashLight(V3 p, float r, float cr, float cg, float cb, float dur, bool impact = true) {
  if (impact) r *= DL_IMPACT;
  if (gLight.t > 0 && gLight.r > r * 1.2f) return;
  gLight = {p, r, {cr, cg, cb}, dur, dur};
}
// blood: billboards cut from goochie's ink stain sheet (model.h gBloodSpr, drawn by fx.frag). c[0] = shade,
// c[1] = which splat, c[2] = seed (rotation, spin, dissolve pattern). bigOdds: chance of a big splat over a droplet.
static int bloodPick(float bigOdds) {
  bool big = frand() < bigOdds;
  const std::vector<int>& L = (big && !gBloodBig.empty()) || gBloodSmall.empty() ? gBloodBig : gBloodSmall;
  if (L.empty()) return -1;
  int k = (int)(frand() * L.size());
  return L[k < (int)L.size() ? k : (int)L.size() - 1];
}
static void bloodPart(int kind, V3 p, V3 v, float life, float bigOdds, float sz) {
  int s = bloodPick(bigOdds);
  if (s < 0) return;
  // world half-height follows the blob's size on the sheet: droplets small, splats big
  float k = sqrtf(gBloodSpr[s].area) / 40.0f;
  float size = sz * (0.6f + (k > 2.2f ? 2.2f : k) * 1.4f) * (0.75f + frand() * 0.5f);
  part(kind, p, v, life, size, 0.95f + frand() * 0.25f, (float)s, frand());
}
// A hitscan hit throws a dense, tight stream on through the target along the shot (dir); it shrinks away.
static void bloodStream(V3 p, V3 dir, int count) {
  dir = norm(dir);
  V3 r = norm(cross(dir, fabsf(dir.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0})), u = cross(r, dir);
  for (int i = 0; i < count; i++) {
    float spread = 0.04f + frand() * 0.1f;
    V3 d = norm(dir + r * (frand2() * spread) + u * (frand2() * spread));
    bloodPart(PT_BLOOD, p + dir * (frand() * 6), d * (250 + frand() * 750), 0.3f + frand() * 0.3f, 0.25f, 1.6f);
  }
}
// a projectile hit (direct or splash) bursts a splash out of the body, mostly the way the blast pushed it, and
// the splats burn away in the same screen-space block dissolve as the gibs
static void bloodSplash(V3 p, V3 dir, int count) {
  dir = norm(dir);
  for (int i = 0; i < count; i++) {
    V3 d = norm(V3{frand2(), frand2(), frand2()} + dir * 0.7f + V3{0, 0, 0.35f});
    bloodPart(PT_BLOODS, p + d * (2 + frand() * 8), d * (90 + frand() * 380), 0.35f + frand() * 0.3f, 0.5f, 2.4f);
  }
}
// one splat as a camera-facing quad, rotated by rot, stretched by `stretch` along screen direction `along` (if set)
static void bloodQuad(V3 p, const Part& q, float half, float rot, V3 along, float stretch, float cellPx, float dis) {
  int s = (int)q.c[1];
  if (s < 0 || s >= (int)gBloodSpr.size()) return;
  const BloodSpr& b = gBloodSpr[s];
  V3 X, Y;
  if (stretch > 1.01f) { X = along * stretch; Y = norm(cross(gCamF, along)); }
  else { float c = cosf(rot), sn = sinf(rot); X = gCamR * c + gCamU * sn; Y = gCamU * c - gCamR * sn; }
  X = X * (half * b.aspect); Y = Y * half;
  float col[4] = {q.c[0], q.c[2], cellPx, -6.0f - dis * 0.999f};
  V3 n = -gCamF;
  pv(gFx, p - X - Y, n, col, b.u0, b.v1); pv(gFx, p + X - Y, n, col, b.u1, b.v1); pv(gFx, p + X + Y, n, col, b.u1, b.v0);
  pv(gFx, p - X - Y, n, col, b.u0, b.v1); pv(gFx, p + X + Y, n, col, b.u1, b.v0); pv(gFx, p - X + Y, n, col, b.u0, b.v0);
}
static void sparks(V3 p, V3 n, int count, float r, float g, float b, float speed) {
  for (int i = 0; i < count; i++) {
    V3 d = norm(n * 0.8f + V3{frand2(), frand2(), frand2()});
    part(PT_SPARK, p, d * (speed * (0.3f + frand())), 0.25f + frand() * 0.35f, 1.6f, r, g, b);
  }
}
static void explosionFx(V3 p, float scale, float r, float g, float b) {
  part(PT_FLASH, p, {0, 0, 0}, 0.35f, 70 * scale, r, g, b);
  part(PT_FLASH, p, {0, 0, 0}, 0.18f, 40 * scale, 1, 1, 0.9f);
  for (int i = 0; i < 26 * scale; i++) {
    V3 d = norm(V3{frand2(), frand2(), frand2() + 0.3f});
    part(PT_ESPARK, p, d * (250 + frand() * 450) * scale, 0.3f + frand() * 0.5f, 2.2f, r, g, b);
  }
  for (int i = 0; i < 8 * scale; i++) {
    V3 d = {frand2(), frand2(), frand2()};
    part(PT_SMOKE, p + d * 12, d * 40 + V3{0, 0, 30}, 0.9f + frand() * 0.6f, 18 * scale, 0.35f, 0.3f, 0.28f);
  }
  flashLight(p, 380 * scale, r * 1.8f, g * 1.8f, b * 1.8f, 0.4f);
}
// a death: just the sound now (goochie had the red blood cubes and blood sparks removed; the body itself gibs,
// model.h gibStart)
// on a kill (goochie): a big burst of blood splats out in every direction from the whole body, carried a little
// with the body's knockback; they burn away in the gib dissolve like the projectile splashes
static void gibFx(V3 p, V3 v) {
  sndGib(p);
  V3 carry = v * 0.35f;
  for (int i = 0; i < 260; i++) {
    V3 d = norm(V3{frand2(), frand2(), frand2()});
    V3 at = p + V3{frand2() * 10, frand2() * 10, -20 + frand() * 55} + d * (frand() * 6);
    float sp = 140 + frand() * 520;
    bloodPart(PT_BLOODS, at, d * sp + carry + V3{0, 0, 60}, 0.4f + frand() * 0.4f, 0.45f, 2.4f);
  }
}
static void railFx(V3 a, V3 b, const float* c) {
  Trail t = {a, b, 0.9f, 0.9f, 2.5f, {c[0], c[1], c[2]}, false};  // see-through glow (additive), no outlines
  gTrails.push_back(t);
  V3 d = b - a;
  float L = len(d);
  if (L < 1) return;
  V3 f = d * (1 / L);
  V3 r = norm(cross(f, fabsf(f.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0})), u = cross(r, f);
  int n = (int)(L / 10);
  if (n > 600) n = 600;
  for (int i = 0; i < n; i++) {
    float s = i * 10.0f, ang = s * 0.06f;
    V3 off = r * cosf(ang) + u * sinf(ang);
    part(PT_DOT, a + f * s + off * 2.5f, off * 8, 0.8f + frand() * 0.3f, 0.9f, c[0] * 0.6f + 0.4f, c[1] * 0.6f + 0.4f, c[2] * 0.6f + 0.4f);
  }
  sparks(b, -f, 10, c[0], c[1], c[2], 300);
  // the impact throws fast streaks the way the shot was going: off a wall they glance off it (the shot's direction
  // mirrored in the surface, in a cone around that), into a player they carry on through along the shot
  {
    Tr w = traceLine(b - f * 6, b + f * 6, -1, false);
    bool wall = w.frac < 1 && w.ent == -2;
    V3 dir = wall ? norm(f - w.n * (2 * dot(f, w.n))) : f;
    V3 dr = norm(cross(dir, fabsf(dir.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0})), du = cross(dr, dir);
    V3 at = wall ? w.end + w.n * 1.0f : b;
    for (int i = 0; i < 24; i++) {
      float sp = 0.35f;  // cone spread
      V3 d = norm(dir + dr * (frand2() * sp) + du * (frand2() * sp));
      if (wall && dot(d, w.n) < 0.05f) d = norm(d + w.n * 0.2f);  // never into the wall
      float hot = frand();
      part(PT_SPARK, at, d * (1400 + frand() * 1600), 0.12f + frand() * 0.2f, 1.4f + frand(),
           c[0] * (1 - hot * 0.5f) + hot * 0.5f, c[1] * (1 - hot * 0.5f) + hot * 0.5f, c[2] * (1 - hot * 0.5f) + hot * 0.5f);
    }
  }
  flashLight(b, 160, c[0], c[1], c[2], 0.25f);
}

// ---- movement (Quake 3 pmove, simplified to boxes) ----------------------------------------------------------------
static V3 clipVel(V3 v, V3 n, float ob) {
  float b = dot(v, n);
  b = b < 0 ? b * ob : b / ob;
  return v - n * b;
}
static V3 gSlideN;  // the last plane slideMove hit (Warfork's ramp check looks at it)
static float gStepRise = 0;  // how far stepSlideMove stepped up this frame (stairLaunch)
static int gStairSteps = 0, gStairLaunches = 0;  // (self-test counts: dash-flight step-ups measured / launched)
// Warfork PM_StepSlideMove "preserve speed when sliding up ramps": after a move that ran along a walkable
// slope (the last plane hit, or the ramp it was walking on), the horizontal speed it had going in is put back,
// keeping the new direction and the vertical speed. Not when it turned (hit a wall), so walls still cost speed.
static void wfKeepRampSpeed(Player& p, float hs0, V3 dir0) {
  if (hs0 < 1e-3f) return;
  V3 n = gSlideN;
  if (n.z < 0.7f || n.z >= 0.999f) return;
  float h1 = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
  if (h1 < 1e-3f || h1 >= hs0 || (p.vel.x * dir0.x + p.vel.y * dir0.y) / h1 < 0.98f) return;
  p.vel.x *= hs0 / h1; p.vel.y *= hs0 / h1;
}
static bool slideMove(int i, float dt) {
  Player& p = P[i];
  V3 planes[5]; int np = 0;
  float tl = dt;
  bool clipped = false;
  for (int bump = 0; bump < 4; bump++) {
    V3 end = p.pos + p.vel * tl;
    Tr t = trace(p.pos, end, PMIN, pmaxs(p), i, true);
    p.pos = t.end;
    if (t.ent == -1) break;
    clipped = true;
    gSlideN = t.n;
    tl -= tl * t.frac;
    if (np >= 5) { p.vel = {0, 0, 0}; return true; }
    // Quake 3: hitting a plane we already hit this move (a non-axial plane nudged us back) -> push out along it
    // a little instead of burning a bump on it
    bool same = false;
    for (int a = 0; a < np; a++)
      if (dot(t.n, planes[a]) > 0.99f) { p.vel = p.vel + t.n; same = true; break; }
    if (same) continue;
    planes[np++] = t.n;
    for (int a = 0; a < np; a++) {
      if (dot(p.vel, planes[a]) >= 0.1f) continue;
      V3 cv = clipVel(p.vel, planes[a], 1.001f);
      bool dead = false;
      for (int b = 0; b < np; b++) {
        if (b == a || dot(cv, planes[b]) >= 0.1f) continue;
        cv = clipVel(cv, planes[b], 1.001f);
        if (dot(cv, planes[a]) >= 0) continue;
        V3 dir = norm(cross(planes[a], planes[b]));
        cv = dir * dot(dir, p.vel);
        for (int c = 0; c < np; c++) {
          if (c == a || c == b) continue;
          if (dot(cv, planes[c]) < 0.1f) { dead = true; break; }
        }
        if (dead) break;
      }
      p.vel = dead ? V3{0, 0, 0} : cv;
      break;
    }
    if (len(p.vel) < 0.001f) break;
  }
  return clipped;
}
static void stepSlideMove(int i, float dt) {
  Player& p = P[i];
  V3 sp = p.pos, sv = p.vel;
  if (!slideMove(i, dt)) return;
  V3 mx = pmaxs(p);
  Tr down = trace(sp, sp - V3{0, 0, STEPH}, PMIN, mx, i, true);
  if (sv.z > 0 && (down.ent == -1 || down.n.z < 0.7f)) return;
  V3 dp = p.pos, dv = p.vel;
  Tr up = trace(sp, sp + V3{0, 0, STEPH}, PMIN, mx, i, true);
  float sh = up.end.z - sp.z;
  if (sh < 1) return;
  p.pos = up.end; p.vel = sv;
  slideMove(i, dt);
  Tr pd = trace(p.pos, p.pos - V3{0, 0, sh}, PMIN, mx, i, true);
  p.pos = pd.end;
  if (pd.ent != -1) p.vel = clipVel(p.vel, pd.n, 1.001f);
  float d1 = (dp.x - sp.x) * (dp.x - sp.x) + (dp.y - sp.y) * (dp.y - sp.y);
  float d2 = (p.pos.x - sp.x) * (p.pos.x - sp.x) + (p.pos.y - sp.y) * (p.pos.y - sp.y);
  if (d1 >= d2 - 0.01f) { p.pos = dp; p.vel = dv; return; }
  float rise = p.pos.z - sp.z;
  if (rise > 2) { p.stepSmooth -= rise; gStepRise = rise; }
}
// goochie: dashing on or into stairs slides you up the whole flight like a ramp. When a dash flight steps up a
// stair, the flight's slope is measured (the floor height 40 units on along the way you're going) and you get the
// up speed you'd have sliding up a ramp that steep at your horizontal speed. Above 180 ups the ground lets go
// (WF_RAMPZ), so there's no friction, and every next step tops the up speed back up, all the way to the top.
static void stairLaunch(int i) {
  Player& p = P[i];
  if (!p.dashFlight || gStepRise <= 2) return;
  float hs = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
  if (hs < 300) return;
  V3 d = {p.vel.x / hs, p.vel.y / hs, 0};
  V3 mx = pmaxs(p);
  const float AHEAD = 40;
  Tr up = trace(p.pos, p.pos + V3{0, 0, 40}, PMIN, mx, i, true);
  Tr fw = trace(up.end, up.end + d * AHEAD, PMIN, mx, i, true);
  float run = sqrtf((fw.end.x - up.end.x) * (fw.end.x - up.end.x) + (fw.end.y - up.end.y) * (fw.end.y - up.end.y));
  if (run < 8) return;
  Tr dn = trace(fw.end, fw.end - V3{0, 0, 120}, PMIN, mx, i, true);
  if (dn.ent == -1 || dn.n.z < 0.7f) return;
  float slope = (dn.end.z - p.pos.z) / run;
  gStairSteps++;
  if (slope <= 0.05f) return;  // the top of the flight: nothing more to climb
  float vz = hs * clampf(slope, 0, 1.2f);
  if (vz > p.vel.z) { p.vel.z = vz; p.onGround = false; gStairLaunches++; }
}
static const float WF_RAMPZ = 180;
static void groundCheck(int i) {
  Player& p = P[i];
  Tr t = trace(p.pos, p.pos - V3{0, 0, 0.25f}, PMIN, pmaxs(p), i, true);
  bool was = p.onGround;
  // Warfork ramp sliding (PM_CategorizePosition, "!!ZOID changed from 100 to 180 (ramp accel)"): going up faster
  // than 180 ups there's no ground at all, so hitting a ramp fast launches you up it with no friction
  if (p.vel.z > WF_RAMPZ) { t.ent = -1; t.n = {0, 0, 1}; }
  if (t.ent == -1 || t.n.z < 0.7f) p.onGround = false;
  else if (p.vel.z > 0 && dot(p.vel, t.n) > 10) p.onGround = false;
  else p.onGround = true;
  p.groundN = p.onGround ? t.n : V3{0, 0, 1};
  if (p.onGround && !was) {
    float vz = -p.vel.z;
    if (vz > 200) { p.landDip = minf(vz / 60.0f, 12.0f); sndLand(p.pos, minf(vz / 500.0f, 1.5f)); }
  }
}
static void accelerate(Player& p, V3 wishdir, float wishspeed, float accel, float dt) {
  float cur = dot(p.vel, wishdir), add = wishspeed - cur;
  if (add <= 0) return;
  float a = accel * dt * wishspeed;
  if (a > add) a = add;
  p.vel += wishdir * a;
}
// CPMA air control: steering with forward/back alone (no strafe key) turns velocity toward where you look
static void cpmAirControl(Player& p, V3 wishdir, float wishspeed, float dt) {
  if (p.cmd.fwd == 0 || p.cmd.side != 0 || wishspeed == 0) return;
  float zs = p.vel.z;
  p.vel.z = 0;
  float sp = len(p.vel);
  V3 v = norm(p.vel);
  float d = dot(v, wishdir);
  float k = 32 * CPM_AIRCONTROL * d * d * dt;
  if (d > 0) v = norm(v * sp + wishdir * k);
  p.vel = v * sp;
  p.vel.z = zs;
}
// ---- Warfork dash and walljump (ported from warfork-qfusion gameshared/gs_pmove.c, PM_CheckDash /
// PM_CheckWallJump / PlayerTouchWall). Warfork's 850 gravity is compensated in its up speeds (x 850/800); with
// duel's 800 the raw 174 / 330 give the same heights. Cooldowns are Warfork's defaults.
static const float WF_DASHSPEED = 450, WF_DASHUP = 174, WF_WJUP = 330, WF_WJBOUNCE = 0.3f,
                   WF_WJMINSPEED = (160 + 320) * 0.5f,  // (walk speed + run speed) / 2
                   WF_DASH_CD = 0.1f, WF_WJ_CD = 1.3f;  // goochie: dash cooldown 100 ms (Warfork's was 1 s)
// PlayerTouchWall: 12 flat box probes out to the box's edge (plus a little of the velocity); the nearest hit
// that's steep enough (|normal.z| < maxZn) wins
static bool wfTouchWall(int i, int nDir, float maxZn, V3& normal) {
  Player& p = P[i];
  V3 mn = PMIN, mx = pmaxs(p);
  mn.z = mx.z = 0;
  float best = 1;
  bool got = false;
  for (int k = 0; k < nDir; k++) {
    float a = 6.2831853f / nDir * k;
    V3 d = p.pos + V3{mx.x * cosf(a) + p.vel.x * 0.015f, mx.y * sinf(a) + p.vel.y * 0.015f, 0};
    Tr t = trace(p.pos, d, mn, mx, i, false);
    if (t.ent == -1 || t.frac <= 0) continue;
    if (t.frac < best && fabsf(t.n.z) < maxZn) { best = t.frac; normal = t.n; got = true; }
  }
  return got;
}
static void wfClearDash(Player& p) { p.dashing = false; p.dashT = 0; }
static void wfClearWallJump(Player& p) { p.wjing = false; p.wjCount = false; p.wjT = 0; }
// the dash itself (Warfork PM_CheckDash): along the move keys (forward when none), at least 450 ups, a hop up
static void wfDoDash(int i, V3 f, V3 r, float cd) {
  Player& p = P[i];
  p.dashing = true; p.dashFlight = true;
  p.onGround = false;
  float up = p.vel.z <= 0 ? WF_DASHUP : WF_DASHUP + p.vel.z;
  V3 dd = f * p.cmd.fwd + r * p.cmd.side;
  dd.z = 0;
  if (len(dd) < 0.01f) dd = f;  // standing still: a forward dash
  dd = norm(dd);
  float hs = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
  p.vel = dd * (hs <= WF_DASHSPEED ? WF_DASHSPEED : hs);
  p.vel.z = up;
  p.dashT = cd;
  sndJump(p.pos);
  if (i == 0 && netLive()) { uint8_t s = 0; netEvent(EV_SND, &s, 1); }
}
// the walljump itself (Warfork PM_CheckWallJump): off the wall's normal n at the speed you had (at least the
// walljump minimum), up at 330 or the faster upward speed you already had
static void wfDoWallJump(int i, V3 n) {
  Player& p = P[i];
  float oldUp = p.vel.z;
  p.vel.z = 0;
  float hs = len(p.vel);
  p.vel = hs > 0.001f ? p.vel * (1 / hs) : V3{0, 0, 0};
  p.vel = clipVel(p.vel, n, 1.0005f);
  p.vel += n * WF_WJBOUNCE;
  if (hs < WF_WJMINSPEED) hs = WF_WJMINSPEED;
  p.vel = norm(p.vel) * hs;
  p.vel.z = oldUp > WF_WJUP ? oldUp : WF_WJUP;  // keep a faster upward speed
  p.dashFlight = false;
  sndJump(p.pos);
  if (i == 0 && netLive()) { uint8_t s = 0; netEvent(EV_SND, &s, 1); }
}
static void wfCheckDash(int i, V3 f, V3 r) {
  Player& p = P[i];
  if (!p.cmd.special) p.specialHeld = false;
  if (p.dashT > 0 || p.knockT > 0) return;  // cooling down / no new dash during knockback
  // autodash (goochie): holding M2 dashes again whenever you're on the ground and the cooldown is up; no re-press
  if (p.cmd.special && p.onGround) {
    wfClearWallJump(p);
    p.specialHeld = true;
    wfDoDash(i, f, r, WF_DASH_CD);
  } else if (!p.onGround) p.dashing = false;
}
static void wfCheckWallJump(int i) {
  Player& p = P[i];
  if (!p.cmd.special) p.specialHeld = false;
  if (p.onGround) { p.wjing = false; p.wjCount = false; }
  if (p.wjing && p.vel.z < 0) p.wjing = false;
  if (p.wjT <= 0) p.wjCount = false;  // the count resets after the delay
  if (p.dashing && p.dashT > WF_DASH_CD - 0.1f) return;  // not in the first 100 ms of a dash
  if (!p.onGround && p.cmd.special && !p.wjCount && p.wjT <= 0) {
    // not from less than a step's height, unless jump is held or it's rising faster than dash speed
    float hs = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
    Tr t = trace(p.pos, p.pos - V3{0, 0, STEPH}, PMIN, pmaxs(p), i, true);
    if (p.cmd.jump || (hs > WF_DASHSPEED && p.vel.z > 8) || t.ent == -1 || t.n.z < 0.7f) {
      V3 n = {0, 0, 0};
      if (!wfTouchWall(i, 12, 0.3f, n)) return;
      if (!p.specialHeld && !p.wjing) {
        wfDoWallJump(i, n);
        wfClearDash(p);
        p.wjing = true; p.specialHeld = true; p.wjCount = true;
        p.wjT = WF_WJ_CD;
      }
    }
  } else p.wjing = false;
}
// ---- CUTEFUSION (goochie): dash, bunny jump and walljump all on the one dash key.
//  - A press on the ground always dashes. Holding the key, every next landing dashes again (autodash).
//  - Let go in the air and press again before you land: you switch to bunny mode, where holding the key jumps on
//    every landing (autojump). Let go and press again in the air to switch back to dashes. Letting go is the
//    mode alternator.
//  - A fresh press in the air by a wall walljumps instead (when the cooldown's up), and leaves the mode as it was:
//    dash -> walljump lands back into dashes, jump -> walljump back into bunny hops.
//  - Dash and walljump share one cooldown, CF_CD: as long as it can be with autodash still dashing on every
//    landing. A dash hop is in the air about 0.46 s on flat ground (174 ups up, 800 gravity, the 125 fps velocity
//    snap), so 0.40 s leaves a little leeway for dashing up onto something a bit higher.
static const float CF_CD = 0.40f;
static void cfAbilities(int i, V3 f, V3 r) {
  Player& p = P[i];
  bool held = p.cmd.special, fresh = held && !p.cfPrev;
  p.cfPrev = held;
  p.specialHeld = held;
  if (p.onGround) {
    if (!held) { p.cfLive = false; p.cfMode = 0; return; }
    if (fresh || !p.cfLive) p.cfMode = 0;  // a new press on the ground always starts with a dash
    p.cfLive = true;
    if (p.cfMode == 1) {
      // bunny mode: jump on every landing while held
      p.vel.z = JUMPV;
      if (gPhys == 1) { if (p.jumpTime > 0) p.vel.z += CPM_JUMPZ; p.jumpTime = 0.4f; }
      p.onGround = false;
      p.dashing = false; p.dashFlight = false;
      sndJump(p.pos);
      if (i == 0 && netLive()) { uint8_t s = 0; netEvent(EV_SND, &s, 1); }
      return;
    }
    if (p.dashT <= 0 && p.knockT <= 0) wfDoDash(i, f, r, CF_CD);
    return;
  }
  if (!fresh) return;
  if (!p.cfLive) { p.cfLive = true; p.cfMode = 0; return; }  // (walked off a ledge: the first press means dash)
  // a walljump? (as in Warfork: not from less than a step above the floor unless rising fast)
  if (p.dashT <= 0 && p.knockT <= 0) {
    float hs = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
    Tr t = trace(p.pos, p.pos - V3{0, 0, STEPH}, PMIN, pmaxs(p), i, true);
    V3 n = {0, 0, 0};
    if (((hs > WF_DASHSPEED && p.vel.z > 8) || t.ent == -1 || t.n.z < 0.7f) && wfTouchWall(i, 12, 0.3f, n)) {
      wfDoWallJump(i, n);
      p.dashing = false;
      p.dashT = CF_CD;  // (the shared cooldown)
      return;
    }
  }
  p.cfMode ^= 1;
}

// Quake 3's pmove for one 125 Hz frame: duck, ground trace, walk (friction, accelerate) or air (VQ3 or CPM
// acceleration), step-slide with gravity, ground trace, then the velocity snapped to whole units. Warfork's
// dash and walljump are checked right after the jump, in Warfork's order.
static void pmove(int i, float dt) {
  Player& p = P[i];
  bool cpm = gPhys == 1;
  // duck: crouching shrinks the box; standing back up needs room
  bool wantDuck = false;  // crouching disabled; was: p.cmd.crouch && !p.cmd.jump
  if (wantDuck) p.ducked = true;
  else if (p.ducked) {
    if (!boxInSolid(p.pos, PMIN, PMAX)) p.ducked = false;
  }
  p.cmd.crouch = false;  // crouching is disabled (the duck code above stays for if it's wanted back)
  float targetVH = p.ducked ? VIEWH_DUCK : VIEWH;
  if (p.viewH == 0) p.viewH = targetVH;
  p.viewH += (targetVH - p.viewH) * minf(1, dt * 14);
  groundCheck(i);
  if (p.jumpTime > 0) p.jumpTime -= dt;
  if (p.knockT > 0) p.knockT -= dt;
  p.dashT = maxf(0, p.dashT - dt);
  p.wjT = maxf(0, p.wjT - dt);
  // PM_CmdScale: the jump/crouch axis is part of the input vector, so holding jump in the air trims wishspeed
  float fm = p.cmd.fwd, sm = p.cmd.side, um = p.cmd.jump ? 1.0f : p.cmd.crouch ? -1.0f : 0.0f;
  float mxk = maxf(fabsf(fm), maxf(fabsf(sm), fabsf(um)));
  float tot = sqrtf(fm * fm + sm * sm + um * um);
  float scale = tot > 0 ? MAXSPD * mxk / tot : 0;
  V3 f = {cosf(p.yaw), sinf(p.yaw), 0}, r = angRight(p.yaw);
  V3 wish = f * fm + r * sm;
  float wl = len(wish);
  V3 wishdir = wl > 0.001f ? wish * (1 / wl) : V3{0, 0, 0};
  float wishspeed = wl * scale;
  if (p.onGround && p.cmd.jump) {
    p.vel.z = JUMPV;
    if (cpm) { if (p.jumpTime > 0) p.vel.z += CPM_JUMPZ; p.jumpTime = 0.4f; }
    p.onGround = false;
    wfClearDash(p); wfClearWallJump(p);
    sndJump(p.pos);
    if (i == 0 && netLive()) { uint8_t s = 0; netEvent(EV_SND, &s, 1); }
  }
  // Warfork: keep this order (jump, dash, walljump, then friction)
  gStepRise = 0;
  if (gAbil == 1) cfAbilities(i, f, r);
  else { wfCheckDash(i, f, r); wfCheckWallJump(i); }
  if (p.onGround) {
    float sp = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
    if (p.knockT <= 0) {
      if (sp < 1) { p.vel.x = p.vel.y = 0; }
      else {
        float fr = cpm ? CPM_FRICTION : FRICTION;
        float ctrl = sp < STOPSPD ? STOPSPD : sp, drop = ctrl * fr * dt, ns = maxf(0, sp - drop) / sp;
        p.vel.x *= ns; p.vel.y *= ns;
      }
    }
    if (p.ducked) wishspeed = minf(wishspeed, MAXSPD * DUCKSCALE);
    // PM_WalkMove: the move keys push along the floor's plane, and the velocity is laid onto that plane, so
    // slopes are run up and down instead of rammed (no more sticking where a slope meets a floor)
    V3 gn = p.groundN;
    V3 gf = clipVel(f, gn, 1.001f), gr = clipVel(r, gn, 1.001f);
    gf = len(gf) > 1e-4f ? norm(gf) : f; gr = len(gr) > 1e-4f ? norm(gr) : r;
    V3 gw = gf * fm + gr * sm;
    V3 gwd = len(gw) > 1e-3f ? norm(gw) : V3{0, 0, 0};
    accelerate(p, gwd, wishspeed, cpm ? CPM_ACCEL : GROUNDACCEL, dt);
    float sp2 = len(p.vel);
    p.vel = clipVel(p.vel, gn, 1.001f);
    if (len(p.vel) > 1e-3f) p.vel = norm(p.vel) * sp2;
    if (gn.z > 0.999f) p.vel.z = 0;
    gSlideN = {0, 0, 0};
    if (p.vel.x != 0 || p.vel.y != 0) stepSlideMove(i, dt);
    stairLaunch(i);
    // Warfork ramp sliding: in Warfork running into a ramp clips your horizontal speed against it, leaving an
    // upward speed of hspeed x sin x cos of the slope (= this in-plane velocity's up speed x cos), and then puts
    // the horizontal speed back ("preserve speed when sliding up ramps"). When that up speed tops 180 the ground
    // lets go (WF_RAMPZ in groundCheck) and you slide on up the ramp with no friction: so hit a ramp fast (dash,
    // strafe jumps) and it launches you up it. Below 180 you just keep running up it as before.
    if (gn.z <= 0.999f && p.vel.z > 0 && sp2 > 1) {
      float zwf = p.vel.z * gn.z;
      bool wall = len(gSlideN) > 0.5f && gSlideN.z < 0.7f;
      if (!wall && zwf > WF_RAMPZ) {
        float sp = len(p.vel), h1 = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
        if (h1 > 1e-3f) { p.vel.x *= sp / h1; p.vel.y *= sp / h1; }
        p.vel.z = zwf;
      }
    }
  } else {
    if (cpm) {
      float acc = AIRACCEL, ws = wishspeed;
      if (dot(p.vel, wishdir) < 0) acc = CPM_AIRSTOPACCEL;
      if (fm == 0 && sm != 0) { if (ws > CPM_WISHSPEED) ws = CPM_WISHSPEED; acc = CPM_STRAFEACCEL; }
      accelerate(p, wishdir, ws, acc, dt);
      cpmAirControl(p, wishdir, wishspeed, dt);
    } else accelerate(p, wishdir, wishspeed, AIRACCEL, dt);
    // gravity is averaged over the frame (PM_SlideMove's endVelocity)
    p.vel.z -= GRAV * dt * 0.5f;
    float hs0 = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
    V3 dir0 = hs0 > 1e-3f ? V3{p.vel.x / hs0, p.vel.y / hs0, 0} : V3{0, 0, 0};
    gSlideN = {0, 0, 0};
    stepSlideMove(i, dt);
    wfKeepRampSpeed(p, hs0, dir0);  // sliding up a ramp in the air keeps its horizontal speed too
    p.vel.z -= GRAV * dt * 0.5f;
    stairLaunch(i);
  }
  groundCheck(i);
  if (p.onGround && gStepRise <= 2) p.dashFlight = false;  // landed: the dash flight is over
  if (p.onGround && p.vel.z < 0 && p.groundN.z > 0.999f) p.vel.z = 0;  // on slopes it runs along the plane
  // touching ground clears the dash / walljump bits (the dash flag lives at least 50 ms)
  if (p.onGround) {
    if (p.dashT < WF_DASH_CD - 0.05f) p.dashing = false;
    if (p.wjT < WF_WJ_CD - 0.05f) wfClearWallJump(p);
  }
  // SnapVector: the 125 fps quirk, whole-unit velocity every frame (gravity 6.4 rounds to 6 = higher jumps)
  p.vel.x = roundf(p.vel.x); p.vel.y = roundf(p.vel.y); p.vel.z = roundf(p.vel.z);
  // jump pads
  V3 bmn = p.pos + PMIN, bmx = p.pos + pmaxs(p);
  for (auto& pad : gPads) {
    if (boxesTouch(bmn, bmx, pad.mn - V3{0, 0, 2}, pad.mx) && p.vel.z < pad.vel.z * 0.5f) {
      p.vel = pad.vel;
      p.onGround = false;
      sndPad(p.pos);
      if (i == 0 && netLive()) { uint8_t s = 1; netEvent(EV_SND, &s, 1); }
    }
  }
  // teleporters: out at the destination facing its way at 400 ups (Quake 3's TeleportPlayer)
  for (auto& tp : gTeles) {
    if (!boxesTouch(bmn, bmx, tp.mn, tp.mx)) continue;
    sndSpawn(p.pos);
    p.pos = p.prevPos = tp.dest + V3{0, 0, 1};
    p.yaw = tp.yaw;
    p.vel = angForward(tp.yaw, 0) * 400;
    p.onGround = false;
    p.stepSmooth = 0;
    p.knockT = 0.16f;
    sndSpawn(p.pos);
    for (int k = 0; k < 12; k++) part(PT_SPARK, p.pos + V3{frand2() * 16, frand2() * 16, -20}, {0, 0, 150 + frand() * 200}, 0.5f, 1.8f, p.col[0], p.col[1], p.col[2]);
    if (i == 0 && netLive()) { uint8_t s = 2; netEvent(EV_SND, &s, 1); }
    break;
  }
  float hs = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
  p.bobAmt += ((p.onGround ? minf(hs / 320.0f, 1.0f) : 0) - p.bobAmt) * minf(dt * 10, 1);
  p.bob += dt * hs * 0.035f;
}

// ---- damage -------------------------------------------------------------------------------------------------------
static void netSendDamage(int dmg, V3 dir, int at);
static void netSendDied(bool bySelf, int at);

// a dying player's armour falls to the floor under them and lies there ARMOR_DROP_T before going home
static void dropArmor(int i) {
  Player& p = P[i];
  int k = p.armorItem;
  p.armorItem = -1;
  if (k < 0 || k >= (int)gItems.size()) return;
  Item& it = gItems[k];
  if (it.holder != i) return;
  it.holder = -1;
  it.up = true;
  it.dropT = ARMOR_DROP_T;
  it.pos = traceLine(p.pos, p.pos - V3{0, 0, 4096}, -1, false).end;
}
static void killPlayer(int ti, int attacker, int at) {
  Player& t = P[ti];
  t.alive = false;
  dropArmor(ti);
  t.deaths++;
  t.respawnT = ti == 0 ? 1.6f : 2.0f;
  t.laserOn = false;
  // which way the killing blow went (skel.h's bone burst throws the bones that way): from the killer to the
  // victim, or for a suicide / world death the way the body was moving
  {
    V3 d = (attacker >= 0 && attacker != ti && attacker < 2) ? t.pos - P[attacker].pos : t.vel;
    d.z *= 0.3f;
    gDeathDir[ti] = len(d) > 1e-3f ? norm(d) : V3{0, 0, 0};
    gDeathAt[ti] = at;
    gDeathVel[ti] = t.vel;  // (applyDamage overwrites it with the velocity from before the killing hit's knockback)
  }
  gibFx(t.pos, t.vel);
  sndDeath(t.pos);
  char buf[96];
  if (attacker == ti || attacker < 0) {
    t.frags--;
    snprintf(buf, sizeof buf, "%s blew %s up", pname(ti), ti == 0 ? "yourself" : "itself");
  } else {
    P[attacker].frags++;
    snprintf(buf, sizeof buf, "%s mogged %s (%s)", pname(attacker), ti == 0 ? "you" : pname(ti), AT_NAME[at]);
  }
  feed(buf);
  if (ti == 0) centerMsg(attacker == 0 ? "YOU KILLED YOURSELF" : "YOU WERE MOGGED");
  else if (attacker == 0) { centerMsg("YOU MOGGED THEM"); sndFrag(); }
  if (ti == 0 && netLive()) netSendDied(attacker == 0, at);
}

// HEALTH REGEN (goochie; there are no health pickups): REGEN_DELAY s after the last hit, health climbs back to
// 100 at REGEN_RATE per second. Starting makes a loud chime heard across the map; while it runs the player's foot
// trails linger 5x longer. A hit stops it and restarts the delay. Online, the start / stop goes out as EV_SND 4 / 5.
static const float REGEN_DELAY = 5, REGEN_RATE = 5, REGEN_MAX = 100;  // goochie: 1 health every 200 ms
static void regenSet(int i, bool on) {
  Player& p = P[i];
  if (p.regen == on) return;
  p.regen = on;
  p.regenAcc = 0;
  if (on) sndRegen(p.pos);
  if (i == 0 && netLive()) { uint8_t s = on ? 4 : 5; netEvent(EV_SND, &s, 1); }
}
static void regenTick(int i, float dt) {
  Player& p = P[i];
  if (p.kind == PK_REMOTE) return;  // its own machine runs it (and tells us via EV_SND)
  p.hurtT += dt;
  if (!p.alive || p.health >= REGEN_MAX) { if (p.regen) regenSet(i, false); return; }
  if (p.hurtT < REGEN_DELAY) return;
  if (!p.regen) regenSet(i, true);
  p.regenAcc += REGEN_RATE * dt;
  while (p.regenAcc >= 1 && p.health < REGEN_MAX) { p.health++; p.regenAcc -= 1; }
  if (p.health >= REGEN_MAX) regenSet(i, false);
}
// a player this machine simulates takes damage (Quake 3 rules: knockback from the full hit, half damage to yourself,
// armour soaks two thirds)
// laser hits: the body flickers to its x-ray skeleton until this time (skel.h skelZapDraw)
static float gZapUntil[2] = {-1, -1};
static const float ZAP_HOLD = 0.3f;
// F3 INVERTED BODY (cfg "zap_inv"): on skeleton frames the body stays, colour-inverted and see-through
static bool gZapInvert = true;
// F3 BOT IMMORTAL (cfg "bot_immortal"): the practice bot takes hits but never loses health or armour
static bool gBotImmortal = false;
static bool skelZapDraw(float t, int pi);
static void zapOutline(size_t from, size_t to, float t, int pi);
static void boneBurstStart(int pi, V3 vel0);
static void applyDamage(int ti, int attacker, int dmg, V3 dir, int at) {
  Player& t = P[ti];
  if (!t.alive || dmg <= 0) return;
  if (at == AT_LASER) gZapUntil[ti] = gTime + ZAP_HOLD;
  // dir is either a unit direction (Quake 3 knockback from the damage) or, when longer than 1.5, the push velocity
  // itself (explosions: cocainediesel's knockback, explKnock)
  V3 kv = len(dir) > 1.5f ? dir : dir * (minf((float)dmg, 200.0f) * 5.0f);
  float sp = len(kv);
  V3 preVel = t.vel;  // (the velocity before this hit's knockback: a shaft kill's bones keep exactly this)
  t.vel += kv;
  if (sp > 0) t.knockT = clampf(sp * 0.4f, 50, 200) / 1000.0f;  // PMF_TIME_KNOCKBACK: no ground friction
  if (kv.z > 10) t.onGround = false;
  // F3 BOT IMMORTAL: the bot still gets pushed, flinches and shows the hit (numbers, shaft zap) but loses nothing
  if (t.kind == PK_BOT && gBotImmortal) { t.dmgTaken += dmg; sndPain(t.pos); return; }
  // goochie: self damage is 100% on everything (it was Quake 3's half)
  if (dmg < 1) dmg = 1;
  // a held armour soaks its percentage of the hit
  int tier = t.armorItem >= 0 && t.armorItem < (int)gItems.size() ? gItems[t.armorItem].type : -1;
  int save = (int)floorf(dmg * armorProt(tier) + 0.5f);
  dmg -= save;
  t.health -= dmg;
  t.dmgTaken += dmg + save;
  t.hurtT = 0;  // any hit restarts the regen delay and stops a regen in progress
  if (t.regen) regenSet(ti, false);
  if (ti == 0) gHurtT = minf(1.0f, gHurtT + 0.25f + dmg / 100.0f);
  sndPain(t.pos);
  if (t.health <= 0) { killPlayer(ti, attacker, at); gDeathVel[ti] = preVel; }
}
// damage numbers (goochie): every hit you land pops a number off the target that flies out in an arch, to a
// random side, and fades. Hits within DMGNUM_MERGE of the last number join it (so the laser's 20 ticks a second
// read as a few running totals, not a stream).
// goochie: only shotgun hits merge (the pellets of one blast read as one number); every other hit, the shaft's
// ticks included, pops its own number
struct DmgNum { V3 p; int v; float t, vx; bool sg; };
static std::vector<DmgNum> gDmgNums;
static const float DMGNUM_LIFE = 0.9f, DMGNUM_MERGE = 0.12f;
static void dmgNumAdd(int ti, int dmg, int at = -1) {
  bool sg = at == AT_SHOTGUN;
  if (sg && !gDmgNums.empty() && gDmgNums.back().sg && gDmgNums.back().t < DMGNUM_MERGE) { gDmgNums.back().v += dmg; return; }
  float s = frand() < 0.5f ? -1.0f : 1.0f;
  gDmgNums.push_back({P[ti].pos + V3{0, 0, 56}, dmg, 0, s * (0.5f + frand() * 0.5f), sg});
  if (gDmgNums.size() > 32) gDmgNums.erase(gDmgNums.begin());
}
static void damage(int ti, int attacker, int dmg, V3 dir, int at) {
  Player& t = P[ti];
  if (!t.alive || dmg <= 0) return;
  if (at == AT_LASER) gZapUntil[ti] = gTime + ZAP_HOLD;  // (also for a remote target: shown here at once)
  if (attacker != ti) {
    P[attacker].dmgDealt += dmg;
    if (attacker == 0) { gHitAccum += dmg; gHitT = 0.18f; dmgNumAdd(ti, dmg, at); }
  }
  if (t.kind == PK_REMOTE) netSendDamage(dmg, dir, at);
  else applyDamage(ti, attacker, dmg, dir, at);
}
static bool canSee(V3 a, V3 b) { return traceLine(a, b, -1, false).ent == -1; }
// EXPLOSION KNOCKBACK, after cocainediesel (g_combat.cpp G_SplashFrac / G_RadiusDamage / G_KnockBackPush): the push
// is its own number, not the damage. frac = sin(80 deg * closeness) (a soft curve: strong over most of the radius),
// knockback = lerp(min, max, frac), speed = 1000 * knockback / mass (200), along the blast-to-body-centre direction
// with its up part scaled by VERTICAL SCALE (1.25 there). goochie wanted more bounce and more up, so the knockback is
// bigger than Quake 3's (that was the splash damage x 5) and EXTRA LIFT adds an upward kick on top. Armour doesn't
// reduce it. All four numbers are in the F2 panel.
// goochie: 170 / 70 / 0.35 lift was too much; toned down, and split per weapon ([0] rocket, [1] grenade) in F2
static float EXPL_KB_MAX[2] = {110, 110}, EXPL_KB_MIN[2] = {40, 40}, KB_VSCALE = 1.25f, KB_LIFT = 0.15f;
static float splashFrac(float dist, float rad) {
  if (dist >= rad) return 0;
  return clampf(sinf((rad - dist) / rad * 80.0f * 3.14159265f / 180.0f), 0, 1);
}
static V3 explKnock(V3 ctr, V3 o, float frac, int g) {
  V3 d = ctr - o;
  d = len(d) > 0.01f ? norm(d) : V3{0, 0, 1};
  d.z = d.z * KB_VSCALE + KB_LIFT;
  g = g ? 1 : 0;
  float kb = EXPL_KB_MIN[g] + (EXPL_KB_MAX[g] - EXPL_KB_MIN[g]) * frac;
  float push = 1000.0f * kb / 200.0f;
  if (push < 2.5f) return V3{0, 0, 0};
  return d * push;
}
static V3 playerCentre(int i) {
  V3 ca, cb; float cr;
  if (!playerCapsule(i, ca, cb, cr)) return P[i].pos;
  return (ca + cb) * 0.5f;
}
static void radiusDamage(V3 o, int attacker, float dmg, float rad, int ignore, int at, int expl = -1) {  // expl: -1 Quake 3 push, 0 rocket, 1 grenade
  for (int i = 0; i < 2; i++) {
    if (i == ignore) continue;
    // distance from the blast to the hit capsule's surface
    V3 ca, cb; float cr;
    if (!playerCapsule(i, ca, cb, cr)) continue;
    float kz = clampf(o.z, ca.z, cb.z);
    float dist = maxf(0, len(o - V3{ca.x, ca.y, kz}) - cr);
    if (dist >= rad) continue;
    V3 ctr = (ca + cb) * 0.5f;
    if (!canSee(o, ctr) && !canSee(o, P[i].pos + V3{0, 0, 28})) continue;
    int pts = (int)(dmg * (1 - dist / rad));
    if (pts <= 0) continue;
    V3 dir = ctr - o;
    dir.z += 24;
    if (expl >= 0) {
      V3 kv = explKnock(ctr, o, splashFrac(dist, rad), expl);
      damage(i, attacker, pts, len(kv) > 1.5f ? kv : norm(dir), at);
    } else damage(i, attacker, pts, norm(dir), at);
    bloodSplash(ctr, dir, 25 + pts / 2);
  }
}

// ---- weapons ------------------------------------------------------------------------------------------------------
// PJ_PLASMA_R: the strong plasma, which bounces off walls (PLASMA_BOUNCES times); PJ_BOLT: the weak rail's straight bolt
static bool isPlasma(int k) { return k == PJ_PLASMA || k == PJ_PLASMA_R; }
static void spawnProj(int owner, int kind, V3 pos, V3 vel, uint16_t id, bool auth) {
  Proj pr = {kind, owner, id, pos, pos, vel, PD[kind % NPJ].life, auth, true, false};
  pr.nh = 0; pr.bounces = 0;
  gProj.push_back(pr);
}
// first person (set by the renderer each frame): the view's tan(half fov) on x and y, so a first-person shot can
// start from a fixed spot on screen
static bool gFpView = false;
static float gFpTx = 1, gFpTy = 1;
// where the local player's hitscan beams start in first person: low on screen, between the weapon list and the
// ammo counter on the right (screen fractions from the left / from the top), 16 units in front of the eye
static const float FP_SHOT_SX = 0.81f, FP_SHOT_SY = 0.93f;
static V3 fpShotOrigin(V3 eye, V3 f, V3 r, V3 u, float tx, float ty) {
  const float D = 16;
  float nx = FP_SHOT_SX * 2 - 1, ny = 1 - FP_SHOT_SY * 2;
  return eye + f * D + r * (nx * D * tx) + u * (ny * D * ty);
}
static V3 fpShotOrigin(V3 eye, V3 f, V3 r, V3 u) { return fpShotOrigin(eye, f, r, u, gFpTx, gFpTy); }
// where a player's shots visibly come from (the gun, a little right of and below the eye)
static V3 muzzleOf(const Player& p) {
  V3 f = angForward(p.yaw, p.pitch), r = angRight(p.yaw), u = cross(r, f);
  if (gFpView && &p == &P[0]) return fpShotOrigin(eyePos(p), f, r, u);
  return eyePos(p) + f * 18 + r * 6 - u * 7;
}
struct EvProj { uint8_t kind; uint16_t id; float pos[3], vel[3]; };
struct EvExplode { uint16_t id; float pos[3]; };
struct EvRail { float a[3], b[3]; };
struct EvShot { float o[3], d[3]; uint32_t seed; };

// strong: the tight pattern; weak: the wide one (the same fixed pattern, scaled). Over the network the mode travels in
// EvShot's seed field (1 strong, 0 weak).
static void shotgunPellets(int owner, V3 eye, V3 f, uint32_t strong, bool auth) {
  V3 r = norm(cross(f, V3{0, 0, 1}));
  if (len(r) < 0.5f) r = {0, -1, 0};
  V3 u = cross(r, f);
  float spread = strong ? PELLET_SPREAD_TIGHT : PELLET_SPREAD;
  int total = 0, target = -1;
  V3 mz = muzzleOf(P[owner]);
  const float* tc = P[owner].col;  // every weapon effect is in the shooter's team colour
  for (int k = 0; k < PELLETS; k++) {
    float a = SHOT_PAT[k][0] * spread, b = SHOT_PAT[k][1] * spread;
    V3 d = norm(f + r * a + u * b);
    Tr t = traceLine(eye, eye + d * 8192, owner, true);
    Trail tr = {mz, t.end, 0.12f, 0.12f, 0.6f, {tc[0], tc[1], tc[2]}};
    gTrails.push_back(tr);
    if (t.ent >= 0) { total += (int)PELLET_DMG; target = t.ent; bloodStream(t.end, d, 7); }
    sparks(t.end, t.ent >= 0 ? -d : t.n, 3, tc[0], tc[1], tc[2], t.ent >= 0 ? 150 : 200);
  }
  if (auth && target >= 0) { damage(target, owner, total, f, AT_SHOTGUN); P[owner].hits++; }
}

static void fireWeapon(int i, int w, int a) {
  Player& p = P[i];
  V3 eye = eyePos(p), f = angForward(p.yaw, p.pitch);
  bool net = i == 0 && netLive();
  p.flashT = 0.06f;
  if (w != W_LASER) p.shots++;
  if (w == W_LASER) {
    Tr t = traceLine(eye, eye + f * LASER_RANGE, i, true);
    p.laserEnd = t.end;
    // weak fire (goochie): the same beam, but its knockback pulls the target toward you instead of pushing
    if (t.ent >= 0) { damage(t.ent, i, (int)LASER_DMG, a == 1 ? -f : f, AT_LASER); bloodStream(t.end, f, 8); sparks(t.end, -f, 2, p.col[0], p.col[1], p.col[2], 120); p.hits++; p.shots++; }
    else { p.shots++; if (t.ent == -2) sparks(t.end, t.n, 2, p.col[0], p.col[1], p.col[2], 160); }
    flashLight(t.end, 120, p.col[0], p.col[1], p.col[2], 0.06f);
    return;
  }
  p.kickT = 1;
  if (w == W_RAIL && a == 0) {
    Tr t = traceLine(eye, eye + f * 8192, i, true);
    V3 mz = muzzleOf(p);
    railFx(mz, t.end, p.col);
    sndRail(eye);
    if (t.ent >= 0) { damage(t.ent, i, (int)RAIL_DMG, f, AT_RAIL); p.hits++; bloodStream(t.end, f, 70); }
    if (net) { EvRail e; memcpy(e.a, &mz, 12); memcpy(e.b, &t.end, 12); netEvent(EV_RAIL, &e, sizeof e); }
    return;
  }
  if (w == W_PISTOL) {
    // hitscan with no tracer: only the muzzle flash, and sparks / blood where it lands
    Tr t = traceLine(eye, eye + f * 8192, i, true);
    sndPistol(eye);
    flashLight(muzzleOf(p), 140, p.col[0], p.col[1], p.col[2], 0.05f, false);
    if (t.ent >= 0) { damage(t.ent, i, (int)PISTOL_DMG, f, AT_PISTOL); p.hits++; bloodStream(t.end, f, 30); }
    else if (t.ent == -2) sparks(t.end, t.n, 5, p.col[0], p.col[1], p.col[2], 220);
    if (net) { uint8_t s = 3; netEvent(EV_SND, &s, 1); }
    return;
  }
  if (w == W_SHOTGUN) {
    uint32_t seed = a == 1 ? 1 : 0;  // (the mode, see shotgunPellets: goochie swapped them, fire = wide, alt = tight)
    shotgunPellets(i, eye, f, seed, true);
    sndShotgun(eye);
    flashLight(muzzleOf(p), 200, p.col[0], p.col[1], p.col[2], 0.08f, false);  // muzzle flash: not an impact, full size
    if (net) { EvShot e; memcpy(e.o, &eye, 12); memcpy(e.d, &f, 12); e.seed = seed; netEvent(EV_SHOT, &e, sizeof e); }
    return;
  }
  int kind = w == W_ROCKET ? (a == 0 ? PJ_ROCKET : PJ_GRENADE) : w == W_PLASMA ? (a == 0 ? PJ_PLASMA_R : PJ_PLASMA) : PJ_BOLT;
  V3 dir = f;
  float speed = PD[kind].speed;
  if (kind == PJ_GRENADE) { dir.z += 0.2f; dir = norm(dir); }
  // start a little ahead of the eye, but never inside a wall
  Tr t = traceLine(eye, eye + f * 10, -1, false);
  V3 start = t.end;
  uint16_t id = gProjId++;
  spawnProj(i, kind, start, dir * speed, id, true);
  if (kind == PJ_ROCKET) sndRocket(eye); else if (kind == PJ_GRENADE) sndGrenade(eye); else if (kind == PJ_BOLT) sndRail(eye); else sndPlasma(eye);
  if (net) {
    EvProj e; e.kind = (uint8_t)kind; e.id = id; memcpy(e.pos, &start, 12); V3 v = dir * speed; memcpy(e.vel, &v, 12);
    netEvent(EV_PROJ, &e, sizeof e);
  }
}

static bool pistolReloading(const Player& p) { return p.ammo[W_PISTOL] <= 0; }
static void setWeapon(int i, int w) {
  Player& p = P[i];
  if (w < 0 || w >= NW || w == p.weapon) return;
  if (!p.has[w]) return;  // not picked up yet
  if (w == W_PISTOL && pistolReloading(p)) { if (i == 0) sndDry(); return; }  // not while it reloads
  p.weapon = w;
  p.switchT = 0.15f;
  if (i == 0) sndSwitch();
}

// both attacks of a weapon spend the same ammo and wait on the same refire timer
static void weaponTick(int i, float dt) {
  Player& p = P[i];
  for (int w = 0; w < NW; w++) if (p.cd[w] > 0) p.cd[w] -= dt;
  // the pistol reloads (its refire timer runs as the reload) whichever gun is in hand; done = a full magazine
  if (p.ammo[W_PISTOL] <= 0 && p.cd[W_PISTOL] <= 0) p.ammo[W_PISTOL] = pistolMag();
  if (p.switchT > 0) p.switchT -= dt;
  if (p.flashT > 0) p.flashT -= dt;
  p.kickT = maxf(0, p.kickT - dt * 4);
  p.laserOn = false;
  if (!p.alive) return;
  int w = p.weapon;
  int a = p.cmd.a1 ? 0 : p.cmd.a2 ? 1 : -1;
  if (a < 0) return;
  const WeapDef& d = WD[w];
  if (!infiniteAmmo(w) && p.ammo[w] < d.cost[a]) {
    if (i == 0 && p.cd[w] <= 0) { sndDry(); p.cd[w] = 0.4f; }
    return;
  }
  if (w == W_LASER) p.laserOn = true;
  if (p.switchT > 0 || p.cd[w] > 0) return;
  if (!infiniteAmmo(w)) p.ammo[w] -= d.cost[a];
  p.cd[w] = maxf(p.cd[w], 0.0f) + d.refire[a];
  if (w == W_PISTOL && p.ammo[w] <= 0) p.cd[w] = PISTOL_RELOAD;  // the last round: reload
  p.cdMax[w] = p.cd[w];
  fireWeapon(i, w, a);
}

// ---- projectiles --------------------------------------------------------------------------------------------------
// a plasma ball going off against a surface (out = the side it came from / the wall's normal): the flash, the
// sparks, the light and the sound; the bouncing plasma does this at every ricochet too (goochie)
static void plasmaHitFx(V3 p, V3 out, const float* tc) {
  part(PT_FLASH, p, {0, 0, 0}, 0.2f, 22, tc[0], tc[1], tc[2]);
  sparks(p, out, 6, tc[0], tc[1], tc[2], 200);
  flashLight(p, 110, tc[0], tc[1], tc[2], 0.12f);
  sndPlasmaHit(p);
}
static void explodeProj(Proj& pr, int direct) {
  pr.on = false;
  bool bolt = pr.kind == PJ_BOLT;
  int at = pr.kind == PJ_ROCKET ? AT_ROCKET : pr.kind == PJ_GRENADE ? AT_GRENADE : bolt ? AT_BOLT : AT_PLASMA;
  if (pr.auth) {
    const ProjDef& pd = PD[pr.kind % NPJ];
    float dd = pd.direct, sd = pd.splash, rad = pd.radius;
    int expl = pr.kind == PJ_ROCKET ? 0 : pr.kind == PJ_GRENADE ? 1 : -1;
    if (direct >= 0) {
      // a rocket / grenade straight into someone: the full explosion push (frac 1) from the blast point
      V3 kv = expl >= 0 ? explKnock(playerCentre(direct), pr.pos - norm(pr.vel) * 8, 1, expl) : V3{0, 0, 0};
      damage(direct, pr.owner, (int)dd, len(kv) > 1.5f ? kv : norm(pr.vel), at); P[pr.owner].hits++;
      bloodSplash(pr.pos, pr.vel, isPlasma(pr.kind) ? 22 : bolt ? 40 : 90);
    }
    if (sd > 0) radiusDamage(pr.pos, pr.owner, sd, rad, direct, at, expl);
    if (pr.owner == 0 && netLive()) { EvExplode e; e.id = pr.id; memcpy(e.pos, &pr.pos, 12); netEvent(EV_EXPLODE, &e, sizeof e); }
  }
  const float* tc = P[pr.owner].col;
  if (bolt) {
    part(PT_FLASH, pr.pos, {0, 0, 0}, 0.15f, 18, tc[0], tc[1], tc[2]);
    sparks(pr.pos, -norm(pr.vel), 8, tc[0], tc[1], tc[2], 260);
    flashLight(pr.pos, 100, tc[0], tc[1], tc[2], 0.1f);
  } else if (isPlasma(pr.kind)) {
    plasmaHitFx(pr.pos, -norm(pr.vel), tc);
  } else {
    explosionFx(pr.pos, pr.kind == PJ_GRENADE ? 1.1f : 1.0f, tc[0], tc[1], tc[2]);
    sndBoom(pr.pos);
  }
}
static void projTick(float dt) {
  for (auto& pr : gProj) {
    if (!pr.on) continue;
    pr.prev = pr.pos;
    pr.life -= dt;
    if (pr.life <= 0) { explodeProj(pr, -1); continue; }
    if (pr.rest) {
      // a grenade sitting still: its trail shrinks away from the tail
      if (pr.nh > 0) { memmove(pr.hist, pr.hist + 1, sizeof(V3) * (PHIST - 1)); pr.nh--; }
      continue;
    }
    if (pr.kind == PJ_GRENADE) pr.vel.z -= GRAV * dt;
    V3 np = pr.pos + pr.vel * dt;
    Tr t = traceLine(pr.pos, np, pr.owner, true);
    if (t.ent == -1) pr.pos = np;
    else if (t.ent >= 0) { pr.pos = t.end; explodeProj(pr, t.ent); }
    else if (pr.kind == PJ_GRENADE) {
      pr.pos = t.end;
      float before = len(pr.vel);
      pr.vel = (pr.vel - t.n * (2 * dot(pr.vel, t.n))) * 0.65f;
      if (t.n.z > 0.7f && len(pr.vel) < 40) { pr.vel = {0, 0, 0}; pr.rest = true; }
      if (before > 80) sndBounce(pr.pos);
    } else if (pr.kind == PJ_PLASMA_R && pr.bounces < (int)(PLASMA_BOUNCES + 0.5f)) {
      // ricochet: mirror off the wall, keeping its speed, nudged off the surface
      pr.bounces++;
      pr.vel = pr.vel - t.n * (2 * dot(pr.vel, t.n));
      pr.pos = t.end + t.n * 0.5f;
      // goochie: every ricochet goes off like a wall hit, splash damage included, and the ball flies on
      plasmaHitFx(pr.pos, t.n, P[pr.owner].col);
      if (pr.auth && PD[pr.kind].splash > 0) radiusDamage(pr.pos, pr.owner, PD[pr.kind].splash, PD[pr.kind].radius, -1, AT_PLASMA, -1);
    } else { pr.pos = t.end; explodeProj(pr, -1); }
    projHist(pr);
  }
  size_t k = 0;
  for (size_t i = 0; i < gProj.size(); i++) {
    Proj& pr = gProj[i];
    if (pr.on) { gProj[k++] = pr; continue; }
    // leave its trail behind to fade (rockets and grenades)
    if (!isPlasma(pr.kind) && pr.nh >= 1) {
      TrailRibbon tr; tr.kind = pr.kind; tr.owner = pr.owner; tr.max = tr.life = pr.kind == PJ_ROCKET ? 0.6f : pr.kind == PJ_BOLT ? 0.3f : 0.4f;
      tr.pts.assign(pr.hist, pr.hist + pr.nh);
      tr.pts.push_back(pr.pos);
      gTrailRibbons.push_back(tr);
    }
  }
  gProj.resize(k);
  size_t j = 0;
  for (size_t i = 0; i < gTrailRibbons.size(); i++) {
    gTrailRibbons[i].life -= dt;
    if (gTrailRibbons[i].life > 0) { if (j != i) gTrailRibbons[j] = std::move(gTrailRibbons[i]); j++; }
  }
  gTrailRibbons.resize(j);
}

// ---- items --------------------------------------------------------------------------------------------------------
static void buildItems() {
  gItems.clear();
  if (!gMapItems.empty()) {
    // armour shards are gone (there are no armour points left for them to add)
    // no health pickups (health regenerates instead); the map's weapons are back (goochie: you spawn with the
    // pistol) but not its ammo boxes (ammo is endless)
    for (auto& m : gMapItems)
      if (m.type >= 0 && m.type < IT_N && m.type != IT_SHARD && !itemIsHealth(m.type) && !(itemIsAmmo(m.type) && !m.weapon))
        gItems.push_back({m.type, m.p, true, 0, m.p, -1, 0, m.weapon ? m.gun : -1});
    // goochie: every gun (bar the pistol you spawn with) lies on the map at least once. A gun the map has no
    // weapon_* for takes over a spot of whichever gun has the most (its last one: on this map the grenade
    // launcher, a second rocket spot, becomes the LASER)
    for (int g = 0; g < NW; g++) {
      if (g == W_PISTOL) continue;
      int cnt[NW] = {0};
      for (auto& it : gItems) if (it.gun >= 0 && it.gun < NW) cnt[it.gun]++;
      if (cnt[g]) continue;
      int most = -1;
      for (int k = 0; k < NW; k++) if (cnt[k] > 1 && (most < 0 || cnt[k] > cnt[most])) most = k;
      if (most < 0) break;  // nothing to spare
      for (int i = (int)gItems.size() - 1; i >= 0; i--)
        if (gItems[i].gun == most) { gItems[i].gun = g; gItems[i].type = IT_AMMO0 + (g == W_LASER || g == W_RAIL ? 0 : g == W_ROCKET ? 1 : 2); break; }
    }
    return;
  }
  struct { int t; V3 p; } L[] = {
    {IT_MEGA, {0, 0, 64}}, {IT_RA, {-960, 0, 240}}, {IT_YA, {960, 0, 240}},
    {IT_HEALTH, {-400, 672, 160}}, {IT_HEALTH, {400, 672, 160}}, {IT_HEALTH, {-400, -672, 160}}, {IT_HEALTH, {400, -672, 160}},
    {IT_AMMO0, {0, 672, 160}}, {IT_AMMO1, {0, -672, 160}}, {IT_AMMO2, {-272, 0, 96}}, {IT_AMMO2, {272, 0, 96}},
    {IT_AMMO1, {-900, 480, 0}}, {IT_AMMO0, {900, -480, 0}},
  };
  for (auto& l : L) if (!itemIsHealth(l.t)) gItems.push_back({l.t, l.p, true, 0, l.p, -1, 0});
}
static const char* itemName(int t) {
  static const char* n[] = {"+25 HEALTH", "MEGA HEALTH", "RED ARMOR 70%", "YELLOW ARMOR 50%", "SHAFT + RAIL", "ROCKET",
                            "PLASMA + SHOTGUN", "+5 HEALTH", "GREEN ARMOR 30%", "ARMOR SHARD"};
  return n[t];
}
static float itemRespawn(int t) {
  // weapons: 5 s, as in Quake 3
  return t == IT_HEALTH || t == IT_MEGA || t == IT_HEALTH5 ? 35.0f : t == IT_RA || t == IT_YA || t == IT_GA || t == IT_SHARD ? 25.0f : 5.0f;
}
static float gPickT = 0; static char gPick[48] = "";
static void takeItem(int idx, int who) {
  Item& it = gItems[idx];
  V3 at = it.pos;
  it.up = false;
  it.respawnT = itemRespawn(it.type);
  it.dropT = 0;
  it.holder = -1;
  it.pos = it.home;  // when it comes back, it comes back to its own spot
  // armour: held if it's better than what the player holds (the old one then respawns as usual); otherwise it's
  // just taken off the map
  if (armorTier(it.type) && who >= 0 && who < 2) {
    Player& p = P[who];
    int old = p.armorItem;
    int cur = old >= 0 && old < (int)gItems.size() ? armorTier(gItems[old].type) : 0;
    if (armorTier(it.type) > cur) {
      if (old >= 0 && old < (int)gItems.size() && gItems[old].holder == who) {
        gItems[old].holder = -1; gItems[old].respawnT = itemRespawn(gItems[old].type);
      }
      p.armorItem = idx;
      it.holder = who;
    }
  }
  sndPickup(at, armorTier(it.type) ? 1 : it.type == IT_MEGA ? 2 : it.type == IT_HEALTH || it.type == IT_HEALTH5 ? 0 : 3);
  part(PT_FLASH, at + V3{0, 0, 16}, {0, 0, 0}, 0.25f, 30, 1, 1, 1);
}
static void itemTick(int i) {
  Player& p = P[i];
  if (!p.alive) return;
  for (size_t k = 0; k < gItems.size(); k++) {
    Item& it = gItems[k];
    if (!it.up) continue;
    if (fabsf(p.pos.x - it.pos.x) > 31 || fabsf(p.pos.y - it.pos.y) > 31) continue;
    // goochie: the pickup reaches 128 units up (was 40) so jumping over an item still takes it at the apex
    if (p.pos.z + PMIN.z > it.pos.z + 128 || p.pos.z + PMAX.z < it.pos.z) continue;
    bool took = false;
    switch (it.type) {
      case IT_HEALTH: if (p.health < 100) { p.health = (int)minf(100, p.health + 25); took = true; } break;
      case IT_MEGA: if (p.health < 200) { p.health = (int)minf(200, p.health + 100); took = true; } break;
      case IT_RA: case IT_YA: case IT_GA: case IT_SHARD: took = true; break;  // always taken (takeItem decides)
      case IT_HEALTH5: p.health = (int)minf(200, p.health + 5); took = true; break;
      default: {
        // a weapon pickup (the map's weapon_* spots; ammo is endless): gives its guns. goochie: always taken, even
        // when you already have them. Holding just the pistol, you switch to the new gun.
        int got = -1;
        took = true;
        int one[2] = {it.gun, -1};
        const int* guns = it.gun >= 0 ? one : AMMO_GUNS[it.type - IT_AMMO0];
        for (int gi = 0; gi < 2; gi++) {
          int w = guns[gi];
          if (w < 0 || p.has[w]) continue;
          p.has[w] = true;
          if (got < 0) got = w;
        }
        if (got >= 0 && p.weapon == W_PISTOL) setWeapon(i, got);
      }
    }
    if (!took) continue;
    takeItem((int)k, i);
    if (i == 0) {
      snprintf(gPick, sizeof gPick, "%s", it.gun >= 0 && it.gun < NW ? WD[it.gun].name : itemName(it.type)); gPickT = 2.0f;
      if (netLive()) { uint8_t id = (uint8_t)k; netEvent(EV_ITEM, &id, 1); }
    }
  }
}

// ---- spawning -----------------------------------------------------------------------------------------------------
static void resetPlayer(Player& p) {
  p.alive = true;
  p.vel = {0, 0, 0};
  p.pitch = 0;
  p.health = 100;  // goochie: spawn health 100, and it never ticks down
  p.hurtT = 0; p.regenAcc = 0; p.regen = false;
  {  // (normally already dropped on death; anything still held goes back to respawning)
    int i = (int)(&p - P);
    if (p.armorItem >= 0 && p.armorItem < (int)gItems.size() && gItems[p.armorItem].holder == i) {
      gItems[p.armorItem].holder = -1; gItems[p.armorItem].respawnT = itemRespawn(gItems[p.armorItem].type);
    }
    p.armorItem = -1;
  }
  for (int w = 0; w < NW; w++) { p.ammo[w] = WD[w].startAmmo; p.cd[w] = 0; p.has[w] = w == W_PISTOL; }
  p.ammo[W_PISTOL] = pistolMag();
  p.weapon = W_PISTOL;  // goochie: everyone spawns with just the pistol
  p.switchT = 0; p.decayT = 0; p.flashT = 0; p.kickT = 0; p.stepSmooth = 0; p.landDip = 0;
  p.laserOn = false; p.onGround = false;
  p.ducked = false; p.knockT = 0; p.jumpTime = 0; p.viewH = VIEWH;
  p.dashT = p.wjT = 0; p.dashing = p.wjing = p.wjCount = false; p.specialHeld = true;  // let go of M2 first
  p.cfMode = 0; p.cfPrev = true; p.cfLive = false; p.dashFlight = false;
}
// goochie: while you're dead a list offers every spawn point by number, then FURTHEST (the spawn farthest from where
// you died) and RANDOM; keys 1, 2, 3 ... pick (the choice is kept for later deaths). gSpawnPick is the local
// player's choice: 0 .. N-1 a spawn, N furthest, N + 1 random (N = gSpawns.size()); -1 = not chosen yet = FURTHEST.
static int gSpawnPick = -1;
static const int SPAWN_KEYS_N = 12;  // the number row: 1 .. 9, 0, -, =
static const int SPAWN_KEYS[SPAWN_KEYS_N] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', VK_OEM_MINUS, VK_OEM_PLUS};
static const char SPAWN_KEY_NAME[SPAWN_KEYS_N + 1] = "1234567890-=";
static int spawnPickCount() { return (int)gSpawns.size() + 2; }
static int spawnPickNow() { int n = (int)gSpawns.size(); return gSpawnPick < 0 || gSpawnPick > n + 1 ? n : gSpawnPick; }
static void respawn(int i, int pick = -1) {
  Player& p = P[i];
  int o = 1 - i;
  bool other = P[o].kind != PK_NONE && P[o].alive;
  int ns = (int)gSpawns.size(), si;
  if (pick >= 0 && pick < ns) si = pick;
  else if (pick == ns + 1) si = (int)(frand() * ns) % ns;
  else if (pick == ns) {
    // furthest from where this player died (its body's position)
    si = 0; float bd = -1;
    for (int s = 0; s < ns; s++) { float d = len(gSpawns[s].p - p.pos); if (d > bd) { bd = d; si = s; } }
  } else {
    // the two spawns farthest from the opponent, pick one of them
    int best[2] = {0, 1}; float bd[2] = {-1, -1};
    for (int s = 0; s < ns; s++) {
      float d = other ? len(gSpawns[s].p - P[o].pos) : frand() * 1000;
      if (d > bd[0]) { bd[1] = bd[0]; best[1] = best[0]; bd[0] = d; best[0] = s; }
      else if (d > bd[1]) { bd[1] = d; best[1] = s; }
    }
    si = best[frand() < 0.5f ? 0 : 1];
  }
  const Spawn& sp = gSpawns[si];
  resetPlayer(p);
  p.pos = p.prevPos = sp.p;
  p.yaw = sp.yaw;
  sndSpawn(p.pos);
  for (int k = 0; k < 16; k++) part(PT_SPARK, p.pos + V3{frand2() * 16, frand2() * 16, -20}, {0, 0, 150 + frand() * 200}, 0.6f, 1.8f, p.col[0], p.col[1], p.col[2]);
}

static void resetMatch() {
  gProj.clear(); gParts.clear(); gTrails.clear(); gTrailRibbons.clear();
  gZapUntil[0] = gZapUntil[1] = -1;
  buildItems();
  for (int i = 0; i < 2; i++) { P[i].frags = P[i].deaths = 0; P[i].dmgDealt = P[i].dmgTaken = 0; P[i].shots = P[i].hits = 0; }
  respawn(0);
  if (P[1].kind == PK_BOT) respawn(1);
  gTime = 0;
}

// ---- bot routes that need real movement ----------------------------------------------------------------------------
// The walk links in navBuild only allow one 18-unit step between grid points, so stairs (two steps per 32 units)
// and gaps are tried out with the actual player movement: walk up toward higher neighbours, and run-jump off every
// ledge in 8 directions, linking wherever the simulated player lands on a node.
static int gNavSteps = 0, gNavJumps = 0;
static void navLinkMoves() {
  if (gNodes.empty()) return;
  Player save = P[1];
  gSilent = true;
  Player& p = P[1];
  auto start = [&](V3 from, V3 dir) {
    resetPlayer(p);
    p.kind = PK_BOT;
    p.pos = p.prevPos = from;
    p.yaw = atan2f(dir.y, dir.x);
    p.vel = dir * 320;
    p.onGround = true;
  };
  int N = (int)gNodes.size();
  int& steps = gNavSteps; int& jumps = gNavJumps;
  steps = jumps = 0;
  std::vector<int> nearby;
  for (int a = 0; a < N; a++) {
    V3 A = gNodes[a].p;
    if (navInTrigger(A)) continue;
    // stairs: neighbours up to 48 away that are 18..56 higher
    for (int b = 0; b < N; b++) {
      V3 B = gNodes[b].p;
      float dz = B.z - A.z;
      if (dz <= 18 || dz > 56) continue;
      V3 d = {B.x - A.x, B.y - A.y, 0};
      float hd = len(d);
      if (hd < 1 || hd > 48 || navHas(a, b)) continue;
      V3 dir = d * (1 / hd);
      start(A, dir);
      for (int k = 0; k < 40; k++) {
        p.cmd = {1, 0, false, false, false, false};
        pmove(1, TICK);
        if (dot(p.pos - A, dir) >= hd) break;
      }
      if (p.onGround && fabsf(p.pos.z - B.z) < 6 && len(V3{p.pos.x - B.x, p.pos.y - B.y, 0}) < 24) { navLink(a, b, false); steps++; }
    }
    // ledges: a node missing some same-level neighbours is at an edge; try a running jump in 8 directions
    int level = 0;
    for (int x : gNodes[a].e) if (fabsf(gNodes[x].p.z - A.z) <= 18) level++;
    if (level >= 8) continue;
    for (int k8 = 0; k8 < 8; k8++) {
      float ang = k8 * (PI / 4);
      V3 dir = {cosf(ang), sinf(ang), 0};
      start(A, dir);
      bool left = false;
      for (int k = 0; k < 220; k++) {
        p.cmd = {1, 0, k == 0, false, false, false};
        pmove(1, TICK);
        if (!p.onGround) left = true;
        else if (left) break;
      }
      if (!p.onGround || len(p.pos - A) < 72 || len(p.prevPos - A) > 1) continue;  // never landed, barely moved, or teleported
      int b = nearestNode(p.pos, 28);
      if (b < 0 || b == a || navHas(a, b)) continue;
      navLink(a, b, true);
      jumps++;
    }
  }
  P[1] = save;
  gSilent = false;
  gParts.clear();
}

// ---- the practice bot ---------------------------------------------------------------------------------------------
struct BotBrain {
  V3 goal; bool hasGoal; float stuckT, strafeT, strafeDir, reactT, jumpT, aimErrY, aimErrP, errT; int prefW, prefA; float chooseT;
  std::vector<int> path; size_t pk; float repathT, lostT; V3 lastSeen;
};
static BotBrain gBot;

static float angDiff(float a, float b) { float d = a - b; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; return d; }

static void botThink(float dt) {
  Player& b = P[1];
  Player& e = P[0];
  b.cmd = {0, 0, false, false, false};
  if (!b.alive) return;
  BotBrain& B = gBot;
  if (gBotMode == 3 || gBotMode == 4) {
    // goochie's target dummies: STILL stands where it spawned, JUMPER hops on the spot; both just turn to face
    // you and never shoot
    if (e.alive && e.kind != PK_NONE) {
      V3 d = e.pos - b.pos;
      float turn = 5.0f * dt;
      b.yaw += clampf(angDiff(atan2f(d.y, d.x), b.yaw), -turn, turn);
      b.pitch = 0;
    }
    if (gBotMode == 4 && b.onGround) b.cmd.jump = true;
    return;
  }
  V3 flat = {b.pos.x, b.pos.y, 0};
  V3 beye = eyePos(b), target = e.pos + V3{0, 0, 10};
  bool see = e.alive && e.kind != PK_NONE && canSee(beye, target);
  if (see) { B.lastSeen = e.pos; B.lostT = 0; } else B.lostT += dt;
  V3 dir;
  if (!gNodes.empty()) {
    // on a real map: walk the node graph. Goals: a random item that's up, or where the enemy was last seen
    B.repathT -= dt;
    bool done = !B.hasGoal || B.pk >= B.path.size();
    if (done || B.stuckT > 0.8f || B.repathT <= 0) {
      if (B.stuckT > 0.8f) b.cmd.jump = true;
      bool hunt = e.alive && e.kind != PK_NONE && B.lostT > 0.5f && B.lostT < 6 && frand() < 0.5f;
      if (done || B.stuckT > 0.8f) {
        if (hunt) B.goal = B.lastSeen;
        else if (!gItems.empty()) {
          int tries = 0, k;
          do { k = (int)(rndu() % gItems.size()); } while (!gItems[k].up && ++tries < 8);
          B.goal = gItems[k].pos - V3{0, 0, PMIN.z};
        } else B.goal = gNodes[rndu() % gNodes.size()].p;
      }
      B.path = navPath(nearestNode(b.pos), nearestNode(B.goal));
      B.pk = B.path.size() > 1 ? 1 : 0;
      if (B.path.empty()) { B.goal = gNodes[rndu() % gNodes.size()].p; B.path = navPath(nearestNode(b.pos), nearestNode(B.goal)); B.pk = 0; }
      B.hasGoal = true;
      B.repathT = 1.5f + frand();
      B.stuckT = 0;
    }
    V3 aim = B.goal;
    while (B.pk < B.path.size()) {
      V3 np = gNodes[B.path[B.pk]].p;
      V3 dd = np - b.pos;
      if (dd.x * dd.x + dd.y * dd.y < 20 * 20 && fabsf(dd.z) < 60) { B.pk++; continue; }
      aim = np;
      break;
    }
    // a jump link: take off once we reach its start
    if (B.pk >= 1 && B.pk < B.path.size() && b.onGround && navIsJump(B.path[B.pk - 1], B.path[B.pk])) {
      V3 from = gNodes[B.path[B.pk - 1]].p - b.pos;
      if (from.x * from.x + from.y * from.y < 28 * 28) b.cmd.jump = true;
    }
    V3 to = aim - b.pos; to.z = 0;
    dir = len(to) > 1 ? norm(to) : V3{cosf(b.yaw), sinf(b.yaw), 0};
  } else if (gNav.empty()) {
    dir = {cosf(b.yaw), sinf(b.yaw), 0};
  } else {
    if (!B.hasGoal || len(V3{B.goal.x, B.goal.y, 0} - flat) < 64 || B.stuckT > 0.8f) {
      B.goal = gNav[rndu() % gNav.size()];
      B.hasGoal = true;
      if (B.stuckT > 0.8f) b.cmd.jump = true;
      B.stuckT = 0;
    }
    V3 to = B.goal - b.pos; to.z = 0;
    dir = norm(to);
  }
  float hs = sqrtf(b.vel.x * b.vel.x + b.vel.y * b.vel.y);
  B.stuckT = hs < 60 && b.onGround ? B.stuckT + dt : maxf(0, B.stuckT - dt);
  float dist = len(e.pos - b.pos);
  if (see && dist < 1100) {
    B.strafeT -= dt;
    if (B.strafeT <= 0) { B.strafeT = 0.35f + frand() * 0.7f; B.strafeDir = frand() < 0.5f ? -1.0f : 1.0f; }
    V3 te = norm(V3{e.pos.x - b.pos.x, e.pos.y - b.pos.y, 0});
    V3 perp = {-te.y, te.x, 0};
    float keep = dist > 600 ? 0.6f : dist < 250 ? -0.5f : 0.0f;
    dir = norm(perp * B.strafeDir + te * keep + dir * 0.35f);
  }
  B.jumpT -= dt;
  if (B.jumpT <= 0) { B.jumpT = 0.6f + frand() * 1.8f; if (frand() < 0.5f) b.cmd.jump = true; }
  // aim: at the enemy when visible, else where we're going
  float wantYaw = atan2f(dir.y, dir.x), wantPitch = 0;
  if (see) {
    int w = B.prefW, a = B.prefA;
    float speed = w == W_ROCKET ? PD[a == 0 ? PJ_ROCKET : PJ_GRENADE].speed : w == W_PLASMA ? PD[PJ_PLASMA].speed
                : (w == W_RAIL && a == 1) ? PD[PJ_BOLT].speed : 0.0f;
    V3 aimAt = target;
    if (speed > 0) {
      float tt = dist / speed;
      aimAt = target + V3{e.vel.x, e.vel.y, 0} * tt;
      if (w == W_ROCKET && a == 0) aimAt.z = e.pos.z - 18;
    }
    V3 d = aimAt - beye;
    wantYaw = atan2f(d.y, d.x);
    wantPitch = atan2f(d.z, sqrtf(d.x * d.x + d.y * d.y));
    B.errT -= dt;
    if (B.errT <= 0) { B.errT = 0.25f; B.aimErrY = frand2() * 0.06f; B.aimErrP = frand2() * 0.04f; }
    wantYaw += B.aimErrY; wantPitch += B.aimErrP;
  }
  float turn = (see ? 7.0f : 5.0f) * dt;
  float dy = angDiff(wantYaw, b.yaw), dp = wantPitch - b.pitch;
  b.yaw += clampf(dy, -turn, turn);
  b.pitch += clampf(dp, -turn, turn);
  b.cmd.fwd = dot(dir, V3{cosf(b.yaw), sinf(b.yaw), 0});
  b.cmd.side = dot(dir, angRight(b.yaw));
  // weapon choice and firing
  B.chooseT -= dt;
  if (B.chooseT <= 0) {
    B.chooseT = 1.2f;
    // (only guns it has picked up: it spawns with just the pistol)
    if (dist > 750 && b.has[W_RAIL]) { B.prefW = W_RAIL; B.prefA = frand() < 0.75f ? 0 : 1; }
    else if (dist > 260 && b.has[W_ROCKET]) { B.prefW = W_ROCKET; B.prefA = frand() < 0.8f ? 0 : 1; }
    else if (dist < 700 && b.has[W_LASER] && frand() < 0.4f) { B.prefW = W_LASER; B.prefA = 0; }
    else if (dist < 220 && b.has[W_SHOTGUN]) { B.prefW = W_SHOTGUN; B.prefA = dist < 120 ? 0 : 1; }  // (close: wide = fire)
    else if (b.has[W_PLASMA]) { B.prefW = W_PLASMA; B.prefA = frand() < 0.5f ? 0 : 1; }
    else { B.prefW = W_PISTOL; B.prefA = 0; }
    if (B.prefW == W_PISTOL && pistolReloading(b)) {
      B.prefW = W_PISTOL;
      for (int w = 0; w < NW; w++) if (w != W_PISTOL && b.has[w]) { B.prefW = w; break; }
      B.prefA = 0;
    }
  }
  if (b.weapon != B.prefW && b.cd[b.weapon] <= 0) setWeapon(1, B.prefW);
  if (gBotMode == 2 && see) {
    B.reactT -= dt;
    if (B.reactT <= 0 && fabsf(dy) < 0.12f && fabsf(dp) < 0.12f && b.weapon == B.prefW) {
      if (B.prefA == 0) b.cmd.a1 = true; else b.cmd.a2 = true;
    }
  } else B.reactT = 0.45f;
}

// ---- tick ---------------------------------------------------------------------------------------------------------
static void simPlayer(int i, float dt) {
  Player& p = P[i];
  if (!p.alive) {
    p.respawnT -= dt;
    p.laserOn = false;
    if (p.respawnT <= 0 && (i == 1 || p.cmd.a1 || p.cmd.jump || p.respawnT < -3)) respawn(i, i == 0 ? spawnPickNow() : -1);
    return;
  }
  pmove(i, dt);
  itemTick(i);  // (no health decay above 100 any more: goochie)
  regenTick(i, dt);
  weaponTick(i, dt);
  if (p.pos.z < (gHaveMap ? gMapMn.z : -500)) killPlayer(i, i, AT_ROCKET);  // fell out of the map
}

static void fxTick(float dt) {
  // goochie: a regenerating player drops small team-coloured plus signs that fall, stop where they land on the
  // world and stay a while, leaving a trail of them wherever that player goes
  static float plusT[2];
  for (int i = 0; i < 2; i++) {
    const Player& p = P[i];
    // goochie: one plus sign per regen tick (each 1 health, every 1 / REGEN_RATE s)
    const float TICK = 1.0f / REGEN_RATE;
    if (!p.alive || !p.regen) { plusT[i] = TICK; continue; }
    plusT[i] -= dt;
    while (plusT[i] <= 0) {
      plusT[i] += TICK;
      V3 at = p.pos + V3{frand2() * 12, frand2() * 12, -8 + frand() * 40};
      part(PT_PLUS, at, V3{frand2() * 40, frand2() * 40, 40 + frand() * 60}, 2.5f + frand(), 1.6f + frand() * 0.8f,
           p.col[0], p.col[1], p.col[2]);
    }
  }
  for (auto& q : gParts) {
    q.prev = q.p;
    q.life -= dt;
    switch (q.kind) {
      case PT_SPARK: q.v.z -= 500 * dt; q.v = q.v * (1 - 1.5f * dt); q.p += q.v * dt; break;
      case PT_PLUS: {  // falls, and stops dead on the world
        if (len(q.v) < 1) break;
        q.v.z -= 450 * dt;
        V3 np = q.p + q.v * dt;
        Tr t = traceLine(q.p, np, -1, false);
        if (t.ent == -2) { q.p = t.end + t.n * 1.5f; q.v = {0, 0, 0}; }
        else q.p = np;
        break;
      }
      case PT_ESPARK:
        q.v.z -= 500 * dt; q.v = q.v * (1 - 1.5f * dt);
        q.ht -= dt;
        if (q.nh == 0 || q.ht <= 0) {  // remember where it has been (newest first) for its trail
          q.ht = ESPARK_TRAIL_DT;
          for (int h = ESPARK_TRAIL_N - 1; h > 0; h--) q.hist[h] = q.hist[h - 1];
          q.hist[0] = q.p;
          if (q.nh < ESPARK_TRAIL_N) q.nh++;
        }
        q.p += q.v * dt;
        break;
      case PT_SMOKE: q.v = q.v * (1 - 2 * dt); q.p += q.v * dt; q.size += 14 * dt; break;
      case PT_DOT: q.v = q.v * (1 - 3 * dt); q.p += q.v * dt; break;
      case PT_BLOOD: case PT_BLOODS: {
        // drops fly under gravity and stop dead where they hit the world
        q.v.z -= (q.kind == PT_BLOOD ? 380 : 620) * dt;
        q.v = q.v * (1 - (q.kind == PT_BLOOD ? 1.2f : 2.2f) * dt);
        // trail history (kept going after it sticks, so the trail pulls in behind it)
        q.ht -= dt;
        if (q.ht <= 0) {
          q.ht = BLOOD_TRAIL_DT;
          for (int h = BLOOD_TRAIL_N - 1; h > 0; h--) q.hist[h] = q.hist[h - 1];
          q.hist[0] = q.p;
          if (q.nh < BLOOD_TRAIL_N) q.nh++;
        }
        if (len(q.v) < 1) break;
        V3 np = q.p + q.v * dt;
        Tr t = traceLine(q.p, np, -1, false);
        if (t.ent == -2) { q.p = t.end + t.n * 0.5f; q.v = {0, 0, 0}; }
        else q.p = np;
        break;
      }
      case PT_GIB: {
        q.v.z -= GRAV * dt;
        V3 np = q.p + q.v * dt;
        Tr t = traceLine(q.p, np, -1, false);
        if (t.ent == -2) { q.p = t.end; q.v = (q.v - t.n * (2 * dot(q.v, t.n))) * 0.45f; }
        else q.p = np;
        if (frand() < 0.15f && len(q.v) > 50) part(PT_SPARK, q.p, {0, 0, 0}, 0.4f, 1.5f, 0.5f, 0.02f, 0.02f);
        break;
      }
      default: break;
    }
  }
  size_t k = 0;
  for (size_t i = 0; i < gParts.size(); i++) if (gParts[i].life > 0) gParts[k++] = gParts[i];
  gParts.resize(k);
  k = 0;
  for (size_t i = 0; i < gTrails.size(); i++) { gTrails[i].life -= dt; if (gTrails[i].life > 0) gTrails[k++] = gTrails[i]; }
  gTrails.resize(k);
  if (gLight.t > 0) gLight.t -= dt;
  for (auto& it : gItems) {
    if (it.up) {
      // a dropped armour: after ARMOR_DROP_T on the floor it goes back to its own spot
      if (it.dropT > 0) {
        it.dropT -= dt;
        if (it.dropT <= 0) { it.dropT = 0; it.pos = it.home; part(PT_FLASH, it.pos + V3{0, 0, 16}, {0, 0, 0}, 0.4f, 40, 1, 1, 1); }
      }
      continue;
    }
    if (it.holder >= 0) continue;  // held by a player: no respawn while it's held
    it.respawnT -= dt;
    if (it.respawnT <= 0) { it.up = true; part(PT_FLASH, it.pos + V3{0, 0, 16}, {0, 0, 0}, 0.4f, 40, 1, 1, 1); }
  }
}

// ---- drawing ------------------------------------------------------------------------------------------------------
// ragdoll collision against the map: a box of half-size r (the bone's thickness there) swept along the step; it
// stops touching the surface, never pushed out past it. One that starts inside is lifted out from just above.
static bool ragCollide(V3 a, V3 b, float r, V3& hit, V3& n) {
  const V3 mn = {-r, -r, -r}, mx = {r, r, r};
  Tr t = trace(a, b, mn, mx, -1, false);
  if (t.frac >= 1) return false;
  if (t.frac <= 0) {
    Tr u = trace(b + V3{0, 0, r + 4}, b, mn, mx, -1, false);
    if (u.frac <= 0 || u.frac >= 1) return false;
    hit = u.end; n = u.n; return true;
  }
  hit = t.end; n = t.n;
  return true;
}
// a short trail from each foot, starting inside the heel (the skinned heel points, model.h gHeel): where that
// heel has been over the last FT_LIFE seconds, drawn as one jointed ribbon (the same gap-free strip as the rocket
// trails), thin and clear at the old end, in the player's colour at the heel
static const int FT_MAX = 560;  // points kept (at most ~90 a second: room for the longest TRAIL TIME)
// goochie: the long (5x) trails are always on; F3 TRAIL TIME sets how many seconds they reach back (0.05 .. 6)
static float FT_LIFE = 0.5f;  // goochie: 500 ms
static const float FT_LIFE_DEF = 0.5f, FT_LIFE_MAX = 6.0f;
struct FootTrail { V3 p[FT_MAX]; float t[FT_MAX]; int n; float lastT; bool dead; };
// goochie: more trails, from the hands, the head and the torso centre too. [player][point]: 0 / 1 left / right heel,
// 2 / 3 left / right hand, 4 head, 5 torso (model.h gHeel / gBody). Each has an on / off switch in F3.
static const int TRAIL_N = 6;
static FootTrail gFoot[2][TRAIL_N];
static bool gTrailOn[TRAIL_N] = {true, true, true, true, true, true};
static const char* TRAIL_NAME[TRAIL_N] = {"LEFT FOOT", "RIGHT FOOT", "LEFT HAND", "RIGHT HAND", "HEAD", "TORSO"};
// goochie: on death a trail isn't cut. It stops growing, its far end keeps fading away as usual, and the end where
// the player was tapers to a point (over the last FT_TAPER units) instead of stopping at full width. goochie: it
// isn't cleared on respawn (or a teleport) either: it's handed to a "left behind" copy (gFootGhost) that just keeps
// fading out until it's gone, while a fresh trail starts at the new spot.
static const float FT_TAPER = 24;
static FootTrail gFootGhost[2][TRAIL_N];
static void trailAge(FootTrail& ft, float t) {  // drop the points older than TRAIL TIME
  int k = 0;
  while (k < ft.n && t - ft.t[k] > FT_LIFE) k++;
  if (k) { for (int i = k; i < ft.n; i++) { ft.p[i - k] = ft.p[i]; ft.t[i - k] = ft.t[i]; } ft.n -= k; }
}
static void trailDraw(const V3* pts, int n, const float* col, bool dead);
static void footTrail(FootTrail& ft, const Player& p, V3 feet, float t) {
  FootTrail& gh = (&gFootGhost[0][0])[&ft - &gFoot[0][0]];
  if (t < ft.lastT) { ft.n = 0; gh.n = 0; }
  bool leave = false;
  if (p.alive) {
    if (ft.dead) { leave = true; ft.dead = false; }                          // respawned
    else if (ft.n && len(feet - ft.p[ft.n - 1]) > 120) leave = true;         // teleported
  } else ft.dead = true;
  if (leave) { gh = ft; gh.dead = true; ft.n = 0; }  // the old trail stays behind and fades out on its own
  ft.lastT = t;
  trailAge(ft, t);
  if (gh.n) {
    trailAge(gh, t);
    if (gh.n >= 2) trailDraw(gh.p, gh.n, p.col, true);
  }
  if (p.alive && (ft.n == 0 || len(feet - ft.p[ft.n - 1]) > 2) && (ft.n == 0 || t - ft.t[ft.n - 1] > 1.0f / 90)) {
    if (ft.n == FT_MAX) { for (int i = 1; i < ft.n; i++) { ft.p[i - 1] = ft.p[i]; ft.t[i - 1] = ft.t[i]; } ft.n--; }
    ft.p[ft.n] = feet; ft.t[ft.n] = t; ft.n++;
  }
  static V3 pts[FT_MAX + 1];
  int n = 0;
  for (int i = 0; i < ft.n; i++) pts[n++] = ft.p[i];
  if (p.alive && n && len(feet - pts[n - 1]) > 0.5f) pts[n++] = feet;  // always reaches the feet this frame
  if (n < 2) return;
  trailDraw(pts, n, p.col, ft.dead);
}
static void trailDraw(const V3* pts, int n, const float* col, bool dead) {
  const float* pc = col;
  float c0[4] = {pc[0], pc[1], pc[2], 0}, c1[4] = {pc[0], pc[1], pc[2], 0.7f};
  float w0[4] = {1, 1, 1, 0}, w1[4] = {1, 1, 1, 0.5f};
  struct { float col[3]; } pp = {{pc[0], pc[1], pc[2]}};
  auto& p = pp;
  if (!dead) {
    ribbon(gFx, pts, n, 0.4f, 3.0f, c0, c1, true);
    ribbon(gFx, pts, n, 0.15f, 0.9f, w0, w1, true);  // a bright core
    return;
  }
  // dead: the body part (up to m) as usual, then a taper from there down to nothing at the death point
  int m = n - 1;
  float run = 0;
  while (m > 0 && run < FT_TAPER) { run += len(pts[m] - pts[m - 1]); m--; }
  float f = (float)m / (n - 1);  // how far along the usual widths the taper starts
  float wa = 0.4f + (3.0f - 0.4f) * f, wb = 0.15f + (0.9f - 0.15f) * f;
  float ca[4] = {p.col[0], p.col[1], p.col[2], 0.7f * f}, wca[4] = {1, 1, 1, 0.5f * f};
  float cz[4] = {p.col[0], p.col[1], p.col[2], 0.7f}, wz[4] = {1, 1, 1, 0.5f};
  if (m >= 1) {
    ribbon(gFx, pts, m + 1, 0.4f, wa, c0, ca, true);
    ribbon(gFx, pts, m + 1, 0.15f, wb, w0, wca, true);
  }
  ribbon(gFx, pts + m, n - m, wa, 0, ca, cz, true);
  ribbon(gFx, pts + m, n - m, wb, 0, wca, wz, true);
}
// a round blob shadow on the floor straight under a living player: smallest and faintest high up, growing to full
// size and getting darker as they come down to it (drawn in the effects pass, which can darken: fx.frag / vk.h)
static float gShadowDark = 0.05f;  // F1 CHARACTER: SHADOW DARKNESS % (the same at any height, no fading)
static void playerShadow(const Player& p, V3 pos0) {
  if (!p.alive) return;
  const float MAXH = gHitH * 4;                       // height (feet to floor) where it's at its smallest
  const float RMAX = gHitR * 1.1f, RMIN = RMAX * 0.4f;  // its size: on the ground .. MAXH up and higher
  V3 feet = pos0 + V3{0, 0, PMIN.z + 1};
  // always drawn on whatever is below, however far down (it only grows / shrinks with height, never fades)
  Tr t = traceLine(feet, feet - V3{0, 0, 8192}, -1, false);
  if (t.frac >= 1) return;                            // nothing at all below (out of the map)
  float h = maxf(0, feet.z - 1 - t.end.z);
  float k = clampf(1 - h / MAXH, 0, 1);                // 1 on the ground, 0 at MAXH and above
  float r = RMIN + (RMAX - RMIN) * k, dark = gShadowDark;
  V3 n = t.n, a = norm(cross(n, fabsf(n.x) < 0.9f ? V3{1, 0, 0} : V3{0, 1, 0})), b = cross(n, a);
  V3 c = t.end + n * 0.6f;
  float col[4] = {0, 0, 0, -10 - dark};  // fx.frag: a <= -9 marks a shadow, -10 - a = darkness
  V3 A = a * r, B = b * r;
  pv(gFx, c - A - B, n, col, 0, 0); pv(gFx, c + A - B, n, col, 1, 0); pv(gFx, c + A + B, n, col, 1, 1);
  pv(gFx, c - A - B, n, col, 0, 0); pv(gFx, c + A + B, n, col, 1, 1); pv(gFx, c - A + B, n, col, 0, 1);
}
static void drawPlayerModel(const Player& p, V3 pos0, float t) {
  FootTrail* ft = gFoot[&p == &P[0] ? 0 : 1];
  if (!gModel.ok || !gHeelOK) {  // no model: one trail from the middle of the feet
    if (gTrailOn[0]) footTrail(ft[0], p, pos0 + V3{0, 0, PMIN.z + 1.5f}, t); else ft[0].n = 0;
    for (int k = 1; k < TRAIL_N; k++) ft[k].n = 0;
  }
  if (gModel.ok) {
    // pick and cross-fade clips from what the player is doing: idle / 4-way run (blended by move direction,
    // played faster or slower with speed) / jump while airborne / death once killed (the corpse stays until respawn,
    // a ragdoll blended with the death clip: see drawModel)
    struct AnimSt { Pose ps; float lastT, airT, deadT, deadYaw, runRate; bool init, wasDead, gibNow; V3 deadPos, deadVel; Gib gib; };
    static AnimSt st[2];
    AnimSt& a = st[&p == &P[0] ? 0 : 1];
    if (!a.init) { a = {}; a.init = true; a.lastT = t; a.ps.w[AN_IDLE] = 1; }
    float dt = t - a.lastT;
    if (dt < 0 || dt > 0.1f) dt = dt < 0 ? 0 : 0.1f;
    a.lastT = t;
    float target[AN_N] = {};
    bool dead = !p.alive;
    if (dead && !a.wasDead) {
      // the body gibs (model.h gibStart): the pose at this moment is broken into chunks flying with the velocity
      // the body really had (its own movement plus the hit's knockback)
      a.deadT = 0; a.deadPos = pos0; a.deadYaw = p.yaw; a.deadVel = p.vel;
      a.gibNow = true;
    }
    a.wasDead = dead;
    V3 hv = {p.vel.x, p.vel.y, 0};
    float hs = len(hv);
    if (dead) {
      // no death clip: the last living pose is held as the ragdoll's rest shape (see drawModel)
      a.deadT += dt;
    } else if (!p.onGround) {
      a.airT += dt;
      a.ps.t[AN_JUMP] = minf(8.0f / 60 + a.airT * 0.125f, 22.0f / 60);  // skip the wind-up, play at 1/8 speed, hold the tuck
      target[AN_JUMP] = 1;
    } else {
      a.airT = 0;
      float run = clampf((hs - 30) / 250, 0, 1);
      V3 fw = angForward(p.yaw, 0), rt = angRight(p.yaw);
      float lf = hs > 1 ? dot(hv, fw) / hs : 1, lr = hs > 1 ? dot(hv, rt) / hs : 0;
      float wf = maxf(lf, 0), wb = maxf(-lf, 0), wr = maxf(lr, 0), wl = maxf(-lr, 0), s = wf + wb + wr + wl;
      if (s < 1e-3f) { wf = 1; s = 1; }
      target[AN_RUNF] = run * wf / s; target[AN_RUNB] = run * wb / s;
      target[AN_RUNR] = run * wr / s; target[AN_RUNL] = run * wl / s;
      target[AN_IDLE] = 1 - run;
      a.runRate = clampf(hs / 320, 0.7f, 1.8f);
    }
    if (!dead) {
      // the run clips share one phase so the feet stay in step while the direction blend shifts
      float rp = a.ps.t[AN_RUNF] + dt * a.runRate;
      a.ps.t[AN_RUNF] = a.ps.t[AN_RUNB] = a.ps.t[AN_RUNL] = a.ps.t[AN_RUNR] = rp;
      a.ps.t[AN_IDLE] += dt;
      if (p.onGround) a.ps.t[AN_JUMP] = 0;
      float k = minf(dt * 20.0f, 1);
      for (int i = 0; i < AN_N; i++) {
        if (gClipOf[i] < 0) target[AN_IDLE] += target[i];  // missing clip -> idle
        a.ps.w[i] += ((gClipOf[i] < 0 ? 0 : target[i]) - a.ps.w[i]) * k;
      }
    }
    V3 at = dead ? a.deadPos : pos0;
    float yaw = dead ? a.deadYaw : p.yaw;
    // matcap: the local player is the friendly (orange), the other one the enemy (shiny green, ENEMY HUE)
    int mc = gMatcap ? (&p == &P[0] ? 2 : 1) : 0;
    if (dead) {
      if (a.gibNow) {  // skin the last living pose once and hand its triangles to the gibs
        a.gibNow = false;
        size_t b = gSk.size();
        drawModel(at + V3{0, 0, PMIN.z}, yaw, a.ps, p.col, 0.9f, 1.0f, mc, nullptr);
        gibStart(a.gib, b, a.deadVel, at.z + PMIN.z);
        boneBurstStart(&p == &P[0] ? 0 : 1, a.deadVel);  // (skel.h: the bones explode, with blood trails)
        gRagFocus = at + V3{0, 0, PMIN.z + 30};
      }
      gibDraw(a.gib, dt);
      // the trails left behind fade out and taper where the body was (footTrail adds nothing while dead)
      for (int k = 0; k < TRAIL_N; k++) footTrail(ft[k], p, at, t);
      return;
    }
    a.gib.on = false;
    size_t skBase = gSk.size();
    V3 hand = drawModel(at + V3{0, 0, PMIN.z}, yaw, a.ps, p.col, 0.9f, p.ducked ? 0.72f : 1.0f, mc, nullptr);
    // being lasered: on the flicker's "on" frames the body is swapped for its glowing skeleton
    {
      int pi = &p == &P[0] ? 0 : 1;
      if (t < gZapUntil[pi]) {
        zapOutline(skBase, gSk.size(), t, pi);
        // the body's own ink outline turns white while it's being electrocuted (skin.frag / post.frag)
        for (size_t k = skBase; k < gSk.size(); k++) gSk[k].c[3] += gSk[k].c[3] < 0 ? -20.0f : 20.0f;
      }
      if (t < gZapUntil[pi] && skelZapDraw(t, pi)) {
        // F3 INVERTED BODY: keep the body, colour-inverted and see-through (skin.frag), else hide it
        if (gZapInvert) for (size_t k = skBase; k < gSk.size(); k++) gSk[k].c[3] += gSk[k].c[3] < 0 ? -10.0f : 10.0f;
        else gSk.resize(skBase);
      }
    }
    for (int k = 0; k < TRAIL_N; k++) {
      bool ok = k < 2 ? gHeelOK : gBodyOK[k - 2];
      if (ok && gTrailOn[k]) footTrail(ft[k], p, k < 2 ? gHeel[k] : gBody[k - 2], t);
      else ft[k].n = 0;
    }
    V3 af = angForward(p.yaw, p.pitch), r = angRight(p.yaw), up = cross(r, af);
    const float* wc = p.col;  // the gun's glowing tip in the team colour
    float gc[4] = {0.25f, 0.25f, 0.28f, 1}, gl[4] = {wc[0], wc[1], wc[2], 1};
    V3 gp = hand + af * (9 + gGunOff.x) + r * gGunOff.y + up * gGunOff.z;  // (F3 GUN FORWARD / RIGHT / UP)
    oboxM(gW, gp, af, r, up, 11, 2.2f, 2.6f, gc, MAT_PLAIN);
    oboxM(gW, gp + af * 6, af, r, up, 2.5f, 2.8f, 2.8f, gl, MAT_EMIT);
    return;
  }
  V3 pos = pos0 - V3{0, 0, p.ducked ? 14.0f : 0.0f};
  float yaw = p.yaw;
  V3 f = {cosf(yaw), sinf(yaw), 0}, r = angRight(yaw), u = {0, 0, 1};
  float c[4] = {p.col[0], p.col[1], p.col[2], 1};
  float dark[4] = {p.col[0] * 0.35f, p.col[1] * 0.35f, p.col[2] * 0.35f, 1};
  float hs = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
  float sw = p.onGround ? sinf(t * 12) * minf(hs / 320, 1) * 0.6f : 0.3f;
  // legs swing
  for (int s = -1; s <= 1; s += 2) {
    V3 hip = pos + r * (6.0f * s) + u * -4;
    V3 leg = norm(u * -1 + f * (sw * s));
    oboxM(gW, hip + leg * 10, r, cross(leg, r), leg, 4, 4, 10, dark, MAT_SKIN);
  }
  oboxM(gW, pos + u * 12, f, r, u, 7, 11, 14, c, MAT_SKIN);
  V3 af = angForward(p.yaw, p.pitch);
  oboxM(gW, pos + u * 32 + af * 2, af, r, cross(r, af), 7, 7, 7, c, MAT_SKIN);
  float eye[4] = {1, 1, 1, 1};
  oboxM(gW, pos + u * 33 + af * 9, af, r, cross(r, af), 0.6f, 5, 1.5f, eye, MAT_EMIT);
  // gun
  const float* wc = p.col;
  float gc[4] = {0.25f, 0.25f, 0.28f, 1};
  float gl[4] = {wc[0], wc[1], wc[2], 1};
  V3 gp = pos + u * 18 + r * 10 + af * 14;
  oboxM(gW, gp, af, r, cross(r, af), 14, 3, 3, gc, MAT_PLAIN);
  oboxM(gW, gp + af * 6, af, r, cross(r, af), 3, 3.5f, 3.5f, gl, MAT_EMIT);
}

// weapon icons (icons.h, included after this file): one size baked for the pickups' billboards
static const Glyph& iconGlyph(int icon, int box);
static const int ICON_BILL_PX = 96;
// goochie: a weapon pickup's plate and icon should look like the weapon list's colour WITH the colour grade on.
// So they're drawn in the colour that the grade (post.frag, live values in vk.h gPost) turns back into the gun's
// colour: every grade step undone in reverse order (saturation, contrast, gamma, lift / gain, temperature / tint,
// exposure). Split tone and vignette aren't undone (off by default). Follows the F1 grading knobs.
static void gradeUndo(const float* in, float* o) {
  float c[3] = {in[0], in[1], in[2]};
  float l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];  // (saturation keeps the luma)
  float sat = gPost[2] > 0.01f ? gPost[2] : 0.01f;
  float con = gPost[1] > 0.01f ? gPost[1] : 0.01f;
  float gam = gPost[8] > 0.01f ? gPost[8] : 0.01f;
  float lift = gPost[7], gain = gPost[9];
  for (int i = 0; i < 3; i++) {
    float x = l + (c[i] - l) / sat;
    x = (x - 0.5f) / con + 0.5f;
    x = powf(clampf(x, 0, 1), 1.0f / gam);
    if (fabsf(gain - lift) > 0.01f) x = (x - lift) / (gain - lift);
    x /= maxf(gPost[4 + i], 0.01f);
    x /= maxf(gPost[0], 0.01f);
    o[i] = clampf(x, 0, 1);
  }
}
// (the target is the colour the weapon list actually shows: the gun's colour with the HUD's 12% grey grain mixed in
//  (ui.frag vGrain, around 50% grey), which makes it a little softer than the raw colour; goochie: the shotgun
//  pickup looked too orange next to it)
static void pickupCol(int wi, float* o) {
  const float G = 0.12f;
  float t[3];
  for (int i = 0; i < 3; i++) t[i] = WD[wi].col[i] * (1 - G) + 0.5f * G;
  gradeUndo(t, o);
}
// a flat hexagonal plate (a 6-sided prism, radius r, thickness h) lying on the floor at p
static void hexPlate(V3 p, float r, float h, const float* col) {
  V3 v[6];
  for (int k = 0; k < 6; k++) { float a = k * 1.0471976f + 0.5235988f; v[k] = p + V3{cosf(a) * r, sinf(a) * r, 0}; }
  V3 up = {0, 0, h};
  for (int k = 0; k < 6; k++) {
    int j = (k + 1) % 6;
    // material 5 (world.frag): emissive and kept out of the post pass's colour quantize, so dark colours stay
    const float MAT_PLATE = 5;
    pv(gW, p + up, {0, 0, 1}, col, MAT_PLATE, 0); pv(gW, v[j] + up, {0, 0, 1}, col, MAT_PLATE, 0); pv(gW, v[k] + up, {0, 0, 1}, col, MAT_PLATE, 0);
    V3 n = norm(V3{v[k].x + v[j].x - 2 * p.x, v[k].y + v[j].y - 2 * p.y, 0});
    quadM(gW, v[j], v[k], v[k] + up, v[j] + up, n, col, MAT_PLATE, 0);
  }
}
static void drawItems(float t) {
  // goochie: each item's coloured plate is a hexagon that shrinks small when the item is taken and grows back to
  // full size when it respawns (eased, with a little overshoot)
  static std::vector<float> plateK;
  static float lastT = 0;
  float dt = clampf(t - lastT, 0, 0.1f); lastT = t;
  if (plateK.size() != gItems.size()) plateK.assign(gItems.size(), 1.0f);
  static std::vector<float> plateV;
  if (plateV.size() != gItems.size()) plateV.assign(gItems.size(), 0.0f);
  for (size_t i = 0; i < gItems.size(); i++) {
    const Item& it = gItems[i];
    float target = it.up ? 1.0f : 0.35f;
    // a stiff spring: quick and a touch bouncy growing, quicker shrinking
    float stiff = it.up ? 120.0f : 400.0f, damp = it.up ? 14.0f : 40.0f;
    plateV[i] += ((target - plateK[i]) * stiff - plateV[i] * damp) * dt;
    plateK[i] = clampf(plateK[i] + plateV[i] * dt, 0.2f, 1.3f);
  }
  for (size_t i = 0; i < gItems.size(); i++) {
    const Item& it = gItems[i];
    float glow[3] = {1, 1, 1};
    switch (it.type) {
      case IT_HEALTH: glow[0] = 1; glow[1] = 0.8f; glow[2] = 0.3f; break;
      case IT_MEGA: glow[0] = 0.3f; glow[1] = 0.5f; glow[2] = 1; break;
      case IT_RA: glow[0] = 1; glow[1] = 0.2f; glow[2] = 0.1f; break;
      case IT_YA: glow[0] = 1; glow[1] = 0.8f; glow[2] = 0.1f; break;
      case IT_GA: case IT_SHARD: glow[0] = 0.3f; glow[1] = 1; glow[2] = 0.3f; break;
      case IT_HEALTH5: glow[0] = 0.4f; glow[1] = 1; glow[2] = 0.4f; break;
      default: {
        int wi = it.gun >= 0 && it.gun < NW ? it.gun : AMMO_COLW[it.type - IT_AMMO0];
        pickupCol(wi, glow);
      }
    }
    // full brightness: at half it was dark enough that the post pass's colour quantize / dither snapped it to black
    // wherever the item's bobbing glow sprite wasn't adding light on top (goochie: plates went black by angle)
    float base[4] = {glow[0], glow[1], glow[2], 1};
    // (a dropped armour lies away from home: its plate stays at home)
    hexPlate(it.home, 16 * plateK[i], 1.5f, base);
  }
  for (auto& it : gItems) {
    if (!it.up) continue;
    V3 c = it.pos + V3{0, 0, 22 + sinf(t * 2 + it.pos.x) * 4};
    float a = t * 1.5f;
    V3 ax = {cosf(a), sinf(a), 0}, ay = {-sinf(a), cosf(a), 0}, az = {0, 0, 1};
    float col[4] = {1, 1, 1, 1};
    float s = 8;
    float glow[3] = {1, 1, 1};
    switch (it.type) {
      case IT_HEALTH: col[0] = 1; col[1] = 0.85f; col[2] = 0.3f; glow[0] = 1; glow[1] = 0.8f; glow[2] = 0.3f; break;
      case IT_MEGA: col[0] = 0.25f; col[1] = 0.45f; col[2] = 1; s = 13; glow[0] = 0.3f; glow[1] = 0.5f; glow[2] = 1; break;
      case IT_RA: col[0] = 1; col[1] = 0.15f; col[2] = 0.1f; s = 12; glow[0] = 1; glow[1] = 0.2f; glow[2] = 0.1f; break;
      case IT_YA: col[0] = 1; col[1] = 0.85f; col[2] = 0.1f; s = 11; glow[0] = 1; glow[1] = 0.8f; glow[2] = 0.1f; break;
      case IT_GA: col[0] = 0.2f; col[1] = 0.9f; col[2] = 0.2f; s = 10; glow[0] = 0.3f; glow[1] = 1; glow[2] = 0.3f; break;
      case IT_SHARD: col[0] = 0.3f; col[1] = 0.9f; col[2] = 0.3f; s = 5; glow[0] = 0.3f; glow[1] = 1; glow[2] = 0.3f; break;
      case IT_HEALTH5: col[0] = 0.4f; col[1] = 1; col[2] = 0.4f; s = 5; glow[0] = 0.4f; glow[1] = 1; glow[2] = 0.4f; break;
      default: {
        int wi = it.gun >= 0 && it.gun < NW ? it.gun : AMMO_COLW[it.type - IT_AMMO0];
        const float* w = WD[wi].col;
        pickupCol(wi, col);  // (the icon only; the halo keeps the full colour)
        s = 6; glow[0] = w[0]; glow[1] = w[1]; glow[2] = w[2];
      }
    }
    if (it.type == IT_HEALTH || it.type == IT_HEALTH5) {
      float k = it.type == IT_HEALTH5 ? 0.6f : 1.0f;
      oboxM(gW, c, ax, ay, az, 8 * k, 2.5f * k, 2.5f * k, col, MAT_EMIT);
      oboxM(gW, c, ax, ay, az, 2.5f * k, 2.5f * k, 8 * k, col, MAT_EMIT);
    } else if (it.type == IT_SHARD) {
      V3 bx = norm(ax + az), bz = norm(az - ax);
      oboxM(gW, c, bx, ay, bz, s * 0.6f, 1.5f, s * 0.6f, col, MAT_SKIN);
    } else if (it.type == IT_RA || it.type == IT_YA || it.type == IT_GA) {
      oboxM(gW, c, ax, ay, az, s, 4, s, col, MAT_SKIN);
      float d[4] = {col[0] * 0.4f, col[1] * 0.4f, col[2] * 0.4f, 1};
      oboxM(gW, c + V3{0, 0, s}, ax, ay, az, s * 0.6f, 4.5f, 2, d, MAT_SKIN);
    } else if (it.type == IT_MEGA) {
      V3 bx = norm(ax + az), bz = norm(az - ax);
      oboxM(gW, c, bx, ay, bz, s * 0.7f, s * 0.7f, s * 0.7f, col, MAT_EMIT);
    } else {
      // goochie: a weapon pickup is its HUD icon (icons.h) as a camera-facing billboard in the gun's colour, cut
      // out of the atlas in world.frag (material 4: the atlas uv rides in the normal)
      int icon = it.gun >= 0 && it.gun < NW ? it.gun : AMMO_GUNS[it.type - IT_AMMO0][0];
      const Glyph& gl = iconGlyph(icon, ICON_BILL_PX);
      float u0 = (float)gl.ax / FONT_W, v0 = (float)gl.ay / FONT_H, u1 = (float)(gl.ax + gl.w) / FONT_W, v1 = (float)(gl.ay + gl.h) / FONT_H;
      V3 R = gCamR * 11, U = gCamU * 11;
      const float MAT_ICON = 4;
      pv(gW, c - R + U, {u0, v0, 0}, col, MAT_ICON, 0); pv(gW, c + R + U, {u1, v0, 0}, col, MAT_ICON, 0); pv(gW, c + R - U, {u1, v1, 0}, col, MAT_ICON, 0);
      pv(gW, c - R + U, {u0, v0, 0}, col, MAT_ICON, 0); pv(gW, c + R - U, {u1, v1, 0}, col, MAT_ICON, 0); pv(gW, c - R - U, {u0, v1, 0}, col, MAT_ICON, 0);
    }
    // the glow sits a little behind the item (away from the camera): at the same depth as a weapon's icon
    // billboard the two camera-facing quads were coplanar and z-fought (goochie)
    sprite(gFx, c + gCamF * 6, s * 3.5f, glow[0], glow[1], glow[2], 0.35f);
  }
}

// a rocket / grenade trail: one jointed ribbon, thick at the projectile and tapering to a point at the oldest
// recorded point (fade = 1 while it flies, then down to 0 once it's gone; a fading trail thins out as it goes)
static void projTrail(const V3* pts, int n, int kind, float fade, const float* tc) {
  if (n < 2) return;
  float k = 0.4f + 0.6f * fade;
  // the fire / glow in the shooter's team colour (tc), brightened toward white at the projectile
  float hi[3] = {tc[0] * 0.6f + 0.4f, tc[1] * 0.6f + 0.4f, tc[2] * 0.6f + 0.4f};
  if (kind == PJ_ROCKET) {
    float smoke0[4] = {0.35f, 0.32f, 0.3f, 0}, smoke1[4] = {0.5f, 0.45f, 0.4f, 0.55f * fade};
    float fire0[4] = {tc[0], tc[1], tc[2], 0}, fire1[4] = {hi[0], hi[1], hi[2], 1.1f * fade};
    ribbon(gFx, pts, n, 0.3f, 9 * k, smoke0, smoke1, true);
    ribbon(gFx, pts, n, 0.1f, 2.8f * k, fire0, fire1, true);
  } else if (kind == PJ_BOLT) {
    // the rail bolt: a clean thin glow, no smoke
    float glow0[4] = {tc[0], tc[1], tc[2], 0}, glow1[4] = {hi[0], hi[1], hi[2], 0.8f * fade};
    ribbon(gFx, pts, n, 0.1f, 2.2f * k, glow0, glow1, true);
  } else {
    float smoke0[4] = {0.3f, 0.3f, 0.28f, 0}, smoke1[4] = {0.45f, 0.42f, 0.38f, 0.45f * fade};
    float glow0[4] = {tc[0], tc[1], tc[2], 0}, glow1[4] = {tc[0], tc[1], tc[2], 0.6f * fade};
    ribbon(gFx, pts, n, 0.2f, 6 * k, smoke0, smoke1, true);
    ribbon(gFx, pts, n, 0.1f, 1.6f * k, glow0, glow1, true);
  }
}
// a glint (goochie: on rockets and grenades): a twinkling four-point white star flare facing the camera, slowly
// turning, with a thinner diagonal pair, flickering in brightness; size = tip-to-tip length
static void glint(V3 p, float size, float fade, float ph) {
  if (fade <= 0.01f) return;
  float tw = 0.65f + 0.35f * sinf(ph * 7.3f) * sinf(ph * 3.1f + 1.3f);
  float a = ph * 0.6f, h = size * 0.5f * (0.8f + 0.2f * tw);
  V3 X = gCamR * cosf(a) + gCamU * sinf(a), Y = gCamU * cosf(a) - gCamR * sinf(a);
  beam(gFx, p - X * h, p + X * h, 0.9f, 1, 1, 1, 0.9f * tw * fade);
  beam(gFx, p - Y * h, p + Y * h, 0.9f, 1, 1, 1, 0.9f * tw * fade);
  V3 D1 = norm(X + Y), D2 = norm(X - Y);
  beam(gFx, p - D1 * h * 0.45f, p + D1 * h * 0.45f, 0.6f, 1, 1, 1, 0.5f * tw * fade);
  beam(gFx, p - D2 * h * 0.45f, p + D2 * h * 0.45f, 0.6f, 1, 1, 1, 0.5f * tw * fade);
  sprite(gFx, p, 5, 1, 1, 1, 0.9f * tw * fade);
}
static void drawProjs(float alpha) {
  for (auto& t : gTrailRibbons) projTrail(t.pts.data(), (int)t.pts.size(), t.kind, t.life / t.max, P[t.owner].col);
  for (auto& pr : gProj) {
    V3 p = lerp3(pr.prev, pr.pos, alpha);
    const float* tc = P[pr.owner].col;
    if (!isPlasma(pr.kind) && pr.nh > 0) {
      V3 pts[PHIST + 1];
      memcpy(pts, pr.hist, sizeof(V3) * pr.nh);
      pts[pr.nh] = p;
      int n = pr.nh + 1;
      if (len(p - pr.hist[pr.nh - 1]) < 0.5f) n--;  // don't end on a zero-length piece
      projTrail(pts, n, pr.kind, 1, tc);
    }
    V3 f = norm(pr.vel);
    if (len(f) < 0.5f) f = {1, 0, 0};
    V3 r = norm(cross(f, fabsf(f.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0})), u = cross(r, f);
    // fade in with distance from the camera so a shot you just fired doesn't cover your view; the solid bodies
    // can't fade, so they only appear once it's mostly faded in
    float fade = camFade(p);
    // (a plasma ball that has ricocheted isn't one you just fired: it never fades near the camera, it hits)
    if (pr.kind == PJ_PLASMA_R && pr.bounces > 0) fade = 1;
    bool body = fade > 0.5f;
    // goochie: the rocket is a glowing white nose cone, the grenade a glowing white sphere (emissive meshes in the
    // world pass, with a soft white glow around them)
    const float white[4] = {1, 1, 1, 1};
    auto tri = [&](V3 a, V3 b, V3 c, V3 n) {
      pv(gW, a, n, white, MAT_EMIT, 0); pv(gW, b, n, white, MAT_EMIT, 0); pv(gW, c, n, white, MAT_EMIT, 0);
    };
    if (pr.kind == PJ_ROCKET) {
      if (body) {
        const int SEG = 12;
        const float R = 2.8f;
        V3 tip = p + f * 4, base = p - f * 8;
        for (int i = 0; i < SEG; i++) {
          float a0 = i * 6.2832f / SEG, a1 = (i + 1) * 6.2832f / SEG;
          V3 e0 = r * cosf(a0) + u * sinf(a0), e1 = r * cosf(a1) + u * sinf(a1);
          V3 b0 = base + e0 * R, b1 = base + e1 * R;
          tri(tip, b0, b1, norm(e0 + e1 + f * 0.4f));
          tri(base, b1, b0, -f);
        }
      }
      sprite(gFx, p - f * 2, 9, 1, 1, 1, 0.9f * fade);
      sprite(gFx, p - f * 15, 10 + frand() * 3, tc[0] * 0.7f + 0.3f, tc[1] * 0.7f + 0.3f, tc[2] * 0.7f + 0.3f, 1.0f * fade);
      sprite(gFx, p - f * 15, 30, tc[0], tc[1], tc[2], 0.35f * fade);
      glint(p, 30, fade, gTime * 1.7f + pr.id * 0.9f);
    } else if (pr.kind == PJ_GRENADE) {
      if (body) {
        const int ST = 8, SL = 12;
        const float R = 3.5f;
        auto sp = [&](int i, int j) {
          float th = i * 3.14159f / ST, ph = j * 6.2832f / SL;
          return V3{sinf(th) * cosf(ph), sinf(th) * sinf(ph), cosf(th)};
        };
        for (int i = 0; i < ST; i++)
          for (int j = 0; j < SL; j++) {
            V3 a = sp(i, j), b = sp(i + 1, j), c = sp(i + 1, j + 1), d = sp(i, j + 1);
            tri(p + a * R, p + b * R, p + c * R, a);
            tri(p + a * R, p + c * R, p + d * R, a);
          }
      }
      sprite(gFx, p, 10, 1, 1, 1, 0.8f * fade);
      sprite(gFx, p, 9, tc[0], tc[1], tc[2], (0.5f + 0.5f * (sinf(gTime * 20) > 0)) * fade);
      // goochie: a fast-pulsing white halo around the grenade (~5 pulses a second)
      float hp = 0.5f + 0.5f * sinf(gTime * 32 + pr.id);
      sprite(gFx, p, 16 + 14 * hp, 1, 1, 1, (0.15f + 0.45f * hp) * fade);
      glint(p, 26, fade, gTime * 1.7f + pr.id * 0.9f);
    } else if (pr.kind == PJ_BOLT) {
      // the weak rail: a straight streak of beam travelling along its line (a white core in a team-colour glow)
      beam(gFx, p - f * 110, p, 5, tc[0], tc[1], tc[2], 0.8f * fade);
      beam(gFx, p - f * 80, p, 1.6f, 1, 1, 1, 1.0f * fade);
      sprite(gFx, p, 8, tc[0], tc[1], tc[2], 1.0f * fade);
    } else {
      sprite(gFx, p, 9, tc[0], tc[1], tc[2], 1.2f * fade);
      sprite(gFx, p, 4, 1, 1, 1, 1.0f * fade);
      beam(gFx, p - f * 20, p, 2.5f, tc[0], tc[1], tc[2], 0.7f * fade);
    }
  }
}

static void drawFx(float alpha) {
  for (auto& q : gParts) {
    float k = q.life / q.max;
    V3 p = lerp3(q.prev, q.p, alpha);
    switch (q.kind) {
      case PT_SPARK: beam(gFx, p - q.v * 0.012f, p, q.size * 0.5f, q.c[0], q.c[1], q.c[2], k * 1.5f); break;
      // an explosion spark: the same glowing streak, plus a thin trail in its colour back through where it has
      // been (~0.2 s), widest and brightest at the spark, thinning and clearing to nothing at the old end
      case PT_ESPARK: {
        if (q.nh >= 1) {
          V3 pts[ESPARK_TRAIL_N + 1];
          int n = 0;
          for (int h = q.nh - 1; h >= 0; h--)
            if (n == 0 || len(q.hist[h] - pts[n - 1]) > 0.3f) pts[n++] = q.hist[h];
          if (len(p - pts[n - 1]) > 0.3f) pts[n++] = p;
          if (n >= 2) {
            float c0[4] = {q.c[0], q.c[1], q.c[2], 0}, c1[4] = {q.c[0], q.c[1], q.c[2], k * 0.9f};
            ribbon(gFx, pts, n, 0.1f, q.size * 0.45f, c0, c1, true);
          }
        }
        beam(gFx, p - q.v * 0.012f, p, q.size * 0.5f, q.c[0], q.c[1], q.c[2], k * 1.5f);
        break;
      }
      case PT_SMOKE: sprite(gFx, p, q.size, q.c[0], q.c[1], q.c[2], k * 0.5f); break;
      case PT_PLUS: {  // a camera-facing plus sign: two crossed bars; it shrinks away to nothing over its last 0.4 s
        float s = clampf(q.life / 0.4f, 0, 1);
        s = s * s * (3 - 2 * s);
        float h = q.size * 1.6f * s, w = q.size * 0.55f * s;
        if (h < 0.05f) break;
        beam(gFx, p - gCamR * h, p + gCamR * h, w, q.c[0], q.c[1], q.c[2], 1.3f);
        beam(gFx, p - gCamU * h, p + gCamU * h, w, q.c[0], q.c[1], q.c[2], 1.3f);
        break;
      }
      case PT_FLASH: sprite(gFx, p, q.size * (1.4f - k * 0.6f), q.c[0], q.c[1], q.c[2], k * 1.6f); break;
      case PT_DOT: sprite(gFx, p, q.size * (1 + (1 - k) * 2), q.c[0], q.c[1], q.c[2], k * 0.9f); break;
      // blood (goochie): keeps the random on-screen angle it was born with (no spinning), no dissolve; full size,
      // then after a short delay it shrinks out fast (its last BLOOD_SHRINK seconds). A tapered solid trail in
      // the same red runs back through where it has been.
      case PT_BLOOD: case PT_BLOODS: {
        const float BLOOD_SHRINK = 0.14f;
        float sk = clampf(q.life / BLOOD_SHRINK, 0, 1);
        sk = sk * sk * (3 - 2 * sk);
        float half = q.size * sk;
        if (half <= 0.02f) break;
        if (q.nh >= 1) {
          V3 pts[BLOOD_TRAIL_N + 1];
          int n = 0;
          pts[n++] = p;
          // at most ~2.5 drop sizes long (goochie: with the trail as thick as the drop, a longer one read as a rod):
          // cut the last point short where the length runs out
          float left = q.size * 3.5f;
          for (int h = 0; h < q.nh && left > 0; h++) {
            V3 d = q.hist[h] - pts[n - 1];
            float L = len(d);
            if (L <= 0.05f) continue;
            if (L > left) { V3 e = pts[n - 1] + d * (left / L); pts[n++] = e; break; }
            pts[n++] = q.hist[h]; left -= L;
          }
          float col[4] = {q.c[0], q.c[2], -1, -6.0f}, tip[4] = {q.c[0], q.c[2], -1, -6.0f};
          // goochie: the trail is as thick as the drop all the way (no taper to a point), so the blood reads as a
          // falling drop / streak instead of a ball with a thin tail
          // (goochie: but the end still tapers: it starts as thick as the drop and narrows to a point)
          if (n >= 2) ribbon(gFx, pts, n, half * 0.75f, 0, col, tip);
        }
        bloodQuad(p, q, half, q.c[2] * 6.283f, gCamR, 1, 0, 0);
        break;
      }
      case PT_GIB: {
        float c[4] = {q.c[0], q.c[1], q.c[2], 1};
        boxM(gW, p - V3{q.size, q.size, q.size}, p + V3{q.size, q.size, q.size}, c, MAT_SKIN);
        break;
      }
    }
  }
  for (auto& t : gTrails) {
    float k = t.life / t.max;
    if (t.solid) {
      // opaque: the coloured beam with its white core, thinning away instead of fading
      float s = sqrtf(k);
      V3 ab[2] = {t.a, t.b};
      float cc[4] = {t.c[0], t.c[1], t.c[2], 1}, wc[4] = {1, 1, 1, 1};
      ribbonSolid(ab, 2, (t.w * 1.2f + 0.8f) * s, wc);  // white outline behind it
      ribbonSolid(ab, 2, t.w * 1.2f * s, cc, 0.3f);
      ribbonSolid(ab, 2, t.w * 0.4f * s, wc, 0.6f);
      continue;
    }
    beam(gFx, t.a, t.b, t.w * (1 + (1 - k) * 2), t.c[0], t.c[1], t.c[2], k * 1.4f);
    beam(gFx, t.a, t.b, t.w * 0.35f, 1, 1, 1, k * 1.2f);
  }
}

// crackling lightning from a to b
static void laserBeam(std::vector<Vtx>& v, V3 a, V3 b, const float* tc) {
  V3 d = b - a;
  float L = len(d);
  int n = (int)(L / 40) + 2;
  V3 r = norm(cross(d, V3{0, 0, 1}));
  if (len(r) < 0.5f) r = {1, 0, 0};
  V3 u = norm(cross(r, d));
  // the whole bolt is one jointed ribbon (glow + white core), so the kinks never open gaps
  static std::vector<V3> pts;
  pts.assign(1, a);
  for (int i = 1; i <= n; i++) {
    float t = (float)i / n;
    float amp = i == n ? 0 : 5.0f * sinf(t * PI);
    pts.push_back(a + d * t + r * (frand2() * amp) + u * (frand2() * amp));
  }
  // solid (opaque), not additive: the bolt in the shooter's team colour with a white core drawn over it
  // see-through: additive glow ribbons in the effects pass (no depth written, so no outlines), a wide team-coloured
  // glow and a thin white-hot core
  float glow[4] = {tc[0], tc[1], tc[2], 1.3f}, core[4] = {1, 1, 1, 1.0f};
  ribbon(v, pts.data(), (int)pts.size(), 4.0f, 4.0f, glow, glow, true);
  ribbon(v, pts.data(), (int)pts.size(), 1.0f, 1.0f, core, core, true);
  sprite(v, b, 14 + frand() * 6, tc[0], tc[1], tc[2], 0.8f);
}
