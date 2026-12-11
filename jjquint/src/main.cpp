// JJQUINT - a first-person microgame party. Five-second games, one word of instructions, pop guns, up to 8 players.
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
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "JJQUINT", MB_ICONERROR | MB_OK); ExitProcess(1); }

struct Config { int volume, music, lines, fullscreen, vsync, bots, skill, fov, best, invert; float sens; char name[16], ip[64]; };
static Config cfg = { 80, 60, 360, 1, 1, 5, 1, 75, 0, 0, 1.0f, "", "127.0.0.1" };
static char g_dir[MAX_PATH];
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%sjjquint.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); char u[64] = "player"; DWORD n = sizeof u; GetUserNameA(u, &n); snprintf(cfg.name, sizeof cfg.name, "%.15s", u); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(music) I(lines) I(fullscreen) I(vsync) I(bots) I(skill) I(fov) I(best) I(invert) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v); if (!strcmp(k, "name")) snprintf(cfg.name, 16, "%.15s", v); if (!strcmp(k, "ip")) snprintf(cfg.ip, 64, "%.63s", v); }
#undef I
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.bots = (int)clampf((float)cfg.bots, 0, 7); cfg.skill = (int)clampf((float)cfg.skill, 0, 2); cfg.sens = clampf(cfg.sens, .1f, 5); cfg.fov = (int)clampf((float)cfg.fov, 55, 100); if (cfg.lines != 240 && cfg.lines != 300 && cfg.lines != 480) cfg.lines = 360;
}
static void saveCfg() { char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "name %s\nip %s\nvolume %d\nmusic %d\nlines %d\nfullscreen %d\nvsync %d\nbots %d\nskill %d\nfov %d\nbest %d\ninvert %d\nsens %.2f\n", cfg.name[0] ? cfg.name : "player", cfg.ip, cfg.volume, cfg.music, cfg.lines, cfg.fullscreen, cfg.vsync, cfg.bots, cfg.skill, cfg.fov, cfg.best, cfg.invert, cfg.sens); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_quit, g_resized; static int g_wheel; static char g_typed[32]; static int g_typedN; static POINT g_cursor; static long g_mdx, g_mdy; static bool g_captured;
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; ClipCursor(0); g_captured = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_INPUT: { RAWINPUT ri; UINT sz = sizeof ri; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mdx += ri.data.mouse.lLastX; g_mdy += ri.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; else if (k == VK_LEFT || k == VK_RIGHT || k == VK_BACK) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127 && g_typedN < 31) g_typed[g_typedN++] = (char)wp; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; SetCapture(w); return 0; case WM_RBUTTONUP: g_mb[1] = false; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 60, 80 + 1296, 60 + 759 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
    g_captured = false;
}
static void capture(bool on) {
    if (on && g_focus) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x + (b.x - a.x) / 2 - 1, a.y + (b.y - a.y) / 2 - 1, a.x + (b.x - a.x) / 2 + 1, a.y + (b.y - a.y) / 2 + 1 }; ClipCursor(&c); g_captured = true; }
    else if (g_captured) { ClipCursor(0); g_captured = false; }
}

// ------------------------------------------------------------------ the rest of the program
static Renderer R; static Game G, Demo; static Audio A; static FrameDesc F;
static bool g_menu = true, g_stats; static int g_page, g_sel, g_edit = -1; static float g_menuT, g_fps;
static float g_yaw, g_pitch, g_eyeH = 1.55f, g_shake, g_flash, g_hurt, g_recoil, g_bob, g_warp; static vec3 g_cam, g_cr, g_cu, g_cf; static float g_tx, g_ty; static u32 g_jingleSeq = 0xffffffff;
static float g_orbit;

struct Part { vec3 p, v; float life, max, size, grow, drag, grav; Col c; int shape; bool add; };
struct Pop { vec3 p; char t[24]; Col c; float age; };
static std::vector<Part> parts; static std::vector<Pop> pops;
struct Trace { vec3 a, b; Col c; float age; }; static std::vector<Trace> traces;

static void part(vec3 p, vec3 v, float life, float size, Col c, bool add, int shape = 0, float grav = 0, float drag = 0, float grow = 0) { if (parts.size() > 3000) return; Part q = { p, v, life, life, size, grow, drag, grav, c, shape, add }; parts.push_back(q); }
static Col confetti() { static const Col K[6] = { { 1, .25f, .3f, 1 }, { .2f, .6f, 1, 1 }, { .3f, .95f, .4f, 1 }, { 1, .85f, .1f, 1 }, { .85f, .35f, 1, 1 }, { 1, .55f, .15f, 1 } }; return K[rndi(g_rng, 6)]; }
static Col pcol(int i) { return PCOL[i & 7]; }
static vec3 cv(Col c) { return V(c.r, c.g, c.b); }

// palettes: zenith, horizon, floor
static const float PAL[8][9] = { { .25f, .45f, 1, 1, .65f, .85f, .55f, .85f, 1 }, { .95f, .35f, .6f, 1, .85f, .4f, 1, .7f, .45f }, { .2f, .8f, .7f, .95f, 1, .6f, .5f, .95f, .55f }, { .55f, .3f, .95f, 1, .55f, .7f, .95f, .6f, 1 },
    { 1, .55f, .2f, 1, .9f, .55f, 1, .85f, .3f }, { .1f, .6f, 1, .7f, 1, .95f, .45f, .75f, 1 }, { .9f, .25f, .3f, 1, .75f, .45f, 1, .5f, .55f }, { .35f, .85f, .35f, .95f, 1, .65f, .6f, 1, .5f } };

static void handleEvents(Game& g, bool loud) {
    float vol = loud ? 1.0f : .3f; const Player* mp = g.me >= 0 ? &g.pl[g.me] : 0;
    for (size_t i = 0; i < g.ev.size(); i++) { const GEvent& e = g.ev[i]; vec3 rel = e.p - g_cam;
        switch (e.type) {
        case GE_SHOT: { bool mine = e.a == g.me; vec3 from = e.p; if (mine) { from = g_cam + g_cr * .14f - g_cu * .11f + g_cf * .5f; g_recoil = 1; } else from = e.p + V(0, -.45f, 0); Trace t = { from, e.q, pcol(e.a), 0 }; traces.push_back(t);
            A.at(S_SHOT, mine ? V(0, 0, 0) : rel, g_cr, (mine ? .45f : .35f) * vol, 10, rnd(.9f, 1.1f) * (mine ? 1 : 1.1f)); for (int k = 0; k < 6; k++) part(e.q, rndDir() * rnd(1, 4), rnd(.15f, .35f), .05f, pcol(e.a), true, 1, 5); break; }
        case GE_POP: { if (e.a == MG_SHOP) { A.at(S_CRASH, rel, g_cr, .8f * vol, 12, rnd(.85f, 1.2f)); for (int k = 0; k < 24; k++) part(e.p, rndDir() * rnd(1.5f, 5) + V(0, 1.5f, 0), rnd(.6f, 1.2f), rnd(.04f, .09f), k & 1 ? C(1, 1, 1) : C(.35f, .55f, 1), false, 2, 12, .5f); break; }
            if (e.a == MG_BULLSEYE) { A.at(S_DING, rel, g_cr, .9f * vol, 30); if (e.b == g.me) { Pop p; p.p = e.p; p.age = 0; snprintf(p.t, sizeof p.t, "BULLSEYE!"); p.c = C(1, .95f, .3f); pops.push_back(p); } for (int k = 0; k < 20; k++) part(e.p, rndDir() * rnd(2, 5), rnd(.5f, 1), .08f, confetti(), false, 2, 6, 1); break; }
            A.at(S_POP, rel, g_cr, .8f * vol, 12, rnd(.9f, 1.2f)); if (e.a == MG_CATCH) A.at(S_STAR, rel, g_cr, .6f * vol, 12); for (int k = 0; k < 30; k++) part(e.p, rndDir() * rnd(2, 7), rnd(.6f, 1.4f), rnd(.06f, .12f), confetti(), false, 2, 8, 1.5f);
            if (e.b == g.me && e.b >= 0) { Pop p; p.p = e.p; p.age = 0; snprintf(p.t, sizeof p.t, "GOT IT!"); p.c = C(1, .95f, .3f); pops.push_back(p); } break; }
        case GE_HIT: A.at(S_HIT, rel, g_cr, .6f * vol, 12, rnd(.95f, 1.1f)); for (int k = 0; k < 12; k++) part(e.p, rndDir() * rnd(2, 5), rnd(.3f, .6f), .08f, pcol(e.b), false, 2, 6, 1); break;
        case GE_BOSSHIT: A.at(e.a ? S_BOOM : S_HIT, rel, g_cr, (e.a ? 1.2f : .35f) * vol, 20, e.a ? .8f : rnd(.6f, .8f)); for (int k = 0; k < (e.a ? 120 : 5); k++) part(e.p, rndDir() * rnd(2, e.a ? 14.f : 5.f), rnd(.4f, 1.5f), e.a ? .2f : .08f, confetti(), false, 2, 6, .8f); if (e.a) g_flash = 1; break;
        case GE_JUMP: if (e.b) { A.at(S_BOING, e.a == g.me ? V(0, 0, 0) : rel, g_cr, .6f * vol, 10, rnd(.9f, 1.1f)); for (int k = 0; k < 16; k++) part(e.p, rndDir() * 2 + V(0, 3, 0), .6f, .08f, C(.4f, 1, .9f), true, 0, 2); break; } if (e.a == g.me) A.ui(S_JUMP, .25f * vol, rnd(.95f, 1.05f)); else A.at(S_JUMP, rel, g_cr, .3f * vol, 6); break;
        case GE_LAND: if (e.a == g.me) { A.ui(S_LAND, .3f * vol); g_shake = tmax(g_shake, .2f); } break;
        case GE_FALL: A.at(S_FALL, e.a == g.me ? V(0, 0, 0) : rel, g_cr, .6f * vol, 10); break;
        case GE_OUCH: A.ui(S_OUCH, .55f * vol); g_hurt = 1; g_shake = tmax(g_shake, .6f); break;
        case GE_TICK: if (loud) A.ui(S_TICK, .5f, e.a == 1 ? 1.5f : 1.0f); break;
        case GE_RESULT: { if (e.a == g.me && mp && g_jingleSeq != g.seq) { g_jingleSeq = g.seq; if (loud) { A.ui(e.b ? S_WIN : S_FAIL, .6f); if (!e.b) g_hurt = tmax(g_hurt, .8f); else g_flash = tmax(g_flash, .3f); } }
            if (e.b) for (int k = 0; k < 14; k++) part(e.p + V(0, 2, 0), rndDir() * rnd(1, 3) + V(0, 2, 0), rnd(.6f, 1.2f), .07f, confetti(), false, 2, 6, 1); break; }
        case GE_PHASE: if (e.a == PH_RESULT && g.id == MG_POTATO && g.aux >= 0 && g.aux < MAXP) { vec3 bp = g.pl[g.aux].rp + V(0, 2.2f, 0); A.at(S_BOOM, bp - g_cam, g_cr, 1.2f * vol, 20); for (int k = 0; k < 80; k++) part(bp, rndDir() * rnd(2, 12), rnd(.4f, 1.2f), .18f, k & 1 ? C(1, .5f, .1f) : C(.2f, .2f, .2f), k & 1, 0, 3, 1, .5f); if (g.aux == g.me) g_shake = 1.5f; g_flash = .6f; }
            if (!loud) break; if (e.a == PH_INTRO) { A.ui(g.id == MG_BOSS ? S_BOSS : S_GO, .55f); g_flash = tmax(g_flash, .25f); } if (e.a == PH_SPEEDUP) { A.ui(S_SPEEDUP, .6f); g_warp = 1; } if (e.a == PH_READY) A.ui(S_DING, .5f);
            if (e.a == PH_OVER) { bool won = g.winner == g.me && g.me >= 0; A.ui(won ? S_WIN : S_DING, .7f, won ? 1.0f : .8f); } break;
        } }
    g.ev.clear();
}

