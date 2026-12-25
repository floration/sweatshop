// DIALBALL '27 - a sport that does not exist, broadcast like one that does.
// Win32 + Vulkan + winsock + waveOut. No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include "show.h"
#include "netplay.h"
#include "career.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "DIALBALL", MB_ICONERROR | MB_OK); ExitProcess(1); }

struct Config { int volume, music, fullscreen, vsync, diff, turns, team, opp, home; char ip[64]; };
static Config cfg = { 80, 60, 1, 1, 1, 3, 0, 4, 1, "127.0.0.1" };
static char g_dir[MAX_PATH], g_cfgPath[MAX_PATH + 32], g_savPath[MAX_PATH + 32];
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void loadCfg() {
    FILE* f = fopen(g_cfgPath, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(music) I(fullscreen) I(vsync) I(diff) I(turns) I(team) I(opp) I(home) if (!strcmp(k, "ip")) snprintf(cfg.ip, 64, "%.63s", v); }
#undef I
    fclose(f); cfg.volume = lim(cfg.volume, 0, 100); cfg.music = lim(cfg.music, 0, 100); cfg.diff = lim(cfg.diff, 0, 3); cfg.turns = lim(cfg.turns, 1, 9); cfg.team = lim(cfg.team, 0, 7); cfg.opp = lim(cfg.opp, 0, 7); cfg.home = lim(cfg.home, 0, 1);
}
static void saveCfg() { FILE* f = fopen(g_cfgPath, "w"); if (!f) return; fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nvsync %d\ndiff %d\nturns %d\nteam %d\nopp %d\nhome %d\nip %s\n", cfg.volume, cfg.music, cfg.fullscreen, cfg.vsync, cfg.diff, cfg.turns, cfg.team, cfg.opp, cfg.home, cfg.ip); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_quit, g_resized, g_mouseMoved, g_padUsed; static char g_typed[32]; static int g_typedN; static POINT g_cursor;
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_KILLFOCUS: memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; bool rep = (lp & (1 << 30)) != 0; if (!rep || k == VK_LEFT || k == VK_RIGHT || k == VK_UP || k == VK_DOWN || k == VK_BACK) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN && !rep) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127 && g_typedN < 31) g_typed[g_typedN++] = (char)wp; return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: g_mb[0] = g_mbHit[0] = true; g_mouseMoved = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: g_mb[1] = g_mbHit[1] = true; SetCapture(w); return 0; case WM_RBUTTONUP: g_mb[1] = false; ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: { POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; if (p.x != g_cursor.x || p.y != g_cursor.y) { g_mouseMoved = true; g_padUsed = false; } g_cursor = p; return 0; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 60, 80 + 1296, 60 + 759 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
}
// gamepad: XInput opened at runtime, buttons folded onto the keys the game already uses
struct PadState { DWORD packet; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; }; typedef DWORD(WINAPI* PadFn)(DWORD, PadState*); static float g_padX, g_padY;
static void pollPad(bool playing) {
    static PadFn fn = 0; static bool tried = false; static WORD old = 0; static int skip = 0; if (!tried) { tried = true; HMODULE h = LoadLibraryA("xinput1_4.dll"); if (!h) h = LoadLibraryA("xinput9_1_0.dll"); if (h) fn = (PadFn)(void*)GetProcAddress(h, "XInputGetState"); }
    if (!fn || GetForegroundWindow() != g_wnd) return; if (skip > 0) { skip--; return; } PadState s = {}; if (fn(0, &s)) { skip = 90; old = 0; return; }
    auto dz = [](SHORT v) { float x = v / 32767.0f; return fabsf(x) < .2f ? 0.0f : (x - (x > 0 ? .2f : -.2f)) / .8f; }; g_padX = dz(s.lx); g_padY = dz(s.ly); WORD b = s.b; if (!playing) { if (g_padY > .6f) b |= 1; if (g_padY < -.6f) b |= 2; if (g_padX < -.6f) b |= 4; if (g_padX > .6f) b |= 8; } WORD h = b & ~old; old = b; if (b || g_padX != 0 || g_padY != 0) g_padUsed = true;
    if (h & 1) g_hit[VK_UP] = true; if (h & 2) g_hit[VK_DOWN] = true; if (h & 4) g_hit[VK_LEFT] = true; if (h & 8) g_hit[VK_RIGHT] = true; if (h & 0x10) g_hit[VK_ESCAPE] = true;
    if (h & 0x1000) g_hit[VK_SPACE] = true; if (h & 0x2000) g_hit[playing ? 'S' : VK_ESCAPE] = true; if (h & 0x4000) g_hit['F'] = true; if (h & 0x8000) g_hit['E'] = true; if (h & 0x100) g_hit['Q'] = true; if (h & 0x200) g_hit['R'] = true;
}

// ------------------------------------------------------------------ the program
enum Mode { MD_MENU, MD_EXHIB, MD_CAREER, MD_ONLINE };
enum Page { PG_MAIN, PG_EXHIB, PG_CREATE, PG_HUB, PG_UPGRADE, PG_TABLE, PG_ONLINE, PG_LOBBY, PG_RULES, PG_SETTINGS, PG_PAUSE, PG_POST, PG_NONE };
static Renderer R; static FrameDesc F; static Audio A; static Show S; static Match G, Demo; static NetPlay N; static Team League[NTEAM]; static Career Car, CarNew; static bool g_haveCar;
static int g_mode = MD_MENU, g_page = PG_MAIN, g_sel, g_ruleBack = PG_MAIN, g_rulePage, g_post, g_postXp; static bool g_simming; static float g_acc, g_fps, g_pageT, g_mx, g_my; static bool g_stats, g_delAsk; static char g_note[96]; static float g_noteT; static float g_blackT = 1;
struct Create { char first[12], last[14]; int num, hand, pos, skin, team, field; }; static Create g_cr = { "ROOKIE", "PORTER", 27, 0, 2, 1, 0, -1 };

static void go(int page) { g_page = page; g_sel = 0; g_pageT = 0; g_delAsk = false; g_mouseMoved = false; }
static void note(const char* s) { snprintf(g_note, sizeof g_note, "%s", s); g_noteT = 5; }
static void beginShow(Match* m, int mySide) { S.reset(); S.m = m; S.mySide = mySide; S.allowReplay = g_mode != MD_ONLINE; g_acc = 0; g_blackT = 1; g_simming = false; S.excite = .5f; }
static void toMenu(int page) { N.leave(); g_mode = MD_MENU; S.reset(); S.m = &Demo; S.allowReplay = false; S.canHurl = S.canStrike = false; go(page); g_blackT = 1; }
static void startExhibition() { int me = cfg.home; Team* mine = &League[cfg.team]; Team* opp = &League[cfg.opp]; G.start(me ? opp : mine, me ? mine : opp, me ? C_BOT : C_HUMAN, me ? C_HUMAN : C_BOT, cfg.turns, cfg.diff, (u32)GetTickCount() * 2654435761u, false); g_mode = MD_EXHIB; g_page = PG_NONE; beginShow(&G, me); }
static void startCareerGame() {
    int a[4], h[4]; int n = Car.card(a, h), g = Car.myGame(); if (g < 0 || g >= n) return; int me = h[g] == Car.myTeam ? 1 : 0; G.start(&Car.t[a[g]], &Car.t[h[g]], C_BOT, C_BOT, cfg.turns, cfg.diff, (u32)GetTickCount() * 2654435761u, false);
    static const float bs[4] = { .5f, 1.3f, 2.0f, 2.8f }; G.focusSide = me; G.focusSlot = Car.mySlot; G.botSkill[me] = 1.5f; G.botSkill[me ^ 1] = bs[cfg.diff & 3]; g_mode = MD_CAREER; g_page = PG_NONE; beginShow(&G, me);
}
static bool careerRecord(bool played) {   // after the final out: points, the rest of the round, the save file
    int g = Car.myGame(); if (played) { int me = G.focusSide; Line l = G.st[me][G.focusSlot]; bool won = G.score[me] > G.score[me ^ 1]; int before = Car.points; g_postXp = Car.award(l, won); (void)before; Car.finishRound(g, G.score[0], G.score[1], cfg.turns); } else Car.finishRound(-1, 0, 0, cfg.turns); bool ok = Car.save(g_savPath); if (!ok) note("COULD NOT WRITE THE CAREER SAVE FILE"); return ok;
}

