// PERMIT DENIED - the county said no to your shed. So you put a plow on your riding mower.
// Smash the town block by block, earn cash, upgrade the mower into a monster, and flatten a whole city.
// Raw Win32 + Vulkan + waveOut, no libraries.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <string>
#include "world.h"
#include "ui.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "PERMIT DENIED", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings and the save
struct Config { int volume, music, fullscreen, lines, shake; float sens; };
static Config cfg = { 80, 60, 1, 360, 1, 1.0f };
static char g_data[MAX_PATH];
static void chooseDataDir() {
    snprintf(g_data, MAX_PATH, "%s", g_dir); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%sexpland.cfg", g_dir); FILE* f = fopen(p, "a"); if (f) { fclose(f); return; }
    const char* ad = getenv("APPDATA"); if (!ad || !*ad) return; snprintf(g_data, MAX_PATH, "%s\\PermitDenied\\", ad); CreateDirectoryA(g_data, 0);
}
static FILE* openSafe(const char* path, char* tmp) { snprintf(tmp, MAX_PATH, "%s.tmp", path); return fopen(tmp, "w"); }
static void closeSafe(FILE* f, const char* path, const char* tmp) { bool ok = fflush(f) == 0 && !ferror(f); fclose(f); if (ok) MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); else DeleteFileA(tmp); }
static void loadCfg() {
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%sexpland.cfg", g_data); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
        if (!strcmp(k, "volume")) cfg.volume = atoi(v); if (!strcmp(k, "music")) cfg.music = atoi(v); if (!strcmp(k, "fullscreen")) cfg.fullscreen = atoi(v);
        if (!strcmp(k, "lines")) cfg.lines = atoi(v); if (!strcmp(k, "shake")) cfg.shake = atoi(v); if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); if (cfg.lines != 270 && cfg.lines != 540) cfg.lines = 360; cfg.fullscreen &= 1; cfg.shake &= 1; cfg.sens = clampf(cfg.sens, .2f, 3);
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH], tp[MAX_PATH]; snprintf(p, MAX_PATH, "%sexpland.cfg", g_data); FILE* f = openSafe(p, tp); if (!f) return; fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nlines %d\nshake %d\nsens %.2f\n", cfg.volume, cfg.music, cfg.fullscreen, cfg.lines, cfg.shake, cfg.sens); closeSafe(f, p, tp); }

enum { U_BLADE, U_ENGINE, U_ARMOR, U_FUEL, U_TURBO, U_COUNT };
static const int MAXT = 6;
struct SaveData { double cash; int tier[U_COUNT]; int unlocked; int cleared[4]; std::string flat[4]; int seenIntro, ended; double earned; int flattened, runs; };
static SaveData SV;
static void resetSave() { SV.cash = 0; for (int i = 0; i < U_COUNT; i++) SV.tier[i] = 0; SV.unlocked = 0; for (int i = 0; i < 4; i++) { SV.cleared[i] = 0; SV.flat[i].clear(); } SV.seenIntro = SV.ended = 0; SV.earned = 0; SV.flattened = SV.runs = 0; }
static void loadSave() {
    resetSave(); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%sexpland.sav", g_data); FILE* f = fopen(p, "r"); if (!f) return; char l[4096], k[32]; int i; char s[4000];
    while (fgets(l, sizeof l, f)) {
        if (sscanf(l, "cash %lf", &SV.cash) == 1) continue; if (sscanf(l, "earned %lf", &SV.earned) == 1) continue;
        if (sscanf(l, "%31s %d %3999s", k, &i, s) == 3) { if (!strcmp(k, "tier") && i >= 0 && i < U_COUNT) SV.tier[i] = (int)clampf((float)atoi(s), 0, MAXT); if (!strcmp(k, "cleared") && i >= 0 && i < 4) SV.cleared[i] = atoi(s); if (!strcmp(k, "flat") && i >= 0 && i < 4) SV.flat[i] = s[0] == '-' ? "" : s; continue; }
        if (sscanf(l, "%31s %d", k, &i) == 2) { if (!strcmp(k, "unlocked")) SV.unlocked = (int)clampf((float)i, 0, 3); if (!strcmp(k, "intro")) SV.seenIntro = i; if (!strcmp(k, "ended")) SV.ended = i; if (!strcmp(k, "flattened")) SV.flattened = i; if (!strcmp(k, "runs")) SV.runs = i; }
    }
    fclose(f);
}
static void writeSave() {
    if (g_quiet) return; char p[MAX_PATH], tp[MAX_PATH]; snprintf(p, MAX_PATH, "%sexpland.sav", g_data); FILE* f = openSafe(p, tp); if (!f) return;
    fprintf(f, "cash %.0f\nearned %.0f\nunlocked %d\nintro %d\nended %d\nflattened %d\nruns %d\n", SV.cash, SV.earned, SV.unlocked, SV.seenIntro, SV.ended, SV.flattened, SV.runs);
    for (int i = 0; i < U_COUNT; i++) fprintf(f, "tier %d %d\n", i, SV.tier[i]); for (int i = 0; i < 4; i++) fprintf(f, "cleared %d %d\nflat %d %s\n", i, SV.cleared[i], i, SV.flat[i].empty() ? "-" : SV.flat[i].c_str());
    closeSafe(f, p, tp);
}

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_captured, g_quit, g_cursorMoved; static float g_mx, g_my; static int g_wheel; static POINT g_cursor;
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; g_mx = g_my = 0; }
static void capture(bool on) {
    if (on == g_captured) { if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); } return; } g_captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); while (ShowCursor(FALSE) >= 0) {} } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } g_mx = g_my = 0;
}
static bool g_lostFocus;
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); g_lostFocus = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; if (!(lp & (1 << 30))) g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; if (p.x != g_cursor.x || p.y != g_cursor.y) g_cursorMoved = true; g_cursor = p; return 0; }
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } break; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static WINDOWPLACEMENT old = { sizeof(WINDOWPLACEMENT) }; static bool cur = false, have = false;
    if (on && !cur) have = GetWindowPlacement(g_wnd, &old) != 0; if (on == cur) return; cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); if (have) SetWindowPlacement(g_wnd, &old); SetWindowPos(g_wnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED); }
}

// ------------------------------------------------------------------ the machine
static const char* UNAME[U_COUNT] = { "BLADE", "ENGINE", "ARMOR", "FUEL TANK", "TURBO" };
static const float BLADE_P[7] = { 12, 28, 60, 130, 280, 600, 1300 };
static const float ENGINE_V[7] = { 7, 8.5f, 10, 11.5f, 13, 14.5f, 16 };
static const float ARMOR_HP[7] = { 100, 170, 280, 450, 700, 1100, 1700 };
static const float FUEL_S[7] = { 60, 75, 90, 110, 130, 155, 185 };
static const float TURBO_S[7] = { 0, 2, 3, 4, 5, 6.5f, 8 };
static const float COST[6] = { 1500, 5000, 16000, 50000, 150000, 450000 };
static const float UMULT[U_COUNT] = { 1.0f, .8f, .7f, .6f, .9f };
static double upCost(int u) { int t = SV.tier[u]; return t >= MAXT ? 0 : floor(COST[t] * UMULT[u] / 50) * 50; }
static int tierOf(int u) { return SV.tier[u]; }
static float vScale() { return 1 + .16f * tierOf(U_BLADE) + .09f * tierOf(U_ARMOR) + .05f * tierOf(U_ENGINE); }
static float bladeHW() { return (.5f + .06f * tierOf(U_BLADE)) * vScale(); }
static float bladeH() { return (.5f + .08f * tierOf(U_BLADE)) * vScale(); }
static float bladeD() { return .25f * vScale(); }
static float bodyHL() { return .85f * vScale(); }
static float bodyHW() { return .58f * vScale(); }
static float bodyH() { return 1.5f * vScale(); }
static const char* machineName() {
    int s = 0; for (int i = 0; i < U_COUNT; i++) s += SV.tier[i];
    static const char* N[] = { "RIDING MOWER", "MOWER WITH A PLOW", "THE LAWN RANGER", "MOW-DOZER", "THE SHED TAKER", "ARMORED MOWER", "THE GRUDGE", "MOWZILLA" };
    return N[tmin(7, s * 7 / (U_COUNT * MAXT) + (s > 0 ? 1 : 0))];
}

static Renderer R; static Audio A; static FrameDesc F; static Zone Z;
enum { ST_TITLE, ST_STORY, ST_GARAGE, ST_RUN, ST_RESULT, ST_ENDING };
static int g_state = ST_TITLE, g_zoneSel = 0, g_sel = 0, g_optSel = 0; static float g_t, g_stT; static bool g_paused, g_options; static int g_pauseSel;
static bool g_bot; static float g_fade = 1;

struct Veh { float x, z, y, yaw, speed, armor, fuel, turbo; bool turboOn, contact; float wheel, pitchV, rollV, hitT, steerV, thr, sputter; } P;
struct Cop { float x, z, yaw, speed, hp, maxhp; int type; bool dead; float deadT, stuckT, turnDir, hitCD; };
static std::vector<Cop> g_cops; static float g_copSpawnT;
static const float COP_HP[4] = { 30, 80, 260, 800 }, COP_DMG[4] = { 6, 10, 18, 30 }, COP_V[4] = { 11, 13, 10.5f, 9 }, COP_S[4] = { 1, 1, 1.3f, 1.6f }, COP_VAL[4] = { 150, 400, 1500, 6000 };
static const char* COP_NAME[4] = { "SHERIFF", "STATE TROOPER", "SWAT VAN", "ARMORED TRUCK" };
struct RunStats { double earned, destroyed, bail; int cells, blds, cops, props, reason; bool cleared, govDown; } RS;
enum { END_FUEL, END_BUSTED, END_RETREAT };

struct Deb { vec3 p, v, ax; float ang, av, s, life; vec3 col; u8 mat; };
struct Puff { vec3 p, v; float s, grow, life, max; vec3 col; int mat; };
struct Emit { vec3 p; int kind; float t; };
struct Pop { vec3 p; char t[48]; float age; Col c; int big; };
static std::vector<Deb> g_deb; static std::vector<Puff> g_puff; static std::vector<Emit> g_emit; static std::vector<Pop> g_pops;
static double g_combo; static float g_comboT; static float g_shake, g_flash; static vec3 g_flashCol;
static char g_banner[64], g_sub[96]; static float g_bannerT = 99, g_bannerDur = 2; static Col g_bannerCol;
static float g_camYaw, g_camPitch = .5f, g_camDist = 1, g_orbit, g_orbitT; static vec3 g_camPos, g_camTgt; static bool g_camSnap = true;
static float g_sndT[S_COUNT]; static double g_runStartValue; static float g_lowFuelT;

static void banner(const char* t, const char* sub, Col c, float dur = 2.6f) { snprintf(g_banner, sizeof g_banner, "%s", t); snprintf(g_sub, sizeof g_sub, "%s", sub ? sub : ""); g_bannerCol = c; g_bannerT = 0; g_bannerDur = dur; }
static void sfx(int id, float g, float rate = 1, float pan = 0) { if (g_sndT[id] > 0) return; g_sndT[id] = .05f; A.play(id, g, pan, rate); }
static void sfxAt(int id, vec3 p, float g, float rate = 1) {
    if (g_sndT[id] > 0) return; vec3 d = p - F.cam; float dist = len(d); float k = g / (1 + dist * dist / 600.f); float pan = clampf(dot(norm(d), F.r), -1, 1) * .7f; g_sndT[id] = .05f; A.play(id, k, pan, rate);
}
static const char* money(double v) {
    static char buf[8][40]; static int k; char* o = buf[k++ & 7]; long long n = (long long)llround(v); char t[32]; snprintf(t, 32, "%lld", n < 0 ? -n : n); int L = (int)strlen(t); char* p = o; if (n < 0) *p++ = '-'; *p++ = '$';
    for (int i = 0; i < L; i++) { *p++ = t[i]; if ((L - 1 - i) % 3 == 0 && i < L - 1) *p++ = ','; } *p = 0; return o;
}
static void pop(vec3 p, Col c, int big, const char* f, ...) { Pop q; q.p = p; q.age = 0; q.c = c; q.big = big; va_list a; va_start(a, f); vsnprintf(q.t, sizeof q.t, f, a); va_end(a); if (g_pops.size() < 40) g_pops.push_back(q); }

// ------------------------------------------------------------------ particles
static void puff(vec3 p, vec3 v, float s, float grow, float life, vec3 col, int mat) { if (g_puff.size() >= 2600) return; Puff q = { p, v, s, grow, life, life, col, mat }; g_puff.push_back(q); }
static void debris(vec3 p, vec3 v, float s, vec3 col, int mat, float life = 3.5f) {
    if (g_deb.size() >= 3200) { g_deb[rnd32(g_rng) % g_deb.size()] = g_deb.back(); g_deb.pop_back(); }
    Deb d; d.p = p; d.v = v; d.ax = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); d.ang = rnd(0, 6); d.av = rnd(-8, 8); d.s = s; d.life = life + rnd(0, 1.5f); d.col = col; d.mat = (u8)(mat & 31); g_deb.push_back(d);
}
static void dust(vec3 p, float s, int n, vec3 col) { for (int i = 0; i < n; i++) puff(p + V(rnd(-s, s), rnd(0, s), rnd(-s, s)), V(rnd(-1.5f, 1.5f), rnd(.3f, 2.f), rnd(-1.5f, 1.5f)), s * rnd(.3f, .6f), s * rnd(.4f, .9f), rnd(1.2f, 2.4f), col, M_MATTE); }

// ------------------------------------------------------------------ smashing things
static int matSound(int mat) { mat &= 31; return mat == M_WOOD ? S_WOOD : mat == M_GLASS ? S_GLASS : mat == M_METAL || mat == M_PAINT ? S_METAL : mat == M_CONCRETE ? S_CONCRETE : S_BRICK; }
static void pay(double v, vec3 at) { RS.earned += v; g_combo += v; g_comboT = 0; (void)at; }
static void markFlat(int bi) { std::string& s = SV.flat[Z.idx]; if ((int)s.size() < (int)Z.blds.size()) s.resize(Z.blds.size(), '0'); s[bi] = '1'; }
static float zoneProgress() { double tot = 0, flat = 0; for (auto& b : Z.blds) { tot += b.value; if (b.state != 0) flat += b.value; else flat += b.paid * .5; } return tot > 0 ? (float)(flat / tot) : 0; }

