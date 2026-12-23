// sim.h - the rules. The board contains one piece that is the board itself: you.
// Whatever moves into one of your sides goes in through the door on that side and arrives on the board.
// Whatever is pushed off the board through a door comes out of you, on the side that door is facing.
// A board can also hold a spare: a second copy of you that sleeps. It is pushed like a crate, and when it is stuck things go into it. Nothing comes out of it.
#pragma once
#include "base.h"

enum { DN, DE, DS, DW };
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
enum Tile : u8 { T_FLOOR, T_WALL, T_GOAL, T_PAD, T_CW, T_CCW, T_MIRROR };
enum { OFF_SWALLOW = 1, OFF_SPIT = 2, OFF_TURN = 4, OFF_MIRROR = 8, OFF_SPARE = 16 };
static const int MAXN = 9, MAXO = 7;

struct Level { int n = 0; u8 t[MAXN * MAXN] = {}; int door[4] = { -1, -1, -1, -1 }; };   // door: position along each side, or -1
struct State { u8 you = 0, o = 0, m = 0, no = 0, nb = 0, sp = 0; u8 at[MAXO] = {}; };    // at: the spare if sp, then crates, then barrels (the last nb)
struct Seg { int obj; int from, to, up, down; float t0, t1; int dir, via; };             // one stretch of an animation. up: leaves you, down: goes into you, or into the spare where that bit of via is set
struct Step { std::vector<Seg> seg; bool moved = false, pushed = false, into = false; int swallow = 0, spit = 0, flipped = 0, spun = 0, sub = 0; };   // into: you went into the spare. sub: pieces that did

static inline int l2w(int d, int o, int m) { return ((m ? 4 - d : d) + o) & 3; }
static inline int w2l(int w, int o, int m) { int d = (w - o) & 3; return m ? (4 - d) & 3 : d; }
static inline int doorCell(const Level& L, int side) { int k = L.door[side], n = L.n; if (k < 0) return -1; return side == DN ? k : side == DS ? (n - 1) * n + k : side == DW ? k * n : k * n + n - 1; }

