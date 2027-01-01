// XIAO - a black and white stick figure platform fighter with a frame by frame move editor. Raw C++17, Win32 and Vulkan; no libraries.
#include "tests.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false, g_full = false; static App* A = 0; static Renderer g_r; static Audio g_a; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
void logf_(const char* f, ...) { if (!g_log) return; va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "XIAO", MB_ICONERROR | MB_OK); ExitProcess(1); }

static void setFull(bool on) {
    const DWORD st = GetWindowLong(g_wnd, GWL_STYLE); if (on) { MONITORINFO mi = { sizeof mi }; if (!GetWindowPlacement(g_wnd, &g_wp) || !GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) return; SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } g_full = on; g_r.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!A) return DefWindowProcA(h, m, wp, lp); Input& in = A->in; switch (m) {
    case WM_CLOSE: A->saveLoadout(); A->quit = true; return 0; case WM_SIZE: g_r.dirty = true; return 0; case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize.x = 980; ((MINMAXINFO*)lp)->ptMinTrackSize.y = 600; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: {
        int k = (int)wp & 255; const bool dn = m == WM_KEYDOWN || m == WM_SYSKEYDOWN, rep = (lp & (1 << 30)) != 0; if (k == VK_SHIFT) k = ((lp >> 16) & 255) == 0x36 ? VK_RSHIFT : VK_LSHIFT; if (k == VK_CONTROL) { in.key[VK_CONTROL] = dn; k = lp & (1 << 24) ? VK_RCONTROL : VK_LCONTROL; } if (k == VK_F4 && m == WM_SYSKEYDOWN) break;
        if (dn && !rep && (k == VK_F11 || (k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)))) { setFull(!g_full); return 0; } in.key[k] = dn; if (dn && (!rep || A->screen == SC_EDIT)) in.kh[k] = true; return 0; }
    case WM_LBUTTONDOWN: in.hit = in.down = true; SetCapture(h); return 0; case WM_LBUTTONUP: in.down = false; if (!in.rdown) ReleaseCapture(); return 0; case WM_RBUTTONDOWN: in.rdown = true; SetCapture(h); return 0; case WM_RBUTTONUP: in.rdown = false; if (!in.down) ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(lp); in.my = (float)(short)HIWORD(lp); return 0; case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1.f : -1.f; return 0;
    case WM_KILLFOCUS: memset(in.key, 0, sizeof in.key); in.down = in.rdown = false; return 0; }
    return DefWindowProcA(h, m, wp, lp);
}
// ---- pads: XInput first, then PlayStation pads through winmm. The first pad is player 1, the second player 2.
struct XPad { DWORD packet; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; };
static void readPads(float dt) {
    static DWORD(WINAPI * get)(DWORD, XPad*) = 0; static bool tried = false; static float wait[4] = {}, jwait = 0; static int sony[2] = { -1, -1 }; if (!tried) { tried = true; HMODULE l = LoadLibraryA("xinput1_4.dll"); if (!l) l = LoadLibraryA("xinput9_1_0.dll"); if (l) get = (DWORD(WINAPI*)(DWORD, XPad*))(void*)GetProcAddress(l, "XInputGetState"); }
    In o[2]; int n = 0; auto stick = [](float x, float y, In& i) { const float l = sqrtf(x * x + y * y); if (l > .24f) { const float k = tmin(1.f, (l - .24f) / .66f) / l; i.x = x * k; i.y = y * k; } }; if (GetForegroundWindow() == g_wnd) {
        for (int p = 0; p < 4 && n < 2 && get; p++) { if ((wait[p] -= dt) > 0) continue; XPad s = {}; if (get(p, &s)) { wait[p] = 2; continue; } In& i = o[n++]; stick(s.lx / 32767.f, s.ly / 32767.f, i); if (s.b & 1) i.y = 1; if (s.b & 2) i.y = -1; if (s.b & 4) i.x = -1; if (s.b & 8) i.x = 1; i.b = (s.b & 0x1000 ? B_JUMP : 0) | (s.b & 0x4000 ? B_ATK : 0) | (s.b & 0x8000 ? B_WPN : 0) | (s.b & 0x2000 ? B_SPC : 0) | (s.b & 0x100 ? B_SWAP : 0) | (s.b & 0x200 || s.lt > 90 ? B_DODGE : 0) | (s.rt > 90 ? B_DASH : 0); }
        if ((jwait -= dt) <= 0) { jwait = 3; int k = 0; sony[0] = sony[1] = -1; for (UINT j = 0; j < 8 && k < 2; j++) { JOYCAPSA c; JOYINFOEX e = { sizeof e }; e.dwFlags = JOY_RETURNALL; if (joyGetDevCapsA(j, &c, sizeof c) == JOYERR_NOERROR && c.wMid == 0x054C && joyGetPosEx(j, &e) == JOYERR_NOERROR) sony[k++] = (int)j; } }
        for (int k = 0; k < 2 && n < 2; k++) { if (sony[k] < 0) continue; JOYINFOEX e = { sizeof e }; e.dwFlags = JOY_RETURNALL; if (joyGetPosEx((UINT)sony[k], &e) != JOYERR_NOERROR) { sony[k] = -1; continue; } In& i = o[n++]; stick((float)e.dwXpos / 32767.5f - 1, 1 - (float)e.dwYpos / 32767.5f, i); if (e.dwPOV != JOY_POVCENTERED && e.dwPOV <= 36000) { const float a = e.dwPOV * .01f * RAD; i.x = (float)iround(sinf(a)); i.y = (float)iround(cosf(a)); } const DWORD b = e.dwButtons; i.b = (b & 2 ? B_JUMP : 0) | (b & 1 ? B_ATK : 0) | (b & 8 ? B_WPN : 0) | (b & 4 ? B_SPC : 0) | (b & 16 ? B_SWAP : 0) | (b & 32 || b & 64 ? B_DODGE : 0) | (b & 128 ? B_DASH : 0); } }
    A->in.pad[0] = o[0]; A->in.pad[1] = o[1];
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char dir[MAX_PATH], p[700]; GetModuleFileNameA(0, dir, MAX_PATH); if (char* s = strrchr(dir, '\\')) s[1] = 0; const bool test = strstr(cmd, "--selftest") != 0, shot = strstr(cmd, "--shots") != 0; snprintf(p, sizeof p, "%s%s", dir, test ? "obj\\selftest.log" : shot ? "obj\\shots.log" : "xiao.log"); g_log = fopen(p, "w");
    if (test || shot) { g_quiet = true; SetCurrentDirectoryA(dir); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(240000); LOG("took too long"); ExitProcess(3); return 0; }, 0, 0, 0); } if (test) ExitProcess(selfTest());
    SetProcessDPIAware(); timeBeginPeriod(1); App* a = new App(); if (!shot) { snprintf(a->movesPath, sizeof a->movesPath, "%smoves.txt", dir); snprintf(a->loadPath, sizeof a->loadPath, "%sloadout.txt", dir); } else { snprintf(a->movesPath, sizeof a->movesPath, "%sobj\\none.txt", dir); snprintf(a->loadPath, sizeof a->loadPath, "%sobj\\loadout.txt", dir); } a->init(); loadFont(12);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "xiao"; RegisterClassExA(&wc); const int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = tmax(600, sh * 4 / 5), ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "xiao", "XIAO", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); g_r.headless = shot; g_r.init(g_wnd, hi);
    if (shot) { CreateDirectoryA("shots", 0); shots(*a, g_r, strstr(cmd, "--shots") + 7, dir); ExitProcess(0); }
    g_a.init(); a->snd = &g_a; A = a; ShowWindow(g_wnd, SW_SHOW); LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!A->quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } QueryPerformanceCounter(&t1); const float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0, .1f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        readPads(dt); RECT c; GetClientRect(g_wnd, &c); if (c.right < 1 || c.bottom < 1) { Sleep(20); continue; } A->update(dt, (float)c.right, (float)c.bottom); g_r.draw(A->d.world, A->d.over); }
    vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
