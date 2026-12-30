// LONG LADDER - it doesn't fit through there either. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* f, ...) { char b[4096]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "LONG LADDER", MB_ICONERROR | MB_OK); ExitProcess(1); }
static Renderer g_r; static Audio g_a; static Game* G; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];

static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    G->isFull = on; g_r.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!G) return DefWindowProcA(h, m, wp, lp); Input& in = G->in; static int wheel = 0;
    switch (m) {
    case WM_CLOSE: G->quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize.x = 960; ((MINMAXINFO*)lp)->ptMinTrackSize.y = 580; return 0;
    case WM_KILLFOCUS: memset(in.key, 0, sizeof in.key); in.ld = false; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0, alt = k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000); if (!rep && !alt) in.hit[k] = true; in.key[k] = true; if ((alt || k == VK_F11) && !rep) setFull(!G->isFull); if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lh = in.ld = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: in.ld = false; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: wheel += GET_WHEEL_DELTA_WPARAM(wp); while (wheel >= 120) { wheel -= 120; in.wheel++; } while (wheel <= -120) { wheel += 120; in.wheel--; } return 0;
    case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(lp); in.my = (float)(short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}
// the key that makes a move, pressed the way a player would
static void press(Game& g, int m) {
    static const int K[4] = { 'D', 'S', 'A', 'W' }; g.in.key[VK_SHIFT] = false; if (m < 4) g.in.hit[K[m]] = true; else if (m < 6) { g.in.key[VK_SHIFT] = true; g.in.hit[g.cur.ax ? (m == MV_SLIDE_POS ? 'S' : 'W') : (m == MV_SLIDE_POS ? 'D' : 'A')] = true; } else g.in.hit[m == MV_CW ? 'E' : m == MV_CCW ? 'Q' : VK_SPACE] = true;
}

