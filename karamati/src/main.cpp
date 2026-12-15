// KARAMATI - roll a sticky ball over an endless, ever-growing world. Win32 + Vulkan 1.3, no libraries.
#include "game.h"

static FILE* g_log = 0;
void logf_(const char* fmt, ...) {
    if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log);
}
void fatal(const char* fmt, ...) {
    char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b);
    MessageBoxA(0, b, "KARAMATI", MB_OK | MB_ICONERROR); ExitProcess(1);
}

static Renderer g_r; static Audio g_au; static Game g_game; static FrameDesc g_frame;
static bool g_keys[256], g_pressed[256], g_quit = false, g_full = false; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) };
static char g_dir[MAX_PATH];

// XInput, loaded if it is there
struct XPad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
struct XState { DWORD packet; XPad pad; };
typedef DWORD(WINAPI* PFN_XGetState)(DWORD, XState*);
static PFN_XGetState g_xget = 0; static WORD g_padPrev = 0; static int g_stickDir = 0;

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (w < 256) { if (!g_keys[w]) g_pressed[w] = true; g_keys[w] = true; } if (m == WM_SYSKEYDOWN && w == VK_F4) g_quit = true; return 0;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break;   // alt+enter: no ding
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_keys[w] = false; return 0;
    case WM_KILLFOCUS: memset(g_keys, 0, sizeof g_keys); if (g_game.mode == Game::PLAY) g_game.mode = Game::PAUSE; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
static void toggleFull(HWND h) {
    DWORD st = GetWindowLongA(h, GWL_STYLE);
    if (!g_full) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(h, &g_wp) && GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLongA(h, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } g_full = true; }
    else { SetWindowLongA(h, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(h, &g_wp); SetWindowPos(h, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); g_full = false; }
    g_r.dirty = true;
}
static std::string pathIn(const char* f) { return std::string(g_dir) + f; }
// karamati.sav: the biggest ball on the first line, then the name of every thing in the Thingopedia, one per line
static void loadBest() {
    g_game.found.assign(g_types.size(), 0);
    FILE* f = fopen(pathIn("karamati.sav").c_str(), "r"); if (!f) return;
    char line[256]; if (fgets(line, sizeof line, f)) g_game.bestD = (float)atof(line);
    while (fgets(line, sizeof line, f)) { size_t n = strlen(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (line[0] == '#' && line[1] == 'S') { g_game.seenSpecials = (u32)strtoul(line + 2, 0, 10); continue; }
        if (line[0] == '#' && line[1] == 'D') { unsigned d = 0; float b = 0; if (sscanf(line + 2, "%u %f", &d, &b) == 2) { g_game.dailyDay = d; g_game.dailyBest = b; } continue; }
        if (line[0] == '#' && line[1] == 'L') { int i = 0, st = 0; float b = 0; if (sscanf(line + 2, "%d %d %f", &i, &st, &b) == 3 && i >= 0 && i < NLEVELS) { g_game.stars[i] = st; g_game.levelBest[i] = b; } continue; }
        auto it = g_typeIdx.find(line); if (it != g_typeIdx.end()) g_game.found[it->second] = 1; }
    fclose(f);
}
// written to a temp file and then swapped in, so a crash halfway through a save never wipes your stars
static void saveBest() { std::string fn = pathIn("karamati.sav"), tmp = fn + ".tmp"; FILE* f = fopen(tmp.c_str(), "w"); if (f) { fprintf(f, "%g\n", g_game.bestD); if (g_game.seenSpecials) fprintf(f, "#S %u\n", g_game.seenSpecials); for (int i = 0; i < NLEVELS; i++) if (g_game.stars[i] || g_game.levelBest[i] > 0) fprintf(f, "#L %d %d %g\n", i, g_game.stars[i], g_game.levelBest[i]); for (size_t i = 0; i < g_game.found.size(); i++) if (g_game.found[i]) fprintf(f, "%s\n", g_types[i].name);
    if (g_game.dailyDay) fprintf(f, "#D %u %g\n", g_game.dailyDay, g_game.dailyBest);
    bool ok = fflush(f) == 0 && !ferror(f); if (fclose(f) != 0) ok = false;
    if (ok) ok = MoveFileExA(tmp.c_str(), fn.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) { LOG("save: could not write %s", fn.c_str()); DeleteFileA(tmp.c_str()); } } }
static void pump() { MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } }

