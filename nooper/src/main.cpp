// nooper: a top-down mouse racing game. Steer a tiny car around a racetrack that keeps reshaping itself,
// dodge crawlers, spinners, gates and boss fire, grab perks, clear stages.
// Raw C++17 + Vulkan (loaded at runtime) + Win32 + waveOut. No external libraries.
#include "base.h"
#include "font.h"
#include "audio.h"
#include "track.h"
#include "game.h"
#include "draw.h"
#include "ui.h"
#include "vk.h"

static bool g_quit = false, g_fullscreen = false, g_active = true, g_captured = false, g_rawSeen = false;
static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static long g_rawdx = 0, g_rawdy = 0;
static HWND g_hwnd;

static void toggleFullscreen(HWND h) {
    DWORD style = GetWindowLong(h, GWL_STYLE);
    if (!g_fullscreen) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(h, &g_wp) && GetMonitorInfo(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(h, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLong(h, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(h, &g_wp);
        SetWindowPos(h, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    g_fullscreen = !g_fullscreen;
    SV.fullscreen = g_fullscreen ? 1 : 0; saveWrite();
}

static void releaseCapture() { if (g_captured) { ClipCursor(0); g_captured = false; } }

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_ACTIVATE:
        g_active = LOWORD(wp) != WA_INACTIVE;
        if (!g_active) { releaseCapture(); if (g_scene == SC_PLAY) setScene(SC_PAUSE); }
        return 0;
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_INPUT: {
        RAWINPUT ri; UINT sz = sizeof ri;
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE) {
            if (!(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
                g_rawdx += ri.data.mouse.lLastX; g_rawdy += ri.data.mouse.lLastY;
                if (ri.data.mouse.lLastX || ri.data.mouse.lLastY) g_rawSeen = true;
            }
        }
    } break;
    case WM_LBUTTONDOWN: INP.click = true; INP.held = true; return 0;
    case WM_LBUTTONUP: INP.held = false; return 0;
    case WM_KEYDOWN:
        if (wp == VK_F11) { toggleFullscreen(h); return 0; }
        if (wp == VK_ESCAPE) INP.esc = true;
        if (wp == 'M') { SV.music = !SV.music; applyAudioSettings(); saveWrite(); }
        if (wp < 256 && !(lp & (1 << 30))) INP.key[wp] = true;
        return 0;
    case WM_SYSKEYDOWN:
        if (wp == VK_RETURN) { toggleFullscreen(h); return 0; }
        break;
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static std::string exeDir() {
    char p[MAX_PATH]; GetModuleFileNameA(0, p, MAX_PATH); std::string s = p; size_t k = s.find_last_of("\\/"); return k == std::string::npos ? "" : s.substr(0, k + 1);
}

// ---- --shots: scripted self-test, no window. Bots play every stage; screenshots go to test_results\ ----
static void shot(const char* name, int scale = 2) {
    std::string p = std::string("test_results\\") + name + ".png"; writePNG(p.c_str(), 0, 0, W, H, scale); LOG("shot %s", p.c_str());
}
// counts pairs of placed things whose footprints touch (moving crawlers are checked at their spawn spots)
static int countOverlaps() {
    struct O { float x, y, r; };
    std::vector<O> w; std::vector<int> grp;
    int id = 0;
    for (auto& e : G.en) {
        id++;
        if (e.type == E_TURRET || e.type == E_CHASER) continue;
        if (e.type == E_SPINNER || e.type == E_GATE) {
            TFrame f = trackFrame(G.tr, e.s); float L = e.type == E_SPINNER ? f.hw * 0.9f : f.hw;
            for (float u = -L; u <= L; u += 3) { w.push_back({ f.x + f.nx * u, f.y + f.ny * u, 2.5f }); grp.push_back(id); }
        } else { w.push_back({ e.x, e.y, e.type == E_PULSER ? trackFrame(G.tr, e.s).hw * 0.72f : e.type == E_CRAWLER ? 5.0f : 4.0f }); grp.push_back(id); }
    }
    for (auto& q : G.pk) { id++; w.push_back({ q.x, q.y, q.type == P_GEM ? 3.5f : 6.5f }); grp.push_back(id); }
    int n = 0;
    for (size_t i = 0; i < w.size(); i++) for (size_t j = i + 1; j < w.size(); j++) {
        if (grp[i] == grp[j]) continue;
        float dx = w[i].x - w[j].x, dy = w[i].y - w[j].y, d = w[i].r + w[j].r;
        if (dx * dx + dy * dy < d * d) { n++; LOG("   overlap at %.0f,%.0f (r %.1f) and %.0f,%.0f (r %.1f) ids %d %d of %d enemies", w[i].x, w[i].y, w[i].r, w[j].x, w[j].y, w[j].r, grp[i], grp[j], (int)G.en.size()); }
    }
    return n;
}
static void runShots() {
    g_shots = true;
    CreateDirectoryA("test_results", 0);
    snprintf(g_logPath, sizeof g_logPath, "test_results\\log.txt");
    LOG("nooper self-test");
    // font sheet
    for (int i = 0; i < W * H; i++) FB[i] = C(40, 30, 60);
    text(4, 4, "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789", 1, C(255, 255, 255), C(200, 200, 230));
    text(4, 16, ".,:!?-+=/%'()<>*#", 1, C(255, 255, 255), C(200, 200, 230));
    text(4, 30, "ABCDEFGHIJKLMNOPQRSTUVWXYZ", 2, C(255, 230, 90), C(255, 120, 30));
    text(4, 50, "0123456789 .,:!?-+=/%'()<>*#", 2, C(255, 230, 90), C(255, 120, 30));
    text(4, 72, "THE QUICK BROWN FOX JUMPS OVER", 3, C(255, 255, 255), C(200, 190, 240));
    text(4, 100, "THE LAZY DOG. LAP 2/3 0:42.7", 3, C(255, 255, 255), C(200, 190, 240));
    text(4, 130, "NOOPER", 9, C(255, 230, 90), C(255, 120, 30));
    writePNG("test_results\\font.png", 0, 0, 320, 200, 3);
    writePNG("test_results\\font_big.png", 0, 0, W, 200, 2);

    INP = Input();INP.ax = 300; INP.ay = 210;
    setScene(SC_TITLE);
    for (int i = 0; i < 150; i++) appFrame(1 / 60.0f, 0, 0);
    shot("title");
    SV.unlocked = 6; SV.medal[0] = 3; SV.medal[1] = 2; SV.medal[2] = 1; SV.best[0] = 20;
    setScene(SC_MAP);
    { int x, y; nodePos(4, x, y); INP.ax = (float)x; INP.ay = (float)y; }
    appFrame(1 / 60.0f, 0, 0); shot("map");
    INP.ax = 10; INP.ay = 10;

    for (int si = 0; si < NSTAGES; si++) {
        startStage(si);
        LOG("stage %2d placed: %d enemies, %d pickups, overlapping pairs: %d", si + 1, (int)G.en.size(), (int)G.pk.size(), countOverlaps());
        appFrame(1 / 60.0f, 0, 0);
        bool readyShot = si == 0 || si == 4 || si == 8 || si == 10;
        if (readyShot) { for (int i = 0; i < 30; i++) appFrame(1 / 60.0f, 0, 0); shot(fmt("ready_%02d", si + 1).c_str()); }
        setScene(SC_PLAY);
        G.bot = true; G.invincible = true;
        float t = 0; bool shotDone = false, shot2 = false;
        LARGE_INTEGER f0, f1, fq; QueryPerformanceFrequency(&fq);
        double renderMs = 0; int frames = 0;
        while (t < G.sd.timeLimit + 6 && !(G.cleared && G.endT > 1.7f)) {
            float dx = 0, dy = 0;
            if (G.countdown <= 0) botDelta(1 / 60.0f, dx, dy, 175);
            gameUpdate(1 / 60.0f, dx, dy);
            if (G.failed) break;
            t += 1 / 60.0f;
            bool want1 = !shotDone && t > 7.5f, want2 = !shot2 && G.sd.boss && t > 30;
            if (want1 || want2 || frames % 30 == 0) {
                QueryPerformanceCounter(&f0);
                drawWorld(g_clock + t); drawHUD(g_clock + t);
                QueryPerformanceCounter(&f1); renderMs += (f1.QuadPart - f0.QuadPart) * 1000.0 / fq.QuadPart; frames++;
            } else frames++;
            if (want1) { shot(fmt("stage_%02d", si + 1).c_str()); shotDone = true; }
            if (want2) { shot(fmt("stage_%02d_b", si + 1).c_str()); shot2 = true; }
        }
        LOG("stage %2d %-15s cleared=%d failed=%d t=%.1f/%.0f laps=%d hits=%d bossHp=%.0f renderMs=%.2f",
            si + 1, G.sd.name, (int)G.cleared, (int)G.failed, t, G.sd.timeLimit, G.pl.lap, G.pl.hits, G.boss.hp, renderMs / tmax(1, frames / 30));
        if (G.failed) {
            LOG("   stuck? s=%.1f latN=%.2f nextCP=%d at s=%.0f tail=%d head=%d offroad=%d", G.pl.s, G.pl.latN, G.cpNext, cpS(G.cpNext), G.tr.tail, G.tr.head, (int)G.offroad);
            drawWorld(1); drawHUD(1); shot(fmt("stuck_%02d", si + 1).c_str());
        }
        if (si == 0) { finalizeClear(); setScene(SC_CLEAR); INP.ax = 10; appFrame(1 / 60.0f, 0, 0); for (int i = 0; i < 30; i++) appFrame(1 / 60.0f, 0, 0); shot("clear"); }
    }
    // handling check: push the mouse along the track for 0.25 s, then let go for 0.5 s; how far does each vehicle go after letting go?
    // same track (stage 1) for each vehicle, driven along the exact centerline: how often does the body touch a wall?
    bool bentShot = false;
    for (int v = 0; v < 10; v++) {
        StageDef d = CAMPAIGN[10]; d.cones = d.crawlers = d.spinners = d.gates = d.pulsers = d.turrets = 0; d.chaser = 0; d.world = v < 2 ? 0 : v < 4 ? 1 : 2; d.veh = v; d.timeLimit = 999; d.morph = 0;
        bentShot = false;
        gameStart(d, 0, false, 0, 0, 0); setScene(SC_PLAY); G.invincible = true; G.countdown = 0; G.started = true;
        int frames = 0, touching = 0;
        while (G.pl.prog < LEG && frames < 60 * 60) {
            float tx, ty; trackAt(G.tr, G.pl.s + 4, 0, tx, ty);
            float ex = tx - G.pl.x, ey = ty - G.pl.y, l = sqrtf(ex * ex + ey * ey) + 1e-4f, st = 2.0f;
            int hitsBefore = G.pl.hits; float inv = G.pl.invuln;
            G.pl.invuln = 0;
            gameUpdate(1 / 60.0f, ex / l * tmin(st, l), ey / l * tmin(st, l));
            if (G.pl.hits > hitsBefore) touching++;
            if ((v == 4 || v == 7 || v == 9) && !bentShot && frames > 60) {
                float a0 = atan2f(G.pl.y - G.pl.jy[0], G.pl.x - G.pl.jx[0]), a1 = atan2f(G.pl.jy[0] - G.pl.jy[1], G.pl.jx[0] - G.pl.jx[1]);
                if (fabsf(wrapAngle(a0 - a1)) > 0.6f) { bentShot = true; drawWorld(5); shot(fmt("bend_%d", v).c_str()); }
            }
            G.pl.invuln = inv * 0;
            frames++;
        }
        LOG("vehicle %-14s: one leg down the middle of the Hairpin Hell road = %d frames, hurt on %d of them, smashed %d", vehName(v), frames, touching, G.smashed);
        drawWorld(5); shot(fmt("vehicle_%d", v).c_str());
    }
    // is every stage actually beatable? a careful bot that can get hurt plays each one a few times
    for (int si = 0; si < NSTAGES; si++) {
        int wins = 0; int causes[HURT_N] = {}; float tsum = 0; int hearts = 0, smashSum = 0;
        for (int run = 0; run < 4; run++) {
            StageDef d = CAMPAIGN[si]; d.seed += run * 7777;
            gameStart(d, si, false, 0, 0, 0); setScene(SC_PLAY); G.bot = true;
            float t = 0;
            while (!G.failed && !G.cleared && t < d.timeLimit + 2) { float dx = 0, dy = 0; if (G.countdown <= 0) botDelta(1 / 60.0f, dx, dy, 120); gameUpdate(1 / 60.0f, dx, dy); t += 1 / 60.0f; }
            if (G.cleared) { wins++; tsum += t; hearts += G.hearts; }
            for (int c = 0; c < HURT_N; c++) causes[c] += G.hurtBy[c];
            smashSum += G.smashed;
        }
        std::string cs; for (int c = 0; c < HURT_N; c++) if (causes[c]) cs += fmt(" %s=%d", HURT_NAMES[c], causes[c]);
        LOG("mortal %2d %-15s %-14s won %d/4  avg time %.1f  hearts left %d  smashed %d  hits:%s", si + 1, CAMPAIGN[si].name, vehName(CAMPAIGN[si].veh), wins, wins ? tsum / wins : 0.0f, hearts, smashSum, cs.c_str());
    }
    // a non-invincible bot on stage 2 to see that hits and failing work
    startStage(1); setScene(SC_PLAY); G.bot = true;
    for (int i = 0; i < 60 * 80 && !G.failed && !G.cleared; i++) { float dx = 0, dy = 0; if (G.countdown <= 0) botDelta(1 / 60.0f, dx, dy, 260); gameUpdate(1 / 60.0f, dx, dy); }
    LOG("mortal bot stage 2: cleared=%d failed=%d reason=%d hearts=%d hits=%d laps=%d", (int)G.cleared, (int)G.failed, G.failReason, G.hearts, G.pl.hits, G.pl.lap);
    G.endT = 2; setScene(SC_FAIL); appFrame(1 / 60.0f, 0, 0); shot("fail");
    // endless samples
    int lv[3] = { 6, 13, 20 };
    for (int k = 0; k < 3; k++) {
        startEndless(lv[k], 0, 0); setScene(SC_PLAY); G.bot = true; G.invincible = true;
        for (int i = 0; i < 60 * 9; i++) { float dx = 0, dy = 0; if (G.countdown <= 0) botDelta(1 / 60.0f, dx, dy, 175); gameUpdate(1 / 60.0f, dx, dy); }
        drawWorld(9); drawHUD(9); shot(fmt("endless_%02d", lv[k]).c_str());
        LOG("endless %d: %s boss=%d laps=%d hits=%d", lv[k], G.sd.name, G.sd.boss, G.pl.lap, G.pl.hits);
    }
    setScene(SC_OPTIONS); INP.ax = 400; INP.ay = 110; appFrame(1 / 60.0f, 0, 0); shot("options");
    LOG("done");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    fontInit(); stagesInit();
    if (cmd && strstr(cmd, "--shots")) { saveDefaults(); runShots(); return 0; }
    std::string dir = exeDir();
    snprintf(g_savePath, sizeof g_savePath, "%snooper.sav", dir.c_str());
    snprintf(g_logPath, sizeof g_logPath, "%snooper.log", dir.c_str());
    saveLoad();
    SetProcessDPIAware();
    WNDCLASSW wc = {}; wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.lpszClassName = L"nooper"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassW(&wc);
    RECT r = { 0, 0, W * 2, H * 2 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowW(L"nooper", L"nooper", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!vkInit(hi, g_hwnd)) {
        MessageBoxA(g_hwnd, fmt("Vulkan could not start: %s", g_vkErr).c_str(), "nooper", MB_ICONERROR);
        return 1;
    }
    audioInit(); applyAudioSettings();
    if (SV.fullscreen) { SV.fullscreen = 0; toggleFullscreen(g_hwnd); }
    LARGE_INTEGER fq, last; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last);
    while (!g_quit) {
        MSG msg;
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now);
        float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now;
        dt = tclamp(dt, 0.0001f, 0.05f);
        // pointer in game pixels (menus)
        POINT cp; GetCursorPos(&cp); ScreenToClient(g_hwnd, &cp);
        INP.ax = (cp.x - V.vpx) / V.vps; INP.ay = (cp.y - V.vpy) / V.vps;
        // relative motion (racing): how far the Windows cursor moved since last frame (so Windows pointer speed
        // and acceleration apply exactly as on the desktop), then it is put back in the middle of the window.
        // Converted from screen pixels to game pixels, so the car travels exactly as far as the cursor would.
        float mdx = 0, mdy = 0;
        bool want = wantCapture() && g_active;
        RECT cr; GetClientRect(g_hwnd, &cr); POINT tl = { cr.left, cr.top }, br = { cr.right, cr.bottom };
        ClientToScreen(g_hwnd, &tl); ClientToScreen(g_hwnd, &br);
        POINT center = { (tl.x + br.x) / 2, (tl.y + br.y) / 2 };
        if (want) {
            RECT clip = { tl.x, tl.y, br.x, br.y }; ClipCursor(&clip);
            POINT now2; GetCursorPos(&now2);
            if (g_captured) { mdx = (now2.x - center.x) / V.vps; mdy = (now2.y - center.y) / V.vps; }
            SetCursorPos(center.x, center.y);
            g_captured = true;
        } else releaseCapture();
        g_rawdx = g_rawdy = 0;
        mdx *= SV.sens; mdy *= SV.sens;
        appFrame(dt, mdx, mdy);
        INP.click = false; INP.esc = false; memset(INP.key, 0, sizeof INP.key);
        if (g_fsReq) { g_fsReq = false; toggleFullscreen(g_hwnd); }
        if (g_quitReq) break;
        if (IsIconic(g_hwnd)) { Sleep(16); continue; }
        vkPresentFrame();
    }
    releaseCapture();
    saveWrite();
    return 0;
}
