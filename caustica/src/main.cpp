// CAUSTICA - a puzzle bench of glass, water and light. Raw C++17 + Vulkan + Win32, no libraries.
// main.cpp: the window, input, the frame loop, and --selftest (headless: solves every bench, writes screenshots).
#include "game.h"
#include <string>
#include <windowsx.h>

static FILE* g_log = 0;
void logf_(const char* fmt, ...) {
    if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log);
}
void fatal(const char* fmt, ...) {
    char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b);
    MessageBoxA(0, b, "CAUSTICA", MB_OK | MB_ICONERROR); ExitProcess(1);
}

static Input g_in; static HWND g_hwnd; static bool g_full = false; static WINDOWPLACEMENT g_place = { sizeof(WINDOWPLACEMENT) };

static void toggleFull() {
    DWORD st = GetWindowLongA(g_hwnd, GWL_STYLE);
    if (!g_full) {
        MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_hwnd, &g_place) && GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); g_full = true; }
    } else { SetWindowLongA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_place); SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); g_full = false; }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_MOUSEMOVE: g_in.mx = (float)GET_X_LPARAM(l); g_in.my = (float)GET_Y_LPARAM(l); return 0;
    case WM_LBUTTONDOWN: g_in.lmb = true; g_in.lp = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_in.lmb = false; if (!g_in.rmb) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_in.rmb = true; g_in.rp = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_in.rmb = false; if (!g_in.lmb) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.0f; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w < 256) { if (!(l & (1 << 30))) g_in.kp[w] = true; g_in.key[w] = true; }
        if (w == VK_F11 || (w == VK_RETURN && (l & (1 << 29)))) { toggleFull(); return 0; }
        if (m == WM_SYSKEYDOWN && w == VK_F4) break;
        if (m == WM_SYSKEYDOWN) return 0;
        return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_in.key[w] = false; return 0;
    case WM_KILLFOCUS: memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, IDC_ARROW)); return TRUE; } break;
    }
    return DefWindowProcA(h, m, w, l);
}

static void exeDir(char* out, size_t n) { GetModuleFileNameA(0, out, (DWORD)n); char* s = strrchr(out, '\\'); if (s) s[1] = 0; else out[0] = 0; }

