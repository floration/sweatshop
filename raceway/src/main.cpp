// raceway - a time trial with four things that move like nothing else. Raw C++17 + Vulkan + Win32, no libraries.
#include "game.h"
#include <xinput.h>

static FILE* g_log; static bool g_quiet, g_focus = true, g_full, g_captured, g_keys[256], g_prev[256]; static HWND g_wnd; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static float g_mx, g_my; static char g_dir[MAX_PATH];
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
    case WM_INPUT: { RAWINPUT ri; UINT n = sizeof ri; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mx += ri.data.mouse.lLastX; g_my += ri.data.mouse.lLastY; } break; }
    case WM_LBUTTONDOWN: g_keys[VK_LBUTTON] = true; return 0; case WM_LBUTTONUP: g_keys[VK_LBUTTON] = false; return 0; case WM_RBUTTONDOWN: g_keys[VK_RBUTTON] = true; return 0; case WM_RBUTTONUP: g_keys[VK_RBUTTON] = false; return 0;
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
struct Pad { float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; WORD b = 0; };
static Pad readPad(float dt) {
    static PFN_XGet get; static bool tried; static int at = -1; static float seek = 0; Pad p; if (!tried) { tried = true; const char* n[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }; for (int i = 0; i < 3 && !get; i++) { HMODULE m = LoadLibraryA(n[i]); if (m) get = (PFN_XGet)(void*)GetProcAddress(m, "XInputGetState"); } } if (!get) return p;
    XINPUT_STATE s; if (at >= 0 && get(at, &s) != ERROR_SUCCESS) at = -1; seek -= dt; if (at < 0 && seek <= 0) { seek = 1.5f; for (int i = 0; i < 4 && at < 0; i++) if (get(i, &s) == ERROR_SUCCESS) at = i; } if (at < 0) return p;      // asking for a pad that is not there is slow, so only now and then
    auto ax = [](SHORT v) { float x = v / 32767.0f, a = fabsf(x); return a < 0.16f ? 0.0f : clampf((x > 0 ? 1 : -1) * (a - 0.16f) / 0.84f, -1, 1); }; const XINPUT_GAMEPAD& g = s.Gamepad; p.lx = ax(g.sThumbLX); p.ly = ax(g.sThumbLY); p.rx = ax(g.sThumbRX); p.ry = ax(g.sThumbRY); p.lt = clampf((g.bLeftTrigger - 25) / 220.0f, 0, 1); p.rt = clampf((g.bRightTrigger - 25) / 220.0f, 0, 1); p.b = g.wButtons; return p;
}
static Input readInput(int kind, const Pad& p) {
    Input in; auto k = [](int a, int b) { return g_keys[a] || g_keys[b]; }; bool l = k('A', VK_LEFT), r = k('D', VK_RIGHT), u = k('W', VK_UP), d = k('S', VK_DOWN); float dx = (float)r - (float)l;
    in.x = clampf(dx + p.lx, -1, 1); if (kind == TETHER) { in.l = l || g_keys[VK_LBUTTON] || p.lt > 0.1f || (p.b & XINPUT_GAMEPAD_LEFT_SHOULDER); in.r = r || g_keys[VK_RBUTTON] || p.rt > 0.1f || (p.b & XINPUT_GAMEPAD_RIGHT_SHOULDER); }
    if (kind == COIN) { in.gas = tmax(u || g_keys[VK_SPACE] || (p.b & XINPUT_GAMEPAD_A) ? 1.f : 0.f, p.rt); in.brake = tmax(d || (p.b & XINPUT_GAMEPAD_B) ? 1.f : 0.f, p.lt); }
    if (kind == MARBLE) { in.x = clampf(dx + p.lx + p.rx, -1, 1); in.y = clampf((float)u - (float)d + p.ly + p.ry, -1, 1); }
    if (kind == WING) in.y = clampf((float)d - (float)u - p.ly, -1, 1); return in;
}

