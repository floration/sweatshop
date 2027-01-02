// 55 GALLONS - ten drums, everything mixed up. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"
#include "bot.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false, g_capture = false, g_focus = false; static std::mutex g_lm;
void logf_(const char* f, ...) { char b[4096]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); std::lock_guard<std::mutex> l(g_lm); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); ClipCursor(0); if (!g_quiet) MessageBoxA(g_wnd, b, "55 GALLONS", MB_ICONERROR | MB_OK); ExitProcess(1); }
static Renderer g_r; static Audio g_a; static Game* G; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];

// ---- the mouse belongs to the game while it is hidden, and to nobody else's window
static void holdCapture() {
    if (!g_capture || !g_focus) return; RECT rc, now, on; GetClientRect(g_wnd, &rc); POINT a = { rc.left, rc.top }, b = { rc.right, rc.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); if (b.x <= a.x || b.y <= a.y) return;
    const RECT r = { a.x, a.y, b.x, b.y }, desk = { GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN) };
    if (!IntersectRect(&on, &r, &desk)) return; const LONG x = (on.left + on.right) / 2, y = (on.top + on.bottom) / 2; const RECT want = { x, y, x + 2, y + 2 }; if (!GetClipCursor(&now) || !EqualRect(&now, &want)) ClipCursor(&want); POINT p; if (GetCursorPos(&p) && (labs(p.x - x) > 4 || labs(p.y - y) > 4)) SetCursorPos(x, y);
}
static void applyCapture() { if (g_capture && g_focus) { while (ShowCursor(FALSE) >= 0) {} SetCursor(0); holdCapture(); } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } }
static void setCapture(bool on) { if (on != g_capture) { g_capture = on; applyCapture(); } }
static void checkFocus() { const bool f = GetForegroundWindow() == g_wnd; if (f == g_focus) return; g_focus = f; if (!f) { memset(G->in.key, 0, sizeof G->in.key); G->in.ld = G->in.rd = false; if (G->capture()) G->paused = true; } applyCapture(); }

static void setFull(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    G->isFull = on; g_r.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (!G) return DefWindowProcA(h, m, wp, lp); Input& in = G->in;
    switch (m) {
    case WM_CLOSE: G->quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize.x = 960; ((MINMAXINFO*)lp)->ptMinTrackSize.y = 580; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0, alt = k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000); if (!rep) in.hit[k] = true; in.key[k] = true; if ((alt || k == VK_F11) && !rep) { setFull(!G->isFull); in.hit[k] = false; } if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lh = in.ld = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: in.ld = false; if (!in.rd) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: in.rh = in.rd = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: in.rd = false; if (!in.ld) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.f; return 0;
    case WM_MOUSEMOVE: in.mx = (float)(short)LOWORD(lp); in.my = (float)(short)HIWORD(lp); return 0;
    case WM_INPUT: { RAWINPUT ri; UINT sz = sizeof ri; if (g_capture && g_focus && GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { in.rx += (float)ri.data.mouse.lLastX; in.ry += (float)ri.data.mouse.lLastY; } break; }
    }
    return DefWindowProcA(h, m, wp, lp);
}

static int runBake() { makeKinds(); std::vector<Pile> p(DRUMS); Crew c; c.start(9); c.run(DRUMS, [&](int i) { p[i] = bakePile(i); }); char f[MAX_PATH + 32]; snprintf(f, sizeof f, "%sdata\\piles.bin", g_dir); savePiles(f, p); for (Pile& q : p) if (q.p.size() < 50 || !std::isfinite(q.top)) return 4; return 0; }

