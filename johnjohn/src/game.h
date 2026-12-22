// game.h - the player, survival, items, bladders, crafting, the creatures you grow, the things that hunt you,
// weather and fevers, objectives, gore, and everything drawn each frame.
#pragma once
#include "render.h"
#include "audio.h"
#include <algorithm>

struct Input {
    bool key[256], pressed[256]; bool lmb, rmb, lmbHit, rmbHit; float mdx, mdy; int wheel; float mx, my; bool captured;
    void endFrame() { memset(pressed, 0, sizeof pressed); lmbHit = rmbHit = false; mdx = mdy = 0; wheel = 0; }
};

struct Recipe { u8 out; int outN; u8 in[4]; int inN[4]; const char* note; };
static const Recipe RECIPES[] = {
    { BONEBRICK, 4, { BONE }, { 2 }, "sturdy building block" },
    { MUSCLE,    1, { FLESH }, { 3 }, "knit flesh into muscle" },
    { BLADDER,   1, { SKIN, HAIR }, { 4, 2 }, "storage: haulers and digesters use it" },
    { HEART,     1, { BLOOD, MUSCLE, MARROW }, { 3, 2, 1 }, "put on 2 body blocks to wake a creature" },
    { STOMACH,   1, { FLESH, GRISTLE, FAT }, { 4, 2, 2 }, "body block for a digester" },
    { PUS,       2, { FAT, BLOOD }, { 1, 1 }, "glowing lamp block" },
    { I_CLUB,    1, { BONE, GRISTLE }, { 4, 2 }, "weapon: 11 damage" },
    { I_JAW,     1, { TEETH, MUSCLE }, { 4, 2 }, "tool: chew twice as fast" },
    { I_SPEAR,   1, { TEETH, BONE, NERVE }, { 3, 2, 2 }, "weapon: 20 damage, long reach" },
    { WOMB,      1, { FLESH, LIVER, PUS }, { 6, 2, 2 }, "you are reborn here when you die" },
    { BRAIN,     1, { I_ICHOR, NERVE, EYE, MARROW }, { 12, 6, 4, 6 }, "THE SOVEREIGN BRAIN. place it to win" },
};
static const int NRECIPES = sizeof RECIPES / sizeof RECIPES[0];

enum CType { C_GNAWER, C_HAULER, C_BROODER, C_DIGESTER, C_GUARDIAN, C_GLOWWORM, C_COUNT };
static const char* CNAME[C_COUNT] = { "Gnawer", "Hauler", "Brooder", "Digester", "Guardian", "Glowworm" };
static const char* CDESC[C_COUNT] = { "quarries the meat around it", "carries loose drops into a bladder", "lays blood, fat and marrow", "turns raw meat in a bladder into ichor", "bites anything that comes near its home", "follows you, lights the dark and fetches drops" };
static bool isRaw(int t) { return t == SKIN || t == FLESH || t == FAT || t == HAIR || t == GRISTLE || t == GUTWALL || t == INTESTINE || t == TUMOR || t == SINEW || t == MAGGOT; }

enum MType { M_TICK, M_LEECH, M_MAW, M_MEATLING, M_DRAGGER, M_GRUB, M_MOTHER, M_HUSK, M_HEAP, M_COUNT };
struct MobInfo { const char* name; float hp, dmg, cd, speed, rad, height; };
static const MobInfo MI[M_COUNT] = { { "Tick", 14, 6, 1.0f, 5.0f, 0.5f, 0.55f }, { "Leech", 10, 4, 0.8f, 3.6f, 0.5f, 0.4f }, { "Maw", 70, 16, 1.5f, 2.8f, 1.0f, 1.7f }, { "Meatling", 12, 0, 0, 1.3f, 0.5f, 0.8f }, { "Dragger", 26, 9, 1.2f, 2.3f, 0.6f, 0.75f },
    { "Grub", 8, 4, 0.9f, 4.2f, 0.5f, 0.5f }, { "The Mother", 300, 18, 2.2f, 0, 2.4f, 3.6f }, { "You", 80, 26, 1.8f, 5.0f, 0.6f, 1.9f }, { "The Heap", 220, 20, 1.6f, 3.7f, 1.6f, 2.7f } };
static const char* MOB_DEATH[M_COUNT] = { "drained by Ticks", "sucked dry by Leeches", "swallowed by a Maw", "loved to death", "pulled apart by a Dragger", "hollowed out by Grubs", "fed to her children", "replaced. Nobody will notice", "added to the Heap" };

struct Item { vec3 p, v; u8 type; int n; float age, spin, claimT; int claimed; bool alive; };
// Sized by the number of item kinds, so saves made when there were fewer can still be read (see Game::load).
template<int N> struct BladderT { int x, y, z; int c[N]; int total() const { int s = 0; for (int i = 0; i < N; i++) s += c[i]; return s; } };
template<int N> struct CreatureT { int type, body, id; vec3 p, home; float yaw, timer, walk, chew, gy; int state, tx, ty, tz, itemTarget, bladder; int carry[N]; float idleT; vec3 goal; bool hasGoal; float hp; int level; float hurtT, atkT; int targetMob; };
typedef BladderT<I_COUNT> Bladder; typedef CreatureT<I_COUNT> Creature;
struct Mob { int type; vec3 p, v; float yaw, hp, atkT, hurtT, anim, hopT, thinkT, fed; bool onGround, alive, inLiquid; int targetCr; vec3 goal; bool roared; };
enum PKind { P_BLOOD, P_CHIP, P_DRIP, P_FLY, P_RAIN, P_SPORE, P_GLOW, P_GIB, P_VOMIT, P_SPIT };
struct BigEye { GreatEye e; float hp, hurtT; vec3 c() const { return V(e.x + 0.5f, e.y + 0.5f, e.z + 0.5f); } };
static const float EYE_R = 5.6f;
struct Colossus { bool on; vec3 p, foot[2], cur[2]; float yaw, ph, gy, callT; };
struct Particle { vec3 p, v, home; float life, size, t; u8 type, kind; };
struct Splat { vec3 p; float size, life, maxLife; int type; std::vector<VV> v; };   // v: a skin of quads shrink-wrapped onto the ground
struct Toast { char s[160]; float t; u32 col; };
struct Blot { float x, y, r, life, vy; u32 rgb; };

struct Objective { const char* text; };
static const Objective OBJ[] = {
    { "Chew 10 blocks of meat (hold left mouse)" }, { "Eat something (press E)" }, { "Craft a Bladder and place it" },
    { "Bleed 3 Blood out of Veins (purple-threaded flesh)" }, { "Find Marrow (deep down, or in ribcage spines)" }, { "Craft a Heart" },
    { "Wake a Gnawer: a Heart on 2 Muscle" }, { "Wake a Hauler: a Heart on 2 Bone" }, { "Kill a Tick (craft a Bone Club)" },
    { "Wake a Digester: a Heart on 2 Stomach" }, { "Feed a creature Ichor to grow it (right click it)" }, { "Wake a Guardian: a Heart on 2 Teeth" },
    { "Visit all four biomes" }, { "Gather 6 Nerves (glowing threads in the deep)" }, { "Feed raw meat to a Gob until it gives back" },
    { "Jump down a Gullet and be swallowed" }, { "Squeeze something out of your arm (press G)" }, { "Burst a Great Eye" }, { "Find the Mother in the Depths and kill her" },
    { "Eat raw meat until your hand changes" }, { "Cut down one of the Strung (they hang in the Depths)" }, { "Stand in a Choir until the song ends" }, { "Kill the one wearing your face" },
    { "Finish a meal with the family (a house made of skin)" }, { "Hold still until the sky shuts its eye (in a fever)" }, { "Pull the Heap apart" }, { "Grow the Sovereign Brain and place it" },
};
static const int NOBJ = sizeof OBJ / sizeof OBJ[0];

struct Game {
    World w; Mesher mesher; Renderer* R; Audio* A; Input* in;
    vec3 pos, vel; float yaw = 0, pitch = 0, eyeOff = 0, bob = 0, stepT = 0; bool onGround = false, inLiquid = false, headIn = false, fly = false; int liqType = 0;
    float hp = 100, food = 100, hurtT = 0, deathT = 0, regenT = 0, bileT = 0; bool dead = false; int womb[3] = { 0, -1, 0 };
    int inv[I_COUNT]; int selType = 0; float mineT = 0; int mineB[3] = { 0, 0, 0 }; bool mining = false; float swing = 0, atkCd = 0, weaponShowT = 0, eatCd = 0;
    std::vector<Item> items; std::vector<Bladder> bladders; std::vector<Creature> cr; std::vector<Mob> mobs; std::vector<Particle> parts; std::vector<Splat> splats; std::vector<Toast> toasts; std::vector<Blot> blots;
    float time = 0, beatT = 0, pulse = 0; bool won = false; float wonT = 0; int nextId = 1;
    float feverClock = 0, fever = 0, rainAmt = 0, rainLeft = 0, rainNext = 200, shake = 0, seizureT = 0; bool feverOn = false;
    int biome = 0, lastBiome = -1; float biomeT = 0; float tint[4] = { 0, 0, 0, 0 };
    int stBroken = 0, stEaten = 0, stFed = 0, stKills[M_COUNT] = { 0 }, stBorn[C_COUNT] = { 0 }, stCrafted[I_COUNT] = { 0 }, stGot[I_COUNT] = { 0 }, biomesSeen = 0, objIdx = 0; bool placedBladder = false;
    bool craftOpen = false, helpOpen = false; int craftHover = -1; float saveT = 0, autoSave = 0, spawnT = 0, dripT = 0, flyT = 0, buzzT = 0, objFlash = 0;
    bool haveTarget = false; int tgt[3], tgtPrev[3]; int tgtCreature = -1, tgtMob = -1;
    float sick = 0, vomT = 0, vomHit = 0, ambT = 5, gobT = 0; int stGob = 0, bloodyFeet = 0; std::unordered_map<u64, int> gobFed;
    // the Depths, and what grows on you
    float deep = 0, swallow = 0, sqzT = 0, eggT = 0, nearT = 0, infT = 60; bool deepIn = false, climbing = false; int stSwallowed = 0, stSqueezed = 0, stEyes = 0, sqzI = 0, spitHits = 0, tgtEye = -1, lastPlace = -1; float grow[6] = { 0 };
    std::vector<Gullet> gulNear; std::vector<BigEye> eyesNear; Colossus col = {}; int detail = 0;
    std::vector<VV> dyn, dynLiq; std::vector<UiV> ui; std::vector<VV> tmpOp, tmpLq; std::vector<Chunk*> drawList;
    static const int RAD = 7;
    char savePath[MAX_PATH]; bool noSave = false;