// ---- drawing helpers
static void putInst(int mesh, const m3& R_, vec3 s, vec3 t, Col tint, float mat = 0, float glow = 0, float flash = 0, float phase = 0, vec3 ext = V(1, 1, 1)) {
    Inst k; for (int i = 0; i < 3; i++) { k.r[i * 4 + 0] = comp(R_.c[0], i) * s.x; k.r[i * 4 + 1] = comp(R_.c[1], i) * s.y; k.r[i * 4 + 2] = comp(R_.c[2], i) * s.z; k.r[i * 4 + 3] = comp(t, i); }
    k.tint[0] = tint.r; k.tint[1] = tint.g; k.tint[2] = tint.b; k.tint[3] = 1; k.misc[0] = mat; k.misc[1] = glow; k.misc[2] = flash; k.misc[3] = phase; k.ext[0] = ext.x; k.ext[1] = ext.y; k.ext[2] = ext.z; k.ext[3] = 0; F.inst[mesh].push_back(k);
}
static m3 rotY(float a) { return qmat(qaxis(V(0, 1, 0), a)); }
static m3 ident() { return rotY(0); }
static m3 facing(vec3 fwd) { m3 m; fwd = norm(fwd); vec3 r = norm(cross(fwd, V(0, 1, 0))); if (len2(cross(fwd, V(0, 1, 0))) < 1e-6f) r = V(1, 0, 0); vec3 u = cross(r, fwd); m.c[0] = r; m.c[1] = u; m.c[2] = -fwd; return m; }
static void box(vec3 lo, vec3 hi, Col c, float mat = 0, float glow = 0) { vec3 he = (hi - lo) * .5f; putInst(M_CUBE, ident(), he, (lo + hi) * .5f, c, mat, glow, 0, 0, he); }
static void pushTri(vec3 a, vec3 b, vec3 c, Col col, int shape = 2) { Col pc = C(col.r * col.a, col.g * col.a, col.b * col.a, col.a); vec3 P[3] = { a - g_cam, b - g_cam, c - g_cam }; for (int i = 0; i < 3; i++) { FxV v; v.p = P[i]; v.u = 0; v.v = 0; v.shape = (float)shape; v.r = pc.r; v.g = pc.g; v.b = pc.b; v.a = pc.a; F.fx.push_back(v); } }
static void quad(vec3 p, float s, Col c, bool add, int shape) { vec3 rel = p - g_cam; vec3 r = g_cr * s, u = g_cu * s; float a = add ? 0 : c.a; Col pc = C(c.r * c.a, c.g * c.a, c.b * c.a, a);
    FxV v[4]; vec3 P[4] = { rel - r - u, rel + r - u, rel + r + u, rel - r + u }; float U[4] = { -1, 1, 1, -1 }, W[4] = { -1, -1, 1, 1 }; for (int i = 0; i < 4; i++) { v[i].p = P[i]; v[i].u = U[i]; v[i].v = W[i]; v[i].shape = (float)shape; v[i].r = pc.r; v[i].g = pc.g; v[i].b = pc.b; v[i].a = pc.a; }
    F.fx.push_back(v[0]); F.fx.push_back(v[1]); F.fx.push_back(v[2]); F.fx.push_back(v[0]); F.fx.push_back(v[2]); F.fx.push_back(v[3]); }
static void streak(vec3 a, vec3 b, float w, Col c) { vec3 ra = a - g_cam, rb = b - g_cam; vec3 side = norm(cross(rb - ra, ra)) * w; Col pc = C(c.r * c.a, c.g * c.a, c.b * c.a, 0); FxV v[4]; vec3 P[4] = { ra - side, ra + side, rb + side, rb - side }; float U[4] = { -1, 1, 1, -1 };
    for (int i = 0; i < 4; i++) { v[i].p = P[i]; v[i].u = U[i]; v[i].v = 0; v[i].shape = 1; v[i].r = pc.r; v[i].g = pc.g; v[i].b = pc.b; v[i].a = 0; } F.fx.push_back(v[0]); F.fx.push_back(v[1]); F.fx.push_back(v[2]); F.fx.push_back(v[0]); F.fx.push_back(v[2]); F.fx.push_back(v[3]); }
static void floorRing(vec3 c, float r0, float r1, Col col, float y = .03f, float a0 = 0, float a1 = 2 * PI, int n = 48) { for (int i = 0; i < n; i++) { float a = a0 + (a1 - a0) * i / n, b = a0 + (a1 - a0) * (i + 1) / n; vec3 p0 = c + V(cosf(a) * r0, y, sinf(a) * r0), p1 = c + V(cosf(b) * r0, y, sinf(b) * r0), q0 = c + V(cosf(a) * r1, y, sinf(a) * r1), q1 = c + V(cosf(b) * r1, y, sinf(b) * r1); pushTri(p0, p1, q1, col); pushTri(p0, q1, q0, col); } }
static bool toScreen(vec3 p, float& x, float& y) { vec3 rel = p - g_cam; float z = dot(rel, g_cf); if (z < .1f) return false; x = (dot(rel, g_cr) / z / g_tx * .5f + .5f) * R.W; y = (-dot(rel, g_cu) / z / g_ty * .5f + .5f) * R.H; return true; }

static void drawArena(const Game& g, float t) {
    const float* P = PAL[(g.seq * 5 + (g.phase == PH_READY || g.phase == PH_OVER ? 3 : 0)) % 8]; Col fl = C(P[6], P[7], P[8]);
    if (g.id == MG_MOVE && (g.phase == PH_PLAY || g.phase == PH_INTRO)) { float k = .5f + .5f * sinf(t * 10); fl = C(1, .35f + .15f * k, .1f); F.danger = g.phase == PH_PLAY ? .4f + .3f * k : 0; }
    if (g.id == MG_FRAG && g.phase == PH_PLAY) fl = mixc(fl, C(1, .3f, .3f), .5f);
    float FR = g.floorR(); if (g.id == MG_SHRINK && g.phase == PH_PLAY) F.danger = .15f;
    if (g.floorOn()) putInst(M_DISC, ident(), V(FR, 1.2f, FR), V(0, 0, 0), fl, 1, g.id == MG_MOVE && g.phase == PH_PLAY ? .4f : 0, 0, 0, V(FR, 1.2f, FR));
    putInst(M_CONE, ident(), V(FR, 9 * FR / ARENA_R, FR), V(0, -1.2f, 0), C(P[0] * .6f + .2f, P[1] * .5f + .15f, P[2] * .6f + .2f), 0);
    if (g.floorOn()) for (int i = 0; i < 40; i++) { float a = i * 2 * PI / 40; vec3 c = V(cosf(a) * (FR - .15f), .08f, sinf(a) * (FR - .15f)); putInst(M_CUBE, rotY(-a), V(.18f, .12f, 1.18f * FR / ARENA_R), c, (i & 1) ? C(1, 1, 1) : C(P[0], P[1], P[2]), 0); }
    // big toys floating around the arena
    for (int i = 0; i < 14; i++) { float a = i * 2.39996f + t * .02f, r = 30 + (i % 5) * 7, y = -6 + (i % 7) * 4 + sinf(t * .4f + i) * 1.5f; vec3 p = V(cosf(a) * r, y, sinf(a) * r); Col c = C(.5f + .5f * sinf(i * 1.7f), .5f + .5f * sinf(i * 2.3f + 2), .5f + .5f * sinf(i * 3.1f + 4));
        m3 R_ = qmat(qnorm(Q(sinf(i * 1.3f + t * .3f), cosf(i * 2.1f + t * .2f), sinf(i * .7f), 1.5f))); int kind = i % 4;
        if (kind == 0) putInst(M_RING, R_, V(3, 3, 3), p, c, 5); else if (kind == 1) putInst(M_CUBE, R_, V(1.8f, 1.8f, 1.8f), p, c, 0, 0, 0, 0, V(1.8f, 1.8f, 1.8f)); else if (kind == 2) putInst(M_BALL, R_, V(2, 2, 2), p, c, 5); else putInst(M_STAR, R_, V(2.2f, 2.2f, 2.2f), p, c, 0, .3f); }
    for (int i = 0; i < 10; i++) { float a = i * 1.9f + t * .01f, r = 26 + (i % 3) * 12; putInst(M_CLOUD, rotY(i * 1.3f), V(4, 3, 4), V(cosf(a) * r, -14 - (i % 4) * 3, sinf(a) * r), C(1, 1, 1), 0); }
}

