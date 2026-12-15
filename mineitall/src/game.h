// game.h - the economy: state, the simulation tick, buying and selling, saving, and the offline catch-up.
#pragma once
#include "data.h"
#include <time.h>

enum Sfx { S_DIG, S_DIG2, S_COIN, S_BUILD, S_HIRE, S_TECH, S_ERR, S_CLICK, S_UNLOCK, S_FANFARE, S_COUNT };
void sfx(int id, float vol = 1.0f, float pitch = 1.0f);

struct MineState { int owned, depth, widen, miners, haulers, pad; double mined[4]; double rigs[N_RIG]; };

// Everything that is saved. Plain data so it can be written in one go.
struct Persist {
    u32 magic, version;
    double cash, rp, lifeCash, lifeMined, lifeRP, playTime, saveTime, repl, wonTime;
    double stock[N_ITEMS], made[N_ITEMS], mult[N_ITEMS];
    u8 seen[N_ITEMS], autoSell[N_ITEMS], tech[N_TECH], recipeOn[64];
    MineState mine[N_SITES];
    int units[N_MACH], ops[N_MACH];
    int tool, cur, engineers, brokers, foremen, bunks, wares, won, clicks, sound, music, pad;
};
static const u32 SAVE_MAGIC = 0x4d494e45, SAVE_VERSION = 3;

struct Cost { double cash; Amt mat[2]; };
struct Msg { char t[120]; u32 col; double at; };

struct Game {
    Persist P;
    // runtime, recomputed every tick
    double powerSup, powerDem, powerRatio, wageFactor, wagesPerSec;
    double recRate[64], machLoad[N_MACH];      // cycles per second per recipe, and how busy each machine type is
    double mDig[N_SITES], mHaul[N_SITES], mRig[N_SITES], mOut[N_SITES];
    double accNet[N_ITEMS], rate[N_ITEMS], accCash, accRP, accTime, incomeRate, rpRate, accSold, soldRate, accDug, dugRate, wasted;
    bool unpaid; double unpaidMsgAt;
    std::vector<Msg> log;
    bool quiet;                                // the bot and the offline catch-up do not log or play sounds

    void msg(u32 col, const char* fmt, ...) {
        if (quiet) return; Msg m; va_list a; va_start(a, fmt); vsnprintf(m.t, sizeof m.t, fmt, a); va_end(a); m.col = col; m.at = P.playTime; log.push_back(m); if (log.size() > 60) log.erase(log.begin());
    }
    bool has(int t) const { return t < 0 || P.tech[t]; }

    void reset() {
        memset(&P, 0, sizeof P); P.magic = SAVE_MAGIC; P.version = SAVE_VERSION; P.mine[0].owned = 1; P.sound = 1; P.music = 1;
        for (int i = 0; i < N_ITEMS; i++) P.mult[i] = 1;
        for (int r = 0; r < 64; r++) P.recipeOn[r] = 1;
        powerSup = powerDem = 0; powerRatio = 1; wageFactor = 1; unpaid = false; unpaidMsgAt = -100; wasted = 0;
        memset(recRate, 0, sizeof recRate); memset(machLoad, 0, sizeof machLoad); memset(mDig, 0, sizeof mDig); memset(mHaul, 0, sizeof mHaul); memset(mRig, 0, sizeof mRig); memset(mOut, 0, sizeof mOut);
        memset(accNet, 0, sizeof accNet); memset(rate, 0, sizeof rate); accCash = accRP = accTime = incomeRate = rpRate = accSold = soldRate = accDug = dugRate = 0; log.clear();
    }

