// SATISFY - dig a hole. The plot is 256 x 256 blocks and 8192 deep, and something is waiting at the bottom.
// Raw C++17, Win32 and Vulkan; no libraries.
#include "ui.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "SATISFY", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Input g_in; static Game* g_game = 0; static Ui g_ui; static Scene g_sc; static bool g_quit = false, g_focus = true, g_fullscreen = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];
static int g_slot[8 * 64], g_epoch = -1;

static void capture(bool on) {
    if (on == g_in.captured) return; g_in.captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); RECT r; GetClientRect(g_wnd, &r); POINT m = { r.right / 2, r.bottom / 2 }; g_in.mx = (float)m.x; g_in.my = (float)m.y; ClientToScreen(g_wnd, &m); if (g_focus) SetCursorPos(m.x, m.y); while (ShowCursor(TRUE) < 0) {} }
}
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
}
static void setFullscreen(bool on) {
    if (on == g_fullscreen) return; DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_fullscreen = on; if (g_game) g_game->set.full = on; g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); } return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false; if (g_game && g_game->started && (g_game->screen == SC_NONE || g_game->screen == SC_INV || g_game->screen == SC_MACH) && g_game->set.away && !g_quiet) g_game->screen = SC_PAUSE; } return 0;
    case WM_MOUSEACTIVATE: if (!g_focus && g_game && g_game->started && !g_game->set.away) return MA_ACTIVATEANDEAT; break;   // the click that brings you back must not dig
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_in.captured) { static float ax = -1, ay = -1; if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) { float x = r.data.mouse.lLastX / 65535.0f * GetSystemMetrics(SM_CXSCREEN), y = r.data.mouse.lLastY / 65535.0f * GetSystemMetrics(SM_CYSCREEN); if (ax >= 0) { g_in.mdx += x - ax; g_in.mdy += y - ay; } ax = x; ay = y; break; } g_in.mdx += (float)r.data.mouse.lLastX; g_in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; if (!(lp & (1 << 30))) g_in.pressed[k] = true; g_in.key[k] = true; if ((k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) || k == VK_F11) if (!(lp & (1 << 30))) setFullscreen(!g_fullscreen); if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; if (k == VK_F4 && (GetKeyState(VK_MENU) & 0x8000)) g_quit = true; return 0; }
    case WM_CHAR: if (((wp >= 32 && wp < 127) || wp == 8) && g_in.ntyped < 8) g_in.typed[g_in.ntyped++] = (char)wp; return 0;
    case WM_KEYUP: case WM_SYSKEYUP: g_in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_in.lmb = g_in.lmbHit = true; SetCapture(h); return 0; case WM_LBUTTONUP: g_in.lmb = false; if (!g_in.rmb) ReleaseCapture(); return 0; case WM_RBUTTONDOWN: g_in.rmb = g_in.rmbHit = true; SetCapture(h); return 0; case WM_RBUTTONUP: g_in.rmb = false; if (!g_in.lmb) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: g_in.mmbHit = true; return 0;
    case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(wp); g_in.wheel += acc / WHEEL_DELTA; acc %= WHEEL_DELTA; return 0; }
    case WM_GETMINMAXINFO: if (!g_quiet) { MINMAXINFO* mi = (MINMAXINFO*)lp; mi->ptMinTrackSize.x = 1060; mi->ptMinTrackSize.y = 700; } return 0;
    case WM_MOUSEMOVE: if (!g_in.captured) { g_in.mx = (float)(short)LOWORD(lp); g_in.my = (float)(short)HIWORD(lp); } return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

