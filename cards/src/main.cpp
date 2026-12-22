// cards: ten solitaire games in four tiers. See README.txt.
#include "base.h"
#include "rules.h"
#include "gfx.h"
#include "symbols.h"
#include "audio.h"
#include "vk.h"
#include "game.h"
#include "tests.h"

static HWND g_hwnd; static bool g_full = false, g_run = true; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static void fullscreen() {
    DWORD st = (DWORD)GetWindowLongPtrA(g_hwnd, GWL_STYLE); g_full = !g_full;
    if (g_full) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_hwnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongPtrA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp); SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
static void mouse(LPARAM l) { I.mx = (int)floorf(((short)LOWORD(l) - V.vpx) / tmax(.01f, V.vps)); I.my = (int)floorf(((short)HIWORD(l) - V.vpy) / tmax(.01f, V.vps)); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: case WM_DESTROY: g_run = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (V.ok && w != SIZE_MINIMIZED) vkRecreate(); return 0;
    case WM_KILLFOCUS: I.l = false; I.ctrl = false; return 0;
    case WM_MOUSEMOVE: mouse(l); return 0;
    case WM_LBUTTONDOWN: mouse(l); I.l = I.lp = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: mouse(l); I.l = false; I.lr = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: mouse(l); I.rp = true; return 0;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { if (!(l >> 30 & 1)) fullscreen(); return 0; } if (w == VK_F10) return 0; break;
    case WM_KEYDOWN: if (w == VK_CONTROL) I.ctrl = true; if ((l >> 30 & 1) && w != 'U' && w != 'Z' && w != VK_BACK) return 0;
        if (w == VK_F11) fullscreen(); else if (w == VK_ESCAPE && g_full && !G.play) fullscreen(); else I.keys.push_back((int)w); return 0;
    case WM_KEYUP: if (w == VK_CONTROL) I.ctrl = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
// the real presenter on a window that is never shown
static void testWindow(HINSTANCE hi) {
    HWND h = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 1280, 720, 0, 0, hi, 0); bool ok = h && vkInit(hi, h); LOG("%s vulkan starts %s", ok ? "ok  " : "FAIL", g_vkErr); if (!ok) return;
    frame(.016); for (int i = 0; i < 10; i++) vkPresentFrame(); LOG("%s 1280x720 shows the picture at %gx", V.vps == 2 ? "ok  " : "FAIL", V.vps);
    for (int k = 0; k < 5; k++) { SetWindowPos(h, 0, 0, 0, 300 + k * 330, 200 + k * 170, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); vkRecreate(); vkPresentFrame(); vkPresentFrame(); } LOG("%s resizing, now %ux%u at %gx", V.ext.width ? "ok  " : "FAIL", V.ext.width, V.ext.height, V.vps); vkDeviceWaitIdle(V.dev);
}
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) { LOG("FAIL CRASH %08lX at +%llX", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0))); return EXCEPTION_EXECUTE_HANDLER; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char ex[MAX_PATH]; GetModuleFileNameA(0, ex, MAX_PATH); std::string dir = ex; dir = dir.substr(0, dir.find_last_of("\\/") + 1);
    initArt(); initFont(); initSymbols();
    if (const char* t = strstr(cmd, "--test ")) {   // developer self test: no window, no sound, no save file
        std::string part = t + 7; while (!part.empty() && part.back() <= ' ') part.pop_back(); CreateDirectoryA((dir + "test_results").c_str(), 0); g_logf = fopen((dir + "test_results\\log_" + part + ".txt").c_str(), "w"); SetUnhandledExceptionFilter(crashed);
        g_seed = 12345; if (part == "window") testWindow(hi); else runTests(part, dir + "test_results\\"); LOG("done %s", part.c_str()); if (g_logf) fclose(g_logf); return 0;
    }
    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); g_seed = (u32)(t0.QuadPart ^ GetTickCount() * 2654435761u) | 1; for (int i = 0; i < 8; i++) rnd();
    g_savePath = dir + "cards.sav"; loadAll();
    if (HMODULE u = GetModuleHandleA("user32.dll")) if (auto f = (BOOL(WINAPI*)())(void*)GetProcAddress(u, "SetProcessDPIAware")) f();
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); int ww = wa.right - wa.left, wh = wa.bottom - wa.top, k = tclamp(tmin((ww - 20) / W, (wh - 50) / H), 1, 6);
    WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "cards_game"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassA(&wc);
    RECT r = { 0, 0, W * k, H * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int w = r.right - r.left, h = r.bottom - r.top;
    g_hwnd = CreateWindowA("cards_game", "Solitaire", WS_OVERLAPPEDWINDOW, wa.left + tmax(0, (ww - w) / 2), wa.top + tmax(0, (wh - h) / 2), w, h, 0, 0, hi, 0);
    if (!g_hwnd || !vkInit(hi, g_hwnd)) { MessageBoxA(0, g_vkErr[0] ? g_vkErr : "Could not open a window.", "Solitaire needs Vulkan", MB_OK | MB_ICONERROR); return 1; }
    ShowWindow(g_hwnd, SW_SHOW); timeBeginPeriod(1); initAudio();
    while (g_run && !g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); if (I.lp || I.lr) break; }   // one press per frame, so fast clicks all count
        if (!g_run) break;
        LARGE_INTEGER t1; QueryPerformanceCounter(&t1); double dt = (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart; t0 = t1;
        frame(tmin(dt, .05)); if (g_wantFull) { g_wantFull = false; fullscreen(); }
        if (IsIconic(g_hwnd)) Sleep(16); else vkPresentFrame();
        if (dt < .001) Sleep(1);
    }
    if (G.play && !G.win) { if (G.drag) G.drag = false; store(); } else saveAll();
    vkDeviceWaitIdle(V.dev); timeEndPeriod(1); return 0;
}
