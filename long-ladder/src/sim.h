// sim.h - the rules, and nothing but the rules. The game, the solver and the level search all use this one file.
// You stand on one tile. A ladder is a straight line of 1 to 7 tiles at shoulder height and you are always at one of them (the grip).
// Only a held ladder pushes: with empty hands a block is just a wall. Blocks are 1 to 3 tiles long and never push each other.
//   water    a block that is over nothing but water sinks and is ground from then on. A long one with an end on land stays up.
//   ice      you, and any block that is all on ice, keep going until something stops you. A ladder lying on ice is safe to walk on.
//   plates   a gate is open while every plate of its color is weighed down by somebody, a block or a lying ladder. A gate with something in it can't close.
//   ladders  one can lie as a bridge while you carry another across. Lying ladders never overlap, and blocks can't go onto them.
//   saws     sit on the line between two tiles. A ladder put down across one is two ladders.
//   welders  sit there too. A ladder put down so that its end meets the end of another one across the line is one ladder with it.
//   two men  one moves at a time. An empty-handed one ducks under a ladder; two held ladders are in each other's way. Whoever has empty hands
//            can take the ladder the other one holds, by the tile he stands on or one right next to him.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <vector>
#include <string>
#include <algorithm>

static const int MAXC = 6, MAXT = 252, MAXL = 5, MAXP = 8, MAXLEN = 7, NOBODY = 255;
enum { T_FLOOR, T_WALL, T_WATER, T_FENCE, T_ICE, T_GATE };
enum { MV_RIGHT, MV_DOWN, MV_LEFT, MV_UP, MV_SLIDE_POS, MV_SLIDE_NEG, MV_CW, MV_CCW, MV_LADDER, MV_N, MV_SWAP = MV_N };   // slide: toward +x or +y, or the other way. MV_SWAP: the other man's turn; costs nothing
enum { WHY_NONE, WHY_WALL, WHY_CRATE, WHY_LOW, WHY_END, WHY_HANDS, WHY_REST, WHY_FAR, WHY_OVERWATER, WHY_MATE };
enum { SAW_X = 1, SAW_Y = 2, WELD_X = 4, WELD_Y = 8 };   // on the line toward the next tile in x, or in y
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
    R_NOCUT = 2097152,       // the saws are off
    R_NOFUSE = 4194304,      // the welders are off
    R_ONEMAN = 8388608,      // the other man never moves
    R_NOHAND = 16777216,     // nothing goes from hand to hand
    R_NOSHUT = 33554432,     // every gate is always open
    R_LAST = 33554432
};

