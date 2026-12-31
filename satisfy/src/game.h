// game.h - the rules: player, digging, items, machines, farming, day and night, saving. Monsters live in mobs.h, drawing in draw.h.
#pragma once
#include "world.h"
#include "art.h"
#include "audio.h"
#include <map>

struct Input { bool key[256], pressed[256]; bool lmb, rmb, lmbHit, rmbHit, mmbHit, captured; int wheel; float mdx, mdy, mx, my; char typed[8]; int ntyped; void endFrame() { ntyped = 0; memset(pressed, 0, sizeof pressed); lmbHit = rmbHit = mmbHit = false; wheel = 0; mdx = mdy = 0; } };
struct Settings { float sens = 1, fov = 78, vol = 0.7f, music = 0.6f; int pixel = 1, vsync = 1, full = 0, bob = 1, away = 1; };   // away: pause when the window loses focus

struct Mach { u8 type, dir; int x, y, z; Stack s[30]; float t, t2, pow; u16 recipe; int net, boreY, boreI, state; bool alive; };
struct Elev { int x, z; float y, v; int dir; };
struct Drop { vec3 p, v; Stack s; float age; };
struct Mob { int type; vec3 p, v; float hp, maxhp, t, t2, hurt, yaw, slow, anim, atk; int state, phase, count; bool ground, blocked; vec3 seg[26]; int nseg; float life; bool gilded;
    // mem: seconds it still hunts you after losing sight; wind: time left in the wind-up before an attack (act says which); actT: time left in a dash
    float mem, look, wind, actT, dive, stuck, sideT, fleeT; int act, flank, side; bool sight; vec3 last, dash; bool rose; float down; };
static bool asleep(const Mob& m) { return (MD[m.type].trait & T_MIMIC) && !m.state; }
struct Proj { vec3 p, v; int kind; float dmg, life; bool enemy; int pierce; float size; int lastHit; };
struct Part { vec3 p, v; float life, max, size, grav; u32 c; u16 layer; bool glow, solid; };
struct Num { vec3 p; float t; int v; u32 c; };
struct Bomb { vec3 p, v; float t; int kind; };
struct Toast { std::string s; float t; u32 c; int icon; };
struct Glow { vec3 p; float r; vec3 c; };
// A boss move that lives in the room. style is the layer it belongs to and picks the look. t counts up; it hurts after warn.
// ring: r is how far it runs, sp its speed. wall: d, sp, gap center r, half gap (below 0: a low one to jump). beam: q[0] angle and slope, gap 1 or 2 follows the boss.
enum { HZ_RING, HZ_SPIKE, HZ_FALL, HZ_BEAM, HZ_WALL, HZ_POOL, HZ_CLOUD, HZ_MINE, HZ_ROLL, HZ_STRIP, HZ_CAGE, HZ_SAFE, HZ_PUSH, HZ_KINDS };
struct Haz { int kind, style; vec3 p, d, q[3]; float t, warn, life, r, r2, sp, dmg, len, gap; bool hit, on; };
static const u32 HC[8] = { 0xb8a080, 0x7dffb0, 0xb8ecff, 0xf0e4c0, 0xd080ff, 0xff8020, 0xffc030, 0xe04060 };
static const u8 HB[8] = { STONE, MYCEL, ICE, FOSSIL, CRYSTAL, MAGMA, RUIN, FLESH };

enum Screen { SC_NONE, SC_INV, SC_MACH, SC_PAUSE, SC_DEAD, SC_TITLE, SC_WIN };
static const int NINV = 40;

struct Game {
    World w; Audio* a = 0; Input* in = 0; Settings set; Screen screen = SC_TITLE; double time = 0; float fade = 1; bool started = false, quiet = false; std::string dir;
    // player
    vec3 pos, vel, spawn, recallPos; float yaw, pitch, hp, food, invuln, hurtFlash, dayT, digT, digNeed, swingT, cd, stepD, bobT, bobA, airT, eatT, regenT, drownT, shake, digPot, stonePot, deadT, recoil; float water = 100, body = 37, air = 14, nut[3] = { 45, 45, 45 }, warmT = 0, coolT = 0, ailT = 0; bool dead = false; bool ground, fly, wide, inWater, inLava, climb, hasRecall; int sel, life, bossDead, relics, deaths, days; double played; Stack inv[NINV], armor[3], gear[3], held; bool ever[I_COUNT]; int digKey; iv3 tgt, tprev; bool hasTgt; int openM = -1, ride = -1; bool hookOn; vec3 hookP; float hookT; int maxDepth; bool nearSt[256]; float stT = 0, spaceT = 0;
    std::vector<Mach> ms; std::unordered_map<u32, int> mmap; std::vector<Elev> el; std::vector<Drop> drops; std::vector<Mob> mobs; std::vector<Proj> pr; std::vector<Part> parts; std::vector<Num> nums; std::vector<Bomb> bombs; std::vector<Toast> toasts; std::vector<iv3> crops; std::vector<Glow> glows; float powT = 0, spawnT = 0, saveT = 0, flowT = 0, cropT = 0; int boss = -1; float netSup[64], netDem[64]; std::vector<std::pair<vec3, vec3>> wires; float lensT = 0; std::vector<iv3> lens; std::string banner, banner2; float bannerT = 0; int curStrata = -1; float genBurn = 0;

    // healT: seconds until the next healing flask. safePos: where you last stood on firm ground, for going back after a death.
    // The hole's craving: what, how many (0 = fed today), the day it was picked, how often it has been fed, and seconds of blessing left.
    std::vector<Haz> hz; int forceMove = 0;   // forceMove: the self-test picks the boss's next move
    Haz& haz(int kind, int style, vec3 p, float r, float warn, float life, float dmg); void updateHaz(float dt);
    float volleyT = 0;   // monsters take turns: no two may start an attack within this time of each other
    float healT = 0, burnT = 0, bless = 0; vec3 safePos; int crId = 0, crN = 0, crDay = -1, fedN = 0;
    // Shared storage (storage.h). netOn: networks with a working core. stock: what the open terminal or port can see. charge: the remote's battery in seconds.
    bool netOn[64] = {}; std::vector<int> netChest[64]; int stock[I_COUNT] = {}, netSlots = 0, netUsed = 0, netChests = 0; bool stockOn = false, viaRemote = false, termSt[256] = {}; float charge = 100, termT = 0; iv3 linkPos = { -1, -1, -1 };
    int storeNet(const Mach& m) const { return m.net >= 0 && m.net < 64 && netOn[m.net] ? m.net : -1; } int haveOf(int id) const { return countOf(id) + stock[id]; } bool stNear(int b) const { return nearSt[b] || (stockOn && termSt[b]); }
    void storageNets(); int openNet() const; int netCount(int net, int id); int netAdd(int net, int id, int n); int netTake(int net, int id, int n); void tally(); int netPut(int id, int n); int netStash(bool all); const char* whyOff(const Mach& m);
    void openRemote(); void storageTick(float dt); void exportTick(Mach& m, float dt); bool liquidAhead(iv3& o, bool source = false); void useBucket();
    static u32 key(int x, int y, int z) { return (u32)x | (u32)z << 8 | (u32)y << 16; }
    Mach* machAt(int x, int y, int z) { if ((unsigned)x > 255 || (unsigned)z > 255 || y < 0) return 0; auto i = mmap.find(key(x, y, z)); return i == mmap.end() ? 0 : &ms[i->second]; }
    int depth() const { return SURF - ifloor(pos.y); }
    int strata() const { return strataAt(tmax(0, depth())); }
    float stepY = 0, tgtT = 0;   // stepY: how far your eyes still lag behind after a half step up. tgtT: how far away the block you aim at is
    vec3 eye() const { return pos + V(0, 1.6f - stepY, 0); } vec3 look() const { return dirFrom(yaw, pitch); } vec3 rightv() const { return V(cosf(yaw), 0, sinf(yaw)); }
    bool relic(int i) const { return (relics >> i & 1) != 0; } int maxHp() const { return 100 + life * 10 + (relic(2) ? 40 : 0); }
    void toast(const std::string& s, u32 c = 0xffffffff, int icon = 0) { for (auto& t : toasts) if (t.s == s) { t.t = 4; return; } if (toasts.size() > 5) toasts.erase(toasts.begin()); Toast t = { s, 4, c, icon }; toasts.push_back(t); }
    void sfx(int id, vec3 p, float g = 1, float rate = 1) { if (a && !quiet) a->at(id, p - eye(), rightv(), g, rate); }
    void sui(int id, float g = 0.5f, float rate = 1) { if (a && !quiet) a->ui(id, g, rate); }

    // ------------------------------------------------------------ inventory
    int countOf(int id) const { int n = 0; for (auto& s : inv) if (s.id == id) n += s.n; return n; }
    static int addTo(Stack* s, int n, int id, int cnt) { int mx = ID[id].stack; for (int p = 0; p < 2; p++) for (int i = 0; i < n && cnt > 0; i++) { if (p == 0 && s[i].n && s[i].id == id && s[i].n < mx) { int k = tmin(cnt, mx - s[i].n); s[i].n += k; cnt -= k; } else if (p == 1 && !s[i].n) { int k = tmin(cnt, mx); s[i].id = (u16)id; s[i].n = (u16)k; cnt -= k; } } return cnt; }
    int give(int id, int n) { if (id <= 0) return 0; ever[id] = true; if (ID[id].kind == K_RELIC) { if (!relic(ID[id].val)) { relics |= 1 << ID[id].val; toast("RELIC: " + ID[id].name, hexc(ID[id].col), id); toast(ID[id].desc.substr(7), 0xffffffff); } return 0; } return addTo(inv, NINV, id, n); }
    void take(int id, int n) { for (int i = NINV - 1; i >= 0 && n > 0; i--) if (inv[i].id == id && inv[i].n) { int k = tmin(n, (int)inv[i].n); inv[i].n -= k; n -= k; if (!inv[i].n) inv[i].id = 0; } }
    // Uses up one of what is in your hand. When the stack runs out, another one like it comes up from the bag.
    void useHeld() { Stack& s = inv[sel]; if (!s.n || --s.n) return; int id = s.id; s.id = 0; for (int i = 10; i < NINV; i++) if (inv[i].n && inv[i].id == id) { std::swap(s, inv[i]); return; } }
    // Throws items on the ground. An age below 0 means thrown: it won't fly back to you until you walk away from it or step on it.
    void toss(Stack& s, int n) { n = tmin(n, (int)s.n); if (n <= 0) return; size_t had = drops.size(); spill(eye() + look() * 0.6f, s.id, n); if (!drops.empty() && drops.size() >= had) { Drop& d = drops.back(); d.v = look() * 7 + V(0, 2, 0); d.age = -3; } s.n -= (u16)n; if (!s.n) s.id = 0; sui(S_SWING, 0.3f); }
    // Middle click: puts the block you are looking at in your hand, if you have one.
    void pickBlock() {
        if (!hasTgt) return; int id = itemOf(w.get(tgt)); if (!countOf(id)) id = BD[w.get(tgt)].drop; if (!id) return; int at = -1; for (int i = 0; i < NINV && at < 0; i++) if (inv[i].n && inv[i].id == id) at = i; if (at < 0) { toast("You have no " + ID[id].name + ".", 0xffffffff, id); return; }
        if (at >= 10) { int to = sel; for (int i = 0; i < 10 && inv[to].n; i++) if (!inv[i].n) to = i; std::swap(inv[at], inv[to]); at = to; } sel = at; sui(S_UI, 0.3f);
    }
    // V: puts down a torch from anywhere in the bag, whatever you are holding.
    void quickTorch() { if (!hasTgt || cd > 0) return; if (!countOf(TORCH)) { toast("You have no torches.", 0xffffffff, TORCH); return; } iv3 p = tprev; u8 at = w.get(p); if (!World::runsInto(at) || (unsigned)p.x > 255 || (unsigned)p.z > 255 || p.y >= WTOP - 2) return; if (at != AIR) breakBlock(p.x, p.y, p.z); w.set(p, TORCH); take(TORCH, 1); sfx(S_PLACE, ctr(p), 0.8f); swingT = 1; cd = 0.17f; }
    int takeAll(Mach& m) { int moved = 0; for (auto& s : m.s) if (s.n) { int left = give(s.id, s.n); moved += s.n - left; s.n = (u16)left; if (!left) s.id = 0; } return moved; }
    // Doors are two blocks that move together. Counting from the bottom of a column of them tells which half this is.
    iv3 doorFoot(iv3 p) { int y = p.y; while (y > 0 && isDoor(w.get(p.x, y - 1, p.z))) y--; return { p.x, p.y - ((p.y - y) & 1), p.z }; }
    bool toggle(iv3 p) {
        u8 b = w.get(p); bool door = isDoor(b); if (!door && b != HATCH && b != HATCHOPEN) return false; bool shut = b == DOOROPEN || b == HATCHOPEN; if (door) p = doorFoot(p); int n = door ? 2 : 1;
        if (shut) for (int j = 0; j < n; j++) { iv3 q = { p.x, p.y + j, p.z }; bool way = overlapsPlayer(q); for (auto& m : mobs) if (fabsf(m.p.x - q.x - 0.5f) < 0.9f && fabsf(m.p.z - q.z - 0.5f) < 0.9f && m.p.y < q.y + 1 && m.p.y + MD[m.type].size * 1.8f > q.y) way = true; if (way) { toast("Something is in the way."); sui(S_DENY, 0.3f); return true; } }
        for (int j = 0; j < n; j++) if (!door || isDoor(w.get(p.x, p.y + j, p.z))) w.set(p.x, p.y + j, p.z, (u8)(door ? (shut ? DOOR : DOOROPEN) : shut ? HATCH : HATCHOPEN)); sfx(S_PLACE, ctr(p), 0.9f, shut ? 0.55f : 0.75f); return true;
    }
    // Sponge: drinks up the water joined to it, as far as 6 blocks out. The first step may be diagonal, so it works from the rim of a pool.
    int soak(iv3 p) { std::vector<iv3> q(1, p); int n = 0; for (int i = 0; i < 27; i++) { iv3 c = { p.x + i % 3 - 1, p.y + i / 3 % 3 - 1, p.z + i / 9 - 1 }; if (isWater(w.get(c))) { w.set(c, AIR); q.push_back(c); n++; } } for (size_t i = 0; i < q.size() && n < 900; i++) for (int d = 0; d < 6; d++) { int x, y, z; dirv(d, x, y, z); iv3 c = { q[i].x + x, q[i].y + y, q[i].z + z }; if (abs(c.x - p.x) > 6 || abs(c.y - p.y) > 6 || abs(c.z - p.z) > 6 || !isWater(w.get(c))) continue; w.set(c, AIR); q.push_back(c); n++; } return n; }
    int bestPick() const { int b = 0; for (auto& s : inv) if (s.n && ID[s.id].kind == K_PICK) b = tmax(b, ID[s.id].val); return b; }
    bool hasItem(int id) const { return countOf(id) > 0; }
    int armorTotal() const { int t = stonePot > 0 ? 30 : 0; for (int i = 0; i < 3; i++) if (armor[i].n) t += ARMOR[i][ID[armor[i].id].val]; return t; }
    void spill(vec3 p, int id, int n, float sp = 2.2f) { if (id <= 0 || n <= 0) return; if (drops.size() > 500) for (size_t i = 0; i < drops.size(); i++) if (ID[drops[i].s.id].kind != K_RELIC) { drops.erase(drops.begin() + i); break; } Drop d = { p, V(rnd(-1, 1) * sp, rnd(1.5f, 3.5f), rnd(-1, 1) * sp), { (u16)id, (u16)n }, 0 }; drops.push_back(d); }
    bool wears(int id) const { for (auto& s : gear) if (s.n && s.id == id) return true; return false; }
    bool wear(Stack& s) { for (auto& g : gear) if (!g.n && s.n) { g = s; s.n = 0; s.id = 0; return true; } return false; }
    // Merges stacks and lines them up by kind.
    static void sortStacks(Stack* s, int n) { std::map<std::pair<int, int>, int> all; for (int i = 0; i < n; i++) { if (s[i].n) all[{ ID[s[i].id].kind, s[i].id }] += s[i].n; s[i].id = s[i].n = 0; } for (auto& k : all) addTo(s, n, k.first.second, k.second); }
    // Moves everything a chest already holds some of out of the bag. The hotbar stays put. Returns how many moved.
    int stash(Mach& m) { int moved = 0; bool has[I_COUNT] = {}; for (auto& s : m.s) if (s.n) has[s.id] = true; for (int i = 10; i < NINV; i++) if (inv[i].n && has[inv[i].id]) { int left = addTo(m.s, 30, inv[i].id, inv[i].n); moved += inv[i].n - left; inv[i].n = (u16)left; if (!left) inv[i].id = 0; } return moved; }
    void giveOrSpill(int id, int n) { int l = give(id, n); if (l) spill(eye(), id, l); }
    void rollCrave() {
        crDay = days; int t = strataAt(maxDepth); u32 r = hash3(days, 5, 9, g_seed); struct C { int id, n, from; }; const C c[] = { { I_STEAK, 4, 0 }, { I_BREAD, 3, 0 }, { I_APPLE, 8, 0 }, { I_GEL, 10, 0 }, { I_COAL, 24, 0 }, { I_BAR + tmax(0, t - 1), 8, 0 }, { I_FANG, 6, 0 }, { I_MUSHROOM, 12, 1 }, { I_STEW, 3, 1 }, { ICE, 16, 2 }, { I_BONE, 14, 3 }, { I_CRYSTAL, 14, 4 }, { I_GEAR, 10, 5 } };
        int n = 0; while (n < (int)(sizeof c / sizeof c[0]) && c[n].from <= t) n++; const C& k = c[r % n]; crId = k.id; crN = k.n; if (ever[OFFERING]) toast("The hole craves " + std::to_string(crN) + " x " + ID[crId].name + " today.", 0xffa0a0ff, crId);
    }
    void feed() {
        if (!crN) { toast("The hole is full. It will want something else tomorrow."); return; } int have = countOf(crId); if (have < crN) { toast("The hole craves " + std::to_string(crN) + " x " + ID[crId].name + ". You have " + std::to_string(have) + ".", 0xffa0a0ff, crId); sui(S_DENY, 0.3f); return; }
        take(crId, crN); crN = 0; fedN++; bless = 480; int bar = I_BAR + strataAt(maxDepth), n = 3 + tmin(fedN, 6); static const int extra[4] = { I_HEAL, I_RECALL, I_DYNAMITE, I_RATION }; int ex = extra[(days + fedN) & 3]; giveOrSpill(bar, n); giveOrSpill(ex, 2);
        toast("The hole is grateful. Faster digging and richer ore for 8 minutes.", 0xff80d8ff, OFFERING); toast("+" + std::to_string(n) + " " + ID[bar].name, 0xffd0f0ff, bar); toast("+2 " + ID[ex].name, 0xffd0f0ff, ex); if (fedN % 5 == 0 && life < 20) { life++; hp = tmin((float)maxHp(), hp + 10); toast("Five offerings. Max health is now " + std::to_string(maxHp()), 0xff7050ff, LIFE); }
        sui(S_LIFE, 0.7f, 0.6f); sui(S_ROAR, 0.35f, 0.6f); shake = tmax(shake, 0.5f); puff(eye() + look() * 1.5f, 0xff4030c0, 24, 2.5f, 0.1f, true);
    }
    // A campfire does for cooking what a furnace does, but melts no metal.
    bool atStation(const Recipe& r) const { return !r.station || stNear(r.station) || (r.station == FURNACE && stNear(CAMPFIRE) && (ID[r.out].kind == K_FOOD || ID[r.out].kind == K_POTION)); }
    bool canCraft(const Recipe& r, int times = 1) const { if (!atStation(r)) return false; for (auto& s : r.in) if (s.id && haveOf(s.id) < s.n * times) return false; return true; }
    // Uses what is in the bag first, then the storage of the open terminal.
    bool craft(const Recipe& r) { tally(); if (!canCraft(r)) { sui(S_DENY); return false; } int net = openNet(); for (auto& s : r.in) if (s.id) { int k = tmin(countOf(s.id), (int)s.n); take(s.id, k); if (k < s.n) netTake(net, s.id, s.n - k); } int left = give(r.out, r.n); if (left && net >= 0) left = netAdd(net, r.out, left); tally(); if (left) spill(eye(), r.out, left); sui(S_CRAFT, 0.45f, rnd(0.95f, 1.05f)); return true; }

