// MULTIPLAYER64 - a party of last-man-standing rounds: MURK, POTARK and SKIIBAL. Nine stars wins.
// Win32 + Vulkan + winsock + waveOut. No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include "scene.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "MULTIPLAYER64", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings (yours, never sent anywhere)
struct Config { float sens; int fov, volume, skill, fullscreen, vsync, lines, palette, scopeSide, toggleScope; char name[16], ip[64]; int pDepth, pGrad, pDither, pCell, pContrast, pBright, pPoster, ropeGap, fogStart, fogPct, jitter, palPull; };
static Config cfg = { 1.0f, 60, 80, 1, 1, 1, 270, 0, 0, 0, "", "127.0.0.1", 0, 0, 0, 1, 100, 0, 16, 5, 0, 100, 1, 50 };
static const char* GRAD_NAME[9] = { "off", "ember", "frost", "toxic", "sepia", "four greens", "dusk", "blood", "mono" };
static const char* DITHER_NAME[8] = { "off", "bayer 2x2", "bayer 4x4", "bayer 8x8", "white noise", "gradient noise", "halftone", "lines" };
static char g_dir[MAX_PATH];
static void cfgPath(char* o, const char* f) { snprintf(o, MAX_PATH, "%s%s", g_dir, f); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p, "multiplayer64.cfg"); char u[64] = "player"; DWORD n = sizeof u; GetUserNameA(u, &n); snprintf(cfg.name, sizeof cfg.name, "%.15s", u); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(fov) I(volume) I(skill) I(fullscreen) I(vsync) I(lines) I(palette) I(scopeSide) I(toggleScope) I(pDepth) I(pGrad) I(pDither) I(pCell) I(pContrast) I(pBright) I(pPoster) I(ropeGap) I(fogStart) I(fogPct) I(jitter) I(palPull)
        if (!strcmp(k, "sens")) cfg.sens = (float)atof(v); if (!strcmp(k, "name")) snprintf(cfg.name, 16, "%.15s", v); if (!strcmp(k, "ip")) snprintf(cfg.ip, 64, "%.63s", v); }
#undef I
    fclose(f); cfg.sens = clampf(cfg.sens, .05f, 10); cfg.fov = (int)clampf((float)cfg.fov, 45, 100); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.skill = (int)clampf((float)cfg.skill, 0, 2); cfg.palette = (int)clampf((float)cfg.palette, 0, 2); if (cfg.lines != 270 && cfg.lines != 540) cfg.lines = 360;
    cfg.pDepth &= 1; cfg.pGrad = (int)clampf((float)cfg.pGrad, 0, 8); cfg.pDither = (int)clampf((float)cfg.pDither, 0, 7); cfg.pCell = (int)clampf((float)cfg.pCell, 1, 8); cfg.pContrast = (int)clampf((float)cfg.pContrast, 50, 250); cfg.pBright = (int)clampf((float)cfg.pBright, -40, 40); cfg.pPoster = (int)clampf((float)cfg.pPoster, 0, 16); if (cfg.pPoster == 1) cfg.pPoster = 0; cfg.ropeGap = (int)clampf((float)cfg.ropeGap, 5, 300);
    cfg.fogStart = (int)clampf((float)cfg.fogStart, 0, 60); cfg.fogPct = (int)clampf((float)cfg.fogPct, 30, 400); cfg.jitter = (int)clampf((float)cfg.jitter, 0, 4); cfg.palPull = (int)clampf((float)cfg.palPull, 0, 100);
}
static void saveCfg() { char p[MAX_PATH]; cfgPath(p, "multiplayer64.cfg"); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "name %s\nip %s\nsens %.2f\nfov %d\nvolume %d\nskill %d\nfullscreen %d\nvsync %d\nlines %d\npalette %d\nscopeSide %d\ntoggleScope %d\npDepth %d\npGrad %d\npDither %d\npCell %d\npContrast %d\npBright %d\npPoster %d\nropeGap %d\nfogStart %d\nfogPct %d\njitter %d\npalPull %d\n",
    cfg.name[0] ? cfg.name : "player", cfg.ip, cfg.sens, cfg.fov, cfg.volume, cfg.skill, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.palette, cfg.scopeSide, cfg.toggleScope, cfg.pDepth, cfg.pGrad, cfg.pDither, cfg.pCell, cfg.pContrast, cfg.pBright, cfg.pPoster, cfg.ropeGap, cfg.fogStart, cfg.fogPct, cfg.jitter, cfg.palPull); fclose(f); }

// the debug panel's numbers live in their own file, keyed by group and name
static void tuneKey(int i, char* o) { snprintf(o, 64, "%s.%s", GROUP_NAME[P[i].grp], P[i].name); for (char* c = o; *c; c++) if (*c == ' ' || *c == ':' || *c == '(' || *c == ')') *c = '_'; }
static const int TUNE_VER = 13;   // bumped when the defaults change, so an old file doesn't keep the old pace
static void loadTune() { char p[MAX_PATH]; cfgPath(p, "multiplayer64_tune.cfg"); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[96]; float v; bool ok = false; while (fgets(l, sizeof l, f)) if (sscanf(l, "%95s %f", k, &v) == 2) { if (!strcmp(k, "tunever")) { ok = (int)v == TUNE_VER; continue; } if (!ok) continue; static const char* OLD[10][2] = { { "POPLOT.", "POP-A-LOT." }, { "PANOPTIK.", "HITBOX." }, { "HOTBOX.", "HITBOX." }, { "PARTY.pool__poplot", "PARTY.pool__pop-a-lot" }, { "PARTY.pool__panoptik", "PARTY.pool__hitbox" }, { "PARTY.pool__hotbox", "PARTY.pool__hitbox" }, { "POTARK.", "INFINIGIB." }, { "SKIIBAL.", "SLOPE." }, { "PARTY.pool__potark", "PARTY.pool__infinigib" }, { "PARTY.pool__skiibal", "PARTY.pool__slope" } }; /* files saved before these games were renamed */ for (auto& o : OLD) { size_t n = strlen(o[0]); if (!strncmp(k, o[0], n)) { char t[96]; snprintf(t, 96, "%s%.60s", o[1], k + n); strcpy(k, t); break; } } for (int i = 0; i < T_COUNT; i++) { char key[64]; tuneKey(i, key); if (!strcmp(key, k)) P[i].v = clampf(v, P[i].mn, P[i].mx); } } fclose(f); }
static void saveTune() { char p[MAX_PATH]; cfgPath(p, "multiplayer64_tune.cfg"); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "tunever %d\n", TUNE_VER); for (int i = 0; i < T_COUNT; i++) { char key[64]; tuneKey(i, key); fprintf(f, "%s %g\n", key, P[i].v); } fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_captured, g_quit, g_resized; static float g_mx, g_my; static int g_wheel; static char g_typed[32]; static int g_typedN; static POINT g_cursor;
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; g_mx = g_my = 0; }
static void capture(bool on) {
    if (on == g_captured) { if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); } return; } g_captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); while (ShowCursor(FALSE) >= 0) {} } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } g_mx = g_my = 0;
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; else if (k == VK_LEFT || k == VK_RIGHT || k == VK_BACK || k == VK_UP || k == VK_DOWN) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127 && g_typedN < 31) g_typed[g_typedN++] = (char)wp; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
        if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) { static int lx = -1, ly; float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f; if (lx >= 0) { g_mx += (r.data.mouse.lLastX - lx) * sx; g_my += (r.data.mouse.lLastY - ly) * sy; } lx = r.data.mouse.lLastX; ly = r.data.mouse.lLastY; } else { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } } break; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 759 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
}

// ------------------------------------------------------------------ the rest of the program
static Renderer R; static Game G; static Audio A; static FrameDesc F; static Scene S;
static bool g_menu = true, g_stats, g_panel; static int g_page, g_sel, g_edit = -1, g_stance, g_pgrp = 0, g_psel = 0, g_spec = -1;
static float g_yaw, g_pitch, g_zoomT = 6, g_zoom = 6, g_scopeF, g_bobT, g_bobA, g_lagY, g_lagP, g_black = 1, g_fps, g_menuT; static int g_weapon; static bool g_scopeOn, g_wasAlive;
static const float ZOOMS[4] = { 3, 6, 10, 16 }; static int g_zoomI = 1;
static int k_() { g_uiK = R.H >= 700 ? 2 : 1; g_uiScale = tmax(1, R.scale); return g_uiK; }

static int g_test = MODE_COUNT - 1;
static bool g_specFps = true; static float g_orbY = 0, g_orbP = -.3f;   // spectating: through their eyes (default), or a camera you swing round them
static const float DEATHCAM = 2.6f;                                      // seconds of the moshed death cam before spectating kicks in
// The datamosh only smears what the camera moves past, and the body has landed by the first keyframe reset (0.5 s). So the head keeps
// lolling over for the rest of the death cam: x roll, y yaw, z pitch (radians), t seconds since it took over. Always turning about some axis
static vec3 deathLoll(float t) { t = tmax(0.0f, t); float in = t * t / (t + .15f); return V(in * .55f + .10f * sinf(t * 2.9f), .42f * sinf(t * 2.3f), .20f * sinf(t * 3.7f)); }
static int g_cls = 0;   // ctf: the class you picked in the menu
static void newGame(bool host, int force = -1, bool ctf = false) { G.ctf = ctf; G.ctfCls = g_cls; if (ctf) { host = false; force = MODE_MURK; } G.forceMode = force; u32 s = (u32)GetTickCount() * 2654435761u ^ 0x5bd1e995u; if (!s) s = 1; g_rng ^= s; snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "player"); G.nbots = ctf ? MAXP - 1 : (int)T(T_BOTS_PER_ROUND); G.skill = cfg.skill; G.startLocal(host, s); g_menu = false; g_black = 1; }

static void updateMenu() {
    enum { RESUME, SOLO, HOST, JOIN, OPTIONS, LEAVE, QUIT, TEST, CTF }; Ui u = { &F.ui, R.W, R.H }; int k = k_(); float W = (float)R.W, H = (float)R.H, x = floorf(W * .075f), y; POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale }; static POINT lastC; bool moved = c.x != lastC.x || c.y != lastC.y; lastC = c;
    if (G.active) { Ui un = { &g_under, R.W, R.H }; un.rect(0, 0, W, H, C(0, 0, 0, .55f)); }
    u.text(x, floorf(H * .13f), "MULTIPLAYER64", BONE, 6 * k); u.rect(x, floorf(H * .13f) + 48 * k, (float)Ui::width("MULTIPLAYER64", 6 * k), (float)k, fade(AMBER, .8f)); u.text(x, floorf(H * .13f) + 55 * k, "every round a new game. last one standing takes a star.", ASH, k); y = floorf(H * .40f);
    char it[16][96]; int id[16], n = 0; auto add = [&](int i, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(it[n], 96, f, a); va_end(a); id[n++] = i; }; static const char* SK[3] = { "dull", "wary", "cruel" }; static const char* PX[3] = { "coarse", "normal", "fine" }; int px = cfg.lines == 270 ? 0 : cfg.lines == 540 ? 2 : 1; const char* cur = ((int)(g_menuT * 2) & 1) ? "_" : " ";
    auto adjustable = [](int s) { return (s > 100 && s < 110) || (s > 200 && s < 208) || s == 209 || (s >= 211 && s <= 214); };
    if (g_page == 0) { if (G.active) add(RESUME, "back to it"); else { add(SOLO, "play with bots"); add(TEST, "level select  < %s >", MODE_NAME[g_test]); add(CTF, "capture the flag  < %s >", CLASS_NAME[g_cls]); add(HOST, "host a game"); add(JOIN, "join  %s%s", cfg.ip, g_edit == JOIN ? cur : ""); } add(OPTIONS, "settings"); if (G.active) add(LEAVE, "leave the party"); add(QUIT, "quit"); }
    else if (g_page == 1) { add(100, "name          %s%s", cfg.name, g_edit == 100 ? cur : ""); add(101, "mouse speed   < %.2f >", cfg.sens); add(102, "field of view < %d >", cfg.fov); add(103, "volume        < %d >", cfg.volume); add(104, "bots          < %d >", (int)T(T_BOTS_PER_ROUND)); add(105, "bot temper    < %s >", SK[cfg.skill]); add(106, "pixels        < %s >", PX[px]); add(107, "fullscreen    < %s >", cfg.fullscreen ? "yes" : "no"); add(108, "vsync         < %s >", cfg.vsync ? "on" : "off"); add(109, "scope button  < %s >", cfg.toggleScope ? "toggle" : "hold"); add(111, "visuals ..."); add(110, "done"); }
    else { add(201, "depth view    < %s >", cfg.pDepth ? "on" : "off"); add(202, "gradient map  < %s >", GRAD_NAME[cfg.pGrad]); add(203, "dither        < %s >", DITHER_NAME[cfg.pDither]); add(204, "cell size     < %d >", cfg.pCell); add(205, "contrast      < %.2f >", cfg.pContrast / 100.0f); add(206, "brightness    < %+.2f >", cfg.pBright / 100.0f); if (cfg.pPoster) add(207, "posterize     < %d levels >", cfg.pPoster); else add(207, "posterize     < off >");
        add(211, "fog starts at < %d m >", cfg.fogStart); add(212, "fog distance  < %d %% >", cfg.fogPct); if (cfg.jitter) add(213, "vertex jitter < %d px >", cfg.jitter); else add(213, "vertex jitter < off >"); add(214, "palette pull  < %d %% >", cfg.palPull); add(209, "rope beads    < every %d cm >", cfg.ropeGap); add(208, "reset all"); add(210, "back"); }
    if (g_sel >= n) g_sel = 0; int go = 0, lr = 0; float lh = 14.0f * k;
    for (int i = 0; i < n; i++) if (c.x >= x - 8 && c.x < x + 230 * k && c.y >= y + i * lh - 3 && c.y < y + i * lh + lh - 3) { if (moved && g_edit < 0 && g_sel != i) { g_sel = i; A.ui(S_UI, .12f); } if (g_mbHit[0]) { g_sel = i; if (g_edit >= 0) g_edit = -1; go = 1; if ((g_page >= 1 && adjustable(id[i])) || (g_page == 0 && id[i] == TEST && c.x >= x + 6 * 13 * k) || (g_page == 0 && id[i] == CTF && c.x >= x + 6 * 17 * k)) { go = 0; lr = c.x < x + 6 * (id[i] == CTF ? 21 : 17) * k ? -1 : 1; } } if (g_mbHit[1] && g_page >= 1) lr = -1; }
    if (g_edit >= 0) {
        char* t = g_edit == JOIN ? cfg.ip : cfg.name; size_t mx = g_edit == JOIN ? 40 : 15; for (int i = 0; i < g_typedN; i++) { size_t l = strlen(t); if (l < mx && (g_edit == 100 || g_typed[i] != ' ')) { t[l] = g_typed[i]; t[l + 1] = 0; } } if (g_hit[VK_BACK] && t[0]) t[strlen(t) - 1] = 0;
        if (g_hit['V'] && g_key[VK_CONTROL] && OpenClipboard(g_wnd)) { HANDLE h = GetClipboardData(CF_TEXT); const char* s = h ? (const char*)GlobalLock(h) : 0; if (s) { size_t l = 0; for (; s[l] && l < mx && s[l] > 32 && s[l] < 127; l++) t[l] = s[l]; t[l] = 0; GlobalUnlock(h); } CloseClipboard(); }
        if (g_hit[VK_ESCAPE]) g_edit = -1; else if (g_hit[VK_RETURN]) { bool j = g_edit == JOIN; g_edit = -1; saveCfg(); if (j) { snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "player"); G.startJoin(cfg.ip); } }
    } else {
        if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_UI, .12f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_UI, .12f); } if (g_hit[VK_LEFT] || g_hit['A']) lr = -1; if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) go = 1;
        if (g_hit[VK_ESCAPE]) { if (g_page) { g_page = 0; g_sel = 0; saveCfg(); } else if (G.active) g_menu = false; else if (G.connecting) G.leave(); } int s = id[g_sel]; if (go || lr) A.ui(S_UI, .25f, 1.4f);
        if (go) { if (s == RESUME) g_menu = false; if (s == SOLO) newGame(false); if (s == HOST) newGame(true); if (s == JOIN || s == 100) { g_edit = s; g_typedN = 0; } if (s == OPTIONS) { g_page = 1; g_sel = 0; } if (s == LEAVE) { G.leave(); g_sel = 0; } if (s == QUIT) g_quit = true; if (s == 110) { g_page = 0; g_sel = 0; saveCfg(); } if (s == 111) { g_page = 2; g_sel = 0; } if (s == 210) { g_page = 1; g_sel = 10; saveCfg(); }
            if (s == TEST && g_page == 0) newGame(false, g_test);
            if (s == CTF && g_page == 0) newGame(false, MODE_MURK, true);
            if (s == 208) { cfg.pDepth = cfg.pGrad = cfg.pDither = cfg.pBright = 0; cfg.pPoster = 16; cfg.pCell = 1; cfg.pContrast = 100; cfg.fogStart = 0; cfg.fogPct = 100; cfg.jitter = 1; cfg.ropeGap = 5; cfg.palPull = 50; saveCfg(); } if (adjustable(s)) lr = 1; }
        if (lr && g_page == 2) { if (s == 201) cfg.pDepth ^= 1; if (s == 202) cfg.pGrad = (cfg.pGrad + lr + 9) % 9; if (s == 203) cfg.pDither = (cfg.pDither + lr + 8) % 8; if (s == 204) cfg.pCell = (cfg.pCell + lr + 7) % 8 + 1; if (s == 205) cfg.pContrast = (int)clampf(cfg.pContrast + lr * 10.0f, 50, 250); if (s == 206) cfg.pBright = (int)clampf(cfg.pBright + lr * 5.0f, -40, 40); if (s == 207) { int v = cfg.pPoster ? cfg.pPoster : 1; v += lr; if (v > 16) v = 1; if (v < 1) v = 16; cfg.pPoster = v == 1 ? 0 : v; } if (s == 209) cfg.ropeGap = (int)clampf(cfg.ropeGap + lr * (cfg.ropeGap < 50 ? 5.0f : 25.0f), 5, 300);
            if (s == 211) cfg.fogStart = (int)clampf(cfg.fogStart + lr * 2.0f, 0, 60); if (s == 212) cfg.fogPct = (int)clampf(cfg.fogPct + lr * 10.0f, 30, 400); if (s == 213) cfg.jitter = (cfg.jitter + lr + 5) % 5; if (s == 214) cfg.palPull = (int)clampf(cfg.palPull + lr * 10.0f, 0, 100); lr = 0; }
        if (lr && g_page == 0) { if (s == TEST) g_test = (g_test + lr + MODE_COUNT) % MODE_COUNT; if (s == CTF) g_cls = (g_cls + lr + CL_COUNT) % CL_COUNT; lr = 0; }
        if (lr) { if (s == 101) cfg.sens = clampf(cfg.sens + lr * .05f, .05f, 10); if (s == 102) cfg.fov = (int)clampf(cfg.fov + lr * 5.0f, 45, 100); if (s == 103) cfg.volume = (int)clampf(cfg.volume + lr * 5.0f, 0, 100); if (s == 104) { P[T_BOTS_PER_ROUND].v = clampf(T(T_BOTS_PER_ROUND) + lr, 0, MAXP - 1); saveTune(); } if (s == 105) { cfg.skill = (cfg.skill + lr + 3) % 3; G.skill = cfg.skill; } if (s == 106) { static const int L[3] = { 270, 360, 540 }; cfg.lines = L[(px + lr + 3) % 3]; R.targetLines = cfg.lines; R.dirty = true; } if (s == 107) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 108) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } if (s == 109) cfg.toggleScope ^= 1; }
    }
    A.volume = cfg.volume / 100.0f; if (g_sel >= n) g_sel = 0;
    for (int i = 0; i < n; i++) { bool on = i == g_sel; Ui::mount(x - 8 * k, y + i * lh, 3.0f * k, 7.0f * k); if (on) u.rect(x - 8 * k, y + i * lh + 1, 3.0f * k, 5.0f * k, AMBER); u.text(x, y + i * lh, it[i], on ? BONE : ASH, k); }
    if (g_page == 0) { float yy = H - 50 * k; u.text(x, yy, "free for all, no respawns. anything that hurts you kills you. 9 stars wins the match.", fade(ASH, .8f), k); u.text(x, yy + 10 * k, "tab scores   f1 debug panel   f11 window   esc menu", fade(ASH, .8f), k); }
    if (G.statusT > 0) u.text(x, y + n * lh + 22 * k, G.status, AMBER, k);
}