static void drawMicro(const Game& g, float now) {
    if (!(g.phase == PH_INTRO || g.phase == PH_PLAY || g.phase == PH_RESULT)) return;
    MState m = g.ms(); float t = g.microT(); bool play = g.phase == PH_PLAY; u32 hidden = g.popped | g.localPopped;
    switch (g.id) {
    case MG_SHOOT: case MG_CATCH: case MG_FIND: case MG_ONESHOT: case MG_SHOP: case MG_COLORPOP: case MG_WHACK: { int n = targetCount(m);
        if (g.id == MG_SHOP) for (int s = 0; s < SHELVES; s++) { vec3 c; bool z; shelfAt(m, s, c, z); Box b = shelfBox(m, s); vec3 he = (b.hi - b.lo) * .5f; Col wood = C(.62f, .4f, .22f); putInst(M_CUBE, ident(), he, (b.lo + b.hi) * .5f, wood, 0, 0, 0, 0, he);
            for (int lv = 0; lv < 3; lv++) { vec3 ph = z ? V(.32f, .04f, 1.7f) : V(1.7f, .04f, .32f); putInst(M_CUBE, ident(), ph, c + V(0, .48f + lv * .78f, 0), C(.75f, .52f, .3f), 0, 0, 0, 0, ph); }
            for (int e = -1; e <= 1; e += 2) { vec3 sh = z ? V(.32f, 1.25f, .06f) : V(.06f, 1.25f, .32f); putInst(M_CUBE, ident(), sh, c + (z ? V(0, 1.25f, e * 1.7f) : V(e * 1.7f, 1.25f, 0)), wood, 0, 0, 0, 0, sh); }
            putInst(M_CUBE, ident(), z ? V(.05f, .25f, 1.0f) : V(1.0f, .25f, .05f), c + V(0, 2.85f, 0) + (z ? V(c.x > 0 ? .3f : -.3f, 0, 0) : V(0, 0, c.z > 0 ? .3f : -.3f)), C(1, .3f, .35f), 2); }
        if (g.id == MG_WHACK) for (int k = 0; k < n; k++) floorRing(moleHole(m, k), 0, .62f, C(.12f, .07f, .05f, .9f), .03f, 0, 2 * PI, 14);
        for (int k = 0; k < n; k++) { if (hidden >> k & 1) continue; Tgt tg; if (!targetAt(m, k, t, tg)) continue; Col c = confetti(); u32 s = m.seed + k * 7; (void)s; c = C(.5f + .5f * sinf(k * 2.1f), .5f + .5f * sinf(k * 2.9f + 2), .5f + .5f * sinf(k * 3.7f + 4));
            if (g.id == MG_COLORPOP) { int q = popColor(m, k); putInst(M_BALLOON, rotY(sinf(now + k) * .3f), V(.75f, .75f, .75f), tg.p, C(COLRGB[q][0], COLRGB[q][1], COLRGB[q][2]), 0, .15f); }
            if (g.id == MG_SHOP) { int wk = wareKind(m, k); Col wc = C(.75f + .25f * hr(m.seed, 570 + k), .75f + .25f * hr(m.seed, 571 + k), .75f + .25f * hr(m.seed, 572 + k)); vec3 to = V(-tg.p.x, 0, -tg.p.z); putInst(wk == 0 ? M_VASE : wk == 1 ? M_PLATE : M_JAR, facing(to), V(1, 1, 1), tg.p, wc, 0, 0); }
            if (g.id == MG_WHACK) { vec3 to = g_cam - tg.p; to.y = 0; putInst(M_MOLE, facing(to), V(1, 1, 1), tg.p, C(1, 1, 1)); }
            if (g.id == MG_SHOOT) putInst(M_BALLOON, rotY(sinf(now + k) * .3f), V(.75f, .75f, .75f), tg.p, c, 0, .15f);
            if (g.id == MG_CATCH) { putInst(M_STAR, rotY(now * 3 + k), V(.75f, .75f, .75f), tg.p, C(1, 1, 1), 0, .4f); if (F.lights.size() < 8) { Light L = { tg.p, 4, V(1, .8f, .2f) }; F.lights.push_back(L); } if (tg.p.y > 1) for (int q = 0; q < 1; q++) part(tg.p, rndDir() * .3f, .5f, .1f, C(1, .9f, .3f), true, 0); floorRing(V(tg.p.x, 0, tg.p.z), .5f, .8f, C(1, .9f, .2f, .5f)); }
            if (g.id == MG_FIND) { putInst(M_BELL, qmat(qaxis(V(1, 0, 0), sinf(now * 3 + k) * .4f)), V(.8f, .8f, .8f), tg.p, C(1, 1, 1), 0, .25f + .25f * sinf(now * 6)); if (rnd() < .3f) part(tg.p + rndDir() * .6f, V(0, .3f, 0), .6f, .06f, C(1, .9f, .4f), true, 0); }
            if (g.id == MG_ONESHOT) putInst(M_PIGEON, qmat(qaxis(V(1, 0, 0), .5f)) , V(1.1f, 1.1f, 1.1f), tg.p, C(1, 1, 1), 0, .2f); }
        if (g.id == MG_ONESHOT && g.phase == PH_INTRO) for (int k = 0; k < 4; k++) { float a = k * PI / 2; putInst(M_CUBE, rotY(-a), V(.6f, .4f, .6f), V(cosf(a) * 20, .5f, sinf(a) * 20), C(.4f, .4f, .45f)); }
        break; }
    case MG_HOLD: case MG_SPAM: { vec3 p = V(sinf(now * 2.3f) * 1.5f, 3.2f + sinf(now * 4.1f) * .5f, cosf(now * 1.7f) * 1.5f); vec3 to = g_cam - p; to.y = 0; putInst(M_TARGET, facing(to), V(1.5f, 1.5f, 1.5f), p, C(1, 1, 1), 0, g.id == MG_SPAM ? .2f : 0); break; }
    case MG_JUMP: case MG_DUCK: { float b = barAngle(m, t), y0, y1; barHeight(g.id, y0, y1); putInst(M_DISC, ident(), V(1, 2.4f, 1), V(0, 2.4f, 0), C(1, .85f, .2f), 5); for (int arm = 0; arm < 2; arm++) { float a = b + arm * PI; vec3 d = V(cosf(a), 0, sinf(a)); float hl = (ARENA_R + 1) * .5f; vec3 c = d * (1 + hl) + V(0, (y0 + y1) * .5f, 0);
            putInst(M_CUBE, rotY(-a), V(hl, (y1 - y0) * .5f, .25f), c, g.id == MG_JUMP ? C(1, .3f, .2f) : C(.3f, .7f, 1), 2, 0, 0, 0, V(hl, (y1 - y0) * .5f, .25f)); }
        if (play && F.lights.size() < 8) { Light L = { V(0, 3, 0), 6, V(1, .7f, .2f) }; F.lights.push_back(L); } break; }
    case MG_RING: { vec3 c; float r; ringAt(m, t, c, r); Col col = C(.3f, 1, .5f); float pulse = .6f + .4f * sinf(now * 8); floorRing(c, 0, r, fade(col, .28f)); floorRing(c, r - .18f, r, fade(C(1, 1, 1), .9f), .04f);
        putInst(M_RING, ident(), V(r, 2, r), c + V(0, .15f + .1f * sinf(now * 5), 0), col, 0, .6f * pulse); for (int k = 0; k < 2; k++) part(c + V(cosf(now * 3 + k * PI) * r, .2f, sinf(now * 3 + k * PI) * r), V(0, 2, 0), .7f, .12f, col, true, 0); break; }
    case MG_TILES: if (g.phase != PH_RESULT) for (int k = 0; k < TGRID * TGRID; k++) { vec3 c; if (!tileCell(k, c)) continue; float d = tileDrop(m, k), u = t - d; vec3 off = V(0, 0, 0); if (u > 1.5f) continue;
            if (u > 0) off.y = -.5f * GRAV * u * u * .6f; else if (u > -.7f) off = V(sinf(now * 60 + k) * .06f, 0, cosf(now * 53 + k) * .06f); int ij = (k % TGRID + k / TGRID) & 1; Col col = ij ? C(.95f, .95f, 1) : C(.6f, .5f, 1); if (u > -.7f && u < 0) col = mixc(col, C(1, .25f, .2f), .7f);
            putInst(M_CUBE, ident(), V(TILE * .5f - .06f, .25f, TILE * .5f - .06f), c + V(0, -.25f, 0) + off, col, 0, 0, 0, 0, V(TILE * .5f, .25f, TILE * .5f)); } break;
    case MG_FREEZE: { vec3 p = V(0, 8 + sinf(now) * .4f, 0); vec3 look = g_cam - p; float wob = play ? sinf(now * 9) * .05f : sinf(now * 2) * .4f; putInst(M_EYE, facing(norm(look) + V(wob, 0, 0)), V(2.4f, 2.4f, 2.4f), p, C(1, 1, 1), 0, play ? .2f : 0); if (play) { F.danger = .25f; if (F.lights.size() < 8) { Light L = { p, 18, V(1.4f, .2f, .2f) }; F.lights.push_back(L); } } break; }
    case MG_DODGE: { for (int k = 0; k < NBALLS; k++) { vec3 b; if (!ballAt(m, k, t, b)) continue; putInst(M_BALL, ident(), V(.55f, .55f, .55f), b, C(.15f, .12f, .2f), 0, 0); part(b, rndDir() * .3f, .4f, .25f, C(.4f, .4f, .45f, .5f), false, 0, -1, 1, .6f); }
        if (g.phase == PH_INTRO || play) for (int k = 0; k < NBALLS; k++) { float a = hr(m.seed, 220 + k) * 2 * PI; vec3 from = V(cosf(a) * 20, 0, sinf(a) * 20); putInst(M_BALL, ident(), V(.8f, .8f, .8f), from + V(0, .3f, 0), C(.3f, .3f, .35f)); } break; }
    case MG_CLIMB: { static const Col SC[4] = { { 1, .45f, .3f, 1 }, { .3f, .7f, 1, 1 }, { .4f, 1, .45f, 1 }, { 1, .85f, .3f, 1 } }; for (int s = 0; s < stairCount(m); s++) for (int i = 0; i < 7; i++) { Box b = stairBox(m, s, i); vec3 he = (b.hi - b.lo) * .5f; putInst(M_CUBE, ident(), he, (b.lo + b.hi) * .5f, i == 6 ? C(1, 1, 1) : mixc(SC[s], C(1, 1, 1), i * .08f), 0, i == 6 ? .2f : 0, 0, 0, he); }
        for (int s = 0; s < stairCount(m); s++) { Box b = stairBox(m, s, 6); vec3 c = (b.lo + b.hi) * .5f; putInst(M_STAR, rotY(now * 2), V(.5f, .5f, .5f), V(c.x, b.hi.y + 1.6f + sinf(now * 3) * .2f, c.z), C(1, 1, 1), 0, .3f); } break; }
    case MG_COLOR: { float rot = colorRot(m, t); for (int q = 0; q < 4; q++) { Col c = C(COLRGB[q][0], COLRGB[q][1], COLRGB[q][2]); bool tgt = q == colorTarget(m); floorRing(V(0, 0, 0), 1.2f, ARENA_R - .4f, fade(c, tgt && play ? .8f + .2f * sinf(now * 10) : .8f), .03f, rot + q * PI / 2, rot + (q + 1) * PI / 2, 12); } break; }
    case MG_BULLSEYE: { vec3 c, n; boardAt(m, t, c, n); putInst(M_TARGET, facing(-n * -1.0f), V(BOARD_R, BOARD_R, BOARD_R), c, C(1, 1, 1), 0, play ? .1f : 0); break; }
    case MG_SPIN: { for (int k = 0; k < 6; k++) { float a = now * 2 + k * PI / 3; putInst(M_STAR, rotY(now * 4), V(.6f, .6f, .6f), V(cosf(a) * 4, 4 + sinf(now * 3 + k) * .4f, sinf(a) * 4), C(1, 1, 1), 0, .3f); } break; }
    case MG_WATCH: { vec3 u = ufoAt(m, t); putInst(M_UFO, rotY(now * 3), V(1, 1, 1), u, C(1, 1, 1), 0, .1f); if (F.lights.size() < 8) { Light L = { u, 7, V(.4f, 1, .9f) }; F.lights.push_back(L); } floorRing(V(u.x, 0, u.z), 0, 1.4f, C(.4f, 1, .9f, .25f)); break; }
    case MG_POTATO: if (g.aux >= 0 && g.aux < MAXP && g.pl[g.aux].used) { const Player& H = g.pl[g.aux]; bool self = g.aux == g.me && !g.autoplay; vec3 bp = self ? g_cam + g_cf * .7f - g_cu * .35f - g_cr * .25f : H.rp + V(0, H.crouch ? 1.5f : 2.25f, 0); float pulse = .5f + .5f * sinf(now * (10 + t * 6));
        putInst(M_BALL, rotY(now), V(self ? .14f : .38f, self ? .14f : .38f, self ? .14f : .38f), bp, C(.12f, .1f, .12f), 0, 0, pulse * .5f); part(bp + V(0, self ? .14f : .4f, 0), rndDir() * .8f + V(0, 1, 0), .3f, .05f, C(1, .7f, .2f), true, 1, 3); if (F.lights.size() < 8) { Light L = { bp, 4, V(1.5f, .5f, .1f) * pulse }; F.lights.push_back(L); } } break;
    case MG_HIDE: { MState mm = m; for (int k = 0; k < CRATES; k++) { Box b = crateBox(mm, k); vec3 he = (b.hi - b.lo) * .5f; putInst(M_CUBE, ident(), he, (b.lo + b.hi) * .5f, C(.75f, .5f, .28f), 4, 0, 0, 0, he); }
        vec3 e = hideEye(m); vec3 look = g_cam - e; bool open = play && t > MICRO[g.id].dur * .7f || g.phase == PH_RESULT; putInst(M_EYE, facing(open ? look : V(0, -1, .01f)), V(3, open ? 3 : .6f, 3), e, C(1, 1, 1), 0, open ? .3f : 0); if (open) { F.danger = .3f; if (F.lights.size() < 8) { Light L = { e, 40, V(1.2f, .2f, .2f) }; F.lights.push_back(L); } } break; }
    case MG_FLAG: { vec3 f = flagPos(m); putInst(M_CUBE, ident(), V(.07f, 2, .07f), f + V(0, 2, 0), C(.9f, .9f, .9f)); float w = sinf(now * 8) * .15f; putInst(M_CUBE, rotY(w), V(.6f, .35f, .03f), f + V(.6f, 3.5f, 0), C(1, .2f, .3f), 0, .3f); floorRing(f, 1.1f, 1.4f, C(1, .3f, .4f, .8f)); if (F.lights.size() < 8) { Light L = { f + V(0, 3, 0), 6, V(1, .3f, .3f) }; F.lights.push_back(L); } break; }
    case MG_DONTLOOK: { vec3 md = medusaAt(m, t); vec3 look = g_cam - md; putInst(M_BOSS, facing(look), V(1.1f, 1.1f, 1.1f), md, C(.45f, 1.3f, .55f), 0, 0, play ? .2f + .2f * sinf(now * 20) : 0); for (int k = 0; k < 6; k++) { float a = k * PI / 3 + now; putInst(M_CUBE, rotY(-a), V(.5f + .2f * sinf(now * 6 + k), .08f, .08f), md + V(cosf(a) * .9f, .9f + .1f * sinf(now * 5 + k), sinf(a) * .9f), C(.3f, .9f, .3f)); } if (F.lights.size() < 8) { Light L = { md, 6, V(.3f, 1.2f, .3f) }; F.lights.push_back(L); } break; }
    case MG_GETHIGH: for (int k = 0; k < PADS; k++) { vec3 c = padAt(m, k); floorRing(c, 0, PAD_R, C(.3f, 1, .9f, .5f + .3f * sinf(now * 6 + k))); putInst(M_RING, ident(), V(PAD_R, 1.5f, PAD_R), c + V(0, .1f + .1f * sinf(now * 4 + k), 0), C(.3f, 1, .9f), 0, .5f); if (rnd() < .3f) part(c + V(rnd(-1, 1), .1f, rnd(-1, 1)), V(0, 3, 0), .5f, .08f, C(.4f, 1, .9f), true, 0); } break;
    case MG_MINES: { vec3 z = mineZone(m); floorRing(z, 0, ZONE_R, C(.3f, 1, .4f, .45f + .15f * sinf(now * 5))); floorRing(z, ZONE_R - .15f, ZONE_R, C(1, 1, 1, .9f), .04f); bool show = g.phase == PH_INTRO || g.phase == PH_RESULT || (play && t < .5f);
        if (show) for (int k = 0; k < MINES; k++) { vec3 c; if (!mineAt(m, k, c)) continue; bool blink = ((int)(now * 6) & 1) != 0; floorRing(c, 0, MINE_R, C(1, .15f, .1f, blink ? .85f : .55f)); putInst(M_BALL, ident(), V(.3f, .15f, .3f), c + V(0, .05f, 0), C(.2f, .2f, .25f), 0, 0, blink ? .4f : 0); } break; }
    case MG_BOSS: { vec3 bp = bossPos(t); vec3 look = g_cam - bp; bool dead = g.bossHP <= 0; float hurt = 0; static int lastHP; if (g.bossHP < lastHP) hurt = 1; lastHP = g.bossHP;
        if (!dead) { putInst(M_BOSS, facing(look), V(2.8f, 2.8f, 2.8f), bp + V(sinf(now * 40) * hurt * .1f, 0, 0), C(1, 1, 1), 0, 0, hurt * .6f); if (F.lights.size() < 8) { Light L = { bp, 14, V(1, .3f, 1.2f) }; F.lights.push_back(L); } }
        if (play) for (int j = 0; j < ORB_RINGS; j++) for (int q = 0; q < ORBS; q++) { vec3 o; if (!orbAt(j, q, t, o)) continue; putInst(M_BALL, ident(), V(.45f, .45f, .45f), o, C(1, .3f, 1), 0, 1); quad(o, .9f, C(1, .3f, 1, .5f), true, 0); }
        break; }
    }
}

