// room.h - the rules of the test rooms, and nothing but the rules. They have nothing to do with those in sim.h except the board.
// Heights are counted in halves of a tile: 1 is hip height (0.5), 2 is shoulder height (1.0), 3 is above the head (1.5).
//   walking   tank controls: forward and back along the way he looks, a quarter turn to either side on the spot. A step goes up or down by one at most.
//   carrying  a ladder lies along the way he looks and hangs 1, 2 or 3 above his feet. It passes over every block that isn't higher than itself.
//   laying    it comes down until it rests on the highest block underneath it, or on the ground. Nothing else holds it, so one block is enough.
//   under it  a man whose feet are 1 below a ladder is stuck in it, 2 below he ducks, 3 below he just walks.
//   on it     a man can step onto a ladder, whether it rests on something or the other man just holds it, and then he goes wherever it goes, with whatever he is holding.
//   two       ladders pass over and under each other at different heights, but never through each other, and none can rest on another.
//   walls     everything has a height, the walls round the yard too. Low ones have steel bars sticking out of them: a ladder passes over them and can rest on them, but nobody can stand there.
//             Only pillars, chimneys and scaffolds go all the way up. Outside is a pit: ladders, and whoever stands on them, can hang out over it.
//   water     nobody stands in it and it holds nothing up. Ladders pass over it.
//   lifts     blocks that a man with empty hands moves up and down (0 to 3) with a lever he stands next to and looks at. They take along what is on them.
//   saws      sit on the line between two tiles of one height. A ladder that comes to rest on that line is two ladders. Welders make one out of two whose ends meet there.
#pragma once
#include "sim.h"
#include <functional>
#include <string>

enum { RM_FWD, RM_BACK, RM_LEFT, RM_RIGHT, RM_UP, RM_DOWN, RM_LADDER, RM_N };
enum { RW_NONE, RW_WALL, RW_HIGH, RW_DROP, RW_MATE, RW_STUCK, RW_BLOCK, RW_TOP, RW_HIP, RW_RESTS, RW_EMPTY, RW_FAR, RW_ONIT, RW_HIS, RW_TRAPSHIM, RW_CROSS, RW_SINK, RW_WATER, RW_LIMIT, RW_LOADED, RW_DUCK, RW_BARS, RW_PIT, RW_EDGE };
static const char* const ROOM_WHY[] = { "", "That goes all the way up.", "Too high to step up.", "Too far to step down.", "The other one is in the way.", "Stuck inside the ladder. Pick it up again, or let the other one lift it.", "The ladder is too low to get over that.", "Higher than that he can't reach.", "Lower than the hip it can only be laid down.", "It rests on a block.", "No ladder in his hands and no lever in front of him.", "Stand in the ladder to pick it up.", "He is standing on it.", "The other one is holding it.", "It would come down on the other one.", "The other ladder is in the way.", "There is nothing under it to rest on.", "There is a hole in the floor.", "The block doesn't go any further.", "Not while the one up there is holding a ladder too.", "He can't duck with a ladder above his head.", "Nobody can stand on that.", "Nothing out there but a long way down.", "It can't stick out that far." };
// what a step made use of. The search takes these away one at a time to see which rooms can't do without them
enum { D_ELEVATOR, D_SWING, D_FERRY, D_CAGE, D_RESCUE, D_LIFTFREE, D_JACK, D_HANG, D_BOOST, D_HIGHPICK, D_DUCK, D_BRIDGE, D_PLANK, D_ACROSS, D_TOWER, D_UNDERMAN, D_THREAD, D_CUT, D_CUTHIGH, D_CUTON, D_CUTLEVER, D_WELD, D_WELDHIGH, D_WELDON, D_WELDLEVER, D_CAGELEVER, D_SINKHELD, D_CAGEBRIDGE, D_LEVER, D_HANDS, D_OVER, D_OUT, D_N };
struct Trick { const char *name, *says; int worth; };
static const Trick TRICK[D_N] = {
    { "Elevator", "lift the ladder and the other one goes up with it", 2 }, { "Crane", "turn on the spot and swing the other one across on the ladder", 4 }, { "Ferry", "walk, and he comes along standing on the ladder", 3 }, { "Cage", "lay the ladder at hip height and stay locked inside it, on purpose", 4 }, { "Jailbreak", "the other one lifts the ladder off the man inside it", 4 },
    { "Floor key", "a man inside the ladder is raised by the block under his feet until he stands on top of it", 6 }, { "Car jack", "a block going up lifts a ladder that lies on it", 4 }, { "Trapdoor", "the block goes down and he stays up there, standing on the rungs", 5 }, { "Booster", "a block raises the man who is holding the ladder, higher than his arms go", 4 }, { "Off the shelf", "take a ladder from underneath at shoulder height or above, where hands on the ground couldn't have started", 2 },
    { "Limbo", "duck through under a ladder", 2 }, { "Bridge", "a ladder is a floor where there is none", 1 }, { "Gangplank", "stand on the end that nothing holds up", 1 }, { "Piggyback", "carry one ladder across another", 3 }, { "Tower", "lift the other one while he is holding a ladder himself", 6 }, { "Underpass", "walk through under the other one's feet", 5 }, { "Weave", "move one ladder over or under another", 2 },
    { "Cut", "lay it on the saw", 2 }, { "High cut", "the saw is up on the blocks", 1 }, { "Sawn off", "cut the ladder while somebody is standing on it or in it", 4 }, { "Guillotine", "a lever lowers or raises the ladder onto the saw", 6 }, { "Weld", "lay two ends together on the welder", 2 }, { "High weld", "the welder is up on the blocks", 1 }, { "Welded in", "weld while somebody is standing on one of the pieces or in it", 4 }, { "Dock", "a lever brings the ends together", 6 },
    { "Prison guard", "the man locked in the ladder works the lever", 5 }, { "Sinker", "a block lowers the man who is holding the ladder, lower than his arms go", 4 }, { "Shared cage", "the ladder that locks one man in is the other one's bridge", 4 }, { "Lever", "work a lever", 1 }, { "Good grip", "step onto a ladder that nothing holds up but the other one's hands", 4 }, { "Over the wall", "swing the ladder out over the wall and the pit behind it", 5 }, { "Man overboard", "hang out over the pit, standing on a ladder", 5 } };

static const int MAXY = 4;
struct YLad { uint8_t l = 0, ax = 0, len = 0, z = 0, k = 0, red = 0; int8_t held = -1; bool operator==(const YLad& o) const { return !memcmp(this, &o, sizeof *this); } };   // l, ax, red: as in sim.h. z: its height. held: by whom. k: how far above his feet
struct RoomS {
    uint8_t p[2] = {}, f[2] = {}, d[2] = {}, in[2] = {}, who = 0, n = 0, lift[2] = {}; YLad a[MAXY];   // of each man: tile, height of his feet, where he looks (0 right, 1 down, 2 left, 3 up), and whether his head is between the rungs because the ladder came to him and not he to it
    int held(int w) const { for (int k = 0; k < n; k++) if (a[k].held == w) return k; return -1; }
    bool operator==(const RoomS& o) const { if (memcmp(p, o.p, 2) || memcmp(f, o.f, 2) || memcmp(d, o.d, 2) || memcmp(in, o.in, 2) || memcmp(lift, o.lift, 2) || n != o.n) return false; for (int k = 0; k < n; k++) if (!(a[k] == o.a[k])) return false; return true; }
    static uint64_t mix(uint64_t x) { x += 0x9e3779b97f4a7c15ull; x = (x ^ x >> 30) * 0xbf58476d1ce4e5b9ull; x = (x ^ x >> 27) * 0x94d049bb133111ebull; return x ^ x >> 31; }
    // the two men are the same man, equal ladders are the same ladder, and which way anybody looks changes nothing he can do: he can always turn, and a ladder in his hands works the same forward and back
    uint64_t key() const { uint64_t q = mix(7ull << 60 | lift[0] | lift[1] << 4); for (int w = 0; w < 2; w++) { const int k = held(w); q += mix(1ull << 60 | p[w] | f[w] << 8 | (k < 0 ? 0 : (uint64_t)(1 | a[k].l << 1 | a[k].ax << 9 | a[k].len << 10 | a[k].k << 13) << 16)); } for (int k = 0; k < n; k++) if (a[k].held < 0) q += mix(2ull << 60 | a[k].l | a[k].ax << 8 | a[k].len << 9 | a[k].z << 12); return q; }
    RoomS mirrored() const { RoomS o = *this; std::swap(o.p[0], o.p[1]); std::swap(o.f[0], o.f[1]); std::swap(o.d[0], o.d[1]); std::swap(o.in[0], o.in[1]); for (int k = 0; k < n; k++) if (o.a[k].held >= 0) o.a[k].held ^= 1; o.who ^= 1; return o; }
};
struct RoomJob { int i; bool down, weld; uint8_t z; };
struct RoomInfo { int why = 0; uint32_t marks = 0; std::vector<int> bad, sweep; std::vector<RoomJob> job; RoomS mid; };   // mid: before the saws and welders did theirs
struct RoomGoal { uint8_t len = 0, l = 0, ax = 0, z = 0; int pad[2] = { -1, -1 }; };   // a ladder on the outline, or a man on every pad

