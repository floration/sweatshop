// KRANG - a lighthouse keeper's laser puzzles on chunky islands. Raw Win32 + Vulkan 1.3, no libraries.
// main.cpp: window, input, the hub, the puzzles, drawing every frame, saving.
#include "levels.h"
#include "par.h"
#include "mesh.h"
#include "audio.h"
#include <deque>

static FILE* g_log;
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); logf_("FATAL %s", b); MessageBoxA(0, b, "KRANG", MB_OK | MB_ICONERROR); ExitProcess(1); }

static Renderer R; static Audio A; static HWND g_hwnd; static bool g_running = true, g_rinit = false;
static bool keyDown[256]; static std::vector<int> keyQ;

// ---------------------------------------------------------------- palette
// every part of the world has its own ground, sea, sky and light
struct Land { vec3 g1, g2, side, d1, d2, leaf; };
struct Air { vec3 deep, shallow, sky, fog; float light; };
static const Land LANDS[NREGIONS] = {
    { hex(0x86c64e), hex(0x79bb46), hex(0x5f9a3a), hex(0xb58250), hex(0x8e6240), hex(0x4fa544) },   // the shore
    { hex(0xd2b44e), hex(0xc6a745), hex(0xa8822e), hex(0xb07a48), hex(0x875a38), hex(0xd9782c) },   // the glasshouse coast: autumn
    { hex(0x5fc79c), hex(0x53ba90), hex(0x3c9474), hex(0xa98a68), hex(0x7f664e), hex(0x2f9484) },   // the prism isles
    { hex(0xab9dd2), hex(0x9e8fc8), hex(0x7a6ba6), hex(0x8f7f86), hex(0x6a5c66), hex(0x6d5bb0) },   // the reach: heather
    { hex(0xeef4fa), hex(0xe0eaf4), hex(0xb8cbe0), hex(0x8d9bb0), hex(0x6a788f), hex(0x5f8f86) },   // the frost
    { hex(0x5f9158), hex(0x54844f), hex(0x3f6a42), hex(0x6f6148), hex(0x524735), hex(0x3d7a52) },   // the pond, at dusk
    { hex(0xf0d59a), hex(0xe6c98c), hex(0xd0ad6c), hex(0xc59a62), hex(0x9c7446), hex(0x7fae52) },   // the echo coast, at sundown
    { hex(0xb3ada0), hex(0xa79f92), hex(0x857d72), hex(0x7a6a5c), hex(0x5a4d44), hex(0x5d8a5a) },   // the harbour: cobbles and drizzle
    { hex(0xf6dfe6), hex(0xead0de), hex(0xd0aac4), hex(0xb89ab8), hex(0x8f7898), hex(0xf0a0c0) },   // opal bay: pale sand and blossom
    { hex(0xa8b860), hex(0x9cac56), hex(0x7c8a40), hex(0xa85a44), hex(0x7c4034), hex(0x6a9a3c) },   // the locks: moss over brick
    { hex(0x46688a), hex(0x3e5d7e), hex(0x2f4763), hex(0x3a3a58), hex(0x28283c), hex(0x2fc0b4) },   // the deep: night
};
static const Air AIRS[NREGIONS] = {
    { hex(0x2b86ad), hex(0x63cfc8), hex(0x5e9fe0), hex(0xbfe0ee), 1.0f },
    { hex(0x2f7f9c), hex(0x74c6b4), hex(0x7fa8d0), hex(0xe8dcc0), 1.0f },
    { hex(0x2a7fb8), hex(0x6adbd8), hex(0x5aa6e8), hex(0xc4ecec), 1.0f },
    { hex(0x3a6ca8), hex(0x8fbfe0), hex(0x7f8fd8), hex(0xd6d4f0), 0.97f },
    { hex(0x1f5f8a), hex(0x7cc4dc), hex(0x8fb3d6), hex(0xdfeaf2), 0.97f },
    { hex(0x1d3f58), hex(0x2f746e), hex(0x2c2f5a), hex(0x4a4f78), 0.62f },
    { hex(0x2a7f9b), hex(0x7bd0bc), hex(0xf08a68), hex(0xffd2a8), 0.92f },
    { hex(0x2c5f74), hex(0x5f9ea0), hex(0x8a9db0), hex(0xc4d0d4), 0.9f },
    { hex(0x3f8fc0), hex(0xa0f0e0), hex(0xb8a0e8), hex(0xffe6f4), 1.0f },
    { hex(0x2a6a60), hex(0x5cb090), hex(0x9cc0c8), hex(0xe4ecd0), 0.98f },
    { hex(0x0c1c36), hex(0x1c4e74), hex(0x070d22), hex(0x14264a), 0.5f },
};
static Air mixAir(const Air& a, const Air& b, float t) { Air r = { mix(a.deep, b.deep, t), mix(a.shallow, b.shallow, t), mix(a.sky, b.sky, t), mix(a.fog, b.fog, t), lerpf(a.light, b.light, t) }; return r; }
static const vec3 GRASS_SIDE = hex(0x5f9a3a);
static const vec3 STONE = hex(0xa9a59b), STONE_T = hex(0xcdc8bb), WOOD = hex(0xc08748), WOOD_D = hex(0x82552c), BRASS = hex(0xd8a640);
static const float SEA_Y = -0.8f, LILY_Y = -0.08f;
static vec3 beamCol(int c) {
    switch (c) { case 1: return V(1.0f, 0.22f, 0.18f); case 2: return V(0.25f, 1.0f, 0.3f); case 3: return V(1.0f, 0.9f, 0.2f); case 4: return V(0.3f, 0.45f, 1.0f);
    case 5: return V(1.0f, 0.3f, 0.95f); case 6: return V(0.25f, 0.95f, 1.0f); case 7: return V(1.0f, 1.0f, 0.92f); default: return V(0.12f, 0.1f, 0.16f); }
}
static const char* colName(int c) { static const char* n[8] = { "dark", "red", "green", "yellow", "blue", "magenta", "cyan", "white" }; return n[c & 7]; }
static vec3 regionCol(int i, float t) {
    switch (regionOfLevel(i)) { case 0: return hex(0xf2f6ff); case 1: return hex(0xff9ad5); case 2: return beamCol(1 + ((int)(t * 1.5f) % 6)); case 3: return hex(0xffb35a); case 4: return hex(0x8fdcff); case 5: return hex(0xff8fd0); case 6: return hex(0xff8f7a); case 7: return hex(0x6fb4f0); case 8: return mix(beamCol(1 << ((int)(t * 0.8f) % 3)), V(1, 1, 1), 0.45f); case 9: return hex(0xd8e070); default: return hex(0x40e0d0); }
}

struct Particle { vec3 p, v, c; float life, max, size, grav, solid; };   // solid: 1 covers what is behind it, 0 adds light

// a hint is just the solver, run on another thread from wherever the board is now
struct Hint {
    enum Kind { NONE, LOOKING, PUSH, STAND, DEAD, CAPPED } kind; int cell, dir; bool turn, tow; bool inHub; int gx, gy;   // gx, gy: where a gate's box sits in the hub
    Board b; CellLit goal; bool useGoal; HANDLE th; volatile bool stop; volatile LONG done; SolveResult r;
    static DWORD WINAPI run(LPVOID p) { Hint* h = (Hint*)p; h->r = h->useGoal ? solve(h->b, 2000000, h->goal, &h->stop) : solve(h->b, 2000000, AllLit(), &h->stop); InterlockedExchange(&h->done, 1); return 0; }
    void cancel() { if (th) { stop = true; WaitForSingleObject(th, INFINITE); CloseHandle(th); th = 0; } kind = NONE; }
    void start() { stop = false; done = 0; kind = LOOKING; th = CreateThread(0, 0, run, this, 0, 0); if (!th) kind = NONE; }
    void poll() {
        if (!th || !done) return; WaitForSingleObject(th, INFINITE); CloseHandle(th); th = 0;
        if (!r.found) { kind = r.capped ? CAPPED : DEAD; return; }
        static Board t; t = b; kind = STAND; cell = t.idx(t.px, t.py);
        for (char c : r.path) { int d = moveDir(c); MoveFx f = tryMove(t, d); if (f.pushed || f.rotated || f.towed) { kind = PUSH; turn = f.rotated; tow = f.towed && !f.pushed; cell = f.rotated ? f.rotCell : f.pushed ? f.objFrom : f.towFrom; dir = d; return; } cell = t.idx(t.px, t.py); }
    }
};

// ---------------------------------------------------------------- game state
struct Game {
    enum Mode { TITLE, HUB, PUZZLE, ENDING } mode;
    float time; u32 rng;
    Prog pr; int best[160], home; bool map; int mapSel; char savePath[MAX_PATH]; bool noSave;   // best: fewest moves you have managed, 0 = not solved yet
    Hint hint; Air air; float open[MAXC]; bool finalEnd, newBest, newBestShown;   // open: how far each lily or sluice has opened
    // hub: a board like any puzzle's, with doors and gate courtyards on it
    HubMap hub; Board hb; std::deque<Board> hundo; Trace htr; float riseP[MAXC]; std::vector<int> rising; float riseFocusT; vec3 riseFocus;
    // puzzle
    int cur; Board start, b; std::deque<Board> undo; Trace tr; bool won; float wonT; u8 prevOk[MAXC]; float glowLvl[MAXC], turnDisp[MAXC];
    // movement animation (shared by hub and puzzle)
    float animT; int fromX, fromY; MoveFx fx; float faceYaw; float bumpT; int bumpDir;
    // camera
    int camRot; float camYaw; vec3 camAt; float camDist;
    // input
    int lastDirKey; float sinceMove; int queued;
    // transitions
    float fade; int fadeDir; int pendKind, pendLevel; int justSolved; float msgT; char msg[96];
    float endT; bool escArmed; float escT;
    std::vector<Particle> parts;

    int nSolved() { int n = 0; for (int i = 0; i < NLEVELS; i++) n += pr.solved[i]; return n; }
    int nPerfect() { int n = 0; for (int i = 0; i < NLEVELS; i++) n += perfect(i); return n; }
    int nGates() { int n = 0; for (int i = 0; i < NGATES; i++) n += pr.gates[i]; return n; }
    bool perfect(int li) { return best[li] && best[li] <= PAR[li]; }
    float frand() { return rnd01(rng); }

    // the save: one line per puzzle solved (fewest moves, then its name), per open gate, whether the first light is lit, and the region you were in
    void load() {
        memset(&pr, 0, sizeof pr); memset(best, 0, sizeof best); home = 0; FILE* f = fopen(savePath, "rb"); if (!f) return; char s[128] = "";
        if (!fgets(s, sizeof s, f)) { fclose(f); return; }
        if (!strncmp(s, "KRANG 2", 7)) while (fgets(s, sizeof s, f)) {
            s[strcspn(s, "\r\n")] = 0; int n = atoi(s + 1);
            if (s[0] == 'P') { const char* name = strchr(s + 2, ' '); int i = name ? levelByName(name + 1) : -1; if (i >= 0) { pr.solved[i] = true; best[i] = tmax(0, n); } }
            else if (s[0] == 'G' && n >= 1 && n <= NGATES) pr.gates[n - 1] = true; else if (s[0] == 'K') pr.kept = true; else if (s[0] == 'H' && n >= 1 && n <= NREGIONS) home = n - 1;
        } else {   // from when there were 25 puzzles: a line of single letters, then "A 12" lines
            for (char* p = s; *p; p++) { int i = levelByKey(*p); if (i >= 0) pr.solved[i] = true; for (int g = 0; g < 7; g++) if (*p == GATE_SAVE[g]) pr.gates[g] = true; if (*p == '!') pr.kept = true; }
            while (fgets(s, sizeof s, f)) { char k; int n; if (sscanf(s, "%c %d", &k, &n) == 2) { int i = levelByKey(k); if (i >= 0 && n > 0 && pr.solved[i]) best[i] = n; } }
            while (home + 1 < NREGIONS && regionUp(home + 1, pr)) home++;
        }
        fclose(f); if (!regionUp(home, pr)) home = 0;
    }
    void save() {
        if (noSave) return; FILE* f = fopen(savePath, "wb"); if (!f) return; fprintf(f, "KRANG 2\n");
        for (int i = 0; i < NLEVELS; i++) if (pr.solved[i]) fprintf(f, "P %d %s\n", best[i], LEVELS[i].name);
        for (int i = 0; i < NGATES; i++) if (pr.gates[i]) fprintf(f, "G %d\n", i + 1);
        if (pr.kept) fprintf(f, "K\n"); fprintf(f, "H %d\n", here() + 1); fclose(f);
    }
    int regionByX(int x) { return tmax(0, tmin(NREGIONS - 1, (x - 2) / 26)); }
    int here() { int r = regionByX(hb.px); return regionUp(r, pr) ? r : r ? r - 1 : 0; }   // the region the keeper is in
    int farthest() { int r = 0; while (r + 1 < NREGIONS && regionUp(r + 1, pr)) r++; return r; }

