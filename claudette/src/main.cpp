// CLAUDETTE'S CRAZY GOLF - eighteen holes of 3D mini golf. Raw Win32 + Vulkan + waveOut, no libraries.
// No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <thread>
#include <atomic>
#include <functional>
#include <algorithm>
#include <string>
#include "mesh.h"
#include "ui.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "CLAUDETTE'S CRAZY GOLF", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings and records
struct Config { int volume, music, fullscreen, vsync, lines, guide, outlines, dither; float sens; };
static Config cfg = { 80, 55, 1, 1, 360, 1, 1, 1, 1.0f };
static char g_data[MAX_PATH];   // where settings and records live: next to the exe, or %APPDATA%\Claudette if that folder is read-only
static void chooseDataDir() {
    snprintf(g_data, MAX_PATH, "%s", g_dir); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%sclaudette.cfg", g_dir); FILE* f = fopen(p, "a"); if (f) { fclose(f); return; }
    const char* ad = getenv("APPDATA"); if (!ad || !*ad) return; snprintf(g_data, MAX_PATH, "%s\\Claudette\\", ad); CreateDirectoryA(g_data, 0);
}
static FILE* openSafe(const char* path, char* tmp) { snprintf(tmp, MAX_PATH, "%s.tmp", path); return fopen(tmp, "w"); }   // write beside, then swap in
static void closeSafe(FILE* f, const char* path, const char* tmp) { bool ok = fflush(f) == 0 && !ferror(f); fclose(f); if (ok) MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); else DeleteFileA(tmp); }
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%sclaudette.cfg", g_data); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(music) I(fullscreen) I(vsync) I(lines) I(guide) I(outlines) I(dither) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
#undef I
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.sens = clampf(cfg.sens, .2f, 3); if (cfg.lines != 270 && cfg.lines != 540) cfg.lines = 360; cfg.guide = (int)clampf((float)cfg.guide, 0, 2); cfg.fullscreen &= 1; cfg.vsync &= 1; cfg.outlines &= 1; cfg.dither &= 1;
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH], tp[MAX_PATH]; cfgPath(p); FILE* f = openSafe(p, tp); if (!f) return; fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nvsync %d\nlines %d\nguide %d\noutlines %d\ndither %d\nsens %.2f\n", cfg.volume, cfg.music, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.guide, cfg.outlines, cfg.dither, cfg.sens); closeSafe(f, p, tp); }

struct Save { int course[4]; int hole[18]; };   // 0 = not played yet
static Save SV;
static void savPath(char* o) { snprintf(o, MAX_PATH, "%sclaudette.sav", g_data); }
static void loadSave() { memset(&SV, 0, sizeof SV); char p[MAX_PATH]; savPath(p); FILE* f = fopen(p, "r"); if (!f) return; char k[32]; int i, v; while (fscanf(f, "%31s %d %d", k, &i, &v) == 3) { if (!strcmp(k, "course") && i >= 0 && i < 4) SV.course[i] = v; if (!strcmp(k, "hole") && i >= 0 && i < 18) SV.hole[i] = v; } fclose(f); }
static void writeSave() { if (g_quiet) return; char p[MAX_PATH], tp[MAX_PATH]; savPath(p); FILE* f = openSafe(p, tp); if (!f) return; for (int i = 0; i < 4; i++) fprintf(f, "course %d %d\n", i, SV.course[i]); for (int i = 0; i < 18; i++) fprintf(f, "hole %d %d\n", i, SV.hole[i]); closeSafe(f, p, tp); }

// ------------------------------------------------------------------ input
static bool g_lostFocus; static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_mbUp[2], g_focus = true, g_captured, g_quit, g_resized; static float g_mx, g_my; static int g_wheel; static POINT g_cursor; static bool g_cursorMoved;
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
    case WM_KILLFOCUS: g_focus = false; clearInput(); g_lostFocus = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; if (!(lp & (1 << 30))) g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; g_mbUp[0] = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; g_mbUp[1] = true; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; if (p.x != g_cursor.x || p.y != g_cursor.y) g_cursorMoved = true; g_cursor = p; return 0; }
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
        if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) { static int lx = -1, ly; float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f; if (lx >= 0) { g_mx += (r.data.mouse.lLastX - lx) * sx; g_my += (r.data.mouse.lLastY - ly) * sy; } lx = r.data.mouse.lLastX; ly = r.data.mouse.lLastY; } else { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } } break; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static bool g_fsTouched;
static void setFullscreen(bool on) {
    static WINDOWPLACEMENT old = { sizeof(WINDOWPLACEMENT) }; static bool cur = false, have = false; g_fsTouched = true;
    if (on && !cur) have = GetWindowPlacement(g_wnd, &old) != 0; if (on == cur) return; cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); if (have) SetWindowPlacement(g_wnd, &old); SetWindowPos(g_wnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED); }
}

// ------------------------------------------------------------------ the solver (build-time tests and the demo bot)
static void parallelFor(int n, const Hole& h0, const std::function<void(int, Hole&)>& fn);
struct Sim { float yaw, pw; Ball b; u32 end; float cost; };
static std::vector<float> distField(const Hole& h) {   // tiles to the cup, rolling only (no climbing walls), teleporters count as one tile
    std::vector<float> d(h.W * h.H, 1e9f); if (h.cupI < 0) return d; std::vector<int> q; d[h.cupJ * h.W + h.cupI] = 0; q.push_back(h.cupJ * h.W + h.cupI);
    auto canRoll = [&](int ai, int aj, int bi, int bj) -> bool {   // can a ball roll from tile a onto tile b?
        const Tile& A = h.at(ai, aj); const Tile& B = h.at(bi, bj); if (!isSolidFloor(A.s) || !isSolidFloor(B.s) || A.s == SU_TALL || B.s == SU_TALL || A.s == SU_BLOCK || B.s == SU_BLOCK) return false;
        int dir = bi > ai ? 2 : bi < ai ? 4 : bj > aj ? 3 : 1; float a0, a1, b0, b1; h.edgeH(A, dir, a0, a1); h.edgeH(B, dir == 2 ? 4 : dir == 4 ? 2 : dir == 3 ? 1 : 3, b0, b1); return b0 - a0 < 0.05f && b1 - a1 < 0.05f; };
    for (size_t k = 0; k < q.size(); k++) { int c = q[k], ci = c % h.W, cj = c / h.W; static const int DI[4] = { 1, -1, 0, 0 }, DJ[4] = { 0, 0, 1, -1 };
        for (int e = 0; e < 4; e++) { int ai = ci + DI[e], aj = cj + DJ[e]; if (ai < 0 || aj < 0 || ai >= h.W || aj >= h.H) continue; int a = aj * h.W + ai; if (d[a] <= d[c] + 1) continue; if (!canRoll(ai, aj, ci, cj)) continue; d[a] = d[c] + 1; q.push_back(a); }
        for (auto& o : h.obj) if (o.t == O_TELE && (int)floorf(o.x1) == ci && (int)floorf(o.z1) == cj) { int a = (int)floorf(o.z) * h.W + (int)floorf(o.x); if (d[a] > d[c] + 1) { d[a] = d[c] + 1; q.push_back(a); } } }
    return d;
}
static float costOf(const Hole& h, const std::vector<float>& df, const Ball& b) {
    if (b.result == 1) return -1; if (b.result >= 2) return 1000;
    float e = sqrtf((b.x - h.cupX) * (b.x - h.cupX) + (b.z - h.cupZ) * (b.z - h.cupZ)); int i = (int)floorf(b.x), j = (int)floorf(b.z);
    float t = (i >= 0 && j >= 0 && i < h.W && j < h.H) ? df[j * h.W + i] : 1e9f; if (t > 1e8f) t = 40 + e;
    return t + 0.35f * e;
}
static Ball simulate(Hole& h, Ball b, float yaw, float pw, u32 s0, u32& end, int maxSteps = 480 * 45) {
    h.ev = 0; Hole::hit(b, yaw, Hole::puttSpeed(pw)); u32 s = s0; for (int k = 0; k < maxSteps && b.moving; k++) { h.step(b, s * STEP); s++; } end = s; return b;
}
static Sim search(const Hole& h0, const std::vector<float>& df, const Ball& start, u32 s0, int NA, int NP, int* holed = 0, std::vector<Sim>* all = 0) {
    std::vector<Sim> res(NA * NP);
    parallelFor(NA, h0, [&](int a, Hole& h) { for (int k = 0; k < NP; k++) { Sim& s = res[a * NP + k]; s.yaw = a * 2 * PI / NA; s.pw = 0.05f + 0.95f * k / (NP - 1); s.b = simulate(h, start, s.yaw, s.pw, s0, s.end); s.cost = costOf(h, df, s.b); } });
    if (holed) { int c = 0; for (auto& s : res) if (s.b.result == 1) c++; *holed = c; }
    std::vector<Sim> sorted = res; std::sort(sorted.begin(), sorted.end(), [](const Sim& a, const Sim& b) { return a.cost < b.cost; });
    int R = tmin(8, (int)sorted.size()); std::vector<Sim> ref(R * 25); float dA = 2 * PI / NA, dP = 0.95f / (NP - 1);
    parallelFor(R, h0, [&](int r, Hole& h) { for (int k = 0; k < 25; k++) { Sim& s = ref[r * 25 + k]; s.yaw = sorted[r].yaw + ((k % 5) - 2) * 0.2f * dA; s.pw = clampf(sorted[r].pw + ((k / 5) - 2) * 0.2f * dP, 0.02f, 1); s.b = simulate(h, start, s.yaw, s.pw, s0, s.end); s.cost = costOf(h, df, s.b); } });
    Sim best = sorted[0]; for (auto& s : ref) if (s.cost < best.cost) best = s;
    // prefer a holed shot that is not on a knife edge: among holed shots, the one whose neighbours also hole
    if (all) { *all = res; all->insert(all->end(), ref.begin(), ref.end()); }
    return best;
}
static void parallelFor(int n, const Hole& h0, const std::function<void(int, Hole&)>& fn) {
    int T = tmax(1, tmin((int)std::thread::hardware_concurrency(), 32)); std::atomic<int> next(0); std::vector<std::thread> th;
    auto work = [&]() { Hole h = h0; h.ev = 0; while (true) { int i = next++; if (i >= n) break; fn(i, h); } };
    for (int t = 1; t < T; t++) th.emplace_back(work); work(); for (auto& t : th) t.join();
}

