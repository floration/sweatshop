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
  uint16_t fx; uint8_t kind, slow, back, proj, split, crit;  // kind 0 enemy, 1 mine, 2 cosmetic
  Col col; int hits[8]; int nh;
};
// enemy area attacks; simulated locally by everyone from the shot event, they only ever hurt the local player
enum { HZ_LOB, HZ_BLAST, HZ_POOL, HZ_NOVA, HZ_BEAM };
struct Hazard {
  uint8_t type, slow, pool, n, proj, src, hit; int zone;
  V2 p, from; float t, delay, life, r, dmg, ang, len, spd, tick; Col col;
};
// player area hits (hail, comets, explosions): land after a delay and hurt every monster inside
struct PBlast { V2 p; float t, delay, r, dmg; Col col; uint8_t proj; bool fall; };
struct Zap { V2 a, b; float life; Col col; };
struct Enemy {
  int id, type, zone; V2 p, home, wt, netA, netB; float netT, wtT;
  float hp, maxhp, at[NATK], t, stun, flash, spin, orb, chargeT, face, seen;
  V2 chargeDir; uint32_t contrib; bool dead;
  float lastHitT;       // e.t when it last took damage
  float gcd;            // time until another big attack may start (keeps patterns from stacking)
  float hideT, seekT;   // bosses: how long the target has been hiding behind cover, and the punish timer
  uint8_t ph, seenPh;   // bosses: current phase (0..2) and the last phase this machine showed
  float roarT, frenzyT; // phase change roar (shielded), frenzy blast timer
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
// a stored hero (v6: up to MAXSLOT heroes at once; the save's top-level hero fields are the one being played)
struct HeroSlot {
  uint8_t used, hasGrave, heroDg, pad; Player ch; float gx, gy; Item grave[INV_N]; uint32_t heroFeat, heroBoss[2];
};
static const int MAXSLOT = 8;
// bounty board: kind 0 = kill N of a monster, 1 = kill a biome boss, 2 = clear a dungeon. kind 255 = empty slot
struct Bounty { uint8_t kind, target, done, claimed; uint16_t need, have, fame, biome; };
struct SaveData {
  uint32_t magic, ver; float totalFame; int bestLevel, deaths; Item vault[VAULT_N];
  uint8_t hasChar, hasGrave, pad[2]; Player ch; uint32_t realmSeed; float gx, gy; Item grave[INV_N];
  float musVol, sfxVol; char lastIp[64]; uint8_t explored[REALM_N * REALM_N / 8];
  // v4: fame is spendable at the Hall of Fame shrine (totalFame stays the lifetime count for class unlocks)
  float fameBank; uint8_t perk[16];
  // v5: feats (one-time fame bonuses). hero* reset with each new hero, acc* last for the whole save
  uint32_t heroFeat, accFeat, heroBoss[2], accBoss[2];
  uint8_t heroDg, accClass20, hcLevel20, pad5;
  uint32_t lifeKills;
  HeroSlot slots[MAXSLOT]; int32_t curSlot;
  // v7: the Compendium (save-wide discoveries)
  uint32_t seenE[2], killE[2], uniqF; uint16_t wpnF[6], abiF[6], armF[3], ringF[8];
  uint8_t petF[4], biomeF, dgF, potF, pad7;
  // v8: potion vault (stored stat potions, by stat)
  uint16_t potVault[8];
  // v9: options and the bounty board
  uint8_t optShake, optNums, optFilter, optAutoPot;   // optShake/optNums stored inverted (0 = on) so old saves default on
  Bounty bounty[3]; uint32_t bountiesDone;
  // v10: realm event seals toward the Sovereign's Keep (per event type), and how many times it was opened
  uint8_t keepSeals[4]; uint32_t keepsOpened, eventsWon;
};
static inline bool bit64(const uint32_t* m, int i) { return i >= 0 && i < 64 && ((m[i >> 5] >> (i & 31)) & 1); }
static inline void set64(uint32_t* m, int i) { if (i >= 0 && i < 64) m[i >> 5] |= 1u << (i & 31); }
static void discoverItem(SaveData& s, const Item& it) {
  int t = clampi(it.tier, 0, 15);
  if (it.uniq) { s.uniqF |= 1u << ((it.uniq - 1) & 31); return; }
  switch (it.kind) {
    case K_WEAPON: if (it.sub < 6) s.wpnF[it.sub] |= (uint16_t)(1 << t); break;
    case K_ABILITY: if (it.sub < 6) s.abiF[it.sub] |= (uint16_t)(1 << t); break;
    case K_ARMOR: if (it.sub < 3) s.armF[it.sub] |= (uint16_t)(1 << t); break;
    case K_RING: if (it.sub < NSTAT) s.ringF[it.sub] |= (uint16_t)(1 << t); break;
    case K_STATPOT: if (it.sub < NSTAT) s.potF |= (uint8_t)(1 << it.sub); break;
    case K_EGG: break;
  }
}
static void discoverPlayer(SaveData& s, const Player& p) {
  for (int k = 0; k < 4; k++) if (p.eq[k].kind) discoverItem(s, p.eq[k]);
  for (int k = 0; k < INV_N; k++) if (p.inv[k].kind) discoverItem(s, p.inv[k]);
  if (p.pet.has && p.pet.species < NPET) s.petF[p.pet.species] |= (uint8_t)(1 << std::min<int>(p.pet.rar, 4));
}
// fill the compendium from everything a save already holds (older saves, and a safety net)
static void backfillCompendium(SaveData& s) {
  for (int i = 0; i < 2; i++) { s.killE[i] |= s.accBoss[i]; s.seenE[i] |= s.killE[i]; }
  for (int k = 0; k < VAULT_N; k++) if (s.vault[k].kind) discoverItem(s, s.vault[k]);
  for (int i = 0; i < MAXSLOT; i++) if (s.slots[i].used) discoverPlayer(s, s.slots[i].ch);
  if (s.hasChar) discoverPlayer(s, s.ch);
}
enum { FT_K100, FT_K1000, FT_K5000, FT_B5, FT_B30, FT_WARDENS, FT_DELVE1, FT_DELVE4, FT_SUN, FT_LV20, FT_MAX1, FT_MAXALL,
       FT_EXPLORE, FT_FLAWLESS, FT_LEG1, FT_LEG4, FT_PETMAX, FT_EVENT, FT_SOVEREIGN, NHFEAT };
enum { FA_K25000, FA_ALLBOSS, FA_ALLCLASS, FA_HC20, NAFEAT };
struct FeatDef { const char* name; const char* desc; int fame; };
static const FeatDef HFEAT[NHFEAT] = {
  {"Monster Hunter", "Kill 100 monsters", 5},          {"Slaughterer", "Kill 1,000 monsters", 25},
  {"Annihilator", "Kill 5,000 monsters", 80},          {"Boss Hunter", "Kill 5 bosses", 15},
  {"Bossbane", "Kill 30 bosses", 60},                  {"Warden's Bane", "Defeat all 8 biome bosses", 100},
  {"Delver", "Clear a dungeon", 15},                   {"Master Delver", "Clear all 4 dungeons", 120},
  {"Sunslayer", "Help extinguish the Hollow Sun", 60}, {"Seasoned", "Reach level 20", 20},
  {"Perfected", "Max out any stat", 10},               {"Paragon", "Max out all 8 stats", 150},
  {"Pathfinder", "Explore 40% of the Realm", 40},      {"Flawless", "Kill a boss without getting hit for 30s", 30},
  {"Touched by Legend", "Equip a legendary item", 15}, {"Living Legend", "Equip 4 legendaries at once", 120},
  {"Beast Friend", "Raise a pet to its max level", 30}, {"Eventful", "Win a realm event", 20},
  {"Kingslayer", "Defeat the Hollow Sovereign", 250},
};
static const FeatDef AFEAT[NAFEAT] = {
  {"Veteran", "Kill 25,000 monsters across all heroes", 200},
  {"Realm Conqueror", "Kill every kind of boss at least once", 300},
  {"Jack of All Trades", "Reach level 20 with every class", 250},
  {"Iron Soul", "Reach level 20 in hardcore", 100},
};
// account-wide upgrades bought with fame
enum { PK_XP, PK_LOOT, PK_VIGOR, PK_BELT, PK_HEIR, PK_PET, PK_GLORY, NPERK };
struct PerkDef { const char* name; const char* desc; int maxLv, cost; };
static const PerkDef PERKS[NPERK] = {
  {"Quick Study", "+10% XP per rank", 5, 40},
  {"Fortune", "+15% item drop chance per rank", 5, 60},
  {"Vigor", "+4% max HP and MP per rank", 5, 50},
  {"Deep Pockets", "+1 potion belt space per rank", 3, 45},
  {"Heirlooms", "New heroes start with +1 tier gear and +1 potion per rank", 3, 80},
  {"Beastmaster", "+30% pet XP per rank", 3, 40},
  {"Glory", "+15% fame earned per rank", 4, 75},
};
static int perkCost(int k, int lv) { return PERKS[k].cost * (lv + 1) + PERKS[k].cost * lv * lv / 2; }
struct Hit { uint16_t id; float dmg; uint8_t stun; };
struct Act { uint8_t type; float x, y, amt; };
enum { E_SHOT, E_DEATH, E_HEAL, E_BUFF, E_ANN };
struct NetEv { uint32_t seq; uint8_t type, b, c; int16_t zone; uint16_t a; float x, y, f, d; uint32_t mask; char txt[64]; double at; };
enum { ST_TITLE, ST_SELECT, ST_JOIN, ST_PLAY, ST_DEAD };
enum { NET_SOLO, NET_HOST, NET_CLIENT };
enum { PK_STATE = 1, PK_SNAP = 2, PK_BYE = 3 };

struct Input {
  V2 mouse; bool lDown, lClick, rClick, shift; V2 move;
  bool ability, hpPot, mpPot, interact, haven, mapToggle, esc, enter, back, tab, autoToggle;
  float rotate = 0;       // -1..1 held rotate keys
  float rotDrag = 0;      // middle-mouse drag (radians this frame)
  bool rotReset = false, takeAll = false, petSkill = false;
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
  std::vector<Hazard> hz; std::vector<PBlast> pbl; std::vector<Zap> zaps;
  bool autofire = false; int volley = 0;
  float camRot = 0, camRotV = 0;   // view rotation (radians) and its spin speed
  float phoenixCD = 0, invulnT = 0, auraT = 0, starT = 0, sparkT = 0, shakeT = 0;
  char legendName[48] = ""; float legendT = 0;
  char featName[80] = ""; char featDesc[80] = ""; float featT = 0, featCheckT = 0; int featFame = 0;
  double lastHurt = -1e9; int shopTab = 0, forgeSel = -1, forgeLock = -1; float forgeFlash = 0;
  bool bookOpen = false; int bookTab = 0, bookSel = -1;
  bool potOpen = false;
  float heartT = 0, autoPotT = 0; char newName[16] = "";
  bool showOptions = false, boardOpen = false; double deathTime = 0;
  // death recap: the last few things that hurt you
  struct Hurt { char by[40]; float dmg; double at; } recap[6]; int recapN = 0;
  char featKind[16] = "FEAT";
  Player me; V2 pos{0, 0}; int zone = 0; float aim = 0;
  float fireT = 0, abilT = 0, cloakT = 0, berserkT = 0, berserkDmg = 0, slowT = 0, hurtT = 0, deadT = 0, walkT = 0;
  float regenHp = 0, regenMp = 0, fountainT = 0;
  V2 petP{0, 0}; float petT = 0, petT2 = 0, petSkT = 0, petSkFx = 0;
  // realm events (the host runs them; clients get the state in snapshots)
  int revType = -1, revNeed = 0, revLeft = 0, revKilled = 0, revBiome = 0; V2 revP{0, 0}; float revT = 0, revCD = 90, revWaveT = 0;
  uint8_t revDone[4] = {}; bool keepOpened = false;
  int st[NSTAT];
  RPlayer rp[MAXP];
  float zoom = 1; V2 cam{0, 0};
  SaveData sv;
  bool paused = false, showMap = false, vaultOpen = false, shopOpen = false;
  int pauseSel = 0; float eggConfirmT = 0; int eggConfirmSlot = -1;
  int selPage = 0, selSlot = -1;   // select screen: 0 = hero list, 1 = new hero (class pick)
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
  float vig = 1 + 0.04f * g.sv.perk[PK_VIGOR];
  g.st[S_HP] = (int)(g.st[S_HP] * vig); g.st[S_MP] = (int)(g.st[S_MP] * vig);
  if (g.st[S_HP] < 1) g.st[S_HP] = 1;
}
static inline int beltCap() { return 6 + g.sv.perk[PK_BELT]; }
// every fame source goes through here: hero fame, lifetime fame (unlocks) and the spendable balance
static float addFame(float fm) {
  fm *= 1 + 0.15f * g.sv.perk[PK_GLORY];
  g.me.fame += fm; g.sv.totalFame += fm; g.sv.fameBank += fm;
  return fm;
}
// feats: one-time fame bonuses with a banner. Hero feats (ids < 100) double in hardcore.
static void awardFeat(int id) {
  bool acc = id >= 100; int k = acc ? id - 100 : id;
  uint32_t& bits = acc ? g.sv.accFeat : g.sv.heroFeat;
  if (bits & (1u << k)) return;
  bits |= 1u << k;
  const FeatDef& f = acc ? AFEAT[k] : HFEAT[k];
  float fm = addFame(f.fame * (!acc && g.me.hardcore ? 2.0f : 1.0f));
  snprintf(g.featName, sizeof g.featName, "%s", f.name);
  snprintf(g.featDesc, sizeof g.featDesc, "%s", f.desc);
  g.featFame = (int)(fm + 0.5f); g.featT = 4.5f;
  snprintf(g.featKind, sizeof g.featKind, "FEAT");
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
  // option: hide plain damage / heal numbers ("-12", "34", "+20"), keep word pops
  if (g.sv.optNums) {
    const char* c2 = s + ((s[0] == '-' || s[0] == '+') ? 1 : 0);
    bool numeric = *c2 != 0;
    for (; *c2; c2++) if (*c2 < '0' || *c2 > '9') { numeric = false; break; }
    if (numeric) return;
  }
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
struct LateSfx { float f0, f1, dur, vol, at; int wave; };
static std::vector<LateSfx> g_lateSfx;
static void sfxLater(float f0, float f1, float dur, float vol, int wave, float delay) { g_lateSfx.push_back({f0, f1, dur, vol, (float)g.time + delay, wave}); }
static void runLateSfx() {
  for (size_t i = 0; i < g_lateSfx.size();) {
    if (g.time >= g_lateSfx[i].at) { LateSfx s = g_lateSfx[i]; sfx(s.f0, s.f1, s.dur, s.vol, s.wave); g_lateSfx.erase(g_lateSfx.begin() + i); }
    else i++;
  }
}
static void netMessage(const char* s) { snprintf(g.netMsg, sizeof g.netMsg, "%s", s); g.netMsgT = 5; }

// ---------------- save / load ----------------
static const uint32_t SAVE_MAGIC = 0x4E4C4552, SAVE_VER = 10;
// copy the active hero into its slot / a slot into the active hero
static void slotStore() {
  int i = clampi(g.sv.curSlot, 0, MAXSLOT - 1);
  HeroSlot& s = g.sv.slots[i];
  s.used = g.sv.hasChar; s.ch = g.sv.ch; s.hasGrave = g.sv.hasGrave; s.gx = g.sv.gx; s.gy = g.sv.gy;
  memcpy(s.grave, g.sv.grave, sizeof s.grave);
  s.heroFeat = g.sv.heroFeat; s.heroBoss[0] = g.sv.heroBoss[0]; s.heroBoss[1] = g.sv.heroBoss[1]; s.heroDg = g.sv.heroDg;
}
static void slotLoad(int i) {
  g.sv.curSlot = clampi(i, 0, MAXSLOT - 1);
  HeroSlot& s = g.sv.slots[g.sv.curSlot];
  g.sv.hasChar = s.used; g.sv.ch = s.ch; g.sv.hasGrave = s.used ? s.hasGrave : 0; g.sv.gx = s.gx; g.sv.gy = s.gy;
  memcpy(g.sv.grave, s.grave, sizeof s.grave);
  g.sv.heroFeat = s.heroFeat; g.sv.heroBoss[0] = s.heroBoss[0]; g.sv.heroBoss[1] = s.heroBoss[1]; g.sv.heroDg = s.heroDg;
}
static void saveGame() {
  g.sv.magic = SAVE_MAGIC; g.sv.ver = SAVE_VER;
  if (g.state == ST_PLAY || g.state == ST_DEAD) {
    if (g.me.alive && (g.state == ST_PLAY)) { g.sv.ch = g.me; g.sv.hasChar = 1; }
  }
  slotStore();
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
    static SaveData tmp; memset(&tmp, 0, sizeof tmp);
    size_t n = fread(&tmp, 1, sizeof tmp, f);
    if (tmp.magic == SAVE_MAGIC && tmp.ver == SAVE_VER && n == sizeof tmp) { g.sv = tmp; ok = true; }
    // older saves are this one minus the newer tail fields; their single hero moves into slot 1
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 9 && n >= offsetof(SaveData, keepSeals) && n < sizeof tmp) { g.sv = tmp; ok = true; }
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 8 && n == offsetof(SaveData, optShake)) { g.sv = tmp; ok = true; }
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 7 && n == offsetof(SaveData, potVault)) { g.sv = tmp; ok = true; }
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 6 && n == offsetof(SaveData, seenE)) { g.sv = tmp; ok = true; }
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 5 && n == offsetof(SaveData, slots)) { g.sv = tmp; g.sv.curSlot = 0; slotStore(); ok = true; }
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 4 && n == offsetof(SaveData, heroFeat)) { g.sv = tmp; g.sv.curSlot = 0; slotStore(); ok = true; }
    // a v3 save is the same minus the fame shop fields: its lifetime fame becomes spendable
    else if (tmp.magic == SAVE_MAGIC && tmp.ver == 3 && n == offsetof(SaveData, fameBank)) {
      g.sv = tmp; g.sv.fameBank = g.sv.totalFame; memset(g.sv.perk, 0, sizeof g.sv.perk); g.sv.curSlot = 0; slotStore(); ok = true;
    }
    fclose(f);
  }
  if (!ok) { memset(&g.sv, 0, sizeof g.sv); g.sv.musVol = 0.55f; g.sv.sfxVol = 0.8f; strcpy(g.sv.lastIp, "127.0.0.1"); }
  if (ok) backfillCompendium(g.sv);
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
  g.sv.heroFeat = 0; g.sv.heroBoss[0] = g.sv.heroBoss[1] = 0; g.sv.heroDg = 0;
  int heir = g.sv.perk[PK_HEIR];
  p.eq[0].tier = p.eq[2].tier = (uint8_t)heir; p.eq[1].tier = (uint8_t)(heir / 2);
  p.hpPots = 2 + heir; p.mpPots = 1 + heir;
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
static Col projTint(int pj, Col ec) {
  switch (pj) {
    case PJ_FIRE: return rgba(1, .6f, .22f);
    case PJ_ICE: return rgba(.62f, .9f, 1);
    case PJ_VENOM: return mixc(rgba(.55f, 1, .3f), ec, 0.25f);
    case PJ_BONE: return rgba(.96f, .93f, .84f);
    case PJ_BUBBLE: return mixc(rgba(.6f, .9f, 1), ec, 0.3f);
  }
  return mixc(ec, rgba(1, 1, 1), 0.3f);
}
static void enemyBullet(V2 p, float an, const Atk& a, int type, int k, float dmg, Col bc, float spd, float range, bool child) {
  const EnemyDef& d = ED[type];
  Bullet b = {};
  V2 dir = angv(an);
  b.p = b.base = p + dir * (child ? 0.1f : enemyDrawTiles(type) * 0.3f);
  b.v = dir * spd; b.life = b.maxLife = range / std::max(0.5f, spd); b.dmg = dmg;
  b.r = (a.fx & BF_BIG) || a.proj == PJ_ROCK ? 0.27f : (d.boss ? 0.2f : 0.16f);
  if (child) b.r = 0.14f;
  b.fx = child ? 0 : a.fx; b.kind = 0; b.col = bc; b.slow = (a.fx & BF_SLOW) ? 1 : 0; b.proj = a.proj;
  if (!child) {
    // rings and spirals curve all one way (a turning pinwheel you can read); fans alternate
    bool wheel = a.pat == P_RING || a.pat == P_SPIRAL;
    b.curve = (a.fx & BF_CURVE) ? ((wheel || (k & 1)) ? 0.8f : -0.8f) : 0;
    b.wamp = (a.fx & BF_WAVE) ? 0.4f : 0; b.wph = (k & 1) ? PI : 0;
    b.split = (a.fx & BF_SPLIT) ? 1 : 0;
  }
  b.hits[0] = type;  // remember the shooter for the death screen
  g.eb.push_back(b);
}
static void addHazard(const Hazard& h) { if (g.hz.size() < 400) g.hz.push_back(h); }
// deterministic from (position, angle, seed, distance): the host and every client build the same attack
static void spawnEnemyShot(int zone, V2 p, int type, int ai, float ang, uint16_t seed, float dist) {
  if (zone != g.zone || g.state != ST_PLAY) return;
  const EnemyDef& d = ED[type];
  // attack slot NATK is the bosses' answer to hiding behind cover: marked blasts dropped right on you
  // (they ignore walls), as strong as the boss's hardest-hitting attack
  Atk seek = {};
  if (ai >= NATK) {
    float top = 1;
    for (int k = 0; k < NATK; k++) top = std::max(top, d.a[k].dmg);
    seek.pat = P_ZONE; seek.n = 3; seek.range = 40; seek.dmg = top; seek.rad = 1.4f; seek.proj = PJ_ROCK;
  }
  const Atk& a = ai >= NATK ? seek : d.a[ai];
  float dmg = DMG_T[d.level] * a.dmg;
  Col bc = projTint(a.proj, d.col);
  Hazard h = {};
  h.zone = zone; h.src = (uint8_t)type; h.slow = (a.fx & BF_SLOW) ? 1 : 0; h.dmg = dmg; h.col = bc; h.proj = a.proj;
  switch (a.pat) {
    case P_LOB: case P_POOL: {
      float dd = clampf(dist, 1.0f, a.range);
      h.type = HZ_LOB; h.from = p; h.p = p + angv(ang) * dd; h.delay = 0.75f + dd * 0.05f; h.r = a.rad;
      h.pool = a.pat == P_POOL; h.n = a.n; h.spd = a.spd > 0 ? a.spd : 6; h.ang = hashf(seed, 3, 7) * 2 * PI;
      if (h.pool) h.col = mixc(bc, rgba(.4f, 1, .3f), a.proj == PJ_FIRE ? 0 : 0.15f);
      addHazard(h);
      return;
    }
    case P_ZONE: {
      float dd = std::min(dist, a.range);
      V2 c = p + angv(ang) * dd;
      for (int k = 0; k < std::max(1, (int)a.n); k++) {
        V2 off = k == 0 ? v2(0, 0) : angv(hashf(seed, k, 1) * 2 * PI) * (0.9f + hashf(seed, k, 2) * 2.4f);
        Hazard z = h; z.type = HZ_BLAST; z.p = c + off; z.r = a.rad; z.delay = 0.95f + k * 0.1f;
        addHazard(z);
      }
      return;
    }
    case P_NOVA:
      h.type = HZ_NOVA; h.p = p; h.spd = a.spd; h.len = a.range; h.n = a.n; h.ang = ang + hashf(seed, 5, 5) * 0.6f; h.r = 0.4f;
      h.col = mixc(d.col, rgba(1, 1, 1), 0.45f);
      addHazard(h);
      sfx(90, 50, 0.4f, 0.25f, W_NOISE);
      return;
    case P_BEAM:
      for (int k = 0; k < std::max(1, (int)a.n); k++) {
        Hazard bm = h; bm.type = HZ_BEAM; bm.from = p;
        bm.ang = ang + (k - (a.n - 1) * 0.5f) * a.spread * PI / 180.0f;
        bm.len = a.range; bm.r = a.rad; bm.delay = 0.8f;
        bm.col = mixc(d.col, rgba(1, 1, 1), 0.5f);
        addHazard(bm);
      }
      sfx(220, 440, 0.7f, 0.1f, W_SAW);
      return;
    case P_SUMMON:
      burst(p, zone, d.col, 24, 5, 0.1f, true);
      sfx(150, 600, 0.5f, 0.2f, W_TRI);
      return;
  }
  for (int k = 0; k < a.n; k++) {
    float an;
    if (a.pat == P_AIM) an = ang + (k - (a.n - 1) * 0.5f) * a.spread * PI / 180.0f;
    else if (a.pat == P_RAND) an = hashf(seed, k, 99) * 2 * PI;
    else an = ang + k * 2 * PI / a.n;
    enemyBullet(p, an, a, type, k, dmg, bc, a.spd, a.range, false);
  }
}
static void fireHost(Enemy& e, int ai, float ang, float dist) {
  uint16_t seed = (uint16_t)irand(65536);
  spawnEnemyShot(e.zone, e.p, e.type, ai, ang, seed, dist);
  if (g.net == NET_HOST) {
    NetEv& ev = pushEv(E_SHOT, e.zone, e.p);
    ev.a = seed; ev.b = (uint8_t)e.type; ev.c = (uint8_t)ai; ev.f = ang; ev.d = dist;
  }
}
static void playerShot(V2 from, float ang, const WeaponStats& w, float dmg, uint8_t kind, Col c, int k, float stun = 0) {
  Bullet b = {};
  V2 dir = angv(ang);
  b.p = b.base = from + dir * 0.3f; b.v = dir * w.speed; b.life = b.maxLife = w.range / w.speed;
  b.dmg = dmg; b.r = w.size; b.fx = (uint16_t)w.fx; b.kind = kind; b.col = c; b.stun = stun; b.proj = w.proj;
  b.wamp = (w.fx & FX_WAVE) ? 0.35f : 0; b.wph = (k & 1) ? PI : 0;
  g.pb.push_back(b);
}
static void addPBlast(V2 p, float delay, float r, float dmg, Col c, uint8_t proj, bool fall) {
  PBlast b = {}; b.p = p; b.delay = delay; b.r = r; b.dmg = dmg; b.col = c; b.proj = proj; b.fall = fall;
  if (g.pbl.size() < 200) g.pbl.push_back(b);
}
static Col weaponCol(int sub, int rar) {
  static const Col WC[NWT] = {rgba(.85f, .9f, 1), rgba(.95f, .85f, .55f), rgba(.75f, .5f, 1), rgba(.9f, .95f, .95f), rgba(1, .95f, .6f), rgba(1, .7f, .5f)};
  return mixc(WC[sub % NWT], RCOL[rar % NRAR], rar >= R_RARE ? 0.45f : 0.15f);
}
static Col uniqShotCol(const Item& wpn) {
  if (!wpn.uniq) return weaponCol(wpn.sub, wpn.rar);
  switch (wpn.sub) {
    case WT_SWORD: return rgba(.4f, .9f, 1);
    case WT_BOW: return rgba(.75f, .95f, 1);
    case WT_STAFF: return rgba(1, .85f, .35f);
    case WT_DAGGER: return rgba(1, .3f, .35f);
    case WT_WAND: return rgba(.45f, 1, .55f);
    default: return rgba(.75f, .45f, 1);
  }
}
static void fireWeapon(V2 from, float aim, const Item& wpn, uint8_t kind, float attm) {
  WeaponStats w = weaponStats(wpn);
  Col c = uniqShotCol(wpn);
  for (int k = 0; k < w.shots; k++) {
    float an = aim + (k - (w.shots - 1) * 0.5f) * w.spread * PI / 180.0f;
    float dmg = frange(w.dmin, w.dmax) * attm;
    V2 off = {0, 0};
    if (wpn.sub == WT_STAFF && w.shots == 2) { an = aim; off = angv(aim + PI / 2) * (k ? 0.12f : -0.12f); }
    playerShot(from + off, an, w, dmg, kind, c, k);
  }
}

