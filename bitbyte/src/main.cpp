// bitbyte - you must eat the computers. Raw C++17 + Vulkan + Win32, no libraries.
#include "scene.h"

static FILE* g_log; static bool g_quiet, g_focus = true, g_full, g_cap, g_keys[256], g_prev[256]; static float g_mx, g_my; static HWND g_wnd; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "bitbyte", MB_OK | MB_ICONERROR); ExitProcess(1); }

static void setFullscreen(bool on) {
    if (on == g_full) return; g_full = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
// hidden and locked to the window while eating, free in menus. Checked every frame, because Windows drops the clip now and then
static void keepPointer(bool on) {
    if (GetForegroundWindow() != g_wnd || IsIconic(g_wnd)) on = false; if (!on) { if (g_cap) { g_cap = false; ClipCursor(0); SetCursor(LoadCursor(0, IDC_ARROW)); } return; }
    RECT r, c; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); if (!GetClipCursor(&c) || !EqualRect(&r, &c)) ClipCursor(&r); if (!g_cap) { g_cap = true; g_mx = g_my = 0; SetCursor(0); } SetCursorPos((r.left + r.right) / 2, (r.top + r.bottom) / 2);
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_SETCURSOR: if (g_cap && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (g_cap && GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } break; }
    case WM_LBUTTONDOWN: g_keys[VK_LBUTTON] = true; SetCapture(h); return 0; case WM_LBUTTONUP: g_keys[VK_LBUTTON] = false; ReleaseCapture(); return 0; case WM_RBUTTONDOWN: g_keys[VK_RBUTTON] = true; return 0; case WM_RBUTTONUP: g_keys[VK_RBUTTON] = false; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (wp == VK_RETURN && (lp & (1 << 29))) { if (!(lp & (1 << 30))) setFullscreen(!g_full); return 0; } if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_SETFOCUS: g_focus = true; break;
    case WM_KILLFOCUS: g_focus = false; keepPointer(false); memset(g_keys, 0, sizeof g_keys); break;
    }
    return DefWindowProcA(h, m, wp, lp);
}
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }
static bool pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return false; TranslateMessage(&m); DispatchMessageA(&m); } return true; }
static void toTitle(Game& G) { double b = G.bytes; G.startFloor(1); G.bytes = b; G.st = TITLE; G.msgT = 0; }

