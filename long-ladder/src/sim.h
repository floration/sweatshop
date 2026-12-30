// sim.h - the rules, and nothing but the rules. The game, the solver and the level search all use this one file.
// You stand on one tile. The ladder is a straight line of LEN tiles at shoulder height and you are always at one of them (the grip).
// Only the ladder pushes: with empty hands a crate is just a wall. A crate needs plain ground behind it, one tile, and nothing on it.
#pragma once
#include <stdint.h>
#include <string.h>
#include <vector>
#include <string>
#include <algorithm>

static const int LEN = 5, MAXC = 5, MAXT = 128;
enum { T_FLOOR, T_WALL, T_WATER, T_FENCE };
enum { MV_RIGHT, MV_DOWN, MV_LEFT, MV_UP, MV_SLIDE_POS, MV_SLIDE_NEG, MV_CW, MV_CCW, MV_LADDER, MV_N };   // slide: toward +x or +y, or the other way
enum { WHY_NONE, WHY_WALL, WHY_CRATE, WHY_LOW, WHY_END, WHY_HANDS, WHY_REST, WHY_FAR, WHY_OVERWATER };
// what the checks take away, to prove a level needs it
enum { R_NOTURN = 1, R_NOSHIFT = 2, R_NOSHIFTPUSH = 4, R_NOPUSH = 8, R_NODROP = 16, R_SAMEGRIP = 32, R_LOWHIGH = 64, R_NOBRIDGE = 128, R_NOREGRIP = 256, R_NOACROSS = 512 };   // no regrip: no sliding and no putting down, the two ways to hold it somewhere else

struct Board { int w = 0, h = 0; uint8_t t[MAXT] = {}; int x(int i) const { return i % w; } int y(int i) const { return i / w; } };
struct St {
    uint8_t p = 0, l = 0, ax = 0, held = 1, n = 0, red = 1, c[MAXC] = {}, drop = 0;   // l: the ladder's tile with the smallest x or y. red: the painted end is the far one (+). drop: grip when it was put down
    int step(const Board& b) const { return ax ? b.w : 1; }
    int tile(const Board& b, int k) const { return l + k * step(b); }
    int on(const Board& b, int i) const { for (int k = 0; k < LEN; k++) if (tile(b, k) == i) return k; return -1; }
    int crate(int i) const { for (int k = 0; k < n; k++) if (c[k] == i) return k; return -1; }
};
struct Info { int why = 0; std::vector<int> bad, sweep; int npush = 0, push[MAXC] = {}; int turned = 0; };   // bad: the tiles in the way. push: which crates moved

// may something stand between x, y and x+dx, y+dy without leaving the board
static inline int nextTile(const Board& b, int i, int dx, int dy) { int x = b.x(i) + dx, y = b.y(i) + dy; return x < 0 || y < 0 || x >= b.w || y >= b.h ? -1 : y * b.w + x; }
static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 };

