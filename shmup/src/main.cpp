// DEVIL'S GULCH - a bullet-hell western. Raw Win32 + Vulkan + waveOut, no third-party code beyond the Khronos headers.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "gfx.h"
#include "game.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "DEVIL'S GULCH", MB_ICONERROR | MB_OK); ExitProcess(1); }

static char g_dir[MAX_PATH];
struct Config { int fullscreen, vsync, volume; };
static Config cfg = { 0, 1, 80 };
static void pathOf(char* p, const char* name) { snprintf(p, MAX_PATH, "%s%s", g_dir, name); }
static void cfgBindLine(const char* line); static void cfgBindWrite(FILE* f);
static void loadCfg() {
    char p[MAX_PATH]; pathOf(p, "shmup.cfg"); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[64];
    while (fgets(l, sizeof l, f)) { if (sscanf(l, "%63s %63s", k, v) == 2) { if (!strcmp(k, "fullscreen")) cfg.fullscreen = atoi(v) & 1; if (!strcmp(k, "vsync")) cfg.vsync = atoi(v) & 1; if (!strcmp(k, "volume")) cfg.volume = (int)clampf((float)atoi(v), 0, 100); } cfgBindLine(l); }
    fclose(f);
}
static void saveCfg() { char p[MAX_PATH]; pathOf(p, "shmup.cfg"); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "fullscreen %d\nvsync %d\nvolume %d\n", cfg.fullscreen, cfg.vsync, cfg.volume); cfgBindWrite(f); fclose(f); }

// ------------------------------------------------------------------ the save: records, unlocks, the Wanted Board and the music heard
static Save SV; static bool g_noSave = false;
static void readInts(FILE* f, int* a, int n) { for (int i = 0; i < n; i++) if (fscanf(f, "%d", &a[i]) != 1) return; }
static void loadSave() {
    char p[MAX_PATH]; pathOf(p, "shmup.sav"); FILE* f = fopen(p, "r"); if (!f) return; char k[40];
    while (fscanf(f, "%39s", k) == 1) {
        if (isdigit((unsigned char)k[0])) { SV.hi[1] = atoll(k); continue; }   // the old save was one hi-score
        if (!strcmp(k, "hi")) { for (int i = 0; i < 5; i++) if (fscanf(f, "%lld", &SV.hi[i]) != 1) break; }
        else if (!strcmp(k, "clears")) readInts(f, SV.clears, 5);
        else if (!strcmp(k, "flags")) { int a[6] = {}; readInts(f, a, 6); SV.goodEnd = a[0]; SV.reached = a[1]; SV.extra = a[2]; SV.hell = a[3]; SV.scatter = a[4]; SV.rifle = a[5]; }
        else if (!strcmp(k, "last")) { int a[2] = { 1, 0 }; readInts(f, a, 2); SV.lastDiff = a[0]; SV.lastWeapon = a[1]; }
        else if (!strcmp(k, "heard")) readInts(f, SV.heard, MU_COUNT);
        else if (!strcmp(k, "seen")) readInts(f, SV.seen, CARD_MAX);
        else if (!strcmp(k, "tries")) readInts(f, SV.tries, CARD_MAX);
        else if (!strcmp(k, "caps")) readInts(f, SV.caps, CARD_MAX);
    }
    fclose(f);
    SV.lastDiff = (int)clampf((float)SV.lastDiff, 0, 3); SV.lastWeapon = (int)clampf((float)SV.lastWeapon, 0, 2); SV.reached = (int)clampf((float)SV.reached, 0, 4);
}
static void saveSave() {
    if (g_noSave) return;
    char p[MAX_PATH]; pathOf(p, "shmup.sav"); FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "hi"); for (int i = 0; i < 5; i++) fprintf(f, " %lld", SV.hi[i]); fprintf(f, "\n");
    fprintf(f, "clears"); for (int i = 0; i < 5; i++) fprintf(f, " %d", SV.clears[i]); fprintf(f, "\n");
    fprintf(f, "flags %d %d %d %d %d %d\nlast %d %d\n", SV.goodEnd, SV.reached, SV.extra, SV.hell, SV.scatter, SV.rifle, SV.lastDiff, SV.lastWeapon);
    auto arr = [&](const char* k, const int* a, int n) { fprintf(f, "%s", k); for (int i = 0; i < n; i++) fprintf(f, " %d", a[i]); fprintf(f, "\n"); };
    arr("heard", SV.heard, MU_COUNT); arr("seen", SV.seen, CARD_MAX); arr("tries", SV.tries, CARD_MAX); arr("caps", SV.caps, CARD_MAX);
    fclose(f);
}

// ------------------------------------------------------------------ input: keyboard, and any XInput pad
static bool g_key[256], g_hit[256], g_focus = true, g_quit, g_resized;
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; memset(g_key, 0, sizeof g_key); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    }
    return DefWindowProcA(w, m, wp, lp);
}
struct XPad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
struct XState { DWORD packet; XPad pad; };
typedef DWORD(WINAPI* XGetState)(DWORD, XState*);
static XGetState g_xget; static WORD g_padPrev, g_padNow;
static void pollPad() {
    static bool tried = false; if (!tried) { tried = true; HMODULE x = LoadLibraryA("xinput1_4.dll"); if (!x) x = LoadLibraryA("xinput9_1_0.dll"); if (x) g_xget = (XGetState)(void*)GetProcAddress(x, "XInputGetState"); }
    g_padPrev = g_padNow; g_padNow = 0; if (!g_xget) return;
    for (DWORD i = 0; i < 4; i++) { XState s; if (g_xget(i, &s) == 0) { WORD b = s.pad.buttons; if (s.pad.lx < -12000) b |= 4; if (s.pad.lx > 12000) b |= 8; if (s.pad.ly > 12000) b |= 1; if (s.pad.ly < -12000) b |= 2; if (s.pad.lt > 100 || s.pad.rt > 100) b |= 0x0100; g_padNow |= b; } }
}
enum { PAD_UP = 1, PAD_DOWN = 2, PAD_LEFT = 4, PAD_RIGHT = 8, PAD_START = 0x10, PAD_BACK = 0x20, PAD_LB = 0x100, PAD_RB = 0x200, PAD_A = 0x1000, PAD_B = 0x2000, PAD_X = 0x4000, PAD_Y = 0x8000 };
static bool padHit(WORD b) { return (g_padNow & b) && !(g_padPrev & b); }
static bool held(int k) { return k > 0 && k < 256 && g_key[k]; }
static bool hitK(int k) { return k > 0 && k < 256 && g_hit[k]; }

// rebindable keys: two per action (slot 1 suits the arrow keys, slot 2 suits WASD)
enum Act { A_UP, A_DOWN, A_LEFT, A_RIGHT, A_SHOOT, A_FOCUS, A_BOMB, A_SKIP, A_COUNT };
static const char* ACT_NAME[A_COUNT] = { "MOVE UP", "MOVE DOWN", "MOVE LEFT", "MOVE RIGHT", "SHOOT", "FOCUS", "DYNAMITE", "SKIP TALK" };
static const char* ACT_CFG[A_COUNT] = { "bind_up", "bind_down", "bind_left", "bind_right", "bind_shoot", "bind_focus", "bind_dynamite", "bind_skip" };
static const int BIND_DEFAULT[A_COUNT][2] = { { VK_UP, 'W' }, { VK_DOWN, 'S' }, { VK_LEFT, 'A' }, { VK_RIGHT, 'D' }, { 'Z', 'J' }, { VK_SHIFT, 'L' }, { 'X', 'K' }, { VK_CONTROL, 0 } };
static int g_bind[A_COUNT][2]; static bool g_autofire = false;
static void resetBinds() { memcpy(g_bind, BIND_DEFAULT, sizeof g_bind); }
static bool actHeld(int a) { return held(g_bind[a][0]) || held(g_bind[a][1]); }
static bool actHit(int a) { return hitK(g_bind[a][0]) || hitK(g_bind[a][1]); }
static void keyName(int vk, char* out, size_t n) {
    if (vk <= 0) { snprintf(out, n, "---"); return; }
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) { snprintf(out, n, "%c", vk); return; }
    if (vk >= VK_F1 && vk <= VK_F24) { snprintf(out, n, "F%d", vk - VK_F1 + 1); return; }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { snprintf(out, n, "NUM %d", vk - VK_NUMPAD0); return; }
    const char* s = 0;
    switch (vk) {
    case VK_UP: s = "UP"; break; case VK_DOWN: s = "DOWN"; break; case VK_LEFT: s = "LEFT"; break; case VK_RIGHT: s = "RIGHT"; break;
    case VK_SHIFT: s = "SHIFT"; break; case VK_CONTROL: s = "CTRL"; break; case VK_MENU: s = "ALT"; break; case VK_SPACE: s = "SPACE"; break;
    case VK_RETURN: s = "ENTER"; break; case VK_TAB: s = "TAB"; break; case VK_BACK: s = "BACKSPACE"; break; case VK_CAPITAL: s = "CAPS"; break;
    case VK_INSERT: s = "INSERT"; break; case VK_DELETE: s = "DELETE"; break; case VK_HOME: s = "HOME"; break; case VK_END: s = "END"; break;
    case VK_PRIOR: s = "PG UP"; break; case VK_NEXT: s = "PG DN"; break; case VK_ADD: s = "NUM +"; break; case VK_SUBTRACT: s = "NUM -"; break;
    case VK_MULTIPLY: s = "NUM *"; break; case VK_DIVIDE: s = "NUM /"; break; case VK_DECIMAL: s = "NUM ."; break;
    }
    if (s) { snprintf(out, n, "%s", s); return; }
    UINT ch = MapVirtualKeyA((UINT)vk, 2) & 0x7fff;
    if (ch > 32 && ch < 127) { snprintf(out, n, "%c", (char)toupper((int)ch)); return; }
    snprintf(out, n, "KEY %d", vk);
}
static bool menuUp() { return g_hit[VK_UP] || actHit(A_UP) || padHit(PAD_UP); }
static bool menuDown() { return g_hit[VK_DOWN] || actHit(A_DOWN) || padHit(PAD_DOWN); }
static bool menuLeft() { return g_hit[VK_LEFT] || actHit(A_LEFT) || padHit(PAD_LEFT); }
static bool menuRight() { return g_hit[VK_RIGHT] || actHit(A_RIGHT) || padHit(PAD_RIGHT); }
static bool menuOk() { return g_hit['Z'] || g_hit[VK_RETURN] || actHit(A_SHOOT) || padHit(PAD_A); }
static bool menuBack() { return g_hit[VK_ESCAPE] || g_hit['X'] || actHit(A_BOMB) || padHit(PAD_B); }
static Input readInput() {
    Input in; memset(&in, 0, sizeof in);
    in.up = actHeld(A_UP) || (g_padNow & PAD_UP); in.down = actHeld(A_DOWN) || (g_padNow & PAD_DOWN);
    in.left = actHeld(A_LEFT) || (g_padNow & PAD_LEFT); in.right = actHeld(A_RIGHT) || (g_padNow & PAD_RIGHT);
    bool shootKey = actHeld(A_SHOOT) || (g_padNow & PAD_A);
    in.shot = g_autofire ? true : shootKey; in.pShot = actHit(A_SHOOT) || padHit(PAD_A);
    in.bomb = actHeld(A_BOMB) || (g_padNow & (PAD_B | PAD_X)); in.pBomb = actHit(A_BOMB) || padHit(PAD_B) || padHit(PAD_X);
    in.focus = actHeld(A_FOCUS) || (g_padNow & (PAD_LB | PAD_RB));
    in.skip = actHeld(A_SKIP) || (g_padNow & PAD_Y);
    return in;
}
static void cfgBindLine(const char* line) {
    char k[64]; int a = 0, b = 0, n = sscanf(line, "%63s %d %d", k, &a, &b);
    if (n >= 2 && !strcmp(k, "autofire")) g_autofire = a != 0;
    for (int i = 0; i < A_COUNT; i++) if (n == 3 && !strcmp(k, ACT_CFG[i])) { g_bind[i][0] = (a > 0 && a < 256) ? a : 0; g_bind[i][1] = (b > 0 && b < 256) ? b : 0; }
}
static void cfgBindWrite(FILE* f) {
    fprintf(f, "autofire %d\n", g_autofire ? 1 : 0);
    for (int i = 0; i < A_COUNT; i++) fprintf(f, "%s %d %d\n", ACT_CFG[i], g_bind[i][0], g_bind[i][1]);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 999 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
}

