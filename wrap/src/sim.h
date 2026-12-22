// sim.h - the museum itself: floor plan, visitors, staff, money, dealers, auctions, expeditions, thieves, goals. No drawing here.
#pragma once
#include "items.h"

enum { GX = 32, GZ = 24, RM = 8, RX = 4, RZ = 3, RN = 12, START_ROOM = 9 };   // rooms are 8 x 8 tiles, 4 across and 3 deep; the street is at +z
static const float DAYLEN = 80, OPENH = 9, CLOSEH = 17;
struct Thing { int uid, type, kind, x, z, rot, stand; float cond; bool fake, known; int busy, loan; i64 paid; int views; float app; bool inSet, themed, dup; };
struct Offer { int kind; float cond; i64 price; int dealer; bool fake, sold, stamped; int badFact, badKind; float ttl; };
struct Letter { int type, uid, kind, days; i64 amount; };   // 0 wants to buy, 1 wants to borrow, 2 gift, 3 critic, 4 school trip
struct Trip { int cat, lvl, left; };
struct Litter { float x, z; int k; };
struct P2f { float x, z; };
enum { VS_IN, VS_WALK, VS_LOOK, VS_USE, VS_OUT, VS_GONE };
enum { VT_ADULT, VT_KID, VT_CRITIC, VT_THIEF };
struct Vis { int id, vt, st, fav; float x, z, yaw, t, speed, phase; std::vector<P2f> path; size_t pi; int tgt; std::vector<int> seen; float energy, thirst, tired, wc; int unmet; float litter, crowd, fun, nice; int poor, favSeen, sets, themes, fakes; bool guided, paid, box, shopped, marked, carrying; int carry; float ofx, ofz; u32 look; const char* say; float sayT; int sayK; };
struct Agent { int ty; float x, z, yaw, t, phase; std::vector<P2f> path; size_t pi; int tgt; };
struct Ev { int snd; std::string text; int tone; float x, z; bool world; };   // tone 0 plain, 1 good, 2 bad, 3 gold
struct Auc { int kind; float cond; i64 cur, inc; int lead; float t, think[3]; i64 lim[3]; int state; };   // state 0 none, 1 bidding, 2 over
static const char* RIVALS[3] = { "Madame Vexley", "Dr. Okonkwo", "The Baron" };
static const char* DEALERS[3] = { "Hollis & Daughter", "The Salvage Yard", "A Man With a Van" };
enum { G_SNDNONE = -1 };
enum Snd { S_CLICK, S_BACK, S_CASH, S_COIN, S_PLACE, S_PICK, S_ERR, S_SWEEP, S_RANK, S_GOAL, S_ALARM, S_CATCH, S_GAVEL, S_BID, S_OPEN, S_CLOSE, S_STAMP, S_PAPER, S_BUILD, S_SETDONE, S_CAMERA, S_COUNT };

struct Ledger { i64 tickets, gifts, shop, sales, rewards, wages, upkeep, bought, other; int visitors, turned, stars[6]; };
struct Core { // the part of the state that is saved as is
    u32 magic; i64 cash, loan; int day; float clock; int price; float rep; bool room[RN]; int fin[RN], paint[RN], staff[S_N]; float adMul; int adDays; u32 goals; int rank; bool owned[64]; bool setDone[16]; int visitorsAll, broke, uidNext, best; bool school, critic, won, tutDone; int vanDay, lost, caught, fakesMade; u32 rng; int maxDay; i64 earned;
};
struct GoalDef { const char* text; i64 reward; };
static const GoalDef GOALS[] = {
    {"Put your first exhibit on display",40},{"Open the doors and sell 5 tickets in one day",50},{"Have 3 exhibits on display",60},{"Put up a bench, a bin or a palm",40},{"Reach the rank of Curiosity Room",150},{"Buy a second room",120},{"Fill a room with 3 or more exhibits of one kind only",200},{"Hire somebody",100},
    {"Sell 40 tickets in one day",300},{"Reach the rank of Village Museum",600},{"Complete a named collection in one room",800},{"Have a rare exhibit on display",1000},{"Win something at auction",900},{"Bring something back from an expedition",700},{"Reach the rank of Town Museum",3000},{"Have something from all six fields on display",2500},
    {"Sell 120 tickets in one day",4000},{"Catch a thief",1500},{"Reach the rank of City Museum",12000},{"Complete 4 named collections",15000},{"Display something exceptional",15000},{"Reach the rank of National Museum",50000},{"Display something legendary",60000},{"Complete 8 named collections",90000},{"Become a Wonder of the World",0},
};
static const int GOAL_N = sizeof GOALS / sizeof GOALS[0];

struct Sim {
    Core s; std::vector<Thing> th; std::vector<Offer> of; std::vector<Letter> mail; std::vector<Trip> trips; std::vector<Litter> lit; std::vector<Vis> vs; std::vector<Agent> ag; std::vector<Ev> ev; Ledger led = {}, last = {}; Auc auc = {}; int aucKind = -1; float aucCond = 1;
    int occ[GX * GZ]; float T = 0; int shown = 0; int cats[C_N]; int cnt[RN][C_N], cntAll[RN]; float nice[RN]; bool setRoom[16]; bool open = false, closing = false, over = false; float spawnAcc = 0, want = 0; int thiefT = 0; float thiefAt = -1, vanAt = -1; bool dirty = true; int vid = 1; Rng r;
    std::vector<std::string> talk; int why[10] = {}; int visT = 0;

    void say(int snd, const std::string& t = "", int tone = 0) { Ev e = { snd, t, tone, 0, 0, false }; ev.push_back(e); }
    void sayAt(int snd, const std::string& t, int tone, float x, float z) { Ev e = { snd, t, tone, x, z, true }; ev.push_back(e); }
    static int roomAt(int x, int z) { return x < 0 || z < 0 || x >= GX || z >= GZ ? -1 : z / RM * RX + x / RM; }
    static int sizeOf(int type, int kind) { return type ? AMEN[kind].size : ITEMS[kind].size; }
    Thing* find(int uid) { for (Thing& t : th) if (t.uid == uid) return &t; return 0; }

    void newGame(u32 seed) {
        memset(&s, 0, sizeof s); s.magic = 0x4f495243; s.cash = 220; s.day = 1; s.clock = OPENH; s.price = 3; s.rep = 25; s.room[START_ROOM] = true; s.adMul = 1; s.uidNext = 1; s.rng = seed | 1; r.s = seed | 1; s.vanDay = 1; for (int i = 0; i < RN; i++) s.paint[i] = i % 6;
        th.clear(); of.clear(); mail.clear(); trips.clear(); lit.clear(); vs.clear(); ag.clear(); ev.clear(); talk.clear(); led = Ledger(); last = led; auc = Auc(); aucKind = -1; open = closing = over = false; give(I_GRANITE, 0.7f, 0); market(); recalc();
    }
    int give(int kind, float cond, i64 paid, bool fake = false) { Thing t; memset(&t, 0, sizeof t); t.uid = s.uidNext++; t.kind = kind; t.x = t.z = -1; t.cond = cond; t.paid = paid; t.fake = fake; th.push_back(t); s.owned[kind] = true; return t.uid; }

