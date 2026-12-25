// GRAP - throw iron at towers of stone, bone and rust on an altar over a sea of fire. Knock the effigies down. Feed the pit.
// Win32 + Vulkan + winsock + waveOut. No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <ctype.h>
#include "game.h"
#include "ui.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "GRAP", MB_ICONERROR | MB_OK); ExitProcess(1); }

struct Config { int volume, music, lines, fullscreen, vsync, trails, humans, bots, skill; float sens; char name[16], ip[64]; int arena; };
static Config cfg = { 80, 70, 448, 1, 1, 1, 2, 1, 1, 1.0f, "", "127.0.0.1", -1 };
static char g_dir[MAX_PATH];
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%sgrap.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); char u[64] = "sinner"; DWORD n = sizeof u; GetUserNameA(u, &n); snprintf(cfg.name, sizeof cfg.name, "%.15s", u); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(music) I(lines) I(fullscreen) I(vsync) I(trails) I(humans) I(bots) I(skill) I(arena) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v); if (!strcmp(k, "name")) snprintf(cfg.name, 16, "%.15s", v); if (!strcmp(k, "ip")) snprintf(cfg.ip, 64, "%.63s", v); }
#undef I
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.humans = (int)clampf((float)cfg.humans, 1, 4); cfg.bots = (int)clampf((float)cfg.bots, 0, 3); cfg.skill = (int)clampf((float)cfg.skill, 0, 2); cfg.sens = clampf(cfg.sens, .2f, 4); if (cfg.arena < -1 || cfg.arena >= NTHEME) cfg.arena = -1; if (cfg.lines != 240 && cfg.lines != 336) cfg.lines = 448;
}
static void saveCfg() { char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "name %s\nip %s\nvolume %d\nmusic %d\nlines %d\nfullscreen %d\nvsync %d\ntrails %d\nhumans %d\nbots %d\nskill %d\nsens %.2f\narena %d\n", cfg.name[0] ? cfg.name : "sinner", cfg.ip, cfg.volume, cfg.music, cfg.lines, cfg.fullscreen, cfg.vsync, cfg.trails, cfg.humans, cfg.bots, cfg.skill, cfg.sens, cfg.arena); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_mbUp[2], g_focus = true, g_quit, g_resized; static int g_wheel; static char g_typed[32]; static int g_typedN; static POINT g_cursor;
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; else if (k == VK_LEFT || k == VK_RIGHT || k == VK_BACK) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127 && g_typedN < 31) g_typed[g_typedN++] = (char)wp; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; g_mbUp[0] = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; SetCapture(w); return 0; case WM_RBUTTONUP: g_mb[1] = false; g_mbUp[1] = true; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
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

// ------------------------------------------------------------------ the rest of the program
static Renderer R; static Game G, Demo; static Audio A; static FrameDesc F;
static bool g_menu = true, g_stats; static int g_page, g_sel, g_edit = -1; static float g_menuT, g_fps;
static float camYaw = 0.6f, camPitch = 0.42f, camDist = 17, g_shake, g_flash, g_trailK, g_lightT = 6, g_thunderT = -1, g_black = 1; static vec3 g_cam, g_cr, g_cu, g_cf; static float g_tx, g_ty;
static float g_charge = -1; static int g_ammo = 0; static Aim g_aim; static int g_lastTurn = -1, g_lastPhase = -1;

struct Part { vec3 p, v; float life, max, size, grow, drag, grav; Col c; int shape; bool add; };
struct Pop { vec3 p; char t[24]; Col c; float age; int k; };
static std::vector<Part> parts; static std::vector<Pop> pops; struct Boom { vec3 p; float age, r; }; static std::vector<Boom> booms;

static void part(vec3 p, vec3 v, float life, float size, Col c, bool add, int shape = 0, float grav = 0, float drag = 0, float grow = 0) { if (parts.size() > 3000) return; Part q = { p, v, life, life, size, grow, drag, grav, c, shape, add }; parts.push_back(q); }
static Col kindCol(int k) { switch (k) { case K_STONE: return C(.45f, .43f, .43f); case K_RUST: return C(.55f, .26f, .1f); case K_BONE: return C(.85f, .8f, .65f); case K_VOLATILE: return C(.1f, .05f, .05f); case K_SOUL: return C(.2f, .9f, .5f); case K_EFFIGY: return C(.2f, .1f, .1f); default: return C(.3f, .28f, .28f); } }

static void handleEvents(Game& g, bool loud) {
    float vol = loud ? 1.0f : .35f;
    for (size_t i = 0; i < g.ev.size(); i++) { const GEvent& e = g.ev[i]; vec3 rel = e.p - g_cam;
        switch (e.type) {
        case GE_IMPACT: { int a = e.b, b = e.c; float s = clampf(e.a / 9, 0, 1); bool metal = a == K_RUST || b == K_RUST || a == K_BALL || b == K_BALL || a == K_ALTAR && b == K_BOMB; bool soft = a == K_BONE || b == K_BONE || a == K_EFFIGY || b == K_EFFIGY || a == K_SKULL || b == K_SKULL;
            A.at(metal ? S_CLANG : soft ? S_KNOCK : S_CLACK, rel, g_cr, (metal ? .5f : .8f) * s * vol, 9, rnd(.8f, 1.2f) * (metal ? 1.0f : 1.1f)); if (e.a > 5) A.at(S_THUD, rel, g_cr, s * .6f * vol, 8, rnd(.8f, 1.1f));
            int n = (int)clampf(e.a * .8f, 2, 10); Col c = kindCol(b == K_ALTAR ? a : b); for (int k = 0; k < n; k++) part(e.p, rndDir() * rnd(.5f, 2.5f) + V(0, 1.5f, 0), rnd(.4f, 1.0f), rnd(.03f, .07f), c, false, 2, 9.8f, .5f);
            if (metal) for (int k = 0; k < n; k++) part(e.p, rndDir() * rnd(2, 7), rnd(.15f, .4f), .025f, C(1, .7f, .3f), true, 1, 6); break; }
        case GE_BOOM: { A.at(S_BOOM, rel, g_cr, 1.3f * vol, 14, rnd(.85f, 1.05f)); A.at(S_THUD, rel, g_cr, 1.0f * vol, 10, .6f); Boom b = { e.p, 0, e.a }; booms.push_back(b); if (loud) { g_shake = tmax(g_shake, 1.0f); g_flash = tmax(g_flash, .7f); g_trailK = 1; }
            for (int k = 0; k < 26; k++) part(e.p + rndDir() * .3f, rndDir() * rnd(1, 5), rnd(.3f, .8f), rnd(.3f, .7f), C(1, rnd(.35f, .7f), .1f), true, 0, -1, 2.5f, 1.2f);
            for (int k = 0; k < 18; k++) part(e.p + rndDir() * .5f, rndDir() * rnd(.5f, 2) + V(0, 1.5f, 0), rnd(1.5f, 3.0f), rnd(.4f, .8f), C(.05f, .03f, .03f, .7f), false, 0, -.6f, 1.2f, .7f);
            for (int k = 0; k < 40; k++) part(e.p, rndDir() * rnd(5, 16), rnd(.3f, .9f), .03f, C(1, .8f, .4f), true, 1, 7, .4f);
            part(e.p, V(0, 0, 0), .45f, .4f, C(1, .5f, .2f), true, 3, 0, 0, 14); break; }
        case GE_SCORE: { Pop p; p.p = e.p; p.age = 0; p.k = e.c; snprintf(p.t, sizeof p.t, "+%d", (int)e.a); p.c = e.c == K_EFFIGY ? GOLD : e.c == K_SOUL ? SOUL : PCOL[e.b & 7]; pops.push_back(p); A.ui(S_TICK, .25f * vol, e.c == K_EFFIGY ? .8f : 1.0f);
            if (e.c == K_EFFIGY) { A.at(S_WAIL, rel, g_cr, .9f * vol, 12, rnd(.85f, 1.15f)); for (int k = 0; k < 24; k++) part(e.p + rndDir() * .2f, rndDir() * rnd(.5f, 2.5f) + V(0, 1, 0), rnd(.8f, 1.6f), rnd(.03f, .07f), C(.85f, .8f, .65f), false, 2, 9.8f, .3f); for (int k = 0; k < 14; k++) part(e.p, rndDir() * .8f + V(0, 1.5f, 0), rnd(1, 2), rnd(.08f, .16f), C(1, .5f, .15f), true, 0, -1.5f, 1); }
            if (e.c == K_SOUL) { A.at(S_CHIME, rel, g_cr, .7f * vol, 12); for (int k = 0; k < 20; k++) part(e.p, rndDir() * .6f + V(0, 2.5f, 0), rnd(1.5f, 2.5f), rnd(.1f, .2f), C(.3f, 1, .6f), true, 0, -1.5f, .8f); } break; }
        case GE_THROW: A.at(S_WHOOSH, rel, g_cr, .7f * vol, 6, rnd(.85f, 1.1f) * (e.b == A_SKULLS ? 1.3f : 1.0f)); break;
        case GE_TURN: if (loud) A.ui(S_UI, .4f, g.myTurn() ? 1.5f : 1.0f); break;
        case GE_BELL: if (loud) A.ui(S_BELL, .55f, e.a > 0 ? .75f : 1.0f); break;
        case GE_FUSE: A.at(S_FUSE, rel, g_cr, .6f * vol, 8); for (int k = 0; k < 8; k++) part(e.p, rndDir() * 3, .4f, .03f, C(1, .3f, .1f), true, 1, 4); break;
        case GE_VANISH: for (int k = 0; k < 10; k++) part(e.p + rndDir() * e.a, rndDir() * .4f + V(0, .6f, 0), rnd(.8f, 1.4f), rnd(.15f, .3f), C(.08f, .05f, .06f, .6f), false, 0, -.3f, 1, .4f); break;
        case GE_FAIL: if (loud) A.ui(S_FAIL, .7f); break;
        } }
    g.ev.clear();
}

