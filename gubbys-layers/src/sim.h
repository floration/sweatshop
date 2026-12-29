// sim.h - all the rules and numbers. No drawing in here, so the bot (bot.cpp) can play 60 hours in a minute.
// Dig -> gubbies -> clear layers -> fire the kiln -> let the giant eat -> hang a planet -> squash the sky -> dig into the ball, for ever.
// Every part has its own wall made of time, and a choice on its own page is the way through: hands for the crusts (Layers), heat for the
// batch (Kiln), the giant's orders (Giant), and which planet gets the sun (Sky). Hands and seconds are plain, linear things on purpose:
// a bigger pile of clay does not get you through these walls, spending the hands well does.
// Amounts are Lg (a logarithm), things you count one by one are Big (base.h, big.h). Neither has an upper limit.
#pragma once
#include "base.h"

static const int TIERS = 8, LAYERS = 6, SPOTS = 5, GLAZES = 6, TREES = 12, AUTOS = 8, REPS = 3, ORGANS = 6, KINDS = 6, STARS = 100;
static const double T_BASE[TIERS] = { 1, 2, 4, 6, 9, 13, 18, 24 }, T_INC[TIERS] = { 3, 4, 5, 6, 8, 10, 12, 15 };
static const double L_NEED[LAYERS] = { 3.5, 6.5, 11, 17, 26, 39 };
static const double CRUST[LAYERS] = { 40, 250, 900, 2000, 3600, 5500 };          // how many seconds of one hand the crust over the next layer takes, under the first planet and before his first order
static const char* T_NAME[TIERS] = { "Nibblet", "Twotop", "Hardhat", "Hornsby", "Peeper", "Potts", "Queenie", "Party Gub" };
static const char* L_NAME[LAYERS] = { "Grass", "Honey", "Coral", "Grape", "Mint", "Rose" };
static const char* C_WHAT[LAYERS] = { "Your scraper x4", "The four smallest x2", "Hands 10% faster", "All clay x4", "Kiln bakes 10% faster", "Bites +5%" };
static const char* Z_NAME[GLAZES] = { "Meadow", "Honey", "Coral", "Grape", "Sky", "Milk" };
static const char* Z_WHAT[GLAZES] = { "The four smallest x2", "Your scraper x10", "Pots from firing x1.5", "Layer clay x1.5", "The four biggest x2", "All clay x8" };
static const char* P_NAME[GLAZES] = { "Picnic", "Sunset", "Jam", "Dusk", "Cloud", "Clover" };          // glaze i next to glaze i + 1
static const char* P_WHAT[GLAZES] = { "All clay x6", "Your scraper x20", "Shards x2", "Layer clay x1.5", "All gubbies x1.4", "Pots x1.6" };
struct TreeDef { const char* name; const char* what; double cost; int need; };
static const TreeDef TREE[TREES] = {
    { "Coral glaze", "Unlocks a glaze: pots x1.5", 3, -1 }, { "Long handle", "Each tuft earns 10% of a second's clay, not 2%", 12, -1 }, { "Third spot", "One more pot on the shelf", 25, -1 },
    { "Grape glaze", "Unlocks a glaze: layer clay x1.5", 60, 0 }, { "Good buddies", "Every 10 bought gives x2.2", 200, 1 }, { "Fourth spot", "One more pot on the shelf", 500, 2 },
    { "Sky glaze", "Unlocks a glaze: big gubbies x2", 1500, 3 }, { "Warm kiln", "All clay x fires since the last meal", 5000, 4 }, { "Fifth spot", "One more pot on the shelf", 2e4, 5 },
    { "Milk glaze", "Unlocks a glaze: all clay x8", 8e4, 6 }, { "Crumbly clay", "Crusts are a third thinner", 3e5, 7 }, { "Fine grit", "Layer clay x2", 2e6, 8 } };
static const double BRICK0 = 7, BRICK1 = 1, BRICKX = 1.5, STARX = 1.15;          // fire bricks: once all twelve are bought, shards buy these for ever. The first costs 10^7, each next one ten times more. The X: what one brick or one star does to all clay
struct AutoDef { const char* name; const char* what; double cost; };
static const AutoDef AUTO[AUTOS] = { { "Wind-up scraper", "Scrapes by itself", 1 }, { "Small talk", "The small four buy themselves", 2 }, { "Big talk", "The big four buy themselves", 3 }, { "Layer cake", "Layer upgrades buy themselves", 6 },
    { "Pilot light", "The kiln fires by itself", 15 }, { "Glue", "Shards spend themselves", 40 }, { "Deep sleep", "Works 24 hours while closed", 80 }, { "Dinner bell", "He eats and shops by himself", 200 } };
