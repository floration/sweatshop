// MOLES: a mole, a deep hill made of 1-bit masks, and what lives in its caves. Window, input, menus and the main loop.
#include "base.h"
#include "theme.h"
#include "terrain.h"
#include "draw.h"
#include "skull.h"
#include "centipede.h"
#include "sky.h"
#include "moonlight.h"
#include "audio.h"
#include "game.h"
#include "vk.h"

static HWND g_wnd; static bool g_down[256], g_hit[256], g_lmb, g_rmb, g_lmbHit, g_lmbUp, g_quit, g_full; static int g_wheel, g_curX = W / 2, g_curY = H / 2;
static WINDOWPLACEMENT g_place = { sizeof(WINDOWPLACEMENT) };
enum { M_TITLE, M_PLAY, M_PAUSE, M_HELP, M_DEV };
static int g_mode = M_TITLE, g_back2 = M_TITLE, g_backDev = M_TITLE; static uint32_t g_seed = 1;
#include "dev.h"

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
    case WM_KILLFOCUS: memset(g_down, 0, sizeof g_down); g_lmb = g_rmb = false; if (g_mode == M_PLAY && !g_me.dead) g_mode = M_PAUSE; return 0;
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

// While playing, the mouse can't leave the window. Menus, alt-tab and minimizing set it free. The self-test never gets here
static void lockCursor() {
    static bool locked = false; bool want = g_mode == M_PLAY && GetForegroundWindow() == g_wnd && !IsIconic(g_wnd); if (!want) { if (locked) ClipCursor(0); locked = false; return; }
    RECT r, now; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); if (!GetClipCursor(&now) || !EqualRect(&r, &now)) ClipCursor(&r); locked = true;
}

