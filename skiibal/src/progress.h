// progress.h - the ski pass: what a run is worth once it's over. Points turn into xp, xp into levels, and every level opens one thing
// (a piece of gear, a mountain, the second perk slot). Three goals are always running and pay extra, and each mountain has four medals.
// Nothing in here touches how the game plays; a run with the game's own sliders moved earns nothing. Included by game.h, before event().
#pragma once

// ---------------------------------------------------------------- what opens when: one thing a level, from level 2
enum { U_MTN = 6, U_PERK2 = 7, U_GUN = 8 };            // (0-3 a gear slot, 4 a perk)
struct Unlock { int slot, item; };
static const Unlock UNLOCKS[] = {                      // (g_own keeps a bit for each line, so if lines move an old save needs them put right: see migrateOwn)
    { U_GUN, W_MINI }, { 0, 2 }, { U_MTN, 2 }, { U_GUN, W_SAW }, { 1, 1 }, { U_GUN, W_RPG }, { U_MTN, 3 }, { 4, 2 }, { U_GUN, W_FLAME }, { 3, 1 }, { U_MTN, 4 }, { U_PERK2, 0 }, { 2, 3 }, { U_MTN, 5 },
    { 0, 1 }, { 4, 4 }, { 3, 2 }, { 1, 2 }, { 4, 3 }, { 0, 4 }, { 2, 2 }, { 3, 3 }, { 4, 8 }, { 1, 3 },
    { 4, 5 }, { 0, 3 }, { 2, 1 }, { 3, 4 }, { 4, 6 }, { 4, 7 } };
static const int NUNLOCK = sizeof UNLOCKS / sizeof UNLOCKS[0], TOPLVL = NUNLOCK + 1;
static long long g_xp = 0; static u32 g_own = 0; static bool g_unlockAll = false;   // g_own: opened early (what an old save was already using), a bit for each line above

static long long xpAt(int lvl) { return 520ll * (lvl - 1) + 80ll * lvl * (lvl - 1); }   // what it takes to be this level, all told
static int levelOf(long long xp) { int l = 1; while (l < 999 && xp >= xpAt(l + 1)) l++; return l; }
static int unlockIdx(int slot, int item) { for (int i = 0; i < NUNLOCK; i++) if (UNLOCKS[i].slot == slot && (slot == U_PERK2 || UNLOCKS[i].item == item)) return i; return -1; }
static int unlockLvl(int slot, int item) { if (slot == 5) slot = 4; return unlockIdx(slot, item) + 2; }        // (1: from the start)
static bool isOpen(int slot, int item) { if (g_unlockAll) return true; if (slot == 5) slot = 4; const int i = unlockIdx(slot, item); return i < 0 || (g_own >> i & 1) || levelOf(g_xp) >= i + 2; }
static bool mtnOpen(int m) { return m < 0 || m >= NMTN || isOpen(U_MTN, m); }
static bool weaponOpen(int w) { return w == W_RIFLE || g_attract || isOpen(U_GUN, w); }
static bool anyGun() { for (int w = 1; w < W_COUNT; w++) if (weaponOpen(w)) return true; return false; }   // anything besides the rifle
static const char* GUNGOOD[W_COUNT] = { "one shot, one skier", "2: a wall of bullets, and it pushes", "3: a rocket. mind your own feet", "4: sets them alight, and it spreads", "5: up close, straight through" };
static const char* unlockName(int i) { const Unlock& u = UNLOCKS[i]; if (u.slot == U_GUN) return WD[u.item].name; if (u.slot == U_MTN) return MTNS[u.item].name; if (u.slot == U_PERK2) return "SECOND PERK"; int n; return gearList(u.slot, n)[u.item].name; }
static const char* passTitle(int lvl) { static const char* T[9] = { "FIRST TIMER", "SNOWPLOWER", "DAY TRIPPER", "LOCAL", "SEASON PASS", "OFF PISTE", "BLACK RUN", "DOUBLE BLACK", "LEGEND" }; return T[tmin(8, (lvl - 1) / 3)]; }