    // ------------------------------------------------------------ blocks
    void burst(vec3 p, int block, int n, float sp = 2.6f) { for (int i = 0; i < n; i++) { if (parts.size() > 3000) return; float l = rnd(0.4f, 0.9f); Part q = { p + rndv() * 0.4f, rndv() * sp + V(0, 1.5f, 0), l, l, rnd(0.05f, 0.13f), 16, 0xffffffff, (u16)sideL(block), false, true }; parts.push_back(q); } }
    void puff(vec3 p, u32 c, int n, float sp, float size, bool glow, float grav = 0, float life = 0.6f) { for (int i = 0; i < n; i++) { if (parts.size() > 3000) return; float l = life * rnd(0.6f, 1.3f); Part q = { p, rndv() * sp, l, l, size * rnd(0.6f, 1.3f), grav, c, (u16)L_WHITE, glow, false }; parts.push_back(q); } }
    int sealIndex(int y) const { for (int i = 0; i < 8; i++) if (y < sealTopY(i) && y >= sealTopY(i) - 4) return i; return -1; }
    bool digOk(int x, int y, int z, int tier, bool say = false) {
        u8 b = w.get(x, y, z); if (b == BOTTOM || b == ALTAR) { if (say) toast(b == ALTAR ? "Press E to wake what sleeps here." : "This is the bottom. There is no more down."); return false; }
        if (b == SEAL) { int s = sealIndex(y); if (s >= 0 && (bossDead >> s & 1)) return tier >= 1; if (say) toast(std::string("The seal holds until ") + ST[tmax(s, 0)].boss + " is dead.", 0xff50b0d8); return false; }
        if (tier < BD[b].tier) { if (say) toast(std::string("Too hard. Needs a ") + METAL[clampi(BD[b].tier - 1, 0, 8)] + " Pick.", 0xff5090ff, I_PICK + clampi(BD[b].tier - 1, 0, 8)); return false; } return true;
    }
    static int strataBase(int y) { return strataAt(tmax(0, SURF - y)); }
    void lootInto(Mach& m) { int s = strataBase(m.y); u32 r = hash3(m.x, m.y, m.z, g_seed + 7) | 1; auto put = [&](int id, int n) { addTo(m.s, 30, id, n); }; auto rn = [&](int n) { return (int)(rnd32(r) % (u32)n); }; put(I_BAR + tmin(s, 7), 3 + rn(5)); put(TORCH, 6 + rn(12)); if (rn(2)) put(I_COAL, 6 + rn(14)); if (rn(2)) put(I_HEAL, 1 + rn(3)); if (rn(3) == 0) put(I_DYNAMITE, 2 + rn(4)); if (rn(2)) put(I_RECALL, 1 + rn(2)); if (rn(3) == 0) put(I_STEAK, 2 + rn(3)); if (rn(4) == 0) put(I_DIGPOT, 1); if (rn(4) == 0) put(I_STONEPOT, 1); if (rn(4) == 0) put(I_GEAR, 2 + rn(5)); if (rn(5) == 0) put(I_CIRCUIT, 1 + rn(4)); if (rn(6) == 0) put(I_GRAPPLE, 1); if (s >= 3 && rn(6) == 0) put(I_MEGABOMB, 1); if (s < 7 && rn(5) == 0) put(I_BAR + s + 1, 1 + rn(3)); if (rn(3)) put(I_WATER, 1 + rn(3)); if (rn(4) == 0) put(I_RATION, 1 + rn(3)); }
    int addMach(int x, int y, int z, u8 type, u8 dir) { Mach m; memset(&m, 0, sizeof m); m.type = type; m.dir = dir; m.x = x; m.y = y; m.z = z; m.alive = true; m.net = -1; m.boreY = y - 1; for (size_t i = 0; i < ms.size(); i++) if (!ms[i].alive) { ms[i] = m; mmap[key(x, y, z)] = (int)i; powT = 0; return (int)i; } ms.push_back(m); mmap[key(x, y, z)] = (int)ms.size() - 1; powT = 0; return (int)ms.size() - 1; }
    void removeMach(int x, int y, int z, bool spillIt) { auto i = mmap.find(key(x, y, z)); if (i == mmap.end()) return; Mach& m = ms[i->second]; if (spillIt) for (auto& s : m.s) if (s.n) spill(V(x + 0.5f, y + 0.5f, z + 0.5f), s.id, s.n); m.alive = false; if (openM == i->second) { openM = -1; if (screen == SC_MACH) screen = SC_NONE; } mmap.erase(i); powT = 0; }
    void dropsOf(u8 b, vec3 p, bool toBag = false) {
        auto out = [&](int id, int n) { if (toBag) { int l = give(id, n); if (l) spill(p, id, l); } else spill(p, id, n, 1.2f); };
        if (b == TALLGRASS) { if (rnd() < 0.3f) out(I_SEEDS, 1); if (rnd() < 0.06f) out(I_POTATO, 1); return; } if (b == LEAVES) { if (rnd() < 0.35f) out(LEAVES, 1); if (rnd() < 0.09f) out(I_APPLE, 1); if (rnd() < 0.08f) out(SAPLING, 1); return; }
        if (b == WHEAT3) { out(I_WHEAT, 1 + rndi(3)); out(I_SEEDS, 1 + rndi(2)); return; } if (b == POT3) { out(I_POTATO, 2 + rndi(3)); return; } if (b == GCAP3) { out(I_MUSHROOM, 2 + rndi(3)); return; } if (b == POT0 || b == GCAP0) { out(BD[b].drop, 1); return; }
        if (b == LIFE) { life = tmin(life + 1, 20); hp = tmin((float)maxHp(), hp + 30); toast("Max health is now " + std::to_string(maxHp()), 0xff7050ff, LIFE); sfx(S_LIFE, p, 1.2f); puff(p, 0xff7040ff, 30, 3, 0.1f, true); return; }
        if (BD[b].drop) out(BD[b].drop, b == CRYSTAL || b == GLOWCAP || (bless > 0 && (BD[b].fl & F_ORE)) ? 1 + rndi(2) : 1);
    }
    void breakBlock(int x, int y, int z, bool withDrops = true, bool fx = true) {
        u8 b = w.get(x, y, z); if (b == AIR || (BD[b].fl & F_LIQ)) return; vec3 c = V(x + 0.5f, y + 0.5f, z + 0.5f); if (b == CHEST && !machAt(x, y, z)) lootInto(ms[addMach(x, y, z, CHEST, 0)]);
        if (BD[b].fl & F_MACH) removeMach(x, y, z, true); if (isDoor(b)) { iv3 f = doorFoot({ x, y, z }); int o = f.y == y ? y + 1 : f.y; if (isDoor(w.get(x, o, z))) w.set(x, o, z, AIR); } w.set(x, y, z, AIR); if (withDrops) dropsOf(b, c); if (fx) burst(c, b, 9); u8 up = w.get(x, y + 1, z); if ((BD[up].fl & F_CROSS) && !(BD[up].fl & F_SOLID)) breakBlock(x, y + 1, z, withDrops, fx);
    }
    void explode(vec3 p, float r, float dmg, int tier, bool enemy, bool blocks = true) {
        sfx(S_BOOM, p, 1.6f, 5.5f / (r + 3)); puff(p, 0xff40b0ff, 26, r * 2.2f, 0.22f, true); puff(p, 0xff606060, 24, r * 1.6f, 0.35f, false, -1, 1.2f); glow(p, r * 4, V(3, 1.8f, 0.7f)); float d = len(pos + V(0, 1, 0) - p); if (d < 26) shake = tmax(shake, 1.2f - d / 26);
        if (blocks) { std::unordered_map<int, int> sum; int R = (int)ceilf(r); iv3 c = ::fl(p); for (int k = -R; k <= R; k++) for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { if (i * i + j * j + k * k > r * r + 0.5f) continue; int x = c.x + i, y = c.y + j, z = c.z + k; u8 b = w.get(x, y, z); if (b == AIR || b == LIFE || (BD[b].fl & (F_LIQ | F_MACH)) || !digOk(x, y, z, tmax(tier, 1))) continue; if (isDoor(b)) { breakBlock(x, y, z, true, false); continue; } w.set(x, y, z, AIR); { int up = w.fl(x, y + 1, z); if ((up & F_CROSS) && !(up & F_SOLID)) breakBlock(x, y + 1, z, true, false); } if (BD[b].drop && b != LEAVES && b != TALLGRASS && rnd() < 0.8f) sum[BD[b].drop]++; if (rndi(14) == 0) burst(V(x + 0.5f, y + 0.5f, z + 0.5f), b, 3, 5); } for (auto& s : sum) spill(p + rndv() * r * 0.3f, s.first, s.second, 3); }
        if (enemy) { if (d < r + 1.2f) hurtPlayer(dmg * (1 - d / (r + 2)), p); } else { hitArea(p, r + 1, dmg); if (d < r * 0.8f) hurtPlayer(dmg * 0.25f, p); }
    }
    void glow(vec3 p, float r, vec3 c) { if (glows.size() < 200) { Glow g = { p, r, c }; glows.push_back(g); } }
    void hurtPlayer(float dmg, vec3 from, bool pierce = false) {
        if (invuln > 0 || hp <= 0 || screen == SC_TITLE || dmg <= 0) return; if (!pierce) dmg = dmg * 100.0f / (100.0f + armorTotal() * 1.15f); hp -= dmg; invuln = pierce ? 0.25f : 0.55f; hurtFlash = 1; sui(S_HURT, 0.6f, rnd(0.9f, 1.1f)); shake = tmax(shake, 0.3f); vec3 k = pos - from; k.y = 0; if (!pierce) { vel += norm(k) * 5; vel.y = tmax(vel.y, 3.5f); } eatT = 0;
        if (hp <= 0) { hp = 0; dead = true; deaths++; deadT = 0; screen = SC_DEAD; hookOn = false; sui(S_DIE, 0.8f); }
    }
    void hitArea(vec3 p, float r, float dmg); int damageMob(int i, float dmg, vec3 from, float kb); int spawnMob(int type, vec3 p); void gild(int i); void updateMobs(float dt); void updateProj(float dt); void spawnTick(float dt); void bossAI(Mob& m, float dt); void bossDown(int s, vec3 p); void summon(int s); void mobDeath(Mob& m);
    Proj& shoot(int kind, vec3 p, vec3 v, float dmg, bool enemy, float life = 3) { static const float sz[] = { 0.15f, 0.3f, 0.22f, 0.3f, 0.16f, 0.35f, 0.12f, 0.15f, 0.35f, 0.4f, 0.35f, 0.2f, 0.35f, 0.4f }; if (pr.size() > 700) pr.erase(pr.begin()); Proj q = { p, v, kind, dmg, life, enemy, kind == P_BONE && !enemy ? 9 : 0, sz[kind], -1 }; pr.push_back(q); return pr.back(); }