struct RoomRules {
    enum { X_BARS = 1, X_OUT = 2, X_EDGE = 4 };
    Board b; uint8_t h0[MAXT] = {}, lever[MAXT] = {}, x[MAXT] = {}; int mg = 0, W = 0, H = 0; RoomGoal goal;   // h0: fixed blocks. b.ch: which lift. lever: which lift it moves. x: nobody can stand there, outside, the end of the world. The map is W by H, and mg tiles of outside go round it
    int at(int px, int py) const { return (py + mg) * b.w + px + mg; } int mx(int i) const { return b.x(i) - mg; } int my(int i) const { return b.y(i) - mg; }   // from the map to the board and back
    int step1(const YLad& L) const { return L.ax ? b.w : 1; }
    int tile(const YLad& L, int j) const { return L.l + j * step1(L); }
    int on(const YLad& L, int i) const { int d = i - L.l; if (d < 0) return -1; if (L.ax) { if (d % b.w) return -1; d /= b.w; } else if (b.y(i) != b.y(L.l)) return -1; return d < L.len ? d : -1; }
    int quarter(const YLad& L) const { return (L.ax + (L.red ? 0 : 2)) & 3; }   // which way it points from its blue end
    int grip(const YLad& L, int i) const { const int k = on(L, i); return L.red ? k : L.len - 1 - k; }   // how far that is from its blue end
    bool wall(int i) const { return i < 0 || b.t[i] == T_WALL; }
    int hi(const RoomS& s, int i) const { return b.ch[i] ? s.lift[b.ch[i] - 1] : h0[i]; }
    int top(const RoomS& s, int i) const { return b.t[i] == T_WATER ? -4 : hi(s, i); }   // what a man or a ladder can rest on
    int under(const RoomS& s, const YLad& L) const { int m = -4; for (int j = 0; j < L.len; j++) m = std::max(m, top(s, tile(L, j))); return m; }
    bool rides(const RoomS& s, int k, int w) const { return s.a[k].held != w && s.f[w] == s.a[k].z && on(s.a[k], s.p[w]) >= 0; }
    bool hover(const RoomS& s) const { const int a = s.held(0), c = s.held(1); return a >= 0 && c >= 0 && rides(s, a, 1) && rides(s, c, 0); }   // each stands on the ladder the other one holds: nobody holds up anybody
    int ridden(const RoomS& s, int w) const { for (int k = 0; k < s.n; k++) if (rides(s, k, w)) return k; return -1; }
    int inside(const RoomS& s, int w) const { for (int k = 0; k < s.n; k++) if (s.a[k].held != w && s.a[k].z == s.f[w] + 1 && on(s.a[k], s.p[w]) >= 0) return k; return -1; }
    bool stuck(const RoomS& s, int w) const { return inside(s, w) >= 0; }
    bool over(const RoomS& s, int w, int r) const { for (int k = 0; k < s.n; k++) if (s.a[k].held != w && s.a[k].z == s.f[w] + r && on(s.a[k], s.p[w]) >= 0) return true; return false; }
    bool ducks(const RoomS& s, int w) const { return over(s, w, 2) && !s.in[w]; }
    bool share(const YLad& A, const YLad& B) const { for (int j = 0; j < A.len; j++) if (on(B, tile(A, j)) >= 0) return true; return false; }
    bool done(const RoomS& s) const {
        if (goal.len) { bool ok = false; for (int k = 0; k < s.n; k++) { const YLad& L = s.a[k]; ok |= L.held < 0 && L.len == goal.len && L.l == goal.l && L.z == goal.z && (L.ax == goal.ax || L.len == 1); } if (!ok) return false; }
        for (int q : goal.pad) if (q >= 0 && !((s.p[0] == q && s.f[0] == top(s, q)) || (s.p[1] == q && s.f[1] == top(s, q)))) return false; return goal.len || goal.pad[0] >= 0;
    }
    int tall(int i) const { return i < 0 || x[i] & X_EDGE ? RW_EDGE : RW_WALL; }
    static bool no(RoomInfo* I, int& why, int code, int i = -1) { if (!why) why = code; if (I && i >= 0) I->bad.push_back(i); return false; }
    // a ladder goes somewhere and takes along whoever stands on it, with what he holds
    void shift(const RoomS& s, RoomS& o, int k, int dl, int dz, uint32_t& mk) const {
        o.a[k].l = (uint8_t)(o.a[k].l + dl); o.a[k].z = (uint8_t)(o.a[k].z + dz); for (int e = 0; e < 2; e++) if (rides(s, k, e)) { o.p[e] = (uint8_t)(o.p[e] + dl); o.f[e] = (uint8_t)(o.f[e] + dz); const int c = s.held(e); if (c >= 0) { o.a[c].l = (uint8_t)(o.a[c].l + dl); o.a[c].z = (uint8_t)(o.a[c].z + dz); mk |= 1u << D_TOWER; } }
    }
    // can it be like this, coming from s? walk: that man went there himself. lay: he let go of a ladder
    bool good(const RoomS& s, const RoomS& o, int walk, int lay, RoomInfo* I, int& why, uint32_t& mk) const {
        bool ok = true; for (int k = 0; k < o.n; k++) {
            const YLad &L = o.a[k], &P = s.a[k]; const bool same = L.l == P.l && L.ax == P.ax;
            for (int j = 0; j < L.len; j++) { const int i = tile(L, j); if (wall(i)) ok = no(I, why, tall(i), i); else if (hi(o, i) > L.z) ok = no(I, why, RW_BLOCK, i); if (!ok && !I) return false; }
            for (int e = 0; e < 2; e++) if (L.held != e && on(L, o.p[e]) >= 0) {
                const int r = L.z - o.f[e]; if (r < 0 || r > 2) continue; if (r == 2) { const int c = o.held(e); if (c >= 0 && o.a[c].k == 3) { ok = no(I, why, RW_DUCK, o.p[e]); } continue; } const int was = on(P, s.p[e]) >= 0 ? P.z - s.f[e] : 99; const bool still = same && s.p[e] == o.p[e];
                if (r == 0 ? (was == 0 || e == walk || (still && was > 0 && was < 9)) : ((lay == k && P.held == e) || (still && was == 1))) continue; ok = no(I, why, still ? RW_TRAPSHIM : RW_MATE, o.p[e]); }
            for (int m = 0; m < k; m++) if (share(L, o.a[m])) { const YLad &M = o.a[m], &Q = s.a[m]; if (L.z == M.z || (same && M.l == Q.l && M.ax == Q.ax && (L.z > M.z) != (P.z > Q.z))) { ok = no(I, why, RW_CROSS); if (I) for (int j = 0; j < L.len; j++) if (on(M, tile(L, j)) >= 0) I->bad.push_back(tile(L, j)); } }
            if (!ok && !I) return false;
        }
        if ((x[o.p[0]] | x[o.p[1]]) & X_OUT) mk |= 1u << D_OUT; if (hover(o)) ok = no(I, why, RW_LOADED, o.p[0]);
        if (o.p[0] == o.p[1]) { const int lo = o.f[0] < o.f[1] ? 0 : 1, c = o.held(lo), d = o.f[1 - lo] - o.f[lo]; if (d < 2 || (c >= 0 && o.a[c].k == 2 && d == 2)) ok = no(I, why, RW_MATE, o.p[0]); else mk |= 1u << D_UNDERMAN; }
        return ok;
    }
    void weave(const RoomS& o, int c, uint32_t& mk) const { for (int k = 0; k < o.n; k++) if (k != c && share(o.a[c], o.a[k])) mk |= 1u << D_THREAD; }
    // the machines, for whatever lies there now
    void machines(RoomS& o, bool lever1, RoomInfo* I, uint32_t& mk) const {
        if (I) I->mid = o; if (!b.nm) return; for (int k = 0; k < o.n; k++) { if (o.a[k].held >= 0) continue; const int st = step1(o.a[k]); const uint8_t saw = o.a[k].ax ? SAW_Y : SAW_X, weld = o.a[k].ax ? WELD_Y : WELD_X; auto men = [&](const YLad& L) { for (int e = 0; e < 2; e++) if (on(L, o.p[e]) >= 0 && (o.f[e] == L.z || o.f[e] + 1 == L.z)) return true; return false; };
            for (int j = o.a[k].len - 2; j >= 0; j--) { const int i = tile(o.a[k], j); if (!(b.mk[i] & saw) || o.n >= MAXY || top(o, i) != o.a[k].z || top(o, i + st) != o.a[k].z) continue; mk |= 1u << D_CUT; if (o.a[k].z) mk |= 1u << D_CUTHIGH; if (men(o.a[k])) mk |= 1u << D_CUTON; if (lever1) mk |= 1u << D_CUTLEVER; YLad N = o.a[k]; N.l = (uint8_t)(i + st); N.len = (uint8_t)(o.a[k].len - 1 - j); o.a[k].len = (uint8_t)(j + 1); o.a[o.n++] = N; if (I) I->job.push_back({ i, o.a[k].ax != 0, false, N.z }); }
            const int i = tile(o.a[k], o.a[k].len - 1); if (!(b.mk[i] & weld) || top(o, i) != o.a[k].z || top(o, i + st) != o.a[k].z) continue; for (int m = 0; m < o.n; m++) if (m != k && o.a[m].held < 0 && o.a[m].z == o.a[k].z && o.a[m].ax == o.a[k].ax && o.a[m].l == i + st && o.a[m].len + o.a[k].len <= MAXLEN) {
                mk |= 1u << D_WELD; if (o.a[k].z) mk |= 1u << D_WELDHIGH; if (men(o.a[k]) || men(o.a[m])) mk |= 1u << D_WELDON; if (lever1) mk |= 1u << D_WELDLEVER; if (I) I->job.push_back({ i, o.a[k].ax != 0, true, o.a[k].z }); o.a[k].len = (uint8_t)(o.a[k].len + o.a[m].len); o.a[m] = o.a[--o.n]; o.a[o.n] = YLad(); k = -1; break; }
        }
    }
    // the ladder he would pick up where he stands, or -1. his: the other one is holding one there. onit: he stands on one that is all the floor he has
    int reach(const RoomS& s, int w, bool& his, bool& onit) const { int k = -1, bestr = 9; static const int RANK[4] = { 1, 0, 2, 3 }; for (int q = 0; q < s.n; q++) if (on(s.a[q], s.p[w]) >= 0) { const int r = s.a[q].z - s.f[w]; if (s.a[q].held == 1 - w) { his = true; continue; } if (r < 0 || r > 3) continue; if (r == 0 && (top(s, s.p[w]) != s.f[w] || x[s.p[w]] & X_BARS)) { onit = true; continue; } if (RANK[r] < bestr) { bestr = RANK[r]; k = q; } } return k; }
    int leverAt(const RoomS& s, int w) const { const int j = nextTile(b, s.p[w], DX[s.d[w]], DY[s.d[w]]); return j >= 0 && s.held(w) < 0 ? lever[j] : 0; }

