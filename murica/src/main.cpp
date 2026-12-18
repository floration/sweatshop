// CASH & FREEDOM - a Captain Murica shooting gallery in a Windows 3.1 window.
// Raw C++17 + Vulkan (loaded at runtime) + Win32. The whole window, chrome included, is painted on the CPU into an
// 800x560 canvas and presented through Vulkan. The Captain's height is read from the cursor right before every frame.
#include "draw.h"
#include "render.h"

static Img g_cv;            // the canvas
static Presenter g_pres;
static HWND g_hwnd; static HINSTANCE g_hinst;
static bool g_running = true, g_held = false, g_pressed = false, g_paused = false, g_minimized = false, g_space = false;
static int g_menu = -1, g_menuHot = -1;   // open drop-down
static int g_dialog = 0;                  // 0 none, 1 how to play, 2 about
static int g_scaleMode = 2; static bool g_showFps = false; static float g_fps = 0;
static char g_dir[MAX_PATH];

// ---------------------------------------------------------------- settings / high score
static void savePath(char* out, const char* name) { snprintf(out, MAX_PATH, "%s\\%s", g_dir, name); }
static void loadSave() {
    char p[MAX_PATH]; savePath(p, "murica.sav"); FILE* f = fopen(p, "r"); if (!f) return; char k[32]; long long v;
    while (fscanf(f, "%31s %lld", k, &v) == 2) { if (!strcmp(k, "hiscore")) g.hiscore = v; else if (!strcmp(k, "window")) g_scaleMode = clampi((int)v, 0, 2); else if (!strcmp(k, "sound")) g_au.sfxOn = v != 0; else if (!strcmp(k, "music")) g_au.musicOn = v != 0; }
    fclose(f);
}
static void writeSave() {
    if (g_test) return; char p[MAX_PATH]; savePath(p, "murica.sav"); FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "hiscore %lld\nwindow %d\nsound %d\nmusic %d\n", g.hiscore, g_scaleMode, g_au.sfxOn ? 1 : 0, g_au.musicOn ? 1 : 0); fclose(f);
}

static int curScale();
static float g_fastHz = 240;
// ---------------------------------------------------------------- Windows 3.1 chrome
static const int TB_Y = 4, TB_H = 19, MB_Y = 24, MB_H = 19, PN_Y = 44, PN_Y1 = 98;
struct MenuItem { const char* label; const char* key; int id; };
enum { M_NEW = 1, M_PAUSE, M_EXIT, M_SOUND, M_MUSIC, M_SMALL, M_MEDIUM, M_LARGE, M_FPS, M_HOWTO, M_ABOUT, M_MIN, M_CLOSE };
static const MenuItem MENU_FILE[] = { { "New Game", "F2", M_NEW }, { "Pause", "P", M_PAUSE }, { 0, 0, 0 }, { "Exit", "Alt+F4", M_EXIT } };
static const MenuItem MENU_OPT[] = { { "Sound", "", M_SOUND }, { "Music", "", M_MUSIC }, { 0, 0, 0 }, { "Window 1x", "", M_SMALL }, { "Window 2x", "", M_MEDIUM }, { "Window 3x", "", M_LARGE }, { 0, 0, 0 }, { "Show FPS", "", M_FPS } };
static const MenuItem MENU_HELP[] = { { "How to Play", "F1", M_HOWTO }, { 0, 0, 0 }, { "About CASH & FREEDOM...", "", M_ABOUT } };
static const MenuItem MENU_SYS[] = { { "Minimize", "", M_MIN }, { 0, 0, 0 }, { "Close", "Alt+F4", M_CLOSE } };
struct MenuDef { const char* title; const MenuItem* items; int n; int x; };
static MenuDef g_menus[4] = { { "File", MENU_FILE, 4, 6 }, { "Options", MENU_OPT, 8, 50 }, { "Help", MENU_HELP, 3, 122 }, { "", MENU_SYS, 3, 4 } };
static int menuTitleW(int i) { return textW(g_menus[i].title) + 14; }
static Game::R menuBox(int m) { int w = 0; for (int i = 0; i < g_menus[m].n; i++) if (g_menus[m].items[i].label) w = tmax(w, textW(g_menus[m].items[i].label) + textW(g_menus[m].items[i].key) + 50); int h = 4;
    for (int i = 0; i < g_menus[m].n; i++) h += g_menus[m].items[i].label ? 18 : 8; return { g_menus[m].x, m == 3 ? TB_Y + TB_H : MB_Y + MB_H, w, h }; }
