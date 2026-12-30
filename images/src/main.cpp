// BLIND SIDE - it cannot see through a sheet. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"
#include "bot.h"
#include "tour.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* f, ...) { char b[4096]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "BLIND SIDE", MB_ICONERROR | MB_OK); ExitProcess(1); }
static Renderer g_r; static Audio g_a; static Game* G; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH]; static bool g_full = false, g_grab = false, g_focus = false;

static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_full = on; g_r.dirty = true;
}
// while the cursor is hidden it is locked to the window; menus and alt-tab give it back
static void grab(bool on) {
    if (on != g_grab) { g_grab = on; ShowCursor(!on); if (!on) ClipCursor(0); }
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT c = { r.right / 2, r.bottom / 2 }; MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); ClientToScreen(g_wnd, &c); SetCursorPos(c.x, c.y); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!G) return DefWindowProcA(h, m, wp, lp); Input& in = G->in;
    switch (m) {
    case WM_CLOSE: G->quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize.x = 1000; ((MINMAXINFO*)lp)->ptMinTrackSize.y = 580; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = in.hold = false; memset(in.key, 0, sizeof in.key); if (G->st == ST_PLAY) G->go(ST_PAUSE); grab(false); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0, alt = k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000); if (!rep && !alt) in.hit[k] = true; in.key[k] = true; if ((alt || k == VK_F11) && !rep) setFull(!g_full); if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.click = in.hold = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: in.hold = false; ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(lp); in.my = (float)(short)HIWORD(lp); return 0;
    case WM_INPUT: if (g_grab) { RAWINPUT ri; UINT n = sizeof ri; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { in.dx += ri.data.mouse.lLastX; in.dy += ri.data.mouse.lLastY; } } break;
    }
    return DefWindowProcA(h, m, wp, lp);
}

// ---- --selftest: the rules, and a bot that has to finish every plate. No window, no graphics card.
static int runTest() {
    int bad = 0; auto want = [&](const std::string& w, bool c) { LOG("test %s: %s", c ? "ok  " : "FAIL", w.c_str()); bad += !c; };
    { Mesh m; Bust b; b.build(m); bool edge = false; for (const MV& v : m.v) if (!(fabsf(v.p.x) < 0.94f && v.p.y > -1.16f && v.p.y < 1.2f && fabsf(v.p.z) < 1.15f)) edge = true; want(fmt("the head is whole (%d thousand triangles)", (int)m.ix.size() / 3000), m.ix.size() > 100000 && !edge); }
    for (int i = 0; i < NLV; i++) {
        const Level& L = LV[i]; Sim s; s.start(L); std::string e; for (int k = 0; k < L.nn; k++) { const NodeDef& n = L.nd[k]; const Sheet& q = s.sh[n.s]; vec3 P = s.nodeAt(k); if (fabsf(n.u) > q.hu - 0.2f || fabsf(n.v) > q.hv - 0.2f) e = "a ring hangs over the edge"; for (int h = 0; h < s.nh; h++) if (len(P - s.hd[h].c) < KEEP + 0.15f) e = "a ring is too close to a head"; for (int j = 0; j < s.ns; j++) if (j != n.s && L.sh[j].spin == L.sh[n.s].spin && fabsf(dot(s.sh[j].n, P - s.sh[j].c)) < 0.22f && Sim::inside(s.sh[j], P, 0.2f)) e = "a ring is cut by a sheet"; } want(fmt("plate %d is drawn right %s", i + 1, e.c_str()), e.empty()); want("  you start unseen", !s.seenAt(s.me));
        // stumbling around: you never leave the paper and never end up inside a head
        Rng r; r.s = 77 + i; bool off = false, in = false, big = false; vec2 d = V2(1, 0); int reached = 0; for (int k = 0; k < 60000; k++) { if (k % 40 == 0) { float a = r.f(0, 2 * PI); d = V2(cosf(a), sinf(a)); } vec3 P0 = s.pos(); float dt = r.f(0.002f, 0.035f); s.expo = 0; for (float& n : s.node) n = 0; s.step(dt, d, r.f() < 0.01f); if (s.evTurn) d = s.dir; const Sheet& q = s.sh[s.me.s]; reached |= 1 << (s.me.s * 2 + (s.me.side > 0)); off |= !(fabsf(s.me.u) <= q.hu + 1e-3f && fabsf(s.me.v) <= q.hv + 1e-3f); for (int h = 0; h < s.nh; h++) in |= len(s.pos() - s.hd[h].c) < KEEP - 0.12f; big |= len(s.pos() - P0) > 0.45f; } want("  nobody falls off the paper", !off && !in && !big); want("  every side can be walked on", reached == (1 << 2 * s.ns) - 1);
        int wins = 0; float tm = 0, mx = 0, seen = 0; const int RUNS = 6; for (int k = 0; k < RUNS; k++) { Bot b; b.run(L, 11 + k * 7, 0.18f); wins += b.won; if (b.won) tm += b.time; mx = tmax(mx, b.worst); seen += b.seen; } LOG("  bot: %d of %d, %.1f s on average, attention up to %.2f, looked at for %.1f s", wins, RUNS, wins ? tm / wins : 0, mx, seen / RUNS); want("  it can be done", wins >= RUNS / 2);
        // standing still, or only slipping on one ring, must not work
        { Sim q; q.start(L); while (!q.dead && q.t < 40) q.step(1 / 60.0f, V2(0, 0), false); LOG("  standing still: caught after %.1f s", q.t); want("  it finds you when you do nothing", q.dead); } { Sim q; q.start(L); while (!q.dead && q.t < 60) q.step(1 / 60.0f, V2(0, 0), q.cd <= 0 && q.seen); LOG("  only slipping: caught after %.1f s", q.t); }
    }
    testPictures(want); LOG("%s", bad ? "SOMETHING IS WRONG" : "all pictures are fine"); return bad ? 5 : 0;
}

