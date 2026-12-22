// KRANG - a lighthouse keeper's laser puzzles on chunky islands. Raw Win32 + Vulkan 1.3, no libraries.
// main.cpp: window, input, the hub, the puzzles, drawing every frame, saving.
#include "levels.h"
#include "par.h"
#include "mesh.h"
#include "audio.h"

static FILE* g_log;
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); logf_("FATAL %s", b); MessageBoxA(0, b, "KRANG", MB_OK | MB_ICONERROR); ExitProcess(1); }

static Renderer R; static Audio A; static HWND g_hwnd; static bool g_running = true, g_rinit = false;
static bool keyDown[256]; static std::vector<int> keyQ;

// ---------------------------------------------------------------- palette
// every part of the world has its own ground, sea, sky and light
struct Land { vec3 g1, g2, side, d1, d2, leaf; };
struct Air { vec3 deep, shallow, sky, fog; float light; };
static const Land LANDS[7] = {
    { hex(0x86c64e), hex(0x79bb46), hex(0x5f9a3a), hex(0xb58250), hex(0x8e6240), hex(0x4fa544) },   // the shore
    { hex(0xd2b44e), hex(0xc6a745), hex(0xa8822e), hex(0xb07a48), hex(0x875a38), hex(0xd9782c) },   // the glasshouse coast: autumn
    { hex(0x5fc79c), hex(0x53ba90), hex(0x3c9474), hex(0xa98a68), hex(0x7f664e), hex(0x2f9484) },   // the prism isles
    { hex(0xab9dd2), hex(0x9e8fc8), hex(0x7a6ba6), hex(0x8f7f86), hex(0x6a5c66), hex(0x6d5bb0) },   // the reach: heather
    { hex(0xeef4fa), hex(0xe0eaf4), hex(0xb8cbe0), hex(0x8d9bb0), hex(0x6a788f), hex(0x5f8f86) },   // the frost
    { hex(0x5f9158), hex(0x54844f), hex(0x3f6a42), hex(0x6f6148), hex(0x524735), hex(0x3d7a52) },   // the pond, at dusk
    { hex(0xf0d59a), hex(0xe6c98c), hex(0xd0ad6c), hex(0xc59a62), hex(0x9c7446), hex(0x7fae52) },   // the echo coast, at sundown
};
static const Air AIRS[7] = {
    { hex(0x2b86ad), hex(0x63cfc8), hex(0x5e9fe0), hex(0xbfe0ee), 1.0f },
    { hex(0x2f7f9c), hex(0x74c6b4), hex(0x7fa8d0), hex(0xe8dcc0), 1.0f },
    { hex(0x2a7fb8), hex(0x6adbd8), hex(0x5aa6e8), hex(0xc4ecec), 1.0f },
    { hex(0x3a6ca8), hex(0x8fbfe0), hex(0x7f8fd8), hex(0xd6d4f0), 0.97f },
    { hex(0x1f5f8a), hex(0x7cc4dc), hex(0x8fb3d6), hex(0xdfeaf2), 0.97f },
    { hex(0x1d3f58), hex(0x2f746e), hex(0x2c2f5a), hex(0x4a4f78), 0.62f },
    { hex(0x2a7f9b), hex(0x7bd0bc), hex(0xf08a68), hex(0xffd2a8), 0.92f },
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
    switch (regionOfLevel(i)) { case 0: return hex(0xf2f6ff); case 1: return hex(0xff9ad5); case 2: return beamCol(1 + ((int)(t * 1.5f) % 6)); case 3: return hex(0xffb35a); case 4: return hex(0x8fdcff); case 5: return hex(0xff8fd0); default: return hex(0xff8f7a); }
}

struct Particle { vec3 p, v, c; float life, max, size, grav, solid; };   // solid: 1 covers what is behind it, 0 adds light

// a hint is just the solver, run on another thread from wherever the board is now
struct Hint {
    enum Kind { NONE, LOOKING, PUSH, STAND, DEAD, CAPPED } kind; int cell, dir; bool turn; bool inHub; int gx, gy;   // gx, gy: where a gate's box sits in the hub
    Board b; CellLit goal; bool useGoal; HANDLE th; volatile bool stop; volatile LONG done; SolveResult r;
    static DWORD WINAPI run(LPVOID p) { Hint* h = (Hint*)p; h->r = h->useGoal ? solve(h->b, 2000000, h->goal, &h->stop) : solve(h->b, 2000000, AllLit(), &h->stop); InterlockedExchange(&h->done, 1); return 0; }
    void cancel() { if (th) { stop = true; WaitForSingleObject(th, INFINITE); CloseHandle(th); th = 0; } kind = NONE; }
    void start() { stop = false; done = 0; kind = LOOKING; th = CreateThread(0, 0, run, this, 0, 0); if (!th) kind = NONE; }
    void poll() {
        if (!th || !done) return; WaitForSingleObject(th, INFINITE); CloseHandle(th); th = 0;
        if (!r.found) { kind = r.capped ? CAPPED : DEAD; return; }
        static Board t; t = b; kind = STAND; cell = t.idx(t.px, t.py);
        for (char c : r.path) { int d = moveDir(c); MoveFx f = tryMove(t, d); if (f.pushed || f.rotated) { kind = PUSH; turn = f.rotated; cell = f.rotated ? f.rotCell : f.objFrom; dir = d; return; } cell = t.idx(t.px, t.py); }
    }
};

// ---------------------------------------------------------------- game state
struct Game {
    enum Mode { TITLE, HUB, PUZZLE, ENDING } mode;
    float time; u32 rng;
    Prog pr; int best[32]; char savePath[MAX_PATH]; bool noSave;   // best: fewest moves you have managed, 0 = not solved yet
    Hint hint; Air air; float open[MAXC]; bool finalEnd, newBest;
    // hub: a board like any puzzle's, with doors and gate courtyards on it
    HubMap hub; Board hb; std::vector<Board> hundo; Trace htr; float riseP[MAXC]; float riseFocusT; vec3 riseFocus;
    // puzzle
    int cur; Board start, b; std::vector<Board> undo; Trace tr; bool won; float wonT; u8 prevOk[MAXC]; float glowLvl[MAXC], turnDisp[MAXC];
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

