// KRANG - a lighthouse keeper's laser puzzles on chunky islands. Raw Win32 + Vulkan 1.3, no libraries.
// main.cpp: window, input, the hub, the puzzles, drawing every frame, saving.
#include "levels.h"
#include "mesh.h"
#include "audio.h"

static FILE* g_log;
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); logf_("FATAL %s", b); MessageBoxA(0, b, "KRANG", MB_OK | MB_ICONERROR); ExitProcess(1); }

static Renderer R; static Audio A; static HWND g_hwnd; static bool g_running = true, g_rinit = false;
static bool keyDown[256]; static std::vector<int> keyQ;

// ---------------------------------------------------------------- palette
static const vec3 GRASS1 = hex(0x86c64e), GRASS2 = hex(0x79bb46), GRASS_SIDE = hex(0x5f9a3a), DIRT1 = hex(0xb58250), DIRT2 = hex(0x8e6240);
static const vec3 STONE = hex(0xa9a59b), STONE_T = hex(0xcdc8bb), WOOD = hex(0xc08748), WOOD_D = hex(0x82552c), BRASS = hex(0xd8a640);
static const float SEA_Y = -0.8f;
static const vec3 SEA_DEEP = hex(0x2b86ad), SEA_SHALLOW = hex(0x63cfc8), SKY_TOP = hex(0x5e9fe0), FOG = hex(0xbfe0ee);
static vec3 beamCol(int c) {
    switch (c) { case 1: return V(1.0f, 0.22f, 0.18f); case 2: return V(0.25f, 1.0f, 0.3f); case 3: return V(1.0f, 0.9f, 0.2f); case 4: return V(0.3f, 0.45f, 1.0f);
    case 5: return V(1.0f, 0.3f, 0.95f); case 6: return V(0.25f, 0.95f, 1.0f); case 7: return V(1.0f, 1.0f, 0.92f); default: return V(0.12f, 0.1f, 0.16f); }
}
static const char* colName(int c) { static const char* n[8] = { "dark", "red", "green", "yellow", "blue", "magenta", "cyan", "white" }; return n[c & 7]; }
static vec3 regionCol(int i, float t) {
    switch (i / 4) { case 0: return hex(0xf2f6ff); case 1: return hex(0xff9ad5); case 2: return beamCol(1 + ((int)(t * 1.5f) % 6)); default: return hex(0xffd35a); }
}

struct Particle { vec3 p, v, c; float life, max, size; };

// ---------------------------------------------------------------- game state
struct Game {
    enum Mode { TITLE, HUB, PUZZLE, ENDING } mode;
    float time; u32 rng;
    bool solved[32], gates[4]; char savePath[MAX_PATH]; bool noSave;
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

    bool allSolved() { for (int i = 0; i < NLEVELS; i++) if (!solved[i]) return false; return true; }
    int nSolved() { int n = 0; for (int i = 0; i < NLEVELS; i++) n += solved[i]; return n; }
    int nGates() { int n = 0; for (int i = 0; i < 4; i++) n += gates[i]; return n; }
    float frand() { return rnd01(rng); }

    void load() {
        memset(solved, 0, sizeof solved); memset(gates, 0, sizeof gates); FILE* f = fopen(savePath, "rb"); if (!f) return; char s[64] = ""; size_t n = fread(s, 1, 63, f); s[n] = 0; fclose(f);
        for (char* p = s; *p; p++) { int i = levelIndex(*p); if (i >= 0) solved[i] = true; if (gateOf(*p) >= 0) gates[gateOf(*p)] = true; }
    }
    void save() { if (noSave) return; FILE* f = fopen(savePath, "wb"); if (!f) return; for (int i = 0; i < NLEVELS; i++) if (solved[i]) fputc(LEVELS[i].key, f); for (int i = 0; i < 4; i++) if (gates[i]) fputc('W' + i, f); fclose(f); }

