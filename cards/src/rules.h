#pragma once
// The rules of all ten games, with no drawing in here. A card is id | UP; suit and rank follow from the id.
enum { KLON, FREE, SPID, YUK, SCOR, CANF, FORTY, CRES, GOLF, TRI, GAMES };
// Classic is the usual four suits. The other three use six suits on a bigger table and differ in the colors.
enum { CLASSIC, EASY, NORMAL, EXTREME, TIERS };
static const char* const TIER_NAMES[TIERS] = { "Classic", "Easy", "Normal", "Extreme" };
static const int NMODES = GAMES * TIERS;
struct Mode { const char* name; int kind, suits, cols, tier; bool ex; };
struct ModeTable {
    Mode m[NMODES];
    ModeTable() {
        static const struct { const char* n; int c, x; } G[GAMES] = { { "Klondike", 7, 9 }, { "FreeCell", 8, 11 }, { "Spider", 10, 12 }, { "Yukon", 7, 9 }, { "Scorpion", 7, 9 }, { "Canfield", 4, 6 }, { "Forty Thieves", 10, 12 }, { "Crescent", 16, 24 }, { "Golf", 7, 9 }, { "TriPeaks", 28, 37 } };
        for (int g = 0; g < GAMES; g++) for (int t = 0; t < TIERS; t++) m[g * TIERS + t] = { G[g].n, g, t ? 6 : 4, t ? G[g].x : G[g].c, t, t > 0 };
    }
    const Mode& operator[](int i) const { return m[i]; }
};
static const ModeTable MODES;
static inline int modeOf(int game, int tier) { return game * TIERS + tier; }

enum { P_STOCK = 0, P_WASTE = 1, P_CELL = 2, P_FOUND = 6, P_COL = 18, P_N = P_COL + 37 };
static const int P_RES = P_CELL;   // canfield's reserve
static const u16 UP = 0x100;
typedef std::vector<u16> Pile;
struct State {
    int mode = 0, suits = 4, draw = 1, moves = 0, base = 0, shifts = 0; u32 seed = 1; Pile p[P_N];   // base: canfield's first rank; shifts: left in crescent
    const Mode& m() const { return MODES[mode]; }
    int kind() const { return MODES[mode].kind; }
    int cols() const { return MODES[mode].cols; }
    bool twoDecks() const { int k = kind(); return k == SPID || k == FORTY || k == CRES; }
    int total() const { return twoDecks() ? (suits == 6 ? 156 : 104) : suits * 13; }
};

static inline int cid(u16 c) { return c & 255; }
static inline bool isUp(u16 c) { return (c & UP) != 0; }
static inline int rankOf(u16 c) { return cid(c) % 13; }   // 0 ace .. 12 king
// suits in the order of the sprite sheet: clubs, spades, hearts, diamonds, stars, moons
static int suitOf(const State& s, u16 c) {
    int k = cid(c) / 13 % s.suits;
    return s.suits == 1 ? 1 : s.suits == 2 ? 1 + k : k;
}
// easy: every suit its own color. extreme: clubs, spades, moons black and hearts, diamonds, stars red. otherwise two suits a color
static int suitColor(int tier, int suit) { static const int two[6] = { 0, 0, 1, 1, 1, 0 }; return tier == EASY ? suit : tier == EXTREME ? two[suit] : suit / 2; }
static inline int colorOf(const State& s, u16 c) { return suitColor(s.m().tier, suitOf(s, c)); }
static inline bool isCol(int p) { return p >= P_COL; }
static inline bool isFound(int p) { return p >= P_FOUND && p < P_COL; }
static inline bool isCell(int p) { return p >= P_CELL && p < P_FOUND; }
// what kinds of game have in common
static inline bool runsLeave(int k) { return k == SPID || k == SCOR; }            // finished king-to-ace runs leave the table
static inline bool ontoWaste(int k) { return k == GOLF || k == TRI; }             // play everything onto the waste
static inline bool hasHomes(int k) { return !runsLeave(k) && !ontoWaste(k); }     // foundations built card by card
static inline bool bySuit(int k) { return k == SPID || k == SCOR || k == FORTY || k == CRES; }
static inline bool byColor(int k) { return k == KLON || k == FREE || k == YUK || k == CANF; }
static inline bool redeals(int k) { return k == KLON || k == CANF; }
static inline bool hasStock(int k) { return k != FREE && k != YUK; }
static int foundCount(const State& s) { return ontoWaste(s.kind()) ? 0 : s.twoDecks() ? s.total() / 13 : s.suits; }