static void breakCell(int bi, int c, vec3 from, bool quiet = false) {
    Bld& b = Z.blds[bi]; int kind = b.k[c]; if (!kind) return; const Part& pt = b.pal[kind];
    int i = c % b.nx, t = c / b.nx, kk = t % b.nz, j = t / b.nz; vec3 lo = b.cellLo(i, j, kk), ctr = lo + V(b.bs, b.bs, b.bs) * .5f;
    b.k[c] = 0; b.hp[c] = 0; b.alive--; b.dirty = true; b.support = true; b.paid += pt.value; RS.cells++; RS.destroyed += pt.value; pay(pt.value, ctr);
    vec3 away = norm(V(ctr.x - from.x, 0, ctr.z - from.z)); int n = b.bs > 1.5f ? 4 : 3;
    for (int q = 0; q < n; q++) debris(ctr + V(rnd(-.3f, .3f), rnd(-.3f, .3f), rnd(-.3f, .3f)) * b.bs, away * rnd(2, 6) + V(rnd(-2, 2), rnd(2, 6), rnd(-2, 2)), b.bs * rnd(.18f, .32f), pt.col * rnd(.7f, 1.f), pt.mat);
    if (g_puff.size() < 2000) dust(ctr, b.bs * .5f, 2, pt.col * .5f + V(.35f, .33f, .3f));
    if (!quiet) sfxAt(matSound(pt.mat), ctr, .55f, rnd(.85f, 1.15f) * (b.bs > 1.5f ? .8f : 1));
    if ((pt.mat & 31) == M_GLASS || (pt.mat & M_WIN)) for (int q = 0; q < 3; q++) debris(ctr, away * rnd(3, 7) + V(rnd(-2, 2), rnd(3, 6), rnd(-2, 2)), b.bs * .08f, V(.75f, .88f, 1), M_UNLIT, 1.2f);
}
static bool hitCell(int bi, int c, float dmg, vec3 from) {
    Bld& b = Z.blds[bi]; if (!b.k[c]) return true; b.hp[c] -= dmg; b.tint = true;
    if (b.hp[c] <= 0) { breakCell(bi, c, from); return true; }
    return false;
}
static void startCollapse(int bi) {
    Bld& b = Z.blds[bi]; if (b.state) return; b.state = 1; b.t = 0; b.landed = false;
    vec3 c = b.center(); float dx = 0, dz = 0;   // fall toward the side with the most ground blocks missing
    for (int kk = 0; kk < b.nz; kk++) for (int i = 0; i < b.nx; i++) if (!b.k[b.id(i, 0, kk)] && (i == 0 || kk == 0 || i == b.nx - 1 || kk == b.nz - 1)) { vec3 q = b.cellLo(i, 0, kk); dx += q.x + b.bs * .5f - c.x; dz += q.z + b.bs * .5f - c.z; }
    if (fabsf(dx) + fabsf(dz) < .01f) { float a = rnd(0, 2 * PI); dx = cosf(a); dz = sinf(a); }
    vec3 d = norm(V(dx, 0, dz)); b.fallYaw = atan2f(-d.x, d.z);
    float ext = fabsf(d.x) * b.nx * b.bs * .5f + fabsf(d.z) * b.nz * b.bs * .5f; b.pivot = c + d * ext;
    b.topple = b.height() > 1.4f * tmin(b.nx, b.nz) * b.bs && b.height() > 8; b.angMax = b.topple ? 1.45f : 0; b.sinkMax = b.topple ? b.height() * .04f : b.height() * .85f;
    sfxAt(S_COLLAPSE, c, 1.2f, b.height() > 20 ? .75f : 1); g_shake += .35f;
    pop(c + V(0, b.height() * .5f + 2, 0), HAZARD, 0, "%s COMING DOWN", b.name);
}
static void killCop(Cop& c, bool crushed);
static void damagePlayer(float d, vec3 from);
static void domino(int bi) {
    Bld& b = Z.blds[bi]; vec3 d = V(-sinf(b.fallYaw), 0, cosf(b.fallYaw)), sd = V(d.z, 0, -d.x); float L = b.height() * .95f, hw = tmax(b.nx, b.nz) * b.bs * .5f; int hits = 0, hitB = 0;
    for (int oi = 0; oi < (int)Z.blds.size(); oi++) {
        if (oi == bi) continue; Bld& o = Z.blds[oi]; if (o.state) continue; bool any = false;
        vec3 oc = o.center() - b.pivot; float al = dot(oc, d), la = dot(oc, sd), orad = tmax(o.nx, o.nz) * o.bs;
        if (al < -orad || al > L + orad || fabsf(la) > hw + orad) continue;
        for (int c = 0; c < (int)o.k.size(); c++) { if (!o.k[c]) continue; int i = c % o.nx, t = c / o.nx, kk = t % o.nz, j = t / o.nz; if (j * o.bs > L * .45f) continue;
            vec3 p = o.cellLo(i, j, kk) + V(o.bs, o.bs, o.bs) * .5f - b.pivot; float a2 = dot(p, d), l2 = dot(p, sd); if (a2 > 0 && a2 < L && fabsf(l2) < hw) { breakCell(oi, c, b.pivot, hits > 6); hits++; any = true; } }
        if (any) hitB++;
    }
    for (auto& c : g_cops) if (!c.dead) { vec3 p = V(c.x, 0, c.z) - b.pivot; float a2 = dot(p, d), l2 = dot(p, sd); if (a2 > 0 && a2 < L && fabsf(l2) < hw) killCop(c, true); }
    for (auto& p : Z.props) if (!p.dead) { vec3 q = V(p.x, 0, p.z) - b.pivot; float a2 = dot(q, d), l2 = dot(q, sd); if (a2 > 0 && a2 < L && fabsf(l2) < hw) { p.dead = true; RS.props++; pay(PINFO[p.kind].value, V(p.x, 0, p.z)); } }
    { vec3 q = V(P.x, 0, P.z) - b.pivot; float a2 = dot(q, d), l2 = dot(q, sd); if (a2 > 0 && a2 < L && fabsf(l2) < hw + 1) { damagePlayer(ARMOR_HP[tierOf(U_ARMOR)] * .3f, b.pivot); pop(V(P.x, 3, P.z), RED, 1, "SQUASHED!"); } }
    for (float a = 0; a < L; a += 2.5f) dust(b.pivot + d * a + sd * rnd(-hw, hw), 2.5f, 3, b.pal[K_WALL].col * .4f + V(.4f, .38f, .35f));
    if (hitB > 0) { double bonus = floor(b.value * .2f * hitB); pay(bonus, b.pivot); banner("DOMINO!", hitB > 1 ? "it took the neighbours with it" : "it fell on the neighbour", ORANGE, 2.2f); }
    g_shake += 1.0f; sfxAt(S_BOOM, b.pivot + d * (L * .5f), 1.3f, .7f);
}
static void finishCollapse(int bi) {
    Bld& b = Z.blds[bi]; double rest = 0; for (size_t c = 0; c < b.k.size(); c++) if (b.k[c]) rest += b.pal[b.k[c]].value;
    RS.destroyed += rest; double bonus = floor(b.value * (b.gov ? 1.0 : .25)); pay(rest + bonus, b.center()); RS.blds++; SV.flattened++;
    b.state = 2; b.dirty = true; b.ang = 0; b.sink = 0; markFlat(bi); R.setXform(b.mesh, V(0, 0, 0), 0, V(0, 0, 0), 0);
    pop(b.center() + V(0, 4, 0), MONEY, 1, "+%s", money(rest + bonus));
    if (b.gov) { RS.govDown = true; char s[96]; snprintf(s, sizeof s, "%s: FLATTENED", b.name); banner("APPEAL DENIED", s, HAZARD, 3.5f); g_flash = .5f; g_flashCol = V(1, .9f, .5f); }
    else banner("FLATTENED!", b.name, HAZARD, 1.6f);
    for (int q = 0; q < 14; q++) dust(b.center() + V(rnd(-1, 1) * b.nx * b.bs * .5f, 0, rnd(-1, 1) * b.nz * b.bs * .5f), 2 + b.bs, 1, V(.6f, .57f, .52f));
}
static std::vector<u8> g_seen; static std::vector<int> g_q;
static void supportCheck(int bi) {
    Bld& b = Z.blds[bi]; b.support = false; if (b.state) return;
    int N = (int)b.k.size(); g_seen.assign(N, 0); g_q.clear(); int g = 0;
    for (int kk = 0; kk < b.nz; kk++) for (int i = 0; i < b.nx; i++) { int c = b.id(i, 0, kk); if (b.k[c]) { g_seen[c] = 1; g_q.push_back(c); g++; } }
    for (size_t h = 0; h < g_q.size(); h++) { int c = g_q[h], i = c % b.nx, t = c / b.nx, kk = t % b.nz, j = t / b.nz; static const int D[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        for (int e = 0; e < 6; e++) { int a = i + D[e][0], bb = j + D[e][1], cc = kk + D[e][2]; if (!b.in(a, bb, cc)) continue; int n = b.id(a, bb, cc); if (b.k[n] && !g_seen[n]) { g_seen[n] = 1; g_q.push_back(n); } } }
    int reached = (int)g_q.size(), detached = b.alive - reached;
    if (g < b.ground0 * .72f || b.alive < b.total * .4f || detached > tmax(40, b.alive / 3)) { startCollapse(bi); return; }
    if (detached > 0) {   // whatever lost its footing drops as loose blocks
        for (int c = 0; c < N; c++) if (b.k[c] && !g_seen[c]) {
            const Part& pt = b.pal[b.k[c]]; int i = c % b.nx, t = c / b.nx, kk = t % b.nz, j = t / b.nz; vec3 ctr = b.cellLo(i, j, kk) + V(b.bs, b.bs, b.bs) * .5f;
            debris(ctr, V(rnd(-1, 1), 0, rnd(-1, 1)), b.bs * .45f, pt.col, pt.mat, 4); b.k[c] = 0; b.hp[c] = 0; b.alive--; b.paid += pt.value; RS.cells++; RS.destroyed += pt.value; pay(pt.value, ctr);
        }
        b.dirty = true; sfxAt(S_BRICK, b.center(), .8f, .7f);
    }
}

// ------------------------------------------------------------------ the player
static void damagePlayer(float d, vec3 from) {
    if (g_state != ST_RUN) return; P.armor -= d; P.hitT = .35f; g_shake += clampf(d / 30, .1f, .8f); g_flash = tmax(g_flash, .25f); g_flashCol = V(1, .15f, .1f);
    vec3 dd = norm(V(P.x - from.x, 0, P.z - from.z)); P.rollV += dd.x * .1f; sfx(S_HIT, .7f, rnd(.9f, 1.1f));
}
static float groundY(float x, float z) {
    const ZoneDef& D = *Z.def; float Pp = D.blk + D.road; if (x < D.road || z < D.road || x > Z.SX - D.road || z > Z.SZ - D.road) return .02f;
    float fx = fmodf(x, Pp), fz = fmodf(z, Pp); return (fx >= D.road && fz >= D.road) ? .13f : .02f;
}
static std::vector<CellRef> g_cl, g_cl2;
static bool boxBlocked(float x, float z, float yaw) {   // would the mower at this spot overlap any standing block? (no damage done)
    float fx = sinf(yaw), fz = -cosf(yaw); g_cl2.clear(); cellsInBox(Z, x, z, fx, fz, bodyHL(), bodyHW(), bodyH(), g_cl2); if (!g_cl2.empty()) return true;
    float bc = bodyHL() + bladeD() * .5f; cellsInBox(Z, x + fx * bc, z + fz * bc, fx, fz, bladeD() * .5f, bladeHW(), bladeH(), g_cl2); return !g_cl2.empty();
}
static void breakProp(Prop& p, vec3 from, float sp) {
    p.dead = true; RS.props++; pay(PINFO[p.kind].value, V(p.x, 0, p.z)); vec3 away = norm(V(p.x - from.x, 0, p.z - from.z)); float h = PINFO[p.kind].h;
    int n = p.kind == P_CAR ? 10 : p.kind == P_TREE ? 9 : 4; vec3 col = p.kind == P_TREE ? V(.3f, .55f, .25f) : p.kind == P_HEDGE ? p.col : p.col;
    for (int i = 0; i < n; i++) debris(V(p.x, rnd(.2f, h), p.z), away * (sp * rnd(.6f, 1.2f) + 2) + V(rnd(-2, 2), rnd(2, 6), rnd(-2, 2)), rnd(.12f, .35f) * (p.kind == P_CAR ? 1.6f : 1), i % 3 == 0 ? V(.25f, .25f, .27f) : col, p.kind == P_TREE ? M_LEAF : M_PAINT);
    int snd = p.kind == P_CAR ? S_METAL : p.kind == P_HYDRANT ? S_METAL : p.kind == P_LAMP ? S_METAL : p.kind == P_GNOME ? S_SNAP : S_SNAP; sfxAt(snd, V(p.x, 0, p.z), .7f, rnd(.9f, 1.2f));
    if (p.kind == P_HYDRANT) { Emit e = { V(p.x, .5f, p.z), 0, 8 }; g_emit.push_back(e); sfxAt(S_SPLASH, V(p.x, 0, p.z), .8f); }
    if (p.kind == P_CAR) { Emit e = { V(p.x, .8f, p.z), 1, 5 }; g_emit.push_back(e); }
    if (p.kind == P_GNOME) pop(V(p.x, 1.5f, p.z), MONEY, 0, "GNOME'D +%s", money(PINFO[p.kind].value));
}
static bool g_propsDirty;
static void vehStep(float dt, float thr, float steer, bool turboKey) {
    float vmax = ENGINE_V[tierOf(U_ENGINE)];
    if (P.fuel <= 0) { thr = 0; turboKey = false; }
    P.turboOn = turboKey && P.turbo > 0 && TURBO_S[tierOf(U_TURBO)] > 0 && thr > 0;
    if (P.turboOn) { P.turbo -= dt; if (!P.contact && rnd() < .5f) puff(V(P.x, .6f * vScale(), P.z) - V(sinf(P.yaw), 0, -cosf(P.yaw)) * bodyHL(), V(rnd(-.5f, .5f), .5f, rnd(-.5f, .5f)), .15f * vScale(), .1f, .25f, V(1, .6f, .2f), M_UNLIT); }
    else P.turbo = tmin(TURBO_S[tierOf(U_TURBO)], P.turbo + dt * .25f);
    float vm = vmax * (P.turboOn ? 1.55f : 1); float acc = vmax * (1.3f + .1f * tierOf(U_ENGINE));
    if (thr > 0) { if (P.speed < 0) P.speed += acc * 2.5f * dt; else P.speed += acc * thr * dt * (P.speed > vm ? -.5f : 1); }
    else if (thr < 0) { if (P.speed > 0) P.speed -= acc * 2.5f * dt; else P.speed -= acc * .6f * dt; }
    else P.speed *= expf(-2.2f * dt);
    P.speed = clampf(P.speed, -vmax * .45f, vm * 1.02f);
    float sf = clampf(fabsf(P.speed) / vmax, 0, 1.6f);
    float yr = (1.9f - .7f * clampf(sf, 0, 1)) * steer * (P.speed < -.3f ? -1 : 1);   // a zero-turn mower spins on the spot
    P.steerV = damp(P.steerV, steer, 10, dt);
    float ny = P.yaw + yr * dt, fx = sinf(ny), fz = -cosf(ny); float nx = P.x + fx * P.speed * dt, nz = P.z + fz * P.speed * dt;
    float bl = bodyHL(), bd = bladeD(), bhw = bladeHW(), bw = bodyHW();
    float bc = bl + bd * .5f; g_cl.clear(); cellsInBox(Z, nx + fx * bc, nz + fz * bc, fx, fz, bd * .5f + .02f, bhw, bladeH(), g_cl); size_t nBlade = g_cl.size();
    cellsInBox(Z, nx, nz, fx, fz, bl, bw, bodyH(), g_cl);
    bool any = !g_cl.empty(), blocked = false; float pw = BLADE_P[tierOf(U_BLADE)] * (P.turboOn ? 2.f : 1.f);
    bool impact = any && !P.contact && P.speed > .5f; vec3 me = V(P.x, 0, P.z);
    for (size_t q = 0; q < g_cl.size(); q++) {
        const CellRef& r = g_cl[q]; Bld& b = Z.blds[r.b]; if (b.state || !b.k[r.c]) continue;
        bool blade = q < nBlade; float dmg = blade ? pw * (2.2f * dt + (impact ? 1.3f * sf : 0)) * (P.speed < 0 ? .25f : 1) : pw * (.35f * dt + (impact ? .25f * sf : 0));
        if (!hitCell(r.b, r.c, dmg, me)) blocked = true;
    }
    if (impact) { g_shake += .12f + sf * .25f; sfx(S_THUD, .5f + sf * .4f, rnd(.8f, 1.1f)); if (blocked) P.pitchV -= .06f * sf; }
    if (blocked) {
        P.contact = true; if (P.speed > 0) P.speed = tmin(P.speed * .3f, 2.f); else P.speed *= .3f;
        if (!boxBlocked(P.x, P.z, ny)) P.yaw = ny;
        static float grindT; grindT -= dt; if (grindT <= 0 && thr > 0 && !g_cl.empty()) { grindT = .14f; const CellRef& r = g_cl[0]; Bld& b = Z.blds[r.b]; if (b.k[r.c]) { const Part& pt = b.pal[b.k[r.c]]; sfx(matSound(pt.mat), .25f, rnd(1.2f, 1.5f)); vec3 sp = V(nx + fx * (bl + bd), bladeH() * .5f, nz + fz * (bl + bd)); for (int i = 0; i < 2; i++) debris(sp, V(rnd(-2, 2), rnd(2, 5), rnd(-2, 2)) - V(fx, 0, fz) * 2, b.bs * .08f, pt.col, pt.mat, 1.2f); } }
    } else { P.x = nx; P.z = nz; P.yaw = ny; P.contact = false; }
    // props
    float reach = bl + bd;
    for (auto& p : Z.props) {
        if (p.dead) continue; float rx = p.x - P.x, rz = p.z - P.z; float pr = PINFO[p.kind].r; if (rx * rx + rz * rz > (reach + pr + 2) * (reach + pr + 2)) continue;
        float lf = rx * fx + rz * fz, lr = rx * (-fz) + rz * fx; if (fabsf(lf) > reach + pr || fabsf(lr) > tmax(bw, bhw) + pr) continue;
        float hitp = pw * (.4f + 1.6f * sf);
        if (hitp >= PINFO[p.kind].hp || (p.kind != P_CAR && p.kind != P_TREE)) { breakProp(p, me, fabsf(P.speed)); g_propsDirty = true; P.speed *= p.kind == P_CAR ? .6f : p.kind == P_TREE ? .75f : .95f; if (p.kind == P_CAR) g_shake += .3f; }
        else { float bx = P.x - fx * P.speed * dt * 1.2f, bz = P.z - fz * P.speed * dt * 1.2f; if (!boxBlocked(bx, bz, P.yaw)) { P.x = bx; P.z = bz; } P.speed = -P.speed * .2f; sfx(S_THUD, .4f); }
    }
    P.x = clampf(P.x, -29, Z.SX + 29); P.z = clampf(P.z, -29, Z.SZ + 29);
    P.y = damp(P.y, groundY(P.x, P.z), 18, dt); P.wheel += P.speed * dt / (.32f * vScale());
    P.fuel -= dt * (.55f + .45f * fabsf(thr)) * (P.turboOn ? 1.6f : 1); P.thr = thr;
}

// ------------------------------------------------------------------ the police
static void killCop(Cop& c, bool crushed) {
    if (c.dead) return; c.dead = true; c.deadT = 0; RS.cops++; double v = COP_VAL[c.type]; pay(v, V(c.x, 0, c.z));
    pop(V(c.x, 2.5f, c.z), MONEY, 0, "%s WRECKED +%s", COP_NAME[c.type], money(v)); sfxAt(S_BOOM, V(c.x, 0, c.z), 1.0f, rnd(.9f, 1.1f)); sfxAt(S_METAL, V(c.x, 0, c.z), .8f, .8f);
    for (int i = 0; i < 12; i++) debris(V(c.x, 1, c.z), V(rnd(-5, 5), rnd(3, 9), rnd(-5, 5)), rnd(.15f, .4f) * COP_S[c.type], i % 2 ? V(.1f, .1f, .12f) : V(.9f, .9f, .9f), M_PAINT);
    Emit e = { V(c.x, 1.2f, c.z), 1, 9 }; g_emit.push_back(e); (void)crushed;
}
static void spawnCop() {
    int types = Z.idx; float r = rnd(); int type = 0; if (types >= 1 && r < .45f) type = 1; if (types >= 2 && r < .3f) type = 2; if (types >= 3 && r < .15f) type = 3;
    for (int tries = 0; tries < 30; tries++) {
        vec3 p = Z.roadPts[rnd32(g_rng) % Z.roadPts.size()]; float d = len(V(p.x - P.x, 0, p.z - P.z)); if (d < 55 || d > 140) continue;
        Cop c = {}; c.x = p.x; c.z = p.z; c.yaw = yawOf(V(P.x - p.x, 0, P.z - p.z)); c.type = type; c.hp = c.maxhp = COP_HP[type]; c.turnDir = 1; g_cops.push_back(c); return;
    }
}
static void copsStep(float dt) {
    vec3 pv = V(sinf(P.yaw), 0, -cosf(P.yaw)) * P.speed;
    for (size_t ci = 0; ci < g_cops.size(); ci++) {
        Cop& c = g_cops[ci]; if (c.dead) { c.deadT += dt; continue; }
        float s = COP_S[c.type], hl = 2.1f * s, hw = .9f * s; c.hitCD -= dt;
        vec3 tgt = V(P.x, 0, P.z) + pv * .4f; float want = yawOf(V(tgt.x - c.x, 0, tgt.z - c.z)); float vm = COP_V[c.type] * (1 + .05f * Z.idx);
        if (c.stuckT > 0) { c.stuckT -= dt; c.yaw += c.turnDir * 1.8f * dt; c.speed = approach(c.speed, -4, 12 * dt); }
        else { float d = wrapAngle(want - c.yaw); c.yaw += clampf(d, -2.2f * dt, 2.2f * dt); c.speed = approach(c.speed, fabsf(d) > 1.2f ? vm * .5f : vm, 9 * dt); }
        float fx = sinf(c.yaw), fz = -cosf(c.yaw); float nx = c.x + fx * c.speed * dt, nz = c.z + fz * c.speed * dt;
        g_cl2.clear(); cellsInBox(Z, nx, nz, fx, fz, hl, hw, 1.2f, g_cl2);
        if (!g_cl2.empty()) { if (c.stuckT <= 0) { c.stuckT = rnd(.6f, 1.1f); c.turnDir = rnd() < .5f ? -1.f : 1.f; } c.speed = -c.speed * .3f; }
        else { c.x = clampf(nx, -28, Z.SX + 28); c.z = clampf(nz, -28, Z.SZ + 28); }
        for (auto& p : Z.props) if (!p.dead && p.kind != P_CAR && p.kind != P_TREE) { float rx = p.x - c.x, rz = p.z - c.z; if (rx * rx + rz * rz < (hl + .3f) * (hl + .3f)) { float lf = rx * fx + rz * fz, lr = -rx * fz + rz * fx; if (fabsf(lf) < hl + .3f && fabsf(lr) < hw + .3f) { p.dead = true; g_propsDirty = true; for (int i = 0; i < 3; i++) debris(V(p.x, .5f, p.z), V(fx * 6 + rnd(-2, 2), rnd(2, 5), fz * 6 + rnd(-2, 2)), .15f, p.col, M_PAINT); sfxAt(S_SNAP, V(p.x, 0, p.z), .4f); } } }
        // ramming
        vec3 d = V(c.x - P.x, 0, c.z - P.z); float dist = len(d); float rr = hl * .8f + bodyHL();
        if (dist < rr && dist > .01f) {
            vec3 n = d * (1 / dist); vec3 pf = V(sinf(P.yaw), 0, -cosf(P.yaw)); float push = (rr - dist);
            c.x += n.x * push * .7f; c.z += n.z * push * .7f; if (!boxBlocked(P.x - n.x * push * .3f, P.z - n.z * push * .3f, P.yaw)) { P.x -= n.x * push * .3f; P.z -= n.z * push * .3f; }
            if (c.hitCD <= 0) {
                c.hitCD = .8f; float rel = fabsf(c.speed) + fabsf(P.speed); bool bladeHit = dot(pf, n) > .45f && P.speed > 1.0f;
                if (bladeHit) { float dmg = BLADE_P[tierOf(U_BLADE)] * (P.turboOn ? 2 : 1) * (.8f + 1.4f * clampf(P.speed / ENGINE_V[tierOf(U_ENGINE)], 0, 1.5f)); c.hp -= dmg; sfxAt(S_METAL, V(c.x, 0, c.z), .8f, rnd(.9f, 1.1f)); g_shake += .2f; c.speed = -6; c.stuckT = .5f; if (c.hp <= 0) killCop(c, false); }
                else { damagePlayer(COP_DMG[c.type] * (.6f + rel / 15.f), V(c.x, 0, c.z)); c.speed = -5; c.stuckT = .6f; c.turnDir = rnd() < .5f ? -1.f : 1.f; P.speed *= .5f; }
            }
        }
        for (size_t cj = ci + 1; cj < g_cops.size(); cj++) { Cop& o = g_cops[cj]; if (o.dead) continue; float ex = o.x - c.x, ez = o.z - c.z, dd = sqrtf(ex * ex + ez * ez), mn = 2.2f * (COP_S[c.type] + COP_S[o.type]) * .5f; if (dd < mn && dd > .01f) { float k = (mn - dd) * .5f / dd; c.x -= ex * k; c.z -= ez * k; o.x += ex * k; o.z += ez * k; } }
    }
    for (size_t i = 0; i < g_cops.size();) { if (g_cops[i].dead && g_cops[i].deadT > 14) { g_cops[i] = g_cops.back(); g_cops.pop_back(); } else i++; }
    // more heat, more police
    int alive = 0; for (auto& c : g_cops) if (!c.dead) alive++;
    float heat = (float)(RS.destroyed / tmax(1.0, Z.value * .06)); int want = tmin(Z.def->maxCops, (int)(heat * Z.def->maxCops)); if (RS.destroyed > 40) want = tmax(want, 1);
    g_copSpawnT -= dt; if (alive < want && g_copSpawnT <= 0) { spawnCop(); g_copSpawnT = 3.5f; }
}

// ------------------------------------------------------------------ scenes
static int g_scene = -1;   // which zone is loaded into the mesh slots (-1 none, 9 the garage)
static std::vector<Vtx> g_tmp;
static void loadZone(int zi) {
    buildZone(Z, zi); const std::string& fl = SV.flat[zi];
    for (int i = 0; i < (int)Z.blds.size(); i++) { Bld& b = Z.blds[i]; b.mesh = 2 + i; if (i < (int)fl.size() && fl[i] == '1') { b.state = 2; b.paid = b.value; for (auto& k : b.k) k = 0; b.alive = 0; } }
    R.clearMeshes(); g_tmp.clear(); groundMesh(Z, g_tmp); R.setMesh(0, g_tmp); propsMesh(Z, g_tmp); R.setMesh(1, g_tmp);
    size_t vt = 0; for (auto& b : Z.blds) { bldMesh(b, g_tmp); vt += g_tmp.size(); R.setMesh(b.mesh, g_tmp); R.setXform(b.mesh, V(0, 0, 0), 0, V(0, 0, 0), 0); b.dirty = false; }
    g_scene = zi; LOG("zone %d %s: %d buildings, %d props, value %s, %zu building verts", zi, Z.def->name, (int)Z.blds.size(), (int)Z.props.size(), money(Z.value), vt);
}
static void garageMesh(std::vector<Vtx>& out) {
    out.clear(); MB mb = { &out };
    mb.box(V(-9, -1, -7), V(9, 0, 9), HEX(0x8a8680), M_CONCRETE, 2, 8);
    mb.box(V(-2.5f, 0, -1.5f), V(-.6f, .005f, .2f), HEX(0x3a3836), M_MATTE, 1, 8);   // oil stain
    mb.box(V(-9, 0, -7.5f), V(9, 6, -7), HEX(0x9a5a44), M_BRICK, 1, 63); mb.box(V(-9.5f, 0, -7), V(-9, 6, 9), HEX(0x9a5a44), M_BRICK, 1, 63); mb.box(V(9, 0, -7), V(9.5f, 6, 9), HEX(0x9a5a44), M_BRICK, 1, 63);
    mb.box(V(-9.5f, 6, -7.5f), V(9.5f, 6.3f, 9), HEX(0x5a5048), M_WOOD, 1, 63);
    mb.box(V(-6, 1.2f, -7), V(-1, 3.4f, -6.9f), HEX(0xb08a5a), M_WOOD, 1, 63);   // pegboard and tools
    for (int i = 0; i < 6; i++) mb.box(V(-5.6f + i * .8f, 1.8f + (i % 2) * .5f, -6.9f), V(-5.4f + i * .8f, 2.9f + (i % 2) * .3f, -6.8f), i % 2 ? HEX(0xc03030) : HEX(0x404448), M_METAL);
    mb.box(V(1, 0, -7), V(6, 1, -5.8f), HEX(0x6a5038), M_WOOD, 1, 63); mb.box(V(1, 1, -7), V(6, 1.1f, -5.6f), HEX(0x8a6a48), M_WOOD, 1, 63);
    mb.box(V(2, 1.1f, -6.6f), V(2.6f, 1.5f, -6.1f), HEX(0xd8a020), M_PAINT); mb.box(V(4.2f, 1.1f, -6.8f), V(5.2f, 1.3f, -6.2f), HEX(0x30343a), M_METAL);
    mb.box(V(-1.0f, 2.0f, -6.95f), V(.4f, 3.6f, -6.9f), HEX(0xf4f0e4), M_UNLIT);   // the letter, with its red stamp
    mb.box(V(-.8f, 2.3f, -6.9f), V(.2f, 2.65f, -6.88f), HEX(0xd02020), M_UNLIT);
    for (int i = 0; i < 4; i++) mb.box(V(6.6f, i * .32f, -5.5f), V(8.4f, i * .32f + .3f, -3.7f), HEX(0x1c1c1e), M_RUBBER);
    mb.box(V(-8.6f, 0, -4), V(-7.4f, 1.4f, -2.8f), HEX(0xc03828), M_PAINT);
    mb.box(V(-.15f, 5, -1), V(.15f, 6, -.7f), HEX(0x30343a), M_METAL); mb.box(V(-.25f, 4.7f, -1.1f), V(.25f, 5, -.6f), HEX(0xfff0c0), M_UNLIT);
    // the driveway and the street out front
    mb.box(V(-9, -1, 9), V(9, -.02f, 40), HEX(0x9a968e), M_PAVING, 1, 8); mb.box(V(-200, -1, -200), V(200, -.1f, 200), HEX(0x5f9a44), M_GRASS, 1, 8);
}
static void loadGarage() { R.clearMeshes(); garageMesh(g_tmp); R.setMesh(0, g_tmp); g_scene = 9; }

// ------------------------------------------------------------------ drawing the machines
static void drawMower(MB& mb, vec3 pos, float yaw, float pitch, float roll, float wheel, float t, bool lights) {
    float s = vScale(); Basis B = basisYaw(pos, yaw, pitch, roll);
    auto bx = [&](float x0, float y0, float z0, float x1, float y1, float z1, vec3 col, int m) { mb.obox(B, V(x0, y0, z0) * s, V(x1, y1, z1) * s, col, m); };
    int tb = tierOf(U_BLADE), ta = tierOf(U_ARMOR), te = tierOf(U_ENGINE), tt = tierOf(U_TURBO);
    vec3 red = HEX(0xc62f28), deck = HEX(0x56595e), blk = HEX(0x1e1e20), steel = HEX(0x4a4e54), chrome = HEX(0xc8ccd0), haz = HEX(0xf0b818);
    bx(-.6f, .08f, -.15f, .6f, .2f, .6f, deck, M_METAL);
    bx(-.48f, .22f, -.82f, .48f, .5f, .8f, red, M_PAINT);
    bx(-.42f, .5f, .22f, .42f, .82f, .86f, red, M_PAINT); bx(-.36f, .55f, .86f, .36f, .78f, .88f, blk, M_METAL);
    bx(-.33f, .82f, .3f, .33f, .86f, .8f, red * 1.1f, M_PAINT);
    bx(-.3f, .5f, -.6f, .3f, .62f, -.14f, blk, M_RUBBER); bx(-.3f, .62f, -.66f, .3f, 1.0f, -.54f, blk, M_RUBBER);
    bx(-.03f, .6f, .14f, .03f, .98f, .2f, blk, M_METAL); bx(-.17f, .95f, .06f, .17f, .99f, .3f, blk, M_RUBBER);
    // the man himself: jeans, flannel, a hi-vis cap
    bx(-.19f, .58f, -.42f, .19f, .72f, .12f, HEX(0x34507a), M_MATTE); bx(-.19f, .2f, .05f, -.05f, .58f, .18f, HEX(0x34507a), M_MATTE); bx(.05f, .2f, .05f, .19f, .58f, .18f, HEX(0x34507a), M_MATTE);
    bx(-.21f, .7f, -.5f, .21f, 1.18f, -.22f, HEX(0x3a6a5a), M_MATTE); bx(-.21f, .9f, -.5f, .21f, .96f, -.22f, HEX(0x2a4a40), M_MATTE);
    bx(-.3f, .95f, -.45f, -.2f, 1.06f, .14f, HEX(0x3a6a5a), M_MATTE); bx(.2f, .95f, -.45f, .3f, 1.06f, .14f, HEX(0x3a6a5a), M_MATTE);
    bx(-.12f, 1.18f, -.46f, .12f, 1.42f, -.22f, HEX(0xe8b890), M_MATTE); bx(-.13f, 1.4f, -.48f, .13f, 1.5f, -.2f, haz, M_PAINT); bx(-.12f, 1.4f, -.2f, .12f, 1.43f, -.06f, haz * .9f, M_PAINT);
    bx(-.13f, 1.22f, -.48f, .13f, 1.26f, -.45f, HEX(0x8a6a50), M_MATTE);
    // wheels
    float ws = wheel; mb.wheel(B, V(-.6f, .32f, -.45f) * s, .32f * s, .22f * s, blk, HEX(0xd8c020), ws); mb.wheel(B, V(.6f, .32f, -.45f) * s, .32f * s, .22f * s, blk, HEX(0xd8c020), ws);
    mb.wheel(B, V(-.5f, .2f, .58f) * s, .2f * s, .14f * s, blk, HEX(0xd8c020), ws * 1.6f); mb.wheel(B, V(.5f, .2f, .58f) * s, .2f * s, .14f * s, blk, HEX(0xd8c020), ws * 1.6f);
    // the blade
    float hw = .5f + .06f * tb, bh = .5f + .08f * tb; vec3 bc = tb == 0 ? HEX(0x8a8e94) : tb < 3 ? haz : tb < 5 ? HEX(0xe87818) : HEX(0x2a2a2e);
    bx(-.32f, .22f, .7f, -.24f, .32f, .98f, steel, M_METAL); bx(.24f, .22f, .7f, .32f, .32f, .98f, steel, M_METAL);
    if (tb == 0) bx(-hw, .04f, .95f, hw, bh, 1.0f, bc, M_METAL);
    else {
        bx(-hw, .02f, .92f, hw, bh, 1.06f, bc, M_PAINT); bx(-hw, bh - .05f, .88f, hw, bh + .03f, 1.1f, steel, M_METAL);
        bx(-hw - .04f, .02f, .9f, -hw, bh + .03f, 1.1f, steel, M_METAL); bx(hw, .02f, .9f, hw + .04f, bh + .03f, 1.1f, steel, M_METAL);
        if (tb < 5) for (int i = 0; i < 6; i++) { float x0 = -hw + (i + .2f) * (2 * hw / 6); bx(x0, bh * .45f, 1.06f, x0 + hw / 7, bh * .62f, 1.07f, i % 2 ? blk : bc, M_PAINT); }
    }
    if (tb >= 3) { bx(-hw, 0, 1.06f, hw, .1f, 1.13f, chrome, M_METAL); int n = 4 + tb; for (int i = 0; i < n; i++) { float x = -hw + (i + .5f) * 2 * hw / n; bx(x - .035f, 0, 1.12f, x + .035f, .07f, 1.24f, chrome, M_METAL); } }
    if (tb >= 5) for (int r = 0; r < 3; r++) for (int i = 0; i < 5; i++) { float x = -hw * .8f + i * hw * .4f, y = .2f + r * (bh - .3f) / 2; bx(x - .04f, y - .04f, 1.06f, x + .04f, y + .04f, 1.28f, HEX(0xc02820), M_METAL); }
    // armor
    if (ta >= 1) { bx(-.72f, .12f, -.82f, -.62f, .58f, .82f, steel, M_METAL); bx(.62f, .12f, -.82f, .72f, .58f, .82f, steel, M_METAL); bx(-.73f, .45f, -.6f, -.72f, .52f, .6f, haz, M_PAINT); bx(.72f, .45f, -.6f, .73f, .52f, .6f, haz, M_PAINT); }
    if (ta >= 2) { bx(-.4f, .5f, -.72f, -.33f, 1.68f, -.65f, blk, M_METAL); bx(.33f, .5f, -.72f, .4f, 1.68f, -.65f, blk, M_METAL); bx(-.4f, .82f, .05f, -.33f, 1.68f, .12f, blk, M_METAL); bx(.33f, .82f, .05f, .4f, 1.68f, .12f, blk, M_METAL); bx(-.4f, 1.62f, -.72f, .4f, 1.69f, .12f, blk, M_METAL); }
    if (ta >= 3) bx(-.47f, 1.68f, -.76f, .47f, 1.76f, .16f, steel, M_METAL);
    if (ta >= 4) {
        bx(-.48f, .55f, -.74f, -.41f, 1.68f, .14f, steel * .9f, M_METAL); bx(.41f, .55f, -.74f, .48f, 1.68f, .14f, steel * .9f, M_METAL); bx(-.47f, .55f, -.78f, .47f, 1.68f, -.71f, steel * .9f, M_METAL);
        bx(-.47f, .85f, .1f, .47f, 1.24f, .17f, steel, M_METAL); bx(-.47f, 1.38f, .1f, .47f, 1.68f, .17f, steel, M_METAL); bx(-.47f, 1.0f, .171f, .47f, 1.1f, .18f, haz, M_PAINT);
    }
    if (ta >= 5) { bx(-.47f, .82f, .2f, .47f, .9f, .9f, steel, M_METAL); for (int i = 0; i < 4; i++) { bx(-.49f, .7f + i * .25f, -.6f, -.48f, .74f + i * .25f, .1f, chrome, M_METAL); bx(.48f, .7f + i * .25f, -.6f, .49f, .74f + i * .25f, .1f, chrome, M_METAL); } }
    if (ta >= 6) { float on = fmodf(t * 3, 1) < .5f ? 1.f : .35f; bx(-.08f, 1.76f, -.4f, .08f, 1.9f, -.24f, HEX(0xff9a20) * on, M_UNLIT); }
    // engine
    if (te >= 1) bx(.24f, .8f, .4f, .31f, 1.2f + .08f * te, .47f, chrome, M_METAL);
    if (te >= 3) bx(-.31f, .8f, .4f, -.24f, 1.2f + .08f * te, .47f, chrome, M_METAL);
    if (te >= 4) { bx(-.17f, .84f, .46f, .17f, 1.04f, .76f, chrome, M_METAL); bx(-.12f, 1.04f, .5f, .12f, 1.1f, .72f, blk, M_METAL); }
    // turbo bottles
    if (tt >= 1) { bx(-.34f, .5f, -.98f, -.16f, .68f, -.8f, HEX(0x2a60d0), M_PAINT); bx(.16f, .5f, -.98f, .34f, .68f, -.8f, HEX(0x2a60d0), M_PAINT); }
    if (tt >= 4) bx(-.12f, .42f, -1.02f, .12f, .66f, -.82f, chrome, M_METAL);
    if (lights) { bx(-.3f, .62f, .87f, -.18f, .72f, .9f, HEX(0xfff6d0), M_UNLIT); bx(.18f, .62f, .87f, .3f, .72f, .9f, HEX(0xfff6d0), M_UNLIT); }
}
static void drawCop(MB& mb, const Cop& c, float t) {
    float s = COP_S[c.type]; float tilt = c.dead ? .12f : 0; Basis B = basisYaw(V(c.x, groundY(c.x, c.z), c.z), c.yaw, 0, tilt);
    auto bx = [&](float x0, float y0, float z0, float x1, float y1, float z1, vec3 col, int m) { mb.obox(B, V(x0, y0, z0) * s, V(x1, y1, z1) * s, col, m); };
    vec3 burnt = HEX(0x262422); bool d = c.dead; float fl = fmodf(t * 4 + c.x, 1) < .5f ? 1.f : .25f;
    if (c.type <= 1) {
        vec3 body = d ? burnt : c.type == 0 ? HEX(0x1a1a1c) : HEX(0x2a3450), door = d ? burnt : HEX(0xf0f0f0);
        bx(-.9f, .3f, -2.1f, .9f, .95f, 2.1f, body, M_PAINT); bx(-.92f, .4f, -.9f, .92f, .9f, .9f, door, M_PAINT); bx(-.8f, .95f, -1.0f, .8f, 1.5f, 1.0f, d ? burnt : HEX(0xf0f0f0), M_PAINT);
        bx(-.82f, 1.0f, -1.02f, .82f, 1.42f, -.6f, HEX(0x203040), M_GLASS); bx(-.82f, 1.0f, .6f, .82f, 1.42f, 1.02f, HEX(0x203040), M_GLASS);
        if (!d) { bx(-.6f, 1.5f, -.15f, 0, 1.62f, .15f, HEX(0xff2020) * fl, M_UNLIT); bx(0, 1.5f, -.15f, .6f, 1.62f, .15f, HEX(0x2050ff) * (1.25f - fl), M_UNLIT); }
        bx(-.9f, .25f, -2.25f, .9f, .55f, -2.1f, HEX(0x30343a), M_METAL);
        for (int i = 0; i < 4; i++) mb.wheel(B, V(i & 1 ? .82f : -.82f, .34f, i & 2 ? 1.35f : -1.35f) * s, .34f * s, .25f * s, HEX(0x1c1c1e), HEX(0xaaaaaa), 0, 6);
    } else if (c.type == 2) {
        vec3 body = d ? burnt : HEX(0x1e2638);
        bx(-1.1f, .4f, -2.6f, 1.1f, 2.3f, 2.6f, body, M_PAINT); bx(-1.0f, 1.4f, -2.62f, 1.0f, 2.0f, -2.6f, HEX(0x203040), M_GLASS); bx(-1.12f, 1.0f, -1.5f, 1.12f, 1.3f, 1.5f, d ? burnt : HEX(0xe8e8e8), M_PAINT);
        if (!d) { bx(-.7f, 2.3f, -1.8f, 0, 2.42f, -1.5f, HEX(0xff2020) * fl, M_UNLIT); bx(0, 2.3f, -1.8f, .7f, 2.42f, -1.5f, HEX(0x2050ff) * (1.25f - fl), M_UNLIT); }
        for (int i = 0; i < 4; i++) mb.wheel(B, V(i & 1 ? 1.0f : -1.0f, .42f, i & 2 ? 1.7f : -1.7f) * s, .42f * s, .3f * s, HEX(0x1c1c1e), HEX(0x666666), 0, 6);
    } else {
        vec3 body = d ? burnt : HEX(0x4a5236);
        bx(-1.3f, .5f, -3.2f, 1.3f, 2.2f, 3.2f, body, M_METAL); bx(-1.1f, 2.2f, -1.5f, 1.1f, 2.8f, 1.5f, body * .9f, M_METAL); bx(-1.4f, .2f, -3.6f, 1.4f, 1.5f, -3.2f, d ? burnt : HEX(0x2a2a2a), M_METAL);
        bx(-.9f, 1.6f, -3.22f, .9f, 1.9f, -3.2f, HEX(0x203040), M_GLASS);
        if (!d) { bx(-.4f, 2.8f, -.3f, 0, 2.95f, .3f, HEX(0xff2020) * fl, M_UNLIT); bx(0, 2.8f, -.3f, .4f, 2.95f, .3f, HEX(0x2050ff) * (1.25f - fl), M_UNLIT); }
        for (int i = 0; i < 6; i++) mb.wheel(B, V(i & 1 ? 1.2f : -1.2f, .5f, (i / 2 - 1) * 2.2f) * s, .5f * s, .35f * s, HEX(0x1c1c1e), HEX(0x555555), 0, 6);
    }
}
static Basis basisAxis(vec3 o, vec3 ax, float a) {
    float c = cosf(a), s = sinf(a); auto rot = [&](vec3 v) { return v * c + cross(ax, v) * s + ax * dot(ax, v) * (1 - c); }; Basis b; b.o = o; b.x = rot(V(1, 0, 0)); b.y = rot(V(0, 1, 0)); b.z = rot(V(0, 0, 1)); return b;
}

// ------------------------------------------------------------------ runs
static void resetFx() { g_deb.clear(); g_puff.clear(); g_emit.clear(); g_pops.clear(); g_cops.clear(); g_combo = 0; g_comboT = 9; g_shake = 0; g_flash = 0; g_bannerT = 99; }
static void startRun(int zi) {
    loadZone(zi); resetFx(); memset(&RS, 0, sizeof RS);
    P = Veh(); P.x = Z.start.x; P.z = Z.start.z; P.yaw = Z.startYaw; P.y = .02f; P.armor = ARMOR_HP[tierOf(U_ARMOR)]; P.fuel = FUEL_S[tierOf(U_FUEL)]; P.turbo = TURBO_S[tierOf(U_TURBO)];
    g_camSnap = true; g_orbit = 0; g_copSpawnT = 8; g_state = ST_RUN; g_stT = 0; g_paused = false; g_fade = 1; g_runStartValue = zoneProgress();
    char s[96]; snprintf(s, sizeof s, "TARGET: %s", Z.def->gov); banner(Z.def->name, s, HAZARD, 3.2f); A.setSong(1, .55f);
}
static void endRun(int reason) {
    if (g_state != ST_RUN) return; RS.reason = reason; RS.bail = reason == END_BUSTED ? floor(RS.earned * .2) : 0;
    double net = RS.earned - RS.bail; SV.cash += net; SV.earned += net; SV.runs++;
    float pr = zoneProgress(); if (pr >= Z.def->goal && !SV.cleared[Z.idx]) { SV.cleared[Z.idx] = 1; RS.cleared = true; if (Z.idx < 3) SV.unlocked = tmax(SV.unlocked, Z.idx + 1); }
    writeSave(); g_state = ST_RESULT; g_stT = 0; g_sel = 0; A.setSong(0, .4f); capture(false); g_paused = false;
    sfx(reason == END_BUSTED ? S_DENY : S_CASH, .7f);
}

// ------------------------------------------------------------------ the bot (self-test and the title-screen demo)
static int g_botTarget = -1; static float g_botT, g_botStuck;
static void botThink(float& thr, float& steer, bool& turbo) {
    g_botT -= 1.f / 60; float best = 1e9f;
    if (g_botTarget < 0 || Z.blds[g_botTarget].state != 0 || g_botT <= 0) {
        g_botTarget = -1; for (int i = 0; i < (int)Z.blds.size(); i++) { const Bld& b = Z.blds[i]; if (b.state) continue; float d = len(b.center() - V(P.x, 0, P.z)) * (b.gov ? .5f : 1) + b.height() * .3f; if (d < best) { best = d; g_botTarget = i; } }
        g_botT = 14;
    }
    thr = 1; steer = 0; turbo = true; if (g_botTarget < 0) return;
    const Bld& b = Z.blds[g_botTarget]; vec3 c = b.center(); float want = yawOf(V(c.x - P.x, 0, c.z - P.z)); float d = wrapAngle(want - P.yaw); steer = clampf(d * 2.5f, -1, 1);
    if (P.contact && fabsf(P.speed) < .3f) g_botStuck += 1.f / 60; else g_botStuck = 0;
    if (g_botStuck > 2.5f) { thr = -1; steer = 1; if (g_botStuck > 3.4f) g_botStuck = 0; }
    if (len(c - V(P.x, 0, P.z)) < tmax(b.nx, b.nz) * b.bs * .3f) thr = 1;
}

// ------------------------------------------------------------------ per-frame update
static float STEP = 1.f / 120; static float g_acc;
static void updateCutaway();
static void updateWorld(float dt) {
    updateCutaway();
    // buildings
    for (int i = 0; i < (int)Z.blds.size(); i++) {
        Bld& b = Z.blds[i];
        if (b.support) supportCheck(i);
        if (b.state == 1) {
            b.t += dt; float h = b.height();
            if (b.topple) { b.ang = tmin(b.angMax, .04f * b.t + .5f * b.t * b.t * (8.f / tmax(8.f, h * .5f))); b.sink = tmin(b.sinkMax, .2f * b.t * b.t); }
            else { b.sink = tmin(b.sinkMax, 2.4f * b.t * b.t); b.ang = tmin(.1f, .04f * b.t); }
            float jit = (b.landed ? 0 : .06f) * b.bs; R.setXform(b.mesh, V(rnd(-jit, jit), -b.sink, rnd(-jit, jit)), b.ang, b.pivot, b.fallYaw);
            int n = (int)(dt * 60 * (1 + b.bs)); vec3 c = b.center();
            for (int q = 0; q < n; q++) { vec3 p = c + V(rnd(-.5f, .5f) * b.nx * b.bs, rnd(0, tmin(h, 6.f)), rnd(-.5f, .5f) * b.nz * b.bs); debris(p, V(rnd(-4, 4), rnd(0, 5), rnd(-4, 4)), b.bs * rnd(.2f, .4f), b.pal[K_WALL].col * rnd(.6f, 1.f), b.pal[K_WALL].mat, 2.5f); }
            if (rnd() < dt * 30) dust(c + V(rnd(-.6f, .6f) * b.nx * b.bs, 0, rnd(-.6f, .6f) * b.nz * b.bs), 1.5f + b.bs, 2, V(.62f, .6f, .55f));
            A.rumble = tmax((float)A.rumble, tmin(1.f, h / 30.f + .3f));
            if (b.topple) { if (b.ang >= b.angMax && !b.landed) { b.landed = true; b.landT = b.t; domino(i); } if (b.landed && b.t - b.landT > .5f) finishCollapse(i); }
            else if (b.sink >= b.sinkMax) finishCollapse(i);
        }
        if (b.tint) { b.tintT -= dt; if (b.tintT <= 0) { b.dirty = true; b.tint = false; b.tintT = .1f; } }
        if (b.dirty) { bldMesh(b, g_tmp); R.setMesh(b.mesh, g_tmp); b.dirty = false; }
    }
    if (g_propsDirty) { propsMesh(Z, g_tmp); R.setMesh(1, g_tmp); g_propsDirty = false; }
    // debris and puffs
    for (size_t i = 0; i < g_deb.size();) {
        Deb& d = g_deb[i]; d.life -= dt; if (d.life <= 0) { g_deb[i] = g_deb.back(); g_deb.pop_back(); continue; }
        d.v.y -= 20 * dt; d.p += d.v * dt; d.ang += d.av * dt; float gy = d.s * .5f;
        if (d.p.y < gy) { d.p.y = gy; if (d.v.y < -1.5f) { d.v.y *= -.3f; d.v.x *= .6f; d.v.z *= .6f; d.av *= .6f; } else { d.v.y = 0; d.v.x *= expf(-6 * dt); d.v.z *= expf(-6 * dt); d.av *= expf(-6 * dt); } }
        i++;
    }
    for (size_t i = 0; i < g_puff.size();) { Puff& p = g_puff[i]; p.life -= dt; if (p.life <= 0) { g_puff[i] = g_puff.back(); g_puff.pop_back(); continue; } p.p += p.v * dt; p.v = p.v * expf(-1.5f * dt); p.s += p.grow * dt; i++; }
    for (size_t i = 0; i < g_emit.size();) {
        Emit& e = g_emit[i]; e.t -= dt; if (e.t <= 0) { g_emit[i] = g_emit.back(); g_emit.pop_back(); continue; }
        if (e.kind == 0 && rnd() < dt * 60) puff(e.p, V(rnd(-1, 1), rnd(7, 10), rnd(-1, 1)), .12f, .05f, 1.6f, V(.75f, .88f, 1), M_PAINT);
        if (e.kind == 1 && rnd() < dt * 40) { puff(e.p + V(rnd(-.5f, .5f), 0, rnd(-.5f, .5f)), V(rnd(-.3f, .3f), rnd(1.5f, 3), rnd(-.3f, .3f)), .2f, .3f, .7f, V(1, rnd(.4f, .7f), .1f), M_UNLIT); if (rnd() < .5f) puff(e.p + V(0, 1, 0), V(rnd(-.4f, .4f), 2.5f, rnd(-.4f, .4f)), .3f, .7f, 2.2f, V(.15f, .14f, .14f), M_MATTE); }
        i++;
    }
    for (size_t i = 0; i < g_pops.size();) { g_pops[i].age += dt; g_pops[i].p.y += dt * 1.2f; if (g_pops[i].age > 2.2f) { g_pops[i] = g_pops.back(); g_pops.pop_back(); } else i++; }
}

static void runUpdate(float dt) {
    g_stT += dt; float thr = 0, steer = 0; bool turbo = false;
    if (g_bot) botThink(thr, steer, turbo);
    else {
        if (g_key['W'] || g_key[VK_UP]) thr += 1; if (g_key['S'] || g_key[VK_DOWN]) thr -= 1; if (g_key['A'] || g_key[VK_LEFT]) steer -= 1; if (g_key['D'] || g_key[VK_RIGHT]) steer += 1;
        turbo = g_key[VK_SHIFT] != 0; if (g_hit[VK_SPACE] || g_hit['H']) sfx(S_HORN, .7f);
    }
    if (P.fuel <= 0) { P.sputter += dt; if (P.sputter > 2.2f || fabsf(P.speed) < .1f && P.sputter > .8f) { endRun(END_FUEL); return; } }
    if (P.armor <= 0) { endRun(END_BUSTED); return; }
    bool wasTurbo = P.turboOn;
    g_acc += dt; int n = 0; while (g_acc >= STEP && n < 12) { vehStep(STEP, thr, steer, turbo); copsStep(STEP); g_acc -= STEP; n++; } if (n == 12) g_acc = 0;
    if (P.turboOn && !wasTurbo) sfx(S_TURBO, .6f);
    updateWorld(dt);
    // exhaust
    if (tierOf(U_ENGINE) >= 1 && rnd() < dt * (8 + 20 * fabsf(P.thr))) { Basis B = basisYaw(V(P.x, P.y, P.z), P.yaw); float s = vScale(); vec3 e = B.at(V(.28f, 1.25f + .08f * tierOf(U_ENGINE), .43f) * s); puff(e, V(rnd(-.2f, .2f), 1.5f, rnd(-.2f, .2f)), .08f * s, .25f * s, 1.0f, V(.2f, .2f, .22f), M_MATTE); }
    // dust under the wheels when going hard
    if (fabsf(P.speed) > 4 && rnd() < dt * 12) puff(V(P.x, .1f, P.z) - V(sinf(P.yaw), 0, -cosf(P.yaw)) * bodyHL(), V(rnd(-.5f, .5f), .4f, rnd(-.5f, .5f)), .12f * vScale(), .5f, .8f, V(.55f, .5f, .42f), M_MATTE);
    P.hitT = tmax(0.f, P.hitT - dt); P.pitchV = damp(P.pitchV, 0, 6, dt); P.rollV = damp(P.rollV, 0, 5, dt);
    g_comboT += dt;
    float pr = zoneProgress(); if (pr >= Z.def->goal && !SV.cleared[Z.idx] && !RS.cleared) { RS.cleared = true; SV.cleared[Z.idx] = 1; if (Z.idx < 3) { SV.unlocked = tmax(SV.unlocked, Z.idx + 1); char s[96]; snprintf(s, sizeof s, "%s UNLOCKED", ZONES[Z.idx + 1].name); banner("ZONE FLATTENED", s, MONEY, 4); } else banner("THE CITY IS FLAT", "go home. you earned it.", MONEY, 5); sfx(S_BUY, .8f); writeSave(); }
    if (P.fuel < FUEL_S[tierOf(U_FUEL)] * .15f && P.fuel > 0) { g_lowFuelT -= dt; if (g_lowFuelT <= 0) { g_lowFuelT = .8f; sfx(S_BEEP, .35f); } }
    // audio for the engine and sirens
    A.engOn = P.fuel > 0 ? 1.f : clampf(1 - P.sputter, 0, 1); A.engRpm = clampf(fabsf(P.speed) / ENGINE_V[tierOf(U_ENGINE)], 0, 1.5f) * .8f + fabsf(P.thr) * .2f; A.engLoad = P.contact ? 1.f : fabsf(P.thr); A.engSize = clampf((vScale() - 1) / 2, 0, 1);
    float nearC = 1e9f; float pan = 0; for (auto& c : g_cops) if (!c.dead) { vec3 d = V(c.x, 0, c.z) - F.cam; float l = len(d); if (l < nearC) { nearC = l; pan = clampf(dot(norm(d), F.r), -1, 1); } }
    A.siren = clampf(1 - (nearC - 10) / 90, 0, 1) * .8f; A.sirenPan = pan;
}

// ------------------------------------------------------------------ camera and lighting
static void theme(int zi) {
    F.clouds = .5f; F.night = 0; F.shadowK = .85f; F.outline = 1; F.vignette = .35f; F.sat = 1.05f; F.dither = 1; F.irisR = 9; F.fade = 0;
    switch (zi) {
    case 0: F.sun = norm(V(.45f, .8f, .35f)); F.sunCol = V(1.25f, 1.17f, 1.0f); F.fogCol = V(.7f, .82f, .93f); F.skyTop = V(.32f, .56f, .92f); F.amb = .55f; F.ground = V(.36f, .42f, .26f); F.fogD = 330; break;
    case 1: F.sun = norm(V(-.55f, .62f, .45f)); F.sunCol = V(1.3f, 1.12f, .86f); F.fogCol = V(.86f, .8f, .68f); F.skyTop = V(.36f, .52f, .82f); F.amb = .52f; F.ground = V(.4f, .36f, .28f); F.fogD = 340; break;
    case 2: F.sun = norm(V(.85f, .25f, -.35f)); F.sunCol = V(1.55f, .86f, .52f); F.fogCol = V(.95f, .62f, .45f); F.skyTop = V(.28f, .3f, .6f); F.amb = .5f; F.ground = V(.38f, .3f, .28f); F.fogD = 380; F.clouds = .8f; break;
    case 3: F.night = 1; F.sun = norm(V(.3f, .65f, -.4f)); F.sunCol = V(.34f, .38f, .58f); F.fogCol = V(.07f, .08f, .15f); F.skyTop = V(.02f, .03f, .09f); F.amb = .6f; F.ground = V(.12f, .12f, .16f); F.fogD = 420; F.shadowK = .6f; break;
    default: F.sun = norm(V(.3f, .9f, .5f)); F.sunCol = V(1.0f, .95f, .85f); F.fogCol = V(.7f, .78f, .85f); F.skyTop = V(.35f, .55f, .9f); F.amb = .7f; F.ground = V(.4f, .36f, .3f); F.fogD = 160; F.shadowK = .7f; break;
    }
}
static void setCam(vec3 eye, vec3 tgt) {
    F.cam = eye; F.f = norm(tgt - eye); F.r = norm(cross(F.f, V(0, 1, 0))); F.u = cross(F.r, F.f);
    F.ty = tanf(31 * PI / 180); F.tx = F.ty * (float)R.W / (float)tmax(1, R.H);
}
static bool solidAt(vec3 p) {
    for (auto& b : Z.blds) { if (b.state) continue; vec3 lo = b.lo(), hi = b.hi(); if (p.x < lo.x || p.y < lo.y || p.z < lo.z || p.x >= hi.x || p.y >= hi.y || p.z >= hi.z) continue;
        int i = (int)((p.x - lo.x) / b.bs), j = (int)((p.y - lo.y) / b.bs), k = (int)((p.z - lo.z) / b.bs); if (j < b.cut && b.solid(i, j, k)) return true; }
    return false;
}
static bool segBlocked(vec3 a, vec3 b) {   // skips the first two metres: that is the mower itself
    float L = len(b - a); if (L < 2.5f) return false; for (int i = 0; i <= 20; i++) { float t = (2 + (L - 2) * i / 20.f) / L; if (solidAt(mix(a, b, t))) return true; } return false;
}
// whatever building the mower is inside loses its upper floors on screen, dollhouse style, so you can see in
static void updateCutaway() {
    float cutH = bodyH() + 1.4f;
    for (auto& b : Z.blds) {
        if (b.state == 1) continue;   // keep whatever cut it had while it comes down
        int want = 1 << 20; vec3 lo = b.lo(), hi = b.hi();
        if (b.state == 0 && g_state == ST_RUN && P.x > lo.x - 1.5f && P.z > lo.z - 1.5f && P.x < hi.x + 1.5f && P.z < hi.z + 1.5f) {
            want = tmin(b.ny - 1, tmax(1, (int)ceilf(cutH / b.bs)));
            for (int j = 1; j < want; j++) { bool slab = false; for (int kk = 1; kk < b.nz - 1 && !slab; kk++) for (int i = 1; i < b.nx - 1; i++) if (b.k[b.id(i, j, kk)]) { slab = true; break; } if (slab) { want = j; break; } }   // never leave a floor over the mower
            want = tmax(1, want);
        }
        if (want >= b.ny) want = 1 << 20;
        if (want != b.cut) { b.cut = want; b.dirty = true; }
    }
}
static void runCamera(float dt) {
    if (!g_bot && g_captured) { float k = .0025f * cfg.sens; if (fabsf(g_mx) + fabsf(g_my) > 0) g_orbitT = 2.5f; g_orbit = wrapAngle(g_orbit + g_mx * k); g_camPitch = clampf(g_camPitch + g_my * k, .12f, 1.2f); }
    g_orbitT -= dt; if (g_orbitT <= 0 && fabsf(P.speed) > 1) g_orbit = damp(g_orbit, 0, 1.5f, dt);
    if (g_wheel) { g_camDist = clampf(g_camDist * powf(.88f, (float)g_wheel), .5f, 2.2f); }
    float s = vScale(); float want = P.yaw + g_orbit; if (P.speed < -1 && g_orbitT <= 0) want = P.yaw;
    if (g_camSnap) { g_camYaw = want; } else g_camYaw += wrapAngle(want - g_camYaw) * (1 - expf(-4 * dt));
    float dist = (6.5f + 3.0f * s) * g_camDist; vec3 tgt = V(P.x, P.y + 1.1f * s, P.z);
    // look over walls rather than through them: tilt up until the view is clear, and only then pull in
    static float pitchEff = .5f; float pitch = g_camPitch; vec3 fw = dirFrom(g_camYaw, -pitch), eye = tgt - fw * dist;
    while (pitch < 1.4f && segBlocked(tgt, eye)) { pitch += .1f; fw = dirFrom(g_camYaw, -pitch); eye = tgt - fw * dist; }
    pitchEff = pitch > pitchEff ? pitch : damp(pitchEff, pitch, 3, dt); fw = dirFrom(g_camYaw, -pitchEff); eye = tgt - fw * dist;
    for (int i = 0; i <= 20; i++) { float d = 2 + (dist - 2) * i / 20.f; if (solidAt(tgt - fw * d)) { eye = tgt - fw * tmax(3.f, d - .5f); break; } }
    if (eye.y < .5f) eye.y = .5f;
    if (g_camSnap) { g_camPos = eye; g_camTgt = tgt; g_camSnap = false; } else { g_camPos = mix(g_camPos, eye, 1 - expf(-10 * dt)); g_camTgt = mix(g_camTgt, tgt, 1 - expf(-14 * dt)); }
    vec3 sh = V(0, 0, 0); if (cfg.shake || g_bot) { float k = tmin(g_shake, 1.5f) * .35f; sh = V(rnd(-k, k), rnd(-k, k), rnd(-k, k)); }
    g_shake = tmax(0.f, g_shake - dt * 2.5f) * expf(-2 * dt);
    setCam(g_camPos + sh, g_camTgt + sh * .5f);
}

// ------------------------------------------------------------------ HUD helpers
static bool proj(vec3 p, float& sx, float& sy) { vec3 d = p - F.cam; float z = dot(d, F.f); if (z < .2f) return false; sx = (dot(d, F.r) / (z * F.tx) * .5f + .5f) * R.W; sy = (.5f - dot(d, F.u) / (z * F.ty) * .5f) * R.H; return true; }
static float mouseX() { return g_cursor.x / (float)tmax(1, R.scale); } static float mouseY() { return g_cursor.y / (float)tmax(1, R.scale); }
static bool hover(float x, float y, float w, float h) { float mx = mouseX(), my = mouseY(); return !g_captured && mx >= x && my >= y && mx < x + w && my < y + h; }
static bool clicked(float x, float y, float w, float h) { return g_mbHit[0] && hover(x, y, w, h); }
static int menuList(Ui& u, const char** items, int n, int& sel, float cx, float y, float lh, int k) {
    if (g_hit[VK_UP] || g_hit['W']) { sel = (sel + n - 1) % n; sfx(S_CLICK, .5f); } if (g_hit[VK_DOWN] || g_hit['S']) { sel = (sel + 1) % n; sfx(S_CLICK, .5f); }
    int act = -1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) act = sel;
    for (int i = 0; i < n; i++) {
        float w = (float)Ui::width(items[i], k), x = cx - w / 2, yy = y + i * lh;
        if (hover(x - 10, yy - 3, w + 20, 9.f * k + 6)) { if (g_cursorMoved && sel != i) { sel = i; sfx(S_CLICK, .3f); } if (g_mbHit[0]) act = i; }
        if (i == sel) { u.hazard(x - 12, yy - 3, w + 24, 9.f * k + 6, .95f, g_t * 30); u.rect(x - 8, yy - 1, w + 16, 9.f * k + 2, INK); u.text(x, yy, items[i], HAZARD, k); }
        else u.text(x, yy, items[i], PAPER, k);
    }
    if (act >= 0) sfx(S_CLICK, .7f, 1.3f);
    return act;
}
static void stripePanel(Ui& u, float x, float y, float w, float h) { u.panel(x, y, w, h, C(.09f, .09f, .1f, .92f), STEEL); u.hazard(x + 3, y + 3, w - 6, 4, 1, g_t * 8); }

