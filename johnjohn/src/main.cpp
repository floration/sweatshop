// JOHNJOHN: MEATWORLD - a first-person open world made of meat. Chew it, craft it, grow creatures that work it for you.
// Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "JOHNJOHN", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Input g_in; static Game* g_game = 0; static bool g_quit = false, g_focus = true, g_fullscreen = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp };

static void capture(bool on) {
    if (on == g_in.captured) return; g_in.captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
static void setFullscreen(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_fullscreen = on; g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); } return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false; } return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_in.captured) { g_in.mdx += (float)r.data.mouse.lLastX; g_in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        int k = (int)wp & 255; if (!(lp & (1 << 30))) g_in.pressed[k] = true; g_in.key[k] = true;
        if (k == VK_ESCAPE) { if (g_game && g_game->craftOpen) g_game->craftOpen = false; else capture(false); }
        if (k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) setFullscreen(!g_fullscreen);
        if (k == VK_F11) setFullscreen(!g_fullscreen);
        if (m == WM_SYSKEYDOWN && k != VK_F4) return 0;
        break; }
    case WM_KEYUP: case WM_SYSKEYUP: g_in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: if (!g_in.captured && !(g_game && g_game->craftOpen)) { capture(true); return 0; } g_in.lmb = true; g_in.lmbHit = true; return 0;
    case WM_LBUTTONUP: g_in.lmb = false; return 0;
    case WM_RBUTTONDOWN: g_in.rmb = true; g_in.rmbHit = true; return 0;
    case WM_RBUTTONUP: g_in.rmb = false; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_in.mx = (float)(short)LOWORD(lp); g_in.my = (float)(short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

static char g_dir[MAX_PATH];
static void renderNow(const char* shotName) {
    RECT cr; GetClientRect(g_wnd, &cr); float W = (float)tmax(1L, cr.right), H = (float)tmax(1L, cr.bottom);
    Cam c; c.pos = g_game->eye(); c.pos.y += sinf(g_game->bob) * 0.04f; c.f = dirFrom(g_game->yaw, g_game->pitch); c.r = norm(V(cosf(g_game->yaw), 0, sinf(g_game->yaw))); c.u = cross(c.r, c.f);
    c.ty = tanf(72.0f * PI / 360.0f); c.tx = c.ty * W / H; c.zn = 0.05f; c.zf = 400;
    g_game->draw(c); g_game->hud(W, H);
    if (shotName) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%s", g_dir, shotName); }
    g_r.frame(c, g_game->time, g_game->pulse, g_game->won ? 1.0f : 0.0f, g_game->drawList, g_game->dyn, g_game->dynLiq, g_game->ui);
}
static void pump() { MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } }
static void sim(float secs, int every) { int n = (int)(secs * 30); for (int i = 0; i < n; i++) { pump(); g_game->update(1.0f / 30); if (i % every == 0 || i == n - 1) renderNow(0); g_in.endFrame(); } }
static void lookAt(vec3 target) { vec3 d = target - g_game->eye(); g_game->yaw = atan2f(d.x, -d.z); g_game->pitch = asinf(clampf(d.y / tmax(len(d), 1e-4f), -1, 1)); }
static void teleport(vec3 p, bool fly) { Game& g = *g_game; g.pos = p; g.vel = V(0, 0, 0); g.fly = fly; g.streamChunks(true); g.unstick(); g.toasts.clear(); }

