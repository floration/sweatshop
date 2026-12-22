// HEARSAY - a pitch-black 1v1. You fight by sound: footsteps, reloads, your own sonar. A gunshot lights the room for
// one frame. Win32 + Vulkan + winsock + waveOut, nothing else beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include "ui.h"
#include "game.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "HEARSAY", MB_ICONERROR | MB_OK); ExitProcess(1); }

struct Config { float sens; int fov, volume, skill, arena, fullscreen, vsync, lines, aid; char name[16], ip[64]; };
static Config cfg = { 1.0f, 75, 80, 1, 0, 0, 1, 360, 0, "", "127.0.0.1" };
static char g_dir[MAX_PATH];
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%shearsay.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); char u[64] = "player"; DWORD n = sizeof u; GetUserNameA(u, &n); snprintf(cfg.name, sizeof cfg.name, "%.15s", u); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(fov) I(volume) I(skill) I(arena) I(fullscreen) I(vsync) I(lines) I(aid) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v); if (!strcmp(k, "name")) snprintf(cfg.name, 16, "%.15s", v); if (!strcmp(k, "ip")) snprintf(cfg.ip, 64, "%.63s", v); }
#undef I
    fclose(f); cfg.sens = clampf(cfg.sens, .05f, 10); cfg.fov = clampi(cfg.fov, 50, 100); cfg.volume = clampi(cfg.volume, 0, 100); cfg.skill = clampi(cfg.skill, 0, SKILLS - 1); cfg.arena = clampi(cfg.arena, 0, PRESETS - 1); if (cfg.lines != 270 && cfg.lines != 540 && cfg.lines != 720) cfg.lines = 360;
}
static void saveCfg() { char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "name %s\nip %s\nsens %.2f\nfov %d\nvolume %d\nskill %d\narena %d\nfullscreen %d\nvsync %d\nlines %d\naid %d\n", cfg.name[0] ? cfg.name : "player", cfg.ip, cfg.sens, cfg.fov, cfg.volume, cfg.skill, cfg.arena, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.aid); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_captured, g_quit; static float g_mx, g_my; static char g_typed[32]; static int g_typedN; static POINT g_cursor;
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; g_mx = g_my = 0; }
static void capture(bool on) {
    if (on == g_captured) { if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); } return; } g_captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); while (ShowCursor(FALSE) >= 0) {} } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } g_mx = g_my = 0;
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; else if (k == VK_LEFT || k == VK_RIGHT || k == VK_BACK) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127 && g_typedN < 31) g_typed[g_typedN++] = (char)wp; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; return 0;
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
static Renderer R; static Game G; static Audio A; static FrameDesc F;
static bool g_menu = true; static int g_page, g_sel, g_edit = -1; static float g_yaw, g_pitch, g_menuT, g_time, g_revealK, g_deadT, g_menuPing; static int g_lastPhase = -1, g_lastRound = -1; static u32 g_arenaSeed = 0, g_meshSeed = 0; static int g_meshPreset = -1;
static u32 g_amb[2]; static float g_dripT, g_clockT; static bool g_tock; static char g_lanIp[64];
static float g_earT = -1; static const char* g_earLabel = "";
struct Heard { vec3 pos; float t, loud; int type; bool direct; }; static std::vector<Heard> g_heard;

static void syncMesh() { if (G.ar.seed != g_meshSeed || G.ar.preset != g_meshPreset) { R.setArena(G.ar); g_meshSeed = G.ar.seed; g_meshPreset = G.ar.preset; } }
// The fan and the tube never stop, so they have to stay under everything that matters: low, dull, and only really there up close.
static void hum(Audio& a, const Arena& ar, u32* id) { id[0] = a.play(S_FAN, ar.amb[A_FAN], 0.16f, false, 1, true, false, false, 0, 1500); id[1] = a.play(S_BUZZ, ar.amb[A_BUZZ], 0.022f, false, 1, true, false, false, 0, 4000); }
static void startAmbience() { A.stopAll(); A.setRoom(G.ar.rt60, G.ar.size); hum(A, G.ar, g_amb); g_dripT = 1; g_clockT = 0.5f; }
static void ambience(float dt) {
    if (!G.active && !g_menu) return; g_dripT -= dt; g_clockT -= dt;
    if (g_dripT <= 0) { g_dripT = rnd(0.5f, 2.2f); vec3 p = G.ar.amb[A_DRIP] + V(rnd(-.4f, .4f), 0, rnd(-.4f, .4f)); p.y = 0.05f; A.play(S_DRIP, p, rnd(0.12f, 0.3f), false, rnd(0.85f, 1.2f), false, false, false); }
    if (g_clockT <= 0) { g_clockT += 1.0f; A.play(g_tock ? S_TOCK : S_TICK, G.ar.amb[A_CLOCK], 0.06f, false, 1, false, false, false); g_tock = !g_tock; }
}
static uint32_t g_jit = 12345;
static void playEv(const SoundEv& e) {
    int me = G.me; bool own = e.owner == me && G.role != R_BOTS; Player& p = G.pl[me]; float jr = 0.94f + rnd01(g_jit) * 0.12f;
    auto at = [&](int s, float loud, vec3 headPos, float rate, float fcMax = 0) { if (own) A.play(s, headPos, loud, true, rate, false, false, true, -1, fcMax); else A.play(s, e.pos, loud, false, rate, false, false, true, -1, fcMax); };
    float side = (p.foot & 1) ? .12f : -.12f;
    switch (e.type) {
    case E_STEP: { int m = clampi(e.mat, 0, 3); float effort = e.loud / MAT_LOUD[m];   // a foot set down slowly has no click in it, and lands a little lower
        at(S_STEPC + m, e.loud * (own ? 0.55f : 1.0f), V(side, -1.55f, 0.12f), effort < .1f ? jr * .9f : jr, effort < .1f ? 1600.0f : effort < .5f ? 9000.0f : 0.0f); break; }
    case E_SHOT: { at(S_SHOT, own ? 1.3f : 3.0f, V(0.18f, -0.25f, 0.5f), jr); float d = len(e.pos - G.eye(p)); if (own) A.deafen(0.85f); else if (d < 6) A.deafen(0.55f * (1 - d / 6)); break; }
    case E_RICO: A.play(S_RICO, e.pos, 1.1f * e.loud / 0.45f, false, jr); break;
    case E_WHIZ: if (e.owner != me) { A.play(S_WHIZ, e.pos, 1.4f, false, jr); A.deafen(0.25f); } break;
    case E_DRY: at(S_DRY, e.loud * 3, V(0.15f, -0.3f, 0.4f), jr); break;
    case E_SHELL: at(S_SHELL, e.loud * 2.5f, V(0.12f, -0.4f, 0.35f), jr); break;
    case E_OPEN: at(S_OPEN, e.loud * 2.5f, V(0.12f, -0.4f, 0.35f), 1); break;
    case E_CLOSE: at(S_CLOSE, e.loud * 2.5f, V(0.12f, -0.4f, 0.35f), 1); break;
    case E_PING: at(S_PING, e.loud * 1.4f, V(0, 0.05f, 0.3f), e.var ? 0.85f : 1.0f); break;
    case E_TOSS: at(S_TOSS, e.loud * 4, V(0.2f, 0, 0.3f), jr); break;
    case E_CLACK: { int m = clampi(e.mat, 0, 3); A.play(m == M_WATER ? S_SPLOSH : S_CLACK, e.pos, e.loud * 1.2f, false, jr);   // on grating the floor rings too, on glass it shatters some more
        if (m == M_METAL) A.play(S_STEPM, e.pos, e.loud * 0.9f, false, 1.3f * jr); if (m == M_GLASS) A.play(S_STEPG, e.pos, e.loud * 0.9f, false, 1.2f * jr); break; }
    case E_BREATH: at(S_BREATH, e.loud * (own ? 0.5f : 1.6f), V(0, -0.05f, 0.08f), jr); break;
    case E_THUD: A.play(S_THUD, e.pos, e.loud * 1.4f, false, jr); break;
    case E_ALARM: A.ui(S_ALARM, 0.22f); break;
    }
    if (!own && e.type != E_ALARM && e.owner <= 1 && G.active) {   // what the hearing aid would draw
        vec3 ear = G.eye(p); float dist = len(e.pos - ear); bool direct = G.ar.sees(ear, e.pos); float lvl = e.loud * (e.type == E_SHOT ? 3 : 1) / tmax(dist, 0.6f); if (lvl > 0.008f) { Heard h; h.pos = e.pos; h.t = 0; h.loud = lvl; h.type = e.type; h.direct = direct; g_heard.push_back(h); if (g_heard.size() > 40) g_heard.erase(g_heard.begin()); }
    }
}