    // the save: a line of keys (puzzles, gates, ! for the first light), then one line per puzzle with your fewest moves
    void load() {
        memset(&pr, 0, sizeof pr); memset(best, 0, sizeof best); FILE* f = fopen(savePath, "rb"); if (!f) return; char s[128] = "";
        if (fgets(s, sizeof s, f)) for (char* p = s; *p; p++) { int i = levelIndex(*p), g = findIn(GATE_SAVE, *p); if (i >= 0) pr.solved[i] = true; if (g >= 0) pr.gates[g] = true; if (*p == '!') pr.kept = true; }
        while (fgets(s, sizeof s, f)) { char k; int n; if (sscanf(s, "%c %d", &k, &n) == 2) { int i = levelIndex(k); if (i >= 0 && n > 0 && pr.solved[i]) best[i] = n; } }
        fclose(f);
    }
    void save() {
        if (noSave) return; FILE* f = fopen(savePath, "wb"); if (!f) return;
        for (int i = 0; i < NLEVELS; i++) if (pr.solved[i]) fputc(LEVELS[i].key, f);
        for (int i = 0; i < NGATES; i++) if (pr.gates[i]) fputc(GATE_SAVE[i], f);
        if (pr.kept) fputc('!', f); fputc('\n', f);
        for (int i = 0; i < NLEVELS; i++) if (best[i]) fprintf(f, "%c %d\n", LEVELS[i].key, best[i]); fclose(f);
    }