static const char* A_TIP[AUTOS] = { "", "", "", "Buys them. Where the hands go is still up to you.", "Fires the kiln at the best moment, as hot as you set it in the Kiln tab.", "Buys everything shards can buy and fills empty spots on the shelf. Your own pots stay where you put them.", "", "Eats at the best moment. If you tell it to, it waits until his order is ready. Once you have every helper, he buys his own belly, oven and teeth too." };
static const char* R_NAME[REPS] = { "Bigger belly", "Clay oven", "Sharp teeth" }; static const char* R_WHAT[REPS] = { "All clay x10", "Pots x2", "Bites x1.5" }; static const double R_COST[REPS] = { 3, 10, 60 }, R_GROW[REPS] = { 8, 12, 40 };
static const char* O_NAME[ORGANS] = { "Mouth", "Throat", "Stomach", "Liver", "Heart", "Brain" };
static const char* O_RULE[ORGANS] = { "No scraping by hand after the first clay", "Only the four smallest gubbies come along", "The kiln stays cold", "Half of the hands stay home", "Every 10 bought gives only x1.6", "No layer upgrades and no glazes" };
static const char* O_GIVE[ORGANS] = { "Scraper x100", "The four smallest x3", "Pots x3", "Hands work x1.5", "Every 10 bought gives +0.15 more", "Glazes work half again as well" };
static const double O_OPEN[ORGANS] = { 5, 25, 100, 400, 1000, 2500 };       // bites eaten in total before each one opens
static const char* K_NAME[KINDS] = { "Home", "Pip", "Hoop", "Frost", "Ember", "Hollow" };
static const char* K_RULE[KINDS] = { "The plain one", "Crusts half as hard, only six sizes of gubby", "Digs and bakes three times as fast, clay / 1,000", "Layer clay x3, pots work less well", "Pots x20, every gubby half as strong", "All sizes from the start, crusts half harder" };
static const char* K_GIVE[KINDS] = { "clay", "bites", "gubbies", "layer clay", "pots", "clay" };
static const double ORBIT[KINDS] = { 800, 2e8, 3e11, 4e14, 2e16, 1e18 };          // bites for planet 2, 3, 4, 5, 6 and the big squash
static const double THICK[KINDS] = { 1.5, 11, 28, 36, 42, 54 }, SECS[KINDS] = { 140, 550, 800, 950, 1100, 1250 };          // with this many planets up: how much harder the crusts are, and for how many seconds everybody works on each clay of an order
static const int DISH[KINDS] = { 8, 12, 15, 18, 21, 24 };          // and that many of his orders served

struct Rates { Lg tier[TIERS], clay, hand, share, col, pots, shards, bites; Big power; double speed, crust, bake; int open; };
struct World {
    int kind = 0; Lg clay = ZERO, dug = ZERO, n[TIERS], col[LAYERS], made[LAYERS]; Big b[TIERS], cl[LAYERS], brick; int layer = 0; Lg pots = ZERO, shards = ZERO, best = ZERO, cps = ZERO; int shelf[SPOTS], want[SPOTS]; bool mine = false; u32 tree = 0; int fires = 0, eats = 0, organ = -1; double tFire = 0, tEat = 0; Lg pkF, pkE, rtE, mxE, runE; double tMx = 0;
    int broke = 0; double crust = 0; int wt[LAYERS + 1] = {};        // crusts broken since the last meal, work done on the next one, and how the hands are split: 0 to 3 parts for the crust, then for each layer
    int heat = 1, bakeH = 0, hb[3] = {}; double bakeT = 0; Lg bakeP = ZERO, bakeS = ZERO;       // what is in the kiln right now, and batches of each heat finished since the last meal
    World() { for (int& x : want) x = -1; clearRun(); clearFire(); }
    void clearRun() { clay = dug = ZERO; for (int i = 0; i < TIERS; i++) { n[i] = ZERO; b[i] = 0; } layer = 0; tFire = 0; pkF = 0; cps = ZERO; }
    void clearFire() { clearRun(); for (int i = 0; i < LAYERS; i++) { col[i] = made[i] = ZERO; cl[i] = 0; } broke = 0; crust = 0; bakeT = 0; bakeP = bakeS = ZERO; for (int& x : hb) x = 0; pots = shards = ZERO; tree = 0; brick = 0; fires = 0; for (int& s : shelf) s = -1; tEat = 0; pkE = 0; rtE = 0; mxE = 0; runE = 0; tMx = 0; }
    void stray() { n[0] = 0; }          // after every reset one Nibblet stays behind, so nothing ever stands still
    bool has(int t) const { return tree >> t & 1; }
    bool allTree() const { return tree == (1u << TREES) - 1; }
    int spots() const { return 2 + has(2) + has(5) + has(8); }
    bool glaze(int g) const { return g < 2 || has((g - 2) * 3); }
    Big hands() const { Big h = 1; for (const Big& x : b) h += fl(x / 10); return h; }        // every full ten of a size sends one more pair of hands
    bool target(int k) const { return k == 0 ? broke < LAYERS : k - 1 < broke; }        // k: 0 the crust, 1 to 6 the layers. Is there work for hands?
    int parts() const { int n = 0; for (int k = 0; k <= LAYERS; k++) if (target(k)) n += wt[k]; return n; }
    double part(int k) const { const int n = parts(); return n && target(k) ? (double)wt[k] / n : 0; }
};
static int pairOf(int a, int b) { if (a < 0 || b < 0) return -1; if ((a + 1) % GLAZES == b) return a; if ((b + 1) % GLAZES == a) return b; return -1; }
static const double HEAT_P[3] = { 3, 1, 0.3 }, HEAT_S[3] = { 0.3, 1, 3 }, HEAT_T[3] = { 90, 40, 15 }; static const char* H_NAME[3] = { "Gentle", "Hot", "Roaring" };
static const double HUGE_ = 1e13;       // from an amount of 10^HUGE_ on, prices are too small a part of it to be worth subtracting
struct Wish { int type, a, b; Lg n; };          // what he orders. 0: n clay of layers a and b, 1: n batches of heat a, 2: glazes a and b side by side, 3: n hands at once

