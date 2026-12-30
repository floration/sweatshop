// sim.h - the rules, and nothing but the rules. The game, the solver and the level search all use this one file.
// You stand on one tile. A ladder is a straight line of 3 to 5 tiles at shoulder height and you are always at one of them (the grip).
// Only a held ladder pushes: with empty hands a block is just a wall. Blocks are 1 to 3 tiles long and never push each other.
//   water    a block that is over nothing but water sinks and is ground from then on. A long one with an end on land stays up.
//   ice      you, and any block that is all on ice, keep going until something stops you. A ladder lying on ice is safe to walk on.
//   plates   a gate is open while every plate of its color is weighed down by you, a block or a lying ladder. A gate with something in it can't close.
//   ladders  one can lie as a bridge while you carry another across. Lying ladders never overlap, and blocks can't go onto them.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <vector>
#include <string>
#include <algorithm>

static const int MAXC = 6, MAXT = 128, MAXL = 3, MAXP = 8;
enum { T_FLOOR, T_WALL, T_WATER, T_FENCE, T_ICE, T_GATE };
enum { MV_RIGHT, MV_DOWN, MV_LEFT, MV_UP, MV_SLIDE_POS, MV_SLIDE_NEG, MV_CW, MV_CCW, MV_LADDER, MV_N };   // slide: toward +x or +y, or the other way
enum { WHY_NONE, WHY_WALL, WHY_CRATE, WHY_LOW, WHY_END, WHY_HANDS, WHY_REST, WHY_FAR, WHY_OVERWATER };
// what the checks take away, to prove a level needs it
enum {
    R_NOTURN = 1, R_NOSHIFT = 2, R_NOSHIFTPUSH = 4, R_NOPUSH = 8, R_NODROP = 16, R_SAMEGRIP = 32, R_LOWHIGH = 64, R_NOBRIDGE = 128,
    R_NOREGRIP = 256,        // no sliding and no putting down, the two ways to hold it somewhere else
    R_NOACROSS = 512,        // no pushing with water between you and the block
    R_NOFILL = 1024,         // blocks don't go under
    R_ONEONLY = 2048,        // the other ladders can't be picked up
    R_NOCARRY = 4096,        // no carrying one ladder across another
    R_NOLAYPRESS = 8192,     // a lying ladder is too light for a plate
    R_NOBLOCKPRESS = 16384,  // so is a block
    R_NOWEDGE = 32768,       // nothing may be left in a gate that would close
    R_NOICE = 65536,         // you don't step on ice
    R_NOBRAKE = 131072,      // you may not end up standing on ice
    R_NOGRIPICE = 262144,    // a ladder on ice doesn't help
    R_NOGLIDE = 524288,      // blocks don't glide
    R_NOSPAN = 1048576,      // a long block may not reach out over water
    R_LAST = 1048576
};

struct Board {
    int w = 0, h = 0; uint8_t t[MAXT] = {}, ch[MAXT] = {};   // ch: 1 or 2, the color of a gate, or of a plate on plain ground
    int np = 0; uint8_t plate[MAXP] = {}; uint8_t len[MAXL] = {}, bl[MAXC] = {}, bax[MAXC] = {};   // ladder lengths; block lengths and directions
    int x(int i) const { return i % w; } int y(int i) const { return i / w; }
    bool index() { np = 0; for (int i = 0; i < w * h; i++) if (ch[i] && t[i] == T_FLOOR) { if (np >= MAXP) return false; plate[np++] = (uint8_t)i; } return true; }
};
struct St {
    uint8_t p = 0, held = 0, nl = 0, n = 0, sunk = 0;   // held: which ladder, from 1; 0 with empty hands. sunk: one bit a block
    uint8_t l[MAXL] = {}, ax[MAXL] = {}, red[MAXL] = {}, drop[MAXL] = {}, c[MAXC] = {};   // l: the ladder's tile with the smallest x or y. red: the painted end is the far one. drop: the grip when it was put down
    int step(const Board& b, int k) const { return ax[k] ? b.w : 1; }
    int tile(const Board& b, int k, int j) const { return l[k] + j * step(b, k); }
    int on(const Board& b, int k, int i) const { int d = i - l[k]; if (d < 0) return -1; if (ax[k]) { if (d % b.w) return -1; d /= b.w; } return d < b.len[k] ? d : -1; }
    int lying(const Board& b, int i) const { for (int k = 0; k < nl; k++) if (k + 1 != held && on(b, k, i) >= 0) return k; return -1; }
    bool covers(const Board& b, int k, int i) const { int d = i - c[k]; if (d < 0) return false; if (b.bax[k]) { if (d % b.w) return false; d /= b.w; } return d < b.bl[k]; }
    int block(const Board& b, int i) const { for (int k = 0; k < n; k++) if (!(sunk >> k & 1) && covers(b, k, i)) return k; return -1; }
    bool filled(const Board& b, int i) const { for (int k = 0; k < n; k++) if ((sunk >> k & 1) && covers(b, k, i)) return true; return false; }
    bool inUse(const Board& b, int i) const { if (p == i || block(b, i) >= 0) return true; for (int k = 0; k < nl; k++) if (on(b, k, i) >= 0) return true; return false; }
};
struct Seg { int k, from, to; float t0, d; bool sank; };   // one block on its way: when it started (in tiles you walked), how far it went
struct Info { int why = 0; std::vector<int> bad, sweep; std::vector<Seg> seg; int turned = 0, n = 1; };   // bad: the tiles in the way. n: how many tiles you went

