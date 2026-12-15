// main.cpp - SPAK: window, input, the main loop, the live UniverseBox sky bake, and the self-test (--test).
#include "game.h"
#include <thread>

static FILE* g_log = 0;
void logf_(const char* fmt, ...) {
    char b[4096]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); }
    OutputDebugStringA(b); OutputDebugStringA("\n");
}
void fatal(const char* fmt, ...) {
    char b[4096]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    LOG("FATAL: %s", b); MessageBoxA(0, b, "SPAK", MB_OK | MB_ICONERROR); ExitProcess(1);
}

static Renderer g_r;
static Audio g_au;
static Game g_game;
static Input g_in;
static HWND g_hwnd;
static bool g_quit = false, g_fullscreen = false;
static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) };

static void toggleFullscreen() {
    DWORD st = GetWindowLongA(g_hwnd, GWL_STYLE);
    if (!g_fullscreen) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            g_fullscreen = true;
        }
    } else {
        SetWindowLongA(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp);
        SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        g_fullscreen = false;
    }
    g_r.dirty = true;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_F11 || (w == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { if (!(l & (1 << 30))) toggleFullscreen(); return 0; }
        if (w < 256) { if (!g_in.down[w]) g_in.press[w] = true; g_in.down[w] = true; }
        if (m == WM_SYSKEYDOWN && w == VK_F4) g_quit = true;
        return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_in.down[w] = false; return 0;
    case WM_MOUSEMOVE: g_in.mx = (float)(short)LOWORD(l); g_in.my = (float)(short)HIWORD(l); return 0;
    case WM_LBUTTONDOWN: SetCapture(h); g_in.lDown = true; g_in.lPress = true; return 0;
    case WM_LBUTTONUP: ReleaseCapture(); g_in.lDown = false; g_in.lRelease = true; return 0;
    case WM_RBUTTONDOWN: SetCapture(h); g_in.rDown = true; g_in.rPress = true; return 0;
    case WM_RBUTTONUP: ReleaseCapture(); g_in.rDown = false; g_in.rRelease = true; return 0;
    case WM_MBUTTONDOWN: SetCapture(h); g_in.mDown = true; g_in.mPress = true; return 0;
    case WM_MBUTTONUP: ReleaseCapture(); g_in.mDown = false; g_in.mRelease = true; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += (float)GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA; return 0;
    case WM_KILLFOCUS: memset(g_in.down, 0, sizeof g_in.down); g_in.lDown = g_in.rDown = g_in.mDown = false; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursor(0, IDC_ARROW)); return TRUE; } break;
    }
    return DefWindowProcA(h, m, w, l);
}

static bool pump() {
    MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_quit = true; TranslateMessage(&msg); DispatchMessageA(&msg); }
    return !g_quit;
}
static void clearEdges() { memset(g_in.press, 0, sizeof g_in.press); g_in.lPress = g_in.lRelease = g_in.rPress = g_in.rRelease = g_in.mPress = g_in.mRelease = false; g_in.wheel = 0; }

static FrameDesc g_f;
static void renderFrame(float dt) {
    RECT rc; GetClientRect(g_hwnd, &rc); int w = rc.right, h = rc.bottom;
    if (w <= 0 || h <= 0) { Sleep(20); return; }
    g_game.frame(dt, g_in, g_f, w, h);
    g_r.draw(g_f);
}

