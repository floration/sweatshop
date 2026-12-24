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
struct Spec { int slot, crates, mirrors, splits, emits, recvs, pads; const char* mats; int need[4]; float target; };
// mats: what the extra boxes may be made of. need: rules it has to be impossible without
static const Spec SPECS[] = {
    { 2, 1, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_PWRAP }, 14 }, { 3, 1, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_IWRAP }, 19 }, { 4, 2, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_IWRAP }, 24 }, { 5, 2, 0, 0, 0, 0, 0, "##", { OFF_PUSH, OFF_IWRAP }, 36 },
    { 8, 0, 0, 0, 0, 0, 0, "==#", { OFF_GLIDE, OFF_JUMP }, 14 }, { 9, 1, 0, 0, 0, 0, 0, "==#", { OFF_PUSH, OFF_GLIDE }, 18 }, { 10, 1, 0, 0, 0, 0, 0, "==#", { OFF_PUSH, OFF_GLIDE, OFF_JUMP }, 26 }, { 11, 2, 0, 0, 0, 0, 0, "==#", { OFF_PUSH, OFF_GLIDE, OFF_JUMP }, 34 },
    { 13, 1, 1, 0, 1, 1, 0, "#1", { OFF_POWER, OFF_MIRROR }, 18 }, { 14, 0, 2, 0, 1, 1, 0, "#1", { OFF_POWER, OFF_MIRROR }, 23 }, { 15, 0, 1, 0, 1, 1, 0, "#1#", { OFF_POWER, OFF_MIRROR, OFF_IWRAP }, 25 }, { 16, 1, 1, 0, 1, 1, 0, "#1=", { OFF_POWER, OFF_MIRROR, OFF_PUSH }, 28 }, { 17, 0, 2, 0, 1, 1, 0, "#1a", { OFF_POWER, OFF_MIRROR, OFF_IWRAP }, 36 },
    { 19, 1, 0, 0, 0, 0, 1, "#1", { OFF_POWER, OFF_PUSH, OFF_IWRAP }, 20 }, { 20, 2, 0, 0, 0, 0, 1, "#1a", { OFF_POWER, OFF_PUSH }, 25 }, { 21, 2, 0, 0, 0, 0, 2, "#12", { OFF_POWER, OFF_PUSH }, 28 }, { 22, 1, 0, 0, 0, 0, 2, "#a1=", { OFF_POWER, OFF_PUSH }, 30 }, { 23, 2, 0, 0, 0, 0, 2, "#1b=", { OFF_POWER, OFF_PUSH, OFF_IWRAP }, 38 },
    { 25, 1, 0, 0, 0, 0, 1, "#A=", { OFF_PUSH, OFF_GRAV }, 20 }, { 26, 1, 0, 0, 0, 0, 1, "#D=", { OFF_PUSH, OFF_POWER }, 25 }, { 27, 0, 1, 0, 1, 1, 0, "#A=", { OFF_MIRROR, OFF_GRAV }, 28 }, { 28, 2, 0, 0, 0, 0, 1, "#AD", { OFF_PUSH, OFF_POWER }, 32 }, { 29, 1, 1, 0, 1, 1, 0, "#AD=", { OFF_MIRROR, OFF_POWER }, 38 },
    { 30, 0, 0, 1, 1, 2, 0, "#1", { OFF_SPLIT, OFF_POWER, OFF_PUSH }, 20 }, { 31, 1, 0, 1, 1, 2, 0, "#1=", { OFF_SPLIT, OFF_POWER, OFF_PUSH }, 27 }, { 32, 0, 1, 1, 1, 2, 0, "#1a", { OFF_SPLIT, OFF_POWER, OFF_MIRROR }, 32 }, { 33, 1, 1, 0, 1, 1, 1, "#12=", { OFF_POWER, OFF_MIRROR, OFF_PUSH }, 34 }, { 34, 0, 1, 1, 1, 2, 0, "#A1=", { OFF_SPLIT, OFF_POWER, OFF_MIRROR }, 38 }, { 35, 1, 1, 0, 1, 1, 1, "#A2=", { OFF_POWER, OFF_MIRROR, OFF_GLIDE }, 40 },
    { 36, 0, 1, 1, 1, 2, 0, "#1A=", { OFF_SPLIT, OFF_POWER, OFF_MIRROR, OFF_IWRAP }, 46 },
};
static const int NSPEC = sizeof SPECS / sizeof *SPECS;

