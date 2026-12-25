// gen.cpp - looks for islands. Each slot has a wish list; the search starts from random blocks, keeps changing one thing at a time
// and holds on to whatever the solver likes better. An island that can be solved without its slot's rules is thrown out.
#define NOMINMAX
#include <windows.h>
#include "levels.h"
#include <thread>
#include <mutex>
#include <memory>
void logf_(const char*, ...) {}
void fatal(const char* m, ...) { puts(m); exit(1); }

static const int G = 12;
struct Spec { int slot, crates, mirrors, splits, emits, recvs, pads; const char* mats; int need[4]; float target; int parcels = 0, longs = 0, rails = 0, gates = 0; };
// mats: what the extra boxes may be made of. need: rules it has to be impossible without (OFF_FENCE: clearly shorter without)
// rails: fences to start with. gates: how many colors of gates
static const int X = OFF_LONG, C_ = OFF_CRATE, F_ = OFF_FENCE, S_ = OFF_POWER, W_ = OFF_IWRAP, K_ = OFF_STACK, R_ = OFF_RIDE;
static const int BIG = 80;   // from this slot on (the Sorting Yard) they are long, and about crates on crates
static const Spec SPECS[] = {
    { 2, 1, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_PWRAP }, 14 }, { 3, 1, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_IWRAP }, 19 }, { 4, 2, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_IWRAP }, 24 }, { 5, 2, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_IWRAP }, 36 },
    { 8, 0, 0, 0, 0, 0, 0, "==#", { OFF_GLIDE, OFF_JUMP }, 14 }, { 9, 1, 0, 0, 0, 0, 0, "==#", { OFF_PUSH, OFF_GLIDE }, 18 }, { 10, 1, 0, 0, 0, 0, 0, "==#", { OFF_PUSH, OFF_GLIDE, OFF_JUMP }, 26 }, { 11, 2, 0, 0, 0, 0, 0, "==#", { OFF_PUSH, OFF_GLIDE, OFF_JUMP }, 34 },
    { 13, 1, 1, 0, 1, 1, 0, "#1", { OFF_POWER, OFF_MIRROR }, 18 }, { 14, 0, 2, 0, 1, 1, 0, "#1", { OFF_POWER, OFF_MIRROR }, 23 }, { 15, 0, 1, 0, 1, 1, 0, "#1#", { OFF_POWER, OFF_MIRROR, OFF_IWRAP }, 25 }, { 16, 1, 1, 0, 1, 1, 0, "#1=", { OFF_POWER, OFF_MIRROR, OFF_PUSH }, 28 }, { 17, 0, 2, 0, 1, 1, 0, "#1a", { OFF_POWER, OFF_MIRROR, OFF_IWRAP }, 36 },
    { 19, 1, 0, 0, 0, 0, 1, "#1", { OFF_POWER, OFF_PUSH, OFF_IWRAP }, 20 }, { 20, 2, 0, 0, 0, 0, 1, "#1a", { OFF_POWER, OFF_PUSH }, 25 }, { 21, 2, 0, 0, 0, 0, 2, "#12", { OFF_POWER, OFF_PUSH }, 28 }, { 22, 1, 0, 0, 0, 0, 2, "#a1=", { OFF_POWER, OFF_PUSH }, 30 }, { 23, 2, 0, 0, 0, 0, 2, "#1b=", { OFF_POWER, OFF_PUSH, OFF_IWRAP }, 38 },
    { 25, 1, 0, 0, 0, 0, 1, "#A=", { OFF_PUSH, OFF_GRAV }, 20 }, { 26, 1, 0, 0, 0, 0, 1, "#D=", { OFF_PUSH, OFF_POWER }, 25 }, { 27, 0, 1, 0, 1, 1, 0, "#A=", { OFF_MIRROR, OFF_GRAV }, 28 }, { 28, 2, 0, 0, 0, 0, 1, "#AD", { OFF_PUSH, OFF_POWER }, 32 }, { 29, 1, 1, 0, 1, 1, 0, "#AD=", { OFF_MIRROR, OFF_POWER }, 38 },
    { 30, 0, 0, 1, 1, 2, 0, "#1", { OFF_SPLIT, OFF_POWER, OFF_PUSH }, 20 }, { 31, 1, 0, 1, 1, 2, 0, "#1=", { OFF_SPLIT, OFF_POWER, OFF_PUSH }, 27 }, { 32, 0, 1, 1, 1, 2, 0, "#1a", { OFF_SPLIT, OFF_POWER, OFF_MIRROR }, 32 }, { 33, 1, 1, 0, 1, 1, 1, "#12=", { OFF_POWER, OFF_MIRROR, OFF_PUSH }, 34 }, { 34, 0, 1, 1, 1, 2, 0, "#A1=", { OFF_SPLIT, OFF_POWER, OFF_MIRROR }, 38 }, { 35, 1, 1, 0, 1, 1, 1, "#A2=", { OFF_POWER, OFF_MIRROR, OFF_GLIDE }, 40 },
    { 36, 0, 1, 1, 1, 2, 0, "#1A=", { OFF_SPLIT, OFF_POWER, OFF_MIRROR, OFF_IWRAP }, 46 },
    // the first area. After the target: parcels, long crates, fences, gates
    { 38, 1, 0, 0, 0, 0, 0, "#", { C_, F_ }, 12, 0, 0, 1, 0 }, { 39, 0, 0, 0, 0, 0, 0, "##", { OFF_PWRAP, F_ }, 13, 0, 0, 2, 0 }, { 40, 1, 0, 0, 0, 0, 0, "##", { C_, F_ }, 17, 0, 0, 1, 0 }, { 41, 1, 0, 0, 0, 0, 0, "##", { C_, F_, W_ }, 21, 0, 0, 2, 0 }, { 42, 2, 0, 0, 0, 0, 0, "##", { C_, F_ }, 23, 0, 0, 1, 0 },
    { 43, 2, 0, 0, 0, 0, 0, "##", { C_, F_ }, 27, 0, 0, 2, 0 }, { 44, 1, 0, 0, 0, 0, 0, "##", { C_, F_, W_ }, 25, 0, 0, 2, 0 }, { 45, 2, 0, 0, 0, 0, 0, "##", { C_, F_, W_ }, 32, 0, 0, 2, 0 }, { 46, 2, 0, 0, 0, 0, 0, "##", { C_, F_ }, 37, 0, 0, 3, 0 },
    { 48, 0, 0, 0, 0, 0, 0, "#", { W_ }, 13, 1 }, { 49, 0, 0, 0, 0, 0, 0, "##", { W_ }, 18, 1 }, { 50, 1, 0, 0, 0, 0, 0, "##", { C_ }, 19, 1 }, { 51, 1, 0, 0, 0, 0, 0, "##", { C_ }, 23, 1 }, { 52, 1, 0, 0, 0, 0, 0, "##", { C_, W_ }, 26, 1 },
    { 53, 1, 0, 0, 0, 0, 0, "##", { C_, W_ }, 29, 1 }, { 54, 2, 0, 0, 0, 0, 0, "##", { C_ }, 30, 1 }, { 55, 1, 0, 0, 0, 0, 0, "##", { C_ }, 32, 1 }, { 56, 2, 0, 0, 0, 0, 0, "##", { C_, W_ }, 36, 1 }, { 57, 2, 0, 0, 0, 0, 0, "##", { C_, W_ }, 42, 1 },
    { 59, 0, 0, 0, 0, 0, 0, "#", { X }, 12, 0, 1 }, { 60, 0, 0, 0, 0, 0, 0, "##", { X, W_ }, 17, 0, 1 }, { 61, 1, 0, 0, 0, 0, 0, "##", { X, C_ }, 20, 0, 1 }, { 62, 0, 0, 0, 0, 0, 0, "##", { X, F_ }, 22, 0, 1, 1, 0 }, { 63, 0, 0, 0, 0, 0, 0, "##", { X }, 25, 0, 2 },
    { 64, 1, 0, 0, 0, 0, 0, "##", { X, C_, W_ }, 28, 0, 1 }, { 65, 1, 0, 0, 0, 0, 0, "##", { X, F_ }, 30, 0, 1, 1, 0 }, { 66, 0, 0, 0, 0, 0, 0, "##", { X, F_ }, 32, 0, 2, 1, 0 }, { 67, 1, 0, 0, 0, 0, 0, "##", { X, C_ }, 36, 0, 2 }, { 68, 1, 0, 0, 0, 0, 0, "##", { X, W_ }, 42, 0, 2, 1, 0 },
    { 70, 1, 0, 0, 0, 0, 1, "#", { S_, C_ }, 14, 0, 0, 1, 1 }, { 71, 1, 0, 0, 0, 0, 1, "#", { S_, C_ }, 18, 0, 0, 1, 1 }, { 72, 1, 0, 0, 0, 0, 1, "##", { S_, C_, W_ }, 20, 0, 0, 1, 1 }, { 73, 2, 0, 0, 0, 0, 1, "##", { S_, C_ }, 24, 0, 0, 1, 1 }, { 74, 2, 0, 0, 0, 0, 2, "#", { S_, C_ }, 26, 0, 0, 1, 1 },
    { 75, 2, 0, 0, 0, 0, 2, "#", { S_, C_ }, 30, 0, 0, 2, 2 }, { 76, 1, 0, 0, 0, 0, 1, "##", { S_, C_ }, 28, 0, 0, 2, 1 }, { 77, 2, 0, 0, 0, 0, 2, "##", { S_, C_, W_ }, 32, 0, 0, 1, 1 }, { 78, 2, 0, 0, 0, 0, 2, "##", { S_, C_ }, 36, 0, 0, 2, 2 }, { 79, 2, 0, 0, 0, 0, 3, "##", { S_, C_ }, 42, 0, 0, 2, 2 },
    { 80, 1, 0, 0, 0, 0, 0, "##", { R_, C_ }, 26, 1 }, { 81, 2, 0, 0, 0, 0, 0, "##", { K_, F_ }, 40, 0, 0, 1, 0 }, { 82, 1, 0, 0, 0, 0, 0, "##", { K_, F_ }, 44, 1, 0, 1, 0 }, { 83, 1, 0, 0, 0, 0, 0, "##", { K_, X }, 48, 0, 1 }, { 84, 2, 0, 0, 0, 0, 0, "##", { K_, C_ }, 53, 1 },
    { 85, 0, 0, 0, 0, 0, 0, "##", { K_, X }, 50, 1, 1 }, { 86, 2, 0, 0, 0, 0, 0, "##", { K_, X }, 60, 0, 1 }, { 87, 2, 0, 0, 0, 0, 1, "##", { K_, S_ }, 60, 0, 0, 1, 1 }, { 88, 3, 0, 0, 0, 0, 0, "##", { K_, R_ }, 66 }, { 89, 1, 0, 0, 0, 0, 0, "##", { K_, X }, 70, 1, 1 },
    { 90, 1, 0, 0, 0, 0, 1, "##", { K_, S_, X }, 68, 0, 1, 1, 1 }, { 91, 2, 0, 0, 0, 0, 0, "##", { K_, F_ }, 75, 1, 0, 1, 0 }, { 92, 1, 0, 0, 0, 0, 0, "##", { K_, X, F_ }, 78, 1, 1, 1, 0 }, { 93, 2, 0, 0, 0, 0, 1, "##", { K_, S_, X }, 80, 0, 1, 1, 1 }, { 94, 1, 0, 0, 0, 0, 1, "##", { K_, S_, X }, 85, 1, 1, 1, 1 },
};
static const int NSPEC = sizeof SPECS / sizeof *SPECS;
static int kids(int slot) { int n = 0; for (int i = NTUT + 1; i < NISL; i++) n += parentOf(i) == slot + NTUT; return n; }