// what you're really wearing: anything that isn't open yet stays on the shelf
static bool wearing(int slot) { return isOpen(slot, g_gear[slot]) && (slot != 5 || isOpen(U_PERK2, 0)); }
static Mods modsWorn() { Mods m; for (int i = 0; i < GSLOTS; i++) if (wearing(i) && (i != 5 || g_gear[5] != g_gear[4])) gearOf(i).f(m); return m; }
static void equip(int slot, int item) { if (slot >= 4 && item && g_gear[9 - slot] == item) g_gear[9 - slot] = g_gear[slot]; g_gear[slot] = item; }   // (a perk that's in the other slot swaps with this one)

// ---------------------------------------------------------------- medals: a mountain's best score, on any difficulty
static const long long MEDALAT[4] = { 50000, 250000, 1000000, 2500000 }; static const int MEDALXP[4] = { 500, 1000, 2000, 4000 };
static const char* MEDALN[4] = { "BRONZE", "SILVER", "GOLD", "BLACK DIAMOND" };
static int medalOf(long long best) { int n = 0; while (n < 4 && best >= MEDALAT[n]) n++; return n; }
static long long mtnBest(int m) { return tmax(g_bestM[m][0], tmax(g_bestM[m][1], g_bestM[m][2])); }

// ---------------------------------------------------------------- goals
enum { G_RUN, G_SUM, G_KILLS, G_HEADS, G_STREAK, G_COMBO, G_SCORE, G_KM, G_KMH, G_GATES, G_GRIND };   // things counted by name in one run, or over as many as it takes; the rest read the run's own numbers
struct GoalDef { const char* text; int kind; const char* key; int n, xp, mtn; };                       // key: how the event's name begins (| or another). mtn: only offered once this mountain is open
static const GoalDef GOALS[] = {
    { "kill %s in one run", G_KILLS, 0, 15, 400, -1 },                  { "%s slalom gates in one run", G_GATES, 0, 8, 400, -1 },
    { "ski %s km in one run", G_KM, 0, 5, 400, -1 },                    { "%s perfect landings", G_SUM, "PERFECT LANDING", 5, 400, -1 },
    { "grind %s m in one run", G_GRIND, 0, 100, 500, -1 },      { "%s headshots in one run", G_HEADS, 0, 5, 500, -1 },
    { "reach %s km/h", G_KMH, 0, 150, 500, -1 },                        { "smash %s snowmen", G_SUM, "SNOWMAN", 12, 500, -1 },
    { "kill a boss", G_SUM, "BOSS", 1, 800, -1 },                       { "hit %s shots in a row", G_STREAK, 0, 10, 600, -1 },
    { "saw %s people in half", G_SUM, "BY SAW", 12, 600, -1 },          { "survive %s events", G_SUM, "SURVIVED", 2, 700, -1 },
    { "burn %s people", G_SUM, "BY FLAMER", 12, 600, -1 },              { "score %s in one run", G_SCORE, 0, 100000, 800, -1 },
    { "blast %s with the RPG", G_SUM, "BY RPG", 15, 600, -1 },          { "jump clean over a gorge", G_SUM, "GORGE JUMP", 1, 700, 1 },
    { "win a trick contest", G_SUM, "YOU BEAT", 1, 800, -1 },           { "minigun %s people", G_SUM, "BY MINIGUN", 40, 700, -1 },
    { "%s caves without a wipeout", G_SUM, "CLEAN THROUGH", 3, 700, -1 }, { "a combo worth %s", G_COMBO, 0, 25000, 800, -1 },
    { "snipe %s flying snowballs", G_SUM, "SNOWBALL SNIPED", 5, 700, -1 }, { "kill %s in one run", G_KILLS, 0, 60, 1000, -1 },
    { "let the mountain kill %s", G_SUM, "BY NATURE", 8, 800, -1 },     { "jump a train", G_SUM, "TRAIN JUMP|OFF THE ROOF", 1, 1000, 3 },
    { "%s clean slalom courses", G_SUM, "CLEAN COURSE", 4, 900, -1 },   { "%s collaterals", G_SUM, "COLLATERAL|MEGA COLLATERAL", 3, 900, -1 },
    { "a midair to midair kill", G_SUM, "DOGFIGHT|SKY ", 1, 1000, -1 }, { "ski %s km in one run", G_KM, 0, 20, 1200, -1 },
    { "shoot down a helicopter", G_SUM, "CHOPPER DOWN", 1, 1000, -1 },  { "drop an icicle on someone", G_SUM, "ICICLED", 1, 1000, -1 },
    { "an event without a scratch", G_SUM, "NOT EVEN|OUTRAN|NOT A SCR", 1, 1000, -1 }, { "score %s in one run", G_SCORE, 0, 400000, 1500, -1 },
    { "jump %s lava streams", G_SUM, "LAVA JUMP", 4, 1000, -1 },        { "kill %s bosses in one run", G_RUN, "BOSS", 3, 1500, -1 },
    { "reach %s km/h", G_KMH, 0, 200, 1200, -1 },                       { "kill %s elites", G_SUM, "ELITE DOWN", 15, 1500, -1 },
    { "hit %s shots in a row", G_STREAK, 0, 30, 1500, -1 },             { "score %s in one run", G_SCORE, 0, 1500000, 3000, -1 } };