struct Op { char ch; int lo[3], hi[3]; };
struct Thing { int k, c, u, d; };   // as in Hand, plus 6 laser (d: way) and 7 eye (d: channel)
struct Gen { std::vector<Op> ops; std::vector<Thing> th; };
struct Rng { u32 s; int operator()(int n) { return (int)(rnd32(s) >> 4) % n; } };

static void vox(const Gen& g, Island& L) { L.n[0] = L.n[1] = L.n[2] = G; memset(L.t, 0, G * G * G); memset(L.arg, 0, G * G * G); for (const Op& o : g.ops) for (int z = o.lo[2]; z <= o.hi[2]; z++) for (int y = o.lo[1]; y <= o.hi[1]; y++) for (int x = o.lo[0]; x <= o.hi[0]; x++) { const int c = L.at(x, y, z); tileOf(o.ch, L.t[c], L.arg[c]); } }
static bool build(const Gen& g, Island& L) {
    L.pads.clear(); L.exits.clear(); L.s0 = State(); vox(g, L); bool taken[G * G * G] = {};
    for (const Thing& t : g.th) if (t.k >= 6) { if (L.t[t.c] == T_EMPTY || L.t[t.c] >= T_BRIDGE) return false; const int o = L.nb(t.c, t.k == 6 ? t.d : t.u); if (o < 0 || L.t[o]) return false; L.t[t.c] = t.k == 6 ? T_EMIT : T_RECV; L.arg[t.c] = (u8)t.d; }
    for (const Thing& t : g.th) if (t.k < 6) {
        if (L.t[t.c] || taken[t.c]) return false; const int f = L.nb(t.c, opp(t.u)); if (f < 0) return false; const u8 ft = L.t[f]; if (t.k < 2 ? ft != T_ROCK : ft == T_EMPTY || ft == T_BRIDGE || ft == T_DOOR || ft >= T_EMIT) return false;
        const Spot s = { (u16)t.c, (u8)t.u, (u8)t.d }; if (t.k != 5) taken[t.c] = true; if (t.k == 0) L.start = s; else if (t.k == 1) L.mat = s; else if (t.k == 5) L.pads.push_back(s); else L.s0.it[L.s0.n++] = { s.c, s.u, (u8)(t.k == 2 ? 0 : t.d), (u8)(t.k - 2), 0 };
    }
    for (const Spot& a : L.pads) { if (a.c == L.mat.c || a.c == L.start.c) return false; for (const Spot& b : L.pads) if (&a != &b && a.c == b.c) return false; }
    L.s0.c = L.start.c; L.s0.u = L.start.u; L.index(); if (!corridor(L, L.start.c, L.start.u, L.start.d)) return false;
    bool used[NCH] = {}, have[NCH] = {}; for (const Spot& p : L.pads) have[p.d] = true; for (const Spot& p : L.recv) have[p.d] = true; for (int c = 0; c < G * G * G; c++) if (L.t[c] >= T_BRIDGE && L.t[c] <= T_ANTI) used[L.arg[c]] = true; for (int i = 0; i < NCH; i++) if (used[i] != have[i]) return false; return true;
}
static Op randOp(Rng& r, const char* mats) {
    Op o; o.ch = mats[r((int)strlen(mats))]; int big = 5; if (strchr("123abc", o.ch)) big = 1; for (int a = 0; a < 3; a++) { int w = 1 + r(big); if (big == 1 && r(3) == 0) w = 1 + r(4); if (r(3) == 0) w = 1; o.lo[a] = 1 + r(G - 2); o.hi[a] = tmin(G - 2, o.lo[a] + w - 1); }
    if (r(7) == 0) o.ch = '.'; return o;
}
static bool surface(Rng& r, const Island& L, int& c, int& u, bool rock) { for (int i = 0; i < 80; i++) { c = r(G * G * G); if (L.t[c]) continue; u = r(6); const int f = L.nb(c, opp(u)); if (f >= 0 && (rock ? L.t[f] == T_ROCK : L.t[f] != T_EMPTY)) return true; } return false; }
static bool place(Rng& r, const Island& L, Thing& t) {
    if (t.k >= 6) { int c, u; if (!surface(r, L, c, u, false)) return false; t.c = L.nb(c, opp(u)); t.u = u; if (t.k == 6) t.d = u; return true; }
    if (!surface(r, L, t.c, t.u, t.k < 2)) return false; if (t.k == 0) { int ds[6], n = 0; for (int d = 0; d < 6; d++) if (corridor(L, t.c, t.u, d)) ds[n++] = d; if (!n) return false; t.d = ds[r(n)]; } if (t.k == 3 || t.k == 4) t.d = r(6); return true;
}
static bool fresh(Rng& r, const Spec& sp, Gen& g, Island& L) {
    g = Gen(); const int n = 2 + r(3); for (int i = 0; i < n; i++) { Op o = randOp(r, "#"); o.ch = '#'; g.ops.push_back(o); } for (const char* m = sp.mats; *m; m++) { char one[2] = { *m, 0 }; Op o = randOp(r, one); if (o.ch == '.') o.ch = *m; g.ops.push_back(o); } vox(g, L); L.s0 = State(); int ch = 0, nch = 0;
    for (const char* m = sp.mats; *m; m++) if (strchr("123", *m)) nch = tmax(nch, *m - '0'); else if (strchr("abc", *m)) nch = tmax(nch, *m - 'a' + 1); else if (strchr("ABC", *m)) nch = tmax(nch, *m - 'A' + 1); else if (strchr("DEF", *m)) nch = tmax(nch, *m - 'D' + 1);
    auto add = [&](int k, int cnt) { for (int i = 0; i < cnt; i++) { Thing t = { k, 0, 0, 0 }; if (k == 5 || k == 7) t.d = nch ? ch++ % nch : 0; if (!place(r, L, t)) return false; g.th.push_back(t); } return true; };
    return add(6, sp.emits) && add(7, sp.recvs) && add(0, 1) && add(1, 1) && add(2, sp.crates) && add(3, sp.mirrors) && add(4, sp.splits) && add(5, sp.pads);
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
        const int w = r(10);
        if (w < 4) { Op& o = g.ops[r((int)g.ops.size())]; const int a = r(3); if (r(3) == 0) { const int s = r(2) ? 1 : -1; if (o.lo[a] + s >= 1 && o.hi[a] + s <= G - 2) { o.lo[a] += s; o.hi[a] += s; } } else if (r(2)) o.lo[a] = tmax(1, tmin(o.hi[a], o.lo[a] + (r(2) ? 1 : -1))); else o.hi[a] = tmin(G - 2, tmax(o.lo[a], o.hi[a] + (r(2) ? 1 : -1))); }
        else if (w == 4 && g.ops.size() < 9) { std::string m = std::string("#.") + sp.mats; g.ops.insert(g.ops.begin() + r((int)g.ops.size() + 1), randOp(r, m.c_str())); }
        else if (w == 5 && g.ops.size() > 2) g.ops.erase(g.ops.begin() + r((int)g.ops.size()));
        else { Thing& t = g.th[r((int)g.th.size())]; vox(g, L); if (r(2) && t.k < 6) { const int d = r(6); int c = L.nb(t.c, d); if (c >= 0) t.c = c; if (t.k == 0) { for (int e = 0, q = r(6); e < 6; e++) if (corridor(L, t.c, t.u, (q + e) % 6)) { t.d = (q + e) % 6; break; } } } else place(r, L, t); }
    }
}
struct Rate { float score = -1e9f; int moves = 0, runs = 0; size_t seen = 0; };
static Rate rate(const Island& L0, const Spec& sp, Search& S, size_t lim, float beat) {
    static thread_local Island L; L = L0; widen(L);
    // three stages: lights that can be switched on at all, then a way to the door, then a way that needs the rules
    auto lights = [&]() { if (L.recv.empty() && L.pads.empty()) return 1.0f; int best = 0; const int all = (int)(L.recv.size() + L.pads.size()); Sim q; q.L = &L; for (size_t i = 0; i < S.st.size() && i < 12000; i++) { q.s = S.st[i]; u32 lit = 0; q.power(0, &lit); int n = 0; for (size_t k = 0; k < L.recv.size(); k++) n += lit >> k & 1; for (const Spot& p : L.pads) n += q.itemAt(p.c) >= 0; best = tmax(best, n); if (best == all) break; } return best / (float)all; };
    Rate o; const int e = S.run(L, L.s0, 0, lim); if (e == 0) return o; if (e < 0) { if (beat < 0) o.score = -1000 + 60 * lights() + tmin(20.0f, log2f((float)S.st.size())); return o; } const std::vector<u8> p = S.path(e); o.moves = (int)p.size(); o.seen = S.st.size(); Sim q; q.L = &L; q.s = L.s0; q.power(); int last = -1, pushes = 0, turns = 0, pd = -1; u32 used = 0; float extra = 0; u8 pw = q.pw; int flips = 0, wraps = 0, sw = 0;
    for (u8 d : p) { Trace me, it; const int u = q.s.u; q.step(d, &me, &it); if (it.item >= 0) { pushes++; used |= 1u << it.item; const int k = it.item * 8 + d; if (k != last) o.runs++; last = k; if (it.p.back().how == H_WRAP || it.p.back().how == H_LAND) wraps++; if (it.gone) extra -= 2; } if (d != pd) turns++; pd = d; if (q.s.u != u) flips++; if (q.pw != pw) sw++; pw = q.pw; }
    if (o.moves > 70) return o; float D = o.runs * 2.0f + pushes * 0.4f + o.moves * 0.15f + tmin(4, flips) * 0.6f + tmin(4, wraps) * 0.8f + tmin(4, sw) * 0.8f + (L.s0.n ? 0 : turns * 0.9f) + 0.5f * log2f((float)o.seen); D += extra;
    int faces = 0, bare = 0; for (int c = 0; c < L.cells(); c++) if (L.t[c]) { bare++; for (int d = 0; d < 6; d++) { const int b = L.nb(c, d); faces += b < 0 || !L.t[b]; } } int idle = 0; for (int i = 0; i < L.s0.n; i++) idle += !(used >> i & 1);
    // slabs and blocks read better than sticks
    int thin = 0; for (int c = 0; c < L.cells(); c++) if (L.t[c] == T_ROCK || L.t[c] == T_METAL) { bool ok = false; for (int a = 0; a < 6 && !ok; a++) for (int b = a + 1; b < 6 && !ok; b++) { if ((a >> 1) == (b >> 1)) continue; const int p = L.nb(c, a), q2 = L.nb(c, b), r = p < 0 ? -1 : L.nb(p, b); ok = r >= 0 && q2 >= 0 && L.t[p] && L.t[q2] && L.t[r]; } thin += !ok; }
    o.score = 100 - fabsf(D - sp.target) - faces * 0.012f - thin * 0.3f - idle * 6.0f; if (o.score <= beat) return o;
    int miss = 0; for (int k : sp.need) if (k && (S.run(L, L.s0, k, lim) >= 0 || S.full)) { miss++; if (beat > 0) { o.score = -1e9f; return o; } }
    if (miss) { S.run(L, L.s0, 0, lim, true); o.score = -500 - 80 * miss + 60 * lights() + tmin(D, 20.0f) * 0.5f; return o; } if (findExits(L, 2).size() < 2) o.score = beat > 0 ? -1e9f : -400 + tmin(D, 20.0f) * 0.5f; return o;
}
static std::string crop(const Island& L) {
    int lo[3] = { 99, 99, 99 }, hi[3] = {}; for (int c = 0; c < L.cells(); c++) if (L.t[c]) { int p[3]; L.xyz(c, p); for (int a = 0; a < 3; a++) { lo[a] = tmin(lo[a], p[a]); hi[a] = tmax(hi[a], p[a]); } }
    Island o; for (int a = 0; a < 3; a++) { lo[a]--; o.n[a] = hi[a] + 1 - lo[a] + 1; } for (int c = 0; c < o.cells(); c++) { int p[3]; o.xyz(c, p); const int s = L.at(p[0] + lo[0], p[1] + lo[1], p[2] + lo[2]); o.t[c] = L.t[s]; o.arg[c] = L.arg[s]; }
    auto mv = [&](int c) { int p[3]; L.xyz(c, p); return (u16)o.at(p[0] - lo[0], p[1] - lo[1], p[2] - lo[2]); }; o.start = L.start; o.start.c = mv(L.start.c); o.mat = L.mat; o.mat.c = mv(L.mat.c); o.pads = L.pads; for (Spot& p : o.pads) p.c = mv(p.c); o.s0 = L.s0; for (int i = 0; i < o.s0.n; i++) o.s0.it[i].c = mv(L.s0.it[i].c); o.s0.c = o.start.c; o.index(); Island w = o; widen(w); o.exits = findExits(w, 4); for (Spot& p : o.exits) { int q[3]; w.xyz(p.c, q); p.c = (u16)o.at(q[0] - PAD + 1, q[1] - PAD + 1, q[2] - PAD + 1); } return islandText(o);
}

