// bot.h - headless autoplay for balance testing. Scripted players with different strategies run the real
// simulation (no window, no audio) at a fixed step and write a report. Run: slickerz.exe --autoplay report.txt
#pragma once

enum { BOT_IDLE, BOT_COPS, BOT_BAL, BOT_GREEDY, BOT_TURTLE, BOT_COUNT };
static const char* BOTNAME[BOT_COUNT] = {"IDLE (builds nothing)", "COP SPAM (only beat cops)", "BALANCED",
                                         "GREEDY (rushes income)", "TURTLE (only guards town hall)"};

static float botDps(const Tower& w) {
  // a shot bigger than a typical gang member is mostly wasted
  float typ = ED[E_THUG].hp * hpMult() * 1.5f;
  float d = fminf(towerDmg(w), typ) * towerRate(w);
  if (w.type == T_SHOT) d *= 2.5f;                 // splash
  if (w.type == T_GAS) d = towerDmg(w) * 4.5f * towerRate(w) * 3;  // lingering cloud over a crowd
  return d;
}
static float corner(int b) { return ixPos(b); }
// how many of a landmark's four attack corners a unit of this type on this spot would reach
static int botCover(float cx, float cy, float r, const Landmark& L) {
  int n = 0;
  for (int c = 0; c < 4; c++) {
    float dx = corner(L.bx + (c & 1)) - cx, dy = corner(L.by + (c >> 1)) - cy;
    if (dx * dx + dy * dy < r * r) n++;
  }
  return n;
}
static bool botCovers(const Tower& w, const Landmark& L) {
  float r = w.type == T_CHOPPER ? towerRange(w) + 34 : towerRange(w);
  return botCover(w.cx, w.cy, r, L) > 0;
}
static float g_botCov;  // corner-need covered by the lot botBestLot picked
static bool botBestLot(int li, int type, int& olx, int& oly) {
  const Landmark& L = LM[li];
  float best = -1e9f; bool found = false; g_botCov = 0;
  // firepower already on each attack corner: new units go where it is thinnest
  float cw[4];
  for (int c = 0; c < 4; c++) {
    float px = corner(L.bx + (c & 1)), py = corner(L.by + (c >> 1)), p = 0;
    for (auto& w : TW) {
      float r = w.type == T_CHOPPER ? towerRange(w) + 34 : towerRange(w);
      float dx = px - w.cx, dy = py - w.cy;
      if (dx * dx + dy * dy < r * r) p += botDps(w);
    }
    cw[c] = 100.0f / (1 + p * 0.1f);
  }
  for (int by = L.by - 3; by <= L.by + 3; by++)
    for (int bx = L.bx - 3; bx <= L.bx + 3; bx++)
      for (int k = 0; k < 4; k++) {
        int lx = bx * 2 + (k & 1), ly = by * 2 + (k >> 1);
        LotInfo info = lotInfo(lx, ly);
        if (info.kind == LOT_LANDMARK || findTower(lx, ly) >= 0) continue;
        float x0, y0; lotRect(lx, ly, x0, y0);
        float cx = x0 + LOT * 0.5f, cy = y0 + LOT * 0.5f;
        if (!inZone(cx, cy)) continue;
        Tower t = {}; t.type = type; t.lvl = 1; t.h = info.h;
        float r = type == T_CHOPPER ? towerRange(t) + 34 : towerRange(t);
        float dx = cx - L.cx, dy = cy - L.cy, d = sqrtf(dx * dx + dy * dy);
        float s = -d * 0.5f + info.h * 0.3f, cov = 0;
        for (int c = 0; c < 4; c++) {
          float px = corner(L.bx + (c & 1)) - cx, py = corner(L.by + (c >> 1)) - cy;
          if (px * px + py * py < r * r) cov += cw[c];
        }
        if (cov <= 0) continue;
        s += cov;
        if (s > best) { best = s; olx = lx; oly = ly; found = true; g_botCov = cov; }
      }
  return found;
}
static void botPlace(int type, int lx, int ly) {
  float x0, y0; lotRect(lx, ly, x0, y0);
  float c = towerCost(type);
  Tower w = {};
  w.lx = lx; w.ly = ly; w.type = type; w.lvl = 1; w.cx = x0 + LOT * 0.5f; w.cy = y0 + LOT * 0.5f;
  w.h = lotInfo(lx, ly).h; w.spent = c;
  g_money -= c; TW.push_back(w);
}
static void botPerk(int mode) {
  static const int bal[] = {PK_HOLLOW, PK_OVERTIME, PK_CRIT, PK_TAX, PK_REINF, PK_BINOC, PK_SURPLUS, PK_MARKSMAN,
                            PK_AIR, PK_BUCKSHOT, PK_PEPPER, PK_REPAIR, PK_SPIKES, PK_FLASH, PK_RICOCHET, PK_ROOF,
                            PK_FORFEIT, PK_DONUT};
  static const int greedy[] = {PK_TAX, PK_FORFEIT, PK_DONUT, PK_HOLLOW, PK_OVERTIME, PK_CRIT, PK_SURPLUS, PK_REINF,
                               PK_BINOC, PK_MARKSMAN, PK_AIR, PK_BUCKSHOT, PK_PEPPER, PK_REPAIR, PK_SPIKES, PK_FLASH,
                               PK_RICOCHET, PK_ROOF};
  static const int cops[] = {PK_RICOCHET, PK_HOLLOW, PK_OVERTIME, PK_CRIT, PK_BINOC, PK_SURPLUS, PK_TAX, PK_REINF,
                             PK_FLASH, PK_ROOF, PK_SPIKES, PK_REPAIR, PK_FORFEIT, PK_DONUT, PK_MARKSMAN, PK_AIR,
                             PK_BUCKSHOT, PK_PEPPER};
  if (mode == BOT_IDLE) { takePerk(rnd() % 3); return; }
  const int* pri = mode == BOT_GREEDY ? greedy : mode == BOT_COPS ? cops : bal;
  for (int i = 0; i < PK_COUNT; i++)
    for (int s = 0; s < 3; s++) if (g_choice[s] == pri[i]) { takePerk(s); return; }
  takePerk(0);
}