// the tiles a quarter turn passes over, both halves, without the one you stand on. The far corner of a big swing is out of reach.
static void sweepTiles(const Board& b, const St& s, bool cw, std::vector<int>& out) {
    out.clear(); int k = s.on(b, s.p), ex = s.ax ? 0 : 1, ey = s.ax ? 1 : 0, fx = cw ? -ey : ey, fy = cw ? ex : -ex;
    for (int half = 0; half < 2; half++) {
        int n = half ? k : LEN - 1 - k, q = half ? -1 : 1;
        for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) {
            if (!i && !j) continue; float u = i > 0 ? i - .5f : 0, v = j > 0 ? j - .5f : 0; if (u * u + v * v >= (n + .46f) * (n + .46f)) continue;
            out.push_back(nextTile(b, s.p, q * (i * ex + j * fx), q * (i * ey + j * fy)));
        }
    }
}
static bool stepSim(const Board& b, const St& s, int mv, St& o, Info* info = 0, int rules = 0) {
    if (rules & R_NOREGRIP) rules |= R_NOSHIFT | R_NODROP; o = s; Info dummy; Info& I = info ? *info : dummy; if (info) *info = Info(); auto no = [&](int why, int i) { if (!I.why) I.why = why; if (info && i >= 0) I.bad.push_back(i); return false; };
    // the ladder goes one tile over, pushing what it meets. Collects everything that is in the way, not only the first thing.
    auto shove = [&](int dx, int dy, bool slide) {
        bool ok = true; for (int k = 0; k < LEN; k++) {
            int from = s.tile(b, k), q = nextTile(b, from, dx, dy); if (q < 0) { ok = no(WHY_WALL, from); continue; } if (b.t[q] == T_WALL) { ok = no(WHY_WALL, q); continue; } if ((rules & R_LOWHIGH) && b.t[q] != T_FLOOR) { ok = false; continue; }
            int c = s.crate(q); if (c < 0) continue; int r = nextTile(b, q, dx, dy); if (rules & R_NOACROSS) { int g = s.on(b, s.p), lo = 0; for (int j = std::min(g, k) + 1; j < std::max(g, k); j++) lo |= b.t[s.tile(b, j)] == T_WATER; if (lo) { ok = false; continue; } }
            if ((rules & R_NOPUSH) || (slide && (rules & R_NOSHIFTPUSH)) || r < 0 || b.t[r] != T_FLOOR || s.crate(r) >= 0) { ok = no(WHY_CRATE, q); if (info && r >= 0 && (b.t[r] != T_FLOOR || s.crate(r) >= 0)) I.bad.push_back(r); continue; }
            o.c[c] = (uint8_t)r; I.push[I.npush++] = c;
        } return ok;
    };
    if (mv < 4) {
        int q = nextTile(b, s.p, DX[mv], DY[mv]); if (q < 0) return no(WHY_WALL, -1);
        if (!s.held) { if (s.crate(q) >= 0) return no(WHY_CRATE, q); if (b.t[q] == T_WALL) return no(WHY_WALL, q); if (b.t[q] != T_FLOOR && s.on(b, q) < 0) return no(WHY_LOW, q); o.p = (uint8_t)q; return true; }
        bool ok = true; if (b.t[q] == T_WATER || b.t[q] == T_FENCE) ok = no(WHY_LOW, q); if (!shove(DX[mv], DY[mv], false)) ok = false; if (!ok) { std::vector<int> bad = I.bad; int why = I.why; o = s; I.npush = 0; I.bad = bad; I.why = why; return false; }
        o.p = (uint8_t)q; o.l = (uint8_t)(s.l + DX[mv] + DY[mv] * b.w); return true;
    }
    if (mv == MV_SLIDE_POS || mv == MV_SLIDE_NEG) {
        if (!s.held) return no(WHY_HANDS, -1); if (rules & R_NOSHIFT) return false; int q = mv == MV_SLIDE_POS ? 1 : -1, k = s.on(b, s.p); if (k - q < 0 || k - q >= LEN) return no(WHY_END, s.p);
        if (!shove(s.ax ? 0 : q, s.ax ? q : 0, true)) { o = s; I.npush = 0; return false; } o.l = (uint8_t)(s.l + q * s.step(b)); return true;
    }
    if (mv == MV_CW || mv == MV_CCW) {
        if (!s.held) return no(WHY_HANDS, -1); if (rules & R_NOTURN) return false; static thread_local std::vector<int> sw; sweepTiles(b, s, mv == MV_CW, sw); if (info) I.sweep = sw; bool ok = true;
        for (int i : sw) { if (i < 0) { ok = no(WHY_WALL, -1); if (!info) return false; } else if (b.t[i] == T_WALL || ((rules & R_LOWHIGH) && b.t[i] != T_FLOOR)) { ok = no(WHY_WALL, i); if (!info) return false; } else if (s.crate(i) >= 0) { ok = no(WHY_CRATE, i); if (!info) return false; } } if (!ok) return false;
        int k = s.on(b, s.p); bool flip = (mv == MV_CW) == (s.ax == 1); int k2 = flip ? LEN - 1 - k : k; o.ax = !s.ax; o.l = (uint8_t)(s.p - k2 * o.step(b)); if (flip) o.red = !s.red; I.turned = mv == MV_CW ? 1 : -1; return true;
    }
    if (rules & R_NODROP) return false;
    if (s.held) {   // it must lie flat: not on a fence, and both its ends on land
        bool ok = true; for (int k = 0; k < LEN; k++) { int i = s.tile(b, k); if (b.t[i] == T_FENCE) ok = no(WHY_REST, i); if (b.t[i] == T_WATER && (k == 0 || k == LEN - 1 || (rules & R_NOBRIDGE))) ok = no(WHY_REST, i); } if (!ok) return false; o.held = 0; o.drop = (uint8_t)s.on(b, s.p); return true;
    }
    int k = s.on(b, s.p), q = s.p; if (k < 0) for (int d = 0; d < 4 && k < 0; d++) { q = nextTile(b, s.p, DX[d], DY[d]); if (q >= 0) k = s.on(b, q); }   // off a straight line, at most one neighbor is on it
    if (k < 0) return no(WHY_FAR, -1); if (b.t[q] != T_FLOOR) return no(WHY_OVERWATER, q); if ((rules & R_SAMEGRIP) && k != s.drop) return false; o.p = (uint8_t)q; o.held = 1; o.drop = 0; return true;
}