// ------------------------------------------------------------------ debug panel (F1)
static void panel() {
    if (!g_panel) return; Ui u = { &F.ui, R.W, R.H }; int k = k_(); bool client = G.role == R_CLIENT;
    int ids[T_COUNT], n = 0; for (int i = 0; i < T_COUNT; i++) if (P[i].grp == g_pgrp) ids[n++] = i; if (g_psel >= n) g_psel = n - 1; if (g_psel < 0) g_psel = 0;
    if (g_hit[VK_UP]) g_psel = (g_psel + n - 1) % n; if (g_hit[VK_DOWN]) g_psel = (g_psel + 1) % n;
    if (g_hit[VK_OEM_4] || g_hit[VK_PRIOR]) { g_pgrp = (g_pgrp + G_COUNT - 1) % G_COUNT; g_psel = 0; } if (g_hit[VK_OEM_6] || g_hit[VK_NEXT]) { g_pgrp = (g_pgrp + 1) % G_COUNT; g_psel = 0; }
    bool changed = false; if (n > 0) { Param& p = P[ids[g_psel]]; bool locked = client && p.net; int lr = (g_hit[VK_RIGHT] ? 1 : 0) - (g_hit[VK_LEFT] ? 1 : 0);
        if (lr && !locked) { float st = p.step * (g_key[VK_SHIFT] ? 10.0f : g_key[VK_CONTROL] ? .1f : 1.0f); p.v = clampf(p.v + lr * st, p.mn, p.mx); if (p.mx - p.mn <= 1.001f && p.step >= 1) p.v = roundf(p.v); changed = true; }
        if (g_hit[VK_BACK] && !locked) { p.v = p.def; changed = true; } }
    if (g_hit[VK_F3]) { for (int i = 0; i < T_COUNT; i++) if (!(client && P[i].net)) P[i].v = P[i].def; changed = true; G.say("debug: everything back to default"); }
    if (changed) saveTune();
    float w = 236.0f * k, lh = 10.0f * k, x = R.W - w - 10 * k, y = 10.0f * k, h = (n + 5) * lh + 8 * k; Col Y = C(1, .85f, .2f, 1);
    { float gx = 0, room = w - 10 * k; for (int g = 0; g < G_COUNT; g++) { float gw = (float)Ui::width(GROUP_NAME[g], k) + (g == g_pgrp ? 2 * Ui::width("[", k) : 0); if (gx > 0 && gx + gw > room) { gx = 0; h += lh; } gx += gw + 6 * k; } }   // as tall as the row of pages needs
    u.screen(x, y, w, h);
    float tx = x + 6 * k, ty = y + 5 * k; u.text(tx, ty, "DEBUG  F1 hide  F3 reset all", Y, k); ty += lh;
    { float gx = tx; for (int g = 0; g < G_COUNT; g++) { char b[24]; snprintf(b, 24, g == g_pgrp ? "[%s]" : "%s", GROUP_NAME[g]); if (gx > tx && gx + Ui::width(b, k) > x + w - 4 * k) { gx = tx; ty += lh; } u.text(gx, ty, b, g == g_pgrp ? BONE : fade(ASH, .7f), k); gx += Ui::width(b, k) + 6 * k; } } ty += lh + 2 * k;
    for (int j = 0; j < n; j++) { const Param& p = P[ids[j]]; bool on = j == g_psel, locked = client && p.net; char v[32]; snprintf(v, 32, p.fmt, p.v); Col c = locked ? fade(ASH, .6f) : on ? Y : BONE; if (on) u.rect(x + 2 * k, ty - k, w - 4 * k, lh, fade(AMBER, .14f));
        u.text(tx, ty, p.name, c, k); u.textf(x + w - 6 * k, ty, p.v != p.def ? C(.5f, 1, .6f, 1) : c, k, 2, "%s%s", locked ? "(host) " : "", v); ty += lh; }
    u.text(tx, ty + 2 * k, "up/dn pick  lt/rt adjust  [ ] page", fade(ASH, .8f), k); u.text(tx, ty + 2 * k + lh, "shift x10  ctrl x0.1  bksp reset", fade(ASH, .8f), k);
}

// ------------------------------------------------------------------ HUD
static void board(Ui& u, int k, float y) {   // the stars
    int o[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (G.pl[i].used) o[n++] = i; for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (G.pl[o[j]].stars > G.pl[o[i]].stars || (G.pl[o[j]].stars == G.pl[o[i]].stars && G.pl[o[j]].rkills > G.pl[o[i]].rkills)) { int t = o[i]; o[i] = o[j]; o[j] = t; }
    int need = (int)T(T_STARS); float sq = 6.0f * k, w = 120.0f * k + tmin(need, 15) * sq + 40 * k, x = floorf(u.W * .5f - w / 2);
    u.screen(x - 8 * k, y - 8 * k, w + 16 * k, (n * 11 + 26) * (float)k); u.textf(x, y, ASH, k, 0, "%d stars wins", need); bool lot = G.mode == MODE_LOT; u.textf(x + w, y, ASH, k, 2, lot ? "points this round" : "kills this round"); y += 14 * k;
    for (int i = 0; i < n; i++) { const Player& p = G.pl[o[i]]; Col c = o[i] == G.me ? AMBER : p.alive ? BONE : fade(ASH, .8f); u.text(x, y, p.name, c, k); if (p.bot) u.text(x + 84 * k, y, "bot", fade(ASH, .6f), k);
        if (need <= 15) for (int s = 0; s < need; s++) u.rect(x + 110 * k + s * sq, y + k, sq - 2 * k, sq - 2 * k, s < p.stars ? AMBER : fade(ASH, .25f)); else u.textf(x + 110 * k, y, C(1, .8f, .2f, 1), k, 0, "%d", p.stars);
        u.textf(x + w, y, c, k, 2, "%d", lot ? p.pts : p.rkills); y += 11 * k; }
}

static const char* HOWTO[MODE_COUNT][2] = {
    { "wasd move  shift ski  space jump  c crouch  z prone  e grapple", "left fire  right scope  wheel zoom  r reload  1 2 q weapon" },
    { "mouse steer  wasd thrust  space / ctrl up and down  q e roll", "left rail gun  right zoom  shift boost. the cube loops on every side" },
    { "mouse aim  a d carve  w tuck  s brake  hold space to wind up a jump", "left fire the rocket launcher (hold to keep firing). trees and rocks are lethal" },
    { "wasd move  space jump, hold it in the air for the jetpack  left fire the grenade launcher", "grenades go off on whatever they touch. the blast throws you. don't touch the lava" },
    { "wasd move  shift run  space jump (again in the air)  left swing the bat", "knock them off the train. the ground is doing 80 km/h. crates are steps" },
    { "wasd move  shift run  space jump  hold left to fire the smg  r reload", "pop balloons: white 1, red 5, teal 10, the gold one 50. a bullet goes through as many as it meets" },
    { "wasd move  shift run  space jump  left throw a frisbee", "they go round the moon forever: jump over them. get hit on your way up and you're in orbit" },
    { "wasd move  shift run  space dash (in the air too)  left punch  hold right to block", "the glove has to come back before you can punch or block again. knock them into the acid" },
    { "wasd move  shift run  space jump  c crouch. don't get hit", "red comes straight at you, orange leads you, blue freezes its aim before it fires" },
    { "wasd move  shift run  c crouch  left fire  right aim  r reload", "every shot lights up the room, and you in it. running can be heard" },
    { "wasd move  shift run  space jump  e grapple, space reels you in  left fire the rocket launcher", "hook a branch before the void has you. your own rockets only throw you" },
    { "wasd move  shift run  space jump. first to the middle takes the star", "every slice is the same. fall and you start again. an edge you nearly reach pulls you up" },
};

// The TV station's lettering for the match intro: the same character generator the post shader uses for READY? and FIGHT!
// (post.frag, glyphAt): a 5x7 matrix doubled to 10x14 with its diagonals filled in, capitals only, drawn half a dot bold.
// Every half-row slides sideways with the tape's timebase, so the letters wobble and tear like the station's do.
static bool cgDot(int ch, int x, int y) { ch -= 32; return ch >= 0 && ch < 95 && x >= 0 && x < 5 && y >= 0 && y < 7 && (FONT[ch][x] >> y & 1); }
static bool cgHalf(int ch, int hx, int hy) {
    if (hx < 0 || hx > 9) return false; int x = hx >> 1, y = hy >> 1; if (cgDot(ch, x, y)) return true;
    int dx = hx & 1 ? 1 : -1, dy = hy & 1 ? 1 : -1; return cgDot(ch, x + dx, y) && cgDot(ch, x, y + dy) && !cgDot(ch, x + dx, y + dy);
}
struct TapeText {
    Ui& u; float W, H, e, gl; int fr;   // e: seconds in, gl: glitch 0..1, fr: which 30th of a second
    static float snap(float x) { return floorf(x * g_uiScale + .5f) / g_uiScale; }
    static float dot(float x) { return tmax(1.0f, floorf(x * g_uiScale + .5f)) / g_uiScale; }   // a half-dot is always a whole number of real pixels, so strokes stay even
    static float hs(int a, int b) { return (hash2(a, b, 57) & 0xffff) / 65535.0f; }
    static float width(const char* s, float hw) { return strlen(s) * 12 * hw - hw; }
    float off(float y) const {   // how far this line of the picture has slipped sideways
        float v = clampf(y / H, 0, 1), q = floorf(v * 240) * .09f + e * 40, i = floorf(q), k = q - i; k = k * k * (3 - 2 * k); int seg = (int)(v * 240 / 9);
        float o = (lerpf(hs((int)i, 1), hs((int)i + 1, 1), k) - .5f) * .0035f + expf(-v * 16) * (.006f + .10f * gl) * sinf(e * 5 + v * 9);
        if (hs(seg, fr * 2 + 1) > 1 - gl * .75f) o += (hs(seg, fr * 2) - .5f) * .5f * gl; return o * W;
    }
    void bar(float x, float y, float w, float h, Col c) const { u.rect(snap(x + off(y)), y, w, h, c); }
    // style 0: plain ink   1: a hard drop shadow   2: the same in solid black (WARNING, as FIGHT! has)
    void text(float x, float y, const char* s, Col c, float hw, float hh, int style) const {
        y = snap(y); float o[14]; for (int r = 0; r < 14; r++) o[r] = off(y + r * hh);
        for (int pass = 0; pass < 3; pass++) { if (pass < 2 && !style) continue;
            for (int n = 0; s[n]; n++) { int ch = (u8)s[n]; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch == ' ') continue;
                for (int r = 0; r < 14; r++) for (int i = 0; i < 11;) { auto on = [&](int q) { return cgHalf(ch, q, r) || cgHalf(ch, q - 1, r); }; if (!on(i)) { i++; continue; }
                    int j = i; while (j < 11 && on(j)) j++; float rx = snap(x + o[r] + n * 12 * hw) + i * hw, ry = y + r * hh, rw = (j - i) * hw; i = j;
                    if (pass == 0) { u.rect(rx + 2 * hw, ry + 1.5f * hh, rw, hh, C(0, 0, 0, style == 2 ? 1.0f : .75f)); }
                    else if (pass == 1) { u.rect(rx + hw, ry, rw + 2 * hw, hh, C(1, .25f, .45f, .22f)); u.rect(rx - 2 * hw, ry, rw + hw, hh, C(.25f, .8f, 1, .18f)); }   /* the colour comes off the tape late and smeared */
                    else u.rect(rx, ry, rw, hh, c); } } }
    }
};
// The TV station between games: snow, colour bars with READY? flashing to three pips, a blue slate with FIGHT! on the long tone,
// then the channel drops out into the game. All of it is drawn by the post shader (tvSet); this fills in what it shows right now.
// Returns the beat: 0 snow, 1..3 a pip, 4 the tone, 5 the drop-out
static int tvStation(float* tv) {
    float S = tmax(.1f, T(T_STATIC)), s = clampf((S - G.rT) / S, 0, 1); const float A = .13f, B = .61f, E = .94f, P = (B - A) / 3;
    int beat = s < A ? 0 : s < B ? 1 + tmin(2, (int)((s - A) / P)) : s < E ? 4 : 5; float in = beat >= 1 && beat <= 3 ? (s - A) / P - (beat - 1) : 0;
    auto hit = [&](float at, float len) { float d = (s - at) * S; return d < 0 ? 0.0f : tmax(0.0f, 1 - d / len); };   // a glitch that settles after each cut, in real seconds
    float gl = tmax(hit(A, .22f), hit(B, .26f)); gl = tmax(gl, .30f * hit(A + P * 1.7f, .10f)); gl = tmax(gl, smooth(E - .05f, E, s));
    tv[0] = beat == 0 || beat == 5 ? 0.0f : beat < 4 ? 1.0f : 2.0f; tv[1] = gl; tv[2] = beat < 4 ? (in < .72f ? 1.0f : 0.0f) : 1.0f; tv[3] = (float)(tmax(0, G.roundNo) * 97 + 12) + S - G.rT; return beat;
}