    // ------------------------------------------------------------ multipliers
    double toolPower() const { return TOOLS[P.tool].power; }
    double minerMult() const { double m = 1; if (has(T_BLASTING)) m *= 1.5; if (has(T_DYNAMITE)) m *= 2; if (has(T_LIGHT)) m *= 1.5; return m; }
    double haulMult() const { double m = 1; if (has(T_BARROW)) m *= 1.5; if (has(T_RAILS)) m *= 2; if (has(T_HEADFRAME)) m *= 2; if (has(T_CONVEYOR)) m *= 1.5; if (has(T_DEEPSHAFT)) m *= 2; if (has(T_AUTOMATION)) m *= 2; return m; }
    double opMult() const { double m = 1; if (has(T_CONVEYOR)) m *= 2; if (has(T_AUTOMATION)) m *= 5; if (has(T_AI)) m *= 10; return m; }
    double rpMult() const { double m = 1; if (has(T_SLIDERULE)) m *= 2; if (has(T_COMPUTER)) m *= 5; if (has(T_AI)) m *= 20; return m; }
    double marketScale() const { double m = 1; if (has(T_RAILROAD)) m *= 8; if (has(T_TELEGRAPH)) m *= 8; if (has(T_GLOBAL)) m *= 20; if (has(T_EXCHANGE)) m *= 50; return m; }
    double liquidity() const { return (5000 + 0.06 * P.lifeCash) * marketScale(); }
    int brokerSlots() const { int per = has(T_COMPUTER) ? 10 : has(T_TELEGRAPH) ? 3 : 1; return P.brokers * per; }
    double yieldMult(int mach) const { return (mach == M_CRUSHER && has(T_FLOTATION)) ? 1.5 : 1.0; }
    double storageCap() const { return 1000.0 * pow(4.0, P.wares); }

    // ------------------------------------------------------------ crew
    int roleCount(int r) const {
        int n = 0;
        if (r == CR_MINER) for (int s = 0; s < N_SITES; s++) n += P.mine[s].miners;
        if (r == CR_HAULER) for (int s = 0; s < N_SITES; s++) n += P.mine[s].haulers;
        if (r == CR_OPERATOR) for (int m = 0; m < N_MACH; m++) n += P.ops[m];
        if (r == CR_ENGINEER) n = P.engineers; if (r == CR_BROKER) n = P.brokers; if (r == CR_FOREMAN) n = P.foremen;
        return n;
    }
    int crew() const { int n = 0; for (int r = 0; r < N_ROLE; r++) n += roleCount(r); return n; }
    int crewCap() const { return 10 + P.bunks * 8 * (has(T_HOUSING) ? 5 : 1); }
    double hireCost(int r, int k = 1) const { double c = 0; int n = roleCount(r); for (int i = 0; i < k; i++) c += ROLES[r].hire * pow(ROLES[r].growth, n + i); return c; }
    double foremanBonus() const { double f = tmin((double)P.foremen, crew() / 15.0); return 1 + 0.08 * f; }
    int foremanMax() const { return tmax(1, crew() / 15); }
    int facesOf(int s) const { return SITES[s].faces + P.mine[s].widen * 2; }
    int minersMax(int s) const { return facesOf(s) * 5; }
    // move the crew of an idle claim to the deepest claim that still has work; returns how many moved
    int moveCrew(int from) {
        int to = -1; for (int s = N_SITES - 1; s >= 0; s--) if (s != from && P.mine[s].owned && workLayer(s) >= 0) { to = s; break; } if (to < 0) return 0;
        MineState &A = P.mine[from], &B = P.mine[to]; int mv = tmin(A.miners, minersMax(to) - B.miners); if (mv < 0) mv = 0; A.miners -= mv; B.miners += mv; int h = A.haulers; B.haulers += h; A.haulers = 0;
        if (mv + h) msg(0xe8c070, "Sent %d crew from the %s to the %s.", mv + h, SITES[from].name, SITES[to].name); return mv + h;
    }
    int rigToScrap(int s, int r) const { for (int q = 0; q < r && q < R_REPL; q++) if (P.mine[s].rigs[q] >= 1) return q; return -1; }
    bool rigRoom(int s, int r) const { return r == R_REPL || rigsIn(s) < facesOf(s) || rigToScrap(s, r) >= 0; }
    int rigsIn(int s) const { int n = 0; for (int r = 0; r < R_REPL; r++) n += (int)P.mine[s].rigs[r]; return n; }