static inline int nextTile(const Board& b, int i, int dx, int dy) { int x = b.x(i) + dx, y = b.y(i) + dy; return x < 0 || y < 0 || x >= b.w || y >= b.h ? -1 : y * b.w + x; }
static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 };

static bool gateWeight(const Board& b, const St& s, int ch, int rules) {
    bool any = false;
    for (int i = 0; i < b.np; i++) { int q = b.plate[i]; if (b.ch[q] != ch) continue; any = true; if (s.p == q || (!(rules & R_NOBLOCKPRESS) && s.block(b, q) >= 0) || (!(rules & R_NOLAYPRESS) && s.lying(b, q) >= 0)) continue; return false; }
    return any;
}
// what a tile is right now: a filled gap is ground, a gate is ground or a wall
struct Now {
    const Board& b; bool open[3];
    Now(const Board& B, const St& s, int rules) : b(B) { open[0] = false; for (int c = 1; c < 3; c++) open[c] = b.np ? gateWeight(b, s, c, rules) : false; }
    int kind(const St& s, int i) const { int t = b.t[i]; if (t == T_WATER) return s.n && s.sunk && s.filled(b, i) ? T_FLOOR : T_WATER; if (t == T_GATE) return open[b.ch[i]] || s.inUse(b, i) ? T_FLOOR : T_WALL; return t; }
};
// the tiles a quarter turn passes over, both halves, without the one you stand on. The far corner of a big swing is out of reach.
static void sweepTiles(const Board& b, const St& s, bool cw, std::vector<int>& out) {
    out.clear(); if (!s.held) return; const int a = s.held - 1, L = b.len[a]; int k = s.on(b, a, s.p), ex = s.ax[a] ? 0 : 1, ey = s.ax[a] ? 1 : 0, fx = cw ? -ey : ey, fy = cw ? ex : -ex;
    for (int half = 0; half < 2; half++) {
        int n = half ? k : L - 1 - k, q = half ? -1 : 1;
        for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) {
            if (!i && !j) continue; float u = i > 0 ? i - .5f : 0, v = j > 0 ? j - .5f : 0; if (u * u + v * v >= (n + .46f) * (n + .46f)) continue;
            out.push_back(nextTile(b, s.p, q * (i * ex + j * fx), q * (i * ey + j * fy)));
        }
    }
}

