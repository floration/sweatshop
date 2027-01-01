// spice.h - the second lab for the test rooms. hunt.h asks which tricks a room can't do without; this one also asks how much floor there is to walk on, and whether the way through is worth finding.
// "-5 l"             takes every room of rooms.h apart: free floor, what is done on the way, by whom, which tricks and which notions it needs
// "-5 W secs i j"    gives the rooms i, j ... more floor. The way through stays the same: the same ladders laid at the same heights and the same levers moved in the same order, all of it still forced, all its tricks still needed
// "-5 S secs i j"    makes them more interesting, beginning with the room itself. What comes out is another puzzle
// "-5 N secs n m"    looks for rooms that need the notions n, m ...
#pragma once
#include "hunt.h"
#include "rooms.h"
#include <atomic>

// Observations that are no single step but something about a whole way. Each is a question: can it be done if nobody ever does this? If it is about both men, or both directions, it is asked once for each, and the answer has to be no both times
enum { O_TURNS, O_BOTHCARRY, O_RETURN, O_FREIGHT, O_PROP, O_STOOL, O_HIGHSWING, O_ABOVE, O_ROOF, O_OPERATOR, O_SELF, O_N };
struct Notion { const char *name, *says; int worth, sides; };
static const Notion NOTION[O_N] = {
    { "Taking turns", "each of them has to be carried by the other one once", 6, 2 }, { "Two carriers", "one man alone can't do all the carrying, whichever it is", 4, 2 }, { "Return trip", "a lift has to go up and also come down", 4, 2 }, { "Freight", "a lift lowers a ladder that nobody holds", 4, 1 }, { "Prop", "a lift is all that a ladder rests on", 4, 1 }, { "Step stool", "a lying ladder is the step up to something higher", 4, 1 },
    { "High swing", "a ladder has to be turned above the head", 2, 1 }, { "From the rungs", "pick up a ladder while standing on another", 5, 1 }, { "Roofer", "lay a ladder while standing on another", 5, 1 }, { "Operator", "one works the lever while the other one rides the block", 3, 1 }, { "Self service", "he works the lever of the block he stands on", 3, 1 } };
static bool notionStep(int n, int side, const RoomRules& R, const RoomS& a, const RoomS& o, RoomAct c, uint32_t mk) {
    const int w = c.w, k = a.held(w); const bool lever = k < 0 && (c.m == RM_UP || c.m == RM_DOWN); switch (n) {
    case O_TURNS: return 1 - w == side && (mk & (1u << D_ELEVATOR | 1u << D_SWING | 1u << D_FERRY));
    case O_BOTHCARRY: return c.m == RM_LADDER && k < 0 && w == side;
    case O_RETURN: return lever && (c.m == RM_UP) == (side == 0);
    case O_FREIGHT: if (lever && c.m == RM_DOWN && o.n == a.n) for (int q = 0; q < a.n; q++) if (a.a[q].held < 0 && o.a[q].l == a.a[q].l && o.a[q].z < a.a[q].z) return true; return false;
    case O_PROP: { if (c.m != RM_LADDER || k < 0) return false; YLad L = a.a[k]; const int u = R.under(a, L); for (int j = 0; j < L.len; j++) { const int i = R.tile(L, j); if (R.top(a, i) == u && !R.b.ch[i]) return false; } return true; }
    case O_STOOL: return c.m < 2 && o.f[w] > a.f[w] && R.ridden(a, w) >= 0 && R.ridden(o, w) < 0;
    case O_HIGHSWING: return (c.m == RM_LEFT || c.m == RM_RIGHT) && k >= 0 && a.a[k].k == 3;
    case O_ABOVE: return c.m == RM_LADDER && k < 0 && R.ridden(a, w) >= 0 && R.ridden(o, w) >= 0;
    case O_ROOF: return c.m == RM_LADDER && k >= 0 && R.ridden(a, w) >= 0;
    case O_OPERATOR: return lever && o.f[1 - w] != a.f[1 - w];
    case O_SELF: return lever && o.f[w] != a.f[w]; } return false;
}
static std::string notionList(uint32_t m) { std::string r; for (int t = 0; t < O_N; t++) if (m >> t & 1) { if (!r.empty()) r += ", "; r += NOTION[t].name; } return r; }