// ---- menus
struct Menu {
    Ui u; int n; bool act, left, right;
    void begin(int count) { n = count; int d = (g_hit[VK_DOWN] ? 1 : 0) - (g_hit[VK_UP] ? 1 : 0); if (d) { g_sel = (g_sel + d + n) % n; A.play(S_UI, .25f); g_mouseMoved = false; } if (g_sel >= n) g_sel = n - 1; act = g_hit[VK_RETURN] || (g_hit[VK_SPACE] && g_cr.field < 0); left = g_hit[VK_LEFT]; right = g_hit[VK_RIGHT]; }
    bool over(float x, float y, float w, float h) { return g_mx >= x && g_mx < x + w && g_my >= y && g_my < y + h; }
    // returns 1 when chosen, -1 / +1 (as 2 / 3) when stepped left or right
    int row(int i, float x, float y, float w, float h, const char* label, const char* val = 0, Col tint = C(.10f, .16f, .30f, .92f), bool on = true) {
        bool hv = over(x, y, w, h); if (hv && g_mouseMoved && g_sel != i) { g_sel = i; A.play(S_UI, .18f, 1.15f); } bool s = g_sel == i; float in = clampf(g_pageT * 6 - i * .35f, 0, 1); x -= (1 - in) * 60; Col base = s ? C(.96f, .50f, .07f, .97f * in) : C(tint.r, tint.g, tint.b, tint.a * in); u.plate(x + (s ? 8 : 0), y, w, h, base, h * .22f); Col tc = !on ? GRAY : s ? INK : WHITE; float k = h >= 44 ? 2.f : h >= 32 ? 1.5f : 1.f; float ty = y + h * .5f - 7 * k; u.text(x + 22 + (s ? 8 : 0), ty, label, fade(tc, in), k);
        if (val) { float vx = x + w - 24 + (s ? 8 : 0); if (s && on) { u.text(vx, ty, ">", fade(tc, in), k, 2); vx -= 16 * k; } u.fit(vx, ty, val, fade(s ? INK : GOLD, in), k, 2, w * .55f); if (s && on) u.text(vx - tmin(Ui::width(val, k), w * .55f) - 14 * k, ty, "<", fade(tc, in), k); }
        if (!on || !s) return 0; if (act) return 1; if (hv && g_mbHit[0]) { if (val) return g_mx > x + w * .7f ? 3 : g_mx > x + w * .38f ? 2 : 1; return 1; } if (left && val) return 2; if (right && val) return 3; return 0;
    }
    void title(const char* t, const char* s) { u.gradH(0, 34, u.W * .62f, 62, C(.02f, .03f, .07f, .9f), C(.02f, .03f, .07f, 0)); u.rect(0, 96, u.W * .5f, 2, AMBER); u.text(60, 46, t, WHITE, 2.5f); if (s) u.text(66, 106, s, GRAY, 1); }
    void hint(const char* s) { u.gradH(0, Ui::H - 42, u.W, 42, C(.02f, .03f, .07f, .88f), C(.02f, .03f, .07f, .4f)); u.text(60, Ui::H - 29, s, GRAY, 1); if (g_noteT > 0) u.text(u.W - 60, Ui::H - 29, g_note, GOLD, 1, 2); }
    void panel(float x, float y, float w, float h) { u.grad(x, y, w, h, C(.05f, .08f, .16f, .88f), C(.02f, .03f, .07f, .92f)); u.rect(x, y, w, 2, C(1, 1, 1, .35f)); u.rect(x, y + h - 2, w, 2, AMBER); }
};
static int step(int v, int r, int n) { return r == 2 ? (v + n - 1) % n : (v + 1) % n; }
static int teamOv(const Team& t) { int s = 0; for (int i = 0; i < 7; i++) s += t.p[i].overall(); return s / 7; }
static void teamCard(Menu& M, float x, float y, float w, const Team& t, const char* tag) {
    M.panel(x, y, w, 196); Col c = C3(t.c1), c2 = C3(t.c2); M.u.plate(x + 14, y + 14, w - 28, 62, c, 10); M.u.rect(x + 14, y + 78, w - 28, 5, c2); M.u.text(x + 34, y + 20, t.city, Show::ink(c), 1); M.u.fit(x + 32, y + 38, t.name, Show::ink(c), 2.2f, 0, w - 70); M.u.text(x + w - 24, y + 92, tag, GOLD, 1, 2);
    int bat = 0, fld = 0; for (int i = 1; i < 7; i++) { bat += (t.p[i].r[R_STRIKE] + t.p[i].r[R_POWER] + t.p[i].r[R_EYE]) / 3; fld += (t.p[i].r[R_GLOVE] + t.p[i].r[R_ARM] + t.p[i].r[R_SPEED]) / 3; } int v[3] = { bat / 6, t.p[0].overall(), fld / 6 }; const char* nm[3] = { "STRIKING", "HURLING", "FIELDING" }; for (int i = 0; i < 3; i++) { float yy = y + 112 + i * 25; M.u.text(x + 22, yy, nm[i], WHITE, 1); M.u.rect(x + 140, yy + 2, w - 220, 10, C(0, 0, 0, .7f)); M.u.gradH(x + 140, yy + 2, (w - 220) * v[i] / 99.0f, 10, AMBER, GOLD); M.u.textf(x + w - 24, yy, WHITE, 1, 2, "%d", v[i]); }
}
static const char* DIFFN[4] = { "ROOKIE", "VETERAN", "ALL-STAR", "LEGEND" };
static void diagram(Ui& u, float cx, float cy, float r) {
    u.disc(cx, cy, r + 26, C(.02f, .03f, .06f, .8f), 64); u.disc(cx, cy, r, C(.10f, .30f, .12f, .95f), 64); u.ring(cx, cy, r + 2, 4, WHITE, 64); float k = r / RIM_R;
    for (int h = 1; h <= 12; h++) { vec3 d = hourDir((float)h); int v = DIAL_VALUE[h]; Col c = v >= 6 ? CYAN : v == 5 ? GOLD : v == 4 ? AMBER : WHITE; u.textf(cx - d.x * (r + 15), cy - d.z * (r + 15) - 7, GRAY, 1, 1, "%d", h); u.textf(cx - d.x * (r - 22), cy - d.z * (r - 22) - 10, c, 1.5f, 1, "%d", v); }
    for (int i = 0; i < 4; i++) { vec3 p = lampPos(i); u.line(cx, cy, cx - p.x * k, cy - p.z * k, 2, C(.6f, .45f, .3f, .8f)); u.disc(cx - p.x * k, cy - p.z * k, 6, AMBER); } u.rect(cx - 3, cy - SLATE_Z1 * k, 6, 6 * k, GRAY); u.disc(cx, cy - TOE_Z * k, 5, RED); u.disc(cx, cy, 6, WHITE);
}
static void rulesPage(Menu& M) {
    Ui& u = M.u; static const char* T[3] = { "THE GAME", "STRIKING AND RUNNING", "HURLING" };
    static const char* L[3][13] = {
        { "THE FIELD IS A CLOCK. THE STRIKER STANDS AT THE PIN IN THE", "MIDDLE. THE HURLER THROWS FROM SIX O'CLOCK.", "", "EVERY HURL MUST SKIP ONCE OFF THE STONE SLATE. THROUGH THE", "GLOWING FRAME IT IS A LOCK. THREE LOCKS AND YOU ARE OUT.", "OFF THE SLATE OR WIDE IT IS DEAD. FOUR DEADS GIFT A TALLY.", "", "THERE ARE NO FOULS. HIT IT ANYWHERE, EVEN BEHIND YOU.", "OVER THE RIM ON THE FLY PAYS THE NUMBER ON THE DIAL:", "2 STRAIGHT BACK, UP TO 6 FOR MIDNIGHT, RIGHT BEHIND YOU.", "ONE HOP OVER THE RIM PAYS 1.", "A STRIKER STAYS UP UNTIL THEY ARE OUT. THREE OUTS A SIDE,", "OR CURFEW: TWELVE TALLIES IN ONE TURN ENDS IT TOO." },
        { "PUT THE RING WHERE THE BALL WILL CROSS THE FRAME, THEN SWING.", "", "TIMING PICKS THE DIRECTION. ON TIME GOES STRAIGHT BACK.", "EARLY OR LATE SWEEPS IT AROUND THE DIAL, FOR MORE TALLIES,", "AND NEARER TO MISSING IT COMPLETELY.", "", "HIT UNDER THE BALL TO LIFT IT, OVER IT TO KEEP IT DOWN.", "", "AFTER CONTACT, SPACE RUNS TO A LAMP. SPACE AGAIN ROUNDS IT", "AND COMES HOME FOR A TALLY. S TURNS BACK.", "IF THE LATCH HAS THE BALL AT THE PIN WHILE YOU ARE BETWEEN", "CIRCLES, YOU ARE LATCHED OUT. STAY HOME AND IT IS A LOCK.", "CAUGHT ON THE FLY IS ALWAYS OUT." },
        { "KEYS 1 TO 4 PICK A HURL. AIM WITH THE MOUSE.", "", "CLICK ONCE TO START THE METER, AGAIN FOR POWER, AND A THIRD", "TIME ON THE WHITE LINE. MISS THE LINE AND THE SKIP WANDERS.", "THE RED END IS FASTER BUT WILDER.", "", "FLAT      FAST, SKIPS LATE", "KICKER    SKIPS EARLY, KICKS UP AND SLOWS DOWN", "CURL      BREAKS SIDEWAYS OFF THE SKIP", "SINK      SKIDS LOW AND KEEPS ITS PACE", "FLOATER   A SLOW CHANGE OF PACE", "", "TIRED ARMS LOSE SPEED AND AIM. WATCH THE STAMINA BAR." } };
    M.title("HOW TO PLAY", 0); M.panel(50, 124, 760, 470); u.text(78, 144, T[g_rulePage], GOLD, 2); for (int i = 0; i < 13; i++) u.fit(78, 190 + i * 29.0f, L[g_rulePage][i], WHITE, 1, 0, 712); diagram(u, u.W - 220, 330, 152); u.text(u.W - 220, 526, "BIG NUMBERS ARE TALLIES", GRAY, 1, 1);
    M.begin(2); int r = M.row(0, 60, 612, 330, 40, "PAGE", g_rulePage == 0 ? "1 OF 3" : g_rulePage == 1 ? "2 OF 3" : "3 OF 3"); if (r) { g_rulePage = step(g_rulePage, r, 3); A.play(S_UI, .3f); } if (M.row(1, 420, 612, 240, 40, "BACK") == 1 || g_hit[VK_ESCAPE]) go(g_ruleBack); M.hint("ENTER TURNS THE PAGE");
}
static void typeInto(char* s, int cap) { for (int i = 0; i < g_typedN; i++) { char c = g_typed[i]; if (c >= 'a' && c <= 'z') c -= 32; bool ok = (c >= 'A' && c <= 'Z') || c == '-' || c == '\'' || c == ' '; int l = (int)strlen(s); if (ok && l < cap - 1) { s[l] = c; s[l + 1] = 0; } } int l = (int)strlen(s); if (g_hit[VK_BACK] && l) s[l - 1] = 0; }
static void playerCard(Menu& M, float x, float y, const Player& p, const Team& t) {
    Ui& u = M.u; Col c = C3(t.c1); M.panel(x, y, 430, 392); u.plate(x + 14, y + 14, 402, 60, c, 10); char n[40]; snprintf(n, sizeof n, "%s %s", p.first, p.last); u.fit(x + 32, y + 24, n, Show::ink(c), 2, 0, 300); u.textf(x + 404, y + 24, Show::ink(c), 2, 2, "%d", p.num); u.textf(x + 30, y + 86, GRAY, 1, 0, "%s   %s", t.name, POS_NAME[p.pos % 3]); u.textf(x + 404, y + 82, GOLD, 1.5f, 2, "%d", p.overall());
    for (int i = 0; i < R_COUNT; i++) { float yy = y + 114 + i * 26.5f; u.text(x + 24, yy, RATING_NAME[i], WHITE, 1); u.rect(x + 140, yy + 2, 226, 10, C(0, 0, 0, .7f)); u.gradH(x + 140, yy + 2, 226 * p.rf(i), 10, AMBER, GOLD); u.textf(x + 404, yy, WHITE, 1, 2, "%d", p.r[i]); }
}
static void menus(float dt, float aspect) {
    Menu M; M.u.v = &F.ui; M.u.s = R.H / 720.0f; M.u.W = R.W / M.u.s; Ui& u = M.u; g_pageT += dt; g_noteT -= dt; float W = u.W; bool esc = g_hit[VK_ESCAPE]; char b[128]; (void)aspect; if (g_page != PG_CREATE) g_cr.field = -1;
    if (g_page != PG_PAUSE && g_page != PG_NONE) u.gradH(0, 0, W, Ui::H, C(.01f, .02f, .06f, .72f), C(.01f, .02f, .06f, .25f));
    switch (g_page) {
    case PG_MAIN: {
        float a = ss(0, .5f, g_pageT); u.gradH(0, 58, W * .75f, 112, C(.02f, .03f, .07f, .92f * a), C(.02f, .03f, .07f, 0)); u.rect(0, 170, W * .6f * a, 3, AMBER); u.text(56, 72, "DIALBALL", WHITE, 5.5f); u.text(56 + Ui::width("DIALBALL", 5.5f) + 26, 100, "'27", AMBER, 3.5f); u.text(62, 182, "THE WHOLE CIRCLE IS FAIR", GOLD, 1);
        static const char* I[6] = { "PLAY NOW", "ROAD TO MIDNIGHT", "ONLINE MATCH", "HOW TO PLAY", "SETTINGS", "QUIT" }; static const char* D[6][3] = { { "ONE GAME AGAINST THE COMPUTER.", "PICK ANY TWO CLUBS, FOUR LEVELS", "FROM ROOKIE TO LEGEND." }, { "CAREER MODE. CREATE A PLAYER, PLAY", "ONLY YOUR OWN MOMENTS, EARN POINTS", "AND CHASE THE MIDNIGHT CUP." }, { "ONE ON ONE OVER THE INTERNET.", "HOST A MATCH OR JOIN A FRIEND", "BY ADDRESS." }, { "NEW TO THE SPORT? EVERYONE IS.", "THREE SHORT PAGES.", "" }, { "SOUND, SCREEN AND DIFFICULTY.", "", "" }, { "BACK TO THE DESKTOP.", "", "" } };
        M.begin(6); int go_ = -1; for (int i = 0; i < 6; i++) if (M.row(i, 56, 226 + i * 62.0f, 430, 50, I[i]) == 1) go_ = i;
        M.panel(W - 520, 420, 460, 132); for (int i = 0; i < 3; i++) u.text(W - 496, 446 + i * 28.0f, D[g_sel][i], i ? WHITE : GOLD, 1); M.hint("ARROWS OR MOUSE, ENTER TO CHOOSE.  F11 WINDOW");
        if (go_ >= 0) A.play(S_YES, .4f); if (go_ == 0) go(PG_EXHIB); if (go_ == 1) go(g_haveCar ? PG_HUB : PG_CREATE); if (go_ == 2) go(PG_ONLINE); if (go_ == 3) { g_ruleBack = PG_MAIN; go(PG_RULES); } if (go_ == 4) go(PG_SETTINGS); if (go_ == 5) g_quit = true; break; }
    case PG_EXHIB: {
        M.title("PLAY NOW", "ONE GAME AGAINST THE COMPUTER"); M.begin(7); int r; float x = 56, y = 146, w = 560, h = 44, st = 56;
        if ((r = M.row(0, x, y, w, h, "YOUR CLUB", League[cfg.team].name))) cfg.team = step(cfg.team, r, NTEAM); if ((r = M.row(1, x, y + st, w, h, "OPPONENT", League[cfg.opp].name))) cfg.opp = step(cfg.opp, r, NTEAM); if ((r = M.row(2, x, y + st * 2, w, h, "YOU ARE", cfg.home ? "HOME" : "AWAY"))) cfg.home ^= 1;
        snprintf(b, sizeof b, "%d", cfg.turns); if ((r = M.row(3, x, y + st * 3, w, h, "TURNS", b))) { static const int TT[5] = { 1, 3, 5, 7, 9 }; int k = 1; for (int i = 0; i < 5; i++) if (TT[i] == cfg.turns) k = i; cfg.turns = TT[step(k, r, 5)]; } if ((r = M.row(4, x, y + st * 4, w, h, "LEVEL", DIFFN[cfg.diff]))) cfg.diff = step(cfg.diff, r, 4);
        if (M.row(5, x, y + st * 5 + 16, w, 54, "PLAY BALL", 0, C(.10f, .42f, .20f, .95f)) == 1) { A.play(S_YES, .5f); saveCfg(); startExhibition(); return; } if (M.row(6, x, y + st * 6 + 30, w, h, "BACK") == 1 || esc) go(PG_MAIN);
        teamCard(M, W - 520, 146, 460, League[cfg.team], "YOU"); teamCard(M, W - 520, 356, 460, League[cfg.opp], DIFFN[cfg.diff]); M.hint("LEFT AND RIGHT CHANGE A SETTING"); break; }
    case PG_CREATE: {
        M.title("ROAD TO MIDNIGHT", "CREATE YOUR PLAYER"); static const char* PN[3] = { "HURLER", "LATCH", "WARDEN" }; static const char* PD[3] = { "YOU THROW EVERY HURL ON DEFENSE AND STRIKE IN YOUR SPOT.", "YOU GUARD THE PIN. YOU PLAY EVERY ONE OF YOUR STANDS.", "YOU ROAM THE OUTER DIAL. YOU PLAY EVERY ONE OF YOUR STANDS." }; Create& c = g_cr;
        if (c.field >= 0) { typeInto(c.field ? c.last : c.first, c.field ? 14 : 12); if (g_hit[VK_RETURN] || esc || g_hit[VK_UP] || g_hit[VK_DOWN]) { c.field = -1; g_hit[VK_RETURN] = false; esc = false; } }
        M.begin(9); int r; float x = 56, y = 136, w = 560, h = 40, st = 50; bool bl = fmodf(g_pageT, .8f) < .4f; snprintf(b, sizeof b, "%s%s", c.first, c.field == 0 && bl ? "_" : ""); if (M.row(0, x, y, w, h, "FIRST NAME", b) && c.field < 0) c.field = 0; snprintf(b, sizeof b, "%s%s", c.last, c.field == 1 && bl ? "_" : ""); if (M.row(1, x, y + st, w, h, "LAST NAME", b) && c.field < 0) c.field = 1; if (c.field >= 0 && g_sel != c.field) c.field = -1;
        snprintf(b, sizeof b, "%d", c.num); if ((r = M.row(2, x, y + st * 2, w, h, "NUMBER", b))) c.num = r == 2 ? (c.num + 97) % 99 + 1 : c.num % 99 + 1; if ((r = M.row(3, x, y + st * 3, w, h, "POSITION", PN[c.pos]))) c.pos = step(c.pos, r, 3); if ((r = M.row(4, x, y + st * 4, w, h, "HAND", c.hand ? "LEFT" : "RIGHT"))) c.hand ^= 1; snprintf(b, sizeof b, "%d", c.skin + 1); if ((r = M.row(5, x, y + st * 5, w, h, "COMPLEXION", b))) c.skin = step(c.skin, r, 6); if ((r = M.row(6, x, y + st * 6, w, h, "CLUB", League[c.team].name))) c.team = step(c.team, r, NTEAM);
        bool named = c.first[0] && c.last[0]; if (M.row(7, x, y + st * 7 + 14, w, 50, "SIGN THE CONTRACT", 0, C(.10f, .42f, .20f, .95f), named) == 1) { A.play(S_CHIME, .5f); Car.create(c.first, c.last, c.num, c.hand, c.skin, c.pos, c.team, (u32)GetTickCount()); g_haveCar = true; if (!Car.save(g_savPath)) note("COULD NOT WRITE THE CAREER SAVE FILE"); go(PG_HUB); break; } if (M.row(8, x, y + st * 8 + 26, w, h, "BACK") == 1 || esc) go(PG_MAIN);
        { const Team& tm = League[c.team]; Col sh = C3(tm.c1), tr = C3(tm.c2), sk = C3(SKIN[c.skin]); float cx = W - 300, cy = 160; M.panel(cx - 200, cy - 24, 400, 420); float X[4] = { cx - 92, cx + 92, cx + 74, cx - 74 }, Y[4] = { cy + 130, cy + 130, cy + 330, cy + 330 }; float AX[4] = { cx - 140, cx - 92, cx - 80, cx - 146 }, AY[4] = { cy + 160, cy + 130, cy + 200, cy + 222 }, BX[4] = { cx + 92, cx + 140, cx + 146, cx + 80 }, BY[4] = { cy + 130, cy + 160, cy + 222, cy + 200 }; Col a[4] = { sh, sh, mixc(sh, INK, .4f), mixc(sh, INK, .4f) }, hd[4] = { sk, sk, sk, sk }; float FX[4] = { cx - 142, cx - 88, cx - 98, cx - 134 }, FY[4] = { cy + 221, cy + 201, cy + 292, cy + 292 }, GX[4] = { cx + 88, cx + 142, cx + 134, cx + 98 }, GY[4] = { cy + 201, cy + 221, cy + 292, cy + 292 };   /* the shirt, from behind */
          u.rect(cx - 18, cy + 90, 36, 44, mixc(sk, INK, .2f)); u.disc(cx, cy + 62, 42, sk, 32); u.q4(FX, FY, hd); u.q4(GX, GY, hd); u.q4(AX, AY, a); u.q4(BX, BY, a); u.q4(X, Y, a); u.rect(cx - 74, cy + 322, 148, 8, tr); u.rect(cx - 40, cy + 126, 80, 8, tr); u.disc(cx, cy + 48, 44, sh, 32); u.rect(cx - 41, cy + 62, 82, 7, tr); u.fit(cx, cy + 148, c.last, tr, 1.5f, 1, 150); u.textf(cx, cy + 186, tr, 6, 1, "%d", c.num); u.fit(cx, cy + 356, tm.name, WHITE, 1.5f, 1, 360); }
        u.fit(W - 60, 610, PD[c.pos], WHITE, 1, 2, 560); M.hint("ENTER ON A NAME, THEN TYPE"); break; }
    case PG_HUB: {
        const Player& p = Car.me(); snprintf(b, sizeof b, "SEASON %d   %s", Car.season, Car.t[Car.myTeam].name); M.title("ROAD TO MIDNIGHT", b); int gi = Car.myGame(); bool over = Car.round >= SEASON_GAMES + 2; const char* first = over ? "START NEXT SEASON" : gi >= 0 ? (Car.round < SEASON_GAMES ? "PLAY NEXT GAME" : Car.round == SEASON_GAMES ? "PLAY THE SEMIFINAL" : "PLAY FOR THE CUP") : "SIMULATE THE ROUND";
        M.begin(6); float x = 56, y = 140, w = 520, h = 48, st = 58; if (M.row(0, x, y, w, 56, first, 0, C(.10f, .42f, .20f, .95f)) == 1) { A.play(S_YES, .5f); if (over) { Car.nextSeason(); Car.save(g_savPath); note("A NEW SEASON. THREE BONUS POINTS."); } else if (gi >= 0) { saveCfg(); startCareerGame(); return; } else careerRecord(false); }
        snprintf(b, sizeof b, "%d TO SPEND", Car.points); if (M.row(1, x, y + 68, w, h, "TRAINING", b)) { A.play(S_YES, .4f); go(PG_UPGRADE); break; } if (M.row(2, x, y + 68 + st, w, h, "STANDINGS") == 1) { A.play(S_YES, .4f); go(PG_TABLE); break; } int r; if ((r = M.row(3, x, y + 68 + st * 2, w, h, "LEVEL", DIFFN[cfg.diff]))) cfg.diff = step(cfg.diff, r, 4);
        if (M.row(4, x, y + 68 + st * 3, w, h, g_delAsk ? "SURE? CHOOSE AGAIN" : "RETIRE AND START OVER", 0, g_delAsk ? C(.5f, .08f, .06f, .95f) : C(.10f, .16f, .30f, .92f)) == 1) { if (g_delAsk) { g_haveCar = false; DeleteFileA(g_savPath); go(PG_CREATE); break; } g_delAsk = true; } if (g_sel != 4) g_delAsk = false; if (M.row(5, x, y + 68 + st * 4, w, h, "MAIN MENU") == 1 || esc) { go(PG_MAIN); break; }
        M.panel(56, 512, 520, 126); const Line& sl = Car.seasonLine; u.text(78, 526, "THIS SEASON", GOLD, 1); u.textf(78, 552, WHITE, 1, 0, "%d GAMES   %d HITS   %d TALLIES   %d DIALS", Car.seasonGames, sl.contacts, sl.tallies, sl.dials); if (Car.mySlot == 0) u.textf(78, 578, WHITE, 1, 0, "%d LOCKS   %d OUTS   %d ALLOWED", sl.locks, sl.outsGot, sl.allowed); else u.textf(78, 578, WHITE, 1, 0, "%d SNARES IN THE FIELD", sl.snares); snprintf(b, sizeof b, "CAREER %d GAMES  %d TALLIES  %d CUPS   XP %d OF 100", Car.careerGames, Car.careerLine.tallies, Car.titles, Car.xp); u.fit(78, 606, b, GRAY, 1, 0, 476);
        playerCard(M, W - 490, 124, p, Car.t[Car.myTeam]); M.panel(W - 490, 528, 430, 110); if (over) { u.text(W - 275, 548, Car.champ == Car.myTeam ? "MIDNIGHT CUP CHAMPIONS!" : "CUP WINNERS", GOLD, 1.5f, 1); if (Car.champ >= 0) u.text(W - 275, 584, Car.t[Car.champ].name, WHITE, 2, 1); } else if (gi >= 0) { int a[4], hh[4]; Car.card(a, hh); if (Car.round < SEASON_GAMES) u.textf(W - 275, 544, GOLD, 1, 1, "GAME %d OF %d", Car.round + 1, SEASON_GAMES); else u.text(W - 275, 544, Car.round == SEASON_GAMES ? "SEMIFINAL" : "MIDNIGHT CUP FINAL", GOLD, 1, 1); snprintf(b, sizeof b, "%s AT %s", Car.t[a[gi]].name, Car.t[hh[gi]].name); u.fit(W - 275, 578, b, WHITE, 1.5f, 1, 400); u.textf(W - 275, 612, GRAY, 1, 1, "CLUB RECORD %d-%d", Car.w[Car.myTeam], Car.l[Car.myTeam]); } else { u.text(W - 275, 556, "YOUR CLUB IS OUT", WHITE, 1.5f, 1); u.text(W - 275, 592, "THE PLAYOFFS GO ON WITHOUT YOU", GRAY, 1, 1); }
        M.hint("YOU ONLY PLAY YOUR OWN MOMENTS. THE REST IS SIMULATED"); break; }
    case PG_UPGRADE: {
        Player& p = Car.me(); snprintf(b, sizeof b, "%d POINTS TO SPEND", Car.points); M.title("TRAINING", b); M.begin(R_COUNT + 1); float x = 56, y = 134, w = 560; for (int i = 0; i < R_COUNT; i++) { int c = Career::cost(p.r[i]); bool can = Car.points >= c && p.r[i] < 99; char v[32]; snprintf(v, sizeof v, "%d   COST %d", p.r[i], c); if (M.row(i, x, y + i * 44.0f, w, 36, RATING_NAME[i], v, C(.10f, .16f, .30f, .92f), true) && (g_hit[VK_RETURN] || g_hit[VK_SPACE] || g_hit[VK_RIGHT] || g_mbHit[0])) { if (can) { Car.points -= c; p.r[i]++; A.play(S_YES, .4f, 1 + p.r[i] * .004f); Car.save(g_savPath); snprintf(b, sizeof b, "%d POINTS TO SPEND", Car.points); } else A.play(S_THUD, .3f); } }
        if (M.row(R_COUNT, x, y + R_COUNT * 44.0f + 8, w, 40, "DONE") == 1 || esc) go(PG_HUB); static const char* WH[R_COUNT] = { "BIGGER CONTACT RINGS, STEADIER BAT.", "MORE CARRY OFF THE PADDLE.", "A WIDER TIMING WINDOW.", "FASTER TO THE LAMPS AND BACK.", "HARDER THROWS TO THE LATCH.", "SURER HANDS, QUICKER REACTIONS.", "HARDER HURLS.", "LESS WANDER WHEN YOU MISS THE LINE.", "SHARPER BREAK ON THE CURL.", "TIRES LATER IN THE GAME." }; playerCard(M, W - 490, 124, p, Car.t[Car.myTeam]); if (g_sel < R_COUNT) { M.panel(W - 490, 530, 430, 60); u.fit(W - 275, 552, WH[g_sel], GOLD, 1, 1, 400); } M.hint("100 XP MAKES A POINT"); break; }
    case PG_TABLE: {
        M.title("STANDINGS", "TOP FOUR REACH THE PLAYOFFS"); M.panel(56, 134, 640, 420); int o[NTEAM]; Car.order(o); static const char* HD[6] = { "W", "L", "D", "FOR", "AGST", "DIFF" }; for (int i = 0; i < 6; i++) u.text(330 + i * 66.0f, 148, HD[i], GRAY, 1, 1);
        for (int i = 0; i < NTEAM; i++) { int t = o[i]; float yy = 174 + i * 46.0f + (i >= 4 ? 6 : 0); Col c = C3(Car.t[t].c1); if (t == Car.myTeam) u.rect(62, yy - 4, 628, 42, C(1, .55f, .1f, .25f)); u.textf(82, yy + 9, GRAY, 1, 1, "%d", i + 1); u.plate(100, yy, 190, 34, c, 6); u.fit(116, yy + 8, Car.t[t].name, Show::ink(c), 1.5f, 0, 164); int v[6] = { Car.w[t], Car.l[t], Car.d[t], Car.pf[t], Car.pa[t], Car.pf[t] - Car.pa[t] }; for (int k = 0; k < 6; k++) u.textf(330 + k * 66.0f, yy + 9, WHITE, 1, 1, "%d", v[k]); } u.rect(70, 174 + 4 * 46 - 4, 612, 2, AMBER);
        if (Car.lastN) { M.panel(W - 500, 134, 440, 60 + Car.lastN * 40.0f); u.text(W - 280, 150, "LAST ROUND", GOLD, 1, 1); for (int i = 0; i < Car.lastN; i++) { float yy = 184 + i * 40.0f; u.textf(W - 300, yy, WHITE, 1, 2, "%s  %d", Car.t[Car.lastA[i]].name, Car.lastSA[i]); u.text(W - 280, yy, "-", GRAY, 1, 1); u.textf(W - 260, yy, WHITE, 1, 0, "%d  %s", Car.lastSH[i], Car.t[Car.lastH[i]].name); } }
        M.begin(1); if (M.row(0, 56, 580, 300, 44, "BACK") == 1 || esc) go(PG_HUB); M.hint(""); break; }
    case PG_ONLINE: {
        M.title("ONLINE MATCH", "ONE ON ONE. THE HOST PLAYS AT HOME"); static bool edit = false; if (edit) { int l = (int)strlen(cfg.ip); for (int i = 0; i < g_typedN; i++) { char c = g_typed[i]; if (c > 32 && l < 62) { cfg.ip[l++] = c; cfg.ip[l] = 0; } } if (g_hit[VK_BACK] && l) cfg.ip[l - 1] = 0; if (g_key[VK_CONTROL] && g_hit['V'] && OpenClipboard(g_wnd)) { HANDLE hd = GetClipboardData(CF_TEXT); if (hd) { const char* p = (const char*)GlobalLock(hd); if (p) { int k = 0; while (k < 62 && p[k] > 32 && p[k] < 127) { cfg.ip[k] = p[k]; k++; } if (k) cfg.ip[k] = 0; GlobalUnlock(hd); } } CloseClipboard(); } if (g_hit[VK_RETURN] || esc || g_mbHit[0]) { edit = false; g_hit[VK_RETURN] = false; esc = false; g_mbHit[0] = false; } g_hit[VK_SPACE] = false; }
        M.begin(6); int r; float x = 56, y = 146, w = 620, h = 46, st = 58; if ((r = M.row(0, x, y, w, h, "YOUR CLUB", League[cfg.team].name))) cfg.team = step(cfg.team, r, NTEAM); snprintf(b, sizeof b, "%d", cfg.turns); if ((r = M.row(1, x, y + st, w, h, "TURNS IF HOSTING", b))) { static const int TT[5] = { 1, 3, 5, 7, 9 }; int k = 1; for (int i = 0; i < 5; i++) if (TT[i] == cfg.turns) k = i; cfg.turns = TT[step(k, r, 5)]; }
        if (M.row(2, x, y + st * 2, w, h, "HOST A MATCH", 0, C(.10f, .42f, .20f, .95f)) == 1) { A.play(S_YES, .5f); saveCfg(); if (N.host(&G, League, cfg.team, cfg.turns)) go(PG_LOBBY); else note(N.status); break; } snprintf(b, sizeof b, "%s%s", cfg.ip, edit && fmodf(g_pageT, .8f) < .4f ? "_" : ""); if (M.row(3, x, y + st * 3, w, h, "ADDRESS", b) && !edit) edit = true; if (g_sel != 3) edit = false; if (M.row(4, x, y + st * 4, w, h, "JOIN THAT ADDRESS", 0, C(.10f, .42f, .20f, .95f)) == 1) { A.play(S_YES, .5f); saveCfg(); if (N.join(&G, League, cfg.team, cfg.ip)) go(PG_LOBBY); else note(N.status); break; } if (M.row(5, x, y + st * 5, w, h, "BACK") == 1 || esc) { go(PG_MAIN); break; }
        teamCard(M, W - 520, 146, 460, League[cfg.team], "YOU"); static const char* HL[4] = { "THE HOST NEEDS UDP PORT 28571 OPEN,", "OR BOTH PLAYERS ON THE SAME VPN", "(TAILSCALE, ZEROTIER, RADMIN).", "THE GUEST TYPES THE HOST'S ADDRESS." }; M.panel(W - 520, 360, 460, 140); for (int i = 0; i < 4; i++) u.text(W - 498, 380 + i * 28.0f, HL[i], WHITE, 1); M.hint("ENTER ON THE ADDRESS, THEN TYPE OR PASTE"); break; }
    case PG_LOBBY: {
        M.title("ONLINE MATCH", 0); M.panel(W * .5f - 360, 230, 720, 190); u.fit(W * .5f, 262, N.status, WHITE, 1.5f, 1, 680); if (N.role == 1) { static char ips[128] = ""; if (g_pageT <= dt * 1.5f) localAddrs(ips, sizeof ips); u.text(W * .5f, 316, "THIS PC'S ADDRESSES", GRAY, 1, 1); u.fit(W * .5f, 344, ips, GOLD, 1.5f, 1, 680); } for (int i = 0; i < 12; i++) { float a = i * PI / 6 + g_pageT * 0, f = fmodf(i / 12.0f - g_pageT * .8f + 100, 1); u.disc(W * .5f + sinf(a) * 16, 392 - cosf(a) * 16, 3, fade(AMBER, 1 - f), 8); }
        M.begin(1); if (M.row(0, W * .5f - 150, 450, 300, 46, "CANCEL") == 1 || esc) { N.leave(); go(PG_ONLINE); break; } if (N.role == 0) { note(N.status); go(PG_ONLINE); break; } if (N.started) { g_mode = MD_ONLINE; g_page = PG_NONE; beginShow(&G, N.role == 1 ? 1 : 0); A.play(S_ORGAN, .3f); } break; }
    case PG_RULES: rulesPage(M); break;
    case PG_SETTINGS: {
        M.title("SETTINGS", 0); M.begin(6); int r; float x = 56, y = 146, w = 560, h = 46, st = 58; snprintf(b, sizeof b, "%d", cfg.volume); if ((r = M.row(0, x, y, w, h, "VOLUME", b))) { cfg.volume = lim(cfg.volume + (r == 2 ? -10 : 10), 0, 100); A.volume = cfg.volume / 100.0f; A.play(S_CRACK, .6f); } snprintf(b, sizeof b, "%d", cfg.music); if ((r = M.row(1, x, y + st, w, h, "MUSIC", b))) { cfg.music = lim(cfg.music + (r == 2 ? -10 : 10), 0, 100); A.music = cfg.music / 100.0f; } if (M.row(2, x, y + st * 2, w, h, "LEVEL", DIFFN[cfg.diff])) cfg.diff = step(cfg.diff, g_hit[VK_LEFT] ? 2 : 3, 4);
        if (M.row(3, x, y + st * 3, w, h, "FULL SCREEN", cfg.fullscreen ? "ON" : "OFF")) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (M.row(4, x, y + st * 4, w, h, "VSYNC", cfg.vsync ? "ON" : "OFF")) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } if (M.row(5, x, y + st * 5, w, h, "BACK") == 1 || esc) { saveCfg(); go(PG_MAIN); } M.hint("GAMEPADS WORK TOO"); break; }
    case PG_PAUSE: {
        u.rect(0, 0, W, Ui::H, C(.01f, .02f, .05f, .6f)); M.title("PAUSED", g_mode == MD_ONLINE ? "THE MATCH KEEPS RUNNING ONLINE" : 0); M.begin(3); if (M.row(0, 56, 170, 420, 50, "RESUME") == 1 || esc) { g_page = PG_NONE; break; } if (M.row(1, 56, 232, 420, 50, "HOW TO PLAY") == 1) { g_ruleBack = PG_PAUSE; go(PG_RULES); break; } if (M.row(2, 56, 294, 420, 50, g_mode == MD_CAREER ? "LEAVE, NOTHING SAVED" : "LEAVE THE MATCH") == 1) { int md = g_mode; if (md == MD_ONLINE) N.leave(); toMenu(md == MD_CAREER ? PG_HUB : PG_MAIN); } S.linescore(u, 420); break; }
    case PG_POST: {
        M.title("FINAL", 0); S.linescore(u, 130); int mv = G.winner == 0 ? 0 : 1; int ms = G.mvp(mv); const Player& p = G.P(mv, ms); const Line& l = G.st[mv][ms]; M.panel(W * .5f - 470, 290, 460, 190); u.text(W * .5f - 240, 306, "PLAYER OF THE GAME", GOLD, 1, 1); snprintf(b, sizeof b, "%s %s", p.first, p.last); u.fit(W * .5f - 240, 336, b, WHITE, 2, 1, 420); u.textf(W * .5f - 240, 380, GRAY, 1, 1, "%s   NUMBER %d", G.tm[mv]->name, p.num); u.textf(W * .5f - 240, 414, WHITE, 1, 1, "%d HITS   %d TALLIES   %d DIALS", l.contacts, l.tallies, l.dials); if (ms == 0) u.textf(W * .5f - 240, 442, WHITE, 1, 1, "%d LOCKS   %d ALLOWED", l.locks, l.allowed); else u.textf(W * .5f - 240, 442, WHITE, 1, 1, "%d SNARES", l.snares);
        M.panel(W * .5f + 10, 290, 460, 190); if (g_mode == MD_CAREER || g_post == 2) { const Line& me = G.st[G.focusSide & 1][G.focusSlot % 7]; u.text(W * .5f + 240, 306, "YOUR NIGHT", GOLD, 1, 1); u.textf(W * .5f + 240, 340, WHITE, 1, 1, "%d HITS   %d TALLIES   %d DIALS", me.contacts, me.tallies, me.dials); if (G.focusSlot == 0) u.textf(W * .5f + 240, 368, WHITE, 1, 1, "%d LOCKS   %d OUTS   %d ALLOWED", me.locks, me.outsGot, me.allowed); u.textf(W * .5f + 240, 402, GREEN, 2, 1, "+%d XP", g_postXp); u.textf(W * .5f + 240, 446, GRAY, 1, 1, "%d POINTS TO SPEND", Car.points); } else { int dl[2] = {}, hi[2] = {}, sn[2] = {}; for (int s = 0; s < 2; s++) for (int i = 0; i < 7; i++) { dl[s] += G.st[s][i].dials; hi[s] += G.st[s][i].contacts; sn[s] += G.st[s][i].snares; } const char* nm[3] = { "HITS", "DIALS", "SNARES" }; int* v[3] = { hi, dl, sn }; u.text(W * .5f + 130, 306, G.tm[0]->abbr, GOLD, 1.5f, 1); u.text(W * .5f + 350, 306, G.tm[1]->abbr, GOLD, 1.5f, 1); for (int i = 0; i < 3; i++) { u.textf(W * .5f + 130, 350 + i * 40.0f, WHITE, 1.5f, 1, "%d", v[i][0]); u.text(W * .5f + 240, 353 + i * 40.0f, nm[i], GRAY, 1, 1); u.textf(W * .5f + 350, 350 + i * 40.0f, WHITE, 1.5f, 1, "%d", v[i][1]); } }
        M.begin(g_post == 1 ? 2 : 1); if (M.row(0, W * .5f - 210, 520, 420, 50, "CONTINUE", 0, C(.10f, .42f, .20f, .95f)) == 1 || esc) { A.play(S_YES, .4f); toMenu(g_post == 2 ? PG_HUB : PG_MAIN); break; } if (g_post == 1 && M.row(1, W * .5f - 210, 582, 420, 46, "PLAY IT AGAIN") == 1) { A.play(S_YES, .4f); startExhibition(); } break; }
    default: break;
    }
}

