// sim.h - all the rules and numbers. No drawing in here, so the bot (bot.cpp) can play 60 hours in a minute.
// Dig -> gubbies -> clear layers -> fire the kiln -> let the giant eat -> hang a planet -> squash the sky.
#pragma once
#include "base.h"

static const int TIERS = 8, LAYERS = 6, SPOTS = 5, GLAZES = 6, TREES = 12, AUTOS = 8, REPS = 3, ORGANS = 6, KINDS = 6;
static const Lg T_BASE[TIERS] = { 1, 2, 4, 6, 9, 13, 18, 24 }, T_INC[TIERS] = { 3, 4, 5, 6, 8, 10, 12, 15 };
static const Lg L_NEED[LAYERS] = { 3.5, 6.5, 11, 17, 25, 36 };
static const char* T_NAME[TIERS] = { "Nibblet", "Twotop", "Hardhat", "Hornsby", "Peeper", "Potts", "Queenie", "Party Gub" };
static const char* L_NAME[LAYERS] = { "Grass", "Honey", "Coral", "Grape", "Mint", "Rose" };
static const char* C_WHAT[LAYERS] = { "Your scraper x4", "Nibblets and Twotops x2", "Hardhats and Hornsbys x2", "All clay x4", "The four biggest x2", "Pots from firing x1.4" };
static const char* Z_NAME[GLAZES] = { "Meadow", "Honey", "Coral", "Grape", "Sky", "Milk" };
static const char* Z_WHAT[GLAZES] = { "The four smallest x2", "Your scraper x10", "Pots from firing x1.5", "Layer clay x3", "The four biggest x2", "All clay x8" };
static const char* P_NAME[GLAZES] = { "Picnic", "Sunset", "Jam", "Dusk", "Cloud", "Clover" };          // glaze i next to glaze i + 1
static const char* P_WHAT[GLAZES] = { "All clay x6", "Your scraper x20", "Shards x2", "Layer clay x4", "All gubbies x1.4", "Pots x1.6" };
struct TreeDef { const char* name; const char* what; double cost; int need; };
static const TreeDef TREE[TREES] = {
    { "Coral glaze", "Unlocks a glaze: pots x1.5", 3, -1 }, { "Long handle", "Each tuft earns 10% of a second's clay, not 2%", 12, -1 }, { "Third spot", "One more pot on the shelf", 25, -1 },
    { "Grape glaze", "Unlocks a glaze: layer clay x3", 60, 0 }, { "Good buddies", "Every 10 bought gives x2.2", 200, 1 }, { "Fourth spot", "One more pot on the shelf", 500, 2 },
    { "Sky glaze", "Unlocks a glaze: big gubbies x2", 1500, 3 }, { "Warm kiln", "All clay x fires since the last meal", 5000, 4 }, { "Fifth spot", "One more pot on the shelf", 2e4, 5 },
    { "Milk glaze", "Unlocks a glaze: all clay x8", 8e4, 6 }, { "Crumbly clay", "Layers need 100 times less digging", 3e5, 7 }, { "Fine grit", "Layer clay x10", 2e6, 8 } };
struct AutoDef { const char* name; const char* what; double cost; };
static const AutoDef AUTO[AUTOS] = { { "Wind-up scraper", "Scrapes by itself", 1 }, { "Small talk", "The small four buy themselves", 2 }, { "Big talk", "The big four buy themselves", 3 }, { "Layer cake", "Layer upgrades buy themselves", 6 },
    { "Pilot light", "The kiln fires by itself", 15 }, { "Glue", "Shards spend themselves", 40 }, { "Deep sleep", "Works 24 hours while closed", 80 }, { "Dinner bell", "The giant eats by itself", 200 } };