static int menuItemAt(int m, int x, int y) { Game::R b = menuBox(m); if (!b.in(x, y)) return -1; int yy = b.y + 2; for (int i = 0; i < g_menus[m].n; i++) { int h = g_menus[m].items[i].label ? 18 : 8; if (y >= yy && y < yy + h) return g_menus[m].items[i].label ? i : -1; yy += h; } return -1; }
static bool menuChecked(int id) { return (id == M_SOUND && g_au.sfxOn) || (id == M_MUSIC && g_au.musicOn) || (id == M_SMALL && curScale() == 1) || (id == M_MEDIUM && curScale() == 2) || (id == M_LARGE && curScale() == 3) || (id == M_FPS && g_showFps) || (id == M_PAUSE && g_paused); }

static void drawChrome(Img& c) {
    // frame
    c.rect(0, 0, CW, CH, C_GRAY); c.frame(0, 0, CW, CH, BLACK); c.frame(3, 3, CW - 6, CH - 6, BLACK);
    for (int k = 0; k < 2; k++) { int y = k ? CH - 24 : 23; c.hline(0, 3, y, BLACK); c.hline(CW - 4, CW - 1, y, BLACK); int x = k ? CW - 24 : 23; c.vline(x, 0, 3, BLACK); c.vline(x, CH - 4, CH - 1, BLACK); }
    // title bar
    c.rect(4, TB_Y, CW - 8, TB_H, C_TITLE); textC(c, CW / 2, TB_Y + 6, "CASH & FREEDOM", WHITE, 1, true);
    c.rect(4, TB_Y, 19, TB_H, C_GRAY); c.vline(23, TB_Y, TB_Y + TB_H - 1, BLACK); c.rect(8, TB_Y + 8, 12, 3, WHITE); c.frame(7, TB_Y + 7, 14, 5, BLACK); c.rect(9, TB_Y + 12, 12, 1, C_DGRAY);
    int bx = CW - 4 - 19; c.vline(bx - 1, TB_Y, TB_Y + TB_H - 1, BLACK); c.rect(bx, TB_Y, 19, TB_H, C_GRAY); c.bevel(bx, TB_Y, 19, TB_H, true); c.bevel(bx + 1, TB_Y + 1, 17, TB_H - 2, true, WHITE, C_GRAY);
    for (int i = 0; i < 4; i++) c.hline(bx + 6 + i, bx + 12 - i, TB_Y + 7 + i, BLACK);
    c.hline(4, CW - 5, TB_Y + TB_H, BLACK);
    // menu bar
    c.rect(4, MB_Y, CW - 8, MB_H, WHITE);
    for (int i = 0; i < 3; i++) { int x = g_menus[i].x, w = menuTitleW(i); bool open = g_menu == i; if (open) c.rect(x, MB_Y + 1, w, MB_H - 2, C_TITLE);
        text(c, x + 7, MB_Y + 6, g_menus[i].title, open ? WHITE : BLACK); int uw = g_pf.adv[g_menus[i].title[0] - 32]; c.hline(x + 7, x + 6 + uw - 1, MB_Y + 16, open ? WHITE : BLACK); }
    c.hline(4, CW - 5, MB_Y + MB_H, BLACK);
    // status panel
    drawPanel(c, PN_Y, PN_Y1); c.hline(4, CW - 5, PN_Y1, BLACK);
}
static void drawMenu(Img& c) {
    if (g_menu < 0) return; Game::R b = menuBox(g_menu); c.rect(b.x + 2, b.y + 2, b.w, b.h, 0xff404040u); c.rect(b.x, b.y, b.w, b.h, WHITE); c.frame(b.x, b.y, b.w, b.h, BLACK);
    int y = b.y + 2;
    for (int i = 0; i < g_menus[g_menu].n; i++) { const MenuItem& it = g_menus[g_menu].items[i];
        if (!it.label) { c.hline(b.x + 1, b.x + b.w - 2, y + 3, BLACK); y += 8; continue; }
        bool hot = i == g_menuHot; if (hot) c.rect(b.x + 1, y, b.w - 2, 18, C_TITLE); u32 col = hot ? WHITE : BLACK;
        if (menuChecked(it.id)) { c.line(b.x + 6, y + 9, b.x + 8, y + 12, col, 1); c.line(b.x + 8, y + 12, b.x + 13, y + 5, col, 1); c.line(b.x + 7, y + 9, b.x + 9, y + 12, col, 1); }
        text(c, b.x + 18, y + 5, it.label, col); if (it.key && it.key[0]) text(c, b.x + b.w - 8 - textW(it.key), y + 5, it.key, col); y += 18; }
}
static Game::R dialogOk() { return { CW / 2 - 40, PF_Y + 330, 80, 26 }; }
static void drawDialog(Img& c) {
    if (!g_dialog) return; c.clip(PF_X, PF_Y, PF_W, PF_H);
    int w = 480, h = 290, x = CW / 2 - w / 2, y = PF_Y + 70; dialogBox(c, x, y, w, h, g_dialog == 1 ? "How to Play" : "About CASH & FREEDOM");
    static const char* HOW[] = { "Your mouse's height IS Captain Murica's height. No lag, no", "easing - he goes exactly where the pointer goes.", "",
        "Left click shoots. Buy Full Auto to hold the button down.", "Right click (or R) reloads early. Space also shoots.", "",
        "Shoot the blue star badges for power-ups, the money for cash,", "and the feathers for health. Tax forms don't hurt... they AUDIT.", "",
        "Between waves, spend your cash in the Freedom Store.", "Survive 22 waves to defeat THE TAXMAN KING." };
    static const char* ABOUT[] = { "CASH & FREEDOM", "", "A shooting gallery in the spirit of the old", "Windows 3.1 bow-and-arrow games.", "",
        "Starring Captain Murica.", "", "C++17, Vulkan and Win32. No libraries.", "Music: Yankee Doodle (traditional).", "", "Made in the sweatshop." };
    const char** L = g_dialog == 1 ? HOW : ABOUT; int n = 11;
    for (int i = 0; i < n; i++) text(c, x + 20, y + 34 + i * 18, L[i], BLACK, 1, g_dialog == 2 && i == 0);
    Game::R r = dialogOk(); button(c, r.x, r.y, r.w, r.h, "OK", true, r.in(g_mouseX, g_mouseY), true);
    c.noclip();
}
static void drawPause(Img& c) {
    c.clip(PF_X, PF_Y, PF_W, PF_H); int w = 260, h = 100, x = CW / 2 - w / 2, y = PF_Y + 150; dialogBox(c, x, y, w, h, "Paused");
    textC(c, CW / 2, y + 40, "The fight for freedom is on hold.", BLACK); textC(c, CW / 2, y + 60, "Click or press P to continue.", BLACK); c.noclip();
}
// goochie's 20-colour palette: the finished frame is snapped to it, so every pixel on screen is one of these
static const u32 PALETTE[20] = { 0x000000, 0x555555, 0xaaaaaa, 0xffffff, 0xffee99, 0x550000, 0xaa0000, 0xaa5500, 0xff7722, 0xffbb22,
                                 0x003322, 0x005500, 0x00aa00, 0x33ff22, 0xffff44, 0x000055, 0x0000bb, 0x5555ff, 0x00aaaa, 0x33ffff };
