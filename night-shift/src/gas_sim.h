// gas_sim.h - the gas company: find the leaks. Rules are switches (PAIRS, SIGHT). The solver works the way a person does, one reason at a time,
// so a board it finishes has exactly one answer and never needs a guess. Its grade is the hardest reason it needed.
#pragma once
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>

namespace gas {
enum { OPEN, HOUSE, GAUGE }; enum { UNK, LEAK, CLEAR }; enum { R_PAIRS = 1, R_SIGHT = 2 }; static const int MAXT = 64; typedef uint64_t Set;
static inline int count(Set s) { int n = 0; while (s) { s &= s - 1; n++; } return n; }
static inline int first(Set s) { int i = 0; while (!(s >> i & 1)) i++; return i; }

struct Board {
    int w = 0, h = 0, rules = 0; uint8_t t[MAXT] = {}, num[MAXT] = {}; Set side[MAXT] = {}, touch[MAXT] = {}, sees[MAXT] = {}, open = 0;   // side: 4 neighbors, touch: 8, sees: what a gauge counts
    void index() {
        open = 0; for (int i = 0; i < w * h; i++) if (t[i] == OPEN) open |= 1ull << i;
        for (int i = 0; i < w * h; i++) {
            side[i] = touch[i] = sees[i] = 0; int x = i % w, y = i / w; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if ((a || b) && x + a >= 0 && y + b >= 0 && x + a < w && y + b < h) { Set m = 1ull << ((y + b) * w + x + a); touch[i] |= m; if (!a || !b) side[i] |= m; }
            if (rules & R_SIGHT) { static const int X[4] = { 1, 0, -1, 0 }, Y[4] = { 0, 1, 0, -1 }; for (int d = 0; d < 4; d++) for (int a = x + X[d], b = y + Y[d]; a >= 0 && b >= 0 && a < w && b < h && t[b * w + a] != HOUSE; a += X[d], b += Y[d]) sees[i] |= 1ull << (b * w + a); } else sees[i] = touch[i]; sees[i] &= open; side[i] &= open; touch[i] &= open;
        }
    }
};
struct Marks { Set leak = 0, clear = 0; int at(int i) const { return leak >> i & 1 ? LEAK : clear >> i & 1 ? CLEAR : UNK; } };

// every gauge right and, if the pipes are old, every leak in a pair that touches no other. bad: tiles to point at
static bool check(const Board& b, Set leak, Set* bad = 0) {
    bool ok = true; for (int i = 0; i < b.w * b.h; i++) { if (b.t[i] == GAUGE && count(b.sees[i] & leak) != b.num[i]) { ok = false; if (bad) *bad |= 1ull << i; } if ((b.rules & R_PAIRS) && (leak >> i & 1) && (count(b.side[i] & leak) != 1 || count(b.touch[i] & leak) != 1)) { ok = false; if (bad) *bad |= 1ull << i; } } return ok;
}
// what is already certainly wrong while the board is half done: a gauge with too many leaks, or too few places left; three in a clump
static Set wrongNow(const Board& b, const Marks& m) {
    Set bad = 0; for (int i = 0; i < b.w * b.h; i++) { if (b.t[i] == GAUGE) { int n = count(b.sees[i] & m.leak); if (n > b.num[i] || n + count(b.sees[i] & ~m.leak & ~m.clear) < b.num[i]) bad |= 1ull << i; } if ((b.rules & R_PAIRS) && (m.leak >> i & 1)) { Set t = b.touch[i] & m.leak; if (count(t) > 1 || (t & ~b.side[i])) bad |= 1ull << i; } } return bad;
}

struct Logic {
    struct Note { int level, cell, what, why; }; std::vector<Note> notes; int hard = 0, deep = 0; bool keep = true;   // hard: the worst level needed, deep: how many times something had to be tried out
    bool put(Marks& m, Set s, bool leak, int level, int why) { s &= ~(leak ? m.leak : m.clear); if (!s) return false; if (keep) for (Set q = s; q; q &= q - 1) notes.push_back({ level, first(q), leak ? LEAK : CLEAR, why }); (leak ? m.leak : m.clear) |= s; return true; }
    // one reason that needs no trying out. 1: found something, 0: nothing, -1: it can't be. lvl 1: one gauge or one pair, 2: two gauges held against each other
    int simple(const Board& b, Marks& m, int lvl) {
        if (m.leak & m.clear) return -1; const int n = b.w * b.h;
        for (int i = 0; i < n; i++) if (b.t[i] == GAUGE) { Set u = b.sees[i] & ~m.leak & ~m.clear; int k = b.num[i] - count(b.sees[i] & m.leak), c = count(u); if (k < 0 || k > c) return -1; if (!c) continue; if (!k) { put(m, u, false, 1, i); return 1; } if (k == c) { put(m, u, true, 1, i); return 1; } }
        if (b.rules & R_PAIRS) for (int i = 0; i < n; i++) if (b.open >> i & 1) {
            Set mate = b.side[i] & m.leak; if (m.leak >> i & 1) { if (count(mate) > 1 || (b.touch[i] & ~b.side[i] & m.leak)) return -1; Set rest = b.touch[i] & ~mate & ~m.clear; if (!mate) { Set u = b.side[i] & ~m.clear; if (!u) return -1; rest &= ~b.side[i]; if (count(u) == 1 && put(m, u, true, 1, 100 + i)) return 1; } if (put(m, rest, false, 1, 100 + i)) return 1; }
            else if (!(m.clear >> i & 1) && !(b.side[i] & ~m.clear)) { put(m, 1ull << i, false, 1, 200 + i); return 1; }
        }
        if (lvl < 2) return 0;
        for (int i = 0; i < n; i++) if (b.t[i] == GAUGE) for (int j = 0; j < n; j++) if (j != i && b.t[j] == GAUGE) { Set u = b.sees[i] & ~m.leak & ~m.clear, v = b.sees[j] & ~m.leak & ~m.clear; if (!(u & v)) continue; int a = b.num[i] - count(b.sees[i] & m.leak), c = b.num[j] - count(b.sees[j] & m.leak); if (c - a == count(v & ~u)) { bool x = put(m, v & ~u, true, 2, i * 100 + j), y = put(m, u & ~v, false, 2, i * 100 + j); if (x || y) return 1; } }
        return 0;
    }
    bool possible(const Board& b, Marks m, int lvl) { bool k = keep; keep = false; int r; while ((r = simple(b, m, lvl)) == 1) {} keep = k; return r == 0; }
    // as far as reasons go. max: 1 or 2 as above, 3: suppose one tile and see it fail, 4: the same, thinking harder on the way
    bool solve(const Board& b, Marks& m, int max = 4) {
        notes.clear(); hard = deep = 0; for (;;) { int r = simple(b, m, 1); if (r < 0) return false; if (r) { hard = hard < 1 ? 1 : hard; continue; } if ((m.leak | m.clear) == b.open) return true; if (max >= 2) { r = simple(b, m, 2); if (r < 0) return false; if (r) { hard = hard < 2 ? 2 : hard; continue; } }
            bool got = false; for (int lvl = 1; lvl <= max - 2 && !got; lvl++) for (int i = 0; i < b.w * b.h && !got; i++) if ((b.open & ~m.leak & ~m.clear) >> i & 1) for (int v = 0; v < 2 && !got; v++) { Marks t = m; (v ? t.clear : t.leak) |= 1ull << i; if (possible(b, t, lvl)) continue; put(m, 1ull << i, v != 0, 2 + lvl, 0); hard = hard < 2 + lvl ? 2 + lvl : hard; deep++; got = true; } if (!got) return false; }
    }
    // every answer, up to a limit, by plain search: checks the reasoning above
    int answers(const Board& b, Marks m, int limit) { bool k = keep; keep = false; int r; while ((r = simple(b, m, 1)) == 1) {} keep = k; if (r < 0) return 0; Set u = b.open & ~m.leak & ~m.clear; if (!u) return check(b, m.leak) ? 1 : 0; int n = 0; for (int v = 0; v < 2 && n < limit; v++) { Marks t = m; (v ? t.clear : t.leak) |= u & (0 - u); n += answers(b, t, limit - n); } return n; }
};
// ---- text: . open # house, a digit is a gauge
static bool parse(const std::vector<std::string>& row, int rules, Board& b) { b = Board(); b.rules = rules; b.h = (int)row.size(); b.w = b.h ? (int)row[0].size() : 0; if (!b.w || b.w * b.h > MAXT) return false; for (int y = 0; y < b.h; y++) { if ((int)row[y].size() != b.w) return false; for (int x = 0; x < b.w; x++) { char c = row[y][x]; int i = y * b.w + x; if (c == '#') b.t[i] = HOUSE; else if (c >= '0' && c <= '9') { b.t[i] = GAUGE; b.num[i] = (uint8_t)(c - '0'); } else if (c != '.') return false; } } b.index(); return true; }
static std::string text(const Board& b, Set leak = 0) { std::string s; for (int i = 0; i < b.w * b.h; i++) { if (i && i % b.w == 0) s += '\n'; s += b.t[i] == HOUSE ? '#' : b.t[i] == GAUGE ? (char)('0' + b.num[i]) : leak >> i & 1 ? '*' : '.'; } return s + "\n"; }
}
