// ONE TRIP - pack the groceries, lift the bags, do not walk back. Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* f, ...) { char b[4096]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "ONE TRIP", MB_ICONERROR | MB_OK); ExitProcess(1); }
static Renderer g_r; static Audio g_a; static Game* G; static WINDOWPLACEMENT g_wp = { sizeof g_wp }; static char g_dir[MAX_PATH];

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
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) { memset(in.key, 0, sizeof in.key); in.ld = in.rd = in.md = false; } return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0, alt = k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000); if (!rep) in.hit[k] = true; in.key[k] = true; if ((alt || k == VK_F11) && !rep) { setFull(!G->isFull); in.hit[k] = false; } if (m == WM_SYSKEYDOWN && k != VK_F4) return 0; break; }
    case WM_KEYUP: case WM_SYSKEYUP: in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: in.lh = in.ld = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: in.ld = false; if (!in.rd) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: in.rh = in.rd = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: if (in.rd) in.ru = true; in.rd = false; if (!in.ld) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { float x = (float)(short)LOWORD(lp), y = (float)(short)HIWORD(lp); in.dx += x - in.mx; in.dy += y - in.my; in.mx = x; in.my = y; return 0; }
    }
    return DefWindowProcA(h, m, wp, lp);
}

// ---- --gen N: makes the 100 levels, N seconds each, on ten idle threads
struct GenJob { int spec; float best = 1e9f; Level l; int tries = 0; DWORD used = 0; }; static std::vector<GenJob> g_jobs; static volatile LONG g_next = 0; static int g_secs = 20;
static DWORD WINAPI genWork(LPVOID) {
    for (;;) { int i = InterlockedIncrement(&g_next) - 1; if (i >= (int)g_jobs.size()) return 0; int k = (int)g_jobs.size() - 1 - i; GenJob& j = g_jobs[k]; const Spec& s = SPECS[j.spec]; Gen g; g.r.s = 90001u + k * 7919u; DWORD t0 = GetTickCount(); long bud = s.target > 11 ? 60000 : s.target > 8 ? 25000 : 8000; int mx = s.target > 11 ? 6 : 60;
        while (GetTickCount() - t0 < (DWORD)g_secs * 1000 || (j.best > 1e8f && GetTickCount() - t0 < (DWORD)g_secs * 4000)) { Level l; j.tries++; Spec sx = s; sx.slack += (int)((GetTickCount() - t0) / (g_secs * 1000)); if (!g.make(sx, l)) continue; float d = judge(l, s, bud, mx); if (d < j.best) { j.best = d; j.l = l; if (d < 0.12f) break; } } shuffleItems(j.l, g.r); j.used = GetTickCount() - t0; }
}
static int runGen() {
    for (size_t i = 0; i < SPECS.size(); i++) { GenJob j; j.spec = (int)i; g_jobs.push_back(j); } HANDLE t[10]; for (HANDLE& h : t) { h = CreateThread(0, 0, genWork, 0, 0, 0); SetThreadPriority(h, THREAD_PRIORITY_IDLE); } WaitForMultipleObjects(10, t, TRUE, INFINITE); int bad = 0;
    for (GenJob& j : g_jobs) { bool ok = !j.l.it.empty(); bad += !ok; LOG("%d-%d %-20s %s  score %d (2^%.1f, wanted %.1f)  %d things  %d tries, %.0f s%s", SPECS[j.spec].ch + 1, j.spec % PER + 1, SPECS[j.spec].bags, ok ? "ok" : "NONE FOUND", j.l.score, lg2((float)j.l.score), SPECS[j.spec].target, (int)j.l.it.size(), j.tries, j.used / 1000.0f, j.best > 1.5f && ok ? "  FAR OFF" : ""); }
    if (bad) return 2; FILE* f = fopen("src\\levels.h", "wb"); if (!f) return 3; fprintf(f, "// levels.h - written by \"fillitup.exe --gen\"; see sim.h for what the numbers mean.\n#pragma once\nstatic const std::vector<const char*> LEVELS = {\n"); for (GenJob& j : g_jobs) fprintf(f, "    \"%s\",\n", packLevel(j.l).c_str()); fprintf(f, "};\n"); fclose(f); return 0;
}

