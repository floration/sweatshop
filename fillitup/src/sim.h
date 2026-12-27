// sim.h - the puzzle itself: groceries as clumps of cells, bags as odd-shaped grids, the packing rules,
// a solver, and the generator that fills a bag at random and keeps the set only if the solver finds it hard enough.
#pragma once
#include "base.h"

struct I3 { int x, y, z; };
enum { T_FROZEN = 1, T_MEAT = 2, T_FRESH = 4, T_CLEAN = 8, T_FRAG = 16, T_UP = 32, T_GLASS = 64 };
enum { G_BEANS, G_PICKLES, G_MILK, G_WINE, G_FISH, G_SPAG, G_BAGUETTE, G_BANANA, G_PEAS, G_EGGS, G_ICE, G_SAUSAGE, G_BROCCOLI, G_SPRAY, G_GINGER, G_SWEET, G_YAM, G_CHICKEN, G_KIELBASA, G_CELERY, G_TOMATO, G_SQUEEGEE, G_DETERGENT, G_CEREAL, G_SODA, G_PIZZA, G_MELON, G_TP, G_TURKEY, G_CACTUS, G_N };
struct ItemDef { const char* name; int lb, tags; u32 col; std::vector<I3> c; };
static const std::vector<ItemDef> ITEMS = {
    {"Beans",1,0,0xc8402f,{{0,0,0}}},
    {"Pickles",2,T_GLASS,0x6f9a3a,{{0,0,0},{0,1,0}}},
    {"Milk",4,T_UP,0xe9eef2,{{0,0,0},{0,1,0}}},
    {"Wine",3,T_GLASS,0x4a2238,{{0,0,0},{0,1,0},{0,2,0}}},
    {"Fish sticks",1,T_FROZEN,0x2f7fc4,{{0,0,0},{1,0,0}}},
    {"Spaghetti",1,0,0xe6c063,{{0,0,0},{1,0,0},{2,0,0}}},
    {"Baguette",1,T_FRESH | T_FRAG,0xc98a45,{{0,0,0},{1,0,0},{2,0,0},{3,0,0}}},
    {"Bananas",2,T_FRESH,0xf2d13c,{{0,0,0},{1,0,0},{0,1,0}}},
    {"Frozen peas",2,T_FROZEN,0x46b35a,{{0,0,0},{1,0,0},{0,1,0}}},
    {"Eggs",2,T_FRAG | T_UP,0xb9a48c,{{0,0,0},{1,0,0},{0,0,1},{1,0,1}}},
    {"Ice cream",3,T_FROZEN,0xf0a8bc,{{0,0,0},{1,0,0},{0,0,1},{1,0,1}}},
    {"Sausages",2,T_MEAT,0xa8483a,{{0,0,0},{1,0,0},{1,1,0},{2,1,0}}},
    {"Broccoli",1,T_FRESH,0x3c8a3c,{{0,1,0},{1,1,0},{2,1,0},{1,0,0}}},
    {"Window cleaner",2,T_CLEAN,0x3fa9d8,{{0,0,0},{0,1,0},{0,2,0},{1,2,0}}},
    {"Ginger",1,T_FRESH,0xd3ad74,{{0,0,0},{1,0,0},{0,1,0},{0,0,1}}},
    {"Sweet potato",2,T_FRESH,0x9a4358,{{0,0,0},{1,0,0},{1,1,0},{1,1,1}}},
    {"Yam",2,T_FRESH,0xd9803a,{{0,0,0},{1,0,0},{1,1,0},{1,1,-1}}},
    {"Raw chicken",5,T_MEAT,0xefb9a2,{{0,0,0},{1,0,0},{0,0,1},{1,0,1},{2,0,0}}},
    {"Kielbasa",3,T_MEAT,0x7e2a22,{{0,0,0},{1,0,0},{2,0,0},{0,1,0},{2,1,0}}},
    {"Celery",2,T_FRESH,0x9ccb5e,{{0,0,0},{1,0,0},{2,0,0},{3,0,0},{3,1,0}}},
    {"Tomatoes",2,T_FRESH | T_FRAG,0xe0372c,{{0,0,0},{1,0,0},{1,1,0},{2,1,0},{2,2,0}}},
    {"Squeegee",2,T_CLEAN,0x5a6cc8,{{0,0,0},{1,0,0},{2,0,0},{1,1,0},{1,2,0}}},
    {"Detergent",8,T_CLEAN,0xef7f2e,{{0,0,0},{1,0,0},{0,0,1},{1,0,1},{0,1,0},{1,1,0},{0,1,1}}},
    {"Cereal",1,0,0xf0b62a,{{0,0,0},{1,0,0},{0,1,0},{1,1,0},{0,2,0},{1,2,0}}},
    {"Six-pack",5,0,0xb82f4c,{{0,0,0},{1,0,0},{2,0,0},{0,0,1},{1,0,1},{2,0,1}}},
    {"Frozen pizzas",3,T_FROZEN,0x8c5ab8,{{0,0,0},{1,0,0},{2,0,0},{0,0,1},{1,0,1},{2,0,1},{0,0,2},{1,0,2},{2,0,2}}},
    {"Watermelon",10,T_FRESH,0x2f6b34,{{0,0,0},{1,0,0},{0,0,1},{1,0,1},{0,1,0},{1,1,0},{0,1,1},{1,1,1}}},
    {"Toilet paper",1,0,0xd9e4ea,{{0,0,0},{1,0,0},{0,0,1},{1,0,1},{0,1,0},{1,1,0},{0,1,1},{1,1,1}}},
    {"Frozen turkey",12,T_FROZEN,0x7fb4cf,{{0,0,0},{1,0,0},{0,0,1},{1,0,1},{0,1,0},{0,1,1}}},
    {"Cactus",3,T_UP,0x57a878,{{1,0,0},{0,1,0},{1,1,0},{2,1,0},{1,2,0}}},
};