static void lanIp() { g_lanIp[0] = 0; char h[256]; if (gethostname(h, sizeof h)) return; addrinfo hint = {}, *res = 0; hint.ai_family = AF_INET; if (getaddrinfo(h, 0, &hint, &res) || !res) return; for (addrinfo* a = res; a; a = a->ai_next) { sockaddr_in* s = (sockaddr_in*)a->ai_addr; u8* b = (u8*)&s->sin_addr; if (b[0] == 127) continue; snprintf(g_lanIp, sizeof g_lanIp, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]); break; } freeaddrinfo(res); }
static u32 freshSeed() { u32 s = (u32)GetTickCount() * 2654435761u ^ 0x5bd1e995u ^ (u32)(nowSec() * 1e6); return s ? s : 1; }
static void beginSolo() { snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "you"); u32 s = cfg.arena == 3 ? freshSeed() : 1000 + cfg.arena * 17; G.startSolo(cfg.arena, s, cfg.skill); g_menu = false; }
static void beginHost() { snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "host"); u32 s = cfg.arena == 3 ? freshSeed() : 1000 + cfg.arena * 17; G.host(cfg.arena, s); if (G.active) { g_menu = false; lanIp(); } }

static void earCheck(float dt) {
    if (g_earT < 0) return; float t0 = g_earT; g_earT += dt; static const vec3 P[6] = { V(0, 0, 1.6f), V(1.6f, 0, 0), V(0, 0, -1.6f), V(-1.6f, 0, 0), V(0, 1.5f, 0.3f), V(0, -1.5f, 0.3f) }; static const char* L[6] = { "in front", "to your right", "behind you", "to your left", "above", "below" };
    for (int i = 0; i < 6; i++) { float t = 0.3f + i * 1.1f; if (t0 < t && g_earT >= t) { for (int k = 0; k < 3; k++) A.play(k == 1 ? S_SHELL : S_CLACK, P[i], 0.7f, true, 1.0f + k * 0.05f); g_earLabel = L[i]; } }
    if (g_earT > 7) { g_earT = -1; g_earLabel = ""; }
}

static void updateMenu() {
    enum { RESUME = 1, SOLO, SKILL, ARENA, HOST, JOIN, EARS, OPTIONS, LEAVE, QUIT };
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 640 ? 2 : 1; float W = (float)R.W, H = (float)R.H, x = floorf(W * .08f), y; POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale }; static POINT lastC; bool moved = c.x != lastC.x || c.y != lastC.y; lastC = c;
    if (G.active) u.rect(0, 0, W, H, C(0, 0, 0, .6f));
    u.text(x, floorf(H * .12f), "HEARSAY", BONE, 7 * k); u.rect(x, floorf(H * .12f) + 56 * k, 41.0f * 6 * k, (float)k, fade(SONAR, .7f)); u.text(x, floorf(H * .12f) + 63 * k, "you will not see them. listen.", ASH, k);
    u.text(x, floorf(H * .12f) + 75 * k, "headphones on.", fade(SONAR, .8f), k); y = floorf(H * .38f);
    char it[14][96]; int id[14], n = 0; auto add = [&](int i, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(it[n], 96, f, a); va_end(a); id[n++] = i; }; const char* cur = ((int)(g_menuT * 2) & 1) ? "_" : " "; static const int LN[4] = { 270, 360, 540, 720 }; int px = 1; for (int i = 0; i < 4; i++) if (LN[i] == cfg.lines) px = i; static const char* PX[4] = { "coarse", "normal", "fine", "finest" };
    if (g_page == 0) {
        if (G.active) add(RESUME, "back into the dark");
        if (!G.active) { add(SOLO, "duel the other one"); add(SKILL, "  it hears     < %s >", SKILL_NAME[cfg.skill]); add(ARENA, "  the room     < %s >", ARENA_NAME[cfg.arena]); add(HOST, "host a duel"); add(JOIN, "join  %s%s", cfg.ip, g_edit == JOIN ? cur : ""); add(EARS, "ear check"); }
        add(OPTIONS, "settings"); if (G.active) add(LEAVE, "walk out"); add(QUIT, "quit");
    } else { add(100, "name          %s%s", cfg.name, g_edit == 100 ? cur : ""); add(101, "mouse speed   < %.2f >", cfg.sens); add(102, "field of view < %d >", cfg.fov); add(103, "volume        < %d >", cfg.volume); add(104, "pixels        < %s >", PX[px]);
        add(105, "fullscreen    < %s >", cfg.fullscreen ? "yes" : "no"); add(106, "vsync         < %s >", cfg.vsync ? "on" : "off"); add(107, "hearing aid   < %s >", cfg.aid ? "show sounds" : "off"); add(110, "done"); }
    if (g_sel >= n) g_sel = 0; int go = 0, lr = 0; float lh = 14.0f * k;
    for (int i = 0; i < n; i++) if (c.x >= x - 8 && c.x < x + 240 * k && c.y >= y + i * lh - 3 && c.y < y + i * lh + lh - 3) { if (moved && g_edit < 0 && g_sel != i) { g_sel = i; A.ui(S_UI, .1f); } if (g_mbHit[0]) { g_sel = i; if (g_edit >= 0) g_edit = -1; go = 1; bool slider = (g_page == 1 && id[i] > 100 && id[i] < 110) || id[i] == SKILL || id[i] == ARENA; if (slider) { go = 0; lr = c.x < x + 17 * 6 * k ? -1 : 1; } } if (g_mbHit[1]) lr = -1; }
    if (g_edit >= 0) {
        char* t = g_edit == JOIN ? cfg.ip : cfg.name; size_t mx = g_edit == JOIN ? 40 : 15; for (int i = 0; i < g_typedN; i++) { size_t l = strlen(t); if (l < mx && (g_edit == 100 || g_typed[i] != ' ')) { t[l] = g_typed[i]; t[l + 1] = 0; } } if (g_hit[VK_BACK] && t[0]) t[strlen(t) - 1] = 0;
        if (g_hit['V'] && g_key[VK_CONTROL] && OpenClipboard(g_wnd)) { HANDLE h = GetClipboardData(CF_TEXT); const char* s = h ? (const char*)GlobalLock(h) : 0; if (s) { size_t l = 0; for (; s[l] && l < mx && s[l] > 32 && s[l] < 127; l++) t[l] = s[l]; t[l] = 0; GlobalUnlock(h); } CloseClipboard(); }
        if (g_hit[VK_ESCAPE]) g_edit = -1; else if (g_hit[VK_RETURN]) { bool j = g_edit == JOIN; g_edit = -1; saveCfg(); if (j) { snprintf(G.myName, 16, "%s", cfg.name[0] ? cfg.name : "guest"); G.join(cfg.ip); } }
    } else {
        if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_UI, .1f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_UI, .1f); } if (g_hit[VK_LEFT] || g_hit['A']) lr = -1; if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) go = 1;
        if (g_hit[VK_ESCAPE]) { if (g_page) { g_page = 0; g_sel = 0; saveCfg(); } else if (G.active) { g_menu = false; } else if (G.connecting) G.leave(); }
        int s = id[g_sel]; if (go || lr) A.ui(S_UI, .2f, 1.4f);
        if (s == SKILL && (go || lr)) { cfg.skill = (cfg.skill + (lr < 0 ? SKILLS - 1 : 1)) % SKILLS; go = lr = 0; saveCfg(); }
        if (s == ARENA && (go || lr)) { cfg.arena = (cfg.arena + (lr < 0 ? PRESETS - 1 : 1)) % PRESETS; go = lr = 0; saveCfg(); G.setArena(cfg.arena, 1000 + cfg.arena * 17); syncMesh(); startAmbience(); }
        if (go) { if (s == RESUME) g_menu = false; if (s == SOLO) beginSolo(); if (s == HOST) beginHost(); if (s == JOIN || s == 100) { g_edit = s; g_typedN = 0; } if (s == EARS) { g_earT = 0; } if (s == OPTIONS) { g_page = 1; g_sel = 0; } if (s == LEAVE) { G.leave(); g_sel = 0; startAmbience(); } if (s == QUIT) g_quit = true; if (s == 110) { g_page = 0; g_sel = 0; saveCfg(); } if (s > 100 && s < 110) lr = 1; }
        if (lr) { if (s == 101) cfg.sens = clampf(cfg.sens + lr * .05f, .05f, 10); if (s == 102) cfg.fov = clampi(cfg.fov + lr * 5, 50, 100); if (s == 103) cfg.volume = clampi(cfg.volume + lr * 5, 0, 100); if (s == 104) { cfg.lines = LN[(px + lr + 4) % 4]; R.targetLines = cfg.lines; R.dirty = true; } if (s == 105) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 106) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } if (s == 107) cfg.aid ^= 1; }
    }
    A.volume = cfg.volume / 100.0f * 0.8f; if (g_sel >= n) g_sel = 0;
    for (int i = 0; i < n; i++) { bool on = i == g_sel; if (on) u.rect(x - 8 * k, y + i * lh + 1, 3.0f * k, 5.0f * k, SONAR); u.text(x, y + i * lh, it[i], on ? BONE : ASH, k); }
    if (g_page == 0 && !G.active && n > 2) u.text(x + 250 * k, y + 2 * lh, ARENA_BLURB[cfg.arena], fade(ASH, .7f), k);
    if (g_page == 0) { float yy = H - 50 * k; Col hc = fade(ASH, .75f); u.text(x, yy, "wasd move   shift run (loud)   ctrl sneak (near silent)", hc, k); u.text(x, yy + 10 * k, "left fire   r reload, a shell at a time   q / right sonar ping   e throw a stone", hc, k); u.text(x, yy + 20 * k, "a shot lights the room for one frame. so does theirs.   f11 window", hc, k); }
    if (g_earT >= 0 && g_earLabel[0]) u.textf(W * .5f, H * .3f, SONAR, 2 * k, 1, "%s", g_earLabel);
    if (G.statusT > 0) u.text(x, y + n * lh + 10 * k, G.status, EMBER, k);
}