    // ------------------------------------------------------------------------------------------ setup / save
    void toast(u32 col, const char* fmt, ...) { Toast t; va_list a; va_start(a, fmt); vsnprintf(t.s, sizeof t.s, fmt, a); va_end(a); t.t = 7; t.col = col; toasts.push_back(t); if (toasts.size() > 6) toasts.erase(toasts.begin()); }
    vec3 spawnPoint() {
        for (int r = 0; r < 2000; r += 5) { int x = (int)(cosf(r * 0.37f) * r * 0.5f), z = (int)(sinf(r * 0.37f) * r * 0.5f); int h = (int)terrainHeight(x, z); if (h > SEA + 2 && biomeAt(x, z) == B_SKIN) return V(x + 0.5f, (float)h + 0.2f, z + 0.5f); }
        return V(0.5f, 60, 0.5f);
    }
    void respawnPos() {
        if (womb[1] > 0 && w.get(womb[0], womb[1], womb[2]) == WOMB) { pos = V(womb[0] + 0.5f, womb[1] + 1.0f, womb[2] + 0.5f); return; }
        pos = spawnPoint();
    }
    void newWorld(u32 seed) {
        for (auto& kv : w.map) { R->freeMesh(kv.second->mesh[0]); R->freeMesh(kv.second->mesh[1]); delete kv.second; }
        w.map.clear(); w.saved.clear(); items.clear(); bladders.clear(); cr.clear(); mobs.clear(); parts.clear(); splats.clear(); blots.clear();
        g_seed = seed; memset(inv, 0, sizeof inv); won = false; wonT = 0; time = 0; vel = V(0, 0, 0); yaw = 0.6f; pitch = -0.1f; fly = false;
        deep = swallow = sqzT = nearT = 0; infT = 60; stSwallowed = stSqueezed = stEyes = 0; lastPlace = -1; memset(grow, 0, sizeof grow); gulNear.clear(); eyesNear.clear(); col.on = false;
        sick = vomT = 0; stGob = 0; bloodyFeet = 0; gobFed.clear(); resetHorror(); resetDread();
        hp = 100; food = 100; dead = false; womb[1] = -1; feverClock = 0; fever = 0; rainAmt = 0; rainLeft = 0; rainNext = 200;
        stBroken = stEaten = stFed = 0; memset(stKills, 0, sizeof stKills); memset(stBorn, 0, sizeof stBorn); memset(stCrafted, 0, sizeof stCrafted); memset(stGot, 0, sizeof stGot); biomesSeen = 0; objIdx = 0; placedBladder = false; lastBiome = -1;
        pos = spawnPoint(); selType = 0;
        toast(0xffd0d0ff, "You wake on the skin of the world. It is breathing. It is hungry. So are you.");
        toast(0xffb0e0ff, "F1 for help. Follow what THE FLESH WANTS (top right).");
    }
    template<class T> static void wr(FILE* f, const T& v) { fwrite(&v, sizeof v, 1, f); }
    template<class T> static bool rd(FILE* f, T& v) { return fread(&v, sizeof v, 1, f) == 1; }
    // MAGIC2: the save before Sinew, Gobs, Maggots and Draggers. MAGIC3: before Eggs, Boils, Grubs and the Mother. MAGIC4: before Faces, Arms, the Strung and the husk. MAGIC5: before the Heap, the family and the eye in the sky.
    static const u32 MAGIC = 0x36304A4A, MAGIC5 = 0x35304A4A, MAGIC4 = 0x34304A4A, MAGIC3 = 0x33304A4A, MAGIC2 = 0x32304A4A;
    static const int ITEMS2 = 32, MOBS2 = 4, ITEMS3 = 35, MOBS3 = 5, ITEMS4 = 37, MOBS4 = 7, ITEMS5 = 40, MOBS5 = 8;   // no new items since 5
    static void rdN(FILE* f, int* d, int n) { fread(d, sizeof(int), n, f); }
    template<int N> static void rdCreature(FILE* f, Creature& c) { CreatureT<N> o; rd(f, o); c = upgrade(o); }
    template<int N> static void rdBladder(FILE* f, Bladder& b) { BladderT<N> o; rd(f, o); b = {}; b.x = o.x; b.y = o.y; b.z = o.z; memcpy(b.c, o.c, sizeof o.c); }
    template<int N> static Creature upgrade(const CreatureT<N>& o) {
        Creature c = {}; memcpy(&c, &o, offsetof(Creature, carry)); memcpy(c.carry, o.carry, sizeof o.carry);
        c.idleT = o.idleT; c.goal = o.goal; c.hasGoal = o.hasGoal; c.hp = o.hp; c.level = o.level; c.hurtT = o.hurtT; c.atkT = o.atkT; c.targetMob = o.targetMob; return c;
    }
    void save() {
        if (noSave) return;
        FILE* f = fopen(savePath, "wb"); if (!f) { toast(0xff8080ff, "Could not save to %s", savePath); return; }
        wr(f, MAGIC); wr(f, g_seed); wr(f, pos); wr(f, yaw); wr(f, pitch); wr(f, inv); wr(f, won); wr(f, time); wr(f, nextId);
        wr(f, hp); wr(f, food); wr(f, womb); wr(f, feverClock); wr(f, stBroken); wr(f, stEaten); wr(f, stFed); wr(f, stKills); wr(f, stBorn); wr(f, stCrafted); wr(f, stGot); wr(f, biomesSeen); wr(f, objIdx); wr(f, placedBladder); wr(f, stGob); wr(f, stSwallowed); wr(f, stSqueezed); wr(f, stEyes); wr(f, grow); wr(f, changeAmt); wr(f, stChoir); wr(f, stStrung); wr(f, stDinner); wr(f, stSky);
        u32 n = (u32)cr.size(); wr(f, n); for (auto& c : cr) wr(f, c);
        n = (u32)bladders.size(); wr(f, n); for (auto& b : bladders) wr(f, b);
        n = 0; for (auto& kv : w.map) if (kv.second->modified) n++; for (auto& kv : w.saved) if (!w.find((int)(kv.first >> 32), (int)(u32)kv.first)) n++;
        wr(f, n);
        for (auto& kv : w.map) if (kv.second->modified) { wr(f, kv.second->cx); wr(f, kv.second->cz); fwrite(kv.second->b, sizeof kv.second->b, 1, f); }
        for (auto& kv : w.saved) { int cx = (int)(kv.first >> 32), cz = (int)(u32)kv.first; if (w.find(cx, cz)) continue; wr(f, cx); wr(f, cz); fwrite(kv.second.data(), kv.second.size(), 1, f); }
        fclose(f); saveT = 2.5f;
    }
    bool load() {
        FILE* f = fopen(savePath, "rb"); if (!f) return false; u32 magic = 0; if (!rd(f, magic) || (magic != MAGIC && magic != MAGIC2 && magic != MAGIC3 && magic != MAGIC4 && magic != MAGIC5)) { fclose(f); return false; }
        int ver = magic == MAGIC2 ? 2 : magic == MAGIC3 ? 3 : magic == MAGIC4 ? 4 : magic == MAGIC5 ? 5 : 6, ni = ver == 2 ? ITEMS2 : ver == 3 ? ITEMS3 : ver == 4 ? ITEMS4 : I_COUNT, nm = ver == 2 ? MOBS2 : ver == 3 ? MOBS3 : ver == 4 ? MOBS4 : ver == 5 ? MOBS5 : M_COUNT;
        newWorld(0); toasts.clear(); birth = 0;
        rd(f, g_seed); rd(f, pos); rd(f, yaw); rd(f, pitch); rdN(f, inv, ni); rd(f, won); rd(f, time); rd(f, nextId);
        rd(f, hp); rd(f, food); rd(f, womb); rd(f, feverClock); rd(f, stBroken); rd(f, stEaten); rd(f, stFed); rdN(f, stKills, nm); rd(f, stBorn); rdN(f, stCrafted, ni); rdN(f, stGot, ni); rd(f, biomesSeen); rd(f, objIdx); rd(f, placedBladder); if (ver >= 3) rd(f, stGob); if (ver >= 4) { rd(f, stSwallowed); rd(f, stSqueezed); rd(f, stEyes); rd(f, grow); } if (ver >= 5) { rd(f, changeAmt); rd(f, stChoir); rd(f, stStrung); } if (ver >= 6) { rd(f, stDinner); rd(f, stSky); }
        u32 n = 0; rd(f, n); cr.resize(n); for (u32 i = 0; i < n; i++) { if (ver == 2) rdCreature<ITEMS2>(f, cr[i]); else if (ver == 3) rdCreature<ITEMS3>(f, cr[i]); else if (ver == 4) rdCreature<ITEMS4>(f, cr[i]); else rd(f, cr[i]); }
        rd(f, n); bladders.resize(n); for (u32 i = 0; i < n; i++) { if (ver == 2) rdBladder<ITEMS2>(f, bladders[i]); else if (ver == 3) rdBladder<ITEMS3>(f, bladders[i]); else if (ver == 4) rdBladder<ITEMS4>(f, bladders[i]); else rd(f, bladders[i]); }
        rd(f, n); for (u32 i = 0; i < n; i++) { int cx, cz; rd(f, cx); rd(f, cz); std::vector<u8> b(CH * CZ * CX); if (fread(b.data(), b.size(), 1, f) != 1) break; w.saved[ckey(cx, cz)] = b; }
        fclose(f); for (auto& c : cr) { c.state = 0; c.timer = 0; c.itemTarget = -1; c.hasGoal = false; c.targetMob = -1; }
        if (hp <= 0) hp = 50;
        toast(0xffd0d0ff, "The meat remembers you. (save loaded)"); return true;
    }
    // Run at the end of the --shots tour: writes a save in each older format, loads it, saves it in the new one, loads that.
    bool testSaves(const char* path) { return testSave<ITEMS2, MOBS2>(path, MAGIC2) && testSave<ITEMS3, MOBS3>(path, MAGIC3) && testSave<ITEMS4, MOBS4>(path, MAGIC4) && testSave<ITEMS5, MOBS5>(path, MAGIC5); }
    template<int NI, int NM> bool testSave(const char* path, u32 magic) {
        strcpy(savePath, path); FILE* f = fopen(path, "wb"); if (!f) return false; int zi[NI] = { 0 }; zi[FLESH] = 7; zi[I_JAW] = 1; int zk[NM] = { 1, 2, 3, 4 }, zb[C_COUNT] = { 5 }, wb[3] = { 1, 2, 3 };
        wr(f, magic); wr(f, g_seed); wr(f, V(1, 60, 2)); wr(f, 0.5f); wr(f, 0.1f); wr(f, zi); wr(f, false); wr(f, 12.0f); wr(f, 9); wr(f, 77.0f); wr(f, 55.0f); wr(f, wb); wr(f, 3.0f); wr(f, 11); wr(f, 12); wr(f, 13); wr(f, zk); wr(f, zb); wr(f, zi); wr(f, zi); wr(f, 3); wr(f, 6); wr(f, true); if (magic != MAGIC2) wr(f, 21); if (magic == MAGIC4 || magic == MAGIC5) { float zg[6] = { 0 }; wr(f, 0); wr(f, 0); wr(f, 0); wr(f, zg); } if (magic == MAGIC5) { wr(f, 0.0f); wr(f, 0); wr(f, 0); }
        CreatureT<NI> c = {}; c.type = C_HAULER; c.id = 4; c.home = V(5, 6, 7); c.carry[I_JAW] = 3; c.hp = 33; c.level = 2; wr(f, 1u); wr(f, c); BladderT<NI> b = {}; b.x = 8; b.c[I_JAW] = 6; wr(f, 1u); wr(f, b);
        wr(f, 1u); wr(f, 3); wr(f, -4); std::vector<u8> blk(CH * CZ * CX, (u8)FAT); fwrite(blk.data(), blk.size(), 1, f); fclose(f);
        for (int pass = 0; pass < 2; pass++) {
            if (!load()) return false; auto it = w.saved.find(ckey(3, -4));
            if (inv[FLESH] != 7 || inv[I_JAW] != 1 || inv[SINEW] || hp != 77 || food != 55 || stKills[3] != 4 || stKills[M_DRAGGER] || stBorn[0] != 5 || stGot[FLESH] != 7 || objIdx != 6 || !placedBladder) return false;
            if (cr.size() != 1 || cr[0].carry[I_JAW] != 3 || cr[0].carry[SINEW] || cr[0].hp != 33 || cr[0].level != 2 || cr[0].home.z != 7 || bladders.size() != 1 || bladders[0].x != 8 || bladders[0].c[I_JAW] != 6 || it == w.saved.end() || it->second[99] != FAT) return false;
            if (inv[EGG] || inv[BOIL] || inv[ARM] || stKills[M_MOTHER] || stKills[M_HUSK] || stGob != (magic != MAGIC2 ? 21 : 0) || stEyes != (pass ? 5 : 0) || grow[2] != (pass ? 0.5f : 0.0f) || changeAmt != (pass ? 47.0f : 0.0f) || stStrung != (pass ? 3 : 0) || stKills[M_HEAP] || stDinner != (pass ? 2 : 0) || stSky != (pass ? 6 : 0)) return false;
            if (!pass) { stEyes = 5; grow[2] = 0.5f; changeAmt = 47; stStrung = 3; stDinner = 2; stSky = 6; noSave = false; save(); noSave = true; }
        }
        DeleteFileA(path); return true;
    }
    void init(Renderer* r, Audio* a, Input* i, bool fresh, u32 seed = 0) {
        R = r; A = a; in = i;
        char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) s[1] = 0; snprintf(savePath, sizeof savePath, "%sjohnjohn.sav", exe);
        if (seed) { noSave = true; newWorld(seed); }
        else if (fresh || !load()) newWorld(GetTickCount() | 1);
        streamChunks(true);
        if (pos.y < 2) pos = spawnPoint();
        unstick();
    }
    void unstick() { for (int i = 0; i < CH && !boxFree(pos); i++) pos.y += 1; }

    // ------------------------------------------------------------------------------------------ chunks
    void streamChunks(bool all) {
        int pcx = ifloor(pos.x / CX), pcz = ifloor(pos.z / CZ); int gen = all ? 100000 : 3, mesh = all ? 100000 : 5;
        for (int r = 0; r <= RAD + 1 && gen > 0; r++) for (int dz = -r; dz <= r && gen > 0; dz++) for (int dx = -r; dx <= r && gen > 0; dx++) {
            if (abs(dx) != r && abs(dz) != r) continue; if (!w.find(pcx + dx, pcz + dz)) { w.need(pcx + dx, pcz + dz); gen--; }
        }
        for (int r = 0; r <= RAD && mesh > 0; r++) for (int dz = -r; dz <= r && mesh > 0; dz++) for (int dx = -r; dx <= r && mesh > 0; dx++) {
            if (abs(dx) != r && abs(dz) != r) continue; Chunk* c = w.find(pcx + dx, pcz + dz); if (!c || !c->dirty) continue;
            bool nb = true; for (int k = 0; k < 9; k++) if (!w.find(pcx + dx + k % 3 - 1, pcz + dz + k / 3 - 1)) nb = false; if (!nb) continue;
            mesher.build(w, c, tmpOp, tmpLq); R->uploadMesh(c->mesh[0], tmpOp); R->uploadMesh(c->mesh[1], tmpLq); c->dirty = false; c->meshed = true; mesh--;
        }
        drawList.clear();
        for (auto& kv : w.map) { Chunk* c = kv.second; int dx = c->cx - pcx, dz = c->cz - pcz;
            if (abs(dx) > RAD + 2 || abs(dz) > RAD + 2) { if (c->meshed) { R->freeMesh(c->mesh[0]); R->freeMesh(c->mesh[1]); c->meshed = false; c->dirty = true; } continue; }
            if (abs(dx) > RAD || abs(dz) > RAD || !c->meshed) continue;
            vec3 ctr = V(c->cx * CX + 8.0f, 40, c->cz * CZ + 8.0f); vec3 f = dirFrom(yaw, pitch);
            if (dot(ctr - eye(), f) < -48) continue; drawList.push_back(c);
        }
        std::sort(drawList.begin(), drawList.end(), [&](const Chunk* a, const Chunk* b) { int ax = a->cx - pcx, az = a->cz - pcz, bx = b->cx - pcx, bz = b->cz - pcz; return ax * ax + az * az < bx * bx + bz * bz; });
    }

    // ------------------------------------------------------------------------------------------ helpers
    vec3 eye() { return V(pos.x, pos.y + 1.62f + eyeOff, pos.z); }
    int lightAt(vec3 p) { int x = ifloor(p.x), y = ifloor(p.y), z = ifloor(p.z); int t = -1; for (int yy = CH - 1; yy >= 0; yy--) { int b = w.get(x, yy, z); if (b != AIR && !isWisp(b)) { t = yy; break; } } if (y > t) return 31; return tmax(2, 31 - (t - y) * 3); }
    Bladder* bladderAt(int x, int y, int z) { for (auto& b : bladders) if (b.x == x && b.y == y && b.z == z) return &b; return 0; }
    void dropItem(vec3 p, int type, int n, float kick = 2.5f) {
        if (n <= 0 || type == AIR) return; Item it; it.p = p; it.v = V(rnd(-1, 1) * kick * 0.5f, kick, rnd(-1, 1) * kick * 0.5f); it.type = (u8)type; it.n = n; it.age = 0; it.spin = rnd(0, 6); it.claimed = -1; it.claimT = 0; it.alive = true;
        items.push_back(it); if (items.size() > 700) items.erase(items.begin());
    }
    void addPart(vec3 p, vec3 v, float life, float size, int type, int kind) { if (parts.size() > 2600) return; Particle q; q.p = p; q.v = v; q.home = p; q.life = life; q.size = size; q.t = 0; q.type = (u8)type; q.kind = (u8)kind; parts.push_back(q); }
    void burst(vec3 p, int type, int n, float sp = 3) { for (int i = 0; i < n; i++) addPart(p, V(rnd(-1, 1) * sp, rnd(0.3f, 1.4f) * sp, rnd(-1, 1) * sp), rnd(0.5f, 1.2f), rnd(0.03f, 0.08f), type, type == BLOOD ? P_BLOOD : P_CHIP); }
    void gore(vec3 p, int n, float sp = 4) { burst(p, BLOOD, n, sp); for (int i = 0; i < n / 4; i++) addPart(p, V(rnd(-1, 1) * sp, rnd(0.5f, 1.5f) * sp, rnd(-1, 1) * sp), rnd(1.0f, 2.0f), rnd(0.06f, 0.12f), (rnd() < 0.5f) ? FLESH : FAT, P_CHIP); }
    // Gibs: whole pieces that tumble, bounce, bleed as they go and lie there for a while.
    void gibs(vec3 p, int n, float sp) {
        static const u8 kinds[] = { FLESH, T_RAW, LIVER, INTESTINE, BONE, FAT, T_RAW, EYE, INTESTINE, TEETH };
        for (int i = 0; i < n; i++) { int t = kinds[rndi(10)]; float s = t == EYE ? 0.10f : t == TEETH ? 0.05f : rnd(0.08f, 0.17f); addPart(p + V(rnd(-0.2f, 0.2f), rnd(0, 0.3f), rnd(-0.2f, 0.2f)), V(rnd(-1, 1) * sp, rnd(0.5f, 1.4f) * sp, rnd(-1, 1) * sp), rnd(9, 20), s, t, P_GIB); if (parts.back().kind == P_GIB) parts.back().home = V(rnd(0, 6), 0, 0); }
    }
    void addSplat(vec3 p, float size, int type = T_SPLAT) {
        Splat s; s.p = p; s.size = size * 1.4f; s.type = type; s.maxLife = s.life = rnd(35, 70); buildSplat(s); if (s.v.empty()) return;
        if (splats.size() > 600) splats.erase(splats.begin(), splats.begin() + 60); splats.push_back(std::move(s));
    }
    // Wraps a splat over every exposed block face it touches, following the same smoothed corners as the terrain mesh.
    void buildSplat(Splat& s) {
        s.v.clear(); const float* sp = &s.p.x; float R = s.size; int n = R < 0.4f ? 3 : 5;
        for (int y = ifloor(s.p.y - R); y <= ifloor(s.p.y + R); y++) for (int z = ifloor(s.p.z - R); z <= ifloor(s.p.z + R); z++) for (int x = ifloor(s.p.x - R); x <= ifloor(s.p.x + R); x++) {
            int b = w.get(x, y, z); if (!isSolid(b) || isBall(b)) continue; int blk[3] = { x, y, z };
            for (int f = 0; f < 6; f++) {
                int nx = x + FACE_N[f][0], ny = y + FACE_N[f][1], nz = z + FACE_N[f][2], nb = w.get(nx, ny, nz); if (isOpaque(nb) || isLiquid(nb)) continue;
                int na = f / 2; float pd = blk[na] + ((f & 1) ? 0.0f : 1.0f) - sp[na]; if (fabsf(pd) > R * 0.95f) continue;
                const int (*q)[3] = FACE_C[f]; int sa = 0, ta = 0; for (int a = 0; a < 3; a++) { if (q[1][a] != q[0][a]) sa = a; if (q[3][a] != q[0][a]) ta = a; }
                float sd = (float)(q[1][sa] - q[0][sa]), td = (float)(q[3][ta] - q[0][ta]), sc = (sp[sa] - blk[sa] - q[0][sa]) * sd, tc = (sp[ta] - blk[ta] - q[0][ta]) * td;
                float s0 = clampf(sc - R, 0, 1), s1 = clampf(sc + R, 0, 1), t0 = clampf(tc - R, 0, 1), t1 = clampf(tc + R, 0, 1); if (s1 - s0 < 0.02f || t1 - t0 < 0.02f) continue;
                vec3 fn = V((float)FACE_N[f][0], (float)FACE_N[f][1], (float)FACE_N[f][2]), c[4], cn[4]; bool nat = BI[b].natural;
                for (int k = 0; k < 4; k++) { int cx = x + q[k][0], cy = y + q[k][1], cz = z + q[k][2]; vec3 N = V(0, 0, 0), off = V(0, 0, 0); if (nat) off = cornerOff([&](int i, int j, int l) { return w.get(cx + i, cy + j, cz + l); }, cx, cy, cz, N); c[k] = V((float)cx, (float)cy, (float)cz) + off; cn[k] = dot(N, fn) > 0 ? norm(norm(N) * 1.4f + fn * 0.5f) : fn; }
                int L = lightAt(V(nx + 0.5f, ny + 0.5f, nz + 0.5f)); VV g[6][6]; int ex[6][6];
                for (int j = 0; j <= n; j++) for (int i = 0; i <= n; i++) {
                    float u = s0 + (s1 - s0) * i / n, v = t0 + (t1 - t0) * j / n;
                    // the terrain quad may be split along either diagonal: sit on whichever is further out
                    vec3 a = u > v ? c[0] + (c[1] - c[0]) * u + (c[2] - c[1]) * v : c[0] + (c[3] - c[0]) * v + (c[2] - c[3]) * u;
                    vec3 d = u + v < 1 ? c[0] + (c[1] - c[0]) * u + (c[3] - c[0]) * v : c[2] + (c[3] - c[2]) * (1 - u) + (c[1] - c[2]) * (1 - v);
                    vec3 nn = norm(cn[0] * ((1 - u) * (1 - v)) + cn[1] * (u * (1 - v)) + cn[2] * (u * v) + cn[3] * ((1 - u) * v)), p = (dot(a - d, fn) > 0 ? a : d) + fn * 0.014f;
                    float du = u - sc, dv = v - tc; ex[j][i] = (int)(clampf(1 - sqrtf(du * du + dv * dv + pd * pd) / R, 0, 1) * 255); VV o = { p.x, p.y, p.z, packD(s.type, 3, L, nat, ex[j][i]), packN(nn) }; g[j][i] = o;
                }
                for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { if (!(ex[j][i] | ex[j][i + 1] | ex[j + 1][i] | ex[j + 1][i + 1])) continue; VV t[6] = { g[j][i], g[j][i + 1], g[j + 1][i + 1], g[j][i], g[j + 1][i + 1], g[j + 1][i] }; s.v.insert(s.v.end(), t, t + 6); }
            }
        }
    }
    void resplat(int x, int y, int z) { vec3 c = V(x + 0.5f, y + 0.5f, z + 0.5f); for (auto& s : splats) if (len(s.p - c) < s.size + 2.2f) buildSplat(s); }
    void blot(float r0, float r1, u32 rgb, float life) { Blot b = { rnd(0.05f, 0.95f), rnd(0.05f, 0.8f), rnd(r0, r1), life, 0, rgb }; if (blots.size() < 40) blots.push_back(b); }
    void sfx(int id, vec3 at, float g, float rate = 1) { A->at(id, at - eye(), V(cosf(yaw), 0, sinf(yaw)), g, rate); }
    void gain(int t, int n) { inv[t] += n; stGot[t] += n; }
    void breakBlock(int x, int y, int z, bool byPlayer) {
        int b = w.get(x, y, z); if (b == AIR || b == BEDBONE || isLiquid(b)) return;
        vec3 c = V(x + 0.5f, y + 0.5f, z + 0.5f);
        if (b == BLADDER) { Bladder* bl = bladderAt(x, y, z); if (bl) { for (int i = 0; i < I_COUNT; i++) if (bl->c[i]) dropItem(c, i, bl->c[i], 3); *bl = bladders.back(); bladders.pop_back(); } }
        int fill = AIR; for (int f = 0; f < 6; f++) if (f != 3) { int nb = w.get(x + FACE_N[f][0], y + FACE_N[f][1], z + FACE_N[f][2]); if (isLiquid(nb)) fill = nb; }
        w.set(x, y, z, fill);
        for (int k = 1; k <= 2; k++) if (w.get(x, y + k, z) == ARM) { w.set(x, y + k, z, AIR); gore(V(x + 0.5f, y + k + 0.5f, z + 0.5f), 10, 3); } else if (w.get(x, y + k, z) == HAIR) { w.set(x, y + k, z, AIR); dropItem(V(x + 0.5f, y + k + 0.5f, z + 0.5f), HAIR, 1); }
        { int n = 0; for (int k = 1; k <= 8 && w.get(x, y - k, z) == SINEW; k++) { w.set(x, y - k, z, AIR); n++; } if (n) dropItem(V(x + 0.5f, y - 0.5f, z + 0.5f), SINEW, n); }   // whatever hung from it falls
        resplat(x, y, z);
        if (b == EGG) hatch(c);
        if (b == BOIL) popBoil(c);
        if (b == HUNG || w.get(x, y - 1, z) == HUNG) cutStrung(x, b == HUNG ? y : y - 1, z);
        if (b == FACE) cutFace(c); if (b == ARM) { gibs(c, 3, 4); if (rnd() < 0.3f) dropItem(c, BONE, 1); }
        if (b != EGG || (byPlayer && rnd() < 0.25f)) dropItem(c, BI[b].drop, BI[b].dropN, byPlayer ? 2.5f : 3.5f);
        bool hard = b == BONE || b == TEETH || b == BONEBRICK;
        if (hard) { burst(c, b, 14); sfx(S_CRACK, c, 0.6f); }
        if (b == PUS || b == CYST) {   // it bursts, and it reaches you
            for (int i = 0; i < 26; i++) addPart(c, V(rnd(-3, 3), rnd(3, 8), rnd(-3, 3)), 2, rnd(0.03f, 0.08f), PUS, P_BLOOD); for (int i = 0; i < 4; i++) addSplat(V(c.x + rnd(-1, 1), (float)y, c.z + rnd(-1, 1)), rnd(0.3f, 0.7f), T_PUSSPLAT);
            if (len(c - eye()) < 4) { for (int i = 0; i < 5; i++) blot(0.03f, 0.10f, 0xb8b040, rnd(3, 6)); sick += 12; } }
        if (b == GOB || b == LIVER || b == INTESTINE) gibs(c, 3, 4);
        if (!hard) { gore(c, 18, 3.5f); if (b == PUS || b == CYST) burst(c, PUS, 16, 4); if (y > 0 && isSolid(w.get(x, y - 1, z))) addSplat(V(c.x, (float)y + 0.02f, c.z), rnd(0.4f, 0.8f)); }
        if (b == CYST || b == PUS) sfx(S_SPLASH, c, 0.6f, 1.4f);
        sfx(S_BREAK, c, byPlayer ? 0.7f : 0.5f, hard ? 1.4f : 1.0f);
        if (byPlayer) stBroken++;
    }

    // ------------------------------------------------------------------------------------------ eggs, boils, growths, Great Eyes
    void hatch(vec3 c) {   // the membrane splits and it drops out in its own water
        sfx(S_BIRTH, c, 0.8f, 1.5f); sfx(S_SPLASH, c, 0.6f, 1.2f); for (int i = 0; i < 30; i++) addPart(c, V(rnd(-3, 3), rnd(1, 5), rnd(-3, 3)), 2, rnd(0.03f, 0.08f), i % 3 ? T_VOMIT : BLOOD, i % 3 ? P_VOMIT : P_BLOOD);
        addSplat(V(c.x, floorf(c.y) + 0.02f, c.z), rnd(0.8f, 1.2f), T_PUSSPLAT); int n = 0; for (auto& m : mobs) if (m.alive && m.type == M_GRUB) n++;
        if (n < 14) { Mob m = {}; m.type = M_GRUB; m.alive = true; m.targetCr = -1; m.p = V(c.x, floorf(c.y) + 0.05f, c.z); m.v = V(rnd(-2, 2), 4, rnd(-2, 2)); m.hp = MI[M_GRUB].hp; m.yaw = rnd(0, 6.28f); mobs.push_back(m); }
    }
    void popBoil(vec3 c) {
        sfx(S_SQUEEZE, c, 0.5f, 1.8f); sfx(S_SPLASH, c, 1.0f, 0.8f); shake = tmax(shake, 0.4f);
        for (int i = 0; i < 210; i++) { float a = rnd(0, 6.28f), r = rnd(0, 3.4f), k = rnd(); addPart(c + V(0, 0.3f + k * 0.8f, 0), V(cosf(a) * r, 2 + k * 11, sinf(a) * r), 4, 0.018f + 0.05f * rnd() * rnd(), i % 5 == 4 ? BLOOD : PUS, P_BLOOD); }
        for (int i = 0; i < 7; i++) addSplat(V(c.x + rnd(-2, 2), floorf(c.y) + 0.02f, c.z + rnd(-2, 2)), rnd(0.5f, 1.1f), T_PUSSPLAT); if (rnd() < 0.5f) dropItem(c, MAGGOT, 1 + rndi(2), 4);
        if (len(c - eye()) < 4.5f && !dead) { for (int i = 0; i < 8; i++) blot(0.04f, 0.13f, i % 3 ? 0xb8b040 : 0xd8cc80, rnd(3, 7)); sick += 18; if (rnd() < 0.6f) infect(); }
        for (auto& m : mobs) if (m.alive && len(m.p - c) < 3.5f) hitMob(m, 8, c);
    }
    void infect() {   // something gets in under your skin
        for (int i = 0; i < 6; i++) { int k = (i * 5 + 2) % 6; if (grow[k] <= 0) { grow[k] = 0.08f; return; } }
    }
    void updateGrowths(float dt) {
        infT -= dt * (deepIn ? 3.0f : 1.0f); if (infT < 0) { infT = rnd(110, 200); infect(); }
        int ripe = 0; for (float& g : grow) if (g > 0) { bool was = g >= 0.6f; g = tmin(1.0f, g + dt / 45); if (g >= 0.6f) { ripe++; if (!was) { sfx(S_SQUELCH, eye(), 0.4f, 0.6f); toast(0xff90d0d0, "Something has come up on your arm. It is moving. (G squeezes it)"); } } }
        if (ripe && hp > 12) hp -= dt * 0.12f * ripe;
        if (in->pressed['G'] && !craftOpen && sqzT <= 0) { sqzI = 0; for (int i = 1; i < 6; i++) if (grow[i] > grow[sqzI]) sqzI = i; if (grow[sqzI] > 0.3f) { sqzT = 1.7f; A->ui(S_SQUEEZE, 0.8f); } else { toast(0xffc0c0c0, "Your arm is clean. For now."); A->ui(S_DENY, 0.3f); } }
        if (sqzT > 0) { float b = sqzT; sqzT -= dt; if (b >= 1.05f && sqzT < 1.05f) {
            float g = grow[sqzI]; grow[sqzI] = 0; stSqueezed++; hp = tmax(1.0f, hp - 1); vec3 p = armAt(sqzI, eye(), dirFrom(yaw, pitch)); vec3 f = dirFrom(yaw, pitch);
            for (int i = 0; i < 46; i++) addPart(p, f * rnd(-0.6f, 2.2f) + V(rnd(-0.9f, 0.9f), rnd(0.8f, 3.4f), rnd(-0.9f, 0.9f)), 2, rnd(0.012f, 0.035f), i % 4 == 3 ? BLOOD : PUS, P_BLOOD); for (int i = 0; i < 4; i++) blot(0.02f, 0.07f, 0xc8bc58, rnd(2, 5));
            if (g > 0.8f && rnd() < 0.4f) { gain(MAGGOT, 1); toast(0xffa0e0e0, "It pops. A maggot comes out, and keeps coming."); } else { gain(PUS, 1); toast(0xffa0e0e0, "It pops. You keep the pus."); } } }
    }
    // where growth i sits on your raised left arm
    vec3 armA(vec3 e, vec3 f) { vec3 r = V(cosf(yaw), 0, sinf(yaw)), u = cross(r, f); float k = smooth(0, 0.35f, tmin(1.7f - sqzT, sqzT)); return e - r * 0.62f - u * (0.46f + 0.5f * (1 - k)) + f * 0.42f; }
    vec3 armB(vec3 e, vec3 f) { vec3 r = V(cosf(yaw), 0, sinf(yaw)), u = cross(r, f); float k = smooth(0, 0.35f, tmin(1.7f - sqzT, sqzT)); return e + r * 0.20f - u * (0.04f + 0.8f * (1 - k)) + f * 0.60f; }
    vec3 armAt(int i, vec3 e, vec3 f) { vec3 a = armA(e, f), b = armB(e, f), ax = norm(b - a), n = norm(cross(ax, cross(e - (a + b) * 0.5f, ax))), up = cross(n, ax); if (up.y < 0) up = -up; float s = 0.36f + i * 0.105f; return a + (b - a) * s + n * 0.050f + up * ((i % 3 - 1) * 0.026f + 0.01f); }
    void popEye(int i) {
        BigEye b = eyesNear[i]; vec3 c = b.c(); stEyes++; shake = 1.2f; sfx(S_SHRIEK, c, 1.0f, 0.5f); sfx(S_SPLASH, c, 1.5f, 0.5f); sfx(S_BURP, c, 1.2f, 0.5f);
        for (int k = 0; k < 1000; k++) { vec3 d = norm(V(rnd(-1, 1), rnd(-0.1f, 1), rnd(-1, 1))); addPart(c + d * rnd(2, EYE_R), d * rnd(2, 13) + V(0, 3, 0), 5, 0.025f + 0.11f * rnd() * rnd(), k % 5 < 3 ? BLOOD : k % 5 == 3 ? T_VOMIT : FAT, k % 5 < 3 ? P_BLOOD : P_VOMIT); }
        for (int z = -4; z <= 4; z++) for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) if (x * x + y * y + z * z < 16 && b.e.y + y > 1) w.set(b.e.x + x, b.e.y + y, b.e.z + z, y < 0 ? BLOOD : AIR);
        gibs(c + V(0, 2, 0), 26, 7); for (int k = 0; k < 22; k++) { float a = rnd(0, 6.28f), r = rnd(4, 10); vec3 p = V(c.x + cosf(a) * r, 0, c.z + sinf(a) * r); p.y = groundAt(p.x, p.z, CH - 3) + 0.02f; addSplat(p, rnd(0.7f, 1.6f), k & 1 ? T_SPLAT : T_VOMIT); }
        for (int k = 0; k < 14; k++) blot(0.05f, 0.18f, k & 1 ? 0xc8c0a0 : 0x700008, rnd(3, 8)); for (int k = 0; k < 6; k++) dropItem(c + V(rnd(-2, 2), 2.5f, rnd(-2, 2)), k < 4 ? EYE : NERVE, 2, 5); dropItem(c + V(0, 3, 0), I_ICHOR, 4, 5);
        toast(0xffffd0ff, "It bursts over you, warm. The last thing it saw was you."); eyesNear.erase(eyesNear.begin() + i); tgtEye = -1; spawnFlies(c, 40);
    }
    // Which Gullets and Great Eyes are around. Cheap, but not every frame.
    void findNear() {
        gulNear.clear(); int qx = ifloor(pos.x / 144.0f), qz = ifloor(pos.z / 144.0f); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Gullet g = gulletFor(qx + i, qz + j); if (g.on) gulNear.push_back(g); }
        std::vector<BigEye> old = eyesNear; eyesNear.clear(); qx = ifloor(pos.x / 128.0f); qz = ifloor(pos.z / 128.0f);
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { BigEye b = {}; b.e = greatEyeFor(qx + i, qz + j); if (!b.e.on || !w.find(b.e.x >> 4, b.e.z >> 4) || w.get(b.e.x, b.e.y, b.e.z) != GRISTLE) continue; b.hp = 90; for (auto& o : old) if (o.e.x == b.e.x && o.e.z == b.e.z) b = o; eyesNear.push_back(b); }
        choirs.clear(); qx = ifloor(pos.x / 160.0f); qz = ifloor(pos.z / 160.0f); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Choir c = choirFor(qx + i, qz + j); if (c.on && w.find(c.x >> 4, c.z >> 4) && w.get(c.x, 2, c.z) != GOB) choirs.push_back(c); }
        // a Mother waits in every nest until someone kills her (a Gob buried at y 2 marks a dead one)
        if (pos.y < 30 && !dead) for (auto& g : gulNear) { int nx, nz; nestFor(g, nx, nz); if (len(V(nx - pos.x, 0, nz - pos.z)) > 34 || !w.find(nx >> 4, nz >> 4) || w.get(nx, 2, nz) == GOB) continue; bool have = false; for (auto& m : mobs) if (m.alive && m.type == M_MOTHER) have = true; if (!have) spawnMother(nx, nz); }
    }
    void spawnMother(int nx, int nz) { Mob m = {}; m.type = M_MOTHER; m.alive = true; m.targetCr = -1; int y = 3; while (y < 24 && isSolid(w.get(nx, y, nz))) y++; m.p = V(nx + 0.5f, (float)y, nz + 0.5f); m.goal = V((float)nx, 0, (float)nz); m.hp = MI[M_MOTHER].hp; m.yaw = 1; m.thinkT = 3; mobs.push_back(m); }
    // Eyes push you off, eggs hatch when you come near, boils go off underfoot, Gullets swallow.
    void updateDepths(float dt) {
        nearT -= dt; if (nearT < 0) { nearT = 0.5f; findNear(); }
        deepIn = pos.y < 21 && terrainHeight(ifloor(pos.x), ifloor(pos.z)) > pos.y + 13; deep = approach(deep, deepIn ? 1.0f : 0.0f, dt * 0.6f); A->drone = 1 + deep * 1.3f;
        for (auto& b : eyesNear) { b.hurtT -= dt; vec3 d = pos + V(0, 0.9f, 0) - b.c(); float l = len(d), R = EYE_R + 0.45f; if (l < R && l > 0.1f && !fly) { vec3 q = pos + d * ((R - l) / l); if (boxFree(q)) pos = q; else { q = pos + V(0, dt * 6, 0); if (boxFree(q)) pos = q; } vel = vel * expf(-6 * dt); } }
        if (dead) { swallow = 0; return; }
        // the swallow: walls close, and you go down
        bool in_ = false; if (!fly) for (auto& g : gulNear) { float dx = g.x + 0.5f - pos.x, dz = g.z + 0.5f - pos.z; if (dx * dx + dz * dz < g.r * g.r && pos.y < g.top - 2 && pos.y > 17) {
            in_ = !climbing; if (climbing) break; vel.y = tmax(vel.y, -7.5f - 3.0f * sinf(time * 5)); if (!(in->key['W'] | in->key['A'] | in->key['S'] | in->key['D'])) { vel.x += dx * dt * 5; vel.z += dz * dt * 5; } break; } }
        if (in_ && swallow <= 0) { stSwallowed++; A->ui(S_SWALLOW, 1.0f, 0.8f); toast(0xffa0a0ff, "It swallows. You go down whole."); }
        if (in_ && fmodf(time, 1.1f) < dt) { A->ui(S_SWALLOW, 0.6f, 0.7f + rnd() * 0.3f); shake = tmax(shake, 0.5f); blot(0.03f, 0.10f, 0x90a050, 3); }
        swallow = approach(swallow, in_ ? 1.0f : 0.0f, dt * 2);
        eggT -= dt; if (eggT < 0 && !fly) { eggT = 0.12f; int x = ifloor(pos.x) + rndi(7) - 3, z = ifloor(pos.z) + rndi(7) - 3, y = ifloor(pos.y) + rndi(4) - 1; if (w.get(x, y, z) == EGG && rnd() < 0.35f) breakBlock(x, y, z, false); }
        int bx = ifloor(pos.x), by = ifloor(pos.y - 0.2f), bz = ifloor(pos.z); if (!fly && onGround && w.get(bx, by, bz) == BOIL) { breakBlock(bx, by, bz, false); vel.y = 12.0f; onGround = false; }
        updateGrowths(dt); updateColossus(dt);
    }
    // ------------------------------------------------------------------------------------------ the Colossus: something the size of a hill, always walking
    float farGround(float x, float z) { int ix = ifloor(x), iz = ifloor(z); return w.find(ix >> 4, iz >> 4) ? w.topSolid(ix, iz, true) + 1.0f : tmax((float)SEA, terrainHeight(ix, iz)); }
    void placeColossus(vec3 p, float yw) { col.on = true; col.p = p; col.yaw = yw; col.ph = 0; col.callT = 8; col.gy = farGround(p.x, p.z); vec3 f = V(sinf(yw), 0, -cosf(yw)), r = V(cosf(yw), 0, sinf(yw)); for (int i = 0; i < 2; i++) { col.foot[i] = p + r * (i ? 3.4f : -3.4f) + f * (i ? -5.0f : 5.0f); col.foot[i].y = farGround(col.foot[i].x, col.foot[i].z); col.cur[i] = col.foot[i]; } }
    void updateColossus(float dt) {
        if (!col.on) { if (time < 90 || noSave) return; float a = rnd(0, 6.28f); placeColossus(pos + V(sinf(a), 0, cosf(a)) * 85, a); return; }
        vec3 to = V(pos.x - col.p.x, 0, pos.z - col.p.z); if (len(to) > 160) { col.on = false; return; }
        // it circles you, sometimes closer than you'd like
        float ring = 42 + 24 * sinf(time * 0.021f); vec3 out = norm(-to), tan_ = V(-out.z, 0, out.x), goal = pos + norm(out + tan_ * 0.6f) * ring, d = goal - col.p; col.yaw += clampf(wrapAngle(atan2f(d.x, -d.z) - col.yaw), -1, 1) * dt * 0.3f;
        vec3 f = V(sinf(col.yaw), 0, -cosf(col.yaw)), r = V(cosf(col.yaw), 0, sinf(col.yaw)); const float HALF = 2.6f, STR = 13; col.p = col.p + f * (STR / HALF * dt); float o = col.ph; col.ph += dt / (HALF * 2); col.gy = lerpf(col.gy, (col.cur[0].y + col.cur[1].y) * 0.5f, 1 - expf(-dt));
        for (int i = 0; i < 2; i++) { float u = o + i * 0.5f, v = col.ph + i * 0.5f; u -= floorf(u); v -= floorf(v);
            if (u < 0.5f) { vec3 t = col.p + f * (STR * 0.5f) + r * (i ? 3.4f : -3.4f); t.y = farGround(t.x, t.z); float k = smooth(0, 1, u * 2); if (v >= 0.5f) { col.foot[i] = col.cur[i] = t; stomp(t); } else { vec3 c = col.foot[i] + (t - col.foot[i]) * k; c.y += sinf(k * PI) * 5; col.cur[i] = c; } } }
        col.callT -= dt; if (col.callT < 0) { col.callT = rnd(18, 40); float l = len(to); A->ui(S_MOAN, clampf(40 / (20 + l), 0.1f, 0.9f), 0.32f); }
    }
    void stomp(vec3 t) {
        float l = len(t - pos); A->ui(S_STOMP, clampf(16 / (8 + l), 0, 1.0f), 0.8f + rnd() * 0.2f); shake = tmax(shake, clampf(1.5f - l / 45, 0, 1.3f)); if (l > 60) return;
        for (int i = 0; i < 70; i++) { float a = rnd(0, 6.28f); addPart(t + V(cosf(a) * 2.6f, 0.3f, sinf(a) * 2.6f), V(cosf(a) * rnd(2, 6), rnd(2, 7), sinf(a) * rnd(2, 6)), 3, rnd(0.05f, 0.14f), i % 4 ? BLOOD : FLESH, i % 4 ? P_BLOOD : P_CHIP); } addSplat(t + V(0, 0.02f, 0), 2.2f);
        if (l < 3.6f && !fly) hurt(55, t, "stepped on by the Colossus"); for (auto& m : mobs) if (m.alive && len(m.p - t) < 3.4f) hitMob(m, 200, t);
    }

    // ------------------------------------------------------------------------------------------ player physics and survival
    bool boxFree(vec3 p) {
        int x0 = ifloor(p.x - 0.3f), x1 = ifloor(p.x + 0.3f), y0 = ifloor(p.y), y1 = ifloor(p.y + 1.79f), z0 = ifloor(p.z - 0.3f), z1 = ifloor(p.z + 0.3f);
        for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) if (isSolid(w.get(x, y, z))) return false; return true;
    }
    void moveAxis(int ax, float d) {
        float* pp = &pos.x; float old = pp[ax]; pp[ax] += d; if (boxFree(pos)) return;
        if (ax != 1 && onGround && !fly) { vec3 up = pos; up.y = floorf(pos.y + 1.0f) + 0.001f; if (up.y - pos.y <= 1.05f && boxFree(up)) { eyeOff -= up.y - pos.y; pos = up; return; } }
        pp[ax] = old; float s = d > 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 20; i++) { pp[ax] += s * fabsf(d) / 20.0f; if (!boxFree(pos)) { pp[ax] -= s * fabsf(d) / 20.0f; break; } }
        (&vel.x)[ax] = 0; if (ax == 1 && d < 0) onGround = true;
    }
    void hurt(float d, vec3 from, const char* why) {
        if (dead || d <= 0 || birth > 0) return; hp -= d; hurtT = 0.6f; shake = tmax(shake, 0.25f);
        vec3 k = norm(V(pos.x - from.x, 0, pos.z - from.z)); vel = vel + k * (3 + d * 0.3f); vel.y = tmax(vel.y, 2.5f);
        A->ui(S_HURT, 0.6f, 0.9f + rnd() * 0.2f); int nb = 2 + (int)(d / 4); for (int i = 0; i < nb; i++) blot(0.04f, 0.12f, 0x5a0004, rnd(3, 6));
        gore(eye() + dirFrom(yaw, pitch) * 0.5f, 6, 2);
        if (hp <= 0) { hp = 0; dead = true; deathT = 0; gore(pos + V(0, 1, 0), 60, 5); gibs(pos + V(0, 1, 0), 14, 5); addSplat(pos, 1.6f); A->ui(S_DIE, 0.9f, 0.6f); toast(0xff8080ff, "You were %s.", why); }
    }
    void respawn() {
        dead = false; hp = 100; food = tmax(food, 60.0f); vel = V(0, 0, 0); respawnPos(); streamChunks(true); unstick(); birth = 1; huskT = tmax(huskT, 120.0f);
        for (auto& m : mobs) if (len(m.p - pos) < 24) m.alive = false;
        toast(0xffd0a0ff, womb[1] > 0 ? "The Womb spits you back out." : "The skin grows you back.");
    }
    void updatePlayer(float dt) {
        float sens = 0.0022f; if (in->captured && !craftOpen && !dead) { yaw += in->mdx * sens; pitch -= in->mdy * sens; pitch = clampf(pitch, -1.55f, 1.55f); }
        vec3 fw = V(sinf(yaw), 0, -cosf(yaw)), rt = V(cosf(yaw), 0, sinf(yaw));
        float mx = 0, mz = 0;
        if (!dead && birth <= 0) { if (in->key['W']) mz += 1; if (in->key['S']) mz -= 1; if (in->key['D']) mx += 1; if (in->key['A']) mx -= 1; }
        vec3 wish = fw * mz + rt * mx; float wl = len(wish); if (wl > 0) wish = wish * (1 / wl);
        int fb = w.get(ifloor(pos.x), ifloor(pos.y + 0.3f), ifloor(pos.z)); inLiquid = isLiquid(fb); liqType = fb; int hb = w.get(ifloor(pos.x), ifloor(pos.y + 1.62f), ifloor(pos.z)); headIn = isLiquid(hb); if (headIn) liqType = hb;
        bool sprint = in->key[VK_SHIFT] != 0 && food > 5; float speed = fly ? (sprint ? 22.0f : 11.0f) : (inLiquid ? 2.6f : (sprint ? 7.2f : 4.6f)); if (!fly && grabN) speed /= 1 + 0.8f * tmin(grabN, 3);
        float vy0 = vel.y;
        if (fly) {
            vec3 v = wish * speed; if (in->key[VK_SPACE]) v.y += speed; if (in->key[VK_CONTROL] || in->key['C']) v.y -= speed;
            vel = V(lerpf(vel.x, v.x, 1 - expf(-10 * dt)), lerpf(vel.y, v.y, 1 - expf(-10 * dt)), lerpf(vel.z, v.z, 1 - expf(-10 * dt)));
        } else {
            float acc = onGround ? 14.0f : (inLiquid ? 5.0f : 3.0f);
            vel.x = lerpf(vel.x, wish.x * speed, 1 - expf(-acc * dt)); vel.z = lerpf(vel.z, wish.z * speed, 1 - expf(-acc * dt));
            if (inLiquid) { vel.y -= 6.0f * dt; vel.y *= expf(-2.5f * dt); if (in->key[VK_SPACE] && !dead) vel.y = tmin(vel.y + 16.0f * dt, 3.2f); }
            else { vel.y -= 24.0f * dt; if (in->key[VK_SPACE] && onGround && !dead && birth <= 0) { vel.y = grabN > 1 ? 5.0f : 8.2f; onGround = false; } }
            vel.y = tmax(vel.y, -40.0f);
            // hanging sinew is a rope: SPACE climbs it
            climbing = false; if (!dead && in->key[VK_SPACE]) for (int k = 0; k < 10 && !climbing; k++) { int cx = ifloor(pos.x + (k % 5 == 1 ? 0.6f : k % 5 == 2 ? -0.6f : 0)), cz = ifloor(pos.z + (k % 5 == 3 ? 0.6f : k % 5 == 4 ? -0.6f : 0)), cy = ifloor(pos.y + (k < 5 ? 0.2f : 1.4f));
                if (w.get(cx, cy, cz) != SINEW) continue; climbing = true; vel.y = 4.2f; if (wl <= 0) { vel.x = (cx + 0.5f - pos.x) * 8; vel.z = (cz + 0.5f - pos.z) * 8; } if (fmodf(time, 0.5f) < dt) sfx(S_SQUELCH, pos, 0.3f, 1.2f); }
        }
        bool wasGround = onGround; onGround = false;
        vec3 d = vel * dt; int steps = 1 + (int)(len(d) / 0.3f);
        for (int i = 0; i < steps; i++) { moveAxis(1, d.y / steps); moveAxis(0, d.x / steps); moveAxis(2, d.z / steps); }
        if (!wasGround && onGround && !fly) { sfx(S_STEP, pos, 0.5f, 0.7f); if (vy0 < -13 && !inLiquid) { hurt((-vy0 - 13) * 4, pos + V(0, -1, 0), "splattered by a fall"); addSplat(pos + V(0, 0.02f, 0), 1.2f); } }
        eyeOff = approach(eyeOff, 0, dt * 6) * expf(-dt * 10);
        float hs = sqrtf(vel.x * vel.x + vel.z * vel.z);
        if (onGround && hs > 0.5f) { stepT += hs * dt; bob += hs * dt * 2.2f; if (stepT > 2.1f) { stepT = 0; sfx(inLiquid ? S_SPLASH : S_STEP, pos, inLiquid ? 0.25f : 0.35f, 0.8f + rnd() * 0.4f);
            if (inLiquid) bloodyFeet = liqType == BLOOD ? 14 : 0;
            for (auto& s : splats) if (s.type == T_SPLAT && s.size > 0.35f && len(s.p - pos) < s.size) { bloodyFeet = tmax(bloodyFeet, 9); sfx(S_SQUELCH, pos, 0.25f, 1.3f); break; }
            if (bloodyFeet > 0 && !inLiquid) { float sd = (bloodyFeet & 1) ? 0.16f : -0.16f; bloodyFeet--; addSplat(pos + rt * sd, 0.12f + bloodyFeet * 0.008f); } } }
        if (pos.y < -20) { respawnPos(); vel = V(0, 0, 0); }
        A->under = headIn ? 1.0f : 0.0f;
        if (dead) return;
        updateGuts(dt);
        // hunger, healing, acid
        food = tmax(0.0f, food - dt * (sprint && hs > 1 ? 0.30f : 0.15f) * (stage() == 3 ? 1.3f : 1.0f));
        regenT += dt; if (regenT > 1) { regenT = 0; if (food > 60 && hp < 100) hp = tmin(100.0f, hp + 1.2f); if (food <= 0) hurt(1.5f, pos, "starved"); }
        if ((inLiquid || headIn) && liqType == BILE && !fly) { bileT += dt; if (bileT > 0.5f) { bileT = 0; hurt(3, pos, "dissolved in bile"); sfx(S_SIZZLE, pos, 0.6f); } }
    }
    // Nausea: raw food, pus and mouthfuls of blood add up. At 100 it all comes back out, and it burns whatever is in front of you.
    void startPuke() { if (vomT > 0) return; vomT = 1.4f; vomHit = 0.3f; A->ui(S_VOMIT, 0.9f, 0.95f + rnd() * 0.1f); food = tmax(0.0f, food - 14); sick = 0; }
    void updateGuts(float dt) {
        sick = tmax(0.0f, sick - dt * 1.4f); if (headIn && !fly) sick += dt * 9;
        if (sick >= 100) { startPuke(); toast(0xff80d0c0, "You bring it all back up."); }
        if (in->pressed['V'] && !craftOpen) { if (food > 20) startPuke(); else { toast(0xffc0c0c0, "Nothing left in you to bring up."); A->ui(S_DENY, 0.3f); } }
        if (vomT > 0) {
            vomT -= dt; if (vomT < 1.1f) {
                vec3 d = dirFrom(yaw, pitch), m = eye() + d * 0.25f - V(0, 0.18f, 0); int n = 1 + (int)(dt * 220); shake = tmax(shake, 0.3f);
                for (int i = 0; i < n; i++) addPart(m, d * rnd(5, 8) + V(rnd(-0.9f, 0.9f), rnd(0.2f, 1.6f), rnd(-0.9f, 0.9f)) + vel, 3, rnd(0.025f, 0.075f), rnd() < 0.12f ? FLESH : T_VOMIT, P_VOMIT);
                vomHit -= dt; if (vomHit < 0) { vomHit = 0.22f; for (auto& mb : mobs) if (mb.alive) { vec3 to = mb.p + V(0, 0.4f, 0) - m; float l = len(to); if (l < 5.5f && dot(to, d) > l * 0.8f) { sfx(S_SIZZLE, mb.p, 0.5f); hitMob(mb, 5, pos); } } }
            }
        }
        // standing on a Gob is a mistake
        gobT -= dt; if (gobT < 0 && !fly && w.get(ifloor(pos.x), ifloor(pos.y - 0.2f), ifloor(pos.z)) == GOB) { gobT = 0.9f; sfx(S_BITE, pos, 0.8f, 0.7f); hurt(9, pos + V(rnd(-1, 1), 0, rnd(-1, 1)), "chewed up by a Gob"); }
    }
    void feedGob(int x, int y, int z) {
        int t = isRaw(selType) && inv[selType] > 0 ? selType : 0; for (int i = 1; i < I_COUNT && !t; i++) if (isRaw(i) && inv[i] > 0) t = i;
        if (!t) { toast(0xffa0d0ff, "The Gob gapes at you. It wants raw meat."); A->ui(S_DENY, 0.3f); return; }
        inv[t]--; vec3 c = V(x + 0.5f, y + 1.1f, z + 0.5f); sfx(S_SLURP, c, 0.8f); burst(c, BLOOD, 10, 2); u64 k = ((u64)(x & 0xffffff) << 32) ^ ((u64)(z & 0xffffff) << 8) ^ (u64)y; int fed = ++gobFed[k];
        if (fed % 4) { toast(0xffd0c0ff, "It swallows the %s whole. (%d of 4)", BI[t].name, fed % 4); return; }
        static const int gift[][2] = { {TEETH, 3}, {MARROW, 2}, {LIVER, 2}, {I_ICHOR, 1}, {EYE, 2}, {NERVE, 2}, {HEART, 1} }; int g = rndi(7); stGob++;
        sfx(S_BURP, c, 1.0f); for (int i = 0; i < 40; i++) addPart(c, V(rnd(-2, 2), rnd(4, 8), rnd(-2, 2)), 3, rnd(0.03f, 0.08f), T_VOMIT, P_VOMIT); gibs(c, 4, 4); dropItem(c, gift[g][0], gift[g][1], 5);
        toast(0xffa0ffff, "The Gob burps up %d %s.", gift[g][1], BI[gift[g][0]].name);
    }
    void eat() {
        static const int pri[] = { FLESH, INTESTINE, FAT, MUSCLE, SINEW, MAGGOT, EYE, LIVER, BLOOD, MARROW };
        if (food >= 99) { toast(0xffc0c0c0, "You are stuffed."); return; }
        for (int t : pri) if (inv[t] > 0) {
            inv[t]--; food = tmin(100.0f, food + BI[t].food); hp = tmin(100.0f, hp + BI[t].food * 0.3f); stEaten++; eatCd = 0.55f;
            A->ui(S_EAT, 0.7f, 0.9f + rnd() * 0.2f); burst(eye() + dirFrom(yaw, pitch) * 0.4f - V(0, 0.2f, 0), t == BLOOD ? BLOOD : t, 6, 1.5f);
            sick += t == MAGGOT ? 34.0f : t == EYE ? 24.0f : (t == BLOOD || t == INTESTINE) ? 18.0f : t == MARROW ? 4.0f : 11.0f;
            addChange(t == MAGGOT || t == EYE ? 4.0f : 1.5f); if (t == EYE) toast(0xffffd0d0, "It pops between your teeth."); if (t == MAGGOT) toast(0xffffd0d0, "They are still moving on the way down.");
            if (rnd() < 0.15f) A->ui(S_BURP, 0.5f, 1.1f);
            return; }
        toast(0xffc0c0c0, "Nothing to eat. Flesh, fat, muscle, liver, marrow, eyes, blood all work."); A->ui(S_DENY, 0.3f);
    }

    // ------------------------------------------------------------------------------------------ interaction and combat
    int ownedPlaceables(int* list) { int n = 0; for (int t = 1; t < I_COUNT; t++) if (inv[t] > 0 && BI[t].placeable) list[n++] = t; return n; }
    int weapon() { return inv[I_SPEAR] ? I_SPEAR : (inv[I_CLUB] ? I_CLUB : 0); }
    float weaponDmg() { int w_ = weapon(); return (w_ == I_SPEAR ? 20.0f : (w_ == I_CLUB ? 11.0f : 4.0f)) + (stage() == 3 ? 8.0f : 0.0f); }
    float reach() { return weapon() == I_SPEAR ? 4.8f : 3.4f; }
    bool rayCreature(vec3 o, vec3 d, float maxD, int& who, float& dist) {
        who = -1; dist = maxD; for (size_t i = 0; i < cr.size(); i++) { vec3 c = cr[i].p + V(0, 0.6f, 0); vec3 oc = c - o; float t = dot(oc, d); if (t < 0 || t > dist) continue; if (len(o + d * t - c) < 0.75f) { who = (int)i; dist = t; } } return who >= 0;
    }
    bool rayMob(vec3 o, vec3 d, float maxD, int& who, float& dist) {
        who = -1; dist = maxD; for (size_t i = 0; i < mobs.size(); i++) { Mob& m = mobs[i]; if (!m.alive) continue; vec3 c = m.p + V(0, MI[m.type].height * 0.5f, 0); vec3 oc = c - o; float t = dot(oc, d); float front = t - tmax(0.0f, MI[m.type].rad - 1); if (t < 0 || front > dist) continue; if (len(o + d * t - c) < MI[m.type].rad + 0.25f) { who = (int)i; dist = front; } } return who >= 0;
    }
    void hitMob(Mob& m, float dmg, vec3 from) {
        m.hp -= dmg; m.hurtT = 0.3f; vec3 k = norm(V(m.p.x - from.x, 0, m.p.z - from.z)); float kb = m.type == M_MAW ? 2.0f : 6.0f; if (m.type == M_HEAP) m.v = m.v + k * 1.5f; else if (m.type != M_MOTHER) { m.v = m.v + k * kb; m.v.y += 3; m.onGround = false; }
        gore(m.p + V(0, MI[m.type].height * 0.5f, 0), 10, 3); sfx(S_HIT, m.p, 0.7f, 0.8f + rnd() * 0.4f);
        if (m.type == M_MEATLING) m.thinkT = 0; if (m.type == M_HUSK && m.hp > 0) { if (m.hopT <= 0) sfx(S_SHRIEK, m.p, 1.0f, 1.2f); m.hopT = 4; }   // now it doesn't care who is looking
        if (m.hp <= 0) killMob(m);
    }
    void killMob(Mob& m) {
        if (!m.alive) return; m.alive = false; vec3 c = m.p + V(0, MI[m.type].height * 0.5f, 0); stKills[m.type]++;
        gore(c, m.type == M_MAW ? 60 : 26, 5); gibs(c, m.type == M_MAW ? 22 : m.type == M_DRAGGER ? 12 : 5, m.type == M_MAW ? 6.0f : 4.5f); sfx(S_CRACK, c, 0.7f);
        if (len(c - eye()) < 3.5f) for (int i = 0; i < 4; i++) blot(0.03f, 0.09f, 0x5a0004, rnd(2, 4)); addSplat(V(m.p.x, floorf(m.p.y) + 0.02f, m.p.z), m.type == M_MAW ? 2.2f : 1.0f); sfx(S_DIE, c, 0.9f, m.type == M_MAW ? 0.6f : 1.3f);
        switch (m.type) {
        case M_TICK: dropItem(c, BLOOD, 2 + (m.fed > 0 ? 2 : 0)); if (rnd() < 0.25f) dropItem(c, I_ICHOR, 1); break;
        case M_LEECH: dropItem(c, BLOOD, 3); break;
        case M_MAW: dropItem(c, TEETH, 3); dropItem(c, MUSCLE, 2); dropItem(c, MARROW, 1); if (rnd() < 0.5f) dropItem(c, EYE, 1); dropItem(c, I_ICHOR, 1); break;
        case M_GRUB: if (rnd() < 0.5f) dropItem(c, FAT, 1); if (rnd() < 0.25f) dropItem(c, MAGGOT, 1); break;
        case M_MOTHER: {   // she comes apart, and everything she was carrying comes with her
            w.set(ifloor(m.goal.x), 2, ifloor(m.goal.z), GOB); shake = 1.6f; sfx(S_SHRIEK, c, 1.4f, 0.6f); sfx(S_ROAR, c, 1.0f, 0.5f); gibs(c, 50, 8); gore(c, 200, 9);
            for (int i = 0; i < 160; i++) addPart(c + V(rnd(-2, 2), rnd(-1, 2), rnd(-2, 2)), V(rnd(-6, 6), rnd(2, 11), rnd(-6, 6)), 5, rnd(0.05f, 0.16f), T_VOMIT, P_VOMIT); for (int i = 0; i < 16; i++) addSplat(m.p + V(rnd(-5, 5), 0.02f, rnd(-5, 5)), rnd(0.8f, 1.8f), i % 3 ? T_SPLAT : T_PUSSPLAT); for (int i = 0; i < 12; i++) blot(0.05f, 0.16f, i & 1 ? 0x700008 : 0xb0a050, rnd(3, 8));
            dropItem(c, HEART, 3, 5); dropItem(c, I_ICHOR, 10, 5); dropItem(c, TEETH, 8, 5); dropItem(c, LIVER, 4, 5); dropItem(c, MARROW, 4, 5); dropItem(c, WOMB, 1, 5); toast(0xff80ffff, "THE MOTHER IS DEAD. Her children go quiet, and look at you."); } break;
        case M_HEAP: heapDies(m); break;
        case M_HUSK: huskT = 420; gibs(c, 18, 5); dropItem(c, SKIN, 6); dropItem(c, HEART, 1); dropItem(c, I_ICHOR, 5); toast(0xff80ffff, "Your face comes off it in one piece. There was nothing underneath."); break;
        case M_DRAGGER: dropItem(c, SINEW, 3); dropItem(c, INTESTINE, 2); dropItem(c, BONE, 2); if (rnd() < 0.4f) dropItem(c, LIVER, 1); break;
        case M_MEATLING: dropItem(c, FLESH, 2); if (rnd() < 0.5f) dropItem(c, FAT, 1); if (rnd() < 0.2f) dropItem(c, MARROW, 1); if (rnd() < 0.1f) dropItem(c, EYE, 1); break;
        }
        spawnFlies(c, 14);
    }
    void interact(float dt) {
        vec3 e = eye(), d = dirFrom(yaw, pitch);
        haveTarget = w.raycast(e, d, 6.0f, tgt, tgtPrev);
        float bd = haveTarget ? len(V(tgt[0] + 0.5f, tgt[1] + 0.5f, tgt[2] + 0.5f) - e) : 99; int who; float cd, md;
        tgtCreature = rayCreature(e, d, tmin(6.0f, bd), who, cd) ? who : -1;
        tgtMob = rayMob(e, d, tmin(reach() + 1.5f, tgtCreature >= 0 ? cd : bd), who, md) ? who : -1; if (tgtMob >= 0) tgtCreature = -1;
        tgtEye = -1; for (size_t i = 0; i < eyesNear.size(); i++) { vec3 oc = eyesNear[i].c() - e; float t = dot(oc, d), h2 = dot(oc, oc) - t * t; if (t < 0 || h2 > EYE_R * EYE_R) continue; t -= sqrtf(EYE_R * EYE_R - h2); if (t < tmin(bd, 6.0f) && tgtMob < 0 && tgtCreature < 0) { tgtEye = (int)i; haveTarget = false; md = t; } }
        atkCd -= dt; eatCd -= dt; weaponShowT -= dt;
        if (craftOpen || !in->captured || dead || birth > 0) { mining = false; return; }
        if (in->pressed['E'] && eatCd <= 0 && !dinnerEat()) eat();
        int list[I_COUNT]; int n = ownedPlaceables(list);
        if (n) { int cur = 0; for (int i = 0; i < n; i++) if (list[i] == selType) cur = i;
            if (in->wheel) { cur = ((cur - in->wheel) % n + n) % n; A->ui(S_UI, 0.2f); }
            for (int k = 0; k < 9; k++) if (in->pressed['1' + k] && k < n) { cur = k; A->ui(S_UI, 0.2f); }
            selType = list[cur]; } else selType = 0;

        if (in->lmb) {
            swing += dt * 9;
            if (tgtMob >= 0 && md <= reach()) {
                mining = false; weaponShowT = 0.8f;
                if (atkCd <= 0) { atkCd = weapon() == I_SPEAR ? 0.6f : (weapon() == I_CLUB ? 0.5f : 0.4f); swing = 0; sfx(S_SWING, e, 0.4f); hitMob(mobs[tgtMob], weaponDmg() * (0.9f + rnd() * 0.2f), pos); if (stage() == 3) { food = tmin(100.0f, food + 3); A->ui(S_BITE, 0.4f, 1.3f); } }
            } else if (tgtEye >= 0) {
                mining = false; weaponShowT = 0.8f; if (atkCd <= 0 && md <= reach()) { atkCd = 0.5f; swing = 0; hitEye(tgtEye, weaponDmg(), e + d * md); }
            } else if (tgtCreature >= 0) {
                if (!mining || mineB[0] != -1000 - tgtCreature) { mining = true; mineT = 0; mineB[0] = -1000 - tgtCreature; }
                mineT += dt / 0.8f; if (fmodf(mineT, 0.3f) < dt / 0.8f) sfx(S_SQUELCH, cr[tgtCreature].p, 0.4f);
                if (mineT >= 1) { Creature& c = cr[tgtCreature]; vec3 p = c.p + V(0, 0.8f, 0);
                    dropItem(p, HEART, 1); dropItem(p, c.body, 2); for (int i = 0; i < I_COUNT; i++) if (c.carry[i]) dropItem(p, i, c.carry[i]);
                    gore(p, 40, 4); sfx(S_BREAK, p, 0.9f, 0.7f); toast(0xffa0a0ff, "You took the %s apart.", CNAME[c.type]);
                    cr.erase(cr.begin() + tgtCreature); mining = false; mineT = 0; }
            } else if (haveTarget) {
                if (!mining || mineB[0] != tgt[0] || mineB[1] != tgt[1] || mineB[2] != tgt[2]) { mining = true; mineT = 0; memcpy(mineB, tgt, sizeof mineB); }
                int b = w.get(tgt[0], tgt[1], tgt[2]); float hard = BI[b].hardness * (inv[I_JAW] ? 0.45f : 1.0f) * (stage() ? 0.75f : 1.0f);
                float before = mineT; mineT += dt / (hard * 0.9f);
                vec3 bc = V(tgt[0] + 0.5f, tgt[1] + 0.5f, tgt[2] + 0.5f);
                if (floorf(before * 4) != floorf(mineT * 4)) { sfx(S_CHEW, bc, 0.45f, 0.8f + rnd() * 0.4f); burst(bc - d * 0.5f, (b == BONE || b == TEETH) ? b : BLOOD, 4, 1.8f); }
                if (b == BEDBONE) mineT = 0;
                if (mineT >= 1) { breakBlock(tgt[0], tgt[1], tgt[2], true); mining = false; mineT = 0; }
            } else mining = false;
        } else { mining = false; mineT = 0; swing = 0; }

        if (in->rmbHit && tgtCreature >= 0) { feed(cr[tgtCreature]); return; }
        if (in->rmbHit && haveTarget) {
            int b = w.get(tgt[0], tgt[1], tgt[2]);
            if (b == BLADDER) {
                Bladder* bl = bladderAt(tgt[0], tgt[1], tgt[2]); if (!bl) { Bladder nb = {}; nb.x = tgt[0]; nb.y = tgt[1]; nb.z = tgt[2]; bladders.push_back(nb); bl = &bladders.back(); }
                if (in->key[VK_SHIFT]) { int moved = 0; for (int t = 0; t < I_COUNT; t++) if (isRaw(t) && inv[t]) { bl->c[t] += inv[t]; moved += inv[t]; inv[t] = 0; } toast(0xffc0ffc0, moved ? "Fed %d raw meat into the bladder." : "You have no raw meat to feed it.", moved); A->ui(moved ? S_GURGLE : S_DENY, 0.4f); }
                else { int moved = bl->total(); for (int t = 0; t < I_COUNT; t++) { gain(t, bl->c[t]); bl->c[t] = 0; } if (moved) { toast(0xffc0ffc0, "Squeezed %d things out of the bladder.", moved); A->ui(S_SQUELCH, 0.6f); } else { toast(0xffc0c0c0, "The bladder is empty. Shift+right click feeds it raw meat."); A->ui(S_DENY, 0.3f); } }
                return;
            }
            if (b == GOB) { feedGob(tgt[0], tgt[1], tgt[2]); return; }
            if (selType && inv[selType] > 0) {
                int px = tgtPrev[0], py = tgtPrev[1], pz = tgtPrev[2]; int cur = w.get(px, py, pz);
                if ((cur == AIR || isLiquid(cur) || isWisp(cur)) && py >= 1 && py < CH) {
                    bool blocked = false; if (BI[selType].solid) { float x0 = pos.x - 0.3f, x1 = pos.x + 0.3f, z0 = pos.z - 0.3f, z1 = pos.z + 0.3f; if (x1 > px && x0 < px + 1 && z1 > pz && z0 < pz + 1 && pos.y + 1.79f > py && pos.y < py + 1) blocked = true;
                        for (auto& c : cr) if (ifloor(c.p.x) == px && ifloor(c.p.z) == pz && fabsf(c.p.y - py) < 1.5f) blocked = true; }
                    if (!blocked) {
                        w.set(px, py, pz, selType); inv[selType]--; resplat(px, py, pz); sfx(S_PLACE, V(px + 0.5f, py + 0.5f, pz + 0.5f), 0.6f, 0.9f + rnd() * 0.2f);
                        if (selType == BLADDER) { Bladder nb = {}; nb.x = px; nb.y = py; nb.z = pz; bladders.push_back(nb); placedBladder = true; }
                        if (selType == WOMB) { womb[0] = px; womb[1] = py; womb[2] = pz; toast(0xffd0a0ff, "The Womb knows you. You will be reborn here."); }
                        if (selType == HEART) tryAwaken(px, py, pz);
                        if (selType == BRAIN && !won) { won = true; wonT = 0; A->ui(S_WIN, 0.9f); toast(0xff80ffff, "THE SOVEREIGN BRAIN AWAKENS. The world dreams of you now."); toast(0xffffffff, "You won. Keep building, the meat goes on forever."); }
                    }
                }
            }
        }
    }
    void hitEye(int i, float dmg, vec3 at) {
        BigEye& b = eyesNear[i]; b.hp -= dmg; b.hurtT = 1.0f; vec3 n = norm(at - b.c()); shake = tmax(shake, 0.5f); sfx(S_HIT, at, 0.8f, 0.6f); sfx(S_SQUELCH, at, 0.8f, 0.6f); if (rnd() < 0.4f) sfx(S_SHRIEK, at, 0.6f, 0.45f);
        for (int k = 0; k < 36; k++) addPart(at + n * 0.1f, n * rnd(1, 5) + V(rnd(-2, 2), rnd(0, 4), rnd(-2, 2)), 3, rnd(0.03f, 0.09f), k % 3 ? BLOOD : T_VOMIT, k % 3 ? P_BLOOD : P_VOMIT); blot(0.03f, 0.09f, 0xc0b8a0, 4);
        if (b.hp <= 0) popEye(i);
    }
    void feed(Creature& c) {
        if (c.level >= 3) { toast(0xffc0c0c0, "This %s cannot grow any more.", CNAME[c.type]); A->ui(S_DENY, 0.3f); return; }
        int cost = c.level + 1;
        if (inv[I_ICHOR] < cost) { toast(0xffa0d0ff, "Feeding the %s needs %d Ichor (Digesters make it).", CNAME[c.type], cost); A->ui(S_DENY, 0.3f); return; }
        inv[I_ICHOR] -= cost; c.level++; c.hp = maxHp(c); stFed++; burst(c.p + V(0, 1, 0), I_ICHOR, 30, 3); sfx(S_LEVEL, c.p, 0.8f); sfx(S_GURGLE, c.p, 0.6f);
        toast(0xff90ff90, "The %s swells. Level %d.", CNAME[c.type], c.level);
    }
    float maxHp(const Creature& c) { return (c.type == C_GUARDIAN ? 90.0f : 40.0f) * (1 + 0.5f * c.level); }
    void tryAwaken(int x, int y, int z) {
        int b1 = w.get(x, y - 1, z), b2 = w.get(x, y - 2, z);
        auto boneish = [](int b) { return b == BONE || b == BONEBRICK; };
        int type = -1;
        if (b1 == MUSCLE && b2 == MUSCLE) type = C_GNAWER; else if (boneish(b1) && boneish(b2)) type = C_HAULER; else if (b1 == FAT && b2 == FAT) type = C_BROODER;
        else if (b1 == STOMACH && b2 == STOMACH) type = C_DIGESTER; else if (b1 == TEETH && b2 == TEETH) type = C_GUARDIAN; else if (b1 == PUS && b2 == PUS) type = C_GLOWWORM;
        if (type < 0) { toast(0xffa0d0ff, "The heart beats alone. Put it on 2 Muscle, Bone, Fat, Stomach, Teeth or Pus."); return; }
        w.set(x, y, z, AIR); w.set(x, y - 1, z, AIR); w.set(x, y - 2, z, AIR);
        Creature c = {}; c.type = type; c.body = b1 == BONEBRICK ? BONE : b1; c.id = nextId++; c.p = V(x + 0.5f, (float)(y - 2), z + 0.5f); c.home = c.p; c.yaw = yaw + PI; c.itemTarget = -1; c.bladder = -1; c.gy = c.p.y; c.targetMob = -1; c.hp = maxHp(c);
        cr.push_back(c); gore(c.p + V(0, 1, 0), 60, 5); sfx(S_BIRTH, c.p, 1.0f); stBorn[type]++;
        toast(0xff90ff90, "A %s is born! It %s.", CNAME[type], CDESC[type]);
        if (type == C_HAULER && bladders.empty()) toast(0xffa0d0ff, "Haulers need a Bladder nearby to fill.");
        if (type == C_DIGESTER) toast(0xffa0d0ff, "Digesters eat raw meat out of a nearby Bladder and leave Ichor in it.");
    }
    void spawnCreature(int type, int x, int z, int body) {
        Creature c = {}; c.type = type; c.body = body; c.id = nextId++; c.p = V(x + 0.5f, groundAt(x + 0.5f, z + 0.5f, CH - 3), z + 0.5f); c.home = c.p; c.yaw = rnd(0, 6.28f); c.itemTarget = -1; c.bladder = -1; c.gy = c.p.y; c.targetMob = -1; c.hp = maxHp(c); cr.push_back(c);
    }
    void spawnMobAt(int type, vec3 p) { Mob m = {}; m.alive = true; m.targetCr = -1; m.type = type; m.p = p; m.yaw = rnd(0, 6.28f); m.hp = MI[type].hp; mobs.push_back(m); }
    void craft(int i, int times) {
        const Recipe& r = RECIPES[i]; int done = 0;
        for (int k = 0; k < times; k++) { bool ok = true; for (int j = 0; j < 4; j++) if (r.inN[j] && inv[r.in[j]] < r.inN[j]) ok = false; if (!ok) break; for (int j = 0; j < 4; j++) if (r.inN[j]) inv[r.in[j]] -= r.inN[j]; inv[r.out] += r.outN; stCrafted[r.out] += r.outN; done++; }
        if (done) { A->ui(S_CRAFT, 0.6f); if (BI[r.out].placeable) selType = r.out; if (r.out == I_CLUB || r.out == I_SPEAR) toast(0xffe0e0ff, "You heft the %s. It is used automatically.", BI[r.out].name); } else A->ui(S_DENY, 0.4f);
    }

    // ------------------------------------------------------------------------------------------ creatures
    float groundAt(float fx, float fz, float fromY) {
        int x = ifloor(fx), z = ifloor(fz); int y0 = ifloor(fromY + 1.6f);
        for (int y = tmin(y0, CH - 1); y >= 0; y--) { int b = w.get(x, y, z); if (isSolid(b)) return y + 1.0f; if (isLiquid(b) && !isLiquid(w.get(x, y + 1, z))) return y + 0.86f; }
        return 0;
    }
    bool walkTo(Creature& c, vec3 g, float speed, float dt) {
        vec3 d = V(g.x - c.p.x, 0, g.z - c.p.z); float l = len(d);
        if (l < 0.25f) return true;
        float ty = atan2f(d.x, -d.z); c.yaw += wrapAngle(ty - c.yaw) * tmin(1.0f, dt * 6);
        float step = tmin(l, speed * (1 + 0.25f * c.level) * dt); c.p.x += d.x / l * step; c.p.z += d.z / l * step; c.walk += step * 3.2f;
        return false;
    }
    int nearestBladder(vec3 p, float maxD, int needRaw = 0) {
        int best = -1; float bd = maxD; for (size_t i = 0; i < bladders.size(); i++) { Bladder& b = bladders[i]; if (needRaw) { int raw = 0; for (int t = 0; t < I_COUNT; t++) if (isRaw(t)) raw += b.c[t]; if (raw < needRaw) continue; }
            float d = len(V(b.x + 0.5f - p.x, 0, b.z + 0.5f - p.z)); if (d < bd) { bd = d; best = (int)i; } } return best;
    }
    void updateCreature(Creature& c, float dt) {
        c.timer -= dt; c.chew = tmax(0.0f, c.chew - dt); c.hurtT -= dt; c.atkT -= dt; float lv = 1 + 0.5f * c.level;
        c.hp = tmin(maxHp(c), c.hp + dt * 0.8f);
        switch (c.type) {
        case C_GNAWER: {
            if (c.state == 0 && c.timer <= 0) {
                int best = -1000, bx = 0, bz = 0; float bdist = 1e9f; const int RQ = 4 + 2 * c.level;
                for (int dz = -RQ; dz <= RQ; dz++) for (int dx = -RQ; dx <= RQ; dx++) {
                    int x = ifloor(c.home.x) + dx, z = ifloor(c.home.z) + dz; int top = -1, tb = AIR;
                    for (int y = CH - 1; y >= 2; y--) { int b = w.get(x, y, z); if (b != AIR && !isLiquid(b)) { top = y; tb = b; break; } if (isLiquid(b)) break; }
                    if (top < 2 || !BI[tb].natural) continue; float dd = (float)(dx * dx + dz * dz);
                    if (top > best || (top == best && dd < bdist)) { best = top; bx = x; bz = z; bdist = dd; }
                }
                if (best > 0) { c.state = 1; c.tx = bx; c.ty = best; c.tz = bz; } else { c.timer = 3; c.goal = c.home + V(rnd(-3, 3), 0, rnd(-3, 3)); c.hasGoal = true; }
            }
            if (c.state == 0 && c.hasGoal) { if (walkTo(c, c.goal, 1.2f, dt)) c.hasGoal = false; }
            if (c.state == 1) {
                int b = w.get(c.tx, c.ty, c.tz); if (b == AIR || isLiquid(b) || !BI[b].natural) { c.state = 0; break; }
                if (walkTo(c, V(c.tx + 0.5f, 0, c.tz + 0.5f), 2.4f, dt)) { c.state = 2; c.timer = (BI[b].hardness * 2.0f + 0.4f) / lv; }
            } else if (c.state == 2) {
                int b = w.get(c.tx, c.ty, c.tz); if (b == AIR || isLiquid(b)) { c.state = 0; break; }
                c.chew = 0.3f; if (fmodf(c.timer, 0.45f) < dt) { sfx(S_CHEW, c.p, 0.35f, 0.7f + rnd() * 0.3f); burst(V(c.tx + 0.5f, c.ty + 1.0f, c.tz + 0.5f), BLOOD, 3, 1.4f); }
                if (c.timer <= 0) { breakBlock(c.tx, c.ty, c.tz, false); c.state = 0; c.timer = 0.2f; }
            }
        } break;
        case C_HAULER: {
            int cn = 0; for (int i = 0; i < I_COUNT; i++) cn += c.carry[i]; float rad = 14.0f + 6 * c.level;
            if (c.state == 0) {
                if (c.timer > 0) { if (c.hasGoal && walkTo(c, c.goal, 1.0f, dt)) c.hasGoal = false; break; }
                int best = -1; float bd = rad; for (size_t i = 0; i < items.size(); i++) { Item& it = items[i]; if (!it.alive || it.age < 0.6f || (it.claimed >= 0 && time - it.claimT < 10)) continue; float dh = len(V(it.p.x - c.home.x, 0, it.p.z - c.home.z)); if (dh > rad) continue; float d = len(it.p - c.p); if (d < bd) { bd = d; best = (int)i; } }
                if (best >= 0 && cn < 32 * (1 + c.level)) { c.itemTarget = best; items[best].claimed = c.id; items[best].claimT = time; c.state = 1; }
                else if (cn > 0) c.state = 2;
                else { c.timer = 1.5f; c.goal = c.home + V(rnd(-3, 3), 0, rnd(-3, 3)); c.hasGoal = true; }
            } else if (c.state == 1) {
                if (c.itemTarget < 0 || c.itemTarget >= (int)items.size() || !items[c.itemTarget].alive || items[c.itemTarget].claimed != c.id) { c.state = 0; c.itemTarget = -1; break; }
                Item& it = items[c.itemTarget];
                walkTo(c, it.p, 3.2f, dt);
                if (len(V(it.p.x - c.p.x, 0, it.p.z - c.p.z)) < 0.7f && fabsf(it.p.y - c.p.y) < 2.5f) { c.carry[it.type] += it.n; it.alive = false; c.state = 0; c.itemTarget = -1; sfx(S_POP, c.p, 0.25f, 0.8f); }
            } else if (c.state == 2) {
                int bi = nearestBladder(c.home, 26 + 6.0f * c.level); if (bi < 0) { c.state = 0; c.timer = 4; if (fmodf(time, 25) < dt) toast(0xffa0d0ff, "A Hauler is carrying meat with no Bladder to put it in."); break; }
                Bladder& b = bladders[bi];
                if (walkTo(c, V(b.x + 0.5f, 0, b.z + 0.5f), 3.0f, dt) || len(V(b.x + 0.5f - c.p.x, 0, b.z + 0.5f - c.p.z)) < 1.3f) {
                    for (int i = 0; i < I_COUNT; i++) { b.c[i] += c.carry[i]; c.carry[i] = 0; } c.state = 0; sfx(S_SQUELCH, c.p, 0.4f, 1.2f);
                }
            }
        } break;
        case C_BROODER: {
            if (!c.hasGoal || walkTo(c, c.goal, 0.7f, dt)) { c.goal = c.home + V(rnd(-3, 3), 0, rnd(-3, 3)); c.hasGoal = true; }
            if (c.timer <= 0) {
                c.timer = (13 + rnd() * 4) / lv; float r = rnd(); int t = r < 0.5f ? BLOOD : (r < 0.8f ? FAT : (r < 0.93f ? MARROW : LIVER));
                vec3 back = c.p + V(-sinf(c.yaw) * 0.7f, 0.5f, cosf(c.yaw) * 0.7f); dropItem(back, t, 1, 2); c.chew = 0.6f; sfx(S_GURGLE, c.p, 0.5f, 1.3f); burst(back, BLOOD, 10, 1.5f); addSplat(V(back.x, c.p.y + 0.02f, back.z), 0.5f);
            }
        } break;
        case C_DIGESTER: {
            if (c.state == 0) {
                if (c.timer > 0) { if (c.hasGoal && walkTo(c, c.goal, 0.8f, dt)) c.hasGoal = false; break; }
                int bi = nearestBladder(c.home, 18, 6); if (bi >= 0) { c.bladder = bi; c.state = 1; }
                else { c.timer = 3; c.goal = c.home + V(rnd(-2, 2), 0, rnd(-2, 2)); c.hasGoal = true; }
            } else if (c.state == 1) {
                if (c.bladder < 0 || c.bladder >= (int)bladders.size()) { c.state = 0; break; }
                Bladder& b = bladders[c.bladder];
                if (walkTo(c, V(b.x + 0.5f, 0, b.z + 0.5f), 1.8f, dt) || len(V(b.x + 0.5f - c.p.x, 0, b.z + 0.5f - c.p.z)) < 1.3f) {
                    int need = 6; for (int t = 0; t < I_COUNT && need; t++) if (isRaw(t)) { int k = tmin(need, b.c[t]); b.c[t] -= k; need -= k; }
                    if (need == 0) { c.state = 2; c.timer = 7 / lv; sfx(S_SQUELCH, c.p, 0.5f, 0.7f); } else c.state = 0;
                }
            } else if (c.state == 2) {
                c.chew = 0.2f; if (fmodf(c.timer, 1.6f) < dt) sfx(S_GURGLE, c.p, 0.45f, 0.8f + rnd() * 0.3f);
                if (c.timer <= 0) { int out = 1 + (c.level >= 2 ? 1 : 0); if (c.bladder >= 0 && c.bladder < (int)bladders.size()) bladders[c.bladder].c[I_ICHOR] += out; else dropItem(c.p + V(0, 1, 0), I_ICHOR, out); burst(c.p + V(0, 1, 0), I_ICHOR, 12, 2); sfx(S_POP, c.p, 0.6f, 0.6f); c.state = 0; }
            }
        } break;
        case C_GUARDIAN: {
            float rad = 14 + 4.0f * c.level; int best = -1; float bd = 1e9f;
            for (size_t i = 0; i < mobs.size(); i++) { Mob& m = mobs[i]; if (!m.alive || m.type == M_MEATLING) continue; if (len(V(m.p.x - c.home.x, 0, m.p.z - c.home.z)) > rad) continue; float d = len(m.p - c.p); if (d < bd) { bd = d; best = (int)i; } }
            if (best >= 0) { Mob& m = mobs[best]; walkTo(c, m.p, 3.6f, dt);
                if (bd < MI[m.type].rad + 1.1f && c.atkT <= 0) { c.atkT = 0.8f; c.chew = 0.4f; sfx(S_BITE, c.p, 0.6f, 0.8f); hitMob(m, 10 * lv, c.p); } }
            else if (!c.hasGoal || walkTo(c, c.goal, 1.0f, dt)) { c.goal = c.home + V(rnd(-4, 4), 0, rnd(-4, 4)); c.hasGoal = true; }
        } break;
        case C_GLOWWORM: {
            vec3 fw = V(sinf(yaw), 0, -cosf(yaw)); vec3 g = pos - fw * 2.2f + V(cosf(yaw), 0, sinf(yaw)) * 1.2f;
            if (len(c.p - pos) > 28) { c.p = g; c.p.y = groundAt(g.x, g.z, pos.y + 2); }
            if (len(V(g.x - c.p.x, 0, g.z - c.p.z)) > 1.0f) walkTo(c, g, 5.5f, dt); else c.walk += dt;
            for (auto& it : items) if (it.alive && it.age > 0.6f && len(it.p - c.p) < 5 + 2.0f * c.level) { vec3 to = (pos + V(0, 0.9f, 0)) - it.p; it.v = it.v * 0.9f + norm(to) * 0.9f; }
            if (fmodf(time + c.id, 0.2f) < dt) addPart(c.p + V(rnd(-0.3f, 0.3f), 0.5f + rnd() * 0.3f, rnd(-0.3f, 0.3f)), V(0, 0.5f, 0), 1.0f, 0.03f, PUS, P_GLOW);
        } break;
        }
        float gy = groundAt(c.p.x, c.p.z, c.p.y);
        c.p.y = c.p.y < gy ? approach(c.p.y, gy, dt * 6) : approach(c.p.y, gy, dt * 9);
        if (c.type != C_GLOWWORM && c.type != C_GUARDIAN && len(V(c.p.x - c.home.x, 0, c.p.z - c.home.z)) > 30) c.p = c.home;
        if (c.type == C_GUARDIAN && len(V(c.p.x - c.home.x, 0, c.p.z - c.home.z)) > 40) c.p = c.home;
    }

    // ------------------------------------------------------------------------------------------ mobs
    bool solidAt(float x, float y, float z) { return isSolid(w.get(ifloor(x), ifloor(y), ifloor(z))); }
    void mobPhys(Mob& m, float dt, bool walker) {
        int lb = w.get(ifloor(m.p.x), ifloor(m.p.y + 0.2f), ifloor(m.p.z)); m.inLiquid = isLiquid(lb);
        if (m.inLiquid) { m.v.y += (m.type == M_LEECH ? 0 : 4.0f) * dt; m.v = m.v * expf(-2.0f * dt); } else m.v.y -= 20 * dt;
        float h = MI[m.type].height;
        float nx = m.p.x + m.v.x * dt;
        if (solidAt(nx, m.p.y + 0.2f, m.p.z) || (h > 1 && solidAt(nx, m.p.y + 1.1f, m.p.z))) {
            if (walker && m.onGround && !solidAt(nx, m.p.y + 1.2f, m.p.z) && !solidAt(m.p.x, m.p.y + h + 1.0f, m.p.z)) { m.p.y += 1.02f; m.p.x = nx; } else m.v.x = 0;
        } else m.p.x = nx;
        float nz = m.p.z + m.v.z * dt;
        if (solidAt(m.p.x, m.p.y + 0.2f, nz) || (h > 1 && solidAt(m.p.x, m.p.y + 1.1f, nz))) {
            if (walker && m.onGround && !solidAt(m.p.x, m.p.y + 1.2f, nz) && !solidAt(m.p.x, m.p.y + h + 1.0f, m.p.z)) { m.p.y += 1.02f; m.p.z = nz; } else m.v.z = 0;
        } else m.p.z = nz;
        float ny = m.p.y + m.v.y * dt;
        if (m.v.y <= 0 && solidAt(m.p.x, ny, m.p.z)) { m.p.y = floorf(ny) + 1; if (!m.onGround && m.v.y < -6) sfx(S_SQUELCH, m.p, 0.2f, 1.4f); m.v.y = 0; m.onGround = true; }
        else if (m.v.y > 0 && solidAt(m.p.x, ny + h, m.p.z)) m.v.y = 0;
        else { m.p.y = ny; m.onGround = solidAt(m.p.x, m.p.y - 0.05f, m.p.z); }
        if (solidAt(m.p.x, m.p.y + 0.1f, m.p.z)) m.p.y = floorf(m.p.y + 0.1f) + 1;
    }
    // what a hostile wants to bite: you, or the nearest of your creatures
    bool mobTarget(Mob& m, vec3& tp, float range) {
        float best = dead ? 1e9f : len(pos - m.p); tp = pos; m.targetCr = -1; if (best > range) best = 1e9f;
        for (size_t i = 0; i < cr.size(); i++) { float d = len(cr[i].p - m.p); if (d < tmin(best, range * 0.7f)) { best = d; tp = cr[i].p; m.targetCr = cr[i].id; } }
        return best < 1e8f;
    }
    void bite(Mob& m, vec3 tp) {
        const MobInfo& mi = MI[m.type]; if (m.atkT > 0) return; m.atkT = mi.cd; m.fed += 1;
        sfx(S_BITE, m.p, 0.7f, m.type == M_MAW ? 0.6f : 1.1f);
        if (m.targetCr < 0) hurt(mi.dmg * (1 + fever * 0.3f), m.p, MOB_DEATH[m.type]), (rnd() < (m.type == M_GRUB ? 0.4f : m.type == M_TICK ? 0.15f : 0.0f) ? infect() : (void)0);
        else for (size_t i = 0; i < cr.size(); i++) if (cr[i].id == m.targetCr) { Creature& c = cr[i]; c.hp -= mi.dmg; c.hurtT = 0.3f; gore(c.p + V(0, 0.7f, 0), 8, 2);
            if (c.hp <= 0) { dropItem(c.p + V(0, 0.8f, 0), HEART, 1); dropItem(c.p + V(0, 0.8f, 0), c.body, 1); gore(c.p, 40, 4); spawnFlies(c.p, 16); toast(0xffff8080, "Your %s was eaten by a %s!", CNAME[c.type], mi.name); cr.erase(cr.begin() + i); }
            break; }
    }
    void updateMob(Mob& m, float dt) {
        const MobInfo& mi = MI[m.type]; m.atkT -= dt; m.hurtT -= dt; m.anim += dt; m.thinkT -= dt; m.hopT -= dt;
        vec3 tp; bool has = false;
        switch (m.type) {
        case M_TICK: {
            has = mobTarget(m, tp, 22 + fever * 14);
            if (m.onGround && m.hopT <= 0) {
                vec3 dir = has ? norm(V(tp.x - m.p.x, 0, tp.z - m.p.z)) : norm(V(rnd(-1, 1), 0, rnd(-1, 1)));
                float sp = has ? mi.speed * (1 + fever * 0.4f) : 1.5f; m.v = dir * sp; m.v.y = has ? 5.0f : 3.0f; m.onGround = false; m.hopT = has ? rnd(0.35f, 0.7f) : rnd(1.0f, 2.5f);
                m.yaw = atan2f(dir.x, -dir.z); if (rnd() < 0.3f) sfx(S_CHITTER, m.p, 0.35f, 0.9f + rnd() * 0.4f);
            }
            if (m.onGround) { m.v.x *= expf(-10 * dt); m.v.z *= expf(-10 * dt); }
            mobPhys(m, dt, false);
            if (has && len(tp + V(0, 0.8f, 0) - m.p) < 1.4f) bite(m, tp);
        } break;
        case M_LEECH: {
            if (m.inLiquid) {
                bool pIn = (inLiquid || headIn) && !dead; tp = pos + V(0, 0.8f, 0); float d = len(tp - m.p); m.targetCr = -1;
                if (pIn && d < 16) { vec3 dir = norm(tp - m.p); m.v = m.v + dir * (12 * dt); if (len(m.v) > mi.speed) m.v = norm(m.v) * mi.speed; m.yaw = atan2f(dir.x, -dir.z); if (d < 1.2f) bite(m, tp); }
                else { if (m.thinkT <= 0) { m.thinkT = rnd(1, 3); m.goal = V(rnd(-1, 1), rnd(-0.3f, 0.3f), rnd(-1, 1)); } m.v = m.v * expf(-dt) + m.goal * (2 * dt); m.yaw = atan2f(m.v.x, -m.v.z); }
            } else { m.hp -= dt * 2; if (m.onGround && m.hopT <= 0) { m.v = V(rnd(-1, 1), 3, rnd(-1, 1)); m.hopT = rnd(0.5f, 1.2f); } if (m.hp <= 0) killMob(m); }
            mobPhys(m, dt, false);
        } break;
        case M_MAW: {
            has = mobTarget(m, tp, 26 + fever * 10);
            if (has && !m.roared) { m.roared = true; sfx(S_ROAR, m.p, 1.0f, 0.8f + rnd() * 0.3f); }
            if (!has) m.roared = false;
            vec3 goal = has ? tp : m.goal; if (!has && m.thinkT <= 0) { m.thinkT = rnd(3, 6); m.goal = m.p + V(rnd(-8, 8), 0, rnd(-8, 8)); }
            vec3 dir = V(goal.x - m.p.x, 0, goal.z - m.p.z); float l = len(dir); float sp = has ? mi.speed * (1 + fever * 0.3f) : 1.0f;
            if (l > 0.8f) { dir = dir * (1 / l); m.v.x = dir.x * sp; m.v.z = dir.z * sp; m.yaw += wrapAngle(atan2f(dir.x, -dir.z) - m.yaw) * tmin(1.0f, dt * 4); } else { m.v.x = m.v.z = 0; }
            mobPhys(m, dt, true);
            if (has && len(V(tp.x - m.p.x, 0, tp.z - m.p.z)) < 1.8f && fabsf(tp.y - m.p.y) < 2.2f) bite(m, tp);
            if (fmodf(m.anim, 0.55f) < dt && fabsf(m.v.x) + fabsf(m.v.z) > 0.5f) sfx(S_STEP, m.p, 0.6f, 0.5f);
        } break;
        case M_DRAGGER: {   // half a body, hauling itself along on its arms in lurches
            has = mobTarget(m, tp, 24 + fever * 10); if (has && !m.roared) { m.roared = true; sfx(S_MOAN, m.p, 0.9f, 0.85f + rnd() * 0.3f); } if (!has) m.roared = false;
            if (rnd() < dt * 0.15f) sfx(S_MOAN, m.p, 0.6f, 0.75f + rnd() * 0.4f);
            if (!has && m.thinkT <= 0) { m.thinkT = rnd(3, 7); m.goal = m.p + V(rnd(-7, 7), 0, rnd(-7, 7)); }
            vec3 goal = has ? tp : m.goal, dir = V(goal.x - m.p.x, 0, goal.z - m.p.z); float l = len(dir), lurch = powf(fabsf(sinf(m.anim * 2.6f)), 2.0f) * 1.7f, sp = (has ? mi.speed * (1 + fever * 0.4f) : 0.8f) * lurch;
            if (l > 0.7f) { dir = dir * (1 / l); m.v.x = dir.x * sp; m.v.z = dir.z * sp; m.yaw += wrapAngle(atan2f(dir.x, -dir.z) - m.yaw) * tmin(1.0f, dt * 3); } else m.v.x = m.v.z = 0;
            mobPhys(m, dt, true);
            m.hopT -= dt * lurch; if (m.onGround && m.hopT < 0 && l > 0.7f) { m.hopT = 0.45f; addSplat(V(m.p.x - sinf(m.yaw) * 0.7f, m.p.y, m.p.z + cosf(m.yaw) * 0.7f), rnd(0.22f, 0.40f)); if (rnd() < 0.5f) sfx(S_SLURP, m.p, 0.35f, 0.7f); }
            if (has && len(V(tp.x - m.p.x, 0, tp.z - m.p.z)) < 1.4f && fabsf(tp.y - m.p.y) < 1.8f) bite(m, tp);
        } break;
        case M_GRUB: {   // humps along, then jumps for your face
            has = mobTarget(m, tp, 20); vec3 dir = has ? norm(V(tp.x - m.p.x, 0, tp.z - m.p.z)) : V(sinf(m.yaw), 0, -cosf(m.yaw)); float l = has ? len(V(tp.x - m.p.x, 0, tp.z - m.p.z)) : 9;
            if (!has && m.thinkT <= 0) { m.thinkT = rnd(1, 3); m.yaw += rnd(-1.5f, 1.5f); }
            if (m.onGround) { float hump = 0.3f + 1.2f * tmax(0.0f, sinf(m.anim * 9)), sp = has ? mi.speed : 1.0f; m.v.x = dir.x * sp * hump; m.v.z = dir.z * sp * hump; if (has) m.yaw += wrapAngle(atan2f(dir.x, -dir.z) - m.yaw) * tmin(1.0f, dt * 8);
                if (has && l < 3.5f && m.hopT <= 0) { m.v = dir * 6; m.v.y = 6.0f; m.onGround = false; m.hopT = rnd(1.0f, 2.0f); sfx(S_CHITTER, m.p, 0.5f, 1.5f); } }
            mobPhys(m, dt, true); if (has && len(tp + V(0, 0.9f, 0) - m.p) < 1.4f) bite(m, tp); if (rnd() < dt * 0.25f) sfx(S_MOAN, m.p, 0.3f, 2.2f + rnd() * 0.5f);
        } break;
        case M_HUSK: updateHusk(m, dt); break;
        case M_HEAP: updateHeap(m, dt); break;
        case M_MOTHER: {   // she never moves from the nest. She doesn't need to.
            has = !dead && len(pos - m.p) < 24; tp = pos; m.targetCr = -1; m.v.x = m.v.z = 0; mobPhys(m, dt, false); if (!has) { m.roared = false; break; }
            if (!m.roared) { m.roared = true; sfx(S_SHRIEK, m.p, 1.5f, 0.7f); shake = 1.0f; toast(0xff6060ff, "SHE HAS NOTICED YOU."); }
            vec3 d = V(tp.x - m.p.x, 0, tp.z - m.p.z); float l = len(d); m.yaw += wrapAngle(atan2f(d.x, -d.z) - m.yaw) * tmin(1.0f, dt * 1.6f);
            if (l < 5.6f && tp.y - m.p.y < 5) { if (m.atkT <= 0) sfx(S_SHRIEK, m.p, 0.8f, 1.2f); bite(m, tp); }
            else if (m.hopT <= 0) { m.hopT = m.hp < mi.hp * 0.5f ? 1.6f : 2.6f; sfx(S_VOMIT, m.p, 1.0f, 0.7f); vec3 o = m.p + V(sinf(m.yaw) * 1.9f, 3.4f, -cosf(m.yaw) * 1.9f), aim = pos + V(0, 1, 0) - o; float ft = tmax(0.35f, len(aim) / 13);   // a mouthful of herself
                for (int i = 0; i < 40; i++) { vec3 v = aim * (1 / ft) + V(0, 8 * ft, 0) + V(rnd(-1.5f, 1.5f), rnd(-1.2f, 1.2f), rnd(-1.5f, 1.5f)); addPart(o, v, 4, rnd(0.06f, 0.15f), i % 6 ? T_VOMIT : MAGGOT, i % 3 ? P_VOMIT : P_SPIT); } }
            if (m.thinkT <= 0) { m.thinkT = m.hp < mi.hp * 0.5f ? 5.0f : 8.0f; float s = -1.6f; vec3 b = m.p + V(sinf(m.yaw) * s * 2, 0.6f, -cosf(m.yaw) * s * 2); hatch(b); return; }   // hatch() may move the mob list: touch nothing after it
        } break;
        case M_MEATLING: {
            float dp = dead ? 99 : len(pos - m.p);
            if (dp < 7 || m.hurtT > -2) { vec3 dir = norm(V(m.p.x - pos.x, 0, m.p.z - pos.z)); m.v.x = dir.x * mi.speed * 3.2f; m.v.z = dir.z * mi.speed * 3.2f; m.yaw = atan2f(dir.x, -dir.z); if (m.onGround && m.hopT <= 0) { m.v.y = 4; m.hopT = 0.4f; } }
            else { if (m.thinkT <= 0) { m.thinkT = rnd(2, 5); float a = rnd(0, 6.28f); m.goal = V(sinf(a), 0, -cosf(a)) * (rnd() < 0.3f ? 0.0f : mi.speed); } m.v.x = m.goal.x; m.v.z = m.goal.z; if (len(m.goal) > 0.1f) m.yaw = atan2f(m.goal.x, -m.goal.z); }
            mobPhys(m, dt, true);
        } break;
        }
        if (m.alive && m.onGround && w.get(ifloor(m.p.x), ifloor(m.p.y - 0.2f), ifloor(m.p.z)) == GOB) { sfx(S_BITE, m.p, 0.9f, 0.6f); sfx(S_BURP, m.p, 0.6f); m.hp = 0; killMob(m); }   // Gobs aren't picky
        if (m.p.y < -5) m.alive = false;
    }
    void spawnMobs(float dt) {
        spawnT -= dt; if (spawnT > 0 || dead) return; spawnT = 0.7f;
        int hostile = 0, meat = 0, leech = 0; for (auto& m : mobs) if (m.alive) { if (m.type == M_MEATLING) meat++; else hostile++; if (m.type == M_LEECH) leech++; }
        float a = rnd(0, 6.28f), dist = rnd(16, 38); int x = ifloor(pos.x + sinf(a) * dist), z = ifloor(pos.z + cosf(a) * dist);
        if (!w.find(x >> 4, z >> 4)) return;
        int ty = w.topSolid(x, z, true); if (ty < 1) return; int tb = w.get(x, ty, z); int bm = biomeAt(x, z);
        Mob m = {}; m.alive = true; m.targetCr = -1; m.yaw = rnd(0, 6.28f); m.thinkT = 0;
        int cap = 8 + (int)(fever * 16) + (rainAmt > 0.5f ? 4 : 0);
        if (isLiquid(tb)) { if (leech >= 5 || hostile >= cap) return; m.type = M_LEECH; m.p = V(x + 0.5f, ty - 0.6f, z + 0.5f); }
        else if (rnd() < 0.5f) {   // the surface
            m.p = V(x + 0.5f, ty + 1.0f, z + 0.5f);
            if (fever > 0.3f || (rainAmt > 0.5f && rnd() < 0.4f) || (bm == B_TUMOR && rnd() < 0.25f)) { if (hostile >= cap) return; m.type = (fever > 0.6f || bm == B_TUMOR) && rnd() < 0.3f ? M_MAW : (rnd() < 0.35f ? M_DRAGGER : M_TICK); }
            else if (rnd() < 0.14f && time > 90) { int dr = 0; for (auto& o : mobs) if (o.type == M_DRAGGER) dr++; if (dr >= 2 || hostile >= cap) return; m.type = M_DRAGGER; }
            else { if (meat >= 6 || bm == B_TUMOR) return; m.type = M_MEATLING; }
        } else {   // the dark underneath
            if (hostile >= cap) return;
            int y0 = ifloor(pos.y) - 14, y1 = ifloor(pos.y) + 6; bool found = false;
            for (int k = 0; k < 8 && !found; k++) { int y = y0 + rndi(y1 - y0); if (y < 2 || y >= ty) continue; if (w.get(x, y, z) == AIR && w.get(x, y + 1, z) == AIR && isSolid(w.get(x, y - 1, z)) && lightAt(V(x + 0.5f, (float)y, z + 0.5f)) < 12) { m.p = V(x + 0.5f, (float)y, z + 0.5f); found = true; } }
            if (!found) return; if (deepIn && rnd() < 0.45f) m.type = M_GRUB; else m.type =(bm == B_TUMOR || fever > 0.5f) && rnd() < 0.2f ? M_MAW : (rnd() < 0.25f ? M_DRAGGER : M_TICK);
        }
        m.hp = MI[m.type].hp * (1 + fever * 0.5f); mobs.push_back(m);
    }

    // ------------------------------------------------------------------------------------------ atmosphere: drips, flies, rain, spores
    void spawnFlies(vec3 c, int n) { for (int i = 0; i < n; i++) addPart(c + V(rnd(-0.6f, 0.6f), rnd(0, 0.8f), rnd(-0.6f, 0.6f)), V(0, 0, 0), rnd(25, 45), 0.018f, T_FLY, P_FLY), parts.back().home = c + V(0, 0.6f, 0); }
    void atmosphere(float dt) {
        vec3 e = eye();
        // somewhere, something wet
        ambT -= dt; if (ambT < 0) { ambT = rnd(3, 9); static const int amb[] = { S_GURGLE, S_SLURP, S_SQUELCH, S_GURGLE, S_BURP, S_MOAN }; float a = rnd(0, 6.28f), r = rnd(8, 16); sfx(amb[rndi(6)], e + V(sinf(a) * r, rnd(-3, 3), cosf(a) * r), 0.55f, 0.55f + rnd() * 0.4f); }
        // blood drips from every overhang near you
        dripT -= dt;
        while (dripT < 0) { dripT += 0.12f;
            int x = ifloor(e.x + rnd(-10, 10)), z = ifloor(e.z + rnd(-10, 10));
            for (int y = ifloor(e.y) + 8; y > ifloor(e.y) - 6; y--) { int b = w.get(x, y, z); if (b == AIR && BI[w.get(x, y + 1, z)].natural && isSolid(w.get(x, y + 1, z))) { addPart(V(x + rnd(0.2f, 0.8f), y + 0.97f, z + rnd(0.2f, 0.8f)), V(0, 0, 0), 6, 0.035f, w.get(x, y + 1, z) == PUS ? PUS : BLOOD, P_DRIP); parts.back().t = -rnd(0.3f, 1.4f); break; } if (b != AIR) break; }
        }
        // flies find the rotten things
        flyT -= dt; int nf = 0; for (auto& p : parts) if (p.kind == P_FLY) nf++;
        if (flyT < 0 && nf < 260) { flyT = 2.5f;
            int x = ifloor(e.x + rnd(-22, 22)), z = ifloor(e.z + rnd(-22, 22)); int y = w.topSolid(x, z, false); int b = y > 0 ? w.get(x, y, z) : AIR;
            if (b == PUS || b == EYE || b == MAGGOT || b == GOB || b == LIVER || b == CYST || b == TUMOR || b == INTESTINE || b == GUTWALL) spawnFlies(V(x + 0.5f, y + 1.0f, z + 0.5f), 10 + rndi(10));
            else if (!splats.empty() && rnd() < 0.5f) { Splat& s = splats[rndi((int)splats.size())]; if (len(s.p - e) < 30) spawnFlies(s.p, 8); } }
        buzzT -= dt; if (buzzT < 0) { buzzT = rnd(0.8f, 2.0f); for (auto& p : parts) if (p.kind == P_FLY && len(p.p - e) < 4) { sfx(S_BUZZ, p.p, 0.35f, 0.9f + rnd() * 0.3f); break; } }
        // blood rain
        if (rainAmt > 0.02f) { int n = (int)(rainAmt * 14); for (int i = 0; i < n; i++) { vec3 p = e + V(rnd(-14, 14), rnd(8, 14), rnd(-14, 14)); if (w.topSolid(ifloor(p.x), ifloor(p.z), true) > p.y) continue; addPart(p, V(1.5f, -26, 0.5f), 2, 0.012f, T_RAIN, P_RAIN); } }
        // spores and miasma
        if (biome == B_TUMOR || biome == B_GUT || deepIn) for (int i = 0; i < 2; i++) addPart(e + V(rnd(-12, 12), rnd(-3, 6), rnd(-12, 12)), V(rnd(-0.3f, 0.3f), rnd(0.05f, 0.3f), rnd(-0.3f, 0.3f)), rnd(3, 6), rnd(0.015f, 0.035f), T_SPORE, P_SPORE);
    }
    std::vector<vec3> drips;   // blood shed by gibs in flight, added after the loop so the list isn't grown while walking it
    void updateParticles(float dt) {
        drips.clear();
        for (auto& p : parts) {
            p.life -= dt; p.t += dt;
            switch (p.kind) {
            case P_FLY: { vec3 to = p.home - p.p; p.v = p.v * expf(-1.8f * dt) + to * (4 * dt) + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (40 * dt); p.p = p.p + p.v * dt; } break;
            case P_SPORE: case P_GLOW: p.p = p.p + p.v * dt; p.v.x += sinf(p.t * 2 + p.p.z) * dt * 0.3f; break;
            case P_GIB: {
                if (p.home.y > 0) break;   // at rest (home.x is the tumble angle, home.y marks it settled)
                p.v.y -= 16 * dt; vec3 np = p.p + p.v * dt; p.home.x += len(p.v) * dt * 2.5f; if (len(p.v) > 2.5f && rnd() < dt * 22) drips.push_back(p.p);
                auto hit = [&](float x, float y, float z) { return isSolid(w.get(ifloor(x), ifloor(y), ifloor(z))); };
                if (hit(np.x, p.p.y, p.p.z)) { p.v.x *= -0.3f; np.x = p.p.x; } if (hit(np.x, p.p.y, np.z)) { p.v.z *= -0.3f; np.z = p.p.z; }
                if (hit(np.x, np.y - p.size * 0.6f, np.z)) {
                    if (p.v.y < 0) { np.y = floorf(np.y - p.size * 0.6f) + 1 + p.size * 0.6f; if (p.v.y < -2.0f) { if (len(np - eye()) < 30) addSplat(np - V(0, p.size * 0.6f, 0), rnd(0.15f, 0.4f)); sfx(S_SQUELCH, np, 0.3f, 0.9f + rnd() * 0.5f); p.v = V(p.v.x * 0.5f, p.v.y * -0.3f, p.v.z * 0.5f); } else { p.v = V(0, 0, 0); p.home.x += 0.6f; p.home.y = 1; } }
                    else { p.v.y = 0; np.y = p.p.y; } }
                p.p = np; } break;
            case P_DRIP: if (p.t < 0) break; // hanging, swelling
                // fall through
            default: {
                if (p.kind == P_SPIT && !dead && len(p.p - pos - V(0, 1.0f, 0)) < 0.9f) { spitHits++; p.life = 0; break; }
                p.v.y -= (p.kind == P_RAIN ? 0 : 16) * dt; vec3 np = p.p + p.v * dt; int b = w.get(ifloor(np.x), ifloor(np.y), ifloor(np.z));
                if (isSolid(b) || (isLiquid(b) && p.kind != P_CHIP)) {
                    bool land = p.v.y < 0 && !isSolid(w.get(ifloor(p.p.x), ifloor(p.p.y), ifloor(p.p.z)));
                    if (p.kind == P_SPIT) p.kind = P_VOMIT;
                    bool wet = p.kind == P_BLOOD || p.kind == P_DRIP || p.kind == P_RAIN || p.kind == P_VOMIT; float odds = p.kind == P_RAIN ? 0.08f : p.kind == P_VOMIT ? 0.30f : p.kind == P_DRIP ? 1.0f : 0.45f;
                    if (wet && !isLiquid(b)) { if (rnd() < odds && len(np - eye()) < 40) addSplat(land ? V(np.x, floorf(np.y) + 1.0f, np.z) : p.p, p.kind == P_DRIP ? 0.25f : p.kind == P_VOMIT ? rnd(0.2f, 0.45f) : rnd(0.1f, 0.3f), p.kind == P_VOMIT ? T_VOMIT : p.type == PUS ? T_PUSSPLAT : T_SPLAT); if (p.kind == P_DRIP && len(np - eye()) < 8) sfx(S_DRIP, np, 0.25f, 0.8f + rnd() * 0.5f); }
                    if (p.kind == P_CHIP) { p.v = V(p.v.x * 0.3f, 0, p.v.z * 0.3f); np = p.p; } else p.life = 0;
                }
                p.p = np;
            } break;
            }
        }
        if (spitHits) { hurt(tmin(3.0f * spitHits, 12.0f), pos + V(rnd(-1, 1), 0, rnd(-1, 1)), "drowned in the Mother's bile"); sfx(S_SIZZLE, pos, 0.7f); for (int i = 0; i < 4; i++) blot(0.05f, 0.14f, 0xa08a38, rnd(2, 5)); sick += 14; spitHits = 0; }
        for (auto& d : drips) addPart(d, V(rnd(-0.5f, 0.5f), 0, rnd(-0.5f, 0.5f)), 1.5f, rnd(0.02f, 0.045f), BLOOD, P_BLOOD);
        size_t k = 0; for (size_t i = 0; i < parts.size(); i++) if (parts[i].life > 0) parts[k++] = parts[i]; parts.resize(k);
        k = 0; for (size_t i = 0; i < splats.size(); i++) { splats[i].life -= dt; if (splats[i].life > 0) { if (k != i) splats[k] = std::move(splats[i]); k++; } } splats.resize(k);
        for (auto& b : blots) { b.life -= dt; b.vy += dt * 0.004f; b.y += b.vy * dt * 3; } k = 0; for (size_t i = 0; i < blots.size(); i++) if (blots[i].life > 0) blots[k++] = blots[i]; blots.resize(k);
    }

    // ------------------------------------------------------------------------------------------ objectives
    bool objDone(int i) {
        int all = 0; for (int t = 0; t < C_COUNT; t++) all += stBorn[t];
        switch (i) {
        case 0: return stBroken >= 10; case 1: return stEaten >= 1; case 2: return placedBladder; case 3: return stGot[BLOOD] >= 3; case 4: return stGot[MARROW] >= 1;
        case 5: return stCrafted[HEART] >= 1 || all > 0; case 6: return stBorn[C_GNAWER] > 0; case 7: return stBorn[C_HAULER] > 0; case 8: return stKills[M_TICK] > 0;
        case 9: return stBorn[C_DIGESTER] > 0; case 10: return stFed > 0; case 11: return stBorn[C_GUARDIAN] > 0; case 12: return biomesSeen == 15; case 13: return stGot[NERVE] >= 6; case 14: return stGob > 0;
        case 15: return stSwallowed > 0; case 16: return stSqueezed > 0; case 17: return stEyes > 0; case 18: return stKills[M_MOTHER] > 0;
        case 19: return stage() > 0; case 20: return stStrung > 0; case 21: return stChoir > 0; case 22: return stKills[M_HUSK] > 0; case 23: return stDinner > 0; case 24: return stSky > 0; case 25: return stKills[M_HEAP] > 0; case 26: return won;
        }
        return false;
    }
    void objReward(int i) {
        static const int rw[][2] = { {FLESH, 6}, {FAT, 3}, {SKIN, 4}, {MUSCLE, 2}, {MARROW, 1}, {MUSCLE, 2}, {BONE, 4}, {GRISTLE, 2}, {BLOOD, 4}, {I_ICHOR, 2}, {TEETH, 4}, {I_ICHOR, 3}, {NERVE, 2}, {EYE, 2}, {I_ICHOR, 2}, {MARROW, 3}, {FAT, 6}, {NERVE, 4}, {I_ICHOR, 8}, {MARROW, 3}, {LIVER, 4}, {EYE, 4}, {I_ICHOR, 6}, {TEETH, 6}, {EYE, 6}, {HEART, 2}, {0, 0} };
        if (rw[i][0]) { gain(rw[i][0], rw[i][1]); toast(0xffa0ffff, "THE FLESH IS PLEASED. It gives you %d %s.", rw[i][1], BI[rw[i][0]].name); }
    }
    void objectives() {
        while (objIdx < NOBJ && objDone(objIdx)) { objReward(objIdx); objIdx++; objFlash = 2.5f; A->ui(S_OBJ, 0.5f); }
    }

    // ------------------------------------------------------------------------------------------ update
    void update(float dt) {
        time += dt; if (won) wonT += dt; objFlash -= dt; hurtT -= dt; shake = tmax(0.0f, shake - dt);
        // the world's heart: 66 beats a minute, faster in a fever
        float bpm = 66 + fever * 74; float period = 60.0f / bpm; beatT += dt; if (beatT > period) { beatT -= period; A->ui(S_BEAT, 0.5f + fever * 0.3f, 1 + fever * 0.15f); }
        pulse = expf(-beatT * 9.0f) + 0.6f * expf(-fmaxf(0.0f, beatT - 0.24f) * 10.0f) * (beatT > 0.24f ? 1.0f : 0.0f);
        // fever: every seven minutes the world burns for a minute and a half
        feverClock += dt; bool fv = fmodf(feverClock, 420.0f) > 330.0f;
        if (fv && !feverOn) { toast(0xff6060ff, "THE WORLD HAS A FEVER. Its heart races. Things crawl out of it."); A->ui(S_RUMBLE, 0.9f); shake = 1.5f; }
        if (!fv && feverOn) toast(0xffc0c0c0, "The fever breaks.");
        feverOn = fv; fever = approach(fever, fv ? 1.0f : 0.0f, dt * 0.25f);
        if (fever > 0.5f) { seizureT -= dt; if (seizureT < 0) { seizureT = rnd(6, 14); shake = 1.4f; A->ui(S_RUMBLE, 0.7f, 0.8f + rnd() * 0.4f); } }
        // blood rain
        if (rainLeft > 0) { rainLeft -= dt; if (rainLeft <= 0) { rainNext = rnd(150, 360); } } else { rainNext -= dt; if (rainNext <= 0) { rainLeft = rnd(45, 100); toast(0xffc08080, "It starts to rain blood."); } }
        rainAmt = approach(rainAmt, rainLeft > 0 ? 1.0f : 0.0f, dt * 0.15f); A->rainV = rainAmt * (headIn ? 0.2f : 1.0f);
        if (in->pressed[VK_TAB]) { craftOpen = !craftOpen; A->ui(S_UI, 0.3f); }
        if (in->pressed[VK_F1]) helpOpen = !helpOpen;
        if (in->pressed['F'] && !dead) { fly = !fly; toast(0xffe0e0e0, fly ? "Flying (F to land). Space up, Ctrl down." : "Walking."); }
        if (in->pressed[VK_F5]) { save(); toast(0xffc0ffc0, "Saved."); }
        if (in->key[VK_CONTROL] && in->pressed['N']) { newWorld(GetTickCount() | 1); streamChunks(true); unstick(); return; }
        if (dead) { deathT += dt; if (deathT > 4 || (deathT > 1.5f && in->lmbHit)) respawn(); }
        updatePlayer(dt); updateDepths(dt); interact(dt); updateHorror(dt); updateDread(dt);
        // biome
        biome = biomeAt(ifloor(pos.x), ifloor(pos.z)); biomesSeen |= 1 << biome;
        lastBiome = biome; if (place() != lastPlace) { if (lastPlace >= 0) biomeT = 4; lastPlace = place(); }
        biomeT -= dt;
        const float dk = 1 - deep; float tt[B_COUNT][4] = { {0, 0, 0, 0}, {0.35f, 0.55f, 0.08f, 0.13f}, {0.9f, 0.85f, 0.7f, 0.07f}, {0.45f, 0.18f, 0.5f, 0.14f} };
        for (int k = 0; k < 4; k++) tint[k] = lerpf(tint[k], tt[biome][k] * (k == 3 ? dk : 1.0f), 1 - expf(-dt * 1.5f)); if (biome != B_SKIN) for (int k = 0; k < 3; k++) tint[k] = lerpf(tint[k], tt[biome][k], 1 - expf(-dt * 4));
        for (auto& c : cr) updateCreature(c, dt);
        spawnMobs(dt);
        for (size_t i = 0; i < mobs.size(); i++) if (mobs[i].alive) { if (len(mobs[i].p - pos) > 70) mobs[i].alive = false; else updateMob(mobs[i], dt); }
        { size_t k = 0; for (size_t i = 0; i < mobs.size(); i++) if (mobs[i].alive) mobs[k++] = mobs[i]; mobs.resize(k); }
        // items: fall, settle, get sucked into you
        vec3 pc = pos + V(0, 0.9f, 0);
        for (auto& it : items) {
            if (!it.alive) continue; it.age += dt; it.spin += dt * 2;
            vec3 to = pc - it.p; float d = len(to);
            if (d < 2.0f && it.age > 0.4f && !dead) { it.v = it.v * expf(-dt * 6) + to * (dt * 60 / tmax(d, 0.3f)); if (d < 0.6f) { gain(it.type, it.n); it.alive = false; A->ui(S_POP, 0.25f, 0.9f + rnd() * 0.3f); if (!selType && BI[it.type].placeable) selType = it.type; continue; } }
            else it.v.y -= 18 * dt;
            vec3 np = it.p + it.v * dt; int b = w.get(ifloor(np.x), ifloor(np.y - 0.12f), ifloor(np.z));
            if (isSolid(b)) { if (it.v.y < 0) { np.y = floorf(np.y - 0.12f) + 1.12f; it.v.y = 0; it.v.x *= 0.5f; it.v.z *= 0.5f; } }
            else if (isLiquid(b)) { it.v = it.v * expf(-dt * 4); it.v.y += 20 * dt; }
            if (isSolid(w.get(ifloor(np.x), ifloor(np.y), ifloor(np.z)))) { np.x = it.p.x; np.z = it.p.z; it.v.x = it.v.z = 0; if (isSolid(w.get(ifloor(np.x), ifloor(np.y), ifloor(np.z)))) np.y += dt * 4; }
            it.p = np;
        }
        bool anyClaim = false; for (auto& c : cr) if (c.state == 1 && c.type == C_HAULER) anyClaim = true;
        if (!anyClaim) { size_t k = 0; for (size_t i = 0; i < items.size(); i++) if (items[i].alive) items[k++] = items[i]; items.resize(k); }
        atmosphere(dt); updateParticles(dt);
        objectives();
        if (birth <= 0) for (auto& t : toasts) t.t -= dt; while (!toasts.empty() && toasts.front().t <= 0) toasts.erase(toasts.begin());
        saveT -= dt; autoSave += dt; if (autoSave > 120) { autoSave = 0; save(); }
        streamChunks(false);
    }
    int place() { return deepIn ? B_COUNT : biome; }
    const char* placeName() { return deepIn ? "THE DEPTHS" : BIOME_NAME[biome]; }
    int lampLevel() { int l = 0; for (auto& c : cr) if (c.type == C_GLOWWORM && len(c.p - pos) < 12) l = tmax(l, 1 + c.level / 2); return tmin(l, 3); }
    Env env() { Env e; e.time = time; e.pulse = pulse * (1 + fever * 0.5f); e.won = won ? 1.0f : 0.0f; e.fever = fever; e.rain = rainAmt; e.lamp = lampLevel(); e.deep = deep; e.eye = smooth(0, 1, skyOpen); return e; }
    Cam camera(float W, float H) {
        Cam c; c.pos = eye(); c.pos.y += sinf(bob) * 0.04f; float yw = yaw, pt = pitch;
        if (shake > 0) { float s = shake * shake * 0.04f; yw += sinf(time * 53) * s; pt += cosf(time * 47) * s; c.pos.y += sinf(time * 61) * s * 2; }
        if (sick > 45 && !dead) { float q = (sick - 45) / 55; yw += sinf(time * 1.7f) * 0.05f * q; pt += sinf(time * 2.3f) * 0.035f * q; }
        if (vomT > 0) pt -= sinf(clampf((1.4f - vomT) * 3, 0, 1) * PI) * 0.22f;
        if (dead) { c.pos.y = pos.y + 0.3f + 1.3f * expf(-deathT * 3); pt += tmin(deathT, 1.0f) * 0.3f; }
        c.f = dirFrom(yw, pt); c.r = norm(V(cosf(yw), 0, sinf(yw))); if (dead) c.r = norm(c.r + V(0, tmin(deathT, 1.0f) * 0.5f, 0)); c.u = cross(c.r, c.f);
        float fov = 72.0f + swallow * (10 + 9 * sinf(time * 5)) + fever * 4 + sinf(time * 7) * fever * 1.5f + pulse * fever * 2; c.ty = tanf(fov * PI / 360.0f); c.tx = c.ty * W / H; c.zn = 0.05f; c.zf = 400; return c;
    }

    // ------------------------------------------------------------------------------------------ 3D drawing
    bool meaty = false;   // rounded shapes; off for far away things and hard-edged ones
    // a tooth, claw or spike
    void cone(vec3 base, vec3 tip, float r, int type, int L) {
        vec3 d = norm(tip - base), t = fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), x = norm(cross(d, t)), y = cross(x, d); u32 dd = packD(type, 3, L, 0, 0);
        for (int i = 0; i < 6; i++) { float a0 = i * PI / 3, a1 = a0 + PI / 3; vec3 n0 = x * cosf(a0) + y * sinf(a0), n1 = x * cosf(a1) + y * sinf(a1), b0 = base + n0 * r, b1 = base + n1 * r;
            VV v[3] = { { b0.x, b0.y, b0.z, dd, packN(n0) }, { b1.x, b1.y, b1.z, dd, packN(n1) }, { tip.x, tip.y, tip.z, dd, packN(norm(n0 + n1 + d)) } }; dyn.insert(dyn.end(), v, v + 3); }
    }
    // a gum with a curved row of teeth. up: +1 teeth point up, -1 down. hw: half width, ln: tooth length
    void jaw(vec3 p, float yw, float y, float z, float hw, float ln, int n, int up, int L, float k = 1) {
        for (int i = 0; i < 5; i++) { float x = -1 + i * 0.5f; box(dyn, locY(p, yw, x * hw * k, y * k, (z - x * x * hw * 0.35f) * k), V(hw * 0.36f, ln * 0.42f, hw * 0.24f) * k, yw - x * 0.5f, T_RAW, L); }
        for (int i = 0; i < n; i++) { float x = -1 + 2.0f * (i + 0.5f) / n, l = ln * (0.7f + 0.5f * hashf(i, up, n, 77)), zz = z - x * x * hw * 0.35f + hw * 0.10f, lean = (hashf(i, n, up, 78) - 0.5f) * hw * 0.2f;
            cone(locY(p, yw, x * hw * k, (y + up * ln * 0.2f) * k, zz * k), locY(p, yw, (x * hw + lean) * k, (y + up * (ln * 0.2f + l)) * k, (zz + hw * 0.08f) * k), hw / n * 0.95f * k, TEETH, L); }
    }
    int wobNext = 0;  // 1: the next boxes breathe with the terrain (so splats stay glued to it)
    static int shade(int t) { return t == I_CLUB ? BONE : (t == I_SPEAR || t == I_JAW) ? TEETH : t; }
    void obb(std::vector<VV>& out, vec3 c, vec3 ax, vec3 ay, vec3 az, int type, int L, int extra = 0, int G = 0) {
        vec3 a[3] = { ax, ay, az }; type = shade(type);
        if (meaty) {   // a box half melted into a ball: bodies, organs, gibs
            struct P { vec3 p, n; }; static std::vector<P> TT[2]; std::vector<P>& T = TT[detail];   // detail 1: for things big enough to see the facets
            if (T.empty()) { const int N = detail ? 7 : 3; static const int ix[6][2] = { {0,0},{1,0},{1,1},{0,0},{1,1},{0,1} };
                for (int f = 0; f < 6; f++) for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) for (int k = 0; k < 6; k++) {
                    vec3 q; float* qp = &q.x; int m = f / 2; qp[m] = (f & 1) ? -1.0f : 1.0f; qp[(m + 1) % 3] = -1 + 2.0f * (i + ix[k][0]) / N; qp[(m + 2) % 3] = -1 + 2.0f * (j + ix[k][1]) / N;
                    vec3 s = norm(q); P p = { q, s }; T.push_back(p); } }
            const bool ball = type == EYE || type == T_PUPIL || type == T_VOMIT || type == BLOOD || type == EGG || type == BOIL || type == PUS; const float kq = ball ? 0.0f : 0.38f, ks = ball ? 1.05f : 0.72f;
            vec3 na = ax * (1 / tmax(dot(ax, ax), 1e-9f)), nb = ay * (1 / tmax(dot(ay, ay), 1e-9f)), nc = az * (1 / tmax(dot(az, az), 1e-9f)); u32 dd = packD(type, 3, L, wobNext, extra, G);
            for (const P& p : T) { vec3 e = p.p * kq + p.n * ks, q = c + ax * e.x + ay * e.y + az * e.z; VV o = { q.x, q.y, q.z, dd, packN(norm(na * p.n.x + nb * p.n.y + nc * p.n.z)) }; out.push_back(o); }
            return;
        }
        for (int f = 0; f < 6; f++) {
            int k = f / 2; float s = (f & 1) ? -1.0f : 1.0f; vec3 n = a[k] * s, u = a[(k + 1) % 3], v = a[(k + 2) % 3]; vec3 fc = c + n;
            vec3 p[4] = { fc - u - v, fc + u - v, fc + u + v, fc - u + v }; u32 nn = packN(norm(n)), dd = packD(type, 3, L, wobNext, extra, G);
            int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int i = 0; i < 6; i++) { VV q = { p[ix[i]].x, p[ix[i]].y, p[ix[i]].z, dd, nn }; out.push_back(q); }
        }
    }
    void box(std::vector<VV>& out, vec3 c, vec3 h, float yw, int type, int L, int extra = 0) {
        vec3 r = V(cosf(yw), 0, sinf(yw)), f = V(sinf(yw), 0, -cosf(yw)); obb(out, c, r * h.x, V(0, h.y, 0), f * -h.z, type, L, extra);
    }
    void seg(std::vector<VV>& out, vec3 a, vec3 b, float th, int type, int L) {
        vec3 ay = (b - a) * 0.5f; vec3 dn = norm(ay); vec3 t = fabsf(dn.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0); vec3 ax = norm(cross(dn, t)) * th, az = norm(cross(ax, dn)) * th;
        obb(out, (a + b) * 0.5f, ax, ay, az, type, L);
    }
    vec3 locY(vec3 p, float yw, float x, float y, float z) { vec3 r = V(cosf(yw), 0, sinf(yw)), f = V(sinf(yw), 0, -cosf(yw)); return p + r * x + V(0, y, 0) + f * z; }
    float cscale = 1;
    vec3 loc(const Creature& c, float x, float y, float z) { return locY(c.p, c.yaw, x * cscale, y * cscale, z * cscale); }
    void cbox(const Creature& c, float x, float y, float z, vec3 h, int type, int L, int extra = 0) { box(dyn, loc(c, x, y, z), h * cscale, c.yaw, type, L, extra); }
    void eyes(const Creature& c, float y, float z, float sp, float s, int L) {
        for (int k = -1; k <= 1; k += 2) { cbox(c, k * sp, y, z, V(s, s, s), EYE, L, 200); cbox(c, k * sp, y, z + s * 0.8f, V(s * 0.5f, s * 0.5f, s * 0.35f), T_PUPIL, L); }
    }
    void drawCreature(const Creature& c) {
        int L = lightAt(c.p + V(0, 0.5f, 0)); float ph = c.walk, beat = pulse; float hs = 0.18f + beat * 0.05f; cscale = 1 + 0.12f * c.level + (c.hurtT > 0 ? 0.08f : 0);
        switch (c.type) {
        case C_GNAWER: {
            cbox(c, 0, 0.55f, 0.05f, V(0.34f, 0.26f, 0.48f), MUSCLE, L);
            cbox(c, 0, 0.92f, 0.15f, V(hs, hs, hs), HEART, L);
            float open = c.chew > 0 ? fabsf(sinf(time * 16)) * 0.12f : 0.02f;
            jaw(c.p, c.yaw, 0.70f + open * 0.5f, 0.58f, 0.24f, 0.12f, 7, -1, L, cscale); jaw(c.p, c.yaw, 0.38f - open, 0.56f, 0.22f, 0.11f, 6, 1, L, cscale);
            if (c.chew > 0) cbox(c, 0, 0.52f, 0.66f, V(0.12f, 0.05f, 0.1f), FLESH, L);
            eyes(c, 0.78f, 0.42f, 0.17f, 0.07f, L);
            for (int i = 0; i < 6; i++) { int sd = i < 3 ? 1 : -1; float z = -0.35f + (i % 3) * 0.35f; float sw = sinf(ph + i * 2.1f + (sd > 0 ? 0 : PI)) * 0.18f;
                vec3 hip = loc(c, sd * 0.32f, 0.5f, z), knee = loc(c, sd * 0.62f, 0.62f + fmaxf(0.0f, sw) * 0.4f, z + sw), foot = loc(c, sd * 0.78f, 0.0f, z + sw * 1.2f);
                seg(dyn, hip, knee, 0.05f, BONE, L); seg(dyn, knee, foot, 0.04f, BONE, L); }
        } break;
        case C_HAULER: {
            cbox(c, 0, 1.0f, 0, V(0.42f, 0.13f, 0.42f), BONE, L);
            cbox(c, 0, 1.25f, 0.3f, V(hs, hs, hs), HEART, L);
            seg(dyn, loc(c, 0.15f, 1.1f, 0.38f), loc(c, 0.22f, 1.55f, 0.5f), 0.03f, GRISTLE, L); seg(dyn, loc(c, -0.15f, 1.1f, 0.38f), loc(c, -0.22f, 1.55f, 0.5f), 0.03f, GRISTLE, L);
            for (int k = -1; k <= 1; k += 2) { cbox(c, k * 0.22f, 1.6f, 0.5f, V(0.07f, 0.07f, 0.07f), EYE, L, 200); cbox(c, k * 0.22f, 1.6f, 0.56f, V(0.035f, 0.035f, 0.03f), T_PUPIL, L); }
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + (i == 0 || i == 3 ? 0 : PI)) * 0.22f;
                vec3 hip = loc(c, sx * 0.35f, 1.0f, sz * 0.35f), knee = loc(c, sx * 0.7f, 1.45f + fmaxf(0.0f, sw), sz * 0.7f + sw), foot = loc(c, sx * 0.85f, 0.0f, sz * 0.8f + sw * 1.4f);
                seg(dyn, hip, knee, 0.045f, BONE, L); seg(dyn, knee, foot, 0.035f, BONE, L); }
            int k = 0; for (int t = 0; t < I_COUNT && k < 12; t++) for (int j = 0; j < c.carry[t] && k < 12; j++, k++) box(dyn, loc(c, (k % 3 - 1) * 0.2f, 1.22f + (k / 9) * 0.2f, ((k / 3) % 3 - 1) * 0.2f - 0.1f), V(0.09f, 0.09f, 0.09f), c.yaw + k, t, L);
        } break;
        case C_BROODER: {
            float j = sinf(time * 5 + c.id) * 0.04f + c.chew * 0.15f;
            cbox(c, 0, 0.62f, 0, V(0.62f + j, 0.45f - j, 0.66f + j), FAT, L);
            cbox(c, 0.3f, 0.95f, -0.2f, V(0.2f, 0.15f + j, 0.2f), FAT, L); cbox(c, -0.25f, 0.9f, 0.25f, V(0.18f, 0.12f, 0.18f), FAT, L);
            cbox(c, 0, 1.12f, 0.1f, V(hs, hs, hs), HEART, L);
            cbox(c, 0, 0.75f, 0.72f, V(0.25f, 0.2f, 0.12f), SKIN, L);
            eyes(c, 0.85f, 0.8f, 0.12f, 0.06f, L);
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + i * 1.7f) * 0.1f;
                seg(dyn, loc(c, sx * 0.4f, 0.3f, sz * 0.4f), loc(c, sx * 0.45f, 0.0f, sz * 0.45f + sw), 0.09f, MUSCLE, L); }
        } break;
        case C_DIGESTER: {
            float sq = c.state == 2 ? sinf(time * 7) * 0.07f : 0;
            cbox(c, 0, 0.65f, 0, V(0.48f + sq, 0.42f - sq, 0.5f + sq), STOMACH, L);
            cbox(c, 0, 1.15f, -0.2f, V(hs, hs, hs), HEART, L);
            float open = c.chew > 0 ? fabsf(sinf(time * 9)) * 0.08f : 0.0f;
            jaw(c.p, c.yaw, 0.86f + open, 0.46f, 0.30f, 0.10f, 9, -1, L, cscale); jaw(c.p, c.yaw, 0.52f - open, 0.46f, 0.30f, 0.10f, 8, 1, L, cscale);
            eyes(c, 0.98f, 0.42f, 0.2f, 0.07f, L);
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + (i == 0 || i == 3 ? 0 : PI)) * 0.15f;
                seg(dyn, loc(c, sx * 0.4f, 0.4f, sz * 0.35f), loc(c, sx * 0.6f, 0.0f, sz * 0.4f + sw), 0.07f, MUSCLE, L); }
            if (c.state == 2) for (int i = 0; i < 3; i++) box(dyn, loc(c, 0, 1.5f + fmodf(time * 0.8f + i * 0.33f, 1.0f) * 0.8f, 0), V(0.05f, 0.05f, 0.05f), time + i, I_ICHOR, 31);
        } break;
        case C_GUARDIAN: {
            float open = c.chew > 0 ? fabsf(sinf(time * 14)) * 0.2f : 0.04f;
            cbox(c, 0, 0.8f, 0, V(0.45f, 0.4f, 0.55f), MUSCLE, L);
            for (int k = 0; k < 9; k++) { float x = ((k % 3) - 1) * 0.22f, z = -0.35f + (k / 3) * 0.28f; cone(loc(c, x, 1.05f, z), loc(c, x * 1.6f, 1.50f + (k % 2) * 0.12f, z - 0.18f), 0.07f * cscale, TEETH, L); }   // spines
            cbox(c, 0, 1.1f, -0.35f, V(hs, hs, hs), HEART, L);
            jaw(c.p, c.yaw, 1.02f + open, 0.62f, 0.38f, 0.20f, 8, -1, L, cscale); jaw(c.p, c.yaw, 0.50f - open, 0.60f, 0.36f, 0.20f, 7, 1, L, cscale);
            cbox(c, 0, 0.78f, 0.7f, V(0.25f, 0.08f, 0.12f), FLESH, L);
            eyes(c, 1.12f, 0.45f, 0.25f, 0.08f, L);
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(ph + (i == 0 || i == 3 ? 0 : PI)) * 0.25f;
                vec3 hip = loc(c, sx * 0.45f, 0.7f, sz * 0.4f), knee = loc(c, sx * 0.75f, 0.8f, sz * 0.45f + sw * 0.5f), foot = loc(c, sx * 0.7f, 0.0f, sz * 0.5f + sw);
                seg(dyn, hip, knee, 0.08f, MUSCLE, L); seg(dyn, knee, foot, 0.06f, BONE, L); }
        } break;
        case C_GLOWWORM: {
            for (int i = 0; i < 6; i++) { float s = (0.22f - i * 0.025f); float wv = sinf(ph * 1.5f - i * 0.9f) * 0.15f; box(dyn, loc(c, wv, s + 0.05f + fabsf(sinf(ph * 1.5f - i)) * 0.05f, -i * 0.3f), V(s, s, s), c.yaw, i == 1 ? HEART : PUS, 31); }
            eyes(c, 0.35f, 0.18f, 0.1f, 0.05f, 31);
        } break;
        }
        cscale = 1;
        if (c.hp < maxHp(c) * 0.5f && fmodf(time + c.id, 0.3f) < 0.02f) addPart(c.p + V(0, 0.7f, 0), V(rnd(-1, 1), 1, rnd(-1, 1)), 1, 0.04f, BLOOD, P_BLOOD);
    }
    // a ring of teeth pointing inwards. c: middle, f: the way the mouth faces, x/y: across it
    void toothRing(vec3 c, vec3 f, vec3 x, vec3 y, float R, float ln, int n, float ph, int L) {
        for (int i = 0; i < n; i++) { float a = ph + i * 2 * PI / n; vec3 d = x * cosf(a) + y * sinf(a); cone(c + d * R, c + d * (R - ln * (0.75f + 0.45f * hashf(i, n, 3, 55))) + f * (ln * 0.45f), R * PI / n * 0.85f, TEETH, L); }
    }
    void drawMother(const Mob& m) {
        const int L = 15; float t = m.anim, yw = m.yaw, beat = pulse, hurtK = m.hurtT > 0 ? 1.06f : 1.0f, lunge = m.atkT > 1.6f ? sinf((2.2f - m.atkT) / 0.6f * PI) : 0; bool near_ = len(m.p - pos) < 26; detail = near_;
        // the sac: a rope of bags, each full of the next brood
        for (int k = 0; k < 9; k++) { float s = k / 8.0f, R = (1.75f - 0.9f * s) * hurtK * (1 + 0.05f * sinf(t * 2.2f - k * 0.9f) + beat * 0.04f), bend = sinf(k * 0.55f + t * 0.35f) * (0.5f + k * 0.22f); vec3 c = locY(m.p, yw, bend, R * 0.82f, -0.7f - k * 1.05f);
            box(dyn, c, V(R, R * 0.92f, R * 0.95f), yw, k % 2 ? CYST : T_HIDE, L); detail = 0; if (near_) for (int j = 0; j < 7; j++) { float a = j * 0.9f + k * 1.7f, e = 0.15f + 0.45f * hashf(j, k, 1, 61); vec3 d = norm(V(cosf(a) * (1 - e * 0.5f), e, sinf(a) * (1 - e * 0.5f))); float r = R * (0.17f + 0.12f * hashf(j, k, 2, 61)); box(dyn, c + V(d.x * R * 1.0f, d.y * R * 0.95f, d.z * R * 0.95f), V(r, r, r), a, j % 3 == 2 ? BOIL : EGG, L, (j * 37 + k * 11) & 127); } detail = near_; }
        // the part of her that stands up
        float sway = sinf(t * 0.9f) * 0.3f; vec3 top = locY(m.p, yw, sway, 4.3f + sinf(t * 1.4f) * 0.15f - lunge * 2.3f, 1.3f + lunge * 2.6f), base = locY(m.p, yw, 0, 1.0f, 0.1f), mid = locY(m.p, yw, sway * 0.4f, 3.6f - lunge * 0.8f, -0.4f + lunge * 0.9f);
        for (int k = 0; k <= 7; k++) { float s = k / 7.0f; vec3 p = base * ((1 - s) * (1 - s)) + mid * (2 * s * (1 - s)) + top * (s * s); float R = (1.25f - 0.35f * s) * hurtK; box(dyn, p, V(R, R * 0.62f, R * 0.95f), yw, k % 3 == 1 ? INTESTINE : T_RAW, L); }
        detail = 0;
        for (int k = 1; k < 7; k++) { float s = k / 7.0f; vec3 p = base * ((1 - s) * (1 - s)) + mid * (2 * s * (1 - s)) + top * (s * s); for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 4; j++) { float a0 = 0.35f + j * 0.42f, a1 = a0 + 0.42f, R = 1.27f - 0.3f * s; seg(dyn, locY(p, yw, q * sinf(a0) * R, -j * 0.05f, -cosf(a0) * R), locY(p, yw, q * sinf(a1) * R, -(j + 1) * 0.05f, -cosf(a1) * R), 0.075f, BONE, L); } }   // ribs, on the outside
        // the face, which is mostly mouth
        vec3 aim = pos + V(0, 1.2f, 0) - top, f = norm(V(sinf(yw), clampf(aim.y / tmax(len(aim), 1.0f), -0.6f, 0.4f), -cosf(yw))), x = V(cosf(yw), 0, sinf(yw)), y = cross(x, f); float op = 0.62f + 0.10f * sinf(t * 2.7f) + lunge * 0.22f; detail = near_;
        obb(dyn, top - f * 0.15f, x * 1.02f, y * 0.98f, f * 0.80f, T_RAW, L); for (int i = 0; i < 7; i++) { float a = 0.4f + i * 0.9f; obb(dyn, top - f * 0.35f + x * (cosf(a) * 0.75f) + y * (sinf(a) * 0.7f), x * 0.52f, y * 0.5f, f * 0.5f, i % 3 == 0 ? TUMOR : i % 3 == 1 ? T_RAW : FLESH, L); }
        obb(dyn, top + f * 0.66f, x * (op * 1.08f), y * (op * 1.08f), f * 0.22f, T_PUPIL, L, 255); detail = 0;
        for (int i = 0; i < 18; i++) { float a = i * PI / 9, w2 = 1 + 0.07f * sinf(t * 5 + i * 1.3f); vec3 d = x * cosf(a) + y * sinf(a), e = cross(f, d); obb(dyn, top + f * 0.80f + d * (op * 1.22f * w2), d * 0.21f, e * 0.17f, f * 0.24f, i % 4 == 1 ? FLESH : T_RAW, L); }   // lips
        toothRing(top + f * 1.00f, f, x, y, op * 1.12f, 0.27f, 21, 0, L); toothRing(top + f * 0.92f, f, x, y, op * 0.74f, 0.15f, 17, t * 0.5f, L); toothRing(top + f * 0.91f, f, x, y, op * 0.44f, 0.10f, 12, -t * 0.7f, L);
        for (int k = 0; k < 7; k++) { float s = k / 6.0f; obb(dyn, top + f * (0.85f + s * 1.0f) + x * (sinf(t * 2.6f - k * 0.7f) * 0.22f * s) - y * (s * s * (0.75f + 0.2f * sinf(t * 1.7f))), x * (0.17f - s * 0.09f), y * 0.09f, f * 0.13f, FLESH, L); }   // tongue
        for (int i = 0; i < 11; i++) { float a = -0.25f + i * (PI + 0.5f) / 10, R = 1.02f + 0.13f * (i % 3), s = 0.10f + 0.09f * hashf(i, 4, 4, 91); vec3 ep = top + x * (cosf(a) * R) + y * (sinf(a) * R) + f * (0.30f - 0.12f * (i % 3)), g = norm(pos + V(0, 1.6f, 0) - ep); box(dyn, ep, V(s, s, s), yw, EYE, L, 200); box(dyn, ep + g * (s * 0.82f), V(s * 0.5f, s * 0.5f, s * 0.5f), yw, T_PUPIL, L); }
        for (int k = 0; k < 6; k++) { float a = -PI * 0.5f + (k - 2.5f) * 0.32f, l = 0.6f + 0.45f * sinf(t * 1.2f + k * 1.9f); vec3 p = top + f * 1.0f + x * (cosf(a) * op * 1.25f) + y * (sinf(a) * op * 1.25f); seg(k % 2 ? dynLiq : dyn, p, p - V(0, l, 0), 0.03f, k % 2 ? BLOOD : T_VOMIT, L); }
        // far too many arms, none of them hers
        for (int i = 0; i < 8; i++) { float q = (i & 1) ? 1.0f : -1.0f; int r = i / 2; float ph = t * (1.1f + r * 0.17f) + i * 1.7f; vec3 sh = locY(m.p, yw, q * (1.0f - r * 0.06f), 1.5f + r * 0.62f, 0.25f + r * 0.12f + lunge * r * 0.3f), el = locY(m.p, yw, q * (2.1f + 0.25f * sinf(ph)), 1.9f + r * 0.8f + 0.25f * cosf(ph), 0.9f + lunge * r * 0.4f), hn = locY(m.p, yw, q * (1.25f + 0.35f * cosf(ph * 0.8f)), 0.9f + r * 0.62f + 0.35f * sinf(ph * 1.2f), 2.0f + 0.25f * sinf(ph) + lunge * 1.2f);
            seg(dyn, sh, el, 0.13f, T_RAW, L); seg(dyn, el, hn, 0.095f, T_RAW, L); box(dyn, hn, V(0.14f, 0.09f, 0.15f), yw, T_RAW, L); for (int j = 0; j < 4; j++) { vec3 k0 = locY(hn, yw, (j - 1.5f) * 0.075f, 0.0f, 0.12f), k1 = locY(hn, yw, (j - 1.5f) * 0.12f, 0.08f * sinf(ph * 2 + j), 0.36f); seg(dyn, k0, k1, 0.032f, T_RAW, L); cone(k1, locY(hn, yw, (j - 1.5f) * 0.13f, -0.08f, 0.52f), 0.028f, BONE, L); } }
    }
    void drawBigEye(const BigEye& b) {
        vec3 c = b.c(); const int NU = 48, NV = 26; float sq = b.hurtT > 0 ? sinf(b.hurtT * 40) * 0.05f * b.hurtT : 0; u32 dd = packD(T_BIGEYE, 3, 31, 0, (int)clampf((1 - b.hp / 90) * 160 + tmax(0.0f, b.hurtT) * 90, 0, 255));
        auto vtx = [&](int i, int j) { float a = i * 2 * PI / NU, e = -0.7f + (PI * 0.5f + 0.7f) * j / NV; vec3 n = V(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)), p = c + n * (EYE_R * (1 + sq * sinf(a * 3 + e * 4))); VV v = { p.x, p.y, p.z, dd, packN(n) }; dyn.push_back(v); };
        for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) { vtx(i, j); vtx(i, j + 1); vtx(i + 1, j + 1); vtx(i, j); vtx(i + 1, j + 1); vtx(i + 1, j); }
        for (int i = 0; i < 22; i++) { float a = i * 2 * PI / 22, r = EYE_R + 0.15f + 0.5f * hashf(i, b.e.x, 0, 33), s = 0.7f + 0.5f * hashf(i, b.e.x, 1, 33); vec3 p = V(c.x + cosf(a) * r, c.y + 0.25f + 0.3f * hashf(i, b.e.x, 2, 33), c.z + sinf(a) * r); box(dyn, p, V(s, s * 0.7f, s), a, i % 3 ? T_RAW : FLESH, 31); }   // the socket
    }
    void drawColossus() {
        if (!col.on || deep > 0.9f) return; const int L = 31; float yw = col.yaw, s2 = sinf(col.ph * 2 * PI), c2 = cosf(col.ph * 4 * PI); vec3 f = V(sinf(yw), 0, -cosf(yw)), r = V(cosf(yw), 0, sinf(yw)); vec3 hip = V(col.p.x, col.gy + 24.5f + c2 * 0.6f, col.p.z) + r * (s2 * 0.7f); detail = 1;
        obb(dyn, hip, r * 3.6f, V(0, 2.4f, 0), f * 2.6f, T_HIDE, L);
        for (int i = 0; i < 2; i++) { float q = i ? 1.0f : -1.0f; vec3 h = hip + r * (q * 2.9f), ft = col.cur[i] + V(0, 1.2f, 0), kn = (h + ft) * 0.5f - f * 3.6f + V(0, 1.5f, 0); seg(dyn, h, kn, 1.75f, T_HIDE, L); seg(dyn, kn, ft, 1.15f, T_HIDE, L); box(dyn, kn, V(1.5f, 1.5f, 1.5f), yw, BONE, L); box(dyn, ft + f * 0.7f - V(0, 0.5f, 0), V(1.9f, 0.9f, 2.7f), yw, T_HIDE, L);
            for (int k = 0; k < 4; k++) cone(ft + f * 2.6f + r * ((k - 1.5f) * 0.95f) - V(0, 0.4f, 0), ft + f * 4.6f + r * ((k - 1.5f) * 1.15f) - V(0, 1.2f, 0), 0.45f, BONE, L);
            for (int k = 0; k < 4; k++) { float a = k * 1.7f + i; seg(dyn, h + V(cosf(a) * 1.5f, 0, sinf(a) * 1.5f), kn + V(cosf(a + 1) * 1.4f, 0, sinf(a + 1) * 1.4f), 0.28f, VEIN, L); } }
        vec3 ch = hip + V(0, 11.5f, 0) + f * (2.8f + c2 * 0.4f) - r * (s2 * 0.5f), mid = (hip + ch) * 0.5f - f * 1.6f;
        for (int k = 0; k <= 9; k++) { float s = k / 9.0f; vec3 p = hip * ((1 - s) * (1 - s)) + mid * (2 * s * (1 - s)) + ch * (s * s) - f * 1.3f; box(dyn, p, V(0.9f, 0.85f, 0.95f), yw, BONE, L); cone(p - f * 0.6f, p - f * 2.6f + V(0, 0.5f, 0), 0.5f, BONE, L); }   // a bare spine
        obb(dyn, ch, r * 5.0f, V(0, 2.6f, 0), f * 2.9f, T_HIDE, L); obb(dyn, (hip + ch) * 0.5f + V(0, 2.0f, 0) - f * 0.6f, r * 2.6f, V(0, 4.2f, 0), f * 1.7f, T_RAW, L); box(dyn, ch - V(0, 3.4f, 0) + f * 0.9f, V(1.3f + pulse * 0.3f, 1.6f + pulse * 0.3f, 1.2f + pulse * 0.3f), yw, HEART, L);
        for (int k = 0; k < 5; k++) for (int q = -1; q <= 1; q += 2) { vec3 p = ch - V(0, 1.6f + k * 1.55f, 0) - f * (k * 0.35f), last = p - f * 1.4f; for (int j = 1; j <= 5; j++) { float a = j * 0.52f, R = 4.2f - k * 0.35f; vec3 n = p + r * (q * sinf(a) * R) + f * (-1.4f + (1 - cosf(a)) * 2.4f) - V(0, a * 0.4f, 0); seg(dyn, last, n, 0.34f, BONE, L); last = n; } }
        vec3 g = hip + V(0, 1.8f, 0) + f * 1.6f; for (int s = 0; s < 3; s++) for (int k = 0; k < 11; k++) { float u = k / 10.0f; box(dyn, g + r * ((s - 1) * 1.6f + sinf(k * 0.9f + time * 0.8f + s) * (0.5f + u * 1.3f)) + f * (cosf(k * 0.7f + s * 2) * 0.8f - s2 * u * 1.5f) - V(0, u * (9.0f + s * 2.5f), 0), V(0.95f, 0.95f, 0.95f), yw + k, INTESTINE, L); }   // its belly fell open long ago
        for (int q = -1; q <= 1; q += 2) { float sw = s2 * q * 4; vec3 sh = ch + r * (q * 5.4f) + V(0, 0.9f, 0), el = sh + r * (q * 2.0f) - V(0, 11, 0) + f * (sw * 0.5f - 1.5f), hn = el - V(0, 11.5f, 0) + f * (sw + 1.5f); seg(dyn, sh, el, 1.15f, T_HIDE, L); seg(dyn, el, hn, 0.8f, T_HIDE, L); box(dyn, sh, V(1.6f, 1.5f, 1.6f), yw, T_RAW, L); box(dyn, hn, V(0.9f, 1.1f, 1.2f), yw, T_RAW, L); for (int k = 0; k < 4; k++) { vec3 k0 = hn + f * ((k - 1.5f) * 0.65f) - V(0, 0.8f, 0), k1 = k0 - V(0, 2.6f, 0) + f * ((k - 1.5f) * 0.3f) + r * (q * -0.5f); seg(dyn, k0, k1, 0.28f, T_RAW, L); cone(k1, k1 - V(0, 1.6f, 0), 0.27f, BONE, L); } }
        vec3 hd = ch + V(0, 2.6f, 0) + f * (4.6f + c2 * 0.3f) + r * (sinf(time * 0.6f) * 0.7f); seg(dyn, ch + V(0, 1, 0) + f * 1.5f, hd, 1.1f, T_RAW, L); box(dyn, hd + V(0, 0.3f, 0), V(1.7f, 1.8f, 2.0f), yw, BONE, L); box(dyn, hd + f * 1.0f - V(0, 1.6f, 0), V(1.35f, 1.6f, 0.95f), yw, T_PUPIL, L, 255);
        detail = 0; jaw(hd, yw, -0.7f, 1.7f, 1.45f, 0.9f, 9, -1, L); jaw(hd, yw, -3.3f - c2 * 0.3f, 1.3f, 1.35f, 0.8f, 8, 1, L); for (int q = -1; q <= 1; q += 2) { box(dyn, hd + r * (q * 0.75f) + f * 1.85f + V(0, 0.6f, 0), V(0.52f, 0.58f, 0.3f), yw, T_PUPIL, L, 255); box(dyn, hd + r * (q * 0.75f) + f * 2.05f + V(0, 0.55f, 0), V(0.2f, 0.2f, 0.14f), yw, PUS, L); seg(dyn, hd + r * (q * 1.35f) - V(0, 0.4f, 0) + f * 0.7f, hd + r * (q * 1.2f) - V(0, 3.3f, 0) + f * 0.9f, 0.22f, T_RAW, L); }
        for (int k = 0; k < 9; k++) { vec3 a = (k < 4 ? hd - V(0, 3.4f, 0) + f * (1.6f - k * 0.3f) : ch - V(0, 2.4f, 0)) + r * ((k % 5 - 2) * 0.9f); float l = 2.5f + 2 * sinf(time * 0.7f + k * 1.3f); seg(dynLiq, a, a - V(0, l, 0), 0.10f, BLOOD, L); }
    }
    void drawMob(const Mob& m) {
        if (m.type == M_MOTHER) { bool k = meaty; meaty = true; drawMother(m); detail = 0; meaty = k; return; }
        if (m.type == M_HUSK) { drawHusk(m); return; }
        if (m.type == M_HEAP) { bool k = meaty; drawHeap(m); meaty = k; return; }
        int L = lightAt(m.p + V(0, 0.5f, 0)); float t = m.anim; float hurt = m.hurtT > 0 ? 1.15f : 1.0f; float yw = m.yaw;
        switch (m.type) {
        case M_TICK: {
            float eng = tmin(m.fed * 0.06f, 0.18f);
            box(dyn, locY(m.p, yw, 0, 0.3f, -0.12f), V(0.3f + eng, 0.2f + eng, 0.34f + eng) * hurt, yw, T_TICK, L);
            box(dyn, locY(m.p, yw, 0, 0.22f, -0.12f), V(0.24f + eng, 0.1f, 0.28f + eng) * hurt, yw, eng > 0.05f ? BLOOD : T_TICK, L);
            box(dyn, locY(m.p, yw, 0, 0.3f, 0.3f), V(0.14f, 0.1f, 0.12f), yw, T_TICK, L);
            float pin = fabsf(sinf(t * 12)) * 0.06f;
            seg(dyn, locY(m.p, yw, 0.06f, 0.28f, 0.4f), locY(m.p, yw, 0.04f + pin, 0.22f, 0.55f), 0.025f, TEETH, L); seg(dyn, locY(m.p, yw, -0.06f, 0.28f, 0.4f), locY(m.p, yw, -0.04f - pin, 0.22f, 0.55f), 0.025f, TEETH, L);
            for (int i = 0; i < 8; i++) { float sd = i < 4 ? 1.0f : -1.0f; float z = 0.2f - (i % 4) * 0.15f; float sw = sinf(t * 18 + i * 1.3f) * (m.onGround ? 0.05f : 0.15f);
                vec3 hip = locY(m.p, yw, sd * 0.2f, 0.3f, z), knee = locY(m.p, yw, sd * 0.45f, 0.42f, z + sw), foot = locY(m.p, yw, sd * 0.55f, 0.0f, z + sw * 2);
                seg(dyn, hip, knee, 0.022f, T_TICK, L); seg(dyn, knee, foot, 0.018f, T_TICK, L); }
        } break;
        case M_LEECH: {
            for (int i = 0; i < 7; i++) { float s = 0.17f - fabsf(i - 2.0f) * 0.02f; float wv = sinf(t * 6 - i * 0.8f) * 0.18f; box(dyn, locY(m.p, yw, wv, 0.2f + sinf(t * 6 - i) * 0.04f, 0.4f - i * 0.22f), V(s, s * 0.8f, 0.14f) * hurt, yw + wv, T_LEECH, L); }
            box(dyn, locY(m.p, yw, 0, 0.2f, 0.55f), V(0.1f, 0.1f, 0.04f), yw, TEETH, L);
        } break;
        case M_MAW: {
            float open = m.atkT > MI[M_MAW].cd - 0.4f ? 0.35f : 0.12f + fabsf(sinf(t * 3)) * 0.08f; float bob = sinf(t * 6) * 0.05f;
            box(dyn, locY(m.p, yw, 0, 1.10f + bob, -0.25f), V(0.85f, 0.68f, 0.75f) * hurt, yw, T_RAW, L);
            box(dyn, locY(m.p, yw, 0.55f, 0.85f + bob, -0.35f), V(0.35f, 0.40f, 0.40f), yw, FLESH, L); box(dyn, locY(m.p, yw, -0.6f, 0.95f + bob, -0.3f), V(0.3f, 0.35f, 0.45f), yw, FAT, L);
            box(dyn, locY(m.p, yw, 0.4f, 1.5f + bob, -0.4f), V(0.3f, 0.25f, 0.3f), yw, TUMOR, L); box(dyn, locY(m.p, yw, -0.3f, 1.55f + bob, 0.0f), V(0.25f, 0.2f, 0.25f), yw, TUMOR, L);
            box(dyn, locY(m.p, yw, 0, 1.08f + bob, 0.36f), V(0.62f, open * 0.8f + 0.28f, 0.22f), yw, T_PUPIL, L, 255);   // the gullet
            jaw(m.p, yw, 1.50f + bob + open * 0.8f, 0.62f, 0.74f, 0.30f, 11, -1, L); jaw(m.p, yw, 1.34f + bob + open * 0.8f, 0.40f, 0.56f, 0.20f, 9, -1, L);
            jaw(m.p, yw, 0.66f + bob - open * 0.6f, 0.62f, 0.72f, 0.30f, 10, 1, L); jaw(m.p, yw, 0.78f + bob - open * 0.6f, 0.40f, 0.54f, 0.20f, 8, 1, L);
            for (int k = 0; k < 6; k++) { float s = k / 5.0f, wv = sinf(t * 4 - k * 0.8f) * 0.10f * s; box(dyn, locY(m.p, yw, wv, 0.92f + bob - s * s * (0.35f + open * 0.4f), 0.45f + s * 0.75f), V(0.16f - s * 0.05f, 0.07f, 0.13f), yw, FLESH, L); }   // tongue
            for (int k = 0; k < 4; k++) { float x = (k - 1.5f) * 0.32f, l = 0.25f + 0.2f * sinf(t * 1.5f + k * 2); seg(dynLiq, locY(m.p, yw, x, 0.62f + bob - open * 0.6f, 0.72f), locY(m.p, yw, x, 0.60f + bob - open * 0.6f - l, 0.72f), 0.018f, BLOOD, L); }   // drool
            for (int k = 0; k < 9; k++) { float s = k / 8.0f; box(dyn, locY(m.p, yw, 0.25f + sinf(k * 1.1f + t * 2) * 0.16f, tmax(0.10f, 0.65f - s * 0.9f) + bob, -0.55f - s * 0.9f), V(0.11f, 0.11f, 0.12f), yw + k, INTESTINE, L); }   // what it couldn't keep in
            for (int k = 0; k < 5; k++) { vec3 ep = locY(m.p, yw, (k - 2) * 0.28f, 1.7f + bob + (k % 2) * 0.12f, 0.2f + (k % 3) * 0.1f); box(dyn, ep, V(0.09f, 0.09f, 0.09f), yw, EYE, L, 200); box(dyn, locY(ep, yw, 0, 0, 0.08f), V(0.04f, 0.04f, 0.03f), yw, T_PUPIL, L); }
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(t * 7 + (i == 0 || i == 3 ? 0 : PI)) * 0.3f * tmin(1.0f, fabsf(m.v.x) + fabsf(m.v.z));
                vec3 hip = locY(m.p, yw, sx * 0.6f, 0.8f, sz * 0.4f), knee = locY(m.p, yw, sx * 0.9f, 0.6f, sz * 0.45f + sw * 0.5f), foot = locY(m.p, yw, sx * 0.8f, 0.0f, sz * 0.5f + sw);
                seg(dyn, hip, knee, 0.13f, MUSCLE, L); seg(dyn, knee, foot, 0.1f, MUSCLE, L); }
        } break;
        case M_DRAGGER: {
            float ph = t * 2.6f, heave = fabsf(sinf(ph)) * 0.12f;
            box(dyn, locY(m.p, yw, 0, 0.36f + heave, 0.10f), V(0.30f, 0.20f, 0.30f) * hurt, yw, T_RAW, L); box(dyn, locY(m.p, yw, 0, 0.26f + heave * 0.5f, -0.30f), V(0.23f, 0.17f, 0.28f) * hurt, yw, T_RAW, L);
            for (int k = 0; k < 6; k++) { float z = 0.28f - k * 0.15f; box(dyn, locY(m.p, yw, 0, 0.53f + heave * (1 - k * 0.12f) - k * 0.03f, z), V(0.045f, 0.055f, 0.05f), yw, BONE, L);   // spine and ribs
                if (k < 4) for (int s = -1; s <= 1; s += 2) seg(dyn, locY(m.p, yw, 0, 0.52f + heave - k * 0.03f, z), locY(m.p, yw, s * 0.30f, 0.30f + heave, z + 0.03f), 0.028f, BONE, L); }
            vec3 hd = locY(m.p, yw, sinf(t * 1.3f) * 0.05f, 0.58f + heave, 0.52f); box(dyn, hd, V(0.17f, 0.19f, 0.18f), yw, T_RAW, L); box(dyn, locY(hd, yw, 0, 0.10f, -0.03f), V(0.15f, 0.12f, 0.15f), yw, BONE, L);
            for (int s = -1; s <= 1; s += 2) { box(dyn, locY(hd, yw, s * 0.08f, 0.03f, 0.14f), V(0.055f, 0.055f, 0.055f), yw, EYE, L, 200); box(dyn, locY(hd, yw, s * 0.08f, 0.03f, 0.19f), V(0.022f, 0.022f, 0.018f), yw, T_PUPIL, L); }
            { float gape = 0.05f + heave * 0.6f; box(dyn, locY(hd, yw, 0, -0.14f - gape * 0.5f, 0.13f), V(0.12f, 0.07f + gape * 0.6f, 0.08f), yw, T_PUPIL, L, 255); jaw(hd, yw, -0.07f, 0.20f, 0.13f, 0.075f, 7, -1, L); jaw(hd, yw, -0.23f - gape, 0.18f, 0.12f, 0.065f, 6, 1, L);   // hanging open on two strings
              for (int s = -1; s <= 1; s += 2) { seg(dyn, locY(hd, yw, s * 0.14f, 0.0f, 0.06f), locY(hd, yw, s * 0.11f, -0.23f - gape, 0.14f), 0.026f, T_RAW, L); seg(dyn, locY(hd, yw, s * 0.11f, -0.04f, 0.13f), locY(hd, yw, s * 0.09f, -0.22f - gape, 0.18f), 0.012f, FLESH, L); } }
            for (int s = -1; s <= 1; s += 2) { float a = sinf(ph + (s > 0 ? 0 : PI * 0.5f)), z = 0.55f + a * 0.35f, ly = tmax(0.0f, cosf(ph + (s > 0 ? 0 : PI * 0.5f))) * 0.15f;
                vec3 sh = locY(m.p, yw, s * 0.27f, 0.42f + heave, 0.25f), el = locY(m.p, yw, s * 0.52f, 0.50f + ly, 0.30f + a * 0.12f), hn = locY(m.p, yw, s * 0.38f, 0.05f + ly, z); seg(dyn, sh, el, 0.075f, T_RAW, L); seg(dyn, el, hn, 0.06f, T_RAW, L);
                for (int f = 0; f < 4; f++) { vec3 kn = locY(m.p, yw, s * 0.38f + (f - 1.5f) * 0.045f, 0.06f + ly, z + 0.09f); seg(dyn, hn, kn, 0.022f, T_RAW, L); cone(kn, locY(m.p, yw, s * 0.38f + (f - 1.5f) * 0.055f, 0.0f + ly, z + 0.19f), 0.017f, BONE, L); } }
            for (int k = 0; k < 13; k++) { float s = k / 12.0f, wv = sinf(k * 0.85f + t * 1.5f) * 0.20f * (0.3f + s); box(dyn, locY(m.p, yw, wv, 0.17f - s * 0.09f, -0.52f - k * 0.13f), V(0.085f, 0.075f, 0.09f), yw + sinf(k * 0.9f), k % 5 == 4 ? LIVER : INTESTINE, L); }   // trailing everything that used to be inside
        } break;
        case M_GRUB: {
            for (int k = 0; k < 6; k++) { float hump = tmax(0.0f, sinf(t * 9 - k * 0.7f)) * 0.14f, R = 0.21f - fabsf(k - 1.5f) * 0.028f; box(dyn, locY(m.p, yw, sinf(t * 4 - k * 0.6f) * 0.03f, R + hump, 0.18f - k * 0.17f), V(R, R * 0.95f, 0.13f) * hurt, yw, k % 2 ? FAT : T_RAW, L); }
            vec3 h = locY(m.p, yw, 0, 0.30f, 0.36f); box(dyn, h, V(0.19f, 0.19f, 0.17f), yw, T_RAW, L); box(dyn, locY(h, yw, 0, -0.05f, 0.11f), V(0.13f, 0.10f, 0.07f), yw, T_PUPIL, L, 255); jaw(h, yw, 0.04f, 0.17f, 0.13f, 0.06f, 7, -1, L); jaw(h, yw, -0.15f, 0.16f, 0.12f, 0.055f, 6, 1, L);
            for (int s = -1; s <= 1; s += 2) { box(dyn, locY(h, yw, s * 0.09f, 0.11f, 0.12f), V(0.05f, 0.05f, 0.05f), yw, T_PUPIL, L); float a = sinf(t * 9 + s) * 0.08f; vec3 hn = locY(m.p, yw, s * 0.27f, 0.02f, 0.38f + a); seg(dyn, locY(m.p, yw, s * 0.15f, 0.2f, 0.18f), hn, 0.035f, T_RAW, L); for (int j = 0; j < 3; j++) cone(hn, locY(hn, yw, (j - 1) * 0.05f, 0, 0.10f), 0.015f, BONE, L); }
        } break;
        case M_MEATLING: {
            float b = fabsf(sinf(t * 9)) * 0.05f * tmin(1.0f, fabsf(m.v.x) + fabsf(m.v.z));
            box(dyn, locY(m.p, yw, 0, 0.45f + b, 0), V(0.32f, 0.28f, 0.38f) * hurt, yw, SKIN, L);
            box(dyn, locY(m.p, yw, 0, 0.3f + b, 0.05f), V(0.26f, 0.12f, 0.3f), yw, FAT, L);
            for (int k = -1; k <= 1; k += 2) { vec3 tip = locY(m.p, yw, k * 0.14f, 0.95f + b + sinf(t * 4 + k) * 0.05f, 0.25f); seg(dyn, locY(m.p, yw, k * 0.1f, 0.65f + b, 0.2f), tip, 0.025f, GRISTLE, L); box(dyn, tip, V(0.07f, 0.07f, 0.07f), yw, EYE, L, 200); box(dyn, locY(tip, yw, 0, 0, 0.06f), V(0.035f, 0.035f, 0.03f), yw, T_PUPIL, L); }
            for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; float sw = sinf(t * 12 + i * 1.6f) * 0.12f * tmin(1.0f, fabsf(m.v.x) + fabsf(m.v.z));
                seg(dyn, locY(m.p, yw, sx * 0.2f, 0.25f, sz * 0.2f), locY(m.p, yw, sx * 0.24f, 0.0f, sz * 0.24f + sw), 0.06f, FLESH, L); }
        } break;
        }
    }
    void draw(Cam& cam) {
        dyn.clear(); dynLiq.clear(); ui.clear(); drawHorror(cam); drawDread(cam);
        for (auto& c : cr) { float d = len(c.p - pos); meaty = d < 32; if (d < RAD * 16) drawCreature(c); }
        for (auto& m : mobs) if (m.alive) { float d = len(m.p - pos); meaty = d < 32; if (d < RAD * 16) drawMob(m); }
        meaty = true; for (auto& b : eyesNear) if (len(b.c() - pos) < RAD * 16) drawBigEye(b); drawColossus(); detail = 0;
        if (swallow > 0.02f) {   // rings of throat rolling down past you
            for (auto& g : gulNear) { vec3 c = V(g.x + 0.5f, 0, g.z + 0.5f); if (len(V(c.x - pos.x, 0, c.z - pos.z)) > g.r + 1) continue; detail = 1;
                for (int k = -5; k <= 2; k++) { float y = (floorf(pos.y / 2.6f) + k) * 2.6f - fmodf(time * 1.7f, 2.6f), sq = 0.5f + 0.5f * sinf(y * 0.8f + time * 5); if (y > g.top - 1 || y < 20) continue; for (int i = 0; i < 11; i++) { float a = i * 2 * PI / 11 + k * 0.3f, R = g.r + 0.8f - swallow * (0.7f + sq * 1.1f); vec3 p = c + V(cosf(a) * R, y, sinf(a) * R); box(dyn, p, V(1.15f, 0.85f, 1.15f), a, k & 1 ? INTESTINE : T_RAW, 7); } } detail = 0; } }
        for (auto& it : items) if (it.alive) { meaty =len(it.p - pos) < 14 && (BI[it.type].natural || !BI[it.type].placeable); float s = it.type == BLOOD ? 0.12f : 0.14f; int L = lightAt(it.p); box(dyn, it.p + V(0, 0.1f + sinf(it.spin * 1.3f) * 0.04f, 0), V(s, s, s), it.spin, it.type, L, it.type == EYE ? 200 : 0); if (it.n > 1) box(dyn, it.p + V(0.1f, 0.26f, 0.05f), V(s * 0.8f, s * 0.8f, s * 0.8f), it.spin + 0.7f, it.type, L); }
        meaty = false;
        for (auto& p : parts) {
            float s = p.size;
            if (p.kind == P_GIB) {
                meaty = len(p.p - pos) < 22; s *= tmin(1.0f, p.life); int L = 28; float a = p.home.x + p.size * 40, el = p.type == INTESTINE ? 2.2f : p.type == BONE ? 2.0f : 1.2f; vec3 r = V(cosf(a), 0, sinf(a)), u = norm(V(-sinf(a) * sinf(a * 0.7f), cosf(a * 0.7f), cosf(a) * sinf(a * 0.7f)));
                vec3 fz = cross(r, u); obb(dyn, p.p, r * (s * el), u * (s * 0.7f), fz * s, p.type, L, p.type == EYE ? 200 : 0); if (p.type == EYE) obb(dyn, p.p + fz * (s * 0.8f), r * (s * 0.5f), u * (s * 0.5f), fz * (s * 0.35f), T_PUPIL, L);
                if (p.type == BONE) { obb(dyn, p.p + r * (s * 1.8f), r * (s * 0.5f), u * (s * 0.8f), fz * (s * 0.9f), BONE, L); obb(dyn, p.p - r * (s * 1.6f), r * (s * 0.6f), u * (s * 0.7f), fz * (s * 0.8f), T_RAW, L); }
                meaty = false; continue; } if (p.kind == P_BLOOD || p.kind == P_CHIP) s *= tmin(1.0f, p.life * 3);
            if (p.kind == P_DRIP && p.t < 0) s *= 0.6f + 0.6f * (1 + p.t);
            if (p.kind == P_RAIN) { obb(dynLiq, p.p, V(s, 0, 0), V(0, 0.35f, 0), V(0, 0, s), T_RAIN, 31); continue; }
            if (p.kind == P_DRIP) { obb(dynLiq, p.p, V(s, 0, 0), V(0, s * (p.t < 0 ? 1.4f : 2.2f), 0), V(0, 0, s), p.type, 31); continue; }
            if (p.kind == P_SPORE) { meaty = len(p.p - pos) < 9; s *= 0.8f; box(dynLiq, p.p, V(s, s, s), p.t, T_SPORE, 31); meaty = false; continue; }
            if (p.kind == P_GLOW) { box(dyn, p.p, V(s, s, s), p.t, PUS, 31); continue; }
            if (p.kind == P_BLOOD || p.kind == P_VOMIT || p.kind == P_SPIT) {   // droplets, stretched along their flight; small right in front of your face
                float dc = len(p.p - cam.pos), sp = len(p.v); s *= clampf(dc / 1.6f, 0.25f, 1); meaty = dc < 14 || (s > 0.05f && dc < 30); vec3 a = sp > 0.5f ? p.v * (1 / sp) : V(0, 1, 0), b = norm(cross(a, fabsf(a.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0))), e = cross(a, b);
                obb(p.type == BLOOD ? dynLiq : dyn, p.p, b * s, a * (s * (1 + tmin(sp * 0.16f, 1.4f))), e * s, p.type, 31, p.type == T_VOMIT ? 255 : 0); meaty = false; continue; }
            meaty = len(p.p - cam.pos) < 9; if (p.kind == P_FLY) box(dyn, p.p, V(s * 0.5f, s * 0.5f, s * 0.85f), atan2f(p.v.x, -p.v.z), p.type, 31); else box(dyn, p.p, V(s, s, s), p.life * 5 + p.t * 3, p.type, 31);
            meaty = false;
        }
        for (auto& s : splats) {   // they dry up from the edges
            vec3 to = s.p - cam.pos; if (len(to) > 48 || dot(to, cam.f) < -3) continue; int k = (int)(clampf(s.life / s.maxLife * 3, 0, 1) * 256);
            for (VV v : s.v) { u32 e = (v.d >> 16) & 255; v.d = (v.d & 0xff00ffffu) | ((e * k) >> 8) << 16; dynLiq.push_back(v); } }
        if (haveTarget && tgtCreature < 0 && tgtMob < 0 && !craftOpen && !dead) {
            float e = 0.008f, t = 0.012f; vec3 o = V((float)tgt[0], (float)tgt[1], (float)tgt[2]);
            for (int a = 0; a < 3; a++) for (int k = 0; k < 4; k++) {
                vec3 c = o; float* cp = &c.x; int b1 = (a + 1) % 3, b2 = (a + 2) % 3; cp[a] += 0.5f; cp[b1] += (k & 1) ? 1 + e : -e; cp[b2] += (k & 2) ? 1 + e : -e;
                vec3 h = V(t, t, t); (&h.x)[a] = 0.5f + e; obb(dyn, c, V(h.x, 0, 0), V(0, h.y, 0), V(0, 0, h.z), T_OUTLINE, 31);
            }
            if (mining && mineT > 0) obb(dynLiq, o + V(0.5f, 0.5f, 0.5f), V(0.505f, 0, 0), V(0, 0.505f, 0), V(0, 0, 0.505f), T_CRACK, 31, (int)(clampf(mineT, 0, 1) * 255));
        }
        // the thing in your hand
        if (!dead) {
            vec3 f = cam.f, r = cam.r, u = cam.u; float sw = (mining || weaponShowT > 0) ? sinf(tmin(swing, PI)) * 0.25f : 0; float bb = sinf(bob) * 0.02f; int L = lightAt(pos + V(0, 1.6f, 0));
            int wpn = weapon(); meaty = true;
            // your own skinned arm: hand(at, grip) draws a forearm coming in from below and fingers closing over the grip
            auto hand = [&](vec3 at, vec3 fwd, vec3 side, float open) {
                vec3 up = norm(cross(side, fwd)), wrist = at - fwd * 0.11f - up * 0.03f, elbow = cam.pos + r * 0.50f - u * 0.62f + f * 0.12f; seg(dyn, elbow, wrist, 0.058f, T_RAW, L); seg(dyn, elbow + side * 0.02f, wrist + up * 0.03f, 0.020f, BONE, L);
                obb(dyn, at - fwd * 0.03f - up * 0.02f, side * 0.062f, up * 0.030f, fwd * 0.068f, T_RAW, L);
                for (int i = 0; i < 4; i++) { float x = (i - 1.5f) * 0.031f, k = 1 - fabsf(i - 1.4f) * 0.12f; vec3 a0 = at + side * x + fwd * 0.035f - up * 0.015f, a1 = a0 + fwd * (0.055f * k) + up * (0.035f - 0.02f * open), a2 = a1 + up * (0.045f * k) - fwd * (0.02f - 0.05f * open); seg(dyn, a0, a1, 0.017f, T_RAW, L); seg(dyn, a1, a2, 0.014f, T_RAW, L); cone(a2, a2 + norm(a2 - a1) * 0.032f, 0.011f, BONE, L); }
                vec3 t0 = at - side * 0.06f - fwd * 0.02f, t1 = t0 - side * 0.02f + fwd * 0.045f + up * 0.035f; seg(dyn, t0, t1, 0.018f, T_RAW, L); cone(t1, t1 + norm(t1 - t0) * 0.035f, 0.012f, BONE, L);
                drawChange(at, wrist, elbow, side, up, fwd, L);
                for (int i = 0; i < 6; i++) if (grow[i] > 0.05f) { float g = grow[i] * (1 + pulse * 0.12f), R = 0.007f + 0.017f * g; vec3 p = i < 2 ? at + side * (i ? 0.028f : -0.03f) - fwd * 0.04f + up * 0.012f : wrist + (elbow - wrist) * (0.10f + (i - 2) * 0.13f) + up * 0.045f + side * ((i % 3 - 1) * 0.025f); obb(dyn, p, r * R, u * R, f * R, BOIL, L, 200); }   // what is living in it
            };
            if (sqzT > 0) {   // your left arm, held up to the light, and the fingers of the other hand
                vec3 a = armA(cam.pos, f), b = armB(cam.pos, f), ax = norm(b - a); float push = smooth(1.45f, 1.1f, sqzT) * (sqzT > 1.0f ? 1.0f : tmax(0.0f, 1 - (1.0f - sqzT) * 3)); detail = 1; seg(dyn, a, b, 0.062f, T_RAW, L); seg(dyn, a + (b - a) * 0.05f, a + (b - a) * 0.45f, 0.070f, T_RAW, L); detail = 0; seg(dyn, a + u * 0.045f, b + u * 0.035f, 0.016f, VEIN, L); seg(dyn, a - u * 0.03f - f * 0.05f, b - f * 0.045f, 0.013f, BONE, L);
                vec3 pal = b + ax * 0.07f, cu = norm(cross(ax, f)); obb(dyn, pal, ax * 0.075f, cu * 0.062f, f * 0.03f, T_RAW, L); for (int i = 0; i < 4; i++) { vec3 k0 = pal + ax * 0.06f + cu * ((i - 1.5f) * 0.032f), k1 = k0 + ax * 0.06f - f * 0.02f, k2 = k1 + ax * 0.035f - f * 0.045f; seg(dyn, k0, k1, 0.017f, T_RAW, L); seg(dyn, k1, k2, 0.014f, T_RAW, L); cone(k2, k2 + norm(k2 - k1) * 0.03f, 0.011f, BONE, L); }
                for (int i = 0; i < 6; i++) if (grow[i] > 0.05f) { bool me = i == sqzI; float g = grow[i] * (1 + pulse * 0.1f), R = (0.014f + 0.030f * g) * (me ? 1 + push * 0.35f : 1.0f); vec3 p = armAt(i, cam.pos, f); detail = 1; obb(dyn, p, r * (R * (me ? 1 - push * 0.3f : 1)), u * R, f * R, BOIL, L, 200); detail = 0; }
                vec3 p = armAt(sqzI, cam.pos, f); for (int q = -1; q <= 1; q += 2) { float gap = 0.075f - push * 0.040f; vec3 tip = p + ax * (q * gap) - f * 0.012f, k1 = tip + ax * (q * 0.045f) - u * 0.035f - f * 0.055f, k0 = p + r * 0.09f - u * 0.15f - f * 0.09f + ax * (q * 0.045f); seg(dyn, k0, k1, 0.020f, T_RAW, L); seg(dyn, k1, tip, 0.017f, T_RAW, L); box(dyn, tip, V(0.015f, 0.015f, 0.015f), 0, BONE, L); if (q > 0) seg(dyn, cam.pos + r * 0.42f - u * 0.62f + f * 0.2f, k0 - ax * 0.04f, 0.055f, T_RAW, L); }
            } else if (weaponShowT > 0 && wpn && birth <= 0) {
                vec3 base = cam.pos + f * (0.55f + sw * 0.3f) + r * (0.35f - sw * 0.5f) - u * (0.3f + bb - sw * 0.2f);
                vec3 dir = norm(f * (0.6f + sw * 2) + u * (1.0f - sw * 2) - r * 0.2f); float lenW = wpn == I_SPEAR ? 0.7f : 0.45f;
                hand(base - dir * 0.02f, norm(f * 0.9f + u * 0.2f), r, 0.0f);
                seg(dyn, base - dir * 0.15f, base + dir * lenW, wpn == I_SPEAR ? 0.018f : 0.03f, BONE, L);
                if (wpn == I_CLUB) obb(dyn, base + dir * lenW, r * 0.07f, dir * 0.09f, norm(cross(r, dir)) * 0.07f, BONE, L);
                else { cone(base + dir * (lenW - 0.02f), base + dir * (lenW + 0.18f), 0.035f, TEETH, L); obb(dyn, base + dir * (lenW - 0.03f), r * 0.03f, dir * 0.035f, norm(cross(r, dir)) * 0.03f, T_RAW, L); }
            } else if (selType && inv[selType] > 0 && birth <= 0) {
                vec3 c = cam.pos + f * (0.7f - fabsf(sw) * 0.5f) + r * (0.42f - sw * 0.3f) - u * (0.36f + bb + sw * 0.2f);
                float s = 0.075f; if (stage()) { c = c + u * 0.09f - r * 0.03f; s = 0.055f; }   /* held higher, so you can see what your arm has become */ vec3 ax = norm(r * 0.8f + f * 0.6f) * s, ay = norm(u + f * 0.25f) * s, az = norm(cross(ax, ay)) * s;
                hand(c - u * 0.085f - f * 0.01f, norm(f + u * 0.15f), r, 1.0f);
                meaty = selType != BONEBRICK; obb(dyn, c, ax, ay, az, selType, L, selType == EYE ? 200 : 0);
            } else hand(cam.pos + f * (0.62f + sw * 0.7f) + r * (0.36f - sw * 0.7f - stage() * 0.025f) - u * (0.34f + bb - sw * 0.3f - stage() * 0.040f), norm(f + u * 0.25f), r, 0.3f);
            meaty = false;
        }
    }