struct Sim {
    std::vector<World> w; int planets = 1; Lg bites = ZERO, bitTot = ZERO, bitEver = ZERO; u32 autos = 0, off = 0, organs = 0; Big rep[REPS]; double time = 0, tOrbit = 0; bool ended = false; int totFires = 0, totEats = 0; double tufts = 0; int star[KINDS] = {}; Lg dough = ZERO; int squashes = 0;
    int sun = 0, dishes = 0, wishNo = 0, plain = 0; bool hold = true; Big wishP = 20, wishH = 20, topP = 20, topH = 20; double wishT = 0;        // the sunny planet is the one that cooks. Orders are sized by the most hands (H) and hand power (P) there were when he thought of them; plain: meals without the order since then
    Sim() { w.resize(1); }
    bool automat(int a) const { return (autos & ~off) >> a & 1; }
    bool org(int o) const { return organs >> o & 1; }
    int stars() const { int n = 0; for (int s : star) n += s; return n; }
    int marks() const { if (planets < 2) return 0; const double f = un(bitTot - lg(ORBIT[planets - 1])); return f >= 0.6 ? 3 : f >= 0.3 ? 2 : f >= 0.1 ? 1 : 0; }      // three marks on the way to the next planet, at 10, 30 and 60 of 100. Each makes his bites x1.5 until then
    static Lg starAt(int n) { return 42 * pow(1.035, n); }       // how deep a planet must be dug for its star number n + 1
    bool sunny(int wi) const { return wi == sun && planets > 1; }

    // what a neighbor's depth counts for: all of it up to 100 digits, then less and less. With all of it two neighbors dig each other to infinity
    static Lg soft(const Lg& s) { return s <= 100 ? s : Big::p10((lgB(s) - 2) * 0.5 + 2); }
    void rates(int wi, Rates& r) const {
        const World& q = w[wi]; const int k = q.kind; Lg all = 0, small = 0, big = 0; r.hand = 0; double share = 0.02; r.col = 0; r.pots = 0; r.shards = 0; r.bites = 0; r.speed = (k == 2 ? 3 : 1) * (sunny(wi) ? 2 : 1); r.crust = (k == 1 ? 0.5 : k == 5 ? 1.5 : 1) * THICK[planets - 1] * (1 + 0.1 * tmin(dishes, DISH[planets - 1])); r.bake = 1;          // every order he gets makes the crusts a tenth harder, until there are enough for the next planet
        const double ten = q.organ == 4 ? 1.6 : (q.has(4) ? 2.2 : 2.0) + (org(4) ? 0.15 : 0); Lg clay = q.layer * lg(3) + ladd(0, q.pots) * (k == 3 ? 0.75 : 1.0) + q.brick * lg(BRICKX) + stars() * lg(STARX); if (squashes) clay += Big::p10(dough);          // every dough is a whole x10
        r.power = q.hands() * ((org(3) ? 1.5 : 1.0) * (q.organ == 3 ? 0.5 : 1.0) * (sunny(wi) ? 2 : 1));
        if (q.organ != 5) { r.hand += q.cl[0] * lg(4); small += q.cl[1] * lg(2); r.power *= 1 + q.cl[2] * 0.1; clay += q.cl[3] * lg(4); r.bake += tmin(num(q.cl[4]), 1e6) * 0.1; r.bites += lgB(1 + q.cl[5] * 0.05); }
        if (q.organ != 5) { const double z = org(5) ? 1.5 : 1; for (int i = 0; i < q.spots(); i++) { switch (q.shelf[i]) { case 0: small += lg(2) * z; break; case 1: r.hand += z; break; case 2: r.pots += lg(1.5) * z; break; case 3: r.col += lg(1.5) * z; break; case 4: big += lg(2) * z; break; case 5: clay += lg(8) * z; break; }
            if (i) switch (pairOf(q.shelf[i - 1], q.shelf[i])) { case 0: clay += lg(6) * z; break; case 1: r.hand += lg(20) * z; break; case 2: r.shards += lg(2) * z; break; case 3: r.col += lg(1.5) * z; break; case 4: all += lg(1.4) * z; break; case 5: r.pots += lg(1.6) * z; break; } } }
        if (q.has(1)) share += 0.08; if (q.has(7)) clay += lg(1 + q.fires); if (q.has(10)) r.crust *= 0.67; if (q.has(11)) r.col += lg(2); if (org(0)) r.hand += 2; if (org(1)) small += lg(3); if (org(2)) r.pots += lg(3);
        const Lg B = ladd(0, bitTot); clay += B * 1.2; r.pots += B * 0.12; clay += rep[0]; r.pots += rep[1] * lg(2); r.bites += rep[2] * lg(1.5); const int g = planets - 1; clay += g * 3; r.pots += g * 0.7; r.bites += g * 1.2 + marks() * lg(1.5) + dishes * lg(1.15);          // a well fed giant takes bigger bites: whoever is short of bites gets there with more orders
        if (k == 2) clay -= 3; if (k == 3) r.col += lg(3); if (k == 4) { r.pots += lg(20); all -= lg(2); }
        for (int d = -1; d <= 1; d += 2) { const int o = wi + d; if (o < 0 || o >= (int)w.size()) continue; const Lg s = soft(tmax(0, w[o].best)); switch (w[o].kind) { case 0: clay += s * 0.05; break; case 1: r.bites += s * 0.012; break; case 2: all += s * 0.006; break; case 3: r.col += lgB(1 + s * 0.01); break; case 4: r.pots += s * 0.02; break; case 5: clay += s * 0.08; break; } }
        for (int i = 0; i < TIERS; i++) r.tier[i] = fl(q.b[i] / 10) * lg(ten) + all + (i < 4 ? small : big);
        r.clay = clay; r.share = lg(share); r.open = k == 5 ? TIERS : tmin(TIERS, 2 + q.layer); if (k == 1) r.open = tmin(r.open, 6); if (q.organ == 1) r.open = tmin(r.open, 4);
    }
    Lg need(int l) const { return L_NEED[l]; }
    static Big ceilB(const Big& x) { return -fl(-(x - 1e-9)); }
    double crustOf(int l, const Rates& r) const { return CRUST[l] * r.crust; }
    Big handsOn(const World& q, int k, const Rates& r) const { return r.power * q.part(k); }        // how much gets done there in a second
    static Lg tierCost(int t, const Big& b) { return T_BASE[t] + T_INC[t] * fl(b / 10); }
    static Lg colCost(const Big& l) { return lg(5) + lgB(l + 1) * 3; }        // 5, 40, 135, 320 ... Coral makes the hands faster that dig Coral, so anything flatter runs away
    static Lg brickCost(const Big& n) { return BRICK0 + n * BRICK1; }
    Lg repCost(int i) const { return lg(R_COST[i]) + rep[i] * lg(R_GROW[i]); }
    Lg tuft(const World& q, const Rates& r) const { return ladd(r.hand, q.cps + r.share + tmin(1, r.hand * 0.04)); }    // clay from one scraped tuft
    void earn(World& q, const Lg& a) { lput(q.clay, a); lput(q.dug, a); q.best = tmax(q.best, q.dug); }
    static void pay(Lg& have, const Lg& c) { if (have < HUGE_) have = lsub(have, c); }