    bool step(const RoomS& s, int w, int m, RoomS& o, RoomInfo* I = 0, uint32_t* marks = 0) const {
        if (I) *I = RoomInfo(); int why = 0; uint32_t mk = 0; o = s; const bool ok = go(s, w, m, o, I, why, mk); if (I) { I->why = why; I->marks = mk; } if (marks) *marks = mk; if (!ok) o = s; else if (I) { I->why = 0; I->bad.clear(); } return ok;
    }
    bool go(const RoomS& s, int w, int m, RoomS& o, RoomInfo* I, int& why, uint32_t& mk) const {
        const int e = 1 - w, c = s.held(w); auto fail = [&](int code, int i = -1) { return no(I, why, code, i); };
        if (m == RM_LEFT || m == RM_RIGHT) {
            const bool cw = m == RM_RIGHT; o.d[w] = (uint8_t)((s.d[w] + (cw ? 1 : 3)) & 3); if (c < 0) return true; const YLad& L = s.a[c]; const bool rider = rides(s, c, e); if (rider && s.held(e) >= 0) return fail(RW_LOADED, s.p[e]);
            const int k = on(L, s.p[w]), ex = L.ax ? 0 : 1, ey = L.ax, fx = cw ? -ey : ey, fy = cw ? ex : -ex; bool ok = true, out = false;
            for (int half = 0; half < 2; half++) { const int n = half ? k : L.len - 1 - k, q = half ? -1 : 1; for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) {
                if (!i && !j) continue; const float u = i > 0 ? i - .5f : 0, v = j > 0 ? j - .5f : 0; if (u * u + v * v >= (n + .46f) * (n + .46f)) continue; const int t = nextTile(b, s.p[w], q * (i * ex + j * fx), q * (i * ey + j * fy)); if (I) I->sweep.push_back(t);
                if (wall(t)) { ok = fail(tall(t), t); if (!I) return false; continue; } out |= (x[t] & X_OUT) != 0; if (hi(s, t) > L.z) ok = fail(RW_BLOCK, t); else if (t == s.p[e] && !rider && L.z - s.f[e] >= 0 && L.z - s.f[e] < 2) ok = fail(RW_MATE, t); else for (int q2 = 0; q2 < s.n; q2++) if (q2 != c && s.a[q2].z == L.z && on(s.a[q2], t) >= 0) ok = fail(RW_CROSS, t); if (!ok && !I) return false; } }
            if (!ok) return false; if (out) mk |= 1u << D_OVER; const bool flip = cw == (L.ax == 1); YLad& N = o.a[c]; N.ax = !L.ax; N.l = (uint8_t)(s.p[w] - (flip ? L.len - 1 - k : k) * (N.ax ? b.w : 1)); if (flip) N.red = !L.red;
            if (rider) { mk |= 1u << D_SWING; const int x = b.x(s.p[e]) - b.x(s.p[w]), y = b.y(s.p[e]) - b.y(s.p[w]); o.p[e] = (uint8_t)(s.p[w] + (cw ? -y : y) + (cw ? x : -x) * b.w); o.d[e] = (uint8_t)((s.d[e] + (cw ? 1 : 3)) & 3); } o.in[e] = 0; RoomS t = s; if (rider) { t.p[e] = o.p[e]; t.a[c] = o.a[c]; } weave(o, c, mk); return good(t, o, -1, -1, I, why, mk);
        }
        if (m == RM_FWD || m == RM_BACK) {
            const int d = m == RM_FWD ? s.d[w] : (s.d[w] + 2) & 3, j = nextTile(b, s.p[w], DX[d], DY[d]), f = s.f[w]; if (stuck(s, w)) return fail(RW_STUCK, s.p[w]); if (wall(j)) return fail(tall(j), j); const bool rider = c >= 0 && rides(s, c, e);
            // the highest thing within a step that has room above it
            int best = -9, reason = x[j] & X_BARS ? RW_BARS : x[j] & X_OUT ? RW_PIT : b.t[j] == T_WATER ? RW_WATER : top(s, j) > f ? RW_HIGH : RW_DROP; auto room = [&](int z) { for (int k = 0; k < s.n; k++) if (k != c && s.a[k].z == z + 1 && on(s.a[k], j) >= 0) return false; return true; }; auto near1 = [&](int z) { return z >= f - 1 && z <= f + 1; };
            const int t = x[j] & X_BARS ? -4 : top(s, j); if (near1(t)) { if (room(t)) best = t; else reason = RW_HIGH; } for (int k = 0; k < s.n; k++) if (k != c && on(s.a[k], j) >= 0 && near1(s.a[k].z) && s.a[k].z > best && room(s.a[k].z)) best = s.a[k].z;   // also one that only the other man's hands hold up
            if (best < 0) return fail(reason, j); const int dl = DX[d] + DY[d] * b.w, dz = best - f; o.p[w] = (uint8_t)j; o.f[w] = (uint8_t)best; if (c >= 0) { shift(s, o, c, dl, dz, mk); if (rider) mk |= 1u << D_FERRY; o.in[e] = 0; } o.in[w] = 0;
            if (!good(s, o, w, -1, I, why, mk)) return false; if (c >= 0) weave(o, c, mk);
            for (int k = 0; k < s.n; k++) if (k != c && on(s.a[k], j) >= 0) { const int r = s.a[k].z - best; if (r == 2) mk |= 1u << D_DUCK; if (r == 0 && t != best) { mk |= 1u << D_BRIDGE; if (s.a[k].held >= 0 && !rides(s, k, w) && under(s, s.a[k]) != best) mk |= 1u << D_HANDS; if (c >= 0) mk |= 1u << D_ACROSS; if (inside(s, e) == k) mk |= 1u << D_CAGEBRIDGE; int lo = 9, up = -1; for (int q = 0; q < s.a[k].len; q++) if (top(s, tile(s.a[k], q)) == best) { lo = std::min(lo, q); up = q; } const int q = on(s.a[k], j); if (q < lo || q > up) mk |= 1u << D_PLANK; } } return true;
        }
        if (m == RM_LADDER && c < 0) {
            bool his = false, onit = false; const int k = reach(s, w, his, onit);
            if (k < 0) return fail(onit ? RW_ONIT : his ? RW_HIS : RW_FAR, onit ? s.p[w] : -1); const YLad& L = s.a[k]; const int r = L.z - s.f[w]; const bool rider = rides(s, k, e); if (r > 1) mk |= 1u << D_HIGHPICK; if (inside(s, e) == k) mk |= 1u << D_RESCUE;
            RoomS t = s; o.a[k].held = (int8_t)w; o.a[k].k = (uint8_t)std::max(1, r); if (!r) { if (rider) mk |= 1u << D_ELEVATOR; t.a[k].held = (int8_t)w; shift(t, o, k, 0, 1, mk); } o.in[w] = 0; if (!rider) o.in[e] = s.in[e] || (inside(s, e) == k && !r);
            if ((s.d[w] & 1) != L.ax) { const int g = on(L, s.p[w]); o.d[w] = (uint8_t)((L.ax ? 1 : 0) + (L.len - 1 - g >= g ? 0 : 2)); } return good(s, o, -1, -1, I, why, mk);   // he turns to look along it, toward the longer end
        }
        if (c < 0) {   // the lever in front of him
            const int g = leverAt(s, w); if (!g) return fail(RW_EMPTY); const int dz = m == RM_UP ? 1 : -1, was = s.lift[g - 1]; if (was + dz < 0 || was + dz > 3) return fail(RW_LIMIT); o.lift[g - 1] = (uint8_t)(was + dz); mk |= 1u << D_LEVER; if (stuck(s, w)) mk |= 1u << D_CAGELEVER;
            bool man[2] = {}, lad[MAXY] = {}; for (int pass = 0; pass < 4; pass++) {   // whatever stands on it goes along, and whatever that is carrying
                for (int k = 0; k < s.n; k++) if (!lad[k]) { const YLad& L = s.a[k]; if (L.held >= 0) { lad[k] = man[L.held]; continue; } if (dz > 0) { for (int j = 0; j < L.len; j++) { const int i = tile(L, j); lad[k] |= b.ch[i] == g && was == L.z; } } else lad[k] = under(o, L) < L.z; }
                for (int q = 0; q < 2; q++) if (!man[q]) { const int k = ridden(s, q); const bool block = b.ch[s.p[q]] == g && s.f[q] == was; man[q] = k >= 0 ? lad[k] || (dz > 0 && block) : block; } }
            for (int k = 0; k < s.n; k++) if (lad[k]) { o.a[k].z = (uint8_t)(o.a[k].z + dz); if (s.a[k].held < 0) { if (dz > 0) mk |= 1u << D_JACK; } else mk |= 1u << (dz > 0 ? D_BOOST : D_SINKHELD); } for (int q = 0; q < 2; q++) { if (man[q]) o.f[q] = (uint8_t)(o.f[q] + dz); else if (dz < 0 && b.ch[s.p[q]] == g && s.f[q] == was) mk |= 1u << D_HANG; if (stuck(s, q) && !stuck(o, q)) mk |= 1u << D_LIFTFREE; if (!man[q] && ridden(s, q) < 0 && dz > 0 && b.ch[s.p[q]] == g && s.f[q] <= was) return fail(RW_LIMIT, s.p[q]); }
            if (!good(s, o, -1, -1, I, why, mk)) return false; machines(o, true, I, mk); return true;
        }
        const YLad& L = s.a[c]; const bool rider = rides(s, c, e);
        if (m == RM_UP) { if (L.k >= 3) return fail(RW_TOP); if (rider) mk |= 1u << D_ELEVATOR; if (inside(s, e) == c) o.in[e] = 1; o.a[c].k++; shift(s, o, c, 0, 1, mk); return good(s, o, -1, -1, I, why, mk); }
        if (m == RM_DOWN) { if (L.k <= 1) return fail(RW_HIP); bool rests = false; for (int j = 0; j < L.len; j++) if (top(s, tile(L, j)) == L.z) { rests = true; if (I) I->bad.push_back(tile(L, j)); } if (rests) return fail(RW_RESTS); o.a[c].k--; shift(s, o, c, 0, -1, mk); return good(s, o, -1, -1, I, why, mk); }
        const int u = under(s, L); if (u < 0) return fail(RW_SINK); shift(s, o, c, 0, u - L.z, mk); o.a[c].held = -1; o.a[c].k = 0; o.in[w] = u - s.f[w] == 2; if (u - s.f[w] == 1) mk |= 1u << D_CAGE; if (!good(s, o, -1, c, I, why, mk)) return false; machines(o, false, I, mk); return true;
    }
    // what must hold in every position; 0 if it does
    const char* nonsense(const RoomS& s) const {
        for (int k = 0; k < s.n; k++) { const YLad& L = s.a[k]; if (!L.len || L.len > MAXLEN) return "a ladder without a length"; for (int j = 0; j < L.len; j++) { const int i = tile(L, j); if (i >= b.w * b.h || wall(i)) return "a ladder is in a wall"; if (hi(s, i) > L.z) return "a ladder is in a block"; } if (L.held < 0 && under(s, L) != L.z) return "a ladder hangs in the air"; for (int m = 0; m < k; m++) if (s.a[m].z == L.z && share(L, s.a[m])) return "two ladders in one place"; }
        for (int w = 0; w < 2; w++) { const int i = s.p[w], c = s.held(w), r = ridden(s, w); if (wall(i)) return "a man is in a wall"; if (c >= 0) { const YLad& L = s.a[c]; if (on(L, i) < 0 || L.k < 1 || L.k > 3 || L.z != s.f[w] + L.k || (s.d[w] & 1) != L.ax) return "he holds it wrong"; } if (s.f[w] < top(s, i)) return "a man is in a block"; if (r < 0 && (s.f[w] != top(s, i) || x[i] & X_BARS)) return "a man stands on nothing"; }
        if (s.p[0] == s.p[1] && abs(s.f[0] - s.f[1]) < 2) return "two men in one place"; if (hover(s)) return "two men hold each other up"; return 0;
    }
    // the map: # a pillar or something else that goes all the way up, x y z a low wall with bars on it, 0.5, 1.0 and 1.5 high, . ground, ~ water, a space the pit, 1 2 3 blocks of that height, a b lifts, A B their levers, 1.0 high, C D the same levers on something that goes all the way up
    // the things: "h4 x y" a ladder of 4 lying to the right, "v4 x y" downward, "m x y" a man, "a2" lift a begins at 2, "s x y" a saw between that tile and the one to the right, "S x y" and the one below, "w" "W" welders the same way
    // the goal: "g4 x y" "G4 x y" a ladder lying there, right or down, "p x y" a pad
    bool read(const char* m, const char* things, RoomS& s) {
        b = Board(); memset(h0, 0, sizeof h0); memset(lever, 0, sizeof lever); goal = RoomGoal(); s = RoomS(); W = (int)strcspn(m, "|"); H = 1; for (const char* q = m; *q; q++) H += *q == '|'; for (mg = 4; mg > 1 && (W + 2 * mg) * (H + 2 * mg) > MAXT;) mg--; b.w = W + 2 * mg; b.h = H + 2 * mg; if (b.w * b.h > MAXT) return false;
        for (int i = 0; i < b.w * b.h; i++) { const bool e = !b.x(i) || !b.y(i) || b.x(i) == b.w - 1 || b.y(i) == b.h - 1; x[i] = (uint8_t)(X_OUT | (e ? X_EDGE : 0)); b.t[i] = e ? T_WALL : T_WATER; }
        int cx = 0, cy = 0; for (; *m; m++) { if (*m == '|') { if (cx != W) return false; cx = 0; cy++; continue; } if (cx >= W) return false; const int i = at(cx++, cy); const char c = *m; if (c == ' ') continue; x[i] = 0; b.t[i] = c == '#' ? T_WALL : c == '~' ? T_WATER : T_FLOOR; if (c >= '1' && c <= '3') h0[i] = (uint8_t)(c - '0'); if (c >= 'x' && c <= 'z') { h0[i] = (uint8_t)(c - 'x' + 1); x[i] = X_BARS; } if (c == 'a' || c == 'b') b.ch[i] = (uint8_t)(c - 'a' + 1); if (c == 'A' || c == 'B') { lever[i] = (uint8_t)(c - 'A' + 1); h0[i] = 2; x[i] = X_BARS; } if (c == 'C' || c == 'D') { lever[i] = (uint8_t)(c - 'C' + 1); b.t[i] = T_WALL; } }
        if (cx != W) return false; int men = 0, pads = 0; int gz = 0; for (const char* q = things; *q;) {
            while (*q == ' ' || *q == ',') q++; if (!*q) break; const char c = *q++; int n = 0, a1 = 0, b1 = 0, used = 0; if (c == 'a' || c == 'b') { if (sscanf(q, "%d%n", &n, &used) != 1) return false; q += used; s.lift[c - 'a'] = (uint8_t)n; continue; } const bool num = strchr("hvgG", c) != 0; if (num) { if (sscanf(q, "%d%n", &n, &used) != 1) return false; q += used; } if (sscanf(q, "%d %d%n", &a1, &b1, &used) != 2) return false; q += used; if (a1 <= -mg || b1 <= -mg || a1 >= W + mg - 1 || b1 >= H + mg - 1) return false; const int i = at(a1, b1);
            if (c == 'h' || c == 'v') { if (s.n >= MAXY) return false; YLad& L = s.a[s.n++]; L.l = (uint8_t)i; L.ax = c == 'v'; L.len = (uint8_t)n; } else if (c == 'm') { if (men > 1) return false; s.p[men++] = (uint8_t)i; } else if (c == 'p') { if (pads > 1) return false; goal.pad[pads++] = i; } else if (c == 'g' || c == 'G') { goal.len = (uint8_t)n; goal.l = (uint8_t)i; goal.ax = c == 'G'; } else if (strchr("sSwW", c)) { b.mk[i] |= c == 's' ? SAW_X : c == 'S' ? SAW_Y : c == 'w' ? WELD_X : WELD_Y; b.nm++; } else return false; }
        for (int i = 0; i < b.w * b.h; i++) if ((b.mk[i] & SAW_X && b.mk[i] & WELD_X) || (b.mk[i] & SAW_Y && b.mk[i] & WELD_Y)) return false;   // a saw and a welder on one line would never stop
        (void)gz; return men == 2 && settle(s);
    }
    // everything takes the height of what is under it
    bool settle(RoomS& s) { for (int k = 0; k < s.n; k++) { const int u = under(s, s.a[k]); if (u < 0) return false; s.a[k].z = (uint8_t)u; } for (int w = 0; w < 2; w++) { int f = top(s, s.p[w]); for (int k = 0; k < s.n; k++) if (on(s.a[k], s.p[w]) >= 0 && s.a[k].z - f < 2) f = std::max(f, (int)s.a[k].z); if (f < 0) return false; s.f[w] = (uint8_t)f; } if (goal.len) { YLad L; L.l = goal.l; L.ax = goal.ax; L.len = goal.len; const int u = under(s, L); if (u < 0) return false; goal.z = (uint8_t)u; } return !nonsense(s); }
    void start(RoomS& s) {   // the first test room
        read("#############|#123..3.....#|#...........#|#.......2..2#|#...........#|#...........#|#.1..1...13.#|#...........#|#############", "h4 2 4, m 3 5, m 8 5", s); s.d[0] = 3; s.d[1] = 2;
    }
};
// a key that means a way on the screen (0 right, 1 down, 2 left, 3 up): which move that is, and which way he looks for it (-1: as he does already).
// With a ladder in his hands along it is walking, forward or back, and across it swings the end in front of him over there
struct RoomAim { int m, face; };
static RoomAim roomAim(const RoomS& s, int w, int d) { if (s.held(w) < 0) return { RM_FWD, d }; static const int M[4] = { RM_FWD, RM_RIGHT, RM_BACK, RM_LEFT }; return { M[(d - s.d[w]) & 3], -1 }; }
static int roomMove(char c) { const char* q = strchr("wsad^v ", c); return q && c ? (int)(q - "wsad^v ") : -1; }