struct Stepper {
    const Board& b; int rules; Info* info; int why = 0;
    bool no(int w, int i) { if (!why) why = w; if (info && i >= 0) info->bad.push_back(i); return false; }
    // one block goes one tile over, and on if it is on ice. s: how everything stood before this step
    bool pushBlock(const St& s, St& o, const Now& N, int k, int dx, int dy, float t0) {
        const int L = b.bl[k], st = b.bax[k] ? b.w : 1; int gone = 0, from = o.c[k]; bool sank = false;
        for (;;) {
            bool ok = true; int wet = 0;
            for (int j = 0; j < L; j++) {
                int at = o.c[k] + j * st, r = nextTile(b, at, dx, dy); if (r < 0) { ok = false; continue; } if (o.covers(b, k, r)) { wet += N.kind(s, r) == T_WATER; continue; }
                int t = N.kind(s, r), q = s.block(b, r), q2 = o.block(b, r); if (t == T_WALL || t == T_FENCE || (q >= 0 && q != k) || (q2 >= 0 && q2 != k) || s.lying(b, r) >= 0) { ok = false; if (info && !gone) info->bad.push_back(r); continue; } wet += t == T_WATER;
            }
            if (ok && wet == L && (rules & R_NOFILL)) ok = false; if (ok && wet && wet < L && (rules & R_NOSPAN)) ok = false;
            if (!ok) { if (!gone) { for (int j = 0; j < L; j++) no(WHY_CRATE, o.c[k] + j * st); return false; } break; }
            o.c[k] = (uint8_t)(o.c[k] + dx + dy * b.w); gone++; if (wet == L) { o.sunk |= 1 << k; sank = true; break; }
            bool ice = !(rules & R_NOGLIDE); for (int j = 0; j < L && ice; j++) if (b.t[o.c[k] + j * st] != T_ICE) ice = false; if (!ice) break;
        }
        if (info) info->seg.push_back({ k, from, o.c[k], t0, (float)gone, sank }); return true;
    }
    // the held ladder goes one tile over, pushing what it meets. Collects everything that is in the way, not only the first thing.
    bool shove(const St& s, St& o, const Now& N, int dx, int dy, bool slide, float t0) {
        const int a = s.held - 1, L = b.len[a]; bool ok = true; int moved = 0;
        for (int k = 0; k < L; k++) {
            int from = s.tile(b, a, k), q = nextTile(b, from, dx, dy); if (q < 0) { ok = no(WHY_WALL, from); continue; } int t = N.kind(s, q); if (t == T_WALL) { ok = no(WHY_WALL, q); continue; } if ((rules & R_LOWHIGH) && (t == T_WATER || t == T_FENCE)) { ok = false; continue; }
            int c = s.block(b, q); if (c < 0 || (moved >> c & 1)) continue; if (rules & R_NOACROSS) { int g = s.on(b, a, s.p); bool wet = false; for (int j = std::min(g, k) + 1; j < std::max(g, k); j++) wet |= N.kind(s, s.tile(b, a, j)) == T_WATER; if (wet) { ok = false; continue; } }
            if ((rules & R_NOPUSH) || (slide && (rules & R_NOSHIFTPUSH))) { ok = false; continue; } moved |= 1 << c; if (!pushBlock(s, o, N, c, dx, dy, t0)) ok = false;
        }
        return ok;
    }
    bool wedged(const St& o) const { if (!(rules & R_NOWEDGE) || !b.np) return false; Now N(b, o, rules); for (int i = 0; i < b.w * b.h; i++) if (b.t[i] == T_GATE && !N.open[b.ch[i]] && o.inUse(b, i)) return true; return false; }
    bool safe(const St& s, int i) const { return !(rules & R_NOGRIPICE) && s.lying(b, i) >= 0; }
    bool walk(const St& s, int d, St& o, float t0) {   // one tile
        const Now N(b, s, rules); int q = nextTile(b, s.p, DX[d], DY[d]); o = s; if (q < 0) return no(WHY_WALL, -1); const int t = N.kind(s, q); const bool lad = s.lying(b, q) >= 0;
        if (t == T_ICE && (rules & R_NOICE) && !lad) return false;
        if (!s.held) { if (s.block(b, q) >= 0) return no(WHY_CRATE, q); if (t == T_WALL) return no(WHY_WALL, q); if (t == T_FENCE || (t == T_WATER && !lad)) return no(WHY_LOW, q); o.p = (uint8_t)q; return !wedged(o); }
        bool ok = true; if (t == T_FENCE || (t == T_WATER && (!lad || (rules & R_NOCARRY)))) ok = no(WHY_LOW, q); if (!shove(s, o, N, DX[d], DY[d], false, t0)) ok = false; if (!ok) return false;
        o.p = (uint8_t)q; o.l[s.held - 1] = (uint8_t)(s.l[s.held - 1] + DX[d] + DY[d] * b.w); return !wedged(o);
    }
    bool run(const St& s, int mv, St& o) {
        if (rules & R_NOREGRIP) rules |= R_NOSHIFT | R_NODROP; o = s; const int a = s.held - 1;
        if (mv < 4) {
            if (!walk(s, mv, o, 0)) { o = s; if (info) info->seg.clear(); return false; } int n = 1;
            while (b.t[o.p] == T_ICE && !safe(o, o.p)) { St q; Info* keep = info; Info tmp; if (keep) info = &tmp; bool ok = walk(o, mv, q, (float)n); info = keep; if (!ok) { if (rules & R_NOBRAKE) { o = s; return false; } break; } if (keep) for (const Seg& g : tmp.seg) keep->seg.push_back(g); o = q; n++; }
            if (info) info->n = n; return true;
        }
        const Now N(b, s, rules);
        if (mv == MV_SLIDE_POS || mv == MV_SLIDE_NEG) {
            if (!s.held) return no(WHY_HANDS, -1); if (rules & R_NOSHIFT) return false; int q = mv == MV_SLIDE_POS ? 1 : -1, k = s.on(b, a, s.p); if (k - q < 0 || k - q >= b.len[a]) return no(WHY_END, s.p);
            if (!shove(s, o, N, s.ax[a] ? 0 : q, s.ax[a] ? q : 0, true, 0)) { o = s; if (info) info->seg.clear(); return false; } o.l[a] = (uint8_t)(s.l[a] + q * s.step(b, a)); if (wedged(o)) { o = s; return false; } return true;
        }
        if (mv == MV_CW || mv == MV_CCW) {
            if (!s.held) return no(WHY_HANDS, -1); if (rules & R_NOTURN) return false; static thread_local std::vector<int> sw; sweepTiles(b, s, mv == MV_CW, sw); if (info) info->sweep = sw; bool ok = true;
            for (int i : sw) { int t = i < 0 ? T_WALL : N.kind(s, i); if (t == T_WALL || ((rules & R_LOWHIGH) && (t == T_WATER || t == T_FENCE))) ok = no(WHY_WALL, i); else if (s.block(b, i) >= 0) ok = no(WHY_CRATE, i); if (!ok && !info) return false; } if (!ok) return false;
            int k = s.on(b, a, s.p); bool flip = (mv == MV_CW) == (s.ax[a] == 1); int k2 = flip ? b.len[a] - 1 - k : k; o.ax[a] = !s.ax[a]; o.l[a] = (uint8_t)(s.p - k2 * o.step(b, a)); if (flip) o.red[a] = !s.red[a]; if (info) info->turned = mv == MV_CW ? 1 : -1; if (wedged(o)) { o = s; return false; } return true;
        }
        if (rules & R_NODROP) return false;
        if (s.held) {   // it must lie flat: not on a fence, not on another one, and both its ends on land
            bool ok = true; const int L = b.len[a]; for (int k = 0; k < L; k++) { int i = s.tile(b, a, k), t = N.kind(s, i); if (t == T_FENCE || s.lying(b, i) >= 0) ok = no(WHY_REST, i); else if (t == T_WATER && (k == 0 || k == L - 1 || (rules & R_NOBRIDGE))) ok = no(WHY_REST, i); } if (!ok) return false; o.held = 0; o.drop[a] = (uint8_t)s.on(b, a, s.p); if (wedged(o)) { o = s; return false; } return true;
        }
        int q, k = reach(s, N, q); if (k < 0) return no(q >= 0 ? WHY_OVERWATER : WHY_FAR, q); o.p = (uint8_t)q; o.held = (uint8_t)(k + 1); o.drop[k] = 0; if (wedged(o)) { o = s; return false; } return true;
    }
    // which ladder Space would pick up, and by which tile: the one you stand on, or else one right next to you
    int reach(const St& s, const Now& N, int& q) const {
        int wet = -1; for (int d = -1; d < 4; d++) { q = d < 0 ? s.p : nextTile(b, s.p, DX[d], DY[d]); if (q < 0) continue; int k = s.lying(b, q); if (k < 0) continue; if (N.kind(s, q) == T_WATER) { wet = q; if (d < 0) break; continue; } if ((rules & R_ONEONLY) && k) continue; if ((rules & R_SAMEGRIP) && s.on(b, k, q) != s.drop[k]) continue; return k; } q = wet; return -1;
    }
};
static bool stepSim(const Board& b, const St& s, int mv, St& o, Info* info = 0, int rules = 0) { if (info) *info = Info(); Stepper p{ b, rules, info }; bool ok = p.run(s, mv, o); if (info) info->why = p.why; return ok; }
static int reachable(const Board& b, const St& s, int& q) { if (s.held) return -1; Stepper p{ b, 0, 0 }; return p.reach(s, Now(b, s, 0), q); }

