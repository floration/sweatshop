// Game state and simulation. Singleplayer runs the same code as a host with nobody connected:
//  - the host owns the world (enemies, their AI and shots, portals, dungeons) and tells clients what happens;
//  - every player owns their own character: they move, shoot, take damage and roll their own loot locally,
//    and report hits on enemies to the host. Loot is personal, so nothing about items is ever networked.
#pragma once
#include "world.h"
#include "net.h"
#include "audio.h"

static const int MAXZ = 64, MAXP = 8, VAULT_N = 30, INV_N = 8, MAXLV = 20;

struct Bullet {
  V2 p, base, v; float life, maxLife, dmg, r, t, curve, wamp, wph, stun;
  uint8_t fx, kind, slow, back;  // kind 0 enemy, 1 mine, 2 cosmetic
  Col col; int hits[8]; int nh;
};
struct Enemy {
  int id, type, zone; V2 p, home, wt, netA, netB; float netT, wtT;
  float hp, maxhp, at[3], t, stun, flash, spin, orb, chargeT, face, seen;
  V2 chargeDir; uint32_t contrib; bool dead;
};
struct Bag { V2 p; int zone; Item it[8]; float life; bool grave; };
struct Portal { int id; V2 p; int zone, destZone; V2 dest; int dtype; uint32_t seed; float life; int kind; float seen; };
struct Pop { V2 p; int zone; char s[40]; Col c; float t, size; };
struct Part { V2 p, v; float life, max, r; Col c; int zone; bool add; };
struct RPlayer {
  bool on; int zone; V2 p, a, b; float t, aim; int cls, level; float hpf; uint8_t flags, pet, wsub, wrar;
  char name[16]; float shootT, lastSeen; sockaddr_in addr; V2 petP;
};
struct Player {
  char name[16]; int cls, level, xp, totalXp; float hp, mp; short base[NSTAT];
  Item eq[4], inv[INV_N]; int hpPots, mpPots; Pet pet; int kills, bossKills; float fame; uint8_t hardcore, alive, pad[2];
};
struct SaveData {
  uint32_t magic, ver; float totalFame; int bestLevel, deaths; Item vault[VAULT_N];
  uint8_t hasChar, hasGrave, pad[2]; Player ch; uint32_t realmSeed; float gx, gy; Item grave[INV_N];
  float musVol, sfxVol; char lastIp[64]; uint8_t explored[REALM_N * REALM_N / 8];
};
struct Hit { uint16_t id; float dmg; uint8_t stun; };
struct Act { uint8_t type; float x, y, amt; };
enum { E_SHOT, E_DEATH, E_HEAL, E_BUFF, E_ANN };
struct NetEv { uint32_t seq; uint8_t type, b, c; int16_t zone; uint16_t a; float x, y, f; uint32_t mask; char txt[64]; double at; };
enum { ST_TITLE, ST_SELECT, ST_JOIN, ST_PLAY, ST_DEAD };
enum { NET_SOLO, NET_HOST, NET_CLIENT };
enum { PK_STATE = 1, PK_SNAP = 2, PK_BYE = 3 };

struct Input {
  V2 mouse; bool lDown, lClick, rClick, shift; V2 move;
  bool ability, hpPot, mpPot, interact, haven, mapToggle, esc, enter, back, tab;
  int num, wheel; char typed[32]; int ntyped;
};

struct Game {
  int state = ST_TITLE; float stateT = 0; double time = 0;
  int net = NET_SOLO, myId = 0;
  uint32_t realmSeed = 0;
  Map* maps[MAXZ] = {};
  std::vector<Enemy> en, spawnQ; int nextId = 1; bool respawnPending = false; float autosaveT = 30;
  std::vector<Bullet> eb, pb;
  std::vector<Bag> bags; std::vector<Portal> portals; std::vector<Pop> pops; std::vector<Part> parts;
  Player me; V2 pos{0, 0}; int zone = 0; float aim = 0;
  float fireT = 0, abilT = 0, cloakT = 0, berserkT = 0, berserkDmg = 0, slowT = 0, hurtT = 0, deadT = 0, walkT = 0;
  float regenHp = 0, regenMp = 0, fountainT = 0;
  V2 petP{0, 0}; float petT = 0, petT2 = 0;
  int st[NSTAT];
  RPlayer rp[MAXP];
  float zoom = 1; V2 cam{0, 0};
  SaveData sv;
  bool paused = false, showMap = false, vaultOpen = false;
  int pauseSel = 0; float eggConfirmT = 0; int eggConfirmSlot = -1;
  char announce[96] = ""; float announceT = 0;
  char zoneTitle[64] = ""; char zoneSub[64] = ""; float zoneTitleT = 0; int lastBiome = -1;
  char deathBy[48] = ""; float deathFame = 0; int deathLevel = 0;
  // host
  float spawnT = 0, emptyT[MAXZ] = {}; int realmBossKills = 0, nextZone = 2, nextPortalId = 1; uint32_t evSeq = 1;
  V2 zoneReturn[MAXZ];
  std::vector<NetEv> evs;
  // quest (nearest boss)
  bool questOn = false; V2 questP{0, 0}; int questType = 0;
  // client
  sockaddr_in hostAddr; float netT = 0, lastHostMsg = 0; bool connected = false; char joinIp[64] = "";
  char netMsg[128] = ""; float netMsgT = 0;
  std::vector<Hit> pendHits; std::vector<Act> pendActs;
  uint32_t seenEv[1024] = {};
  // select screen
  int selCls = 0; bool selHardcore = false; bool confirmAbandon = false; int joinAfterSelect = 0;
  char hostIps[200] = "";
};
static Game g;
static float g_W = 1600, g_H = 900;
static bool g_quit = false;

// ---------------- helpers ----------------
static inline Map* mapOf(int z) { return (z >= 0 && z < MAXZ) ? g.maps[z] : nullptr; }
static inline float panelW() { return std::min(g_W * 0.3f, 300.0f * g_H / 900.0f); }
static inline float viewW() { return g_W - panelW(); }
static inline float tileSize() { return g_H / 15.0f * g.zoom; }
static inline bool isAuth() { return g.net != NET_CLIENT; }
static void recalcStats() {
  int b[NSTAT] = {0};
  for (int k = 0; k < 4; k++) if (g.me.eq[k].kind) itemBonus(g.me.eq[k], b);
  for (int s = 0; s < NSTAT; s++) g.st[s] = g.me.base[s] + b[s];
  if (g.st[S_HP] < 1) g.st[S_HP] = 1;
}
static inline float maxHp() { return (float)g.st[S_HP]; }
static inline float maxMp() { return (float)g.st[S_MP]; }
static inline float attMult() { return (0.5f + g.st[S_ATT] / 50.0f) * (g.berserkT > 0 && g.berserkDmg > 0 ? 1.2f : 1.0f); }
static inline int xpNeed(int lv) { return 60 + 40 * lv + 12 * lv * lv; }
static inline bool hasUniq(const char* name) {
  for (int k = 0; k < 4; k++) if (g.me.eq[k].uniq && !strcmp(UNIQ[g.me.eq[k].uniq - 1].name, name)) return true;
  return false;
}
static inline bool hasLifesteal() {
  for (int k = 0; k < 4; k++) if (g.me.eq[k].uniq && (UNIQ[g.me.eq[k].uniq - 1].fx & FX_LIFESTEAL)) return true;
  return false;
}
static float moveSpeed() {
  float s = 4.0f + 5.6f * g.st[S_SPD] / 75.0f;
  if (g.berserkT > 0) s *= 1.25f;
  if (g.cloakT > 0 && hasUniq("Veil of Nothing")) s *= 1.2f;
  if (g.slowT > 0) s *= 0.5f;
  Map* m = mapOf(g.zone);
  if (m && m->tile((int)floorf(g.pos.x), (int)floorf(g.pos.y)) == T_WATER) s *= 0.7f;
  return s;
}
static float fireRate(const WeaponStats& w) {
  float r = (1.5f + 6.5f * g.st[S_DEX] / 75.0f) * w.rate * 0.75f;
  if (g.berserkT > 0) r *= 1.35f;
  return r;
}

static void pop(V2 p, int zone, const char* s, Col c, float size = 0.42f) {
  if (g.pops.size() > 200) g.pops.erase(g.pops.begin());
  Pop q; q.p = p; q.zone = zone; snprintf(q.s, sizeof q.s, "%s", s); q.c = c; q.t = 0; q.size = size;
  g.pops.push_back(q);
}
static void burst(V2 p, int zone, Col c, int n, float spd, float r = 0.08f, bool add = false) {
  for (int i = 0; i < n; i++) {
    Part q; q.p = p; q.v = angv(frand() * 2 * PI) * (spd * (0.3f + frand())); q.max = q.life = 0.3f + frand() * 0.5f;
    q.r = r * (0.6f + frand() * 0.8f); q.c = c; q.zone = zone; q.add = add;
    g.parts.push_back(q);
  }
}
static void announce(const char* s) { snprintf(g.announce, sizeof g.announce, "%s", s); g.announceT = 6; }
static void netMessage(const char* s) { snprintf(g.netMsg, sizeof g.netMsg, "%s", s); g.netMsgT = 5; }

// ---------------- save / load ----------------
static const uint32_t SAVE_MAGIC = 0x4E4C4552, SAVE_VER = 3;
static void saveGame() {
  g.sv.magic = SAVE_MAGIC; g.sv.ver = SAVE_VER;
  if (g.state == ST_PLAY || g.state == ST_DEAD) {
    if (g.me.alive && (g.state == ST_PLAY)) { g.sv.ch = g.me; g.sv.hasChar = 1; }
  }
  g.sv.musVol = g_musVol; g.sv.sfxVol = g_sfxVol;
  if (g.net != NET_CLIENT && g.maps[1] && g.maps[1]->seen.size() == (size_t)REALM_N * REALM_N && g.realmSeed == g.sv.realmSeed) {
    memset(g.sv.explored, 0, sizeof g.sv.explored);
    for (int i = 0; i < REALM_N * REALM_N; i++) if (g.maps[1]->seen[i]) g.sv.explored[i >> 3] |= (uint8_t)(1 << (i & 7));
  }
  FILE* f = fopen("realn.sav", "wb");
  if (!f) return;
  fwrite(&g.sv, sizeof g.sv, 1, f);
  fclose(f);
}
static void loadGame() {
  memset(&g.sv, 0, sizeof g.sv);
  FILE* f = fopen("realn.sav", "rb");
  bool ok = false;
  if (f) {
    SaveData tmp;
    if (fread(&tmp, sizeof tmp, 1, f) == 1 && tmp.magic == SAVE_MAGIC && tmp.ver == SAVE_VER) { g.sv = tmp; ok = true; }
    fclose(f);
  }
  if (!ok) { memset(&g.sv, 0, sizeof g.sv); g.sv.musVol = 0.55f; g.sv.sfxVol = 0.8f; strcpy(g.sv.lastIp, "127.0.0.1"); }
  if (!g.sv.realmSeed) g.sv.realmSeed = (GetTickCount() * 2654435761u) | 1;
  g_musVol = g.sv.musVol; g_sfxVol = g.sv.sfxVol;
  snprintf(g.joinIp, sizeof g.joinIp, "%s", g.sv.lastIp[0] ? g.sv.lastIp : "127.0.0.1");
}

