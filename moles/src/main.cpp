// MOLES: a mole, a deep hill made of 1-bit masks, and what lives in its caves. Window, input, menus and the main loop.
#include "base.h"
#include "theme.h"
#include "terrain.h"
#include "net.h"
#include "draw.h"
#include "skull.h"
#include "centipede.h"
#include "sky.h"
#include "moonlight.h"
#include "audio.h"
#include "game.h"
#include "vk.h"

static HWND g_wnd; static bool g_down[256], g_hit[256], g_lmb, g_rmb, g_mmb, g_lmbHit, g_rmbHit, g_lmbUp, g_quit, g_full; static int g_wheel, g_curX = W / 2, g_curY = H / 2;
static WINDOWPLACEMENT g_place = { sizeof(WINDOWPLACEMENT) };
enum { M_TITLE, M_PLAY, M_PAUSE, M_HELP, M_DEV, M_LOBBY, M_EDIT };
static int g_mode = M_TITLE, g_back2 = M_TITLE, g_backDev = M_TITLE; static uint32_t g_seed = 1;
#include "dev.h"

static void fullscreen() {
    g_full = !g_full; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (g_full) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_place); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_place); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); }
}
// The lines one can type into: your name, the address of the host, and in the editor the name of the level
static int g_field = -1; static char g_addr[64] = ""; static Level g_ed;
static void typeChar(int c) {
    if (g_field < 0 || g_mode != (g_field == 2 ? M_EDIT : M_LOBBY)) return; char* s = g_field == 2 ? g_ed.name : g_field ? g_addr : g_selfName; size_t room = g_field == 1 ? sizeof g_addr - 1 : 15, n = strlen(s);
    auto add = [&](int ch) { if (ch < (g_field == 1 ? 33 : 32) || ch > 126 || n >= room) return; s[n++] = (char)ch; s[n] = 0; };
    if (c == 8) { if (n) s[n - 1] = 0; return; } if (c != 22) { add(c); return; }   // Ctrl+V
    if (!OpenClipboard(g_wnd)) return; if (HANDLE d = GetClipboardData(CF_TEXT)) if (const char* p = (const char*)GlobalLock(d)) { s[n = 0] = 0; for (; *p; p++) add((u8)*p); GlobalUnlock(d); } CloseClipboard();
}
static void pump();
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CHAR: typeChar((int)w); return 0;
    case WM_ENTERSIZEMOVE: case WM_ENTERMENULOOP: SetTimer(h, 1, 10, 0); return 0;   // while the window is dragged, the match goes on
    case WM_EXITSIZEMOVE: case WM_EXITMENULOOP: KillTimer(h, 1); return 0;
    case WM_TIMER: pump(); return 0;
    case WM_CLOSE: case WM_DESTROY: g_quit = true; return 0;
    case WM_KEYDOWN: if (w < 256) { if (!(l & (1 << 30))) g_hit[w] = true; g_down[w] = true; } if (w == VK_F11 && !(l & (1 << 30))) fullscreen(); return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN && !(l & (1 << 30))) { fullscreen(); return 0; } break;
    case WM_SYSCHAR: return 0;
    case WM_KEYUP: if (w < 256) g_down[w] = false; return 0;
    case WM_KILLFOCUS: memset(g_down, 0, sizeof g_down); g_lmb = g_rmb = g_mmb = false; if (g_mode == M_PLAY && !g_me.dead) g_mode = M_PAUSE; return 0;
    case WM_LBUTTONDOWN: g_lmb = g_lmbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_lmb = false; g_lmbUp = true; if (!g_rmb) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: g_mmb = true; return 0;
    case WM_MBUTTONUP: g_mmb = false; return 0;
    case WM_RBUTTONDOWN: g_rmb = g_rmbHit = true; SetCapture(h); return 0;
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
static int g_setMap = 0, g_setLimit = 20, g_setBots = 0;   // what the next match is going to be; g_setBots: when hosting
// The maps one can pick: the built-in ones, then the painted ones in levels\.
static int mapCount() { return ISLEMAPS + (int)g_levels.size(); }
static const char* mapTitle(int i) { if (i < ISLEMAPS) return ISLEMAP[i].name; i -= ISLEMAPS; return i < (int)g_levels.size() && g_levels[i].name[0] ? g_levels[i].name : "Unnamed level"; }
static int nextMap() { int at = g_isleMap; if (at == OWNMAP) { at = -1; u32 h = levelHash(g_level); for (size_t i = 0; i < g_levels.size(); i++) if (levelHash(g_levels[i]) == h) at = ISLEMAPS + (int)i; } return (at + 1) % mapCount(); }
static std::string g_netPath;
static void netSettings(bool save) {   // moles_net.txt next to the exe: one thing per line
    if (g_netPath.empty()) return; FILE* f = fopen(g_netPath.c_str(), save ? "wb" : "rb"); if (!f) return; if (save) fprintf(f, "%s\n%s\n%d %d %d\n", g_selfName, g_addr, g_setMap, g_setLimit, g_setBots);
    else { char a[128] = "", b[128] = ""; int m = 0, l = 20, n = 0; auto cut = [](char* s) { s[strcspn(s, "\r\n")] = 0; for (char* p = s; *p; p++) if (*p < 32 || *p > 126) *p = '?'; }; if (fgets(a, sizeof a, f) && fgets(b, sizeof b, f) && fscanf(f, "%d %d %d", &m, &l, &n) == 3) { cut(a); cut(b); snprintf(g_selfName, 16, "%s", a); snprintf(g_addr, sizeof g_addr, "%s", b); g_setMap = tclamp(m, 0, mapCount() - 1); g_setLimit = tclamp(l, 1, 100); g_setBots = tclamp(n, 0, PLAYERS - 1); } } fclose(f);
}
static void keepLook() { if (!g_isles) { g_wasTheme = g_theme; g_wasHero = g_hero; } }
static bool g_fromEdit = false;   // the match was started in the editor
static void beginMatch(int bots) { g_fromEdit = false; keepLook(); g_theme = 1; g_hero = 1; g_isles = true; g_limit = g_setLimit; g_bots = bots; newGame(mapSeed(g_isleMap)); g_mode = M_PLAY; g_why[0] = 0; }
static void startIsles(int bots) { g_setMap = tclamp(g_setMap, 0, mapCount() - 1); netSettings(true); if (g_setMap < ISLEMAPS) g_isleMap = g_setMap; else { g_level = g_levels[g_setMap - ISLEMAPS]; g_isleMap = OWNMAP; } beginMatch(bots); }
static void toTitle() {
    g_fromEdit = false; if (g_isles) { leaveGame(""); g_isles = false; g_meP = &g_me0; g_bodyP = &g_body0; g_self = 0; g_madeMap = -1; g_gibs.clear(); g_theme = g_wasTheme; g_hero = g_wasHero; newGame(g_seed); } g_mode = M_TITLE;
}
static void nextSeed() { g_seed = g_seed * 1103515245u + 12345u + GetTickCount(); }
static bool buttonAt(int x, int y, int w, const char* s) {
    bool h = g_curX >= x && g_curX < x + w && g_curY >= y && g_curY < y + 22; barBox(x, y, w, 22); if (h) { rectFill(x + 1, y + 1, w - 2, 20, PURPLE); rectBlend(x + 1, y + 1, w - 2, 20, GRAPE, 0.5f); rectLine(x, y, w, 22, YELLOW); }
    textC(x + w / 2, y + 7, s, h ? YELLOW : WHITE); if (h && g_lmbHit) { g_lmbHit = false; sfx(S_CLICK); return true; } return false;
}
static bool button(int y, const char* s) { return buttonAt(W / 2 - 95, y, 190, s); }
static int nextLimit(int l) { static const int L[6] = { 5, 10, 15, 20, 30, 50 }; for (int v : L) if (v > l) return v; return L[0]; }
static void typeField(int id, int x, int y, int w, const char* s, const char* empty, float time) {
    bool on = g_field == id; if (g_lmbHit && over(x, y, w, 22)) { g_field = id; on = true; g_lmbHit = false; } rectFill(x, y, w, 22, TK(0)); rectLine(x, y, w, 22, on ? TK(7) : TK(3)); std::string t = s; while (t.size() && textW(t.c_str()) > w - 20) t.erase(0, 1);
    text(x + 8, y + 7, t.empty() && !on ? empty : t.c_str(), t.empty() && !on ? TK(4) : TK(7)); if (on && fmodf(time, 1) < .55f) rectFill(x + 10 + textW(t.c_str()), y + 5, 1, 12, TK(7));
}
static void tryJoin(const char* where) { netSettings(true); g_field = -1; keepLook(); joinGame(where); }
#include "editor.h"
// Where a match in the archipelago is set up: alone with bots, as a host, or as a guest
static void drawLobby(float time) {
    rectBlend(0, 0, W, H, INK, 0.5f); titleBars(W / 2, 26, "Archipelago", 3, time); const int A = 104, B = 346, BW = 190;
    if (g_net == NET_JOINING || g_net == NET_CLIENT) { textC(W / 2, 150, "Connecting...", TK(7)); if (button(180, "Cancel")) leaveGame(""); return; }
    bool away = g_lmbHit; text(A, 84, "Play here", TK(7)); text(B, 84, "Join somebody", TK(7));
    if (buttonAt(A, 102, BW, fmt("Map: %s", mapTitle(g_setMap)).c_str())) g_setMap = (g_setMap + 1) % mapCount();
    if (buttonAt(A, 128, BW, fmt("Kills to win: %d", g_setLimit).c_str())) g_setLimit = nextLimit(g_setLimit);
    if (buttonAt(A, 154, BW, "Bot match, 7 bots")) { leaveGame(""); startIsles(7); return; }
    if (buttonAt(A, 190, BW, fmt("Bots when hosting: %d", g_setBots).c_str())) g_setBots = (g_setBots + 1) % PLAYERS;
    if (buttonAt(A, 216, BW, "Host a game")) { if (hostGame()) { startIsles(g_setBots); return; } }
    typeField(0, B, 102, BW, g_selfName, "Your name", time); typeField(1, B, 128, BW, g_addr, "Address of the host", time);
    if (buttonAt(B, 154, BW, "Join") && g_addr[0]) { tryJoin(g_addr); return; }
    text(B, 194, "Games on this network", TK(6)); int y = 210; for (auto& s : g_seen) { char ip[32] = ""; inet_ntop(AF_INET, &s.a.sin_addr, ip, sizeof ip); if (buttonAt(B, y, BW, fmt("%s, %d of 8", s.name, s.players).c_str())) { tryJoin(fmt("%s:%d", ip, ntohs(s.a.sin_port)).c_str()); return; } y += 26; } if (g_seen.empty()) text(B, y, "None found so far", TK(4));
    if (g_why[0]) textC(W / 2, 318, g_why, TK(7)); if (button(284, "Back")) { netSettings(true); leaveGame(""); g_field = -1; g_mode = M_TITLE; } if (away && g_lmbHit) g_field = -1;
}
static void islePause() {   // the match goes on behind it
    bool host = isHost(); int y = 84; auto next = [&] { int at = y; y += 24; return at; };
    if (button(next(), "Resume")) g_mode = M_PLAY;
    if (g_fromEdit && g_net == NET_OFF && button(next(), "Back to the editor")) { edBack(); return; }
    if (host) {
        if (button(next(), fmt("Map: %s", mapName(g_isleMap)).c_str())) { g_setMap = nextMap(); if (g_setMap < ISLEMAPS) queueMatch(g_setMap, g_limit); else queueMatch(OWNMAP, g_limit, &g_levels[g_setMap - ISLEMAPS]); netSettings(true); }
        if (button(next(), fmt("Kills to win: %d", g_limit).c_str())) { g_setLimit = nextLimit(g_limit); queueMatch(g_isleMap, g_setLimit); netSettings(true); }
        if (button(next(), fmt("Bots: %d", g_bots).c_str())) g_bots = (g_bots + 1) % PLAYERS;
        if (button(next(), "New match")) { queueMatch(g_isleMap, g_limit); g_mode = M_PLAY; }
    }
    if (button(next(), fmt("Soil: %s", ZONE_NAME[g_isleSoil] + 4).c_str())) setSoil((g_isleSoil + 1) % ZONES);   // without "The ". What you see only, nobody else
    if (button(next(), fmt("Sky: %s", SKY_NAME[g_isleSky]).c_str())) g_isleTint = g_isleSky = (g_isleSky + 1) % SKIES;
    if (g_net == NET_HOST) { int r = g_router; if (button(next(), r == 0 ? "Open the port in the router" : r == 1 ? "Asking the router" : r == 2 ? "Router port is open" : "Router said no")) openRouter(); }
    if (button(next(), "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
    if (button(next(), g_net == NET_HOST ? "End the game" : host ? "Main menu" : "Leave the game")) { toTitle(); return; }
    if (g_net == NET_HOST) { static std::string ip = netMyAddress(); y += 6; textC(W / 2, y, fmt("Same network: %s", ip.c_str()).c_str(), TK(6)); textC(W / 2, y + 15, g_router == 2 && g_outside[0] ? fmt("Internet: %s", g_outside).c_str() : fmt("From the internet: UDP port %d has to be open", NET_PORT).c_str(), TK(6)); }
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
        if (button(176, "Archipelago")) { scanLevels(); g_setMap = tclamp(g_setMap, 0, mapCount() - 1); g_mode = M_LOBBY; g_why[0] = 0; g_lmbHit = false; return; }
        if (button(202, "Level editor")) { scanLevels(); edNew(); g_lmbHit = false; drawEditor(time); return; }
        if (button(228, g_theme ? "Theme: Graveyard" : "Theme: Mole hill")) { g_theme ^= 1; newGame(g_seed); }
        if (button(254, "New map")) { nextSeed(); newGame(g_seed); }
        if (button(280, "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
        if (button(306, "Quit")) g_quit = true;
    } else if (g_mode == M_LOBBY) drawLobby(time);
    else if (g_mode == M_EDIT) drawEditor(time);
    else if (g_mode == M_PAUSE) {
        rectBlend(0, 0, W, H, INK, 0.5f); if (g_isles) { titleBars(W / 2, 26, "Archipelago", 3, time); islePause(); return; } titleBars(W / 2, 80, "Paused", 3, time);
        if (button(150, "Resume")) g_mode = M_PLAY;
        if (button(176, "Restart this map")) startGame();
        if (button(202, "New map")) { nextSeed(); startGame(); return; }
        if (button(228, "How to play")) { g_back2 = g_mode; g_mode = M_HELP; }
        if (button(254, "Main menu")) toTitle();
    } else if (g_mode == M_HELP) {
        rectBlend(0, 0, W, H, INK, 0.5f); rectFill(60, 12, W - 120, 332, INK); rectLine(60, 12, W - 120, 332, PURPLE); textC(W / 2, 22, "How to play", YELLOW, 2);
        static const char* const L[][2] = { { "A D", "Walk" }, { "Space", "Jump, or let go of the rope" }, { "Mouse", "Aim and look around" }, { "Right mouse", "Dig with your claws, any direction. Climbs earth walls too" }, { "Left mouse", "Use the weapon or tool. Hold to throw harder" }, { "1 - 0, wheel", "Pick a weapon or tool" }, { "W S", "Climb or lower yourself on the rope" }, { "F11", "Full screen" } };
        if (g_isles) {
            static const char* const I[][2] = { { "Space", "Hold to eat toward the mouse" }, { "Left mouse", "Drill rocket" }, { "Right mouse", "Grenade. It bounces and blows up after 2 seconds" }, { "A D", "Walk, steer in the air" }, { "W", "Jump" }, { "Tab", "Score" }, { "Esc", "Menu. The match goes on meanwhile" } };
            static const char* const TI[] = { "A direct hit kills. A blast takes up to 75 of your 100 health.", "Your own shots only push you.", "Every bite of fresh soil makes you faster, up to 6 times.", "Leave the soil and you keep all of that speed.", "Soil that nobody is looking at grows back at once.", "The lake drowns you and takes one kill off your score." };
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
#include "server.h"

// The clock. In the archipelago the match never stops: not for menus, not while the window is dragged or minimized
static LARGE_INTEGER g_freq, g_t0; static double g_acc, g_time; static Input g_in;
static double passed() { LARGE_INTEGER t; QueryPerformanceCounter(&t); double dt = tmin(0.1, (double)(t.QuadPart - g_t0.QuadPart) / g_freq.QuadPart); g_t0 = t; g_time += dt; g_acc += dt; return dt; }
static void runIsles() {
    netPoll(); static bool guest = false; if (g_net == NET_CLIENT && g_joined && g_mode == M_LOBBY) { g_mode = M_PLAY; g_field = -1; guest = true; g_acc = 0; }
    if (guest && g_net != NET_CLIENT) { guest = false; if (g_isles) { std::string why = g_why; toTitle(); snprintf(g_why, sizeof g_why, "%s", why.c_str()); g_mode = why.empty() ? M_TITLE : M_LOBBY; } }
    if (!g_isles) return; if (g_mode != M_PLAY) { Input n; n.tx = g_mx; n.ty = g_my; g_in = n; }
    while (g_isles && g_acc >= 1 / 60.0) { g_acc -= 1 / 60.0; if (g_mode == M_PLAY) { g_in.tx = g_curX + g_camX; g_in.ty = g_curY + g_camY; } tickGame(g_in); g_in.press = g_in.jump = g_in.release = false; g_in.sel = -1; }
}
static void pump() { passed(); if (g_mode != M_EDIT && (g_isles || g_net != NET_OFF)) runIsles(); else g_acc = 0; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
#ifdef _MSC_VER
    _set_FMA3_enable(0);   // sinf and its friends give the same result on every processor, and so every PC makes the same map
#endif
    if (strstr(cmd, "--server")) { initTheme(); return runServer(cmd); }
    initFont(); initTheme();
    if (const char* g = strstr(cmd, "--guest")) return runGuest(atoi(g + 7)); if (strstr(cmd, "--test")) return runTests();
    { char p[MAX_PATH] = ""; GetModuleFileNameA(0, p, MAX_PATH); if (char* e = strrchr(p, '\\')) { e[1] = 0; g_devPath = std::string(p) + "moles_dev.txt"; devLoad(); g_levelDir = std::string(p) + "levels\\"; scanLevels(); g_netPath = std::string(p) + "moles_net.txt"; netSettings(false); } }
    SetProcessDPIAware(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "moles"; wc.hIcon = LoadIconA(0, (LPCSTR)IDI_APPLICATION); RegisterClassA(&wc);
    int k = tmax(1, tmin((GetSystemMetrics(SM_CXSCREEN) - 80) / W, (GetSystemMetrics(SM_CYSCREEN) - 120) / H)); RECT r = { 0, 0, W * k, H * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    int ww = r.right - r.left, wh = r.bottom - r.top; g_wnd = CreateWindowA("moles", "Moles", WS_OVERLAPPEDWINDOW, (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, tmax(0, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2 - 16), ww, wh, 0, 0, hi, 0);
    if (!vkInit(hi, g_wnd)) { MessageBoxA(g_wnd, g_vkErr, "Moles needs Vulkan", MB_ICONERROR); return 1; }
    audioInit(); QueryPerformanceFrequency(&g_freq); QueryPerformanceCounter(&g_t0);
    g_seed = (uint32_t)g_t0.QuadPart | 1; newGame(g_seed); ShowWindow(g_wnd, SW_SHOW); double &acc = g_acc, &time = g_time; Input& in = g_in; bool fromMenu = false;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        lockCursor();
        if (IsIconic(g_wnd)) { Sleep(5); pump(); continue; }
        passed(); if (g_mode == M_LOBBY) { lookAround(); if (g_hit[VK_RETURN] && g_field == 1 && g_addr[0] && g_net == NET_OFF) tryJoin(g_addr); if (g_hit[VK_TAB]) g_field = g_field == 0; }
        if (g_mode == M_DEV) { if (g_hit[VK_F1] || g_hit[VK_ESCAPE]) { g_mode = g_backDev; if (g_devDirty) devSave(); g_devDirty = false; g_hit[VK_ESCAPE] = false; } }
        else if (g_hit[VK_F1] && g_theme && !g_isles) { g_backDev = g_mode; g_mode = M_DEV; }
        if (g_hit[VK_ESCAPE]) { if (g_mode == M_EDIT) edEscape(); else if (g_mode == M_PLAY) g_mode = M_PAUSE; else if (g_mode == M_PAUSE) g_mode = M_PLAY; else if (g_mode == M_HELP) g_mode = g_back2; else if (g_mode == M_LOBBY) { bool asking = g_net != NET_OFF; leaveGame(""); g_field = -1; if (!asking) { netSettings(true); g_mode = M_TITLE; } } }
        g_showScore = g_down[VK_TAB]; if (g_mode != M_PLAY && g_mode != M_EDIT && (g_isles || g_mode == M_LOBBY)) runIsles();
        if (g_mode == M_PLAY) {
            // a click that closed a menu must not fire the weapon as well
            if (fromMenu && !g_lmb) fromMenu = false;
            if (g_lmbHit && !fromMenu) in.press = true;
            in.mx = (g_down['D'] || g_down[VK_RIGHT]) - (g_down['A'] || g_down[VK_LEFT]); in.up = g_down['W'] || g_down[VK_UP]; in.down = g_down['S'] || g_down[VK_DOWN]; in.fire = (g_lmb && !fromMenu) || in.press; in.dig = g_isles ? g_down[VK_SPACE] : g_rmb;
            if (g_hit[VK_SPACE]) in.jump = true; if (g_lmbUp) in.release = true;
            for (int i = 0; i < WEAPONS; i++) if (g_hit['0' + (i + 1) % 10]) in.sel = i;
            if (g_wheel) in.sel = ((in.sel >= 0 ? in.sel : g_wep) + g_wheel % WEAPONS + WEAPONS) % WEAPONS;
            in.alt = g_rmb && !fromMenu; if (g_isles) runIsles(); else while (acc >= 1 / 60.0) { acc -= 1 / 60.0; in.tx = g_curX + g_camX; in.ty = g_curY + g_camY; tickGame(in); in.press = in.jump = in.release = false; in.sel = -1; }
            g_seeAll = false; drawWorld((float)time); drawHud();
            if (g_me.dead && g_deadT > 50 && !g_isles) {
                textC(W / 2, 100, g_theme ? "Dust to dust" : "The hill got you", PINK, 3);
                if (button(160, "Back to the surface")) { respawn(); fromMenu = true; in = Input(); }
                if (button(186, "New map")) { nextSeed(); startGame(); fromMenu = true; in = Input(); }
                if (button(212, "Main menu")) g_mode = M_TITLE;
            }
        } else { if (!g_isles || g_mode == M_EDIT) acc = 0; in = Input(); g_seeAll = g_mode == M_TITLE || g_mode == M_LOBBY || (g_mode == M_HELP && g_back2 == M_TITLE) || (g_mode == M_DEV && (g_backDev == M_TITLE || (g_backDev == M_HELP && g_back2 == M_TITLE))); if (g_mode != M_TITLE && g_mode != M_EDIT) drawWorld((float)time); drawMenu((float)time); fromMenu = true; }
        drawCursor(g_curX, g_curY); paintRest(hudZone());
        memset(g_hit, 0, sizeof g_hit); g_lmbHit = g_rmbHit = g_lmbUp = false; g_wheel = 0;
        vkPresentFrame();
    }
    edKeep(); leaveGame(""); ClipCursor(0); if (V.dev) vkDeviceWaitIdle(V.dev); audioQuit(); return 0;
}
