// sim.h - the rules. One island is a small 3D grid; the spaceman and the cargo sit in empty cells and have their own "up".
// Everything that moves, you included, follows the same rule:
//   heavy floor (rock, cargo, hard light, a switched-on gravity panel) holds a thing where it is, and lets it go round the edge;
//   any other floor, or none at all, doesn't: the thing keeps drifting until something is in the way or heavy floor catches it.
#pragma once
#include "base.h"

static const int DV[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
static inline int opp(int d) { return d ^ 1; }
static inline vec3 dirv(int d) { return V((float)DV[d][0], (float)DV[d][1], (float)DV[d][2]); }
// the quarter turn that carries direction u to direction d, applied to direction v
static inline int turnDir(int v, int u, int d) { return v == u ? d : v == opp(u) ? opp(d) : v == d ? opp(u) : v == opp(d) ? u : v; }

enum Tile : u8 { T_EMPTY, T_ROCK, T_METAL, T_GLASS, T_BRIDGE, T_DOOR, T_GRAV, T_ANTI, T_EMIT, T_RECV, T_HOUSE };   // T_HOUSE: where a customer's house stands. In the way of everything, holds nothing
enum Kind : u8 { I_CRATE, I_MIRROR, I_SPLIT };
enum Off { OFF_PUSH = 1, OFF_IWRAP = 2, OFF_PWRAP = 4, OFF_JUMP = 8, OFF_MIRROR = 16, OFF_POWER = 32, OFF_GLIDE = 64, OFF_SPLIT = 128, OFF_GRAV = 256, OFF_RIDE = 512 };

// PAD: free cells around the rock on every side. Enough to stack all cargo end to end out there and walk round the tip of it.
static const int PAD = 5, MAXD = 12 + 2 * PAD, MAXC = MAXD * MAXD * MAXD, MAXI = 8, NCH = 3;
static const u16 GONE = 0xffff;

// A mirror is a plate on a diagonal: its normal is axis i plus or minus axis j. Six of them: xy, xz, yz, each with + and -.
static inline int planeOf(int a, int b) { int i = a >> 1, j = b >> 1, s = (a & 1) ^ (b & 1); if (i > j) std::swap(i, j); return (i == 0 ? j - 1 : 2) * 2 + s; }
static inline void planeDirs(int pl, int& a, int& b) { static const int I[3] = { 0, 0, 1 }, J[3] = { 1, 2, 2 }; a = I[pl >> 1] * 2; b = J[pl >> 1] * 2 + (pl & 1); }
static inline int turnPlane(int pl, int u, int d) { int a, b; planeDirs(pl, a, b); return planeOf(turnDir(a, u, d), turnDir(b, u, d)); }
static inline int reflect(int pl, int v) { int a, b; planeDirs(pl, a, b); if (v == a) return opp(b); if (v == opp(a)) return b; if (v == b) return opp(a); if (v == opp(b)) return a; return -1; }

struct Item { u16 c; u8 u, pl, k, zero; };
struct State { u16 c; u8 u, n; Item it[MAXI]; };
struct Spot { u16 c; u8 u, d; };              // a cell, which way is up there, and a direction (or a channel)
struct Island {
    int n[3] = { 0, 0, 0 }; u8 t[MAXC], arg[MAXC];
    std::vector<Spot> pads, recv, emit, exits; Spot start = {}, mat = {}; State s0 = {}; int hd = -1;   // hd: which edge of the mat the door is on
    std::vector<Spot> doors; std::vector<int> path;   // only the first planet: all of its doors (d: the edge the door is on), and where its garden paths run (cell * 6 + up)
    int cells() const { return n[0] * n[1] * n[2]; }
    int at(int x, int y, int z) const { return (z * n[1] + y) * n[0] + x; }
    void xyz(int c, int* p) const { p[0] = c % n[0]; p[1] = c / n[0] % n[1]; p[2] = c / n[0] / n[1]; }
    vec3 pos(int c) const { int p[3]; xyz(c, p); return V((float)p[0], (float)p[1], (float)p[2]); }
    int nb(int c, int d) const { int p[3]; xyz(c, p); const int a = d >> 1; p[a] += d & 1 ? -1 : 1; return p[a] < 0 || p[a] >= n[a] ? -1 : at(p[0], p[1], p[2]); }
    void index() { recv.clear(); emit.clear(); for (int c = 0; c < cells(); c++) { if (t[c] == T_RECV) recv.push_back({ (u16)c, 0, arg[c] }); if (t[c] == T_EMIT) emit.push_back({ (u16)c, 0, arg[c] }); } }
};

enum How : u8 { H_START, H_STEP, H_WRAP, H_GLIDE, H_LAND };
struct Pose { u16 c; u8 u, how; };
struct Rider { int item; vec3 rel; };   // rides on the thing that moves, that far from its middle when it started
struct Trace { int item = -1, d = 0; bool gone = false; std::vector<Pose> p; std::vector<Rider> ride; };
struct BeamSeg { u16 a, b; u8 d; bool out; };   // from the middle of cell a to the middle of cell b; out: it leaves the island

struct Sim {
    const Island* L; State s; int off = 0; u8 pw = 0; bool lost = false;   // lost: the last step would have sent the spaceman off into space, and was taken back
    int itemAt(int c) const { for (int i = 0; i < s.n; i++) if (s.it[i].c == c) return i; return -1; }
    bool solid(int c) const { switch (L->t[c]) { case T_EMPTY: return false; case T_BRIDGE: return pw >> L->arg[c] & 1; case T_DOOR: return !(pw >> L->arg[c] & 1); } return true; }
    bool heavyTile(int c) const { switch (L->t[c]) { case T_ROCK: return true; case T_BRIDGE: return pw >> L->arg[c] & 1; case T_GRAV: return (pw >> L->arg[c] & 1) && !(off & OFF_GRAV); case T_ANTI: return !(pw >> L->arg[c] & 1); case T_METAL: return (off & OFF_GLIDE) != 0; } return false; }
    bool heavy(int c) const { return c >= 0 && (heavyTile(c) || itemAt(c) >= 0); }
    bool full(int c) const { return solid(c) || itemAt(c) >= 0 || s.c == c; }

    // Follows every laser. A channel is on when all of its eyes see light and all of its plates carry something.
    void power(std::vector<BeamSeg>* rec = 0, u32* litOut = 0) {
        pw = 0; u32 lit = 0; struct Ray { int c, d; } st[24]; int ns = 0, budget = 500;
        for (const Spot& e : L->emit) { st[0] = { e.c, e.d }; ns = 1;
            while (ns) {
                Ray r = st[--ns]; int c = r.c, d = r.d, from = c;
                for (;;) {
                    if (--budget < 0) break; const int q = L->nb(c, d); if (q < 0) { if (rec) rec->push_back({ (u16)from, (u16)c, (u8)d, true }); break; } c = q; const u8 t = L->t[c]; bool stop = false;
                    if (t == T_RECV) { for (size_t i = 0; i < L->recv.size(); i++) if (L->recv[i].c == c) lit |= 1u << i; stop = true; } else if (t == T_ROCK || t == T_METAL || t == T_GRAV || t == T_ANTI || t == T_EMIT || t == T_HOUSE || s.c == c) stop = true;
                    if (stop) { if (rec) rec->push_back({ (u16)from, (u16)c, (u8)d, false }); break; }
                    const int i = itemAt(c); if (i < 0) continue; const Item& m = s.it[i]; int o = -1;
                    if ((m.k == I_MIRROR && !(off & OFF_MIRROR)) || m.k == I_SPLIT) o = reflect(m.pl, d);
                    if (rec) rec->push_back({ (u16)from, (u16)c, (u8)d, false }); from = c;
                    if (m.k == I_SPLIT && !(off & OFF_SPLIT)) { if (o >= 0 && ns < 23) st[ns++] = { c, o }; continue; }
                    if (m.k != I_MIRROR || o < 0) break; d = o;
                }
            } }
        if (litOut) *litOut = lit; if (off & OFF_POWER) return;
        int need[NCH] = {}, got[NCH] = {}; for (size_t i = 0; i < L->recv.size(); i++) { need[L->recv[i].d]++; got[L->recv[i].d] += lit >> i & 1; } for (const Spot& p : L->pads) { need[p.d]++; got[p.d] += s.c == p.c || itemAt(p.c) >= 0; }
        for (int i = 0; i < NCH; i++) if (need[i] && got[i] == need[i]) pw |= 1 << i;
    }

    // Moves one thing. i: the cargo's number, or -1 for the spaceman. False: it didn't budge.
    bool travel(int i, int d, Trace* tr) {
        const bool me = i < 0; u16 c = me ? s.c : s.it[i].c; u8 up = me ? s.u : s.it[i].u, pl = me ? 0 : s.it[i].pl; const u16 c0 = c;
        bool grip = heavy(L->nb(c, opp(up))), moved = false; if (d == up && grip) return false; if (tr) { tr->item = i; tr->d = d; tr->gone = false; tr->p.clear(); tr->p.push_back({ c, up, H_START }); }
        auto put = [&](u16 q) { if (me) s.c = q; else s.it[i].c = q; }; auto log = [&](How h) { if (tr) tr->p.push_back({ c, up, (u8)h }); }; auto done = [&]() { put(c); if (me) s.u = up; else { s.it[i].u = up; s.it[i].pl = pl; } return true; };
        put(GONE);   // it can't be in its own way
        for (;;) {
            const int q = L->nb(c, d);
            if (q < 0) { if (me) { put(c0); lost = true; if (tr) tr->gone = true; return false; } if (tr) tr->gone = true; c = GONE; up = pl = 0; return done(); }
            if (full(q)) break; c = (u16)q; moved = true; if (d == up || d == opp(up)) { log(H_GLIDE); continue; }
            const int f = L->nb(c, opp(up)); if (heavy(f)) { log(H_STEP); return done(); }
            if (grip && (f < 0 || !full(f))) { if (f < 0 || (off & (me ? OFF_PWRAP : OFF_IWRAP))) { put(c0); return false; } c = (u16)f; if (!me && s.it[i].k) pl = (u8)turnPlane(pl, up, d); up = (u8)d; log(H_WRAP); return done(); }
            if (grip && L->t[f] == T_HOUSE) { put(c0); return false; }   // nobody walks on houses and flower beds, and nobody drifts off across them either
            grip = false; log(H_GLIDE);
        }
        if (!moved) { put(c0); return false; }
        const int f = L->nb(c, opp(up)); if (f < 0 || !full(f)) { if (!me && s.it[i].k && d != up) pl = (u8)turnPlane(pl, up, opp(d)); up = (u8)opp(d); log(H_LAND); } return done();
    }

    // Whatever stands on a thing goes along with it, and round the edge in one piece with it. What finds no room stays behind, with all that stands on it.
    // i: the cargo that has just moved in direction d, a: how it was before
    void carry(int i, const Item a, int d, Trace* tr) {
        const Item b = s.it[i]; if (s.n < 2 || b.c == GONE) return; int A[3], B[3]; L->xyz(a.c, A); L->xyz(b.c, B); const bool wrap = b.u != a.u; int dist = 0; for (int k = 0; k < 3; k++) dist += abs(B[k] - A[k]);
        if (wrap) { if (b.u != d) return; for (int k = 0; k < 3; k++) if (B[k] != A[k] + DV[d][k] - DV[a.u][k]) return; }
        int who[MAXI], on[MAXI], n = 1; u16 was[MAXI]; bool in[MAXI] = {}, went[MAXI] = {}; who[0] = i; on[0] = 0; was[0] = a.c; in[i] = went[0] = true;
        for (int h = 0; h < n; h++) for (int r = 0; r < s.n; r++) if (!in[r] && s.it[r].c != GONE && L->nb(s.it[r].c, opp(s.it[r].u)) == was[h]) { in[r] = true; who[n] = r; on[n] = h; was[n++] = s.it[r].c; }
        for (int h = 1; h < n; h++) s.it[who[h]].c = GONE;
        for (int h = 1; h < n; h++) {
            Item& m = s.it[who[h]]; int R[3], o[3], q[3]; L->xyz(was[h], R); for (int k = 0; k < 3; k++) o[k] = R[k] - A[k]; bool ok = went[on[h]]; int c = -1; auto free_ = [&]() { for (int k = 0; k < 3; k++) if (q[k] < 0 || q[k] >= L->n[k]) return false; c = L->at(q[0], q[1], q[2]); return !full(c); };
            for (int j = 1; ok && j <= (wrap ? 1 : dist); j++) { for (int k = 0; k < 3; k++) q[k] = R[k] + DV[d][k] * j; ok = free_(); }
            if (ok && wrap) { int up = 0, fw = 0; for (int k = 0; k < 3; k++) { up += o[k] * DV[a.u][k]; fw += o[k] * DV[d][k]; } for (int k = 0; k < 3; k++) q[k] = B[k] + o[k] - up * DV[a.u][k] - fw * DV[d][k] + up * DV[d][k] - fw * DV[a.u][k]; ok = free_(); }
            if (!ok) { m.c = was[h]; continue; } went[h] = true; m.c = (u16)c; if (wrap) { if (m.k) m.pl = (u8)turnPlane(m.pl, a.u, d); m.u = (u8)turnDir(m.u, a.u, d); } if (tr) tr->ride.push_back({ who[h], V((float)o[0], (float)o[1], (float)o[2]) });
        }
    }

    // One key press. d is a direction of the island; straight up means pushing off the floor.
    bool step(int d, Trace* me = 0, Trace* cargo = 0) {
        lost = false; const State was = s; if (d == opp(s.u)) return false; if (d == s.u &&((off & OFF_JUMP) || heavy(L->nb(s.c, opp(s.u))))) return false;
        if (s.c == L->start.c && s.u == L->start.u && d == L->start.d && L->doors.empty()) return false;   // that is where the carpet you came on lies
        const int q = L->nb(s.c, d), i = q < 0 ? -1 : itemAt(q); if (cargo) { cargo->item = -1; cargo->p.clear(); cargo->ride.clear(); }
        if (i >= 0) { if (off & OFF_PUSH) return false; const Item a = s.it[i]; if (!travel(i, d, cargo)) { if (cargo) cargo->item = -1; return false; } if (!(off & OFF_RIDE)) carry(i, a, d, cargo); }
        if (!travel(-1, d, me)) { if (lost) { s = was; return false; } if (me) me->p.clear(); if (i < 0) return false; }
        power(); return true;
    }
    bool won() const { return s.c == L->mat.c && s.u == L->mat.u; }
};

// Islands are written down with one free cell around them. This gives them the room they are played in.
static void widen(Island& L) {
    Island o = Island(); const int m = PAD - 1; for (int a = 0; a < 3; a++) o.n[a] = L.n[a] + 2 * m; auto mv = [&](int c) { int p[3]; L.xyz(c, p); return (u16)o.at(p[0] + m, p[1] + m, p[2] + m); };
    for (int c = 0; c < L.cells(); c++) { const int q = mv(c); o.t[q] = L.t[c]; o.arg[q] = L.arg[c]; } o.start = L.start; o.mat = L.mat; o.pads = L.pads; o.exits = L.exits; o.s0 = L.s0; o.start.c = mv(o.start.c); o.mat.c = mv(o.mat.c); o.s0.c = o.start.c; for (Spot& p : o.pads) p.c = mv(p.c); for (Spot& p : o.exits) p.c = mv(p.c); for (int i = 0; i < o.s0.n; i++) o.s0.it[i].c = mv(o.s0.it[i].c); o.index(); L = o;
}

// ---- islands as text:"nx ny nz cells P.. M.. I.. Q.. X.."
static const char* CHARS = ".#=o123abcABCDEFuvwxyzRSTHIJKL";   // H to L: a house, and the things that grow and stand about on the first planet: tree, bush, lamp, mushroom
static inline void tileOf(char ch, u8& t, u8& a) { t = T_EMPTY; a = 0; const char* p = strchr(CHARS, ch); const int i = p ? (int)(p - CHARS) : 0; if (i < 4) t = (u8)i; else if (i < 7) { t = T_BRIDGE; a = i - 4; } else if (i < 10) { t = T_DOOR; a = i - 7; } else if (i < 13) { t = T_GRAV; a = i - 10; } else if (i < 16) { t = T_ANTI; a = i - 13; } else if (i < 22) { t = T_EMIT; a = i - 16; } else if (i < 25) { t = T_RECV; a = i - 22; } else { t = T_HOUSE; a = i - 25; } }
static inline char charOf(u8 t, u8 a) { static const int B[11] = { 0, 1, 2, 3, 4, 7, 10, 13, 16, 22, 25 }; return CHARS[B[t] + (t < T_BRIDGE ? 0 : a)]; }

static std::string islandText(const Island& L) {
    char b[80]; snprintf(b, sizeof b, "%d %d %d ", L.n[0], L.n[1], L.n[2]); std::string s = b; for (int c = 0; c < L.cells(); c++) s += charOf(L.t[c], L.arg[c]);
    snprintf(b, sizeof b, " P %d %d %d M %d %d 0", L.start.c, L.start.u, L.start.d, L.mat.c, L.mat.u); s += b;
    for (int i = 0; i < L.s0.n; i++) { const Item& m = L.s0.it[i]; snprintf(b, sizeof b, " I %d %d %d %d", m.c, m.u, m.pl, m.k); s += b; }
    for (const Spot& p : L.pads) { snprintf(b, sizeof b, " Q %d %d %d", p.c, p.u, p.d); s += b; } for (const Spot& p : L.exits) { snprintf(b, sizeof b, " X %d %d %d", p.c, p.u, p.d); s += b; } return s;
}
static bool parseIsland(const char* t, Island& L) {
    L = Island(); int k = 0; if (sscanf(t, "%d %d %d %n", &L.n[0], &L.n[1], &L.n[2], &k) < 3) return false; for (int a : L.n) if (a < 3 || a > MAXD) return false; t += k; if ((int)strlen(t) < L.cells()) return false;
    for (int c = 0; c < L.cells(); c++) tileOf(t[c], L.t[c], L.arg[c]); t += L.cells(); char ch; int a, b, d, e, n;
    while (sscanf(t, " %c %d %d %d%n", &ch, &a, &b, &d, &n) == 4) { t += n; Spot p = { (u16)a, (u8)b, (u8)d }; if (a < 0 || a >= L.cells()) return false; if (ch == 'P') L.start = p; if (ch == 'M') L.mat = p; if (ch == 'Q') L.pads.push_back(p); if (ch == 'X') L.exits.push_back(p); if (ch == 'I') { if (sscanf(t, " %d%n", &e, &n) != 1 || L.s0.n >= MAXI) return false; t += n; L.s0.it[L.s0.n++] = { (u16)a, (u8)b, (u8)d, (u8)e, 0 }; } }
    L.s0.c = L.start.c; L.s0.u = L.start.u; L.index(); return true;
}