static int runTest(HWND hwnd) {
    // fast-forwards the autopilot through a long run, taking screenshots along the way
    LOG("self-test: %d object types", (int)g_types.size());
    for (size_t i = 0; i < sizeof FONT / sizeof FONT[0]; i++) if (strlen(FONT[i].rows) != 35) LOG("font: glyph '%c' has %d cells", FONT[i].c, (int)strlen(FONT[i].rows));
    for (const ObjType& t : g_types) if (!(t.hx > 0 && t.hz > 0 && t.height > 0)) LOG("type %s has a bad box", t.name);
    for (int st = 0; st < Music::NSTYLES; st++) { static Music m; m.setStyle(st, 7 + st * 31); double pk = 0, ss = 0; int nan = 0; const int NS = 44100 * 40; for (int i = 0; i < NS; i++) { float L, R; m.sample(L, R); if (!(L == L) || !(R == R)) nan++; else { pk = tmax(pk, (double)fabsf(L)); ss += L * L; } }
      LOG("music %-10s: 40 s, %d bars, peak %.2f, rms %.3f, NaN samples %d", Music::ST(st).name, m.bar, pk, sqrt(ss / NS), nan); }
    g_game.mode = Game::TITLE; g_game.autoplay = true; g_game.reset();
    for (int i = 0; i < 90; i++) { g_game.update(1 / 60.0f, Input{ 0, 0, false }); }
    RECT rc; GetClientRect(hwnd, &rc);
    auto shot = [&](const char* name) { for (int k = 0; k < 3; k++) { pump(); g_game.buildFrame(g_frame, g_r.W, g_r.H); if (k == 2) snprintf(g_r.shotPath, sizeof g_r.shotPath, "%s", pathIn(name).c_str()); g_r.draw(g_frame); } };
    shot("test_results\\title.png");
    LARGE_INTEGER qf, q0, q1; QueryPerformanceFrequency(&qf);
    g_game.mode = Game::SELECT; g_game.selLevel = 4; g_game.stars[0] = 3; g_game.stars[1] = 2; g_game.stars[2] = 1; g_game.stars[3] = 1; shot("test_results\\select.png");
    // the specials: the title card, then a moment from the middle of each one
    { static const int BEAT[NSPECIALS] = { 4, 5, 6, 3, 4, 8 };
      for (int sp = 0; sp < NSPECIALS; sp++) { g_game.replaySpecial(sp); g_game.update(1 / 60.0f, Input{ 0, 0, false });
        if (sp == 0) { g_game.modeT = 0.8f; shot("test_results\\special_card.png"); }
        g_game.modeT = 3; g_game.lineIdx = BEAT[sp]; g_game.lineT = 0; g_game.lineShown = 0;
        for (int i = 0; i < 150; i++) g_game.update(1 / 60.0f, Input{ 0, 0, false });
        if (sp == 4) for (int i = 0; i < 60; i++) g_game.update(1 / 60.0f, Input{ 0, 0, false });   // let the rocket clear the pad
        char nm[64]; snprintf(nm, sizeof nm, "test_results\\special_%d.png", sp + 1); shot(nm);
        while (g_game.mode == Game::CUTSCENE) g_game.advanceScene(); }
      LOG("specials: %d shown, seen mask %u, mode after %d", NSPECIALS, g_game.seenSpecials, (int)g_game.mode); }
    g_game.seenSpecials = ~0u;
    // story levels: the autopilot plays each one through; log how long the goal took so growth can be tuned
    { const int LV[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 }; int li = 0;
      for (int lv : LV) {
        g_game.startLevel(lv); g_game.autoplay = true; for (int i = 0; i < 40; i++) g_game.update(1 / 60.0f, Input{ 0, 0, false });
        if (li == 0) { g_game.lineShown = 999; g_game.updateScene(0); shot("test_results\\cutscene.png"); }
        g_game.endScene(); g_game.autoplay = true; g_game.hintT = 100;
        if (li == 0) { for (int i = 0; i < 75; i++) g_game.update(1 / 60.0f, Input{ 0, 0, false }); shot("test_results\\roll_card.png"); }
        const LevelDef& L = levels()[lv]; float t = 0, tGoal = -1; int steps = 0; QueryPerformanceCounter(&q0); bool mid = false;
        while (g_game.mode == Game::PLAY || g_game.mode == Game::PAUSE) { g_game.mode = Game::PLAY; g_game.update(1 / 60.0f, Input{ 0, 0, false }); t += 1 / 60.0f; steps++; if ((steps & 255) == 0) pump();
            if (tGoal < 0 && g_game.goalHit) tGoal = t;            if (!mid && t > L.minutes * 60 * 0.45f) { mid = true; char nm[64]; snprintf(nm, sizeof nm, "test_results\\level_%02d.png", lv + 1); shot(nm); } }
        QueryPerformanceCounter(&q1);
        LOG("level %d %s: %.0f s, goal %s at %.0f s, end %s (%d stars), things %d, objects %d, %.3f ms/step", lv + 1, L.name, L.minutes * 60, fmtSize(L.goalD).c_str(), tGoal, fmtSize(2.0 * g_game.r).c_str(), g_game.lastStars, g_game.things, (int)g_game.objs.size(),
            (q1.QuadPart - q0.QuadPart) * 1000.0 / qf.QuadPart / tmax(1, steps));
        if (li++ == 0) { g_game.modeT = 0.35f; shot("test_results\\finish_card.png"); g_game.modeT = 4; shot("test_results\\results.png"); }
      } }
    g_game.level = -1;
    g_game.mode = Game::PLAY; g_game.autoplay = true; g_game.reset(); g_game.hintT = 100;
    const float stops[] = { 3, 120, 420 }; float t = 0; int si = 0;
    for (float stop : stops) {
        QueryPerformanceCounter(&q0); int steps = 0;
        while (t < stop) { g_game.mode = Game::PLAY; g_game.update(1 / 60.0f, Input{ 0, 0, false }); t += 1 / 60.0f; steps++; if ((steps & 255) == 0) pump(); }
        QueryPerformanceCounter(&q1); double ms = (q1.QuadPart - q0.QuadPart) * 1000.0 / qf.QuadPart / tmax(1, steps);
        bool bad = !(g_game.r == g_game.r) || !(g_game.pos.x == g_game.pos.x);
        LOG("t=%.0fs diameter %s (r=%g) things %d objects %d stuck %d milestones %d sim %.3f ms/step%s", t, fmtSize(2.0 * g_game.r).c_str(), g_game.r, g_game.things, (int)g_game.objs.size(), (int)g_game.stuck.size(), g_game.mileIdx, ms, bad ? "  NaN!" : "");
        { int nf = 0; for (u8 b : g_game.found) nf += b;
          LOG("   sets %d decals %d areas %d | requests %d (won %d) now: %s %d/%d %.0fs | events %d now: %s | found %d golden %d best combo %d | talk: %s", g_game.statSets, (int)g_game.decals.size(), (int)g_game.areas.size(), g_game.statReq, g_game.statReqOk,
              g_game.req.on ? g_game.req.what.c_str() : "-", g_game.req.got, g_game.req.need, g_game.req.left, g_game.statEv, g_game.ev.kind ? g_game.ev.name.c_str() : "-", nf, g_game.goldens, g_game.bestCombo, g_game.talkText.c_str()); }
        LOG("   goose ball: %s, on %d, spawns %d, things %d, rolled up by you %d, rams %d", g_game.rv.on ? fmtSize(2.0 * g_game.rv.r).c_str() : "-", (int)g_game.rv.on, g_game.rv.spawns, g_game.rv.things, g_game.rv.eaten, g_game.rv.stole);
        LOG("   speed %.2f r/s, stun %.2f, contact frames %d, last bonk %s, pos %g %g %g", len(g_game.vel) / g_game.r, g_game.stunT, g_game.hitFrames, g_game.lastHit >= 0 ? g_types[g_game.lastHit].name : "-", g_game.pos.x, g_game.pos.y, g_game.pos.z); g_game.hitFrames = 0;
        char nm[64]; snprintf(nm, sizeof nm, "test_results\\play_%d.png", si++);
        if (si == 2) { g_game.say("It's the annual FROG PARADE! Roll right through it!"); g_game.talkShown = 30; g_game.duckShow = 1; }
        if (si == 1) { g_game.bannerT = 1.0f; g_game.banner = "WOWEE! 1 m!"; g_game.banner2 = "look at you go!"; }
        LARGE_INTEGER f0, f1; QueryPerformanceCounter(&f0); shot(nm); QueryPerformanceCounter(&f1);
        size_t ni = g_frame.ground.size() + g_frame.shadows.size(); for (int p = 0; p < PR_COUNT; p++) ni += g_frame.opaque[p].size() + g_frame.decals[p].size() + g_frame.detail[p].size() + g_frame.front[p].size();
        LOG("   frame: %d instances, %d ui verts, %.1f ms for 3 frames", (int)ni, (int)g_frame.ui.size(), (f1.QuadPart - f0.QuadPart) * 1000.0 / qf.QuadPart);
    }
    g_game.mode = Game::PAUSE; shot("test_results\\pause.png");
    // the daily challenge: same seed twice gives the same start, then a run to the end of the clock
    { g_game.level = -1; g_game.daily = true; g_game.autoplay = true; g_game.mode = Game::PLAY; g_game.reset(); vec3 p0 = g_game.objs.empty() ? V(0, 0, 0) : g_game.objs[0].pos; int n0 = (int)g_game.objs.size();
      g_game.reset(); bool same = n0 == (int)g_game.objs.size() && (g_game.objs.empty() || len(g_game.objs[0].pos - p0) < 1e-4f);
      g_game.dailyT = 40; int steps = 0; while (g_game.mode == Game::PLAY) { g_game.update(1 / 60.0f, Input{ 0, 0, false }); if ((++steps & 255) == 0) pump(); if (steps > 60 * 120) break; }
      LOG("daily %u: same world twice %s, ended in mode %d after %d steps, ball %s, best %s, trophies %d", g_game.dailyDay, same ? "yes" : "NO", (int)g_game.mode, steps, fmtSize(2.0 * g_game.r).c_str(), fmtSize(g_game.dailyBest).c_str(), (int)g_game.trophies.size());
      g_game.modeT = 4; shot("test_results\\daily_results.png"); g_game.daily = false; }
    LOG("validation errors: %d", g_validationErrors);
    LOG("self-test done");
    return 0;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; }
    bool test = cmd && strstr(cmd, "--test"), validate = test || (cmd && strstr(cmd, "--validate"));
    g_log = fopen(pathIn(test ? "test_results\\test.log" : "karamati.log").c_str(), "w");
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "karamati"; RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowA("karamati", "KARAMATI", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    buildCatalog(); buildItems(); indexTypes();
    g_r.init(hwnd, hi, validate, true);
    if (test) { int r = runTest(hwnd); g_r.shutdown(); if (g_log) fclose(g_log); return r; }
    g_au.init(); g_game.au = &g_au; loadBest();
    { HMODULE x = LoadLibraryA("xinput1_4.dll"); if (!x) x = LoadLibraryA("xinput9_1_0.dll"); if (x) g_xget = (PFN_XGetState)(void*)GetProcAddress(x, "XInputGetState"); }
    g_game.mode = Game::TITLE; g_game.autoplay = true; g_game.reset();
    LARGE_INTEGER qf, q0, q1; QueryPerformanceFrequency(&qf); QueryPerformanceCounter(&q0); bool music = true;
    while (!g_quit) {
        pump();
        QueryPerformanceCounter(&q1); float dt = (float)((q1.QuadPart - q0.QuadPart) / (double)qf.QuadPart); q0 = q1; dt = clampf(dt, 0.0f, 1 / 20.0f);
        Input in = { 0, 0, false };
        if (g_keys['A'] || g_keys[VK_LEFT]) in.steer += 1; if (g_keys['D'] || g_keys[VK_RIGHT]) in.steer -= 1;
        if (g_keys['W'] || g_keys[VK_UP]) in.throttle += 1; if (g_keys['S'] || g_keys[VK_DOWN]) in.throttle -= 1;
        in.boost = g_pressed[VK_SPACE] || g_keys[VK_SHIFT];
        bool enter = g_pressed[VK_RETURN], esc = g_pressed[VK_ESCAPE], quitKey = g_pressed['Q'];
        if (g_xget) { XState s; if (g_xget(0, &s) == 0) { float lx = s.pad.lx / 32767.0f, ly = s.pad.ly / 32767.0f; if (fabsf(lx) > 0.2f) in.steer -= lx; if (fabsf(ly) > 0.2f) in.throttle += ly; in.throttle += s.pad.rt / 255.0f - s.pad.lt / 255.0f;
            WORD b = s.pad.buttons, nb = b & ~g_padPrev; if (nb & 0x1000) { in.boost = true; if (g_game.mode != Game::PLAY && g_game.mode != Game::PAUSE) enter = true; } if (nb & 0x0010) { if (g_game.mode == Game::TITLE) enter = true; else esc = true; }
            if (nb & 0x0001) g_pressed[VK_UP] = true; if (nb & 0x0002) g_pressed[VK_DOWN] = true;
            { int sd = ly > 0.6f ? -1 : (ly < -0.6f ? 1 : 0); if (sd && sd != g_stickDir && g_game.mode != Game::PLAY) g_pressed[sd < 0 ? VK_UP : VK_DOWN] = true; g_stickDir = sd; }   // the stick moves through menus too
            if ((nb & 0x2000) && g_game.mode == Game::PLAY && g_game.goalHit) enter = true; if ((nb & 0x0020) && g_game.mode == Game::PAUSE) quitKey = true; g_padPrev = b; } }
        in.steer = clampf(in.steer, -1, 1); in.throttle = clampf(in.throttle, -1, 1);
        if (g_pressed[VK_F11] || (g_pressed[VK_RETURN] && g_keys[VK_MENU])) { toggleFull(hwnd); enter = false; }
        if (g_pressed['M']) { music = !music; g_au.musVol = music ? 0.8f : 0.0f; }
        bool up = g_pressed[VK_UP] || g_pressed['W'], down = g_pressed[VK_DOWN] || g_pressed['S'];
        Game& G = g_game;
        if (G.mode == Game::TITLE) {
            if (up || down) { G.menuSel = (G.menuSel + (down ? 1 : 3)) % 4; g_au.play(S_TICK, 0.4f, 1.3f); }
            if (enter) {
                if (G.menuSel == 0) { G.mode = Game::SELECT; G.modeT = 0; G.selLevel = 0; for (int i = 0; i < NLEVELS; i++) if (G.unlocked(i)) G.selLevel = i; g_au.play(S_POP, 0.5f); }
                else if (G.menuSel == 1 || G.menuSel == 2) { G.level = -1; G.daily = G.menuSel == 2; G.mode = Game::PLAY; G.autoplay = false; G.reset(); G.modeT = 0; g_au.setStyle(0); g_au.play(S_START, 0.6f); }
                else g_quit = true;
            } else if (esc) g_quit = true;
        } else if (G.mode == Game::SELECT) {
            if (up || down) { G.selLevel = (G.selLevel + (down ? 1 : NLEVELS - 1)) % NLEVELS; g_au.play(S_TICK, 0.4f, 1.3f); }
            if (enter) { if (G.unlocked(G.selLevel)) { G.startLevel(G.selLevel); g_au.play(S_POP, 0.5f); } else g_au.play(S_HONK, 0.5f); }
            else if (esc) { G.mode = Game::TITLE; G.modeT = 0; }
        } else if (G.mode == Game::CUTSCENE) {
            if (enter || g_pressed[VK_SPACE]) G.advanceScene(); else if (esc) G.endScene();
            if (G.mode == Game::SELECT) { saveBest(); g_au.setStyle(0); }
        } else if (G.mode == Game::PLAY) {
            if (esc) { G.mode = Game::PAUSE; g_au.play(S_TICK, 0.4f); }
            else if (enter && G.level >= 0 && G.goalHit) G.finishLevel();
        } else if (G.mode == Game::RESULTS) {
            if (enter && G.modeT > 2.4f) { saveBest(); G.afterResults(); }
        } else if (G.mode == Game::PAUSE) {
            if (esc || enter) { G.mode = Game::PLAY; g_au.play(S_TICK, 0.4f); }
            else if (quitKey) { saveBest(); g_au.setStyle(0);
                if (G.level >= 0) { G.level = -1; G.autoplay = true; G.reset(); G.mode = Game::SELECT; G.modeT = 0; }
                else { G.daily = false; G.mode = Game::TITLE; G.autoplay = true; G.reset(); } }
        }
        memset(g_pressed, 0, sizeof g_pressed);
        g_game.update(dt, in);
        if (IsIconic(hwnd)) { Sleep(30); continue; }
        g_game.buildFrame(g_frame, g_r.W, g_r.H);
        g_r.draw(g_frame);
    }
    saveBest(); g_au.shutdown(); g_r.shutdown(); if (g_log) fclose(g_log);
    return 0;
}