static int g_botPlan = 0;
static int g_botBuilt[T_COUNT], g_botUps, g_botWait[3];  // wait reasons: 0 no lot, 1 saving for unit, 2 saving for upgrade
static const int PLAN[] = {T_COP, T_COP, T_COP, T_SHOT, T_COP, T_SNIPER, T_SHOT, T_GAS, T_COP, T_SHOT, T_SNIPER,
                           T_CHOPPER, T_SHOT, T_GAS, T_SNIPER, T_CHOPPER};
static const int NPLAN = sizeof(PLAN) / sizeof(PLAN[0]);

static void botAct(int mode) {
  if (mode == BOT_IDLE) return;
  float mult = (1 + 0.25f * g_perk[PK_TAX]) * (1 + g_time / 450.0f);
  bool danger = false;
  for (auto& L : LM) if (L.alive && L.attackT > 0 && L.hp < L.maxhp * 0.5f) danger = true;
  for (int act = 0; act < 8; act++) {
    // income upgrades
    if (mode != BOT_COPS && !danger && (int)TW.size() >= 4 + 2 * g_budget) {
      float payback = budgetCost() / mult;
      if (payback < (mode == BOT_GREEDY ? 240 : 100) && g_money >= budgetCost()) { buyBudget(); continue; }
    }
    // the target with the least firepower for how hard it gets hit
    int need = -1; float worst = 1e30f, newestAlive = -1;
    for (int i = 0; i < (int)LM.size(); i++) if (LM[i].alive) newestAlive = (float)i;
    for (int i = 0; i < (int)LM.size(); i++) {
      const Landmark& L = LM[i];
      if (!L.alive || (mode == BOT_TURTLE && i != 0)) continue;
      float wgt = (i == (int)newestAlive ? 2.6f : i == 0 ? 1.3f : 1.0f) + (L.attackT > 0 ? 1 : 0) + (1 - L.hp / L.maxhp) * 2;
      float pw = 1;
      for (auto& w : TW) if (botCovers(w, L)) pw += botDps(w);
      float ratio = pw / wgt;
      if (ratio < worst) { worst = ratio; need = i; }
    }
    if (need < 0) return;
    // what to buy: the unit type whose best spot gives the most corner protection per dollar
    int type = T_COP;
    if (mode != BOT_COPS) {
      float bv = -1;
      for (int t = 0; t < T_COUNT; t++) {
        if (!g_unlocked[t] || towerCost(t) > g_money + incomeRate() * 10) continue;
        int tx, ty;
        if (!botBestLot(need, t, tx, ty)) continue;
        Tower nt = {}; nt.type = t; nt.lvl = 1; nt.h = lotInfo(tx, ty).h;
        float v = botDps(nt) * g_botCov / towerCost(t);
        if (v > bv) { bv = v; type = t; }
      }
    }
    float cost = towerCost(type);
    // best upgrade among units covering that target (damage gained per dollar)
    int up = -1; float upBest = 0;
    if (mode != BOT_COPS)
      for (int i = 0; i < (int)TW.size(); i++) {
        const Tower& w = TW[i];
        if (w.lvl >= 8 || !botCovers(w, LM[need])) continue;
        if (upCost(w) > g_money) continue;
        float gain = botDps(w) * 0.5f * 100 / upCost(w);
        if (gain > upBest) { upBest = gain; up = i; }
      }
    int covering = 0;
    for (auto& w : TW) if (botCovers(w, LM[need])) covering++;
    int lx, ly;
    bool lot = botBestLot(need, type, lx, ly);
    // upgrade only when it buys more firepower per dollar than a new unit would (or there is no room left)
    Tower nt = {}; nt.type = type; nt.lvl = 1;
    float newGain = lot ? botDps(nt) * g_botCov / cost : 0;
    bool doUp = up >= 0 && (!lot || upBest > newGain);
    (void)covering;
    if (doUp) {
      if (g_money < upCost(TW[up])) { g_botWait[2]++; break; }
      g_selTower = up; tryUpgrade(); g_selTower = -1; g_botUps++;
      continue;
    }
    if (lot && g_money >= cost) { botPlace(type, lx, ly); g_botPlan++; g_botBuilt[type]++; continue; }
    g_botWait[lot ? 1 : 0]++;
    // armory when the army is big enough to be worth multiplying
    if (mode != BOT_COPS && TW.size() >= 8 && g_money >= armoryCost()) {
      float spent = 0; for (auto& w : TW) spent += w.spent;
      if (armoryCost() < spent * 0.3f) { buyArmory(); continue; }
    }
    break;
  }
}