    // ------------------------------------------------------------ costs
    bool afford(const Cost& c) const { if (P.cash < c.cash - 1e-9) return false; for (int k = 0; k < 2; k++) if (c.mat[k].n > 0 && P.stock[c.mat[k].item] < c.mat[k].n - 1e-9) return false; return true; }
    void pay(const Cost& c) { P.cash -= c.cash; for (int k = 0; k < 2; k++) if (c.mat[k].n > 0) P.stock[c.mat[k].item] = tmax(0.0, P.stock[c.mat[k].item] - c.mat[k].n); }
    Cost machCost(int m) const { const MachDef& d = MACHS[m]; Cost c; int n = P.units[m]; c.cash = d.cash * pow(1.15, n); for (int k = 0; k < 2; k++) { c.mat[k] = d.mat[k]; c.mat[k].n = ceil(d.mat[k].n * pow(1.12, n)); } return c; }
    Cost toolCost(int t) const { Cost c; c.cash = TOOLS[t].cash; c.mat[0] = TOOLS[t].mat[0]; c.mat[1] = TOOLS[t].mat[1]; return c; }
    Cost rigCost(int s, int r) const { const RigDef& d = RIGS[r]; double n = r == R_REPL ? P.repl : P.mine[s].rigs[r]; if (r == R_REPL) n = tmin(n, 30.0); Cost c; c.cash = d.cash * pow(d.growth, n); for (int k = 0; k < 2; k++) { c.mat[k] = d.mat[k]; c.mat[k].n = ceil(d.mat[k].n * pow(tmin(d.growth, 1.25), n)); } return c; }
    Cost siteCost(int s) const { Cost c = {}; c.cash = SITES[s].price; return c; }
    Cost layerCost(int s, int l) const { const LayerDef& L = SITES[s].L[l]; Cost c; c.cash = L.cash; c.mat[0] = L.mat[0]; c.mat[1] = L.mat[1]; return c; }
    Cost widenCost(int s) const { int w = P.mine[s].widen; Cost c = {}; c.cash = tmax(150.0, SITES[s].price * 0.25) * pow(1.9, w); c.mat[0].item = CUT_STONE; c.mat[0].n = ceil(20 * (w + 1) * pow(4.0, s)); return c; }
    Cost bunkCost() const { int n = P.bunks; Cost c = {}; c.cash = 100 * pow(1.35, n); c.mat[0].item = BRICK; c.mat[0].n = n >= 3 ? 10.0 * (n + 1) : 0; if (n >= 10) { c.mat[1].item = STEEL; c.mat[1].n = 5.0 * (n - 9); } return c; }
    Cost wareCost() const { int n = P.wares; Cost c = {}; c.cash = 300 * pow(4.5, n); c.mat[0].item = BRICK; c.mat[0].n = 20.0 * (n + 1); return c; }
    Cost techCost(int t) const { Cost c = {}; c.cash = TECHS[t].cash; c.mat[0] = TECHS[t].mat; return c; }

    bool techReady(int t) const { if (P.tech[t]) return false; for (int k = 0; k < 2; k++) if (TECHS[t].pre[k] >= 0 && !P.tech[TECHS[t].pre[k]]) return false; return true; }
    bool techAfford(int t) const { return techReady(t) && P.rp >= TECHS[t].rp - 1e-9 && afford(techCost(t)); }
    bool machUnlocked(int m) const { return has(MACHS[m].tech); }
    bool recipeUnlocked(int r) const { return machUnlocked(RECIPES[r].mach) && has(RECIPES[r].tech); }

