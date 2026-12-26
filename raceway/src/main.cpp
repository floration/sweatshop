// raceway - a time trial with a coin rolling on its edge. Raw C++17 + Vulkan + Win32, no libraries.
#include "game.h"
#include <xinput.h>

static FILE* g_log; static bool g_quiet, g_focus = true, g_full, g_captured, g_keys[256], g_prev[256]; static HWND g_wnd; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "raceway", MB_OK | MB_ICONERROR); ExitProcess(1); }

static void setFullscreen(bool on) {
    if (on == g_full) return; g_full = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
// hidden and locked to the window while racing, free in the menu. Checked every frame, because Windows drops the clip now and then
static void keepPointer(bool on) {
    if (on) { RECT r, c; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); GetClipCursor(&c); if (!EqualRect(&r, &c)) ClipCursor(&r); if (!g_captured) { g_captured = true; SetCursor(0); } }
    else if (g_captured) { g_captured = false; ClipCursor(0); SetCursor(LoadCursor(0, IDC_ARROW)); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_SETCURSOR: if (g_captured && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_LBUTTONDOWN: g_keys[VK_LBUTTON] = true; return 0; case WM_LBUTTONUP: g_keys[VK_LBUTTON] = false; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (wp == VK_RETURN && (lp & (1 << 29))) { if (!(lp & (1 << 30))) setFullscreen(!g_full); return 0; } if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_SETFOCUS: g_focus = true; break;
    case WM_KILLFOCUS: g_focus = false; keepPointer(false); memset(g_keys, 0, sizeof g_keys); break;
    }
    return DefWindowProcA(h, m, wp, lp);
}
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }
static bool pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return false; TranslateMessage(&m); DispatchMessageA(&m); } return true; }

// ------------------------------------------------------------------ controller
typedef DWORD(WINAPI* PFN_XGet)(DWORD, XINPUT_STATE*);
struct Pad { float lx = 0, ly = 0, lt = 0, rt = 0; WORD b = 0; };
static Pad readPad(float dt) {
    static PFN_XGet get; static bool tried; static int at = -1; static float seek = 0; Pad p; if (!tried) { tried = true; const char* n[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }; for (int i = 0; i < 3 && !get; i++) { HMODULE m = LoadLibraryA(n[i]); if (m) get = (PFN_XGet)(void*)GetProcAddress(m, "XInputGetState"); } } if (!get) return p;
    XINPUT_STATE s; if (at >= 0 && get(at, &s) != ERROR_SUCCESS) at = -1; seek -= dt; if (at < 0 && seek <= 0) { seek = 1.5f; for (int i = 0; i < 4 && at < 0; i++) if (get(i, &s) == ERROR_SUCCESS) at = i; } if (at < 0) return p;      // asking for a pad that is not there is slow, so only now and then
    auto ax = [](SHORT v) { float x = v / 32767.0f, a = fabsf(x); return a < 0.16f ? 0.0f : clampf((x > 0 ? 1 : -1) * (a - 0.16f) / 0.84f, -1, 1); }; const XINPUT_GAMEPAD& g = s.Gamepad; p.lx = ax(g.sThumbLX); p.ly = ax(g.sThumbLY); p.lt = clampf((g.bLeftTrigger - 25) / 220.0f, 0, 1); p.rt = clampf((g.bRightTrigger - 25) / 220.0f, 0, 1); p.b = g.wButtons; return p;
}
static Input readInput(const Pad& p) {
    Input in; auto k = [](int a, int b) { return g_keys[a] || g_keys[b]; }; in.x = clampf((float)k('D', VK_RIGHT) - (float)k('A', VK_LEFT) + p.lx, -1, 1); in.gas = tmax(k('W', VK_UP) ? 1.f : 0.f, p.rt); in.brake = tmax(k('S', VK_DOWN) ? 1.f : 0.f, p.lt); in.low = k(VK_SPACE, VK_SHIFT) || (p.b & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_RIGHT_SHOULDER)); return in;
}