// Keeps the GPU's 256-tall voxel window centred on the player; reports the range of heights that is complete.
static void uploadWorld(Game& g, int& lo, int& hi) {
    World& w = g.w; if (g_epoch != w.epoch) { g_epoch = w.epoch; for (int& s : g_slot) s = -1; } int pl = clampi(ifloor(g.pos.y) >> 5, 0, LAYERS + 3);
    { std::vector<int> keep; for (int i : w.dirty) { Chunk* c = w.grid[i]; int l = i >> 6, s = (l & 7) * 64 + (i & 63); if (c && g_slot[s] == l && !g_r.queueChunk(c->cx, l, c->cz, c->b, w.top)) { keep.push_back(i); continue; } w.isDirty[i] = 0; } w.dirty.swap(keep); }
    for (int d = 0; d <= 4; d++) for (int sg = 0; sg < 2; sg++) { int l = sg ? pl + d : pl - d; if ((sg && (!d || d > 3)) || l < 0) continue; for (int i = 0; i < 64; i++) { int s = (l & 7) * 64 + i; if (g_slot[s] == l) continue; if (l >= LAYERS) { if (!g_r.queueChunk(i & 7, l, i >> 3, 0, 0)) break; g_slot[s] = l; continue; } Chunk* c = w.grid[l * 64 + i]; if (!c) continue; if (!g_r.queueChunk(c->cx, l, c->cz, c->b, w.top)) break; g_slot[s] = l; } }
    auto full = [&](int l) { if (l < 0) return false; for (int i = 0; i < 64; i++) if (g_slot[(l & 7) * 64 + i] != l) return false; return true; }; int a = pl, b = pl; if (full(pl)) { b = pl + 1; while (b <= pl + 3 && full(b)) b++; while (a > pl - 4 && full(a - 1)) a--; } lo = a * 32; hi = b * 32;
}
static void render(const char* shot, float dt) {
    if (!g_r.beginFrame()) { Sleep(5); return; } Game& g = *g_game; float W = (float)g_r.scExt.width, H = (float)g_r.scExt.height; Cam c = cameraOf(g, W, H); int lo, hi; uploadWorld(g, lo, hi); static Uni u; g_sc.build(g, c, 1); fillUni(u, g, c, lo, hi, W / g_r.pixel, H / g_r.pixel); g_ui.build(g, g_in, c, W, H, dt); if (shot) snprintf(g_r.shotPath, sizeof g_r.shotPath, "%s%s", g_dir, shot); g_r.frame(u, g_sc.ent, g_sc.tr, g_ui.v, true);
}
static void pump() { MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } }
// "resdiv" was called "pixel" when the default was half resolution. The old name is ignored, so everyone starts at full resolution.
static void loadCfg(Settings& s) { char p[MAX_PATH]; snprintf(p, sizeof p, "%ssatisfy.cfg", g_dir); FILE* f = fopen(p, "r"); if (!f) return; char k[32]; float v; while (fscanf(f, "%31s %f", k, &v) == 2) { if (!strcmp(k, "sens")) s.sens = clampf(v, 0.2f, 3); if (!strcmp(k, "fov")) s.fov = clampf(v, 60, 110); if (!strcmp(k, "vol")) s.vol = clampf(v, 0, 1); if (!strcmp(k, "music")) s.music = clampf(v, 0, 1); if (!strcmp(k, "resdiv")) s.pixel = clampi((int)v, 1, 4); if (!strcmp(k, "vsync")) s.vsync = v != 0; if (!strcmp(k, "full")) s.full = v != 0; if (!strcmp(k, "bob")) s.bob = v != 0; if (!strcmp(k, "pauseaway")) s.away = v != 0; } fclose(f); }
static void saveCfg(const Settings& s) { char p[MAX_PATH]; snprintf(p, sizeof p, "%ssatisfy.cfg", g_dir); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "sens %f\nfov %f\nvol %f\nmusic %f\nresdiv %d\nvsync %d\nfull %d\nbob %d\npauseaway %d\n", s.sens, s.fov, s.vol, s.music, s.pixel, s.vsync, s.full, s.bob, s.away); fclose(f); }
// Escape, Tab and E in menus, and giving back whatever is on the cursor when a panel closes.
static void menuKeys(Game& g) {
    if (g.screen != SC_MACH) g_ui.typing = false; if (g_ui.typing) { g_in.pressed['E'] = false; if (g_in.pressed[VK_ESCAPE] || g_in.pressed[VK_RETURN]) { g_ui.typing = false; g_in.pressed[VK_ESCAPE] = false; } }
    if (g_in.pressed[VK_ESCAPE]) { if (g.screen == SC_NONE) g.screen = SC_PAUSE; else if (g.screen == SC_PAUSE || g.screen == SC_INV || g.screen == SC_MACH || g.screen == SC_WIN) g.screen = SC_NONE; else if (g.screen == SC_TITLE) g_ui.showSet = false; g_in.pressed[VK_ESCAPE] = false; }
    if ((g.screen == SC_INV || g.screen == SC_MACH) && (g_in.pressed[VK_TAB] || g_in.pressed['E'])) { g.screen = SC_NONE; g_in.pressed[VK_TAB] = g_in.pressed['E'] = false; }
    if (g.screen != SC_INV && g.screen != SC_MACH && g.held.n) { int l = g.give(g.held.id, g.held.n); if (l) g.spill(g.eye(), g.held.id, l); g.held.n = 0; g.held.id = 0; }
}
#include "torture.h"
#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* sl = strrchr(exe, '\\'); if (sl) sl[1] = 0; strcpy(g_dir, exe); bool test = cmd && strstr(cmd, "--test"); if (test) strcat(g_dir, "test_results\\"); const char* ps = test ? strstr(cmd, "--test=") : 0; char part = ps ? ps[7] : 0; char lp[MAX_PATH]; snprintf(lp, sizeof lp, part ? "%ssatisfy_%c.log" : "%ssatisfy.log", g_dir, part); g_log = fopen(lp, "w"); if (test && !part) goEasy(); int partsBad = test && !part ? runParts() : 0; SetProcessDPIAware(); timeBeginPeriod(1);
    if (test) { g_quiet = true; CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(400000); LOG("FAIL watchdog timeout"); ExitProcess(2); return 0; }, 0, 0, 0); }
    initData(); buildArt(); WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "satisfy"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), ww = sw * 4 / 5, wh = sh * 4 / 5; if (test) { ww = 1600; wh = 900; } RECT r = { 0, 0, ww, wh }; DWORD style = test ? WS_POPUP : WS_OVERLAPPEDWINDOW; AdjustWindowRect(&r, style, FALSE);
    g_wnd = CreateWindowExA(0, "satisfy", "SATISFY", style, tmax(0, (sw - ww) / 2), tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); g_game = new Game(); Game& g = *g_game; g.dir = g_dir; g.in = &g_in; g.a = &g_a; if (!test) loadCfg(g.set);
    g_r.check = part == 'i'; g_r.vsync = g.set.vsync && !test; g_r.pixel = g.set.pixel; g_r.init(g_wnd, hi); if (!test) { RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); if (g.set.full) setFullscreen(true); }
    g.w.start(); g.newGame(test ? 77777u : (u32)GetTickCount() * 2654435761u | 1); g.started = false; g.screen = SC_TITLE; g.preload();
    if (test) { g.quiet = true; u64 born = GetTickCount64(); if (part) { g.dir += part; g.dir += '_'; } int bad = partsBad + (part >= 'd' ? runTorture(part) : runTests(part ? part : 'c')); remove(g.savePath().c_str()); remove((g.savePath() + ".bak").c_str()); g.w.stop(); vkDeviceWaitIdle(g_r.dev); if (part) LOG("     part %c done in %d s, %d failed", part, (int)((GetTickCount64() - born) / 1000), bad); else LOG(bad ? "TESTS FAILED: %d" : "ALL TESTS PASSED", bad); ExitProcess(bad ? 1 : 0); }
    g_a.init(); LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        pump(); if (g_quit) break; QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart); if (dt < 1 / 250.0f) { Sleep(1); QueryPerformanceCounter(&t1); dt = (float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart); } t0 = t1; dt = clampf(dt, 0.0001f, 0.05f); if (IsIconic(g_wnd)) { Sleep(20); if (!g.set.away) g.update(dt); g_in.endFrame(); continue; }
        menuKeys(g);
        capture(g.screen == SC_NONE && g_focus); keepPointer(g_wnd, g_in.captured); g.update(dt); if (g_in.pressed[VK_F12]) { char n[64]; snprintf(n, sizeof n, "satisfy_%u.png", (unsigned)GetTickCount()); render(n, dt); g.toast(std::string("Saved ") + n); } else render(0, dt);
        g_in.endFrame(); if (g_ui.wantQuit) g_quit = true; if (g_ui.applyGfx) { g_ui.applyGfx = false; g_r.pixel = g.set.pixel; g_r.vsync = g.set.vsync != 0; g_r.dirty = true; setFullscreen(g.set.full != 0); saveCfg(g.set); }
    }
    if (g.started) g.save(); saveCfg(g.set); capture(false); vkDeviceWaitIdle(g_r.dev); g.w.stop(); g_a.shutdown(); timeEndPeriod(1); return 0;
}