// ------------------------------------------------------------------ the program's screens
enum Screen { SC_TITLE, SC_GAME, SC_PAUSE, SC_CONTROLS, SC_DIFF, SC_WEAPON, SC_STAGESEL, SC_BOARD, SC_MUSIC, SC_STORY, SC_STORE, SC_RESULTS };
static bool isMenu(Screen s) { return s == SC_TITLE || s == SC_CONTROLS || s == SC_DIFF || s == SC_WEAPON || s == SC_STAGESEL || s == SC_BOARD || s == SC_MUSIC; }
static Renderer R; static Game G; static Audio A; static FrameDesc F; static Screen g_screen = SC_TITLE; static float g_clock;
static int g_menu = 0, g_pauseSel = 0, g_overSel = 0;
static int g_ctlSel = 0, g_ctlCol = 1; static bool g_listen = false;
enum { CTL_AUTO = A_COUNT, CTL_RESET, CTL_BACK, CTL_ROWS };
// what the menus are putting together
static int g_runMode = MODE_GAME, g_diffSel = 1, g_weaponSel = 0, g_stageSel = 0, g_boardSel = 0, g_boardDiff = 1, g_musicSel = 0, g_storeSel = 0;
static const std::vector<Page>* g_story = 0; static int g_page = 0, g_pageT = 0; enum { NEXT_GAME, NEXT_RESULTS, NEXT_TITLE }; static int g_storyNext = NEXT_GAME;
static char g_storeMsg[200] = ""; static char g_boardMsg[64] = ""; static int g_boardMsgT = 0;
static std::vector<std::string> g_newUnlocks; static bool g_winSeen = false;
static const char* TITLE_ITEMS[8] = { "START", "EXTRA", "PRACTICE", "WANTED BOARD", "MUSIC ROOM", "VOLUME", "CONTROLS", "QUIT" };

static std::vector<std::string> wrap(const char* s, int maxw) {
    std::vector<std::string> out; std::string line, word;
    auto flush = [&]() { if (word.empty()) return; std::string t = line.empty() ? word : line + " " + word; if (Draw::width(t.c_str()) > maxw && !line.empty()) { out.push_back(line); line = word; } else line = t; word.clear(); };
    for (const char* p = s; ; p++) { if (*p == ' ' || !*p) { flush(); if (!*p) break; } else word += *p; }
    if (!line.empty()) out.push_back(line); return out;
}
static void para(Draw& d, float x, float y, const char* s, int maxw, Col c, int sc = 1, float lh = 14, int chars = 1 << 30) {
    std::vector<std::string> L = wrap(s, maxw / sc); int left = chars;
    for (size_t i = 0; i < L.size() && left > 0; i++) { std::string t = L[i].substr(0, (size_t)tmin(left, (int)L[i].size())); d.text(x, y + i * lh, t.c_str(), c, sc, 0); left -= (int)L[i].size() + 1; }
}
static Col mulc(Col a, Col b) { return C(a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a); }
static bool weaponOpen(int w) { return w == W_PEACE || (w == W_SCATTER && SV.scatter) || (w == W_RIFLE && SV.rifle); }
static bool diffOpen(int d) { return d < 3 || SV.hell; }
static int hiIndex() { return G.mode == MODE_EXTRA ? 4 : G.diff; }

// unlocks: checked whenever something might have earned one
static void checkUnlocks() {
    auto give = [&](int& flag, const char* msg) { if (!flag) { flag = 1; g_newUnlocks.push_back(msg); } };
    if (SV.reached >= 3) give(SV.scatter, "THE SCATTERGUN IS YOURS");
    int anyClear = SV.clears[0] + SV.clears[1] + SV.clears[2] + SV.clears[3];
    if (anyClear) give(SV.rifle, "THE SHARPS RIFLE IS YOURS");
    if (SV.goodEnd && (SV.clears[1] + SV.clears[2] + SV.clears[3]) > 0) give(SV.extra, "THE EXTRA STAGE IS OPEN");
    if (SV.clears[2] + SV.clears[3]) give(SV.hell, "HELLBOUND DIFFICULTY IS OPEN");
}
static void recordHi() { if (G.mode == MODE_GAME || G.mode == MODE_EXTRA) { int i = hiIndex(); if (G.score > SV.hi[i]) SV.hi[i] = G.score; } saveSave(); }
static void openStory(const std::vector<Page>* s, int next) { g_story = s; g_page = 0; g_pageT = 0; g_storyNext = next; g_screen = SC_STORY; }
static void beginRun() {
    SV.lastDiff = g_diffSel < 4 ? g_diffSel : SV.lastDiff; SV.lastWeapon = g_weaponSel; saveSave();
    g_winSeen = false; g_newUnlocks.clear();
    if (g_runMode == MODE_EXTRA) G.newRun(MODE_EXTRA, 4, g_weaponSel, 5);
    else if (g_runMode == MODE_STAGE) G.newRun(MODE_STAGE, g_diffSel, g_weaponSel, g_stageSel);
    else G.newRun(MODE_GAME, g_diffSel, g_weaponSel, 0);
    G.hiscore = SV.hi[hiIndex()]; g_screen = SC_GAME;
}

// ------------------------------------------------------------------ the playfield
static void drawPlayfield(Draw& d) {
    d.ox = PF_X; d.oy = PF_Y;
    d.rectUV(0, 0, PF_W, PF_H, 0, 0, PF_W, PF_H, C(1, 1, 1), M_GROUND);
    if (G.deadT > 0) d.rect(0, 0, PF_W, PF_H, C(.1f, .2f, .35f, .25f * clampf(G.deadT / 30.0f, 0, 1)));   // Dead Eye: the world goes cold and slow
    // the boss's backdrop during a spell card
    if (G.boss.active && G.boss.isCard() && !G.boss.dying) { float k = clampf(G.boss.t / 40.0f, 0, 1); d.rect(0, 0, PF_W, PF_H, C(.05f, .02f, .02f, .35f * k)); d.shape(M_BURST, G.boss.p.x, G.boss.p.y, 330, 330, 0, fade(G.boss.col, .28f * k)); }
    // spell card cut-in: the boss sweeps across behind the bullets as the card is declared
    if (G.boss.active && G.boss.isCard() && !G.boss.dying && G.boss.t < 110) {
        float t = (float)G.boss.t, in = smooth(0, 22, t), out = smooth(80, 110, t), a = in * (1 - out);
        float x = lerpf(PF_W + 80, PF_W * .66f, in) - t * .35f - out * 120, y = PF_H * .44f;
        auto band = [&](float y0, float y1, Col c) { vec2 p[4] = { V2(0, y0), V2(PF_W, y0 - 40), V2(PF_W, y1 - 40), V2(0, y1) }; d.quad4(p, 0, 0, 1, 1, c, M_FLAT); };
        band(y - 70, y + 80, fade(G.boss.col, .22f * a)); band(y - 74, y - 70, fade(GOLD, .7f * a)); band(y + 80, y + 84, fade(GOLD, .7f * a));
        d.sprite(G.boss.sprite, x, y - 10, 8, 0, C(1, 1, 1, .65f * a), true);
        for (int i = 0; i < 5; i++) { float sx = fmodf(t * 3 + i * 96, PF_W + 100) - 50; d.text(sx, y + 88 - sx * (40.0f / PF_W), "SPELL CARD", fade(GOLD, .4f * a), 1, 1, false); }
    }
    // warnings: a buffalo about to charge, lightning about to fall, a ghost train about to pass
    for (const Enemy& e : G.en) if (e.warn) { float a = (e.t / 4) % 2 ? .3f : .12f; d.rect(e.p.x - 16, 0, 32, PF_H, fade(RED, a)); d.text(e.p.x, 30, "!", fade(WHITE, .8f), 2, 1); }
    for (const Lane& L : G.lanes) if (L.t < 50) {
        float a = (L.t / 4) % 2 ? .35f : .15f;
        if (L.vert) { d.rect(L.pos - 8, 0, 16, PF_H, fade(L.col, a)); d.text(L.pos, 8, "!", fade(WHITE, .8f), 2, 1); }
        else { d.rect(0, L.pos - 7, PF_W, 14, fade(L.col, a)); d.text(L.dir > 0 ? 6.0f : PF_W - 6, L.pos - 4, L.dir > 0 ? ">>>" : "<<<", fade(WHITE, .8f), 1, L.dir > 0 ? 0 : 2); }
    }
    // your shots: cool blue (silver when the silver bullets are in) so they never read as enemy bullets
    for (const Shot& s : G.sh) {
        Col c = s.pierce && s.kind != 3 ? C(.85f, .9f, 1, .6f) : C(.55f, .85f, 1, .5f);
        if (s.kind == 0) d.shape(M_SHELL, s.p.x, s.p.y, 10, 4, angleOf(s.v), c);
        else if (s.kind == 1) d.shape(M_STAR, s.p.x, s.p.y, 6, 6, g_clock * 9, C(.7f, .9f, 1, .55f));
        else if (s.kind == 2) d.shape(M_ORB, s.p.x, s.p.y, 3.2f, 3.2f, 0, C(.75f, .9f, 1, .6f));
        else { d.shape(M_GLOW, s.p.x, s.p.y, 12, 12, 0, C(.4f, .7f, 1, .35f)); d.shape(M_SHELL, s.p.x, s.p.y, 18, 4, angleOf(s.v), C(.9f, .97f, 1, .7f)); }
    }
    // enemies
    for (const Enemy& e : G.en) {
        float sc = 2 * e.scale, ang = e.sprite == SP_TUMBLE ? e.a : 0; Col c = e.sprite == SP_GHOST ? C(1, 1, 1, .62f + .2f * sinf(e.t * .2f)) : C(1, 1, 1); c = mulc(c, e.tint);
        if (e.sprite == SP_VULTURE || e.sprite == SP_CROW || e.sprite == SP_BAT) { float flap = .75f + .25f * fabsf(sinf(e.t * (e.sprite == SP_BAT ? .45f : .25f))); const AtlasRect& r = g_spr[e.sprite]; d.rectUV(e.p.x - r.w * sc * flap * .5f, e.p.y - r.h * sc * .5f, r.w * sc * flap, r.h * sc, r.u0, r.v0, r.u1, r.v1, c, M_TEX); }
        else d.sprite(e.sprite, e.p.x, e.p.y, sc, ang, c, e.sprite == SP_CART && e.v.x < 0);
        if (e.sprite == SP_COIL && (e.t / 3) % 2) d.shape(M_GLOW, e.p.x, e.p.y - 12, 18, 18, 0, fade(YELLOW, .5f));
        if (e.flashT > 0) d.shape(M_GLOW, e.p.x, e.p.y, e.r * 2.2f, e.r * 2.2f, 0, C(1, 1, 1, .6f));
        if (e.big) { float w = 60; d.rect(e.p.x - w * .5f, e.p.y - 44, w, 3, C(0, 0, 0, .6f)); d.rect(e.p.x - w * .5f, e.p.y - 44, w * clampf(e.hp / e.maxhp, 0, 1), 3, ORANGE); }
    }
    // the boss
    const Boss& b = G.boss;
    if (b.active) {
        float bob = sinf(g_clock * 2.2f) * 3, sh = b.dying ? rnd(-3, 3) : 0;
        d.shape(M_RING, b.p.x, b.p.y, 50, 50, 0, fade(b.col, .55f), .07f);
        for (int i = 0; i < 6; i++) { float a = g_clock * 1.3f + i * TAU / 6; d.shape(M_STAR, b.p.x + cosf(a) * 50, b.p.y + sinf(a) * 50, 6, 6, a, fade(GOLD, .8f)); }
        d.shape(M_GLOW, b.p.x, b.p.y, 60, 60, 0, fade(b.col, .5f));
        d.sprite(b.sprite, b.p.x + sh, b.p.y + bob + sh, 2);
        if (b.hitT > 0 && (G.frame & 2)) d.sprite(b.sprite, b.p.x + sh, b.p.y + bob + sh, 2, 0, C(.45f, .45f, .5f, 0));
    }
    // you
    if (G.state != GS_OVER && !G.dying) {
        bool blink = G.invuln > 0 && (G.frame / 3) % 2;
        d.sprite(SP_PLAYER, G.pp.x, G.pp.y, 2, G.lean * .12f, C(1, 1, 1, blink ? .35f : 1));
        if (G.power >= 2) { vec2 so[2]; G.spurPos(so); for (int i = 0; i < 2; i++) { d.shape(M_GLOW, so[i].x, so[i].y, 12, 12, 0, fade(GOLD, .5f)); d.shape(M_STAR, so[i].x, so[i].y, 7, 7, g_clock * (i ? 6 : -6), G.silverT > 0 ? SILVER : GOLD); } }
        if (G.shield > 0) d.shape(M_RING, G.pp.x, G.pp.y, 20 + sinf(g_clock * 4) * 1.5f, 20 + sinf(g_clock * 4) * 1.5f, 0, C(.8f, .88f, 1, .55f), .06f);
        if (G.shieldFx > 0) d.shape(M_RING, G.pp.x, G.pp.y, 20 + (40 - G.shieldFx) * 2.0f, 20 + (40 - G.shieldFx) * 2.0f, 0, C(.8f, .88f, 1, G.shieldFx / 40.0f), .05f);
        if (G.lassoT > 0) d.shape(M_RING, G.pp.x, G.pp.y, 34, 34, g_clock * 3, C(.9f, .7f, .4f, .35f), .04f);
    }
    // items
    static const int PSPR[5] = { SP_P_RAPID, SP_P_SILVER, SP_LIFE, SP_P_LASSO, SP_P_DEADEYE };
    for (const Item& k : G.it) {
        switch (k.type) {
        case I_POWER: d.sprite(SP_POWER, k.p.x, k.p.y, 1.4f); break;
        case I_BIGPOWER: d.sprite(SP_POWER, k.p.x, k.p.y, 2.4f); break;
        case I_POINT: d.sprite(SP_COIN, k.p.x, k.p.y, 1.4f); break;
        case I_STAR: d.shape(M_STAR, k.p.x, k.p.y, 4, 4, k.t * .2f, C(1, .95f, .6f, .85f)); break;
        case I_BOMB: d.sprite(SP_DYNAMITE, k.p.x, k.p.y, 2); break;
        case I_LIFE: d.shape(M_GLOW, k.p.x, k.p.y, 22, 22, 0, fade(GOLD, .6f)); d.sprite(SP_LIFE, k.p.x, k.p.y, 2); break;
        default: {   // a pickup: a little crate that glows
            float pulse = .45f + .2f * sinf(k.t * .2f);
            d.shape(M_GLOW, k.p.x, k.p.y, 26, 26, 0, fade(CYAN, pulse)); d.shape(M_RING, k.p.x, k.p.y, 13, 13, k.t * .05f, fade(WHITE, .6f), .1f);
            d.sprite(PSPR[k.type - I_RAPID], k.p.x, k.p.y, 2, 0, k.type == I_BADGE ? SILVER : C(1, 1, 1)); break; }
        }
        if (k.p.y < -6) d.shape(M_ORB, k.p.x, 4, 3, 3, 0, k.type == I_POWER || k.type == I_BIGPOWER ? RED : k.type >= I_RAPID ? CYAN : GOLD);
    }
    // the dynamite: the stick flying out, then the blast
    if (G.bombT > 0) {
        float t = 150.0f - G.bombT;
        if (t < 22) { float k = t / 22; vec2 p = G.pp + (G.bombP - G.pp) * k; p.y -= sinf(k * PI) * 40; d.sprite(SP_DYNAMITE, p.x, p.y, 2, t * .4f); d.shape(M_GLOW, p.x + 6, p.y - 8, 8, 8, 0, C(1, .9f, .4f)); }
        else { float rad = tmin(260.0f, (t - 22) * 7), a = clampf(G.bombT / 60.0f, 0, 1); d.shape(M_GLOW, G.bombP.x, G.bombP.y, rad * 1.2f, rad * 1.2f, 0, C(1, .55f, .15f, .7f * a)); d.shape(M_RING, G.bombP.x, G.bombP.y, rad, rad, 0, C(1, .85f, .4f, a), .06f); }
    }
    for (const Part& q : G.pa) { float a = q.life / q.max; if (q.mode == 6) d.shape(M_RING, q.p.x, q.p.y, q.size, q.size, 0, fade(q.c, a), .12f); else d.shape(M_GLOW, q.p.x, q.p.y, q.size * 2, q.size * 2, 0, fade(q.c, a)); }
    // enemy bullets, on top of everything but the words
    for (const Bullet& q : G.bu) {
        float sz = q.size; Col c = q.col;
        if (q.delay > 0) { if (q.keep >= 400) { d.shape(M_ORB, q.p.x, q.p.y, sz, sz, 0, fade(c, .3f)); continue; } float k = q.delay / 8.0f; d.shape(M_GLOW, q.p.x, q.p.y, sz * (2 + 2 * k), sz * (2 + 2 * k), 0, fade(c, .8f)); continue; }
        vec2 v = dir(q.ang) * q.spd; v.y += q.gy; float ang = angleOf(v);
        if (q.evType == EV_BURST && q.evT > q.t && (q.evT - q.t) < 20 && (q.t / 3) % 2) d.shape(M_GLOW, q.p.x, q.p.y, sz * 2.6f, sz * 2.6f, 0, fade(WHITE, .5f));   // a fuse about to blow
        switch (q.shape) {
        case B_RICE: d.shape(M_ORB, q.p.x, q.p.y, sz, sz * .5f, ang, c); break;
        case B_SHELL: d.shape(M_SHELL, q.p.x, q.p.y, sz, sz * .55f, ang, c); break;
        case B_STAR: d.shape(M_STAR, q.p.x, q.p.y, sz, sz, q.t * q.spin, c); break;
        case B_BIG: d.shape(M_GLOW, q.p.x, q.p.y, sz * 1.8f, sz * 1.8f, 0, fade(c, .5f)); d.shape(M_ORB, q.p.x, q.p.y, sz, sz, 0, c); break;
        default: d.shape(M_ORB, q.p.x, q.p.y, sz, sz, 0, c); break;
        }
    }
    if (G.focus && !G.dying && G.state != GS_OVER) { d.shape(M_RING, G.pp.x, G.pp.y, 22, 22, g_clock, C(1, 1, 1, .5f), .08f); d.shape(M_ORB, G.pp.x, G.pp.y, 4.5f, 4.5f, 0, C(1, .25f, .2f)); }
    for (const Popup& u : G.pops) d.text(clampf(u.p.x, Draw::width(u.txt) * .5f + 3, PF_W - Draw::width(u.txt) * .5f - 3), u.p.y, u.txt, fade(u.c, clampf(u.t / 20.0f, 0, 1)), 1, 1);
}