// ------------------------------------------------------------------ screens
static const char* STORY =
    "COUNTY DEPARTMENT OF PLANNING AND PERMITS\n\n"
    "RE: APPLICATION #14 - ONE (1) GARDEN SHED, 8 X 10 FT.\n\n"
    "DECISION: DENIED\n\n"
    "REASONS: SETBACK. DRAINAGE. NEIGHBOURHOOD CHARACTER. THE SHED IS TOO SHED-LIKE.\n\n"
    "YOU MAY APPEAL IN 18 TO 24 MONTHS.\n\n"
    "- - -\n\n"
    "You have mowed this lawn for thirty-one years. The mower has nine horsepower and a full tank. "
    "There is a snow plow blade in the garage. There is a welder. There is a long weekend coming up.";

static void hudRun(Ui& u) {
    int W = R.W, H = R.H;
    // world popups
    for (auto& p : g_pops) { float sx, sy; if (!proj(p.p, sx, sy)) continue; float a = clampf((2.2f - p.age) * 2, 0, 1); int k = p.big ? 2 : 1; u.textf(sx, sy, fade(p.c, a), k, 1, "%s", p.t); }
    // the government building marker
    if (Z.govBld >= 0 && Z.blds[Z.govBld].state == 0) {
        const Bld& g = Z.blds[Z.govBld]; vec3 top = g.center() + V(0, g.height() + 3, 0); float sx, sy; bool on = proj(top, sx, sy) && sx > 10 && sx < W - 10 && sy > 30 && sy < H - 40;
        if (on) { float b = sinf(g_t * 5) * 2; u.tri(sx - 6, sy - 10 + b, sx + 6, sy - 10 + b, sx, sy + b, HAZARD); u.textf(sx, sy - 22 + b, HAZARD, 1, 1, "%s", Z.def->gov); }
        else { vec3 d = g.center() - F.cam; float ax = dot(d, F.r), az = dot(d, V(F.f.x, 0, F.f.z)); float a = atan2f(ax, az); float cx = W / 2 + sinf(a) * (W / 2 - 24), cy = H / 2 - cosf(a) * (H / 2 - 30); cx = clampf(cx, 20, W - 20.f); cy = clampf(cy, 30, H - 50.f);
            u.disc(cx, cy, 7, INK); u.tri(cx + sinf(a) * 9, cy - cosf(a) * 9, cx + cosf(a) * 5, cy + sinf(a) * 5, cx - cosf(a) * 5, cy - sinf(a) * 5, HAZARD); u.textf(cx, cy + 10, HAZARD, 1, 1, "%dM", (int)len(V(d.x, 0, d.z))); }
    }
    // top left: zone and progress
    float pr = zoneProgress(), goal = Z.def->goal;
    u.panel(6, 6, 176, 42, C(.08f, .08f, .09f, .85f), STEEL); u.text(12, 10, Z.def->name, HAZARD, 1);
    u.bar(12, 23, 164, 6, pr, SV.cleared[Z.idx] ? MONEY : ORANGE, C(.2f, .2f, .22f)); u.rect(12 + floorf(164 * goal), 21, 1, 10, WHITE);
    u.textf(176, 31, PAPER, 1, 2, "%d%% FLAT", (int)(pr * 100)); u.text(12, 31, SV.cleared[Z.idx] ? "CLEARED" : "GOAL", GREY, 1);
    // top right: money
    u.textf(W - 10, 10, MONEY, 2, 2, "%s", money(SV.cash + RS.earned));
    if (g_comboT < 1.6f && g_combo > 0) { float a = clampf((1.6f - g_comboT) * 3, 0, 1); u.textf(W - 10, 32, fade(PAPER, a), 1, 2, "+%s", money(g_combo)); } else if (g_comboT >= 1.6f) g_combo = 0;
    u.textf(W - 10, 44, GREY, 1, 2, "THIS RUN %s", money(RS.earned));
    // bottom left: gauges
    float y0 = H - 46; u.panel(6, y0 - 4, 150, 46, C(.08f, .08f, .09f, .85f), STEEL);
    float am = ARMOR_HP[tierOf(U_ARMOR)]; u.text(12, y0, "ARMOR", PAPER, 1); u.bar(60, y0 + 1, 88, 6, P.armor / am, P.hitT > 0 ? WHITE : RED, C(.2f, .2f, .22f));
    float fm = FUEL_S[tierOf(U_FUEL)]; bool low = P.fuel < fm * .15f; u.text(12, y0 + 12, "FUEL", low && fmodf(g_t, .6f) < .3f ? RED : PAPER, 1); u.bar(60, y0 + 13, 88, 6, P.fuel / fm, HAZARD, C(.2f, .2f, .22f));
    float tm = TURBO_S[tierOf(U_TURBO)]; u.text(12, y0 + 24, "TURBO", tm > 0 ? PAPER : GREY, 1); if (tm > 0) u.bar(60, y0 + 25, 88, 6, P.turbo / tm, P.turboOn ? WHITE : SKY, C(.2f, .2f, .22f)); else u.text(60, y0 + 24, "NOT FITTED", GREY, 1);
    // bottom right: heat
    int alive = 0; for (auto& c : g_cops) if (!c.dead) alive++;
    if (alive > 0) { u.panel(W - 112, H - 30, 106, 24, C(.08f, .08f, .09f, .85f), fmodf(g_t, .5f) < .25f ? RED : C(.2f, .3f, .9f)); u.textf(W - 59, H - 22, PAPER, 1, 1, "POLICE: %d", alive); }
    if (P.fuel <= 0) u.textf(W / 2, H / 2 + 30, RED, 2, 1, "OUT OF GAS");
    if (g_stT < 6 && !g_bot) { float a = clampf(6 - g_stT, 0, 1); u.textf(W / 2, H - 20, fade(PAPER, a), 1, 1, "WASD DRIVE   SHIFT TURBO   MOUSE LOOK   SPACE HORN   ESC PAUSE"); }
}
static void hudBanner(Ui& u) {
    if (g_bannerT >= g_bannerDur) return; float t = g_bannerT, a = clampf(t * 6, 0, 1) * clampf((g_bannerDur - t) * 3, 0, 1); int W = R.W;
    int k = 3; float w = (float)Ui::width(g_banner, k); float y = R.H * .24f; float slide = (1 - clampf(t * 5, 0, 1)) * 60;
    u.hazard(0, y - 8, (float)W, 4, a, g_t * 40); u.hazard(0, y + 9 * k + 14, (float)W, 4, a, -g_t * 40); u.rect(0, y - 4, (float)W, 9.f * k + 18, C(0, 0, 0, .55f * a));
    u.text(W / 2 - w / 2 + slide, y, g_banner, fade(g_bannerCol, a), k); if (g_sub[0]) u.textf(W / 2 - slide, y + 9 * k + 4, fade(PAPER, a), 1, 1, "%s", g_sub);
}

