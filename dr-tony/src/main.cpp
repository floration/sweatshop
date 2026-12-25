// Dr. Tony's House Calls: a bright 16-bit platformer in raw C++17 and Vulkan. See README.txt.
#include "base.h"
#include <functional>
#include "world.h"
#include "leveldata.h"
#include "levels.h"
#include "gfx.h"
#include "art.h"
#include "tiles.h"
#include "audio.h"
#include "map.h"
#include "vk.h"
#include "game.h"
#include "tests.h"

static HWND g_hwnd; static bool g_full = false, g_run = true, g_focus = true; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static bool g_key[256];
static void fullscreen() {
    DWORD st = (DWORD)GetWindowLongPtrA(g_hwnd, GWL_STYLE); g_full = !g_full;
    if (g_full) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_hwnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongPtrA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp); SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
// While the pointer is hidden (fullscreen) it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: case WM_DESTROY: g_run = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (V.ok && w != SIZE_MINIMIZED) vkRecreate(); return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; memset(g_key, 0, sizeof g_key); if (G.mode == M_LEVEL && !G.pause && !G.tr) I.start = true; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT && g_full) { SetCursor(0); return TRUE; } break;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { if (!(l >> 30 & 1)) fullscreen(); return 0; } if (w == VK_F10) return 0; break;
    case WM_KEYDOWN: if (w < 256) g_key[w] = true; if (l >> 30 & 1) return 0; if (w == VK_F11) fullscreen(); else if (w == VK_RETURN) I.start = true; else if (w == VK_ESCAPE) I.esc = true; return 0;
    case WM_KEYUP: if (w < 256) g_key[w] = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