// ---- going through everything a room allows. A man with empty hands just goes in one of four directions here
struct RoomAct { uint8_t w, m, d; };   // d: which way he looks for it, 4 if it doesn't matter
struct RoomSeek {
    struct Node { RoomS s; int from; RoomAct a; uint32_t mk; }; std::vector<Node> q; std::vector<uint64_t> tab; bool full = false, apart = false;   // apart: it matters which of the men is which
    uint64_t keyOf(const RoomS& s) const { return apart ? s.key() + RoomS::mix(3ull << 60 | s.p[0] | s.f[0] << 8 | (s.held(0) >= 0) << 12) : s.key(); }
    bool fresh(uint64_t k) { if (!k) k = 1; const size_t M = tab.size() - 1; for (size_t i = (size_t)(k * 0x9e3779b97f4a7c15ull >> 20) & M;; i = (i + 1) & M) { if (tab[i] == k) return false; if (!tab[i]) { tab[i] = k; return true; } } }
    template <class F> static void next(const RoomRules& R, const RoomS& s, F f) {
        RoomS o, t; uint32_t mk; for (int w = 0; w < 2; w++) {
            if (s.held(w) >= 0) { for (int m = 0; m < RM_N; m++) if (R.step(s, w, m, o, 0, &mk)) f(o, RoomAct{ (uint8_t)w, (uint8_t)m, 4 }, mk); continue; } t = s;
            for (int d = 0; d < 4; d++) { t.d[w] = (uint8_t)d; if (R.step(t, w, RM_FWD, o, 0, &mk)) f(o, RoomAct{ (uint8_t)w, RM_FWD, (uint8_t)d }, mk); if (R.leverAt(t, w)) for (int m = RM_UP; m <= RM_DOWN; m++) if (R.step(t, w, m, o, 0, &mk)) f(o, RoomAct{ (uint8_t)w, (uint8_t)m, (uint8_t)d }, mk); } if (R.step(s, w, RM_LADDER, o, 0, &mk)) f(o, RoomAct{ (uint8_t)w, RM_LADDER, 4 }, mk); }
    }
    // ban: tricks nobody may use. veto: any other step that isn't allowed. Returns the first position where the goal is reached, or -1; with all it goes on to the end
    template <class V> int run(const RoomRules& R, const RoomS& s0, uint32_t ban, size_t cap, bool all, V veto) {
        size_t want = 1024; while (want < cap * 2) want *= 2; if (tab.size() != want) tab.assign(want, 0); else std::fill(tab.begin(), tab.end(), 0); q.clear(); full = false; q.push_back({ s0, -1, { 0, 0, 4 }, 0 }); fresh(keyOf(s0)); int hit = R.done(s0) ? 0 : -1; if (hit >= 0 && !all) return 0;
        for (size_t i = 0; i < q.size(); i++) { if (q.size() + 40 > cap) { full = true; return hit; } const RoomS a = q[i].s; bool stop = false; next(R, a, [&](const RoomS& o, RoomAct c, uint32_t mk) { if (stop || (mk & ban) || veto(a, o, c, mk) || !fresh(keyOf(o))) return; q.push_back({ o, (int)i, c, mk }); if (hit < 0 && R.done(o)) { hit = (int)q.size() - 1; if (!all) stop = true; } }); if (stop) return hit; }
        return hit;
    }
    int run(const RoomRules& R, const RoomS& s0, uint32_t ban, size_t cap, bool all = false) { return run(R, s0, ban, cap, all, [](const RoomS&, const RoomS&, RoomAct, uint32_t) { return false; }); }
    std::vector<int> path(int i) const { std::vector<int> r; for (; i > 0; i = q[i].from) r.push_back(i); std::reverse(r.begin(), r.end()); return r; }
};
// a thing that was done for good: a ladder laid somewhere, or a lift moved from one height to another
struct RoomDeed { bool lay; YLad L; uint8_t ch, from, to; bool is(const RoomS& a, const RoomS& o, RoomAct c) const { if (lay) { if (c.m != RM_LADDER || a.held(c.w) < 0) return false; const int k = a.held(c.w); const YLad& A = a.a[k]; return A.l == L.l && A.ax == L.ax && A.len == L.len; } return a.held(c.w) < 0 && (c.m == RM_UP || c.m == RM_DOWN) && a.lift[ch] == from && o.lift[ch] == to; } };
struct RoomProof { bool solved = false, big = false; std::vector<RoomAct> path; uint32_t used = 0, needs = 0; int deeds = 0, forced = 0; size_t places = 0; std::string text; };
// takes a room apart: the shortest way, the tricks nobody gets by without, and whether every single thing laid down or moved on that way has to be
static RoomProof roomProof(const RoomRules& R, const RoomS& s0, size_t cap, RoomSeek& S, bool deep = true) {
    RoomProof P; const int e = S.run(R, s0, 0, cap); if (e < 0) { P.big = S.full; return P; } P.solved = true; std::vector<RoomDeed> deed; for (int i : S.path(e)) { const auto& n = S.q[i]; const RoomS& a = S.q[n.from].s; P.path.push_back(n.a); P.used |= n.mk; const int k = a.held(n.a.w); RoomDeed D = {}; if (n.a.m == RM_LADDER && k >= 0) { D.lay = true; D.L = a.a[k]; deed.push_back(D); } else if (k < 0 && (n.a.m == RM_UP || n.a.m == RM_DOWN)) { for (int c = 0; c < 2; c++) if (a.lift[c] != n.s.lift[c]) { D.ch = (uint8_t)c; D.from = a.lift[c]; D.to = n.s.lift[c]; } deed.push_back(D); } }
    P.places = S.q.size(); if (!deep) return P; for (int t = 0; t < D_N; t++) if (P.used >> t & 1) { if (S.run(R, s0, 1u << t, cap) < 0) { if (S.full) P.big = true; else P.needs |= 1u << t; } }
    P.deeds = (int)deed.size(); for (const RoomDeed& D : deed) if (S.run(R, s0, 0, cap, false, [&](const RoomS& a, const RoomS& o, RoomAct c, uint32_t) { return D.is(a, o, c); }) < 0) { if (S.full) P.big = true; else P.forced++; } return P;
}
// the same in keys: w s a d ^ v, a space, / for the other man
static std::string roomKeys(const RoomRules& R, RoomS s, const std::vector<RoomAct>& path) {
    std::string r; RoomS t0 = s, o0; for (RoomAct c : path) { if (s.who != c.w) { r += '/'; s.who = c.w; } RoomS o; int m = c.m; if (c.d < 4) t0.d[c.w] = c.d; else if (m < 2 && t0.d[c.w] != s.d[c.w]) m ^= 1; R.step(t0, c.w, c.m, o0); t0 = o0; if (c.d < 4) {   /* t0 is the way it was found, where nobody ever walked backward and so may look the other way */ int t = (c.d - s.d[c.w]) & 3; if (m == RM_FWD && t == 2) m = RM_BACK; else { if (t == 1 || t == 2) { r += 'd'; R.step(s, c.w, RM_RIGHT, o); s = o; if (t == 2) { r += 'd'; R.step(s, c.w, RM_RIGHT, o); s = o; } } if (t == 3) { r += 'a'; R.step(s, c.w, RM_LEFT, o); s = o; } } } r += "wsad^v "[m]; if (!R.step(s, c.w, m, o)) return "?" + r; s = o; } return r;
}