#include "horror.h"
#include "dread.h"

    // ------------------------------------------------------------------------------------------ HUD
    static u32 rgba(u32 rgb, float a = 1, float k = 1) { u32 r = (u32)tmin(255.0f, ((rgb >> 16) & 255) * k), g = (u32)tmin(255.0f, ((rgb >> 8) & 255) * k), b = (u32)tmin(255.0f, (rgb & 255) * k); return r | g << 8 | b << 16 | (u32)(clampf(a, 0, 1) * 255) << 24; }
    void quad(float x, float y, float w_, float h, u32 c) { UiV v[6] = { {x, y, -1, -1, c}, {x + w_, y, -1, -1, c}, {x + w_, y + h, -1, -1, c}, {x, y, -1, -1, c}, {x + w_, y + h, -1, -1, c}, {x, y + h, -1, -1, c} }; ui.insert(ui.end(), v, v + 6); }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) { UiV v[3] = { {x0, y0, -1, -1, c}, {x1, y1, -1, -1, c}, {x2, y2, -1, -1, c} }; ui.insert(ui.end(), v, v + 3); }
    void tri3(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2) { UiV v[3] = { {x0, y0, -1, -1, c0}, {x1, y1, -1, -1, c1}, {x2, y2, -1, -1, c2} }; ui.insert(ui.end(), v, v + 3); }
    void blob(float cx, float cy, float r, u32 c, int seed) { int n = 14; for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; float r0 = r * (0.75f + 0.25f * hashf(seed, i, 0, 7)), r1 = r * (0.75f + 0.25f * hashf(seed, (i + 1) % n, 0, 7)); tri(cx, cy, cx + cosf(a0) * r0, cy + sinf(a0) * r0, cx + cosf(a1) * r1, cy + sinf(a1) * r1, c); } }
    void vignette(float W, float H, u32 col, float a, float inner) {
        int n = 32; float cx = W * 0.5f, cy = H * 0.5f, rx = W * 0.5f * inner, ry = H * 0.5f * inner, R = sqrtf(W * W + H * H);
        u32 c0 = col & 0xffffff, c1 = (col & 0xffffff) | (u32)(clampf(a, 0, 1) * 255) << 24;
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n;
            float ix0 = cx + cosf(a0) * rx, iy0 = cy + sinf(a0) * ry, ix1 = cx + cosf(a1) * rx, iy1 = cy + sinf(a1) * ry, ox0 = cx + cosf(a0) * R, oy0 = cy + sinf(a0) * R, ox1 = cx + cosf(a1) * R, oy1 = cy + sinf(a1) * R;
            tri3(ix0, iy0, c0, ox0, oy0, c1, ox1, oy1, c1); tri3(ix0, iy0, c0, ox1, oy1, c1, ix1, iy1, c0); }
    }
    float textW(const char* s, float sc) { return strlen(s) * R->fontAdv * sc; }
    void text(float x, float y, const char* s, float sc, u32 c, bool shadow = true) {
        if (shadow) text(x + 2 * sc, y + 2 * sc, s, sc, c & 0xff000000, false);
        float cw = (float)R->fontCW, ch = (float)R->fontCH;
        for (; *s; s++) { int g = (u8)*s; if (g < 32 || g > 127) g = '?'; if (g != ' ') { int i = g - 32; float u = (i % 16) * cw, v = (i / 16) * ch;
            UiV q[6] = { {x, y, u, v, c}, {x + cw * sc, y, u + cw, v, c}, {x + cw * sc, y + ch * sc, u + cw, v + ch, c}, {x, y, u, v, c}, {x + cw * sc, y + ch * sc, u + cw, v + ch, c}, {x, y + ch * sc, u, v + ch, c} }; ui.insert(ui.end(), q, q + 6); }
            x += R->fontAdv * sc; }
    }
    void textf(float x, float y, float sc, u32 c, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); text(x, y, b, sc, c); }
    void icon(float cx, float cy, float s, int t) {
        u32 rgb = BI[t].rgb; float k = 0.866f;
        tri(cx, cy - s, cx + k * s, cy - s * 0.5f, cx, cy, rgba(rgb, 1, 1.15f)); tri(cx, cy - s, cx, cy, cx - k * s, cy - s * 0.5f, rgba(rgb, 1, 1.15f));
        tri(cx - k * s, cy - s * 0.5f, cx, cy, cx, cy + s, rgba(rgb, 1, 0.8f)); tri(cx - k * s, cy - s * 0.5f, cx, cy + s, cx - k * s, cy + s * 0.5f, rgba(rgb, 1, 0.8f));
        tri(cx, cy, cx + k * s, cy - s * 0.5f, cx + k * s, cy + s * 0.5f, rgba(rgb, 1, 0.58f)); tri(cx, cy, cx + k * s, cy + s * 0.5f, cx, cy + s, rgba(rgb, 1, 0.58f));
        if (BI[t].glow || t == I_ICHOR) { float g = 0.25f + pulse * 0.3f; quad(cx - 2, cy - 2, 4, 4, rgba(0xffffff, g)); }
    }
    void bar(float x, float y, float w_, float h, float f, u32 col, const char* label, float S) {
        quad(x - 2 * S, y - 2 * S, w_ + 4 * S, h + 4 * S, rgba(0x100002, 0.85f)); quad(x, y, w_ * clampf(f, 0, 1), h, col);
        for (int i = 1; i < 10; i++) quad(x + w_ * i / 10.0f, y, 1.5f * S, h, rgba(0x000000, 0.35f));
        quad(x, y, w_ * clampf(f, 0, 1), h * 0.3f, rgba(0xffffff, 0.18f)); text(x + 6 * S, y - 1 * S, label, S * 0.68f, rgba(0xffffff));
    }
    void hud(float W, float H) {
        float S = tmax(0.5f, H / 1080.0f), sc = S; float cx = W * 0.5f, cy = H * 0.5f;
        // atmosphere over everything
        if (tint[3] > 0.005f) quad(0, 0, W, H, rgba(((u32)(tint[0] * 255) << 16) | ((u32)(tint[1] * 255) << 8) | (u32)(tint[2] * 255), tint[3]));
        if (headIn) quad(0, 0, W, H, liqType == BILE ? rgba(0x3a5a08, 0.6f) : rgba(0x500006, 0.62f));
        if (fever > 0.01f) quad(0, 0, W, H, rgba(0xff2000, fever * (0.06f + pulse * 0.05f)));
        vignette(W, H, 0x120002, 0.55f + pulse * 0.2f + (1 - hp / 100.0f) * 0.4f + fever * 0.2f, 0.62f - pulse * 0.04f);
        if (swallow > 0.01f) vignette(W, H, 0x3a0208, swallow * 0.95f, 0.42f - 0.16f * sinf(time * 5));
        if (hp < 35 && !dead) vignette(W, H, 0x900000, (1 - hp / 35.0f) * (0.4f + pulse * 0.4f), 0.5f);
        if (hurtT > 0) quad(0, 0, W, H, rgba(0xa00000, hurtT * 0.6f));
        for (size_t i = 0; i < blots.size(); i++) { Blot& b = blots[i]; float a = tmin(1.0f, b.life * 0.5f) * 0.85f; blob(b.x * W, b.y * H, b.r * H, rgba(b.rgb, a), (int)i * 7 + 3); blob(b.x * W, b.y * H + b.r * H * 0.8f, b.r * H * 0.35f, rgba(b.rgb, a), (int)i * 7 + 5); quad(b.x * W - b.r * H * 0.12f, b.y * H, b.r * H * 0.24f, b.r * H * 1.6f, rgba(b.rgb, a * 0.8f)); }
        if (sick > 40 && !dead) vignette(W, H, 0x5a6a10, (sick - 40) / 60 * (0.5f + 0.2f * sinf(time * 2.3f)), 0.35f);
        if (won && wonT < 3) quad(0, 0, W, H, rgba(0xffe0f0, (1 - wonT / 3) * 0.8f));
        if (dead) {
            quad(0, 0, W, H, rgba(0x200000, tmin(0.85f, deathT * 0.5f)));
            const char* s = "YOU WERE DIGESTED"; text(cx - textW(s, sc * 1.6f) * 0.5f, cy - 60 * S, s, sc * 1.6f, rgba(0xff3030, tmin(1.0f, deathT)));
            if (!toasts.empty()) { const char* r = toasts.back().s; text(cx - textW(r, sc * 0.7f) * 0.5f, cy + 10 * S, r, sc * 0.7f, rgba(0xffb0b0, tmin(1.0f, deathT))); }
            return;
        }
        hudHorror(W, H, S); hudDread(W, H, S); if (birth > 0) return;
        // crosshair
        u32 chc = tgtMob >= 0 ? rgba(0xff4040, 0.9f) : rgba(0xffffff, 0.8f); quad(cx - 9 * S, cy - 1.5f * S, 18 * S, 3 * S, chc); quad(cx - 1.5f * S, cy - 9 * S, 3 * S, 18 * S, chc);
        // what you're looking at
        if (!craftOpen) {
            char b[220] = ""; u32 col = 0xffe0e0ff;
            if (tgtMob >= 0) { Mob& m = mobs[tgtMob]; snprintf(b, sizeof b, "%s", MI[m.type].name); col = m.type == M_MEATLING ? rgba(0xffd0a0) : rgba(0xff7070);
                float bw = 160 * S; quad(cx - bw * 0.5f, cy + 60 * S, bw, 8 * S, rgba(0x200000, 0.8f)); quad(cx - bw * 0.5f, cy + 60 * S, bw * clampf(m.hp / (MI[m.type].hp * (1 + fever * 0.5f)), 0, 1), 8 * S, rgba(0xd01010)); }
            else if (tgtCreature >= 0) { Creature& c = cr[tgtCreature]; const char* st = "idle";
                if (c.type == C_GNAWER) st = c.state == 2 ? "chewing" : (c.state == 1 ? "crawling to meat" : "looking for meat");
                if (c.type == C_HAULER) st = c.state == 2 ? "delivering" : (c.state == 1 ? "fetching" : "waiting");
                if (c.type == C_BROODER) st = "brooding"; if (c.type == C_GUARDIAN) st = "on guard"; if (c.type == C_GLOWWORM) st = "following you";
                if (c.type == C_DIGESTER) st = c.state == 2 ? "digesting" : (c.state == 1 ? "going to a bladder" : "hungry (needs 6 raw meat in a bladder)");
                snprintf(b, sizeof b, "%s Lv%d - %s   hp %d/%d", CNAME[c.type], c.level, st, (int)c.hp, (int)maxHp(c)); col = rgba(0x90ff90);
                const char* h = c.level < 3 ? "RMB feed Ichor to grow   hold LMB to dismantle" : "fully grown   hold LMB to dismantle"; text(cx - textW(h, sc * 0.6f) * 0.5f, cy + 56 * S, h, sc * 0.6f, rgba(0xc0c0c0)); }
            else if (haveTarget) { int bt = w.get(tgt[0], tgt[1], tgt[2]);
                if (bt == BLADDER) { Bladder* bl = bladderAt(tgt[0], tgt[1], tgt[2]); int n = bl ? bl->total() : 0; int o = snprintf(b, sizeof b, "Bladder: %d inside", n);
                    if (bl) for (int t = 1; t < I_COUNT && o < 200; t++) if (bl->c[t]) o += snprintf(b + o, sizeof b - o, "  %s %d", BI[t].name, bl->c[t]);
                    const char* h = "RMB take all   SHIFT+RMB feed raw meat"; text(cx - textW(h, sc * 0.6f) * 0.5f, cy + 56 * S, h, sc * 0.6f, rgba(0xc0c0c0)); }
                else { snprintf(b, sizeof b, "%s", BI[bt].name); if (bt == GOB) { const char* h = "RMB feed it raw meat   don't stand on it"; text(cx - textW(h, sc * 0.6f) * 0.5f, cy + 56 * S, h, sc * 0.6f, rgba(0xc0c0c0)); } } }
            if (b[0]) text(cx - textW(b, sc * 0.75f) * 0.5f, cy + 28 * S, b, sc * 0.75f, col);
        }
        // hotbar
        int list[I_COUNT]; int n = ownedPlaceables(list); float slot = 60 * S, gap = 5 * S, bw = n * (slot + gap) - gap, bx = cx - bw * 0.5f, by = H - slot - 18 * S;
        for (int i = 0; i < n; i++) { float x = bx + i * (slot + gap); bool sel = list[i] == selType; quad(x, by, slot, slot, rgba(sel ? 0x902030 : 0x200608, 0.78f)); if (sel) { quad(x, by, slot, 3 * S, rgba(0xffc0c0)); quad(x, by + slot - 3 * S, slot, 3 * S, rgba(0xffc0c0)); }
            icon(x + slot * 0.5f, by + slot * 0.45f, slot * 0.3f, list[i]); char c[16]; snprintf(c, sizeof c, "%d", inv[list[i]]); text(x + slot - textW(c, sc * 0.55f) - 4 * S, by + slot - 20 * S, c, sc * 0.55f, rgba(0xffffff));
            if (i < 9) { char k[4]; snprintf(k, sizeof k, "%d", i + 1); text(x + 4 * S, by + 2 * S, k, sc * 0.45f, rgba(0xc08080)); } }
        if (selType && inv[selType] > 0) { const char* nm = BI[selType].name; text(cx - textW(nm, sc * 0.7f) * 0.5f, by - 30 * S, nm, sc * 0.7f, rgba(0xffe0e0)); }
        // health and gut
        float bwid = 300 * S, bxx = 20 * S, byy = H - 92 * S;
        bar(bxx, byy, bwid, 22 * S, hp / 100.0f, rgba(hp < 30 ? (pulse > 0.5f ? 0xff2020 : 0xa00000) : 0xc01020), "health", S);
        bar(bxx, byy + 34 * S, bwid, 22 * S, food / 100.0f, rgba(food < 20 ? 0xc06010 : 0xd0a030), food < 20 ? "gut   starving, E to eat" : "gut   E to eat", S);
        { int wp_ = weapon(); textf(bxx, byy - 30 * S, sc * 0.55f, rgba(0xd0c0b0), "%s%s   Ichor %d%s%s", wp_ ? BI[wp_].name : "Bare hands", inv[I_JAW] ? " + Jaw Pick" : "", inv[I_ICHOR], stage() == 3 ? "   changed: fingers, eye, mouth" : stage() == 2 ? "   changed: fingers, eye" : stage() ? "   changed: fingers" : "",sick > 75 ? "   ABOUT TO PUKE" : sick > 40 ? "   queasy" : ""); }
        // title and status
        text(16 * S, 12 * S, "JOHNJOHN: MEATWORLD", sc * 0.85f, rgba(0xff7080));
        int counts[C_COUNT] = { 0 }; for (auto& c : cr) counts[c.type]++;
        textf(16 * S, 44 * S, sc * 0.5f, rgba(0xd0a0a0), "gnawer %d  hauler %d  brooder %d  digester %d  guardian %d  glowworm %d", counts[0], counts[1], counts[2], counts[3], counts[4], counts[5]);
        textf(16 * S, 64 * S, sc * 0.5f, rgba(0x907070), "%s  x %d y %d z %d  %s%s%s", placeName(), ifloor(pos.x), ifloor(pos.y), ifloor(pos.z), fly ? "FLYING " : "", fever > 0.3f ? "FEVER " : "", rainAmt > 0.3f ? "BLOOD RAIN" : "");
        if (saveT > 0) text(W - textW("saved", sc * 0.6f) - 16 * S, H - 40 * S, "saved", sc * 0.6f, rgba(0xa0ffa0, tmin(1.0f, saveT)));
        float ty = 96 * S; for (auto& t : toasts) { float a = tmin(1.0f, t.t); text(16 * S, ty, t.s, sc * 0.58f, (t.col & 0xffffff) | (u32)(a * 255) << 24); ty += 24 * S; }
        // the flesh wants
        { float pw = 520 * S, px = W - pw - 16 * S, py = 12 * S; quad(px, py, pw, 76 * S, rgba(0x1a0306, 0.7f)); quad(px, py, 4 * S, 76 * S, rgba(objFlash > 0 ? 0xffff80 : 0xa02030));
          char hdr[64]; snprintf(hdr, sizeof hdr, "THE FLESH WANTS  (%d/%d)", tmin(objIdx + 1, NOBJ), NOBJ); text(px + 14 * S, py + 6 * S, hdr, sc * 0.55f, rgba(0xff9090, 0.7f + pulse * 0.3f));
          text(px + 14 * S, py + 38 * S, lie() ? lie() : objIdx < NOBJ ? OBJ[objIdx].text : "Nothing. It is sated. Build what you like.", sc * 0.55f, objFlash > 0 ? rgba(0xffff90) : rgba(0xffe0e0)); }
        for (auto& m : mobs) if (m.alive && m.type == M_MOTHER && m.roared) { float mw = 620 * S; quad(cx - mw * 0.5f - 3 * S, 100 * S, mw + 6 * S, 22 * S, rgba(0x100002, 0.85f)); quad(cx - mw * 0.5f, 103 * S, mw * clampf(m.hp / MI[M_MOTHER].hp, 0, 1), 16 * S, rgba(0xb01020)); text(cx - textW("THE MOTHER", sc * 0.8f) * 0.5f, 126 * S, "THE MOTHER", sc * 0.8f, rgba(0xffb0a0)); }
        if (tgtEye >= 0 && !craftOpen) { const char* s = "Great Eye"; text(cx - textW(s, sc * 0.75f) * 0.5f, cy + 28 * S, s, sc * 0.75f, rgba(0xffe0e0)); float bw2 = 200 * S; quad(cx - bw2 * 0.5f, cy + 60 * S, bw2, 8 * S, rgba(0x200000, 0.8f)); quad(cx - bw2 * 0.5f, cy + 60 * S, bw2 * clampf(eyesNear[tgtEye].hp / 90, 0, 1), 8 * S, rgba(0xd01010)); }
        if (biomeT > 0) { const char* s = placeName(); float a = tmin(1.0f, biomeT) * tmin(1.0f, (4 - biomeT) * 2); text(cx - textW(s, sc * 1.3f) * 0.5f, H * 0.22f, s, sc * 1.3f, rgba(0xffd0c0, a)); }
        if (won) { const char* s = "THE SOVEREIGN BRAIN DREAMS"; text(cx - textW(s, sc * 1.1f) * 0.5f, 110 * S, s, sc * 1.1f, rgba(0xffb0d0, 0.6f + 0.4f * pulse)); }

        if (craftOpen) {
            float pw = 1040 * S, rh = 58 * S, ph = (NRECIPES + 1) * rh + 60 * S, px = cx - pw * 0.5f, py = cy - ph * 0.5f - 40 * S;
            quad(px, py, pw, ph, rgba(0x1a0306, 0.93f)); quad(px, py, pw, 4 * S, rgba(0xa02030));
            text(px + 20 * S, py + 12 * S, "FLESHCRAFT   click to craft, shift+click for 5, TAB to close", sc * 0.7f, rgba(0xffc0c0));
            craftHover = -1;
            for (int i = 0; i < NRECIPES; i++) {
                const Recipe& r = RECIPES[i]; float y = py + 52 * S + i * rh; bool can = true; for (int j = 0; j < 4; j++) if (r.inN[j] && inv[r.in[j]] < r.inN[j]) can = false;
                bool hov = in->mx >= px && in->mx < px + pw && in->my >= y && in->my < y + rh - 4 * S; if (hov) craftHover = i;
                quad(px + 10 * S, y, pw - 20 * S, rh - 5 * S, rgba(hov ? 0x60202a : 0x2a0a0e, 0.9f));
                icon(px + 45 * S, y + rh * 0.45f, 18 * S, r.out);
                textf(px + 80 * S, y + 3 * S, sc * 0.68f, can ? rgba(0xffffff) : rgba(0x908080), "%d x %s", r.outN, BI[r.out].name);
                text(px + 80 * S, y + 30 * S, r.note, sc * 0.5f, rgba(0xb09090));
                float x = px + 600 * S;
                for (int j = 0; j < 4; j++) if (r.inN[j]) { int t = r.in[j]; bool ok = inv[t] >= r.inN[j]; icon(x + 12 * S, y + rh * 0.42f, 11 * S, t); char b[40]; snprintf(b, sizeof b, "%d/%d", inv[t], r.inN[j]); text(x + 28 * S, y + 4 * S, b, sc * 0.52f, ok ? rgba(0x90ff90) : rgba(0xff7070)); text(x + 28 * S, y + 28 * S, BI[t].name, sc * 0.42f, rgba(0xa08080)); x += 105 * S; }
            }
            text(px + 20 * S, py + ph - 36 * S, "Creatures: a Heart on 2 Muscle / Bone / Fat / Stomach / Teeth / Pus.  Right click a creature with Ichor to grow it.", sc * 0.47f, rgba(0xd0a0a0));
            float ix = px, iy = py + ph + 8 * S; float x = ix;
            for (int t = 1; t < I_COUNT; t++) if (inv[t]) { char b[40]; snprintf(b, sizeof b, "%s %d", BI[t].name, inv[t]); float tw = textW(b, sc * 0.5f) + 38 * S; if (x + tw > px + pw) { x = ix; iy += 32 * S; } quad(x, iy, tw - 6 * S, 28 * S, rgba(0x1a0306, 0.85f)); icon(x + 15 * S, iy + 14 * S, 8 * S, t); text(x + 30 * S, iy + 2 * S, b, sc * 0.5f, rgba(0xffe0e0)); x += tw; }
            if (in->lmbHit && craftHover >= 0) craft(craftHover, in->key[VK_SHIFT] ? 5 : 1);
        }
        if (helpOpen) {
            const char* L[] = {
                "WASD move   SPACE jump/swim   SHIFT sprint   F fly toggle (CTRL down)   E eat",
                "LEFT MOUSE (hold) chew a block, bite a monster, or dismantle a creature",
                "RIGHT MOUSE place block   on a creature: feed it Ichor   WHEEL / 1-9 pick block",
                "RIGHT MOUSE on a Bladder: take everything   SHIFT+RIGHT: feed raw meat in",
                "TAB fleshcraft   F5 save   F12 screenshot   ESC release mouse",
                "",
                "CREATURES: stack 2 body blocks, put a Heart on top.",
                "  2 Muscle  -> Gnawer     quarries a pit around where it was born",
                "  2 Bone    -> Hauler     picks up loose drops and fills the nearest Bladder",
                "  2 Fat     -> Brooder    lays Blood, Fat, Marrow and Liver",
                "  2 Stomach -> Digester   eats 6 raw meat from a Bladder, leaves Ichor",
                "  2 Teeth   -> Guardian   bites monsters near its home",
                "  2 Pus     -> Glowworm   follows you, lights the dark, pulls drops to you",
                "",
                "SURVIVE: eat (E) to keep your gut full. Bile burns. Falls splatter.",
                "Ticks hop out of the dark, Leeches swim in blood, Maws come with the fever, Draggers never stop crawling.",
                "Raw food makes you queasy until you puke. V pukes on purpose: it burns whatever is in front of you.",
                "Gobs are mouths in the ground. Feed one 4 raw meat and it burps up something good.",
                "Craft a Womb to be reborn at it.  Craft a Bone Club, then a Tooth Spear.",
                "",
                "THE DEPTHS: jump down a Gullet and it swallows you. SPACE climbs hanging Sinew back out.",
                "Eggs hatch when you come close. Boils burst underfoot and throw you. The Mother sits near the bottom of every Gullet.",
                "Things grow in your arm. They drain you until you squeeze them out with G. Stay out from under the Colossus.",
                "Raw meat CHANGES your arm: it digs faster, then sees, then bites. Arms in the ground grab you: tear them out.",
                "Something wears your face. It only moves when you look away. Hit it and it stops pretending.",
                "In a fever the sky opens its eye. Hold still, or get under a roof. If you find a house, sit down and eat (E).",
            };
            int nl = sizeof L / sizeof L[0]; float pw = 1350 * S, ph = nl * 30 * S + 40 * S, px = cx - pw * 0.5f, py = cy - ph * 0.5f;
            quad(px, py, pw, ph, rgba(0x0a0203, 0.93f)); for (int i = 0; i < nl; i++) text(px + 24 * S, py + 20 * S + i * 30 * S, L[i], sc * 0.58f, rgba(i >= 6 ? 0xffd0a0 : 0xffe0e0));
        }
        if (!in->captured && !craftOpen) { const char* s = "PAUSED - click to play.   CTRL+N new world"; text(cx - textW(s, sc) * 0.5f, cy - 80 * S, s, sc, rgba(0xffffff)); }
    }
};