enum { R_UP = 1, R_FRAG = 2, R_RAW = 4, R_GLASS = 8, R_CLEAN = 16, R_COLD = 32, R_LEVEL = 64, R_EVEN = 128, R_LIMIT = 256 };
static const int NCH = 10, PER = 10;
static const char* CHN[NCH] = { "Flat tote", "Paper bag", "Odd bags", "Handle with care", "Keep apart", "Cold chain", "Both hands", "Dead weight", "Weird luggage", "The big shop" };
static const char* CHD[NCH] = { "One layer deep.", "Now it has a back.", "Someone sews these on purpose.", "Eggs, bread and things with a right way up.", "Some groceries must never meet.", "Frozen food sticks together.", "More than one bag, one pair of hands.", "Balance it or it takes your arm off.", "Odd bags, with rules.", "All of it. One trip." };

// ---- the 24 ways to turn a thing
struct Ori { int m[3][3]; };   // m[row][col]
struct OriTab {
    Ori o[24]; int n = 0; int mul[24][24];
    OriTab() {
        for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) for (int s = 0; s < 4; s++) { if (a == b) continue; int c = 3 - a - b, sa = s & 1 ? -1 : 1, sb = s & 2 ? -1 : 1; Ori q = {}; q.m[a][0] = sa; q.m[b][1] = sb; bool even = (b - a + 3) % 3 == 1; q.m[c][2] = sa * sb * (even ? 1 : -1); if (a == 0 && b == 1 && s == 0 && n) { Ori t = o[0]; o[0] = q; q = t; } o[n++] = q; }
        for (int i = 0; i < 24; i++) for (int j = 0; j < 24; j++) { Ori r = {}; for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) for (int k = 0; k < 3; k++) r.m[a][b] += o[i].m[a][k] * o[j].m[k][b]; mul[i][j] = find(r); }
    }
    int find(const Ori& r) const { for (int i = 0; i < 24; i++) if (!memcmp(&o[i], &r, sizeof r)) return i; return 0; }
    I3 ap(int i, I3 p) const { const auto& m = o[i].m; I3 r = { m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z, m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z, m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z }; return r; }
    bool upright(int i) const { return o[i].m[1][1] == 1; }
    int axis(int ax, int dir) const { Ori r = {}; int a = (ax + 1) % 3, b = (ax + 2) % 3; r.m[ax][ax] = 1; r.m[a][b] = -dir; r.m[b][a] = dir; return find(r); }   // a quarter turn about x, y or z
};
static const OriTab ORI;
struct Shape { std::vector<I3> c; I3 lo, sz; };   // cells moved so the smallest corner is 0; lo is where that corner was
struct ShapeTab {
    Shape s[G_N][24]; std::vector<int> uniq[G_N], uniqUp[G_N];
    ShapeTab() { for (int g = 0; g < G_N; g++) { std::vector<std::vector<int>> seen, seenU; for (int o = 0; o < 24; o++) { Shape& q = s[g][o]; q.lo = { 99, 99, 99 }; I3 hi = { -99, -99, -99 }; for (I3 p : ITEMS[g].c) { I3 r = ORI.ap(o, p); q.c.push_back(r); q.lo = { tmin(q.lo.x, r.x), tmin(q.lo.y, r.y), tmin(q.lo.z, r.z) }; hi = { tmax(hi.x, r.x), tmax(hi.y, r.y), tmax(hi.z, r.z) }; }
        std::vector<int> k; for (I3& r : q.c) { r = { r.x - q.lo.x, r.y - q.lo.y, r.z - q.lo.z }; k.push_back(r.x + r.y * 8 + r.z * 64); } q.sz = { hi.x - q.lo.x + 1, hi.y - q.lo.y + 1, hi.z - q.lo.z + 1 }; std::sort(k.begin(), k.end()); if (std::find(seen.begin(), seen.end(), k) == seen.end()) { seen.push_back(k); uniq[g].push_back(o); } if (ORI.upright(o) && std::find(seenU.begin(), seenU.end(), k) == seenU.end()) { seenU.push_back(k); uniqUp[g].push_back(o); } } } }
    const std::vector<int>& turns(int g, int rules) const { return (rules & R_UP) && (ITEMS[g].tags & T_UP) ? uniqUp[g] : uniq[g]; }
};
static const ShapeTab SH;

