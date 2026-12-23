// selftest.h - --selftest: the bot plays every board with the same controls a player has. Any board it can't finish fails the build.
// Boards don't depend on each other, so a few threads share them out.
#pragma once
#include "surface.h"
#include <thread>
#include <atomic>

static void dumpSim(Sim& w, FILE* f) {
    std::vector<std::string> g(w.D); for (int z = 0; z < w.D; z++) { g[z] = w.def->map[z]; g[z].resize(w.W, ' '); } for (auto& r : g) for (char& c : r) if (c == '.' || c == 'S') c = ' ';
    std::vector<int> n((size_t)w.W * w.D, 0); for (auto& a : w.p) if (a.state == 1) { int x = ifloor(a.p.x), z = ifloor(a.p.z); if (w.in(x, z)) n[z * w.W + x]++; } for (int z = 0; z < w.D; z++) { for (int x = 0; x < w.W; x++) if (n[z * w.W + x] > 2) g[z][x] = n[z * w.W + x] > 15 ? '@' : '*'; fprintf(f, "        %s\n", g[z].c_str()); }
    for (auto& c : w.comps) if (c.n > 8) fprintf(f, "        blob n=%d mask=%d %s at tile %.1f,%.1f y=%.2f v=%.1f,%.1f\n", c.n, c.mask, c.solid ? "ice" : "liquid", c.c.x - 0.5f, c.c.z - 0.5f, c.c.y, c.v.x, c.v.z);
}
static bool testRest(std::string& out) {   // a blob left alone must sit still, in one piece
    Sim w; LevelDef flat = { "flat", "", 200, 0.5f, 1, { "........", "........", "........", "...S....", "........", "........", "........" }, {}, "" }; w.load(flat); for (int i = 0; i < 480; i++) w.step(); float x0 = 99, x1 = -99, y1 = -99, sp = 0; for (auto& a : w.p) { x0 = tmin(x0, a.p.x); x1 = tmax(x1, a.p.x); y1 = tmax(y1, a.p.y); sp += len(a.v); }
    char b[200]; snprintf(b, sizeof b, "at rest: %d blobs, %.2f wide, %.2f high, jitter %.3f\n", (int)w.comps.size(), x1 - x0, y1, sp / w.total); out = b; return w.comps.size() == 1 && sp / w.total < 0.1f;
}
static bool testBoard(int i, std::string& out) {   // on failure, a picture of the board every second goes to obj\traceNN.txt
    auto& L = levels(); Sim w; w.load(L[i]); Bot b; b.start(L[i].bot); int steps = 0, splits = 0, joins = 0; std::string log; bool sane = true;
    for (; steps < 120 * 75 && !w.won && !w.failed; steps++) { b.drive(w, Sim::DT); w.step(); for (auto& e : w.ev) { if (e.type == E_SPLIT) splits++; if (e.type == E_JOIN) joins++; if (e.type != E_SPLIT && e.type != E_JOIN && (e.type != E_LOST || e.a % 16 == 1)) { static const char* N[] = { "split","join","mix","dye","wash","freeze","thaw","door","pad","goal","lost","win","fail","tick","warp","crumble","spring","land" }; if (e.type == E_LAND || e.type == E_TICK || e.type == E_CRUMBLE) continue; char t[48]; snprintf(t, sizeof t, " %.1f:%s%d", w.time, N[e.type], e.a); if (log.size() < 300) log += t; } } w.ev.clear(); if (w.live + w.lost + w.taken != w.total) sane = false; if (!b.op && steps > 120 * 40) break; }
    // keep going after the win, drawing included: every drop a basin took has to end up in a basin
    int stray = 0; if (w.won) { static thread_local Surface sf; for (int k = 0; k < 300; k++) { w.wantX = w.wantZ = 0; w.step(); w.ev.clear(); for (auto& a : w.p) if (!(fabsf(a.p.x) < 100 && fabsf(a.p.y) < 100 && fabsf(a.p.z) < 100)) stray = 9999; if (stray) break; if (k % 2 == 0) sf.build(w, 0.5f); } if (!stray) for (auto& a : w.p) if (a.state == 2) { float d = 99; for (auto& g : w.goals) d = tmin(d, hypotf(g.c.x - a.p.x, g.c.z - a.p.z)); stray += !(d < 1); } }
    if (stray) { char s[80]; snprintf(s, sizeof s, " %d CAPTURED DROPS WENT ASTRAY", stray); log += s; sane = false; }
    char t[600]; bool ok = w.won && sane; snprintf(t, sizeof t, "%s %2d %-14s %5.1fs (par %4.1f)  delivered %3.0f%%  lost %d  splits %d joins %d%s |%s\n", ok ? "ok  " : "FAIL", i + 1, L[i].name, w.time, L[i].par, w.delivered() * 100, w.lost, splits, joins, sane ? "" : "  PARTICLES MISCOUNTED", log.c_str()); out = t;
    if (!ok || (i >= NLV && w.lost > w.total * 0.05f)) { snprintf(t, sizeof t, "obj\\trace%02d.txt", i + 1); FILE* f = fopen(t, "w"); if (f) { Sim v; v.load(L[i]); Bot c; c.start(L[i].bot); for (int k = 1; k < steps && k < 120 * 45; k++) { c.drive(v, Sim::DT); v.step(); v.ev.clear(); if (k % 120 == 0) { fprintf(f, "    t=%d op %c %.1f,%.1f\n", k / 120, c.op ? c.op : '-', c.a[0], c.a[1]); dumpSim(v, f); } } fclose(f); } } return ok;
}
static int runSelftest(const char* path) {
    int n = (int)levels().size() + 1; std::vector<std::string> out(n); std::vector<char> ok(n, 0); std::atomic<int> next(0); maskColor(0); int nt = clampi((int)std::thread::hardware_concurrency() / 2, 1, 6); std::vector<std::thread> th;
    for (int k = 0; k < nt; k++) th.emplace_back([&]() { for (int i; (i = next++) < n;) ok[i] = i ? testBoard(i - 1, out[i]) : testRest(out[i]); }); for (auto& x : th) x.join();
    FILE* f = fopen(path, "w"); if (!f) return 2; int bad = 0; if (n != NALL + 1) { fprintf(f, "%d boards, expected %d\n", n - 1, NALL); bad++; } for (int i = 0; i < n; i++) { fputs(out[i].c_str(), f); bad += !ok[i]; } fprintf(f, bad ? "%d TESTS FAILED\n" : "SELFTEST OK\n", bad); fclose(f); return bad ? 1 : 0;
}