static void drawPlayers(const Game& g, float now) {
    for (int i = 0; i < MAXP; i++) { const Player& P = g.pl[i]; if (!P.used || P.lives <= 0 || P.fallen) continue; bool self = i == g.me && !g.autoplay; if (self) continue;
        float sq = P.crouch ? .62f : 1; float bob = P.ground ? fabsf(sinf(now * 9 + i)) * .06f * tmin(1.0f, len(V(P.v.x, 0, P.v.z)) / 4) : 0; m3 R_ = rotY(-P.ryaw); vec3 base = P.rp + V(0, bob, 0); float hit = P.hurtT > 0 ? P.hurtT * 2 : 0;
        putInst(M_BODY, R_, V(1, sq, 1), base, pcol(i), 0, 0, hit); putInst(M_FACE, R_, V(1, sq, 1), base, C(1, 1, 1), 0, 0, hit);
        vec3 f = dirFrom(P.ryaw, P.rpitch); vec3 rt = norm(cross(f, V(0, 1, 0))); vec3 gp = base + V(0, 1.0f * sq, 0) + rt * .38f + f * .25f; putInst(M_GUN, facing(f), V(1.3f, 1.3f, 1.3f), gp, C(1, 1, 1)); putInst(M_HAND, ident(), V(1.2f, 1.2f, 1.2f), gp + V(0, -.1f, .05f), C(1, 1, 1));
        if (g.phase == PH_OVER && i == g.winner) putInst(M_CROWN, rotY(now), V(1.4f, 1.4f, 1.4f), base + V(0, 1.82f * sq, 0), C(1, 1, 1), 0, .3f); }
}

static void drawFx(float dt) {
    for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; }
        p.v = p.v * (1 / (1 + p.drag * dt)); p.v.y -= p.grav * dt; vec3 op = p.p; p.p += p.v * dt; p.size += p.grow * dt; float k = p.life / p.max;
        if (p.shape == 1) streak(p.p, op - p.v * .02f, p.size, fade(p.c, k)); else quad(p.p, p.size, fade(p.c, p.add ? k : tmin(1.0f, k * 3)), p.add, p.shape == 3 ? 3 : p.shape == 2 ? 2 : 0); i++; }
    for (size_t i = 0; i < traces.size();) { Trace& t = traces[i]; t.age += dt; if (t.age > .15f) { traces[i] = traces.back(); traces.pop_back(); continue; } float k = 1 - t.age / .15f; streak(t.a, t.b, .035f, fade(mixc(t.c, C(1, 1, 1), .5f), k)); streak(t.a, t.b, .1f, fade(t.c, k * .5f)); i++; }
}

static void drawViewmodel(const Game& g, float dt, float now) {
    if (g.me < 0 || g.autoplay) return; const Player& P = g.pl[g.me]; if (P.lives <= 0) return; g_recoil = tmax(0.0f, g_recoil - dt * 8);
    float sp = len(V(P.v.x, 0, P.v.z)); if (P.ground) g_bob += dt * sp * 1.6f; float bx = sinf(g_bob) * .012f * tmin(1.0f, sp / 5), by = fabsf(cosf(g_bob)) * .012f * tmin(1.0f, sp / 5);
    vec3 p = g_cam + g_cr * (.15f + bx) - g_cu * (.13f - by + g_recoil * .012f) + g_cf * (.34f - g_recoil * .04f); vec3 f = norm(g_cf + g_cu * (g_recoil * .15f) - g_cr * .04f);
    putInst(M_GUN, facing(f), V(.5f, .5f, .5f), p, C(1, 1, 1), 0, 0); putInst(M_HAND, ident(), V(.55f, .55f, .55f), p - g_cu * .055f + g_cf * .03f, C(1, 1, 1)); (void)now;
}