static void titleScreen(Ui& u) {
    int W = R.W, H = R.H; float a = clampf(g_stT * 2, 0, 1);
    u.rect(0, 0, (float)W, (float)H, C(0, 0, 0, .25f));
    int k = W >= 600 ? 5 : 4; const char* t1 = "PERMIT"; const char* t2 = "DENIED";
    float ty = H * .14f; u.textf(W / 2, ty, fade(PAPER, a), k, 1, "%s", t1);
    // the stamp: red, tilted look by offset rows, with a frame
    float w2 = (float)Ui::width(t2, k); float sx = W / 2 - w2 / 2, sy = ty + 9 * k + 8; Col red = fade(C(.9f, .15f, .12f), a);
    u.frame(sx - 8, sy - 6, w2 + 16, 9.f * k + 12, red, 3); u.text(sx, sy, t2, red, k);
    u.textf(W / 2, sy + 9 * k + 14, fade(HAZARD, a), 1, 1, "A LAWN MOWER. A GRUDGE. A WHOLE CITY.");
    const char* items[3] = { SV.seenIntro ? "CONTINUE" : "START", "OPTIONS", "QUIT" };
    int act = menuList(u, items, 3, g_sel, W / 2.f, H * .6f, 27, 2);
    if (act == 0) { if (!SV.seenIntro) { g_state = ST_STORY; g_stT = 0; } else { g_state = ST_GARAGE; g_stT = 0; g_sel = 0; loadGarage(); } }
    if (act == 1) { g_options = true; g_optSel = 0; }
    if (act == 2) g_quit = true;
    u.textf(W - 6, H - 12, GREY, 1, 2, "F11 FULLSCREEN");
}
static void storyScreen(Ui& u) {
    int W = R.W, H = R.H; float pw = tmin(W - 40.f, 420.f), ph = H - 40.f, px = W / 2 - pw / 2, py = 20;
    u.rect(0, 0, (float)W, (float)H, C(0, 0, 0, .6f)); u.rect(px + 4, py + 4, pw, ph, C(0, 0, 0, .5f)); u.rect(px, py, pw, ph, PAPER);
    std::string s(STORY); size_t n = tmin(s.size(), (size_t)(g_stT * 70)); std::string shown = s.substr(0, n);
    u.para(px + 14, py + 14, pw - 28, shown.c_str(), INK, 1, 12);
    if (n > 140) { float st = clampf((g_stT - 2.2f) * 4, 0, 1); if (st > 0) { const char* d = "DENIED"; int k = 3; float w = (float)Ui::width(d, k); float x = px + pw - w - 30, y = py + ph - 9 * k - 30; Col red = C(.85f, .12f, .1f, .85f * st); u.frame(x - 6, y - 5, w + 12, 9.f * k + 10, red, 2); u.text(x, y, d, red, k, false); } }
    if (n >= s.size()) u.textf(W / 2, H - 16, fmodf(g_t, 1) < .6f ? HAZARD : PAPER, 1, 1, "PRESS ENTER. GO TO THE GARAGE.");
    if (g_hit[VK_RETURN] || g_hit[VK_SPACE] || g_mbHit[0] || g_hit[VK_ESCAPE]) { if (n < s.size()) g_stT = 99; else { SV.seenIntro = 1; writeSave(); g_state = ST_GARAGE; g_stT = 0; g_sel = 0; loadGarage(); sfx(S_CLICK, .6f); } }
}
static void optionsScreen(Ui& u) {
    int W = R.W, H = R.H; u.rect(0, 0, (float)W, (float)H, C(0, 0, 0, .6f)); float pw = 300, ph = 170, px = W / 2 - pw / 2, py = H / 2 - ph / 2; stripePanel(u, px, py, pw, ph);
    u.textf(W / 2, py + 14, HAZARD, 2, 1, "OPTIONS");
    char l[6][48]; snprintf(l[0], 48, "VOLUME  %d", cfg.volume); snprintf(l[1], 48, "MUSIC  %d", cfg.music); snprintf(l[2], 48, "PIXELS  %s", cfg.lines == 270 ? "CHUNKY" : cfg.lines == 360 ? "NORMAL" : "FINE");
    snprintf(l[3], 48, "FULLSCREEN  %s", cfg.fullscreen ? "ON" : "OFF"); snprintf(l[4], 48, "SCREEN SHAKE  %s", cfg.shake ? "ON" : "OFF"); snprintf(l[5], 48, "BACK");
    const char* it[6] = { l[0], l[1], l[2], l[3], l[4], l[5] };
    int act = menuList(u, it, 6, g_optSel, W / 2.f, py + 42, 19, 1);
    int dir = (g_hit[VK_LEFT] || g_hit['A']) ? -1 : (g_hit[VK_RIGHT] || g_hit['D'] || act >= 0) ? 1 : 0;
    if (dir) {
        int s = g_optSel;
        if (s == 0) cfg.volume = (cfg.volume + dir * 10 + 110) % 110; if (s == 1) cfg.music = (cfg.music + dir * 10 + 110) % 110;
        if (s == 2) { cfg.lines = cfg.lines == 270 ? (dir > 0 ? 360 : 540) : cfg.lines == 360 ? (dir > 0 ? 540 : 270) : (dir > 0 ? 270 : 360); R.targetLines = cfg.lines; R.dirty = true; }
        if (s == 3) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 4) cfg.shake ^= 1;
        if (s == 5 && act == 5) { g_options = false; } A.volume = cfg.volume / 100.f; A.musicVolume = cfg.music / 100.f; A.setSong(A.song, g_state == ST_RUN ? .55f : .4f); saveCfg();
    }
    if (g_hit[VK_ESCAPE]) g_options = false;
}
static void garageScreen(Ui& u) {
    int W = R.W, H = R.H;
    u.textf(W / 2, 8, MONEY, 2, 1, "%s", money(SV.cash));
    u.textf(W / 2, H - 52, HAZARD, 2, 1, "%s", machineName());
    // upgrades
    float lw = 216, lx = 6, ly = 30; stripePanel(u, lx, ly, lw, 5 * 42 + 26); u.text(lx + 10, ly + 12, "UPGRADES", HAZARD, 1);
    static const char* DESC[U_COUNT] = { "HITS HARDER, REACHES HIGHER", "FASTER, HARDER RAMS", "SHRUG OFF COPS AND RUBBLE", "LONGER RAMPAGES", "HOLD SHIFT: 2X DAMAGE BURST" };
    if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + U_COUNT - 1) % U_COUNT; sfx(S_CLICK, .4f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % U_COUNT; sfx(S_CLICK, .4f); }
    int buy = -1; if (g_hit[VK_RETURN]) buy = g_sel;
    for (int i = 0; i < U_COUNT; i++) {
        float y = ly + 28 + i * 42; bool sel = i == g_sel; if (hover(lx + 4, y - 3, lw - 8, 40)) { if (g_cursorMoved) g_sel = i; if (g_mbHit[0]) buy = i; }
        if (sel) u.rect(lx + 4, y - 3, lw - 8, 40, C(1, .78f, .1f, .16f));
        u.text(lx + 10, y, UNAME[i], sel ? HAZARD : PAPER, 1);
        for (int t = 0; t < MAXT; t++) u.rect(lx + 92 + t * 9, y + 1, 7, 6, t < SV.tier[i] ? HAZARD : C(.25f, .25f, .27f));
        double c = upCost(i); if (SV.tier[i] >= MAXT) u.textf(lx + lw - 10, y, MONEY, 1, 2, "MAX"); else u.textf(lx + lw - 10, y, SV.cash >= c ? MONEY : RED, 1, 2, "%s", money(c));
        u.text(lx + 10, y + 12, DESC[i], GREY, 1);
        char st[64]; int t = SV.tier[i]; int n = tmin(t + 1, MAXT);
        switch (i) { case 0: snprintf(st, 64, "POWER %d > %d", (int)BLADE_P[t], (int)BLADE_P[n]); break; case 1: snprintf(st, 64, "TOP SPEED %d > %d", (int)(ENGINE_V[t] * 3.6f), (int)(ENGINE_V[n] * 3.6f)); break; case 2: snprintf(st, 64, "ARMOR %d > %d", (int)ARMOR_HP[t], (int)ARMOR_HP[n]); break;
            case 3: snprintf(st, 64, "%d SEC > %d SEC", (int)FUEL_S[t], (int)FUEL_S[n]); break; default: snprintf(st, 64, "%.1f SEC > %.1f SEC", TURBO_S[t], TURBO_S[n]); break; }
        if (t >= MAXT) { char* p = strstr(st, " >"); if (p) *p = 0; } u.text(lx + 10, y + 24, st, sel ? PAPER : GREY, 1);
    }
    if (buy >= 0) { double c = upCost(buy); if (SV.tier[buy] < MAXT && SV.cash >= c) { SV.cash -= c; SV.tier[buy]++; writeSave(); sfx(S_BUY, .8f); g_flash = .25f; g_flashCol = V(1, .9f, .4f); } else sfx(S_DENY, .5f); }
    // zones
    float rw = 204, rx = W - rw - 6, ry = 30; stripePanel(u, rx, ry, rw, 4 * 42 + 26); u.text(rx + 10, ry + 12, "WHERE TO", HAZARD, 1);
    if (g_hit[VK_LEFT] || g_hit['A']) { do g_zoneSel = (g_zoneSel + 3) % 4; while (g_zoneSel > SV.unlocked); sfx(S_CLICK, .4f); }
    if (g_hit[VK_RIGHT] || g_hit['D']) { do g_zoneSel = (g_zoneSel + 1) % 4; while (g_zoneSel > SV.unlocked); sfx(S_CLICK, .4f); }
    if (g_hit[VK_TAB]) { g_zoneSel = (g_zoneSel + 1) % (SV.unlocked + 1); sfx(S_CLICK, .4f); }
    for (int i = 0; i < 4; i++) {
        float y = ry + 28 + i * 42; bool lock = i > SV.unlocked, sel = i == g_zoneSel; if (!lock && clicked(rx + 4, y - 3, rw - 8, 40)) { g_zoneSel = i; sfx(S_CLICK, .5f); }
        if (sel) { u.rect(rx + 4, y - 3, rw - 8, 40, C(1, .78f, .1f, .16f)); u.frame(rx + 4, y - 3, rw - 8, 40, HAZARD); }
        u.text(rx + 10, y + 1, lock ? "LOCKED" : ZONES[i].name, lock ? GREY : sel ? HAZARD : PAPER, 1);
        if (!lock) {
            int nb = 0, nf = 0; double tot = 0, fl = 0; (void)nb; (void)nf; const std::string& f = SV.flat[i]; for (char ch : f) if (ch == '1') nf++;
            u.textf(rx + rw - 10, y + 1, SV.cleared[i] ? MONEY : GREY, 1, 2, "%s", SV.cleared[i] ? "CLEARED" : "");
            u.textf(rx + 10, y + 12, GREY, 1, 0, "%s", ZONES[i].gov); u.textf(rx + 10, y + 24, PAPER, 1, 0, "%d FLATTENED", nf); (void)tot; (void)fl;
        } else u.textf(rx + 10, y + 12, GREY, 1, 0, "FLATTEN %s", ZONES[i - 1].name);
    }
    // go button
    float bw = rw, bx = rx, by = ry + 4 * 42 + 34; bool hov = hover(bx, by, bw, 26);
    u.hazard(bx, by, bw, 26, 1, g_t * 20); u.rect(bx + 3, by + 3, bw - 6, 20, hov ? C(.25f, .05f, .03f) : INK); u.textf(bx + bw / 2, by + 9, hov ? WHITE : HAZARD, 1, 1, "WRECK %s  [SPACE]", ZONES[g_zoneSel].name);
    u.para(rx + 4, by + 34, bw - 8, ZONES[g_zoneSel].blurb, GREY, 1, 11);
    if (g_hit[VK_SPACE] || clicked(bx, by, bw, 26)) { sfx(S_HORN, .7f); startRun(g_zoneSel); return; }
    if (g_hit[VK_ESCAPE]) { g_state = ST_TITLE; g_stT = 0; g_sel = 0; loadZone(SV.unlocked); }
    u.textf(W / 2, H - 14, GREY, 1, 1, "W/S PICK   ENTER BUY   A/D ZONE   SPACE GO   ESC TITLE");
}
static void resultScreen(Ui& u) {
    int W = R.W, H = R.H; float a = clampf(g_stT * 3, 0, 1); u.rect(0, 0, (float)W, (float)H, C(0, 0, 0, .45f * a));
    float pw = 320, ph = 230, px = W / 2 - pw / 2, py = H / 2 - ph / 2; stripePanel(u, px, py, pw, ph);
    const char* head = RS.reason == END_FUEL ? "OUT OF GAS" : RS.reason == END_BUSTED ? "BUSTED" : "HEADED HOME";
    u.textf(W / 2, py + 16, RS.reason == END_BUSTED ? RED : HAZARD, 3, 1, "%s", head);
    float y = py + 52; auto row = [&](const char* l, const char* v, Col c) { u.text(px + 20, y, l, PAPER, 1); u.textf(px + pw - 20, y, c, 1, 2, "%s", v); y += 13; };
    char b[64];
    snprintf(b, 64, "%d", RS.cells); row("BLOCKS SMASHED", b, PAPER); snprintf(b, 64, "%d", RS.blds); row("BUILDINGS FLATTENED", b, PAPER); snprintf(b, 64, "%d", RS.props); row("STUFF RUN OVER", b, PAPER); snprintf(b, 64, "%d", RS.cops); row("POLICE WRECKED", b, PAPER);
    y += 4; row("EARNED", money(RS.earned), MONEY); if (RS.bail > 0) row("BAIL (20%)", money(-RS.bail), RED); row("BANK", money(SV.cash), MONEY);
    y += 4; snprintf(b, 64, "%d%%  (GOAL %d%%)", (int)(zoneProgress() * 100), (int)(Z.def->goal * 100)); row(Z.def->name, b, SV.cleared[Z.idx] ? MONEY : ORANGE);
    if (RS.cleared) u.textf(W / 2, y + 4, MONEY, 1, 1, Z.idx < 3 ? "ZONE FLATTENED! %s IS OPEN" : "THE WHOLE CITY IS FLAT", Z.idx < 3 ? ZONES[Z.idx + 1].name : "");
    u.textf(W / 2, py + ph - 16, fmodf(g_t, 1) < .6f ? HAZARD : PAPER, 1, 1, "ENTER: BACK TO THE GARAGE");
    if (g_stT > .6f && (g_hit[VK_RETURN] || g_hit[VK_SPACE] || g_mbHit[0] || g_hit[VK_ESCAPE])) {
        sfx(S_CLICK, .6f); if (SV.cleared[3] && !SV.ended) { SV.ended = 1; writeSave(); g_state = ST_ENDING; g_stT = 0; loadGarage(); } else { g_state = ST_GARAGE; g_stT = 0; loadGarage(); }
    }
}
static void endingScreen(Ui& u) {
    int W = R.W, H = R.H; float pw = tmin(W - 40.f, 420.f), ph = H - 60.f, px = W / 2 - pw / 2, py = 30;
    u.rect(0, 0, (float)W, (float)H, C(0, 0, 0, .6f)); u.rect(px, py, pw, ph, PAPER);
    const char* txt = "COUNTY DEPARTMENT OF PLANNING AND PERMITS\n\nRE: APPLICATION #15 - ONE (1) GARDEN SHED, 8 X 10 FT.\n\n"
        "DECISION: APPROVED\n\nREASONS: THERE IS NO LONGER ANYTHING FOR IT TO BE TOO CLOSE TO.\n\nPLEASE STOP.\n\n- - -\n\nYou build the shed. It is a very good shed. The mower goes in it.";
    std::string s(txt); size_t n = tmin(s.size(), (size_t)(g_stT * 60)); u.para(px + 14, py + 14, pw - 28, s.substr(0, n).c_str(), INK, 1, 12);
    if (n >= s.size()) { const char* d = "APPROVED"; int k = 3; float w = (float)Ui::width(d, k); Col g = C(.1f, .55f, .2f, .9f); u.frame(px + pw - w - 36, py + ph - 60, w + 12, 9.f * k + 10, g, 2); u.text(px + pw - w - 30, py + ph - 55, d, g, k, false);
        u.textf(W / 2, H - 18, HAZARD, 1, 1, "THANKS FOR PLAYING. ENTER: KEEP WRECKING"); }
    if (g_hit[VK_RETURN] || g_mbHit[0]) { if (n < s.size()) g_stT = 99; else { g_state = ST_GARAGE; g_stT = 0; } }
}
static void pauseScreen(Ui& u) {
    int W = R.W, H = R.H; u.rect(0, 0, (float)W, (float)H, C(0, 0, 0, .55f)); float pw = 220, ph = 130, px = W / 2 - pw / 2, py = H / 2 - ph / 2; stripePanel(u, px, py, pw, ph);
    u.textf(W / 2, py + 14, HAZARD, 2, 1, "PAUSED");
    const char* it[4] = { "KEEP WRECKING", "HEAD HOME", "OPTIONS", "QUIT GAME" };
    int act = menuList(u, it, 4, g_pauseSel, W / 2.f, py + 44, 19, 1);
    if (act == 0 || g_hit[VK_ESCAPE]) g_paused = false; if (act == 1) endRun(END_RETREAT); if (act == 2) { g_options = true; g_optSel = 0; } if (act == 3) { endRun(END_RETREAT); g_quit = true; }
}