static u32 g_palLut[32768];
static void buildPalette() {   // 15-bit colour -> nearest palette entry ("redmean" distance, close to how eyes weigh it)
    for (int i = 0; i < 32768; i++) {
        int r = ((i >> 10) & 31) * 255 / 31, gg = ((i >> 5) & 31) * 255 / 31, b = (i & 31) * 255 / 31; float best = 1e30f; u32 bc = 0;
        for (u32 p : PALETTE) { int pr = (p >> 16) & 255, pg = (p >> 8) & 255, pb = p & 255; float rm = (r + pr) * 0.5f, dr = (float)(r - pr), dg = (float)(gg - pg), db = (float)(b - pb);
            float d = (2 + rm / 256) * dr * dr + 4 * dg * dg + (2 + (255 - rm) / 256) * db * db; if (d < best) { best = d; bc = p; } }
        g_palLut[i] = 0xff000000u | bc; }
}
static void quantize(Img& c) { for (auto& v : c.p) v = g_palLut[((v >> 9) & 0x7c00) | ((v >> 6) & 0x3e0) | ((v >> 3) & 31)]; }
static void renderAll(Img& c) {
    drawChrome(c);
    drawWorld(c);
    if (g.state == Game::ST_TITLE) drawTitle(c);
    if (g.state == Game::ST_OVER) drawOver(c);
    if (g_paused && g.state == Game::ST_PLAY && !g_dialog) drawPause(c);
    drawDialog(c);
    drawMenu(c);
    if (g_showFps) { char b[32]; snprintf(b, sizeof b, "%.0f fps", g_fps); textOut(c, PF_X + 6, (int)PF_B - 16, b, WHITE); }
    quantize(c);
}