// ---- tripeaks: where each of the 28 (or 37) cards sits, in rows and half card steps ----
static int peakCount(const State& s) { return s.cols() == 37 ? 4 : 3; }
static void peakSlot(const State& s, int k, int& row, int& hx) {
    int n = peakCount(s);
    if (k < n) { row = 0; hx = 6 * k + 3; return; } k -= n;
    if (k < 2 * n) { row = 1; hx = 6 * (k / 2) + 2 + 2 * (k % 2); return; } k -= 2 * n;
    if (k < 3 * n) { row = 2; hx = 2 * k + 1; return; } k -= 3 * n;
    row = 3; hx = 2 * k;
}
static bool covered(const State& s, int k) {
    int r, x, r2, x2; peakSlot(s, k, r, x); if (r == 3) return false;
    for (int j = k + 1; j < s.cols(); j++) { peakSlot(s, j, r2, x2); if (r2 == r + 1 && abs(x2 - x) == 1 && !s.p[P_COL + j].empty()) return true; }
    return false;
}

static void flipTop(State& s, int p) {
    if (s.kind() == TRI) { for (int k = 0; k < s.cols(); k++) if (!s.p[P_COL + k].empty() && !isUp(s.p[P_COL + k][0]) && !covered(s, k)) s.p[P_COL + k][0] |= UP; return; }
    if ((isCol(p) || (s.kind() == CANF && p == P_RES)) && !s.p[p].empty()) s.p[p].back() |= UP;
}
static bool takeRun(State& s, int p) {
    if (!runsLeave(s.kind()) || !isCol(p)) return false;
    Pile& v = s.p[p]; int n = (int)v.size(); if (n < 13) return false;
    for (int k = 0; k < 13; k++) { u16 c = v[n - 1 - k]; if (!isUp(c) || rankOf(c) != k || suitOf(s, c) != suitOf(s, v[n - 1])) return false; }
    for (int f = P_FOUND; f < P_COL; f++) if (s.p[f].empty()) { s.p[f].assign(v.end() - 13, v.end()); v.resize(n - 13); flipTop(s, p); return true; }
    return false;
}

