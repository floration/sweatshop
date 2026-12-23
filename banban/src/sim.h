// sim.h - the rules. The board contains one piece that is the board itself: you.
// Whatever moves into one of your sides goes in through the door on that side and arrives on the board.
// Whatever is pushed off the board through a door comes out of you, on the side that door is facing.
// A board can also hold a spare: a second copy of you that sleeps. It is pushed like a crate, and when it is stuck things go into it. Nothing comes out of it.
// Clingy ones hold on to you when you walk straight away from them. A shutter is a door that is only open while every button is held down.
// Lie down on a bed and the spare wakes up instead: from then on that one is you.
// A board can have a second side, underneath. Rolled edges on the left and right lead round to it. The side you stand on is always up, and only its doors work.
// Raised floor is one step up. Things fall off it but don't get onto it, except you, over a ladder that is pushed against it.
#pragma once
#include "base.h"

enum { DN, DE, DS, DW };
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
enum Tile : u8 { T_FLOOR, T_WALL, T_GOAL, T_PAD, T_CW, T_CCW, T_MIRROR, T_BUTTON, T_BED };
enum { OFF_SWALLOW = 1, OFF_SPIT = 2, OFF_TURN = 4, OFF_MIRROR = 8, OFF_SPARE = 16, OFF_CLING = 32, OFF_SHUT = 64, OFF_BED = 128, OFF_ROLL = 256, OFF_WRAP = 512, OFF_CLIMB = 1024 };
static const int MAXN = 9, MAXN2 = 7, MAXC = 98, MAXO = 7;   // MAXN2: the largest board with two sides. MAXC: cells on both

// Cells 0 to n*n-1 are the top, the next n*n the other side, seen as it looks when it is up. Going east round the edge you keep going east.
struct Level {
    int n = 0; bool two = false; u8 t[MAXC] = {}; bool hi[MAXC] = {}; int door[8] = { -1, -1, -1, -1, -1, -1, -1, -1 }; u8 shut = 0; u16 wr[2] = {};   // door: position along each side, or -1, and 4 more for the other side. shut: one bit for each door that is a shutter. wr: rows with a rolled edge, on the top's east and west
    int cells() const { return n * n * (two ? 2 : 1); } int face(int c) const { return c >= n * n; } bool seam(int f, int d, int y) const { return two && (d == DE || d == DW) && (wr[(d == DE) == (f == 0) ? 0 : 1] >> y & 1); }
    int next(int c, int d) const { const int nn = n * n, f = c / nn, q = c - f * nn, x = q % n + DX[d], y = q / n + DY[d]; if (x >= 0 && y >= 0 && x < n && y < n) return f * nn + y * n + x; return seam(f, d, y) ? (1 - f) * nn + y * n + (d == DE ? 0 : n - 1) : -1; }   // the cell one step on, or -1
    bool rise(int a, int b) const { return hi[b] && !hi[a]; }
};
struct State { u8 you = 0, o = 0, m = 0, no = 0, nb = 0, sp = 0, nk = 0, so = 0, sm = 0, nl = 0; u8 at[MAXO] = {}; };    // at: the spare if sp, then crates, ladders (nl), clingy ones (nk), barrels (nb). so, sm: how the spare is turned
struct Seg { int obj; int from, to, up, down; float t0, t1; int dir, via; };             // one stretch of an animation. up: leaves you, down: goes into you, or into the spare where that bit of via is set
struct Step {   // into: you went into the spare. sub: pieces that did. o1, so1: how you and the spare were turned before the floor turned you. mid: just before you swapped bodies. wrap: +1 or -1 if you went round the east or west edge
    std::vector<Seg> seg; bool moved = false, pushed = false, into = false, swap = false, climb = false; int swallow = 0, spit = 0, flipped = 0, spun = 0, sub = 0, pull = 0, flipped2 = 0, spun2 = 0, wrap = 0, fell = 0; u8 o1 = 0, m1 = 0, so1 = 0, sm1 = 0; State mid;
};

