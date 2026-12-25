#pragma once
#include "data.h"
// The simulation. Fixed 60 steps a second, no drawing, no window: the self-test plays it headless.

enum { SFX_POP, SFX_TINK, SFX_CLAY, SFX_MINNOW, SFX_WHALE, SFX_SCREAM, SFX_HORN, SFX_VANISH, SFX_INHALE, SFX_SKIN, SFX_BOSSDIE, SFX_LEAK, SFX_LOSE, SFX_WIN,
       SFX_DART, SFX_TACKS, SFX_RANG, SFX_CANNON, SFX_BOOM, SFX_SNOW, SFX_SAP, SFX_SNIPE, SFX_BOAT, SFX_PLANE, SFX_MAGIC, SFX_ZAP, SFX_FIRE, SFX_SPIKES, SFX_LASER, SFX_STOMP, SFX_SLING,
       SFX_CRY, SFX_RALLY, SFX_LEVEL, SFX_PLACE, SFX_UPGRADE, SFX_SELL, SFX_CLICK, SFX_NO, SFX_START, SFX_ROUND,
       SFX_SHOCK, SFX_PUFF, SFX_BUBBLE, SFX_HEAL, SFX_FUSE, SFX_GOLD, SFX_BURST, SFX_RAGE, SFX_CHAIN, SFX_CURSE, SFX_DIVE, SFX_DIG, SFX_BREATH, SFX_LEGEND, SFX_KNOT, SFX_HOUND, SFX_SOULS, SFX_HOOK, SFX_FIFTH, SFX_HORROR, SFX_UNLOCK, SFX_TOLL,
       SFX_COIN, SFX_AXE, SFX_TICK, SFX_ASH, SFX_VIGIL, SFX_DEBT, SFX_DROP, SFX_CLOCK, SFX_GLASS, SFX_COFFIN, SFX_GATE, SFX_OMEN, SFX_BELL, SFX_GULP, SFX_ROT, SFX_SLEEP, SFX_PIPE, SFX_HOP, SFX_BRICK, SFX_WARD, SFX_COUNT };
static void (*g_sfx)(int id, float x, float pitch) = 0;
static void snd(int id, float x = 500, float pitch = 1) { if (g_sfx) g_sfx(id, x, pitch); }
static bool g_headless = false;

static const float DT = 1 / 60.0f;
struct St {  // what a tower can do right now, after upgrades and neighbors
    float range = 0, rate = 1, dmg = 1, speed = 700, r = 5, blast = 0, stun = 0, slow = 1, slowT = 0, dot = 0, dotT = 0, badd = 0, bmul = 1, vuln = 0;
    int pierce = 1, shots = 1, dt = DT_SHARP; bool sight = false, blimpSlow = false;
    float income = 0, interest = 0, cap = 0, auraRate = 1, auraRange = 1, discount = 1; int auraDmg = 0, lives = 0; bool auraSight = false, auraAny = false;
    float quick = 1, plus = 0; bool any = false;  // what the best Drum Kits in reach give: for attacks with their own damage, type or timer
    // what the third paths, fifth upgrades and mission towers added. burn: damage per tick for 3 s. knock, kbig, kboss: pixels dragged back.
    float burn = 0, knock = 0, kbig = 0, kboss = 0, exec = 0, pct = 0, pcap = 0, pay = 0, mul = 1, bulk = 1, back = 0.7f, auraBeast = 0, auraPierce = 1; int jumps = 0; bool strip = false;
    float hold = 0; int stops = 0;  // Lychgate: how much its gate holds and whom (1 beasts, 2 bosses too). Passing Bell: seconds without a shroud
};
struct Lock { uint32_t id; float heat, x, y; bool leaving; };  // Omen Aye-Aye: whom a finger points at and for how long already. Marsh Maw: a full throat, heat is the chewing left
struct Tower { int type = 0, up[3] = {0, 0, 0}, tgt = 0, lv = 1; float heat = 0, cd4 = 0; bool horror = false; int fed = 0; float x = 0, y = 0, cd = 0, cd2 = 0, cd3 = 0, ang = -PI / 2, kick = 0, stun = 0, shockCd = 0, curse = 0, curseCd = 0, hushCd = 0, orb = 0, px = 0, py = 0, xp = 0; St s; long long pops = 0; int spent = 0; bool alive = true; bool buffed = false, legend = false;
    std::vector<Lock> locks; float pace = DT, wakeT = 0, wakeBy = 1; bool awake = false, asleep = false; int age = 0; long long mark = 0; };  // pace: time that passes for it in one step. wake: called to arms by a bell. awake: a bell keeps it up. age: rounds stood. mark: pops when the round began
struct Balloon { int type, mods, maxType, grown; float hp, maxHp, s, x, y, spd; int path; float stunT, slowT, slow, glueT, glue, dot, dotT, dotCd, vuln, vulnT, regT, wob, t; uint32_t id; bool dead, hidden; float hidT; int seg; float bcd; int dotSrc; float jit; float stunCd;
    float cloakT, dashT; bool bub, lit, shut; int cnt;  // in smoke, fuse burning, in a bubble, fuse already lit, in the shell, balloons dropped so far
    float ward, hopT; bool hurry;  // Hexguard: what its shield still soaks up. Grave Flea: time left in the air. Near a Grave Piper
    float rageT, mv, pull, lx, ly; bool linked, dragged, shade; float drag, hookCd, pay; float bareT, gateCd, gateS; int hauls, gated, fam; };  // hauls: how often it was thrown back. gated: how many gates it has got past already. fam: which family it belongs to, see G.owes. bareT: no shroud hides it. gateCd: no gate stops it. gateS: where the gate it leans on stands, 0 if none. drag: still being pulled back this far; pay: extra money while it is sticky. enraged; speed it really moved at, speed of the chained one in front and where that is
static bool isCamo(const Balloon& b) { return b.bareT <= 0 && ((b.mods & MOD_CAMO) || b.cloakT > 0); }
enum { PK_DART, PK_TACK, PK_BLADE, PK_RANG, PK_ORBIT, PK_SHELL, PK_BOMBLET, PK_SAP, PK_PELLET, PK_TORPEDO, PK_PIN, PK_ROCKET, PK_BOLT, PK_FIREBALL, PK_FLAME, PK_SPIKES, PK_WALL, PK_BULLET, PK_LASER, PK_NUT, PK_DROP, PK_HOUND, PK_GHOST, PK_COIN, PK_AXE, PK_GATE };
struct Proj { int kind; float x, y, vx, vy, life, life0, r, home; int src; St s; int pierce; float a, b, ox, oy; bool sight, blimpOnly; uint32_t hit[64]; int nh; bool dead; };
struct Fx { int kind; float x, y, vx, vy, t, life, a; Col c; char txt[16]; };
enum { FX_POP, FX_BIT, FX_BOOM, FX_TEXT, FX_RING, FX_SNOW, FX_TRACER, FX_BOLT, FX_TINK, FX_SPLAT, FX_PUFF, FX_HOOK, FX_AXE, FX_TOLL };

struct Burst { float x, y, t; int src; };  // a bloated balloon that is about to go off
struct PathLine { std::vector<float> x, y; float len = 0; static constexpr float STEP = 4; };
struct Game {
    int map = 0, diff = 0, round = 0; double cash = 650; int lives = 100, livesMax = 100; bool active = false, over = false, won = false, wonShown = false;
    std::vector<Tower> tw; std::vector<Balloon> b, born; std::vector<Burst> bursts;std::vector<Proj> pr; std::vector<Fx> fx; std::vector<Spawn> q; size_t qi = 0; float rt = 0; PathLine path[2]; int nPath = 1; uint32_t ids = 1; Rng rng;
    float cdCry = 0, cdRally = 0, rallyT = 0; long long pops = 0; double earned = 0; int lastLeak = 0; float time = 0, bannerT = 0, shake = 0, leakT = 0; int spawnAlt = 0; double lastIncome = 0;
    double dmgBy[T_COUNT] = {}; int mission = -1; bool jars = false, gates = false; float bulk = 1, back = 0.7f;
    uint32_t vows = 0, draw = 0;  // what was sworn before this game, and which towers the lots gave
    double xpGain = 0;  // what the troop has earned in this game, for the last screen
    int took[B_COUNT] = {}, debtRound = -1;  // lives lost this round, by what took them. The round Penny last collected in
    std::vector<int> owes;  // for each family of balloons, how many lives it can still take: what the first of them would have taken whole
    int hero = -1; float vigilT = 0, massT = 0, robT = 0, markT = 0;  // which hero this game has, -1 until one is placed, and how long the abilities of the others still last
};
static Game G;

// ---------------------------------------------------------------- what missions have unlocked, and what the mission being played changes
static uint32_t g_unl = 0;  // one bit per finished mission. The tests play with it empty and with it full.
static bool unlocked(int u) { return g_unl >> u & 1; }
static bool thirdOpen(int t) { return t != T_HERO && unlocked(t <= T_SNIPER ? UN_THIRD_A : UN_THIRD_B); }
static int g_bones = 0, g_relic[NRELIC] = {}; static uint32_t g_own = STARTERS; static double g_txp[T_COUNT] = {}, g_troop = 0;  // bones to spend, relics bought, towers bought, XP of each kind, XP of the whole troop
static bool lent() { return G.mission >= 0; }  // a mission lends the whole troop, so it plays the same for everyone
static int troopLevel() { int n = 1; while (n < MAXLEVEL && g_troop >= troopNeed(n + 1)) n++; return n; }
static int towerRank(int t) { int n = 1; while (n < NRANK && g_txp[t] >= RANK_XP[n]) n++; return n; }
static bool rankAtLeast(int t, int n) { return lent() || towerRank(t) >= n; }
static int fullTier(int t) { return unlocked(t <= T_SNIPER ? UN_FIVE_A : UN_FIVE_B) ? 5 : 4; }  // as deep as this kind could ever go so far
static int topTier(int t) { return lent() ? fullTier(t) : tmin(towerRank(t), fullTier(t)); }
static int towerMission(int t) { return t == T_HOUND ? UN_HOUND : t == T_JAR ? UN_JAR : t == T_HOOK ? UN_HOOK : t == T_GATE ? UN_GATE : t == T_BELL ? UN_BELL : -1; }
static int g_heroPick = H_MARROW;  // the one picked last. It counts until the game has a hero of its own.
static bool heroOpen(int k) { return lent() || troopLevel() >= HE[k].level; }
static bool towerOpen(int t) { return towerMission(t) >= 0 ? unlocked(towerMission(t)) : t == T_HERO ? heroOpen(H_MARROW) : lent() || (g_own >> t & 1); }
static bool relicsWork() { return G.mission < 0 && G.diff < NDIFF - 1; }  // never on the last difficulty
static int relic(int r) { return relicsWork() ? g_relic[r] * RELIC[r].by : 0; }
static int heroKind() { return G.hero >= 0 ? G.hero : heroOpen(g_heroPick) ? g_heroPick : H_MARROW; }
static int baseCost(int t) { return t == T_HERO ? HE[heroKind()].cost : TD[t].cost; }
// Vows. g_vows is what the player has picked for the next game, G.vows what this one is played with.
static uint32_t g_vows = 0, g_drawSeed = 1;
static bool vow(int v) { return G.vows >> v & 1; }
static int vowPct(uint32_t m) { int p = 0; for (int v = 0; v < NVOW; v++) if (m >> v & 1) p += VOW[v].pct; return tmax(p, -60); }
static int vowCount(uint32_t m) { int n = 0; for (int v = 0; v < NVOW; v++) n += m >> v & 1; return n; }
static bool vowMercy(uint32_t m) { for (int v = 0; v < NVOW; v++) if ((m >> v & 1) && VOW[v].pct < 0) return true; return false; }
static bool kindBanned(uint32_t vows, int t) { if (t == T_HERO) return vows >> V_ALONE & 1; const bool mach = MACHINES >> t & 1; return mach ? vows >> V_FLESH & 1 : vows >> V_IRON & 1; }
static bool vowBans(int t) { return kindBanned(G.vows, t) || (vow(V_LOTS) && t != T_HERO && !(G.draw >> t & 1)); }
static double roundXp(int round) { return (10 + 2. * round) * (lent() ? 2.f : DIFF_XP[G.diff]) * (100 + vowPct(G.vows)) / 100 * (100 + relic(R_BOOKS)) / 100; }  // missions are short, so their rounds count double
struct News { int tower, n; };  // a tower kind that reached rank n, or with tower -1 the troop that reached level n
static std::vector<News> g_news;
static void grantXp() {
    const double x = roundXp(G.round); double in[T_COUNT] = {}, all = 0; const int lv = troopLevel(); G.xpGain += x;
    for (auto& t : G.tw) if (t.alive && t.type != T_HERO) { in[t.type] += t.spent; all += t.spent; }
    if (all > 0) for (int t = 0; t < T_COUNT; t++) if (in[t] > 0) { const int r = towerRank(t); g_txp[t] = tmin(g_txp[t] + x * (100 + lv) / 100 * in[t] / all, 1e9); if (!g_headless) for (int n = r + 1; n <= towerRank(t); n++) if (n < NRANK || unlocked(UN_HORROR)) g_news.push_back({t, n}); }
    g_troop = tmin(g_troop + x, 1e9); if (!g_headless) for (int n = lv + 1; n <= troopLevel(); n++) g_news.push_back({-1, n});
}
static bool towerAllowed(int t) { return towerOpen(t) && !(G.mission >= 0 && (MI[G.mission].ban >> t & 1)) && !vowBans(t); }
static bool misFlag(int f) { return G.mission >= 0 && (MI[G.mission].flags & f); }
static int doneIn(int from, int to) { int n = 0; for (int i = from; i < to; i++) n += unlocked(i); return n; }
static int misDone() { return doneIn(0, UNMIS); }  // only the ones that unlock something open each other
static bool missionsOpen() { return troopLevel() >= MISSION_LEVEL || g_unl; }
static bool misOpen(int i) { return missionsOpen() && (i >= UNMIS || i < 2 + misDone()); }  // two to choose from at first, and every one you finish opens another. The Lost Causes are all open: there is nothing behind them
static int maxTowers() { return G.mission >= 0 ? MI[G.mission].maxTowers : vow(V_SMALL) ? 10 : 0; }  // 0: no limit
static bool roomLeft() { if (!maxTowers()) return true; int n = 0; for (auto& t : G.tw) n += t.alive; return n < maxTowers(); }
static bool oneTaken(int type) { if (vow(V_ONE)) for (auto& t : G.tw) if (t.alive && t.type == type) return true; return false; }
static int tierCap(int t) { return misFlag(MF_BLUNT) ? tmin(2, topTier(t)) : vow(V_STUNT) ? tmin(3, topTier(t)) : topTier(t); }
static float costMul() { return DD[G.diff].cost * (vow(V_INFLATE) ? 1 + 0.02f * G.round : 1) * (1 - relic(R_SCALES) * 0.01f); }

static bool lvl(const Tower& t, int p, int n) { return t.up[p] >= n; }

// ---------------------------------------------------------------- paths
static void buildPaths() {
    const MapDef& m = MD[G.map]; G.nPath = m.nPath;
    for (int k = 0; k < m.nPath; k++) {
        std::vector<float> px, py; const std::vector<float>& P = m.path[k]; int n = (int)P.size() / 2;
        if (m.smooth) {
            for (int i = 0; i + 1 < n; i++) for (int j = 0; j < 24; j++) {
                float t = j / 24.0f, q[2];
                for (int c = 0; c < 2; c++) {
                    float a = P[tmax(i - 1, 0) * 2 + c], b = P[i * 2 + c], d = P[(i + 1) * 2 + c], e = P[tmin(i + 2, n - 1) * 2 + c];
                    q[c] = 0.5f * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t * t * t);
                }
                px.push_back(q[0]); py.push_back(q[1]);
            }
        } else {  // straight streets with rounded corners
            const float R0 = 34;
            for (int i = 0; i + 1 < n; i++) {
                float x = P[i * 2], y = P[i * 2 + 1];
                if (i == 0) { px.push_back(x); py.push_back(y); continue; }
                float ax = P[i * 2 - 2] - x, ay = P[i * 2 - 1] - y, bx = P[i * 2 + 2] - x, by = P[i * 2 + 3] - y, la = sqrtf(len2(ax, ay)), lb = sqrtf(len2(bx, by));
                for (int j = 0; j <= 10; j++) {
                    float t = j / 10.0f, u = 1 - t, sx = x + ax / la * R0, sy = y + ay / la * R0, ex = x + bx / lb * R0, ey = y + by / lb * R0;
                    px.push_back(u * u * sx + 2 * u * t * x + t * t * ex); py.push_back(u * u * sy + 2 * u * t * y + t * t * ey);
                }
            }
        }
        px.push_back(P[n * 2 - 2]); py.push_back(P[n * 2 - 1]);
        PathLine& o = G.path[k]; o.x.clear(); o.y.clear(); float acc = 0, want = 0; o.len = 0;
        for (size_t i = 0; i + 1 < px.size(); i++) {
            float dx = px[i + 1] - px[i], dy = py[i + 1] - py[i], L = sqrtf(len2(dx, dy)); if (L < 1e-4f) continue;
            while (want <= acc + L) { float t = (want - acc) / L; o.x.push_back(px[i] + dx * t); o.y.push_back(py[i] + dy * t); want += PathLine::STEP; }
            acc += L;
        }
        o.x.push_back(px.back()); o.y.push_back(py.back()); o.len = (o.x.size() - 1) * PathLine::STEP;
    }
}
static void pathAt(int k, float s, float& x, float& y) {
    const PathLine& p = G.path[k]; float f = tclamp(s / PathLine::STEP, 0.f, (float)p.x.size() - 1.001f); int i = (int)f; f -= i;
    x = lerpf(p.x[i], p.x[i + 1], f); y = lerpf(p.y[i], p.y[i + 1], f);
}
static const float PATH_HW = 22;  // half width of the road
static float distToPath(float x, float y) {
    float best = 1e9f;
    for (int k = 0; k < G.nPath; k++) for (size_t i = 0; i < G.path[k].x.size(); i += 2) best = tmin(best, len2(G.path[k].x[i] - x, G.path[k].y[i] - y));
    return sqrtf(best);
}
static bool inBlob(const Blob& b, float x, float y, float grow) {
    if (b.kind == 0) return len2(x - b.x, y - b.y) < (b.a + grow) * (b.a + grow) && b.a + grow > 0;
    if (b.kind == 2) { float qx = tmax(fabsf(x - b.x) - b.a + 84, 0.f), qy = tmax(fabsf(y - b.y) - b.b + 84, 0.f); return sqrtf(len2(qx, qy)) - 84 < grow; }  // round corners, as drawn
    return fabsf(x - b.x) < b.a + grow && fabsf(y - b.y) < b.b + grow;
}
static bool canPlace(int type, float x, float y) {
    const MapDef& m = MD[G.map]; float r = TD[type].r;
    if (x < r + 4 || y < r + 4 || x > 996 - r || y > 716 - r) return false;
    if (distToPath(x, y) < PATH_HW + r * 0.85f) return false;
    if (len2(x - m.baseX, y - m.baseY) < (44 + r) * (44 + r)) return false;
    for (auto& s : m.solid) if (inBlob(s, x, y, r * 0.8f)) return false;
    for (auto& t : G.tw) if (t.alive) { float d = TD[t.type].r + r; if (len2(t.x - x, t.y - y) < d * d) return false; }
    // water: boats need to be all in, everyone else all out. Stone islands count as land on top of water.
    bool wetIn = false, wetAny = false, landIn = false, landAny = false;
    for (auto& w : m.water) { if (inBlob(w, x, y, -r * 0.7f)) wetIn = true; if (inBlob(w, x, y, r * 0.5f)) wetAny = true; }
    for (auto& l : m.land) { if (inBlob(l, x, y, -r * 0.6f)) landIn = true; if (inBlob(l, x, y, r * 0.7f)) landAny = true; }
    if (swims(type)) return wetIn && !landAny;
    return !wetAny || landIn;
}
static int drumsDiscount(float x, float y, float& mul) {
    mul = G.bulk; for (auto& t : G.tw) if (t.alive && t.type == T_DRUMS && lvl(t, 1, 2) && len2(t.x - x, t.y - y) < t.s.range * t.s.range) mul = tmin(mul, 0.88f); return mul < 1;
}
static int costOf(int base, float x, float y) { float m; drumsDiscount(x, y, m); return (int)(base * costMul() * m / 5 + 0.5f) * 5; }

