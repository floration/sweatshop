// megalobe - an ordinary city with a few buildings in it that are over five kilometers tall. Raw C++17 + Vulkan + Win32, no libraries.
#include "endless.h"

static FILE* g_log; static bool g_quiet, g_focus = true, g_full, g_cap, g_keys[256], g_prev[256]; static float g_mx, g_my, g_wheel; static HWND g_wnd; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "megalobe", MB_OK | MB_ICONERROR); ExitProcess(1); }
static double now() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart / (double)f.QuadPart; }

static void setFullscreen(bool on) {
    if (on == g_full) return; g_full = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
// hidden and locked to the window while playing, free in menus. Checked every frame, because Windows drops the clip now and then
static void keepPointer(bool on) {
    if (GetForegroundWindow() != g_wnd || IsIconic(g_wnd)) on = false; if (!on) { if (g_cap) { g_cap = false; ClipCursor(0); SetCursor(LoadCursor(0, IDC_ARROW)); } return; }
    RECT r, c; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); if (!GetClipCursor(&c) || !EqualRect(&r, &c)) ClipCursor(&r); if (!g_cap) { g_cap = true; g_mx = g_my = 0; SetCursor(0); } SetCursorPos((r.left + r.right) / 2, (r.top + r.bottom) / 2);
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_SETCURSOR: if (g_cap && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (g_cap && GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } break; }
    case WM_LBUTTONDOWN: g_keys[VK_LBUTTON] = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_keys[VK_LBUTTON] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_keys[VK_RBUTTON] = true; return 0;
    case WM_RBUTTONUP: g_keys[VK_RBUTTON] = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.f; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (wp == VK_RETURN && (lp & (1 << 29))) { if (!(lp & (1 << 30))) setFullscreen(!g_full); return 0; } if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_SETFOCUS: g_focus = true; break;
    case WM_KILLFOCUS: g_focus = false; keepPointer(false); memset(g_keys, 0, sizeof g_keys); break;
    }
    return DefWindowProcA(h, m, wp, lp);
}
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }
static bool pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return false; TranslateMessage(&m); DispatchMessageA(&m); } return true; }