// ------------------------------------------------------------------ HUD
static const u8 HEART[7] = { 0x36, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 };
static void heart(Ui& u, float x, float y, int k, Col c) { for (int r = 0; r < 7; r++) for (int b = 0; b < 7; b++) if (HEART[r] >> (6 - b) & 1) u.rect(x + b * k, y + r * k, (float)k, (float)k, c); }
static void bigText(Ui& u, float cx, float y, const char* s, Col top, Col bot, float maxW, int kmax, float shake = 0) {
    int len_ = (int)strlen(s); int k = tmax(1, tmin(kmax, (int)(maxW / (len_ * 6)))); float w = (float)Ui::width(s, k); float sx = shake * sinf(g_menuT * 50), sy = shake * cosf(g_menuT * 43);
    for (int d = 0; d < 2; d++) u.grad(cx - w / 2 + sx + (d ? 0 : k * .5f), y + sy + (d ? 0 : k * .5f), s, d ? top : C(0, 0, 0, .8f), d ? bot : C(0, 0, 0, .8f), k);
}
static void hud(Game& g, float dt) {
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 400 ? 2 : 1; float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2), cy = floorf(H / 2); float el = (float)(g.now - g.phT0);
    const Player* mp = g.me >= 0 ? &g.pl[g.me] : 0;
    // crosshair
    if (mp && mp->lives > 0 && !g_menu) { Col c = C(1, 1, 1, .9f); u.rect(cx - 5, cy, 3, 1, c); u.rect(cx + 3, cy, 3, 1, c); u.rect(cx, cy - 5, 1, 3, c); u.rect(cx, cy + 3, 1, 3, c); u.rect(cx, cy, 1, 1, C(1, .3f, .3f)); }
    // popups
    for (size_t i = 0; i < pops.size();) { Pop& p = pops[i]; p.age += dt; if (p.age > 1.2f) { pops[i] = pops.back(); pops.pop_back(); continue; } float x, y; if (toScreen(p.p + V(0, p.age * 1.5f, 0), x, y)) u.textf(x, y, fade(p.c, tmin(1.0f, (1.2f - p.age) * 3)), k, 1, "%s", p.t); i++; }
    // name tags
    for (int i = 0; i < MAXP; i++) { const Player& P = g.pl[i]; if (!P.used || i == g.me || P.lives <= 0 || P.fallen) continue; float x, y; vec3 hp = P.rp + V(0, P.crouch ? 1.5f : 2.15f, 0); if (!toScreen(hp, x, y)) continue; float d = len(hp - g_cam); if (d > 40) continue;
        u.textf(x, y - 9, fade(pcol(i), .9f), 1, 1, "%s", P.name); if (g.phase == PH_PLAY || g.phase == PH_RESULT) { if (P.res == 1) u.textf(x, y - 19, C(.4f, 1, .4f), 1, 1, "OK!"); if (P.res == 2) u.textf(x, y - 19, C(1, .3f, .3f), 1, 1, "X"); } }
    // lives and score, top left
    if (mp) { for (int i = 0; i < START_LIVES; i++) heart(u, 8.0f * k + i * 9 * k, 8.0f * k, k, i < mp->lives ? C(1, .25f, .35f) : C(.2f, .2f, .25f, .6f)); u.textf(8.0f * k, 18.0f * k, C(1, .95f, .5f), k, 0, "score %d", mp->score); }
    u.textf(W - 8.0f * k, 8.0f * k, C(1, 1, 1, .9f), k, 2, "game %u", g.seq); u.textf(W - 8.0f * k, 18.0f * k, g.speed > 1.01f ? C(1, .6f, .2f) : C(.8f, .8f, .9f), k, 2, "speed x%.2f", g.speed);
    // player strip on the right
    { float y = 32.0f * k; int o[MAXP], n = 0; for (int i = 0; i < MAXP; i++) if (g.pl[i].used) o[n++] = i; bool full = g_key[VK_TAB] || g.phase == PH_OVER;
        if (full) for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) { const Player &a = g.pl[o[i]], &b = g.pl[o[j]]; if (b.lives * 1000 + b.score > a.lives * 1000 + a.score) { int t = o[i]; o[i] = o[j]; o[j] = t; } }
        float bw = full ? 150.0f * k : 92.0f * k, x0 = full ? cx - bw / 2 : W - bw - 6 * k; if (full) { y = H * .25f; u.rect(x0 - 6, y - 6, bw + 12, n * 11.0f * k + 12, C(0, 0, 0, .55f)); }
        for (int q = 0; q < n; q++) { int i = o[q]; const Player& P = g.pl[i]; Col c = P.lives > 0 ? pcol(i) : C(.5f, .5f, .55f); u.rect(x0, y, 3.0f * k, 7.0f * k, c); u.textf(x0 + 5 * k, y, P.lives > 0 ? C(1, 1, 1) : C(.6f, .6f, .65f), k, 0, "%.9s%s", P.name, P.bot ? "*" : "");
            if (full) u.textf(x0 + bw - 40 * k, y, C(1, .9f, .4f), k, 2, "%d", P.score); for (int h = 0; h < P.lives && h < 6; h++) u.rect(x0 + bw - (full ? 32 : 18) * k + h * 4 * k, y + 1, 3.0f * k, 5.0f * k, C(1, .3f, .4f));
            if ((g.phase == PH_PLAY || g.phase == PH_RESULT) && P.inMicro && !full) { if (P.res == 1) u.rect(x0 - 5 * k, y + 1, 3.0f * k, 5.0f * k, C(.3f, 1, .4f)); if (P.res == 2) u.rect(x0 - 5 * k, y + 1, 3.0f * k, 5.0f * k, C(1, .2f, .2f)); }
            y += 11.0f * k; } }
    const MicroInfo& mi = MICRO[g.id]; char word[48]; if (g.id == MG_COLOR) snprintf(word, sizeof word, "STAND ON %s", COLNAME[colorTarget(g.ms())]); else if (g.id == MG_COLORPOP) snprintf(word, sizeof word, "SHOOT %s", COLNAME[colorTarget(g.ms())]); else snprintf(word, sizeof word, "%s", mi.word);
    Col wt = C(1, 1, .5f), wb = C(1, .45f, .1f); if (g.id == MG_COLOR || g.id == MG_COLORPOP) { int c = colorTarget(g.ms()); wt = C(1, 1, 1); wb = C(COLRGB[c][0], COLRGB[c][1], COLRGB[c][2]); }
    switch (g.phase) {
    case PH_READY: { int n = 3 - (int)el; bigText(u, cx, H * .3f, n > 0 ? "GET READY" : "GO!", C(1, 1, 1), C(.4f, .8f, 1), W * .8f, 6, 0); if (n > 0) { char b[8]; snprintf(b, 8, "%d", n); bigText(u, cx, H * .5f, b, C(1, .9f, .3f), C(1, .4f, .1f), W, 8); } break; }
    case PH_INTRO: { float pop = tmin(1.0f, el * 6); int km = (int)(10 - 4 * pop); bigText(u, cx, H * .32f - 4 * km, word, wt, wb, W * .92f, km, 2 * (1 - pop) + 1); u.textf(cx, H * .32f + 42.0f * k, C(1, 1, 1, .9f), k, 1, "%s", mi.hint); break; }
    case PH_PLAY: { float d = g.playDur(), left = tmax(0.0f, d - el), fr = left / d; bigText(u, cx, 8.0f * k, word, wt, wb, W * .5f, 3 * k / 2 + 1, 0);
        if (g.id != MG_BOSS) { float bw = W * .6f, x0 = cx - bw / 2, y0 = H - 16.0f * k; u.rect(x0 - 2, y0 - 2, bw + 4, 6.0f * k + 4, C(0, 0, 0, .5f)); u.rect(x0, y0, bw * fr, 6.0f * k, mixc(C(1, .2f, .1f), C(1, .85f, .2f), fr)); float sx = x0 + bw * fr; for (int q = 0; q < 3; q++) u.rect(sx + rnd(-3, 3) * k, y0 + rnd(-3, 3) * k, 2.0f * k, 2.0f * k, C(1, rnd(.6f, 1), .3f));
            int n = (int)ceilf(left); if (n <= 3 && n > 0) { char b[4]; snprintf(b, 4, "%d", n); float fp = left - floorf(left); bigText(u, cx, H * .55f, b, C(1, 1, 1, .5f + fp * .5f), C(1, .4f, .2f, .5f + fp * .5f), W, 6 + (int)(fp * 3)); } }
        else { float bw = W * .5f, x0 = cx - bw / 2, y0 = 26.0f * k + 12; float fr2 = g.bossMax ? (float)g.bossHP / g.bossMax : 0; u.rect(x0 - 2, y0 - 2, bw + 4, 6.0f * k + 4, C(0, 0, 0, .6f)); u.rect(x0, y0, bw * fr2, 6.0f * k, C(.85f, .3f, 1)); u.textf(cx, y0 + 8 * k, C(1, 1, 1), k, 1, "%.0f", tmax(0.0f, d - el)); if (mp) for (int h = 0; h < 3; h++) u.rect(cx - 9 * k + h * 7 * k, y0 + 18 * k, 5.0f * k, 5.0f * k, h < 3 - mp->hitsTaken ? C(1, .4f, 1) : C(.2f, .2f, .2f, .6f)); }
        if (g.id == MG_POTATO && g.aux >= 0 && g.aux < MAXP) { if (g.aux == g.me) bigText(u, cx, H * .66f, "YOU HAVE THE BOMB!", C(1, 1, .4f), C(1, .2f, .1f), W * .8f, 3, 2); else u.textf(cx, H * .7f, C(1, .8f, .4f), k, 1, "%s has the bomb", g.pl[g.aux].name); }
        if (g.id == MG_SHOP) { int n = targetCount(g.ms()), left = 0; for (int q = 0; q < n; q++) if (!((g.popped | g.localPopped) >> q & 1)) left++; u.textf(cx, H * .7f, C(1, 1, 1), 2 * k, 1, "%d wares left", left); }
        if (g.id == MG_SPIN && mp) u.textf(cx, H * .7f, C(1, 1, 1), 2 * k, 1, "%.1f / 2 turns", tmin(2.0f, fabsf(mp->spinAcc) / (2 * PI)));
        if (g.id == MG_DONTLOOK && mp && mp->lookT > 0 && !mp->lf) u.rect(0, 0, W, H, C(.2f, 1, .3f, tmin(.5f, mp->lookT)));
        if (g.id == MG_SPAM && mp) u.textf(cx, H * .7f, C(1, 1, 1), 2 * k, 1, "%d / %d", tmin(mp->shots, SPAM_N), SPAM_N);
        if (g.id == MG_ONESHOT && mp) u.textf(cx, H * .7f, mp->shots ? C(.6f, .6f, .6f) : C(1, .9f, .3f), k, 1, mp->shots ? "no bullets" : "1 bullet");
        if (mp && mp->inMicro && mp->lf) bigText(u, cx, H * .42f, "X", C(1, .3f, .3f), C(.6f, 0, 0), W, 8, 2); else if (mp && mp->inMicro && mp->res == 1 && MICRO[g.id].kind == K_ACHIEVE) bigText(u, cx, H * .42f, "OK!", C(.6f, 1, .6f), C(.1f, .7f, .2f), W, 5); break; }
    case PH_RESULT: { if (mp && mp->inMicro) { bool ok = mp->res == 1; float pop = tmin(1.0f, el * 5); bigText(u, cx, H * .3f, ok ? "NICE!" : "FAIL!", ok ? C(.7f, 1, .7f) : C(1, .5f, .5f), ok ? C(.1f, .8f, .3f) : C(.8f, 0, .1f), W * .8f, (int)(12 - 4 * pop), ok ? 0 : 2); }
        int al = 0, ok = 0; for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].inMicro) { al++; if (g.pl[i].res == 1) ok++; } u.textf(cx, H * .3f + 70.0f * k, C(1, 1, 1), k, 1, "%d of %d made it", ok, al); break; }
    case PH_SPEEDUP: bigText(u, cx, H * .35f, "SPEED UP!", C(1, 1, .4f), C(1, .2f, .5f), W * .9f, 10, 3); u.textf(cx, H * .35f + 80.0f * k, C(1, 1, 1), 2 * k, 1, "x%.2f", g.speed); break;
    case PH_OVER: { const char* wn = g.winner >= 0 ? g.pl[g.winner].name : "nobody"; bool me = g.winner == g.me && g.me >= 0; char b[48]; snprintf(b, sizeof b, me ? "YOU WIN!" : "%s WINS!", wn); for (char* c = b; *c; c++) *c = (char)toupper((u8)*c);
        bigText(u, cx, H * .1f, b, C(1, 1, .5f), C(1, .4f, .1f), W * .9f, 8, 1); u.textf(cx, H * .85f, fade(C(1, 1, 1), .6f + .4f * sinf(g_menuT * 4)), k, 1, g.role == R_CLIENT ? "waiting for the host" : "space: play again    esc: menu");
        if (g.count() == 1 && mp) u.textf(cx, H * .85f - 12 * k, C(1, .9f, .4f), k, 1, "best %d", cfg.best); break; }
    }
    if (mp && mp->lives <= 0 && g.phase != PH_OVER) u.textf(cx, H - 30.0f * k, C(.8f, .8f, 1), k, 1, "out of lives - flying around as a ghost (space up, ctrl down)");
    if (g.role == R_CLIENT && g.connecting) u.textf(cx, H * .5f, C(1, 1, 1), k, 1, "%s", g.status); else if (g.statusT > 0) u.textf(cx, H - 44.0f * k, fade(C(1, .9f, .4f), tmin(1.0f, g.statusT)), k, 1, "%s", g.status);
}