// ---------------------------------------------------------------- self-test
static void present(Game& g, FrameDesc& fd) {   // draws the current state without advancing it
    Input none; g.layout(g.W, g.H); fd.clear(); g.fade = 1; fd.time = g.time; fd.ox = g.ox; fd.oy = g.oy; fd.ppu = g.ppu; fd.boardW = BW; fd.exposure = 1.7f; fd.fade = 1; fd.vignette = 0.9f; fd.tint = C(0.03f, 0.036f, 0.048f); fd.grid = 0.5f;
    View v = { g.ox, g.oy, g.ppu, LIGHT_GAIN, true };
    if (g.mode == MODE_MENU) { g.title.build(); std::vector<c3> tp; g.title.traceAll(v, &fd.rays, tp); fd.exposure = 1.35f; g.drawWorld(g.title, fd, false); g.drawMenu(none, fd); return; }
    g.w.build(); g.w.traceAll(v, &fd.rays, g.pv); g.hoverBtn = -1; g.hudButtons(none); g.drawWorld(g.w, fd, true); g.drawHud(none, fd);
}
// plays bench i's recorded solution on the loaded world; skip leaves one recorded move out
static void playSolution(Game& g, int i, int skip, float stageT, float lastT) {
    const float dt = 1 / 60.0f; int st = 0, stirK = 0; float stirT = 0;
    for (;;) {
        int more; if (skip < 0) more = LEVELS[i].solve(g.w, st); else { applySol(g.w, st, skip); more = st + 1 < solStages(); } st++;
        for (float t = 0; t < (more ? stageT : lastT); t += dt) {
            stirT -= dt; if (stirT <= 0) { stirT = 0.3f; for (auto& o : g.w.objs) if (o.kind == K_TANK && (o.flags & F_STIR)) g.stir(o, o.pos.x + ((stirK++ & 1) ? 1.6f : -1.6f)); }
            g.tick(dt); if (g.solved) return;
        }
        if (!more) return;
    }
}
// The self-test runs as single-threaded, low-priority processes side by side: one per chapter, then SPARES more that
// check whether every move of a solution is needed. This one starts them (never more than half of the PC's
// cores at once), waits, and joins their reports into selftest.txt.
static const int FIRST_NEW = 29, SPARES = 6, SHARDS = NUM_CHAPTERS + SPARES;
static int selftestAll(const char* dir) {
    char exe[MAX_PATH], path[600]; GetModuleFileNameA(0, exe, MAX_PATH); DWORD codes[SHARDS]; int fails = 0, next = 0, live = 0;
    const int most = tmax(1, tmin(SHARDS, (int)std::thread::hardware_concurrency() / 2)); HANDLE h[SHARDS]; int id[SHARDS];
    while (next < SHARDS || live) {
        while (next < SHARDS && live < most) {
            int k = SHARDS - 1 - next++; codes[k] = 99; char cl[1200]; snprintf(cl, sizeof cl, "\"%s\" --shard%02d %s", exe, k, dir); STARTUPINFOA si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi;
            snprintf(path, sizeof path, "%s\\part%d.txt", dir, k); DeleteFileA(path);
            if (CreateProcessA(0, cl, 0, 0, FALSE, IDLE_PRIORITY_CLASS, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); h[live] = pi.hProcess; id[live++] = k; }
        }
        if (!live) break;
        DWORD q = WaitForMultipleObjects(live, h, FALSE, INFINITE) - WAIT_OBJECT_0; if (q >= (DWORD)live) break;
        GetExitCodeProcess(h[q], &codes[id[q]]); CloseHandle(h[q]); live--; h[q] = h[live]; id[q] = id[live];
    }
    snprintf(path, sizeof path, "%s\\selftest.txt", dir); FILE* out = fopen(path, "w"); if (!out) return 2;
    for (int k = 0; k < SHARDS; k++) {
        DWORD code = codes[k]; snprintf(path, sizeof path, "%s\\part%d.txt", dir, k); FILE* f = fopen(path, "r"); char ln[512]; if (f) { while (fgets(ln, sizeof ln, f)) fputs(ln, out); fclose(f); }
        if (code > 1) fprintf(out, "PART %d CRASHED (exit code %lu)\n", k, code); if (code) fails++;
    }
    fprintf(out, "%s: %d of %d parts had failures, %d benches in all\n", fails ? "FAIL" : "PASS", fails, SHARDS, NUM_LEVELS); fclose(out); return fails ? 1 : 0;
}
static int selftest(HINSTANCE hi, const char* dir, int shard) {
    DWORD t0 = GetTickCount(); std::vector<u8> sheetA, sheetB; std::string notes; int tested = 0; g_maxThreads = 1;
    char path[600]; snprintf(path, sizeof path, "%s\\part%d.txt", dir, shard); FILE* out = fopen(path, "w"); if (!out) return 2;
    Game g; snprintf(g.savePath, sizeof g.savePath, "%s\\selftest%d.sav", dir, shard); g.init(nullptr); g.unlocked = NUM_LEVELS;
    if (shard >= NUM_CHAPTERS) {   // is every part of a solution needed? play it again with each move left out
        int at = 0, spare = 0;
        for (int i = FIRST_NEW; i < NUM_LEVELS; i++) {
            g.load(i); int n = (int)g_sol.size();
            for (int k = 0; k < n; k++) { if (at++ % SPARES != shard - NUM_CHAPTERS) continue; tested++; g.load(i); playSolution(g, i, k, 12, 9);
                if (g.solved) { spare++; fprintf(out, "  SPARE L%02d %s: solved without move %d (%s, stage %d)\n", i + 1, LEVELS[i].name, k, g.partName(g.w.objs[g_sol[k].oi]), g_sol[k].stage); } }
        }
        fprintf(out, "%s part %d: %d of %d moves turned out not to matter (%.1f s)\n", spare ? "FAIL" : "PASS", shard, spare, tested, (GetTickCount() - t0) / 1000.0); fclose(out); return spare ? 1 : 0;
    }
    Renderer r; r.init(0, hi, false, 1600, 900); g.W = r.W; g.H = r.H; FrameDesc fd; int fails = 0; const float dt = 1 / 60.0f;
    for (int i = 0; i < NUM_LEVELS; i++) {
        if (LEVELS[i].chapter != shard) continue; tested++;
        g.load(i); for (int k = 0; k < 90; k++) g.tick(dt);
        bool pre = g.solved || g.winT > 0; fprintf(out, "L%02d %-14s start:%s\n", i + 1, LEVELS[i].name, pre ? "ALREADY SOLVED (bad)" : "unsolved (good)");
        if (i == 0) { snprintf(r.shotPath, sizeof r.shotPath, "%s\\L01_start.png", dir); present(g, fd); r.draw(fd); }
        long segs = 0; { View v = { 0, 0, 1, 0, false }; std::vector<c3> pp; g.w.build(); g.w.traceAll(v, nullptr, pp, &segs); }
        LARGE_INTEGER f0, f1, fq; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&f0); { View v = { 0, 0, 1, 0, false }; std::vector<c3> pp; g.w.traceAll(v, nullptr, pp); } QueryPerformanceCounter(&f1);
        fprintf(out, "    rays %d  segments %ld  trace %.2f ms\n", (int)g.w.jobs.size(), segs, (f1.QuadPart - f0.QuadPart) * 1000.0 / fq.QuadPart);
        int cell = (i - FIRST_NEW) % 9; if (i >= FIRST_NEW) { snprintf(r.shotPath, sizeof r.shotPath, "-"); present(g, fd); r.draw(fd); r.sheetTile(sheetA, cell); }
        playSolution(g, i, -1, 16, 25);
        if (pre || !g.solved) { char b[96]; snprintf(b, sizeof b, "  FAILED L%02d %s%s\n", i + 1, LEVELS[i].name, pre ? " (solved at the start)" : ""); notes += b; }
        fprintf(out, "    solution: %s (winT %.2f)\n", g.solved ? "SOLVED" : "NOT SOLVED (bad)", g.winT);
        for (auto& o : g.w.objs) {
            if (o.kind == K_SENSOR) fprintf(out, "    eye %-8s at (%.2f,%.2f) lux %.3f / %.3f  rgb %.2f %.2f %.2f  flick %.2f  %s\n", (o.flags & F_DARK) ? "DARK" : needName[o.need], o.pos.x, o.pos.y, o.lux, o.thr, o.meas.r, o.meas.g, o.meas.b, o.flick, o.ok ? "ok" : "--");
            if (o.kind == K_ICE) fprintf(out, "    ice melt %.2f (last heat %.2f / %.2f)\n", o.melt, o.lux, o.thr);
            if (o.kind == K_CANDLE) fprintf(out, "    candle %s\n", o.lit ? "lit" : "unlit");
            if (o.kind == K_FLUOR) fprintf(out, "    crystal %s glow %.2f absorbed %.3f\n", o.emitLam > 600 ? "ruby" : "green", o.glow, o.absorbed);
            if (o.kind == K_ROPE) fprintf(out, "    rope %s (lux %.2f / %.2f)\n", o.burnt ? "burnt" : "intact", o.lux, o.thr);
            if (o.kind == K_SAND) fprintf(out, "    sand unmelted (lux %.2f / %.2f)\n", o.lux, o.thr);
            if (o.kind == K_ARC || o.kind == K_GRIN || o.kind == K_FLUOR) fprintf(out, "    obj kind %d at (%.2f,%.2f) ang %.1f\n", o.kind, o.pos.x, o.pos.y, o.ang / DEG);
            if (o.kind == K_LENS || o.kind == K_PRISM || ((o.kind == K_RECT || o.kind == K_LAMP) && (o.flags & (F_MOVE | F_ROT)))) fprintf(out, "    obj kind %d at (%.2f,%.2f) ang %.1f\n", o.kind, o.pos.x, o.pos.y, o.ang / DEG);
        }
        if (pre || !g.solved) fails++;
        snprintf(r.shotPath, sizeof r.shotPath, "%s\\L%02d.png", dir, i + 1); g.solved = false; present(g, fd); r.draw(fd);
        if (i >= FIRST_NEW) {
            r.sheetTile(sheetB, cell);
            if (cell == 8 || i + 1 == NUM_LEVELS) { int c = (i - FIRST_NEW) / 9 + 4; snprintf(path, sizeof path, "%s\\ch%d_start.png", dir, c); r.savePng(path, r.W, r.H, sheetA.data()); snprintf(path, sizeof path, "%s\\ch%d_solved.png", dir, c); r.savePng(path, r.W, r.H, sheetB.data()); sheetA.clear(); sheetB.clear(); }
        }
        fflush(out);
    }
    if (shard == LEVELS[NUM_LEVELS - 1].chapter) {   // the finale, step by step: one picture at the end of every stage
        g.load(NUM_LEVELS - 1); int n = solStages();
        for (int st = 0; st < n; st++) {
            applySol(g.w, st); for (float t = 0; t < 16; t += dt) g.tick(dt);
            for (auto& s : g_sol) if (s.stage == st) fprintf(out, "finale step %d: %s at (%.2f,%.2f) solved %d\n", st + 1, g.partName(g.w.objs[s.oi]), s.pos.x, s.pos.y, (int)g.solved);
            g.solved = false; snprintf(r.shotPath, sizeof r.shotPath, "%s\\finale_step%d.png", dir, st + 1); present(g, fd); r.draw(fd);
        }
    }
    if (shard == 0) {   // the sandbox: place every part once and run it, to be sure nothing in it breaks
        g.loadSandbox(); for (int id = 0; id < PAL_N; id++) { float x = 3.0f + (id % 10) * 2.9f, y = id < 10 ? 5.0f : 12.0f; g.spawn(id, P(x, y), P(x, y)); g.drag = -1; }
        for (int k = 0; k < 120; k++) g.tick(dt); fprintf(out, "sandbox: %d parts, %d rays\n", (int)g.w.objs.size(), (int)g.w.jobs.size());
        int del = (int)g.w.objs.size() / 2; g.removeObj(del); for (int k = 0; k < 10; k++) g.tick(dt);
        snprintf(r.shotPath, sizeof r.shotPath, "%s\\sandbox.png", dir); present(g, fd); r.draw(fd);
        g.mode = MODE_MENU; g.menuTab = 5; for (int k = 0; k < 60; k++) { g.time += dt; g.simWorld(g.title, dt, false); } snprintf(r.shotPath, sizeof r.shotPath, "%s\\menu.png", dir); present(g, fd); r.draw(fd);
        // the save: a bench past the 32nd must survive a round trip
        g.done.assign(NUM_LEVELS, 0); g.done[0] = g.done[40] = g.done[NUM_LEVELS - 1] = 1; g.save(); g.loadSave(); int n = 0; for (char c : g.done) n += c; if (n != 3 || !g.isSolved(40) || !g.isSolved(NUM_LEVELS - 1)) { fails++; notes += "  FAILED save round trip\n"; }
    }
    fprintf(out, "%s", notes.c_str()); fprintf(out, "%s part %d: %d of %d benches failed (%.1f s)\n", fails ? "FAIL" : "PASS", shard, fails, tested, (GetTickCount() - t0) / 1000.0); fclose(out);
    vkDeviceWaitIdle(r.dev); r.shutdown(); return fails ? 1 : 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char dir[MAX_PATH]; exeDir(dir, sizeof dir); char lp[MAX_PATH + 32]; snprintf(lp, sizeof lp, "%scaustica.log", dir); g_log = fopen(lp, "w");
    initSpectrum(); initFont();
    if (cmd && strncmp(cmd, "--selftest", 10) == 0) { const char* d = cmd + 10; while (*d == ' ') d++; CreateDirectoryA(*d ? d : "test_results", 0); return selftestAll(*d ? d : "test_results"); }
    if (cmd && strncmp(cmd, "--shard", 7) == 0 && cmd[7] && cmd[8]) { const char* d = cmd + 9; while (*d == ' ') d++; return selftest(hi, *d ? d : "test_results", atoi(cmd + 7)); }
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "caustica"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN); int cw = tmin(1600, sw * 9 / 10), ch = cw * 9 / 16; if (ch > sh * 9 / 10) { ch = sh * 9 / 10; cw = ch * 16 / 9; }
    RECT rc = { 0, 0, cw, ch }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("caustica", "CAUSTICA", WS_OVERLAPPEDWINDOW | WS_VISIBLE, (sw - (rc.right - rc.left)) / 2, (sh - (rc.bottom - rc.top)) / 2, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    Renderer r; r.init(g_hwnd, hi, true, 0, 0);
    Audio au; au.init();
    Game g; snprintf(g.savePath, sizeof g.savePath, "%scaustica.sav", dir); g.init(&au);
    FrameDesc fd; LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    for (;;) {
        MSG msg; bool quit = false; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) quit = true; TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (quit || g.quit) break;
        if (IsIconic(g_hwnd)) { Sleep(30); continue; }
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0.0005f, 0.05f);
        g_in.shift = g_in.key[VK_SHIFT];
        RECT cr; GetClientRect(g_hwnd, &cr); if (cr.right <= 0 || cr.bottom <= 0) { Sleep(30); continue; }
        g.W = r.W; g.H = r.H; if (r.dirty || (int)cr.right != r.W || (int)cr.bottom != r.H) { r.dirty = true; }
        g.frame(g_in, dt, fd); r.draw(fd);
        g_in.lp = g_in.rp = false; g_in.wheel = 0; memset(g_in.kp, 0, sizeof g_in.kp);
    }
    if (g.quit) DestroyWindow(g_hwnd);
    au.shutdown(); r.shutdown(); return 0;
}