// a room as text that can be changed, the goal included
struct Yard {
    struct Th { char c; int n, x, y; }; int w = 0, h = 0; std::string t; std::vector<Th> th;
    std::string map() const { std::string r; for (int y = 0; y < h; y++) { if (y) r += '|'; r += t.substr(y * w, w); } return r; }
    std::string things() const { std::string r; char b[40]; for (const Th& q : th) { if (q.c == 'a' || q.c == 'b') snprintf(b, sizeof b, "%c%d", q.c, q.n); else if (strchr("hvgG", q.c)) snprintf(b, sizeof b, "%c%d %d %d", q.c, q.n, q.x, q.y); else snprintf(b, sizeof b, "%c %d %d", q.c, q.x, q.y); if (!r.empty()) r += ", "; r += b; } return r; }
    bool parse(const char* m, const char* q) { *this = Yard(); w = (int)strcspn(m, "|"); h = 1; for (; *m; m++) { if (*m == '|') h++; else t += *m; } while (*q) { while (*q == ' ' || *q == ',') q++; if (!*q) break; Th a = { *q++, 0, 0, 0 }; if (a.c == 'a' || a.c == 'b') a.n = atoi(q); else if (strchr("hvgG", a.c)) sscanf(q, "%d %d %d", &a.n, &a.x, &a.y); else sscanf(q, "%d %d", &a.x, &a.y); th.push_back(a); while (*q && *q != ',') q++; } return (int)t.size() == w * h; }
    bool rim(int i) const { const int x = i % w, y = i / w; return !x || !y || x == w - 1 || y == h - 1; }
    static bool solid(char c) { return c == '#' || (c >= 'x' && c <= 'z'); } static bool lever(char c) { return c >= 'A' && c <= 'D'; }
    bool pads() const { for (const Th& q : th) if (q.c == 'p') return true; return false; }
    // legroom: squares of two by two tiles that are nothing but ground. A corridor has none, whatever its length
    int squares() const { int n = 0; for (int y = 1; y + 2 < h; y++) for (int x = 1; x + 2 < w; x++) n += t[y * w + x] == '.' && t[y * w + x + 1] == '.' && t[y * w + w + x] == '.' && t[y * w + w + x + 1] == '.'; return n; }
    // the same, but only where something happens: way marks the tiles somebody stands on or a ladder lies on. An empty hall next door is no legroom, and more than a little of it only makes the room harder to see
    float legroom(const std::vector<char>& way, const std::vector<char>& feet) const {
        auto by = [&](int x, int y, int d) { for (int b = std::max(0, y - d); b <= std::min(h - 1, y + d); b++) for (int a = std::max(0, x - d); a <= std::min(w - 1, x + d); a++) if (way[b * w + a]) return true; return false; }; int sq = 0, idle = 0, air = 0, n = 0;
        for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) { const int i = y * w + x; if (x < w - 2 && y < h - 2 && t[i] == '.' && t[i + 1] == '.' && t[i + w] == '.' && t[i + w + 1] == '.') sq += way[i] || way[i + 1] || way[i + w] || way[i + w + 1]; idle += !by(x, y, 2); if (feet[i]) { n++; for (int b = -1; b < 2; b++) for (int a = -1; a < 2; a++) { const char c = t[i + b * w + a]; air += (a || b) && (c == '.' || c == 'a' || c == 'b'); } } }
        return .6f * std::min(sq, 14) + 1.3f * (n ? (float)air / n : 0) - .45f * idle; }
    int ground() const { int n = 0; for (int i = 0; i < w * h; i++) n += !rim(i) && t[i] == '.'; return n; } int inner() const { return (w - 2) * (h - 2); }
    // an outer wall that jumps up and down for no reason is hard to read, and so are lifts nobody uses
    float jagged() const { auto hi = [&](int x, int y) { const char c = t[y * w + x]; return c == '#' ? 5 : c >= 'x' && c <= 'z' ? c - 'x' + 1 : 0; }; int n = 0, l = 0; auto go = [&](int x, int y, int X, int Y) { const int a = hi(x, y), b = hi(X, Y); n += a && b && a != b; }; for (int x = 0; x + 1 < w; x++) { go(x, 0, x + 1, 0); go(x, h - 1, x + 1, h - 1); } for (int y = 0; y + 1 < h; y++) { go(0, y, 0, y + 1); go(w - 1, y, w - 1, y + 1); } for (char c : t) l += c == 'a' || c == 'b'; return .18f * n + .15f * std::max(0, l - 2); }
    int pillars() const { int n = 0; for (int i = 0; i < w * h; i++) n += !rim(i) && (solid(t[i]) || lever(t[i])); return n; }
    // one more row or column of ground in front of line k
    void widen(bool col, int k, char (*pick)(char, char, int), int seed) {
        const int W = col ? w + 1 : w, H = col ? h : h + 1; std::string o(W * H, '.'); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const int c = col ? x : y; char v; if (c == k) { const char a = col ? t[y * w + k - 1] : t[(k - 1) * w + x], b = col ? t[y * w + k] : t[k * w + x]; const bool r = col ? !y || y == H - 1 : !x || x == W - 1; v = r ? (solid(b) ? b : solid(a) ? a : 'x') : pick(a, b, seed + x * 7 + y * 13); if (r && lever(a) && lever(b)) v = 'x'; } else { const int sx = col && x > k ? x - 1 : x, sy = !col && y > k ? y - 1 : y; v = t[sy * w + sx]; } o[y * W + x] = v; }
        t = o; w = W; h = H; for (Th& q : th) if (q.c != 'a' && q.c != 'b') { int& c = col ? q.x : q.y; if (c >= k) c++; }
    }
};
struct Tasted { bool solved = false; int steps = 0, strokes = 0, hands = 0, tail = 0, deeds = 0, forced = 0, squares = 0; uint32_t needs = 0, used = 0, notes = 0; std::string sig, says, keys; size_t places = 0; float fit = -99, leg = 0; };

