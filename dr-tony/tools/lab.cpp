// Level lab: builds every level ten ways, has the solver play them, keeps the best seed. Writes src\levelseeds.inc and test_results\levels.txt.
#include "../src/base.h"
#include "../src/world.h"
#include "../src/leveldata.h"
#include "../src/levels.h"
#include "../src/solver.h"
#include <thread>
#include <atomic>
#include <mutex>
int main(int argc, char** argv) {
    CreateDirectoryA("test_results", 0); g_logf = fopen("test_results/levels.txt", "w"); const int TAKES = 10; std::string only = argc > 1 ? argv[1] : ""; bool verify = only == "verify", deep = argc > 2; if (verify || only == "all") only = ""; DWORD t0 = GetTickCount();   // lab a1,a2 = search only those; lab verify = replay the picks
    g_noFix = true; std::vector<StickFix> fixes; std::vector<int> seed(NLEV, 1); std::vector<std::string> rep(NLEV); std::atomic<int> next{ 0 }, bad{ 0 }; std::atomic<int> tried{ 0 }, thrown{ 0 }, sticks{ 0 }; std::mutex mu;
    if (FILE* f = fopen("src/levelseeds.inc", "r")) { for (int i = 0; i < NLEV; i++) if (fscanf(f, " %d,", &seed[i]) != 1) seed[i] = 1; fclose(f); }
    auto work = [&] { for (;;) { int i = next++; if (i >= NLEV) return; if (!only.empty() && (',' + only + ',').find(',' + std::string(LEVELS[i].id) + ',') == std::string::npos) continue; float best = -1e9f; Marks bm; int bs = 0, pass = 0; std::string fails;
        if (verify) { Level L = buildLevel(i, seed[i]); Marks m = judge(L, 70000); tried++; { std::lock_guard<std::mutex> l(mu); fixes.insert(fixes.end(), m.fix.begin(), m.fix.end()); } bool good = m.exit && m.sec; sticks += m.stick; if (!good) bad++; char b[200]; snprintf(b, sizeof b, "%-4s %s seed %d: %d s, stickers %d/%d", LEVELS[i].id, good ? "ok  " : "FAIL", seed[i], m.frames / 60, m.stick, (int)L.stick.size()); std::lock_guard<std::mutex> l(mu); if (!good || m.stick < (int)L.stick.size()) rep[i] = b; continue; }
        for (int s = 1; s <= TAKES * 3 && (s <= TAKES || !bs) && !(s > 5 && !pass && !deep); s++) { Level L = buildLevel(i, s); Marks m = judge(L, LEVELS[i].style == 'A' ? 70000 : 30000); tried++; bool good = m.exit && m.sec; if (!good) { thrown++; char b[96]; snprintf(b, sizeof b, " [%d: %s at %d,%d of %d]", s, m.exit ? "chick" : "exit", m.bx / 16, m.by / 16, L.w.g->w); if (fails.size() < 400) fails += b; continue; } pass++; if (m.score > best) { best = m.score; bm = m; bs = s; } if (LEVELS[i].style == 'B') break; }
        char b[256]; snprintf(b, sizeof b, "%-4s %-26s %s pick %2d of %d good, score %5.1f, %2d s, stickers %d/3, %d nodes", LEVELS[i].id, LEVELS[i].name, bs ? "ok  " : "FAIL", bs, pass, best, bm.frames / 60, bm.stick, bm.nodes); if (!bs) bad++; else { seed[i] = bs; sticks += bm.stick; } std::lock_guard<std::mutex> l(mu); rep[i] = std::string(b) + fails; } };
    std::vector<std::thread> th; int n = tclamp((int)std::thread::hardware_concurrency() * 3 / 4, 1, 14); for (int i = 0; i < n; i++) th.emplace_back(work); for (auto& t : th) t.join();
    for (auto& s : rep) if (!s.empty()) { LOG("%s", s.c_str()); printf("%s\n", s.substr(0, 230).c_str()); } char b[200]; snprintf(b, sizeof b, "%d levels, %d builds played, %d thrown out, %d levels without a good build, %d stickers proven, %d s", NLEV, (int)tried, (int)thrown, (int)bad, (int)sticks, (int)((GetTickCount() - t0) / 1000)); LOG("%s", b); printf("%s\n", b);
    if (verify) if (FILE* f = fopen("src/stickfix.inc", "w")) { fprintf(f, "static const StickFix STICKFIX[] = { { -1, 0, 0, 0 },\n"); std::sort(fixes.begin(), fixes.end(), [](const StickFix& a, const StickFix& b) { return a.lev * 4 + a.i < b.lev * 4 + b.i; }); for (auto& q : fixes) fprintf(f, "{ %d, %d, %d, %d },\n", q.lev, q.i, q.x, q.y); fprintf(f, "};\n"); fclose(f); }
    if (FILE* f = fopen("src/levelseeds.inc", "w")) { for (int i = 0; i < NLEV; i++) fprintf(f, "%d,%s", seed[i], i % 20 == 19 ? "\n" : " "); fclose(f); } return 0;
}