// ---------------- self-test ----------------
static std::string g_dir;
static void shot(const char* name, int frames = 3, float dt = 1 / 60.0f) {
    for (int i = 0; i < frames; i++) { pump(); renderFrame(dt); clearEdges(); }
    snprintf(g_r.shotPath, sizeof g_r.shotPath, "%stest_results\\%s.png", g_dir.c_str(), name);
    pump(); renderFrame(dt); clearEdges();
}
static void logSim(const Sim& s, const char* tag) {
    LOG("[%s] t=%.0fs gen=%.0fkW demand=%.0fkW sat=%.2f bat=%.1f/%.1fMJ crew=%d beds=%d morale=%.0f O2=%d food=%d water=%d", tag, s.time, s.gen, s.demand, s.satisfaction, s.batE / 1000, s.batCap / 1000, s.crew, s.beds, s.morale, s.inv[I_OXYGEN], s.inv[I_FOOD], s.inv[I_WATER]);
    std::string p; for (int i = 1; i < I_COUNT; i++) if (s.produced[i]) p += strf("%s=%lld ", ITEMS[i].name, s.produced[i]);
    LOG("   produced: %s", p.c_str());
    std::string v; for (int i = 1; i < I_COUNT; i++) if (s.inv[i]) v += strf("%s=%d ", ITEMS[i].name, s.inv[i]);
    LOG("   inventory: %s", v.c_str());
    std::string st; int counts[ST_COUNT] = {}; for (const Bld& o : s.b) if (o.alive && o.status >= 0 && o.status < ST_COUNT) counts[o.status]++;
    for (int i = 0; i < ST_COUNT; i++) st += strf("%d ", counts[i]); LOG("   status histogram: %s  tech=%d prog=%.2f", st.c_str(), s.curTech, s.curTech >= 0 ? s.techProg[s.curTech] : 0.0f);
    static const char* SN[ST_COUNT] = { "ok", "idle", "nopower", "noinput", "blocked", "nocrew", "nolink", "norecipe", "unreachable", "damaged" };
    std::string bad; for (const Bld& o : s.b) if (o.alive && o.status != ST_OK && o.type != B_TUBE && o.type != B_TRUSS) bad += strf("%s@%d,%d:%s ", BLD[o.type].name, o.x, o.z, o.status >= 0 && o.status < ST_COUNT ? SN[o.status] : "?");
    LOG("   not ok: %s", bad.c_str());
}
static int countBld(const Sim& s) { int n = 0; for (const Bld& o : s.b) if (o.alive) n++; return n; }
static void simulate(float seconds) { Sim& s = g_game.sim; int n = (int)(seconds * 30); for (int i = 0; i < n; i++) s.update(1 / 30.0f); }