// ------------------------------------------------------------------ menu
static void newLocal() { G.botSkill = cfg.skill; G.start(R_LOCAL, cfg.bots, cfg.name[0] ? cfg.name : "player"); g_menu = false; }
static void newHost() { G.botSkill = cfg.skill; G.start(R_HOST, cfg.bots, cfg.name[0] ? cfg.name : "player"); if (G.active) g_menu = false; }
static void updateMenu(float dt) {
    (void)dt; enum { RESUME, PLAY, HOST, JOIN, OPTIONS, RESTART, LEAVE, QUIT }; Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 400 ? 2 : 1; float W = (float)R.W, H = (float)R.H, x = floorf(W * .08f), y; POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale }; static POINT lastC; bool moved = c.x != lastC.x || c.y != lastC.y; lastC = c;
    u.rect(0, 0, W, H, C(0, 0, 0, G.active ? .5f : .15f)); float pulse = .5f + .5f * sinf(g_menuT * 3);
    int tk = 10 * k / 2 + 3; float wob = sinf(g_menuT * 2) * 3; u.grad(x + 4, floorf(H * .1f) + 4 + wob, "JJQUINT", C(0, 0, 0, .7f), C(0, 0, 0, .7f), tk); u.grad(x, floorf(H * .1f) + wob, "JJQUINT", mixc(C(1, 1, .4f), C(1, .6f, .9f), pulse), C(1, .3f, .1f), tk);
    u.text(x + 2, floorf(H * .1f) + tk * 8 + 8, "five seconds. one word. pop guns.", C(1, 1, 1, .9f), k); y = floorf(H * .42f);
    char it[16][96]; int id[16], n = 0; auto add = [&](int i, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(it[n], 96, f, a); va_end(a); id[n++] = i; }; static const char* SK[3] = { "sleepy", "normal", "sharp" }; const char* cur = ((int)(g_menuT * 2) & 1) ? "_" : " ";
    if (g_page == 0) { if (G.active) add(RESUME, "back to the party"); add(PLAY, "play with %d bot%s", cfg.bots, cfg.bots == 1 ? "" : "s"); add(HOST, "host online (port %d)", NET_PORT); add(JOIN, "join  %s%s", cfg.ip, g_edit == JOIN ? cur : ""); if (G.active && G.role != R_CLIENT) add(RESTART, "restart the match"); add(OPTIONS, "settings"); if (G.active) add(LEAVE, "leave"); add(QUIT, "quit"); }
    else { add(100, "name            %s%s", cfg.name, g_edit == 100 ? cur : ""); add(101, "bots            < %d >", cfg.bots); add(102, "bot skill       < %s >", SK[cfg.skill]); add(103, "mouse speed     < %.1f >", cfg.sens); add(104, "invert mouse    < %s >", cfg.invert ? "yes" : "no"); add(105, "field of view   < %d >", cfg.fov);
        add(106, "volume          < %d >", cfg.volume); add(107, "music           < %d >", cfg.music); add(108, "pixels          < %d lines >", cfg.lines); add(109, "fullscreen      < %s >", cfg.fullscreen ? "yes" : "no"); add(110, "vsync           < %s >", cfg.vsync ? "on" : "off"); add(111, "done"); }
    if (g_sel >= n) g_sel = 0; int go = 0, lr = 0; float lh = 12.0f * k;
    for (int i = 0; i < n; i++) if (c.x >= x - 8 && c.x < x + 240 * k && c.y >= y + i * lh - 3 && c.y < y + i * lh + lh - 3) { if (moved && g_edit < 0 && g_sel != i) { g_sel = i; A.ui(S_UI, .1f); } if (g_mbHit[0]) { g_sel = i; if (g_edit >= 0) g_edit = -1; go = 1; if (g_page == 1 && id[i] > 100 && id[i] < 111) { go = 0; lr = c.x < x + 17 * 6 * k ? -1 : 1; } } if (g_mbHit[1] && g_page == 1) lr = -1; }
    if (g_edit >= 0) {
        char* t = g_edit == JOIN ? cfg.ip : cfg.name; size_t mx = g_edit == JOIN ? 40 : 15; for (int i = 0; i < g_typedN; i++) { size_t l = strlen(t); if (l < mx && (g_edit == 100 || g_typed[i] != ' ')) { t[l] = g_typed[i]; t[l + 1] = 0; } } if (g_hit[VK_BACK] && t[0]) t[strlen(t) - 1] = 0;
        if (g_hit['V'] && g_key[VK_CONTROL] && OpenClipboard(g_wnd)) { HANDLE h = GetClipboardData(CF_TEXT); const char* s = h ? (const char*)GlobalLock(h) : 0; if (s) { size_t l = 0; for (; s[l] && l < mx && s[l] > 32 && s[l] < 127; l++) t[l] = s[l]; t[l] = 0; GlobalUnlock(h); } CloseClipboard(); }
        if (g_hit[VK_ESCAPE]) g_edit = -1; else if (g_hit[VK_RETURN]) { bool j = g_edit == JOIN; g_edit = -1; saveCfg(); if (j) G.startJoin(cfg.ip, cfg.name[0] ? cfg.name : "player"); }
    } else {
        if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_UI, .1f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_UI, .1f); } if (g_hit[VK_LEFT] || g_hit['A']) lr = -1; if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) go = 1;
        if (g_hit[VK_ESCAPE]) { if (g_page) { g_page = 0; g_sel = 0; saveCfg(); } else if (G.active) g_menu = false; else if (G.connecting) G.leave(); } int s = id[g_sel]; if (go || lr) A.ui(S_UI, .2f, 1.5f);
        if (go) { if (s == RESUME) g_menu = false; if (s == PLAY) newLocal(); if (s == HOST) newHost(); if (s == JOIN || s == 100) { g_edit = s; g_typedN = 0; } if (s == OPTIONS) { g_page = 1; g_sel = 0; } if (s == RESTART) { G.rematch(); g_menu = false; } if (s == LEAVE) { G.leave(); g_sel = 0; } if (s == QUIT) g_quit = true; if (s == 111) { g_page = 0; g_sel = 0; saveCfg(); } if (s > 100 && s < 111) lr = 1; }
        if (lr) { if (s == 101) cfg.bots = (int)clampf((float)cfg.bots + lr, 0, 7); if (s == 102) cfg.skill = (cfg.skill + lr + 3) % 3; if (s == 103) cfg.sens = clampf(cfg.sens + lr * .1f, .1f, 5); if (s == 104) cfg.invert ^= 1; if (s == 105) cfg.fov = (int)clampf(cfg.fov + lr * 5.0f, 55, 100);
            if (s == 106) cfg.volume = (int)clampf(cfg.volume + lr * 5.0f, 0, 100); if (s == 107) cfg.music = (int)clampf(cfg.music + lr * 10.0f, 0, 100);
            if (s == 108) { static const int L[4] = { 240, 300, 360, 480 }; int i = 0; while (i < 3 && L[i] != cfg.lines) i++; cfg.lines = L[(i + lr + 4) % 4]; R.targetLines = cfg.lines; R.dirty = true; } if (s == 109) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 110) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } }
    }
    A.volume = cfg.volume / 100.0f; A.music = cfg.music / 100.0f; if (g_sel >= n) g_sel = 0;
    for (int i = 0; i < n; i++) { bool on = i == g_sel; if (on) { u.rect(x - 10 * k, y + i * lh + 1, 4.0f * k, 5.0f * k, C(1, .85f, .2f)); u.rect(x - 4, y + i * lh - 2, 230.0f * k, lh - 1, C(1, .4f, .6f, .35f)); } u.text(x, y + i * lh, it[i], on ? C(1, 1, 1) : C(.85f, .85f, .95f, .85f), k); }
    if (g_page == 0) { float yy = H - 34 * k; u.text(x, yy, "wasd move, mouse look, left click shoot, space jump, ctrl or c crouch", C(1, 1, 1, .85f), k); u.text(x, yy + 10 * k, "do what the word says before the fuse burns out. fail and lose a heart.  tab scores  f11 window", C(1, 1, 1, .85f), k); }
    if (G.statusT > 0) u.text(x, y + n * lh + 10 * k, G.status, C(1, .9f, .4f), k);
    { float mx = floorf((float)g_cursor.x / R.scale), my = floorf((float)g_cursor.y / R.scale); u.rect(mx, my, 1, 7, C(1, 1, 1)); u.rect(mx, my, 5, 1, C(1, 1, 1)); u.rect(mx + 1, my + 1, 3, 3, C(1, .4f, .6f)); }
}