// ------------------------------------------------------------------ self-test: bots on every course, a few laws of motion, then pictures
static int g_bad = 0; static void check(bool ok, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("%s %s", ok ? "ok   " : "WRONG", b); if (!ok) g_bad++; }
static void tests(Game& G) {
    for (int k = 0; k < KINDS; k++) {
        const Track& T = G.T[k]; const Run& r = G.bot[k]; LOG("-- %s: %.0f m, tightest bend %.1f m, %d posts, %d rocks", NAMES[k], T.L, T.minRadius(), (int)T.posts.size(), (int)T.rocks.size()); check(r.time > 0, "bot finishes: %.2f s, %d hits, %d resets, top %.1f m/s, average %.1f", r.time, r.hits, r.resets, r.top, r.time > 0 ? T.L / r.time : 0.f); check(r.resets == 0, "bot never needs a reset");
        check(T.minRadius() > (k == TETHER || k == COIN ? T.hw : k == MARBLE ? T.hw + 1 : 25), "no bend is tighter than the road is wide");
        if (k == MARBLE) { std::string s; for (int i = 0; i < 25; i++) { char b[24]; snprintf(b, sizeof b, " %d", (int)T.minRadius(i / 25.f, (i + 1) / 25.f)); s += b; } LOG("tightest bend in each 1/25th:%s", s.c_str()); s.clear(); Craft c; c.start(T); for (int i = 0, was = 0; i < 240 * 90 && c.prog < T.L; i++) { float at = c.s; c.tick(T, botDrive(c, T), TICK); c.ev.clear(); if (c.resets > was) { was = c.resets; char b[24]; snprintf(b, sizeof b, " %.3f", at / T.L); s += b; } } LOG("bot lost at:%s", s.c_str()); }
        if (k == TETHER || k == COIN) { float m = 1e9f; for (int i = 0; i < T.n; i += 2) for (int j = i + 2; j < T.n; j += 2) if (fabsf(T.diff(i * T.ds, j * T.ds)) > 70) m = tmin(m, Track::len2(T.P[i], T.P[j])); check(m > T.hw * 2 + 3, "the road keeps %.1f m from itself", m); }
        { Frame a = T.at(T.L - 0.01f), b = T.at(0); check(dot(a.r, b.r) > 0.98f, "no seam at the start line (%.3f)", dot(a.r, b.r)); }
        Craft c; c.start(T); if (k == WING) c.place(T, 0, true); for (int i = 0; i < 240 * 60 && c.prog < T.L; i++) { Input in; if (k == COIN) in.gas = 1; c.tick(T, in, TICK); c.ev.clear(); } check(c.prog < T.L * 0.98f || c.t > r.time * 1.5f, "hands off does not win: %.0f%% after %.0f s", c.prog / T.L * 100, c.t);
        bool nan = false; u32 q = 5 + k; c.start(T); float top = 0; for (int i = 0; i < 240 * 90; i++) { static Input in; if (i % 40 == 0) { in.x = rnd01(q) * 2 - 1; in.y = rnd01(q) * 2 - 1; in.l = rnd01(q) < 0.5f; in.r = rnd01(q) < 0.5f; in.gas = rnd01(q); in.brake = rnd01(q) < 0.1f; } c.tick(T, in, TICK); c.ev.clear(); nan |= !(len(c.pos) < 1e5f); top = tmax(top, c.speed()); } check(!nan && top < 110, "90 s of random buttons: stays sane, top %.1f m/s, %d resets", top, c.resets);
    }
    { Track F = G.T[TETHER]; F.hw = 500; Craft c; c.start(F); Post& o = F.posts[0]; Frame w = F.at(o.s0); c.pos = w.p; c.idx = (int)(o.s0 / F.ds); c.s = o.s0; c.vel = w.t * 30; Input in; (o.side > 0 ? in.r : in.l) = true; float r0 = len(flat(c.pos - o.p)); for (int i = 0; i < 60; i++) c.tick(F, in, TICK); float v1 = c.speed(), r1 = len(flat(c.pos - o.p)); in.l = in.r = true; for (int i = 0; i < 240; i++) c.tick(F, in, TICK); float r2 = len(flat(c.pos - o.p)); LOG("-- cable: r %.1f, held %.1f at %.1f m/s, reeled to %.1f at %.1f m/s", r0, r1, v1, r2, c.speed()); check(c.speed() > v1 * 1.25f, "reeling in speeds the pod up"); (o.side > 0 ? in.r : in.l) = false; for (int i = 0; i < 120; i++) c.tick(F, in, TICK); check(c.post < 0, "letting go while still holding the reel button does not hook the other side"); }
    LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad);
}
static void pictures(Game& G, Renderer& R) {
    FrameDesc fd; int n = 0; auto snapTo = [&](const char* name) { G.render(fd, 1, 0.016f, R.W, R.H); char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\%02d_%s.png", g_dir, n++, name); R.shotPath = p; pump(); R.draw(fd); };
    for (int k = 0; k < KINDS; k++) {
        G.select(k); Mesh m; courseMesh(G.T[k], m); R.setWorld(m); LOG("%s: %d triangles", NAMES[k], (int)m.size() / 3); for (int i = 0; i < 1200; i++) { G.tick(Input()); if (i % 4 == 0) G.render(fd, 1, 4 * TICK, R.W, R.H); } snapTo("menu"); G.go(); for (int i = 0; i < 240; i++) G.tick(Input()); G.render(fd, 1, 1, R.W, R.H); snapTo("start"); static const float at[5] = { 0.13f, 0.30f, 0.42f, 0.62f, 0.85f }; int a = 0; std::vector<Sample> hold;
        for (int i = 0; i < 240 * 150 && G.state != DONE; i++) { Input in = botDrive(G.c, G.T[k]); if (i % 900 > 780 && k != TETHER) in.x *= 0.5f; G.tick(in); if (i % 4 == 0) G.render(fd, 1, 4 * TICK, R.W, R.H); if (a < 5 && G.c.prog > at[a] * G.T[k].L && (k != TETHER || G.c.post >= 0 || a == 1)) { snapTo("race"); a++; } } for (int i = 0; i < 200; i++) G.tick(Input()); G.render(fd, 1, 1, R.W, R.H); snapTo("done");
    }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; } bool test = strstr(cmd, "--test") != 0; g_quiet = test; if (test) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); g_log = fopen((std::string(g_dir) + (test ? "test_results\\log.txt" : "raceway.log")).c_str(), "w");
    static Renderer R; static Audio A; static Game G; SetProcessDPIAware(); timeBeginPeriod(1); if (test) SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); G.init(test ? 0 : &A);
    if (test) { tests(G); if (strstr(cmd, "--physics")) { fclose(g_log); return 0; } } else { G.path = std::string(g_dir) + "raceway.sav"; G.load(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "raceway"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(test ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "raceway", "Raceway", WS_OVERLAPPEDWINDOW, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, test ? SW_SHOWNOACTIVATE : SW_SHOW); if (test) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    R.init(g_wnd, hi); if (test) { pictures(G, R); LOG("pictures done"); R.shutdown(); fclose(g_log); return 0; } A.init(); RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd);

    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); FrameDesc fd; double acc = 0; Pad last; int stick0 = 0;
    while (pump()) {
        QueryPerformanceCounter(&t1); double dt = (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart; t0 = t1; dt = dt < 0 ? 0 : dt > 0.1 ? 0.1 : dt; Pad p; if (g_focus) p = readPad((float)dt); auto pe = [&](WORD b) { return (p.b & b) && !(last.b & b); };
        if (edge(VK_F11)) setFullscreen(!g_full); if (edge('M')) A.volume = A.volume > 0 ? 0.0f : 0.8f; bool yes = edge(VK_RETURN) || pe(XINPUT_GAMEPAD_A) || edge(VK_SPACE);
        if (G.state == MENU) { int st = p.ly > 0.5f ? -1 : p.ly < -0.5f ? 1 : 0, d = (edge(VK_DOWN) || edge('S') || pe(XINPUT_GAMEPAD_DPAD_DOWN)) - (edge(VK_UP) || edge('W') || pe(XINPUT_GAMEPAD_DPAD_UP)); if (st != stick0) { d += st; stick0 = st; } if (edge(VK_ESCAPE)) break;
            if (edge(VK_LBUTTON)) { POINT m; GetCursorPos(&m); ScreenToClient(g_wnd, &m); float k = 1080.0f / tmax(R.H, 1), x = m.x * k, y = m.y * k; for (int i = 0; i < KINDS; i++) if (x > 70 && x < 830 && y > 328 + i * 108 && y < 424 + i * 108) { if (i == G.kind) yes = true; else d = i - G.kind; } } if (d) { G.select(G.kind + d); G.snd(S_UI, 0.4f); } if (yes) G.go(); }
        else { if (edge(VK_ESCAPE) || pe(XINPUT_GAMEPAD_BACK) || (!g_focus && G.state != DONE)) G.select(G.kind); else if (edge('R') || pe(XINPUT_GAMEPAD_Y) || pe(XINPUT_GAMEPAD_START) || (G.state == DONE && yes && G.doneT > 0.4f)) G.go(); else if (G.state == RACE && (edge('T') || pe(XINPUT_GAMEPAD_X))) G.c.respawn(G.T[G.kind]); }
        for (int i = 0; i < KINDS; i++) if (edge('1' + i)) { G.select(i); G.go(); }
        Input in = readInput(G.kind, p); if (G.state == RACE) { in.mx = g_mx * 0.0022f; in.my = -g_my * 0.0022f; } acc += dt; if (acc >= TICK || G.state != RACE) g_mx = g_my = 0; else in.mx = in.my = 0; if (G.state == MENU) G.quiet(); while (acc >= TICK) { G.tick(in); in.mx = in.my = 0; acc -= TICK; }
        if (G.newWorld) { G.newWorld = false; Mesh m; courseMesh(G.T[G.kind], m); R.setWorld(m); } last = p; memcpy(g_prev, g_keys, sizeof g_keys); keepPointer(g_focus && G.state != MENU);
        G.render(fd, (float)(acc / TICK), (float)dt, R.W, R.H); R.draw(fd); { LARGE_INTEGER t2; QueryPerformanceCounter(&t2); if ((t2.QuadPart - t1.QuadPart) / (double)fq.QuadPart < 1.0 / 300) Sleep(1); }
    }
    keepPointer(false); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