// ---- drawing helpers
static void putInst(int mesh, const m3& R_, vec3 s, vec3 t, Col tint, float mat, float glow, float flash, float phase, vec3 ext) {
    Inst k; for (int i = 0; i < 3; i++) { k.r[i * 4 + 0] = comp(R_.c[0], i) * s.x; k.r[i * 4 + 1] = comp(R_.c[1], i) * s.y; k.r[i * 4 + 2] = comp(R_.c[2], i) * s.z; k.r[i * 4 + 3] = comp(t, i); }
    k.tint[0] = tint.r; k.tint[1] = tint.g; k.tint[2] = tint.b; k.tint[3] = 1; k.misc[0] = mat; k.misc[1] = glow; k.misc[2] = flash; k.misc[3] = phase; k.ext[0] = ext.x; k.ext[1] = ext.y; k.ext[2] = ext.z; k.ext[3] = 0; F.inst[mesh].push_back(k);
}
static m3 rotY(float a) { return qmat(qaxis(V(0, 1, 0), a)); }
static void quad(vec3 p, float s, Col c, bool add, int shape) { vec3 rel = p - g_cam; vec3 r = g_cr * s, u = g_cu * s; float a = add ? 0 : c.a; Col pc = C(c.r * (add ? c.a : c.a), c.g * c.a, c.b * c.a, a);
    FxV v[4]; vec3 P[4] = { rel - r - u, rel + r - u, rel + r + u, rel - r + u }; float U[4] = { -1, 1, 1, -1 }, W[4] = { -1, -1, 1, 1 }; for (int i = 0; i < 4; i++) { v[i].p = P[i]; v[i].u = U[i]; v[i].v = W[i]; v[i].shape = (float)shape; v[i].r = pc.r; v[i].g = pc.g; v[i].b = pc.b; v[i].a = pc.a; }
    F.fx.push_back(v[0]); F.fx.push_back(v[1]); F.fx.push_back(v[2]); F.fx.push_back(v[0]); F.fx.push_back(v[2]); F.fx.push_back(v[3]); }
static void flatQuad(vec3 c, float sx, float sz, Col col) { vec3 rel = c - g_cam; Col pc = C(col.r * col.a, col.g * col.a, col.b * col.a, col.a); FxV v[4]; vec3 P[4] = { rel + V(-sx, 0, -sz), rel + V(sx, 0, -sz), rel + V(sx, 0, sz), rel + V(-sx, 0, sz) }; float U[4] = { -1, 1, 1, -1 }, W[4] = { -1, -1, 1, 1 };
    for (int i = 0; i < 4; i++) { v[i].p = P[i]; v[i].u = U[i]; v[i].v = W[i]; v[i].shape = 0; v[i].r = pc.r; v[i].g = pc.g; v[i].b = pc.b; v[i].a = pc.a; } F.fx.push_back(v[0]); F.fx.push_back(v[1]); F.fx.push_back(v[2]); F.fx.push_back(v[0]); F.fx.push_back(v[2]); F.fx.push_back(v[3]); }
static void streak(vec3 a, vec3 b, float w, Col c) { vec3 ra = a - g_cam, rb = b - g_cam; vec3 side = norm(cross(rb - ra, ra)) * w; Col pc = C(c.r * c.a, c.g * c.a, c.b * c.a, 0); FxV v[4]; vec3 P[4] = { ra - side, ra + side, rb + side, rb - side }; float U[4] = { -1, 1, 1, -1 };
    for (int i = 0; i < 4; i++) { v[i].p = P[i]; v[i].u = U[i]; v[i].v = 0; v[i].shape = 1; v[i].r = pc.r; v[i].g = pc.g; v[i].b = pc.b; v[i].a = 0; } F.fx.push_back(v[0]); F.fx.push_back(v[1]); F.fx.push_back(v[2]); F.fx.push_back(v[0]); F.fx.push_back(v[2]); F.fx.push_back(v[3]); }
static bool toScreen(vec3 p, float& x, float& y) { vec3 rel = p - g_cam; float z = dot(rel, g_cf); if (z < .1f) return false; x = (dot(rel, g_cr) / z / g_tx * .5f + .5f) * R.W; y = (-dot(rel, g_cu) / z / g_ty * .5f + .5f) * R.H; return true; }