static const int NGOAL = sizeof GOALS / sizeof GOALS[0];
struct GoalSlot { int id; long long n; bool done; };                     // n: how far along (kept between runs only for the ones that add up)
static GoalSlot g_goal[3] = { { 0 }, { 1 }, { 2 } }; static unsigned long long g_goalDone = 0; static int g_goalLap = 0;   // which are behind you; and how many times you've been through the lot (each time round asks and pays half as much again)
static long long goalNeed(int id) { const GoalDef& g = GOALS[id]; return g.n == 1 || g.kind == G_KMH ? g.n : (long long)(g.n * (1 + 0.5f * g_goalLap)); }
static int goalXp(int id) { return (int)(GOALS[id].xp * (1 + 0.5f * g_goalLap)); }
static void fmtN(long long v, char* b, size_t n) { if (v < 1000) { snprintf(b, n, "%lld", v); return; } char t[32]; snprintf(t, sizeof t, "%lld", v); const int l = (int)strlen(t); size_t o = 0; for (int i = 0; i < l && o + 2 < n; i++) { if (i && (l - i) % 3 == 0) b[o++] = ','; b[o++] = t[i]; } b[o] = 0; }   // 1,234,567
static void goalText(int id, char* b, size_t n) { char q[32]; fmtN(goalNeed(id), q, sizeof q); snprintf(b, n, GOALS[id].text, q); }
// possible with the mountains and the guns you have
static bool goalOk(int id) {
    const GoalDef& g = GOALS[id]; if (!mtnOpen(g.mtn)) return false; if (!g.key) return true;
    return !strcmp(g.key, "BY SAW") ? weaponOpen(W_SAW) : !strcmp(g.key, "BY RPG") ? weaponOpen(W_RPG) : !strcmp(g.key, "BY FLAMER") ? weaponOpen(W_FLAME) : !strcmp(g.key, "BY MINIGUN") ? weaponOpen(W_MINI) : true;
}
// the next one to hand out after `from`: not behind you, not running already, and one you can do
static int goalNext(int from) {
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 1; i <= NGOAL; i++) { const int id = (from + i + NGOAL) % NGOAL; if (g_goalDone >> id & 1 || !goalOk(id)) continue; bool used = false; for (auto& g : g_goal) used |= g.id == id; if (!used) return id; }
        if (pass) break; unsigned long long keep = 0; bool any = false; for (int i = 0; i < NGOAL; i++) if (!(g_goalDone >> i & 1)) { bool used = false; for (auto& g : g_goal) used |= g.id == i; if (used) any = true; }
        if (any) return -1; g_goalDone = keep; g_goalLap++; }   // been through them all: round again
    return -1;
}
static void goalSwap(int s) { const int id = goalNext(g_goal[s].id); if (id >= 0) { g_goal[s] = GoalSlot(); g_goal[s].id = id; } }
static void goalsCheck() { for (int i = 0; i < 3; i++) if (g_goal[i].id >= 0 && !goalOk(g_goal[i].id)) goalSwap(i); }   // (one that was running when its gun got locked)
static bool g_goalsOn = false;                                            // this run counts (set in resetRun)
static void goalCount(const char* name) {
    if (!g_goalsOn) return;
    for (auto& g : g_goal) { if (g.id < 0 || g.done) continue; const GoalDef& d = GOALS[g.id]; if (d.kind > G_SUM) continue;
        for (const char* k = d.key; k; ) { const char* e = strchr(k, '|'); const size_t l = e ? (size_t)(e - k) : strlen(k); if (!strncmp(name, k, l)) { g.n++; break; } k = e ? e + 1 : 0; } }
}
// every step of a run: has one of them been reached?
static void goalStep() {
    if (!g_goalsOn) return;
    for (auto& g : g_goal) { if (g.id < 0 || g.done) continue;
        switch (GOALS[g.id].kind) { case G_KILLS: g.n = S.kills; break; case G_HEADS: g.n = S.heads; break; case G_STREAK: g.n = S.bestStreak; break; case G_COMBO: g.n = tmax(S.bestCombo, S.pending * (long long)S.mult); break; case G_SCORE: g.n = S.total; break;
            case G_KM: g.n = (long long)((P.pos.z - P.startZ) / 1000); break; case G_KMH: g.n = (long long)(g_runSpeedMax * 3.6f); break; case G_GATES: g.n = g_gatesHit; break; case G_GRIND: g.n = (long long)g_grindM; break; default: break; }
        if (g.n < goalNeed(g.id)) continue;
        g.done = true; g.n = goalNeed(g.id); char t[64], b[80]; goalText(g.id, t, sizeof t); snprintf(b, sizeof b, "GOAL: %s", t); popup(b, C_GOLD, 1); g_au.ui(S_SPECIAL, 0.5f, 1.4f); }
}
static void goalsBegin(bool counts) { g_goalsOn = counts; for (auto& g : g_goal) { g.done = false; if (g.id >= 0 && GOALS[g.id].kind != G_SUM) g.n = 0; } }