struct Cook {
    Hunter::Dice r; RoomSeek S; size_t cap = 400000; long long rooms = 0, places = 0; int want = -1;   // want: a notion that has to be in it
    // can it be done without notion n?
    bool without(const RoomRules& R, const RoomS& s, int n, int side) { S.apart = n == O_TURNS || n == O_BOTHCARRY; const int e = S.run(R, s, 0, S.apart ? cap * 2 : cap, false, [&](const RoomS& a, const RoomS& o, RoomAct c, uint32_t mk) { return notionStep(n, side, R, a, o, c, mk); }); S.apart = false; places += S.q.size(); return e >= 0 || S.full; }
    // mode 0: everything, for the list. 1: wider, the way through has to stay like `as`. 2: more interesting. least: below that it isn't worth a closer look
    Tasted taste(const Yard& Y, int mode, const Tasted* as, float least) {
        Tasted T; RoomRules R; RoomS s0; if (!R.read(Y.map().c_str(), Y.things().c_str(), s0)) return T; rooms++; const int e = S.run(R, s0, 0, cap); places += S.q.size(); if (e < 0 || S.q.size() < 30) return T; T.solved = true; T.places = S.q.size(); T.squares = Y.squares();
        std::vector<RoomDeed> deed; std::vector<RoomAct> path; uint32_t seen = 0; int last = -1, lastLever = -1, lastDir = 0; char b[60]; std::vector<char> way(Y.w * Y.h), feet(Y.w * Y.h); auto mark = [&](const RoomS& q) { auto put = [&](int i, bool f) { const int x = R.mx(i), y = R.my(i); if (x >= 0 && y >= 0 && x < Y.w && y < Y.h) { way[y * Y.w + x] = 1; if (f) feet[y * Y.w + x] = 1; } }; put(q.p[0], true); put(q.p[1], true); for (int k = 0; k < q.n; k++) if (q.a[k].held < 0) for (int j = 0; j < q.a[k].len; j++) put(R.tile(q.a[k], j), false); }; mark(s0); RoomS prev = s0; static const char UP[] = "0123456789";
        for (int i : S.path(e)) {
            const auto& n = S.q[i]; const RoomS& a = S.q[n.from].s; path.push_back(n.a); mark(n.s); T.used |= n.mk; for (int t = 0; t < O_N; t++) for (int v = 0; v < NOTION[t].sides; v++) if (notionStep(t, v, R, a, n.s, n.a, n.mk)) seen |= 1u << (t * 2 + v);
            const int w = n.a.w, k = a.held(w); T.tail++; RoomDeed D = {}; std::string what; if (n.a.m == RM_LADDER && k >= 0) { D.lay = true; D.L = a.a[k]; const int u = R.under(a, D.L); snprintf(b, sizeof b, "%d%c%c", D.L.len, D.L.ax ? 'v' : 'h', UP[std::max(0, u)]); T.sig += b; T.sig += ' '; snprintf(b, sizeof b, "%s lays the %d at %d,%d (%.1f high)", w ? "o" : "x", D.L.len, R.mx(D.L.l), R.my(D.L.l), u * .5f); what = b; lastLever = -1; T.strokes++; }
            else if (k < 0 && (n.a.m == RM_UP || n.a.m == RM_DOWN)) { int g = a.lift[0] != n.s.lift[0] ? 0 : 1; D.ch = (uint8_t)g; D.from = a.lift[g]; D.to = n.s.lift[g]; snprintf(b, sizeof b, "%c%d%d ", 'a' + g, D.from, D.to); T.sig += b; if (lastLever != g || lastDir != n.a.m) T.strokes++; lastLever = g; lastDir = n.a.m; snprintf(b, sizeof b, "%s moves %c to %d", w ? "o" : "x", 'a' + g, D.to); what = b; } else if (n.a.m == RM_LADDER) { lastLever = -1; snprintf(b, sizeof b, "%s takes one", w ? "o" : "x"); T.says += std::string(b) + "; "; continue; } else continue;
            deed.push_back(D); if (last >= 0 && last != w) T.hands++; last = w; T.tail = 0; T.says += what + "; "; (void)prev;
        }
        T.steps = (int)path.size(); T.deeds = (int)deed.size(); if (!T.deeds) return T;
        const float roomy = Y.legroom(way, feet) - .2f * Y.pillars() - Y.jagged(); T.leg = roomy; if (mode == 1) T.fit = roomy - 4.f * differ(T.sig, as->sig) - .25f * std::max(0, T.steps - as->steps - 5); if (mode == 2) { float v = 0; for (int t = 0; t < D_N; t++) if (T.used >> t & 1 && TRICK[t].worth > 1) v += TRICK[t].worth; for (int t = 0; t < O_N; t++) if ((seen >> (t * 2) & 3) == (NOTION[t].sides > 1 ? 3u : 1u)) v += NOTION[t].worth; if (as) for (int t = 0; t < D_N; t++) if (as->needs >> t & 1 && !(T.used >> t & 1)) v -= TRICK[t].worth * .6f; T.fit = roomy * .8f + v + plain(T) + 7;   /* it should still be about what its name says */ if (want >= 0 && (seen >> (want * 2) & 3) != (NOTION[want].sides > 1 ? 3u : 1u)) { T.fit = -50 + roomy * .1f + T.strokes; return T; } }
        if (mode && T.fit < least) return T;
        for (const RoomDeed& D : deed) { const bool f = S.run(R, s0, 0, cap, false, [&](const RoomS& a, const RoomS& o, RoomAct c, uint32_t) { return D.is(a, o, c); }) < 0 && !S.full; places += S.q.size(); T.forced += f; if (mode == 1 && !f) { T.fit -= 4; if (T.fit < least) return T; } if (mode == 2 && !f) { T.fit -= 7.f / T.deeds + 1; if (T.fit < least) return T; } }
        for (int t = 0; t < D_N; t++) { if (!(T.used >> t & 1) || (mode == 1 && !(as->needs >> t & 1)) || (mode == 2 && TRICK[t].worth < 2)) continue; const bool n = S.run(R, s0, 1u << t, cap) < 0 && !S.full; places += S.q.size(); if (n) T.needs |= 1u << t; else if (mode == 2) { T.fit -= TRICK[t].worth; if (T.fit < least) return T; } }
        if (mode == 1) { for (int t = 0; t < D_N; t++) if (as->needs >> t & 1 && !(T.needs >> t & 1)) T.fit -= 4; return T; }
        for (int t = 0; t < O_N; t++) { if ((seen >> (t * 2) & 3) != (NOTION[t].sides > 1 ? 3u : 1u)) continue; bool n = true; for (int v = 0; n && v < NOTION[t].sides; v++) n = !without(R, s0, t, v); if (n) T.notes |= 1u << t; else if (mode == 2) { T.fit -= NOTION[t].worth; if (t == want) T.fit -= 20; if (T.fit < least) return T; } }
        if (!mode) T.keys = roomKeys(R, s0, path); return T;
    }
    // what makes a way through dull: one or two things to do and then a walk, the same man doing all of it, long walks in between
    static float plain(const Tasted& T) { return 1.3f * std::min(T.strokes, 7) + 1.1f * std::min(T.hands, 4) - (T.strokes < 4 ? 4.f * (4 - T.strokes) : 0) - .35f * std::max(0, T.tail - 6) - .22f * std::max(0, T.steps - 14 - 5 * T.strokes) - .8f * std::max(0, T.strokes - 9); }
    static int differ(const std::string& a, const std::string& b) { auto cut = [](const std::string& s) { std::vector<std::string> v; std::string q; for (char c : s) if (c == ' ') { v.push_back(q); q.clear(); } else q += c; return v; }; const auto A = cut(a), B = cut(b); std::vector<int> d(B.size() + 1); for (size_t j = 0; j <= B.size(); j++) d[j] = (int)j; for (size_t i = 1; i <= A.size(); i++) { int was = d[0]; d[0] = (int)i; for (size_t j = 1; j <= B.size(); j++) { const int k = d[j]; d[j] = std::min({ d[j] + 1, d[j - 1] + 1, was + (A[i - 1] != B[j - 1]) }); was = k; } } return d[B.size()]; }
    static char pickOpen(char a, char b, int s) { (void)s; if (a == '~' && b == '~') return '~'; return '.'; }
    static char pickSame(char a, char b, int s) { const char c = s & 1 ? a : b; return Yard::solid(c) || Yard::lever(c) ? '.' : c; }
    void change(Yard& Y, int mode) {
        const int W0 = mode == 1 ? 11 : 10; for (int n = 1 + r.i(3); n > 0; n--) {
            const int q = r.i(20), i = (1 + r.i(Y.h - 2)) * Y.w + 1 + r.i(Y.w - 2); if (q < 4) { const bool col = r.i(2) != 0; if ((col ? Y.w : Y.h) >= (col ? W0 : 9)) { if (!Yard::lever(Y.t[i])) Y.t[i] = '.'; continue; } Y.widen(col, 1 + r.i((col ? Y.w : Y.h) - 1), r.i(3) ? pickOpen : pickSame, r.i(1000)); }
            else if (q < 9) { if (!Yard::lever(Y.t[i])) Y.t[i] = '.'; } else if (q < 12) { if (!Yard::lever(Y.t[i])) Y.t[i] = "~~~~112233#"[r.i(11)]; } else if (q < 13) { char c = 0; for (char d : Y.t) if (d == 'a' || (d == 'b' && r.i(2))) c = d; if (c && !Yard::lever(Y.t[i])) Y.t[i] = c; }
            else if (q < 14) { const int k = r.i(Y.w * Y.h); if (Y.rim(k) && !Yard::lever(Y.t[k])) Y.t[k] = "xxxyz#"[r.i(6)]; } else if (q < 15) { int a = -1; for (int k = 0, o = r.i(Y.w * Y.h); k < Y.w * Y.h; k++) { const int j = (k + o) % (Y.w * Y.h); if (Yard::lever(Y.t[j])) { a = j; break; } } if (a < 0) continue; const int k = r.i(Y.w * Y.h), x = k % Y.w, y = k / Y.w; if (Yard::lever(Y.t[k]) || ((!x || x == Y.w - 1) && (!y || y == Y.h - 1)) || (!Y.rim(k) && r.i(3))) continue; const char c = Y.t[a]; Y.t[a] = Y.rim(a) ? 'x' : '.'; Y.t[k] = c; }
            else if (q < 16) { const int d = r.i(4), x = i % Y.w + DX[d], y = i / Y.w + DY[d]; if (x > 0 && y > 0 && x < Y.w - 1 && y < Y.h - 1) std::swap(Y.t[i], Y.t[y * Y.w + x]); }
            else { Yard::Th& t = Y.th[r.i((int)Y.th.size())]; if (t.c == 'a' || t.c == 'b') { if (mode == 2) t.n = r.i(4); continue; } if (mode == 2 && !r.i(3)) { t.x = i % Y.w; t.y = i / Y.w; if (strchr("hv", t.c) && r.i(2)) { t.c ^= 'h' ^ 'v'; if (!r.i(3)) t.n = std::min(5, std::max(2, t.n + (r.i(2) ? 1 : -1))); } } else { const int d = r.i(4); t.x += DX[d]; t.y += DY[d]; } if (t.c == 'm' || t.c == 'p') { t.x = std::min(Y.w - 2, std::max(1, t.x)); t.y = std::min(Y.h - 2, std::max(1, t.y)); } }
        }
    }
    bool fits(const Yard& Y) const { for (const auto& q : Y.th) if (strchr("hv", q.c) && (q.x < 1 || q.y < 1 || q.x + (q.c == 'h' ? q.n : 1) > Y.w - 1 || q.y + (q.c == 'v' ? q.n : 1) > Y.h - 1)) return false; return (Y.w + 6) * (Y.h + 6) <= MAXT; }   // three tiles of outside all round
    // another goal for the two men, the one with the most to it
    void aim(Yard& Y) { RoomRules R; RoomS s0; if (!Y.pads() || !R.read(Y.map().c_str(), Y.things().c_str(), s0)) return; S.run(R, s0, 0, cap / 3, true); places += S.q.size(); const size_t N = S.q.size(); std::vector<uint32_t> acc(N); std::vector<uint8_t> st(N), hand(N); std::vector<char> done(65536); float bv = -1; int best = -1;
        for (size_t i = 1; i < N; i++) { const auto& n = S.q[i]; const RoomS& a = S.q[n.from].s; const bool act = (n.a.m == RM_LADDER && a.held(n.a.w) >= 0) || (a.held(n.a.w) < 0 && (n.a.m == RM_UP || n.a.m == RM_DOWN)); acc[i] = acc[n.from] | n.mk; st[i] = (uint8_t)(st[n.from] + act); const RoomS& s = n.s; if (s.p[0] == s.p[1] || ((R.x[s.p[0]] | R.x[s.p[1]]) & (RoomRules::X_BARS | RoomRules::X_OUT)) || s.f[0] != R.top(s, s.p[0]) || s.f[1] != R.top(s, s.p[1])) continue; const int id = Hunter::pair(s); if (done[id]) continue; done[id] = 1; const float v = Hunter::worth(acc[i]) + 1.2f * std::min<int>(st[i], 8) + r.i(100) * .06f; if (v > bv) { bv = v; best = (int)i; } }
        if (best < 0) return; const RoomS& s = S.q[best].s; int k = 0; for (auto& q : Y.th) if (q.c == 'p') { q.x = R.mx(s.p[k]); q.y = R.my(s.p[k]); k++; } }
    // a new one from nothing, with more floor than hunt.h would give it
    void fresh(Yard& Y, const Breed& B) { Y = Yard(); Y.w = 8 + r.i(3); Y.h = 7 + r.i(2); Y.t.assign(Y.w * Y.h, 'x'); auto in = [&]() { return (1 + r.i(Y.h - 2)) * Y.w + 1 + r.i(Y.w - 2); }; for (int i = 0; i < Y.w * Y.h; i++) if (!Y.rim(i)) { const int q = r.i(100); Y.t[i] = q < 16 ? '~' : q < 34 ? "112233"[r.i(6)] : q < 38 ? '#' : '.'; } for (int k = 0; k < B.lifts; k++) { int i; do i = r.i(Y.w * Y.h); while (!Y.rim(i) || i % Y.w == 0 && (i < Y.w || i >= Y.w * (Y.h - 1)) || i % Y.w == Y.w - 1 && (i < Y.w || i >= Y.w * (Y.h - 1))); Y.t[i] = (char)('A' + k); for (int n = 1 + r.i(3); n > 0; n--) Y.t[in()] = (char)('a' + k); Y.th.push_back({ (char)('a' + k), r.i(4), 0, 0 }); }
        auto thing = [&](char c, int n) { const int i = in(); Yard::Th q = { c, n, i % Y.w, i / Y.w }; if (c == 'h') { if (r.i(2)) q.c = 'v'; if (q.c == 'h') q.x = 1 + r.i(std::max(1, Y.w - 1 - n)); else q.y = 1 + r.i(std::max(1, Y.h - 1 - n)); } if ((c == 's' || c == 'w') && r.i(2)) q.c = (char)(c - 32); Y.th.push_back(q); }; for (int L : B.lads) if (L) thing('h', L); thing('m', 0); thing('m', 0); for (int k = 0; k < B.saws; k++) thing('s', 0); for (int k = 0; k < B.welds; k++) thing('w', 0); thing('p', 0); thing('p', 0); }
};
static void yardPrint(FILE* out, const char* name, const Yard& Y, Cook& C, const Tasted* as) {
    std::string mp = Y.map(), ts = Y.things(); C.want = -1; Yard U; U.parse(mp.c_str(), ts.c_str()); const Tasted T = C.taste(U, 0, 0, 0); std::string pic = mp; for (char& c : pic) if (c == '|') c = '\n';
    fprintf(out, "---- %s: legroom %.1f, %d squares,%d of %d ground, %d steps, %d strokes, %d hand-overs, tail %d, %d of %d forced, %d places%s\n%s\nneeds %s%s%s\n%s\n    { \"%s\", \"%s\", \"%s\", 0x%xu, \"%s\" },\n\n", name, T.leg, T.squares, Y.ground(), Y.inner(), T.steps, T.strokes, T.hands, T.tail, T.forced, T.deeds, (int)T.places, as ? as->sig == T.sig && (as->needs & ~T.needs) == 0 ? ", SAME WAY" : ", another way" : "", pic.c_str(), trickList(T.needs).c_str(), T.notes ? "  +  " : "", notionList(T.notes).c_str(), T.says.c_str(), name, mp.c_str(), ts.c_str(), T.needs, T.keys.c_str()); fflush(out);
}
static void spiceList(FILE* out) { std::vector<std::string> res(NROOM); std::atomic<int> next{ 2 }; std::vector<std::thread> th; for (int t = 0; t < 10; t++) th.emplace_back([&]() { for (;;) { const int i = next++; if (i >= NROOM) return; Cook C; C.cap = 900000; Yard Y; Y.parse(ROOMS[i].map, ROOMS[i].things); const std::string fn = "obj/l" + std::to_string(i) + ".txt"; if (FILE* f = fopen(fn.c_str(), "w+")) { yardPrint(f, (std::to_string(i) + " " + ROOMS[i].name).c_str(), Y, C, 0); rewind(f); char b[2000]; while (fgets(b, sizeof b, f)) res[i] += b; fclose(f); remove(fn.c_str()); } } }); for (auto& x : th) x.join(); for (auto& s : res) fprintf(out, "%s", s.c_str()); }
// mode 1 wider, 2 more interesting, 3 a notion out of nothing. Every thread climbs for itself, now and then from the best one so far
static void spice(FILE* out, int mode, float secs, int what, size_t cap) {
    Yard Y0; Tasted A; if (mode < 3) { Y0.parse(ROOMS[what].map, ROOMS[what].things); Cook C; A = C.taste(Y0, 0, 0, 0); } struct Got { Yard Y; Tasted T; }; std::vector<Got> top; std::mutex mx; const auto t0 = std::chrono::steady_clock::now(); auto past = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); }; long long rooms = 0, places = 0; int good = 0;
    std::vector<std::thread> th; for (int t = 0; t < 10; t++) th.emplace_back([&, t]() {
        Cook C; C.cap = cap; C.r.s = (uint32_t)(t * 7919 + what * 104729 + 17 + (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count()) | 1; const int m = mode == 1 ? 1 : 2; if (mode == 3) C.want = what; static const int LIFT[] = { 2, 2, 7, 10, 13 }, ANY[] = { 0, 2, 2, 9, 10, 13 };
        while (past() < secs) {
            Yard H = Y0; Tasted T; if (mode == 3) { const bool lift = what == O_RETURN || what == O_FREIGHT || what == O_PROP || what == O_OPERATOR || what == O_SELF, two = what == O_ABOVE || what == O_ROOF; for (int k = 0; k < 60 && past() < secs; k++) { Yard Q; C.fresh(Q, BREEDS[lift ? LIFT[C.r.i(5)] : two ? 9 + C.r.i(2) : ANY[C.r.i(6)]]); if (!C.fits(Q)) continue; C.aim(Q); const Tasted q = C.taste(Q, m, 0, T.fit); if (q.fit > T.fit) { T = q; H = Q; } } } else T = C.taste(H, m, &A, -98);
            float heat = 3; int stale = 0; for (; stale < 260 && past() < secs; heat *= .997f) {
                if (mode < 3 && !C.r.i(300)) { std::lock_guard<std::mutex> g(mx); if (!top.empty()) { const Got& q = top[C.r.i((int)top.size())]; H = q.Y; T = q.T; } }
                Yard N = H; C.change(N, m); if (!C.fits(N)) continue; if (m == 2 && !C.r.i(12)) C.aim(N); const float slack = C.r.i(4) ? .01f : heat * (.2f + .01f * C.r.i(100)); const Tasted q = C.taste(N, m, &A, T.fit - slack); if (q.fit < T.fit - slack) { stale++; continue; } stale = q.fit > T.fit + .05f ? 0 : stale + 1; H = N; T = q;
                const bool valid = T.forced == T.deeds && T.deeds && (m == 1 ? T.sig == A.sig && !(A.needs & ~T.needs) : mode != 3 || (T.notes >> what & 1)); if (!valid) continue; std::lock_guard<std::mutex> g(mx); good++; bool same = false; for (Got& k : top) if (m == 1 ? k.Y.map() == H.map() : k.T.sig == T.sig || k.T.needs == T.needs) { same = true; if (T.fit > k.T.fit) { k.Y = H; k.T = T; } break; } if (!same) top.push_back({ H, T }); std::sort(top.begin(), top.end(), [](const Got& a, const Got& b) { return a.T.fit > b.T.fit; }); if (top.size() > (m == 1 ? 3u : 6u)) top.pop_back(); } }
        std::lock_guard<std::mutex> g(mx); rooms += C.rooms; places += C.places; });
    for (auto& x : th) x.join(); const std::string name = mode < 3 ? ROOMS[what].name : NOTION[what].name; fprintf(out, "======== %s %d %s: %lld rooms, %lld million positions, %d good ones\n\n", mode == 1 ? "WIDER" : mode == 2 ? "SPICE" : "NOTION", what, name.c_str(), rooms, places / 1000000, good); Cook C; C.cap = 900000; if (mode < 3) yardPrint(out, "before", Y0, C, 0); for (Got& q : top) { char b[40]; snprintf(b, sizeof b, "%.1f", q.T.fit); yardPrint(out, b, q.Y, C, mode < 3 ? &A : 0); }
}
