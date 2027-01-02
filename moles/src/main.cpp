// MOLES: centipedes that eat their way through floating islands and shoot at each other, up to eight of them over the network.
// Window, input, menus and the main loop.
#include "base.h"
#include "theme.h"
#include "terrain.h"
#include "net.h"
#include "draw.h"
#include "centipede.h"
#include "sky.h"
#include "moonlight.h"
#include "audio.h"
#include "game.h"
#include "vk.h"

static HWND g_wnd; static bool g_down[258], g_hit[258], g_lmb, g_rmb, g_mmb, g_lmbHit, g_rmbHit, g_quit, g_full; static int g_wheel, g_curX = W / 2, g_curY = H / 2;   // g_curX, g_curY: the pixel of the 640x360 picture the mouse is on
static float g_mouseX = W / 2.f, g_mouseY = H / 2.f; static int g_crossX, g_crossY; static bool g_pin, g_any;   // the same exactly; the real pixel of the window; pin: stay where the click was; any: a key or a button came in
static WINDOWPLACEMENT g_place = { sizeof(WINDOWPLACEMENT) };
enum { M_TITLE, M_PLAY, M_PAUSE, M_HELP, M_EDIT, M_KEYS, M_SETTINGS };
static int g_mode = M_TITLE, g_back2 = M_TITLE;
#include "ui.h"
static void netSettings(bool save);
#include "keys.h"
#include "tunnel.h"
// The main menu has pages: first only "Press start", then the title with three buttons, and behind those playing and the options.
// Playing is joining; what a match of your own is going to be is one page further, behind Host
enum { P_START, P_MAIN, P_PLAY, P_OPTIONS, P_HOST };
static int g_page = P_START;
#include "logodata.h"
// The title: the forged logo (forgefonts.h made it, logodata.h keeps it as a picture), and a light that runs across its iron
static bool drawLogo(int cx, int cy, float time) {
    static Stamp s; static const int LW = LOGO_W; if (LW < 8) return false;
    if (!s.w) { s.w = LOGO_W; s.h = LOGO_H; s.px.assign((size_t)LOGO_W * LOGO_H, CLEAR); size_t at = 0; for (size_t i = 0; i < sizeof LOGO_PX && at < s.px.size(); i++) { if (LOGO_PX[i] == 255) { if (i + 1 < sizeof LOGO_PX) at += LOGO_PX[++i]; } else s.px[at++] = LOGO_PAL[LOGO_PX[i]]; } }
    const int X = cx - s.w / 2, Y = cy - s.h / 2; const float at = time * .16f;
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) { u32 c = s.px[y * s.w + x]; if (c == CLEAR) continue; float u = (x + y * .8f) / 620.f - at; u = fabsf(u - floorf(u + .5f)); const int up = (int)(3.6f * sat(1 - u / .035f) + bayer8(x, y) / 64.f * .8f); if (up) for (int i = 2; i < 8; i++) if (c == METAL[0][i]) { c = METAL[0][tmin(7, i + up)]; break; } pset(X + x, Y + y, c); }
    return true;
}
static void titleBack(float time) { drawTunnel(time, tclamp((g_mouseX - W / 2) / (W / 2), -1.f, 1.f), tclamp((g_mouseY - H / 2) / (H / 2), -1.f, 1.f)); }