// ------------------------------------------------------------------ the game
static Renderer R; static Audio A; static FrameDesc F; static Hole HL; static HoleMesh HM; static std::vector<Ev> g_ev; static Theme g_th; static int g_hole = -1;
static const vec3 PCOL[4] = { { 1.0f, .42f, .64f }, { .38f, .72f, 1.0f }, { 1.0f, .84f, .22f }, { .4f, .95f, .58f } };
static Col pcol(int i) { return C(PCOL[i].x, PCOL[i].y, PCOL[i].z); }
static const char* PNAME[4] = { "PLAYER 1", "PLAYER 2", "PLAYER 3", "PLAYER 4" };
static const int MAX_STROKES = 8;
struct Round { int n, first, last, practice; int score[4][18]; } RD;
enum { ST_TITLE, ST_INTRO, ST_AIM, ST_ROLL, ST_PENALTY, ST_SUNK, ST_CARD, ST_FINAL };
static int g_state = ST_TITLE; static float g_stT, g_t;
static int g_cur, g_strokes; static Ball g_ball; static float g_lastX, g_lastZ; static u32 g_step; static float g_acc;
static float g_yaw, g_pitch = 0.42f, g_dist = 4.4f; static bool g_charging, g_keyCharge; static float g_power, g_powerDir = 1, g_dragged;
static vec3 g_camPos, g_camTgt; static bool g_snap = true; static float g_camD = 4.4f, g_camP = .42f, g_camYaw;
static char g_banner[64], g_sub[96]; static float g_bannerT = 99, g_bannerDur = 2; static Col g_bannerCol; static int g_bannerBig;
static bool g_paused, g_help = true, g_overview; static int g_page, g_sel, g_menuPlayers = 1, g_settingsFrom; static int g_titleHole = 3; static float g_titleT;
static bool g_newBest[4]; static bool g_bot, g_botWait; static Ball g_botPredict; static int g_botMismatch, g_botShots; static float g_flagLift; static int g_lastScoreHole = 0;
static float g_sndT[S_COUNT], g_shake;
struct Q { float w, x, y, z; };
static Q qmul(Q a, Q b) { Q r = { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w }; return r; }
static vec3 qrot(Q q, vec3 v) { vec3 u = V(q.x, q.y, q.z); vec3 t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static Q g_rot = { 1, 0, 0, 0 }; static vec3 g_prevBall;
struct Part { vec3 p, v, c; float life, max, size; int kind; };
static std::vector<Part> g_parts;

static vec3 ballPos() { return V(g_ball.x, g_ball.y + BALL_R, g_ball.z); }
static void banner(const char* t, const char* sub, Col c, int big, float dur = 2.4f) { snprintf(g_banner, sizeof g_banner, "%s", t); snprintf(g_sub, sizeof g_sub, "%s", sub ? sub : ""); g_bannerCol = c; g_bannerBig = big; g_bannerT = 0; g_bannerDur = dur; }
static void sfx(int id, float g, float rate = 1) { if (g_sndT[id] > 0) return; g_sndT[id] = 0.045f; A.ui(id, g, rate); }
static void sfxAt(int id, vec3 p, float g, float rate = 1) { if (g_sndT[id] > 0) return; g_sndT[id] = 0.045f; A.at(id, p - F.cam, F.r, g, rate); }
static void burst(int kind, vec3 p, int n, vec3 col, float spd) {
    for (int i = 0; i < n && g_parts.size() < 1500; i++) { Part q; q.p = p; float a = rnd(0, 2 * PI), u = rnd(0.2f, 1.0f); q.v = V(cosf(a) * spd * u, rnd(0.5f, 1.4f) * spd, sinf(a) * spd * u); q.c = col; q.kind = kind; q.max = q.life = rnd(0.5f, 1.2f) * (kind == 0 ? 3.0f : 1.0f); q.size = kind == 0 ? 0.06f : 0.035f;
        if (kind == 0) { static const vec3 CC[6] = { { 1, .4f, .6f }, { 1, .85f, .2f }, { .3f, .8f, 1 }, { .5f, 1, .5f }, { .8f, .5f, 1 }, { 1, 1, 1 } }; q.c = CC[rand() % 6]; }
        g_parts.push_back(q); }
}

static void loadHole(int idx) {
    g_hole = idx; HL = Hole(); const HoleDef& D = HOLES[idx]; HL.load(D.tiles, D.heights, D.feats); HL.ev = &g_ev;
    buildHole(HL, idx, HM); R.setWorld(HM.v); g_th = themeFor(D.theme, idx); g_step = 0; g_acc = 0; g_parts.clear(); g_ev.clear();
    A.song = D.theme; A.birdK = D.theme == TH_GARDEN ? 1.f : 0.f; A.surfK = D.theme == TH_SEASIDE ? 1.f : D.theme == TH_GARDEN ? .15f : 0.f; A.cricketK = D.theme == TH_MIDNIGHT ? 1.f : 0.f;
    LOG("hole %d %s: %dx%d tiles, %d segments, %d objects, %u triangles", idx + 1, D.name, HL.W, HL.H, (int)HL.segs.size(), (int)HL.obj.size(), (u32)(HM.v.size() / 3));
}
static void resetPlayerOnHole() {
    g_strokes = 0; HL.place(g_ball, HL.teeX, HL.teeZ); g_lastX = HL.teeX; g_lastZ = HL.teeZ; g_yaw = yawOf(V(HL.cupX - HL.teeX, 0, HL.cupZ - HL.teeZ)); g_charging = g_keyCharge = false; g_power = 0; g_flagLift = 0; g_prevBall = ballPos(); g_overview = false;
}
static void startHole(int idx) { loadHole(idx); g_bannerT = 99; g_cur = 0; resetPlayerOnHole(); g_state = ST_INTRO; g_stT = 0; g_snap = true; g_paused = false; }
static void startRound(int first, int last, int n, bool practice) { RD.n = n; RD.first = first; RD.last = last; RD.practice = practice; memset(RD.score, 0, sizeof RD.score); memset(g_newBest, 0, sizeof g_newBest); startHole(first); }
static int courseOf(int first, int last) { if (first == 0 && last == 17) return 3; if (last - first == 5) return first / 6; return -1; }
static int totalOf(int p) { int s = 0; for (int i = RD.first; i <= RD.last; i++) s += RD.score[p][i]; return s; }
static int parUpTo(int p) { int s = 0; for (int i = RD.first; i <= RD.last; i++) if (RD.score[p][i]) s += HOLES[i].par; return s; }
static const char* scoreName(int s, int par) { if (s == 1) return "HOLE IN ONE!"; int d = s - par; if (d <= -3) return "ALBATROSS!"; if (d == -2) return "EAGLE!"; if (d == -1) return "BIRDIE!"; if (d == 0) return "PAR"; if (d == 1) return "BOGEY"; if (d == 2) return "DOUBLE BOGEY"; return "TRIPLE BOGEY+"; }

static void shoot(float yaw, float power) {
    g_strokes++; g_lastX = g_ball.x; g_lastZ = g_ball.z; Hole::hit(g_ball, yaw, Hole::puttSpeed(power));
    A.ui(S_PUTT, 0.3f + 0.5f * power, 0.85f + 0.3f * power); g_state = ST_ROLL; g_stT = 0; g_charging = g_keyCharge = false; g_power = 0; g_overview = false;
    LOG("  %s stroke %d from (%.2f %.2f) yaw %.4f power %.4f at step %u", PNAME[g_cur], g_strokes, g_ball.x, g_ball.z, yaw, power, g_step);
}
static void enterAim() {
    g_state = ST_AIM; g_stT = 0; g_charging = g_keyCharge = false; g_power = 0;
    // point the shot at the cup if the cup is in plain sight, otherwise leave the aim where it was
    vec3 d = V(HL.cupX - g_ball.x, 0, HL.cupZ - g_ball.z); float L = len(d); bool clear = true; for (float u = 0.3f; u < L; u += 0.25f) { float x = g_ball.x + d.x / L * u, z = g_ball.z + d.z / L * u; if (fabsf(HL.surfaceH(x, z) - g_ball.y) > 0.3f || HL.at((int)floorf(x), (int)floorf(z)).s == SU_WATER) { clear = false; break; } }
    if (clear && L > 0.2f) g_yaw = yawOf(d);
}
static void finishPlayer(int score) {
    RD.score[g_cur][g_hole] = score; if (!SV.hole[g_hole] || score < SV.hole[g_hole]) { SV.hole[g_hole] = score; writeSave(); }
    LOG("  %s scores %d on hole %d (par %d)", PNAME[g_cur], score, g_hole + 1, HOLES[g_hole].par);
    g_cur++; if (g_cur < RD.n) { resetPlayerOnHole(); enterAim(); g_snap = true; banner(PNAME[g_cur], "YOUR TURN", pcol(g_cur), 2, 1.6f); sfx(S_UI2, .4f); }
    else { g_state = ST_CARD; g_stT = 0; g_lastScoreHole = g_hole; }
}
static void finishRound() {
    g_state = ST_FINAL; g_stT = 0; int c = RD.practice ? -1 : courseOf(RD.first, RD.last); memset(g_newBest, 0, sizeof g_newBest);
    if (c >= 0) for (int p = 0; p < RD.n; p++) { int t = totalOf(p); if (!SV.course[c] || t < SV.course[c]) { SV.course[c] = t; g_newBest[p] = true; } }
    writeSave(); A.ui(S_JINGLE, .45f); if (c >= 0) A.ui(S_CHEER, .3f);
}

// ------------------------------------------------------------------ camera
static void cameraUpdate(float dt) {
    vec3 tgt; float D, P, Y = g_yaw;
    vec3 cen = V(HL.W * .5f, (HL.minY + HL.maxY) * .5f, HL.H * .5f); float ext = (float)tmax(HL.W, HL.H);
    if (g_state == ST_TITLE) { tgt = cen; Y = g_titleT * 0.09f + 0.6f; P = 0.62f; D = ext * 0.85f + 4; }
    else if (g_state == ST_INTRO) { float u = smooth(0.2f, 3.2f, g_stT); vec3 cup = V(HL.cupX, HL.cupY, HL.cupZ), tee = V(HL.teeX, HL.surfaceH(HL.teeX, HL.teeZ) + .1f, HL.teeZ); tgt = mix(cup, tee, u); Y = yawOf(cup - tee); P = lerpf(0.95f, g_pitch, u); D = lerpf(ext * 0.55f + 3, g_dist, u); }
    else if (g_overview || g_state == ST_CARD || g_state == ST_FINAL) { tgt = cen; P = 1.05f; D = ext * 0.95f + 4; if (g_state != ST_AIM && g_state != ST_ROLL) Y = g_yaw + g_stT * 0.05f; }
    else { tgt = ballPos() + V(0, .05f, 0); P = g_pitch; D = g_dist; if (g_state == ST_SUNK) { tgt = V(HL.cupX, HL.cupY, HL.cupZ); D = g_dist * 0.8f; Y = g_yaw + g_stT * 0.25f; } }
    if (g_snap) { g_camTgt = tgt; g_camD = D; g_camP = P; g_camYaw = Y; g_snap = false; }
    else { float k = g_state == ST_ROLL ? 7.0f : 5.0f; g_camTgt = mix(tgt, g_camTgt, expf(-k * dt)); g_camD = damp(g_camD, D, 4, dt); g_camP = damp(g_camP, P, 5, dt); g_camYaw = g_camYaw + wrapAngle(Y - g_camYaw) * (1 - expf(-12 * dt)); }
    vec3 f = dirFrom(g_camYaw, -g_camP); vec3 pos = g_camTgt - f * g_camD;
    float gy = HL.surfaceH(pos.x, pos.z); if (pos.y < gy + 0.35f) pos.y = gy + 0.35f; if (pos.y < GROUND_Y + 0.4f) pos.y = GROUND_Y + 0.4f;
    for (auto& b : HM.camBlock) if (pos.x > b.first.x && pos.x < b.second.x && pos.z > b.first.z && pos.z < b.second.z && pos.y < b.second.y && pos.y > b.first.y - 1.5f) pos.y = b.second.y;
    if (g_shake > 0) { pos = pos + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (g_shake * 0.03f); g_shake = tmax(0.0f, g_shake - dt * 4); }
    g_camPos = pos;
}
static void setupFrame() {
    F.cam = g_camPos; F.f = norm(g_camTgt - g_camPos); F.r = norm(cross(F.f, V(0, 1, 0))); F.u = cross(F.r, F.f);
    float fovy = 52 * PI / 180; F.ty = tanf(fovy * .5f); F.tx = F.ty * (float)R.W / (float)tmax(R.H, 1);
    F.fogCol = g_th.fog; F.skyTop = g_th.skyTop; F.fogD = g_th.fogD; F.night = g_th.night; F.sun = g_th.sun; F.amb = g_th.amb; F.sunCol = g_th.sunCol; F.shadowK = g_th.shadowK; F.ground = g_th.bounce; F.clouds = g_th.clouds;
    F.shadowC = V(HL.W * .5f, (HL.minY + HL.maxY) * .5f, HL.H * .5f); F.shadowR = 0.5f * sqrtf((float)(HL.W * HL.W + HL.H * HL.H)) + 3.5f;
    F.outline = cfg.outlines ? 1.0f : 0.0f; F.dither = cfg.dither; F.vignette = 0.35f; F.sat = 1.08f; F.irisR = 9; F.irisX = .5f; F.irisY = .5f;
    F.lights = HM.lights;
}

// ------------------------------------------------------------------ per-frame geometry
static void aimGuide(MB& m) {
    if (!cfg.guide || g_state != ST_AIM || g_overview) return;
    float L = cfg.guide == 1 ? 1.3f + g_power * 2.2f : 2.5f + g_power * 8.0f;
    float x = g_ball.x, z = g_ball.z, dx = sinf(g_yaw), dz = -cosf(g_yaw); int bounces = 0; float along = 0, nextDot = 0.25f; Col pc = pcol(g_cur);
    for (float u = 0; u < L; u += 0.025f) {
        float nx = x + dx * 0.025f, nz = z + dz * 0.025f; bool hit = false;
        int i = (int)floorf(nx), j = (int)floorf(nz);
        if (i >= 0 && j >= 0 && i < HL.W && j < HL.H) for (int k : HL.cell[j * HL.W + i]) { const Seg& s = HL.segs[k]; float ex = s.bx - s.ax, ez = s.bz - s.az, L2 = ex * ex + ez * ez, t = clampf(((nx - s.ax) * ex + (nz - s.az) * ez) / L2, 0, 1); float qx = s.ax + ex * t, qz = s.az + ez * t, ddx = nx - qx, ddz = nz - qz;
            if (ddx * ddx + ddz * ddz < BALL_R * BALL_R && g_ball.y < lerpf(s.ta, s.tb, t) - 0.03f) { float l = sqrtf(L2); float sx = -ez / l, sz = ex / l; float dd = dx * sx + dz * sz; dx -= 2 * dd * sx; dz -= 2 * dd * sz; hit = true; break; } }
        if (hit) { if (++bounces > 1) break; continue; }
        x = nx; z = nz; along += 0.025f;
        if (along >= nextDot) { nextDot += 0.22f; float y = HL.surfaceH(x, z) + 0.015f; float fade_ = 1 - along / L; float r = 0.035f * (0.5f + 0.5f * fade_); vec3 c = mix(V(pc.r, pc.g, pc.b), V(1, 1, 1), 0.4f) * (0.6f + 0.4f * fade_);
            m.disc(V(x, y, z), r, 6, c, M_FLAT); }
    }
}
static void drawBall(MB& m) {
    if (g_state == ST_TITLE || g_state == ST_CARD || g_state == ST_FINAL || g_state == ST_INTRO) return;
    if (g_ball.result >= 2) return;
    vec3 c = ballPos(); vec3 pc = PCOL[g_cur]; const int SEG = 14, RINGS = 8;
    for (int j = 0; j < RINGS; j++) for (int i = 0; i < SEG; i++) {
        auto P = [&](int ii, int jj, vec3& n, vec3& col) { float th = jj * PI / RINGS, ph = ii * 2 * PI / SEG; vec3 l = V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); col = fabsf(l.y) < 0.28f ? pc : V(.97f, .97f, .95f); if (l.y > 0.86f) col = pc * 0.8f; n = qrot(g_rot, l); return c + n * BALL_R; };
        vec3 n0, n1, n2, n3, c0, c1, c2, c3; vec3 a = P(i, j, n0, c0), b = P(i + 1, j, n1, c1), d = P(i + 1, j + 1, n2, c2), e = P(i, j + 1, n3, c3);
        vec3 cc = (j == RINGS / 2 - 1 || j == RINGS / 2) ? pc : c0; (void)cc;
        m.v(a, n0, c0, M_BALL); m.v(d, n2, c2, M_BALL); m.v(b, n1, c1, M_BALL); m.v(a, n0, c0, M_BALL); m.v(e, n3, c3, M_BALL); m.v(d, n2, c2, M_BALL);
    }
}
static void drawFlag(MB& m) {
    if (HL.cupI < 0) return; float lift = g_flagLift * 2.4f; vec3 b = V(HL.cupX, HL.cupY - CUP_D + 0.02f + lift, HL.cupZ); float H = 1.55f;
    vec3 fc = g_th.night > .5f ? g_th.railTop : HOLES[g_hole].theme == TH_SEASIDE ? V(1, .82f, .2f) : V(.95f, .22f, .28f);
    m.cyl(b, .022f, H, 6, V(.96f, .96f, .96f), M_GLOSS);
    float t = g_t; const int NS = 6; vec3 top = b + V(0, H, 0); float wdir = 0.9f;
    for (int k = 0; k < NS; k++) { float u0 = k / (float)NS, u1 = (k + 1) / (float)NS; auto P = [&](float u, float y) { float w = sinf(t * 5 + u * 5) * 0.08f * u; return top + V(cosf(wdir) * u * 0.62f, -y - u * 0.04f, sinf(wdir) * u * 0.62f) + V(-sinf(wdir), 0, cosf(wdir)) * w; };
        float h0 = 0.36f * (1 - u0 * 0.95f), h1 = 0.36f * (1 - u1 * 0.95f); vec3 a = P(u0, 0), bb = P(u1, 0), c = P(u1, h1), d = P(u0, h0); m.quad(a, bb, c, d, fc, g_th.night > .5f ? M_NEON : M_PLAIN); m.quad(d, c, bb, a, fc * .85f, g_th.night > .5f ? M_NEON : M_PLAIN); }
    m.sphere(top + V(0, .03f, 0), V(.04f, .04f, .04f), 6, V(1, .85f, .3f), M_GLOSS);
}
static void drawParts(MB& m) {
    for (auto& p : g_parts) { float s = p.size * (p.kind == 0 ? 1 : tmin(1.0f, p.life / p.max * 2)); vec3 r = F.r * s, u = F.u * s; if (p.kind == 0) { float a = g_t * 9 + p.max * 40; r = (F.r * cosf(a) + F.u * sinf(a)) * s; }
        m.quadN(p.p - r - u, p.p + r - u, p.p + r + u, p.p - r + u, F.f * -1.0f, p.c, M_FLAT); }
}
static void buildDyn() {
    MB m; m.o = &F.dyn; drawMoving(m, HL, g_hole, g_step * STEP, g_t);
    if (g_state != ST_TITLE) { drawFlag(m); drawBall(m); aimGuide(m); }
    else drawFlag(m);
    drawParts(m);
}

