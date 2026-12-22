// LIQUIDUS - tilt a board, roll liquid metal. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"
#include "selftest.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "LIQUIDUS", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Game* G; static bool g_focus = true, g_cap = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];

static void capture(bool on) {
    if (on == g_cap) return; g_cap = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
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
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(in.key, 0, sizeof in.key); in.rdown = false; if (G->sc == SC_PLAY && G->pending == -1) G->setScreen(SC_PAUSE); } return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_cap && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { in.mdx += (float)r.data.mouse.lLastX; in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0; if (!rep || ((k >= VK_LEFT && k <= VK_DOWN) && G->sc == SC_MENU)) in.hit[k] = true; in.key[k] = true; if (((k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) || k == VK_F11) && !rep) { setFull(!G->isFull); in.hit[k] = false; } if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lhit = true; return 0;
    case WM_RBUTTONDOWN: in.rdown = true; return 0;
    case WM_RBUTTONUP: in.rdown = false; return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { float x = (float)(short)LOWORD(lp), y = (float)(short)HIWORD(lp); if (x != in.mx || y != in.my) in.moved = true; in.mx = x; in.my = y; return 0; }
    }
    return DefWindowProcA(h, m, wp, lp);
}

// ---- gamepad: XInput, opened at runtime if the PC has it
struct XPad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; }; struct XState { DWORD packet; XPad pad; }; typedef DWORD(WINAPI* XGet)(DWORD, XState*);
static void readPad(float dt) {
    static XGet get = 0; static bool tried = false; static WORD was = 0; static float rep = 0, retry = 0; Input& in = G->in; in.lx = in.ly = in.rx = in.ry = 0; in.pOk = in.pBack = in.pStart = in.pRetry = false; in.pdx = in.pdy = 0;
    if (!tried) { tried = true; const char* n[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }; for (auto s : n) { HMODULE m = LoadLibraryA(s); if (m) { get = (XGet)(void*)GetProcAddress(m, "XInputGetState"); if (get) break; } } } if (!get || !g_focus) return; retry -= dt; if (retry > 0) return;
    XState s; memset(&s, 0, sizeof s); if (get(0, &s) != 0) { retry = 2; was = 0; return; } auto ax = [](SHORT v) { float f = v / 32767.0f; return fabsf(f) < 0.18f ? 0.0f : (f - (f > 0 ? 0.18f : -0.18f)) / 0.82f; }; in.lx = ax(s.pad.lx); in.ly = -ax(s.pad.ly); in.rx = ax(s.pad.rx); in.ry = ax(s.pad.ry);
    WORD b = s.pad.buttons; if (in.ly < -0.6f) b |= 1; if (in.ly > 0.6f) b |= 2; if (in.lx < -0.6f) b |= 4; if (in.lx > 0.6f) b |= 8; WORD hit = b & ~was; if (b & 15) { if (hit & 15) rep = 0.38f; else { rep -= dt; if (rep <= 0) { rep = 0.11f; hit |= b & 15; } } } was = b; in.pdy = ((hit & 2) != 0) - ((hit & 1) != 0); in.pdx = ((hit & 8) != 0) - ((hit & 4) != 0); in.pOk = (hit & 0x1000) != 0; in.pBack = (hit & 0x2000) != 0; in.pStart = (hit & 0x0010) != 0; in.pRetry = (hit & 0x8000) != 0;
}