static const char* R_NAME[REPS] = { "Bigger belly", "Clay oven", "Sharp teeth" }; static const char* R_WHAT[REPS] = { "All clay x10", "Pots x2", "Bites x1.5" }; static const double R_COST[REPS] = { 3, 10, 60 }, R_GROW[REPS] = { 8, 12, 40 };
static const char* O_NAME[ORGANS] = { "Mouth", "Throat", "Stomach", "Liver", "Heart", "Brain" };
static const char* O_RULE[ORGANS] = { "No scraping by hand after the first clay", "Only the four smallest gubbies come along", "The kiln stays cold", "Layers need far more digging", "Every 10 bought gives only x1.6", "No layer upgrades and no glazes" };
static const char* O_GIVE[ORGANS] = { "Scraper x100", "The four smallest x3", "Pots x3", "Layers need 1,000 times less", "Every 10 bought gives +0.15 more", "Glazes work half again as well" };
static const double O_OPEN[ORGANS] = { 5, 25, 100, 400, 1000, 2500 };       // bites eaten in total before each one opens
static const char* K_NAME[KINDS] = { "Home", "Pip", "Hoop", "Frost", "Ember", "Hollow" };
static const char* K_RULE[KINDS] = { "The plain one", "Shallow layers, but only six sizes of gubby", "Time runs three times as fast, clay / 1,000", "Layer clay x20, pots work less well", "Pots x20, every gubby half as strong", "All sizes from the start, deeper layers" };
static const char* K_GIVE[KINDS] = { "clay", "bites", "gubbies", "layer clay", "pots", "clay" };
static const double ORBIT[KINDS] = { 4e3, 8e9, 1e13, 2e16, 1.5e19, 1.5e22 };          // bites for planet 2, 3, 4, 5, 6 and the big squash

struct Rates { Lg tier[TIERS], clay, hand, share, col, pots, shards, bites, speed, need; int open; };
struct World {
    int kind = 0; Lg clay = ZERO, dug = ZERO, n[TIERS], col[LAYERS]; int b[TIERS], cl[LAYERS], layer = 0; Lg pots = ZERO, shards = ZERO, best = ZERO, cps = ZERO; int shelf[SPOTS]; u32 tree = 0; int fires = 0, eats = 0, organ = -1; double tFire = 0, tEat = 0, pkF = 0, pkE = 0;
    World() { clearRun(); clearFire(); }
    void clearRun() { clay = dug = ZERO; for (int i = 0; i < TIERS; i++) { n[i] = ZERO; b[i] = 0; } for (int i = 0; i < LAYERS; i++) { col[i] = ZERO; cl[i] = 0; } layer = 0; tFire = 0; pkF = 0; cps = ZERO; }
    void clearFire() { clearRun(); pots = shards = ZERO; tree = 0; fires = 0; for (int& s : shelf) s = -1; tEat = 0; pkE = 0; }
    bool has(int t) const { return tree >> t & 1; }
    int spots() const { return 2 + has(2) + has(5) + has(8); }
    bool glaze(int g) const { return g < 2 || has((g - 2) * 3); }
};
static int pairOf(int a, int b) { if (a < 0 || b < 0) return -1; if ((a + 1) % GLAZES == b) return a; if ((b + 1) % GLAZES == a) return b; return -1; }
static const double HEAT_P[3] = { 1.0, 0.7, 0.3 }, HEAT_S[3] = { 0.1, 0.7, 1.8 }; static const char* H_NAME[3] = { "Gentle", "Hot", "Roaring" };

struct Sim {
    std::vector<World> w; int planets = 1; Lg bites = ZERO, bitTot = ZERO, bitEver = ZERO; u32 autos = 0, off = 0, organs = 0; int rep[REPS] = {}; int heat = 0, fill = 0; double time = 0, tOrbit = 0; bool ended = false; int totFires = 0, totEats = 0; double tufts = 0;
    Sim() { w.resize(1); }
    bool automat(int a) const { return (autos & ~off) >> a & 1; }
    bool org(int o) const { return organs >> o & 1; }