// ---- --selftest: every level is solved by its own answer, and some are played through the real mouse and keys. No window, no graphics card.
static int runTest() {
    g_r.font.bake(); Game& g = *G; g.init(&g_r, 0); int bad = 0; const float dt = 1 / 60.0f; auto want = [&](const char* w, bool c) { LOG("test %s: %s", c ? "ok  " : "FAIL", w); bad += !c; }; want("there are 100 levels", (int)g.levels.size() == NCH * PER); want("24 different turns", ORI.n == 24);
    int inv = 0, broken = 0; for (int i = 0; i < 24; i++) { const auto& m = ORI.o[i].m; int d = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]); inv += d != 1; } want("none of them is a mirror image", !inv);
    for (size_t i = 0; i < g.levels.size(); i++) { Geo ge; ge.build(g.levels[i].bags); if (!check(ge, g.levels[i], g.levels[i].it).ok || (int)g.levels[i].ch != (int)i / PER) { broken++; LOG("   level %d is broken", (int)i); } } want("every stored answer obeys every rule", !broken);
    auto wait = [&](int n) { for (int i = 0; i < n; i++) g.update(dt, 1280, 720); }; auto key = [&](int k) { g.in.hit[k] = true; wait(1); }; int shown = 0, places = 0, miss = 0, stuck = 0, layerUse = 0, hidden = 0;
    // play every level with the mouse: click each thing where it lies, turn it with the keys, click where it belongs
    for (size_t i = 0; i < g.levels.size(); i++) {
        g.playLevel((int)i); wait(3); std::vector<Place> sol = g.L.it; std::sort(sol.begin(), sol.end(), [](const Place& a, const Place& b) { return a.y != b.y ? a.y < b.y : a.z < b.z; }); bool allOn = true;
        for (const Piece& p : g.pc) { vec3 c = V(0, 0, 0); for (I3 k : ITEMS[p.g].c) c = c + mpt(p.m, V((float)k.x, (float)k.y, (float)k.z)) * (1.0f / ITEMS[p.g].c.size()); float x, y; bool vis = false; for (I3 k : ITEMS[p.g].c) if (g.project(mpt(p.m, V((float)k.x, (float)k.y, (float)k.z)), x, y) && g.pick(x, y) == (int)(&p - &g.pc[0]) && x > 245) vis = true; if (!vis) { allOn = false; hidden++; LOG("   level %d: the %s can't be clicked from the first view", (int)i, ITEMS[p.g].name); } } shown += allOn;
        for (const Place& q : sol) { int who = -1; for (size_t k = 0; k < g.pc.size(); k++) if (g.pc[k].g == q.g && g.pc[k].p.bag < 0) who = (int)k; g.held = -1; g.grab(who); // find a short row of turns that gets there
            std::vector<int> from(24, -2), by(24); std::vector<int> qu = { g.pc[who].o }; from[qu[0]] = -1; auto same = [&](int o) { auto k = [&](int a) { std::vector<int> v; for (I3 c : SH.s[q.g][a].c) v.push_back(c.x + 8 * c.y + 64 * c.z); std::sort(v.begin(), v.end()); return v; }; return k(o) == k(q.o); }; static const char KY[6] = { 'A', 'D', 'W', 'S', 'Q', 'E' }; int goal = -1; for (size_t h = 0; h < qu.size() && goal < 0; h++) { if (same(qu[h])) { goal = qu[h]; break; } for (int k = 0; k < 6; k++) { g.pc[who].o = qu[h]; g.turn(k < 2 ? 1 : k < 4 ? 0 : 2, k == 0 || k == 2 || k == 5 ? -1 : 1); int o = g.pc[who].o; if (from[o] == -2) { from[o] = qu[h]; by[o] = k; qu.push_back(o); } } } if (goal < 0) { stuck++; LOG("   level %d: can't turn the %s", (int)i, ITEMS[q.g].name); continue; } std::vector<int> ks; for (int o = goal; from[o] >= 0; o = from[o]) ks.push_back(by[o]); g.pc[who].o = qu[0]; for (size_t k = ks.size(); k-- > 0;) key(KY[ks[k]]);
            const Shape& s = SH.s[q.g][goal]; vec3 c = g.org[q.bag] + V(q.x + s.sz.x * 0.5f, q.y + 0.5f, q.z + s.sz.z * 0.5f); if (g.flat) c.y += s.sz.y * 0.5f - 0.5f; float x = 0, y = 0; g.project(c, x, y); g.in.mx = x; g.in.my = y; wait(1); places++; auto right = [&]() { return g.aim.ok && g.aim.p.bag == q.bag && g.aim.p.x == q.x && g.aim.p.y == q.y && g.aim.p.z == q.z; }; if (!right() && !g.flat) { layerUse++; for (int k = 0; k < 8 && !right(); k++) { g.in.wheel = !g.aim.on || g.aim.p.y > q.y ? -1 : 1; wait(1); } } if (right() && !g.ui.over) { g.in.lh = g.in.ld = true; wait(1); g.in.ld = false; } else { miss++; if (miss < 12) LOG("   level %d: aimed the %s at %d %d %d in bag %d, got %s %d %d %d%s", (int)i, ITEMS[q.g].name, q.x, q.y, q.z, q.bag, g.aim.on ? "" : "nothing", g.aim.p.x, g.aim.p.y, g.aim.p.z, g.ui.over ? " (behind the paper)" : ""); g.aim.on = g.aim.ok = true; g.aim.p = { q.g, q.bag, goal, q.x, q.y, q.z }; g.put(g.aim); } }
        g.in.mx = g.in.my = 700; key(VK_RETURN); if (g.st != ST_HAUL) { bad++; LOG("test FAIL: level %d did not lift: %s", (int)i, g.msg.c_str()); } }
    LOG("%d of 100 levels show everything at once (%d things hidden). %d things placed by mouse, %d needed the wheel, %d missed.", shown, hidden, places, layerUse, miss); want("every piece can be turned the way it goes", !stuck); want("nearly every spot can be clicked straight away", miss * 50 < places); want("nothing starts out of reach", hidden == 0);
    // every model stays inside its own cells, so packed things neither cut into each other nor poke out of a bag
    g_r.mdl.build(); int poke = 0; for (int m = 0; m < G_N; m++) { I3 lo = ITEMS[m].c[0], hi = lo; for (I3 c : ITEMS[m].c) { lo = { tmin(lo.x, c.x), tmin(lo.y, c.y), tmin(lo.z, c.z) }; hi = { tmax(hi.x, c.x), tmax(hi.y, c.y), tmax(hi.z, c.z) }; } float out = 0, stray = 0; const auto& q = g_r.mdl.m[m]; auto run = [&](u32 a, u32 n) { for (u32 i = a; i < a + n; i++) { vec3 p = g_r.mdl.v[g_r.mdl.ix[i]].p; out = tmax(out, tmax(tmax(tmax(lo.x - p.x, p.x - hi.x), tmax(lo.y - p.y, p.y - hi.y)), tmax(lo.z - p.z, p.z - hi.z)) - 0.5f); float d = 1e9f; for (I3 c : ITEMS[m].c) d = tmin(d, tmax(tmax(fabsf(p.x - c.x), fabsf(p.y - c.y)), fabsf(p.z - c.z)) - 0.5f); stray = tmax(stray, d); } }; run(q.o0, q.on); run(q.g0, q.gn); if (out > 0.012f || stray > 0.05f) { poke += out > 0.012f; LOG("   %s: %.3f out of its box, %.3f into a neighbor's cell", ITEMS[m].name, out, stray); } } want("no model pokes out of its box", !poke);
    // hints alone finish levels, even after a mess
    for (int i : { 3, 14, 27, 35, 48, 52, 64, 75 }) { g.playLevel(i); int n = 0; { const Shape& s = SH.s[g.pc[0].g][g.pc[0].o]; (void)s; g.grab(0); Aim a; for (int k = 0; k < g.geo.n && !a.ok; k++) a = g.aimCell(g.geo.bagOf[k], g.geo.pos[k].x, g.geo.pos[k].y, g.geo.pos[k].z); if (a.ok) g.put(a); else g.letGo(); } while (!(g.rep.all && g.rep.ok) && n++ < 80) g.hint(); if (!g.rep.ok || !g.rep.all) { bad++; LOG("test FAIL: hints did not finish level %d", i); } } LOG("test ok  : hints tried");
    g.playLevel(12); size_t n0 = g.undo.size(); g.hint(); g.hint(); g.doUndo(); g.doUndo(); int in = 0; for (Piece& p : g.pc) in += p.p.bag >= 0; want("undo takes hints back", in == 0 && g.undo.size() == n0); g.gch = 2; g.gseed = 77; g.gdone = false; DWORD t0 = GetTickCount(); Game::genThread(&g); want("a fresh level can be made", g.gok); LOG("test       it took %.1f s", (GetTickCount() - t0) / 1000.0f); return bad ? 5 : 0;
}

