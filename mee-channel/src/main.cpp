// HEARTWOOD - a hatchet, a fence and a few thousand trees. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"
#include "selftest.h"
#include <new>
#include "tour.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false; static Renderer g_r; static Audio g_a; static Game* G; static bool g_focus = true, g_cap = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "HEARTWOOD", MB_ICONERROR | MB_OK); ExitProcess(1); }

static void capture(bool on) {
    if (on == g_cap) return; g_cap = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
    POINT m = { (r.left + r.right) / 2, (r.top + r.bottom) / 2 }, p; if (!GetCursorPos(&p) || p.x != m.x || p.y != m.y) SetCursorPos(m.x, m.y); /* and pulled back to the middle, so even a dropped lock can't let it wander off or click on something else */
}
static bool inFront() { return g_focus && GetForegroundWindow() == g_wnd && !IsIconic(g_wnd); } // what Windows says, not only what we were last told
static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    G->isFull = on; g_r.dirty = true; if (g_cap) { capture(false); capture(true); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!G) return DefWindowProcA(h, m, wp, lp); Input& in = G->in;
    switch (m) {
    case WM_CLOSE: G->quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; if (g_cap) { capture(false); capture(true); } return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(in.key, 0, sizeof in.key); in.ldown = in.rdown = false; if (G->sc == SC_PLAY) { G->sc = SC_PAUSE; G->sel = 0; G->inSet = false; } } return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_cap && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { in.mdx += (float)r.data.mouse.lLastX; in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_SETCURSOR: if (g_cap && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0; if (!rep) in.hit[k] = true; in.key[k] = true; if (((k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) || k == VK_F11) && !rep) { setFull(!G->isFull); in.hit[k] = false; } if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lhit = in.ldown = true; return 0;
    case WM_LBUTTONUP: in.ldown = false; return 0;
    case WM_RBUTTONDOWN: in.rdown = in.rhit = true; return 0;
    case WM_RBUTTONUP: in.rdown = false; return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { float x = (float)(short)LOWORD(lp), y = (float)(short)HIWORD(lp); if (x != in.mx || y != in.my) in.moved = true; in.mx = x; in.my = y; return 0; }
    }
    return DefWindowProcA(h, m, wp, lp);
}
static char g_note[900];
static int memFree(char* s, size_t n) { MEMORYSTATUSEX ms = { sizeof ms }; GlobalMemoryStatusEx(&ms); int ph = (int)(ms.ullAvailPhys >> 20), pg = (int)(ms.ullAvailPageFile >> 20); if (s) snprintf(s, n, "%d of %d MB memory free, %d of %d MB commit free", ph, (int)(ms.ullTotalPhys >> 20), pg, (int)(ms.ullTotalPageFile >> 20)); return tmin(ph, pg); }
static void noMemory() { // operator new gave up: say so instead of vanishing
    static char s[200]; memFree(s, sizeof s); HANDLE f = CreateFileA("obj\\memory.log", FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, 0, 0); if (g_quiet && f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, "out of memory: ", 15, &w, 0); WriteFile(f, s, (DWORD)strlen(s), &w, 0); WriteFile(f, "\r\n", 2, &w, 0); }
    if (!g_quiet) MessageBoxA(g_wnd, "The PC is out of memory. Close some programs and try again.", "HEARTWOOD", MB_ICONERROR | MB_OK); ExitProcess(12);
}
static HANDLE spawn(const char* arg) { char me[MAX_PATH], p[700]; GetModuleFileNameA(0, me, MAX_PATH); snprintf(p, sizeof p, "\"%s\" %s", me, arg); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (!CreateProcessA(0, p, 0, 0, FALSE, BELOW_NORMAL_PRIORITY_CLASS, 0, 0, &si, &pi)) return 0; CloseHandle(pi.hThread); return pi.hProcess; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    std::set_new_handler(noMemory); GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; char p[600]; auto has = [&](const char* s) { return cmd && strstr(cmd, s); }; bool test = has("--selftest"), flow = has("--flow"), shots = has("--shots"), hidden = has("--hidden");   // --hidden: the real window and swap chain, never shown
    if (test || flow || shots || hidden) { g_quiet = true; SetCurrentDirectoryA(g_dir); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(GetFileAttributesA("full.req") != INVALID_FILE_ATTRIBUTES ? 7000000 : 480000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    if (flow) { g_log = fopen("obj\\flow.log", "w"); static Font f; f.bake(); G = new Game(); G->init(0, 0, &f); return runFlow(*G) ? 0 : 5; }
    if (test) { // the trees, the played-through game and (if asked for) the pictures all run side by side
        bool pics = GetFileAttributesA("shots.req") != INVALID_FILE_ATTRIBUTES; int freeMB = memFree(0, 0); for (int i = 0; i < 45 && freeMB < 3000; i++) { Sleep(1000); freeMB = memFree(0, 0); } /* something else is using it all: give it a moment */
        char s0[200]; memFree(s0, sizeof s0); if (FILE* f = fopen("obj\\memory.log", "w")) { fprintf(f, "at the start: %s\n", s0); fclose(f); } bool roomy = freeMB > 8000; // on a busy PC take turns instead
        const char* what[4] = { "--flow", "--hidden", pics ? "--shots1" : 0, pics ? "--shots2" : 0 }; HANDLE h[4] = {}; bool ok = true; auto wait = [&](HANDLE& q, const char* w) { DWORD code = 9; if (q) { WaitForSingleObject(q, INFINITE); GetExitCodeProcess(q, &code); CloseHandle(q); q = 0; } if (code) { ok = false; snprintf(g_note + strlen(g_note), sizeof g_note - strlen(g_note), "%s FAILED, exit code %d\n", w, (int)code); } };
        snprintf(g_note, sizeof g_note, "memory free: %d MB, tests run %s\n", freeMB, roomy ? "side by side" : "one after another");
        for (int i = 0; i < 4; i++) if (what[i]) { h[i] = spawn(what[i]); if (!roomy) wait(h[i], what[i]); }
        g_full = GetFileAttributesA("full.req") != INVALID_FILE_ATTRIBUTES; bool trees = runSelftest("obj\\selftest.txt", roomy ? 4 : 1); if (roomy) for (int i = 0; i < 4; i++) if (what[i]) wait(h[i], what[i]);
        if (FILE* f = fopen("obj\\selftest.txt", "a")) { fputs(g_note, f); fclose(f); } return ok && trees ? 0 : 1;
    }
    int part = has("--shots2") ? 2 : 1; if (shots) g_log = fopen(part == 2 ? "obj\\shots2.log" : "obj\\shots1.log", "w"); else if (hidden) g_log = fopen("obj\\window.log", "w"); else { snprintf(p, sizeof p, "%smee-channel.log", g_dir); g_log = fopen(p, "w"); }
    SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; G = new Game();
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "heartwood"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 3 / 4, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "heartwood", "HEARTWOOD", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    if (!shots) { RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); }
    G->init(&g_r, shots ? 0 : &g_a, &g_r.font); g_r.init(g_wnd, hi, G->as.all); if (shots) { runTour(*G, g_r, part); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    if (!hidden) { snprintf(G->savePath, sizeof G->savePath, "%smee-channel.sav", g_dir); G->load(); if (!G->gfxSaved && g_r.props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) G->setGfx = GFX_LOW; /* never chosen, and the graphics are built into the processor */ } else G->setVol = 0;
    g_a.vol = G->setVol * 0.1f; g_a.init(); g_rng = (u32)GetTickCount() | 1; if (!hidden) { ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); } int frames = 0;
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0002f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        RECT c; GetClientRect(g_wnd, &c); int W = tmax(1L, c.right), H = tmax(1L, c.bottom); G->update(dt, W, H); capture(G->sc == SC_PLAY && inFront()); if (G->wantFull) { G->wantFull = false; setFull(!G->isFull); } keepPointer(g_wnd, g_cap);
        if (G->in.hit[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\shot_%u.png", g_dir, (unsigned)GetTickCount()); }
        Input& in = G->in; memset(in.hit, 0, sizeof in.hit); in.lhit = in.rhit = in.moved = false; in.mdx = in.mdy = 0; in.wheel = 0; g_r.frame(G->fi);
        if (hidden && frames % 11 == 10) G->setGfx = (G->setGfx + 1) % GFX_COUNT; /* every graphics setting, on the real window, before and after its size changes */ if (hidden && ++frames == 40) SetWindowPos(g_wnd, 0, 0, 0, 900, 700, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); if (frames == 90) { LOG("window: 90 frames through the swap chain at %d x %d", W, H); break; }
    }
    G->save(); capture(false); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
