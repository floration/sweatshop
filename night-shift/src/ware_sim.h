// ware_sim.h - the warehouse: sokoban whose rules are switches in the board itself (ice, beams and doors), and the solver that searches moves.
// Shared by the game, the tests and the search for boards. One step is worked out tick by tick: everything that slides moves one tile a tick.
#pragma once
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>

namespace ware {
enum { FLOOR, WALL, DOOR }; enum { RIGHT, DOWN, LEFT, UP };
static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 }, MAXT = 120, MAXC = 5, MAXB = 3;

struct Beam { uint8_t from, dir, ch, n, path[12]; };   // from: the wall tile its lamp sits in. It ends at the next wall, where the eye is
struct Board {
    int w = 0, h = 0, nb = 0; uint8_t t[MAXT] = {}, ice[MAXT] = {}, mark[MAXT] = {}, ch[MAXT] = {}; Beam beam[MAXB] = {};   // ch: which beam shuts this door, from 1
    int x(int i) const { return i % w; } int y(int i) const { return i / w; }
    int next(int i, int d) const { int a = i % w + DX[d], b = i / w + DY[d]; return a < 0 || b < 0 || a >= w || b >= h ? -1 : b * w + a; }
    // doorways with ice next to them are icy too; every beam is traced to its wall. False: something is wrong with the board
    bool index() {
        for (int i = 0; i < w * h; i++) if (t[i] == DOOR) { ice[i] = 0; for (int d = 0; d < 4; d++) { int j = next(i, d); if (j < 0) return false; if (t[j] == FLOOR && ice[j]) ice[i] = 1; } }
        for (int k = 0; k < nb; k++) { Beam& b = beam[k]; b.n = 0; if (t[b.from] != WALL) return false; for (int i = next(b.from, b.dir);; i = next(i, b.dir)) { if (i < 0 || t[i] == DOOR) return false; if (t[i] == WALL) break; if (b.n == 12) return false; b.path[b.n++] = (uint8_t)i; } if (!b.n) return false; }
        return true;
    }
};
struct State { uint8_t p = 0, n = 0, c[MAXC] = {}; int at(int i) const { for (int k = 0; k < n; k++) if (c[k] == i) return k; return -1; } };

// what can be taken away, to prove that a board needs it. The first ones forbid a move, the last ones change how things work
enum {
    F_OFF = 1,          // moving a crate that already stands on a mark
    F_AWAY = 2,         // pushing a crate farther from every mark
    F_CRATESTOP = 4,    // a crate sliding until it hits another crate
    F_BRAKE = 8,        // the worker sliding until he hits a crate (not the one he is pushing)
    F_FOLLOW = 16,      // sliding along behind the crate you pushed
    F_WEDGE = 32,       // leaving a crate in a doorway
    F_DOORSTOP = 64,    // a shut door stopping something that slides
    F_CRATEBLOCK = 128, // crates block beams
    F_BODYBLOCK = 256,  // the worker blocks beams
    F_MOVING = 512,     // things that are still sliding block beams
    F_ICE = 1024,       // ice is slippery at all
    F_WALKICE = 2048,   // the worker going onto the ice
    F_LAST = 2048
};
static const char* const FLAG[12] = { "move a crate off its mark", "push one the wrong way first", "stop a crate with a crate", "stop yourself with a crate", "slide along behind a crate", "leave a crate in the doorway", "stop against a shut door", "block a beam with a crate", "block a beam yourself", "break a beam while sliding", "slippery ice", "walk on the ice" };

struct Trace { int why = 0, crate = -1, bad = -1; std::vector<uint8_t> me, it; };   // tile after every tick, starting with where they were. why: 1 wall, 2 crate stuck, 3 door