static bool g_live; // self-test: the real game loop with keys from a list
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) { LOG("CRASH: code %08x at exe+%llx", (unsigned)e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0))); return g_quiet ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH; }
static std::string savePath() { return std::string(g_dir) + (g_live ? "test_results\\live.sav" : "megalobe.sav"); }
static void save(const Game& G, const Scene& S) { FILE* f = fopen(savePath().c_str(), "w"); if (!f) return; const Settings& s = S.set; const bool away = G.C.endless; std::vector<int> seen_ = G.home.seen; if (!away) { seen_.clear(); for (size_t i = 0; i < G.seen.size(); i++) if (G.seen[i]) seen_.push_back((int)i); } fprintf(f, "megalobe 6\n%u 0 0 %d %d %d %d %.1f %.2f\n%d %d %d %d %d %d %d\n", away ? G.home.seed : G.C.seed, G.up[0], G.up[1], G.up[2], G.up[3], G.highest, G.tod, s.sens, s.vol, s.scale, s.fov, s.sway, s.clock, s.shadows); fprintf(f, "%d ", s.lens); for (bool o : G.owns) fprintf(f, "%d ", (int)o); fprintf(f, "%d\n", (int)seen_.size()); for (int i : seen_) fprintf(f, "%d ", i); fprintf(f, "\n%d %d\n%u", (int)G.dev[0], (int)G.dev[1], G.cleared); for (float b : G.best) fprintf(f, " %.1f", b); Recipe r = away ? G.home.rc : G.C.rc; fprintf(f, "\n%d", (int)RECIPE_KEYS); for (int k = 0; k < RECIPE_KEYS; k++) fprintf(f, " %d", dial(r, k)); fprintf(f, "\n"); fclose(f); }
static u32 load(Game& G, Scene& S) {
    FILE* f = fopen(savePath().c_str(), "r"); if (!f) return 1; int v = 0; u32 seed = 1; Settings s; Game* g = &G; int m, d, u[4]; float h, t;
    if (fscanf(f, "megalobe %d", &v) == 1 && v >= 1 && v <= 6 && fscanf(f, "%u %d %d %d %d %d %d %f %f", &seed, &m, &d, u, u + 1, u + 2, u + 3, &h, &t) == 9) { for (int i = 0; i < 4; i++) g->up[i] = tmax(0, tmin(3, u[i])); g->highest = clampf(h, 0, 90000); g->tod = clampf(t, 0, 23.99f);
        if (fscanf(f, "%d %d %d %d %d %d %d", &s.sens, &s.vol, &s.scale, &s.fov, &s.sway, &s.clock, &s.shadows) == 7) { s.sens = tmax(1, tmin(15, s.sens)); s.vol = tmax(0, tmin(10, s.vol)); s.scale = tmax(4, tmin(15, s.scale)); s.fov = tmax(45, tmin(90, s.fov)); s.sway = tmax(0, tmin(3, s.sway)); s.clock = tmax(0, tmin(5, s.clock)); s.shadows = s.shadows != 0; int l, a[Game::OWN] = {}, n; bool ok = v > 1 && fscanf(f, "%d", &l) == 1; for (int i = 0; i < (v == 2 ? 2 : v < 6 ? 6 : Game::OWN) && ok; i++) ok = fscanf(f, "%d", &a[i]) == 1; if (ok && fscanf(f, "%d", &n) == 1) { s.lens = tmax(0, tmin(2, l)); for (int i = 0; i < Game::OWN; i++) g->owns[i] = a[i] != 0; g->had.clear(); for (int q; n-- > 0 && fscanf(f, "%d", &q) == 1;) g->had.push_back(q); int d0, d1; if (fscanf(f, "%d %d", &d0, &d1) == 2) g->dev[0] = d0 != 0, g->dev[1] = d1 != 0; u32 c; if (v > 3 && fscanf(f, "%u", &c) == 1) { g->cleared = c & ((1u << Game::MISSIONS) - 1); if (g->cleared >> Game::J_STORM & 1) g->owns[6] = true; for (float& b : g->best) if (fscanf(f, "%f", &b) != 1) b = 0; } Recipe r; int keys = 0; ok = v > 4 && fscanf(f, "%d", &keys) == 1 && keys == RECIPE_KEYS; for (int k = 0; k < RECIPE_KEYS && ok; k++) ok = fscanf(f, "%d", &dial(r, k)) == 1; if (ok) { tidy(r); S.draft = r; } } S.set = s; } }
    fclose(f); return seed;
}