static inline int l2w(int d, int o, int m) { return ((m ? 4 - d : d) + o) & 3; }
static inline int w2l(int w, int o, int m) { int d = (w - o) & 3; return m ? (4 - d) & 3 : d; }
static inline int doorCell(const Level& L, int side, int f = 0) { int k = L.door[side + f * 4], n = L.n; if (k < 0) return -1; return f * n * n + (side == DN ? k : side == DS ? (n - 1) * n + k : side == DW ? k * n : k * n + n - 1); }
// a turned thing goes into something turned (its turn is now seen from in there), or comes out of it
static inline void turnIn(u8& o, u8& m, int bo, int bm) { o = (u8)((bm ? bo - o : o - bo) & 3); m ^= (u8)bm; }
static inline void turnOut(u8& o, u8& m, int bo, int bm) { o = (u8)((bm ? bo - o : bo + o) & 3); m ^= (u8)bm; }
static bool allHeld(const Level& L, const State& s) { bool any = false; for (int c = 0; c < L.cells(); c++) if (L.t[c] == T_BUTTON) { any = true; bool on = s.you == c; for (int i = 0; i < s.no; i++) on |= s.at[i] == c; if (!on) return false; } return any; }

struct Sim {
    const Level* L; State s; int off = 0; Step* rec = 0; int mv[24], md[24], nm = 0; int swallow = 0, spit = 0, sub = 0; bool held = false;
    int objAt(int c) const { for (int i = 0; i < s.no; i++) if (s.at[i] == c) return i; return -1; }
    bool clingy(int i) const { return i >= s.no - s.nb - s.nk && i < s.no - s.nb; }
    bool ladder(int i) const { return i >= s.no - s.nb - s.nk - s.nl && i < s.no - s.nb - s.nk; }
    int next(int c, int d) const { const int x = L->next(c, d); return x >= 0 && (off & OFF_WRAP) && L->face(x) != L->face(c) ? -1 : x; }
    // the cell inside this door, or -1 if nothing gets through. Only the doors of the side that is up count, and that is the side you stand on
    int gate(int side) const { const int f = L->face(s.you); if ((L->shut >> (side + f * 4) & 1) && !held) return -1; const int c = doorCell(*L, side, f); return c >= 0 && L->hi[c] ? -1 : c; }
    // where does something standing on cell c end up when it moves one step in direction d? false: nowhere
    bool target(int& c, int& d, int& up, int& down) {
        up = down = 0;
        for (int guard = 0; guard < 6; guard++) {
            const int x = next(c, d);
            if (x < 0) { if (off & OFF_SPIT) return false; if (gate(d) != c) return false; up++; c = s.you; d = l2w(d, s.o, s.m); continue; }
            if (L->t[x] == T_WALL || L->rise(c, x)) return false; c = x;
            return through(c, d, down);
        }
        return false;
    }
    bool through(int& c, int& d, int& down) { while (c == s.you) { if (off & OFF_SWALLOW) return false; int side = w2l((d + 2) & 3, s.o, s.m); if (gate(side) < 0 || ++down > 4) return false; c = gate(side); d = (side + 2) & 3; } return true; }
    // Piece i (you: -1) is about to land on cell c. Whatever is there gets pushed on. If that fails and it is the spare, the way leads into the spare.
    bool arrive(int i, int& c, int& d, int& down, int& via, int depth) {
        for (int g = 0; g < 4; g++) {
            int j = objAt(c); if (j < 0) return true; if (j == i) return false; const State old = s; const int n0 = nm, sw = swallow, sr = spit, sb = sub; const size_t rs = rec ? rec->seg.size() : 0; if (shove(j, d, depth + 1) && objAt(c) < 0) return true;
            s = old; nm = n0; swallow = sw; spit = sr; sub = sb; if (rec) rec->seg.resize(rs); if (!s.sp || j || !i || (off & OFF_SPARE) || down > 3) return false; const int side = w2l((d + 2) & 3, s.so, s.sm); if (gate(side) < 0) return false;
            via |= 1 << down; down++; c = gate(side); d = (side + 2) & 3; if (i < 0 ? c == s.you : !through(c, d, down)) return false; }
        return false;
    }
    static int bits(int v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
    void carry(int i, int up, int down) { if (i || !s.sp) return; for (int k = 0; k < up; k++) turnOut(s.so, s.sm, s.o, s.m); for (int k = 0; k < down; k++) turnIn(s.so, s.sm, s.o, s.m); }   // the spare went through you
    bool shove(int i, int d, int depth) {
        if (depth > 10 || nm > 20) return false; int c = s.at[i], from = c, up, down, via = 0; if (!target(c, d, up, down) || !arrive(i, c, d, down, via, depth) || nm > 22) return false;
        s.at[i] = (u8)c; carry(i, up, down); mv[nm] = i; md[nm++] = d; int b = bits(via); sub += b; swallow += down - b; spit += up; if (rec) { Seg g = { i, from, c, up, down, 0, 1, d, via }; rec->seg.push_back(g); } return true;
    }
    void roll() {   // barrels keep going until something stops them, straight through you if there is a way
        if (off & OFF_ROLL) return; float t = 1; for (int k = 0; k < nm; k++) { int i = mv[k]; if (i < s.no - s.nb) continue; int d = md[k]; u32 seen[14] = {}; float u = t;
            for (;;) { int c = s.at[i], from = c, up, down; int key = c * 4 + d; if (seen[key >> 5] >> (key & 31) & 1) break; seen[key >> 5] |= 1u << (key & 31); if (!target(c, d, up, down) || objAt(c) >= 0) break; s.at[i] = c; swallow += down; spit += up; if (rec) { Seg g = { i, from, c, up, down, u, u + 0.5f, d, 0 }; rec->seg.push_back(g); } u += 0.5f; } }
    }
    int cling(int c, int d) {   // you left cell c in direction d. A clingy one right behind you comes along, and one behind that holds on to it
        int k = 0; if (off & OFF_CLING) return 0;
        for (;;) { if (objAt(c) >= 0 || s.you == c) return k; const int b = next(c, (d + 2) & 3), j = b < 0 ? -1 : objAt(b); if (j < 0 || !clingy(j) || L->rise(b, c)) return k; for (int q = 0; q < nm; q++) if (mv[q] == j) return k; s.at[j] = (u8)c; if (rec) { Seg g = { j, b, c, 0, 0, 0, 1, d, 0 }; rec->seg.push_back(g); } k++; c = b; }
    }
    void floorTurn(int c, u8& o, u8& m, int& spun, int& flip) const { const u8 t = L->t[c]; if (t == T_CW && !(off & OFF_TURN)) { o = (o + 1) & 3; spun = 1; } if (t == T_CCW && !(off & OFF_TURN)) { o = (o + 3) & 3; spun = -1; } if (t == T_MIRROR && !(off & OFF_MIRROR)) { m ^= 1; o = (4 - o) & 3; flip = 1; } }
    void undoAll(const State& old) { s = old; nm = 0; swallow = spit = sub = 0; if (rec) *rec = Step(); }
    bool step(int d) {
        const State old = s; nm = 0; swallow = spit = sub = 0; held = !(off & OFF_SHUT) && L->shut && allHeld(*L, s); if (rec) *rec = Step(); int c = next(s.you, d); if (c < 0 || L->t[c] == T_WALL || L->rise(s.you, c)) return false;
        int i = objAt(c), in = 0, via = 0; bool pushed = i >= 0, climb = false;
        if (pushed && ladder(i) && !(off & OFF_CLIMB)) { // a ladder against a raised floor: up you go, two cells in one move
            int f = next(c, d), dir = d, dn = 0; if (f >= 0 && L->face(f) == L->face(c) && L->rise(c, f) && L->t[f] != T_WALL) { if (arrive(-1, f, dir, dn, via, 0) && !dn) { climb = true; pushed = nm > 0; c = f; } else { undoAll(old); via = 0; } } }
        if (pushed && !climb) { int to = c, dir = d; if (arrive(-1, to, dir, in, via, 0)) c = to; // pushed along, or it was the spare and you went in
            else { // it is stuck, so it goes into you instead: you step onto its cell and it arrives at your door
                undoAll(old); s.you = (u8)c; const int side = w2l(d, s.o, s.m); if ((off & OFF_SWALLOW) || gate(side) < 0) { s = old; return false; } int dc = gate(side), dd = (side + 2) & 3, down = 1; via = in = 0; s.at[i] = 255;
                if (!through(dc, dd, down) || !arrive(i, dc, dd, down, via, 0)) { s = old; if (rec) *rec = Step(); return false; }
                s.at[i] = (u8)dc; int b = bits(via); carry(i, 0, down); mv[nm] = i; md[nm++] = dd; sub += b; swallow += down - b; if (rec) { Seg g = { i, c, dc, 0, down, 0, 1, dd, via }; rec->seg.push_back(g); }
            } }
        s.you = (u8)c; for (int k = 0; k < in; k++) turnIn(s.o, s.m, s.so, s.sm); const int pull = in ? 0 : cling(old.you, d); roll(); const State flat = s; int sp1 = 0, fl1 = 0, sp2 = 0, fl2 = 0;
        if (s.sp && s.at[0] != old.at[0]) floorTurn(s.at[0], s.so, s.sm, sp2, fl2); floorTurn(c, s.o, s.m, sp1, fl1); const State mid = s; const bool bed = L->t[c] == T_BED && s.sp && !(off & OFF_BED); if (bed) { std::swap(s.you, s.at[0]); std::swap(s.o, s.so); std::swap(s.m, s.sm); }
        if (rec) { rec->moved = true; rec->into = in > 0; rec->pushed = pushed && !in; rec->swallow = swallow; rec->spit = spit; rec->sub = sub; rec->pull = pull; rec->spun = sp1; rec->flipped = fl1; rec->spun2 = sp2; rec->flipped2 = fl2; rec->o1 = flat.o; rec->m1 = flat.m; rec->so1 = flat.so; rec->sm1 = flat.sm; rec->swap = bed; rec->mid = mid;
            rec->climb = climb; rec->wrap = !in && L->face(c) != L->face(old.you) ? DX[d] : 0; rec->fell = !in && L->rise(c, old.you); for (auto& g : rec->seg) rec->fell += !g.up && !g.down && L->rise(g.to, g.from); }
        return true;
    }
    bool won() const { if (L->t[s.you] != T_PAD || s.o || s.m) return false; for (int i = 0; i < L->cells(); i++) if (L->t[i] == T_GOAL && objAt(i) < 0) return false; return true; }
};

// Text form: the outer ring is included. A gap in it is a door, a : is a shutter and a ~ (left and right only) a rolled edge.
// The other side comes after a |, and after a ^ come the raised cells, two digits each.
static bool parseLevel(const char* a, Level& L, State& s) {
    L = Level(); s = State(); std::string all = a, high; size_t p = all.find('^'); if (p != std::string::npos) { high = all.substr(p + 1); all.resize(p); } std::string part[2]; p = all.find('|'); part[0] = all.substr(0, p); if (p != std::string::npos) { part[1] = all.substr(p + 1); L.two = true; }
    int sp = -1; std::vector<int> cr, cl, ba, la; bool you = false; auto one = [](char k, const char* set) { return strchr(set, k) != 0; };
    for (int f = 0; f < (L.two ? 2 : 1); f++) {
        std::vector<std::string> r; std::string cur; for (char k : part[f]) { if (k == '/') { if (!cur.empty()) r.push_back(cur); cur.clear(); } else cur += k; } if (!cur.empty()) r.push_back(cur);
        const int n = (int)r.size() - 2; if (n < 3 || n > (L.two ? MAXN2 : MAXN) || (f && n != L.n)) return false; L.n = n; for (auto& q : r) if ((int)q.size() != n + 2) return false;
        for (int i = 0; i < n; i++) { const char g[4] = { r[0][i + 1], r[i + 1][n + 1], r[n + 1][i + 1], r[i + 1][0] }; for (int d = 0; d < 4; d++) { const int b = d + f * 4; if (g[d] == '~') { if (L.two && (d & 1)) L.wr[(d == DE) == (f == 0) ? 0 : 1] |= 1 << i; } else if (g[d] != '#') { L.door[b] = i; L.shut = (u8)((L.shut & ~(1 << b)) | (g[d] == ':') << b); } } }
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { int c = f * n * n + y * n + x; char k = r[y + 1][x + 1]; u8 t = T_FLOOR; if (k == '#') t = T_WALL; if (one(k, "x*BQZCL")) t = T_GOAL; if (one(k, "SZz")) sp = c; if (one(k, "EAefzqy")) t = T_PAD; if (k == '>') t = T_CW; if (k == '<') t = T_CCW; if (k == 'm') t = T_MIRROR; if (k == '_') t = T_BUTTON; if (k == 'w') t = T_BED; L.t[c] = t; if (one(k, "o*e")) cr.push_back(c); if (one(k, "lLy")) la.push_back(c); if (one(k, "cCq")) cl.push_back(c); if (one(k, "bBf")) ba.push_back(c); if (one(k, "PAQ")) { s.you = (u8)c; you = true; } }
    }
    if (high.size() & 1) return false; for (size_t i = 0; i < high.size(); i += 2) { if (high[i] < '0' || high[i] > '9' || high[i + 1] < '0' || high[i + 1] > '9') return false; const int c = (high[i] - '0') * 10 + high[i + 1] - '0'; if (c >= L.cells()) return false; if (L.t[c] != T_WALL) L.hi[c] = true; }
    for (int b = 0; b < 8; b++) if (L.door[b] >= 0 && L.seam(b / 4, b & 3, L.door[b])) { L.door[b] = -1; L.shut &= ~(1 << b); }
    if (!you || cr.size() + cl.size() + ba.size() + la.size() + (sp >= 0) > MAXO) return false; if (sp >= 0) { s.at[s.no++] = (u8)sp; s.sp = 1; } for (int c : cr) s.at[s.no++] = (u8)c; for (int c : la) { s.at[s.no++] = (u8)c; s.nl++; } for (int c : cl) { s.at[s.no++] = (u8)c; s.nk++; } for (int c : ba) { s.at[s.no++] = (u8)c; s.nb++; } return true;
}
static char cellChar(const Level& L, const State& s, int c) { Sim q; q.L = &L; q.s = s; const int i = q.objAt(c); const u8 t = L.t[c]; char k = ".#xE><m_w"[t]; const int w = t == T_GOAL ? 1 : t == T_PAD ? 2 : 0; if (i >= 0) k = i >= s.no - s.nb ? "bBf"[w] : q.clingy(i) ? "cCq"[w] : q.ladder(i) ? "lLy"[w] : !i && s.sp ? "SZz"[w] : "o*e"[w]; if (c == s.you) k = "PQA"[w]; return k; }
static char rimChar(const Level& L, int f, int x, int y) { const int n = L.n; const bool ex = x < 0 || x >= n, ey = y < 0 || y >= n; const int d = ex && ey ? -1 : y < 0 ? DN : y >= n ? DS : x < 0 ? DW : DE; if (d >= 0 && ex && L.seam(f, d, y)) return '~'; const bool gap = d >= 0 && L.door[d + f * 4] == (ey ? x : y); return !gap ? '#' : L.shut >> (d + f * 4) & 1 ? ':' : '.'; }
static std::string levelText(const Level& L, const State& s) {
    int n = L.n; std::string o; for (int f = 0; f < (L.two ? 2 : 1); f++) { if (f) o += '|'; for (int y = -1; y <= n; y++) { if (y >= 0) o += '/'; for (int x = -1; x <= n; x++) o += x < 0 || y < 0 || x >= n || y >= n ? rimChar(L, f, x, y) : cellChar(L, s, f * n * n + y * n + x); } }
    bool any = false; for (int c = 0; c < L.cells(); c++) if (L.hi[c]) { if (!any) o += '^'; any = true; o += (char)('0' + c / 10); o += (char)('0' + c % 10); } return o;
}
// takes out what can't be used: doors onto walls or raised floor, rolled edges that lead into a wall
static void cleanLevel(Level& L) { const int n = L.n; for (int b = 0; b < 8; b++) if (L.door[b] >= 0) { const int c = doorCell(L, b & 3, b / 4); if (c >= L.cells() || L.t[c] == T_WALL || L.hi[c]) { L.door[b] = -1; L.shut &= ~(1 << b); } } if (!L.two) { L.wr[0] = L.wr[1] = 0; return; } for (int y = 0; y < n; y++) { if (L.t[y * n + n - 1] == T_WALL || L.t[n * n + y * n] == T_WALL) L.wr[0] &= ~(1 << y); if (L.t[y * n] == T_WALL || L.t[n * n + y * n + n - 1] == T_WALL) L.wr[1] &= ~(1 << y); } }

// Breadth-first solver. Also explores a whole board for the level search.
static inline u64 packState(const State& s) {
    u8 a[MAXO]; memcpy(a, s.at, sizeof a); int nc = s.no - s.nb, nk = nc - s.nk, nl = nk - s.nl; auto sortr = [&](int b, int e) { for (int i = b + 1; i < e; i++) { u8 v = a[i]; int j = i; while (j > b && a[j - 1] > v) { a[j] = a[j - 1]; j--; } a[j] = v; } }; sortr(s.sp, nl); sortr(nl, nk); sortr(nk, nc); sortr(nc, s.no);
    u64 k = 1; k = k << 7 | s.you; k = k << 2 | s.o; k = k << 1 | s.m; if (s.sp) k = k << 3 | s.so << 1 | s.sm; for (int i = 0; i < s.no; i++) k = k << 7 | a[i]; return k;
}
static inline State unpackState(u64 k, const State& like) { State s = like; for (int i = s.no - 1; i >= 0; i--) { s.at[i] = k & 127; k >>= 7; } if (s.sp) { s.sm = k & 1; k >>= 1; s.so = k & 3; k >>= 2; } s.m = k & 1; k >>= 1; s.o = k & 3; k >>= 2; s.you = k & 127; return s; }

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
        for (u32 i = 0; i < key.size(); i++) { if (stop && *stop) return -1; State s = unpackState(key[i], s0); for (int d = 0; d < 4; d++) { q.s = s; if (!q.step(d)) continue; if (add(packState(q.s), i << 2 | d, dist[i] + 1) && !all && q.won()) return (int)key.size() - 1; } if (key.size() > cap) { full = true; return -1; } }
        return -1;
    }
    std::string path(int i) const { std::string r; while (par[i] != 0xffffffffu) { r += "NESW"[par[i] & 3]; i = (int)(par[i] >> 2); } std::reverse(r.begin(), r.end()); return r; }
};
struct Tally { int pushes = 0, runs = 0, swallow = 0, spit = 0, turns = 0, flips = 0, into = 0, sub = 0, pulls = 0, swaps = 0, gates = 0, climbs = 0, wraps = 0; bool wins = false; };
static Tally replay(const Level& L, const State& s0, const std::string& p) {
    Tally t; Sim q; q.L = &L; q.s = s0; Step st; q.rec = &st; int lastObj = -1, lastD = -1; bool gate = allHeld(L, s0);
    for (char c : p) { int d = c == 'N' ? 0 : c == 'E' ? 1 : c == 'S' ? 2 : 3; if (!q.step(d)) return t; if (st.pushed) { t.pushes++; int o = st.seg.empty() ? -1 : st.seg.back().obj; if (o != lastObj || d != lastD) t.runs++; lastObj = o; lastD = d; } else lastD = -1; t.swallow += st.swallow; t.spit += st.spit; t.turns += st.spun != 0; t.flips += st.flipped; t.into += st.into; t.sub += st.sub; t.pulls += st.pull > 0; t.swaps += st.swap; t.climbs += st.climb; t.wraps += st.wrap != 0; const bool g = allHeld(L, q.s); t.gates += L.shut && g != gate; gate = g; }
    t.wins = q.won(); return t;
}
