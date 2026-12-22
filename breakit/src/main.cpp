// main.cpp - window, input, the loop, and a scripted self-test (breakit.exe --test) that runs in a hidden window.
#include "game.h"

static FILE* g_log = 0; static HWND g_hwnd = 0; static bool g_test = false, g_focus = true; static std::string g_dir; static RECT g_winRect = {};
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_test) MessageBoxA(g_hwnd, b, "BREAK IT", MB_ICONERROR | MB_OK); ExitProcess(1); }

static bool wantsMouse() { return G.mode == MODE_PLAY && g_focus && !g_test; }
static void mouseLock() { static bool on = false; bool w = wantsMouse(); if (w) { RECT r; GetClientRect(g_hwnd, &r); POINT p = { (r.left + r.right) / 2, (r.top + r.bottom) / 2 }; ClientToScreen(g_hwnd, &p); RECT c = { p.x - 2, p.y - 2, p.x + 2, p.y + 2 }; ClipCursor(&c); } if (w == on) return; on = w; if (!w) ClipCursor(0); ShowCursor(!w); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Input& in = G.in; switch (m) {
    case WM_CLOSE: G.wantQuit = true; return 0; case WM_SIZE: R.dirty = true; return 0; case WM_ERASEBKGND: return 1;
    case WM_SETFOCUS: g_focus = true; return 0; case WM_KILLFOCUS: g_focus = false; in.clear(); if (G.started && G.mode == MODE_PLAY) G.mode = MODE_PAUSE; return 0;
    case WM_SYSKEYDOWN: if (w == VK_F4) { G.wantQuit = true; return 0; } if (w == VK_RETURN) { G.wantFull = true; return 0; } return 0; case WM_SYSKEYUP: return 0;
    case WM_KEYDOWN: if (w < 256) { if (!(l & 0x40000000)) in.hit[w] = true; in.key[w] = true; if (w == VK_F11 && !(l & 0x40000000)) G.wantFull = true; } return 0; case WM_KEYUP: if (w < 256) in.key[w] = false; return 0;
    case WM_LBUTTONDOWN: in.lmb = in.lhit = true; SetCapture(h); return 0; case WM_LBUTTONUP: in.lmb = false; in.lup = true; ReleaseCapture(); return 0; case WM_RBUTTONDOWN: in.rmb = in.rhit = true; return 0; case WM_RBUTTONUP: in.rmb = false; return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0; case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(l); in.my = (float)(short)HIWORD(l); return 0;
    case WM_INPUT: { RAWINPUT ri; UINT n = sizeof ri; if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) && wantsMouse()) { in.dx += ri.data.mouse.lLastX; in.dy += ri.data.mouse.lLastY; } } return DefWindowProcA(h, m, w, l);
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursorA(0, (LPCSTR)IDC_ARROW)); return TRUE; } break;
    } return DefWindowProcA(h, m, w, l);
}
static void setFull(bool on) {
    if (on) { GetWindowRect(g_hwnd, &g_winRect); MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(g_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_hwnd, 0, g_winRect.left, g_winRect.top, g_winRect.right - g_winRect.left, g_winRect.bottom - g_winRect.top, SWP_FRAMECHANGED | SWP_NOZORDER); } G.set.full = on; R.dirty = true;
}
static double now() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }

// ---------------------------------------------------------------- self-test
#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmdl, int) {
    char p[MAX_PATH]; GetModuleFileNameA(0, p, MAX_PATH); g_dir = p; g_dir = g_dir.substr(0, g_dir.find_last_of("\\/") + 1); g_test = strstr(cmdl, "--test") != 0; const char* pt = strstr(cmdl, "--test-part "); std::string part = pt ? pt + 12 : ""; G.saveDir = g_dir; g_log = fopen((g_dir + (pt ? "test_results\\log_" + part + ".txt" : g_test ? std::string("test_results\\log.txt") : std::string("breakit.log"))).c_str(), "w"); if (g_test && !pt) { runParts(strstr(cmdl, "--test") + 6); fclose(g_log); return 0; } SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "BreakIt"; wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.hIcon = LoadIconA(0, (LPCSTR)IDI_APPLICATION); RegisterClassA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), w = tmin(1600, sw * 4 / 5), h = w * 9 / 16; if (g_test) { w = 1920; h = 1080; } RECT rc = { 0, 0, w, h }; DWORD st = g_test ? WS_POPUP : WS_OVERLAPPEDWINDOW; AdjustWindowRect(&rc, st, FALSE); g_hwnd = CreateWindowA("BreakIt", "BREAK IT", st, tmax(0, (sw - (int)(rc.right - rc.left)) / 2), tmax(0, (sh - (int)(rc.bottom - rc.top)) / 2), rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); if (!g_hwnd) fatal("Could not open a window");
    double t0 = now(); g_rng = g_test ? 12345 : (u32)GetTickCount() | 1; if (!g_test) G.load(); if (!g_test) { ShowWindow(g_hwnd, SW_SHOW); UpdateWindow(g_hwnd); if (G.set.full) setFull(true); }
    g_pool.start(); initPieces(); initBodies(); PH.init(); R.vsync = G.set.vsync && !g_test; R.scale = G.set.scale; R.cachePath = g_dir + "breakit.cache"; SetWindowTextA(g_hwnd, "BREAK IT - setting up..."); R.init(g_hwnd, hi); LOG("renderer %.2f s", now() - t0); buildScene(); LOG("scene %.2f s, %d vertices", now() - t0, R.topV); G.capture(); G.photos(); LOG("ready %.2f s", now() - t0);
    if (g_test) { A.reset(); selfTest(part); LOG("done %.1f s", now() - t0); R.shutdown(); g_pool.stop(); fclose(g_log); g_log = 0; return 0; }
    SetWindowTextA(g_hwnd, "BREAK IT"); RAWINPUTDEVICE rd ={ 1, 2, 0, g_hwnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); A.init(); G.begin(); FrameDesc F; double last = now(); timeBeginPeriod(1);
    while (!G.wantQuit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } double t = now(); float dt = (float)clampf((float)(t - last), .0005f, .1f); last = t; mouseLock();
        G.update(dt); if (G.wantFull) { G.wantFull = false; setFull(!G.set.full); } R.vsync = G.set.vsync; R.scale = G.set.scale; A.volume = G.set.volume * G.set.volume * (G.mode == MODE_PAUSE && G.started ? .4f : 1);
        RECT r; GetClientRect(g_hwnd, &r); if (r.right < 8 || r.bottom < 8) { Sleep(30); G.in.next(); continue; } G.frame(F, r.right, r.bottom); G.in.next(); R.draw(F); if (!g_focus) Sleep(15);
    }
    G.save(); ClipCursor(0); A.shutdown(); R.shutdown(); g_pool.stop(); timeEndPeriod(1); LOG("bye"); if (g_log) fclose(g_log); return 0;
}