static void drawWorld(Game& g, float t) {
    // bodies
    for (size_t i = 0; i < g.ph.b.size(); i++) { const Body& o = g.ph.b[i]; if (!o.alive) continue; float ph = (float)(i % 17) * .37f, fl = clampf(o.flash, 0, 1);
        switch (o.kind) {
        case K_ALTAR: putInst(M_CUBE, o.R, o.he, o.p, C(1, 1, 1), 6, 0, 0, 0, o.he); break;
        case K_PILLAR: putInst(M_PILLAR, o.R, o.he, o.p, C(.9f, .85f, .88f), 7, 0, 0, ph, o.he); { vec3 top = o.p + V(0, o.he.y + .35f, 0); float s = .3f + .06f * sinf(t * 13 + ph * 9) + .04f * sinf(t * 23 + ph); const Theme& TH = THEMES[g.theme % NTHEME]; vec3 fc = V(TH.flame[0], TH.flame[1], TH.flame[2]);
            putInst(M_FLAME, rotY(t * 2 + ph), V(s, s * 1.4f, s), top, C(1, 1, 1), g.theme ? 8.0f : 0.0f, .4f, 0, 0, g.theme ? fc : V(1, 1, 1)); Light L = { top + V(0, .3f, 0), 7.5f, fc * 1.4f * (0.85f + .15f * sinf(t * 17 + ph)) }; F.lights.push_back(L); } break;
        case K_EFFIGY: putInst(M_EFFIGY, o.R, V(1, 1, 1), o.p, C(1, 1, 1), 0, 0, fl, ph, V(1, 1, 1)); break;
        case K_BALL: putInst(M_BALL, o.R, V(o.r, o.r, o.r), o.p, C(1, 1, 1), 0, 0, 0, ph, V(o.r, o.r, o.r)); break;
        case K_BOMB: putInst(M_BOMB, o.R, V(o.r, o.r, o.r), o.p, C(1, 1, 1), 0, .5f + .5f * sinf(t * 30), 0, ph, V(o.r, o.r, o.r)); if (F.lights.size() < 8) { Light L = { o.p, 3, V(1, .4f, .1f) }; F.lights.push_back(L); } part(o.p + qrot(o.q, V(0, o.r * 1.4f, 0)), rndDir() * .5f + V(0, .5f, 0), .25f, .04f, C(1, .7f, .3f), true, 0, -1); break;
        case K_SKULL: putInst(M_SKULL, o.R, V(o.r, o.r, o.r), o.p, C(1, 1, 1), 0, 0, 0, ph, V(o.r, o.r, o.r)); break;
        default: { float mat = o.kind == K_STONE ? 1 : o.kind == K_RUST ? 2 : o.kind == K_BONE ? 3 : o.kind == K_VOLATILE ? 4 : 5; putInst(M_CUBE, o.R, o.he, o.p, C(1, 1, 1), mat, o.fuse > 0 ? 1.0f : 0, fl, ph, o.he);
            if (o.kind == K_SOUL && F.lights.size() < 8) { Light L = { o.p, 3.2f, V(.2f, .9f, .45f) }; F.lights.push_back(L); } if (o.kind == K_VOLATILE && o.fuse > 0 && F.lights.size() < 8) { Light L = { o.p, 4, V(1.5f, .2f, .05f) }; F.lights.push_back(L); } }
        }
        // blob shadow on the altar floor, a little of 2001 in it
        if (o.invM > 0 && o.p.y > 0 && o.p.y < 12 && fabsf(o.p.x) < ALTAR && fabsf(o.p.z) < ALTAR) { float s = tmax(o.he.x, o.he.z) * 1.25f, a = .55f * (1 - o.p.y / 12); flatQuad(V(o.p.x, .015f, o.p.z), s, s, C(0, 0, 0, a)); }
    }
    // the altar's underside, chains into the fire, rocks drifting, spikes along the rim
    putInst(M_SHARD, rotY(.3f), V(ALTAR * 1.42f, 11, ALTAR * 1.42f), V(0, -2.9f, 0), C(1, 1, 1), 0, 0, 0, 0, V(1, 1, 1));
    for (int c = 0; c < 4; c++) { float sx = (c & 1) ? 1.f : -1.f, sz = (c & 2) ? 1.f : -1.f; vec3 base = V(sx * (ALTAR + .1f), -2.6f, sz * (ALTAR + .1f)); vec3 out = norm(V(sx, 0, sz)); for (int k = 0; k < 16; k++) { float d = k * .62f; vec3 p = base + out * (d * .5f + d * d * .04f) - V(0, d, 0) + V(sinf(t * .7f + c) * d * .02f, 0, 0); putInst(M_LINK, rotY(k * PI / 2 + c), V(.4f, .38f, .4f), p, C(1, 1, 1), 0, 0, 0, 0, V(1, 1, 1)); } }
    for (int i = 0; i < 14; i++) { float a = i * 2.39996f, r = 26 + (i % 5) * 4.5f, y = -4 + (i % 7) * 1.6f + sinf(t * .3f + i) * .6f; m3 R_ = qmat(qnorm(Q(sinf(i * 1.3f + t * .05f), cosf(i * 2.1f), sinf(i * .7f), 1.5f))); float s = 1.2f + (i % 4) * .8f; putInst(M_ROCK, R_, V(s, s, s), V(cosf(a + t * .01f) * r, y, sinf(a + t * .01f) * r), C(1, 1, 1), 0, 0, 0, 0, V(s, s, s)); }
    for (int s = 0; s < 4; s++) for (int k = 0; k < 8; k++) { float u = (k + .5f) / 8 * 2 - 1; vec3 n = s == 0 ? V(1, 0, 0) : s == 1 ? V(-1, 0, 0) : s == 2 ? V(0, 0, 1) : V(0, 0, -1); vec3 tg = V(n.z, 0, -n.x); vec3 p = n * (ALTAR + .02f) + tg * (u * (ALTAR - .9f)) + V(0, -.45f, 0); vec3 up = norm(n + V(0, .35f, 0)); vec3 x = norm(cross(up, tg)); m3 R_; R_.c[0] = x; R_.c[1] = up; R_.c[2] = cross(x, up); putInst(M_SPIKE, R_, V(.35f, .9f, .35f), p, C(1, 1, 1), 0, 0, 0, 0, V(1, 1, 1)); }
}

static void drawParticles(float dt, float t, bool emit, int theme) {
    const Theme& TH = THEMES[theme % NTHEME]; Col hi = C(TH.abyssHi[0], TH.abyssHi[1], TH.abyssHi[2]);
    if (emit) {
        vec3 around = g_cam + g_cf * 6;
        switch (TH.weather) {
        case WX_EMBERS:
            for (int k = 0; k < 2; k++) { if (rnd() < .6f) { float a = rnd(0, 2 * PI), r = rnd(2, 22); part(V(cosf(a) * r, -14, sinf(a) * r), V(rnd(-.3f, .3f), rnd(1.5f, 3.5f), rnd(-.3f, .3f)), rnd(4, 7), rnd(.04f, .09f), C(1, rnd(.3f, .6f), .1f), true, 0, -.2f, .05f); } }
            if (rnd() < .3f) part(g_cam + g_cf * rnd(3, 14) + V(rnd(-8, 8), rnd(3, 7), rnd(-8, 8)), V(rnd(-.2f, .2f), -.5f, rnd(-.2f, .2f)), 8, .03f, C(.5f, .45f, .45f, .5f), false, 2, 0, .1f); break;
        case WX_SNOW:   // slow flakes that drift with a wind that turns
            for (int k = 0; k < 4; k++) { vec3 w = V(sinf(t * .13f) * 1.2f, 0, cosf(t * .09f) * .8f); part(around + V(rnd(-16, 16), rnd(6, 11), rnd(-16, 16)), w + V(rnd(-.3f, .3f), rnd(-1.4f, -.8f), rnd(-.3f, .3f)), 10, rnd(.025f, .05f), C(.85f, .9f, 1, .8f), false, 2, 0, .02f); } break;
        case WX_SPORES:   // drifting green motes rising out of the pit, and a few hanging in the air
            for (int k = 0; k < 2; k++) { if (rnd() < .5f) { float a = rnd(0, 2 * PI), r = rnd(2, 22); part(V(cosf(a) * r, -12, sinf(a) * r), V(rnd(-.4f, .4f), rnd(.8f, 1.8f), rnd(-.4f, .4f)), rnd(6, 10), rnd(.05f, .11f), C(.55f, 1, .2f, .8f), true, 0, -.05f, .2f); } }
            if (rnd() < .4f) part(around + V(rnd(-10, 10), rnd(-1, 6), rnd(-10, 10)), V(rnd(-.15f, .15f), rnd(-.05f, .15f), rnd(-.15f, .15f)), 7, rnd(.03f, .06f), C(.7f, .85f, .3f, .6f), false, 2, 0, .3f); break;
        case WX_MOTES:   // violet sparks falling *up* into the dark
            for (int k = 0; k < 2; k++) if (rnd() < .5f) part(around + V(rnd(-14, 14), rnd(-6, 2), rnd(-14, 14)), V(0, rnd(.3f, .9f), 0), rnd(5, 9), rnd(.03f, .07f), fade(hi, .9f), true, 0, -.15f, .1f);
            break;
        case WX_RAIN:   // streaks of hard slanted rain around the camera
            for (int k = 0; k < 10; k++) part(around + V(rnd(-12, 12), rnd(5, 9), rnd(-12, 12)), V(1.8f, -16, .6f), .9f, .012f, C(.6f, .68f, .8f, .55f), false, 1, 0, 0); break;
        }
    }
    for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; }
        p.v = p.v * (1 / (1 + p.drag * dt)); p.v.y -= p.grav * dt; vec3 op = p.p; p.p += p.v * dt; p.size += p.grow * dt; float k = p.life / p.max;
        if (p.shape == 1) streak(p.p, op - p.v * .02f, p.size, fade(p.c, k)); else quad(p.p, p.size, fade(p.c, p.add ? k : tmin(1.0f, k * 2)), p.add, p.shape == 3 ? 3 : p.shape == 2 ? 2 : 0); i++; }
    for (size_t i = 0; i < booms.size();) { Boom& b = booms[i]; b.age += dt; if (b.age > .6f) { booms[i] = booms.back(); booms.pop_back(); continue; } if (F.lights.size() < 8) { Light L = { b.p, b.r * 3.5f, V(3, 1.3f, .4f) * (1 - b.age / .6f) }; F.lights.push_back(L); } i++; }
    (void)t;
}