// The start of a match: the blue warning screen off the front of an old rental tape. A white plate with the game's
// tall condensed letters and a starred badge on the left, WARNING in big type, and the small print typing itself out,
// naming every player in their colour. Chroma ghosting, a soft wobble, tracking noise and head-switching hash at the bottom.
static void vhsIntro(Ui& u, float e, float D) {
    Ui::drop();   // the tape fills the screen: nothing asked for before it shows on top
    float W = (float)u.W, H = (float)u.H; int k = k_(); D = tmax(D, .5f); int fr = (int)(e * 30); struct LcdOff { bool& f; LcdOff(bool& x) : f(x) { f = false; } ~LcdOff() { f = true; } } lcdOff(u.lcd);   /* the tape keeps its own blue and white: no amber, no LCD glow */
    u32 tj = hash2(fr / 2, 4, 4); float jx = (tj % 17 == 0) ? (float)((int)(tj >> 8) % 5 - 2) * k : 0;   // now and then the picture jumps sideways
    // the station's blue slate (the one behind FIGHT!), with a slow breathing in the brightness like a worn tape
    { float br = .95f + .05f * sinf(e * 5.3f) * sinf(e * 1.7f); for (int b = 0; b < 48; b++) { float y0 = floorf(H * b / 48), y1 = floorf(H * (b + 1) / 48), q = b / 47.0f;
        u.rect(0, y0, W, y1 - y0, C(lerpf(.05f, .02f, q) * br, lerpf(.10f, .03f, q) * br, lerpf(.78f, .42f, q) * br, 1)); } }
    // it glitches as the tape starts and again just before it cuts to the station
    TapeText tt = { u, W, H, e, clampf(tmax(1 - e / .28f, smooth(D - .22f, D, e)), 0, 1), fr };
    // the plate: white, slightly off, with M64 in tall condensed blue letters and a round badge under it
    float bx = floorf(W * .08f + jx), by = floorf(H * .19f), bw = floorf(W * .25f), bh = floorf(H * .60f), ln = tmax(1.0f, floorf(H / 135));
    for (float y = by - 2 * k; y < by + bh + 2 * k; y += ln) { float h = tmin(ln, by + bh + 2 * k - y); tt.bar(bx - 2 * k, y, bw + 4 * k, h, C(.8f, .85f, 1, .35f)); if (y >= by && y < by + bh) tt.bar(bx, y, bw, tmin(h, by + bh - y), C(.93f, .93f, .97f, 1)); }
    { float hw = TapeText::dot(bw * .84f / 35), hh = TapeText::dot(tmin(hw * 3.2f, bh * .48f / 14)); tt.text(bx + (bw - TapeText::width("M64", hw)) / 2, by + bh * .07f, "M64", C(.08f, .1f, .62f, 1), hw, hh, 0);
      // the badge: a blue ring of little stars round a white disc with a red-white-blue shield
      float R = floorf(tmin(bw * .3f, bh * .19f)), ccx = floorf(bx + bw / 2), ccy = floorf(by + bh * .76f);
      for (float y = -R; y <= R; y += 1) { float hw = floorf(sqrtf(tmax(0.0f, R * R - y * y))); tt.bar(ccx - hw, ccy + y, hw * 2, 1, C(.12f, .14f, .7f, 1)); float hi = floorf(sqrtf(tmax(0.0f, R * R * .5f - y * y))); if (hi > 0) tt.bar(ccx - hi,ccy + y, hi * 2, 1, C(.95f, .95f, .98f, 1)); }
      for (int s = 0; s < 16; s++) { float a = s * PI / 8 + e * .2f, rr = R * .85f; tt.bar(floorf(ccx + cosf(a) * rr) - k, floorf(ccy + sinf(a) * rr) - k, 2.0f * k, 2.0f * k, C(1, .9f, .4f, 1)); }
      float sw = floorf(R * .5f), sh = floorf(R * .55f); for (float y = 0; y < sh; y++) { float hw = floorf(sw / 2 * (y < sh * .55f ? 1 : 1 - (y - sh * .55f) / (sh * .45f))); for (float x = -hw; x < hw; x += 1) { bool top = y < sh * .3f; Col c = top ? C(.12f, .14f, .7f, 1) : (((int)(x + 100) / tmax(1, k * 2)) % 2 ? C(.85f, .12f, .15f, 1) : C(1, 1, 1, 1)); tt.bar(ccx + x,ccy - sh * .45f + y, 1, 1, c); } } }
    // WARNING
    float tx = floorf(W * .38f), tw = floorf(W * .92f) - tx, wh = TapeText::dot(tmin(tw * .66f / 83, H * .0065f)), wv = TapeText::dot(wh * 1.47f);   // FIGHT!'s yellow, shadow and proportions
    tt.text(tx + jx + (tw - TapeText::width("WARNING", wh)) / 2, by, "WARNING", C(1, .93f, .25f, 1), wh, wv, 2);
    // the small print, typed: pieces of text in colours, wrapped into the column, revealed a character at a time
    struct Seg { char s[64]; Col c; }; Seg segs[64]; int ns = 0; Col WH = C(.96f, .96f, 1, 1);
    auto add = [&](const char* s, Col c) { if (ns < 64) { snprintf(segs[ns].s, 64, "%s", s); segs[ns].c = c; ns++; } };
    int ids[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (G.pl[i].used) ids[n++] = i;
    add("Federal arena law provides severe penalties for the unauthorized survival of the following persons:", WH);
    for (int q = 0; q < n; q++) { int i = ids[q]; vec3 pc = playerCol(i); char b[64]; snprintf(b, 64, "%s%s", G.pl[i].name, q + 1 < n ? "," : "."); add(b, C(pc.x * .6f + .4f, pc.y * .6f + .4f, pc.z * .6f + .4f, 1)); }
    add("\n", WH);
    { char b[64]; snprintf(b, 64, "Any hit kills. The first to %d stars", (int)T(T_STARS)); add(b, WH); } add("takes the tape. (Title 64, Section 8.)", WH);
    // wrap into lines of (segment, word) pieces
    float th = TapeText::dot(tmin(tw / 480, H * .0021f)), tv = TapeText::dot(th * 1.4f), y0 = floorf(by + 14 * wv + H * .045f);   // about 40 letters to a line, tall like the station's captions
    struct Pc { int seg; char w[64]; float x, y; }; static Pc pcs[256]; int np = 0; float cxp = 0, cyp = 0;   // y counts lines
    for (int s = 0; s < ns; s++) { if (segs[s].s[0] == '\n') { cxp = 0; cyp += 1.6f; continue; } const char* p = segs[s].s;
        while (*p && np < 256) { while (*p == ' ') p++; if (!*p) break; int l = 0; while (p[l] && p[l] != ' ' && l < 63) l++; Pc& c = pcs[np]; memcpy(c.w, p, l); c.w[l] = 0; c.seg = s; float ww = l * 12 * th;
            if (cxp > 0 && cxp + ww > tw) { cxp = 0; cyp += 1; } c.x = cxp; c.y = cyp; cxp += ww + 12 * th; np++; p += l; } }
    float lh = clampf((H * .84f - y0) / (cyp + 1), 15.5f * tv, 19 * tv);   // a long list of names closes the lines up a bit
    // typing speed: everything typed by 85% of the intro, starting after WARNING lands
    int total = 0; for (int q = 0; q < np; q++) total += (int)strlen(pcs[q].w) + 1; float ts = D * .12f, te = D * .85f; int shown = (int)(clampf((e - ts) / (te - ts), 0, 1) * total);
    static int lastShown = 0; if (shown < lastShown) lastShown = 0; if (shown > lastShown && (shown / 3) != (lastShown / 3)) A.ui(S_UI, .12f, 2.2f + .3f * ((shown * 7) % 5) / 5.0f); lastShown = shown;   // the clack of the type
    int left = shown; float curX = tx, curY = y0;
    for (int q = 0; q < np && left > 0; q++) { int L = (int)strlen(pcs[q].w), m = tmin(L, left); char b[64]; memcpy(b, pcs[q].w, m); b[m] = 0; left -= L + 1;
        float x = tx + pcs[q].x, y = y0 + pcs[q].y * lh; tt.text(x + jx, y, b, segs[pcs[q].seg].c, th, tv, 1); curX = x + m * 12 * th; curY = y; }
    if (fmodf(e * 3, 1) < .55f || shown < total) for (int r = 0; r < 14; r++) tt.bar(curX + jx, TapeText::snap(curY) + r * tv, 10 * th, tv, C(1, 1, 1, .9f));   // the block cursor
    // the tape: soft scanlines, a rolling band of tracking noise, head-switching hash along the bottom, the deck's display
    for (float y = 0; y < H; y += 2) u.rect(0, y, W, 1, C(0, 0, .1f, .16f));
    { float by2 = fmodf(e * H * .22f, H + 80 * k) - 40 * k; for (int s = 0; s < 30; s++) { u32 h = hash2(s, fr, 11); float yy = by2 + (h % 1000) / 1000.0f * 14 * k, xx = (float)((h >> 10) % (u32)W), ww = 8.0f + ((h >> 20) % 60) * k; u.rect(xx, floorf(yy), ww, (float)k, C(1, 1, 1, .25f + .3f * ((h >> 3) & 1))); } u.rect(0, floorf(by2), W, 10.0f * k, C(1, 1, 1, .04f)); }
    { float hb = 8.0f * k; for (float y = H - hb; y < H; y += k) { u32 h = hash2((int)y, fr, 21); float off = (float)((int)(h % 40) - 10) * k; u.rect(off, y, W, (float)k, C(.05f, .05f, .2f, 1)); for (int s = 0; s < 5; s++) { u32 g = hash2(s, (int)y + fr * 7, 22); u.rect((float)(g % (u32)W), y, 10.0f + (g >> 12) % 70, (float)k, C(.95f, .95f, 1, .7f)); } } }
    {   // the deck's own display, in the same places the station has it, so the tape runs straight on into READY?
        float d = TapeText::dot(H * .00375f), y = floorf(H * .09f), x = floorf(H * .11f); Col w = C(1, 1, 1, 1); tt.text(x, y, "PLAY", w, d, d, 1);
        for (int p = 0; p < 2; p++) for (int r = 0; r < 14; r++) { float tw_ = (7 - fabsf(r - 6.5f)) / .7f * d; tt.bar(x + 52 * d + (p ? 0 : 2 * d), y + r * d + (p ? 0 : 2 * d), tw_, d, p ? w : C(0, 0, 0, .75f)); }
        tt.text(W - H * .11f - TapeText::width("CH 64", d), y, "CH 64", w, d, d, 1);
        int s = (int)tmax(0.0f, tmax(0, G.roundNo) * 97 + 12 - D + e); char b[24]; snprintf(b, 24, "SP %d:%02d:%02d", s / 3600 % 10, s / 60 % 60, s % 60); tt.text(W - H * .11f - TapeText::width(b, d), H * .86f, b, w, d, d, 1); }
    for (int b = 0; b < 12; b++) { float w = W * .012f, h = H * .014f; Col c = C(0, 0, 0, .035f); u.rect(0, 0, w * (b + 1), H, c); u.rect(W - w * (b + 1), 0, w * (b + 1), H, c); u.rect(0, 0, W, h * (b + 1), c); u.rect(0, H - h * (b + 1), W, h * (b + 1), c); }   // darker toward the edges of the tube
}

// CTF: a green outline round each teammate, drawn over everything so it shows through hills and walls.
// The body is posed, its parts projected to the screen as fat lines, rasterized into a small mask, and the cells just outside the mask are the outline
static void ctfOutlines(Ui& u, int k, float W, float H) {
    const ViewDesc& v = F.view[0]; float cx = W * .5f, cy = H * .5f; int myTeam = G.my().team; Col GR = C(.3f, 1, .35f, .9f);
    static unsigned char mask[200 * 200];
    for (int j = 0; j < MAXP; j++) {
        const Player& q = G.pl[j]; if (j == G.me || !q.used || !q.alive || q.team != myTeam) continue;
        vec3 rel0 = vrel(q.pos, v.cam); if (len(rel0) < 1.0f || dot(rel0 + V(0, .9f, 0), v.f) < .3f) continue;   /* the one you're watching through, or behind you */
        Pose o; poseSoldier(G.world, q, 0, o); vec3 A[16], B[16]; float R[16]; int n = 0;
        for (int i = 0; i < o.n && n < 15; i++) { const Xf& x = o.part[i]; int m = o.mesh[i];
            if (m == M_TORSO) { A[n] = x.t; B[n] = x.t + x.y * .46f; R[n++] = .19f; }
            else if (m == M_HEAD) { A[n] = x.t + V(0, .06f, 0); B[n] = x.t + V(0, .16f, 0); R[n++] = .13f; }
            else if (m == M_PELVIS) { A[n] = x.t - x.x * .1f; B[n] = x.t + x.x * .1f; R[n++] = .14f; }
            else if (m == M_THIGH || m == M_SHIN) { A[n] = x.t; B[n] = x.t - x.y * (m == M_THIGH ? .43f : .44f); R[n++] = .085f; }
            else if (m == M_UARM || m == M_LARM) { A[n] = x.t; B[n] = x.t - x.y * (m == M_UARM ? .28f : .30f); R[n++] = .06f; } }
        float ax[16], ay[16], bx[16], by[16], ar[16], br[16], x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; bool ok = true;
        for (int s = 0; s < n && ok; s++) for (int e = 0; e < 2; e++) {
            vec3 r = vrel(e ? B[s] : A[s], v.cam); float z = dot(r, v.f); if (z < .2f) { ok = false; break; }
            float sx = cx + dot(r, v.r) / (z * v.tx) * cx, sy = cy - dot(r, v.u) / (z * v.ty) * cy, sr = R[s] / (z * v.ty) * cy;
            if (e) { bx[s] = sx; by[s] = sy; br[s] = sr; } else { ax[s] = sx; ay[s] = sy; ar[s] = sr; }
            x0 = tmin(x0, sx - sr); x1 = tmax(x1, sx + sr); y0 = tmin(y0, sy - sr); y1 = tmax(y1, sy + sr); }
        if (!ok || !n || x1 < 0 || y1 < 0 || x0 > W || y0 > H) continue;
        float cs = (float)tmax(1, k); while ((x1 - x0) / cs > 190 || (y1 - y0) / cs > 190) cs *= 2;
        x0 -= cs * 2; y0 -= cs * 2; int gw = (int)((x1 - x0) / cs) + 4, gh = (int)((y1 - y0) / cs) + 4; if (gw > 200) gw = 200; if (gh > 200) gh = 200;
        memset(mask, 0, (size_t)gw * gh);
        for (int gy = 0; gy < gh; gy++) for (int gx = 0; gx < gw; gx++) {
            float px = x0 + (gx + .5f) * cs, py = y0 + (gy + .5f) * cs;
            for (int s = 0; s < n; s++) { float dx = bx[s] - ax[s], dy = by[s] - ay[s], L2 = dx * dx + dy * dy, t = L2 > 1e-4f ? clampf(((px - ax[s]) * dx + (py - ay[s]) * dy) / L2, 0, 1) : 0;
                float ex = px - (ax[s] + dx * t), ey = py - (ay[s] + dy * t), rr = tmax(ar[s] + (br[s] - ar[s]) * t, cs * .5f); if (ex * ex + ey * ey <= rr * rr) { mask[gy * gw + gx] = 1; break; } } }
        for (int gy = 0; gy < gh; gy++) { int run = -1;
            for (int gx = 0; gx <= gw; gx++) {
                bool edge = false; if (gx < gw && !mask[gy * gw + gx]) { edge = (gx > 0 && mask[gy * gw + gx - 1]) || (gx + 1 < gw && mask[gy * gw + gx + 1]) || (gy > 0 && mask[(gy - 1) * gw + gx]) || (gy + 1 < gh && mask[(gy + 1) * gw + gx]); }
                if (edge && run < 0) run = gx; else if (!edge && run >= 0) { u.rect(floorf(x0 + run * cs), floorf(y0 + gy * cs), (gx - run) * cs, cs, GR); run = -1; } } }
    }
}
// CTF loadout (N): an old one-colour display panel. Class tabs, a blurb, stat bars, and the soldier on a turntable,
// drawn on the CPU from the game's own meshes as flat-shaded triangles, back to front
static bool g_loadout = false; static int g_ldSel = 0; static float g_ldYaw, g_ldPitch; static int g_ldWeapon;
static void ctfLoadoutPanel(Ui& u, int k, float W, float H) {
    static MeshBuilder* mb = 0; if (!mb) { mb = new MeshBuilder(); mb->build(); } AmberTube tube(u.amber);
    static const char* DESC[CL_COUNT][3] = {
        { "Long range marksman. Hitscan through the scope.", "Cold on thermal, no glowing eyes.", "No grapple, no skis: pick your spot." },
        { "Fast flanker with grapple and skis.", "Lightning grenades strike a second after impact.", "Lightning charges you: 30 u/s for 10 s." },
        { "All-rounder. Full-auto MP5 and impact frags.", "Jetpack: hold space in the air.", "It refills once you're back on the ground." },
        { "Slow, heavy, 200 hp. Rockets and a rail gun.", "Space leaps you high and far.", "Land on someone and they're flattened." } };
    static const char* WPNS[CL_COUNT][3] = { { "sniper rifle   100", "throwing knives 80", "-" }, { "revolver       100", "lightning nade x2  666", "grapple + skis" }, { "mp5             20", "frag nade x3   200", "jetpack" }, { "rockets        200", "rail gun       150", "crushing leap" } };
    static const float ST[CL_COUNT][5] = { { .40f, .55f, .80f, 1.0f, .15f }, { .40f, 1.0f, .60f, .50f, 1.0f }, { .50f, .65f, .45f, .45f, .80f }, { 1.0f, .30f, 1.0f, .70f, .60f } };
    static const char* STN[5] = { "HEALTH", "SPEED", "DAMAGE", "RANGE", "MOBILITY" };
    Col PH = C(.35f, 1, .45f, 1), DIM = C(.12f, .40f, .16f, 1), BG = C(.01f, .05f, .02f, .92f);
    float pw = floorf(tmin(W * .9f, 410.0f * k)), ph = floorf(tmin(H * .8f, 206.0f * k)), x0 = floorf((W - pw) / 2), y0 = floorf((H - ph) / 2), t = g_menuT;
    (void)BG; u.screen(x0, y0, pw, ph);
    u.textf(x0 + 6 * k, y0 + 4 * k, PH, 2 * k, 0, "LOADOUT"); u.textf(x0 + pw - 6 * k, y0 + 5 * k, fmodf(t, 1.0f) < .6f ? PH : DIM, k, 2, "TERMINAL 64 - CLASS SELECT");
    float ty = y0 + 23 * k, tw = floorf((pw - 12 * k) / CL_COUNT);   // the class tabs
    for (int c = 0; c < CL_COUNT; c++) { float tx = x0 + 6 * k + c * tw; bool on = c == g_ldSel; u.rect(tx + k, ty, tw - 2 * k, 11.0f * k, on ? C(.10f, .30f, .13f, 1) : C(.03f, .08f, .04f, 1)); if (on) u.rect(tx + k, ty + 10 * k, tw - 2 * k, (float)k, PH); u.textf(tx + tw / 2, ty + 2 * k, on ? PH : DIM, k, 1, "%d %s", c + 1, CLASS_NAME[c]); }
    float vx = x0 + 6 * k, vy = ty + 15 * k, vw = floorf(pw * .34f), vh = y0 + ph - 18 * k - vy;   // the turntable viewport
    u.rect(vx, vy, vw, vh, C(0, .02f, .01f, 1)); u.rect(vx, vy, vw, (float)k, DIM); u.rect(vx, vy + vh - k, vw, (float)k, DIM); u.rect(vx, vy, (float)k, vh, DIM); u.rect(vx + vw - k, vy, (float)k, vh, DIM);
    {   Player q = G.my(); q.pos = V(0, 0, 0); q.vel = V(0, 0, 0); q.yaw = t * .9f; q.pitch = 0; q.stanceF = 0; q.skiing = false; q.grounded = false; q.hooked = false; q.phase = 0; q.kickAnim = 0; q.reloadT = 0; q.switchT = 0; q.boltT = 0; q.airF = q.landF = 0; q.leanV = V(0, 0, 0); q.weapon = CL_PRIM[g_ldSel]; q.alive = true;
        Pose o; poseSoldier(G.world, q, 0, o);
        float cxv = vx + vw / 2, cyv = vy + vh * .52f, s = vh / 2.35f, ct = cosf(.22f), st = sinf(.22f), D = 7; vec3 L = norm(V(-.5f, .8f, .6f));
        for (int r = 0; r < 24; r++) { float a = r * PI / 12 + t * .9f; float px = cosf(a) * .55f, pz = sinf(a) * .55f; float y1 = -.95f * ct - pz * st, z1 = -.95f * st + pz * ct, f = D / (D - z1); u.rect(floorf(cxv + px * s * f), floorf(cyv - y1 * s * f), (float)k, (float)k, DIM); }   // the turntable ring
        struct T3 { float x[3], y[3], z; Col c; }; static std::vector<T3> tris; tris.clear(); Col tc = G.my().team ? C(1, .35f, .3f, 1) : PH;
        for (int i = 0; i < o.n; i++) { const MeshRange& R_ = mb->range[o.mesh[i]]; const Xf& X = o.part[i];
            for (u32 v = R_.first; v + 2 < R_.first + R_.count; v += 3) { T3 tr; float zs = 0; const Vtx& v0 = mb->v[v]; vec3 n = norm(rot(X, V(v0.n[0], v0.n[1], v0.n[2]))); float nz = n.y * st + n.z * ct; if (nz < -.02f) continue;
                for (int j = 0; j < 3; j++) { const Vtx& vv = mb->v[v + j]; vec3 p = mul(X, V(vv.p[0], vv.p[1], vv.p[2])); float y = p.y - .95f, y1 = y * ct - p.z * st, z1 = y * st + p.z * ct, f = D / (D - z1); tr.x[j] = cxv + p.x * s * f; tr.y[j] = cyv - y1 * s * f; zs += z1; }
                float lum = .18f + .82f * tmax(0.0f, dot(n, L)); lum = floorf(lum * 5) / 5; bool lens = v0.n[3] == 127; tr.c = lens ? (G.my().team ? C(1, .2f, .1f, 1) : C(.6f, 1, .6f, 1)) : C(tc.r * (.12f + lum), tc.g * (.12f + lum), tc.b * (.12f + lum), 1); tr.z = zs; tris.push_back(tr); } }
        std::sort(tris.begin(), tris.end(), [](const T3& a, const T3& b) { return a.z < b.z; });
        for (const T3& tr : tris) u.tri(tr.x[0], tr.y[0], tr.x[1], tr.y[1], tr.x[2], tr.y[2], tr.c);
        for (float sy = vy + k; sy < vy + vh - k; sy += 2.0f * k) u.rect(vx + k, sy, vw - 2 * k, (float)k * .5f + .5f, C(0, 0, 0, .28f));   // scanlines
        float bar = vy + fmodf(t * .35f, 1.0f) * vh; u.rect(vx + k, floorf(bar), vw - 2 * k, (float)k, C(.35f, 1, .45f, .18f));   // the refresh bar rolling down
        u.textf(vx + 4 * k, vy + 3 * k, DIM, k, 0, "ROT %03d", (int)fmodf(t * .9f * 180 / PI, 360.0f)); u.textf(vx + vw - 4 * k, vy + vh - 9 * k, DIM, k, 2, "%.0f HP", (float)CL_HP[g_ldSel]); }
    float rx = vx + vw + 8 * k, ry = vy, rw = x0 + pw - 6 * k - rx;   // the read-out
    u.textf(rx, ry, PH, 2 * k, 0, "%s", CLASS_NAME[g_ldSel]); ry += 19 * k;
    for (int l = 0; l < 3; l++) { u.textf(rx, ry, C(.55f, .9f, .6f, 1), k, 0, "%s", DESC[g_ldSel][l]); ry += 10 * k; } ry += 3 * k;
    for (int sI = 0; sI < 5; sI++) { u.textf(rx, ry, DIM, k, 0, "%s", STN[sI]); float bx = rx + 46 * k, bw = (rw - 46 * k) / 10; int lit = (int)ceilf(ST[g_ldSel][sI] * 10 - .01f);
        for (int b = 0; b < 10; b++) u.rect(floorf(bx + b * bw), ry + k, floorf(bw - k), 5.0f * k, b < lit ? PH : C(.05f, .16f, .07f, 1)); ry += 10 * k; } ry += 3 * k;
    u.textf(rx, ry, DIM, k, 0, "ARMAMENT"); ry += 10 * k; for (int l = 0; l < 3; l++) { u.textf(rx + 4 * k, ry, PH, k, 0, "> %s", WPNS[g_ldSel][l]); ry += 10 * k; }
    u.textf(x0 + 6 * k, y0 + ph - 11 * k, DIM, k, 0, "1-4 / arrows select    click / enter deploy    N close");
    int cur = G.ctfWant >= 0 ? G.ctfWant : G.my().cls; u.textf(x0 + pw - 6 * k, y0 + ph - 11 * k, PH, k, 2, "NEXT LIFE: %s", CLASS_NAME[cur]);
}
// CTF: the score, both flags, your health and kit, and a marker on whatever you should be doing
static void ctfHud(Ui& u, const Player& p, int k, float W, float H, bool alive) {
    float cx = floorf(W / 2), cy = floorf(H / 2); ctfOutlines(u, k, W, H); Col GR = C(.3f, 1, .35f, 1), RD = C(1, .3f, .25f, 1); static const char* TN[2] = { "green", "red" };
    (void)TN; { float y = 6.0f * k; u.textf(cx - 4 * k, y, GR, 2 * k, 2, "%d", G.caps[0]); u.textf(cx + 4 * k, y, RD, 2 * k, 0, "%d", G.caps[1]); }
    if (!alive || G.rstate != RS_PLAY) return;
    int kind; vec3 g = G.ctfObjective(G.me, kind);
    {   // the marker: a diamond over the goal, pinned to the edge of the screen when it's off it
        const ViewDesc& v = F.view[0]; vec3 at = g; if (kind == 0 || kind == 1) { float c = WORLD * .5f; at.y = G.world.height(c, c) + 3.6f - (p.pos.y + eyeHeight(p.stanceF)); } else at.y += 2.2f - eyeHeight(p.stanceF);
        float z = dot(at, v.f), dist = sqrtf(g.x * g.x + g.z * g.z); float sx = dot(at, v.r) / (tmax(fabsf(z), .05f) * v.tx), sy = dot(at, v.u) / (tmax(fabsf(z), .05f) * v.ty); bool off = z < .05f || fabsf(sx) > .94f || fabsf(sy) > .9f;
        if (z < .05f) { sx = -sx; sy = -sy; if (fabsf(sx) < 1e-3f && fabsf(sy) < 1e-3f) sy = -1; } if (off) { float m = tmax(fabsf(sx) / .94f, fabsf(sy) / .9f); sx /= m; sy /= m; }
        int tc = kind == 1 || kind == 2 || kind == 5 ? p.team : 1 - p.team; Col c = tc ? RD : GR, dk = C(0, 0, 0, .8f); float px = floorf(cx + sx * cx), py = floorf(cy - sy * cy), s = (float)(5 * k);
        for (int t = 0; t <= (int)s; t++) { float hw = (float)t; u.rect(px - hw - 1, py - s + t - 1, hw * 2 + 3, 1, dk); u.rect(px - hw, py - s + t, hw * 2 + 1, 1, c); u.rect(px - hw, py + s - t, hw * 2 + 1, 1, c); }
        (void)dist;
    }
    {   // health and kit, bottom left: bars and a number, no words
        float x = 14.0f * k, y = H - 40 * k, bw = 90.0f * k, hp = clampf(p.hp / tmax(1.0f, p.maxHp), 0, 1); Col hc = hp > .5f ? BONE : hp > .25f ? AMBER : LAMP; Ui::mount(x, y - k, bw, 20.0f * k);
        u.bar(x, y, bw, 5.0f * k, 18, hp > .25f || fmodf(g_menuT, .4f) < .25f ? hp : 0, hc); /* the last quarter blinks */ u.textf(x + bw + 5 * k, y - 1 * k, hc, k, 0, "%.0f", tmax(0.0f, p.hp)); y += 7 * k;
        if (p.cls == CL_SCOUT || p.cls == CL_SOLDIER) { for (int g2 = 0; g2 < p.grens; g2++) u.seg(x + g2 * 6.0f * k, y, 4.0f * k, 4.0f * k, true); y += 7 * k; }
        if (p.cls == CL_SOLDIER) u.bar(x, y, bw, 2.0f * k, 30, p.fuel, p.groundT > .45f || p.fuel >= 1 ? BONE : ASH);
        if (p.cls == CL_TANK) { u.bar(x, y, bw, 2.0f * k, 30, 1 - p.jetCd / 4, p.jetCd <= 0 ? BONE : ASH); float rl = clampf(1 - p.railT / WPN[W_RAIL].interval, 0, 1); if (rl < 1) { u.rect(cx - 12 * k, cy + 12 * k, 24.0f * k, 1.0f * k, fade(ASH, .3f)); u.rect(cx - 12 * k, cy + 12 * k, 24 * k * rl, 1.0f * k, BONE); } }
        if (p.chargeT > 0) { u.bar(x, y + 4 * k, bw, 2.0f * k, 30, p.chargeT / 10, fmodf(g_menuT, .3f) < .15f ? BONE : ASH); }
    }
}
static void hud(const Player& p, float scopeTan, bool spectating) {
    Ui u = { &F.ui, R.W, R.H }; int k = k_(); float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2), cy = floorf(H / 2); int md = G.mode;
    if (F.mosh > 1.5f) return;   // the TV station between games has the whole screen, READY? and FIGHT! included (post.frag)
    if (TB(T_BOT_ICONS) && G.active && G.rstate != RS_LOBBY) {   // debug: a marker on every live bot, pinned to the screen edge when it's off screen or behind you
        const ViewDesc& v = F.view[0]; vec3 keep = g_copyOff; g_copyOff = V(0, 0, 0); u.bare = true;
        for (int i = 0; i < MAXP; i++) { const Player& q = G.pl[i]; if (!q.used || !q.bot || !q.alive || i == G.me) continue;
            vec3 r = vrel(q.pos + (G.mode == MODE_POTARK ? V(0, 0, 0) : G.mode == MODE_MOON ? q.upV * 1.2f : V(0, 2.1f, 0)), v.cam); float z = dot(r, v.f), dist = len(r);
            float sx = dot(r, v.r) / (tmax(fabsf(z), .05f) * v.tx), sy = dot(r, v.u) / (tmax(fabsf(z), .05f) * v.ty); bool off = z < .05f || fabsf(sx) > .94f || fabsf(sy) > .9f;
            if (z < .05f) { sx = -sx; sy = -sy; if (fabsf(sx) < 1e-3f && fabsf(sy) < 1e-3f) sy = -1; }
            if (off) { float m = tmax(fabsf(sx) / .94f, fabsf(sy) / .9f); sx /= m; sy /= m; }
            float px = floorf(cx + sx * cx), py = floorf(cy - sy * cy), s = (float)(4 * k); vec3 pc = playerCol(i); Col c = C(pc.x, pc.y, pc.z, 1), dk = C(0, 0, 0, .8f);
            for (int t = 0; t <= (int)s; t++) { float hw = (float)t; u.rect(px - hw - 1, py - s + t - 1, hw * 2 + 3, 1, dk); u.rect(px - hw, py - s + t, hw * 2 + 1, 1, c); u.rect(px - hw, py + s - t, hw * 2 + 1, 1, c); }   // a diamond
            u.textf(px, py + s + 3 * k, off ? fade(c, .8f) : c, k, 1, "%s %.0fm", q.name, dist);
        }
        g_copyOff = keep; u.bare = false;
    }
    if (G.rstate == RS_LOBBY) {
        float y = floorf(H * .22f); u.textf(cx, y, BONE, 3 * k, 1, "LOBBY"); y += 34 * k;
        if (G.role == R_HOST) u.textf(cx, y, ASH, k, 1, "hosting on UDP port %d. friends join with your address", NET_PORT); else if (G.role == R_CLIENT) u.textf(cx, y, ASH, k, 1, "connected. waiting for the host to start"); y += 16 * k;
        for (int i = 0; i < MAXP; i++) if (G.pl[i].used) { u.textf(cx, y, i == G.me ? AMBER : BONE, k, 1, "%s%s", G.pl[i].name, G.pl[i].bot ? "  (bot)" : ""); y += 11 * k; }
        if (G.role != R_CLIENT) u.textf(cx, y + 12 * k, fmodf(g_menuT, 1) < .6f ? AMBER : fade(AMBER, .4f), 2 * k, 1, "press ENTER to start");
        if (G.statusT > 0) u.textf(cx, H - 40 * k, fade(AMBER, tmin(1.0f, G.statusT)), k, 1, "%s", G.status); return;
    }
    if (p.alive && !spectating && G.rstate != RS_INTRO) {
        if (md == MODE_POTARK) {
            float r = 9.0f * k; Col c = C(.6f, .95f, 1, .85f); for (int a = 0; a < 24; a++) { float t = a * 2 * PI / 24; u.rect(floorf(cx + cosf(t) * r), floorf(cy + sinf(t) * r), 1, 1, c); } u.rect(cx, cy, 1, 1, c);
            float rl = clampf(1 - p.railT / tmax(.02f, G.railReload()), 0, 1), bw = 50.0f * k; u.rect(cx - bw / 2, cy + 16 * k, bw, 2.0f * k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 16 * k, bw * rl, 2.0f * k, rl >= 1 ? C(.6f, .95f, 1, 1) : BONE);
            float bl = clampf(1 - p.boostCd / tmax(.05f, T(T_P_BOOSTCD)), 0, 1); u.rect(cx - bw / 2, cy + 20 * k, bw, (float)k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 20 * k, bw * bl, (float)k, bl >= 1 ? AMBER : fade(AMBER, .5f));
            u.textf(cx, H - 22 * k, fade(ASH, .8f), k, 1, "%.0f m/s   %.0f fps", len(p.vel), g_fps);
        } else {
            if (F.scope) {   // reticle: holdover ticks from the same ballistics the bullets use
                float sx = floorf(F.scopeX), sy = floorf(F.scopeY), Rr = (float)R.SR, f = Rr / scopeTan; Col c = cfg.palette == 0 ? C(.62f, .95f, .90f, .85f) : cfg.palette == 1 ? C(1, .25f, .15f, .9f) : C(.75f, .05f, .03f, .9f); u.rect(sx - Rr * .92f, sy, Rr * .92f - 5, 1, fade(c, .6f)); u.rect(sx + 6, sy, Rr * .92f - 6, 1, fade(c, .6f)); u.rect(sx, sy - Rr * .92f, 1, Rr * .92f - 5, fade(c, .35f)); u.rect(sx, sy, 1, 1, c); float ly = -99;
                for (int d = 100; d <= 350 && false; d += 50) {   /* no holdover ticks: through the scope the rifle is hitscan with no drop */ float yy = floorf(sy + tanf(G.bal.dropAt(W_RIFLE, (float)d) - G.bal.zero) * f + .5f); if (yy > sy + Rr * .88f) break; if (d == 100 || yy < sy + 3) continue; float w = tmax(1.0f, floorf(.25f / d * f + .5f)); u.rect(sx - w, yy, w * 2 + 1, 1, c); if (d % 100 == 0 && yy - ly >= 8 * k) { u.textf(sx + tmax(w + 5, 14.0f * k), yy - 3 * k, fade(c, .8f), k, 0, "%d", d); ly = yy; } }
                (void)ly;   /* nothing printed under the scope: no zoom number, no breath bar (there's no sway to hold your breath against) */
            } else if (md == MODE_CAGE) {   // nothing to aim, so no crosshair: only wedges round the middle pointing at shots about to hit you from outside the picture
                float an[32], am[32]; int n = G.cageThreats(G.me, an, am, 32); float hf = atanf(tanf(cfg.fov * PI / 360) * W / H) * .92f; for (int i = 0; i < n; i++) { if (fabsf(an[i]) < hf) continue; float s = sinf(an[i]), c = -cosf(an[i]), r0 = H * .17f, r1 = r0 + 7 * k, w = 9.0f * k; u.tri(cx + s * r1, cy + c * r1, cx + s * r0 - c * w, cy + c * r0 + s * w, cx + s * r0 + c * w, cy + c * r0 - s * w, C(.95f, .05f, .12f, .25f + .7f * am[i])); }
            } else if (md == MODE_RING) {   // bullseye: nothing to aim either
            } else if (!p.scoped) { float g = 2.0f * k, l = 4.0f * k; Col c = C(.30f, .95f, .30f, .85f); u.rect(cx - g - l, cy, l, 1, c); u.rect(cx + g + 1, cy, l, 1, c); u.rect(cx, cy - g - l, 1, l, c); u.rect(cx, cy + g + 1, 1, l, c); }
            if (md == MODE_SKI) {
                float spd = len(p.vel) * 3.6f; u.textf(cx, H - 22 * k, spd > 60 ? BONE : fade(ASH, .8f), k, 1, "%.0f km/h%s   %.0f fps", spd, p.tuck ? "  tuck" : p.braking ? "  brake" : "", g_fps);
                if (p.charging || p.charge > 0) { float bw = 60.0f * k, ch = clampf(p.charge, 0, 1); u.rect(cx - bw / 2, cy + 26 * k, bw, 3.0f * k, fade(ASH, .35f)); u.rect(cx - bw / 2, cy + 26 * k, bw * ch, 3.0f * k, ch >= 1 ? C(.6f, .95f, 1, 1) : AMBER); u.textf(cx, cy + 32 * k, fade(BONE, .8f), k, 1, ch >= 1 ? "full jump" : "winding up"); }
                float ax = W - 14 * k, yy = H - 22 * k; u.textf(ax, yy - 14 * k, ASH, k, 2, "%s", "rifle: no reload");
            } else if (md == MODE_TOWER) {
                float rl = clampf(1 - (p.nextFire - G.now) / tmax(.05f, T(T_T_RELOAD)), 0, 1), bw = 50.0f * k; u.rect(cx - bw / 2, cy + 16 * k, bw, 2.0f * k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 16 * k, bw * rl, 2.0f * k, rl >= 1 ? AMBER : BONE);
                u.textf(W - 14 * k, H - 36 * k, ASH, k, 2, "GRENADE LAUNCHER"); u.textf(cx, H - 22 * k, fade(ASH, .8f), k, 1, "%.0f u/s   %.0f fps", len(p.vel), g_fps);
                float fb = 50.0f * k; u.rect(cx - fb / 2, cy + 20 * k, fb, (float)k, fade(ASH, .3f)); u.rect(cx - fb / 2, cy + 20 * k, fb * clampf(p.fuel, 0, 1), (float)k, p.fuel < .25f ? (fmodf(g_menuT, .4f) < .2f ? LAMP : fade(LAMP, .5f)) : C(.55f, .85f, 1, 1));   // the jetpack's fuel
                float drop = p.pos.y - G.world.height(p.pos.x, p.pos.z); if (!p.grounded && drop < 6) u.textf(cx, cy + 24 * k, fmodf(g_menuT, .4f) < .2f ? LAMP : fade(LAMP, .4f), k, 1, "lava");
            } else if (md == MODE_LOT) {
                { int mg = WPN[W_MP5].mag; float ax = W - 14 * k, yy = H - 22 * k; Ui::mount(ax - mg * 3 * k, yy - 3 * k, mg * 3.0f * k, 7.0f * k); for (int i = 0; i < mg; i++) u.seg(ax - (i + 1) * 3 * k, yy - 3 * k, 2.0f * k, 7.0f * k, i < p.ammo[W_MP5]);   /* the magazine, a segment a round */
                  u.textf(ax, yy - 14 * k, p.reloadT > 0 ? AMBER : ASH, k, 2, p.reloadT > 0 ? "reloading" : "SMG"); }
                u.textf(cx, H - 22 * k, fade(ASH, .8f), k, 1, "%.0f fps", g_fps);
                u.textf(14.0f * k, H - 34 * k, AMBER, 2 * k, 0, "%d", p.pts); u.textf(14.0f * k, H - 14 * k, fade(ASH, .8f), k, 0, "points");
                { u.bare = true; struct Bare { bool& f; ~Bare() { f = false; } } bareOff = { u.bare }; const ViewDesc& v = F.view[0]; for (size_t i = 0; i < G.pops.size(); i++) { const Game::Pop& q = G.pops[i]; vec3 r = vrel(q.p, v.cam); float z = dot(r, v.f); if (z < .2f) continue;   // +N where it popped, floating up and fading
                    float sx = dot(r, v.r) / (z * v.tx), sy = dot(r, v.u) / (z * v.ty); float a = clampf(1.3f - q.age, 0, 1), px = floorf(cx + sx * cx), py = floorf(cy - sy * cy - q.age * 26 * k);
                    Col c = q.pts >= 50 ? C(1, .85f, .3f, a) : q.pts >= 10 ? C(.3f, 1, .95f, a) : q.pts >= 5 ? C(1, .35f, .3f, a) : C(1, 1, 1, a); u.textf(px, py, c, q.pts >= 50 ? 3 * k : q.pts >= 10 ? 2 * k : k, 1, "+%d", q.pts); } }
            } else if (md == MODE_MOON) {
                float rl = clampf(1 - (p.nextFire - G.now) / tmax(.05f, G.moonRate()), 0, 1), bw = 30.0f * k; u.rect(cx - bw / 2, cy + 14 * k, bw, (float)k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 14 * k, bw * rl, (float)k, rl >= 1 ? AMBER : BONE);
                float an[16], am[16]; int n = G.moonThreats(p, F.view[0].tx, F.view[0].ty, an, am, 16);   // a red wedge toward each frisbee about to go through you that you can't see, brighter, bigger and closer in as it comes
                for (int i = 0; i < n; i++) { float s = sinf(an[i]), c = -cosf(an[i]), z = .7f + .6f * am[i], r0 = H * (.21f - .05f * am[i]); for (int e = 1; e >= 0; e--) { float ri = r0 - e * 1.5f * k, r1 = r0 + (24 * z + e * 5) * k, w = (6.5f * z + e * 2) * k; u.tri(cx + s * r1, cy + c * r1, cx + s * ri - c * w, cy + c * ri + s * w, cx + s * ri + c * w, cy + c * ri - s * w, e ? C(0, 0, 0, .55f) : C(1, .10f, .08f, .70f + .30f * am[i])); } }
            } else if (md == MODE_JUNGLE) {
                float rl = clampf(1 - (p.nextFire - G.now) / tmax(.05f, T(T_J_BOLT)), 0, 1), bw = 30.0f * k; u.rect(cx - bw / 2, cy + 14 * k, bw, (float)k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 14 * k, bw * rl, (float)k, rl >= 1 ? AMBER : BONE);
            } else if (md == MODE_CAGE || md == MODE_RING) {   // nothing to read, just dodge (or run)
            } else if (md == MODE_DARK) {   // six chambers and nothing else: they blink while you're reloading
                Ui::mount(W - 14 * k - WPN[W_REVOLVER].mag * 6 * k, H - 25 * k, WPN[W_REVOLVER].mag * 6.0f * k - 3 * k, 8.0f * k);
                for (int i = 0, mg = WPN[W_REVOLVER].mag; i < mg; i++) u.seg(W - 14 * k - (i + 1) * 6 * k, H - 25 * k, 3.0f * k, 8.0f * k, p.reloadT > 0 ? fmodf(g_menuT, .3f) < .15f : i < p.ammo[W_REVOLVER]);
            } else if (md == MODE_FIST) {   // one thin line under the crosshair: full when the glove is home. Blocking puts brackets round the crosshair
                float rl = p.fistS == 0 ? 1.0f : p.fistS == 1 ? 0.0f : clampf(1 - len(delta(p.fistP, G.eye(p))) / tmax(1.0f, T(T_B_REACH)), 0, 1), bw = 40.0f * k; u.rect(cx - bw / 2, cy + 16 * k, bw, 2.0f * k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 16 * k, bw * rl, 2.0f * k, rl >= 1 ? AMBER : BONE);
                { float dl = clampf(1 - p.dashCd / tmax(.05f, G.fistCycle()), 0, 1); u.rect(cx - bw / 2, cy + 20 * k, bw, (float)k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 20 * k, bw * dl, (float)k, dl >= 1 ? AMBER : BONE); }   // and a thinner one for the dash
                if (p.guard) for (int s = -1; s <= 1; s += 2) { float bx = cx + s * 13 * k; u.rect(bx, cy - 9 * k, (float)k, 18.0f * k, AMBER); u.rect(s > 0 ? bx - 3 * k : bx, cy - 9 * k, 4.0f * k, (float)k, AMBER); u.rect(s > 0 ? bx - 3 * k : bx, cy + 8 * k, 4.0f * k, (float)k, AMBER); }
                u.textf(cx, H - 22 * k, fade(ASH, .8f), k, 1, "%.0f fps", g_fps);
            } else if (md == MODE_TRAIN) {
                float rl = clampf(1 - (p.nextFire - G.now) / tmax(.05f, T(T_R_RATE)), 0, 1), bw = 40.0f * k; u.rect(cx - bw / 2, cy + 16 * k, bw, 2.0f * k, fade(ASH, .3f)); u.rect(cx - bw / 2, cy + 16 * k, bw * rl, 2.0f * k, rl >= 1 ? AMBER : BONE);
                u.textf(W - 14 * k, H - 36 * k, ASH, k, 2, "BASEBALL BAT"); u.textf(cx, H - 22 * k, fade(ASH, .8f), k, 1, "80 km/h   %.0f fps", g_fps);
                if (!p.grounded && fabsf(p.pos.x - TRAIN_X) > TRAIN_HW + .05f) u.textf(cx, cy + 24 * k, fmodf(g_menuT, .4f) < .2f ? LAMP : fade(LAMP, .4f), k, 1, "over the side!");
            } else {
                float x = 14.0f * k, yy = H - 22 * k; static const char* ST[3] = { "standing", "crouched", "prone" }; u.text(x, yy, p.skiing ? "skiing" : ST[p.stance], p.skiing ? BONE : ASH, k);
                int mg = WPN[p.weapon].mag; float ax = W - 14 * k; Ui::mount(ax - mg * 5 * k, yy - 3 * k, mg * 5.0f * k, 10.0f * k); for (int i = 0; i < mg; i++) { bool full = i < p.ammo[p.weapon]; u.seg(ax - (i + 1) * 5 * k + k, yy - 3 * k, 3.0f * k, (p.weapon == W_RIFLE ? 10.0f : 7.0f) * k, full); } u.textf(ax, yy - 14 * k, p.reloadT > 0 ? AMBER : ASH, k, 2, p.reloadT > 0 ? "reloading" : "%s", WPN[p.weapon].name);
                u.textf(cx, H - 22 * k, fade(ASH, .8f), k, 1, "%.0f u/s   %.0f fps", len(p.vel), g_fps);
            }
            if (md == MODE_MURK) { float tp = W * .5f; Ui::mount(tp - 88 * k, 21.0f * k, 176.0f * k, 8.0f * k); for (int d = -40; d <= 40; d++) { int b = ((int)floorf(p.yaw * 180 / PI + .5f) + d + 720) % 360; if (b % 15) continue; float xx = floorf(tp + d * 2.2f * k), fa = 1 - fabsf((float)d) / 42; static const char* N[8] = { "n","ne","e","se","s","sw","w","nw" }; if (b % 45 == 0) u.textf(xx, 22.0f * k, fade(BONE, fa * .8f), k, 1, "%s", N[b / 45]); else u.rect(xx, 24.0f * k, 1, 3.0f * k, fade(AMBER, fa * .7f)); } }
        }
        if (G.hitMark > 0) { Col c = fade(LAMP, tmin(1.0f, G.hitMark * 2)); float mx = F.scope ? floorf(F.scopeX) : cx, my_ = F.scope ? floorf(F.scopeY) : cy; for (int i = 3; i < 7; i++) { u.rect(mx - i, my_ - i, 1, 1, c); u.rect(mx + i, my_ - i, 1, 1, c); u.rect(mx - i, my_ + i, 1, 1, c); u.rect(mx + i, my_ + i, 1, 1, c); } }
    }
    if (spectating && G.rstate == RS_PLAY) {
        const Player& me = G.my(); static const char* HOW[C_COUNT] = { "", "", "the lightning found you", "the wire took you", "the acid took you", "a drone found you", "you fell", "", "you hit the mountain", "", "", "", "you fell off the train", "", "", "", "the tank landed on you", "a snowball flattened you", "the lava took you", "you caught one", "your own frisbee came back", "your own frisbee put you in orbit", "the void swallowed you" };
        if (me.inRound && !me.alive) { if (G.killer >= 0 && G.killer < MAXP && G.killer != G.me) u.textf(cx, floorf(H * .18f), BONE, k, 1, "%s got you", G.pl[G.killer].name); else if (G.killCause >= C_LIGHTNING && G.killCause < C_COUNT && HOW[G.killCause][0]) u.textf(cx, floorf(H * .18f), BONE, k, 1, "%s", HOW[G.killCause]); }
        if (g_spec >= 0) u.textf(cx, H - 36 * k, ASH, k, 1, g_specFps ? "watching %s   click: someone else   F: third person" : "watching %s   click: someone else   mouse: look around   F: first person", G.pl[g_spec].name); else u.textf(cx, H - 36 * k, ASH, k, 1, G.ctf ? "respawning" : "out for this round");
    }
    if (G.hurt > 0 && p.alive && !spectating) { float a = G.hurt * .28f; u.rect(0, 0, W, H, C(.35f, .0f, .0f, a * .35f)); }
    // the kill feed
    float y = 8.0f * k; for (size_t i = 0; i < G.feed.size(); i++) { Feed& f = G.feed[i]; float a = tmin(1.0f, 7 - f.age); bool who = f.weapon < C_LIGHTNING || f.weapon == C_RAIL || (f.weapon >= C_KNIFE && f.weapon < C_SNOWBALL) || ((f.weapon >= C_SNOWBALL || f.weapon == C_GREN || f.weapon == C_ROCKET || f.weapon == C_TRAIN || f.weapon == C_ACID || f.weapon == C_LIGHTNING || f.weapon == C_DRONE) && strcmp(f.a, "?") && strcmp(f.a, f.b)); const char* how = CAUSE_NAME[f.weapon < C_COUNT ? f.weapon : 0]; char d[48]; if (f.weapon < C_LIGHTNING) snprintf(d, 48, "%s %.0fm", how, f.dist); else snprintf(d, 48, "%s", how); float x = W - 12 * k; if (g_panel) x = W - 260.0f * k;
        u.textf(x, y, fade(f.mine ? AMBER : BONE, a), k, 2, "%s", f.b); x -= Ui::width(f.b, k) + 8 * k; u.textf(x, y, fade(ASH, a * .8f), k, 2, "%s", d); x -= Ui::width(d, k) + 8 * k; if (who) u.textf(x, y, fade(f.mine ? AMBER : BONE, a), k, 2, "%s", f.a); y += 11 * k; }
    // the round
    if (G.ctf) { ctfHud(u, p, k, W, H, p.alive && !spectating);
        if (spectating && G.rstate == RS_PLAY && !G.my().alive) u.textf(cx, floorf(H * .26f), AMBER, 2 * k, 1, "%.0f", ceilf(tmax(0.0f, CTF_RESPAWN - G.my().deadT)));
        if (G.rstate == RS_MATCHEND) u.textf(cx, floorf(H * .2f), G.ctfWinner ? C(1, .3f, .25f, 1) : C(.3f, 1, .35f, 1), 3 * k, 1, "%s WINS", G.ctfWinner ? "RED" : "GREEN");
        if (g_key[VK_TAB]) board(u, k, floorf(H * .3f)); if (g_loadout) ctfLoadoutPanel(u, k, W, H); return; }
    { int alive = G.aliveCount(0); const Player& me = G.my(); u.textf(14.0f * k, 8.0f * k, BONE, k, 0, "%s", MODE_NAME[md]); u.textf(14.0f * k, 18.0f * k, AMBER, k, 0, "%d stars", me.stars);
        if (G.rstate == RS_PLAY) { float left = tmax(0.0f, G.timeLimit() - G.playT); if (md == MODE_LOT) { int lead = -1; for (int i = 0; i < MAXP; i++) if (G.pl[i].used && (lead < 0 || G.pl[i].pts > G.pl[lead].pts)) lead = i; u.textf(cx, 8.0f * k, left < 15 || G.sudden() ? LAMP : BONE, k, 1, "%d:%02d   %d balloons left", (int)left / 60, (int)left % 60, G.lotLeft()); if (lead >= 0 && G.pl[lead].pts > 0) u.textf(cx, 18.0f * k, fade(AMBER, .9f), k, 1, "leading: %s  %d", G.pl[lead].name, G.pl[lead].pts); }
            else u.textf(cx, 8.0f * k, left < 15 || G.sudden() ? LAMP : BONE, k, 1, "%d:%02d   %d left", (int)left / 60, (int)left % 60, alive);
            float sd = G.suddenT(); if (sd > 0 && sd < 2) u.textf(cx, floorf(H * .2f), fade(fmodf(sd, .3f) < .2f ? LAMP : AMBER, clampf((2 - sd) * 2, 0, 1)), 3 * k, 1, "SUDDEN DEATH"); } }   // two seconds of it; after that the clock just stays red
    if (false) {   /* the row of faces and skulls is gone (goochie didn't want it) */
        static const char* SMILE[8] = { "..####..", ".#....#.", "#.#..#.#", "#......#", "#.#..#.#", "#..##..#", ".#....#.", "..####.." };
        static const char* SKULL[8] = { ".######.", "########", "#..##..#", "#..##..#", "########", ".##..##.", "..####..", "..#.#.#." };
        int n = 0; for (int i = 0; i < MAXP; i++) n += G.pl[i].used; float px = (float)(2 * k), gap = 4.0f * k, wI = 8 * px, x0 = floorf(cx - (n * wI + (n - 1) * gap) / 2), y0 = (md == MODE_LOT ? 30.0f : 20.0f) * k;
        for (int i = 0, q = 0; i < MAXP; i++) { const Player& pp = G.pl[i]; if (!pp.used) continue; bool dead = !pp.alive || (md != MODE_LOT && !pp.inRound); float x = x0 + q * (wI + gap); q++;
            vec3 pc = playerCol(i); Col c = dead ? C(.62f, .60f, .56f, .9f) : C(pc.x * .8f + .2f, pc.y * .8f + .2f, pc.z * .8f + .2f, 1); const char** B = dead ? SKULL : SMILE;
            u.rect(x - 1, y0 - 1, wI + 2, wI + 2, C(0, 0, 0, .35f));
            for (int r = 0; r < 8; r++) for (int cc = 0; cc < 8; cc++) if (B[r][cc] == '#') u.rect(x + cc * px, y0 + r * px, px, px, c);
            if (i == G.me) u.rect(x, y0 + wI + 2 * k, wI, (float)k, fade(AMBER, .9f)); }   // a bar under your own
    }
    if (G.rstate == RS_INTRO && G.rT > T(T_STATIC)) { vhsIntro(u, T(T_INTRO) - (G.rT - T(T_STATIC)), T(T_INTRO)); return; }   // the start of a match: an 80s tape
    if (G.rstate == RS_PLAY && G.playT < 2.6f) { u.textf(cx, floorf(H * .62f), fade(BONE, clampf((2.6f - G.playT) * 2, 0, 1)), 2 * k, 1, "%s", MODE_NAME[md]); u.textf(cx, floorf(H * .62f) + 18 * k, fade(ASH, clampf((2.6f - G.playT) * 2, 0, 1)), k, 1, "%s", HOWTO[md][0]); }    if (G.rstate == RS_RESULT) { if (G.roundWinner >= 0) u.textf(cx, floorf(H * .12f), AMBER, 2 * k, 1, "%s takes the star", G.pl[G.roundWinner].name); else u.textf(cx, floorf(H * .12f), ASH, 2 * k, 1, "nobody scores"); board(u, k, floorf(H * .26f)); }
    else if (G.rstate == RS_MATCHEND) { if (G.matchWinner >= 0) u.textf(cx, floorf(H * .10f), C(1, .8f, .2f, 1), 3 * k, 1, "%s WINS THE MATCH", G.pl[G.matchWinner].name); board(u, k, floorf(H * .26f)); u.textf(cx, H - 40 * k, ASH, k, 1, "a new match starts in %.0f", ceilf(tmax(0.0f, G.rT))); }
    else if (g_key[VK_TAB]) board(u, k, floorf(H * .2f));
    if (G.statusT > 0) u.textf(cx, H - 50 * k, fade(AMBER, tmin(1.0f, G.statusT)), k, 1, "%s", G.status);
}