// ------------------------------------------------------------------ building the frame
static void sceneDyn() {
    MB mb = { &F.dyn };
    if (g_state == ST_RUN || g_state == ST_RESULT) {
        drawMower(mb, V(P.x, P.y, P.z), P.yaw, P.pitchV, P.rollV, P.wheel, g_t, Z.idx >= 2);
        for (auto& c : g_cops) drawCop(mb, c, g_t);
    }
    for (auto& d : g_deb) { float s = d.s * clampf(d.life / .8f, 0, 1); if (s < .01f) continue; Basis B = basisAxis(d.p, d.ax, d.ang); mb.obox(B, V(-s, -s, -s) * .5f, V(s, s, s) * .5f, d.col, d.mat); }
    for (auto& p : g_puff) { float k = clampf(p.life / p.max * 2, 0, 1); float s = p.s * (p.mat == M_UNLIT ? k : (.4f + .6f * k)); if (p.mat == M_MATTE) s *= clampf(p.life * 2, 0, 1); mb.box(p.p - V(s, s, s), p.p + V(s, s, s), p.col, p.mat); }
    if (g_state == ST_RUN && Z.govBld >= 0 && Z.blds[Z.govBld].state == 0) { const Bld& g = Z.blds[Z.govBld]; vec3 c = g.center() + V(0, g.height() + 4 + sinf(g_t * 2) * .5f, 0); Basis B = basisYaw(c, g_t * 1.5f); mb.obox(B, V(-.8f, 0, -.15f), V(.8f, 1.6f, .15f), HEX(0xf0b818), M_UNLIT); mb.obox(B, V(-.25f, -1.4f, -.15f), V(.25f, 0, .15f), HEX(0xf0b818), M_UNLIT); }
}
static void sceneLights() {
    if (g_scene == 9) { Light l = { V(0, 4.6f, -.85f), 14, V(1.2f, 1.0f, .7f) }; F.lights.push_back(l); return; }
    float k = Z.idx == 3 ? 1.f : Z.idx == 2 ? .45f : Z.idx == 1 ? .0f : 0; if (k > 0) for (auto& p : Z.lamps) { if (fabsf(p.x - F.cam.x) > 70 || fabsf(p.z - F.cam.z) > 70) continue; Light l = { p, 13, V(1.0f, .78f, .45f) * k }; F.lights.push_back(l); }
    if (g_state == ST_RUN) {
        for (auto& c : g_cops) if (!c.dead) { float fl = fmodf(g_t * 4 + c.x, 1) < .5f ? 1.f : 0.f; Light l = { V(c.x, 2.2f, c.z), 9, fl > .5f ? V(1.4f, .1f, .1f) : V(.1f, .25f, 1.6f) }; F.lights.push_back(l); }
        for (auto& e : g_emit) if (e.kind == 1) { Light l = { e.p + V(0, 1, 0), 7, V(1.6f, .7f, .2f) * (.8f + .4f * rnd()) }; F.lights.push_back(l); }
        if (Z.idx >= 2) { vec3 f = V(sinf(P.yaw), 0, -cosf(P.yaw)); Light l = { V(P.x, 1.2f, P.z) + f * (4 * vScale()), 9 * vScale(), V(1.2f, 1.1f, .9f) * (Z.idx == 3 ? 1.f : .4f) }; F.lights.push_back(l); }
    }
}
static void buildFrame(float dt) {
    F.clear(); F.time = g_t; Ui u = { &F.ui, R.W, R.H };
    if (g_scene == 9) theme(9); else theme(Z.idx);
    if (g_state == ST_RUN || g_state == ST_RESULT) { if (g_state == ST_RUN && !g_paused) runCamera(dt); F.shadowC = V(P.x, 0, P.z); F.shadowR = Z.idx == 3 ? 75 : 50; }
    else if (g_scene == 9) { float a = .55f; setCam(V(sinf(a) * 5.2f, 2.3f, cosf(a) * 5.2f + .3f), V(0, .85f, .3f)); F.shadowC = V(0, 0, 0); F.shadowR = 12; }
    else { float a = g_t * .05f; vec3 c = V(Z.SX / 2, 0, Z.SZ / 2); float r = Z.SX * .62f; setCam(c + V(sinf(a) * r, 28 + Z.idx * 12, cosf(a) * r), c + V(0, 4, 0)); F.shadowC = c; F.shadowR = Z.SX * .6f; }
    if (g_scene == 9) { MB mb = { &F.dyn }; float yaw = g_t * .4f + PI; drawMower(mb, V(0, 0, 0), yaw, 0, 0, 0, g_t, true); }
    else sceneDyn();
    sceneLights();
    F.flash = g_flash; F.flashCol = g_flashCol; g_flash = tmax(0.f, g_flash - dt * 1.5f);
    F.fade = clampf(g_fade, 0, 1); g_fade = tmax(0.f, g_fade - dt * 2.5f);
    switch (g_state) {
    case ST_TITLE: if (!g_options) titleScreen(u); break;
    case ST_STORY: storyScreen(u); break;
    case ST_GARAGE: if (!g_options) garageScreen(u); break;
    case ST_RUN: hudRun(u); hudBanner(u); if (g_paused && !g_options) pauseScreen(u); break;
    case ST_RESULT: resultScreen(u); break;
    case ST_ENDING: endingScreen(u); break;
    }
    if (g_options) optionsScreen(u);
    if (g_state != ST_RUN) hudBanner(u);
}