struct Best { float score = -1e9f; std::string text; int moves = 0, runs = 0, tries = 0; }; static Best g_best[NSPEC]; static std::mutex g_mu;
static void work(int k, double secs, u32 seed) {
    const Spec& sp = SPECS[k]; Rng r = { seed | 1 }; std::unique_ptr<Island> A(new Island), B(new Island); Search S; const DWORD t0 = GetTickCount(); auto left = [&] { return GetTickCount() - t0 < secs * 1000; }; int tries = 0;
    while (left()) {
        Gen g, h; const bool wired = sp.recvs + sp.pads > 0; if (wired ? !course(r, sp, g, *A) || !build(g, *A) : !fresh(r, sp, g, *A) || !build(g, *A)) continue;
        // first just solvable with its rules, then better and better
        float cur = -2e9f; Rate rt = rate(*A, sp, S, wired ? 250000 : 15000, -1e9f); cur = rt.score; tries++; int stale = 0; if (wired && cur < -600) continue;
        for (; stale < (cur > 0 ? 3000 : wired ? 150 : 2500) && left(); stale++) { h = g; mutate(r, sp, h, *B); if (!build(h, *B)) continue; tries++; const float slack = stale > 1500 ? 0 : cur > 0 ? 0.35f : 1.5f; rt = rate(*B, sp, S, wired ? 250000 : cur > 0 ? 40000 : 12000, cur > 0 ? cur - slack : -1e9f); if (rt.score < -1e8f) continue; if (rt.score > cur - slack) { if (rt.score > cur + 0.01f) stale = 0; cur = rt.score; g = h; if (cur < 0) continue; std::lock_guard<std::mutex> l(g_mu); Best& b = g_best[k]; if (cur > b.score) { b.score = cur; b.text = crop(*B); b.moves = rt.moves; b.runs = rt.runs; } } }
    }
    std::lock_guard<std::mutex> l(g_mu); g_best[k].tries += tries;
}
// finds a place for every customer's house, see HOMES in levels.h
static int homes() {
    static Island L, H; Search S; FILE* f = fopen("src/homes.inc", "wb"); if (!f) return 1; fprintf(f, "// written by gen.cpp: edge of the mat, cells\n"); const size_t LIM = 4000000;
    fprintf(f, "{ -1, 0 },\n"); /* the first planet, planetHomes() knows */ for (int i = NTUT; i < NISL; i++) {
        if (!loadIsland(i, L, false)) { printf("island %d is broken\n", i); return 1; } const int e0 = S.run(L, L.s0, 0, LIM), len0 = e0 < 0 ? -1 : (int)S.path(e0).size(); bool need[9]; for (int k = 0; k < 9; k++) need[k] = S.run(L, L.s0, 1 << k, LIM) < 0;
        struct Try { float s; int d, n; bool air; }; std::vector<Try> t; const int u = L.mat.u; for (int d = 0; d < 6; d++) { if ((d >> 1) == (u >> 1)) continue; const int q = L.nb(L.mat.c, d), q2 = q < 0 ? -1 : L.nb(q, u), b = q < 0 ? -1 : L.nb(q, opp(u)); const float side = d == opp(L.start.d) ? 0 : d == L.start.d ? 3.0f : 1.5f; /* best with the door towards the camera as it stands on arrival */ if (q2 < 0 || b < 0) continue;
            if (L.t[q]) { if (L.t[q] == T_ROCK || L.t[q] == T_METAL) t.push_back({ 9 + side, d, 0, false }); continue; } if (L.t[q2]) continue; bool taken = q == L.start.c || q2 == L.start.c; for (int k = 0; k < L.s0.n; k++) taken |= L.s0.it[k].c == q || L.s0.it[k].c == q2; for (const Spot& p : L.pads) taken |= p.c == q || p.c == q2; const u8 bt = L.t[b]; if (taken || (bt && bt != T_ROCK && bt != T_METAL)) continue;
            for (int n = 2; n; n--) t.push_back({ (n == 1 ? 4.0f : 0) + (bt ? 0 : 1.0f) + side, d, n, !bt }); }
        std::sort(t.begin(), t.end(), [](const Try& a, const Try& b) { return a.s < b.s; }); int pick = -1; std::string why;
        for (size_t k = 0; k < t.size() && pick < 0; k++) { H = L; const char* no = 0; if (!putHome(H, t[k].d, t[k].n)) continue; const int e = S.run(H, H.s0, 0, LIM); if (e < 0 || (int)S.path(e).size() != len0) no = "way"; if (!no && !corridor(H, H.start.c, H.start.u, H.start.d)) no = "entry"; for (const Spot& x : H.exits) if (!no && !corridor(H, x.c, x.u, x.d)) no = "exit";
            if (!no) { State dr = H.s0; dr.c = H.mat.c; S.run(H, (dr.u = H.mat.u, dr), OFF_PUSH, 200000, true); for (const Spot& x : H.exits) { bool ok = false; for (const State& z : S.st) ok |= z.c == x.c && z.u == x.u; if (!ok) no = "walk"; } } for (int q = 0; q < 9 && !no; q++) if (need[q] && S.run(H, H.s0, 1 << q, LIM) >= 0) no = "rule"; if (no) { why += " "; why += no; } else pick = (int)k; }
        if (pick < 0) { fprintf(f, "{ -1, 0 },\n"); printf("island %2d  NO PLACE of %d:%s\n", i, (int)t.size(), why.c_str()); } else { fprintf(f, "{ %d, %d },\n", t[pick].d, t[pick].n); printf("island %2d  dir %d cells %d%s  (refused:%s)\n", i, t[pick].d, t[pick].n, t[pick].air ? " over the edge" : "", why.c_str()); } fflush(stdout);
    } fclose(f); return 0;
}
int main(int ac, char** av) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); const double total = ac > 1 ? atof(av[1]) : 60; const int lo = ac > 2 ? atoi(av[2]) : 0, hi = ac > 3 ? atoi(av[3]) : 99; const bool again = ac > 4; const int TH = 9; std::vector<int> job; if (ac > 4 && av[4][0] == 'h') return homes();
    if (ac > 4 && av[4][0] == 'c') { // only looks at what is there: can it be solved, and does it still need its rules?
        Search S; static const char* RN[9] = { "pushing", "cargo round edges", "you round edges", "jumping", "mirrors", "power", "drifting", "splitters", "gravity panels" };
        for (int k = 0; k < NSPEC; k++) for (const GenIsl& q : GEN) if (q.slot == SPECS[k].slot) { static Island L; if (!parseIsland(q.text, L)) { printf("slot %2d broken\n", q.slot); continue; } widen(L); const int e = S.run(L, L.s0, 0, 4000000); printf("slot %2d  moves %3d", q.slot, e < 0 ? -1 : (int)S.path(e).size()); for (int n : SPECS[k].need) if (n) { const int m = S.run(L, L.s0, n, 4000000); if (m >= 0) { int b = 0; while (!(n >> b & 1)) b++; printf("  WITHOUT %s: %d", RN[b], (int)S.path(m).size()); } } printf("\n"); }
        return 0; }
    const bool missing = ac > 4 && av[4][0] == 'm'; // only the slots that have nothing yet
    for (int k = 0; k < NSPEC; k++) { bool have = false; for (const GenIsl& q : GEN) if (q.slot == SPECS[k].slot && !(again && !missing && q.slot >= lo && q.slot <= hi)) { g_best[k].score = q.score; g_best[k].text = q.text; have = true; } if (SPECS[k].slot >= lo && SPECS[k].slot <= hi && !(missing && have)) for (int j = 0; j < 3; j++) job.push_back(k); }
    const double each = total * TH / tmax((size_t)1, job.size()); size_t next = 0; std::vector<std::thread> t; const u32 seed = GetTickCount() * 2654435761u; std::mutex mu;
    for (int i = 0; i < TH; i++) t.emplace_back([&] { for (;;) { size_t j; { std::lock_guard<std::mutex> l(mu); if (next >= job.size()) return; j = next++; } work(job[j], each, seed + (u32)j * 7919u); } }); for (auto& x : t) x.join();
    FILE* f = fopen("src/islands.inc", "wb"); if (!f) return 1; fprintf(f, "// written by gen.cpp\n"); for (int k = 0; k < NSPEC; k++) if (g_best[k].score > -1e8f) { fprintf(f, "{ %d, %.2ff, \"%s\" },\n", SPECS[k].slot, g_best[k].score, g_best[k].text.c_str()); }
    fclose(f); for (int k = 0; k < NSPEC; k++) printf("slot %2d  score %8.2f  moves %2d  runs %2d  tries %d%s\n", SPECS[k].slot, g_best[k].score, g_best[k].moves, g_best[k].runs, g_best[k].tries, g_best[k].score < -1e8f ? "  NOTHING" : ""); return 0;
}