static void buildView(ViewDesc& v, vec3 cam, float yaw, float pitch, float roll, float tx, float ty, bool th) { v.cam = cam; Xf m = xfLook(cam, yaw, pitch); v.f = -m.z; v.r = rotAxis(m.x, v.f, roll); v.u = rotAxis(m.y, v.f, roll); v.tx = tx; v.ty = ty; v.zn = th ? .25f : .05f; v.zf = 400; v.thermal = th; }
static void oriView(ViewDesc& v, vec3 cam, const Xf& o, float tx, float ty) { v.cam = cam; v.f = norm(-o.z); v.r = norm(o.x); v.u = norm(o.y); v.tx = tx; v.ty = ty; v.zn = .05f; v.zf = 400; v.thermal = false; }

// --posetest: contact sheets of the soldier in a white room, one page every few frames: every weapon, the walk and the run pose by pose,
// jumps, landings, crouching, lying, dead, the hands from close up, and what you see of yourself. False after the last page
static bool posePage(int pg, float tx, float ty) {
    F.map = 8; F.noTerrain = false; F.palette = cfg.palette + 10; F.death = 0; g_far = 80; g_fogD = 60; g_fogStart = 10; F.fogStart = 10; g_tilt = 0; g_poseT = 3.3f + pg; vec3 C0 = V(256, G.world.height(256, 256), 256); int at = 0;
    enum { K_RIFLE, K_SMG, K_PISTOL, K_KNIFE, K_GL, K_RPG, K_BAT, K_EMPTY, K_FIST, K_DISC, KITS };
    auto kit = [&](Player& p, int k) { static const int W[KITS] = { W_RIFLE, W_MP5, W_PISTOL, W_KNIFE, W_RAIL, W_ROCKET, W_PISTOL, W_PISTOL, W_PISTOL, W_PISTOL }; p.weapon = W[k]; g_disc = k == K_DISC; g_bat = k == K_BAT; g_cage = k == K_EMPTY; g_fist = k == K_FIST; };
    auto man = [&](float x, float z, float yaw, int k) { Player p = G.pl[0]; p.used = p.alive = p.grounded = true; p.pos = C0 + V(x, 0, z); p.vel = p.leanV = V(0, 0, 0); p.yaw = yaw; p.pitch = 0; p.stanceF = p.phase = p.kickAnim = p.reloadT = p.switchT = p.boltT = p.airF = p.landF = p.guardF = 0; p.skiing = p.hooked = p.jet = false; kit(p, k); return p; };
    auto put = [&](const Player& p, float fall = 0) { S.body(F, 0, G.world, p, fall, 1, fall > 0 ? 0.0f : 1.0f, -1, at++ % 8); };
    auto run = [&](Player& p, float fwd, float side, float ph) { vec3 f = dirFrom(p.yaw, 0), r = V(cosf(p.yaw), 0, sinf(p.yaw)); p.vel = p.leanV = f * fwd + r * side; p.phase = ph * 2 * PI; };
    auto look = [&](vec3 from, vec3 to, float zoom) { vec3 d = to - from; buildView(F.view[0], C0 + from, yawOf(V(d.x, 0, d.z)), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0, tx * zoom, ty * zoom, false); F.view[1] = F.view[0]; };
    if (pg < 4) { static const float Y[4] = { 0, .8f, PI * .5f, PI }; look(V(0, 1.5f, -7.4f), V(0, .85f, 0), .62f); for (int k = 0; k < KITS; k++) put(man((4 - k) * 1.05f, 0, Y[pg], k)); }
    else if (pg < 8) {   // the walk and the run, side on, then from the front
        bool rn = pg & 1, front = pg > 5; look(V(0, 1.3f, -7.4f), V(0, .85f, 0), .62f); for (int k = 0; k < 8; k++) { Player p = man((3.5f - k) * 1.2f, 0, front ? .5f : PI * .5f, front && k > 3 ? K_EMPTY : k & 1 && front ? K_BAT : rn ? K_RIFLE : K_EMPTY); run(p, rn ? 9.0f : 1.8f, 0, k / 8.0f); put(p); } }
    else if (pg == 8) {   // off the ground and back: up, down, landing hard, landing, sideways, backwards, a jetpack, floating
        look(V(0, 1.6f, -7.4f), V(0, 1.1f, 0), .62f); for (int k = 0; k < 8; k++) { Player p = man((3.5f - k) * 1.2f, 0, k & 1 ? .7f : PI * .5f, k == 4 ? K_SMG : k & 1 ? K_EMPTY : K_RIFLE);
            if (k < 2 || k > 5) { p.grounded = false; p.airF = 1; p.pos.y += .5f; p.vel = V(-3, k == 0 ? 6.0f : k == 1 ? -8.0f : 0.0f, 0); p.leanV = p.vel; p.jet = k == 6; } else if (k < 4) p.landF = k == 2 ? 1.0f : .5f; else if (k == 4) run(p, 0, 5, .2f); else run(p, -3, 0, .3f); put(p); } }
    else if (pg == 9) {   // crouched, creeping, lying, dead
        look(V(0, 3.4f, -6.4f), V(0, .35f, 0), .62f); for (int k = 0; k < 7; k++) { Player p = man((3 - k) * 1.4f, k & 1 ? 1.2f : -.4f, k == 0 ? PI * .5f : .5f, k == 1 ? K_SMG : k == 4 ? K_PISTOL : K_RIFLE); p.stanceF = k < 3 ? 1.0f : k < 5 ? 2.0f : 0.0f; if (k == 2) run(p, 1.5f, 0, .1f); p.deathDir = k == 5 ? V(1, 0, .2f) : V(-.6f, 0, 1); put(p, k > 4 ? 1.0f : 0.0f); } }
    else if (pg < 10 + KITS * 2) { int k = (pg - 10) / 2; bool o = pg & 1; put(man(0, 0, 0, k)); look(o ? V(1.1f, 1.55f, -.75f) : V(-1.0f, 1.45f, -.95f), V(0, 1.26f, -.28f), .62f); }   // what they hold, from both sides
    else if (pg == 10 + KITS * 2) { put(man(0, 0, 0, K_EMPTY)); look(V(-.45f, 1.62f, -.95f), V(0, 1.52f, 0), .55f); }
    else if (pg == 11 + KITS * 2) { put(man(0, 0, 0, K_EMPTY)); look(V(-.9f, 1.5f, 1.3f), V(0, 1.0f, 0), .8f); }
    else if (pg < 12 + KITS * 2 + 6) { static const int K6[6] = { K_RIFLE, K_SMG, K_KNIFE, K_GL, K_RPG, K_BAT }; look(V(0, 1.6f, 0), V(0, 1.5f, -4), 1); Player p = man(0, 0, 0, K6[pg - 12 - KITS * 2]); S.hands(F, p, F.view[0].cam, 0, 0, 0, 0, 0, false); }
    else if (pg < 22 + KITS * 2) { static const vec3 AT[4] = { { 0, 1.62f, -.95f }, { .62f, 1.60f, -.72f }, { -.95f, 1.60f, -.05f }, { -.25f, 1.30f, -.90f } }; put(man(0, 0, 0, K_EMPTY)); look(AT[pg - 18 - KITS * 2], V(0, 1.63f, -.06f), .36f); }   // the mask: front, both sides, from below
    else if (pg < 25 + KITS * 2) { look(V(0, 1.62f, -2.9f), V(0, 1.5f, 0), .55f); for (int k = 0; k < 8; k++) S.body(F, 0, G.world, man((3.5f - k) * .48f, k & 1 ? .35f : 0, 0, K_EMPTY), 0, 1, pg == 22 + KITS * 2 ? 1.0f : pg == 23 + KITS * 2 ? .5f : 0.0f, -1, k); }   // everybody's lenses: glowing, unlit (blackout, the ctf sniper), dead
    else return false;
    g_bat = g_cage = g_fist = g_disc = false; return true;
}

