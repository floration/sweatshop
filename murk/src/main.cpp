// MURK - thick fog, seamless hills, thermal scopes, one bullet.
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
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "MURK", MB_ICONERROR | MB_OK); ExitProcess(1); }

struct Config { float sens; int fov, volume, bots, skill, fullscreen, vsync, lines, palette, scopeSide, toggleScope; char name[16], ip[64]; };
static Config cfg = { 1.0f, 60, 80, 7, 1, 1, 1, 360, 0, 0, 0, "", "127.0.0.1" };
static char g_dir[MAX_PATH];
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%smurk.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); DWORD n = sizeof cfg.name; char u[64] = "player"; n = sizeof u; GetUserNameA(u, &n); snprintf(cfg.name, sizeof cfg.name, "%.15s", u); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(fov) I(volume) I(bots) I(skill) I(fullscreen) I(vsync) I(lines) I(palette) I(scopeSide) I(toggleScope) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v); if (!strcmp(k, "name")) snprintf(cfg.name, 16, "%.15s", v); if (!strcmp(k, "ip")) snprintf(cfg.ip, 64, "%.63s", v); }
#undef I
    fclose(f); cfg.sens = clampf(cfg.sens, .05f, 10); cfg.fov = (int)clampf((float)cfg.fov, 45, 85); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.bots = (int)clampf((float)cfg.bots, 0, 15); cfg.skill = (int)clampf((float)cfg.skill, 0, 2); cfg.palette = (int)clampf((float)cfg.palette, 0, 2); if (cfg.lines != 270 && cfg.lines != 540) cfg.lines = 360;
}
static void saveCfg() { char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "name %s\nip %s\nsens %.2f\nfov %d\nvolume %d\nbots %d\nskill %d\nfullscreen %d\nvsync %d\nlines %d\npalette %d\nscopeSide %d\ntoggleScope %d\n", cfg.name[0] ? cfg.name : "player", cfg.ip, cfg.sens, cfg.fov, cfg.volume, cfg.bots, cfg.skill, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.palette, cfg.scopeSide, cfg.toggleScope); fclose(f); }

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
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; else if (k == VK_LEFT || k == VK_RIGHT || k == VK_BACK) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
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
static bool g_menu = true, g_stats; static int g_page, g_sel, g_edit = -1; static int g_stance; static float g_yaw, g_pitch, g_zoomT = 6, g_zoom = 6, g_scopeF, g_bobT, g_bobA, g_lagY, g_lagP, g_black = 1, g_fps, g_menuT; static int g_weapon; static bool g_scopeOn, g_wasAlive; static int g_stage = -1;
static const float ZOOMS[4] = { 3, 6, 10, 16 }; static int g_zoomI = 1;

static void newSeedGame(bool host) { u32 s = (u32)GetTickCount() * 2654435761u ^ 0x5bd1e995u; if (!s) s = 1; snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "player"); G.nbots = cfg.bots; G.skill = cfg.skill; G.startLocal(host, s); g_menu = false; g_black = 1; }