    void rates(int wi, Rates& r) const {
        const World& q = w[wi]; const int k = q.kind; Lg all = 0, small = 0, big = 0; r.hand = 0; double share = 0.02; r.col = 0; r.pots = 0; r.shards = 0; r.bites = 0; r.speed = k == 2 ? 3 : 1; r.need = 0;
        double ten = q.organ == 4 ? 1.6 : (q.has(4) ? 2.2 : 2.0) + (org(4) ? 0.15 : 0); Lg clay = q.layer * lg(3); clay += lg(1 + un(q.pots)) < 299 ? ladd(0, q.pots) * (k == 3 ? 0.75 : 1) : q.pots;
        if (q.organ != 5) { r.hand += q.cl[0] * lg(4); clay += q.cl[3] * lg(4); r.pots += q.cl[5] * lg(1.4); }
        const Lg c12 = q.organ != 5 ? q.cl[1] * lg(2) : 0, c34 = q.organ != 5 ? q.cl[2] * lg(2) : 0, c58 = q.organ != 5 ? q.cl[4] * lg(2) : 0;
        if (q.organ != 5) { const double z = org(5) ? 1.5 : 1; for (int i = 0; i < q.spots(); i++) { switch (q.shelf[i]) { case 0: small += lg(2) * z; break; case 1: r.hand += z; break; case 2: r.pots += lg(1.5) * z; break; case 3: r.col += lg(3) * z; break; case 4: big += lg(2) * z; break; case 5: clay += lg(8) * z; break; }
            if (i) switch (pairOf(q.shelf[i - 1], q.shelf[i])) { case 0: clay += lg(6) * z; break; case 1: r.hand += lg(20) * z; break; case 2: r.shards += lg(2) * z; break; case 3: r.col += lg(4) * z; break; case 4: all += lg(1.4) * z; break; case 5: r.pots += lg(1.6) * z; break; } } }
        if (q.has(1)) share += 0.08; if (q.has(7)) clay += lg(1 + q.fires); if (q.has(10)) r.need -= 2; if (q.has(11)) r.col += 1; if (org(0)) r.hand += 2; if (org(1)) small += lg(3); if (org(2)) r.pots += lg(3); if (org(3)) r.need -= 3;
        const Lg B = ladd(0, bitTot); clay += B * 1.2; r.pots += B * 0.12; clay += rep[0]; r.pots += rep[1] * lg(2); r.bites += rep[2] * lg(1.5); const int g = planets - 1; clay += g * 3; r.pots += g * 0.7; r.bites += g * 1.2;
        if (k == 2) clay -= 3; if (k == 3) r.col += lg(20); if (k == 4) { r.pots += lg(20); all -= lg(2); }
        for (int d = -1; d <= 1; d += 2) { const int o = wi + d; if (o < 0 || o >= (int)w.size()) continue; const Lg s = tmax(0.0, w[o].best); switch (w[o].kind) { case 0: clay += s * 0.05; break; case 1: r.bites += s * 0.012; break; case 2: all += s * 0.006; break; case 3: r.col += s * 0.05; break; case 4: r.pots += s * 0.02; break; case 5: clay += s * 0.08; break; } }
        for (int i = 0; i < TIERS; i++) r.tier[i] = (q.b[i] / 10) * lg(ten) + all + (i < 4 ? small : big) + (i < 2 ? c12 : i < 4 ? c34 : c58);
        r.clay = clay; r.share = lg(share); r.open = k == 5 ? TIERS : tmin(TIERS, 2 + q.layer); if (k == 1) r.open = tmin(r.open, 6); if (q.organ == 1) r.open = tmin(r.open, 4);
    }
    Lg need(int wi, int l, const Rates& r) const { const World& q = w[wi]; Lg v = L_NEED[l]; if (q.kind == 1) v *= 0.8; if (q.kind == 5) v *= 1.12; if (q.organ == 3) v *= 1.12; return tmax(1.5, v + r.need * tmin(1.0, l / 3.0)); }   // the first layers are never free
    static Lg tierCost(int t, int b) { return T_BASE[t] + T_INC[t] * (b / 10); }
    static Lg colCost(int l) { return 1 + l * lg(2.6); }
    Lg repCost(int i) const { return lg(R_COST[i]) + rep[i] * lg(R_GROW[i]); }
    Lg tuft(const World& q, const Rates& r) const { return ladd(r.hand, q.cps + r.share + tmin(1.0, r.hand * 0.04)); }    // clay from one scraped tuft
    void earn(World& q, Lg a) { lput(q.clay, a); lput(q.dug, a); q.best = tmax(q.best, q.dug); }