static void hud() {
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 640 ? 2 : 1; float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2), cy = floorf(H / 2); Player& p = G.my(); int foe = 1 - G.me; Player& o = G.pl[foe];
    if (p.alive && G.phase != PH_REVEAL && G.phase != PH_OVER) u.rect(cx, cy, 1, 1, fade(BONE, .35f));
    if (cfg.aid) for (size_t i = 0; i < g_heard.size(); i++) {   // hearing aid: an arc on a ring, pointing where the sound seemed to come from
        Heard& h = g_heard[i]; vec3 ear = G.eye(p); Prop pr = G.ar.propagate(ear, G.D[G.me], h.pos); vec3 d = pr.pos - ear; float a = wrapAngle(yawOf(d) - g_yaw), fa = clampf(1 - h.t / 0.9f, 0, 1) * clampf(h.loud * 12, 0.25f, 1);
        Col c = h.type == E_SHOT ? EMBER : h.type == E_PING ? SONAR : pr.direct ? BONE : ASH; float rr = H * 0.2f; u.ring(cx, cy, rr, a - 0.14f, a + 0.14f, fade(c, fa), 2.0f * k); u.ring(cx, cy, rr + 3 * k, a - 0.05f, a + 0.05f, fade(c, fa * .7f), (float)k); }
    float x = 14.0f * k, y = H - 20.0f * k;
    if (p.alive) {
        for (int i = 0; i < CHAMBERS; i++) { float a = i * 2 * PI / CHAMBERS, r = 7.0f * k; bool full = i < p.ammo; u.rect(floorf(x + 9 * k + sinf(a) * r), floorf(y - 2 * k - cosf(a) * r), 2.0f * k, 2.0f * k, full ? BONE : fade(ASH, .3f)); }
        if (p.reloading) u.text(x + 22 * k, y - 5 * k, "loading...", EMBER, k); else if (p.ammo == 0) u.text(x + 22 * k, y - 5 * k, "empty - r", BLOOD, k);
        const char* mv = !p.moving ? "still" : p.mode == MV_SNEAK ? "sneaking" : p.mode == MV_RUN ? "running" : "walking"; u.text(x, y - 22 * k, mv, p.mode == MV_RUN && p.moving ? EMBER : fade(ASH, .8f), k);
        if (p.windT > 0.5f) u.text(x + 60 * k, y - 22 * k, "winded", fade(EMBER, .8f), k);
        float rx = W - 14 * k; float pr = 1 - p.pingT / PING_CD; u.textf(rx, y - 5 * k, pr >= 1 ? SONAR : fade(ASH, .6f), k, 2, "q sonar"); u.rect(rx - 42 * k, y + 5 * k, 42.0f * k * pr, (float)k, pr >= 1 ? SONAR : fade(ASH, .5f));
        u.textf(rx, y - 18 * k, p.stones ? BONE : fade(ASH, .5f), k, 2, "e stones %d", p.stones);
        int mat = G.ar.matAt(p.pos); u.textf(rx, y - 31 * k, fade(ASH, .6f), k, 2, "on %s", MAT_NAME[mat]);
    }
    if (G.phase != PH_WAIT && o.used) { u.textf(cx - 10 * k, 8.0f * k, BONE, k, 2, "%s %d", p.name, G.score[G.me]); u.textf(cx, 8.0f * k, fade(ASH, .7f), k, 1, ":"); u.textf(cx + 10 * k, 8.0f * k, BONE, k, 0, "%d %s", G.score[foe], o.name); u.textf(cx, 18.0f * k, fade(ASH, .5f), k, 1, "first to %d", WIN_SCORE); }
    if (G.phase == PH_WAIT) { if (G.role == R_HOST) { u.textf(cx, cy - 30 * k, BONE, k, 1, "waiting for someone to join"); u.textf(cx, cy - 18 * k, fade(ASH, .8f), k, 1, "they join %s%s%d", g_lanIp[0] ? g_lanIp : "your ip", ":", NET_PORT); u.textf(cx, cy - 6 * k, fade(ASH, .6f), k, 1, "walk around. learn the room by ear."); } else u.textf(cx, cy - 30 * k, BONE, k, 1, "waiting for the host"); }
    if (G.phase == PH_READY) { u.textf(cx, cy - 40 * k, BONE, 3 * k, 1, "%d", (int)ceilf(tmax(0.01f, G.phaseT))); u.textf(cx, cy - 10 * k, fade(ASH, .8f), k, 1, "round %d. listen.", G.round + 1); }
    if (G.phase == PH_LIVE && G.roundT < 1.5f) u.textf(cx, cy - 30 * k, fade(BONE, 1 - G.roundT / 1.5f), 2 * k, 1, "go");
    if (G.phase == PH_LIVE && G.roundT > ROUND_ALARM - 8 && G.roundT < ROUND_ALARM) u.textf(cx, 30.0f * k, fade(EMBER, .8f), k, 1, "the alarm comes in %d", (int)ceilf(ROUND_ALARM - G.roundT));
    if (G.phase == PH_LIVE && G.roundT >= ROUND_ALARM) u.textf(cx, 30.0f * k, fade(EMBER, .6f), k, 1, "alarm: everyone pings every %d s", (int)ALARM_EVERY);
    if (G.phase == PH_REVEAL || G.phase == PH_OVER) {
        bool won = G.killer == G.me || (G.role == R_CLIENT ? G.roundWinner == G.me : false); if (G.roundWinner >= 0) won = G.roundWinner == G.me;
        if (G.phase == PH_OVER) { bool mw = G.matchWinner == G.me; u.textf(cx, cy - 50 * k, mw ? BONE : BLOOD, 3 * k, 1, mw ? "you own the dark" : "the dark owns you"); u.textf(cx, cy - 16 * k, ASH, k, 1, "%d : %d", G.score[G.me], G.score[foe]);
            u.textf(cx, cy + 4 * k, fade(ASH, .8f), k, 1, G.role == R_CLIENT ? "the host decides on a rematch   esc menu" : "enter: again   esc: menu"); }
        else { u.textf(cx, cy - 40 * k, won ? BONE : BLOOD, 2 * k, 1, won ? "you heard them first" : "they heard you"); u.textf(cx, cy - 18 * k, fade(ASH, .8f), k, 1, "the lights come on"); }
    }
    if (G.statusT > 0) u.textf(cx, H - 40 * k, fade(EMBER, tmin(1.0f, G.statusT)), k, 1, "%s", G.status);
}