static void updateMenu(float dt) {
    (void)dt; enum { RESUME, SOLO, HOST, JOIN, OPTIONS, LEAVE, QUIT }; Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 700 ? 2 : 1; float W = (float)R.W, H = (float)R.H, x = floorf(W * .075f), y; POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale }; static POINT lastC; bool moved = c.x != lastC.x || c.y != lastC.y; lastC = c;
    if (G.active) u.rect(0, 0, W, H, C(0, 0, 0, .55f));
    u.text(x, floorf(H * .13f), "MURK", BONE, 7 * k); u.rect(x, floorf(H * .13f) + 56 * k, 41.0f * 4 * k, (float)k, fade(LAMP, .8f)); u.text(x, floorf(H * .13f) + 63 * k, "one bullet. look through the glass.", ASH, k); y = floorf(H * .42f);
    char it[12][96]; int id[12], n = 0; auto add = [&](int i, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(it[n], 96, f, a); va_end(a); id[n++] = i; }; static const char* SK[3] = { "dull", "wary", "cruel" }; static const char* PX[3] = { "coarse", "normal", "fine" }; int px = cfg.lines == 270 ? 0 : cfg.lines == 540 ? 2 : 1; const char* cur = ((int)(g_menuT * 2) & 1) ? "_" : " ";
    if (g_page == 0) { if (G.active) add(RESUME, "back to it"); else add(SOLO, "walk out alone (with bots)"); if (!G.active) { add(HOST, "host a game"); add(JOIN, "join  %s%s", cfg.ip, g_edit == JOIN ? cur : ""); } add(OPTIONS, "settings"); if (G.active) add(LEAVE, "leave the field"); add(QUIT, "quit"); }
    else { add(100, "name          %s%s", cfg.name, g_edit == 100 ? cur : ""); add(101, "mouse speed   < %.2f >", cfg.sens); add(102, "field of view < %d >", cfg.fov); add(103, "volume        < %d >", cfg.volume); add(104, "bots          < %d >", cfg.bots); add(105, "bot temper    < %s >", SK[cfg.skill]); add(106, "pixels        < %s >", PX[px]); add(107, "fullscreen    < %s >", cfg.fullscreen ? "yes" : "no"); add(108, "vsync         < %s >", cfg.vsync ? "on" : "off"); add(109, "scope button  < %s >", cfg.toggleScope ? "toggle" : "hold"); add(110, "done"); }
    if (g_sel >= n) g_sel = 0; int go = 0, lr = 0; float lh = 14.0f * k;
    for (int i = 0; i < n; i++) if (c.x >= x - 8 && c.x < x + 230 * k && c.y >= y + i * lh - 3 && c.y < y + i * lh + lh - 3) { if (moved && g_edit < 0 && g_sel != i) { g_sel = i; A.ui(S_UI, .12f); } if (g_mbHit[0]) { g_sel = i; if (g_edit >= 0) g_edit = -1; go = 1; if (g_page == 1 && id[i] > 100 && id[i] < 110) { go = 0; lr = c.x < x + 6 * 17 * k ? -1 : 1; } } if (g_mbHit[1] && g_page == 1) lr = -1; }
    if (g_edit >= 0) {
        char* t = g_edit == JOIN ? cfg.ip : cfg.name; size_t mx = g_edit == JOIN ? 40 : 15; for (int i = 0; i < g_typedN; i++) { size_t l = strlen(t); if (l < mx && (g_edit == 100 || g_typed[i] != ' ')) { t[l] = g_typed[i]; t[l + 1] = 0; } } if (g_hit[VK_BACK] && t[0]) t[strlen(t) - 1] = 0;
        if (g_hit['V'] && g_key[VK_CONTROL] && OpenClipboard(g_wnd)) { HANDLE h = GetClipboardData(CF_TEXT); const char* s = h ? (const char*)GlobalLock(h) : 0; if (s) { size_t l = 0; for (; s[l] && l < mx && s[l] > 32 && s[l] < 127; l++) t[l] = s[l]; t[l] = 0; GlobalUnlock(h); } CloseClipboard(); }
        if (g_hit[VK_ESCAPE]) g_edit = -1; else if (g_hit[VK_RETURN]) { bool j = g_edit == JOIN; g_edit = -1; saveCfg(); if (j) { snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "player"); G.startJoin(cfg.ip); } }
    } else {
        if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_UI, .12f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_UI, .12f); } if (g_hit[VK_LEFT] || g_hit['A']) lr = -1; if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) go = 1;
        if (g_hit[VK_ESCAPE]) { if (g_page) { g_page = 0; g_sel = 0; saveCfg(); } else if (G.active) g_menu = false; else if (G.connecting) G.leave(); } int s = id[g_sel]; if (go || lr) A.ui(S_UI, .25f, 1.4f);
        if (go) { if (s == RESUME) g_menu = false; if (s == SOLO) newSeedGame(false); if (s == HOST) newSeedGame(true); if (s == JOIN || s == 100) { g_edit = s; g_typedN = 0; } if (s == OPTIONS) { g_page = 1; g_sel = 0; } if (s == LEAVE) { G.leave(); g_sel = 0; } if (s == QUIT) g_quit = true; if (s == 110) { g_page = 0; g_sel = 0; saveCfg(); } if (s > 100 && s < 110) lr = 1; }
        if (lr) { if (s == 101) cfg.sens = clampf(cfg.sens + lr * .05f, .05f, 10); if (s == 102) cfg.fov = (int)clampf(cfg.fov + lr * 5.0f, 45, 85); if (s == 103) { cfg.volume = (int)clampf(cfg.volume + lr * 5.0f, 0, 100); } if (s == 104) cfg.bots = (int)clampf((float)cfg.bots + lr, 0, 15); if (s == 105) { cfg.skill = (cfg.skill + lr + 3) % 3; G.skill = cfg.skill; } if (s == 106) { static const int L[3] = { 270, 360, 540 }; cfg.lines = L[(px + lr + 3) % 3]; R.targetLines = cfg.lines; R.dirty = true; } if (s == 107) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 108) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } if (s == 109) cfg.toggleScope ^= 1; }
    }
    A.volume = cfg.volume / 100.0f; if (g_sel >= n) g_sel = 0;
    for (int i = 0; i < n; i++) { bool on = i == g_sel; if (on) u.rect(x - 8 * k, y + i * lh + 1, 3.0f * k, 5.0f * k, LAMP); u.text(x, y + i * lh, it[i], on ? BONE : ASH, k); }
    if (g_page == 0) { float yy = H - 46 * k; u.text(x, yy, "wasd move  shift run / hold breath  space jump  c crouch  z prone", fade(ASH, .8f), k); u.text(x, yy + 10 * k, "left fire  right aim (rifle: thermal)  wheel zoom  r reload  1 2 q weapon", fade(ASH, .8f), k); u.text(x, yy + 20 * k, "t thermal colours  v scope position  tab scores  f11 window", fade(ASH, .8f), k); }
    if (G.statusT > 0) u.text(x, y + n * lh + 10 * k, G.status, AMBER, k);
}

