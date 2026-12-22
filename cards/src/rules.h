#pragma once
// The rules of all six games, with no drawing in here. A card is id | UP; suit and rank follow from the id.
enum { KLON, FREE, SPID };
struct Mode { const char* name; int kind, suits, cols; bool ex; };
static const Mode MODES[6] = {
    { "Klondike", KLON, 4, 7, false }, { "FreeCell", FREE, 4, 8, false }, { "Spider", SPID, 4, 10, false },
    { "Klondike", KLON, 6, 9, true },  { "FreeCell", FREE, 6, 11, true }, { "Spider", SPID, 6, 12, true },
};
enum { P_STOCK = 0, P_WASTE = 1, P_CELL = 2, P_FOUND = 6, P_COL = 18, P_N = 30 };
static const u16 UP = 0x100;
typedef std::vector<u16> Pile;
struct State {
    int mode = 0, suits = 4, draw = 1, moves = 0; u32 seed = 1; Pile p[P_N];
    const Mode& m() const { return MODES[mode]; }
    int kind() const { return MODES[mode].kind; }
    int cols() const { return MODES[mode].cols; }
    int total() const { return kind() == SPID ? (suits == 6 ? 156 : 104) : suits * 13; }
};

static inline int cid(u16 c) { return c & 255; }
static inline bool isUp(u16 c) { return (c & UP) != 0; }
static inline int rankOf(u16 c) { return cid(c) % 13; }   // 0 ace .. 12 king
// suits in the order of the sprite sheet: clubs, spades, hearts, diamonds, stars, moons
static int suitOf(const State& s, u16 c) {
    int k = cid(c) / 13 % s.suits;
    return s.suits == 1 ? 1 : s.suits == 2 ? 1 + k : k;
}
static inline int colorOf(const State& s, u16 c) { return suitOf(s, c) / 2; }   // three colors: black, red and the extra one
static inline bool isCol(int p) { return p >= P_COL; }
static inline bool isFound(int p) { return p >= P_FOUND && p < P_COL; }
static inline bool isCell(int p) { return p >= P_CELL && p < P_FOUND; }

static void flipTop(State& s, int p) { if (isCol(p) && !s.p[p].empty()) s.p[p].back() |= UP; }

// spider: a finished king-to-ace run of one suit leaves the table
static bool takeRun(State& s, int p) {
    if (s.kind() != SPID || !isCol(p)) return false;
    Pile& v = s.p[p]; int n = (int)v.size(); if (n < 13) return false;
    for (int k = 0; k < 13; k++) { u16 c = v[n - 1 - k]; if (!isUp(c) || rankOf(c) != k || suitOf(s, c) != suitOf(s, v[n - 1])) return false; }
    for (int f = P_FOUND; f < P_COL; f++) if (s.p[f].empty()) { s.p[f].assign(v.end() - 13, v.end()); v.resize(n - 13); flipTop(s, p); return true; }
    return false;
}

static State newDeal(int mode, int suits, int draw, u32 seed) {
    State s; s.mode = mode; s.suits = MODES[mode].kind == SPID && !MODES[mode].ex ? suits : MODES[mode].suits; s.draw = draw; s.seed = seed;
    int n = s.total(); Pile d(n); for (int i = 0; i < n; i++) d[i] = (u16)i;
    unsigned long long x = seed * 0x9E3779B97F4A7C15ull ^ 0xD1B54A32D192ED03ull;
    for (int i = n - 1; i > 0; i--) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; std::swap(d[i], d[(x >> 16) % (unsigned)(i + 1)]); }
    int cols = s.cols(); auto take = [&]() { u16 c = d.back(); d.pop_back(); return c; };
    if (s.kind() == KLON) { for (int r = 0; r < cols; r++) for (int c = r; c < cols; c++) s.p[P_COL + c].push_back(take()); }
    else { int k = s.kind() == FREE ? n : s.suits == 6 ? 72 : 54; for (int i = 0; i < k; i++) s.p[P_COL + i % cols].push_back(take()); }
    if (s.kind() == FREE) { for (int c = 0; c < cols; c++) for (u16& q : s.p[P_COL + c]) q |= UP; }
    else for (int c = 0; c < cols; c++) flipTop(s, P_COL + c);
    s.p[P_STOCK] = d; return s;
}