    // ---------------------------------------------------------------- the floor
    bool wallOk(int x0, int z0, int x1, int z1) const { int a = roomAt(x0, z0), b = roomAt(x1, z1); if (a < 0 || b < 0 || !s.room[a] || !s.room[b]) return false; if (a == b) return true; int o = x0 != x1 ? z0 % RM : x0 % RM; return o == 3 || o == 4; }
    static bool doorTile(int x, int z) { int a = x % RM, b = z % RM; bool ex = a == 0 || a == RM - 1, ez = b == 0 || b == RM - 1; return (ex && (b == 3 || b == 4)) || (ez && (a == 3 || a == 4)); }
    void rebuildOcc() { for (int& o : occ) o = 0; occ[23 * GX + 9] = -1; for (const Thing& t : th) if (t.x >= 0) { int n = sizeOf(t.type, t.kind); for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) occ[(t.z + j) * GX + t.x + i] = t.uid; } }
    void flood(int sx, int sz, std::vector<int>& d, const int* oc) const { d.assign(GX * GZ, -1); if (oc[sz * GX + sx]) return; std::vector<int> q; q.reserve(GX * GZ); q.push_back(sz * GX + sx); d[q[0]] = 0; for (size_t h = 0; h < q.size(); h++) { int c = q[h], x = c % GX, z = c / GX; static const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} }; for (auto& k : D) { int a = x + k[0], b = z + k[1]; if (a < 0 || b < 0 || a >= GX || b >= GZ) continue; int n = b * GX + a; if (d[n] >= 0 || oc[n] || !wallOk(x, z, a, b)) continue; d[n] = d[c] + 1; q.push_back(n); } } }
    const char* canPlace(int type, int kind, int x, int z, int ignore = 0) {
        int n = sizeOf(type, kind); if (x < 0 || z < 0 || x + n > GX || z + n > GZ) return "Outside the museum"; int rm = roomAt(x, z); if (!s.room[rm]) return "You don't own that room"; if (roomAt(x + n - 1, z + n - 1) != rm) return "A wall is in the way"; int oc[GX * GZ]; memcpy(oc, occ, sizeof oc); if (ignore) for (int& o : oc) if (o == ignore) o = 0;
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { if (oc[(z + j) * GX + x + i]) return "Something is in the way"; if (doorTile(x + i, z + j)) return "Keep doorways clear"; oc[(z + j) * GX + x + i] = 1 << 30; }
        std::vector<int> d; flood(11, 23, d, oc); auto reach = [&](int tx, int tz, int m) { for (int i = 0; i < m; i++) { const int P[4][2] = { {tx + i, tz - 1},{tx + i, tz + m},{tx - 1, tz + i},{tx + m, tz + i} }; for (auto& p : P) if (p[0] >= 0 && p[1] >= 0 && p[0] < GX && p[1] < GZ && d[p[1] * GX + p[0]] >= 0 && roomAt(p[0], p[1]) == roomAt(tx, tz)) return true; } return false; };
        if (!reach(x, z, n)) return "Nobody could reach it"; for (const Thing& t : th) if (t.x >= 0 && t.uid != ignore && !reach(t.x, t.z, sizeOf(t.type, t.kind))) return "That would block another exhibit"; for (int k = 0; k < RN; k++) if (s.room[k]) { int bx = k % RX * RM, bz = k / RX * RM; const int P[4][2] = { {bx, bz + 3},{bx + 7, bz + 3},{bx + 3, bz},{bx + 3, bz + 7} }; for (auto& p : P) if (d[p[1] * GX + p[0]] < 0 && linked(k)) return "That would block a doorway"; } return 0;
    }
    bool linked(int k) const { std::vector<int> q = { START_ROOM }; bool sn[RN] = {}; sn[START_ROOM] = true; for (size_t h = 0; h < q.size(); h++) { int c = q[h]; if (c == k) return true; int x = c % RX, z = c / RX; const int N4[4][2] = { {x + 1, z},{x - 1, z},{x, z + 1},{x, z - 1} }; for (auto& p : N4) { if (p[0] < 0 || p[1] < 0 || p[0] >= RX || p[1] >= RZ) continue; int m = p[1] * RX + p[0]; if (s.room[m] && !sn[m]) { sn[m] = true; q.push_back(m); } } } return false; }
    void changed() { recalc(); for (Vis& v : vs) reroute(v); for (Agent& a : ag) { a.path.clear(); a.pi = 0; a.t = 0.3f; freeSpot(a.x, a.z); } dirty = true; }
    void freeSpot(float& x, float& z) { int a = ifloor(x), b = ifloor(z); if (b >= GZ || b < 0 || a < 0 || a >= GX) return; int rm = roomAt(a, b); if (s.room[rm] && !occ[b * GX + a]) return; for (int q = 1; q < 12; q++) for (int j = -q; j <= q; j++) for (int i = -q; i <= q; i++) { int c = a + i, d = b + j; if (c < 0 || d < 0 || c >= GX || d >= GZ || occ[d * GX + c] || !s.room[roomAt(c, d)]) continue; x = c + 0.5f; z = d + 0.5f; return; } }
    bool placeThing(int uid, int x, int z, int rot) { Thing* t = find(uid); if (!t || t->busy || t->loan || canPlace(t->type, t->kind, x, z, uid)) return false; t->x = x; t->z = z; t->rot = rot & 3; changed(); say(S_PLACE); goals(); return true; }
    void store(int uid) { Thing* t = find(uid); if (!t || t->x < 0) return; if (t->type) { s.cash += AMEN[t->kind].price / 2; drop(uid); } else { t->x = t->z = -1; } changed(); say(S_PICK); }
    void drop(int uid) { for (size_t i = 0; i < th.size(); i++) if (th[i].uid == uid) { th.erase(th.begin() + i); break; } }
    // finds a sensible spot: near its own kind or its collection, against a wall, with room to walk
    bool findSpot(int type, int kind, int& bx, int& bz, int& brot, int ignore = 0) {
        int n = sizeOf(type, kind); struct C { float sc; int x, z; }; std::vector<C> cs; int cat = type ? -1 : ITEMS[kind].cat;
        for (int rm = 0; rm < RN; rm++) if (s.room[rm] && linked(rm)) { float rs = 0; if (!type) { int o = cntAll[rm] - cnt[rm][cat]; rs += cnt[rm][cat] * 0.6f - o * 0.5f; for (int q = 0; q < SET_N; q++) { bool mine = false; for (int i = 0; i < SETS[q].n; i++) mine |= SETS[q].it[i] == kind; if (mine) for (const Thing& t : th) if (!t.type && t.x >= 0 && t.uid != ignore && roomAt(t.x, t.z) == rm) for (int i = 0; i < SETS[q].n; i++) if (SETS[q].it[i] == t.kind) rs += 0.7f; } } else for (const Thing& t : th) if (t.type == 1 && t.kind == kind && t.x >= 0 && roomAt(t.x, t.z) == rm) rs -= 2;
            if (!type) rs -= tmax(0, cntAll[rm] - 8) * 0.55f; for (int z = 0; z + n <= RM; z++) for (int x = 0; x + n <= RM; x++) { int X = rm % RX * RM + x, Z = rm / RX * RM + z; bool bad = false; for (int j = 0; j < n && !bad; j++) for (int i = 0; i < n; i++) if (occ[(Z + j) * GX + X + i] || doorTile(X + i, Z + j)) { bad = true; break; } if (bad) continue; float q = rs; bool wx = x == 0 || x + n == RM, wz = z == 0 || z + n == RM; if (wx || wz) q += type ? 1.1f : 0.8f; if (wx && wz) q -= 0.2f; if (n > 1 && !wx && !wz && !type) q += 0.5f; int near_ = 0; for (int j = -1; j <= n; j++) for (int i = -1; i <= n; i++) { int a = X + i, b = Z + j; if (a < 0 || b < 0 || a >= GX || b >= GZ) continue; if (occ[b * GX + a] && roomAt(a, b) == rm) near_++; if (doorTile(a, b)) q -= 0.12f; } q -= near_ * 0.45f; q += hashf(X, Z, kind, 5) * 0.2f; C c = { q, X, Z }; cs.push_back(c); } }
        std::sort(cs.begin(), cs.end(), [](const C& a, const C& b) { return a.sc > b.sc; }); for (C& c : cs) if (!canPlace(type, kind, c.x, c.z, ignore)) { bx = c.x; bz = c.z; int x = c.x % RM, z = c.z % RM; brot = z == 0 ? 0 : x == 0 ? 1 : x + n == RM ? 3 : z + n == RM ? 2 : 0; return true; } return false;
    }
    bool autoPlace(int uid) { Thing* t = find(uid); int x, z, q; if (!t || !findSpot(t->type, t->kind, x, z, q, uid)) return false; return placeThing(uid, x, z, q); }

    // ---------------------------------------------------------------- how good is it all
    static float standMul(int l) { static const float M[4] = { 1, 1.12f, 1.28f, 1.5f }; return M[l]; }
    static i64 standCost(int kind, int to) { static const int C[4] = { 0, 40, 380, 3200 }; static const float F[4] = { 0, 1, 2.4f, 4.5f }; return (i64)(C[to] * F[ITEMS[kind].size]); }
    static float baseApp(int kind) { static const float A[6] = { 0, 4, 10.5f, 26, 62, 150 }; const ItemDef& d = ITEMS[kind]; static const float P[6] = { 1, 90, 850, 6500, 55000, 280000 }; return A[d.tier] * clampf(powf(d.price / P[d.tier], 0.22f), 0.8f, 1.25f); }
    void recalc() {
        rebuildOcc(); memset(cnt, 0, sizeof cnt); memset(cntAll, 0, sizeof cntAll); memset(cats, 0, sizeof cats); for (float& n : nice) n = 0; shown = 0; T = 0; std::vector<Thing*> ex; for (Thing& t : th) { t.app = 0; t.inSet = t.themed = t.dup = false; if (t.x < 0) continue; int rm = roomAt(t.x, t.z); if (t.type) { static const float N[A_N] = { 0.05f, 0.22f, 0, 0, 0.2f, 0, 0, 0, 0, 0.05f, 0.1f, 0.6f }; nice[rm] += N[t.kind]; continue; } ex.push_back(&t); cnt[rm][ITEMS[t.kind].cat]++; cntAll[rm]++; cats[ITEMS[t.kind].cat]++; shown++; }
        for (int i = 0; i < RN; i++) nice[i] = clampf(nice[i] + s.fin[i] * 0.12f, 0, 1); int setMask[64] = {}; for (int q = 0; q < SET_N; q++) { setRoom[q] = false; for (int rm = 0; rm < RN && !setRoom[q]; rm++) { int k = 0; for (int i = 0; i < SETS[q].n; i++) for (Thing* t : ex) if (t->kind == SETS[q].it[i] && roomAt(t->x, t->z) == rm && !(t->fake && t->known)) { k++; break; } if (k == SETS[q].n) { setRoom[q] = true; for (int i = 0; i < SETS[q].n; i++) setMask[SETS[q].it[i]] |= 1 << rm; } } if (setRoom[q] && !s.setDone[q]) { s.setDone[q] = true; i64 w = 0; for (int i = 0; i < SETS[q].n; i++) w += ITEMS[SETS[q].it[i]].price; w = w / 12 / 10 * 10; s.cash += w; led.rewards += w; say(S_SETDONE, fmt("Collection complete: %s. A patron sends %s.", SETS[q].name, money(w).c_str()), 3); } }
        std::sort(ex.begin(), ex.end(), [](Thing* a, Thing* b) { return a->cond > b->cond; }); bool have[64] = {};
        for (Thing* t : ex) { int rm = roomAt(t->x, t->z), c = ITEMS[t->kind].cat; float a = baseApp(t->kind) * (0.4f + 0.6f * t->cond) * standMul(t->stand) * FINMUL[s.fin[rm]]; if (have[t->kind]) { t->dup = true; a *= 0.25f; } have[t->kind] = true; if (cntAll[rm] >= 3 && cnt[rm][c] == cntAll[rm]) { t->themed = true; a *= 1.25f; } if (setMask[t->kind] >> rm & 1) { t->inSet = true; a *= 1.3f; } if (t->fake && t->known) a *= 0.1f; int n = ITEMS[t->kind].size; for (const Thing& p : th) if (p.type == 1 && p.kind == A_INFO && p.x >= 0 && p.x >= t->x - 2 && p.x <= t->x + n + 1 && p.z >= t->z - 2 && p.z <= t->z + n + 1 && roomAt(p.x, p.z) == rm) { a *= 1.1f; break; } t->app = a; T += a; }
        for (;;) { if (s.rank + 1 >= RANK_N) break; const RankDef& k = RANKS[s.rank + 1]; if (T < k.appeal || shown < k.count || s.rep < k.rep) break; s.rank++; say(S_RANK, fmt("Your museum is now a %s!", k.name), 3); if (s.rank == RANK_N - 1) s.won = true; market(); }
    }
    float fair() const { return 2.5f + 0.42f * powf(tmax(0.0f, T), 0.72f); }
    float demand() const { return T <= 0 ? 0 : (8 + 2.2f * powf(T, 0.61f)) * (0.45f + 1.1f * s.rep / 100) * s.adMul; }
    float wage(int k) const { return STAFF[k].wage * (1 + s.rank * 0.35f); }
    i64 roomCost() const { int n = 0; for (bool b : s.room) n += b; return n >= RN ? 0 : ROOMCOST[n]; }
    i64 upkeep() const { float u = 0; for (int i = 0; i < RN; i++) if (s.room[i]) u += 10 * (1 + s.fin[i] * 1.2f); for (const Thing& t : th) if (t.type && t.x >= 0) u += AMEN[t.kind].upkeep * (1 + s.rank * 0.15f); return (i64)u; }
    i64 wages() const { float w = 0; for (int k = 0; k < S_N; k++) w += s.staff[k] * wage(k); return (i64)w; }
    i64 interest() const { return (i64)ceilf(s.loan * 0.03f); }
    i64 loanCap() const { static const int L[7] = { 300, 900, 3500, 14000, 45000, 140000, 300000 }; return L[s.rank]; }
    static i64 worth(const Thing& t) { return t.type ? AMEN[t.kind].price / 2 : (i64)(ITEMS[t.kind].price * (0.35f + 0.65f * t.cond) * (t.fake ? 0.06f : 0.55f)); }
    static i64 fixCost(const Thing& t) { return tmax((i64)5, (i64)(ITEMS[t.kind].price * 0.42f * (1 - t.cond))); }

    // ---------------------------------------------------------------- sellers
    int pickKind(int lo, int hi, int cat = -1) { float w[64], sum = 0; for (int i = 0; i < IT_N; i++) { const ItemDef& d = ITEMS[i]; w[i] = 0; if (d.tier < lo || d.tier > hi || (cat >= 0 && d.cat != cat) || i == I_GRANITE) continue; w[i] = (d.tier == hi && hi > 1 ? 1.25f : 1.0f) * (d.tier == 5 ? 0.8f : 1); bool own = false; for (const Thing& t : th) if (!t.type && t.kind == i && !t.known) own = true; if (own) w[i] *= 0.08f; for (const Offer& o : of) if (o.kind == i) w[i] *= 0.1f; sum += w[i]; } if (sum <= 0) return pickKind(1, 5); float x = r.f() * sum; for (int i = 0; i < IT_N; i++) { x -= w[i]; if (x <= 0 && w[i] > 0) return i; } return I_PYRITE; }
    int tierCap() const { static const int C[7] = { 1, 2, 2, 3, 4, 5, 5 }; return C[s.rank]; }
    static float condPrice(float c) { return 0.35f + 0.65f * c; }
    Offer mk(int dealer, int lo, int hi) {
        Offer o; memset(&o, 0, sizeof o); o.dealer = dealer; o.kind = pickKind(lo, hi); o.badFact = -1; float m = 1; if (dealer == 0) { o.cond = r.f(0.8f, 1); m = r.f(1.05f, 1.2f); } else if (dealer == 1) { o.cond = r.f(0.2f, 0.5f); m = r.f(0.72f, 0.92f); } else { o.cond = r.f(0.6f, 1); m = r.f(0.42f, 0.62f); o.fake = r.f() < 0.5f; o.ttl = 34; }
        o.price = (i64)(ITEMS[o.kind].price * condPrice(o.cond) * m); o.price = o.price > 5000 ? o.price / 100 * 100 : o.price > 300 ? o.price / 10 * 10 : tmax((i64)8, o.price);
        if (o.fake) { const ItemDef& d = ITEMS[o.kind]; for (int tries = 0; tries < 200; tries++) { int k = r.i(IT_N), f = r.i(4); if (k == o.kind || (ITEMS[k].cat != d.cat && f != 0)) continue; if (!strcmp(ITEMS[k].fact[f], d.fact[f])) continue; o.badFact = f; o.badKind = k; break; } if (o.badFact < 0) o.fake = false; o.stamped = s.staff[S_REG] > 0; } return o;
    }
    void market() { of.clear(); int c = tierCap(); for (int i = 0; i < 4; i++) of.push_back(mk(0, i == 0 ? c : i == 1 ? tmax(1, c - 1) : 1, i >= 2 ? tmax(1, c - 1) : c)); for (int i = 0; i < 2; i++) of.push_back(mk(1, tmax(1, c - 1), c)); }
    bool buyOffer(int i) { if (i < 0 || i >= (int)of.size()) return false; Offer& o = of[i]; if (o.sold || s.cash < o.price) { say(S_ERR); return false; } s.cash -= o.price; led.bought += o.price; o.sold = true; int u = give(o.kind, o.cond, o.price, o.fake); if (o.fake && o.stamped) find(u)->known = true; say(S_CASH); goals(); return true; }
    void sell(int uid) { Thing* t = find(uid); if (!t || t->loan || t->busy) return; i64 w = worth(*t); s.cash += w; led.sales += w; bool on = t->x >= 0; drop(uid); if (on) changed(); say(S_CASH); }
    bool fix(int uid) { Thing* t = find(uid); if (!t || t->type || t->busy || t->loan || t->cond > 0.98f) return false; i64 c = fixCost(*t); if (s.cash < c) { say(S_ERR); return false; } s.cash -= c; led.other += c; t->busy = 1; bool on = t->x >= 0; t->x = t->z = -1; if (on) changed(); say(S_BUILD); return true; }
    bool upStand(int uid) { Thing* t = find(uid); if (!t || t->type || t->stand >= 3) return false; i64 c = standCost(t->kind, t->stand + 1); if (s.cash < c) { say(S_ERR); return false; } s.cash -= c; led.other += c; t->stand++; recalc(); dirty = true; say(S_BUILD); return true; }
    bool buyAmen(int k, int x, int z, int rot) { if (s.rank < AMEN[k].rank || s.cash < AMEN[k].price || canPlace(1, k, x, z)) { say(S_ERR); return false; } s.cash -= AMEN[k].price; led.other += AMEN[k].price; Thing t; memset(&t, 0, sizeof t); t.uid = s.uidNext++; t.type = 1; t.kind = k; t.x = x; t.z = z; t.rot = rot & 3; t.cond = 1; th.push_back(t); changed(); say(S_PLACE); goals(); return true; }
    bool canRoom(int k) const { if (s.room[k]) return false; int x = k % RX, z = k / RX; const int N4[4][2] = { {x + 1, z},{x - 1, z},{x, z + 1},{x, z - 1} }; for (auto& p : N4) if (p[0] >= 0 && p[1] >= 0 && p[0] < RX && p[1] < RZ && s.room[p[1] * RX + p[0]]) return true; return false; }
    bool buyRoom(int k) { i64 c = roomCost(); if (!canRoom(k) || s.cash < c) { say(S_ERR); return false; } s.cash -= c; led.other += c; s.room[k] = true; changed(); say(S_BUILD, "The builders are done. The new room is yours.", 1); goals(); return true; }
    bool buyFinish(int k) { if (!s.room[k] || s.fin[k] >= 3 || s.cash < FINCOST[s.fin[k] + 1]) { say(S_ERR); return false; } s.fin[k]++; s.cash -= FINCOST[s.fin[k]]; led.other += FINCOST[s.fin[k]]; recalc(); dirty = true; say(S_BUILD); return true; }
    bool hire(int k) { if (s.rank < STAFF[k].rank || s.staff[k] >= STAFF[k].max) { say(S_ERR); return false; } s.staff[k]++; Agent a = {}; a.ty = k; a.x = 11.5f; a.z = 22.5f; ag.push_back(a); if (k == S_REG) for (Offer& o : of) if (o.fake) o.stamped = true; say(S_STAMP); goals(); return true; }
    void letGo(int k) { if (!s.staff[k]) return; s.staff[k]--; for (size_t i = 0; i < ag.size(); i++) if (ag[i].ty == k) { ag.erase(ag.begin() + i); break; } say(S_BACK); }
    bool advertise(int i) { if (s.rank < ADS[i].rank || s.cash < ADS[i].price || s.adDays > 0) { say(S_ERR); return false; } s.cash -= ADS[i].price; led.other += ADS[i].price; s.adMul = ADS[i].mul; s.adDays = ADS[i].days; say(S_CASH, fmt("%s: more visitors for %d days.", ADS[i].name, ADS[i].days), 1); return true; }
    int tripMax() const { return s.rank >= 4 ? 2 : 1; }
    bool sendTrip(int cat, int l) { if ((int)trips.size() >= tripMax() || s.rank < TRIPS[l].rank || s.cash < TRIPS[l].price) { say(S_ERR); return false; } s.cash -= TRIPS[l].price; led.other += TRIPS[l].price; Trip t = { cat, l, TRIPS[l].days }; trips.push_back(t); say(S_OPEN, fmt("%s sets off for %s. Back in %d days.", TRIPS[l].name, PLACES[cat], TRIPS[l].days), 1); return true; }
    void borrow(i64 a) { a = tmin(a, loanCap() - s.loan); if (a <= 0) { say(S_ERR); return; } s.loan += a; s.cash += a; say(S_CASH); }
    void repay(i64 a) { a = tmin(a, tmin(s.loan, s.cash)); if (a <= 0) { say(S_ERR); return; } s.loan -= a; s.cash -= a; say(S_CASH); }

    // ---------------------------------------------------------------- goals
    bool goalMet(int g) {
        auto disp = [&](int tier) { for (const Thing& t : th) if (!t.type && t.x >= 0 && !(t.fake && t.known) && ITEMS[t.kind].tier >= tier) return true; return false; }; int sd = 0; for (int i = 0; i < SET_N; i++) sd += s.setDone[i];
        switch (g) { case 0: return shown > 0; case 1: return led.visitors >= 5; case 2: return shown >= 3; case 3: for (const Thing& t : th) if (t.type && t.kind <= A_BIN) return true; return false; case 4: return s.rank >= 1; case 5: { int n = 0; for (bool b : s.room) n += b; return n >= 2; } case 6: for (const Thing& t : th) if (t.themed) return true; return false; case 7: for (int k : s.staff) if (k) return true; return false; case 8: return led.visitors >= 40; case 9: return s.rank >= 2; case 10: return sd >= 1; case 11: return disp(3); case 12: return s.best & 1; case 13: return (s.best & 2) != 0; case 14: return s.rank >= 3; case 15: for (int c : cats) if (!c) return false; return true; case 16: return led.visitors >= 120; case 17: return s.caught > 0; case 18: return s.rank >= 4; case 19: return sd >= 4; case 20: return disp(4); case 21: return s.rank >= 5; case 22: return disp(5); case 23: return sd >= 8; case 24: return s.rank >= 6; } return false;
    }
    void goals() { for (int g = 0; g < GOAL_N; g++) if (!(s.goals >> g & 1) && goalMet(g)) { s.goals |= 1u << g; s.cash += GOALS[g].reward; led.rewards += GOALS[g].reward; say(S_GOAL, GOALS[g].reward ? fmt("Done: %s. +%s", GOALS[g].text, money(GOALS[g].reward).c_str()) : fmt("Done: %s.", GOALS[g].text), 3); } }

    // ---------------------------------------------------------------- walking
    bool pathTo(float x, float z, int gx, int gz, std::vector<P2f>& out, float ox = 0, float oz = 0) {
        int sx = (int)clampf(x, 0, GX - 1), sz = (int)clampf(z, 0, GZ - 1); int oc[GX * GZ]; memcpy(oc, occ, sizeof oc); oc[sz * GX + sx] = 0; std::vector<int> d; flood(gx, gz, d, oc); if (d[sz * GX + sx] < 0) return false; int cx = sx, cz = sz; while (d[cz * GX + cx] > 0) { static const int D[4][2] = { {1,0},{0,1},{-1,0},{0,-1} }; int o = r.i(4); bool ok = false; for (int k = 0; k < 4; k++) { const int* q = D[(k + o) & 3]; int a = cx + q[0], b = cz + q[1]; if (a < 0 || b < 0 || a >= GX || b >= GZ) continue; if (d[b * GX + a] == d[cz * GX + cx] - 1 && wallOk(cx, cz, a, b)) { cx = a; cz = b; ok = true; break; } } if (!ok) return false; P2f p = { cx + 0.5f + ox, cz + 0.5f + oz }; out.push_back(p); } return true;
    }
    bool pathNear(Vis& v, const Thing& t) { // to a random reachable tile beside it
        int n = sizeOf(t.type, t.kind); int sx = (int)clampf(v.x, 0, GX - 1), sz = (int)clampf(v.z, 0, GZ - 1); int oc[GX * GZ]; memcpy(oc, occ, sizeof oc); oc[sz * GX + sx] = 0; std::vector<int> d; flood(sx, sz, d, oc); int bx = -1, bz = -1; float bs = 1e9f; for (int i = 0; i < n; i++) { const int P[4][2] = { {t.x + i, t.z - 1},{t.x + i, t.z + n},{t.x - 1, t.z + i},{t.x + n, t.z + i} }; for (auto& p : P) { if (p[0] < 0 || p[1] < 0 || p[0] >= GX || p[1] >= GZ || d[p[1] * GX + p[0]] < 0 || roomAt(p[0], p[1]) != roomAt(t.x, t.z)) continue; float c = d[p[1] * GX + p[0]] * 0.25f + r.f() * 3; if (c < bs) { bs = c; bx = p[0]; bz = p[1]; } } }
        if (bx < 0) return false; v.path.clear(); v.pi = 0; return pathTo(v.x, v.z, bx, bz, v.path, v.ofx, v.ofz);
    }
    void reroute(Vis& v) { if (v.st == VS_IN || v.st == VS_GONE || v.z >= GZ) return; freeSpot(v.x, v.z); if (v.st == VS_OUT) { goOut(v); return; } Thing* t = find(v.tgt); if (t && t->x >= 0 && (v.st == VS_LOOK || v.st == VS_USE)) return; v.st = VS_WALK; v.path.clear(); v.pi = 0; v.t = 0; v.tgt = 0; }
    void goOut(Vis& v) { v.st = VS_OUT; v.path.clear(); v.pi = 0; if (v.z < GZ) { if (!pathTo(v.x, v.z, 12, 23, v.path, v.ofx * 0.5f, 0)) { v.x = 12.5f; v.z = 23.5f; } P2f a = { 12.5f + v.ofx, 24.6f }; v.path.push_back(a); } P2f b = { 12.5f + v.ofx * 2, 27.4f + v.ofz }; v.path.push_back(b); P2f e = { (v.look & 1) ? -5.0f : 37.0f, 27.4f + v.ofz }; v.path.push_back(e); }
    static bool stepPath(float& x, float& z, float& yaw, std::vector<P2f>& p, size_t& i, float d) { while (i < p.size() && d > 0) { float dx = p[i].x - x, dz = p[i].z - z, l = sqrtf(dx * dx + dz * dz); if (l < 1e-4f) { i++; continue; } float ty = atan2f(dx, dz); yaw += clampf(wrapAngle(ty - yaw), -0.35f, 0.35f); if (l <= d) { x = p[i].x; z = p[i].z; d -= l; i++; } else { x += dx / l * d; z += dz / l * d; d = 0; } } return i >= p.size(); }
    void think(Vis& v, const char* t, int k) { v.say = t; v.sayT = 3.2f; v.sayK = k; }

    void spawn(int vt) {
        Vis v = Vis(); v.id = vid++; v.vt = vt; v.st = VS_IN; v.fav = r.i(C_N); v.look = rnd32(r.s); bool left = r.f() < 0.5f; v.ofx = r.f(-0.24f, 0.24f); v.ofz = r.f(-0.24f, 0.24f); v.x = left ? -5.0f : 37.0f; v.z = 27.4f + v.ofz; v.speed = vt == VT_KID ? 2.3f : r.f(1.5f, 2.0f); v.energy = r.f(4, 8.5f); v.thirst = r.f(0, 0.45f); v.tired = r.f(0, 0.4f); v.wc = r.f(-0.2f, 0.5f); v.carry = 0; P2f a = { 12.5f + v.ofx * 2, 27.4f + v.ofz }, b = { 12.0f + v.ofx * 2, 25.2f + v.ofz }; v.path.push_back(a); v.path.push_back(b); if (vt == VT_CRITIC) { v.energy = 14; v.fav = -1; } if (vt == VT_THIEF) { v.speed = 1.7f; for (const Thing& t : th) if (t.type && t.kind == A_CAM && t.x >= 0) v.marked = true; } vs.push_back(v);
    }
    void enter(Vis& v) {
        if (v.vt == VT_ADULT) { float w = fair() * r.f(0.75f, 1.45f); if (s.price > w) { led.turned++; why[0]++; think(v, s.price > fair() * 1.4f ? "How much?!" : "Too expensive", 2); goOut(v); return; } }
        if (v.vt != VT_CRITIC) { i64 p = v.vt == VT_KID ? tmax(1, s.price / 2) : s.price; s.cash += p; led.tickets += p; s.earned += p; led.visitors++; s.visitorsAll++; v.paid = true; sayAt(S_COIN, "+" + money(p), 1, v.x, v.z); }
        v.st = VS_WALK; v.path.clear(); v.pi = 0; int gx = r.f() < 0.5f ? 11 : 12; v.path.push_back({ gx + 0.5f, 24.4f }); v.path.push_back({ gx + 0.5f, 23.5f }); v.tgt = -1; v.t = 0; goals();
    }
    float sight(const Vis& v) { return 0.50f + 0.45f * (1 - s.price * (v.vt == VT_KID ? 0.5f : 1) / tmax(1.0f, fair())) + tmin(0.15f, v.favSeen * 0.06f) + tmin(0.06f, v.themes * 0.02f) + tmin(0.10f, v.sets * 0.035f) + 0.12f * v.nice + (v.guided ? 0.07f : 0) - tmin(0.28f, v.litter * 0.055f) - v.unmet * 0.12f - tmin(0.12f, v.crowd * 0.04f) - tmin(0.18f, v.poor * 0.05f) - v.fakes * 0.25f - (v.seen.size() < 3 ? 0.12f : 0); }
    void leave(Vis& v) {
        float q = clampf(sight(v) + r.f(-0.08f, 0.08f), 0.02f, 1); int st = (int)clampf(1 + q * 4.4f, 1, 5); if (v.vt == VT_THIEF) return; led.stars[st]++; if (s.day >= 1) { float k = v.vt == VT_CRITIC ? 0.22f : 0.055f / (1 + led.visitors * 0.02f); s.rep += (q * 105 - s.rep) * k; s.rep = clampf(s.rep, 0, 100); }
        const char* t = "That was all right"; int k = 0; if (v.fakes) { t = "That one is a fake!"; k = 2; why[6]++; } else if (v.unmet) { t = v.unmet > 1 ? "Never sat down once" : "I need a sit and a drink"; k = 2; why[2]++; } else if (v.litter > 2) { t = "Filthy in there"; k = 2; why[1]++; } else if (v.crowd > 2) { t = "Packed like sardines"; k = 2; why[3]++; } else if (v.poor > 2) { t = "Everything is falling apart"; k = 2; why[4]++; } else if (v.seen.size() < 3) { t = "Is that all?"; k = 2; why[5]++; } else if (st == 5) { t = "Best day ever!"; k = 1; } else if (v.sets) { t = "A whole collection!"; k = 1; } else if (v.favSeen) { static const char* F[C_N] = { "Those crystals!", "Bugs! So many bugs", "The animals were lovely", "Fossils are the best", "So much history", "I want to go to space" }; t = F[tmax(0, v.fav)]; k = 1; } else if (st == 4) { t = "I'd come back"; k = 1; }
        think(v, t, k); if (v.vt == VT_CRITIC) say(st >= 4 ? S_GOAL : S_ERR, fmt("The critic gives you %d star%s out of 5. \"%s.\"", st, st == 1 ? "" : "s", t), st >= 4 ? 1 : 2); if ((int)talk.size() < 40) talk.push_back(fmt("%d%s", st, t));
        if (v.box && q > 0.55f && r.f() < 0.45f) { i64 d = tmax((i64)1, (i64)(fair() * r.f(0.15f, 0.7f))); s.cash += d; led.gifts += d; s.earned += d; }
        goOut(v);
    }
    Thing* nearestAm(const Vis& v, int a, int b = -1) { Thing* g = 0; float bd = 1e9f; for (Thing& t : th) if (t.type && t.x >= 0 && (t.kind == a || t.kind == b)) { float d = fabsf(t.x - v.x) + fabsf(t.z - v.z) + r.f(0, 4); if (d < bd) { bd = d; g = &t; } } return g; }
    bool seek(Vis& v, Thing* t, int st) { if (!t || !pathNear(v, *t)) return false; v.tgt = t->uid; v.t = st == VS_USE ? -2.0f : -1.0f; return true; }
    void choose(Vis& v) {
        v.st = VS_WALK; v.t = 0; if (closing) { if (v.vt == VT_THIEF) goOut(v); else leave(v); return; }
        if (v.vt == VT_THIEF) { Thing* g = 0; i64 bw = 0; for (Thing& t : th) if (!t.type && t.x >= 0 && t.stand < 2 && ITEMS[t.kind].size == 1 && !ITEMS[t.kind].low) { i64 w = ITEMS[t.kind].price; if (w > bw) { bw = w; g = &t; } } if (!g || !seek(v, g, VS_LOOK)) goOut(v); return; }
        if (v.wc > 1) { v.wc = -9; if (!seek(v, nearestAm(v, A_WC), VS_USE)) { v.unmet++; think(v, "Where's the restroom?", 2); } else return; }
        if (v.thirst > 1) { v.thirst = -9; if (!seek(v, nearestAm(v, A_CAFE, A_VEND), VS_USE)) { v.unmet++; think(v, "I'm parched", 2); } else return; }
        if (v.tired > 1) { v.tired = -9; if (!seek(v, nearestAm(v, A_BENCH, A_CAFE), VS_USE)) { v.unmet++; think(v, "My feet hurt", 2); } else return; }
        if (v.energy > 0) { float sum = 0; std::vector<std::pair<float, Thing*>> c; for (Thing& t : th) { if (t.type || t.x < 0 || std::find(v.seen.begin(), v.seen.end(), t.uid) != v.seen.end()) continue; float d = fabsf(t.x - v.x) + fabsf(t.z - v.z), w = (sqrtf(t.app) + 1) * (ITEMS[t.kind].cat == v.fav ? 1.9f : 1) / (2.5f + d); sum += w; c.push_back({ w, &t }); } float x = r.f() * sum; for (auto& q : c) { x -= q.first; if (x <= 0) { if (seek(v, q.second, VS_LOOK)) return; v.seen.push_back(q.second->uid); break; } } if (!c.empty() && v.path.empty()) { v.energy -= 0.5f; return; } }
        if (!v.shopped && v.vt != VT_CRITIC) { v.shopped = true; Thing* sh = nearestAm(v, A_SHOP); if (sh && r.f() < 0.25f + 0.5f * sight(v) && seek(v, sh, VS_USE)) return; } leave(v);
    }
    void arrive(Vis& v) {
        Thing* t = find(v.tgt); if (!t || t->x < 0) { v.tgt = 0; choose(v); return; } int n = sizeOf(t->type, t->kind); v.yaw = atan2f(t->x + n * 0.5f - v.x, t->z + n * 0.5f - v.z);
        if (t->type) { v.st = VS_USE; v.t = t->kind == A_BENCH ? 4.0f : t->kind == A_CAFE ? 5.0f : t->kind == A_WC ? 3.0f : 2.2f; i64 d = 0; if (t->kind == A_VEND) d = (i64)(1 + fair() * 0.14f); if (t->kind == A_CAFE) d = (i64)(2 + fair() * 0.42f); if (t->kind == A_SHOP) d = (i64)(1 + fair() * r.f(0.3f, 0.95f)); if (d) { s.cash += d; led.shop += d; s.earned += d; sayAt(S_COIN, "+" + money(d), 1, v.x, v.z); } if (t->kind == A_BENCH || t->kind == A_CAFE) { v.energy += 2.5f; v.tired = -0.5f; } return; }
        if (v.vt == VT_THIEF) { v.st = VS_LOOK; v.t = 3.0f; return; }
        v.st = VS_LOOK; v.t = r.f(1.7f, 3.4f); v.seen.push_back(t->uid); v.energy -= 1; t->views++; t->cond = tmax(0.05f, t->cond - (t->stand >= 2 ? 0.00012f : 0.0006f)); if (ITEMS[t->kind].cat == v.fav) { v.favSeen++; if (r.f() < 0.4f) think(v, 0, 3); } if (t->inSet) v.sets++; if (t->themed) v.themes++; if (t->cond < 0.4f) v.poor++; if (t->fake && (t->known || r.f() < (v.vt == VT_CRITIC ? 0.9f : 0.05f))) { v.fakes++; if (!t->known) { t->known = true; recalc(); say(S_ERR, fmt("A visitor points out that your %s is a fake. The papers were wrong.", ITEMS[t->kind].name), 2); s.rep = tmax(0.0f, s.rep - 4); } }
        for (const Agent& a : ag) if (a.ty == S_GUIDE && fabsf(a.x - v.x) + fabsf(a.z - v.z) < 6) v.guided = true; int rm = roomAt(ifloor(v.x), ifloor(v.z)); if (rm >= 0) { v.nice = tmax(v.nice, nice[rm]); int c = 0; for (const Vis& o : vs) if (roomAt(ifloor(o.x), ifloor(o.z)) == rm) c++; if (c > 25) v.crowd++; }
    }
    void caught(Vis& v, const char* who) { if (v.st == VS_GONE) return; Thing* t = v.carrying ? find(v.carry) : 0; s.caught++; i64 b = 40 + (t ? ITEMS[t->kind].price / 10 : (i64)(T * 2)); s.cash += b; led.rewards += b; v.st = VS_GONE; say(S_CATCH, fmt("%s the thief! %s%s reward.", who, t ? "Your exhibit is back in storage. " : "", money(b).c_str()), 1); if (t) { t->busy = 0; } goals(); }
    void stepVis(Vis& v, float dt) {
        v.phase += dt; if (v.sayT > 0) v.sayT -= dt; float sp = v.speed * (v.carrying ? 1.55f : closing && v.st == VS_OUT ? 1.6f : 1);
        if (v.st == VS_IN) { if (stepPath(v.x, v.z, v.yaw, v.path, v.pi, sp * 1.5f * dt)) { if (closing || !open) goOut(v); else enter(v); } return; }
        if (v.st == VS_OUT) { if (stepPath(v.x, v.z, v.yaw, v.path, v.pi, sp * (v.z > GZ ? 1.4f : 1.1f) * dt)) { if (v.carrying) { Thing* t = find(v.carry); if (t) { i64 ins = ITEMS[t->kind].price * 35 / 100; say(S_ERR, fmt("The thief got away with your %s. Insurance pays %s.", ITEMS[t->kind].name, money(ins).c_str()), 2); s.cash += ins; led.other -= ins; s.lost++; drop(v.carry); } } v.st = VS_GONE; } if (v.vt != VT_THIEF) return; }
        if (v.vt == VT_THIEF) { for (const Agent& a : ag) if (a.ty == S_GUARD && (v.carrying || v.marked) && fabsf(a.x - v.x) + fabsf(a.z - v.z) < 3.2f) { caught(v, "A guard catches"); return; } if (v.st == VS_OUT || v.st == VS_GONE) return; }
        v.thirst += dt * 0.017f; v.wc += dt * 0.012f; if (v.st == VS_WALK) v.tired += dt * 0.028f;
        if (v.st == VS_LOOK || v.st == VS_USE) { v.t -= dt; if (v.t <= 0) { if (v.vt == VT_THIEF && v.st == VS_LOOK) { Thing* t = find(v.tgt); if (t && t->x >= 0) { v.carrying = true; v.carry = t->uid; t->x = t->z = -1; t->busy = 99; sayAt(S_ALARM, "THIEF!", 2, v.x, v.z); say(S_ALARM, "Stop, thief! Click them before they reach the street!", 2); goOut(v); changed(); return; } goOut(v); return; } choose(v); } return; }
        int ox = ifloor(v.x), oz = ifloor(v.z); if (v.path.empty() || stepPath(v.x, v.z, v.yaw, v.path, v.pi, sp * dt)) { if (v.tgt > 0 && v.t < 0) arrive(v); else choose(v); return; }
        int x = ifloor(v.x), z = ifloor(v.z); if ((x != ox || z != oz) && z < GZ && v.vt != VT_THIEF) {
            float p = v.vt == VT_KID ? 0.02f : 0.007f; for (const Thing& t : th) if (t.type && t.x >= 0) { float d = fabsf(t.x - v.x) + fabsf(t.z - v.z); if (t.kind == A_BIN && d < 5) p *= 0.22f; if (t.kind == A_BOX && d < 2.6f) v.box = true; } if (r.f() < p && lit.size() < 90) { Litter l = { v.x + r.f(-0.2f, 0.2f), v.z + r.f(-0.2f, 0.2f), r.i(2) }; lit.push_back(l); dirty = true; } for (const Litter& l : lit) if (fabsf(l.x - v.x) + fabsf(l.z - v.z) < 1.3f) v.litter += 0.35f; }
    }
    bool sweep(float x, float z, float rad) { bool any = false; for (size_t i = 0; i < lit.size();) { if (fabsf(lit[i].x - x) < rad && fabsf(lit[i].z - z) < rad) { lit[i] = lit.back(); lit.pop_back(); any = true; } else i++; } if (any) say(S_SWEEP); return any; }
    void stepAgent(Agent& a, float dt) {
        a.phase += dt; if (a.pi < a.path.size()) { float sp = a.ty == S_JAN ? 2.3f : 1.7f; if (a.ty == S_GUARD) for (const Vis& v : vs) if (v.vt == VT_THIEF && v.carrying && v.st != VS_GONE) sp = 3.0f; if (!stepPath(a.x, a.z, a.yaw, a.path, a.pi, sp * dt)) return; a.t = a.ty == S_JAN ? 0.7f : a.ty == S_REST ? 3 : a.ty == S_GUIDE ? 4 : 1.2f; } if (a.t > 0) { a.t -= dt; if (a.t > 0) return; if (a.ty == S_JAN && a.tgt) { for (size_t i = 0; i < lit.size();) { if (fabsf(lit[i].x - a.x) < 1 && fabsf(lit[i].z - a.z) < 1) { lit[i] = lit.back(); lit.pop_back(); dirty = true; } else i++; } } if (a.ty == S_REST && a.tgt) { Thing* t = find(a.tgt); if (t && t->x >= 0) { t->cond = tmin(1.0f, t->cond + 0.05f); recalc(); } } }
        a.path.clear(); a.pi = 0; a.tgt = 0; int gx = -1, gz = -1; if (a.ty == S_JAN && !lit.empty()) { float b = 1e9f; for (const Litter& l : lit) { float d = fabsf(l.x - a.x) + fabsf(l.z - a.z) + r.f(0, 3); if (d < b && l.z < GZ) { b = d; gx = ifloor(l.x); gz = ifloor(l.z); } } a.tgt = 1; }
        if (a.ty == S_GUARD) for (const Vis& v : vs) if (v.vt == VT_THIEF && (v.carrying || v.marked) && v.z < GZ) { gx = ifloor(v.x); gz = ifloor(v.z); if (v.carrying) { gx = 12; gz = 23; } }
        if (a.ty == S_REST) { Thing* w = 0; for (Thing& t : th) if (!t.type && t.x >= 0 && t.cond < 0.97f && (!w || t.cond < w->cond)) w = &t; if (w) { Vis v = Vis(); v.x = a.x; v.z = a.z; if (pathNear(v, *w)) { a.path = v.path; a.tgt = w->uid; if (a.path.empty()) { a.t = 3; } return; } } }
        for (int k = 0; k < 20 && (gx < 0 || occ[gz * GX + gx] || roomAt(gx, gz) < 0 || !s.room[roomAt(gx, gz)]); k++) { gx = r.i(GX); gz = r.i(GZ); a.tgt = 0; } if (gx < 0 || occ[gz * GX + gx] || !s.room[roomAt(gx, gz)] || !pathTo(a.x, a.z, gx, gz, a.path) || a.path.empty()) a.t = 0.8f;
    }

    // ---------------------------------------------------------------- the day
    void openDoors() {
        if (open || over) return; open = true; closing = false; s.clock = OPENH; led = Ledger(); talk.clear(); memset(why, 0, sizeof why); spawnAcc = 0.6f; want = demand() * r.f(0.92f, 1.1f); vs.clear(); thiefAt = -1; i64 val = 0; for (const Thing& t : th) if (!t.type && t.x >= 0 && t.stand < 2 && ITEMS[t.kind].size == 1 && !ITEMS[t.kind].low) val = tmax(val, (i64)ITEMS[t.kind].price); if (s.rank >= 1 && s.day > 5 && val >= 300 && r.f() < 0.16f + 0.03f * s.rank) thiefAt = r.f(20, 55); vanAt = s.day >= 3 && s.day >= s.vanDay ? r.f(12, 45) : -1; visT = 0; say(S_OPEN);
        if (s.school) for (int i = 0; i < 18; i++) spawn(VT_KID); for (size_t i = 0; i < vs.size(); i++) { vs[i].x = (vs[i].x < 0 ? -5 - (float)i * 0.45f : 37 + (float)i * 0.45f); } if (s.critic) spawn(VT_CRITIC); goals();
    }
    float dayT() const { return (s.clock - OPENH) / (CLOSEH - OPENH) * DAYLEN; }
    // returns true on the tick the day ends
    bool step(float dt) {
        if (!open) return false; float t0 = dayT(); if (!closing) { s.clock += dt * (CLOSEH - OPENH) / DAYLEN; float t = dayT(), u = t / DAYLEN; if (u < 0.82f) { spawnAcc += want * dt / (DAYLEN * 0.82f) * (0.45f + 0.86f * sinf(PI * clampf(u / 0.82f, 0, 1))); while (spawnAcc >= 1) { spawnAcc -= 1; if (vs.size() < 340) spawn(VT_ADULT); } }
            if (thiefAt > 0 && t0 < thiefAt && t >= thiefAt) spawn(VT_THIEF); if (vanAt > 0 && t0 < vanAt && t >= vanAt) { s.vanDay = s.day + 1 + r.i(3); for (int i = 0; i < 2; i++) of.push_back(mk(2, tmin(5, tierCap()), tmin(5, tierCap() + 1))); say(S_PAPER, "A man with a van is outside, in a hurry. Check his papers against the handbook.", 0); }
            if (s.clock >= CLOSEH) { s.clock = CLOSEH; closing = true; say(S_CLOSE, "Closing time.", 0); for (Vis& v : vs) if (v.st == VS_WALK || v.st == VS_LOOK || v.st == VS_USE) { if (v.vt == VT_THIEF) goOut(v); else leave(v); } } }
        for (size_t i = 0; i < of.size();) { if (of[i].dealer == 2) { of[i].ttl -= dt; if (of[i].ttl <= 0 || closing) { of.erase(of.begin() + i); continue; } } i++; }
        for (size_t i = 0; i < vs.size(); i++) stepVis(vs[i], dt); for (size_t i = 0; i < vs.size();) { if (vs[i].st == VS_GONE) { vs[i] = vs.back(); vs.pop_back(); } else i++; } for (Agent& a : ag) stepAgent(a, dt);
        if (closing) { bool in = false; for (const Vis& v : vs) if (v.z < GZ + 1 || v.carrying) in = true; visT += 1; if (!in || visT > 2400) { endDay(); return true; } } return false;
    }
    void endDay() {
        open = closing = false; vs.clear(); led.wages = wages(); led.upkeep = upkeep() + interest(); s.cash -= led.wages + led.upkeep; if (s.school) s.school = false; s.critic = false; last = led; if (s.cash < 0) { s.broke++; if (s.broke >= 3) over = true; } else s.broke = 0;
        aucKind = -1; if (s.rank >= 1 && s.day % 3 == 0) { int c = tmin(5, tierCap() + 1); aucKind = pickKind(tmax(1, c - 1), c); aucCond = r.f(0.55f, 1); }
    }
    void nextDay() {
        s.day++; s.maxDay = s.day; s.clock = OPENH; if (s.adDays > 0 && --s.adDays == 0) s.adMul = 1; market(); aucKind = -1; auc.state = 0;
        for (Thing& t : th) { if (t.busy == 1) { t.busy = 0; t.cond = 1; say(S_BUILD, fmt("%s is back from the workshop, good as new.", ITEMS[t.kind].name), 1); } else if (t.busy == 99) t.busy = 0; if (t.loan > 0 && --t.loan == 0) say(S_PAPER, fmt("Your %s came home from its loan.", ITEMS[t.kind].name), 1); }
        for (size_t i = 0; i < trips.size();) { if (--trips[i].left > 0) { i++; continue; } Trip t = trips[i]; trips.erase(trips.begin() + i); std::string got; for (int k = 0; k < TRIPS[t.lvl].n; k++) { int q = pickKind(TRIPS[t.lvl].tmin_, TRIPS[t.lvl].tmax_, t.cat); give(q, r.f(0.35f, 0.85f), 0); got += (k ? ", " : "") + std::string(ITEMS[q].name); } s.best |= 2; say(S_GOAL, fmt("The expedition is back from %s with: %s.", PLACES[t.cat], got.c_str()), 3); }
        for (size_t i = 0; i < mail.size();) { if (--mail[i].days < 0) mail.erase(mail.begin() + i); else i++; } if (s.day >= 4 && mail.size() < 4 && r.f() < 0.6f) newLetter(); recalc(); goals(); s.rng = r.s;
    }
    void newLetter() {
        Letter l = {}; l.days = 2; float x = r.f(); std::vector<Thing*> c; for (Thing& t : th) if (!t.type && !t.busy && !t.loan && !t.fake && ITEMS[t.kind].tier >= 2) c.push_back(&t);
        if (x < 0.25f && !c.empty()) { Thing* t = c[r.i((int)c.size())]; l.type = 0; l.uid = t->uid; l.kind = t->kind; l.amount = (i64)(ITEMS[t->kind].price * condPrice(t->cond) * r.f(1.15f, 1.7f)) / 10 * 10; }
        else if (x < 0.5f && !c.empty()) { Thing* t = c[r.i((int)c.size())]; l.type = 1; l.uid = t->uid; l.kind = t->kind; l.amount = tmax((i64)60, (i64)(ITEMS[t->kind].price * r.f(0.12f, 0.22f)) / 10 * 10); }
        else if (x < 0.66f) { l.type = 2; l.kind = pickKind(1, tmax(1, tierCap() - 1)); } else if (x < 0.82f && s.rank >= 1) l.type = 3; else l.type = 4; for (const Letter& m : mail) if (m.type == l.type) return; mail.push_back(l); say(S_PAPER, "There's a letter for you in the office.", 0);
    }
    void answer(int i, bool yes) {
        if (i < 0 || i >= (int)mail.size()) return; Letter l = mail[i]; mail.erase(mail.begin() + i); if (!yes) { say(S_BACK); return; } Thing* t = l.type < 2 ? find(l.uid) : 0; if (l.type < 2 && (!t || t->busy || t->loan)) { say(S_ERR, "It isn't available any more.", 2); return; }
        if (l.type == 0) { s.cash += l.amount; led.sales += l.amount; bool on = t->x >= 0; drop(l.uid); if (on) changed(); say(S_CASH); } if (l.type == 1) { s.cash += l.amount; led.rewards += l.amount; s.rep = tmin(100.0f, s.rep + 1.5f); t->loan = 3; bool on = t->x >= 0; t->x = t->z = -1; if (on) changed(); say(S_CASH); } if (l.type == 2) { give(l.kind, r.f(0.4f, 0.9f), 0); say(S_PICK, fmt("%s is in your storage.", ITEMS[l.kind].name), 1); } if (l.type == 3) { s.critic = true; say(S_STAMP, "The critic will visit next time you open. Tidy up!", 0); } if (l.type == 4) { s.school = true; say(S_STAMP, "The school will be there when you next open.", 0); }
    }

    // ---------------------------------------------------------------- auctions, held in the evening
    void startAuction() { if (aucKind < 0) return; memset(&auc, 0, sizeof auc); auc.kind = aucKind; auc.cond = aucCond; i64 v = (i64)(ITEMS[aucKind].price * condPrice(aucCond)); auto nr = [](i64 x) { return x > 20000 ? x / 500 * 500 : x > 2000 ? x / 50 * 50 : x > 200 ? x / 10 * 10 : tmax((i64)5, x); }; auc.cur = nr(v * 3 / 10); auc.inc = nr(tmax((i64)5, v / 18)); auc.lead = -1; for (int i = 0; i < 3; i++) { auc.lim[i] = (i64)(v * r.f(0.45f, 1.18f)); auc.think[i] = r.f(1, 3); } auc.t = 7; auc.state = 1; aucKind = -1; say(S_GAVEL); }
    i64 nextBid() const { return auc.lead < 0 ? auc.cur : auc.cur + auc.inc; }
    void bid(int who) { if (auc.state != 1 || auc.lead == who) return; i64 b = nextBid(); if (who == 3 && s.cash < b) { say(S_ERR); return; } auc.cur = b; auc.lead = who; auc.t = 5.2f; say(S_BID); for (int i = 0; i < 3; i++) auc.think[i] = r.f(0.7f, 3.6f); }
    void stepAuction(float dt) {
        if (auc.state != 1) return; auc.t -= dt; for (int i = 0; i < 3; i++) { if (auc.lead == i) continue; auc.think[i] -= dt; if (auc.think[i] <= 0) { auc.think[i] = 99; if (nextBid() <= auc.lim[i]) { bid(i); break; } } }
        if (auc.t <= 0) { auc.state = 2; say(S_GAVEL); if (auc.lead == 3) { s.cash -= auc.cur; led.bought += auc.cur; give(auc.kind, auc.cond, auc.cur); s.best |= 1; goals(); } }
    }

    // ---------------------------------------------------------------- saving
    template<class T2> static void wv(FILE* f, const std::vector<T2>& v) { u32 n = (u32)v.size(); fwrite(&n, 4, 1, f); if (n) fwrite(v.data(), sizeof(T2), n, f); }
    template<class T2> static bool rv(FILE* f, std::vector<T2>& v) { u32 n = 0; if (fread(&n, 4, 1, f) != 1 || n > 5000) return false; v.resize(n); return !n || fread(v.data(), sizeof(T2), n, f) == n; }
    bool save(const char* p) { if (open || over) return false; std::string tmp = std::string(p) + ".new"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; s.rng = r.s; u32 sz = sizeof(Core) + sizeof(Thing) * 1000; fwrite(&sz, 4, 1, f); fwrite(&s, sizeof s, 1, f); wv(f, th); wv(f, of); wv(f, mail); wv(f, trips); wv(f, lit); fwrite(&last, sizeof last, 1, f); bool ok = !ferror(f); fclose(f); if (!ok) return false; remove(p); return rename(tmp.c_str(), p) == 0; }
    bool load(const char* p) { FILE* f = fopen(p, "rb"); if (!f) return false; Sim n; u32 sz = 0; bool ok = fread(&sz, 4, 1, f) == 1 && sz == sizeof(Core) + sizeof(Thing) * 1000 && fread(&n.s, sizeof s, 1, f) == 1 && n.s.magic == 0x4f495243 && rv(f, n.th) && rv(f, n.of) && rv(f, n.mail) && rv(f, n.trips) && rv(f, n.lit) && fread(&n.last, sizeof last, 1, f) == 1; fclose(f); if (!ok) return false; n.r.s = n.s.rng ? n.s.rng : 1; for (int k = 0; k < S_N; k++) for (int i = 0; i < n.s.staff[k]; i++) { Agent a = {}; a.ty = k; a.x = 11.5f; a.z = 22.5f - i; n.ag.push_back(a); } n.recalc(); n.ev.clear(); *this = n; return true; }
};