static void scoreboard(Ui& u, int k, float y) {
    int o[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (G.pl[i].used) o[n++] = i; for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (G.pl[o[j]].kills > G.pl[o[i]].kills || (G.pl[o[j]].kills == G.pl[o[i]].kills && G.pl[o[j]].deaths < G.pl[o[i]].deaths)) { int t = o[i]; o[i] = o[j]; o[j] = t; }
    float w = 200.0f * k, x = floorf(u.W * .5f - w / 2); u.rect(x - 8 * k, y - 8 * k, w + 16 * k, (n * 11 + 26) * (float)k, C(.02f, .02f, .02f, .78f)); u.text(x, y, "first to", ASH, k); u.textf(x + 54 * k, y, BONE, k, 0, "%d", G.scoreLimit); u.textf(x + 160 * k, y, ASH, k, 2, "kills"); u.textf(x + w, y, ASH, k, 2, "deaths"); y += 14 * k;
    for (int i = 0; i < n; i++) { Player& p = G.pl[o[i]]; Col c = o[i] == G.me ? AMBER : p.alive ? BONE : fade(ASH, .8f); u.text(x, y, p.name, c, k); if (p.bot) u.text(x + 100 * k, y, "bot", fade(ASH, .6f), k); u.textf(x + 160 * k, y, c, k, 2, "%d", p.kills); u.textf(x + w, y, c, k, 2, "%d", p.deaths); y += 11 * k; }
}

static void hud(const Player& p, float scopeTan) {
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 700 ? 2 : 1; float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2), cy = floorf(H / 2);
    if (p.alive) {
        if (F.scope) {   // reticle: holdover ticks come from the same ballistics the bullets use; each is as wide as a man's shoulders at that range
            float sx = floorf(F.scopeX), sy = floorf(F.scopeY), Rr = (float)R.SR, f = Rr / scopeTan; Col c = cfg.palette == 0 ? C(.62f, .95f, .90f, .85f) : cfg.palette == 1 ? C(1, .25f, .15f, .9f) : C(.75f, .05f, .03f, .9f); u.rect(sx - Rr * .92f, sy, Rr * .92f - 5, 1, fade(c, .6f)); u.rect(sx + 6, sy, Rr * .92f - 6, 1, fade(c, .6f)); u.rect(sx, sy - Rr * .92f, 1, Rr * .92f - 5, fade(c, .35f)); u.rect(sx, sy, 1, 1, c); float ly = -99;
            for (int d = 100; d <= 350; d += 50) { float y = floorf(sy + tanf(G.bal.dropAt(W_RIFLE, (float)d) - G.bal.zero) * f + .5f); if (y > sy + Rr * .88f) break; if (d == 100 || y < sy + 3) continue; float w = tmax(1.0f, floorf(.25f / d * f + .5f)); u.rect(sx - w, y, w * 2 + 1, 1, c); if (d % 100 == 0 && y - ly >= 8 * k) { u.textf(sx + tmax(w + 5, 14.0f * k), y - 3 * k, fade(c, .8f), k, 0, "%d", d); ly = y; } }
            u.textf(sx - Rr * .62f, sy + Rr + 8, BONE, k, 0, "%.0fx", g_zoomT); int brg = ((int)(p.yaw * 180 / PI + 360.5f)) % 360; u.textf(sx, sy + Rr + 8, ASH, k, 1, "%03d", brg); float bw = 34.0f * k; u.rect(sx + Rr * .62f - bw, sy + Rr + 11, bw, (float)k, fade(ASH, .4f)); u.rect(sx + Rr * .62f - bw, sy + Rr + 11, bw * p.breath, (float)k, p.holding ? AMBER : BONE);
        } else if (p.reloadT <= 0 && p.switchT <= 0 && !p.scoped && !p.aiming) { float g = 4.0f * k + floorf(len(V(p.vel.x, 0, p.vel.z)) * 1.2f) + (p.weapon == W_RIFLE ? 4 : 0); Col c = fade(BONE, .65f); u.rect(cx, cy, 1, 1, c); u.rect(cx - g - 3, cy, 3, 1, c); u.rect(cx + g + 1, cy, 3, 1, c); u.rect(cx, cy + g + 1, 1, 3, c); }
        float x = 14.0f * k, y = H - 22 * k; static const char* ST[3] = { "standing", "crouched", "prone" }; u.text(x, y, ST[p.stance], ASH, k); int mg = WPN[p.weapon].mag; float ax = W - 14 * k; for (int i = 0; i < mg; i++) { bool full = i < p.ammo[p.weapon]; u.rect(ax - (i + 1) * 5 * k, y - 3 * k, 3.0f * k, (p.weapon == W_RIFLE ? 10.0f : 7.0f) * k, full ? BONE : fade(ASH, .25f)); } u.textf(ax, y - 14 * k, p.reloadT > 0 ? AMBER : ASH, k, 2, p.reloadT > 0 ? "reloading" : "%s", WPN[p.weapon].name);
        float tp = W * .5f; for (int d = -40; d <= 40; d++) { int b = ((int)floorf(p.yaw * 180 / PI + .5f) + d + 720) % 360; if (b % 15) continue; float xx = floorf(tp + d * 2.2f * k), fa = 1 - fabsf((float)d) / 42; static const char* N[8] = { "n","ne","e","se","s","sw","w","nw" }; if (b % 45 == 0) u.textf(xx, 8.0f * k, fade(BONE, fa * .8f), k, 1, "%s", N[b / 45]); else u.rect(xx, 10.0f * k, 1, 3.0f * k, fade(ASH, fa * .8f)); }
        if (G.hitMark > 0) { Col c = fade(LAMP, tmin(1.0f, G.hitMark * 2)); u.textf(cx, cy + 34 * k, c, k, 1, "%.0f m", G.lastKillDist); float mx = F.scope ? floorf(F.scopeX) : cx, my_ = F.scope ? floorf(F.scopeY) : cy; for (int i = 3; i < 7; i++) { u.rect(mx - i, my_ - i, 1, 1, c); u.rect(mx + i, my_ - i, 1, 1, c); u.rect(mx - i, my_ + i, 1, 1, c); u.rect(mx + i, my_ + i, 1, 1, c); } }
    } else if (!G.phase && G.killer >= 0 && p.deaths > 0) { if (G.killer < MAXP) { u.textf(cx, cy - 30 * k, BONE, 2 * k, 1, "%s", G.pl[G.killer].name); u.textf(cx, cy - 10 * k, ASH, k, 1, "killed you from %.0f m", G.killedDist); } if (p.respawnT > 0) u.textf(cx, cy + 8 * k, fade(ASH, .8f), k, 1, "%.0f", ceilf(p.respawnT)); }
    float y = 8.0f * k; for (size_t i = 0; i < G.feed.size(); i++) { Feed& f = G.feed[i]; float a = tmin(1.0f, 7 - f.age); char d[32]; snprintf(d, 32, "%.0fm", f.dist); float x = W - 12 * k; u.textf(x, y, fade(f.mine ? AMBER : BONE, a), k, 2, "%s", f.b); x -= Ui::width(f.b, k) + 8 * k; u.textf(x, y, fade(ASH, a * .8f), k, 2, "%s %s", f.weapon ? "pistol" : "rifle", d); x -= (float)((strlen(d) + (f.weapon ? 7 : 6)) * 6 * k + 6 * k); u.textf(x, y, fade(f.mine ? AMBER : BONE, a), k, 2, "%s", f.a); y += 11 * k; }
    int lead = -1; for (int i = 0; i < MAXP; i++) if (G.pl[i].used && i != G.me && (lead < 0 || G.pl[i].kills > G.pl[lead].kills)) lead = i; u.textf(14.0f * k, 8.0f * k, BONE, k, 0, "%d", G.my().kills); if (lead >= 0) u.textf(34.0f * k, 8.0f * k, fade(ASH, .8f), k, 0, "%d %s", G.pl[lead].kills, G.pl[lead].name);
    if (G.phase) { if (G.winner >= 0 && G.winner < MAXP) u.textf(cx, floorf(H * .12f), AMBER, 2 * k, 1, "%s outlasted everyone", G.pl[G.winner].name); scoreboard(u, k, floorf(H * .24f)); } else if (g_key[VK_TAB]) scoreboard(u, k, floorf(H * .2f)); if (G.statusT > 0) u.textf(cx, H - 40 * k, fade(AMBER, tmin(1.0f, G.statusT)), k, 1, "%s", G.status);
}