// ---------------------------------------------------------------- window sizing
// pixel perfect: the window is always a whole multiple of the 800x560 canvas (1x, 2x, 3x), the biggest that fits
static int maxScale() { RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); return tmax(1, tmin((int)(wa.right - wa.left) / CW, (int)(wa.bottom - wa.top) / CH)); }
static int curScale() { return clampi(g_scaleMode + 1, 1, maxScale()); }
static void applyScale(bool center) {
    int s = curScale(); int w = CW * s, h = CH * s;
    RECT wr; GetWindowRect(g_hwnd, &wr); int x = wr.left, y = wr.top;
    if (center) { RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); x = wa.left + (wa.right - wa.left - w) / 2; y = wa.top + (wa.bottom - wa.top - h) / 2; }
    SetWindowPos(g_hwnd, 0, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}
static void toCanvas(int cx, int cy, int* x, int* y) {   // same whole-number scale and centring as the presenter
    RECT r; GetClientRect(g_hwnd, &r); int s = tmax(1, tmin((int)r.right / CW, (int)r.bottom / CH)); int ox = (r.right - CW * s) / 2, oy = (r.bottom - CH * s) / 2;
    int dx = cx - ox, dy = cy - oy; *x = dx >= 0 ? dx / s : -1 - (-dx - 1) / s; *y = dy >= 0 ? dy / s : -1 - (-dy - 1) / s; }