#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; } const bool test = strstr(cmd, "--test") != 0; g_quiet = test; if (test) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); g_log = fopen((std::string(g_dir) + (test ? "test_results\\log.txt" : "megalobe.log")).c_str(), "w");
    SetUnhandledExceptionFilter(crashed); std::set_terminate([] { const char* why = "?"; try { if (std::current_exception()) std::rethrow_exception(std::current_exception()); } catch (const std::exception& e) { why = e.what(); } catch (...) {} fatal("stopped by an exception nobody caught: %s", why); });
    if (test) AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* e) -> LONG { const DWORD c = e->ExceptionRecord->ExceptionCode; if (c == 0xC0000374 || c == 0xC0000409 || c == 0xC0000005 || c == 0xC00000FD) { LOG("VEH: code %08x at exe+%llx, thread %u", (unsigned)c, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0)), (unsigned)GetCurrentThreadId()); void* bt[24]; const int n = CaptureStackBackTrace(0, 24, bt, 0); for (int i = 0; i < n; i++) LOG("      exe+%llx", (unsigned long long)((char*)bt[i] - (char*)GetModuleHandleA(0))); } return EXCEPTION_CONTINUE_SEARCH; });
    static Renderer R; static Audio A; static City C; static Game G(C); static Scene S(G); static Models M; SetProcessDPIAware(); timeBeginPeriod(1); std::string what;
    if (test) { char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); WIN32_FILE_ATTRIBUTE_DATA fa = {}; GetFileAttributesExA(me, GetFileExInfoStandard, &fa); LOG("exe: %d KB", (int)(fa.nFileSizeLow / 1024)); SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); FILE* f = fopen((std::string(g_dir) + "obj\\autotest").c_str(), "r"); char b[256]; while (f && fgets(b, sizeof b, f)) what += b; if (f) fclose(f); g_short = what.find("inside") != std::string::npos; { const size_t q = what.find("city"); if (q != std::string::npos && q + 4 < what.size() && what[q + 4] > '0' && what[q + 4] < '5') g_city = what[q + 4] - '0'; } { int k = 0; const char* n = ""; const size_t q = what.find("as "); if (q != std::string::npos && sscanf(what.c_str() + q, "as %d", &k) == 1) C.rc = oddCity(k, n), LOG("%s", n); if (what.find("swaying") != std::string::npos) G.swayK = 5; } if (g_short || what.find("rules") != std::string::npos) rules(G, S); if (what.find("same") != std::string::npos) { TileMaker().all(); for (u32 s = 1; s < 4; s++) { const double a = now(); C.build(s); LOG("print of city %u: %08x, %d masses, %d boxes, %.0f ms", s, printOf(C), (int)C.mass.size(), (int)C.box.size(), (now() - a) * 1000); } } if (what.find("tale") != std::string::npos) { TileMaker().all(); for (u32 s = 1; s < 5; s++) if (!g_city || s == g_city) LOG("the story, city %u", s), C.build(s), G.seen.clear(), tale(G, S); } { const size_t q = what.find("custom"); int a = 0, b = 0; if (q != std::string::npos) { const int g = sscanf(what.c_str() + q, "custom %d %d", &a, &b); customs(G, S, g > 0 ? a : 0, g > 1 ? b : g > 0 ? a : 14); } } if (what.find("speed") != std::string::npos) speeds(G, S); if (what.find("wings") != std::string::npos) for (u32 s = 1; s < 4; s++) if (!g_city || s == g_city) wings(G, S, s); if (g_bad) LOG("%d CHECKS FAILED", g_bad); g_live = what.find("live") != std::string::npos; if (g_live) DeleteFileA(savePath().c_str()); if (what.find("shots") == std::string::npos && what.find("endless") == std::string::npos && !g_live) { fclose(g_log); return g_bad ? 1 : 0; } }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "megalobe"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(test ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "megalobe", "Megalobe", WS_OVERLAPPEDWINDOW, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, test ? SW_SHOWNOACTIVATE : SW_SHOW); if (test) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    double t0 = now(); R.init(g_wnd, hi); LOG("renderer: %.0f ms", (now() - t0) * 1000); M.build(); R.setModels(M);
    auto city = [&](u32 seed, const Recipe& rc_) { double a = now(); const double a0 = a; { std::atomic<bool> done(false); bool gone = false; SetWindowTextA(g_wnd, "Megalobe - building the city"); std::thread w([&] { try { C.build(seed, rc_); } catch (const std::bad_alloc&) { LOG("this PC has not enough memory for that city: the usual one instead"); C.build(seed, Recipe()); } done = true; }); while (!done) { if (!pump()) gone = true; Sleep(1); } w.join(); SetWindowTextA(g_wnd, "Megalobe"); if (gone) PostQuitMessage(0); } // a giant one takes a while: the window has to go on answering, or Windows calls it hung
        S.built(); LOG("city %u: %d buildings, %d masses, %d boxes, %d looks, %d places, %d lifts, %.0f ms", seed, (int)C.bld.size() - 1, (int)C.mass.size(), (int)C.box.size(), (int)C.looks.size(), (int)C.spot.size(), (int)C.lift.size(), (now() - a) * 1000); R.setCity(C); G.seen.clear(); G.begin(); for (int i : G.had) if (i > 0 && i < (int)G.seen.size()) G.seen[i] = 1; G.had.clear(); S.apply(); a = now(); S.newCity(); LOG("%d drones, %d lanes of air taxis, %d flocks: %.0f ms", (int)S.drones.size(), (int)G.sky.taxis.size(), (int)S.flock.size(), (now() - a) * 1000); LOG("everything together: %.0f ms", (now() - a0) * 1000); };
    static Endless E; E.S2.set = S.set;
    auto enter = [&] { // the city one is in is remembered, and built again afterwards
        G.home.seed = C.seed; G.home.rc = C.rc; G.home.seen.clear(); for (size_t i = 0; i < G.seen.size(); i++) if (G.seen[i]) G.home.seen.push_back((int)i); const u32 s = C.seed; const double a = now(); Traffic::WIN = 30; E.took = .5;
        bool gone = false; { std::atomic<bool> done(false); std::thread w([&] { C.buildEndless(s, -SPAN / 2, -SPAN / 2); done = true; }); while (!done) { if (!pump()) gone = true; Sleep(1); } w.join(); } if (gone) PostQuitMessage(0);
        S.built(); R.setCity(C); R.warm(C); G.seen.clear(); G.begin(); S.apply(); S.fade = 0; S.newCity(); LOG("endless downtown of city %u: %d buildings, %d boxes, everything %.0f ms", s, (int)C.bld.size() - 1, (int)C.box.size(), (now() - a) * 1000);
    };
    auto leave = [&] { if (!C.endless) return; E.stop(&R); Traffic::WIN = 52; G.had = G.home.seen; const Recipe r = G.home.rc; city(G.home.seed, r); };
    if (test && !g_live && what.find("endless") != std::string::npos) { TileMaker().all(); city(1, Recipe()); const u32 was = printOf(C); enter(); endlessTour(G, S, R, E, what); leave(); check(!C.endless && printOf(C) == was, "home again: the city is the one it was"); LOG(g_bad ? "%d CHECKS FAILED" : "endless done", g_bad); R.shutdown(); fclose(g_log); return g_bad ? 1 : 0; }
    if (test && !g_live) { Recipe r; const char* n = ""; int k = 0; const size_t q = what.find("odd"); if (q != std::string::npos && sscanf(what.c_str() + q, "odd %d", &k) == 1) r = oddCity(k, n); city(1, r); pictures(G, S, R, what); LOG("pictures done"); R.shutdown(); fclose(g_log); return g_bad ? 1 : 0; }
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; if (!test) RegisterRawInputDevices(&rd, 1, sizeof rd); const u32 seed = load(G, S); { const Recipe r = S.draft; city(seed, r); } A.init(); LOG("sound: %s", A.ok ? "on" : "off"); if (g_live) liveSounds(A);
    int frame = 0, was_ = -1;

    t0 = now(); const double T0 = t0; static FrameDesc fd; POINT lastM = { -1, -1 }; double saved = t0; bool quit = false;
    while (!quit && pump()) {
        const double t1 = now(); const float dt = g_live ? 1 / 60.f : clampf((float)(t1 - t0), 0, .05f), t = (float)(t1 - T0); t0 = t1; if (edge(VK_F11)) setFullscreen(!g_full); R.setScale(S.set.scale * .1f); A.volume = g_live ? 0 : S.set.vol * .1f;
        POINT m; GetCursorPos(&m); ScreenToClient(g_wnd, &m); if (g_live) { m.x = m.y = -1; if (!liveKeys(frame++, G, S)) quit = true; } const float k = 1080.0f / tmax(R.H, 1), mx = m.x * k, my = m.y * k; const bool moved = m.x != lastM.x || m.y != lastM.y; lastM = m;
        if (S.page == PG_PLAY) { if (edge(VK_ESCAPE) || !g_focus) { S.go(PG_PAUSE); S.back = PG_PAUSE; } else if (edge('M')) S.go(PG_MAP); else if (edge('J') && !C.endless) S.go(PG_SHOP), S.back = PG_PAUSE; }
        else if (S.page == PG_MAP) { if (edge('M') || edge(VK_ESCAPE)) S.go(PG_PLAY); }
        else {
            const std::vector<Scene::Item> it = S.items(); const int n = (int)it.size(), over = S.rowAt(mx, my, n); if (moved && over >= 0 && over != S.sel) S.sel = over, S.sure = false, A.play(E_UI, .3f);
            const int d = (edge(VK_DOWN) || edge('S')) - (edge(VK_UP) || edge('W')); int h = (edge(VK_RIGHT) || edge('D')) - (edge(VK_LEFT) || edge('A')); bool eaten = false;
            if (S.page == PG_MAKE) { // held keys go on by themselves; sliders; the wheel; typing the number of the city
                static float held = 0, since = 0; const int side = (g_keys[VK_RIGHT] || g_keys['D']) - (g_keys[VK_LEFT] || g_keys['A']), at = it[S.sel].id; if (!side) held = since = 0; else if (since += dt, (held += dt) > .4f && !h) h = side * (at < Scene::I_DIAL || !Scene::wide_(at - Scene::I_DIAL) || since < 1.6f ? 1 : since < 3 ? 4 : 15), held -= .045f;
                if (d || side || g_keys[VK_LBUTTON]) S.typedAt = -1; if (at >= Scene::I_DIAL) { for (int k = 0; k < 10; k++) if (edge('0' + k) || edge(VK_NUMPAD0 + k)) S.type(at - Scene::I_DIAL, k); if (edge(VK_BACK)) S.type(at - Scene::I_DIAL, -1); }
                if (edge(VK_LBUTTON) && over >= 0 && it[over].id >= Scene::I_DIAL) { eaten = true; if (mx > Scene::SLIDE_X - 20) S.drag = it[over].id - Scene::I_DIAL; } if (!g_keys[VK_LBUTTON]) S.drag = -1; if (S.drag >= 0) S.slide(S.drag, mx);
                if (g_wheel >= 1 || g_wheel <= -1) { if (at >= Scene::I_DIAL || at == Scene::I_SEED) S.turn(at, (int)g_wheel); g_wheel = 0; }
                if (at == Scene::I_SEED) { for (int k = 0; k < 10; k++) if ((edge('0' + k) || edge(VK_NUMPAD0 + k)) && S.draftSeed < 100000) S.draftSeed = S.draftSeed * 10 + k; if (edge(VK_BACK)) S.draftSeed /= 10; }
            }
            if (d) S.sel = (S.sel + d + n) % n, S.sure = false, A.play(E_UI, .3f);
            const int id = it[S.sel].id; const bool click = edge(VK_LBUTTON) && over >= 0 && !eaten, yes = click || edge(VK_RETURN) || edge(VK_SPACE);
            if (h && (S.page == PG_SET || (S.page == PG_DEV && id != Scene::I_BACK) || (S.page == PG_MAKE && (id >= Scene::I_DIAL || id == Scene::I_SEED)))) S.turn(id, h), A.play(E_UI, .3f);
            else if (edge(VK_ESCAPE)) { if (S.page == PG_MAKE) S.creatorBack(); else if (S.page == PG_PAUSE) S.go(PG_PLAY); else if (S.page != PG_TITLE) S.go(S.back); else quit = true; }
            else if (yes) {
                A.play(E_UI, .5f);
                if (id == Scene::I_START) { S.back = PG_PAUSE; S.go(PG_PLAY); S.cut = true; if (!G.cleared && G.on < 0 && G.radio.empty() && G.t < 9) G.tell({ { Game::W_INES, "OVER HERE! YOU ARE THE NEW COURIER, YES?" }, { Game::W_INES, "FOLLOW THE AMBER DIAMOND. I AM THE ONE WAVING." } }); } else if (id == Scene::I_QUIT) quit = true; else if (id == Scene::I_SET) S.go(PG_SET); else if (id == Scene::I_KEYS) S.go(PG_KEYS); else if (id == Scene::I_SHOP) S.go(PG_SHOP); else if (id == Scene::I_DEV) S.go(PG_DEV); else if (id == Scene::I_BACK) { if (S.page == PG_MAKE) S.creatorBack(); else S.go(S.back); } else if (id == Scene::I_TITLE) { if (C.endless) { S.wait(fd, R.W, R.H, G.home.rc); R.draw(fd); leave(); S.cut = true; } S.back = PG_TITLE; S.go(PG_TITLE); save(G, S); } else if (id == Scene::I_FULL) setFullscreen(!g_full);
                else if (id == Scene::I_ENDLESS) { S.wait(fd, R.W, R.H, C.rc); R.draw(fd); enter(); S.back = PG_PAUSE; S.go(PG_PLAY); S.cut = true; }
                else if (id == Scene::I_NEW) { S.wait(fd, R.W, R.H, C.rc); R.draw(fd); const Recipe r = C.rc; city(C.seed + 1 + (u32)(t * 1000) % 9000, r); }
                else if (id == Scene::I_MAKE) S.openCreator(); else if (id == Scene::I_ANY) S.draftSeed = 1 + (S.draftSeed * 7919u + (u32)(t * 1000)) % 9000, S.draft = anything(S.draftSeed); else if (id == Scene::I_PLAIN) S.draft = Recipe(); else if (id == Scene::I_BUILD) { S.wait(fd, R.W, R.H, S.draft); R.draw(fd); const Recipe r = S.draft; city(tmax(1u, S.draftSeed), r); S.back = PG_TITLE; S.go(PG_TITLE); S.cut = true; save(G, S); }
                else if (id >= Scene::I_DIAL) S.turn(id, 1); else if (id >= Scene::I_TAB) S.tab = id - Scene::I_TAB, S.sel = 0; else if (id >= Scene::I_JOB) { if (G.on == id - Scene::I_JOB) S.go(PG_PLAY); else if (G.unlocked(id - Scene::I_JOB)) { G.visit(id - Scene::I_JOB); S.go(PG_PLAY); S.cut = true; } else A.play(E_NOPE, .4f); } else if (id == Scene::I_OVER) { if (S.sure) { G.startOver(); S.sure = false; save(G, S); } else S.sure = true; } else S.turn(id, 1);
            }
        }
        const bool play = S.page == PG_PLAY; keepPointer(g_focus && play); Input in;
        if (play) { const float s = .00045f * S.set.sens; in.x = (float)g_keys['D'] - (float)g_keys['A']; in.z = (float)g_keys['W'] - (float)g_keys['S']; in.dyaw = g_mx * s; in.dpitch = -g_my * s; in.up = g_keys[VK_SPACE]; in.down = g_keys[VK_CONTROL]; in.run = g_keys[VK_SHIFT]; in.jump = edge(VK_SPACE); in.use = edge('E'); in.back = edge('Q'); in.drop = edge('G'); in.callCar = edge('C'); in.callHeli = edge('H'); in.view = edge('V');
            static bool held = true; if (!g_keys[VK_LBUTTON]) held = false; if (was_ != PG_PLAY) held = g_keys[VK_LBUTTON]; // the click that closed a menu is not a thread
            in.web = g_keys[VK_LBUTTON] && !held; in.webEdge = edge(VK_LBUTTON) && !held; in.zip = edge(VK_RBUTTON); in.enter = edge(VK_RETURN); for (int k = 0; k < 10; k++) if (edge('0' + k) || edge(VK_NUMPAD0 + k)) in.digit = k; in.wheel = truncf(g_wheel); g_wheel -= in.wheel; } else g_wheel = 0;
        was_ = S.page; g_mx = g_my = 0; memcpy(g_prev, g_keys, sizeof g_keys);
        if (S.page == PG_PLAY) { const int n = tmax(1, (int)ceilf(dt / .0175f)); for (int i = 0; i < n; i++) { G.tick(dt / n, in); in.dyaw = in.dpitch = 0; in.jump = in.use = in.back = in.drop = in.callCar = in.callHeli = in.view = in.webEdge = in.zip = in.enter = false; in.digit = -1; in.wheel = 0; } E.tick(G, S, &R); }
        else if (S.back == PG_TITLE) { G.t += dt; G.T.tick(dt, V(0, 0, 0), 0, false); C.tick(G.t, G.blow()); }
        S.frame(fd, R.W, R.H, dt, t); A.listen(G, play, S.eye, S.jetNear); if (play) for (const Scene::Cue& c : S.cue) A.play(c.e, c.g * (G.room ? .2f : 1.f), c.rate); S.cue.clear(); R.draw(fd); if (t1 - saved > 30) saved = t1, save(G, S); if (now() - t1 < 1.0 / 400) Sleep(1);
    }
    save(G, S); keepPointer(false); E.stop(&R); if (g_live) { const u32 s = C.seed; G.cleared = 5; G.best[2] = 61.5f; save(G, S); G.cleared = 0; G.best[2] = 0; G.dev[1] = false; S.draft = Recipe(); const u32 l = load(G, S); check(l == s && alike(S.draft, C.rc) && !alike(C.rc, Recipe()) && G.cleared == 5 && fabsf(G.best[2] - 61.5f) < .1f && G.dev[1] && !G.dev[0], "live: save file read back, city %u, %d jobs", l, G.doneJobs()); } A.shutdown(); R.shutdown(); if (g_live) LOG(g_bad ? "%d CHECKS FAILED" : "live run done, closed cleanly", g_bad); if (g_log) fclose(g_log); return g_bad ? 1 : 0;
}