    // ------------------------------------------------------------ actions (return true on success)
    bool research(int t) {
        if (!techAfford(t)) return false; P.rp -= TECHS[t].rp; pay(techCost(t)); P.tech[t] = 1; msg(0x8cdcff, "Researched %s.", TECHS[t].name); sfx(S_TECH); return true;
    }
    bool buyMach(int m) { if (!machUnlocked(m)) return false; Cost c = machCost(m); if (!afford(c)) return false; pay(c); P.units[m]++; sfx(S_BUILD); if (P.units[m] == 1) msg(0xe8c070, "Built your first %s. Give it an operator.", MACHS[m].name); return true; }
    bool sellMach(int m) { if (P.units[m] <= 0) return false; P.units[m]--; return true; }
    bool buyTool() {
        int t = P.tool + 1; if (t >= N_TOOLS || !has(TOOLS[t].tech)) return false; Cost c = toolCost(t); if (!afford(c)) return false; pay(c); P.tool = t;
        msg(0xffd870, "New tool: %s. Your miners get one too.", TOOLS[t].name); sfx(S_UNLOCK); return true;
    }
    bool buySite(int s) {
        if (P.mine[s].owned || !has(SITES[s].tech)) return false; Cost c = siteCost(s); if (!afford(c)) return false; pay(c); P.mine[s].owned = 1; P.cur = s;
        msg(0xffd870, "Bought the %s.", SITES[s].name); sfx(S_FANFARE); return true;
    }
    bool deepen(int s) {
        MineState& M = P.mine[s]; int l = M.depth + 1; if (!M.owned || l >= SITES[s].nl || !has(SITES[s].L[l].tech)) return false; Cost c = layerCost(s, l); if (!afford(c)) return false; pay(c); M.depth = l;
        msg(0xffd870, "%s: opened the %s.", SITES[s].name, SITES[s].L[l].name); sfx(S_UNLOCK); return true;
    }
    bool widen(int s) { if (!P.mine[s].owned) return false; Cost c = widenCost(s); if (!afford(c)) return false; pay(c); P.mine[s].widen++; sfx(S_BUILD); return true; }
    bool buyBunk() { Cost c = bunkCost(); if (!afford(c)) return false; pay(c); P.bunks++; sfx(S_BUILD); return true; }
    bool buyWare() { Cost c = wareCost(); if (!afford(c)) return false; pay(c); P.wares++; sfx(S_BUILD); return true; }
    bool buyRig(int s, int r) {
        if (!has(RIGS[r].tech) || !P.mine[s].owned) return false; int scrap = -1; if (r != R_REPL && rigsIn(s) >= facesOf(s)) { scrap = rigToScrap(s, r); if (scrap < 0) return false; }
        Cost c = rigCost(s, r); if (!afford(c)) return false; pay(c); if (scrap >= 0) { P.mine[s].rigs[scrap] -= 1; msg(0xc0c0c0, "The old %s is scrapped to make room.", RIGS[scrap].name); } if (r == R_REPL) { P.repl += 1; msg(0x8cff8c, "A replicator wakes up and starts digging."); } else P.mine[s].rigs[r] += 1; sfx(S_BUILD); return true;
    }
    // hire: role, and where (mine index for miners and haulers, machine for operators)
    bool canHire(int r, int where) const {
        if (!has(ROLES[r].tech)) return false; if (crew() >= crewCap()) return false;
        if (r == CR_MINER && P.mine[where].miners >= minersMax(where)) return false;
        if (r == CR_FOREMAN && P.foremen >= foremanMax()) return false;
        if (r == CR_OPERATOR && P.ops[where] * 1.0 >= P.units[where] / opMult() - 1e-9) return false;
        return P.cash >= hireCost(r);
    }
    bool hire(int r, int where) {
        if (!canHire(r, where)) return false; P.cash -= hireCost(r);
        if (r == CR_MINER) P.mine[where].miners++; else if (r == CR_HAULER) P.mine[where].haulers++; else if (r == CR_OPERATOR) P.ops[where]++;
        else if (r == CR_ENGINEER) P.engineers++; else if (r == CR_BROKER) P.brokers++; else P.foremen++;
        sfx(S_HIRE, 0.7f); return true;
    }
    bool fire(int r, int where) {
        int* p = r == CR_MINER ? &P.mine[where].miners : r == CR_HAULER ? &P.mine[where].haulers : r == CR_OPERATOR ? &P.ops[where] : r == CR_ENGINEER ? &P.engineers : r == CR_BROKER ? &P.brokers : &P.foremen;
        if (*p <= 0) return false; (*p)--; return true;
    }
    int opsNeeded(int m) const { return (int)ceil(P.units[m] / opMult() - 1e-9); }

