// sim.h - the rules. One island is a small 3D grid; the spaceman and the cargo sit in empty cells and have their own "up".
// Everything that moves, you included, follows the same rule:
//   heavy floor (rock, cargo, hard light, a switched-on gravity panel) holds a thing where it is, and lets it go round the edge;
//   any other floor, or none at all, doesn't: the thing keeps drifting until something is in the way or heavy floor catches it.
// Fences stand on the line between two cells, and nothing gets past that line. A gate is a fence that opens while its color is on.
#pragma once
#include "base.h"

static const int DV[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
static inline int opp(int d) { return d ^ 1; }
static inline vec3 dirv(int d) { return V((float)DV[d][0], (float)DV[d][1], (float)DV[d][2]); }
// the quarter turn that carries direction u to direction d, applied to direction v
static inline int turnDir(int v, int u, int d) { return v == u ? d : v == opp(u) ? opp(d) : v == d ? opp(u) : v == opp(d) ? u : v; }

enum Tile : u8 { T_EMPTY, T_ROCK, T_METAL, T_GLASS, T_BRIDGE, T_DOOR, T_GRAV, T_ANTI, T_EMIT, T_RECV, T_HOUSE };   // T_HOUSE: where a customer's house stands. In the way of everything, holds nothing
enum Kind : u8 { I_CRATE, I_MIRROR, I_SPLIT, I_PARCEL };   // I_PARCEL: a crate like any other, only that the customer is waiting for it and not for him
static inline bool leans(int k) { return k == I_MIRROR || k == I_SPLIT; }   // has a plate inside that turns with it
enum Off { OFF_PUSH = 1, OFF_IWRAP = 2, OFF_PWRAP = 4, OFF_JUMP = 8, OFF_MIRROR = 16, OFF_POWER = 32, OFF_GLIDE = 64, OFF_SPLIT = 128, OFF_GRAV = 256, OFF_RIDE = 512, OFF_FENCE = 1024 /* no fences at all */, OFF_LONG = 2048, OFF_CRATE = 4096 /* long, or plain crates can't be pushed */, OFF_STACK = 8192 /* nothing can be pushed on to a tower, see piled() */ };

// PAD: free cells around the rock on every side. Enough to stack all cargo end to end out there and walk round the tip of it.
static const int PAD = 5, MAXD = 12 + 2 * PAD, MAXC = MAXD * MAXD * MAXD, MAXI = 8, NCH = 3;
static const u16 GONE = 0xffff;

// A mirror is a plate on a diagonal: its normal is axis i plus or minus axis j. Six of them: xy, xz, yz, each with + and -.
static inline int planeOf(int a, int b) { int i = a >> 1, j = b >> 1, s = (a & 1) ^ (b & 1); if (i > j) std::swap(i, j); return (i == 0 ? j - 1 : 2) * 2 + s; }
static inline void planeDirs(int pl, int& a, int& b) { static const int I[3] = { 0, 0, 1 }, J[3] = { 1, 2, 2 }; a = I[pl >> 1] * 2; b = J[pl >> 1] * 2 + (pl & 1); }
static inline int turnPlane(int pl, int u, int d) { int a, b; planeDirs(pl, a, b); return planeOf(turnDir(a, u, d), turnDir(b, u, d)); }
static inline int reflect(int pl, int v) { int a, b; planeDirs(pl, a, b); if (v == a) return opp(b); if (v == opp(a)) return b; if (v == b) return opp(a); if (v == opp(b)) return a; return -1; }

struct Item { u16 c; u8 u, pl, k, l; };   // l: 0 for one cell. Long ones: 1 + the direction (always a positive one) from c to the other cell
struct State { u16 c; u8 u, n; Item it[MAXI]; };
struct Spot { u16 c; u8 u, d; };              // a cell, which way is up there, and a direction (or a channel)
enum { F_NONE, F_FENCE, F_GATE };             // F_GATE + channel: a gate
struct Island {
    int n[3] = { 0, 0, 0 }; u8 t[MAXC], arg[MAXC];
    u16 fe[MAXC]; int fences = 0;   // what stands on the three lines that meet in the lowest corner of a cell and run along x, y and z: 3 bits for each
    std::vector<Spot> pads, recv, emit, exits; Spot start = {}, mat = {}; State s0 = {}; int hd = -1;   // hd: which edge of the mat the door is on
    std::vector<Spot> doors; std::vector<int> path;   // only the first planet: all of its doors (d: the edge the door is on), and where its garden paths run (cell * 6 + up)
    int cells() const { return n[0] * n[1] * n[2]; }
    int at(int x, int y, int z) const { return (z * n[1] + y) * n[0] + x; }
    int hop(int a) const { return a == 0 ? 1 : a == 1 ? n[0] : n[0] * n[1]; }   // from one cell to the next along axis a
    void xyz(int c, int* p) const { p[0] = c % n[0]; p[1] = c / n[0] % n[1]; p[2] = c / n[0] / n[1]; }
    vec3 pos(int c) const { int p[3]; xyz(c, p); return V((float)p[0], (float)p[1], (float)p[2]); }
    int nb(int c, int d) const { int p[3]; xyz(c, p); const int a = d >> 1; p[a] += d & 1 ? -1 : 1; return p[a] < 0 || p[a] >= n[a] ? -1 : at(p[0], p[1], p[2]); }
    int far_(const Item& m) const { return m.l && m.c != GONE ? m.c + hop(m.l >> 1) : -1; }   // the other cell of a long one
    bool on(const Item& m, int c) const { return m.c == c || (m.l && far_(m) == c); }
    vec3 mid(const Item& m) const { return pos(m.c) + (m.l ? dirv(m.l - 1) * 0.5f : V(0, 0, 0)); }
    int fence(int c, int a) const { return c < 0 || c >= cells() ? 0 : fe[c] >> (a * 3) & 7; }
    void setFence(int c, int a, int v) { if (c >= 0 && c < cells()) fe[c] = (u16)((fe[c] & ~(7 << (a * 3))) | v << (a * 3)); }
    // the four lines around the side that cell c shares with the next one in direction d
    void rim(int c, int d, int* e, int* ax) const { const int a = d >> 1, b = (a + 1) % 3, t = (a + 2) % 3, o = c + (d & 1 ? 0 : hop(a)); e[0] = o; ax[0] = b; e[1] = o + hop(t); ax[1] = b; e[2] = o; ax[2] = t; e[3] = o + hop(b); ax[3] = t; }
    bool railed(int c, int d) const { if (!fences) return false; int e[4], a[4]; rim(c, d, e, a); for (int i = 0; i < 4; i++) if (fence(e[i], a[i])) return true; return false; }
    void index() { recv.clear(); emit.clear(); fences = 0; for (int c = 0; c < cells(); c++) { if (t[c] == T_RECV) recv.push_back({ (u16)c, 0, arg[c] }); if (t[c] == T_EMIT) emit.push_back({ (u16)c, 0, arg[c] }); for (int a = 0; a < 3; a++) fences += fence(c, a) != 0; } }
    bool parcel() const { for (int i = 0; i < s0.n; i++) if (s0.it[i].k == I_PARCEL) return true; return false; }
};

enum How : u8 { H_START, H_STEP, H_WRAP, H_GLIDE, H_LAND };
struct Pose { u16 c; u8 u, how; };
struct Rider { int item; vec3 rel; };   // rides on the thing that moves: how far its middle was from the cell the trace follows
struct Trace { int item = -1, d = 0; bool gone = false; std::vector<Pose> p; std::vector<Rider> ride; vec3 mid = V(0, 0, 0); };   // mid: from the cell the trace follows to the middle of a long one
struct BeamSeg { u16 a, b; u8 d; bool out; };   // from the middle of cell a to the middle of cell b; out: it leaves the island

struct Sim {
    const Island* L; State s; int off = 0; u8 pw = 0; bool lost = false;   // lost: the last step would have sent the spaceman or a parcel off into space, and was taken back
    int ref0 = 0, ref1 = 0;   // the cell travel() followed, before and after
    int itemAt(int c) const { for (int i = 0; i < s.n; i++) if (L->on(s.it[i], c)) return i; return -1; }
    bool solid(int c) const { switch (L->t[c]) { case T_EMPTY: return false; case T_BRIDGE: return pw >> L->arg[c] & 1; case T_DOOR: return !(pw >> L->arg[c] & 1); } return true; }
    bool heavyTile(int c) const { switch (L->t[c]) { case T_ROCK: return true; case T_BRIDGE: return pw >> L->arg[c] & 1; case T_GRAV: return (pw >> L->arg[c] & 1) && !(off & OFF_GRAV); case T_ANTI: return !(pw >> L->arg[c] & 1); case T_METAL: return (off & OFF_GLIDE) != 0; } return false; }
    bool heavy(int c) const { return c >= 0 && (heavyTile(c) || itemAt(c) >= 0); }
    bool full(int c) const { return solid(c) || itemAt(c) >= 0 || s.c == c; }
    // is there a fence between cell c and the next one? Low as it is, it only counts for what touches its line: what stands on a crate goes over it
    bool shut(int c, int d) const { if (!L->fences || (off & OFF_FENCE)) return false; int e[4], a[4]; L->rim(c, d, e, a); for (int i = 0; i < 4; i++) { const int v = L->fence(e[i], a[i]); if (v && (v < F_GATE || !(pw >> (v - F_GATE) & 1))) return true; } return false; }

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
        if (i >= 0 && s.it[i].l) return travelLong(i, d, tr);
        const bool me = i < 0; u16 c = me ? s.c : s.it[i].c; u8 up = me ? s.u : s.it[i].u, pl = me ? 0 : s.it[i].pl; const u16 c0 = c; ref0 = c0;
        bool grip = heavy(L->nb(c, opp(up))), moved = false, rail = false; if (d == up && grip) return false; if (tr) { tr->item = i; tr->d = d; tr->gone = false; tr->p.clear(); tr->p.push_back({ c, up, H_START }); tr->mid = V(0, 0, 0); }
        auto put = [&](u16 q) { if (me) s.c = q; else s.it[i].c = q; }; auto log = [&](How h) { if (tr) tr->p.push_back({ c, up, (u8)h }); }; auto done = [&]() { put(c); ref1 = c; if (me) s.u = up; else { s.it[i].u = up; s.it[i].pl = pl; } return true; };
        put(GONE);   // it can't be in its own way
        for (;;) {
            const int q = L->nb(c, d);
            if (q < 0) { if (me) { put(c0); lost = true; if (tr) tr->gone = true; return false; } if (tr) tr->gone = true; c = GONE; up = pl = 0; return done(); }
            rail = shut(c, d); if (rail || full(q)) break; c = (u16)q; moved = true; if (d == up || d == opp(up)) { log(H_GLIDE); continue; }
            const int f = L->nb(c, opp(up)); if (heavy(f)) { log(H_STEP); return done(); }
            if (grip && (f < 0 || !full(f))) { if (f < 0 || (off & (me ? OFF_PWRAP : OFF_IWRAP)) || shut(c, opp(up))) { put(c0); return false; } c = (u16)f; if (!me && leans(s.it[i].k)) pl = (u8)turnPlane(pl, up, d); up = (u8)d; log(H_WRAP); return done(); }
            if (grip && L->t[f] == T_HOUSE) { put(c0); return false; }   // nobody walks on houses and flower beds, and nobody drifts off across them either
            grip = false; log(H_GLIDE);
        }
        if (!moved) { put(c0); return false; }
        const int f = L->nb(c, opp(up)); if (!rail && (f < 0 || !full(f))) { if (!me && leans(s.it[i].k) && d != up) pl = (u8)turnPlane(pl, up, opp(d)); up = (u8)opp(d); log(H_LAND); } return done();
    }
    // The same for something two cells long. One of its cells on heavy floor is enough to hold it, so it can stick out over an edge.
    // When neither has any, it swings round the edge in one piece, about the ground of the cell that was held last.
    bool travelLong(int i, int d, Trace* tr) {
        const Item a = s.it[i]; int c[2] = { a.c, L->far_(a) }, up = a.u; s.it[i].c = GONE; auto fail = [&]() { s.it[i] = a; return false; }; auto held = [&](int q) { return heavy(L->nb(q, opp(up))); };
        const bool h0 = held(c[0]), h1 = held(c[1]); bool grip = h0 || h1, moved = false, rail = false; if (d == up && grip) return fail(); const int r = !h0 && h1 ? 1 : 0; int e = r ? opp(a.l - 1) : a.l - 1;   // r: the cell to follow, e: from there to the other one
        ref0 = c[r]; if (tr) { tr->item = i; tr->d = d; tr->gone = false; tr->p.clear(); tr->p.push_back({ (u16)c[r], (u8)up, H_START }); tr->mid = dirv(e) * 0.5f; } auto log = [&](How h) { if (tr) tr->p.push_back({ (u16)c[r], (u8)up, (u8)h }); };
        auto done = [&]() { ref1 = c[r]; Item& m = s.it[i]; m.c = (u16)(e & 1 ? c[1 - r] : c[r]); m.l = (u8)((e & ~1) + 1); m.u = (u8)up; return true; };
        for (;;) {
            const int q[2] = { L->nb(c[0], d), L->nb(c[1], d) }; if (q[0] < 0 || q[1] < 0) { if (tr) tr->gone = true; Item& m = s.it[i]; m.c = GONE; m.u = m.l = 0; ref1 = GONE; return true; }
            rail = shut(c[0], d) || shut(c[1], d); if (rail || full(q[0]) || full(q[1])) break; c[0] = q[0]; c[1] = q[1]; moved = true; if (d == up || d == opp(up)) { log(H_GLIDE); continue; }
            const int f[2] = { L->nb(c[0], opp(up)), L->nb(c[1], opp(up)) }; if (heavy(f[0]) || heavy(f[1])) { log(H_STEP); return done(); }
            if (grip) {
                if ((f[0] >= 0 && L->t[f[0]] == T_HOUSE) || (f[1] >= 0 && L->t[f[1]] == T_HOUSE)) return fail();
                if (f[0] < 0 || f[1] < 0) return fail();
                if (!full(f[0]) && !full(f[1])) {
                    const int e2 = turnDir(e, up, d), o = L->nb(f[r], e2), w = L->nb(c[r], d);   // o: where the other cell ends up. w: what the far end of one that stands up sweeps through
                    if ((off & OFF_IWRAP) || o < 0 || full(o) || shut(c[r], opp(up)) || shut(f[r], e2) || (e != up && shut(c[1 - r], opp(up))) || (e == up && (w < 0 || full(w)))) return fail();
                    c[r] = f[r]; c[1 - r] = o; e = e2; up = d; log(H_WRAP); return done();
                }
            }
            grip = false; log(H_GLIDE);
        }
        if (!moved) return fail(); const int f0 = L->nb(c[0], opp(up)), f1 = L->nb(c[1], opp(up)); if (!rail && (f0 < 0 || !full(f0)) && (f1 < 0 || !full(f1))) up = opp(d);   // it lands as it is, without turning
        return done();
    }

    // Whatever stands on a thing goes along with it, and round the edge in one piece with it. What finds no room stays behind, with all that stands on it.
    // A long one that also rests on something that stays where it is stays as well.
    // i: the cargo that has just moved in direction d, a: how it was before
    void carry(int i, const Item a, int d, Trace* tr) {
        const Item b = s.it[i]; if (s.n < 2 || b.c == GONE) return; int A[3], B[3]; L->xyz(ref0, A); L->xyz(ref1, B); const bool wrap = b.u != a.u; int dist = 0; for (int k = 0; k < 3; k++) dist += abs(B[k] - A[k]);
        if (wrap) { if (b.u != d) return; for (int k = 0; k < 3; k++) if (B[k] != A[k] + DV[d][k] - DV[a.u][k]) return; }
        auto wasAt = [&](int c) { if (L->on(a, c)) return i; for (int r = 0; r < s.n; r++) if (r != i && L->on(s.it[r], c)) return r; return -1; };
        auto floors = [&](int r, int* f) { const Item& m = s.it[r]; const int o = L->far_(m); f[0] = L->nb(m.c, opp(m.u)); f[1] = o < 0 ? -1 : L->nb(o, opp(m.u)); for (int k = 0; k < 2; k++) if (f[k] >= 0 && L->on(m, f[k])) f[k] = -1; };
        bool go[MAXI] = {}; go[i] = true; bool any = false;
        for (bool more = true; more;) { more = false; for (int r = 0; r < s.n; r++) if (!go[r] && s.it[r].c != GONE) { int f[2], with = 0, stay = 0; floors(r, f); for (int q : f) if (q >= 0) { const int o = wasAt(q); if (o >= 0) (go[o] ? with : stay)++; else stay += heavyTile(q); } if (with && !stay) go[r] = more = any = true; } }
        if (!any) return; Item to[MAXI]; vec3 rel[MAXI];
        // everything moves in the same moment: only what stays where it is can be in the way
        for (bool more = true; more;) { more = false;
            for (int r = 0; r < s.n; r++) if (r != i && go[r]) {
                const Item& m = s.it[r]; bool ok = true; int f[2]; floors(r, f); for (int q : f) if (q >= 0) { const int o = wasAt(q); ok &= o < 0 || go[o]; }
                auto free_ = [&](const int* q, int& c) { for (int k = 0; k < 3; k++) if (q[k] < 0 || q[k] >= L->n[k]) return false; c = L->at(q[0], q[1], q[2]); if (solid(c) || s.c == c) return false; for (int k = 0; k < s.n; k++) if (!go[k] && L->on(s.it[k], c)) return false; return true; };
                int end[2] = { -1, -1 }; const int cell[2] = { m.c, L->far_(m) }; for (int j = 0; ok && j < (m.l ? 2 : 1); j++) { int R[3], o[3], q[3], c = cell[j]; L->xyz(c, R); for (int k = 0; k < 3; k++) o[k] = R[k] - A[k];
                    for (int n = 1; ok && n <= (wrap ? 1 : dist); n++) { if (shut(c, d)) { ok = false; break; } for (int k = 0; k < 3; k++) q[k] = R[k] + DV[d][k] * n; ok = free_(q, c); }
                    if (ok && wrap) { int up = 0, fw = 0; for (int k = 0; k < 3; k++) { up += o[k] * DV[a.u][k]; fw += o[k] * DV[d][k]; } for (int k = 0; k < 3; k++) q[k] = B[k] + o[k] - up * DV[a.u][k] - fw * DV[d][k] + up * DV[d][k] - fw * DV[a.u][k]; ok = free_(q, c); } end[j] = c; }
                if (!ok) { go[r] = false; more = true; continue; }
                Item t = m; t.c = (u16)end[0]; if (wrap) { if (leans(m.k)) t.pl = (u8)turnPlane(m.pl, a.u, d); t.u = (u8)turnDir(m.u, a.u, d); if (m.l) { const int e = turnDir(m.l - 1, a.u, d); if (e & 1) t.c = (u16)end[1]; t.l = (u8)((e & ~1) + 1); } } else if (m.l && end[1] < end[0]) t.c = (u16)end[1];
                to[r] = t; rel[r] = L->mid(m) - V((float)A[0], (float)A[1], (float)A[2]);
            } }
        for (int r = 0; r < s.n; r++) if (r != i && go[r]) { s.it[r] = to[r]; if (tr) tr->ride.push_back({ r, rel[r] }); }
    }

    // Does it stand on other cargo that sticks out of the ground? One that only fills a ditch, with rock on two sides or more, doesn't count
    bool piled(int i) const { const Item& m = s.it[i]; if (m.c == GONE) return false; const int c[2] = { m.c, L->far_(m) }; for (int q : c) { const int f = q < 0 ? -1 : L->nb(q, opp(m.u)), k = f < 0 ? -1 : itemAt(f); if (k < 0 || k == i) continue; int walls = 0; for (int d = 0; d < 6; d++) if ((d >> 1) != (m.u >> 1)) { const int w = L->nb(f, d); walls += w >= 0 && solid(w); } if (walls < 2) return true; } return false; }

    // One key press. d is a direction of the island; straight up means pushing off the floor.
    bool step(int d, Trace* me = 0, Trace* cargo = 0) {
        lost = false; const State was = s; if (me) { me->p.clear(); me->gone = false; } if (d == opp(s.u)) return false; if (d == s.u &&((off & OFF_JUMP) || heavy(L->nb(s.c, opp(s.u))))) return false;
        if (s.c == L->start.c && s.u == L->start.u && d == L->start.d && L->doors.empty()) return false;   // that is where the carpet you came on lies
        const int q = L->nb(s.c, d), i = q < 0 || shut(s.c, d) ? -1 : itemAt(q); if (cargo) { cargo->item = -1; cargo->p.clear(); cargo->ride.clear(); }
        if (i >= 0) { const Item a = s.it[i]; if ((off & OFF_PUSH) || ((off & OFF_LONG) && a.l) || ((off & OFF_CRATE) && !a.l && a.k == I_CRATE)) return false; if (!travel(i, d, cargo)) { if (cargo) cargo->item = -1; return false; } if (a.k == I_PARCEL && s.it[i].c == GONE) { s = was; lost = true; return false; } if (!(off & OFF_RIDE)) carry(i, a, d, cargo); if ((off & OFF_STACK) && piled(i)) { s = was; return false; } }
        if (!travel(-1, d, me)) { if (lost) { s = was; return false; } if (me) me->p.clear(); if (i < 0) return false; }
        power(); return true;
    }
    // Usually he has to get to the mat himself. Where they are waiting for a parcel, the parcel has to
    int delivered() const { for (int i = 0; i < s.n; i++) if (s.it[i].k == I_PARCEL && s.it[i].c == L->mat.c && s.it[i].u == L->mat.u) return i; return -1; }
    bool won() const { for (int i = 0; i < s.n; i++) if (s.it[i].k == I_PARCEL) return delivered() >= 0; return s.c == L->mat.c && s.u == L->mat.u; }
};