static void fullscreen() {
    g_full = !g_full; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (g_full) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_place); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_place); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); }
}
static char g_addr[64] = ""; static Level g_ed;
static void typeChar(int c) {
    if (g_field < 0 || g_mode != (g_field == 2 ? M_EDIT : g_field == 0 ? M_SETTINGS : M_TITLE)) return; char* s = g_field == 2 ? g_ed.name : g_field ? g_addr : g_selfName; size_t room = g_field == 1 ? sizeof g_addr - 1 : 15, n = strlen(s);
    auto add = [&](int ch) { if (ch < (g_field == 1 ? 33 : 32) || ch > 126 || n >= room) return; s[n++] = (char)ch; s[n] = 0; };
    if (c == 8) { if (n) s[n - 1] = 0; return; } if (c != 22) { add(c); return; }   // Ctrl+V
    if (!OpenClipboard(g_wnd)) return; if (HANDLE d = GetClipboardData(CF_TEXT)) if (const char* p = (const char*)GlobalLock(d)) { s[n = 0] = 0; for (; *p; p++) add((u8)*p); GlobalUnlock(d); } CloseClipboard();
}
// ---- the mouse ----
static void crossAt(int x, int y) { g_crossX = tclamp(x, (int)V.vpx, (int)(V.vpx + W * V.vps) - 1); g_crossY = tclamp(y, (int)V.vpy, (int)(V.vpy + H * V.vps) - 1); }
static void mouseAt(int x, int y) { crossAt(x, y); g_mouseX = (g_crossX + .5f - V.vpx) / V.vps; g_mouseY = (g_crossY + .5f - V.vpy) / V.vps; g_curX = tclamp((int)g_mouseX, 0, W - 1); g_curY = tclamp((int)g_mouseY, 0, H - 1); }
// Asks Windows where it is right now. Messages about it are always a little old
static void readMouse(bool crossOnly) {
    POINT p; if (!GetCursorPos(&p)) return; if (GetCapture() != g_wnd && WindowFromPoint(p) != g_wnd) return; RECT r; GetClientRect(g_wnd, &r); ScreenToClient(g_wnd, &p); if (GetCapture() != g_wnd && !PtInRect(&r, p)) return;
    if (crossOnly) crossAt(p.x, p.y); else mouseAt(p.x, p.y);
}
static void pump();
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) { case WM_CHAR: case WM_KEYDOWN: case WM_KEYUP: case WM_LBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_RBUTTONUP: case WM_MOUSEWHEEL: g_any = true; break; case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: g_any = g_pin = true; mouseAt((short)LOWORD(l), (short)HIWORD(l)); break; }
    auto mouse = [&](int k, bool down) { g_down[k] = down; if (down) { g_hit[k] = true; SetCapture(h); } else if (!g_down[VK_LBUTTON] && !g_down[VK_RBUTTON] && !g_down[VK_MBUTTON] && !g_down[VK_XBUTTON1] && !g_down[VK_XBUTTON2]) ReleaseCapture(); };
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
    case WM_KILLFOCUS: memset(g_down, 0, sizeof g_down); g_lmb = g_rmb = g_mmb = false; if (g_mode == M_PLAY) g_mode = M_PAUSE; return 0;
    case WM_LBUTTONDOWN: g_lmb = g_lmbHit = true; mouse(VK_LBUTTON, true); return 0;
    case WM_LBUTTONUP: g_lmb = false; mouse(VK_LBUTTON, false); return 0;
    case WM_MBUTTONDOWN: g_mmb = true; mouse(VK_MBUTTON, true); return 0;
    case WM_MBUTTONUP: g_mmb = false; mouse(VK_MBUTTON, false); return 0;
    case WM_RBUTTONDOWN: g_rmb = g_rmbHit = true; mouse(VK_RBUTTON, true); return 0;
    case WM_RBUTTONUP: g_rmb = false; mouse(VK_RBUTTON, false); return 0;
    case WM_XBUTTONDOWN: g_any = true; mouse(HIWORD(w) == 1 ? VK_XBUTTON1 : VK_XBUTTON2, true); return TRUE;
    case WM_XBUTTONUP: g_any = true; mouse(HIWORD(w) == 1 ? VK_XBUTTON1 : VK_XBUTTON2, false); return TRUE;
    case WM_MOUSEWHEEL: g_wheel += (short)HIWORD(w) > 0 ? -1 : 1; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    }
    return DefWindowProcA(h, m, w, l);
}