// does b sit properly on a in a run that can be picked up?
static bool linked(const State& s, u16 a, u16 b) {
    if (!isUp(a) || !isUp(b) || rankOf(a) != rankOf(b) + 1) return false;
    return s.kind() == SPID ? suitOf(s, a) == suitOf(s, b) : colorOf(s, a) != colorOf(s, b);
}
static bool canPick(const State& s, int p, int i) {
    const Pile& v = s.p[p]; int n = (int)v.size(); if (i < 0 || i >= n || p == P_STOCK) return false;
    if (!isCol(p)) return i == n - 1 && !(isFound(p) && s.kind() == SPID);
    if (!isUp(v[i])) return false;
    for (int k = i; k + 1 < n; k++) if (!linked(s, v[k], v[k + 1])) return false;
    return true;
}
static int freeCap(const State& s, int to) {
    int e = 0, c = 0; for (int i = 0; i < 4; i++) e += s.p[P_CELL + i].empty();
    for (int i = 0; i < s.cols(); i++) c += P_COL + i != to && s.p[P_COL + i].empty();
    return (e + 1) << c;
}
static bool canDrop(const State& s, int from, int i, int to) {
    if (from == to || !canPick(s, from, i)) return false;
    const Pile& t = s.p[to]; u16 c = s.p[from][i]; int n = (int)s.p[from].size() - i;
    if (isFound(to)) return s.kind() != SPID && n == 1 && to == P_FOUND + suitOf(s, c) && rankOf(c) == (int)t.size();
    if (isCell(to)) return s.kind() == FREE && n == 1 && t.empty();
    if (!isCol(to) || to >= P_COL + s.cols()) return false;
    if (s.kind() == FREE && n > freeCap(s, to)) return false;
    if (t.empty()) return s.kind() != KLON || rankOf(c) == 12;
    return isUp(t.back()) && rankOf(t.back()) == rankOf(c) + 1 && (s.kind() == SPID || colorOf(s, t.back()) != colorOf(s, c));
}
// returns true when the move finished a spider run
static bool doMove(State& s, int from, int i, int to) {
    Pile& a = s.p[from]; Pile& b = s.p[to];
    b.insert(b.end(), a.begin() + i, a.end()); a.resize(i); flipTop(s, from); s.moves++;
    return takeRun(s, to);
}

enum { ST_NONE, ST_OK, ST_RECYCLE, ST_BLOCKED };
static int tapStock(State& s) {
    Pile& st = s.p[P_STOCK]; Pile& w = s.p[P_WASTE];
    if (s.kind() == KLON) {
        if (st.empty()) { if (w.empty()) return ST_NONE; while (!w.empty()) { st.push_back(w.back() & ~UP); w.pop_back(); } s.moves++; return ST_RECYCLE; }
        for (int k = 0; k < s.draw && !st.empty(); k++) { w.push_back(st.back() | UP); st.pop_back(); }
        s.moves++; return ST_OK;
    }
    if (s.kind() == SPID && !st.empty()) {
        int cards = 0, empty = 0; for (int c = 0; c < s.cols(); c++) { cards += (int)s.p[P_COL + c].size(); empty += s.p[P_COL + c].empty(); }
        if (empty && cards >= s.cols()) return ST_BLOCKED;   // every column needs a card first, if there are enough to go round
        for (int c = 0; c < s.cols() && !st.empty(); c++) { s.p[P_COL + c].push_back(st.back() | UP); st.pop_back(); }
        for (int c = 0; c < s.cols(); c++) takeRun(s, P_COL + c);
        s.moves++; return ST_OK;
    }
    return ST_NONE;
}
static int homeCount(const State& s) { int n = 0; for (int f = P_FOUND; f < P_COL; f++) n += (int)s.p[f].size(); return n; }
static bool isWon(const State& s) { return homeCount(s) == s.total(); }