// ---------------- character ----------------
static void newCharacter(int cls, bool hardcore) {
  Player& p = g.me;
  memset(&p, 0, sizeof p);
  char un[64] = "Hero"; DWORD un_n = sizeof un;
  if (!GetUserNameA(un, &un_n)) strcpy(un, "Hero");
  snprintf(p.name, sizeof p.name, "%.11s", un);
  p.cls = cls; p.level = 1; p.alive = 1; p.hardcore = hardcore;
  for (int s = 0; s < NSTAT; s++) p.base[s] = CLASSES[cls].base[s];
  p.eq[0] = makeStarter(K_WEAPON, cls);
  p.eq[1] = makeStarter(K_ABILITY, cls);
  p.eq[2] = makeStarter(K_ARMOR, CLASSES[cls].ar);
  p.hpPots = 2; p.mpPots = 1;
  Rng r(GetTickCount() ^ 0x5151);
  p.inv[0] = makeEgg(r, -1); p.inv[0].rar = R_COMMON; p.inv[0].sub = 0;
  recalcStats();
  p.hp = maxHp(); p.mp = maxMp();
}

// ---------------- events (host -> clients) ----------------
static NetEv& pushEv(uint8_t type, int zone, V2 p) {
  NetEv e = {}; e.seq = g.evSeq++; e.type = type; e.zone = (int16_t)zone; e.x = p.x; e.y = p.y; e.at = g.time;
  g.evs.push_back(e);
  if (g.evs.size() > 400) g.evs.erase(g.evs.begin(), g.evs.begin() + 100);
  return g.evs.back();
}
static void annAll(const char* s) {
  announce(s);
  if (g.net == NET_HOST) { NetEv& e = pushEv(E_ANN, -1, v2(0, 0)); snprintf(e.txt, sizeof e.txt, "%s", s); }
}

// ---------------- shots ----------------
static void spawnEnemyShot(int zone, V2 p, int type, int ai, float ang, uint16_t seed) {
  if (zone != g.zone || g.state != ST_PLAY) return;
  const EnemyDef& d = ED[type];
  const Atk& a = d.a[ai];
  float dmg = DMG_T[d.level] * a.dmg;
  Col bc = mixc(d.col, rgba(1, 1, 1), 0.3f);
  for (int k = 0; k < a.n; k++) {
    float an;
    if (a.pat == P_AIM) an = ang + (k - (a.n - 1) * 0.5f) * a.spread * PI / 180.0f;
    else if (a.pat == P_RAND) an = hashf(seed, k, 99) * 2 * PI;
    else an = ang + k * 2 * PI / a.n;
    Bullet b = {};
    V2 dir = angv(an);
    b.p = b.base = p + dir * (d.size * 0.35f);
    b.v = dir * a.spd; b.life = b.maxLife = a.range / a.spd; b.dmg = dmg;
    b.r = (a.fx & BF_BIG) ? 0.3f : (d.boss ? 0.2f : 0.16f);
    b.fx = a.fx; b.kind = 0; b.col = bc; b.slow = (a.fx & BF_SLOW) ? 1 : 0;
    b.curve = (a.fx & BF_CURVE) ? ((k & 1) ? 1.1f : -1.1f) : 0;
    b.wamp = (a.fx & BF_WAVE) ? 0.4f : 0; b.wph = (k & 1) ? PI : 0;
    b.hits[0] = type;  // remember the shooter for the death screen
    g.eb.push_back(b);
  }
}
static void fireHost(Enemy& e, int ai, float ang) {
  uint16_t seed = (uint16_t)irand(65536);
  spawnEnemyShot(e.zone, e.p, e.type, ai, ang, seed);
  if (g.net == NET_HOST) {
    NetEv& ev = pushEv(E_SHOT, e.zone, e.p);
    ev.a = seed; ev.b = (uint8_t)e.type; ev.c = (uint8_t)ai; ev.f = ang;
  }
}
static void playerShot(V2 from, float ang, const WeaponStats& w, float dmg, uint8_t kind, Col c, int k, float stun = 0) {
  Bullet b = {};
  V2 dir = angv(ang);
  b.p = b.base = from + dir * 0.3f; b.v = dir * w.speed; b.life = b.maxLife = w.range / w.speed;
  b.dmg = dmg; b.r = w.size; b.fx = (uint8_t)w.fx; b.kind = kind; b.col = c; b.stun = stun;
  b.wamp = (w.fx & FX_WAVE) ? 0.35f : 0; b.wph = (k & 1) ? PI : 0;
  g.pb.push_back(b);
}
static Col weaponCol(int sub, int rar) {
  static const Col WC[NWT] = {rgba(.85f, .9f, 1), rgba(.95f, .85f, .55f), rgba(.75f, .5f, 1), rgba(.9f, .95f, .95f), rgba(1, .95f, .6f), rgba(1, .7f, .5f)};
  return mixc(WC[sub % NWT], RCOL[rar % NRAR], rar >= R_RARE ? 0.45f : 0.15f);
}
static void fireWeapon(V2 from, float aim, const Item& wpn, uint8_t kind, float attm) {
  WeaponStats w = weaponStats(wpn);
  Col c = weaponCol(wpn.sub, wpn.rar);
  for (int k = 0; k < w.shots; k++) {
    float an = aim + (k - (w.shots - 1) * 0.5f) * w.spread * PI / 180.0f;
    float dmg = frange(w.dmin, w.dmax) * attm;
    V2 off = {0, 0};
    if (wpn.sub == WT_STAFF && w.shots == 2) { an = aim; off = angv(aim + PI / 2) * (k ? 0.12f : -0.12f); }
    playerShot(from + off, an, w, dmg, kind, c, k);
  }
}

// ---------------- enemies (host side) ----------------
static Enemy* spawnEnemy(int zone, int type, V2 p) {
  Enemy e = {};
  e.id = g.nextId++; if (g.nextId > 60000) g.nextId = 1;
  e.type = type; e.zone = zone; e.p = e.home = e.wt = e.netA = e.netB = p;
  e.maxhp = e.hp = enemyMaxHp(type);
  for (int i = 0; i < 3; i++) e.at[i] = ED[type].a[i].cd * (0.5f + frand());
  e.chargeT = 2 + frand(); e.orb = frand() * 2 * PI; e.spin = frand() * 2 * PI;
  g.spawnQ.push_back(e);  // merged at a safe point (spawns can happen while g.en is being iterated)
  return &g.spawnQ.back();
}
static void flushSpawns() {
  for (auto& e : g.spawnQ) g.en.push_back(e);
  g.spawnQ.clear();
}
static int allocZone() {
  for (int k = 0; k < MAXZ - 2; k++) {
    int z = g.nextZone++;
    if (g.nextZone >= MAXZ) g.nextZone = 2;
    if (!g.maps[z]) return z;
  }
  return -1;
}
static Portal* addPortal(V2 p, int zone, int destZone, V2 dest, int dtype, uint32_t seed, float life, int kind) {
  Portal po = {}; po.id = g.nextPortalId++; po.p = p; po.zone = zone; po.destZone = destZone; po.dest = dest;
  po.dtype = dtype; po.seed = seed; po.life = life; po.kind = kind;
  g.portals.push_back(po);
  return &g.portals.back();
}
static void openDungeon(int dtype, V2 at, int fromZone) {
  int z = allocZone();
  if (z < 0) return;
  uint32_t seed = xs32(g_rng) | 1;
  g.maps[z] = new Map();
  genDungeon(*g.maps[z], dtype, seed);
  g.zoneReturn[z] = at; g.emptyT[z] = 0;
  Rng r(seed ^ 0x77);
  for (V2 p : g.maps[z]->spawns) spawnEnemy(z, randomOfGroup(10 + dtype, &r), p);
  spawnEnemy(z, bossOfGroup(10 + dtype), g.maps[z]->boss);
  addPortal(at, fromZone, z, g.maps[z]->spawn, dtype, seed, 45, 0);
}

static void gainXp(int x);
static void rollLoot(int type, V2 p, int zone);
static void onDeathEvent(int zone, int id, int type, V2 p, uint32_t mask) {
  for (auto& e : g.en) if ((e.id & 0xFFFF) == id && e.zone == zone) e.dead = true;  // removed at a safe point
  if (zone != g.zone) return;
  const EnemyDef& d = ED[type];
  burst(p, zone, d.col, d.boss ? 60 : 14, d.boss ? 7 : 4, d.boss ? 0.14f : 0.09f);
  if (d.boss) burst(p, zone, rgba(1, .9f, .6f), 30, 9, 0.08f, true);
  sfx(d.boss ? 90 : 220, d.boss ? 30 : 70, d.boss ? 0.9f : 0.25f, d.boss ? 0.5f : 0.22f, W_NOISE);
  if (!g.me.alive || g.state != ST_PLAY) return;
  bool contrib = (mask >> g.myId) & 1;
  bool nearby = len(p - g.pos) < 15;
  if (contrib || nearby) {
    gainXp(enemyXp(type));
    if (g.me.pet.has) {
      Pet& pt = g.me.pet;
      if (pt.level < PET_MAXLV[pt.rar]) { pt.xp += enemyXp(type) * 0.15f; while (pt.level < PET_MAXLV[pt.rar] && pt.xp >= petXpNeed(pt.level)) { pt.xp -= petXpNeed(pt.level); pt.level++; pop(g.petP, g.zone, "PET LEVEL UP", PET_COL[pt.species], 0.4f); } }
    }
  }
  if (contrib) {
    g.me.kills++;
    if (d.boss) {
      g.me.bossKills++;
      float fm = d.boss == 3 ? 60.0f : (d.level + 1) * (d.boss == 2 ? 4.0f : 3.0f);
      if (g.me.hardcore) fm *= 2;
      g.me.fame += fm; g.sv.totalFame += fm;
      char b[64]; snprintf(b, sizeof b, "+%d fame", (int)fm);
      pop(p + v2(0, -1), zone, b, rgba(1, .8f, .3f), 0.5f);
    }
    rollLoot(type, p, zone);
  }
}
static void killEnemy(Enemy& e) {
  if (e.dead) return;
  e.dead = true;
  const EnemyDef& d = ED[e.type];
  int id = e.id & 0xFFFF, type = e.type, zone = e.zone; V2 p = e.p; uint32_t mask = e.contrib;
  if (g.net == NET_HOST) { NetEv& ev = pushEv(E_DEATH, zone, p); ev.a = (uint16_t)id; ev.b = (uint8_t)type; ev.mask = mask; }
  if (d.boss == 1) {
    int grp = d.group;
    openDungeon(dungeonForBiome(grp), p, zone);
    char b[96]; snprintf(b, sizeof b, "%s has fallen! A portal to the %s opens.", d.name, DUNGEON_NAME[dungeonForBiome(grp)]);
    annAll(b);
    if (++g.realmBossKills >= 6) {
      bool alive = false;
      for (auto& o : g.en) if (o.type == EVENT_BOSS && !o.dead) alive = true;
      if (!alive && g.maps[1]) {
        g.realmBossKills = 0;
        spawnEnemy(1, EVENT_BOSS, g.maps[1]->center);
        annAll("THE HOLLOW SUN rises over the Ashlands summit!");
      }
    }
  } else if (d.boss == 2) {
    addPortal(p, zone, 1, g.zoneReturn[zone], 0, 0, 1e9f, 1);
    char b[96]; snprintf(b, sizeof b, "%s is defeated! The way out is open.", d.name);
    annAll(b);
  } else if (d.boss == 3) {
    openDungeon(DG_MAGMA, p, zone);
    annAll("The Hollow Sun is extinguished! The Magma Core lies open.");
  }
  onDeathEvent(zone, id, type, p, mask);
}
static void applyDamage(Enemy& e, float dmg, int pid, float stun) {
  if (e.dead) return;
  e.hp -= dmg; e.contrib |= 1u << pid;
  if (stun > 0 && !ED[e.type].boss) e.stun = std::max(e.stun, stun);
  else if (stun > 0) e.stun = std::max(e.stun, stun * 0.3f);
  if (e.hp <= 0) killEnemy(e);
}