// ---------------------------------------------------------------- input
static void doMenu(int id) {
    g_au.play(S_CLICK, 0.4f);
    switch (id) {
        case M_NEW: g.newGame(); g_paused = false; break;
        case M_PAUSE: if (g.state == Game::ST_PLAY) g_paused = !g_paused; break;
        case M_EXIT: case M_CLOSE: PostMessageA(g_hwnd, WM_CLOSE, 0, 0); break;
        case M_SOUND: g_au.sfxOn = !g_au.sfxOn; writeSave(); break;
        case M_MUSIC: g_au.musicOn = !g_au.musicOn; writeSave(); break;
        case M_SMALL: g_scaleMode = 0; applyScale(true); writeSave(); break;
        case M_MEDIUM: g_scaleMode = 1; applyScale(true); writeSave(); break;
        case M_LARGE: g_scaleMode = 2; applyScale(true); writeSave(); break;
        case M_FPS: g_showFps = !g_showFps; break;
        case M_HOWTO: g_dialog = 1; break;
        case M_ABOUT: g_dialog = 2; break;
        case M_MIN: ShowWindow(g_hwnd, SW_MINIMIZE); break;
    }
}
static bool inField(int x, int y) { return x >= PF_X && y >= PF_Y && x < PF_R && y < PF_B; }
static bool cursorHidden() { return g.state == Game::ST_PLAY && !g_paused && g_menu < 0 && !g_dialog && inField(g_mouseX, g_mouseY); }
static void onClick(int x, int y) {
    if (g_menu >= 0) { int it = menuItemAt(g_menu, x, y); int m = g_menu; g_menu = -1; if (it >= 0) { doMenu(g_menus[m].items[it].id); return; }
        for (int i = 0; i < 3; i++) if (y >= MB_Y && y < MB_Y + MB_H && x >= g_menus[i].x && x < g_menus[i].x + menuTitleW(i) && i != m) { g_menu = i; g_menuHot = -1; } return; }
    if (y >= MB_Y && y < MB_Y + MB_H) { for (int i = 0; i < 3; i++) if (x >= g_menus[i].x && x < g_menus[i].x + menuTitleW(i)) { g_menu = i; g_menuHot = -1; g_au.play(S_CLICK, 0.3f); } return; }
    if (y >= TB_Y && y < TB_Y + TB_H) { if (x < 23) { g_menu = 3; g_menuHot = -1; } else if (x >= CW - 24) ShowWindow(g_hwnd, SW_MINIMIZE); return; }
    if (g_dialog) { if (dialogOk().in(x, y)) { g_dialog = 0; g_au.play(S_CLICK, 0.4f); } return; }
    if (!inField(x, y)) return;
    if (g_paused) { g_paused = false; return; }
    switch (g.state) {
        case Game::ST_TITLE: g.newGame(); break;
        case Game::ST_PLAY: g_pressed = true; g_held = true; break;
        case Game::ST_SHOP: g.shopClick(x, y); break;
        case Game::ST_OVER: if (g.overT > 1 && overButton().in(x, y)) { writeSave(); g.newGame(); } break;
        default: break;
    }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CLOSE: g_running = false; return 0;
        case WM_DESTROY: g_running = false; return 0;
        case WM_NCHITTEST: { POINT p = { (short)LOWORD(l), (short)HIWORD(l) }; ScreenToClient(h, &p); int x, y; toCanvas(p.x, p.y, &x, &y); if (y >= TB_Y && y < TB_Y + TB_H && x >= 24 && x < CW - 24 && g_menu < 0) return HTCAPTION; return HTCLIENT; }
        case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(cursorHidden() ? NULL : LoadCursor(NULL, IDC_ARROW)); return TRUE; } break;
        case WM_SIZE: g_minimized = w == SIZE_MINIMIZED; if (!g_minimized) g_pres.dirty = true; return 0;
        case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) { g_held = false; g_space = false; if (g.state == Game::ST_PLAY) g_paused = true; g_menu = -1; } return 0;
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { SetCapture(h); int x, y; toCanvas((short)LOWORD(l), (short)HIWORD(l), &x, &y); onClick(x, y); return 0; }
        case WM_LBUTTONUP: g_held = false; ReleaseCapture(); return 0;
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: if (g.state == Game::ST_PLAY && !g_paused) { if (g.reloadT > 0) g.tryQuickReload(); else if (g.ammo < g.magSize()) g.startReload(); } return 0;
        case WM_MOUSEMOVE: { int x, y; toCanvas((short)LOWORD(l), (short)HIWORD(l), &x, &y); if (g_menu >= 0) { g_menuHot = menuItemAt(g_menu, x, y);
            if (y >= MB_Y && y < MB_Y + MB_H && g_menu < 3) for (int i = 0; i < 3; i++) if (x >= g_menus[i].x && x < g_menus[i].x + menuTitleW(i)) g_menu = i; } return 0; }
        case WM_KEYDOWN:
            if (w == VK_F2) { g.newGame(); g_paused = false; g_menu = -1; }
            else if (w == VK_F1) g_dialog = 1;
            else if (w == 'P' || w == VK_PAUSE) { if (g.state == Game::ST_PLAY) g_paused = !g_paused; }
            else if (w == VK_ESCAPE) { if (g_menu >= 0) g_menu = -1; else if (g_dialog) g_dialog = 0; else if (g.state == Game::ST_PLAY) g_paused = !g_paused; }
            else if (w == 'R') { if (g.state == Game::ST_PLAY && !g_paused && g.ammo < g.magSize()) g.startReload(); }
            else if (w == VK_SPACE) { if (!(l & 0x40000000)) { g_space = true; g_pressed = true; if (g_paused) g_paused = false; } }
            else if (w == VK_RETURN) { if (g.state == Game::ST_TITLE) g.newGame(); else if (g.state == Game::ST_SHOP) g.closeShop(); else if (g.state == Game::ST_OVER && g.overT > 1) g.newGame(); }
            return 0;
        case WM_KEYUP: if (w == VK_SPACE) g_space = false; return 0;
        case WM_SYSCOMMAND: if ((w & 0xfff0) == SC_KEYMENU) return 0; break;
        case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcA(h, m, w, l);
}