// ------------------------------------------------------------------ events from the ball: sound and spray
static void handleEvents() {
    for (auto& e : g_ev) {
        vec3 p = V(e.x, e.y + BALL_R, e.z);
        switch (e.t) {
        case E_WALL: sfxAt(S_WALL, p, clampf(e.k / 5, 0.05f, 0.7f), 0.9f + rnd(0, .2f)); break;
        case E_HIT: sfxAt(S_CLANK, p, clampf(e.k / 5, 0.1f, 0.5f), 0.9f + rnd(0, .2f)); break;
        case E_BUMP: sfxAt(S_BUMP, p, 0.5f, 0.9f + rnd(0, .25f)); burst(1, p, 10, V(1, .9f, .4f), 1.5f); g_shake = 0.6f; break;
        case E_LAND: sfxAt(S_LAND, p, clampf(e.k / 6, 0.1f, 0.6f)); break;
        case E_SAND: sfxAt(S_SAND, p, clampf(e.k / 3, 0.15f, 0.6f)); burst(2, p, 12, g_th.sand, 1.0f); break;
        case E_SPLASH: sfxAt(S_SPLASH, p, 0.7f); burst(2, p, 40, V(.75f, .9f, 1), 2.2f); break;
        case E_OOB: sfx(S_OOB, 0.4f); break;
        case E_CUP: sfxAt(S_CUP, p, 0.8f); break;
        case E_RIM: sfxAt(S_TICK, p, 0.4f, 0.7f); break;
        case E_TELE: sfxAt(S_TELE, p, 0.5f); burst(1, p, 18, V(.8f, .5f, 1), 1.4f); break;
        case E_BOOST: sfxAt(S_BOOST, p, 0.45f); break;
        }
    }
    g_ev.clear();
}
static void tickPhysics(float dt) {
    g_acc += dt; int n = 0;
    while (g_acc >= STEP && n < 96) { HL.step(g_ball, g_step * STEP); g_step++; g_acc -= STEP; n++; }
    if (n == 96) g_acc = 0;
    for (auto& o : HL.obj) o.flash = tmax(0.0f, o.flash - dt * 4);
    // roll the ball's picture
    vec3 bp = ballPos(); vec3 d = bp - g_prevBall; d.y = 0; float L = len(d); if (L > 1e-5f && L < 2) { vec3 ax = norm(V(d.z, 0, -d.x)); float a = L / BALL_R; Q r = { cosf(a / 2), ax.x * sinf(a / 2), ax.y * sinf(a / 2), ax.z * sinf(a / 2) }; g_rot = qmul(r, g_rot); float nq = sqrtf(g_rot.w * g_rot.w + g_rot.x * g_rot.x + g_rot.y * g_rot.y + g_rot.z * g_rot.z); g_rot.w /= nq; g_rot.x /= nq; g_rot.y /= nq; g_rot.z /= nq; }
    g_prevBall = bp;
}