// ---- levels as text: # wall  . ground  ~ water  = fence  o crate; the ladder lies on ground tiles written H, you are @, its painted end is R
struct Level { const char* name; const char* job; int prop, px, py; const char* map; int gx, gy, gax; int needs; const char* trick; };   // goal: the ladder's first tile and direction
static bool parseMap(const char* m, Board& b, St& s) {
    b = Board(); s = St(); std::vector<std::string> r(1); for (; *m; m++) { if (*m == '\n' || *m == '|') r.push_back(""); else r.back() += *m; } while (!r.empty() && r.back().empty()) r.pop_back(); b.h = (int)r.size(); if (!b.h) return false; b.w = (int)r[0].size(); if (b.w * b.h > MAXT) return false; std::vector<int> L; int red = -1, me = -1;
    for (int y = 0; y < b.h; y++) { if ((int)r[y].size() != b.w) return false; for (int x = 0; x < b.w; x++) { char c = r[y][x]; int i = y * b.w + x; b.t[i] = c == '#' ? T_WALL : c == '~' || c == 'h' ? T_WATER : c == '=' || c == 'f' ? T_FENCE : T_FLOOR; if (c == 'o') { if (s.n >= MAXC) return false; s.c[s.n++] = (uint8_t)i; } if (strchr("HR@Zhf", c)) L.push_back(i); if (c == 'R' || c == 'Z') red = i; if (c == '@' || c == 'Z') me = i; } }   // Z: you, holding the painted end. h, f: the ladder over water or a fence
    if ((int)L.size() != LEN || me < 0) return false; s.l = (uint8_t)L[0]; s.p = (uint8_t)me; s.ax = L[1] - L[0] != 1; s.red = red != L[0]; for (int k = 0; k < LEN; k++) if (L[k] != s.tile(b, k)) return false; return true;
}
static bool solved(const St& s, int gl, int gax) { return s.held && s.l == gl && s.ax == gax; }

// ---- the solver: breadth first over everything that can be reached
struct Solver {
    std::vector<uint64_t> tab; std::vector<uint32_t> idx; std::vector<St> st; std::vector<int> from; std::vector<uint8_t> mv; std::vector<int> dist; bool full = false; int best[2][MAXT];
    static uint64_t key(const St& s, bool drop) { uint8_t c[MAXC]; memcpy(c, s.c, MAXC); for (int i = 1; i < s.n; i++) for (int j = i; j > 0 && c[j] < c[j - 1]; j--) std::swap(c[j], c[j - 1]); uint64_t k = s.p | (uint64_t)s.l << 7 | (uint64_t)s.ax << 14 | (uint64_t)s.held << 15; for (int i = 0; i < s.n; i++) k |= (uint64_t)c[i] << (16 + 7 * i); if (drop && !s.held) k |= (uint64_t)s.drop << 51; return k + 1; }
    bool put(const St& s, int f, int m, int d, bool dr) { uint64_t k = key(s, dr), h = k * 0x9E3779B97F4A7C15ull; h ^= h >> 29; size_t mask = tab.size() - 1, i = h & mask; while (tab[i]) { if (tab[i] == k) return false; i = (i + 1) & mask; } tab[i] = k; st.push_back(s); from.push_back(f); mv.push_back((uint8_t)m); dist.push_back(d); if (s.held && best[s.ax][s.l] < 0) best[s.ax][s.l] = (int)st.size() - 1; return true; }
    // finds the first way to every place the ladder can be held in; stops early at the goal if there is one
    int run(const Board& b, const St& s0, int rules = 0, int gl = -1, int gax = 0, size_t cap = 400000) {
        size_t n = 1024; while (n < cap * 2) n *= 2; tab.assign(n, 0); st.clear(); from.clear(); mv.clear(); dist.clear(); full = false; memset(best, -1, sizeof best); const bool dr = (rules & R_SAMEGRIP) != 0; put(s0, -1, 0, 0, dr);
        for (size_t i = 0; i < st.size(); i++) { if (gl >= 0 && best[gax][gl] >= 0) return best[gax][gl]; if (st.size() > cap) { full = true; return -1; } const St s = st[i]; int d = dist[i]; for (int m = 0; m < MV_N; m++) { St o; if (stepSim(b, s, m, o, 0, rules)) put(o, (int)i, m, d + 1, dr); } }
        return gl >= 0 ? best[gax][gl] : -1;
    }
    std::vector<int> path(int i) const { std::vector<int> p; for (; i > 0; i = from[i]) p.push_back(mv[i]); std::reverse(p.begin(), p.end()); return p; }
};
static std::string pathText(const std::vector<int>& p) { std::string s; for (int m : p) s += "rdlu+-ECx"[m] == 'C' ? 'Q' : "rdlu+-ECx"[m]; return s; }   // + - slide, E Q turn, x put down or pick up
