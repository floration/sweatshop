// ZORKFIRE - an incremental game about a fire in an endless dark, and the zorks who come to it.
// Raw C++17 and Vulkan, Win32 for the window, input and sound. No libraries.
#include "base.h"
#include "render.h"
#include "game.h"
#include "ui.h"
#include "view.h"
#include "audio.h"
#include <windowsx.h>

static FILE* g_log; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); MessageBoxA(0, b, "ZORKFIRE", MB_ICONERROR); ExitProcess(1); }

static Renderer R; static Audio A; static App app; static HWND g_wnd; static bool g_quit, g_fullscreen; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static bool g_audioOn;
void sfx(int id, float vol, float pitch) { if (!g_audioOn || app.g.quiet || !app.g.P.sound) return; A.play(id, vol * 0.6f, pitch); }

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
    case WM_LBUTTONDBLCLK: ui.down = true; ui.pressed = true; return 0;
    case WM_LBUTTONUP: ReleaseCapture(); ui.down = false; ui.released = true; return 0;
    case WM_MOUSEWHEEL: ui.wheel += GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_SPACE && !(l & (1 << 30)) && app.loftT <= 0) app.g.stoke(true);
        if (w >= '1' && w <= '5') { app.tab = (int)(w - '1'); sfx(S_CLICK, 0.4f); }
        if (w == 'M') { int on = !(app.g.P.sound || app.g.P.music); app.g.P.sound = app.g.P.music = (u8)on; }
        if (w == VK_F11 || (w == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) toggleFullscreen();
        if (w == VK_ESCAPE && g_fullscreen) toggleFullscreen();
        if (m == WM_SYSKEYDOWN && w != VK_F4) return 0;
        break;
    case WM_KILLFOCUS: ui.down = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

// ------------------------------------------------------------------ the build-time self-test (--shots)
// A bot plays from scratch in simulated time: it stokes a few times a second, catches most zorks, searches ruins,
// buys whatever is affordable, throws the fire into the sky when the starlight rate peaks, and logs every milestone.
struct Bot {
    Game& g; double lastDecide = 0, react = 0, peakRate = 0, loftable = -1; bool ob[7] = {}; int lastIdeas = 0;
    Bot(Game& gg) : g(gg) {}
    void note(const char* fmt, ...) { char b[300]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("%9s run %9s  %s", fmtT(g.P.playTime), fmtT(g.P.runTime), b); }
    void step(double dt, double cps) {
        static double acc = 0; acc += dt * cps; while (acc >= 1) { acc -= 1; g.stoke(true); }
        g.tick(dt);
        react += dt; if (react > 0.6) { react = 0; for (int k = (int)g.wild.size() - 1; k >= 0; k--) { const Wild& z = g.wild[k]; float d = sqrtf(z.x * z.x + z.y * z.y); if (z.state < 2 && d < g.R * 0.9 && rnd() < 0.8f) { g.tame(k); break; } } }
        for (int i = 0; i < g.nF; i++) if (g.P.seen[i] && g.F[i].kind == F_RUIN && !g.P.used[i]) g.search(i);
        if (g.P.job[J_GATHER] < 2 && g.P.res[R_WOOD] < 20) { static double ca = 0; ca += dt * 2; while (ca >= 1) { ca -= 1; for (int i = 0; i < g.nF; i++) if (g.P.seen[i] && g.F[i].kind == F_GROVE) { g.chop(i); break; } } }
        for (int k = 0; k < 7; k++) if (g.ob[k] && !ob[k]) { ob[k] = true; note("LANDMARK %s  (R %s, eps %s, blaze %d, zorks %d)", k < 6 ? OB_NAME[k] : "EDGE", fmtN(g.R), fmtN(g.eps), g.P.blaze, g.P.zorks); }
        if (g.P.runTime - lastDecide < 1) return; lastDecide = g.P.runTime;
        for (int i = 0; i < N_IDEA; i++) if (!g.P.idea[i] && g.ideaReady(i) && g.afford(g.ideaCost(i))) { g.buyIdea(i); }
        if (!g.has(I_FOREMAN)) { while (g.idle() > 0) { int j = -1; if (g.netWood < 0.1 + g.burn * 0.5 && g.P.job[J_GATHER] < g.slots[J_GATHER]) j = J_GATHER; else for (int q : { J_STOKE, J_MASON, J_DELVE, J_GLAZE, J_GATHER }) if (g.P.job[q] < g.slots[q]) { j = q; break; } if (j < 0 || !g.assign(j, 1)) break; } }
        else { if (g.netWood < 0 && g.P.job[J_STOKE] > 0 && g.P.job[J_GATHER] < g.slots[J_GATHER]) { g.unassign(J_STOKE, 1); g.assign(J_GATHER, 1); } g.autoAssign(); }
        for (int k = 0; k < 4; k++) if (g.P.zorks >= g.housing - 1) g.buyBld(B_HUT);
        for (int k = 0; k < N_RES; k++) if (k > 0 && g.P.res[k] >= g.cap[k] * 0.95) { g.buyBld(B_CACHE); break; }
        { Game::Cost c = g.blazeCost(); if (!g.fits(c)) g.buyBld(B_CACHE); }
        for (int k = 0; k < 20; k++) { Game::Cost c = g.blazeCost(); if (g.afford(c) && (g.netWood > g.burn * 0.25 || g.P.res[R_WOOD] > g.cap[R_WOOD] * 0.5)) g.buyBlaze(); else break; }
        static const int PRI[] = { B_BEACON, B_LENS, B_FORGE, B_DRUM, B_BELLOWS, B_LANTERN, B_HEARTH, B_SNARE, B_HUT };
        for (int b : PRI) { if (!g.bldUnlocked(b)) continue; Game::Cost c = g.bldCost(b); if (!g.afford(c)) continue; bool ok = c.c[R_EMBER] <= g.P.res[R_EMBER] * 0.6 || c.c[R_EMBER] == 0; for (int r = 1; r < N_RES; r++) if (c.c[r] > g.P.res[r] * 0.7 && c.c[r] > 0) ok = false; if (b == B_HUT && g.P.zorks < g.housing - 4) ok = false; if (b == B_HEARTH && g.P.job[J_STOKE] < g.slots[J_STOKE] && g.P.bld[B_HEARTH] > 2) ok = ok && g.burn > g.rate[R_WOOD] * 0.5; if (ok) g.buyBld(b); }
        if (g.canLoft()) { if (loftable < 0) loftable = g.P.runTime; double gain = g.loftGain(); double rt = gain / tmax(1.0, g.P.runTime); peakRate = tmax(peakRate, rt);
            if (gain >= 1 && g.P.runTime - loftable > 360 && (rt < peakRate * 0.85 || g.P.runTime - loftable > 1500)) { note("LOFT #%d: +%s starlight (R %s, life embers %s, best R %s)", g.P.lofts + 1, fmtN(gain), fmtN(g.R), fmtN(g.P.lifeEmbers), fmtN(g.P.bestR)); g.loft(); for (int k = 0; k < 7; k++) ob[k] = false; loftable = -1; peakRate = 0; lastDecide = 0;
                for (;;) { int best = -1; for (int i = 0; i < N_SUP; i++) if (g.P.sup[i] < SUPS[i].max && g.P.starlight >= g.supCost(i) && (best < 0 || g.supCost(i) < g.supCost(best) || i == SU_KEEP)) best = i; if (best < 0 || !g.buySup(best)) break; }
                LOG("          star ups: warm %d friends %d memory %d light %d paws %d calls %d self %d keep %d, starlight left %s", g.P.sup[0], g.P.sup[1], g.P.sup[2], g.P.sup[3], g.P.sup[4], g.P.sup[5], g.P.sup[6], g.P.sup[7], fmtN(g.P.starlight)); } }
    }
};

static void shot(const char* name) {
    snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name);
    UI& ui = app.ui; ui.begin(R.W, R.H); ui.pressed = false; app.frame(0.016f); R.draw(ui.v, COL_BG);
}
static void settle(int frames) { UI& ui = app.ui; for (int i = 0; i < frames; i++) { ui.begin(R.W, R.H); app.frame(0.05f); } }
static void shotTabs(const char* prefix) { char b[64]; int t0 = app.tab; for (int t = 0; t < N_TAB; t++) { app.tab = t; snprintf(b, sizeof b, "%s_%d_%s", prefix, t + 1, TAB_NAMES[t]); shot(b); } app.tab = t0; }