    // ------------------------------------------------------------ market
    double price(int i) const { return ITEMS[i].price * P.mult[i]; }
    double sell(int i, double q) {
        q = tmin(q, P.stock[i]); if (q <= 0) return 0; double b = ITEMS[i].price, L = liquidity(), m0 = P.mult[i], fl = 0.02, rev, m1 = m0 * exp(-q * b / L);
        if (m1 >= fl) rev = L * (m0 - m1); else { double q1 = m0 > fl ? L / b * ::log(m0 / fl) : 0; rev = L * tmax(0.0, m0 - fl) + (q - q1) * b * fl; m1 = fl; }
        P.mult[i] = m1; P.stock[i] -= q; P.cash += rev; P.lifeCash += rev; accCash += rev; accSold += rev; return rev;
    }
    // importing: anything you have seen can be bought, at 2.5x the going price, and buying pushes the price up
    double buyPrice(int i) const { return ITEMS[i].price * 2.5 * tmax(1.0, P.mult[i]); }
    double importCost(int i, double q) const { double L = liquidity(), b = ITEMS[i].price * 2.5, m0 = tmax(1.0, P.mult[i]); return L * 2.5 * m0 * (exp(q * ITEMS[i].price / L) - 1) * (b / (ITEMS[i].price * 2.5)); }
    bool buy(int i, double q) {
        q = tmin(q, storageCap() - P.stock[i]); if (q <= 0) return false; double c = importCost(i, q); if (P.cash < c) return false;
        P.cash -= c; accCash -= c; add(i, q); accNet[i] -= q; P.mult[i] = tmin(5.0, tmax(1.0, P.mult[i]) * exp(q * ITEMS[i].price / liquidity())); sfx(S_COIN, 0.5f, 0.8f); return true;
    }
    // buy whatever materials a cost is short of; returns false (and buys nothing) if it can't cover it all
    bool importFor(const Cost& c) {
        double total = 0; for (int k = 0; k < 2; k++) if (c.mat[k].n > 0) { double miss = c.mat[k].n - P.stock[c.mat[k].item]; if (miss > 0) total += importCost(c.mat[k].item, miss); }
        if (total <= 0 || P.cash < c.cash + total) return false;
        for (int k = 0; k < 2; k++) if (c.mat[k].n > 0) { double miss = c.mat[k].n - P.stock[c.mat[k].item]; if (miss > 0) buy(c.mat[k].item, miss + 1e-6); } return true;
    }
    double importTotal(const Cost& c) const { double total = 0; for (int k = 0; k < 2; k++) if (c.mat[k].n > 0) { double miss = c.mat[k].n - P.stock[c.mat[k].item]; if (miss > 0) total += importCost(c.mat[k].item, miss); } return total; }
    double marketTarget(int i) const { return 1 + 0.22 * sin(P.playTime * (0.004 + 0.0007 * (i % 7)) + i * 1.7) * (0.6 + 0.4 * sin(P.playTime * 0.0011 + i)); }

    // ------------------------------------------------------------ stock
    void add(int i, double n) {
        if (n <= 0) return; double cap = storageCap(); double room = tmax(0.0, cap - P.stock[i]); double put = tmin(n, room); P.stock[i] += put; P.made[i] += n; accNet[i] += put; wasted += n - put; P.seen[i] = 1;
    }
    void take(int i, double n) { P.stock[i] = tmax(0.0, P.stock[i] - n); accNet[i] -= n; }

    // the layer currently being dug in a mine, or -1 when the open layers are exhausted
    int workLayer(int s) const { const MineState& M = P.mine[s]; if (!M.owned) return -1; for (int l = 0; l <= M.depth && l < SITES[s].nl; l++) if (M.mined[l] < SITES[s].L[l].mass) return l; return -1; }
    bool exhausted(int s) const { const MineState& M = P.mine[s]; int l = SITES[s].nl - 1; return M.mined[l] >= SITES[s].L[l].mass; }
    double siteMined(int s) const { double t = 0; for (int l = 0; l < SITES[s].nl; l++) t += P.mine[s].mined[l]; return t; }
    double siteMass(int s) const { double t = 0; for (int l = 0; l < SITES[s].nl; l++) t += SITES[s].L[l].mass; return t; }

    // dig tonnes out of a mine; returns how much actually came out
    double dig(int s, double t) {
        double got = 0; MineState& M = P.mine[s];
        while (t > 1e-12) {
            int l = workLayer(s); if (l < 0) break; const LayerDef& L = SITES[s].L[l];
            double take_ = tmin(t, L.mass - M.mined[l]); M.mined[l] += take_; if (M.mined[l] >= L.mass * (1 - 1e-12)) { M.mined[l] = L.mass; msg(0xffa060, "%s: the %s is worked out.", SITES[s].name, L.name); }
            t -= take_; got += take_;
            double W = 0; for (int k = 0; k < 8; k++) W += L.comp[k].n; for (int k = 0; k < 8; k++) if (L.comp[k].n > 0) add(L.comp[k].item, take_ * L.comp[k].n / W);
        }
        P.lifeMined += got; accDug += got; if (SITES[s].rpPerTon > 0) { double r = got * SITES[s].rpPerTon * rpMult(); P.rp += r; P.lifeRP += r; accRP += r; }
        return got;
    }
    // when nothing anywhere is left to dig, crews pick over the spoil heaps of the deepest layer: slow, but never stuck
    void tailings(int s, int l, double t) {
        if (t <= 0) return; const LayerDef& L = SITES[s].L[l]; double W = 0; for (int k = 0; k < 8; k++) W += L.comp[k].n;
        for (int k = 0; k < 8; k++) if (L.comp[k].n > 0) add(L.comp[k].item, t * L.comp[k].n / W); accDug += t;
    }
    double clickTons(int s) const { int l = workLayer(s); if (l < 0) return 0; return toolPower() * minerMult() / SITES[s].L[l].hard; }
    double clickDig() { int s = P.cur; double t = dig(s, clickTons(s)); if (t > 0) P.clicks++; return t; }

