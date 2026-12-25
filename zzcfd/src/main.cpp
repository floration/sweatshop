// AJAR - a voxel horror puzzle game about doors. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"
#include "selftest.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "AJAR", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Game g_g; static bool g_quit = false, g_focus = true, g_full = false, g_cap = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH]; static float g_mx = 0, g_my = 0;
enum Mode { M_TITLE, M_PLAY, M_PAUSE }; static int g_mode = M_TITLE, g_sel = 0; static bool g_haveSave = false; static float g_vol = 0.8f, g_sens = 1.0f;

static void capture(bool on) {
    if (on == g_cap) return; g_cap = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
}
static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_full = on; g_r.dirty = true; if (g_cap) { capture(false); capture(true); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    Input& in = g_g.in;
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; if (g_cap) { capture(false); capture(true); } return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(in.key, 0, sizeof in.key); if (g_mode == M_PLAY && !g_g.ending) { g_mode = M_PAUSE; g_sel = 0; } } return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_cap) { in.mdx += (float)r.data.mouse.lLastX; in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; if (!(lp & (1 << 30))) in.hit[k] = true; in.key[k] = true; if ((k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000) && !(lp & (1 << 30))) || (k == VK_F11 && !(lp & (1 << 30)))) { setFull(!g_full); in.hit[k] = false; } if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lhit = true; return 0;
    case WM_RBUTTONDOWN: in.rhit = true; return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_mx = (float)(short)LOWORD(lp); g_my = (float)(short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

// ---- title and pause
static void titleScene() { Game& g = g_g; int e = g.s.endings; g.fresh(); g.s.endings = e; g.room = R_HH; g.pos = g.w.at(R_HH, 2.5f, 1, 8.7f); g.yaw = 0; g.pitch = -0.03f; g.fade = 0; g.lantern = true; g.w.doors[D_HH_F].open = 0.34f; g.w.doors[D_HH_F].want = false; }
static int menu(const std::vector<std::string>& it, float x, float y, int S, bool center) {
    Game& g = g_g; Input& in = g.in; int n = (int)it.size(), pick = -1; if (in.hit[VK_DOWN] || in.hit['S']) { g_sel = (g_sel + 1) % n; g_a.ui(S_UI, 0.3f); } if (in.hit[VK_UP] || in.hit['W']) { g_sel = (g_sel + n - 1) % n; g_a.ui(S_UI, 0.3f); } static float lx = 0, ly = 0; bool mv = lx != g_mx || ly != g_my; lx = g_mx; ly = g_my;
    for (int i = 0; i < n; i++) { float ts = S * 1.0f, w = jambWidth(it[i].c_str()) * ts, h = 9 * ts, X = floorf(center ? x - w / 2 : x), Y = y + i * 19 * S; bool over = g_mx >= X - 8 * S && g_mx <= X + w + 8 * S && g_my >= Y - 5 * S && g_my <= Y + h + 5 * S; if (over && mv) g_sel = i; if (over && in.lhit) pick = i; bool s = g_sel == i; if (s) g.rect(X - 9 * S, Y - S, 3.0f * S, h + 2 * S, 0xff4a86d8); g.text(X, Y, ts, it[i].c_str(), s ? 0xffe4ecf4 : 0xff808c94); }
    if (g_sel >= n) g_sel = n - 1; if (in.hit[VK_RETURN] || in.hit['E'] || in.hit[VK_SPACE]) pick = g_sel; return pick;
}
static void bigTitle(int W, int H) {
    Game& g = g_g; int S = tmax(1, (int)(H / 360 + 0.35f)); float ts = 9.0f * S, x = 34.0f * S, y = 40.0f * S; const char* t = "AJAR"; g.text(x + S * 3, y + S * 3, ts, t, 0xa0000000, 9999, false); g.text(x, y, ts, t, 0xffc8d4dc, 9999, false);
    float w = jambWidth(t) * ts; g.rect(x + w + 10 * S, y, 1.0f * S, 9 * ts, 0xff60a8f0); g.rect(x + w + 11 * S, y, 3.0f * S, 9 * ts, 0x3060a8f0); g.rect(x + w + 14 * S, y, 6.0f * S, 9 * ts, 0x1460a8f0); (void)W;
}
static void slider(char* b, size_t n, const char* name, float v, float mx) { char bar[12]; int k = (int)(v / mx * 10 + 0.5f); for (int i = 0; i < 10; i++) bar[i] = i < k ? '/' : '-'; bar[10] = 0; snprintf(b, n, "%s  %s", name, bar); }
static void cfgPath(char* o, size_t n) { snprintf(o, n, "%szzcfd_settings.sav", g_dir); }
static void saveCfg() { char p[600]; cfgPath(p, sizeof p); FILE* f = fopen(p, "w"); if (f) { fprintf(f, "%f %f", g_vol, g_sens); fclose(f); } }
static void loadCfg() { char p[600]; cfgPath(p, sizeof p); FILE* f = fopen(p, "r"); if (f) { float a, b; if (fscanf(f, "%f %f", &a, &b) == 2) { g_vol = clampf(a, 0, 1); g_sens = clampf(b, 0.2f, 2); } fclose(f); } }
static void toTitle() { capture(false); g_mode = M_TITLE; g_sel = 0; int e = g_g.s.endings; g_haveSave = g_g.load(); if (g_haveSave) e = g_g.s.endings; g_g.s.endings = e; titleScene(); }

static void tick(float dt, int W, int H) {
    Game& g = g_g; Input& in = g.in; g_a.vol = g_vol; g.sens = g_sens; int S = tmax(1, (int)(H / 360 + 0.35f));
    if (g_mode == M_PLAY) {
        if (g.ending && g.endT > 7 && (in.hit['E'] || in.hit[VK_RETURN] || in.hit[VK_ESCAPE] || in.lhit)) { toTitle(); memset(in.hit, 0, sizeof in.hit); in.lhit = false; g.draw(W, H, false); return; }
        if (in.hit[VK_ESCAPE] && g.noteOpen < 0 && !g.ending) { g_mode = M_PAUSE; g_sel = 0; capture(false); in.hit[VK_ESCAPE] = false; } else { if (g_focus) { if (!g_cap) { capture(true); in.mdx = in.mdy = 0; } } g.update(dt); }
    }
    if (g_mode == M_TITLE) { g.time += dt; g.w.doors[D_HH_F].open = 0.30f + 0.06f * sinf(g.time * 0.5f); g.yaw = 0.05f * sinf(g.time * 0.21f); g.pitch = -0.02f + 0.02f * sinf(g.time * 0.33f); g_a.draft = 0.35f; g_a.root = 38; g_a.fear = 0; }
    g.draw(W, H, g_mode != M_TITLE);
    if (g_mode == M_PLAY) { g.hud(); return; }
    if (g_mode == M_TITLE) {
        g.rect(0, 0, (float)W, (float)H, 0x50000000); bigTitle(W, H); std::vector<std::string> it; if (g_haveSave) it.push_back("CONTINUE"); it.push_back("NEW GAME"); it.push_back("QUIT"); int p = menu(it, 44.0f * S, H - 40.0f * S - it.size() * 19.0f * S, S, false); g.text(44.0f * S, H - 26.0f * S, (float)S, "WASD move   mouse look   E use   F lantern   TAB think", 0xff687078);
        if (p >= 0) { g_a.ui(S_CLOSE, 0.6f); std::string c = it[p]; if (c == "QUIT") g_quit = true; else { if (c == "NEW GAME" || !g.load()) { g.fresh(); g.save(); g.say("You wake up. Something in the house is open.", 6); } g_mode = M_PLAY; in.mdx = in.mdy = 0; } }
    } else {
        g.hud(); g.rect(0, 0, (float)W, (float)H, 0xb0000000); g.textC(W * 0.5f, H * 0.14f, S * 2.0f, "HOLD THE DOOR", 0xffd2dce4); char v[64], m[64], l[64]; slider(v, sizeof v, "VOLUME", g_vol, 1); slider(m, sizeof m, "MOUSE", g_sens, 2); int n = 0; for (int i = 0; i < 5; i++) n += g.s.letters >> i & 1; std::vector<std::string> it = { "GO BACK IN", v, m, g_full ? "WINDOWED" : "FULLSCREEN", "SAVE AND LEAVE" };
        int dir = in.hit[VK_LEFT] || in.hit['A'] ? -1 : in.hit[VK_RIGHT] || in.hit['D'] ? 1 : 0; int p = menu(it, W * 0.5f, H * 0.30f, S, true); if (in.rhit && (g_sel == 1 || g_sel == 2)) dir = -1; else if ((p == 1 || p == 2) && !dir) dir = 1; if (dir && g_sel == 1) { g_vol = clampf(g_vol + dir * 0.1f, 0, 1); saveCfg(); } if (dir && g_sel == 2) { g_sens = clampf(g_sens + dir * 0.2f, 0.2f, 2); saveCfg(); }
        char f[8] = "-----"; for (int i = 0; i < 5; i++) if (g.s.letters >> i & 1) f[i] = CODE[i]; snprintf(l, sizeof l, "letters found: %d of 5   %c %c %c %c %c", n, f[0], f[1], f[2], f[3], f[4]); g.textC(W * 0.5f, H * 0.66f, (float)S, l, 0xff8090a0); g.wrap(W * 0.5f - 220 * S, H * 0.74f, (float)S, 440.0f * S, g.thought(), 0xff98c0d8, true, true); g.textC(W * 0.5f, H - 24.0f * S, (float)S, "WASD move  SHIFT run  SPACE jump  E use  R take knob  Q next knob  F lantern  TAB think", 0xff687078);
        if (p == 0 || in.hit[VK_ESCAPE]) { g_mode = M_PLAY; in.mdx = in.mdy = 0; } if (p == 3) setFull(!g_full); if (p == 4) toTitle();
    }
}

// ---- --shots: a fixed tour rendered into shots\ with no window on screen
static void runShots() {
    Game& g = g_g; const int W = 1280, H = 720; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); g.savePath[0] = 0; int count = 0;
    auto snap = [&](const char* n, bool hud = true) { g.fade = 0; for (auto& q : g.sh) { vec3 to = g.pos - q.p; q.yaw = atan2f(to.x, -to.z); } g.draw(W, H, true); if (hud) g.hud(); g_r.frame(g.w, g.fi); g.draw(W, H, true); if (hud) g.hud(); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_%s.png", g_dir, ++count, n); g_r.frame(g.w, g.fi); LOG("shot %s: %d views, %d commands, %d vertices", n, (int)g.fi.views.size(), (int)g.fi.cmds.size(), (int)g.fi.dyn.size()); };
    auto at = [&](int r, float x, float y, float z, float yaw, float pitch) { g.room = r; g.pos = g.w.at(r, x, y, z); g.yaw = yaw * PI / 180; g.pitch = pitch * PI / 180; g.fear = 0; g.fade = 0; g.nameT = 0; g.msgT = 0; g.thoughtT = 0; g.lampF = g.lantern ? 1.0f : 0.0f; g.bob = 0; g.landT = 0; g.stepLift = 0; g.roomShades(); g.pickAct(); }; auto open = [&](int k, float o) { g.w.doors[g.w.doors[k].own].open = o; g.w.doors[g.w.doors[k].own].want = o > 0.5f; };
    g.time = 3; g_haveSave = true; titleScene(); g_mode = M_TITLE; memset(&g.in, 0, sizeof g.in); tick(0.01f, W, H); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_title.png", g_dir, ++count); g_r.frame(g.w, g.fi); g_mode = M_PLAY;
    g.fresh(); at(R_BED, 6.8f, 1, 5.3f, -48, -14); snap("bedroom"); g.lantern = false; at(R_BED, 5.0f, 1, 3.5f, -80, 2); snap("bedroom_dark"); g.lantern = true;
    at(R_HH, 2.5f, 1, 6.2f, 0, -5); open(D_HH_F, 1); snap("house_loop"); open(D_HH_F, 0); at(R_HH, 3.4f, 1, 5.6f, 205, -8); snap("hall_black_door"); at(R_KIT, 7.4f, 1, 5.6f, -40, -18); snap("kitchen");
    g.s.knob[0] = 0; g.s.land = true; g.relink(); at(R_HH, 3.3f, 1, 7.5f, 270, -4); open(D_HH_S, 1); snap("doorway_to_landing"); open(D_HH_S, 0); at(R_LAND, 28.5f, 31, 33.6f, 0, 2); snap("landing"); at(R_LAND, 31, 31, 24, 142, -14); snap("landing_back"); at(R_LAND, 34.2f, 31, 34.2f, 135, -52); snap("over_the_edge"); at(R_LAND, 36.2f, 23, 37.5f, 90, 8); snap("code_door");
    at(R_LOOP, 2.4f, 1, 5.5f, 90, -3); g.s.count = 2; snap("long_hall"); g.anom = 8; g.setLoop(); at(R_LOOP, 7.6f, 1, 5.8f, 55, -3); snap("long_hall_changed"); g.anom = 4; g.setLoop(); at(R_LOOP, 2.4f, 1, 5.5f, 90, -3); snap("long_hall_red"); g.anom = 11; g.setLoop(); at(R_LOOP, 12, 1, 5.5f, 90, 0); g.sh[1].unseen = 0; snap("long_hall_it"); g.anom = 0; g.s.hall = true; g.setLoop();
    at(R_NARROW, 7.5f, 1, 2.5f, 90, 0); g.sh[1].p.x -= 2; g.sh[1].seen = 1; g.sh[1].unseen = 0; g.fear = 0.6f; snap("narrow"); at(R_NARROW, 20.5f, 1, 2.5f, 90, -10); g.sh[1].on = false; snap("narrow_end");
    at(R_G1, 2.5f, 15, 5.5f, 82, -14); snap("gallery_lit"); g.lantern = false; at(R_G1, 2.5f, 15, 5.5f, 82, -14); snap("gallery_dark"); g.lantern = true; { int z = 0; while (g.w.g2[z][0] != 'D') z++; at(R_G2, 1.5f, 1, z + 0.5f, 90, -8); snap("maze"); } for (int k = 0; k < 169; k++) if (g.w.g2[k / 13][k % 13] == 'c') { int x = k % 13, z = k / 13, dd = 0; for (int i = 0; i < 4; i++) { vec3 n = dirN(i); char c = g.w.g2[z + (int)n.z][x + (int)n.x]; if (c == '.') dd = i; } at(R_G2, x + 0.5f, 1, z + 0.5f, dd * 90.0f, -12); snap("maze_candle"); break; }
    at(R_G3, 2.5f, 15, 4.5f, 88, -16); snap("drop");
    g.s.bits = 5; g.w.setGates(5); g.w.redo(R_MAZE); at(R_DOLL, 2.6f, 1, 8.8f, 40, -26); snap("dollhouse"); at(R_MAZE, 2.5f, 1, 7.4f, 20, -4); snap("inside_it"); { int n = g.w.dollGoal; at(R_MAZE, n % 3 * 4 + 2.7f, 1, n / 3 * 4 + 3.3f, -5, -20); snap("tiny_house"); } at(R_EYE, 1.6f, 1, 3.6f, 84, 4); snap("small");
    g.s.cellar = true; at(R_CELLAR, 3.5f, 6.5f, 6.5f, 90, -24); snap("cellar"); at(R_CELLAR, 18.5f, 1, 6.5f, 90, 2); g.sh[1].p.x -= 0.6f; g.sh[1].seen = 1; g.sh[1].unseen = 0; g.fear = 0.5f; snap("cellar_it"); g.sh[1].p = g.pos + V(1.5f, 0, 0); g.fear = 1; g.takenT = 1.2f; g.caughtBy = 1; snap("taken"); g.takenT = -1;
    g.setUnder(); at(R_UNDER, 48.5f, 7, 46.5f, 20, 4); snap("under"); at(R_UNDER, 50.0f, 7, 20.5f, -12, 6); snap("under_house"); { const Door& a = g.w.doors[D_U0 + g.ajarU]; vec3 p = a.c + dirN(a.dir) * 3.2f - g.w.at(R_UNDER, 0, 0, 0) + dirN(a.dir + 1) * 1.0f; at(R_UNDER, p.x, 7, p.z, a.dir * 90 + 180.0f - 14, -4); snap("under_ajar"); } at(R_UNHOUSE, 2.5f, 1, 2.2f, 180, -4); snap("other_hall");
    at(R_L1, 2.5f, 15, 3, 90, -12); snap("last_hall"); at(R_L2, 3, 1, 2.5f, 90, -2); g.fear = 0.4f; snap("your_hall"); at(R_FBED, 7.2f, 1, 4.9f, -55, -16); snap("last_bedroom"); at(R_FIRST, 7.5f, 6.2f, 25.5f, 75, 2); snap("outside", false); at(R_FIRST, 14.5f, 8, 24, 262, -3); snap("outside_back", false);
    g.fresh(); at(R_BED, 6, 1, 4, 0, 0); g.noteOpen = 0; snap("note"); g.noteOpen = -1; g_mode = M_PAUSE; g_sel = 1; memset(&g.in, 0, sizeof g.in); g.s.letters = 5; tick(0.01f, W, H); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_pause.png", g_dir, ++count); g_r.frame(g.w, g.fi); g.ending = 2; g.endT = 9; g.fade = 1; g.draw(W, H, false); g.hud(); g.fi.fade = 1; snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_ending.png", g_dir, ++count); g_r.frame(g.w, g.fi); g.ending = 0;
    LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); struct T { const char* n; int r; float x, y, z, yaw; } ts[3] = { { "house loop", R_HH, 2.5f, 1, 6.2f, 0 }, { "long hall", R_LOOP, 2.4f, 1, 5.5f, 90 }, { "the under", R_UNDER, 48.5f, 7, 46.5f, 20 } }; for (auto& t : ts) { at(t.r, t.x, t.y, t.z, t.yaw, 0); open(D_HH_F, 1); vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&a); for (int i = 0; i < 200; i++) { g.draw(W, H); g_r.frame(g.w, g.fi); } vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&b); LOG("speed, %s: %.2f ms a frame", t.n, (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 200); }
}