// ------------------------------------------------------------------ menus
struct MItem { int id; std::string s; bool lr; Col c; };
static std::vector<MItem> g_mi; static int g_act, g_lr; static Ui g_ui;
static void mi(int id, bool lr, Col c, const char* fmt, ...) { char b[200]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); MItem m = { id, b, lr, c }; g_mi.push_back(m); }
static float curX() { return g_cursor.x / (float)tmax(1, R.scale); } static float curY() { return g_cursor.y / (float)tmax(1, R.scale); }
static void menuList(float cx, float y, float w, float rowH, int cols = 1) {
    g_act = -1; g_lr = 0; int n = (int)g_mi.size(); if (!n) return; g_sel = (int)clampf((float)g_sel, 0, (float)(n - 1)); Ui& u = g_ui;
    int per = (n + cols - 1) / cols; float cx0 = cx;
    auto cell = [&](int i, float& ccx, float& ry) { int c = i / per; ccx = cx0 - (cols - 1) * (w + 4) / 2 + c * (w + 4); ry = y + (i % per) * rowH; };
    if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_TICK, .3f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_TICK, .3f); }
    if (g_mi[g_sel].lr && (g_hit[VK_LEFT] || g_hit['A'])) { g_act = g_mi[g_sel].id; g_lr = -1; } if (g_mi[g_sel].lr && (g_hit[VK_RIGHT] || g_hit['D'])) { g_act = g_mi[g_sel].id; g_lr = 1; }
    if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) { g_act = g_mi[g_sel].id; g_lr = g_mi[g_sel].lr ? 1 : 0; }
    if (cols > 1 && (g_hit[VK_LEFT] || g_hit[VK_RIGHT]) && !g_mi[g_sel].lr) { int c = g_sel / per, r = g_sel % per; c = (c + (g_hit[VK_RIGHT] ? 1 : cols - 1)) % cols; g_sel = tmin(n - 1, c * per + r); A.ui(S_TICK, .3f); }
    float mx = curX(), my = curY();
    for (int i = 0; i < n; i++) { float ry, cx; cell(i, cx, ry); float x0 = cx - w / 2; bool in = mx >= x0 && mx < x0 + w && my >= ry && my < ry + rowH - 1;
        if (in && g_cursorMoved && g_sel != i) { g_sel = i; A.ui(S_TICK, .25f); }
        if (in && g_mbHit[0]) { g_sel = i; g_act = g_mi[i].id; g_lr = g_mi[i].lr ? (mx < cx ? -1 : 1) : 0; } }
    for (int i = 0; i < n; i++) { float ry, cx; cell(i, cx, ry); float x0 = cx - w / 2; bool s = i == g_sel; const MItem& it = g_mi[i];
        if (s) { u.panel(x0, ry, w, rowH - 2, C(.16f, .1f, .24f, .92f), PINK); }
        Col c = s ? CREAM : it.c; float tw = (float)Ui::width(it.s.c_str()); float ty = ry + floorf((rowH - 2 - 9) / 2); u.text(cx - tw / 2, ty, it.s.c_str(), c);
        if (s && it.lr) { float bob = sinf(g_t * 6) * 1.5f; u.text(x0 + 6 - bob, ty, "<", GOLD); u.text(x0 + w - 13 + bob, ty, ">", GOLD); } }
    if (g_act >= 0) A.ui(S_UI2, .35f);
}
static void catFace(float x, float y, float s, Col c) {   // a little pixel Claudette for the title
    Ui& u = g_ui; u.tri(x - 9 * s, y - 4 * s, x - 7 * s, y - 13 * s, x - 2 * s, y - 7 * s, c); u.tri(x + 9 * s, y - 4 * s, x + 7 * s, y - 13 * s, x + 2 * s, y - 7 * s, c);
    u.disc(x, y, 9 * s, c); u.tri(x - 7.5f * s, y - 6 * s, x - 6.8f * s, y - 11 * s, x - 4 * s, y - 7.5f * s, PINK); u.tri(x + 7.5f * s, y - 6 * s, x + 6.8f * s, y - 11 * s, x + 4 * s, y - 7.5f * s, PINK);
    float blink = fmodf(g_t, 3.7f) < 0.12f ? 0.2f : 1.0f; for (int k = -1; k <= 1; k += 2) { u.rect(x + k * 4 * s - 1.5f * s, y - 2.5f * s * blink, 3 * s, 4 * s * blink, MINT); u.rect(x + k * 4 * s - 0.5f * s, y - 2 * s * blink, 1 * s, 3 * s * blink, INK); }
    u.tri(x - 1.2f * s, y + 2 * s, x + 1.2f * s, y + 2 * s, x, y + 3.2f * s, PINK);
    for (int k = -1; k <= 1; k += 2) for (int w = 0; w < 2; w++) u.rect(x + k * (5 + 4.5f) * s - 4.5f * s, y + (2.5f + w * 1.6f) * s, 9 * s, 0.6f * s + .4f, fade(CREAM, .8f));
}
static void title(float W, float H) {
    Ui& u = g_ui; float y = 34; float wob = sinf(g_t * 2) * 2;
    catFace(W / 2, y + 12 + wob, 1.6f, INK);
    u.textf(W / 2, y + 30, PINK, 2, 1, "CLAUDETTE'S");
    u.textf(W / 2, y + 56, GOLD, 4, 1, "CRAZY GOLF");
}
static void drawSettings(float W, float H, float y) {
    static const char* PX[3] = { "CHUNKY", "NORMAL", "FINE" }; int px = cfg.lines == 270 ? 0 : cfg.lines == 540 ? 2 : 1; static const char* GD[3] = { "OFF", "SHORT", "LONG" };
    g_mi.clear(); mi(1, true, CREAM, "VOLUME  %d", cfg.volume); mi(2, true, CREAM, "MUSIC  %d", cfg.music); mi(3, true, CREAM, "MOUSE SPEED  %.1f", cfg.sens); mi(4, true, CREAM, "PIXELS  %s", PX[px]);
    mi(5, true, CREAM, "FULLSCREEN  %s", cfg.fullscreen ? "ON" : "OFF"); mi(6, true, CREAM, "VSYNC  %s", cfg.vsync ? "ON" : "OFF"); mi(7, true, CREAM, "AIM GUIDE  %s", GD[cfg.guide]); mi(8, true, CREAM, "INK OUTLINES  %s", cfg.outlines ? "ON" : "OFF"); mi(9, true, CREAM, "DITHER  %s", cfg.dither ? "ON" : "OFF"); mi(0, false, GREY, "BACK");
    menuList(W / 2, y, 230, 17);
    int a = g_act, d = g_lr; if (a < 0) return;
    if (a == 1) { cfg.volume = (int)clampf((float)cfg.volume + d * 10, 0, 100); A.volume = cfg.volume / 100.0f; }
    if (a == 2) { cfg.music = (int)clampf((float)cfg.music + d * 10, 0, 100); A.musicVol = cfg.music / 100.0f; }
    if (a == 3) cfg.sens = clampf(cfg.sens + d * 0.1f, 0.2f, 3);
    if (a == 4) { static const int L[3] = { 270, 360, 540 }; cfg.lines = L[(px + (d < 0 ? 2 : 1)) % 3]; R.targetLines = cfg.lines; R.dirty = true; }
    if (a == 5) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (a == 6) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; }
    if (a == 7) cfg.guide = (cfg.guide + (d < 0 ? 2 : 1)) % 3; if (a == 8) cfg.outlines ^= 1; if (a == 9) cfg.dither ^= 1;
    if (a == 0) { g_page = g_settingsFrom; g_sel = 0; }
    saveCfg();
}
enum { PG_MAIN, PG_PLAY, PG_PRACTICE, PG_SETTINGS, PG_PAUSE };
static void titleMenu(float W, float H) {
    Ui& u = g_ui; g_mi.clear();
    if (g_hit[VK_ESCAPE] && g_page != PG_MAIN) { g_page = g_page == PG_SETTINGS ? g_settingsFrom : PG_MAIN; g_sel = 0; A.ui(S_UI, .3f); g_hit[VK_ESCAPE] = false; }
    if (g_page == PG_MAIN) {
        title(W, H);
        mi(1, false, CREAM, "PLAY"); mi(2, false, CREAM, "PRACTICE A HOLE"); mi(3, false, CREAM, "SETTINGS"); mi(4, false, GREY, "QUIT");
        menuList(W / 2, 140 + tmin(8.0f, H - 232), 180, 18);
        if (g_act == 1) { g_page = PG_PLAY; g_sel = 1; } if (g_act == 2) { g_page = PG_PRACTICE; g_sel = 0; } if (g_act == 3) { g_page = PG_SETTINGS; g_settingsFrom = PG_MAIN; g_sel = 0; } if (g_act == 4) g_quit = true;
        u.textf(W / 2, H - 16, fade(CREAM, .7f), 1, 1, "AIM WITH THE MOUSE  -  HOLD LEFT BUTTON, PULL BACK, LET GO");
    } else if (g_page == PG_PLAY) {
        u.textf(W / 2, 30, GOLD, 2, 1, "PLAY"); u.textf(W / 2, 52, fade(CREAM, .75f), 1, 1, "1 TO 4 PLAYERS TAKE TURNS ON ONE MOUSE");
        auto best = [&](int c) { static char b[32]; if (SV.course[c]) snprintf(b, sizeof b, "BEST %d", SV.course[c]); else snprintf(b, sizeof b, "NOT PLAYED"); return b; };
        mi(10, true, PINK, "PLAYERS  %d", g_menuPlayers);
        int cp[4] = { 0, 0, 0, 0 }; for (int i = 0; i < 18; i++) { cp[i / 6] += HOLES[i].par; cp[3] += HOLES[i].par; }
        mi(0, false, CREAM, "THE GARDEN   HOLES 1-6   PAR %d   %s", cp[0], best(0)); mi(1, false, CREAM, "THE SEASIDE   HOLES 7-12   PAR %d   %s", cp[1], best(1)); mi(2, false, CREAM, "MIDNIGHT   HOLES 13-18   PAR %d   %s", cp[2], best(2));
        mi(3, false, GOLD, "ALL 18 HOLES   PAR %d   %s", cp[3], best(3)); mi(20, false, GREY, "BACK");
        menuList(W / 2, 80, 390, 18);
        if (g_act == 10) g_menuPlayers = (g_menuPlayers + g_lr + 3) % 4 + 1;
        if (g_act >= 0 && g_act <= 2) startRound(g_act * 6, g_act * 6 + 5, g_menuPlayers, false); if (g_act == 3) startRound(0, 17, g_menuPlayers, false); if (g_act == 20) { g_page = PG_MAIN; g_sel = 0; }
    } else if (g_page == PG_PRACTICE) {
        u.textf(W / 2, 12, GOLD, 2, 1, "PRACTICE A HOLE");
        bool two = H < 330;   // the chunky 270-line picture: two columns
        for (int i = 0; i < 18; i++) { char b[16]; if (SV.hole[i]) snprintf(b, sizeof b, "BEST %d", SV.hole[i]); else snprintf(b, sizeof b, "-"); Col c = i < 6 ? C(.6f, 1, .55f) : i < 12 ? C(.55f, .85f, 1) : C(1, .6f, .9f);
            if (two) mi(i, false, c, "%d  %s  %s", i + 1, HOLES[i].name, b); else mi(i, false, c, "%2d  %s   PAR %d   %s", i + 1, HOLES[i].name, HOLES[i].par, b); }
        mi(20, false, GREY, "BACK");
        if (two) menuList(W / 2, 38, (W - 16) / 2 - 2, floorf((H - 44) / 10.0f), 2); else menuList(W / 2, 40, 330, floorf((H - 46) / 19.0f));
        if (g_act >= 0 && g_act < 18) startRound(g_act, g_act, 1, true); if (g_act == 20) { g_page = PG_MAIN; g_sel = 1; }
    } else if (g_page == PG_SETTINGS) { u.textf(W / 2, 30, GOLD, 2, 1, "SETTINGS"); drawSettings(W, H, 70); }
}