struct Op { char ch; int lo[3], hi[3]; };
struct Thing { int k, c, u, d; };   // as in Hand, plus 6 laser (d: way) and 7 eye (d: channel)
struct Rail { int a, k, lo[3], hi[3], v; };
struct Gen { std::vector<Op> ops; std::vector<Thing> th; std::vector<Rail> rl; };
struct Rng { u32 s; int operator()(int n) { return (int)(rnd32(s) >> 4) % n; } };
static bool laser(int k) { return k == 6 || k == 7; }

static void vox(const Gen& g, Island& L) { L.n[0] = L.n[1] = L.n[2] = G; memset(L.t, 0, G * G * G); memset(L.arg, 0, G * G * G); memset(L.fe, 0, G * G * G * sizeof(u16)); for (const Op& o : g.ops) for (int z = o.lo[2]; z <= o.hi[2]; z++) for (int y = o.lo[1]; y <= o.hi[1]; y++) for (int x = o.lo[0]; x <= o.hi[0]; x++) { const int c = L.at(x, y, z); tileOf(o.ch, L.t[c], L.arg[c]); } }
static bool build(const Gen& g, Island& L) {
    L.pads.clear(); L.exits.clear(); L.s0 = State(); vox(g, L); bool taken[G * G * G] = {};
    for (const Thing& t : g.th) if (laser(t.k)) { if (L.t[t.c] == T_EMPTY || L.t[t.c] >= T_BRIDGE) return false; const int o = L.nb(t.c, t.k == 6 ? t.d : t.u); if (o < 0 || L.t[o]) return false; L.t[t.c] = t.k == 6 ? T_EMIT : T_RECV; L.arg[t.c] = (u8)t.d; }
    for (const Thing& t : g.th) if (!laser(t.k)) {
        if (L.t[t.c] || taken[t.c]) return false; const int f = L.nb(t.c, opp(t.u)); if (f < 0) return false; const u8 ft = L.t[f]; bool top = false; if (t.k == 2 || t.k == 8) for (int i = 0; i < L.s0.n; i++) top |= L.on(L.s0.it[i], f) && L.s0.it[i].u == t.u; /* it may start out on top of another one */ if (!top) if (t.k < 2 || t.k > 7 ? ft != T_ROCK : ft == T_EMPTY || ft == T_BRIDGE || ft == T_DOOR || ft >= T_EMIT) return false;
        const Spot s = { (u16)t.c, (u8)t.u, (u8)t.d }; if (t.k != 5) taken[t.c] = true; if (t.k == 0) L.start = s; else if (t.k == 1) L.mat = s; else if (t.k == 5) L.pads.push_back(s); else L.s0.it[L.s0.n++] = cargo(t.k, t.c, t.u, t.d);
        // a long crate lies flat on the ground to begin with, all of it
        if (t.k == 9) { const int c2 = L.nb(t.c, t.d); if (c2 < 0 || (t.d >> 1) == (t.u >> 1) || L.t[c2] || taken[c2]) return false; const int f2 = L.nb(c2, opp(t.u)); if (f2 < 0 || L.t[f2] != T_ROCK) return false; taken[c2] = true; }
    }
    for (const Spot& a : L.pads) { if (a.c == L.mat.c || a.c == L.start.c) return false; for (const Spot& b : L.pads) if (&a != &b && a.c == b.c) return false; }
    for (int p = 0; p < 2; p++) for (const Rail& r : g.rl) if ((r.v >= F_GATE) == (p == 1) && !railPlane(L, r.a, r.k, r.lo, r.hi, r.v, p == 1)) return false;   // a fence that stands nowhere doesn't count
    for (const Item& m : { L.s0.it[0], L.s0.it[1], L.s0.it[2], L.s0.it[3] }) if (m.l && L.railed(m.c, m.l - 1)) return false;
    L.s0.c = L.start.c; L.s0.u = L.start.u; L.index(); if (!corridor(L, L.start.c, L.start.u, L.start.d)) return false; for (int i = 0; i < L.s0.n; i++) if (L.s0.it[i].l && L.railed(L.s0.it[i].c, L.s0.it[i].l - 1)) return false;
    bool used[NCH] = {}, have[NCH] = {}; for (const Spot& p : L.pads) have[p.d] = true; for (const Spot& p : L.recv) have[p.d] = true; for (int c = 0; c < G * G * G; c++) { if (L.t[c] >= T_BRIDGE && L.t[c] <= T_ANTI) used[L.arg[c]] = true; for (int a = 0; a < 3; a++) if (const int v = L.fence(c, a)) if (v >= F_GATE) used[v - F_GATE] = true; } for (int i = 0; i < NCH; i++) if (used[i] != have[i]) return false; return true;
}
static Op randOp(Rng& r, const char* mats) {
    Op o; o.ch = mats[r((int)strlen(mats))]; int big = 5; if (strchr("123abc", o.ch)) big = 1; for (int a = 0; a < 3; a++) { int w = 1 + r(big); if (big == 1 && r(3) == 0) w = 1 + r(4); if (r(3) == 0) w = 1; o.lo[a] = 1 + r(G - 2); o.hi[a] = tmin(G - 2, o.lo[a] + w - 1); }
    if (r(7) == 0) o.ch = '.'; return o;
}
static bool surface(Rng& r, const Island& L, int& c, int& u, bool rock) { for (int i = 0; i < 80; i++) { c = r(G * G * G); if (L.t[c]) continue; u = r(6); const int f = L.nb(c, opp(u)); if (f >= 0 && (rock ? L.t[f] == T_ROCK : L.t[f] != T_EMPTY)) return true; } return false; }
static bool place(Rng& r, const Island& L, Thing& t) {
    if (laser(t.k)) { int c, u; if (!surface(r, L, c, u, false)) return false; t.c = L.nb(c, opp(u)); t.u = u; if (t.k == 6) t.d = u; return true; }
    if (!surface(r, L, t.c, t.u, t.k < 2 || t.k > 7)) return false; if (t.k == 0) { int ds[6], n = 0; for (int d = 0; d < 6; d++) if (corridor(L, t.c, t.u, d)) ds[n++] = d; if (!n) return false; t.d = ds[r(n)]; } if (t.k == 3 || t.k == 4) t.d = r(6); if (t.k == 9) do t.d = r(3) * 2; while ((t.d >> 1) == (t.u >> 1)); return true;
}
// a fence: right round the rock, along one side of it, or a few cells. A gate: a cell or two of a fence that is there
static bool randRail(Rng& r, const Gen& g, Island& L, int v, Rail& o) {
    o.v = v; if (v < F_GATE) { int c, u, p[3]; if (!surface(r, L, c, u, true)) return false; L.xyz(c, p); o.a = r(3); if (o.a == u >> 1) o.a = (o.a + 1) % 3; o.k = p[o.a] + r(2); const int kind = r(3); for (int a = 0; a < 3; a++) { o.lo[a] = 0; o.hi[a] = G - 1; if (kind) { const int w = kind == 1 && a != u >> 1 ? 3 : 1; o.lo[a] = p[a] - r(w + 1); o.hi[a] = p[a] + r(w + 1); if (a == u >> 1) { o.lo[a] = o.hi[a] = p[a]; if (u & 1) { o.lo[a]++; o.hi[a]++; } } } } return true; }
    memset(L.fe, 0, sizeof(u16) * G * G * G); for (const Rail& q : g.rl) if (q.v < F_GATE) railPlane(L, q.a, q.k, q.lo, q.hi, q.v, false); int c = 0, a = 0, tries = 0; do { c = r(G * G * G); a = r(3); } while (L.fence(c, a) != F_FENCE && ++tries < 4000); if (L.fence(c, a) != F_FENCE) return false; int p[3]; L.xyz(c, p); const int s = 1 + r(2);
    for (int j = 0; j < 2; j++) { const int pa = (a + (j ? 3 - s : s)) % 3; for (const Rail& q : g.rl) if (q.v < F_GATE && q.a == pa && q.k == p[pa]) { o.a = pa; o.k = q.k; for (int i = 0; i < 3; i++) o.lo[i] = o.hi[i] = p[i]; const int th = 3 - a - pa; o.hi[th] = p[th] - 1; o.lo[th] = p[th]; if (r(3) == 0) o.hi[a]++; return true; } } return false;
}
static bool fresh(Rng& r, const Spec& sp, Gen& g, Island& L) {
    g = Gen(); const int n = 2 + r(3); for (int i = 0; i < n; i++) { Op o = randOp(r, "#"); o.ch = '#'; g.ops.push_back(o); } for (const char* m = sp.mats; *m; m++) { char one[2] = { *m, 0 }; Op o = randOp(r, one); if (o.ch == '.') o.ch = *m; g.ops.push_back(o); } vox(g, L); L.s0 = State(); int ch = 0, nch = 0;
    for (const char* m = sp.mats; *m; m++) if (strchr("123", *m)) nch = tmax(nch, *m - '0'); else if (strchr("abc", *m)) nch = tmax(nch, *m - 'a' + 1); else if (strchr("ABC", *m)) nch = tmax(nch, *m - 'A' + 1); else if (strchr("DEF", *m)) nch = tmax(nch, *m - 'D' + 1);
    auto add = [&](int k, int cnt) { for (int i = 0; i < cnt; i++) { Thing t = { k, 0, 0, 0 }; if (k == 5 || k == 7) t.d = nch ? ch++ % nch : 0; if (!place(r, L, t)) return false; g.th.push_back(t); } return true; };
    if (!(add(6, sp.emits) && add(7, sp.recvs) && add(0, 1) && add(1, 1) && add(2, sp.crates) && add(3, sp.mirrors) && add(4, sp.splits) && add(5, sp.pads) && add(8, sp.parcels) && add(9, sp.longs))) return false;
    for (int i = 0; i < sp.rails; i++) { Rail o; if (!randRail(r, g, L, F_FENCE, o)) return false; g.rl.push_back(o); } return true;
}
// A start for the streets with gates: rocks in a row, a fence right round each join, a gate in every fence. All cargo and the plates are on this side of the first one
static bool yard(Rng& r, const Spec& sp, Gen& g, Island& L) {
    g = Gen(); const int w = 3 + r(3), h = 1 + r(3), y0 = 3 + r(4), x0 = 2 + r(3), z1 = 5 + r(2), thin = r(2); auto op = [&](int ax, int ay, int az, int bx, int by, int bz) { Op o = { '#', { ax, ay, az }, { tmin(G - 2, bx), tmin(G - 2, by), tmin(G - 2, bz) } }; g.ops.push_back(o); }; op(x0, y0, 1, x0 + w - 1, y0 + h - 1, z1); int cut[3], nc = 0;
    int z = z1; for (int i = 0; i < sp.gates; i++) { const int l = i + 1 < sp.gates ? 2 : 2 + r(3), nw = thin ? 1 + r(2) : w, x = x0 + r(w - tmin(w, nw) + 1); cut[nc++] = z + 1; if (z + l > G - 2) return false; op(x, y0 + r(h), z + 1, x + nw - 1, y0 + h - 1, z + l); z += l; }
    for (int i = 0; i < nc; i++) { Rail f = { 2, cut[i], { 0, 0, 0 }, { G - 1, G - 1, G - 1 }, F_FENCE }; g.rl.push_back(f); } for (int i = nc; i < sp.rails; i++) { vox(g, L); Rail f; if (!randRail(r, g, L, F_FENCE, f)) return false; g.rl.push_back(f); }
    vox(g, L); L.s0 = State(); L.pads.clear(); for (int i = 0; i < nc; i++) { bool ok = false; Rail q; for (int t = 0; t < 60 && !ok; t++) ok = randRail(r, g, L, F_GATE + i, q) && q.a == 2 && q.k == cut[i]; if (!ok) return false; g.rl.push_back(q); }
    vox(g, L); int ch = 0; auto add = [&](int k, int cnt, int zlo, int zhi) { for (int i = 0; i < cnt; i++) { bool ok = false; for (int t = 0; t < 60 && !ok; t++) { Thing q = { k, 0, 0, 0 }; if (!place(r, L, q)) continue; int p[3]; L.xyz(q.c, p); if (p[2] < zlo || p[2] > zhi) continue; if (k == 5) q.d = ch++ % sp.gates; g.th.push_back(q); ok = true; } if (!ok) return false; } return true; };
    const int c0 = cut[0] - 1; return add(0, 1, 0, c0) && add(2, sp.crates, 1, c0) && add(8, sp.parcels, 1, c0) && add(9, sp.longs, 1, c0) && add(5, sp.pads, 1, c0) && add(1, 1, cut[nc - 1], G - 1);
}
// A better start for islands with wiring: two or three rocks in a row, joined only by something that has to be switched on, and a laser course
// on the first one. The cargo that completes the course is then moved aside.
static bool course(Rng& r, const Spec& sp, Gen& g, Island& L) {
    g = Gen(); auto op = [&](char ch, int x0, int y0, int z0, int x1, int y1, int z1) { Op o = { ch, { x0, y0, z0 }, { x1, y1, z1 } }; for (int a = 0; a < 3; a++) if (o.lo[a] < 1 || o.hi[a] > G - 2) return false; g.ops.push_back(o); return true; }; auto cell = [](int x, int y, int z) { return (z * G + y) * G + x; };
    int nch = 0; char join[NCH] = {}; for (const char* m = sp.mats; *m; m++) { const char* k = "123ABCDEF"; const char* q = strchr(k, *m); if (!q) continue; const int c = (int)(q - k) % 3; nch = tmax(nch, c + 1); if (!join[c] || r(2)) join[c] = *m; } if (!nch) return false; for (int i = 0; i < nch; i++) if (!join[i]) return false;
    const int y = 3 + r(4), w = 4 + r(nch > 1 ? 1 : 2), d = 4 + r(2), z0 = 2 + r(3), ax = w; if (!op('#', 1, y - r(2), z0, ax, y, z0 + d - 1)) return false; int x = ax, z = z0 + r(d); int bx0 = 0, bz0 = 0, bz1 = 0;
    for (int i = 0; i < nch; i++) { // the joins
        const char j = join[i]; const int len_ = nch > 1 ? 1 + r(1) : 1 + r(3); if (j <= '3') { if (!op(j, x + 1, y, z, x + len_, y, z)) return false; x += len_; bz0 = z - r(2); bz1 = z + r(2); }
        else if (j <= 'C') { if (!op(j, x + 1, y, z, x + 1, y, z)) return false; x += 1; const int s = z > G / 2 ? -1 : 1; if (!op('=', x, y, tmin(z + s, z + s * 1), x, y, tmax(z + s, z + s * 1))) return false; bz0 = tmin(z + s * 2, z + s * 3); bz1 = tmax(z + s * 2, z + s * 3); x -= 1; z = z + s * 2; }
        else { if (!op(j, x, y, z, x, y, z)) return false; x += 1 + r(2); bz0 = z - r(2); bz1 = z + r(2); }
        bx0 = x + 1; const int bw = i + 1 < nch ? 1 : r(2) + 1; if (!op('#', bx0, y - r(2), tmax(1, bz0), tmin(G - 2, bx0 + bw), y, tmin(G - 2, bz1))) return false; x = tmin(G - 2, bx0 + bw); z = tmax(1, bz0) + r(tmin(G - 2, bz1) - tmax(1, bz0) + 1);
    }
    std::vector<int> busy; auto inA = [&](int a, int b) { return a >= 1 && a <= ax && b >= z0 && b < z0 + d; }; auto freeA = [&](int a, int b) { return inA(a, b) && std::find(busy.begin(), busy.end(), cell(a, y + 1, b)) == busy.end(); }; int ch = 0;
    if (sp.emits) {
        static const int DR[4] = { 0, 4, 1, 5 }; int di = r(4), px = 1 + r(ax), pz = z0 + r(d); const int e0 = cell(px, y + 1, pz); if (!op('=', px, y + 1, pz, px, y + 1, pz)) return false; busy.push_back(e0); g.th.push_back({ 6, e0, DR[di], DR[di] }); int left = sp.recvs; std::vector<int> kinds; for (int i = 0; i < sp.splits; i++) kinds.push_back(4); for (int i = 0; i < sp.mirrors; i++) kinds.push_back(3); struct Aim { int k, x, z, pl; }; std::vector<Aim> aim;
        auto go = [&](int n) { for (; n > 0; n--) { px += DV[DR[di]][0]; pz += DV[DR[di]][2]; if (!freeA(px, pz)) return false; } return true; }; auto eye = [&](int X, int Z) { if (!freeA(X, Z)) return false; const int c = cell(X, y + 1, Z); busy.push_back(c); g.th.push_back({ 7, c, 2, nch ? ch++ % nch : 0 }); return op('=', X, y + 1, Z, X, y + 1, Z); };
        for (int k : kinds) { if (!go(1 + r(2))) return false; busy.push_back(cell(px, y + 1, pz)); if (k == 4 && left > 1) { const int n = 1 + r(2); if (!eye(px + DV[DR[di]][0] * n, pz + DV[DR[di]][2] * n)) return false; left--; } const int nd = (di + (r(2) ? 1 : 3)) % 4; int pl = 0; while (pl < 6 && reflect(pl, DR[di]) != DR[nd]) pl++; aim.push_back({ k, px, pz, pl }); di = nd; }
        while (left-- > 0) if (!go(1 + r(2)) || !eye(px, pz)) return false;
        for (const Aim& a : aim) { bool ok = false; for (int t = 0; t < 20 && !ok; t++) { const int X = a.x + r(5) - 2, Z = a.z + r(5) - 2; if (!freeA(X, Z)) continue; busy.push_back(cell(X, y + 1, Z)); g.th.push_back({ a.k, cell(X, y + 1, Z), 2, a.pl }); ok = true; } if (!ok) return false; }
    }
    auto drop = [&](int k, int n) { for (int i = 0; i < n; i++) { bool ok = false; for (int t = 0; t < 30 && !ok; t++) { const int X = 1 + r(ax), Z = z0 + r(d); if (!freeA(X, Z)) continue; busy.push_back(cell(X, y + 1, Z)); g.th.push_back({ k, cell(X, y + 1, Z), 2, k == 5 ? ch++ % nch : 0 }); ok = true; } if (!ok) return false; } return true; };
    if (!drop(5, sp.pads) || !drop(2, sp.crates)) return false; vox(g, L); L.s0 = State(); bool ok = false; for (int t = 0; t < 400 && !ok; t++) { int c, u; if (!surface(r, L, c, u, true)) continue; int p[3]; L.xyz(c, p); if (p[0] < bx0) continue; g.th.push_back({ 1, c, u, 0 }); ok = true; } if (!ok) return false;
    ok = false; for (int t = 0; t < 400 && !ok; t++) { int c, u; if (!surface(r, L, c, u, true)) continue; int p[3]; L.xyz(c, p); if (p[0] > ax) continue; const int o = r(6); for (int e = 0; e < 6 && !ok; e++) if (corridor(L, c, u, (o + e) % 6)) { g.th.push_back({ 0, c, u, (o + e) % 6 }); ok = true; } } return ok;
}
static void mutate(Rng& r, const Spec& sp, Gen& g, Island& L) {
    for (int k = 1 + r(3); k > 0; k--) {
        const int w = r(g.rl.empty() ? 10 : 13);
        if (w < 4) { Op& o = g.ops[r((int)g.ops.size())]; const int a = r(3); if (r(3) == 0) { const int s = r(2) ? 1 : -1; if (o.lo[a] + s >= 1 && o.hi[a] + s <= G - 2) { o.lo[a] += s; o.hi[a] += s; } } else if (r(2)) o.lo[a] = tmax(1, tmin(o.hi[a], o.lo[a] + (r(2) ? 1 : -1))); else o.hi[a] = tmin(G - 2, tmax(o.lo[a], o.hi[a] + (r(2) ? 1 : -1))); }
        else if (w == 4 && g.ops.size() < 9) { std::string m = std::string("#.") + sp.mats; g.ops.insert(g.ops.begin() + r((int)g.ops.size() + 1), randOp(r, m.c_str())); }
        else if (w == 5 && g.ops.size() > 2) g.ops.erase(g.ops.begin() + r((int)g.ops.size()));
        else if (w >= 10) { // fences: another place, a little longer or shorter, one more, one less
            const int i = r((int)g.rl.size()); Rail& o = g.rl[i]; int plain = 0; for (const Rail& q : g.rl) plain += q.v < F_GATE; const int m = r(6); vox(g, L); Rail q;
            if (m == 0) { if (randRail(r, g, L, o.v, q)) g.rl[i] = q; } else if (m == 1 && o.v < F_GATE && plain < sp.rails + 2) { if (randRail(r, g, L, F_FENCE, q)) g.rl.push_back(q); } else if (m == 2 && o.v < F_GATE && plain > 1) g.rl.erase(g.rl.begin() + i);
            else if (m == 3) o.k = tmax(1, tmin(G - 1, o.k + (r(2) ? 1 : -1))); else { const int a = r(3), s = r(2) ? 1 : -1; if (r(2)) o.lo[a] = tmax(0, tmin(o.lo[a] + s, o.hi[a] + (a != o.a))); else o.hi[a] = tmin(G - 1, tmax(o.hi[a] + s, o.lo[a] - (a != o.a))); }
        }
        else { Thing& t = g.th[r((int)g.th.size())]; vox(g, L); const Thing& o = g.th[r((int)g.th.size())]; if (sp.slot >= BIG && &o < &t && (t.k == 2 || t.k == 8) && (o.k == 2 || o.k > 7) && r(3) == 0) { const int c = L.nb(o.c, o.u); if (c >= 0) { t.c = c; t.u = o.u; } } else if (r(2) && !laser(t.k)) { const int d = r(6); int c = L.nb(t.c, d); if (c >= 0) t.c = c; if (t.k == 0) { for (int e = 0, q = r(6); e < 6; e++) if (corridor(L, t.c, t.u, (q + e) % 6)) { t.d = (q + e) % 6; break; } } } else place(r, L, t); }
    }
}
// the way it looks right after the mail came: without the parcel, if there was one
static State after(const Island& L, const Search& S, int e) { Sim q; q.L = &L; q.s = L.s0; q.power(); for (u8 d : S.path(e)) q.step(d); const int k = q.delivered(); if (k >= 0) { Item& m = q.s.it[k]; m.c = GONE; m.u = m.l = 0; } return q.s; }
struct Rate { float score = -1e9f; int moves = 0, runs = 0; size_t seen = 0; };
static Rate rate(const Island& L0, const Spec& sp, Search& S, size_t lim, float beat) {
    static thread_local Island L; L = L0; widen(L);
    // three stages: lights that can be switched on at all, then a way to the door, then a way that needs the rules
    auto lights = [&]() { if (L.recv.empty() && L.pads.empty()) return 1.0f; int best = 0; const int all = (int)(L.recv.size() + L.pads.size()); Sim q; q.L = &L; for (size_t i = 0; i < S.st.size() && i < 12000; i++) { q.s = S.st[i]; u32 lit = 0; q.power(0, &lit); int n = 0; for (size_t k = 0; k < L.recv.size(); k++) n += lit >> k & 1; for (const Spot& p : L.pads) n += q.itemAt(p.c) >= 0; best = tmax(best, n); if (best == all) break; } return best / (float)all; };
    Rate o; const int e = S.run(L, L.s0, 0, lim); if (e == 0) return o; if (e < 0) { if (beat < 0) o.score = -1000 + 60 * lights() + tmin(20.0f, log2f((float)S.st.size())); return o; } const std::vector<u8> p = S.path(e); const State end = after(L, S, e); o.moves = (int)p.size(); o.seen = S.st.size(); Sim q; q.L = &L; q.s = L.s0; q.power(); int last = -1, pushes = 0, turns = 0, pd = -1; u32 used = 0; float extra = 0; u8 pw = q.pw; int flips = 0, wraps = 0, sw = 0, towers = 0, rides = 0; const bool big = sp.slot >= BIG;
    for (u8 d : p) { Trace me, it; const int u = q.s.u; bool up[MAXI]; for (int i = 0; i < q.s.n; i++) up[i] = q.piled(i); q.step(d, &me, &it); if (it.item >= 0) { pushes++; towers += !up[it.item] && q.piled(it.item); rides += !it.ride.empty(); used |= 1u << it.item; const int k = it.item * 8 + d; if (k != last) o.runs++; last = k; if (it.p.back().how == H_WRAP || it.p.back().how == H_LAND) wraps++; if (!it.ride.empty() && (!big || rides < 6)) extra += 0.8f; if (it.gone) extra -= 2; } if (d != pd) turns++; pd = d; if (q.s.u != u) flips++; if (q.pw != pw) sw++; pw = q.pw; }
    if (o.moves > (big ? 130 : 70)) return o; if (big) extra += tmin(3, towers) * 2.0f; float D = o.runs * 2.0f + pushes * 0.4f + o.moves * 0.15f + tmin(4, flips) * 0.6f + tmin(4, wraps) * 0.8f + tmin(4, sw) * 0.8f + (L.s0.n ? 0 : turns * 0.9f) + 0.5f * log2f((float)o.seen); D += extra;
    int faces = 0, bare = 0; for (int c = 0; c < L.cells(); c++) if (L.t[c]) { bare++; for (int d = 0; d < 6; d++) { const int b = L.nb(c, d); faces += b < 0 || !L.t[b]; } } int idle = 0; for (int i = 0; i < L.s0.n; i++) idle += !(used >> i & 1);
    // slabs and blocks read better than sticks
    int thin = 0; for (int c = 0; c < L.cells(); c++) if (L.t[c] == T_ROCK || L.t[c] == T_METAL) { bool ok = false; for (int a = 0; a < 6 && !ok; a++) for (int b = a + 1; b < 6 && !ok; b++) { if ((a >> 1) == (b >> 1)) continue; const int p = L.nb(c, a), q2 = L.nb(c, b), r = p < 0 ? -1 : L.nb(p, b); ok = r >= 0 && q2 >= 0 && L.t[p] && L.t[q2] && L.t[r]; } thin += !ok; }
    o.score = 100 - fabsf(D - sp.target) - faces * 0.012f - thin * 0.3f - idle * 6.0f - L.fences * 0.07f; if (sp.slot >= NOLD && L.s0.n) o.score -= tmax(0, o.moves - 9 - o.runs * 5) * 0.3f;   // long walks with nothing to push are dull
    if (o.score <= beat) return o;
    int miss = 0; for (int k : sp.need) if (k) { const int m = S.run(L, L.s0, k, lim); if (k == OFF_FENCE ? m < 0 || (int)S.path(m).size() * 5 > o.moves * 4 : m >= 0 || S.full) { miss++; if (beat > 0) { o.score = -1e9f; return o; } } }
    if (miss) { if (!L.pads.empty() || !L.recv.empty()) S.run(L, L.s0, 0, lim, true); o.score = -500 - 80 * miss + 60 * lights() + tmin(D, 20.0f) * 0.5f + (big ? tmin(3, towers) * 10 + tmin(4, rides) * 3 : 0); return o; } const int ways = tmax(2, kids(sp.slot)); if ((int)findExits(L, ways, sp.slot >= NOLD ? &end : 0).size() < ways) o.score = beat > 0 ? -1e9f : -400 + tmin(D, 20.0f) * 0.5f; return o;
}
static std::string crop(const Island& L) {
    int lo[3] = { 99, 99, 99 }, hi[3] = {}; for (int c = 0; c < L.cells(); c++) if (L.t[c]) { int p[3]; L.xyz(c, p); for (int a = 0; a < 3; a++) { lo[a] = tmin(lo[a], p[a]); hi[a] = tmax(hi[a], p[a]); } }
    Island o = Island(); for (int a = 0; a < 3; a++) { lo[a]--; o.n[a] = hi[a] + 1 - lo[a] + 1; } for (int c = 0; c < o.cells(); c++) { int p[3]; o.xyz(c, p); const int s = L.at(p[0] + lo[0], p[1] + lo[1], p[2] + lo[2]); o.t[c] = L.t[s]; o.arg[c] = L.arg[s]; o.fe[c] = L.fe[s]; }
    auto mv = [&](int c) { int p[3]; L.xyz(c, p); return (u16)o.at(p[0] - lo[0], p[1] - lo[1], p[2] - lo[2]); }; o.start = L.start; o.start.c = mv(L.start.c); o.mat = L.mat; o.mat.c = mv(L.mat.c); o.pads = L.pads; for (Spot& p : o.pads) p.c = mv(p.c); o.s0 = L.s0; for (int i = 0; i < o.s0.n; i++) o.s0.it[i].c = mv(L.s0.it[i].c); o.s0.c = o.start.c; o.index(); Island w = o; widen(w); Search S; const int e = S.run(w, w.s0, 0, 4000000); if (e < 0) return ""; const State end = after(w, S, e); o.exits = findExits(w, 4, &end); if (o.exits.size() < 2) o.exits = findExits(w, 4); for (Spot& p : o.exits) { int q[3]; w.xyz(p.c, q); p.c = (u16)o.at(q[0] - PAD + 1, q[1] - PAD + 1, q[2] - PAD + 1); } return islandText(o);
}