struct BotRun { float t, firstLoss; int lms, lost, towers, kills, level, budget, armory; double earned; float heatMax; char end[48]; double wall; };

static BotRun botRun(int mode, uint32_t seed, float cap, FILE* tl) {
  g_rng = seed; resetGame(); g_state = ST_PLAY; g_botPlan = 0;
  memset(g_botBuilt, 0, sizeof g_botBuilt); g_botUps = 0; memset(g_botWait, 0, sizeof g_botWait);
  BotRun r = {};
  const float dt = 0.05f;
  float actT = 0, logT = 0;
  LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
  if (tl) fprintf(tl, "   time  cash    $/s  units  gang  heat  thugHP  targets  worst-hp  budget armory lvl\n");
  while (g_state == ST_PLAY && g_time < cap) {
    while (g_pending > 0) { rollPerks(); botPerk(mode); }
    actT -= dt;
    if (actT <= 0) { actT = 0.5f; botAct(mode); }
    simulate(dt);
    r.heatMax = fmaxf(r.heatMax, g_heat);
    if (!r.firstLoss && aliveLandmarks() < (int)LM.size()) r.firstLoss = g_time;
    PT.clear(); TR.clear(); FT.clear();
    if (tl && g_time >= logT) {
      logT += 30;
      int alive = aliveLandmarks(); float worst = 1;
      for (auto& L : LM) if (L.alive) worst = fminf(worst, L.hp / L.maxhp);
      fprintf(tl, "  %4.0fs %6.0f %6.1f %5d %5d %5.2f %7.0f   %2d/%-2d     %3.0f%%   %5d %6d %3d\n", g_time, g_money,
              incomeRate(), (int)TW.size(), (int)EN.size(), g_heat, ED[E_THUG].hp * hpMult(), alive, (int)LM.size(),
              worst * 100, g_budget, g_armory, g_level);
    }
    QueryPerformanceCounter(&b);
    if ((b.QuadPart - a.QuadPart) / (double)f.QuadPart > 90) { strcpy(r.end, "wall-clock limit"); break; }
  }
  QueryPerformanceCounter(&b);
  r.wall = (b.QuadPart - a.QuadPart) / (double)f.QuadPart;
  r.t = g_time; r.lms = (int)LM.size(); r.lost = (int)LM.size() - aliveLandmarks(); r.towers = (int)TW.size();
  r.kills = g_kills; r.level = g_level; r.budget = g_budget; r.armory = g_armory; r.earned = g_earned;
  if (!r.end[0]) {
    if (g_state == ST_OVER) strcpy(r.end, LM[0].alive ? "lost 3 targets" : "town hall fell");
    else strcpy(r.end, "survived to the cap");
  }
  return r;
}

static void runAutoplay(const char* path) {
  FILE* o = fopen(path, "w");
  if (!o) return;
  const float CAP = 1800;
  const int SEEDS = 5;
  fprintf(o, "SLICKERZ AUTOPLAY - %d seeds per strategy, runs capped at %.0f min of game time\n\n", SEEDS, CAP / 60);
  for (int m = 0; m < BOT_COUNT; m++) {
    fprintf(o, "== %s\n", BOTNAME[m]);
    float sumT = 0;
    for (int s = 0; s < SEEDS; s++) {
      FILE* tl = m == BOT_BAL && s == 0 ? o : nullptr;
      BotRun r = botRun(m, 0x1234567u + s * 7919u, CAP, tl);
      fprintf(o, "  seed %d: %2d:%02d %-20s 1st loss %2d:%02d  targets %2d lost %d  units %3d  kills %5d  lvl %2d  budget %2d  armory %2d  heat %.2f  [%.1fs]\n",
              s, (int)r.t / 60, (int)r.t % 60, r.end, (int)r.firstLoss / 60, (int)r.firstLoss % 60, r.lms, r.lost,
              r.towers, r.kills, r.level, r.budget, r.armory, r.heatMax, r.wall);
      sumT += r.t;
      if (m >= BOT_BAL)
        fprintf(o, "          built cop %d shot %d sniper %d gas %d heli %d, upgrades %d; waited: no lot %d, saving %d, saving-for-upgrade %d\n",
                g_botBuilt[0], g_botBuilt[1], g_botBuilt[2], g_botBuilt[3], g_botBuilt[4], g_botUps, g_botWait[0], g_botWait[1], g_botWait[2]);
      fflush(o);
    }
    fprintf(o, "  average run: %d:%02d\n\n", (int)(sumT / SEEDS) / 60, (int)(sumT / SEEDS) % 60);
  }
  fclose(o);
}