// ------------------------------------------------------------------ self test (no window, no GPU)
static int selfTest() {
    int bad = 0; auto ck = [&](bool ok, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, 400, f, a); va_end(a); LOG("%s  %s", ok ? "pass" : "FAIL", b); if (!ok) bad++; };
    {   // a player stands, walks off the edge and falls
        Game g; g.start(R_LOCAL, 0, "t"); std::vector<Box> sol; Inp in = {}; in.yaw = 0; for (int i = 0; i < 60; i++) g.movePlayer(0, in, 1 / 60.0f, sol); float y0 = g.pl[0].p.y; in.wish = norm(g.pl[0].p) ; in.wish.y = 0; in.wish = norm(in.wish);
        for (int i = 0; i < 400; i++) g.movePlayer(0, in, 1 / 60.0f, sol); ck(fabsf(y0) < .001f && g.pl[0].p.y < -3, "stands on the floor (y %.3f) and falls off the edge (y %.1f)", y0, g.pl[0].p.y); }
    {   // stairs can be walked up
        Game g; g.start(R_LOCAL, 0, "t"); g.id = MG_CLIMB; g.phase = PH_PLAY; g.seed = 7; g.nPart = 2; std::vector<Box> sol; g.solids(sol); MState m = g.ms(); Box b0 = stairBox(m, 0, 0); vec3 c0 = (b0.lo + b0.hi) * .5f; g.pl[0].p = V(c0.x, 0, c0.z) - norm(V(c0.x, 0, c0.z)) * 2.0f;
        for (int f = 0; f < 600; f++) { int step = (int)clampf(floorf(g.pl[0].p.y / .5f + .05f) + 1, 0, 6); if (g.pl[0].p.y < .1f) step = 0; Box b = stairBox(m, 0, step); vec3 c = (b.lo + b.hi) * .5f; Inp in = {}; in.wish = g.goTo(g.pl[0], c, .4f); g.movePlayer(0, in, 1 / 60.0f, sol); }
        ck(g.pl[0].p.y > 3.3f, "walking up a staircase reaches the top (y %.2f)", g.pl[0].p.y); }
    {   // eight bots play a whole match
        Game g; g.botSkill = 1; g.start(R_LOCAL, 8, 0); int played[MG_COUNT] = {}, won[MG_COUNT] = {}, lost[MG_COUNT] = {}; int lastPh = -1; float simT = 0;
        for (int f = 0; f < 60 * 60 * 25 && g.phase != PH_OVER; f++) { g.update(1 / 60.0f, 0); simT += 1 / 60.0f; g.ev.clear(); if (g.phase == PH_RESULT && lastPh != PH_RESULT) { played[g.id]++; for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].inMicro) { if (g.pl[i].res == 1) won[g.id]++; else lost[g.id]++; } } lastPh = g.phase; }
        int kinds = 0, unwon = 0; bool allWin = true; char line[1200]; int at = 0; for (int i = 0; i < MG_COUNT; i++) if (played[i]) { kinds++; at += snprintf(line + at, sizeof line - at, "%s %d/%d  ", MICRO[i].word, won[i], won[i] + lost[i]); if (!won[i] && won[i] + lost[i] >= 5 && ++unwon > 1) allWin = false; }
        LOG("  per game, wins/attempts: %s", line); bool sane = true; for (int i = 0; i < MAXP; i++) if (g.pl[i].used && !(fabsf(g.pl[i].p.x) < 1000 && fabsf(g.pl[i].p.y) < 1000)) sane = false;
        ck(g.phase == PH_OVER && kinds >= 10 && allWin && sane, "8 bots finish a match in %.0f s over %u games, %d kinds played, all but %d won by someone, winner %s", simT, g.seq, kinds, unwon, g.winner >= 0 ? g.pl[g.winner].name : "-"); }
    {   // every microgame can be won by a sharp bot alone (forced in turn)
        char line[1200]; int at = 0; bool ok = true;
        for (int id = 0; id < MG_COUNT; id++) { if (MICRO[id].pvp) continue; int w = 0, n = 0; for (int rep = 0; rep < 6; rep++) { Game g; g.botSkill = 2; g.start(R_LOCAL, 2, 0); g.rng = 1000 + rep * 77 + id; g.update(1 / 60.0f, 0); g.now = 3.1; g.phT0 = 0;
                g.forceId = id; g.startMicro();
                for (int f = 0; f < 60 * 30 && g.phase != PH_RESULT; f++) { g.update(1 / 60.0f, 0); g.ev.clear(); } for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].inMicro) { n++; if (g.pl[i].res == 1) w++; } }
            at += snprintf(line + at, sizeof line - at, "%s %d/%d  ", MICRO[id].word, w, n); if (w == 0) ok = false; }
        LOG("  sharp bots: %s", line); ck(ok, "sharp bots can win every non-versus microgame"); }
    {   // host and client in one process, talking over real loopback UDP
        static Game Hs, Cl; Hs.botSkill = 1; Hs.start(R_HOST, 2, "host"); Cl.startJoin("127.0.0.1", "client"); Inp idle = {}; auto tick = [&](int n, const Inp* ci) { for (int i = 0; i < n; i++) { Hs.update(1 / 60.0f, &idle); Cl.update(1 / 60.0f, ci ? ci : &idle); Hs.ev.clear(); Cl.ev.clear(); Sleep(1); } };
        tick(180, 0); ck(Cl.active && Cl.me == 3 && Hs.pl[3].used && !strcmp(Hs.pl[3].name, "client") && !strcmp(Cl.pl[0].name, "host") && Cl.pl[1].bot, "client joined as player %d and sees the host and the bots", Cl.me);
        ck(fabs(Cl.now - Hs.now) < .1, "client clock follows the host (%.3f vs %.3f)", Cl.now, Hs.now);
        // the client walks; the host sees it
        Inp walk = {}; walk.wish = V(1, 0, 0); walk.yaw = Cl.pl[Cl.me].yaw; tick(60, &walk); ck(len(Hs.pl[3].p - Cl.pl[3].p) < .6f && fabsf(Hs.pl[3].p.x - Hs.pl[3].rp.x) < 2, "host sees the client where it is (off by %.2f m)", len(Hs.pl[3].p - Cl.pl[3].p));
        // force a balloon game and let the client pop one
        int guard = 0; Hs.forceId = MG_SHOOT; Hs.startMicro();
        while (Hs.phase != PH_PLAY && guard++ < 2000) tick(1, 0); tick(10, 0);
        ck(Cl.id == MG_SHOOT && Cl.phase == PH_PLAY && Cl.seq == Hs.seq, "client is playing the same microgame (%s, game %u/%u)", MICRO[Cl.id].word, Cl.seq, Hs.seq);
        int tk = 0; { int n = targetCount(Cl.ms()); float bd = 1e9f; for (int k = 0; k < n; k++) { if ((Cl.popped | Hs.popped) >> k & 1) continue; Tgt q; targetAt(Cl.ms(), k, Cl.microT(), q); float dd = len(q.p - Cl.eyePos(Cl.me)); if (dd < bd) { bd = dd; tk = k; } } }
        Tgt tg; targetAt(Cl.ms(), tk, Cl.microT(), tg); vec3 e = Cl.eyePos(Cl.me); vec3 d = norm(tg.p - e); Inp aim = {}; aim.yaw = atan2f(d.x, -d.z); aim.pitch = asinf(d.y); aim.fire = true; tick(1, &aim); aim.fire = false; tick(20, &aim);
        ck((Hs.popped >> tk & 1) && Hs.pl[3].hostWon && (Cl.popped >> tk & 1), "the client's shot pops balloon %d on the host (popped %x, won %d)", tk, Hs.popped, (int)Hs.pl[3].hostWon);
        while (Hs.phase == PH_PLAY && guard++ < 4000) tick(1, 0); tick(5, 0); ck(Cl.pl[3].res == 1 && Hs.pl[3].score >= 1, "client gets the win and a point (res %d, score %d)", Cl.pl[3].res, Hs.pl[3].score);
        sockaddr_in to; resolveHost("127.0.0.1", to); static Socket junk; junk.start(0); for (int i = 0; i < 20000; i++) { Msg m; m.w32(NET_MAGIC); m.w8(i % 5 == 0 ? P_HELLO : P_DATA); int n = rnd32(g_rng) % 300; for (int k = 0; k < n; k++) m.w8(rnd32(g_rng)); junk.send(to, m); if (i % 200 == 0) tick(1, 0); } tick(120, 0);
        int people = 0; for (int i = 0; i < MAXP; i++) if (Hs.pl[i].used && !Hs.pl[i].bot) people++;
        ck(Hs.active && Cl.active && people <= 8, "host survives 20000 junk packets and keeps the client (%d humans listed)", people); Cl.leave(); tick(10, 0); ck(!Hs.pl[3].used, "host notices the client leaving"); Hs.leave();
    }
    { InitializeCriticalSection(&A.cs); A.volume = .8f; A.music = 1; A.reset(); A.mode = 1; A.synth(); bool fin = true; for (int i = 0; i < S_COUNT; i++) { if (A.snd[i].empty()) fin = false; for (float x : A.snd[i]) if (!(fabsf(x) <= 1.001f)) fin = false; } static short b[Audio::N * 2]; double e = 0; for (int i = 0; i < 300; i++) { A.mixInto(b); for (int k = 0; k < Audio::N * 2; k++) e += (double)b[k] * b[k]; } e = sqrt(e / (300.0 * Audio::N * 2)); ck(fin && e > 300 && e < 15000, "sounds are finite, the band plays at rms %.0f", e); }
    LOG(bad ? "SELFTEST: %d FAILED" : "SELFTEST: all passed", bad); return bad;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; int argc = __argc; char** argv = __argv; auto arg = [&](const char* n) { for (int i = 1; i < argc; i++) if (!strcmp(argv[i], n)) return i; return 0; }; auto val = [&](const char* n, const char* d) { int i = arg(n); return i && i + 1 < argc ? (const char*)argv[i + 1] : d; };
    char lp[MAX_PATH + 64]; const char* lg = val("--log", "jjquint.log"); if (strchr(lg, ':')) snprintf(lp, sizeof lp, "%s", lg); else snprintf(lp, sizeof lp, "%s%s", g_dir, lg); g_log = fopen(lp, "w"); g_quiet = arg("--quiet") != 0; WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); g_rng = (u32)GetTickCount() | 1;
    if (arg("--selftest")) { g_rng = 12345; int r = selfTest(); WSACleanup(); return r; }
    loadCfg(); if (arg("--windowed")) cfg.fullscreen = 0; int ww = 1280, wh = 720; sscanf(val("--size", "1280x720"), "%dx%d", &ww, &wh);
    typedef BOOL(WINAPI* DpiFn)(HANDLE); DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4); timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = 0; wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "jjquint"; RegisterClassExA(&wc); RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "jjquint", "JJQUINT", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); ShowWindow(g_wnd, SW_SHOW); if (cfg.fullscreen) setFullscreen(true);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    R.init(g_wnd, hi, arg("--validate") != 0, cfg.vsync != 0, cfg.lines); if (!arg("--mute")) A.init(cfg.volume / 100.0f); else { A.ok = false; A.volume = 0; A.reset(); } A.music = cfg.music / 100.0f;
    int maxFrames = atoi(val("--frames", "0")); const char* shot = val("--shot", 0); float fixedDt = (float)atof(val("--dt", "0")); int force = arg("--micro") ? atoi(val("--micro", "0")) : -1; float skipTo = (float)atof(val("--at", "0"));
    Demo.autoplay = true; Demo.botSkill = 1; Demo.start(R_LOCAL, 6, 0);
    if (arg("--play")) newLocal(); if (arg("--host")) newHost(); if (arg("--join")) G.startJoin(val("--join", "127.0.0.1"), cfg.name);
    if (force >= 0) { G.autoplay = arg("--watch") != 0; G.botSkill = 2; G.start(R_LOCAL, 5, "you"); g_menu = false; G.now = 3.05; G.phT0 = 0; G.forceId = force; G.startMicro(); if (!arg("--keep")) G.forceId = -1; G.ev.clear(); }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); int frame = 0; double acc = 0; int accN = 0; bool wasActive = G.active;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typedN = 0; g_wheel = 0; g_mdx = g_mdy = 0; MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); }
        if (g_resized) { g_resized = false; R.dirty = true; g_captured = false; } QueryPerformanceCounter(&t1); double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart; t0 = t1; acc += el; accN++; if (acc > .5) { g_fps = (float)(accN / acc); acc = 0; accN = 0; }
        float dt = fixedDt > 0 ? fixedDt : clampf((float)el, .0001f, .05f); g_menuT += dt;
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); } if (g_hit[VK_F3]) g_stats = !g_stats;
        if (!wasActive && G.active) { g_menu = false; g_page = 0; g_edit = -1; } if (wasActive && !G.active) { g_menu = true; g_page = 0; g_sel = 0; } wasActive = G.active; if (!G.active) g_menu = true;
        bool play = G.active && !g_menu && maxFrames == 0; if (play && g_hit[VK_ESCAPE]) { g_menu = true; play = false; g_page = 0; g_sel = 0; g_hit[VK_ESCAPE] = false; }
        capture(play && g_focus); if (!g_focus) { g_mdx = g_mdy = 0; }
        F.clear(); Game& g = G.active ? G : Demo;
        // ---- controls
        Inp in = {}; if (G.active && G.me >= 0) { const Player& P = G.pl[G.me];
            if (play) { g_yaw = wrapAngle(g_yaw + g_mdx * .0022f * cfg.sens); g_pitch = clampf(g_pitch - g_mdy * .0022f * cfg.sens * (cfg.invert ? -1 : 1), -1.5f, 1.5f); }
            vec3 f = V(sinf(g_yaw), 0, -cosf(g_yaw)), rt = V(cosf(g_yaw), 0, sinf(g_yaw)); vec3 w = V(0, 0, 0); if (play) { if (g_key['W']) w += f; if (g_key['S']) w -= f; if (g_key['D']) w += rt; if (g_key['A']) w -= rt; }
            in.wish = len(w) > .1f ? norm(w) : V(0, 0, 0); in.jump = play && g_key[VK_SPACE]; in.crouch = play && (g_key[VK_CONTROL] || g_key['C'] || g_key[VK_SHIFT]); in.fire = play && g_mbHit[0]; in.fireHeld = play && g_mb[0]; in.yaw = g_yaw; in.pitch = g_pitch;
            if (G.phase == PH_OVER && play && g_hit[VK_SPACE] && G.role != R_CLIENT) G.rematch();
            if (!play && !G.autoplay) { in.yaw = P.yaw; in.pitch = P.pitch; }
            static u32 lastSeq = 0xffffffff; if (G.seq != lastSeq && G.phase == PH_READY) { lastSeq = G.seq; } }
        bool frozen = G.active && g_menu && G.role == R_LOCAL && maxFrames == 0; if (!frozen && (G.active || G.connecting)) G.update(dt, G.me >= 0 ? &in : 0); if (!G.active) { Demo.update(dt, 0); }
        if (skipTo > 0 && frame == 0 && G.active) { for (float tt = 0; tt < skipTo; tt += 1 / 60.0f) G.update(1 / 60.0f, &in); G.ev.clear(); }
        if (G.active && G.phase == PH_OVER && G.count() == 1 && G.me >= 0 && G.pl[G.me].score > cfg.best) { cfg.best = G.pl[G.me].score; saveCfg(); }
        // ---- camera
        float t = (float)g.now; vec3 eye;
        if (G.active && G.me >= 0 && !G.autoplay) { const Player& P = G.pl[G.me]; if (!play) { g_yaw = P.yaw; g_pitch = P.pitch; } g_eyeH = damp(g_eyeH, eyeH(P.crouch), 18, dt); eye = P.p + V(0, P.lives > 0 ? g_eyeH : 0, 0); if (P.fallen) eye = V(0, -20, 0); }
        else { g_orbit += dt * .12f; vec3 c = V(cosf(g_orbit) * 19, 7.5f + sinf(g_orbit * .7f) * 2, sinf(g_orbit) * 19); eye = c; vec3 d = norm(V(0, 1.5f, 0) - c); g_yaw = atan2f(d.x, -d.z); g_pitch = asinf(d.y); }
        if (g_shake > 0) { eye = eye + V(sinf(t * 71), sinf(t * 83), sinf(t * 67)) * (.06f * g_shake); }
        vec3 cf = dirFrom(g_yaw, g_pitch), cr = norm(cross(cf, V(0, 1, 0))), cu = cross(cr, cf); g_cam = eye; g_cf = cf; g_cr = cr; g_cu = cu; g_ty = tanf(cfg.fov * .5f * PI / 180); g_tx = g_ty * R.W / R.H;
        F.view.cam = eye; F.view.f = cf; F.view.r = cr; F.view.u = cu; F.view.tx = g_tx; F.view.ty = g_ty; F.view.zn = .05f; F.view.zf = 400; F.moon = norm(V(-.5f, .55f, -.65f));
        { const float* P = PAL[(g.seq * 5 + (g.phase == PH_READY || g.phase == PH_OVER ? 3 : 0)) % 8]; static vec3 s0 = V(.25f, .45f, 1), s1 = V(1, .65f, .85f); float k = 1 - expf(-dt * 3); s0 = mix(s0, V(P[0], P[1], P[2]), k); s1 = mix(s1, V(P[3], P[4], P[5]), k); F.sky0 = s0; F.sky1 = s1; }
        F.spin = g_menuT * (.3f + .5f * (g.speed - 1)) * (g.phase == PH_SPEEDUP ? 4.f : 1.f);
        // ---- music
        A.mode = G.active ? 1 : 0; A.bpm = G.active ? (g.phase == PH_OVER ? 100 : 118 * g.speed * (g.id == MG_BOSS && g.phase == PH_PLAY ? 1.1f : 1)) : 104.0f;
        // ---- picture
        handleEvents(g, G.active); g_shake = tmax(0.0f, g_shake - dt * 3); g_flash = tmax(0.0f, g_flash - dt * 3); g_hurt = tmax(0.0f, g_hurt - dt * 2); g_warp = tmax(0.0f, g_warp - dt * .6f);
        drawArena(g, g_menuT); drawMicro(g, g_menuT); drawPlayers(g, g_menuT); drawViewmodel(g, dt, g_menuT); drawFx(dt);
        F.time = g_menuT; F.flash = g_flash; F.hurt = g_hurt; F.warp = g.phase == PH_SPEEDUP ? .6f + .4f * sinf(g_menuT * 3) : g_warp * .5f; F.black = 0; F.trail = g.phase == PH_SPEEDUP ? .5f : 0;
        if (G.active && !g_menu) hud(G, dt); else pops.clear();
        if (g_menu) updateMenu(dt);
        if (g_stats) { Ui u = { &F.ui, R.W, R.H }; u.textf(4, R.H - 10.0f, C(1, 1, .5f), 1, 0, "%.0f fps  gpu %.2f ms  %s", g_fps, R.gpuMs, R.props.deviceName); }
        if (shot && maxFrames && frame == maxFrames - 1) snprintf(R.shotPath, sizeof R.shotPath, "%s.png", shot); if (g_hit[VK_F12]) { static int sn; snprintf(R.shotPath, sizeof R.shotPath, "%sjjquint_%u_%d.png", g_dir, (u32)GetTickCount(), sn++); }
        R.draw(F); frame++; if (maxFrames && frame >= maxFrames) g_quit = true; if (IsIconic(g_wnd)) Sleep(15);
    }
    LOG("ran %d frames, gpu %.2f ms, validation errors %d", frame, R.gpuMs, g_validationErrors);
    capture(false); if (!maxFrames) saveCfg(); G.leave(); A.shutdown(); R.shutdown(); DestroyWindow(g_wnd); WSACleanup(); timeEndPeriod(1); LOG("clean exit"); if (g_log) fclose(g_log); return g_validationErrors ? 2 : 0;
}
