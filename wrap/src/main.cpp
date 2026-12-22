// CURIO - run a museum, starting with a rock. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"
#include "selftest.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* f, ...) { char b[4096]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "CURIO", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Game* G; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];

static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    G->isFull = on; g_r.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!G) return DefWindowProcA(h, m, wp, lp); Input& in = G->in;
    switch (m) {
    case WM_CLOSE: G->autosave(); G->quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize.x = 900; ((MINMAXINFO*)lp)->ptMinTrackSize.y = 560; return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) { memset(in.key, 0, sizeof in.key); in.ld = in.rd = in.md = false; } return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0; if (!rep) in.hit[k] = true; in.key[k] = true; if (((k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) || k == VK_F11) && !rep) { setFull(!G->isFull); in.hit[k] = false; } if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lh = in.ld = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: in.ld = false; if (!in.rd && !in.md) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: in.rh = in.rd = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: in.rd = false; if (!in.ld && !in.md) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: in.md = true; SetCapture(h); return 0;
    case WM_MBUTTONUP: in.md = false; if (!in.ld && !in.rd) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { float x = (float)(short)LOWORD(lp), y = (float)(short)HIWORD(lp); in.dx += x - in.mx; in.dy += y - in.my; in.mx = x; in.my = y; return 0; }
    }
    return DefWindowProcA(h, m, wp, lp);
}