// the same way for keys that mean a way on the screen: 0 to 3 instead of w s a d. Turning with empty hands is only left where he has to look at a lever
static std::string roomPresses(const RoomRules& R, const RoomS& s0, const char* keys) {
    std::string r; RoomS t = s0, u = s0, o; for (; *keys; keys++) {
        if (*keys == '/') { t.who ^= 1; u.who ^= 1; r += '/'; continue; } const int w = t.who, m = roomMove(*keys); const bool has = t.held(w) >= 0; int d = -1; if (m == RM_FWD) d = t.d[w]; else if (m == RM_BACK) d = (t.d[w] + 2) & 3; else if (has && m < RM_UP) d = (u.d[w] + (m == RM_RIGHT ? 1 : 3)) & 3; const bool lever = !has && (m == RM_UP || m == RM_DOWN); const int look = t.d[w]; if (!R.step(t, w, m, o)) return "?" + r; t = o; if (!has && (m == RM_LEFT || m == RM_RIGHT)) continue;
        if (lever && u.d[w] != look) { r += (char)('0' + look); u.d[w] = (uint8_t)look; } if (d < 0) { r += *keys; if (!R.step(u, w, m, o)) return "?" + r; } else { r += (char)('0' + d); const RoomAim a = roomAim(u, w, d); if (a.face >= 0) u.d[w] = (uint8_t)a.face; if (!R.step(u, w, a.m, o)) return "?" + r; } u = o; }
    return r;
}

