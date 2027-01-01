// huntergather - you run an empty museum. Raw C++17 + Vulkan + Win32, no libraries.
#include "tests.h"
#ifdef FILM
#include "film.h"
#elif defined CONCEPT
#include "concept.h"
#endif
#include <xinput.h>

static const char* NAME = "Huntergather"; static FILE* g_log; static bool g_quiet; static HWND g_wnd; static bool g_keys[256], g_prev[256], g_focus = true, g_full = false, g_click = false, g_drag = false, g_moved = false; static int g_wheel = 0, g_dx = 0, g_dy = 0; static POINT g_at = { -1, -1 }; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, NAME, MB_OK | MB_ICONERROR); ExitProcess(1); }

typedef DWORD(WINAPI* PFN_XGet)(DWORD, XINPUT_STATE*); static PFN_XGet g_xget; static int g_xi = -1; static float g_seek = 0;
static void loadXInput() { for (const char* n : { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }) if (!g_xget) { HMODULE m = LoadLibraryA(n); if (m) g_xget = (PFN_XGet)(void*)GetProcAddress(m, "XInputGetState"); } }
static bool readPad(XINPUT_GAMEPAD& g, float dt) { XINPUT_STATE s; if (!g_xget) return false; if (g_xi >= 0 && g_xget(g_xi, &s) != ERROR_SUCCESS) g_xi = -1; g_seek -= dt; if (g_xi < 0 && g_seek <= 0) { g_seek = 1.5f; for (int i = 0; i < 4 && g_xi < 0; i++) if (g_xget(i, &s) == ERROR_SUCCESS) g_xi = i; } if (g_xi < 0) return false; g = s.Gamepad; return true; }

