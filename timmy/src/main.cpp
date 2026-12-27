// BALLOON SURPLUS: a balloon-popping tower defense around a discount balloon factory. Raw C++17, Win32, waveOut, and Vulkan loaded at runtime. No libraries.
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
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) focusLost(); return 0;
    case WM_LBUTTONDOWN: SetCapture(h); IN.click = true; return 0;
    case WM_LBUTTONUP: ReleaseCapture(); IN.up = true; return 0;
    case WM_RBUTTONDOWN: IN.rclick = true; return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { toggleFull(); return 0; } break;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;
    case WM_KEYDOWN: if (l & (1 << 30)) return 0; if (w == VK_F11) toggleFull(); else if (w < 256) IN.key[w] = true; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static HICON balloonIcon(int n) {  // a red balloon, painted pixel by pixel, so the window doesn't wear the default icon
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = n; bi.bmiHeader.biHeight = -n; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* px = 0;
    ICONINFO ii = {}; ii.fIcon = TRUE; ii.hbmColor = CreateDIBSection(0, &bi, DIB_RGB_COLORS, &px, 0, 0); std::vector<uint8_t> none(n * n / 8 + n * 4, 0); ii.hbmMask = CreateBitmap(n, n, 1, 1, none.data()); if (!px) return 0;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        float u = (x + 0.5f) / n * 2 - 1, v = (y + 0.5f) / n * 2 - 0.88f, w = u * (1 + 0.22f * v), d = sqrtf(w * w / 0.62f + v * v / 0.74f), k = fabsf(u) - (v - 0.78f) * 0.9f; bool knot = v > 0.8f && k < 0; uint32_t c = 0;
        if (d < 1 || knot) { float s = tclamp(1.05f - 0.35f * (u + v), 0.55f, 1.2f); int r = (int)tmin(255.f, 224 * s), g = (int)(44 * s), b = (int)(40 * s); if (d > 0.88f || knot) { r = 90; g = 16; b = 18; } if (len2((u + 0.34f) / 0.16f, (v + 0.38f) / 0.24f) < 1) r = g = b = 255; c = 0xFF000000u | r << 16 | g << 8 | b; }
        ((uint32_t*)px)[y * n + x] = c;
    }
    HICON h = CreateIconIndirect(&ii); DeleteObject(ii.hbmColor); DeleteObject(ii.hbmMask); return h;
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    if (const char* t = strstr(cmd, "--job ")) { runJob(atoi(t + 6)); return 0; }
    if (const char* t = strstr(cmd, "--test ")) { runTests(t + 7); return 0; }
    fontInit();
    char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); g_dir = me; g_dir.resize(g_dir.find_last_of("\\/") + 1);
    // the game used to be called Grim Troop, Pop Troop before that, and Timmy first: medals and saves carry over, newest name first (a file that already exists is left alone)
    for (const char* old : {"grimtroop", "poptroop", "timmy"}) for (const char* ext : {".cfg", ".sav"}) MoveFileA((g_dir + old + ext).c_str(), (g_dir + "balloonsurplus" + ext).c_str());
    SetProcessDPIAware(); loadSettings(); if (FILE* f = fopen((g_dir + "balloonsurplus.sav").c_str(), "r")) { g_hasSave = true; fclose(f); }
    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = L"balloonsurplus"; wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); wc.hIcon = balloonIcon(32); RegisterClassW(&wc);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); float k = tmin(1.5f, tmin((wa.right - wa.left - 40) / VW, (wa.bottom - wa.top - 60) / VH)); RECT r = {0, 0, (int)(VW * k), (int)(VH * k)}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
    g_hwnd = CreateWindowW(L"balloonsurplus", L"Balloon Surplus", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, hi, 0);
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