static State newDeal(int mode, int suits, int draw, u32 seed) {
    State s; s.mode = mode; int kind = MODES[mode].kind; bool ex = MODES[mode].ex; s.suits = kind == SPID && !ex ? suits : MODES[mode].suits; s.draw = draw; s.seed = seed;
    int n = s.total(); Pile d(n); for (int i = 0; i < n; i++) d[i] = (u16)i;
    if (kind == CRES) {   // the foundations start with one ace and one king of each suit
        for (int u = 0; u < s.suits; u++) { s.p[P_FOUND + u].push_back((u16)(u * 13) | UP); s.p[P_FOUND + s.suits + u].push_back((u16)((s.suits + u) * 13 + 12) | UP); }
        d.erase(std::remove_if(d.begin(), d.end(), [&](u16 c) { return (cid(c) < s.suits * 13 && rankOf(c) == 0) || (cid(c) >= s.suits * 13 && rankOf(c) == 12); }), d.end()); n = (int)d.size();
    }
    unsigned long long x = seed * 0x9E3779B97F4A7C15ull ^ 0xD1B54A32D192ED03ull;
    for (int i = n - 1; i > 0; i--) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; std::swap(d[i], d[(x >> 16) % (unsigned)(i + 1)]); }
    int cols = s.cols(); auto take = [&]() { u16 c = d.back(); d.pop_back(); return c; };
    auto rows = [&](int k) { for (int i = 0; i < k; i++) s.p[P_COL + i % cols].push_back(take()); };
    auto upFrom = [&](int c, int from) { Pile& v = s.p[P_COL + c]; for (size_t i = from; i < v.size(); i++) v[i] |= UP; };
    switch (kind) {
    case KLON: for (int r = 0; r < cols; r++) for (int c = r; c < cols; c++) s.p[P_COL + c].push_back(take()); break;
    case FREE: rows(n); break;
    case SPID: rows(s.suits == 6 ? 72 : 54); break;
    case YUK: for (int c = 0; c < cols; c++) { int k = c ? c + 5 : ex ? 2 : 1; while (k--) s.p[P_COL + c].push_back(take()); } break;
    case SCOR: rows(ex ? 72 : 49); break;
    case CANF: for (int i = 0; i < 13; i++) s.p[P_RES].push_back(take()); { u16 b = take() | UP; s.base = rankOf(b); s.p[P_FOUND + suitOf(s, b)].push_back(b); } rows(cols); flipTop(s, P_RES); break;
    case FORTY: rows(ex ? 60 : 40); break;
    case CRES: rows(n); s.shifts = 3; break;
    case GOLF: rows(cols * 5); break;
    case TRI: rows(cols); break;
    }
    if (kind == FREE || kind == FORTY || kind == CRES || kind == GOLF) for (int c = 0; c < cols; c++) upFrom(c, 0);
    else if (kind == YUK) for (int c = 0; c < cols; c++) upFrom(c, c);
    else if (kind == SCOR) for (int c = 0; c < cols; c++) upFrom(c, c < (ex ? 5 : 4) ? 3 : 0);
    else for (int c = 0; c < cols; c++) flipTop(s, P_COL + c);
    if (ontoWaste(kind)) s.p[P_WASTE].push_back(take() | UP);
    s.p[P_STOCK] = d; return s;
}

// ---- foundations ----
static int foundSuit(const State& s, int f) { return (f - P_FOUND) % s.suits; }
static int foundRank(const State& s, int f, int k) { return s.kind() == CANF ? (s.base + k) % 13 : s.kind() == CRES && f - P_FOUND >= s.suits ? 12 - k : k; }   // rank of the k-th card
static bool fitsHome(const State& s, u16 c, int f) { return hasHomes(s.kind()) && f < P_FOUND + foundCount(s) && s.p[f].size() < 13 && foundSuit(s, f) == suitOf(s, c) && foundRank(s, f, (int)s.p[f].size()) == rankOf(c); }
static int homeOf(const State& s, u16 c) { for (int f = P_FOUND; f < P_FOUND + foundCount(s); f++) if (fitsHome(s, c, f)) return f; return -1; }