// ---- --selftest: no window, no graphics card. A bot works the tables with the same mouse and keys as a player.
static int runTest() {
    int bad = 0; auto want = [&](const std::string& w, bool c) { LOG("test %s: %s", c ? "ok  " : "FAIL", w.c_str()); bad += !c; }; g_r.font.bake(); want("every sound can be heard", g_a.check()); Game& g = *G; g.dry = true; makeKinds(); g_r.mdl.build(g_r.font); int empty = 0; for (int m = 0; m < M_N; m++) { if (g_r.mdl.m[m].on == 0) { empty++; LOG("   mesh %d is empty", m); } if (m < ME_ITEMS) LOG("   mesh %2d: %5d triangles, %4d simple", m, g_r.mdl.m[m].on / 3, g_r.mdl.m[m].ln / 3); } want("every model has something in it", !empty);
    g.init(&g_r, 0); Bot b(g); auto whole = [&](int i) { Station& s = g.s[i]; int n[9] = {}; for (int k = 0; k < DRUM[i].kn; k++) n[k] = s.rem[k]; for (Body& q : s.w.b) { n[q.kind - DRUM[i].k0]++; if (!std::isfinite(q.x.x + q.x.y + q.x.z + q.q.w)) return false; } int t = 0; for (int k = 0; k < DRUM[i].kn; k++) { t += n[k]; if (n[k] != s.total / DRUM[i].kn + (k < s.total % DRUM[i].kn)) return false; } return t == s.total; };
    for (int i = 0; i < DRUMS; i++) {
        b.enter(i); Station& s = g.c(); float worst = 0; double sum = 0; int fr = 0; b.each = [&]() { if (s.w.nAct > 0) { worst = tmax(worst, g.stepMs); sum += g.stepMs; fr++; } }; b.scoop(V(40, 0, 30)); size_t n = s.w.b.size(); float t = b.quiet(8); s.count(); int lost = 0; for (Body& q : s.w.b) lost += q.x.y < -5 && !Station::overBin(q.x); LOG("   %-16s %3d pieces, asleep after %.1f s (%d awake), physics %.1f ms a frame, %.1f at worst, %d on the table", DRUM[i].name, (int)n, t, s.w.nAct, sum / tmax(1, fr), worst, s.out); want(fmt("drum %d: a scoop lands and lies still", i + 1), n == (size_t)DRUM[i].portion && !lost && s.w.nAct < 4 + (int)n / 50 && whole(i)); b.each = 0;
        int before = s.out; for (int k = 0; k < (i == 0 || i == 6 ? 8 : 30) && b.vacuum(6); k++) {} b.quiet(5); s.count(); LOG("      vacuumed: %d of %d in the bins, %d wrong", s.inBins(), before, s.wrong()); want("the vacuum sorts", s.inBins() > before * .5f && s.wrong() * 25 <= s.inBins() + 25 && whole(i));
    }
    // sieves: what should fall through does
    struct Sv { int drum, mesh; std::vector<int> fall, stay; }; std::vector<Sv> sv = { { 0, 0, {0}, {1} }, { 2, 1, {0}, {1} }, { 3, 1, {1}, {0} }, { 6, 0, {2}, {0,1} }, { 6, 1, {1,2}, {0} }, { 8, 2, {0,2}, {1} }, { 4, 3, {2}, {1,3,4,5} }, { 4, 4, {0,2}, {1,3,4,5} }, { 1, 4, {0,1,2,6,7,8}, {3,4,5} } };
    for (Sv& q : sv) { g.leave(); g.s[q.drum].reset(q.drum, &g.crew); b.enter(q.drum); Station& s = g.c(); g.svM = q.mesh; b.key('5'); b.run(.5f); b.scoop(V(118, 0, 8)); b.key('5'); b.run(.1f); g.in.key[VK_SPACE] = true; b.run(7); g.in.key[VK_SPACE] = false; b.run(1); int in[2][2] = {}; for (Body& z : s.w.b) { int k = z.kind - DRUM[q.drum].k0; bool up = fabsf(z.x.x - g.svX.x) < 104 && fabsf(z.x.z - g.svX.z) < 104 && z.x.y > LIFT; for (int c : q.fall) in[0][up] += c == k; for (int c : q.stay) in[1][up] += c == k; } LOG("   %-16s through %-7s: %d of %d small ones fell, %d of %d big ones stayed", DRUM[q.drum].name, MESHN[q.mesh], in[0][0], in[0][0] + in[0][1], in[1][1], in[1][0] + in[1][1]); want("the sieve separates", in[0][0] > (in[0][0] + in[0][1]) * (q.drum == 4 ? .3f : .6f) && in[1][1] >= (in[1][0] + in[1][1]) * .9f && whole(q.drum));
        if (&q == &sv[0]) { b.hover(V(118, 0, 8), .2f); b.down(); b.run(.3f); b.to(V(215, 0, -250), .8f); LOG("      lifted %d, at %.0f %.0f %.0f", g.svUp, g.svX.x, g.svX.y, g.svX.z); g.in.rd = true; b.run(2); { vec3 m = V(0, 0, 0), lo = V(1e9f, 1e9f, 1e9f), hi = -lo; int n = 0; for (Body& z : s.w.b) if (z.kind == 1) { m = m + z.x; n++; lo = V(tmin(lo.x, z.x.x), tmin(lo.y, z.x.y), tmin(lo.z, z.x.z)); hi = V(tmax(hi.x, z.x.x), tmax(hi.y, z.x.y), tmax(hi.z, z.x.z)); } m = m * (1.f / n); LOG("      tipped %.2f at %.0f %.0f %.0f, lentils at %.0f %.0f %.0f, y %.0f to %.0f, z %.0f to %.0f", g.svA, g.svX.x, g.svX.y, g.svX.z, m.x, m.y, m.z, lo.y, hi.y, lo.z, hi.z); } g.in.rd = false; b.run(1.2f); b.to(V(110, 0, 0), .5f); b.up(); b.run(2); s.count(); LOG("      tipped over the second bin: %d right, %d wrong, %d left", s.good[1], s.wrong(), s.out); want("a sieve can be emptied into a bin", s.good[1] > in[1][1] * .7f); } }
    // magnet and scraper
    g.leave(); g.s[8].reset(8, &g.crew); b.enter(8); b.scoop(V(40, 0, 30)); b.quiet(5); b.key('3'); for (int k = 0; k < 10; k++) { vec3 o = V(40 + 40 * cosf(k * 2.4f), 0, 30 + 40 * sinf(k * 2.4f)); b.hover(o, .2f); b.down(); b.to(o + V(30, 0, 0), .5f); b.hover(o, .3f); b.to(V(290, 0, -325), .8f); b.hover(V(290, 0, -325), .2f); b.up(); b.hover(V(290, 0, -325), .5f); } b.quiet(4); g.c().count(); LOG("   the magnet moved %d screws and %d other things", g.c().good[2], g.c().bad[2]); want("the magnet takes the screws", g.c().good[2] > 30 && g.c().bad[2] * 4 < g.c().good[2] && whole(8));
    b.key('4'); int was = g.c().inBins(); for (int k = 0; k < 9; k++) { float x = -60 + 25 * k; b.hover(V(x, 0, 190), .3f); b.down(); b.hover(V(x, 0, 180), .2f); b.to(V(x, 0, -236), .9f); b.up(); b.run(.2f); } b.quiet(4); g.c().count(); LOG("   the scraper pushed %d pieces over the edge, %d stay on the table", g.c().inBins() - was, g.c().out); want("the scraper pushes things into the bins", g.c().inBins() - was > 40 && whole(8));
    // nearly done with the first drum: tens of thousands of grains lie in the bins
    { g.leave(); g.s[0].reset(0, &g.crew); Station& s = g.s[0]; Rng r; for (int k = 0; k < 2; k++) for (int i = 0; i < s.total / 2 - 450; i++) { s.w.add(k, V(-420 + k * 435 + (i % 60) * 6.8f, -106 + (i / 2100) * 3.2f, FAR_Z + 8 + (i / 60 % 35) * 7.f), qrandom(r)); s.w.b.back().st = 1; s.rem[k]--; } b.enter(0); double sum = 0, top = 0; int n = 0; b.each = [&]() { sum += g.stepMs; top = tmax(top, (double)g.stepMs); n++; }; b.scoop(V(40, 0, 30)); b.each = 0; LOG("   with %d grains in the bins: physics %.1f ms a frame, %.1f at worst", (int)s.w.b.size() - 900, sum / n, top); want("a full table is still quick", top < 14 && whole(0)); g.leave(); s.reset(0, &g.crew); b.enter(8); }
    // put it all back, save, load
    { b.key('2'); Station& s = g.c(); int l = s.left(); b.scoop(V(DC.x, 20, DC.z)); b.run(.3f); want("a scoop can go back into the drum", s.left() == l && g.held.empty() && whole(8)); g.leave(); snprintf(g.savePath, sizeof g.savePath, "%sobj\\test.sav", g_dir); g.save(); Game* h = new Game(); h->dry = true; memcpy(h->savePath, g.savePath, sizeof g.savePath); h->init(&g_r, 0); bool same = true; for (int i = 0; i < DRUMS; i++) { same &= h->s[i].left() == g.s[i].left() && h->s[i].w.b.size() == g.s[i].w.b.size(); g.s[i].count(); same &= abs(h->s[i].inBins() - g.s[i].inBins()) < 3; } want("saving and loading keeps every piece", same); DeleteFileA(g.savePath); g.savePath[0] = 0; }
    // a drum worked empty: the last scoops, the last piece
    { Station& s = g.s[9]; s.reset(9, &g.crew); for (int k = 0; k < 4; k++) s.rem[k] = 6; s.total = 24; b.enter(9); b.scoop(V(40, 0, 30)); b.quiet(4); for (int k = 0; k < 40 && b.vacuum(6); k++) {} b.quiet(4); b.run(1); LOG("   last drum: %d left, %d on the table, %d wrong", s.left(), s.out, s.wrong()); want("an empty drum is done", s.done); } return bad ? 5 : 0;
}

