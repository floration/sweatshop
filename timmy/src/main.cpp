// TIMMY: a tower defense about a birthday cake. Raw C++17, Win32, waveOut, and Vulkan loaded at runtime. No libraries.
// base.h helpers, font.h the hand-drawn font, render.h Vulkan and shapes, data.h all numbers, game.h the simulation,
// art.h pictures, audio.h synth and tunes, ui.h screens, test.h the self-test.
#include "test.h"

static HWND g_hwnd; static bool g_full = false, g_closing = false; static WINDOWPLACEMENT g_wp = {sizeof g_wp};
static void toggleFull() {
    DWORD st = GetWindowLongW(g_hwnd, GWL_STYLE);
    if (!g_full) {
        MONITORINFO mi = {sizeof mi}; GetWindowPlacement(g_hwnd, &g_wp); GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongW(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else { SetWindowLongW(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp); SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_full = !g_full;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_closing = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = {660, 410}; return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && g_scr == SC_PLAY && G.active) g_pause = true; return 0;
    case WM_LBUTTONDOWN: SetCapture(h); IN.click = true; return 0;
    case WM_LBUTTONUP: ReleaseCapture(); IN.up = true; return 0;
    case WM_RBUTTONDOWN: IN.rclick = true; return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { toggleFull(); return 0; } break;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;
    case WM_KEYDOWN: if (l & (1 << 30)) return 0; if (w == VK_F11) toggleFull(); else if (w < 256) IN.key[w] = true; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    if (const char* t = strstr(cmd, "--job ")) { runJob(atoi(t + 6)); return 0; }
    if (const char* t = strstr(cmd, "--test ")) { runTests(t + 7); return 0; }
    fontInit();
    char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); g_dir = me; g_dir.resize(g_dir.find_last_of("\\/") + 1);
    SetProcessDPIAware(); loadSettings(); if (FILE* f = fopen((g_dir + "timmy.sav").c_str(), "r")) { g_hasSave = true; fclose(f); }
    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = L"timmy"; wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); wc.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); RegisterClassW(&wc);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); float k = tmin(1.5f, tmin((wa.right - wa.left - 40) / VW, (wa.bottom - wa.top - 60) / VH)); RECT r = {0, 0, (int)(VW * k), (int)(VH * k)}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
    g_hwnd = CreateWindowW(L"timmy", L"Timmy", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, hi, 0);
    gpuInit(hi, g_hwnd); audioInit(); ShowWindow(g_hwnd, SW_SHOW); timeBeginPeriod(1); double last = nowSec();
    while (!g_closing && !g_quitReq) {
        MSG msg; while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        double n = nowSec(); float dt = (float)tclamp(n - last, 0.0001, 0.05); last = n;
        POINT p; GetCursorPos(&p); ScreenToClient(g_hwnd, &p); IN.mx = (p.x - R.ox) / R.scale; IN.my = (p.y - R.oy) / R.scale; IN.shift = GetKeyState(VK_SHIFT) < 0;
        appFrame(dt); if (g_fsReq) { g_fsReq = false; toggleFull(); }
        if (IsIconic(g_hwnd)) { Sleep(16); continue; } gpuFrame(g_t);
    }
    if ((g_scr == SC_PLAY || (g_scr == SC_BOOK && g_back == SC_PLAY)) && !G.active && !G.over) saveGame();
    audioStop(); saveSettings(); vkDeviceWaitIdle(R.dev); return 0;
}