static bool nextDown(const State& s, u16 a, u16 b) { return rankOf(a) == rankOf(b) + 1 || (s.kind() == CANF && rankOf(a) == 0 && rankOf(b) == 12); }
static bool nextTo(int a, int b, bool wrap) { int d = abs(a - b); return d == 1 || (wrap && d == 12); }
// does b sit properly on a in a run that belongs together?
static bool linked(const State& s, u16 a, u16 b) {
    if (!isUp(a) || !isUp(b) || !nextDown(s, a, b)) return false;
    return bySuit(s.kind()) ? suitOf(s, a) == suitOf(s, b) : colorOf(s, a) != colorOf(s, b);
}
static bool canPick(const State& s, int p, int i) {
    const Pile& v = s.p[p]; int n = (int)v.size(), k = s.kind(); if (i < 0 || i >= n || p == P_STOCK) return false;
    if (p == P_WASTE) return i == n - 1 && !ontoWaste(k);
    if (isFound(p)) return i == n - 1 && hasHomes(k) && (n > 1 || (k != CANF && k != CRES));
    if (!isCol(p)) return i == n - 1;
    if (!isUp(v[i])) return false;
    if (k == YUK || k == SCOR) return true;
    if (k == GOLF || k == CRES) return i == n - 1;
    if (k == TRI) return !covered(s, p - P_COL);
    for (int j = i; j + 1 < n; j++) if (!linked(s, v[j], v[j + 1])) return false;
    return true;
}
static int freeCap(const State& s, int to) {
    int e = 0, c = 0; if (s.kind() == FREE) for (int i = 0; i < 4; i++) e += s.p[P_CELL + i].empty();
    for (int i = 0; i < s.cols(); i++) c += P_COL + i != to && s.p[P_COL + i].empty();
    return (e + 1) << c;
}
static bool canDrop(const State& s, int from, int i, int to) {
    if (from == to || !canPick(s, from, i)) return false;
    const Pile& t = s.p[to]; u16 c = s.p[from][i]; int n = (int)s.p[from].size() - i, k = s.kind();
    if (to == P_WASTE) return ontoWaste(k) && isCol(from) && !t.empty() && nextTo(rankOf(t.back()), rankOf(c), k == TRI);
    if (isFound(to)) return n == 1 && fitsHome(s, c, to);
    if (isCell(to)) return k == FREE && n == 1 && t.empty();
    if (!isCol(to) || to >= P_COL + s.cols() || ontoWaste(k)) return false;
    if (k == CRES) return !t.empty() && suitOf(s, t.back()) == suitOf(s, c) && nextTo(rankOf(t.back()), rankOf(c), true);
    if ((k == FREE || k == FORTY) && n > freeCap(s, to)) return false;
    if (t.empty()) return k == KLON || k == YUK || k == SCOR ? rankOf(c) == 12 : k == CANF ? s.p[P_RES].empty() : true;
    if (!isUp(t.back()) || !nextDown(s, t.back(), c)) return false;
    return k == SPID ? true : bySuit(k) ? suitOf(s, t.back()) == suitOf(s, c) : colorOf(s, t.back()) != colorOf(s, c);
}
// returns true when the move finished a run that leaves the table
static bool doMove(State& s, int from, int i, int to) {
    Pile& a = s.p[from]; Pile& b = s.p[to];
    b.insert(b.end(), a.begin() + i, a.end()); a.resize(i); flipTop(s, from); s.moves++;
    if (s.kind() == CANF && isCol(from) && a.empty() && !s.p[P_RES].empty()) { a.push_back(s.p[P_RES].back()); s.p[P_RES].pop_back(); flipTop(s, P_RES); }
    bool run = takeRun(s, to); return takeRun(s, from) || run;   // in scorpion a finished run can also be laid bare
}

enum { ST_NONE, ST_OK, ST_RECYCLE, ST_BLOCKED, ST_SHIFT };
static bool canTap(const State& s) { return s.kind() == CRES ? s.shifts > 0 : !s.p[P_STOCK].empty() || (redeals(s.kind()) && !s.p[P_WASTE].empty()); }
static int tapStock(State& s) {
    Pile& st = s.p[P_STOCK]; Pile& w = s.p[P_WASTE]; int k = s.kind(); if (!canTap(s)) return ST_NONE;
    if (k == CRES) { for (int c = 0; c < s.cols(); c++) { Pile& v = s.p[P_COL + c]; if (v.size() > 1) std::rotate(v.begin(), v.begin() + 1, v.end()); } s.shifts--; s.moves++; return ST_SHIFT; }
    if (k == SCOR) { for (int c = 0; !st.empty(); c++) { s.p[P_COL + c].push_back(st.back() | UP); st.pop_back(); } for (int c = 0; c < s.cols(); c++) takeRun(s, P_COL + c); s.moves++; return ST_OK; }
    if (k == SPID) {
        int cards = 0, empty = 0; for (int c = 0; c < s.cols(); c++) { cards += (int)s.p[P_COL + c].size(); empty += s.p[P_COL + c].empty(); }
        if (empty && cards >= s.cols()) return ST_BLOCKED;   // every column needs a card first, if there are enough to go round
        for (int c = 0; c < s.cols() && !st.empty(); c++) { s.p[P_COL + c].push_back(st.back() | UP); st.pop_back(); }
        for (int c = 0; c < s.cols(); c++) takeRun(s, P_COL + c);
        s.moves++; return ST_OK;
    }
    if (st.empty()) { while (!w.empty()) { st.push_back(w.back() & ~UP); w.pop_back(); } s.moves++; return ST_RECYCLE; }
    for (int j = 0; j < (redeals(k) ? s.draw : 1) && !st.empty(); j++) { w.push_back(st.back() | UP); st.pop_back(); }
    s.moves++; return ST_OK;
}
static int homeCount(const State& s) { int n = 0; for (int f = P_FOUND; f < P_COL; f++) n += (int)s.p[f].size(); return n; }
static bool isWon(const State& s) {
    if (!ontoWaste(s.kind())) return homeCount(s) == s.total();
    for (int c = 0; c < s.cols(); c++) if (!s.p[P_COL + c].empty()) return false; return true;
}