// ---- levels as text. The map: # wall  . ground  ~ water  = fence  , ice  a b plates  A B their gates
// The first twelve also have everything else in the map: o crate; the ladder lies on ground tiles written H, you are @, its painted end is R.
// Later ones list the things: "H5 x y g r" you hold a ladder of 5 lying across, by its tile g, painted end far (1) or near (0); V the same down the map;
// "h4 x y r" and "v4 x y r" one on the ground; "o1 x y" "o2 x y" a block 1, 2.. tiles across, "d2 x y" down; a comma between them.
struct Level { const char* name; const char* job; int prop, px, py; const char* map; const char* things; int gx, gy, gax, glen; int par, needs; const char* trick; };   // goal: the ladder's first tile, direction and length
struct Goal { int l = -1, ax = 0, len = 5; };
static bool parseMap(const char* m, Board& b, St& s, const char* things = 0) {
    b = Board(); s = St(); std::vector<std::string> r(1); for (; *m; m++) { if (*m == '\n' || *m == '|') r.push_back(""); else r.back() += *m; } while (!r.empty() && r.back().empty()) r.pop_back(); b.h = (int)r.size(); if (!b.h) return false; b.w = (int)r[0].size(); if (b.w * b.h > MAXT) return false; std::vector<int> L; int red = -1, me = -1;
    for (int y = 0; y < b.h; y++) { if ((int)r[y].size() != b.w) return false; for (int x = 0; x < b.w; x++) {
        char c = r[y][x]; int i = y * b.w + x; b.t[i] = c == '#' ? T_WALL : c == '~' || c == 'h' ? T_WATER : c == '=' || c == 'f' ? T_FENCE : c == ',' ? T_ICE : c == 'A' || c == 'B' ? T_GATE : T_FLOOR; b.ch[i] = c == 'a' || c == 'A' ? 1 : c == 'b' || c == 'B' ? 2 : 0;
        if (things) continue; if (c == 'o') { if (s.n >= MAXC) return false; b.bl[s.n] = 1; s.c[s.n++] = (uint8_t)i; } if (strchr("HR@Zhf", c)) L.push_back(i); if (c == 'R' || c == 'Z') red = i; if (c == '@' || c == 'Z') me = i; } }   // Z: you, holding the painted end. h, f: the ladder over water or a fence
    if (!b.index()) return false;
    if (!things) { if (L.size() != 5 || me < 0) return false; s.nl = s.held = 1; b.len[0] = 5; s.l[0] = (uint8_t)L[0]; s.p = (uint8_t)me; s.ax[0] = L[1] - L[0] != 1; s.red[0] = red != L[0]; for (int k = 0; k < 5; k++) if (L[k] != s.tile(b, 0, k)) return false; return true; }
    for (const char* q = things; *q;) {
        while (*q == ' ' || *q == ',') q++; if (!*q) break; char k = 0; int n = 0, x = 0, y = 0, g = 0, e = 0; if (sscanf(q, "%c%d %d %d %d %d", &k, &n, &x, &y, &g, &e) < 4) return false; int i = y * b.w + x; const bool down = k == 'V' || k == 'v' || k == 'd';
        if (i < 0 || (down ? y : x) + n > (down ? b.h : b.w)) return false; if (k == 'o' || k == 'd') { if (s.n >= MAXC || n < 1 || n > 3) return false; b.bl[s.n] = (uint8_t)n; b.bax[s.n] = down && n > 1; s.c[s.n++] = (uint8_t)i; }
        else if (strchr("HVhv", k)) { if (s.nl >= MAXL || n < 3 || n > 5) return false; b.len[s.nl] = (uint8_t)n; s.l[s.nl] = (uint8_t)i; s.ax[s.nl] = down; const bool mine = k == 'H' || k == 'V'; s.red[s.nl] = (uint8_t)(mine ? e : g); if (mine) { s.held = s.nl + 1; me = s.tile(b, s.nl, g); } s.nl++; } else return false;
        while (*q && *q != ',') q++;
    }
    s.p = (uint8_t)(me < 0 ? 0 : me); return me >= 0;
}
static bool load(const Level& L, Board& b, St& s, Goal& g) { if (!parseMap(L.map, b, s, L.things)) return false; g.l = L.gy * b.w + L.gx; g.ax = L.gax; g.len = L.glen; return true; }
static bool solved(const Board& b, const St& s, const Goal& g) { if (!s.held) return false; int a = s.held - 1; return s.l[a] == g.l && s.ax[a] == g.ax && b.len[a] == g.len; }