static void runTest() {
    LOG("self-test start");
    // full-size sky, synchronously, so the screenshots show the real thing
    SkyBake* job = new SkyBake(); std::string cache = g_dir + "spak_sky.bin";
    skyBakeRun(job, 640, cache.c_str());
    LOG("sky bake: %dpx, %.1fs, from cache %d", job->size, job->seconds, (int)job->fromCache);
    g_r.uploadSky(job->day, job->night, job->size); g_game.skyProgress = 1;

    g_game.mode = Game::TITLE; g_in.mx = 640; g_in.my = 360;
    shot("01_title", 30);

    g_game.newGame(true); g_game.mode = Game::PLAY;
    g_game.tYaw = 0.6f; g_game.tPitch = 0.8f; g_game.tDist = 34; g_game.tX = 0; g_game.tZ = 1;
    simulate(5); logSim(g_game.sim, "demo 5s");
    for (int k = 0; k < 6; k++) { simulate(30); logSim(g_game.sim, strf("demo %ds", 5 + 30 * (k + 1)).c_str()); }
    g_game.sim.orbitT = ORBIT_PERIOD * 0.12f; simulate(0.1f);
    g_in.mx = 5; g_in.my = 300;
    shot("02_station", 60);
    g_game.tDist = 14; g_game.tX = -6; g_game.tZ = -3; g_game.tPitch = 0.55f;
    shot("03_closeup", 60);
    g_game.tDist = 34; g_game.tX = 0; g_game.tZ = 1; g_game.tPitch = 0.8f;
    g_game.sim.orbitT = ORBIT_PERIOD * 0.5f; simulate(0.1f); logSim(g_game.sim, "night");
    shot("04_night", 60);
    g_game.sim.orbitT = ORBIT_PERIOD * 0.12f; simulate(0.1f);
    // build ghost under the cursor
    g_game.tool = B_FAB; g_in.mx = 640; g_in.my = 400;
    shot("05_ghost", 20);
    // L-shaped tube drag preview
    { std::vector<int> xs, zs, ds; g_game.lineCells(10, 10, 13, 12, xs, zs, ds); std::string s; for (size_t i = 0; i < xs.size(); i++) s += strf("(%d,%d>%d) ", xs[i], zs[i], ds[i]); LOG("lineCells 10,10 -> 13,12: %s", s.c_str()); }
    g_game.tool = B_TUBE; g_in.lDown = true; g_game.dragging = true; g_game.dragX0 = 34; g_game.dragZ0 = 47; g_in.mx = 700; g_in.my = 470;
    for (int i = 0; i < 3; i++) { g_game.dragging = true; pump(); g_in.lDown = true; renderFrame(1 / 60.0f); clearEdges(); }
    g_game.dragging = true; snprintf(g_r.shotPath, sizeof g_r.shotPath, "%stest_results\\05b_drag.png", g_dir.c_str()); renderFrame(1 / 60.0f); clearEdges();
    g_in.lDown = false; g_game.dragging = false;
    g_game.tool = TOOL_SELECT;
    g_game.showHelp = true; shot("05c_help", 5); g_game.showHelp = false;
    g_game.showInv = true; shot("05d_storage", 5); g_game.showInv = false;
    g_game.sel = g_game.sim.at(34, 40); g_in.mx = 5; g_in.my = 300;
    shot("06_inspector", 10);
    g_game.sel = -1; g_game.showResearch = true;
    shot("07_research", 10);
    g_game.showResearch = false; g_game.showCrew = true;
    shot("08_crew", 10);
    g_game.showCrew = false; g_game.mode = Game::MAP;
    shot("09_map", 60);
    g_game.mode = Game::PLAY;
    // tutorial: the panel, then a scripted first production line that should walk the steps forward
    g_game.startGame(true, false); g_in.mx = 640; g_in.my = 300;
    shot("10_tutorial", 20);
    { Game& G = g_game; G.sim.tutStep = 1; auto run = [&](float s) { for (int i = 0; i < (int)(s * 30); i++) { G.sim.update(1 / 30.0f); G.tutUpdate(); } };
        G.put(B_DRONEBAY, 31, 39, 0, 0); run(1); LOG("tutorial after drone bay (with recipe): step %d", G.sim.tutStep);
        G.put(B_REFINERY, 35, 40, 0); run(1); LOG("tutorial after refinery: step %d", G.sim.tutStep);
        G.tubes(34, 40, 34, 40, 0); run(30); LOG("tutorial after ore tube: step %d", G.sim.tutStep);
        G.tubes(37, 40, 38, 40, 0); run(40); LOG("tutorial after core tube: step %d (iron delivered %lld)", G.sim.tutStep, G.sim.delivered[I_IRON]);
        G.put(B_SUBSTATION, 43, 44, 0); G.put(B_SOLAR, 44, 45, 0); G.sim.recompute(); run(2); LOG("tutorial after solar: step %d", G.sim.tutStep);
        logSim(G.sim, "tutorial line");
        G.tX = -4; G.tZ = 0; G.tDist = 16; shot("11_tutorial_line", 40); }
    // a fresh game for a few minutes with nothing built: nothing should explode
    g_game.newGame(false); simulate(120); logSim(g_game.sim, "empty 120s");
    // save / load round trip
    g_game.newGame(true); simulate(30); std::string sp = g_dir + "test_results\\test.sav";
    bool sv = g_game.sim.save(sp.c_str()); int c0 = countBld(g_game.sim); g_game.newGame(false); bool ld = g_game.sim.load(sp.c_str());
    LOG("save %d load %d buildings %d -> %d", (int)sv, (int)ld, c0, countBld(g_game.sim));
    // long demo run: storage must not clog with gases, research must keep moving
    g_game.newGame(true); simulate(900); logSim(g_game.sim, "demo 900s"); LOG("   vented %d, techs done %d", g_game.sim.vented, [&] { int n = 0; for (int t = 0; t < T_COUNT; t++) n += g_game.sim.techDone[t]; return n; }());
    // hazards and upgrades: a storm on an unshielded station knocks modules out, a deflector keeps them safe, Mk II and fusion throttle
    { Game& G = g_game; G.newGame(true); Sim& s = G.sim; s.techDone[T_UPGRADE] = s.techDone[T_SHIELD] = true; s.inv[I_CPU] = 20; s.inv[I_HULL] = 40;
        int fab = s.at(34, 40); bool up = fab >= 0 && s.upgrade(fab); LOG("mk2 upgrade %d level %d", (int)up, fab >= 0 ? s.b[fab].level : -1);
        s.stormNext = 0.1f; simulate(1); LOG("storm phase after warning start: %d", s.stormPhase); simulate(STORM_WARN + STORM_LEN + 2);
        int dmg = 0; for (const Bld& o : s.b) if (o.alive && o.dmg) dmg++; LOG("unshielded storm: %d hits, %d damaged", s.stormHits, dmg);
        simulate(60); dmg = 0; for (const Bld& o : s.b) if (o.alive && o.dmg) dmg++; LOG("after repairs: %d still damaged", dmg);
        G.sel = -1; s.stormPhase = 1; s.stormT = 3; simulate(0.5f); shot("12_storm", 30); s.richT = RICH_LEN * 0.5f; s.richItem = I_IRON_ORE; G.showPower = true; shot("13_rich_rock_power", 30); G.showPower = false; }
    LOG("validation errors: %d", g_validationErrors);
    LOG("self-test done");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char path[MAX_PATH]; GetModuleFileNameA(0, path, MAX_PATH); char* sl = strrchr(path, '\\'); if (sl) sl[1] = 0; g_dir = path;
    bool test = strstr(cmd, "--test") != 0, validate = test || strstr(cmd, "--validate") != 0;
    if (test) { CreateDirectoryA((g_dir + "test_results").c_str(), 0); g_log = fopen((g_dir + "test_results\\test.log").c_str(), "w"); }
    else g_log = fopen((g_dir + "spak.log").c_str(), "w");
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "spak"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("spak", "SPAK - an orbital factory", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    ShowWindow(g_hwnd, SW_SHOW);
    g_r.init(g_hwnd, hi, validate, !test);
    if (!test) g_au.init();
    g_game.au = test ? 0 : &g_au; g_game.fa = &g_r.atlas; g_game.testMode = test;
    g_game.savePath = g_dir + "spak.sav";
    { FILE* f = fopen(g_game.savePath.c_str(), "rb"); if (f) { g_game.hasSave = true; fclose(f); } }
    g_game.init();

    if (test) { runTest(); g_r.shutdown(); if (g_log) fclose(g_log); return 0; }

    // sky: a tiny bake right away so there's something, then the real one in the background (cached for next time)
    SkyBake* quick = new SkyBake(); skyBakeRun(quick, 24, 0); g_r.uploadSky(quick->day, quick->night, quick->size); delete quick;
    SkyBake* job = new SkyBake(); std::string cache = g_dir + "spak_sky.bin";
    skyBakeStart(job, 640, cache.c_str()); bool skyDone = false;

    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    while (pump() && !g_game.quitRequested) {
        LARGE_INTEGER t1; QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0.0005f, 0.1f);
        if (!skyDone) {
            g_game.skyProgress = clampf(job->rowsDone.load() / (float)tmax(job->rowsTotal, 1), 0, 0.99f);
            if (job->done.load()) { g_r.uploadSky(job->day, job->night, job->size); skyDone = true; g_game.skyProgress = 1; LOG("sky ready: %dpx %.1fs cache %d", job->size, job->seconds, (int)job->fromCache); }
        }
        renderFrame(dt);
        clearEdges();
        if (IsIconic(g_hwnd)) Sleep(30);
    }
    if (g_game.mode != Game::TITLE) g_game.sim.save(g_game.savePath.c_str());
    if (!skyDone) { while (!job->done.load()) Sleep(10); }   // let the worker finish before tearing down
    g_au.shutdown(); g_r.shutdown();
    if (g_log) fclose(g_log);
    return 0;
}
