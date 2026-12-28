// remi-gaillard - a first-person football game for two analog sticks. Raw C++17 + Vulkan + Win32, no libraries.
#include "goals.h"
#include "career_tests.h"
#include "level_tests.h"
#include "more_tests.h"
#include <xinput.h>

static const char* NAME = "remi-gaillard";
static FILE* g_log; static bool g_quiet; static HWND g_wnd; static bool g_keys[256], g_prev[256], g_focus = true, g_full = false, g_captured = false; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static char g_dir[MAX_PATH];

void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, NAME, MB_OK | MB_ICONERROR); ExitProcess(1); }

// ------------------------------------------------------------------ controllers. XInput first; anything else with two sticks
// (a DualShock or DualSense without an XInput wrapper) through the old joystick calls of winmm
typedef DWORD(WINAPI* PFN_XGet)(DWORD, XINPUT_STATE*); typedef DWORD(WINAPI* PFN_XSet)(DWORD, XINPUT_VIBRATION*);
static PFN_XGet g_xget; static PFN_XSet g_xset; static int g_xi = -1, g_joy = -1; static float g_seek = 0; static Triggers g_trig;
static void loadXInput() { const char* n[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }; for (int i = 0; i < 3 && !g_xget; i++) { HMODULE m = LoadLibraryA(n[i]); if (m) { g_xget = (PFN_XGet)(void*)GetProcAddress(m, "XInputGetState"); g_xset = (PFN_XSet)(void*)GetProcAddress(m, "XInputSetState"); } } }
static Pad readPad(float dt) {
    Pad p; XINPUT_STATE s; g_seek -= dt; bool look = g_seek <= 0; if (look) g_seek = 1.5f;      // asking for a pad that is not there is slow, so only now and then
    if (g_xget) { if (g_xi >= 0 && g_xget(g_xi, &s) != ERROR_SUCCESS) g_xi = -1; if (g_xi < 0 && look) for (int i = 0; i < 4 && g_xi < 0; i++) if (g_xget(i, &s) == ERROR_SUCCESS) { g_xi = i; LOG("XInput pad %d", i); }
        if (g_xi >= 0) { const XINPUT_GAMEPAD& g = s.Gamepad; WORD b = g.wButtons; p.on = true; p.lx = tmax(-1.0f, g.sThumbLX / 32767.0f); p.ly = tmax(-1.0f, g.sThumbLY / 32767.0f); p.rx = tmax(-1.0f, g.sThumbRX / 32767.0f); p.ry = tmax(-1.0f, g.sThumbRY / 32767.0f); p.lt = clampf((g.bLeftTrigger - 20) / 225.0f, 0, 1); p.rt = clampf((g.bRightTrigger - 20) / 225.0f, 0, 1);
            p.a = (b & XINPUT_GAMEPAD_A) != 0; p.b = (b & XINPUT_GAMEPAD_B) != 0; p.x = (b & XINPUT_GAMEPAD_X) != 0; p.y = (b & XINPUT_GAMEPAD_Y) != 0; p.lb = (b & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0; p.rb = (b & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0; p.l3 = (b & XINPUT_GAMEPAD_LEFT_THUMB) != 0; p.r3 = (b & XINPUT_GAMEPAD_RIGHT_THUMB) != 0; p.start = (b & XINPUT_GAMEPAD_START) != 0; p.back = (b & XINPUT_GAMEPAD_BACK) != 0; p.up = (b & XINPUT_GAMEPAD_DPAD_UP) != 0; p.down = (b & XINPUT_GAMEPAD_DPAD_DOWN) != 0; p.left = (b & XINPUT_GAMEPAD_DPAD_LEFT) != 0; p.right = (b & XINPUT_GAMEPAD_DPAD_RIGHT) != 0; return p; } }
    JOYINFOEX j = { sizeof j, JOY_RETURNALL }; if (g_joy >= 0 && joyGetPosEx(g_joy, &j) != JOYERR_NOERROR) g_joy = -1;
    if (g_joy < 0 && look) for (UINT i = 0; i < joyGetNumDevs() && i < 16; i++) { JOYCAPSA c; j.dwSize = sizeof j; j.dwFlags = JOY_RETURNALL; if (joyGetPosEx(i, &j) == JOYERR_NOERROR && joyGetDevCapsA(i, &c, sizeof c) == JOYERR_NOERROR && c.wNumAxes >= 4 && c.wNumButtons >= 10) { g_joy = i; g_trig = Triggers(); LOG("joystick %u: %u axes, %u buttons", i, c.wNumAxes, c.wNumButtons); break; } }
    if (g_joy < 0) return p; auto ax = [](DWORD v) { return clampf((v - 32767.5f) / 32767.5f, -1, 1); }; auto bt = [&](int k) { return (j.dwButtons >> k & 1) != 0; }; p.on = p.sony = true;      // PlayStation order: square cross circle triangle L1 R1 L2 R2 share options L3 R3
    p.lx = ax(j.dwXpos); p.ly = -ax(j.dwYpos); p.rx = ax(j.dwZpos); p.ry = -ax(j.dwRpos); { const int was = g_trig.order; g_trig.read((ax(j.dwUpos) + 1) / 2, (ax(j.dwVpos) + 1) / 2, bt(6), bt(7), p.lt, p.rt); if (g_trig.order != was) LOG("trigger axes: L2 is %s", g_trig.order == 1 ? "U, R2 is V" : "V, R2 is U"); } p.x = bt(0); p.a = bt(1); p.b = bt(2); p.y = bt(3); p.lb = bt(4); p.rb = bt(5); p.back = bt(8); p.start = bt(9); p.l3 = bt(10); p.r3 = bt(11);
    if (j.dwPOV != JOY_POVCENTERED) { int d = (int)(j.dwPOV / 4500) & 7; p.up = d == 0 || d == 7 || d == 1; p.right = d >= 1 && d <= 3; p.down = d >= 3 && d <= 5; p.left = d >= 5; } return p;
}
static void rumble(float lo, float hi) { static float a, b; if (!g_xset || g_xi < 0 || (fabsf(a - lo) < 0.02f && fabsf(b - hi) < 0.02f && (lo > 0 || a == 0) && (hi > 0 || b == 0))) return; a = lo; b = hi; XINPUT_VIBRATION v = { (WORD)(clampf(lo, 0, 1) * 65535), (WORD)(clampf(hi, 0, 1) * 65535) }; g_xset(g_xi, &v); }

// ------------------------------------------------------------------ window
static void setFullscreen(bool on) {
    if (on == g_full) return; g_full = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
// the pointer is hidden and kept in the window while playing, free in the menu and everywhere else. Every frame, because Windows drops the clip now and then
static void keepPointer(bool on) {
    if (on) { RECT r, c; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); GetClipCursor(&c); if (!EqualRect(&r, &c)) ClipCursor(&r); if (!g_captured) { g_captured = true; SetCursor(0); } }
    else if (g_captured) { g_captured = false; ClipCursor(0); SetCursor(LoadCursor(0, IDC_ARROW)); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_SETCURSOR: if (g_captured && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (wp == VK_RETURN && (lp & (1 << 29))) { if (!(lp & (1 << 30))) setFullscreen(!g_full); return 0; } if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_SETFOCUS: g_focus = true; break;
    case WM_KILLFOCUS: g_focus = false; keepPointer(false); memset(g_keys, 0, sizeof g_keys); break;
    }
    return DefWindowProcA(h, m, wp, lp);
}
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }
static bool pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return false; TranslateMessage(&m); DispatchMessageA(&m); } return true; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; }
    bool test = strstr(cmd, "--test") != 0, only = strstr(cmd, "--physics") != 0; char lp[MAX_PATH]; if (test) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%s%s.log", g_dir, NAME); g_log = fopen(lp, "w"); g_quiet = test;
    static Renderer R; static Audio A; static Game G; SetProcessDPIAware(); timeBeginPeriod(1); loadPixFont(12);
    const bool film = test && strstr(cmd, "--film") != 0; if (film) { SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); G.init(0); }
    else if (test && strstr(cmd, "--career")) { SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); G.init(0); careerTests(G); LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad); }
    else if (test && strstr(cmd, "--levels")) { SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); G.init(0); levelTests(G); moreTests(G); LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad); }
    else if (test) { SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); const bool man = strstr(cmd, "--guy") != 0, step = strstr(cmd, "--steps") != 0; if (!man && !step) { physTests(); netTests(); } G.init(0); if (!step) guyTests(G); if (!man && !step) playTests(G); if (!man) { stepTests(G); swingTests(G); gaitTests(G); snapTests(G); strikeTests(G); controlTests(G); viewTests(G); if (!step) { careerTests(G); levelTests(G); moreTests(G); } } LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad); if (only) { fclose(g_log); return 0; } }
    else { loadXInput(); snprintf(G.cfg, sizeof G.cfg, "%s%s.cfg", g_dir, NAME); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = NAME; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(test ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, NAME, NAME, WS_OVERLAPPEDWINDOW, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, test ? SW_SHOWNOACTIVATE : SW_SHOW); if (test) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    R.init(g_wnd, hi, !test, 360, ballPrint()); { Mesh m; Boot(m).build(); R.setBoot(m); LOG("boot: %d triangles", (int)m.size() / 3); }
    { LARGE_INTEGER q, a, b; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); Mesh m; guy::build(m, 3); R.setMan(1, m); const int few = (int)m.size() / 3; guy::build(G.body); R.setMan(0, G.body); QueryPerformanceCounter(&b); LOG("the man with the book: %d triangles, %d from far away, made in %.0f ms", (int)G.body.size() / 3, few, (b.QuadPart - a.QuadPart) * 1000.0 / q.QuadPart); }
    if (!test) { G.many = true; G.init(&A); G.toMenu(Game::TITLE); A.init((float)G.K.volume); G.him.voice.start(); } auto world = [&]() { showLevel(R, G); }; world();
    if (film) { static Goals M(R, G, A, g_dir); if (strstr(cmd, "--film-goals")) M.reel(); else if (strstr(cmd, "--film-topbin")) M.topBin(); else if (strstr(cmd, "--film-dribbles")) M.dribbles(); else if (strstr(cmd, "--film-swings")) M.swings(strstr(cmd, "--film-swings-back") != 0); else M.run(); LOG(g_bad ? "FILM FAILED" : "film done"); R.shutdown(); fclose(g_log); return 0; }
    if (test && strstr(cmd, "--career")) { careerShots(R, G, g_dir); LOG("pictures done"); R.shutdown(); fclose(g_log); return 0; }
    if (test && strstr(cmd, "--levels")) { levelShots(R, G, g_dir); LOG("pictures done"); R.shutdown(); fclose(g_log); return 0; }
    if (test) { const bool step =strstr(cmd, "--steps") != 0; if (!step) guyShots(R, G, g_dir); if (!strstr(cmd, "--guy")) { strikeShots(R, G, g_dir); stepShots(R, G, g_dir); } if (!step && !strstr(cmd, "--guy")) shots(R, G, g_dir); LOG("pictures done"); R.shutdown(); fclose(g_log); return 0; }

    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); FrameDesc fd; double acc = 0; const double TICK = 1.0 / 120; Pad last, pend; float rep = 0; int dir0 = 0;
    while (pump() && !G.quit) {
        QueryPerformanceCounter(&t1); double dt = (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart; t0 = t1; dt = dt < 0 ? 0 : dt > 0.1 ? 0.1 : dt; Pad p; if (g_focus) p = readPad((float)dt); else { p.on = last.on; p.sony = last.sony; }
        if (edge(VK_F11)) setFullscreen(!g_full);
        const bool shut = (p.start && !last.start) || (g_focus && edge(VK_ESCAPE)) || (G.menu && p.b && !last.b), ok = (p.a && !last.a) || edge(VK_RETURN), paged = G.menu && G.page; if (paged && (shut || ok)) G.page = 0;      // from the page with the controls back to the settings
        const bool front = G.screen != Game::PLAY && !G.menu, back = shut || (front && p.b && !last.b);
        if (!front && ((!paged && shut) || (!g_focus && !G.menu) || (last.on && !p.on && !G.menu))) { G.menu = !G.menu; if (!G.menu) { G.save(); G.pad = p; } }      // the button that closed it does nothing in the game
        else if (front || G.menu) {    // up and down to pick, left and right to change; holding repeats
            int dy = (p.down || p.ly < -0.6f || g_keys[VK_DOWN]) - (p.up || p.ly > 0.6f || g_keys[VK_UP]), dx = (p.right || p.lx > 0.6f || g_keys[VK_RIGHT]) - (p.left || p.lx < -0.6f || g_keys[VK_LEFT]); if (dy) dx = 0; int d = dy * 3 + dx; bool go = false;
            if (d != dir0) { rep = 0.35f; go = d != 0; G.held = 0; } else if (d) { rep -= (float)dt; G.held += (float)dt; if (rep <= 0) { rep = 0.05f; go = true; } } dir0 = d; if (front) { G.idle(tmin((float)dt, 0.05f)); if (go || ok || back) G.screenMove(go ? dy : 0, go ? dx : 0, ok, back); } else if (!paged && (go || ok)) G.menuMove(go ? dy : 0, go ? dx : 0, ok, 0); G.pad = p; pend = Pad(); acc = 0; A.rollK = A.windK = 0;
        } else {      // a button pressed and let go between two ticks still counts
            Pad u = p; u.a |= pend.a; u.b |= pend.b; u.x |= pend.x; u.y |= pend.y; u.lb |= pend.lb; u.rb |= pend.rb; u.l3 |= pend.l3; u.r3 |= pend.r3; u.back |= pend.back; u.lt = tmax(u.lt, pend.lt); u.rt = tmax(u.rt, pend.rt); u.up |= pend.up; u.down |= pend.down; u.left |= pend.left; u.right |= pend.right; pend = u; acc += dt * (G.slow ? 0.2 : 1); while (acc >= TICK) { G.tick((float)TICK, u); pend = Pad(); u = p; acc -= TICK; }
        }
        const bool still = G.menu || G.screen != Game::PLAY; last = p; memcpy(g_prev, g_keys, sizeof g_keys); rumble(still || !g_focus ? 0 : G.rumLo * (float)G.K.rumble, still || !g_focus ? 0 : G.rumHi * (float)G.K.rumble); keepPointer(g_focus && !still);
        if (G.newWorld) world();
        G.render(fd, still ? 1.0f : (float)(acc / TICK), R.uiW, R.uiH); R.draw(fd);
        { LARGE_INTEGER t2; QueryPerformanceCounter(&t2); if ((t2.QuadPart - t1.QuadPart) / (double)fq.QuadPart < 1.0 / 300) Sleep(1); }
    }
    rumble(0, 0); keepPointer(false); G.save(); A.shutdown(); G.him.voice.stop(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