    void init() {
        rng = 0xC0FFEE; time = 0; loadHub(hub); mode = TITLE; cur = -1; won = false; animT = 1; memset(&fx, 0, sizeof fx); air = AIRS[0]; hint.kind = Hint::NONE; finalEnd = false;
        for (int i = 0; i < hub.w * hub.h; i++) riseP[i] = isRise(hub.ch[i]) && riseUp(hub.ch[i], pr) ? 1.0f : -9.0f;
        buildHub(false); hundo.clear(); fromX = hb.px; fromY = hb.py;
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
        cur = i; hint.cancel(); air = AIRS[regionOfLevel(i)]; char err[128]; if (!parseLevel(LEVELS[i], start, err)) fatal("level %c: %s", LEVELS[i].key, err);
        b = start; undo.clear(); won = false; wonT = 0; memset(prevOk, 0, sizeof prevOk); memset(glowLvl, 0, sizeof glowLvl);
        for (int k = 0; k < b.w * b.h; k++) turnDisp[k] = b.obj[k].ori ? 45.0f : -45.0f;
        retrace(false); for (int k = 0; k < b.w * b.h; k++) open[k] = tr.pass[k] ? 1.0f : 0.0f; for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_TARGET) prevOk[k] = tr.recv[k] == b.obj[k].col;
        mode = PUZZLE; animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); faceYaw = 0; b.pdir = 2; start.pdir = 2;
        camAt = V(b.w * 0.5f, 0, b.h * 0.5f + 0.3f); camDist = tmax(b.w * 0.78f, b.h * 1.05f) + 4.2f; parts.clear();
    }
    void moveSounds(const MoveFx& f, int w) {
        if (f.rotated) A.play(S_TURN, 0.6f); else if (f.sank) { A.play(S_PUSH, 0.5f); A.play(S_SPLASH, 0.6f); vec3 c = cellC(f.objTo % w, f.objTo / w); for (int k = 0; k < 18; k++) spawn(c + V(0, -0.2f, 0), V(frand() * 2 - 1, 2 + frand() * 2.5f, frand() * 2 - 1), V(0.85f, 0.95f, 1.0f), 0.7f, 0.06f); }
        else if (f.pushed) A.play(S_PUSH, 0.5f, 0.9f + 0.2f * frand()); else A.play(S_STEP, 0.35f, 0.9f + 0.25f * frand());
    }
    void puzzleMove(int d) {
        if (won) return; Board before = b; fromX = b.px; fromY = b.py; MoveFx f = tryMove(b, d);
        if (f.moved || f.rotated) { undo.push_back(before); fx = f; animT = 0; sinceMove = 0;
            moveSounds(f, b.w); if (f.pushed || f.rotated) hint.cancel();
            retrace(true);
            if (tr.solved) { won = true; wonT = 0; hint.cancel(); newBest = !best[cur] || b.n < best[cur]; if (newBest) best[cur] = b.n;A.play(S_SOLVE, 0.8f); for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_TARGET && b.obj[k].col) burst(cellC(k % b.w, k / b.w) + V(0, 0.6f, 0), beamCol(b.obj[k].col), 40); }
        } else { b = before; b.pdir = d; if (f.bumped) { A.play(S_BUMP, 0.3f); bumpT = 1; bumpDir = d; } }
    }
    void doUndo() { if (won || undo.empty()) return; hint.cancel(); b = undo.back(); undo.pop_back(); animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); A.play(S_UNDO, 0.4f); retrace(false); }
    void askHint() {
        if (hint.kind == Hint::LOOKING) return; hint.cancel();
        if (mode == PUZZLE && !won) { hint.b = b; hint.useGoal = false; hint.inHub = false; hint.start(); A.play(S_UI, 0.4f, 1.5f); }
        else if (mode == HUB) { int g = inGate(); if (g < 0 || pr.gates[g]) return; int cell = cutGate(hub, hb, g, hint.b); if (cell < 0) return;
            hint.goal.cell = cell; hint.goal.col = hint.b.obj[cell].col; hint.useGoal = true; hint.inHub = true; hint.gx = GATES[g].x0; hint.gy = GATES[g].y0; hint.start(); A.play(S_UI, 0.4f, 1.5f); }
    }
    void doReset() { if (won) return; if (stateKey(b) == stateKey(start)) return; hint.cancel(); undo.push_back(b); b = start; animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); A.play(S_RESET, 0.5f); retrace(false); }

    // ------------------------------------------------ hub
    // rebuild the hub's pieces from the map; keep the keeper where they stand if that is still a free square
    void buildHub(bool keepPlayer) {
        int px = hb.px, py = hb.py, pd = hb.pdir;
        buildHubBoard(hub, [&](int i) { return riseUp(hub.ch[i], pr); }, hb);
        if (keepPlayer && hb.in(px, py)) {
            // inside a gate you go back to its entrance; elsewhere you stay put unless something is back in your square
            for (int g = 0; g < NGATES; g++) { const GateDef& d = GATES[g]; if (px >= d.x0 && px <= d.x1 && py >= d.y0 && py <= d.y1 && !pr.gates[g]) { px = d.ex; py = d.ey; } }
            int i = hb.idx(px, py); if ((hb.terr[i] == T_GROUND || hb.terr[i] == T_BRIDGE || hb.terr[i] == T_ICE) && !hb.obj[i].type) { hb.px = px; hb.py = py; hb.pdir = pd; }
            else for (int g = 0; g < NGATES; g++) { const GateDef& d = GATES[g]; if (px >= d.x0 && px <= d.x1 && py >= d.y0 && py <= d.y1) { hb.px = d.ex; hb.py = d.ey; } }
        }
        traceLight(hb, htr);
    }
    // the per-cell animation state belongs to whichever board is on screen
    void syncHubAnim() {
        for (int k = 0; k < hb.w * hb.h; k++) { turnDisp[k] = hb.obj[k].ori ? 45.0f : -45.0f; int g = gateOf(hub.ch[k]); glowLvl[k] = g >= 0 && pr.gates[g] ? 1.0f : 0.0f; }
        traceLight(hb, htr); for (int k = 0; k < hb.w * hb.h; k++) open[k] = htr.pass[k] ? 1.0f : 0.0f;
    }
    void hubRetrace(bool sounds) {
        traceLight(hb, htr);
        for (int i = 0; i < hb.w * hb.h; i++) {
            int g = gateOf(hub.ch[i]); if (g < 0 || pr.gates[g] || hb.obj[i].type != O_TARGET || htr.recv[i] != hb.obj[i].col) continue;
            pr.gates[g] = true; hint.cancel(); save(); if (sounds) { A.play(S_SOLVE, 0.8f); burst(cellC(i % hb.w, i / hb.w) + V(0, 0.6f, 0), beamCol(hb.obj[i].col), 40); }
            snprintf(msg, sizeof msg, "%s opens", GATES[g].name); msgT = 4; startRise(GATE_RISE[g]);
        }
    }
    void hubMove(int d) {
        hb.pdir = d; int nx = hb.px + DX[d], ny = hb.py + DY[d]; if (!hb.in(nx, ny)) return; int n = hb.idx(nx, ny); char c = hub.ch[n];
        if (hb.obj[n].type == O_GATE) { A.play(S_ENTER, 0.6f); startFade(1, hb.obj[n].ori); return; }
        if (isRise(c) && riseP[n] < 0.6f) { A.play(S_BUMP, 0.25f); bumpT = 1; bumpDir = d; return; }   // still coming up out of the sea
        Board before = hb; fromX = hb.px; fromY = hb.py; MoveFx f = tryMove(hb, d);
        if (f.moved || f.rotated) {
            hundo.push_back(before); if (hundo.size() > 1000) hundo.erase(hundo.begin(), hundo.begin() + 300);
            fx = f; animT = 0; sinceMove = 0; moveSounds(f, hb.w); if (f.pushed || f.rotated) hint.cancel(); hubRetrace(true);
            if (f.moved && inGate() < 0) hint.cancel();
            if (f.moved && ((c == '!' && !pr.kept) || c == H_PAD2)) { mode = ENDING; endT = 0; finalEnd = c == H_PAD2; A.play(S_END, 0.9f); if (!finalEnd) { pr.kept = true; save(); } }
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
    int inGate() { for (int g = 0; g < NGATES; g++) { const GateDef& d = GATES[g]; if (hb.px >= d.x0 && hb.px <= d.x1 && hb.py >= d.y0 && hb.py <= d.y1) return g; } return -1; }
    void startRise(char lc) {
        int dx = hb.px, dy = hb.py; int n = 0; float sx = 0, sz = 0;
        for (int i = 0; i < hub.w * hub.h; i++) { if (hub.ch[i] != lc || riseP[i] > 0) continue;
            int x = i % hub.w, y = i / hub.w; riseP[i] = -0.6f - 0.22f * (abs(x - dx) + abs(y - dy)); sx += x + 0.5f; sz += y + 0.5f; n++;
            hb.terr[i] = T_GROUND; for (Board& u : hundo) u.terr[i] = T_GROUND; }   // undo never sinks risen land
        if (n) { riseFocus = V(sx / n, 0, sz / n); riseFocusT = 3.2f; A.play(S_RISE, 0.8f); }
        if (lc == 'z') { snprintf(msg, sizeof msg, "the way to the lighthouse is open"); msgT = 6; }
        if (lc == H_KEPT) { snprintf(msg, sizeof msg, "far to the east, something answers"); msgT = 6; }
        if (lc == GATE_RISE[6]) { snprintf(msg, sizeof msg, "the way to the other lighthouse is open"); msgT = 6; }
    }

    // ------------------------------------------------ flow
    void startFade(int kind, int level) { if (fadeDir) return; pendKind = kind; pendLevel = level; fadeDir = 1; }
    void finishFade() {
        if (pendKind == 1) { enterPuzzle(pendLevel); }
        else if (pendKind == 2) {   // back to the hub. won must be cleared here, or the auto-leave fires again forever
            mode = HUB; won = false; wonT = 0; animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); parts.clear(); camAt = V(hb.px + 0.5f, 0, hb.py + 0.5f); camDist = 15;
            syncHubAnim();
            air = AIRS[regionAt(hb.px, hb.py)]; hint.cancel();
            if (justSolved >= 0) { bool first = !pr.solved[justSolved]; pr.solved[justSolved] = true; save(); if (first) startRise(levelRise(justSolved)); }
            justSolved = -1; cur = -1;
        }
        fadeDir = -1;
    }
    void leavePuzzle(bool wasSolved) { justSolved = wasSolved ? cur : -1; A.play(S_ENTER, 0.5f, 0.8f); startFade(2, -1); }

    void action(int k) {
        if (mode == TITLE) { mode = HUB; A.play(S_UI, 0.5f); return; }
        if (mode == ENDING) { if (endT > 3) { mode = HUB; A.play(S_UI, 0.5f); if (!finalEnd) startRise(H_KEPT); } return; }
        if (fadeDir) return;
        int dk = -1;
        if (k == VK_UP || k == 'W') dk = 0; else if (k == VK_RIGHT || k == 'D') dk = 1; else if (k == VK_DOWN || k == 'S') dk = 2; else if (k == VK_LEFT || k == 'A') dk = 3;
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
        for (int i = 0; i < hub.w * hub.h; i++) if (riseP[i] > -9 && riseP[i] < 1) riseP[i] = tmin(1.0f, riseP[i] + dt * 1.1f);
        // facing
        int pd = mode == PUZZLE ? b.pdir : hb.pdir; float ty = atan2f((float)DX[pd], (float)DY[pd]); float dy = ty - faceYaw; while (dy > PI) dy -= 2 * PI; while (dy < -PI) dy += 2 * PI; faceYaw += dy * tmin(1.0f, dt * 18);
        // turnstiles ease to their angle
        {   Board& cb = mode == PUZZLE ? b : hb; const Trace& ct = mode == PUZZLE ? tr : htr;
            for (int i = 0; i < cb.w * cb.h; i++) if (cb.obj[i].type == O_TURN) { float tgt = cb.obj[i].ori ? 45.0f : -45.0f; float d = fmodf(tgt - turnDisp[i] + 540.0f, 180.0f) - 90.0f; if (d <= -90) d += 180; turnDisp[i] += d * tmin(1.0f, dt * 14); }
            for (int i = 0; i < cb.w * cb.h; i++) if (cb.obj[i].type == O_TARGET) {
                float want = cb.obj[i].col ? (ct.recv[i] == cb.obj[i].col ? 1.0f : 0.0f) : (ct.recv[i] ? 1.0f : 0.0f);
                if (mode != PUZZLE) { int g = gateOf(hub.ch[i]); if (g >= 0 && pr.gates[g]) want = 1; }
                glowLvl[i] = damp(glowLvl[i], want, 8, dt); }
            for (int i = 0; i < cb.w * cb.h; i++) if (cb.terr[i] == T_LILY) { bool on = ct.pass[i] || i == cb.idx(cb.px, cb.py); open[i] = damp(open[i], on ? 1.0f : 0.0f, 14, dt); } }
        // camera
        camYaw = damp(camYaw, (float)camRot, 9, dt);
        if (mode == HUB || mode == TITLE || mode == ENDING) {
            vec3 want = playerPos(); if (riseFocusT > 0) want = mix(want, riseFocus, smooth01(tmin(riseFocusT, 3.2f - riseFocusT) * 1.5f) * 0.85f);
            if (mode == ENDING) want = mix(want, finalEnd ? V(6.5f, 0, 42.5f) : V(21.5f, 0, 11.5f), smooth01(endT * 0.4f));
            air = mixAir(air, AIRS[mode == HUB || mode == ENDING ? regionAt(hb.px, hb.py) : 0], tmin(1.0f, dt * 1.2f));
            camAt = mix(camAt, want, tmin(1.0f, dt * 4)); camDist = damp(camDist, mode == ENDING ? 20.0f : (mode == TITLE ? 17.0f : 14.0f), 2, dt);
        }
        if (mode == TITLE) camRot = 0;
        for (size_t i = 0; i < parts.size();) { Particle& p = parts[i]; p.p = p.p + p.v * dt; p.v.y -= p.grav * dt; if (p.grav > 0) p.v = p.v * (1 - dt * 1.2f); p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); } else i++; }
        if (mode == PUZZLE && !won) for (const Seg& s : tr.segs) if (s.endKind && frand() < dt * 3) spawn(V(s.x1, 0.42f, s.y1), V(frand() - 0.5f, 1 + frand(), frand() - 0.5f), beamCol(s.col), 0.5f, 0.035f);
        if (mode == HUB || mode == PUZZLE) weather(dt);
        if (mode == HUB) for (const Seg& s : htr.segs) if (s.endKind && frand() < dt * 2) spawn(V(s.x1, 0.42f, s.y1), V(frand() - 0.5f, 1 + frand(), frand() - 0.5f), beamCol(s.col), 0.5f, 0.035f);
    }
    void spawn(vec3 p, vec3 v, vec3 c, float life, float size, float grav = 5, float solid = 0) { if (parts.size() > 800) return; Particle q = { p, v, c, life, life, size, grav, solid }; parts.push_back(q); }
    void weather(float dt) {
        int r = mode == PUZZLE ? regionOfLevel(cur) : regionAt(hb.px, hb.py); float R0 = camDist * 0.8f; vec3 at = camAt + V((frand() * 2 - 1) * R0, 0, (frand() * 2 - 1) * R0);
        if (r == 4 && frand() < dt * 45) spawn(at + V(0, 5, 0), V(-0.7f, -1.3f - frand() * 0.5f, 0.25f), V(1, 1, 1), 4.6f, 0.028f + 0.02f * frand(), 0, 1);           // snow
        if (r == 5 && frand() < dt * 9) spawn(at + V(0, 0.3f + frand(), 0), V(frand() - 0.5f, frand() * 0.3f, frand() - 0.5f), V(0.75f, 1.0f, 0.35f), 3.5f, 0.032f, 0);     // fireflies
        if (r == 1 && frand() < dt * 5) spawn(at + V(0, 3, 0), V(0.8f, -0.75f, 0.3f), frand() < 0.5f ? hex(0xe08a30) : hex(0xd0602c), 5.0f, 0.045f, 0, 1);                   // leaves
        if (r == 6 && frand() < dt * 5) spawn(at + V(0, 0.2f, 0), V(1.6f, 0.05f, 0.4f), hex(0xf4dfae), 2.0f, 0.02f, 0, 1);                                                // blown sand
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
        for (int y = 0; y < lh; y++) for (int x = 0; x < lw; x++) { if (!isLand(x, y)) continue;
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
    void mirror(vec3 c, float angDeg, int kind, float yo) {   // kind 0 mirror, 1 half mirror, 2 turnstile
        float a = angDeg * PI / 180; vec3 u = V(cosf(a), 0, sinf(a)), up = V(0, 1, 0), nn = norm(cross(u, up));
        if (kind == 2) { m.cyl(V(c.x, yo, c.z), 0.44f, 0.14f, 8, hex(0xd9a7a0), hex(0xb98880), PI / 8); m.cyl(V(c.x, yo + 0.14f, c.z), 0.1f, 0.06f, 6, BRASS, BRASS * 0.8f); }
        else m.box(V(c.x - 0.36f, yo, c.z - 0.36f), V(c.x + 0.36f, yo + 0.08f, c.z + 0.36f), WOOD_D * 1.1f, WOOD_D, 1, 0.8f);
        float b0 = yo + (kind == 2 ? 0.2f : 0.08f), hh = 0.33f; vec3 pc = V(c.x, b0 + 0.06f + hh, c.z);
        vec3 frame = kind == 2 ? BRASS : WOOD_D;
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

static void buildFrame(Frame& fr, float dt) {
    fr.clear(); Scene S; S.f = &fr; S.m.o = &fr.world; S.g.o = &fr.glow; S.t = G.time;
    Game& g = G; bool puzzle = g.mode == Game::PUZZLE; S.air = g.air; vec3 SKY_TOP = g.air.sky, FOG = g.air.fog; fr.light = g.air.light;
    // land mask
    if (puzzle) { S.lw = g.b.w; S.lh = g.b.h; S.land.assign(S.lw * S.lh, 0); for (int i = 0; i < S.lw * S.lh; i++) S.land[i] = g.b.terr[i] == T_GROUND || g.b.terr[i] == T_WALL || g.b.terr[i] == T_TREE || g.b.terr[i] == T_ICE; }
    else { S.lw = g.hub.w; S.lh = g.hub.h; S.land.assign(S.lw * S.lh, 0); for (int i = 0; i < S.lw * S.lh; i++) { char c = g.hub.ch[i]; S.land[i] = c != '~' && !(c == H_STAMP && g.hub.sterr[i] == T_LILY) && (!isRise(c) || g.riseP[i] > 0.98f); } }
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
    auto drawObjs = [&](Board& b, const Trace& tr, bool hub) {
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            if (hub && (fabsf(x - at.x) > 32 || fabsf(y - at.z) > 28)) continue;   // lost in the fog
            int i = b.idx(x, y); if (b.terr[i] == T_LILY) S.lily(x, y, g.open[i]); if (b.terr[i] == T_BRIDGE &&!(g.animT < 1 && g.fx.sank && g.fx.objTo == i)) S.bridge(x, y);
            const Obj& o = b.obj[i]; if (!o.type) continue; vec3 c = Game::cellC(x, y); float yo = 0;
            if (g.animT < 1 && g.fx.pushed && !g.fx.sank && g.fx.objTo == i) { vec3 fc = Game::cellC(g.fx.objFrom % b.w, g.fx.objFrom / b.w); c = mix(fc, c, e); }
            if (hub && isRise(g.hub.ch[i]) && g.riseP[i] < 1) { float q = smooth01(tmax(0.0f, g.riseP[i])); yo = -2.2f * (1 - q); }
            switch (o.type) {
            case O_EMIT: S.emitter(c, o.ori, o.col, yo); break;
            case O_GATE: S.door(c, o.ori, g.pr.solved[o.ori], g.perfect(o.ori), yo); break;
            case O_SHELL: { int col = 0; for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_SHELL && b.obj[k].ori == o.ori) col |= tr.pass[k]; S.shell(c, o.ori, col, yo); S.shadow(c, 0.52f, 0.15f); } break;
            case O_TARGET: { int recv = tr.recv[i]; if (hub) { int gi = gateOf(g.hub.ch[i]); if (gi >= 0 && g.pr.gates[gi]) recv = o.col; } S.target(c, o.col, recv, g.glowLvl[i], i); } break;
            case O_CRATE: S.crate(c, yo); S.shadow(c, 0.55f, 0.2f); break;
            case O_MIRROR: S.mirror(c, o.ori ? 45.0f : -45.0f, 0, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_SPLIT: S.mirror(c, o.ori ? 45.0f : -45.0f, 1, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_TURN: S.mirror(c, g.turnDisp[i], 2, yo); break;
            case O_PRISM: S.prism(c, yo); S.shadow(c, 0.5f, 0.15f); break;
            case O_FILTER: S.filter(c, o.col, yo); S.shadow(c, 0.5f, 0.15f); break;
            }
        }
        if (g.animT < 1 && g.fx.sank) {   // the crate sliding in and going under
            vec3 a = Game::cellC(g.fx.objFrom % b.w, g.fx.objFrom / b.w), c = Game::cellC(g.fx.objTo % b.w, g.fx.objTo / b.w); float k = smooth01(g.animT * 1.4f), s2 = smooth01((g.animT - 0.35f) / 0.65f);
            S.crate(mix(a, c, k), -0.94f * s2);
        }
        for (const Seg& s : tr.segs) S.beam(s, 0.42f);
        const Hint& hi = g.hint; if (hi.inHub == hub && (hi.kind == Hint::PUSH || hi.kind == Hint::STAND)) {
            int hx = hi.cell % hi.b.w + (hub ? hi.gx : 0), hy = hi.cell / hi.b.w + (hub ? hi.gy : 0);
            if (hi.kind == Hint::PUSH) S.arrow(Game::cellC(hx, hy), hi.dir); else S.marker(Game::cellC(hx, hy)); }
    };
    if (puzzle) {
        Board& b = g.b; int reg = regionOfLevel(g.cur); const Land& L = LANDS[reg];
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            int i = b.idx(x, y); u8 t = b.terr[i];
            if (t == T_GROUND || t == T_WALL || t == T_TREE || t == T_ICE) S.groundTile(x, y, 0, L, false, 0, t == T_ICE);
            if (t == T_WALL) S.rock(x, y, 0); if (t == T_TREE) S.tree(x, y, 0, reg);
        }
        drawObjs(b, g.tr, false);
    } else {
        HubMap& h = g.hub;
        for (int y = 0; y < h.h; y++) for (int x = 0; x < h.w; x++) {
            int i = y * h.w + x; char c = h.ch[i]; if (c == '~' || fabsf(x - at.x) > 32 || fabsf(y - at.z) > 28) continue; float yo = 0; u8 t = g.hb.terr[i]; if (t == T_LILY) continue;
            if (isRise(c)) { float p = g.riseP[i]; if (p <= 0) continue; float q = smooth01(p); yo = -2.2f * (1 - q) + sinf(q * PI) * 0.08f; }
            int reg = regionAt(x, y); S.groundTile(x, y, yo, LANDS[reg], reg != 4 && (c == ',' || (c == '.' && (hash2(x, y, 5) & 7) == 0)), 3, t == T_ICE);
            bool lit = y > 30 ? g.pr.gates[6] : g.pr.gates[3];   // either lighthouse, once its last gate is open
            if (t == T_TREE) S.tree(x, y, yo, reg);
            else if (c == '^' || c == H_LIGHT2) S.lighthouse(Game::cellC(x, y), lit);
            else if (t == T_WALL) S.rock(x, y, yo);
            else if (c == '!' || c == H_PAD2) { vec3 cc = Game::cellC(x, y); S.m.tex = 4; S.m.cyl(cc, 0.4f, 0.05f, 10, STONE_T, STONE); S.m.tex = 0; if (lit) S.halo(cc + V(0, 0.1f, 0), 0.5f + 0.1f * sinf(g.time * 3), hex(0xfff2b0) * 0.3f); }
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
        const char* s = g.hint.kind == Hint::PUSH && g.hint.turn ? "give that one a turn" : say[g.hint.kind]; if (s) u.textC(s, u.W * 0.5f, y, px, gold); };
    if (g.mode == Game::TITLE) {
        u.rect(0, 0, u.W, u.H, V(0.05f, 0.1f, 0.2f), 0.25f);
        float big = px * 4; u.textC("KRANG", u.W * 0.5f, u.H * 0.2f, big, white);
        u.textC("a lighthouse keeper's puzzles", u.W * 0.5f, u.H * 0.2f + big * 9, px, soft);
        if (fmodf(g.time, 1.2f) < 0.85f) u.textC("press any key", u.W * 0.5f, u.H * 0.72f, px, gold);
        u.textC("arrows move  q e turn  z undo  r reset  h hint  esc leave", u.W * 0.5f, u.H - pad - px * 7, px, soft, 0.85f);
    } else if (g.mode == Game::HUB) {
        char s[96]; snprintf(s, sizeof s, "crystals %d/%d   gates %d/%d", g.nSolved(), g.pr.kept ? NLEVELS : 16, g.nGates(), g.pr.kept ? NGATES : 4); u.text(s, pad, pad, px, white);
        if (g.nPerfect()) { snprintf(s, sizeof s, "perfect %d", g.nPerfect()); u.text(s, u.W - pad - Ui::textW(s, px), pad, px, gold); }
        int d = g.facingDoor(), gi = g.inGate();
        if (d >= 0 && g.animT >= 1) { char t[96]; snprintf(t, sizeof t, "%c  %s", LEVELS[d].key, LEVELS[d].name); float y = u.H - pad - px * 24; u.rect(0, y - px * 4, u.W, u.H - y + px * 4, V(0.03f, 0.05f, 0.12f), 0.55f); u.textC(t, u.W * 0.5f, y, px * 2, g.pr.solved[d] ? gold : white);
            if (g.perfect(d)) snprintf(t, sizeof t, "perfect, %d moves", g.best[d]); else if (g.best[d]) snprintf(t, sizeof t, "your best %d moves, it can be done in %d", g.best[d], PAR[d]); else snprintf(t, sizeof t, g.pr.solved[d] ? "lit. walk in to play again" : "walk in");
            u.textC(t, u.W * 0.5f, y + px * 18, px, soft, 0.9f); }
        else if (gi >= 0) {
            int want = 0; for (int i = 0; i < g.hub.w * g.hub.h; i++) if (gateOf(g.hub.ch[i]) == gi) want = g.hb.obj[i].col;
            char t[96]; float y = u.H - pad - px * 24; u.rect(0, y - px * 4, u.W, u.H - y + px * 4, V(0.03f, 0.05f, 0.12f), 0.55f); u.textC(GATES[gi].name, u.W * 0.5f, y, px * 2, g.pr.gates[gi] ? gold : white);
            if (g.pr.gates[gi]) snprintf(t, sizeof t, "open. it stays open, so r can put the pieces back"); else snprintf(t, sizeof t, "its crystal wants %s light.  z undo  r reset  h hint", colName(want));
            u.textC(t, u.W * 0.5f, y + px * 18, px, soft, 0.9f); hintText(u.H - pad - px * 36);
        }
        if (g.escArmed) u.textC("esc again to quit", u.W * 0.5f, pad + px * 12, px, white);
        if (g.msgT > 0) u.textC(g.msg, u.W * 0.5f, u.H * 0.3f, px, gold, tmin(1.0f, g.msgT));
    } else if (g.mode == Game::PUZZLE) {
        char s[96]; snprintf(s, sizeof s, "%c  %s", LEVELS[g.cur].key, LEVELS[g.cur].name); u.text(s, pad, pad, px * 2, white);
        snprintf(s, sizeof s, "lit %d/%d", g.tr.lit, g.tr.targets); u.text(s, u.W - pad - Ui::textW(s, px), pad, px, g.tr.lit == g.tr.targets ? gold : soft);
        snprintf(s, sizeof s, "moves %d", g.b.n); u.text(s, u.W - pad - Ui::textW(s, px), pad + px * 11, px, soft, 0.85f);
        u.text("z undo  r reset  h hint  q e turn  esc leave", pad, u.H - pad - px * 7, px, soft, 0.75f); hintText(u.H - pad - px * 22);
        if (g.won) { float a = tmin(1.0f, g.wonT * 2), y = u.H * 0.17f; bool pf = g.b.n <= PAR[g.cur]; u.rect(0, y - px * 5, u.W, px * 63, V(0.03f, 0.05f, 0.12f), 0.55f * a); u.textC(pf ? "PERFECT" : "LIT", u.W * 0.5f, y, px * 4, gold, a);
            if (pf) snprintf(s, sizeof s, "%d moves. it can't be done in fewer", g.b.n); else snprintf(s, sizeof s, "%d moves%s. it can be done in %d", g.b.n, g.newBest && g.pr.solved[g.cur] ? ", your best yet" : "", PAR[g.cur]);
            u.textC(s, u.W * 0.5f, y + px * 34, px, white, a); if (g.wonT > 0.8f) u.textC("press any key", u.W * 0.5f, y + px * 47, px, soft, a * 0.8f); }
    } else if (g.mode == Game::ENDING) {
        float a = tmin(1.0f, g.endT * 0.5f); u.rect(0, 0, u.W, u.H, V(0.02f, 0.03f, 0.08f), a * 0.25f);
        u.textC(g.finalEnd ? "THE OTHER LIGHT ANSWERS" : "THE LIGHT IS KEPT", u.W * 0.5f, u.H * 0.2f, px * (g.finalEnd ? 2 : 3), gold, a);
        if (g.endT > 2) u.textC(g.finalEnd ? "two lights, one sea. thank you for playing" : "but its beam has found something out past the edge of the map", u.W * 0.5f, u.H * 0.2f + px * 30, px, white, tmin(1.0f, (g.endT - 2)));
        if (g.endT > 4) u.textC("press any key", u.W * 0.5f, u.H * 0.2f + px * 44, px, soft, 0.8f);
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

// ---------------------------------------------------------------- playing the whole game by itself
// krang.exe --selftest: no window, no sound. Feeds key presses to the real game from the first island to the last ending, using the
// solutions verify.exe left in obj\paths.txt, and watches for the things that go wrong between puzzles. build.bat runs it every time.
struct SelfTest {
    FILE* log; int fails = 0; std::vector<std::string> paths;
    bool check(bool ok, const char* fmt, ...) { if (ok) return true; fails++; va_list a; va_start(a, fmt); fprintf(log, "FAIL "); vfprintf(log, fmt, a); fputc('\n', log); va_end(a); return false; }
    void tick(int n) { for (int i = 0; i < n; i++) G.update(1 / 60.0f); }
    void press(int k) { keyQ.push_back(k); tick(1); for (int i = 0; i < 60 && G.animT < 1; i++) tick(1); }
    void go(int d) { static const int K[4] = { VK_UP, VK_RIGHT, VK_DOWN, VK_LEFT }; press(K[d]); }
    // walk to a cell across empty land; false if there is no way
    bool walk(int target, bool move) {
        Board& b = G.hb; std::vector<int> from(b.w * b.h, -1), q; int s = b.idx(b.px, b.py); from[s] = s; q.push_back(s);
        for (size_t i = 0; i < q.size() && from[target] < 0; i++) for (int d = 0; d < 4; d++) { int x = q[i] % b.w + DX[d], y = q[i] / b.w + DY[d]; if (!b.in(x, y)) continue; int n = b.idx(x, y); u8 t = b.terr[n]; char c = G.hub.ch[n];
            if (from[n] >= 0 || (t != T_GROUND && t != T_BRIDGE && t != T_ICE) || b.obj[n].type || (n != target && (c == '!' || c == H_PAD2))) continue; from[n] = q[i]; q.push_back(n); }
        if (from[target] < 0) return false; if (!move) return true;
        std::vector<int> steps; for (int c = target; c != s; c = from[c]) steps.push_back(c);
        while (!steps.empty()) { int c = steps.back(); steps.pop_back(); int at = b.idx(b.px, b.py), d = c == at - b.w ? 0 : c == at + 1 ? 1 : c == at + b.w ? 2 : 3; go(d); if (b.idx(b.px, b.py) != c) return check(false, "hub walk blocked at %d,%d", c % b.w, c / b.w); }
        return true;
    }
    void puzzle(int li) {
        tick(120); if (!check(G.mode == Game::PUZZLE && G.cur == li && !G.fadeDir, "%c did not open", LEVELS[li].key)) return;
        const std::string& p = paths[li]; for (size_t i = 0; i < p.size() / 2; i++) go(moveDir(p[i])); for (size_t i = 0; i < p.size() / 2; i++) press('Z');
        check(stateKey(G.b) == stateKey(G.start) && G.b.n == 0, "%c undo does not lead back to the start", LEVELS[li].key);
        if (p.size() < 20) { press('H'); for (int i = 0; i < 2000 && G.hint.kind == Hint::LOOKING; i++) { Sleep(5); tick(1); } check(G.hint.kind == Hint::PUSH || G.hint.kind == Hint::STAND, "%c hint gave %d", LEVELS[li].key, (int)G.hint.kind); }
        for (char c : p) go(moveDir(c)); check(G.won && G.b.n == PAR[li], "%c not solved by its solution", LEVELS[li].key);
        if (li & 1) { tick(60); press(VK_SPACE); }   // half of them leave by key press, half by waiting
        int waited = 0; while (G.mode == Game::PUZZLE && waited++ < 900) tick(1);
        check(G.mode == Game::HUB, "%c never returned to the hub", LEVELS[li].key);
        for (int i = 0; i < 600; i++) { tick(1); if (!check(G.mode == Game::HUB && (i < 60 || !G.fadeDir), "%c: hub did not stay put after winning", LEVELS[li].key)) return; }
        check(G.pr.solved[li] && G.perfect(li), "%c not recorded", LEVELS[li].key);
    }
    int run(const char* dir) {
        char f[MAX_PATH]; snprintf(f, sizeof f, "%sobj\\selftest.txt", dir); log = fopen(f, "w"); if (!log) return 1;
        snprintf(f, sizeof f, "%sobj\\paths.txt", dir); FILE* pf = fopen(f, "r"); char line[512]; while (pf && fgets(line, sizeof line, pf)) { line[strcspn(line, "\r\n")] = 0; paths.push_back(line); } if (pf) fclose(pf);
        if (!check((int)paths.size() == NLEVELS + NGATES, "obj\\paths.txt is missing or old")) { fclose(log); return 1; }
        G.noSave = true; memset(&G.pr, 0, sizeof G.pr); memset(G.best, 0, sizeof G.best); G.init(); press(VK_SPACE); int ends = 0; bool tidied = false;
        for (int guard = 0; guard < 100 && ends < 2 && !fails; guard++) {
            Board& b = G.hb; bool did = false; tick(240);
            for (int i = 0; i < b.w * b.h && !did; i++) { if (b.obj[i].type != O_GATE || G.pr.solved[b.obj[i].ori]) continue;
                for (int d = 0; d < 4 && !did; d++) { int x = i % b.w + DX[d], y = i / b.w + DY[d]; if (!b.in(x, y) || !walk(b.idx(x, y), false)) continue; int li = b.obj[i].ori; walk(b.idx(x, y), true); go((d + 2) & 3); puzzle(li); did = true; } }
            for (int g = 0; g < NGATES && !did; g++) { if (G.pr.gates[g] || !walk(b.idx(GATES[g].ex, GATES[g].ey), false)) continue; did = true; walk(b.idx(GATES[g].ex, GATES[g].ey), true);
                const std::string& p = paths[NLEVELS + g]; for (size_t i = 0; i < p.size() / 2; i++) go(moveDir(p[i])); press('R'); check(b.px == GATES[g].ex && b.py == GATES[g].ey, "reset in gate %d did not go back to its entrance", g);
                for (char c : p) go(moveDir(c)); check(G.pr.gates[g], "gate %d not opened by its solution", g); }
            for (int i = 0; i < b.w * b.h && !did; i++) { char c = G.hub.ch[i]; if ((c == '!' && !G.pr.kept) || c == H_PAD2) if (walk(i, true)) { did = true; check(G.mode == Game::ENDING, "no ending"); tick(300); press(VK_SPACE); check(G.mode == Game::HUB, "stuck in the ending"); ends++; } }
            if (!did && !tidied) { press('R'); tidied = true; continue; }   // fenced in by the pieces of a gate just opened: put them back
            if (did) tidied = false; else { check(false, "stuck: nothing left to reach with %d puzzles, %d gates", G.nSolved(), G.nGates()); break; }
        }
        check(ends == 2 && G.nPerfect() == NLEVELS && G.nGates() == NGATES, "finished with %d endings, %d puzzles, %d gates", ends, G.nPerfect(), G.nGates());
        // the save comes back the same
        snprintf(G.savePath, sizeof G.savePath, "%sobj\\test.sav", dir); G.noSave = false; G.save(); Prog was = G.pr; int bw[32]; memcpy(bw, G.best, sizeof bw); G.load(); check(!memcmp(&was, &G.pr, sizeof was) && !memcmp(bw, G.best, sizeof bw), "the save does not load back the same");
        fprintf(log, fails ? "playthrough FAILED (%d)\n" : "playthrough ok: every puzzle, gate and both endings\n", fails); fclose(log); return fails ? 1 : 0;
    }
};

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* sl = strrchr(exe, '\\'); if (sl) sl[1] = 0; else exe[0] = 0;
    char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%skrang.log", exe); g_log = fopen(lp, "w");
    snprintf(G.savePath, sizeof G.savePath, "%skrang.sav", exe); G.noSave = false;
    // command line: --shot file.png --frames N --level K --moves URDL --solved N --fresh --pos x,y --cam N
    int argc = 0; LPWSTR* wv = CommandLineToArgvW(GetCommandLineW(), &argc); std::vector<std::string> args; for (int i = 1; i < argc; i++) { char b[512]; WideCharToMultiByte(CP_UTF8, 0, wv[i], -1, b, 512, 0, 0); args.push_back(b); }
    std::string shot, moves, hubMoves; int frames = 40, nsolved = -1, ngates = -1, posX = -1, posY = -1, cam = 0; char level = 0; bool fresh = false, hintShot = false;
    for (size_t i = 0; i < args.size(); i++) { const std::string& a = args[i]; bool more = i + 1 < args.size();
        if (a == "--hint") hintShot = true; else if (a == "--shot" && more) shot = args[++i]; else if (a == "--frames" && more) frames = atoi(args[++i].c_str()); else if (a == "--level" && more) level = args[++i][0];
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
    if (nsolved >= 0) for (int i = 0; i < NLEVELS; i++) G.pr.solved[i] = i < nsolved;
    if (ngates >= 0) { for (int i = 0; i < NGATES; i++) G.pr.gates[i] = i < ngates; G.pr.kept = nsolved > 16 || ngates > 4; }
    G.init(); if (shotMode) G.mode = Game::HUB;
    if (posX >= 0) { G.hb.px = G.fromX = posX; G.hb.py = G.fromY = posY; G.camAt = V(posX + 0.5f, 0, posY + 0.5f); G.air = AIRS[regionAt(posX, posY)]; G.syncHubAnim(); }
    for (char c : hubMoves) { int d = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; G.hubMove(d); G.animT = 1; }
    G.camRot = cam; G.camYaw = (float)cam;
    if (level) { int li = levelIndex(level); if (li >= 0) { G.enterPuzzle(li); for (char c : moves) { int d = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; G.puzzleMove(d); G.animT = 1; } for (int k = 0; k < G.b.w * G.b.h; k++) G.open[k] = G.tr.pass[k] || k == G.b.idx(G.b.px, G.b.py) ? 1.0f : 0.0f; if (hintShot) { G.askHint(); while (G.hint.kind == Hint::LOOKING) { Sleep(5); G.hint.poll(); } } } }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); Frame fr; int frame = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.05f); if (shotMode) dt = 1 / 60.0f;
        G.update(dt); buildFrame(fr, dt);
        if (shotMode && frame == frames) strncpy(R.shotPath, shot.c_str(), sizeof R.shotPath - 1);
        R.draw(fr); frame++;
        if (shotMode && frame > frames) break;
    }
    G.hint.cancel(); A.shutdown(); R.shutdown(); return 0;
}