struct Target { V2 p; int zone; };
static int gatherTargets(Target* t) {
  int n = 0;
  if (g.state == ST_PLAY && g.me.alive && g.cloakT <= 0) t[n++] = {g.pos, g.zone};
  for (int i = 1; i < MAXP; i++)
    if (g.rp[i].on && !(g.rp[i].flags & 2) && !(g.rp[i].flags & 4)) t[n++] = {g.rp[i].b, g.rp[i].zone};
  return n;
}

static void updateEnemiesHost(float dt) {
  flushSpawns();
  Target tg[MAXP + 1]; int nt = gatherTargets(tg);
  for (size_t i = 0; i < g.en.size(); i++) {
    Enemy& e = g.en[i];
    if (e.dead) continue;
    Map* m = mapOf(e.zone);
    if (!m) { e.dead = true; continue; }
    const EnemyDef& d = ED[e.type];
    e.t += dt; e.flash -= dt; e.stun -= dt;
    int ti = -1; float bd = d.aggro * d.aggro;
    for (int k = 0; k < nt; k++) {
      if (tg[k].zone != e.zone) continue;
      float dd = len2(tg[k].p - e.p);
      if (dd < bd) { bd = dd; ti = k; }
    }
    bool has = ti >= 0;
    V2 tp = has ? tg[ti].p : e.p;
    float dist = sqrtf(bd);
    bool rage = d.boss && e.hp < e.maxhp * 0.5f;
    float spd = d.spd * (rage ? 1.2f : 1.0f) * (e.stun > 0 ? 0.3f : 1.0f);
    V2 mv = {0, 0};
    bool wander = !has;
    switch (d.ai) {
      case AI_WANDER: if (has && dist > 5) mv = norm(tp - e.p) * spd * 0.6f; else wander = true; break;
      case AI_CHASE:
        if (has) {
          float keep = d.boss ? 4.5f : 3.2f;
          if (dist > keep) mv = norm(tp - e.p) * spd;
          else if (dist < keep - 1.2f) mv = norm(e.p - tp) * spd * 0.5f;
        }
        break;
      case AI_ORBIT:
        if (has) {
          float R = d.boss ? 5.5f : 4.0f;
          e.orb += (spd / R) * dt * ((e.id & 1) ? 1 : -1);
          V2 want = tp + angv(e.orb) * R;
          mv = norm(want - e.p) * spd;
        }
        break;
      case AI_STILL: wander = false; break;
      case AI_CHARGE:
        if (has) {
          float before = e.chargeT;
          e.chargeT -= dt;
          if (before > 0.6f && e.chargeT <= 0.6f) e.chargeDir = norm(tp - e.p);
          if (e.chargeT > 0.6f) mv = norm(tp - e.p) * spd * 0.45f;
          else if (e.chargeT > 0) mv = e.chargeDir * spd * 3.0f;
          else e.chargeT = 2.2f + frand();
        }
        break;
    }
    if (d.ai == AI_STILL) wander = false;
    if (wander) {
      if (len2(e.wt - e.p) < 0.1f || e.t > e.wtT) { e.wt = e.home + angv(frand() * 2 * PI) * frange(1, 5); e.wtT = e.t + 4; }
      mv = norm(e.wt - e.p) * spd * 0.4f;
    }
    // leash dungeon and boss monsters to their home
    if (len2(e.p - e.home) > 22 * 22 && (d.boss || m->kind == Z_DUNGEON)) mv = norm(e.home - e.p) * spd;
    if (mv.x != 0 || mv.y != 0) {
      V2 np = moveCollide(*m, e.p, mv * dt, d.size * 0.4f);
      int tt = m->tile((int)floorf(np.x), (int)floorf(np.y));
      if (m->kind == Z_REALM && (tt == T_LAVA || (tt == T_WATER && !d.boss && d.shape != SH_BIRD && d.shape != SH_WISP))) np = e.p;
      if (len2(np - e.p) < 1e-6f) { e.wt = e.home + angv(frand() * 2 * PI) * 3; e.wtT = e.t + 3; }
      e.p = np;
    }
    e.face = has ? angOf(tp - e.p) : (mv.x || mv.y ? angOf(mv) : e.face);
    if (has && e.stun <= 0) {
      for (int a = 0; a < 3; a++) {
        const Atk& at = d.a[a];
        if (!at.n) continue;
        if (at.phase && !rage) continue;
        e.at[a] -= dt * (rage ? 1.3f : 1.0f);
        if (e.at[a] <= 0) {
          e.at[a] += at.cd;
          if (dist > at.range + 2.5f) continue;
          float ang;
          if (at.pat == P_AIM) ang = angOf(tp - e.p);
          else if (at.pat == P_SPIRAL) { e.spin += ((e.id & 1) ? 0.33f : -0.33f); ang = e.spin; }
          else ang = frand() * 2 * PI;
          fireHost(e, a, ang);
        }
      }
    }
  }
  g.en.erase(std::remove_if(g.en.begin(), g.en.end(), [](const Enemy& e) { return e.dead; }), g.en.end());
}

static void spawnerHost(float dt) {
  Map* m = mapOf(1);
  if (!m) return;
  g.spawnT -= dt;
  if (g.spawnT > 0) return;
  g.spawnT = 0.5f;
  V2 pl[MAXP + 1]; int np = 0;
  if (g.state == ST_PLAY && g.me.alive && g.zone == 1) pl[np++] = g.pos;
  for (int i = 1; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == 1) pl[np++] = g.rp[i].b;
  // despawn far away monsters
  for (auto& e : g.en) {
    if (e.zone != 1) continue;
    float best = 1e9f;
    for (int k = 0; k < np; k++) best = std::min(best, len2(pl[k] - e.p));
    if (ED[e.type].boss == 3) continue;  // the world event waits for you
    float lim = ED[e.type].boss ? 90.0f : 38.0f;
    if (best > lim * lim) e.dead = true;
  }
  g.en.erase(std::remove_if(g.en.begin(), g.en.end(), [](const Enemy& e) { return e.dead; }), g.en.end());
  int bosses = 0;
  for (auto& e : g.en) if (e.zone == 1 && ED[e.type].boss) bosses++;
  for (int k = 0; k < np; k++) {
    int cnt = 0;
    for (auto& e : g.en) if (e.zone == 1 && len2(e.p - pl[k]) < 26 * 26) cnt++;
    if (cnt >= 13) continue;
    V2 p = pl[k] + angv(frand() * 2 * PI) * frange(14, 22);
    int tx = (int)floorf(p.x), ty = (int)floorf(p.y);
    int tt = m->tile(tx, ty);
    if (tt == T_DEEP || tt == T_WATER || tt == T_LAVA || tt == T_VOID || blockedAt(*m, p, 0.5f)) continue;
    if (len2(p - m->spawn) < 12 * 12) continue;
    int bi = m->biome(tx, ty);
    if (bosses < 7 && frand() < 0.035f) {
      int bt = bossOfGroup(bi);
      bool close = false;
      for (auto& e : g.en) if (e.type == bt && len2(e.p - p) < 70 * 70) close = true;
      if (!close) { spawnEnemy(1, bt, p); bosses++; continue; }
    }
    int gs = 1 + irand(3) + (bi >= 4 ? 1 : 0);
    int type = randomOfGroup(bi);
    for (int j = 0; j < gs; j++) {
      V2 q = p + v2(frange(-1.5f, 1.5f), frange(-1.5f, 1.5f));
      if (!blockedAt(*m, q, 0.4f)) spawnEnemy(1, irand(3) == 0 ? randomOfGroup(bi) : type, q);
    }
  }
}

static void zonesHost(float dt) {
  for (int z = 2; z < MAXZ; z++) {
    if (!g.maps[z]) continue;
    bool occ = g.zone == z && g.state == ST_PLAY;
    for (int i = 1; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == z) occ = true;
    bool linked = false;
    for (auto& p : g.portals) if (p.destZone == z && p.zone != z) linked = true;
    if (occ || linked) { g.emptyT[z] = 0; continue; }
    g.emptyT[z] += dt;
    if (g.emptyT[z] > 20) {
      delete g.maps[z]; g.maps[z] = nullptr;
      for (auto& e : g.en) if (e.zone == z) e.dead = true;
      g.portals.erase(std::remove_if(g.portals.begin(), g.portals.end(), [z](const Portal& p) { return p.zone == z; }), g.portals.end());
    }
  }
  for (auto& p : g.portals) p.life -= dt;
  g.portals.erase(std::remove_if(g.portals.begin(), g.portals.end(), [](const Portal& p) { return p.life <= 0; }), g.portals.end());
  // quest: nearest boss in my zone
  g.questOn = false;
  float best = 1e18f;
  for (auto& e : g.en)
    if (e.zone == g.zone && ED[e.type].boss) {
      float d = len2(e.p - g.pos);
      if (d < best) { best = d; g.questOn = true; g.questP = e.p; g.questType = e.type; }
    }
}