// ------------------------------------------------------------------ main loop
static void frame(float dt) {
    g_t += dt; g_stT += (g_state == ST_RUN) ? 0 : dt; g_bannerT += dt; for (int i = 0; i < S_COUNT; i++) g_sndT[i] -= dt;
    if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
    if (g_lostFocus) { g_lostFocus = false; if (g_state == ST_RUN) g_paused = true; }
    if (g_state == ST_RUN) {
        if (g_hit[VK_ESCAPE] && !g_paused && !g_options) { g_paused = true; g_pauseSel = 0; g_hit[VK_ESCAPE] = false; }
        if (!g_paused && !g_options) runUpdate(dt); else { A.engOn = 0; A.siren = 0; }
        capture(!g_paused && !g_options && g_focus && !g_bot);
    } else {
        capture(false); A.engOn = 0; A.siren = 0; if (g_scene != 9 && g_scene >= 0) updateWorld(dt);
        if (g_state == ST_RESULT || g_state == ST_TITLE) {}
    }
    A.rumble = tmax(0.f, (float)A.rumble - dt * .6f);
    buildFrame(dt);
    R.draw(F);
    memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_wheel = 0; g_mx = g_my = 0; g_cursorMoved = false;
}
static void pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }

// ------------------------------------------------------------------ self-test (build.bat runs it when obj\autotest exists)
static void shot(const char* name) {
    snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name); R.draw(F);
    if (g_state == ST_RUN) { int in = -1; for (int i = 0; i < (int)Z.blds.size(); i++) { vec3 lo = Z.blds[i].lo(), hi = Z.blds[i].hi(); if (P.x > lo.x && P.z > lo.z && P.x < hi.x && P.z < hi.z) in = i; }
        LOG("  %s: player %.1f %.1f yaw %.2f, eye %.1f %.1f %.1f, tgt %.1f %.1f %.1f, eyeSolid %d, inside %d (%s state %d cut %d ny %d)", name, P.x, P.z, P.yaw, F.cam.x, F.cam.y, F.cam.z, g_camTgt.x, g_camTgt.y, g_camTgt.z, (int)solidAt(F.cam), in, in >= 0 ? Z.blds[in].name : "-", in >= 0 ? Z.blds[in].state : -1, in >= 0 ? Z.blds[in].cut : -1, in >= 0 ? Z.blds[in].ny : -1); }
}
static void simFrames(int n, const char* shotName = 0, int shotAt = -1) {
    for (int i = 0; i < n && !g_quit; i++) { pump(); frame(1.f / 60); if (shotName && i == shotAt) { buildFrame(0); shot(shotName); } }
}
static void runShots() {
    LOG("self-test start");
    for (int z = 0; z < 4; z++) { buildZone(Z, z); int cells = 0; double tough = 0; for (auto& b : Z.blds) { cells += b.total; } LOG("zone %d %s: %d buildings %d cells %d props value %s (%dx%d m)", z, Z.def->name, (int)Z.blds.size(), cells, (int)Z.props.size(), money(Z.value), (int)Z.SX, (int)Z.SZ); (void)tough; }
    resetSave(); SV.seenIntro = 1;
    loadZone(0); g_state = ST_TITLE; g_stT = 0; simFrames(80, "00_title", 79);
    g_state = ST_STORY; g_stT = 0; SV.seenIntro = 0; simFrames(400, "01_story", 399); SV.seenIntro = 1;
    loadGarage(); g_state = ST_GARAGE; g_stT = 0; simFrames(30, "02_garage", 29);
    g_options = true; simFrames(5, "03_options", 4); g_options = false;
    static const int tiers[4][U_COUNT] = { { 0, 0, 0, 0, 0 }, { 2, 2, 2, 2, 1 }, { 3, 3, 3, 3, 2 }, { 5, 4, 5, 4, 4 } };
    g_bot = true;
    for (int z = 0; z < 4; z++) {
        for (int i = 0; i < U_COUNT; i++) SV.tier[i] = tiers[z][i]; SV.flat[z].clear();
        double before = SV.cash; startRun(z); char nm[64];
        snprintf(nm, 64, "1%d_start", z); simFrames(30, nm, 29);
        LARGE_INTEGER f0, f1, fq; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&f0); int frames = 0; bool gotCollapse = false; int shotN = 0;
        for (int i = 0; i < 60 * 70 && g_state == ST_RUN && !g_quit; i++) {
            pump(); frame(1.f / 60); frames++;
            if (!gotCollapse) for (auto& b : Z.blds) if (b.state == 1 && b.t > .5f) { gotCollapse = true; buildFrame(0); snprintf(nm, 64, "1%d_collapse", z); shot(nm); break; }
            if (i % (60 * 15) == 60 * 15 - 1 && shotN < 4) { buildFrame(0); snprintf(nm, 64, "1%d_run%d", z, shotN++); shot(nm); }
        }
        QueryPerformanceCounter(&f1); double ms = (f1.QuadPart - f0.QuadPart) * 1000.0 / fq.QuadPart / tmax(1, frames);
        if (g_state == ST_RUN) endRun(END_RETREAT);
        LOG("run zone %d: earned %s, %d blocks, %d buildings, %d props, %d cops, progress %d%%, armor left %d, %.2f ms/frame, %d debris", z, money(RS.earned), RS.cells, RS.blds, RS.props, RS.cops, (int)(zoneProgress() * 100), (int)P.armor, ms, (int)g_deb.size());
        snprintf(nm, 64, "1%d_result", z); simFrames(40, nm, 39); (void)before;
    }
    g_bot = false; g_state = ST_ENDING; g_stT = 99; loadGarage(); simFrames(5, "20_ending", 4);
    LOG("self-test done");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool shots = cmd && strstr(cmd, "--shots"); g_quiet = shots;
    char lp[MAX_PATH]; if (shots) { snprintf(lp, MAX_PATH, "%stest_results", g_dir); CreateDirectoryA(lp, 0); snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%sexpland.log", g_dir);
    g_log = fopen(lp, "w");
    chooseDataDir(); if (!shots) { loadCfg(); loadSave(); } else { cfg.fullscreen = 0; cfg.volume = 0; }
    SetProcessDPIAware(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "PermitDenied"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("PermitDenied", "PERMIT DENIED", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    ShowWindow(g_wnd, shots ? SW_SHOWNOACTIVATE : SW_SHOW);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (cfg.fullscreen) setFullscreen(true);
    loadPixFont(); R.init(g_wnd, hi, true, shots ? 360 : cfg.lines); if (shots) R.vsync = false;
    A.init(cfg.volume / 100.f, shots ? 0 : cfg.music / 100.f); A.setSong(0, .4f);
    if (shots) { runShots(); }
    else {
        loadZone(SV.unlocked); g_state = ST_TITLE;
        LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
        while (!g_quit) { pump(); if (g_quit) break; QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart); t0 = t1; dt = clampf(dt, 0, .05f);
            if (IsIconic(g_wnd)) { Sleep(30); continue; } frame(dt); }
        if (g_state == ST_RUN) endRun(END_RETREAT);
    }
    writeSave(); saveCfg(); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); timeEndPeriod(1);
    return 0;
}