struct Board {
    int w = 0, h = 0; uint8_t t[MAXT] = {}, ch[MAXT] = {}, mk[MAXT] = {};   // ch: 1 or 2, the color of a gate, or of a plate on plain ground. mk: saws and welders
    int np = 0, nm = 0; uint8_t plate[MAXP] = {}; uint8_t bl[MAXC] = {}, bax[MAXC] = {};   // block lengths and directions. nm: how many machines
    int x(int i) const { return i % w; } int y(int i) const { return i / w; }
    bool index() { np = nm = 0; for (int i = 0; i < w * h; i++) { if (mk[i]) nm++; if (ch[i] && t[i] == T_FLOOR) { if (np >= MAXP) return false; plate[np++] = (uint8_t)i; } } return true; }
};
struct St {
    uint8_t p = 0, held = 0, nl = 0, n = 0, sunk = 0, p2 = NOBODY, held2 = 0, who = 0;   // held: which ladder, from 1; 0 with empty hands. sunk: one bit a block. p2, held2: the other man. who: which of the two is p
    uint8_t l[MAXL] = {}, ax[MAXL] = {}, red[MAXL] = {}, drop[MAXL] = {}, len[MAXL] = {}, col[MAXL] = {}, c[MAXC] = {};   // l: the ladder's tile with the smallest x or y. red: the painted end is the far one. drop: the grip when it was put down. col: its paint, for show only
    int step(const Board& b, int k) const { return ax[k] ? b.w : 1; }
    int tile(const Board& b, int k, int j) const { return l[k] + j * step(b, k); }
    int on(const Board& b, int k, int i) const { int d = i - l[k]; if (d < 0) return -1; if (ax[k]) { if (d % b.w) return -1; d /= b.w; } return d < len[k] ? d : -1; }
    bool inHand(int k) const { return k + 1 == held || k + 1 == held2; }
    int lying(const Board& b, int i) const { for (int k = 0; k < nl; k++) if (!inHand(k) && on(b, k, i) >= 0) return k; return -1; }
    bool mateHas(const Board& b, int i) const { return held2 && i >= 0 && on(b, held2 - 1, i) >= 0; }   // the other man's ladder is over this tile
    bool covers(const Board& b, int k, int i) const { int d = i - c[k]; if (d < 0) return false; if (b.bax[k]) { if (d % b.w) return false; d /= b.w; } return d < b.bl[k]; }
    int block(const Board& b, int i) const { for (int k = 0; k < n; k++) if (!(sunk >> k & 1) && covers(b, k, i)) return k; return -1; }
    bool filled(const Board& b, int i) const { for (int k = 0; k < n; k++) if ((sunk >> k & 1) && covers(b, k, i)) return true; return false; }
    bool inUse(const Board& b, int i) const { if (p == i || p2 == i || block(b, i) >= 0) return true; for (int k = 0; k < nl; k++) if (on(b, k, i) >= 0) return true; return false; }
    St swapped() const { St o = *this; if (p2 == NOBODY) return o; std::swap(o.p, o.p2); std::swap(o.held, o.held2); o.who ^= 1; return o; }
};
struct Seg { int k, from, to; float t0, d; bool sank; };   // one block on its way: when it started (in tiles you walked), how far it went
struct Job { int i; bool down, weld; };   // a machine did something: on the line after tile i
struct Shift { int from, to, st, len, n; bool rider, load; };   // try-out only: a lying ladder was pushed. st: from one of its tiles to the next. n: how far. rider: the other man stood on it. load: with a ladder in his hands
static int g_tryPush = 0;   // a try-out for the lab, always 0 in the game: lying ladders can be pushed and take the other man along. 1: only a crate pushes them; 2: a held ladder does too, and passes over where that can't be; 3: a held ladder does and never passes over; 4: like 1, and a pushed ladder may lose the land and float; 5: like 2, and it floats
struct Info { int why = 0; std::vector<Shift> shift; std::vector<int> bad, sweep; std::vector<Seg> seg; std::vector<Job> job; St mid; int turned = 0, n = 1; bool passed = false; };   // bad: the tiles in the way. n: how many tiles you went. mid: put down, but not yet cut or welded. passed: from hand to hand

static inline int nextTile(const Board& b, int i, int dx, int dy) { int x = b.x(i) + dx, y = b.y(i) + dy; return x < 0 || y < 0 || x >= b.w || y >= b.h ? -1 : y * b.w + x; }
static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 };

static bool gateWeight(const Board& b, const St& s, int ch, int rules) {
    bool any = false;
    for (int i = 0; i < b.np; i++) { int q = b.plate[i]; if (b.ch[q] != ch) continue; any = true; if (s.p == q || s.p2 == q || (!(rules & R_NOBLOCKPRESS) && s.block(b, q) >= 0) || (!(rules & R_NOLAYPRESS) && s.lying(b, q) >= 0)) continue; return false; }
    return any;
}
// what a tile is right now: a filled gap is ground, a gate is ground or a wall
struct Now {
    const Board& b; bool open[3];
    Now(const Board& B, const St& s, int rules) : b(B) { open[0] = false; for (int c = 1; c < 3; c++) open[c] = (rules & R_NOSHUT) ? true : b.np ? gateWeight(b, s, c, rules) : false; }
    int kind(const St& s, int i) const { int t = b.t[i]; if (t == T_WATER) return s.n && s.sunk && s.filled(b, i) ? T_FLOOR : T_WATER; if (t == T_GATE) return open[b.ch[i]] || s.inUse(b, i) ? T_FLOOR : T_WALL; return t; }
};
// the tiles a quarter turn passes over, both halves, without the one you stand on. The far corner of a big swing is out of reach.
static void sweepTiles(const Board& b, const St& s, bool cw, std::vector<int>& out) {
    out.clear(); if (!s.held) return; const int a = s.held - 1, L = s.len[a]; int k = s.on(b, a, s.p), ex = s.ax[a] ? 0 : 1, ey = s.ax[a] ? 1 : 0, fx = cw ? -ey : ey, fy = cw ? ex : -ex;
    for (int half = 0; half < 2; half++) {
        int n = half ? k : L - 1 - k, q = half ? -1 : 1;
        for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) {
            if (!i && !j) continue; float u = i > 0 ? i - .5f : 0, v = j > 0 ? j - .5f : 0; if (u * u + v * v >= (n + .46f) * (n + .46f)) continue;
            out.push_back(nextTile(b, s.p, q * (i * ex + j * fx), q * (i * ey + j * fy)));
        }
    }
}
// two lying ladders whose ends meet across a welder; -1 if there are none. x is the one before the line
static bool weldPair(const Board& b, const St& s, int& x, int& y) {
    for (x = 0; x < s.nl; x++) if (!s.inHand(x)) { const int e = s.tile(b, x, s.len[x] - 1); if (!(b.mk[e] & (s.ax[x] ? WELD_Y : WELD_X))) continue; for (y = 0; y < s.nl; y++) if (y != x && !s.inHand(y) && s.ax[y] == s.ax[x] && s.l[y] == e + s.step(b, x) && s.len[x] + s.len[y] <= MAXLEN) return true; }
    return false;
}