static void buildFrame(float dt) {
    F.clear(); F.time = g_time; F.dt = dt; F.fovy = cfg.fov * PI / 180.0f;
    Player& p = G.my(); bool inGame = G.active;
    if (inGame) { F.cam = G.eye(p); F.yaw = g_yaw; F.pitch = g_pitch; }
    else { vec3 c = V(ARENA / 2, 1.6f, ARENA / 2); int cc = G.ar.cellOf(c); if (G.ar.wall[cc]) c = G.ar.spawnPos(0) + V(0, 1.6f, 0); F.cam = c; F.yaw = g_time * 0.07f; F.pitch = -0.05f; }
    // flashes: lit for the one frame after they happen, then gone
    for (size_t i = 0; i < G.flashes.size();) { FlashFx& f = G.flashes[i]; if (f.shown) { G.flashes[i] = G.flashes.back(); G.flashes.pop_back(); continue; } f.shown = true; LightD l; l.pos = f.pos; l.radius = 34; l.col = V(4.6f, 3.7f, 2.5f); F.lights.push_back(l); i++;
        if (f.owner == G.me && G.role != R_BOTS) continue;   // your own flash is behind your eyes' reach; theirs is a star in the dark
        DrawItem d; d.mesh = MS_FLASH; d.xf[0] = f.pos.x; d.xf[1] = f.pos.y; d.xf[2] = f.pos.z; d.xf[3] = G.pl[f.owner < 2 ? f.owner : 0].yaw; d.tint[0] = d.tint[1] = d.tint[2] = 1; d.tint[3] = 12; F.draws.push_back(d); }
    for (size_t i = 0; i < G.pings.size(); i++) { const PingFx& f = G.pings[i]; bool mine = f.owner == G.me || G.role == R_BOTS; if (!mine) continue; float r = f.t * PING_SPEED; if (r > PING_RANGE + 4) continue; PingD d; d.o = f.o; d.r = r; d.strength = 0.42f * clampf(1 - r / (PING_RANGE + 4), 0, 1); d.width = 0.45f + r * 0.015f; F.pings.push_back(d); }
    if (!inGame) { float t = fmodf(g_time, 4.0f); PingD d; d.o = F.cam; d.r = t * PING_SPEED * 0.5f; d.strength = 1.2f * clampf(1 - d.r / 30, 0, 1); d.width = 0.9f; F.pings.push_back(d); }
    bool reveal = inGame && (G.phase == PH_REVEAL || G.phase == PH_OVER || G.role == R_BOTS); g_revealK = reveal ? tmin(1.0f, g_revealK + dt * 0.9f) : tmax(0.0f, g_revealK - dt * 3);
    F.amb = V(.5f, .46f, .4f) * (g_revealK * g_revealK * 0.9f); F.decay = 2.2f;
    if (inGame) for (int i = 0; i < 2; i++) { Player& q = G.pl[i]; if (!q.used || !q.alive || (i == G.me && G.role != R_BOTS)) continue; DrawItem d; d.mesh = MS_BODY; d.xf[0] = q.pos.x; d.xf[1] = q.pos.y; d.xf[2] = q.pos.z; d.xf[3] = q.yaw; d.tint[0] = d.tint[1] = d.tint[2] = 1; d.tint[3] = 0; F.draws.push_back(d); }
    for (size_t i = 0; i < G.stones.size(); i++) { DrawItem d; d.mesh = MS_STONE; vec3 s = G.stones[i].pos; d.xf[0] = s.x; d.xf[1] = s.y; d.xf[2] = s.z; d.xf[3] = g_time * 9 + i; d.tint[0] = d.tint[1] = d.tint[2] = 1; d.tint[3] = 0; F.draws.push_back(d); }
    if (inGame && !p.alive && G.role != R_BOTS) { g_deadT += dt; F.red = clampf(0.7f - g_deadT * 0.25f, 0, 0.7f); } else g_deadT = 0;
}

