// main.cpp - MUSKISM: window, input, timing. Everything else lives in the headers.
#include "base.h"
#include "font.h"
#include "draw.h"
#include "render.h"
#include "audio.h"
#include "ui.h"

static Input g_in; static bool g_quit = false, g_fs = false; static HWND g_hwnd = 0; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) };
static Renderer* g_r = 0; static int g_rawX = 0, g_rawY = 0;

static void toggleFullscreen() {
    DWORD style = GetWindowLongA(g_hwnd, GWL_STYLE);
    if (!g_fs) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(g_hwnd, GWL_STYLE, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
            SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            g_fs = true;
        }
    } else {
        SetWindowLongA(g_hwnd, GWL_STYLE, (style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp);
        SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); g_fs = false;
    }
    if (g_r) g_r->dirty = true;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: if (g_r) g_r->dirty = true; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        int k = (int)(w & 255);
        if (m == WM_SYSKEYDOWN && k == VK_RETURN) { if (!(l & (1 << 30))) toggleFullscreen(); return 0; }
        if (k == VK_F11) { if (!(l & (1 << 30))) toggleFullscreen(); return 0; }
        if (!(l & (1 << 30))) g_in.pressed[k] = true; g_in.down[k] = true;
        if (m == WM_SYSKEYDOWN) break; return 0;
    }
    case WM_KEYUP: case WM_SYSKEYUP: g_in.down[w & 255] = false; if (m == WM_SYSKEYUP) break; return 0;
    case WM_MOUSEMOVE: g_rawX = (short)LOWORD(l); g_rawY = (short)HIWORD(l); return 0;
    case WM_LBUTTONDOWN: g_rawX = (short)LOWORD(l); g_rawY = (short)HIWORD(l); g_in.click = true; g_in.mdown = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_in.mdown = false; ReleaseCapture(); return 0;
    case WM_KILLFOCUS: memset(g_in.down, 0, sizeof g_in.down); g_in.mdown = false; break;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, IDC_ARROW)); return TRUE; } break;
    }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    char dir[MAX_PATH]; GetModuleFileNameA(0, dir, MAX_PATH); char* sl = strrchr(dir, '\\'); if (sl) sl[1] = 0; else dir[0] = 0;
    std::string d = dir; g_log = fopen((d + "muskism.log").c_str(), "w"); LOG("MUSKISM starting");
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "muskism"; RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowExA(0, "muskism", "MUSKISM", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!g_hwnd) fatal("Could not create a window");
    ShowWindow(g_hwnd, SW_SHOW);
    static Font font; font.build();
    static Renderer ren; g_r = &ren; ren.init(g_hwnd, hi, font);
    static Audio au; au.init();
    static Game game; game.init(&au, (d + "muskism.sav").c_str());
    static Batch b; b.font = &font; b.L[0].reserve(1 << 19); b.L[1].reserve(1 << 17);
    timeBeginPeriod(1);
    LARGE_INTEGER freq, last, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    while (!g_quit && !game.quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)freq.QuadPart); last = now; dt = clampf(dt, 0.0f, .05f);
        RECT cr; GetClientRect(g_hwnd, &cr); int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
        if (cw <= 0 || ch <= 0 || IsIconic(g_hwnd)) { Sleep(30); memset(g_in.pressed, 0, sizeof g_in.pressed); g_in.click = false; continue; }
        b.VH = 720; b.VW = 720.0f * cw / ch; g_in.mx = g_rawX * b.VW / cw; g_in.my = g_rawY * b.VH / ch;
        b.clear(); PC16 sky, post; game.frame(dt, g_in, b, sky, post);
        ren.draw(b.L[0], b.L[1], sky, post);
        memset(g_in.pressed, 0, sizeof g_in.pressed); g_in.click = false;
    }
    if (game.st == ST_FLY) game.endRun("QUIT");
    game.save(); au.shutdown(); ren.idle(); timeEndPeriod(1); LOG("bye");
    return 0;
}