// ---------------------------------------------------------------- tower stats from upgrades
// The third path, then the fifth upgrades. Runs after the first two paths, so a number here is the final word.
static void extraStats(const Tower& t, St& s) {
    int a = t.up[0], b = t.up[1], c = t.up[2];
    switch (t.type) {
    case T_DART: if (c >= 1) s.burn = 1; if (c >= 2) s.burn = 3; if (c >= 3) { s.burn = 8; s.dmg += 2; s.dt = DT_ZAP; } if (c >= 4) { s.burn = 40; s.rate *= 0.6f; } if (c >= 5) s.burn = 300;
        if (b >= 5) { s.shots = 9; s.dmg = tmax(s.dmg, 8.f); s.dt = DT_ZAP; } if (a >= 5) { s.dmg = 60; s.pierce = 80; s.bmul = 4; } break;
    case T_TACK: if (c >= 1) { s.slow = 0.7f; s.slowT = 1; } if (c >= 2) { s.slow = 0.5f; s.slowT = 2; s.range += 10; } if (c >= 3) { s.dmg = tmax(s.dmg, 3.f); s.stun = 0.5f; s.pierce += 2; } if (c >= 4) { s.dmg = tmax(s.dmg, 8.f); s.dt = DT_ZAP; s.knock = 70; s.pierce += 2; } if (c >= 5) { s.dmg = tmax(s.dmg, 35.f); s.rate *= 0.5f; s.knock = 130; s.kbig = 40; s.kboss = 8; }
        if (b >= 5) { s.shots = 40; s.dmg = tmax(s.dmg, 22.f); s.pierce = tmax(s.pierce, 15); } if (a >= 5) { s.dmg += 23; s.rate *= 0.55f; s.range += 20; } break;
    case T_RANG: if (c >= 1) s.badd += 2; if (c >= 2) { s.dmg += 1; s.badd += 3; } if (c >= 3) { s.dmg = tmax(s.dmg, 4.f); s.exec = 0.12f; } if (c >= 4) { s.dmg = tmax(s.dmg, 12.f); s.badd = 30; s.exec = 0.25f; } if (c >= 5) { s.dmg = tmax(s.dmg, 45.f); s.badd = 200; s.exec = 0.40f; }
        if (a >= 5) { s.dmg = tmax(s.dmg, 26.f); s.shots = tmax(s.shots, 2); } if (b >= 5) { s.dmg = tmax(s.dmg, 40.f); s.shots = 5; s.bmul = 4; s.dt = DT_ZAP; } break;
    case T_CANNON: if (c >= 1) s.rate *= 0.8f; if (c >= 2) s.burn = 3; if (c >= 3) { s.range = 5000; s.dmg = tmax(s.dmg, 3.f); s.speed = 900; } if (c >= 4) { s.shots = 3; s.dmg = tmax(s.dmg, 8.f); s.burn = 15; s.rate *= 0.8f; } if (c >= 5) { s.shots = 6; s.dmg = 40; s.blast *= 1.7f; s.pierce += 40; }
        if (a >= 5) { s.dmg = tmax(s.dmg, 25.f); s.rate *= 0.5f; s.blast = tmax(s.blast, 125.f); } if (b >= 5) s.badd = 900; break;
    case T_SNOW: if (c >= 1) s.vuln = 1; if (c >= 2) { s.dt = DT_ZAP; s.range += 10; } if (c >= 3) { s.vuln = 3; s.dmg = tmax(s.dmg, 2.f); s.blimpSlow = true; } if (c >= 4) { s.vuln = 8; s.dmg = tmax(s.dmg, 4.f); s.rate *= 0.5f; s.pierce = 200; } if (c >= 5) { s.vuln = 25; s.range *= 1.5f; }
        if (a >= 5) { s.dmg = 70; s.stun = 1.1f; } if (b >= 5) { s.range *= 1.5f; s.slow = 0.1f; } break;
    case T_SAP: if (c >= 1) s.pay = 0.2f; if (c >= 2) s.pay = 0.35f; if (c >= 3) { s.pay = 0.6f; s.dot = tmax(s.dot, 6.f); s.dotT = 0.5f; } if (c >= 4) { s.pay = 1; s.dot = tmax(s.dot, 20.f); s.blast = tmax(s.blast, 55.f); s.pierce = tmax(s.pierce, 12); } if (c >= 5) { s.pay = 2; s.dot = tmax(s.dot, 100.f); s.blast = tmax(s.blast, 80.f); s.pierce = tmax(s.pierce, 30); }
        if (a >= 5) { s.dot = 200; s.blast = tmax(s.blast, 75.f); s.pierce = tmax(s.pierce, 25); } if (b >= 5) { s.vuln = 15; s.blast = 110; s.pierce = 60; } break;
    case T_SNIPER: if (c >= 1) s.jumps = 1; if (c >= 2) s.jumps = 3; if (c >= 3) { s.jumps = 8; s.dmg = tmax(s.dmg, 8.f); s.dt = DT_ZAP; } if (c >= 4) { s.jumps = 16; s.dmg = tmax(s.dmg, 30.f); } if (c >= 5) { s.jumps = 30; s.dmg = tmax(s.dmg, 150.f); }
        if (b >= 5) { s.rate *= 0.33f; s.dmg = tmax(s.dmg, 40.f); s.dt = DT_ZAP; s.income = 600; } if (a >= 5) { s.dmg = 900; s.stun = 1; } break;
    case T_BOAT: if (c >= 1) { s.slow = 0.7f; s.slowT = 1.2f; } if (c >= 2) { s.slow = 0.5f; s.slowT = 2; s.dmg += 1; } if (c >= 3) { s.dmg = tmax(s.dmg, 3.f); s.knock = 70; } if (c >= 4) { s.dmg = tmax(s.dmg, 8.f); s.dt = DT_ZAP; s.knock = 110; s.kbig = 35; s.kboss = 6; s.pierce += 3; } if (c >= 5) { s.dmg = tmax(s.dmg, 35.f); s.shots *= 2; }
        if (b >= 5) { s.shots = tmax(s.shots, 16); s.dmg = tmax(s.dmg, 16.f); s.dt = DT_ZAP; } break;
    case T_PLANE: if (c >= 2) s.sight = true; if (a >= 5) { s.shots = 36; s.dmg = 14; } break;
    case T_MAGE: if (c >= 1) s.vuln = 1; if (c >= 2) { s.pct = 0.01f; s.pcap = 50; } if (c >= 3) { s.strip = true; s.shots = 2; } if (c >= 4) { s.shots = 5; s.pierce += 7; s.pct = 0.02f; s.pcap = 80; } if (c >= 5) { s.shots = 9; s.rate *= 0.5f; s.pct = 0.03f; s.pcap = 300; } break;
    case T_MILL: if (c >= 1) s.burn = 2; if (c >= 2) s.pierce += 3; if (c >= 3) { s.dmg = tmax(s.dmg, 3.f); s.dt = DT_ZAP; s.stun = 1; } if (c >= 4) { s.dmg = tmax(s.dmg, 10.f); s.badd = 60; s.burn = 20; } if (c >= 5) { s.dmg = tmax(s.dmg, 50.f); s.badd = 400; s.burn = 100; }
        if (a >= 5) { s.dmg = tmax(s.dmg, 70.f); s.pierce = 150; } if (b >= 5) { s.shots = 9; s.dmg = tmax(s.dmg, 14.f); s.dt = DT_ZAP; } break;
    case T_DRUMS: { static const float ab[] = {0, 1, 1, 5, 12, 40}, ap[] = {1, 1, 1.3f, 1.3f, 1.6f, 2}; s.auraBeast = ab[c]; s.auraPierce = ap[c]; if (c >= 5) s.auraDmg = tmax(s.auraDmg, 3); if (a >= 5) { s.auraRate = 0.5f; s.auraDmg = 8; } if (b >= 5) { s.range = 1500; s.auraRange = 1.25f; } } break;
    case T_FRUIT: { static const float more[] = {0, 0, 60, 300, 1200, 5000}, less[] = {1, 1, 0.95f, 0.90f, 0.84f, 0.75f}; s.income += more[c]; s.bulk = less[c]; if (c >= 1) s.back = 0.8f; } break;
    case T_TITAN: if (c >= 2) s.dmg += 1; if (c >= 3) { s.dmg = tmax(s.dmg, 3.f); s.dt = DT_ZAP; } if (c >= 4) { s.dmg = tmax(s.dmg, 12.f); s.pierce = tmax(s.pierce, 5); } if (c >= 5) s.dmg = tmax(s.dmg, 50.f); if (a >= 5) { s.dmg = 70; s.pierce = 15; } break;
    case T_HOUND: s.range = 170; s.rate = 2.2f; s.dmg = 2; s.pierce = 6; s.speed = 240; s.r = 13;
        if (a >= 1) s.shots = 2; if (a >= 2) s.speed = 336; if (a >= 3) { s.shots = 5; s.dmg = 3; } if (a >= 4) { s.shots = 8; s.dmg = 10; s.pierce = 12; } if (a >= 5) { s.shots = 12; s.dmg = 45; s.rate *= 0.5f; }
        if (b >= 1) s.dmg += 2; if (b >= 2) { s.dt = DT_ZAP; s.badd = 10; } if (b >= 3) { s.dmg = 10; s.badd = 45; } if (b >= 4) { s.dmg = 30; s.badd = 250; s.burn = 20; } if (b >= 5) { s.dmg = 120; s.badd = 1400; }
        if (c >= 1) s.sight = true; if (c >= 2) { s.slow = 0.5f; s.slowT = 2; } if (c >= 3) { s.dmg = tmax(s.dmg, 4.f); s.knock = 80; } if (c >= 4) { s.dmg = tmax(s.dmg, 15.f); s.dt = DT_ZAP; s.knock = 140; s.kbig = 40; s.pierce += 10; } if (c >= 5) { s.shots = tmax(s.shots, 4); s.dmg = tmax(s.dmg, 60.f); s.knock = 200; s.kbig = 60; s.kboss = 12; s.stun = 1; } break;
    case T_JAR: s.range = 150; s.rate = 1; s.dmg = 2; s.pierce = 4; s.shots = 4; s.speed = 300; s.r = 10; s.dt = DT_ZAP; s.sight = true;
        if (a >= 1) s.range += 35; if (a >= 3) s.shots = 8; if (a >= 4) { s.shots = 16; s.dmg = 5; } if (a >= 5) { s.shots = 30; s.dmg = 30; }
        if (b >= 1) s.dmg = tmax(s.dmg, 4.f); if (b >= 2) s.pierce = 8; if (b >= 3) { s.dmg = tmax(s.dmg, 12.f); s.badd = 30; } if (b >= 4) { s.dmg = tmax(s.dmg, 30.f); s.badd = 90; } if (b >= 5) { s.dmg = 150; s.badd = 600; }
        if (c >= 1) { s.slow = 0.5f; s.slowT = 2; } if (c >= 2) s.vuln = 2; if (c >= 3) { s.dmg = tmax(s.dmg, 4.f); s.pct = 0.005f; s.pcap = 50; } if (c >= 4) { s.shots = tmax(s.shots, 10); s.pct = 0.01f; s.pcap = 100; s.vuln = 5; } if (c >= 5) { s.shots = tmax(s.shots, 18); s.pct = 0.02f; s.pcap = 300; s.vuln = 15; } break;
    case T_HOOK: s.range = 170; s.rate = 2.6f; s.dmg = 3; s.dt = DT_ZAP; s.knock = 110;
        if (a >= 1) { s.range += 40; s.knock = 160; } if (a >= 2) { s.knock = 230; s.rate *= 0.8f; } if (a >= 3) { s.knock = 320; s.kbig = 60; } if (a >= 4) { s.knock = 600; s.kbig = 120; s.kboss = 25; } if (a >= 5) { s.knock = 4000; s.kbig = 280; s.kboss = 60; }
        if (b >= 1) s.dmg = 8; if (b >= 2) { s.dmg = 15; s.burn = 4; } if (b >= 3) { s.dmg = 50; s.badd = 60; } if (b >= 4) { s.dmg = 150; s.badd = 350; } if (b >= 5) { s.dmg = 700; s.badd = 2500; }
        if (c >= 1) s.shots = 2; if (c >= 2) s.rate *= 0.77f; if (c >= 3) { s.shots = 5; s.dmg = tmax(s.dmg, 5.f); } if (c >= 4) { s.shots = 9; s.dmg = tmax(s.dmg, 15.f); s.stun = 1; } if (c >= 5) { s.shots = 16; s.dmg = tmax(s.dmg, 60.f); } break;
    case T_GATE: { static const float hold[] = {30, 60, 60, 160, 500, 2000}, dmg[] = {0, 1, 2, 8, 30, 180}, badd[] = {0, 0, 0, 25, 140, 900}; s.range = 110; s.rate = 7; s.dt = DT_ZAP; s.hold = hold[a]; s.shots = a >= 5 ? 5 : a >= 4 ? 3 : a >= 2 ? 2 : 1; s.stops = a >= 4 ? 2 : a >= 3 ? 1 : 0;
        s.dmg = dmg[b]; s.badd = badd[b]; if (b >= 2) s.rate *= 0.7f; if (c >= 5) s.rate *= 0.5f; } break;
    case T_OMEN: { static const float dmg[] = {1, 2, 2, 4, 11, 60}, badd[] = {0, 0, 0, 4, 16, 80}, bad[] = {0, 1, 1, 1, 4, 15}; static const int n[] = {1, 1, 2, 5, 10, 30}; s.range = a >= 1 ? 180.f : 150.f; s.rate = 0.5f; s.dt = DT_ZAP; s.speed = 0; s.dmg = dmg[a]; s.badd = badd[a];
        if (b >= 1) s.sight = true; s.shots = n[b]; if (b >= 3) s.dmg = tmax(s.dmg, b >= 5 ? 25.f : b >= 4 ? 6.f : 3.f); s.vuln = bad[c]; if (c >= 2) { s.slow = 0.7f; s.slowT = 1.2f; } } break;
    case T_BELL: { static const float dmg[] = {1, 2, 3, 5, 15, 90}, reach[] = {5000, 150, 150, 180, 200, 230}; s.range = reach[c]; s.rate = a >= 5 ? 5.f : a >= 3 ? 7.f : 9.f; s.dt = DT_ZAP; s.sight = true; s.speed = 0; s.dmg = dmg[a]; if (a >= 4) s.badd = a >= 5 ? 900.f : 120.f; if (a >= 2) s.stun = 0.4f;
        s.hold = b >= 4 ? 1e9f : b >= 1 ? 7.f : 4.f; if (b >= 3) { s.slow = 0.5f; s.slowT = b >= 4 ? 5.f : 3.f; s.blimpSlow = true; } if (b >= 4) s.vuln = b >= 5 ? 10.f : 3.f; if (b >= 5) s.stun = 1.5f; } break;
    case T_MAW: { static const float bite[] = {10, 25, 60, 250, 700, 3500}, chew[] = {1, 0.7f, 0.7f, 0.49f, 0.245f, 0.17f}; static const int n[] = {1, 1, 2, 4, 8, 20}; s.range = 130; s.rate = 1.3f * chew[a]; s.dt = DT_ZAP; s.speed = 0; s.dmg = 0; s.badd = bite[b]; s.shots = n[a];
        if (b >= 3) { s.sight = true; s.range += 30; } if (c >= 1) s.range += 45; if (c >= 2) s.sight = true; } break;
    }
}
static void heroStats(int kind, int L, St& s) {  // everyone but the captain
    switch (kind) {
    case H_CINDER: s.range = 135; s.rate = 1.35f; s.dt = DT_HEAT; s.blast = 40; s.pierce = 8; s.speed = 440; s.r = 6;
        if (L >= 2) s.rate = 1.1f; if (L >= 4) s.sight = true; if (L >= 5) { s.dmg = 2; s.dt = DT_ZAP; s.pierce = 14; } if (L >= 7) s.shots = 2; if (L >= 8) { s.dmg = 5; s.blast = 60; s.pierce = 25; } if (L >= 9) { s.rate = 0.8f; s.burn = 8; } if (L >= 10) { s.dmg = 14; s.burn = 30; s.pierce = 40; } break;
    case H_TALLOW: s.range = 145; s.rate = 1.1f; s.dt = DT_HEAT; s.blast = 28; s.pierce = 4; s.speed = 520; s.r = 7; s.slow = 0.7f; s.slowT = 1.5f; s.auraRate = 0.91f;
        if (L >= 2) s.range = 170; if (L >= 4) s.sight = s.auraSight = true; if (L >= 5) { s.auraDmg = 1; s.dt = DT_ZAP; } if (L >= 7) { s.range = 205; s.auraRate = 0.86f; } if (L >= 8) { s.dmg = 4; s.pierce = 8; s.slow = 0.5f; } if (L >= 9) s.auraDmg = 3; if (L >= 10) { s.auraDmg = 6; s.auraRate = 0.80f; } break;
    case H_PENNY: { static const float inc[] = {0, 50, 90, 90, 90, 90, 90, 250, 250, 500, 1000}; s.income = inc[L]; s.range = 130; s.pierce = 2; s.speed = 760; s.r = 6;
        if (L >= 4) s.sight = true; if (L >= 5) { s.dmg = 2; s.dt = DT_ZAP; } if (L >= 8) { s.shots = 2; s.dmg = 5; } if (L >= 10) s.dmg = 12; } break;
    case H_AXE: s.range = 150; s.rate = 1.8f; s.dmg = 3; s.badd = 5; s.speed = 620; s.r = 9;
        if (L >= 2) s.range = 175; if (L >= 4) s.sight = true; if (L >= 5) { s.dmg = 5; s.badd = 18; s.dt = DT_ZAP; } if (L >= 7) s.shots = 2; if (L >= 8) { s.dmg = 14; s.badd = 60; } if (L >= 9) s.exec = 0.10f; if (L >= 10) { s.dmg = 45; s.badd = 260; } break;
    case H_NANA: s.range = 115; s.rate = 2.6f; s.dmg = 0; s.dt = DT_ZAP; s.speed = 0; s.pierce = 200; s.knock = 55;
        if (L >= 2) s.range = 135; if (L >= 4) s.sight = true; if (L >= 5) { s.dmg = 1; s.slow = 0.5f; s.slowT = 2; } if (L >= 7) { s.knock = 110; s.kbig = 35; } if (L >= 8) { s.dmg = 4; s.vuln = 2; } if (L >= 9) { s.blimpSlow = true; s.range = 160; } if (L >= 10) { s.dmg = 20; s.vuln = 6; } break;
    }
}
static float hungerOf(const Tower& t) { return 1.4f + 1.6f * tmin(1.f, t.fed / 500000.f); }  // a horror grows with what it was fed: full at half a million
static St baseStats(const Tower& t) {
    St s; int a = t.up[0], b = t.up[1];
    switch (t.type) {
    case T_DART: s.range = 130; s.rate = 0.95f; s.pierce = 2;
        if (a >= 1) { s.range += 30; s.pierce++; } if (a >= 2) { s.sight = true; s.dmg++; } if (a >= 3) { s.dmg = 4; s.pierce = 12; s.speed = 900; } if (a >= 4) { s.dmg = 14; s.pierce = 40; s.dt = DT_ZAP; s.bmul = 2; s.r = 9; }
        if (b >= 1) s.rate *= 0.77f; if (b >= 2) s.shots = 2; if (b >= 3) { s.shots = 3; s.rate *= 0.74f; } if (b >= 4) { s.shots = 5; s.dmg += 1; s.pierce++; s.rate *= 0.75f; } break;
    case T_TACK: s.range = 88; s.rate = 1.5f; s.shots = 8; s.speed = 420;
        if (a >= 1) s.rate *= 0.77f; if (a >= 2) { s.rate *= 0.83f; s.range += 15; } if (a >= 3) { s.dt = DT_HEAT; s.dmg = 2; s.pierce = 60; s.rate *= 0.9f; } if (a >= 4) { s.dt = DT_ZAP; s.dmg = 7; s.pierce = 150; s.rate *= 0.5f; s.range += 15; }
        if (b >= 1) s.shots = 12; if (b >= 2) { s.shots = 16; s.pierce = tmax(s.pierce, 2); } if (b >= 3) { s.dmg = 2; s.pierce = 6; s.r = 8; } if (b >= 4) { s.shots = 24; s.dmg = 5; s.dt = DT_ZAP; s.rate *= 0.8f; }
        if (a >= 3) s.dmg += b; break;  // no tacks left to add to, so the tack upgrades feed the fire
    case T_RANG: s.range = 140; s.rate = 1.3f; s.pierce = 12; s.r = 13;
        if (a >= 1) { s.r = 19; s.pierce += 10; } if (a >= 2) s.dt = DT_ZAP; if (a >= 3) { s.dmg = 3; } if (a >= 4) { s.dmg = 7; s.range += 35; s.r = 22; }
        if (b >= 1) s.rate *= 0.77f; if (b >= 2) s.shots = 2; if (b >= 3) { s.dmg = 4; s.rate *= 0.77f; s.pierce += 10; } if (b >= 4) { s.shots = 3; s.dmg = 10; s.bmul = 2; s.pierce += 20; } break;
    case T_CANNON: s.range = 150; s.rate = 1.6f; s.pierce = 18; s.blast = 44; s.dt = DT_BLAST; s.speed = 520; s.r = 8;
        if (a >= 1) { s.blast *= 1.3f; s.pierce += 12; } if (a >= 3) { s.dmg = 2; s.pierce += 10; } if (a >= 4) { s.dmg = 5; s.blast = 95; s.pierce = 90; }
        if (b >= 1) { s.range += 35; s.speed = 760; } if (b >= 2) s.stun = 0.5f; if (b >= 3) { s.badd = 18; s.rate *= 0.8f; } if (b >= 4) { s.badd = 110; s.rate *= 0.5f; } break;
    case T_SNOW: s.range = 98; s.rate = 2.2f; s.dmg = 0; s.dt = DT_COLD; s.slow = 0.5f; s.slowT = 1.7f; s.pierce = 40;
        if (a >= 1) s.rate *= 0.77f; if (a >= 2) { s.dmg = 1; s.stun = 0.55f; } if (a >= 3) { s.dmg = 4; s.pierce = 80; } if (a >= 4) { s.dmg = 14; s.pierce = 200; s.range *= 1.5f; s.stun = 0.7f; }
        if (b >= 1) s.range += 25; if (b >= 2) { s.slow = 0.34f; s.slowT = 3; } if (b >= 3) { s.blimpSlow = true; s.pierce = 300; } if (b >= 4) { s.range *= 1.75f; s.slow = 0.2f; } break;
    case T_SAP: s.range = 128; s.rate = 1.0f; s.dmg = 0; s.dt = DT_ZAP; s.slow = 0.5f; s.slowT = 6; s.speed = 520; s.r = 7;
        if (a >= 1) { s.slow = 0.38f; s.slowT = 14; } if (a >= 2) { s.dot = 1; s.dotT = 1; } if (a >= 3) { s.dot = 4; s.dotT = 0.5f; } if (a >= 4) { s.dot = 25; s.blast = 40; s.pierce = 8; }
        if (b >= 1) { s.blast = tmax(s.blast, 42.f); s.pierce = tmax(s.pierce + 2, 6); } if (b >= 2) s.rate *= 0.71f; if (b >= 3) { s.rate *= 0.33f; s.blimpSlow = true; } if (b >= 4) { s.range += 50; s.blast = 70; s.pierce = 25; s.vuln = 4; } break;
    case T_SNIPER: s.range = 5000; s.rate = 1.7f; s.dmg = 2;
        if (a >= 1) s.dmg = 4; if (a >= 2) { s.dmg = 8; s.dt = DT_ZAP; } if (a >= 3) s.dmg = 24; if (a >= 4) { s.dmg = 120; s.stun = 0.6f; }
        if (b >= 1) s.sight = true; if (b >= 2) s.rate *= 0.74f; if (b >= 3) { s.rate *= 0.71f; s.income = 150; } if (b >= 4) { s.rate *= 0.33f; s.dmg += 12; } break;
    case T_BOAT: s.range = 160; s.rate = 1.05f; s.shots = 2; s.pierce = 2; s.speed = 480; s.badd = 0;
        if (a >= 1) { s.range += 35; s.pierce += 2; } if (a >= 2) { s.sight = true; s.dmg++; }
        if (b >= 1) s.rate *= 0.77f; if (b >= 2) s.shots = 4; if (b >= 3) { s.shots = 6; s.dmg += 1; } if (b >= 4) { s.shots = 10; s.dmg += 2; s.rate *= 0.75f; } break;
    case T_PLANE: s.range = 5000; s.rate = 1.5f; s.shots = 8; s.pierce = 3; s.speed = 420;
        if (a >= 1) s.shots = 12; if (a >= 2) { s.sight = true; s.pierce += 3; } if (a >= 3) { s.shots = 16; s.dmg = 2; s.rate *= 0.7f; } if (a >= 4) { s.shots = 24; s.dmg = 6; s.dt = DT_ZAP; s.rate *= 0.75f; } break;
    case T_MAGE: s.range = 145; s.rate = 1.0f; s.pierce = 3; s.dt = DT_ZAP; s.speed = 460; s.r = 7;
        if (b >= 1) s.pierce += 4; if (b >= 2) { s.sight = true; s.range += 15; } break;
    case T_MILL: s.range = 130; s.rate = 2.6f; s.pierce = 6; s.r = 13;
        if (a >= 1) s.pierce += 6; if (a >= 2) s.dt = DT_ZAP; if (a >= 3) { s.dmg = 4; s.pierce = 20; } if (a >= 4) { s.dmg = 15; s.pierce = 60; }
        if (b >= 1) s.rate *= 0.77f; if (b >= 2) s.rate *= 0.74f; if (b >= 3) s.shots = 3; if (b >= 4) { s.shots = 5; s.dmg += 2; s.rate *= 0.7f; } break;
    case T_DRUMS: s.range = 135; s.auraRate = 0.9f; s.auraRange = 1.1f;
        if (a >= 1) s.range += 30; if (a >= 2) s.auraRate = 0.82f; if (a >= 3) s.auraDmg = 1; if (a >= 4) { s.auraRate = 0.74f; s.auraDmg = 3; }
        if (b >= 1) s.auraSight = true; if (b >= 3) s.auraAny = true; if (b >= 4) s.range *= 2.6f; break;
    case T_FRUIT: { static const float inc[] = {80, 130, 250, 700, 2400, 8000}; s.income = inc[a]; s.range = 60; static const float in[] = {0, 0.04f, 0.04f, 0.10f, 0.25f, 0.40f}, cp[] = {0, 100, 100, 600, 1600, 8000}; s.interest = in[b]; s.cap = cp[b]; s.lives = b >= 5 ? 25 : b >= 4 ? 10 : b >= 2 ? 2 : 0; } break;
    case T_TITAN: s.range = 160; s.rate = 0.075f; s.speed = 950;
        if (a >= 1) { s.dt = DT_ZAP; s.pierce = 2; } if (a >= 2) { s.dmg = 2; s.pierce = 3; } if (a >= 3) { s.shots = 2; s.dmg = 4; } if (a >= 4) { s.dmg = 15; s.pierce = 8; }
        if (b >= 1) s.range += 40; if (b >= 2) { s.sight = true; s.rate *= 0.83f; } break;
    case T_HERO: { int L = t.lv; if (heroKind() != H_MARROW) { heroStats(heroKind(), L, s); break; } s.range = 140; s.rate = 0.9f; s.pierce = 3; s.dmg = 1; s.speed = 760; s.r = 6;
        if (L >= 2) s.rate = 0.65f; if (L >= 4) { s.sight = true; s.range = 155; } if (L >= 5) { s.dmg = 2; s.dt = DT_ZAP; } if (L >= 7) s.shots = 2; if (L >= 8) { s.dmg = 5; s.pierce = 6; } if (L >= 9) { s.shots = 3; s.rate = 0.5f; } if (L >= 10) s.dmg = 14; } break;
    }
    if (a >= 5 || b >= 5 || t.up[2] > 0 || t.type > T_HERO) extraStats(t, s);
    if (t.legend) switch (t.type) {  // see LG in data.h
    case T_SNOW: s.range *= 1.5f; s.dmg += 20; s.blimpSlow = true; s.vuln += 5; s.pierce = 400; break;
    case T_SAP: s.dot = tmax(100.f, s.dot * 4); s.dotT = 0.5f; s.blast = 85; s.pierce = 40; s.blimpSlow = true; break;
    case T_MAGE: s.dmg += 24; s.plus = 18; s.sight = s.any = true; break;
    case T_DRUMS: s.auraRate *= 0.75f; s.auraDmg += 4; break;
    case T_FRUIT: s.income += 5000; break;
    default: s.dmg *= t.type == T_SNIPER ? 6 : 4; s.badd *= 4; s.mul = 4; s.burn *= 2; s.dt = DT_ZAP; s.any = true;
        if (t.type == T_HOUND) s.speed *= 1.5f; if (t.type == T_JAR) s.range *= 1.5f; if (t.type == T_HOOK) s.kbig *= 2;
        if (t.type == T_GATE) { s.hold *= 4; s.stops = tmax(s.stops, 1); } if (t.type == T_BELL) s.hold = 1e9f; if (t.type == T_MAW) { s.shots *= 2; s.range *= 1.5f; }
        if (t.type == T_DART || t.type == T_RANG) s.range *= 1.3f; if (t.type == T_TACK) s.range *= 1.5f; if (t.type == T_CANNON) s.blast *= 1.3f; if (t.type == T_MILL) s.pierce *= 2;
        if (t.type == T_BOAT) s.plus = 15; if (t.type == T_PLANE) s.plus = 9; if (t.type == T_TITAN) s.plus = b >= 5 ? 7500.f : b >= 4 ? 1200.f : 90.f; break;
    }
    if (t.horror) {  // every upgrade at once, a legend as well, and then more for what it ate
        float h = hungerOf(t); s.dmg *= h; s.badd *= h; s.dot *= h; s.burn *= h; s.plus *= h; s.mul *= h; s.pay *= h; s.vuln *= h; s.hold *= h; s.sight = true; if (s.range < 1000) s.range *= 1.15f;
        if (t.type == T_DRUMS) { s.auraRate = 0.42f; s.auraDmg = (int)(12 * h); s.auraBeast *= h; } if (t.type == T_FRUIT) s.income *= h;
    }
    return s;
}
static float reachMul() { return (misFlag(MF_DARK) ? 0.85f : vow(V_SHORT) ? 0.75f : 1) * (1 + relic(R_EYE) * 0.01f); }
static void refreshStats() {
    G.jars = G.gates = false; G.bulk = 1; G.back = 0.7f;
    for (auto& t : G.tw) if (t.alive) { t.s = baseStats(t); t.buffed = t.awake = false; if (t.type == T_JAR) G.jars = true; if (t.type == T_GATE) G.gates = true; if (t.type == T_FRUIT) { G.bulk = tmin(G.bulk, t.s.bulk); G.back = tmax(G.back, t.s.back); } if (t.s.range < 1000) t.s.range *= reachMul(); }
    const Tower* candle = 0; if (G.hero == H_TALLOW) for (auto& t : G.tw) if (t.alive && t.type == T_HERO) candle = &t;
    for (auto& t : G.tw) if (t.alive && t.type != T_DRUMS && t.type != T_FRUIT) {
        float br = 1, bg = 1, be = 0, bp = 1; const float edge = 1 / (1 + relic(R_STONE) * 0.01f); int bd = 0; bool si = false, any = false;
        for (auto& u : G.tw) if (u.alive && u.type == T_DRUMS && len2(u.x - t.x, u.y - t.y) < u.s.range * u.s.range) { br = tmin(br, u.s.auraRate); bg = tmax(bg, u.s.auraRange); bd = tmax(bd, u.s.auraDmg); be = tmax(be, u.s.auraBeast); bp = tmax(bp, u.s.auraPierce); si |= u.s.auraSight; any |= u.s.auraAny; t.buffed = true; }
        if (t.type == T_DART) { float pack = 1; for (auto& u : G.tw) if (u.alive && u.type == T_DART && lvl(u, 1, 4) && len2(u.x - t.x, u.y - t.y) < 160 * 160) pack = tmin(pack, lvl(u, 1, 5) ? 0.5f : 0.83f); br *= pack; }
        if (be > 0 && t.s.dmg > 0) t.s.badd += be; if (bp > 1) t.s.pierce = (int)ceilf(t.s.pierce * bp);
        if (candle && candle != &t && len2(candle->x - t.x, candle->y - t.y) < candle->s.range * candle->s.range) { br *= candle->s.auraRate; bd += candle->s.auraDmg; si |= candle->s.auraSight; }  // on top of the drums
        if (G.vigilT > 0) si = true; if (candle == &t) bg = 1;  // the light is as wide as it is, drums or not
        br *= edge; t.s.rate *= br; if (t.s.range < 1000) t.s.range *= bg; if (si) t.s.sight = true; if (any) t.s.dt = DT_ZAP;
        t.s.quick = br; t.s.plus += (float)bd; t.s.any |= any;
        if (t.s.dmg > 0) t.s.dmg += bd;
    }
    for (auto& u : G.tw) if (u.alive && u.type == T_BELL && u.up[2] >= 1) for (auto& t : G.tw) if (t.alive && len2(u.x - t.x, u.y - t.y) < u.s.range * u.s.range) t.awake = true;
}
static int sellValue(const Tower& t) { return vow(V_NOSELL) ? 0 : (int)(t.spent * (misFlag(MF_ROT) ? tmin(G.back, 0.5f) : G.back)); }  // on rotten boards, selling early must not pay more than letting it fall

