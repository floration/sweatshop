// record.h - how the painting was made: every stroke in order, with the tool, the paint and the settings it was made with, and the time
// in between. Not pictures but what the hand did, a few hundred bytes a second, so the same simulation can paint it all once more
// for a video (video.h). It is saved inside the painting.
#pragma once
#include "base.h"

struct Rec {
    // SET: settings that are different now. TIME: only time went by.
    enum Ev : u8 { SET = 1, BEGIN, MOVE, END, DWELL, RELOAD, WASH, PEEL, PAPER, SCRAPE, TIME, NEV };
    std::vector<u8> log; bool on = false; int support = 0, shape = 0, strokes = 0; double gap = 0; // gap: seconds on the studio clock since the last event
    int off = 0, depth = 0; std::vector<u32> last; int x = 0, y = 0, p = 0; float tilt = 0, dir = 0;
    bool live() const { return on && !off; }
    void start(int sup, int sh) { log.clear(); last.clear(); on = true; support = sup; shape = sh; strokes = 0; gap = 0; x = y = p = 0; }
    // While one of these exists nothing is recorded
    struct Hush { Rec& r; Hush(Rec& q) : r(q) { r.off++; } ~Hush() { r.off--; } Hush(const Hush&) = delete; };

    static void num(std::vector<u8>& o, u64 v) { while (v > 127) { o.push_back((u8)(v | 128)); v >>= 7; } o.push_back((u8)v); }
    static void sig(std::vector<u8>& o, int v) { num(o, (u32)v << 1 ^ (u32)(v >> 31)); }
    void ev(Ev e) { const u64 ms = gap > 0 ? (u64)(gap * 1000) : 0; log.push_back((u8)(e | (ms ? 128 : 0))); if (ms) { num(log, ms); gap -= ms / 1000.0; } }
    // w: all settings as words of 4 bytes. a to b belong to the tool in word 0, so a change of tool sends all of those along.
    void set(const std::vector<u32>& w, int a, int b) {
        const bool all = last.size() != w.size(), tool = all || w[0] != last[0]; std::vector<u8> ch; for (int i = 0; i < (int)w.size(); i++) if (all || w[i] != last[i] || (tool && i >= a && i < b)) ch.push_back((u8)i); if (ch.empty()) return;
        ev(SET); num(log, ch.size()); for (u8 i : ch) { log.push_back(i); for (int k = 0; k < 4; k++) log.push_back((u8)(w[i] >> (k * 8))); } last = w;
    }
    // positions come in as whole steps of 1/128 unit, pressure in 1/4096, times in 1/10000 s
    void begin(int region, int X, int Y, int P) { ev(BEGIN); log.push_back((u8)region); sig(log, X); sig(log, Y); num(log, (u32)P); x = X; y = Y; p = P; strokes++; }
    void move(int X, int Y, int P, int dt) { ev(MOVE); sig(log, X - x); sig(log, Y - y); sig(log, P - p); num(log, (u32)dt); x = X; y = Y; p = P; }
    void end(int P, int idle) { ev(END); sig(log, P - p); num(log, (u32)idle); p = P; }
    void one(Ev e, int v) { ev(e); log.push_back((u8)v); }
    // Everything up to now, the wait since the last stroke too
    std::vector<u8> whole() const { Rec r; r.log = log; r.gap = gap; if (gap >= .001) r.ev(TIME); return std::move(r.log); }

    struct Event { Ev k; double gap; int region, x, y, p, dt, arg; std::vector<std::pair<int, u32>> set; };
    // Reads a log from the start. next is false at the end, or where it is damaged, and then bad is true.
    struct Reader {
        const std::vector<u8>& b; size_t at = 0; bool bad = false; int x = 0, y = 0, p = 0; Reader(const std::vector<u8>& q) : b(q) {}
        u64 num() { u64 v = 0; for (int s = 0; s < 64; s += 7) { if (at >= b.size()) break; const u8 q = b[at++]; v |= (u64)(q & 127) << s; if (!(q & 128)) return v; } bad = true; return 0; }
        int sig() { const u32 v = (u32)num(); return (int)(v >> 1) ^ -(int)(v & 1); }
        int byte() { if (at >= b.size()) { bad = true; return 0; } return b[at++]; }
        bool next(Event& e) {
            if (bad || at >= b.size()) return false; const int q = byte(); e.k = (Ev)(q & 127); e.gap = q & 128 ? num() / 1000.0 : 0; e.arg = 0; e.dt = 0; e.set.clear();
            switch (e.k) {
            case SET: { const u64 n = num(); if (n > 255) { bad = true; break; } for (u64 i = 0; i < n && !bad; i++) { const int k = byte(); u32 v = 0; for (int j = 0; j < 4; j++) v |= (u32)byte() << (j * 8); e.set.push_back({ k, v }); } break; }
            case BEGIN: e.region = byte(); x = sig(); y = sig(); p = (int)num(); bad = bad || e.region > 1; break; case MOVE: x += sig(); y += sig(); p += sig(); e.dt = (int)num(); break; case END: p += sig(); e.dt = (int)num(); break;
            case RELOAD: case WASH: case PAPER: e.arg = byte(); break; case DWELL: case PEEL: case SCRAPE: case TIME: break; default: bad = true; }
            // nothing sensible is further off than this
            if (abs(x) > 1 << 23 || abs(y) > 1 << 23 || p < 0 || p > 8192 || e.dt < 0 || e.gap > 1e10) bad = true; e.x = x; e.y = y; e.p = p; return !bad;
        }
    };
    // True when all of it can be read. Counts the strokes on the way.
    bool check() { Reader r(log); Event e; strokes = 0; while (r.next(e)) strokes += e.k == BEGIN; return !r.bad; }
    // How long a wait is on show: thinking and drying are cut short, a day no more than a few seconds
    static double shown(double g) { return g <= 1 ? g : 1 + .55 * log2(g) * .69314718; }
    double span() const { Reader r(log); Event e; double s = 0; while (r.next(e)) s += shown(e); return s + shown(gap); }
    static double shown(const Event& e) { return tmax(shown(e.gap), e.k == MOVE ? tmin(e.dt, 1000) * 1e-4 : 0.0); }
};
