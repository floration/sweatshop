// main.cpp - window, input, the loop, and a scripted self-test (skipping-stones.exe --test) that runs in a hidden window.
#include "game.h"

static FILE* g_log = 0; static HWND g_hwnd = 0; static bool g_test = false; static std::atomic<bool> g_focus{ true }, g_locked{ false }; static std::string g_dir; static RECT g_winRect = {};
void logf_(const char* fmt, ...) { static std::mutex m; std::lock_guard<std::mutex> g(m); if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_test) MessageBoxA(g_hwnd, b, "Skipping Stones", MB_ICONERROR | MB_OK); ExitProcess(1); }
static double now() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }

// The mouse is read on its own thread and every movement gets the time it arrived, so a throw does not depend on the frame rate.
struct Mouse {
    std::mutex m; std::vector<MouseEv> q; std::thread th; DWORD id = 0;
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l);
    void start() { th = std::thread([this] { id = GetCurrentThreadId(); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); WNDCLASSA c = {}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "SkippingStonesMouse"; RegisterClassA(&c); HWND h = CreateWindowA(c.lpszClassName, "", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, c.hInstance, 0); RAWINPUTDEVICE rd[2] = { { 1, 2, RIDEV_INPUTSINK, h }, { 1, 6, RIDEV_INPUTSINK, h } }; if (!h || !RegisterRawInputDevices(rd, 2, sizeof rd[0])) LOG("PROBLEM: no raw mouse input"); MSG g; while (GetMessageA(&g, 0, 0, 0) > 0) DispatchMessageA(&g); }); }
    void stop() { if (th.joinable()) { while (!id) Sleep(1); PostThreadMessageA(id, WM_QUIT, 0, 0); th.join(); } }
    void take(std::vector<MouseEv>& o) { std::lock_guard<std::mutex> g(m); o.insert(o.end(), q.begin(), q.end()); q.clear(); }
};
static Mouse g_mouse;
LRESULT CALLBACK Mouse::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INPUT) { double t = now(); RAWINPUT ri = {}; UINT n = sizeof ri; if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE) { const RAWMOUSE& r = ri.data.mouse; MouseEv e = { t, 0, 0, 0 }; if (!(r.usFlags & MOUSE_MOVE_ABSOLUTE)) { e.dx = r.lLastX; e.dy = r.lLastY; } USHORT b = r.usButtonFlags; e.btn = (b & RI_MOUSE_LEFT_BUTTON_DOWN ? 1 : 0) | (b & RI_MOUSE_LEFT_BUTTON_UP ? 2 : 0) | (b & RI_MOUSE_RIGHT_BUTTON_DOWN ? 4 : 0) | (b & RI_MOUSE_RIGHT_BUTTON_UP ? 8 : 0); if (g_locked && (e.dx || e.dy || e.btn)) { std::lock_guard<std::mutex> g(g_mouse.m); g_mouse.q.push_back(e); } }
        else if (n && ri.header.dwType == RIM_TYPEKEYBOARD) {   // only the three keys the body listens to, and only while the game has the mouse
            static bool was[3] = {}; bool down = !(ri.data.keyboard.Flags & RI_KEY_BREAK); USHORT v = ri.data.keyboard.VKey; int k = v == 'S' || v == VK_DOWN ? 0 : v == 'W' || v == VK_UP ? 1 : v == 'A' || v == VK_LEFT ? 2 : -1; if (k >= 0 && was[k] != down) { was[k] = down; if (g_locked) { MouseEv e = { t, 0, 0, 0, down ? k + 1 : -(k + 1) }; std::lock_guard<std::mutex> g(g_mouse.m); g_mouse.q.push_back(e); } } } }
    return DefWindowProcA(h, m, w, l);
}
static bool wantsMouse() { return G.mode == MODE_PLAY && g_focus && !g_test; }
static void mouseLock() {   // while the cursor is hidden it stays in the middle of the window
    static bool on = false; bool w = wantsMouse(); if (w) { RECT r; GetClientRect(g_hwnd, &r); POINT p = { (r.left + r.right) / 2, (r.top + r.bottom) / 2 }; ClientToScreen(g_hwnd, &p); RECT c = { p.x - 2, p.y - 2, p.x + 2, p.y + 2 }; ClipCursor(&c); } if (w == on) return; on = w; g_locked = w; if (!w) ClipCursor(0); ShowCursor(!w);
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Input& in = G.in; switch (m) {
    case WM_CLOSE: G.wantQuit = true; return 0; case WM_SIZE: R.dirty = true; return 0; case WM_ERASEBKGND: return 1;
    case WM_SETFOCUS: g_focus = true; return 0; case WM_KILLFOCUS: g_focus = false; in.clear(); G.tracing = G.turning = G.sDown = false; if (G.started && G.mode == MODE_PLAY) G.mode = MODE_PAUSE; return 0;
    case WM_SYSKEYDOWN: if (w == VK_F4) { G.wantQuit = true; return 0; } if (w == VK_RETURN) { G.wantFull = true; return 0; } return 0; case WM_SYSKEYUP: return 0;
    case WM_KEYDOWN: if (w < 256) { if (!(l & 0x40000000)) in.hit[w] = true; in.key[w] = true; if (w == VK_F11 && !(l & 0x40000000)) G.wantFull = true; } return 0; case WM_KEYUP: if (w < 256) in.key[w] = false; return 0;
    case WM_LBUTTONDOWN: in.lhit = true; in.key[VK_LBUTTON] = true; SetCapture(h); return 0; case WM_LBUTTONUP: in.key[VK_LBUTTON] = false; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0; case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(l); in.my = (float)(short)HIWORD(l); return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursorA(0, (LPCSTR)IDC_ARROW)); return TRUE; } break;
    } return DefWindowProcA(h, m, w, l);
}
static void setFull(bool on) {
    if (on) { GetWindowRect(g_hwnd, &g_winRect); MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(g_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_hwnd, 0, g_winRect.left, g_winRect.top, g_winRect.right - g_winRect.left, g_winRect.bottom - g_winRect.top, SWP_FRAMECHANGED | SWP_NOZORDER); } G.set.full = on; R.dirty = true;
}
#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmdl, int) {
    char p[MAX_PATH]; GetModuleFileNameA(0, p, MAX_PATH); g_dir = p; g_dir = g_dir.substr(0, g_dir.find_last_of("\\/") + 1); const char* pt = strstr(cmdl, "--test"); g_test = pt != 0; std::string part = pt ? pt + 6 : ""; G.saveDir = g_dir; g_log = fopen((g_dir + (g_test ? "test_results\\log.txt" : "stones.log")).c_str(), "w"); SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "SkippingStones"; wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.hIcon = LoadIconA(0, (LPCSTR)IDI_APPLICATION); RegisterClassA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), w = tmin(1600, sw * 4 / 5), h = w * 9 / 16; if (g_test) { w = 1920; h = 1080; } RECT rc = { 0, 0, w, h }; DWORD st = g_test ? WS_POPUP : WS_OVERLAPPEDWINDOW; AdjustWindowRect(&rc, st, FALSE); g_hwnd = CreateWindowA("SkippingStones", "Skipping Stones", st, tmax(0, (sw - (int)(rc.right - rc.left)) / 2), tmax(0, (sh - (int)(rc.bottom - rc.top)) / 2), rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); if (!g_hwnd) fatal("Could not open a window");
    double t0 = now(); g_rng = 12345; if (!g_test) { G.load(); G.keeping = true; ShowWindow(g_hwnd, SW_SHOW); UpdateWindow(g_hwnd); if (G.set.full) setFull(true); SetWindowTextA(g_hwnd, "Skipping Stones - walking down to the lake..."); }
    g_pool.start(); G.askLight(G.set.light); R.vsync = G.set.vsync && !g_test; R.scale = G.set.scale; R.cachePath = g_dir + "stones.cache"; R.init(g_hwnd, hi); LOG("renderer %.2f s", now() - t0); WD.make(); LOG("world %.2f s", now() - t0); G.begin(); G.takeLight(true); LOG("ready %.2f s", now() - t0); A.reset();
    if (g_test) { selfTest(part); LOG("done %.1f s", now() - t0); R.shutdown(); g_pool.stop(); fclose(g_log); g_log = 0; return 0; }
    g_rng = (u32)GetTickCount() | 1; WD.newStones(0); SetWindowTextA(g_hwnd, "Skipping Stones"); A.init(); g_mouse.start(); FrameDesc F; double last = now(); timeBeginPeriod(1);
    while (!G.wantQuit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } double t = now(); float dt = clampf((float)(t - last), .0005f, .1f); last = t; mouseLock(); G.in.now = now() - .001; g_mouse.take(G.in.ev);
        A.volume = G.set.volume * G.set.volume; G.update(dt); if (G.wantFull) { G.wantFull = false; setFull(!G.set.full); } R.vsync = G.set.vsync != 0; R.scale = G.set.scale;
        RECT r; GetClientRect(g_hwnd, &r); if (r.right < 8 || r.bottom < 8) { Sleep(30); G.in.next(); continue; } G.frame(F, (float)r.right, (float)r.bottom); G.in.next(); R.draw(F, &G.rings); if (!g_focus) Sleep(15);
    }
    G.save(); ClipCursor(0); g_mouse.stop(); G.job.stop = true; if (G.job.th.joinable()) G.job.th.join(); A.shutdown(); R.shutdown(); g_pool.stop(); timeEndPeriod(1); LOG("bye"); if (g_log) fclose(g_log); return 0;
}
