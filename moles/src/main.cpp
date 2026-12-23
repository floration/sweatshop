// MOLES: turn-based mole artillery in ground made of 1-bit masks. Window, input, menus and the main loop.
#include "base.h"
#include "terrain.h"
#include "draw.h"
#include "audio.h"
#include "game.h"
#include "vk.h"

static HWND g_wnd; static bool g_down[256], g_hit[256], g_lmb, g_rmb, g_lmbHit, g_lmbUp, g_quit, g_full; static int g_wheel, g_curX = W / 2, g_curY = H / 2;
static WINDOWPLACEMENT g_place = { sizeof(WINDOWPLACEMENT) };
enum { M_TITLE, M_PLAY, M_PAUSE, M_HELP };
static int g_mode = M_TITLE, g_back2 = M_TITLE; static uint32_t g_seed = 1; static bool g_vsCpu = true;

static void fullscreen() {
    g_full = !g_full; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (g_full) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_place); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_place); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: case WM_DESTROY: g_quit = true; return 0;
    case WM_KEYDOWN: if (w < 256) { if (!(l & (1 << 30))) g_hit[w] = true; g_down[w] = true; } if (w == VK_F11 && !(l & (1 << 30))) fullscreen(); return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN && !(l & (1 << 30))) { fullscreen(); return 0; } break;
    case WM_SYSCHAR: return 0;
    case WM_KEYUP: if (w < 256) g_down[w] = false; return 0;
    case WM_KILLFOCUS: memset(g_down, 0, sizeof g_down); g_lmb = g_rmb = false; if (g_mode == M_PLAY && g_phase != PH_OVER) g_mode = M_PAUSE; return 0;
    case WM_LBUTTONDOWN: g_lmb = g_lmbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_lmb = false; g_lmbUp = true; if (!g_rmb) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_rmb = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_rmb = false; if (!g_lmb) ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: g_wheel += (short)HIWORD(w) > 0 ? -1 : 1; return 0;
    case WM_MOUSEMOVE: if (V.vps > 0) { g_curX = tclamp((int)(((short)LOWORD(l) - V.vpx) / V.vps), 0, W - 1); g_curY = tclamp((int)(((short)HIWORD(l) - V.vpy) / V.vps), 0, H - 1); } return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    }
    return DefWindowProcA(h, m, w, l);
}

