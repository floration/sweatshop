// cable_sim.h - the cable crew: cables run from post to post along the streets, blocks lie between the posts. Rules are switches: with AREAS on, the
// cables cut the board into areas, and each area with anything in it holds one exchange and exactly as many homes as that exchange has lines.
// The solver tries every route there is, so "one answer" is a proof.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <functional>

namespace cable {
enum { R_AREAS = 1 }; enum { NONE = 0, HOME = 1, EXCH = 10 }; static const int MAXV = 49, MAXP = 4; typedef uint64_t Set;   // a block: nothing, a home, or EXCH + its number of lines
struct Board {
    int w = 0, h = 0, rules = 0, np = 0; Set post = 0; int a[MAXP] = {}, b[MAXP] = {}; uint8_t block[MAXV] = {};   // w x h posts, (w-1) x (h-1) blocks
    int next(int v, int d) const { static const int X[4] = { 1, 0, -1, 0 }, Y[4] = { 0, 1, 0, -1 }; int x = v % w + X[d], y = v / w + Y[d]; if (x < 0 || y < 0 || x >= w || y >= h) return -1; int n = y * w + x; return post >> n & 1 ? n : -1; }
    int blocks() const { return (w - 1) * (h - 1); } int endOf(int v) const { for (int k = 0; k < np; k++) if (a[k] == v || b[k] == v) return k; return -1; }
};
typedef std::vector<uint8_t> Path;
struct Lines { Path p[MAXP]; };
static bool joined(const Board& b, const Lines& l, int k) { const Path& p = l.p[k]; return p.size() > 1 && ((p[0] == b.a[k] && p.back() == b.b[k]) || (p[0] == b.b[k] && p.back() == b.a[k])); }

// numbers every block by the area it lies in, first come first numbered. Returns how many areas
struct Cut { uint8_t down[MAXV] = {}, right[MAXV] = {}; void clear() { memset(this, 0, sizeof *this); } void add(const Board& b, int u, int v, int on) { int x = u % b.w, y = u / b.w, X = v % b.w, Y = v / b.w; if (y == Y) down[y * b.w + std::min(x, X)] = (uint8_t)on; else right[std::min(y, Y) * b.w + x] = (uint8_t)on; } };   // down[v]: cable from v to its right neighbor, right[v]: cable from v down
static int areas(const Board& b, const Cut& c, uint8_t* id) {
    const int W = b.w - 1, H = b.h - 1, N = W * H; memset(id, 255, N); int n = 0; uint8_t st[MAXV]; for (int i = 0; i < N; i++) { if (id[i] != 255) continue; int k = 0; st[k++] = (uint8_t)i; id[i] = (uint8_t)n; while (k) { int q = st[--k], x = q % W, y = q / W, v = y * b.w + x; auto go = [&](int j) { if (id[j] == 255) { id[j] = (uint8_t)n; st[k++] = (uint8_t)j; } };
        if (x + 1 < W && !c.right[v + 1]) go(q + 1); if (x > 0 && !c.right[v]) go(q - 1); if (y + 1 < H && !c.down[v + b.w]) go(q + W); if (y > 0 && !c.down[v]) go(q - W); } n++; } return n;
}
// state of an area: 0 empty, 1 right, 2 wrong
static int judge(const Board& b, const uint8_t* id, int n, uint8_t* out = 0) { int ex[MAXV] = {}, lines[MAXV] = {}, homes[MAXV] = {}, bad = 0; for (int i = 0; i < b.blocks(); i++) { if (b.block[i] >= EXCH) { ex[id[i]]++; lines[id[i]] += b.block[i] - EXCH; } else if (b.block[i] == HOME) homes[id[i]]++; } for (int k = 0; k < n; k++) { int r = !ex[k] && !homes[k] ? 0 : ex[k] == 1 && homes[k] == lines[k] ? 1 : 2; bad += r == 2; if (out) out[k] = (uint8_t)r; } return bad; }
static Cut cutOf(const Board& b, const Lines& l) { Cut c; for (int k = 0; k < b.np; k++) for (size_t i = 0; i + 1 < l.p[k].size(); i++) c.add(b, l.p[k][i], l.p[k][i + 1], 1); return c; }
static bool solved(const Board& b, const Lines& l) { for (int k = 0; k < b.np; k++) if (!joined(b, l, k)) return false; if (!(b.rules & R_AREAS)) return true; uint8_t id[MAXV]; int n = areas(b, cutOf(b, l), id); return !judge(b, id, n); }

// every way to lay all the cables without two of them sharing a post. taut: a cable never runs alongside itself, so silly detours don't count as other answers
struct Walker {
    const Board* b = 0; bool taut = false; Lines l; long long tried = 0, limit = 0; bool over = false; std::function<bool(const Lines&)> found;   // found returns false to stop
    bool reach(int from, int to, Set used) const { Set seen = 1ull << from; uint8_t st[MAXV]; int k = 0; st[k++] = (uint8_t)from; while (k) { int v = st[--k]; for (int d = 0; d < 4; d++) { int n = b->next(v, d); if (n < 0) continue; if (n == to) return true; if ((used | seen) >> n & 1) continue; seen |= 1ull << n; st[k++] = (uint8_t)n; } } return false; }
    bool walk(int k, int v, Set used) {
        if (++tried > limit) { over = true; return false; } if (v == b->b[k]) { if (k + 1 == b->np) return found(l); int s = b->a[k + 1]; l.p[k + 1].assign(1, (uint8_t)s); return walk(k + 1, s, used); }
        if (!reach(v, b->b[k], used)) return true; for (int j = k + 1; j < b->np; j++) if (!reach(b->a[j], b->b[j], used)) return true;
        for (int d = 0; d < 4; d++) { int n = b->next(v, d); if (n < 0 || ((used >> n & 1) && n != b->b[k])) continue; if (taut) { bool side = false; for (int e = 0; e < 4; e++) { int m = b->next(n, e); if (m >= 0 && m != v) for (uint8_t q : l.p[k]) if (q == m) side = true; } if (side) continue; } l.p[k].push_back((uint8_t)n); bool go = walk(k, n, used | 1ull << n); l.p[k].pop_back(); if (!go) return false; }
        return true;
    }
    bool run(const Board& B, bool t, long long lim, std::function<bool(const Lines&)> f) { b = &B; taut = t; limit = lim; tried = 0; over = false; found = f; Set used = 0; for (int k = 0; k < B.np; k++) used |= 1ull << B.a[k] | 1ull << B.b[k]; l.p[0].assign(1, (uint8_t)B.a[0]); walk(0, B.a[0], used); return !over; }
};
// how many different answers, up to 2. Two routes that make the same areas count as one answer when areas are the point
static int answers(const Board& b, Lines& one, long long lim = 40000000) {
    Walker w; int n = 0; std::string got; bool ok = w.run(b, !(b.rules & R_AREAS), lim, [&](const Lines& l) { std::string s; if (b.rules & R_AREAS) { uint8_t id[MAXV]; int k = areas(b, cutOf(b, l), id); if (judge(b, id, k)) return true; s.assign((char*)id, b.blocks()); if (n && s == got) { size_t a = 0, c = 0; for (int i = 0; i < b.np; i++) { a += l.p[i].size(); c += one.p[i].size(); } if (a < c) one = l; return true; } } if (++n == 1) { got = s; one = l; } return n < 2; }); return ok ? n : -1;
}
// ---- text, two characters a post and rows of blocks between: + a post, a space none, a..d the ends of the cables; h a home, 1..9 an exchange, . an empty block
static bool parse(const std::vector<std::string>& row, int rules, Board& b) {
    b = Board(); b.rules = rules; if (row.empty() || !(row.size() & 1)) return false; b.h = (int)row.size() / 2 + 1; b.w = (int)row[0].size() / 2 + 1; if (b.w * b.h > MAXV) return false; int seen[MAXP] = {};
    for (int y = 0; y < (int)row.size(); y++) { if (row[y].size() != row[0].size()) return false; for (int x = 0; x < (int)row[y].size(); x++) { char c = row[y][x]; if (!(y & 1) && !(x & 1)) { int v = y / 2 * b.w + x / 2; if (c == '_') continue; b.post |= 1ull << v; if (c >= 'a' && c < 'a' + MAXP) { int k = c - 'a'; (seen[k]++ ? b.b : b.a)[k] = v; b.np = std::max(b.np, k + 1); } else if (c != '+') return false; } else if ((y & 1) && (x & 1)) b.block[y / 2 * (b.w - 1) + x / 2] = (uint8_t)(c == 'h' ? HOME : c >= '1' && c <= '9' ? EXCH + c - '0' : NONE); } }
    for (int k = 0; k < b.np; k++) if (seen[k] != 2) return false; return b.np > 0;
}
static std::string text(const Board& b, const Lines* l = 0) { std::vector<std::string> r(b.h * 2 - 1, std::string(b.w * 2 - 1, ' ')); for (int v = 0; v < b.w * b.h; v++) { int e = b.endOf(v); r[v / b.w * 2][v % b.w * 2] = !(b.post >> v & 1) ? '_' : e >= 0 ? (char)('a' + e) : '+'; } for (int i = 0; i < b.blocks(); i++) r[i / (b.w - 1) * 2 + 1][i % (b.w - 1) * 2 + 1] = b.block[i] == HOME ? 'h' : b.block[i] >= EXCH ? (char)('0' + b.block[i] - EXCH) : '.'; if (l) for (int k = 0; k < b.np; k++) for (size_t i = 0; i + 1 < l->p[k].size(); i++) { int u = l->p[k][i], v = l->p[k][i + 1]; r[u / b.w + v / b.w][u % b.w + v % b.w] = u / b.w == v / b.w ? '-' : '|'; } std::string s; for (auto& q : r) s += q + "\n"; return s; }
}