// ------------------------------------------------------------------ self-test: numbers for the things that make steering feel right or wrong, then pictures
static int g_bad = 0; static void check(bool ok, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("%s %s", ok ? "ok   " : "WRONG", b); if (!ok) g_bad++; }
// a person on a keyboard: looks 8 times a second, acts 0.17 s late, keys are all or nothing
struct Hands { Input q[64]; Input held; int n = 0; Input drive(const Craft& c, const Track& T) { if (n % 30 == 0) { Input b = botDrive(c, T, 0.2f); float on = fabsf(held.x) > 0 ? 0.25f : 0.45f; b.x = b.x > on ? 1.f : b.x < -on ? -1.f : 0.f; b.gas = b.gas > 0; held = b; } Input r = q[n % 40]; q[n % 40] = held; n++; return r; } };
static void tests(Game& G) {
    const Track& T = G.T; LOG("-- course: %.0f m, tightest bend %.1f m, half width %.1f m", T.L, T.minRadius(), T.hw); check(T.minRadius() > T.hw, "no bend is tighter than the road is wide");
    { float m = 1e9f; for (int i = 0; i < T.n; i += 2) for (int j = i + 2; j < T.n; j += 2) if (fabsf(T.diff(i * T.ds, j * T.ds)) > 70) m = tmin(m, Track::len2(T.P[i], T.P[j])); check(m > T.hw * 2 + 3, "the road keeps %.1f m from itself", m); }
    Track open = T; open.hw = 1e5f; for (vec3& p : open.P) p.y = 0; open.flatFrames();
    for (int m = 0; m < MODES; m++) {
        const Run& r = G.bot[m]; Run plain = botRun(T, m, false); LOG("-- %s", FEELS[m].name); check(r.time > 0 && r.resets == 0, "bot: %.2f s, %d hits, %d shots, top %.1f m/s, average %.1f. Without lying down %.2f s, %d hits", r.time, r.hits, r.shots, r.top, T.L / tmax(r.time, 1.f), plain.time, plain.hits); check(plain.time > r.time, "lying down in the bends is faster");
        { Craft c; c.start(T, m); Hands h; int shots = 0; while (c.prog < T.L && c.t < 120) { c.tick(T, h.drive(c, T), TICK); for (Event& e : c.ev) shots += e.e == E_SHOOT; c.ev.clear(); } check(c.prog >= T.L && c.hits < 16, "clumsy keyboard hands: %.2f s, %d hits, %d shots", c.t, c.hits, shots); }
        { Craft c; c.start(T, m); while (c.prog < T.L && c.t < 90) { Input in; in.gas = 1; c.tick(T, in, TICK); c.ev.clear(); } check(c.t > r.time * 1.3f, "gas only, no steering: %.1f s", c.t); }
        { Craft c; c.start(open, m); c.vel = c.f * 32; Input in; in.gas = 1; in.x = 1; float y0 = c.yaw, first = 0; for (int i = 0; i < 120; i++) { c.tick(open, in, TICK); if (first == 0 && fabsf(wrapAngle(c.yaw - y0)) > 0.035f) first = i * TICK; } in.x = 0; float ya = c.yaw; for (int i = 0; i < 240; i++) c.tick(open, in, TICK); LOG("steering: answers in %.0f ms, runs on %.0f degrees after letting go, slide left after 1 s %.1f degrees", first * 1000, fabsf(wrapAngle(c.yaw - ya)) * 57.3f, fabsf(c.slip) * 57.3f); check(first < 0.12f && fabsf(wrapAngle(c.yaw - ya)) < 0.21f && fabsf(c.lean) < 0.02f, "it straightens up by itself when you let go"); }
        { Craft c; c.start(open, m); c.vel = c.f * 32; Input in; in.gas = 1; in.x = 1; in.low = true; float mx = 0; for (int i = 0; i < 216; i++) { c.tick(open, in, TICK); mx = tmax(mx, fabsf(c.slip)); } float turned = fabsf(wrapAngle(c.yaw - yawOf(open.at(0).t))) * 57.3f, v0 = c.v, ch = c.charge; in.low = false; in.x = 0; c.ev.clear(); for (int i = 0; i < 72; i++) c.tick(open, in, TICK); bool shot = false; for (Event& e : c.ev) shot |= e.e == E_SHOOT; check(shot && c.v > v0 + 1, "laid down 0.9 s: turned %.0f degrees, slid at up to %.0f, wound up %.0f%%, %.1f m/s, then %.1f after the shot", turned, mx * 57.3f, ch * 100, v0, c.v); }
        { Craft c; bool nan = false; u32 q = 5 + m; c.start(T, m); float top = 0; Input in; for (int i = 0; i < 240 * 90; i++) { if (i % 40 == 0) { in.x = rnd01(q) * 2 - 1; in.low = rnd01(q) < 0.5f; in.gas = rnd01(q); in.brake = rnd01(q) < 0.1f; } c.tick(T, in, TICK); c.ev.clear(); nan |= !(len(c.pos) < 1e5f); top = tmax(top, c.v); } check(!nan && top < 80, "90 s of random buttons: top %.1f m/s, %d resets", top, c.resets); }
    }
    LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad);
}
static void pictures(Game& G, Renderer& R) {
    FrameDesc fd; int n = 0; auto shot = [&](const char* name) { G.render(fd, 1, 0.004f, R.W, R.H); char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\%02d_%s.png", g_dir, n++, name); R.shotPath = p; pump(); R.draw(fd); };
    Mesh m; courseMesh(G.T, m); R.setWorld(m); for (int i = 0; i < 1200; i++) { G.tick(Input()); if (i % 4 == 0) G.render(fd, 1, 4 * TICK, R.W, R.H); } shot("menu");
    for (int k = 0; k < MODES; k++) { G.select(k); G.go(); int laid = 0, shots = 0, next = 0; for (int i = 0; i < 240 * 90 && G.state != DONE; i++) { G.tick(botDrive(G.c, G.T)); if (i % 4 == 0) G.render(fd, 1, 4 * TICK, R.W, R.H); if (i < next) continue; if (G.c.laid && G.c.charge > 0.45f && laid < 3) { shot("laid"); laid++; next = i + 900; } else if (G.flash > 0.45f && shots < 1) { shot("shoot"); shots++; next = i + 300; } } for (int i = 0; i < 200; i++) G.tick(Input()); G.render(fd, 1, 1, R.W, R.H); if (k == 1) shot("done"); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; } bool test = strstr(cmd, "--test") != 0; g_quiet = test; if (test) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); g_log = fopen((std::string(g_dir) + (test ? "test_results\\log.txt" : "raceway.log")).c_str(), "w");
    static Renderer R; static Audio A; static Game G; SetProcessDPIAware(); timeBeginPeriod(1); if (test) SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); G.init(test ? 0 : &A);
    if (test) { tests(G); if (strstr(cmd, "--physics")) { fclose(g_log); return 0; } } else { G.path = std::string(g_dir) + "raceway.sav"; G.load(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "raceway"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(test ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "raceway", "Raceway", WS_OVERLAPPEDWINDOW, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, test ? SW_SHOWNOACTIVATE : SW_SHOW); if (test) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    R.init(g_wnd, hi); if (test) { pictures(G, R); LOG("pictures done"); R.shutdown(); fclose(g_log); return 0; } A.init(); { Mesh m; courseMesh(G.T, m); R.setWorld(m); }

    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); FrameDesc fd; double acc = 0; Pad last; int stick0 = 0;
    while (pump()) {
        QueryPerformanceCounter(&t1); double dt = (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart; t0 = t1; dt = dt < 0 ? 0 : dt > 0.1 ? 0.1 : dt; Pad p; if (g_focus) p = readPad((float)dt); auto pe = [&](WORD b) { return (p.b & b) && !(last.b & b); };
        if (edge(VK_F11)) setFullscreen(!g_full); if (edge('M')) A.volume = A.volume > 0 ? 0.0f : 0.8f; bool yes = edge(VK_RETURN) || pe(XINPUT_GAMEPAD_A);
        if (G.state == MENU) {
            int st = p.ly > 0.5f ? -1 : p.ly < -0.5f ? 1 : 0, d = (edge(VK_DOWN) || edge('S') || pe(XINPUT_GAMEPAD_DPAD_DOWN)) - (edge(VK_UP) || edge('W') || pe(XINPUT_GAMEPAD_DPAD_UP)); if (st != stick0) { d += st; stick0 = st; } if (edge(VK_ESCAPE)) break; for (int i = 0; i < MODES; i++) if (edge('1' + i)) { d = i - G.mode; yes = true; }
            if (edge(VK_LBUTTON)) { POINT m; GetCursorPos(&m); ScreenToClient(g_wnd, &m); float k = 1080.0f / tmax(R.H, 1), x = m.x * k, y = m.y * k; for (int i = 0; i < MODES; i++) if (x > 70 && x < 830 && y > 348 + i * 108 && y < 444 + i * 108) { if (i == G.mode) yes = true; else d = i - G.mode; } } if (d) { G.select(G.mode + d); G.snd(S_UI, 0.4f); } if (yes) G.go();
        } else {
            for (int i = 0; i < MODES; i++) if (edge('1' + i)) { if (G.state == DONE) { G.select(i); G.go(); } else G.swap(i); } if (pe(XINPUT_GAMEPAD_DPAD_RIGHT) && G.state != DONE) G.swap((G.mode + 1) % MODES);
            if (edge(VK_ESCAPE) || pe(XINPUT_GAMEPAD_BACK) || (!g_focus && G.state != DONE)) G.select(G.mode); else if (edge('R') || pe(XINPUT_GAMEPAD_Y) || pe(XINPUT_GAMEPAD_START) || (G.state == DONE && yes && G.doneT > 0.6f)) G.go(); else if (G.state == RACE && (edge('T') || pe(XINPUT_GAMEPAD_X))) G.c.respawn(G.T);
        }
        Input in = readInput(p); acc += dt; if (G.state == MENU) G.quiet(); while (acc >= TICK) { G.tick(in); acc -= TICK; } last = p; memcpy(g_prev, g_keys, sizeof g_keys); keepPointer(g_focus && G.state != MENU);
        G.render(fd, (float)(acc / TICK), (float)dt, R.W, R.H); R.draw(fd); { LARGE_INTEGER t2; QueryPerformanceCounter(&t2); if ((t2.QuadPart - t1.QuadPart) / (double)fq.QuadPart < 1.0 / 300) Sleep(1); }
    }
    keepPointer(false); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
