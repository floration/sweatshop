// forge.cpp - a workbench tool, not part of the game: searches for puzzle layouts with the game's own rules and solver.
// It starts from random boards, mutates them, and keeps changes that bring the shortest solution closer to a wanted difficulty,
// measured in separate ideas (switching pieces, changing push direction) rather than walking. A board only counts if every mechanic
// its job names is really needed: take it away and the puzzle must become unsolvable, or for ice and dark crystals clearly easier.
//   forge search <seconds per job>   work through src\jobs.txt; results go to src\forged.txt. Jobs with a good result there are skipped.
//   forge emit                       merge forged.txt with handmade.h, sort every region by difficulty, name them: src\puzzles.h
// build.bat runs a search instead of a build when obj\forge.txt exists (its first word is the seconds per job).
#include "handmade.h"
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <time.h>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

static const int NREG = 11, WANT[NREG] = { 15, 12, 15, 12, 15, 12, 15, 12, 15, 12, 15 };
struct Job { std::string id, mech; int region, target, w, h, pin; std::vector<Obj> pieces; std::string text; };
struct Eval { bool ok; bool full = false; float score, diff; int len; std::string path; };
static const size_t CAP = 40000;

static bool has(const Job& s, char m) { return s.mech.find(m) != std::string::npos; }