    // the levels of anything that costs 10^(base + inc * level), as many as the money allows, however many that is
    static bool lots(Lg& have, Big& n, const Lg& base, const Lg& inc) {
        bool any = false; const Big G = fl((have - base) / inc); if (!have.inf() && G > n + 6) { pay(have, base + inc * (G - 1) - lsub(0, -inc)); n = G; any = true; }
        if (have < HUGE_) for (int g = 0; g < 40; g++) { const Lg c = base + inc * n; if (!can(have, c)) break; pay(have, c); n += 1; any = true; } return any;
    }
    bool buyTier(int wi, int t, bool max, const Rates& r) {
        World& q = w[wi]; if (t >= r.open || (t && !q.b[t - 1])) return false; bool any = false;
        if (max && !q.clay.inf()) { const Big G = fl((q.clay - 1 - T_BASE[t]) / T_INC[t]); if (G > fl(q.b[t] / 10) + 3) { const Big was = q.b[t]; pay(q.clay, T_BASE[t] + T_INC[t] * (G - 1) + 1 - lsub(0, -T_INC[t])); q.b[t] = G * 10; lput(q.n[t], lgB(tmax(1, q.b[t] - was))); any = true; } }
        if (q.clay < HUGE_ || !max) for (int g = 0; g < 500; g++) { const Lg c = tierCost(t, q.b[t]); if (!can(q.clay, c)) break; int k = 10 - mod10(q.b[t]); const double f = un(tmin(q.clay - c, 3)) + 1e-9; if (f < k) k = (int)f; if (!max) k = 1; if (k < 1) break; pay(q.clay, c + lg(k)); q.b[t] += k; lput(q.n[t], lg(k)); any = true; if (!max) break; }
        return any;
    }
    static double cubes(double n) { const double s = n * (n + 1) / 2; return s * s * 5; }        // what the first n levels of a layer cost together
    bool buyCol(int wi, int l, bool max = false) {
        World& q = w[wi]; if (l >= q.broke || q.organ == 5) return false; Lg& have = q.col[l]; const Lg c = colCost(q.cl[l]); if (!can(have, c)) return false; if (!max) { pay(have, c); q.cl[l] += 1; return true; }
        if (have < 28 && q.cl[l] < 1e9) { const double h = un(have), a = num(q.cl[l]), all = cubes(a) + h * (1 + 1e-10); double n = tmax(a + 1, floor(sqrt(2 * sqrt(all / 5))) - 2); while (cubes(n + 1) <= all) n += 1; const double left = h - (cubes(n) - cubes(a)); q.cl[l] = n; have = left > 1e-3 ? lg(left) : ZERO; return true; }
        const Big n = fl(Big::p10((have - lg(1.25)) / 4)); if (n > q.cl[l]) { q.cl[l] = n; return true; } return false;
    }
    bool buyTree(int wi, int t) { World& q = w[wi]; if (q.has(t) || (TREE[t].need >= 0 && !q.has(TREE[t].need)) || !can(q.shards, lg(TREE[t].cost))) return false; pay(q.shards, lg(TREE[t].cost)); q.tree |= 1u << t; return true; }
    bool buyBrick(int wi, bool max) { World& q = w[wi]; if (!q.allTree()) return false; if (max) return lots(q.shards, q.brick, BRICK0, BRICK1); const Lg c = brickCost(q.brick); if (!can(q.shards, c)) return false; pay(q.shards, c); q.brick += 1; return true; }
    bool buyAuto(int a) { if (autos >> a & 1 || !can(bites, lg(AUTO[a].cost))) return false; pay(bites, lg(AUTO[a].cost)); autos |= 1u << a; return true; }
    bool buyRep(int i, bool max = false) { if (max) return lots(bites, rep[i], lg(R_COST[i]), lg(R_GROW[i])); const Lg c = repCost(i); if (!can(bites, c)) return false; pay(bites, c); rep[i] += 1; return true; }