static void trajectory(Game& g, const Aim& a, Col c, float t) {   // dotted arc of where a throw would go
    vec3 p = a.o + a.d * .8f, v = a.d * (14 + 28 * a.pow); float dt = .035f; int n = 0;
    for (int i = 0; i < 90; i++) { vec3 q = p + v * dt; v.y -= 9.81f * dt; bool hit = false; for (size_t k = 0; k < g.ph.b.size() && !hit; k++) { const Body& o = g.ph.b[k]; if (!o.alive || isShot(o.kind)) continue; vec3 l = mulT(o.R, q - o.p); if (fabsf(l.x) < o.he.x + .3f && fabsf(l.y) < o.he.y + .3f && fabsf(l.z) < o.he.z + .3f) hit = true; }
        p = q; if (i > 1 && (i + (int)(t * 20)) % 3 == 0) quad(p, .05f + .03f * (i < 10 ? i / 10.f : 1), fade(c, .9f), true, 0); n++; if (hit) { quad(p, .55f, c, true, 3); quad(p, .18f, c, true, 0); break; } if (p.y < -6) break; }
}

static void camera(float dt, bool control) {
    static POINT last; static bool was = false;
    if (control) { if (g_mb[1]) { if (!was) last = g_cursor; was = true; camYaw += (g_cursor.x - last.x) * .006f * cfg.sens; camPitch = clampf(camPitch + (g_cursor.y - last.y) * .004f * cfg.sens, .08f, 1.25f); last = g_cursor; } else was = false;
        float k = dt * 1.6f; if (g_key['A'] || g_key[VK_LEFT]) camYaw -= k; if (g_key['D'] || g_key[VK_RIGHT]) camYaw += k; if (g_key['W'] || g_key[VK_UP]) camPitch = clampf(camPitch + k * .6f, .08f, 1.25f); if (g_key['S'] || g_key[VK_DOWN]) camPitch = clampf(camPitch - k * .6f, .08f, 1.25f);
        if (g_wheel) camDist = clampf(camDist - g_wheel * 1.2f, 9, 28); }
}
static void buildView(vec3 target, float t) {
    vec3 cam = target + V(sinf(camYaw) * cosf(camPitch), sinf(camPitch), cosf(camYaw) * cosf(camPitch)) * camDist; if (g_shake > 0) cam = cam + V(sinf(t * 71), sinf(t * 83), sinf(t * 67)) * (.12f * g_shake);
    vec3 f = norm(target - cam), r = norm(cross(f, V(0, 1, 0))), u = cross(r, f); g_cam = cam; g_cf = f; g_cr = r; g_cu = u; g_ty = tanf(31 * PI / 180); g_tx = g_ty * R.W / R.H;
    F.view.cam = cam; F.view.f = f; F.view.r = r; F.view.u = u; F.view.tx = g_tx; F.view.ty = g_ty; F.view.zn = .1f; F.view.zf = 300; F.moon = norm(V(-.45f, .42f, -.78f));
}

// ------------------------------------------------------------------ menu
static int g_forceTheme = -1;   // --theme N, for screenshots
static void newSolo() { G.themePick = g_forceTheme; G.startSolo(1, cfg.name[0] ? cfg.name : "sinner"); g_menu = false; g_black = 1; }
static void newVersus() { G.botSkill = cfg.skill; G.themePick = cfg.arena; G.startVersus((u32)GetTickCount() * 2654435761u, cfg.humans, cfg.bots, cfg.name[0] ? cfg.name : "sinner", false); g_menu = false; g_black = 1; }
static void newHost() { G.botSkill = cfg.skill; G.themePick = cfg.arena; G.startVersus((u32)GetTickCount() * 2654435761u, 1, cfg.bots, cfg.name[0] ? cfg.name : "sinner", true); if (G.active) { g_menu = false; g_black = 1; } }
static void updateMenu(float dt) {
    (void)dt; enum { RESUME, SOLO, VERSUS, HOST, JOIN, OPTIONS, RESTART, LEAVE, QUIT }; Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 400 ? 2 : 1; float W = (float)R.W, H = (float)R.H, x = floorf(W * .08f), y; POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale }; static POINT lastC; bool moved = c.x != lastC.x || c.y != lastC.y; lastC = c;
    u.rect(0, 0, W, H, C(0, 0, 0, G.active ? .55f : .25f)); float pulse = .5f + .5f * sinf(g_menuT * 2.2f);
    u.grad(x, floorf(H * .1f), "GRAP", mixc(C(1, .55f, .3f), C(1, .85f, .6f), pulse), C(.45f, .02f, .02f), 10 * k / 2 + 3); { const Theme& T = THEMES[(G.active ? G.theme : Demo.theme) % NTHEME]; u.text(x + 2, floorf(H * .1f) + (10 * k / 2 + 3) * 8 + 4, T.motto, fade(BONE, .8f), k); } y = floorf(H * .42f);
    char it[14][96]; int id[14], n = 0; auto add = [&](int i, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(it[n], 96, f, a); va_end(a); id[n++] = i; }; static const char* SK[3] = { "dull", "wary", "cruel" }; const char* cur = ((int)(g_menuT * 2) & 1) ? "_" : " ";
    if (g_page == 0) { if (G.active) add(RESUME, "return to the altar"); if (!G.active || G.role != R_CLIENT) add(SOLO, "the rites (alone)"); add(VERSUS, "versus at this pc (%d + %d bot%s)", cfg.humans, cfg.bots, cfg.bots == 1 ? "" : "s"); add(HOST, "host an online rite"); add(JOIN, "join  %s%s", cfg.ip, g_edit == JOIN ? cur : ""); if (G.active && G.role != R_CLIENT) add(RESTART, G.mode == MODE_SOLO ? "restart this rite" : "new arena"); add(OPTIONS, "settings"); if (G.active) add(LEAVE, "abandon"); add(QUIT, "quit"); }
    else { add(100, "name            %s%s", cfg.name, g_edit == 100 ? cur : ""); add(101, "players here    < %d >", cfg.humans); add(102, "bots            < %d >", cfg.bots); add(103, "bot cruelty     < %s >", SK[cfg.skill]); add(104, "volume          < %d >", cfg.volume); add(105, "drone           < %d >", cfg.music);
        add(106, "lines           < %d >", cfg.lines); add(107, "ghost trails    < %s >", cfg.trails ? "on" : "off"); add(108, "fullscreen      < %s >", cfg.fullscreen ? "yes" : "no"); add(109, "vsync           < %s >", cfg.vsync ? "on" : "off"); add(110, "camera speed    < %.1f >", cfg.sens); add(112, "versus arena    < %s >", cfg.arena < 0 ? "any" : THEMES[cfg.arena].name); add(111, "done"); }
    if (g_sel >= n) g_sel = 0; int go = 0, lr = 0; float lh = 12.0f * k;
    for (int i = 0; i < n; i++) if (c.x >= x - 8 && c.x < x + 240 * k && c.y >= y + i * lh - 3 && c.y < y + i * lh + lh - 3) { if (moved && g_edit < 0 && g_sel != i) { g_sel = i; A.ui(S_UI, .1f); } if (g_mbHit[0]) { g_sel = i; if (g_edit >= 0) g_edit = -1; go = 1; if (g_page == 1 && id[i] > 100 && id[i] != 111) { go = 0; lr = c.x < x + 17 * 6 * k ? -1 : 1; } } if (g_mbHit[1] && g_page == 1) lr = -1; }
    if (g_edit >= 0) {
        char* t = g_edit == JOIN ? cfg.ip : cfg.name; size_t mx = g_edit == JOIN ? 40 : 15; for (int i = 0; i < g_typedN; i++) { size_t l = strlen(t); if (l < mx && (g_edit == 100 || g_typed[i] != ' ')) { t[l] = g_typed[i]; t[l + 1] = 0; } } if (g_hit[VK_BACK] && t[0]) t[strlen(t) - 1] = 0;
        if (g_hit['V'] && g_key[VK_CONTROL] && OpenClipboard(g_wnd)) { HANDLE h = GetClipboardData(CF_TEXT); const char* s = h ? (const char*)GlobalLock(h) : 0; if (s) { size_t l = 0; for (; s[l] && l < mx && s[l] > 32 && s[l] < 127; l++) t[l] = s[l]; t[l] = 0; GlobalUnlock(h); } CloseClipboard(); }
        if (g_hit[VK_ESCAPE]) g_edit = -1; else if (g_hit[VK_RETURN]) { bool j = g_edit == JOIN; g_edit = -1; saveCfg(); if (j) { G.startJoin(cfg.ip, cfg.name[0] ? cfg.name : "sinner"); } }
    } else {
        if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_UI, .1f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_UI, .1f); } if (g_hit[VK_LEFT] || g_hit['A']) lr = -1; if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) go = 1;
        if (g_hit[VK_ESCAPE]) { if (g_page) { g_page = 0; g_sel = 0; saveCfg(); } else if (G.active) g_menu = false; else if (G.connecting) G.leave(); } int s = id[g_sel]; if (go || lr) A.ui(S_UI, .2f, 1.5f);
        if (go) { if (s == RESUME) g_menu = false; if (s == SOLO) newSolo(); if (s == VERSUS) newVersus(); if (s == HOST) newHost(); if (s == JOIN || s == 100) { g_edit = s; g_typedN = 0; } if (s == OPTIONS) { g_page = 1; g_sel = 0; } if (s == RESTART) { if (G.mode == MODE_SOLO) G.retryRite(); else G.rematch(); g_menu = false; } if (s == LEAVE) { G.leave(); g_sel = 0; } if (s == QUIT) g_quit = true; if (s == 111) { g_page = 0; g_sel = 0; saveCfg(); } if (s > 100 && s != 111) lr = 1; }
        if (lr) { if (s == 101) cfg.humans = (int)clampf((float)cfg.humans + lr, 1, 4); if (s == 102) cfg.bots = (int)clampf((float)cfg.bots + lr, 0, 3); if (s == 103) cfg.skill = (cfg.skill + lr + 3) % 3; if (s == 104) cfg.volume = (int)clampf(cfg.volume + lr * 5.0f, 0, 100); if (s == 105) cfg.music = (int)clampf(cfg.music + lr * 10.0f, 0, 100);
            if (s == 106) { static const int L[3] = { 240, 336, 448 }; int i = cfg.lines == 240 ? 0 : cfg.lines == 336 ? 1 : 2; cfg.lines = L[(i + lr + 3) % 3]; R.targetLines = cfg.lines; R.dirty = true; } if (s == 107) cfg.trails ^= 1; if (s == 108) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 109) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } if (s == 110) cfg.sens = clampf(cfg.sens + lr * .1f, .2f, 4); if (s == 112) cfg.arena = (cfg.arena + 1 + lr + NTHEME + 1) % (NTHEME + 1) - 1; }
    }
    A.volume = cfg.volume / 100.0f; A.music = cfg.music / 100.0f; if (g_sel >= n) g_sel = 0;
    for (int i = 0; i < n; i++) { bool on = i == g_sel; if (on) { u.rect(x - 10 * k, y + i * lh + 1, 4.0f * k, 5.0f * k, BLOOD); u.rect(x - 4, y + i * lh - 2, 230.0f * k, lh - 1, C(.5f, .02f, .02f, .35f)); } u.text(x, y + i * lh, it[i], on ? BONE : ASH, k); }
    if (g_page == 0) { float yy = H - 34 * k; u.text(x, yy, "hold left to wind up, let go to throw. right-drag or a d w s to circle, wheel to zoom", fade(ASH, .9f), k); u.text(x, yy + 10 * k, "1 2 3 or q e: iron, hellfire, skull volley.  tab scores  f11 window  f12 picture", fade(ASH, .9f), k); }
    if (G.statusT > 0) u.text(x, y + n * lh + 10 * k, G.status, GOLD, k);
}

