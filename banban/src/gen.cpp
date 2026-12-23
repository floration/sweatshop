// gen.cpp - runs the board search for a while and lists the best finds. Not part of the game. build.bat builds and runs it only when gen.req exists.
#include "search.h"
#include <windows.h>
#include <thread>
#include <mutex>
#include <map>
void logf_(const char*, ...) {}
void fatal(const char* f, ...) { puts(f); exit(1); }

static int g_only = -1; static std::mutex mu; static std::map<std::string, Cand> found[7]; static volatile bool g_stop = false;
static void worker(int id) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE); Hunter h; h.r = GetTickCount() ^ (777 + id * 9176 + 13); h.stop = &g_stop; for (int i = 0; i < 9; i++) rnd32(h.r); int ch = id % 7;
    while (!g_stop) { ch = g_only >= 0 ? g_only : (ch + 1) % 7; Spec P = SPECS[ch]; P.goal = h.ri(0, 2) == 0; Cand c; if (h.climb(P, 45, c)) { std::lock_guard<std::mutex> g(mu); found[ch][c.text] = c; } }
}
int main(int argc, char** argv) {
    int secs = argc > 1 ? atoi(argv[1]) : 60; g_only = argc > 2 ? atoi(argv[2]) - 1 : -1; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); std::vector<std::thread> th; for (int i = 0; i < 10; i++) th.emplace_back(worker, i); Sleep(secs * 1000); g_stop = true; for (auto& t : th) t.join();
    FILE* f = fopen("obj/gen.txt", "w"); for (int ch = 0; ch < 7; ch++) {
        std::vector<Cand> v; for (auto& k : found[ch]) v.push_back(k.second); std::sort(v.begin(), v.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; }); fprintf(f, "== chapter %d: %d boards\n", ch + 1, (int)v.size());
        // the best of each length band, so a chapter can get harder as it goes
        std::map<int, int> band; int w = tmax(4, (SPECS[ch].hi - SPECS[ch].lo) / 9); for (auto& c : v) { int b = c.moves / w; if (band[b]++ >= 4) continue; fprintf(f, "%5.1f moves %d pushes %d runs %d in %d out %d turn %d flip %d, into spare: you %d crates %d\n  %s\n  %s\n", c.score, c.moves, c.t.pushes, c.t.runs, c.t.swallow, c.t.spit, c.t.turns, c.t.flips, c.t.into, c.t.sub, c.text.c_str(), c.path.c_str()); }
    } fclose(f); return 0;
}