// ---- --shots: a tour rendered into shots\ without showing a window
static void runShots() {
    Game& g = *G; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); int count = 0; Bot b(g, (float)g_r.headW, (float)g_r.headH); auto shot = [&](const char* n) { snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_%s.png", g_dir, ++count, n); g_r.frame(g.fi); }; g_r.frame(g.fi);
    auto look = [&](int i, vec3 e, vec3 a, float f, const char* n) { g.shot = true; vec3 o = stationAt(i); g.shotE = o + e; g.shotA = o + a; g.shotF = f; b.tick(); shot(n); g.shot = false; };
    b.run(2); shot("title"); g.st = ST_WALK; g.ps = V(.1f, 0, -1.0f); b.run(.2f); shot("walk"); g.ps = V(-4.5f, 0, 4.0f); g.yaw = .9f; g.pitch = -.2f; b.run(.1f); shot("hall");
    char n[40]; for (int i = 0; i < DRUMS; i++) { b.enter(i); b.scoop(V(20, 0, 10)); b.quiet(4); b.key('1'); b.hover(V(60, 0, 90), .3f); snprintf(n, sizeof n, "work_%02d", i + 1); shot(n); snprintf(n, sizeof n, "close_%02d", i + 1); look(i, V(.02f, TY + .20f, .22f), V(.01f, TY, .01f), .55f, n); snprintf(n, sizeof n, "drum_%02d", i + 1); look(i, V(DX + .05f, 1.35f, .42f), V(DX, .80f, 0), .75f, n); }
    b.enter(0); b.key('5'); b.run(.4f); b.scoop(V(118, 0, 8)); b.key('5'); g.in.key[VK_SPACE] = true; b.run(3); shot("sieve"); g.in.key[VK_SPACE] = false; look(0, V(.10f, TY + .22f, .34f), V(.11f, TY, .02f), .6f, "sieve_close");
    b.enter(8); b.key('3'); b.hover(V(20, 0, 10), .3f); b.down(); b.hover(V(30, 0, 20), .6f); shot("magnet"); look(8, V(.05f, TY + .10f, .26f), V(.03f, TY + .03f, .02f), .6f, "magnet_close"); b.up(); b.run(.5f); b.key('4'); b.hover(V(20, 0, 120), .3f); b.down(); b.to(V(20, 0, 20), .5f); shot("scraper"); b.up(); b.run(.1f); b.key('2'); b.hover(V(DC.x + 40, 20, 0), .5f); b.down(); b.hover(V(DC.x + 40, 20, 0), .6f); b.hover(V(60, 0, 20), .5f); look(8, V(.10f, TY + .28f, .36f), V(.06f, TY + .06f, .02f), .6f, "scoop_close"); b.up(); b.hover(V(60, 0, 20), .45f); shot("tipping"); b.run(1.5f); b.quiet(3); b.key('1'); { int q = -1; World& w = g.c().w; for (int i = 0; i < (int)w.b.size(); i++) if (!Station::overBin(w.b[i].x)) q = i; vec3 o = w.b[q].x; b.hover(o, .4f); b.down(); for (int i = 0; i < 90; i++) { b.point(o + V(40 * cosf(i * .16f) - 30, 0, 30 * sinf(i * .16f))); b.tick(); } } look(8, V(.10f, TY + .22f, .36f), V(.06f, TY + .07f, .02f), .6f, "vacuum_close"); b.up(); b.run(1);
    b.enter(4); b.key('1'); for (int k = 0; k < 16; k++) b.vacuum(4); b.quiet(2); shot("sorted"); look(4, V(.0f, TY + .42f, -.02f), V(0, TY - .1f, -.34f), .9f, "bins"); g.doneT = 5; b.tick(); shot("done");
    b.enter(5); b.key('1'); b.hover(V(20, 0, 10), .2f); g.in.rd = true; b.hover(V(20, 0, 10), .8f); shot("lean_in"); g.in.rd = false; g.leave(); g.s[2].done = true; g.s[2].stale = true; b.run(1); b.key(VK_ESCAPE); b.tick(); shot("pause"); g.paused = false;
    { LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); b.enter(0); b.scoop(V(20, 0, 10)); QueryPerformanceCounter(&t0); for (int i = 0; i < 60; i++) { b.tick(); g_r.frame(g.fi); } vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&t1); LOG("one picture at the table: %.1f ms, %.1f million triangles", (t1.QuadPart - t0.QuadPart) * 1000.0 / f.QuadPart / 60, g_r.drawn / 1e6f); }
    { g.fi.ui.clear(); UI& u = g.ui; Input z; u.begin(&g.fi.ui, &g_r.font, &z, g.W, g.S); u.rr(0, 0, u.W, u.H, 0, PAPER); const char* T[5] = { "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "0123456789 $%", ".,:!?-+/()'\"=&<>*#", "SPHINX OF BLACK QUARTZ" }; for (int i = 0; i < 5; i++) u.text(30, 30 + i * 118.0f, T[i], 84, INK, 0, i == 4 ? .5f : 0); u.text(30, 640, "THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG. 1,234.56", 24, INK); shot("font"); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; auto has = [&](const char* s) { return cmd && strstr(cmd, s) != 0; }; bool test = has("--selftest"), shots = has("--shots"), bake = has("--bake"); char p[600];
    if (test || shots || bake) { g_quiet = true; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); SetCurrentDirectoryA(g_dir); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(540000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    snprintf(p, sizeof p, "%s%s", g_dir, bake ? "obj\\bake.log" : test ? "obj\\selftest.log" : shots ? "obj\\shots.log" : "sort-slop.log"); g_log = fopen(p, "w"); if (bake) ExitProcess(runBake()); G = new Game(); if (test) ExitProcess(runTest());
    SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "sortslop"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 4 / 5, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "sortslop", "55 GALLONS", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); if (!shots) snprintf(G->savePath, sizeof G->savePath, "%ssort-slop.sav", g_dir); makeKinds(); if (!shots) g_a.init(); G->init(&g_r, shots ? 0 : &g_a); g_r.init(g_wnd, hi, &G->crew); G->photo(); QueryPerformanceCounter(&t1); LOG("started in %.2f s, %d thousand triangles of models", (t1.QuadPart - t0.QuadPart) / (double)f.QuadPart, (int)(g_r.mdl.ix.size() / 3000));
    if (shots) { G->update(1 / 60.0f, (float)g_r.headW, (float)g_r.headH); runShots(); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; if (!RegisterRawInputDevices(&rid, 1, sizeof rid)) fatal("The mouse could not be read");
    ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; checkFocus(); setCapture(G->capture()); holdCapture(); if (IsIconic(g_wnd)) { Sleep(20); continue; }
        RECT c; GetClientRect(g_wnd, &c); G->update(dt, (float)tmax(1L, c.right), (float)tmax(1L, c.bottom)); if (G->wantFull) { G->wantFull = false; setFull(!G->isFull); } g_r.frame(G->fi);
    }
    setCapture(false); G->save(); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); ExitProcess(0);
}