static void runShots() {
    Game& g = app.g; g.reset(); g.quiet = false; Bot bot(g); app.ui.mx = app.ui.my = -100;
    settle(40); shot("00_start");
    double dt = 0.25, lastReport = 0; const double END = 40 * 3600; int shotAt[] = { 60, 300, 900, 1800, 3600 }; int si = 0; int lofts = 0;
    while (g.P.playTime < END && !g.P.won) {
        double cps = g.P.runTime < 900 ? 2.5 : 0.5;
        bot.step(dt, cps);
        if (g.P.playTime - lastReport >= 600) { lastReport = g.P.playTime; LOG("[%s] R %s  eps %s  emb %s  wood %s/%s (%+.2f/s)  st %s ir %s gl %s  blaze %d  zorks %d/%d  huts %d cache %d lant %d bell %d snare %d hearth %d forge %d drum %d lens %d beacon %d  ideas %d",
            fmtT(g.P.playTime), fmtN(g.R), fmtN(g.eps), fmtN(g.P.res[R_EMBER]), fmtN(g.P.res[R_WOOD]), fmtN(g.cap[R_WOOD]), g.netWood, fmtN(g.P.res[R_STONE]), fmtN(g.P.res[R_IRON]), fmtN(g.P.res[R_GLASS]), g.P.blaze, g.P.zorks, g.housing,
            g.P.bld[0], g.P.bld[1], g.P.bld[2], g.P.bld[3], g.P.bld[4], g.P.bld[5], g.P.bld[6], g.P.bld[7], g.P.bld[8], g.P.bld[9], [&] { int n = 0; for (int i = 0; i < N_IDEA; i++) n += g.P.idea[i]; return n; }()); }
        if (si < 5 && g.P.playTime >= shotAt[si]) { char b[32]; snprintf(b, sizeof b, "t%04d", shotAt[si] / 60); settle(30); shot(b); shotTabs(b); si++; }
        if (g.P.lofts != lofts) { lofts = g.P.lofts; if (lofts <= 2) { char b[32]; snprintf(b, sizeof b, "loft%d", lofts); settle(30); shot(b); } }
        g.ev.clear(); if (g.log.size() > 30) g.log.erase(g.log.begin(), g.log.begin() + 10);
    }
    LOG("bot finished at %s, won=%d, lofts %d, R %s", fmtT(g.P.playTime), g.P.won, g.P.lofts, fmtN(g.R));
    settle(30); shot("end_world"); shotTabs("end");
    char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\test.sav", g_dir); Game g2; g2.reset(); bool ok = g.save(p) && g2.load(p) && memcmp(&g.P, &g2.P, sizeof g.P) == 0; LOG("save round trip: %s", ok ? "ok" : "FAILED"); DeleteFileA(p);
    double e0 = g2.P.lifeEmbers; g2.quiet = false; g2.catchUp(3600); LOG("catch-up of an hour earned %s", fmtN(g2.P.lifeEmbers - e0));
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; else g_dir[0] = 0;
    bool shots = strstr(cmd, "--shots") != 0; char lp[MAX_PATH];
    if (shots) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%szork.log", g_dir);
    g_log = fopen(lp, "w");
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "zorkfire"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.style = CS_DBLCLKS; RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, sy = (GetSystemMetrics(SM_CYSCREEN) - wh) / 2;
    g_wnd = CreateWindowA("zorkfire", "ZORKFIRE", WS_OVERLAPPEDWINDOW | (shots ? 0 : WS_VISIBLE), tmax(0, sx), tmax(0, sy), ww, wh, 0, 0, hi, 0);
    app.init(); app.g.reset(); snprintf(app.savePath, sizeof app.savePath, "%szork.sav", g_dir);
    R.init(g_wnd, hi, true, 360, shots);
    if (shots) { app.g.P.sound = 0; runShots(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    if (app.g.load(app.savePath)) { double away = (double)time(0) - app.g.P.saveTime; app.g.msg(0xb0d8ff, "Welcome back to the fire."); if (away > 10) app.g.catchUp(away); }
    else { app.g.msg(0xffd080, "A small fire in a big dark. Click it to stoke it."); app.g.msg(0xc8b090, "Click the trees for wood. The fire eats it."); }
    A.init(0.8f, 0.8f); g_audioOn = A.ok;
    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double last = 0;
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_quit = true; TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        LARGE_INTEGER t; QueryPerformanceCounter(&t); double now = (double)(t.QuadPart - t0.QuadPart) / fq.QuadPart; double dt = now - last; last = now;
        if (dt > 10) app.g.catchUp(dt); else { dt = tmin(dt, 0.25); if (app.loftT <= 0) for (double k = 0; k < dt; k += 0.1) app.g.tick(tmin(0.1, dt - k)); }
        if (!R.begin()) { Sleep(30); continue; }
        UI& ui = app.ui; ui.begin(R.W, R.H); ui.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0; ui.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        app.frame((float)tmin(dt, 0.1)); R.draw(ui.v, COL_BG); ui.pressed = false; ui.rpressed = false; ui.released = false; ui.wheel = 0;
        app.autosave += (float)dt; if (app.autosave > 30) { app.autosave = 0; app.g.save(app.savePath); }
        float heat = (float)app.g.P.heat; A.volume = app.g.P.sound ? 0.8f : 0; A.musicVol = app.g.P.music ? 0.8f : 0;
        A.fire = (0.25f + 0.75f * heat) * tmin(1.0f, 0.35f + 0.08f * log2f(2.0f + app.g.P.blaze)) * (app.g.P.sound ? 1.0f : 0.0f); A.popRate = tmin(18.0f, 2 + app.g.P.blaze * 0.35f) * heat;
    }
    app.g.save(app.savePath); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