// ---------------- loot ----------------
static void addBag(V2 p, int zone, const Item* items, int n, float life, bool grave = false) {
  Bag b = {}; b.p = p; b.zone = zone; b.life = life; b.grave = grave;
  for (int i = 0; i < n && i < 8; i++) b.it[i] = items[i];
  g.bags.push_back(b);
}
static void rollLoot(int type, V2 p, int zone) {
  const EnemyDef& d = ED[type];
  Rng r(xs32(g_rng));
  float lv = d.level * 1.25f + (d.boss ? 1.5f : 0) + (d.boss == 2 ? 1.0f : 0) + (d.boss == 3 ? 2.5f : 0);
  int cls = g.me.cls;
  Item it[16]; int n = 0;
  if (!d.boss) {
    if (r.f() < 0.2f) it[n++] = rollItem(r, lv, 0, cls);
    if (r.f() < 0.07f) it[n++] = makeStarter(K_HPPOT, 0);
    if (r.f() < 0.05f) it[n++] = makeStarter(K_MPPOT, 0);
  } else {
    int k = 2 + d.level / 3 + (d.boss >= 2 ? 1 : 0) + (d.boss == 3 ? 2 : 0);
    for (int i = 0; i < k; i++) it[n++] = rollItem(r, lv, d.boss, cls);
    it[n++] = makeStarter(K_HPPOT, 0);
    if (r.f() < 0.6f) it[n++] = makeStarter(K_MPPOT, 0);
    int pots = d.boss == 1 ? (r.f() < 0.3f + d.level * 0.07f ? 1 : 0) : d.boss == 2 ? 2 : 3;
    for (int i = 0; i < pots; i++) it[n++] = makeStatPot(r.i(NSTAT));
    float egg = d.boss == 1 ? 0.12f : d.boss == 2 ? 0.25f : 0.5f;
    if (r.f() < egg) it[n++] = makeEgg(r, d.boss);
  }
  if (!n) return;
  int best = 0;
  for (int i = 0; i < n; i++) if (it[i].kind <= K_RING) best = std::max(best, (int)it[i].rar);
  for (int s = 0; s < n; s += 8) {
    V2 q = p + v2(frange(-0.3f, 0.3f), frange(-0.3f, 0.3f)) + v2((float)(s / 8), 0);
    addBag(q, zone, it + s, std::min(8, n - s), 90);
  }
  if (best >= R_LEGEND) { sfx(523, 523, 1.4f, 0.25f, W_SINE); sfx(784, 784, 1.6f, 0.2f, W_SINE, 0.1f); sfx(1046, 1046, 1.8f, 0.18f, W_SINE, 0.2f); announce("A LEGENDARY item dropped!"); }
  else if (best >= R_EPIC) { sfx(660, 990, 0.6f, 0.18f, W_SINE); }
  else if (best >= R_RARE) sfx(880, 880, 0.25f, 0.1f, W_SINE);
}

// ---------------- player ----------------
static void levelUp() {
  Player& p = g.me;
  p.level++;
  const ClassDef& c = CLASSES[p.cls];
  for (int s = 0; s < NSTAT; s++) {
    int add;
    if (s == S_HP) add = c.gain[s] + irand(11) - 5;
    else if (s == S_MP) add = c.gain[s] + irand(5) - 2;
    else add = c.gain[s] ? 1 + irand(2) : irand(2);
    p.base[s] = (short)std::min((int)c.cap[s], p.base[s] + add);
  }
  recalcStats();
  p.hp = maxHp(); p.mp = maxMp();
  pop(g.pos + v2(0, -1), g.zone, "LEVEL UP!", rgba(.5f, 1, .5f), 0.6f);
  burst(g.pos, g.zone, rgba(.5f, 1, .6f), 40, 5, 0.08f, true);
  sfx(392, 392, 0.3f, 0.2f, W_TRI); sfx(523, 523, 0.4f, 0.2f, W_TRI, 0.08f); sfx(784, 784, 0.7f, 0.2f, W_TRI, 0.16f);
  if (p.level > g.sv.bestLevel) g.sv.bestLevel = p.level;
}
static void gainXp(int x) {
  Player& p = g.me;
  p.totalXp += x;
  if (p.level >= MAXLV) {
    float fm = x * 0.005f * (p.hardcore ? 2 : 1);
    p.fame += fm; g.sv.totalFame += fm;
    return;
  }
  p.xp += x;
  while (p.level < MAXLV && p.xp >= xpNeed(p.level)) { p.xp -= xpNeed(p.level); levelUp(); }
  if (p.level >= MAXLV) p.xp = 0;
}
static void playerDie(const char* by) {
  Player& p = g.me;
  sfx(300, 40, 1.4f, 0.5f, W_SAW); sfx(200, 30, 1.6f, 0.4f, W_NOISE);
  burst(g.pos, g.zone, CLASSES[p.cls].body, 50, 6, 0.1f);
  snprintf(g.deathBy, sizeof g.deathBy, "%s", by);
  g.sv.deaths++;
  if (p.hardcore) {
    float fm = p.totalXp * 0.01f + p.bossKills * 4.0f;
    p.fame += fm; g.sv.totalFame += fm;
    g.deathFame = p.fame; g.deathLevel = p.level;
    p.alive = 0; g.sv.hasChar = 0;
    g.state = ST_DEAD; g.stateT = 0;
    saveGame();
    return;
  }
  // normal mode: your pack stays in a grave in the realm, you wake up in the Haven
  int n = 0; Item items[INV_N] = {};
  for (int i = 0; i < INV_N; i++) if (p.inv[i].kind) { items[n++] = p.inv[i]; p.inv[i] = Item{}; }
  V2 gp = (g.zone == 1) ? g.pos : (g.maps[1] ? g.maps[1]->spawn + v2(2, 0) : v2(0, 0));
  if (n) {
    g.sv.hasGrave = 1; g.sv.gx = gp.x; g.sv.gy = gp.y;
    memset(g.sv.grave, 0, sizeof g.sv.grave);
    for (int i = 0; i < n; i++) g.sv.grave[i] = items[i];
    for (size_t i = 0; i < g.bags.size(); i++) if (g.bags[i].grave) { g.bags.erase(g.bags.begin() + i); break; }
    addBag(gp, 1, items, n, 1e9f, true);
  }
  p.xp = (int)(p.xp * 0.75f);
  g.deadT = 3;
  char b[96]; snprintf(b, sizeof b, "Slain by %s. %s", by, n ? "Your pack lies in a grave in the Realm." : "");
  announce(b);
}

static void enterZone(int z, V2 at);
static void hurtPlayer(float raw, bool slow, const char* by) {
  if (!g.me.alive || g.deadT > 0 || g.state != ST_PLAY || g.respawnPending) return;
  float dmg = raw - g.st[S_DEF];
  if (dmg < raw * 0.15f) dmg = raw * 0.15f;
  g.me.hp -= dmg; g.hurtT = 0.25f;
  if (slow) g.slowT = 1.5f;
  char b[16]; snprintf(b, sizeof b, "-%d", (int)(dmg + 0.5f));
  pop(g.pos + v2(frange(-0.2f, 0.2f), -0.6f), g.zone, b, rgba(1, .3f, .3f), 0.4f);
  sfx(160, 90, 0.12f, 0.2f, W_SQUARE);
  if (g.me.hp <= 0) {
    g.me.hp = 0;
    playerDie(by);
    if (!g.me.hardcore) g.respawnPending = true;  // can't switch zones while bullets are being iterated
  }
}

static void drinkHp() {
  if (g.me.hpPots <= 0 || g.me.hp >= maxHp()) return;
  g.me.hpPots--; g.me.hp = std::min(maxHp(), g.me.hp + 100 + maxHp() * 0.05f);
  pop(g.pos + v2(0, -0.8f), g.zone, "+HP", rgba(.4f, 1, .4f)); sfx(500, 900, 0.25f, 0.15f, W_SINE);
}
static void drinkMp() {
  if (g.me.mpPots <= 0 || g.me.mp >= maxMp()) return;
  g.me.mpPots--; g.me.mp = std::min(maxMp(), g.me.mp + 100);
  pop(g.pos + v2(0, -0.8f), g.zone, "+MP", rgba(.4f, .6f, 1)); sfx(400, 800, 0.25f, 0.15f, W_SINE);
}
static void healMe(float amt, bool show = true) {
  if (!g.me.alive) return;
  float before = g.me.hp;
  g.me.hp = std::min(maxHp(), g.me.hp + amt);
  if (show && g.me.hp - before >= 1) { char b[16]; snprintf(b, sizeof b, "+%d", (int)(g.me.hp - before)); pop(g.pos + v2(0, -0.7f), g.zone, b, rgba(.4f, 1, .5f), 0.38f); }
}

static void sendAct(uint8_t type, V2 p, float amt) {
  if (g.net == NET_CLIENT) g.pendActs.push_back({type, p.x, p.y, amt});
  else if (g.net == NET_HOST) { NetEv& e = pushEv(type == 0 ? E_HEAL : E_BUFF, g.zone, p); e.f = amt; e.b = (uint8_t)g.myId; }
}
static void useAbility(V2 target) {
  Item& ab = g.me.eq[1];
  if (!ab.kind || g.abilT > 0) return;
  float cost = abilityCost(ab);
  if (g.me.mp < cost) { pop(g.pos + v2(0, -0.8f), g.zone, "Not enough MP", rgba(.5f, .6f, 1), 0.34f); g.abilT = 0.3f; return; }
  g.me.mp -= cost; g.abilT = 0.5f;
  float t = ab.tier;
  bool un = ab.uniq != 0;
  float attm = attMult();
  Col c = mixc(weaponCol(ab.sub, ab.rar), rgba(1, 1, 1), 0.3f);
  switch (ab.sub) {
    case 0: {  // shield bash
      int n = un ? 12 : 8;
      WeaponStats w = {}; w.speed = 12; w.range = 3.2f; w.size = 0.2f; w.fx = FX_PIERCE;
      for (int k = 0; k < n; k++) {
        float an = g.aim + (k - (n - 1) * 0.5f) * (70.0f / (n - 1)) * PI / 180;
        playerShot(g.pos, an, w, (40 + 20 * t) * attm, 1, c, k, 1.5f + 0.25f * t);
      }
      if (un) healMe(60);
      sfx(120, 60, 0.3f, 0.35f, W_NOISE); sfx(200, 100, 0.2f, 0.2f, W_SQUARE);
      break;
    }
    case 1: {  // quiver
      int n = un ? 3 : 1;
      WeaponStats w = {}; w.speed = 16; w.range = 9; w.size = 0.3f; w.fx = FX_PIERCE;
      for (int k = 0; k < n; k++) playerShot(g.pos, g.aim + (k - (n - 1) * 0.5f) * 0.14f, w, (90 + 45 * t) * attm, 1, c, k);
      sfx(900, 300, 0.25f, 0.25f, W_SAW);
      break;
    }
    case 2: {  // spellbook burst
      V2 d = target - g.pos;
      if (len(d) > 8) d = norm(d) * 8;
      V2 at = g.pos + d;
      Map* m = mapOf(g.zone);
      if (m && blockedAt(*m, at, 0.1f)) at = g.pos;
      int n = un ? 32 : 20;
      WeaponStats w = {}; w.speed = 10; w.range = 3.5f; w.size = 0.18f; w.fx = FX_PIERCE;
      for (int k = 0; k < n; k++) playerShot(at - angv(k * 2 * PI / n) * 0.3f, k * 2 * PI / n, w, (35 + 16 * t) * attm, 1, c, k);
      burst(at, g.zone, c, 20, 4, 0.1f, true);
      sfx(700, 1400, 0.3f, 0.2f, W_SINE); sfx(300, 1200, 0.4f, 0.12f, W_SAW);
      break;
    }
    case 3:  // cloak
      g.cloakT = 3 + 0.5f * t + (un ? 2 : 0);
      sfx(600, 200, 0.5f, 0.15f, W_SINE);
      break;
    case 4: {  // tome
      float amt = (70 + 35 * t) * (un ? 1.5f : 1.0f);
      healMe(amt);
      sendAct(0, g.pos, amt);
      burst(g.pos, g.zone, rgba(.5f, 1, .6f), 30, 5, 0.09f, true);
      sfx(523, 1046, 0.5f, 0.2f, W_SINE); sfx(659, 1318, 0.5f, 0.15f, W_SINE, 0.05f);
      break;
    }
    case 5: {  // war helm
      float dur = 4 + 0.5f * t;
      g.berserkT = dur; g.berserkDmg = un ? 1.0f : 0.0f;
      sendAct(1, g.pos, dur);
      burst(g.pos, g.zone, rgba(1, .4f, .3f), 30, 5, 0.09f, true);
      sfx(150, 300, 0.4f, 0.3f, W_SAW);
      break;
    }
  }
}