    void init() {
        rng = 0xC0FFEE; time = 0; loadHub(hub); mode = TITLE; cur = -1; won = false; animT = 1; memset(&fx, 0, sizeof fx); hint.kind = Hint::NONE; finalEnd = false; map = false; mapSel = 0; newBestShown = nSolved() == NLEVELS;
        for (int i = 0; i < hub.w * hub.h; i++) riseP[i] = -9; for (int i : hub.land) if (riseUp(hub, hub.rise[i], pr)) riseP[i] = 1; rising.clear();
        buildHub(false); hundo.clear(); hb.px = hub.startX[home]; hb.py = hub.startY[home]; fromX = hb.px; fromY = hb.py; air = AIRS[home];
        camRot = 0; camYaw = 0; camAt = V(hb.px + 0.5f, 0, hb.py + 0.5f); camDist = 15; lastDirKey = -1; sinceMove = 0; queued = -1; fade = 0; fadeDir = 0; justSolved = -1; msgT = 0; msg[0] = 0;
        faceYaw = 0; bumpT = 0; riseFocusT = 0; endT = 0; escArmed = false; escT = 0;
        syncHubAnim();
    }

    // ------------------------------------------------ puzzle
    void retrace(bool sounds) {
        traceLight(b, tr);
        for (int i = 0; i < b.w * b.h; i++) {
            if (b.obj[i].type != O_TARGET) continue; u8 ok = tr.recv[i] == b.obj[i].col; u8 hitDark = b.obj[i].col == 0 && tr.recv[i];
            if (sounds && ok && !prevOk[i] && b.obj[i].col) { A.play(S_LIT, 0.55f, 1.0f + 0.12f * (b.obj[i].col % 4)); burst(cellC(i % b.w, i / b.w) + V(0, 0.55f, 0), beamCol(b.obj[i].col), 14); }
            if (sounds && hitDark && prevOk[i]) A.play(S_DARK, 0.6f);
            prevOk[i] = ok;
        }
    }
    static vec3 cellC(int x, int y) { return V(x + 0.5f, 0, y + 0.5f); }
    void enterPuzzle(int i) {
        cur = i; hint.cancel(); air = AIRS[regionOfLevel(i)]; char err[128]; if (!parseLevel(LEVELS[i], start, err)) fatal("level %s: %s", levelLabel(i), err);
        b = start; undo.clear(); won = false; wonT = 0; memset(prevOk, 0, sizeof prevOk); memset(glowLvl, 0, sizeof glowLvl);
        for (int k = 0; k < b.w * b.h; k++) turnDisp[k] = b.obj[k].ori ? 45.0f : -45.0f;
        retrace(false); for (int k = 0; k < b.w * b.h; k++) open[k] = openNow(b, tr, k) ? 1.0f : 0.0f; for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_TARGET) prevOk[k] = tr.recv[k] == b.obj[k].col;
        mode = PUZZLE; animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); faceYaw = 0; b.pdir = 2; start.pdir = 2;
        camAt = V(b.w * 0.5f, 0, b.h * 0.5f + 0.3f); camDist = tmax(b.w * 0.78f, b.h * 1.05f) + 4.2f; parts.clear();
    }
    // is this lily or sluice open? whatever stands in one keeps it so
    static bool openNow(const Board& b, const Trace& t, int k) { bool in = k == b.idx(b.px, b.py) || b.obj[k].type; return in || (b.terr[k] == T_SLUICE ? t.sluice : t.pass[k] != 0); }
    void moveSounds(const MoveFx& f, int w) {
        if (f.towed && !f.pushed) { A.play(S_PUSH, 0.35f, 1.25f); return; }
        if (f.rotated) A.play(S_TURN, 0.6f); else if (f.sank) { A.play(S_PUSH, 0.5f); A.play(S_SPLASH, 0.6f); vec3 c = cellC(f.objTo % w, f.objTo / w); for (int k = 0; k < 18; k++) spawn(c + V(0, -0.2f, 0), V(frand() * 2 - 1, 2 + frand() * 2.5f, frand() * 2 - 1), V(0.85f, 0.95f, 1.0f), 0.7f, 0.06f); }
        else if (f.pushed) A.play(S_PUSH, 0.5f, 0.9f + 0.2f * frand()); else A.play(S_STEP, 0.35f, 0.9f + 0.25f * frand());
    }
    void puzzleMove(int d) {
        if (won) return; static Board before; before = b; fromX = b.px; fromY = b.py; bool sl = tr.sluice; MoveFx f = tryMove(b, d);
        if (f.moved || f.rotated) { undo.push_back(before); fx = f; animT = 0; sinceMove = 0;
            moveSounds(f, b.w); if (f.pushed || f.rotated || f.towed) hint.cancel();
            retrace(true); if (tr.sluice != sl) A.play(S_TURN, 0.5f, sl ? 0.6f : 0.75f);
            if (tr.solved) { won = true; wonT = 0; hint.cancel(); newBest = !best[cur] || b.n < best[cur]; if (newBest) best[cur] = b.n;A.play(S_SOLVE, 0.8f); for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_TARGET && b.obj[k].col) burst(cellC(k % b.w, k / b.w) + V(0, 0.6f, 0), beamCol(b.obj[k].col), 40); }
        } else { b = before; b.pdir = d; if (f.bumped) { A.play(S_BUMP, 0.3f); bumpT = 1; bumpDir = d; } }
    }
    void doUndo() { if (won || undo.empty()) return; hint.cancel(); b = undo.back(); undo.pop_back(); animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); A.play(S_UNDO, 0.4f); retrace(false); }
    void askHint() {
        if (hint.kind == Hint::LOOKING) return; hint.cancel();
        if (mode == PUZZLE && !won) { hint.b = b; hint.useGoal = false; hint.inHub = false; hint.start(); A.play(S_UI, 0.4f, 1.5f); }
        else if (mode == HUB) { int g = inGate(); if (g < 0 || pr.gates[g]) return; int cell = cutGate(hub, hb, g, hint.b); if (cell < 0) return;
            hint.goal.cell = cell; hint.goal.col = hint.b.obj[cell].col; hint.useGoal = true; hint.inHub = true; hint.gx = hub.gate[g].x0; hint.gy = hub.gate[g].y0; hint.start(); A.play(S_UI, 0.4f, 1.5f); }
    }
    void doReset() { if (won) return; if (sameState(b, start)) return; hint.cancel(); undo.push_back(b); b = start; animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); A.play(S_RESET, 0.5f); retrace(false); }

    // ------------------------------------------------ hub
    // rebuild the hub's pieces from the map; keep the keeper where they stand if that is still a free square
    void buildHub(bool keepPlayer) {
        int px = hb.px, py = hb.py, pd = hb.pdir;
        buildHubBoard(hub, pr, hb);
        if (keepPlayer && hb.in(px, py)) {
            int g = gateAt(hub, px, py); if (g >= 0) { px = hub.gate[g].ex; py = hub.gate[g].ey; }   // inside a gate you go back to its entrance
            hb.px = px; hb.py = py; hb.pdir = pd;
        }
        traceLight(hb, htr);
    }
    // the per-cell animation state belongs to whichever board is on screen
    void syncHubAnim() {
        traceLight(hb, htr); for (int k : hub.live) { turnDisp[k] = hb.obj[k].ori ? 45.0f : -45.0f; int g = hub.zone[k] - 1; glowLvl[k] = g >= 0 && pr.gates[g] ? 1.0f : 0.0f; open[k] = openNow(hb, htr, k) ? 1.0f : 0.0f; }
    }
    void hubRetrace(bool sounds) {
        traceLight(hb, htr);
        for (int g = 0; g < NGATES; g++) {
            int i = hub.gate[g].crystal; if (pr.gates[g] || hb.obj[i].type != O_TARGET || htr.recv[i] != hb.obj[i].col) continue;
            pr.gates[g] = true; hint.cancel(); save(); if (sounds) { A.play(S_SOLVE, 0.8f); burst(cellC(i % hb.w, i / hb.w) + V(0, 0.6f, 0), beamCol(hb.obj[i].col), 40); }
            if (g == LIGHT_REGION) snprintf(msg, sizeof msg, "the way to the lighthouse is open"); else if (g == NREGIONS - 1) snprintf(msg, sizeof msg, "the way to the last lighthouse is open"); else snprintf(msg, sizeof msg, "%s comes up out of the sea", REGION_NAME[g + 1]);
            msgT = 6; raiseLand();
        }
    }
    void hubMove(int d) {
        hb.pdir = d; int nx = hb.px + DX[d], ny = hb.py + DY[d]; if (!hb.in(nx, ny)) return; int n = hb.idx(nx, ny);
        if (hb.obj[n].type == O_GATE && riseP[n] >= 0.6f) { A.play(S_ENTER, 0.6f); startFade(1, hb.obj[n].ori); return; }
        if (hb.terr[n] != T_WATER && hub.rise[n] && riseP[n] < 0.6f) { A.play(S_BUMP, 0.25f); bumpT = 1; bumpDir = d; return; }   // still coming up out of the sea
        static Board before; before = hb; fromX = hb.px; fromY = hb.py; MoveFx f = tryMove(hb, d);
        if (f.moved || f.rotated) {
            hundo.push_back(before); if (hundo.size() > 250) hundo.pop_front();
            fx = f; animT = 0; sinceMove = 0; moveSounds(f, hb.w); if (f.pushed || f.rotated || f.towed) hint.cancel(); hubRetrace(true);
            if (f.moved && inGate() < 0) hint.cancel();
            if (f.moved && ((n == hub.pad[0] && !pr.kept) || n == hub.pad[1])) { mode = ENDING; endT = 0; finalEnd = n == hub.pad[1]; A.play(S_END, 0.9f); if (!finalEnd) { pr.kept = true; save(); } }
        } else { hb = before; hb.pdir = d; if (f.bumped) { A.play(S_BUMP, 0.25f); bumpT = 1; bumpDir = d; } }
    }
    void hubUndo() { if (hundo.empty()) return; hint.cancel(); hb = hundo.back(); hundo.pop_back(); animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); A.play(S_UNDO, 0.4f); syncHubAnim(); }
    void hubReset() { hint.cancel(); hundo.push_back(hb); buildHub(true); animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); A.play(S_RESET, 0.5f); syncHubAnim(); }
    int facingDoor() {
        if (mode != HUB) return -1; int x = hb.px + DX[hb.pdir], y = hb.py + DY[hb.pdir];
        if (hb.in(x, y) && hb.obj[hb.idx(x, y)].type == O_GATE) return hb.obj[hb.idx(x, y)].ori;
        for (int d = 0; d < 4; d++) { x = hb.px + DX[d]; y = hb.py + DY[d]; if (hb.in(x, y) && hb.obj[hb.idx(x, y)].type == O_GATE) return hb.obj[hb.idx(x, y)].ori; }
        return -1;
    }
    int inGate() { return gateAt(hub, hb.px, hb.py); }
    // bring up whatever land your progress has earned and is not up yet, nearest first
    void raiseLand() {
        int n = 0, nearest = 1 << 30; float sx = 0, sz = 0; std::vector<int> fresh;
        for (int i : hub.land) if (riseP[i] <= -9 && riseUp(hub, hub.rise[i], pr)) { fresh.push_back(i); nearest = tmin(nearest, abs(i % hub.w - hb.px) + abs(i / hub.w - hb.py)); }
        for (int i : fresh) {
            int x = i % hub.w, y = i / hub.w, d = abs(x - hb.px) + abs(y - hb.py); riseP[i] = -0.6f - tmin(5.0f, 0.2f * tmin(d, 6) + 0.12f * (d - nearest)); rising.push_back(i);
            hb.terr[i] = hub.terr[i]; hb.obj[i] = hub.obj[i]; turnDisp[i] = hub.obj[i].ori ? 45.0f : -45.0f; glowLvl[i] = open[i] = 0; if (d - nearest < 14) { sx += x + 0.5f; sz += y + 0.5f; n++; } }
        if (!n) return; riseFocus = V(sx / n, 0, sz / n); riseFocusT = 3.2f; A.play(S_RISE, 0.8f); hundo.clear(); traceLight(hb, htr);   // undo never sinks risen land
    }
    void placeAt(int r) { hb.px = fromX = hub.startX[r]; hb.py = fromY = hub.startY[r]; hb.pdir = 2; animT = 1; memset(&fx, 0, sizeof fx); hundo.clear(); parts.clear(); camAt = V(hb.px + 0.5f, 0, hb.py + 0.5f); air = AIRS[r]; riseFocusT = 0; }

    // ------------------------------------------------ flow
    void startFade(int kind, int level) { if (fadeDir) return; pendKind = kind; pendLevel = level; fadeDir = 1; }
    void finishFade() {
        if (pendKind == 1) { enterPuzzle(pendLevel); }
        else if (pendKind == 2) {   // back to the hub. won must be cleared here, or the auto-leave fires again forever
            mode = HUB; won = false; wonT = 0; animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); parts.clear(); camAt = V(hb.px + 0.5f, 0, hb.py + 0.5f); camDist = 15;
            syncHubAnim();
            air = AIRS[here()]; hint.cancel();
            if (justSolved >= 0) { pr.solved[justSolved] = true; save(); raiseLand(); if (nSolved() == NLEVELS && !newBestShown) { newBestShown = true; snprintf(msg, sizeof msg, "every crystal in the sea is lit"); msgT = 8; } }
            justSolved = -1; cur = -1;
        }
        else if (pendKind == 3) { hint.cancel(); placeAt(pendLevel); buildHub(true); syncHubAnim(); save(); }   // by the map
        fadeDir = -1;
    }
    void leavePuzzle(bool wasSolved) { justSolved = wasSolved ? cur : -1; A.play(S_ENTER, 0.5f, 0.8f); startFade(2, -1); }

    void action(int k) {
        if (mode == TITLE) { mode = HUB; A.play(S_UI, 0.5f); return; }
        if (mode == ENDING) { if (endT > 3) { mode = HUB; A.play(S_UI, 0.5f); if (!finalEnd) { snprintf(msg, sizeof msg, "far to the east, something answers"); msgT = 6; raiseLand(); } } return; }
        if (fadeDir) return;
        int dk = -1;
        if (k == VK_UP || k == 'W') dk = 0; else if (k == VK_RIGHT || k == 'D') dk = 1; else if (k == VK_DOWN || k == 'S') dk = 2; else if (k == VK_LEFT || k == 'A') dk = 3;
        if (map) {   // the chart: pick a region you have reached and go to its first islet
            int top = farthest(); if (dk == 0) mapSel = tmax(0, mapSel - 1); else if (dk == 2) mapSel = tmin(top, mapSel + 1); else if (dk >= 0) return;
            else if (k == VK_RETURN || k == VK_SPACE) { map = false; A.play(S_ENTER, 0.5f); startFade(3, mapSel); return; }
            else if (k == VK_TAB || k == VK_ESCAPE) map = false; else return;
            A.play(S_UI, 0.3f); return;
        }
        if (k == VK_TAB && mode == HUB) { map = true; mapSel = here(); queued = lastDirKey = -1; A.play(S_UI, 0.4f); return; }
        if (dk >= 0) { lastDirKey = dk; if (animT >= 0.7f) doDir(dk); else queued = dk; return; }
        if (k == 'Q') { camRot--; A.play(S_UI, 0.25f, 0.8f); return; }
        if (k == 'E') { camRot++; A.play(S_UI, 0.25f, 1.2f); return; }
        if (mode == PUZZLE) {
            if (won) { if (wonT > 0.8f) leavePuzzle(true); return; }
            if (k == 'Z' || k == VK_BACK || k == 'U') doUndo();
            else if (k == 'R') doReset(); else if (k == 'H') askHint();
            else if (k == VK_ESCAPE) leavePuzzle(false);
        } else if (mode == HUB) {
            if (k == 'Z' || k == VK_BACK || k == 'U') hubUndo();
            else if (k == 'R') hubReset(); else if (k == 'H') askHint();
            else if (k == VK_ESCAPE) { if (escArmed) g_running = false; else { escArmed = true; escT = 2.5f; } }
        }
    }
    void doDir(int dk) { int d = ((dk + camRot) % 4 + 4) % 4; if (mode == HUB) hubMove(d); else if (mode == PUZZLE) puzzleMove(d); }

    void update(float dt) {
        time += dt; for (int k : keyQ) action(k); keyQ.clear();
        int slid = 1; if (fx.pushed) { int bw = mode == PUZZLE ? b.w : hb.w, dd = abs(fx.objTo - fx.objFrom); slid = dd < bw ? dd : dd / bw; }
        animT = tmin(1.0f, animT + dt / (0.13f + 0.045f * tmax(0, slid - 1))); sinceMove += dt; hint.poll(); bumpT = tmax(0.0f, bumpT - dt * 6);
        if (queued >= 0 && animT >= 0.7f) { int q = queued; queued = -1; doDir(q); }
        else if (lastDirKey >= 0 && !fadeDir && (mode == HUB || mode == PUZZLE)) {
            static const int keysA[4] = { VK_UP, VK_RIGHT, VK_DOWN, VK_LEFT }, keysB[4] = { 'W', 'D', 'S', 'A' };
            bool held = keyDown[keysA[lastDirKey]] || keyDown[keysB[lastDirKey]];
            if (!held) lastDirKey = -1; else if (animT >= 1 && sinceMove > 0.2f) doDir(lastDirKey);
        }
        if (fadeDir > 0) { fade += dt / 0.35f; if (fade >= 1) { fade = 1; finishFade(); } }
        else if (fadeDir < 0) { fade -= dt / 0.4f; if (fade <= 0) { fade = 0; fadeDir = 0; } }
        if (escT > 0) { escT -= dt; if (escT <= 0) escArmed = false; }
        if (msgT > 0) msgT -= dt;
        if (mode == PUZZLE && won) { wonT += dt; if (wonT > 4.0f && !fadeDir) leavePuzzle(true); }
        if (mode == ENDING) endT += dt;
        if (riseFocusT > 0) riseFocusT -= dt;
        for (size_t k = 0; k < rising.size();) { float& p = riseP[rising[k]]; p = tmin(1.0f, p + dt * 1.1f); if (p >= 1) { rising[k] = rising.back(); rising.pop_back(); } else k++; }
        // facing
        int pd = mode == PUZZLE ? b.pdir : hb.pdir; float ty = atan2f((float)DX[pd], (float)DY[pd]); float dy = ty - faceYaw; while (dy > PI) dy -= 2 * PI; while (dy < -PI) dy += 2 * PI; faceYaw += dy * tmin(1.0f, dt * 18);
        // turnstiles ease to their angle
        {   Board& cb = mode == PUZZLE ? b : hb; const Trace& ct = mode == PUZZLE ? tr : htr;
            static std::vector<int> all; if (mode == PUZZLE && (int)all.size() != b.w * b.h) { all.clear(); for (int i = 0; i < b.w * b.h; i++) all.push_back(i); } const std::vector<int>& cells = mode == PUZZLE ? all : hub.live;
            for (int i : cells) if (cb.obj[i].type == O_TURN) { float tgt = cb.obj[i].ori ? 45.0f : -45.0f; float d = fmodf(tgt - turnDisp[i] + 540.0f, 180.0f) - 90.0f; if (d <= -90) d += 180; turnDisp[i] += d * tmin(1.0f, dt * 14); }
            for (int i : cells) if (cb.obj[i].type == O_TARGET) {
                float want = cb.obj[i].col ? (ct.recv[i] == cb.obj[i].col ? 1.0f : 0.0f) : (ct.recv[i] ? 1.0f : 0.0f);
                if (mode != PUZZLE) { int g = hub.zone[i] - 1; if (g >= 0 && pr.gates[g]) want = 1; }
                glowLvl[i] = damp(glowLvl[i], want, 8, dt); }
            for (int i : cells) if (cb.terr[i] == T_LILY || cb.terr[i] == T_SLUICE) open[i] = damp(open[i], openNow(cb, ct, i) ? 1.0f : 0.0f, 14, dt); }
        // camera
        camYaw = damp(camYaw, (float)camRot, 9, dt);
        if (mode == HUB || mode == TITLE || mode == ENDING) {
            vec3 want = playerPos(); if (riseFocusT > 0) want = mix(want, riseFocus, smooth01(tmin(riseFocusT, 3.2f - riseFocusT) * 1.5f) * 0.85f);
            if (mode == ENDING) want = mix(want, cellC(hub.light[finalEnd] % hub.w, hub.light[finalEnd] / hub.w), smooth01(endT * 0.4f));
            air = mixAir(air, AIRS[here()], tmin(1.0f, dt * 1.2f));
            camAt = mix(camAt, want, tmin(1.0f, dt * 4)); camDist = damp(camDist, mode == ENDING ? 20.0f : (mode == TITLE ? 17.0f : 14.0f), 2, dt);
        }
        if (mode == TITLE) camRot = 0;
        for (size_t i = 0; i < parts.size();) { Particle& p = parts[i]; p.p = p.p + p.v * dt; p.v.y -= p.grav * dt; if (p.grav > 0) p.v = p.v * (1 - dt * 1.2f); p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); } else i++; }
        if (mode == PUZZLE && !won) for (const Seg& s : tr.segs) if (s.endKind && frand() < dt * 3) spawn(V(s.x1, 0.42f, s.y1), V(frand() - 0.5f, 1 + frand(), frand() - 0.5f), beamCol(s.col), 0.5f, 0.035f);
        if (mode == HUB || mode == PUZZLE) weather(dt);
        if (mode == HUB) for (const Seg& s : htr.segs) if (s.endKind && fabsf(s.x1 - camAt.x) < 20 && frand() < dt * 2) spawn(V(s.x1, 0.42f, s.y1), V(frand() - 0.5f, 1 + frand(), frand() - 0.5f), beamCol(s.col), 0.5f, 0.035f);
    }
    void spawn(vec3 p, vec3 v, vec3 c, float life, float size, float grav = 5, float solid = 0) { if (parts.size() > 800) return; Particle q = { p, v, c, life, life, size, grav, solid }; parts.push_back(q); }
    void weather(float dt) {
        int r = mode == PUZZLE ? regionOfLevel(cur) : here(); float R0 = camDist * 0.8f; vec3 at = camAt + V((frand() * 2 - 1) * R0, 0, (frand() * 2 - 1) * R0);
        if (r == 4 && frand() < dt * 45) spawn(at + V(0, 5, 0), V(-0.7f, -1.3f - frand() * 0.5f, 0.25f), V(1, 1, 1), 4.6f, 0.028f + 0.02f * frand(), 0, 1);           // snow
        if (r == 5 && frand() < dt * 9) spawn(at + V(0, 0.3f + frand(), 0), V(frand() - 0.5f, frand() * 0.3f, frand() - 0.5f), V(0.75f, 1.0f, 0.35f), 3.5f, 0.032f, 0);     // fireflies
        if (r == 1 && frand() < dt * 5) spawn(at + V(0, 3, 0), V(0.8f, -0.75f, 0.3f), frand() < 0.5f ? hex(0xe08a30) : hex(0xd0602c), 5.0f, 0.045f, 0, 1);                   // leaves
        if (r == 6 && frand() < dt * 5) spawn(at + V(0, 0.2f, 0), V(1.6f, 0.05f, 0.4f), hex(0xf4dfae), 2.0f, 0.02f, 0, 1);                                                // blown sand
        if (r == 7 && frand() < dt * 60) spawn(at + V(0, 5, 0), V(-0.9f, -7.5f, 0.3f), hex(0xb8ccd8), 0.75f, 0.02f, 0, 0.8f);                                              // drizzle
        if (r == 8 && frand() < dt * 8) spawn(at + V(0, 0.2f + frand() * 1.5f, 0), V(0, 0.15f, 0), mix(beamCol(1 << (int)(frand() * 2.99f)), V(1, 1, 1), 0.4f), 1.6f, 0.03f, 0);   // glints
        if (r == 9 && frand() < dt * 4) spawn(at + V(0, 2.5f, 0), V(0.4f, -0.4f, 0.2f), hex(0xf0f4d0), 5.0f, 0.022f, 0, 1);                                                // seeds on the wind
        if (r == 10 && frand() < dt * 14) spawn(at + V(0, -0.3f, 0), V(0.1f * (frand() - 0.5f), 0.5f + frand() * 0.4f, 0), hex(0x3fd8d0), 4.0f, 0.026f, 0);                 // lights rising
    }
    void burst(vec3 p, vec3 c, int n) { for (int i = 0; i < n; i++) { float a = frand() * 2 * PI, s = 1 + frand() * 2; spawn(p, V(cosf(a) * s, 1.5f + frand() * 3, sinf(a) * s), c, 0.8f + frand() * 0.6f, 0.05f); } }

    vec3 playerPos() {
        int px = mode == PUZZLE ? b.px : hb.px, py = mode == PUZZLE ? b.py : hb.py; float e = smooth01(animT);
        const Board& cb = mode == PUZZLE ? b : hb; auto ht = [&](int x, int y) { u8 t = cb.terr[cb.idx(x, y)]; return t == T_BRIDGE ? -0.13f : t == T_LILY ? LILY_Y : 0.0f; };
        vec3 p = mix(cellC(fromX, fromY), cellC(px, py), e); p.y = lerpf(ht(fromX, fromY), ht(px, py), e);
        if (bumpT > 0) { float k = sinf(bumpT * PI) * 0.12f; p = p + V(DX[bumpDir] * k, 0, DY[bumpDir] * k); }
        return p;
    }
};
static Game G;