// ------------------------------------------------------------------ self-test: a bot eats its way through, then pictures
static int g_bad = 0; static void check(bool ok, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("%s %s", ok ? "ok   " : "WRONG", b); if (!ok) g_bad++; }
static double now() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart / (double)f.QuadPart; }
static void rules(Game& G) {
    for (int k = 0; k < KINDS; k++) { Vox v; makeVox(k, v, 3); int n = v.count(), off = 0; for (auto& p : Game::loose(v)) off += p.n; Mesh m; double t = now(); v.build(m); t = now() - t; int core = 0; for (u8 x : v.m) core += x == BRAIN; if (k != K_OVEN) check(core > 50, "%s: core of %d voxels", KIND_NAME[k], core); check(off < n / 25, "%s: %d voxels, %d not attached, %d triangles, meshed in %.1f ms", KIND_NAME[k], n, off, (int)m.v.size() / 3, t * 1000); }
    for (int skill = 0; skill < 2; skill++) {
        memset(G.up, 0, sizeof G.up); G.bytes = 0; LOG(skill ? "-- slow bot, never touches a cord" : "-- quick bot, unplugs first"); for (int f = 0; f < 8; f++) {
            G.startFloor(f); int want = 0; for (int k = 0; k < KINDS; k++) want += f < 8 ? FLOORS[f].n[k] : 0; check((int)G.K.size() == want, "%s: %d of %d things placed", FLOORS[f].name, (int)G.K.size(), want); Bot b; b.cords = !skill; b.slow = skill ? 0.35f : 0; double worst = 0; int low = TEETH; while (G.st == PLAY) { double t = now(); G.tick(b.drive(G, 1 / 60.f), 1 / 60.f); worst = tmax(worst, now() - t); low = tmin(low, G.teeth); if (f == 7 && !skill && !G.K[0].dead) { static int tk = 0; if (tk++ % 240 == 0) { const Thing& m = *G.T[G.K[0].main]; int l = 0; for (u8 x : m.v.m) l += x == BRAIN; LOG("      mainframe: %.0f s, %d%% left, core %d voxels, %d teeth, mouth %.1f, %d bites, %.1f m away, %s", FLOORS[f].secs - G.clock, G.K[0].left * 100 / G.K[0].total, l, G.teeth, G.fill, G.bites, len(b.bit - G.eye()), G.msg.c_str()); } } if (!(len(G.pos) < 100)) { check(false, "position went wrong"); break; } }
            float used = FLOORS[f].secs - G.clock; bool won = G.st == PICK || G.st == ENDING; if (skill) LOG("      %s after %.0f of %.0f s, %d bites, %d teeth lost, %d left to eat%s%s", won ? "eaten" : "failed", used, FLOORS[f].secs, G.bites, G.lost, G.foodLeft(), won ? "" : ": ", won ? "" : G.why); else check(won, "      %s after %.0f of %.0f s, %d bites, %d teeth lost, %.0f bytes, slowest tick %.1f ms, %d left to eat%s%s", won ? "eaten" : "failed", used, FLOORS[f].secs, G.bites, G.lost, G.floorBytes, worst * 1000, G.foodLeft(), won ? "" : ": ", won ? "" : G.why);
            if (f < 7) { G.bytes += f; G.rollOffer(); G.up[G.offer[0]]++; }
        }
    }
    LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad);
}
static void pictures(Game& G, Scene& S, Renderer& R) {
    FrameDesc fd; int n = 0; float t = 3; auto shot = [&](const char* name) { S.render(fd, R.W, R.H, t); char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\%02d_%s.png", g_dir, n++, name); R.shotPath = p; pump(); R.draw(fd); };
    auto face = [&](int comp, float dist, float side) { Thing& a = *G.T[G.K[comp].main]; vec3 d = dirFrom(a.yaw + side, 0); G.pos = flat(a.pos) + d * dist; G.pushOut(G.pos, 0.24f * G.s, G.s, -1); vec3 q = norm(Game::middle(a) - G.eye()); G.yaw = yawOf(q); G.pitch = asinf(q.y); G.vel = V(0, 0, 0); }; auto idle = [&](int k) { for (int i = 0; i < k; i++) { G.tick(Input(), 1 / 60.f); t += 1 / 60.f; } };
    toTitle(G); shot("title"); memset(G.up, 0, sizeof G.up); static const float DI[8] = { 1.0f, 1.0f, 1.0f, 1.1f, 1.2f, 1.6f, 1.8f, 3.6f };
    for (int f = 0; f < 8; f++) {
        G.startFloor(f); idle(20); shot("start"); G.msgT = 0; face(0, DI[f], 0.5f); idle(2); shot("near"); Input in; int main_ = G.K[0].main; for (int b = 0; b < 5; b++) { face(0, DI[f] * 0.72f, 0.45f); G.yaw += (b % 3 - 1) * 0.17f; G.pitch += (b / 3) * 0.22f - 0.05f; G.teeth = TEETH; G.stock = G.fill = 0; in.bite = true; for (int i = 0; i < 20; i++) G.tick(in, 1 / 60.f); if (b == 4 && f == 1) shot("open"); in.bite = false; for (int i = 0; i < 3; i++) G.tick(in, 1 / 60.f); if (b == 4 && f == 1) { shot("snap"); float k = G.snapT; G.snapT = 0.035f; shot("closing"); G.snapT = 0.07f; shot("shut"); G.snapT = k; } idle(24); } G.fill = 0.8f; (void)main_; if (G.st == PLAY) { face(0, DI[f] * 0.9f, 0.35f); shot("bitten"); }
        if (f == 1) { G.K[1].charge = 0.4f; G.K[1].seen = true; face(1, 1.2f, 0.4f); idle(3); shot("charge"); idle(24); shot("zap"); G.hurtT = 9; G.loseTeeth(7, ""); G.growTeeth(3); idle(50); shot("teeth"); }
        if (f == 7) { idle(200); face(0, 3.0f, 0.1f); shot("boss"); }
    }
    G.startFloor(2); G.st = PICK; G.stT = 2; G.rollOffer(); shot("pick"); G.st = DEAD; G.teeth = 0; G.why = "SHOCKED."; G.stT = 2; shot("dead"); G.startFloor(7); G.st = ENDING; G.endBites = 0; G.stT = 8; G.endBite(0.3f, 0.5f); G.endBite(0.6f, 0.45f); shot("ending"); (void)n;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; } bool test = strstr(cmd, "--test") != 0; g_quiet = test; if (test) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); g_log = fopen((std::string(g_dir) + (test ? "test_results\\log.txt" : "bitbyte.log")).c_str(), "w");
    static Renderer R; static Audio A; static Game G; static Scene S(G); SetProcessDPIAware(); timeBeginPeriod(1); if (test) { SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); rules(G); if (strstr(cmd, "--rules")) { fclose(g_log); return 0; } }
    else { G.path = std::string(g_dir) + "bitbyte.sav"; G.load(); char nm[64]; DWORD k = sizeof nm; if (GetComputerNameA(nm, &k)) G.pcName = nm; }      // the name is only shown on screen, at the very end
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "bitbyte"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(test ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "bitbyte", "Bitbyte", WS_OVERLAPPEDWINDOW, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, test ? SW_SHOWNOACTIVATE : SW_SHOW); if (test) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    R.init(g_wnd, hi); if (test) { pictures(G, S, R); LOG("pictures done"); R.shutdown(); fclose(g_log); return 0; }
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); A.init(); int keep = G.reached; toTitle(G); G.reached = keep; G.A = &A; S.sel = keep > 0 ? 1 : 0;

    double t0 = now(), T0 = t0; FrameDesc fd; bool paused = false; State was = TITLE; POINT lastM = { -1, -1 };
    while (pump()) {
        double t1 = now(); float dt = (float)clampf((float)(t1 - t0), 0, 0.05f); t0 = t1; if (edge(VK_F11)) setFullscreen(!g_full); if (edge('M')) A.volume = A.volume > 0 ? 0.0f : 0.8f;
        POINT m; GetCursorPos(&m); ScreenToClient(g_wnd, &m); float k = 1080.0f / tmax(R.H, 1), mx = m.x * k, my = m.y * k; bool moved = m.x != lastM.x || m.y != lastM.y; lastM = m; bool click = edge(VK_LBUTTON), yes = edge(VK_RETURN) || edge(VK_SPACE); int d = (edge(VK_DOWN) || edge('S') || edge(VK_RIGHT) || edge('D')) - (edge(VK_UP) || edge('W') || edge(VK_LEFT) || edge('A')); if (G.st != was) { was = G.st; if (G.st == PICK) S.sel = 0; if (G.st == PICK || G.st == ENDING || G.st == PLAY) G.save(); }
        if (G.st == TITLE) {
            int n = G.reached > 0 ? 3 : 2, over = -1; for (int i = 0; i < n; i++) if (mx > 90 && mx < 900 && my > S.titleY(i) - 14 && my < S.titleY(i) + 56) over = i; if (moved && over >= 0 && over != S.sel) { S.sel = over; A.play(S_UI, 0.4f); } if (d) { S.sel = (S.sel + d + n) % n; A.play(S_UI, 0.4f); } if (edge(VK_ESCAPE)) break;
            if (yes || (click && over >= 0)) { if (S.sel == n - 1) break; A.play(S_SNAP, 0.7f); G.newGame(S.sel == 0 ? 0 : G.reached); S.buildRoom(); }
        } else if (paused) { if (edge(VK_ESCAPE) || edge('Q')) { paused = false; int r = G.reached; toTitle(G); G.reached = r; S.buildRoom(); S.sel = G.reached > 0; } else if (click || yes) { paused = false; G.held = true; } }
        else if (G.st == PLAY) { if (edge(VK_ESCAPE) || !g_focus) paused = true; else if (edge('R')) { G.bytes -= G.floorBytes; G.startFloor(G.fl); S.buildRoom(); } }
        else if (G.st == PICK && G.stT > 0.5f) { int over = S.cardAt(mx, my); if (moved && over >= 0 && over != S.sel) { S.sel = over; A.play(S_UI, 0.4f); } if (d) { S.sel = (S.sel + d + G.picks) % G.picks; A.play(S_UI, 0.4f); } for (int i = 0; i < 3; i++) if (edge('1' + i) && i < G.picks) { S.sel = i; yes = true; } if (yes || (click && over >= 0)) { G.take(S.sel); S.buildRoom(); } }
        else if (G.st == DEAD) { if (G.stT > 0.9f && (click || yes)) { G.bytes -= G.floorBytes; G.startFloor(G.fl); S.buildRoom(); } else if (edge(VK_ESCAPE)) { int r = G.reached; toTitle(G); G.reached = r; S.buildRoom(); } }
        else if (G.st == ENDING) { if (click && G.endBites < 8 && G.stT > 5) G.endBite(mx / tmax(1.0f, R.W * k), my / 1080); else if (G.endBites >= 8 && G.stT > 205 && (click || yes)) { int r = G.reached; toTitle(G); G.reached = r; S.buildRoom(); S.sel = 0; } }
        bool play = G.st == PLAY && !paused; keepPointer(g_focus && play); Input in; if (play) { const float sens = 0.0021f; in.x = (float)g_keys['D'] - (float)g_keys['A']; in.z = (float)g_keys['W'] - (float)g_keys['S']; in.dyaw = g_mx * sens; in.dpitch = -g_my * sens; in.bite = g_keys[VK_LBUTTON]; in.spit = g_keys[VK_RBUTTON]; in.lunge = g_keys[VK_SPACE]; } g_mx = g_my = 0; memcpy(g_prev, g_keys, sizeof g_keys);
        if (!paused) { int n = tmax(1, (int)ceilf(dt / 0.0085f)); for (int i = 0; i < n; i++) { G.tick(in, dt / n); in.dyaw = in.dpitch = 0; } }
        float hum = 0.02f, fan = 0.02f; int tense = 0; for (const Comp& c : G.K) if (c.live && !c.dead && c.food()) { float l = len(G.T[c.main]->pos - G.pos); hum += 0.05f / (1 + l * l); fan += (c.kind == K_GAMER || c.kind == K_RACK ? 0.5f : 0.12f) * (c.gust > 0 ? 3 : 1) / (1 + l * l); tense |= c.kind == K_BOSS && c.seen; } bool quiet = G.st == ENDING; A.humK = quiet ? 0 : hum; A.fanK = quiet ? 0 : fan; A.song = G.fl; A.tense = tense || (G.st == PLAY && G.clock < 20); A.music = quiet || G.st == DEAD ? 0 : paused ? 0.05f : 0.20f;
        S.render(fd, R.W, R.H, (float)(t1 - T0)); if (paused) { Ui& u = S.ui; u.rect(0, 0, u.W, 1080, C(0, 0, 0, 0.62f)); u.text(u.W * .5f, 380, "HOLD IT IN", 14, hexC(0xf6eeda), 1); u.text(u.W * .5f, 560, "CLICK TO KEEP EATING", 5, hexC(0x7dffb0), 1); u.text(u.W * .5f, 630, "ESC TO QUIT TO THE TITLE", 4, hexC(0xf6eeda, 0.6f), 1); }
        R.draw(fd); if (now() - t1 < 1.0 / 300) Sleep(1);
    }
    G.save(); keepPointer(false); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