// --selftest runs its independent parts as separate processes side by side (and the screenshot tour with them, if shots.req asks for it)
static int testParent() {
    char me[MAX_PATH], p[600]; GetModuleFileNameA(0, me, MAX_PATH); HANDLE h[TEST_PARTS + 2] = {}; int bad = 0; snprintf(p, sizeof p, "%sshots.req", g_dir); bool tour = GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
    for (int i = 1; i <= TEST_PARTS + (tour ? 1 : 0); i++) { char c[MAX_PATH + 32]; if (i > TEST_PARTS) snprintf(c, sizeof c, "\"%s\" --shots", me); else snprintf(c, sizeof c, "\"%s\" --selftest%d", me, i); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, c, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); h[i] = pi.hProcess; } }
    snprintf(p, sizeof p, "%sobj\\selftest.txt", g_dir); FILE* out = fopen(p, "w"); if (!out) return 2;
    for (int i = 1; i <= TEST_PARTS + (tour ? 1 : 0); i++) { DWORD code = 99; if (h[i]) { WaitForSingleObject(h[i], INFINITE); GetExitCodeProcess(h[i], &code); CloseHandle(h[i]); } if (code) bad++; if (i > TEST_PARTS) { if (code) fprintf(out, "screenshot tour failed (%u)\n", (unsigned)code); continue; } if (code) fprintf(out, "part %d FAILED (%u)\n", i, (unsigned)code); snprintf(p, sizeof p, "%sobj\\selftest%d.txt", g_dir, i); FILE* f = fopen(p, "r"); char b[1024]; if (f) { while (fgets(b, sizeof b, f)) fputs(b, out); fclose(f); } }
    fprintf(out, bad ? "%d PARTS FAILED\n" : "SELFTEST OK\n", bad); fclose(out); return bad ? 1 : 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; bool test = cmd && strstr(cmd, "--selftest"), shots = cmd && strstr(cmd, "--shots"); char p[600];
    int part = test ? atoi(strstr(cmd, "--selftest") + 10) : 0; if (test && !part) return testParent();
    if (test || shots) { g_quiet = true; snprintf(p, sizeof p, "%sobj\\%s%d.log", g_dir, test ? "selftest" : "shots", part); g_log = fopen(p, "w"); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(240000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); } else { snprintf(p, sizeof p, "%szzcfd.log", g_dir); g_log = fopen(p, "w"); }
    if (test) { g_g.init(0); snprintf(p, sizeof p, "%sobj\\selftest%d.txt", g_dir, part); ExitProcess(runSelftest(g_g, p, part)); }
    SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "ajar"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), ww = sw * 3 / 4, wh = sh * 3 / 4; RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "ajar", "AJAR", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    if (!shots) { RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); }
    g_g.init(shots ? 0 : &g_a); g_r.init(g_wnd, hi); if (shots) { runShots(); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    loadCfg(); g_a.vol = g_vol; g_a.init(); g_rng = (u32)GetTickCount() | 1; ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); snprintf(g_g.savePath, sizeof g_g.savePath, "%szzcfd.sav", g_dir); toTitle();
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        RECT c; GetClientRect(g_wnd, &c); int W = tmax(1L, c.right), H = tmax(1L, c.bottom); tick(dt, W, H); keepPointer(g_wnd, g_cap); if (g_g.in.hit[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\shot_%u.png", g_dir, (unsigned)GetTickCount()); }
        Input& in = g_g.in; memset(in.hit, 0, sizeof in.hit); in.lhit = in.rhit = false; in.mdx = in.mdy = 0; in.wheel = 0; g_r.frame(g_g.w, g_g.fi);
    }
    if (g_mode != M_TITLE && !g_g.ending) g_g.save(); capture(false); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