// ------------------------------------------------------------------ HUD
static void minimap(float x, float y) {
    Ui& u = g_ui; float s = floorf(tmin(5.0f, tmin(78.0f / HL.W, 78.0f / HL.H))); if (s < 2) s = 2; float w = HL.W * s, h = HL.H * s;
    u.panel(x - 4, y - 4, w + 8, h + 8, C(.08f, .06f, .12f, .72f), fade(CREAM, .5f));
    auto cv = [&](vec3 v, float k) { return C(v.x * k, v.y * k, v.z * k); };
    for (int j = 0; j < HL.H; j++) for (int i = 0; i < HL.W; i++) { const Tile& t = HL.at(i, j); if (!isFloor(t.s)) continue; Col c;
        float lv = 0.75f + 0.25f * clampf(t.h[0] / 1.5f, 0, 1);
        switch (t.s) { case SU_SAND: c = cv(g_th.sand, 1); break; case SU_ICE: c = cv(g_th.ice, 1); break; case SU_WATER: c = cv(g_th.water, 1.2f); break; case SU_BLOCK: case SU_TALL: c = C(.25f, .22f, .3f); break; case SU_BOOST: c = cv(g_th.pad, 1); break; default: c = cv(g_th.turf, lv * 1.15f); }
        u.rect(x + i * s, y + j * s, s, s, c); }
    for (auto& o : HL.obj) { if (o.t == O_TELE) { u.rect(x + o.x * s - 1, y + o.z * s - 1, 3, 3, C(.8f, .5f, 1)); u.rect(x + o.x1 * s - 1, y + o.z1 * s - 1, 3, 3, C(.6f, .35f, .9f)); } else if (o.t == O_BUMPER || o.t == O_POST) u.rect(x + o.x * s - 1, y + o.z * s - 1, 2, 2, C(.9f, .9f, .9f)); }
    u.rect(x + HL.cupX * s - 1.5f, y + HL.cupZ * s - 1.5f, 3, 3, INK); u.rect(x + HL.cupX * s, y + HL.cupZ * s - 6, 1, 5, WHITE); u.rect(x + HL.cupX * s + 1, y + HL.cupZ * s - 6, 3, 2, RED);
    if (g_ball.result == 0 && (g_state == ST_AIM || g_state == ST_ROLL)) { float bx = x + g_ball.x * s, by = y + g_ball.z * s; u.rect(bx - 1.5f, by - 1.5f, 3, 3, pcol(g_cur)); if (g_state == ST_AIM) { for (int k = 2; k < 6; k++) u.rect(bx + sinf(g_yaw) * k * 1.6f, by - cosf(g_yaw) * k * 1.6f, 1, 1, fade(WHITE, .8f)); } }
}
static void drawCard(float W, float H, float minY = 0) {
    Ui& u = g_ui; int nh = RD.last - RD.first + 1; int perRow = nh > 9 ? 9 : nh; int blocks = (nh + perRow - 1) / perRow;
    float cw = 24, nameW = 72, totW = 48; float pw = nameW + perRow * cw + totW + 16; float rowH = H < 330 && RD.n > 2 && blocks > 1 ? 11.0f : 13.0f; float ph = 24 + blocks * (rowH * (2 + RD.n) + 8) + 18; float x = floorf(W / 2 - pw / 2), y = floorf(tmax(H / 2 - ph / 2 - 8, minY));
    u.panel(x, y, pw, ph, C(.98f, .95f, .86f, .97f), PINK); u.textf(W / 2, y + 6, INK, 1, 1, "SCORECARD  -  %s", RD.practice ? "PRACTICE" : courseOf(RD.first, RD.last) == 3 ? "ALL 18 HOLES" : THEME_NAME[HOLES[RD.first].theme]);
    float yy = y + 24;
    for (int b = 0; b < blocks; b++) {
        int h0 = RD.first + b * perRow, h1 = tmin(RD.last, h0 + perRow - 1);
        u.rect(x + 8, yy - 3, pw - 16, rowH * 2 + 1, C(.88f, .84f, .76f)); u.text(x + 10, yy, "HOLE", INK, 1, false); u.text(x + 10, yy + rowH, "PAR", INK, 1, false);
        int parSum = 0; for (int i = h0; i <= h1; i++) { float cx = x + 8 + nameW + (i - h0) * cw + cw / 2; u.textf(cx, yy, i == g_hole ? C(.85f, .2f, .45f) : INK, 1, 1, "%d", i + 1); u.textf(cx, yy + rowH, C(.35f, .3f, .4f), 1, 1, "%d", HOLES[i].par); parSum += HOLES[i].par; }
        u.textf(x + pw - 8 - totW / 2, yy, INK, 1, 1, b == blocks - 1 && blocks > 1 ? "BACK" : blocks > 1 ? "FRONT" : "TOTAL"); u.textf(x + pw - 8 - totW / 2, yy + rowH, C(.35f, .3f, .4f), 1, 1, "%d", parSum);
        float ry = yy + rowH * 2 + 1;
        for (int p = 0; p < RD.n; p++) { u.rect(x + 8, ry + p * rowH - 1, 4, rowH - 2, pcol(p)); u.text(x + 15, ry + p * rowH, PNAME[p], INK, 1, false); int sum = 0;
            for (int i = h0; i <= h1; i++) { int s = RD.score[p][i]; if (!s) continue; sum += s; float cx = x + 8 + nameW + (i - h0) * cw + cw / 2; int d = s - HOLES[i].par; Col c = s == 1 ? C(.9f, .2f, .5f) : d < 0 ? C(.75f, .5f, 0) : d == 0 ? INK : C(.55f, .5f, .55f);
                if (d < 0) u.frame(cx - 7, ry + p * rowH - 2, 14, rowH, c); u.textf(cx, ry + p * rowH, c, 1, 1, "%d", s); }
            u.textf(x + pw - 8 - totW / 2, ry + p * rowH, INK, 1, 1, "%d", sum); }
        yy += rowH * (2 + RD.n) + 8;
    }
    if (RD.n >= 1) { float ty = yy; for (int p = 0; p < RD.n; p++) { int t = totalOf(p), d = t - parUpTo(p); char ds[16]; if (d == 0) snprintf(ds, sizeof ds, "E"); else snprintf(ds, sizeof ds, "%+d", d);
            u.textf(x + 14 + p * ((pw - 20) / RD.n), ty, pcol(p), 1, 0, RD.n > 2 ? "P%d  %d  (%s)" : "PLAYER %d  %d  (%s)", p + 1, t, ds); } }
}
static void hud(float W, float H) {
    Ui& u = g_ui; const HoleDef& D = HOLES[g_hole];
    if (g_state == ST_INTRO) {
        float a = smooth(0, .4f, g_stT) * (1 - smooth(3.2f, 3.6f, g_stT)); float y = H * 0.62f;
        float pw = (float)tmax(300, tmax(Ui::width(D.name, 2), Ui::width(D.tip)) + 32); y = floorf(H - 112);
        u.panel(W / 2 - pw / 2, y, pw, 82, C(.1f, .07f, .16f, .88f * a), fade(PINK, a));
        u.textf(W / 2, y + 8, fade(GOLD, a), 1, 1, "%s  -  HOLE %d", THEME_NAME[D.theme], g_hole + 1); u.textf(W / 2, y + 22, fade(CREAM, a), 2, 1, "%s", D.name); u.textf(W / 2, y + 47, fade(MINT, a), 1, 1, "PAR %d", D.par);
        u.textf(W / 2, y + 62, fade(CREAM, a * .75f), 1, 1, "%s", D.tip); u.textf(W / 2, H - 14, fade(CREAM, .5f * a), 1, 1, "CLICK TO SKIP");
        return;
    }
    if (g_state == ST_CARD || g_state == ST_FINAL) return;
    // hole card
    { char h1[16], h2[16]; snprintf(h1, sizeof h1, "HOLE %d", g_hole + 1); snprintf(h2, sizeof h2, "PAR %d", D.par); float x2 = 13.0f + tmax(Ui::width(h1), Ui::width(h2)) + 10;
      float pw = x2 + tmax(Ui::width(D.name), Ui::width(THEME_NAME[D.theme])) + 10 - 6;
      u.panel(6, 6, pw, 39, C(.1f, .07f, .16f, .8f), fade(PINK, .9f)); u.text(13, 12, h1, GOLD); u.text(x2, 12, D.name, CREAM); u.text(13, 27, h2, MINT); u.text(x2, 27, THEME_NAME[D.theme], fade(CREAM, .7f)); }
    // player card
    { float pw = 132, x = W - 6 - pw; u.panel(x, 6, pw, 39, C(.1f, .07f, .16f, .8f), fade(pcol(g_cur), .95f)); u.rect(x + 8, 12, 6, 9, pcol(g_cur)); u.textf(x + 19, 12, pcol(g_cur), 1, 0, "%s", PNAME[g_cur]);
      u.textf(x + 8, 27, CREAM, 1, 0, "STROKE %d", tmin(g_strokes + (g_state == ST_AIM ? 1 : 0), MAX_STROKES)); int t = totalOf(g_cur), d = t - parUpTo(g_cur); char ds[16]; if (d == 0) snprintf(ds, sizeof ds, "E"); else snprintf(ds, sizeof ds, "%+d", d);
      u.textf(x + pw - 8, 27, d < 0 ? GOLD : d == 0 ? CREAM : GREY, 1, 2, "%s", ds); }
    if (RD.n > 1) { for (int p = 0; p < RD.n; p++) { if (p == g_cur) continue; float y = 51 + (p > g_cur ? p - 1 : p) * 13; int t = totalOf(p), d = t - parUpTo(p); char ds[16]; if (d == 0) snprintf(ds, sizeof ds, "E"); else snprintf(ds, sizeof ds, "%+d", d); u.textf(W - 8, y, fade(pcol(p), .8f), 1, 2, "%s %s", PNAME[p], ds); } }
    minimap(10, H - 10 - floorf(tmin(5.0f, tmin(78.0f / HL.W, 78.0f / HL.H))) * HL.H);
    if (g_state == ST_AIM && !g_overview) {
        float bw = 150, bx = W / 2 - bw / 2, by = H - 28;
        if (g_charging || g_keyCharge) {
            u.panel(bx - 4, by - 4, bw + 8, 16, C(.1f, .07f, .16f, .85f), CREAM);
            int n = (int)(g_power * bw); for (int i = 0; i < n; i++) { float k = i / bw; Col c = k < .5f ? lerpc(MINT, GOLD, k * 2) : lerpc(GOLD, RED, (k - .5f) * 2); u.rect(bx + i, by, 1, 8, c); }
            for (int k = 1; k < 4; k++) u.rect(bx + bw * k / 4, by, 1, 8, fade(INK, .5f));
            u.textf(W / 2, by - 17, CREAM, 1, 1, "%d%%", (int)(g_power * 100 + .5f));
            u.textf(W / 2, by + 15, fade(CREAM, .55f), 1, 1, g_keyCharge ? "RELEASE SPACE TO PUTT" : "LET GO TO PUTT  -  RIGHT CLICK CANCELS");
        } else if (g_help && !g_paused) u.textf(W / 2, by + 6, fade(CREAM, .7f), 1, 1, "HOLD LEFT BUTTON AND PULL BACK TO PUTT");
    }
    if (g_help && !g_paused && (g_state == ST_AIM || g_state == ST_ROLL)) { float x = W - 8, y = W < 560 ? H - 92 : H - 60; const char* L[4] = { "MOUSE  AIM   SHIFT  FINE AIM", "WHEEL  ZOOM   TAB  WHOLE HOLE", "SPACE  PUTT WITH KEYS", "H  HIDE HELP   ESC  MENU" }; for (int i = 0; i < 4; i++) u.textf(x, y + i * 13, fade(CREAM, .55f), 1, 2, "%s", L[i]); }
    if (g_overview) u.textf(W / 2, H - 22, fade(CREAM, .8f), 1, 1, "THE WHOLE HOLE");
}
static void drawBanner(float W, float H) {
    if (g_bannerT > g_bannerDur) return; Ui& u = g_ui; float t = g_bannerT; float a = smooth(0, .12f, t) * (1 - smooth(g_bannerDur - .35f, g_bannerDur, t)); float pop = 1 + 0.25f * expf(-t * 9) * sinf(t * 30);
    int fit = (int)tmax(1.0f, floorf((W - 40) / (float)tmax(1, Ui::width(g_banner)))); int k = tmin(g_bannerBig, fit); float y = floorf(H < 330 ? H * 0.46f : H * 0.36f); int kk = (int)tmax(1.0f, floorf(k * pop + 0.5f));
    u.textf(W / 2, y - 5 * kk, fade(g_bannerCol, a), kk, 1, "%s", g_banner); if (g_sub[0]) u.textf(W / 2, y + 5 * kk + 6, fade(CREAM, a), 1, 1, "%s", g_sub);
}

// ------------------------------------------------------------------ the game's update
static bool anyClick() { return g_mbHit[0] || g_hit[VK_SPACE] || g_hit[VK_RETURN]; }
static void aimInput(float dt) {
    if (g_bot) return;
    bool fine = g_key[VK_SHIFT]; float sens = cfg.sens * (fine ? 0.25f : 1.0f);
    g_overview = g_key[VK_TAB];
    if (g_hit['H'] || g_hit[VK_F1]) g_help = !g_help;
    if (!g_charging) g_yaw += g_mx * 0.0032f * sens; else g_yaw += g_mx * 0.0006f * sens;
    float kr = (g_key[VK_LEFT] || g_key['A'] ? -1.f : 0.f) + (g_key[VK_RIGHT] || g_key['D'] ? 1.f : 0.f); g_yaw += kr * dt * (fine ? 0.25f : 1.2f);
    if (!g_charging) g_pitch = clampf(g_pitch + g_my * 0.0025f * cfg.sens, 0.12f, 1.35f);
    float kp = (g_key[VK_UP] || g_key['W'] ? 1.f : 0.f) - (g_key[VK_DOWN] || g_key['S'] ? 1.f : 0.f); g_pitch = clampf(g_pitch + kp * dt * 0.8f, 0.12f, 1.35f);
    if (g_wheel) g_dist = clampf(g_dist * powf(0.88f, (float)g_wheel), 1.6f, 16);
    if (g_overview) { g_charging = g_keyCharge = false; g_power = 0; return; }
    // mouse: press, pull back, let go
    if (g_mbHit[0] && !g_keyCharge) { g_charging = true; g_power = 0; g_dragged = 0; }
    if (g_charging) { float before = g_power; g_power = clampf(g_power + g_my * 0.0032f * cfg.sens, 0, 1); if ((int)(before * 10) != (int)(g_power * 10)) A.ui(S_TICK, .15f, 0.8f + g_power); if (g_mbHit[1] || g_hit[VK_ESCAPE]) { g_charging = false; g_power = 0; g_hit[VK_ESCAPE] = false; }
        else if (!g_mb[0]) { if (g_power > 0.015f) shoot(g_yaw, g_power); else g_charging = false; } return; }
    // keys: hold space, the meter swings, let go
    if (g_hit[VK_SPACE]) { g_keyCharge = true; g_power = 0; g_powerDir = 1; }
    if (g_keyCharge) { g_power += g_powerDir * dt * 0.75f; if (g_power > 1) { g_power = 1; g_powerDir = -1; } if (g_power < 0) { g_power = 0; g_powerDir = 1; } if (g_hit[VK_ESCAPE]) { g_keyCharge = false; g_power = 0; g_hit[VK_ESCAPE] = false; } else if (!g_key[VK_SPACE]) { if (g_power > 0.015f) shoot(g_yaw, g_power); else g_keyCharge = false; } }
}
static std::vector<float> g_botDf; static int g_botDfHole = -1;
static void botPlay() {   // the demo / test bot: the same solver the build uses, aiming from wherever the ball is now
    if (g_botDfHole != g_hole) { g_botDf = distField(HL); g_botDfHole = g_hole; }
    Sim s = search(HL, g_botDf, g_ball, g_step, 144, 24); g_botPredict = s.b; g_botWait = true; g_yaw = s.yaw; g_botShots++; shoot(s.yaw, s.pw);
}
static void gameUpdate(float dt) {
    g_stT += dt; g_bannerT += dt;
    if (g_state != ST_CARD && g_state != ST_FINAL) tickPhysics(dt); else { g_step += (u32)(dt / STEP); }
    handleEvents();
    for (size_t i = 0; i < g_parts.size();) { Part& p = g_parts[i]; p.life -= dt; if (p.life <= 0) { p = g_parts.back(); g_parts.pop_back(); continue; }
        if (p.kind == 0) { p.v.y -= 2.5f * dt; p.v = p.v * expf(-1.8f * dt); p.v.x += sinf(g_t * 3 + p.max * 20) * dt * .8f; } else { p.v.y -= 9 * dt; } p.p += p.v * dt; i++; }
    // the flag comes out of the cup when the ball gets close
    { float d = sqrtf((g_ball.x - HL.cupX) * (g_ball.x - HL.cupX) + (g_ball.z - HL.cupZ) * (g_ball.z - HL.cupZ)); bool lift = (g_state == ST_ROLL && d < 2.2f) || g_state == ST_SUNK || (g_state == ST_AIM && d < 1.2f); g_flagLift = approach(g_flagLift, lift ? 1.f : 0.f, dt * 2.5f); }
    switch (g_state) {
    case ST_INTRO: if ((anyClick() && g_stT > 0.3f) || g_stT > 3.7f || g_bot) { enterAim(); g_snap = false; if (RD.n > 1) banner(PNAME[g_cur], "YOUR TURN", pcol(g_cur), 2, 1.6f); } break;
    case ST_AIM: if (g_bot) { if (g_stT > 0.05f) botPlay(); } else aimInput(dt); break;
    case ST_ROLL:
        if (!g_bot) { g_yaw += g_mx * 0.0032f * cfg.sens; if (g_wheel) g_dist = clampf(g_dist * powf(0.88f, (float)g_wheel), 1.6f, 16); g_overview = g_key[VK_TAB]; if (g_hit['H']) g_help = !g_help; }
        if (!g_ball.moving) {
            if (g_bot && g_botWait) { g_botWait = false; bool same = g_botPredict.result == g_ball.result && fabsf(g_botPredict.x - g_ball.x) < 1e-4f && fabsf(g_botPredict.z - g_ball.z) < 1e-4f; if (!same) { g_botMismatch++; LOG("  BOT MISMATCH: predicted (%.4f %.4f r%d) got (%.4f %.4f r%d)", g_botPredict.x, g_botPredict.z, g_botPredict.result, g_ball.x, g_ball.z, g_ball.result); } }
            if (g_ball.result == 1) {
                g_state = ST_SUNK; g_stT = 0; int par = HOLES[g_hole].par; const char* nm = scoreName(g_strokes, par); int d = g_strokes - par;
                Col c = g_strokes == 1 ? PINK : d < 0 ? GOLD : d == 0 ? MINT : CREAM; char sub[64]; snprintf(sub, sizeof sub, "%d STROKE%s", g_strokes, g_strokes == 1 ? "" : "S");
                banner(nm, sub, c, g_strokes == 1 ? 4 : d < 0 ? 3 : 2, 2.6f);
                vec3 cp = V(HL.cupX, HL.cupY + .1f, HL.cupZ);
                if (g_strokes == 1) { A.ui(S_JINGLE, .5f); A.ui(S_CHEER, .45f); A.add(S_MEOW, .3f, .3f, 1, 0.5f); burst(0, cp + V(0, .3f, 0), 260, V(1, 1, 1), 3.5f); g_shake = 1; }
                else if (d < 0) { A.ui(S_JINGLE, .4f); A.ui(S_CHEER, .3f); burst(0, cp + V(0, .3f, 0), 120, V(1, 1, 1), 2.6f); }
                else if (d == 0) { A.ui(S_CHEER, .18f); burst(0, cp + V(0, .3f, 0), 30, V(1, 1, 1), 1.8f); }
                else if (d >= 2) A.ui(S_SAD, .3f);
            } else if (g_ball.result >= 2) { g_state = ST_PENALTY; g_stT = 0; banner(g_ball.result == 2 ? "SPLASH!" : "OUT OF BOUNDS", "+1 STROKE", g_ball.result == 2 ? SKY : RED, 2, 1.5f); }
            else if (g_strokes >= MAX_STROKES) { banner("PICKED UP", "8 STROKES IS THE MOST", GREY, 2, 2.0f); g_state = ST_SUNK; g_stT = 0.4f; g_ball.result = 4; }
            else { enterAim(); }
        }
        break;
    case ST_PENALTY: if (g_stT > 1.5f) { g_strokes++; HL.place(g_ball, g_lastX, g_lastZ); g_prevBall = ballPos(); g_snap = true; if (g_strokes >= MAX_STROKES) { banner("PICKED UP", "8 STROKES IS THE MOST", GREY, 2, 2.0f); g_state = ST_SUNK; g_stT = 0.4f; g_ball.result = 4; } else enterAim(); } break;
    case ST_SUNK:
        if (HL.cupI >= 0 && g_ball.result == 1) { float k = 1 - expf(-8 * dt); g_ball.x += (HL.cupX - g_ball.x) * k; g_ball.z += (HL.cupZ - g_ball.z) * k; g_ball.y = approach(g_ball.y, HL.cupY - CUP_D, dt * 1.5f); }
        if (g_stT > 2.8f || (g_bot && g_stT > 0.2f)) finishPlayer(tmin(g_strokes, MAX_STROKES)); break;
    case ST_CARD: if ((anyClick() && g_stT > 0.5f) || (g_bot && g_stT > 0.1f)) { A.ui(S_UI2, .35f); if (g_hole < RD.last) startHole(g_hole + 1); else finishRound(); } break;
    case ST_FINAL: if ((anyClick() && g_stT > 0.8f) || (g_bot && g_stT > 0.1f)) { g_state = ST_TITLE; g_page = RD.practice ? PG_PRACTICE : PG_MAIN; g_sel = RD.practice ? RD.first : 0; loadHole(g_titleHole); g_snap = true; } break;
    }
}