    bool buyTier(int wi, int t, bool max, const Rates& r) {
        World& q = w[wi]; if (t >= r.open || (t && !q.b[t - 1])) return false; bool any = false;
        for (int g = 0; g < 500; g++) { const Lg c = tierCost(t, q.b[t]); if (!can(q.clay, c)) break; int k = 10 - q.b[t] % 10; const double f = un(tmin(q.clay - c, 3.0)) + 1e-9; if (f < k) k = (int)f; if (!max) k = 1; if (k < 1) break; q.clay = lsub(q.clay, c + lg(k)); q.b[t] += k; lput(q.n[t], lg(k)); any = true; if (!max) break; }
        return any;
    }
    bool buyCol(int wi, int l) { World& q = w[wi]; if (l >= q.layer || q.organ == 5) return false; const Lg c = colCost(q.cl[l]); if (!can(q.col[l], c)) return false; q.col[l] = lsub(q.col[l], c); q.cl[l]++; return true; }
    bool buyTree(int wi, int t) { World& q = w[wi]; if (q.has(t) || (TREE[t].need >= 0 && !q.has(TREE[t].need)) || !can(q.shards, lg(TREE[t].cost))) return false; q.shards = lsub(q.shards, lg(TREE[t].cost)); q.tree |= 1u << t; return true; }
    bool buyAuto(int a) { if (autos >> a & 1 || !can(bites, lg(AUTO[a].cost))) return false; bites = lsub(bites, lg(AUTO[a].cost)); autos |= 1u << a; return true; }
    bool buyRep(int i) { const Lg c = repCost(i); if (!can(bites, c)) return false; bites = lsub(bites, c); rep[i]++; return true; }