// ---------------------------------------------------------------- effects (only for the eyes)
static void addFx(int k, float x, float y, Col c, float life, float a = 0, float vx = 0, float vy = 0) {
    if (g_headless || G.fx.size() > 1400) return;
    Fx f = {k, x, y, vx, vy, 0, life, a, c, {0}}; G.fx.push_back(f);
}
static void addText(float x, float y, const char* s, Col c) { if (g_headless) return; addFx(FX_TEXT, x, y, c, 1.1f, 0, 0, -30); if (!G.fx.empty()) snprintf(G.fx.back().txt, 16, "%s", s); }
static const int BCOL[B_COUNT] = {0xE0282C, 0x2A8AE6, 0x4CB32E, 0xFFD21C, 0xFF6FAE, 0x3A3844, 0xF4F4F8, 0x9098A8, 0xD8D8E0, 0xC47C44, 0x7C38C8, 0xF07820, 0x2C3A9C, 0x847C94, 0x50D0F0, 0x90ECB8, 0x8C8878, 0xE83038, 0x5C4C9C, 0xB0543C, 0x3C5C44, 0x6C9494, 0x8CA0E4, 0xA08494, 0x1FA398, 0x6C38A0, 0x9A6A3A, 0xD8B048, 0xE4CC94, 0x5C3C22, 0xF08018, 0x90CC34, 0x3440B8, 0x5E0A14, 0x58C4D8, 0x28C0B0, 0xFF9C7C, 0x4468C0, 0x64A848, 0x4A5070, 0xB83440, 0xA8B890, 0x30606C, 0xD89838, 0x9C8CE0, 0xA8488C, 0xE8B830, 0x7C6448, 0xC8C4D8, 0x8C6C48};

// ---------------------------------------------------------------- balloons
static float hpOf(int type, int mods) {
    const float deep = tmax(0.f, G.round - 90.f);  // past the Last Breath health climbs about twice as fast
    float h = BD[type].hp; if (G.mission >= 0) { const MisDef& m = MI[G.mission]; if (isBoss(type)) return G.mission == UN_FIVE_B ? m.bossMin * powf((float)tmax(1, G.round), 1.5f) : G.mission == LC_COURT ? m.bossMin * powf((float)tmax(1, G.round), 1.35f) : m.bossMin; if (isBlimp(type)) h *= m.hp; }  // missions are short, so their bosses are measured for them
    if (vow(V_HIDE) && isBlimp(type) && !isBoss(type)) h *= 1.4f;
    if (isBoss(type)) return (vow(V_HIDE) ? 1.4f : 1.f) * (G.round > 90 ? tmax(h, 20000.f) : h) * DD[G.diff].bossHp * (G.round > 60 ? 1 + (G.round - 60) * 0.12f + deep * 0.12f : 1);
    if ((mods & MOD_ARMOR) && canArmor(type)) h *= 2;
    if (isBlimp(type)) h *= DD[G.diff].hp;
    if (isBlimp(type) && G.round > 60) h *= 1 + (G.round - 60) * 0.06f + deep * 0.08f;
    if ((mods & MOD_BLOAT) && !isBlimp(type)) h += 3;
    return h;
}
// On the two hardest settings some small balloons bring a modifier nobody planned for. Not before round 20, and never gold.
static int extraMod(int type, int mods) {
    const bool late = G.round >= 20; const float p = (late ? DD[G.diff].extra : 0) + (vow(V_PLAGUE) && G.round >= 5 ? 0.5f : 0); if (p <= 0 || isBlimp(type) || G.rng.f() >= p) return mods;
    static const int m[] = {MOD_CAMO, MOD_REGROW, MOD_BLOAT, MOD_WRATH, MOD_CHAIN, MOD_CURSE}; return mods | (late ? m[G.rng.u() % 6] : m[1 + G.rng.u() % 5]);  // the plague shrouds nobody before round 20: too few towers can see by then
}
static int layersLeft(int type, float hp) {
    int kids = 0; if (type == B_GLASS) for (int k : GLASS) kids += layersLeft(k, 1); if (BD[type].kid >= 0) kids += BD[type].kidN * layersLeft(BD[type].kid, BD[BD[type].kid].hp); if (BD[type].kid2 >= 0) kids += BD[type].kid2N * layersLeft(BD[type].kid2, BD[BD[type].kid2].hp);
    return (int)ceilf(tmax(hp, 0.f)) + kids;
}
static int kidsOf(int type, int* out) {  // everyone inside, front to back. At most a dozen
    int n = 0; if (type == B_GLASS) { for (int k : GLASS) out[n++] = k; return n; }
    const BalloonDef& d = BD[type]; if (d.kid >= 0) for (int j = 0; j < d.kidN; j++) out[n++] = d.kid; if (d.kid2 >= 0) for (int j = 0; j < d.kid2N; j++) out[n++] = d.kid2; return n;
}
// Lives lost = every layer still left, but one balloon never takes more than 20 and one blimp never more than 50: a single slip
// late in the game should hurt, not end it. Bosses take everything.
static bool canGrow(const Balloon& b) { return rung(b.type) >= 0 && rung(b.type) < rung(b.maxType); }  // back up the ladder, never past where it came in
static int leakCost(int type, float hp) { return isBoss(type) ? (misFlag(MF_LOOP) ? 50 : 9999) : tmin(layersLeft(type, hp), isBlimp(type) ? 50 : 20); }
static Balloon mkBalloon(int type, int mods, int path, float s) {
    if (misFlag(MF_DARK)) mods |= MOD_CAMO;
    Balloon b = {}; b.type = b.maxType = type; b.mods = mods; b.path = path; b.s = s; b.hp = b.maxHp = hpOf(type, mods); b.slow = b.glue = 1; b.id = G.ids++; b.wob = G.rng.r(0, TAU); b.seg = 4; b.bcd = type == B_BUBBLER || type == B_MEDIC ? 1.2f : type == B_HEX || type == B_PIPER ? 0 : type == B_FLEA || type == B_WISP || type == B_BROOD ? G.rng.r(1.4f, 2.4f) : 5; if (type == B_HEX) b.ward = HEX_WARD;
    b.fam = (int)G.owes.size(); G.owes.push_back(leakCost(type, b.hp)); b.jit = isBlimp(type) ? 0 : G.rng.r(-7, 7); pathAt(path, s, b.x, b.y); return b;
}
static int skinOf(const Balloon& b) {  // King Helium's current immunity
    static const int im[] = {0, 1 << DT_SHARP | 1 << DT_COLD, 1 << DT_BLAST, 1 << DT_HEAT}; return im[(4 - b.seg) & 3];
}
static bool immune(const Balloon& b, int dt) { return ((b.type == B_KING ? skinOf(b) : BD[b.type].immune) >> dt) & 1; }
static bool visible(const Balloon& b, bool sight) { return !b.dead && !b.hidden && b.s > 0 && (sight || !isCamo(b)); }