// ------------------------------------------------------------------ one frame
static void frame(float dt, bool render) {
    g_t += dt; for (int i = 0; i < S_COUNT; i++) g_sndT[i] = tmax(0.0f, g_sndT[i] - dt);
    F.clear(); Ui& u = g_ui; u.v = &F.ui; u.W = R.W; u.H = R.H; float W = (float)R.W, H = (float)R.H;
    bool playing = g_state != ST_TITLE;
    if (!playing) {
        g_titleT += dt; g_step += (u32)(dt * 480); g_lostFocus = false;
        if (g_titleT > 16 && !g_bot) { g_titleT = 0; g_titleHole = (g_titleHole + 7) % 18; loadHole(g_titleHole); g_snap = true; }
    } else if (g_lostFocus && !g_paused && !g_quiet) {   // alt-tab and friends: drop any half-pulled putt and pause
        g_lostFocus = false; g_charging = g_keyCharge = false; g_power = 0; g_paused = true; g_page = PG_PAUSE; g_sel = 0;
    } else if (g_paused) {
        if (g_hit[VK_ESCAPE] && g_page == PG_PAUSE) { g_paused = false; g_hit[VK_ESCAPE] = false; }
    } else {
        if (g_hit[VK_ESCAPE] && (g_state != ST_AIM || (!g_charging && !g_keyCharge))) { g_paused = true; g_page = PG_PAUSE; g_sel = 0; g_hit[VK_ESCAPE] = false; A.ui(S_UI, .3f); }
        else gameUpdate(dt);
    }
    cameraUpdate(dt); setupFrame(); buildDyn();
    A.musicK = playing ? (g_paused ? .5f : 1.f) : 1.f;
    if (!render) return;
    if (!playing) { u.rect(0, 0, W, H, C(.05f, .03f, .1f, g_page == PG_MAIN ? .25f : .6f)); titleMenu(W, H); }
    else {
        hud(W, H); drawBanner(W, H);
        if (g_state == ST_CARD) { drawCard(W, H); u.textf(W / 2, H - 14, fade(CREAM, .6f + .3f * sinf(g_t * 4)), 1, 1, g_hole < RD.last ? "CLICK FOR THE NEXT HOLE" : "CLICK TO FINISH"); }
        if (g_state == ST_FINAL) {
            bool small = H < 330; drawCard(W, H, small ? 30.0f : 66.0f); int c = RD.practice ? -1 : courseOf(RD.first, RD.last);
            int best = 0; for (int p = 1; p < RD.n; p++) if (totalOf(p) < totalOf(best)) best = p;
            int ties = 0; for (int p = 0; p < RD.n; p++) if (totalOf(p) == totalOf(best)) ties++;
            char t[64]; if (RD.n > 1 && ties > 1) snprintf(t, sizeof t, ties == RD.n ? "ALL SQUARE!" : "A TIE AT THE TOP!"); else if (RD.n > 1) snprintf(t, sizeof t, "%s WINS!", PNAME[best]); else { int d = totalOf(0) - parUpTo(0); snprintf(t, sizeof t, d < 0 ? "%d UNDER PAR!" : d == 0 ? "LEVEL PAR" : "%d OVER PAR", d < 0 ? -d : d); }
            u.textf(W / 2, small ? 6 : 12, RD.n > 1 && ties == 1 ? pcol(best) : GOLD, small ? 2 : 3, 1, "%s", t);
            bool rec = false; for (int p = 0; p < RD.n; p++) if (g_newBest[p] && c >= 0) rec = true;
            if (rec && !small) u.textf(W / 2, 46, fade(PINK, .7f + .3f * sinf(g_t * 6)), 1, 1, "NEW COURSE RECORD: %d", SV.course[c]);
            if (rec && small) u.textf(W / 2, H - 14, fade(PINK, .7f + .3f * sinf(g_t * 6)), 1, 1, "NEW COURSE RECORD: %d  -  CLICK TO GO BACK", SV.course[c]);
            else u.textf(W / 2, H - 14, fade(CREAM, .6f + .3f * sinf(g_t * 4)), 1, 1, "CLICK TO GO BACK");
        }
        if (g_paused) {
            u.rect(0, 0, W, H, C(.04f, .02f, .08f, .55f)); g_mi.clear();
            if (g_page == PG_PAUSE) { u.textf(W / 2, 70, GOLD, 3, 1, "PAUSED"); mi(1, false, CREAM, "CARRY ON"); mi(2, false, CREAM, "SCORECARD"); mi(3, false, CREAM, "SETTINGS"); mi(4, false, GREY, "QUIT TO TITLE"); menuList(W / 2, 120, 180, 18);
                if (g_act == 1) g_paused = false; if (g_act == 3) { g_page = PG_SETTINGS; g_settingsFrom = PG_PAUSE; g_sel = 0; } if (g_act == 4) { g_paused = false; g_state = ST_TITLE; g_page = RD.practice ? PG_PRACTICE : PG_MAIN; g_sel = RD.practice ? RD.first : 0; loadHole(g_titleHole); g_snap = true; } if (g_act == 2) g_page = 99; }
            else if (g_page == 99) { drawCard(W, H); u.textf(W / 2, H - 14, fade(CREAM, .7f), 1, 1, "CLICK TO GO BACK"); if (anyClick() || g_hit[VK_ESCAPE]) { g_page = PG_PAUSE; g_hit[VK_ESCAPE] = false; } }
            else if (g_page == PG_SETTINGS) { u.textf(W / 2, 30, GOLD, 2, 1, "SETTINGS"); if (g_hit[VK_ESCAPE]) { g_page = PG_PAUSE; g_sel = 0; g_hit[VK_ESCAPE] = false; } else drawSettings(W, H, 70); }
        }
    }
    // a soft iris when holes change
    if (g_state == ST_INTRO) { F.irisR = smooth(0, 0.7f, g_stT) * 1.2f + 0.001f; F.irisX = .5f; F.irisY = .5f; }
}