// While playing, the mouse can't leave the window. Menus, alt-tab and minimizing set it free. The self-test never gets here
static void lockCursor() {
    static bool locked = false; bool want = g_mode == M_PLAY && GetForegroundWindow() == g_wnd && !IsIconic(g_wnd); if (!want) { if (locked) ClipCursor(0); locked = false; return; }
    RECT r, now; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); if (!GetClipCursor(&now) || !EqualRect(&r, &now)) ClipCursor(&r); locked = true;
}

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
static bool g_fromEdit = false;   // the match was started in the editor
static void beginMatch(int bots) { g_fromEdit = false; g_limit = g_setLimit; g_bots = bots; newIsles(mapSeed(g_isleMap)); g_mode = M_PLAY; g_why[0] = 0; }
static int pickMap() { g_setMap = tclamp(g_setMap, 0, mapCount() - 1); if (g_setMap < ISLEMAPS) return g_setMap; g_level = g_levels[g_setMap - ISLEMAPS]; return OWNMAP; }
static void startIsles(int bots) { g_isleMap = pickMap(); netSettings(true); beginMatch(bots); }
static int g_shown = -1; static float g_showAt = -1;   // the map behind the main menu is the one that is picked; it follows after a moment, because making it takes one
static void showMap() { emptyIsles(pickMap()); g_shown = g_setMap; g_showAt = -1; }
static void toTitle() { g_fromEdit = false; leaveGame(""); g_field = -1; g_mode = M_TITLE; showMap(); }
static int nextLimit(int l) { static const int L[6] = { 5, 10, 15, 20, 30, 50 }; for (int v : L) if (v > l) return v; return L[0]; }
static void tryJoin(const char* where) { netSettings(true); g_field = -1; joinGame(where); }
#include "editor.h"
// The main menu, over the tunnel (tunnel.h). Playing is one column like the pause menu: here first, then hosting, then joining
static void drawTitle(float time) {
    g_shake = 0; titleBack(time); if (g_showAt >= 0 && time > g_showAt) { if (g_shown != g_setMap) showMap(); g_showAt = -1; }
    if (g_net == NET_JOINING || g_net == NET_CLIENT) { barBox(W / 2 - 110, 150, 220, 74); textC(W / 2, 164, "Connecting...", UI_TEXT); if (button(190, "Cancel")) leaveGame(""); return; }
    if (g_page == P_START) {
        if (fmodf(time, 1.1f) < .7f) textC(W / 2, 250, "Press start", PURE, 2);
        bool go = g_lmbHit; for (int k = 1; k < 256; k++) if (g_hit[k] && k != VK_ESCAPE && k != VK_F11 && k != VK_MENU) go = true;
        if (go) { g_page = P_MAIN; g_lmbHit = false; sfx(S_CLICK); } return;
    }
    if (g_page == P_MAIN) {
        if (!drawLogo(W / 2, 90, time)) titleBars(W / 2, 74, "GRAVECRAWLER", 3, time);
        if (button(176, "Play game")) g_page = P_PLAY; if (button(200, "Options")) g_page = P_OPTIONS; if (button(224, "Quit")) { netSettings(true); g_quit = true; } return;
    }
    titleBars(W / 2, 26, "MOLES", 3, time);
    if (g_page == P_OPTIONS) {
        if (button(132, "Hotkeys")) openMenu(M_KEYS); if (button(156, "Settings")) openMenu(M_SETTINGS); if (button(180, "How to play")) openMenu(M_HELP);
        if (button(204, "Level editor")) { netSettings(true); leaveGame(""); scanLevels(); edNew(); g_lmbHit = false; drawEditor(time); return; }
        if (button(228, "Back")) g_page = P_MAIN; return;
    }
    const int w = 176, a = W / 2 - w - 1, b = W / 2 + 1; int y = 96; auto next = [&] { int at = y; y += 24; return at; }; bool away = g_lmbHit;
    auto why = [&] { if (g_why[0]) { int tw = textW(g_why); barBox(W / 2 - tw / 2 - 10, 58, tw + 20, 21); textC(W / 2, 64, g_why, UI_TEXT); } };
    if (g_page == P_HOST) {   // what the match is going to be
        if (button(next(), fmt("Map: %s", mapTitle(g_setMap)).c_str())) { g_setMap = (g_setMap + 1) % mapCount(); g_showAt = time + .7f; }
        if (button(next(), fmt("Kills to win: %d", g_setLimit).c_str())) g_setLimit = nextLimit(g_setLimit);
        if (button(next(), fmt("Bots: %d", g_setBots).c_str())) g_setBots = (g_setBots + 1) % PLAYERS;
        if (button(next(), "Start")) { if (hostGame()) { startIsles(g_setBots); return; } }
        if (button(next(), "Back")) { netSettings(true); g_page = P_PLAY; } why(); return;
    }
    typeField(1, W / 2 - 95, next(), 190, g_addr, "Address of the host", time);
    if (button(next(), "Join") && g_addr[0]) { tryJoin(g_addr); return; }
    if (button(next(), "Host")) { g_field = -1; g_page = P_HOST; return; }
    // games on this network: two to a row, four at most
    if (g_seen.empty()) { int at = next(); barBox(W / 2 - 95, at, 190, 22); textC(W / 2, at + 7, "No games on this network", UI_DIM); }
    else { int k = 0, at = 0; for (auto& s : g_seen) { if (k == 4) break; if (!(k & 1)) at = next(); char ip[32] = ""; inet_ntop(AF_INET, &s.a.sin_addr, ip, sizeof ip); if (buttonAt(g_seen.size() == 1 ? W / 2 - 95 : k & 1 ? b : a, at, g_seen.size() == 1 ? 190 : w, fmt("%s, %d of 8", s.name, s.players).c_str())) { tryJoin(fmt("%s:%d", ip, ntohs(s.a.sin_port)).c_str()); return; } k++; } }
    if (button(next(), "Back")) { netSettings(true); g_field = -1; g_page = P_MAIN; }
    why(); if (away && g_lmbHit) g_field = -1;
}
static void drawPause() {   // the match goes on behind it
    bool host = isHost(); int y = 84; auto next = [&] { int at = y; y += 24; return at; };
    if (button(next(), "Resume")) g_mode = M_PLAY;
    if (g_fromEdit && g_net == NET_OFF && button(next(), "Back to the editor")) { edBack(); return; }
    if (host) {
        if (button(next(), fmt("Map: %s", mapName(g_isleMap)).c_str())) { g_setMap = nextMap(); if (g_setMap < ISLEMAPS) queueMatch(g_setMap, g_limit); else queueMatch(OWNMAP, g_limit, &g_levels[g_setMap - ISLEMAPS]); netSettings(true); }
        if (button(next(), fmt("Kills to win: %d", g_limit).c_str())) { g_setLimit = nextLimit(g_limit); queueMatch(g_isleMap, g_setLimit); netSettings(true); }
        if (button(next(), fmt("Bots: %d", g_bots).c_str())) g_bots = (g_bots + 1) % PLAYERS;
        if (button(next(), "New match")) { queueMatch(g_isleMap, g_limit); g_mode = M_PLAY; }
    }
    // What you see only, nobody else. The names of the soils without "The "
    { const int w = 176, a = W / 2 - w - 1, b = W / 2 + 1; int at = next(); if (int d = stepAt(a, at, w, fmt("Soil: %s", ZONE_NAME[g_isleSoil] + 4).c_str())) setSoil((g_isleSoil + d + ZONES) % ZONES); if (stepAt(b, at, w, fmt("Buried: %s", DECO_NAME[g_isleDeco]).c_str())) setDeco(!g_isleDeco);
      at = next(); if (int d = stepAt(a, at, w, fmt("Sky: %s", SKY_NAME[g_isleSky]).c_str())) nextSky(d); if (int d = stepAt(b, at, w, fmt("Sky color: %s", TINT_NAME[g_isleTint]).c_str())) nextTint(d); }
    if (g_net == NET_HOST) { int r = g_router; if (button(next(), r == 0 ? "Open the port in the router" : r == 1 ? "Asking the router" : r == 2 ? "Router port is open" : "Router said no")) openRouter(); }
    { int at = next(); if (buttonAt(W / 2 - 145, at, 94, "Hotkeys")) openMenu(M_KEYS); if (buttonAt(W / 2 - 47, at, 94, "How to play")) openMenu(M_HELP); if (buttonAt(W / 2 + 51, at, 94, "Settings")) openMenu(M_SETTINGS); }
    if (button(next(), g_net == NET_HOST ? "End the game" : host ? "Main menu" : "Leave the game")) { toTitle(); return; }
    if (g_net == NET_HOST) { static std::string ip = netMyAddress(); y += 6; textC(W / 2, y, fmt("Same network: %s", ip.c_str()).c_str(), TK(6)); textC(W / 2, y + 15, g_router == 2 && g_outside[0] ? fmt("Internet: %s", g_outside).c_str() : fmt("From the internet: UDP port %d has to be open", NET_PORT).c_str(), TK(6)); }
}
static void drawHelp() {
    barBox(50, 8, W - 100, 344); textC(W / 2, 18, "How to play", TK(7), 2);
    std::string w; for (int i = 0; i < WEAPONS; i++) w += (i ? "  " : "") + keyName(g_keys[A_WEAPON + i][0] ? g_keys[A_WEAPON + i][0] : g_keys[A_WEAPON + i][1]);
    const std::string I[][2] = { { keysOf(A_EAT), "Hold to eat toward the mouse" }, { keysOf(A_SHOOT), "Shoot" }, { w, "Shotgun, rocket, grenade, railgun, laser" }, { keyName(g_keys[A_LEFT][0]) + "  " + keyName(g_keys[A_RIGHT][0]), "Walk, steer in the air" }, { keysOf(A_JUMP), "Jump" }, { keysOf(A_SCORE), "Score" }, { "Esc", "Menu. The match goes on meanwhile" }, { "F11", "Full screen" } };
    static const char* const T[] = { "Shotgun: 25 damage, 4 shots a second. Railgun: 50 damage, a shot every 1.5 seconds.", "Rocket and grenade: 50 damage on a direct hit, a shot every second.", "Blasts throw everybody they hurt. Your own shots only push you.", "The heart in the middle of the map gives 100 health, up to 200. It is back after 20 seconds.", "A vial of blood gives 50, up to 100. It is back after 15 seconds.",
        "Every bite of fresh soil makes you faster, up to x6. In the air you keep that speed.", "A spur adds 1 to that limit until you die, up to x10. It is back after 30 seconds.", "Soil that nobody is looking at grows back at once.", "The lake drowns you and takes one kill off your score." };
    int y = 48; for (auto& r : I) { text(246 - textW(r[0].c_str()), y, r[0].c_str(), TK(7)); text(262, y, r[1].c_str(), TK(7)); y += 17; } y += 6; for (auto t : T) { textC(W / 2, y, t, TK(7)); y += 14; } if (button(y + 4, "Back")) g_mode = g_back2;
}
static void drawMenu(float time) {
    if (!g_lmb) g_drag = -1; g_uiTime = time;
    if (g_mode == M_TITLE) drawTitle(time); else if (g_mode == M_EDIT) drawEditor(time); else if (g_mode == M_HELP || g_mode == M_KEYS || g_mode == M_SETTINGS) { rectBlend(0, 0, W, H, TK(0), .5f); if (g_mode == M_HELP) drawHelp(); else if (g_mode == M_KEYS) drawKeys(time); else drawSettings(time); }
    else if (g_mode == M_PAUSE) { rectBlend(0, 0, W, H, TK(0), .5f); titleBars(W / 2, 26, mapName(g_isleMap), 3, time); drawPause(); }
}

