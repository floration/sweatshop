// forge.cpp - a workbench tool, not part of the game: searches for puzzle layouts with the game's own rules and solver.
// It starts from random boards, mutates them, and keeps changes that make the shortest solution need more separate ideas
// (switching pieces, changing push direction) without adding walking. Boards where the new terrain or piece is not
// needed are thrown away. A person then picks from what it prints and names it.
// build.bat runs it once per line of obj\forge.txt:  <seconds> <target score, 0 = as hard as possible> <mechanic i|o|s> <w> <h> <pin 0|1> <pieces...>
// pieces: eW lamp, tW crystal, fY glass, / \ k p m c s. pin 1 puts the player at the bottom middle (for hub gates).
#include "logic.h"
#include <thread>
#include <mutex>
#include <chrono>
#include <time.h>

struct Spec { int secs, target; std::string mech; int w, h, pin; std::vector<Obj> pieces; std::vector<bool> needsGround; };
struct Eval { bool ok; float score; int len, runs, switches, mechUse; std::string path; };
struct Found { float score; Eval e; Board b; };
static std::mutex g_mx; static std::vector<Found> g_found; static size_t g_evals;
static const size_t CAP = 30000;

// without lilies or shells it must be unsolvable. Ice is a complication, not a tool: on plain ground it must be clearly easier.
static bool essential(const Board& b, char mech, size_t len) {
    static thread_local Board t; t = b;
    for (int i = 0; i < b.w * b.h; i++) {
        if (mech == 'i' && t.terr[i] == T_ICE) t.terr[i] = T_GROUND;
        if (mech == 'o' && t.terr[i] == T_LILY) t.terr[i] = T_WATER;
        if (mech == 's' && t.obj[i].type == O_SHELL) t.obj[i].type = O_CRATE;
    }
    SolveResult r = solve(t, CAP); if (mech == 'i') return (r.found && r.path.size() + 4 <= len) || (!r.found && !r.capped);
    return !r.found && !r.capped;
}
static Eval evaluate(const Board& b, const Spec& s, float beat) {
    Eval e = { false, -1e9f, 0, 0, 0, 0, "" }; if (isSolved(b)) return e;
    SolveResult r = solve(b, CAP); if (!r.found || r.path.size() < 6) return e;
    static thread_local Board t; t = b; int last = -1, lastDir = -1;
    for (char c : r.path) { int d = moveDir(c); MoveFx f = tryMove(t, d);
        if (f.rotated) { if (last != -2 - f.rotCell) { e.switches++; e.runs++; } last = -2 - f.rotCell; lastDir = -1; }
        if (f.pushed) { if (f.objFrom != last) { e.switches++; e.runs++; } else if (d != lastDir) e.runs++; last = f.objTo; lastDir = d;
            if (abs(f.objTo - f.objFrom) != 1 && abs(f.objTo - f.objFrom) != b.w) e.mechUse++; }
        if (f.moved && b.terr[f.to] == T_LILY) e.mechUse++;
    }
    e.len = (int)r.path.size(); e.path = r.path;
    float sc = 4.0f * e.switches + 2.0f * e.runs + 0.6f * tmin(e.mechUse, 8) - 0.12f * e.len - (e.len > 60 ? (e.len - 60) * 0.5f : 0);
    // clean shapes read better: every border between two kinds of terrain costs a little
    int edges = 0; for (int y = 0; y < b.h - 1; y++) for (int x = 0; x < b.w - 1; x++) { int i = b.idx(x, y); edges += (b.terr[i] != b.terr[i + 1]) + (b.terr[i] != b.terr[i + b.w]); }
    if (s.target) sc = -fabsf(sc - s.target);
    sc -= 0.22f * edges;
    if (sc < beat) return e;
    for (char m : s.mech) if (!essential(b, m, r.path.size())) return e;
    if (s.mech.find('s') == std::string::npos && e.mechUse == 0) return e;
    e.ok = true; e.score = sc; return e;
}
static bool okTerr(u8 t) { return t == T_GROUND; }
static int cellIn(const Board& b, u32& rs) { return (1 + rnd32(rs) % (b.w - 2)) + (1 + rnd32(rs) % (b.h - 2)) * b.w; }
static u8 randTerr(const Spec& s, u32& rs) {
    u32 r = rnd32(rs) % 10; if (r < 4) return T_GROUND; if (r < 6) return T_WATER; if (r < 7) return T_WALL;
    char m = s.mech[rnd32(rs) % s.mech.size()]; return m == 'i' ? T_ICE : m == 'o' ? T_LILY : T_GROUND;
}
static bool placeFree(const Board& b, int c) { return okTerr(b.terr[c]) && !b.obj[c].type && c != b.idx(b.px, b.py); }
static void randomBoard(Board& b, const Spec& s, u32& rs) {
    clearBoard(b); b.w = s.w; b.h = s.h; b.pdir = 2;
    for (int y = 1; y < b.h - 1; y++) for (int x = 1; x < b.w - 1; x++) b.terr[b.idx(x, y)] = T_GROUND;
    // a few blobs of terrain
    for (int k = 0; k < 5; k++) { u8 t = randTerr(s, rs); int c = cellIn(b, rs), bw = 1 + rnd32(rs) % 4, bh = 1 + rnd32(rs) % 3; if (t == T_WALL) bw = bh = 1;
        for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) { int cx = c % b.w + x, cy = c / b.w + y; if (cx < b.w - 1 && cy < b.h - 1) b.terr[b.idx(cx, cy)] = t; } }
    if (s.pin) { b.px = b.w / 2; b.py = b.h - 2; b.terr[b.idx(b.px, b.py)] = T_GROUND; }
    else { b.px = -1; for (int k = 0; k < 200; k++) { int c = cellIn(b, rs); if (b.terr[c] == T_GROUND) { b.px = c % b.w; b.py = c / b.w; break; } } if (b.px < 0) { b.px = 1; b.py = 1; b.terr[b.idx(1, 1)] = T_GROUND; } }
    for (Obj o : s.pieces) for (int k = 0; k < 300; k++) { int c = cellIn(b, rs); if (!placeFree(b, c)) continue; if (o.type == O_EMIT) o.ori = rnd32(rs) & 3; if (o.type == O_MIRROR || o.type == O_SPLIT || o.type == O_TURN) o.ori = rnd32(rs) & 1; b.obj[c] = o; break; }
}
static void mutate(Board& b, const Spec& s, u32& rs) {
    int n = 1 + rnd32(rs) % 3;
    for (int k = 0; k < n; k++) {
        int c = cellIn(b, rs), d = cellIn(b, rs); int p = b.idx(b.px, b.py);
        switch (rnd32(rs) % 7) {
        case 0: case 1: if (b.obj[c].type && placeFree(b, d)) { b.obj[d] = b.obj[c]; memset(&b.obj[c], 0, sizeof(Obj)); } else k--; break;   // move a piece
        case 2: case 3: if (!b.obj[c].type && c != p) b.terr[c] = randTerr(s, rs); break;
        case 4: { u8 t = b.obj[c].type; if (t == O_MIRROR || t == O_SPLIT || t == O_TURN) b.obj[c].ori ^= 1; else if (t == O_EMIT) b.obj[c].ori = rnd32(rs) & 3; else k--; } break;
        case 5: if (!s.pin && placeFree(b, c)) { b.px = c % b.w; b.py = c / b.w; } break;
        case 6: if (c != p && d != p) { std::swap(b.terr[c], b.terr[d]); std::swap(b.obj[c], b.obj[d]); } break;
        }
    }
}
static void worker(const Spec& s, u32 rs, std::chrono::steady_clock::time_point end) {
    static thread_local Board b, t; size_t evals = 0; auto now = [] { return std::chrono::steady_clock::now(); };
    while (now() < end) {
        Eval best; best.ok = false; best.score = -1e9f;
        for (int k = 0; k < 4000 && !best.ok && now() < end; k++) { randomBoard(b, s, rs); best = evaluate(b, s, -1e8f); evals++; }
        if (!best.ok) continue;
        int stale = 0; while (stale < 1200 && now() < end) { t = b; mutate(t, s, rs); Eval e = evaluate(t, s, best.score); evals++; if (e.ok && e.score >= best.score) { if (e.score > best.score + 0.05f) stale = 0; else stale++; b = t; best = e; } else stale++; }
        // tidy: anything that can become plain ground (or go away) without making it easier does
        for (int i = 0; i < b.w * b.h; i++) {
            int x = i % b.w, y = i / b.w; if (!x || !y || x == b.w - 1 || y == b.h - 1 || i == b.idx(b.px, b.py)) continue;
            if (b.terr[i] != T_GROUND) { t = b; t.terr[i] = T_GROUND; Eval e = evaluate(t, s, best.score - 0.2f); if (e.ok) { b = t; best = e; } }
            if (movable(b.obj[i].type) && b.obj[i].type != O_SHELL) { t = b; memset(&t.obj[i], 0, sizeof(Obj)); Eval e = evaluate(t, s, best.score - 0.2f); if (e.ok) { b = t; best = e; } }
        }
        std::lock_guard<std::mutex> l(g_mx); Found f = { best.score, best, b }; g_found.push_back(f);
    }
    std::lock_guard<std::mutex> l(g_mx); g_evals += evals;
}
static void print(const Found& f) {
    std::string legend; char next = '1'; const char* C = "0RGYBMCW"; const char* D = "NESW"; printf("score %.1f  len %d  runs %d  switches %d  use %d  %s\n", f.score, f.e.len, f.e.runs, f.e.switches, f.e.mechUse, f.e.path.c_str());
    for (int y = 0; y < f.b.h; y++) { std::string row; for (int x = 0; x < f.b.w; x++) {
            int i = f.b.idx(x, y); const Obj& o = f.b.obj[i]; char c = '~'; u8 t = f.b.terr[i]; c = t == T_GROUND ? '.' : t == T_WALL ? '#' : t == T_ICE ? 'i' : t == T_LILY ? 'o' : '~'; bool onIce = t == T_ICE && o.type;
            char tmp[16] = "";
            switch (o.type) { case O_CRATE: c = 'c'; break; case O_MIRROR: c = o.ori ? '\\' : '/'; break; case O_SPLIT: c = o.ori ? 'K' : 'k'; break; case O_TURN: c = o.ori ? 'M' : 'm'; break; case O_PRISM: c = 'p'; break; case O_SHELL: c = o.ori ? 'S' : 's'; break;
            case O_EMIT: snprintf(tmp, 16, "%c:e%c%c ", next, D[o.ori], C[o.col]); break; case O_TARGET: snprintf(tmp, 16, "%c:t%c ", next, C[o.col]); break; case O_FILTER: snprintf(tmp, 16, "%c:f%c ", next, C[o.col]); break; }
            if (tmp[0]) { legend += tmp; c = next++; }
            if (x == f.b.px && y == f.b.py) c = '@';
            if (onIce) legend += "(a piece starts on ice) ";
            if (c == '\\') row += '\\';
            row += c; }
        printf("    \"%s\",\n", row.c_str()); }
    printf("  legend \"%s\"\n\n", legend.c_str());
}
int main(int argc, char** argv) {
    if (argc < 8) return 1;
    Spec s; s.secs = atoi(argv[1]); s.target = atoi(argv[2]); s.mech = argv[3]; s.w = atoi(argv[4]); s.h = atoi(argv[5]); s.pin = atoi(argv[6]);
    for (int i = 7; i < argc; i++) { const char* a = argv[i]; Obj o = {}; switch (a[0]) { case 'e': o.type = O_EMIT; o.col = colorOf(a[1]); break; case 't': o.type = O_TARGET; o.col = colorOf(a[1]); break; case 'f': o.type = O_FILTER; o.col = colorOf(a[1]); break;
            case 'c': o.type = O_CRATE; break; case '/': o.type = O_MIRROR; break; case 'k': o.type = O_SPLIT; break; case 'm': o.type = O_TURN; break; case 'p': o.type = O_PRISM; break; case 's': o.type = O_SHELL; break; } s.pieces.push_back(o); }
    printf("==== forge"); for (int i = 1; i < argc; i++) printf(" %s", argv[i]); printf("\n");
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(s.secs); std::vector<std::thread> th; int n = tmax(1, (int)std::thread::hardware_concurrency() - 2); u32 seed = (u32)time(0);
    for (int i = 0; i < n; i++) th.emplace_back([&, i] { worker(s, hash2(i, 77, seed) | 1, end); });
    for (auto& t : th) t.join();
    std::sort(g_found.begin(), g_found.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
    printf("%zu boards tried, %zu runs finished\n", g_evals, g_found.size()); for (size_t i = 0; i < g_found.size() && i < 4; i++) print(g_found[i]);
    return 0;
}