static void buildView(ViewDesc& v, vec3 cam, float yaw, float pitch, float roll, float tx, float ty, bool th) { v.cam = cam; Xf m = xfLook(cam, yaw, pitch); v.f = -m.z; v.r = rotAxis(m.x, v.f, roll); v.u = rotAxis(m.y, v.f, roll); v.tx = tx; v.ty = ty; v.zn = th ? .25f : .05f; v.zf = 400; v.thermal = th; }

// Staged scenes used for automated screenshots.
static void setStage(int n) {
    G.nbots = 5; G.startLocal(false, 20261210); for (int i = 0; i < 6; i++) { G.pl[i].respawnT = 1e9f; } u32 keep = g_rng; g_rng = 77 + n; vec3 p = V(0, -99, 0); float yaw = 0; static const float DIST[10] = { 0, 4, 22, 42, 54, 120, 190, 60, 8, 30 }; float want = DIST[n % 10];
    for (int k = 0; k < 4000; k++) { vec3 a = V(rnd() * WORLD, 0, rnd() * WORLD); a.y = G.world.height(a.x, a.z); if (G.world.normal(a.x, a.z).y < .93f) continue; float y = rnd(-PI, PI); vec3 b = a + dirFrom(y, 0) * want; b.y = G.world.height(b.x, b.z); if (G.world.normal(b.x, b.z).y < .85f || !G.world.sees(a + V(0, 1.6f, 0), b + V(0, .4f, 0)) || !G.world.sees(a + V(0, 1.6f, 0), b + V(0, 1.6f, 0))) continue; if (n == 0 && a.y < 8) continue; p = a; yaw = y; break; }
    g_rng = keep; G.doSpawn(0, p, yaw); g_yaw = yaw; g_stance = 0; vec3 f = dirFrom(yaw, 0), r = V(cosf(yaw), 0, sinf(yaw)); for (int i = 1; i < 6; i++) { float side = (i - 1) * (want > 60 ? 2.6f : 1.7f) * ((i & 1) ? 1 : -1) * .5f, d = want + (i - 1) * (want > 60 ? 4.0f : 1.0f); if (n == 0) break; vec3 q = p + f * d + r * side; q.y = G.world.height(q.x, q.z); G.doSpawn(i, q, yaw + PI + (i == 4 ? 1.4f : 0)); G.pl[i].stance = i == 2 ? 1 : i == 3 ? 2 : 0; G.pl[i].stanceF = (float)G.pl[i].stance; if (i == 5) { G.pl[i].weapon = W_PISTOL; G.pl[i].vel = f * -4; G.pl[i].phase = .9f; } }
    vec3 to = delta(G.pl[1].pos + V(0, 1.2f, 0), G.eye(G.pl[0])); if (n) g_pitch = pitchOf(to); for (int i = 1; i < 6; i++) G.pl[i].remote = true; g_menu = false;
}