static void setFullscreen(bool on) {
    if (on == g_full) return; g_full = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
// While one looks through the camera the pointer is hidden and stays inside the window; it comes back in menus and when another window gets the focus.
static bool g_locked = false, g_down = false, g_right = false;
static POINT middle() { RECT r; GetClientRect(g_wnd, &r); POINT p = { r.right / 2, r.bottom / 2 }; ClientToScreen(g_wnd, &p); return p; }
static void lockMouse(bool on) {
    if (on != g_locked) { g_locked = on; ShowCursor(!on); g_dx = g_dy = 0; g_drag = g_right = false; if (on) { const POINT m = middle(); SetCursorPos(m.x, m.y); } else ClipCursor(0); } if (!on) return;
    RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); r = { a.x, a.y, b.x, b.y }; ClipCursor(&r); const POINT m = middle(); POINT p; if (GetCursorPos(&p) && (p.x != m.x || p.y != m.y)) { g_dx += p.x - m.x; g_dy += p.y - m.y; SetCursorPos(m.x, m.y); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (wp == VK_RETURN && (lp & (1 << 29))) { if (!(lp & (1 << 30))) setFullscreen(!g_full); return 0; } if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_LBUTTONDOWN: g_click = g_down = true; SetCapture(h); break; case WM_LBUTTONUP: g_down = false; if (!g_drag) ReleaseCapture(); break; case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp); break;
    case WM_RBUTTONDOWN: if (g_locked) { g_right = true; break; } g_drag = true; SetCapture(h); break; case WM_RBUTTONUP: g_drag = false; if (!g_down) ReleaseCapture(); break;      // the pointer stays visible while turning the view; capture lets the drag go past the edge
    case WM_MOUSEMOVE: { if (g_locked) break; POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; if (p.x != g_at.x || p.y != g_at.y) { if (g_drag) { g_dx += p.x - g_at.x; g_dy += p.y - g_at.y; } g_at = p; g_moved = true; } break; }
    case WM_SETFOCUS: g_focus = true; break; case WM_KILLFOCUS: g_focus = false; g_drag = g_down = false; lockMouse(false); memset(g_keys, 0, sizeof g_keys); break;
    }
    return DefWindowProcA(h, m, wp, lp);
}
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }
static bool pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return false; TranslateMessage(&m); DispatchMessageA(&m); } return true; }
static In readInput(const Game& G, float dt, int w, int h) {
    static WORD was = 0; static int dirWas = 0; static float rep = 0; static bool padLast = false; In in; const bool menu = G.menu != Game::M_NONE; auto K = [&](int a, int b = 0) { return g_keys[a] || (b && g_keys[b]); }; in.mx = (float)(K('D', menu ? 0 : VK_RIGHT) - K('A', menu ? 0 : VK_LEFT)); in.my = (float)(K('W', menu ? 0 : VK_UP) - K('S', menu ? 0 : VK_DOWN)); { const float l = hypotf(in.mx, in.my); if (l > 1) { in.mx /= l; in.my /= l; } }
    in.sneak = K(VK_SHIFT); in.act = edge('E'); in.use = edge('F') || (g_click && !menu); in.lx = g_dx * 0.0052f + (K('Q') ? -1.9f * dt : 0); in.ly = g_dy * 0.0042f; if (K('R')) in.lx += 1.9f * dt; if (g_keys[VK_CONTROL]) in.step = -(g_wheel / WHEEL_DELTA); else in.zoom = g_wheel / (float)WHEEL_DELTA; if (g_locked) { in.lx *= 0.5f; in.ly *= 0.5f; if (g_right) in.back = true; } g_right = false; in.hold = g_down || g_keys['E'] || g_keys[VK_SPACE]; for (int i = 0; i < TOOLS; i++) if (edge('1' + i)) in.tool = i; in.bag = edge(VK_TAB) || edge('I'); in.book = edge('C'); in.skills = edge('K'); in.dev = edge(VK_F1); in.bike = edge('B') && !menu; in.again = edge('R'); in.esc = edge(VK_ESCAPE); in.ok = edge(VK_RETURN) || edge('E') || edge(VK_SPACE); if (!menu && edge(VK_SPACE)) in.act = true;
    int nx = (K(VK_RIGHT, 'D')) - (K(VK_LEFT, 'A')), ny = (K(VK_DOWN, 'S')) - (K(VK_UP, 'W')); if (g_moved || g_click || g_dx || g_dy || edge('W') || edge('A') || edge('S') || edge('D') || edge('E')) padLast = false; XINPUT_GAMEPAD g = {};
    if (g_focus && readPad(g, dt)) { const WORD b = g.wButtons, e = b & ~was; was = b; auto ax = [](SHORT v) { float x = v / 32767.0f, a = fabsf(x); return a < 0.2f ? 0.0f : (x < 0 ? -1.0f : 1.0f) * tmin(1.0f, (a - 0.2f) / 0.75f); }; const float lx = ax(g.sThumbLX), ly = ax(g.sThumbLY), rx = ax(g.sThumbRX), ry = ax(g.sThumbRY); if (e || lx || ly || rx || ry) padLast = true; if (lx || ly) { in.mx = lx; in.my = ly; } in.lx += rx * 2.4f * dt; in.ly += -ry * 1.6f * dt; if (e & XINPUT_GAMEPAD_A) in.act = in.ok = true; if (b & XINPUT_GAMEPAD_A) in.hold = true; if (e & XINPUT_GAMEPAD_X) in.use = true; if (e & XINPUT_GAMEPAD_B) in.back = true; if (e & XINPUT_GAMEPAD_Y) in.bag = in.again = true; if (e & XINPUT_GAMEPAD_BACK) in.book = true; if (e & XINPUT_GAMEPAD_START) in.esc = true; if ((e & XINPUT_GAMEPAD_LEFT_THUMB) && !menu) in.bike = true; if (e & XINPUT_GAMEPAD_LEFT_SHOULDER) in.step = -1; if (e & XINPUT_GAMEPAD_RIGHT_SHOULDER) in.step = 1; if (g.bLeftTrigger > 60) in.sneak = true;
        nx += ((b & XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 0.6f) - ((b & XINPUT_GAMEPAD_DPAD_LEFT) || lx < -0.6f); ny += ((b & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -0.6f) - ((b & XINPUT_GAMEPAD_DPAD_UP) || ly > 0.6f); }
    if (nx) ny = 0; const int d = nx * 3 + ny; if (d != dirWas) { rep = 0.35f; in.nx = nx; in.ny = ny; } else if (d && (rep -= dt) < 0) { rep = 0.09f; in.nx = nx; in.ny = ny; } dirWas = d; in.pad = padLast; const float k = 720.0f / tmax(h, 1); in.px = g_at.x * k; in.py = g_at.y * k; in.moved = g_moved; in.click = g_click; (void)w; g_dx = g_dy = 0; g_wheel = 0; g_moved = g_click = false; return in;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; } const bool test = strstr(cmd, "--test") != 0; char lp[MAX_PATH + 32]; if (test) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); snprintf(lp, sizeof lp, test ? "%stest_results\\log.txt" : "%shuntergather.log", g_dir); g_log = fopen(lp, "w"); g_quiet = test; SetProcessDPIAware(); timeBeginPeriod(1);
    static Pack P; static Renderer R; static Audio A; static Game G; P.open(); loadSlides(P); loadCrust(P); loadArcade(P); loadSwamp(P); loadDesert(P); g_rng = test ? 12345u : (u32)GetTickCount() * 2654435761u | 1; if (test) SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS); else loadXInput();