// ---------------------------------------------------------------- self test (headless: the canvas is CPU, so no window is needed)
static void writePng(const char* path, const Img& im) {
    int w = im.w, h = im.h; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { u32 c = im.p[(size_t)y * w + x]; raw.push_back((u8)cR(c)); raw.push_back((u8)cG(c)); raw.push_back((u8)cB(c)); } }
    static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
    auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
    while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
    u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
    FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
}
static void shot(const char* name) { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\test_results\\%s.png", g_dir, name); renderAll(g_cv); writePng(p, g_cv); LOG("shot %s", name); }
static float botAim() {   // aim at whatever is closest to the left edge; dodge, but like a person (sometimes not at all)
    const Enemy* best = 0; for (auto& e : g.en) if (!e.dead && e.x < PF_R && e.x > 230 && (!best || e.x < best->x)) best = &e;
    if ((g.beamWarn > 0 || g.beamT > 0) && fabsf(g.beamY - g.aimY) < 80) return g.beamY > PF_Y + PF_H / 2 ? PF_Y + 40.0f : PF_B - 40;
    if (g_rng.chance(0.35f)) return best ? best->y : g.aimY;
    for (auto& s : g.es) if (!s.dead && s.x < 260 && s.vx < 0 && fabsf(s.y - g.aimY) < 60) return clampf(s.y > g.aimY ? s.y - 110 : s.y + 110, PF_Y + 20.0f, PF_B - 20);   // dodge shots
    for (auto& e : g.en) if (!e.dead && EDEFS[e.type].hostile && e.x < 230 && fabsf(e.y - g.aimY) < e.hh + 60) return clampf(e.y > g.aimY ? e.y - e.hh - 90 : e.y + e.hh + 90, PF_Y + 20.0f, PF_B - 20);   // and bodies
    if (g.beamWarn > 0 && fabsf(g.beamY - g.aimY) < 80) return g.beamY > PF_Y + PF_H / 2 ? PF_Y + 40.0f : PF_B - 40;
    return best ? best->y : PF_Y + PF_H * 0.5f;
}
static void botBuy() { for (int k = 0; k < 6; k++) { int bi = -1, bp = 1 << 30; for (int i = 0; i < 4; i++) { int u = g.shopItems[i]; if (u < 0) continue; int p = g.price(u); if (p <= g.cash && p < bp) { bp = p; bi = i; } } if (bi < 0) break; g.buy(bi); } }
static float g_botY = PF_Y + PF_H * 0.5f, g_botTarget = g_botY, g_botThink = 0; static int g_botWave = 0;
static void simulate(float secs, float dt = 1.0f / 120) {
    for (float t = 0; t < secs; t += dt) {
        if (g.state == Game::ST_SHOP) { botBuy(); g.closeShop(); }
        static double waveStart = 0; static int shotMask = 0;
        if (g.state == Game::ST_PLAY && g.t - waveStart > 12 && g.t - waveStart < 12.01 + dt) { int w = g.wave; int bit = w == 6 ? 1 : w == 15 ? 2 : w == 30 ? 4 : 0; if (bit && !(shotMask & bit) && g_botWave > 0) { shotMask |= bit; char n[32]; snprintf(n, sizeof n, "bot_wave%d", w); shot(n); } }
        if (g.wave != g_botWave) { waveStart = g.t; g_botWave = g.wave; int alive = 0; for (auto& e : g.en) if (!e.dead && EDEFS[e.type].hostile) alive++;
            LOG("  wave %d at %.0fs: level %d, %d left over, feathers %d/%d cash %lld dmg %.0f barrels %d rapid %d", g.wave, g.t, g.level + 1, alive, g.feathers, g.maxFeathers(), g.cash, g.dmg(), 1 + g.lv[U_BARREL], g.lv[U_RAPID]); }
        g_botThink -= dt; if (g_botThink <= 0) { g_botTarget = botAim(); g_botThink = 0.3f; }   // a human-ish reaction time
        g_botY += clampf(g_botTarget - g_botY, -1800 * dt, 1800 * dt);
        bool press = fmod(g.t, 0.12) < dt; g.update(dt, g_botY, true, press);
    }
}
static void selfTest() {
    CreateDirectoryA((std::string(g_dir) + "\\test_results").c_str(), 0);
    g_cv.make(CW, CH);
    // the captain's keyframes on one sheet
    { Img sheet; int S = g_cap.fr[0].w; sheet.make(S * 5, S * 2, C_FIELD); for (int i = 0; i < CF_COUNT; i++) { sheet.blit(g_cap.fr[i], (i % 5) * S, (i / 5) * S); sheet.rect((int)((i % 5) * S + g_cap.ox + g_cap.mx[i]) - 1, (int)((i / 5) * S + g_cap.oy + g_cap.my[i]) - 1, 3, 3, 0xffff00ffu); }
      char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\test_results\\frames.png", g_dir); writePng(p, sheet); }
    { Img sheet; sheet.make(800, 220, C_FIELD); int x = 4; for (int i = 0; i < SP_COUNT; i++) { const Img& s = g_spr[i].f[0]; if (x + s.w > 796) break; sheet.blit(s, x, 4); x += s.w + 6; }
      x = 4; for (int i = 0; i < SP_COUNT; i++) { const Img& s = g_spr[i].f[g_spr[i].n > 1 ? 1 : 0]; if (i < 12) continue; sheet.blit(s, x, 110); x += s.w + 6; if (x > 780) break; }
      char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\test_results\\sprites.png", g_dir); writePng(p, sheet); }
    simulate(1.5f); shot("title");
    g.newGame(); simulate(3.2f); shot("wave1_start");
    simulate(4.0f); g.shootAnim = 0.1f; shot("wave1_shoot");
    g.reloadT = 0; g.startReload(); g.update(0.3f, g.aimY, false, false); shot("wave1_reload");
    g.tryQuickReload(); g.update(0.05f, g.aimY, false, false); shot("wave1_reload_jam"); LOG("quick reload miss: reloadMax %.2f of base %.2f", g.reloadMax, g.reloadBase);
    g.reloadT = 0; g.startReload(); for (int k = 0; k < 1000 && g.reloadElapsedFrac() < 0.5f; k++) { if (g.state == Game::ST_SHOP) g.closeShop(); g.update(0.01f, g.aimY, false, false); } g.tryQuickReload(); LOG("quick reload hit: reloadT %.2f ammo %d/%d", g.reloadT, g.ammo, g.magSize());
    double t0 = nowSec(); int guard = 0; while (g.state == Game::ST_PLAY && guard++ < 200000) g.update(1.0f / 120, botAim(), true, fmod(g.t, 0.12) < 1.0 / 120);
    LOG("first level-up after %.1fs game time, wave %d, state %d, cash %lld", g.t, g.wave, g.state, g.cash); g_mouseX = 300; g_mouseY = 250; shot("shop");
    // the street crew, lined up (frozen in place: drawn, not updated)
    { g.newGame(); g.en.clear(); g.wave = 8; const int T[6] = { E_TRASH, E_CAMPOLE, E_TLIGHT, E_BURGER, E_CLOWN, E_SCOOTER };
      for (int i = 0; i < 6; i++) { Enemy& e = g.spawn(T[i], PF_Y + 200.0f); e.x = 220.0f + i * 100; e.y = T[i] == E_CAMPOLE || T[i] == E_TLIGHT ? PF_B - e.hh - 2 : PF_Y + 220.0f + (i & 1) * 60; if (T[i] == E_TLIGHT) e.state = 2; if (T[i] == E_TRASH) e.state = 1; }
      g.lob(620, PF_Y + 200, 60, PF_Y + 300, 4); g.lob(240, PF_Y + 180, 60, PF_Y + 300, 5);
      { Enemy& e = g.spawn(E_FRENCH, PF_Y + 90.0f); e.x = 330; e.shootT = 0.2f; Enemy& b = g.spawn(E_BEETLE, PF_Y + 120.0f); b.x = 560; }
      g.lob(420, PF_Y + 110, 60, PF_Y + 300, 6); renderAll(g_cv); shot("street_crew"); }
    // a stacked mid-game run
    g.newGame(); g.lv[U_AUTO] = 1; g.lv[U_RAPID] = 5; g.lv[U_BARREL] = 3; g.lv[U_BOOM] = 2; g.lv[U_EAGLE] = 2; g.lv[U_MISSILE] = 2; g.lv[U_DMG] = 3; g.lv[U_MAG] = 4; g.lv[U_FIREWORK] = 2; g.feathers = 99;
    g.startWave(9); g.pw[PW_FIREWORKS] = 30; simulate(9.0f); g.feathers = tmin(g.feathers, g.maxFeathers()); shot("chaos_wave9");
    g.newGame(); for (int u = 0; u < U_HEAL; u++) g.lv[u] = UPS[u].max / 2 + 1; g.feathers = 99; g.startWave(22); simulate(7.0f); g.feathers = 4; shot("boss_king");
    g.en.clear(); g.startWave(11); simulate(6.0f); g.feathers = 4; shot("boss_mother");
    g.feathers = 1; g.invul = 0; g.hurtPlayer("test"); simulate(0.3f); shot("dying"); simulate(3.0f); g.overT = 2; g_mouseX = CW / 2; g_mouseY = PF_Y + 300; shot("game_over");
    // a long honest run: the bot plays from wave 1, buying the cheapest things
    for (int run = 0; run < 4; run++) {
        g.rr.s = 1234567u + run * 7919u; g_rng.s = 99u + run; g.newGame(); g_botWave = 0; guard = 0; float gt = 0;
        while (g.state != Game::ST_OVER && gt < 1500 && guard++ < 400000) { simulate(0.5f); gt += 0.5f; if (g.state == Game::ST_DEAD) { simulate(3); break; } }
        LOG("bot run %d: reached wave %d in %.0fs, score %lld, kills %d, best combo %d, %.2fs real", run, g.wave, gt, g.score, g.kills, g.bestStreak, nowSec() - t0);
        if (run == 0) shot("bot_end");
    }
    LOG("selftest done");
}
static DWORD WINAPI watchdog(LPVOID) { Sleep(15000); LOG("vktest: TIMEOUT"); ExitProcess(3); return 0; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    g_hinst = hi; GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) *s = 0; }
    bool shots = cmd && strstr(cmd, "--shots"), vk = cmd && strstr(cmd, "--vktest");
    if (shots || vk) { g_test = true; char p[MAX_PATH]; CreateDirectoryA((std::string(g_dir) + "\\test_results").c_str(), 0); snprintf(p, sizeof p, "%s\\test_results\\%s", g_dir, shots ? "log.txt" : "vklog.txt"); g_log = fopen(p, "w"); }
    SetProcessDPIAware(); timeBeginPeriod(1);
    loadPixFont(12); buildCaptain(); buildArt(); buildPalette(); g.init();
    if (shots) { g_au.ok = false; selfTest(); if (g_log) fclose(g_log); return 0; }
    if (!vk) g_au.init(); loadSave(); g_au.musicK = 0.6f;
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.lpszClassName = "CashFreedom"; wc.hIcon = LoadIcon(NULL, IDI_APPLICATION); wc.style = CS_DBLCLKS;
    RegisterClassA(&wc);
    g_hwnd = CreateWindowExA(0, "CashFreedom", "CASH & FREEDOM", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, 100, 100, CW, CH, 0, 0, hi, 0);
    if (vk) { CreateThread(0, 0, watchdog, 0, 0, 0); SetWindowPos(g_hwnd, 0, -4000, -4000, CW, CH, SWP_NOZORDER | SWP_NOACTIVATE); ShowWindow(g_hwnd, SW_SHOWNOACTIVATE); }
    else { applyScale(true); ShowWindow(g_hwnd, SW_SHOW); }
    g_cv.make(CW, CH);
    g_pres.init(g_hwnd, hi, CW, CH);
    { HDC dc = GetDC(g_hwnd); int hz = GetDeviceCaps(dc, VREFRESH); ReleaseDC(g_hwnd, dc); if (hz < 30 || hz > 400) hz = 60; g_fastHz = clampf(hz * 2.0f, 120.0f, 288.0f); LOG("refresh %d Hz, play cap %.0f fps", hz, g_fastHz); }
    double last = nowSec(), fpsT = last; int frames = 0, total = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_running = false; TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (!g_running) break;
        if (g_minimized || IsIconic(g_hwnd)) { Sleep(15); last = nowSec(); continue; }
        bool ok = g_pres.begin();   // waits for the GPU slot first, so the mouse is read as late as possible
        double now = nowSec(); float dt = (float)tmin(now - last, 1.0 / 20); last = now;
        POINT cp; GetCursorPos(&cp); ScreenToClient(g_hwnd, &cp); toCanvas(cp.x, cp.y, &g_mouseX, &g_mouseY);
        bool live = !g_paused && g_menu < 0 && !g_dialog;
        if (live || g.state == Game::ST_TITLE) g.update(dt, (float)g_mouseY, g_held || g_space, g_pressed);
        g_pressed = false;
        if (vk && total == 5) { g.newGame(); }
        renderAll(g_cv);
        if (ok) g_pres.end(g_cv.p.data());
        frames++; total++; if (now - fpsT > 0.5) { g_fps = (float)(frames / (now - fpsT)); frames = 0; fpsT = now; }
        if (vk && total >= 120) { LOG("vktest: %d frames OK, %.0f fps, present mode %s", total, g_fps, g_pres.presentName); break; }
        // frame cap: while you're actually playing, twice the monitor's refresh (120..288 fps) so the mouse stays fresh;
        // store, menus, pause, title and game over only need 60; a window in the background gets 20
        if (!vk) {
            bool fast = live && (g.state == Game::ST_PLAY || g.state == Game::ST_DEAD) && GetForegroundWindow() == g_hwnd;
            double target = 1.0 / (GetForegroundWindow() != g_hwnd ? 20.0 : fast ? g_fastHz : 60.0);
            for (;;) { double left = target - (nowSec() - now); if (left <= 0) break; if (left > 0.0012 || !fast) Sleep(1); else Sleep(0); }
        }
    }
    if (g.score > g.hiscore) g.hiscore = g.score; writeSave();
    g_pres.shutdown(); g_au.shutdown(); timeEndPeriod(1);
    if (g_log) fclose(g_log);
    return 0;
}