static void hud(Game& g, float dt) {
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 400 ? 2 : 1; float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2);
    // popups
    for (size_t i = 0; i < pops.size();) { Pop& p = pops[i]; p.age += dt; if (p.age > 1.6f) { pops[i] = pops.back(); pops.pop_back(); continue; } float x, y; if (toScreen(p.p + V(0, p.age * 1.2f, 0), x, y)) u.textf(x, y, fade(p.c, tmin(1.0f, (1.6f - p.age) * 2)), p.k == K_EFFIGY ? 2 * k : k, 1, "%s", p.t); i++; }
    if (g.mode == MODE_SOLO) {
        Player& p = g.pl[0]; u.textf(10.0f * k, 8.0f * k, BONE, 2 * k, 0, "rite %d", g.rite); u.textf(10.0f * k, 28.0f * k, GOLD, k, 0, "%d", p.score);
        u.textf(10.0f * k, 40.0f * k, ASH, k, 0, "effigies"); for (int i = 0; i < g.effLeft && i < 30; i++) u.rect(10.0f * k + 54 * k + i * 5 * k, 40.0f * k, 3.0f * k, 7.0f * k, BONE);
        u.textf(10.0f * k, 51.0f * k, ASH, k, 0, "throws"); for (int i = 0; i < p.throwsLeft && i < 30; i++) u.rect(10.0f * k + 54 * k + i * 5 * k, 51.0f * k, 3.0f * k, 7.0f * k, BLOOD);
    } else {
        float y = 8.0f * k; int o[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (g.pl[i].used) o[n++] = i;
        if (g_key[VK_TAB] || g.phase == PH_OVER) for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (g.pl[o[j]].score > g.pl[o[i]].score) { int t = o[i]; o[i] = o[j]; o[j] = t; }
        for (int i = 0; i < n; i++) { const Player& p = g.pl[o[i]]; bool t = o[i] == g.turn && g.phase != PH_OVER; Col c = PCOL[o[i] & 7]; if (t) u.rect(6.0f * k, y - 2, 196.0f * k, 10.0f * k, C(.4f, .02f, .02f, .5f)); u.textf(10.0f * k, y, t ? BONE : fade(c, .9f), k, 0, "%s%s", p.name, p.bot ? " (bot)" : (g.role != R_LOCAL && o[i] == g.me) ? " (you)" : "");
            u.textf(160.0f * k, y, GOLD, k, 2, "%d", p.score); for (int q = 0; q < p.throwsLeft && q < 12; q++) u.rect(165.0f * k + q * 3 * k, y + 1, 2.0f * (float)k, 5.0f * (float)k, fade(BLOOD, .9f)); y += 11.0f * k; }
    }
    // whose turn
    const Player& cp = g.pl[g.turn]; bool mine = g.myTurn();
    if (g.phase == PH_AIM && g.active && !(g.role == R_CLIENT && g.me < 0)) { if (mine) { if (g.mode == MODE_VERSUS) u.textf(cx, 8.0f * k, PCOL[g.turn & 7], k, 1, g.role == R_LOCAL && cfg.humans > 1 ? "%s, your throw" : "your throw", cp.name); } else u.textf(cx, 8.0f * k, fade(BONE, .8f), k, 1, "%s takes aim...", cp.name); }
    if (g.role == R_HOST && g.phase == PH_AIM && !mine && !cp.bot) u.textf(cx, 18.0f * k, fade(ASH, .7f), k, 1, "%.0f", tmax(0.0f, 45 - g.turnTimer));
    // ammo
    if (mine || (g.mode == MODE_SOLO && g.phase != PH_OVER)) { const Player& p = g.role == R_CLIENT ? g.pl[g.me] : cp; float bw = 92.0f * k, x0 = cx - bw * 1.5f, y0 = H - 26.0f * k;
        for (int a = 0; a < A_COUNT; a++) { bool on = a == g_ammo; int cnt = p.ammo[a]; float x = x0 + a * bw; u.rect(x + 2, y0 - 3, bw - 4, 20.0f * k, C(on ? .45f : .1f, .02f, .02f, on ? .75f : .45f)); u.textf(x + bw / 2, y0, cnt > 0 ? (on ? BONE : ASH) : fade(ASH, .35f), k, 1, "%d %s", a + 1, AMMO[a].name); u.textf(x + bw / 2, y0 + 9 * k, cnt > 0 ? GOLD : fade(ASH, .35f), k, 1, a == A_BALL ? "--" : "x%d", cnt); }
        if (g_charge >= 0) { float pw = g_aim.pow, bw2 = 160.0f * k; u.rect(cx - bw2 / 2 - 2, y0 - 16 * k, bw2 + 4, 8.0f * k, C(0, 0, 0, .6f)); u.rect(cx - bw2 / 2, y0 - 15 * k, bw2 * pw, 6.0f * k, mixc(C(.6f, .05f, .02f), C(1, .8f, .3f), pw)); } }
    // banner
    if (g.bannerT > 0) { float a = tmin(1.0f, g.bannerT * 2) * tmin(1.0f, (3.2f - g.bannerT) * 6); int bk = 3 * k / 2 + 1; static const Col T1[4] = { { 1, .85f, .6f, 1 }, { 1, .95f, .6f, 1 }, { 1, .5f, .25f, 1 }, { .7f, .6f, .6f, 1 } }, T2[4] = { { .6f, .05f, .02f, 1 }, { .9f, .4f, .05f, 1 }, { .55f, 0, 0, 1 }, { .25f, .2f, .2f, 1 } };
        char up[48]; size_t L = strlen(g.banner); for (size_t i = 0; i <= L; i++) up[i] = (char)toupper((u8)g.banner[i]); float wpx = (float)Ui::width(up, bk); float s = 1 + (1 - tmin(1.0f, (3.2f - g.bannerT) * 4)) * .3f; (void)s;
        if (a > .02f) u.grad(cx - wpx / 2, floorf(H * .24f), up, fade(T1[g.bannerCol & 3], a), fade(T2[g.bannerCol & 3], a), bk); }
    if (g.phase == PH_OVER) { const char* m = g.mode == MODE_SOLO ? "r: try the rite again    esc: menu" : g.role == R_CLIENT ? "waiting for the host" : "space: another arena    esc: menu"; u.textf(cx, H * .62f, fade(BONE, .6f + .4f * sinf(g_menuT * 4)), k, 1, "%s", m); }
    if (g.role == R_CLIENT && g.connecting) u.textf(cx, H * .5f, BONE, k, 1, "%s", g.status); else if (g.statusT > 0) u.textf(cx, H - 48.0f * k, fade(GOLD, tmin(1.0f, g.statusT)), k, 1, "%s", g.status);
}
static void cursorDraw() { Ui u = { &F.ui, R.W, R.H }; float x = floorf((float)g_cursor.x / R.scale), y = floorf((float)g_cursor.y / R.scale); Col c = g_charge >= 0 ? GOLD : BONE; u.rect(x - 5, y, 4, 1, c); u.rect(x + 2, y, 4, 1, c); u.rect(x, y - 5, 1, 4, c); u.rect(x, y + 2, 1, 4, c); u.rect(x, y, 1, 1, BLOOD); }

