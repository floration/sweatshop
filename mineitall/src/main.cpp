// MINE IT ALL - an incremental mining game. Start with your bare hands in the back garden; end by hollowing out the planet.
// Raw C++17 and Vulkan, Win32 for the window, input and sound. No libraries.
#include "base.h"
#include "render.h"
#include "game.h"
#include "ui.h"
#include "screens.h"
#include "audio.h"
#include <windowsx.h>

static FILE* g_log; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); MessageBoxA(0, b, "Mine It All", MB_ICONERROR); ExitProcess(1); }

static Renderer R; static Audio A; static App app; static HWND g_wnd; static bool g_quit, g_fullscreen; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static bool g_audioOn;
void sfx(int id, float vol, float pitch) { if (!g_audioOn || app.g.quiet || !app.g.P.sound) return; A.play(id, vol * 0.55f, pitch); }

static void toggleFullscreen() {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (!g_fullscreen) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_fullscreen = !g_fullscreen; R.dirty = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    UI& ui = app.ui; float sc = (float)tmax(1, R.scale);
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_MOUSEMOVE: ui.mx = GET_X_LPARAM(l) / sc; ui.my = GET_Y_LPARAM(l) / sc; return 0;
    case WM_LBUTTONDOWN: SetCapture(h); ui.down = true; ui.pressed = true; ui.mx = GET_X_LPARAM(l) / sc; ui.my = GET_Y_LPARAM(l) / sc; return 0;
    case WM_LBUTTONUP: ReleaseCapture(); ui.down = false; ui.released = true; return 0;
    case WM_RBUTTONDOWN: ui.rpressed = true; return 0;
    case WM_MOUSEWHEEL: ui.wheel += GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_SPACE) app.holdSpace = true;
        if (w >= '1' && w <= '7') { app.tab = (int)(w - '1'); sfx(S_CLICK, 0.4f); }
        if (w == VK_F11 || (w == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) toggleFullscreen();
        if ((w == VK_LEFT || w == VK_RIGHT) && !(l & (1 << 30))) { int dir = w == VK_LEFT ? -1 : 1; for (int k = 1; k < N_SITES; k++) { int s = (app.g.P.cur + dir * k + N_SITES * 4) % N_SITES; if (app.g.P.mine[s].owned) { app.g.P.cur = s; break; } } }
        if (w == VK_ESCAPE && g_fullscreen) toggleFullscreen();
        if (m == WM_SYSKEYDOWN && w != VK_F4) return 0;
        break;
    case WM_KEYUP: if (w == VK_SPACE) app.holdSpace = false; return 0;
    case WM_KILLFOCUS: app.holdSpace = false; ui.down = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

// ------------------------------------------------------------------ the build-time self-test (--shots)
// A greedy bot plays the real economy from scratch at 4 clicks a second for the first stretch, logging when it reaches
// each milestone, and the UI is rendered into test_results\ at a few points along the way.
struct Bot {
    Game& g; double lastSell = 0, lastDecide = 0; std::vector<std::string> events; int tools = 0, sites = 1, depthSum = 0; bool techSeen[N_TECH] = {};
    Bot(Game& gg) : g(gg) {}
    double keep(int i) const {   // how much to hold back from sale: materials that costs ask for, and a buffer for machine inputs
        static const int MAT[] = { BRICK, GLASS, CUT_STONE, COKE, BRONZE, STEEL, WIRE, AL_BAR, PT_PURE, GEM_CUT, FUEL_ROD, CU_BAR, SN_BAR, FE_BAR, COAL, AU_PURE, CU_PURE };
        double k = 0; for (int m : MAT) if (m == i) k = tmax(2000.0, g.P.lifeCash * 1e-5);
        for (int r = 0; r < N_RECIPES; r++) if (g.P.units[RECIPES[r].mach] && g.has(RECIPES[r].tech)) for (int j = 0; j < 3; j++) if (RECIPES[r].in[j].n > 0 && RECIPES[r].in[j].item == i) k = tmax(k, 200.0);
        return tmin(k, g.storageCap() * 0.9);
    }
    bool needed(int i) const { return keep(i) > 0; }
    int frontier() const { int f = 0; for (int s = 0; s < N_SITES; s++) if (g.P.mine[s].owned && g.workLayer(s) >= 0) f = s; return f; }
    void note(const char* fmt, ...) { char b[200]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); char c[260]; snprintf(c, sizeof c, "%9s  %s", fmtT(g.P.playTime), b); events.push_back(c); LOG("%s", c); }
    void step(double dt, bool clicking) {
        if (clicking) g.clickDig();
        g.tick(dt);
        if (g.P.playTime - lastSell > 2) { lastSell = g.P.playTime; double cap = g.storageCap();
            (void)cap; for (int i = 0; i < N_ITEMS; i++) { if (g.P.stock[i] <= 0) continue; double k = keep(i); if (g.P.stock[i] > k) g.sell(i, g.P.stock[i] - k); } }
        if (g.P.playTime - lastDecide < 1) return; lastDecide = g.P.playTime;
        // research the cheapest affordable tech
        for (;;) { int best = -1; for (int t = 0; t < N_TECH; t++) if (g.techAfford(t) && (best < 0 || TECHS[t].rp < TECHS[best].rp)) best = t; if (best < 0 || !g.research(best)) break; }
        // import what a blocked tech or layer is short of, when that is cheap
        for (int t = 0; t < N_TECH; t++) if (g.techReady(t) && g.P.rp >= TECHS[t].rp && !g.afford(g.techCost(t)) && g.importTotal(g.techCost(t)) < g.P.cash * 0.3 && g.importFor(g.techCost(t))) g.research(t);
        for (int s = 0; s < N_SITES; s++) { const MineState& M = g.P.mine[s]; int l = M.depth + 1; if (!M.owned || l >= SITES[s].nl || !g.has(SITES[s].L[l].tech)) continue; Cost c = g.layerCost(s, l);
            if (!g.afford(c) && g.P.cash > c.cash && g.importTotal(c) < (g.P.cash - c.cash) * 0.5 && g.importFor(c)) g.deepen(s); }
        for (int t = 0; t < N_TECH; t++) if (g.P.tech[t] && !techSeen[t]) { techSeen[t] = true; note("tech  %s", TECHS[t].name); }
        while (g.buyTool()) note("tool  %s", TOOLS[g.P.tool].name);
        for (int s = 0; s < N_SITES; s++) if (g.P.mine[s].owned) while (g.deepen(s)) note("layer %s: %s", SITES[s].name, SITES[s].L[g.P.mine[s].depth].name);
        for (int s = 0; s < N_SITES; s++) if (!g.P.mine[s].owned && g.buySite(s)) note("SITE  %s  (cash left %s)", SITES[s].name, fmtM(g.P.cash));
        for (int s = 0; s < N_SITES; s++) if (g.P.mine[s].owned && g.workLayer(s) < 0 && (g.P.mine[s].miners || g.P.mine[s].haulers)) { g.moveCrew(s); if (g.unpaid) { g.P.mine[s].miners = g.P.mine[s].haulers = 0; } }
        double cash = g.P.cash; int f = frontier();
        // a site or layer we are saving for: hold back when one is within reach
        double saving = 0; for (int s = 0; s < N_SITES; s++) if (!g.P.mine[s].owned && g.has(SITES[s].tech)) { saving = SITES[s].price; break; }
        for (int s = 0; s < N_SITES; s++) { const MineState& M = g.P.mine[s]; int l = M.depth + 1; if (!M.owned || l >= SITES[s].nl || !g.has(SITES[s].L[l].tech)) continue; Cost c = g.layerCost(s, l); double need = c.cash + g.importTotal(c); if (need > g.P.cash * 3 + tmax(0.0, g.incomeRate) * 900) continue; if (saving <= 0 || need < saving) saving = need; }
        if (saving > g.P.cash * 3 + tmax(0.0, g.incomeRate) * 900) saving = 0;
        double budget = saving > 0 ? tmax(0.0, cash - saving) * 0.6 + cash * 0.05 : cash * 0.6;
        auto cheap = [&](const Cost& c, double frac) { if (c.cash > budget * frac) return false; if (g.afford(c)) return true;
            double imp = g.importTotal(c); return imp > 0 && c.cash + imp <= budget * frac && g.importFor(c) && g.afford(c); };
        while (g.crew() >= g.crewCap() - 2 && cheap(g.bunkCost(), 1.0)) g.buyBunk();
        for (int i = 0; i < N_ITEMS; i++) if (g.P.stock[i] >= g.storageCap() * 0.85 && needed(i) && cheap(g.wareCost(), 0.5)) { g.buyWare(); break; }
        // operators and engineers come first; miners only take beds that leave room for them
        for (int m = 0; m < N_MACH; m++) while (g.P.ops[m] < g.opsNeeded(m) && g.hireCost(CR_OPERATOR) < budget * 0.3) {
            if (g.crew() >= g.crewCap()) { int best = -1; for (int s = 0; s < N_SITES; s++) if (g.P.mine[s].miners + g.P.mine[s].haulers > 0 && (best < 0 || g.P.mine[s].miners > g.P.mine[best].miners)) best = s; if (best < 0) break; if (!g.fire(CR_MINER, best)) g.fire(CR_HAULER, best); }
            if (!g.hire(CR_OPERATOR, m)) break; }
        while (g.P.engineers < 1 + g.crew() / 6 && g.hireCost(CR_ENGINEER) < budget * 0.3) if (!g.hire(CR_ENGINEER, 0)) break;
        for (int s = 0; s < N_SITES; s++) { if (!g.P.mine[s].owned || g.workLayer(s) < 0) continue;
            for (int k = 0; k < 20 && g.P.mine[s].miners < g.minersMax(s) && g.crew() < g.crewCap() - 2 && g.hireCost(CR_MINER) < budget * 0.3; k++) if (!g.hire(CR_MINER, s)) break;
            for (int k = 0; k < 20 && g.mHaul[s] < g.mDig[s] * 1.1 + 0.01 && g.hireCost(CR_HAULER) < budget * 0.3; k++) { if (!g.hire(CR_HAULER, s)) break; g.mHaul[s] += 0.5 * g.haulMult() / (1 + 0.75 * g.workLayer(s)); }
            for (int r = N_RIG - 1; r >= 0; r--) if (g.has(RIGS[r].tech) && cheap(g.rigCost(s, r), 0.5)) g.buyRig(s, r);
            if ((g.P.mine[s].miners >= g.minersMax(s) || (g.rigsIn(s) >= g.facesOf(s) && g.rigsIn(s) > 0)) && cheap(g.widenCost(s), 0.3)) g.widen(s); }
        // brokers sell the most valuable things we don't need, so time away still pays
        { int slots = g.brokerSlots(); for (int i = 0; i < N_ITEMS; i++) g.P.autoSell[i] = 0;
          while (slots-- > 0) { int best = -1; for (int i = 0; i < N_ITEMS; i++) if (!g.P.autoSell[i] && g.P.seen[i] && !needed(i) && g.rate[i] > 0 && (best < 0 || g.rate[i] * ITEMS[i].price > g.rate[best] * ITEMS[best].price)) best = i; if (best < 0) break; g.P.autoSell[best] = 1; } }
        (void)f;
        for (int m = 0; m < N_MACH; m++) { if (!g.machUnlocked(m)) continue; bool inputs = MACHS[m].powerGen > 0 && m != M_STEAM && m != M_REACTOR;
            for (int r = 0; r < N_RECIPES; r++) if (RECIPES[r].mach == m && g.has(RECIPES[r].tech)) for (int k = 0; k < 1; k++) if (RECIPES[r].in[k].n > 0 && (g.rate[RECIPES[r].in[k].item] > 0.05 || g.P.stock[RECIPES[r].in[k].item] > 20)) inputs = true;
            if (MACHS[m].powerGen > 0 && g.powerDem <= g.powerSup * 0.9 && g.P.units[m] > 0) inputs = false;
            bool backlog = false; for (int r = 0; r < N_RECIPES; r++) if (RECIPES[r].mach == m && g.has(RECIPES[r].tech) && RECIPES[r].in[0].n > 0 && g.P.stock[RECIPES[r].in[0].item] > tmin(200.0, g.storageCap() * 0.2)) backlog = true;
            if (MACHS[m].powerGen > 0) backlog = true;
            if (inputs && (g.P.units[m] == 0 || (g.machLoad[m] > 0.9 && backlog)) && cheap(g.machCost(m), 0.35)) g.buyMach(m);
            while (g.P.ops[m] < g.opsNeeded(m) && g.hireCost(CR_OPERATOR) < budget * 0.3) if (!g.hire(CR_OPERATOR, m)) break; }
        // power: build the best generator we know when short, and buy coal for the steam engines if we have none
        for (int k = 0; k < 4 && g.powerDem > g.powerSup * 0.95; k++) { int gen = -1;
            for (int m = N_MACH - 1; m >= 0 && gen < 0; m--) if (MACHS[m].powerGen > 0 && g.machUnlocked(m)) { if (m == M_REACTOR && !g.P.units[M_FUELFAB]) continue; if (cheap(g.machCost(m), 0.5)) gen = m; }
            if (gen < 0 || !g.buyMach(gen)) break; g.powerSup += MACHS[gen].powerGen; }
        if (g.machUnlocked(M_FUELFAB) && !g.P.units[M_FUELFAB] && g.P.stock[U_CON] + g.P.stock[U_ORE] > 50 && cheap(g.machCost(M_FUELFAB), 0.5)) g.buyMach(M_FUELFAB);
        if (g.P.units[M_STEAM] && g.P.stock[COAL] < 20.0 * g.P.units[M_STEAM] && g.P.cash > 1e5) g.buy(COAL, 60.0 * g.P.units[M_STEAM]);
        if (g.has(T_LEDGER) && g.P.brokers < 1 && g.hireCost(CR_BROKER) < budget * 0.1) g.hire(CR_BROKER, 0);
        if (g.has(T_FOREMAN) && g.P.foremen < g.foremanMax() && g.hireCost(CR_FOREMAN) < budget * 0.1) g.hire(CR_FOREMAN, 0);
    }
};

