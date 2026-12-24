// BIGBOX - a box of stuff to play with. Raw C++17, Win32 and Vulkan; no libraries.
#include "app.h"
static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false; static Gpu g_g; static Audio g_a; static App* A = 0; static char g_dir[MAX_PATH]; static bool g_full = false, g_quit = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "BIGBOX", MB_ICONERROR | MB_OK); ExitProcess(1); }
static double now() { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return (double)t.QuadPart / f.QuadPart; }

static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_full = on; g_g.dirty = true;
}
// One frame. Also runs from a timer while the window is being dragged, so the stuff sloshes when you shake the window.
static void tick() {
    static double last = now(); static POINT at = {}; static bool have = false; static vec2 wv = { 0, 0 }; if (IsIconic(g_wnd)) { last = now(); have = false; Sleep(20); return; }
    double n = now(); float dt = clampf((float)(n - last), 0.0005f, 0.05f); last = n; RECT c; GetClientRect(g_wnd, &c); if (c.right < 8 || c.bottom < 8) return;
    POINT o = { 0, 0 }; ClientToScreen(g_wnd, &o); vec2 v = have ? V2((o.x - at.x) / dt, -(o.y - at.y) / dt) * (GW / tmax(1.0f, A->U.view.z)) : V2(0, 0); at = o; have = true; vec2 a = (v - wv) * (-0.55f / dt); wv = v; float al = len(a); if (al > 3500) a = a * (3500 / al); if (!g_full) A->in.shove = a;
    if (A->in.hit[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_g.shot, sizeof g_g.shot, "%sshots\\bigbox_%u.png", g_dir, (unsigned)GetTickCount()); }
    A->update(dt, (float)c.right, (float)c.bottom); A->render();
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!A) return DefWindowProcA(h, m, wp, lp); Input& in = A->in; auto cap = [&]() { if (in.l || in.r || in.m) SetCapture(h); else if (GetCapture() == h) ReleaseCapture(); };
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0; case WM_SIZE: g_g.dirty = true; return 0; case WM_ENTERSIZEMOVE: SetTimer(h, 1, 10, 0); return 0; case WM_EXITSIZEMOVE: KillTimer(h, 1); return 0; case WM_TIMER: tick(); return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) { memset(in.key, 0, sizeof in.key); in.l = in.r = in.m = false; } return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize = { 900, 540 }; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0; if (!rep && (k == VK_F11 || (k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)))) { setFull(!g_full); return 0; } if (!rep && k == VK_ESCAPE && g_full) setFull(false); if (!rep) in.hit[k] = true; in.key[k] = true; if (m == WM_SYSKEYDOWN) break; return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; break;
    case WM_LBUTTONDOWN: in.l = in.lhit = true; cap(); return 0; case WM_LBUTTONUP: in.l = false; cap(); return 0; case WM_RBUTTONDOWN: in.r = in.rhit = true; cap(); return 0; case WM_RBUTTONUP: in.r = false; cap(); return 0; case WM_MBUTTONDOWN: in.m = in.mhit = true; cap(); return 0; case WM_MBUTTONUP: in.m = false; cap(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / (float)WHEEL_DELTA; return 0; case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(lp); in.my = (float)(short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}
// --test: every ready-made box plays by itself in a hidden window, with a scripted hand; pictures and numbers go to test_results\.
#include "test.h"
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; bool test = cmd && strstr(cmd, "--test"); char p[600]; if (test) { g_quiet = true; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(400000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    snprintf(p, sizeof p, test ? "%stest_results\\bigbox.log" : "%sbigbox.log", g_dir); g_log = fopen(p, "w"); SetProcessDPIAware(); timeBeginPeriod(1); WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "bigbox"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = test ? 900 : sh * 4 / 5, ww = test ? 1600 : tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "bigbox", "BIGBOX", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    g_g.check = test; g_g.vsync = !test; g_g.init(g_wnd, hi); g_rng = test ? 77u : (u32)GetTickCount() | 1; A = new App(); if (!test) g_a.init(); A->init(&g_g, test ? 0 : &g_a); if (test) { int c = runTest(*A); vkDeviceWaitIdle(g_g.dev); LOG("done"); ExitProcess(c); }
    ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); while (!g_quit) { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (!g_quit) tick(); }
    vkDeviceWaitIdle(g_g.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