// finds a place for the customer's house, see HOMES in levels.h. L: as loadIsland gives it, but without one
static bool pickHome(const Island& L, Search& S, const size_t LIM, int& dir, int& cells, bool& air, std::string& why, int& tried) {
    std::unique_ptr<Island> H(new Island); const int e0 = S.run(L, L.s0, 0, LIM), len0 = e0 < 0 ? -1 : (int)S.path(e0).size(); static const int RULE = 14; bool need[RULE]; for (int k = 0; k < RULE; k++) need[k] = k != 10 && S.run(L, L.s0, 1 << k, LIM) < 0;
    struct Try { float s; int d, n; bool air; }; std::vector<Try> t; const int u = L.mat.u; for (int d = 0; d < 6; d++) { if ((d >> 1) == (u >> 1)) continue; const int q = L.nb(L.mat.c, d), q2 = q < 0 ? -1 : L.nb(q, u), b = q < 0 ? -1 : L.nb(q, opp(u)); const float side = d == opp(L.start.d) ? 0 : d == L.start.d ? 3.0f : 1.5f; /* best with the door towards the camera as it stands on arrival */ if (q2 < 0 || b < 0 || L.railed(L.mat.c, d)) continue;
        if (L.t[q]) { if (L.t[q] == T_ROCK || L.t[q] == T_METAL) t.push_back({ 9 + side, d, 0, false }); continue; } if (L.t[q2]) continue; bool taken = q == L.start.c || q2 == L.start.c; for (int k = 0; k < L.s0.n; k++) taken |= L.on(L.s0.it[k], q) || L.on(L.s0.it[k], q2); for (const Spot& p : L.pads) taken |= p.c == q || p.c == q2; for (int k = 0; k < 6; k++) taken |= L.railed(q, k) || L.railed(q2, k); const u8 bt = L.t[b]; if (taken || (bt && bt != T_ROCK && bt != T_METAL)) continue;
        for (int n = 2; n; n--) t.push_back({ (n == 1 ? 4.0f : 0) + (bt ? 0 : 1.0f) + side, d, n, !bt }); }
    std::sort(t.begin(), t.end(), [](const Try& a, const Try& b) { return a.s < b.s; }); int pick = -1; tried = (int)t.size();
    for (size_t k = 0; k < t.size() && pick < 0; k++) { *H = L; const char* no = 0; if (!t[k].n || !putHome(*H, t[k].d, t[k].n)) continue; const int e = S.run(*H, H->s0, 0, LIM); if (e < 0 || (int)S.path(e).size() != len0) no = "way"; if (!no && !corridor(*H, H->start.c, H->start.u, H->start.d)) no = "entry"; for (const Spot& x : H->exits) if (!no && !corridor(*H, x.c, x.u, x.d)) no = "exit";
        if (!no) { State dr = H->s0; dr.c = H->mat.c; S.run(*H, (dr.u = H->mat.u, dr), OFF_PUSH, 200000, true); for (const Spot& x : H->exits) { bool ok = false; for (const State& z : S.st) ok |= z.c == x.c && z.u == x.u; if (!ok) no = "walk"; } } for (int q = 0; q < RULE && !no; q++) if (need[q] && S.run(*H, H->s0, 1 << q, LIM) >= 0) no = "rule"; if (no) { why += " "; why += no; } else pick = (int)k; }
    if (pick < 0) return false; dir = t[pick].d; cells = t[pick].n; air = t[pick].air; return true;
}
struct Best { float score = -1e9f; std::string text; int moves = 0, runs = 0, tries = 0; }; static Best g_best[NSPEC]; static std::mutex g_mu;
static void work(int k, double secs, u32 seed) {
    const Spec& sp = SPECS[k]; Rng r = { seed | 1 }; std::unique_ptr<Island> A(new Island()), B(new Island()), W(new Island()); Search S; const DWORD t0 = GetTickCount(); auto left = [&] { return GetTickCount() - t0 < secs * 1000; }; int tries = 0; const int cargos = sp.crates + sp.parcels + sp.longs; const bool big = sp.slot >= BIG; const size_t LIM = big ? 300000 : sp.slot >= NOLD && cargos >= 2 ? 160000 : 40000, FIRST = big ? 60000 : 15000;
    while (left()) {
        Gen g, h; const bool wired = sp.recvs + sp.pads > 0; if (!wired ? !fresh(r, sp, g, *A) || !build(g, *A) : sp.gates ? !yard(r, sp, g, *A) || !build(g, *A) : !course(r, sp, g, *A) || !build(g, *A)) continue;
        // first just solvable with its rules, then better and better
        float cur = -2e9f; Rate rt = rate(*A, sp, S, wired ? 250000 : FIRST, -1e9f); cur = rt.score; tries++; int stale = 0; if (wired && cur < -600 && !sp.gates) continue;
        for (; stale < (cur > 0 ? 3000 : wired ? (sp.gates ? 500 : 150) : 2500) && left(); stale++) { h = g; mutate(r, sp, h, *B); if (!build(h, *B)) continue; tries++; const float slack = stale > 1500 ? 0 : cur > 0 ? 0.35f : 1.5f; rt = rate(*B, sp, S, wired ? 250000 : cur > 0 ? LIM : big ? FIRST : 12000, cur > 0 ? cur - slack : -1e9f); if (rt.score < -1e8f) continue; if (rt.score > cur - slack) { if (rt.score > cur + 0.01f) stale = 0; cur = rt.score; g = h; if (cur < 0) continue; Best& b = g_best[k]; { std::lock_guard<std::mutex> l(g_mu); if (cur <= b.score) continue; }
            // only worth keeping if there is room for a house
            const std::string text = crop(*B); if (text.empty()) continue; if (sp.slot >= NOLD) { int d, n, tr; bool air; std::string why; if (!parseIsland(text.c_str(), *W)) continue; widen(*W); if (!pickHome(*W, S, big ? 1000000 : 4000000, d, n, air, why, tr)) { cur -= 3; continue; } }
            std::lock_guard<std::mutex> l(g_mu); if (cur > b.score) { b.score = cur; b.text = text; b.moves = rt.moves; b.runs = rt.runs; } } }
    }
    std::lock_guard<std::mutex> l(g_mu); g_best[k].tries += tries;
}
static bool save() { // after every job, so a search that is stopped early was not for nothing
    std::lock_guard<std::mutex> l(g_mu); FILE* f = fopen("src/islands.inc", "wb"); if (!f) return false; fprintf(f, "// written by gen.cpp\n"); for (int k = 0; k < NSPEC; k++) if (g_best[k].score > -1e8f) fprintf(f, "{ %d, %.2ff, \"%s\" },\n", SPECS[k].slot, g_best[k].score, g_best[k].text.c_str()); fclose(f); return true;
}
static int homes() {
    static Island L; Search S; FILE* f = fopen("src/homes.inc", "wb"); if (!f) return 1; fprintf(f, "// written by gen.cpp: edge of the mat, cells\n"); const size_t LIM = 4000000;
    fprintf(f, "{ -1, 0 },\n"); /* the first planet, planetHomes() knows */ for (int i = NTUT; i < NISL; i++) {
        if (!loadIsland(i, L, false)) { printf("island %d is broken\n", i); fprintf(f, "{ -1, 0 },\n"); continue; } int d = 0, n = 0, tr = 0; bool air = false; std::string why;
        if (!pickHome(L, S, LIM, d, n, air, why, tr)) { fprintf(f, "{ -1, 0 },\n"); printf("island %2d  NO PLACE of %d:%s\n", i, tr, why.c_str()); } else { fprintf(f, "{ %d, %d },\n", d, n); printf("island %2d  dir %d cells %d%s  (refused:%s)\n", i, d, n, air ? " over the edge" : "", why.c_str()); } fflush(stdout);
    } fclose(f); return 0;
}
int main(int ac, char** av) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); const double total = ac > 1 ? atof(av[1]) : 60; const int lo = ac > 2 ? atoi(av[2]) : 0, hi = ac > 3 ? atoi(av[3]) : 99; const bool again = ac > 4; const int TH = 9; std::vector<int> job; if (ac > 4 && av[4][0] == 'h') return homes();
    if (ac > 4 && av[4][0] == 'c') { // only looks at what is there: can it be solved, and does it still need its rules?
        Search S; static const char* RN[14] = { "pushing", "cargo round edges", "you round edges", "jumping", "mirrors", "power", "drifting", "splitters", "gravity panels", "riding", "fences", "long crates", "crates", "stacking" };
        for (int k = 0; k < NSPEC; k++) for (const GenIsl& q : GEN) if (q.slot == SPECS[k].slot) { static Island L; if (!parseIsland(q.text, L)) { printf("slot %2d broken\n", q.slot); continue; } widen(L); const int e = S.run(L, L.s0, 0, 4000000); printf("slot %2d  moves %3d", q.slot, e < 0 ? -1 : (int)S.path(e).size()); for (int n : SPECS[k].need) if (n) { const int m = S.run(L, L.s0, n, 4000000); if (m >= 0) { int b = 0; while (!(n >> b & 1)) b++; printf("  WITHOUT %s: %d", RN[b], (int)S.path(m).size()); } } printf("\n"); }
        return 0; }
    const bool missing = ac > 4 && av[4][0] == 'm'; // only the slots that have nothing yet
    int slots = 0; for (const Spec& s : SPECS) { bool have = false; for (const GenIsl& q : GEN) have |= q.slot == s.slot; slots += s.slot >= lo && s.slot <= hi && !(missing && have); } const int reps = tmax(3, TH / tmax(1, slots));   // so all threads have something to do
    for (int k = 0; k < NSPEC; k++) { bool have = false; for (const GenIsl& q : GEN) if (q.slot == SPECS[k].slot && !(again && !missing && q.slot >= lo && q.slot <= hi)) { g_best[k].score = q.score; g_best[k].text = q.text; have = true; } if (SPECS[k].slot >= lo && SPECS[k].slot <= hi && !(missing && have)) for (int j = 0; j < reps; j++) job.push_back(k); }
    const double each = total * TH / tmax((size_t)1, job.size()); size_t next = 0; std::vector<std::thread> t; const u32 seed = GetTickCount() * 2654435761u; std::mutex mu;
    for (int i = 0; i < TH; i++) t.emplace_back([&] { for (;;) { size_t j; { std::lock_guard<std::mutex> l(mu); if (next >= job.size()) return; j = next++; } work(job[j], each, seed + (u32)j * 7919u); save(); } }); for (auto& x : t) x.join();
    if (!save()) return 1; for (int k = 0; k < NSPEC; k++) printf("slot %2d  score %8.2f  moves %2d  runs %2d  tries %d%s\n", SPECS[k].slot, g_best[k].score, g_best[k].moves, g_best[k].runs, g_best[k].tries, g_best[k].score < -1e8f ? "  NOTHING" : ""); return 0;
}