// ---------------- items / inventory ----------------
static int freeInv() { for (int i = 0; i < INV_N; i++) if (!g.me.inv[i].kind) return i; return -1; }
static Bag* bagUnderMe() {
  Bag* best = nullptr; float bd = 0.9f * 0.9f;
  for (auto& b : g.bags) if (b.zone == g.zone && len2(b.p - g.pos) < bd) { bd = len2(b.p - g.pos); best = &b; }
  return best;
}
static bool takePotion(const Item& it) {
  if (it.kind == K_HPPOT && g.me.hpPots < 6) { g.me.hpPots++; return true; }
  if (it.kind == K_MPPOT && g.me.mpPots < 6) { g.me.mpPots++; return true; }
  return false;
}
static void pickFromBag(Bag* b, int k) {
  if (!b || !b->it[k].kind) return;
  if (takePotion(b->it[k])) { b->it[k] = Item{}; sfx(700, 900, 0.08f, 0.12f, W_SINE); return; }
  int f = freeInv();
  if (f < 0) { pop(g.pos + v2(0, -0.8f), g.zone, "Inventory full", rgba(1, .6f, .5f), 0.34f); return; }
  g.me.inv[f] = b->it[k]; b->it[k] = Item{};
  sfx(700, 900, 0.08f, 0.12f, W_SINE);
}
static void dropInv(int i) {
  Item it = g.me.inv[i];
  if (!it.kind) return;
  Bag* b = bagUnderMe();
  if (b && !b->grave) {
    for (int k = 0; k < 8; k++) if (!b->it[k].kind) { b->it[k] = it; g.me.inv[i] = Item{}; b->life = std::max(b->life, 60.0f); return; }
  }
  addBag(g.pos, g.zone, &it, 1, 120);
  g.me.inv[i] = Item{};
}
static void feedPet(int i) {
  Item& it = g.me.inv[i];
  Pet& p = g.me.pet;
  if (!it.kind || !p.has) return;
  if (p.level >= PET_MAXLV[p.rar]) { pop(g.pos + v2(0, -0.8f), g.zone, "Pet is at max level", rgba(1, .8f, .5f), 0.34f); return; }
  float v = itemFeedValue(it);
  p.xp += v; it = Item{};
  while (p.level < PET_MAXLV[p.rar] && p.xp >= petXpNeed(p.level)) { p.xp -= petXpNeed(p.level); p.level++; }
  char b[48]; snprintf(b, sizeof b, "Fed pet +%d xp (Lv %d)", (int)v, p.level);
  pop(g.petP + v2(0, -0.6f), g.zone, b, PET_COL[p.species], 0.34f);
  sfx(300, 600, 0.15f, 0.2f, W_TRI);
}
static void useInv(int i) {
  Item& it = g.me.inv[i];
  if (!it.kind) return;
  if (g.vaultOpen) {
    for (int k = 0; k < VAULT_N; k++) if (!g.sv.vault[k].kind) { g.sv.vault[k] = it; it = Item{}; sfx(500, 600, 0.06f, 0.1f, W_SINE); return; }
    pop(g.pos + v2(0, -0.8f), g.zone, "Vault full", rgba(1, .6f, .5f), 0.34f);
    return;
  }
  int slot = itemSlotFor(it);
  if (slot >= 0) {
    if (!canEquip(g.me.cls, it)) { pop(g.pos + v2(0, -0.8f), g.zone, "Your class can't use that", rgba(1, .6f, .5f), 0.34f); return; }
    std::swap(g.me.eq[slot], it);
    float hpf = g.me.hp / maxHp(), mpf = g.me.mp / std::max(1.0f, maxMp());
    recalcStats();
    g.me.hp = std::min(maxHp(), hpf * maxHp()); g.me.mp = std::min(maxMp(), mpf * maxMp());
    sfx(300, 500, 0.08f, 0.15f, W_SQUARE);
    return;
  }
  if (it.kind == K_STATPOT) {
    int s = it.sub;
    if (g.me.base[s] >= CLASSES[g.me.cls].cap[s]) { pop(g.pos + v2(0, -0.8f), g.zone, "Already maxed", rgba(1, .8f, .5f), 0.34f); return; }
    g.me.base[s] = (short)std::min((int)CLASSES[g.me.cls].cap[s], g.me.base[s] + (s <= S_MP ? 5 : 1));
    char b[32]; snprintf(b, sizeof b, "+%d %s", s <= S_MP ? 5 : 1, STATN[s]);
    pop(g.pos + v2(0, -0.8f), g.zone, b, STATCOL[s], 0.45f);
    it = Item{}; recalcStats();
    sfx(400, 1200, 0.4f, 0.2f, W_SINE);
    return;
  }
  if (it.kind == K_EGG) {
    if (g.me.pet.has && !(g.eggConfirmT > 0 && g.eggConfirmSlot == i)) {
      g.eggConfirmT = 2.5f; g.eggConfirmSlot = i;
      pop(g.pos + v2(0, -0.8f), g.zone, "Click again to replace your pet", rgba(1, .8f, .5f), 0.34f);
      return;
    }
    Pet& p = g.me.pet;
    p.has = 1; p.species = it.sub; p.rar = it.rar; p.level = (uint8_t)(1 + it.rar * 5); p.xp = 0;
    g.petP = g.pos;
    char b[48]; snprintf(b, sizeof b, "A %s %s hatched!", RAR_N[p.rar], PET_N[p.species]);
    pop(g.pos + v2(0, -1), g.zone, b, PET_COL[p.species], 0.45f);
    burst(g.pos, g.zone, PET_COL[p.species], 30, 4, 0.08f, true);
    sfx(600, 1200, 0.3f, 0.2f, W_TRI); sfx(900, 1800, 0.3f, 0.15f, W_TRI, 0.1f);
    it = Item{}; g.eggConfirmT = 0;
    return;
  }
  if (takePotion(it)) { it = Item{}; return; }
}
static void unequip(int k) {
  if (!g.me.eq[k].kind) return;
  int f = freeInv();
  if (f < 0) return;
  g.me.inv[f] = g.me.eq[k]; g.me.eq[k] = Item{};
  recalcStats();
  g.me.hp = std::min(g.me.hp, maxHp()); g.me.mp = std::min(g.me.mp, maxMp());
}
static void takeVault(int k) {
  if (!g.sv.vault[k].kind) return;
  int f = freeInv();
  if (f < 0) return;
  g.me.inv[f] = g.sv.vault[k]; g.sv.vault[k] = Item{};
  sfx(500, 600, 0.06f, 0.1f, W_SINE);
}

// ---------------- zones ----------------
static void ensureMap(int z, int dtype, uint32_t seed) {
  if (z < 0 || z >= MAXZ || g.maps[z]) return;
  g.maps[z] = new Map();
  if (z == 0) genHaven(*g.maps[z]);
  else if (z == 1) genRealm(*g.maps[z], g.realmSeed);
  else genDungeon(*g.maps[z], dtype, seed);
}
static void enterZone(int z, V2 at) {
  int old = g.zone;
  g.zone = z; g.pos = at; g.cam = at; g.petP = at;
  g.eb.clear(); g.pb.clear(); g.vaultOpen = false; g.lastBiome = -1;
  if (g.net == NET_CLIENT) {
    // only keep what the host will keep sending us
    g.en.erase(std::remove_if(g.en.begin(), g.en.end(), [z](const Enemy& e) { return e.zone != z; }), g.en.end());
    if (old >= 2 && old != z && g.maps[old]) { delete g.maps[old]; g.maps[old] = nullptr; }
  }
  Map* m = mapOf(z);
  if (m) {
    if (m->kind == Z_HAVEN) { snprintf(g.zoneTitle, sizeof g.zoneTitle, "The Haven"); snprintf(g.zoneSub, sizeof g.zoneSub, "Safe. Vault on the left, the Realm gate up north."); g.zoneTitleT = 4; }
    if (m->kind == Z_DUNGEON) { snprintf(g.zoneTitle, sizeof g.zoneTitle, "%s", DUNGEON_NAME[m->theme]); snprintf(g.zoneSub, sizeof g.zoneSub, "Find the boss at the end."); g.zoneTitleT = 4; }
  }
  sfx(200, 800, 0.5f, 0.2f, W_SINE); sfx(300, 1200, 0.6f, 0.12f, W_TRI, 0.1f);
}
static void startPlaying() {
  g.state = ST_PLAY; g.stateT = 0; g.paused = false;
  g.realmSeed = g.net == NET_CLIENT ? 0 : g.sv.realmSeed;
  for (int z = 0; z < MAXZ; z++) { delete g.maps[z]; g.maps[z] = nullptr; }
  g.en.clear(); g.eb.clear(); g.pb.clear(); g.bags.clear(); g.portals.clear(); g.pops.clear(); g.parts.clear(); g.evs.clear();
  memset(g.rp, 0, sizeof g.rp); memset(g.seenEv, 0, sizeof g.seenEv);
  ensureMap(0, 0, 0);
  if (g.net != NET_CLIENT) {
    ensureMap(1, 0, 0);
    Map* r = g.maps[1];
    for (int i = 0; i < REALM_N * REALM_N; i++) r->seen[i] = (g.sv.explored[i >> 3] >> (i & 7)) & 1;
  }
  if (g.sv.hasGrave) {
    V2 gp = v2(g.sv.gx, g.sv.gy);
    if (g.maps[1] && blockedAt(*g.maps[1], gp, 0.3f)) gp = g.maps[1]->spawn + v2(2, 0);
    addBag(gp, 1, g.sv.grave, INV_N, 1e9f, true);
  }
  recalcStats();
  g.deadT = 0; g.cloakT = g.berserkT = g.slowT = 0;
  enterZone(0, g.maps[0]->spawn);
}
static void leaveToTitle() {
  if (g.net == NET_CLIENT && g.connected) { Wr w; w.u32(NET_MAGIC); w.u8(PK_BYE); netSend(g.hostAddr, w.b, w.n); }
  saveGame();
  netClose();
  g.net = NET_SOLO; g.connected = false; g.myId = 0;
  g.state = ST_TITLE; g.stateT = 0; g.paused = false;
}
static void startHosting() {
  if (g.net != NET_SOLO) return;
  if (!netOpen(NET_PORT)) { netMessage("Could not open UDP port 47123 (is another copy hosting?)"); return; }
  g.net = NET_HOST; g.myId = 0;
  netLocalIps(g.hostIps, sizeof g.hostIps);
  char b[160]; snprintf(b, sizeof b, "Hosting on port %d. Friends join with: %s", NET_PORT, g.hostIps[0] ? g.hostIps : "your IP");
  netMessage(b);
}
static void beginJoin() {
  if (!netOpen(0)) { netMessage("Could not open a UDP socket."); g.state = ST_TITLE; return; }
  if (!netResolve(g.joinIp, NET_PORT, &g.hostAddr)) { netMessage("Couldn't find that address."); netClose(); g.state = ST_TITLE; return; }
  snprintf(g.sv.lastIp, sizeof g.sv.lastIp, "%s", g.joinIp);
  g.net = NET_CLIENT; g.connected = false; g.lastHostMsg = 0; g.myId = 0;
  startPlaying();
}