static void drawBossHud(Draw& d) {
    const Boss& b = G.boss; if (!b.active || G.state == GS_DIALOG) return;
    int left = 0; for (int i = b.phase + 1; i < (int)b.phases.size(); i++) if (b.phases[i].card) left++;
    d.text(6, 5, b.name, b.col, 1); float nx = 10.0f + Draw::width(b.name);
    for (int i = 0; i < left; i++) d.shape(M_STAR, nx + 6 + i * 12, 9, 5, 5, 0, GOLD);
    float bw = PF_W - 60; d.rect(6, 17, bw, 4, C(0, 0, 0, .55f)); if (!b.dying) d.rect(6, 17, bw * clampf(b.hp / b.maxhp, 0, 1), 4, b.isCard() ? C(1, .3f, .25f) : C(1, .85f, .75f));
    int secs = (b.timeLeft + 59) / 60; if (!b.dying) d.textf(PF_W - 6, 4, secs <= 10 ? C(1, .35f, .3f) : WHITE, 2, 2, "%02d", tmin(secs, 99));
    if (b.isCard() && !b.dying) {
        float k = smooth(0, 50, (float)b.t); const char* nm = b.phases[b.phase].card; float y = lerpf(PF_H - 80, 26, k);
        float w = (float)Draw::width(nm) + 16; d.rect(PF_W - w - 4, y - 3, w, 15, C(.15f, .03f, .02f, .65f)); d.rect(PF_W - w - 4, y + 12, w, 1, GOLD);
        d.text(PF_W - 12, y, nm, C(1, .92f, .75f), 1, 2);
        if (k >= 1) { if (b.capture) d.textf(PF_W - 12, y + 16, fade(SAND, .85f), 1, 2, "BONUS %lld", G.cardBonus(b.phases[b.phase])); else d.text(PF_W - 12, y + 16, "BONUS FAILED", fade(C(1, .4f, .3f), .85f), 1, 2); }
    }
    if (!b.dying) { d.rect(b.p.x - 14, PF_H - 6, 28, 6, C(.1f, 0, 0, .7f)); d.text(b.p.x, PF_H - 8, "BOSS", C(1, .5f, .4f), 1, 1, false); }
}

static void drawDialog(Draw& d) {
    if ((G.state != GS_DIALOG && G.state != GS_TALK2) || G.dlgI >= (int)G.dlg.size()) return;
    const DLine& L = G.dlg[G.dlgI]; float bx = 10, by = PF_H - 104, bw = PF_W - 20, bh = 94;
    d.sprite(SP_PLAYER, 64, PF_H - 160, 6, 0, L.who == 0 ? C(1, 1, 1) : C(.35f, .3f, .3f, .8f));
    d.sprite(G.boss.sprite, PF_W - 64, PF_H - 170, 5, 0, L.who == 1 ? C(1, 1, 1) : C(.35f, .3f, .3f, .8f), true);
    d.rect(bx, by, bw, bh, C(.08f, .04f, .02f, .95f)); d.frame(bx, by, bw, bh, 1, C(.85f, .6f, .3f, .9f)); d.frame(bx + 2, by + 2, bw - 4, bh - 4, 1, C(.4f, .25f, .12f, .9f));
    const char* who = L.who == 0 ? "THE DRIFTER" : G.boss.name; Col wc = L.who == 0 ? C(.6f, .8f, 1) : G.boss.col;
    d.text(bx + 10, by + 8, who, wc, 1);
    int typed = tmin((int)strlen(L.t), G.dlgT * 2);
    para(d, bx + 12, by + 26, L.t, (int)bw - 24, WHITE, 1, 14, typed);
    if (typed >= (int)strlen(L.t) && fmodf(g_clock, 1.0f) < .6f) { char kn[24], pr[40]; keyName(g_bind[A_SHOOT][0] > 0 ? g_bind[A_SHOOT][0] : g_bind[A_SHOOT][1], kn, sizeof kn); snprintf(pr, sizeof pr, "%s >", kn); d.text(bx + bw - 10, by + bh - 14, pr, SAND, 1, 2); }
}