// ---- --shots: a tour rendered into shots\ without showing a window
static void runShots() {
    Game& g = *G; char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); int count = 0; const float dt = 1 / 60.0f; const float W = (float)g_r.headW, H = (float)g_r.headH; float mx = 640, my = 10; auto run = [&](float s) { for (int i = 0; i < tmax(1, (int)(s * 60)); i++) { g.in.mx = mx; g.in.my = my; g.update(dt, W, H); } }; auto shot = [&](const char* n) { snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%02d_%s.png", g_dir, ++count, n); g_r.frame(g.fi); };
    auto fill = [&](int lv, float part) { g.playLevel(lv); g.fade = 0; std::vector<Place> s = g.L.it; std::sort(s.begin(), s.end(), [](const Place& a, const Place& b) { return a.y < b.y; }); int n = (int)(s.size() * part + 0.5f); for (int k = 0; k < n; k++) for (size_t i = 0; i < g.pc.size(); i++) if (g.pc[i].g == s[k].g && g.pc[i].p.bag < 0) { g.pc[i].p = s[k]; g.order.push_back((int)i); break; } g.refresh(); };
    auto hold = [&](int k) { for (size_t i = 0; i < g.pc.size(); i++) if (g.pc[i].p.bag < 0) { for (const Place& q : g.L.it) if (q.g == g.pc[i].g) { bool u = false; for (Piece& p : g.pc) u |= !memcmp(&p.p, &q, sizeof q); if (u) continue; if (k-- > 0) break; g.grab((int)i); g.pc[i].o = q.o; run(0.02f); const Shape& s = SH.s[q.g][q.o]; g.project(g.org[q.bag] + V(q.x + s.sz.x * 0.5f, q.y + 0.5f, q.z + s.sz.z * 0.5f), mx, my); return; } } };
    run(1); g_r.frame(g.fi); shot("title"); g.st = ST_LEVELS; mx = 700; my = 330; run(0.1f); shot("levels"); mx = 640; my = 10; g.playLevel(0); run(1); shot("first"); fill(7, 0.6f); hold(0); run(0.5f); shot("flat"); mx = 640; my = 10; g.playLevel(14); run(1); shot("box_start"); fill(14, 0.6f); hold(0); run(0.6f); shot("box_hold"); mx = 640; my = 10; fill(19, 1); run(0.6f); shot("box_full"); g.in.key[VK_SPACE] = true; run(0.8f); shot("apart"); g.in.key[VK_SPACE] = false;
    fill(26, 0.7f); run(0.6f); shot("pyramid"); fill(27, 0.7f); g.yaw = 1.2f; run(0.6f); shot("hourglass"); fill(36, 0.7f); run(0.6f); shot("care"); fill(48, 0.7f); std::swap(g.pc[0].p, g.pc[0].p); run(0.6f); shot("apart_rules"); fill(66, 0.5f); run(0.6f); shot("three_bags"); fill(76, 1); run(0.6f); shot("even"); fill(74, 0.8f); run(0.6f); shot("level_bubble"); fill(85, 0.6f); run(0.6f); shot("funnel"); fill(97, 0.6f); hold(1); run(0.6f); shot("big_shop"); mx = 640; my = 10; fill(99, 1); run(0.6f); shot("biggest");
    fill(61, 1); run(0.5f); g.lift(); for (int i = 0; i < 7; i++) { run(i ? 0.95f : 0.6f); shot("haul"); } run(1.5f); shot("done"); fill(14, 1); run(0.3f); g.lift(); run(2.9f); shot("haul_one"); g.st = ST_PLAY; g.menu = true; run(0.1f); shot("menu"); g.menu = false; fill(68, 1); run(0.2f); g.lift(); run(3.5f); shot("haul_three"); run(4); shot("done_three");
    for (int p = 0; p < 3; p++) { run(0.02f); g.fi.ui.clear(); UI& u = g.ui; Input z; u.begin(&g.fi.ui, &g_r.font, &z, W / (H / 720), H / 720); u.rect(0, 0, u.W, u.H, HEX(0x5a6c74)); for (int i = 0; i < 12; i++) { int m = p * 12 + i; if (m >= G_N) break; float x = (i % 4) * 320.0f + 50, y = (i / 4) * 240.0f; u.thumb(m, x, y, 212); u.text(x + 106, y + 216, ITEMS[m].name, 16, PAPER, 1); } shot("items"); }
    { run(0.02f); g.fi.ui.clear(); UI& u = g.ui; Input z; u.begin(&g.fi.ui, &g_r.font, &z, W / (H / 720), H / 720); u.rect(0, 0, u.W, u.H, PAPER); const char* T[6] = { "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz", "0123456789 $%+-=~\x7f", ".,:;!?'\"()&/<>#*" }; for (int i = 0; i < 6; i++) u.text(30, 26 + i * 98.0f, T[i], 76, INK); u.text(30, 630, "The quick brown fox jumps over the lazy dog. 1,234,567", 24, INK); u.text(30, 675, "The quick brown fox jumps over the lazy dog. 1,234,567", 14, INK); shot("font"); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; auto has = [&](const char* s) { return cmd && strstr(cmd, s) != 0; }; bool gen = has("--gen"), test = has("--selftest"), shots = has("--shots"); char p[600];
    if (gen || test || shots) { g_quiet = true; SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); SetCurrentDirectoryA(g_dir); CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(560000); LOG("watchdog: took too long"); ExitProcess(3); return 0; }, 0, 0, 0); }
    snprintf(p, sizeof p, "%s%s", g_dir, gen ? "obj\\gen.log" : test ? "obj\\selftest.log" : shots ? "obj\\shots.log" : "fillitup.log"); g_log = fopen(p, "w"); if (gen) { g_secs = tmax(1, atoi(strstr(cmd, "--gen") + 5)); ExitProcess(runGen()); } G = new Game(); if (test) ExitProcess(runTest());
    SetProcessDPIAware(); timeBeginPeriod(1); g_r.headless = shots; WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "onetrip"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), wh = sh * 4 / 5, ww = tmin(sw * 9 / 10, wh * 16 / 9); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "onetrip", "ONE TRIP", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, tmax(0, (sh - wh) / 2 - 20), r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); g_r.init(g_wnd, hi); QueryPerformanceCounter(&t1); LOG("started in %.2f s, %d thousand triangles of models", (t1.QuadPart - t0.QuadPart) / (double)f.QuadPart, (int)(g_r.mdl.ix.size() / 3000));
    if (shots) { G->init(&g_r, 0); runShots(); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    snprintf(G->savePath, sizeof G->savePath, "%sfillitup.sav", g_dir); g_a.init(); G->init(&g_r, &g_a); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); QueryPerformanceCounter(&t0);
    while (!G->quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } if (G->quit) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart), 0.0001f, 0.05f); t0 = t1; if (IsIconic(g_wnd)) { Sleep(20); continue; }
        RECT c; GetClientRect(g_wnd, &c); G->update(dt, (float)tmax(1L, c.right), (float)tmax(1L, c.bottom)); if (G->wantFull) { G->wantFull = false; setFull(!G->isFull); } g_r.frame(G->fi);
    }
    G->save(); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1); return 0;
}