// ---------------- networking ----------------
static void writePlayerBlock(Wr& w, int id, int zone, V2 p, float aim, int cls, int lvl, float hpf, uint8_t flags, uint8_t pet, uint8_t wsub, uint8_t wrar, const char* name) {
  w.u8((uint8_t)id); w.i16((int16_t)zone); w.f32(p.x); w.f32(p.y); w.f32(aim);
  w.u8((uint8_t)cls); w.u8((uint8_t)lvl); w.u8((uint8_t)(clampf(hpf, 0, 1) * 255)); w.u8(flags); w.u8(pet); w.u8(wsub); w.u8(wrar);
  char nm[12] = {}; snprintf(nm, sizeof nm, "%s", name); w.raw(nm, 12);
}
static uint8_t myFlags(bool shooting) {
  uint8_t f = 0;
  if (shooting) f |= 1;
  if (g.cloakT > 0) f |= 2;
  if (!g.me.alive || g.deadT > 0) f |= 4;
  return f;
}
static bool g_shootingNow = false;
static void readPlayerBlock(Rd& r, int forceId = -1) {
  int id = r.u8(); int zone = r.i16(); float x = r.f32(), y = r.f32(), aim = r.f32();
  int cls = r.u8(), lvl = r.u8(); float hpf = r.u8() / 255.0f; uint8_t fl = r.u8(), pet = r.u8(), ws = r.u8(), wr = r.u8();
  char nm[13] = {}; r.raw(nm, 12);
  if (forceId >= 0) id = forceId;
  if (!r.ok || id < 0 || id >= MAXP || id == g.myId) return;
  RPlayer& p = g.rp[id];
  bool fresh = !p.on || p.zone != zone;
  p.on = true; p.zone = zone; p.aim = aim; p.cls = cls % NCLASS; p.level = lvl; p.hpf = hpf; p.flags = fl; p.pet = pet;
  p.wsub = ws % NWT; p.wrar = wr % NRAR; snprintf(p.name, sizeof p.name, "%s", nm);
  V2 np = {x, y};
  if (fresh) { p.a = p.b = p.p = np; p.petP = np; }
  else { p.a = p.p; p.b = np; }
  p.t = 0; p.lastSeen = (float)g.time;
}

static void hostNet(float dt) {
  uint8_t buf[1500]; sockaddr_in from;
  int n;
  while ((n = netRecv(buf, sizeof buf, &from)) > 0) {
    Rd r(buf, n);
    if (r.u32() != NET_MAGIC) continue;
    int type = r.u8();
    int slot = -1;
    for (int i = 1; i < MAXP; i++) if (g.rp[i].on && sameAddr(g.rp[i].addr, from)) slot = i;
    if (type == PK_BYE) { if (slot > 0) { char b[64]; snprintf(b, sizeof b, "%s left.", g.rp[slot].name); announce(b); g.rp[slot].on = false; } continue; }
    if (type != PK_STATE) continue;
    if (slot < 0) {
      for (int i = 1; i < MAXP; i++) if (!g.rp[i].on) { slot = i; break; }
      if (slot < 0) continue;
      memset(&g.rp[slot], 0, sizeof g.rp[slot]);
      g.rp[slot].addr = from;
      g.rp[slot].lastSeen = (float)g.time;
    }
    bool wasOn = g.rp[slot].on;
    readPlayerBlock(r, slot);
    g.rp[slot].addr = from;
    if (!wasOn && g.rp[slot].on) { char b[64]; snprintf(b, sizeof b, "%s joined the game.", g.rp[slot].name); annAll(b); }
    int nh = r.u8();
    for (int k = 0; k < nh && r.ok; k++) {
      uint16_t id = r.u16(); float dmg = r.f32(); uint8_t stn = r.u8();
      if (!r.ok) break;
      for (auto& e : g.en) if ((e.id & 0xFFFF) == id && e.zone == g.rp[slot].zone && !e.dead) { applyDamage(e, dmg, slot, stn / 10.0f); break; }
    }
    g.en.erase(std::remove_if(g.en.begin(), g.en.end(), [](const Enemy& e) { return e.dead; }), g.en.end());
    int na = r.u8();
    for (int k = 0; k < na && r.ok; k++) {
      uint8_t t = r.u8(); float x = r.f32(), y = r.f32(), amt = r.f32();
      if (!r.ok) break;
      NetEv& e = pushEv(t == 0 ? E_HEAL : E_BUFF, g.rp[slot].zone, v2(x, y)); e.f = amt; e.b = (uint8_t)slot;
      if (g.zone == g.rp[slot].zone && len(g.pos - v2(x, y)) < 6) {
        if (t == 0) healMe(amt); else { g.berserkT = std::max(g.berserkT, amt); g.berserkDmg = 0; }
      }
    }
  }
  for (int i = 1; i < MAXP; i++) if (g.rp[i].on && g.time - g.rp[i].lastSeen > 6) {
    char b[64]; snprintf(b, sizeof b, "%s timed out.", g.rp[i].name); annAll(b); g.rp[i].on = false;
  }
  g.netT -= dt;
  if (g.netT > 0) return;
  g.netT = 0.05f;
  for (int c = 1; c < MAXP; c++) {
    RPlayer& cp = g.rp[c];
    if (!cp.on) continue;
    Wr w;
    w.u32(NET_MAGIC); w.u8(PK_SNAP); w.u8((uint8_t)c); w.u32(g.realmSeed);
    // players
    int cnt = 0; for (int i = 1; i < MAXP; i++) if (g.rp[i].on && i != c) cnt++;
    bool meIn = g.state == ST_PLAY;
    w.u8((uint8_t)(cnt + (meIn ? 1 : 0)));
    if (meIn) writePlayerBlock(w, 0 + 0, g.zone, g.pos, g.aim, g.me.cls, g.me.level, g.me.hp / maxHp(), myFlags(g_shootingNow), g.me.pet.has ? g.me.pet.species : 255, g.me.eq[0].sub, g.me.eq[0].rar, g.me.name);
    for (int i = 1; i < MAXP; i++) if (g.rp[i].on && i != c) writePlayerBlock(w, i, g.rp[i].zone, g.rp[i].b, g.rp[i].aim, g.rp[i].cls, g.rp[i].level, g.rp[i].hpf, g.rp[i].flags, g.rp[i].pet, g.rp[i].wsub, g.rp[i].wrar, g.rp[i].name);
    // quest: nearest boss in their zone
    float best = 1e18f; V2 qp = {0, 0}; int qt = -1;
    for (auto& e : g.en) if (e.zone == cp.zone && ED[e.type].boss) { float d = len2(e.p - cp.b); if (d < best) { best = d; qp = e.p; qt = e.type; } }
    w.u8(qt >= 0 ? 1 : 0); w.f32(qp.x); w.f32(qp.y); w.u8((uint8_t)(qt < 0 ? 0 : qt));
    // events from the last ~0.2s (each is sent several times; clients drop repeats)
    int evPos = w.n; w.u8(0); int ne = 0;
    for (int i = (int)g.evs.size() - 1; i >= 0; i--) {
      NetEv& e = g.evs[i];
      if (g.time - e.at > 0.2) break;
      if (e.zone != -1 && e.zone != cp.zone) continue;
      if (e.type == E_HEAL || e.type == E_BUFF) { if (e.b == c) continue; }
      int need = e.type == E_ANN ? 70 : 28;
      if (!w.room(need + 260) || ne >= 60) break;
      w.u32(e.seq); w.u8(e.type);
      switch (e.type) {
        case E_SHOT: w.f32(e.x); w.f32(e.y); w.u8(e.b); w.u8(e.c); w.f32(e.f); w.u16(e.a); break;
        case E_DEATH: w.u16(e.a); w.u8(e.b); w.f32(e.x); w.f32(e.y); w.u32(e.mask); break;
        case E_HEAL: case E_BUFF: w.f32(e.x); w.f32(e.y); w.f32(e.f); break;
        case E_ANN: w.raw(e.txt, 64); break;
      }
      ne++;
    }
    w.b[evPos] = (uint8_t)ne;
    // portals in their zone
    int ppos = w.n; w.u8(0); int npo = 0;
    for (auto& p : g.portals) {
      if (p.zone != cp.zone || !w.room(40 + 200)) continue;
      w.u16((uint16_t)p.id); w.f32(p.p.x); w.f32(p.p.y); w.i16((int16_t)p.destZone); w.f32(p.dest.x); w.f32(p.dest.y);
      w.u8((uint8_t)p.dtype); w.u32(p.seed); w.f32(std::min(p.life, 9999.0f)); w.u8((uint8_t)p.kind);
      npo++;
    }
    w.b[ppos] = (uint8_t)npo;
    // enemies near them, nearest first
    struct EI { float d; int i; };
    std::vector<EI> close;
    for (int i = 0; i < (int)g.en.size(); i++) if (g.en[i].zone == cp.zone) { float d = len2(g.en[i].p - cp.b); if (d < 24 * 24) close.push_back({d, i}); }
    std::sort(close.begin(), close.end(), [](const EI& a, const EI& b) { return a.d < b.d; });
    int epos = w.n; w.u8(0); int nen = 0;
    for (auto& ei : close) {
      if (!w.room(9) || nen >= 250) break;
      Enemy& e = g.en[ei.i];
      w.u16((uint16_t)(e.id & 0xFFFF)); w.u8((uint8_t)e.type); w.i16((int16_t)(e.p.x * 32)); w.i16((int16_t)(e.p.y * 32));
      w.u8((uint8_t)(clampf(e.hp / e.maxhp, 0, 1) * 255)); w.u8((uint8_t)((e.stun > 0 ? 1 : 0)));
      nen++;
    }
    w.b[epos] = (uint8_t)nen;
    netSend(cp.addr, w.b, w.n);
  }
}