    // ------------------------------------------------------------ the tick
    void runRecipes(int m, double budget, double& used) {
        used = 0;
        // share the machine's time fairly between every recipe that has its inputs, then hand what is left over to the rest
        double avail[64]; int live = 0;
        for (int r = 0; r < N_RECIPES; r++) { avail[r] = 0; const RecipeDef& R = RECIPES[r]; if (R.mach != m || !P.recipeOn[r] || !has(R.tech)) continue;
            double n = 1e300; for (int k = 0; k < 3; k++) if (R.in[k].n > 0) n = tmin(n, P.stock[R.in[k].item] / R.in[k].n); if (n > 0 && n < 1e300) { avail[r] = n; live++; } }
        if (!live) return;
        double share[64]; double left = budget; int open = live;
        for (int r = 0; r < N_RECIPES; r++) share[r] = 0;
        for (int pass = 0; pass < 6 && left > 1e-15 && open > 0; pass++) {
            double each = left / open; open = 0; double gave = 0;
            for (int r = 0; r < N_RECIPES; r++) if (avail[r] > share[r]) { double g = tmin(each, avail[r] - share[r]); share[r] += g; gave += g; if (avail[r] > share[r] + 1e-15) open++; }
            left -= gave; if (gave <= 0) break;
        }
        for (int r = 0; r < N_RECIPES && budget > 1e-15; r++) {
            const RecipeDef& R = RECIPES[r]; if (share[r] <= 0) continue;
            double n = share[r]; for (int k = 0; k < 3; k++) if (R.in[k].n > 0) n = tmin(n, P.stock[R.in[k].item] / R.in[k].n); if (n <= 0) continue;
            for (int k = 0; k < 3; k++) if (R.in[k].n > 0) take(R.in[k].item, n * R.in[k].n);
            double y = yieldMult(m); for (int k = 0; k < 3; k++) if (R.out[k].n > 0) add(R.out[k].item, n * R.out[k].n * y);
            if (R.rp > 0) { double g = n * R.rp * rpMult(); P.rp += g; P.lifeRP += g; accRP += g; }
            budget -= n; used += n; recRate[r] += n;
        }
    }
    void tick(double dt) {
        if (dt <= 0) return; P.playTime += dt; for (int r = 0; r < 64; r++) recRate[r] = 0;
        double fb = foremanBonus(), om = opMult();
        auto active = [&](int m) { return tmin((double)P.units[m], P.ops[m] * om); };
        // generators first
        powerSup = 0;
        for (int m = 0; m < N_MACH; m++) if (MACHS[m].powerGen > 0 && P.units[m]) {
            double a = active(m) * wageFactor, full = a * MACHS[m].speed * dt, used = 0; bool fuel = false; for (int r = 0; r < N_RECIPES; r++) if (RECIPES[r].mach == m) fuel = true;
            double frac = 1; if (fuel) { runRecipes(m, full, used); frac = full > 0 ? used / full : 0; }
            powerSup += a * MACHS[m].powerGen * frac; machLoad[m] = P.units[m] ? a * frac / P.units[m] : 0;
        }
        powerDem = 0; for (int m = 0; m < N_MACH; m++) powerDem += MACHS[m].powerUse * active(m);
        for (int s = 0; s < N_SITES; s++) if (P.mine[s].owned && workLayer(s) >= 0) for (int r = 0; r < R_REPL; r++) powerDem += P.mine[s].rigs[r] * RIGS[r].power;
        powerRatio = powerDem > 0 ? tmin(1.0, powerSup / powerDem) : 1;
        // mines
        int workable = 0; for (int s = 0; s < N_SITES; s++) if (workLayer(s) >= 0) workable++;
        double tp = toolPower(), mm = minerMult(), hm = haulMult();
        for (int s = 0; s < N_SITES; s++) {
            mDig[s] = mHaul[s] = mRig[s] = mOut[s] = 0; MineState& M = P.mine[s]; if (!M.owned) continue; int l = workLayer(s);
            bool tail = false; if (l < 0) { if (workable) continue; tail = true; l = tmin(M.depth, SITES[s].nl - 1); }
            double hard = SITES[s].L[l].hard;
            mDig[s] = M.miners * tp * mm * fb * wageFactor / hard;
            mHaul[s] = (1 + M.haulers * 1.5 * hm * wageFactor) / (1 + 0.5 * l);
            for (int r = 0; r < R_REPL; r++) mRig[s] += M.rigs[r] * RIGS[r].rate * powerRatio / hard;
            if (P.repl > 0 && workable) mRig[s] += P.repl / workable * RIGS[R_REPL].rate / hard;
            mOut[s] = tmin(mDig[s], mHaul[s]) + mRig[s];
            if (tail) { mOut[s] *= 0.1; tailings(s, l, mOut[s] * dt); } else dig(s, mOut[s] * dt);
        }
        // machines
        for (int m = 0; m < N_MACH; m++) if (MACHS[m].powerGen <= 0 && P.units[m]) {
            double a = active(m) * fb * wageFactor; if (MACHS[m].powerUse > 0) a *= powerRatio; double full = a * MACHS[m].speed * dt, used = 0; runRecipes(m, full, used);
            machLoad[m] = P.units[m] ? used / (P.units[m] * fb * MACHS[m].speed * dt) : 0;
        }
        for (int r = 0; r < 64; r++) recRate[r] /= dt;
        // research
        double rpg = (0.02 + P.engineers * 0.15 * wageFactor) * rpMult() * dt; P.rp += rpg; P.lifeRP += rpg; accRP += rpg;
        // brokers
        int slots = brokerSlots(); for (int i = 0; i < N_ITEMS && slots > 0; i++) if (P.autoSell[i]) { slots--; if (P.stock[i] > 0) { double s0 = P.stock[i]; sell(i, s0); accNet[i] += 0; } }
        // wages
        wagesPerSec = 0; for (int r = 0; r < N_ROLE; r++) wagesPerSec += roleCount(r) * ROLES[r].wage;
        double w = wagesPerSec * dt; accCash -= w;
        if (P.cash >= w) { P.cash -= w; wageFactor = 1; unpaid = false; } else { P.cash = 0; wageFactor = 0.3; if (!unpaid && P.playTime - unpaidMsgAt > 60) { msg(0xff6050, "Can't make payroll! The crew slows to a crawl."); unpaidMsgAt = P.playTime; } unpaid = true; }
        // market drift back toward its own slow trend
        double k = 1 - exp(-0.02 * dt); for (int i = 0; i < N_ITEMS; i++) P.mult[i] += (marketTarget(i) - P.mult[i]) * k;
        // replicators breed while there is somewhere to dig
        if (P.repl >= 1 && workable) P.repl *= exp((has(T_SINGULARITY) ? 0.03 : 0.015) * dt);
        // statistics, once a second
        accTime += dt;
        if (accTime >= 1) {
            double a = accTime >= 5 ? 1.0 : 0.35; for (int i = 0; i < N_ITEMS; i++) { rate[i] += (accNet[i] / accTime - rate[i]) * a; accNet[i] = 0; }
            incomeRate += (accCash / accTime - incomeRate) * a; rpRate += (accRP / accTime - rpRate) * a; soldRate += (accSold / accTime - soldRate) * a; dugRate += (accDug / accTime - dugRate) * a;
            accCash = accRP = accSold = accDug = 0; accTime = 0;
        }
        if (!P.won && P.lifeMined >= earthMass() * 0.9999) { P.won = 1; P.wonTime = P.playTime; msg(0xffffff, "THE WORLD IS MINED. There is nothing left but you and a very large pile."); sfx(S_FANFARE); }
    }