static void drawMessages(Draw& d) {
    if (G.bannerT > 0) { float a = clampf(G.bannerT / 30.0f, 0, 1) * clampf((240 - G.bannerT) / 20.0f + 1, 0, 1);
        if (G.sub[0]) { char b[24]; if (G.stage == 5) snprintf(b, sizeof b, "EXTRA STAGE"); else snprintf(b, sizeof b, "STAGE %d", G.stage + 1); d.text(PF_W * .5f, 120, b, fade(SAND, a), 2, 1); }
        d.text(PF_W * .5f, 148, G.banner, fade(G.bannerCol, a), Draw::width(G.banner, 3) > PF_W - 20 ? 2 : 3, 1); if (G.sub[0]) d.text(PF_W * .5f, 182, G.sub, fade(WHITE, a * .85f), 1, 1); }
    if (G.cardMsgT > 0 && G.cardMsg[0]) { float a = clampf(G.cardMsgT / 30.0f, 0, 1); bool good = G.cardMsgBonus > 0;
        d.text(PF_W * .5f, 96, G.cardMsg, fade(good ? GOLD : C(1, .5f, .4f), a), 2, 1); if (good) d.textf(PF_W * .5f, 120, fade(WHITE, a), 2, 1, "%lld", G.cardMsgBonus); }
    if (G.state == GS_CLEAR) { float a = clampf(G.stateT / 30.0f, 0, 1), m = DIFF_SCORE[G.diff];
        d.rect(40, 110, PF_W - 80, 190, C(.08f, .04f, .02f, .8f * a)); d.frame(40, 110, PF_W - 80, 190, 1, fade(GOLD, a));
        d.text(PF_W * .5f, 122, "STAGE CLEAR!", fade(GOLD, a), 3, 1);
        auto row = [&](float y, const char* l, Col vc, const char* fmt, long long v) { d.text(64, y, l, fade(SAND, a), 1, 0); d.textf(PF_W - 64, y, fade(vc, a), 1, 2, fmt, v); };
        row(164, "STAGE BONUS", WHITE, "%lld", 2000000LL * (G.stage + 1));
        row(180, "GRAZE x 1000", WHITE, "%lld", (long long)G.stageGraze);
        row(196, "COINS x 2000", WHITE, "%lld", (long long)G.stagePoints);
        if (G.stageMisses == 0) row(212, "NO MISS", GOLD, "%lld", 3000000LL); else row(212, "NO MISS", C(.6f, .5f, .45f), "-%lld", 0LL);
        d.text(64, 228, DIFF_NAME[G.diff], fade(DIFF_COL[G.diff], a), 1, 0); d.textf(PF_W - 64, 228, fade(WHITE, a), 1, 2, "x %.1f", m);
        d.textf(PF_W * .5f, 250, fade(GOLD, a), 2, 1, "TOTAL %lld", G.clearBonus);
        if (G.mode == MODE_GAME) d.textf(PF_W * .5f, 276, fade(C(.6f, 1, .6f), a), 1, 1, "BOUNTY CASH +$%d   ($%d IN YOUR POCKET)", G.clearCash, G.cash); }
    if (G.state == GS_OVER && G.stateT > 40) { float a = clampf((G.stateT - 40) / 30.0f, 0, 1);
        d.rect(0, 0, PF_W, PF_H, C(.1f, 0, 0, .5f * a)); d.text(PF_W * .5f, 150, "YOU'RE DEAD,", fade(C(1, .35f, .25f), a), 3, 1); d.text(PF_W * .5f, 182, "PARTNER.", fade(C(1, .35f, .25f), a), 3, 1);
        bool cont = G.mode == MODE_GAME;
        d.text(PF_W * .5f, 236, cont ? "CONTINUE?" : "TRY AGAIN?", fade(SAND, a), 2, 1);
        const char* o[2] = { cont ? "SADDLE UP AGAIN" : "ONE MORE TIME", "RIDE OFF INTO THE SUNSET" }; for (int i = 0; i < 2; i++) d.text(PF_W * .5f, 266 + i * 20.0f, o[i], fade(i == g_overSel ? GOLD : C(.7f, .6f, .5f), a), 1, 1);
        if (cont) d.text(PF_W * .5f, 320, "(SCORE GOES BACK TO ZERO, NO TRUE ENDING)", fade(C(.7f, .6f, .5f), a * .8f), 1, 1); }
    if (G.state == GS_DONE && G.mode == MODE_SPELL) { float a = clampf(G.stateT / 20.0f, 0, 1);
        d.text(PF_W * .5f, 180, G.spCaptured ? "CAPTURED!" : "NOT THIS TIME", fade(G.spCaptured ? GOLD : C(1, .5f, .4f), a), 3, 1); }
}

static void drawPanel(Draw& d) {
    d.ox = d.oy = 0;
    d.rectUV(0, 0, SCENE_W, PF_Y, 0, 0, SCENE_W, PF_Y, C(1, 1, 1), M_WOOD);
    d.rectUV(0, PF_Y + PF_H, SCENE_W, SCENE_H - PF_Y - PF_H, 0, PF_Y + PF_H, SCENE_W, SCENE_H, C(1, 1, 1), M_WOOD);
    d.rectUV(0, PF_Y, PF_X, PF_H, 0, PF_Y, PF_X, PF_Y + PF_H, C(1, 1, 1), M_WOOD);
    d.rectUV(PF_X + PF_W, PF_Y, SCENE_W - PF_X - PF_W, PF_H, PF_X + PF_W, PF_Y, SCENE_W, PF_Y + PF_H, C(1, 1, 1), M_WOOD);
    d.frame(PF_X - 3, PF_Y - 3, PF_W + 6, PF_H + 6, 2, C(.1f, .05f, .03f)); d.frame(PF_X - 1, PF_Y - 1, PF_W + 2, PF_H + 2, 1, C(.85f, .62f, .3f));
    float x = 436, r = 620; Col lab = C(.98f, .84f, .55f);
    d.rect(x - 6, 22, r - x + 12, 220, C(.86f, .74f, .52f)); d.frame(x - 6, 22, r - x + 12, 220, 1, C(.45f, .3f, .15f));
    for (int i = 0; i < 4; i++) { float px = i & 1 ? r + 2 : x - 2, py = i & 2 ? 236.0f : 28.0f; d.rect(px - 1, py - 1, 3, 3, C(.4f, .4f, .45f)); }
    Col ink = C(.22f, .1f, .05f), red = C(.62f, .12f, .08f);
    auto row = [&](float y, const char* l, const char* v) { d.text(x + 4, y, l, ink, 1, 0, false); d.text(r - 4, y, v, ink, 1, 2, false); };
    char b[64];
    snprintf(b, sizeof b, "%010lld", G.hiscore); d.text(x + 4, 32, "HI-SCORE", red, 1, 0, false); d.text(r - 4, 44, b, ink, 1, 2, false);
    snprintf(b, sizeof b, "%010lld", G.score); d.text(x + 4, 62, "SCORE", red, 1, 0, false); d.text(r - 4, 74, b, ink, 1, 2, false);
    d.rect(x + 2, 90, r - x - 4, 1, fade(ink, .5f));
    d.text(x + 4, 98, "LIVES", ink, 1, 0, false); for (int i = 0; i < tmin(G.lives, 8); i++) d.sprite(SP_LIFE, r - 8 - i * 12.0f, 102, 1.2f);
    d.text(x + 4, 118, "DYNAMITE", ink, 1, 0, false); for (int i = 0; i < tmin(G.bombs, 8); i++) d.sprite(SP_BOMBICON, r - 8 - i * 12.0f, 122, 1.2f);
    d.rect(x + 2, 136, r - x - 4, 1, fade(ink, .5f));
    snprintf(b, sizeof b, G.power >= MAX_POWER ? "MAX" : "%.2f", G.power); row(144, "POWER", b);
    d.rect(x + 4, 157, r - x - 8, 4, C(.35f, .22f, .12f)); d.rect(x + 4, 157, (r - x - 8) * (G.power - 1) / (MAX_POWER - 1), 4, red);
    snprintf(b, sizeof b, "%d", G.graze); row(170, "GRAZE", b);
    if (G.mode == MODE_GAME) snprintf(b, sizeof b, "$%d", G.cash); else snprintf(b, sizeof b, "-");
    row(186, "BOUNTY CASH", b);
    d.rect(x + 2, 202, r - x - 4, 1, fade(ink, .5f));
    if (G.mode == MODE_SPELL) snprintf(b, sizeof b, "WANTED BOARD"); else if (G.stage == 5) snprintf(b, sizeof b, "EXTRA STAGE"); else snprintf(b, sizeof b, "STAGE %d", G.stage + 1);
    d.text((x + r) * .5f, 210, b, red, 1, 1, false);
    d.text((x + r) * .5f, 224, STAGE_NAME[G.stage], ink, 1, 1, false);
    // the run, and what's working for you right now
    d.text(x, 252, DIFF_NAME[G.diff], DIFF_COL[G.diff], 1, 0); d.text(r, 252, WEAPON_NAME[G.weapon], lab, 1, 2);
    float py = 270; const int T[4] = { G.rapidT, G.silverT, G.lassoT, G.deadT }, TM[4] = { 600, 600, 300, 420 }; const char* TN[4] = { "RAPID FIRE", "SILVER BULLETS", "LASSO", "DEAD EYE" };
    for (int i = 0; i < 4; i++) if (T[i] > 0) { d.text(x, py, TN[i], CYAN, 1, 0); d.rect(r - 60, py + 3, 60, 4, C(0, 0, 0, .4f)); d.rect(r - 60, py + 3, 60.0f * T[i] / TM[i], 4, CYAN); py += 13; }
    if (G.shield > 0) { d.text(x, py, "BADGE", SILVER, 1, 0); for (int i = 0; i < G.shield; i++) d.sprite(SP_LIFE, r - 6 - i * 12.0f, py + 4, 1.2f, 0, SILVER); py += 13; }
    float ly = 336; d.text((x + r) * .5f + 2, ly + 2, "DEVIL'S", C(.12f, .04f, .02f, .8f), 3, 1, false); d.text((x + r) * .5f, ly, "DEVIL'S", GOLD, 3, 1, false);
    d.text((x + r) * .5f + 2, ly + 34, "GULCH", C(.12f, .04f, .02f, .8f), 4, 1, false); d.text((x + r) * .5f, ly + 32, "GULCH", C(1, .45f, .2f), 4, 1, false);
    const int acts[3] = { A_SHOOT, A_FOCUS, A_BOMB }; const char* lbl[3] = { "SHOOT", "FOCUS", "DYNAMITE" };
    for (int i = 0; i < 3; i++) {
        char k1[24], k2[24], line[80]; keyName(g_bind[acts[i]][0], k1, sizeof k1); keyName(g_bind[acts[i]][1], k2, sizeof k2);
        if (g_bind[acts[i]][1] > 0 && g_bind[acts[i]][0] > 0) snprintf(line, sizeof line, "%s  %s / %s", lbl[i], k1, k2); else snprintf(line, sizeof line, "%s  %s", lbl[i], g_bind[acts[i]][0] > 0 ? k1 : k2);
        if (i == 0 && g_autofire) snprintf(line, sizeof line, "SHOOT  AUTO-FIRE");
        d.text((x + r) * .5f, 428 + i * 13.0f, line, fade(lab, .7f), 1, 1);
    }
}

// ------------------------------------------------------------------ menus
static void menuBg(Draw& d, const char* title) {
    d.ox = d.oy = 0; d.rectUV(0, 0, SCENE_W, SCENE_H, 0, 0, 1, 1, C(1, 1, 1), M_SUNSET);
    d.rect(40, 24, SCENE_W - 80, 432, C(.12f, .06f, .03f, .82f)); d.frame(40, 24, SCENE_W - 80, 432, 1, C(.85f, .62f, .3f));
    if (title) d.text(SCENE_W * .5f, 36, title, GOLD, 3, 1);
}
static void cursor(Draw& d, float x, float y) { d.shape(M_STAR, x, y, 5, 5, g_clock * 3, GOLD); }
static Col itemCol(bool sel, bool open = true) { return !open ? C(.45f, .38f, .32f) : sel ? C(1, .95f, .6f) : C(.85f, .6f, .45f); }
static void footer(Draw& d, const char* s) { d.text(SCENE_W * .5f, 436, s, fade(SAND, .6f), 1, 1); }