// ---- the proof that it does what was asked for: 0 if all is well
static int roomTest(const std::function<void(const std::string&, bool)>& want) {
    RoomRules R; RoomS s; int bad = 0; auto ok = [&](const char* t, bool c) { want(std::string("test room: ") + t, c); bad += !c; }; YLad& L = s.a[0];
    auto go = [&](const char* k) { for (; *k; k++) { if (*k == '/') { s.who ^= 1; continue; } RoomS o; if (!R.step(s, s.who, roomMove(*k), o)) return false; s = o; if (R.nonsense(s)) return false; } return true; };
    auto refused = [&](const char* k, int why) { RoomS o; RoomInfo I; return !R.step(s, s.who, roomMove(*k), o, &I) && I.why == why && o == s; }; auto at = [&](int x, int y) { return R.at(x, y); }; auto hold = [&](int x, int y, int ax, int k) { L.l = (uint8_t)at(x, y); L.ax = (uint8_t)ax; L.held = 0; L.k = (uint8_t)k; L.z = (uint8_t)(s.f[0] + k); };
    auto rd = [&](const char* m, const char* t) { if (!R.read(m, t, s)) ok("a test map can be read", false); };
    R.start(s); ok("the ladder starts on the ground", s.held(0) < 0 && s.held(1) < 0 && L.z == 0);
    { RoomS a = s; ok("turning doesn't move him", go("d") && s.p[0] == a.p[0] && s.d[0] == 0 && go("aa") && s.p[0] == a.p[0] && s.d[0] == 2); ok("w and s follow the way he looks", go("w") && s.p[0] == at(2, 5) && go("ss") && s.p[0] == at(4, 5)); }
    R.start(s); ok("it is picked up at hip height", go("w ") && L.held == 0 && L.k == 1 && L.z == 1 && s.d[0] == 0); ok("two levels up and no further", go("^") && L.z == 2 && go("^") && L.z == 3 && refused("^", RW_TOP)); ok("and two down and no further", go("vv") && L.z == 1 && refused("v", RW_HIP));
    // the 0.5 blocks: the one at 5,6 is swept by the turn at 3,6
    ok("at hip height it turns over a 0.5 block", go("assd") && s.p[0] == at(3, 6) && R.on(L, at(2, 6)) == 0 && R.on(L, at(5, 6)) == 3); ok("laid down on 0.5 it stays there", go(" ") && L.held < 0 && L.z == 1); ok("and he is stuck in it, forward and back", R.stuck(s, 0) && refused("w", RW_STUCK) && refused("s", RW_STUCK) && go("a") && refused("w", RW_STUCK) && refused("s", RW_STUCK) && go("d")); const RoomS trap = s; ok("until he picks it up again", go(" w") && s.p[0] == at(4, 6)); s = trap;
    ok("the other one steps onto the block, 0.5 up", go("/wwwaw") && s.p[1] == at(5, 6) && s.f[1] == 1); const RoomS both = s; ok("the one who carries lifts them both", go("/ ") && L.held == 0 && go("^") && L.z == 2 && s.f[1] == 2 && go("^") && L.z == 3 && s.f[1] == 3); ok("and lets them down again", go("vv ") && L.z == 1 && s.f[1] == 1); s = both; ok("or the one on the block lifts it off him", go(" ") && L.held == 1 && L.z == 2 && !R.stuck(s, 0) && go("/w"));
    // stepped on while the other one is holding it, and from there up onto the 1.5 block
    R.start(s); s.p[1] = (uint8_t)at(9, 5); s.d[1] = 1; ok("he steps up while the other one is holding it", go("w assdwwww/w") && s.p[1] == at(9, 6) && L.held == 0 && s.f[1] == 1); ok("  from 0.5 he can't climb 1.5", go("a") && refused("w", RW_HIGH)); ok("  lifted twice he can", go("/^^/w") && s.p[1] == at(10, 6) && s.f[1] == 3);
    // nothing but his hands holds it up: from the ground at hip height, from a block at any height within a step, and off again
    rd("########|#......#|#......#|#...3..#|########", "h3 1 2, m 1 2, m 4 1"); s.d[0] = 0; s.d[1] = 1; ok("he steps from the ground onto a ladder the other one just holds", go(" w/") && s.p[0] == at(2, 2) && go("w") && s.p[1] == at(4, 2) && s.f[1] == 1 && L.held == 0); ok("  is lifted and steps off onto a 1.5 block", go("/^^/w") && s.p[1] == at(4, 3) && s.f[1] == 3 && !R.nonsense(s)); ok("  and steps back onto it, up there", go("s") && s.p[1] == at(4, 2) && s.f[1] == 3 && L.held == 0 && !R.nonsense(s)); ok("  and is carried off", go("/s") && s.p[0] == at(1, 2) && s.p[1] == at(3, 2));
    // 1.0 and 1.5: turned over the blocks from the side, only when it is high enough
    R.start(s); s.p[0] = (uint8_t)at(9, 3); s.d[0] = 3; hold(9, 1, 1, 1); s.p[1] = (uint8_t)at(1, 7); ok("at hip height it doesn't turn over a 1.0 block", refused("d", RW_BLOCK)); ok("  at shoulder height it does, and lies there", go("^d") && refused("v", RW_RESTS) && go(" ") && L.held < 0 && L.z == 2);
    { const RoomS a = s; ok("  he walks away from under it", go("dw") && s.p[0] == at(9, 4)); s = a; ok("  along it he has to duck", go("w") && R.ducks(s, 0)); s = a; ok("  and he takes it back at shoulder height", go(" ") && L.held == 0 && L.k == 2); }
    R.start(s); s.p[0] = (uint8_t)at(4, 1); s.d[0] = 1; hold(4, 1, 1, 2); s.p[1] = (uint8_t)at(1, 7); ok("at shoulder height it doesn't turn over a 1.5 block", refused("a", RW_BLOCK)); ok("  above the head it does, and lies there", go("^a") && refused("v", RW_RESTS) && go(" ") && L.held < 0 && L.z == 3); ok("  he walks away from under it", go("dw") && s.p[0] == at(4, 2)); ok("  and he takes it back above his head", go("s ") && L.held == 0 && L.k == 3);
    R.start(s); s.p[0] = (uint8_t)at(1, 2); s.d[0] = 3; ok("up the stairs in steps of 0.5", go("wdww") && s.f[0] == 3 && s.p[0] == at(3, 1)); ok("  not down 1.5 at once", refused("w", RW_DROP)); ok("  and down again", go("ssdw") && s.f[0] == 0 && s.p[0] == at(1, 2)); R.start(s); s.p[0] = (uint8_t)at(3, 2); s.d[0] = 3; ok("  not up 1.5 at once", refused("w", RW_HIGH));
    R.start(s); s.p[0] = (uint8_t)at(6, 4); hold(5, 4, 0, 1); s.d[0] = 0; s.p[1] = (uint8_t)at(9, 4); ok("at hip height the other one is in the way", refused("w", RW_MATE)); ok("  at shoulder height he ducks", go("^w") && R.ducks(s, 1)); ok("  and it isn't let down onto him", refused("v", RW_TRAPSHIM));
    // lifts and levers
    rd("########|A......#|#..a...#|#......#|########", "h3 2 2, m 1 1, m 3 1, a0"); s.d[0] = 2; ok("a lever moves its block in steps of 0.5", go("^") && s.lift[0] == 1 && go("v") && s.lift[0] == 0 && refused("v", RW_LIMIT)); s.d[0] = 1; ok("  only for one who looks at it", refused("^", RW_EMPTY)); s.d[0] = 2; ok("  with the ladder on it", go("^^") && L.z == 2 && go("^") && L.z == 3 && refused("^", RW_LIMIT)); ok("  and down again", go("vvv") && L.z == 0);
    s.d[1] = 1; ok("  with the other one on the ladder", go("/w/^^") && s.f[1] == 2 && L.z == 2); rd("########|A......#|#..a...#|#......#|########", "h3 4 3, m 1 1, m 3 2, a0"); s.d[0] = 2; ok("  with just the other one", go("^^^") && s.f[1] == 3);
    rd("########|A......#|#..a...#|#......#|########", "h3 2 2, m 1 1, m 3 2, a1"); s.d[0] = 2; ok("a man on a lift goes up with what he holds", go("/ ") && s.held(1) == 0 && L.z == 2 && go("/^") && s.f[1] == 2 && L.z == 3);
    rd("########|A......#|#.1a1..#|#......#|########", "h3 2 2, m 1 1, m 5 1, a0"); s.p[1] = (uint8_t)at(3, 2); s.f[1] = 0; s.d[0] = 2; ok("a man in the ladder is stuck over a lift that is down", !R.nonsense(s) && R.stuck(s, 1)); ok("  and the lift frees him: he stands on it", go("^") && !R.stuck(s, 1) && s.f[1] == 1 && L.z == 1); ok("  it goes down and he stays on the rungs", go("v") && s.f[1] == 1 && s.lift[0] == 0 && !R.stuck(s, 1));
    // machines, on the ground and up on blocks
    rd("########|#......#|#.11...#|#......#|########", "h4 1 1, m 1 1, m 6 3, s 2 2"); s.p[0] = (uint8_t)at(1, 2); s.d[0] = 0; hold(1, 2, 0, 2); ok("a saw on blocks doesn't touch a ladder held over it", go("v") && s.n == 1); ok("  but cuts one laid on it", go(" ") && s.n == 2 && L.z == 1); rd("########|#......#|#......#|#......#|########", "h4 1 1, m 1 1, m 6 3, s 2 2");
    s.p[0] = (uint8_t)at(1, 2); s.d[0] = 0; hold(1, 2, 0, 1); ok("laid on a saw it is two ladders", go(" ") && s.n == 2 && s.a[0].len + s.a[1].len == 4 && s.a[0].len == 2);
    rd("########|#......#|#......#|#......#|########", "h2 1 2, h2 4 2, m 4 1, m 6 3, w 2 2"); s.d[0] = 1; ok("two ends laid together on a welder are one", go("w") && go(" ") && s.a[1].held == 0 && s.d[0] == 0 && go("s ") && s.n == 1 && s.a[0].len == 4);
    rd("########|A......#|#22aa..#|#......#|########", "h2 1 2, h2 3 2, m 1 1, m 6 3, w 2 2, a1"); s.d[0] = 2; ok("a lever can bring the ends together", s.n == 2 && go("^") && s.n == 1 && s.a[0].len == 4 && s.a[0].z == 2); rd("########|A......#|#11aa..#|#......#|########", "h3 2 2, m 1 1, m 6 3, s 3 2, a0"); s.d[0] = 2; ok("a lever can raise a ladder's own saw to it", s.n == 1 && go("^") && s.n == 2);
    // more than one ladder, and water
    ok("a saw and a welder on one line are refused", !R.read("########|#......#|#......#|#......#|########", "h4 1 1, m 1 1, m 6 3, s 2 2, w 2 2", s)); ok("a map with two ladders in one place is refused", !R.read("########|#......#|#.~~~..#|#......#|########", "h5 1 2, v2 1 1, m 3 1, m 6 3", s)); rd("########|#......#|#~~~...#|#......#|########", "h5 1 2, m 3 1, m 6 3"); s.d[0] = 1; ok("a ladder is a way over water", go("w") && s.p[0] == at(3, 2)); s.d[0] = 1; ok("  that he can't pick up while he needs it", refused(" ", RW_ONIT)); rd("########|#......#|#~~~...#|#......#|########", "h2 4 2, m 3 1, m 6 3"); s.d[0] = 1; ok("  and without one there is none", refused("w", RW_WATER));
    rd("########|#......#|#1..1..#|#......#|########", "h4 1 2, h2 5 3, m 3 1, m 6 3"); s.d[0] = 1; ok("from the ground he steps onto a ladder at hip height, not into it", go("w") && s.f[0] == 1); rd("########|#......#|#2..2..#|#......#|########", "h4 1 2, h2 5 3, m 3 1, m 6 3"); s.d[0] = 1; ok("  and under one at shoulder height", go("w") && s.f[0] == 0 && R.ducks(s, 0) && go("w"));
    rd("########|#......#|#1..1..#|#......#|########", "h4 1 2, h3 1 3, m 2 3, m 6 1"); s.d[0] = 0; ok("a ladder in hand stops at one of the same height", go(" ") && refused("a", RW_CROSS));
    rd("########|#......#|#3..3..#|#......#|########", "h4 1 2, h2 2 1, m 3 1, m 3 3"); s.d[1] = 3; s.p[1] = (uint8_t)at(3, 2); s.f[1] = 3; s.p[0] = (uint8_t)at(4, 1); s.a[1].l = (uint8_t)at(5, 1); s.p[0] = (uint8_t)at(3, 1); s.d[0] = 1; ok("he walks through under the other one's feet", !R.nonsense(s) && go("w") && s.p[0] == s.p[1] && go("w"));
    rd("########|#......#|#1..1..#|#......#|########", "h4 1 2, h2 2 1, m 2 1, m 6 3"); s.p[0] = (uint8_t)at(2, 2); s.f[0] = 1; s.d[0] = 0; { YLad& M = s.a[1]; M.l = (uint8_t)at(2, 2); M.held = 0; M.k = 1; M.z = 2; } ok("he carries one ladder along another", !R.nonsense(s) && go("w") && s.p[0] == at(3, 2) && s.f[0] == 1 && s.a[1].z == 2 && refused(" ", RW_CROSS));
    // walls that are only as high as they look, and the pit behind them
    rd("yyyyyzy|x.....x|x.....x|x.....x|xxxxxxx", "h4 1 1, m 1 2, m 5 1"); s.d[0] = 3; ok("nobody climbs onto the steel bars", go("a") && refused("w", RW_BARS)); s.p[0] = (uint8_t)at(1, 3); s.d[0] = 0; hold(1, 3, 0, 1); ok("at hip height a ladder turns out over a 0.5 wall and the pit", go("d") && R.on(L, R.at(1, 5)) >= 0 && R.on(L, R.at(1, 6)) >= 0); ok("  and is laid down on that wall, sticking out", go(" ") && L.held < 0 && L.z == 1 && R.stuck(s, 0)); s.p[0] = (uint8_t)at(1, 1); s.d[0] = 0; s.p[1] = (uint8_t)at(5, 3); hold(1, 1, 0, 1); ok("  but not over a 1.0 wall", refused("a", RW_BLOCK)); ok("  that takes shoulder height", go("^a") && R.on(L, R.at(1, -2)) >= 0);
    rd("yyyyyzy|x.....x|x.....x|x.....x|xxxxxxx", "h4 1 3, m 5 2, m 1 1"); s.d[0] = 3; hold(5, 1, 1, 2); ok("  and a 1.5 wall more than that", refused("w", RW_BLOCK));
    rd("yyyyyyy|x.....x|x.2...x|x.....x|xxxxxxx", "h5 2 2, m 2 2, m 5 1"); { L.l = (uint8_t)at(2, 1); L.ax = 1; s.p[0] = (uint8_t)at(2, 1); s.f[0] = 2; L.z = 2; s.d[0] = 1; s.d[1] = 1; } ok("on a ladder a man walks out over the wall and the pit", !R.nonsense(s) && go("www") && s.p[0] == R.at(2, 4) && go("w") && s.p[0] == R.at(2, 5)); ok("  and no further than it goes", refused("w", RW_PIT)); ok("  and can't pick it up while he stands on it over the wall", go("s") && refused(" ", RW_ONIT)); rd("#######|#.....#|#.....#|#.....#|xxxxxxx", "h5 1 1, m 1 1, m 5 3"); ok("a pillar stops it at any height", (hold(1, 1, 0, 3), s.p[0] = (uint8_t)at(1, 1), s.d[0] = 0, refused("a", RW_WALL)));
    // a room with everything in it, as far as memory is worth it: never nonsense, and both men can always do exactly the same
    static const char* const BIG[4][2] = { { "xxyyzz#|A.1~2.x|x.aa..x|y1.~.2B|x..b..x|xxxxxxx", "h3 1 2, h2 4 4, m 1 1, m 5 1, a0, b1, w 2 2, s 3 4" },{ "#############|#123..3.....#|#...........#|#.......2..2#|#...........#|#...........#|#.1..1...13.#|#...........#|#############", "h4 2 4, m 3 5, m 8 5" }, { "#######|A.1~2.#|#.aa..#|#1.~.2B|#..b..#|#######", "h3 1 2, h2 4 4, m 1 1, m 5 1, a0, b1, w 2 2, s 3 4" }, { "########|A.a11..#|#......#|#.~~1a.#|########", "h5 1 2, m 1 1, m 6 1, a1, s 4 1, S 5 1, w 2 1" } };
    for (const auto& B : BIG) {
        rd(B[0], B[1]); RoomSeek S; const RoomS s0 = s; const char* why = 0; bool same = true, back = true, keys = true; uint32_t all = 0; const int total = [&] { int n = 0; for (int k = 0; k < s0.n; k++) n += s0.a[k].len; return n; }(); S.run(R, s0, 0, 150000, true, [&](const RoomS& a, const RoomS& o, RoomAct, uint32_t mk) { all |= mk; if (!why) { why = R.nonsense(o); int n = 0; for (int k = 0; k < o.n; k++) n += o.a[k].len; if (n != total) why = "a piece of ladder is lost"; } keys &= a.key() == a.mirrored().key(); return false; });
        for (size_t i = 0; i < S.q.size(); i += 7) { const RoomS& a = S.q[i].s; for (int w = 0; w < 2; w++) for (int m = 0; m < RM_N; m++) { RoomS o, u; const bool r = R.step(a, w, m, o), r2 = R.step(a.mirrored(), 1 - w, m, u); if (r != r2 || (r && !(u.mirrored() == o))) same = false; if (!r && !(o == a)) back = false; if (r && a.held(w) >= 0 && (m == RM_LEFT || m == RM_RIGHT)) { const int k = a.held(w); if (R.quarter(o.a[k]) != ((R.quarter(a.a[k]) + (m == RM_RIGHT ? 1 : 3)) & 3) || R.grip(o.a[k], o.p[w]) != R.grip(a.a[k], a.p[w])) why = "the ladder turns the wrong way"; } } }
        int n = 0; for (int t = 0; t < D_N; t++) n += all >> t & 1; want(std::string("test room: ") + std::to_string(S.q.size()) + " positions with " + std::to_string(n) + " tricks in them, " + (why ? why : "none of them nonsense"), !why); bad += why != 0; ok("a refused step changes nothing", back); ok("both men can do exactly the same", same && keys);
    }
    return bad;
}