struct BagSpec { char k; int X, Y, Z; };
static bool inBag(const BagSpec& b, int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= b.X || y >= b.Y || z >= b.Z) return false; int X = b.X, Y = b.Y, Z = b.Z; bool ex = x == 0 || x == X - 1, ey = y == 0 || y == Y - 1, ez = z == 0 || z == Z - 1, midx = X > 2 && x >= (X - 1) / 2 && x <= X / 2; auto inset = [&](int n, bool both) { return x >= n && x < X - n && (!both || (z >= n && z < Z - n)); };
    switch (b.k) {
    case 'p': return inset(y, true); case 'v': return inset(Y - 1 - y, true); case 'w': return inset(y, false); case 's': return y < Y - x * Y / X; case 'l': return !(x >= (X + 1) / 2 && z < Z / 2); case 'o': return !(ex && ez); case 'h': return ey || inset(1, true);
    case 'r': return !(midx && z >= (Z - 1) / 2 && z <= Z / 2); case 'u': return !(midx && y >= 1); case 'a': return !(midx && y < Y - 1); case 'd': return !(ex && ey && ez); case 'x': return !(ex && ey); case 't': return z == 0 || midx; }
    return true;
}
static const char* bagName(char k) { switch (k) { case 'p': return "Pyramid"; case 'v': return "Funnel"; case 'w': return "Tent"; case 's': return "Stairs"; case 'l': return "Corner"; case 'o': return "Bucket"; case 'h': return "Hourglass"; case 'r': return "Chimney"; case 'u': return "Towers"; case 'a': return "Bridge"; case 'd': return "Ball"; case 'x': return "Cross"; case 't': return "Tee"; } return "Bag"; }

struct B128 { u64 a, b; };
static inline B128 operator|(B128 x, B128 y) { return { x.a | y.a, x.b | y.b }; }
static inline bool hits(B128 x, B128 y) { return ((x.a & y.a) | (x.b & y.b)) != 0; }
static inline void setb(B128& m, int i) { if (i < 64) m.a |= 1ull << i; else m.b |= 1ull << (i - 64); }
static inline bool getb(const B128& m, int i) { return (i < 64 ? m.a >> i : m.b >> (i - 64)) & 1; }
static inline int ctz64(u64 v) { static const u8 T[64] = { 0,1,2,7,3,13,8,19,4,25,14,28,9,34,20,40,5,17,26,38,15,46,29,48,10,31,35,54,21,50,41,57,63,6,12,18,24,27,33,39,16,37,45,47,30,53,49,56,62,11,23,32,36,44,52,55,61,22,43,51,60,42,59,58 }; return T[((v & (~v + 1)) * 0x0218A392CD3D5DBFull) >> 58]; }
template<class F> static inline void each(B128 m, F f) { while (m.a) { f(ctz64(m.a)); m.a &= m.a - 1; } while (m.b) { f(64 + ctz64(m.b)); m.b &= m.b - 1; } }

struct Place { int g, bag, o, x, y, z; };   // bag -1: not packed
struct Level { int ch = 0; std::vector<BagSpec> bags; int rules = 0, limit = 0, tol = 0, score = 0; std::vector<Place> it; };   // it holds a solution

struct Geo {
    std::vector<BagSpec> bags; std::vector<I3> pos; std::vector<int> bagOf; std::vector<std::vector<int>> idx; int n = 0;
    void build(const std::vector<BagSpec>& b) { bags = b; pos.clear(); bagOf.clear(); idx.clear(); n = 0; for (size_t k = 0; k < b.size(); k++) { idx.push_back(std::vector<int>((size_t)b[k].X * b[k].Y * b[k].Z, -1)); for (int y = 0; y < b[k].Y; y++) for (int z = 0; z < b[k].Z; z++) for (int x = 0; x < b[k].X; x++) if (inBag(b[k], x, y, z)) { idx[k][(y * b[k].Z + z) * b[k].X + x] = n++; pos.push_back({ x, y, z }); bagOf.push_back((int)k); } } }
    int at(int k, int x, int y, int z) const { const BagSpec& b = bags[k]; if (x < 0 || y < 0 || z < 0 || x >= b.X || y >= b.Y || z >= b.Z) return -1; return idx[k][(y * b.Z + z) * b.X + x]; }
    bool mask(const Place& p, B128& m) const { m = { 0, 0 }; if (p.bag < 0) return false; for (I3 c : SH.s[p.g][p.o].c) { int i = at(p.bag, p.x + c.x, p.y + c.y, p.z + c.z); if (i < 0) return false; setb(m, i); } return true; }
};
// which pairs may not touch
static bool apart(int ta, int tb, int rules) { auto pr = [&](int a, int b) { return ((ta & a) && (tb & b)) || ((ta & b) && (tb & a)); }; return ((rules & R_RAW) && pr(T_MEAT, T_FRESH)) || ((rules & R_GLASS) && pr(T_GLASS, T_GLASS)) || ((rules & R_CLEAN) && pr(T_CLEAN, T_MEAT | T_FRESH)); }