static bool essential(const Board& b, char mech, size_t len) {
    static thread_local Board t; t = b; bool easier = mech == 'i' || mech == 'd'; int n = b.w * b.h;
    for (int i = 0; i < n; i++) {
        Obj& o = t.obj[i]; u8& e = t.terr[i];
        switch (mech) {
        case 'i': if (e == T_ICE) e = T_GROUND; break;
        case 'o': if (e == T_LILY) e = T_WATER; break;
        case 'l': if (e == T_SLUICE) e = T_WALL; break;
        case 's': if (o.type == O_SHELL) o.type = O_CRATE; break;
        case 'w': if (o.type == O_TOW) o.type = O_MIRROR; break;
        case 'q': if (o.type == O_OPAL) o.type = O_CRATE; break;
        case 'p': if (o.type == O_PRISM) o.type = O_CRATE; break;
        case 'k': if (o.type == O_SPLIT) o.type = O_MIRROR; break;
        case 'f': if (o.type == O_FILTER) o.col = 7; break;
        case 'c': if (o.type == O_CRATE) memset(&o, 0, sizeof o); break;
        case 'm': if (o.type == O_TURN) { memset(&o, 0, sizeof o); e = T_WALL; } break;
        case 'd': if (o.type == O_TARGET && !o.col) memset(&o, 0, sizeof o); break;
        }
    }
    SolveResult r = solve(t, CAP); if (easier && r.found) return r.path.size() + 4 <= len;
    if (r.found || r.capped) return false;
    if (mech == 'l') {   // and the sluice has to be in the way, not just a door you hold for nothing
        t = b; for (int i = 0; i < n; i++) if (t.terr[i] == T_SLUICE) t.terr[i] = T_GROUND;
        r = solve(t, CAP); return !r.found || r.path.size() + 3 <= len;
    }
    return true;
}
static float difficulty(const Board& b, const std::string& path, int* slides = 0, int* lilies = 0) {
    static thread_local Board t; t = b; int last = -1, lastDir = -1, runs = 0, switches = 0, use = 0, sl = 0, li = 0;
    for (char c : path) { int d = moveDir(c); MoveFx f = tryMove(t, d);
        if (f.rotated) { if (last != -2 - f.rotCell) { switches++; runs++; } last = -2 - f.rotCell; lastDir = -1; }
        if (f.pushed) { if (f.objFrom != last) { switches++; runs++; } else if (d != lastDir) runs++; last = f.objTo; lastDir = d;
            if (!f.sank && abs(f.objTo - f.objFrom) != 1 && abs(f.objTo - f.objFrom) != b.w) { use++; sl++; } }
        else if (f.towed) { if (f.towFrom != last) { switches++; runs++; } else if (d != lastDir) runs++; last = f.towTo; lastDir = d; }
        if (f.moved && b.terr[f.to] == T_LILY) { use++; li++; }
    }
    if (slides) *slides = sl; if (lilies) *lilies = li; float n = (float)path.size();
    return 4.0f * switches + 2.0f * runs + 0.6f * tmin(use, 8) - 0.12f * n - (n > 60 ? (n - 60) * 0.5f : 0);
}
static Eval evaluate(const Board& b, const Job& s, float beat) {
    Eval e; e.ok = false; e.score = -1e9f; e.diff = 0; e.len = 0; if (isSolved(b)) return e;
    SolveResult r = solve(b, beat < -1e7f ? 6000 : CAP); if (!r.found || r.path.size() < 6) return e;
    int slides, lilies; float df = difficulty(b, r.path, &slides, &lilies); e.len = (int)r.path.size(); e.path = r.path; e.diff = df;
    // clean shapes read better: every border between two kinds of terrain costs a little
    int edges = 0; for (int y = 0; y < b.h - 1; y++) for (int x = 0; x < b.w - 1; x++) { int i = b.idx(x, y); edges += (b.terr[i] != b.terr[i + 1]) + (b.terr[i] != b.terr[i + b.w]); }
    int plates = 0; for (int i = 0; i < b.w * b.h; i++) plates += b.terr[i] == T_PLATE;
    float sc = (df < s.target ? 1.0f : 0.5f) * (s.target - df); sc = -fabsf(sc) - 0.22f * edges - tmax(0, plates - 2) * 1.5f;
    // a mechanic that does not matter yet costs a lot rather than ruling the board out, so the search can climb towards one that does
    if (sc < beat) return e; e.full = true;
    if (has(s, 'i') && !slides) { sc -= 8; e.full = false; } if (has(s, 'o') && !lilies) { sc -= 8; e.full = false; }
    for (char m : s.mech) if (m != '-' && sc >= beat && !essential(b, m, r.path.size())) { sc -= 25; e.full = false; }
    if (sc < beat) return e; e.ok = true; e.score = sc; return e;
}
static int cellIn(const Board& b, u32& rs) { return (1 + rnd32(rs) % (b.w - 2)) + (1 + rnd32(rs) % (b.h - 2)) * b.w; }
static u8 randTerr(const Job& s, u32& rs) {
    u32 r = rnd32(rs) % 10; if (r < 4) return T_GROUND; if (r < 6) return T_WATER; if (r < 7) return T_WALL;
    char m = s.mech[rnd32(rs) % s.mech.size()]; return m == 'i' ? T_ICE : m == 'o' ? T_LILY : m == 'l' ? (rnd32(rs) & 1 ? T_PLATE : T_SLUICE) : m == 'c' ? T_WATER : T_GROUND;
}
static bool placeFree(const Board& b, int c) { return b.terr[c] == T_GROUND && !b.obj[c].type && c != b.idx(b.px, b.py); }
static bool flips(u8 t) { return t == O_MIRROR || t == O_SPLIT || t == O_TURN || t == O_TOW; }
static bool randomBoard(Board& b, const Job& s, u32& rs) {
    b.w = s.w; b.h = s.h; b.pdir = 2; b.n = 0; b.zone = 0; memset(b.terr, 0, (size_t)(b.w * b.h)); memset(b.obj, 0, (size_t)(b.w * b.h) * sizeof(Obj));
    for (int y = 1; y < b.h - 1; y++) for (int x = 1; x < b.w - 1; x++) b.terr[b.idx(x, y)] = T_GROUND;
    // a few blobs of terrain
    for (int k = 0; k < 5; k++) { u8 t = randTerr(s, rs); int c = cellIn(b, rs), bw = 1 + rnd32(rs) % 4, bh = 1 + rnd32(rs) % 3; if (t == T_WALL || t == T_PLATE || t == T_SLUICE) bw = bh = 1;
        for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) { int cx = c % b.w + x, cy = c / b.w + y; if (cx < b.w - 1 && cy < b.h - 1) b.terr[b.idx(cx, cy)] = t; } }
    if (s.pin) { b.px = b.w / 2; b.py = b.h - 2; b.terr[b.idx(b.px, b.py)] = T_GROUND; }
    else { b.px = -1; for (int k = 0; k < 200; k++) { int c = cellIn(b, rs); if (b.terr[c] == T_GROUND) { b.px = c % b.w; b.py = c / b.w; break; } } if (b.px < 0) { b.px = 1; b.py = 1; b.terr[b.idx(1, 1)] = T_GROUND; } }
    for (Obj o : s.pieces) for (int k = 0; k < 300 && o.type != O_TARGET; k++) { int c = cellIn(b, rs); if (!placeFree(b, c)) continue; if (o.type == O_EMIT) o.ori = rnd32(rs) & 3; if (flips(o.type)) o.ori = rnd32(rs) & 1; b.obj[c] = o; break; }
    // wander about pushing things, then put the crystals where light of the right colour has ended up: solvable almost by construction
    static thread_local Board t; static thread_local Trace tr; t = b; static thread_local std::vector<u8> trod; trod.assign(b.w * b.h, 0); int steps = 20 + rnd32(rs) % 160, d = 0;
    for (int k = 0; k < steps; k++) { if (rnd32(rs) % 5 < 2) d = rnd32(rs) & 3; MoveFx f = tryMove(t, d); if (f.moved) { trod[f.to] = 1; if (f.pushed) trod[f.objTo] = 1; } else d = rnd32(rs) & 3; }
    traceLight(t, tr, false);
    for (Obj o : s.pieces) if (o.type == O_TARGET) { bool put = false; for (int k = 0; k < 150 && !put; k++) { int c = cellIn(b, rs); if (!placeFree(b, c) || t.obj[c].type || t.terr[c] != T_GROUND || trod[c] || (o.col ? tr.pass[c] != o.col : tr.pass[c] != 0)) continue; b.obj[c] = t.obj[c] = o; traceLight(t, tr, false); put = true; }
        if (!put) return false; }
    return isSolved(t);
}
static void mutate(Board& b, const Job& s, u32& rs) {
    int n = 1 + rnd32(rs) % 3;
    for (int k = 0; k < n; k++) {
        int c = cellIn(b, rs), d = cellIn(b, rs); int p = b.idx(b.px, b.py);
        switch (rnd32(rs) % 7) {
        case 0: case 1: if (b.obj[c].type && placeFree(b, d)) { b.obj[d] = b.obj[c]; memset(&b.obj[c], 0, sizeof(Obj)); } else k--; break;   // move a piece
        case 2: case 3: if (!b.obj[c].type && c != p) b.terr[c] = randTerr(s, rs); break;
        case 4: { u8 t = b.obj[c].type; if (flips(t)) b.obj[c].ori ^= 1; else if (t == O_EMIT) b.obj[c].ori = rnd32(rs) & 3; else k--; } break;
        case 5: if (!s.pin && placeFree(b, c)) { b.px = c % b.w; b.py = c / b.w; } break;
        case 6: if (c != p && d != p) { std::swap(b.terr[c], b.terr[d]); std::swap(b.obj[c], b.obj[d]); } break;
        }
    }
}
// every piece the job asked for that is still there must be on plain ground: the map format cannot say otherwise
static void toRows(const Board& b, std::string& legend, std::vector<std::string>& rows) {
    char next = '1'; const char* C = "0RGYBMCW"; const char* D = "NESW"; legend.clear(); rows.clear();
    for (int y = 0; y < b.h; y++) { std::string row; for (int x = 0; x < b.w; x++) {
        int i = b.idx(x, y); const Obj& o = b.obj[i]; char c = "~.#?tio_="[b.terr[i]], tmp[16] = "";
        switch (o.type) { case O_CRATE: c = 'c'; break; case O_MIRROR: c = o.ori ? '\\' : '/'; break; case O_SPLIT: c = o.ori ? 'K' : 'k'; break; case O_TURN: c = o.ori ? 'M' : 'm'; break;
        case O_TOW: c = o.ori ? 'J' : 'j'; break; case O_PRISM: c = 'p'; break; case O_OPAL: c = 'q'; break; case O_SHELL: c = o.ori ? 'S' : 's'; break;
        case O_EMIT: snprintf(tmp, 16, "%c:e%c%c", next, D[o.ori], C[o.col]); break; case O_TARGET: snprintf(tmp, 16, "%c:t%c", next, C[o.col]); break; case O_FILTER: snprintf(tmp, 16, "%c:f%c", next, C[o.col]); break; }
        if (tmp[0]) { if (!legend.empty()) legend += ' '; legend += tmp; c = next++; }
        if (x == b.px && y == b.py) c = '@';
        row += c; }
        rows.push_back(row); }
}