static void startGame() { newGame(g_seed); g_mode = M_PLAY; }
// The archipelago is always the graveyard's centipede. The main menu gets back whatever was picked there before
static int g_wasTheme = 1, g_wasHero = 0;
static void startIsles() { g_wasTheme = g_theme; g_wasHero = g_hero; g_theme = 1; g_hero = 1; g_isles = true; startGame(); }
static void toTitle() { if (g_isles) { g_isles = false; g_theme = g_wasTheme; g_hero = g_wasHero; newGame(g_seed); } g_mode = M_TITLE; }
static void nextSeed() { g_seed = g_seed * 1103515245u + 12345u + GetTickCount(); }
static bool button(int y, const char* s) {
    int w = 190, x = W / 2 - w / 2; bool h = g_curX >= x && g_curX < x + w && g_curY >= y && g_curY < y + 22; barBox(x, y, w, 22); if (h) { rectFill(x + 1, y + 1, w - 2, 20, PURPLE); rectBlend(x + 1, y + 1, w - 2, 20, GRAPE, 0.5f); rectLine(x, y, w, 22, YELLOW); }
    textC(W / 2, y + 7, s, h ? YELLOW : WHITE); if (h && g_lmbHit) { g_lmbHit = false; sfx(S_CLICK); return true; } return false;
}
// The character select: a card on either side of the menu with the character at twice its size. Only the chosen one moves
static const char* const HERO[2] = { "Skull spider", "Centipede" };
static const int CARD_X[2] = { 88, 436 }, CARD_Y = 150, CARD_W = 116, CARD_H = 126;
static void heroCard(int k, float time) {
    static const int PW = 57, PH = 50, UW = 100, UH = 80; static u32 under[UH][UW], pic[PH][PW]; const u32* S = SPIDER_PAL; int x = CARD_X[k], y = CARD_Y; bool on = g_hero == k, h = over(x, y, CARD_W, CARD_H); float t = on ? time : 0;
    for (int j = 0; j < UH; j++) memcpy(under[j], &FB[j * W], UW * 4);   // painted in the corner of the screen, with room for what sticks out
    for (int j = 0; j < PH; j++) for (int i = 0; i < PW; i++) { float dx = i - PW * .5f, dy = (j - PH * .5f) * 1.1f, v = 1.15f - sqrtf(dx * dx + dy * dy) / 27; pset(i, j, on && v > bayer8(i, j) / 64.f ? S[6] : S[3]); }
    bool blink = on && fmodf(t, 3.4f) < .1f;
    if (!k) { float ft[16]; spiderPose(ft, on ? t * 3 + .01f : 0); drawSpider(28, 28, 1, 0, ft, -1, .25f + sinf(t * .8f) * .5f, blink, false); }
    else { static Crawler c; poseCentipede(c, 25, 18, t); drawCentipede(c, 0, 0, false, .12f + sinf(t * .8f) * .22f, .35f + .35f * sinf(t * 2.1f), 0, blink, false, t); }
    for (int j = 0; j < PH; j++) memcpy(pic[j], &FB[j * W], PW * 4);
    for (int j = 0; j < UH; j++) memcpy(&FB[j * W], under[j], UW * 4);
    rectFill(x, y, CARD_W, CARD_H, TK(0)); for (int j = 0; j < PH * 2; j++) for (int i = 0; i < PW * 2; i++) pset(x + 1 + i, y + 1 + j, pic[j / 2][i / 2]);
    rectLine(x, y, CARD_W, CARD_H, on ? S[11] : h ? TK(7) : TK(3)); if (on) rectLine(x - 2, y - 2, CARD_W + 4, CARD_H + 4, S[11]);
    textC(x + CARD_W / 2, y + CARD_H - 18, HERO[k], TK(7)); if (clicked(x, y, CARD_W, CARD_H) && !on) { g_hero = k; layBody(g_body, g_me.x, g_me.y, g_me.face); }
}
static void drawMenu(float time) {
    if (g_mode == M_TITLE) {
        // the spider's title drifts down through all ten layers and back up
        g_camX = WW / 2 - W / 2 + sinf(time * 0.12f) * 560; g_camY = g_theme ? 90 + (0.5f - 0.5f * cosf(time * 0.045f)) * (WH - H - 110) : 110; g_shake = 0; drawWorld(time);
        titleBars(W / 2, 48, !g_theme ? "MOLES" : g_hero ? "CENTIPEDE" : "SPIDER", 6, time);
        if (g_theme) for (int k = 0; k < 2; k++) heroCard(k, time);
        if (button(150, "Start digging")) startGame();
        if (button(176, "Archipelago")) { startIsles(); return; }
        if (button(202, g_theme ? "Theme: Graveyard" : "Theme: Mole hill")) { g_theme ^= 1; newGame(g_seed); }
        if (button(228, "New map")) { nextSeed(); newGame(g_seed); }
        if (button(254, "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
        if (button(280, "Quit")) g_quit = true;
    } else if (g_mode == M_PAUSE) {
        rectBlend(0, 0, W, H, INK, 0.5f); titleBars(W / 2, 80, "Paused", 3, time);
        if (button(150, "Resume")) g_mode = M_PLAY;
        if (button(176, "Restart this map")) startGame();
        if (button(202, "New map")) { nextSeed(); startGame(); return; }
        int y = 228; if (g_isles) {   // what this map looks like. Everything dug so far stays
            if (button(228, fmt("Soil: %s", ZONE_NAME[g_isleSoil] + 4).c_str())) setSoil((g_isleSoil + 1) % ZONES);   // without "The "
            if (button(254, fmt("Sky: %s", SKY_NAME[g_isleSky]).c_str())) g_isleSky = (g_isleSky + 1) % SKIES; y = 280;
        }
        if (button(y, "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
        if (button(y + 26, "Main menu")) toTitle();
    } else if (g_mode == M_HELP) {
        rectBlend(0, 0, W, H, INK, 0.5f); rectFill(60, 12, W - 120, 332, INK); rectLine(60, 12, W - 120, 332, PURPLE); textC(W / 2, 22, "How to play", YELLOW, 2);
        static const char* const L[][2] = { { "A D", "Walk" }, { "Space", "Jump, or let go of the rope" }, { "Mouse", "Aim and look around" }, { "Right mouse", "Dig with your claws, any direction. Climbs earth walls too" }, { "Left mouse", "Use the weapon or tool. Hold to throw harder" }, { "1 - 0, wheel", "Pick a weapon or tool" }, { "W S", "Climb or lower yourself on the rope" }, { "F11", "Full screen" } };
        if (g_isles) {
            static const char* const I[][2] = { { "Space", "Hold to eat toward the mouse" }, { "Left mouse", "Drill rocket" }, { "A D", "Walk, steer in the air" }, { "W", "Jump" }, { "Esc", "Pause. Soil and sky are in that menu too" } };
            static const char* const TI[] = { "Every bite of fresh soil makes you faster, up to 6 times.", "Leave the soil and you keep all of that speed.", "Long stripes of soil are for picking it up.", "The faster you are, the wider you turn.", "Left and right the map goes on in a circle.", "The lake drowns you." };
            int y = 62; for (auto& r : I) { text(236 - textW(r[0]), y, r[0], YELLOW); text(252, y, r[1], WHITE); y += 19; } y += 12; for (auto t : TI) { textC(W / 2, y, t, SKY); y += 16; } if (button(y + 14, "Back")) g_mode = g_back2; return;
        }
        int y = 56; for (auto& r : L) { text(196 - textW(r[0]), y, r[0], YELLOW); text(212, y, r[1], WHITE); y += 17; }
        y += 8; static const char* const T[] = { "Get close to a cave and it shows up as a black patch. Dig in to see what is inside.", "What lives there sleeps until then, and comes after you right away.", "Digging costs 1 health, a shot 10, acid 50. Worms give some back. Crates hold ammo.", "Dug earth fills your bag. The Dirt Packer walls things off with it.", "Bright blue rock can't be dug or blown up." };
        static const char* const TB[] = { "Ten layers down to The Furnace. Caves show as black patches up close.", "Humans hide in them. Shoot or claw their rockets and grenades down.", "Digging costs 1 health, a shot 10, acid 50. Nothing gives it back.", "Dug earth fills your bag. The Bone Packer walls things off with it.", "Rock in a color its soil doesn't have can't be dug or blown up." };
        for (auto t : g_theme ? TB : T) { textC(W / 2, y, t, SKY); y += 15; }
        if (button(y + 8, "Back")) g_mode = g_back2;
    } else if (g_mode == M_DEV) { if (!drawDev(time)) g_mode = g_backDev; }
}

#include "tests.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    initFont(); initTheme();
    if (strstr(cmd, "--test")) return runTests();
    { char p[MAX_PATH] = ""; GetModuleFileNameA(0, p, MAX_PATH); if (char* e = strrchr(p, '\\')) { e[1] = 0; g_devPath = std::string(p) + "moles_dev.txt"; devLoad(); } }
    SetProcessDPIAware(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "moles"; wc.hIcon = LoadIconA(0, (LPCSTR)IDI_APPLICATION); RegisterClassA(&wc);
    int k = tmax(1, tmin((GetSystemMetrics(SM_CXSCREEN) - 80) / W, (GetSystemMetrics(SM_CYSCREEN) - 120) / H)); RECT r = { 0, 0, W * k, H * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    int ww = r.right - r.left, wh = r.bottom - r.top; g_wnd = CreateWindowA("moles", "Moles", WS_OVERLAPPEDWINDOW, (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, tmax(0, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2 - 16), ww, wh, 0, 0, hi, 0);
    if (!vkInit(hi, g_wnd)) { MessageBoxA(g_wnd, g_vkErr, "Moles needs Vulkan", MB_ICONERROR); return 1; }
    audioInit(); LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    g_seed = (uint32_t)t0.QuadPart | 1; newGame(g_seed); ShowWindow(g_wnd, SW_SHOW); double acc = 0, time = 0; Input in; bool fromMenu = false;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        lockCursor();
        if (IsIconic(g_wnd)) { Sleep(20); QueryPerformanceCounter(&t0); continue; }
        QueryPerformanceCounter(&t1); double dt = tmin(0.1, (double)(t1.QuadPart - t0.QuadPart) / f.QuadPart); t0 = t1; time += dt; acc += dt;
        if (g_mode == M_DEV) { if (g_hit[VK_F1] || g_hit[VK_ESCAPE]) { g_mode = g_backDev; if (g_devDirty) devSave(); g_devDirty = false; g_hit[VK_ESCAPE] = false; } }
        else if (g_hit[VK_F1] && g_theme && !g_isles) { g_backDev = g_mode; g_mode = M_DEV; }
        if (g_hit[VK_ESCAPE]) { if (g_mode == M_PLAY) g_mode = M_PAUSE; else if (g_mode == M_PAUSE) g_mode = M_PLAY; else if (g_mode == M_HELP) g_mode = g_back2; }
        if (g_mode == M_PLAY) {
            // a click that closed a menu must not fire the weapon as well
            if (fromMenu && !g_lmb) fromMenu = false;
            if (g_lmbHit && !fromMenu) in.press = true;
            in.mx = (g_down['D'] || g_down[VK_RIGHT]) - (g_down['A'] || g_down[VK_LEFT]); in.up = g_down['W'] || g_down[VK_UP]; in.down = g_down['S'] || g_down[VK_DOWN]; in.fire = (g_lmb && !fromMenu) || in.press; in.dig = g_isles ? g_down[VK_SPACE] : g_rmb;
            if (g_hit[VK_SPACE]) in.jump = true; if (g_lmbUp) in.release = true;
            for (int i = 0; i < WEAPONS; i++) if (g_hit['0' + (i + 1) % 10]) in.sel = i;
            if (g_wheel) in.sel = ((in.sel >= 0 ? in.sel : g_wep) + g_wheel % WEAPONS + WEAPONS) % WEAPONS;
            while (acc >= 1 / 60.0) { acc -= 1 / 60.0; in.tx = g_curX + g_camX; in.ty = g_curY + g_camY; tickGame(in); in.press = in.jump = in.release = false; in.sel = -1; }
            g_seeAll = false; drawWorld((float)time); drawHud();
            if (g_me.dead && g_deadT > 50 && !g_isles) {
                textC(W / 2, 100, g_theme ? "Dust to dust" : "The hill got you", PINK, 3);
                if (button(160, "Back to the surface")) { respawn(); fromMenu = true; in = Input(); }
                if (button(186, "New map")) { nextSeed(); startGame(); fromMenu = true; in = Input(); }
                if (button(212, "Main menu")) g_mode = M_TITLE;
            }
        } else { acc = 0; in = Input(); g_seeAll = g_mode == M_TITLE || (g_mode == M_HELP && g_back2 == M_TITLE) || (g_mode == M_DEV && (g_backDev == M_TITLE || (g_backDev == M_HELP && g_back2 == M_TITLE))); if (g_mode != M_TITLE) drawWorld((float)time); drawMenu((float)time); fromMenu = true; }
        drawCursor(g_curX, g_curY); paintRest(hudZone());
        memset(g_hit, 0, sizeof g_hit); g_lmbHit = g_lmbUp = false; g_wheel = 0;
        vkPresentFrame();
    }
    ClipCursor(0); if (V.dev) vkDeviceWaitIdle(V.dev); audioQuit(); return 0;
}