struct Report { bool all = false, ok = false, bLimit = false, bEven = false, bLevel = false; u32 fl = 0, crush = 0, touch = 0, cold = 0, side = 0; int w[4] = {}; float ox = 0, oz = 0; std::vector<int> own; };
static Report check(const Geo& g, const Level& L, const std::vector<Place>& P) {
    Report r; int n = (int)P.size(); r.own.assign(g.n, -1); r.all = true; float mx = 0, mz = 0; int W = 0;
    for (int i = 0; i < n; i++) { const Place& p = P[i]; if (p.bag < 0) { r.all = false; continue; } int lb = ITEMS[p.g].lb; r.w[p.bag] += lb; if ((L.rules & R_UP) && (ITEMS[p.g].tags & T_UP) && !ORI.upright(p.o)) r.side |= 1u << i; const Shape& s = SH.s[p.g][p.o]; const BagSpec& b = g.bags[p.bag]; W += lb; for (I3 c : s.c) { int k = g.at(p.bag, p.x + c.x, p.y + c.y, p.z + c.z); if (k >= 0) r.own[k] = i; mx += lb * (p.x + c.x + 0.5f - b.X * 0.5f) / s.c.size(); mz += lb * (p.z + c.z + 0.5f - b.Z * 0.5f) / s.c.size(); } }
    static const int D[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} }; std::vector<int> grp(n); for (int i = 0; i < n; i++) grp[i] = i; auto root = [&](int a) { while (grp[a] != a) a = grp[a]; return a; }; u32 held = 0;
    for (int k = 0; k < g.n; k++) { int a = r.own[k]; if (a < 0) continue; int ta = ITEMS[P[a].g].tags; I3 q = g.pos[k]; for (auto& d : D) { int j = g.at(g.bagOf[k], q.x + d[0], q.y + d[1], q.z + d[2]); if (d[1] == -1 && j < 0) held |= 1u << a; if (j < 0) continue; int b = r.own[j]; if (b < 0 || b == a) continue; int tb = ITEMS[P[b].g].tags; if (d[1] == 1 && (L.rules & R_FRAG) && (ta & T_FRAG)) r.crush |= 1u << a; if (apart(ta, tb, L.rules)) r.touch |= 1u << a | 1u << b; if (ta & tb & T_FROZEN) grp[root(a)] = root(b); } }
    for (bool ch = true; ch;) { ch = false; for (int k = 0; k < g.n; k++) { int a = r.own[k]; if (a < 0 || (held >> a & 1)) continue; I3 q = g.pos[k]; int j = g.at(g.bagOf[k], q.x, q.y - 1, q.z); if (j >= 0 && r.own[j] >= 0 && r.own[j] != a && (held >> r.own[j] & 1)) { held |= 1u << a; ch = true; } } }
    for (int i = 0; i < n; i++) if (P[i].bag >= 0 && !(held >> i & 1)) r.fl |= 1u << i;
    if (L.rules & R_COLD) for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) if (P[i].bag >= 0 && P[i].bag == P[j].bag && (ITEMS[P[i].g].tags & ITEMS[P[j].g].tags & T_FROZEN) && root(i) != root(j)) r.cold |= 1u << i | 1u << j;
    if (W) { r.ox = mx / W; r.oz = mz / W; } int lo = 999, hi = 0; for (size_t b = 0; b < g.bags.size(); b++) { lo = tmin(lo, r.w[b]); hi = tmax(hi, r.w[b]); }
    r.bLimit = (L.rules & R_LIMIT) && hi > L.limit; r.bEven = (L.rules & R_EVEN) && hi - lo > L.tol; r.bLevel = (L.rules & R_LEVEL) && (fabsf(r.ox) * 100 > L.tol + 0.01f || fabsf(r.oz) * 100 > L.tol + 0.01f);
    r.ok = r.all && !r.fl && !r.crush && !r.touch && !r.cold && !r.side && !r.bLimit && !r.bEven && !r.bLevel; return r;
}