    // ------------------------------------------------------------ physics
    bool boxHit(vec3 p, float hw, float h) { int x0 = ifloor(p.x - hw), x1 = ifloor(p.x + hw), y0 = ifloor(p.y), y1 = ifloor(p.y + h), z0 = ifloor(p.z - hw), z1 = ifloor(p.z + hw); for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { u8 b = w.get(x, y, z); if ((BD[b].fl & F_SOLID) && !(isHalf(b) && (p.y >= y + hiOf(b) || p.y + h < y + loOf(b)))) return true; } return false; }
    // returns 1 = blocked sideways, 2 = on the ground, 4 = head hit, 8 = walked up a half step (anything taller than a dropped item does)
    int moveBox(vec3& p, vec3& v, float hw, float h, float dt) {
        int fl = 0; vec3 d = v * dt; int n = 1 + (int)(tmax(fabsf(d.x), tmax(fabsf(d.y), fabsf(d.z))) / 0.4f); d = d * (1.0f / n); const float E = 0.001f;
        auto step = [&](vec3 q) { if (h < 0.5f || v.y > 0.01f) return false; float y = floorf((p.y + E) * 2) * 0.5f; if (fabsf(p.y - y) > 0.02f) return false; vec3 b = p; b.y -= 0.05f; if (!boxHit(b, hw, h)) return false; b.y = q.y = y + 0.5f; if (boxHit(b, hw, h) || boxHit(q, hw, h)) return false; p = q; fl |= 8; return true; };
        for (int i = 0; i < n; i++) {
            vec3 q = p; float oy = p.y; q.y += d.y; if (boxHit(q, hw, h)) { if (d.y < 0) { p.y = tmin(p.y, floorf((p.y + E) * 2) * 0.5f); if (boxHit(p, hw, h)) p.y = oy; fl |= 2; } else fl |= 4; v.y = 0; d.y = 0; } else p.y = q.y;
            q = p; q.x += d.x; if (boxHit(q, hw, h)) { if (!step(q)) { fl |= 1; v.x = 0; d.x = 0; } } else p.x = q.x; q = p; q.z += d.z; if (boxHit(q, hw, h)) { if (!step(q)) { fl |= 1; v.z = 0; d.z = 0; } } else p.z = q.z;
        }
        return fl;
    }
    void unstick() { for (int i = 0; i < WTOP && boxHit(pos, 0.3f, 1.75f); i++) pos.y = floorf(pos.y) + 1.0f; }
    bool los(vec3 a, vec3 b) { vec3 d = b - a; float l = len(d); if (l < 0.01f) return true; iv3 h, p; float t; return !w.ray(a, d * (1 / l), l, h, p, t, false) || t >= l - 0.1f; }