static float g_help = 1;  // only the tests change this: more money in a mission, to find where it becomes winnable
static double payOf(double v) { return misFlag(MF_PURSE) ? 0 : G.mission >= 0 ? v * MI[G.mission].pay * g_help : v; }
static void earn(double v) { v = payOf(v); G.cash += v; G.earned += v; }
static bool hitB(int i, const St& s, int src);
static void popFx(const Balloon& b, int type) {
    snd(type == B_MINNOW || type == B_JELLY ? SFX_MINNOW : type == B_WHALE || type == B_LEVIATHAN || type == B_TURTLE || type == B_EEL || type == B_LANTERN ? SFX_WHALE : type == B_CLAY || type == B_STONE || type == B_BRICK ? SFX_CLAY : type == B_GLASS ? SFX_GLASS : type == B_COFFIN ? SFX_COFFIN : isBoss(type) ? SFX_BOSSDIE : SFX_POP, b.x, isBlimp(type) ? 1.8f : isSpecial(type) ? 1.4f : 1 + (rung(type) >= 0 ? rung(type) : rankOf(type)) * 0.07f);
    if (g_headless) return;
    Col c = rgb(BCOL[type]); bool big = isBlimp(type);
    addFx(FX_POP, b.x, b.y, c, big ? 0.35f : 0.14f, BD[type].r * (big ? 1.9f : 1.35f));
    int n = big ? 40 : type == B_CLAY || type == B_COFFIN ? 12 : type == B_GLASS ? 10 : 4;
    for (int i = 0; i < n; i++) { if (type == B_GLASS) c = rgb(BCOL[GLASS[i % NGLASS]]); float a = g_fxr.r(0, TAU), v = g_fxr.r(40, big ? 260.f : 130.f); addFx(FX_BIT, b.x, b.y, g_fxr.u() & 1 ? c : dark(c, 0.3f), g_fxr.r(0.25f, big ? 1.0f : 0.5f), g_fxr.r(0, TAU), cosf(a) * v, sinf(a) * v); }
}
static void countPop(int src, int type, const Balloon& b, bool cash) {
    G.pops++; if (src >= 0) G.tw[src].pops++;
    if (cash) earn((G.round > 60 ? 0.25 : G.round > 45 ? 0.6 : 1) * (b.glueT > 0 ? 1 + b.pay : 1) * (G.robT > 0 ? 2 : 1));
    if (G.jars && (src < 0 || G.tw[src].type != T_JAR)) for (auto& t : G.tw) if (t.alive && t.type == T_JAR && len2(t.x - b.x, t.y - b.y) < t.s.range * t.s.range) t.heat = tmin(t.heat + (t.legend ? 2 : 1), 60.f);  // a soul for the jar, but never for its own work
    popFx(b, type);
}
static void hurt(int i, float dmg, int src, int bricks = 1);  // bricks: how many a hit knocks out of a Brickwork
// What the modifiers do when a layer goes. Never adds or removes balloons, so it is safe in the middle of a hit: a burst waits its turn in G.bursts.
static float goldLeft(const Balloon& b) { return (50 + 3.f * tmin(G.round, 60)) * tclamp(1 - b.s / G.path[b.path].len, 0.f, 1.f); }
static void modPop(Balloon& b, int src) {
    if (b.mods & MOD_GILD) { b.mods &= ~MOD_GILD; int v = (int)(goldLeft(b) / 5 + 0.5f) * 5; if (v > 0) { earn(v); addText(b.x, b.y - 24, fmt("+$%d", v).c_str(), rgb(0xFFE060)); snd(SFX_GOLD, b.x); } }
    if (b.mods & MOD_BLOAT) { b.mods &= ~MOD_BLOAT; G.bursts.push_back({b.x, b.y, 0.07f, src}); }
    if (b.mods & MOD_WRATH) { int n = 0; for (auto& o : G.b) if (!o.dead && o.id != b.id && (o.mods & MOD_WRATH) && len2(o.x - b.x, o.y - b.y) < 90 * 90) { if (o.rageT <= 0) n++; o.rageT = 1.1f; } if (n) { addFx(FX_RING, b.x, b.y, rgb(0xFF5020), 0.3f, 90); snd(SFX_RAGE, b.x); } }
    if ((b.mods & MOD_CURSE) && src >= 0) { Tower& t = G.tw[src]; if (t.alive && t.curseCd <= 0) { t.curse = 3; t.curseCd = 7; addFx(FX_BOLT, b.x, b.y, rgb(0xB060FF), 0.3f, 0, t.x, t.y); snd(SFX_CURSE, t.x); } }  // then safe for 4 seconds
}
static void stepBursts() {
    std::vector<Burst> now; for (size_t i = 0; i < G.bursts.size();) { G.bursts[i].t -= DT; if (G.bursts[i].t <= 0) { now.push_back(G.bursts[i]); G.bursts.erase(G.bursts.begin() + i); } else i++; }
    for (auto& u : now) {  // one that catches another sets it off a moment later, so a row of them ripples
        St s; s.dt = DT_ZAP; s.dmg = 2; int left = 14, n = (int)G.b.size();
        for (int i = 0; i < n && left > 0; i++) { Balloon& b = G.b[i]; if (b.dead || b.hidden || b.s <= 0) continue; float d = 70 + BD[b.type].r * 0.5f; if (len2(b.x - u.x, b.y - u.y) < d * d) { left--; hitB(i, s, u.src); } }
        addFx(FX_BOOM, u.x, u.y, rgb(0xA8C840), 0.3f, 70); addFx(FX_SPLAT, u.x, u.y, rgb(0x98B838), 0.5f, 90); snd(SFX_BURST, u.x);
    }
}
// Shackled ones: each looks for the next chained one ahead. In a chain the free drag along the slowed and the stunned.
static void linkChains() {
    static std::vector<int> c; c.clear(); for (int i = 0; i < (int)G.b.size(); i++) { Balloon& b = G.b[i]; b.linked = false; b.pull = 0; if (!b.dead && (b.mods & MOD_CHAIN)) c.push_back(i); }
    std::sort(c.begin(), c.end(), [](int p, int q) { const Balloon &a = G.b[p], &b = G.b[q]; return a.path != b.path ? a.path < b.path : a.s != b.s ? a.s > b.s : p < q; });
    for (size_t k = 1; k < c.size(); k++) { Balloon &a = G.b[c[k - 1]], &b = G.b[c[k]]; if (a.path == b.path && a.s - b.s < 75) { b.linked = true; b.pull = a.mv; b.lx = a.x; b.ly = a.y; } }
}
static void lanternLight() {  // who is standing in a Lanternjaw's light. A Lanternjaw is never shielded, not even by another one.
    for (auto& b : G.b) b.shade = false;
    for (auto& l : G.b) if (l.type == B_LANTERN && !l.dead && !l.hidden) for (auto& b : G.b) if (b.type != B_LANTERN && !isBoss(b.type) && len2(b.x - l.x, b.y - l.y) < 140 * 140) b.shade = true;
}
static const float PIPE_R = 105;
static void pipers() {  // who can hear a Grave Piper. A stunned one can't play, and they don't play for each other
    for (auto& b : G.b) b.hurry = false;
    for (auto& p : G.b) if (p.type == B_PIPER && !p.dead && !p.hidden && p.stunT <= 0) for (auto& b : G.b) if (b.type != B_PIPER && !isBlimp(b.type) && len2(b.x - p.x, b.y - p.y) < PIPE_R * PIPE_R) b.hurry = true;
}
static void lastWish(const Balloon& b) {  // Zapper and Smoke do their thing as they pop
    if (b.type == B_ZAPPER) {  // a shocked tower is safe from the next few, so a row of Zappers can't switch it off for good
        for (auto& t : G.tw) if (t.alive && t.type != T_FRUIT && t.shockCd <= 0 && len2(t.x - b.x, t.y - b.y) < 95 * 95) { t.stun = tmax(t.stun, 1.5f); t.shockCd = 5; addFx(FX_BOLT, b.x, b.y, rgb(0xFFE850), 0.25f, 0, t.x, t.y); }
        addFx(FX_RING, b.x, b.y, rgb(0xFFE850), 0.3f, 95); snd(SFX_SHOCK, b.x);
    }
    if (b.type == B_SMOKE) { for (auto& o : G.b) if (!o.dead && !isBlimp(o.type) && len2(o.x - b.x, o.y - b.y) < 100 * 100) o.cloakT = 2.5f; addFx(FX_PUFF, b.x, b.y, rgb(0x9890A8), 0.7f, 90); snd(SFX_PUFF, b.x); }
}
static void popAt(int i, float over, int src) {
    Balloon b = G.b[i]; bool cash = b.grown <= 0;
    countPop(src, b.type, b, cash); G.b[i].dead = true; modPop(b, src);
    if (isBoss(b.type)) { earn(500 + G.round * 20); G.shake = 1; }
    int in[32]; const int total = kidsOf(b.type, in);
    float gap = isBlimp(b.type) ? 16.f : 9.f;
    {
        for (int made = 0; made < total; made++) {
            const int k = in[made]; Balloon c = mkBalloon(k, b.mods & (MOD_REGROW | MOD_ARMOR | MOD_WRATH | MOD_CHAIN | MOD_CURSE | (isBoss(b.type) ? 0 : MOD_CAMO)), b.path, tmax(1.f, b.s - (made - (total - 1) * 0.5f) * gap));
            if (!isBoss(b.type)) { G.owes.pop_back(); c.fam = b.fam; } c.hauls = b.hauls; c.gated = b.gated;  // opening something never makes it cost more lives than leaving it alone. What a boss carries counts anew
            if (b.type == B_STINGRAY) c.mods |= MOD_CAMO;
            if (made == 0 && !isBlimp(b.type)) c.id = b.id;  // the shot that opened the parent has already hit this one
            c.glue = b.glue; c.glueT = b.glueT; c.slow = b.slow; c.slowT = b.slowT; c.dot = b.dot; c.dotT = b.dotT; c.dotCd = b.dotCd; c.dotSrc = b.dotSrc; c.vuln = b.vuln; c.vulnT = b.vulnT; c.drag = b.drag; c.hookCd = b.hookCd; c.pay = b.pay; c.stunCd = b.stunCd; c.rageT = b.rageT; c.mv = b.mv; c.bareT = b.bareT; c.gateCd = b.gateCd; if (!isBlimp(k)) c.cloakT = b.cloakT;
            c.hp -= over;
            if (c.hp <= 0) { size_t at = G.b.size(); float o = -c.hp; c.hp = 0.001f; G.b.push_back(c); popAt((int)at, tmax(0.f, o), src); } else G.b.push_back(c);
        }
    }
    lastWish(b);
}
static void hurt(int i, float dmg, int src, int bricks) {
    Balloon& b = G.b[i]; if (b.dead) return; if (b.shade) dmg *= 0.5f; if (G.markT > 0 && isBlimp(b.type)) dmg *= 1.5f; if (dmg <= 0) return;
    if (b.type == B_BRICK) { dmg = tmin(dmg, (float)bricks); snd(SFX_BRICK, b.x); for (int k = 0; k < bricks; k++) addFx(FX_BIT, b.x, b.y, rgb(k & 1 ? 0x8C3C2C : 0xB0543C), 0.5f, g_fxr.r(0, TAU), g_fxr.r(-90, 90), g_fxr.r(-120, -30)); }
    if (b.type == B_HEX) {  // the hit that breaks the shield goes no further
        b.bcd = 2.5f; if (b.ward > 0) { if (src >= 0) G.dmgBy[G.tw[src].type] += tmin(dmg, b.ward); b.ward -= dmg; if (b.ward <= 0) { b.ward = 0; addFx(FX_RING, b.x, b.y, rgb(0xF0C468), 0.3f, 40); snd(SFX_GLASS, b.x, 1.4f); } return; }
    }
    if (src >= 0) G.dmgBy[G.tw[src].type] += tmin(dmg, b.hp + 4);
    if (rung(b.type) < 0) {
        if (b.type == B_STONE) dmg = tmax(dmg - 1, tmin(dmg, 0.5f));
        b.hp -= dmg;
        if (b.hp <= 0) popAt(i, -b.hp, src);
        else if (b.type == B_ROCKET && !b.lit) { b.lit = true; b.dashT = 1.8f; snd(SFX_FUSE, b.x); }
        return;
    }
    while (dmg > 0) {
        b.hp -= dmg; if (b.hp > 0) return;
        dmg = -b.hp; bool cash = b.grown <= 0; if (b.grown > 0) b.grown--;
        countPop(src, b.type, b, cash); modPop(b, src);
        if (b.type == B_RED) { b.dead = true; return; }
        b.type = LADDER[rung(b.type) - 1]; b.hp = b.maxHp = 1; b.regT = 0;
    }
}
// Throws one back along the road. Everything that does so shares this timer, and every throw is weaker than the one before, so nothing can be held forever.
static void haul(Balloon& b, float small, float big, float boss) {
    const bool l = isBoss(b.type), m = isBlimp(b.type); const float k = tmin(l ? boss : m ? big : small, b.s) * powf(0.85f, (float)b.hauls); if (k <= 0 || b.hookCd > 0.05f) return; b.drag = tmax(b.drag, k); b.hauls++; b.hookCd = l ? 9.f : m ? 5.f : 2.5f;
}
// everything a hit can do. Returns false if it bounced off.
static bool hitB(int i, const St& s, int src) {
    Balloon& b = G.b[i]; if (b.dead) return false;
    if (b.type == B_SLICK && src >= 0 && G.tw[src].type == T_SAP) return true;  // the sap slides off
    if (immune(b, s.dt)) { addFx(FX_TINK, b.x, b.y - BD[b.type].r, rgb(0xFFFFFF), 0.25f); snd(SFX_TINK, b.x, 1); return false; }
    if (b.bub && s.dmg > 0) { b.bub = false; addFx(FX_RING, b.x, b.y, rgb(0xB0F0FF), 0.2f, BD[b.type].r * 1.7f); snd(SFX_BUBBLE, b.x); return true; }
    bool big = isBlimp(b.type), boss = isBoss(b.type);
    if (s.strip && !big && b.type > B_RED) { b.type = b.maxType = B_RED; b.hp = b.maxHp = 1; b.mods = misFlag(MF_DARK) ? MOD_CAMO : 0; b.grown = 0; b.dashT = b.rageT = 0; addFx(FX_PUFF, b.x, b.y, rgb(0xB890E0), 0.35f, 18); return true; }  // unmade: whatever was inside is gone
    if (s.knock > 0) haul(b, s.knock, s.kbig, s.kboss);
    if (s.pay > 0) b.pay = b.glueT > 0 ? tmax(b.pay, s.pay) : s.pay;
    if (s.burn > 0 && (b.dotT <= 0 || s.burn >= b.dot)) { b.dot = s.burn; b.dotCd = b.dotT > 0 ? b.dotCd : 0.5f; b.dotT = tmax(b.dotT, 3.f); b.dotSrc = src; }
    // once a stun is over the balloon gets a moment on the move, so no pile of towers can hold it still forever
    if (s.stun > 0 && b.stunCd <= 0 && !boss && (!big || src < 0 || G.tw[src].type == T_SNIPER || G.tw[src].type == T_TITAN)) { float T = s.stun * (big ? 0.6f : 1); b.stunT = tmax(b.stunT, T); b.stunCd = T + 1.1f; }
    if (s.slowT > 0) {
        float f = s.slow; if (boss) f = s.blimpSlow ? lerpf(1, f, 0.35f) : 1; else if (big) f = s.blimpSlow ? lerpf(1, f, 0.65f) : lerpf(1, f, 0.12f);
        bool sap = src >= 0 && G.tw[src].type == T_SAP;
        if (sap) { b.glue = b.glueT > 0 ? tmin(b.glue, f) : f; b.glueT = tmax(b.glueT, s.slowT); } else { b.slow = b.slowT > 0 ? tmin(b.slow, f) : f; b.slowT = tmax(b.slowT, s.slowT); }
    }
    if (s.dot > 0 && (b.dotT <= 0 || s.dot >= b.dot)) { b.dot = s.dot; b.dotCd = b.dotT > 0 ? b.dotCd : s.dotT; b.dotT = s.slowT; b.dotSrc = src; }
    float bonus = b.vulnT > 0 ? b.vuln : 0;
    if (s.vuln > 0) { b.vuln = b.vulnT > 0 ? tmax(b.vuln, s.vuln) : s.vuln; b.vulnT = tmax(b.vulnT, s.slowT > 0 ? s.slowT : 2.f); }
    float d = s.dmg; if (big) { d = d * s.bmul + s.badd; if (s.pct > 0) d += tmin(s.pct * b.maxHp * (boss ? 0.1f : 1.f), s.pcap); } if (b.shut && s.dt != DT_BLAST && s.blast <= 0) d *= 0.25f;
    if (b.type == B_WAX && s.dt == DT_HEAT && d > 0) { d = d * 3 <= b.hp ? d * 3 : d + b.hp * (2 / 3.f); addFx(FX_PUFF, b.x, b.y, rgb(0xF0D8A0), 0.3f, 22); }  // only the wax itself melts faster, not what is inside
    if (b.type == B_HEX && b.ward > 0 && s.dt == DT_ZAP) d *= 0.5f;
    if (d > 0) hurt(i, d + bonus, src, s.dt == DT_BLAST || s.blast > 0 ? 3 : 1);
    if (s.exec > 0 && big && !boss) { Balloon& e = G.b[i]; if (!e.dead && e.hp < e.maxHp * s.exec) { addFx(FX_RING, e.x, e.y, rgb(0xE8E0D0), 0.4f, 80); hurt(i, e.hp * (e.shade ? 2 : 1) + 0.01f, src); } }
    return true;
}

// ---------------------------------------------------------------- lookup grid so thousands of shots stay cheap
static const int GC = 50, GW = 24, GH = 18;
static std::vector<int> g_cell[GW * GH]; static std::vector<int> g_big;
static void buildGrid() {
    for (auto& c : g_cell) c.clear(); g_big.clear();
    for (int i = 0; i < (int)G.b.size(); i++) {
        auto& b = G.b[i]; if (b.dead || b.hidden || b.s <= 0) continue;
        if (isBlimp(b.type)) { g_big.push_back(i); continue; }
        g_cell[tclamp((int)(b.y / GC) + 1, 0, GH - 1) * GW + tclamp((int)(b.x / GC) + 1, 0, GW - 1)].push_back(i);
    }
}
template <class F> static void nearB(float x, float y, float r, F fn) {  // fn returns false to stop
    float R1 = r + 22; int x0 = tclamp((int)((x - R1) / GC) + 1, 0, GW - 1), x1 = tclamp((int)((x + R1) / GC) + 1, 0, GW - 1), y0 = tclamp((int)((y - R1) / GC) + 1, 0, GH - 1), y1 = tclamp((int)((y + R1) / GC) + 1, 0, GH - 1);
    auto test = [&](int i) { auto& b = G.b[i]; if (b.dead) return true; float d = r + BD[b.type].r; return len2(b.x - x, b.y - y) < d * d ? fn(i) : true; };
    for (size_t k = 0; k < g_big.size(); k++) if (!test(g_big[k])) return;
    for (int cy = y0; cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++) { auto& c = g_cell[cy * GW + cx]; for (size_t k = 0; k < c.size(); k++) if (!test(c[k])) return; }
}
static int blastAt(float x, float y, const St& s, int src, bool sight, uint32_t skip = 0) {
    int left = s.pierce, n = 0; St h = s;
    nearB(x, y, s.blast, [&](int i) { if (!sight && isCamo(G.b[i])) return true; if (skip && G.b[i].id == skip) return true; if (left-- <= 0) return false; if (hitB(i, h, src)) n++; return true; });
    return n;
}
static int findTarget(float x, float y, const St& s, int mode, bool blimpOnly = false) {
    int best = -1; float bv = -1e18f; float rr = s.range;
    for (int i = 0; i < (int)G.b.size(); i++) {
        auto& b = G.b[i]; if (!visible(b, s.sight) || (blimpOnly && !isBlimp(b.type))) continue;
        float R1 = rr + BD[b.type].r * 0.6f, d = len2(b.x - x, b.y - y); if (d > R1 * R1) continue;
        float prog = b.s - G.path[b.path].len, v = mode == 0 ? prog : mode == 1 ? -prog : mode == 2 ? -d : (float)(rankOf(b.type) * 1000000.0 + prog);
        if (b.type == B_DECOY) v += 1e8f;
        if (immune(b, s.dt) && s.dmg > 0) v -= 1e9f;  // don't waste shots on something that shrugs them off
        if (v > bv) { bv = v; best = i; }
    }
    return best;
}
static bool wasHit(Proj& p, uint32_t id) { int n = tmin(p.nh, 64); for (int i = 0; i < n; i++) if (p.hit[i] == id) return true; return false; }
static Proj& shoot(int kind, int src, const St& s, float x, float y, float ang, float speed, float life) {
    Proj p; p.kind = kind; p.x = x; p.y = y; p.vx = cosf(ang) * speed; p.vy = sinf(ang) * speed; p.life = p.life0 = life; p.r = s.r; p.home = 0; p.src = src; p.s = s; p.pierce = s.pierce; p.a = ang; p.b = 0; p.ox = x; p.oy = y; p.sight = s.sight; p.blimpOnly = false; p.nh = 0; p.dead = false;
    G.pr.push_back(p); return G.pr.back();
}
static void boom(float x, float y, const St& s, int src, bool sight, int col = 0xFFB040) {
    blastAt(x, y, s, src, sight); addFx(FX_BOOM, x, y, rgb(col), 0.28f, s.blast); snd(SFX_BOOM, x, 60 / (s.blast + 16));
}