static Socket& sock2() { static Socket s; if (!s.open) s.start(0); return s; }
static int selfTest() {
    int bad = 0; auto ck = [&](bool ok, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, 256, f, a); va_end(a); LOG("%s  %s", ok ? "pass" : "FAIL", b); if (!ok) bad++; }; G.bal.build(); G.setWorld(4242); World& w = G.world; float mx = 0, seam = 0, hi = -99, lo = 99; for (int i = 0; i < 4000; i++) { float x = rnd() * WORLD, z = rnd() * WORLD; mx = tmax(mx, fabsf(w.height(x, z) - w.height(x + WORLD, z - WORLD))); hi = tmax(hi, w.height(x, z)); lo = tmin(lo, w.height(x, z)); } for (int i = 0; i < 512; i++) seam = tmax(seam, fabsf(w.height(-.5f, (float)i) - w.height(.5f, (float)i)));
    ck(mx < .01f, "map repeats exactly (worst %.4f m)", mx); ck(seam < 1.5f, "no step across the edge (worst rise over 1 m: %.2f m)", seam); ck(hi - lo > 18, "hills: %.1f to %.1f m, %u props", lo, hi, (u32)w.props.size()); ck(G.bal.dropAt(0, 300) > G.bal.dropAt(0, 100), "rifle drop below the line of sight: %.2f m at 200, %.2f m at 300; flight %.2f s at 300", tanf(G.bal.dropAt(0, 200) - G.bal.zero) * 200, tanf(G.bal.dropAt(0, 300) - G.bal.zero) * 300, G.bal.timeAt(0, 300));
    for (int i = 0; i < HN * HN; i++) w.h[i] = 0; w.props.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear(); G.phase = 0; G.role = R_SOLO; G.active = true;
    auto shoot = [&](int wpn, float dist, float hold, vec3 from, int stance) { G.clearMatch(); G.initPlayer(0, "a", false, false); G.initPlayer(1, "b", false, false); G.doSpawn(0, from, .6f); vec3 t = from + dirFrom(.6f, 0) * dist; G.doSpawn(1, t, 0); G.pl[1].stance = stance; G.pl[1].stanceF = (float)stance; vec3 e = G.eye(G.pl[0]), d = delta(G.pl[1].pos + V(0, eyeHeight((float)stance) * .75f, 0), e); G.spawnBullet(0, wpn, e, dirFrom(yawOf(d), pitchOf(d) + hold), true); for (int k = 0; k < 120; k++) G.stepBullets(1 / 60.0f); return !G.pl[1].alive; }; vec3 o = V(100, 0, 100), edge = V(509, 0, 3);
    for (int d = 50; d <= 240; d += 38) ck(shoot(0, (float)d, G.bal.dropAt(0, (float)d), o, 0), "rifle kills at %d m using the reticle holdover", d); ck(!shoot(0, 240, G.bal.zero, o, 2), "a prone man at 240 m is safe without holdover"); ck(shoot(0, 150, G.bal.dropAt(0, 150), edge, 0), "bullet crosses the map edge and kills"); ck(shoot(1, 30, G.bal.dropAt(1, 30), o, 2), "pistol kills a prone target at 30 m"); ck(!shoot(1, 30, .12f, o, 0), "a miss is a miss");
    G.pl[0].pos = V(511.5f, 0, 100); G.pl[0].alive = true; G.pl[0].grounded = true; Cmd c = {}; c.fwd = 1; c.yaw = PI / 2; G.pl[1].alive = false; for (int i = 0; i < 60; i++) G.move(0, c, 1 / 60.0f); ck(G.pl[0].pos.x > 1 && G.pl[0].pos.x < 10, "walking east off the edge arrives in the west (x=%.1f)", G.pl[0].pos.x);
    G.nbots = 8; G.autoplay = true; G.scoreLimit = 99; G.startLocal(false, 99); int kills = 0; for (int i = 0; i < 60 * 60 * 5; i++) G.update(1 / 60.0f, 0); float far_ = 0; bool sane = true; for (int i = 0; i < MAXP; i++) if (G.pl[i].used) { kills += G.pl[i].kills; Player& p = G.pl[i]; if (!(fabsf(p.pos.y) < 60) || p.pos.x < 0 || p.pos.x >= WORLD) sane = false; } for (size_t i = 0; i < G.feed.size(); i++) far_ = tmax(far_, G.feed[i].dist); ck(kills > 8 && sane, "9 bots fought for 5 simulated minutes: %d kills, everyone still on the map", kills);
    {   // host and client in one process, talking over real loopback UDP
        static Game Hs, Cl; Hs.bal.build(); Cl.bal.build(); Hs.nbots = 0; strcpy(Hs.myName, "host"); strcpy(Cl.myName, "client"); Hs.startLocal(true, 777); Cl.startJoin("127.0.0.1"); Cmd hc = {}, cc = {}; auto tick = [&](int n) { for (int i = 0; i < n; i++) { Hs.update(1 / 60.0f, &hc); Cl.update(1 / 60.0f, &cc); Sleep(1); } };
        tick(150); int cs = Cl.me; ck(Hs.role == R_HOST && Cl.active && cs == 1 && Hs.pl[1].used && !strcmp(Hs.pl[1].name, "client") && !strcmp(Cl.pl[0].name, "host"), "client joined, both know each other's names"); bool same = true; for (int i = 0; i < HN * HN; i += 37) if (Hs.world.h[i] != Cl.world.h[i]) same = false; ck(same, "both generated the same map"); ck(Cl.pl[0].alive && Hs.pl[1].alive && len(delta(Cl.pl[0].pos, Hs.pl[0].pos)) < .2f && len(delta(Hs.pl[1].pos, Cl.pl[1].pos)) < .2f, "both see each other in the right place");
        auto duel = [&](Game& S, int sh, int vi, Cmd& sc) { vec3 p = S.pl[vi].pos; bool ok = false; for (int k = 0; k < 300 && !ok; k++) { float a = rnd(0, 2 * PI); vec3 q = p + V(cosf(a) * 12, 0, sinf(a) * 12); q.y = S.world.height(q.x, q.z); vec3 z = q; S.world.collide(z, .5f); if (len(z - q) < .01f && S.world.sees(q + V(0, 1.64f, 0), p + V(0, 1, 0)) && S.world.sees(q + V(0, 1.64f, 0), p + V(0, 1.4f, 0))) { S.pl[sh].pos = canon(q); ok = true; } } vec3 d = delta(p + V(0, 1.1f, 0), S.eye(S.pl[sh])); sc.yaw = yawOf(d); sc.pitch = pitchOf(d); sc.weapon = W_PISTOL; tick(70); for (int k = 0; k < 8 && S.pl[vi].alive; k++) { sc.fire = true; tick(2); sc.fire = false; tick(22); if (S.pl[sh].ammo[1] == 0) break; } tick(10); };
        duel(Cl, 1, 0, cc); ck(Hs.pl[0].deaths == 1 && Hs.pl[1].kills == 1 && Cl.pl[1].kills == 1 && Cl.pl[0].deaths == 1, "client shoots host: both agree on the score (%d-%d, %d-%d)", Hs.pl[1].kills, Hs.pl[0].deaths, Cl.pl[1].kills, Cl.pl[0].deaths); tick(260); ck(Hs.pl[0].alive && Cl.pl[0].alive, "host respawned on both machines"); duel(Hs, 0, 1, hc); ck(Cl.pl[1].deaths == 1 && Cl.pl[0].kills == 1 && Hs.pl[0].kills == 1, "host shoots client: both agree");
        sockaddr_in to; resolveHost("127.0.0.1", to); Cl.netClock += 0; for (int i = 0; i < 30000; i++) { Msg m; m.w32(NET_MAGIC); m.w8(i % 7 == 0 ? P_HELLO : P_DATA); int n = rnd32(g_rng) % 300; for (int k = 0; k < n; k++) m.w8(rnd32(g_rng)); (i & 1 ? Cl.sock : sock2()).send(to, m); if (i % 200 == 0) tick(1); } tick(300); bool fin = true; for (int i = 0; i < MAXP; i++) if (Hs.pl[i].used && !(fabsf(Hs.pl[i].pos.y) < 1e5f)) fin = false; ck(Hs.active && fin, "host survives 30000 junk packets"); Cl.leave(); tick(5); ck(!Hs.link[1].used, "host notices the client leaving"); Hs.leave();
    }
    { InitializeCriticalSection(&A.cs); A.quit = false; A.breath = 0; A.volume = .8f; A.wind = A.w1 = A.w2 = A.w3 = A.brPhase = 0; A.gust = .4f; A.synth(); bool fin = true; for (int i = 0; i < S_COUNT; i++) for (float x : A.snd[i]) if (!(fabsf(x) <= 1.001f)) fin = false; static short b[Audio::N * 2]; auto level = [&](int n) { double e = 0; for (int i = 0; i < n; i++) { A.mixInto(b); for (int k = 0; k < Audio::N * 2; k++) e += (double)b[k] * b[k]; } return sqrt(e / (n * Audio::N * 2.0)); }; double wind = level(200); A.ok = true; A.at(S_RIFLE, V(0, 0, -20), V(1, 0, 0), 1.4f, 70); double pre = level(5), shot = level(20); A.at(S_RIFLE, V(0, 0, -170), V(1, 0, 0), 1.4f, 70); A.voices.erase(A.voices.begin()); double hush = level(45), late = level(20); A.ok = false; ck(fin && wind > 20 && wind < 6000 && shot > wind * 2 && late > hush, "sound: wind %.0f, shot at 20 m %.0f (%.0f before it arrives), shot at 170 m silent for half a second then %.0f", wind, shot, pre, late); }
    LOG(bad ? "SELFTEST: %d FAILED" : "SELFTEST: all passed", bad); return bad;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; char lp[MAX_PATH + 32]; int argc = __argc; char** argv = __argv; auto arg = [&](const char* n) { for (int i = 1; i < argc; i++) if (!strcmp(argv[i], n)) return i; return 0; }; auto val = [&](const char* n, const char* d) { int i = arg(n); return i && i + 1 < argc ? (const char*)argv[i + 1] : d; };
    snprintf(lp, sizeof lp, "%s%s", g_dir, val("--log", "murk.log")); g_log = fopen(lp, "w"); g_quiet = arg("--quiet") != 0; WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); g_rng = (u32)GetTickCount() | 1; G.bal.build(); if (arg("--selftest")) { g_rng = 12345; return selfTest(); }
    loadCfg(); if (arg("--windowed")) cfg.fullscreen = 0; if (arg("--novsync")) cfg.vsync = 0; if (arg("--name")) snprintf(cfg.name, 16, "%.15s", val("--name", "")); if (arg("--bots")) cfg.bots = (int)clampf((float)atoi(val("--bots", "7")), 0, 15); int ww = 1280, wh = 720; sscanf(val("--size", "1280x720"), "%dx%d", &ww, &wh);
    typedef BOOL(WINAPI* DpiFn)(HANDLE); HMODULE u32dll = GetModuleHandleA("user32.dll"); DpiFn dpi = (DpiFn)(void*)GetProcAddress(u32dll, "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4); timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "murk"; RegisterClassExA(&wc); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "murk", "MURK", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); if (cfg.fullscreen) setFullscreen(true);
    R.init(g_wnd, hi, arg("--validate") != 0, cfg.vsync != 0, cfg.lines); if (!arg("--mute")) A.init(cfg.volume / 100.0f); else { A.ok = false; A.volume = 0; } G.au = &A; G.setWorld(1998); snprintf(G.myName, 16, "%s", cfg.name);
    G.autoplay = arg("--auto") != 0; g_stage = arg("--stage") ? atoi(val("--stage", "0")) : -1; bool forceScope = arg("--scope") != 0; int shotEvery = atoi(val("--shotevery", "0")), maxFrames = atoi(val("--frames", "0")); float maxSecs = (float)atof(val("--seconds", "0")); const char* shot = val("--shot", "shot"); int fireAt = atoi(val("--fireat", "0")); if (arg("--zoom")) { g_zoomI = atoi(val("--zoom", "1")) & 3; }
    float fixedDt = (float)atof(val("--dt", "0")); if (g_stage >= 0) setStage(g_stage); else if (arg("--host")) newSeedGame(true); else if (arg("--solo")) newSeedGame(false); else if (arg("--join")) { snprintf(G.myName, 16, "%s", cfg.name); G.startJoin(val("--join", "127.0.0.1")); }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); int frame = 0; double total = 0, worst = 0, acc = 0; int accN = 0; double run = 0; bool wasActive = G.active;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typedN = 0; g_wheel = 0; g_mx = g_my = 0; MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); }
        if (g_resized) { g_resized = false; R.dirty = true; } QueryPerformanceCounter(&t1); double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart; t0 = t1; run += el; if (frame > 10) { total += el; worst = tmax(worst, el); } acc += el; accN++; if (acc > .5) { g_fps = (float)(accN / acc); acc = 0; accN = 0; } float dt = fixedDt > 0 ? fixedDt : clampf((float)el, .0001f, .05f); g_menuT += dt;
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); } if (g_hit[VK_F3]) g_stats = !g_stats; if (!wasActive && G.active) { g_menu = false; g_page = 0; g_edit = -1; g_black = 1; } if (wasActive && !G.active) { g_menu = true; g_page = 0; g_sel = 0; } wasActive = G.active; if (!G.active) g_menu = true; bool play = G.active && !g_menu; if (play && (g_hit[VK_ESCAPE] || (!g_focus && G.role == R_SOLO && !G.autoplay && g_stage < 0 && maxSecs <= 0))) { g_menu = true; play = false; g_page = 0; g_sel = 0; g_hit[VK_ESCAPE] = false; } capture(play && g_focus);
        F.clear(); F.time = G.now + 20; F.palette = cfg.palette; Player& me = G.my(); float ty = tanf(cfg.fov * PI / 360), tx = ty * R.W / R.H; float sct = 1; S.H_ = R.H;

        // ---- controls
        Cmd c; memset(&c, 0, sizeof c); if (me.alive && !g_wasAlive) { g_yaw = me.yaw; if (g_stage < 0) g_pitch = 0; g_stance = 0; g_weapon = W_RIFLE; g_scopeOn = false; g_black = g_stage >= 0 ? 0 : 1; } g_wasAlive = G.active && me.alive;
        if (play) {
            if (cfg.toggleScope) { if (g_mbHit[1]) g_scopeOn = !g_scopeOn; } else g_scopeOn = g_mb[1]; float k = 0.0011f * cfg.sens * (me.scoped ? 1 / tmax(1.0f, g_zoomT * .62f) : me.aiming ? .8f : 1.0f); g_yaw += g_mx * k; g_pitch = clampf(g_pitch - g_my * k, -1.5f, 1.5f);
            c.fwd = (float)(g_key['W'] - g_key['S']); c.side = (float)(g_key['D'] - g_key['A']); c.sprint = g_key[VK_SHIFT]; if (g_hit['C'] || g_hit[VK_CONTROL]) g_stance = g_stance == 1 ? 0 : 1; if (g_hit['Z'] || g_hit['X']) g_stance = g_stance == 2 ? 0 : 2; if (g_hit[VK_SPACE]) { if (g_stance) g_stance = 0; else c.jump = true; } if (c.sprint && c.fwd > 0 && g_stance == 1 && !me.scoped) g_stance = 0; c.fire = g_mb[0] || g_mbHit[0]; c.scope = g_scopeOn; c.reload = g_hit['R'];
            if (g_hit['1']) g_weapon = 0; if (g_hit['2']) g_weapon = 1; if (g_hit['Q']) g_weapon ^= 1; if (g_wheel) { if (me.scoped) g_zoomI = (int)clampf((float)g_zoomI + (g_wheel > 0 ? 1 : -1), 0, 3); else g_weapon ^= 1; } if (g_hit['T']) cfg.palette = (cfg.palette + 1) % 3; if (g_hit['V']) cfg.scopeSide ^= 1;
        }
        if (g_stage >= 0) { c.scope = forceScope; c.fire = fireAt && frame == fireAt; me.breath = 1; if (forceScope) c.sprint = me.scoped; if (arg("--pistol")) g_weapon = W_PISTOL; }
        float rk = G.recoil * (1 - expf(-dt * 16)); G.recoil -= rk; static float settle; if (!me.alive) settle = 0; settle += rk * .85f; float rb = settle * (1 - expf(-dt * 4.5f)); settle -= rb; if (!G.autoplay) { g_pitch += rk - rb; g_yaw += rk * .12f * sinf(G.now * 37); } c.yaw = g_yaw; c.pitch = g_pitch; c.stance = g_stance; c.weapon = g_weapon;
        bool frozen = G.active && g_menu && G.role == R_SOLO; if (!frozen) G.update(dt, G.active ? &c : 0); if (G.autoplay && me.alive) { g_yaw = me.yaw; g_pitch = me.pitch; }

        if (G.worldDirty) { G.worldDirty = false; R.setWorld(G.world); }

        // ---- picture
        if (G.active) {
            g_zoomT = ZOOMS[g_zoomI]; g_zoom = damp(g_zoom, g_zoomT, 16, dt); g_scopeF = damp(g_scopeF, me.scoped || me.aiming ? 1.0f : 0.0f, 16, dt); float sp = sqrtf(me.vel.x * me.vel.x + me.vel.z * me.vel.z) * (me.grounded ? 1 : 0); g_bobA = damp(g_bobA, clampf(sp / 4, 0, 1.5f) * (me.scoped || me.aiming ? .25f : 1.0f), 8, dt); g_bobT = me.phase; static float py, pp; float dy = wrapAngle(me.yaw - py), dp = me.pitch - pp; py = me.yaw; pp = me.pitch; g_lagY = damp(g_lagY, clampf(dy * 1.5f, -.08f, .08f), 12, dt); g_lagP = damp(g_lagP, clampf(dp * 1.5f, -.08f, .08f), 12, dt);
            vec3 cam = G.eye(me); float yaw = me.yaw, pit = me.pitch, roll = 0; if (me.alive) { cam.y += -fabsf(cosf(g_bobT)) * .035f * g_bobA + .03f * g_bobA; float gnd = G.world.height(cam.x, cam.z) + .22f; if (cam.y < gnd) cam.y = gnd; } else { float t = clampf(me.deadT / .55f, 0, 1); t *= t; cam.y = lerpf(cam.y, G.world.height(me.pos.x, me.pos.z) + .24f, t); roll = t * .9f; pit = lerpf(pit, .12f, t); F.death = clampf(me.deadT * 2, 0, 1); F.black = smooth(RESPAWN - .6f, RESPAWN, me.deadT); }
            if (G.shake > 0) { yaw += sinf(G.now * 71) * .006f * G.shake; pit += sinf(G.now * 83) * .006f * G.shake; } static float pz; pz = damp(pz, me.aiming ? 1.0f : 0.0f, 14, dt); float zm = 1 - .18f * pz; buildView(F.view[0], cam, yaw, pit, roll, tx * zm, ty * zm, false); F.view[1] = F.view[0]; F.flash = 0; for (size_t i = 0; i < G.flashes.size(); i++) { float d = len(delta(G.flashes[i].p, cam)); if (d < 3) F.flash = tmax(F.flash, expf(-G.flashes[i].age * 35)); }
            if (me.alive && me.scoped && g_scopeF > .7f) {   // the glass lights up as it reaches your eye
                F.scope = true; F.scopeX = R.W * (cfg.scopeSide ? .73f : .5f); F.scopeY = R.H * (cfg.scopeSide ? .47f : .5f); sct = R.SR * ty / (R.H * .5f) / g_zoom; vec3 sw = G.autoplay ? V(0, 0, 0) : G.swayOf(me); buildView(F.view[1], G.eye(me), me.yaw + sw.x, me.pitch + sw.y, 0, sct, sct, true); F.snow = tmax(0.0f, 1 - g_scopeF) * 1.5f; }
            S.world(F, G, true, sct); if (me.alive) S.hands(F, me, cam, g_bobT, g_bobA, g_lagY, g_lagP, g_scopeF, cfg.scopeSide != 0); g_black = tmax(0.0f, g_black - dt * 1.4f); F.black = tmax(F.black, g_black); if (!g_menu) hud(me, sct); A.breath = me.alive && me.scoped ? (me.holding ? 0 : .8f + (1 - me.breath)) : me.alive && sp > 5 ? 1.0f : 0;
        } else {   // title: somebody is already out there, looking at you
            static Player man; static bool init; static vec3 at; if (!init) { init = true; memset((void*)&man, 0, sizeof man); man.yaw = 0; float best = -1e9f; for (int i = 0; i < 600; i++) { vec3 p = V(rnd() * WORLD, 0, rnd() * WORLD); p.y = G.world.height(p.x, p.z); vec3 q = p + V(0, 0, 7); float s = -fabsf(G.world.height(q.x, q.z) - p.y + .4f) * 3 + p.y * .1f + G.world.normal(p.x, p.z).y * 10; vec3 cq = q, cp = p; G.world.collide(cq, 1.5f); G.world.collide(cp, 1.0f); if (len(delta(cq, q)) > .01f || len(delta(cp, p)) > .01f) s -= 100; if (s > best) { best = s; at = p; } } }
            float t = g_menuT; man.pos = at; man.yaw = PI + .30f + sinf(t * .13f) * .10f; man.pitch = -.02f + sinf(t * .21f) * .03f; man.used = true; man.weapon = W_RIFLE; man.switchT = .16f; vec3 cam = at + V(-1.15f + sinf(t * .11f) * .25f, 0, 4.3f + sinf(t * .07f) * .4f); cam.y = G.world.height(cam.x, cam.z) + 1.25f; vec3 to = delta(at + V(-1.15f, 1.18f, 0), cam); buildView(F.view[0], cam, yawOf(to), pitchOf(to), 0, tx * .8f, ty * .8f, false); F.view[1] = F.view[0]; S.world(F, G, false, 1); S.body(F, 0, G.world, man, 0, 1, 1); g_black = tmax(0.0f, g_black - dt); F.black = g_black; A.breath = 0; G.now += 0;
        }
        F.time = (G.active ? G.now : g_menuT) + 20; if (g_menu) updateMenu(dt);
        if (g_stats) { Ui u = { &F.ui, R.W, R.H }; u.textf(14, R.H * .5f, AMBER, 1, 0, "%.0f fps  gpu %.2f ms  %s", g_fps, R.gpuMs, R.props.deviceName); }
        if (shotEvery && frame && frame % shotEvery == 0) snprintf(R.shotPath, sizeof R.shotPath, "%s%s_%04d.bmp", g_dir, shot, frame); if (g_hit[VK_F12]) { static int sn; snprintf(R.shotPath, sizeof R.shotPath, "%sscreenshot_%u_%d.bmp", g_dir, (u32)GetTickCount(), sn++); }
        R.draw(F); frame++; if ((maxFrames && frame >= maxFrames) || (maxSecs > 0 && run >= maxSecs)) g_quit = true; if (IsIconic(g_wnd)) Sleep(15);
    }
    LOG("ran %d frames, average %.2f ms (%.0f fps), worst %.1f ms, gpu %.2f ms, validation errors %d", frame, total / tmax(1, frame - 11) * 1000, tmax(1, frame - 11) / tmax(total, 1e-9), worst * 1000, R.gpuMs, g_validationErrors); for (int i = 0; i < MAXP; i++) if (G.pl[i].used) LOG("score %-15s %d kills %d deaths%s%s", G.pl[i].name, G.pl[i].kills, G.pl[i].deaths, G.pl[i].remote ? " remote" : "", i == G.me ? " me" : "");
    if (!maxFrames && maxSecs <= 0) saveCfg(); G.leave(); capture(false); A.shutdown(); R.shutdown(); DestroyWindow(g_wnd); WSACleanup(); timeEndPeriod(1); LOG("clean exit"); if (g_log) fclose(g_log); return g_validationErrors ? 2 : 0;
}