static std::mutex g_mx; static std::atomic<size_t> g_evals;
static void search(const Job& s, int secs, u32 rs) {
    static thread_local Board b, t, keep; Eval top; top.ok = false; top.score = -1e9f; int runs = 0; auto now = [] { return std::chrono::steady_clock::now(); };
    auto end = now() + std::chrono::seconds(secs);
    while (now() < end) {
        Eval best; best.ok = false; best.score = -1e9f;
        // the best of a few starts, then climb from there
        int good = 0; for (int k = 0; k < 400000 && good < 12 && now() < end; k++) { if (!randomBoard(t, s, rs)) continue; Eval e = evaluate(t, s, -1e8f); g_evals++; if (!e.ok) continue; good++; if (!best.ok || e.score > best.score) { best = e; b = t; } }
        if (!best.ok) continue;
        int stale = 0; while (stale < 1500 && now() < end) { t = b; mutate(t, s, rs); Eval e = evaluate(t, s, best.score); g_evals++; if (e.ok && e.score >= best.score) { if (e.score > best.score + 0.05f) stale = 0; else stale++; b = t; best = e; } else stale++; }
        // tidy: anything that can become plain ground (or go away) without making it easier does
        for (int i = 0; i < b.w * b.h; i++) {
            int x = i % b.w, y = i / b.w; if (!x || !y || x == b.w - 1 || y == b.h - 1 || i == b.idx(b.px, b.py)) continue;
            if (b.terr[i] != T_GROUND) { t = b; t.terr[i] = T_GROUND; Eval e = evaluate(t, s, best.score - 0.2f); if (e.ok) { b = t; best = e; } }
            if (movable(b.obj[i].type) && b.obj[i].type != O_SHELL) { t = b; memset(&t.obj[i], 0, sizeof(Obj)); Eval e = evaluate(t, s, best.score - 0.2f); if (e.ok) { b = t; best = e; } }
        }
        runs++; if (best.full && best.score > top.score) { top = best; keep = b; }
    }
    std::lock_guard<std::mutex> l(g_mx);
    if (!top.ok) { printf("%-7s NOTHING FOUND  (%s)\n", s.id.c_str(), s.text.c_str()); return; }
    std::string legend; std::vector<std::string> rows; toRows(keep, legend, rows);
    printf("%-7s wanted %2d got %4.1f  %2d moves  score %5.1f  %d runs\n", s.id.c_str(), s.target, top.diff, top.len, top.score, runs);
    FILE* f = fopen("src\\forged.txt", "a"); if (!f) return; fprintf(f, "@ %s %d %d %.1f %s\n%s\n", s.id.c_str(), s.region, (int)rows.size(), top.diff, top.path.c_str(), legend.c_str()); for (auto& r : rows) fprintf(f, "%s\n", r.c_str()); fclose(f);
}

