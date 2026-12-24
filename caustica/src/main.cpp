// CAUSTICA - a puzzle bench of glass, water and light. Raw C++17 + Vulkan + Win32, no libraries.
// main.cpp: the window, input, the frame loop, and --selftest (headless: solves every bench, writes screenshots).
#include "editor.h"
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
    case WM_CHAR: if (g_in.nTyped < (int)sizeof g_in.typed && w < 127) g_in.typed[g_in.nTyped++] = (char)w; return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_in.key[w] = false; return 0;
    case WM_KILLFOCUS: memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, IDC_ARROW)); return TRUE; } break;
    }
    return DefWindowProcA(h, m, w, l);
}

static void exeDir(char* out, size_t n) { GetModuleFileNameA(0, out, (DWORD)n); char* s = strrchr(out, '\\'); if (s) s[1] = 0; else out[0] = 0; }

// ---------------------------------------------------------------- self-test
static void present(Studio& g, FrameDesc& fd) {   // draws the current state without advancing it
    Input none; if (g.mode == MODE_EDIT) { g.fade = 1; g.studioFrame(none, 1 / 60.0f, fd); return; }
    g.layout(g.W, g.H); fd.clear(); g.fade = 1; fd.time = g.time; fd.ox = g.ox; fd.oy = g.oy; fd.ppu = g.ppu; fd.boardW = BW; fd.exposure = 1.7f; fd.fade = 1; fd.vignette = 0.9f; fd.tint = C(0.03f, 0.036f, 0.048f); fd.grid = 0.5f;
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
static const int FIRST_NEW = 29, SPARES = 6, TRIPS = 3, SHARDS = NUM_CHAPTERS + SPARES + TRIPS + 1;
// Two kinds of parts test the editor: TRIPS of them turn every bench into text and back and solve the result, and the last
// one builds, tests, shares and deletes a bench with a pretend mouse and keyboard (and a pretend clipboard).
struct Hand {
    Studio& g; FrameDesc& fd; Input in; std::string bad;
    void go(int n = 1) { for (int i = 0; i < n; i++) { g.studioFrame(in, 1 / 60.0f, fd); in.lp = in.rp = false; in.wheel = 0; in.nTyped = 0; memset(in.kp, 0, sizeof in.kp); } }
    void at(v2 p) { in.mx = p.x; in.my = p.y; } void atW(v2 p) { at(g.S(p)); }
    void press() { go(); in.lp = in.lmb = true; go(); in.lmb = false; go(2); }
    bool to(const char* l) { go(); for (auto& s : g.spots) if (!strcmp(s.l, l)) { at(s.p); return true; } bad += std::string("  no control called ") + l + "\n"; return false; }
    void click(const char* l) { if (to(l)) press(); } void clickW(v2 p) { atW(p); press(); }
    void drag(v2 a, v2 b) { atW(a); go(); in.lp = in.lmb = true; go(); for (int i = 1; i <= 8; i++) { atW(lerpv(a, b, i / 8.0f)); go(); } in.lmb = false; go(2); }
    void key(int k, bool ctrl = false) { in.key[VK_CONTROL] = ctrl; in.kp[k] = true; go(); in.key[VK_CONTROL] = false; go(); }
    void type(const char* t) { for (; *t; t++) { in.typed[0] = *t; in.nTyped = 1; go(); } }
    void want(bool ok, const char* what) { if (!ok) bad += std::string("  FAILED ") + what + "\n"; }
};
static void wipe(const std::string& dir) {   // only ever given the self-test's own scratch folder
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((dir + "\\*.*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return;
    do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileA((dir + "\\" + fd.cFileName).c_str()); } while (FindNextFileA(h, &fd)); FindClose(h);
}
static int tripTest(Studio& g, FILE* out, int part) {
    int bad = 0, n = 0; for (int i = part; i < NUM_LEVELS; i += TRIPS) {
        n++; g.load(i); std::string t = "CAUSTICA BENCH 1\nname X\nhint Y\n" + partsText(g.w.objs), nm, h; std::vector<Obj> v; bool pr; bool ok = parseBench(t, nm, h, pr, v), same = ok && partsText(v) == partsText(g.w.objs);
        if (ok) { g.w.objs = v; g.reset(); playSolution(g, i, -1, 16, 25); } if (!ok || !same || !g.solved) { bad++; fprintf(out, "  FAILED L%02d %s as text: parsed %d, same text %d, solved %d\n", i + 1, LEVELS[i].name, ok, same, (int)g.solved); }
        // damaged text (a bad paste) must never hang or crash: it is refused, or gives a bench that still runs
        for (int k = 0; k < 6; k++) { std::string d = t; for (int q = 0; q < 12; q++) { size_t p = 40 + (size_t)(rnd() * (d.size() - 41)); d[p] = "0123456789-.= ;,\n"[(int)(rnd() * 16.99f)]; } if (parseBench(d, nm, h, pr, v)) { g.w = World(); g.w.objs = v; g.reset(); for (int q = 0; q < 4; q++) g.tick(1 / 60.0f); } }
    }
    fprintf(out, "%s editor text part %d: %d of %d benches failed the round trip\n", bad ? "FAIL" : "PASS", part, bad, n); return bad;
}
static int handTest(Studio& g, Renderer& r, FILE* out, const char* dir) {
    FrameDesc fd; Hand h{ g, fd }; auto shot = [&](const char* n) { snprintf(r.shotPath, sizeof r.shotPath, "%s\\%s.png", dir, n); r.draw(fd); };
    g.fakeClip = true; g.mode = MODE_MENU; g.menuTab = NUM_CHAPTERS + 1; h.go(); h.click("NEW BENCH"); h.want(g.mode == MODE_EDIT && g.w.objs.size() == 1, "new bench");
    h.click("NAME"); for (int i = 0; i < 10; i++) h.type("\b"); h.type("test one\r"); h.want(g.cname == "TEST ONE" && !g.typing, "typing a name");
    h.click("LAMP"); h.clickW(P(4, 5)); h.click("EYE"); h.clickW(P(16, 12)); h.click("MIRROR"); h.clickW(P(10, 5)); h.want(g.w.objs.size() == 4 && !g.placing && g.sel == 3 && len(g.w.objs[3].pos - P(10, 5)) < 0.01f, "placing three parts");
    if (g.w.objs.size() != 4) { fprintf(out, "%s", h.bad.c_str()); return 1; }
    h.drag(P(4 - 0.4f, 5), P(5 - 0.4f, 6)); h.want(len(g.w.objs[1].pos - P(5, 6)) < 0.01f, "dragging a part"); h.key('Z', true); h.want(len(g.w.objs[1].pos - P(4, 5)) < 0.01f, "undo"); h.key('Y', true); h.want(len(g.w.objs[1].pos - P(5, 6)) < 0.01f, "redo"); h.key('Z', true);
    h.clickW(P(10, 5)); h.want(g.sel == 3, "selecting"); if (h.to("LENGTH")) { h.in.wheel = 3; h.go(3); } h.want(fabsf(g.w.objs[3].a - 2.5f) < 0.01f, "the wheel on a slider");
    if (h.to("LENGTH")) { h.in.lp = h.in.lmb = true; h.go(); h.in.mx += 40; h.go(); h.in.lmb = false; h.go(2); } h.want(g.w.objs[3].a > 6 && g.w.objs[3].a < 10, "dragging a slider"); h.key('Z', true); h.want(fabsf(g.w.objs[3].a - 2.5f) < 0.01f, "undoing a slider");
    { std::vector<Studio::Hnd> hs; g.sel = 3; g.handles(hs); bool f = false; for (auto& x : hs) if (x.k == Studio::H_ENDA && x.i == 1) { h.drag(x.p, x.p + P(1, 1)); f = true; break; } h.want(f && g.w.objs[3].a > 3.5f && fabsf(g.w.objs[3].ang - 45 * DEG) < 4 * DEG, "dragging an end"); h.key('Z', true); }
    h.click("GATE"); h.clickW(P(25, 8)); h.click("OPENED BY"); h.clickW(P(16, 12)); h.want(g.w.objs.size() == 5 && g.w.objs[4].link == 2, "linking a gate to an eye"); h.key(VK_DELETE); h.want(g.w.objs.size() == 4, "removing a part");
    h.clickW(P(10, 5)); h.go(20); shot("editor_new"); std::string before = partsText(g.w.objs);
    h.click("TEST"); h.want(g.testing && g.mode == MODE_PLAY && !g.solved, "starting a test"); h.go(60); h.want(!g.solved, "not solved at the start"); h.drag(P(10, 5), P(16, 5)); h.go(150); h.want(g.solved, "solving it in the test"); shot("editor_test"); h.clickW(P(16, 16)); h.want(g.mode == MODE_EDIT && g.proved && partsText(g.w.objs) == before, "returning with the bench unchanged and proved");
    std::string f1 = g.file; h.click("COPY"); h.click("PASTE"); h.want(partsText(g.w.objs) == before && g.file != f1 && g.proved, "copy and paste"); h.click("DELETE"); h.click("SURE?"); h.want(g.mode == MODE_MENU, "deleting");
    h.go(2); h.want(g.list.size() == 1 && g.list[0].name == "TEST ONE" && g.list[0].proved, "the list after deleting one of two"); h.click("EDIT"); h.want(g.mode == MODE_EDIT && partsText(g.w.objs) == before, "opening a saved bench"); h.click("GRID 0.25"); h.click("GRID 0.5"); h.want(g.snapI == 0, "the grid button"); g.snapI = 2;
    // every part: place it, look at its panel, take it away again
    for (int i = 0; i < EP_N; i++) { size_t n = g.w.objs.size(); h.click(EP[i]); h.clickW(P(22, 7)); h.want(g.w.objs.size() == n + 1 && g.sel == (int)n, EP[i]); h.go(2); h.key(VK_DELETE); h.want(g.w.objs.size() == n, "removing it"); }
    h.key(VK_ESCAPE); h.key(VK_ESCAPE); h.want(g.mode == MODE_MENU, "leaving"); h.go(2); { float x = g.W * 0.2f, y = 0; for (auto& s : g.spots) if (!strcmp(s.l, "EDIT")) y = s.p.y; h.at(P(x, y)); h.press(); } h.want(g.mode == MODE_PLAY && g.custom && !g.testing, "playing a saved bench");
    h.drag(P(10, 5), P(16, 5)); h.go(150); h.want(g.solved, "solving a saved bench"); h.clickW(P(16, 16)); h.go(2); h.want(g.mode == MODE_MENU && g.list.size() == 1 && g.list[0].solved, "the solved mark");
    // copies of campaign benches, for the pictures
    int pics[4] = { 11, 24, 40, NUM_LEVELS - 1 }; for (int k = 0; k < 4; k++) { g.load(pics[k]); g.editCurrent(); size_t n = g.w.objs.size(); h.want(n > 1, "editing a copy"); int best = 0; for (int i = 0; i < (int)n; i++) if (g.w.objs[i].flags & F_MOVE) best = i; if (k == 1) for (int i = 0; i < (int)n; i++) if (g.w.objs[i].kind == K_TANK) best = i; g.saveFile(); g.sel = best; h.at(P(0, 0)); h.go(30); char b[32]; snprintf(b, sizeof b, "editor_copy%d", k + 1); shot(b); if (k == 3) { g.sel = -1; h.go(3); shot("editor_none"); } }
    h.key(VK_ESCAPE); h.go(40); h.want(g.list.size() == 5, "five benches in the list"); shot("editor_list");
    fprintf(out, "%s%s editor by hand\n", h.bad.c_str(), h.bad.empty() ? "PASS" : "FAIL"); return h.bad.empty() ? 0 : 1;
}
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
    Studio g; snprintf(g.savePath, sizeof g.savePath, "%s\\selftest%d.sav", dir, shard); g.init(nullptr); g.unlocked = NUM_LEVELS; g.benchDir = std::string(dir) + "\\benches";
    if (shard >= NUM_CHAPTERS + SPARES) {
        int bad = 0; if (shard < SHARDS - 1) bad = tripTest(g, out, shard - NUM_CHAPTERS - SPARES);
        else { wipe(g.benchDir + "\\deleted"); wipe(g.benchDir); Renderer r; r.init(0, hi, false, 1600, 900); g.W = r.W; g.H = r.H; bad = handTest(g, r, out, dir); vkDeviceWaitIdle(r.dev); r.shutdown(); }
        fprintf(out, "part %d took %.1f s\n", shard, (GetTickCount() - t0) / 1000.0); fclose(out); return bad ? 1 : 0;
    }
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
    Studio g; snprintf(g.savePath, sizeof g.savePath, "%scaustica.sav", dir); g.benchDir = std::string(dir) + "benches"; g.init(&au);
    FrameDesc fd; LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    for (;;) {
        MSG msg; bool quit = false; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) quit = true; TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (quit || g.quit) break;
        if (IsIconic(g_hwnd)) { Sleep(30); continue; }
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0.0005f, 0.05f);
        g_in.shift = g_in.key[VK_SHIFT];
        RECT cr; GetClientRect(g_hwnd, &cr); if (cr.right <= 0 || cr.bottom <= 0) { Sleep(30); continue; }
        g.W = r.W; g.H = r.H; if (r.dirty || (int)cr.right != r.W || (int)cr.bottom != r.H) { r.dirty = true; }
        g.studioFrame(g_in, dt, fd); r.draw(fd);
        g_in.lp = g_in.rp = false; g_in.wheel = 0; g_in.nTyped = 0; memset(g_in.kp, 0, sizeof g_in.kp);
    }
    g.finish(); if (g.quit) DestroyWindow(g_hwnd);
    au.shutdown(); r.shutdown(); return 0;
}