// ---- fill the cell with the fewest ways to fill it, over and over
struct Solver {
    struct Pl { B128 m, nb, up; Place p; int ty; }; const Level* L; Geo g; std::vector<Pl> pl; std::vector<int> tyG, cnt; std::vector<std::vector<int>> st; std::vector<Place> cur, first; long nodes = 0, budget = 0; int sols = 0, maxSols = 1, left = 0; int w[4] = {}; int rules = 0; volatile bool* stop = 0;
    void prep(const Level& lv, int rl) {
        L = &lv; rules = rl; g.build(lv.bags); pl.clear(); tyG.clear(); cnt.clear(); left = 0; for (const Place& p : lv.it) { size_t t = 0; while (t < tyG.size() && tyG[t] != p.g) t++; if (t == tyG.size()) { tyG.push_back(p.g); cnt.push_back(0); } cnt[t]++; left++; }
        for (size_t t = 0; t < tyG.size(); t++) for (int o : SH.turns(tyG[t], rules)) { const Shape& s = SH.s[tyG[t]][o]; for (size_t b = 0; b < g.bags.size(); b++) for (int y = 0; y + s.sz.y <= g.bags[b].Y; y++) for (int z = 0; z + s.sz.z <= g.bags[b].Z; z++) for (int x = 0; x + s.sz.x <= g.bags[b].X; x++) { Pl q; q.p = { tyG[t], (int)b, o, x, y, z }; q.ty = (int)t; if (!g.mask(q.p, q.m)) continue; fringe(q); pl.push_back(q); } }
    }
    void fringe(Pl& q) const { q.nb = q.up = { 0, 0 }; static const int D[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} }; for (I3 c : SH.s[q.p.g][q.p.o].c) for (auto& d : D) { int j = g.at(q.p.bag, q.p.x + c.x + d[0], q.p.y + c.y + d[1], q.p.z + c.z + d[2]); if (j < 0 || getb(q.m, j)) continue; setb(q.nb, j); if (d[1] == 1) setb(q.up, j); } }
    bool clash(const Pl& a, const Pl& b) const { if (hits(a.m, b.m)) return true; int ta = ITEMS[a.p.g].tags, tb = ITEMS[b.p.g].tags; if (apart(ta, tb, rules) && hits(a.nb, b.m)) return true; if ((rules & R_FRAG) && (((ta & T_FRAG) && hits(a.up, b.m)) || ((tb & T_FRAG) && hits(b.up, a.m)))) return true; return false; }
    void rec(int d, B128 occ, int slack) {
        if (sols >= maxSols || nodes >= budget || (stop && *stop)) return; nodes++;
        if (!left) { Level t; t.rules = rules; t.limit = L->limit; t.tol = L->tol; if (check(g, t, cur).ok) { if (!sols) first = cur; sols++; } return; }
        std::vector<int>& li = st[d]; int c[128] = {}; for (int i : li) each(pl[i].m, [&](int k) { c[k]++; }); int best = -1, bc = 1 << 30; for (int k = 0; k < g.n; k++) if (!getb(occ, k)) { if (!c[k]) { if (!slack) return; slack--; setb(occ, k); continue; } if (c[k] < bc) { bc = c[k]; best = k; } } if (best < 0) return;
        for (size_t u = 0; u < li.size(); u++) { const Pl& p = pl[li[u]]; if (!getb(p.m, best)) continue; int lb = ITEMS[p.p.g].lb; if ((rules & R_LIMIT) && w[p.p.bag] + lb > L->limit) continue; cnt[p.ty]--; left--; w[p.p.bag] += lb; cur.push_back(p.p); auto& nx = st[d + 1]; nx.clear(); for (int i : li) if (cnt[pl[i].ty] && !clash(p, pl[i])) nx.push_back(i); rec(d + 1, occ | p.m, slack); cur.pop_back(); w[p.p.bag] -= lb; left++; cnt[p.ty]++; if (sols >= maxSols || nodes >= budget) return; }
        if (slack > 0) { auto& nx = st[d + 1]; nx.clear(); for (int i : li) if (!getb(pl[i].m, best)) nx.push_back(i); B128 o2 = occ; setb(o2, best); rec(d + 1, o2, slack - 1); }
    }
    void run(const std::vector<Place>& fixed, long bud, int maxS) {
        nodes = 0; budget = bud; sols = 0; maxSols = maxS; cur.clear(); first.clear(); memset(w, 0, sizeof w); st.assign(256, std::vector<int>()); B128 occ = { 0, 0 }; int vol = 0; for (const Place& p : L->it) vol += (int)ITEMS[p.g].c.size(); std::vector<Pl> fx;
        for (const Place& p : fixed) { Pl q; q.p = p; if (!g.mask(p, q.m) || hits(occ, q.m)) return; fringe(q); for (const Pl& f : fx) if (clash(f, q)) return; fx.push_back(q); occ = occ | q.m; cur.push_back(p); left--; w[p.bag] += ITEMS[p.g].lb; for (size_t t = 0; t < tyG.size(); t++) if (tyG[t] == p.g) cnt[t]--; }
        for (size_t i = 0; i < pl.size(); i++) { if (!cnt[pl[i].ty]) continue; bool bad = false; for (const Pl& f : fx) if (clash(f, pl[i])) { bad = true; break; } if (!bad) st[0].push_back((int)i); } rec(0, occ, g.n - vol);
    }
};
// average tries per solution: how hard it is to stumble on one
static int rate(const Level& L, int rules, long budget, int maxS, int* sols = 0) { Solver s; s.prep(L, rules); s.run({}, budget, maxS); if (sols) *sols = s.sols; return (int)(s.nodes / tmax(1, s.sols)); }