    // ---- the kiln. A firing takes the run at once, the pots come out when the batch is baked. One batch at a time
    static bool kilnOpen(const World& q) { return q.layer >= 2 || q.fires > 0; }
    Lg fireGain(int wi, const Rates& r) const { const World& q = w[wi]; if (q.organ == 2 || q.layer < 2 || q.dug < 6) return ZERO; return (q.dug - 6) * 0.17 + 0.35 + r.pots; }
    Lg fireMin(int wi) const { return tmax(0, w[wi].pots - 1); }        // it does not light for less than a tenth of the pots you have: that would only cost you the run
    bool canFire(int wi, const Rates& r) const { return w[wi].bakeT <= 0 && fireGain(wi, r) >= fireMin(wi) - 1e-9; }
    static double bakeTime(int ht, const Rates& r) { return HEAT_T[ht] / r.bake / r.speed; }          // real seconds
    bool fire(int wi, const Rates& r) {
        World& q = w[wi]; if (!canFire(wi, r)) return false; const Lg g = fireGain(wi, r); const int h = q.heat; q.bakeP = floorL(g + lg(HEAT_P[h])); q.bakeS = floorL(g + lg(HEAT_S[h]) + r.shards); q.bakeH = h; q.bakeT = HEAT_T[h]; q.fires++; totFires++; q.clearRun(); q.stray(); return true;
    }
    static Lg floorL(const Lg& a) { return a > 12 ? a : a < -1e-9 ? ZERO : lg(floor(un(a) + 1e-6)); }
    // pots can be moved at any time; there is only one of each glaze. glaze -1 takes the pot away
    void place(int wi, int spot, int glaze) {
        World& q = w[wi]; if (spot < 0 || spot >= q.spots() || (glaze >= 0 && !q.glaze(glaze))) return; for (int i = 0; i < SPOTS; i++) if (glaze >= 0 && i != spot && q.shelf[i] == glaze) q.shelf[i] = q.shelf[spot]; q.shelf[spot] = glaze; q.mine = true; for (int i = 0; i < q.spots(); i++) q.want[i] = q.shelf[i];
        for (int i = q.spots(); i < SPOTS; i++) for (int j = 0; j < q.spots(); j++) if (q.want[i] >= 0 && q.want[i] == q.want[j]) q.want[i] = -1;
    }
    bool sideBySide(const World& q, int a, int b) const { for (int i = 1; i < q.spots(); i++) if ((q.shelf[i - 1] == a && q.shelf[i] == b) || (q.shelf[i - 1] == b && q.shelf[i] == a)) return true; return false; }

    // ---- the giant
    static constexpr double CHEW = 20;      // seconds between two meals. Without it late meals take one tick, and how fast the game goes would hang on the length of a tick
    static constexpr double PATIENCE = 1500;        // the dinner bell waits this long for the order, then he eats without it
    bool chewing(int wi) const { return w[wi].eats > 0 && w[wi].tEat < CHEW; }
    bool canEat(int wi) const { return w[wi].layer >= LAYERS && !chewing(wi); }
    bool wishing() const { return totEats > 0; }        // the first meal is on the house
    Wish wish() const {
        static const int L[6][2] = { { 0, 1 }, { 2, 3 }, { 1, 5 }, { 0, 4 }, { 3, 5 }, { 2, 4 } }, H[3][2] = { { 2, 6 }, { 0, 3 }, { 1, 5 } }, G[8][2] = { { 1, 2 }, { 0, 2 }, { 1, 3 }, { 0, 3 }, { 2, 4 }, { 1, 4 }, { 0, 4 }, { 2, 5 } }; const int k = wishNo % 5, n = wishNo / 5;
        if (k == 0 || k == 2) { const int* p = L[(n * 2 + k / 2) % 6]; return { 0, p[0], p[1], lgB(two(wishP * SECS[planets - 1])) }; } if (k == 1) { const int* p = H[n % 3]; return { 1, p[0], 0, lg(p[1] + planets - 1) }; } if (k == 3) { const int* p = G[n % 8]; return { 2, p[0], p[1], 0 }; } return { 3, 0, 0, lgB(fl(wishH * 1.1)) };
    }
    static Big two(const Big& x) { if (x.l || x < 100) return fl(x); const double e = pow(10.0, floor(log10(x.m)) - 1); return Big(floor(x.m / e + 0.5) * e); }        // two digits are enough to read
    // how far along a planet is with the order, 0 to 1. Half: the first or the second thing only
    double wishPart(int wi, int half = -1) const {
        const World& q = w[wi]; const Wish o = wish(); auto f = [](const Lg& have, const Lg& n) { return have >= n - 1e-9 ? 1.0 : un(have - n); };
        if (o.type == 0) { const double a = f(q.made[o.a], o.n), b = f(q.made[o.b], o.n); return half == 0 ? a : half == 1 ? b : (a + b) / 2; } if (o.type == 1) return f(lg(q.hb[o.a]), o.n); if (o.type == 2) return sideBySide(q, o.a, o.b) ? 1 : 0; return f(lgB(q.hands()), o.n);
    }
    bool cooking(int wi) const { return wi == sun && wishing(); }
    bool wishDone(int wi) const { return cooking(wi) && wishPart(wi) >= 1; }
    bool waits(int wi) const { return hold && !squashes && cooking(wi) && w[wi].organ < 0 && w[wi].tEat < PATIENCE && wishPart(wi) < 1; }        // the dinner bell keeps quiet
    int plates() const { return 1 + (int)tmin(5.0, floor(wishT / 3600)); }          // for every hour an order had to wait he takes one more plate of it, five more at most. For people who only look in now and then
    void think() { wishP = topP; wishH = topH; plain = 0; wishT = 0; }
    bool otherWish() { if (!plain) return false; wishNo++; think(); return true; }         // after a meal without it he can be talked into something else
    // Bites count the digits of the pile, not the pile: twice as many digits make eight times the bites. With any power of the pile itself one patient meal beats a thousand quick ones. Rounded down when it is eaten
    Lg biteGain(int wi, const Rates& r) const { const World& q = w[wi]; if (!canEat(wi)) return ZERO; return tmax(0, lgB(q.dug / L_NEED[LAYERS - 1]) * 3) + r.bites + lg(2); }
    Lg mealGain(int wi, const Rates& r) const { return floorL(biteGain(wi, r) + (wishDone(wi) ? lg(3 * plates()) : Lg(0))); }          // his order: three times the bites
    bool eat(int wi, const Rates& r) {
        World& q = w[wi]; if (!canEat(wi)) return false; const bool dish = wishDone(wi); const Lg g = mealGain(wi, r); lput(bites, g); lput(bitTot, g); lput(bitEver, g); q.eats++; totEats++; if (q.organ >= 0) { organs |= 1u << q.organ; q.organ = -1; }
        if (dish) { dishes += plates(); wishNo++; think(); } else if (wi == sun) { if (totEats == 1) think(); else plain++; } q.clearFire(); q.stray(); return true;
    }
    bool organOpen(int o) const { return org(o) || bitEver >= lg(O_OPEN[o]) - 1e-9; }
    void startOrgan(int wi, int o) { World& q = w[wi]; if (q.organ >= 0) q.organ = -1; else if (organOpen(o) && !org(o)) q.organ = o; q.clearFire(); q.stray(); }
    void quitOrgan(int wi) { w[wi].organ = -1; w[wi].clearFire(); w[wi].stray(); }
    // ---- the sky
    static constexpr double DRY = 60;       // inside the ball a string has to dry this many seconds, however big the numbers are
    int dishNeed() const { return squashes ? 0 : DISH[planets - 1]; }
    bool canOrbit() const { return (!squashes || tOrbit >= DRY) && dishes >= dishNeed() && can(bitTot, lg(ORBIT[planets - 1])); }
    void clearSky() { for (World& q : w) { q.organ = -1; q.clearFire(); q.stray(); q.best = ZERO; } bites = bitTot = ZERO; for (Big& x : rep) x = 0; tOrbit = 0; dishes = 0; topP = tmax(20, topP * 0.6); topH = tmax(20, topH * 0.6); think(); }
    Lg homeDug() const { for (const World& q : w) if (q.kind == 0) return q.best; return ZERO; }
    Lg doughGain() const { return planets == KINDS && canOrbit() ? floorL(1 + tmax(0, homeDug() - 300) * 0.02) : ZERO; }        // from how deep Home was dug. Dough goes into the exponent, so every squash puts about one more ten on the tower
    bool orbit() {      // hangs the next planet, or squashes all six into the ball
        if (!canOrbit()) return false; if (planets == KINDS) { lput(dough, doughGain()); squashes++; ended = true; planets = 1; sun = 0; for (World& q : w) if (q.kind == 0) { const World home = q; w.assign(1, home); break; } clearSky(); return true; }
        planets++; World n; n.kind = planets - 1; for (int i = 0; i <= LAYERS; i++) n.wt[i] = w[sun].wt[i]; n.heat = w[sun].heat; w.push_back(n); clearSky(); return true;
    }
    void swapOrbit(int a) { if (a >= 0 && a + 1 < (int)w.size()) { std::swap(w[a], w[a + 1]); if (sun == a) sun = a + 1; else if (sun == a + 1) sun = a; } }