    void init() {
        rng = 0xC0FFEE; time = 0; loadHub(hub); mode = TITLE; cur = -1; won = false; animT = 1; memset(&fx, 0, sizeof fx);
        for (int i = 0; i < hub.w * hub.h; i++) riseP[i] = isRise(hub.ch[i]) && riseUp(hub.ch[i], solved, gates) ? 1.0f : -9.0f;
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
        cur = i; char err[128]; if (!parseLevel(LEVELS[i], start, err)) fatal("level %c: %s", LEVELS[i].key, err);
        b = start; undo.clear(); won = false; wonT = 0; memset(prevOk, 0, sizeof prevOk); memset(glowLvl, 0, sizeof glowLvl);
        for (int k = 0; k < b.w * b.h; k++) turnDisp[k] = b.obj[k].ori ? 45.0f : -45.0f;
        retrace(false); for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_TARGET) prevOk[k] = tr.recv[k] == b.obj[k].col;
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
            moveSounds(f, b.w);
            retrace(true);
            if (tr.solved) { won = true; wonT = 0; A.play(S_SOLVE, 0.8f); for (int k = 0; k < b.w * b.h; k++) if (b.obj[k].type == O_TARGET && b.obj[k].col) burst(cellC(k % b.w, k / b.w) + V(0, 0.6f, 0), beamCol(b.obj[k].col), 40); }
        } else { b = before; b.pdir = d; if (f.bumped) { A.play(S_BUMP, 0.3f); bumpT = 1; bumpDir = d; } }
    }
    void doUndo() { if (won || undo.empty()) return; b = undo.back(); undo.pop_back(); animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); A.play(S_UNDO, 0.4f); retrace(false); }
    void doReset() { if (won) return; if (memcmp(&b, &start, sizeof b) == 0) return; undo.push_back(b); b = start; animT = 1; fromX = b.px; fromY = b.py; memset(&fx, 0, sizeof fx); A.play(S_RESET, 0.5f); retrace(false); }

    // ------------------------------------------------ hub
    // rebuild the hub's pieces from the map; keep the keeper where they stand if that is still a free square
    void buildHub(bool keepPlayer) {
        int px = hb.px, py = hb.py, pd = hb.pdir;
        buildHubBoard(hub, [&](int i) { return riseUp(hub.ch[i], solved, gates); }, hb);
        if (keepPlayer && hb.in(px, py)) { int i = hb.idx(px, py); if ((hb.terr[i] == T_GROUND || hb.terr[i] == T_BRIDGE) && !hb.obj[i].type) { hb.px = px; hb.py = py; hb.pdir = pd; } }
        traceLight(hb, htr);
    }
    // the per-cell animation state belongs to whichever board is on screen
    void syncHubAnim() {
        for (int k = 0; k < hb.w * hb.h; k++) { turnDisp[k] = hb.obj[k].ori ? 45.0f : -45.0f; int g = gateOf(hub.ch[k]); glowLvl[k] = g >= 0 && gates[g] ? 1.0f : 0.0f; }
        traceLight(hb, htr);
    }
    void hubRetrace(bool sounds) {
        traceLight(hb, htr);
        for (int i = 0; i < hb.w * hb.h; i++) {
            int g = gateOf(hub.ch[i]); if (g < 0 || gates[g] || hb.obj[i].type != O_TARGET || htr.recv[i] != hb.obj[i].col) continue;
            gates[g] = true; save(); if (sounds) { A.play(S_SOLVE, 0.8f); burst(cellC(i % hb.w, i / hb.w) + V(0, 0.6f, 0), beamCol(hb.obj[i].col), 40); }
            startRise((char)('w' + g)); snprintf(msg, sizeof msg, "%s opens", GATES[g].name); msgT = 4;
        }
    }
    void hubMove(int d) {
        hb.pdir = d; int nx = hb.px + DX[d], ny = hb.py + DY[d]; if (!hb.in(nx, ny)) return; int n = hb.idx(nx, ny); char c = hub.ch[n];
        if (hb.obj[n].type == O_GATE) { A.play(S_ENTER, 0.6f); startFade(1, hb.obj[n].ori); return; }
        if (isRise(c) && riseP[n] < 0.6f) { A.play(S_BUMP, 0.25f); bumpT = 1; bumpDir = d; return; }   // still coming up out of the sea
        Board before = hb; fromX = hb.px; fromY = hb.py; MoveFx f = tryMove(hb, d);
        if (f.moved || f.rotated) {
            hundo.push_back(before); if (hundo.size() > 3000) hundo.erase(hundo.begin(), hundo.begin() + 1000);
            fx = f; animT = 0; sinceMove = 0; moveSounds(f, hb.w); hubRetrace(true);
            if (f.moved && c == '!') { mode = ENDING; endT = 0; A.play(S_END, 0.9f); }
        } else { hb = before; hb.pdir = d; if (f.bumped) { A.play(S_BUMP, 0.25f); bumpT = 1; bumpDir = d; } }
    }
    void hubUndo() { if (hundo.empty()) return; hb = hundo.back(); hundo.pop_back(); animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); A.play(S_UNDO, 0.4f); syncHubAnim(); }
    void hubReset() { hundo.push_back(hb); buildHub(true); animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); A.play(S_RESET, 0.5f); syncHubAnim(); }
    int facingDoor() {
        if (mode != HUB) return -1; int x = hb.px + DX[hb.pdir], y = hb.py + DY[hb.pdir];
        if (hb.in(x, y) && hb.obj[hb.idx(x, y)].type == O_GATE) return hb.obj[hb.idx(x, y)].ori;
        for (int d = 0; d < 4; d++) { x = hb.px + DX[d]; y = hb.py + DY[d]; if (hb.in(x, y) && hb.obj[hb.idx(x, y)].type == O_GATE) return hb.obj[hb.idx(x, y)].ori; }
        return -1;
    }
    int inGate() { for (int g = 0; g < 4; g++) { const GateDef& d = GATES[g]; if (hb.px >= d.x0 && hb.px <= d.x1 && hb.py >= d.y0 && hb.py <= d.y1) return g; } return -1; }
    void startRise(char lc) {
        int dx = hb.px, dy = hb.py; int n = 0; float sx = 0, sz = 0;
        for (int i = 0; i < hub.w * hub.h; i++) { if (hub.ch[i] != lc || riseP[i] > 0) continue;
            int x = i % hub.w, y = i / hub.w; riseP[i] = -0.6f - 0.22f * (abs(x - dx) + abs(y - dy)); sx += x + 0.5f; sz += y + 0.5f; n++;
            hb.terr[i] = T_GROUND; for (Board& u : hundo) u.terr[i] = T_GROUND; }   // undo never sinks risen land
        if (n) { riseFocus = V(sx / n, 0, sz / n); riseFocusT = 3.2f; A.play(S_RISE, 0.8f); }
        if (lc == 'z') { snprintf(msg, sizeof msg, "the way to the lighthouse is open"); msgT = 6; }
    }

    // ------------------------------------------------ flow
    void startFade(int kind, int level) { if (fadeDir) return; pendKind = kind; pendLevel = level; fadeDir = 1; }
    void finishFade() {
        if (pendKind == 1) { enterPuzzle(pendLevel); }
        else if (pendKind == 2) {   // back to the hub. won must be cleared here, or the auto-leave fires again forever
            mode = HUB; won = false; wonT = 0; animT = 1; fromX = hb.px; fromY = hb.py; memset(&fx, 0, sizeof fx); parts.clear(); camAt = V(hb.px + 0.5f, 0, hb.py + 0.5f); camDist = 15;
            syncHubAnim();
            if (justSolved >= 0 && !solved[justSolved]) { solved[justSolved] = true; save(); startRise((char)('a' + justSolved)); }
            justSolved = -1; cur = -1;
        }
        fadeDir = -1;
    }
    void leavePuzzle(bool wasSolved) { justSolved = wasSolved ? cur : -1; A.play(S_ENTER, 0.5f, 0.8f); startFade(2, -1); }

    void action(int k) {
        if (mode == TITLE) { mode = HUB; A.play(S_UI, 0.5f); return; }
        if (mode == ENDING) { if (endT > 3) { mode = HUB; A.play(S_UI, 0.5f); } return; }
        if (fadeDir) return;
        int dk = -1;
        if (k == VK_UP || k == 'W') dk = 0; else if (k == VK_RIGHT || k == 'D') dk = 1; else if (k == VK_DOWN || k == 'S') dk = 2; else if (k == VK_LEFT || k == 'A') dk = 3;
        if (dk >= 0) { lastDirKey = dk; if (animT >= 0.7f) doDir(dk); else queued = dk; return; }
        if (k == 'Q') { camRot--; A.play(S_UI, 0.25f, 0.8f); return; }
        if (k == 'E') { camRot++; A.play(S_UI, 0.25f, 1.2f); return; }
        if (mode == PUZZLE) {
            if (won) { if (wonT > 0.8f) leavePuzzle(true); return; }
            if (k == 'Z' || k == VK_BACK || k == 'U') doUndo();
            else if (k == 'R') doReset();
            else if (k == VK_ESCAPE) leavePuzzle(false);
        } else if (mode == HUB) {
            if (k == 'Z' || k == VK_BACK || k == 'U') hubUndo();
            else if (k == 'R') hubReset();
            else if (k == VK_ESCAPE) { if (escArmed) g_running = false; else { escArmed = true; escT = 2.5f; } }
        }
    }
    void doDir(int dk) { int d = ((dk + camRot) % 4 + 4) % 4; if (mode == HUB) hubMove(d); else if (mode == PUZZLE) puzzleMove(d); }

    void update(float dt) {
        time += dt; for (int k : keyQ) action(k); keyQ.clear();
        animT = tmin(1.0f, animT + dt / 0.13f); sinceMove += dt; bumpT = tmax(0.0f, bumpT - dt * 6);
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
                if (mode != PUZZLE) { int g = gateOf(hub.ch[i]); if (g >= 0 && gates[g]) want = 1; }
                glowLvl[i] = damp(glowLvl[i], want, 8, dt); } }
        // camera
        camYaw = damp(camYaw, (float)camRot, 9, dt);
        if (mode == HUB || mode == TITLE || mode == ENDING) {
            vec3 want = playerPos(); if (riseFocusT > 0) want = mix(want, riseFocus, smooth01(tmin(riseFocusT, 3.2f - riseFocusT) * 1.5f) * 0.85f);
            if (mode == ENDING) want = mix(want, V(21.5f, 0, 11.5f), smooth01(endT * 0.4f));
            camAt = mix(camAt, want, tmin(1.0f, dt * 4)); camDist = damp(camDist, mode == ENDING ? 20.0f : (mode == TITLE ? 17.0f : 14.0f), 2, dt);
        }
        if (mode == TITLE) camRot = 0;
        for (size_t i = 0; i < parts.size();) { Particle& p = parts[i]; p.p = p.p + p.v * dt; p.v.y -= 5 * dt; p.v = p.v * (1 - dt * 1.2f); p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); } else i++; }
        if (mode == PUZZLE && !won) for (const Seg& s : tr.segs) if (s.endKind && frand() < dt * 3) spawn(V(s.x1, 0.42f, s.y1), V(frand() - 0.5f, 1 + frand(), frand() - 0.5f), beamCol(s.col), 0.5f, 0.035f);
        if (mode == HUB) for (const Seg& s : htr.segs) if (s.endKind && frand() < dt * 2) spawn(V(s.x1, 0.42f, s.y1), V(frand() - 0.5f, 1 + frand(), frand() - 0.5f), beamCol(s.col), 0.5f, 0.035f);
    }
    void spawn(vec3 p, vec3 v, vec3 c, float life, float size) { if (parts.size() > 800) return; Particle q = { p, v, c, life, life, size }; parts.push_back(q); }
    void burst(vec3 p, vec3 c, int n) { for (int i = 0; i < n; i++) { float a = frand() * 2 * PI, s = 1 + frand() * 2; spawn(p, V(cosf(a) * s, 1.5f + frand() * 3, sinf(a) * s), c, 0.8f + frand() * 0.6f, 0.05f); } }

    vec3 playerPos() {
        int px = mode == PUZZLE ? b.px : hb.px, py = mode == PUZZLE ? b.py : hb.py; float e = smooth01(animT);
        vec3 p = mix(cellC(fromX, fromY), cellC(px, py), e);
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

    void groundTile(int x, int y, float yo, vec3 top, bool flowers, u32 seed) {
        float x0 = (float)x, x1 = x + 1.0f, z0 = (float)y, z1 = y + 1.0f, gy = yo, gs = yo - 0.16f, mid = -0.6f, bot = -1.7f;
        m.tex = 2; m.quad(V(x0, gy, z0), V(x1, gy, z0), V(x1, gy, z1), V(x0, gy, z1), V(0, 1, 0), top, 1);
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
    void tree(int x, int y, float yo) {
        u32 h = hash2(x, y, 99); float cx = x + 0.5f, cz = y + 0.5f, s = 0.9f + (h & 7) / 7.0f * 0.25f; vec3 l1 = hex(0x3f8f3a), l2 = hex(0x4fa544);
        m.tex = 5; m.box(V(cx - 0.08f, yo, cz - 0.08f), V(cx + 0.08f, yo + 0.5f, cz + 0.08f), WOOD_D, WOOD_D, 1, 0.8f);
        m.tex = 6; m.box(V(cx - 0.36f * s, yo + 0.42f, cz - 0.36f * s), V(cx + 0.36f * s, yo + 0.95f * s, cz + 0.36f * s), l2, l1, 1, 0.7f);
        m.box(V(cx - 0.24f * s, yo + 0.95f * s, cz - 0.24f * s), V(cx + 0.24f * s, yo + 1.35f * s, cz + 0.24f * s), l2 * 1.06f, l1 * 1.04f, 1, 0.75f); m.tex = 0;
    }
    void sea(vec3 at) {
        int R0 = 34; int cx = (int)floorf(at.x), cz = (int)floorf(at.z); float y = SEA_Y;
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
    void door(vec3 c, int li, bool done, float yo) {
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
    }
};

static void buildFrame(Frame& fr, float dt) {
    fr.clear(); Scene S; S.f = &fr; S.m.o = &fr.world; S.g.o = &fr.glow; S.t = G.time;
    Game& g = G; bool puzzle = g.mode == Game::PUZZLE;
    // land mask
    if (puzzle) { S.lw = g.b.w; S.lh = g.b.h; S.land.assign(S.lw * S.lh, 0); for (int i = 0; i < S.lw * S.lh; i++) S.land[i] = g.b.terr[i] == T_GROUND || g.b.terr[i] == T_WALL || g.b.terr[i] == T_TREE; }
    else { S.lw = g.hub.w; S.lh = g.hub.h; S.land.assign(S.lw * S.lh, 0); for (int i = 0; i < S.lw * S.lh; i++) { char c = g.hub.ch[i]; S.land[i] = c != '~' && (!isRise(c) || g.riseP[i] > 0.98f); } }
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
            int i = b.idx(x, y); if (b.terr[i] == T_BRIDGE && !(g.animT < 1 && g.fx.sank && g.fx.objTo == i)) S.bridge(x, y);
            const Obj& o = b.obj[i]; if (!o.type) continue; vec3 c = Game::cellC(x, y); float yo = 0;
            if (g.animT < 1 && g.fx.pushed && !g.fx.sank && g.fx.objTo == i) { vec3 fc = Game::cellC(g.fx.objFrom % b.w, g.fx.objFrom / b.w); c = mix(fc, c, e); }
            if (hub && isRise(g.hub.ch[i]) && g.riseP[i] < 1) { float q = smooth01(tmax(0.0f, g.riseP[i])); yo = -2.2f * (1 - q); }
            switch (o.type) {
            case O_EMIT: S.emitter(c, o.ori, o.col, yo); break;
            case O_GATE: S.door(c, o.ori, g.solved[o.ori], yo); break;
            case O_TARGET: { int recv = tr.recv[i]; if (hub) { int gi = gateOf(g.hub.ch[i]); if (gi >= 0 && g.gates[gi]) recv = o.col; } S.target(c, o.col, recv, g.glowLvl[i], i); } break;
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
    };
    if (puzzle) {
        Board& b = g.b;
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            int i = b.idx(x, y); u8 t = b.terr[i];
            if (t == T_GROUND || t == T_WALL || t == T_TREE) S.groundTile(x, y, 0, ((x + y) & 1) ? GRASS1 : GRASS2, false, 0);
            if (t == T_WALL) S.rock(x, y, 0); if (t == T_TREE) S.tree(x, y, 0);
        }
        drawObjs(b, g.tr, false);
    } else {
        HubMap& h = g.hub; bool lit = g.gates[3];
        for (int y = 0; y < h.h; y++) for (int x = 0; x < h.w; x++) {
            int i = y * h.w + x; char c = h.ch[i]; if (c == '~') continue; float yo = 0;
            if (isRise(c)) { float p = g.riseP[i]; if (p <= 0) continue; float q = smooth01(p); yo = -2.2f * (1 - q) + sinf(q * PI) * 0.08f; }
            vec3 gc = ((x + y) & 1) ? GRASS1 : GRASS2; if (isRise(c)) gc = gc * 1.03f;
            S.groundTile(x, y, yo, gc, c == ',' || (c == '.' && (hash2(x, y, 5) & 7) == 0), 3);
            if (c == 't') S.tree(x, y, yo); else if (c == '#') S.rock(x, y, yo);
            else if (c == '^') S.lighthouse(Game::cellC(x, y), lit);
            else if (c == '!') { vec3 cc = Game::cellC(x, y); S.m.tex = 4; S.m.cyl(cc, 0.4f, 0.05f, 10, STONE_T, STONE); S.m.tex = 0; if (lit) S.halo(cc + V(0, 0.1f, 0), 0.5f + 0.1f * sinf(g.time * 3), hex(0xfff2b0) * 0.3f); }
        }
        drawObjs(g.hb, g.htr, true);
    }
    S.foam();
    // the keeper
    vec3 pp = g.playerPos(); float walk = g.animT < 1 ? g.animT * PI * 2 : 0; float bob = g.animT < 1 ? fabsf(sinf(g.animT * PI)) * 0.06f : 0.012f * sinf(g.time * 2.5f);
    S.keeper(pp, g.faceYaw, walk, bob);
    // particles
    for (const Particle& p : g.parts) { float k = p.life / p.max; S.g.cube(p.p, p.size, p.size, p.size, p.c * k, 0); }

    // ---------------- screen
    // whole pixels only: at 240 lines the font is drawn 1:1 and the screen does the scaling
    Ui u; u.o = &fr.ui; u.W = (float)R.W; u.H = (float)R.H; float px = tmax(1.0f, floorf(R.H / 200.0f)); float pad = px * 5;
    vec3 white = V(1, 1, 1), soft = V(0.92f, 0.96f, 1.0f), gold = hex(0xffd35a);
    if (g.mode == Game::TITLE) {
        u.rect(0, 0, u.W, u.H, V(0.05f, 0.1f, 0.2f), 0.25f);
        float big = px * 4; u.textC("KRANG", u.W * 0.5f, u.H * 0.2f, big, white);
        u.textC("a lighthouse keeper's puzzles", u.W * 0.5f, u.H * 0.2f + big * 9, px, soft);
        if (fmodf(g.time, 1.2f) < 0.85f) u.textC("press any key", u.W * 0.5f, u.H * 0.72f, px, gold);
        u.textC("arrows move  q e turn  z undo  r reset  esc leave", u.W * 0.5f, u.H - pad - px * 7, px, soft, 0.85f);
    } else if (g.mode == Game::HUB) {
        char s[64]; snprintf(s, sizeof s, "crystals %d/%d   gates %d/4", g.nSolved(), NLEVELS, g.nGates()); u.text(s, pad, pad, px, white);
        int d = g.facingDoor(), gi = g.inGate();
        if (d >= 0 && g.animT >= 1) { char t[96]; snprintf(t, sizeof t, "%c  %s", LEVELS[d].key, LEVELS[d].name); float y = u.H - pad - px * 24; u.textC(t, u.W * 0.5f, y, px * 2, g.solved[d] ? gold : white); u.textC(g.solved[d] ? "lit. walk in to play again" : "walk in", u.W * 0.5f, y + px * 18, px, soft, 0.9f); }
        else if (gi >= 0) {
            static const char* want[4] = { "white", "green", "blue", "magenta" };
            char t[96]; float y = u.H - pad - px * 24; u.textC(GATES[gi].name, u.W * 0.5f, y, px * 2, g.gates[gi] ? gold : white);
            if (g.gates[gi]) snprintf(t, sizeof t, "open"); else snprintf(t, sizeof t, "its crystal wants %s light.  z undo  r reset", want[gi]);
            u.textC(t, u.W * 0.5f, y + px * 18, px, soft, 0.9f);
        }
        if (g.escArmed) u.textC("esc again to quit", u.W * 0.5f, pad + px * 12, px, white);
        if (g.msgT > 0) u.textC(g.msg, u.W * 0.5f, u.H * 0.3f, px, gold, tmin(1.0f, g.msgT));
    } else if (g.mode == Game::PUZZLE) {
        char s[96]; snprintf(s, sizeof s, "%c  %s", LEVELS[g.cur].key, LEVELS[g.cur].name); u.text(s, pad, pad, px * 2, white);
        snprintf(s, sizeof s, "lit %d/%d", g.tr.lit, g.tr.targets); u.text(s, u.W - pad - Ui::textW(s, px), pad, px, g.tr.lit == g.tr.targets ? gold : soft);
        u.text("z undo  r reset  q e turn  esc leave", pad, u.H - pad - px * 7, px, soft, 0.75f);
        if (g.won) { float a = tmin(1.0f, g.wonT * 2); u.textC("LIT", u.W * 0.5f, u.H * 0.2f, px * 4, gold, a); if (g.wonT > 0.8f) u.textC("press any key", u.W * 0.5f, u.H * 0.2f + px * 34, px, white, a * 0.9f); }
    } else if (g.mode == Game::ENDING) {
        float a = tmin(1.0f, g.endT * 0.5f); u.rect(0, 0, u.W, u.H, V(0.02f, 0.03f, 0.08f), a * 0.25f);
        u.textC("THE LIGHT IS KEPT", u.W * 0.5f, u.H * 0.2f, px * 3, gold, a);
        if (g.endT > 2) u.textC("every crystal and gate is lit. thank you for playing", u.W * 0.5f, u.H * 0.2f + px * 30, px, white, tmin(1.0f, (g.endT - 2)));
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

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* sl = strrchr(exe, '\\'); if (sl) sl[1] = 0; else exe[0] = 0;
    char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%skrang.log", exe); g_log = fopen(lp, "w");
    snprintf(G.savePath, sizeof G.savePath, "%skrang.sav", exe); G.noSave = false;
    // command line: --shot file.png --frames N --level K --moves URDL --solved N --fresh --pos x,y --cam N
    int argc = 0; LPWSTR* wv = CommandLineToArgvW(GetCommandLineW(), &argc); std::vector<std::string> args; for (int i = 1; i < argc; i++) { char b[512]; WideCharToMultiByte(CP_UTF8, 0, wv[i], -1, b, 512, 0, 0); args.push_back(b); }
    std::string shot, moves, hubMoves; int frames = 40, nsolved = -1, ngates = -1, posX = -1, posY = -1, cam = 0; char level = 0; bool fresh = false;
    for (size_t i = 0; i < args.size(); i++) { const std::string& a = args[i]; bool more = i + 1 < args.size();
        if (a == "--shot" && more) shot = args[++i]; else if (a == "--frames" && more) frames = atoi(args[++i].c_str()); else if (a == "--level" && more) level = args[++i][0];
        else if (a == "--moves" && more) moves = args[++i]; else if (a == "--solved" && more) nsolved = atoi(args[++i].c_str()); else if (a == "--fresh") fresh = true;
        else if (a == "--pos" && more) sscanf(args[++i].c_str(), "%d,%d", &posX, &posY); else if (a == "--cam" && more) cam = atoi(args[++i].c_str());
        else if (a == "--gates" && more) ngates = atoi(args[++i].c_str()); else if (a == "--hubmoves" && more) hubMoves = args[++i]; }
    bool shotMode = !shot.empty(); if (shotMode) G.noSave = true;

    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "krang"; RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("krang", "KRANG", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    R.init(g_hwnd, hi); g_rinit = true; A.init();
    if (!fresh && !shotMode) G.load(); else { memset(G.solved, 0, sizeof G.solved); memset(G.gates, 0, sizeof G.gates); }
    if (nsolved >= 0) for (int i = 0; i < NLEVELS; i++) G.solved[i] = i < nsolved;
    if (ngates >= 0) for (int i = 0; i < 4; i++) G.gates[i] = i < ngates;
    G.init(); if (shotMode) G.mode = Game::HUB;
    if (posX >= 0) { G.hb.px = G.fromX = posX; G.hb.py = G.fromY = posY; G.camAt = V(posX + 0.5f, 0, posY + 0.5f); G.syncHubAnim(); }
    for (char c : hubMoves) { int d = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; G.hubMove(d); G.animT = 1; }
    G.camRot = cam; G.camYaw = (float)cam;
    if (level) { int li = levelIndex(level); if (li >= 0) { G.enterPuzzle(li); for (char c : moves) { int d = c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; G.puzzleMove(d); G.animT = 1; } } }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); Frame fr; int frame = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.05f); if (shotMode) dt = 1 / 60.0f;
        G.update(dt); buildFrame(fr, dt);
        if (shotMode && frame == frames) strncpy(R.shotPath, shot.c_str(), sizeof R.shotPath - 1);
        R.draw(fr); frame++;
        if (shotMode && frame > frames) break;
    }
    A.shutdown(); R.shutdown(); return 0;
}