// ---------------------------------------------------------------- drawing
struct Scene {
    Frame* f; Mesh m, g; float t;
    std::vector<u8> land; int lw, lh;   // what counts as land for sea colour, cliffs and foam
    bool isLand(int x, int y) { return x >= 0 && y >= 0 && x < lw && y < lh && land[y * lw + x]; }

    Air air;
    void groundTile(int x, int y, float yo, const Land& L, bool flowers, u32 seed, bool ice = false) {
        vec3 top = ((x + y) & 1) ? L.g1 : L.g2, GRASS_SIDE = L.side, DIRT1 = L.d1, DIRT2 = L.d2; if (ice) { top = ((x + y) & 1) ? hex(0xa2dcf2) : hex(0x96d3ec); GRASS_SIDE = hex(0x6fb4d6); }
        float x0 = (float)x, x1 = x + 1.0f, z0 = (float)y, z1 = y + 1.0f, gy = yo, gs = yo - 0.16f, mid = -0.6f, bot = -1.7f;
        if (ice) {   // a few skate-mark streaks of light
            u32 h = hash2(x, y, 41); vec3 w = V(0.93f, 1, 1); for (int k = 0; k < 2; k++) { float ox = x + 0.12f + ((h >> (k * 8)) & 15) / 15.0f * 0.45f, oz = y + 0.2f + ((h >> (k * 8 + 4)) & 15) / 15.0f * 0.5f, l = 0.22f + 0.1f * k;
                m.quad(V(ox, yo + 0.012f, oz), V(ox + 0.05f, yo + 0.012f, oz), V(ox + 0.05f + l, yo + 0.012f, oz - l * 0.7f), V(ox + l, yo + 0.012f, oz - l * 0.7f), V(0, 1, 0), w, 1); }
        }
        m.tex = ice ? 0.0f : 2.0f; m.quad(V(x0, gy, z0), V(x1, gy, z0), V(x1, gy, z1), V(x0, gy, z1), V(0, 1, 0), top, 1);
        // cliff faces where the neighbour is not land (or is still rising)
        m.tex = 3;
        for (int d = 0; d < 4; d++) {
            int nx = x + DX[d], ny = y + DY[d]; if (isLand(nx, ny) && yo > -0.01f) continue;
            vec3 a, b2, n = V((float)DX[d], 0, (float)DY[d]);
            if (d == 0) { a = V(x1, 0, z0); b2 = V(x0, 0, z0); } else if (d == 1) { a = V(x1, 0, z1); b2 = V(x1, 0, z0); } else if (d == 2) { a = V(x0, 0, z1); b2 = V(x1, 0, z1); } else { a = V(x0, 0, z0); b2 = V(x0, 0, z1); }
            auto Y = [](vec3 p, float y) { return V(p.x, y, p.z); };
            m.quad2(Y(a, gy), Y(b2, gy), Y(b2, gs), Y(a, gs), n, GRASS_SIDE, GRASS_SIDE * 0.85f, 1);
            m.quad2(Y(a, gs), Y(b2, gs), Y(b2, mid + yo * 0.5f), Y(a, mid + yo * 0.5f), n, DIRT1, DIRT1 * 0.82f, 1);
            m.quad2(Y(a, mid + yo * 0.5f), Y(b2, mid + yo * 0.5f), Y(b2, bot + yo), Y(a, bot + yo), n, DIRT2, DIRT2 * 0.7f, 1);
        }
        m.tex = 0;
        if (flowers) for (int k = 0; k < 3; k++) {
            u32 h = hash2(x * 7 + k, y * 13, seed); float fx = x + 0.15f + (h & 255) / 255.0f * 0.7f, fz = y + 0.15f + ((h >> 8) & 255) / 255.0f * 0.7f;
            static const u32 fc[4] = { 0xffffff, 0xffe066, 0xff8fb8, 0xb9a3ff }; vec3 c = hex(fc[(h >> 16) & 3]);
            m.box(V(fx - 0.012f, yo, fz - 0.012f), V(fx + 0.012f, yo + 0.09f, fz + 0.012f), GRASS_SIDE, GRASS_SIDE, 1, 1);
            m.box(V(fx - 0.04f, yo + 0.09f, fz - 0.04f), V(fx + 0.04f, yo + 0.14f, fz + 0.04f), c, c * 0.85f, 1, 1);
        }
    }
    void rock(int x, int y, float yo) {
        u32 h = hash2(x, y, 77); float s = 0.03f + (h & 15) / 15.0f * 0.04f, ht = 0.5f + ((h >> 4) & 15) / 15.0f * 0.2f;
        m.tex = 4; m.box(V(x + s, yo, y + s), V(x + 1 - s, yo + ht, y + 1 - s), STONE_T, STONE, 1, 0.7f);
        float o = ((h >> 8) & 15) / 15.0f * 0.25f; m.box(V(x + 0.18f + o * 0.4f, yo + ht, y + 0.2f), V(x + 0.62f + o, yo + ht + 0.16f, y + 0.7f), STONE_T * 1.04f, STONE * 0.95f, 1, 0.8f); m.tex = 0;
    }
    void tree(int x, int y, float yo, int region) {
        if (region == 4 || region == 6) {   // a snowy pine, or a palm
            float cx = x + 0.5f, cz = y + 0.5f, s = 0.92f + (hash2(x, y, 98) & 7) / 7.0f * 0.2f; vec3 leaf = LANDS[region].leaf, snow = hex(0xf2f7fc);
            m.tex = 5; m.cyl(V(cx, yo, cz), 0.09f, region == 6 ? 1.15f * s : 0.4f, 5, WOOD_D, WOOD_D, 0, 1, 0.06f); m.tex = 6;
            if (region == 4) for (int k = 0; k < 3; k++) { float r = (0.42f - k * 0.1f) * s, y0 = yo + 0.3f + k * 0.34f * s; m.cyl(V(cx, y0, cz), r, 0.44f * s, 6, leaf, leaf, k * 0.5f, 1, 0.03f); m.cyl(V(cx, y0 + 0.2f * s, cz), r * 0.56f, 0.26f * s, 6, snow, snow, k * 0.5f, 1, 0.02f); }
            else for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5 + x; vec3 f = V(cosf(a), 0, sinf(a)), sd = V(-f.z, 0, f.x) * 0.13f, c = V(cx, yo + 1.15f * s, cz), e1 = c + f * 0.36f + V(0, 0.1f, 0), e2 = c + f * 0.66f - V(0, 0.16f, 0);
                m.quad(c - sd * 0.4f, c + sd * 0.4f, e1 + sd, e1 - sd, V(0, 1, 0), leaf * 1.1f, 1); m.quad(e1 - sd, e1 + sd, e2 + sd * 0.2f, e2 - sd * 0.2f, V(0, 1, 0), leaf * 0.9f, 1); }
            m.tex = 0; return;
        }
        u32 h = hash2(x, y, 99); float cx = x + 0.5f, cz = y + 0.5f, s = 0.9f + (h & 7) / 7.0f * 0.25f; vec3 l2 = LANDS[region].leaf, l1 = l2 * 0.87f;
        m.tex = 5; m.box(V(cx - 0.08f, yo, cz - 0.08f), V(cx + 0.08f, yo + 0.5f, cz + 0.08f), WOOD_D, WOOD_D, 1, 0.8f);
        m.tex = 6; m.box(V(cx - 0.36f * s, yo + 0.42f, cz - 0.36f * s), V(cx + 0.36f * s, yo + 0.95f * s, cz + 0.36f * s), l2, l1, 1, 0.7f);
        m.box(V(cx - 0.24f * s, yo + 0.95f * s, cz - 0.24f * s), V(cx + 0.24f * s, yo + 1.35f * s, cz + 0.24f * s), l2 * 1.06f, l1 * 1.04f, 1, 0.75f); m.tex = 0;
    }
    void sea(vec3 at) {
        vec3 SEA_DEEP = air.deep, SEA_SHALLOW = air.shallow; int R0 = 34; int cx = (int)floorf(at.x), cz = (int)floorf(at.z); float y = SEA_Y;
        auto col = [&](int i, int j) { float s = 0; for (int dy = -2; dy <= 1; dy++) for (int dx = -2; dx <= 1; dx++) if (isLand(i + dx, j + dy)) s += (dx >= -1 && dx <= 0 && dy >= -1 && dy <= 0) ? 1.0f : 0.3f; return mix(SEA_DEEP, SEA_SHALLOW, tmin(1.0f, s / 2.2f)); };
        for (int j = cz - R0; j < cz + R0; j++) for (int i = cx - R0; i < cx + R0; i++) {
            vec3 c00 = col(i, j), c10 = col(i + 1, j), c11 = col(i + 1, j + 1), c01 = col(i, j + 1); vec3 n = V(0, 1, 0);
            m.v(V((float)i, y, (float)j), n, c00, 0.5f); m.v(V(i + 1.0f, y, (float)j), n, c10, 0.5f); m.v(V(i + 1.0f, y, j + 1.0f), n, c11, 0.5f);
            m.v(V((float)i, y, (float)j), n, c00, 0.5f); m.v(V(i + 1.0f, y, j + 1.0f), n, c11, 0.5f); m.v(V((float)i, y, j + 1.0f), n, c01, 0.5f);
        }
        // far ring so the sea reaches the horizon
        float r = (float)R0, F = 400; vec3 n = V(0, 1, 0); float x0 = cx - r, x1 = cx + r, z0 = cz - r, z1 = cz + r;
        m.quad(V(x0 - F, y, z0 - F), V(x1 + F, y, z0 - F), V(x1 + F, y, z0), V(x0 - F, y, z0), n, SEA_DEEP, 0.5f);
        m.quad(V(x0 - F, y, z1), V(x1 + F, y, z1), V(x1 + F, y, z1 + F), V(x0 - F, y, z1 + F), n, SEA_DEEP, 0.5f);
        m.quad(V(x0 - F, y, z0), V(x0, y, z0), V(x0, y, z1), V(x0 - F, y, z1), n, SEA_DEEP, 0.5f);
        m.quad(V(x1, y, z0), V(x1 + F, y, z0), V(x1 + F, y, z1), V(x1, y, z1), n, SEA_DEEP, 0.5f);
    }
    void foam() {
        int cx = (int)f->cam.x, cz = (int)f->cam.z; for (int y = tmax(0, cz - 45); y < tmin(lh, cz + 45); y++) for (int x = tmax(0, cx - 40); x < tmin(lw, cx + 40); x++) { if (!isLand(x, y)) continue;
            for (int d = 0; d < 4; d++) { if (isLand(x + DX[d], y + DY[d])) continue; float w = 0.12f + 0.05f * sinf(t * 1.7f + x * 0.9f + y * 1.3f), a = 0.45f, fy = SEA_Y + 0.04f;
                vec3 p0, p1; if (d == 0) { p0 = V((float)x, fy, (float)y); p1 = V(x + 1.0f, fy, (float)y); } else if (d == 2) { p0 = V((float)x, fy, y + 1.0f); p1 = V(x + 1.0f, fy, y + 1.0f); } else if (d == 1) { p0 = V(x + 1.0f, fy, (float)y); p1 = V(x + 1.0f, fy, y + 1.0f); } else { p0 = V((float)x, fy, (float)y); p1 = V((float)x, fy, y + 1.0f); }
                vec3 o = V(DX[d] * w, 0, DY[d] * w); vec3 c = V(a, a, a); g.v(p0, V(0, 1, 0), c, a); g.v(p1, V(0, 1, 0), c, a); g.v(p1 + o, V(0, 1, 0), V(0, 0, 0), 0); g.v(p0, V(0, 1, 0), c, a); g.v(p1 + o, V(0, 1, 0), V(0, 0, 0), 0); g.v(p0 + o, V(0, 1, 0), V(0, 0, 0), 0); } }
    }
    // a soft dark blob under things
    void shadow(vec3 c, float r, float a) { int n = 10; for (int i = 0; i < n; i++) { float a0 = 2 * PI * i / n, a1 = 2 * PI * (i + 1) / n; vec3 p = V(c.x, c.y + 0.006f, c.z); g.v(p, V(0, 1, 0), V(0, 0, 0), a); g.v(p + V(cosf(a0) * r, 0, sinf(a0) * r), V(0, 1, 0), V(0, 0, 0), 0); g.v(p + V(cosf(a1) * r, 0, sinf(a1) * r), V(0, 1, 0), V(0, 0, 0), 0); } }
    void glowBox(vec3 a, vec3 b2, float w, vec3 col) {   // additive slab along a segment, two crossed quads
        vec3 d = norm(b2 - a), cr = cross(d, V(0, 1, 0)), side, up;
        if (len(cr) < 1e-3f) { side = V(w, 0, 0); up = V(0, 0, w); } else { side = norm(cr) * w; up = V(0, w, 0); }
        vec3 c = col; g.quad(a - side, b2 - side, b2 + side, a + side, V(0, 1, 0), c, 0); g.quad(a - up, b2 - up, b2 + up, a + up, V(0, 1, 0), c, 0);
    }
    void halo(vec3 c, float r, vec3 col) {   // a star of crossed quads
        for (int k = 0; k < 3; k++) { float a = k * PI / 3; vec3 u = V(cosf(a) * r, 0, sinf(a) * r), v = V(0, r, 0); vec3 z = V(0, 0, 0);
            int n = 8; for (int i = 0; i < n; i++) { float a0 = 2 * PI * i / n, a1 = 2 * PI * (i + 1) / n; g.v(c, V(0, 1, 0), col, 0); g.v(c + u * cosf(a0) + v * sinf(a0), V(0, 1, 0), z, 0); g.v(c + u * cosf(a1) + v * sinf(a1), V(0, 1, 0), z, 0); } }
    }

    // a lily: shut it is a bud on the water, lit it opens into a pad you can stand on
    void lily(int x, int y, float open) {
        vec3 c = V(x + 0.5f, 0, y + 0.5f); float o = clampf(open, 0, 1), py = lerpf(SEA_Y + 0.03f, LILY_Y, o), r = lerpf(0.17f, 0.47f, o); vec3 pad = mix(hex(0x2f6b45), hex(0x6cc06a), o), pet = hex(0xf49ac8);
        if (o > 0.02f) m.cyl(V(c.x, SEA_Y - 0.1f, c.z), 0.06f, py - SEA_Y + 0.1f, 5, hex(0x3f7a4a), hex(0x3f7a4a));
        m.cyl(V(c.x, py - 0.07f, c.z), r * 0.85f, 0.07f, 8, pad, pad * 0.75f, PI / 8, 1, r);
        for (int k = 0; k < 8; k++) {   // petals: folded up into a bud, or lying flat round the rim
            float a = k * PI / 4; vec3 f = V(cosf(a), 0, sinf(a)), s = V(-f.z, 0, f.x), base = c + f * (r * 0.8f), tip = mix(c + V(0, 0.36f, 0), c + f * 0.62f + V(0, 0.07f, 0), o); base.y = py; tip.y += py;
            m.tri(base - s * (0.07f + 0.08f * o), base + s * (0.07f + 0.08f * o), tip, V(0, 1, 0), (k & 1) ? pet : pet * 0.88f, 1); }
        if (o > 0.1f) halo(V(c.x, py + 0.05f, c.z), 0.3f, pet * (0.12f * o));
    }
    void shell(vec3 c, int pair, int col, float yo) {   // light into one comes out of its twin
        vec3 k1 = pair ? hex(0x62d6cc) : hex(0xff9478), k2 = pair ? hex(0x2f9c98) : hex(0xd8604c), cream = hex(0xfff0da);
        m.tex = 4; m.cyl(V(c.x, yo, c.z), 0.38f, 0.09f, 8, STONE_T, STONE, PI / 8); m.tex = 0;
        float y = yo + 0.09f, r = 0.36f; for (int i = 0; i < 5; i++) { float h = 0.17f - i * 0.012f, r2 = r * 0.74f; float ox = 0.03f * sinf(i * 2.1f), oz = 0.03f * cosf(i * 2.1f); m.cyl(V(c.x + ox, y, c.z + oz), r, h, 8, (i & 1) ? k1 : cream, (i & 1) ? k2 : k1, i * 0.4f, 1, r2); y += h; r = r2; }
        for (int d = 0; d < 4; d++) { vec3 f = V((float)DX[d], 0, (float)DY[d]); m.obox(V(c.x, yo + 0.36f, c.z) + f * 0.27f, f, V(0, 1, 0), cross(f, V(0, 1, 0)), 0.04f, 0.09f, 0.11f, col ? mix(beamCol(col), V(1, 1, 1), 0.4f) : k2 * 0.5f, col ? 0.0f : 1.0f); }
        if (col) halo(V(c.x, yo + 0.42f, c.z), 0.5f + 0.05f * sinf(t * 6), beamCol(col) * 0.35f);
    }
    // an opal: milky, never quite one colour. Three chips on its plinth show the order colours change in
    void opal(vec3 c, float yo) {
        m.box(V(c.x - 0.34f, yo, c.z - 0.34f), V(c.x + 0.34f, yo + 0.07f, c.z + 0.34f), hex(0x5a5068), hex(0x453d54), 1, 0.8f);
        for (int k = 0; k < 3; k++) { float a = k * 2 * PI / 3 + PI / 6; m.cube(V(c.x + cosf(a) * 0.29f, yo + 0.1f, c.z + sinf(a) * 0.29f), 0.045f, 0.03f, 0.045f, beamCol(1 << k), 0); }
        float h = t * 0.5f; vec3 tint = mix(beamCol(1 << ((int)h % 3)), beamCol(1 << (((int)h + 1) % 3)), smooth01(h - floorf(h))), body = mix(hex(0xf4eefc), tint, 0.35f);
        float r[4] = { 0.17f, 0.31f, 0.27f, 0.08f }, y = yo + 0.1f; for (int k = 0; k < 3; k++) { m.cyl(V(c.x, y, c.z), r[k], 0.22f, 8, body, k & 1 ? body : body * 0.93f, k * 0.35f, 1, r[k + 1]); y += 0.22f; }
        halo(V(c.x, yo + 0.42f, c.z), 0.44f, tint * 0.16f);
    }
    void plate(int x, int y, bool down) {   // a brass-rimmed slab that sinks under a weight
        float h = down ? 0.02f : 0.09f, e = 0.1f; vec3 rim = hex(0x6b6257); m.quad(V(x + 0.06f, 0.012f, y + 0.06f), V(x + 0.94f, 0.012f, y + 0.06f), V(x + 0.94f, 0.012f, y + 0.94f), V(x + 0.06f, 0.012f, y + 0.94f), V(0, 1, 0), rim * 0.6f, 1);
        m.tex = 4; m.box(V(x + e, 0, y + e), V(x + 1 - e, h, y + 1 - e), down ? hex(0xf0c858) : hex(0xc8a24a), hex(0x8a6c2c), 1, 0.7f); m.tex = 0;
        if (down) halo(V(x + 0.5f, 0.1f, y + 0.5f), 0.55f, hex(0xffd35a) * 0.22f);
    }
    void sluice(int x, int y, float open) {   // a gate of iron bars between two posts; it drops into its sill when it opens
        vec3 iron = hex(0x566070), post = hex(0x8a4a3c); float o = clampf(open, 0, 1), top = lerpf(0.82f, 0.05f, o);
        m.box(V(x + 0.04f, 0, y + 0.04f), V(x + 0.96f, 0.03f, y + 0.96f), iron * 0.7f, iron * 0.6f);
        for (int k = 0; k < 4; k++) { float px = x + (k & 1 ? 0.84f : 0.0f), pz = y + (k & 2 ? 0.84f : 0.0f); m.box(V(px, 0, pz), V(px + 0.16f, 0.36f, pz + 0.16f), post * 1.2f, post); }
        for (int k = 0; k < 4; k++) for (int j = 0; j < 4; j++) { if (k > 0 && k < 3 && j > 0 && j < 3) continue; float px = x + 0.14f + k * 0.24f, pz = y + 0.14f + j * 0.24f; m.box(V(px - 0.04f, 0, pz - 0.04f), V(px + 0.04f, top, pz + 0.04f), iron * 1.6f, iron); }
        // one rail round the bars, so you see into it from above
        if (o < 0.9f) { float h = top - 0.16f; vec3 rt = iron * 1.4f, rs = iron * 0.85f; for (int k = 0; k < 2; k++) { float a = k * 0.74f; m.box(V(x + 0.09f, h - 0.04f, y + 0.09f + a), V(x + 0.91f, h + 0.04f, y + 0.17f + a), rt, rs); m.box(V(x + 0.09f + a, h - 0.04f, y + 0.09f), V(x + 0.17f + a, h + 0.04f, y + 0.91f), rt, rs); } }
    }
    void rope(vec3 a, vec3 b2) { vec3 p = a; for (int k = 1; k <= 4; k++) { float u = k / 4.0f; vec3 q = mix(a, b2, u); q.y -= 0.16f * sinf(u * PI); vec3 d = norm(q - p), s = norm(cross(d, V(0, 1, 0))); m.obox((p + q) * 0.5f, d, cross(s, d), s, len(q - p) * 0.5f + 0.01f, 0.022f, 0.022f, hex(0xd8c090)); p = q; } }
    void arrow(vec3 at, int dir) {   // the hint: which way to push
        vec3 f = V((float)DX[dir], 0, (float)DY[dir]), up = V(0, 1, 0), s = cross(f, up), c = at + f * (0.12f * sinf(t * 6)) + V(0, 1.15f, 0), gold = hex(0xffd35a);
        m.obox(c - f * 0.12f, f, up, s, 0.24f, 0.05f, 0.07f, gold, 0); for (int k = -1; k <= 1; k += 2) { vec3 a = norm(f * -1 + s * (float)k); m.obox(c + f * 0.32f + a * 0.17f, a, up, norm(cross(a, up)), 0.2f, 0.05f, 0.06f, gold, 0); }
        halo(c, 0.6f, gold * 0.25f);
    }
    void marker(vec3 at) { vec3 gold = hex(0xffd35a); float y = 0.5f + 0.1f * sinf(t * 5); m.gem(at + V(0, y + 0.6f, 0), 0.13f, 0.1f, 0.26f, 4, gold, t * 2, 0); for (int i = 0; i < 8; i++) { float a0 = 2 * PI * i / 8, a1 = 2 * PI * (i + 1) / 8; glowBox(at + V(cosf(a0) * 0.42f, 0.05f, sinf(a0) * 0.42f), at + V(cosf(a1) * 0.42f, 0.05f, sinf(a1) * 0.42f), 0.05f, gold * 0.6f); } }

    // ---------------- objects
    void crate(vec3 c, float yo) {
        float s = 0.4f, h = 0.8f; m.tex = 5; m.box(V(c.x - s, yo, c.z - s), V(c.x + s, yo + h, c.z + s), WOOD * 1.05f, WOOD, 1, 0.8f); m.tex = 0;
        float e = 0.07f, o = 0.008f;
        for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.f : -1.f, sz = (i & 2) ? 1.f : -1.f; vec3 p = V(c.x + sx * (s - e * 0.5f + o), 0, c.z + sz * (s - e * 0.5f + o)); m.box(V(p.x - e * 0.5f - o, yo, p.z - e * 0.5f - o), V(p.x + e * 0.5f + o, yo + h + o, p.z + e * 0.5f + o), WOOD_D, WOOD_D, 1, 0.85f); }
        m.box(V(c.x - s - o, yo + h - e, c.z - s - o), V(c.x + s + o, yo + h + o * 2, c.z - s + e), WOOD_D, WOOD_D, 1, 1); m.box(V(c.x - s - o, yo + h - e, c.z + s - e), V(c.x + s + o, yo + h + o * 2, c.z + s + o), WOOD_D, WOOD_D, 1, 1);
        m.box(V(c.x - s - o, yo + 0.36f, c.z - s - o), V(c.x + s + o, yo + 0.44f, c.z + s + o), WOOD_D * 1.1f, WOOD_D * 1.1f, 1, 1);
    }
    void bridge(int x, int y) {
        float x0 = x + 0.04f, x1 = x + 0.96f, z0 = y + 0.04f, z1 = y + 0.96f; m.tex = 5; m.box(V(x0, -1.0f, z0), V(x1, -0.14f, z1), WOOD * 0.95f, WOOD * 0.8f, 1, 0.6f); m.tex = 0;
        for (int k = 0; k < 3; k++) { float a = z0 + (z1 - z0) * k / 3 + 0.02f, b2 = z0 + (z1 - z0) * (k + 1) / 3 - 0.02f; vec3 c = (k & 1) ? WOOD * 1.08f : WOOD; m.quad(V(x0 + 0.02f, -0.135f, a), V(x1 - 0.02f, -0.135f, a), V(x1 - 0.02f, -0.135f, b2), V(x0 + 0.02f, -0.135f, b2), V(0, 1, 0), c, 1); }
    }
    void mirror(vec3 c, float angDeg, int kind, float yo) {   // kind 0 mirror, 1 half mirror, 2 turnstile, 3 tow mirror
        float a = angDeg * PI / 180; vec3 u = V(cosf(a), 0, sinf(a)), up = V(0, 1, 0), nn = norm(cross(u, up));
        if (kind == 3) { m.cyl(V(c.x, yo, c.z), 0.4f, 0.09f, 8, hex(0xe8e2d4), hex(0xd8503c), PI / 8); m.cyl(V(c.x, yo + 0.09f, c.z), 0.3f, 0.04f, 8, hex(0xd8c090), hex(0xb89c68), 0); }   // a buoy with a coil of rope
        else
        if (kind == 2) { m.cyl(V(c.x, yo, c.z), 0.44f, 0.14f, 8, hex(0xd9a7a0), hex(0xb98880), PI / 8); m.cyl(V(c.x, yo + 0.14f, c.z), 0.1f, 0.06f, 6, BRASS, BRASS * 0.8f); }
        else m.box(V(c.x - 0.36f, yo, c.z - 0.36f), V(c.x + 0.36f, yo + 0.08f, c.z + 0.36f), WOOD_D * 1.1f, WOOD_D, 1, 0.8f);
        float b0 = yo + (kind == 2 ? 0.2f : 0.08f), hh = 0.33f; vec3 pc = V(c.x, b0 + 0.06f + hh, c.z);
        vec3 frame = kind == 2 ? BRASS : kind == 3 ? hex(0x2f6fb0) : WOOD_D;
        for (int s = -1; s <= 1; s += 2) m.obox(pc + u * (0.5f * s), u, up, nn, 0.04f, hh + 0.08f, 0.06f, frame);
        m.obox(pc + V(0, hh + 0.06f, 0), u, up, nn, 0.54f, 0.035f, 0.055f, frame);
        m.obox(V(pc.x, b0 + 0.03f, pc.z), u, up, nn, 0.54f, 0.035f, 0.05f, frame);
        if (kind == 1) { vec3 gc = V(0.5f, 0.85f, 0.9f) * 0.45f; g.obox(pc, u, up, nn, 0.46f, hh, 0.012f, gc, 0); for (int k = 0; k < 6; k++) m.obox(pc + u * (-0.4f + k * 0.16f), u, up, nn, 0.01f, hh, 0.016f, V(0.8f, 0.95f, 1.0f)); }
        else { m.obox(pc, u, up, nn, 0.47f, hh, 0.03f, hex(0xb8d4ea), 0); m.obox(pc + up * 0.12f + u * 0.08f, u, up, nn, 0.28f, 0.035f, 0.032f, V(0.97f, 1, 1), 0); m.obox(pc - up * 0.1f - u * 0.15f, u, up, nn, 0.16f, 0.025f, 0.032f, V(0.9f, 0.96f, 1), 0); }
    }
    void prism(vec3 c, float yo) {
        m.box(V(c.x - 0.34f, yo, c.z - 0.34f), V(c.x + 0.34f, yo + 0.07f, c.z + 0.34f), WOOD_D * 1.1f, WOOD_D, 1, 0.8f);
        float r = 0.4f, y0 = yo + 0.07f, y1 = yo + 0.82f; vec3 p[3]; for (int i = 0; i < 3; i++) { float a = -PI / 2 + i * 2 * PI / 3 + 0.3f; p[i] = V(c.x + cosf(a) * r, 0, c.z + sinf(a) * r); }
        vec3 fc[3] = { hex(0xffd6e0), hex(0xd8ffd8), hex(0xd6e4ff) };
        for (int i = 0; i < 3; i++) { vec3 a = p[i], b2 = p[(i + 1) % 3]; vec3 n = norm(cross(b2 - a, V(0, 1, 0))) * -1; vec3 mid = (a + b2) * 0.5f; if (dot(n, mid - c) < 0) n = n * -1;
            m.quad2(V(a.x, y1, a.z), V(b2.x, y1, b2.z), V(b2.x, y0, b2.z), V(a.x, y0, a.z), n, fc[i], fc[i] * 0.85f, 1); }
        m.tri(V(p[0].x, y1, p[0].z), V(p[1].x, y1, p[1].z), V(p[2].x, y1, p[2].z), V(0, 1, 0), V(1, 1, 1), 1);
        // a thin rainbow on the top edge
        for (int i = 0; i < 3; i++) { vec3 a = p[i], b2 = p[(i + 1) % 3]; glowBox(V(a.x, y1 + 0.01f, a.z), V(b2.x, y1 + 0.01f, b2.z), 0.02f, beamCol(1 << i) * 0.5f); }
    }
    void filter(vec3 c, int col, float yo) {
        float s = 0.34f, h = 0.74f; vec3 fr = WOOD_D;
        for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.f : -1.f, sz = (i & 2) ? 1.f : -1.f; m.box(V(c.x + sx * s - 0.045f, yo, c.z + sz * s - 0.045f), V(c.x + sx * s + 0.045f, yo + h, c.z + sz * s + 0.045f), fr, fr, 1, 0.8f); }
        m.box(V(c.x - s - 0.05f, yo, c.z - s - 0.05f), V(c.x + s + 0.05f, yo + 0.08f, c.z + s + 0.05f), fr * 1.1f, fr, 1, 0.8f);
        for (int k = 0; k < 4; k++) { float e = 0.05f; vec3 lo = k == 0 ? V(c.x - s - e, 0, c.z - s - e) : k == 1 ? V(c.x - s - e, 0, c.z + s - e) : k == 2 ? V(c.x - s - e, 0, c.z - s - e) : V(c.x + s - e, 0, c.z - s - e);
            vec3 hi = k == 0 ? V(c.x + s + e, 0, c.z - s + e) : k == 1 ? V(c.x + s + e, 0, c.z + s + e) : k == 2 ? V(c.x - s + e, 0, c.z + s + e) : V(c.x + s + e, 0, c.z + s + e);
            m.box(V(lo.x, yo + h - 0.06f, lo.z), V(hi.x, yo + h, hi.z), fr * 1.1f, fr, 1, 0.8f); }
        vec3 bc = beamCol(col); float a = 0.5f; g.box(V(c.x - s, yo + 0.08f, c.z - s), V(c.x + s, yo + h - 0.06f, c.z + s), bc * a, bc * a, a, 1);
        // a few solid glints so the glass reads as glass
        m.box(V(c.x - s + 0.06f, yo + 0.5f, c.z - s - 0.002f), V(c.x - s + 0.2f, yo + 0.56f, c.z - s + 0.002f), mix(bc, V(1, 1, 1), 0.6f), mix(bc, V(1, 1, 1), 0.6f), 0, 1);
    }
    void emitter(vec3 c, int dir, int col, float yo) {
        m.tex = 4; m.box(V(c.x - 0.4f, yo, c.z - 0.4f), V(c.x + 0.4f, yo + 0.72f, c.z + 0.4f), STONE_T, STONE, 1, 0.7f);
        m.box(V(c.x - 0.43f, yo + 0.62f, c.z - 0.43f), V(c.x + 0.43f, yo + 0.8f, c.z + 0.43f), STONE_T * 1.05f, STONE * 1.02f, 1, 0.9f); m.tex = 0;
        vec3 f = V((float)DX[dir], 0, (float)DY[dir]), up = V(0, 1, 0), sd = cross(f, up); vec3 lc = c + V(0, 0.42f, 0) + f * 0.42f;
        m.obox(lc, f, up, sd, 0.08f, 0.17f, 0.17f, BRASS); vec3 bc = beamCol(col);
        m.obox(lc + f * 0.085f, f, up, sd, 0.01f, 0.12f, 0.12f, bc, 0); halo(lc + f * 0.1f, 0.3f + 0.03f * sinf(t * 7), bc * 0.4f);
    }
    void target(vec3 c, int want, int recv, float glow, int idx) {
        m.tex = 4; m.cyl(c, 0.34f, 0.18f, 8, STONE_T, STONE, PI / 8); m.cyl(c + V(0, 0.18f, 0), 0.24f, 0.08f, 8, STONE_T * 1.03f, STONE, PI / 8); m.tex = 0;
        float spin = t * (0.4f + glow * 1.6f) + idx; vec3 gc = V(0, 0.62f + 0.04f * sinf(t * 2 + idx), 0) + c;
        if (want) {
            vec3 bc = beamCol(want); vec3 col = mix(bc * 0.42f + V(0.08f, 0.08f, 0.1f), bc, glow);
            m.gem(gc, 0.17f, 0.3f, 0.2f, 6, col, spin, glow > 0.5f ? 0.0f : 1.0f);
            if (glow > 0.02f) { halo(gc, 0.55f * glow + 0.05f * sinf(t * 5), bc * (0.45f * glow)); }
        } else {   // the dark crystal: content in the dark, flashes red when light touches it
            float hit = glow; vec3 col = mix(hex(0x2a2238), V(1, 0.15f, 0.2f), hit * (0.6f + 0.4f * sinf(t * 14)));
            m.gem(gc, 0.17f, 0.3f, 0.2f, 6, col, spin * 0.3f, hit > 0.5f ? 0.0f : 1.0f); if (hit > 0.05f) halo(gc, 0.45f * hit, V(0.6f, 0.05f, 0.1f) * hit);
        }
        // what it is getting, if it is not what it wants: a ring on the pedestal
        if (recv && recv != want) { vec3 rc = beamCol(recv); for (int i = 0; i < 8; i++) { float a0 = 2 * PI * i / 8 + PI / 8, a1 = 2 * PI * (i + 1) / 8 + PI / 8; vec3 p0 = c + V(cosf(a0) * 0.36f, 0.12f, sinf(a0) * 0.36f), p1 = c + V(cosf(a1) * 0.36f, 0.12f, sinf(a1) * 0.36f); glowBox(p0, p1, 0.035f, rc * 0.5f); } }
    }
    void keeper(vec3 p, float yaw, float walk, float bob) {
        vec3 f = V(sinf(yaw), 0, cosf(yaw)), up = V(0, 1, 0), s = cross(up, f); p.y += bob;
        auto at = [&](float sx, float y, float fz) { return p + s * sx + V(0, y, 0) + f * fz; };
        vec3 coat = hex(0xffc42e), coatD = hex(0xe0a020), boots = hex(0x2f3550), skin = hex(0xf2c6a0), beard = hex(0xf4f1ea);
        float sw = sinf(walk) * 0.1f;
        m.obox(at(-0.09f, 0.1f, sw), s, up, f, 0.065f, 0.1f, 0.08f, boots); m.obox(at(0.09f, 0.1f, -sw), s, up, f, 0.065f, 0.1f, 0.08f, boots);
        m.obox(at(0, 0.38f, 0), s, up, f, 0.2f, 0.2f, 0.16f, coat); m.obox(at(0, 0.21f, 0), s, up, f, 0.22f, 0.04f, 0.18f, coatD);
        m.obox(at(-0.235f, 0.4f, -sw * 0.6f), s, up, f, 0.045f, 0.14f, 0.06f, coatD); m.obox(at(0.235f, 0.4f, sw * 0.6f), s, up, f, 0.045f, 0.14f, 0.06f, coatD);
        m.obox(at(0, 0.71f, 0), s, up, f, 0.15f, 0.14f, 0.14f, skin);
        m.obox(at(0, 0.62f, 0.12f), s, up, f, 0.13f, 0.07f, 0.04f, beard); m.obox(at(0, 0.69f, 0.145f), s, up, f, 0.035f, 0.025f, 0.02f, hex(0xe8a78a));
        m.obox(at(-0.065f, 0.75f, 0.142f), s, up, f, 0.022f, 0.028f, 0.01f, V(0.08f, 0.08f, 0.1f)); m.obox(at(0.065f, 0.75f, 0.142f), s, up, f, 0.022f, 0.028f, 0.01f, V(0.08f, 0.08f, 0.1f));
        m.obox(at(0, 0.86f, -0.03f), s, up, f, 0.22f, 0.025f, 0.24f, coat); m.obox(at(0, 0.93f, 0), s, up, f, 0.15f, 0.06f, 0.15f, coat);
        shadow(V(p.x, p.y - bob, p.z), 0.32f, 0.3f);
    }
    void door(vec3 c, int li, bool done, bool perfect, float yo) {
        if (perfect) for (int k = 0; k < 3; k++) { float a = t * 1.4f + k * 2 * PI / 3; m.gem(V(c.x + cosf(a) * 0.42f, yo + 0.98f, c.z + sinf(a) * 0.42f), 0.055f, 0.1f, 0.08f, 4, hex(0xfff0b0), a * 2, 0); }
        m.tex = 4; m.cyl(V(c.x, yo, c.z), 0.46f, 0.16f, 8, STONE_T, STONE, PI / 8); m.cyl(V(c.x, yo + 0.16f, c.z), 0.36f, 0.12f, 8, STONE_T * 1.04f, STONE, PI / 8);
        for (int i = 0; i < 4; i++) { float a = i * PI / 2 + PI / 4; vec3 pp = V(c.x + cosf(a) * 0.36f, yo, c.z + sinf(a) * 0.36f); m.box(pp - V(0.05f, 0, 0.05f), pp + V(0.05f, 0.62f, 0.05f), STONE_T, STONE, 1, 0.8f); } m.tex = 0;
        vec3 col = done ? hex(0xffd35a) : regionCol(li, t + li); vec3 gc = V(c.x, yo + 0.95f + 0.06f * sinf(t * 1.6f + li), c.z);
        m.gem(gc, 0.2f, 0.32f, 0.24f, 6, done ? col : col * 0.85f, t * (done ? 1.2f : 0.5f) + li, done ? 0.0f : 1.0f);
        if (done) { halo(gc, 0.6f, col * 0.35f); glowBox(gc, gc + V(0, 14, 0), 0.05f, col * 0.22f); }
        else halo(gc, 0.35f + 0.05f * sinf(t * 3 + li), col * 0.12f);
    }
    void lighthouse(vec3 c, bool lit) {
        float y = 0; int segs = 6; float h = 0.55f; for (int i = 0; i < segs; i++) { float r0 = 0.5f - i * 0.035f, r1 = 0.5f - (i + 1) * 0.035f; vec3 col = (i & 1) ? hex(0xd8453b) : hex(0xf5f1e8); m.cyl(V(c.x, y, c.z), r0, h, 10, col, col, 0, 1, r1); y += h; }
        m.cyl(V(c.x, y, c.z), 0.42f, 0.08f, 10, hex(0x3a3a44), hex(0x3a3a44)); y += 0.08f;
        vec3 lamp = lit ? hex(0xfff2b0) : hex(0x9fb8c4); m.cyl(V(c.x, y, c.z), 0.24f, 0.42f, 8, lamp, lamp, 0, lit ? 0.0f : 1.0f); y += 0.42f;
        m.cyl(V(c.x, y, c.z), 0.32f, 0.34f, 10, hex(0xd8453b), hex(0xb8352c), 0, 1, 0.02f);
        if (lit) { vec3 lc = V(c.x, y - 0.22f, c.z); halo(lc, 1.0f, hex(0xfff2b0) * 0.5f); float a = t * 1.1f; for (int k = 0; k < 2; k++) { float aa = a + k * PI; vec3 d = V(cosf(aa), -0.05f, sinf(aa)); glowBox(lc, lc + d * 30, 0.25f, hex(0xfff2b0) * 0.16f); glowBox(lc, lc + d * 30, 0.07f, hex(0xfff2b0) * 0.35f); } }
    }
    void beam(const Seg& s, float h) {
        vec3 a = V(s.x0, h, s.y0), b2 = V(s.x1, h, s.y1); vec3 c = beamCol(s.col); float fl = 0.85f + 0.15f * sinf(t * 23 + s.x0 * 3 + s.y0 * 5);
        vec3 d = norm(b2 - a), side = norm(cross(d, V(0, 1, 0))), up = V(0, 1, 0); vec3 mid = (a + b2) * 0.5f; float L = len(b2 - a) * 0.5f;
        m.obox(mid, d, up, side, L, 0.035f, 0.035f, mix(c, V(1, 1, 1), 0.45f), 0);
        glowBox(a, b2, 0.14f * fl, c * 0.30f); glowBox(a, b2, 0.3f, c * 0.08f);
        if (s.endKind) halo(b2, 0.18f + 0.05f * sinf(t * 17 + s.x1), c * 0.5f);
        // light spilled on the ground it passes over, stronger when the day is dim
        float k = 0.10f + 0.5f * (1 - air.light); vec3 z = V(0, 0, 0), sp = c * k; int n = (int)ceilf(L * 2); vec3 sd = V(side.x, 0, side.z) * 0.75f;
        for (int i = 0; i < n; i++) { vec3 p = a + d * (float)i, q = a + d * tmin(i + 1.0f, L * 2); vec3 mp = (p + q) * 0.5f; if (!isLand((int)floorf(mp.x), (int)floorf(mp.z))) continue; p.y = q.y = 0.02f;
            for (int e = -1; e <= 1; e += 2) { vec3 o = sd * (float)e; g.v(p, up, sp, 0); g.v(q, up, sp, 0); g.v(q + o, up, z, 0); g.v(p, up, sp, 0); g.v(q + o, up, z, 0); g.v(p + o, up, z, 0); } }
    }
};