static void clientNet(float dt) {
  uint8_t buf[1500]; sockaddr_in from; int n;
  while ((n = netRecv(buf, sizeof buf, &from)) > 0) {
    if (!sameAddr(from, g.hostAddr)) continue;
    Rd r(buf, n);
    if (r.u32() != NET_MAGIC) continue;
    if (r.u8() != PK_SNAP) continue;
    int you = r.u8(); uint32_t seed = r.u32();
    if (!r.ok) continue;
    g.lastHostMsg = (float)g.time;
    if (!g.connected) {
      g.connected = true; g.myId = you;
      g.realmSeed = seed;
      ensureMap(1, 0, 0);
      netMessage("Connected!");
    }
    g.myId = you;
    int np = r.u8();
    for (int k = 0; k < np && r.ok; k++) readPlayerBlock(r);  // the host is player 0
    uint8_t qon = r.u8(); float qx = r.f32(), qy = r.f32(); uint8_t qt = r.u8();
    g.questOn = qon != 0; g.questP = v2(qx, qy); g.questType = qt;
    int ne = r.u8();
    for (int k = 0; k < ne && r.ok; k++) {
      uint32_t seq = r.u32(); uint8_t type = r.u8();
      bool dup = g.seenEv[seq & 1023] == seq;
      g.seenEv[seq & 1023] = seq;
      switch (type) {
        case E_SHOT: { float x = r.f32(), y = r.f32(); uint8_t et = r.u8(), ai = r.u8(); float ang = r.f32(); uint16_t sd = r.u16();
          if (!dup && r.ok && et < NED && ai < 3) spawnEnemyShot(g.zone, v2(x, y), et, ai, ang, sd); break; }
        case E_DEATH: { uint16_t id = r.u16(); uint8_t et = r.u8(); float x = r.f32(), y = r.f32(); uint32_t mask = r.u32();
          if (!dup && r.ok && et < NED) onDeathEvent(g.zone, id, et, v2(x, y), mask); break; }
        case E_HEAL: case E_BUFF: { float x = r.f32(), y = r.f32(), f = r.f32();
          if (!dup && r.ok && len(g.pos - v2(x, y)) < 6) { if (type == E_HEAL) healMe(f); else { g.berserkT = std::max(g.berserkT, f); g.berserkDmg = 0; } } break; }
        case E_ANN: { char t[65] = {}; r.raw(t, 64); if (!dup && r.ok) announce(t); break; }
        default: r.ok = false; break;
      }
    }
    int npo = r.u8();
    std::vector<Portal> ps;
    for (int k = 0; k < npo && r.ok; k++) {
      Portal p = {}; p.id = r.u16(); p.p.x = r.f32(); p.p.y = r.f32(); p.destZone = r.i16(); p.dest.x = r.f32(); p.dest.y = r.f32();
      p.dtype = r.u8(); p.seed = r.u32(); p.life = r.f32(); p.kind = r.u8(); p.zone = g.zone;
      if (r.ok) ps.push_back(p);
    }
    if (r.ok) g.portals = ps;
    int nen = r.u8();
    for (int k = 0; k < nen && r.ok; k++) {
      uint16_t id = r.u16(); uint8_t et = r.u8(); float x = r.i16() / 32.0f, y = r.i16() / 32.0f; float hpf = r.u8() / 255.0f; uint8_t fl = r.u8();
      if (!r.ok || et >= NED) break;
      Enemy* e = nullptr;
      for (auto& o : g.en) if (o.id == id) { e = &o; break; }
      if (!e) {
        Enemy ne2 = {}; ne2.id = id; ne2.type = et; ne2.zone = g.zone; ne2.p = ne2.netA = ne2.netB = v2(x, y); ne2.maxhp = enemyMaxHp(et);
        ne2.hp = hpf * ne2.maxhp; g.en.push_back(ne2); e = &g.en.back();
      }
      V2 np2 = v2(x, y);
      if (len2(np2 - e->netB) > 0.0001f) e->face = angOf(np2 - e->netB);
      e->netA = e->p; e->netB = np2; e->netT = 0;
      float hp = hpf * e->maxhp;
      if (hp < e->hp - 1 || hp > e->hp + e->maxhp * 0.05f || hp >= e->maxhp - 1) e->hp = hp;  // keep our predicted damage until the host agrees
      e->stun = (fl & 1) ? 0.2f : 0; e->seen = (float)g.time; e->type = et;
    }
  }
  g.en.erase(std::remove_if(g.en.begin(), g.en.end(), [](const Enemy& e) { return e.dead || g.time - e.seen > 0.6 || e.zone != g.zone; }), g.en.end());
  for (int i = 0; i < MAXP; i++) if (g.rp[i].on && g.time - g.rp[i].lastSeen > 1.5) g.rp[i].on = false;
  if (!g.connected && g.stateT > 8) { netMessage("Couldn't reach the host."); leaveToTitle(); return; }
  if (g.connected && g.time - g.lastHostMsg > 6) { netMessage("Lost connection to the host."); leaveToTitle(); return; }
  g.netT -= dt;
  if (g.netT > 0) return;
  g.netT = 0.05f;
  Wr w;
  w.u32(NET_MAGIC); w.u8(PK_STATE);
  writePlayerBlock(w, g.myId, g.zone, g.pos, g.aim, g.me.cls, g.me.level, g.me.hp / maxHp(), myFlags(g_shootingNow), g.me.pet.has ? g.me.pet.species : 255, g.me.eq[0].sub, g.me.eq[0].rar, g.me.name);
  int nh = std::min((int)g.pendHits.size(), 100);
  w.u8((uint8_t)nh);
  for (int k = 0; k < nh; k++) { w.u16(g.pendHits[k].id); w.f32(g.pendHits[k].dmg); w.u8(g.pendHits[k].stun); }
  g.pendHits.erase(g.pendHits.begin(), g.pendHits.begin() + nh);
  int na = std::min((int)g.pendActs.size(), 8);
  w.u8((uint8_t)na);
  for (int k = 0; k < na; k++) { w.u8(g.pendActs[k].type); w.f32(g.pendActs[k].x); w.f32(g.pendActs[k].y); w.f32(g.pendActs[k].amt); }
  g.pendActs.erase(g.pendActs.begin(), g.pendActs.begin() + na);
  netSend(g.hostAddr, w.b, w.n);
}

// ---------------- per-frame update ----------------
static void hitEnemy(Enemy& e, float raw, float stun, bool lifesteal) {
  float dmg = raw - ED[e.type].def;
  if (dmg < raw * 0.15f) dmg = raw * 0.15f;
  e.flash = 0.1f;
  char b[16]; snprintf(b, sizeof b, "%d", (int)(dmg + 0.5f));
  pop(e.p + v2(frange(-0.3f, 0.3f), -ED[e.type].size * 0.5f - 0.2f), e.zone, b, stun > 0 ? rgba(.6f, .8f, 1) : rgba(1, .95f, .8f), 0.36f);
  if (lifesteal) healMe(1 + dmg * 0.03f, false);
  sfx(520 + frand() * 120, 300, 0.05f, 0.08f, W_SQUARE);
  if (isAuth()) applyDamage(e, dmg, g.myId, stun);
  else {
    g.pendHits.push_back({(uint16_t)(e.id & 0xFFFF), dmg, (uint8_t)clampf(stun * 10, 0, 255)});
    e.hp = std::max(1.0f, e.hp - dmg);
  }
}

static void updateBullets(float dt) {
  Map* m = mapOf(g.zone);
  if (!m) { g.eb.clear(); g.pb.clear(); return; }
  for (auto& b : g.eb) {
    b.t += dt; b.life -= dt;
    if (b.curve) b.v = rot(b.v, b.curve * dt);
    if (b.fx & BF_ACCEL) b.v = b.v * (1 + 1.1f * dt);
    b.base += b.v * dt;
    if (b.wamp > 0) { V2 pr = norm(v2(-b.v.y, b.v.x)); b.p = b.base + pr * (sinf(b.t * 9 + b.wph) * b.wamp); } else b.p = b.base;
    if (m->shotSolid((int)floorf(b.p.x), (int)floorf(b.p.y))) b.life = 0;
    if (b.life > 0 && g.me.alive && g.deadT <= 0 && len2(b.p - g.pos) < (b.r + 0.3f) * (b.r + 0.3f)) {
      b.life = 0;
      hurtPlayer(b.dmg, b.slow != 0, ED[b.hits[0]].name);
    }
  }
  g.eb.erase(std::remove_if(g.eb.begin(), g.eb.end(), [](const Bullet& b) { return b.life <= 0; }), g.eb.end());
  bool ls = hasLifesteal();
  for (auto& b : g.pb) {
    b.t += dt; b.life -= dt;
    if ((b.fx & FX_HOMING) && b.kind == 1) {
      Enemy* best = nullptr; float bd = 4.5f * 4.5f;
      for (auto& e : g.en) if (e.zone == g.zone && !e.dead) { float d = len2(e.p - b.p); if (d < bd) { bd = d; best = &e; } }
      if (best) {
        float want = angOf(best->p - b.p), cur = angOf(b.v), da = want - cur;
        while (da > PI) da -= 2 * PI;
        while (da < -PI) da += 2 * PI;
        b.v = rot(b.v, clampf(da, -7 * dt, 7 * dt));
      }
    }
    if ((b.fx & FX_BOOMER) && !b.back && b.t > b.maxLife * 0.5f) { b.back = 1; b.v = b.v * -1.0f; b.nh = 0; }
    b.base += b.v * dt;
    if (b.wamp > 0) { V2 pr = norm(v2(-b.v.y, b.v.x)); b.p = b.base + pr * (sinf(b.t * 14 + b.wph) * b.wamp); } else b.p = b.base;
    if (m->shotSolid((int)floorf(b.p.x), (int)floorf(b.p.y))) { b.life = 0; burst(b.p, g.zone, b.col, 3, 2, 0.05f, true); }
    if (b.life <= 0 || b.kind != 1) continue;
    for (auto& e : g.en) {
      if (e.zone != g.zone || e.dead) continue;
      float rr = b.r + ED[e.type].size * 0.5f;
      if (len2(e.p - b.p) > rr * rr) continue;
      bool already = false;
      for (int k = 0; k < b.nh; k++) if (b.hits[k] == e.id) already = true;
      if (already) continue;
      if (b.nh < 8) b.hits[b.nh++] = e.id;
      hitEnemy(e, b.dmg, b.stun, ls);
      burst(b.p, g.zone, b.col, 3, 2.5f, 0.05f, true);
      if (!(b.fx & FX_PIERCE)) { b.life = 0; break; }
    }
  }
  g.pb.erase(std::remove_if(g.pb.begin(), g.pb.end(), [](const Bullet& b) { return b.life <= 0; }), g.pb.end());
  if (isAuth()) g.en.erase(std::remove_if(g.en.begin(), g.en.end(), [](const Enemy& e) { return e.dead; }), g.en.end());
}