struct XPad { DWORD packet; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; };
static u8 readPad() {
    typedef DWORD(WINAPI * XF)(DWORD, XPad*); static XF f = 0; static bool tried = false; static int wait = 0, id = -1; static WORD old = 0; if (!tried) { tried = true; for (const char* n : { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }) if (HMODULE m = LoadLibraryA(n)) { f = (XF)(void*)GetProcAddress(m, "XInputGetState"); if (f) break; } } if (!f || !g_focus) return 0;
    XPad p = {}; if (id < 0) { if (wait-- > 0) return 0; wait = 120; for (int i = 0; i < 4; i++) if (!f(i, &p)) { id = i; break; } if (id < 0) return 0; } if (f(id, &p)) { id = -1; old = 0; return 0; }
    u8 b = 0; if (p.b & 4 || p.lx < -12000) b |= B_L; if (p.b & 8 || p.lx > 12000) b |= B_R; if (p.b & 1 || p.ly > 16000) b |= B_U; if (p.b & 2 || p.ly < -16000) b |= B_D; if (p.b & 0x1000) b |= B_JUMP; if (p.b & 0xC000 || p.rt > 60) b |= B_RUN; if (p.b & 0x2100) b |= B_TWIRL; if (p.b & 0x10 && !(old & 0x10)) I.start = true; if (p.b & 0x20 && !(old & 0x20)) I.esc = true; old = p.b; return b;
}
static void readInput() { auto k = [](int c) { return g_key[c]; }; u8 b = readPad(); if (k(VK_LEFT) || k('A')) b |= B_L; if (k(VK_RIGHT) || k('D')) b |= B_R; if (k(VK_UP) || k('W')) b |= B_U; if (k(VK_DOWN) || k('S')) b |= B_D; if (k('Z') || k(VK_SPACE) || k('K')) b |= B_JUMP; if (k('X') || k(VK_SHIFT) || k('J')) b |= B_RUN; if (k('C') || k('L')) b |= B_TWIRL; if ((b & (B_L | B_R)) == (B_L | B_R)) b &= ~(B_L | B_R); I.btn = b; }
// the real presenter on a window that is never shown
static void testWindow(HINSTANCE hi) {
    HWND h = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 1280, 720, 0, 0, hi, 0); bool ok = h && vkInit(hi, h); check(ok, "vulkan starts %s", g_vkErr); if (!ok) return; bakeMap(); setBack(TH_SHORE); setTiles(TH_SHORE); draw(); for (int i = 0; i < 10; i++) vkPresentFrame(); check(V.vps == 3, "1280x720 shows the picture at %gx", V.vps);
    for (int k = 0; k < 5; k++) { SetWindowPos(h, 0, 0, 0, 300 + k * 330, 200 + k * 170, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); vkRecreate(); vkPresentFrame(); vkPresentFrame(); } check(V.ext.width > 0, "resizing, now %ux%u at %gx", V.ext.width, V.ext.height, V.vps); vkDeviceWaitIdle(V.dev); LOG("%d problems", g_bad);
}
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) { LOG("FAIL CRASH %08lX at +%llX", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0))); return EXCEPTION_EXECUTE_HANDLER; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char ex[MAX_PATH]; GetModuleFileNameA(0, ex, MAX_PATH); std::string dir = ex; dir = dir.substr(0, dir.find_last_of("\\/") + 1); initFont();
    if (const char* t = strstr(cmd, "--test ")) { // developer self test: no window, no sound, no save file
        std::string part = t + 7; while (!part.empty() && part.back() <= ' ') part.pop_back(); CreateDirectoryA((dir + "test_results").c_str(), 0); g_logf = fopen((dir + "test_results\\log_" + part + ".txt").c_str(), "w"); SetUnhandledExceptionFilter(crashed);
        if (part == "window") testWindow(hi); else runTests(part, dir + "test_results\\"); LOG("done %s", part.c_str()); if (g_logf) fclose(g_logf); return 0; }
    g_savePath = dir + "drtony.sav"; loadSave(); bakeMap(); setBack(TH_SHORE); setTiles(TH_SHORE);
    if (HMODULE u = GetModuleHandleA("user32.dll")) if (auto f = (BOOL(WINAPI*)())(void*)GetProcAddress(u, "SetProcessDPIAware")) f();
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); int ww = wa.right - wa.left, wh = wa.bottom - wa.top, k = tclamp(tmin((ww - 20) / W, (wh - 50) / H), 1, 6);
    WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "drtony_game"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassA(&wc);
    RECT r = { 0, 0, W * k, H * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int w = r.right - r.left, h = r.bottom - r.top;
    g_hwnd = CreateWindowA("drtony_game", "Dr. Tony's House Calls", WS_OVERLAPPEDWINDOW, wa.left + tmax(0, (ww - w) / 2), wa.top + tmax(0, (wh - h) / 2), w, h, 0, 0, hi, 0);
    if (!g_hwnd || !vkInit(hi, g_hwnd)) { MessageBoxA(0, g_vkErr[0] ? g_vkErr : "Could not open a window.", "Dr. Tony needs Vulkan", MB_OK | MB_ICONERROR); return 1; }
    ShowWindow(g_hwnd, SW_SHOW); timeBeginPeriod(1); initAudio(); applyVol(); music(SG_TITLE); LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double acc = 0;
    while (g_run && !g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (!g_run) break; readInput();
        LARGE_INTEGER t1; QueryPerformanceCounter(&t1); double dt = tmin((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart, .1); t0 = t1; if (fabs(dt - 1 / 60.) < .0018) dt = 1 / 60.; acc += dt; int n = 0; while (acc >= 1 / 60. - 1e-6 && n < 5) { tick(); acc -= 1 / 60.; n++; } if (n == 5) acc = 0;
        if (g_wantFull) { g_wantFull = false; fullscreen(); } keepPointer(g_hwnd, g_full); if (n) draw(); if (IsIconic(g_hwnd)) Sleep(16); else vkPresentFrame(); if (dt < .001) Sleep(1);
    }
    store(); if (V.dev) vkDeviceWaitIdle(V.dev); timeEndPeriod(1); return 0;
}