// ------------------------------------------------------------------ self test (headless: run with -selftest)
// Part 1 is the arenas and the sound, part 2 the gun and the bots, part 3 the network; build.bat runs them side by side. 0 is all of it.
static int selfTest(int part) {
    int bad = 0; auto ck = [&](bool ok, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, 300, f, a); va_end(a); LOG("%s  %s", ok ? "pass" : "FAIL", b); if (!ok) bad++; };
    double t0 = nowSec();
    if (part < 2) {   // arenas
        int asym = 0, disc = 0, badSpawn = 0, fallback = 0; float minSp = 1e9f; static float D[GN * GN];
        for (int pr = 0; pr < PRESETS; pr++) for (u32 s = 1; s <= 30; s++) { Arena a; a.generate(pr, s * 7919u); int fl = 0, first = -1; for (int c = 0; c < GN * GN; c++) { if (a.wall[c] != a.wall[Arena::mirror(c)]) asym++; if (!a.wall[c]) { fl++; if (first < 0) first = c; } }
            a.field(first, D); for (int c = 0; c < GN * GN; c++) if (!a.wall[c] && D[c] > 1e8f) disc++; if (a.wall[a.spawn[0]] || a.spawn[1] != Arena::mirror(a.spawn[0])) badSpawn++; a.field(a.spawn[0], D); minSp = tmin(minSp, D[a.spawn[1]]); if (a.fallback) fallback++; }
        ck(!asym && !disc && !badSpawn, "120 arenas: point-symmetric, every floor cell reachable, spawns mirrored (asym %d, cut off %d, bad spawns %d)", asym, disc, badSpawn);
        ck(minSp > 38 && fallback == 0, "spawns at least %.0f m apart by walking; fallback rooms used: %d", minSp, fallback);
    }
    Arena ar; ar.generate(0, 1000);
    if (part < 2) {   // grid walk, rays, walls
        vec3 a = ar.spawnPos(0) + V(0, 1.6f, 0); vec3 n; float t = ar.ray(a, V(0, 0, -1), 100, &n); vec3 hp = a + V(0, 0, -1) * t; ck(t > 0.5f && t < ARENA && ar.wallAt(hp.x, hp.z - 0.05f) && !ar.wallAt(hp.x, hp.z + 0.05f) && n.z > 0.9f, "a ray north from the spawn stops on a wall face (%.2f m, normal %.1f %.1f %.1f)", t, n.x, n.y, n.z);
        vec3 p = ar.spawnPos(0); bool inside = false; for (int k = 0; k < 600; k++) { p = p + V(0.05f, 0, -0.03f); ar.collide(p, RADIUS); int cx = (int)floorf(p.x / CELL), cz = (int)floorf(p.z / CELL); if (ar.isWall(cx, cz)) inside = true; } ck(!inside, "walking into walls never ends up inside one");
    }
    if (part < 2) {   // the ears: a click to the right should be louder and earlier in the right ear; behind should be duller than in front
        static Audio X; X.init(1, false); X.setRoom(0.3f, 0.5f, false);
        int clips = 0, badClip = 0; for (int s = 0; s < S_COUNT; s++) for (auto& q : X.snd[s]) { clips++; float l = Audio::loudest(q); if (!(l > 0.05f && l < 1.0f) || q.size() < 1000) badClip++; } ck(clips > 45 && !badClip && X.snd[S_STEPC].size() == 6, "%d sound clips loaded, none silent or broken", clips);
        auto render = [&](vec3 rel, std::vector<float>& L, std::vector<float>& Rr) { X.stopAll(); X.listen(V(10, 1.6f, 10), 0, 0, 0, 0); X.play(S_SHOT, rel, 1.0f, true, 1, false, false, false, 0); L.clear(); Rr.clear(); static float b[Audio::N * 2]; for (int i = 0; i < 30; i++) { X.mixBlock(b); for (int k = 0; k < Audio::N; k++) { L.push_back(b[k * 2]); Rr.push_back(b[k * 2 + 1]); } } };
        auto rms = [&](const std::vector<float>& v) { double s = 0; for (float x : v) s += x * x; return sqrt(s / v.size()); };
        auto lag = [&](const std::vector<float>& L, const std::vector<float>& Rr) { int best = 0; double bv = -1e30; for (int d = -48; d <= 48; d++) { double s = 0; for (size_t i = 100; i + 100 < L.size() && i < 6000; i++) s += L[i] * Rr[i + d]; if (s > bv) { bv = s; best = d; } } return best; };
        auto hf = [&](const std::vector<float>& v) { double s = 0, t = 0; for (size_t i = 1; i < v.size(); i++) { double d = v[i] - v[i - 1]; s += d * d; t += v[i] * v[i]; } return s / tmax(t, 1e-12); };
        std::vector<float> L, Rr; render(V(2, 0, 0), L, Rr); double gl = rms(L), gr = rms(Rr); int lg = lag(L, Rr);
        ck(gr > gl * 1.6, "source to the right: right ear %.1f dB louder", 20 * log10(gr / tmax(gl, 1e-9)));
        ck(lg < -15 && lg > -40, "source to the right: right ear %d samples (%.2f ms) earlier", -lg, -lg * 1000.0 / Audio::RATE);
        render(V(-2, 0, 0), L, Rr); gl = rms(L); gr = rms(Rr); lg = lag(L, Rr); ck(gl > gr * 1.6 && lg > 15, "source to the left: mirrored (%.1f dB, %d samples)", 20 * log10(gl / tmax(gr, 1e-9)), lg);
        render(V(0, 0, 2), L, Rr); double hfF = hf(L) + hf(Rr), gF = rms(L) + rms(Rr); render(V(0, 0, -2), L, Rr); double hfB = hf(L) + hf(Rr), gB = rms(L) + rms(Rr);
        ck(hfB < hfF * 0.8, "behind sounds duller than in front (high-frequency share %.3f vs %.3f)", hfB, hfF); (void)gF; (void)gB;
        render(V(0, -1.5f, 0.2f), L, Rr); double hfD = hf(L); render(V(0, 1.5f, 0.2f), L, Rr); double hfU = hf(L); ck(fabs(hfD - hfU) / tmax(hfD, hfU) > 0.03, "below and above sound different (pinna: %.3f vs %.3f)", hfD, hfU);
        // round a corner: find a pair of cells with no line of sight but a short walk
        static float Dl[GN * GN]; vec3 lis = ar.spawnPos(0) + V(0, 1.6f, 0); ar.field(ar.cellOf(lis), Dl); int src = -1; for (int c = 0; c < GN * GN; c++) if (!ar.wall[c] && Dl[c] < 30 && Dl[c] > 4 && !ar.sees(lis, ar.center(c) + V(0, 1, 0))) { src = c; break; }
        if (src >= 0) { vec3 s = ar.center(src) + V(0, 1, 0); Prop pr = ar.propagate(lis, Dl, s); ck(!pr.direct && pr.occl >= 0.35f && pr.dist >= len(s - lis) - 0.01f && ar.sees(lis, lis + norm(pr.pos - lis) * 1.0f), "round a corner: heard from the opening, %.1f m of path vs %.1f m straight, muffled %.2f", pr.dist, len(s - lis), pr.occl); }
        else ck(false, "found no corner to listen round");
        {   // echoes: every bounce must be a real reflection off a real wall, and being near a wall must be audible
            int n = 0, wrong = 0, seen = 0; u32 rr = 77; for (int it = 0; it < 4000; it++) { vec3 s = V(rnd01(rr) * ARENA, .1f + rnd01(rr) * 2.5f, rnd01(rr) * ARENA), l = V(rnd01(rr) * ARENA, 1.6f, rnd01(rr) * ARENA); if (ar.wallAt(s.x, s.z) || ar.wallAt(l.x, l.z) || !ar.sees(s, l)) continue; seen++;
                X.ar = &ar; Audio::Path b[Audio::NR]; X.bounces(s, l, b); for (int k = 0; k < Audio::NR; k++) if (b[k].gain > 0) { n++; vec3 h; float t = ar.ray(l, norm(b[k].dir), 200, 0); h = l + norm(b[k].dir) * t; if (fabsf(len(h - l) + len(h - s) - b[k].delay) > 0.08f || b[k].delay < len(s - l) - 0.01f) wrong++; } }
            ck(seen > 100 && n > seen * 3 && wrong == 0, "%d echoes from %d places: each one leaves the listener, hits a surface and arrives at the source (%d wrong)", n, seen, wrong);
            auto tail = [&](vec3 lis, vec3 src, float from, float to) { static float Dq[GN * GN]; ar.field(ar.cellOf(lis), Dq); X.stopAll(); X.listen(lis, 0, 0, &ar, Dq); X.play(S_TICK, src, 1, false, 1, false, false, false, 0); static float b[Audio::N * 2]; double e = 0; int k0 = 0; for (int i = 0; i < 100; i++) { X.mixBlock(b); for (int k = 0; k < Audio::N; k++, k0++) if (k0 >= from * Audio::RATE && k0 < to * Audio::RATE) e += b[k * 2] * b[k * 2] + b[k * 2 + 1] * b[k * 2 + 1]; } return e; };
            int far_ = -1; vec3 l = ar.spawnPos(0) + V(0, 1.6f, 0); for (int c = 0; c < GN * GN; c++) if (!ar.wall[c] && ar.sees(l, ar.center(c)) && (far_ < 0 || len2d(ar.center(c) - l) > len2d(ar.center(far_) - l))) far_ = c; vec3 dir = norm(flat(ar.center(far_) - l)), nearP = l + dir * 1.0f, farP = l + dir * (len2d(ar.center(far_) - l)); X.setRoom(ar.rt60, ar.size);
            double rn = 10 * log10(tail(l, nearP, .3f, 1) / tmax(tail(l, nearP, 0, .2f), 1e-12)), rf = 10 * log10(tail(l, farP, .3f, 1) / tmax(tail(l, farP, 0, .2f), 1e-12)); ck(rf > rn + 4, "a sound at 1 m is dry (tail %.1f dB), one at %.0f m is mostly room (tail %.1f dB)", rn, len2d(farP - l), rf);
            for (int pr = 0; pr < 3; pr++) {   // the room's tail on its own: click in, 20 ms windows out. It must start at once, only ever die away, and take as long as it says
                Arena q; q.generate(pr, 1000 + pr * 17); X.setRoom(q.rt60, q.size); std::vector<double> w; for (int i = 0; i < 100; i++) { double e = 0; for (int k = 0; k < 960; k++) { float o4[4]; X.fdnTick(i == 0 && k == 0 ? 1.0f : 0.0f, o4); for (float v : o4) e += v * (double)v; } w.push_back(10 * log10(tmax(e, 1e-20))); }
                int pk = 0; double bump = 0, low = 1e9; for (int i = 0; i < 100; i++) if (w[i] > w[pk]) pk = i; for (int i = pk; i < 40; i++) { bump = tmax(bump, w[i] - low); low = tmin(low, w[i]); } int a = 4, z = 4 + (int)(q.rt60 * .5f / .02f); if (z > 99) z = 99; double rt = 60 * (z - a) * .02 / tmax(w[a] - w[z], 1e-3); double early = w[pk] - tmax(w[0], w[1]); ck(pk <= 4 && early < 3 && bump < 3 && rt > q.rt60 * .6 && rt < q.rt60 * 1.25, "%s tail: %.1f dB under full strength within 40 ms, loudest by %d ms, no echo standing out (%.1f dB), dies in %.2f s (room says %.2f)", ARENA_NAME[pr], early, (pk + 1) * 20, bump, rt, q.rt60); }
            for (int pr = 0; pr < 3; pr++) {   // can you still hear them walk over the room's own noise?
                Arena q; q.generate(pr, 1000 + pr * 17); static float Dq[GN * GN]; vec3 ls = q.spawnPos(0) + V(0, 1.6f, 0); q.field(q.cellOf(ls), Dq); int c0 = -1; float bd = 99; for (int c = 0; c < GN * GN; c++) if (!q.wall[c] && Dq[c] < 1e8f && fabsf(Dq[c] - 12) < bd) { bd = fabsf(Dq[c] - 12); c0 = c; } u32 id[2];
                auto level = [&](bool humOn, float step, float fc) { X.setRoom(q.rt60, q.size); X.stopAll(); X.listen(ls, 0, 0, &q, Dq); if (humOn) hum(X, q, id); static float b[Audio::N * 2]; std::vector<float> o; for (int i = 0; i < 160; i++) { if (i == 100 && step > 0) { vec3 p = q.center(c0); p.y = .03f; X.play(S_STEPC, p, step, false, 1, false, false, true, 0, fc); } X.mixBlock(b); if (i >= 100) for (int k = 0; k < Audio::N; k++) o.push_back(b[k * 2]); } return 20 * log10(tmax(Audio::loudest(o), 1e-9f)); };
                double bg = level(true, 0, 0), walk = level(false, .3f, 9000), run = level(false, .85f, 0), sneak = level(false, .045f, 1600); ck(walk > bg + 6 && run > walk + 6 && sneak < walk - 12, "%s, 12 m away: running %.0f dB, walking %.0f, sneaking %.0f, the room's own hum %.0f", ARENA_NAME[pr], run, walk, sneak, bg); }
            X.stopAll(); X.listen(l, 0, 0, &ar, 0); static float b[Audio::N * 2]; double worst = 0, sum = 0; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); for (int i = 0; i < 24; i++) X.play(S_FAN, l + dirFrom(i * .26f, 0) * .8f, .3f, false, 1, true); for (int i = 0; i < 100; i++) { double q = nowSec(); X.mixBlock(b); q = nowSec() - q; sum += q; worst = tmax(worst, q); } SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); ck(sum / 100 < 0.004 && worst < 0.02, "24 voices with all their echoes take %.2f ms of every 10 ms block (worst %.2f)", sum * 10, worst * 1000); X.stopAll();
        }
        if (GetFileAttributesA("test_results") != INVALID_FILE_ATTRIBUTES) {   // a staged half minute of game sound, to listen to
            static float Dq[GN * GN]; vec3 l = ar.spawnPos(0) + V(0, 1.6f, 0); ar.field(ar.cellOf(l), Dq); X.setRoom(ar.rt60, ar.size); X.stopAll(); float open = 0, oy = 0; for (int k = 0; k < 64; k++) { float t = ar.ray(l, dirFrom(k * PI / 32, 0), 40, 0); if (t > open) { open = t; oy = k * PI / 32; } } float yaw = oy - PI / 2; X.listen(l, yaw, 0, &ar, Dq);
            struct Cue { float t; int s; vec3 p; float g, fc; }; std::vector<Cue> q; auto put = [&](float t, int s, vec3 p, float g, float fc = 0) { Cue c = { t, s, p, g, fc }; q.push_back(c); }; vec3 d = dirFrom(oy, 0); float reach = tmin(open - 1, 14.0f);
            for (int i = 0; i < 12; i++) { vec3 p = l + d * (reach - i * (reach - 1.5f) / 11); p.y = .03f; put(0.5f + i * .55f, S_STEPC, p, .45f, 9000); } for (int i = 0; i < 8; i++) { vec3 p = l + d * (1.5f + i * 1.3f); p.y = .03f; put(7.6f + i * .28f, i < 4 ? S_STEPM : S_STEPW, p, 1.2f); }
            vec3 g = l + d * tmin(reach, 6.0f); g.y = 1.2f; put(10.6f, S_OPEN, g, .5f); for (int i = 0; i < 4; i++) put(11.2f + i * .42f, S_SHELL, g, .5f); put(12.9f, S_CLOSE, g, .6f); put(14.0f, S_CLACK, l + d * 3 + V(0, -1.5f, 0), .8f); put(14.35f, S_CLACK, l + d * 3.6f + V(0, -1.5f, 0), .4f); put(15.4f, S_SHOT, g, 3); put(15.42f, S_RICO, l - d * .6f, .8f);
            FILE* f = fopen("test_results\\demo.wav", "wb"); if (f) { int blocks = 1850; u32 dn = blocks * Audio::N * 4, v; u16 s; fwrite("RIFF", 1, 4, f); v = dn + 36; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f); s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f); v = Audio::RATE; fwrite(&v, 4, 1, f); v = Audio::RATE * 4; fwrite(&v, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&dn, 4, 1, f);
                static float b[Audio::N * 2]; int clipped = 0; size_t next = 0; for (int i = 0; i < blocks; i++) { float t = i * .01f; for (next = 0; next < q.size(); next++) if (q[next].t >= t && q[next].t < t + .01f) X.play(q[next].s, q[next].p, q[next].g, false, 1, false, false, true, -1, q[next].fc); X.listen(l, yaw, 0, &ar, Dq); X.mixBlock(b); for (int k = 0; k < Audio::N * 2; k++) { if (!(fabsf(b[k]) < 100)) clipped++; short o = (short)(Audio::squash(b[k] * .8f) * 32000); fwrite(&o, 2, 1, f); } } fclose(f); ck(!clipped, "rendered test_results\\demo.wav"); }
        }
    }
    if (part == 0 || part == 2) {   // the revolver
        Game g; g.startSolo(0, 1000, 1); g.phase = PH_LIVE; g.pl[1].bot = false; Player& a = g.pl[0]; Player& b = g.pl[1];
        int c0 = -1, c1 = -1; for (int c = 0; c < GN * GN && c0 < 0; c++) { if (ar.wall[c]) continue; for (int d = 0; d < GN * GN; d++) { if (g.ar.wall[d]) continue; float L = len(g.ar.center(c) - g.ar.center(d)); if (L > 9 && L < 14 && g.ar.sees(g.ar.center(c) + V(0, 1.6f, 0), g.ar.center(d) + V(0, 1, 0)) && g.ar.sees(g.ar.center(c) + V(0, 1.6f, 0), g.ar.center(d) + V(0, 1.6f, 0))) { c0 = c; c1 = d; break; } } }
        a.pos = g.ar.center(c0); b.pos = g.ar.center(c1); vec3 to = (b.pos + V(0, 1.2f, 0)) - g.eye(a); Cmd c = {}; c.yaw = yawOf(to); c.pitch = pitchOf(to); c.fire = true; c.mode = MV_WALK; g.act(0, c, 1 / 120.0f);
        ck(!b.alive && g.score[0] == 1 && g.phase == PH_REVEAL && a.ammo == CHAMBERS - 1, "one shot, one kill at %.1f m", len(b.pos - a.pos));
        int sh = 0, rico = 0; for (size_t i = 0; i < g.sounds.size(); i++) { if (g.sounds[i].type == E_SHOT) sh++; if (g.sounds[i].type == E_RICO) rico++; } ck(sh == 1 && rico == 0 && g.flashes.size() == 1, "the shot was heard once and lit one flash");
        g.beginRound(); g.phase = PH_LIVE; vec3 wpos; int cw = -1; for (int cc = 0; cc < GN * GN && cw < 0; cc++) { int x = cc % GN, z = cc / GN; if (!g.ar.wall[cc] && g.ar.isWall(x, z - 1) && !g.ar.isWall(x, z - 2) && z > 2) cw = cc; }
        if (cw >= 0) { g.pl[0].pos = g.ar.center(cw); g.pl[1].pos = g.ar.center(cw - 2 * GN); g.sounds.clear(); c.yaw = 0; c.pitch = -0.05f; g.pl[0].fireT = 0; g.act(0, c, 1 / 120.0f); int rr = 0; for (size_t i = 0; i < g.sounds.size(); i++) if (g.sounds[i].type == E_RICO) rr++; ck(g.pl[1].alive && rr == 1, "a wall stops the bullet (ricochet heard: %d)", rr); (void)wpos; }
        g.pl[0].ammo = 0; g.pl[0].fireT = 0; g.sounds.clear(); g.act(0, c, 1 / 120.0f); ck(g.sounds.size() == 1 && g.sounds[0].type == E_DRY, "an empty gun clicks");
        Cmd rl = {}; rl.reload = true; rl.yaw = 0; g.act(0, rl, 1 / 120.0f); rl.reload = false; for (int i = 0; i < 120 * 4; i++) g.act(0, rl, 1 / 120.0f); int shells = 0; for (size_t i = 0; i < g.sounds.size(); i++) if (g.sounds[i].type == E_SHELL) shells++; ck(g.pl[0].ammo == CHAMBERS && shells == CHAMBERS && !g.pl[0].reloading, "reloading clicks in %d shells, one at a time, in %.1f s", shells, OPEN_T + SHELL_T * (CHAMBERS - 1));
        float open = 0, oy = 0; for (int k = 0; k < 32; k++) { float y = k * PI / 16; float t = g.ar.ray(g.ar.spawnPos(0) + V(0, 1, 0), dirFrom(y, 0), 40, 0); if (t > open) { open = t; oy = y; } }
        g.sounds.clear(); Cmd w = {}; w.fwd = 1; w.yaw = oy; w.mode = MV_SNEAK; float qs = 0, ql = 0; int ns = 0, nl = 0; g.pl[0].pos = g.ar.spawnPos(0); for (int i = 0; i < 240; i++) g.act(0, w, 1 / 120.0f); for (auto& e : g.sounds) if (e.type == E_STEP) { qs += e.loud; ns++; } g.sounds.clear(); w.mode = MV_RUN; g.pl[0].pos = g.ar.spawnPos(0); for (int i = 0; i < 240; i++) g.act(0, w, 1 / 120.0f); for (auto& e : g.sounds) if (e.type == E_STEP) { ql += e.loud; nl++; }
        ck(ns > 0 && nl > 0 && ql / nl > 8 * qs / ns, "running steps are %.0fx louder than sneaking ones", (ql / tmax(nl, 1)) / tmax(qs / tmax(ns, 1), 1e-6f));
    }
    if (part == 0 || part == 2) {   // bots duel each other
        int matches = 0, rounds = 0, kills = 0, slow = 0; float longest = 0; bool sane = true; int ping = 0, toss = 0, shots = 0;
        for (int m = 0; m < 4; m++) { Game g; g.startBots(m % PRESETS, 4000 + m, 1); float t = 0; int lastRound = -1; float roundStart = 0;
            for (int i = 0; i < 120 * 60 * 25 && g.phase != PH_OVER; i++) { g.update(1 / 120.0f, 0); t += 1 / 120.0f; if (g.round != lastRound) { lastRound = g.round; roundStart = t; } if (g.phase == PH_LIVE) longest = tmax(longest, t - roundStart);
                for (auto& e : g.sounds) { if (e.type == E_PING && !e.var) ping++; if (e.type == E_TOSS) toss++; if (e.type == E_SHOT) shots++; } g.sounds.clear(); for (int k = 0; k < 2; k++) if (!(fabsf(g.pl[k].pos.x) < 1e4f) || g.ar.wallAt(g.pl[k].pos.x, g.pl[k].pos.z)) sane = false; }
            if (g.phase == PH_OVER) matches++; rounds += g.round + 1; kills += g.pl[0].kills + g.pl[1].kills; if (t > 60 * 20) slow++; LOG("      match %d in %s: %d-%d after %d rounds, %.0f s", m, ARENA_NAME[m % PRESETS], g.score[0], g.score[1], g.round + 1, t); }
        ck(matches == 4 && sane, "4 bot matches finished (%d rounds, %d kills), nobody inside a wall", rounds, kills);
        ck(shots > kills && ping > 0 && toss > 0, "the bots shot %d times, pinged %d times, threw %d stones", shots, ping, toss);
    }
    if (part == 0 || part == 3) {   // two machines, one process, real loopback UDP
        g_netLoopback = true; static Game Hs, Cl; strcpy(Hs.myName, "host"); strcpy(Cl.myName, "guest"); Hs.host(1, 2024); ck(Hs.active, "host is listening on %d", NET_PORT); Cl.join("127.0.0.1"); Cmd hc = {}, cc = {}; hc.mode = cc.mode = MV_WALK;
        auto tick = [&](int n) { for (int i = 0; i < n; i++) { Hs.update(1 / 60.0f, &hc); Cl.update(1 / 60.0f, &cc); Sleep(3); } };
        tick(60); ck(Cl.active && Hs.link.used && Cl.ar.seed == Hs.ar.seed && Cl.ar.preset == 1 && !strcmp(Hs.pl[1].name, "guest") && !strcmp(Cl.pl[0].name, "host"), "guest joined, same room, both know the names");
        tick(60 * 4); ck(Hs.phase == PH_LIVE && Cl.phase == PH_LIVE, "the round went live on both machines");
        hc.yaw = Hs.pl[0].yaw; hc.fwd = 1; tick(40); hc.fwd = 0; tick(40); int steps = 0; for (auto& e : Cl.sounds) if (e.type == E_STEP && e.owner == 0) steps++; Cl.sounds.clear(); ck(steps > 0 && len(Cl.pl[0].pos - Hs.pl[0].pos) < 0.2f, "the guest hears the host's %d footsteps and has them in the right place", steps);
        // put the guest where it can see the host and shoot
        vec3 hp = Hs.pl[0].pos; int pick = -1; for (int c = 0; c < GN * GN && pick < 0; c++) { if (Cl.ar.wall[c]) continue; vec3 q = Cl.ar.center(c); float L = len(q - hp); if (L > 5 && L < 15 && Cl.ar.sees(q + V(0, 1.62f, 0), hp + V(0, 1.1f, 0))) pick = c; }
        if (pick >= 0) { Cl.pl[1].pos = Cl.ar.center(pick); tick(20); vec3 to = (Cl.pl[0].pos + V(0, 1.1f, 0)) - Cl.eye(Cl.pl[1]); cc.yaw = yawOf(to); cc.pitch = pitchOf(to); tick(2); cc.fire = true; tick(2); cc.fire = false; tick(60);
            ck(!Hs.pl[0].alive && Hs.score[1] == 1 && Cl.score[1] == 1 && Cl.phase == PH_REVEAL && Hs.phase == PH_REVEAL, "the guest shoots the host: both agree it is 0-1 (host %d-%d, guest %d-%d)", Hs.score[0], Hs.score[1], Cl.score[0], Cl.score[1]);
            tick(60 * 5); ck(Hs.phase == PH_READY && Cl.phase == PH_READY && Hs.round == 1 && Cl.round == 1 && Cl.pl[1].alive && Hs.pl[0].alive, "next round starts on both"); }
        else ck(false, "no spot to shoot the host from");
        Cl.leave(); tick(10); ck(!Hs.link.used || Hs.phase == PH_WAIT, "host notices the guest leaving"); Hs.leave();
    }
    LOG("self test: %d failed, %.1f s", bad, nowSec() - t0); return bad;
}