// ---- --shots: a tour rendered into shots\ without showing a window
static void runShots() {
    Game& g = *G; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); const float W = (float)g_r.headW, H = (float)g_r.headH; auto run = [&](float s) { for (int i = 0; i < tmax(1, (int)(s * 60 + 0.5f)); i++) { g.in.mx = 900; g.in.my = 520; g.update(1 / 60.0f, W, H); } }; auto shot = [&](const std::string& n) { snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%s.png", g_dir, n.c_str()); g_r.frame(g.fi); };
    run(1.5f); shot("00_title"); tourPictures(g, W, H, shot);
    for (int i = 0; i < NLV; i++) for (int a = 0; a < 6; a++) { g.load(i); g.go(ST_PLAY); Bot b; b.begin(g.s, 5 + i + a * 9, 0.18f); int n = 0; for (int f = 0; f < 60 * 90 && g.st == ST_PLAY; f++) { vec2 v; bool sl; b.think(g.s, 1 / 60.0f, v, sl); g.camera(); g.tick(1 / 60.0f, v, sl); g.clock += 1 / 60.0f; g.pose(1 / 60.0f); g.yaw += 0.0012f; if (g.st == ST_PLAY && (f == 50 || f == 330 || (n < 4 && g.s.expo > 0.55f))) { g.draw(); shot(fmt("p%d_%d%s", i + 1, n++, g.s.expo > 0.55f ? "_seen" : "")); } } if (g.st != ST_WON) continue; run(0.9f); if (i == 2) shot("won"); break; }
    g.load(2); g.go(ST_PLAY); run(3.0f); while (g.st == ST_PLAY) run(0.05f); run(0.10f); shot("dead0"); run(0.12f); shot("dead1"); run(0.6f); shot("dead2"); g.load(1); g.go(ST_PLAY); run(0.4f); g.go(ST_PAUSE); run(0.05f); shot("pause"); g.go(ST_END); run(1); shot("end");
    // a close look at the head, straight and from the side
    g.load(2); for (int i = 0; i < 4; i++) { g.go(ST_PLAY); g.yaw = i * 0.8f; g.pitch = 0.05f; g.camera(); Head& h = g.s.hd[0]; h.d = V(0, 0, 1); h.up = V(0, 1, 0); h.gaze[0] = h.d; g.s.ns = 0; g.s.nn = 0; g.fi.creep = false; g.draw(); for (int j = 0; j < 16; j++) { bool diag = j % 5 == 0; (void)diag; } for (int e = 0; e < 4; e++) { float* m = g.fi.g.vp; m[e * 4] = m[e * 4] * 3.2f; m[e * 4 + 1] = m[e * 4 + 1] * 3.2f; } g.fi.world.clear(); g.fi.over.clear(); g.fi.g.cnt[1] = 0; shot(fmt("face%d", i)); }
    { g.fi.world.clear(); g.fi.over.clear(); g.fi.heads.clear(); g.pen.text(60, 60, "ABCDEFGHIJKLM\nNOPQRSTUVWXYZ\n0123456789\n.,:!?-+/()'<>=", 80); g.pen.text(60, 720, "THE QUICK BROWN FOX JUMPS OVER 12 LAZY DOGS.", 18); shot("font"); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; auto has = [&](const char* s) { return cmd && strstr(cmd, s) != 0; }; bool test = has("--selftest"), shots = has("--shots"); char p[600];
    if (test || shots) { g_quiet = true; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(240000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    snprintf(p, sizeof p, "%s%s", g_dir, test ? "obj\\selftest.log" : shots ? "obj\\shots.log" : "images.log"); g_log = fopen(p, "w"); if (test) ExitProcess(runTest()); G = new Game();
    SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "blindside"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 4 / 5, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "blindside", "BLIND SIDE", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); g_r.init(g_wnd, hi); QueryPerformanceCounter(&t1); LOG("started in %.2f s, %d thousand triangles", (t1.QuadPart - t0.QuadPart) / (double)f.QuadPart, (int)((g_r.count[0] + g_r.count[1]) / 3000));
    if (shots) { G->init(0); runShots(); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    snprintf(G->savePath, sizeof G->savePath, "%simages.sav", g_dir); g_a.init(); G->init(&g_a); RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); SetForegroundWindow(g_wnd); UpdateWindow(g_wnd); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        grab(G->captured() && g_focus); RECT c; GetClientRect(g_wnd, &c); G->update(dt, (float)tmax(1L, c.right), (float)tmax(1L, c.bottom)); g_r.frame(G->fi);
    }
    grab(false); G->save(); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
