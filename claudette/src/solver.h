// solver.h - the shot solver: the build-time tests and the demo bot play the holes with it, using the game's own physics.
// Portable C++ (no Windows), so the physics can be checked anywhere.
#pragma once
#include <thread>
#include <atomic>
#include <functional>
#include "physics.h"

static void parallelFor(int n, const Hole& h0, const std::function<void(int, Hole&)>& fn);
struct Sim { float yaw, pw; Ball b; u32 end; float cost; };
static std::vector<float> distField(const Hole& h) {   // tiles to the cup, rolling only (no climbing walls), teleporters count as one tile
    std::vector<float> d(h.W * h.H, 1e9f); if (h.cupI < 0) return d; std::vector<int> q; d[h.cupJ * h.W + h.cupI] = 0; q.push_back(h.cupJ * h.W + h.cupI);
    auto canRoll = [&](int ai, int aj, int bi, int bj) -> bool {   // can a ball roll from tile a onto tile b?
        const Tile& A = h.at(ai, aj); const Tile& B = h.at(bi, bj); if (!isSolidFloor(A.s) || !isSolidFloor(B.s) || A.s == SU_TALL || B.s == SU_TALL || A.s == SU_BLOCK || B.s == SU_BLOCK) return false;
        int dir = bi > ai ? 2 : bi < ai ? 4 : bj > aj ? 3 : 1; float a0, a1, b0, b1; h.edgeH(A, dir, a0, a1); h.edgeH(B, dir == 2 ? 4 : dir == 4 ? 2 : dir == 3 ? 1 : 3, b0, b1); return b0 - a0 < 0.05f && b1 - a1 < 0.05f; };
    for (size_t k = 0; k < q.size(); k++) { int c = q[k], ci = c % h.W, cj = c / h.W; static const int DI[4] = { 1, -1, 0, 0 }, DJ[4] = { 0, 0, 1, -1 };
        for (int e = 0; e < 4; e++) { int ai = ci + DI[e], aj = cj + DJ[e]; if (ai < 0 || aj < 0 || ai >= h.W || aj >= h.H) continue; int a = aj * h.W + ai; if (d[a] <= d[c] + 1) continue; if (!canRoll(ai, aj, ci, cj)) continue; d[a] = d[c] + 1; q.push_back(a); }
        for (auto& o : h.obj) if (o.t == O_TELE && (int)floorf(o.x1) == ci && (int)floorf(o.z1) == cj) { int a = (int)floorf(o.z) * h.W + (int)floorf(o.x); if (d[a] > d[c] + 1) { d[a] = d[c] + 1; q.push_back(a); } } }
    return d;
}
static float costOf(const Hole& h, const std::vector<float>& df, const Ball& b) {
    if (b.result == 1) return -1; if (b.result >= 2) return 1000;
    float e = sqrtf((b.x - h.cupX) * (b.x - h.cupX) + (b.z - h.cupZ) * (b.z - h.cupZ)); int i = (int)floorf(b.x), j = (int)floorf(b.z);
    float t = (i >= 0 && j >= 0 && i < h.W && j < h.H) ? df[j * h.W + i] : 1e9f; if (t > 1e8f) t = 40 + e;
    return t + 0.35f * e;
}
static Ball simulate(Hole& h, Ball b, float yaw, float pw, u32 s0, u32& end, int maxSteps = 480 * 45) {
    h.ev = 0; Hole::hit(b, yaw, Hole::puttSpeed(pw)); u32 s = s0; for (int k = 0; k < maxSteps && b.moving; k++) { h.step(b, s * STEP); s++; } end = s; return b;
}
static Sim search(const Hole& h0, const std::vector<float>& df, const Ball& start, u32 s0, int NA, int NP, int* holed = 0, std::vector<Sim>* all = 0) {
    std::vector<Sim> res(NA * NP);
    parallelFor(NA, h0, [&](int a, Hole& h) { for (int k = 0; k < NP; k++) { Sim& s = res[a * NP + k]; s.yaw = a * 2 * PI / NA; s.pw = 0.05f + 0.95f * k / (NP - 1); s.b = simulate(h, start, s.yaw, s.pw, s0, s.end); s.cost = costOf(h, df, s.b); } });
    if (holed) { int c = 0; for (auto& s : res) if (s.b.result == 1) c++; *holed = c; }
    std::vector<Sim> sorted = res; std::sort(sorted.begin(), sorted.end(), [](const Sim& a, const Sim& b) { return a.cost < b.cost; });
    int R = tmin(8, (int)sorted.size()); std::vector<Sim> ref(R * 25); float dA = 2 * PI / NA, dP = 0.95f / (NP - 1);
    parallelFor(R, h0, [&](int r, Hole& h) { for (int k = 0; k < 25; k++) { Sim& s = ref[r * 25 + k]; s.yaw = sorted[r].yaw + ((k % 5) - 2) * 0.2f * dA; s.pw = clampf(sorted[r].pw + ((k / 5) - 2) * 0.2f * dP, 0.02f, 1); s.b = simulate(h, start, s.yaw, s.pw, s0, s.end); s.cost = costOf(h, df, s.b); } });
    Sim best = sorted[0]; for (auto& s : ref) if (s.cost < best.cost) best = s;
    // prefer a holed shot that is not on a knife edge: among holed shots, the one whose neighbours also hole
    if (all) { *all = res; all->insert(all->end(), ref.begin(), ref.end()); }
    return best;
}
static void parallelFor(int n, const Hole& h0, const std::function<void(int, Hole&)>& fn) {
    int T = tmax(1, tmin((int)std::thread::hardware_concurrency(), 32)); std::atomic<int> next(0); std::vector<std::thread> th;
    auto work = [&]() { Hole h = h0; h.ev = 0; while (true) { int i = next++; if (i >= n) break; fn(i, h); } };
    for (int t = 1; t < T; t++) th.emplace_back(work); work(); for (auto& t : th) t.join();
}


// ------------------------------------------------------------------ ghosts
// A round is fully determined by the clock and the shots, so a ghost is just the list of what the player did and when:
// putts (yaw, power) and the ball being put back down after water or out of bounds. Replayed step by step on the same
// hole it lands exactly where the real ball did.
struct GhostShot { u32 step; u8 kind; float a, b; };   // kind 0: a putt, a = yaw, b = power; kind 1: the ball put down at (a, b)
struct GhostRun {
    Ball b; size_t i = 0; bool on = false;
    void start(const Hole& h) { h.place(b, h.teeX, h.teeZ); i = 0; on = true; }
    // call once per physics step, before or after the real ball: it never touches the hole's events
    void step(Hole& h, const std::vector<GhostShot>& s, u32 st) {
        if (!on) return;
        while (i < s.size() && s[i].step <= st) { const GhostShot& g = s[i++]; if (g.kind) h.place(b, g.a, g.b); else Hole::hit(b, g.a, Hole::puttSpeed(g.b)); }
        std::vector<Ev>* ev = h.ev; h.ev = 0; h.step(b, st * STEP); h.ev = ev;
    }
    bool finished(const std::vector<GhostShot>& s) const { return i >= s.size() && !b.moving; }
};