static bool solidGround(u8 t) { return t != T_WATER && t != T_BRIDGE && t != T_LILY; }
static void buildFrame(Frame& fr, float dt) {
    fr.clear(); Scene S; S.f = &fr; S.m.o = &fr.world; S.g.o = &fr.glow; S.t = G.time;
    Game& g = G; bool puzzle = g.mode == Game::PUZZLE; S.air = g.air; vec3 SKY_TOP = g.air.sky, FOG = g.air.fog; fr.light = g.air.light;
    // land mask
    if (puzzle) { S.lw = g.b.w; S.lh = g.b.h; S.land.assign(S.lw * S.lh, 0); for (int i = 0; i < S.lw * S.lh; i++) S.land[i] = solidGround(g.b.terr[i]); }
    else { S.lw = g.hub.w; S.lh = g.hub.h; S.land.assign(S.lw * S.lh, 0); for (int i : g.hub.land) S.land[i] = solidGround(g.hub.terr[i]) && g.riseP[i] > 0.98f; }
    // camera
    float yaw = g.camYaw * PI / 2, pitch = 0.92f; vec3 look = V(sinf(yaw), 0, -cosf(yaw));
    vec3 at = g.camAt + V(0, 0.2f, 0); vec3 eye = at - look * (cosf(pitch) * g.camDist) + V(0, sinf(pitch) * g.camDist, 0);
    float aspect = (float)R.W / tmax(1, R.H); float fov = 0.62f; if (aspect < 1.3f) fov = 2 * atanf(tanf(fov * 0.5f) * 1.3f / aspect);
    fr.vp = mmul(perspective(fov, aspect, 0.3f, 300), lookAt(eye, at, V(0, 1, 0))); fr.cam = eye; fr.time = g.time; fr.sun = norm(V(-0.5f, 0.8f, 0.42f)); fr.fog = FOG;
    fr.fogNear = g.camDist * 1.1f; fr.fogFar = g.camDist * 2.6f;
    // sky: a vertical gradient behind everything
    { Ui u; u.o = &fr.sky; u.W = 1; u.H = 1; int n = 8; for (int i = 0; i < n; i++) { float y0 = i / (float)n, y1 = (i + 1) / (float)n; vec3 c = mix(SKY_TOP, FOG, smooth01(y0 * 1.6f)); u.rect(0, y0, 1, y1 - y0 + 0.001f, c, 1); } }
    S.sea(at);
    float e = smooth01(g.animT);
    // the pieces on a board: shared by the puzzles and the hub
    auto o0 = [](const Board& b, int i) { return b.obj[i].type != O_NONE || i == b.idx(b.px, b.py); };   // something on it
    auto drawObjs = [&](Board& b, const Trace& tr, bool hub) {
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            if (hub && (fabsf(x - at.x) > 32 || fabsf(y - at.z) > 28)) continue;   // lost in the fog
            int i = b.idx(x, y); if (b.terr[i] == T_LILY) S.lily(x, y, g.open[i]); if (b.terr[i] == T_BRIDGE &&!(g.animT < 1 && g.fx.sank && g.fx.objTo == i)) S.bridge(x, y);
            if (b.terr[i] == T_PLATE) S.plate(x, y, o0(b, i)); if (b.terr[i] == T_SLUICE) S.sluice(x, y, g.open[i]);
            const Obj& o = b.obj[i]; if (!o.type || (hub && g.riseP[i] <= 0)) continue; vec3 c = Game::cellC(x, y); float yo = 0;
            if (g.animT < 1 && g.fx.towed && g.fx.towTo == i) c = mix(Game::cellC(g.fx.towFrom % b.w, g.fx.towFrom / b.w), c, e);
            if (g.animT < 1 && g.fx.pushed && !g.fx.sank && g.fx.objTo == i) { vec3 fc = Game::cellC(g.fx.objFrom % b.w, g.fx.objFrom / b.w); c = mix(fc, c, e); }
            if (hub && g.riseP[i] < 1) { float q = smooth01(tmax(0.0f, g.riseP[i])); yo = -2.2f * (1 - q); }
            switch (o.type) {
            case O_EMIT: S.emitter(c, o.ori, o.col, yo); break;
            case O_GATE: S.door(c, o.ori, g.pr.solved[o.ori], g.perfect(o.ori), yo); break;
            case O_SHELL: { int col = 0; for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_SHELL && b.obj[k].ori == o.ori) col |= tr.pass[k]; S.shell(c, o.ori, col, yo); S.shadow(c, 0.52f, 0.15f); } break;
            case O_TARGET: { int recv = tr.recv[i]; if (hub) { int gi = g.hub.zone[i] - 1; if (gi >= 0 && g.pr.gates[gi]) recv = o.col; } S.target(c, o.col, recv, g.glowLvl[i], i); } break;
            case O_CRATE: S.crate(c, yo); S.shadow(c, 0.55f, 0.2f); break;
            case O_MIRROR: S.mirror(c, o.ori ? 45.0f : -45.0f, 0, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_SPLIT: S.mirror(c, o.ori ? 45.0f : -45.0f, 1, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_TURN: S.mirror(c, g.turnDisp[i], 2, yo); break;
            case O_TOW: S.mirror(c, o.ori ? 45.0f : -45.0f, 3, yo); S.shadow(c, 0.5f, 0.15f);
                if (abs(x - b.px) + abs(y - b.py) == 1) S.rope(c + V(0, 0.2f, 0), g.playerPos() + V(0, 0.3f, 0)); break;   // the rope shows it would follow you
            case O_OPAL: S.opal(c, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_PRISM: S.prism(c, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_FILTER: S.filter(c, o.col, yo); S.shadow(c, 0.5f, 0.15f); break;
            }
        }
        if (g.animT < 1 && g.fx.sank) {   // the crate sliding in and going under
            vec3 a = Game::cellC(g.fx.objFrom % b.w, g.fx.objFrom / b.w), c = Game::cellC(g.fx.objTo % b.w, g.fx.objTo / b.w); float k = smooth01(g.animT * 1.4f), s2 = smooth01((g.animT - 0.35f) / 0.65f);
            S.crate(mix(a, c, k), -0.94f * s2);
        }
        for (const Seg& s : tr.segs) if (!hub || fabsf(s.x0 - at.x) < 45) S.beam(s, 0.42f);
        const Hint& hi = g.hint; if (hi.inHub == hub && (hi.kind == Hint::PUSH || hi.kind == Hint::STAND)) {
            int hx = hi.cell % hi.b.w + (hub ? hi.gx : 0), hy = hi.cell / hi.b.w + (hub ? hi.gy : 0);
            if (hi.kind == Hint::PUSH) S.arrow(Game::cellC(hx, hy), hi.dir); else S.marker(Game::cellC(hx, hy)); }
    };
    if (puzzle) {
        Board& b = g.b; int reg = regionOfLevel(g.cur); const Land& L = LANDS[reg];
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            int i = b.idx(x, y); u8 t = b.terr[i];
            if (solidGround(t)) S.groundTile(x, y, 0, L, false, 0, t == T_ICE);
            if (t == T_WALL) S.rock(x, y, 0); if (t == T_TREE) S.tree(x, y, 0, reg);
        }
        drawObjs(b, g.tr, false);
    } else {
        HubMap& h = g.hub;
        for (int i : h.land) {
            int x = i % h.w, y = i / h.w; u8 t = h.terr[i], dc = h.deco[i]; float p = g.riseP[i]; if (p <= 0 || !solidGround(t) || fabsf(x - at.x) > 32 || fabsf(y - at.z) > 28) continue;
            float yo = 0; if (p < 1) { float q = smooth01(p); yo = -2.2f * (1 - q) + sinf(q * PI) * 0.08f; }
            int reg = h.reg[i]; bool free = t == T_GROUND && !h.obj[i].type && !h.zone[i] && !dc; S.groundTile(x, y, yo, LANDS[reg], reg != 4 && reg != 7 && (dc == D_FLOWER || (free && (hash2(x, y, 5) & 15) == 0)), 3, t == T_ICE);
            bool lit = g.pr.gates[reg];   // a lighthouse shines once the gate beside it is open
            if (t == T_TREE) S.tree(x, y, yo, reg);
            else if (dc == D_LIGHT) { if (p >= 1) S.lighthouse(Game::cellC(x, y), lit); }
            else if (t == T_WALL) S.rock(x, y, yo);
            else if (dc == D_PAD) { vec3 cc = Game::cellC(x, y); S.m.tex = 4; S.m.cyl(cc, 0.4f, 0.05f, 10, STONE_T, STONE); S.m.tex = 0; if (lit) S.halo(cc + V(0, 0.1f, 0), 0.5f + 0.1f * sinf(g.time * 3), hex(0xfff2b0) * 0.3f); }
        }
        drawObjs(g.hb, g.htr, true);
    }
    S.foam();
    // the keeper
    vec3 pp = g.playerPos(); float walk = g.animT < 1 ? g.animT * PI * 2 : 0; float bob = g.animT < 1 ? fabsf(sinf(g.animT * PI)) * 0.06f : 0.012f * sinf(g.time * 2.5f);
    S.keeper(pp, g.faceYaw, walk, bob);
    // particles
    for (const Particle& p : g.parts) { float k = p.grav > 0 ? p.life / p.max : tmin(1.0f, tmin(p.life, p.max - p.life) * 3); S.g.cube(p.p, p.size, p.size, p.size, p.c * k, p.solid * k); }

    // ---------------- screen
    // whole pixels only: at 240 lines the font is drawn 1:1 and the screen does the scaling
    Ui u; u.o = &fr.ui; u.W = (float)R.W; u.H = (float)R.H; float px = tmax(1.0f, floorf(R.H / 200.0f)); float pad = px * 5;
    vec3 white = V(1, 1, 1), soft = V(0.92f, 0.96f, 1.0f), gold = hex(0xffd35a);
    auto hintText = [&](float y) {
        static const char* say[6] = { 0, "thinking...", "push it that way", "go and stand there", "there is no way to finish from here. undo a little", "too far ahead to see from here" };
        const char* s = g.hint.kind == Hint::PUSH && g.hint.turn ? "give that one a turn" : g.hint.kind == Hint::PUSH && g.hint.tow ? "walk that way and tow it along" : say[g.hint.kind]; if (s) u.textC(s, u.W * 0.5f, y, px, gold); };
    if (g.mode == Game::TITLE) {
        u.rect(0, 0, u.W, u.H, V(0.05f, 0.1f, 0.2f), 0.25f);
        float big = px * 4; u.textC("KRANG", u.W * 0.5f, u.H * 0.2f, big, white);
        u.textC("a lighthouse keeper's puzzles", u.W * 0.5f, u.H * 0.2f + big * 9, px, soft);
        if (fmodf(g.time, 1.2f) < 0.85f) u.textC("press any key", u.W * 0.5f, u.H * 0.72f, px, gold);
        u.textC("arrows move  z undo  r reset  h hint  tab map  esc leave", u.W * 0.5f, u.H - pad - px * 7, px, soft, 0.85f);
    } else if (g.mode == Game::HUB) {
        auto inRegion = [&](int r, bool perfect) { int n = 0; for (int i = 0; i < NLEVELS; i++) n += LEVELS[i].region == r && (perfect ? g.perfect(i) : g.pr.solved[i]); return n; };
        u.rect(0, 0, u.W, pad * 2 + px * (g.nPerfect() ? 18 : 7), V(0.03f, 0.05f, 0.12f), 0.35f);
        char s[96]; int hr = g.here(); snprintf(s, sizeof s, "%s  %d/%d", REGION_NAME[hr], inRegion(hr, false), regionCount(hr)); u.text(s, pad, pad, px, white);
        snprintf(s, sizeof s, "crystals %d/%d", g.nSolved(), NLEVELS); u.text(s, u.W - pad - Ui::textW(s, px), pad, px, soft);
        if (g.nPerfect()) { snprintf(s, sizeof s, "perfect %d", g.nPerfect()); u.text(s, u.W - pad - Ui::textW(s, px), pad + px * 11, px, gold); }
        int d = g.facingDoor(), gi = g.inGate();
        if (g.map) {   // the chart
            u.rect(0, 0, u.W, u.H, V(0.03f, 0.05f, 0.12f), 0.8f); u.textC("THE CHART", u.W * 0.5f, pad * 2, px * 2, gold); int top = g.farthest(); float w = px * 230, x0 = u.W * 0.5f - w * 0.5f, y = pad * 2 + px * 24;
            for (int r = 0; r < NREGIONS; r++, y += px * 12) {
                bool up = r <= top, sel = r == g.mapSel; int n = inRegion(r, false), of = regionCount(r), pf = inRegion(r, true); if (sel) u.rect(x0 - px * 6, y - px * 2, w + px * 12, px * 11, V(0.25f, 0.45f, 0.7f), 0.6f);
                u.text(up ? REGION_NAME[r] : "- - -", x0, y, px, up ? (n == of ? gold : white) : soft * 0.5f); if (!up) continue;
                snprintf(s, sizeof s, "%d/%d", n, of); u.text(s, x0 + px * 110, y, px, n == of ? gold : soft); if (pf) { snprintf(s, sizeof s, "%d perfect", pf); u.text(s, x0 + w - Ui::textW(s, px), y, px, gold); } }
            u.textC("up down choose   enter go there   tab close", u.W * 0.5f, u.H - pad - px * 9, px, soft);
        }
        else if (d >= 0 && g.animT >= 1) { char t[96]; snprintf(t, sizeof t, "%s  %s", levelLabel(d), LEVELS[d].name); float y = u.H - pad - px * 24; u.rect(0, y - px * 4, u.W, u.H - y + px * 4, V(0.03f, 0.05f, 0.12f), 0.55f); u.textC(t, u.W * 0.5f, y, px * 2, g.pr.solved[d] ? gold : white);
            if (g.perfect(d)) snprintf(t, sizeof t, "perfect, %d moves", g.best[d]); else if (g.best[d]) snprintf(t, sizeof t, "your best %d moves, it can be done in %d", g.best[d], PAR[d]); else snprintf(t, sizeof t, g.pr.solved[d] ? "lit. walk in to play again" : "walk in");
            u.textC(t, u.W * 0.5f, y + px * 18, px, soft, 0.9f); }
        else if (gi >= 0) {
            int want = g.hub.obj[g.hub.gate[gi].crystal].col; char gn[48]; snprintf(gn, sizeof gn, "the gate of %s", REGION_NAME[gi]);
            char t[96]; float y = u.H - pad - px * 24; u.rect(0, y - px * 4, u.W, u.H - y + px * 4, V(0.03f, 0.05f, 0.12f), 0.55f); u.textC(gn, u.W * 0.5f, y, px * 2, g.pr.gates[gi] ? gold : white);
            if (g.pr.gates[gi]) snprintf(t, sizeof t, "open. it stays open, so r can put the pieces back"); else snprintf(t, sizeof t, "its crystal wants %s light.  z undo  r reset  h hint", colName(want));
            u.textC(t, u.W * 0.5f, y + px * 18, px, soft, 0.9f); hintText(u.H - pad - px * 36);
        }
        if (g.escArmed) u.textC("esc again to quit", u.W * 0.5f, pad + px * 12, px, white);
        if (g.msgT > 0 && !g.map) u.textC(g.msg, u.W * 0.5f, u.H * 0.3f, px, gold, tmin(1.0f, g.msgT));
    } else if (g.mode == Game::PUZZLE) {
        char s[96]; snprintf(s, sizeof s, "%s  %s", levelLabel(g.cur), LEVELS[g.cur].name); u.text(s, pad, pad, px * 2, white);
        snprintf(s, sizeof s, "lit %d/%d", g.tr.lit, g.tr.targets); u.text(s, u.W - pad - Ui::textW(s, px), pad, px, g.tr.lit == g.tr.targets ? gold : soft);
        snprintf(s, sizeof s, "moves %d", g.b.n); u.text(s, u.W - pad - Ui::textW(s, px), pad + px * 11, px, soft, 0.85f);
        u.text("z undo  r reset  h hint  q e turn  esc leave", pad, u.H - pad - px * 7, px, soft, 0.75f); hintText(u.H - pad - px * 22);
        if (g.won) { float a = tmin(1.0f, g.wonT * 2), y = u.H * 0.17f; bool pf = g.b.n <= PAR[g.cur]; u.rect(0, y - px * 5, u.W, px * 63, V(0.03f, 0.05f, 0.12f), 0.55f * a); u.textC(pf ? "PERFECT" : "LIT", u.W * 0.5f, y, px * 4, gold, a);
            if (pf) snprintf(s, sizeof s, "%d moves. it can't be done in fewer", g.b.n); else snprintf(s, sizeof s, "%d moves%s. it can be done in %d", g.b.n, g.newBest && g.pr.solved[g.cur] ? ", your best yet" : "", PAR[g.cur]);
            u.textC(s, u.W * 0.5f, y + px * 34, px, white, a); if (g.wonT > 0.8f) u.textC("press any key", u.W * 0.5f, y + px * 47, px, soft, a * 0.8f); }
    } else if (g.mode == Game::ENDING) {
        float a = tmin(1.0f, g.endT * 0.5f); u.rect(0, 0, u.W, u.H, V(0.02f, 0.03f, 0.08f), a * 0.25f);
        u.textC(g.finalEnd ? "THE OTHER LIGHT ANSWERS" : "THE LIGHT IS KEPT", u.W * 0.5f, u.H * 0.2f, px * (g.finalEnd ? 2 : 3), gold, a);
        if (g.endT > 2) u.textC(g.finalEnd ? (g.nSolved() == NLEVELS ? "every crystal lit, end to end. thank you for playing" : "two lights, one sea. thank you for playing") : "but its beam has found something out past the edge of the map", u.W * 0.5f, u.H * 0.2f + px * 30, px, white, tmin(1.0f, (g.endT - 2)));
        if (g.finalEnd && g.endT > 3) { char s[96]; snprintf(s, sizeof s, "%d of %d puzzles, %d perfect", g.nSolved(), NLEVELS, g.nPerfect()); u.textC(s, u.W * 0.5f, u.H * 0.2f + px * 42, px, gold); }
        if (g.endT > 4) u.textC("press any key", u.W * 0.5f, u.H * 0.2f + px * 54, px, soft, 0.8f);
    }
    if (g.fade > 0) u.rect(0, 0, u.W, u.H, V(0.85f, 0.94f, 1.0f), smooth01(g.fade));
    (void)dt;
}

// ---------------------------------------------------------------- window
static WINDOWPLACEMENT g_wp = { sizeof(g_wp) };
static void toggleFullscreen() {
    DWORD st = GetWindowLong(g_hwnd, GWL_STYLE);
    if (st & WS_OVERLAPPEDWINDOW) { MONITORINFO mi = { sizeof(mi) }; if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp); SetWindowPos(g_hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    if (g_rinit) R.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CLOSE: g_running = false; return 0;
    case WM_SIZE: if (g_rinit) R.dirty = true; return 0;
    case WM_KILLFOCUS: memset(keyDown, 0, sizeof keyDown); return 0;
    case WM_SYSKEYDOWN: if (wp == VK_F4) { g_running = false; return 0; } if (wp == VK_RETURN) { toggleFullscreen(); return 0; } // fallthrough
    case WM_KEYDOWN: keyDown[wp & 255] = true; if (!(lp & (1 << 30))) { if (wp == VK_F11) toggleFullscreen(); else if (wp == 'M') A.musicOn = A.musicOn > 0 ? 0.0f : 1.0f; else keyQ.push_back((int)wp); } return 0;
    case WM_KEYUP: case WM_SYSKEYUP: keyDown[wp & 255] = false; return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* sl = strrchr(exe, '\\'); if (sl) sl[1] = 0; else exe[0] = 0;
    char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%skrang.log", exe); g_log = fopen(lp, "w");
    snprintf(G.savePath, sizeof G.savePath, "%skrang.sav", exe); G.noSave = false;
    // command line, for screenshots: --shot file.png --frames N --level 5-7 --moves URDL --hint --gates N (open, with everything before them solved)
    // --solved N --region N --pos x,y --hubmoves URDL --map --cam N. Also --fresh to ignore the save, and --selftest.
    int argc = 0; LPWSTR* wv = CommandLineToArgvW(GetCommandLineW(), &argc); std::vector<std::string> args; for (int i = 1; i < argc; i++) { char b[512]; WideCharToMultiByte(CP_UTF8, 0, wv[i], -1, b, 512, 0, 0); args.push_back(b); }
    std::string shot, moves, hubMoves; int frames = 40, nsolved = -1, ngates = -1, posX = -1, posY = -1, cam = 0, region = 0; std::string level; bool fresh = false, hintShot = false, chart = false;
    for (size_t i = 0; i < args.size(); i++) { const std::string& a = args[i]; bool more = i + 1 < args.size();
        if (a == "--hint") hintShot = true; else if (a == "--map") chart = true; else if (a == "--region" && more) region = atoi(args[++i].c_str()) - 1; else if (a == "--shot" && more) shot = args[++i]; else if (a == "--frames" && more) frames = atoi(args[++i].c_str()); else if (a == "--level" && more) level = args[++i];
        else if (a == "--moves" && more) moves = args[++i]; else if (a == "--solved" && more) nsolved = atoi(args[++i].c_str()); else if (a == "--fresh") fresh = true;
        else if (a == "--pos" && more) sscanf(args[++i].c_str(), "%d,%d", &posX, &posY); else if (a == "--cam" && more) cam = atoi(args[++i].c_str());
        else if (a == "--gates" && more) ngates = atoi(args[++i].c_str()); else if (a == "--hubmoves" && more) hubMoves = args[++i]; }
    for (const std::string& a : args) if (a == "--selftest") { static SelfTest t; int r = t.run(exe); if (g_log) fclose(g_log); ExitProcess(r); }
    bool shotMode = !shot.empty(); if (shotMode) G.noSave = true;

    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "krang"; RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("krang", "KRANG", WS_OVERLAPPEDWINDOW | (shotMode ? 0 : WS_VISIBLE), CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);   // screenshots are taken without showing a window
    R.init(g_hwnd, hi); g_rinit = true; if (!shotMode) A.init();
    if (!fresh && !shotMode) G.load(); else { memset(&G.pr, 0, sizeof G.pr); memset(G.best, 0, sizeof G.best); }
    if (ngates >= 0) { for (int i = 0; i < NGATES; i++) G.pr.gates[i] = i < ngates; for (int i = 0; i < NLEVELS; i++) G.pr.solved[i] = regionOfLevel(i) < ngates; G.pr.kept = ngates > LIGHT_REGION; }
    if (nsolved >= 0) for (int i = 0; i < NLEVELS; i++) G.pr.solved[i] = i < nsolved;
    if (shotMode && region >= 0 && region < NREGIONS && regionUp(region, G.pr)) G.home = region;
    G.init(); if (shotMode) G.mode = Game::HUB; if (chart) { G.map = true; G.mapSel = G.here(); }
    if (posX >= 0) { G.hb.px = G.fromX = posX; G.hb.py = G.fromY = posY; G.camAt = V(posX + 0.5f, 0, posY + 0.5f); G.air = AIRS[G.here()]; G.syncHubAnim(); }
    for (char c : hubMoves) { int d = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; G.hubMove(d); G.animT = 1; }
    G.camRot = cam; G.camYaw = (float)cam;
    if (!level.empty()) { int li = -1; for (int i = 0; i < NLEVELS; i++) if (level == levelLabel(i)) li = i; if (li >= 0) { G.enterPuzzle(li); for (char c : moves) { int d = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; G.puzzleMove(d); G.animT = 1; } for (int k = 0; k < G.b.w * G.b.h; k++) G.open[k] = Game::openNow(G.b, G.tr, k) ? 1.0f : 0.0f; if (hintShot) { G.askHint(); while (G.hint.kind == Hint::LOOKING) { Sleep(5); G.hint.poll(); } } } }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); Frame fr; int frame = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.05f); if (shotMode) dt = 1 / 60.0f;
        G.update(dt); buildFrame(fr, dt);
        if (shotMode && frame == frames) strncpy(R.shotPath, shot.c_str(), sizeof R.shotPath - 1);
        R.draw(fr); frame++;
        if (shotMode && frame > frames) break;
    }
    if (G.mode != Game::TITLE) G.save();   // remembers the region you were in
    G.hint.cancel(); A.shutdown(); R.shutdown(); return 0;
}