// ---------------------------------------------------------------- the Lychgate's gates
// A gate is a projectile that lies on the road. ox: which road, b: how far along it, oy: strength left, life0: full strength, vx: time to the
// next bite of the spikes, vy: how long it has been down, pierce: 0 until it has hit the ground.
struct Gate { int pi, held; float load; };
static std::vector<Gate> g_gates; static std::vector<std::pair<int, int>> g_through;  // the gates that are down in this step, and which beast ran into which
static float popsIn(int type) { int in[32]; float n = 1; const int k = kidsOf(type, in); for (int i = 0; i < k; i++) n += popsIn(in[i]); return n; }
static void collectGates() {
    g_gates.clear(); g_through.clear(); if (!G.gates) return;
    for (int i = 0; i < (int)G.pr.size(); i++) if (G.pr[i].kind == PK_GATE && !G.pr[i].dead && G.pr[i].pierce) g_gates.push_back({i, 0, 0});
}
static void leanOn(int i) {  // stops one balloon at the first gate in its way
    Balloon& b = G.b[i]; b.gateS = 0; if (b.gateCd > 0) { b.gateCd -= DT; return; } if (b.hidden || b.drag > 0 || b.hopT > 0) return;
    const bool big = isBlimp(b.type), boss = isBoss(b.type); const float r = BD[b.type].r, next = b.s + b.mv * DT;
    for (int k = 0; k < (int)g_gates.size(); k++) {
        Gate& g = g_gates[k]; const Proj& p = G.pr[g.pi]; const St& s = G.tw[p.src].s; if ((int)p.ox != b.path || b.s >= p.b) continue;
        if (big && s.stops < (boss ? 2 : 1)) { if (next >= p.b - r * 0.5f) { g_through.push_back({i, k}); b.gateCd = 3; } continue; }
        if (next < p.b - 8 - r * 0.8f - tmin(g.held * 2.2f, 46.f)) continue;  // they queue up behind each other
        b.mv = 0; b.gateS = p.b; g.held++; g.load += boss ? p.life0 / (s.hold >= 2000 ? 2.5f : 1.6f) : big ? 4 + sqrtf(b.maxHp) : 1.f; return;
    }
}
static void slam(const Proj& p) {
    const Tower& t = G.tw[p.src]; const int c = t.up[2]; snd(SFX_GATE, p.x); if (c < 3) return;
    St q = t.s; q.dmg = (c >= 5 ? 250.f : c >= 4 ? 40.f : 10.f) * t.s.mul + t.s.plus; q.badd = (c >= 5 ? 1500.f : c >= 4 ? 150.f : 0.f) * t.s.mul; q.blast = 72; q.pierce = 200; q.knock = 70; q.kbig = q.kboss = 0; blastAt(p.x, p.y, q, p.src, true);
    addFx(FX_RING, p.x, p.y, rgb(0xC8B898), 0.35f, 80); addFx(FX_PUFF, p.x, p.y, rgb(0x5C5044), 0.5f, 50); G.shake = tmax(G.shake, 0.12f);
}
static void stepGates() {
    for (int k = 0; k < (int)g_gates.size(); k++) {
        Proj p = G.pr[g_gates[k].pi]; if (p.dead) continue; const int ti = p.src, n = (int)G.b.size(); Tower& t = G.tw[ti]; const St s = t.s; const int a = t.up[0], b = t.up[1], c = t.up[2];
        if (s.hold > p.life0) { p.oy += s.hold - p.life0; p.life0 = s.hold; }  // an upgrade counts for the gate that is already there
        auto leans = [&](int i) { return !G.b[i].dead && G.b[i].path == (int)p.ox && G.b[i].gateS == p.b; };
        if (g_gates[k].held) p.oy -= tmax(g_gates[k].load, p.life0 / (a >= 5 ? 12.f : a >= 4 ? 10.f : a >= 3 ? 8.f : a >= 1 ? 6.f : 5.f)) * DT;
        if (c >= 2) { const float v = c >= 5 ? 12.f : c >= 4 ? 4.f : 2.f; for (int i = 0; i < n; i++) if (leans(i)) { Balloon& o = G.b[i]; o.vuln = o.vulnT > 0 ? tmax(o.vuln, v) : v; o.vulnT = tmax(o.vulnT, 0.1f); } }
        p.vx -= DT; if (s.dmg > 0 && p.vx <= 0 && g_gates[k].held) { p.vx = 0.5f; for (int i = 0; i < n; i++) if (leans(i)) hitB(i, s, ti); }
        St q = s; q.dmg *= 4; q.badd *= 4; bool run = false;
        for (auto& w : g_through) if (w.second == k) { run = true; if (b >= 1 && !G.b[w.first].dead) hitB(w.first, q, ti); }
        if (p.oy <= 0 || run) {
            for (int i = 0; i < n; i++) if (leans(i)) {
                Balloon& o = G.b[i]; o.gateCd = 3 + 1.5f * o.gated++; o.gateS = 0; if (c >= 1 && !isBoss(o.type)) { const float f = isBlimp(o.type) ? 0.8f : 0.5f; o.slow = o.slowT > 0 ? tmin(o.slow, f) : f; o.slowT = tmax(o.slowT, 2.f); }
                if (b >= 3) hitB(i, q, ti);
            }
            p.dead = true; G.pr[g_gates[k].pi] = p; t.cd = tmax(t.cd, s.rate); slam(p);
            for (int i = 0; i < 9; i++) addFx(FX_BIT, p.x, p.y, rgb(i & 1 ? 0x5C5850 : 0x2C2824), 0.6f, g_fxr.r(0, TAU), g_fxr.r(-120, 120), g_fxr.r(-150, 20)); continue;
        }
        G.pr[g_gates[k].pi] = p;
    }
}
static void dropGate(int ti) {  // on the bit of road that is closest to the tower and has no gate yet
    Tower& t = G.tw[ti]; if (t.cd > 0) return; int mine = 0; for (auto& p : G.pr) mine += p.kind == PK_GATE && p.src == ti && !p.dead; if (mine >= t.s.shots) return;
    const MapDef& m = MD[G.map]; float best = t.s.range * t.s.range, at = 0; int lane = -1;
    for (int k = 0; k < G.nPath; k++) for (int i = 15; i < (int)G.path[k].x.size() - 15; i += 2) {
        const float x = G.path[k].x[i], y = G.path[k].y[i], s = i * PathLine::STEP, L = G.path[k].len, d = len2(x - t.x, y - t.y); if (d >= best || x < 12 || y < 12 || x > 988 || y > 708 || inTun(m, s, L) || inTun(m, s - 14, L) || inTun(m, s + 14, L)) continue;
        bool near = false; for (auto& p : G.pr) if (p.kind == PK_GATE && !p.dead && (((int)p.ox == k && fabsf(p.b - s) < 70) || len2(p.x - x, p.y - y) < 44 * 44)) { near = true; break; } if (near) continue; best = d; lane = k; at = s;
    }
    if (lane < 0) { t.cd = 1; return; }
    float x, y, x2, y2; pathAt(lane, at, x, y); pathAt(lane, at + 6, x2, y2); Proj& p = shoot(PK_GATE, ti, t.s, x, y, atan2f(y2 - y, x2 - x), 0, 1); p.ox = (float)lane; p.b = at; p.oy = p.life0 = t.s.hold; p.vx = p.vy = 0; p.pierce = 0; t.kick = 1; t.cd = G.active ? t.s.rate : 0.5f;
}