struct Rec { std::string id, legend, name; int region; char key; float diff; int pin; std::vector<std::string> rows; };
static std::vector<Rec> readForged() {
    std::vector<Rec> v; FILE* f = fopen("src\\forged.txt", "r"); char line[512]; if (!f) return v;
    auto get = [&] { if (!fgets(line, sizeof line, f)) return false; line[strcspn(line, "\r\n")] = 0; return true; };
    while (get()) { char id[32]; int reg, n; float df; if (sscanf(line, "@ %31s %d %d %f", id, &reg, &n, &df) != 4) continue; Rec r; r.id = id; r.region = reg; r.diff = df; r.key = 0; r.pin = 0; get(); r.legend = line; for (int i = 0; i < n && get(); i++) r.rows.push_back(line); v.push_back(r); }
    fclose(f); return v;
}
static float miss(const Job& j, const Rec& r) { return fabsf(j.target - r.diff); }
static std::vector<Job> readJobs() {
    std::vector<Job> v; FILE* f = fopen("src\\jobs.txt", "r"); char line[512]; if (!f) { printf("no src\\jobs.txt\n"); return v; }
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0; if (line[0] == '#' || !line[0]) continue; Job s; s.text = line; std::vector<std::string> a; for (char* p = strtok(line, " "); p; p = strtok(0, " ")) a.push_back(p); if (a.size() < 8) continue;
        s.id = a[0]; s.region = atoi(a[1].c_str()); s.target = atoi(a[2].c_str()); s.mech = a[3]; s.w = atoi(a[4].c_str()); s.h = atoi(a[5].c_str()); s.pin = atoi(a[6].c_str());
        for (size_t i = 7; i < a.size(); i++) { const std::string& p = a[i]; Obj o = {}; switch (p[0]) { case 'e': o.type = O_EMIT; o.col = (u8)colorOf(p[1]); break; case 't': o.type = O_TARGET; o.col = (u8)colorOf(p[1]); break; case 'f': o.type = O_FILTER; o.col = (u8)colorOf(p[1]); break;
            case 'c': o.type = O_CRATE; break; case '/': o.type = O_MIRROR; break; case 'k': o.type = O_SPLIT; break; case 'm': o.type = O_TURN; break; case 'p': o.type = O_PRISM; break; case 's': o.type = O_SHELL; break; case 'S': o.type = O_SHELL; o.ori = 1; break;
            case 'j': o.type = O_TOW; break; case 'q': o.type = O_OPAL; break; default: printf("unknown piece %s\n", p.c_str()); } s.pieces.push_back(o); }
        v.push_back(s);
    }
    fclose(f); return v;
}
static void put(FILE* f, const Rec& r) {
    char k[8] = "0"; if (r.key) snprintf(k, 8, "'%c'", r.key); fprintf(f, "{ %d, %s, \"%s\", \"%s\", {\n", r.region, k, r.name.c_str(), r.legend.c_str());
    for (auto& s : r.rows) { fprintf(f, "    \""); for (char c : s) { if (c == '\\') fputc('\\', f); fputc(c, f); } fprintf(f, "\",\n"); } fprintf(f, "    0 } },\n");
}
static int emit() {
    std::vector<Rec> all = readForged(), forged, gates;   // a job may have been tried more than once: keep the try closest to what was wanted
    for (const Job& j : readJobs()) { const Rec* b = 0; for (const Rec& r : all) if (r.id == j.id && (!b || miss(j, r) < miss(j, *b))) b = &r; if (b) forged.push_back(*b); else printf("nothing for job %s\n", j.id.c_str()); } std::vector<Rec> reg[NREG]; int bad = 0;
    auto fromDef = [](const LevelDef& d) { Rec r; r.id = d.name; r.name = d.name; r.legend = d.legend; r.region = d.region; r.key = d.key; r.diff = 0; r.pin = 0; for (int i = 0; d.rows[i]; i++) r.rows.push_back(d.rows[i]); return r; };
    for (int i = 0; i < NHAND; i++) { Rec r = fromDef(HAND[i]); static Board b; char err[128] = ""; if (!parseLevel(HAND[i], b, err)) { printf("%s: %s\n", HAND[i].name, err); bad++; continue; }
        SolveResult s = solve(b, 4000000); r.diff = difficulty(b, s.path);
        r.pin = strchr("AEIM147", r.key) ? -100 : r.key == 'B' ? -99 : r.key == 'C' ? -98 : r.key == 'D' ? -97 : r.key == 'F' ? -99 : 0;   // the ones that introduce something go first
        reg[r.region].push_back(r); }
    for (const LevelDef& d : HAND_GATES) gates.push_back(fromDef(d));
    for (Rec& r : forged) if (r.id.substr(0, 4) == "gate") gates.push_back(r); else reg[r.region].push_back(r);
    std::sort(gates.begin(), gates.end(), [](const Rec& a, const Rec& b) { return a.region < b.region; });
    for (int g = 0; g < NREG; g++) if (g >= (int)gates.size() || gates[g].region != g) { printf("gate %d is missing\n", g); bad++; break; }
    for (int r = 0; r < NREG; r++) { std::stable_sort(reg[r].begin(), reg[r].end(), [](const Rec& a, const Rec& b) { return a.pin != b.pin ? a.pin < b.pin : a.diff < b.diff; }); int k = 0;
        for (Rec& x : reg[r]) if (x.name.empty()) { x.name = k < 15 && NAMES[r][k] ? NAMES[r][k] : "?"; k++; }
        if ((int)reg[r].size() != WANT[r]) { printf("region %d has %d puzzles, wants %d\n", r, (int)reg[r].size(), WANT[r]); bad++; } }
    if (bad) { printf("EMIT FAILED\n"); return 1; }
    FILE* f = fopen("src\\puzzles.h", "wb"); if (!f) return 1;
    fprintf(f, "// puzzles.h - written by forge.cpp from handmade.h and forged.txt. Every puzzle in play order, then the gates.\n// The map characters are explained in logic.h.\n#pragma once\n#include \"logic.h\"\n\nstatic const LevelDef LEVELS[] = {\n");
    for (int r = 0; r < NREG; r++) { fprintf(f, "// ---------------------------------------------------------------- region %d\n", r); for (Rec& x : reg[r]) put(f, x); }
    fprintf(f, "};\nstatic const LevelDef GATE_MAPS[] = {\n"); for (Rec& x : gates) { x.name = ""; put(f, x); } fprintf(f, "};\n"); fclose(f);
    int n = 0; for (int r = 0; r < NREG; r++) { printf("region %2d:", r); for (Rec& x : reg[r]) { printf(" %.0f", x.diff); n++; } printf("\n"); } printf("puzzles.h: %d puzzles, %d gates\n", n, (int)gates.size()); return 0;
}
int main(int argc, char** argv) {
    if (argc < 2) return 1; if (!strcmp(argv[1], "emit")) return emit();
    int secs = argc > 2 ? atoi(argv[2]) : 60; std::vector<Rec> done = readForged(); std::vector<Job> jobs; for (Job& j : readJobs()) { bool d = false; for (Rec& r : done) d |= r.id == j.id && miss(j, r) < 21; if (!d) jobs.push_back(j); }
    // the person whose computer this is may be using it: half the cores, at low priority
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); int n = tmax(1, (int)std::thread::hardware_concurrency() / 2);
    printf("%d jobs, %d threads, %d s each\n", (int)jobs.size(), n, secs); fflush(stdout); std::atomic<int> next(0); std::vector<std::thread> th; u32 seed = (u32)time(0);
    for (int i = 0; i < n; i++) th.emplace_back([&] { for (;;) { int k = next++; if (k >= (int)jobs.size()) return; search(jobs[k], secs, hash2(k, 77, seed) | 1); fflush(stdout); } });
    for (auto& t : th) t.join(); printf("%zu boards tried\n", (size_t)g_evals); return 0;
}