    // ---- the kiln
    static bool kilnOpen(const World& q) { return q.layer >= 2 || q.fires > 0; }
    Lg fireGain(int wi, const Rates& r) const { const World& q = w[wi]; if (q.organ == 2 || q.layer < 2 || q.dug < 6) return ZERO; return (q.dug - 6) * 0.17 + 0.35 + r.pots; }
    bool fire(int wi, int ht, int glaze, int spot, const Rates& r) {
        World& q = w[wi]; const Lg g = fireGain(wi, r); if (g < 0) return false; const Lg p = floorL(g + lg(HEAT_P[ht])), s = floorL(g + lg(HEAT_S[ht]) + r.shards); lput(q.pots, p); lput(q.shards, s); if (glaze >= 0 && spot >= 0 && spot < q.spots()) q.shelf[spot] = glaze; q.fires++; totFires++; q.clearRun(); return true;
    }
    static Lg floorL(Lg a) { return a > 12 ? a : a < -1e-9 ? ZERO : lg(floor(un(a) + 1e-6)); }
    // ---- the giant
    bool canEat(int wi) const { return w[wi].layer >= LAYERS; }
    Lg biteGain(int wi, const Rates& r) const { const World& q = w[wi]; if (!canEat(wi)) return ZERO; const Lg over = tmax(0.0, q.dug - need(wi, LAYERS - 1, r)); return tmin(over, 15.0) * 0.2 + tmax(0.0, over - 15) * 0.06 + r.bites + lg(2); }     // rounded down when it is eaten
    bool eat(int wi, const Rates& r) {
        World& q = w[wi]; if (!canEat(wi)) return false; const Lg g = floorL(biteGain(wi, r)); lput(bites, g); lput(bitTot, g); lput(bitEver, g); q.eats++; totEats++; if (q.organ >= 0) { organs |= 1u << q.organ; q.organ = -1; } q.clearFire(); return true;
    }
    bool organOpen(int o) const { return org(o) || bitEver >= lg(O_OPEN[o]) - 1e-9; }
    void startOrgan(int wi, int o) { World& q = w[wi]; if (q.organ >= 0) q.organ = -1; else if (organOpen(o) && !org(o)) q.organ = o; q.clearFire(); }
    void quitOrgan(int wi) { w[wi].organ = -1; w[wi].clearFire(); }
    // ---- the sky
    bool canOrbit() const { return !ended && planets <= KINDS && can(bitTot, lg(ORBIT[planets - 1])); }
    bool orbit() {
        if (!canOrbit()) return false; if (planets == KINDS) { ended = true; return true; } planets++; World n; n.kind = planets - 1; w.push_back(n); for (World& q : w) { q.organ = -1; q.clearFire(); q.best = ZERO; } bites = bitTot = ZERO; for (int& x : rep) x = 0; tOrbit = 0; return true;
    }
    void swapOrbit(int a) { if (a >= 0 && a + 1 < (int)w.size()) std::swap(w[a], w[a + 1]); }

    // ---- time. scrape: tufts cut by the wind-up scraper each second
    struct News { bool layer = false, fired = false, ate = false; };
    void bestShelf(World& q) const { static const int P[6][5] = { { 0, 1, -1, -1, -1 }, { 0, 1, 2, -1, -1 }, { 0, 1, 2, 3, -1 }, { 1, 2, 3, 4, 0 }, { 0, 5, 4, 3, 2 }, { 0, 5, 4, 3, 2 } }; int k = 0; while (k < 4 && q.glaze(k + 2)) k++; int o = 0; for (int i = 0; i < 5 && o < q.spots(); i++) if (P[k][i] >= 0) q.shelf[o++] = P[k][i]; while (o < q.spots()) { q.shelf[o] = o & 1; o++; } }
    void tick(int wi, double dt, News* news = 0) {
        World& q = w[wi]; Rates r; rates(wi, r); dt *= r.speed; q.tFire += dt / r.speed; q.tEat += dt / r.speed; const Lg d = lg(dt);
        for (int i = tmin(r.open, TIERS) - 1; i > 0; i--) if (q.n[i] > -1) lput(q.n[i - 1], q.n[i] + r.tier[i] - 1 + d); q.cps = q.n[0] > -1 ? q.n[0] + r.tier[0] + r.clay : ZERO; if (q.cps > -5) earn(q, q.cps + d);
        if (automat(0) && !(q.organ == 0)) earn(q, tuft(q, r) + lg(4) + d); if (q.organ == 0 && q.dug < 1.2) earn(q, lg(1) + d);
        for (int i = 0; i < q.layer; i++) lput(q.col[i], r.col + d);
        while (q.layer < LAYERS && q.dug >= need(wi, q.layer, r)) { q.layer++; if (news) news->layer = true; rates(wi, r); }
        if (automat(2)) for (int i = 7; i > 3; i--) buyTier(wi, i, true, r); if (automat(1)) for (int i = 3; i >= 0; i--) buyTier(wi, i, true, r);
        if (automat(3)) for (int i = 0; i < q.layer; i++) for (int g = 0; g < 20 && buyCol(wi, i); g++) {}
        if (automat(5)) for (int i = 0; i < TREES; i++) buyTree(wi, i);
        if (automat(4)) { const Lg g = fireGain(wi, r); if (g >= 0 && q.tFire > 3) { const double rt = g - lg(q.tFire + 5); const bool peak = rt < q.pkF - 0.01; if (rt > q.pkF || q.pkF == 0) q.pkF = rt; const bool all = q.tree == (1u << TREES) - 1; if (g > q.pots + (q.pots < 1 ? -0.3 : 0.0) || (peak && g > q.pots - 0.7)) { fire(wi, all ? 0 : 1, -1, -1, r); if (automat(5)) bestShelf(q); if (news) news->fired = true; return; } } }
        if (automat(7) && canEat(wi)) { rates(wi, r); if (wantEat(wi, r)) { eat(wi, r); if (news) news->ate = true; } }
    }
    bool wantEat(int wi, const Rates& r) { World& q = w[wi]; const Lg g = biteGain(wi, r); if (g < 0) return false; const double rt = g - lg(q.tEat + 5) + 20; if (rt > q.pkE) { q.pkE = rt; return false; } return rt < q.pkE - 0.02; }
    void step(double dt, int view = -1, News* news = 0) { time += dt; tOrbit += dt; for (int i = 0; i < (int)w.size(); i++) tick(i, dt, i == view ? news : 0); }