// ---- playing: turns the mouse, keys and pad into commands for the match
static void playInput(float dt, float aspect) {
    Match& g = G; bool guest = g_mode == MD_ONLINE && N.role == 2; int me = S.mySide; bool focus = g_mode != MD_CAREER || g.focusMoment(); S.canStrike = g.off() == me && focus && (g_mode != MD_CAREER || g.strikerSlot() == g.focusSlot); S.canHurl = g.def() == me && focus && (g_mode != MD_CAREER || g.focusSlot == 0);
    bool click = g_mbHit[0] || g_hit[VK_SPACE]; static float swallow = 0; swallow -= dt;
    if (S.replayOn) { if (click || g_hit[VK_RETURN]) { S.replayOn = false; S.cut = true; } return; }
    if (g.phase == PH_INTRO) { if ((click || g_hit[VK_RETURN]) && !guest) g.phaseT = tmax(g.phaseT, 6.0f); return; }
    if (g.phase == PH_SWITCH && g_mode != MD_ONLINE && click) { g.phaseT = tmax(g.phaseT, 3.9f); return; }
    if (S.cardT < 1.75f && g.phase == PH_PREHURL) { if (click && S.cardT > .15f) S.cardT = 1.75f; return; }
    bool duel = g.phase == PH_PREHURL || g.phase == PH_HURL;
    if (duel) {
        if (g_padUsed) { float tx = g_padX * .62f, ty = .85f + g_padY * .62f; S.aimX = damp(S.aimX, -tx, 16, dt); S.aimY = damp(S.aimY, ty, 16, dt); } else Show::screenToFrame((g_cursor.x + .5f) / R.W * 2 - 1, (g_cursor.y + .5f) / R.H * 2 - 1, aspect, S.aimX, S.aimY);
        S.aimX = clampf(S.aimX, -1.1f, 1.1f); S.aimY = clampf(S.aimY, .05f, 2.0f);
    }
    if (S.canHurl && g.phase == PH_PREHURL && !g.hurlReady) {
        int nh = tmax(1, (int)g.hurler().nh); if (S.meter == 0) { for (int i = 0; i < nh; i++) if (g_hit['1' + i]) { S.pick = i; A.play(S_UI, .3f); } if (g_hit['Q'] || g_hit[VK_LEFT]) { S.pick = (S.pick + nh - 1) % nh; A.play(S_UI, .3f); } if (g_hit['R'] || g_hit[VK_RIGHT]) { S.pick = (S.pick + 1) % nh; A.play(S_UI, .3f); } }
        static float lockX = 0, lockY = 0; if (S.meter) { S.aimX = lockX; S.aimY = lockY; }
        if (S.meter == 0) { if (click) { S.meter = 1; S.meterV = 0; lockX = S.aimX; lockY = S.aimY; A.play(S_TICK, .4f); } }
        else if (S.meter == 1) { S.meterV += dt / .85f; if (click || S.meterV >= 1) { S.meterPow = clampf(S.meterV, .3f, 1); S.meterV = S.meterPow; S.meter = 2; A.play(S_TICK, .4f, 1.2f); } }
        else { S.meterV -= dt / .75f; if (click || S.meterV <= 0) { HurlCmd c; c.type = g.hurler().hurl[S.pick % nh]; c.tx = S.aimX; c.ty = S.aimY; c.power = S.meterPow; float e = (S.meterV - .15f) / .15f; c.acc = clampf(fabsf(e) < .18f ? 0 : e, -1, 1); A.play(S_TICK, .5f, c.acc == 0 ? 1.8f : .7f); if (guest) N.sendHurl(c); else g.hurlCommand(c); S.meter = 0; if (c.acc == 0) S.feedback("PERFECT RELEASE", "", GREEN); else if (fabsf(c.acc) > .7f) S.feedback("SHAKY RELEASE", "", RED); } }
    } else S.meter = 0;
    if (S.canStrike && g.phase == PH_HURL && g.ht > -.05f && !g.sw.has && !g.swingDone) {
        int kind = -1; if (click) kind = 0; if (g_mbHit[1] || g_hit['F']) kind = 1; if (g_hit['E'] || g_hit[VK_SHIFT]) kind = 2;
        if (kind >= 0) { Swing s; s.has = true; s.kind = kind; s.tp = g.ht; s.rx = S.aimX; s.ry = S.aimY; swallow = .45f; if (guest) { N.sendSwing(s); A.play(S_WHOOSH, .5f); } else g.swingCommand(s); }
    }
    if (S.canStrike && g.phase == PH_PLAY && swallow <= 0) { int c = 0; if (g_hit[VK_SPACE] || g_hit['W'] || g_hit[VK_UP]) c = 1; if (g_hit['S'] || g_hit[VK_DOWN] || g_hit[VK_BACK]) c = 2; if (c) { if (guest) N.sendRun(c); else g.runCommand(c); } }
}
static void pumpEvents(Match& g, bool show) { std::vector<MEv> ev; ev.swap(g.ev); for (size_t i = 0; i < ev.size(); i++) { if (g_mode == MD_ONLINE && N.role == 1) N.forward(ev[i]); if (show) S.onEvent(ev[i]); } }
static void simOverlay() { Ui u; u.v = &F.ui; u.s = R.H / 720.0f; u.W = R.W / u.s; u.rect(0, 0, u.W, Ui::H, C(.01f, .02f, .05f, .45f)); u.text(u.W * .5f, 210, "SIMULATING TO YOUR NEXT MOMENT", GOLD, 1.5f, 1); S.linescore(u, 260); }
static void playFrame(float dt, float aspect) {
    Match& g = G; bool paused = g_page != PG_NONE && g_mode != MD_ONLINE; bool guest = g_mode == MD_ONLINE && N.role == 2;
    if (g_mode == MD_ONLINE) { N.update(dt); if (N.role == 0 && g.phase != PH_OVER) { note(N.status); toMenu(PG_ONLINE); return; } }
    if (g_page == PG_NONE) { if (g_hit[VK_ESCAPE]) { go(PG_PAUSE); g_hit[VK_ESCAPE] = false; } else if (!g_simming) playInput(dt, aspect); }
    if (!paused) {
        if (guest) { N.guestAdvance(dt); std::vector<MEv> ev; ev.swap(N.in); for (size_t i = 0; i < ev.size(); i++) S.onEvent(ev[i]); }
        else {
            if (S.replayWant && g.phase == PH_DEAD && g.phaseT > 3.7f) S.startReplay();
            if (g_mode == MD_CAREER) { bool foc = g.focusMoment(); if (g.phase == PH_INTRO || g.phase == PH_OVER) foc = true; g.ctrl[g.focusSide] = foc ? C_HUMAN : C_BOT; bool was = g_simming; g_simming = !foc;
                if (g_simming) { g.headless = true; int o = g.off() * 100 + g.batter[g.off()] % 7 + g.outs * 10; for (int i = 0; i < 2600 && !g.focusMoment(); i++) g.step(SIM_DT); (void)o; g.ev.clear(); if (g.focusMoment()) { g.headless = false; g.ctrl[g.focusSide] = g.phase == PH_OVER ? C_BOT : C_HUMAN; g_simming = false; S.cut = true; S.replayWant = false; g_acc = 0; if (g.phase == PH_OVER) { MEv e = {}; e.type = E_GAMEOVER; e.a = (u8)(g.winner < 0 ? 2 : g.winner); S.onEvent(e); } else { S.cardT = 0; g.phaseT = 0; g.botThink += 1.7f; const Player& p = g.striker(); S.say(g.off() == g.focusSide ? "YOUR STAND, %s %s." : "YOU HAVE THE BALL. NOW STRIKING: %s %s.", p.first, p.last); } } } (void)was; }
            if (!g_simming && !S.replayOn) { g_acc += dt; int guard = 0; while (g_acc >= SIM_DT && guard++ < 40) { g_acc -= SIM_DT; g.step(SIM_DT); if (g_mode == MD_CAREER && !g.focusMoment() && g.phase != PH_INTRO) break; } pumpEvents(g, true); }
        }
    }
    if (g.phase == PH_OVER && g_page == PG_NONE) { static float ov = 0; ov = g.phaseT; bool skip = ov > 1.5f && (g_mbHit[0] || g_hit[VK_SPACE] || g_hit[VK_RETURN]); if (ov > 6.0f || skip) { if (g_mode == MD_CAREER) { careerRecord(true); g_post = 2; } else g_post = g_mode == MD_EXHIB ? 1 : 0; if (g_mode == MD_ONLINE && N.role == 2) N.leave(); g_mbHit[0] = false; g_hit[VK_SPACE] = g_hit[VK_RETURN] = false; go(PG_POST); } }
    S.frame(paused ? 0.0001f : dt, aspect, false); Ui u; u.v = &F.ui; u.s = R.H / 720.0f; u.W = R.W / u.s; if (g_simming) simOverlay(); else if (g_page == PG_NONE) S.hud(u, true);
}
static void cursor() { if (g_page == PG_NONE) return; Ui u; u.v = &F.ui; u.s = R.H / 720.0f; u.W = R.W / u.s; if (g_padUsed) return; float x = g_mx, y = g_my; for (int k = 0; k < 2; k++) { Col c = k ? AMBER : INK; float o = k ? 0.f : 2.f; float X[4] = { x - o, x + 17 + o * 2, x + 8, x + 1 - o }, Y[4] = { y - o * 1.5f, y + 14 + o, y + 15 + o, y + 23 + o * 2 }; Col cc[4] = { c, c, c, c }; u.q4(X, Y, cc); } }