    // ---- time
    struct News { bool layer = false, fired = false, ate = false, hung = false, baked = false, broke = false, dish = false; int star = -1; Lg pots = ZERO; };
    void bestShelf(World& q) const {       // a full shelf of the best pots there are, but where you put pots yourself, yours
        static const int P[6][6] = { { 0, 1, -1 }, { 0, 1, 2, -1 }, { 0, 1, 2, 3, -1 }, { 1, 2, 3, 4, 0, -1 }, { 0, 5, 4, 3, 2, 1 }, { 0, 5, 4, 3, 2, 1 } }; int k = 0; while (k < 4 && q.glaze(k + 2)) k++; const int n = q.spots(); u32 used = 0;
        for (int i = 0; i < n; i++) { const int z = q.mine ? q.want[i] : -1; q.shelf[i] = z >= 0 && q.glaze(z) && !(used >> z & 1) ? z : -1; if (q.shelf[i] >= 0) used |= 1u << z; }
        for (int i = 0, o = 0; i < 6 && P[k][i] >= 0; i++) { if (used >> P[k][i] & 1) continue; while (o < n && q.shelf[o] >= 0) o++; if (o < n) { q.shelf[o] = P[k][i]; used |= 1u << P[k][i]; } }
    }
    void work(int wi, double dt, const Rates& r, News* news) {         // the hands
        World& q = w[wi]; if (wi == sun) { topP = tmax(topP, r.power / (sunny(wi) ? 2 : 1)); topH = tmax(topH, q.hands()); } const int all = q.parts(); if (!all) return; const Lg one = lgB(r.power) + lg(dt / all);
        for (int i = 0; i < q.broke; i++) if (q.wt[i + 1]) { const Lg a = one + lg(q.wt[i + 1]) + r.col; lput(q.col[i], a); lput(q.made[i], a); }
        if (q.wt[0] && q.broke < LAYERS) { q.crust += un(one + lg(q.wt[0])); while (q.broke < LAYERS && q.crust >= crustOf(q.broke, r)) { q.crust -= crustOf(q.broke, r); q.broke++; if (news) news->broke = true; } if (q.broke >= LAYERS) q.crust = 0; }
    }
    void tick(int wi, double dt, News* news = 0) {
        World& q = w[wi]; Rates r; rates(wi, r); q.tFire += dt; q.tEat += dt; work(wi, dt, r, news); dt *= r.speed; const Lg d = lg(dt);
        if (q.bakeT > 0) { q.bakeT -= dt * r.bake; if (q.bakeT <= 0) { q.bakeT = 0; if (news) { news->baked = true; news->pots = q.bakeP; } lput(q.pots, q.bakeP); lput(q.shards, q.bakeS); q.bakeP = q.bakeS = ZERO; q.hb[q.bakeH]++; rates(wi, r); } }
        // the whole chain worked out exactly for this stretch of time: size i + j reaches size i through j steps, so it adds with time^j / j!. A long tick then gives what many short ones would
        static const double FAC[TIERS + 1] = { 0, 0.30102999566, 0.47712125472, 0.60205999133, 0.69897000434, 0.77815125038, 0.84509804001, 0.90308998699, 0.95424250944 }; const int op = tmin(r.open, TIERS); Lg got = ZERO, way[TIERS]; for (int i = 1; i < op; i++) way[i] = r.tier[i] - 1 + d;
        { Lg c = r.tier[0] + r.clay + d; for (int j = 0; j < op; j++) { if (j) c += way[j]; c -= FAC[j]; if (!q.n[j].inf()) lput(got, q.n[j] + c); } } for (int i = 0; i < op; i++) { Lg c = 0; for (int j = 1; i + j < op; j++) { c += way[i + j] - FAC[j - 1]; if (!q.n[i + j].inf()) lput(q.n[i], q.n[i + j] + c); } }
        q.cps = q.n[0] > -1 ? q.n[0] + r.tier[0] + r.clay : ZERO; if (got > -5) earn(q, got);
        if (automat(0) && !(q.organ == 0)) earn(q, tuft(q, r) + lg(4) + d); if (q.organ == 0 && q.dug < 1.2) earn(q, lg(1) + d);
        while (q.layer < q.broke && q.dug >= need(q.layer)) { q.layer++; if (news) news->layer = true; rates(wi, r); }          // deep enough and no crust left
        if (automat(2)) for (int i = 7; i > 3; i--) buyTier(wi, i, true, r); if (automat(1)) for (int i = 3; i >= 0; i--) buyTier(wi, i, true, r);
        if (automat(3)) for (int i = 0; i < q.broke; i++) buyCol(wi, i, true);
        if (automat(5)) { for (int i = 0; i < TREES; i++) buyTree(wi, i); buyBrick(wi, true); if (q.fires) bestShelf(q); }
        else if (q.mine && q.fires) for (int i = 0; i < q.spots(); i++) if (q.shelf[i] < 0 && q.want[i] >= 0 && q.glaze(q.want[i])) { bool twice = false; for (int s : q.shelf) twice |= s == q.want[i]; if (!twice) q.shelf[i] = q.want[i]; }          // your pots find their way back after a meal
        const bool awake = canEat(wi), quiet = waits(wi); auto dinner = [&]() { const int was = dishes; eat(wi, r); if (news) { news->ate = true; news->dish = dishes > was; } }; if (awake) { rates(wi, r); if ((wantEat(wi, r) || q.organ >= 0) && automat(7) && !quiet) { dinner(); return; } }
        if (automat(4) && canFire(wi, r) && q.tFire > 5) { const Lg g = fireGain(wi, r); const Wish o = wish(); const bool batch = cooking(wi) && o.type == 1 && o.a == q.heat && wishPart(wi) < 1; const Lg rt = g - lg(q.tFire + 5); const bool peak = rt < q.pkF - 0.06; if (rt > q.pkF || q.pkF == 0) q.pkF = rt; if (batch || g > q.pots + (q.pots < 1 ? -0.3 : 0.0) || (peak && g > q.pots - 0.7)) {
            if (awake && !quiet) { if (automat(7) && q.runE != 0 && q.rtE <= q.runE) { dinner(); return; } q.runE = q.rtE; }          // the pile is never bigger than right before a firing. No better than the one before it? Then it is dinner time
            if (fire(wi, r) && news) news->fired = true; } }
    }
    // bites a minute climb while the pile grows and then fall off again: just past the top is the moment to eat
    // (but not when the kiln has only just cleared the table: then the best pile so far, mxE, has to be back first, unless that takes too long)
    bool wantEat(int wi, const Rates& r) { World& q = w[wi]; const Lg g = biteGain(wi, r); if (g < 0) return false; if (g > 1e12 || q.tEat > 3600) return true; const Lg rt = g - lg(q.tEat + 5) + 20; q.rtE = rt; if (g < q.mxE - 0.01) return g > q.mxE - 1 && q.tEat > q.tMx * 2 + 30; if (g > q.mxE) { q.mxE = g; q.tMx = q.tEat; } if (rt > q.pkE) { q.pkE = rt; return false; } return rt < q.pkE - 0.05; }
    void step(double dt, int view = -1, News* news = 0) {
        time += dt; tOrbit += dt; if (wishing()) wishT += dt; for (int i = 0; i < (int)w.size(); i++) { tick(i, dt, i == view ? news : 0); int& s = star[w[i].kind]; while (s < STARS && w[i].best >= starAt(s)) { s++; if (news) news->star = w[i].kind; } }
        if (automat(7) && autos == (1u << AUTOS) - 1) for (int i = REPS - 1; i >= 0; i--) buyRep(i, true);
        if (squashes && planets < KINDS && canOrbit()) { orbit(); if (news) news->hung = true; }           // inside the ball the planets know their places
    }