// ---- --shots: a fixed tour rendered into shots\ without showing a window
static void runShots(int part) {   // part 1: the early game and the panels   part 2: the late game, every model, the font
    Game& g = *G; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); int count = part == 2 ? 30 : 0; const float dt = 1 / 60.0f; float mx = 640, my = 640; const int W = g_r.headW, H = g_r.headH;
    auto run = [&](float s) { for (int i = 0; i < tmax(1, (int)(s * 60)); i++) { memset(&g.in, 0, sizeof g.in); g.in.mx = mx; g.in.my = my; g.update(dt, (float)W, (float)H); } }; auto shot = [&](const char* n) { snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_%s.png", g_dir, ++count, n); g_r.frame(g.fi); LOG("shot %02d %s: %d ui quads", count, n, (int)g.fi.ui.size() / 6); }; auto cam = [&](float x, float z, float yaw, float pitch, float dist) { g.sc.to.x = x; g.sc.to.z = z; g.sc.to.yaw = yaw; g.sc.to.pitch = pitch; g.sc.to.dist = dist; g.sc.cam = g.sc.to; };
    auto grow = [&](u32 seed, int days) { g.sim = Sim(); g.sim.newGame(seed); Bot b(g.sim); b.placeAll(); for (int i = 0; i < days; i++) { b.evening(); b.day(); if (i < days - 1) { b.night(); g.sim.nextDay(); } } g.sim.ev.clear(); g.enterPlay(); LOG("day %d: rank %d, appeal %.0f, %d shown, %s", g.sim.s.day, g.sim.s.rank, g.sim.T, g.sim.shown, money(g.sim.s.cash).c_str()); };
    run(0.8f); g_r.frame(g.fi); if (part == 1) {
    shot("title"); g.startNew(); run(0.8f); g_r.frame(g.fi); shot("new_game"); g.tab = TAB_SHOP; g.sel = SEL_OFFER; g.selId = 0; run(0.3f); shot("dealers");
    grow(1000, 4); g.report = true; run(1.2f); shot("report"); g.report = false; g.sim.nextDay(); g.sim.openDoors(); g.speed = 1; run(18); g.toasts.clear(); cam(12, 20, 0.5f, 0.82f, 15); run(0.1f); shot("early_open"); g.tab = TAB_OFFICE; g.sub[TAB_OFFICE] = 2; run(0.1f); shot("expeditions"); g.sub[TAB_OFFICE] = 3; run(0.1f); shot("bank");
    grow(1077, 16); g.sim.nextDay(); g.sim.openDoors(); run(26); g.toasts.clear(); for (const Thing& t : g.sim.th) if (!t.type && t.x >= 0) { g.sel = SEL_THING; g.selId = t.uid; if (t.stand >= 1) break; } cam(13, 17, 0.35f, 0.85f, 19); run(0.1f); shot("mid_exhibit"); g.tab = TAB_BUILD; g.sel = SEL_ROOM; g.selId = 9; run(0.1f); shot("furniture"); g.sub[TAB_BUILD] = 1; run(0.1f); shot("rooms"); g.tab = TAB_STAFF; g.sel = SEL_PLOT; for (int k = 0; k < RN; k++) if (g.sim.canRoom(k)) g.selId = k; run(0.1f); shot("staff");
    g.tab = TAB_OFFICE; g.sub[TAB_OFFICE] = 0; g.sim.mail.clear(); for (int i = 0; i < 5; i++) { Letter l = { i, 1, I_PYRITE + i * 7, 2, 450 + i * 300 }; g.sim.mail.push_back(l); } g.sel = g.sim.vs.empty() ? 0 : SEL_VIS; if (g.sel) g.selId = g.sim.vs[g.sim.vs.size() / 2].id; run(0.1f); shot("letters"); g.sub[TAB_OFFICE] = 1; run(0.1f); shot("advertising");
    g.tab = TAB_NONE; g.sel = 0; { int u = g.sim.give(I_TRICE, 0.9f, 0); g.startPlace(u, -1); cam(12, 18, 0.5f, 0.85f, 16); mx = 660; my = 380; run(0.2f); shot("placing"); g.pl.on = false; mx = 640; my = 640; }
    g.sim.ag.clear(); g.sim.spawn(VT_THIEF); { Vis& v = g.sim.vs.back(); v.x = 12.5f; v.z = 21; v.st = VS_OUT; v.path.clear(); P2f p = { 12.5f, 30 }; v.path.push_back(p); v.pi = 0; v.carrying = true; v.carry = g.sim.th[0].uid; } run(0.1f); shot("thief"); g.sim.vs.pop_back(); g.toasts.clear();
    g.tab = TAB_STORE; g.sim.give(I_TREX, 0.3f, 0); run(0.1f); shot("storage"); g.tab = TAB_NONE; g.sim.open = false; g.sim.aucKind = I_MOON; g.sim.aucCond = 0.9f; g.sim.s.cash = 90000; g.sim.startAuction(); run(6); shot("auction"); g.sim.auc.state = 0; g.menu = true; run(0.2f); shot("menu"); g.settings = true; run(0.1f); shot("settings"); g.menu = g.settings = false;
    g.sim.vs.clear(); g.tab = TAB_BOOK; for (int c = 0; c < 7; c++) { g.sub[TAB_BOOK] = c; g.page = c * 10 + 4; run(0.1f); if (c == 0 || c == 6) shot("handbook"); }
    { Offer o = g.sim.mk(2, 2, 2); o.fake = true; o.stamped = true; o.badFact = 1; o.badKind = I_TREX; g.sim.of.push_back(o); g.tab = TAB_SHOP; g.sel = SEL_OFFER; g.selId = (int)g.sim.of.size() - 1; run(0.1f); shot("van_offer"); } g.tab = TAB_NONE; g.sel = 0; g.winShow = true; run(0.1f); shot("win"); return; }
    grow(1154, 45); g.sim.nextDay(); g.sim.openDoors(); g.speed = 1; run(28); g.toasts.clear(); g.floats.clear(); cam(15, 12, 0.5f, 0.86f, 33); run(0.1f); shot("late_wide"); cam(12, 18, -0.6f, 0.62f, 11); run(0.1f); shot("late_close"); g.sim.s.clock = 16.6f; g.eve = 0.95f; cam(14, 14, 0.4f, 0.75f, 24); run(0.1f); shot("late_dusk"); g.speed = 0; cam(16, 14, 0.5f + PI, 0.8f, 32); run(0.1f); shot("from_behind");
    // time a crowded frame, once the other half of the tour is off the graphics card
    for (int i = 0; i < 300; i++) { HANDLE o = OpenMutexA(SYNCHRONIZE, FALSE, "curio_shots1"); if (!o) break; CloseHandle(o); Sleep(50); }
    { LARGE_INTEGER f, a, b, c; QueryPerformanceFrequency(&f); double cp = 0, gp = 0; g.speed = 1; g.sim.s.clock = 13; while (g.sim.vs.size() < 250) g.sim.spawn(VT_ADULT); for (int i = 0; i < 240; i++) { QueryPerformanceCounter(&a); run(0.001f); QueryPerformanceCounter(&b); g_r.frame(g.fi); vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&c); cp += (double)(b.QuadPart - a.QuadPart); gp += (double)(c.QuadPart - b.QuadPart); } LOG("%d visitors: %.2f ms of game and %.2f ms of drawing a frame at 720p", (int)g.sim.vs.size(), cp * 1000 / f.QuadPart / 240, gp * 1000 / f.QuadPart / 240);
        std::vector<std::pair<size_t, int>> co; size_t tot = 0; for (int m = 0; m < M_N; m++) { size_t t = (g_r.mdl.m[m].on + g_r.mdl.m[m].gn) / 3 * (g.fi.inst[m].size() + g.fi.ghost[m].size()); tot += t; co.push_back({ t, m }); } std::sort(co.rbegin(), co.rend()); LOG("%d thousand triangles a pass. Heaviest:", (int)(tot / 1000)); for (int i = 0; i < 14; i++) LOG("   mesh %d: %d x %d = %d thousand", co[i].second, (int)(g.fi.inst[co[i].second].size() + g.fi.ghost[co[i].second].size()), (int)(g_r.mdl.m[co[i].second].on + g_r.mdl.m[co[i].second].gn) / 3, (int)(co[i].first / 1000)); }
    // every model, by itself, in contact sheets
    for (int p = 0; p < 6; p++) { run(0.02f); g.fi.ui.clear(); UI& u = g.ui; u.noClip(); u.rect(0, 0, u.W, u.H, HEX(0x50625e)); for (int i = 0; i < 12; i++) { int m = p * 12 + i; if (m >= M_BOX) break; float x = u.W / 2 - 640 + (i % 4) * 320.0f + 45, y = (i / 4) * 240.0f; u.thumb(m, x, y, 218); u.text(x + 110, y + 222, m < IT_N ? ITEMS[m].name : AMEN[m - IT_N].name, 16, PAPER, 1); } shot("models"); }
    { run(0.02f); g.fi.ui.clear(); UI& u = g.ui; u.noClip(); u.rect(0, 0, u.W, u.H, PAPER); const char* L[6] = { "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz", "0123456789 $%+-", ".,:;!?'\"()&/<>\x7f" }; for (int i = 0; i < 6; i++) u.text(30, 30 + i * 100.0f, L[i], 74, INK); u.text(30, 640, "The quick brown fox jumps over the lazy dog. 1,234,567", 26, INK); u.text(30, 680, "The quick brown fox jumps over the lazy dog. 1,234,567", 14, INK); shot("font"); }
}