// ---------------------------------------------------------------- the end of a run: everything it earned, for the screen that shows it
static struct Life { long long runs, m, kills, bosses, secs; } LF;          // since the day you got the pass
struct Earned { bool on; int score, goals, medal, medalN, total, lvl0, lvl1; long long xp0; int goalId[3], goalPay[3]; long long goalNeed_[3]; };
static u32 g_hintDone = 0;                                                 // which controls a new player has been shown (menu.h)
static Earned ER = {}; static bool g_seenNew = true; static int g_runBosses = 0;
static int xpForScore(long long pts) { return pts <= 0 ? 0 : (int)(9.0 * pow((double)pts, 0.47) * (g_diff == 0 ? 0.8 : g_diff == 2 ? 1.3 : 1.0)); }   // ten times the points is three times the xp, so a short run is never worth nothing
// medal0: what this mountain had before the run. Once per run, however it ended
static void finishProgress(int medal0) {
    if (!g_goalsOn) return; g_goalsOn = false; ER = Earned(); ER.on = true; ER.xp0 = g_xp; ER.lvl0 = levelOf(g_xp); ER.score = xpForScore(S.total);
    for (int i = 0; i < 3; i++) { GoalSlot& g = g_goal[i]; ER.goalId[i] = -1; if (g.id < 0 || !g.done) continue; ER.goalId[i] = g.id; ER.goalNeed_[i] = goalNeed(g.id); ER.goalPay[i] = goalXp(g.id); ER.goals += ER.goalPay[i]; }
    if (!g_daily) for (int k = medal0, m = medalOf(mtnBest(g_mtn)); k < m; k++) { ER.medal += MEDALXP[k]; ER.medalN = k + 1; }
    ER.total = ER.score + ER.goals + ER.medal; g_xp += ER.total; ER.lvl1 = levelOf(g_xp); if (ER.lvl1 > ER.lvl0 && ER.lvl0 < TOPLVL) g_seenNew = false;
    for (int i = 0; i < 3; i++) if (ER.goalId[i] >= 0) g_goalDone |= 1ull << ER.goalId[i];
    for (int i = 0; i < 3; i++) if (ER.goalId[i] >= 0) { const int from = g_goal[i].id, id = goalNext(tmax(from, tmax(g_goal[(i + 1) % 3].id, g_goal[(i + 2) % 3].id))); g_goal[i] = GoalSlot(); g_goal[i].id = id; }
    for (int i = 0; i < 3; i++) if (g_goal[i].id < 0) g_goal[i].id = goalNext(-1);
    LF.runs++; LF.m += (long long)(P.pos.z - P.startZ); LF.kills += S.kills; LF.bosses += g_runBosses; LF.secs += (long long)g_playT;
    LOG("ski pass: +%d xp (%d score, %d goals, %d medal), level %d -> %d", ER.total, ER.score, ER.goals, ER.medal, ER.lvl0, ER.lvl1);
}
// a save from before the guns were on the pass: the list was shorter, in another order, and the levels cost more. Everything it had open
// stays open, whatever the new list makes of its level; only the guns go by level now
static void migrateOwn() {
    static const Unlock OLD[26] = { { 0, 2 }, { U_MTN, 2 }, { 1, 1 }, { U_MTN, 3 }, { 4, 2 }, { 3, 1 }, { U_MTN, 4 }, { U_PERK2, 0 }, { 2, 3 }, { U_MTN, 5 }, { 0, 1 }, { 4, 4 }, { 3, 2 }, { 1, 2 }, { 4, 3 }, { 0, 4 }, { 2, 2 }, { 3, 3 }, { 4, 8 }, { 1, 3 }, { 4, 5 }, { 0, 3 }, { 2, 1 }, { 3, 4 }, { 4, 6 }, { 4, 7 } };
    u32 own = 0; for (int i = 0; i < 26; i++) { const long long l = i + 2; if (g_own >> i & 1 || g_xp >= 900 * (l - 1) + 100 * l * (l - 1)) own |= 1u << unlockIdx(OLD[i].slot, OLD[i].item); } g_own = own;
}
// a save from before there was a ski pass: the records in it are worth what they'd be worth now, and nothing it was using gets taken away
static void migrateProgress() {
    double x = 0; bool any = false; const int d0 = g_diff; for (int m = 0; m < NMTN; m++) { for (int d = 0; d < 3; d++) if (g_bestM[m][d] > 0) { any = true; g_diff = d; x += xpForScore(g_bestM[m][d]); } for (int k = 0, n = medalOf(mtnBest(m)); k < n; k++) x += MEDALXP[k]; } g_diff = d0;
    if (!any) return; g_xp = (long long)x; for (int i = 0; i < NUNLOCK; i++) { const Unlock& u = UNLOCKS[i]; bool had = u.slot == U_MTN || (u.slot == U_PERK2 && g_gear[5]); for (int s = 0; s < GSLOTS; s++) if ((s > 3 ? 4 : s) == u.slot && g_gear[s] == u.item) had = true; if (had) g_own |= 1u << i; }
    LOG("old save: %lld xp from its records, level %d", g_xp, levelOf(g_xp));
}