// ------------------------------------------------------------------ self test (no window, no GPU)
static int selfTest() {
    int bad = 0; auto ck = [&](bool ok, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, 300, f, a); va_end(a); LOG("%s  %s", ok ? "pass" : "FAIL", b); if (!ok) bad++; };
    const int HZ = (int)(1 / STEP + .5f);
    { Phys p; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); int b = p.add(Phys::makeBox(V(0, 3.25f, 0), V(.25f, .25f, .25f), qident(), 10)); float pen = 0, top = 0; bool hitGround = false;
        for (int s = 0; s < HZ * 3; s++) { p.step(STEP); pen = tmax(pen, p.maxDepth); if (p.b[b].p.y < .3f) hitGround = true; if (hitGround) top = tmax(top, p.b[b].p.y - .25f); }
        ck(pen < .02f && top < .25f && fabsf(p.b[b].p.y - .25f) < .01f, "a block dropped from 3 m lands without sinking in or springing back (deepest %.4f m, rebound %.3f m, rests at %.3f)", pen, top, p.b[b].p.y); }
    { Phys p; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); int b = p.add(Phys::makeBox(V(0, .55f, 0), V(.5f, .25f, .25f), qaxis(V(0, 0, 1), .62f), 10)); for (int s = 0; s < HZ * 4; s++) p.step(STEP);
        vec3 up = p.b[b].R.c[1]; ck(fabsf(fabsf(up.y) - 1) < .02f || fabsf(up.y) < .02f, "a block let go on its corner falls flat instead of freezing tilted (up.y %.3f, y %.3f)", up.y, p.b[b].p.y); }
    { Phys p; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); int w = p.add(Phys::makeBox(V(0, 1, 0), V(.1f, 1, 1), qident(), 0)); Body s = Phys::makeBox(V(-4, 1, 0), V(.2f, .2f, .2f), qaxis(norm(V(1, 1, 0)), .7f), 10); s.v = V(40, 0, 0); s.w = V(0, 0, 25); int b = p.add(s); (void)w;
        for (int k = 0; k < HZ; k++) p.step(STEP); ck(p.b[b].p.x < -.1f, "a spinning block at 40 m/s does not pass through a thin wall (x %.2f)", p.b[b].p.x); }
    { Phys p; p.sleepAfter = 99; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); for (int i = 0; i < 12; i++) p.add(Phys::makeBox(V(0, .25f + i * .5f + i * .002f, 0), V(.25f, .25f, .25f), qident(), 10));
        for (int s = 0; s < HZ * 10; s++) p.step(STEP); vec3 top = p.b[12].p; ck(len(V(top.x, 0, top.z)) < .03f && top.y > 5.7f, "12 cubes stacked hold for 10 s without being allowed to sleep (top at %.3f %.3f %.3f)", top.x, top.y, top.z); }
    { Phys p; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); for (int i = 0; i < 12; i++) p.add(Phys::makeBox(V(0, .25f + i * .5f + i * .002f, 0), V(.25f, .25f, .25f), qident(), 10)); for (int s = 0; s < HZ * 6; s++) p.step(STEP);
        bool sl = true; for (size_t i = 1; i < p.b.size(); i++) if (!p.b[i].asleep) sl = false; vec3 top = p.b[12].p; ck(fabsf(top.x) < .03f && fabsf(top.z) < .03f && fabsf(top.y - 5.75f) < .06f && sl, "12 cubes stacked stay up and fall asleep (top at %.3f %.3f %.3f)", top.x, top.y, top.z); }
    { Phys p; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); for (int i = 0; i < 8; i++) for (int s = -1; s <= 1; s += 2) { vec3 c = i % 2 ? V(s * .5f, .25f + i * .5f, 0) : V(0, .25f + i * .5f, s * .5f); vec3 he = i % 2 ? V(.25f, .25f, .75f) : V(.75f, .25f, .25f); p.add(Phys::makeBox(c, he, qident(), 10)); }
        for (int s = 0; s < HZ * 5; s++) p.step(STEP); float mv = 0; for (int i = 1; i < 17; i++) { vec3 he = (i - 1) / 2 % 2 ? V(.25f, .25f, .75f) : V(.75f, .25f, .25f); (void)he; } vec3 top = p.b[16].p; ck(top.y > 3.6f && fabsf(top.x) < .6f, "an awake 8-level log tower holds its shape (top y %.2f)", top.y); (void)mv; }
    { Phys p; p.add(Phys::makeBox(V(0, -1, 0), V(8, 1, 8), qident(), 0)); int b = p.add(Phys::makeBox(V(0, .25f, 0), V(.25f, .25f, .25f), qident(), 10)); Body s = Phys::makeSphere(V(-8, .3f, 0), .3f, 12); s.v = V(45, 0, 0); p.add(s); for (int k = 0; k < HZ; k++) p.step(STEP); ck(p.b[b].p.x > .5f, "a 45 m/s ball does not tunnel through a block (block x %.2f, ball x %.2f)", p.b[b].p.x, p.b[2].p.x); }
    { Game g; g.startSolo(1, "t"); int n = (int)g.ph.b.size(); vec3 p0[400]; for (int i = 0; i < n && i < 400; i++) p0[i] = g.ph.b[i].p; for (int i = 0; i < 360; i++) g.update(1 / 60.0f, 0, false); float mv = 0; for (int i = 0; i < n && i < 400; i++) mv = tmax(mv, len(g.ph.b[i].p - p0[i])); ck(mv < .001f, "rite 1 stands perfectly still until touched (%d bodies, moved %.4f)", n, mv);
        int eff0 = g.effLeft; int bi = -1; for (int i = 0; i < n; i++) if (g.ph.b[i].kind == K_EFFIGY) bi = i; vec3 t = g.ph.b[bi].p - V(0, .3f, 0), from = V(0, 5, 14), vel; Game::solveLaunch(from + norm(t - from) * .8f, t, 30, vel, false); g.doThrow(0, A_BALL, from, vel); for (int i = 0; i < 60 * 10 && g.phase == PH_FLIGHT; i++) g.update(1 / 60.0f, 0, false);
        ck(g.effLeft < eff0 && g.pl[0].score > 0, "a ball at the spire kills its effigy (%d -> %d effigies, score %d)", eff0, g.effLeft, g.pl[0].score); }
    { Game g; g.autoplay = true; g.botSkill = 2; g.startSolo(1, "t"); int done = 0, fails = 0, throws = 0; float deep = 0; for (int f = 0; f < 60 * 60 * 6 && g.rite <= 8; f++) { int r = g.rite; int ph = g.phase; g.update(1 / 60.0f, 0, false); deep = tmax(deep, g.ph.maxDepth); if (ph == PH_AIM && g.phase == PH_FLIGHT) throws++; if (g.rite > r) done++; if (g.phase == PH_OVER) { fails++; g.retryRite(); } }
        bool sane = true; for (size_t i = 0; i < g.ph.b.size(); i++) { const Body& o = g.ph.b[i]; if (!(fabsf(o.p.x) < 1000 && fabsf(o.p.y) < 1000)) sane = false; } ck(done >= 3 && sane, "a cruel bot works through the rites: %d complete, %d failed, %d throws, score %d", done, fails, throws, g.pl[0].score);
        ck(deep < .08f, "nothing sinks into anything during all that (deepest overlap %.3f m)", deep); }
    { Game g; g.botSkill = 1; g.startVersus(4242, 0, 3, "t", false); int f = 0; for (; f < 60 * 60 * 8 && g.phase != PH_OVER; f++) g.update(1 / 60.0f, 0, false); int tot = 0; for (int i = 0; i < MAXP; i++) if (g.pl[i].used) tot += g.pl[i].score; ck(g.phase == PH_OVER && tot > 0, "three bots play a versus arena to the end in %.0f s: total score %d, banner '%s'", f / 60.0f, tot, g.banner); }
    {   // host and client in one process, talking over real loopback UDP
        static Game Hs, Cl; Hs.botSkill = 2; Hs.startVersus(777, 1, 1, "host", true); Cl.startJoin("127.0.0.1", "client"); auto tick = [&](int n) { for (int i = 0; i < n; i++) { Hs.update(1 / 60.0f, 0, false); Cl.update(1 / 60.0f, 0, false); Sleep(1); } };
        tick(240); int known = 0; for (size_t i = 0; i < Cl.known.size(); i++) known += Cl.known[i]; ck(Hs.pl[2].used && !strcmp(Hs.pl[2].name, "client") && Cl.me == 2 && Cl.active && known == (int)Hs.ph.b.size() && !strcmp(Cl.pl[0].name, "host"), "client joined as player %d and knows all %d of %d bodies", Cl.me, known, (int)Hs.ph.b.size());
        // host throws, both should agree where everything ends up
        Aim a; a.aiming = true; a.o = V(0, 5, 14); vec3 tg = V(0, 1, 0), vel; Game::solveLaunch(a.o + norm(tg - a.o) * .8f, tg, 30, vel, false); a.d = norm(vel); a.pow = (len(vel) - 14) / 28; a.ammo = A_BOMB; Hs.turn = 0; Hs.phase = PH_AIM; Hs.update(1 / 60.0f, &a, true); for (int i = 0; i < 900 && Hs.phase != PH_AIM; i++) tick(1); tick(30);
        float worst = 0; int moved = 0; for (size_t i = 0; i < Hs.ph.b.size() && i < Cl.ph.b.size(); i++) { if (!Hs.ph.b[i].alive) continue; if (!Cl.ph.b[i].alive) { worst = 99; continue; } worst = tmax(worst, len(Hs.ph.b[i].p - Cl.ph.b[i].p)); } for (int i = 0; i < MAXP; i++) moved += Hs.pl[i].score;
        ck(worst < .08f && moved > 0, "after a hellfire throw the client sees every body where the host has it (worst %.3f m, points %d, client shows %d)", worst, moved, Cl.pl[0].score);
        // the client's own throw
        for (int i = 0; i < 2000 && !(Hs.turn == 2 && Hs.phase == PH_AIM); i++) tick(1); int before = Hs.pl[2].throwsLeft; a.ammo = A_BALL; for (int i = 0; i < 30; i++) { Cl.update(1 / 60.0f, &a, i == 10); Hs.update(1 / 60.0f, 0, false); Sleep(1); } tick(30);
        ck(Hs.pl[2].throwsLeft == before - 1 && Cl.pl[2].throwsLeft == before - 1, "the client's throw reaches the host (%d -> %d)", before, Hs.pl[2].throwsLeft);
        sockaddr_in to; resolveHost("127.0.0.1", to); static Socket junk; junk.start(0); for (int i = 0; i < 20000; i++) { Msg m; m.w32(NET_MAGIC); m.w8(i % 5 == 0 ? P_HELLO : P_DATA); int n = rnd32(g_rng) % 300; for (int k = 0; k < n; k++) m.w8(rnd32(g_rng)); junk.send(to, m); if (i % 200 == 0) tick(1); } tick(120);
        ck(Hs.active && Cl.active, "host survives 20000 junk packets and keeps the client"); Cl.leave(); tick(10); ck(!Hs.pl[2].used, "host notices the client leaving"); Hs.leave();
    }
    { InitializeCriticalSection(&A.cs); A.volume = .8f; A.music = 1; A.synth(); bool fin = true; for (int i = 0; i < S_COUNT; i++) { if (A.snd[i].empty()) fin = false; for (float x : A.snd[i]) if (!(fabsf(x) <= 1.001f)) fin = false; } static short b[Audio::N * 2]; double e = 0; for (int i = 0; i < 100; i++) { A.mixInto(b); for (int k = 0; k < Audio::N * 2; k++) e += (double)b[k] * b[k]; } e = sqrt(e / (100.0 * Audio::N * 2)); ck(fin && e > 50 && e < 12000, "sounds are finite, the drone hums at rms %.0f", e); }
    LOG(bad ? "SELFTEST: %d FAILED" : "SELFTEST: all passed", bad); return bad;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; int argc = __argc; char** argv = __argv; auto arg = [&](const char* n) { for (int i = 1; i < argc; i++) if (!strcmp(argv[i], n)) return i; return 0; }; auto val = [&](const char* n, const char* d) { int i = arg(n); return i && i + 1 < argc ? (const char*)argv[i + 1] : d; };
    char lp[MAX_PATH + 64]; const char* lg = val("--log", "grap.log"); if (strchr(lg, ':')) snprintf(lp, sizeof lp, "%s", lg); else snprintf(lp, sizeof lp, "%s%s", g_dir, lg); g_log = fopen(lp, "w"); g_quiet = arg("--quiet") != 0; WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); g_rng = (u32)GetTickCount() | 1;
    if (arg("--selftest")) { g_rng = 12345; int r = selfTest(); WSACleanup(); return r; }
    loadCfg(); if (arg("--windowed")) cfg.fullscreen = 0; int ww = 1280, wh = 720; sscanf(val("--size", "1280x720"), "%dx%d", &ww, &wh);
    typedef BOOL(WINAPI* DpiFn)(HANDLE); DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4); timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = 0; wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "grap"; RegisterClassExA(&wc); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "grap", "GRAP", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); ShowWindow(g_wnd, SW_SHOW); if (cfg.fullscreen) setFullscreen(true);
    R.init(g_wnd, hi, arg("--validate") != 0, cfg.vsync != 0, cfg.lines); if (!arg("--mute")) A.init(cfg.volume / 100.0f); else { A.ok = false; A.volume = 0; } A.music = cfg.music / 100.0f;
    int stage = arg("--stage") ? atoi(val("--stage", "0")) : -1; int maxFrames = atoi(val("--frames", "0")); const char* shot = val("--shot", 0); float fixedDt = (float)atof(val("--dt", "0"));
    if (arg("--theme")) { g_forceTheme = atoi(val("--theme", "0")) % NTHEME; cfg.arena = g_forceTheme; G.themePick = Demo.themePick = g_forceTheme; }
    Demo.autoplay = true; Demo.botSkill = 1; Demo.startVersus(31337, 0, 3, "", false);
    if (stage == 0) { newSolo(); camYaw = .5f; camPitch = .35f; camDist = 14; }
    if (stage == 1) { G.autoplay = true; G.botSkill = 2; G.themePick = g_forceTheme; G.startVersus(99, 0, 2, "", false); g_menu = false; camYaw = 2.2f; camPitch = .5f; camDist = 18; }
    if (stage == 2) { g_menu = true; }
    if (arg("--solo")) newSolo(); if (arg("--versus")) newVersus(); if (arg("--host")) newHost(); if (arg("--join")) G.startJoin(val("--join", "127.0.0.1"), cfg.name);
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); int frame = 0; double acc = 0; int accN = 0; bool wasActive = G.active;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = g_mbUp[0] = g_mbUp[1] = false; g_typedN = 0; g_wheel = 0; MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); }
        if (g_resized) { g_resized = false; R.dirty = true; } QueryPerformanceCounter(&t1); double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart; t0 = t1; acc += el; accN++; if (acc > .5) { g_fps = (float)(accN / acc); acc = 0; accN = 0; }
        float dt = fixedDt > 0 ? fixedDt : clampf((float)el, .0001f, .05f); g_menuT += dt;
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); } if (g_hit[VK_F3]) g_stats = !g_stats;
        if (!wasActive && G.active) { g_menu = false; g_page = 0; g_edit = -1; g_black = 1; } if (wasActive && !G.active) { g_menu = true; g_page = 0; g_sel = 0; } wasActive = G.active; if (!G.active) g_menu = true;
        bool play = G.active && !g_menu; if (play && g_hit[VK_ESCAPE]) { g_menu = true; play = false; g_page = 0; g_sel = 0; g_hit[VK_ESCAPE] = false; g_charge = -1; }
        keepPointer(g_wnd, play && stage < 0 && !maxFrames && !shot);   // test runs never take the mouse
        F.clear(); Game& g = G.active ? G : Demo; float t = g.now;
        // ---- controls
        if (play) { camera(dt, true); if (g_hit['1']) g_ammo = 0; if (g_hit['2']) g_ammo = 1; if (g_hit['3']) g_ammo = 2; if (g_hit['Q']) g_ammo = (g_ammo + 2) % 3; if (g_hit['E']) g_ammo = (g_ammo + 1) % 3;
            if (G.phase == PH_OVER) { if (g_hit['R'] && G.mode == MODE_SOLO) G.retryRite(); if (g_hit[VK_SPACE] && G.mode == MODE_VERSUS && G.role != R_CLIENT) G.rematch(); } }
        else { camYaw += dt * .05f; camPitch = damp(camPitch, .38f, 1, dt); camDist = damp(camDist, 19, 1, dt); }
        buildView(V(0, 1.4f, 0), g_menuT);
        bool fire = false; bool mine = play && G.myTurn(); const Player& me = G.role == R_CLIENT ? G.pl[tmax(0, G.me)] : G.pl[G.turn];
        if (mine && me.ammo[g_ammo] <= 0) g_ammo = 0;
        { float x = ((float)g_cursor.x / R.scale + .5f) / R.W * 2 - 1, y = ((float)g_cursor.y / R.scale + .5f) / R.H * 2 - 1; g_aim.d = norm(g_cf + g_cr * (x * g_tx) - g_cu * (y * g_ty)); g_aim.o = g_cam - g_cu * .5f; g_aim.ammo = g_ammo; g_aim.aiming = mine; }
        if (mine) { if (g_mbHit[0] && !g_mb[1]) g_charge = 0; if (g_charge >= 0) { g_charge += dt; float tt = g_charge / 1.1f; g_aim.pow = 1 - fabsf(1 - fmodf(tt, 2.0f)); if (g_mbHit[1]) g_charge = -1; else if (!g_mb[0]) { fire = true; g_charge = -1; } } else g_aim.pow = .45f; } else g_charge = -1;
        if (stage >= 0 && stage != 2) G.autoplay = true;
        bool frozen = G.active && g_menu && G.role == R_LOCAL; if (!frozen && G.active) G.update(dt, &g_aim, fire); else if (G.role == R_CLIENT || G.connecting) G.update(dt, 0, false); if (!G.active) { Demo.update(dt, 0, false); if (Demo.phase == PH_OVER && Demo.phaseT > 4) Demo.rematch(); }
        if (G.active && (G.turn != g_lastTurn || G.phase != g_lastPhase)) { g_lastTurn = G.turn; g_lastPhase = G.phase; }
        // ---- picture
        handleEvents(g, G.active); g_shake = tmax(0.0f, g_shake - dt * 2.5f); g_flash = tmax(0.0f, g_flash - dt * 3); g_trailK = tmax(0.0f, g_trailK - dt * 1.2f);
        const Theme& TH = THEMES[g.theme % NTHEME]; static float boltAge = 99; boltAge += dt; A.pitch = TH.drone;
        if (TH.lightning > 0) { g_lightT -= dt; if (g_lightT < 0) { g_lightT = rnd(9, 22) / TH.lightning; g_flash = tmax(g_flash, .9f); boltAge = 0; g_thunderT = rnd(.4f, 1.6f); } }
        if (g_thunderT > 0) { g_thunderT -= dt; if (g_thunderT <= 0) A.ui(S_THUNDER, .5f, rnd(.8f, 1.1f)); }
        float lightning = g_flash > 0 && boltAge < .6f ? g_flash * (.6f + .4f * sinf(g_menuT * 60)) : 0;
        drawWorld(g, g.now); drawParticles(dt, t, true, g.theme); F.theme = g.theme;
        {   // the arena's name, briefly, whenever a new one is entered
            static int lastKey = -1; static float shown = 99; int key = g.theme * 100003 + g.seed * 31 + g.rite; if (key != lastKey) { lastKey = key; shown = 0; } shown += dt;
            if (g.active && !g_menu && shown < 4.5f) { Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 400 ? 2 : 1; float a = clampf(tmin(shown * 2, (4.5f - shown) * 1.5f), 0, 1); Col ac = C(TH.accent[0], TH.accent[1], TH.accent[2]);
                u.textf(R.W * .5f, R.H * .74f, fade(mixc(ac, BONE, .45f), a), k * 2, 1, "%s", TH.name); u.textf(R.W * .5f, R.H * .74f + 20 * k, fade(ASH, a * .9f), k, 1, "%s", TH.motto); }
        }
        if (g.active && g.phase == PH_AIM) { const Player& cp = g.pl[g.turn]; if (mine) trajectory(g, g_aim, g_charge >= 0 ? GOLD : fade(BONE, .55f), g_menuT); else if (cp.aim.aiming) trajectory(g, cp.aim, fade(PCOL[g.turn & 7], .8f), g_menuT); }
        F.time = g_menuT; F.flash = lightning + g_flash * .25f; F.trail = cfg.trails ? .35f + .45f * g_trailK : 0; F.glow = 1; g_black = tmax(0.0f, g_black - dt * 1.5f); F.black = g_black;
        if (G.active && !g_menu) hud(G, dt); else pops.clear();
        if (g_menu) updateMenu(dt); cursorDraw();
        if (g_stats) { Ui u = { &F.ui, R.W, R.H }; u.textf(4, R.H - 10.0f, GOLD, 1, 0, "%.0f fps  gpu %.2f ms  %d bodies  %d contacts  %s", g_fps, R.gpuMs, (int)g.ph.b.size(), (int)g.ph.man.size(), R.props.deviceName); }
        if (shot && maxFrames && frame == maxFrames - 1) snprintf(R.shotPath, sizeof R.shotPath, "%s.png", shot); if (g_hit[VK_F12]) { static int sn; snprintf(R.shotPath, sizeof R.shotPath, "%sgrap_%u_%d.png", g_dir, (u32)GetTickCount(), sn++); }
        R.draw(F); frame++; if (maxFrames && frame >= maxFrames) g_quit = true; if (IsIconic(g_wnd)) Sleep(15);
    }
    LOG("ran %d frames, gpu %.2f ms, validation errors %d", frame, R.gpuMs, g_validationErrors);
    if (!maxFrames) saveCfg(); G.leave(); A.shutdown(); R.shutdown(); DestroyWindow(g_wnd); WSACleanup(); timeEndPeriod(1); LOG("clean exit"); if (g_log) fclose(g_log); return g_validationErrors ? 2 : 0;
}