// how good a legal move looks; 0 means legal but pointless
static int scoreMove(const State& s, int from, int i, int to) {
    const Pile& a = s.p[from]; const Pile& b = s.p[to]; u16 c = a[i]; int n = (int)a.size() - i;
    if (isFound(from)) return 0;
    if (isFound(to)) return 100;
    if (isCell(to)) return from == P_WASTE || isCell(from) ? 0 : 5;
    bool bares = i > 0 && !isUp(a[i - 1]), clears = i == 0;
    if (s.kind() == KLON) {
        if (from == P_WASTE) return 60;
        if (bares) return 80 - i;
        if (clears) return b.empty() ? 0 : 40;
        return i > 0 && rankOf(a[i - 1]) == (int)s.p[P_FOUND + suitOf(s, a[i - 1])].size() ? 50 : 0;
    }
    if (s.kind() == FREE) {
        if (isCell(from)) return b.empty() ? 8 : 70;
        if (b.empty()) return clears ? 0 : 10;
        if (i > 0 && linked(s, a[i - 1], c)) return 0;
        return clears ? 65 : 45 + (n > 3 ? 3 : n);
    }
    bool wasLinked = i > 0 && linked(s, a[i - 1], c), sat = i > 0 && isUp(a[i - 1]) && rankOf(a[i - 1]) == rankOf(c) + 1;
    if (b.empty()) return clears || wasLinked ? 0 : bares ? 25 : 12;
    bool same = suitOf(s, b.back()) == suitOf(s, c);
    if (wasLinked) {   // only worth breaking a run to join a longer one
        if (!same) return 0;
        int la = 0, lb = 0; for (int k = i; k > 0 && linked(s, a[k - 1], a[k]); k--) la++;
        for (int k = (int)b.size(); k > 0 && (k == (int)b.size() || linked(s, b[k - 1], b[k])); k--) lb++;
        return lb > la ? 30 : 0;
    }
    if (same) return 90 + (bares || clears ? 5 : 0);
    if (sat) return 0;
    return clears ? 60 : bares ? 55 : 35;
}
struct Mv { int from, i, to, score; };
static void listMoves(const State& s, std::vector<Mv>& out) {
    out.clear();
    for (int f = 0; f < P_COL + s.cols(); f++) {
        if (f == P_STOCK || s.p[f].empty()) continue;
        for (int i = (int)s.p[f].size() - 1; i >= 0 && canPick(s, f, i); i--) {
            bool cell = false;
            for (int t = P_CELL; t < P_COL + s.cols(); t++) {
                if (isCell(t) && cell) continue;
                if (!canDrop(s, f, i, t)) continue;
                if (isCell(t)) cell = true;
                out.push_back({ f, i, t, scoreMove(s, f, i, t) });
            }
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Mv& a, const Mv& b) { return a.score > b.score; });
}
// true when nothing at all is left to try
static bool isStuck(const State& s) {
    std::vector<Mv> m; listMoves(s, m);
    if (s.kind() == KLON) {
        for (auto& v : m) if (v.score > 0) return false;
        State t = s; for (int p = 0; p < 2; p++) for (u16 c : s.p[p]) { t.p[P_WASTE].assign(1, (u16)(c | UP)); for (int q = P_FOUND; q < P_COL + s.cols(); q++) if (canDrop(t, P_WASTE, 0, q)) return false; }
        for (auto& v : m) if (!isFound(v.from)) return false;   // splitting a run may still open something up
        return true;
    }
    if (s.kind() == SPID && !s.p[P_STOCK].empty()) return false;
    for (auto& v : m) if (!isFound(v.from)) return false;
    return true;
}
// one step of finishing by itself: a card home, or a turn of the stock. false when neither is possible
static bool finishStep(State& s) {
    if (s.kind() == SPID) return false;
    int best = -1, br = 99; for (int f = P_WASTE; f < P_COL + s.cols(); f++) { if (isFound(f) || s.p[f].empty()) continue; int i = (int)s.p[f].size() - 1; u16 c = s.p[f][i]; if (rankOf(c) < br && canDrop(s, f, i, P_FOUND + suitOf(s, c))) { best = f; br = rankOf(c); } }
    if (best >= 0) { int i = (int)s.p[best].size() - 1; doMove(s, best, i, P_FOUND + suitOf(s, s.p[best][i])); return true; }
    return s.kind() == KLON && tapStock(s) != ST_NONE;
}
static bool canFinish(const State& s) {
    if (s.kind() == SPID || isWon(s)) return false;
    for (int c = 0; c < s.cols(); c++) for (u16 q : s.p[P_COL + c]) if (!isUp(q)) return false;
    State t = s; int home = homeCount(t), idle = 0;
    while (!isWon(t)) { if (!finishStep(t)) return false; int h = homeCount(t); if (h > home) { home = h; idle = 0; } else if (++idle > (int)(t.p[P_STOCK].size() + t.p[P_WASTE].size()) + 3) return false; }
    return true;
}
// every card exactly once, every pile in a shape the rules allow
static bool isSane(const State& s) {
    std::vector<int> seen(s.total(), 0); int n = 0;
    for (int p = 0; p < P_N; p++) for (u16 c : s.p[p]) { if (cid(c) >= s.total() || seen[cid(c)]++) return false; n++; }
    if (n != s.total()) return false;
    for (int p = P_COL + s.cols(); p < P_N; p++) if (!s.p[p].empty()) return false;
    for (int p = P_CELL; p < P_FOUND; p++) if (s.p[p].size() > (s.kind() == FREE ? 1u : 0u)) return false;
    for (int p = P_FOUND; p < P_COL; p++) { const Pile& v = s.p[p]; if (s.kind() == SPID) { if (!v.empty() && v.size() != 13) return false; } else for (size_t k = 0; k < v.size(); k++) if (rankOf(v[k]) != (int)k || suitOf(s, v[k]) != p - P_FOUND) return false; }
    for (int c = 0; c < s.cols(); c++) if (!s.p[P_COL + c].empty() && !isUp(s.p[P_COL + c].back())) return false;
    if (s.kind() != KLON && !s.p[P_WASTE].empty()) return false;
    return true;
}