    // ------------------------------------------------------------ machines
    static void dirv(int d, int& x, int& y, int& z) { static const int D[6][3] = { {0,0,-1},{1,0,0},{0,0,1},{-1,0,0},{0,1,0},{0,-1,0} }; x = D[d][0]; y = D[d][1]; z = D[d][2]; }
    // What may be put into a machine slot by hand.
    static bool isOre(int id) { return id >= I_ORE && id <= I_ORE_END; }
    static bool fits(const Mach& m, int slot, int id) { if (m.type == GENERATOR) return slot == 0 && id == I_COAL; if (m.type == SMELTER) return slot == 0 && isOre(id); if (m.type == ASSEMBLER) return slot < 4 && m.recipe && RC[m.recipe - 1].in[slot].id == id; if (m.type == CONDENSER) return slot == 0 && id == I_FLASK; if (m.type == CHEST) return true; if (m.type == FARMER) return slot < 12 && ID[id].kind == K_SEED; if (m.type == FORESTER) return slot < 20 && id == SAPLING; return false; }
    // Shift-click into a machine: returns how many did not fit.
    static int insert(Mach& m, int id, int n) { if (m.type == CHEST) return addTo(m.s, 30, id, n); if (m.type == FARMER) return ID[id].kind == K_SEED ? addTo(m.s, 12, id, n) : n; if (m.type == FORESTER) return id == SAPLING ? addTo(m.s, 20, id, n) : n; for (int i = 0; i < 4 && n; i++) if (fits(m, i, id)) n = addTo(m.s + i, 1, id, n); if (m.type == SMELTER && isOre(id) && n) n = addTo(m.s + 2, 4, id, n); return n; }
    bool accept(Mach& m, int id, int fromDir) {
        switch (m.type) {
        case BELT: if (m.s[0].n || (fromDir >= 0 && fromDir < 6 && (m.dir ^ 0) == (fromDir < 4 ? (fromDir + 2) % 4 : 9 - fromDir))) return false; m.s[0].id = (u16)id; m.s[0].n = 1; m.t = 0; return true;
        case CHEST: return addTo(m.s, 30, id, 1) == 0;
        // slot 0 is melting, 2-5 wait their turn, 6-7 are things that don't melt (coal, crystals) passing straight through, so a mixed belt never jams
        case SMELTER: if (id < I_ORE || id > I_ORE_END) return m.s[6].n + m.s[7].n < 20 && addTo(m.s + 6, 2, id, 1) == 0; if (!m.s[0].n || (m.s[0].id == id && m.s[0].n < 60)) { m.s[0].id = (u16)id; m.s[0].n++; return true; } return addTo(m.s + 2, 4, id, 1) == 0;
        case GENERATOR: if (id != I_COAL || m.s[0].n >= 99 || (m.s[0].n && m.s[0].id != I_COAL)) return false; m.s[0].id = I_COAL; m.s[0].n++; return true;
        case ASSEMBLER: { if (!m.recipe) return false; const Recipe& r = RC[m.recipe - 1]; for (int i = 0; i < 4; i++) if (r.in[i].id == id && (!m.s[i].n || m.s[i].id == id) && m.s[i].n < r.in[i].n * 4 + 4) { m.s[i].id = (u16)id; m.s[i].n++; return true; } return false; }
        case IMPORTER: { int n = storeNet(m); return n >= 0 && netAdd(n, id, 1) == 0; }
        case CONDENSER: return id == I_FLASK && addTo(m.s, 1, id, 1) == 0;
        case FARMER: if (ID[id].kind != K_SEED) return false; return addTo(m.s, 12, id, 1) == 0;
        case FORESTER: return id == SAPLING && addTo(m.s, 20, id, 1) == 0;
        } return false;
    }
    bool pushOut(Mach& m, Stack& s) { if (!s.n) return false; for (int pass = 0; pass < 2; pass++) for (int d = 0; d < 6; d++) { int x, y, z; dirv(d, x, y, z); Mach* t = machAt(m.x + x, m.y + y, m.z + z); if (!t || (pass == 0) != (t->type == BELT)) continue; if (pass && t->type != CHEST && t->type != IMPORTER) continue; if (t->type == BELT) { int bx, by, bz; dirv(t->dir, bx, by, bz); if (bx == -x && by == -y && bz == -z) continue; } if (accept(*t, s.id, -1)) { if (!--s.n) s.id = 0; return true; } } return false; }
    static float demandOf(int t) { switch (t) { case DRILL1: return 4; case DRILL2: return 8; case DRILL3: return 16; case CLIMATE: return 4; case FORESTER: case SMELTER: case ASSEMBLER: case CONDENSER: return 3; case FARMER: case TURRET: case COLLECTOR: return 2; case STORECORE: return 6; case TERMINAL: case IMPORTER: case EXPORTER: return 1; } return 0; }
    float dayLight() const { return smooth(-0.08f, 0.22f, sinf(dayT * 2 * PI)); }
    void powerNets() {
        wires.clear(); struct Node { vec3 p; float r, link; int id; bool py; }; std::vector<Node> nd; for (auto& m : ms) { if (!m.alive) continue; m.net = -1; if (m.type == PYLON) nd.push_back({ V(m.x + 0.5f, m.y + 0.5f, m.z + 0.5f), 8.9f, 40, 0, true }); else if (m.type == GENERATOR || m.type == SOLAR || m.type == GEOTHERM) nd.push_back({ V(m.x + 0.5f, m.y + 0.5f, m.z + 0.5f), 5, 8.9f, 0, false }); }
        int n = (int)nd.size(); std::vector<int> par(n); for (int i = 0; i < n; i++) par[i] = i; auto find = [&](int i) { while (par[i] != i) i = par[i] = par[par[i]]; return i; };
        for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) { float d = len(nd[i].p - nd[j].p); if (d > (nd[i].py && nd[j].py ? 40 : 8.9f)) continue; int a = find(i), b = find(j); if (a != b) { par[a] = b; if (nd[i].py || nd[j].py) wires.push_back({ nd[i].p + V(0, nd[i].py ? 0.35f : 0.5f, 0), nd[j].p + V(0, nd[j].py ? 0.35f : 0.5f, 0) }); } }
        std::unordered_map<int, int> ids; for (int i = 0; i < n; i++) { int r = find(i); if (!ids.count(r)) { int k = (int)ids.size(); ids[r] = tmin(k, 63); } nd[i].id = ids[r]; } memset(netSup, 0, sizeof netSup); memset(netDem, 0, sizeof netDem);
        for (auto& m : ms) if (m.alive) { vec3 p = V(m.x + 0.5f, m.y + 0.5f, m.z + 0.5f); float bd = 1e9f; for (auto& k : nd) { float d = len(k.p - p); if (d < k.r && d < bd) { bd = d; m.net = k.id; } } if (m.net < 0) continue; netDem[m.net] += demandOf(m.type) * (m.type == ASSEMBLER && !m.recipe ? 0 : 1);
            if (m.type == GENERATOR && (m.t > 0 || (m.s[0].n && m.s[0].id == I_COAL))) netSup[m.net] += 12; else if (m.type == SOLAR && w.top[m.z * 256 + m.x] <= m.y) netSup[m.net] += 4 * dayLight(); else if (m.type == GEOTHERM && SURF - m.y >= 4000) netSup[m.net] += 30; }
        storageNets();
    }
    void updateMachines(float dt) {
        powT -= dt; if (powT <= 0) { powT = 0.5f; powerNets(); } float mul = relic(6) ? 2.0f : 1.0f; vec3 e = eye();
        for (size_t i = 0; i < ms.size(); i++) { Mach& m = ms[i]; if (!m.alive) continue; float p = m.net >= 0 && netSup[m.net] > 0 ? tmin(1.0f, netSup[m.net] / tmax(netDem[m.net], 0.01f)) : 0; m.pow = p; vec3 c = V(m.x + 0.5f, m.y + 0.5f, m.z + 0.5f); bool near_ = fabsf(c.y - e.y) < 40;
            switch (m.type) {
            case BELT: { if (!m.s[0].n) { int x, y, z; dirv(m.dir, x, y, z); Mach* b = machAt(m.x - x, m.y - y, m.z - z); if (b && b->type == CHEST) { m.t2 -= dt; if (m.t2 <= 0) for (auto& s : b->s) if (s.n) { m.s[0].id = s.id; m.s[0].n = 1; if (!--s.n) s.id = 0; m.t = 0; m.t2 = 0.25f; break; } } break; }
                m.t += dt * 3.2f * mul; if (m.t >= 1) { m.t = 1; int x, y, z; dirv(m.dir, x, y, z); Mach* t = machAt(m.x + x, m.y + y, m.z + z); if (t) { if (accept(*t, m.s[0].id, m.dir)) { m.s[0].n = 0; m.s[0].id = 0; m.t = 0; } } else if (!w.solid(m.x + x, m.y + y, m.z + z)) { Drop d = { c + V((float)x, (float)y, (float)z) * 0.6f, V((float)x, (float)y + 0.5f, (float)z), m.s[0], 0 }; if (drops.size() < 400) { drops.push_back(d); m.s[0].n = 0; m.s[0].id = 0; m.t = 0; } } } break; }
            case GENERATOR: if (m.t > 0) { bool use = m.net >= 0 && netDem[m.net] > 0; if (use) m.t -= dt; if (use && near_ && rnd() < dt * 5) puff(c + V(rnd(-0.2f, 0.2f), 0.6f, rnd(-0.2f, 0.2f)), 0xa0505050, 1, 0.4f, 0.14f, false, -2.5f, 1.4f); } else if (m.s[0].n && m.s[0].id == I_COAL && m.net >= 0 && netDem[m.net] > 0) { m.t = 24; if (!--m.s[0].n) m.s[0].id = 0; } break;
            case SMELTER: for (int k = 1; k < 8; k == 1 ? k = 6 : k++) if (m.s[k].n) pushOut(m, m.s[k]); if (m.s[0].n && (m.s[0].id < I_ORE || m.s[0].id > I_ORE_END)) { if (!m.s[6].n) std::swap(m.s[0], m.s[6]); break; } if (!m.s[0].n) for (int k = 2; k < 6; k++) if (m.s[k].n) { std::swap(m.s[0], m.s[k]); break; }
                if (m.s[0].n && p > 0 && (!m.s[1].n || (m.s[1].id == m.s[0].id - I_ORE + I_BAR && m.s[1].n < 200))) { m.t += dt * p * mul / 3.0f; if (near_ && rnd() < dt * 4) puff(c + V(0, 0.6f, 0), 0xff30a0ff, 1, 0.6f, 0.06f, true, -3, 0.7f); if (m.t >= 1) { m.t = 0; m.s[1].id = (u16)(m.s[0].id - I_ORE + I_BAR); m.s[1].n++; ever[m.s[1].id] = true; if (!--m.s[0].n) m.s[0].id = 0; } } break;
            case ASSEMBLER: if (m.s[4].n) pushOut(m, m.s[4]); if (m.recipe && p > 0) { const Recipe& r = RC[m.recipe - 1]; bool ok = !m.s[4].n || (m.s[4].id == r.out && m.s[4].n + r.n <= ID[r.out].stack); for (int k = 0; k < 4; k++) if (r.in[k].id && (m.s[k].id != r.in[k].id || m.s[k].n < r.in[k].n)) ok = false; if (ok) { m.t += dt * p * mul / 2.5f; if (m.t >= 1) { m.t = 0; for (int k = 0; k < 4; k++) if (r.in[k].id) { m.s[k].n -= r.in[k].n; if (!m.s[k].n) m.s[k].id = 0; } m.s[4].id = r.out; m.s[4].n += r.n; if (near_) sfx(S_CRAFT, c, 0.3f); } } } break;
            case EXPORTER: exportTick(m, dt * p * mul); break;
            case COLLECTOR: for (int k = 0; k < 10; k++) if (m.s[k].n && pushOut(m, m.s[k])) break; m.t += dt * p * mul; if (m.t < 0.25f) break; m.t = 0; for (size_t k = 0; k < drops.size();) { Drop& d = drops[k]; int left = d.s.n; if ((d.age > 0.6f || (d.age < 0 && d.age > -2)) && ID[d.s.id].kind != K_RELIC && len(d.p - c) < 6.5f) left = addTo(m.s, 10, d.s.id, d.s.n); if (left < d.s.n && near_) puff(d.p, 0xffff90c8, 5, 1, 0.06f, true); d.s.n = (u16)left; if (!left) { drops[k] = drops.back(); drops.pop_back(); } else k++; } break;
            case CONDENSER: if (m.s[1].n) pushOut(m, m.s[1]); if (p > 0 && m.s[0].n && m.s[0].id == I_FLASK && m.s[1].n < 99) { m.t += dt * p * mul / 6; if (near_ && rnd() < dt * 3) puff(c + V(rnd(-0.4f, 0.4f), 0.6f, rnd(-0.4f, 0.4f)), 0xffffd090, 1, 0.3f, 0.05f, false, 3, 0.6f); if (m.t >= 1) { m.t = 0; m.s[1].id = I_WATER; m.s[1].n++; ever[I_WATER] = true; if (!--m.s[0].n) m.s[0].id = 0; } } break;
            case FARMER: for (int k = 0; k < 12; k++) if (m.s[k].n && (ID[m.s[k].id].kind != K_SEED || m.s[k].n > 24)) { if (pushOut(m, m.s[k])) break; } m.t += dt * p * mul; if (m.t > 1.5f) { m.t = 0; bool did = false; for (int k = -4; k <= 4 && !did; k++) for (int j = -2; j <= 1 && !did; j++) for (int q = -4; q <= 4 && !did; q++) { int x = m.x + q, y = m.y + j, z = m.z + k; u8 b = w.get(x, y, z);
                    if (b == WHEAT3 || b == POT3 || b == GCAP3) { int o = b == WHEAT3 ? I_WHEAT : b == POT3 ? I_POTATO : I_MUSHROOM; if (addTo(m.s, 12, o, 2)) continue; if (b == WHEAT3) addTo(m.s, 12, I_SEEDS, 1); w.set(x, y, z, (u8)(b - 3)); burst(V(x + 0.5f, y + 0.4f, z + 0.5f), b, 6, 1.5f); did = true; }
                    else if (b == TILLED && w.get(x, y + 1, z) == AIR) for (int s = 0; s < 12; s++) if (m.s[s].n && ID[m.s[s].id].kind == K_SEED) { plant(x, y + 1, z, ID[m.s[s].id].val); if (!--m.s[s].n) m.s[s].id = 0; did = true; break; } } } break;
            case TURRET: m.t -= dt * p; m.t2 -= dt; if (m.t <= 0 && p > 0) { int b = -1; float bd = 18; for (size_t k = 0; k < mobs.size(); k++) { if (MD[mobs[k].type].strata == -1) continue; float d = len(mobs[k].p - c); if (d < bd && los(c + V(0, 0.45f, 0), mobs[k].p + V(0, MD[mobs[k].type].size * 0.5f, 0))) { bd = d; b = (int)k; } } if (b >= 0) { m.t = 0.35f / mul; vec3 d = norm(mobs[b].p + V(0, MD[mobs[b].type].size * 0.5f, 0) - c - V(0, 0.45f, 0)); *(float*)&m.boreI = atan2f(d.x, -d.z); shoot(P_TURRET, c + V(0, 0.45f, 0) + d * 0.7f, d * 45, 12 * powf(1.38f, (float)strataBase(m.y)), false, 1); sfx(S_SHOOT, c, 0.35f, 1.4f); m.t2 = 0.08f; } else m.t = 0.2f; } break;
            case FORESTER: forest(m, dt * p * mul); break;
            case DRILL1: case DRILL2: case DRILL3: updateDrill(m, dt * p * mul, near_); break;
            } }
    }
    static int drillR(int t) { return t == DRILL1 ? 1 : t == DRILL2 ? 2 : 3; } static int drillTier(int t) { return t == DRILL1 ? 4 : t == DRILL2 ? 6 : 9; }
    void updateDrill(Mach& m, float dt, bool near_) {
        for (int k = 0; k < 20; k++) if (m.s[k].n && pushOut(m, m.s[k])) break; if (dt <= 0) return; int R = drillR(m.type), W = 2 * R + 1; float rate = m.type == DRILL1 ? 3.2f : m.type == DRILL2 ? 9 : 24; m.t += dt * rate; m.t2 += dt;
        if (near_ && fmodf(m.t2, 0.45f) < dt) sfx(S_MACHINE, V(m.x + 0.5f, (float)clampi((int)pos.y, m.boreY, m.y), m.z + 0.5f), 0.4f);
        for (int g = 0; g < 8 && m.t >= 1; g++) { m.t -= 1; if (m.boreY < 1) { m.state = 2; break; }
            if (m.state) { m.t -= m.type == DRILL1 ? 16 : m.type == DRILL2 ? 28 : 40; int s = strataBase(m.boreY); float q = rnd(); int id = q < 0.35f ? I_COAL : q < 0.85f || s == 0 ? I_ORE + s : I_ORE + s - 1; addTo(m.s, 20, id, 1); if (rndi(10) == 0) m.state = 0; continue; }
            bool moved = false; while (m.boreI < W * W) { int x = m.x - R + m.boreI % W, z = m.z - R + m.boreI / W, y = m.boreY; if ((unsigned)x > 255 || (unsigned)z > 255) { m.boreI++; continue; } u8 b = w.get(x, y, z); if (b == AIR || b == LIFE || (BD[b].fl & F_MACH)) { m.boreI++; continue; } if (BD[b].fl & F_LIQ) { w.set(x, y, z, AIR); m.boreI++; continue; } if (!digOk(x, y, z, drillTier(m.type))) { m.state = 1; break; }
                w.set(x, y, z, AIR); int d = BD[b].drop; if (d >= 128) addTo(m.s, 20, d, 1); else if (b >= STONE && b <= FLESH && rnd() < 0.05f) addTo(m.s, 20, I_ORE + strataBase(y), 1); if (near_ && rndi(4) == 0) burst(V(x + 0.5f, y + 0.8f, z + 0.5f), b, 2, 2); m.boreI++; moved = true; break; }
            if (!moved && !m.state) { m.boreI = 0; m.boreY--; m.t += 0.9f; } }
        if (m.t > 3) m.t = 3;
    }
    void plant(int x, int y, int z, int crop) { w.set(x, y, z, (u8)crop); iv3 p = { x, y, z }; for (auto& c : crops) if (c.x == x && c.y == y && c.z == z) return; crops.push_back(p); }
    bool litForCrop(iv3 p) { if (w.top[p.z * 256 + p.x] < p.y) return true; for (int k = -5; k <= 5; k++) for (int j = -3; j <= 5; j++) for (int i = -5; i <= 5; i++) { u8 b = w.get(p.x + i, p.y + j, p.z + k); if (b == LAMP || b == TORCH || b == RUINLAMP || b == CAMPFIRE) return true; } return false; }
    // Water: crops need some within 4 blocks, running or still, level with the soil or one block above or below it. A sapling needs a source touching the block it is planted in.
    bool wetCrop(iv3 p) { for (int j = -2; j <= 0; j++) for (int k = -4; k <= 4; k++) for (int i = -4; i <= 4; i++) if (isWater(w.get(p.x + i, p.y + j, p.z + k))) return true; return false; }
    bool wetRoots(iv3 p) { for (int d = 0; d < 6; d++) { int x, y, z; dirv(d, x, y, z); if (w.get(p.x + x, p.y - 1 + y, p.z + z) == WATER) return true; } return false; }
    // What a plant is still missing, or null when it is growing or grown.
    const char* plantNeeds(iv3 p) {
        u8 b = w.get(p); if (b == SAPLING) return treeRoom(p) < 5 ? "It needs 5 open blocks above it to grow." : !wetRoots(p) ? "It needs a water source touching its dirt to grow." : !litForCrop(p) ? "It needs light to grow. Put a torch or lamp close by." : 0;
        if (b < WHEAT0 || b > GCAP3 || (b - WHEAT0) % 4 == 3) return 0; return !wetCrop(p) ? "It needs water within 4 blocks to grow." : b < GCAP0 && !litForCrop(p) ? "It needs light to grow. Put a torch or lamp close by." : 0;
    }
    // Saplings: where they take root, how much open space is above, and the tree itself (same shape as the ones the world starts with).
    static bool rootsIn(u8 b) { return b == DIRT || b == GRASS || b == TILLED || b == MYCEL; }
    int treeRoom(iv3 p) { int n = 1; while (n < 8) { u8 b = w.get(p.x, p.y + n, p.z); if (b != AIR && b != LEAVES) break; n++; } return n; }
    bool growTree(iv3 p) {
        int room = treeRoom(p); if (room < 5 || p.y > WTOP - 14 || !rootsIn(w.get(p.x, p.y - 1, p.z))) return false; vec3 c = V(p.x + 0.5f, (float)p.y, p.z + 0.5f);
        auto inWay = [&](vec3 q) { return fabsf(q.x - c.x) < 4.2f && fabsf(q.z - c.z) < 4.2f && q.y > c.y - 3 && q.y < c.y + 11; }; if (inWay(pos)) return false; for (auto& m : mobs) if (inWay(m.p)) return false;
        int hgt = tmin(room, 5 + rndi(4)), kind = rndi(3), r = kind == 2 ? 2 : 3; for (int j = 0; j < hgt; j++) w.set(p.x, p.y + j, p.z, LOG_);
        for (int j = -3; j <= 2; j++) for (int k = -r; k <= r; k++) for (int i = -r; i <= r; i++) { float e = kind == 1 ? (float)(r - (j + 3) * 0.55f) : sqrtf(tmax(0.0f, r * r - (j + 0.5f) * (j + 0.5f) * 1.1f)); int y = p.y - 1 + hgt + j; if (i * i + k * k <= e * e + 0.6f && rnd() > 0.10f && w.get(p.x + i, y, p.z + k) == AIR) w.set(p.x + i, y, p.z + k, LEAVES); }
        sfx(S_PLACE, c, 0.8f, 0.7f); return true;
    }
    // Auto-Forester: every 2 seconds it fells one grown tree or plants one sapling. Only a trunk of 3 logs or more that stands on soil and has
    // leaves on it counts as a tree, so log cabins are safe. It takes a tree only when there is room for all its logs.
    static const int FR = 5; bool isTrunk(iv3 p, int& n) { n = 0; if (w.get(p) != LOG_ || !rootsIn(w.get(p.x, p.y - 1, p.z))) return false; while (n < 24 && w.get(p.x, p.y + n, p.z) == LOG_) n++; if (n < 3) return false; if (w.get(p.x, p.y + n, p.z) == LEAVES) return true; for (int j = tmax(1, n - 4); j < n; j++) for (int d = 0; d < 4; d++) { int x, y, z; dirv(d, x, y, z); if (w.get(p.x + x, p.y + j, p.z + z) == LEAVES) return true; } return false; }
    bool fell(Mach& m, iv3 p, int n) {
        std::vector<iv3> lv, other; int top = p.y + n - 1; for (int k = -6; k <= 6; k++) for (int i = -6; i <= 6; i++) if ((i || k) && (w.get(p.x + i, top - 1, p.z + k) == LOG_ || w.get(p.x + i, top - 3, p.z + k) == LOG_)) other.push_back({ i, 0, k });
        for (int j = -4; j <= 3; j++) for (int k = -3; k <= 3; k++) for (int i = -3; i <= 3; i++) { if (w.get(p.x + i, top + j, p.z + k) != LEAVES) continue; bool mine = true; for (auto& o : other) if ((o.x - i) * (o.x - i) + (o.z - k) * (o.z - k) < i * i + k * k) mine = false; if (mine) lv.push_back({ p.x + i, top + j, p.z + k }); }
        Stack s[20]; memcpy(s, m.s, sizeof s); if (addTo(s, 20, LOG_, n)) return false; int got[3] = {}; for (size_t i = 0; i < lv.size(); i++) { got[0] += rnd() < 0.35f; got[1] += rnd() < 0.09f; got[2] += rnd() < 0.08f; } addTo(s, 20, SAPLING, tmax(1, got[2])); addTo(s, 20, I_APPLE, got[1]); addTo(s, 20, LEAVES, got[0]); memcpy(m.s, s, sizeof s); ever[LOG_] = ever[SAPLING] = true;
        bool seen = fabsf(p.y - pos.y) < 40; for (int j = 0; j < n; j++) { iv3 q = { p.x, p.y + j, p.z }; w.set(q, AIR); if (seen) burst(ctr(q), LOG_, 5); } for (auto& q : lv) { w.set(q, AIR); if (seen && rndi(3) == 0) burst(ctr(q), LEAVES, 2); } if (seen) { sfx(S_BREAK, ctr(p), 0.9f, 0.6f); sfx(S_MACHINE, ctr({ m.x, m.y, m.z }), 0.4f, 1.6f); } return true;
    }
    void forest(Mach& m, float dt) {
        int sap = 0; for (int k = 0; k < 20; k++) if (m.s[k].n && m.s[k].id == SAPLING) sap += m.s[k].n; for (int k = 0; k < 20; k++) if (m.s[k].n && (m.s[k].id != SAPLING || sap > 16) && pushOut(m, m.s[k])) break;
        if (dt <= 0) return; m.t += dt; if (m.t < 2) return; m.t = 0; m.state = 0; bool full = false; int n;
        for (int k = -FR; k <= FR; k++) for (int i = -FR; i <= FR; i++) for (int j = -3; j <= 3; j++) { iv3 p = { m.x + i, m.y + j, m.z + k }; if (!isTrunk(p, n)) continue; if (fell(m, p, n)) return; full = true; }
        if (full) { m.state = 1; return; } if (!sap) { m.state = 2; return; }
        for (int k = -FR; k <= FR; k++) for (int i = -FR; i <= FR; i++) for (int j = -3; j <= 3; j++) { iv3 p = { m.x + i, m.y + j, m.z + k }; if ((unsigned)p.x > 255 || (unsigned)p.z > 255 || !rootsIn(w.get(p.x, p.y - 1, p.z)) || !World::runsInto(w.get(p)) || treeRoom(p) < 5 || !wetRoots(p) || !litForCrop(p)) continue;
            bool close = false; for (int c = -1; c <= 1; c++) for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { u8 o = w.get(p.x + a, p.y + b, p.z + c); if (o == SAPLING || o == LOG_) close = true; } if (close) continue;
            if (w.get(p) != AIR) breakBlock(p.x, p.y, p.z); plant(p.x, p.y, p.z, SAPLING); for (int q = 0; q < 20; q++) if (m.s[q].n && m.s[q].id == SAPLING) { if (!--m.s[q].n) m.s[q].id = 0; break; } sfx(S_PLACE, ctr(p), 0.5f, 1.3f); return; }
    }
    void updateCrops(float dt) { cropT += dt; if (cropT < 1) return; cropT -= 1; for (size_t i = 0; i < crops.size();) { iv3 p = crops[i]; u8 b = w.get(p); if (b == SAPLING) { if (rnd() < 1 / 180.0f && wetRoots(p) && litForCrop(p)) growTree(p); i++; continue; } if (b < WHEAT0 || b > GCAP3) { crops[i] = crops.back(); crops.pop_back(); continue; } int st = (b - WHEAT0) % 4; if (st < 3 && rnd() < 1 / 38.0f && wetCrop(p) && (b >= GCAP0 || litForCrop(p))) w.set(p, (u8)(b + 1)); i++; } }

    // ------------------------------------------------------------ elevators
    bool layerFree(const Elev& e, int y) { for (int k = -1; k <= 1; k++) for (int i = -1; i <= 1; i++) if (w.solid(e.x + i, y, e.z + k)) return false; return true; }
    void updateElev(float dt) {
        const float MX = 42, AC = 16;
        for (size_t i = 0; i < el.size(); i++) { Elev& e = el[i]; if (!e.dir) { e.v = 0; continue; } glow(V(e.x + 0.5f, e.y + 1.5f, e.z + 0.5f), 9, V(0.7f, 0.6f, 0.4f)); float dist = 0; int look = (int)(e.v * e.v / (2 * AC)) + 3; if (e.dir < 0) { int y = ifloor(e.y); dist = e.y - y; for (int k = 1; k <= look; k++) { if (!layerFree(e, y - k)) break; dist += 1; } } else { int y = ifloor(e.y); dist = y - e.y; for (int k = 0; k <= look; k++) { if (y + 2 + k >= WTOP || !layerFree(e, y + 2 + k) || y + k > SURF + 12) break; dist += 1; } if (dist < 0) dist = 0; }
            float tv = tmin(MX, sqrtf(tmax(0.0f, 2 * AC * dist)) + 0.6f); e.v = tmin(e.v + AC * dt, tv); float mv = tmin(e.v * dt, dist); e.y += e.dir * mv; if (dist < 0.02f) { e.y = roundf(e.y); e.dir = 0; e.v = 0; sfx(S_CLINK, V(e.x + 0.5f, e.y, e.z + 0.5f), 0.6f, 0.5f); } }
    }

    // ------------------------------------------------------------ player
    void newGame(u32 seed) {
        w.reset(); g_seed = seed; ms.clear(); mmap.clear(); el.clear(); drops.clear(); mobs.clear(); pr.clear(); parts.clear(); nums.clear(); bombs.clear(); toasts.clear(); crops.clear(); glows.clear(); boss = -1; memset(inv, 0, sizeof inv); memset(armor, 0, sizeof armor); memset(gear, 0, sizeof gear); memset(&held, 0, sizeof held); memset(ever, 0, sizeof ever);
        water = 100; body = 37; air = 14; nut[0] = nut[1] = nut[2] = 45; warmT = coolT = ailT = 0; hp = 100; food = 100; invuln = hurtFlash = digT = swingT = cd = stepD = bobT = bobA = airT = eatT = regenT = drownT = shake = digPot = stonePot = deadT = recoil = 0; dayT = 0.07f; ground = fly = wide = inWater = inLava = climb = hasRecall = hookOn = hasTgt = false; sel = life = bossDead = relics = deaths = days = 0; played = 0; digKey = -1; maxDepth = 0; ride = openM = -1; curStrata = -1; vel = V(0, 0, 0); hookT = 0; dead = false; callE = -1; lens.clear(); wires.clear(); pend.clear(); powT = spawnT = saveT = flowT = cropT = lensT = stT = spaceT = 0; memset(nearSt, 0, sizeof nearSt);
        stepY = 0; healT = burnT = bless = 0; crId = crN = fedN = 0; crDay = -1; charge = 100; linkPos = { -1, -1, -1 }; viaRemote = stockOn = false; memset(stock, 0, sizeof stock); memset(netOn, 0, sizeof netOn); for (auto& c : netChest) c.clear();
        w.computeTop(); spawn = V(128.5f, 0, 137.5f); int y = SURF + 20; while (!w.solid(128, y - 1, 137)) y--; spawn.y = (float)y; pos = spawn; recallPos = safePos = pos; yaw = 0; pitch = -0.25f; give(I_MEAT, 0); memset(ever, 0, sizeof ever); started = true; screen = SC_NONE; bannerT = 0; bannerFor("SATISFY", "Dig a hole.");
    }
    void bannerFor(const std::string& s, const std::string& t) { banner = s; banner2 = t; bannerT = 5; }
    void respawn() { if (SURF - safePos.y > 30 && len(safePos - spawn) > 40) { recallPos = safePos; hasRecall = true; toast(hasItem(I_RECALL) ? "A Recall Flask will take you back to where you fell." : "Craft a Recall Flask to get back to where you fell.", 0xffffd0a0, I_RECALL); } healT = burnT = 0; dead = false; water = tmax(water, 60.0f); body = 37; for (float& n : nut) n = tmax(n, 25.0f); hp = (float)maxHp(); food = tmax(food, 50.0f); pos = spawn; vel = V(0, 0, 0); invuln = 2; screen = SC_NONE; ride = -1; if (boss >= 0) { mobs.clear(); boss = -1; } pr.clear(); preload(); unstick(); int x = ifloor(pos.x), y = ifloor(pos.y), z = ifloor(pos.z); if (isLava(w.get(x, y, z)) || isLava(w.get(x, y + 1, z)) || boxHit(pos, 0.3f, 1.75f)) goHome(); }
    // The place every world starts at, for when a bed has been buried or flooded.
    void goHome() { pos = V(128.5f, 0, 137.5f); int y = SURF + 46; while (y > 5 && !w.solid(128, y - 1, 137)) y--; pos.y = (float)y; vel = V(0, 0, 0); spawn = pos; preload(); unstick(); }
    // Rock can appear where you stand, when lava meets water. Step out into the nearest gap instead of being sealed in.
    void wriggle() { if (!boxHit(pos, 0.3f, 1.75f)) return; iv3 c = ::fl(pos); vec3 best = pos; float bd = 1e9f; for (int k = -2; k <= 2; k++) for (int j = -2; j <= 3; j++) for (int i = -2; i <= 2; i++) { vec3 q = V(c.x + i + 0.5f, (float)(c.y + j), c.z + k + 0.5f); float d = len(q - pos); if (d < bd && !boxHit(q, 0.3f, 1.75f)) { bd = d; best = q; } } if (bd < 1e8f) { pos = best; vel = V(0, 0, 0); return; }
        // nowhere to go: fresh basalt cracks off you
        for (int y = ifloor(pos.y); y <= ifloor(pos.y + 1.75f); y++) for (int z = ifloor(pos.z - 0.3f); z <= ifloor(pos.z + 0.3f); z++) for (int x = ifloor(pos.x - 0.3f); x <= ifloor(pos.x + 0.3f); x++) if (w.get(x, y, z) == BASALT) breakBlock(x, y, z); }
    void preload() { int l = clampi(ifloor(pos.y) >> 5, 0, LAYERS - 1); for (int k = l - 1; k <= l + 1; k++) if (k >= 0 && k < LAYERS) for (int i = 0; i < 64; i++) w.ensure(k * 64 + i); }
    void teleport(vec3 p) { pos = p; vel = V(0, 0, 0); stepY = 0; ride = -1; hookOn = false; preload(); unstick(); fade = 0; }
    void openMach(int x, int y, int z) { if (!machAt(x, y, z)) { int i = addMach(x, y, z, w.get(x, y, z), 0); if (ms[i].type == CHEST) lootInto(ms[i]); } openM = mmap[key(x, y, z)]; screen = SC_MACH; viaRemote = false; termT = 0; sui(S_UI); }
    bool interact() {
        if (!hasTgt) return false; u8 b = w.get(tgt); if (b == ALTAR) { int s = strataBase(tgt.y); if (boss < 0) summon(s); return true; } if (b == OFFERING) { feed(); return true; } if (toggle(tgt)) return true;
        if (b == BENCH || b == FURNACE || b == ANVIL || b == CAMPFIRE) { screen = SC_INV; sui(S_UI); return true; } if (b == BED) { spawn = pos; toast("You'll wake up here now.", 0xffffffff, BED); if (depth() < 30 && dayLight() < 0.5f) { if (dayT > 0.25f) days++; dayT = 0.02f; fade = 0; toast("Good morning."); } return true; }
        if ((BD[b].fl & F_MACH) && b != BELT && b != PYLON && b != SOLAR && b != TURRET) { openMach(tgt.x, tgt.y, tgt.z); return true; } return false;
    }
    bool overlapsPlayer(iv3 p, float lo = 0, float hi = 1) { return p.x + 1 > pos.x - 0.3f && p.x < pos.x + 0.3f && p.z + 1 > pos.z - 0.3f && p.z < pos.z + 0.3f && p.y + hi > pos.y + 0.01f && p.y + lo < pos.y + 1.75f; }
    static bool usable(u8 b) { return (BD[b].fl & F_MACH) || b == BENCH || b == FURNACE || b == ANVIL || b == BED || b == CAMPFIRE || b == OFFERING || isDoor(b) || b == HATCH || b == HATCHOPEN; }
    // One press does one thing. A button that opened or closed something, or used a block, does nothing more until it is let go.
    bool lmbSpent = false, rmbSpent = false;
    void playerInput(float dt) {
        if (!in->lmb || in->lmbHit) lmbSpent = false; if (!in->rmb || in->rmbHit) rmbSpent = false; Input* real = in; Input k = *in; if (lmbSpent) k.lmb = false; if (rmbSpent) k.rmb = false; in = &k; updatePlayer(dt); in = real;
        if (screen != SC_NONE) { in->lmbHit = in->rmbHit = false; lmbSpent = rmbSpent = true; }
    }
    void useRight() {
        Stack& s = inv[sel]; const ItemDef& d = ID[s.n ? s.id : 0]; bool sneak = in->key[VK_CONTROL];
        if (hasTgt && !sneak && in->rmbHit && usable(w.get(tgt)) && !(s.n && s.id == BELT) && interact()) { cd = 0.25f; rmbSpent = true; return; } if (!s.n) return;
        if (d.kind == K_FOOD || d.kind == K_POTION) { return; }
        if (s.id >= I_BUCKET && s.id <= I_LAVABUCKET) { useBucket(); return; } if (s.id == I_REMOTE) { if (in->rmbHit) openRemote(); return; }
        if (d.kind == K_HOE && hasTgt) { u8 b = w.get(tgt); if ((b == DIRT || b == GRASS) && !(w.fl(tgt.x, tgt.y + 1, tgt.z) & F_SOLID)) { if (w.get(tgt.x, tgt.y + 1, tgt.z) != AIR) breakBlock(tgt.x, tgt.y + 1, tgt.z); w.set(tgt, TILLED); sfx(S_PLACE, ctr(tgt)); swingT = 1; cd = 0.15f; } return; }
        if (d.kind == K_SEED) { if (hasTgt) { iv3 p = tgt; if (w.get(p) >= WHEAT0 && w.get(p) <= GCAP3) return; if (w.get(p) == TILLED && w.get(p.x, p.y + 1, p.z) == AIR) { plant(p.x, p.y + 1, p.z, d.val); if (const char* need = plantNeeds({ p.x, p.y + 1, p.z })) toast(need, 0xffffffff, s.id); useHeld(); sfx(S_PLACE, ctr(p), 0.7f, 1.3f); swingT = 1; cd = 0.12f; } else if (in->rmbHit) toast("Plant it on tilled soil. Use a hoe on dirt."); } return; }
        if (d.kind >= K_HELM && d.kind <= K_LEGS) { if (in->rmbHit) { toast("Wearing: " + d.name); std::swap(s, armor[d.kind - K_HELM]); sui(S_PICKUP, 0.5f); cd = 0.25f; } return; }
        if (d.kind == K_GEAR) { if (in->rmbHit) { std::string n = d.name; if (wear(s)) { toast("Wearing: " + n); sui(S_PICKUP, 0.5f); } else toast("All three gear slots are full. Swap one in the bag."); } return; } if (s.id == I_CANTEEN) { if (in->rmbHit) toast("Look at water to fill it."); return; }
        if (s.id == I_FLASK) { if (waterAhead()) { useHeld(); int l = give(I_WATER, 1); if (l) spill(eye(), I_WATER, l); sfx(S_SPLASH, eye(), 0.4f, 1.4f); cd = 0.25f; swingT = 1; } else if (in->rmbHit) toast("Look at water to fill it."); return; }
        if (d.kind == K_BOMB) { throwBomb(); return; } if (!hasTgt) return;
        if (d.kind == K_ELEV) { iv3 p = tprev; if (p.y > SURF + 38) { toast("Too high up for an elevator."); sui(S_DENY); cd = 0.3f; return; } Elev e = { p.x, p.z, (float)p.y, 0, 0 }; if (!layerFree(e, p.y)) { iv3 q = p; bool ok = false; for (int k = -1; k <= 1 && !ok; k++) for (int i = -1; i <= 1 && !ok; i++) { e.x = q.x + i; e.z = q.z + k; if (layerFree(e, p.y)) ok = true; } if (!ok) { toast("Needs a 3x3 shaft."); sui(S_DENY); cd = 0.3f; return; } } for (auto& o : el) if (abs(o.x - e.x) < 3 && abs(o.z - e.z) < 3) { toast("There's already an elevator in this shaft. Press C to call it."); cd = 0.4f; return; } el.push_back(e); useHeld(); sfx(S_CLINK, ctr(p), 1, 0.6f); cd = 0.3f; return; }
        if (d.kind != K_BLOCK) return; iv3 p = tprev; u8 b = (u8)d.val; if (isSlab(b)) { placeSlab(b); return; }
        if (b == SAPLING) { if (w.get(tgt) == SAPLING) return; if (w.get(tgt) == TALLGRASS || w.get(tgt) == FLOWER) p = tgt; u8 a = w.get(p); if (!rootsIn(w.get(p.x, p.y - 1, p.z)) || !(a == AIR || a == TALLGRASS || a == FLOWER)) { if (in->rmbHit) toast("Plant it on dirt, grass or glowmoss.", 0xffffffff, SAPLING); return; }
            plant(p.x, p.y, p.z, SAPLING); useHeld(); sfx(S_PLACE, ctr(p), 0.7f, 1.3f); swingT = 1; cd = 0.17f; if (const char* need = plantNeeds(p)) toast(need, 0xffffffff, SAPLING); return; }
        if (b == LADDER && w.get(tgt) == LADDER) { p = tgt; while (w.get(p) == LADDER) p.y--; } auto open = [&](iv3 q) { u8 at = w.get(q); return at == AIR || (BD[at].fl & F_LIQ) || ((BD[at].fl & F_CROSS) && !(BD[at].fl & F_SOLID)); };
        if (b == DOOR || b == DOOROPEN) { b = DOOR; if (open(p) && !open({ p.x, p.y + 1, p.z })) p.y--; if (!open(p) || !open({ p.x, p.y + 1, p.z })) { if (in->rmbHit) toast("A door needs two blocks of room."); return; } if (overlapsPlayer({ p.x, p.y + 1, p.z })) return; } if (b == HATCHOPEN) b = HATCH;
        if (!open(p)) return; if ((unsigned)p.x > 255 || (unsigned)p.z > 255 || p.y >= WTOP - 2) return; if ((BD[b].fl & F_SOLID) && overlapsPlayer(p)) return;
        w.set(p, b); if (b == DOOR) w.set(p.x, p.y + 1, p.z, DOOR); if (b == SPONGE) { int n = soak(p); if (n) { toast("Soaked up " + std::to_string(n) + (n == 1 ? " block" : " blocks") + " of water.", 0xffffffff, SPONGE); sfx(S_SPLASH, ctr(p), 0.6f, 1.2f); } } if (BD[b].fl & F_MACH) { int q = ((int)floorf(yaw / (PI / 2) + 0.5f) % 4 + 4) % 4; if (b == BELT && pitch > 0.95f) q = 4; if (b == BELT && pitch < -1.2f) q = 5; addMach(p.x, p.y, p.z, b, (u8)q); } useHeld(); sfx(S_PLACE, ctr(p), 0.8f); swingT = 1; cd = 0.17f;
    }
    // A slab goes in the half you aim at. On the flat side of one of its own kind, or in the open half beside it, the two become a whole block.
    void placeSlab(u8 b) {
        const u8 hang = (u8)(b + NSLAB), at = w.get(tgt); int ny = tprev.y - tgt.y; iv3 p = tprev; if ((at == b && ny == 1) || (at == hang && ny == -1)) p = tgt; u8 in_ = w.get(p); float hy = eye().y + look().y * tgtT - tgt.y; bool up = p.y == tgt.y && p.x == tgt.x && p.z == tgt.z ? in_ == b : ny < 0 || (!ny && hy > 0.5f); u8 put = up ? hang : b;
        if (in_ == b || in_ == hang) { up = in_ == b; put = (u8)fullOf(b); } else if (!World::runsInto(in_) && !(BD[in_].fl & F_LIQ)) return;
        if ((unsigned)p.x > 255 || (unsigned)p.z > 255 || p.y >= WTOP - 2 || overlapsPlayer(p, up ? 0.5f : 0, up ? 1 : 0.5f)) return; if (BD[in_].fl & F_CROSS) breakBlock(p.x, p.y, p.z);
        w.set(p, put); useHeld(); sfx(S_PLACE, ctr(p), 0.8f, 1.15f); swingT = 1; cd = 0.17f;
    }
    void throwBomb() { Stack& s = inv[sel]; Bomb b = { eye() + look() * 0.4f, look() * 11 + V(0, 2.5f, 0) + vel * 0.5f, s.id == I_MEGABOMB ? 3.0f : 2.2f, ID[s.id].val }; bombs.push_back(b); useHeld(); cd = 0.35f; swingT = 1; sfx(S_SWING, eye()); }
    void drinkOrEat(int slot) {
        Stack& s = inv[slot]; const ItemDef& d = ID[s.id]; Meal me = mealOf(s.id); bool flask = d.kind == K_POTION && d.val >= 4, useful = false; for (int i = 0; i < 3; i++) if (me.n[i] > 0 && nut[i] < 70) useful = true;
        bool warm = flask && (d.val == 5 || d.val == 9), cool = flask && d.val == 6, can = s.id > I_CANTEEN && s.id <= I_CANTEEN_FULL;
        if (flask && water >= 99.5f && !useful && !(warm && warmT < 30) && !(cool && coolT < 30)) { toast("You're not thirsty."); return; } auto nourish = [&]() { water = tmin(100.0f, water + me.water); for (int i = 0; i < 3; i++) nut[i] = tmin(100.0f, nut[i] + me.n[i]); };
        if (d.kind == K_FOOD) { if (food >= 99.5f && !useful && s.id != I_STEW && s.id != I_PIE) { if (in->rmbHit) toast("You're full."); return; } nourish(); food = tmin(100.0f, food + d.val); if (s.id == I_FROZEN) { coolT = tmax(coolT, 120.0f); body = tmin(body, tmax(37.0f, body - 1)); } if (s.id == I_STEW) hp = tmin((float)maxHp(), hp + 40); if (s.id == I_PIE) { hp = tmin((float)maxHp(), hp + 60); digPot = 180; } sui(S_EAT, 0.5f); }
        else { if (d.val == 0) { bool home = len(pos - spawn) < 30; if (home && hasRecall) { teleport(recallPos); hasRecall = false; toast("Back down the hole."); } else if (home) { toast("You're already home."); return; } else { recallPos = pos; hasRecall = true; teleport(spawn); toast("Home. Another flask takes you back down."); } } if (d.val == 1) { if (hp >= maxHp()) return; if (healT > 0) { toast("You can't stomach another one yet.", 0xffffffff, I_HEAL); return; } healT = 8; hp = tmin((float)maxHp(), hp + 80); puff(pos + V(0, 1, 0), 0xff6050ff, 14, 2, 0.08f, true); } if (d.val == 2) digPot = 240; if (d.val == 3) stonePot = 240; if (flask) { nourish(); static const float sip[6] = { 45, 55, 55, 40, 50, 45 }; water = tmin(100.0f, water + sip[d.val - 4]); if (d.val == 9) food = tmin(100.0f, food + 25); if (warm) { warmT = 240; body = tmax(body, tmin(37.0f, body + 1.5f)); } if (cool) { coolT = 240; body = tmin(body, tmax(37.0f, body - 1.5f)); } } sui(S_DRINK, 0.6f); }
        if (can) { s.id--; return; } if (!--s.n) s.id = 0; if (flask) { int l = give(I_FLASK, 1); if (l) spill(eye(), I_FLASK, l); }
    }
    // ---- thirst, warmth and a balanced diet
    bool wellFed() const { return nut[0] >= 50 && nut[1] >= 50 && nut[2] >= 50; } bool lacking(int i) const { return nut[i] < 15; }
    bool waterAhead() { vec3 e = eye(), f = look(); for (float t = 0; t < 4.2f; t += 0.15f) { vec3 p = e + f * t; int b = w.get(ifloor(p.x), ifloor(p.y), ifloor(p.z)); if (isWater(b)) return true; if (w.solidAt(p)) return false; } return false; }
    float coldLimit() const { return SAFE_LO - (warmGear() ? 25 : 0) - (relic(2) ? 15 : 0) - (warmT > 0 ? 15 : 0); } bool warmGear() const { return wears(I_COAT) || wears(I_SUIT); } bool coolGear() const { return wears(I_VEST) || wears(I_SUIT); }
    float heatLimit() const { return SAFE_HI + (wears(I_SUIT) ? 25 : wears(I_VEST) ? 18 : 0) + (relic(5) ? 20 : 0) + (coolT > 0 ? 12 : 0); }
    // The air where you stand: the layer (or the time of day), then fire, lava, ice and water close by. A powered climate unit overrides it all.
    void feelAir(bool fire, bool torch, bool lava, bool ice, bool camp, bool frost) {
        air = depth() < 12 ? lerpf(5, 20, dayLight()) : AIRTEMP[strata()]; if (frost) air -= 22; if (camp) air += 30; else if (lava) air += 14; else if (fire) air += 16; else if (torch) air += 6; if (ice && strata() != 2) air -= 5; if (inWater) air -= 12;
        for (auto& m : ms) if (m.alive && m.type == CLIMATE && m.pow > 0.3f && len(V(m.x + 0.5f, m.y + 0.5f, m.z + 0.5f) - pos) < 10.5f) { air = 20; break; }
    }
    // The hydration pack and the lunchbox work by themselves, one sip or bite every 3 seconds.
    void autoCare() {
        if (wears(I_PACK) && water < 40) { int b = -1; for (int i = 0; i < NINV; i++) { int id = inv[i].n ? inv[i].id : 0; if (id > I_CANTEEN && id <= I_CANTEEN_FULL) { b = i; break; } if (id == I_WATER && b < 0) b = i; } if (b >= 0) drinkOrEat(b); }
        if (!wears(I_LUNCHBOX)) return; int need = -1; for (int k = 0; k < 3; k++) if (nut[k] < 40 && (need < 0 || nut[k] < nut[need])) need = k;
        for (int pass = 0; pass < 2; pass++) { if (pass == 0 && need < 0) continue; if (pass == 1 && food >= 50) return; int b = -1; for (int i = 0; i < NINV; i++) { int id = inv[i].n ? inv[i].id : 0; if (!id || ID[id].kind != K_FOOD || id == I_MEAT || (pass == 0 && mealOf(id).n[need] < 10)) continue; if (b < 0 || ID[id].val < ID[inv[b].id].val) b = i; } if (b >= 0) { drinkOrEat(b); return; } }
    }
    void survive(float dt, bool running) {
        float lo = coldLimit(), hi = heatLimit(), want = 37; if (air < lo) want = 37 - (lo - air) * 0.25f; else if (air > hi) want = 37 + (air - hi) * 0.25f; want = clampf(want, 30, 44); body = approach(body, want, dt * (fabsf(want - 37) < fabsf(body - 37) ? 0.12f : 0.035f)); float sl = wears(I_THERMOS) ? 0.5f : 1.0f; warmT = tmax(0.0f, warmT - dt * sl); coolT = tmax(0.0f, coolT - dt * sl);
        float ow = water, on[3] = { nut[0], nut[1], nut[2] }; water = tmax(0.0f, water - dt * (running ? 0.13f : 0.08f) * (body > 39 ? 2.0f : 1.0f) * (wears(I_MASK) ? 0.5f : 1.0f)); for (float& n : nut) n = tmax(0.0f, n - dt * 0.03f);
        if (ow >= 25 && water < 25) toast("You're thirsty. Look at water and press E, or drink a flask.", 0xffffb060, I_WATER); static const int cure[3] = { I_STEAK, I_BREAD, I_APPLE }; static const char* say[3] = { "Low on protein: you hit softer. Eat meat.", "Low on grain: you can't run. Eat bread or potatoes.", "Low on greens: you heal slowly. Eat apples, stew or tea." }; for (int i = 0; i < 3; i++) if (on[i] >= 15 && nut[i] < 15) toast(say[i], 0xff60c0ff, cure[i]);
        ailT += dt; if (ailT < 3) return; ailT = 0; autoCare(); float hurt = 2 + maxHp() * 0.02f; if (water <= 0) { toast("You're dying of thirst.", 0xff5060ff, I_WATER); invuln = 0; hurtPlayer(hurt, pos, true); } if (body < 33) { toast("You're freezing. Find fire, tea or a padded coat.", 0xffffc080, I_COAT); invuln = 0; hurtPlayer(hurt, pos, true); } else if (body > 40) { toast("You're overheating. Find water, ice water or a cooling vest.", 0xff4090ff, I_VEST); invuln = 0; hurtPlayer(hurt, pos, true); }
    }
    void attack(float dt) {
        Stack& s = inv[sel]; const ItemDef& d = ID[s.n ? s.id : 0]; float bonus = (relic(3) ? 1.3f : 1.0f) * (wellFed() ? 1.1f : lacking(0) ? 0.8f : 1.0f); vec3 e = eye(), f = look();
        if (d.kind == K_BOMB) { if (in->lmbHit) throwBomb(); return; }
        if (d.kind == K_GUN) { const GunDef* g = gunOf(s.id); if (g->ammo && !hasItem(I_ARROW)) { if (in->lmbHit) { toast("Out of arrows.", 0xffffffff, I_ARROW); sui(S_DENY); } return; } if (g->ammo) take(I_ARROW, 1); cd = g->cd; recoil = 1; int n = g->proj == P_SPORE ? 3 : 1; for (int i = 0; i < n; i++) { vec3 v = norm(f + rndv() * (n > 1 ? 0.06f : g->proj == P_RIVET ? 0.02f : 0.004f)) * g->speed; shoot(g->proj, e + f * 0.6f + rightv() * 0.22f - V(0, 0.18f, 0), v, g->dmg * bonus, false, 2.5f); } sfx(g->proj == P_PRISM ? S_ZAP : g->proj == P_FIRE ? S_FIRE : g->proj == P_ICE ? S_ICE : S_SHOOT, e, 0.55f); return; }
        // melee: everything in front, near
        float dmg = (d.kind == K_SWORD ? SWORDDMG[d.val] : d.kind == K_PICK ? SWORDDMG[d.val - 1] * 0.5f : 4) * bonus, reach = d.kind == K_SWORD ? 3.6f : 2.8f; swingT = 1; cd = d.kind == K_SWORD ? 0.36f : 0.45f; sfx(S_SWING, e, 0.4f); bool any = false;
        for (int i = (int)mobs.size() - 1; i >= 0; i--) { Mob& m = mobs[i]; float sz = MD[m.type].size; float best = 1e9f; vec3 bp = m.p; auto test = [&](vec3 q) { float r = len(q - e) - sz * 0.5f; if (r < best && (dot(norm(q - e), f) > 0.55f || len(q - e) < sz * 0.8f)) { best = r; bp = q; } }; test(m.p + V(0, sz * 0.5f, 0)); for (int k = 0; k < m.nseg; k++) test(m.seg[k]); if (best < reach && (MD[m.type].shape == SH_WORM || MD[m.type].shape == SH_BWORM || los(e, bp))) { bool crit = rnd() < 0.12f; damageMob(i, dmg * (crit ? 2 : 1) * rnd(0.9f, 1.1f), pos, d.kind == K_SWORD ? 7.0f : 4.0f); any = true; } } if (any) shake = tmax(shake, 0.08f);
    }
    float digSpeed() const { return PICKSPD[bestPick()] * (relic(0) ? 1.25f : 1) * (digPot > 0 ? 1.4f : 1) * (bless > 0 ? 1.2f : 1) * (inWater ? 0.6f : 1) * (wellFed() ? 1.1f : 1) * (body < 35 ? 0.75f : 1); }
    void updateDig(float dt) {
        Stack& s = inv[sel]; int kd = s.n ? ID[s.id].kind : 0; bool weapon = kd == K_SWORD || kd == K_GUN || kd == K_BOMB; bool mobClose = false; if (!weapon && in->lmb && cd <= 0) { vec3 e = eye(), f = look(); float tl = hasTgt ? len(ctr(tgt) - e) : 99; for (auto& m : mobs) { vec3 d = m.p + V(0, MD[m.type].size * 0.5f, 0) - e; float l = len(d); if (l < 3.2f + MD[m.type].size * 0.4f && l < tl + 0.8f && dot(d * (1 / tmax(l, 0.01f)), f) > 0.75f) mobClose = true; } }
        if (in->lmb && cd <= 0 && (weapon || mobClose || (!hasTgt && in->lmbHit))) { attack(dt); digT = 0; return; } if (weapon) { digT = 0; return; }
        if (!in->lmb || !hasTgt) { digT = 0; digKey = -1; return; } int k = (int)key(tgt.x, tgt.y, tgt.z); if (k != digKey) { digKey = k; digT = 0; } int tier = bestPick(); if (cd > 0) return;
        if (!digOk(tgt.x, tgt.y, tgt.z, tier, in->lmbHit)) { if (in->lmbHit) { sfx(S_CLINK, ctr(tgt), 0.5f); swingT = 1; } digT = 0; return; }
        u8 b = w.get(tgt); bool big = wide && tier >= 4 && !(BD[b].fl & F_SOFT); digNeed = tmax(0.04f, BD[b].hard / digSpeed() * (big ? 2.4f : 1)); float old = digT; digT += dt; if (swingT <= 0) swingT = 1; if ((int)(digT / 0.19f) != (int)(old / 0.19f) || old == 0) { sfx(BD[b].tier ? S_CLINK : S_DIG, ctr(tgt), BD[b].tier ? 0.16f : 0.5f, BD[b].tier ? 0.55f : 1); burst(ctr(tgt) + (ctr(tprev) - ctr(tgt)) * 0.55f, b, 2, 1.5f); }
        if (digT >= digNeed) { digT = 0; digKey = -1; sfx(S_BREAK, ctr(tgt), 0.7f); breakBlock(tgt.x, tgt.y, tgt.z); if (big) { int nx = tprev.x - tgt.x, ny = tprev.y - tgt.y, nz = tprev.z - tgt.z; iv3 t = tgt; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { if (!i && !j) continue; int x = t.x + (nx ? 0 : i), y = t.y + (ny ? 0 : nx ? i : j), z = t.z + (nz ? 0 : j); u8 q = w.get(x, y, z); if (nx) { x = t.x; y = t.y + i; z = t.z + j; q = w.get(x, y, z); } if (nz) { x = t.x + i; y = t.y + j; z = t.z; q = w.get(x, y, z); } if (ny) { x = t.x + i; y = t.y; z = t.z + j; q = w.get(x, y, z); } if (q != AIR && !(BD[q].fl & (F_LIQ | F_MACH)) && BD[q].hard <= BD[b].hard * 1.6f && digOk(x, y, z, tier)) breakBlock(x, y, z, true, false); } } cd = 0; }
    }
    static constexpr float TERMV = 150;   // fastest fall, blocks per second: the whole hole in about a minute
    void updatePlayer(float dt) {
        wriggle(); yaw += in->mdx * 0.0022f * set.sens; pitch = clampf(pitch - in->mdy * 0.0022f * set.sens, -1.55f, 1.55f); if (yaw > PI) yaw -= 2 * PI; if (yaw < -PI) yaw += 2 * PI;
        for (int i = 0; i < 10; i++) if (in->pressed['0' + (i + 1) % 10]) sel = i; if (in->wheel) sel = ((sel - in->wheel) % 10 + 10) % 10; if (in->pressed['F'] && ride < 0) { if (bestPick() >= 4) { wide = !wide; toast(wide ? "Digging 3x3" : "Digging 1x1"); } else toast("3x3 digging needs a Silver Pick."); }
        // low, mid, head: the liquid at your feet, waist and eyes. wade: only your feet are in it, so you walk and jump instead of swimming.
        u8 head = w.wet(eye()), low = w.wet(pos + V(0, 0.1f, 0)), mid = w.wet(pos + V(0, 0.6f, 0)); bool wasW = inWater; inWater = mid == WATER || low == WATER; inLava = mid == LAVA || low == LAVA; bool wade = (inWater || inLava) && !mid; auto rung = [&](float h) { iv3 c = ::fl(pos + V(0, h, 0)); u8 b = w.get(c); return b == LADDER || (b == HATCHOPEN && (w.get(c.x, c.y - 1, c.z) == LADDER || w.get(c.x, c.y + 1, c.z) == LADDER)); }; climb = rung(0.6f) || rung(0.1f); if (inWater && !wasW && vel.y < -4) { sfx(S_SPLASH, pos, 0.8f); }
        if (inLava && !relic(5)) hurtPlayer(16, pos, true); if (head == WATER) { drownT += dt; if (drownT > 14) { drownT = 13; hurtPlayer(8, pos, true); } } else drownT = tmax(0.0f, drownT - dt * 4);
        // magma crust burns through ordinary boots
        burnT = tmax(0.0f, burnT - dt); if (ground && burnT <= 0 && !relic(5) && !coolGear() && w.get(ifloor(pos.x), ifloor(pos.y - 0.1f), ifloor(pos.z)) == MAGMA) { burnT = 0.8f; toast("The crust burns your feet. A cooling vest helps.", 0xff4090ff, I_VEST); hurtPlayer(5, pos, true); }
        vec3 f = V(sinf(yaw), 0, -cosf(yaw)), r = rightv(), wish = V(0, 0, 0); if (in->key['W']) wish += f; if (in->key['S']) wish = wish - f; if (in->key['D']) wish += r; if (in->key['A']) wish = wish - r; if (len(wish) > 0) wish = norm(wish); bool run = in->key[VK_SHIFT] && food > 5 && water > 5 && !lacking(1); float sp = inWater || inLava ? 3.2f : run ? 7.0f : 4.7f; if (in->key[VK_CONTROL]) sp *= 0.45f;
        bool space = in->key[VK_SPACE]; if (in->pressed[VK_SPACE]) { if (relic(7) && time - spaceT < 0.3) fly = !fly; spaceT = (float)time; if (hookOn) { hookOn = false; vel.y = tmax(vel.y, 6.0f); } }
        if (fly) { vec3 t = wish * (run ? 26.0f : 12.0f); t.y = (space ? 1.f : 0.f) * (run ? 24 : 10) - (in->key[VK_CONTROL] ? 1.f : 0.f) * (run ? 24 : 10); vel = mixv(vel, t, tmin(1.0f, dt * 9)); }
        else if (hookOn) { vec3 d = hookP - (pos + V(0, 1, 0)); float l = len(d); if (l < 1.3f) { vel = vel * 0.6f; if (l < 1.1f) vel = V(0, 0, 0); } else vel = mixv(vel, norm(d) * 23 + wish * 3, tmin(1.0f, dt * 9)); }
        else { float ac = ground ? 13.0f : 3.4f; vec3 hv = V(vel.x, 0, vel.z); vec3 pull = V(0, 0, 0); if (inWater || inLava) { pull = w.current(::fl(pos + V(0, 0.1f, 0))) * 1.4f; pull.y = 0; } hv = mixv(hv, wish * sp + pull, tmin(1.0f, ac * dt)); vel.x = hv.x; vel.z = hv.z; float g = 25, brake = tmax(0.0f, -vel.y - 40) * 2;   // the feather relic and the jetpack push harder against a very fast fall
            if (climb) { g = 0; float want = 0; if (space || (in->key['W'] && pitch > -0.5f)) want = 5.2f; else if (in->key[VK_CONTROL] || (in->key['W'] && pitch < -0.7f)) want = -6; vel.y = want; if (want == 0) vel.y = 0; } else if ((inWater || inLava) && !(wade && ground && space)) { g = 7; vel.y *= 1 - tmin(1.0f, dt * 2.2f); float up = wade ? 5.5f : 3.6f; if (space && vel.y < up) vel.y = tmin(vel.y + (wade ? 60 : 28) * dt, up); }
            else if (space && ground) { vel.y = 8.3f; ground = false; ride = -1; sfx(S_JUMP, pos, 0.18f); } else if (space && vel.y < -2.2f && relic(1)) { vel.y = approach(vel.y, -2.2f, (60 + brake) * dt); g = 0; } if (space && !ground && !climb && hasItem(I_JETPACK) && airT > 0.22f) { vel.y = tmin(vel.y + (52 + brake) * dt, 11.0f); if (rnd() < 0.7f) puff(pos + V(0, 0.6f, 0) - f * 0.3f, 0xff40a0ff, 1, 1, 0.1f, true, 10, 0.35f); glow(pos, 7, V(1, 0.5f, 0.15f)); }
            vel.y -= g * dt; if (vel.y < -TERMV) vel.y = -TERMV; }
        if (pos.y > WTOP + 40) { pos.y = WTOP + 40; vel.y = tmin(vel.y, 0.0f); } float vy = vel.y; bool wasG = ground; vec3 op = pos; int fl = moveBox(pos, vel, 0.3f, 1.75f, dt); ground = (fl & 2) != 0; int wasRide = ride; ride = -1;
        for (size_t i = 0; i < el.size(); i++) { Elev& e = el[i]; float ty = e.y + 0.2f; if (fabsf(pos.x - e.x - 0.5f) < 1.55f && fabsf(pos.z - e.z - 0.5f) < 1.55f && !fly && ((wasRide == (int)i && vel.y <= 0.1f && fabsf(pos.y - ty) < 3.5f) || (vy <= 0 && op.y >= ty - 0.35f && pos.y <= ty + 0.06f))) { vec3 q = V(pos.x, ty, pos.z); if (!boxHit(q, 0.3f, 1.75f)) { pos = q; vel.y = 0; if (!ground && wasRide != (int)i) { if (vy < -15.5f && !relic(1)) hurtPlayer((-vy - 15.5f) * 4.5f, pos, true); } ground = true; ride = (int)i; } } }
        // half steps: walk down them without a hop, and let the eyes glide after the feet
        if (fl & 8) stepY += 0.5f; if (wasG && !ground && !fly && !climb && !hookOn && ride < 0 && wasRide < 0 && vel.y <= 0 && !inWater && !inLava) { vec3 q = pos; q.y -= 0.51f; if (boxHit(q, 0.3f, 1.75f)) { vec3 dn = V(0, -0.51f / dt, 0); float y0 = pos.y; moveBox(pos, dn, 0.3f, 1.75f, dt); stepY -= y0 - pos.y; ground = true; vel.y = 0; } }
        stepY = approach(clampf(stepY, -0.6f, 0.6f), 0, dt * 4.5f);
        if (ride >= 0) { Elev& e = el[ride]; if (in->pressed['R']) { e.dir = e.dir == 1 ? 0 : 1; e.v = 0; sfx(S_CLINK, pos, 0.5f, 0.7f); } if (in->pressed['F']) { e.dir = e.dir == -1 ? 0 : -1; e.v = 0; sfx(S_CLINK, pos, 0.5f, 0.7f); } if (in->pressed['X'] && !e.dir) { int left = give(I_ELEVATOR, 1); if (left) spill(eye(), I_ELEVATOR, 1); el.erase(el.begin() + ride); ride = -1; callE = -1; sui(S_PICKUP, 0.4f); } }
        else if (ground && !wasG && vy < -15.5f && !inWater && !hookOn && !relic(1) && !climb && !isWater(w.get(ifloor(pos.x), ifloor(pos.y + 0.1f), ifloor(pos.z)))) { hurtPlayer((-vy - 15.5f) * 4.5f, pos, true); sfx(S_HIT, pos, 1, 0.6f); }
        if (ground && !inLava && !inWater && ride < 0 && hp > 0) safePos = pos;
        airT = ground || climb ? 0 : airT + dt; float hs = sqrtf(vel.x * vel.x + vel.z * vel.z); if (ground && hs > 1) { stepD += hs * dt; bobT += hs * dt; if (stepD > 2.3f) { stepD = 0; sfx(S_STEP, pos, 0.35f); } } bobA = approach(bobA, ground && hs > 1 ? 1.0f : 0.0f, dt * 5);
        if (in->pressed['C'] && ride < 0) { int b = -1; float bd = 7; for (size_t i = 0; i < el.size(); i++) { float d = tmax(fabsf(el[i].x + 0.5f - pos.x), fabsf(el[i].z + 0.5f - pos.z)); if (d < bd) { bd = d; b = (int)i; } } if (b < 0) toast("No elevator shaft nearby."); else { Elev& e = el[b]; callE = b; callY = floorf(pos.y + 0.1f); e.dir = e.y > pos.y ? -1 : 1; e.v = 0; toast("Elevator called."); sui(S_CLINK, 0.4f, 0.7f); } }
        if (callE >= 0) { if (callE >= (int)el.size()) callE = -1; else { Elev& e = el[callE]; if (e.dir == 0 || (e.dir > 0 && e.y >= callY - 0.2f) || (e.dir < 0 && e.y <= callY - 0.2f)) { if (e.dir) e.y = callY - 0.2f; e.dir = 0; e.v = 0; callE = -1; } } }
        if (in->pressed['Q']) { if (hookOn) hookOn = false; else if (hasItem(I_GRAPPLE)) { iv3 h, p; float t; if (w.ray(eye(), look(), 42, h, p, t, false)) { hookOn = true; hookP = eye() + look() * tmax(0.0f, t - 0.3f); ride = -1; sfx(S_HOOK, eye(), 0.6f); } else sui(S_DENY, 0.2f); } else toast("You need a Grapple for that."); }
        if (in->pressed['T']) { if (hasItem(I_REMOTE)) openRemote(); else toast("You need a Remote Terminal for that."); }
        if (in->pressed['G'] && inv[sel].n) toss(inv[sel], in->key[VK_SHIFT] ? 999 : 1); if (in->mmbHit) pickBlock(); if (in->pressed['V']) quickTorch();
        if (in->pressed['H']) for (int i = 0; i < NINV; i++) if (inv[i].id == I_HEAL && inv[i].n) { drinkOrEat(i); break; }
        hasTgt = w.ray(eye(), look(), 5.4f, tgt, tprev, tgtT, true); if (hasTgt && w.get(tgt) == BOTTOM && ((unsigned)tgt.x > 255 || (unsigned)tgt.z > 255)) hasTgt = false; cd -= dt; swingT = tmax(0.0f, swingT - dt * 4.2f); recoil = tmax(0.0f, recoil - dt * 7);
        updateDig(dt); if (in->rmb && cd <= 0) { Stack& s = inv[sel]; int k = s.n ? ID[s.id].kind : 0; if (in->rmbHit && s.n && s.id >= I_CANTEEN && s.id < I_CANTEEN_FULL && waterAhead()) { s.id = I_CANTEEN_FULL; ever[s.id] = true; sfx(S_SPLASH, eye(), 0.4f, 1.2f); cd = 0.4f; swingT = 1; eatT = 0; } else if ((k == K_FOOD || k == K_POTION) && !(hasTgt && in->rmbHit && usable(w.get(tgt)))) { eatT += dt; if (eatT > 0.55f) { drinkOrEat(sel); eatT = 0; cd = 0.3f; } } else { useRight(); } } else if (!in->rmb) eatT = 0;
        if (in->pressed['E']) { if (interact()) {} else if (water < 99 && waterAhead()) { water = tmin(100.0f, water + 20); sui(S_DRINK, 0.5f); } else { screen = SC_INV; sui(S_UI); } } if (in->pressed[VK_TAB]) { screen = SC_INV; sui(S_UI); }
        survive(dt, run && hs > 5); food = tmax(0.0f, food - dt * (run && hs > 5 ? 0.11f : 0.055f) * (body < 35 ? 1.6f : 1)); regenT += dt * (relic(2) ? 2.2f : 1) * (wellFed() ? 1.5f : lacking(2) ? 0.5f : 1); if (regenT > 1.4f) { regenT = 0; if (food > 15 && water > 10 && body >= 33 && body <= 40 && hp < maxHp()) hp = tmin((float)maxHp(), hp + 1 + maxHp() / 100.0f); else if (food <= 0 && hp > 15) { hp -= 2; hurtFlash = 0.4f; } }
        if (food < 15 && food + dt > 15) toast("You're hungry.", 0xff40a0ff, I_BREAD);
        invuln -= dt; healT = tmax(0.0f, healT - dt); bless = tmax(0.0f, bless - dt); digPot = tmax(0.0f, digPot - dt); stonePot = tmax(0.0f, stonePot - dt); maxDepth = tmax(maxDepth, depth()); int s = strata(); if (s != curStrata) { if (curStrata >= 0 || s > 0) { if (depth() > 20) { bannerFor(ST[s].name, ST[s].hint); sui(S_SEAL, 0.25f); } } curStrata = s; }
    }
    int callE = -1; float callY = 0; std::vector<std::pair<int, vec3>> pend;
    size_t mergeI = 0;
    void updateDrops(float dt) {
        // piles of the same thing lying together become one: one pile is looked at each frame
        if (drops.size() > 1) { mergeI = (mergeI + 1) % drops.size(); for (size_t j = 0; j < drops.size(); j++) { Drop &a = drops[mergeI], &b = drops[j]; if (j == mergeI || a.s.id != b.s.id || !((a.age > 0.4f && b.age > 0.4f) || (a.age == -1 && b.age == -1)) || a.s.n + b.s.n > ID[a.s.id].stack || len(a.p - b.p) > 1.3f) continue; a.s.n += b.s.n; a.age = tmin(a.age, b.age); drops[j] = drops.back(); drops.pop_back(); break; } }
        for (size_t i = 0; i < drops.size();) { Drop& d = drops[i]; vec3 to = pos + V(0, 0.8f, 0) - d.p; float l = len(to); if (d.age < 0) { d.age = tmin(d.age + dt, -1.0f); if (l > 4.5f || (l < 1.1f && d.age >= -1.0f)) d.age = 0.36f; } else d.age += dt; if (d.age > 0.35f && l < 3.8f && hp > 0) { d.v = mixv(d.v, norm(to) * 13, tmin(1.0f, dt * 10)); d.p += d.v * dt; if (l < 0.9f) { int id = d.s.id, before = d.s.n; bool newItem = !ever[id]; int left = give(id, d.s.n); if (left < before) { sui(S_PICKUP, 0.18f, rnd(0.9f, 1.2f)); if (newItem && ID[id].kind != K_RELIC) toast(ID[id].name, 0xffd0f0ff, id); } d.s.n = (u16)left; if (!left) { drops[i] = drops.back(); drops.pop_back(); continue; } d.age = 0; } }
            else { if (w.wet(d.p + V(0, 0.1f, 0))) { vec3 c = w.current(::fl(d.p + V(0, 0.1f, 0))); float k = tmin(1.0f, dt * 6); d.v = mixv(d.v, V(c.x * 2.4f, c.y < 0 ? -4.0f : 0.7f, c.z * 2.4f), k); } else d.v.y -= 20 * dt; d.v.x *= 1 - tmin(1.0f, dt * 2); d.v.z *= 1 - tmin(1.0f, dt * 2); int f = moveBox(d.p, d.v, 0.12f, 0.24f, dt); if (f & 2) { d.v.x *= 0.8f; d.v.z *= 0.8f; } } if ((d.age > 400 && ID[d.s.id].kind != K_RELIC) || d.p.y < 0) { drops[i] = drops.back(); drops.pop_back(); continue; } i++; }
    }
    void updateFx(float dt) {
        for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; } p.v.y -= p.grav * dt; vec3 n = p.p + p.v * dt; if (p.solid && w.solidAt(n)) { p.v = V(p.v.x * 0.4f, -p.v.y * 0.25f, p.v.z * 0.4f); } else p.p = n; i++; }
        for (size_t i = 0; i < nums.size();) { nums[i].t += dt; nums[i].p.y += dt * 1.2f; if (nums[i].t > 0.8f) { nums[i] = nums.back(); nums.pop_back(); } else i++; } for (size_t i = 0; i < toasts.size();) { toasts[i].t -= dt; if (toasts[i].t <= 0) toasts.erase(toasts.begin() + i); else i++; }
        for (size_t i = 0; i < bombs.size();) { Bomb& b = bombs[i]; b.t -= dt; b.v.y -= 18 * dt; int f = moveBox(b.p, b.v, 0.15f, 0.3f, dt); if (f & 2) { b.v.x *= 0.85f; b.v.z *= 0.85f; } if (rnd() < 0.5f) puff(b.p + V(0, 0.35f, 0), 0xff60d0ff, 1, 1, 0.05f, true, 5, 0.3f); glow(b.p, 4, V(0.8f, 0.4f, 0.1f));
            if (b.t <= 0) { Bomb c = b; bombs[i] = bombs.back(); bombs.pop_back(); int tier = bestPick(); float dmg = 60 + tier * 45.0f; if (c.kind == 0) explode(c.p, 4.3f, dmg, tier, false); else for (int k = 0; k < 9; k++) explode(c.p - V(0, k * 4.0f, 0), 4.0f, dmg, tier, false); continue; } i++; }
        hurtFlash = tmax(0.0f, hurtFlash - dt * 2.5f); shake = tmax(0.0f, shake - dt * 1.8f); bannerT -= dt; fade = tmin(1.0f, fade + dt * 1.6f);
    }
    void stations() { memset(nearSt, 0, sizeof nearSt); bool torch = false, lava = false, ice = false, frost = false; int falls = 0; iv3 c = ::fl(pos); for (int k = -4; k <= 4; k++) for (int j = -3; j <= 4; j++) for (int i = -4; i <= 4; i++) { u8 b = w.get(c.x + i, c.y + j, c.z + k); if (b == BENCH || b == FURNACE || b == ANVIL || b == CAMPFIRE) nearSt[b] = true; else if (b == TORCH) torch = true; else if (b == WFALL) { if (w.get(c.x + i, c.y + j - 1, c.z + k) != WFALL && falls++ < 6) { vec3 q = V(c.x + i + 0.5f, c.y + j + 0.1f, c.z + k + 0.5f); puff(q, 0x90fff0e0, 2, 1.2f, 0.09f, false, 2, 0.5f); if (falls == 1) sfx(S_SPLASH, q, 0.14f, rnd(0.45f, 0.6f)); } } else if (isLava(b)) lava = true; else if (b == ICE) ice = true; else if (b == FROSTLAMP) frost = true; } feelAir(nearSt[FURNACE], torch, lava, ice, nearSt[CAMPFIRE], frost); }
    void update(float dt) {
        time += dt; w.now = time; w.stream(clampi(ifloor(pos.y) >> 5, 0, LAYERS + 3)); if (!started) return; if (screen != SC_NONE) lmbSpent = rmbSpent = true; if (screen == SC_PAUSE || screen == SC_TITLE) return; played += dt; dayT += dt / 780; if (dayT >= 1) { dayT -= 1; days++; } if (crDay != days) rollCrave();
        glows.clear(); stT -= dt; if (stT <= 0) { stT = 0.25f; stations(); }
        if (screen == SC_NONE) playerInput(dt); else if (screen != SC_DEAD) { Input z = {}; Input* k = in; in = &z; updatePlayer(dt); in = k; } else deadT += dt;
        updateElev(dt); updateMachines(dt); storageTick(dt); updateCrops(dt); updateDrops(dt); spawnTick(dt); updateMobs(dt); updateProj(dt); updateHaz(dt); updateFx(dt); flowT += dt; if (flowT > 0.13f) { flowT = 0; w.flow(700); for (auto& q : w.washed) if (BD[q.second].fl & F_CROSS) dropsOf(q.second, ctr(q.first)); w.washed.clear(); }
        lensT -= dt; if (relic(4) && lensT <= 0) { lensT = 0.6f; lens.clear(); iv3 c = ::fl(eye()); for (int k = -11; k <= 11; k++) for (int j = -11; j <= 11; j++) for (int i = -11; i <= 11; i++) { u8 b = w.get(c.x + i, c.y + j, c.z + k); if ((b > O_COAL && b <= O_HEART) || b == LIFE || b == CHEST) { iv3 p = { c.x + i, c.y + j, c.z + k }; if (lens.size() < 160) lens.push_back(p); } } }
        if (dead) { hp = 0; screen = SC_DEAD; hookOn = false; }
        saveT += dt; if (saveT > 90 && boss < 0 && hp > 0 && !quiet) { saveT = 0; save(); }
        if (a) { a->mood = strata(); a->boss = boss >= 0; a->vol = set.vol; a->music = set.music; a->wind = depth() < 20 ? 1.0f : 0.0f; }
    }
    // What to do next, for the line under the depth meter.
    std::string goal(int& icon) {
        struct G { int need; const char* t; int icon; }; static const G g[] = { { LOG_, "Break a tree for logs", LOG_ }, { PLANK, "Press Tab and craft planks", PLANK }, { BENCH, "Craft a workbench and place it (right click)", BENCH }, { I_PICK, "Stand by the workbench and craft a Wooden Pick", I_PICK }, { STONE, "Get in the hole and dig down to stone", STONE }, { I_COAL, "Find coal: black specks in the stone", I_COAL }, { TORCH, "Craft torches. Monsters avoid their light", TORCH }, { FURNACE, "Craft a furnace at the workbench (20 stone)", FURNACE }, { I_ORE, "Dig up copper ore", I_ORE }, { I_BAR, "Smelt copper bars at a furnace", I_BAR }, { ANVIL, "Craft an anvil (5 copper bars)", ANVIL }, { I_PICK + 1, "Craft a Copper Pick at the anvil", I_PICK + 1 } };
        if (bestPick() < 2) for (auto& k : g) if (!ever[k.need]) { icon = k.icon; return k.t; }
        if (boss >= 0 && boss < (int)mobs.size()) { icon = 0; return std::string("Kill ") + MD[mobs[boss].type].name; }
        for (int s = 0; s < 8; s++) if (!(bossDead >> s & 1)) { char b[160]; int bot = strataTop(s + 1);
            if (s == 2 && strata() < 2 && !warmGear()) { icon = I_COAT; return hasItem(I_COAT) ? "Put on your Padded Coat (Tab, Shift-click it)" : "It's freezing below 1000. Craft a Padded Coat"; } if (s == 5 && strata() < 5 && !coolGear()) { icon = I_VEST; return hasItem(I_VEST) ? "Put on your Cooling Vest (Tab, Shift-click it)" : "It's scorching below 4000. Craft a Cooling Vest"; }
            if (bestPick() < s + 1) { icon = I_PICK + s; if (s) snprintf(b, sizeof b, "Find %s ore and craft a %s Pick", METAL[s], METAL[s]); else snprintf(b, sizeof b, "Craft a Wooden Pick"); return b; } icon = ALTAR; if (strata() < s) { snprintf(b, sizeof b, "Dig down into %s (%d)", ST[s].name, ST[s].top); return b; } if (depth() < bot - 40) { snprintf(b, sizeof b, "Dig to %d, where %s waits", bot, ST[s].boss); return b; } snprintf(b, sizeof b, "Find the altar and wake %s", ST[s].boss); return b; }
        icon = 0; return "The hole is satisfied. Keep digging anyway.";
    }

    // ------------------------------------------------------------ saving
    std::string savePath() const { return dir + "satisfy.sav"; }
    bool hasSave() const { return GetFileAttributesA(savePath().c_str()) != INVALID_FILE_ATTRIBUTES || GetFileAttributesA(bakPath().c_str()) != INVALID_FILE_ATTRIBUTES; }
    // Version 2 saves come from before thirst, temperature and nutrients, when there were fewer kinds of item, and version 3 from before gear slots. From 4 on the file says how many kinds it knew.
    template<class F> void fields(F io, int ver) { io(&pos, sizeof pos); io(&spawn, sizeof spawn); io(&recallPos, sizeof recallPos); io(&hasRecall, 1); io(&yaw, 4); io(&pitch, 4); io(&hp, 4); io(&food, 4); io(&dayT, 4); io(&sel, 4); io(&life, 4); io(&bossDead, 4); io(&relics, 4); io(&deaths, 4); io(&days, 4); io(&played, 8); io(inv, sizeof inv); io(armor, sizeof armor); int kinds = ver < 3 ? I_RELIC_END + 1 : ver < 4 ? I_VEST + 1 : I_COUNT; if (ver >= 4) { io(&kinds, 4); kinds = clampi(kinds, 0, I_COUNT); } io(ever, kinds); io(&maxDepth, 4); io(&wide, 1); io(&digPot, 4); io(&stonePot, 4); if (ver >= 3) { io(&water, 4); io(&body, 4); io(nut, sizeof nut); io(&warmT, 4); io(&coolT, 4); } if (ver >= 4) io(gear, sizeof gear); if (ver >= 5) { io(&crId, 4); io(&crN, 4); io(&crDay, 4); io(&fedN, 4); io(&bless, 4); } if (ver >= 6) { io(&charge, 4); io(&linkPos, sizeof linkPos); } io(w.top, sizeof w.top); }
    std::string loadMsg; std::string bakPath() const { return savePath() + ".bak"; } bool save(); bool load(); bool loadFrom(const std::string& path); void repair();
};
#include "storage.h"
#include "save.h"
