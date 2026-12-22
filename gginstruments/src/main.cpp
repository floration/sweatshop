// gginstruments - instruments simulated from their materials, in a room, heard through microphones. Raw C++17, Win32 and Vulkan; no libraries.
#include "app.h"
#include "tour.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false, g_full = false; static App* A = 0; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "gginstruments", MB_ICONERROR | MB_OK); ExitProcess(1); }

static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE); g_full = on;
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    A->R.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!A) return DefWindowProcA(h, m, wp, lp); Ui& u = A->ui;
    auto at = [&] { float x = (float)(short)LOWORD(lp) / u.S, y = (float)(short)HIWORD(lp) / u.S; u.dx += x - u.mx; u.dy += y - u.my; u.mx = x; u.my = y; };
    switch (m) {
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_SIZE: A->R.dirty = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize.x = 960; ((MINMAXINFO*)lp)->ptMinTrackSize.y = 600; return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) { A->letGo(); u.dn = u.shift = A->ctrl = false; A->rdown = A->mdown = false; } return 0;
    case WM_MOUSEMOVE: at(); return 0;
    case WM_LBUTTONDOWN: at(); u.dn = u.pr = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: at(); u.dn = false; u.rl = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: at(); u.rpr = true; if (A->inView() && !u.top) { A->rdown = true; SetCapture(h); } return 0;
    case WM_RBUTTONUP: at(); A->rdown = false; ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: at(); if (A->inView() && !u.top) { A->mdown = true; SetCapture(h); } return 0;
    case WM_MBUTTONUP: at(); A->mdown = false; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: u.wheel += GET_WHEEL_DELTA_WPARAM(wp) / (float)WHEEL_DELTA; return 0;
    case WM_DROPFILES: { char p[MAX_PATH]; if (DragQueryFileA((HDROP)wp, 0, p, MAX_PATH)) A->dropped(p); DragFinish((HDROP)wp); return 0; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0; if (k == VK_SHIFT) u.shift = true; if (k == VK_CONTROL) A->ctrl = true;
        if (!rep && (k == VK_F11 || (k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)))) { setFull(!g_full); return 0; }
        if (!rep && k == VK_F12) { CreateDirectoryA("shots", 0); snprintf(A->R.shotPath, sizeof A->R.shotPath, "shots\\shot_%u.png", (unsigned)GetTickCount()); return 0; }
        if (m == WM_SYSKEYDOWN) { if (k == VK_F4) break; return 0; } A->key(k, true, rep); return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: if (((int)wp & 255) == VK_SHIFT) u.shift = false; if (((int)wp & 255) == VK_CONTROL) A->ctrl = false; A->key((int)wp & 255, false, false); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    _mm_setcsr(_mm_getcsr() | 0x8040); char d[MAX_PATH]; GetModuleFileNameA(0, d, MAX_PATH); char* s = strrchr(d, '\\'); if (s) *s = 0; SetCurrentDirectoryA(d);
    g_quiet = strstr(cmd, "--") != 0;
    // checks and searches stay out of the way of whoever is using the PC: half of its threads at most, and only when nothing else wants them
    if (g_quiet) { DWORD_PTR pm = 0, sm = 0; if (GetProcessAffinityMask(GetCurrentProcess(), &pm, &sm)) { int n = 0; for (DWORD_PTR b = pm; b; b &= b - 1) n++; DWORD_PTR half = 0; for (int i = 0, k = 0; i < 64 && k < tmin(10, tmax(1, n / 2)); i++) if (pm >> i & 1) { half |= (DWORD_PTR)1 << i; k++; } SetProcessAffinityMask(GetCurrentProcess(), half); } SetPriorityClass(GetCurrentProcess(), strstr(cmd, "--shots") ? BELOW_NORMAL_PRIORITY_CLASS : IDLE_PRIORITY_CLASS); }
    const char* f = strstr(cmd, "--fit"); if (f) { char g[32] = ""; int n = 45; sscanf(f + 5, "%31s %d", g, &n); runFit(g, n); return 0; }   // the values go into the next build; its compare.req shows what they did
    if (strstr(cmd, "--compare")) return runCompare("obj\\compare.txt", fittedMat());
    if (strstr(cmd, "--study")) { FILE* o = fopen("obj\\study.txt", "w"); if (!o) return 2; if (strstr(cmd, "wires")) { runWires(o); fprintf(o, "\n"); runBlows(o); } else runStudy(o); fclose(o); return 0; }
    if (strstr(cmd, "--dynamics")) { FILE* o = fopen("obj\\dynamics.txt", "w"); if (!o) return 2; runDynamics(o); fclose(o); return 0; }
    if (strstr(cmd, "--mixes")) { FILE* o = fopen("obj\\mixes.txt", "w"); if (!o) return 2; runMixes(o); fclose(o); return 0; }
    if (strstr(cmd, "--selftest")) { FILE* o = fopen("obj\\selftest.txt", "w"); if (!o) return 2; bool ok = runSelftest(o); fclose(o); return ok ? 0 : 3; }
    const bool shots = strstr(cmd, "--shots") != 0; g_log = fopen(shots ? "obj\\shots.txt" : "gginstruments.log", "w"); if (shots) CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(150000); LOG("FAIL watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0);
    SetProcessDPIAware(); timeBeginPeriod(1); CoInitializeEx(0, COINIT_APARTMENTTHREADED); memTab(); App* a = new App(); a->shots = shots; a->e.mat = fittedMat(); a->R.headless = shots; a->models.build(); a->vel = (u32)GetTickCount() | 1;
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "gginstruments"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 4 / 5, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "gginstruments", "gginstruments", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    a->hwnd = g_wnd; a->R.init(g_wnd, hi, a->models.v); if (shots) { bool ok = runTour(*a); vkDeviceWaitIdle(a->R.dev); LOG(ok ? "tour: everything passed" : "tour: SOMETHING FAILED"); ExitProcess(ok ? 0 : 5); }
    if (!a->load()) a->loadStage(0); a->e.startIR(); a->audio.start(&a->e); a->openMidi(); A = a; DragAcceptFiles(g_wnd, TRUE); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd);
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); bool quit = false;
    while (!quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) quit = true; TranslateMessage(&msg); DispatchMessageA(&msg); } if (quit) break; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        if (a->ui.dn && GetKeyState(VK_LBUTTON) >= 0) a->ui.dn = false;   // a file dialog can swallow the release
        RECT c; GetClientRect(g_wnd, &c); QueryPerformanceCounter(&t1); a->frame((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart, tmax(1L, c.right), tmax(1L, c.bottom));
    }
    a->close(); vkDeviceWaitIdle(a->R.dev); timeEndPeriod(1); ExitProcess(0);
}