static void startMatch(bool cpu) { g_vsCpu = cpu; newMatch(g_seed, false, cpu); g_mode = M_PLAY; }
static bool button(int y, const char* s) {
    int w = 190, x = W / 2 - w / 2; bool h = g_curX >= x && g_curX < x + w && g_curY >= y && g_curY < y + 22; barBox(x, y, w, 22); if (h) { rectFill(x + 1, y + 1, w - 2, 20, C(116, 78, 72)); rectLine(x, y, w, 22, C(255, 226, 150)); }
    textC(W / 2, y + 7, s, h ? C(255, 240, 190) : C(236, 214, 196)); if (h && g_lmbHit) { g_lmbHit = false; sfx(S_CLICK); return true; } return false;
}
static void drawMenu(float time) {
    if (g_mode == M_TITLE) {
        g_camX = WW / 2 - W / 2 + sinf(time * 0.12f) * 560; g_camY = 90; g_shake = 0; drawWorld(time);
        textO(W / 2, 48, "MOLES", C(255, 226, 150), 6);
        if (button(150, "1 player against the CPU")) startMatch(true);
        if (button(176, "2 players")) startMatch(false);
        if (button(202, "New map")) { g_seed = g_seed * 1103515245u + 12345u + GetTickCount(); newMatch(g_seed, false, true); }
        if (button(228, "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
        if (button(254, "Quit")) g_quit = true;
    } else if (g_mode == M_PAUSE) {
        rectBlend(0, 0, W, H, C(30, 20, 40), 0.55f); textO(W / 2, 80, "Paused", C(255, 226, 150), 3);
        if (button(150, "Resume")) g_mode = M_PLAY;
        if (button(176, "Restart this map")) startMatch(g_vsCpu);
        if (button(202, "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
        if (button(228, "Main menu")) g_mode = M_TITLE;
    } else if (g_mode == M_HELP) {
        rectBlend(0, 0, W, H, C(30, 20, 40), 0.72f); textO(W / 2, 22, "How to play", C(255, 226, 150), 2);
        static const char* const L[][2] = { { "A D", "Walk" }, { "Space", "Jump, or let go of the rope" }, { "Mouse", "Aim and look around" }, { "Right mouse", "Dig with your claws, any direction. Climbs earth walls too" }, { "Left mouse", "Use the weapon or tool. Hold to throw harder" }, { "1 - 9, wheel", "Pick a weapon or tool" }, { "W S", "Climb or lower yourself on the rope" }, { "Enter", "End your turn" }, { "F11", "Full screen" } };
        int y = 56; for (auto& r : L) { text(196 - textW(r[0]), y, r[0], C(255, 226, 150)); text(212, y, r[1], C(246, 236, 220)); y += 17; }
        y += 8; static const char* const T[] = { "Weapons 1-6 end your turn. Tools 7-9 and digging do not.", "Dug earth fills your bag. The Dirt Packer builds with it.", "Eat worms for +20 health. Gray rock can't be dug or blown up.", "Ground water drowns moles, and it rises late in the match." };
        for (auto t : T) { textC(W / 2, y, t, C(226, 204, 190)); y += 15; }
        if (button(y + 8, "Back")) g_mode = g_back2;
    }
}

#include "tests.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    initFont();
    if (strstr(cmd, "--test")) return runTests();
    SetProcessDPIAware(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "moles"; wc.hIcon = LoadIconA(0, (LPCSTR)IDI_APPLICATION); RegisterClassA(&wc);
    int k = tmax(1, tmin((GetSystemMetrics(SM_CXSCREEN) - 80) / W, (GetSystemMetrics(SM_CYSCREEN) - 120) / H)); RECT r = { 0, 0, W * k, H * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    int ww = r.right - r.left, wh = r.bottom - r.top; g_wnd = CreateWindowA("moles", "Moles", WS_OVERLAPPEDWINDOW, (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, tmax(0, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2 - 16), ww, wh, 0, 0, hi, 0);
    if (!vkInit(hi, g_wnd)) { MessageBoxA(g_wnd, g_vkErr, "Moles needs Vulkan", MB_ICONERROR); return 1; }
    audioInit(); LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    g_seed = (uint32_t)t0.QuadPart | 1; newMatch(g_seed, false, true); ShowWindow(g_wnd, SW_SHOW); double acc = 0, time = 0; Input in; bool fromMenu = false;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        if (IsIconic(g_wnd)) { Sleep(20); QueryPerformanceCounter(&t0); continue; }
        QueryPerformanceCounter(&t1); double dt = tmin(0.1, (double)(t1.QuadPart - t0.QuadPart) / f.QuadPart); t0 = t1; time += dt; acc += dt;
        if (g_hit[VK_ESCAPE]) { if (g_mode == M_PLAY) g_mode = g_phase == PH_OVER ? M_TITLE : M_PAUSE; else if (g_mode == M_PAUSE) g_mode = M_PLAY; else if (g_mode == M_HELP) g_mode = g_back2; }
        if (g_mode == M_PLAY) {
            // a click that closed a menu must not fire the weapon as well
            if (fromMenu && !g_lmb) fromMenu = false;
            bool lmb = g_lmb && !fromMenu; if (g_lmbHit && !fromMenu) {
                int slot = -1; if (g_curY >= H - 34 && !g_charging) for (int i = 0; i < WEAPONS; i++) if (g_curX >= slotX(i) && g_curX < slotX(i) + 29) slot = i;
                if (slot >= 0) { in.sel = slot; fromMenu = true; lmb = false; } else in.press = true;
            }
            in.mx = (g_down['D'] || g_down[VK_RIGHT]) - (g_down['A'] || g_down[VK_LEFT]); in.up = g_down['W'] || g_down[VK_UP]; in.down = g_down['S'] || g_down[VK_DOWN]; in.fire = lmb || in.press; in.dig = g_rmb;
            if (g_hit[VK_SPACE]) in.jump = true; if (g_lmbUp) in.release = true; if (g_hit[VK_RETURN]) in.skip = true;
            for (int i = 0; i < WEAPONS; i++) if (g_hit['1' + i]) in.sel = i;
            if (g_wheel) in.sel = ((in.sel >= 0 ? in.sel : g_wep) + g_wheel % WEAPONS + WEAPONS) % WEAPONS;
            while (acc >= 1 / 60.0) { acc -= 1 / 60.0; in.tx = g_curX + g_camX; in.ty = g_curY + g_camY; tickGame(in); in.press = in.jump = in.skip = false; in.release = false; in.sel = -1; }
            drawWorld((float)time); drawLabels(); drawHud(g_curX, g_curY);
            if (g_phase == PH_OVER) {
                textO(W / 2, 90, g_winner < 0 ? "Everyone is gone" : fmt("%s wins!", TEAM_NAME[g_winner]).c_str(), g_winner < 0 ? C(250, 240, 222) : TEAM_COL[g_winner], 3);
                if (button(170, "Play again on a new map")) { g_seed = g_seed * 1103515245u + 12345u; startMatch(g_vsCpu); }
                if (button(196, "Same map")) startMatch(g_vsCpu);
                if (button(222, "Main menu")) g_mode = M_TITLE;
            }
        } else { acc = 0; in = Input(); if (g_mode != M_TITLE && !(g_mode == M_HELP && g_back2 == M_TITLE)) { drawWorld((float)time); } else if (g_mode == M_HELP) drawWorld((float)time); drawMenu((float)time); fromMenu = true; }
        drawCursor(g_curX, g_curY);
        memset(g_hit, 0, sizeof g_hit); g_lmbHit = g_lmbUp = false; g_wheel = 0;
        vkPresentFrame();
    }
    if (V.dev) vkDeviceWaitIdle(V.dev); audioQuit(); return 0;
}