// ---- --selftest: every job is solved, proven to need its trick, and then played through the real keys. No window, no graphics card.
static int runTest() {
    int bad = 0; auto want = [&](const std::string& w, bool c) { LOG("test %s: %s", c ? "ok  " : "FAIL", w.c_str()); bad += !c; }; g_r.font.bake(); g_r.mdl.build(); want("the models are whole " + g_r.mdl.wrong, g_r.mdl.wrong.empty()); want("the letters are there " + g_r.font.wrong, g_r.font.wrong.empty()); LOG("%d thousand triangles", (int)(g_r.mdl.ix.size() / 3000));
    // the rules, one by one, on a small board
    { Board b; St s, o; Info I; parseMap("#########|#.......#|#.......#|#HH@HR.o#|#...~...#|#...=...#|#.......#|#########", b, s); want("walking sideways carries the whole ladder", stepSim(b, s, MV_UP, o) && o.l == s.l - 9 && o.p == s.p - 9); want("the front pushes a crate only with room behind it", stepSim(b, s, MV_RIGHT, o) && !stepSim(b, o, MV_RIGHT, o, &I) && I.why == WHY_CRATE); want("sliding keeps you where you are", stepSim(b, s, MV_SLIDE_POS, o) && o.p == s.p && o.l == s.l + 1); St q = o; stepSim(b, q, MV_SLIDE_POS, o, &I); want("a slide can't push into a wall", I.why == WHY_CRATE); want("turning at the middle needs two small corners", stepSim(b, s, MV_CW, o, &I) && I.sweep.size() == 16); St e = s; e.p = e.l; want("turning at the end needs one big one", !stepSim(b, e, MV_CW, o, &I) && I.sweep.size() == 23); St d; want("it can be put down", stepSim(b, s, MV_LADDER, d) && !d.held); stepSim(b, d, MV_RIGHT, d); stepSim(b, d, MV_RIGHT, d); want("and picked up by the other end", stepSim(b, d, MV_LADDER, o) && o.on(b, o.p) == 4); for (int k = 0; k < 400; k++) { St a = s; Rng r; r.s = 5 + k * 77; for (int i = 0; i < 60; i++) { St n; if (stepSim(b, a, r.i(MV_N), n)) a = n; int g = a.on(b, a.p); if (a.held && (g < 0 || b.t[a.p] != T_FLOOR)) { want("you never leave the ladder while holding it", false); return 5; } for (int j = 0; j < LEN; j++) if (b.t[a.tile(b, j)] == T_WALL || (a.held && a.crate(a.tile(b, j)) >= 0)) { want("the ladder is never inside anything", false); return 5; } } } }
    Solver S; Game& g = *G; static const int F[10] = { R_NOTURN, R_NOSHIFT, R_NOSHIFTPUSH, R_NOPUSH, R_NODROP, R_SAMEGRIP, R_LOWHIGH, R_NOBRIDGE, R_NOREGRIP, R_NOACROSS }; static const char* const FN[10] = { "turn", "slide", "push by sliding", "push", "let go", "pick it up elsewhere", "reach over low things", "bridge", "change grip", "push across water" };
    g.init(&g_r, 0);
    for (int i = 0; i < NLV; i++) {
        Board b; St s; if (!parseMap(LV[i].map, b, s)) { want(fmt("job %d can be read", i + 1), false); continue; } int gl = LV[i].gy * b.w + LV[i].gx; int e = S.run(b, s, 0, gl, LV[i].gax, 2000000); std::vector<int> p = e >= 0 ? S.path(e) : std::vector<int>(); std::string need, wrong; if (e < 0) { want(fmt("job %d can be done", i + 1), false); continue; }
        for (int f = 0; f < 10; f++) { Solver T; int k = T.run(b, s, F[f], gl, LV[i].gax, 2000000); if (k < 0 && !T.full) { need += need.empty() ? "" : ", "; need += FN[f]; } if ((LV[i].needs & F[f]) && k >= 0) wrong += std::string(" not ") + FN[f]; }
        LOG("job %2d %-22s %2d steps  %-34s impossible without: %s", i + 1, LV[i].name, (int)p.size(), pathText(p).c_str(), need.c_str()); if (!wrong.empty()) want(fmt("job %d needs its trick:%s", i + 1, wrong.c_str()), false); if (p.size() > 26) want(fmt("job %d is short enough", i + 1), false);
        if (LV[i].px < 0 || LV[i].px >= b.w || LV[i].py >= b.h || b.t[LV[i].py * b.w + LV[i].px] != T_WALL) want(fmt("job %d: something to put the prize on", i + 1), false); for (int k = 0; k < LEN; k++) if (b.t[gl + k * (LV[i].gax ? b.w : 1)] != T_FLOOR) want(fmt("job %d: the marked place is on the ground", i + 1), false);
        // the same solution through the keys, at an uneven frame rate
        g.load(i); g.st = ST_PLAY; g.menu = false; Rng q; q.s = 9 + i; for (int m : p) { press(g, m); for (float t = 0; t < .5f;) { float dt = q.f(.002f, .030f); t += dt; g.update(dt, 1600, 900); } } if (!g.won || g.steps != (int)p.size()) want(fmt("job %d can be played with the keys (%d of %d steps)", i + 1, g.steps, (int)p.size()), false);
        g.load(i); for (size_t k = 0; k + 1 < p.size(); k++) { press(g, p[k]); for (int t = 0; t < 30; t++) g.update(1 / 60.f, 1600, 900); } g.in.key[VK_SHIFT] = false; int n = g.steps; g.in.hit['R'] = true; g.update(.016f, 1600, 900); bool back = g.steps == 0; g.in.hit['Z'] = true; g.update(.016f, 1600, 900); back &= g.steps == n; for (int k = 0; k < n; k++) { g.in.hit['Z'] = true; g.update(.016f, 1600, 900); } if (!back || Solver::key(g.cur, false) != Solver::key(g.start, false)) want(fmt("job %d can be undone to the start", i + 1), false);
    }
    // fast fingers: three keys in three frames, none lost, and the same steps at any frame rate when a key is held
    g.load(0); g.st = ST_PLAY; int at[3]; int k = 0; for (float fps : { 30.f, 60.f, 500.f }) { g.load(0); g.in = Input(); g.in.key['S'] = g.in.hit['S'] = true; for (int t = 0; t < (int)(.40f * fps); t++) g.update(1 / fps, 1600, 900); at[k++] = g.steps; g.in = Input(); } LOG("steps in 0.4 s with a key held: %d at 30, %d at 60, %d at 500 frames", at[0], at[1], at[2]); want("the clock decides, not the frames", at[0] == at[1] && at[1] == at[2] && at[0] >= 2);
    g.load(1); g.in.wheel = 1; int g0 = g.cur.on(g.b, g.cur.p); for (int t = 0; t < 30; t++) g.update(1 / 60.f, 1600, 900); want("the wheel slides the ladder", g.cur.on(g.b, g.cur.p) != g0 || g.refused); LOG("%s", bad ? "SOMETHING IS WRONG" : "all jobs are fine"); return bad ? 5 : 0;
}