static void controlsScreen(Draw& d) {
    menuBg(d, "CONTROLS");
    float cx1 = 380, cx2 = 470, nx = 136;
    d.text(cx1, 86, "KEY 1", fade(SAND, .7f), 1, 1); d.text(cx2, 86, "KEY 2", fade(SAND, .7f), 1, 1);
    char b[48];
    for (int i = 0; i < CTL_ROWS; i++) {
        float y = i < A_COUNT ? 104 + i * 22.0f : 104 + A_COUNT * 22.0f + 12 + (i - A_COUNT) * 24.0f;
        bool sel = i == g_ctlSel; Col nc = itemCol(sel);
        if (sel) cursor(d, nx - 12, y + 6);
        if (i < A_COUNT) {
            d.text(nx, y, ACT_NAME[i], nc, 1, 0);
            for (int s = 0; s < 2; s++) {
                float cx = s ? cx2 : cx1; bool here = sel && g_ctlCol == s;
                if (here) d.rect(cx - 42, y - 3, 84, 16, g_listen ? C(.7f, .2f, .08f, .7f + .3f * sinf(g_clock * 12)) : C(.5f, .3f, .1f, .8f));
                if (here && g_listen) snprintf(b, sizeof b, "?"); else keyName(g_bind[i][s], b, sizeof b);
                d.text(cx, y, b, here ? WHITE : (g_bind[i][s] > 0 ? SAND : fade(SAND, .4f)), 1, 1);
            }
        } else if (i == CTL_AUTO) {
            d.text(nx, y, "AUTO-FIRE", nc, 1, 0); d.text((cx1 + cx2) * .5f, y, g_autofire ? "< ON >" : "< OFF >", g_autofire ? GOLD : SAND, 1, 1);
        } else d.text(nx, y, i == CTL_RESET ? "RESET TO DEFAULTS" : "BACK", nc, 1, 0);
    }
    if (g_listen) { snprintf(b, sizeof b, "PRESS A KEY FOR %s", ACT_NAME[g_ctlSel]); d.text(SCENE_W * .5f, 398, b, GOLD, 1, 1); d.text(SCENE_W * .5f, 412, "ESC CANCELS", fade(SAND, .7f), 1, 1); }
    else { d.text(SCENE_W * .5f, 398, "ENTER CHANGES A KEY   DELETE CLEARS IT", fade(SAND, .8f), 1, 1); d.text(SCENE_W * .5f, 412, "LEFT / RIGHT PICKS KEY 1 OR 2   ESC GOES BACK", fade(SAND, .6f), 1, 1); }
    footer(d, "PADS ALWAYS WORK - STICK MOVES, A SHOOTS, B DYNAMITE, LB/RB FOCUS");
}
static void updateControls() {
    if (g_listen) {
        if (g_hit[VK_ESCAPE]) { g_listen = false; A.play(S_UI, .3f); return; }
        for (int k = 1; k < 256; k++) if (g_hit[k] && k != VK_F11) {
            for (int a = 0; a < A_COUNT; a++) for (int s = 0; s < 2; s++) if (g_bind[a][s] == k) g_bind[a][s] = 0;
            g_bind[g_ctlSel][g_ctlCol] = k; g_listen = false; saveCfg(); A.play(S_SELECT, .4f); return;
        }
        return;
    }
    if (menuUp()) { g_ctlSel = (g_ctlSel + CTL_ROWS - 1) % CTL_ROWS; A.play(S_UI, .3f); }
    if (menuDown()) { g_ctlSel = (g_ctlSel + 1) % CTL_ROWS; A.play(S_UI, .3f); }
    bool lr = menuLeft() || menuRight();
    if (g_ctlSel < A_COUNT) {
        if (lr) { g_ctlCol ^= 1; A.play(S_UI, .3f); }
        if (g_hit[VK_DELETE] || g_hit[VK_BACK]) { g_bind[g_ctlSel][g_ctlCol] = 0; saveCfg(); A.play(S_UI, .3f); }
        else if (g_hit[VK_RETURN] || g_hit['Z'] || actHit(A_SHOOT) || padHit(PAD_A)) { g_listen = true; A.play(S_UI, .4f); }
    } else if (g_ctlSel == CTL_AUTO) { if (lr || menuOk()) { g_autofire = !g_autofire; saveCfg(); A.play(S_UI, .4f); } }
    else if (menuOk()) { A.play(S_SELECT, .4f); if (g_ctlSel == CTL_RESET) { resetBinds(); saveCfg(); } else { g_screen = SC_TITLE; return; } }
    if (g_hit[VK_ESCAPE] || padHit(PAD_B)) { g_screen = SC_TITLE; A.play(S_UI, .3f); }
}

static void titleScreen(Draw& d) {
    d.ox = d.oy = 0;
    d.rectUV(0, 0, SCENE_W, SCENE_H, 0, 0, 1, 1, C(1, 1, 1), M_SUNSET);
    d.sprite(SP_PLAYER, 520, 336, 4, 0, C(.08f, .03f, .05f));
    float tx = fmodf(g_clock * 60, SCENE_W + 80) - 40; d.sprite(SP_TUMBLE, tx, 440 - fabsf(sinf(g_clock * 5)) * 18, 3, g_clock * 6, C(.5f, .32f, .2f));
    float y = 48;
    d.text(SCENE_W * .5f + 4, y + 4, "DEVIL'S GULCH", C(.2f, .03f, .02f, .9f), 6, 1, false); d.text(SCENE_W * .5f, y, "DEVIL'S GULCH", GOLD, 6, 1, false);
    d.text(SCENE_W * .5f, y + 66, "A BULLET HELL WESTERN", C(1, .9f, .7f), 2, 1);
    char b[48];
    for (int i = 0; i < 8; i++) {
        const char* s = TITLE_ITEMS[i]; bool open = true;
        if (i == 1 && !SV.extra) { s = "? ? ? ? ?"; open = false; }
        if (i == 5) { snprintf(b, sizeof b, "VOLUME  < %d >", cfg.volume); s = b; }
        bool sel = i == g_menu; float iy = 160 + i * 25.0f;
        if (sel) cursor(d, SCENE_W * .5f - Draw::width(s, 2) * .5f - 16, iy + 8);
        d.text(SCENE_W * .5f, iy, s, itemCol(sel, open), 2, 1);
    }
    const char* note[8] = { "THE WHOLE TRAIL: FIVE STAGES, THE GENERAL STORE BETWEEN THEM, AND THE STORY.",
        SV.extra ? "MIDNIGHT ON THE BONE FLATS. SOMETHING PALE IS WAITING." : "LOCKED: BEAT THE GAME ON GUNSLINGER OR HARDER WITHOUT CONTINUING.",
        "PLAY ANY STAGE YOU'VE REACHED, ON ITS OWN.", "TAKE ANOTHER SHOT AT ANY SPELL CARD YOU'VE SEEN.",
        "LISTEN TO THE MUSIC YOU'VE HEARD ON THE TRAIL.", "LEFT / RIGHT. - AND + WORK ANYWHERE.", "CHANGE KEYS, OR TURN ON AUTO-FIRE.", "SO LONG, PARTNER." };
    d.text(SCENE_W * .5f, 368, note[g_menu], fade(SAND, .85f), 1, 1);
    {
        char k[4][24]; const int acts[4] = { A_SHOOT, A_BOMB, A_FOCUS, A_SKIP };
        for (int i = 0; i < 4; i++) keyName(g_bind[acts[i]][0] > 0 ? g_bind[acts[i]][0] : g_bind[acts[i]][1], k[i], sizeof k[i]);
        char line[200];
        snprintf(line, sizeof line, "ARROWS OR WASD MOVE   %s SHOOT   %s DYNAMITE   %s FOCUS (SHOWS YOUR HITBOX)", g_autofire ? "AUTO" : k[0], k[1], k[2]);
        d.text(12, SCENE_H - 32, line, fade(SAND, .85f), 1, 0);
        snprintf(line, sizeof line, "%s SKIPS TALK   ESC PAUSE   F11 FULLSCREEN   REBIND KEYS IN CONTROLS", k[3]);
        d.text(12, SCENE_H - 18, line, fade(SAND, .65f), 1, 0);
    }
    long long best = 0; for (int i = 0; i < 5; i++) best = tmax(best, SV.hi[i]);
    if (best > 0) d.textf(SCENE_W - 12, 12, GOLD, 1, 2, "HI-SCORE %lld", best);
    int clears = SV.clears[0] + SV.clears[1] + SV.clears[2] + SV.clears[3];
    if (clears) d.textf(12, 12, fade(SAND, .8f), 1, 0, "CLEARS %d%s", clears, SV.goodEnd ? "   TRUE ENDING SEEN" : "");
}