// The clock. A match never stops: not for menus, not while the window is dragged or minimized
static LARGE_INTEGER g_freq, g_t0; static double g_acc, g_time; static Input g_in;
static void passed() { LARGE_INTEGER t; QueryPerformanceCounter(&t); double dt = tmin(0.1, (double)(t.QuadPart - g_t0.QuadPart) / g_freq.QuadPart); g_t0 = t; g_time += dt; g_acc += dt; A.panic = g_live && g_mode != M_EDIT ? panicOf(g_pl[g_self]) : 0; }
static void runIsles() {
    netPoll(); static bool guest = false; if (g_net == NET_CLIENT && g_joined && g_mode == M_TITLE) { g_mode = M_PLAY; g_field = -1; guest = true; g_acc = 0; }
    if (guest && g_net != NET_CLIENT) { guest = false; if (g_live) { std::string why = g_why; toTitle(); snprintf(g_why, sizeof g_why, "%s", why.c_str()); } }
    if (!g_live) { g_acc = 0; return; } if (g_mode != M_PLAY) { Input n; n.tx = g_mx; n.ty = g_my; g_in = n; }
    while (g_live && g_acc >= 1 / 60.0) { g_acc -= 1 / 60.0; if (g_mode == M_PLAY) { g_in.tx = g_mouseX - .5f + g_camX; g_in.ty = g_mouseY - .5f + g_camY; } tickIsles(g_in); if (g_in.press) g_in.press = false, g_in.fire = held(A_SHOOT); g_in.sel = -1; }
}
static void pump() { passed(); if (g_mode != M_EDIT) runIsles(); else g_acc = 0; }