struct Spec { int ch; const char* bags; int rules, slack, lo, hi, want, need, needN; float target; };   // want: tags to favor, need: tags that must appear needN times; target: log2 of the rating
static std::vector<BagSpec> parseBags(const char* s) { std::vector<BagSpec> v; while (*s) { BagSpec b = { s[0], s[1] - '0', s[2] - '0', s[3] - '0' }; v.push_back(b); s += 4; if (*s == '+') s++; } return v; }
static const int R_CARE = R_UP | R_FRAG, R_KEEP = R_RAW | R_CLEAN;
static const std::vector<Spec> SPECS = {
    {0,"b431",0,0,3,4,0,0,0,2},{0,"b441",0,0,4,5,0,0,0,3},{0,"b541",0,0,5,6,0,0,0,4},{0,"w741",0,0,4,5,0,0,0,4},{0,"x551",0,0,5,6,0,0,0,5},{0,"b551",0,0,6,7,0,0,0,6},{0,"u651",0,0,5,7,0,0,0,5.5f},{0,"s661",0,0,5,6,0,0,0,6},{0,"b651",0,0,7,8,0,0,0,7.5f},{0,"b761",0,0,9,10,0,0,0,9},
    {1,"b322",0,0,3,4,0,0,0,2.5f},{1,"b323",0,0,4,5,0,0,0,4},{1,"b332",0,0,4,6,0,0,0,5},{1,"b423",0,0,5,6,0,0,0,6},{1,"b333",0,0,6,7,0,0,0,7},{1,"b424",0,0,6,8,0,0,0,7.5f},{1,"b433",0,0,7,9,0,0,0,8.5f},{1,"b434",0,0,9,11,0,0,0,10},{1,"b353",0,0,9,11,0,0,0,11},{1,"b444",0,0,12,14,0,0,0,13},
    {2,"s333",0,0,4,5,0,0,0,3.5f},{2,"l323",0,0,3,5,0,0,0,4},{2,"o424",0,0,5,6,0,0,0,5.5f},{2,"u533",0,0,7,9,0,0,0,6.5f},{2,"d333",0,0,4,5,0,0,0,5},{2,"r333",0,0,5,7,0,0,0,7},{2,"p535",0,0,7,9,0,0,0,8.5f},{2,"h434",0,0,7,9,0,0,0,9},{2,"v535",0,0,7,9,0,0,0,10},{2,"d444",0,0,11,13,0,0,0,12.5f},
    {3,"b322",R_UP,0,3,4,T_UP,T_UP,1,3},{3,"b323",R_UP,0,4,5,T_UP,T_UP,2,4.5f},{3,"b323",R_FRAG,1,4,5,T_FRAG,T_FRAG,1,5},{3,"b332",R_FRAG,1,4,5,T_FRAG,T_FRAG,2,6},{3,"b333",R_CARE,1,6,7,T_FRAG | T_UP,T_FRAG,2,7.5f},{3,"b423",R_CARE,2,5,7,T_FRAG | T_UP,T_FRAG,2,8},{3,"b424",R_CARE,2,6,8,T_FRAG | T_UP,T_FRAG,3,9},{3,"b433",R_CARE,2,7,9,T_FRAG | T_UP,T_FRAG,3,10},{3,"b434",R_CARE,2,9,11,T_FRAG | T_UP,T_FRAG,3,11.5f},{3,"b444",R_CARE,2,11,14,T_FRAG | T_UP,T_FRAG,4,13},
    {4,"b323",R_GLASS,0,4,6,T_GLASS,T_GLASS,2,4.5f},{4,"b332",R_RAW,0,4,5,T_MEAT | T_FRESH,T_MEAT,1,5},{4,"b423",R_RAW,0,5,6,T_MEAT | T_FRESH,T_MEAT,2,6},{4,"b333",R_CLEAN,0,5,7,T_CLEAN | T_FRESH,T_CLEAN,2,7},{4,"b333",R_GLASS | R_RAW,0,6,7,T_GLASS | T_MEAT | T_FRESH,T_MEAT,1,8},{4,"b424",R_RAW,0,6,8,T_MEAT | T_FRESH,T_MEAT,2,9},{4,"b433",R_KEEP,0,7,9,T_CLEAN | T_MEAT | T_FRESH,T_CLEAN,1,10},{4,"b434",R_GLASS | R_RAW,0,9,11,T_GLASS | T_MEAT | T_FRESH,T_GLASS,3,11},{4,"b353",R_GLASS | R_RAW,0,8,11,T_GLASS | T_MEAT | T_FRESH,T_MEAT,2,12},{4,"b444",R_GLASS | R_RAW,0,11,14,T_GLASS | T_MEAT | T_FRESH,T_MEAT,2,13.5f},
    {5,"b323",R_COLD,0,4,6,T_FROZEN,T_FROZEN,3,4.5f},{5,"b332",R_COLD,0,4,6,T_FROZEN,T_FROZEN,3,5.5f},{5,"b423",R_COLD,0,5,7,T_FROZEN,T_FROZEN,3,6.5f},{5,"b333",R_COLD,0,6,7,T_FROZEN,T_FROZEN,4,7.5f},{5,"o434",R_COLD,0,7,9,T_FROZEN,T_FROZEN,4,8.5f},{5,"b424",R_COLD | R_UP,0,6,9,T_FROZEN | T_UP,T_FROZEN,3,9},{5,"b433",R_COLD | R_RAW,0,7,9,T_FROZEN | T_MEAT | T_FRESH,T_FROZEN,3,10},{5,"b353",R_COLD,0,8,11,T_FROZEN,T_FROZEN,4,11},{5,"b434",R_COLD | R_FRAG,2,8,11,T_FROZEN | T_FRAG,T_FROZEN,4,12},{5,"b444",R_COLD | R_RAW | R_UP,0,11,14,T_FROZEN | T_MEAT | T_FRESH | T_UP,T_FROZEN,4,13.5f},
    {6,"b322+b222",0,0,4,6,0,0,0,5},{6,"b322+b322",0,0,5,7,0,0,0,6},{6,"s333+b222",0,0,5,7,0,0,0,7},{6,"b323+b323",0,0,7,9,0,0,0,8.5f},{6,"b323+b323",R_LIMIT,0,7,9,0,0,0,9},{6,"s333+s333",R_LIMIT,0,7,9,0,0,0,10},{6,"b222+b322+b323",0,0,8,10,0,0,0,10.5f},{6,"b333+b323",R_RAW,0,9,11,T_MEAT | T_FRESH,T_MEAT,2,11.5f},{6,"b323+b323+b323",R_LIMIT,0,11,14,0,0,0,12.5f},{6,"b333+b333",R_COLD | R_LIMIT,0,11,14,T_FROZEN,T_FROZEN,4,13.5f},
    {7,"b323",R_LEVEL,0,4,5,0,0,0,5},{7,"b322+b322",R_EVEN,0,5,7,0,0,0,6},{7,"b333",R_LEVEL,0,5,7,0,0,0,7.5f},{7,"b323+b323",R_EVEN,0,7,9,0,0,0,9},{7,"b433",R_LEVEL,0,6,9,0,0,0,9.5f},{7,"o434",R_LEVEL | R_UP,0,7,9,T_UP,T_UP,2,10.5f},{7,"s333+s333",R_EVEN,0,7,9,0,0,0,11},{7,"b323+b323+b323",R_EVEN,0,11,14,0,0,0,12.5f},{7,"b434",R_LEVEL | R_COLD,0,8,11,T_FROZEN,T_FROZEN,3,12.5f},{7,"b333+b333",R_EVEN | R_RAW,0,11,14,T_MEAT | T_FRESH,T_MEAT,2,14},
    {8,"w533",R_RAW,0,5,7,T_MEAT | T_FRESH,T_MEAT,1,7},{8,"p535",R_FRAG,1,7,9,T_FRAG,T_FRAG,2,8.5f},{8,"a533",R_COLD,0,6,9,T_FROZEN,T_FROZEN,3,9},{8,"h434",R_UP | R_GLASS,0,7,9,T_UP | T_GLASS,T_GLASS,2,10},{8,"r434",R_RAW,0,7,10,T_MEAT | T_FRESH,T_MEAT,2,10.5f},{8,"v535",R_LEVEL,0,7,9,0,0,0,11},{8,"d444",R_COLD,0,10,13,T_FROZEN,T_FROZEN,4,12},{8,"l434",R_KEEP,0,8,11,T_CLEAN | T_MEAT | T_FRESH,T_CLEAN,1,12.5f},{8,"p535+v535",R_LIMIT,0,13,17,0,0,0,13.5f},{8,"o545",R_CARE | R_RAW,2,15,19,T_FRAG | T_UP | T_MEAT | T_FRESH,T_FRAG,3,14},
    {9,"b333+b333",R_CARE | R_RAW | R_LIMIT,1,11,14,T_FRAG | T_UP | T_MEAT | T_FRESH,T_FRAG,2,11},{9,"b433+b323",R_KEEP | R_LIMIT,0,11,14,T_CLEAN | T_MEAT | T_FRESH,T_CLEAN,2,12},{9,"b333+b333",R_COLD | R_RAW | R_EVEN,0,11,14,T_FROZEN | T_MEAT | T_FRESH,T_FROZEN,3,12.5f},{9,"d444",R_LEVEL | R_CARE,2,10,13,T_FRAG | T_UP,T_FRAG,3,13},{9,"b433+b433",R_RAW | R_COLD | R_LIMIT,0,14,18,T_FROZEN | T_MEAT | T_FRESH,T_FROZEN,4,13.5f},{9,"s333+b333+s333",R_GLASS | R_CLEAN | R_LIMIT,0,13,17,T_GLASS | T_CLEAN,T_GLASS,3,14},{9,"p535+b433",R_COLD | R_FRAG | R_LIMIT,2,14,18,T_FROZEN | T_FRAG,T_FRAG,3,14},{9,"b333+b333+b333",R_RAW | R_FRAG | R_EVEN,3,16,20,T_FRAG | T_UP | T_MEAT | T_FRESH,T_FRAG,3,14.5f},{9,"b545",R_RAW | R_COLD | R_LEVEL,1,19,25,T_FROZEN | T_MEAT | T_FRESH,T_FROZEN,3,15},{9,"b444+b434",R_KEEP | R_COLD | R_CARE | R_GLASS | R_LIMIT,2,21,27,T_FROZEN | T_MEAT | T_FRESH | T_CLEAN | T_FRAG | T_UP | T_GLASS,T_FRAG,3,15},
};

