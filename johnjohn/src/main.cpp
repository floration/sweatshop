// JOHNJOHN: MEATWORLD - a first-person open world made of meat. Chew it, craft it, grow creatures that work it for you.
// Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"

static FILE* g_log = 0; static HWND g_wnd = 0;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); MessageBoxA(g_wnd, b, "JOHNJOHN", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Input g_in; static Game* g_game = 0; static bool g_quit = false, g_focus = true, g_fullscreen = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp };

static void capture(bool on) {
    if (on == g_in.captured) return; g_in.captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
static void setFullscreen(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_fullscreen = on; g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); } return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false; } return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_in.captured) { g_in.mdx += (float)r.data.mouse.lLastX; g_in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        int k = (int)wp & 255; if (!(lp & (1 << 30))) g_in.pressed[k] = true; g_in.key[k] = true;
        if (k == VK_ESCAPE) { if (g_game && g_game->craftOpen) g_game->craftOpen = false; else capture(false); }
        if (k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) setFullscreen(!g_fullscreen);
        if (k == VK_F11) setFullscreen(!g_fullscreen);
        if (m == WM_SYSKEYDOWN && k != VK_F4) return 0;
        break; }
    case WM_KEYUP: case WM_SYSKEYUP: g_in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: if (!g_in.captured && !(g_game && g_game->craftOpen)) { capture(true); return 0; } g_in.lmb = true; g_in.lmbHit = true; return 0;
    case WM_LBUTTONUP: g_in.lmb = false; return 0;
    case WM_RBUTTONDOWN: g_in.rmb = true; g_in.rmbHit = true; return 0;
    case WM_RBUTTONUP: g_in.rmb = false; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_in.mx = (float)(short)LOWORD(lp); g_in.my = (float)(short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) s[1] = 0; char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%sjohnjohn.log", exe); g_log = fopen(lp, "w");
    SetProcessDPIAware(); timeBeginPeriod(1);
    bool fresh = cmd && strstr(cmd, "-new");
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "johnjohn"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN); int ww = sw * 3 / 4, wh = sh * 3 / 4; RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "johnjohn", "JOHNJOHN: MEATWORLD", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd);
    g_r.init(g_wnd, hi); g_a.init();
    { // a loading frame while the first chunks grow
        std::vector<UiV> ui; std::vector<VV> none; std::vector<Chunk*> nc; Cam c = {}; c.pos = V(0, 50, 0); c.r = V(1, 0, 0); c.u = V(0, 1, 0); c.f = V(0, 0, -1); c.tx = 1; c.ty = 0.6f; c.zn = 0.05f; c.zf = 400;
        g_r.frame(c, 0, 0, 0, nc, none, none, ui);
    }
    g_game = new Game(); g_game->init(&g_r, &g_a, &g_in, fresh);
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart); t0 = t1; dt = clampf(dt, 0.0001f, 0.05f);
        if (g_game->craftOpen && g_in.captured) capture(false);
        static bool wasOpen = false; if (wasOpen && !g_game->craftOpen && g_focus) capture(true);
        g_game->update(dt); wasOpen = g_game->craftOpen;
        RECT cr; GetClientRect(g_wnd, &cr); float W = (float)tmax(1L, cr.right), H = (float)tmax(1L, cr.bottom);
        Cam c; c.pos = g_game->eye(); c.pos.y += sinf(g_game->bob) * 0.04f; vec3 fw = dirFrom(g_game->yaw, g_game->pitch); c.f = fw; c.r = norm(V(cosf(g_game->yaw), 0, sinf(g_game->yaw))); c.u = cross(c.r, c.f);
        c.ty = tanf(72.0f * PI / 360.0f); c.tx = c.ty * W / H; c.zn = 0.05f; c.zf = 400;
        g_game->draw(c); g_game->hud(W, H);
        g_in.endFrame();
        if (IsIconic(g_wnd)) { Sleep(20); continue; }
        g_r.frame(c, g_game->time, g_game->pulse, g_game->won ? 1.0f : 0.0f, g_game->drawList, g_game->dyn, g_game->dynLiq, g_game->ui);
    }
    g_game->save(); capture(false); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1);
    return 0;
}