// ---- a frame ----
// Everything that came in since the last one: keys, clicks, the ticks that are due. Returns whether there is a new picture, which
// in a match is once per tick
static bool step() {
    static int shown = -1; Input& in = g_in; const float time = (float)g_time; bool fresh = true;
    if (g_mode == M_TITLE) { lookAround(); if (g_hit[VK_RETURN] && g_field == 1 && g_addr[0] && g_net == NET_OFF) tryJoin(g_addr); if (g_hit[VK_TAB] && g_page == P_PLAY) g_field = 1; }
    if (g_hit[VK_ESCAPE]) { if (g_mode == M_EDIT) edEscape(); else if (g_mode == M_PLAY) g_mode = M_PAUSE; else if (g_mode == M_PAUSE) g_mode = M_PLAY; else if (g_mode == M_KEYS && g_bind >= 0) g_bind = -1; else if (g_mode == M_KEYS || g_mode == M_SETTINGS) closeMenu(); else if (g_mode == M_HELP) g_mode = g_back2; else { g_field = -1; if (g_net != NET_OFF) leaveGame(""); else if (g_page > P_MAIN) { netSettings(true); g_page = g_page == P_HOST ? P_PLAY : P_MAIN; } else g_page = P_START; } }
    g_showScore = held(A_SCORE); if (g_mode != M_PLAY && g_mode != M_EDIT) runIsles();
    if (g_mode == M_PLAY) {
        if (g_clickOld && !g_down[VK_LBUTTON] && !g_down[VK_RBUTTON] && !g_down[VK_MBUTTON] && !g_down[VK_XBUTTON1] && !g_down[VK_XBUTTON2]) g_clickOld = false;
        if (pressed(A_SHOOT)) in.press = true;   // a click that is shorter than a tick counts too
        in.mx = held(A_RIGHT) - held(A_LEFT); in.up = held(A_JUMP); in.fire = held(A_SHOOT) || in.press; in.dig = held(A_EAT);
        for (int i = 0; i < WEAPONS; i++) if (pressed(A_WEAPON + i)) in.sel = i;
        if (int n = pressed(A_NEXT) - pressed(A_PREV)) in.sel = ((in.sel >= 0 ? in.sel : g_pl[g_self].wep) + n % WEAPONS + WEAPONS) % WEAPONS;
        const int tick = g_tick; runIsles(); if (g_mode == M_PLAY) { fresh = g_tick != tick || shown != M_PLAY; if (fresh) { drawWorld(time); isleHud(); } } else { in = Input(); drawMenu(time); }
    } else { if (g_mode == M_EDIT) g_acc = 0; in = Input(); if (g_mode != M_TITLE && g_mode != M_EDIT) { if (g_live) drawWorld(time); else titleBack(time); } drawMenu(time); g_clickOld = true; }
    shown = g_mode; if (fresh) paintRest(); memset(g_hit, 0, sizeof g_hit); g_lmbHit = g_rmbHit = g_any = false; g_wheel = 0; g_pin = g_mode == M_PLAY && in.press; return fresh;   // the shot goes where the click was, even if the tick for it is still to come
}
static double refreshRate() {   // of the monitor the window is on
    static double hz = 60, at = -9; if (g_time - at < 1) return hz; at = g_time; MONITORINFOEXA mi = {}; mi.cbSize = sizeof mi; DEVMODEA dm = {}; dm.dmSize = sizeof dm;
    if (GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi) && EnumDisplaySettingsA(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) hz = tclamp((double)dm.dmDisplayFrequency, 30., 500.); return hz;
}
static void rest(double s) {   // sleeps that long, on Windows 10 to a fraction of a millisecond
    if (s < .0002) return; static HANDLE h = CreateWaitableTimerExW(0, 0, 2, TIMER_ALL_ACCESS); LARGE_INTEGER d; d.QuadPart = -(LONGLONG)(tmin(s, .05) * 1e7); if (h && SetWaitableTimer(h, &d, 0, 0, 0, FALSE)) WaitForSingleObject(h, 60); else Sleep(1);   // 2: high resolution
}
static void runGame() {
    double next = 0, drawn = -1; int shown = -1; bool dirty = false; mouseAt(V.ext.width / 2, V.ext.height / 2); QueryPerformanceFrequency(&g_freq); QueryPerformanceCounter(&g_t0);
    while (!g_quit) {
        const bool ready = vkBegin();   // with a monitor that takes one picture after the other, all the waiting is here, before the input is read
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        lockCursor(); if (IsIconic(g_wnd)) { Sleep(5); pump(); continue; }
        if (!g_pin) readMouse(false); passed(); const double hz = refreshRate();
        // menus and the editor have no ticks: as often as the monitor shows something, and at once when a key or a button comes in
        if (g_mode == M_PLAY || g_any || g_mode != shown || g_time - drawn >= 1 / tmin(hz, 144.) - .0005) { shown = g_mode; drawn = g_time; dirty |= step(); } else if (g_mode != M_EDIT) runIsles(); else g_acc = 0;
        if (ready) { readMouse(true); vkShow(dirty, g_crossX, g_crossY); dirty = false; }   // the crosshair goes where the mouse is at the very last moment
        // Otherwise the newest picture always wins (V.mailbox), so there are two for every one the monitor shows, and one as soon as a tick is due
        // And four without vsync, so that a new picture never waits long
        if (V.mailbox || V.tear || !ready) { LARGE_INTEGER t; QueryPerformanceCounter(&t); double late = (double)(t.QuadPart - g_t0.QuadPart) / g_freq.QuadPart, now = g_time + late; next = tmax(next + (V.tear ? .25 : .5) / hz, now); rest(tmin(next - now, g_live ? tmax(0., 1 / 60. - g_acc - late) : 1.)); }
    }
}