// --shots: a fixed tour of the world rendered into shots\*.png, then quit. Nothing is saved.
static void runShots() {
    Game& g = *g_game; World& w = g.w; vec3 S = g.pos; int sx = ifloor(S.x), sz = ifloor(S.z);
    g_in.captured = true; g_in.mx = g_in.my = -1000;
    // 1: the land from above
    g.yaw = 0.35f; g.pitch = -0.30f; teleport(S + V(0, 20, 16), true); sim(0.6f, 6); renderNow("1_world.png");
    // 2: an eye in the ground, from up close
    { int best = -1; vec3 eyeB = S; for (int r = 2; r < 60 && best < 0; r++) for (int dz = -r; dz <= r && best < 0; dz++) for (int dx = -r; dx <= r; dx++) { if (abs(dx) != r && abs(dz) != r) continue; int x = sx + dx, z = sz + dz; int y = w.topSolid(x, z, true); if (y > 0 && w.get(x, y, z) == EYE) { best = 1; eyeB = V(x + 0.5f, y + 0.5f, z + 0.5f); break; } }
      vec3 p = eyeB + V(2.6f, 0, 1.6f); p.y = g.groundAt(p.x, p.z, CH - 3); teleport(p, true); g.pos.y += 0.3f; lookAt(eyeB); g.streamChunks(true); sim(0.5f, 5); renderNow("2_eye.png"); }
    // 3: a ribcage
    { int rx0 = ifloor(S.x / 112.0f), rz0 = ifloor(S.z / 112.0f); RibCage best = {}; float bd = 1e9f;
      for (int rz = rz0 - 4; rz <= rz0 + 4; rz++) for (int rx = rx0 - 4; rx <= rx0 + 4; rx++) { RibCage rc = ribcageFor(rx, rz); if (!rc.on) continue; float d = fabsf((float)rc.x0 - S.x) + fabsf((float)rc.z0 - S.z); if (d < bd) { bd = d; best = rc; } }
      if (best.on) { vec3 a = V((float)best.x0, (float)best.base + best.rad * 0.6f, (float)best.z0), dir = best.alongX ? V(1, 0, 0) : V(0, 0, 1), side = best.alongX ? V(0, 0, 1) : V(1, 0, 0);
          vec3 p = a - dir * 9.0f + side * 5.0f + V(0, 1.5f, 0.0f); teleport(p, true); lookAt(a + dir * (best.len * 0.5f) + V(0, -2, 0)); g.streamChunks(true); sim(0.5f, 5); renderNow("3_ribcage.png"); } }
    // 4: a working farm: gnawer pit, hauler, brooder, digester around a bladder
    { teleport(S, false); sim(0.5f, 15);
      int bx = sx - 1, bz = sz - 4; int by = (int)g.groundAt(bx + 0.5f, bz + 0.5f, CH - 3); w.set(bx, by, bz, BLADDER); Bladder nb = {}; nb.x = bx; nb.y = by; nb.z = bz; nb.c[FLESH] = 14; nb.c[SKIN] = 6; g.bladders.push_back(nb);
      g.spawnCreature(C_GNAWER, sx, sz - 10, MUSCLE); g.spawnCreature(C_GNAWER, sx + 4, sz - 12, MUSCLE); g.spawnCreature(C_HAULER, sx - 3, sz - 6, BONE);
      g.spawnCreature(C_BROODER, sx + 4, sz - 4, FAT); g.spawnCreature(C_DIGESTER, sx + 1, sz - 3, STOMACH);
      int give[][2] = { {HEART, 3}, {MUSCLE, 7}, {BONE, 12}, {FLESH, 31}, {FAT, 9}, {SKIN, 14}, {BLADDER, 2}, {BONEBRICK, 16}, {MARROW, 4}, {BLOOD, 11}, {TEETH, 3}, {EYE, 2}, {I_ICHOR, 5}, {HAIR, 6}, {GRISTLE, 4} };
      for (auto& k : give) g.inv[k[0]] = k[1]; g.selType = HEART;
      sim(30.0f, 20);
      teleport(S + V(1.5f, 3.2f, 5.0f), true); lookAt(V(sx + 1.0f, S.y - 1.0f, sz - 7.0f)); g.toasts.clear(); sim(0.4f, 4); renderNow("4_farm.png");
      // 5: closer on the creatures
      Creature* gn = 0; for (auto& c : g.cr) if (c.type == C_HAULER) gn = &c;
      if (gn) { vec3 t = gn->p; teleport(t + V(2.2f, 0.6f, 2.4f), true); lookAt(t + V(0, 0.9f, 0)); sim(0.2f, 3); renderNow("5_creatures.png"); }
      // 6: fleshcraft
      g.craftOpen = true; sim(0.1f, 3); renderNow("6_craft.png"); g.craftOpen = false; }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) s[1] = 0; char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%sjohnjohn.log", exe); g_log = fopen(lp, "w");
    SetProcessDPIAware(); timeBeginPeriod(1);
    bool fresh = cmd && strstr(cmd, "-new"); bool shots = cmd && strstr(cmd, "--shots"); strcpy(g_dir, exe);
    if (shots) { g_quiet = true; CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(240000); LOG("shots: watchdog timeout"); ExitProcess(2); return 0; }, 0, 0, 0); }
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "johnjohn"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN); int ww = sw * 3 / 4, wh = sh * 3 / 4; if (shots) { ww = 1280; wh = 720; } RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "johnjohn", "JOHNJOHN: MEATWORLD", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd);
    g_r.init(g_wnd, hi); g_a.init();
    { // a loading frame while the first chunks grow
        std::vector<UiV> ui; std::vector<VV> none; std::vector<Chunk*> nc; Cam c = {}; c.pos = V(0, 50, 0); c.r = V(1, 0, 0); c.u = V(0, 1, 0); c.f = V(0, 0, -1); c.tx = 1; c.ty = 0.6f; c.zn = 0.05f; c.zf = 400;
        g_r.frame(c, 0, 0, 0, nc, none, none, ui);
    }
    g_game = new Game(); g_game->init(&g_r, &g_a, &g_in, fresh, shots ? 20261212u : 0u);
    if (shots) { g_a.shutdown(); runShots(); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart); t0 = t1; dt = clampf(dt, 0.0001f, 0.05f);
        if (g_game->craftOpen && g_in.captured) capture(false);
        static bool wasOpen = false; if (wasOpen && !g_game->craftOpen && g_focus) capture(true);
        g_game->update(dt); wasOpen = g_game->craftOpen;
        RECT cr; GetClientRect(g_wnd, &cr); float W = (float)tmax(1L, cr.right), H = (float)tmax(1L, cr.bottom);
        Cam c; c.pos = g_game->eye(); c.pos.y += sinf(g_game->bob) * 0.04f; vec3 fw = dirFrom(g_game->yaw, g_game->pitch); c.f = fw; c.r = norm(V(cosf(g_game->yaw), 0, sinf(g_game->yaw))); c.u = cross(c.r, c.f);
        c.ty = tanf(72.0f * PI / 360.0f); c.tx = c.ty * W / H; c.zn = 0.05f; c.zf = 400;
        g_game->draw(c); g_game->hud(W, H);
        if (g_in.pressed[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\shot_%u.png", g_dir, (unsigned)GetTickCount()); g_game->toast(0xffc0ffc0, "Screenshot saved to shots\\"); }
        g_in.endFrame();
        if (IsIconic(g_wnd)) { Sleep(20); continue; }
        g_r.frame(c, g_game->time, g_game->pulse, g_game->won ? 1.0f : 0.0f, g_game->drawList, g_game->dyn, g_game->dynLiq, g_game->ui);
    }
    g_game->save(); capture(false); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1);
    return 0;
}