#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; int argc = __argc; char** argv = __argv; auto arg = [&](const char* n) { for (int i = 1; i < argc; i++) if (!strcmp(argv[i], n)) return i; return 0; }; auto val = [&](const char* n, const char* d) { int i = arg(n); return i && i + 1 < argc ? (const char*)argv[i + 1] : d; };
    char lp[MAX_PATH + 64]; const char* lg = val("--log", "sportsball.log"); if (strchr(lg, ':')) snprintf(lp, sizeof lp, "%s", lg); else snprintf(lp, sizeof lp, "%s%s", g_dir, lg); g_log = fopen(lp, "w"); g_quiet = arg("--quiet") != 0; snprintf(g_cfgPath, sizeof g_cfgPath, "%ssportsball.cfg", g_dir); snprintf(g_savPath, sizeof g_savPath, "%ssportsball_career.sav", g_dir);
    WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); g_font.build(); makeLeague(League, 20260u); if (arg("--check") || arg("--selftest")) { int r = arg("--check") ? runChecks() : selfTest(atoi(val("--selftest", "1"))); WSACleanup(); if (g_log) fclose(g_log); return r; }
    const char* tour = val("--tour", 0); if (!tour) loadCfg(); else cfg.fullscreen = 0; int ww = 1280, wh = 720; sscanf(val("--size", "1280x720"), "%dx%d", &ww, &wh); if (arg("--windowed")) cfg.fullscreen = 0;
    typedef BOOL(WINAPI* DpiFn)(HANDLE); DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4); timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = 0; wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "dialball"; RegisterClassExA(&wc); RECT r = { 0, 0, ww, wh }; DWORD st = tour ? WS_POPUP : WS_OVERLAPPEDWINDOW; AdjustWindowRect(&r, st, FALSE);
    g_wnd = CreateWindowExA(tour ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "dialball", "DIALBALL '27", st, tour ? -6000 : 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); ShowWindow(g_wnd, tour ? SW_SHOWNOACTIVATE : SW_SHOW); if (cfg.fullscreen) setFullscreen(true);
    R.init(g_wnd, hi, arg("--validate") != 0, cfg.vsync != 0 && !tour); if (!tour && !arg("--mute")) A.init(cfg.volume / 100.0f); else { A.ok = false; } A.music = cfg.music / 100.0f; S.init(&F, &R, &A); g_haveCar = !tour && Car.load(g_savPath); CarNew = Car;
    Demo.start(&League[6], &League[4], C_BOT, C_BOT, 9, 1, (u32)GetTickCount(), false); Demo.phaseT = 6; toMenu(PG_MAIN);
    if (tour) { runTour(atoi(tour)); LOG("gpu %.2f ms, validation errors %d", R.gpuMs, g_validationErrors); R.shutdown(); DestroyWindow(g_wnd); WSACleanup(); LOG("tour done"); if (g_log) fclose(g_log); return g_validationErrors ? 2 : 0; }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double acc = 0; int accN = 0;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typedN = 0; g_mouseMoved = false; MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); }
        pollPad(g_page == PG_NONE); if (g_resized) { g_resized = false; R.dirty = true; } QueryPerformanceCounter(&t1); double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart; t0 = t1; acc += el; accN++; if (acc > .5) { g_fps = (float)(accN / acc); acc = 0; accN = 0; } float dt = clampf((float)el, .0001f, .1f);
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); } if (g_hit[VK_F3]) g_stats = !g_stats; if (g_hit[VK_F12]) { static int sn; snprintf(R.shotPath, sizeof R.shotPath, "%sdialball_%u_%d.png", g_dir, (u32)GetTickCount(), sn++); }
        tick(dt); keepPointer(g_wnd, g_page == PG_NONE); R.draw(F); if (IsIconic(g_wnd)) Sleep(15);
    }
    saveCfg(); N.leave(); A.shutdown(); R.shutdown(); DestroyWindow(g_wnd); WSACleanup(); timeEndPeriod(1); LOG("clean exit"); if (g_log) fclose(g_log); return 0;
}