// how good a legal move looks; 0 means legal but pointless
static int scoreMove(const State& s, int from, int i, int to) {
    const Pile& a = s.p[from]; const Pile& b = s.p[to]; u16 c = a[i]; int n = (int)a.size() - i, k = s.kind();
    if (isFound(from)) return 0;
    if (isFound(to)) return 100;
    if (to == P_WASTE) {   // look one card ahead
        int more = 0; for (int q = 0; q < s.cols(); q++) { const Pile& v = s.p[P_COL + q]; if (P_COL + q != from && !v.empty() && isUp(v.back()) && (k == GOLF || !covered(s, q)) && nextTo(rankOf(v.back()), rankOf(c), k == TRI)) more++; }
        if (k == GOLF && i > 0 && nextTo(rankOf(a[i - 1]), rankOf(c), false)) more++;
        return 50 + tmin(more, 4) * 6 + (k == GOLF ? tmin(i, 5) : 0);
    }
    if (isCell(to)) return from == P_WASTE || isCell(from) ? 0 : 5;
    bool bares = i > 0 && !isUp(a[i - 1]), clears = i == 0, sits = i > 0 && linked(s, a[i - 1], c);
    if (k == KLON) {
        if (from == P_WASTE) return 60;
        if (bares) return 80 - i;
        if (clears) return b.empty() ? 0 : 40;
        return i > 0 && homeOf(s, a[i - 1]) >= 0 ? 50 : 0;
    }
    if (k == YUK || k == SCOR) {
        if (sits) return 0;
        if (b.empty()) return clears ? 0 : bares ? 70 : 20;
        return bares ? 80 : clears ? 45 : 35;
    }
    if (k == CANF) {
        if (from == P_RES) return 75;
        if (from == P_WASTE) return b.empty() ? 20 : 55;
        if (clears) return b.empty() ? 0 : s.p[P_RES].empty() ? 30 : 60;
        return i > 0 && homeOf(s, a[i - 1]) >= 0 ? 50 : 0;
    }
    if (k == FORTY) {
        if (from == P_WASTE) return b.empty() ? 8 : 45;
        if (sits) return 0;
        return b.empty() ? (clears ? 0 : 10) : clears ? 60 : 50;
    }
    if (k == CRES) {
        if (clears) return 10;
        return homeOf(s, a[i - 1]) >= 0 ? 60 : 15;
    }
    if (k == FREE) {
        if (isCell(from)) return b.empty() ? 8 : 70;
        if (b.empty()) return clears ? 0 : 10;
        if (sits) return 0;
        return clears ? 65 : 45 + (n > 3 ? 3 : n);
    }
    bool sat = i > 0 && isUp(a[i - 1]) && rankOf(a[i - 1]) == rankOf(c) + 1;
    if (b.empty()) return clears || sits ? 0 : bares ? 25 : 12;
    bool same = suitOf(s, b.back()) == suitOf(s, c);
    if (sits) {   // only worth breaking a run to join a longer one
        if (!same) return 0;
        int la = 0, lb = 0; for (int j = i; j > 0 && linked(s, a[j - 1], a[j]); j--) la++;
        for (int j = (int)b.size(); j > 0 && (j == (int)b.size() || linked(s, b[j - 1], b[j])); j--) lb++;
        return lb > la ? 30 : 0;
    }
    if (same) return 90 + (bares || clears ? 5 : 0);
    if (sat) return 0;
    return clears ? 60 : bares ? 55 : 35;
}
struct Mv { int from, i, to, score; };
static void listMoves(const State& s, std::vector<Mv>& out) {
    out.clear(); bool loose = s.kind() == YUK || s.kind() == SCOR, waste = ontoWaste(s.kind());
    for (int f = P_WASTE; f < P_COL + s.cols(); f++) {
        for (int i = (int)s.p[f].size() - 1; i >= 0 && (loose ? isUp(s.p[f][i]) : true) && canPick(s, f, i); i--) {
            bool cell = false;
            for (int t = waste ? P_WASTE : P_CELL; t < (waste ? P_WASTE + 1 : P_COL + s.cols()); t++) {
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
    if (redeals(s.kind())) {
        for (auto& v : m) if (v.score > 0) return false;
        State t = s; for (int p = 0; p < 2; p++) for (u16 c : s.p[p]) { t.p[P_WASTE].assign(1, (u16)(c | UP)); for (int q = P_FOUND; q < P_COL + s.cols(); q++) if (canDrop(t, P_WASTE, 0, q)) return false; }
    } else if (canTap(s)) return false;
    for (auto& v : m) if (!isFound(v.from)) return false;   // splitting a run may still open something up
    return true;
}
// one step of finishing by itself: a card home, or a turn of the stock. false when neither is possible
static bool finishStep(State& s) {
    if (!hasHomes(s.kind())) return false;
    int best = -1, br = 99; for (int f = P_WASTE; f < P_COL + s.cols(); f++) { if (isFound(f) || s.p[f].empty()) continue; u16 c = s.p[f].back(); if (rankOf(c) < br && homeOf(s, c) >= 0) { best = f; br = rankOf(c); } }
    if (best >= 0) { doMove(s, best, (int)s.p[best].size() - 1, homeOf(s, s.p[best].back())); return true; }
    return s.kind() != CRES && tapStock(s) != ST_NONE;
}
static bool canFinish(const State& s) {
    if (!hasHomes(s.kind()) || isWon(s) || (s.kind() == CANF && !s.p[P_RES].empty())) return false;
    for (int c = 0; c < s.cols(); c++) for (u16 q : s.p[P_COL + c]) if (!isUp(q)) return false;
    State t = s; int home = homeCount(t), idle = 0;
    while (!isWon(t)) { if (!finishStep(t)) return false; int h = homeCount(t); if (h > home) { home = h; idle = 0; } else if (++idle > (int)(t.p[P_STOCK].size() + t.p[P_WASTE].size()) + 3) return false; }
    return true;
}
// every card exactly once, every pile in a shape the rules allow
static bool isSane(const State& s) {
    std::vector<int> seen(s.total(), 0); int n = 0, k = s.kind();
    for (int p = 0; p < P_N; p++) for (u16 c : s.p[p]) { if (cid(c) >= s.total() || seen[cid(c)]++) return false; n++; }
    if (n != s.total() || s.base < 0 || s.base > 12 || s.shifts < 0 || s.shifts > 3) return false;
    for (int p = P_COL + s.cols(); p < P_N; p++) if (!s.p[p].empty()) return false;
    for (int p = P_CELL; p < P_FOUND; p++) if (s.p[p].size() > (k == FREE ? 1u : k == CANF && p == P_RES ? 13u : 0u)) return false;
    for (int p = P_FOUND; p < P_COL; p++) {
        const Pile& v = s.p[p]; if (p >= P_FOUND + foundCount(s)) { if (!v.empty()) return false; continue; }
        if (runsLeave(k)) { if (!v.empty() && v.size() != 13) return false; }
        else { if (v.size() > 13) return false; for (size_t j = 0; j < v.size(); j++) if (rankOf(v[j]) != foundRank(s, p, (int)j) || suitOf(s, v[j]) != foundSuit(s, p)) return false; }
    }
    for (int c = 0; c < s.cols(); c++) { const Pile& v = s.p[P_COL + c]; if (v.empty()) continue; if (k == TRI ? v.size() > 1 || isUp(v[0]) == covered(s, c) : !isUp(v.back())) return false; }
    if ((k == FREE || k == YUK || k == CRES) && !s.p[P_STOCK].empty()) return false;
    if (ontoWaste(k) ? s.p[P_WASTE].empty() : (k != KLON && k != CANF && k != FORTY && !s.p[P_WASTE].empty())) return false;
    return true;
}