// ---- --flow: plays the first two days through the real buttons, with made-up clicks and keys. No window, no graphics card.
static int runFlow() {
    g_r.mdl.build(); g_r.font.bake(); Game& g = *G; snprintf(g.savePath, sizeof g.savePath, "%sobj\\flow.sav", g_dir); remove(g.savePath); g.init(&g_r, 0); int bad = 0; const float dt = 1 / 60.0f; auto want = [&](const char* w, bool c) { LOG("flow %s: %s", c ? "ok  " : "FAIL", w); bad += !c; };
    auto wait = [&](int n) { for (int i = 0; i < n; i++) g.update(dt, 1280, 720); }; auto click = [&](float x, float y) { g.in.mx = x; g.in.my = y; wait(1); g.in.ld = g.in.lh = true; wait(1); g.in.ld = false; wait(2); }; auto key = [&](int k) { g.in.hit[k] = true; wait(2); }; auto at = [&](float x, float y, float z, bool cl) { float a = 0, b = 0; g.sc.project(V(x, y, z), a, b); if (cl) click(a, b); else { g.in.mx = a; g.in.my = b; wait(1); } };
    wait(10); want("no save, so the title offers a new museum", g.title && !g.hasSave); click(246, 380); want("new museum starts", !g.title && g.sim.s.day == 1); wait(120); key(VK_SPACE); want("doors stay shut with nothing on show", !g.sim.open); key('2'); want("2 opens storage", g.tab == TAB_STORE); click(400, 145); want("the rock places itself", g.sim.shown == 1);
    key('1'); size_t n0 = g.sim.th.size(); i64 c0 = g.sim.s.cash; int pr = (int)g.sim.of[0].price; click(388, 182); want("buying from a dealer", g.sim.th.size() == n0 + 1 && g.sim.s.cash == c0 - pr); key('2'); click(330, 145); want("place picks it up", g.pl.on && g.pl.uid); int X = 13, Z = 19; if (g.sim.canPlace(0, g.sim.th.back().kind, X, Z, g.pl.uid)) X = 11; at(X + 0.5f, 0, Z + 0.5f, true); const Thing& t = g.sim.th.back(); want("and a click on the floor puts it down there", t.x == X && t.z == Z && !g.pl.on);
    click(60, 400); g.sel = 0; at(X + 0.5f, 0.5f, Z + 0.5f, true); want("clicking an exhibit selects it", g.sel == SEL_THING && g.selId == t.uid); key(VK_ESCAPE); want("escape lets go", !g.sel && !g.menu); key('3'); click(390, 172); want("furniture is picked from the list", g.pl.on && g.pl.amen == A_BENCH); at(12.5f, 0, 20.5f, false); g.in.rd = g.in.rh = true; wait(1); g.in.rd = false; wait(2); want("right-click cancels", !g.pl.on); int p0 = g.sim.s.price; click(868, 39); want("ticket price goes up", g.sim.s.price == p0 + 1); click(796, 39); want("and down", g.sim.s.price == p0); at(20, 0, 20, true); want("clicking a plot offers it", g.sel == SEL_PLOT && g.selId == 10); key(VK_ESCAPE);
    click(1160, 685); want("the button opens the doors", g.sim.open); click(1066, 32); want("4x speed", g.speed == 3); int i = 0; for (; i < 60 * 60 && !g.report; i++) wait(1); want("the day ends with a report", g.report && g.sim.last.visitors > 0); LOG("flow       %d visitors, %s, %.0f s at 4x", g.sim.last.visitors, money(g.sim.s.cash).c_str(), i / 60.0f); key(VK_RETURN); want("next morning", !g.report && g.sim.s.day == 2); i64 c1 = g.sim.s.cash; size_t n1 = g.sim.th.size();
    key(VK_ESCAPE); want("escape opens the menu", g.menu); click(640, 395); want("back to the title, with a save", g.title && g.hasSave); wait(5); click(246, 350); want("continue brings it all back", !g.title && g.sim.s.day == 2 && g.sim.s.cash == c1 && g.sim.th.size() == n1); remove(g.savePath); return bad ? 5 : 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; bool test = cmd && strstr(cmd, "--selftest"), shots = cmd && strstr(cmd, "--shots"); char p[600];
    if (test || shots) { g_quiet = true; CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(400000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); SetCurrentDirectoryA(g_dir); }
    if (cmd && strstr(cmd, "--flow")) { g_quiet = true; snprintf(p, sizeof p, "%sobj\\flow.log", g_dir); g_log = fopen(p, "w"); G = new Game(); ExitProcess(runFlow()); }
    if (test) { // the click-through runs alongside, and if shots.req exists so do the two halves of the picture tour, each in its own process
        HANDLE h[3] = {}; bool tour = GetFileAttributesA("shots.req") != INVALID_FILE_ATTRIBUTES; char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); for (int i = 0; i < (tour ? 3 : 1); i++) { if (i) snprintf(p, sizeof p, "\"%s\" --shots%d", me, i); else snprintf(p, sizeof p, "\"%s\" --flow", me); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, p, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); h[i] = pi.hProcess; } }
        g_log = fopen("obj\\selftest.log", "w"); int r = runSelftest(); fclose(g_log); g_log = 0; for (HANDLE x : h) if (x) { DWORD code = 9; WaitForSingleObject(x, INFINITE); GetExitCodeProcess(x, &code); CloseHandle(x); if (code) r = 4; } ExitProcess(r);
    }
    int part = shots ? atoi(strstr(cmd, "--shots") + 7) : 0; if (shots) snprintf(p, sizeof p, "%sobj\\shots%d.log", g_dir, part); else snprintf(p, sizeof p, "%swrap.log", g_dir); g_log = fopen(p, "w"); SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; G = new Game();
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "curio"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 4 / 5, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "curio", "CURIO", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    if (shots && part == 1) CreateMutexA(0, FALSE, "curio_shots1");
    g_r.init(g_wnd, hi); if (shots) { G->init(&g_r, 0); DWORD t = GetTickCount(); runShots(part); vkDeviceWaitIdle(g_r.dev); LOG("shots: done in %.1f s", (GetTickCount() - t) / 1000.0f); ExitProcess(0); }
    snprintf(G->savePath, sizeof G->savePath, "%scurio.sav", g_dir); snprintf(G->setPath, sizeof G->setPath, "%scurio_settings.sav", g_dir); G->loadSettings(); g_a.init(); G->init(&g_r, &g_a); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd);
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        if (G->in.hit[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\shot_%u.png", g_dir, (unsigned)GetTickCount()); }
        RECT c; GetClientRect(g_wnd, &c); G->update(dt, (float)tmax(1L, c.right), (float)tmax(1L, c.bottom)); if (G->wantFull) { G->wantFull = false; setFull(!G->isFull); } g_r.frame(G->fi);
    }
    G->saveSettings(); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