    // ------------------------------------------------------------ save / load
    bool save(const char* path) { P.saveTime = (double)time(0); FILE* f = fopen(path, "wb"); if (!f) return false; bool ok = fwrite(&P, sizeof P, 1, f) == 1; fclose(f); return ok; }
    bool load(const char* path) {
        FILE* f = fopen(path, "rb"); if (!f) return false; Persist q; bool ok = fread(&q, sizeof q, 1, f) == 1; fclose(f);
        if (!ok || q.magic != SAVE_MAGIC || q.version != SAVE_VERSION) return false; reset(); P = q; return true;
    }
    // run the time the game was closed, coarsely; returns what was earned
    double catchUp(double secs) {
        secs = clampd(secs, 0, 12 * 3600.0); if (secs < 5) return 0; double c0 = P.lifeCash, m0 = P.lifeMined; bool q = quiet; quiet = true;
        double step = secs > 3600 ? 2.0 : 1.0; for (double t = 0; t < secs; t += step) tick(tmin(step, secs - t));
        quiet = q; msg(0x8cdcff, "While you were away (%s): dug %s t, earned %s.", fmtT(secs), fmtN(P.lifeMined - m0), fmtM(P.lifeCash - c0)); return P.lifeCash - c0;
    }

    // ------------------------------------------------------------ the next thing to aim for, shown under the log
    const char* hint() const {
        const MineState& B = P.mine[0];
        if (P.clicks < 5) return "Click the mine (or hold SPACE) to dig with your bare hands.";
        if (P.lifeCash < 3) return "Open the MARKET and sell your dirt.";
        if (P.tool < 1) return "Buy a garden trowel in the MINE tab. Digging x2.4.";
        if (!P.tech[T_SIFT]) return "Research Sifting in RESEARCH. You think about it in your spare time.";
        if (roleCount(CR_MINER) == 0) return "Hire a miner. They dig while you do other things.";
        if (!P.units[M_SIEVE]) return "Build a sieve in WORKS and give it an operator.";
        if (P.tool < 2) return "Save up for a spade.";
        if (!P.tech[T_KILN]) return "Research Fire Clay so your clay turns into bricks.";
        if (!P.units[M_KILN]) return "Build a kiln. It burns coal, which you will find deeper.";
        if (B.depth < 1) return "Open the Subsoil layer of your backyard.";
        if (!P.engineers) return "Hire an engineer in CREW to speed up research.";
        if (!P.tech[T_MASON] || !P.units[M_MASON]) return "Stonecutting turns stone into cut stone, for widening mines.";
        if (!P.mine[1].owned) return "Buy the Creek Claim in WORLD. Tin and gold.";
        if (!P.tech[T_STAMP]) return "Research the Stamp Mill to crush ore into concentrate.";
        if (!P.tech[T_BLOOM]) return "Research the Bloomery to smelt bars.";
        if (!P.tech[T_LEDGER]) return "Bookkeeping lets brokers sell for you.";
        if (!P.mine[2].owned) return "Buy the Hill Quarry: coal and iron.";
        if (!P.tech[T_STEEL]) return "Work toward Bessemer Steel: coke, blast furnace, foundry.";
        if (!P.tech[T_STEAM]) return "Steam Power, then the machines get big.";
        if (!P.mine[3].owned) return "The Mountain Lode needs a headframe. Silver and gold.";
        if (!P.tech[T_HALL]) return "Electrolysis, then the Hall Process opens the Desert Basin.";
        if (!P.mine[4].owned) return "Buy the Desert Basin.";
        if (!P.tech[T_MANTLEDRILL]) return "Tunnel boring, geothermal, then mantle drills.";
        if (!P.mine[5].owned) return "Buy the Continental Crust. All of it.";
        if (!P.tech[T_VONNEUMANN]) return "Self-Replication: diggers that build diggers.";
        if (P.repl < 1) return "Build your first replicator.";
        if (!P.tech[T_SHIELD]) return "Thermal Shielding opens the mantle.";
        if (!P.mine[6].owned || !P.mine[7].owned) return "Buy the mantle claims in WORLD.";
        if (!P.tech[T_CORETAP]) return "Core Tap opens the outer core.";
        if (!P.mine[8].owned) return "Buy the Outer Core.";
        if (!P.tech[T_SINGULARITY]) return "The Singularity Pick opens the inner core.";
        if (!P.mine[9].owned) return "Buy the Inner Core. Finish it.";
        if (!P.won) return "Mine it all.";
        return "You mined it all. The universe is next, but not today.";
    }
};