static bool shut(const Board& b, const State& s, int i, int flags = 0, uint32_t moving = 0) {   // bit 31 of moving: the worker, bit k: crate k
    if (b.t[i] != DOOR || s.p == i || s.at(i) >= 0) return false;   // it never closes on anybody
    for (int k = 0; k < b.nb; k++) if (b.beam[k].ch == b.ch[i]) { bool broken = false; for (int j = 0; j < b.beam[k].n && !broken; j++) { int q = b.beam[k].path[j]; if (s.p == q && !(flags & F_BODYBLOCK) && !((flags & F_MOVING) && (moving >> 31))) broken = true; int c = s.at(q); if (c >= 0 && !(flags & F_CRATEBLOCK) && !((flags & F_MOVING) && (moving >> c & 1))) broken = true; } if (!broken) return true; }
    return false;
}
static int markDist(const Board& b, int i) { int best = 99; for (int j = 0; j < b.w * b.h; j++) if (b.mark[j]) best = std::min(best, abs(b.x(i) - b.x(j)) + abs(b.y(i) - b.y(j))); return best; }
static bool step(const Board& b, const State& s, int d, State& o, int flags = 0, Trace* tr = 0) {
    int q = b.next(s.p, d), k = q < 0 ? -1 : s.at(q); auto no = [&](int why, int at) { if (tr) { tr->why = why; tr->bad = at; } return false; }; if (tr) *tr = Trace(); if (q < 0 || b.t[q] == WALL) return no(1, q); if (shut(b, s, q, flags)) return no(3, q);
    if (k >= 0) { int r = b.next(q, d); if (r < 0 || b.t[r] == WALL || s.at(r) >= 0) return no(2, r); if (shut(b, s, r, flags)) return no(3, r); if ((flags & F_OFF) && b.mark[q]) return false; }
    if (tr) { tr->crate = k; tr->me.push_back(s.p); if (k >= 0) tr->it.push_back(s.c[k]); }
    if (flags & F_WEDGE) for (int c = 0; c < s.n; c++) if (c != k && b.t[s.c[c]] == DOOR) return false;   // doing anything else while a crate stands in a doorway
    o = s; bool me = true, it = k >= 0; const bool slick = !(flags & F_ICE); int meN = 0;
    for (int tick = 0; me || it; tick++) {
        const State w = o; const uint32_t mv = tick ? (me ? 1u << 31 : 0) | (it ? 1u << k : 0) : 0;
        if (it) { int r = b.next(o.c[k], d); bool wall = r < 0 || b.t[r] == WALL, door = !wall && shut(b, w, r, flags, mv); int hit = wall ? -1 : o.at(r); if (tick && (wall || door || hit >= 0)) { it = false; if (hit >= 0 && (flags & F_CRATESTOP)) return false; if (door && (flags & F_DOORSTOP)) return false; } else { o.c[k] = (uint8_t)r; if (!b.ice[r] || !slick) it = false; } }
        if (me) { int r = b.next(o.p, d); bool wall = r < 0 || b.t[r] == WALL, door = !wall && shut(b, w, r, flags, mv); int hit = wall ? -1 : o.at(r); if (tick && (wall || door || hit >= 0)) { me = false; if (hit >= 0 && hit != k && (flags & F_BRAKE)) return false; if (door && (flags & F_DOORSTOP)) return false; } else { o.p = (uint8_t)r; meN++; if ((flags & F_WALKICE) && b.ice[r]) return false; if (!b.ice[r] || !slick) me = false; } }
        if (tr) { if (tr->me.back() != o.p) tr->me.push_back(o.p); if (k >= 0 && tr->it.back() != o.c[k]) tr->it.push_back(o.c[k]); }
    }
    if (k >= 0 && meN > 1 && (flags & F_FOLLOW)) return false; if (k >= 0 && (flags & F_AWAY) && markDist(b, o.c[k]) > markDist(b, s.c[k])) return false; return true;
}
static bool solved(const Board& b, const State& s) { for (int i = 0; i < b.w * b.h; i++) if (b.mark[i] && s.at(i) < 0) return false; return true; }
static uint64_t crateKey(const State& s) { uint8_t c[MAXC]; memcpy(c, s.c, MAXC); std::sort(c, c + s.n); uint64_t k = 0; for (int i = 0; i < s.n; i++) k = k << 7 | c[i]; return k; }
static uint64_t key(const State& s) { return crateKey(s) << 7 | s.p; }