// ---------------------------------------------------------------- towers act
static void swallow(int i, int ti) {  // whole, with everything inside. Nothing it could do as it pops happens.
    Balloon& b = G.b[i]; const float n = popsIn(b.type), paid = tmax(0.f, n - b.grown); G.b[i].dead = true; G.pops += (long long)n; G.tw[ti].pops += (long long)n; G.dmgBy[T_MAW] += layersLeft(b.type, b.hp);
    earn(paid * (G.round > 60 ? 0.25 : G.round > 45 ? 0.6 : 1) * (b.glueT > 0 ? 1 + b.pay : 1) * (G.robT > 0 ? 2 : 1)); b.mods &= MOD_GILD; modPop(b, ti);
}
static void mawStep(int ti) {
    Tower& t = G.tw[ti]; const St s = t.s; const int b = t.up[1], c = t.up[2];
    for (size_t i = 0; i < t.locks.size();) { t.locks[i].heat -= t.pace; if (t.locks[i].heat <= 0) t.locks.erase(t.locks.begin() + i); else i++; }
    if (!G.active) return;
    if (c >= 2 && t.cd2 <= 0) {  // the water itself
        St q = s; q.dmg = c >= 5 ? 100.f : c >= 4 ? 12.f : c >= 3 ? 3.f : 0.f; if (q.dmg > 0) q.dmg = q.dmg * (t.horror ? hungerOf(t) : 1) + s.plus; q.badd = 0; q.slow = c >= 3 ? 0.5f : 0.7f; q.slowT = 1.3f; q.blimpSlow = c >= 4; q.blast = s.range; q.pierce = 400; blastAt(t.x, t.y, q, ti, s.sight); t.cd2 = 1;
    }
    if (t.cd > 0) return; int bit = 0; std::vector<int> used;
    while ((int)t.locks.size() < s.shots) {
        int g = -1; float v0 = -1e18f; for (int i = 0; i < (int)G.b.size(); i++) {
            auto& q = G.b[i]; if (!visible(q, s.sight)) continue; const float R1 = s.range + BD[q.type].r * 0.6f, d = len2(q.x - t.x, q.y - t.y); if (d > R1 * R1 || std::find(used.begin(), used.end(), i) != used.end()) continue;
            const float prog = q.s - G.path[q.path].len; float v = t.tgt == 0 ? prog : t.tgt == 1 ? -prog : t.tgt == 2 ? -d : rankOf(q.type) * 1e6f + prog; if (isBlimp(q.type)) v += b >= 3 ? 1e9f : -1e9f; if (q.type == B_DECOY) v += 1e8f; if (v > v0) { v0 = v; g = i; } }
        if (g < 0) break; used.push_back(g); Balloon& q = G.b[g]; float chew = s.rate; const bool big = isBlimp(q.type); addFx(FX_HOOK, t.x, t.y, rgb(0xB85048), 0.3f, 1, q.x, q.y); t.ang = atan2f(q.y - t.y, q.x - t.x); bit++;
        if (!big || (b >= 5 && !isBoss(q.type) && q.hp < q.maxHp * 0.3f)) { chew *= 1 + 0.06f * tmin((float)layersLeft(q.type, 1), 100.f); addFx(FX_POP, q.x, q.y, rgb(BCOL[q.type]), 0.14f, BD[q.type].r); swallow(g, ti); }
        else { St h = s; h.badd += s.plus; hitB(g, h, ti); }
        t.locks.push_back({0, chew, 0, 0, false});
    }
    if (bit) { t.kick = 1; snd(SFX_GULP, t.x, b >= 3 ? 0.8f : 1); } t.cd = bit ? 0.12f : 0.08f;
}
static void omenStep(int ti) {
    Tower& t = G.tw[ti]; if (t.cd > 0) return; const St s = t.s; const int a = t.up[0], c = t.up[2]; if (!G.active) { t.locks.clear(); return; }
    const float top = a >= 5 ? 10.f : a >= 4 ? 8.f : 6.f, keep = t.legend ? 1.f : a >= 2 ? 0.5f : 0.f; std::vector<float> rest; const bool had = !t.locks.empty();
    std::vector<Lock> dead; for (size_t k = 0; k < t.locks.size();) {
        Lock& l = t.locks[k]; int g = -1; for (int i = 0; i < (int)G.b.size(); i++) if (!G.b[i].dead && G.b[i].id == l.id) { g = i; break; }
        if (g >= 0) { const Balloon& q = G.b[g]; const float R1 = s.range * 1.08f + BD[q.type].r * 0.6f; l.x = q.x; l.y = q.y; l.leaving = q.s > G.path[q.path].len - 60; if (visible(q, s.sight) && len2(q.x - t.x, q.y - t.y) < R1 * R1) { k++; continue; } }
        else if (!l.leaving) dead.push_back(l);
        rest.push_back(l.heat * keep); t.locks.erase(t.locks.begin() + k);
    }
    if (c >= 3) for (auto& l : dead) { St q = s; q.dmg = (c >= 5 ? 400.f : c >= 4 ? 60.f : 15.f) * s.mul + s.plus; q.badd = 0; q.blast = c >= 5 ? 130.f : c >= 4 ? 95.f : 65.f; q.pierce = 60; blastAt(l.x, l.y, q, ti, s.sight); addFx(FX_RING, l.x, l.y, rgb(0x90B838), 0.35f, q.blast); addFx(FX_PUFF, l.x, l.y, rgb(0x283018), 0.5f, q.blast * 0.6f); }
    std::sort(rest.begin(), rest.end(), [](float p, float q) { return p > q; }); size_t next = 0;
    while ((int)t.locks.size() < s.shots) {
        int g = -1; float v0 = -1e18f; for (int i = 0; i < (int)G.b.size(); i++) {
            auto& q = G.b[i]; if (!visible(q, s.sight)) continue; const float R1 = s.range + BD[q.type].r * 0.6f, d = len2(q.x - t.x, q.y - t.y); if (d > R1 * R1) continue; bool on = false; for (auto& l : t.locks) on |= l.id == q.id; if (on) continue;
            const float prog = q.s - G.path[q.path].len; float v = t.tgt == 0 ? prog : t.tgt == 1 ? -prog : t.tgt == 2 ? -d : rankOf(q.type) * 1e6f + prog; if (q.type == B_DECOY) v += 1e8f; if (v > v0) { v0 = v; g = i; } }
        if (g < 0) break; t.locks.push_back({G.b[g].id, next < rest.size() ? rest[next] : 0.f, G.b[g].x, G.b[g].y, false}); next++;
    }
    if (t.locks.empty()) { t.cd = 0.1f; t.heat = keep > 0 && !rest.empty() ? rest[0] : tmax(0.f, t.heat - 0.1f); return; }
    if (!had) { snd(SFX_OMEN, t.x); if (keep > 0) t.locks[0].heat = tmax(t.locks[0].heat, t.heat); } t.heat = 0; float x = 0, y = 0;
    for (size_t k = 0; k < t.locks.size(); k++) {
        Lock& l = t.locks[k]; for (int i = 0; i < (int)G.b.size(); i++) if (!G.b[i].dead && G.b[i].id == l.id) { const float m = tmin(top, 1 + l.heat); St q = s; q.dmg *= m; q.badd *= m; if (k == 0) { x = G.b[i].x; y = G.b[i].y; t.ang = atan2f(y - t.y, x - t.x); } hitB(i, q, ti); break; }
        l.heat = tmin(l.heat + 0.5f, top - 1); if (k == 0) t.heat = l.heat;
    }
    t.cd = s.rate;
}
static void tollBell(int ti) {
    Tower& t = G.tw[ti]; if (t.cd > 0 || !G.active) return; bool any = false; for (auto& b : G.b) if (!b.dead && !b.hidden && b.s > 0) { any = true; break; } if (!any) return;
    const St s = t.s; const int a = t.up[0], b = t.up[1], c = t.up[2], n = (int)G.b.size();
    for (int i = 0; i < n; i++) { Balloon& o = G.b[i]; if (o.dead || o.hidden || o.s <= 0) continue; o.bareT = tmax(o.bareT, s.hold); if (a >= 2) o.bub = false; if (b >= 2) { o.mods &= ~(MOD_REGROW | MOD_CHAIN | MOD_WRATH | MOD_CURSE); o.rageT = 0; } hitB(i, s, ti); }
    static const float by[] = {1, 1, 1.3f, 1.4f, 1.5f, 2}, len[] = {0, 0, 2, 3, 4.5f, 7}; if (c >= 2) for (auto& u : G.tw) if (u.alive && u.type != T_BELL && len2(u.x - t.x, u.y - t.y) < s.range * s.range) { u.wakeBy = u.wakeT > 0 ? tmax(u.wakeBy, by[c]) : by[c]; u.wakeT = tmax(u.wakeT, len[c]); addFx(FX_RING, u.x, u.y, rgb(0xD8C070), 0.5f, 32); }
    t.cd = s.rate; t.kick = 1; addFx(FX_TOLL, t.x, t.y, rgb(a >= 4 ? 0xE07838 : 0xC8B070), 1.3f, 1100); snd(SFX_BELL, t.x, a >= 3 ? 0.75f : 1); if (a >= 3) G.shake = tmax(G.shake, 0.15f);
}
static void orbitPos(const Tower& t, int k, int j, float& x, float& y) {
    float rad = t.s.range * (t.up[0] < 4 ? 0.72f : 0.40f + 0.27f * k), an = t.orb * (k == 1 ? -1 : 1) + k * 2 + j * TAU / t.s.shots;
    x = t.x + cosf(an) * rad; y = t.y + sinf(an) * rad;
}
static void fire(int ti) {
    Tower& t = G.tw[ti]; St s = t.s; const int a = t.up[0], b = t.up[1], c = t.up[2];
    if (t.type == T_DRUMS || t.type == T_FRUIT) return;
    if (t.type == T_GATE) { dropGate(ti); return; } if (t.type == T_OMEN) { omenStep(ti); return; } if (t.type == T_BELL) { tollBell(ti); return; } if (t.type == T_MAW) { mawStep(ti); return; }
    if (t.type == T_JAR) {  // t.heat counts the souls
        const float need = a >= 4 ? 8.f : a >= 2 ? 14.f : 20.f; t.heat = tmin(t.heat, need * 3); if (t.cd > 0 || !G.active || t.heat < need || G.b.empty()) return;
        t.heat -= need; t.cd = s.rate; t.kick = 1; for (int i = 0; i < s.shots; i++) shoot(PK_GHOST, ti, s, t.x, t.y - 10, -PI / 2 + (i - (s.shots - 1) * 0.5f) * tmin(0.5f, TAU / s.shots), s.speed, 2.6f).home = 7; snd(SFX_SOULS, t.x); return;
    }
    if (t.type == T_HOUND) {  // runs up the road from the last bit of it in reach, if there is anything to meet
        if (t.cd > 0 || !G.active) return; const float dist = s.speed * 2.6f; int lane = -1; float from = 0, bv = -1e9f;
        for (int k = 0; k < G.nPath; k++) {
            const PathLine& P = G.path[k]; int i = (int)P.x.size() - 1; while (i > 0 && len2(P.x[i] - t.x, P.y[i] - t.y) > s.range * s.range) i -= 2; if (i <= 0) continue; float s0 = i * PathLine::STEP;
            for (auto& q : G.b) if (q.path == k && visible(q, s.sight) && q.s < s0 + 8 && q.s > s0 - dist && q.s - P.len > bv) { bv = q.s - P.len; lane = k; from = s0; }
        }
        if (lane < 0) { t.cd = 0.15f; return; }
        for (int i = 0; i < s.shots; i++) { Proj& p = shoot(PK_HOUND, ti, s, t.x, t.y, 0, 0, 2.6f); p.b = tmax(2.f, from - i * 26); p.ox = (float)lane; pathAt(lane, p.b, p.x, p.y); }
        float x, y; pathAt(lane, from, x, y); t.ang = atan2f(y - t.y, x - t.x); t.cd = s.rate; t.kick = 1; snd(SFX_HOUND, t.x, b >= 3 ? 0.75f : 1); return;
    }
    if (t.type == T_HOOK) {
        if (t.cd > 0 || !G.active) return; int thrown = 0; std::vector<int> used;
        for (int n = 0; n < s.shots; n++) {
            int g = -1; float v0 = -1e18f; for (int i = 0; i < (int)G.b.size(); i++) {
                auto& q = G.b[i]; if (!visible(q, s.sight) || q.s < 60) continue; float R1 = s.range + BD[q.type].r * 0.6f; if (len2(q.x - t.x, q.y - t.y) > R1 * R1 || std::find(used.begin(), used.end(), i) != used.end()) continue;
                float prog = q.s - G.path[q.path].len, v = t.tgt == 0 ? prog : t.tgt == 1 ? -prog : t.tgt == 2 ? -len2(q.x - t.x, q.y - t.y) : rankOf(q.type) * 1e6f + prog; const bool can = q.hookCd <= 0 && (isBoss(q.type) ? s.kboss : isBlimp(q.type) ? s.kbig : 1.f) > 0; if (!can) v -= 1e9f; if (q.type == B_DECOY) v += 1e8f; if (v > v0) { v0 = v; g = i; } }
            if (g < 0) break; used.push_back(g); addFx(FX_HOOK, t.x, t.y, rgb(0xC8C0B0), 0.32f, 0, G.b[g].x, G.b[g].y); t.ang = atan2f(G.b[g].y - t.y, G.b[g].x - t.x); thrown++; hitB(g, s, ti);
        }
        if (thrown) { t.cd = s.rate; t.kick = 1; snd(SFX_HOOK, t.x); } else t.cd = 0.1f; return;
    }
    if (t.type == T_PLANE) {
        t.orb += DT * 1.05f; float lx = 330 * sinf(t.orb), ly = 210 * sinf(t.orb * 2) * 0.8f;  // figure eight over the middle of the map
        float hx = lerpf(t.x, 500, 0.7f), hy = lerpf(t.y, 360, 0.7f), nx = hx + lx, ny = hy + ly;
        if (t.px == 0 && t.py == 0) { t.px = t.x; t.py = t.y; }
        float ox = t.px, oy = t.py; t.px += (nx - t.px) * 0.10f; t.py += (ny - t.py) * 0.10f; if (len2(t.px - ox, t.py - oy) > 0.01f) t.ang = atan2f(t.py - oy, t.px - ox);
        if (!G.active || G.b.empty()) { t.cd = tmin(t.cd, 0.3f); return; }
        if (t.cd <= 0) { t.cd += s.rate; for (int i = 0; i < s.shots; i++) shoot(PK_PIN, ti, s, t.px, t.py, t.ang + (i + 0.5f) * TAU / s.shots, s.speed, 0.75f); snd(SFX_PLANE, t.px); }
        St m = s; m.dt = s.any ? DT_ZAP : DT_BLAST;
        if (c >= 1 && t.cd4 <= 0) {
            St q = s; q.range = 5000; q.speed = 900; q.r = 6; q.dmg = (c >= 5 ? 60.f : c >= 4 ? 14.f : c >= 3 ? 4.f : 1.f) * s.mul + (t.legend ? 0 : s.plus); q.pierce = c >= 3 ? 3 : 1; if (c >= 3) q.dt = DT_ZAP; const int n = c >= 5 ? 10 : c >= 4 ? 6 : c >= 3 ? 3 : 1; int tg = findTarget(t.px, t.py, q, 2);
            if (tg >= 0) { float an = atan2f(G.b[tg].y - t.py, G.b[tg].x - t.px); for (int i = 0; i < n; i++) shoot(PK_BULLET, ti, q, t.px, t.py, an + (i - (n - 1) * 0.5f) * 0.06f, q.speed, 1.1f); t.cd4 = (c >= 5 ? 0.16f : c >= 2 ? 0.25f : 0.5f) * s.quick; snd(SFX_DART, t.px, 1.5f); }
        }
        if (b >= 1 && t.cd2 <= 0) { t.cd2 = 1.6f * s.quick; m.blast = b >= 5 ? 95.f : b >= 2 ? 66.f : 48.f; m.dmg = (b >= 5 ? 16.f : b >= 2 ? 3.f : 1.f) + s.plus; m.pierce = b >= 2 ? 40 : 22; m.shots = 1; shoot(PK_DROP, ti, m, t.px, t.py, t.ang, 60, 0.45f); }
        if (b >= 3 && t.cd3 <= 0) {
            St q = m; q.dt = DT_ZAP; q.dmg = 0; q.badd = (b >= 5 ? 180.f : b >= 4 ? 90.f : 40.f) * s.mul; q.blast = 0; q.pierce = 1; q.range = 5000; int tg = findTarget(t.px, t.py, q, 3, true);
            if (tg >= 0) { t.cd3 = (b >= 4 ? 0.8f : 1.3f) * s.quick; q.dmg = 1 + s.plus; q.r = 8; for (int i = 0; i < (b >= 5 ? 6 : b >= 4 ? 4 : 1); i++) { Proj& p = shoot(PK_ROCKET, ti, q, t.px, t.py, t.ang + (i - 1.5f) * 0.5f, 420, 3); p.home = 7; p.blimpOnly = true; } }
        }
        return;
    }
    if (t.type == T_RANG && a >= 3) {  // the circling boomerangs: always there while a round is on
        t.orb += DT * (a >= 4 ? 5.2f : 4.4f) * (1.3f / tmax(0.2f, s.rate)) * 0.8f; int rings = a >= 4 ? 3 : 1;
        if (t.cd > 0) return;
        t.cd += 0.08f;  // about one hit per pass on a small balloon, several on a blimp
        for (int k = 0; k < rings; k++) for (int j = 0; j < s.shots; j++) {
            float px, py; orbitPos(t, k, j, px, py); St h = s; h.blast = s.r; h.pierce = 30; blastAt(px, py, h, ti, s.sight);
        }
        return;
    }
    if (t.type == T_TITAN && b >= 3 && t.cd2 <= 0 && G.active) {
        St h = s; h.dt = DT_ZAP; h.dmg = (b >= 5 ? 2500.f : b >= 4 ? 400.f : 30.f) + s.plus; h.stun = b >= 4 ? 1.0f : 0.8f; h.blast = s.range; h.pierce = 400; h.sight = true; bool any = false;
        nearB(t.x, t.y, s.range, [&](int) { any = true; return false; });
        if (any) { t.cd2 = (b >= 5 ? 1.5f : 2.5f) * s.quick; if (b >= 4) nearB(t.x, t.y, s.range, [&](int i) { int ty = G.b[i].type; if (isBlimp(ty)) haul(G.b[i], 0, 90 * tmin(1.f, 26 / BD[ty].r), 36); return true; }); blastAt(t.x, t.y, h, ti, true); addFx(FX_RING, t.x, t.y, rgb(0xE8D8A0), 0.4f, s.range); G.shake = tmax(G.shake, 0.35f); snd(SFX_STOMP, t.x); }
    }
    if (t.type == T_MILL) {
        if (!G.active || t.cd > 0) return;
        // a random bit of road in reach
        for (int n = 0; n < s.shots; n++) {
            std::vector<std::pair<int, int>> at;
            for (int k = 0; k < G.nPath; k++) for (int i = 5; i < (int)G.path[k].x.size() - 2; i += 3) if (len2(G.path[k].x[i] - t.x, G.path[k].y[i] - t.y) < s.range * s.range && G.path[k].x[i] > 5 && G.path[k].y[i] > 5) at.push_back({k, i});
            if (at.empty()) return;
            int mine = 0; for (auto& p : G.pr) if (p.kind == PK_SPIKES && p.src == ti && !p.dead) mine++;
            if (mine >= 36 * s.shots) return;
            auto w = at[G.rng.u() % at.size()]; float x = G.path[w.first].x[w.second] + G.rng.r(-8, 8), y = G.path[w.first].y[w.second] + G.rng.r(-8, 8);
            Proj& p = shoot(PK_SPIKES, ti, s, x, y, 0, 0, (a >= 4 ? 120.f : 55.f) * (c >= 2 ? 3 : 1)); p.a = G.rng.r(0, TAU); p.ox = t.x; p.oy = t.y; p.sight = true; t.ang = atan2f(y - t.y, x - t.x);
        }
        t.cd += s.rate; t.kick = 1; snd(SFX_SPIKES, t.x); return;
    }
    if (t.type == T_MAGE && G.active) {
        const int heat = s.any ? DT_ZAP : DT_HEAT; St hs = s; hs.dt = heat;  // fire aims with its own weakness in mind
        St plain = s; plain.pct = 0; plain.strip = false;  // the word that unmakes is only in the bolts
        if (a >= 1 && t.cd2 <= 0) { int g = findTarget(t.x, t.y, hs, t.tgt); if (g >= 0) { St f = plain; f.dt = heat; f.blast = 38; f.pierce = 14; f.dmg = 1.f + tmax(0.f, s.dmg - 1); shoot(PK_FIREBALL, ti, f, t.x, t.y, atan2f(G.b[g].y - t.y, G.b[g].x - t.x), 420, 1); t.cd2 = 2.2f * s.rate; snd(SFX_FIRE, t.x); } }
        if (a >= 2 && t.cd3 <= 0) {
            int g = findTarget(t.x, t.y, s, 0);
            if (g >= 0) { St f = plain; f.dt = heat; f.dmg = (a >= 5 ? 25.f : a >= 4 ? 6.f : a >= 3 ? 2.f : 1.f) + s.plus; f.r = a >= 4 ? 46.f : 32.f; float lead = tmin(G.b[g].s + 50, G.path[G.b[g].path].len), x, y; pathAt(G.b[g].path, lead, x, y); Proj& p = shoot(PK_WALL, ti, f, x, y, 0, 0, 4.5f); p.sight = s.sight; t.cd3 = 5.5f * s.rate; }
        }
        auto storm = [&]() {  // Storm Caller: lightning that jumps
            int g = findTarget(t.x, t.y, s, t.tgt); if (g < 0) return false;
            St f = plain; f.dmg = (b >= 5 ? 50.f : b >= 4 ? 12.f : 2.f) + (s.dmg - 1); f.badd += b >= 5 ? 600.f : b >= 4 ? 60.f : 0.f; int jumps = b >= 5 ? 60 : b >= 4 ? 30 : 12; float x = t.x, y = t.y; t.ang = atan2f(G.b[g].y - y, G.b[g].x - x); std::vector<uint32_t> seen;
            while (g >= 0 && jumps-- > 0) {
                float nx = G.b[g].x, ny = G.b[g].y; seen.push_back(G.b[g].id);
                if (!g_headless) { addFx(FX_BOLT, x, y, rgb(0xBDE8FF), 0.13f, 0, nx, ny); }
                if (b >= 4 && !isBlimp(G.b[g].type) && G.rng.f() < 0.35f) haul(G.b[g], 160, 0, 0);
                hitB(g, f, ti); x = nx; y = ny; int nb = -1; float bd = 100 * 100;
                nearB(x, y, 90, [&](int i) { if (!s.sight && isCamo(G.b[i])) return true; for (uint32_t q : seen) if (q == G.b[i].id) return true; float d = len2(G.b[i].x - x, G.b[i].y - y); if (d < bd) { bd = d; nb = i; } return true; });
                g = nb;
            }
            t.kick = 1; snd(SFX_ZAP, t.x); return true;
        };
        if (t.horror && t.cd4 <= 0 && storm()) t.cd4 = s.rate * 1.1f;  // a horror does it all, one thing on top of the other
        if (a >= 3) {  // Flame Breath replaces the bolt with a stream of flame
            if (t.cd > 0) return; int g = findTarget(t.x, t.y, a >= 4 ? s : hs, t.tgt); if (g < 0) return;
            t.ang = atan2f(G.b[g].y - t.y, G.b[g].x - t.x); St f = plain; f.dt = a >= 4 ? DT_ZAP : heat; f.dmg = (a >= 5 ? 35.f : a >= 4 ? 8.f : 2.f) + (s.dmg - 1); f.pierce = (a >= 4 ? 9 : 5) + (b >= 1 ? 4 : 0); f.r = 11; shoot(PK_FLAME, ti, f, t.x, t.y, t.ang + G.rng.r(-0.12f, 0.12f), 480, s.range / 480 + 0.05f); t.cd += s.rate * (a >= 4 ? 0.07f : 0.13f); t.kick = 0.4f; return;
        }
        if (b >= 3) { if (t.cd > 0) return; if (storm()) t.cd += s.rate * 1.1f; return; }
    }
    if (t.cd > 0 || !G.active) return;
    if (t.type == T_TACK) {
        bool any = false; nearB(t.x, t.y, s.range * 0.95f, [&](int i) { if (visible(G.b[i], s.sight)) { any = true; return false; } return true; }); if (!any) return;
        t.cd += s.rate; t.kick = 1; snd(a >= 3 ? SFX_FIRE : SFX_TACKS, t.x);
        if (a >= 3) { St h = s; h.blast = s.range - 8; blastAt(t.x, t.y, h, ti, s.sight); addFx(FX_RING, t.x, t.y, rgb(0xFF8A30), 0.3f, s.range); return; }
        for (int i = 0; i < s.shots; i++) shoot(b >= 3 ? PK_BLADE : PK_TACK, ti, s, t.x, t.y, i * TAU / s.shots + 0.2f, s.speed, s.range / s.speed); return;
    }
    if (t.type == T_SNOW) {
        bool any = false; nearB(t.x, t.y, s.range * 0.95f, [&](int i) { if (visible(G.b[i], s.sight)) { any = true; return false; } return true; }); if (!any) return;
        float per = lvl(t, 1, 3) ? 0.45f * (s.rate / 2.2f) + 0.1f : s.rate; t.cd += per; t.kick = 1; St h = s; h.blast = s.range - 6; if (lvl(t, 1, 3)) h.dmg *= 0.5f;
        blastAt(t.x, t.y, h, ti, s.sight); addFx(FX_SNOW, t.x, t.y, rgb(0xE8F6FF), 0.6f, s.range); snd(SFX_SNOW, t.x); return;
    }
    if (t.type == T_HERO && G.hero == H_NANA) {  // the clock. Never faster than the moment every balloon gets after being thrown back.
        bool any = false; nearB(t.x, t.y, s.range * 0.95f, [&](int i) { if (visible(G.b[i], s.sight)) { any = true; return false; } return true; }); if (!any) return;
        t.cd += tmax(s.rate, 2.52f); t.kick = 1; St h = s; h.blast = s.range - 6; blastAt(t.x, t.y, h, ti, s.sight); addFx(FX_RING, t.x, t.y, rgb(0x9CB8D8), 0.5f, s.range); snd(SFX_TICK, t.x); return;
    }
    int g;
    if (t.type == T_SAP) {  // skip balloons that already carry fresh sap
        g = -1; float bv = -1e18f; for (int i = 0; i < (int)G.b.size(); i++) { auto& q = G.b[i]; if (!visible(q, s.sight) || q.type == B_SLICK || len2(q.x - t.x, q.y - t.y) > s.range * s.range) continue; float prog = q.s - G.path[q.path].len, v = (t.tgt == 3 ? rankOf(q.type) * 1e6f : 0) + (t.tgt == 1 ? -prog : prog) - (q.glueT > s.slowT * 0.3f ? 1e8f : 0); if (v > bv) { bv = v; g = i; } }
        if (g >= 0 && G.b[g].glueT > s.slowT * 0.3f) return;
    } else g = findTarget(t.x, t.y, s, t.tgt);
    if (g < 0) return;
    float tx = G.b[g].x, ty = G.b[g].y, dist = sqrtf(len2(tx - t.x, ty - t.y));
    if (t.type != T_SNIPER && s.speed > 0) {  // aim where it will be
        float tt = dist / s.speed, f = G.b[g].mv; pathAt(G.b[g].path, G.b[g].s + f * tt, tx, ty); dist = sqrtf(len2(tx - t.x, ty - t.y));
    }
    if (t.type == T_TITAN && c >= 1) {  // the longer it fires, the faster. Faster than one step can show turns into damage instead.
        static const float top[] = {0, 0.3f, 0.6f, 1.5f, 2, 3}; t.heat = tmin(1.f, t.heat + s.rate / 5); s.rate /= 1 + top[c] * t.heat; if (s.rate < DT) { s.dmg *= DT / s.rate; s.badd *= DT / s.rate; s.rate = DT; }
    }
    float an = atan2f(ty - t.y, tx - t.x); t.ang = an; t.cd += s.rate; t.kick = 1;
    float life = (s.range + 40) / s.speed;
    switch (t.type) {
    case T_DART: for (int i = 0; i < s.shots; i++) shoot(PK_DART, ti, s, t.x, t.y, an + (i - (s.shots - 1) * 0.5f) * 0.13f, s.speed, life * 1.2f); snd(SFX_DART, t.x, a >= 3 ? 0.7f : 1); break;
    case T_RANG: for (int i = 0; i < s.shots; i++) { Proj& p = shoot(PK_RANG, ti, s, t.x, t.y, an + (i - (s.shots - 1) * 0.5f) * 0.42f, 0, 0.75f); p.b = s.range; } snd(SFX_RANG, t.x); break;
    case T_CANNON: for (int i = 0; i < s.shots; i++) { Proj& p = shoot(PK_SHELL, ti, s, t.x, t.y, an + (i - (s.shots - 1) * 0.5f) * (c >= 3 ? 0.10f : 0.22f), s.speed, tmax(0.05f, dist / s.speed + (c >= 3 ? 0 : 0.25f))); p.b = 0; } snd(SFX_CANNON, t.x, c >= 3 ? 0.75f : 1); break;
    case T_SAP: shoot(PK_SAP, ti, s, t.x, t.y, an, s.speed, life * 1.2f).home = 5; snd(SFX_SAP, t.x); break;
    case T_SNIPER: { addFx(FX_TRACER, t.x + cosf(an) * 22, t.y + sinf(an) * 22, rgb(0xE8FFC0), 0.10f, 0, tx, ty); std::vector<uint32_t> seen; seen.push_back(G.b[g].id); float jx = G.b[g].x, jy = G.b[g].y; hitB(g, s, ti); snd(SFX_SNIPE, t.x, a >= 3 ? 0.6f : 1);
        for (int j = 0; j < s.jumps; j++) { int nb = -1; float bd = 1e9f; nearB(jx, jy, 130, [&](int i) { if (!s.sight && isCamo(G.b[i])) return true; for (uint32_t q : seen) if (q == G.b[i].id) return true; float d = len2(G.b[i].x - jx, G.b[i].y - jy); if (d < bd) { bd = d; nb = i; } return true; }); if (nb < 0) break; float nx = G.b[nb].x, ny = G.b[nb].y; addFx(FX_TRACER, jx, jy, rgb(0xFFE0A0), 0.16f, 0, nx, ny); seen.push_back(G.b[nb].id); hitB(nb, s, ti); jx = nx; jy = ny; } } break;
    case T_BOAT: for (int i = 0; i < s.shots; i++) shoot(PK_PELLET, ti, s, t.x, t.y, an + (i - (s.shots - 1) * 0.5f) * (s.shots > 6 ? 0.2f : 0.26f), s.speed, 0.85f).home = 4.5f;
        if (a >= 3) for (int i = 0; i < (a >= 5 ? 8 : a >= 4 ? 4 : 1); i++) { St h = s; h.dt = s.dt == DT_ZAP ? DT_ZAP : DT_BLAST; h.blast = 46; h.pierce = 24; h.dmg = (a >= 4 ? 5.f : 3.f) + s.plus; h.badd = (a >= 5 ? 300.f : a >= 4 ? 50.f : 15.f) * s.mul; h.r = 7; shoot(PK_TORPEDO, ti, h, t.x, t.y, an + (i - (a >= 5 ? 3.5f : a >= 4 ? 1.5f : 0)) * 0.3f, 380, 1.1f).home = 6; }
        snd(SFX_BOAT, t.x); break;
    case T_MAGE: for (int i = 0; i < s.shots; i++) shoot(PK_BOLT, ti, s, t.x, t.y, an + (i - (s.shots - 1) * 0.5f) * 0.3f, s.speed, 0.9f).home = 6; snd(SFX_MAGIC, t.x); break;
    case T_TITAN: for (int i = 0; i < s.shots; i++) { float o = s.shots > 1 ? (i ? 8.f : -8.f) : 0; shoot(a >= 1 ? PK_LASER : PK_BULLET, ti, s, t.x - sinf(an) * o, t.y + cosf(an) * o, an, s.speed, life); } snd(a >= 1 ? SFX_LASER : SFX_DART, t.x, 1.3f); break;
    case T_HERO: { static const int pk[] = {PK_NUT, PK_FIREBALL, PK_SAP, PK_COIN, PK_AXE}, sf[] = {SFX_SLING, SFX_FIRE, SFX_SAP, SFX_COIN, SFX_AXE}; static const float gap[] = {0.12f, 0.30f, 0.12f, 0.12f, 0.05f}; const int k = tmin(heroKind(), (int)H_AXE);
        for (int i = 0; i < s.shots; i++) shoot(pk[k], ti, s, t.x, t.y, an + (i - (s.shots - 1) * 0.5f) * gap[k], s.speed, life * 1.2f); snd(sf[k], t.x); } break;
    }
}
static void stepProj(size_t pi) {
    Proj p = G.pr[pi]; if (p.dead) return;  // work on a copy: hits can add projectiles
    if (p.kind == PK_GATE) { p.vy += DT; const bool lands = !p.pierce && p.vy >= 0.22f; if (lands) p.pierce = 1; G.pr[pi] = p; if (lands) slam(p); return; }  // the rest is in stepGates
    p.life -= DT;
    if (p.kind == PK_RANG) {
        float k = 1 - p.life / p.life0, d = sinf(tclamp(k, 0.f, 1.f) * PI) * p.b; if (k > 0.5f && p.b > 0 && !p.blimpOnly) { p.nh = 0; p.pierce = p.s.pierce; p.blimpOnly = true; }
        p.x = p.ox + cosf(p.a) * d; p.y = p.oy + sinf(p.a) * d; if (p.life <= 0) p.dead = true;
    } else if (p.kind == PK_WALL) {
        p.b -= DT; if (p.b <= 0) { p.b = 0.3f; St h = p.s; h.blast = p.r; h.pierce = 60; blastAt(p.x, p.y, h, p.src, p.sight); }
        if (p.life <= 0) p.dead = true; G.pr[pi] = p; return;
    } else if (p.kind == PK_SPIKES) {
        if (p.life <= 0) p.dead = true;
        if (p.life0 - p.life < 0.3f) { G.pr[pi] = p; return; }  // still in the air
    } else if (p.kind == PK_HOUND) {  // p.b: how far along the road it is, p.ox: which road
        float x = p.x, y = p.y; p.b -= p.s.speed * DT; if (p.life <= 0 || p.b < 4) { p.dead = true; G.pr[pi] = p; return; }
        pathAt((int)p.ox, p.b, p.x, p.y); if (len2(p.x - x, p.y - y) > 0.01f) p.a = atan2f(p.y - y, p.x - x);
    } else {
        if (p.home > 0) {
            int g = -1; float bd = p.blimpOnly ? 1e9f : 190 * 190;
            for (int i = 0; i < (int)G.b.size(); i++) { auto& q = G.b[i]; if (!visible(q, p.sight) || (p.blimpOnly && !isBlimp(q.type)) || wasHit(p, q.id) || (immune(q, p.s.dt) && p.s.dmg > 0)) continue; float d = len2(q.x - p.x, q.y - p.y); if (d < bd) { bd = d; g = i; } }
            if (g >= 0) { float v = sqrtf(len2(p.vx, p.vy)), c = atan2f(p.vy, p.vx), w = atan2f(G.b[g].y - p.y, G.b[g].x - p.x) - c; while (w > PI) w -= TAU; while (w < -PI) w += TAU; c += tclamp(w, -p.home * DT * 1.6f, p.home * DT * 1.6f); p.vx = cosf(c) * v; p.vy = sinf(c) * v; }
        }
        p.x += p.vx * DT; p.y += p.vy * DT; p.a = atan2f(p.vy, p.vx);
        if (p.life <= 0 || p.x < -60 || p.y < -60 || p.x > 1060 || p.y > 780) {
            p.dead = true;
            if (p.kind == PK_BOMBLET || p.kind == PK_DROP || p.kind == PK_SHELL) { G.pr[pi] = p; boom(p.x, p.y, p.s, p.src, p.sight); if (p.kind != PK_SHELL) return; }
            else { G.pr[pi] = p; return; }
        }
        if (p.kind == PK_BOMBLET || p.kind == PK_DROP) { G.pr[pi] = p; return; }
    }
    bool burst = p.dead && p.kind == PK_SHELL;
    if (p.kind == PK_SHELL && p.s.range > 1000 && !p.dead) { G.pr[pi] = p; return; }  // a mortar goes over their heads and comes down where it was aimed
    if (!p.dead && p.pierce > 0) nearB(p.x, p.y, p.r, [&](int i) {
        Balloon& b = G.b[i];
        if (!p.sight && isCamo(b)) return true;
        if (p.kind == PK_ROCKET && !isBlimp(b.type)) return true;
        if (wasHit(p, b.id)) return true;
        if (p.kind == PK_SPIKES && (immune(b, p.s.dt) || b.hopT > 0)) return true;
        if (p.s.blast > 0) {
            p.dead = burst = true;
            if (p.kind == PK_SAP) { blastAt(p.x, p.y, p.s, p.src, p.sight); addFx(FX_SPLAT, p.x, p.y, rgb(0xF0B848), 0.4f, p.s.blast); } else boom(p.x, p.y, p.s, p.src, p.sight, p.kind == PK_FIREBALL ? 0xFF7020 : 0xFFB040);
            return false;
        }
        p.hit[p.nh++ & 63] = b.id;
        bool ok = hitB(i, p.s, p.src);
        if (!ok && p.kind != PK_RANG && p.kind != PK_HOUND) { p.dead = true; return false; }  // bounced off: the shot is spent
        if (--p.pierce <= 0) { if (p.kind != PK_RANG) p.dead = true; return false; }
        return true;
    });
    if (burst && p.kind == PK_SHELL && p.src >= 0) {
        int a = G.tw[p.src].up[0]; St h = p.s;
        if (a >= 2) { St t = h; t.dt = p.s.dt == DT_ZAP ? DT_ZAP : DT_SHARP; t.blast = 0; t.pierce = 1; t.badd = 0; t.r = 5; t.stun = 0; for (int i = 0; i < 8; i++) shoot(PK_TACK, p.src, t, p.x, p.y, i * TAU / 8 + 0.3f, 420, 0.22f); }
        if (a >= 3) { St c = h; c.blast = a >= 4 ? 60.f : 34.f; c.pierce = a >= 4 ? 30 : 12; c.badd *= 0.3f; int n = a >= 4 ? 8 : 6; for (int i = 0; i < n; i++) shoot(PK_BOMBLET, p.src, c, p.x, p.y, i * TAU / n, 190, 0.28f); }
    }
    G.pr[pi] = p;
}