// ------------------------------------------------------------------ the build-time tests (--shots)
static std::string g_shotDir;
static void shotFrame(const char* name, int frames = 1, float dt = 1 / 60.0f) {
    for (int i = 0; i < frames; i++) { memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_mx = g_my = 0; g_wheel = 0; g_cursorMoved = false; frame(dt, true); if (i == frames - 1) snprintf(R.shotPath, sizeof R.shotPath, "%s%s.png", g_shotDir.c_str(), name); R.draw(F); }
}
static void runTests() {
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    LOG("== solver: every hole, from the tee, with the game's own physics (%u threads)", std::thread::hardware_concurrency());
    int sumPar = 0, sumBest = 0, failed = 0;
    for (int idx = 0; idx < 18; idx++) {
        Hole h; const HoleDef& D = HOLES[idx]; h.load(D.tiles, D.heights, D.feats); std::vector<float> df = distField(h);
        Ball b0; h.place(b0, h.teeX, h.teeZ); int hio = 0; std::vector<Sim> all; Sim best = search(h, df, b0, 0, 144, 24, &hio, &all); int strokes = 0;
        int pen = 0, rests = 0; for (auto& s : all) { if (s.b.result >= 2) pen++; else if (s.b.result == 0) rests++; }
        if (best.b.result == 1) strokes = 1;
        else {
            struct Node { Ball b; u32 end; }; std::vector<Node> front;
            auto pick = [&](std::vector<Sim>& v, std::vector<Node>& out) { std::sort(v.begin(), v.end(), [](const Sim& a, const Sim& b) { return a.cost < b.cost; }); out.clear();
                for (auto& s : v) { if (s.b.result != 0) continue; bool apart = true; for (auto& o : out) if ((o.b.x - s.b.x) * (o.b.x - s.b.x) + (o.b.z - s.b.z) * (o.b.z - s.b.z) < 0.16f) { apart = false; break; } if (apart) { Node n = { s.b, s.end }; out.push_back(n); } if (out.size() >= 6) break; } };
            pick(all, front);
            for (int depth = 2; depth <= 5 && !strokes; depth++) { std::vector<Sim> next;
                for (auto& n : front) { std::vector<Sim> a2; Sim s = search(h, df, n.b, n.end + 240, 96, 20, 0, &a2); if (s.b.result == 1) { strokes = depth; break; } next.insert(next.end(), a2.begin(), a2.end()); }
                if (!strokes) pick(next, front); }
            if (!strokes) strokes = 9;
        }
        sumPar += D.par; sumBest += strokes; if (strokes > D.par) failed++;
        LOG("hole %2d %-20s par %d  solver %d  %s  hole-in-one shots %d/%d  splash/out %d  %s", idx + 1, D.name, D.par, strokes, strokes <= D.par ? "ok" : "OVER PAR", hio, 144 * 24, pen, strokes == 1 ? "(ace possible)" : "");
    }
    QueryPerformanceCounter(&t1); LOG("solver total: par %d, solver %d, holes over par %d (%.1f s)", sumPar, sumBest, failed, (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart);

    LOG("== a shaky human: the solver's chosen shot, played with a little aim and power wobble, 40 rounds a hole");
    for (int lvl = 0; lvl < 2; lvl++) { float wob = lvl ? 2.0f : 1.0f; LOG("-- %s", lvl ? "casual (twice the wobble)" : "steady"); float tot = 0; for (int idx = 0; idx < 18; idx++) {
        Hole h; const HoleDef& D = HOLES[idx]; h.load(D.tiles, D.heights, D.feats); std::vector<float> df = distField(h); const int NT = 40; int hist[10] = { 0 }; float sum = 0; u32 sd = 777u + idx * 31u;
        for (int tr = 0; tr < NT; tr++) { Ball b; h.place(b, h.teeX, h.teeZ); u32 st = (u32)(rnd01(sd) * 4800); int strokes = 0;
            while (strokes < MAX_STROKES) { Sim s = search(h, df, b, st, 72, 16); float g1 = rnd01(sd) + rnd01(sd) + rnd01(sd) - 1.5f, g2 = rnd01(sd) + rnd01(sd) + rnd01(sd) - 1.5f;
                float yaw = s.yaw + g1 * 0.035f * wob, pw = clampf(s.pw * (1 + g2 * 0.08f * wob), 0.02f, 1); u32 end; Ball e = simulate(h, b, yaw, pw, st, end); strokes++; st = end + 300 + (u32)(rnd01(sd) * 1500);
                if (e.result == 1) break; if (e.result >= 2) { strokes++; continue; } b = e; }
            strokes = tmin(strokes, MAX_STROKES); hist[strokes]++; sum += strokes; }
        tot += sum / NT; LOG("hole %2d %-20s par %d  average %.2f   aces %d  1:%d 2:%d 3:%d 4:%d 5+:%d", idx + 1, D.name, D.par, sum / NT, hist[1], hist[1], hist[2], hist[3], hist[4], hist[5] + hist[6] + hist[7] + hist[8]); }
      int P = 0; for (auto& d : HOLES) P += d.par; LOG("shaky human: %.1f strokes over 18 (par %d)", tot, P); }

    LOG("== jumps: walls at the ends of ramps, and shots straight up every ramp that come back down without a wall to blame");
    { int bad = 0; for (int idx = 0; idx < 18; idx++) {
        Hole h; const HoleDef& D = HOLES[idx]; h.load(D.tiles, D.heights, D.feats); h.ev = 0;
        for (auto& s : h.segs) { if (s.kind == 0) continue; bool horiz = s.az == s.bz; int i0, j0, i1, j1; if (horiz) { i0 = i1 = (int)tmin(s.ax, s.bx); j0 = (int)s.az - 1; j1 = (int)s.az; } else { j0 = j1 = (int)tmin(s.az, s.bz); i0 = (int)s.ax - 1; i1 = (int)s.ax; }
            const Tile& A = h.at(i0, j0); const Tile& B = h.at(i1, j1); bool alongA = A.ramp && ((A.ramp == 1 || A.ramp == 3) == horiz), alongB = B.ramp && ((B.ramp == 1 || B.ramp == 3) == horiz);
            float th = tmax(s.ta, s.tb), hiA = isFloor(A.s) ? tmax(A.h[0], A.h[2]) : -9, hiB = isFloor(B.s) ? tmax(B.h[0], B.h[2]) : -9;
            bool rampIsLow = (alongA && hiA < th - 0.04f) || (alongB && hiB < th - 0.04f);   // a ramp that runs up into a higher step is a real wall
            if (s.step && ((alongA && tmax(s.fa0, s.fa1) > th - 0.04f) || (alongB && tmax(s.fb0, s.fb1) > th - 0.04f))) continue;   // the ramp is the high side: the seam lets it fly
            if ((alongA || alongB) && !rampIsLow) { bad++; LOG("  hole %d: wall across a ramp at (%.0f %.0f)-(%.0f %.0f) tops %.2f %.2f, tiles s%d ramp%d h %.2f | s%d ramp%d h %.2f", idx + 1, s.ax, s.az, s.bx, s.bz, s.ta, s.tb, A.s, A.ramp, A.h[0], B.s, B.ramp, B.h[0]); } }
        // fire up every ramp column from two tiles below it, at every power, and catch any that hit a wall on the ramp itself
        for (int j = 0; j < h.H; j++) for (int i = 0; i < h.W; i++) { const Tile& T = h.at(i, j); if (!T.ramp || !isSolidFloor(T.s)) continue;
            static const int DI[5] = { 0, 0, 1, 0, -1 }, DJ[5] = { 0, -1, 0, 1, 0 }; int r = T.ramp; int si = i - DI[r], sj = j - DJ[r]; while (h.at(si, sj).ramp == r) { si -= DI[r]; sj -= DJ[r]; }
            if (!isSolidFloor(h.at(si, sj).s) || h.at(si, sj).ramp) continue;
            { int ti = i, tj = j; while (h.at(ti, tj).ramp == r) { ti += DI[r]; tj += DJ[r]; } const Tile& Top = h.at(ti, tj); float a0, a1, t0, t1; h.edgeH(h.at(ti - DI[r], tj - DJ[r]), r, t0, t1);
              bool kicker = Top.s == SU_CHASM || Top.s == SU_WATER || (isFloor(Top.s) && Top.h[0] < t0 - 0.05f && Top.h[1] < t0 - 0.05f); (void)a0; (void)a1; (void)t1; if (!kicker) continue; }
            float yaw = r == 1 ? 0 : r == 2 ? PI / 2 : r == 3 ? PI : -PI / 2;
            for (int k = 0; k < 40; k++) { float pw = 0.25f + 0.75f * k / 39; Ball b; h.place(b, si + .5f, sj + .5f); std::vector<Ev> ev; h.ev = &ev; Hole::hit(b, yaw, Hole::puttSpeed(pw));
                for (int st = 0; st < 480 * 6 && b.moving; st++) { h.step(b, st * STEP); for (auto& e : ev) if (e.t == E_WALL || e.t == E_HIT) { int ei = (int)floorf(e.x), ej = (int)floorf(e.z); const Tile& Et = h.at(ei, ej);
                        if (Et.ramp == r || (ei == i + DI[r] && ej == j + DJ[r])) { float vAlong = b.vx * DI[r] + b.vz * DJ[r]; if (vAlong < 0) { bad++; if (bad < 40) LOG("  hole %d: ramp (%d %d) shot power %.2f bounced back off a wall at (%.2f %.2f %.3f)", idx + 1, i, j, pw, e.x, e.z, e.y); st = 1 << 30; break; } } }
                    ev.clear(); } h.ev = 0; } }
      } LOG("jumps: %d problems", bad); }

    LOG("== robustness: random shots from random spots on every hole");
    int anomalies = 0;
    for (int idx = 0; idx < 18; idx++) {
        Hole h0; const HoleDef& D = HOLES[idx]; h0.load(D.tiles, D.heights, D.feats);
        std::vector<int> floors; for (int j = 0; j < h0.H; j++) for (int i = 0; i < h0.W; i++) { int s = h0.at(i, j).s; if (isSolidFloor(s) && s != SU_TALL && s != SU_BLOCK && s != SU_CUP) floors.push_back(j * h0.W + i); }
        const int NS = 600; std::vector<int> bad(NS, 0); std::vector<std::string> why(NS);
        parallelFor(NS, h0, [&](int k, Hole& h) {
            u32 sd = 1234567u + idx * 7919u + k * 104729u; Ball b; int f = floors[rnd32(sd) % floors.size()]; float x = f % h.W + 0.15f + 0.7f * rnd01(sd), z = f / h.W + 0.15f + 0.7f * rnd01(sd); if (k < NS / 3) { x = h.teeX; z = h.teeZ; }
            h.place(b, x, z); u32 s0 = rnd32(sd) % 4800, end; float yaw = rnd01(sd) * 2 * PI, pw = rnd01(sd);
            for (auto& o : h.obj) if (o.t != O_TELE) { float dx = x - o.x, dz = z - o.z; if (dx * dx + dz * dz < 1.0f) return; }
            Ball e = simulate(h, b, yaw, pw, s0, end, 480 * 30); char w[160] = { 0 };
            if (e.moving) { const Tile& t = h.at((int)floorf(e.x), (int)floorf(e.z)); snprintf(w, sizeof w, "never stopped (v %.3f %.3f %.3f air %d tile s%d ramp%d boost%d)", e.vx, e.vy, e.vz, (int)e.air, t.s, t.ramp, t.boost); }
            else if (e.result == 0) { const Tile& t = h.at((int)floorf(e.x), (int)floorf(e.z)); float fh = h.floorH(e.x, e.z);
                if (!isFloor(t.s)) snprintf(w, sizeof w, "rests off the course");
                else if (fabsf(e.y - fh) > 0.02f) snprintf(w, sizeof w, "rests %.3f off the floor", e.y - fh);
                else if (t.s == SU_TALL || t.s == SU_BLOCK) snprintf(w, sizeof w, "rests on top of a block");
                else for (auto& s : h.segs) { float ex = s.bx - s.ax, ez = s.bz - s.az, L2 = ex * ex + ez * ez, u = clampf(((e.x - s.ax) * ex + (e.z - s.az) * ez) / L2, 0, 1); float qx = s.ax + ex * u, qz = s.az + ez * u; if ((e.x - qx) * (e.x - qx) + (e.z - qz) * (e.z - qz) < BALL_R * BALL_R * 0.8f && e.y < lerpf(s.ta, s.tb, u) - 0.03f) { snprintf(w, sizeof w, "rests inside a wall"); break; } } }
            if (w[0]) { bad[k] = 1; char full[300]; snprintf(full, sizeof full, "%s: from (%.2f %.2f) yaw %.3f power %.3f step %u -> (%.3f %.3f %.3f)", w, x, z, yaw, pw, s0, e.x, e.y, e.z); why[k] = full; } });
        int n = 0; for (int k = 0; k < NS; k++) if (bad[k]) { n++; if (n <= 3) LOG("  hole %d: %s", idx + 1, why[k].c_str()); }
        LOG("hole %2d: %d of %d random shots ended badly", idx + 1, n, NS); anomalies += n;
    }
    LOG("robustness: %d anomalies in total", anomalies);

    LOG("== audio: synthesize every sound and mix 20 s of each song with effects on top (no device needed)");
    { A.volume = 0.8f; A.musicVol = 0.55f; A.quit = false; A.birdK = A.surfK = A.cricketK = 0; A.musicK = 1; A.curSong = -1; A.s1 = A.s2 = A.sPh = 0; A.bird = A.birdF = A.birdPh = A.crPh = A.crT = A.crGate = 0; A.musT = A.nextT = 0; A.stepN = 0;
      InitializeCriticalSection(&A.cs); A.synth(); for (int i = 0; i < S_COUNT; i++) { float pk = 0; bool bad = false; for (float v : A.snd[i]) { if (!(v == v) || fabsf(v) > 1e6f) bad = true; pk = tmax(pk, fabsf(v)); } if (bad || A.snd[i].empty()) LOG("  sound %d is broken (%d samples, peak %.2f)", i, (int)A.snd[i].size(), pk); }
      A.ok = true; static short ob[Audio::N * 2]; u32 sd = 5;
      for (int song = 0; song < 3; song++) { A.song = song; A.birdK = song == 0; A.surfK = song == 1; A.cricketK = song == 2; int clip = 0, peak = 0; double e = 0; long n = 0;
          for (int k = 0; k < 20 * Audio::RATE / Audio::N; k++) { if (k % 25 == 0) A.at((int)(rnd32(sd) % S_TICK + 1) - 1, V(rnd01(sd) * 4 - 2, 0, 3), V(1, 0, 0), 0.6f, 1); A.mixInto(ob);
              for (int i = 0; i < Audio::N * 2; i++) { int v = ob[i]; if (v >= 32767 || v <= -32767) clip++; peak = tmax(peak, abs(v)); e += (double)v * v; n++; } }
          LOG("song %d: peak %d, rms %.0f, clipped samples %d", song, peak, sqrt(e / n), clip); }
      A.ok = false; A.voices.clear(); }

    LOG("== the bot plays all 18 through the real game loop");
    g_bot = true; startRound(0, 17, 1, false); int guard = 0;
    while (g_state != ST_TITLE && guard < 200000) { memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_mx = g_my = 0; frame(1 / 60.0f, false); guard++; }
    LOG("bot round: %d strokes (par 49) in %d shots, %d mismatches between the solver's prediction and the game, %d frames", totalOf(0), g_botShots, g_botMismatch, guard);
    for (int i = 0; i < 18; i++) LOG("  hole %2d: %d", i + 1, RD.score[0][i]);
    g_bot = false;
    QueryPerformanceCounter(&t1); LOG("tests done in %.1f s", (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart);
}
// a scripted player: only key presses, clicks and mouse drags, through the real menus, aiming, pausing and scorecards
static void inputFrame(int keyHit = 0, bool click = false, bool hold = false, float my = 0) {
    memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_mx = 0; g_my = my; g_wheel = 0; g_cursorMoved = false;
    if (keyHit) { g_hit[keyHit] = true; g_key[keyHit] = true; } if (click) g_mbHit[0] = true; g_mb[0] = hold || click; frame(1 / 60.0f, true); if (keyHit) g_key[keyHit] = false;
}
static void runInputTest() {
    LOG("== a scripted player drives the real menus and the mouse putt through The Garden");
    bool savedBot = g_bot; g_bot = false; g_state = ST_TITLE; g_page = PG_MAIN; g_sel = 0; g_paused = false; loadHole(g_titleHole); int fails = 0;
    auto expect = [&](bool c, const char* what) { if (!c) { fails++; LOG("  INPUT TEST FAILED: %s (state %d page %d hole %d)", what, g_state, g_page, g_hole + 1); } };
    g_cursor.x = g_cursor.y = -100;   // keep the pointer off the menus
    inputFrame(VK_RETURN); expect(g_page == PG_PLAY, "PLAY opens the course list");
    inputFrame(VK_RETURN); expect(g_state == ST_INTRO && g_hole == 0 && RD.n == 1, "enter on THE GARDEN starts hole 1");
    inputFrame(); inputFrame(); for (int k = 0; k < 30; k++) inputFrame(); inputFrame(0, true); inputFrame(); expect(g_state == ST_AIM, "a click skips the intro");
    inputFrame(VK_ESCAPE); expect(g_paused && g_page == PG_PAUSE, "esc pauses"); inputFrame(VK_RETURN); expect(!g_paused, "carry on unpauses");
    std::vector<float> df; int lastHole = -1, shots = 0, guard = 0;
    while (g_state != ST_FINAL && guard++ < 60000) {
        if (g_hole != lastHole) { df = distField(HL); lastHole = g_hole; }
        if (g_state == ST_AIM && !g_charging && !g_paused) {
            Sim s = search(HL, df, g_ball, g_step + 1, 72, 16); g_yaw = s.yaw;   // aim by hand would be the mouse x; set it directly
            // press, pull the mouse back exactly as far as the power needs, let go
            inputFrame(0, true, true); float need = s.pw / (0.0032f * cfg.sens); int steps = 6; for (int k = 0; k < steps; k++) inputFrame(0, false, true, need / steps);
            float pw = g_power; inputFrame(0, false, false); shots++;
            if (g_state != ST_ROLL) { expect(false, "letting go of the button putts"); break; }
            if (fabsf(pw - s.pw) > 0.01f) LOG("  pulled power %.3f for a wanted %.3f", pw, s.pw);
        } else if (g_state == ST_CARD || g_state == ST_INTRO) { for (int k = 0; k < 40; k++) inputFrame(); inputFrame(0, true); inputFrame(); }
        else inputFrame();
    }
    expect(g_state == ST_FINAL, "the round reaches the final scorecard");
    int tot = totalOf(0); bool all = true; for (int i = 0; i < 6; i++) if (RD.score[0][i] < 1 || RD.score[0][i] > MAX_STROKES) all = false; expect(all, "every hole has a score");
    for (int k = 0; k < 60; k++) inputFrame(); inputFrame(0, true); inputFrame(); expect(g_state == ST_TITLE && g_page == PG_MAIN, "a click on the final card goes back to the title");
    // practice, then quit from the pause menu back to the practice list
    g_page = PG_PRACTICE; g_sel = 4; inputFrame(VK_RETURN); expect(g_state == ST_INTRO && g_hole == 4 && RD.practice, "practice starts the chosen hole");
    for (int k = 0; k < 40; k++) inputFrame(); inputFrame(0, true); inputFrame(); inputFrame(VK_ESCAPE); inputFrame(VK_UP); expect(g_sel == 3, "up moves to QUIT TO TITLE"); inputFrame(VK_RETURN);
    expect(g_state == ST_TITLE && g_page == PG_PRACTICE && g_sel == 4, "quitting practice returns to the practice list on that hole");
    // a right click cancels a pulled putt
    startRound(0, 0, 2, false); for (int k = 0; k < 40; k++) inputFrame(); inputFrame(0, true); inputFrame(); int st = g_strokes; inputFrame(0, true, true); inputFrame(0, false, true, 100); g_mbHit[1] = true; memset(g_hit, 0, sizeof g_hit); g_mb[0] = true; g_my = 0; g_mx = 0; frame(1 / 60.0f, true); g_mbHit[1] = false; inputFrame(0, false, false);
    expect(g_state == ST_AIM && g_strokes == st && !g_charging, "right click cancels a pulled putt");
    LOG("scripted player: The Garden in %d strokes over %d putts, %d failed checks", tot, shots, fails);
    g_bot = savedBot; g_state = ST_TITLE; g_page = PG_MAIN; g_paused = false;
}
static void runShots() {
    g_shotDir = std::string(g_dir) + "test_results\\";
    R.shotK = 2;
    g_state = ST_TITLE; g_page = PG_MAIN; loadHole(3); g_snap = true; shotFrame("00_title", 40);
    g_page = PG_PLAY; g_sel = 1; shotFrame("01_play", 2);
    g_page = PG_PRACTICE; g_sel = 3; shotFrame("02_practice", 2);
    g_page = PG_SETTINGS; g_settingsFrom = PG_MAIN; g_sel = 6; shotFrame("03_settings", 2);
    // every hole: the intro card, the overview and an aim at the cup
    for (int i = 0; i < 18; i++) {
        startRound(i, i, 2, false); char n[64];
        if (i == 3 || i == 17) { g_stT = 1.6f; snprintf(n, sizeof n, "h%02d_intro", i + 1); shotFrame(n, 2); }
        enterAim(); g_snap = true; g_key[VK_TAB] = true; snprintf(n, sizeof n, "h%02d_overview", i + 1); shotFrame(n, 3);
        g_key[VK_TAB] = false; g_snap = true; g_charging = true; g_power = 0.55f; g_mb[0] = true; snprintf(n, sizeof n, "h%02d_aim", i + 1); shotFrame(n, 3); g_mb[0] = false; g_charging = false;
    }
    // a hole in one on hole 1 through the real flow: the bot's best shot
    g_bot = false; startRound(0, 0, 1, false); enterAim(); { std::vector<float> df = distField(HL); Sim s = search(HL, df, g_ball, g_step, 144, 24); g_yaw = s.yaw; shoot(s.yaw, s.pw); LOG("shot test: hole 1 best shot ends with result %d", s.b.result); }
    for (int k = 0; k < 900 && g_state == ST_ROLL; k++) { memset(g_hit, 0, sizeof g_hit); frame(1 / 60.0f, false); if (k == 20) { shotFrame("10_rolling", 1); } }
    shotFrame("11_sunk", 25);
    // a splash on hole 8
    startRound(7, 7, 1, false); enterAim(); g_snap = true; shoot(g_yaw, 0.35f); for (int k = 0; k < 900 && g_state == ST_ROLL; k++) frame(1 / 60.0f, false); shotFrame("12_penalty", 10);
    // a scorecard and the end of a round
    startRound(0, 5, 3, false); for (int p = 0; p < 3; p++) for (int i = 0; i < 6; i++) RD.score[p][i] = HOLES[i].par + ((p + i) % 3) - 1; g_hole = 5; g_state = ST_CARD; g_stT = 1; shotFrame("13_card", 2);
    startRound(0, 17, 2, false); for (int p = 0; p < 2; p++) for (int i = 0; i < 18; i++) RD.score[p][i] = HOLES[i].par + ((p * 2 + i) % 4) - 1 - (i == 6 && p == 0 ? 1 : 0); RD.score[0][2] = 1; g_hole = 17; g_state = ST_FINAL; g_stT = 1; shotFrame("14_final", 2);
    g_state = ST_AIM; g_paused = true; g_page = PG_PAUSE; startRound(12, 12, 1, false); enterAim(); g_paused = true; g_page = PG_PAUSE; shotFrame("15_pause", 2); g_paused = false;
    // four players: the in-game HUD and the final card, then the main screens again at every pixel size
    startRound(17, 17, 4, false); for (int p = 0; p < 4; p++) RD.score[p][17] = 0; RD.score[1][17] = 0; enterAim(); g_cur = 2; g_snap = true; shotFrame("16_hud4", 3);
    startRound(0, 17, 4, false); for (int p = 0; p < 4; p++) for (int i = 0; i < 18; i++) RD.score[p][i] = HOLES[i].par + ((p * 3 + i) % 5) - 1; g_hole = 17; g_state = ST_FINAL; g_stT = 1; g_newBest[0] = true; shotFrame("17_final4", 2);
    static const int LN[2] = { 270, 540 };
    for (int li = 0; li < 2; li++) { int L = LN[li]; R.targetLines = L; R.dirty = true; char n[64];
        g_state = ST_TITLE; g_page = PG_MAIN; g_sel = 0; loadHole(3); g_snap = true; snprintf(n, sizeof n, "px%d_title", L); shotFrame(n, 3);
        g_page = PG_PLAY; g_sel = 2; snprintf(n, sizeof n, "px%d_play", L); shotFrame(n, 2);
        g_page = PG_PRACTICE; g_sel = 17; snprintf(n, sizeof n, "px%d_practice", L); shotFrame(n, 2);
        g_page = PG_SETTINGS; g_sel = 0; snprintf(n, sizeof n, "px%d_settings", L); shotFrame(n, 2);
        startRound(13, 13, 3, false); g_stT = 1.6f; snprintf(n, sizeof n, "px%d_intro", L); shotFrame(n, 2);
        enterAim(); g_snap = true; g_charging = true; g_power = 0.4f; g_mb[0] = true; snprintf(n, sizeof n, "px%d_aim", L); shotFrame(n, 3); g_mb[0] = false; g_charging = false;
        banner("HOLE IN ONE!", "1 STROKE", PINK, 4, 9); g_state = ST_SUNK; g_stT = 0; snprintf(n, sizeof n, "px%d_banner", L); shotFrame(n, 8);
        startRound(0, 17, 4, false); for (int p = 0; p < 4; p++) for (int i = 0; i < 18; i++) RD.score[p][i] = HOLES[i].par + ((p * 3 + i) % 5) - 1; g_hole = 17; g_state = ST_FINAL; g_stT = 1; g_newBest[1] = true; snprintf(n, sizeof n, "px%d_final4", L); shotFrame(n, 2);
        g_state = ST_AIM; startRound(4, 4, 1, false); enterAim(); g_paused = true; g_page = PG_PAUSE; g_sel = 0; snprintf(n, sizeof n, "px%d_pause", L); shotFrame(n, 2); g_paused = false; }
    R.targetLines = 360; R.dirty = true;
    LOG("shots done");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool shots = strstr(cmd, "--shots") != 0; bool windowed = strstr(cmd, "--windowed") != 0 || shots;
    chooseDataDir(); char lp[MAX_PATH]; if (shots) snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); else snprintf(lp, MAX_PATH, "%sclaudette.log", g_data); if (shots) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); g_log = fopen(lp, "w"); g_quiet = shots;
    loadCfg(); loadSave(); int keepFs = cfg.fullscreen; if (windowed) cfg.fullscreen = 0; srand(1234);
    { HMODULE u32 = GetModuleHandleA("user32.dll"); typedef BOOL(WINAPI * DpiFn)(); DpiFn f = u32 ? (DpiFn)GetProcAddress(u32, "SetProcessDPIAware") : 0; if (f) f(); }   // crisp pixels on scaled displays
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "claudette"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("claudette", "CLAUDETTE'S CRAZY GOLF", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (cfg.fullscreen) setFullscreen(true);
    timeBeginPeriod(1); loadPixFont(12);   /* Determination's own pixel grid is 12 px: smaller sizes merge strokes (R turns into A, 8 into 0) */
    R.init(g_wnd, hi, cfg.vsync != 0, cfg.lines);
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    if (shots) { A.ok = false; A.volume = 0; A.musicVol = 0; runTests(); runInputTest(); runShots(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    A.init(cfg.volume / 100.0f, cfg.music / 100.0f);
    loadHole(g_titleHole); g_state = ST_TITLE; g_snap = true;
    LARGE_INTEGER fq, last; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last);
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_mbUp[0] = g_mbUp[1] = false; g_wheel = 0; g_mx = g_my = 0; g_cursorMoved = false;
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f);
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        bool wantCap = g_focus && g_state != ST_TITLE && !g_paused && (g_state == ST_AIM || g_state == ST_ROLL || g_state == ST_PENALTY || g_state == ST_SUNK || g_state == ST_INTRO);
        capture(wantCap);
        frame(dt, true);
        if (g_hit[VK_F12]) { SYSTEMTIME st; GetLocalTime(&st); snprintf(R.shotPath, sizeof R.shotPath, "%sclaudette_%02d%02d%02d.png", g_data, st.wHour, st.wMinute, st.wSecond); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        R.draw(F);
        if (!g_focus) Sleep(10);
    }
    if (windowed && !g_fsTouched) cfg.fullscreen = keepFs; saveCfg(); A.shutdown(); R.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