struct Sim {
    const Level* L; State s; int off = 0; Step* rec = 0; int mv[24], md[24], nm = 0; int swallow = 0, spit = 0, sub = 0;
    int objAt(int c) const { for (int i = 0; i < s.no; i++) if (s.at[i] == c) return i; return -1; }
    // where does something standing on cell c end up when it moves one step in direction d? false: nowhere
    bool target(int& c, int& d, int& up, int& down) {
        up = down = 0; int n = L->n;
        for (int guard = 0; guard < 6; guard++) {
            int x = c % n + DX[d], y = c / n + DY[d];
            if (x < 0 || y < 0 || x >= n || y >= n) { if (off & OFF_SPIT) return false; if (doorCell(*L, d) != c) return false; up++; c = s.you; d = l2w(d, s.o, s.m); continue; }
            c = y * n + x; if (L->t[c] == T_WALL) return false;
            return through(c, d, down);
        }
        return false;
    }
    bool through(int& c, int& d, int& down) { while (c == s.you) { if (off & OFF_SWALLOW) return false; int side = w2l((d + 2) & 3, s.o, s.m); if (L->door[side] < 0 || ++down > 4) return false; c = doorCell(*L, side); d = (side + 2) & 3; } return true; }
    // Piece i (you: -1) is about to land on cell c. Whatever is there gets pushed on. If that fails and it is the spare, the way leads into the spare.
    bool arrive(int i, int& c, int& d, int& down, int& via, int depth) {
        for (int g = 0; g < 4; g++) {
            int j = objAt(c); if (j < 0) return true; if (j == i) return false; const State old = s; const int n0 = nm, sw = swallow, sr = spit, sb = sub; const size_t rs = rec ? rec->seg.size() : 0; if (shove(j, d, depth + 1) && objAt(c) < 0) return true;
            s = old; nm = n0; swallow = sw; spit = sr; sub = sb; if (rec) rec->seg.resize(rs); const int side = (d + 2) & 3; if (!s.sp || j || !i || (off & OFF_SPARE) || L->door[side] < 0 || down > 3) return false;
            via |= 1 << down; down++; c = doorCell(*L, side); if (i < 0 ? c == s.you : !through(c, d, down)) return false; }
        return false;
    }
    static int bits(int v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
    bool shove(int i, int d, int depth) {
        if (depth > 10 || nm > 20) return false; int c = s.at[i], from = c, up, down, via = 0; if (!target(c, d, up, down) || !arrive(i, c, d, down, via, depth) || nm > 22) return false;
        s.at[i] = (u8)c; mv[nm] = i; md[nm++] = d; int b = bits(via); sub += b; swallow += down - b; spit += up; if (rec) { Seg g = { i, from, c, up, down, 0, 1, d, via }; rec->seg.push_back(g); } return true;
    }
    void roll() {   // barrels keep going until something stops them, straight through you if there is a way
        float t = 1; for (int k = 0; k < nm; k++) { int i = mv[k]; if (i < s.no - s.nb) continue; int d = md[k]; u32 seen[12] = {}; float u = t;
            for (;;) { int c = s.at[i], from = c, up, down; int key = c * 4 + d; if (seen[key >> 5] >> (key & 31) & 1) break; seen[key >> 5] |= 1u << (key & 31); if (!target(c, d, up, down) || objAt(c) >= 0) break; s.at[i] = c; swallow += down; spit += up; if (rec) { Seg g = { i, from, c, up, down, u, u + 0.5f, d, 0 }; rec->seg.push_back(g); } u += 0.5f; } }
    }
    bool step(int d) {
        State old = s; nm = 0; swallow = spit = sub = 0; if (rec) *rec = Step(); int n = L->n, x = s.you % n + DX[d], y = s.you / n + DY[d]; if (x < 0 || y < 0 || x >= n || y >= n) return false;
        int c = y * n + x; if (L->t[c] == T_WALL) return false; int i = objAt(c), in = 0, via = 0; const bool pushed = i >= 0;
        if (pushed) { int to = c, dir = d; if (arrive(-1, to, dir, in, via, 0)) c = to; // pushed along, or it was the spare and you went in
            else { // it is stuck, so it goes into you instead: you step onto its cell and it arrives at your door
                s = old; nm = 0; swallow = spit = sub = 0; if (rec) *rec = Step(); int side = w2l(d, s.o, s.m); if ((off & OFF_SWALLOW) || L->door[side] < 0) return false; int dc = doorCell(*L, side), dd = (side + 2) & 3, down = 1; via = in = 0; s.you = (u8)c; s.at[i] = 255;
                if (!through(dc, dd, down) || !arrive(i, dc, dd, down, via, 0)) { s = old; if (rec) *rec = Step(); return false; }
                s.at[i] = (u8)dc; mv[nm] = i; md[nm++] = dd; int b = bits(via); sub += b; swallow += down - b; if (rec) { Seg g = { i, c, dc, 0, down, 0, 1, dd, via }; rec->seg.push_back(g); }
            } }
        s.you = (u8)c; roll(); if (rec) { rec->moved = true; rec->into = in > 0; rec->pushed = pushed && !in; rec->swallow = swallow; rec->spit = spit; rec->sub = sub; }
        u8 t = L->t[c]; if (t == T_CW && !(off & OFF_TURN)) { s.o = (s.o + 1) & 3; if (rec) rec->spun = 1; } if (t == T_CCW && !(off & OFF_TURN)) { s.o = (s.o + 3) & 3; if (rec) rec->spun = -1; } if (t == T_MIRROR && !(off & OFF_MIRROR)) { s.m ^= 1; s.o = (4 - s.o) & 3; if (rec) rec->flipped = 1; } return true;
    }
    bool won() const { if (L->t[s.you] != T_PAD || s.o || s.m) return false; for (int i = 0; i < L->n * L->n; i++) if (L->t[i] == T_GOAL && objAt(i) < 0) return false; return true; }
};

// Text form: the outer ring is included, a gap in it is a door.
static bool parseLevel(const char* a, Level& L, State& s) {
    std::vector<std::string> r; std::string cur; for (const char* p = a; ; p++) { if (*p == '/' || !*p) { if (!cur.empty()) r.push_back(cur); cur.clear(); if (!*p) break; } else cur += *p; }
    L = Level(); s = State(); int n = (int)r.size() - 2, sp = -1; if (n < 3 || n > MAXN) return false; L.n = n; for (auto& q : r) if ((int)q.size() != n + 2) return false; std::vector<int> cr, ba; bool you = false;
    for (int i = 0; i < n; i++) { if (r[0][i + 1] != '#') L.door[DN] = i; if (r[n + 1][i + 1] != '#') L.door[DS] = i; if (r[i + 1][0] != '#') L.door[DW] = i; if (r[i + 1][n + 1] != '#') L.door[DE] = i; }
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { int c = y * n + x; char k = r[y + 1][x + 1]; u8 t = T_FLOOR; if (k == '#') t = T_WALL; if (k == 'x' || k == '*' || k == 'B' || k == 'Q' || k == 'Z') t = T_GOAL; if (k == 'S' || k == 'Z' || k == 'z') sp = c; if (k == 'E' || k == 'A' || k == 'e' || k == 'f' || k == 'z') t = T_PAD; if (k == '>') t = T_CW; if (k == '<') t = T_CCW; if (k == 'm') t = T_MIRROR; L.t[c] = t; if (k == 'o' || k == '*' || k == 'e') cr.push_back(c); if (k == 'b' || k == 'B' || k == 'f') ba.push_back(c); if (k == 'P' || k == 'A' || k == 'Q') { s.you = (u8)c; you = true; } }
    if (!you || cr.size() + ba.size() + (sp >= 0) > MAXO) return false; if (sp >= 0) { s.at[s.no++] = (u8)sp; s.sp = 1; } for (int c : cr) s.at[s.no++] = (u8)c; for (int c : ba) { s.at[s.no++] = (u8)c; s.nb++; } return true;
}
static std::string levelText(const Level& L, const State& s) {
    int n = L.n; std::string o; Sim q; q.L = &L; q.s = s;
    for (int y = -1; y <= n; y++) { if (y >= 0) o += '/'; for (int x = -1; x <= n; x++) { bool ex = x < 0 || x >= n, ey = y < 0 || y >= n; if (ex || ey) { bool gap = (y < 0 && !ex && L.door[DN] == x) || (y >= n && !ex && L.door[DS] == x) || (x < 0 && !ey && L.door[DW] == y) || (x >= n && !ey && L.door[DE] == y); o += gap ? '.' : '#'; continue; }
        int c = y * n + x, i = q.objAt(c); u8 t = L.t[c]; char k = ".#xE><m"[t]; if (i >= 0) k = i >= s.no - s.nb ? (t == T_GOAL ? 'B' : t == T_PAD ? 'f' : 'b') : (t == T_GOAL ? '*' : t == T_PAD ? 'e' : 'o'); if (!i && s.sp) k = t == T_GOAL ? 'Z' : t == T_PAD ? 'z' : 'S'; if (c == s.you) k = t == T_PAD ? 'A' : t == T_GOAL ? 'Q' : 'P'; o += k; } }
    return o;
}

// Breadth-first solver. Also explores a whole board for the level search.
static inline u64 packState(const State& s) {
    u8 a[MAXO]; memcpy(a, s.at, sizeof a); int nc = s.no - s.nb; auto sortr = [&](int b, int e) { for (int i = b + 1; i < e; i++) { u8 v = a[i]; int j = i; while (j > b && a[j - 1] > v) { a[j] = a[j - 1]; j--; } a[j] = v; } }; sortr(s.sp, nc); sortr(nc, s.no);
    u64 k = 1; k = k << 7 | s.you; k = k << 2 | s.o; k = k << 1 | s.m; for (int i = 0; i < s.no; i++) k = k << 7 | a[i]; return k;
}
static inline State unpackState(u64 k, int no, int nb, int sp) { State s; s.sp = (u8)sp; s.no = (u8)no; s.nb = (u8)nb; for (int i = no - 1; i >= 0; i--) { s.at[i] = k & 127; k >>= 7; } s.m = k & 1; k >>= 1; s.o = k & 3; k >>= 2; s.you = k & 127; return s; }

struct Search {
    std::vector<u64> key; std::vector<u32> par; std::vector<u16> dist; std::vector<u32> tab; u32 mask = 0; bool full = false;
    bool add(u64 k, u32 p, u16 d) {
        if (key.size() * 2 >= mask) { mask = mask ? mask * 2 + 1 : 4095; tab.assign((size_t)mask + 1, 0); for (u32 i = 0; i < key.size(); i++) { u32 h = hash(key[i]); while (tab[h]) h = (h + 1) & mask; tab[h] = i + 1; } }
        u32 h = hash(k); while (tab[h]) { if (key[tab[h] - 1] == k) return false; h = (h + 1) & mask; } tab[h] = (u32)key.size() + 1; key.push_back(k); par.push_back(p); dist.push_back(d); return true;
    }
    u32 hash(u64 k) const { k ^= k >> 31; k *= 0x9E3779B97F4A7C15ull; k ^= k >> 29; k *= 0xBF58476D1CE4E5B9ull; return (u32)(k >> 32) & mask; }
    // returns the index of the first winning state, or -1. With all=true it never stops early.
    int run(const Level& L, const State& s0, int off, size_t cap, bool all, volatile bool* stop = 0) {
        key.clear(); par.clear(); dist.clear(); tab.clear(); mask = 0; full = false; Sim q; q.L = &L; q.off = off; q.s = s0; add(packState(s0), 0xffffffffu, 0); if (!all && q.won()) return 0;
        for (u32 i = 0; i < key.size(); i++) { if (stop && *stop) return -1; State s = unpackState(key[i], s0.no, s0.nb, s0.sp); for (int d = 0; d < 4; d++) { q.s = s; if (!q.step(d)) continue; if (add(packState(q.s), i << 2 | d, dist[i] + 1) && !all && q.won()) return (int)key.size() - 1; } if (key.size() > cap) { full = true; return -1; } }
        return -1;
    }
    std::string path(int i) const { std::string r; while (par[i] != 0xffffffffu) { r += "NESW"[par[i] & 3]; i = (int)(par[i] >> 2); } std::reverse(r.begin(), r.end()); return r; }
};
struct Tally { int pushes = 0, runs = 0, swallow = 0, spit = 0, turns = 0, flips = 0, into = 0, sub = 0; bool wins = false; };
static Tally replay(const Level& L, const State& s0, const std::string& p) {
    Tally t; Sim q; q.L = &L; q.s = s0; Step st; q.rec = &st; int lastObj = -1, lastD = -1;
    for (char c : p) { int d = c == 'N' ? 0 : c == 'E' ? 1 : c == 'S' ? 2 : 3; if (!q.step(d)) return t; if (st.pushed) { t.pushes++; int o = st.seg.empty() ? -1 : st.seg.back().obj; if (o != lastObj || d != lastD) t.runs++; lastObj = o; lastD = d; } else lastD = -1; t.swallow += st.swallow; t.spit += st.spit; t.turns += st.spun != 0; t.flips += st.flipped; t.into += st.into; t.sub += st.sub; }
    t.wins = q.won(); return t;
}