struct Stepper {
    const Board& b; int rules; Info* info; int why = 0;
    bool no(int w, int i) { if (!why) why = w; if (info && i >= 0) info->bad.push_back(i); return false; }
    // try-out: a lying ladder goes one tile over, and on if all of it is on ice. Both ends have to stay on land. Nobody pushes the one he stands on
    bool pushLying(const St& s, St& o, const Now& N, int k, int dx, int dy) {
        if (s.on(b, k, s.p) >= 0) return false; const int L = o.len[k], dl = dx + dy * b.w, from = o.l[k], a = s.held - 1; const bool ride = o.p2 != NOBODY && o.on(b, k, o.p2) >= 0; int gone = 0;
        for (;;) {
            bool ok = true, ice = true; for (int j = 0; j < L && ok; j++) {
                const int r = nextTile(b, o.tile(b, k, j), dx, dy); if (r < 0) { ok = false; break; } const int t = N.kind(s, r); if (t == T_WALL || t == T_FENCE || (g_tryPush < 4 && t == T_WATER && (j == 0 || j == L - 1)) || o.block(b, r) >= 0 || r == o.p || (r == o.p2 && !ride)) ok = false;
                for (int q = 0; q < o.nl; q++) if (q != k && !o.inHand(q) && o.on(b, q, r) >= 0) ok = false; ice &= b.t[r] == T_ICE; }
            if (ok && ride && o.held2) for (int j = 0; j < o.len[o.held2 - 1] && ok; j++) { const int r = nextTile(b, o.tile(b, o.held2 - 1, j), dx, dy); if (r < 0 || N.kind(s, r) == T_WALL || o.block(b, r) >= 0 || (a >= 0 && s.on(b, a, r - dl) >= 0)) ok = false; }
            if (!ok) break; o.l[k] = (uint8_t)(o.l[k] + dl); if (ride) { o.p2 = (uint8_t)(o.p2 + dl); if (o.held2) o.l[o.held2 - 1] = (uint8_t)(o.l[o.held2 - 1] + dl); } gone++; if (!ice) break;
        }
        if (gone && info) info->shift.push_back({ from, o.l[k], o.step(b, k), L, gone, ride, ride && o.held2 }); return gone > 0;
    }
    // one block goes one tile over, and on if it is on ice. s: how everything stood before this step
    bool pushBlock(const St& s, St& o, const Now& N, int k, int dx, int dy, float t0) {
        const int L = b.bl[k], st = b.bax[k] ? b.w : 1; int gone = 0, from = o.c[k]; bool sank = false;
        for (;;) {
            bool ok = true; int wet = 0;
            for (int j = 0; j < L; j++) {
                int at = o.c[k] + j * st, r = nextTile(b, at, dx, dy); if (r < 0) { ok = false; continue; } if (o.covers(b, k, r)) { wet += N.kind(s, r) == T_WATER; continue; }
                if (g_tryPush && !gone && o.lying(b, r) >= 0) pushLying(s, o, N, o.lying(b, r), dx, dy);
                int t = N.kind(s, r), q = s.block(b, r), q2 = o.block(b, r); if (g_tryPush) { if (t == T_WALL || t == T_FENCE || (q >= 0 && q != k) || (q2 >= 0 && q2 != k) || o.lying(b, r) >= 0 || r == o.p2 || o.mateHas(b, r)) { ok = false; if (info && !gone) info->bad.push_back(r); continue; } wet += t == T_WATER; continue; }
                if (t == T_WALL || t == T_FENCE || (q >= 0 && q != k) || (q2 >= 0 && q2 != k) || s.lying(b, r) >= 0 || r == s.p2 || s.mateHas(b, r)) { ok = false; if (info && !gone) info->bad.push_back(r); continue; } wet += t == T_WATER;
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
        const int a = s.held - 1, L = s.len[a]; bool ok = true; int moved = 0;
        for (int k = 0; k < L; k++) {
            int from = s.tile(b, a, k), q = nextTile(b, from, dx, dy); if (q < 0) { ok = no(WHY_WALL, from); continue; } int t = N.kind(s, q); if (t == T_WALL) { ok = no(WHY_WALL, q); continue; } if (s.mateHas(b, q)) { ok = no(WHY_MATE, q); continue; } if ((rules & R_LOWHIGH) && (t == T_WATER || t == T_FENCE)) { ok = false; continue; }
            if (g_tryPush > 1 && g_tryPush != 4) { const int y = o.lying(b, q); if (y >= 0 && o.l[y] == s.l[y]) { bool above = false; for (int j = 0; j < L; j++) above |= s.on(b, y, s.tile(b, a, j)) >= 0; if (!above && !pushLying(s, o, N, y, dx, dy) && g_tryPush == 3) { ok = no(WHY_REST, q); continue; } } }
            int c = s.block(b, q); if (c < 0 || (moved >> c & 1)) continue; if (rules & R_NOACROSS) { int g = s.on(b, a, s.p); bool wet = false; for (int j = std::min(g, k) + 1; j < std::max(g, k); j++) wet |= N.kind(s, s.tile(b, a, j)) == T_WATER; if (wet) { ok = false; continue; } }
            if ((rules & R_NOPUSH) || (slide && (rules & R_NOSHIFTPUSH))) { ok = false; continue; } moved |= 1 << c; if (!pushBlock(s, o, N, c, dx, dy, t0)) ok = false;
        }
        return ok;
    }
    bool wedged(const St& o) const { if (!(rules & R_NOWEDGE) || !b.np) return false; Now N(b, o, rules); for (int i = 0; i < b.w * b.h; i++) if (b.t[i] == T_GATE && !N.open[b.ch[i]] && o.inUse(b, i)) return true; return false; }
    bool safe(const St& s, int i) const { return !(rules & R_NOGRIPICE) && s.lying(b, i) >= 0; }
    bool walk(const St& s, int d, St& o, float t0) {   // one tile
        const Now N(b, s, rules); int q = nextTile(b, s.p, DX[d], DY[d]); o = s; if (q < 0) return no(WHY_WALL, -1); const int t = N.kind(s, q); const bool lad = s.lying(b, q) >= 0;
        if (q == s.p2) return no(WHY_MATE, q); if (t == T_ICE && (rules & R_NOICE) && !lad) return false;
        if (!s.held) { if (s.block(b, q) >= 0) return no(WHY_CRATE, q); if (t == T_WALL) return no(WHY_WALL, q); if (t == T_FENCE || (t == T_WATER && !lad)) return no(WHY_LOW, q); o.p = (uint8_t)q; return !wedged(o); }
        bool ok = true; if (t == T_FENCE || (t == T_WATER && (!lad || (rules & R_NOCARRY)))) ok = no(WHY_LOW, q); if (!shove(s, o, N, DX[d], DY[d], false, t0)) ok = false; if (!ok) return false;
        if (g_tryPush && (q == o.p2 || (t == T_WATER && o.lying(b, q) < 0))) return no(WHY_LOW, q);
        o.p = (uint8_t)q; o.l[s.held - 1] = (uint8_t)(s.l[s.held - 1] + DX[d] + DY[d] * b.w); return !wedged(o);
    }
    // a ladder has just been put down: the saws under it cut, then the welders join what meets
    void machines(St& o, int a) {
        const int bit = o.ax[a < 0 ? 0 : a] ? SAW_Y : SAW_X, st = o.step(b, a < 0 ? 0 : a); if (a >= 0 && !(rules & R_NOCUT)) for (int k = o.len[a] - 2; k >= 0; k--) { const int i = o.tile(b, a, k); if (!(b.mk[i] & bit) || o.nl >= MAXL) continue; const int n = o.nl++; o.l[n] = (uint8_t)(i + st); o.ax[n] = o.ax[a]; o.red[n] = o.red[a]; o.col[n] = o.col[a]; o.len[n] = (uint8_t)(o.len[a] - 1 - k); o.len[a] = (uint8_t)(k + 1); if (info) info->job.push_back({ i, o.ax[a] != 0, false }); }
        int x, y; if (!(rules & R_NOFUSE)) while (weldPair(b, o, x, y)) { if (info) info->job.push_back({ o.tile(b, x, o.len[x] - 1), o.ax[x] != 0, true }); o.len[x] = (uint8_t)(o.len[x] + o.len[y]); const int e = --o.nl; if (y != e) { o.l[y] = o.l[e]; o.ax[y] = o.ax[e]; o.red[y] = o.red[e]; o.drop[y] = o.drop[e]; o.len[y] = o.len[e]; o.col[y] = o.col[e]; if (o.held2 == e + 1) o.held2 = (uint8_t)(y + 1); if (o.held == e + 1) o.held = (uint8_t)(y + 1); } o.l[e] = o.ax[e] = o.red[e] = o.drop[e] = o.len[e] = o.col[e] = 0; }
        for (int k = 0; k < o.nl; k++) if (!o.inHand(k)) { int g = o.on(b, k, o.p); if (g >= 0) o.drop[k] = (uint8_t)g; }
    }
    bool run(const St& s, int mv, St& o) {
        if (rules & R_NOREGRIP) rules |= R_NOSHIFT | R_NODROP; o = s; const int a = s.held - 1;
        if (mv == MV_SWAP) { if (s.p2 == NOBODY) return false; o = s.swapped(); return true; }
        if (mv < 4) {
            if (!walk(s, mv, o, 0)) { o = s; if (info) info->seg.clear(); return false; } int n = 1;
            while (b.t[o.p] == T_ICE && !safe(o, o.p)) { St q; Info* keep = info; Info tmp; if (keep) info = &tmp; bool ok = walk(o, mv, q, (float)n); info = keep; if (!ok) { if (rules & R_NOBRAKE) { o = s; return false; } break; } if (keep) { for (const Seg& g : tmp.seg) keep->seg.push_back(g); for (const Shift& g : tmp.shift) keep->shift.push_back(g); } o = q; n++; }
            if (info) info->n = n; if (g_tryPush && b.nm) machines(o, -1); return true;
        }
        const Now N(b, s, rules);
        if (mv == MV_SLIDE_POS || mv == MV_SLIDE_NEG) {
            if (!s.held) return no(WHY_HANDS, -1); if (rules & R_NOSHIFT) return false; int q = mv == MV_SLIDE_POS ? 1 : -1, k = s.on(b, a, s.p); if (k - q < 0 || k - q >= s.len[a]) return no(WHY_END, s.p);
            if (!shove(s, o, N, s.ax[a] ? 0 : q, s.ax[a] ? q : 0, true, 0)) { o = s; if (info) info->seg.clear(); return false; } o.l[a] = (uint8_t)(s.l[a] + q * s.step(b, a)); if (wedged(o)) { o = s; return false; } if (g_tryPush && b.nm) machines(o, -1); return true;
        }
        if (mv == MV_CW || mv == MV_CCW) {
            if (!s.held) return no(WHY_HANDS, -1); if (rules & R_NOTURN) return false; static thread_local std::vector<int> sw; sweepTiles(b, s, mv == MV_CW, sw); if (info) info->sweep = sw; bool ok = true;
            for (int i : sw) { int t = i < 0 ? T_WALL : N.kind(s, i); if (t == T_WALL || ((rules & R_LOWHIGH) && (t == T_WATER || t == T_FENCE))) ok = no(WHY_WALL, i); else if (s.mateHas(b, i)) ok = no(WHY_MATE, i); else if (s.block(b, i) >= 0) ok = no(WHY_CRATE, i); if (!ok && !info) return false; } if (!ok) return false;
            int k = s.on(b, a, s.p); bool flip = (mv == MV_CW) == (s.ax[a] == 1); int k2 = flip ? s.len[a] - 1 - k : k; o.ax[a] = !s.ax[a]; o.l[a] = (uint8_t)(s.p - k2 * o.step(b, a)); if (flip) o.red[a] = !s.red[a]; if (info) info->turned = mv == MV_CW ? 1 : -1; if (wedged(o)) { o = s; return false; } return true;
        }
        if (rules & R_NODROP) return false;
        if (s.held) {   // it must lie flat: not on a fence, not on another one, and both its ends on land
            bool ok = true; const int L = s.len[a]; for (int k = 0; k < L; k++) { int i = s.tile(b, a, k), t = N.kind(s, i); if (t == T_FENCE || s.lying(b, i) >= 0) ok = no(WHY_REST, i); else if (t == T_WATER && (k == 0 || k == L - 1 || (rules & R_NOBRIDGE))) ok = no(WHY_REST, i); } if (!ok) return false; o.held = 0; o.drop[a] = (uint8_t)s.on(b, a, s.p); if (wedged(o)) { o = s; return false; }
            if (b.nm) { if (info) info->mid = o; machines(o, a); } return true;
        }
        int q, k = reach(s, N, q); if (k < 0) return no(q >= 0 ? why ? why : WHY_OVERWATER : WHY_FAR, q); o.p = (uint8_t)q; if (s.held2 == k + 1) { o.held2 = 0; if (info) info->passed = true; } o.held = (uint8_t)(k + 1); o.drop[k] = 0; if (wedged(o)) { o = s; return false; } return true;
    }
    // which ladder Space would take, and by which tile: the one you stand on, or else one right next to you; from the ground or out of the other man's hands
    int reach(const St& s, const Now& N, int& q) {
        int wet = -1; for (int d = -1; d < 4; d++) {
            q = d < 0 ? s.p : nextTile(b, s.p, DX[d], DY[d]); if (q < 0 || q == s.p2) continue; const int t = N.kind(s, q); int k = s.lying(b, q);
            if (k >= 0) {
                if (t == T_WATER) { wet = q; if (d < 0 && !s.mateHas(b, q)) break; } else if (!((rules & R_ONEONLY) && k) && !((rules & R_SAMEGRIP) && s.on(b, k, q) != s.drop[k])) {
                    bool ok = true; if (s.p2 != NOBODY) { if (s.on(b, k, s.p2) >= 0 && N.kind(s, s.p2) == T_WATER) ok = false; for (int j = 0; j < s.len[k] && ok; j++) if (s.mateHas(b, s.tile(b, k, j))) ok = false; }   // he stands on it over the water, or holds his own above it
                    if (ok) return k; why = WHY_MATE; wet = q;
                }
            }
            if (s.mateHas(b, q) && !(rules & R_NOHAND) && (d < 0 || (t != T_WATER && t != T_FENCE))) return s.held2 - 1;
        } q = wet; return -1;
    }
};
static bool stepSim(const Board& b, const St& s, int mv, St& o, Info* info = 0, int rules = 0) { if (info) *info = Info(); Stepper p{ b, rules, info }; bool ok = p.run(s, mv, o); if (info) info->why = p.why; return ok; }
static int reachable(const Board& b, const St& s, int& q) { if (s.held) return -1; Stepper p{ b, 0, 0 }; return p.reach(s, Now(b, s, 0), q); }

// ---- levels as text. The map: # wall  . ground  ~ water  = fence  , ice  a b plates  A B their gates
// The first twelve also have everything else in the map: o crate; the ladder lies on ground tiles written H, you are @, its painted end is R.
// Later ones list the things: "H5 x y g r" you hold a ladder of 5 lying across, by its tile g, painted end far (1) or near (0); V the same down the map;
// "h4 x y r" and "v4 x y r" one on the ground; "o1 x y" "o2 x y" a block 1, 2.. tiles across, "d2 x y" down; a comma between them.
// "s1 x y" a saw between x y and the tile right of it, "s2 x y" the tile below; "w1" and "w2" a welder; "m1 x y" the other man.
struct Level { const char* name; const char* job; int prop, px, py; const char* map; const char* things; int gx, gy, gax, glen; int par, needs; const char* trick; };   // goal: the ladder's first tile, direction and length
struct Goal { int l = -1, ax = 0, len = 5; };
static bool parseMap(const char* m, Board& b, St& s, const char* things = 0) {
    b = Board(); s = St(); std::vector<std::string> r(1); for (; *m; m++) { if (*m == '\n' || *m == '|') r.push_back(""); else r.back() += *m; } while (!r.empty() && r.back().empty()) r.pop_back(); b.h = (int)r.size(); if (!b.h) return false; b.w = (int)r[0].size(); if (b.w * b.h > MAXT) return false; std::vector<int> L; int red = -1, me = -1;
    for (int y = 0; y < b.h; y++) { if ((int)r[y].size() != b.w) return false; for (int x = 0; x < b.w; x++) {
        char c = r[y][x]; int i = y * b.w + x; b.t[i] = c == '#' ? T_WALL : c == '~' || c == 'h' ? T_WATER : c == '=' || c == 'f' ? T_FENCE : c == ',' ? T_ICE : c == 'A' || c == 'B' ? T_GATE : T_FLOOR; b.ch[i] = c == 'a' || c == 'A' ? 1 : c == 'b' || c == 'B' ? 2 : 0;
        if (things) continue; if (c == 'o') { if (s.n >= MAXC) return false; b.bl[s.n] = 1; s.c[s.n++] = (uint8_t)i; } if (strchr("HR@Zhf", c)) L.push_back(i); if (c == 'R' || c == 'Z') red = i; if (c == '@' || c == 'Z') me = i; } }   // Z: you, holding the painted end. h, f: the ladder over water or a fence
    if (!things) { if (!b.index() || L.size() != 5 || me < 0) return false; s.nl = s.held = 1; s.len[0] = 5; s.l[0] = (uint8_t)L[0]; s.p = (uint8_t)me; s.ax[0] = L[1] - L[0] != 1; s.red[0] = red != L[0]; for (int k = 0; k < 5; k++) if (L[k] != s.tile(b, 0, k)) return false; return true; }
    for (const char* q = things; *q;) {
        while (*q == ' ' || *q == ',') q++; if (!*q) break; char k = 0; int n = 0, x = 0, y = 0, g = 0, e = 0; if (sscanf(q, "%c%d %d %d %d %d", &k, &n, &x, &y, &g, &e) < 4) return false; int i = y * b.w + x; const bool down = k == 'V' || k == 'v' || k == 'd';
        if (x < 0 || y < 0 || x >= b.w || y >= b.h) return false;
        if (k == 's' || k == 'w') { const int j = i + (n == 2 ? b.w : 1), bit = (k == 's' ? SAW_X : WELD_X) * n; if (n < 1 || n > 2 || (n == 2 ? y + 1 >= b.h : x + 1 >= b.w) || b.t[i] != T_FLOOR || b.t[j] != T_FLOOR || (b.mk[i] & (n == 2 ? SAW_Y | WELD_Y : SAW_X | WELD_X))) return false; b.mk[i] |= bit; }
        else if (k == 'm') { if (s.p2 != NOBODY) return false; s.p2 = (uint8_t)i; }
        else { if ((down ? y : x) + n > (down ? b.h : b.w)) return false; if (k == 'o' || k == 'd') { if (s.n >= MAXC || n < 1 || n > 3) return false; b.bl[s.n] = (uint8_t)n; b.bax[s.n] = down && n > 1; s.c[s.n++] = (uint8_t)i; }
            else if (strchr("HVhv", k)) { if (s.nl >= MAXL || n < 1 || n > MAXLEN) return false; s.len[s.nl] = (uint8_t)n; s.l[s.nl] = (uint8_t)i; s.ax[s.nl] = down; s.col[s.nl] = s.nl; const bool mine = k == 'H' || k == 'V'; s.red[s.nl] = (uint8_t)(mine ? e : g); if (mine) { s.held = s.nl + 1; me = s.tile(b, s.nl, g); } s.nl++; } else return false; }
        while (*q && *q != ',') q++;
    }
    s.p = (uint8_t)(me < 0 ? 0 : me); return b.index() && me >= 0;
}
static bool load(const Level& L, Board& b, St& s, Goal& g) { if (!parseMap(L.map, b, s, L.things)) return false; g.l = L.gy * b.w + L.gx; g.ax = L.gax; g.len = L.glen; return true; }
static bool solved(const Board&, const St& s, const Goal& g) { for (int a : { s.held - 1, s.held2 - 1 }) if (a >= 0 && s.l[a] == g.l && s.ax[a] == g.ax && s.len[a] == g.len) return true; return false; }

// ---- the solver: breadth first over everything that can be reached. A position is known by a 64 bit fingerprint in which the order of things doesn't count, nor which man is which
struct Solver {
    std::vector<uint64_t> tab; std::vector<St> st; std::vector<int> from; std::vector<uint8_t> mv; std::vector<int> dist; bool full = false; int best[MAXLEN + 1][2][MAXT]; size_t used = 0;   // best: by length, direction, tile
    static uint64_t mix(uint64_t x) { x += 0x9E3779B97F4A7C15ull; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull; x = (x ^ (x >> 27)) * 0x94D049BB133111EBull; return x ^ (x >> 31); }
    static uint64_t man(int p, bool full, uint64_t who) { return mix(1ull << 42 | (uint64_t)p | (uint64_t)full << 8 | who << 9); }
    static uint64_t key(const Board& b, const St& s, int rules = 0) {
        const bool one = rules & R_ONEMAN; uint64_t k = man(s.p, s.held != 0, 0); if (s.p2 != NOBODY) k += man(s.p2, s.held2 != 0, one); for (int i = 0; i < s.nl; i++) k += mix(1ull << 40 | (uint64_t)s.l[i] | (uint64_t)s.ax[i] << 8 | (uint64_t)s.len[i] << 9 | (uint64_t)s.inHand(i) << 13 | (uint64_t)((rules & R_SAMEGRIP) && !s.inHand(i) ? s.drop[i] : 0) << 14 | (uint64_t)((rules & R_ONEONLY) ? i : 0) << 18);
        for (int i = 0; i < s.n; i++) k += mix(1ull << 41 | (uint64_t)s.c[i] | (uint64_t)b.bl[i] << 8 | (uint64_t)b.bax[i] << 10 | (uint64_t)(s.sunk >> i & 1) << 11); return k ? k : 1;
    }
    bool put(const Board& b, const St& s, int f, int m, int d, int rules) {
        uint64_t k = key(b, s, rules); size_t mask = tab.size() - 1, i = k & mask; while (tab[i]) { if (tab[i] == k) return false; i = (i + 1) & mask; } tab[i] = k; st.push_back(s); from.push_back(f); mv.push_back((uint8_t)m); dist.push_back(d);
        if (s.held) { int a = s.held - 1, &e = best[s.len[a]][s.ax[a]][s.l[a]]; if (e < 0) e = (int)st.size() - 1; } if (st.size() * 2 > tab.size()) { std::vector<uint64_t> t(tab.size() * 4, 0); size_t m2 = t.size() - 1; for (uint64_t q : tab) if (q) { size_t j = q & m2; while (t[j]) j = (j + 1) & m2; t[j] = q; } tab.swap(t); } return true;
    }
    // finds the first way to every place a ladder can be held in; stops early at the goal if there is one
    int run(const Board& b, const St& s0, int rules = 0, Goal g = Goal(), size_t cap = 400000) {
        if (tab.size() > 65536) std::vector<uint64_t>(65536, 0).swap(tab); else tab.assign(65536, 0); st.clear(); from.clear(); mv.clear(); dist.clear(); full = false; memset(best, -1, sizeof best); put(b, s0, -1, 0, 0, rules); auto hit = [&]() { return g.l >= 0 ? best[g.len][g.ax][g.l] : -1; }; const int men = s0.p2 == NOBODY || (rules & R_ONEMAN) ? 1 : 2;
        for (size_t i = 0; i < st.size(); i++) { if (hit() >= 0) return hit(); if (st.size() > cap) { full = true; return -1; } St s = st[i]; int d = dist[i]; for (int w = 0; w < men; w++) { if (w) s = s.swapped(); for (int m = 0; m < MV_N; m++) { St o; if (stepSim(b, s, m, o, 0, rules)) put(b, o, (int)i, m, d + 1, rules); } } }
        return hit();
    }
    std::vector<int> path(int i) const { std::vector<int> p; for (; i > 0; i = from[i]) { p.push_back(mv[i]); if (st[i].who != st[from[i]].who) p.push_back(MV_SWAP); } std::reverse(p.begin(), p.end()); return p; }
};
static int stepsIn(const std::vector<int>& p) { int n = 0; for (int m : p) n += m != MV_SWAP; return n; }
static std::string pathText(const std::vector<int>& p) { std::string s; for (int m : p) s += "rdlu+-EQx/"[m]; return s; }   // + - slide, E Q turn, x put down or pick up, / the other man