#include "tests.h"
#include "server.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
#ifdef _MSC_VER
    _set_FMA3_enable(0);   // sinf and its friends give the same result on every processor, and so every PC makes the same map
#endif
    if (strstr(cmd, "--server")) { initHues(); return runServer(cmd); }
    initFont(); initHues(); keysReset();
    if (const char* g = strstr(cmd, "--guest")) return runGuest(atoi(g + 7)); if (strstr(cmd, "--test")) return runTests();
    { char p[MAX_PATH] = ""; GetModuleFileNameA(0, p, MAX_PATH); if (char* e = strrchr(p, '\\')) { e[1] = 0; g_levelDir = std::string(p) + "levels\\"; scanLevels(); g_netPath = std::string(p) + "moles_net.txt"; netSettings(false); g_setPath = std::string(p) + "moles_settings.txt"; settings(false); } }
    styleStart(); SetProcessDPIAware(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "moles"; wc.hIcon = LoadIconA(0, (LPCSTR)IDI_APPLICATION); RegisterClassA(&wc);
    int k = tmax(1, tmin((GetSystemMetrics(SM_CXSCREEN) - 80) / W, (GetSystemMetrics(SM_CYSCREEN) - 120) / H)); RECT r = { 0, 0, W * k, H * k }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    int ww = r.right - r.left, wh = r.bottom - r.top; g_wnd = CreateWindowA("moles", "Moles", WS_OVERLAPPEDWINDOW, (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, tmax(0, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2 - 16), ww, wh, 0, 0, hi, 0);
    if (!vkInit(hi, g_wnd)) { MessageBoxA(g_wnd, g_vkErr, "Moles needs Vulkan", MB_ICONERROR); return 1; }
    audioInit(); showMap(); ShowWindow(g_wnd, SW_SHOW); runGame();
    edKeep(); leaveGame(""); ClipCursor(0); if (V.dev) vkDeviceWaitIdle(V.dev); audioQuit(); return 0;
}