// Islands are written down with one free cell around them. This gives them the room they are played in.
static void widen(Island& L) {
    Island o = Island(); const int m = PAD - 1; for (int a = 0; a < 3; a++) o.n[a] = L.n[a] + 2 * m; auto mv = [&](int c) { int p[3]; L.xyz(c, p); return (u16)o.at(p[0] + m, p[1] + m, p[2] + m); };
    for (int c = 0; c < L.cells(); c++) { const int q = mv(c); o.t[q] = L.t[c]; o.arg[q] = L.arg[c]; o.fe[q] = L.fe[c]; } o.start = L.start; o.mat = L.mat; o.pads = L.pads; o.exits = L.exits; o.s0 = L.s0; o.start.c = mv(o.start.c); o.mat.c = mv(o.mat.c); o.s0.c = o.start.c; for (Spot& p : o.pads) p.c = mv(p.c); for (Spot& p : o.exits) p.c = mv(p.c); for (int i = 0; i < o.s0.n; i++) o.s0.it[i].c = mv(o.s0.it[i].c); o.index(); L = o;
}

// Puts fences on a flat piece of the lines between cells: all that lie in the plane where axis a is k, from lo to hi in the other two, as far as there is ground
// to stand on. Across a rock that makes a ring round all of its sides. gate: only change what is a fence already
static int railPlane(Island& L, int a, int k, const int* lo, const int* hi, int v, bool gate) {
    int n = 0; for (int s = 1; s < 3; s++) { const int e = (a + s) % 3, t = (a + 3 - s) % 3; int q[3]; q[a] = k; if (k < 1 || k >= L.n[a]) return 0;   // e: the way the line runs, t: the third one
        for (q[e] = tmax(0, lo[e]); q[e] <= tmin(L.n[e] - 1, hi[e]); q[e]++) for (q[t] = tmax(1, lo[t]); q[t] <= tmin(L.n[t] - 1, hi[t] + 1); q[t]++) {
            const int c = L.at(q[0], q[1], q[2]), A = L.hop(a), T = L.hop(t); auto rock = [&](int x) { return L.t[x] == T_ROCK; }; auto open_ = [&](int x) { return L.t[x] == T_EMPTY; }; const int R[4] = { rock(c), rock(c - A), rock(c - T), rock(c - A - T) }, E = open_(c) + open_(c - A) + open_(c - T) + open_(c - A - T), sum = R[0] + R[1] + R[2] + R[3];
            if (sum + E != 4 || !(sum == 1 || (sum == 2 && R[0] == R[1]))) continue; if (gate && L.fence(c, e) != F_FENCE) continue; L.setFence(c, e, v); n++; } }
    return n;
}