// ---------------------------------------------------------------- bosses
static void stunNear(float x, float y, float r, float T) { for (auto& t : G.tw) if (t.alive && t.type != T_FRUIT && len2(t.x - x, t.y - y) < r * r) t.stun = tmax(t.stun, T); }
static void bossStep(int i) {
    Balloon& b = G.b[i]; int seg = tclamp((int)ceilf(b.hp / b.maxHp * 4), 1, 4); bool crossed = seg < b.seg; b.seg = seg; b.bcd -= DT;
    if (b.type == B_FOGHORN && crossed) { stunNear(b.x, b.y, 190, 3.5f); addFx(FX_RING, b.x, b.y, rgb(0xFFE060), 0.6f, 190); snd(SFX_HORN, b.x); }
    if (b.type == B_PHANTOM) {
        if (b.bcd <= 0) { b.mods ^= MOD_CAMO; b.bcd = (b.mods & MOD_CAMO) ? 3.5f : 5.0f; snd(SFX_VANISH, b.x); addFx(FX_PUFF, b.x, b.y, rgb(0xC0B0F8), 0.6f, 70); }
        if (crossed) { int path = b.path; float s = b.s; for (int k = 0; k < 5; k++) G.born.push_back(mkBalloon(B_PINK, MOD_CAMO, path, tmax(1.f, s - 40 + k * 14))); snd(SFX_VANISH, b.x); }
    }
    if (b.type == B_GLUTTON && b.bcd <= 0) {
        b.bcd = 3.5f; float x = b.x, y = b.y, gain = 0; int n = 0;
        for (auto& o : G.b) if (!o.dead && !isBlimp(o.type) && len2(o.x - x, o.y - y) < 170 * 170 && n < 8) { gain += 60 + tmin(rankOf(o.type), (float)B_CLAY) * 40; o.dead = true; n++; addFx(FX_BOLT, o.x, o.y, rgb(0xB070FF), 0.25f, 0, x, y); }
        if (n) { b.hp = tmin(b.maxHp, b.hp + gain); snd(SFX_INHALE, x); addText(x, y - 60, fmt("+%d", (int)gain).c_str(), rgb(0xD8A0FF)); }
    }
    if (b.type == B_KING) {
        if (crossed) { snd(SFX_SKIN, b.x); addFx(FX_RING, b.x, b.y, rgb(0xFFFFFF), 0.6f, 160); G.shake = tmax(G.shake, 0.4f); }
        if (b.bcd <= 0) { b.bcd = 9; stunNear(b.x, b.y, 150, 2.0f); int path = b.path; float s = b.s; for (int k = 0; k < 3; k++) G.born.push_back(mkBalloon(B_CLAY, 0, path, s + 20 + k * 16)); snd(SFX_HORN, b.x, 0.7f); }
    }
    if (b.type == B_DIGGER) {  // opens graves between itself and three quarters of the way; one more for every quarter it has lost
        if (crossed) G.shake = tmax(G.shake, 0.5f);
        if (b.bcd <= 0) {
            b.bcd = 7; float L = G.path[b.path].len, a = tmin(b.s + 200, L * 0.7f), z = tmax(a + 40, L * 0.75f); int n = 3 + (4 - b.seg); snd(SFX_DIG, b.x);
            for (int k = 0; k < n; k++) { Balloon c = mkBalloon(B_CLAY, MOD_ARMOR, b.path, G.rng.r(a, z)); c.stunT = 0.8f; addFx(FX_PUFF, c.x, c.y, rgb(0x7C5830), 0.8f, 46); addFx(FX_RING, c.x, c.y, rgb(0xC8A060), 0.4f, 40); G.born.push_back(c); }
        }
    }
    if (b.type == B_KNOT) {  // ties up the best towers; each quarter that comes undone swaps in another trick you have met before
        int loose = 4 - b.seg; auto best = [](float Tower::*cd) { Tower* q = 0; for (auto& t : G.tw) if (t.alive && t.type != T_FRUIT && t.*cd <= 0 && (!q || t.spent > q->spent)) q = &t; return q; };
        if (crossed) {
            addFx(FX_RING, b.x, b.y, rgb(0xD8B070), 0.8f, 300); G.shake = 1; b.mods &= ~MOD_CAMO; snd(SFX_KNOT, b.x, 1.3f);
            for (int k = 0; k < 8; k++) G.born.push_back(mkBalloon(B_CLAY, MOD_CHAIN | MOD_ARMOR, b.path, tmax(1.f, b.s + 40 - k * 16)));
            G.born.push_back(mkBalloon(loose == 1 ? B_WHALE : loose == 2 ? B_LANTERN : B_TURTLE, 0, b.path, tmax(1.f, b.s - 60)));
        }
        if (b.bcd <= 0) {
            b.bcd = 6; snd(SFX_KNOT, b.x);
            for (int n = 0; n < 3; n++) if (Tower* t = best(&Tower::curseCd)) { t->curse = 4; t->curseCd = 10; addFx(FX_BOLT, b.x, b.y, rgb(0xE0B870), 0.6f, 0, t->x, t->y); addFx(FX_RING, t->x, t->y, rgb(0xE0B870), 0.6f, 34); }
            for (auto& o : G.b) if (!o.dead && !isBlimp(o.type) && len2(o.x - b.x, o.y - b.y) < 220 * 220) o.mods |= MOD_CHAIN;
            if (loose == 1) { stunNear(b.x, b.y, 170, 2.0f); addFx(FX_RING, b.x, b.y, rgb(0xFFE060), 0.5f, 170); snd(SFX_HORN, b.x, 0.7f); }
            if (loose == 2) { b.mods ^= MOD_CAMO; addFx(FX_PUFF, b.x, b.y, rgb(0xC0B0F8), 0.7f, 100); snd(SFX_VANISH, b.x); }
            if (loose == 3) if (Tower* t = best(&Tower::hushCd)) { t->stun = tmax(t->stun, 3.f); t->hushCd = 11; addFx(FX_PUFF, t->x, t->y, rgb(0xC0B8E0), 0.9f, 40); snd(SFX_BREATH, b.x); }
        }
    }
    if (b.type == B_BREATH) {
        if (crossed) { addFx(FX_RING, b.x, b.y, rgb(0xC8C4E8), 0.8f, 320); G.shake = tmax(G.shake, 0.6f); int path = b.path; float s = b.s; for (int k = 0; k < 6; k++) G.born.push_back(mkBalloon(B_CLAY, k & 1 ? MOD_CURSE : MOD_WRATH, path, s + 30 + k * 16)); snd(SFX_SCREAM, b.x); }
        if (b.bcd <= 0) {
            b.bcd = 5; Tower* best = 0; for (auto& t : G.tw) if (t.alive && t.type != T_FRUIT && t.hushCd <= 0 && (!best || t.spent > best->spent)) best = &t;
            if (best) { best->stun = tmax(best->stun, 4.f); best->hushCd = 11; addFx(FX_BOLT, b.x, b.y, rgb(0xD8D0F8), 0.5f, 0, best->x, best->y); addFx(FX_PUFF, best->x, best->y, rgb(0xC0B8E0), 0.9f, 40); }
            for (auto& o : G.b) if (!o.dead && !isBlimp(o.type) && len2(o.x - b.x, o.y - b.y) < 220 * 220) { static const int m[] = {MOD_REGROW, MOD_WRATH, MOD_CURSE}; o.mods |= m[G.rng.u() % 3]; }
            addFx(FX_PUFF, b.x, b.y, rgb(0xC8C4E8), 0.9f, 200); snd(SFX_BREATH, b.x);
        }
    }
}

// ---------------------------------------------------------------- specials with a timer
static void specialStep(int i) {
    Balloon& b = G.b[i]; b.bcd -= DT; if (b.bcd > 0 || b.stunT > 0) return;
    if (b.type == B_BUBBLER) {
        b.bcd = 3.2f; int n = 0; for (auto& o : G.b) if (!o.dead && !o.bub && o.type != B_BUBBLER && !isBlimp(o.type) && len2(o.x - b.x, o.y - b.y) < 110 * 110 && n < 6) { o.bub = true; n++; }
        if (n) snd(SFX_BUBBLE, b.x, 0.7f);
    } else if (b.type == B_MEDIC) {
        b.bcd = 2.4f; int n = 0;
        for (auto& o : G.b) if (!o.dead && !isBoss(o.type) && o.type != B_MEDIC && len2(o.x - b.x, o.y - b.y) < 120 * 120 && n < 6) {
            if (canGrow(o)) { o.type = LADDER[rung(o.type) + 1]; o.grown++; }  // a layer that grew back pays nothing
            else if (o.hp < o.maxHp) o.hp = tmin(o.maxHp, o.hp + (isBlimp(o.type) ? o.maxHp * 0.05f : 4)); else continue;
            n++; addFx(FX_BOLT, b.x, b.y, rgb(0x70F0A0), 0.2f, 0, o.x, o.y);
        }
        if (n) snd(SFX_HEAL, b.x);
    } else if (b.type == B_HEX) { if (b.ward < HEX_WARD) { b.ward = HEX_WARD; addFx(FX_RING, b.x, b.y, rgb(0xF0C468), 0.35f, 30); snd(SFX_WARD, b.x); }
    } else if (b.type == B_PIPER) { b.bcd = 3.2f; if (!b.hidden) snd(SFX_PIPE, b.x);
    } else if (b.type == B_FLEA) { if (b.glueT > 0 || b.drag > 0) { b.bcd = 0.3f; return; } b.bcd = 3; b.hopT = 0.45f; addFx(FX_PUFF, b.x, b.y + 10, rgb(0x8C7C68), 0.4f, 24); snd(SFX_HOP, b.x);
    } else if (b.type == B_WISP) { b.shut = !b.shut; b.bcd = b.shut ? 1.1f : 1.8f;
    } else if (b.type == B_BROOD) {
        if (b.cnt < 6 && b.s > 0) { b.bcd = 2.6f; b.cnt++; const int path = b.path; const float s = b.s; snd(SFX_SAP, b.x, 1.3f); G.born.push_back(mkBalloon(B_BLUE, b.mods & MOD_CAMO, path, tmax(1.f, s - 22))); }
    } else if (b.type == B_JELLY && b.cnt < 12) {
        b.bcd = 3; b.cnt += 2; int path = b.path; float s = b.s; for (int k = 0; k < 2; k++) G.born.push_back(mkBalloon(B_PINK, 0, path, tmax(1.f, s - 34 - k * 14)));
    } else if (b.type == B_TURTLE) { b.shut = !b.shut; b.seg = b.shut ? 0 : 4; b.bcd = b.shut ? 2.5f : 4; }
    else if (b.type == B_EEL) { b.shut = !b.shut; b.bcd = b.shut ? 1.8f : 3.6f; addFx(FX_PUFF, b.x, b.y, rgb(0x7C5830), 0.7f, 60); snd(SFX_DIVE, b.x, b.shut ? 1 : 1.4f); }
}