    // ---- saving. One reader for every kind of save: older ones have fewer fields at the end of a line, and those get what makes sense
    void write(FILE* f) const {
        auto S = [&](const Big& x) { fprintf(f, " %s", bigStr(x).c_str()); }; fprintf(f, "sim %d", planets); S(bites); S(bitTot); S(bitEver); fprintf(f, " %u %u %u", autos, off, organs); for (const Big& x : rep) S(x); fprintf(f, " %d %.17g %.17g %d %d %d %.17g", w[0].heat, time, tOrbit, (int)ended, totFires, totEats, tufts); for (int s : star) fprintf(f, " %d", s); S(dough); fprintf(f, " %d %d %d %d %d %d", squashes, sun, dishes, wishNo, plain, (int)hold); S(wishP); S(wishH); S(topP); S(topH); fprintf(f, " %.17g\n", wishT);
        for (const World& q : w) {
            fprintf(f, "world %d", q.kind); S(q.clay); S(q.dug); fprintf(f, " %d", q.layer); S(q.pots); S(q.shards); S(q.best); fprintf(f, " %u %d %d %d %.17g %.17g", q.tree, q.fires, q.eats, q.organ, q.tFire, q.tEat); for (int i = 0; i < TIERS; i++) { S(q.n[i]); S(q.b[i]); } for (int i = 0; i < LAYERS; i++) { S(q.col[i]); S(q.cl[i]); } for (int s : q.shelf) fprintf(f, " %d", s); S(q.brick); fprintf(f, " %d", (int)q.mine); for (int s : q.want) fprintf(f, " %d", s);
            fprintf(f, " %d %.17g", q.broke, q.crust); for (int x : q.wt) fprintf(f, " %d", x); fprintf(f, " %d %d %.17g", q.heat, q.bakeH, q.bakeT); S(q.bakeP); S(q.bakeS); for (int x : q.hb) fprintf(f, " %d", x); for (const Lg& x : q.made) S(x); fprintf(f, "\n");
        }
    }
    bool readLine(const char* s, size_t& at) { // at: worlds read so far
        const char* p; auto B = [&]() { return bigRead(p); }; auto D = [&]() { const Big b = bigRead(p); return b.inf() ? 0.0 : num(b); }; auto I = [&](int a, int b) { const double v = D(); return v < a ? a : v > b ? b : (int)v; }; auto N = [&]() { const Big b = bigRead(p); return b.inf() || b < 0 ? Big(0) : fl(b); }; auto U = [&]() { const double v = D(); return v < 0 || v > 4294967295.0 ? 0u : (u32)v; }; const int MAXI = 2000000000;
        if (!strncmp(s, "sim ", 4)) {
            p = s + 4; int words = 0; for (const char* c = p; *c; c++) if (*c != ' ' && (c == p || c[-1] == ' ')) words++; if (words < 17) return false;
            planets = I(1, KINDS); bites = B(); bitTot = B(); bitEver = B(); autos = U() & ((1u << AUTOS) - 1); off = U(); organs = U() & ((1u << ORGANS) - 1); for (Big& x : rep) x = N(); const int heat = I(0, 2); time = D(); tOrbit = D(); ended = I(0, 1) != 0; totFires = I(0, MAXI); totEats = I(0, MAXI); tufts = D(); for (int& x : star) x = I(0, STARS); squashes = 0; if (*p == ' ') { dough = B(); squashes = I(0, MAXI); } else dough = ZERO;
            if (*p == ' ') { sun = I(0, planets - 1); dishes = I(0, MAXI); wishNo = I(0, MAXI); plain = I(0, MAXI); hold = I(0, 1) != 0; wishP = tmax(1, B()); wishH = tmax(1, B()); topP = tmax(1, B()); topH = tmax(1, B()); wishT = tmax(0.0, D()); } w.assign(planets, World()); for (World& q : w) q.heat = heat; return true;
        }
        if (strncmp(s, "world ", 6) || at >= w.size()) return false; World q; p = s + 6; q.heat = w[at].heat;
        q.kind = I(0, KINDS - 1); q.clay = B(); q.dug = B(); q.layer = I(0, LAYERS); q.pots = B(); q.shards = B(); q.best = B(); q.tree = U() & ((1u << TREES) - 1); q.fires = I(0, MAXI); q.eats = I(0, MAXI); q.organ = I(-1, ORGANS - 1); q.tFire = D(); q.tEat = D(); for (int i = 0; i < TIERS; i++) { q.n[i] = B(); q.b[i] = N(); } for (int i = 0; i < LAYERS; i++) { q.col[i] = B(); q.cl[i] = N(); } for (int& x : q.shelf) x = I(-1, GLAZES - 1); if (*p == ' ') { q.brick = N(); q.mine = I(0, 1) != 0; for (int& x : q.want) x = I(-1, GLAZES - 1); }
        if (*p == ' ') { q.broke = I(0, LAYERS); q.crust = D(); for (int& x : q.wt) x = I(0, 3); q.heat = I(0, 2); q.bakeH = I(0, 2); q.bakeT = D(); q.bakeP = B(); q.bakeS = B(); for (int& x : q.hb) x = I(0, MAXI); for (Lg& x : q.made) x = B(); }
        else { q.broke = q.layer; q.wt[0] = 2; for (int i = 0; i < LAYERS; i++) { q.col[i] = ZERO; q.cl[i] = 0; } }          // before crusts: the layers dug stay dug, their old upgrades were another currency
        q.broke = tmax(q.broke, q.layer); for (int* a : { q.shelf, q.want }) for (int i = 0; i < SPOTS; i++) for (int j = 0; j < i; j++) if (a[i] >= 0 && a[i] == a[j]) a[i] = -1;
        w[at++] = q; return true;
    }
};