// ---- islands as text:"nx ny nz cells P.. M.. I.. Q.. X.. F.."
static const char* CHARS = ".#=o123abcABCDEFuvwxyzRSTHIJKL";   // H to L: a house, and the things that grow and stand about on the first planet: tree, bush, lamp, mushroom
static inline void tileOf(char ch, u8& t, u8& a) { t = T_EMPTY; a = 0; const char* p = strchr(CHARS, ch); const int i = p ? (int)(p - CHARS) : 0; if (i < 4) t = (u8)i; else if (i < 7) { t = T_BRIDGE; a = i - 4; } else if (i < 10) { t = T_DOOR; a = i - 7; } else if (i < 13) { t = T_GRAV; a = i - 10; } else if (i < 16) { t = T_ANTI; a = i - 13; } else if (i < 22) { t = T_EMIT; a = i - 16; } else if (i < 25) { t = T_RECV; a = i - 22; } else { t = T_HOUSE; a = i - 25; } }
static inline char charOf(u8 t, u8 a) { static const int B[11] = { 0, 1, 2, 3, 4, 7, 10, 13, 16, 22, 25 }; return CHARS[B[t] + (t < T_BRIDGE ? 0 : a)]; }

static std::string islandText(const Island& L) {
    char b[80]; snprintf(b, sizeof b, "%d %d %d ", L.n[0], L.n[1], L.n[2]); std::string s = b; for (int c = 0; c < L.cells(); c++) s += charOf(L.t[c], L.arg[c]);
    snprintf(b, sizeof b, " P %d %d %d M %d %d 0", L.start.c, L.start.u, L.start.d, L.mat.c, L.mat.u); s += b;
    for (int i = 0; i < L.s0.n; i++) { const Item& m = L.s0.it[i]; snprintf(b, sizeof b, " I %d %d %d %d", m.c, m.u, m.pl, m.k + m.l * 8); s += b; }
    for (const Spot& p : L.pads) { snprintf(b, sizeof b, " Q %d %d %d", p.c, p.u, p.d); s += b; } for (const Spot& p : L.exits) { snprintf(b, sizeof b, " X %d %d %d", p.c, p.u, p.d); s += b; }
    for (int c = 0; c < L.cells(); c++) for (int a = 0; a < 3; a++) if (const int v = L.fence(c, a)) { snprintf(b, sizeof b, " F %d %d %d", c, a, v); s += b; } return s;
}
static bool parseIsland(const char* t, Island& L) {
    L = Island(); int k = 0; if (sscanf(t, "%d %d %d %n", &L.n[0], &L.n[1], &L.n[2], &k) < 3) return false; for (int a : L.n) if (a < 3 || a > MAXD) return false; t += k; if ((int)strlen(t) < L.cells()) return false;
    for (int c = 0; c < L.cells(); c++) tileOf(t[c], L.t[c], L.arg[c]); t += L.cells(); char ch; int a, b, d, e, n;
    while (sscanf(t, " %c %d %d %d%n", &ch, &a, &b, &d, &n) == 4) { t += n; Spot p = { (u16)a, (u8)b, (u8)d }; if (a < 0 || a >= L.cells()) return false; if (ch == 'P') L.start = p; if (ch == 'M') L.mat = p; if (ch == 'Q') L.pads.push_back(p); if (ch == 'X') L.exits.push_back(p); if (ch == 'F' && b < 3) L.setFence(a, b, d); if (ch == 'I') { if (sscanf(t, " %d%n", &e, &n) != 1 || L.s0.n >= MAXI) return false; t += n; L.s0.it[L.s0.n++] = { (u16)a, (u8)b, (u8)d, (u8)(e & 7), (u8)(e >> 3) }; } }
    L.s0.c = L.start.c; L.s0.u = L.start.u; L.index(); return true;
}