static void shot(const char* name) {
    snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name);
    UI& ui = app.ui; ui.begin(R.W, R.H); ui.pressed = false; app.frame(0.016f); R.draw(ui.v, COL_BG);
}
static void shotTabs(const char* prefix) { char b[64]; for (int t = 0; t < N_TAB; t++) { app.tab = t; snprintf(b, sizeof b, "%s_%d_%s", prefix, t + 1, TAB_NAMES[t]); shot(b); } app.tab = 0; }

static void runShots() {
    Game& g = app.g; g.reset(); g.quiet = false; Bot bot(g); app.ui.mx = app.ui.my = -100;
    // a fresh game
    for (int i = 0; i < 4; i++) shot("00_start");
    double dt = 0.25, next = 60; const double END = 10 * 3600; int shotAt[] = { 600, 1800, 3600 * 2, 3600 * 4 }; int si = 0; double lastReport = 0;
    while (g.P.playTime < END && !g.P.won) {
        bot.step(dt, g.P.playTime < 3600 * 3 && fmod(g.P.playTime, 0.25) < dt * 1.01);
        if (g.P.playTime - lastReport >= 600) { lastReport = g.P.playTime; LOG("[%s] cash %s  income %s/s  rp %s (+%s/s)  crew %d/%d  dug/s %s  world %.3e%%  power %s/%s  repl %s", fmtT(g.P.playTime), fmtM(g.P.cash), fmtM(g.incomeRate), fmtN(g.P.rp), fmtN(g.rpRate), g.crew(), g.crewCap(), fmtN(g.dugRate), g.P.lifeMined / earthMass() * 100, fmtN(g.powerSup), fmtN(g.powerDem), fmtN(g.P.repl)); }
        if (g.P.playTime >= next) { next += 60; for (size_t k = 0; k < g.log.size(); k++) {} }
        if (si < 4 && g.P.playTime >= shotAt[si]) { char b[32]; snprintf(b, sizeof b, "t%d", shotAt[si] / 60); for (int i = 0; i < 2; i++) shot(b); shotTabs(b); si++; }
    }
    LOG("bot finished at %s, won=%d, world %.4e%%", fmtT(g.P.playTime), g.P.won, g.P.lifeMined / earthMass() * 100);
    shotTabs("end");
    // save round trip
    char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\test.sav", g_dir); Game g2; g2.reset(); bool ok = g.save(p) && g2.load(p) && memcmp(&g.P, &g2.P, sizeof g.P) == 0; LOG("save round trip: %s", ok ? "ok" : "FAILED"); DeleteFileA(p);
    // offline catch-up on a mid-game copy
    { int slots = g2.brokerSlots(); for (int i = 0; i < N_ITEMS; i++) g2.P.autoSell[i] = 0;
      while (slots-- > 0) { int best = -1; for (int i = 0; i < N_ITEMS; i++) if (!g2.P.autoSell[i] && g2.P.seen[i] && (best < 0 || g2.P.stock[i] * ITEMS[i].price > g2.P.stock[best] * ITEMS[best].price)) best = i; if (best < 0) break; g2.P.autoSell[best] = 1; } }
    double c0 = g2.P.lifeCash; g2.quiet = false; g2.catchUp(3600); LOG("catch-up of an hour earned %s", fmtM(g2.P.lifeCash - c0));
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; else g_dir[0] = 0;
    bool shots = strstr(cmd, "--shots") != 0; char lp[MAX_PATH];
    if (shots) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%smineitall.log", g_dir);
    g_log = fopen(lp, "w");
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "mineitall"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, sy = (GetSystemMetrics(SM_CYSCREEN) - wh) / 2;
    g_wnd = CreateWindowA("mineitall", "MINE IT ALL", WS_OVERLAPPEDWINDOW | (shots ? 0 : WS_VISIBLE), tmax(0, sx), tmax(0, sy), ww, wh, 0, 0, hi, 0);
    app.init(); app.g.reset(); snprintf(app.savePath, sizeof app.savePath, "%smineitall.sav", g_dir);
    R.init(g_wnd, hi, true, 360, shots);
    if (shots) { app.g.P.sound = 0; runShots(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    if (app.g.load(app.savePath)) { double away = (double)time(0) - app.g.P.saveTime; app.g.msg(0x8cdcff, "Welcome back."); if (away > 5) app.g.catchUp(away); }
    else app.g.msg(0xffd870, "Your back garden. A patch of dirt and two empty hands. Let's begin.");
    A.init(0.8f, 0.8f); g_audioOn = A.ok;
    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double last = 0;
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_quit = true; TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        LARGE_INTEGER t; QueryPerformanceCounter(&t); double now = (double)(t.QuadPart - t0.QuadPart) / fq.QuadPart; double dt = now - last; last = now;
        if (dt > 5) app.g.catchUp(dt); else { dt = tmin(dt, 0.25); for (double k = 0; k < dt; k += 0.1) app.g.tick(tmin(0.1, dt - k)); }
        if (!R.begin()) { Sleep(30); continue; }
        UI& ui = app.ui; ui.begin(R.W, R.H); ui.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0; ui.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        app.frame((float)tmin(dt, 0.1)); R.draw(ui.v, COL_BG); ui.pressed = false; ui.rpressed = false; ui.released = false; ui.wheel = 0;
        app.autosave += (float)dt; if (app.autosave > 30) { app.autosave = 0; app.g.save(app.savePath); }
        // the mine bed follows the operation's size
        int miners = app.g.roleCount(CR_MINER); int units = 0; for (int m = 0; m < N_MACH; m++) units += app.g.P.units[m];
        A.volume = app.g.P.sound ? 0.8f : 0; A.musicVol = app.g.P.music ? 0.8f : 0; A.pickRate = tmin(10.0f, miners * 0.35f); A.thumpRate = tmin(3.0f, units * 0.12f);
    }
    app.g.save(app.savePath); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