// ------------------------------------------------------------------ main
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0;
    bool test = strstr(cmd, "-selftest") != 0, shots = strstr(cmd, "-shots") != 0, validate = strstr(cmd, "-validate") != 0;
    char lp[MAX_PATH]; snprintf(lp, MAX_PATH, "%s%s", g_dir, test ? (strstr(cmd, "-selftest1") ? "selftest1.log" : strstr(cmd, "-selftest2") ? "selftest2.log" : strstr(cmd, "-selftest3") ? "selftest3.log" : "selftest.log") : shots ? "shots.log" : "hearsay.log"); g_log = fopen(lp, "w");
    WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); timeBeginPeriod(1);
    if (test) { g_quiet = true; int r = selfTest(strstr(cmd, "-selftest1") ? 1 : strstr(cmd, "-selftest2") ? 2 : strstr(cmd, "-selftest3") ? 3 : 0); fclose(g_log); return r; }
    loadCfg(); if (shots) { g_quiet = true; cfg.fullscreen = 0; cfg.lines = 360; cfg.aid = 1; }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "hearsay"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowA("hearsay", "HEARSAY", WS_OVERLAPPEDWINDOW | (shots ? 0 : WS_VISIBLE), 80, 80, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid); if (cfg.fullscreen) setFullscreen(true);
    R.init(g_wnd, hi, validate, cfg.vsync != 0, cfg.lines); A.init(cfg.volume / 100.0f * 0.8f, !shots); snprintf(G.myName, 16, "%s", cfg.name);
    G.setArena(cfg.arena, 1000 + cfg.arena * 17); syncMesh(); startAmbience();
    double last = nowSec(); int shotStage = 0; float shotT = 0; float fpsT = 0; int frames = 0;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        double now = nowSec(); float dt = (float)tmin(now - last, 0.1); last = now; g_time += dt; g_menuT += dt; fpsT += dt; frames++; if (fpsT > 5) { LOG("%.0f fps", frames / fpsT); fpsT = 0; frames = 0; }
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        if (!g_menu && !G.active) g_menu = true;
        bool playing = !g_menu && G.active && g_focus; capture(playing);
        Cmd c = {}; c.yaw = g_yaw; c.pitch = g_pitch; c.mode = MV_WALK; static bool pf, pr, pp, pt;   // a click waits for the next simulation tick
        if (playing) {
            g_yaw = wrapAngle(g_yaw + g_mx * 0.0022f * cfg.sens); g_pitch = clampf(g_pitch - g_my * 0.0022f * cfg.sens, -1.45f, 1.45f); g_mx = g_my = 0; c.yaw = g_yaw; c.pitch = g_pitch;
            c.fwd = (g_key['W'] ? 1.0f : 0.0f) - (g_key['S'] ? 1.0f : 0.0f); c.side = (g_key['D'] ? 1.0f : 0.0f) - (g_key['A'] ? 1.0f : 0.0f); c.mode = g_key[VK_CONTROL] || g_key['C'] ? MV_SNEAK : g_key[VK_SHIFT] ? MV_RUN : MV_WALK;
            pf |= g_mbHit[0]; pr |= g_hit['R']; pp |= g_hit['Q'] || g_mbHit[1]; pt |= g_hit['E'] || g_hit['G'];
            if (g_hit[VK_ESCAPE]) { g_menu = true; g_page = 0; g_sel = 0; g_hit[VK_ESCAPE] = false; }
            if (G.phase == PH_OVER && g_hit[VK_RETURN] && G.role != R_CLIENT) { if (G.role == R_SOLO) G.newMatch(); else if (G.role == R_HOST && G.link.used) G.newMatch(); }
        }
        if (shots) {   // staged pictures for checking the look: lights on, a flash, the afterimage, a ping, the menu
            shotT += dt; static const char* NAMES[6] = { "lit", "flash", "after", "ping", "aid", "menu" }; char path[MAX_PATH];
            if (shotStage == 0) { cfg.skill = 1; beginSolo(); G.phase = PH_LIVE; G.pl[1].bot = false; int c0 = -1, c1 = -1; for (int a = 0; a < GN * GN && c0 < 0; a++) { if (G.ar.wall[a]) continue; for (int b = 0; b < GN * GN; b++) { if (G.ar.wall[b]) continue; float L = len(G.ar.center(a) - G.ar.center(b)); if (L > 7 && L < 10 && G.ar.sees(G.ar.center(a) + V(0, 1.6f, 0), G.ar.center(b) + V(0, 1, 0))) { c0 = a; c1 = b; break; } } }
                G.pl[0].pos = G.ar.center(c0); G.pl[1].pos = G.ar.center(c1); vec3 to = G.pl[1].pos + V(0, 1.2f, 0) - G.eye(G.pl[0]); g_yaw = yawOf(to) + 0.25f; g_pitch = pitchOf(to); G.pl[1].yaw = yawOf(to) + PI; G.pl[1].netPos = G.pl[1].pos; G.pl[1].remote = true; G.phase = PH_REVEAL; G.phaseT = 99; G.roundWinner = 0; shotStage = 1; shotT = 0; }
            else if (shotStage == 1 && shotT > 1.3f) { snprintf(path, MAX_PATH, "%stest_results\\%s.png", g_dir, NAMES[0]); strcpy(R.shotPath, path); shotStage = 2; shotT = 0; }
            else if (shotStage == 2 && shotT > 0.5f) { G.phase = PH_LIVE; g_revealK = 0; R.histClear = true; shotStage = 3; shotT = 0; }
            else if (shotStage == 3 && shotT > 0.5f) { G.pl[0].fireT = 0; g_yaw -= 0.25f; g_pitch += 0.3f; pf = true; G.pl[1].alive = true; shotStage = 4; shotT = 0; snprintf(path, MAX_PATH, "%stest_results\\%s.png", g_dir, NAMES[1]); strcpy(R.shotPath, path); }
            else if (shotStage == 4) { shotStage = 5; shotT = 0; }
            else if (shotStage == 5 && shotT > 0.6f) { snprintf(path, MAX_PATH, "%stest_results\\%s.png", g_dir, NAMES[2]); strcpy(R.shotPath, path); shotStage = 6; shotT = 0; }
            else if (shotStage == 6 && shotT > 1.6f) { G.pl[0].pingT = 0; pp = true; shotStage = 7; shotT = 0; }
            else if (shotStage == 7 && shotT > 0.35f) { snprintf(path, MAX_PATH, "%stest_results\\%s.png", g_dir, NAMES[3]); strcpy(R.shotPath, path); shotStage = 8; shotT = 0; }
            else if (shotStage == 8 && shotT > 1.0f) { G.emit(E_STEP, 1, G.pl[1].pos, 0.6f); G.emit(E_SHOT, 1, G.eye(G.pl[1]), 1.0f); shotStage = 9; shotT = 0; }
            else if (shotStage == 9 && shotT > 0.1f) { snprintf(path, MAX_PATH, "%stest_results\\%s.png", g_dir, NAMES[4]); strcpy(R.shotPath, path); shotStage = 10; shotT = 0; }
            else if (shotStage == 10 && shotT > 0.3f) { G.leave(); g_menu = true; shotStage = 11; shotT = 0; }
            else if (shotStage == 11 && shotT > 0.8f) { snprintf(path, MAX_PATH, "%stest_results\\%s.png", g_dir, NAMES[5]); strcpy(R.shotPath, path); shotStage = 12; shotT = 0; }
            else if (shotStage == 12 && shotT > 0.3f) g_quit = true;
        }
        c.yaw = g_yaw; c.pitch = g_pitch; c.fire = pf; c.reload = pr; c.ping = pp; c.toss = pt; int t0 = G.ticks;
        G.update(dt, playing || shots ? &c : 0); if (G.ticks != t0 || !G.active) pf = pr = pp = pt = false;
        if (shots && shotStage == 4) { g_yaw += 0.25f; g_pitch -= 0.3f; }
        { static bool was; if (G.active && !was) { syncMesh(); startAmbience(); g_menu = false; R.histClear = true; } was = G.active; }
        if (G.active) syncMesh();
        // the round changed: face the way the spawn faces, play the cue
        if (G.active && (G.phase != g_lastPhase || G.round != g_lastRound)) {
            if (G.phase == PH_READY && (g_lastPhase != PH_READY || G.round != g_lastRound)) { g_yaw = G.my().yaw; g_pitch = 0; R.histClear = true; g_heard.clear(); }
            if (G.phase == PH_LIVE && g_lastPhase == PH_READY) A.ui(S_BELL, 0.18f);
            if (G.phase == PH_REVEAL && g_lastPhase != PH_REVEAL) { bool won = G.roundWinner >= 0 ? G.roundWinner == G.me : G.my().alive; A.ui(won ? S_WIN : S_LOSE, 0.25f); if (!G.my().alive) A.ui(S_RING, 0.05f); }
            g_lastPhase = G.phase; g_lastRound = G.round;
        }
        if (!G.active) { g_lastPhase = -1; g_lastRound = -1; }
        for (size_t i = 0; i < G.sounds.size(); i++) playEv(G.sounds[i]); G.sounds.clear();
        for (size_t i = 0; i < g_heard.size();) { g_heard[i].t += dt; if (g_heard[i].t > 0.9f) g_heard.erase(g_heard.begin() + i); else i++; }
        if (G.active) A.listen(G.eye(G.my()), g_yaw, g_pitch, &G.ar, G.D[G.me]); else { static float Dm[GN * GN]; static int dc = -1; vec3 cp = V(ARENA / 2, 1.6f, ARENA / 2); int cc = G.ar.cellOf(cp); if (G.ar.wall[cc]) cp = G.ar.spawnPos(0) + V(0, 1.6f, 0); if (G.ar.cellOf(cp) != dc || g_meshSeed != G.ar.seed) { dc = G.ar.cellOf(cp); G.ar.field(dc, Dm); } A.listen(cp, g_time * 0.07f, 0, &G.ar, Dm); }
        ambience(dt); earCheck(dt);
        buildFrame(dt);
        if (g_menu) updateMenu(); else hud();
        R.draw(F);
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typedN = 0;
        if (!g_focus && !shots) Sleep(10);
    }
    saveCfg(); G.leave(); A.shutdown(); R.shutdown(); LOG("validation errors: %d", g_validationErrors); fclose(g_log); WSACleanup(); return 0;
}