// ---- --shots: a fixed tour rendered into shots\ without showing a window
static void runShots(int part) {   // part 1: menus, panels and close-ups   part 2: the boards   0: everything
    Game& g = *G; const int W = 1280, H = 720; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); g.savePath[0] = 0; int count = 0; const float dt = 1 / 60.0f;
    auto clear = [&]() { memset(&g.in, 0, sizeof g.in); }; auto frame = [&](const char* n) { if (n) { snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_%s.png", g_dir, ++count, n); LOG("shot %s: %d mercury triangles, %d board, %d fx, %d ui", n, (int)g.fi.merc.size() / 3, (int)g.fi.board.size() / 3, (int)g.fi.fx.size() / 3, (int)g.fi.ui.size() / 6); } g_r.frame(g.fi); }; auto run = [&](float s) { for (int i = 0; i < (int)(s * 60); i++) { clear(); g.update(dt, W, H); } };
    if (part != 2) { run(2.6f); frame("title"); } for (int i = 0; i < NLV; i++) g.medal[i] = i % PER < 6 ? 1 + (i * 7) % 3 : 0, g.best[i] = i % PER < 6 ? levels()[i].par * 1.1f : 0; g.troph = 0x3f; if (part != 2) { g.setScreen(SC_MENU); g.loaded = -9; run(1.6f); frame("menu_cast"); g.cat = 5; g.item[5] = 3; g.loadT = 0; run(2.0f); frame("menu_warp"); g.cat = C_TROPHY; g.item[C_TROPHY] = 3; g.loadT = 0; run(1.0f); frame("menu_trophies"); g.cat = C_SET; g.loadT = 0; run(1.0f); frame("menu_settings"); } g.troph = ~0u; count = 5;
    // each board, played by the bot, caught at a telling moment
    struct Sh { int lv; float at; const char* n; }; const Sh L[] = { { findLevel("Overpass"), 5.5f, "overpass" }, { findLevel("Three Ways"), 2.6f, "three_ways" }, { findLevel("Spillway"), 5.0f, "spillway" }, { findLevel("Checkpoint"), 7.0f, "checkpoint" }, { findLevel("Permafrost"), 4.0f, "permafrost" }, { findLevel("Spiral Stair"), 6.0f, "spiral_stair" }, { findLevel("Latchkey"), 5.0f, "latchkey" }, { findLevel("Quicksilver"), 6.6f, "quicksilver" },
        { findLevel("Attraction"), 4.0f, "attraction" }, { findLevel("Pinball"), 4.0f, "pinball" }, { findLevel("Cold Shoulder"), 2.5f, "cold_shoulder" }, { findLevel("Changing Places"), 4.0f, "changing_places" }, { findLevel("Far Side"), 5.0f, "far_side" }, { findLevel("Eggshell"), 3.4f, "eggshell" }, { findLevel("Domino"), 5.0f, "domino" }, { findLevel("Rush Hour"), 4.0f, "rush_hour" }, { findLevel("Signal Box"), 5.0f, "signal_box" }, { findLevel("Meltdown"), 6.0f, "meltdown" } };
    if (part != 1) for (const Sh& s : L) { g.level = s.lv; g.loadBoard(s.lv); g.setScreen(SC_PLAY); g.fade = 0; g.th = THEMES[s.lv / PER]; g.toasts.clear(); Bot b; b.start(levels()[s.lv].bot); int n = (int)(s.at * 120); for (int i = 0; i < n; i++) { b.drive(g.sim, Sim::DT); g.sim.step(); if (i % 2 == 0) { g.events(); for (size_t k = 0; k < g.fx.size();) { Game::Fx& f = g.fx[k]; f.life -= dt; if (f.life <= 0) { g.fx[k] = g.fx.back(); g.fx.pop_back(); } else { f.p += f.v * dt; k++; } } } } g.shift = 0; g.blur = 0; g.snapCam = true; clear(); g.update(0.0001f, W, H); frame(s.n); }
    if (part == 2) return; count = 5 + (int)(sizeof L / sizeof L[0]);
    // close-ups, for checking the metal itself
    for (int k = 0; k < 3; k++) { const int lv[3] = { 0, findLevel("Cold Bridge"), findLevel("Yellow") }; static const float at[3] = { 0.9f, 1.9f, 1.75f }; g.level = lv[k]; g.loadBoard(lv[k]); g.setScreen(SC_PLAY); g.fade = 0; g.th = THEMES[lv[k] / PER]; Bot b; b.start(levels()[lv[k]].bot); for (int i = 0; i < at[k] * 120; i++) { b.drive(g.sim, Sim::DT); g.sim.step(); } g.zoom = 0.38f; g.camPitch = 0.7f; g.snapCam = true; clear(); g.setHint = 0; g.update(0.0001f, W, H); vec3 c = g.sim.comps[0].c; g.focus = V(c.x, 0, c.z); g.scene(0); g.fi.ui.clear(); frame(k == 0 ? "close_silver" : k == 1 ? "close_ice" : "close_dye"); g.zoom = 1; g.camPitch = 0.96f; g.setHint = 1; }
    g.level = findLevel("Yellow"); g.loadBoard(g.level); g.th = THEMES[1]; g.sim.time = 8.4f; g.sim.lost = 9; g.setScreen(SC_PLAY); g.troph = 0; g.finish(); run(1.0f); frame("result"); g.setScreen(SC_FAIL); g.toasts.clear(); run(0.8f); frame("fail"); g.setScreen(SC_PAUSE); run(0.8f); frame("pause");
}
// Walks the real screens with real inputs: title, menu, pause, play two boards with the stick, retry, back to the menu.
static bool runFlow() {
    Game& g = *G; const float dt = 1 / 60.0f; bool ok = true; g.savePath[0] = 0; auto step = [&](int key) { memset(&g.in, 0, sizeof g.in); if (key) g.in.hit[key] = true; g.update(dt, 1280, 720); }; auto wait = [&](float s) { for (int i = 0; i < s * 60; i++) step(0); }; auto want = [&](const char* what, bool c) { LOG("flow %s: %s", c ? "ok  " : "FAIL", what); if (!c) ok = false; };
    auto play = [&](int lv) { Bot b; b.start(levels()[lv].bot); for (int i = 0; i < 60 * 60 && g.sc == SC_PLAY; i++) { b.drive(g.sim, dt); float x = g.sim.wantX, y = g.sim.wantZ; memset(&g.in, 0, sizeof g.in); g.in.lx = clampf(x, -1, 1); g.in.ly = clampf(y, -1, 1); g.update(dt, 1280, 720); } };
    wait(1); want("starts on the title", g.sc == SC_TITLE); step(VK_RETURN); wait(0.6f); want("any key opens the menu", g.sc == SC_MENU && g.cat == 0); step(VK_RIGHT); step(VK_RETURN); wait(0.8f); want("the second world is locked at first", g.sc == SC_MENU && g.cat == 1); step(VK_LEFT); wait(0.5f); want("the menu previews the first board", g.loaded == 0); step(VK_RETURN); wait(0.6f); want("enter starts the board", g.sc == SC_PLAY && g.level == 0);
    step(VK_ESCAPE); wait(0.4f); float t0 = g.sim.time; wait(0.5f); want("escape pauses and time stops", g.sc == SC_PAUSE && g.sim.time == t0); step(VK_RETURN); wait(0.1f); want("resume", g.sc == SC_PLAY); step('R'); want("R restarts", g.sc == SC_PLAY && g.sim.time < 0.1f); play(0); want("the board can be won from the stick", g.sc == SC_RESULT && g.medal[0] > 0 && g.best[0] > 0); LOG("flow       first board took %.2f s, medal %d", g.best[0], g.medal[0]); want("trophy for the first finish", (g.troph >> TR_FIRST & 1) != 0);
    wait(0.5f); step(VK_RETURN); wait(0.6f); want("next board", g.sc == SC_PLAY && g.level == 1); for (int i = 0; i < 60 * 12 && g.sc == SC_PLAY; i++) { memset(&g.in, 0, sizeof g.in); g.in.key['A'] = true; g.in.key['S'] = true; g.update(dt, 1280, 720); } want("pouring it off the edge fails", g.sc == SC_FAIL); wait(0.5f); step(VK_RETURN); wait(0.1f); want("try again", g.sc == SC_PLAY && g.sim.lost == 0); step(VK_ESCAPE); wait(0.4f); step(VK_UP); step(VK_RETURN); wait(0.8f); want("back to the menu, same board selected", g.sc == SC_MENU && g.cat == 0 && g.item[0] == 1); step(VK_ESCAPE); wait(0.1f); want("escape returns to the title", g.sc == SC_TITLE);
    // a save from the 16 board version has to land on the same boards, and survive being saved again
    static const char* OLD[16] = { "First Pour", "Off the Rails", "Two Halves", "Overpass", "Dip", "Rinse", "Yellow", "Crossing", "Cold Bridge", "Meltwater", "Fast Color", "Cold Storage", "Counterweight", "Assembly Line", "Relay", "Quicksilver" };
    char path[600]; snprintf(path, sizeof path, "%sobj\\flow.sav", g_dir); FILE* f = fopen(path, "w"); if (f) { fprintf(f, "liquidus 1\n"); for (int i = 0; i < 16; i++) fprintf(f, "%.3f %d\n", i + 1.5f, i % 3 + 1); fprintf(f, "%u %d %d %d %d\n", 1234u, 3, 4, 7, 0); fclose(f); }
    auto same = [&](Game& s) { int hit = 0, tot = 0; for (int i = 0; i < NLV; i++) { tot += s.medal[i] > 0; for (int k = 0; k < 16; k++) if (!strcmp(OLD[k], levels()[i].name)) hit += fabsf(s.best[i] - (k + 1.5f)) < 0.01f && s.medal[i] == k % 3 + 1; } return hit == 16 && tot == 16 && s.troph == 1234u && s.setMus == 3 && s.setSfx == 4 && s.setSens == 7 && s.setHint == 0; };
    Game* a = new Game(); strcpy(a->savePath, path); a->load(); want("an old save carries over", same(*a)); a->save(); Game* b = new Game(); strcpy(b->savePath, path); b->load(); want("and saves again in the new format", same(*b)); delete a; delete b; return ok;
}
static void runTiming() {
    Game& g = *G; const int W = 1280, H = 720; auto run = [&](float s) { for (int i = 0; i < (int)(s * 60); i++) { memset(&g.in, 0, sizeof g.in); g.update(1 / 60.0f, W, H); } }; g.th = THEMES[3]; g.setHint = 0;
    LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); g.level = findLevel("Quicksilver"); g.loadBoard(g.level); g.setScreen(SC_PLAY); run(1); for (int i = 0; i < 1500; i++) g_r.frame(g.fi); vkDeviceWaitIdle(g_r.dev); /* the GPU clocks up first */ QueryPerformanceCounter(&a); for (int i = 0; i < 200; i++) g_r.frame(g.fi); vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&b); LOG("gpu: %.2f ms a frame at 720p", (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 200); QueryPerformanceCounter(&a); run(3); QueryPerformanceCounter(&b); LOG("cpu: %.2f ms a frame (biggest board)", (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 180);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; bool test = cmd && strstr(cmd, "--selftest"), shots = cmd && strstr(cmd, "--shots"); char p[600];
    if (test || shots) { g_quiet = true; CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(240000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    if (cmd && strstr(cmd, "--flow")) { g_quiet = true; snprintf(p, sizeof p, "%sobj\\flow.log", g_dir); g_log = fopen(p, "w"); static Font f; f.bake(); G = new Game(); G->init(&f, 0); return runFlow() ? 0 : 5; }
    if (test) { // the walk through the menus runs alongside, and if shots.req exists, so does the screenshot tour, in two processes
        SetCurrentDirectoryA(g_dir); HANDLE h[3] = {}; { char me2[MAX_PATH]; GetModuleFileNameA(0, me2, MAX_PATH); snprintf(p, sizeof p, "\"%s\" --flow", me2); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, p, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); h[2] = pi.hProcess; } else return 6; } bool tour = GetFileAttributesA("shots.req") != INVALID_FILE_ATTRIBUTES; char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH);
        for (int i = 0; tour && i < 2; i++) { snprintf(p, sizeof p, "\"%s\" --shots%d", me, i + 1); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, p, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); h[i] = pi.hProcess; } }
        int r = runSelftest("obj\\selftest.txt"); for (HANDLE x : h) if (x) { DWORD code = 9; WaitForSingleObject(x, INFINITE); GetExitCodeProcess(x, &code); CloseHandle(x); if (code) r = 4; }
        if (tour) { snprintf(p, sizeof p, "\"%s\" --shots3", me); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, p, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { WaitForSingleObject(pi.hProcess, INFINITE); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); } } return r;   // timing runs last, alone, or the numbers mean nothing
    }
    int part = shots ? atoi(strstr(cmd, "--shots") + 7) : 0;
    if (shots) snprintf(p, sizeof p, "%sobj\\shots%d.log", g_dir, part); else snprintf(p, sizeof p, "%smercury.log", g_dir); g_log = fopen(p, "w"); SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; G = new Game();
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "liquidus"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 3 / 4, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "liquidus", "LIQUIDUS", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    if (!shots) { RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); }
    g_r.init(g_wnd, hi); G->init(&g_r.font, shots ? 0 : &g_a); if (shots) { if (part == 3) runTiming(); else runShots(part); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    snprintf(G->savePath, sizeof G->savePath, "%smercury.sav", g_dir); G->load(); g_a.volMus = G->setMus * 0.1f; g_a.volSfx = G->setSfx * 0.1f; g_a.init(); g_rng = (u32)GetTickCount() | 1; ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd);
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        RECT c; GetClientRect(g_wnd, &c); int W = tmax(1L, c.right), H = tmax(1L, c.bottom); readPad(dt); G->update(dt, W, H); capture(!G->cursor && g_focus); if (G->wantFull) { G->wantFull = false; setFull(!G->isFull); }
        if (G->in.hit[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\shot_%u.png", g_dir, (unsigned)GetTickCount()); }
        Input& in = G->in; memset(in.hit, 0, sizeof in.hit); in.lhit = in.moved = false; in.mdx = in.mdy = 0; in.wheel = 0; g_r.frame(G->fi);
    }
    G->save(); capture(false); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