static void diffScreen(Draw& d) {
    menuBg(d, "HOW TOUGH ARE YOU?");
    for (int i = 0; i < 4; i++) {
        bool sel = i == g_diffSel, open = diffOpen(i); float y = 100 + i * 70.0f;
        if (sel) { d.rect(70, y - 8, SCENE_W - 140, 60, C(.4f, .2f, .08f, .5f)); cursor(d, 86, y + 8); }
        d.text(104, y, open ? DIFF_NAME[i] : "? ? ? ? ?", open ? DIFF_COL[i] : C(.45f, .38f, .32f), 2, 0);
        para(d, 104, y + 22, open ? DIFF_NOTE[i] : "LOCKED: BEAT THE GAME ON DESPERADO.", 420, fade(SAND, open ? .85f : .5f));
        if (open && g_runMode == MODE_GAME) { d.textf(SCENE_W - 76, y + 2, fade(GOLD, .8f), 1, 2, "BEST %lld", SV.hi[i]); if (SV.clears[i]) d.textf(SCENE_W - 76, y + 16, fade(SAND, .7f), 1, 2, "CLEARED %d", SV.clears[i]); }
    }
    footer(d, "ESC GOES BACK");
}
static void weaponScreen(Draw& d) {
    menuBg(d, "PICK YOUR IRON");
    static const int ICON[3] = { SP_I_GUN, SP_I_HOLLOW, SP_P_SILVER };
    static const char* LOCK[3] = { "", "LOCKED: REACH THUNDERHEAD PLAINS.", "LOCKED: BEAT THE GAME ON ANY DIFFICULTY." };
    for (int i = 0; i < 3; i++) {
        bool sel = i == g_weaponSel, open = weaponOpen(i); float y = 110 + i * 90.0f;
        if (sel) { d.rect(70, y - 10, SCENE_W - 140, 76, C(.4f, .2f, .08f, .5f)); cursor(d, 86, y + 8); }
        d.sprite(ICON[i], 124, y + 24, 4, 0, open ? C(1, 1, 1) : C(.2f, .15f, .12f));
        d.text(160, y, open ? WEAPON_NAME[i] : "? ? ? ? ?", itemCol(sel, open), 2, 0);
        para(d, 160, y + 22, open ? WEAPON_NOTE[i] : LOCK[i], 380, fade(SAND, open ? .85f : .5f));
    }
    if (g_runMode == MODE_EXTRA) d.text(SCENE_W * .5f, 400, "THE EXTRA STAGE STARTS AT FULL POWER", fade(PALE, .9f), 1, 1);
    footer(d, "ESC GOES BACK");
}
static int stageCount() { return SV.extra ? 6 : 5; }
static bool stageOpen(int s) { return s == 5 ? SV.extra != 0 : s <= SV.reached; }
static void stageSelScreen(Draw& d) {
    menuBg(d, "PRACTICE");
    d.textf(SCENE_W * .5f, 76, DIFF_COL[g_diffSel], 1, 1, "%s", DIFF_NAME[g_diffSel]);
    for (int i = 0; i < stageCount(); i++) {
        bool sel = i == g_stageSel, open = stageOpen(i); float y = 104 + i * 48.0f;
        if (sel) cursor(d, 90, y + 8);
        char b[32]; if (i == 5) snprintf(b, sizeof b, "EXTRA"); else snprintf(b, sizeof b, "STAGE %d", i + 1);
        d.text(110, y, b, fade(SAND, .7f), 1, 0);
        d.text(200, y - 2, open ? STAGE_NAME[i] : "? ? ? ? ?", itemCol(sel, open), 2, 0);
        if (open) d.text(200, y + 20, STAGE_SUB[i], fade(SAND, .6f), 1, 0);
    }
    footer(d, "ONLY STAGES YOU'VE REACHED IN THE MAIN GAME   ESC GOES BACK");
}
static void boardScreen(Draw& d) {
    menuBg(d, "WANTED BOARD");
    const std::vector<CardRef>& C_ = allCards();
    d.textf(SCENE_W * .5f, 70, DIFF_COL[g_boardDiff], 1, 1, "< %s >", DIFF_NAME[g_boardDiff]);
    int caps = 0; for (const CardRef& c : C_) if (SV.caps[c.id]) caps++;
    d.textf(SCENE_W - 56, 70, fade(GOLD, .8f), 1, 2, "CAPTURED %d / %d", caps, (int)C_.size());
    for (int i = 0; i < (int)C_.size(); i++) {
        const CardRef& c = C_[i]; bool sel = i == g_boardSel, open = SV.seen[c.id] != 0; float y = 88 + i * 18.5f;
        if (sel) { d.rect(52, y - 3, SCENE_W - 104, 16, C(.4f, .2f, .08f, .5f)); cursor(d, 62, y + 5); }
        d.text(76, y, open ? c.name : "? ? ? ? ? ? ? ?", itemCol(sel, open), 1, 0);
        if (open) d.textf(SCENE_W - 60, y, SV.caps[c.id] ? GOLD : fade(SAND, .6f), 1, 2, "%d / %d", SV.caps[c.id], SV.tries[c.id]);
        if (SV.caps[c.id]) d.sprite(SP_LIFE, SCENE_W - 140, y + 5, 1.2f);
    }
    const CardRef& c = C_[tmin(g_boardSel, (int)C_.size() - 1)];
    if (g_boardMsgT > 0) d.text(SCENE_W * .5f, 424, g_boardMsg, GOLD, 1, 1);
    else if (SV.seen[c.id]) d.textf(SCENE_W * .5f, 424, fade(SAND, .8f), 1, 1, "%s - BONUS %lld", c.bossName, c.bonus);
    else d.text(SCENE_W * .5f, 424, "MEET THIS CARD ON THE TRAIL FIRST", fade(SAND, .5f), 1, 1);
    d.textf(SCENE_W * .5f, 440, fade(SAND, .55f), 1, 1, "CAPTURES / TRIES   LEFT / RIGHT DIFFICULTY   YOUR GUN: %s", WEAPON_NAME[SV.lastWeapon]);
}
static void musicScreen(Draw& d) {
    menuBg(d, "MUSIC ROOM");
    for (int i = 0; i < MU_COUNT; i++) {
        bool sel = i == g_musicSel, open = SV.heard[i] != 0; float y = 84 + i * 24.0f;
        if (sel) cursor(d, 70, y + 6);
        d.textf(88, y, fade(SAND, .6f), 1, 0, "%02d", i + 1);
        d.text(118, y, open ? MUS_NAME[i] : "? ? ? ? ?", itemCol(sel, open), 1, 0);
        if (A.cur == i) { for (int k = 0; k < 4; k++) { float h = 3 + 5 * fabsf(sinf(g_clock * (5 + k) + k)); d.rect(SCENE_W - 90 + k * 6.0f, y + 10 - h, 4, h, GOLD); } }
    }
    para(d, 70, 382, SV.heard[g_musicSel] ? MUS_NOTE[g_musicSel] : "YOU HAVEN'T HEARD THIS ONE YET.", SCENE_W - 140, fade(SAND, .85f));
    footer(d, "COMPOSED IN REAPER FOR DEVIL'S GULCH   ESC GOES BACK");
}
static void storyScreen(Draw& d) {
    d.ox = d.oy = 0; d.rectUV(0, 0, SCENE_W, SCENE_H, 0, 0, 1, 1, C(1, 1, 1), M_SUNSET);
    d.rect(0, 0, SCENE_W, SCENE_H, C(0, 0, 0, .35f));
    if (!g_story || g_page >= (int)g_story->size()) return;
    const Page& P = (*g_story)[g_page]; float a = clampf(g_pageT / 20.0f, 0, 1);
    if (P.pic >= 0) { d.shape(M_GLOW, SCENE_W * .5f, 140, 220, 220, 0, C(1, .6f, .3f, .25f * a)); d.sprite(P.pic, SCENE_W * .5f, 140, 8, 0, C(1, 1, 1, a), P.pic != SP_PLAYER && P.pic != SP_MA); }
    else { d.text(SCENE_W * .5f + 4, 104, "DEVIL'S GULCH", C(.2f, .03f, .02f, .9f * a), 5, 1, false); d.text(SCENE_W * .5f, 100, "DEVIL'S GULCH", fade(GOLD, a), 5, 1, false); }
    d.rect(60, 250, SCENE_W - 120, 186, C(.08f, .04f, .02f, .8f)); d.frame(60, 250, SCENE_W - 120, 186, 1, C(.85f, .62f, .3f));
    d.text(SCENE_W * .5f, 262, P.head, fade(GOLD, a), 2, 1);
    para(d, 80, 296, P.text, SCENE_W - 160, WHITE, 1, 18, (int)(g_pageT * 1.6f));
    for (int i = 0; i < (int)g_story->size(); i++) d.shape(M_ORB, SCENE_W * .5f + (i - (g_story->size() - 1) * .5f) * 14, 424, 3, 3, 0, i == g_page ? GOLD : fade(SAND, .35f));
    if ((int)(g_pageT * 1.6f) > (int)strlen(P.text) && fmodf(g_clock, 1) < .6f) d.text(SCENE_W - 72, 418, ">", SAND, 2, 2);
    d.text(SCENE_W * .5f, 452, "SHOOT GOES ON   ESC SKIPS", fade(SAND, .5f), 1, 1);
}
static int upPrice(int i) { return UPS[i].price[tmin(G.up[i], 3)]; }
static bool upMaxed(int i) { if (G.up[i] >= UPS[i].max) return true; if (i == U_LIFE) return G.lives >= 8; if (i == U_BOMB) return G.bombs >= 8; if (i == U_SODA) return G.power >= MAX_POWER; if (i == U_BADGE) return G.shield >= 1 && G.up[i] >= 1; return false; }
static void storeScreen(Draw& d) {
    d.ox = d.oy = 0; d.rectUV(0, 0, SCENE_W, SCENE_H, 0, 0, SCENE_W, SCENE_H, C(1, 1, 1), M_WOOD);
    d.rect(0, 0, SCENE_W, SCENE_H, C(0, 0, 0, .25f));
    // Ma, behind her counter
    d.rect(16, 20, 216, 440, C(.1f, .05f, .03f, .75f)); d.frame(16, 20, 216, 440, 1, C(.85f, .62f, .3f));
    d.shape(M_GLOW, 124, 120, 160, 160, 0, C(1, .7f, .3f, .3f)); d.sprite(SP_MA, 124, 124, 7);
    d.rect(16, 196, 216, 6, C(.35f, .2f, .1f)); d.text(124, 212, "MA CALLAHAN", GOLD, 2, 1);
    para(d, 30, 240, g_storeMsg, 188, WHITE, 1, 15);
    // the shelves
    d.rect(244, 20, 380, 440, C(.1f, .05f, .03f, .75f)); d.frame(244, 20, 380, 440, 1, C(.85f, .62f, .3f));
    d.text(434, 30, "GENERAL STORE", GOLD, 2, 1);
    d.textf(434, 54, C(.6f, 1, .6f), 2, 1, "$%d", G.cash);
    for (int i = 0; i <= U_COUNT; i++) {
        float y = 84 + i * 31.0f; bool sel = i == g_storeSel;
        if (sel) { d.rect(250, y - 6, 368, 28, C(.4f, .2f, .08f, .6f)); }
        if (i == U_COUNT) { char b[64]; snprintf(b, sizeof b, "RIDE ON TO %s", STAGE_NAME[tmin(G.stage + 1, 4)]); d.text(434, y + 2, b, itemCol(sel), 1, 1); if (sel) cursor(d, 258, y + 8); continue; }
        const UpInfo& u = UPS[i]; bool maxed = upMaxed(i); int price = upPrice(i); bool afford = G.cash >= price;
        d.sprite(u.sprite, 266, y + 8, 2, 0, u.tint);
        d.text(286, y + 2, u.name, itemCol(sel, !maxed), 1, 0);
        if (u.max < 99) for (int k = 0; k < u.max; k++) d.shape(M_ORB, 290 + Draw::width(u.name) + 10 + k * 9.0f, y + 6, 3, 3, 0, k < G.up[i] ? GOLD : fade(SAND, .3f));
        if (maxed) d.text(610, y + 2, "SOLD OUT", fade(SAND, .5f), 1, 2); else d.textf(610, y + 2, afford ? C(.6f, 1, .6f) : C(1, .45f, .35f), 1, 2, "$%d", price);
    }
    if (g_storeSel < U_COUNT) d.text(434, 428, UPS[g_storeSel].note, fade(SAND, .9f), 1, 1);
    else d.text(434, 428, "LEAVE THE STORE AND RIDE ON", fade(SAND, .9f), 1, 1);
    d.textf(434, 444, fade(SAND, .55f), 1, 1, "LIVES %d   DYNAMITE %d   POWER %.2f", G.lives, G.bombs, G.power);
}
static void resultsScreen(Draw& d) {
    menuBg(d, G.won ? "THE TRAIL'S END" : "THE RIDE'S OVER");
    d.text(SCENE_W * .5f, 90, G.mode == MODE_EXTRA ? "EXTRA STAGE" : DIFF_NAME[G.diff], DIFF_COL[G.diff], 2, 1);
    d.text(SCENE_W * .5f, 112, WEAPON_NAME[G.weapon], fade(SAND, .8f), 1, 1);
    d.textf(SCENE_W * .5f, 140, WHITE, 2, 1, "SCORE %lld", G.score);
    d.textf(SCENE_W * .5f, 166, G.score >= SV.hi[hiIndex()] && G.score > 0 ? GOLD : fade(SAND, .7f), 1, 1, G.score >= SV.hi[hiIndex()] && G.score > 0 ? "A NEW RECORD!" : "BEST %lld", SV.hi[hiIndex()]);
    d.textf(SCENE_W * .5f, 186, fade(SAND, .8f), 1, 1, "GRAZE %d   CONTINUES %d   BOUNTY EARNED $%d", G.graze, G.continues, G.cashTotal);
    if (!g_newUnlocks.empty()) {
        d.text(SCENE_W * .5f, 230, "UNLOCKED", GOLD, 2, 1);
        for (size_t i = 0; i < g_newUnlocks.size(); i++) d.text(SCENE_W * .5f, 260 + i * 22.0f, g_newUnlocks[i].c_str(), fmodf(g_clock + i * .2f, 1) < .8f ? C(1, .95f, .6f) : SAND, 2, 1);
    }
    if (fmodf(g_clock, 1) < .6f) d.text(SCENE_W * .5f, 420, "PRESS SHOOT", WHITE, 1, 1);
}

static void pauseScreen(Draw& d) {
    d.ox = PF_X; d.oy = PF_Y; d.rect(0, 0, PF_W, PF_H, C(0, 0, 0, .55f));
    d.text(PF_W * .5f, 140, "PAUSED", WHITE, 3, 1);
    const char* o[3] = { "BACK TO THE FIGHT", G.mode == MODE_GAME ? "START THE RUN OVER" : G.mode == MODE_SPELL ? "TRY THE CARD AGAIN" : "RESTART THE STAGE", "QUIT TO TITLE" };
    for (int i = 0; i < 3; i++) d.text(PF_W * .5f, 200 + i * 22.0f, o[i], i == g_pauseSel ? GOLD : C(.8f, .65f, .5f), 1, 1);
    d.textf(PF_W * .5f, 290, fade(SAND, .7f), 1, 1, "VOLUME %d  (- / +)", cfg.volume);
}

static void buildFrame() {
    F.v.clear(); Draw d; d.v = &F.v;
    F.time = g_clock; F.stage = G.stageVis; F.scroll = G.scroll; F.flash = G.flash * .6f; F.shake = G.shake * (R.viewS > 0 ? R.viewS : 1) * .5f;
    if (g_screen != SC_GAME && g_screen != SC_PAUSE) { F.flash = 0; F.shake = 0; }
    switch (g_screen) {
    case SC_TITLE: titleScreen(d); return;
    case SC_CONTROLS: controlsScreen(d); return;
    case SC_DIFF: diffScreen(d); return;
    case SC_WEAPON: weaponScreen(d); return;
    case SC_STAGESEL: stageSelScreen(d); return;
    case SC_BOARD: boardScreen(d); return;
    case SC_MUSIC: musicScreen(d); return;
    case SC_STORY: storyScreen(d); return;
    case SC_STORE: storeScreen(d); return;
    case SC_RESULTS: resultsScreen(d); return;
    default: break;
    }
    drawPlayfield(d); drawBossHud(d); drawDialog(d); drawMessages(d);
    if (g_screen == SC_PAUSE) pauseScreen(d);
    drawPanel(d);
}
static float g_fade = 0;
static void trackFades() {
    static Screen prev = SC_TITLE; static int prevStage = -1;
    bool pausePair = (prev == SC_GAME && g_screen == SC_PAUSE) || (prev == SC_PAUSE && g_screen == SC_GAME);
    bool menuPair = isMenu(prev) && isMenu(g_screen);
    if (g_screen != prev && !pausePair && !menuPair) g_fade = 1;
    if (g_screen == SC_GAME && prevStage >= 0 && G.stage != prevStage) g_fade = 1;
    prev = g_screen; prevStage = g_screen == SC_GAME || g_screen == SC_PAUSE ? G.stage : -1;
}
static void drawFade() {
    float a = g_fade * g_fade; if (g_screen == SC_GAME && G.state == GS_CLEAR) a = tmax(a, smooth(270, 300, (float)G.stateT));
    if (a > 0) { Draw d; d.v = &F.v; d.ox = d.oy = 0; d.rect(0, 0, SCENE_W, SCENE_H, C(0, 0, 0, a)); }
}