// ---------------------------------------------------------------- round flow
// Drawn Lots: six of the towers this player could have. One that is affordable at once and fights, one that can learn to pop iron, one
// that can learn true sight, so no draw is lost before it starts. The rest is luck.
static uint32_t drawLots(uint32_t vows, int map, uint32_t seed) {
    Rng r; r.s = seed * 2654435761u + 99; for (int i = 0; i < 5; i++) r.u(); uint32_t can = 0, got = 0; int n = 0;
    for (int t = 0; t < T_COUNT; t++) if (t != T_HERO && towerOpen(t) && !kindBanned(vows, t) && !(swims(t) && MD[map].water.empty())) can |= 1u << t;
    static const uint32_t need[] = {1u << T_DART | 1u << T_TACK, 1u << T_CANNON | 1u << T_MAGE | 1u << T_RANG | 1u << T_SNIPER | 1u << T_OMEN, 1u << T_DART | 1u << T_SNIPER | 1u << T_BOAT | 1u << T_PLANE | 1u << T_MAGE | 1u << T_DRUMS | 1u << T_JAR | 1u << T_OMEN | 1u << T_BELL | 1u << T_MAW};
    auto one = [&](uint32_t from) { int c = 0; for (int t = 0; t < T_COUNT; t++) c += from >> t & 1; if (!c) return; int k = (int)((r.u() >> 8) % c); for (int t = 0; t < T_COUNT; t++) if ((from >> t & 1) && k-- == 0) { got |= 1u << t; n++; } };
    for (uint32_t m : need) if (!(got & m)) one(can & m); while (n < 6 && (can & ~got)) one(can & ~got); return got;
}
static void startGame(int map, int diff, int mission = -1) {
    G = Game(); if (mission >= 0) { map = MI[mission].map; diff = 1; G.mission = mission; }
    G.map = map; G.diff = diff; G.cash = 700; G.lives = G.livesMax = DD[diff].lives; G.rng.s = 1234567 + map * 77; if (mission >= 0) { G.cash = MI[mission].cash * (double)g_help; G.lives = G.livesMax = MI[mission].lives; } buildPaths();
    G.lives = G.livesMax += G.livesMax * relic(R_COFFINS) / 100;
    if (mission < 0 && g_vows) { G.vows = g_vows; if (vow(V_POOR)) G.cash = 350; if (vow(V_RICH)) G.cash = 3000; if (vow(V_GLASS)) G.lives = G.livesMax = 1; if (vow(V_LOTS)) G.draw = drawLots(G.vows, map, g_drawSeed); }
    G.cash += relic(R_PURSE);
}
static int finalRound() { return G.mission >= 0 ? MI[G.mission].rounds : DD[G.diff].rounds; }
static bool startRound() {
    if (G.active || G.over || (G.mission >= 0 && G.round >= finalRound())) return false;
    if (G.b.empty()) G.owes.clear(); G.round++; G.q = buildRound(G.round, G.mission); G.qi = 0; G.rt = 0; G.active = true; G.bannerT = 4; memset(G.took, 0, sizeof G.took); snd(SFX_START); return true;
}
static int levelNeed(int lv) { static const int n[] = {0, 2, 5, 9, 13, 18, 23, 29, 35, 41}; return lv < 10 ? n[lv] : 9999; }  // rounds of company needed
// The Offering: who the dark comes for next. The cheapest on the map, the oldest of those if there are several, never the captain.
static int tollVictim() { int v = -1; for (int i = 0; i < (int)G.tw.size(); i++) if (G.tw[i].alive && G.tw[i].type != T_HERO && (v < 0 || G.tw[i].spent < G.tw[v].spent)) v = i; return v; }
static void removeTower(int ti) { G.tw[ti].alive = false; for (auto& p : G.pr) if (p.src == ti) p.dead = true; for (auto& b : G.b) if (b.dotSrc == ti) b.dotSrc = -1; for (auto& u : G.bursts) if (u.src == ti) u.src = -1; }
// The best market sells at full price. Each further one finds fewer buyers left: a quarter less every time, down to a quarter.
static float marketPart(const Tower& t) {
    if (t.type != T_FRUIT) return 1; int before = 0; for (auto& u : G.tw) if (u.alive && u.type == T_FRUIT && &u != &t && (u.s.income > t.s.income || (u.s.income == t.s.income && &u < &t))) before++; return 1 - 0.25f * tmin(before, 3);
}
static void payRound() {
    double inc = (130 + G.round * 2) * (vow(V_POOR) ? 0.5 : 1) + relic(R_PLATE); const double tax = vow(V_TAX) ? floor(tmax(0., G.cash) * 0.1) : 0; float intr = 0, cap = 0; int heal = 0; double side = 0;
    for (auto& t : G.tw) if (t.alive) { side += t.s.income * marketPart(t); intr =tmax(intr, t.s.interest); cap = tmax(cap, t.s.cap); heal += t.s.lives; }
    side += tmin((double)cap, G.cash * intr); inc += side; G.cash -= tax; earn(inc); G.lastIncome = payOf(inc) - tax; grantXp();
    if (heal && DD[G.diff].heal) G.lives = tmin(G.livesMax, G.lives + heal);
    for (auto& t : G.tw) if (t.alive && t.type == T_HERO) { t.xp += 1 + relic(R_STORIES) * 0.01f; while (t.lv < 10 && t.xp >= levelNeed(t.lv)) { t.lv++; refreshStats(); snd(SFX_LEVEL, t.x); addText(t.x, t.y - 26, fmt("Level %d", t.lv).c_str(), rgb(0xFFE060)); } }
}
static int tollEvery() { return misFlag(MF_TOLL) ? 2 : vow(V_TOLL) ? 5 : 0; }
static bool tollAfter(int round) { return tollEvery() && round % tollEvery() == 0 && round < finalRound(); }
static bool noPause() { return G.round < finalRound() && (misFlag(MF_RUSH) || (vow(V_RUSH) && G.round % 10)); }  // this round runs straight into the next
static void rotAndEnvy() {  // Rotten Boards and The Envious Dead: what happens to towers between two rounds
    if (misFlag(MF_ROT)) {
        bool fell = false; for (int i = 0; i < (int)G.tw.size(); i++) { Tower& t = G.tw[i]; if (!t.alive || t.type == T_HERO || ++t.age < ROT_ROUNDS || G.round >= finalRound()) continue;
            const int back = t.spent / 10 * 5; G.cash += back; addFx(FX_PUFF, t.x, t.y, rgb(0x5C4430), 1.0f, 54); addText(t.x, t.y - 24, fmt("+$%d", back).c_str(), rgb(0xFFE060)); for (int k = 0; k < 12; k++) addFx(FX_BIT, t.x, t.y, rgb(k & 1 ? 0x7C5830 : 0x4C3420), 0.8f, g_fxr.r(0, TAU), g_fxr.r(-120, 120), g_fxr.r(-160, -20)); snd(SFX_ROT, t.x); removeTower(i); fell = true; }
        if (fell) refreshStats();
    }
    if (misFlag(MF_ENVY)) {
        Tower* top = 0; for (auto& t : G.tw) { t.asleep = false; if (t.alive && t.pops > t.mark && (!top || t.pops - t.mark > top->pops - top->mark)) top = &t; }
        if (top && !top->awake && G.round < finalRound()) { top->asleep = true; top->locks.clear(); addFx(FX_PUFF, top->x, top->y, rgb(0x6C64A0), 1.0f, 50); snd(SFX_SLEEP, top->x); } for (auto& t : G.tw) t.mark = t.pops;
    }
}
static void takeToll() {
    rotAndEnvy();
    if (tollAfter(G.round)) { int v = tollVictim(); if (v >= 0) { Tower& t = G.tw[v]; addFx(FX_PUFF, t.x, t.y, rgb(0x1C1020), 1.2f, 60); addFx(FX_RING, t.x, t.y, rgb(0x9C1414), 0.8f, 70); addText(t.x, t.y - 24, "Eaten", rgb(0xFF5040)); snd(SFX_TOLL, t.x); removeTower(v); refreshStats(); } }
}
static void endRound() {
    G.active = false; payRound(); takeToll();
    G.pr.erase(std::remove_if(G.pr.begin(), G.pr.end(), [](const Proj& p) { return p.dead || (p.kind != PK_SPIKES && p.kind != PK_GATE); }), G.pr.end()); for (auto& p : G.pr) if (p.kind == PK_GATE) p.oy = p.life0;  // mended for the next one
    if (G.round == finalRound() && !G.won) { G.won = true; snd(SFX_WIN); } else snd(SFX_ROUND);
}
// The next round begins while this one still walks. Only missions let you ask for it.
static void rollOn() { payRound(); takeToll(); G.round++; G.q = buildRound(G.round, G.mission); G.qi = 0; G.rt = 0; G.bannerT = 4; memset(G.took, 0, sizeof G.took); snd(SFX_START); }
static bool canCall() { return G.active && !G.over && G.mission >= 0 && G.round != finalRound() && !noPause() && !G.q.empty() && G.qi >= G.q.size() && !G.b.empty(); }
static int callPay() { if (misFlag(MF_PURSE)) return 0; int n = 0; for (auto& b : G.b) if (!b.dead) n += layersLeft(b.type, tmin(b.hp, 100.f)); return tmin(n, 30 + 2 * G.round) / 5 * 5; }  // $1 for every layer still out there, up to a point
static bool callEarly() { if (!canCall()) return false; const int v = callPay(); if (v > 0) { G.cash += v; G.earned += v; addText(MD[G.map].baseX, MD[G.map].baseY - 50, fmt("+$%d", v).c_str(), rgb(0xFFE060)); } rollOn(); return true; }
static int placeTower(int type, float x, float y) {
    if (type == T_HERO) for (auto& t : G.tw) if (t.alive && t.type == T_HERO) return -1;
    if (!towerAllowed(type) || !roomLeft() || oneTaken(type)) return -1;
    int c = costOf(baseCost(type), x, y); if (G.cash < c || !canPlace(type, x, y)) return -1;
    Tower t; if (type == T_HERO) { G.hero = heroKind(); if (G.hero == H_AXE) t.tgt = 3; }  // from here on this game has its hero, sold or not
    if (type == T_MAW) t.tgt = 3; t.type = type; t.x = x; t.y = y; t.spent = c; if (facesYou(type)) t.ang = -PI / 4; G.cash -= c; G.tw.push_back(t); refreshStats(); snd(SFX_PLACE, x); return (int)G.tw.size() - 1;
}
// Two of the three paths at most, and only one of them past the second upgrade.
static bool pathFree(const Tower& t, int p) {  // could this path go on, if the tower knew how?
    if (t.type == T_HERO || t.horror || (p == 2 && !thirdOpen(t.type))) return false; int o1 = t.up[(p + 1) % 3], o2 = t.up[(p + 2) % 3];
    return !(t.up[p] == 0 && o1 > 0 && o2 > 0) && !(t.up[p] >= 2 && tmax(o1, o2) > 2);
}
static bool upAllowed(const Tower& t, int p) { return pathFree(t, p) && t.up[p] < tierCap(t.type); }
static bool fifthTaken(int type, int p) { for (auto& t : G.tw) if (t.alive && t.type == type && t.up[p] >= 5) return true; return false; }  // one of each on the map
static int upCost(const Tower& t, int p) { return costOf(upDef(t.type, p, t.up[p]).cost, t.x, t.y); }
static bool buyUp(int ti, int p) {
    Tower& t = G.tw[ti]; if (!upAllowed(t, p) || (t.up[p] == 4 && fifthTaken(t.type, p))) return false; int c = upCost(t, p); if (G.cash < c) return false;
    G.cash -= c; t.spent += c; t.up[p]++; refreshStats(); if (t.up[p] >= 5) { addFx(FX_RING, t.x, t.y, rgb(0xFF6030), 0.8f, 130); addFx(FX_PUFF, t.x, t.y, rgb(0x902818), 0.7f, 44); snd(SFX_FIFTH, t.x); } else snd(SFX_UPGRADE, t.x, 1 + t.up[p] * 0.1f); return true;
}
static int fifthPath(const Tower& t) { for (int p = 0; p < 3; p++) if (t.up[p] >= 5) return p; return -1; }
static bool horrorOut(int type) { int n = 0; for (auto& t : G.tw) if (t.alive && t.horror) { if (t.type == type) return true; n++; } return n >= (unlocked(UN_HORRORS) ? 2 : 1); }  // is there no room for one of this kind anymore?
static bool canHorror(const Tower& t) {  // needs a second one of its kind that finished a different path
    int p = fifthPath(t); if (!unlocked(UN_HORROR) || !rankAtLeast(t.type, 6) || t.horror || p < 0) return false;
    for (auto& u : G.tw) if (u.alive && &u != &t && u.type == t.type && fifthPath(u) >= 0 && fifthPath(u) != p) return true; return false;
}
static int horrorCost(const Tower& t) { return costOf(HR[t.type].cost, t.x, t.y); }
static int horrorFeed(const Tower& t) { int n = 0; for (auto& u : G.tw) if (u.alive && u.type == t.type) n += u.spent; return n; }
static bool buyHorror(int ti) {
    if (!canHorror(G.tw[ti]) || horrorOut(G.tw[ti].type)) return false; int c = horrorCost(G.tw[ti]); if (G.cash < c) return false; Tower& t = G.tw[ti]; int fed = horrorFeed(t); long long pops = 0;
    for (int i = 0; i < (int)G.tw.size(); i++) if (i != ti && G.tw[i].alive && G.tw[i].type == t.type) { Tower& u = G.tw[i]; pops += u.pops; addFx(FX_BOLT, u.x, u.y, rgb(0xFF3010), 0.7f, 0, t.x, t.y); addFx(FX_PUFF, u.x, u.y, rgb(0x301018), 1.0f, 40); removeTower(i); }
    G.cash -= c; t.fed = fed; t.spent = fed + c; t.pops += pops; t.up[0] = t.up[1] = t.up[2] = 5; t.legend = t.horror = true; refreshStats(); G.shake = 1; for (int k = 0; k < 3; k++) addFx(FX_RING, t.x, t.y, rgb(k == 1 ? 0x200808 : 0xD02010), 0.7f + k * 0.4f, 160.f + k * 160); snd(SFX_HORROR, t.x); return true;
}
static bool finished(const Tower& t) { return t.type != T_HERO && !t.legend && (t.up[0] >= 4 || t.up[1] >= 4 || t.up[2] >= 4); }
static bool canLegend(const Tower& t) { return finished(t) && rankAtLeast(t.type, 5); }
static bool legendTaken(int type) { int n = 0; for (auto& t : G.tw) n += t.alive && t.legend && t.type == type; return n >= (unlocked(UN_LEGENDS) ? 2 : 1); }
static int legendCost(const Tower& t) { return costOf(LG[t.type].cost, t.x, t.y); }
static bool buyLegend(int ti) {
    Tower& t = G.tw[ti]; if (!canLegend(t) || legendTaken(t.type)) return false; int c = legendCost(t); if (G.cash < c) return false;
    G.cash -= c; t.spent += c; t.legend = true; refreshStats(); addFx(FX_RING, t.x, t.y, rgb(0xFFD860), 0.9f, 180); addFx(FX_PUFF, t.x, t.y, rgb(0xE8C060), 0.8f, 50); snd(SFX_LEGEND, t.x); return true;
}
static void sellTower(int ti) { Tower& t = G.tw[ti]; if (!t.alive) return; G.cash += sellValue(t); removeTower(ti); refreshStats(); snd(SFX_SELL, t.x); }
static Tower* hero() { for (auto& t : G.tw) if (t.alive && t.type == T_HERO) return &t; return 0; }
static float heroCd(int which) { Tower* t = hero(); float c = HE[heroKind()].cd[which]; return t && t->lv >= 10 ? c / 2 : c; }
static bool inLight(const Tower& t) { Tower* h = hero(); return h && len2(h->x - t.x, h->y - t.y) < h->s.range * h->s.range; }
// The first ability, from level 3. The names useCry and useRally are the captain's, from when there was only one hero.
static bool otherFirst(Tower* t) {
    const int L = t->lv, src = (int)(t - &G.tw[0]), n = (int)G.b.size(); const float hx = t->x, hy = t->y;
    switch (G.hero) {
    case H_CINDER: { const float d = L >= 10 ? 20.f : L >= 6 ? 3.f : 1.f; for (auto& b : G.b) if (!b.dead && !b.hidden && b.s > 0 && !immune(b, t->s.dt) && (b.dotT <= 0 || d >= b.dot)) { b.dot = d; b.dotCd = 0.5f; b.dotT = 5; b.dotSrc = src; }
        for (int i = 0; i < 26; i++) addFx(FX_BOOM, g_fxr.r(40, 960), g_fxr.r(40, 680), rgb(0xE06020), g_fxr.r(0.4f, 1.1f), 30); G.shake = tmax(G.shake, 0.5f); snd(SFX_ASH, hx); } break;
    case H_TALLOW: G.vigilT = 10; refreshStats(); for (auto& q : G.tw) if (q.alive) addFx(FX_RING, q.x, q.y, rgb(0xF0D890), 0.7f, 40); snd(SFX_VIGIL, hx); break;
    case H_PENNY: G.robT = 8; addFx(FX_RING, hx, hy, rgb(0xE8C040), 0.8f, 500); snd(SFX_DEBT, hx); break;
    case H_AXE: {  // the strongest there is, wherever it is
        int g = -1; float v0 = -1; for (int i = 0; i < n; i++) { auto& b = G.b[i]; if (b.dead || b.hidden || b.s <= 0) continue; float v = rankOf(b.type) * 1e6f + b.hp; if (v > v0) { v0 = v; g = i; } } if (g < 0) return false;
        const Balloon& b = G.b[g]; float d = isBoss(b.type) ? b.maxHp * (L >= 10 ? 0.03f : 0.02f) : isBlimp(b.type) ? b.maxHp * (L >= 10 ? 0.25f : 0.15f) : 20.f; addFx(FX_AXE, b.x, b.y, rgb(0xC02020), 0.7f, BD[b.type].r); G.shake = tmax(G.shake, 0.6f); snd(SFX_DROP, b.x); hurt(g, d, src); } break;
    case H_NANA: for (auto& b : G.b) if (!b.dead && !b.hidden && !isBoss(b.type)) b.stunT = tmax(b.stunT, 5.f); addFx(FX_RING, hx, hy, rgb(0x9CB8D8), 1.0f, 900); snd(SFX_CLOCK, hx); break;
    }
    G.cdCry = heroCd(0); return true;
}
static bool otherSecond(Tower* t) {
    const int L = t->lv, src = (int)(t - &G.tw[0]); const float hx = t->x, hy = t->y;
    switch (G.hero) {
    case H_CINDER: { St f = t->s; f.dt = DT_ZAP; f.blast = 0; f.burn = 0; f.r = 32; f.dmg = L >= 10 ? 12.f : L >= 8 ? 2.f : 1.f; for (int k = 0; k < G.nPath; k++) for (float d = G.path[k].len - 80; d > G.path[k].len * 0.62f; d -= 62) { if (inTun(MD[G.map], d, G.path[k].len)) continue; float x, y; pathAt(k, d, x, y); shoot(PK_WALL, src, f, x, y, 0, 0, 8).sight = true; } snd(SFX_ASH, hx, 0.7f); } break;
    case H_TALLOW: G.massT = 6; addFx(FX_RING, hx, hy, rgb(0xFFE8A0), 0.9f, t->s.range); snd(SFX_VIGIL, hx, 1.33f); break;
    case H_PENNY: { if (G.debtRound == G.round) return false; G.debtRound = G.round; double v = (L >= 10 ? 25. : 12.) * G.round; earn(v); addText(hx, hy - 26, fmt("+$%d", (int)payOf(v)).c_str(), rgb(0xFFE060)); snd(SFX_DEBT, hx, 1.25f); } break;
    case H_AXE: G.markT = 8; for (auto& b : G.b) if (!b.dead && !b.hidden && isBlimp(b.type)) addFx(FX_RING, b.x, b.y, rgb(0xC01818), 0.6f, 100); snd(SFX_DROP, hx, 0.7f); break;
    case H_NANA: for (auto& b : G.b) if (!b.dead && b.s > 0) b.drag = tmax(b.drag, (isBoss(b.type) ? 40.f : isBlimp(b.type) ? 140.f : 420.f) * (L >= 10 ? 1.7f : 1)); addFx(FX_RING, hx, hy, rgb(0xB0A0E0), 1.2f, 900); snd(SFX_CLOCK, hx, 0.7f); break;
    }
    G.cdRally = heroCd(1); return true;
}
static bool useCry() {
    Tower* t = hero(); if (!t || t->lv < 3 || G.cdCry > 0 || !G.active) return false; if (G.hero > H_MARROW) return otherFirst(t);
    G.cdCry = t->lv >= 10 ? 30.f : 60.f; float d = t->lv >= 10 ? 60.f : t->lv >= 6 ? 8.f : 1.f; int n = (int)G.b.size(), src = (int)(t - &G.tw[0]);
    for (int i = 0; i < n; i++) if (!G.b[i].dead && !G.b[i].hidden) { if (!isBoss(G.b[i].type)) G.b[i].stunT = tmax(G.b[i].stunT, 3.f); hurt(i, d, src); }
    G.shake = 1; addFx(FX_RING, t->x, t->y, rgb(0xFF5050), 0.8f, 900); snd(SFX_CRY, t->x); return true;
}
static bool useRally() { Tower* t = hero(); if (!t || t->lv < 6 || G.cdRally > 0 || !G.active) return false; if (G.hero > H_MARROW) return otherSecond(t); G.cdRally = t->lv >= 10 ? 35.f : 70.f; G.rallyT = 8; snd(SFX_RALLY, t->x); return true; }

static void announce(int type) {  // everything big is heard before it is a problem
    switch (type) { case B_MINNOW: case B_JELLY: snd(SFX_MINNOW); break; case B_WHALE: case B_TURTLE: case B_GLUTTON: snd(SFX_INHALE); break; case B_STINGRAY: snd(SFX_SCREAM); break; case B_LEVIATHAN: snd(SFX_HORN, 500, 0.6f); break; case B_FOGHORN: snd(SFX_HORN); break; case B_PHANTOM: snd(SFX_VANISH); break; case B_KING: snd(SFX_SKIN); break; case B_EEL: snd(SFX_DIVE, 500, 1.4f); break; case B_LANTERN: snd(SFX_INHALE, 500, 0.8f); break; case B_DIGGER: snd(SFX_DIG); break; case B_BREATH: snd(SFX_BREATH); break; case B_KNOT: snd(SFX_KNOT, 500, 0.8f); break; }
}
static void step() {
    G.time += DT; if (G.bannerT > 0) G.bannerT -= DT; G.shake = tmax(0.f, G.shake - DT * 2.5f); G.leakT = tmax(0.f, G.leakT - DT);
    for (auto& f : G.fx) { f.t += DT; if (f.kind == FX_BIT || f.kind == FX_TEXT) { f.x += f.vx * DT; f.y += f.vy * DT; if (f.kind == FX_BIT) f.vy += 260 * DT; } }
    G.fx.erase(std::remove_if(G.fx.begin(), G.fx.end(), [](const Fx& f) { return f.t >= f.life; }), G.fx.end());
    if (G.over) return;
    if (G.active) { G.cdCry = tmax(0.f, G.cdCry - DT); G.cdRally = tmax(0.f, G.cdRally - DT); G.rallyT = tmax(0.f, G.rallyT - DT); }
    if (G.active) { G.massT = tmax(0.f, G.massT - DT); G.robT = tmax(0.f, G.robT - DT); G.markT = tmax(0.f, G.markT - DT); if (G.vigilT > 0) { G.vigilT -= DT; for (auto& t : G.tw) t.stun = t.curse = 0; if (G.vigilT <= 0) { G.vigilT = 0; refreshStats(); } } }
    if (G.active) {
        G.rt += DT; while (G.qi < G.q.size() && G.q[G.qi].t <= G.rt) { auto& q = G.q[G.qi++]; for (int twin = 0; twin < (misFlag(MF_TWICE) ? 2 : 1); twin++) { int p = G.nPath > 1 ? (G.spawnAlt++ & 1) : 0; G.b.push_back(mkBalloon(q.type, extraMod(q.type, q.mods), p, 0.5f)); if (twin) { Balloon& c = G.b.back(); c.s = 0.5f - (isBoss(q.type) ? 200.f : isBlimp(q.type) ? 90.f : 9.f); } } announce(q.type); }
    }
    if (G.active && noPause() && G.qi >= G.q.size() && !G.q.empty() && G.rt > G.q.back().t + 3) {  // no bell: paid on the run, and on it goes
        rollOn();
    }
    // balloons drift on
    const MapDef& m = MD[G.map]; linkChains(); lanternLight(); pipers(); collectGates();
    for (int i = 0; i < (int)G.b.size(); i++) {
        if (G.b[i].dead) continue;
        if (G.b[i].dotT > 0) {
            G.b[i].dotT -= DT; G.b[i].dotCd -= DT;
            if (G.b[i].dotCd <= 0) { G.b[i].dotCd += G.b[i].dot >= 4 ? 0.5f : 1; hurt(i, G.b[i].dot, G.b[i].dotSrc); }
            if (G.b[i].dead) continue;
        }
        Balloon& b = G.b[i]; float v = BD[b.type].speed * DD[G.diff].speed; if (G.mission >= 0) v *= MI[G.mission].speed; if (vow(V_FAST)) v *= 1.2f; if (vow(V_SLOW)) v *= 0.85f; if (G.round > 60) v *= 1 + tmin(0.5f, (G.round - 60) * 0.01f);
        if (isBoss(b.type)) v *= tclamp(G.path[b.path].len / 2300, 0.45f, 1.f);  // bosses take about as long on a short road as on a long one
        if (b.slowT > 0) b.slowT -= DT; if (b.glueT > 0) b.glueT -= DT; if (b.vulnT > 0) b.vulnT -= DT;
        v *= tmin(b.slowT > 0 ? b.slow : 1.f, b.glueT > 0 ? b.glue : 1.f); if (b.dashT > 0) { b.dashT -= DT; v *= 2.8f; } if (b.cloakT > 0) b.cloakT -= DT;
        if (b.rageT > 0) { b.rageT -= DT; v *= 1.7f; } if (b.mods & MOD_GILD) v *= 1.25f; if (b.hurry) v *= 1.35f; if (b.hopT > 0) { b.hopT -= DT; v += 270; } b.spd = v;
        if (b.stunCd > 0) b.stunCd -= DT;
        b.mv = v; if (b.stunT > 0) { b.stunT -= DT; b.mv = 0; }
        if (b.linked && b.pull > b.mv) { bool held = b.stunT > 0 || b.slowT > 0 || b.glueT > 0; if (held && !b.dragged) snd(SFX_CHAIN, b.x); b.dragged = held; b.mv = b.pull; } else b.dragged = false;
        if (b.hookCd > 0) b.hookCd -= DT;
        if (b.drag > 0) { float q = tmin(b.drag, 900 * DT); b.drag -= q; b.s = tmax(1.f, b.s - q); b.mv = 0; if (b.s <= 1) b.drag = 0; }
        if (b.bareT > 0) b.bareT -= DT; if (G.gates) leanOn(i);
        b.s += b.mv * DT;
        float L = G.path[b.path].len; pathAt(b.path, b.s, b.x, b.y);
        if (b.jit != 0) { float x2, y2; pathAt(b.path, b.s + 6, x2, y2); float dx = x2 - b.x, dy = y2 - b.y, d = sqrtf(len2(dx, dy)); if (d > 0.01f) { b.x -= dy / d * b.jit; b.y += dx / d * b.jit; } }
        b.hidden = inTun(m, b.s, L) || ((b.type == B_EEL || b.type == B_WISP) && b.shut);
        if ((b.mods & MOD_REGROW) && canGrow(b)) { b.regT += DT; if (b.regT > 2.2f) { b.regT = 0; b.type = LADDER[rung(b.type) + 1]; b.grown++; } }
        if (isBoss(b.type)) { bossStep(i); if (G.b[i].dead) continue; } else if (b.type > B_CLAY) specialStep(i);
        if (G.b[i].s >= L - 2) {
            Balloon& c = G.b[i]; c.dead = true; int e = tmin(leakCost(c.type, tmin(c.hp, hpOf(c.type, c.mods & ~MOD_BLOAT))), G.owes[c.fam]); G.owes[c.fam] -= e;
            if (e > 0) { G.lives -= e; G.took[c.type] += e; G.lastLeak = e; G.leakT = 0.6f; G.shake = tmax(G.shake, 0.3f); snd(SFX_LEAK, c.x); addText(m.baseX, m.baseY - 50, fmt("-%d", tmin(e, G.livesMax)).c_str(), rgb(0xFF7080)); }
            if (G.lives <= 0) { G.lives = 0; G.over = true; G.active = false; snd(SFX_LOSE); return; }
            if (misFlag(MF_LOOP)) { c.fam = (int)G.owes.size(); G.owes.push_back(leakCost(c.type, c.hp)); c.hauls = c.gated = 0; c.dead = false; c.s = 0.5f; c.gateCd = 0; c.gateS = 0; c.hidden = false; pathAt(c.path, c.s, c.x, c.y); }  // and in it walks again
        }
    }
    if (!G.born.empty()) { G.b.insert(G.b.end(), G.born.begin(), G.born.end()); G.born.clear(); }
    buildGrid(); if (!g_gates.empty()) stepGates();
    float haste = G.rallyT > 0 ? 1.5f : 1;
    for (int i = 0; i < (int)G.tw.size(); i++) {
        Tower& t = G.tw[i]; if (!t.alive) continue;
        t.kick = tmax(0.f, t.kick - DT * 6); t.shockCd = tmax(0.f, t.shockCd - DT); t.hushCd = tmax(0.f, t.hushCd - DT); if (t.awake) t.stun = t.curse = 0; if (t.asleep) continue; if (t.stun > 0) { t.stun -= DT; continue; }
        t.curseCd = tmax(0.f, t.curseCd - DT); t.curse = tmax(0.f, t.curse - DT);
        float k = DT * haste * (t.curse > 0 ? 0.5f : 1); if (G.massT > 0 && inLight(t)) k *= 2; if (t.wakeT > 0) { t.wakeT -= DT; k *= t.wakeBy; } t.pace = k; t.cd = tmax(t.cd - k, -k); t.cd2 = tmax(t.cd2 - k, 0.f); t.cd3 = tmax(t.cd3 - k, 0.f); t.cd4 = tmax(t.cd4 - k, 0.f); if (t.type == T_TITAN) t.heat = tmax(0.f, t.heat - DT * 0.15f); fire(i);
    }
    size_t n = G.pr.size(); for (size_t i = 0; i < n; i++) stepProj(i);
    if (!G.bursts.empty()) stepBursts();
    G.pr.erase(std::remove_if(G.pr.begin(), G.pr.end(), [](const Proj& p) { return p.dead; }), G.pr.end());
    G.b.erase(std::remove_if(G.b.begin(), G.b.end(), [](const Balloon& b) { return b.dead; }), G.b.end());
    if (G.active && G.qi >= G.q.size() && G.b.empty() && !noPause()) endRound();
}
