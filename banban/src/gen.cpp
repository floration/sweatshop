// gen.cpp - runs the board search for a while and lists the best finds. Not part of the game. build.bat builds and runs it only when gen.req exists.
// Arguments: seconds, then the chapters to search (all of them if there are none). 11 to 20 are the remixes of 1 to 10, 21 to 23 chapters 11 to 13 and 24 to 26 their remixes
#include "search.h"
#include <windows.h>
#include <thread>
#include <mutex>
#include <map>
void logf_(const char*, ...) {}
void fatal(const char* f, ...) { puts(f); exit(1); }

static std::vector<int> g_ch; static std::mutex mu; static std::map<std::string, Cand> found[NSPECS]; static volatile bool g_stop = false;
static void worker(int id) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE); Hunter h; h.r = GetTickCount() ^ (777 + id * 9176 + 13); h.stop = &g_stop; for (int i = 0; i < 9; i++) rnd32(h.r); int at = id;
    while (!g_stop) { const int ch = g_ch[at++ % g_ch.size()]; Spec P = SPECS[ch]; P.goal = h.ri(0, 2) == 0; Cand c; if (h.climb(P, 45, c)) { std::lock_guard<std::mutex> g(mu); found[ch][c.text] = c; } }
}
int main(int argc, char** argv) {
    int secs = argc > 1 ? atoi(argv[1]) : 60; for (int i = 2; i < argc; i++) g_ch.push_back(tmax(0, tmin(NSPECS - 1, atoi(argv[i]) - 1))); if (g_ch.empty()) for (int i = 0; i < NSPECS; i++) g_ch.push_back(i); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); std::vector<std::thread> th; for (int i = 0; i < 10; i++) th.emplace_back(worker, i); Sleep(secs * 1000); g_stop = true; for (auto& t : th) t.join();
    FILE* f = fopen("obj/gen.txt", "w"); for (int ch : g_ch) {
        std::vector<Cand> v; for (auto& k : found[ch]) v.push_back(k.second); std::sort(v.begin(), v.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; }); fprintf(f, "== chapter %d: %d boards\n", ch + 1, (int)v.size());
        // the best of each length band, so a chapter can get harder as it goes
        std::map<int, int> band; int w = tmax(4, (SPECS[ch].hi - SPECS[ch].lo) / 9); for (auto& c : v) { int b = c.moves / w; if (band[b]++ >= 5) continue; const Tally& t = c.t; fprintf(f, "%5.1f moves %d pushes %d runs %d in %d out %d turn %d flip %d, into spare: you %d crates %d, pulls %d swaps %d shutters %d climbs %d wraps %d\n  %s\n  %s\n", c.score, c.moves, t.pushes, t.runs, t.swallow, t.spit, t.turns, t.flips, t.into, t.sub, t.pulls, t.swaps, t.gates, t.climbs, t.wraps, c.text.c_str(), c.path.c_str()); }
    } fclose(f); return 0;
}