// ------------------------------------------------------------------ screen logic
static void storeLine(const char* s) { snprintf(g_storeMsg, sizeof g_storeMsg, "%s", s); }
static void openStore() {
    g_screen = SC_STORE; g_storeSel = U_COUNT; storeLine(MA_HELLO[tmin(G.stage, 3)]); A.music(MU_STORE);
}
static bool buy(int i) {
    if (upMaxed(i)) { storeLine("I'M PLUMB OUT OF THOSE, HON."); return false; }
    int p = upPrice(i); if (G.cash < p) { storeLine("YOU'RE A MITE SHORT, HON. GO SHOOT SOMETHING VALUABLE."); return false; }
    G.cash -= p; G.up[i]++;
    if (i == U_LIFE) G.lives = tmin(G.lives + 1, 8);
    if (i == U_BOMB) G.bombs = tmin(G.bombs + 1, 8);
    if (i == U_SODA) G.power = tmin(MAX_POWER, G.power + 1);
    if (i == U_BADGE) G.shield = tmax(G.shield, 1);
    static const char* THANKS[U_COUNT] = { "A SHERIFF'S STAR. MY LATE HUSBAND WORE ONE. IT DIDN'T HELP HIM, BUT IT MIGHT HELP YOU.",
        "MIND THE FUSE, HON. AND DON'T LIGHT IT INDOORS.", "HOLLOW POINTS. THEY'LL MAKE A BANDIT THINK TWICE. ONCE, ANYHOW.",
        "OILED THAT HAMMER MYSELF. SMOOTH AS A CHURCH PEW.", "THEM SPURS'LL JINGLE ALL THE WAY TO HELL AND BACK.",
        "A LUCKY HORSESHOE. EVERY SHINY THING ON THE TRAIL WILL COME RUNNING.", "LUCKY COIN. FLIP IT FOR ME SOMETIME.",
        "DOCTOR PEABODY'S SNAKE OIL. CURES EVERYTHING BUT BULLETS. SLOWS THOSE DOWN, THOUGH.", "A TIN BADGE. IT'LL STOP ONE BULLET A STAGE, NO MORE.",
        "SARSAPARILLA! THAT'LL PUT HAIR ON YOUR SIX-GUN." };
    storeLine(THANKS[i]); return true;
}
static void leaveStore() { G.startStage(G.stage + 1); checkUnlocks(); saveSave(); g_screen = SC_GAME; }
static void winRun() {
    if (g_winSeen) return; g_winSeen = true;
    if (G.mode == MODE_GAME) { SV.clears[G.diff]++; if (G.continues == 0) SV.goodEnd = 1; }
    if (G.mode == MODE_EXTRA) SV.clears[4]++;
    checkUnlocks(); recordHi();
    if (G.mode == MODE_EXTRA) openStory(&STORY_EXTRA_END, NEXT_RESULTS);
    else openStory(G.continues == 0 ? &STORY_GOOD : &STORY_NORMAL, NEXT_RESULTS);
}
static void quitRun() { recordHi(); checkUnlocks(); saveSave(); if (G.mode == MODE_GAME || G.mode == MODE_EXTRA) g_screen = SC_RESULTS; else if (G.mode == MODE_SPELL) g_screen = SC_BOARD; else g_screen = SC_TITLE; }
static void restartRun() {
    if (G.mode == MODE_SPELL) { G.startSpell(G.spBoss, G.spPhase, G.diff, G.weapon); return; }
    recordHi(); int s = G.mode == MODE_STAGE ? G.stage : G.mode == MODE_EXTRA ? 5 : 0; G.newRun(G.mode, G.diff, G.weapon, s); G.hiscore = SV.hi[hiIndex()]; g_winSeen = false;
}
static void updateMenus() {
    bool menuMusic = g_screen == SC_TITLE || g_screen == SC_CONTROLS || g_screen == SC_DIFF || g_screen == SC_WEAPON || g_screen == SC_STAGESEL || g_screen == SC_BOARD || g_screen == SC_RESULTS;
    if (menuMusic) A.music(MU_TITLE);
    if (g_screen == SC_STORY) A.music(MU_SUNSET);
    switch (g_screen) {
    case SC_TITLE: {
        if (menuUp()) { g_menu = (g_menu + 7) % 8; A.play(S_UI, .3f); } if (menuDown()) { g_menu = (g_menu + 1) % 8; A.play(S_UI, .3f); }
        if (g_menu == 5 && menuLeft()) { cfg.volume = tmax(0, cfg.volume - 10); A.volume = cfg.volume / 100.0f; saveCfg(); A.play(S_UI, .3f); }
        if (g_menu == 5 && menuRight()) { cfg.volume = tmin(100, cfg.volume + 10); A.volume = cfg.volume / 100.0f; saveCfg(); A.play(S_UI, .3f); }
        if (menuOk()) {
            switch (g_menu) {
            case 0: g_runMode = MODE_GAME; g_diffSel = SV.lastDiff; g_screen = SC_DIFF; A.play(S_SELECT, .5f); break;
            case 1: if (SV.extra) { g_runMode = MODE_EXTRA; g_weaponSel = SV.lastWeapon; g_screen = SC_WEAPON; A.play(S_SELECT, .5f); } else A.play(S_RICOCHET, .3f); break;
            case 2: g_runMode = MODE_STAGE; g_diffSel = SV.lastDiff; g_screen = SC_DIFF; A.play(S_SELECT, .5f); break;
            case 3: g_screen = SC_BOARD; g_boardDiff = SV.lastDiff; A.play(S_SELECT, .5f); break;
            case 4: g_screen = SC_MUSIC; A.play(S_SELECT, .5f); break;
            case 6: g_screen = SC_CONTROLS; g_ctlSel = 0; g_listen = false; A.play(S_SELECT, .4f); break;
            case 7: g_quit = true; break;
            }
        } else if (g_hit[VK_ESCAPE]) g_quit = true;
        break; }
    case SC_CONTROLS: updateControls(); break;
    case SC_DIFF:
        if (menuUp()) { g_diffSel = (g_diffSel + 3) % 4; A.play(S_UI, .3f); } if (menuDown()) { g_diffSel = (g_diffSel + 1) % 4; A.play(S_UI, .3f); }
        if (menuOk()) { if (!diffOpen(g_diffSel)) A.play(S_RICOCHET, .3f); else { A.play(S_SELECT, .5f); if (g_runMode == MODE_STAGE) { g_screen = SC_STAGESEL; g_stageSel = tmin(g_stageSel, SV.reached); } else { g_weaponSel = SV.lastWeapon; g_screen = SC_WEAPON; } } }
        else if (menuBack()) { g_screen = SC_TITLE; A.play(S_UI, .3f); }
        break;
    case SC_STAGESEL:
        if (menuUp()) { g_stageSel = (g_stageSel + stageCount() - 1) % stageCount(); A.play(S_UI, .3f); } if (menuDown()) { g_stageSel = (g_stageSel + 1) % stageCount(); A.play(S_UI, .3f); }
        if (menuOk()) { if (!stageOpen(g_stageSel)) A.play(S_RICOCHET, .3f); else { A.play(S_SELECT, .5f); g_weaponSel = SV.lastWeapon; g_screen = SC_WEAPON; } }
        else if (menuBack()) { g_screen = SC_DIFF; A.play(S_UI, .3f); }
        break;
    case SC_WEAPON:
        if (menuUp()) { g_weaponSel = (g_weaponSel + 2) % 3; A.play(S_UI, .3f); } if (menuDown()) { g_weaponSel = (g_weaponSel + 1) % 3; A.play(S_UI, .3f); }
        if (menuOk()) {
            if (!weaponOpen(g_weaponSel)) A.play(S_RICOCHET, .3f);
            else { A.play(S_SELECT, .5f);
                if (g_runMode == MODE_GAME) openStory(&STORY_PROLOGUE, NEXT_GAME);
                else if (g_runMode == MODE_EXTRA) openStory(&STORY_EXTRA_IN, NEXT_GAME);
                else beginRun(); }
        } else if (menuBack()) { g_screen = g_runMode == MODE_STAGE ? SC_STAGESEL : g_runMode == MODE_EXTRA ? SC_TITLE : SC_DIFF; A.play(S_UI, .3f); }
        break;
    case SC_BOARD: {
        int n = (int)allCards().size(); if (g_boardMsgT > 0) g_boardMsgT--;
        if (menuUp()) { g_boardSel = (g_boardSel + n - 1) % n; A.play(S_UI, .3f); } if (menuDown()) { g_boardSel = (g_boardSel + 1) % n; A.play(S_UI, .3f); }
        if (menuLeft()) { do g_boardDiff = (g_boardDiff + 3) % 4; while (!diffOpen(g_boardDiff)); A.play(S_UI, .3f); }
        if (menuRight()) { do g_boardDiff = (g_boardDiff + 1) % 4; while (!diffOpen(g_boardDiff)); A.play(S_UI, .3f); }
        if (menuOk()) { const CardRef& c = allCards()[g_boardSel];
            if (!SV.seen[c.id]) A.play(S_RICOCHET, .3f);
            else { A.play(S_SELECT, .5f); g_newUnlocks.clear(); G.startSpell(c.boss, c.phase, g_boardDiff, SV.lastWeapon); G.hiscore = 0; g_screen = SC_GAME; } }
        else if (menuBack()) { g_screen = SC_TITLE; A.play(S_UI, .3f); }
        break; }
    case SC_MUSIC:
        if (menuUp()) { g_musicSel = (g_musicSel + MU_COUNT - 1) % MU_COUNT; A.play(S_UI, .3f); } if (menuDown()) { g_musicSel = (g_musicSel + 1) % MU_COUNT; A.play(S_UI, .3f); }
        if (menuOk()) { if (SV.heard[g_musicSel]) A.music(g_musicSel, true); else A.play(S_RICOCHET, .3f); }
        else if (menuBack()) { g_screen = SC_TITLE; A.play(S_UI, .3f); }
        break;
    case SC_STORY: {
        g_pageT++; const Page& P = (*g_story)[g_page]; bool typed = (int)(g_pageT * 1.6f) > (int)strlen(P.text);
        bool done = false;
        if (g_hit[VK_ESCAPE] || actHit(A_SKIP) || padHit(PAD_START)) done = true;
        else if (menuOk()) { if (!typed) g_pageT = 1000; else if (++g_page >= (int)g_story->size()) done = true; else { g_pageT = 0; A.play(S_UI, .3f); } }
        if (done) { A.play(S_SELECT, .4f); if (g_storyNext == NEXT_GAME) beginRun(); else if (g_storyNext == NEXT_RESULTS) g_screen = SC_RESULTS; else g_screen = SC_TITLE; }
        break; }
    case SC_STORE:
        if (menuUp()) { g_storeSel = (g_storeSel + U_COUNT) % (U_COUNT + 1); A.play(S_UI, .3f); } if (menuDown()) { g_storeSel = (g_storeSel + 1) % (U_COUNT + 1); A.play(S_UI, .3f); }
        if (menuOk()) { if (g_storeSel == U_COUNT) { A.play(S_SELECT, .5f); leaveStore(); } else if (buy(g_storeSel)) A.play(S_CASH, .5f); else A.play(S_RICOCHET, .3f); }
        break;
    case SC_RESULTS:
        if (menuOk() || g_hit[VK_ESCAPE]) { A.play(S_SELECT, .4f); g_newUnlocks.clear(); g_screen = SC_TITLE; }
        break;
    default: break;
    }
}
static void updateGame() {
    if (g_screen == SC_PAUSE) {
        A.musicK = .35f;
        if (menuUp()) { g_pauseSel = (g_pauseSel + 2) % 3; A.play(S_UI, .3f); } if (menuDown()) { g_pauseSel = (g_pauseSel + 1) % 3; A.play(S_UI, .3f); }
        if (g_hit[VK_ESCAPE] || padHit(PAD_START)) g_screen = SC_GAME;
        else if (menuOk()) { A.play(S_SELECT, .4f);
            if (g_pauseSel == 0) g_screen = SC_GAME;
            if (g_pauseSel == 1) { restartRun(); g_screen = SC_GAME; }
            if (g_pauseSel == 2) { recordHi(); checkUnlocks(); saveSave(); g_screen = SC_TITLE; } }
        return;
    }
    A.musicK = 1;
    if ((g_hit[VK_ESCAPE] || padHit(PAD_START)) && G.state != GS_OVER && G.state != GS_END && G.state != GS_SHOP && G.state != GS_DONE) { g_screen = SC_PAUSE; g_pauseSel = 0; A.play(S_UI, .4f); return; }
    if (G.state == GS_OVER) {
        G.update(Input());
        if (G.stateT > 70) {
            if (menuUp() || menuDown()) { g_overSel ^= 1; A.play(S_UI, .3f); }
            if (menuOk()) {
                if (g_overSel == 1) { A.play(S_UI, .4f); quitRun(); return; }
                A.play(S_SELECT, .5f);
                if (G.mode == MODE_GAME) { G.continues++; G.lives = DIFF_LIVES[G.diff] - 1; G.bombs = 3; G.score = G.continues; G.gameOver = false; G.state = G.boss.active ? GS_BOSS : GS_PLAY; G.invuln = 180; G.pp = V2(PF_W * .5f, PF_H - 40); }
                else restartRun();
            }
        }
        return;
    }
    if (G.state == GS_SHOP) { saveSave(); openStore(); return; }
    if (G.state == GS_END) { winRun(); return; }
    if (G.state == GS_DONE) {
        if (G.mode == MODE_STAGE) { saveSave(); g_screen = SC_STAGESEL; return; }
        G.update(readInput());
        if (G.stateT > 120) { snprintf(g_boardMsg, sizeof g_boardMsg, G.spCaptured ? "CAPTURED!" : "NOT THIS TIME, PARTNER."); g_boardMsgT = 180; saveSave(); g_screen = SC_BOARD; }
        return;
    }
    G.update(readInput());
}