struct Solver {
    struct Node { State s; int from; uint8_t mv; uint16_t d; }; std::vector<Node> q; std::vector<uint64_t> tab; std::vector<int> val; bool full = false;
    bool add(uint64_t k, int v) { size_t m = tab.size() - 1, i = (size_t)(k * 0x9E3779B97F4A7C15ull >> 20) & m; while (tab[i]) { if (tab[i] == k + 1) return false; i = (i + 1) & m; } tab[i] = k + 1; val[i] = v; return true; }
    // breadth first, so the first way found is the shortest. all: don't stop at a solution. Returns the solved node, or -1
    int run(const Board& b, const State& s, int flags, size_t cap, bool all = false) {
        size_t n = 1024; while (n < cap * 2) n <<= 1; if (tab.size() != n) { tab.assign(n, 0); val.assign(n, 0); } else std::fill(tab.begin(), tab.end(), 0); q.clear(); full = false; q.push_back({ s, -1, 0, 0 }); add(key(s), 0); if (!all && solved(b, s)) return 0;
        for (size_t i = 0; i < q.size(); i++) for (int d = 0; d < 4; d++) { State o; if (!step(b, q[i].s, d, o, flags)) continue; if (!add(key(o), (int)q.size())) continue; q.push_back({ o, (int)i, (uint8_t)d, (uint16_t)(q[i].d + 1) }); if (!all && solved(b, o)) return (int)q.size() - 1; if (q.size() >= cap) { full = true; return -1; } }
        return -1;
    }
    std::vector<int> path(int i) const { std::vector<int> p; while (i >= 0 && q[i].from >= 0) { p.push_back(q[i].mv); i = q[i].from; } std::reverse(p.begin(), p.end()); return p; }
};
// walking only: the moves that bring the worker to a tile without touching a crate. Empty if there is no way
static bool walkTo(const Board& b, const State& s, int to, std::vector<int>& out) {
    out.clear(); if (s.p == to) return true; std::vector<int> q(1, s.p), from(b.w * b.h, -1), mv(b.w * b.h, 0); from[s.p] = s.p; const uint64_t ck = crateKey(s);
    for (size_t i = 0; i < q.size(); i++) for (int d = 0; d < 4; d++) { State a = s, o; a.p = (uint8_t)q[i]; if (!step(b, a, d, o) || crateKey(o) != ck || from[o.p] >= 0) continue; from[o.p] = q[i]; mv[o.p] = d; if (o.p == to) { for (int e = to; e != s.p; e = from[e]) out.push_back(mv[e]); std::reverse(out.begin(), out.end()); return true; } q.push_back(o.p); }
    return false;
}

// ---- boards as text: # wall . floor , ice o mark O mark on ice $ crate % crate on ice * crate on a mark @ worker & worker on ice, A B C doors.
// Beams come apart from the map: "A 0 3 right"
static bool parse(const std::vector<std::string>& row, const std::vector<std::string>& beams, Board& b, State& s) {
    b = Board(); s = State(); b.h = (int)row.size(); b.w = b.h ? (int)row[0].size() : 0; if (!b.w || b.w * b.h > MAXT) return false; int me = 0;
    for (int y = 0; y < b.h; y++) { if ((int)row[y].size() != b.w) return false; for (int x = 0; x < b.w; x++) {
        int i = y * b.w + x; char c = row[y][x]; if (c == '#') b.t[i] = WALL; else if (c >= 'A' && c <= 'C') { b.t[i] = DOOR; b.ch[i] = (uint8_t)(c - 'A' + 1); } else if (!strchr(".,oO$%*@&", c)) return false;
        if (strchr(",O%&", c)) b.ice[i] = 1; if (strchr("oO*", c)) b.mark[i] = 1; if (strchr("$%*", c)) { if (s.n == MAXC) return false; s.c[s.n++] = (uint8_t)i; } if (strchr("@&", c)) { s.p = (uint8_t)i; me++; } } }
    for (const std::string& l : beams) { char c = 0, d[16] = ""; int x = 0, y = 0; if (sscanf(l.c_str(), "%c %d %d %15s", &c, &x, &y, d) != 4 || b.nb == MAXB || x < 0 || y < 0 || x >= b.w || y >= b.h) return false; Beam& e = b.beam[b.nb++]; e.from = (uint8_t)(y * b.w + x); e.ch = (uint8_t)(c - 'A' + 1); e.dir = (uint8_t)(d[0] == 'r' ? RIGHT : d[0] == 'd' ? DOWN : d[0] == 'l' ? LEFT : UP); }
    return me == 1 && b.index();
}
static std::string text(const Board& b, const State& s) { std::string o; for (int i = 0; i < b.w * b.h; i++) { if (i && !b.x(i)) o += '\n'; const bool c = s.at(i) >= 0; char k = b.t[i] == WALL ? '#' : b.t[i] == DOOR ? (char)('@' + b.ch[i]) : b.ice[i] ? (c ? '%' : s.p == i ? '&' : b.mark[i] ? 'O' : ',') : c ? (b.mark[i] ? '*' : '$') : s.p == i ? '@' : b.mark[i] ? 'o' : '.'; o += k; } o += '\n'; static const char* const D[4] = { "right", "down", "left", "up" }; for (int k = 0; k < b.nb; k++) { char t[40]; snprintf(t, sizeof t, "beam %c %d %d %s\n", '@' + b.beam[k].ch, b.x(b.beam[k].from), b.y(b.beam[k].from), D[b.beam[k].dir]); o += t; } return o; }
static std::string pathText(const std::vector<int>& p) { std::string s; for (int m : p) s += "RDLU"[m & 3]; return s; }
}