struct Gen {
    Rng r; const Spec* sp; Geo g; std::vector<Place> cur; std::vector<int> own; int cnt[G_N]; int steps, lim, slack, ones; float wt[G_N]; bool flat;
    bool fits(const Place& p) const { for (I3 c : SH.s[p.g][p.o].c) { int i = g.at(p.bag, p.x + c.x, p.y + c.y, p.z + c.z); if (i < 0 || own[i] != -1) return false; } return true; }
    bool okNow() const { Level t; t.rules = sp->rules & (R_FRAG | R_RAW | R_GLASS | R_CLEAN | R_UP); Report q = check(g, t, cur); return !q.crush && !q.touch; }
    bool rec(int freeN) {
        if (freeN <= slack) return (int)cur.size() >= sp->lo; if ((int)cur.size() >= sp->hi || ++steps > lim) return false; static const int D[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
        int best = -1; float bs = 1e9f; for (int k = 0; k < g.n; k++) if (own[k] == -1) { float s = r.f() * 0.9f; I3 q = g.pos[k]; for (auto& d : D) { int j = g.at(g.bagOf[k], q.x + d[0], q.y + d[1], q.z + d[2]); s += j >= 0 && own[j] == -1; } if (s < bs) { bs = s; best = k; } }
        // lean toward pieces about as big as the room left per piece asks for, or it runs out of pieces before it runs out of room
        float req = (float)(freeN - slack) / tmax(1, sp->hi - (int)cur.size()), now[G_N], tot = 0; for (int i = 0; i < G_N; i++) { float z = (float)ITEMS[i].c.size(); now[i] = cnt[i] >= (z > 5 ? 1 : 2) || z > freeN ? 0 : wt[i] * (z < req * 0.95f ? powf(z / req, 3.0f) : 1); tot += now[i]; } if (tot <= 0 || req > 7) return false;
        I3 q = g.pos[best]; int b = g.bagOf[best], tried = 0; for (int a = 0; a < 90 && tried < 5; a++) {
            float x = r.f() * tot; int it = 0; for (int i = 0; i < G_N; i++) { float w = now[i]; if (w <= 0) continue; it = i; if ((x -= w) <= 0) break; } if ((int)ITEMS[it].c.size() > freeN) continue; if (ITEMS[it].c.size() == 1 && ones >= 1) continue;
            const auto& tu = SH.turns(it, sp->rules); int o = tu[r.i((int)tu.size())]; const Shape& s = SH.s[it][o]; if (flat && s.sz.z > 1) continue; I3 c = s.c[r.i((int)s.c.size())]; Place p = { it, b, o, q.x - c.x, q.y - c.y, q.z - c.z }; if (!fits(p)) continue; tried++;
            cur.push_back(p); cnt[it]++; ones += s.c.size() == 1; for (I3 e : s.c) own[g.at(b, p.x + e.x, p.y + e.y, p.z + e.z)] = it; bool ok = okNow() && rec(freeN - (int)s.c.size()); if (ok) return true; for (I3 e : s.c) own[g.at(b, p.x + e.x, p.y + e.y, p.z + e.z)] = -1; ones -= s.c.size() == 1; cnt[it]--; cur.pop_back(); if (steps > lim) return false; }
        return false;
    }
    bool make(const Spec& s, Level& out) {
        sp = &s; g.build(parseBags(s.bags)); own.assign(g.n, -1); cur.clear(); memset(cnt, 0, sizeof cnt); steps = ones = 0; lim = 1500 + tmax(0, g.n - 50) * 60; slack = s.slack; flat = true; for (const BagSpec& b : g.bags) if (b.Z > 1) flat = false;
        for (int i = 0; i < G_N; i++) { size_t n = ITEMS[i].c.size(); wt[i] = n == 1 ? 0.35f : n == 2 ? 0.6f : n < 6 ? 1.0f : 0.55f; if (s.want & ITEMS[i].tags) wt[i] *= 2.6f; if (flat) { bool f = false; for (int o : SH.uniq[i]) f |= SH.s[i][o].sz.z == 1; if (!f) wt[i] = 0; } if ((s.rules & (R_EVEN | R_LEVEL | R_LIMIT)) && ITEMS[i].lb >= 5) wt[i] *= 2; if (g.n > 90 && n > 5) wt[i] *= 1.6f; wt[i] *= r.f(0.35f, 1.65f); }
        if (!rec(g.n)) return false; out = Level(); out.ch = s.ch; out.bags = g.bags; out.rules = s.rules; out.it = cur; int k = 0; for (const Place& p : cur) k += (ITEMS[p.g].tags & s.need) != 0; if (k < s.needN) return false;
        auto have = [&](int m) { int c = 0; for (const Place& p : cur) c += (ITEMS[p.g].tags & m) != 0; return c; }; if ((s.rules & R_UP) && !have(T_UP)) return false; if ((s.rules & R_FRAG) && !have(T_FRAG)) return false; if ((s.rules & R_GLASS) && have(T_GLASS) < 2) return false; if ((s.rules & R_RAW) && (!have(T_MEAT) || !have(T_FRESH))) return false; if ((s.rules & R_CLEAN) && (!have(T_CLEAN) || !have(T_MEAT | T_FRESH))) return false; if ((s.rules & R_COLD) && have(T_FROZEN) < 2) return false;
        Level t = out; t.rules &= ~(R_EVEN | R_LEVEL | R_LIMIT); Report q = check(g, t, cur); if (!q.ok) return false; out.tol = s.rules & R_LEVEL ? 8 : g.bags.size() > 2 ? 1 : 0; int hi = 0; for (int w : q.w) hi = tmax(hi, w); out.limit = hi; if (s.rules & R_LIMIT) { int tot = 0; for (int w : q.w) tot += w; if (hi * (int)g.bags.size() > tot * 1.35f + 3) return false; } return check(g, out, cur).ok;
    }
};
static float lg2(float x) { return logf(tmax(1.0f, x)) / logf(2.0f); }
// how far a level is from what was asked; lower is better. A rule that rules nothing out is a wasted rule.
static float judge(Level& L, const Spec& s, long bud, int maxS) { int s1 = 0; L.score = rate(L, s.rules, bud, maxS, &s1); float d = fabsf(lg2((float)L.score) - tmin(s.target, lg2((float)bud) - 0.2f)); if (s.rules) { int r0 = rate(L, 0, bud / 2, maxS); float gain = lg2((float)L.score) - lg2((float)r0); if (gain < 0.7f) d += (0.7f - gain) * 1.5f; } return d; }
static void shuffleItems(Level& L, Rng& r) { for (size_t i = L.it.size(); i > 1; i--) std::swap(L.it[i - 1], L.it[r.i((int)i)]); }

static std::string packLevel(const Level& L) { std::string s; for (size_t i = 0; i < L.bags.size(); i++) s += fmt("%s%c%d%d%d", i ? "+" : "", L.bags[i].k, L.bags[i].X, L.bags[i].Y, L.bags[i].Z); s += fmt("|%d,%d,%d,%d,%d|", L.ch, L.rules, L.limit, L.tol, L.score); for (const Place& p : L.it) s += fmt("%d,%d,%d,%d,%d,%d;", p.g, p.bag, p.o, p.x, p.y, p.z); return s; }
static bool unpackLevel(const char* s, Level& L) { L = Level(); std::string b; while (*s && *s != '|') b += *s++; if (*s++ != '|') return false; L.bags = parseBags(b.c_str()); if (sscanf(s, "%d,%d,%d,%d,%d", &L.ch, &L.rules, &L.limit, &L.tol, &L.score) != 5) return false; s = strchr(s, '|'); if (!s) return false; s++; Place p; int n; while (sscanf(s, "%d,%d,%d,%d,%d,%d;%n", &p.g, &p.bag, &p.o, &p.x, &p.y, &p.z, &n) == 6) { L.it.push_back(p); s += n; } return !L.it.empty(); }