// Elite monsters: about 1 in 20 regular monsters, picked from the id so every co-op client agrees.
// Tougher (x3.5 HP), attack 30% faster, golden aura; they always drop an item with boosted rarity and give x3 XP.
static const float ELITE_HP = 3.5f;
static inline bool isElite(int id, int type) {
  if (type < 0 || type >= NED || ED[type].boss) return false;
  uint32_t h = (uint32_t)(id & 0xFFFF) * 2654435761u; h ^= h >> 15;
  return h % 100 < 5;
}
// Boss phases: at 60% a boss ENRAGES (moves faster, attacks faster, unlocks its rage-only attacks), at 30% it
// goes into a FRENZY (faster still, and drops marked blasts on you every few seconds). Each change comes with a
// short roar during which it's shielded and still; damage can't skip past a phase mark.
static const float BOSS_PHASE_AT[2] = {0.6f, 0.3f};
static const float BOSS_ROAR_T = 1.4f;
// ---------------- enemies (host side) ----------------
static Enemy* spawnEnemy(int zone, int type, V2 p) {
  Enemy e = {};
  e.id = g.nextId++; if (g.nextId > 60000) g.nextId = 1;
  e.type = type; e.zone = zone; e.p = e.home = e.wt = e.netA = e.netB = p;
  e.maxhp = e.hp = enemyMaxHp(type) * (isElite(e.id, type) ? ELITE_HP : 1.0f); e.lastHitT = -99;
  for (int i = 0; i < NATK; i++) e.at[i] = ED[type].a[i].cd * (0.5f + frand());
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
// ---- realm events: something happens near a player in the Realm every few minutes ----
// Win KEEP_NEED of each kind (the "seals", saved on the host's file) and the Sovereign's Keep opens.
enum { RE_CARAVAN, RE_METEOR, RE_WARBAND, RE_RIFT, NREV };
static const char* REV_NAME[NREV] = {"Gilded Caravan", "Meteor Shower", "Warband Raid", "Void Rift"};
static const char* REV_SHORT[NREV] = {"Caravan", "Meteor", "Warband", "Rift"};
static const char* REV_GOAL[NREV] = {"Catch the caravan before it escapes", "Destroy the Star Shards", "Slay the Warband Chieftain", "Close the Void Rift"};
static const int REV_TYPE[NREV] = {EVT_CARAVAN, EVT_SHARD, EVT_CHIEF, EVT_RIFT};
static const float REV_TIME[NREV] = {80, 150, 150, 150};
static const int KEEP_NEED = 2;
static Portal* addPortal(V2 p, int zone, int destZone, V2 dest, int dtype, uint32_t seed, float life, int kind) {
  Portal po = {}; po.id = g.nextPortalId++; po.p = p; po.zone = zone; po.destZone = destZone; po.dest = dest;
  po.dtype = dtype; po.seed = seed; po.life = life; po.kind = kind;
  g.portals.push_back(po);
  return &g.portals.back();
}
static void openDungeon(int dtype, V2 at, int fromZone, float life = 45) {
  int z = allocZone();
  if (z < 0) return;
  uint32_t seed = xs32(g_rng) | 1;
  g.maps[z] = new Map();
  genDungeon(*g.maps[z], dtype, seed);
  g.zoneReturn[z] = at; g.emptyT[z] = 0;
  Rng r(seed ^ 0x77);
  for (V2 p : g.maps[z]->spawns) spawnEnemy(z, randomOfGroup(10 + dtype, &r), p);
  spawnEnemy(z, bossOfGroup(10 + dtype), g.maps[z]->boss);
  addPortal(at, fromZone, z, g.maps[z]->spawn, dtype, seed, life, 0);
}

static void gainXp(int x);
static void rollLoot(int type, V2 p, int zone, bool elite = false);
static void bountyKill(int type);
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
  bool elite = isElite(id, type);
  if (contrib || nearby) {
    gainXp(enemyXp(type) * (elite ? 3 : 1));
    if (g.me.pet.has) {
      Pet& pt = g.me.pet;
      if (pt.level < PET_MAXLV[pt.rar]) { pt.xp += enemyXp(type) * 0.15f * (1 + 0.3f * g.sv.perk[PK_PET]); while (pt.level < PET_MAXLV[pt.rar] && pt.xp >= petXpNeed(pt.level)) { pt.xp -= petXpNeed(pt.level); pt.level++; pop(g.petP, g.zone, "PET LEVEL UP", PET_COL[pt.species], 0.4f); } }
    }
  }
  if (contrib) {
    g.me.kills++; g.sv.lifeKills++; set64(g.sv.killE, type); set64(g.sv.seenE, type);
    if (d.boss) {
      g.me.bossKills++;
      if (type < 64) { g.sv.heroBoss[type >> 5] |= 1u << (type & 31); g.sv.accBoss[type >> 5] |= 1u << (type & 31); }
      if (d.boss == 2 && d.group >= 10 && d.group < 14) g.sv.heroDg |= (uint8_t)(1 << (d.group - 10));
      if (g.time - g.lastHurt > 30) awardFeat(FT_FLAWLESS);
      g.featCheckT = 0;
      float fm = d.boss == 3 ? 60.0f : type == EB_SOVEREIGN ? 150.0f : (d.level + 1) * (bossTier(type) >= 2 ? 4.0f : 3.0f);
      if (type == EB_SOVEREIGN) awardFeat(FT_SOVEREIGN);
      if (d.boss == 4) awardFeat(FT_EVENT);
      if (g.me.hardcore) fm *= 2;
      fm = addFame(fm);
      char b[64]; snprintf(b, sizeof b, "+%d fame", (int)fm);
      pop(p + v2(0, -1), zone, b, rgba(1, .8f, .3f), 0.5f);
    }
    rollLoot(type, p, zone, elite);
    bountyKill(type);
  }
}
static void killEnemy(Enemy& e) {
  if (e.dead) return;
  e.dead = true;
  const EnemyDef& d = ED[e.type];
  int id = e.id & 0xFFFF, type = e.type, zone = e.zone; V2 p = e.p; uint32_t mask = e.contrib;
  if (g.net == NET_HOST) { NetEv& ev = pushEv(E_DEATH, zone, p); ev.a = (uint16_t)id; ev.b = (uint8_t)type; ev.mask = mask; }
  if (d.boss == 4 && zone == 1 && g.revType >= 0 && type == REV_TYPE[g.revType]) g.revKilled++;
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
  e.contrib |= 1u << pid;
  if (e.roarT > 0) return;   // shielded while roaring
  e.hp -= dmg; e.lastHitT = e.t;
  if (ED[e.type].boss && e.ph < 2 && e.hp < e.maxhp * BOSS_PHASE_AT[e.ph]) {
    e.hp = std::max(e.hp, e.maxhp * BOSS_PHASE_AT[e.ph] - 1);
    e.ph++; e.roarT = BOSS_ROAR_T; e.frenzyT = 2.5f;
    return;
  }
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
    bool rage = d.boss && e.ph >= 1, frenzy = d.boss && e.ph >= 2;
    if (e.roarT > 0) {
      e.roarT -= dt;
      if (e.roarT <= 0 && has && e.stun <= 0) fireHost(e, NATK, angOf(tp - e.p), dist);   // the roar ends in a blast on you
      continue;
    }
    if (frenzy && has) {
      e.frenzyT -= dt;
      if (e.frenzyT <= 0) { e.frenzyT = 3.2f; if (dist < d.aggro + 4) fireHost(e, NATK, angOf(tp - e.p), dist); }
    }
    float spd = d.spd * (frenzy ? 1.35f : rage ? 1.2f : 1.0f) * (e.stun > 0 ? 0.3f : 1.0f);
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
      case AI_FLEE:
        // the caravan trundles away from whoever chases it, slower once you're on top of it
        if (has && dist < 11) mv = norm(e.p - tp) * spd * (dist < 4 ? 0.75f : 1.0f);
        else wander = true;
        break;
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
    // bosses don't let you camp a corner or sit outside their reach: after a moment they come for you and
    // start dropping marked blasts on your position that walls don't stop
    if (d.boss && has) {
      float reach = 0;
      for (int k = 0; k < NATK; k++) if (d.a[k].n || d.a[k].pat == P_LOB || d.a[k].pat == P_POOL) reach = std::max(reach, d.a[k].range);
      // only counts while you're actually damaging it (walking away to heal is fine)
      bool cheesed = (e.t - e.lastHitT) < 2.5f && (!losClear(*m, e.p, tp) || dist > reach + 1.5f);
      e.hideT = cheesed ? e.hideT + dt : std::max(0.0f, e.hideT - dt * 1.5f);
      if (e.hideT > 1.0f) {
        if (d.ai != AI_STILL) { mv = norm(tp - e.p) * spd * 1.3f; wander = false; }
        e.seekT -= dt;
        if (e.seekT <= 0 && e.stun <= 0) { e.seekT = rage ? 0.85f : 1.25f; fireHost(e, NATK, angOf(tp - e.p), dist); }
      } else e.seekT = 0.4f;
    }
    if (wander) {
      if (len2(e.wt - e.p) < 0.1f || e.t > e.wtT) { e.wt = e.home + angv(frand() * 2 * PI) * frange(1, 5); e.wtT = e.t + 4; }
      mv = norm(e.wt - e.p) * spd * 0.4f;
    }
    // leash dungeon and boss monsters to their home
    if (len2(e.p - e.home) > 22 * 22 && (d.boss || m->kind == Z_DUNGEON)) mv = norm(e.home - e.p) * spd;
    if (mv.x != 0 || mv.y != 0) {
      V2 np = moveCollide(*m, e.p, mv * dt, d.size * 0.4f);
      int tt = m->tile((int)floorf(np.x), (int)floorf(np.y));
      bool flier = d.boss || d.shape == SH_BIRD || d.shape == SH_WISP;
      if ((tt == T_LAVA && !flier) || (m->kind == Z_REALM && tt == T_WATER && !flier)) np = e.p;
      if (len2(np - e.p) < 1e-6f) { e.wt = e.home + angv(frand() * 2 * PI) * 3; e.wtT = e.t + 3; }
      e.p = np;
    }
    e.face = has ? angOf(tp - e.p) : (mv.x || mv.y ? angOf(mv) : e.face);
    e.gcd -= dt;
    if (has && e.stun <= 0) {
      for (int a = 0; a < NATK; a++) {
        const Atk& at = d.a[a];
        if (!at.n && at.pat != P_LOB && at.pat != P_POOL) continue;
        if (at.phase && !rage) continue;
        e.at[a] -= dt * (frenzy ? 1.3f : rage ? 1.15f : 1.0f) * (isElite(e.id, e.type) ? 1.3f : 1.0f);
        if (e.at[a] <= 0) {
          bool stream = at.pat == P_SPIRAL;
          // big attacks take turns; a ready attack waits for the previous one to clear
          if (!stream && e.gcd > 0) { e.at[a] = 0; continue; }
          e.at[a] += at.cd;
          if (dist > at.range + 2.5f) continue;
          // spirals come in bursts with a breather between them
          if (stream && fmodf(e.t + e.id * 0.37f, 4.0f) > 2.4f) continue;
          if (!stream) e.gcd = d.boss ? 0.6f : 0.35f;
          float ang;
          if (at.pat == P_SPIRAL) { e.spin += ((e.id & 1) ? 0.33f : -0.33f); ang = e.spin; }
          else if (at.pat == P_RING || at.pat == P_RAND) ang = frand() * 2 * PI;
          else ang = angOf(tp - e.p);
          if (at.pat == P_SUMMON) {
            int close = 0;
            for (auto& o : g.en) if (o.zone == e.zone && !o.dead && !ED[o.type].boss && len2(o.p - e.p) < 12 * 12) close++;
            if (close >= 10) continue;
            for (int k = 0; k < at.n; k++) {
              V2 q = e.p + angv(frand() * 2 * PI) * frange(1.5f, 3);
              // event champions call in the monsters of the biome they stand in
              int grp = d.group >= 20 ? m->biome((int)floorf(e.p.x), (int)floorf(e.p.y)) : d.group;
              if (!blockedAt(*m, q, 0.4f)) spawnEnemy(e.zone, randomOfGroup(grp), q);
            }
          }
          fireHost(e, a, ang, dist);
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
    if (ED[e.type].boss == 3 || ED[e.type].boss == 4) continue;  // the world event and realm events wait for you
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

static void endRealmEvent(bool win) {
  int ty = g.revType;
  g.revType = -1; g.revCD = frange(110, 170);
  if (ty < 0) return;
  char b[96];
  if (!win) {
    for (auto& e : g.en) if (e.zone == 1 && e.type == REV_TYPE[ty]) e.dead = true;   // it got away
    snprintf(b, sizeof b, ty == RE_CARAVAN ? "The Gilded Caravan escaped!" : "The %s is over. It wasn't stopped.", REV_NAME[ty]);
    annAll(b);
    return;
  }
  g.sv.eventsWon++;
  if (g.sv.keepSeals[ty] < 99) g.sv.keepSeals[ty]++;
  bool all = true;
  for (int k = 0; k < NREV; k++) if (g.sv.keepSeals[k] < KEEP_NEED) all = false;
  if (all && g.maps[1]) {
    for (int k = 0; k < NREV; k++) g.sv.keepSeals[k] -= KEEP_NEED;
    g.sv.keepsOpened++;
    openDungeon(DG_KEEP, g.revP, 1, 240);
    annAll("The seals shatter! THE SOVEREIGN'S KEEP is open!");
  } else {
    int have = 0;
    for (int k = 0; k < NREV; k++) have += std::min<int>(g.sv.keepSeals[k], KEEP_NEED);
    snprintf(b, sizeof b, "%s won! Keep seals %d / %d.", REV_NAME[ty], have, NREV * KEEP_NEED);
    annAll(b);
  }
  saveGame();
}
static void startRealmEvent(V2 who, Map& m) {
  // the kind you still need most seals of, ties broken at random
  int ty = -1, low = 1 << 30;
  for (int k = 0; k < NREV; k++) { int s = g.sv.keepSeals[k] * 8 + irand(8); if (s < low) { low = s; ty = k; } }
  V2 p = who; bool found = false;
  for (int tries = 0; tries < 40 && !found; tries++) {
    p = who + angv(frand() * 2 * PI) * frange(16, 24);
    int tx = (int)floorf(p.x), ty2 = (int)floorf(p.y), tt = m.tile(tx, ty2);
    if (tt == T_DEEP || tt == T_WATER || tt == T_LAVA || tt == T_VOID || blockedAt(m, p, 1.2f)) continue;
    if (len2(p - m.spawn) < 14 * 14 || m.biome(tx, ty2) < 3) continue;
    found = true;
  }
  if (!found) return;
  int bi = m.biome((int)floorf(p.x), (int)floorf(p.y));
  g.revType = ty; g.revP = p; g.revT = REV_TIME[ty]; g.revKilled = 0; g.revBiome = bi;
  auto guards = [&](int n, float r) {
    for (int k = 0; k < n; k++) { V2 q = p + angv(frand() * 2 * PI) * frange(1.5f, r); if (!blockedAt(m, q, 0.4f)) spawnEnemy(1, randomOfGroup(bi), q); }
  };
  switch (ty) {
    case RE_CARAVAN: spawnEnemy(1, EVT_CARAVAN, p); guards(6, 3.5f); g.revNeed = 1; break;
    case RE_METEOR:
      g.revNeed = 0;
      for (int k = 0; k < 3; k++) {
        V2 q = p + angv(k * 2.094f + frand()) * 5.0f;
        if (blockedAt(m, q, 0.8f)) q = p + angv(k * 2.094f) * 1.5f;
        spawnEnemy(1, EVT_SHARD, q); g.revNeed++;
      }
      break;
    case RE_WARBAND: spawnEnemy(1, EVT_CHIEF, p); guards(9, 4.5f); g.revNeed = 1; break;
    case RE_RIFT: spawnEnemy(1, EVT_RIFT, p); guards(4, 3.0f); g.revNeed = 1; break;
  }
  g.revLeft = g.revNeed;
  static const char* VERB[NREV] = {"A Gilded Caravan rolls through", "A Meteor Shower strikes", "A Warband raids", "A Void Rift tears open in"};
  char b[96]; snprintf(b, sizeof b, "REALM EVENT: %s the %s!", VERB[ty], BIOME_NAME[clampi(bi, 0, NBIOME - 1)]);
  annAll(b);
  sfx(196, 196, 0.6f, 0.2f, W_TRI); sfx(262, 262, 0.6f, 0.18f, W_TRI, 0.15f); sfx(392, 392, 0.9f, 0.18f, W_TRI, 0.3f);
}
// host only: start, track and finish realm events
static void eventsHost(float dt) {
  for (int k = 0; k < NREV; k++) g.revDone[k] = (uint8_t)std::min<int>(g.sv.keepSeals[k], 255);
  Map* m = mapOf(1);
  if (!m) return;
  if (g.revType < 0) {
    g.revCD -= dt;
    if (g.revCD > 0) return;
    g.revCD = 8;   // nobody in a suitable spot: look again soon
    V2 pl[MAXP + 1]; int np = 0;
    if (g.state == ST_PLAY && g.me.alive && g.zone == 1) pl[np++] = g.pos;
    for (int i = 1; i < MAXP; i++) if (g.rp[i].on && g.rp[i].zone == 1) pl[np++] = g.rp[i].b;
    if (!np) return;
    V2 who = pl[irand(np)];
    if (m->biome((int)floorf(who.x), (int)floorf(who.y)) < 3) return;   // events happen from the Old Forest / Dunes inward
    startRealmEvent(who, *m);
    return;
  }
  g.revT -= dt;
  int alive = 0;
  for (auto& e : g.en) if (e.zone == 1 && !e.dead && e.type == REV_TYPE[g.revType]) alive++;
  for (auto& e : g.spawnQ) if (e.zone == 1 && e.type == REV_TYPE[g.revType]) alive++;
  g.revLeft = alive;
  if (alive == 0) endRealmEvent(g.revKilled >= g.revNeed);
  else if (g.revT <= 0) endRealmEvent(false);
}

// ---------------- loot ----------------
static void addBag(V2 p, int zone, const Item* items, int n, float life, bool grave = false) {
  Bag b = {}; b.p = p; b.zone = zone; b.life = life; b.grave = grave;
  for (int i = 0; i < n && i < 8; i++) b.it[i] = items[i];
  g.bags.push_back(b);
}
static int bossItemCount(int type) { const EnemyDef& d = ED[type]; int bt = bossTier(type); return 2 + d.level / 3 + (bt >= 2 ? 1 : 0) + (bt == 3 ? 2 : 0) + (type == EB_SOVEREIGN ? 3 : 0); }
static float mobItemChance() { return 0.2f * (1 + 0.15f * g.sv.perk[PK_LOOT]); }
// chance per kill that a given legendary drops from this monster (ignores Band of the Hoard)
static float legendChance(int type, int u) {
  int cand[NUNIQ], n = legendsFor(type, cand);
  bool in = false; for (int i = 0; i < n; i++) if (cand[i] == u) in = true;
  if (!in) return 0;
  float tot, wl = legendWeight(bossTier(type) + (type == EB_SOVEREIGN ? 1 : 0), &tot), pL = wl / tot / n;
  if (!ED[type].boss) return mobItemChance() * pL;
  return 1 - powf(1 - pL, (float)bossItemCount(type));
}
static void rollLoot(int type, V2 p, int zone, bool elite) {
  const EnemyDef& d = ED[type];
  Rng r(xs32(g_rng));
  int bt = bossTier(type);
  float lv = d.level * 1.25f + (bt ? 1.5f : 0) + (bt == 2 ? 1.0f : 0) + (bt == 3 ? 2.5f : 0) + (type == EB_SOVEREIGN ? 2.5f : 0);
  int cls = g.me.cls;
  Item it[16]; int n = 0;
  bool hoard = false;
  for (int k = 0; k < 4; k++) if (g.me.eq[k].uniq && !strcmp(UNIQ[g.me.eq[k].uniq - 1].name, "Band of the Hoard")) hoard = true;
  if (!d.boss) {
    if (elite) {
      // elites: a guaranteed item with boosted rarity, sometimes a second, sometimes a stat potion
      it[n++] = rollItem(r, lv + 1, 2 + (hoard ? 1 : 0), cls, type);
      if (r.f() < 0.4f) it[n++] = rollItem(r, lv + 1, 1 + (hoard ? 1 : 0), cls, type);
      if (r.f() < 0.15f) it[n++] = makeStatPot(r.i(NSTAT));
    } else if (r.f() < mobItemChance() * (hoard ? 1.3f : 1.0f)) it[n++] = rollItem(r, lv, hoard ? 1 : 0, cls, type);
    if (r.f() < 0.07f) it[n++] = makeStarter(K_HPPOT, 0);
    if (r.f() < 0.05f) it[n++] = makeStarter(K_MPPOT, 0);
  } else {
    int k = bossItemCount(type);
    int boost = bt + (type == EB_SOVEREIGN ? 1 : 0);
    for (int i = 0; i < k; i++) it[n++] = rollItem(r, lv, boost + (hoard ? 1 : 0), cls, type);
    it[n++] = makeStarter(K_HPPOT, 0);
    if (r.f() < 0.6f) it[n++] = makeStarter(K_MPPOT, 0);
    int pots = bt == 1 ? (r.f() < 0.3f + d.level * 0.07f ? 1 : 0) : bt == 2 ? 2 : 3;
    if (type == EB_SOVEREIGN) pots = 4;
    for (int i = 0; i < pots; i++) it[n++] = makeStatPot(r.i(NSTAT));
    float egg = bt == 1 ? 0.12f : bt == 2 ? 0.25f : 0.5f;
    if (type == EB_SOVEREIGN) egg = 1;
    if (r.f() < egg) it[n++] = makeEgg(r, std::min(3, boost));
  }
  // option: loot filter drops low-rarity gear before the bag is made (potions, eggs, stat potions always stay)
  if (g.sv.optFilter) {
    int m = 0;
    for (int i = 0; i < n; i++) if (!(it[i].kind <= K_RING && it[i].rar < g.sv.optFilter)) it[m++] = it[i];
    n = m;
  }
  if (!n) return;
  int best = 0;
  for (int i = 0; i < n; i++) if (it[i].kind <= K_RING) best = std::max(best, (int)it[i].rar);
  for (int s = 0; s < n; s += 8) {
    V2 q = p + v2(frange(-0.3f, 0.3f), frange(-0.3f, 0.3f)) + v2((float)(s / 8), 0);
    addBag(q, zone, it + s, std::min(8, n - s), 90);
  }
  if (best >= R_LEGEND) {
    for (int i = 0; i < n; i++) if (it[i].kind <= K_RING && it[i].rar == R_LEGEND) { itemName(it[i], g.legendName, sizeof g.legendName); break; }
    g.legendT = 5; g.shakeT = 0.5f;
    // fanfare: rising arpeggio over a low swell
    sfx(130, 130, 2.2f, 0.22f, W_SAW, 0.4f);
    static const float AR[6] = {523, 659, 784, 1046, 1318, 1568};
    for (int k = 0; k < 6; k++) sfxLater(AR[k], AR[k], 1.5f - k * 0.1f, 0.17f, k & 1 ? W_TRI : W_SINE, k * 0.09f);
    sfxLater(1046, 1046, 2.0f, 0.12f, W_SINE, 0.6f); sfxLater(1568, 1568, 2.0f, 0.1f, W_SINE, 0.6f); sfxLater(2093, 2093, 1.6f, 0.07f, W_SINE, 0.62f);
    burst(p, zone, rgba(1, .8f, .3f), 60, 8, 0.09f, true);
    burst(p, zone, rgba(1, 1, 1), 30, 5, 0.06f, true);
  }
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
  x = (int)(x * (1 + 0.1f * g.sv.perk[PK_XP]) + 0.5f);
  p.totalXp += x;
  if (p.level >= MAXLV) {
    addFame(x * 0.005f * (p.hardcore ? 2 : 1));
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
  g.deathTime = g.time;
  g.sv.deaths++;
  if (p.hardcore) {
    addFame(p.totalXp * 0.01f + p.bossKills * 4.0f);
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
  if (g.invulnT > 0) return;
  if (hasUniq("Shadowweave") && frand() < 0.2f) {
    pop(g.pos + v2(frange(-0.2f, 0.2f), -0.6f), g.zone, "EVADE", rgba(.75f, .55f, 1), 0.36f);
    burst(g.pos, g.zone, rgba(.5f, .3f, .8f), 6, 3, 0.06f, true);
    return;
  }
  float dmg = raw - g.st[S_DEF];
  if (dmg < raw * 0.15f) dmg = raw * 0.15f;
  g.me.hp -= dmg; g.hurtT = 0.25f; g.lastHurt = g.time;
  {
    // remember it for the death recap (merge repeated hits from the same source)
    Game::Hurt* h0 = g.recapN ? &g.recap[0] : nullptr;
    if (h0 && !strcmp(h0->by, by ? by : "?") && g.time - h0->at < 1.5) { h0->dmg += dmg; h0->at = g.time; }
    else {
      for (int k = 5; k > 0; k--) g.recap[k] = g.recap[k - 1];
      snprintf(g.recap[0].by, sizeof g.recap[0].by, "%s", by ? by : "?"); g.recap[0].dmg = dmg; g.recap[0].at = g.time;
      if (g.recapN < 6) g.recapN++;
    }
  }
  if (slow) g.slowT = 1.5f;
  char b[16]; snprintf(b, sizeof b, "-%d", (int)(dmg + 0.5f));
  pop(g.pos + v2(frange(-0.2f, 0.2f), -0.6f), g.zone, b, rgba(1, .3f, .3f), 0.4f);
  sfx(160, 90, 0.12f, 0.2f, W_SQUARE);
  if (g.me.hp <= 0 && g.phoenixCD <= 0 && hasUniq("Phoenix Mantle")) {
    g.me.hp = maxHp() * 0.5f; g.phoenixCD = 120; g.invulnT = 2.0f; g.shakeT = 0.4f;
    pop(g.pos + v2(0, -1.1f), g.zone, "REBORN FROM ASH", rgba(1, .6f, .2f), 0.55f);
    burst(g.pos, g.zone, rgba(1, .55f, .15f), 70, 9, 0.12f, true);
    burst(g.pos, g.zone, rgba(1, .9f, .4f), 40, 5, 0.08f, true);
    sfx(200, 900, 0.9f, 0.3f, W_SAW); sfx(400, 1600, 1.0f, 0.2f, W_SINE, 0.1f);
    return;
  }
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
      WeaponStats w = {}; w.speed = 12; w.range = 3.2f; w.size = 0.2f; w.fx = FX_PIERCE; w.proj = PJ_BLADE;
      for (int k = 0; k < n; k++) {
        float an = g.aim + (k - (n - 1) * 0.5f) * (70.0f / (n - 1)) * PI / 180;
        playerShot(g.pos, an, w, (40 + 20 * t) * attm, 1, un ? rgba(1, .9f, .45f) : c, k, 1.5f + 0.25f * t);
      }
      if (un) {
        healMe(60);
        addPBlast(g.pos, 0.05f, 3.0f, (50 + 18 * t) * attm, rgba(1, .9f, .5f), PJ_STAR, false);
        burst(g.pos, g.zone, rgba(1, .95f, .6f), 50, 9, 0.08f, true);
      }
      sfx(120, 60, 0.3f, 0.35f, W_NOISE); sfx(200, 100, 0.2f, 0.2f, W_SQUARE);
      break;
    }
    case 1: {  // quiver
      int n = un ? 3 : 1;
      WeaponStats w = {}; w.speed = 16; w.range = 9; w.size = 0.3f; w.fx = FX_PIERCE; w.proj = PJ_ARROW;
      if (un) { w.fx |= FX_CHAIN; c = rgba(.55f, .85f, 1); }
      for (int k = 0; k < n; k++) playerShot(g.pos, g.aim + (k - (n - 1) * 0.5f) * 0.14f, w, (90 + 45 * t) * attm, 1, c, k);
      sfx(900, 300, 0.25f, 0.25f, W_SAW);
      if (un) sfx(1800, 200, 0.3f, 0.15f, W_NOISE);
      break;
    }
    case 2: {  // spellbook burst
      V2 d = target - g.pos;
      if (len(d) > 8) d = norm(d) * 8;
      V2 at = g.pos + d;
      Map* m = mapOf(g.zone);
      if (m && blockedAt(*m, at, 0.1f)) at = g.pos;
      int n = un ? 32 : 20;
      WeaponStats w = {}; w.speed = 10; w.range = 3.5f; w.size = 0.18f; w.fx = FX_PIERCE; w.proj = PJ_STAR;
      for (int k = 0; k < n; k++) playerShot(at - angv(k * 2 * PI / n) * 0.3f, k * 2 * PI / n, w, (35 + 16 * t) * attm, 1, c, k);
      burst(at, g.zone, c, 20, 4, 0.1f, true);
      if (un) for (int k = 0; k < 6; k++)
        addPBlast(at + angv(frand() * 2 * PI) * frange(0.5f, 3.0f), 0.35f + k * 0.12f, 1.3f, (60 + 22 * t) * attm, rgba(.5f, .75f, 1), PJ_STAR, true);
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
      if (un) { g.invulnT = std::max(g.invulnT, 1.5f); g.slowT = 0; }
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
// ---- fame shrine ----
enum { SH_HPPOT, SH_MPPOT, SH_STATPOT, SH_EGG, SH_CACHE, SH_RELIC, NSHOP };
struct ShopDef { const char* name; const char* desc; int cost; };
static const ShopDef SHOP[NSHOP] = {
  {"Health Potion", "Into your belt", 6},
  {"Mana Potion", "Into your belt", 6},
  {"Stat Potion", "A random permanent stat potion", 45},
  {"Pet Egg", "A random egg, better odds than drops", 60},
  {"Hero's Cache", "An item of your level with boosted rarity", 90},
  {"Relic Cache", "Epic or better; about 1 in 3 is Legendary", 350},
};
static bool spendFame(int cost) {
  if (g.sv.fameBank + 1e-3f < cost) { sfx(150, 110, 0.15f, 0.15f, W_SQUARE); pop(g.pos + v2(0, -0.8f), g.zone, "Not enough fame", rgba(1, .6f, .4f), 0.34f); return false; }
  g.sv.fameBank -= cost;
  return true;
}
static void buyPerk(int k) {
  int lv = g.sv.perk[k];
  if (lv >= PERKS[k].maxLv || !spendFame(perkCost(k, lv))) return;
  g.sv.perk[k]++;
  float hpf = g.me.hp / maxHp(), mpf = g.me.mp / std::max(1.0f, maxMp());
  recalcStats();
  g.me.hp = hpf * maxHp(); g.me.mp = mpf * maxMp();
  char b[64]; snprintf(b, sizeof b, "%s rank %d!", PERKS[k].name, lv + 1);
  pop(g.pos + v2(0, -1), g.zone, b, rgba(1, .85f, .4f), 0.45f);
  burst(g.pos, g.zone, rgba(1, .8f, .3f), 30, 5, 0.08f, true);
  sfx(523, 523, 0.3f, 0.18f, W_TRI); sfx(784, 784, 0.5f, 0.18f, W_TRI, 0.1f);
  saveGame();
}
// ---- reforge: reroll an item's bonus stats for fame ----
static Item* forgeItem(int sel) {
  if (sel >= 0 && sel < 4) return &g.me.eq[sel];
  if (sel >= 4 && sel < 4 + INV_N) return &g.me.inv[sel - 4];
  return nullptr;
}
static int affixCount(const Item& it) { int n = 0; for (int a = 0; a < 3; a++) if (it.aff[a]) n = a + 1; return n; }
static int reforgeCost(const Item& it, bool lock) {
  int c = 8 + it.tier * 3 + it.rar * 8 + (it.uniq ? 20 : 0);
  return lock ? c * 2 : c;
}
static void reforge() {
  Item* it = forgeItem(g.forgeSel);
  if (!it || !it->kind || it->kind > K_RING || !affixCount(*it)) return;
  int lock = g.forgeLock < affixCount(*it) ? g.forgeLock : -1;
  if (!spendFame(reforgeCost(*it, lock >= 0))) return;
  Rng r(xs32(g_rng));
  rerollAffixes(r, *it, lock);
  if (g.forgeSel < 4) {
    float hpf = g.me.hp / maxHp(), mpf = g.me.mp / std::max(1.0f, maxMp());
    recalcStats();
    g.me.hp = std::min(maxHp(), hpf * maxHp()); g.me.mp = std::min(maxMp(), mpf * maxMp());
  }
  g.forgeFlash = 0.5f;
  sfx(220, 440, 0.15f, 0.2f, W_SQUARE); sfx(880, 1320, 0.3f, 0.14f, W_TRI, 0.08f);
  burst(g.pos, g.zone, rgba(1, .6f, .25f), 20, 4, 0.07f, true);
  saveGame();
}
// ---- bounty board: three standing jobs (hunt, boss, dungeon) scaled to your hero's level ----
static const int BIOME_LVMIN[NBIOME] = {1, 2, 4, 7, 9, 12, 15, 18};
static int bountyBiome(Rng& r) {
  int b = 0; for (int i = 0; i < NBIOME; i++) if (g.me.level >= BIOME_LVMIN[i]) b = i;
  return std::max(0, b - r.i(2));
}
static void newBounty(int k, Rng& r) {
  Bounty& B = g.sv.bounty[k];
  B = Bounty{}; B.kind = (uint8_t)k;
  int b = bountyBiome(r); B.biome = (uint16_t)b;
  if (k == 0) {
    int c[16], n = 0;
    for (int e = 0; e < NED; e++) if (!ED[e].boss && ED[e].group == b && n < 16) c[n++] = e;
    B.target = (uint8_t)(n ? c[r.i(n)] : 0); B.need = (uint16_t)(10 + r.i(11)); B.fame = (uint16_t)(5 + b * 2);
  } else if (k == 1) {
    for (int e = 0; e < NED; e++) if (ED[e].boss == 1 && ED[e].group == b) B.target = (uint8_t)e;
    B.need = 1; B.fame = (uint16_t)(10 + b * 3);
  } else {
    int dg = dungeonForBiome(b);
    for (int e = 0; e < NED; e++) if (ED[e].boss == 2 && ED[e].group == 10 + dg) B.target = (uint8_t)e;
    B.need = 1; B.fame = (uint16_t)(15 + b * 4);
  }
}
static void ensureBounties() {
  Rng r(xs32(g_rng));
  for (int k = 0; k < 3; k++) if (!g.sv.bounty[k].need) newBounty(k, r);
}
static void bountyText(const Bounty& B, char* o, int cap) {
  const char* nm = ED[B.target % NED].name;
  if (B.kind == 0) snprintf(o, cap, "Hunt %d %s in %s", B.need, nm, BIOME_NAME[B.biome % NBIOME]);
  else if (B.kind == 1) snprintf(o, cap, "Slay %s, warden of %s", nm, BIOME_NAME[B.biome % NBIOME]);
  else snprintf(o, cap, "Clear the %s (defeat %s)", DUNGEON_NAME[dungeonForBiome(B.biome % NBIOME)], nm);
}
static void bountyKill(int type) {
  for (int k = 0; k < 3; k++) {
    Bounty& B = g.sv.bounty[k];
    if (!B.need || B.done || B.target != type) continue;
    B.have++;
    if (B.have >= B.need) {
      B.have = B.need; B.done = 1;
      snprintf(g.featKind, sizeof g.featKind, "BOUNTY");
      bountyText(B, g.featName, sizeof g.featName);
      snprintf(g.featDesc, sizeof g.featDesc, "Complete! Claim your reward at the bounty board in the Haven.");
      g.featFame = B.fame; g.featT = 4.5f;
      sfx(523, 523, 0.3f, 0.16f, W_TRI); sfx(659, 659, 0.3f, 0.16f, W_TRI, 0.1f); sfx(784, 784, 0.6f, 0.16f, W_TRI, 0.2f);
    } else if (B.kind == 0 && (B.have % 5 == 0)) {
      char b[48]; snprintf(b, sizeof b, "Bounty %d / %d", B.have, B.need);
      pop(g.pos + v2(0, -1.0f), g.zone, b, rgba(1, .85f, .5f), 0.32f);
    }
  }
}
static void claimBounty(int k) {
  Bounty& B = g.sv.bounty[k];
  if (!B.done) return;
  int f = freeInv();
  if (f < 0) { pop(g.pos + v2(0, -0.8f), g.zone, "Inventory full", rgba(1, .6f, .5f), 0.34f); return; }
  Rng r(xs32(g_rng));
  const EnemyDef& d = ED[B.target % NED];
  float lv = d.level * 1.25f + 1.5f + B.kind * 0.5f;
  // the reward rolls from the target's legendary table, so bounties are also a way to hunt a legendary
  g.me.inv[f] = rollItem(r, lv, 1 + B.kind, g.me.cls, B.target);
  if (B.kind == 2 && freeInv() >= 0) g.me.inv[freeInv()] = makeStatPot(r.i(NSTAT));
  float fm = addFame(B.fame);
  char b[48]; snprintf(b, sizeof b, "+%d fame", (int)fm);
  pop(g.pos + v2(0, -1), g.zone, b, rgba(1, .8f, .3f), 0.5f);
  burst(g.pos, g.zone, rgba(1, .8f, .3f), 30, 5, 0.08f, true);
  sfx(523, 1046, 0.4f, 0.18f, W_TRI);
  if (g.me.inv[f].uniq) { itemName(g.me.inv[f], g.legendName, sizeof g.legendName); g.legendT = 5; }
  g.sv.bountiesDone++;
  newBounty(k, r);
  saveGame();
}
static void rerollBounty(int k) {
  if (!spendFame(3)) return;
  Rng r(xs32(g_rng)); newBounty(k, r);
  sfx(400, 600, 0.1f, 0.12f, W_SINE);
}
static void buyShop(int k) {
  Item it = {};
  Rng r(xs32(g_rng));
  switch (k) {
    case SH_HPPOT: case SH_MPPOT: {
      int& pots = k == SH_HPPOT ? g.me.hpPots : g.me.mpPots;
      if (pots >= beltCap()) { pop(g.pos + v2(0, -0.8f), g.zone, "Belt is full", rgba(1, .6f, .5f), 0.34f); return; }
      if (!spendFame(SHOP[k].cost)) return;
      pots++; sfx(700, 900, 0.08f, 0.12f, W_SINE); saveGame();
      return;
    }
    case SH_STATPOT: it = makeStatPot(r.i(NSTAT)); break;
    case SH_EGG: it = makeEgg(r, 1); break;
    case SH_CACHE: it = rollItem(r, std::min(11.0f, g.me.level * 0.45f + 1), 2, g.me.cls); break;
    case SH_RELIC: {
      float lv = std::min(11.0f, g.me.level * 0.45f + 2.5f);
      do it = rollItem(r, lv, 4, g.me.cls); while (it.rar < R_EPIC);
      break;
    }
  }
  int f = freeInv();
  if (f < 0) { pop(g.pos + v2(0, -0.8f), g.zone, "Inventory full", rgba(1, .6f, .5f), 0.34f); return; }
  if (!spendFame(SHOP[k].cost)) return;
  g.me.inv[f] = it;
  if (it.kind <= K_RING && it.rar == R_LEGEND) {
    itemName(it, g.legendName, sizeof g.legendName); g.legendT = 5; g.shakeT = 0.5f;
    static const float AR[6] = {523, 659, 784, 1046, 1318, 1568};
    for (int q = 0; q < 6; q++) sfxLater(AR[q], AR[q], 1.5f - q * 0.1f, 0.17f, q & 1 ? W_TRI : W_SINE, q * 0.09f);
    burst(g.pos, g.zone, rgba(1, .8f, .3f), 60, 8, 0.09f, true);
  } else sfx(600, 1200, 0.2f, 0.15f, W_SINE);
  saveGame();
}
static Bag* bagUnderMe() {
  Bag* best = nullptr; float bd = 0.9f * 0.9f;
  for (auto& b : g.bags) if (b.zone == g.zone && len2(b.p - g.pos) < bd) { bd = len2(b.p - g.pos); best = &b; }
  return best;
}
static bool takePotion(const Item& it) {
  if (it.kind == K_HPPOT && g.me.hpPots < beltCap()) { g.me.hpPots++; return true; }
  if (it.kind == K_MPPOT && g.me.mpPots < beltCap()) { g.me.mpPots++; return true; }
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
// ---- potion vault: stat potions stored by stat, shared by every hero ----
static void potStore(int s) { if (g.sv.potVault[s] < 60000) g.sv.potVault[s]++; }
static bool statMaxed(int s) { return g.me.base[s] >= CLASSES[g.me.cls].cap[s]; }
static void drinkStat(int s) {
  g.me.base[s] = (short)std::min((int)CLASSES[g.me.cls].cap[s], g.me.base[s] + (s <= S_MP ? 5 : 1));
  char b[32]; snprintf(b, sizeof b, "+%d %s", s <= S_MP ? 5 : 1, STATN[s]);
  pop(g.pos + v2(0, -0.8f), g.zone, b, STATCOL[s], 0.45f);
  recalcStats();
  sfx(400, 1200, 0.4f, 0.2f, W_SINE);
}
static void potDrink(int s) {
  if (!g.sv.potVault[s] || statMaxed(s)) return;
  g.sv.potVault[s]--; drinkStat(s);
}
// drink stored potions of a stat until it's maxed or you run out
static void potDrinkMax(int s) {
  int n = 0;
  while (g.sv.potVault[s] && !statMaxed(s)) { g.sv.potVault[s]--; g.me.base[s] = (short)std::min((int)CLASSES[g.me.cls].cap[s], g.me.base[s] + (s <= S_MP ? 5 : 1)); n++; }
  if (!n) return;
  recalcStats();
  char b[48]; snprintf(b, sizeof b, "Drank %d %s potion%s", n, STATN[s], n == 1 ? "" : "s");
  pop(g.pos + v2(0, -0.8f), g.zone, b, STATCOL[s], 0.45f);
  sfx(400, 1200, 0.4f, 0.2f, W_SINE); sfx(600, 1500, 0.4f, 0.15f, W_SINE, 0.1f);
  saveGame();
}
static void potTake(int s) {
  if (!g.sv.potVault[s]) return;
  int f = freeInv();
  if (f < 0) { pop(g.pos + v2(0, -0.8f), g.zone, "Inventory full", rgba(1, .6f, .5f), 0.34f); return; }
  g.sv.potVault[s]--; g.me.inv[f] = makeStatPot(s);
  sfx(500, 600, 0.06f, 0.1f, W_SINE);
}
static void potDepositAll() {
  int n = 0;
  for (int i = 0; i < INV_N; i++) if (g.me.inv[i].kind == K_STATPOT) { potStore(g.me.inv[i].sub % NSTAT); g.me.inv[i] = Item{}; n++; }
  if (n) { sfx(500, 700, 0.1f, 0.12f, W_SINE); saveGame(); }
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
    int s = it.sub % NSTAT;
    // maxed (or standing at the potion vault): it goes into the potion vault instead
    if (g.potOpen || g.me.base[s] >= CLASSES[g.me.cls].cap[s]) {
      potStore(s); it = Item{};
      pop(g.pos + v2(0, -0.8f), g.zone, g.potOpen ? "Stored in potion vault" : "Maxed - sent to potion vault", STATCOL[s], 0.34f);
      sfx(500, 700, 0.08f, 0.12f, W_SINE);
      return;
    }
    drinkStat(s);
    it = Item{};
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
// ---- quality of life ----
static void takeAllFromBag(Bag* b) {
  if (!b) return;
  bool full = false;
  for (int k = 0; k < 8; k++) {
    if (!b->it[k].kind) continue;
    if (takePotion(b->it[k])) { b->it[k] = Item{}; continue; }
    int f = freeInv();
    if (f < 0) { full = true; continue; }
    g.me.inv[f] = b->it[k]; b->it[k] = Item{};
  }
  sfx(700, 1000, 0.1f, 0.13f, W_SINE);
  if (full) pop(g.pos + v2(0, -0.8f), g.zone, "Inventory full", rgba(1, .6f, .5f), 0.34f);
}
// walking over a bag tops your belt up with any health / mana potions in it
static void autoPotions() {
  for (auto& b : g.bags) {
    if (b.zone != g.zone || len2(b.p - g.pos) > 0.9f * 0.9f) continue;
    for (int k = 0; k < 8; k++)
      if ((b.it[k].kind == K_HPPOT || b.it[k].kind == K_MPPOT) && takePotion(b.it[k])) {
        pop(g.pos + v2(0, -0.8f), g.zone, b.it[k].kind == K_HPPOT ? "+1 Health potion" : "+1 Mana potion",
            b.it[k].kind == K_HPPOT ? rgba(1, .5f, .5f) : rgba(.5f, .7f, 1), 0.3f);
        b.it[k] = Item{}; sfx(700, 900, 0.08f, 0.12f, W_SINE);
      }
  }
}
// rough "how good is this for me" number, only compared between items of the same slot
static float itemScore(const Item& it) {
  if (!it.kind) return -1e9f;
  int bo[NSTAT] = {0}; itemBonus(it, bo);
  float s = 0;
  for (int k = 0; k < NSTAT; k++) s += bo[k] * (k <= S_MP ? 0.2f : 1.0f);
  if (it.kind == K_WEAPON) { WeaponStats w = weaponStats(it); s += (w.dmin + w.dmax) * 0.5f * w.shots * w.rate * 0.6f; }
  if (it.kind == K_ABILITY) s += it.tier * 8.0f;
  if (it.uniq) s += 25;
  return s;
}
static bool isUpgrade(const Item& it) {
  int sl = itemSlotFor(it);
  if (sl < 0 || !canEquip(g.me.cls, it)) return false;
  if (&it == &g.me.eq[sl]) return false;
  return itemScore(it) > itemScore(g.me.eq[sl]) + 0.5f;
}
static void sortVault() {
  std::stable_sort(g.sv.vault, g.sv.vault + VAULT_N, [](const Item& a, const Item& b) {
    if (!a.kind != !b.kind) return a.kind != 0;
    if (a.kind != b.kind) return a.kind < b.kind;
    if ((a.uniq != 0) != (b.uniq != 0)) return a.uniq != 0;
    if (a.sub != b.sub) return a.sub < b.sub;
    if (a.tier != b.tier) return a.tier > b.tier;
    return a.rar > b.rar;
  });
  sfx(400, 700, 0.1f, 0.1f, W_SINE);
}
static void depositAll() {
  for (int i = 0; i < INV_N; i++) {
    if (!g.me.inv[i].kind) continue;
    for (int k = 0; k < VAULT_N; k++) if (!g.sv.vault[k].kind) { g.sv.vault[k] = g.me.inv[i]; g.me.inv[i] = Item{}; break; }
  }
  sfx(500, 650, 0.1f, 0.12f, W_SINE);
  saveGame();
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
  g.eb.clear(); g.pb.clear(); g.hz.clear(); g.pbl.clear(); g.zaps.clear(); g.vaultOpen = false; g.shopOpen = false; g.bookOpen = false; g.potOpen = false; g.boardOpen = false; g.lastBiome = -1;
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
  g.revType = -1; g.revCD = 90; g.revKilled = 0; g.petSkT = 0;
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
    // realm event + keep seals
    w.u8(g.revType < 0 ? 255 : (uint8_t)g.revType); w.f32(g.revP.x); w.f32(g.revP.y); w.u16((uint16_t)clampf(g.revT, 0, 60000));
    w.u8((uint8_t)g.revLeft); w.u8((uint8_t)g.revNeed); w.u8((uint8_t)g.revBiome);
    for (int k = 0; k < NREV; k++) w.u8(g.revDone[k]);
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
        case E_SHOT: w.f32(e.x); w.f32(e.y); w.u8(e.b); w.u8(e.c); w.f32(e.f); w.u16(e.a); w.f32(e.d); break;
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
      w.u8((uint8_t)(clampf(e.hp / e.maxhp, 0, 1) * 255)); w.u8((uint8_t)((e.stun > 0 ? 1 : 0) | (e.roarT > 0 ? 2 : 0)));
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
    {
      uint8_t rt = r.u8(); float rx = r.f32(), ry = r.f32(); uint16_t rtime = r.u16();
      uint8_t rl = r.u8(), rn = r.u8(), rb = r.u8(); uint8_t sd[NREV]; for (int k = 0; k < NREV; k++) sd[k] = r.u8();
      if (r.ok) {
        g.revType = rt < NREV ? rt : -1; g.revP = v2(rx, ry); g.revT = rtime; g.revLeft = rl; g.revNeed = rn; g.revBiome = rb;
        memcpy(g.revDone, sd, sizeof sd);
      }
    }
    int ne = r.u8();
    for (int k = 0; k < ne && r.ok; k++) {
      uint32_t seq = r.u32(); uint8_t type = r.u8();
      bool dup = g.seenEv[seq & 1023] == seq;
      g.seenEv[seq & 1023] = seq;
      switch (type) {
        case E_SHOT: { float x = r.f32(), y = r.f32(); uint8_t et = r.u8(), ai = r.u8(); float ang = r.f32(); uint16_t sd = r.u16(); float dd = r.f32();
          if (!dup && r.ok && et < NED && ai <= NATK) spawnEnemyShot(g.zone, v2(x, y), et, ai, ang, sd, dd); break; }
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
        Enemy ne2 = {}; ne2.id = id; ne2.type = et; ne2.zone = g.zone; ne2.p = ne2.netA = ne2.netB = v2(x, y); ne2.maxhp = enemyMaxHp(et) * (isElite(id, et) ? ELITE_HP : 1.0f);
        ne2.hp = hpf * ne2.maxhp; ne2.seenPh = (uint8_t)(hpf < BOSS_PHASE_AT[1] ? 2 : hpf < BOSS_PHASE_AT[0] ? 1 : 0);
        g.en.push_back(ne2); e = &g.en.back();
      }
      V2 np2 = v2(x, y);
      if (len2(np2 - e->netB) > 0.0001f) e->face = angOf(np2 - e->netB);
      e->netA = e->p; e->netB = np2; e->netT = 0;
      float hp = hpf * e->maxhp;
      if (hp < e->hp - 1 || hp > e->hp + e->maxhp * 0.05f || hp >= e->maxhp - 1) e->hp = hp;  // keep our predicted damage until the host agrees
      e->stun = (fl & 1) ? 0.2f : 0; e->seen = (float)g.time; e->type = et;
      if (fl & 2) { if (e->roarT <= 0) e->roarT = BOSS_ROAR_T; } else e->roarT = 0;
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
static void hitEnemy(Enemy& e, float raw, float stun, bool lifesteal, bool crit = false) {
  if (e.dead || e.roarT > 0) return;   // a roaring boss is shielded
  float dmg = raw - ED[e.type].def;
  if (dmg < raw * 0.15f) dmg = raw * 0.15f;
  e.flash = 0.1f;
  char b[16]; snprintf(b, sizeof b, crit ? "%d!" : "%d", (int)(dmg + 0.5f));
  pop(e.p + v2(frange(-0.3f, 0.3f), -enemyDrawTiles(e.type) * 0.5f - 0.2f), e.zone, b,
      crit ? rgba(1, .8f, .2f) : stun > 0 ? rgba(.6f, .8f, 1) : rgba(1, .95f, .8f), crit ? 0.5f : 0.36f);
  if (lifesteal) healMe(1 + dmg * 0.03f, false);
  sfx(520 + frand() * 120, 300, 0.05f, 0.08f, W_SQUARE);
  if (isAuth()) applyDamage(e, dmg, g.myId, stun);
  else {
    g.pendHits.push_back({(uint16_t)(e.id & 0xFFFF), dmg, (uint8_t)clampf(stun * 10, 0, 255)});
    e.hp = std::max(1.0f, e.hp - dmg);
  }
}

// damage every monster within r of p (player area attacks)
static void blastEnemies(V2 p, float r, float dmg, int skipId, bool ls) {
  for (auto& e : g.en) {
    if (e.zone != g.zone || e.dead || e.id == skipId) continue;
    float rr = r + enemyHitR(e.type);
    Map* m = mapOf(g.zone);
    if (len2(e.p - p) < rr * rr && (!m || losClear(*m, p, e.p))) hitEnemy(e, dmg, 0, ls);
  }
}
static bool playerInBlast(V2 p, float r) { return len2(g.pos - p) < (r + 0.25f) * (r + 0.25f); }
static void hazardHit(Hazard& h, float mult = 1) {
  h.hit = 1;
  hurtPlayer(h.dmg * mult, h.slow != 0, ED[h.src % NED].name);
}
static void landHazard(Hazard& h) {
  // a lobbed bomb arrives: blast or puddle
  burst(h.p, g.zone, h.col, 22, 5, 0.1f, true);
  burst(h.p, g.zone, rgba(.2f, .18f, .16f), 10, 3, 0.12f);
  sfx(110, 40, 0.35f, 0.25f, W_NOISE);
  if (h.pool) { h.type = HZ_POOL; h.t = 0; h.life = 4.5f; h.tick = 0; return; }
  if (g.me.alive && g.deadT <= 0 && playerInBlast(h.p, h.r)) hazardHit(h);
  if (h.n) {
    Atk a = {}; a.proj = h.proj == PJ_ROCK ? PJ_ORB : h.proj; a.fx = h.slow ? BF_SLOW : 0;
    for (int k = 0; k < h.n; k++) enemyBullet(h.p, h.ang + k * 2 * PI / h.n, a, h.src, k, h.dmg * 0.6f, h.col, h.spd, 4.5f, true);
  }
  h.life = -1;
}
static void updateHazards(float dt) {
  bool canHit = g.me.alive && g.deadT <= 0;
  for (auto& h : g.hz) {
    if (h.zone != g.zone) { h.life = -1; continue; }
    h.t += dt;
    switch (h.type) {
      case HZ_LOB: if (h.t >= h.delay) landHazard(h); else h.life = 1; break;
      case HZ_BLAST:
        if (h.t >= h.delay) {
          burst(h.p, g.zone, h.col, 26, 6, 0.1f, true);
          sfx(140, 50, 0.3f, 0.18f, W_NOISE);
          if (canHit && playerInBlast(h.p, h.r)) hazardHit(h);
          h.life = -1;
        } else h.life = 1;
        break;
      case HZ_POOL:
        h.life -= dt; h.tick -= dt;
        if (canHit && h.tick <= 0 && playerInBlast(h.p, h.r * 0.9f)) { h.tick = 0.4f; hurtPlayer(h.dmg, h.slow != 0, ED[h.src % NED].name); }
        if (frand() < dt * 6) { Part q = {}; q.p = h.p + angv(frand() * 2 * PI) * (frand() * h.r); q.v = v2(0, -0.6f); q.max = q.life = 0.6f; q.r = 0.05f; q.c = h.col; q.zone = g.zone; q.add = true; g.parts.push_back(q); }
        break;
      case HZ_NOVA: {
        float rad = h.t * h.spd;
        if (rad > h.len) { h.life = -1; break; }
        h.life = 1;
        if (!h.hit && canHit) {
          float d = len(g.pos - h.p);
          if (fabsf(d - rad) < h.r + 0.25f) {
            bool inGap = false;
            if (h.n) {
              float pa = angOf(g.pos - h.p), half = 0.85f / std::max(rad, 1.0f);
              for (int k = 0; k < h.n; k++) {
                float da = pa - (h.ang + k * 2 * PI / h.n);
                while (da > PI) da -= 2 * PI;
                while (da < -PI) da += 2 * PI;
                if (fabsf(da) < half) inGap = true;
              }
            }
            if (!inGap) hazardHit(h);
          }
        }
        break;
      }
      case HZ_BEAM: {
        float act = 0.35f;
        if (h.t > h.delay + act) { h.life = -1; break; }
        h.life = 1;
        if (h.t >= h.delay) {
          if (h.t - dt < h.delay) sfx(600, 200, 0.35f, 0.15f, W_SAW);
          if (!h.hit && canHit) {
            V2 d = angv(h.ang), rel = g.pos - h.from;
            float along = dot(rel, d), side = fabsf(rel.x * d.y - rel.y * d.x);
            if (along > 0 && along < h.len && side < h.r + 0.28f) hazardHit(h);
          }
        }
        break;
      }
    }
  }
  g.hz.erase(std::remove_if(g.hz.begin(), g.hz.end(), [](const Hazard& h) { return h.life <= 0; }), g.hz.end());
  // player area attacks
  bool ls = hasLifesteal();
  for (auto& b : g.pbl) {
    b.t += dt;
    if (b.t >= b.delay) {
      blastEnemies(b.p, b.r, b.dmg, -1, ls);
      burst(b.p, g.zone, b.col, 18, 5, 0.09f, true);
      burst(b.p, g.zone, rgba(1, 1, 1), 6, 3, 0.05f, true);
      sfx(300 + frand() * 100, 80, 0.18f, 0.1f, W_NOISE);
    }
  }
  g.pbl.erase(std::remove_if(g.pbl.begin(), g.pbl.end(), [](const PBlast& b) { return b.t >= b.delay; }), g.pbl.end());
  for (auto& z : g.zaps) z.life -= dt;
  g.zaps.erase(std::remove_if(g.zaps.begin(), g.zaps.end(), [](const Zap& z) { return z.life <= 0; }), g.zaps.end());
}

static void updateBullets(float dt) {
  Map* m = mapOf(g.zone);
  if (!m) { g.eb.clear(); g.pb.clear(); g.hz.clear(); g.pbl.clear(); return; }
  size_t n0 = g.eb.size();
  for (size_t i = 0; i < n0; i++) {
    Bullet& b = g.eb[i];
    b.t += dt; b.life -= dt;
    if (b.curve) b.v = rot(b.v, b.curve * dt);
    if (b.fx & BF_ACCEL) b.v = b.v * (1 + 1.1f * dt);
    if ((b.fx & BF_HOME) && g.me.alive) {
      float want = angOf(g.pos - b.p), cur = angOf(b.v), da = want - cur;
      while (da > PI) da -= 2 * PI;
      while (da < -PI) da += 2 * PI;
      b.v = rot(b.v, clampf(da, -1.6f * dt, 1.6f * dt));
    }
    if ((b.fx & BF_RETURN) && !b.back && b.t > b.maxLife * 0.5f) { b.back = 1; b.v = b.v * -1.0f; }
    b.base += b.v * dt;
    if (b.wamp > 0) { V2 pr = norm(v2(-b.v.y, b.v.x)); b.p = b.base + pr * (sinf(b.t * 9 + b.wph) * b.wamp); } else b.p = b.base;
    if (m->shotSolid((int)floorf(b.p.x), (int)floorf(b.p.y))) b.life = 0;
    // your hurtbox is the core of your sprite, and shots hurt with their core too (they look bigger than they hit)
    float hr = b.r * 0.7f + 0.17f;
    if (b.life > 0 && g.me.alive && g.deadT <= 0 && len2(b.p - g.pos) < hr * hr) {
      b.life = 0; b.split = 0;
      hurtPlayer(b.dmg, b.slow != 0, ED[b.hits[0]].name);
    }
    if (b.life <= 0 && b.split) {
      // splitting shots burst into a small ring where they die
      b.split = 0;
      Bullet c = b; Atk a = {}; a.proj = b.proj; int type = b.hits[0]; V2 at = b.p; float dmg = b.dmg * 0.6f; Col col = b.col;
      for (int k = 0; k < 6; k++) enemyBullet(at, k * PI / 3 + 0.3f, a, type, k, dmg, col, 6, 3.5f, true);
      burst(at, g.zone, col, 8, 3, 0.06f, true);
      (void)c;
    }
  }
  g.eb.erase(std::remove_if(g.eb.begin(), g.eb.end(), [](const Bullet& b) { return b.life <= 0; }), g.eb.end());
  updateHazards(dt);
  bool ls = hasLifesteal();
  for (auto& b : g.pb) {
    b.t += dt; b.life -= dt;
    if ((b.fx & FX_HOMING) && b.kind == 1) {
      // homing only locks onto monsters the star can actually see, and turns at a sane rate
      Enemy* best = nullptr; float bd = 3.6f * 3.6f;
      for (auto& e : g.en) if (e.zone == g.zone && !e.dead) { float d = len2(e.p - b.p); if (d < bd && losClear(*m, b.p, e.p)) { bd = d; best = &e; } }
      if (best) {
        float want = angOf(best->p - b.p), cur = angOf(b.v), da = want - cur;
        while (da > PI) da -= 2 * PI;
        while (da < -PI) da += 2 * PI;
        b.v = rot(b.v, clampf(da, -4.2f * dt, 4.2f * dt));
      }
    }
    if ((b.fx & FX_BOOMER) && !b.back && b.t > b.maxLife * 0.5f) { b.back = 1; b.v = b.v * -1.0f; b.nh = 0; }
    b.base += b.v * dt;
    if (b.wamp > 0) { V2 pr = norm(v2(-b.v.y, b.v.x)); b.p = b.base + pr * (sinf(b.t * 14 + b.wph) * b.wamp); } else b.p = b.base;
    if (m->shotSolid((int)floorf(b.p.x), (int)floorf(b.p.y))) { b.life = 0; burst(b.p, g.zone, b.col, 3, 2, 0.05f, true); }
    if (b.life <= 0 || b.kind != 1) continue;
    for (auto& e : g.en) {
      if (e.zone != g.zone || e.dead) continue;
      float rr = b.r + enemyHitR(e.type);
      if (len2(e.p - b.p) > rr * rr) continue;
      // no clipping a hitbox through a wall corner: the shot needs a clear line to the monster's body
      if (!losClear(*m, b.p, e.p)) continue;
      bool already = false;
      for (int k = 0; k < b.nh; k++) if (b.hits[k] == e.id) already = true;
      if (already) continue;
      if (b.nh < 8) b.hits[b.nh++] = e.id;
      bool crit = (b.fx & FX_CRIT) && frand() < 0.25f;
      V2 ep = e.p; int eid = e.id;
      hitEnemy(e, b.dmg * (crit ? 2.0f : 1.0f), b.stun, ls, crit);
      burst(b.p, g.zone, b.col, 3, 2.5f, 0.05f, true);
      if (crit) burst(ep, g.zone, rgba(1, .85f, .3f), 10, 4, 0.06f, true);
      if ((b.fx & FX_EXPLODE) && !b.crit) {
        b.crit = 1;  // (reused as "already exploded")
        blastEnemies(ep, 1.5f, b.dmg * 0.6f, eid, ls);
        burst(ep, g.zone, b.col, 30, 7, 0.1f, true);
        burst(ep, g.zone, rgba(1, 1, 1), 10, 4, 0.06f, true);
        sfx(160, 50, 0.3f, 0.2f, W_NOISE);
      }
      if (b.fx & FX_CHAIN) {
        // arc to up to three more monsters
        V2 from = ep; int done[4] = {eid, -1, -1, -1};
        for (int j = 0; j < 3; j++) {
          Enemy* best = nullptr; float bd = 4.5f * 4.5f;
          for (auto& o : g.en) {
            if (o.zone != g.zone || o.dead) continue;
            bool used = false; for (int q = 0; q <= j; q++) if (done[q] == o.id) used = true;
            if (used) continue;
            float d2 = len2(o.p - from); if (d2 < bd) { bd = d2; best = &o; }
          }
          if (!best) break;
          done[j + 1] = best->id;
          Zap z = {from, best->p, 0.25f, rgba(.6f, .9f, 1)}; g.zaps.push_back(z);
          V2 np = best->p;
          hitEnemy(*best, b.dmg * 0.5f, 0, ls);
          from = np;
        }
        sfx(2000, 300, 0.12f, 0.12f, W_NOISE);
      }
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

// Pet skills: an active skill on C. Unlocks at pet level 10 and gets stronger (and faster) at 30 and 60.
static const char* PET_SKILL_N[NPET] = {"Bloom", "Mana Nova", "Leap Bite", "Firestorm"};
static const char* PET_SKILL_D[NPET] = {
  "Heals a big chunk of your HP and shakes off slows.",
  "Refills a lot of MP and blasts monsters around you.",
  "Leaps onto the nearest monster: a huge bite that stuns.",
  "Rains fire on the nearest monster and everything near it."};
static const float PET_SKILL_CD[NPET] = {28, 24, 9, 16};
static int petSkillRank() {
  const Pet& p = g.me.pet;
  if (!p.has) return 0;
  return p.level >= 60 ? 3 : p.level >= 30 ? 2 : p.level >= 10 ? 1 : 0;
}
static float petSkillCD() { int rk = std::max(1, petSkillRank()); return PET_SKILL_CD[g.me.pet.species % NPET] * (1.0f - 0.15f * (rk - 1)); }
static void usePetSkill() {
  Pet& p = g.me.pet;
  if (!g.me.alive || g.deadT > 0) return;
  if (!p.has) { pop(g.pos + v2(0, -0.8f), g.zone, "No pet", rgba(.8f, .8f, .8f), 0.32f); return; }
  int rk = petSkillRank();
  if (!rk) { pop(g.pos + v2(0, -0.8f), g.zone, "Pet skill unlocks at pet level 10", rgba(1, .8f, .5f), 0.32f); return; }
  if (g.petSkT > 0) return;
  Map* m = mapOf(g.zone);
  bool combat = m && m->kind != Z_HAVEN;
  float lv = (float)p.level, pw = 1.0f + 0.5f * (rk - 1);
  bool ls = hasLifesteal();
  Col c = PET_COL[p.species];
  auto nearest = [&](V2 from, float range) -> Enemy* {
    Enemy* best = nullptr; float bd = range * range;
    for (auto& e : g.en) if (e.zone == g.zone && !e.dead) { float d = len2(e.p - from); if (d < bd && (!m || losClear(*m, from, e.p))) { bd = d; best = &e; } }
    return best;
  };
  switch (p.species) {
    case 0:
      healMe(maxHp() * (0.15f + 0.1f * rk) + lv * 2);
      g.slowT = 0;
      burst(g.pos, g.zone, c, 40, 4, 0.08f, true);
      sfx(523, 784, 0.4f, 0.2f, W_SINE); sfx(659, 1046, 0.4f, 0.15f, W_SINE, 0.1f);
      break;
    case 1:
      g.me.mp = std::min(maxMp(), g.me.mp + maxMp() * (0.25f + 0.1f * rk));
      if (combat) blastEnemies(g.pos, 3.6f, (40 + lv * 4) * pw, -1, ls);
      for (int k = 0; k < 24; k++) { Part q = {}; q.p = g.pos; q.v = angv(k * 2 * PI / 24) * 9; q.max = q.life = 0.4f; q.r = 0.12f; q.c = c; q.zone = g.zone; q.add = true; g.parts.push_back(q); }
      sfx(300, 900, 0.35f, 0.2f, W_TRI);
      break;
    case 2: {
      Enemy* e = combat ? nearest(g.pos, 9.0f) : nullptr;
      if (!e) { pop(g.pos + v2(0, -0.8f), g.zone, "No target in reach", rgba(.8f, .8f, .8f), 0.32f); return; }
      g.petP = e->p;
      hitEnemy(*e, (60 + lv * 8) * pw, 1.0f + 0.3f * rk, ls, true);
      burst(e->p, g.zone, c, 26, 5, 0.09f, true);
      sfx(180, 60, 0.25f, 0.3f, W_SAW);
      break;
    }
    case 3: {
      Enemy* e = combat ? nearest(g.pos, 11.0f) : nullptr;
      if (!e) { pop(g.pos + v2(0, -0.8f), g.zone, "No target in reach", rgba(.8f, .8f, .8f), 0.32f); return; }
      int n = 4 + 2 * rk;
      for (int k = 0; k < n; k++) {
        V2 q = e->p + (k ? angv(frand() * 2 * PI) * frange(0.5f, 2.2f) : v2(0, 0));
        addPBlast(q, 0.35f + k * 0.12f, 1.3f, (22 + lv * 3) * (1 + 0.25f * (rk - 1)), rgba(1, .5f, .15f), PJ_FIRE, true);
      }
      sfx(220, 90, 0.5f, 0.25f, W_NOISE);
      break;
    }
  }
  g.petSkT = petSkillCD(); g.petSkFx = 0.5f;
  char b[40]; snprintf(b, sizeof b, "%s!", PET_SKILL_N[p.species]);
  pop(g.petP + v2(0, -0.7f), g.zone, b, c, 0.4f);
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

static int popcount32(uint32_t v) { int n = 0; while (v) { v &= v - 1; n++; } return n; }
static bool killedType(const uint32_t* mask, int t) { return t < 64 && (mask[t >> 5] >> (t & 31)) & 1; }
static void checkFeats() {
  Player& p = g.me;
  if (!p.alive) return;
  // compendium: monsters you've laid eyes on, places you've been, things you've held
  for (auto& e : g.en) if (e.zone == g.zone && !e.dead && len2(e.p - g.pos) < 13 * 13) set64(g.sv.seenE, e.type);
  if (g.zone == 1 && g.lastBiome >= 0 && g.lastBiome < 8) g.sv.biomeF |= (uint8_t)(1 << g.lastBiome);
  if (Map* zm = mapOf(g.zone)) if (zm->kind == Z_DUNGEON) g.sv.dgF |= (uint8_t)(1 << (zm->theme & 7));
  discoverPlayer(g.sv, p);
  uint32_t before = g.sv.heroFeat, beforeA = g.sv.accFeat;
  if (p.kills >= 100) awardFeat(FT_K100);
  if (p.kills >= 1000) awardFeat(FT_K1000);
  if (p.kills >= 5000) awardFeat(FT_K5000);
  if (p.bossKills >= 5) awardFeat(FT_B5);
  if (p.bossKills >= 30) awardFeat(FT_B30);
  int wardens = 0, wardensAll = 0, allBoss = 1;
  for (int t = 0; t < NED; t++) {
    if (!ED[t].boss) continue;
    if (ED[t].boss == 1) { wardensAll++; if (killedType(g.sv.heroBoss, t)) wardens++; }
    if (ED[t].boss == 3 && killedType(g.sv.heroBoss, t)) awardFeat(FT_SUN);
    if (!killedType(g.sv.accBoss, t)) allBoss = 0;
  }
  if (wardensAll && wardens >= wardensAll) awardFeat(FT_WARDENS);
  if (g.sv.heroDg) awardFeat(FT_DELVE1);
  if ((g.sv.heroDg & 15) == 15) awardFeat(FT_DELVE4);
  if (p.level >= 20) {
    awardFeat(FT_LV20);
    g.sv.accClass20 |= (uint8_t)(1 << p.cls);
    if (p.hardcore) awardFeat(100 + FA_HC20);
  }
  int maxed = 0;
  for (int s = 0; s < NSTAT; s++) if (p.base[s] >= CLASSES[p.cls].cap[s]) maxed++;
  if (maxed >= 1) awardFeat(FT_MAX1);
  if (maxed >= NSTAT) awardFeat(FT_MAXALL);
  int leg = 0; for (int k = 0; k < 4; k++) if (p.eq[k].uniq) leg++;
  if (leg >= 1) awardFeat(FT_LEG1);
  if (leg >= 4) awardFeat(FT_LEG4);
  if (p.pet.has && p.pet.level >= PET_MAXLV[p.pet.rar]) awardFeat(FT_PETMAX);
  if (!(g.sv.heroFeat & (1u << FT_EXPLORE)) && g.maps[1] && !g.maps[1]->seen.empty()) {
    int seen = 0, land = 0; const Map& m = *g.maps[1];
    for (int i = 0; i < m.w * m.h; i += 3) { if (m.t[i] != T_DEEP) { land++; if (m.seen[i]) seen++; } }
    if (land && seen * 10 >= land * 4) awardFeat(FT_EXPLORE);
  }
  if (g.sv.lifeKills >= 25000) awardFeat(100 + FA_K25000);
  if (allBoss) awardFeat(100 + FA_ALLBOSS);
  if ((g.sv.accClass20 & 63) == 63) awardFeat(100 + FA_ALLCLASS);
  if (g.sv.heroFeat != before || g.sv.accFeat != beforeA) {
    sfx(392, 392, 0.4f, 0.18f, W_TRI); sfx(587, 587, 0.5f, 0.16f, W_TRI, 0.08f); sfx(784, 784, 0.8f, 0.16f, W_SINE, 0.16f);
    burst(g.pos, g.zone, rgba(1, .8f, .35f), 30, 5, 0.08f, true);
    saveGame();
  }
}
static void updatePlay(float dt, const Input& in) {
  g.featCheckT -= dt;
  if (g.featCheckT <= 0) { g.featCheckT = 1.5f; checkFeats(); }
  if (g.me.alive && g.deadT <= 0) {
    autoPotions();
    if (in.takeAll) takeAllFromBag(bagUnderMe());
    if (in.petSkill) usePetSkill();
    // low health: a heartbeat you can hear over the bullets
    g.heartT -= dt;
    float hf = g.me.hp / std::max(1.0f, maxHp());
    if (hf < 0.3f && g.heartT <= 0) { sfx(70, 45, 0.12f, 0.35f, W_SINE); sfx(65, 40, 0.12f, 0.3f, W_SINE, 0.16f); g.heartT = 0.6f + hf * 2; }
  }
  Map* m = mapOf(g.zone);
  if (g.net == NET_CLIENT && !g.connected) { clientNet(dt); return; }
  if (!m) { enterZone(0, g.maps[0]->spawn); return; }
  bool alive = g.me.alive && g.deadT <= 0;
  // timers
  g.fireT -= dt; g.abilT -= dt; g.cloakT -= dt; g.berserkT -= dt; g.slowT -= dt; g.hurtT -= dt; g.eggConfirmT -= dt;
  g.invulnT -= dt; g.phoenixCD -= dt; g.petSkT -= dt; g.petSkFx -= dt;
  if (g.deadT > 0) g.deadT -= dt;
  // aim
  // view rotation: held keys spin smoothly, middle-drag spins directly, X snaps back to north
  // no smoothing: turns at a constant rate while held, stops dead on release, Z snaps straight back
  if (in.rotReset) g.camRot = 0;
  g.camRot = remainderf(g.camRot + in.rotate * 2.4f * dt + in.rotDrag, 2 * PI);
  float ts = tileSize();
  // the cursor is read on the plane at your body height in the tilted view
  float aimH = 0, camH = 0;
  if (Map* am = mapOf(g.zone)) { aimH = groundH(*am, g.pos) + BODY_LIFT; camH = groundH(*am, g.cam); }
  V2 mw = g.cam + rot(v2((in.mouse.x - viewW() * 0.5f) / ts, (in.mouse.y - g_H * 0.5f + (aimH - camH) * ts * VIEW_UP) / (ts * VIEW_SQ)), g.camRot);
  g.aim = angOf(mw - g.pos);
  // move (relative to the screen, so W is always "up" however the view is turned)
  V2 mv = rot(in.move, g.camRot);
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
  // legendary passives
  if (alive && m->kind != Z_HAVEN) {
    bool ls = hasLifesteal();
    if (hasUniq("Phoenix Mantle")) {
      g.auraT -= dt;
      if (g.auraT <= 0) { g.auraT = 0.5f; blastEnemies(g.pos, 1.9f, 16 * attMult(), -1, ls); }
      if (frand() < dt * 14) { Part q = {}; q.p = g.pos + angv(frand() * 2 * PI) * frange(0.3f, 1.9f); q.v = v2(0, -1.2f); q.max = q.life = 0.5f; q.r = 0.06f; q.c = frand() < 0.5f ? rgba(1, .5f, .15f) : rgba(1, .85f, .3f); q.zone = g.zone; q.add = true; g.parts.push_back(q); }
    }
    if (hasUniq("Starwoven Robe")) {
      g.starT -= dt;
      if (g.starT <= 0) {
        g.starT = 0.3f;
        for (int k = 0; k < 3; k++) {
          V2 sp = g.pos + angv((float)g.time * 2.6f + k * 2 * PI / 3) * 1.35f;
          for (auto& e : g.en) if (e.zone == g.zone && !e.dead && len2(e.p - sp) < (0.45f + enemyHitR(e.type)) * (0.45f + enemyHitR(e.type))) { hitEnemy(e, 26 * attMult(), 0, ls); break; }
        }
      }
    }
  }
  // equipped legendaries glitter
  g.sparkT -= dt;
  if (alive && g.sparkT <= 0) {
    g.sparkT = 0.12f;
    for (int k = 0; k < 4; k++) if (g.me.eq[k].uniq && frand() < 0.5f) {
      Part q = {}; q.p = g.pos + v2(frange(-0.45f, 0.45f), frange(-0.5f, 0.35f)); q.v = v2(0, -0.5f); q.max = q.life = 0.6f; q.r = 0.035f;
      q.c = rgba(1, .85f, .35f); q.zone = g.zone; q.add = true; g.parts.push_back(q);
      break;
    }
  }
  // shooting
  bool inHaven = m->kind == Z_HAVEN;
  g_shootingNow = false;
  if (in.autoToggle) {
    g.autofire = !g.autofire;
    pop(g.pos + v2(0, -1.0f), g.zone, g.autofire ? "Autofire ON" : "Autofire OFF", rgba(1, .9f, .5f), 0.4f);
    sfx(g.autofire ? 700 : 500, g.autofire ? 900 : 400, 0.08f, 0.12f, W_SQUARE);
  }
  bool overPanel = in.mouse.x >= viewW();
  bool wantFire = in.lDown ? !overPanel : g.autofire;
  if (g.vaultOpen || g.shopOpen || g.bookOpen || g.potOpen || g.boardOpen || g.paused) wantFire = false;
  if (alive && wantFire && !inHaven && g.me.eq[0].kind) {
    g_shootingNow = true;
    if (g.fireT <= 0) {
      WeaponStats w = weaponStats(g.me.eq[0]);
      g.fireT = 1.0f / fireRate(w);
      fireWeapon(g.pos, g.aim, g.me.eq[0], 1, attMult());
      if (g.me.eq[0].uniq && hasUniq("Hailstorm") && ++g.volley % 3 == 0) {
        float avg = (w.dmin + w.dmax) * 0.5f * attMult();
        for (int k = 0; k < 6; k++)
          addPBlast(mw + angv(frand() * 2 * PI) * frange(0, 1.8f), 0.25f + k * 0.07f, 0.95f, avg * 0.7f, rgba(.7f, .92f, 1), PJ_ICE, true);
      }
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
        if (pr.kind == PR_VAULT) { g.vaultOpen = !g.vaultOpen; g.shopOpen = g.bookOpen = g.potOpen = false; }
        if (pr.kind == PR_STATUE) { g.shopOpen = !g.shopOpen; g.vaultOpen = g.bookOpen = g.potOpen = false; }
        if (pr.kind == PR_BOOK) { g.bookOpen = !g.bookOpen; g.vaultOpen = g.shopOpen = g.potOpen = false; if (g.bookOpen) checkFeats(); }
        if (pr.kind == PR_POTVAULT) { g.potOpen = !g.potOpen; g.vaultOpen = g.shopOpen = g.bookOpen = g.boardOpen = false; }
        if (pr.kind == PR_BOARD) { g.boardOpen = !g.boardOpen; g.vaultOpen = g.shopOpen = g.bookOpen = g.potOpen = false; ensureBounties(); }
      }
    }
  }
  if (g.vaultOpen) {
    bool close = false;
    for (auto& pr : m->props) if (pr.kind == PR_VAULT && len2(pr.p - g.pos) < 2.6f * 2.6f) close = true;
    if (!close) g.vaultOpen = false;
  }
  if (g.shopOpen) {
    bool close = false;
    for (auto& pr : m->props) if (pr.kind == PR_STATUE && len2(pr.p - g.pos) < 2.6f * 2.6f) close = true;
    if (!close) g.shopOpen = false;
  }
  if (g.bookOpen) {
    bool close = false;
    for (auto& pr : m->props) if (pr.kind == PR_BOOK && len2(pr.p - g.pos) < 2.6f * 2.6f) close = true;
    if (!close) g.bookOpen = false;
  }
  if (g.potOpen) {
    bool close = false;
    for (auto& pr : m->props) if (pr.kind == PR_POTVAULT && len2(pr.p - g.pos) < 2.6f * 2.6f) close = true;
    if (!close) g.potOpen = false;
  }
  if (g.boardOpen) {
    bool close = false;
    for (auto& pr : m->props) if (pr.kind == PR_BOARD && len2(pr.p - g.pos) < 2.6f * 2.6f) close = true;
    if (!close) g.boardOpen = false;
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
  if (isAuth()) { updateEnemiesHost(dt); spawnerHost(dt); zonesHost(dt); eventsHost(dt); }
  else {
    for (auto& e : g.en) { e.netT += dt; e.p = lerpv(e.netA, e.netB, clampf(e.netT / 0.05f, 0, 1.2f)); e.flash -= dt; e.roarT -= dt; }
    if (g.revType >= 0) g.revT -= dt;
  }
  // a boss entering a new phase (seen from the hp crossing a mark, so clients get it too)
  for (auto& e : g.en) {
    if (e.zone != g.zone || !ED[e.type].boss) continue;
    float f = e.hp / std::max(1.0f, e.maxhp);
    int ph = f < BOSS_PHASE_AT[1] ? 2 : f < BOSS_PHASE_AT[0] ? 1 : 0;
    if (ph > e.seenPh) {
      e.seenPh = (uint8_t)ph;
      if (len2(e.p - g.pos) < 30 * 30) {
        pop(e.p + v2(0, -enemyDrawTiles(e.type) * 0.6f - 0.4f), e.zone, ph == 1 ? "ENRAGED!" : "FRENZY!", rgba(1, .5f, .2f), 0.6f);
        sfx(110, 55, 0.9f, 0.4f, W_SAW); sfx(220, 70, 0.9f, 0.25f, W_NOISE, 0.05f);
        g.shakeT = std::max(g.shakeT, 0.35f);
        burst(e.p, e.zone, rgba(1, .7f, .3f), 40, 7, 0.1f, true);
      }
    }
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
  g.announceT -= dt; g.zoneTitleT -= dt; g.netMsgT -= dt; g.legendT -= dt; g.shakeT -= dt; g.featT -= dt; g.forgeFlash -= dt;
  runLateSfx();
}