static void updatePet(float dt) {
  Pet& p = g.me.pet;
  if (!p.has) return;
  V2 want = g.pos + v2(-0.75f, 0.55f);
  if (len2(g.petP - g.pos) > 64) g.petP = want;
  g.petP = lerpv(g.petP, want, 1 - expf(-dt * 5));
  if (g.deadT > 0 || !g.me.alive) return;
  float lv = p.level;
  g.petT -= dt; g.petT2 -= dt;
  Map* m = mapOf(g.zone);
  bool combat = m && m->kind != Z_HAVEN;
  auto nearest = [&](float range) -> Enemy* {
    Enemy* best = nullptr; float bd = range * range;
    for (auto& e : g.en) if (e.zone == g.zone && !e.dead) { float d = len2(e.p - g.petP); if (d < bd) { bd = d; best = &e; } }
    return best;
  };
  switch (p.species) {
    case 0: if (g.petT <= 0) { g.petT = 4; if (g.me.hp < maxHp()) { healMe(8 + lv * 1.6f); burst(g.pos, g.zone, PET_COL[0], 8, 2, 0.06f, true); } } break;
    case 1: if (g.petT <= 0) { g.petT = 4; if (g.me.mp < maxMp()) { g.me.mp = std::min(maxMp(), g.me.mp + 6 + lv * 1.2f); burst(g.pos, g.zone, PET_COL[1], 8, 2, 0.06f, true); } } break;
    case 2: if (g.petT <= 0 && combat) { Enemy* e = nearest(5.5f); if (e) { g.petT = 1.0f; WeaponStats w = {}; w.speed = 14; w.range = 6; w.size = 0.16f;
        playerShot(g.petP, angOf(e->p - g.petP), w, 12 + lv * 4, 1, PET_COL[2], 0); sfx(300, 150, 0.06f, 0.08f, W_SQUARE); } } break;
    case 3:
      if (g.petT <= 0 && combat) { Enemy* e = nearest(6.0f); if (e) { g.petT = 0.8f; WeaponStats w = {}; w.speed = 11; w.range = 6.5f; w.size = 0.2f;
          playerShot(g.petP, angOf(e->p - g.petP), w, 10 + lv * 3, 1, PET_COL[3], 0); } }
      if (g.petT2 <= 0) { g.petT2 = 5; if (g.me.hp < maxHp()) healMe(3 + lv * 0.5f); }
      break;
  }
}

static void updateRemotePlayers(float dt) {
  for (int i = 0; i < MAXP; i++) {
    RPlayer& p = g.rp[i];
    if (!p.on) continue;
    p.t += dt;
    p.p = lerpv(p.a, p.b, clampf(p.t / 0.05f, 0, 1));
    p.petP = lerpv(p.petP, p.p + v2(-0.75f, 0.55f), 1 - expf(-dt * 5));
    if ((p.flags & 1) && p.zone == g.zone && !(p.flags & 4)) {
      p.shootT -= dt;
      if (p.shootT <= 0) {
        Item wpn = {}; wpn.kind = K_WEAPON; wpn.sub = p.wsub; wpn.rar = p.wrar;
        p.shootT = 1.0f / ((1.5f + 6.5f * std::min(75, 10 + p.level * 2) / 75.0f) * weaponStats(wpn).rate * 0.75f);
        fireWeapon(p.p, p.aim, wpn, 2, 1);
      }
    }
  }
}

static void updatePlay(float dt, const Input& in) {
  Map* m = mapOf(g.zone);
  if (g.net == NET_CLIENT && !g.connected) { clientNet(dt); return; }
  if (!m) { enterZone(0, g.maps[0]->spawn); return; }
  bool alive = g.me.alive && g.deadT <= 0;
  // timers
  g.fireT -= dt; g.abilT -= dt; g.cloakT -= dt; g.berserkT -= dt; g.slowT -= dt; g.hurtT -= dt; g.eggConfirmT -= dt;
  if (g.deadT > 0) g.deadT -= dt;
  // aim
  float ts = tileSize();
  V2 mw = g.cam + v2((in.mouse.x - viewW() * 0.5f) / ts, (in.mouse.y - g_H * 0.5f) / ts);
  g.aim = angOf(mw - g.pos);
  // move
  V2 mv = in.move;
  if (len2(mv) > 0) mv = norm(mv);
  if (alive) {
    V2 np = moveCollide(*m, g.pos, mv * (moveSpeed() * dt), 0.3f);
    if (len2(mv) > 0) g.walkT += dt;
    g.pos = np;
  }
  // lava
  if (alive && m->tile((int)floorf(g.pos.x), (int)floorf(g.pos.y)) == T_LAVA) {
    static float lavaT = 0; lavaT -= dt;
    if (lavaT <= 0) { lavaT = 0.4f; hurtPlayer(40, false, "lava"); }
  }
  // regen
  if (alive) {
    float hr = 1 + 0.12f * g.st[S_VIT] + (hasUniq("Phoenix Mantle") ? 6 : 0);
    float mr = 0.5f + 0.06f * g.st[S_WIS];
    g.me.hp = std::min(maxHp(), g.me.hp + hr * dt);
    g.me.mp = std::min(maxMp(), g.me.mp + mr * dt);
  }
  // shooting
  bool inHaven = m->kind == Z_HAVEN;
  g_shootingNow = false;
  if (alive && in.lDown && !inHaven && g.me.eq[0].kind) {
    g_shootingNow = true;
    if (g.fireT <= 0) {
      WeaponStats w = weaponStats(g.me.eq[0]);
      g.fireT = 1.0f / fireRate(w);
      fireWeapon(g.pos, g.aim, g.me.eq[0], 1, attMult());
      static const float SF[NWT] = {300, 900, 600, 1100, 1300, 250};
      float f = SF[g.me.eq[0].sub] * frange(0.95f, 1.05f);
      sfx(f, f * 0.6f, 0.07f, 0.07f, g.me.eq[0].sub == WT_STAFF || g.me.eq[0].sub == WT_WAND ? W_SINE : W_TRI);
    }
  }
  if (alive && in.ability && !inHaven) useAbility(mw);
  if (alive && in.hpPot) drinkHp();
  if (alive && in.mpPot) drinkMp();
  if (in.haven && g.zone != 0) enterZone(0, g.maps[0]->spawn);
  // interactions
  if (alive && in.interact) {
    for (auto& p : g.portals) {
      if (p.zone != g.zone || len2(p.p - g.pos) > 1.6f * 1.6f) continue;
      if (p.kind == 0) ensureMap(p.destZone, p.dtype, p.seed);
      if (mapOf(p.destZone)) { enterZone(p.destZone, p.kind == 0 ? mapOf(p.destZone)->spawn : p.dest); return; }
    }
    if (m->kind == Z_HAVEN) {
      for (auto& pr : m->props) {
        if (len2(pr.p - g.pos) > 2.2f * 2.2f) continue;
        if (pr.kind == PR_GATE && mapOf(1)) { enterZone(1, mapOf(1)->spawn); return; }
        if (pr.kind == PR_VAULT) g.vaultOpen = !g.vaultOpen;
      }
    }
  }
  if (g.vaultOpen) {
    bool close = false;
    for (auto& pr : m->props) if (pr.kind == PR_VAULT && len2(pr.p - g.pos) < 2.6f * 2.6f) close = true;
    if (!close) g.vaultOpen = false;
  }
  if (m->kind == Z_HAVEN) for (auto& pr : m->props) if (pr.kind == PR_FOUNTAIN && len2(pr.p - g.pos) < 3.0f * 3.0f) {
    g.me.hp = std::min(maxHp(), g.me.hp + maxHp() * 0.4f * dt); g.me.mp = std::min(maxMp(), g.me.mp + maxMp() * 0.4f * dt);
  }
  // explore + biome titles
  if (m->kind == Z_REALM) {
    int px = (int)g.pos.x, py = (int)g.pos.y;
    for (int y = -9; y <= 9; y++) for (int x = -9; x <= 9; x++) if (x * x + y * y <= 81 && m->in(px + x, py + y)) m->seen[(py + y) * m->w + px + x] = 1;
    int bi = m->biome(px, py);
    if (bi != g.lastBiome && m->tile(px, py) != T_WATER) {
      g.lastBiome = bi;
      snprintf(g.zoneTitle, sizeof g.zoneTitle, "%s", BIOME_NAME[bi]);
      static const char* LV[NBIOME] = {"Danger: trivial  (Lv 1+)", "Danger: low  (Lv 2+)", "Danger: low  (Lv 4+)", "Danger: moderate  (Lv 7+)",
                                       "Danger: moderate  (Lv 9+)", "Danger: high  (Lv 12+)", "Danger: high  (Lv 15+)", "Danger: deadly  (Lv 18+)"};
      snprintf(g.zoneSub, sizeof g.zoneSub, "%s", LV[bi]);
      g.zoneTitleT = 3.5f;
    }
  } else if (m->kind == Z_DUNGEON) {
    int px = (int)g.pos.x, py = (int)g.pos.y;
    for (int y = -9; y <= 9; y++) for (int x = -9; x <= 9; x++) if (m->in(px + x, py + y)) m->seen[(py + y) * m->w + px + x] = 1;
  }
  // world
  if (isAuth()) { updateEnemiesHost(dt); spawnerHost(dt); zonesHost(dt); }
  else {
    for (auto& e : g.en) { e.netT += dt; e.p = lerpv(e.netA, e.netB, clampf(e.netT / 0.05f, 0, 1.2f)); e.flash -= dt; }
  }
  updateBullets(dt);
  updatePet(dt);
  updateRemotePlayers(dt);
  if (g.net == NET_HOST) hostNet(dt);
  else if (g.net == NET_CLIENT) { clientNet(dt); if (g.state != ST_PLAY) return; }
  flushSpawns();
  if (g.respawnPending) {
    g.respawnPending = false;
    enterZone(0, g.maps[0]->spawn); recalcStats(); g.me.hp = maxHp(); g.me.mp = maxMp();
    g.cloakT = g.berserkT = g.slowT = 0;
    m = mapOf(g.zone);
  }
  g.autosaveT -= dt;
  if (g.autosaveT <= 0) { g.autosaveT = 30; saveGame(); }
  // bags
  for (auto& b : g.bags) b.life -= dt;
  g.bags.erase(std::remove_if(g.bags.begin(), g.bags.end(), [](const Bag& b) {
    if (b.life <= 0) return true;
    for (int k = 0; k < 8; k++) if (b.it[k].kind) return false;
    return true;
  }), g.bags.end());
  // keep the grave in the save in sync
  g.sv.hasGrave = 0;
  for (auto& b : g.bags) if (b.grave) { g.sv.hasGrave = 1; for (int k = 0; k < INV_N; k++) g.sv.grave[k] = b.it[k]; }
  // music
  int mood = 1;
  if (m->kind == Z_REALM) mood = 2 + m->biome((int)g.pos.x, (int)g.pos.y);
  else if (m->kind == Z_DUNGEON) mood = 10 + m->theme;
  g_mood = mood;
  float tens = 0;
  for (auto& e : g.en) if (e.zone == g.zone && ED[e.type].boss && len2(e.p - g.pos) < 16 * 16) tens = 1;
  g_tension = tens;
  // camera
  g.cam = lerpv(g.cam, g.pos, 1 - expf(-dt * 12));
  if (in.wheel) g.zoom = clampf(g.zoom * powf(1.1f, (float)in.wheel), 0.6f, 1.6f);
  if (in.mapToggle) g.showMap = !g.showMap;
}

static void updateFx(float dt) {
  for (auto& p : g.pops) { p.t += dt; p.p.y -= dt * 0.9f; }
  g.pops.erase(std::remove_if(g.pops.begin(), g.pops.end(), [](const Pop& p) { return p.t > 1.1f; }), g.pops.end());
  for (auto& p : g.parts) { p.life -= dt; p.p += p.v * dt; p.v = p.v * (1 - dt * 3); }
  g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const Part& p) { return p.life <= 0; }), g.parts.end());
  if (g.parts.size() > 3000) g.parts.erase(g.parts.begin(), g.parts.begin() + 500);
  g.announceT -= dt; g.zoneTitleT -= dt; g.netMsgT -= dt;
}