// --guntest: the weapons. Each one from both sides, in your own hands (at rest, aimed, fired, being reloaded), then in somebody else's from close up
static bool gunPage(int pg, float tx, float ty) {
    F.map = 8; F.noTerrain = false; F.palette = cfg.palette + 10; F.death = 0; g_far = 80; g_fogD = 60; g_fogStart = 10; F.fogStart = 10; g_tilt = 0; g_poseT = 3.3f; vec3 C0 = V(256, G.world.height(256, 256), 256);
    enum { RIFLE, SMG, PISTOL, REVOLVER, GL, RPG, RAIL, KNIFE, BAT, DISC, FIST, KITS };
    auto man = [&](int k) { static const int W[KITS] = { W_RIFLE, W_MP5, W_PISTOL, W_REVOLVER, W_RAIL, W_ROCKET, W_RAIL, W_KNIFE, W_PISTOL, W_PISTOL, W_PISTOL }; Player p = G.pl[0]; p.used = p.alive = p.grounded = true; p.pos = C0; p.vel = p.leanV = V(0, 0, 0); p.yaw = p.pitch = 0;
        p.stanceF = p.phase = p.kickAnim = p.reloadT = p.switchT = p.boltT = p.airF = p.landF = p.guardF = p.heat = 0; p.skiing = p.hooked = p.jet = false; p.fistS = 0; p.weapon = W[k]; for (int w = 0; w < W_COUNT; w++) p.ammo[w] = tmax(1, WPN[w].mag); g_gl = k == GL; g_bat = k == BAT; g_disc = k == DISC; g_fist = k == FIST; return p; };
    auto look = [&](vec3 from, vec3 to, float zoom) { vec3 d = to - from; buildView(F.view[0], C0 + from, yawOf(V(d.x, 0, d.z)), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0, tx * zoom, ty * zoom, false); F.view[1] = F.view[0]; };
    auto mine = [&](const Player& p, float aim = 0) { look(V(0, 1.6f, 0), V(0, 1.5f, -4), 1); S.hands(F, p, F.view[0].cam, 0, 0, 0, 0, aim, false); };
    auto reload = [&](int k, float r) { Player p = man(k); p.reloadT = WPN[p.weapon].reload * (1 - r); mine(p); };
    struct Act { int kit; float kick, bolt, rel, aim; bool empty; }; static const Act ACT[] = { { PISTOL, .8f, 0, 0, 0, false }, { PISTOL, 0, 0, 0, 0, true }, { PISTOL, 0, 0, .20f, 0, false }, { PISTOL, 0, 0, .52f, 0, true }, { PISTOL, 0, 0, .67f, 0, true }, { PISTOL, 0, 0, .90f, 0, false }, { PISTOL, 0, 0, 0, 1, false }, { REVOLVER, 0, 0, 0, 1, false },
        { SMG, 0, 0, 0, 1, false }, { SMG, 0, 0, .20f, 0, false }, { SMG, 0, 0, .55f, 0, false }, { SMG, 0, 0, .75f, 0, false }, { REVOLVER, .5f, 0, 0, 0, false }, { REVOLVER, 0, 0, .28f, 0, false }, { REVOLVER, 0, 0, .55f, 0, false }, { REVOLVER, 0, 0, .86f, 0, false }, { RIFLE, 0, .62f, 0, 0, false }, { RIFLE, 0, .41f, 0, 0, false }, { RIFLE, 0, 0, .40f, 0, false }, { RIFLE, 1, 0, 0, 0, false } };
    const int NA = (int)(sizeof ACT / sizeof ACT[0]); bool more = true;
    if (pg < 8) {   // on their own: long guns, short ones, thrown things and hands; from the right, then from the left
        static const int SET[4][6] = { { M_RIFLE, M_RPG, M_RAIL, M_LAUNCHER, M_BAT, -1 }, { M_PISTOL, M_REVOLVER, M_SMG, M_KNIFE, M_SMAG, M_PMAG }, { M_ROCKET, M_GREN, M_DISC, M_GLOVE, -1, -1 }, { M_HANDR, M_HANDL, M_HANDP, M_GUNR, M_GUNL, M_GUNP } }; int s = pg / 2; float sd = pg & 1 ? 1.0f : -1.0f; const float Z[4] = { .46f, .15f, .38f, .16f };
        man(RIFLE); look(V(0, 1.5f, 4), V(0, 1.5f, 0), Z[s]);
        for (int i = 0; i < 6; i++) if (SET[s][i] >= 0) { int m = SET[s][i]; float a = PI * .5f * sd + (s > 1 ? .5f * sd : .25f), c = 4 * Z[s] * tx; Xf X = xfLook(C0 + V(((i % 3) - 1) * c * .62f, 1.5f + (i / 3 ? -.5f : .42f) * 4 * Z[s] * ty, 0), a, 0); if (s == 0) X.t = C0 + V((i & 1 ? .5f : -.5f) * c, 1.5f + (.6f - (i / 2) * .6f) * 4 * Z[s] * ty, 0) + X.z * -.3f; pitchXf(X, m == M_DISC ? .7f : -.12f);
            auto one = [&](int mm, vec3 d) { Xf Y = X; Y.t = mul(X, d); F.inst[0][mm].push_back(m == M_DISC ? discInst(Y, 1) : m == M_GLOVE ? gloveInst(Y, 0) : makeInst(Y, V(1.25f, 1.25f, 1.25f), 0, 0, 0, 60, 0)); }; one(m, V(0, 0, 0)); if (m == M_PISTOL) { one(M_PSLIDE, V(0, 0, 0)); one(M_PMAG, V(0, 0, 0)); } if (m == M_RIFLE) one(M_BOLT, V(0, .036f, .058f)); if (m == M_REVOLVER) one(M_RCYL, V(0, .030f, -.036f)); if (m == M_SMG) one(M_SMAG, V(0, 0, 0)); } }
    else if (pg < 8 + KITS) mine(man(pg - 8));
    else if (pg < 8 + KITS + NA) { const Act& a = ACT[pg - 8 - KITS]; if (a.rel > 0) reload(a.kit, a.rel); else { Player p = man(a.kit); p.kickAnim = a.kick; p.boltT = a.bolt; if (a.empty) p.ammo[p.weapon] = 0; mine(p, a.aim); } }
    else if (pg < 8 + KITS + NA + KITS * 3) { int q = pg - 8 - KITS - NA; static const vec3 AT[3] = { { .95f, 1.50f, -.80f }, { -.95f, 1.45f, -.85f }, { -.55f, .85f, -1.05f } }; S.body(F, 0, G.world, man(q / 3), 0, 1, 1, -1, q / 3 % 8); look(AT[q % 3], V(0, 1.33f, -.30f), .58f); }   // from the right, the left, and below
    else if (pg < 8 + KITS + NA + KITS * 3 + 14) {   // where the grip meets the gun, from close up on both sides
        int q = pg - 8 - KITS - NA - KITS * 3; static const int GM[7] = { M_PISTOL, M_REVOLVER, M_SMG, M_RIFLE, M_LAUNCHER, M_RPG, M_RAIL }; int m = GM[q / 2]; man(RIFLE); look(V(0, 1.5f, 1.6f), V(0, 1.5f, 0), .15f / (1.6f * tx)); Xf X = xfLook(C0 + V(0, 1.53f, 0), PI * .5f * (q & 1 ? 1.0f : -1.0f) + .3f, 0);
        auto one = [&](int mm, vec3 d) { Xf Y = X; Y.t = mul(X, d); F.inst[0][mm].push_back(makeInst(Y, V(1.25f, 1.25f, 1.25f), 0, 0, 0, 60, 0)); }; one(m, V(0, 0, 0)); if (m == M_PISTOL) { one(M_PSLIDE, V(0, 0, 0)); one(M_PMAG, V(0, 0, 0)); } if (m == M_RIFLE) one(M_BOLT, V(0, .036f, .058f)); if (m == M_REVOLVER) one(M_RCYL, V(0, .030f, -.036f)); if (m == M_SMG) one(M_SMAG, V(0, 0, 0)); }
    else if (pg < 8 + KITS + NA + KITS * 3 + 22) {   // the boxing glove from all round
        int q = pg - 8 - KITS - NA - KITS * 3 - 14; static const float YP[8][2] = { { PI * .5f, 0 }, { -PI * .5f, 0 }, { PI, 0 }, { 0, 0 }, { PI * .75f, .5f }, { -PI * .75f, .5f }, { PI * .6f, -1.0f }, { .5f, .6f } }; vec3 ax = V(1, 0, 0);
        man(RIFLE); look(V(0, 1.5f, 2.4f), V(0, 1.5f, 0), .42f / (2.4f * tx)); Xf X = xfLook(C0 + V(0, 1.5f, 0), YP[q][0], 0); X.x = rotAxis(X.x, ax, YP[q][1]); X.y = rotAxis(X.y, ax, YP[q][1]); X.z = rotAxis(X.z, ax, YP[q][1]); F.inst[0][M_GLOVE].push_back(gloveInst(X, 0)); }
    else if (pg < 8 + KITS + NA + KITS * 3 + 22 + KITS) { mine(man(pg - 8 - KITS - NA - KITS * 3 - 22)); look(V(0, 1.6f, 0), V(.16f, 1.6f - .26f, -.60f), .40f); }   // your own hands again, through a longer lens
    else more = false;
    g_gl = g_bat = g_disc = g_fist = false; return more;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; char lp[MAX_PATH + 32]; int argc = __argc; char** argv = __argv; auto arg = [&](const char* n) { for (int i = 1; i < argc; i++) if (!strcmp(argv[i], n)) return i; return 0; }; auto val = [&](const char* n, const char* d) { int i = arg(n); return i && i + 1 < argc ? (const char*)argv[i + 1] : d; };
    snprintf(lp, sizeof lp, "%s%s", g_dir, val("--log", "multiplayer64.log")); g_log = fopen(lp, "w"); g_quiet = arg("--quiet") != 0; WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); g_rng = (u32)GetTickCount() | 1; G.bal.build();
    loadCfg(); loadTune(); loadPixFont(10);   /* the LCD face, normal and bold, sizes rasterised as they're needed */ if (arg("--windowed")) cfg.fullscreen = 0; if (arg("--novsync")) cfg.vsync = 0; if (arg("--name")) snprintf(cfg.name, 16, "%.15s", val("--name", "")); int ww = 1280, wh = 720; sscanf(val("--size", "1280x720"), "%dx%d", &ww, &wh);
    if (arg("--fontdump")) { for (int b = 0; b < 2; b++) { const PixFont& f = pixFont(b, 40); static const char* SETS[6] = { "0123456789", "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "ag", "KM", "W8" }; for (int s = 0; s < 6; s++) { LOG("FD bold %d set %s adv %d", b, SETS[s], f.adv['a' - 32]); for (int r = 0; r < f.h; r++) { char ln[200]; int n = 0; if (s < 3) { u64 m = 0, all = ~0ull; for (const char* q = SETS[s]; *q; q++) { m |= f.rows[*q - 32][r]; all &= f.rows[*q - 32][r]; } for (int i = 0; i < f.adv['a' - 32]; i++) ln[n++] = m >> i & 1 ? '#' : '.'; } else for (const char* q = SETS[s]; *q; q++) { for (int i = 0; i < f.adv['a' - 32]; i++) ln[n++] = f.rows[*q - 32][r] >> i & 1 ? '#' : '.'; ln[n++] = ' '; } ln[n] = 0; LOG("FD %s", ln); } } } if (g_log) fclose(g_log); return 0; }
    if (arg("--simcage")) {   // self-test, no window: bots play panoptik flat out, and the log says how long they lasted and how thick it got
        for (int rd = 0; rd < 12; rd++) { G.skill = cfg.skill = rd / 4; g_rng = 12345u + rd * 7919u; newGame(false, MODE_CAGE); G.autoplay = true; float died[MAXP]; for (int i = 0; i < MAXP; i++) died[i] = -1; char ln[512]; int ln_n = 0, most = 0; float next = 10; bool out = false;
            for (int q = 0; q < 60 * 100 && G.rstate <= RS_PLAY; q++) { G.update(1 / 60.0f, 0); for (int i = 0; i < MAXP; i++) { const Player& p = G.pl[i]; if (G.rstate == RS_PLAY && p.used && !p.alive && died[i] < 0) died[i] = G.playT; most = tmax(most, (int)G.cshots[i].size()); if (p.used && p.alive) { vec3 l = G.cageIn(G.cageOf[i], p.pos); out |= fabsf(l.x) > G.cageS * .5f || fabsf(l.z) > G.cageS * .5f; } }
                if (G.playT > next) { ln_n += snprintf(ln + ln_n, sizeof ln - ln_n, " %d@%.0f", (int)G.cshots[G.me].size(), next); next += 10; } }
            std::sort(died, died + MAXP); LOG("SIM skill %d: died %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f, ended %.1f, winner %d, most shots %d, left cage %d, shots%s", G.skill, died[0], died[1], died[2], died[3], died[4], died[5], died[6], died[7], G.playT, G.roundWinner, most, (int)out, ln_n ? ln : " -"); }
        { const int* q = G.cageKills; LOG("SIM hits: at %d, lead %d, freeze %d | curtain %d, low %d, fans %d, comb %d, hose %d, spiral %d, ring %d, pinwheel %d", q[1], q[2], q[3], q[4], q[5], q[6], q[7], q[8], q[9], q[10], q[11]); }
        if (g_log) fclose(g_log); return 0; }
    if (arg("--simdark")) {   // the same for blackout: how long rounds last, who dies when, how many shots it takes, and whether anybody gets out of the room
        for (int rd = 0; rd < 15; rd++) { G.skill = cfg.skill = rd % 3; if (rd >= 12) P[T_BOTS_PER_ROUND].v = rd == 12 ? 1.0f : 3.0f; g_rng = 4242u + rd * 7919u; newGame(false, MODE_DARK); G.autoplay = true; float died[MAXP]; int np = 0, shots = 0, lit = 0, tot = 0; for (int i = 0; i < MAXP; i++) died[i] = -1; bool out = false; float lastAge = 9;
            for (int q = 0; q < 60 * 160 && G.rstate <= RS_PLAY; q++) { G.update(1 / 60.0f, 0); np = 0; for (int i = 0; i < MAXP; i++) { const Player& p = G.pl[i]; if (!p.used) continue; np++; if (G.rstate == RS_PLAY && !p.alive && died[i] < 0) died[i] = G.playT; if (p.alive) out |= fabsf(p.pos.x - G.DARK_C) > G.darkHalf || fabsf(p.pos.z - G.DARK_C) > G.darkHalf || p.pos.y < -.5f || p.pos.y > G.darkH; }
                float na = 9; for (size_t i = 0; i < G.flashes.size(); i++) na = tmin(na, G.flashes[i].age); if (na < lastAge) shots++; lastAge = na; if (G.rstate == RS_PLAY) { tot++; lit += na < .3f; } }
            std::sort(died, died + MAXP); LOG("SIM skill %d, %d players, room %d m, %d things: died %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f, ended %.1f, winner %d, about %d shots, lit %d%%, got out %d", G.skill, np, G.darkHalf * 2, (int)G.world.props.size(), died[0], died[1], died[2], died[3], died[4], died[5], died[6], died[7], G.playT, G.roundWinner, shots, tot ? lit * 100 / tot : 0, (int)out); }
        if (g_log) fclose(g_log); return 0; }
    if (arg("--simmoon")) {   // and for moons: how far apart they start, how long they last, what gets them, how thick the air is, and how high the dead go round
        for (int rd = 0; rd < 15; rd++) { G.skill = cfg.skill = rd % 3; if (rd >= 9) P[T_BOTS_PER_ROUND].v = rd < 12 ? 3.0f : 1.0f; g_rng = 777u + rd * 7919u; newGame(false, MODE_MOON); G.autoplay = true; float died[MAXP]; for (int i = 0; i < MAXP; i++) died[i] = -1; int hit0 = G.causeN[C_DISC], orb0 = G.causeN[C_ORBIT], most = 0, np = 0; float amin = 999, lo = 999, hi = -999, off = 0; vec3 c = G.orbs[0].c; float R0 = G.orbs[0].r;
            for (int i = 0; i < MAXP; i++) if (G.pl[i].used) { np++; float a = 999; for (int j = 0; j < MAXP; j++) if (j != i && G.pl[j].used) a = tmin(a, acosf(clampf(dot(norm(G.dlt(G.pl[i].pos, c)), norm(G.dlt(G.pl[j].pos, c))), -1, 1)) * 180 / PI); amin = tmin(amin, a); off = tmax(off, a); }
            for (int q = 0; q < 60 * 120 && G.rstate <= RS_PLAY; q++) { G.update(1 / 60.0f, 0); for (int i = 0; i < MAXP; i++) { const Player& p = G.pl[i]; if (G.rstate == RS_PLAY && p.used && !p.alive && died[i] < 0) died[i] = G.playT; } most = tmax(most, (int)G.discs.size());
                for (size_t k = 0; k < G.corpses.size(); k++) if (G.corpses[k].rag.orbit > 0 && G.corpses[k].age > 5) { float h = len(G.dlt(G.corpses[k].rag.p[0], c)) - G.orbs[0].r; lo = tmin(lo, h); hi = tmax(hi, h); } }
            std::sort(died, died + MAXP); LOG("SIM skill %d, %d players, radius %.1f, nearest neighbours %.0f-%.0f deg: died %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f, ended %.1f, winner %d, %d floored, %d into orbit (%.1f to %.1f m up), most frisbees %d", G.skill, np, R0, amin, off, died[0], died[1], died[2], died[3], died[4], died[5], died[6], died[7], G.playT, G.roundWinner, G.causeN[C_DISC] - hit0, G.causeN[C_ORBIT] - orb0, lo, hi, most); }
        if (g_log) fclose(g_log); return 0; }
    if (arg("--simring")) {   // bullseye: does every layout have a way in, how long the bots take, how often they fall
        for (int rd = 0; rd < 15; rd++) { G.skill = cfg.skill = rd % 3; g_rng = 4242u + rd * 7919u; newGame(false, MODE_RING); G.autoplay = true; G.ringFalls = 0; const int seed0 = (int)G.roundSeed; int np = 0, hard = 0, never = 0; float best = 999;
            for (int i = 0; i < MAXP; i++) np += G.pl[i].used;
            { int n = (int)G.rpad.size(), S = G.ringS; std::vector<u8> s1(n, 0), s2(n, 0); for (int lvl = 1; lvl <= 2; lvl++) { std::vector<u8>& s = lvl == 1 ? s1 : s2; std::vector<int> q; q.push_back(0); s[0] = 1; for (size_t h = 0; h < q.size(); h++) for (int b = 0; b < n; b++) { int e = G.rhop[q[h] * n + b]; if (q[h] < S && !s[b] && e && e <= lvl) { s[b] = 1; q.push_back(b); } } } for (int v = 1; v < S; v++) { hard += s2[v] && !s1[v]; never += !s2[v]; } }
            for (int q = 0; q < 60 * 130 && G.rstate <= RS_PLAY && (int)G.roundSeed == seed0; q++) { G.update(1 / 60.0f, 0); if (G.rstate == RS_PLAY) for (int i = 0; i < MAXP; i++) if (G.pl[i].used && G.pl[i].alive) best = tmin(best, len(V(G.pl[i].pos.x - Game::RING_C, 0, G.pl[i].pos.z - Game::RING_C))); }
            LOG("SIM skill %d, %d players, %d pads a slice (try %d), %d hard, %d out of reach: ended %.1f, winner %d, %d falls, nearest anyone got %.1f m", G.skill, np, G.ringS, G.ringTry, hard, never, G.playT, G.roundWinner, G.ringFalls, best); }
        if (g_log) fclose(g_log); return 0; }
    if (arg("--simjungle") || arg("--simfreight")) {   // and for canopy (or freight): how long rounds last, what gets people, and whether the bots really live in the trees
        const int SM = arg("--simfreight") ? MODE_TRAIN : MODE_JUNGLE, CA = SM == MODE_TRAIN ? C_TRAIN : C_VOID;
        for (int rd = 0; rd < 15; rd++) { G.skill = cfg.skill = rd % 3; if (rd >= 9) P[T_BOTS_PER_ROUND].v = rd < 12 ? 3.0f : 1.0f; g_rng = 555u + rd * 7919u; newGame(false, SM); G.autoplay = true; float died[MAXP]; for (int i = 0; i < MAXP; i++) died[i] = -1; int v0 = G.causeN[CA],r0 = G.causeN[C_ROCKET], np = 0, n = 0, gr = 0, hk = 0, climbs = 0; bool wasHk[MAXP] = {}; float near_ = 999, ysum = 0; const int seed0 = (int)G.roundSeed;
            for (int i = 0; i < MAXP; i++) if (G.pl[i].used) { np++; for (int j = 0; j < i; j++) if (G.pl[j].used) near_ = tmin(near_, len(G.dlt(G.pl[i].pos, G.pl[j].pos))); }
            for (int q = 0; q < 60 * 130 && G.rstate <= RS_PLAY && (int)G.roundSeed == seed0; q++) { G.update(1 / 60.0f, 0); for (int i = 0; i < MAXP; i++) { const Player& p = G.pl[i]; if (G.rstate != RS_PLAY || !p.used) continue; if (!p.alive && died[i] < 0) died[i] = G.playT; if (p.alive) { n++; gr += p.grounded; hk += p.hooked; ysum += p.pos.y; if (wasHk[i] && p.grounded) climbs++; wasHk[i] = p.hooked; } } }
            std::sort(died, died + MAXP); n = tmax(n, 1); LOG("SIM skill %d, %d players, %.0f m, %d trees, %d branches, nearest start %.0f m: died %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f, ended %.1f, winner %d, %d fell, %d to rockets | standing %d%%, on a rope %d%%, %d climbs, average height %.0f", G.skill, np, WORLD, (int)G.trees.size(), (int)G.limbs.size(), near_, died[0], died[1], died[2], died[3], died[4], died[5], died[6], died[7], G.playT, G.roundWinner, G.causeN[CA] - v0,G.causeN[C_ROCKET] - r0, gr * 100 / n, hk * 100 / n, climbs, ysum / n); }
        if (g_log) fclose(g_log); return 0; }
    typedef BOOL(WINAPI* DpiFn)(HANDLE); HMODULE u32dll = GetModuleHandleA("user32.dll"); DpiFn dpi = (DpiFn)(void*)GetProcAddress(u32dll, "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4); timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "multiplayer64"; RegisterClassExA(&wc); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "multiplayer64", "MULTIPLAYER64", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); const bool hidden = arg("--hidden") != 0;   /* self-test pictures: the window is never shown, and never touches the mouse */ if (hidden) { cfg.fullscreen = 0; g_focus = false; G.cageGod = true; } else ShowWindow(g_wnd, SW_SHOW); if (cfg.fullscreen) setFullscreen(true);
    if (arg("--lines")) cfg.lines = atoi(val("--lines", "0")); R.init(g_wnd, hi, arg("--validate") != 0, cfg.vsync != 0, cfg.lines); if (!arg("--mute")) A.init(cfg.volume / 100.0f); else { A.ok = false; A.volume = 0; } G.au = &A; G.menuWorld(); snprintf(G.myName, 16, "%s", cfg.name);
    G.autoplay = arg("--auto") != 0; int maxFrames = atoi(val("--frames", "0")); float maxSecs = (float)atof(val("--seconds", "0")); int shotEvery = atoi(val("--shotevery", "0")); const char* shot = val("--shot", "shot"); const bool poses = arg("--posetest") != 0, guns = arg("--guntest") != 0;
    int cliMode = -1; { const char* mn = val("--mode", ""); for (int m = 0; m < MODE_COUNT; m++) if (mn[0] && !_stricmp(mn, MODE_NAME[m])) cliMode = m; }   // --mode poplot: only that game, like the menu's level select
    if (arg("--ctf")) newGame(false, MODE_MURK, true); else if (arg("--host")) newGame(true, cliMode); else if (arg("--solo")) newGame(false, cliMode); else if (arg("--join")) { snprintf(G.myName, 16, "%s", cfg.name); G.startJoin(val("--join", "127.0.0.1")); }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); int frame = 0; double acc = 0, run = 0; int accN = 0; bool wasActive = G.active;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typedN = 0; g_wheel = 0; g_mx = g_my = 0; MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); }
        if (g_resized) { g_resized = false; R.dirty = true; } QueryPerformanceCounter(&t1); double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart; t0 = t1; run += el; acc += el; accN++; if (acc > .5) { g_fps = (float)(accN / acc); acc = 0; accN = 0; } float dt = clampf((float)el, .0001f, .05f); g_menuT += dt;
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); } if (g_hit[VK_F4]) g_stats = !g_stats; if (g_hit[VK_F1]) { g_panel = !g_panel; if (g_panel) { g_pgrp = G.rstate == RS_LOBBY || !G.active ? G_ALL : G.mode == MODE_MURK ? G_MURK : G.mode == MODE_POTARK ? G_POTARK : G.mode == MODE_TOWER ? G_TOWER : G.mode == MODE_TRAIN ? G_TRAIN : G.mode == MODE_LOT ? G_LOT : G.mode == MODE_MOON ? G_MOON : G.mode == MODE_FIST ? G_FIST : G.mode == MODE_CAGE ? G_CAGE : G.mode == MODE_DARK ? G_DARK : G.mode == MODE_JUNGLE ? G_JUNGLE : G.mode == MODE_RING ? G_RING : G_SKI; g_psel = 0; } }
        if (!wasActive && G.active) { g_menu = false; g_page = 0; g_edit = -1; g_black = 1; }
        if (wasActive && !G.active) { g_menu = true; g_page = 0; g_sel = 0; G.clearMatch(); G.mode = MODE_MURK; G.slope = 0; G.orbs.clear(); G.rstate = RS_LOBBY; G.menuWorld(); }
        wasActive = G.active; if (!G.active) g_menu = true; bool play = G.active && !g_menu;
        if (play && g_hit['L'] && G.role != R_CLIENT && !G.ctf && G.rstate == RS_PLAY && !G.sudden()) G.playT = T(T_SUDDEN) + .001f;   // debug: jump the clock to sudden death (the round's clock is the host's, and everyone follows it)
        if (play && g_hit['K']) {   // debug: kill every bot (the host owns the bots, so only the host or solo can)
            if (G.role == R_CLIENT) G.say("only the host can kill the bots"); else { int n = 0; for (int i = 0; i < MAXP; i++) if (G.pl[i].used && G.pl[i].bot && G.pl[i].alive && i != G.me) { G.hostKill(i, -1, C_DEBUG, V(rnd(-1, 1), .6f, rnd(-1, 1)), 0); n++; } G.say(n ? "debug: killed the bots" : "debug: no bots alive"); } }
        if (play && (g_hit[VK_ESCAPE] || (!g_focus && G.role == R_SOLO && !G.autoplay && maxSecs <= 0))) { g_menu = true; play = false; g_page = 0; g_sel = 0; g_hit[VK_ESCAPE] = false; } capture(play && g_focus && !hidden);
        F.clear(); Player& me = G.my(); float ty = tanf(cfg.fov * PI / 360), tx = ty * R.W / R.H; float sct = 1; S.H_ = R.H;
        if (play && G.rstate == RS_LOBBY && G.role != R_CLIENT && g_hit[VK_RETURN]) G.hostStart();

        // ---- controls
        if (play && !me.alive) {   // spectating: F flips first / third person; in third person the mouse swings the camera round them
            if (g_hit['F']) { g_specFps = !g_specFps; if (g_spec >= 0) { g_orbY = G.pl[g_spec].yaw; g_orbP = -.3f; } }
            if (!g_specFps) { float kk = 0.0011f * cfg.sens; g_orbY = wrapAngle(g_orbY + g_mx * kk); g_orbP = clampf(g_orbP - g_my * kk, -1.35f, 1.1f); } }
        Cmd c; memset(&c, 0, sizeof c); if (me.alive && !g_wasAlive) { g_yaw = me.yaw; g_pitch = G.mode == MODE_JUNGLE ? me.pitch : 0; g_stance = 0; g_weapon = W_RIFLE; g_scopeOn = false; g_black = .6f; } g_wasAlive = G.active && me.alive;
        if (play && me.alive) {
            if (cfg.toggleScope && G.mode != MODE_FIST) {   /* a block is always held, never toggled */ if (g_mbHit[1]) g_scopeOn = !g_scopeOn; } else g_scopeOn = g_mb[1];
            if (G.mode == MODE_MOON) {
                float kk = 0.0011f * cfg.sens; c.dyaw = g_mx * kk; c.dpitch = -g_my * kk;
                c.fwd = (float)(g_key['W'] - g_key['S']); c.side = (float)(g_key['D'] - g_key['A']); c.jump = g_hit[VK_SPACE]; c.sprint = g_key[VK_SHIFT]; c.fire = g_mb[0] || g_mbHit[0];
            } else if (G.mode == MODE_POTARK) {
                float kk = 0.0011f * cfg.sens * T(T_P_TURN) * lerpf(1, T(T_P_ZOOM), me.zoomF); c.dyaw = g_mx * kk; c.dpitch = -g_my * kk;
                c.fwd = (float)(g_key['W'] - g_key['S']); c.side = (float)(g_key['D'] - g_key['A']); c.up = (float)(g_key[VK_SPACE] - g_key[VK_CONTROL]); c.rollIn = (float)(g_key['E'] - g_key['Q']); c.boost = g_key[VK_SHIFT]; c.fire = g_mb[0] || g_mbHit[0]; c.scope = g_scopeOn;
            } else if (G.mode == MODE_SKI) {
                float kk = 0.0011f * cfg.sens * (me.scoped ? 1 / tmax(1.0f, g_zoomT * .62f) : 1.0f); g_yaw += g_mx * kk; g_pitch = clampf(g_pitch - g_my * kk, -1.5f, 1.5f);
                c.side = (float)(g_key['D'] - g_key['A']); c.fwd = (float)(g_key['W'] - g_key['S']); c.jumpHeld = g_key[VK_SPACE]; c.fire = g_mb[0] || g_mbHit[0]; c.scope = g_scopeOn; c.sprint = g_key[VK_SHIFT]; c.weapon = W_RIFLE;
                if (g_wheel && me.scoped) g_zoomI = (int)clampf((float)g_zoomI + (g_wheel > 0 ? 1 : -1), 0, 3); if (g_hit['T']) cfg.palette = (cfg.palette + 1) % 3; if (g_hit['V']) cfg.scopeSide ^= 1;
            } else {
                float kk = 0.0011f * cfg.sens * (me.scoped ? 1 / tmax(1.0f, g_zoomT * .62f) : me.aiming ? .8f : 1.0f); g_yaw += g_mx * kk; g_pitch = clampf(g_pitch - g_my * kk, -1.5f, 1.5f);
                c.fwd = (float)(g_key['W'] - g_key['S']); c.side = (float)(g_key['D'] - g_key['A']); c.sprint = g_key[VK_SHIFT] && (me.scoped || G.mode == MODE_TRAIN || G.mode == MODE_LOT || G.mode == MODE_FIST || G.mode == MODE_CAGE || G.mode == MODE_DARK || G.mode == MODE_JUNGLE || G.mode == MODE_RING); c.ski = g_key[VK_SHIFT]; c.hook = g_key['E'] && TB(T_M_ROPE); c.reel = g_key[VK_SPACE] && me.hooked; if (c.ski && g_stance) g_stance = 0; if (g_hit['C'] || g_hit[VK_CONTROL]) g_stance = g_stance == 1 ? 0 : 1; if (g_hit['Z'] || g_hit['X']) g_stance = g_stance == 2 ? 0 : 2; if (g_hit[VK_SPACE]) { g_stance = 0; if (!me.hooked) c.jump = true; } c.fire = g_mb[0] || g_mbHit[0]; c.scope = g_scopeOn; c.reload = g_hit['R']; c.jumpHeld = g_key[VK_SPACE]; c.gren = g_hit['G'];   // freight: shift runs (there's nothing to ski on). ctf: hold space for the soldier's jetpack, G throws a grenade
                if (g_hit['1']) g_weapon = 0; if (g_hit['2']) g_weapon = 1; if (g_hit['Q']) g_weapon ^= 1; if (g_wheel) { if (me.scoped) g_zoomI = (int)clampf((float)g_zoomI + (g_wheel > 0 ? 1 : -1), 0, 3); else g_weapon ^= 1; } if (g_hit['T']) cfg.palette = (cfg.palette + 1) % 3; if (g_hit['V']) cfg.scopeSide ^= 1;
            }
        }
        if (!G.spacey()) { float rk = G.recoil * (1 - expf(-dt * 16)); G.recoil -= rk; static float settle; if (!me.alive) settle = 0; settle += rk * .85f; float rb = settle * (1 - expf(-dt * 4.5f)); settle -= rb; float ryk = G.recoilYaw * (1 - expf(-dt * 16)); G.recoilYaw -= ryk; if (!G.autoplay) { g_pitch += rk - rb; g_yaw += ryk; } } else G.recoil = G.recoilYaw = 0;
        if (play && G.ctf) for (int q = 0; q < CL_COUNT; q++) if (g_hit[VK_F5 + q]) G.ctfWant = q;   // ctf: F5-F8 pick your class for when you next spawn
        if (!(play && G.ctf) || g_menu) g_loadout = false;
        else {   // ctf: N opens the loadout panel; while it's up the mouse and number keys drive it, and you can still walk
            if (g_hit['N']) { g_loadout = !g_loadout; if (g_loadout) { g_ldSel = G.ctfWant >= 0 ? G.ctfWant : me.cls; A.ui(S_UI, .4f, 1.6f); } else { G.ctfWant = g_ldSel; A.ui(S_UI, .4f, 1.1f); } g_ldYaw = g_yaw; g_ldPitch = g_pitch; g_ldWeapon = g_weapon; }
            if (g_loadout) {
                int was = g_ldSel; for (int q = 0; q < CL_COUNT; q++) if (g_hit['1' + q]) g_ldSel = q;
                if (g_hit[VK_LEFT] || g_hit[VK_UP] || g_wheel > 0) g_ldSel = (g_ldSel + CL_COUNT - 1) % CL_COUNT; if (g_hit[VK_RIGHT] || g_hit[VK_DOWN] || g_wheel < 0) g_ldSel = (g_ldSel + 1) % CL_COUNT; if (g_ldSel != was) A.ui(S_UI, .3f, 2.0f);
                g_yaw = g_ldYaw; g_pitch = g_ldPitch; g_weapon = g_ldWeapon; c.fire = false; c.scope = false; c.gren = false; c.reload = false; g_scopeOn = false;
                if (g_mbHit[0] || g_hit[VK_RETURN]) { G.ctfWant = g_ldSel; g_loadout = false; A.ui(S_CHING, .35f, 1.3f); }
            }
        }
        g_ctfOn = G.active && G.ctf; for (int q = 0; q < MAXP; q++) g_teamOf[q] = G.pl[q].team;
        c.yaw = g_yaw; c.pitch = g_pitch; c.stance = g_stance; c.weapon = G.mode == MODE_MURK ? g_weapon : W_RIFLE;
        LARGE_INTEGER pf0, pf1, pf2; QueryPerformanceCounter(&pf0); bool frozen = G.active && g_menu && G.role == R_SOLO; if (!frozen) G.update(dt, G.active ? &c : 0); QueryPerformanceCounter(&pf1); if (G.autoplay && me.alive) { g_yaw = me.yaw; g_pitch = me.pitch; }
        if (G.spacey() && me.alive) { g_yaw = me.yaw; g_pitch = me.pitch; }
        if (G.ringWarped) { G.ringWarped = false; g_yaw = me.yaw; g_pitch = 0; g_black = tmax(g_black, .45f); }   // bullseye: fell off and put back on the start pad, facing the middle again
        { static int lastRound = -99; if (G.roundNo != lastRound) { lastRound = G.roundNo; g_wasAlive = false; if (G.mode == MODE_SKI && me.alive) me.yaw = me.skiYaw; } }   // a new round: look the way you were put down
        bool onAir = G.active && G.rstate == RS_INTRO && G.rT <= T(T_STATIC) + .02f && G.rT > .06f;   // the TV station between games
        { static int last = -1; int beat = onAir ? tvStation(F.tv) : -1;   // three pips on READY?, the long tone on FIGHT!, hiss when the channel changes
          if (beat > last) { if (beat == 0 || beat == 5) A.ui(S_SNOW, .30f, beat ? 1.15f : 1.0f); else if (beat < 4) A.ui(S_PIP, .28f); else { A.ui(S_TONE, .30f); A.ui(S_SNOW, .12f, 1.6f); } } last = beat; }
        if (G.worldDirty) { G.worldDirty = false; R.setWorld(G.world); }

        // ---- the look of this game
        int md = G.active ? G.mode : MODE_MURK; bool cube = md == MODE_POTARK || md == MODE_MOON; g_moon = G.active && md == MODE_MOON;
        g_cubeL = cube ? G.cubeL : 0; g_tilt = md == MODE_SKI ? G.slope : 0; g_billTrees = md == MODE_SKI; g_fogStart = (float)cfg.fogStart;
        F.map = cube ? 2 : G.world.map; F.tilt = g_tilt; F.noTerrain = cube; F.jitter = (float)cfg.jitter; F.fogStart = g_fogStart; F.palette = cfg.palette; F.sky = G.envFlash;
        { float pp[8] = { (float)cfg.pDepth, (float)cfg.pGrad, (float)cfg.pDither, (float)cfg.pCell, cfg.pContrast / 100.0f, cfg.pBright / 100.0f, (float)cfg.pPoster, 0 }; memcpy(F.post, pp, sizeof pp); g_ropeGap = cfg.ropeGap / 100.0f; }
        g_fogD = (md == MODE_MURK ? T(T_M_FOG) : md == MODE_MOON ? T(T_O_FOG) : cube ? T(T_P_FOG) : md == MODE_TOWER ? T(T_T_FOG) : md == MODE_TRAIN ? T(T_R_FOG) : md == MODE_LOT ? T(T_L_FOG) : md == MODE_FIST ? T(T_B_FOG) : md == MODE_CAGE ? T(T_C_FOG) : md == MODE_DARK ? 90.0f : md == MODE_JUNGLE ? T(T_J_FOG) : md == MODE_RING ? T(T_G_FOG) : T(T_S_FOG)) *cfg.fogPct / 100.0f; g_far = tmax(78.0f, g_fogD * 2.8f + cfg.fogStart); g_gl = md == MODE_TOWER; g_railgun = md == MODE_POTARK; g_rpg = md == MODE_SKI || md == MODE_JUNGLE; g_bat = md == MODE_TRAIN; g_disc = md == MODE_MOON;
        g_lot = G.active && md == MODE_LOT; if (g_lot) F.map = 6;   // poplot: the parking lot
        g_hell = G.active && md == MODE_TOWER; if (g_hell) { F.map = 4; g_hellC = G.towerC; g_hellR = G.towerR; }   // spires is hell
        g_desert = G.active && md == MODE_TRAIN; if (g_desert) { F.map = 5; if (G.my().alive && G.my().grounded) G.shake = tmax(G.shake, .06f); }   // freight: the desert, and the car rumbling under your feet
        g_fist = G.active && md == MODE_FIST; if (g_fist) F.map = 7;   // punchbowl: the acid pool
        g_cage = G.active && md == MODE_CAGE; if (g_cage) { F.map = 8; F.palette += 10; }   // panoptik: the white room (palette + 10: post.frag leaves the corners white)
        g_dark = G.active && md == MODE_DARK; if (g_dark) F.map = 9;   // blackout: the sealed room, lit by nothing but its flashes. No palette pull either, so black stays black
        g_jungle = G.active && md == MODE_JUNGLE; if (g_jungle) { F.map = 10; F.noTerrain = true; }   // canopy: trees over nothing
        if (g_moon) F.map = 11;   // moons: deep space, with its own colours, so no palette pull either
        g_ring = G.active && md == MODE_RING; if (g_ring) { F.map = 12; F.noTerrain = true; g_fogStart = F.fogStart = tmax(g_fogStart, 30.0f); g_gl = g_railgun = g_rpg = g_bat = g_disc = false; }   // bullseye: blue pads in an indigo void, clear for the first 30 m at least
        F.death = g_fist || g_cage || g_dark || g_jungle || g_moon || g_ring ? 0: cfg.palPull / 100.0f;  // the AFR-32 pull (the post shader's spare slot). The palette has no purple, so punchbowl goes without: its fog would turn brown
        g_hot = g_fist ? smooth(0, 1.2f, G.suddenT()) : 0.0f; F.storm = g_jungle ? G.voidY() /* canopy: how high the void has come */ : md == MODE_MURK ? smooth(0, 4, G.suddenT()) : g_cage ? smooth(0, 1.2f, G.suddenT()) : g_dark && G.role == R_SOLO && !me.alive && G.rstate == RS_PLAY ? smooth(DEATHCAM - .5f, DEATHCAM + .5f, me.deadT) : 0.0f;   // sudden death: glowing gloves, and murk's thunderstorm. Blackout: the dead see a little in the dark, but only offline, where there's nobody to tell
        F.zap = G.active && md == MODE_MURK ? G.zap : 0.0f;  // lightning about to land near you
        F.mosh = onAir ? 3.0f : 0.0f;                  // the TV station between games (2 + strength; 0..1 is the death datamosh)

        // ---- picture
        if (poses) { if (!(guns ? gunPage(frame / 8, tx, ty) : posePage(frame / 8, tx, ty))) g_quit = true; }
        else if (G.active && G.rstate != RS_LOBBY) {
            bool dying = !me.alive && me.inRound && me.deadT < DEATHCAM && (G.rstate == RS_PLAY || G.rstate == RS_RESULT);   // first the death cam, moshed, then spectating
            bool spectating = !me.alive && !dying; static vec3 lastCam; static ViewDesc lastV; bool haveV = false;
            if (dying) { static int moshK = -1; int kk = (int)(me.deadT / .5f); F.mosh = (kk != moshK || me.deadT < .05f) ? 0.0f : 1.0f; moshK = kk; F.post[1] = 7; }   // datamosh the whole time, from a fresh keyframe every 500 ms, through the blood gradient
            if (spectating) { auto ok = [&](int i) { return i >= 0 && i < MAXP && i != G.me && G.pl[i].used && G.pl[i].alive; }; if (!ok(g_spec) || (play && g_mbHit[0])) { int st = g_spec; g_spec = -1; for (int d = 1; d <= MAXP; d++) { int i = ((st < 0 ? 0 : st) + d) % MAXP; if (ok(i)) { g_spec = i; break; } } } } else g_spec = -1;
            g_zoomT = ZOOMS[g_zoomI]; g_zoom = damp(g_zoom, g_zoomT, 16, dt); g_scopeF = damp(g_scopeF, !spectating && (me.scoped || me.aiming) ? 1.0f : 0.0f, 16, dt);
            if (cube) {
                const Player& w = spectating && g_spec >= 0 ? G.pl[g_spec] : me; float zf = lerpf(1, T(T_P_ZOOM), spectating ? 0 : me.zoomF);
                bool moon = md == MODE_MOON;
                auto lollOri = [](Xf& o, float at) { vec3 a = deathLoll(at), u = o.y; o.x = rotAxis(o.x, u, a.y); o.z = rotAxis(o.z, u, a.y); vec3 r = o.x; o.y = rotAxis(o.y, r, a.z); o.z = rotAxis(o.z, r, a.z); vec3 f = -o.z; o.x = rotAxis(o.x, f, a.x); o.y = rotAxis(o.y, f, a.x); };
                if (moon && dying) {   // the death cam: riding your own body as it tumbles off
                    vec3 cam = G.eye(me); for (size_t q = G.corpses.size(); q-- > 0;) if (G.corpses[q].who == G.me && G.corpses[q].rag.on) { const Rag& rg = G.corpses[q].rag; cam = rg.p[2] + norm(rg.p[2] - rg.p[1]) * .25f; break; }
                    Xf o = me.ori; float t = clampf(me.deadT / .6f, 0, 1); if (G.killCause == C_ORBIT && !G.orbs.empty()) {   // thrown into orbit: from above your own body, looking back down at the moon falling away
                        vec3 out = norm(G.dlt(cam, G.orbs[0].c)), side = norm(o.x - out * dot(o.x, out)), fw = norm(mix(-o.z, norm(cross(out, side) * .55f - out), smooth(.05f, .8f, me.deadT))); vec3 x = norm(cross(fw, me.upV * (1 - t) + cross(out, side) * t + out * .2f)); o.x = x; o.z = -fw; o.y = cross(o.z, o.x); cam = cam - fw * (2.6f * smooth(.05f, .5f, me.deadT)); lollOri(o, tmax(0.0f, me.deadT - .8f)); oriView(F.view[0], cam, o, tx, ty); haveV = true; }
                    vec3 f = -o.z; if (!haveV) { o.x = rotAxis(o.x, f, t * .9f); o.y = rotAxis(o.y, f, t * .9f); lollOri(o, me.deadT - .35f); oriView(F.view[0], cam, o, tx, ty); haveV = true; } }
                else if (dying) { Xf o = me.ori; lollOri(o, me.deadT); oriView(F.view[0], me.pos + o.z * (me.deadT * .8f), o, tx, ty); haveV = true; }   // potark: drifting back from where you came apart
                else if (!spectating) { vec3 cam = moon ? G.eye(me) : me.pos; if (G.shake > 0) cam = cam + me.ori.x * (sinf(G.now * 71) * .03f * G.shake) + me.ori.y * (sinf(G.now * 83) * .03f * G.shake);
                    if (moon && me.grounded) { float hs = len(me.vel); g_bobA = damp(g_bobA, clampf(hs / 9, 0, 1) * .75f, 6, dt); if (hs > .3f) g_bobT += dt * 2 * PI * lerpf(.95f, 1.35f, clampf(hs / 12, 0, 1)); cam = cam + me.upV * (-fabsf(cosf(g_bobT)) * .035f * g_bobA + .03f * g_bobA); } else if (moon) g_bobA = damp(g_bobA, 0, 6, dt);
                    oriView(F.view[0], cam, me.ori, tx * zf, ty * zf); haveV = true; }
                else if (g_spec >= 0 && g_specFps) { oriView(F.view[0], moon ? G.eye(w) : w.pos, w.ori, tx, ty); haveV = true; }   // through their eyes
                else if (moon && !G.orbs.empty()) {   // swung round them, but with their up as up; nobody left to watch: a slow look round the whole moon
                    static vec3 sx = { 1, 0, 0 }; bool one = g_spec >= 0; vec3 U = one ? w.upV : V(0, 1, 0), oc = G.orbs[0].c; sx = sx - U * dot(sx, U); sx = len(sx) > .01f ? norm(sx) : norm(cross(U, V(.3f, .2f, 1))); Xf B; B.x = sx; B.y = U; B.z = cross(sx, U);
                    Xf L = xfLook(V(0, 0, 0), one ? g_orbY : G.now * .12f, one ? g_orbP : -.35f), o; o.x = rot(B, L.x); o.y = rot(B, L.y); o.z = rot(B, L.z); vec3 cam = one ? w.pos + U * .6f + o.z * 4.6f : oc + o.z * (G.orbs[0].r * 2.6f + 6);
                    vec3 d = G.dlt(cam, oc); float l = len(d), lo = G.orbs[0].r + .4f; if (l < lo) cam = oc + d * (lo / tmax(l, .1f)); oriView(F.view[0], cam, o, tx, ty); haveV = true; }
                else if (g_spec >= 0) { vec3 cam = w.pos - dirFrom(g_orbY, g_orbP) * 5.0f; buildView(F.view[0], cam, g_orbY, g_orbP, 0, tx, ty, false); haveV = true; }   // swung round them
                if (!haveV) { if (lastV.zf > 0) F.view[0] = lastV; else oriView(F.view[0], V(G.cubeL * .5f, G.cubeL * .5f, G.cubeL * .5f), me.ori, tx, ty); } F.view[1] = F.view[0]; lastV = F.view[0];
                g_hideWho = spectating && g_spec >= 0 && g_specFps ? g_spec : -1; g_handWho = g_hideWho >= 0 ? g_hideWho : G.me; S.cubeWorld(F, G, !spectating || g_hideWho >= 0);
                if (moon) { F.flash = 0; for (size_t i = 0; i < G.flashes.size(); i++) { float d = len(G.dlt(G.flashes[i].p, F.view[0].cam)); if (d < 3) F.flash = tmax(F.flash, expf(-G.flashes[i].age * 35)); }
                    if (me.alive && !dying && !spectating) S.hands(F, me, F.view[0].cam, g_bobT, g_bobA, 0, 0, 0, false); else if (spectating && g_spec >= 0 && g_specFps) S.hands(F, G.pl[g_spec], F.view[0].cam, 0, 0, 0, 0, 0, false); }
            } else {
                float sp = sqrtf(me.vel.x * me.vel.x + me.vel.z * me.vel.z) * (me.grounded ? 1 : 0); g_bobA = damp(g_bobA, md == MODE_SKI ? 0.0f : clampf(sp / 9, 0, 1) * .75f * (me.scoped || me.aiming ? .25f : 1.0f), 6, dt);   // the view and gun bob: its own slow, steady rhythm (about two steps a second, a little quicker flat out), not tied to how fast the legs go
                if (sp > .3f) g_bobT += dt * 2 * PI * lerpf(.95f, 1.35f, clampf(sp / 12, 0, 1)); static float py, pp; float dy = wrapAngle(me.yaw - py), dpp = me.pitch - pp; py = me.yaw; pp = me.pitch; g_lagY = damp(g_lagY, clampf(dy * 1.5f, -.08f, .08f), 12, dt); g_lagP = damp(g_lagP, clampf(dpp * 1.5f, -.08f, .08f), 12, dt);
                vec3 cam; float yaw, pit, roll = 0;
                if (dying) {   // the death cam (as in murk): the eye rides your ragdoll's head, or the skull if you came apart, and rolls over as it goes down
                    float t = clampf(me.deadT / .55f, 0, 1); t *= t; cam = G.eye(me); yaw = me.yaw; pit = me.pitch; float gy = G.world.below(me.pos + V(0, .5f, 0)); if (gy < me.pos.y - 3) gy = me.pos.y;
                    const vec3* follow = 0; for (size_t q = G.corpses.size(); q-- > 0;) if (G.corpses[q].who == G.me && G.corpses[q].rag.on) { follow = &G.corpses[q].rag.p[2]; break; }
                    if (!follow) for (size_t q = G.gibs.size(); q-- > 0;) if (G.gibs[q].who == G.me && G.gibs[q].mesh == M_SKULL) { follow = &G.gibs[q].p; break; }
                    if (follow) { vec3 tgt = *follow + V(0, .45f, 0); float ft = clampf(me.deadT / .25f, 0, 1); cam = cam + delta(tgt, cam) * ft; } else cam.y = lerpf(cam.y, gy + .24f, t);
                    if (md == MODE_FIST) cam.y = tmax(cam.y, .3f);   /* the body sinks, the camera stays on the surface */
                    vec3 lo = deathLoll(me.deadT - .35f); cam.y += tmax(0.0f, me.deadT - .35f) * .18f;
                    roll = t * .9f + lo.x; yaw = wrapAngle(yaw + lo.y); pit = lerpf(pit, .12f, t) + lo.z; cam = canon(cam);
                } else if (!spectating) {
                    cam = G.eye(me); yaw = me.yaw; pit = me.pitch; static float skiRoll, skiDip; float hsp = sqrtf(me.vel.x * me.vel.x + me.vel.z * me.vel.z);
                    if (md == MODE_SKI) { skiRoll = damp(skiRoll, clampf(c.side * hsp * .004f, -.1f, .1f), 5, dt); roll += skiRoll; }
                    else { skiDip = damp(skiDip, me.skiing && me.grounded ? .28f : 0, 8, dt); skiRoll = damp(skiRoll, me.skiing ? clampf(-wrapAngle(yawOf(me.vel) - me.yaw) * hsp * .01f, -.12f, .12f) : 0, 5, dt); cam.y += -fabsf(cosf(g_bobT)) * .035f * g_bobA + .03f * g_bobA - skiDip; roll += skiRoll; }
                    float gnd = G.world.below(cam + V(0, .3f, 0)) + .22f; if (cam.y < gnd && gnd > cam.y - 1) cam.y = gnd;
                    if (G.shake > 0) { yaw += sinf(G.now * 71) * .006f * G.shake; pit += sinf(G.now * 83) * .006f * G.shake; }
                } else if (g_spec >= 0 && g_specFps) {   // spectating, through their eyes: what they see, their hands and all
                    const Player& w = G.pl[g_spec]; cam = G.eye(w); yaw = w.yaw; pit = w.pitch; if (md == MODE_SKI) roll = 0;
                } else if (g_spec >= 0) {   // spectating, third person: a camera the mouse swings round them
                    const Player& w = G.pl[g_spec]; yaw = g_orbY; pit = g_orbP; vec3 back = dirFrom(yaw, pit) * -3.8f + V(0, .5f, 0); if (g_dark || md == MODE_JUNGLE) { float ht = G.world.trace(G.eye(w), back, true, 0); back = back * clampf(ht - (ht < 1 ? .12f : .0f), .05f, 1); } /* stay in the room, and out of the trees */ cam = G.eye(w) + G.untilt(back); float gnd = G.world.below(cam + V(0, .3f, 0)) + .4f; if (cam.y < gnd) cam.y = gnd; cam = canon(cam);
                } else { cam = lastCam; yaw = g_yaw; pit = -.1f; if (len(cam) < .001f) { cam = V(256, 0, 256); cam.y = G.world.height(256, 256) + 6; } }
                lastCam = cam;
                static float pz; pz = damp(pz, !spectating && me.aiming ? 1.0f : 0.0f, 14, dt); float zm = 1 - .18f * pz; buildView(F.view[0], cam, yaw, pit, roll, tx * zm, ty * zm, false); F.view[1] = F.view[0]; F.flash = 0; for (size_t i = 0; i < G.flashes.size(); i++) { float d = len(G.dlt(G.flashes[i].p, cam)); if (d < 3) F.flash = tmax(F.flash, expf(-G.flashes[i].age * 35)); }
                if (!spectating && me.scoped && g_scopeF > .7f) { F.scope = true; F.scopeX = R.W * (cfg.scopeSide ? .73f : .5f); F.scopeY = R.H * (cfg.scopeSide ? .47f : .5f); sct = R.SR * ty / (R.H * .5f) / g_zoom; vec3 sw = G.autoplay ? V(0, 0, 0) : G.swayOf(me); buildView(F.view[1], G.eye(me), me.yaw + sw.x, me.pitch + sw.y, 0, sct, sct, true); F.snow = tmax(0.0f, 1 - g_scopeF) * 1.5f; }
                if (md == MODE_FIST) F.view[0].cam.y = F.view[1].cam.y = tmax(F.view[0].cam.y, .25f);   /* never look from under the acid */
                bool eyes = spectating && g_spec >= 0 && g_specFps; g_hideWho = eyes ? g_spec : -1; g_handWho = eyes ? g_spec : G.me; g_shotsOf = spectating ? g_spec : G.me;
                S.world(F, G, !spectating || eyes, sct); if (me.alive) S.hands(F, me, cam, g_bobT, g_bobA, g_lagY, g_lagP, g_scopeF, cfg.scopeSide != 0); else if (eyes) S.hands(F, G.pl[g_spec], cam, 0, 0, 0, 0, 0, cfg.scopeSide != 0);
            }
            g_black = tmax(0.0f, g_black - dt * 1.4f); F.black = tmax(F.black, g_black); if (dying) F.black = tmax(F.black, smooth(DEATHCAM - .6f, DEATHCAM, me.deadT));   // the death cam fades out, then spectating fades in
            { static float lastB = 0; float b = F.black; if (F.mosh > .98f && F.mosh < 1.5f) F.black = lastB >= .999f ? 1.0f : 1 - (1 - b) / (1 - lastB); lastB = b; }   /* moshed pixels are last frame's, already faded: only add this frame's step */
            if (dying) g_black = tmax(g_black, smooth(DEATHCAM - .6f, DEATHCAM, me.deadT));
            if (!g_menu) hud(me, sct, !me.alive);
            A.breath = me.alive && me.scoped ? (me.holding ? 0 : .8f + (1 - me.breath)) : 0; A.rain = md == MODE_MURK ? G.rainAmt : md == MODE_TRAIN ? .35f : 0; A.statik = G.statik;   // freight: the rain bed doubles as wind and wheels on the rails
            A.ski = me.alive && md == MODE_SKI && me.grounded ? clampf(len(me.vel) / 25, 0, 1.2f) * .35f : me.alive && me.skiing && me.grounded ? clampf(len(me.vel) / 18, 0, 1.2f) * .35f : md == MODE_TRAIN ? .22f : 0; A.windK = md == MODE_SKI || md == MODE_TRAIN ? 1.8f : cube || md == MODE_CAGE ? .4f : md == MODE_DARK ? .2f : 1.0f;
        } else {   // title and lobby: a flat snowfield in black fog, all eight making snow angels in a ring, the camera circling slowly overhead
            float t = g_menuT; vec3 C = V(256, 0, 256), cam = C + V(cosf(t * .06f) * 6.5f, 5.2f + sinf(t * .13f) * .6f, sinf(t * .06f) * 6.5f), to = delta(C, cam);
            F.map = 3; g_bat = g_desert = g_gl = g_railgun = g_rpg =g_hell = g_disc = g_lot = g_fist = g_cage = g_dark = g_jungle = g_ring = false; F.palette = cfg.palette; g_fogD = 22; g_fogStart = 0; F.fogStart = 0; g_far = 80;
            buildView(F.view[0], cam, yawOf(V(to.x, 0, to.z)), atan2f(to.y, sqrtf(to.x * to.x + to.z * to.z)), 0, tx * .85f, ty * .85f, false); F.view[1] = F.view[0]; S.world(F, G, false, 1); S.snowAngels(F, G.world, C, t); g_black = tmax(0.0f, g_black - dt); F.black = g_black;
            A.breath = 0; A.rain = 0; A.ski = A.statik = 0; A.windK = .6f; G.rainAmt = 0;
            if (G.active && !g_menu) hud(me, 1, true);
        }
        F.time = (G.active ? G.now : g_menuT) + 20; if (poses) { F.black = 0; if (frame % 8 == 6) snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%02d.bmp", g_dir, shot, frame / 8); } else if (g_menu) updateMenu(); else panel();
        if (g_stats) { Ui u = { &F.ui, R.W, R.H }; u.textf(14, R.H * .5f, AMBER, 1, 0, "%.0f fps  gpu %.2f ms  %s", g_fps, R.gpuMs, R.props.deviceName); }
        static const bool endTest = arg("--cageend") != 0; static float endT = 0; static int endN = 0;   // self-test: everybody but us drops dead at 14 s, then a picture every so often of what the winner sees
        if (endTest) { if (G.rstate == RS_PLAY && G.playT > 14) for (int i = 0; i < MAXP; i++) if (i != G.me && G.pl[i].used && G.pl[i].alive) G.hurtMine(i, 1000, C_SHOT);
            if (G.rstate == RS_RESULT) { endT += dt; static const float AT[8] = { .1f, .35f, .6f, .85f, 1.2f, 1.7f, 2.4f, 3.2f }; if (endN < 8 && endT > AT[endN]) { snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, endN++); LOG("cageend: %.2f s, %d balls left, %d parts", endT, (int)G.cshots[G.me].size(), (int)G.parts.size()); } } }
        static const bool orbitTest = arg("--orbitshots") != 0; static float orbT = 0; static int orbN = 0;   // self-test: moons, we get launched at 3 s; pictures of the way up, then of watching the others, then of the sudden death
        if (orbitTest && G.active && G.rstate == RS_PLAY && orbN < 16) { if (me.alive && G.playT > 3) G.hostKill(G.me, -1, C_ORBIT, norm(cross(me.upV, me.ori.x)), 0); if (!me.alive) { orbT += dt; static const float AT[16] = { .15f, .4f, .7f, 1.1f, 1.6f, 2.1f, 3.2f, 4, 5, 6, 7, 8, 9, 10, 11, 12 }; if (orbN == 9) g_specFps = false; if (orbN == 12 && !G.sudden()) G.playT = T(T_SUDDEN) + 12; if (orbT > AT[orbN]) snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, orbN++); } }
        static const bool skyTest = arg("--skyshots") != 0; static int skyN = 0, skyW = 0, skyLast = -1;   // self-test: moons, each of the three sets of colours: the giant, the small planet, the galaxy's core, the sun
        if (skyTest && G.active && G.rstate == RS_PLAY && me.alive && skyN < 12 && !G.orbs.empty()) {
            if (skyW == 0) { do G.roundSeed++; while (G.heavens().scheme != skyN / 4); if (skyN % 4) { /* the same sky for all four */ G.roundSeed = (u32)skyLast; } else skyLast = (int)G.roundSeed; }
            Game::Heavens H = G.heavens(); vec3 to = skyN % 4 == 0 ? H.giant : skyN % 4 == 1 ? H.small_ : skyN % 4 == 2 ? H.core : H.sun, n = norm(norm(cross(to, V(.3f, 1, .2f))) + to * .45f); me.pos = G.orbs[0].c + n * (G.orbs[0].r + .9f); G.moonPlace(G.me, 0);
            vec3 f = norm(to - n * dot(to, n)); me.ori.x = norm(cross(f, n)); me.ori.y = n; me.ori.z = -f; G.moonLook(G.me, 0, .25f);
            if (++skyW == 5) { skyW = 0; LOG("sky %d: colours %d, gpu %.2f ms", skyN, H.scheme, R.gpuMs); snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, skyN++); } }
        static const bool warnTest = arg("--warnshots") != 0; static int warnN = 0; static bool warnSet = false;   // self-test: moons, one frisbee at a time put somewhere known; does the wedge show when it should, and point the right way?
        static const bool hudTest = arg("--hudshots") != 0; if (hudTest || warnTest) R.shotHud = true;   // self-test: pictures with the HUD on; halfway through, the debug panel comes up (the most text there ever is)
        if (hudTest) { if (frame == 700) { g_panel = true; g_pgrp = G_FIST; } if (frame % 100 == 0) LOG("hud: %d ui vertices, %.1f of %.0f MB, %.1f fps, gpu %.2f ms", (int)F.ui.size(), F.ui.size() * sizeof(UiV) / 1048576.0f, Renderer::DYN_BYTES / 1048576.0f, g_fps, R.gpuMs); }
        if (warnTest && G.active && G.rstate == RS_PLAY && G.playT > 1.5f && me.alive && warnN < 8 && !G.orbs.empty()) {
            struct Case { float deg, dist, side; int want; }; static const Case CS[8] = { { 180, 25, 0, 1 }, { 90, 15, 0, 1 }, { -90, 8, 0, 1 }, { -135, 10, 0, 1 }, { 180, 45, 0, 0 } /* too far */, { 180, 20, 1.6f, 0 } /* not in line */, { 0, 12, 0, 0 } /* in plain sight */, { 180, -20, 0, 0 } /* going away */ }; const Case& c = CS[warnN]; const Orb& o = G.orbs[0];
            if (warnSet) { float an[16], am[16]; int n = G.moonThreats(me, F.view[0].tx, F.view[0].ty, an, am, 16); bool ok = n == c.want && (!n || fabsf(wrapAngle(an[0] - c.deg * PI / 180)) < .25f); LOG("warn %d: from %.0f deg, %.0f m, %.1f m aside: %d wedges at %.0f deg, %s", warnN, c.deg, c.dist, c.side, n, n ? an[0] * 180 / PI : 0.0f, ok ? "ok" : "WRONG"); snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, warnN++); warnSet = false; G.discs.clear(); }
            else { G.discs.clear(); me.nextFire = G.now + 9; vec3 up = norm(G.dlt(me.pos, o.c)), f = cross(up, me.ori.x), from = f * cosf(c.deg * PI / 180) + me.ori.x * sinf(c.deg * PI / 180), n = norm(cross(up, from * -1.0f)); up = norm(up + n * (c.side / o.r)); n = norm(n - up * dot(n, up)); G.addDisc(1, n, rotAxis(up, n, -c.dist / o.r), .7f); warnSet = true; } }
        static const bool jungleTest = arg("--jungleshots") != 0; static float junT = 0; static int junN = 0;   // self-test: canopy, the drop, then we're put down by the void and taken, then watching the others from outside, then the void coming up
        if (jungleTest && G.active && G.rstate == RS_PLAY && junN < 20) { junT += dt; if (junN >= 3 && me.alive) { me.hooked = me.flying = false; me.hookCd = 1; me.pitch = junN < 5 ? -.75f : -.2f; if (junN == 3 && me.pos.y > 17) { me.pos.y = 16; me.vel = V(0, 0, 0); } } if (junN > 7) { g_specFps = false; g_orbY += dt * .5f; g_orbP = junN & 1 ? -.55f : .15f; }
            if (junN == 13 && !G.sudden()) G.playT = T(T_SUDDEN) + 16; float every = junN < 4 ? .7f : junN < 8 ? .25f : 1.0f; if (junT > every) { junT = 0; snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, junN++); } }
        static const bool ringTest = arg("--ringshots") != 0; static float rgT = 0; static int rgN = 0;   // self-test: bullseye. The start, then from high above the ring, from the rim, close to some pads, a fall, the goal, and the sudden death
        if (ringTest && G.active && G.mode == MODE_RING && G.rstate == RS_PLAY && rgN < 16) { rgT += dt; R.shotHud = rgN == 0;
            if (rgN >= 1 && rgN <= 5) { static const vec3 AT[5] = { { 0, 118, 1 }, { 60, 70, 60 }, { 96, 9, 20 }, { 50, 5, 12 }, { 20, 7, -16 } }; vec3 cm = V(Game::RING_C, Game::RING_Y, Game::RING_C) + AT[rgN - 1], to = V(Game::RING_C, Game::RING_Y + (rgN == 1 ? 0.0f : 1.0f), Game::RING_C) - cm; buildView(F.view[0], cm, yawOf(V(to.x, 0, to.z)), atan2f(to.y, sqrtf(to.x * to.x + to.z * to.z)), 0, tx, ty, false); F.view[1] = F.view[0]; for (int m = 0; m < M_COUNT; m++) F.inst[0][m].clear(); F.fx[0].clear(); F.lights[0].clear(); g_hideWho = -1; S.world(F, G, false, 1); }
            if (rgN == 9 && !G.sudden()) G.playT = T(T_SUDDEN) + 7; if (rgN >= 9 && rgN < 13) { vec3 cm = V(Game::RING_C + 40, Game::RING_Y + 38, Game::RING_C + 40), to = V(Game::RING_C, Game::RING_Y, Game::RING_C) - cm; buildView(F.view[0], cm, yawOf(V(to.x, 0, to.z)), atan2f(to.y, sqrtf(to.x * to.x + to.z * to.z)), 0, tx, ty, false); F.view[1] = F.view[0]; for (int m = 0; m < M_COUNT; m++) F.inst[0][m].clear(); F.fx[0].clear(); F.lights[0].clear(); g_hideWho = -1; S.world(F, G, false, 1); }
            float every = rgN < 6 ? .5f : rgN < 9 ? 1.5f : 2.5f; if (rgT > every) { rgT = 0; snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, rgN++); } }
        static const bool flashTest = arg("--flashshots") != 0; static float flashT = 0; static int flashN = 0; flashT -= dt;   // self-test: a picture whenever something lights blackout up
        if (flashTest && G.active && G.rstate == RS_PLAY && (G.roundNo & 1) && G.playT > 8 && !G.sudden()) G.playT = T(T_SUDDEN) + .001f;   // every other round goes to the strobes early
        if (flashTest && flashT <= 0 && G.active && G.rstate == RS_PLAY && G.playT > 2) { int pn; bool lit = G.darkPulse(pn) > .75f; for (size_t i = 0; i < G.flashes.size(); i++) lit |= G.flashes[i].age < .05f; if (lit) { flashT = 1.5f; snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, 9000 + flashN++); } }
        static const bool hotTest = arg("--hotshots") != 0; static float hotT = 0; static int hotN = 0; hotT -= dt;   // self-test: punchbowl put straight into sudden death, a picture whenever a glove flies past close by
        if (hotTest && G.active && G.rstate == RS_PLAY && hotN < 12) { if (!G.sudden()) G.playT = T(T_SUDDEN) + 1.5f; if (hotT <= 0) for (int i = 0; i < MAXP; i++) { const Player& p = G.pl[i]; if (!p.used || !p.alive || p.fistS != 1 || p.fistGo < 1.5f) continue; vec3 r = vrel(p.fistP, F.view[0].cam); float z = dot(r, F.view[0].f); if (z < 2 || z > 16 || fabsf(dot(r, F.view[0].r)) > z * F.view[0].tx * .8f) continue; hotT = .6f; snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, hotN++); break; } }
        if (shotEvery && frame && frame % shotEvery == 0)snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, frame); if (g_hit[VK_F12]) { static int sn; snprintf(R.shotPath, sizeof R.shotPath, "%sscreenshot_%u_%d.bmp", g_dir, (u32)GetTickCount(), sn++); }
        static const bool perfTest = arg("--perf") != 0; if (perfTest) {   // self-test: where the time goes, a line every four seconds of play (run it with --novsync)
            QueryPerformanceCounter(&pf2); static double up = 0, bd = 0, tot = 0, gp = 0; static std::vector<float> fr; static size_t balls = 0, fxn = 0; static float bdMost = 0, upMost = 0; double k = 1000.0 / fq.QuadPart, a = (pf1.QuadPart - pf0.QuadPart) * k, b = (pf2.QuadPart - pf1.QuadPart) * k;
            if (G.active && G.rstate == RS_PLAY && frame > 200) { up += a; bd += b; upMost = tmax(upMost, (float)a); bdMost = tmax(bdMost, (float)b); tot += el * 1000; gp += R.gpuMs; fr.push_back((float)el * 1000); if (g_shotsOf >= 0) balls = tmax(balls, G.cshots[g_shotsOf].size()); fxn = tmax(fxn, F.fx[0].size());
                if (tot > 4000) { size_t n = fr.size(); std::sort(fr.begin(), fr.end()); LOG("perf %-9s at %3.0f s: %4.0f fps, slowest 1%% %.2f ms, worst %.2f | game %.2f (worst %.2f), scene %.2f (worst %.2f), gpu %.2f ms | %d balls, %d fx vertices", MODE_NAME[G.mode], G.playT, n * 1000 / tot, fr[n * 99 / 100], fr[n - 1], up / n, upMost, bd / n, bdMost, gp / n, (int)balls, (int)fxn); up = bd = tot = gp = 0; upMost = bdMost = 0; balls = fxn = 0; fr.clear(); } } }
        static const int lookTest = arg("--menushots") ? 1 : arg("--ctfshots") ? 2 : arg("--hudpics") ? 3 : 0; if (lookTest) {   // self-tests: every kind of display there is, with a picture of each
            R.shotHud = true; if (lookTest == 1) { g_page = frame < 300 ? 0 : frame < 400 ? 1 : 2; g_sel = frame < 300 ? 1 : 4; }
            if (lookTest == 2 && frame == 700) { g_loadout = true; g_ldSel = 1; } if (lookTest == 2 && frame == 900) { g_loadout = false; g_key[VK_TAB] = true; } }
        if (G.active || g_menu || g_panel || !g_texts.empty()) Ui::flush(F.ui, R.W, R.H);
        R.draw(F);
        frame++; if ((maxFrames && frame >= maxFrames) || (maxSecs > 0 && run >= maxSecs)) g_quit = true; if (IsIconic(g_wnd)) Sleep(15);
    }
    LOG("ran %d frames, validation errors %d", frame, g_validationErrors); for (int i = 0; i < MAXP; i++) if (G.pl[i].used) LOG("stars %-15s %d", G.pl[i].name, G.pl[i].stars);
    if (!maxFrames && maxSecs <= 0) { saveCfg(); saveTune(); } G.leave(); capture(false); A.shutdown(); R.shutdown(); DestroyWindow(g_wnd); WSACleanup(); timeEndPeriod(1); LOG("clean exit"); if (g_log) fclose(g_log); return g_validationErrors ? 2 : 0;
}