#ifdef CONCEPT
    loadKinds();loadHalls(); G.init(&P, 0);
#else
    loadKinds(); loadHalls(); G.init(&P, test ? 0 : &A); if (test) playTests(G);
#endif
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = NAME; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc); RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(test ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, NAME, NAME, WS_OVERLAPPEDWINDOW, test ? 60 : CW_USEDEFAULT, test ? 60 : CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, test ? SW_SHOWNOACTIVATE : SW_SHOW); if (test) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); R.init(g_wnd, hi, P); giveSkins(R, G); QueryPerformanceCounter(&t1); LOG("renderer ready in %.0f ms", (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart);
#ifdef FILM
    film::run_(R, G, A); R.shutdown(); LOG("film done"); return 0;
#elif defined CONCEPT
    cpt::shots(R, G); R.shutdown(); LOG("concept done"); return 0;
#endif
    if (test) { shots(R, G, g_dir); R.shutdown(); LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad); if (g_log) fclose(g_log); return 0; }
    snprintf(G.path, sizeof G.path, "%shuntergather.sav", g_dir); G.load(); A.init(); FrameDesc fd; QueryPerformanceCounter(&t0);
    while (pump() && !G.quit) {
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.05f); if (edge(VK_F11)) setFullscreen(!g_full); if (IsIconic(g_wnd)) { Sleep(30); continue; } if (!g_focus && G.arIn && G.menu == Game::M_NONE && !G.fadeTo) G.menu = Game::M_ARPAUSE; if (!g_focus && !G.arIn && G.menu == Game::M_NONE && G.act == Game::A_NONE) G.menu = Game::M_PAUSE; if (!g_focus && G.slIn && G.menu == Game::M_NONE && !G.fadeTo) G.menu = Game::M_SLPAUSE; if (!g_focus && G.act == Game::A_PHOTO) { G.endPhoto(); G.menu = Game::M_PAUSE; }
        if (G.photosStale) { G.photosStale = false; for (int i = 0; i < ITEMS; i++) if (G.photo[i] && !R.loadPhoto(i, G.photoPath(i).c_str())) G.photo[i] = 0; } lockMouse(g_focus && G.act == Game::A_PHOTO && G.menu == Game::M_NONE);
        const In in = readInput(G, dt, R.W, R.H); memcpy(g_prev, g_keys, sizeof g_keys); G.update(in, dt); G.render(fd, in, R.font, R.W, R.H); loadPhotos(R, G); R.draw(fd);
    }
    lockMouse(false); G.save(); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