    // ---- saving
    void write(FILE* f) const {
        fprintf(f, "sim %d %.17g %.17g %.17g %u %u %u %d %d %d %d %.17g %.17g %d %d %d %.17g\n", planets, bites, bitTot, bitEver, autos, off, organs, rep[0], rep[1], rep[2], heat, time, tOrbit, (int)ended, totFires, totEats, tufts);
        for (const World& q : w) { fprintf(f, "world %d %.17g %.17g %d %.17g %.17g %.17g %u %d %d %d %.17g %.17g", q.kind, q.clay, q.dug, q.layer, q.pots, q.shards, q.best, q.tree, q.fires, q.eats, q.organ, q.tFire, q.tEat); for (int i = 0; i < TIERS; i++) fprintf(f, " %.17g %d", q.n[i], q.b[i]); for (int i = 0; i < LAYERS; i++) fprintf(f, " %.17g %d", q.col[i], q.cl[i]); for (int s : q.shelf) fprintf(f, " %d", s); fprintf(f, "\n"); }
    }
    bool readLine(const char* s, size_t& at) { // at: worlds read so far
        int e; if (sscanf(s, "sim %d %lf %lf %lf %u %u %u %d %d %d %d %lf %lf %d %d %d %lf", &planets, &bites, &bitTot, &bitEver, &autos, &off, &organs, &rep[0], &rep[1], &rep[2], &heat, &time, &tOrbit, &e, &totFires, &totEats, &tufts) == 17) { ended = e != 0; planets = tmax(1, tmin(KINDS, planets)); heat = tmax(0, tmin(2, heat)); for (int& x : rep) x = tmax(0, x); w.assign(planets, World()); return true; }
        if (strncmp(s, "world ", 6) || at >= w.size()) return false; World q; const char* p = s + 6; auto D = [&]() { char* n; double v = strtod(p, &n); p = n; return v == v ? v : ZERO; };
        q.kind = tmax(0, tmin(KINDS - 1, (int)D())); q.clay = D(); q.dug = D(); q.layer = tmax(0, tmin(LAYERS, (int)D())); q.pots = D(); q.shards = D(); q.best = D(); q.tree = (u32)D(); q.fires = (int)D(); q.eats = (int)D(); q.organ = tmax(-1, tmin(ORGANS - 1, (int)D())); q.tFire = D(); q.tEat = D(); for (int i = 0; i < TIERS; i++) { q.n[i] = D(); q.b[i] = tmax(0, (int)D()); } for (int i = 0; i < LAYERS; i++) { q.col[i] = D(); q.cl[i] = tmax(0, (int)D()); } for (int& x : q.shelf) x = tmax(-1, tmin(GLAZES - 1, (int)D())); w[at++] = q; return true;
    }
};