// ------------------------------------------------------------------ the self test (--shots): plays itself with no deaths, saves pictures
static void shot(const char* name) { buildFrame(); snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name); R.draw(F); }
static Input botInput() {
    Input in; memset(&in, 0, sizeof in); in.shot = true; in.pShot = (G.frame % 20) == 0;
    float tx = PF_W * .5f, ty = PF_H - 70; if (G.boss.active) tx = G.boss.p.x; else { float bd = 1e9f; for (const Enemy& e : G.en) if (e.p.y > 0 && e.p.y < PF_H * .6f) { float dd = fabsf(e.p.x - G.pp.x); if (dd < bd) { bd = dd; tx = e.p.x; } } }
    float best = 1e9f; int bi = 0; bool bf = false;
    for (int f = 0; f < 2; f++) for (int k = 0; k < 9; k++) {
        float sp = f ? 2.0f : 4.4f; vec2 dd = V2((float)(k % 3 - 1), (float)(k / 3 - 1)); if (dd.x && dd.y) dd *= .7071f;
        float danger = 0;
        for (int s = 1; s <= 10; s += 3) { vec2 p = G.pp + dd * (sp * s); p.x = clampf(p.x, 8, PF_W - 8); p.y = clampf(p.y, 20, PF_H - 16);
            for (const Bullet& b : G.bu) { if (b.delay > 0 && b.keep >= 400) continue; vec2 v = dir(b.ang) * b.spd; vec2 bp = b.p + v * (float)s; bp.y += b.gy * s; float d2 = len(bp - p) - b.r; if (d2 < 30) danger += 1.0f / tmax(1.0f, d2 * d2) * 100; } }
        vec2 p1 = G.pp + dd * sp; danger += fabsf(p1.x - tx) * .02f + fabsf(p1.y - ty) * .01f;
        if (danger < best) { best = danger; bi = k; bf = f == 1; }
    }
    in.left = bi % 3 == 0; in.right = bi % 3 == 2; in.up = bi / 3 == 0; in.down = bi / 3 == 2; in.focus = bf; return in;
}
static void runShots() {
    g_noSave = true; SV = Save(); SV.reached = 2; SV.scatter = 1; SV.heard[MU_TITLE] = SV.heard[MU_DUST] = SV.heard[MU_STORE] = 1; SV.seen[cardId(0, 1)] = SV.seen[cardId(0, 3)] = 1; SV.caps[cardId(0, 1)] = 1; SV.tries[cardId(0, 1)] = 3; SV.tries[cardId(0, 3)] = 2; SV.hi[1] = 12345670;
    LOG("atlas glyphs ok, sprites %d, spell cards %d", (int)SP_COUNT, (int)allCards().size());
    g_clock = 2;
    g_screen = SC_TITLE; g_menu = 0; shot("00_title");
    g_runMode = MODE_GAME; g_diffSel = 1; g_screen = SC_DIFF; shot("01_difficulty");
    g_weaponSel = 1; g_screen = SC_WEAPON; shot("02_weapon");
    g_runMode = MODE_STAGE; g_stageSel = 1; g_screen = SC_STAGESEL; shot("03_practice");
    g_screen = SC_BOARD; g_boardSel = 1; shot("04_board");
    g_screen = SC_MUSIC; g_musicSel = 1; shot("05_music");
    g_screen = SC_CONTROLS; g_ctlSel = A_SHOOT; g_ctlCol = 1; shot("06_controls"); g_ctlSel = 0;
    openStory(&STORY_PROLOGUE, NEXT_GAME); g_page = 2; g_pageT = 1000; shot("07_story");
    G.god = true;
    auto run = [&](int n) { for (int i = 0; i < n; i++) { G.update(botInput()); g_clock += 1 / 60.0f; if (G.state == GS_END || G.state == GS_SHOP || G.state == GS_DONE) break; } };
    G.newRun(MODE_GAME, 1, 0, 0); g_screen = SC_GAME;
    for (int s = 0; s < NSTAGE; s++) {
        char nm[64]; int h0 = G.hitsTaken;
        if (s == 5) { G.newRun(MODE_EXTRA, 4, 2, 5); G.god = true; }
        G.weapon = s % 3;
        run(40); snprintf(nm, sizeof nm, "s%d_01_title", s + 1); shot(nm);
        run(560); snprintf(nm, sizeof nm, "s%d_02_wave", s + 1); shot(nm);
        run(700); snprintf(nm, sizeof nm, "s%d_03_wave", s + 1); shot(nm);
        int guard = 0; while (G.state == GS_PLAY && G.en.empty() == false && G.frame < 2600 && guard++ < 3000) { run(1); if (!G.en.empty() && G.en[0].big) break; }
        if (!G.en.empty()) { for (const Enemy& e : G.en) if (e.big) { run(200); snprintf(nm, sizeof nm, "s%d_04_wagon", s + 1); shot(nm); break; } }
        guard = 0; while (G.state == GS_PLAY && guard++ < 6000) run(1);
        LOG("stage %d (%s, %s): trail ran to frame %d, hits %d, power %.2f, score %lld, cash $%d", s + 1, STAGE_NAME[s], WEAPON_NAME[G.weapon], G.frame, G.hitsTaken - h0, G.power, G.score, G.cash);
        run(80); snprintf(nm, sizeof nm, "s%d_05_dialog", s + 1); shot(nm);
        guard = 0; while (G.state == GS_DIALOG && guard++ < 3000) run(1);
        for (int ph = 0; ph < (int)G.boss.phases.size() && G.boss.active; ph++) {
            int hp0 = G.hitsTaken;
            if (G.boss.phases[ph].card) { int g2 = 0; while (G.boss.t < 40 && g2++ < 400) run(1); snprintf(nm, sizeof nm, "s%d_06_cutin%d", s + 1, ph); if (ph == 1) shot(nm); }
            run(330); snprintf(nm, sizeof nm, "s%d_07_boss%d", s + 1, ph); shot(nm);
            run(300); LOG("  boss phase %d (%s): bullets %d, hits in 630 frames %d", ph, G.boss.phases[G.boss.phase].card ? G.boss.phases[G.boss.phase].card : "nonspell", (int)G.bu.size(), G.hitsTaken - hp0);
            if (G.boss.phase == ph) G.boss.hp = 0; run(2);
        }
        guard = 0; while ((G.state == GS_BOSS || G.state == GS_AFTER) && guard++ < 1000) run(1);
        run(30); snprintf(nm, sizeof nm, "s%d_08_aftertalk", s + 1); shot(nm);
        guard = 0; while (G.state == GS_TALK2 && guard++ < 3000) run(1);
        run(60); snprintf(nm, sizeof nm, "s%d_09_clear", s + 1); shot(nm);
        guard = 0; while (G.state == GS_CLEAR && guard++ < 1000) run(1);
        if (G.state == GS_SHOP) {
            openStore(); G.cash += 600;
            for (int k = 0; k < 4; k++) buy((s * 3 + k) % U_COUNT);
            g_storeSel = (s * 3 + 1) % U_COUNT; snprintf(nm, sizeof nm, "s%d_10_store", s + 1); shot(nm);
            LOG("  store: cash left $%d, lives %d, bombs %d, power %.2f", G.cash, G.lives, G.bombs, G.power);
            leaveStore();
        } else if (G.state == GS_END) {
            winRun(); g_page = 0; g_pageT = 1000; snprintf(nm, sizeof nm, "s%d_11_ending", s + 1); shot(nm);
            g_screen = SC_RESULTS; snprintf(nm, sizeof nm, "s%d_12_results", s + 1); shot(nm); g_screen = SC_GAME;
        }
    }
    LOG("unlocks after the run: scatter %d rifle %d extra %d hell %d, good end %d", SV.scatter, SV.rifle, SV.extra, SV.hell, SV.goodEnd);
    // one card from the Wanted Board, and the pickups up close
    G.startSpell(3, 3, 2, 1); g_screen = SC_GAME; run(240); G.rapidT = 400; G.silverT = 300; G.shield = 1; G.drop(V2(120, 200), I_LASSO); G.drop(V2(200, 200), I_DEADEYE); G.drop(V2(280, 200), I_RAPID); run(20); shot("90_spell_practice");
    G.newRun(MODE_GAME, 2, 0, 0); g_screen = SC_GAME; run(300); g_screen = SC_PAUSE; shot("91_pause"); g_screen = SC_GAME;
    G.god = false; G.lives = 0; G.invuln = 0; G.shield = 0; G.hitPlayer(); for (int i = 0; i < 20; i++) G.update(Input()); for (int i = 0; i < 120; i++) G.update(Input()); shot("92_gameover");
    A.waitDecoded(30000);
    LOG("total score %lld, graze %d", G.score, G.graze);
}

// ------------------------------------------------------------------ main
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool shots = strstr(cmd, "--shots") != 0; g_quiet = shots;
    char lp[MAX_PATH]; if (shots) { snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); } else pathOf(lp, "shmup.log");
    g_log = fopen(lp, "w"); resetBinds(); loadCfg(); loadSave();
    if (strstr(cmd, "--unlock")) { SV.extra = SV.hell = SV.scatter = SV.rifle = 1; SV.reached = 4; for (int i = 0; i < CARD_MAX; i++) SV.seen[i] = 1; for (int i = 0; i < MU_COUNT; i++) SV.heard[i] = 1; saveSave(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "DevilsGulch"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 960 }; { RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); if (wa.bottom - wa.top < 1040) { r.right = 960; r.bottom = 720; } }
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("DevilsGulch", "DEVIL'S GULCH", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    buildAtlas();
    R.init(g_wnd, hi, cfg.vsync != 0, g_atlasPx);
    A.init(cfg.volume / 100.0f); G.A = &A; G.sv = &SV;
    if (cfg.fullscreen && !shots) setFullscreen(true);
    if (shots) { A.volume = 0; runShots(); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    A.musicK = 1; A.music(MU_TITLE);
    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double acc = 0, last = 0;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        LARGE_INTEGER t; QueryPerformanceCounter(&t); double now = (t.QuadPart - t0.QuadPart) / (double)fq.QuadPart; double dt = tmin(now - last, .1); last = now; acc += dt;
        pollPad();
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        if (g_hit[VK_OEM_MINUS] || g_hit[VK_SUBTRACT]) { cfg.volume = tmax(0, cfg.volume - 10); A.volume = cfg.volume / 100.0f; saveCfg(); }
        if (g_hit[VK_OEM_PLUS] || g_hit[VK_ADD]) { cfg.volume = tmin(100, cfg.volume + 10); A.volume = cfg.volume / 100.0f; saveCfg(); }
        int steps = 0;
        while (acc >= 1 / 60.0 && steps < 4) {
            acc -= 1 / 60.0; steps++; g_clock += 1 / 60.0f;
            if (g_screen == SC_GAME || g_screen == SC_PAUSE) updateGame(); else { A.musicK = 1; updateMenus(); }
            { int c = A.cur; if (c >= 0 && c < MU_COUNT && !SV.heard[c]) SV.heard[c] = 1; }
            memset(g_hit, 0, sizeof g_hit); g_padPrev = g_padNow;
            g_fade = tmax(0.0f, g_fade - 1 / 24.0f); trackFades();
        }
        buildFrame(); drawFade(); R.draw(F);
    }
    if (g_screen == SC_GAME || g_screen == SC_PAUSE) recordHi();
    saveSave(); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log);
    return 0;
}