// ---- the solver: breadth first over everything that can be reached. A position is known by a 64 bit fingerprint in which the order of things doesn't count
struct Solver {
    std::vector<uint64_t> tab; std::vector<St> st; std::vector<int> from; std::vector<uint8_t> mv; std::vector<int> dist; bool full = false; int best[6][2][MAXT]; size_t used = 0;   // best: by length, direction, tile
    static uint64_t mix(uint64_t x) { x += 0x9E3779B97F4A7C15ull; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull; x = (x ^ (x >> 27)) * 0x94D049BB133111EBull; return x ^ (x >> 31); }
    static uint64_t key(const Board& b, const St& s, int rules = 0) {
        uint64_t k = mix(s.p); for (int i = 0; i < s.nl; i++) k += mix(1ull << 40 | (uint64_t)s.l[i] | (uint64_t)s.ax[i] << 8 | (uint64_t)b.len[i] << 9 | (uint64_t)(s.held == i + 1) << 13 | (uint64_t)((rules & R_SAMEGRIP) && s.held != i + 1 ? s.drop[i] : 0) << 14 | (uint64_t)((rules & R_ONEONLY) ? i : 0) << 18);
        for (int i = 0; i < s.n; i++) k += mix(1ull << 41 | (uint64_t)s.c[i] | (uint64_t)b.bl[i] << 8 | (uint64_t)b.bax[i] << 10 | (uint64_t)(s.sunk >> i & 1) << 11); return k ? k : 1;
    }
    bool put(const Board& b, const St& s, int f, int m, int d, int rules) {
        uint64_t k = key(b, s, rules); size_t mask = tab.size() - 1, i = k & mask; while (tab[i]) { if (tab[i] == k) return false; i = (i + 1) & mask; } tab[i] = k; st.push_back(s); from.push_back(f); mv.push_back((uint8_t)m); dist.push_back(d);
        if (s.held) { int a = s.held - 1, &e = best[b.len[a]][s.ax[a]][s.l[a]]; if (e < 0) e = (int)st.size() - 1; } if (st.size() * 2 > tab.size()) { std::vector<uint64_t> t(tab.size() * 4, 0); size_t m2 = t.size() - 1; for (uint64_t q : tab) if (q) { size_t j = q & m2; while (t[j]) j = (j + 1) & m2; t[j] = q; } tab.swap(t); } return true;
    }
    // finds the first way to every place a ladder can be held in; stops early at the goal if there is one
    int run(const Board& b, const St& s0, int rules = 0, Goal g = Goal(), size_t cap = 400000) {
        if (tab.size() > 65536) std::vector<uint64_t>(65536, 0).swap(tab); else tab.assign(65536, 0); st.clear(); from.clear(); mv.clear(); dist.clear(); full = false; memset(best, -1, sizeof best); put(b, s0, -1, 0, 0, rules); auto hit = [&]() { return g.l >= 0 ? best[g.len][g.ax][g.l] : -1; };
        for (size_t i = 0; i < st.size(); i++) { if (hit() >= 0) return hit(); if (st.size() > cap) { full = true; return -1; } const St s = st[i]; int d = dist[i]; for (int m = 0; m < MV_N; m++) { St o; if (stepSim(b, s, m, o, 0, rules)) put(b, o, (int)i, m, d + 1, rules); } }
        return hit();
    }
    std::vector<int> path(int i) const { std::vector<int> p; for (; i > 0; i = from[i]) p.push_back(mv[i]); std::reverse(p.begin(), p.end()); return p; }
};
static std::string pathText(const std::vector<int>& p) { std::string s; for (int m : p) s += "rdlu+-EQx"[m]; return s; }   // + - slide, E Q turn, x put down or pick up