// ---- --shots: a tour rendered into shots\ without showing a window
static void runShots() {
    Game& g = *G; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); const float W = (float)g_r.headW, H = (float)g_r.headH; auto run = [&](float s) { for (int i = 0; i < tmax(1, (int)(s * 60 + .5f)); i++) { g.in.mx = 5; g.in.my = 400; g.update(1 / 60.f, W, H); } }; auto shot = [&](const std::string& n) { snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%s.png", g_dir, n.c_str()); g_r.frame(g.fi); }; g_r.frame(g.fi);
    auto look = [&](vec3 e, vec3 a, float f) { g.shotEye = e; g.shotAt = a; g.shot = f; }; Solver S; run(1); shot("00_title"); g.st = ST_PLAY;
    for (int i = 0; i < NLV; i++) { g.load(i); run(.6f); shot(fmt("job%02d_a", i + 1)); int e = S.run(g.b, g.cur, 0, g.goalTile(), g.L->gax, 2000000); std::vector<int> p = S.path(e); for (size_t k = 0; k < p.size(); k++) { press(g, p[k]); run(.13f); if (k == p.size() / 2) shot(fmt("job%02d_b", i + 1)); run(.3f); } g.in.key[VK_SHIFT] = false; run(.45f); if (i < 3 || i == 5) shot(fmt("job%02d_c", i + 1)); run(1); if (i < 5 || i == NLV - 1) shot(fmt("job%02d_d", i + 1)); }
    g.load(2); run(.5f); auto me = [&]() { return V((float)g.b.x(g.cur.p), 0, (float)g.b.y(g.cur.p)); }; vec3 m = me(); look(m + V(1.6f, 1.5f, 2.6f), m + V(0, .7f, 0), .60f); run(.05f); shot("man_front"); look(m + V(2.0f, 1.9f, -1.8f), m + V(0, .75f, 0), .60f); run(.05f); shot("man_back"); look(m + V(.65f, 1.3f, .75f), m + V(.1f, .92f, .2f), .5f); run(.05f); shot("man_hand"); look(m + V(1.6f, 1.5f, 2.6f), m + V(0, .7f, 0), .60f); press(g, MV_RIGHT); run(.08f); shot("man_walk"); run(.4f);
    g.load(4); run(.5f); m = me(); look(m + V(1.9f, 1.7f, 2.6f), m + V(0, .7f, 0), .75f); g.in.wheel = 1; run(.10f); shot("man_slide"); run(.5f); g.shot = 0; g.load(5); run(.5f); m = me(); look(m + V(-1.6f, 1.6f, 3.0f), m + V(0, .6f, 0), .80f); press(g, MV_LADDER); for (int k = 0; k < 4; k++) { run(.075f); shot(fmt("man_down%d", k)); } run(.6f); shot("man_empty"); g.shot = 0; run(.1f);
    for (int k = 0; k < 3; k++) { g.load(k == 0 ? 1 : k == 1 ? 2 : 4); run(.5f); vec3 q = g.propAt; if (k == 2) { g.won = true; g.wonFx = true; g.wonT = 1.2f; q.y = 1.4f; } look(q + V(.8f, .85f, 1.8f), q + V(0, k == 1 ? .6f : .3f, 0), k == 2 ? .8f : .6f); run(.05f); shot(k == 0 ? "prop_cat" : k == 1 ? "prop_lamp" : "prop_banner"); } g.load(7); run(.3f); { vec3 q = V((float)g.b.x(g.cur.c[0]), .5f, (float)g.b.y(g.cur.c[0])); look(q + V(1.6f, 1.9f, 2.4f), q, .7f); run(.05f); shot("prop_crate"); look(V(-1.0f, 2.6f, g.b.h * .55f + 3.2f), V(-1.8f, .3f, g.b.h * .55f + .3f), .75f); run(.05f); shot("prop_hauler"); } g.load(8); run(.3f); look(V(4.5f, 2.6f, 7), V(4, .3f, 3.4f), .8f); run(.05f); shot("prop_fence"); g.shot = 0;
    g.load(2); run(.5f); g.in.hit['Q'] = true; run(.12f); shot("refused"); run(.5f); g.in.hit['E'] = true; run(.14f); shot("turning"); run(.5f); g.menu = true; run(.2f); shot("menu"); g.menu = false;
    { g.fi.ui.clear(); UI& u = g.ui; Input z; u.begin(&g.fi.ui, &g_r.font, &z, W / (H / 720), H / 720); u.rect(0, 0, u.W, 720, HEX(0x212528)); const char* T[4] = { "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "0123456789", ".,:!?-+/()'\"=<>*" }; for (int i = 0; i < 4; i++) u.text(30, 30 + i * 130.0f, T[i], 90, INK); u.text(30, 580, "The quick brown fox jumps over the lazy dog, 12 steps.", 24, INK); u.text(30, 630, "The quick brown fox jumps over the lazy dog, 12 steps.", 14, INK); shot("font"); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; auto has = [&](const char* s) { return cmd && strstr(cmd, s) != 0; }; bool test = has("--selftest"), shots = has("--shots"); char p[600];
    if (test || shots) { g_quiet = true; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); SetCurrentDirectoryA(g_dir); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(300000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    snprintf(p, sizeof p, "%s%s", g_dir, test ? "obj\\selftest.log" : shots ? "obj\\shots.log" : "long-ladder.log"); g_log = fopen(p, "w"); G = new Game(); if (test) ExitProcess(runTest());
    SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; if (shots) { g_r.headW = 1600; g_r.headH = 900; } WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "longladder"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 4 / 5, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "longladder", "LONG LADDER", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); g_r.init(g_wnd, hi); QueryPerformanceCounter(&t1); LOG("started in %.2f s, %d thousand triangles of models", (t1.QuadPart - t0.QuadPart) / (double)f.QuadPart, (int)(g_r.mdl.ix.size() / 3000));
    if (shots) { G->init(&g_r, 0); G->update(1 / 60.0f, (float)g_r.headW, (float)g_r.headH); runShots(); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    snprintf(G->savePath, sizeof G->savePath, "%slong-ladder.sav", g_dir); g_a.init(); G->init(&g_r, &g_a); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        RECT c; GetClientRect(g_wnd, &c); G->update(dt, (float)tmax(1L, c.right), (float)tmax(1L, c.bottom)); if (G->wantFull) { G->wantFull = false; setFull(!G->isFull); } g_r.frame(G->fi);
    }
    G->save(); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
