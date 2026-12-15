// CONSTRUCTOR - a construction site sandbox. Build real structures out of real-size lumber, sheathing, drywall,
// block, brick, concrete and steel, nailed, screwed, glued, mortared or cast together; then take them apart with a
// sledgehammer, a saw, a torch, explosives, a bulldozer or a wrecking ball. Raw Win32 + Vulkan + waveOut, no libraries.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "sim.h"
#include "ui.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "CONSTRUCTOR", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings
struct Config { int volume, fullscreen, vsync, lines, outlines, dither; float sens; };
static Config cfg = { 80, 1, 1, 360, 1, 1, 1.0f };
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%sconstructor.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(fullscreen) I(vsync) I(lines) I(outlines) I(dither) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
#undef I
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.sens = clampf(cfg.sens, .2f, 3); if (cfg.lines != 270 && cfg.lines != 540) cfg.lines = 360; cfg.fullscreen &= 1; cfg.vsync &= 1; cfg.outlines &= 1; cfg.dither &= 1;
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "volume %d\nfullscreen %d\nvsync %d\nlines %d\noutlines %d\ndither %d\nsens %.2f\n", cfg.volume, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.outlines, cfg.dither, cfg.sens); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_mbUp[2], g_focus = true, g_captured, g_quit, g_resized; static float g_mx, g_my; static int g_wheel; static POINT g_cursor;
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
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; if (!(lp & (1 << 30))) g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; g_mbUp[0] = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; g_mbUp[1] = true; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; g_cursor = p; return 0; }
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
        if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) { static int lx = -1, ly; float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f; if (lx >= 0) { g_mx += (r.data.mouse.lLastX - lx) * sx; g_my += (r.data.mouse.lLastY - ly) * sy; } lx = r.data.mouse.lLastX; ly = r.data.mouse.lLastY; } else { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } } break; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static WINDOWPLACEMENT old = { sizeof(WINDOWPLACEMENT) }; static bool cur = false, have = false;
    if (on && !cur) have = GetWindowPlacement(g_wnd, &old) != 0; if (on == cur) return; cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); if (have) SetWindowPlacement(g_wnd, &old); SetWindowPos(g_wnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED); }
}

static Renderer g_r; static Audio g_au; static FrameDesc F;

// ------------------------------------------------------------------ formatting
static void fmtFrac(float in, char* b, int n) {
    int e = (int)floorf(in * 16 + 0.5f); int w = e / 16, f = e % 16, den = 16; while (f && f % 2 == 0) { f /= 2; den /= 2; }
    if (!f) snprintf(b, n, "%d\"", w); else if (!w) snprintf(b, n, "%d/%d\"", f, den); else snprintf(b, n, "%d-%d/%d\"", w, f, den);
}
static void fmtLen(float in, char* b, int n) {
    if (in < 24) { fmtFrac(in, b, n); return; }
    int ft = (int)floorf(in / 12 + 1e-4f); char r[32]; fmtFrac(in - ft * 12, r, sizeof r); snprintf(b, n, "%d'-%s", ft, r);
}

// ------------------------------------------------------------------ game state
enum { T_LUMBER, T_SHEET, T_MASONRY, T_CONCRETE, T_STEEL, T_SLEDGE, T_SAW, T_TORCH, T_BOMB, T_MACHINE, T_COUNT };
static const char* TOOL_SHORT[T_COUNT] = { "LUMBER", "SHEETS", "BLOCK", "CONCRETE", "STEEL", "SLEDGE", "SAW", "TORCH", "CHARGES", "MACHINES" };
static int g_tool = T_LUMBER; static int g_slotItem[5] = { IT_2X4, IT_OSB, IT_CMU, IT_SLAB, IT_W8 };
static float g_len[NITEMS]; static int g_axis[NITEMS], g_roll[NITEMS];
static int g_mode = FM_NAILS, g_gridI = 1; static const float GRIDS[4] = { 0.5f, 4, 8, 16 }; static bool g_rebar;
static const float CHARGE_KG[4] = { 0.1f, 0.5f, 2.0f, 10.0f }; static int g_chargeI = 1; static int g_machineKind = 0;
static bool g_paused, g_stress, g_slowmo; static int g_page, g_sel; static float g_time, g_shake, g_flash; static vec3 g_flashCol;
static char g_toast[160]; static float g_toastT;
static void toast(const char* fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(g_toast, sizeof g_toast, fmt, a); va_end(a); g_toastT = 3.0f; }

struct Player { vec3 p, v; float yaw, pitch; bool ground, fly; float stepT, swingT; } g_pl;
static vec3 g_eye, g_fw, g_rt, g_up;

struct UndoRec { int piece; u32 serial; }; static std::vector<UndoRec> g_undo;
struct Charge { int piece; u32 serial; vec3 lp, pos; float kg, fuse; bool lit; }; static std::vector<Charge> g_charges;
struct Machine { int kind; std::vector<int> pcs; std::vector<u32> ser; int ball; float slew, luff, rope; vec3 tip, tipPrev; };
static std::vector<Machine> g_mach; static int g_inMach = -1;

static void initItemState() { for (int i = 0; i < NITEMS; i++) { g_len[i] = ITEMS[i].L; g_axis[i] = ITEMS[i].axis; g_roll[i] = ITEMS[i].roll; } }
static vec3 itemH(int it) { const Item& I = ITEMS[it]; float L = I.lenMode ? g_len[it] : I.L; float w = I.lenMode == 2 ? g_len[it] : I.w; return V(L, w, I.t) * (INCH * 0.5f); }
static vec3 worldHalf(const mat3& Rm, vec3 h) { vec3 r; for (int i = 0; i < 3; i++) r[i] = fabsf(Rm.m[i][0]) * h.x + fabsf(Rm.m[i][1]) * h.y + fabsf(Rm.m[i][2]) * h.z; return r; }

// ------------------------------------------------------------------ putting pieces into the world
static void gridInsert(int pi) { const Piece& p = g_P[pi]; vec3 hh = aabbHalf(p); if (g_sgrid.head.empty()) g_sgrid.clear(); g_sgrid.insert(pi, p.pos - hh, p.pos + hh); }
static int placePiece(int item, vec3 h, vec3 pos, quat q, bool rebar, int mode, bool cured) {
    int pi = addPiece(item, ITEMS[item].mat, h, pos, q, rebar); if (cured) g_P[pi].wet = 0;
    gridInsert(pi); connectPiece(pi, mode); return pi;
}
// a box given by its world corners (meters): the longest side becomes the piece's length, the shortest its thickness
static int putBox(int item, vec3 mn, vec3 mx, int mode, bool rebar = false) {
    vec3 ex = mx - mn; int o[3] = { 0, 1, 2 }; for (int a = 0; a < 3; a++) for (int b = a + 1; b < 3; b++) if (ex[o[b]] > ex[o[a]] + 1e-4f) { int t = o[a]; o[a] = o[b]; o[b] = t; }
    vec3 e[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; vec3 c0 = e[o[0]], c1 = e[o[1]], c2 = e[o[2]]; if (dot(cross(c0, c1), c2) < 0) c2 = -c2;
    quat q = matq(M3(c0, c1, c2)); vec3 h = V(ex[o[0]], ex[o[1]], ex[o[2]]) * 0.5f;
    return placePiece(item, h, (mn + mx) * 0.5f, q, rebar, mode, true);
}
static vec3 g_org;   // inches -> meters around an origin, for the demo builders
static int putIn(int item, float x0, float y0, float z0, float x1, float y1, float z1, int mode, bool rebar = false) {
    return putBox(item, g_org + V(x0, y0, z0) * INCH, g_org + V(x1, y1, z1) * INCH, mode, rebar);
}
// a sheet over a rectangle with an optional hole: the sheet is cut around it
static void sheetRect(int item, int ax, float a0, float a1, float y0, float y1, float t0, float t1, int mode, bool hole = false, float h0 = 0, float h1 = 0, float hy0 = 0, float hy1 = 0) {
    auto put = [&](float u0, float u1, float v0, float v1) { if (u1 - u0 < 0.5f || v1 - v0 < 0.5f) return;
        if (ax == 0) putIn(item, u0, v0, t0, u1, v1, t1, mode); else putIn(item, t0, v0, u0, t1, v1, u1, mode); };
    if (!hole || h1 <= a0 || h0 >= a1) { put(a0, a1, y0, y1); return; }
    put(a0, h0, y0, y1); put(h1, a1, y0, y1); put(tmax(a0, h0), tmin(a1, h1), y0, hy0); put(tmax(a0, h0), tmin(a1, h1), hy1, y1);
}

// ------------------------------------------------------------------ the demo site
static void buildHouse(vec3 o) {   // a 16' x 12' stud-framed shed on a slab, sheathed in OSB, drywalled inside, flat 2x10 roof
    g_org = o;
    putIn(IT_SLAB, 0, 0, 0, 192, 4, 144, FM_NAILS);
    const float yb = 4, yp = 5.5f, ys = 98.125f, yt = 101.125f;
    // north and south walls run along x, full length
    for (int w = 0; w < 2; w++) { float z0 = w ? 140.5f : 0;
        putIn(IT_2X4, 0, yb, z0, 192, yp, z0 + 3.5f, FM_NAILS);
        for (int k = 0; k <= 12; k++) { float x = k == 12 ? 190.5f : k * 16.0f; if (w == 1 && (k == 5)) continue; putIn(IT_2X4, x, yp, z0, x + 1.5f, ys, z0 + 3.5f, FM_NAILS); }
        putIn(IT_2X4, 0, ys, z0, 192, ys + 1.5f, z0 + 3.5f, FM_NAILS); putIn(IT_2X4, 0, ys + 1.5f, z0, 192, yt, z0 + 3.5f, FM_NAILS); }
    // the window in the south wall: a header and sill between the studs at 64 and 96
    putIn(IT_2X6, 65.5f, 80, 140.5f, 96, 85.5f, 144, FM_NAILS); putIn(IT_2X4, 65.5f, 34.5f, 140.5f, 96, 36, 144, FM_NAILS);
    putIn(IT_2X4, 80.0f, 36, 140.5f, 81.5f, 80, 144, FM_NAILS);
    putIn(IT_GLASS, 65.5f, 36, 142.0f, 80.0f, 80, 142.25f, FM_GLUE); putIn(IT_GLASS, 81.5f, 36, 142.0f, 96, 80, 142.25f, FM_GLUE);
    // east and west walls between them
    for (int w = 0; w < 2; w++) { float x0 = w ? 188.5f : 0;
        putIn(IT_2X4, x0, yb, 3.5f, x0 + 3.5f, yp, 140.5f, FM_NAILS);
        for (int k = 0; ; k++) { float z = 3.5f + k * 16.0f; bool last = z + 1.5f >= 140.5f - 1.5f; if (last) z = 139.0f; putIn(IT_2X4, x0, yp, z, x0 + 3.5f, ys, z + 1.5f, FM_NAILS); if (last) break; }
        putIn(IT_2X4, x0, ys, 3.5f, x0 + 3.5f, ys + 1.5f, 140.5f, FM_NAILS); putIn(IT_2X4, x0, ys + 1.5f, 3.5f, x0 + 3.5f, yt, 140.5f, FM_NAILS); }
    // OSB outside, drywall inside, in 4' sheets
    for (int s = 0; s < 4; s++) { float a0 = -0.4375f + s * 48, a1 = s == 3 ? 192.4375f : a0 + 48;
        sheetRect(IT_OSB, 0, a0, a1, yp, yt, -0.4375f, 0, FM_NAILS); sheetRect(IT_OSB, 0, a0, a1, yp, yt, 144, 144.4375f, FM_NAILS, true, 65.5f, 96, 36, 80); }
    for (int s = 0; s < 3; s++) { float a0 = s * 48.0f, a1 = s == 2 ? 144.0f : a0 + 48; sheetRect(IT_OSB, 2, a0, a1, yp, yt, -0.4375f, 0, FM_NAILS); sheetRect(IT_OSB, 2, a0, a1, yp, yt, 192, 192.4375f, FM_NAILS); }
    for (int s = 0; s < 4; s++) { float a0 = 3.5f + s * 46.25f, a1 = a0 + 46.25f;
        sheetRect(IT_DRYWALL, 0, a0, a1, yp, ys, 3.5f, 4.0f, FM_SCREWS); sheetRect(IT_DRYWALL, 0, a0, a1, yp, ys, 140, 140.5f, FM_SCREWS, true, 65.5f, 96, 36, 80); }
    for (int s = 0; s < 3; s++) { float a0 = 4.0f + s * 45.33f, a1 = a0 + 45.33f; sheetRect(IT_DRYWALL, 2, a0, a1, yp, ys, 3.5f, 4.0f, FM_SCREWS); sheetRect(IT_DRYWALL, 2, a0, a1, yp, ys, 188, 188.5f, FM_SCREWS); }
    // roof: 2x10 joists at 16" across the 12' span, plywood on top
    for (int k = 0; k <= 12; k++) { float x = k == 12 ? 190.5f : k * 16.0f; putIn(IT_2X10, x, yt, 0, x + 1.5f, yt + 9.25f, 144, FM_NAILS); }
    for (int s = 0; s < 4; s++) { putIn(IT_PLY, s * 48.0f, yt + 9.25f, 0, s * 48.0f + 48, yt + 10.0f, 96, FM_NAILS); putIn(IT_PLY, s * 48.0f, yt + 9.25f, 96, s * 48.0f + 48, yt + 10.0f, 144, FM_NAILS); }
}
static void buildBlockWall(vec3 o) {   // 20' of 8" block, 8 courses high in running bond on a 24" footing
    g_org = o; putIn(IT_FOOTING, 0, 0, 0, 240, 12, 24, FM_NAILS);
    for (int c = 0; c < 8; c++) { float y = 12 + c * 8.0f; float x = 0;
        if (c & 1) { putIn(IT_HCMU, 0, y, 8, 8, y + 8, 16, FM_NAILS); x = 8; }
        while (x + 16 <= 240.01f) { putIn(IT_CMU, x, y, 8, x + 16, y + 8, 16, FM_NAILS); x += 16; }
        if (x < 239.9f) putIn(IT_HCMU, x, y, 8, x + 8, y + 8, 16, FM_NAILS); }
}
static void buildDeck(vec3 o) {   // 12' x 8' deck on four piers, 4' off the ground
    g_org = o; float px[2] = { 0, 132 }, pz[2] = { 0, 84 };
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { putIn(IT_PIER, px[i], 0, pz[j], px[i] + 12, 12, pz[j] + 12, FM_NAILS); putIn(IT_4X4, px[i] + 4.25f, 12, pz[j] + 4.25f, px[i] + 7.75f, 60, pz[j] + 7.75f, FM_NAILS); }
    for (int j = 0; j < 2; j++) putIn(IT_2X10, 0, 60, pz[j] + 5.25f, 144, 69.25f, pz[j] + 6.75f, FM_NAILS);
    for (int k = 0; k <= 9; k++) { float x = k == 9 ? 142.5f : k * 16.0f; putIn(IT_2X6, x, 69.25f, 0, x + 1.5f, 74.75f, 96, FM_NAILS); }
    for (int b = 0; b < 16; b++) { float z = b * 6.0f; putIn(IT_DECK, 0, 74.75f, z, 144, 75.75f, z + 5.5f, FM_SCREWS); }
}
static void buildPortal(vec3 o) {   // a reinforced concrete portal: two 12" columns and an 18" beam
    g_org = o; putIn(IT_COLUMN, 0, 0, 0, 12, 120, 12, FM_NAILS, true); putIn(IT_COLUMN, 180, 0, 0, 192, 120, 12, FM_NAILS, true);
    putIn(IT_BEAM, 0, 120, 0, 192, 138, 12, FM_NAILS, true);
}
static void buildSteel(vec3 o) {   // a small steel frame on a slab: HSS columns and W8 beams, with a pallet of block on top
    g_org = o; putIn(IT_SLAB, -12, 0, -12, 156, 4, 156, FM_NAILS);
    float c[2] = { 0, 140 };
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) putIn(IT_HSS, c[i], 4, c[j], c[i] + 4, 124, c[j] + 4, FM_NAILS);
    putIn(IT_W8, 0, 124, -0.625f, 144, 132, 4.625f, FM_NAILS); putIn(IT_W8, 0, 124, 139.375f, 144, 132, 144.625f, FM_NAILS);
    putIn(IT_W8, -0.625f, 132, 0, 4.625f, 140, 144, FM_NAILS); putIn(IT_W8, 139.375f, 132, 0, 144.625f, 140, 144, FM_NAILS);
    for (int k = 1; k < 3; k++) putIn(IT_W8, 48 * k - 2.625f, 132, 0, 48 * k + 2.625f, 140, 144, FM_NAILS);
    for (int r = 0; r < 2; r++) for (int k = 1; k < 3; k++) putIn(IT_CMU, 48 * k - 8.0f, 140 + r * 8, 64, 48 * k + 8.0f, 148 + r * 8, 72, FM_NONE);
}
static void resetPlayer() { g_pl.p = V(0, 0, 8); g_pl.v = V(0, 0, 0); g_pl.yaw = 0; g_pl.pitch = -0.08f; g_pl.fly = false; }
static void clearSite() { clearWorld(); g_undo.clear(); g_charges.clear(); g_mach.clear(); g_inMach = -1; g_simTime = 0; g_sgrid.clear(); }
static void buildDemo() {
    clearSite();
    buildHouse(V(-15, 0, -20)); buildBlockWall(V(-6.5f, 0, -18)); buildDeck(V(2, 0, -20)); buildPortal(V(9, 0, -17)); buildSteel(V(10, 0, -9));
    recomputeTopology(); LOG("demo site: %d pieces, %d joints", (int)g_P.size(), (int)g_J.size());
}

// ------------------------------------------------------------------ machines
static int machPiece(int kind, vec3 c, float ang, vec3 off, vec3 h, int look) {
    quat q = qaxis(V(0, 1, 0), ang); vec3 pos = c + qrot(q, off); int pi = addPiece(IT_MACHINE, MT_MACHINE, h, pos, q, false); g_P[pi].look = look; gridInsert(pi); (void)kind; return pi;
}
static void weldAll(const std::vector<int>& pcs) {
    for (size_t k = 1; k < pcs.size(); k++) { const Piece& A = g_P[pcs[0]]; const Piece& B = g_P[pcs[k]]; vec3 p = (A.pos + B.pos) * 0.5f, n = norm(B.pos - A.pos), t1, t2; basis(n, t1, t2); makeJoint(pcs[0], pcs[k], p, n, t1, t2, 0.5f, 0.5f, J_WELD); }
}
static bool spawnMachine(int kind, vec3 c, float yaw) {
    float ang = PI * 0.5f - yaw; Machine m; m.kind = kind; m.ball = -1; m.slew = yaw; m.luff = 0.85f; m.rope = 9; std::vector<int>& P = m.pcs;
    vec3 ext = kind == 0 ? V(3.2f, 3.3f, 3.2f) : V(3.0f, 2.0f, 3.0f); if (overlapsAny(c + V(0, ext.y * 0.5f + 0.05f, 0), V(ext.x, ext.y * 0.5f, ext.z))) return false;
    if (kind == 0) {   // bulldozer, nose along local +x
        P.push_back(machPiece(0, c, ang, V(-0.2f, 1.3f, 0), V(1.5f, 0.5f, 0.75f), 1));
        P.push_back(machPiece(0, c, ang, V(0, 0.42f, 1.05f), V(1.8f, 0.4f, 0.28f), 2)); P.push_back(machPiece(0, c, ang, V(0, 0.42f, -1.05f), V(1.8f, 0.4f, 0.28f), 2));
        P.push_back(machPiece(0, c, ang, V(-0.7f, 2.45f, 0), V(0.6f, 0.65f, 0.65f), 3)); P.push_back(machPiece(0, c, ang, V(-0.7f, 3.14f, 0), V(0.68f, 0.04f, 0.72f), 1));
        P.push_back(machPiece(0, c, ang, V(2.15f, 0.7f, 0), V(0.12f, 0.6f, 1.7f), 4));
        P.push_back(machPiece(0, c, ang, V(1.55f, 0.72f, 1.05f), V(0.5f, 0.1f, 0.1f), 1)); P.push_back(machPiece(0, c, ang, V(1.55f, 0.72f, -1.05f), V(0.5f, 0.1f, 0.1f), 1));
        P.push_back(machPiece(0, c, ang, V(0.8f, 2.2f, 0.4f), V(0.06f, 0.4f, 0.06f), 5));
    } else {   // crawler crane: the crawlers and deck are solid, the upper works ride along on top
        P.push_back(machPiece(1, c, ang, V(0, 1.2f, 0), V(1.8f, 0.3f, 1.5f), 1));
        P.push_back(machPiece(1, c, ang, V(0, 0.45f, 1.35f), V(2.3f, 0.45f, 0.45f), 2)); P.push_back(machPiece(1, c, ang, V(0, 0.45f, -1.35f), V(2.3f, 0.45f, 0.45f), 2));
        P.push_back(machPiece(1, c, ang, V(0, 1.75f, 0), V(1.2f, 0.25f, 1.2f), 4));
    }
    weldAll(P); for (int pi : P) m.ser.push_back(g_P[pi].serial);
    if (kind == 1) {   // the wrecking ball
        for (size_t i = 0; i < g_mach.size(); i++) if (g_mach[i].kind == 1) { toast("ONLY ONE CRANE ON SITE: THE OLD ONE WAS REMOVED"); for (int pi : g_mach[i].pcs) if (g_P[pi].alive) killPiece(pi); if (g_mach[i].ball >= 0) freeBody(g_mach[i].ball); g_mach.erase(g_mach.begin() + i); if (g_inMach == (int)i) g_inMach = -1; else if (g_inMach > (int)i) g_inMach--; break; }
        int bi = allocBody(); Body& b = g_B[bi]; float r = 0.45f; b.sphere = true; b.machine = true; b.radius = r; b.m = 7850 * 4.0f / 3.0f * PI * r * r * r; b.invM = 1 / b.m;
        float I = 0.4f * b.m * r * r; b.Il = M3(V(I, 0, 0), V(0, I, 0), V(0, 0, I)); b.invIl = minv(b.Il);
        vec3 piv = c + V(0, 3.0f, 0); m.tip = piv + dirFrom(m.slew, m.luff) * 20.0f; m.tipPrev = m.tip; b.x = m.tip - V(0, m.rope, 0); if (b.x.y < r + 0.05f) { m.rope = m.tip.y - r - 0.3f; b.x.y = r + 0.3f; }
        b.v = b.w = V(0, 0, 0); updateBodyPieces(b); m.ball = bi; g_rope.on = true; g_rope.body = bi; g_rope.tip = m.tip; g_rope.tipV = V(0, 0, 0); g_rope.len = m.rope;
    }
    g_mach.push_back(m); g_topoDirty = true; return true;
}
static bool machAlive(const Machine& m) { for (size_t k = 0; k < m.pcs.size(); k++) { const Piece& p = g_P[m.pcs[k]]; if (!p.alive || p.serial != m.ser[k]) return false; } return true; }
static int machOfPiece(int pi) { for (size_t i = 0; i < g_mach.size(); i++) for (int q : g_mach[i].pcs) if (q == pi) return (int)i; return -1; }
static void removeMachine(int i) { Machine& m = g_mach[i]; for (size_t k = 0; k < m.pcs.size(); k++) if (g_P[m.pcs[k]].alive && g_P[m.pcs[k]].serial == m.ser[k]) killPiece(m.pcs[k]); if (m.ball >= 0) { freeBody(m.ball); if (g_rope.body == m.ball) g_rope.on = false; }
    if (g_inMach == i) g_inMach = -1; else if (g_inMach > i) g_inMach--; g_mach.erase(g_mach.begin() + i); g_drive.on = false; }

// ------------------------------------------------------------------ particles
enum { PK_DUST, PK_SMOKE, PK_FIRE, PK_SPARK, PK_CHIP, PK_SPRAY, PK_FLASH };
struct Part { vec3 p, v, col; float t, life, size, seed; int kind; };
static std::vector<Part> g_parts;
static void spawn(int kind, vec3 p, vec3 v, float life, float size, vec3 col) { if (g_parts.size() >= 8000) return; Part q; q.p = p; q.v = v; q.col = col; q.t = 0; q.life = life; q.size = size; q.seed = rnd(); q.kind = kind; g_parts.push_back(q); }
static vec3 dustCol(int m) { if (m == MT_DRYWALL) return V(.92f, .91f, .88f); if (m == MT_BRICK) return V(.6f, .35f, .27f); if (isWoodish(m)) return V(.75f, .62f, .45f); if (m == MT_CONCRETE || m == MT_CMU) return V(.7f, .69f, .66f); return V(.6f, .6f, .6f); }
static void dustBurst(vec3 p, int m, int n, float sp, float size) { vec3 c = dustCol(m); for (int i = 0; i < n; i++) spawn(PK_DUST, p + rndDir() * 0.1f, rndDir() * sp * rnd(0.3f, 1) + V(0, 0.3f, 0), rnd(1.5f, 3.5f), size * rnd(0.6f, 1.2f), c * rnd(0.85f, 1.05f)); }
static void chipBurst(vec3 p, int m, int n, float sp) { vec3 c = m >= 0 && m < MT_COUNT ? MATS[m].col : V(.5f, .5f, .5f); for (int i = 0; i < n; i++) spawn(PK_CHIP, p, rndDir() * sp * rnd(0.3f, 1) + V(0, sp * 0.4f, 0), rnd(1.5f, 3.0f), rnd(0.012f, 0.035f) * (m == MT_GLASS ? 0.7f : 1.0f), c * rnd(0.8f, 1.1f)); }
static void sparkBurst(vec3 p, vec3 dir, int n, float sp) { for (int i = 0; i < n; i++) spawn(PK_SPARK, p, norm(dir + rndDir() * 0.7f) * sp * rnd(0.4f, 1.2f), rnd(0.3f, 0.9f), 0.015f, V(1.0f, 0.75f, 0.35f)); }
static void updateParts(float dt) {
    for (size_t i = 0; i < g_parts.size();) { Part& q = g_parts[i]; q.t += dt; if (q.t >= q.life) { q = g_parts.back(); g_parts.pop_back(); continue; }
        switch (q.kind) {
        case PK_DUST: q.v *= expf(-2.2f * dt); q.v.y += 0.12f * dt; q.size += dt * 0.35f; break;
        case PK_SMOKE: q.v *= expf(-0.8f * dt); q.v.y += 0.9f * dt; q.v.x += 0.25f * dt; q.size += dt * 0.5f; break;
        case PK_FIRE: q.v.y += 2.5f * dt; q.v *= expf(-1.5f * dt); q.size *= expf(-0.9f * dt); break;
        case PK_SPARK: q.v += GRAV * dt; if (q.p.y < 0.01f && q.v.y < 0) { q.v.y *= -0.3f; q.v.x *= 0.6f; q.v.z *= 0.6f; } break;
        case PK_CHIP: q.v += GRAV * dt; if (q.p.y < q.size && q.v.y < 0) { q.p.y = q.size; q.v.y *= -0.25f; q.v.x *= 0.5f; q.v.z *= 0.5f; } break;
        case PK_SPRAY: q.v *= expf(-2.5f * dt); q.v.y -= 1.5f * dt; q.size += dt * 0.6f; break;
        case PK_FLASH: q.size += dt * 30; break; }
        q.p += q.v * dt; i++; }
}

// ------------------------------------------------------------------ sounds and effects for what the simulation reports
static int g_sndBudget;
static void play(int id, vec3 p, float gain, float rate = 1) { if (g_sndBudget <= 0) return; g_sndBudget--; g_au.at(id, p - g_eye, g_rt, gain, rate * rnd(0.93f, 1.07f)); }
static int hitSound(int m) { if (m < 0) return S_THUD; if (isWoodish(m) && m != MT_DRYWALL) return S_HIT_WOOD; if (m == MT_DRYWALL) return S_HIT_DRYWALL; if (MATS[m].masonry || m == MT_CONCRETE) return S_HIT_MASON; if (m == MT_GLASS) return S_GLASS; return S_HIT_METAL; }
static void onEvent(const SimEvent& e) {
    switch (e.type) {
    case EV_IMPACT: { float g = clampf(log10f(e.mag + 1) * 0.28f - 0.25f, 0.05f, 1.2f); int s = hitSound(e.a); if (e.mag > 4000 && e.a != MT_GLASS) play(S_HIT_BIG, e.p, g * 0.8f); play(s, e.p, g * (s == S_GLASS ? 0.4f : 1.0f)); if (e.mag > 600 && e.a >= 0 && e.a != MT_MACHINE) dustBurst(e.p, e.a, 3, 0.8f, 0.15f); break; }
    case EV_JOINT: { int t = e.a; if (t == J_NAILS || t == J_SCREWS || t == J_ANCHOR || t == J_BOLT) play(t == J_BOLT ? S_HIT_METAL : S_POP, e.p, 0.5f, t == J_BOLT ? 0.6f : 1.0f); else if (t == J_MORTAR || t == J_CONCRETE || t == J_GROUNDCAST) { play(S_CCRACK, e.p, 0.6f, 1.3f); dustBurst(e.p, e.b, 4, 0.6f, 0.12f); } else if (t == J_GLUE) play(S_CRACK, e.p, 0.5f, 1.3f); break; }
    case EV_SNAP: { int m = e.a; if (isWoodish(m) && m != MT_DRYWALL) play(S_CRACK, e.p, 1.0f); else if (m == MT_DRYWALL) play(S_HIT_DRYWALL, e.p, 0.9f, 0.8f); else if (isSteel(m)) play(S_HIT_METAL, e.p, 0.9f, 0.5f); else if (m == MT_GLASS) play(S_GLASS, e.p, 0.8f); else play(S_CCRACK, e.p, 1.0f);
        chipBurst(e.p, m, 10, 2.5f); if (m != MT_GLASS && !isSteel(m)) dustBurst(e.p, m, 6, 0.9f, 0.2f); break; }
    case EV_CREAK: { if (isWoodish(e.a)) play(S_CREAK, e.p, 0.45f, rnd(0.8f, 1.2f)); else if (isSteel(e.a)) play(S_CREAK, e.p, 0.4f, 0.5f); else { play(S_RATTLE, e.p, 0.3f, 0.7f); dustBurst(e.p, e.a, 2, 0.2f, 0.08f); } break; }
    case EV_SHATTER: { int m = e.a; if (m == MT_GLASS) play(S_GLASS, e.p, 1.0f); else if (isWoodish(m) && m != MT_DRYWALL) play(S_CRACK, e.p, 0.9f, 0.9f); else play(S_CRUMBLE, e.p, 0.9f);
        chipBurst(e.p, m, m == MT_GLASS ? 25 : 14, 3.0f); if (m != MT_GLASS) dustBurst(e.p, m, 10, 1.2f, 0.3f); break; }
    case EV_IGNITE: play(S_IGNITE, e.p, 0.6f); break;
    case EV_BURNOUT: play(S_RATTLE, e.p, 0.4f, 0.8f); for (int i = 0; i < 8; i++) spawn(PK_SMOKE, e.p + rndDir() * 0.2f, V(0, 0.5f, 0) + rndDir() * 0.3f, rnd(3, 6), 0.4f, V(.2f, .2f, .2f)); sparkBurst(e.p, V(0, 1, 0), 12, 2.0f); break;
    case EV_CRUMBLE: { int m = e.a; if (m == MT_GLASS) { chipBurst(e.p, m, 8, 1.5f); } else { dustBurst(e.p, m, 3, 0.6f, 0.12f); chipBurst(e.p, m, 4, 1.5f); } break; }
    }
}

// ------------------------------------------------------------------ geometry
static std::vector<Vtx>* g_dv;
static inline i8 sn(float x) { return (i8)clampf(x * 127.0f, -127, 127); }
static inline u8 cb(float x) { return (u8)clampf(x * 255.0f + 0.5f, 0, 255); }
static void quadV(const vec3* w, vec3 n, vec3 col, int m, u8 a, const vec3* l, int face, vec3 h, float seed) {
    static const int ix[6] = { 0, 1, 2, 0, 2, 3 };
    for (int k = 0; k < 6; k++) { int i = ix[k]; Vtx v; v.x = w[i].x; v.y = w[i].y; v.z = w[i].z; v.nx = sn(n.x); v.ny = sn(n.y); v.nz = sn(n.z); v.a = a; v.r = cb(col.x); v.g = cb(col.y); v.b = cb(col.z); v.m = (u8)m;
        v.lx = l[i].x; v.ly = l[i].y; v.lz = l[i].z; v.face = (float)face; v.hx = h.x; v.hy = h.y; v.hz = h.z; v.seed = seed; g_dv->push_back(v); }
}
static void emitBox(vec3 c, const mat3& Rm, vec3 h, vec3 col, int m, u8 a, float seed) {
    for (int k = 0; k < 3; k++) for (int s = -1; s <= 1; s += 2) {
        int i = (k + 1) % 3, j = (k + 2) % 3; vec3 l[4], w[4]; float si[4] = { -1, 1, 1, -1 }, sj[4] = { -1, -1, 1, 1 };
        for (int q = 0; q < 4; q++) { vec3 L = V(0, 0, 0); L[k] = s * h[k]; L[i] = si[q] * h[i]; L[j] = sj[q] * h[j]; l[q] = L; w[q] = c + Rm * L; }
        vec3 nl = V(0, 0, 0); nl[k] = (float)s; quadV(w, Rm * nl, col, m, a, l, k, h, seed); }
}
static void emitBill(vec3 p, float size, vec3 col, int m, u8 a, float seed) {
    vec3 w[4], l[4]; float sx[4] = { -1, 1, 1, -1 }, sy[4] = { -1, -1, 1, 1 };
    for (int q = 0; q < 4; q++) { w[q] = p + g_rt * (sx[q] * size) + g_up * (sy[q] * size); l[q] = V(sx[q], sy[q], 0); }
    quadV(w, -g_fw, col, m, a, l, 9, V(size, size, size), seed);
}
static void emitBeam(vec3 a, vec3 b, float r, vec3 col, int m) {   // a square rod from a to b
    vec3 d = b - a; float L = len(d); if (L < 1e-4f) return; vec3 x = d / L, y, z; basis(x, y, z); mat3 Rm = M3(x, y, z); emitBox((a + b) * 0.5f, Rm, V(L * 0.5f, r, r), col, m, 0, 0.3f);
}
static void emitSphere(vec3 c, float r, vec3 col, int m) {
    const int NA = 14, NB = 8; for (int i = 0; i < NB; i++) for (int j = 0; j < NA; j++) {
        float t0 = PI * i / NB, t1 = PI * (i + 1) / NB, p0 = 2 * PI * j / NA, p1 = 2 * PI * (j + 1) / NA;
        auto P = [&](float t, float p) { return V(sinf(t) * cosf(p), cosf(t), sinf(t) * sinf(p)); };
        vec3 n[4] = { P(t0, p0), P(t1, p0), P(t1, p1), P(t0, p1) }, w[4], l[4]; for (int q = 0; q < 4; q++) { w[q] = c + n[q] * r; l[q] = n[q] * r; }
        quadV(w, norm(n[0] + n[1] + n[2] + n[3]), col, m, 0, l, 0, V(r, r, r), 0.5f); }
}
static void emitGround() {
    vec3 h = V(400, 0.01f, 400);
    auto q = [&](float x0, float z0, float x1, float z1, vec3 col, int m) { vec3 w[4] = { V(x0, 0, z0), V(x1, 0, z0), V(x1, 0, z1), V(x0, 0, z1) }; vec3 l[4]; for (int k = 0; k < 4; k++) l[k] = V(w[k].x, w[k].z, 0); quadV(w, V(0, 1, 0), col, m, 0, l, 2, h, 0.1f); };
    const float P = 45, G = 700; vec3 dirt = V(.52f, .42f, .31f), grass = V(.33f, .47f, .2f);
    q(-P, -P, P, P, dirt, 1); q(-G, -G, G, -P, grass, 14); q(-G, P, G, G, grass, 14); q(-G, -P, -P, P, grass, 14); q(P, -P, G, P, grass, 14);
    // trees around the lot
    for (int i = 0; i < 46; i++) { float a = i * 2.399f, r = 52 + hashf(i, 1, 5) * 60; vec3 b = V(cosf(a) * r, 0, sinf(a) * r); float ht = 5 + hashf(i, 2, 5) * 6, tr = 0.18f + hashf(i, 3, 5) * 0.12f;
        emitBox(b + V(0, ht * 0.35f, 0), mident(), V(tr, ht * 0.35f, tr), V(.36f, .27f, .19f), 21, 0, 0.2f);
        for (int k = 0; k < 3; k++) { float s = (1.8f + hashf(i, 4, 5) * 1.4f) * (1 - k * 0.25f); quat qq = qaxis(V(0, 1, 0), hashf(i, 10 + k, 5) * 3); emitBox(b + V(0, ht * 0.62f + k * s * 0.8f, 0), qmat(qq), V(s, s * 0.75f, s), V(.24f, .42f, .17f) * (0.85f + 0.3f * hashf(i, 20 + k, 5)), 20, 0, 0.1f * k); } }
    // a site trailer and a pile of gravel for scale
    emitBox(V(-30, 1.4f, 14), mident(), V(5, 1.2f, 1.25f), V(.85f, .85f, .8f), 13, 0, 0.4f); emitBox(V(-30, 0.15f, 14), mident(), V(4.6f, 0.15f, 1.1f), V(.2f, .2f, .2f), 18, 0, 0.4f);
}

static vec3 utilCol(float u) { if (u < 0.5f) return mix(V(.2f, .55f, 1.0f), V(.3f, .9f, .35f), u * 2); if (u < 0.85f) return mix(V(.3f, .9f, .35f), V(1.0f, .85f, .15f), (u - 0.5f) / 0.35f); return mix(V(1.0f, .85f, .15f), V(1.0f, .15f, .1f), clampf((u - 0.85f) / 0.3f, 0, 1)); }
static void emitPieces() {
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive) continue;
        vec3 hh = aabbHalf(p); vec3 d = p.pos - g_eye; float rr = len(hh); if (dot(d, g_fw) < -rr) continue; if (len2(d) > 300 * 300) continue;
        float seed = (p.seed % 997) / 1000.0f;
        if (p.item == IT_MACHINE) { int m = 13; vec3 col = V(.95f, .68f, .1f); u8 a = 0;
            if (p.look == 2) { m = 18; col = V(.16f, .16f, .17f); } else if (p.look == 3) { m = 9; col = V(.25f, .32f, .36f); a = 170; } else if (p.look == 4) { m = 8; col = V(.3f, .3f, .32f); } else if (p.look == 5) { m = 16; col = V(.08f, .08f, .08f); }
            emitBox(p.pos, p.R, p.h, col, m, a, seed); continue; }
        const MatInfo& M = MATS[p.mat]; int m = M.shader; vec3 col = M.col; u8 a = 0;
        float v = (p.seed >> 10 & 255) / 255.0f; col = col * (0.92f + 0.14f * v);
        if (p.mat == MT_GLASS) a = 95;
        if (p.mat == MT_CONCRETE && p.wet > 0) a = cb(p.wet / WET_TIME);
        if (isSteel(p.mat) && p.temp > 420) a = cb(clampf((p.temp - 420) / 600, 0, 1));
        if (M.flammable && p.mat != MT_DRYWALL) { if (p.burning) a = cb(0.45f + 0.55f * p.charr); col = mix(col, V(.09f, .07f, .06f), clampf(p.charr * 1.3f, 0, 0.92f)); }
        if (p.mat == MT_DRYWALL && p.charr > 0) col = mix(col, V(.35f, .32f, .28f), p.charr);
        if (g_stress) { m = 16; col = utilCol(p.util); a = 0; if (p.body >= 0) col = V(.45f, .45f, .47f); }
        emitBox(p.pos, p.R, p.h, col, m, a, seed); }
    for (size_t i = 0; i < g_B.size(); i++) { const Body& b = g_B[i]; if (b.alive && b.sphere) emitSphere(b.x, b.radius, V(.25f, .25f, .27f), 8); }
}
static void emitParts() {
    for (const Part& q : g_parts) { float f = q.t / q.life; vec3 d = q.p - g_eye; if (dot(d, g_fw) < -1) continue;
        switch (q.kind) {
        case PK_DUST: emitBill(q.p, q.size, q.col, 12, cb(0.55f * (1 - f) * (1 - f)), q.seed); break;
        case PK_SMOKE: emitBill(q.p, q.size, q.col, 12, cb(0.6f * (1 - f) * smooth(0, 0.1f, f)), q.seed); break;
        case PK_FIRE: emitBill(q.p, q.size, mix(V(1.0f, .85f, .4f), V(1.0f, .25f, .05f), f), 11, 0, q.seed); break;
        case PK_SPARK: emitBill(q.p, q.size, V(1.0f, .7f, .3f) * (1.2f - f), 11, 0, q.seed); break;
        case PK_SPRAY: emitBill(q.p, q.size, V(.95f, .96f, 1.0f), 12, cb(0.5f * (1 - f)), q.seed); break;
        case PK_FLASH: emitBill(q.p, q.size, V(1.0f, .9f, .6f) * (1 - f), 11, 0, q.seed); break;
        case PK_CHIP: { quat r = qaxis(V(q.seed, 1, 0.3f), q.t * 9 * (1 - tmin(1.0f, q.p.y < q.size * 1.5f ? 1.0f : 0.0f)) + q.seed * 6); emitBox(q.p, qmat(r), V(q.size, q.size * 0.7f, q.size * 0.4f), q.col, 16, 0, q.seed); break; }
        } }
}

// ------------------------------------------------------------------ player
static void pushSphere(vec3& c, float r, vec3& vel, bool& ground) {
    vec3 mn = c - V(r, r, r), mx = c + V(r, r, r); u32 st = newStamp();
    auto f = [&](int qi) { if (qi >= (int)g_P.size() || g_stamp[qi] == st) return; g_stamp[qi] = st; const Piece& q = g_P[qi]; if (!q.alive) return;
        vec3 l = mtmul(q.R, c - q.pos); vec3 cl = V(clampf(l.x, -q.h.x, q.h.x), clampf(l.y, -q.h.y, q.h.y), clampf(l.z, -q.h.z, q.h.z)); vec3 d = l - cl; float dist = len(d); vec3 nl; float depth;
        if (dist > 1e-5f) { if (dist >= r) return; nl = d / dist; depth = r - dist; } else { int k = 0; float m = 1e9f; for (int a = 0; a < 3; a++) { float g = q.h[a] - fabsf(l[a]); if (g < m) { m = g; k = a; } } nl = V(0, 0, 0); nl[k] = l[k] > 0 ? 1.0f : -1.0f; depth = r + m; }
        vec3 nw = q.R * nl; c += nw * depth; float vn = dot(vel, nw); if (vn < 0) vel -= nw * vn; if (nw.y > 0.6f) ground = true; };
    g_sgrid.query(mn, mx, f); g_dgrid.query(mn, mx, f);
}
static void updatePlayer(float dt) {
    Player& P = g_pl; vec3 fw = V(sinf(P.yaw), 0, -cosf(P.yaw)), rt = V(cosf(P.yaw), 0, sinf(P.yaw)); vec3 wish = V(0, 0, 0);
    if (g_key['W']) wish += fw; if (g_key['S']) wish -= fw; if (g_key['D']) wish += rt; if (g_key['A']) wish -= rt; if (len2(wish) > 0) wish = norm(wish);
    float sp = g_key[VK_SHIFT] ? 7.5f : 4.3f;
    if (P.fly) { vec3 v = wish * (sp * 2.2f); if (g_key[VK_SPACE]) v.y += sp * 1.5f; if (g_key[VK_CONTROL]) v.y -= sp * 1.5f; P.v = v; P.p += P.v * dt; if (P.p.y < 0) P.p.y = 0; }
    else {
        float acc = P.ground ? 40.0f : 8.0f; vec3 hv = V(P.v.x, 0, P.v.z), want = wish * sp; vec3 dv = want - hv; float dl = len(dv), mx = acc * dt; if (dl > mx) dv = dv * (mx / dl); P.v.x += dv.x; P.v.z += dv.z;
        if (P.ground && g_hit[VK_SPACE]) { P.v.y = 4.6f; P.ground = false; }
        P.v.y -= 17.0f * dt; P.p += P.v * dt;
        if (P.ground && len(hv) > 1.0f) { P.stepT -= dt * len(hv); if (P.stepT < 0) { P.stepT = 1.6f; g_au.ui(S_STEP, 0.12f, rnd(0.9f, 1.1f)); } }
    }
    bool gr = false; for (int it = 0; it < 3; it++) { float ys[3] = { 0.3f, 0.9f, 1.45f }; for (int s = 0; s < 3; s++) { vec3 c = P.p + V(0, ys[s], 0); bool g2 = false; pushSphere(c, 0.3f, P.v, g2); if (s == 0 && g2) gr = true; P.p = c - V(0, ys[s], 0); } }
    if (P.p.y <= 0) { P.p.y = 0; if (P.v.y < 0) P.v.y = 0; gr = true; } P.ground = gr && !P.fly;
    P.p.x = clampf(P.p.x, -300, 300); P.p.z = clampf(P.p.z, -300, 300);
}

// ------------------------------------------------------------------ the ghost (where the next piece goes)
struct Ghost { bool show, ok; vec3 c, hw, h; quat q; mat3 Rm; int item; const char* why; } g_gh;
static int g_aim = -1; static float g_aimT; static vec3 g_aimN, g_aimP;
static void computeGhost() {
    g_gh.show = false; int it = g_slotItem[g_tool]; g_gh.item = it; float tg = g_fw.y < -1e-4f ? -g_eye.y / g_fw.y : 1e9f;
    vec3 p, nn, ref = V(0, 0, 0);
    if (g_aim >= 0 && g_aimT < tg && g_aimT < 9) { p = g_aimP; nn = g_aimN; const Piece& P = g_P[g_aim]; ref = P.pos - aabbHalf(P); } else if (tg < 9) { p = g_eye + g_fw * tg; nn = V(0, 1, 0); } else return;
    int k = 0; for (int a = 1; a < 3; a++) if (fabsf(nn[a]) > fabsf(nn[k])) k = a; float s = nn[k] > 0 ? 1.0f : -1.0f;
    quat q = orientQ(g_axis[it], g_roll[it]); mat3 Rm = qmat(q); vec3 h = itemH(it); vec3 hw = worldHalf(Rm, h); float g = (g_key[VK_SHIFT] ? 0.5f : GRIDS[g_gridI]) * INCH;
    vec3 c; for (int a = 0; a < 3; a++) { if (a == k) c[a] = p[a] + s * hw[a]; else { float mn = ref[a] + floorf((p[a] - hw[a] - ref[a]) / g + 0.5f) * g; c[a] = mn + hw[a]; } }
    if (c.y - hw.y < 0) c.y = hw.y;
    g_gh.show = true; g_gh.c = c; g_gh.hw = hw; g_gh.h = h; g_gh.q = q; g_gh.Rm = Rm; g_gh.ok = true; g_gh.why = "";
    vec3 pm = g_pl.p - V(0.3f, 0, 0.3f), px = g_pl.p + V(0.3f, 1.8f, 0.3f);
    if (overlapsAny(c, hw)) { g_gh.ok = false; g_gh.why = "BLOCKED"; }
    else if (c.x + hw.x > pm.x && c.x - hw.x < px.x && c.y + hw.y > pm.y && c.y - hw.y < px.y && c.z + hw.z > pm.z && c.z - hw.z < px.z && !g_pl.fly) { g_gh.ok = false; g_gh.why = "YOU ARE STANDING THERE"; }
    else if (fabsf(c.x) > 44 || fabsf(c.z) > 44) { g_gh.ok = false; g_gh.why = "OFF THE LOT"; }
    else if ((int)g_P.size() - (int)g_freeP.size() > 8500) { g_gh.ok = false; g_gh.why = "SITE IS FULL"; }
}
static void placeSound(int it, vec3 p) {
    int m = ITEMS[it].mat;
    if (m == MT_CONCRETE) { play(S_POUR, p, 0.8f); return; } if (isSteel(m)) { play(S_PLACE_STEEL, p, 0.6f); return; } if (MATS[m].masonry) { play(S_PLACE_BLOCK, p, 0.7f); return; }
    if (m == MT_GLASS) { play(S_PLACE_SHEET, p, 0.5f, 1.4f); return; }
    play(ITEMS[it].slot == SLOT_SHEET ? S_PLACE_SHEET : S_PLACE_WOOD, p, 0.6f);
    if (g_mode == FM_NAILS) { play(S_NAIL, p, 0.7f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.6f, 1.05f, 0.16f); } else if (g_mode == FM_SCREWS) play(S_SCREW, p, 0.6f);
}

// ------------------------------------------------------------------ tools
static int g_sawP = -1; static u32 g_sawSer; static float g_sawProg, g_sawNeed, g_sawAt; static int g_sawAxis;
static float cutRate(int m) { if (m == MT_DRYWALL) return 0.06f; if (isWoodish(m)) return 0.02f; if (MATS[m].masonry) return 0.006f; if (m == MT_CONCRETE) return 0.0035f; if (isSteel(m)) return 0.01f; return 1.0f; }
static void sledge() {
    if (g_aim < 0 || g_aimT > 2.6f) { play(S_SWING, g_eye + g_fw, 0.5f); return; }
    Piece& p = g_P[g_aim]; if (p.item == IT_MACHINE) { play(S_HIT_METAL, g_aimP, 0.8f); return; }
    const float J = 60.0f, Fpk = J / 0.005f;   // a 10 lb head at about 13 m/s: 60 N s over ~5 ms
    vec3 dir = g_fw; vec3 F = dir * Fpk;
    if (p.body < 0) { p.Fh += F; p.Th += cross(g_aimP - p.pos, F); p.kick = dir * tmin(8.0f, J / tmax(p.mass, 0.5f)); p.kickT = 0.25f; g_urgent = true; }
    else { Body& b = g_B[p.body]; wakeBody(p.body); b.v += dir * (J * b.invM); b.w += b.invIw * cross(g_aimP - b.x, dir * J); }
    float imp = MATS[p.mat].impact; if (Fpk > imp) p.hp -= tmin(p.hpMax, 25.0f) * 0.35f * tmin(3.0f, Fpk / imp - 1);
    play(hitSound(p.mat), g_aimP, 1.0f, 0.9f); chipBurst(g_aimP, p.mat, 5, 2.0f); if (!isSteel(p.mat)) dustBurst(g_aimP, p.mat, 3, 0.6f, 0.1f); else sparkBurst(g_aimP, g_aimN, 6, 3.0f);
    g_shake = tmax(g_shake, 0.15f);
}
static void detonate(Charge& c) {
    blast(c.pos, c.kg); float W3 = cbrtf(c.kg); g_shake = tmax(g_shake, clampf(2.5f * W3 / (1 + len(c.pos - g_eye) * 0.15f), 0, 2.5f)); g_flash = tmax(g_flash, clampf(1.5f * W3 / (1 + len(c.pos - g_eye) * 0.2f), 0, 0.9f)); g_flashCol = V(1, .9f, .7f);
    g_au.at(S_BOOM, c.pos - g_eye, g_rt, clampf(0.6f + 0.4f * W3, 0.5f, 2.0f), 1.15f - 0.08f * tmin(W3, 2.5f));
    spawn(PK_FLASH, c.pos, V(0, 0, 0), 0.12f, 0.6f * W3, V(1, 1, 1)); int n = (int)(25 * tmin(W3, 2.5f));
    for (int i = 0; i < n; i++) { spawn(PK_FIRE, c.pos + rndDir() * 0.3f * W3, rndDir() * 6 * W3, rnd(0.2f, 0.5f), 0.5f * W3, V(1, 1, 1)); spawn(PK_SMOKE, c.pos + rndDir() * 0.5f * W3, rndDir() * 3 * W3 + V(0, 1.5f, 0), rnd(3, 7), 0.6f * W3, V(.22f, .21f, .2f)); spawn(PK_DUST, V(c.pos.x, 0.2f, c.pos.z) + rndDir() * W3, rndDir() * 5 * W3, rnd(2, 5), 0.6f * W3, V(.55f, .47f, .37f)); }
    sparkBurst(c.pos, V(0, 1, 0), 40, 10 * W3);
}
static vec3 saved_fwYaw() { return V(sinf(g_pl.yaw), 0, -cosf(g_pl.yaw)); }
static void useTools(float dt) {
    g_au.sawK = 0; g_au.torchK = 0; g_au.sprayK = 0;
    if (g_tool <= T_STEEL) {
        computeGhost();
        if (g_hit['R']) { int it = g_slotItem[g_tool]; g_axis[it] = (g_axis[it] + 1) % 3; g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['T']) { int it = g_slotItem[g_tool]; g_roll[it] ^= 1; g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['Z'] || g_hit['X']) { int it = g_slotItem[g_tool]; const Item& I = ITEMS[it]; if (I.lenMode) { g_len[it] = clampf(g_len[it] + (g_hit['X'] ? I.lstep : -I.lstep), I.lmin, I.lmax); g_au.ui(S_CLICK, 0.3f); } }
        if (g_wheel) { int slot = ITEMS[g_slotItem[g_tool]].slot; std::vector<int> list; for (int i = 0; i < NITEMS; i++) if (ITEMS[i].slot == slot) list.push_back(i); int at = 0; for (size_t k = 0; k < list.size(); k++) if (list[k] == g_slotItem[g_tool]) at = (int)k; at = ((at - g_wheel) % (int)list.size() + (int)list.size()) % (int)list.size(); g_slotItem[g_tool] = list[at]; g_au.ui(S_UI, 0.25f); }
        if (g_mbHit[0] && g_gh.show) { if (g_gh.ok) { int it = g_gh.item; int pi = placePiece(it, g_gh.h, g_gh.c, g_gh.q, g_rebar, g_mode, false); UndoRec u = { pi, g_P[pi].serial }; g_undo.push_back(u); if (g_undo.size() > 400) g_undo.erase(g_undo.begin()); placeSound(it, g_gh.c); if (ITEMS[it].mat == MT_CONCRETE) dustBurst(g_gh.c, MT_CONCRETE, 3, 0.3f, 0.1f); } else { g_au.ui(S_ERR, 0.3f); toast("CAN'T PLACE: %s", g_gh.why); } }
        if (g_mbHit[1] && g_aim >= 0 && g_aimT < 9 && g_P[g_aim].item != IT_MACHINE) { Piece& p = g_P[g_aim]; play(S_PLACE_WOOD, p.pos, 0.4f, 1.3f); killPiece(g_aim); g_aim = -1; }
    } else if (g_tool == T_SLEDGE) {
        g_pl.swingT -= dt; if (g_mb[0] && g_pl.swingT <= 0) { g_pl.swingT = 0.55f; sledge(); }
    } else if (g_tool == T_SAW) {
        if (g_mb[0] && g_aim >= 0 && g_aimT < 3.0f && g_P[g_aim].item != IT_MACHINE) {
            Piece& p = g_P[g_aim];
            if (g_aim != g_sawP || p.serial != g_sawSer) { g_sawP = g_aim; g_sawSer = p.serial; g_sawProg = 0;
                int ax = 0; for (int k = 1; k < 3; k++) if (p.h[k] > p.h[ax]) ax = k; int ax2 = -1; for (int k = 0; k < 3; k++) if (k != ax && p.h[k] > 0.4f * p.h[ax] && p.h[k] > 0.1f) ax2 = k;
                if (ax2 >= 0 && fabsf(dot(mcol(p.R, ax2), g_rt)) > fabsf(dot(mcol(p.R, ax), g_rt))) ax = ax2; g_sawAxis = ax;
                vec3 l = mtmul(p.R, g_aimP - p.pos); g_sawAt = l[ax]; int b = (ax + 1) % 3, c = (ax + 2) % 3; g_sawNeed = 0.3f + 4 * p.h[b] * p.h[c] / cutRate(p.mat); }
            g_sawProg += dt; g_au.sawK = 1; int m = p.mat;
            if (isSteel(m) || MATS[m].masonry || m == MT_CONCRETE) sparkBurst(g_aimP, g_aimN + g_rt, 1, 4); if (!isSteel(m) && rnd() < 0.5f) spawn(PK_DUST, g_aimP, g_aimN * 0.6f + rndDir() * 0.3f, 1.5f, 0.05f, dustCol(m));
            if (rnd() < 0.3f) spawn(PK_CHIP, g_aimP, rndDir() * 1.5f + g_aimN, 1.0f, 0.006f, MATS[m].col);
            if (g_sawProg >= g_sawNeed) { if (m == MT_GLASS) { emit(EV_SHATTER, p.pos, p.mass, m, 0); shatterPiece(g_aim, V(0, 0, 0), 0.5f); } else { splitPiece(g_aim, g_sawAxis, g_sawAt); play(S_SAWCUT, g_aimP, 0.8f); } g_sawP = -1; g_urgent = true; }
        } else { g_sawP = -1; g_sawProg = 0; }
    } else if (g_tool == T_TORCH) {
        if (g_mb[0]) { g_au.torchK = 1; vec3 tip = g_eye + g_fw * 0.6f - g_up * 0.15f + g_rt * 0.12f;
            for (int i = 0; i < 3; i++) spawn(PK_FIRE, tip, g_fw * rnd(3, 6) + rndDir() * 0.4f, rnd(0.15f, 0.35f), 0.05f, V(1, 1, 1));
            if (g_aim >= 0 && g_aimT < 3.5f) { heatPiece(g_aim, 260 * dt); for (int i = 0; i < 2; i++) spawn(PK_FIRE, g_aimP + g_aimN * 0.03f, g_aimN * 0.5f + rndDir() * 0.5f + V(0, 1, 0), rnd(0.2f, 0.5f), 0.08f, V(1, 1, 1)); if (isSteel(g_P[g_aim].mat)) sparkBurst(g_aimP, g_aimN, 1, 2); } }
        else if (g_mb[1]) { g_au.sprayK = 1; coolArea(g_eye, g_fw, 7, 700 * dt); vec3 tip = g_eye + g_fw * 0.6f - g_up * 0.2f + g_rt * 0.15f; for (int i = 0; i < 4; i++) spawn(PK_SPRAY, tip, g_fw * rnd(6, 10) + rndDir() * 0.8f, rnd(0.6f, 1.2f), 0.08f, V(1, 1, 1)); }
    } else if (g_tool == T_BOMB) {
        if (g_wheel) { g_chargeI = ((g_chargeI - g_wheel) % 4 + 4) % 4; g_au.ui(S_UI, 0.25f); }
        if (g_mbHit[0]) { float tg = g_fw.y < -1e-4f ? -g_eye.y / g_fw.y : 1e9f; Charge c; c.kg = CHARGE_KG[g_chargeI]; c.fuse = 0; c.lit = false; c.piece = -1; c.serial = 0;
            if (g_aim >= 0 && g_aimT < 5 && g_aimT < tg) { const Piece& p = g_P[g_aim]; c.piece = g_aim; c.serial = p.serial; c.pos = g_aimP + g_aimN * 0.04f; c.lp = mtmul(p.R, c.pos - p.pos); }
            else if (tg < 5) { c.pos = g_eye + g_fw * tg + V(0, 0.04f, 0); c.lp = c.pos; } else { g_au.ui(S_ERR, 0.3f); c.kg = 0; }
            if (c.kg > 0) { if (g_charges.size() >= 24) toast("24 CHARGES IS ENOUGH"); else { g_charges.push_back(c); play(S_ARM, c.pos, 0.5f); } } }
        if (g_mbHit[1] && !g_charges.empty()) { bool any = false; for (Charge& c : g_charges) if (c.lit) any = true; if (!any) { for (size_t i = 0; i < g_charges.size(); i++) { g_charges[i].lit = true; g_charges[i].fuse = 0.4f + i * 0.13f; } g_au.ui(S_UI2, 0.5f); toast("FIRE IN THE HOLE"); } }
        if (g_hit['Z']) { g_charges.clear(); toast("CHARGES CLEARED"); }
    } else if (g_tool == T_MACHINE) {
        if (g_wheel) { g_machineKind ^= 1; g_au.ui(S_UI, 0.25f); }
        if (g_mbHit[0]) { float tg = g_fw.y < -1e-4f ? -g_eye.y / g_fw.y : 1e9f; if (tg < 25) { vec3 p = g_eye + g_fw * tg; p += saved_fwYaw() * 3.0f; p.y = 0.03f;
                if (fabsf(p.x) > 42 || fabsf(p.z) > 42) toast("OFF THE LOT"); else if (spawnMachine(g_machineKind, p, g_pl.yaw)) { play(S_PLACE_STEEL, p, 0.6f, 0.7f); toast("%s ON SITE: WALK UP AND PRESS E", g_machineKind ? "CRANE" : "DOZER"); } else { g_au.ui(S_ERR, 0.3f); toast("NOT ENOUGH ROOM THERE"); } } }
        if (g_mbHit[1] && g_aim >= 0 && g_P[g_aim].item == IT_MACHINE) { int mi = machOfPiece(g_aim); if (mi >= 0) { removeMachine(mi); g_au.ui(S_UI2, 0.4f); } }
    }
}
static void updateCharges(float dt) {
    for (size_t i = 0; i < g_charges.size();) { Charge& c = g_charges[i];
        if (c.piece >= 0) { const Piece& p = g_P[c.piece]; if (p.alive && p.serial == c.serial) c.pos = p.pos + p.R * c.lp; else c.piece = -1; }
        if (c.piece < 0 && c.pos.y > 0.04f) c.pos.y = tmax(0.04f, c.pos.y - 3 * dt);
        if (c.lit) { c.fuse -= dt; if (c.fuse <= 0) { Charge cc = c; g_charges.erase(g_charges.begin() + i); detonate(cc); continue; } }
        i++; }
}
static void updateMachines(float dt) {
    g_drive.on = false; g_au.engineK = 0;
    for (int i = (int)g_mach.size() - 1; i >= 0; i--) if (!machAlive(g_mach[i])) { if (g_mach[i].ball >= 0 && g_rope.body == g_mach[i].ball) g_rope.on = false; if (g_mach[i].ball >= 0) freeBody(g_mach[i].ball); if (g_inMach == i) g_inMach = -1; else if (g_inMach > i) g_inMach--; g_mach.erase(g_mach.begin() + i); }
    for (size_t i = 0; i < g_mach.size(); i++) { Machine& m = g_mach[i]; const Piece& h = g_P[m.pcs[0]]; bool in = g_inMach == (int)i;
        if (m.kind == 0 && in) { g_drive.on = true; g_drive.body = h.body; g_drive.piece = m.pcs[0]; g_drive.throttle = (g_key['W'] ? 1.0f : 0) - (g_key['S'] ? 0.7f : 0); g_drive.steer = (g_key['D'] ? 1.0f : 0) - (g_key['A'] ? 1.0f : 0); if (h.body < 0) g_drive.on = false;
            g_au.engineK = 0.7f; g_au.engineRpm = clampf(fabsf(g_drive.throttle) * 0.8f + fabsf(g_drive.steer) * 0.3f, 0, 1); }
        if (m.kind == 1) {
            if (in) { m.slew += ((g_key['A'] ? 1.0f : 0) - (g_key['D'] ? 1.0f : 0)) * -0.45f * dt; m.luff = clampf(m.luff + ((g_key['W'] ? 1.0f : 0) - (g_key['S'] ? 1.0f : 0)) * 0.25f * dt, 0.35f, 1.3f);
                m.rope = clampf(m.rope + ((g_key[VK_CONTROL] ? 1.0f : 0) - (g_key[VK_SPACE] ? 1.0f : 0)) * 2.5f * dt, 2.0f, 19.0f); g_au.engineK = 0.5f; g_au.engineRpm = (g_key['A'] || g_key['D'] || g_key['W'] || g_key['S'] || g_key[VK_SPACE] || g_key[VK_CONTROL]) ? 0.6f : 0.15f; }
            vec3 piv = h.pos + V(0, 1.8f, 0) + V(sinf(m.slew), 0, -cosf(m.slew)) * 1.0f; m.tipPrev = m.tip; m.tip = piv + dirFrom(m.slew, m.luff) * 20.0f;
            if (m.ball >= 0 && g_B[m.ball].alive) { g_rope.on = true; g_rope.body = m.ball; g_rope.tip = m.tip; g_rope.tipV = (m.tip - m.tipPrev) / tmax(dt, 1e-4f); g_rope.len = m.rope; g_B[m.ball].sleeping = false; } }
    }
}
static void emitMachines() {
    for (size_t i = 0; i < g_mach.size(); i++) { const Machine& m = g_mach[i]; if (m.kind != 1) continue; const Piece& h = g_P[m.pcs[0]];
        quat q = qaxis(V(0, 1, 0), PI * 0.5f - m.slew); mat3 Rm = qmat(q); vec3 base = h.pos + V(0, 0.3f, 0);
        emitBox(base + Rm * V(-0.2f, 1.1f, 0.0f), Rm, V(1.6f, 0.75f, 1.2f), V(.95f, .68f, .1f), 13, 0, 0.1f);
        emitBox(base + Rm * V(0.9f, 1.35f, 0.9f), Rm, V(0.7f, 0.65f, 0.4f), V(.25f, .32f, .36f), 9, 170, 0.2f);
        emitBox(base + Rm * V(-2.1f, 1.3f, 0), Rm, V(0.5f, 0.75f, 1.25f), V(.32f, .32f, .34f), 8, 0, 0.3f);
        vec3 piv = h.pos + V(0, 1.8f, 0) + V(sinf(m.slew), 0, -cosf(m.slew)) * 1.0f;
        vec3 d = m.tip - piv, sd = norm(cross(d, V(0, 1, 0))) * 0.45f; for (int s = -1; s <= 1; s += 2) { emitBeam(piv + sd * (float)s, m.tip, 0.07f, V(.95f, .68f, .1f), 13); emitBeam(piv + sd * (float)s + V(0, 0.6f, 0), m.tip, 0.06f, V(.95f, .68f, .1f), 13); }
        for (int k = 1; k < 10; k++) { vec3 a = piv + d * (k / 10.0f) + sd * (1 - k / 10.0f), b = piv + d * ((k + 0.5f) / 10.0f) - sd * (1 - (k + 0.5f) / 10.0f) + V(0, 0.6f * (1 - k / 10.0f), 0); emitBeam(a, b, 0.03f, V(.95f, .68f, .1f), 13); }
        emitBeam(base + Rm * V(-1.4f, 2.0f, 0), m.tip, 0.02f, V(.3f, .3f, .3f), 19);
        if (m.ball >= 0 && g_B[m.ball].alive) { vec3 bp = g_B[m.ball].x; emitBeam(m.tip, bp + norm(m.tip - bp) * 0.45f, 0.025f, V(.3f, .3f, .3f), 19); } }
}

// ------------------------------------------------------------------ save / load
static void sitePath(char* o) { snprintf(o, MAX_PATH, "%sconstructor_site.txt", g_dir); }
static void saveSite() {
    char p[MAX_PATH]; sitePath(p); FILE* f = fopen(p, "w"); if (!f) { toast("COULD NOT SAVE"); return; }
    std::vector<int> id(g_P.size(), -1); int n = 0; fprintf(f, "CONSTRUCTOR 1\n");
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& q = g_P[i]; if (!q.alive || q.item == IT_MACHINE) continue; id[i] = n++;
        fprintf(f, "P %d %d %d %g %g %g %g %g %g %g %g %g %g %g %g %g %g %d %g\n", q.item, q.mat, q.rebar ? 1 : 0, q.h.x, q.h.y, q.h.z, q.pos.x, q.pos.y, q.pos.z, q.q.w, q.q.x, q.q.y, q.q.z, q.hp, q.hpMax, q.temp, q.wet, q.burning ? 1 : 0, q.charr); }
    for (size_t k = 0; k < g_J.size(); k++) { const Joint& j = g_J[k]; if (!j.alive || id[j.a] < 0 || (j.b >= 0 && id[j.b] < 0)) continue; vec3 jp, jn, t1, t2; jointWorld(j, jp, jn, t1, t2);
        fprintf(f, "J %d %d %d %g %g %g %g %g %g %g %g %g %g %g %g %g %g\n", id[j.a], j.b >= 0 ? id[j.b] : -1, j.type, jp.x, jp.y, jp.z, jn.x, jn.y, jn.z, t1.x, t1.y, t1.z, t2.x, t2.y, t2.z, j.e1, j.e2); }
    fclose(f); toast("SITE SAVED: %d PIECES", n);
}
static void loadSite() {
    char p[MAX_PATH]; sitePath(p); FILE* f = fopen(p, "r"); if (!f) { toast("NO SAVED SITE YET (F5 SAVES)"); return; }
    clearSite(); char l[512]; std::vector<int> map;
    while (fgets(l, sizeof l, f)) {
        if (l[0] == 'P') { int it, mt, rb, bu; float v[16]; if (sscanf(l, "P %d %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d %f", &it, &mt, &rb, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &bu, &v[14]) != 19) continue;
            if (it < 0 || it >= NITEMS || mt < 0 || mt >= MT_COUNT) { map.push_back(-1); continue; }
            int pi = addPiece(it, mt, V(v[0], v[1], v[2]), V(v[3], v[4], v[5]), Q(v[6], v[7], v[8], v[9]), rb != 0); Piece& q = g_P[pi]; q.hp = v[10]; q.hpMax = v[11]; q.temp = v[12]; q.wet = v[13]; q.burning = bu != 0; q.charr = v[14]; map.push_back(pi); }
        else if (l[0] == 'J') { int a, b, t; float v[14]; if (sscanf(l, "J %d %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &a, &b, &t, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13]) != 17) continue;
            if (a < 0 || a >= (int)map.size() || b >= (int)map.size() || map[a] < 0 || (b >= 0 && map[b] < 0)) continue;
            makeJoint(map[a], b >= 0 ? map[b] : -1, V(v[0], v[1], v[2]), V(v[3], v[4], v[5]), V(v[6], v[7], v[8]), V(v[9], v[10], v[11]), v[12], v[13], t); }
    }
    fclose(f); recomputeTopology(); toast("SITE LOADED: %d PIECES", (int)map.size());
}

// ------------------------------------------------------------------ menu
static const char* MENU_MAIN[] = { "BACK TO WORK", "NEW DEMO SITE", "EMPTY LOT", "SAVE SITE  (F5)", "LOAD SITE  (F9)", "SETTINGS", "CONTROLS", "QUIT" };
static const int NMAIN = 8;
static const char* MENU_SET[] = { "VOLUME", "MOUSE SPEED", "PIXEL SIZE", "INK OUTLINES", "DITHER", "VSYNC", "FULLSCREEN", "BACK" };
static void settingText(int i, char* b, int n) {
    switch (i) { case 0: snprintf(b, n, "%d%%", cfg.volume); break; case 1: snprintf(b, n, "%.1f", cfg.sens); break; case 2: snprintf(b, n, "%s", cfg.lines == 270 ? "CHUNKY" : cfg.lines == 360 ? "MEDIUM" : "FINE"); break;
    case 3: snprintf(b, n, "%s", cfg.outlines ? "ON" : "OFF"); break; case 4: snprintf(b, n, "%s", cfg.dither ? "ON" : "OFF"); break; case 5: snprintf(b, n, "%s", cfg.vsync ? "ON" : "OFF"); break; case 6: snprintf(b, n, "%s", cfg.fullscreen ? "ON" : "OFF"); break; default: b[0] = 0; }
}
static void changeSetting(int i, int d) {
    switch (i) { case 0: cfg.volume = (int)clampf((float)(cfg.volume + d * 10), 0, 100); g_au.volume = cfg.volume / 100.0f; break; case 1: cfg.sens = clampf(cfg.sens + d * 0.1f, 0.2f, 3); break;
    case 2: { int L[3] = { 270, 360, 540 }; int k = cfg.lines == 270 ? 0 : cfg.lines == 360 ? 1 : 2; k = (k + d + 3) % 3; cfg.lines = L[k]; g_r.targetLines = cfg.lines; g_r.dirty = true; break; }
    case 3: cfg.outlines ^= 1; break; case 4: cfg.dither ^= 1; break; case 5: cfg.vsync ^= 1; g_r.vsync = cfg.vsync != 0; break; case 6: cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); break; }
    saveCfg(); g_au.ui(S_CLICK, 0.3f);
}
static void menuAction(int i) {
    g_au.ui(S_UI2, 0.4f);
    if (g_page == 1) { if (i == 7) { g_page = 0; g_sel = 5; } else changeSetting(i, 1); return; }
    if (g_page == 2) { g_page = 0; g_sel = 6; return; }
    switch (i) { case 0: g_paused = false; break; case 1: buildDemo(); resetPlayer(); g_paused = false; toast("DEMO SITE: A SHED, A BLOCK WALL, A DECK, A CONCRETE PORTAL AND A STEEL FRAME"); break;
    case 2: clearSite(); resetPlayer(); g_paused = false; toast("EMPTY LOT"); break; case 3: saveSite(); g_paused = false; break; case 4: loadSite(); g_paused = false; break;
    case 5: g_page = 1; g_sel = 0; break; case 6: g_page = 2; break; case 7: g_quit = true; break; }
}
static const char* HELP[] = {
    "WASD MOVE   SHIFT RUN   SPACE JUMP   C FLY (SPACE/CTRL UP/DOWN)   MOUSE LOOK",
    "1-5 MATERIALS   6 SLEDGE   7 SAW   8 TORCH   9 CHARGES   0 MACHINES",
    "BUILDING:  LMB PLACE   RMB REMOVE   WHEEL PICK ITEM   Z/X SHORTER/LONGER",
    "  R TURN (WHICH WAY THE LENGTH RUNS)   T ROLL   F FASTENERS   G GRID   B REBAR",
    "  HOLD SHIFT FOR A FINE 1/2\" GRID   Q COPIES THE PIECE YOU LOOK AT   CTRL+Z UNDO",
    "SLEDGE: HOLD LMB TO SWING   SAW: HOLD LMB ON A PIECE (SHEETS CUT ACROSS YOUR VIEW)",
    "TORCH: LMB BURN / HEAT STEEL   RMB EXTINGUISHER",
    "CHARGES: WHEEL SIZE   LMB STICK ONE ON   RMB DETONATE ALL   Z CLEAR",
    "MACHINES: WHEEL DOZER/CRANE   LMB DELIVER   RMB REMOVE   E GET IN / OUT",
    "  DOZER: W/S DRIVE  A/D STEER      CRANE: A/D SWING  W/S BOOM  SPACE/CTRL HOIST",
    "V STRESS VIEW   M SLOW MOTION   P PAUSE PHYSICS",
    "F5 SAVE   F9 LOAD   F11 FULLSCREEN   F12 SCREENSHOT",
    "EVERY PIECE IS A REAL SIZE AND WEIGHT. TOUCHING PIECES ARE TIED BY WHAT HOLDS THEM: NAILS,",
    "SCREWS, GLUE, MORTAR, CAST CONCRETE, ANCHORS, BOLTS OR JUST FRICTION. THE WHOLE STRUCTURE IS",
    "SOLVED FOR THE FORCE IN EVERY CONNECTION; ANYTHING OVERLOADED LETS GO OR SNAPS. CONCRETE",
    "NEEDS 10 SECONDS TO CURE. WOOD BURNS AND LOSES STRENGTH; STEEL SOFTENS WHEN HOT.",
};

// ------------------------------------------------------------------ the frame
static bool g_physPaused; static float g_acc;
static void frame(float rdt) {
    g_time += rdt; g_sndBudget = 10; if (g_toastT > 0) g_toastT -= rdt;
    if (g_hit[VK_ESCAPE]) { if (g_paused && g_page) g_page = 0; else { g_paused = !g_paused; g_page = 0; g_sel = 0; } g_au.ui(S_UI, 0.3f); }
    if (g_hit[VK_F5]) saveSite(); if (g_hit[VK_F9]) loadSite();
    if (!g_paused) {
        // looking around
        float s = 0.0022f * cfg.sens; g_pl.yaw += g_mx * s; g_pl.pitch = clampf(g_pl.pitch - g_my * s, -1.5f, 1.5f);
        if (g_hit['1']) g_tool = T_LUMBER; if (g_hit['2']) g_tool = T_SHEET; if (g_hit['3']) g_tool = T_MASONRY; if (g_hit['4']) g_tool = T_CONCRETE; if (g_hit['5']) g_tool = T_STEEL;
        if (g_hit['6']) g_tool = T_SLEDGE; if (g_hit['7']) g_tool = T_SAW; if (g_hit['8']) g_tool = T_TORCH; if (g_hit['9']) g_tool = T_BOMB; if (g_hit['0']) g_tool = T_MACHINE;
        for (int k = '0'; k <= '9'; k++) if (g_hit[k]) g_au.ui(S_CLICK, 0.25f);
        if (g_hit['F'] && g_tool <= T_STEEL) { g_mode = (g_mode + 1) % 4; toast("FASTENERS: %s", FM_NAME[g_mode]); g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['G']) { g_gridI = (g_gridI + 1) % 4; char b[32]; fmtFrac(GRIDS[g_gridI], b, sizeof b); toast("GRID %s", b); g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['B']) { g_rebar = !g_rebar; toast("REBAR / GROUT %s", g_rebar ? "ON: CONCRETE AND BLOCK GET STEEL" : "OFF"); g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['V']) { g_stress = !g_stress; toast(g_stress ? "STRESS VIEW: BLUE IDLE, GREEN WORKING, YELLOW NEAR LIMIT, RED FAILING" : "STRESS VIEW OFF"); }
        if (g_hit['M']) { g_slowmo = !g_slowmo; toast(g_slowmo ? "SLOW MOTION" : "FULL SPEED"); }
        if (g_hit['P']) { g_physPaused = !g_physPaused; toast(g_physPaused ? "PHYSICS PAUSED" : "PHYSICS RUNNING"); }
        if (g_hit['C'] && g_inMach < 0) { g_pl.fly = !g_pl.fly; toast(g_pl.fly ? "FLYING" : "WALKING"); }
        if (g_hit['Z'] && g_key[VK_CONTROL]) { while (!g_undo.empty()) { UndoRec u = g_undo.back(); g_undo.pop_back(); if (u.piece < (int)g_P.size() && g_P[u.piece].alive && g_P[u.piece].serial == u.serial) { killPiece(u.piece); g_au.ui(S_UI, 0.3f); break; } } g_hit['Z'] = false; }
        if (g_hit['E']) {
            if (g_inMach >= 0) { const Machine& m = g_mach[g_inMach]; const Piece& h = g_P[m.pcs[0]]; vec3 side = norm(cross(mcol(h.R, 0), V(0, 1, 0))); g_pl.p = h.pos + side * 2.8f; g_pl.p.y = 0; g_pl.v = V(0, 0, 0); g_inMach = -1; g_au.ui(S_UI, 0.3f); }
            else { int best = -1; float bd = 6; for (size_t i = 0; i < g_mach.size(); i++) { float d = len(g_P[g_mach[i].pcs[0]].pos - (g_pl.p + V(0, 1, 0))); if (d < bd) { bd = d; best = (int)i; } } if (best >= 0) { g_inMach = best; g_pl.fly = false; g_au.ui(S_UI2, 0.3f); toast(g_mach[best].kind ? "CRANE: A/D SWING  W/S BOOM  SPACE/CTRL HOIST  E OUT" : "DOZER: W/S DRIVE  A/D STEER  E OUT"); } }
        }
        if (g_hit['Q'] && g_aim >= 0 && g_P[g_aim].item != IT_MACHINE && g_P[g_aim].item < NITEMS) { const Piece& p = g_P[g_aim]; int it = p.item; g_tool = ITEMS[it].slot; g_slotItem[g_tool] = it; if (ITEMS[it].lenMode) g_len[it] = clampf(floorf(p.h.x * 2 / INCH / ITEMS[it].lstep + 0.5f) * ITEMS[it].lstep, ITEMS[it].lmin, ITEMS[it].lmax); toast("COPIED %s", ITEMS[it].name); }
        if (g_inMach < 0) updatePlayer(rdt);
    }
    // the camera
    if (g_inMach >= 0) { const Machine& m = g_mach[g_inMach]; const Piece& h = g_P[m.pcs[0]]; vec3 look = h.pos + V(0, 2.0f, 0); vec3 d = dirFrom(g_pl.yaw, g_pl.pitch); float dist = m.kind ? 14.0f : 10.0f; g_eye = look - d * dist; if (g_eye.y < 0.4f) g_eye.y = 0.4f; g_fw = norm(look - g_eye); }
    else { g_eye = g_pl.p + V(0, 1.62f, 0); g_fw = dirFrom(g_pl.yaw, g_pl.pitch); }
    if (g_shake > 0) { g_eye += rndDir() * (g_shake * 0.05f); g_shake = tmax(0.0f, g_shake - rdt * 2.5f); }
    g_rt = norm(cross(g_fw, V(0, 1, 0))); g_up = cross(g_rt, g_fw);
    // what we're looking at
    { float t; vec3 n; g_aim = rayPieces(g_eye, g_fw, 40, t, n, true); g_aimT = t; g_aimN = n; g_aimP = g_eye + g_fw * t; }
    if (!g_paused) {
        if (g_inMach < 0) useTools(rdt); else { g_au.sawK = g_au.torchK = g_au.sprayK = 0; g_gh.show = false; }
        updateMachines(rdt); updateCharges(rdt);
        float dt = g_slowmo ? rdt * 0.25f : rdt; const float step = 1.0f / 120.0f;
        if (!g_physPaused) { g_acc += dt; int n = 0; while (g_acc >= step && n < 5) { g_acc -= step; n++; } if (g_acc > step) g_acc = 0; simFrame(dt, n, step); }
        for (const SimEvent& e : g_ev) onEvent(e); g_ev.clear();
        updateParts(dt);
        // fire: flames, smoke, a roar
        float fk = 0; int nb = 0;
        for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive || !p.burning) continue; nb++; float area = tmin(pieceArea(p), 4.0f); float d2 = len2(p.pos - g_eye); fk += area / (1 + d2 * 0.05f);
            if (rnd() < area * dt * 18) { vec3 l = V(rnd(-1, 1) * p.h.x, rnd(-1, 1) * p.h.y, rnd(-1, 1) * p.h.z); vec3 w = p.pos + p.R * l; spawn(PK_FIRE, w, V(0, rnd(0.5f, 1.5f), 0) + rndDir() * 0.2f, rnd(0.4f, 0.9f), rnd(0.08f, 0.22f), V(1, 1, 1)); }
            if (rnd() < area * dt * 4) spawn(PK_SMOKE, p.pos + V(0, aabbHalf(p).y + 0.2f, 0), V(rnd(-0.2f, 0.2f), 1.2f, rnd(-0.2f, 0.2f)), rnd(4, 8), 0.3f, V(.16f, .15f, .14f));
            if (rnd() < dt * 0.6f) sparkBurst(p.pos, V(0, 1, 0), 2, 1.5f); }
        g_au.fireK = clampf(fk * 0.5f, 0, 1.3f); g_au.windK = 0.35f; (void)nb;
    }
    // ---- build the frame
    F.clear(); F.time = g_time; F.cam = g_eye; F.f = g_fw; F.r = g_rt; F.u = g_up;
    float fovy = 66 * PI / 180; F.ty = tanf(fovy * .5f); F.tx = F.ty * (float)g_r.W / (float)tmax(g_r.H, 1);
    F.fogCol = V(.80f, .87f, .95f); F.skyTop = V(.32f, .55f, .9f); F.fogD = 260; F.night = 0; F.sun = norm(V(.5f, .78f, .35f)); F.amb = .6f; F.sunCol = V(1.05f, 1.0f, .9f); F.shadowK = .75f; F.ground = V(.42f, .38f, .3f); F.clouds = 1;
    F.shadowC = g_eye + V(g_fw.x, 0, g_fw.z) * 14; F.shadowR = 36;
    F.outline = cfg.outlines ? 1.0f : 0.0f; F.dither = cfg.dither; F.vignette = 0.3f; F.sat = 1.05f; F.irisR = 9; F.irisX = .5f; F.irisY = .5f; F.fade = 0;
    F.flash = g_flash; F.flashCol = g_flashCol; g_flash = tmax(0.0f, g_flash - rdt * 2.5f);
    g_dv = &F.dyn; F.dyn.reserve(400000);
    emitGround(); emitPieces(); emitMachines(); emitParts();
    for (const Charge& c : g_charges) { float s = 0.05f + 0.04f * cbrtf(c.kg); emitBox(c.pos, mident(), V(s, s * 0.6f, s), V(.8f, .12f, .08f), 13, 0, 0.5f); bool on = c.lit ? fmodf(g_time, 0.15f) < 0.07f : fmodf(g_time, 1.0f) < 0.1f; if (on) emitBill(c.pos + V(0, s, 0), 0.03f, V(1, .2f, .1f), 11, 0, 0); }
    if (g_gh.show && g_tool <= T_STEEL && g_inMach < 0 && !g_paused) emitBox(g_gh.c, g_gh.Rm, g_gh.h + V(0.002f, 0.002f, 0.002f), g_gh.ok ? V(.35f, 1.0f, .45f) : V(1.0f, .3f, .25f), 15, 0, 0);
    if (g_tool == T_SAW && g_sawP >= 0 && g_P[g_sawP].alive) { const Piece& p = g_P[g_sawP]; vec3 ax = mcol(p.R, g_sawAxis); vec3 c = p.pos + ax * g_sawAt; vec3 h = p.h; h[g_sawAxis] = 0.003f; emitBox(c, p.R, h + V(0.004f, 0.004f, 0.004f), V(1, .3f, .2f), 15, 0, 0); }
    // lights: fires, flashes, torch
    { std::vector<std::pair<float, int>> fl; for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (p.alive && p.burning) fl.push_back(std::make_pair(len2(p.pos - g_eye), (int)i)); }
      std::sort(fl.begin(), fl.end()); for (size_t k = 0; k < fl.size() && k < 12; k++) { const Piece& p = g_P[fl[k].second]; Light L; L.pos = p.pos + V(0, 0.3f, 0); L.radius = 4 + tmin(pieceArea(p), 3.0f); float fl2 = 0.8f + 0.2f * sinf(g_time * 13 + k); L.col = V(1.0f, .45f, .12f) * (1.6f * fl2); F.lights.push_back(L); }
      for (const Part& q : g_parts) if (q.kind == PK_FLASH) { Light L; L.pos = q.p; L.radius = 25; L.col = V(4, 3.2f, 2) * (1 - q.t / q.life); F.lights.push_back(L); }
      if (g_tool == T_TORCH && g_mb[0] && !g_paused) { Light L; L.pos = g_eye + g_fw * 1.0f; L.radius = 5; L.col = V(1.2f, .6f, .25f); F.lights.push_back(L); } }
}

// ------------------------------------------------------------------ the HUD
static void drawHud() {
    Ui u; u.v = &F.ui; u.W = g_r.W; u.H = g_r.H; int W = g_r.W, H = g_r.H; char b[256], c2[64], c3[64];
    if (g_paused) {
        u.rect(0, 0, (float)W, (float)H, C(0.03f, 0.03f, 0.04f, 0.55f));
        float mx = g_cursor.x / (float)tmax(g_r.scale, 1), my = g_cursor.y / (float)tmax(g_r.scale, 1);
        u.stripes(0, 18, (float)W, 6, HAZARD, INK); u.textf(W * 0.5f, 34, HAZARD, 3, 1, "CONSTRUCTOR"); u.textf(W * 0.5f, 64, PAPER, 1, 1, "BUILD IT RIGHT. THEN TEAR IT DOWN.");
        if (g_page == 2) { float y = 86; u.panel(6, y - 6, W - 12.0f, 16 * 11 + 26); for (int i = 0; i < 16; i++) { u.text(14, y, HELP[i], i < 12 ? PAPER : C(.75f, .75f, .72f)); y += 11; } u.textf(W * 0.5f, y + 6, HAZARD, 1, 1, "ESC / CLICK: BACK"); if (g_mbHit[0] || g_hit[VK_RETURN]) menuAction(0); return; }
        int n = g_page == 1 ? 8 : NMAIN; float y0 = 92, lh = 18, w = 220;
        u.panel(W * 0.5f - w * 0.5f - 10, y0 - 10, w + 20, n * lh + 16);
        if (g_hit[VK_UP] || g_hit['W']) g_sel = (g_sel + n - 1) % n; if (g_hit[VK_DOWN] || g_hit['S']) g_sel = (g_sel + 1) % n;
        for (int i = 0; i < n; i++) { float y = y0 + i * lh; bool hov = mx > W * 0.5f - w * 0.5f && mx < W * 0.5f + w * 0.5f && my > y - 3 && my < y + lh - 3;
            static POINT lastC; if (hov && (g_cursor.x != lastC.x || g_cursor.y != lastC.y)) g_sel = i; if (i == n - 1) lastC = g_cursor;
            if (g_sel == i) u.rect(W * 0.5f - w * 0.5f, y - 3, w, lh - 2, C(1, .78f, .1f, .18f));
            const char* label = g_page == 1 ? MENU_SET[i] : MENU_MAIN[i];
            if (g_page == 1 && i < 7) { u.text(W * 0.5f - w * 0.5f + 8, y, label, g_sel == i ? HAZARD : PAPER); settingText(i, b, sizeof b); u.textf(W * 0.5f + w * 0.5f - 8, y, g_sel == i ? HAZARD : PAPER, 1, 2, "< %s >", b); }
            else u.textf(W * 0.5f, y, g_sel == i ? HAZARD : PAPER, 1, 1, "%s", label);
            if (hov && g_mbHit[0]) menuAction(i); else if (hov && g_mbHit[1] && g_page == 1) changeSetting(i, -1); }
        if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) menuAction(g_sel);
        if (g_page == 1 && (g_hit[VK_LEFT] || g_hit['A'])) changeSetting(g_sel, -1); if (g_page == 1 && (g_hit[VK_RIGHT] || g_hit['D'])) changeSetting(g_sel, 1);
        u.textf(W * 0.5f, (float)H - 16, GREY, 1, 1, "A CONSTRUCTION SANDBOX  -  MATERIALS AND FASTENERS AT REAL SIZES AND STRENGTHS");
        return;
    }
    // crosshair
    float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f); Col ch = C(1, 1, 1, .85f);
    if (g_inMach < 0) { u.rect(cx - 4, cy, 3, 1, ch); u.rect(cx + 2, cy, 3, 1, ch); u.rect(cx, cy - 4, 1, 3, ch); u.rect(cx, cy + 2, 1, 3, ch); }
    if (g_tool == T_SAW && g_sawP >= 0) { float f = clampf(g_sawProg / tmax(g_sawNeed, 0.01f), 0, 1); u.rect(cx - 20, cy + 10, 40, 3, C(0, 0, 0, .6f)); u.rect(cx - 20, cy + 10, 40 * f, 3, HAZARD); }
    // top left: status
    int alive = (int)g_P.size() - (int)g_freeP.size(), nbod = 0; for (const Body& bb : g_B) if (bb.alive && !bb.sphere && !bb.machine) nbod++;
    u.panel(4, 4, 150, 30); u.text(9, 8, "CONSTRUCTOR", HAZARD); u.textf(9, 19, PAPER, 1, 0, "%d PIECES  %d LOOSE", alive, nbod);
    if (g_slowmo || g_physPaused || g_stress) u.textf(158, 8, ORANGE, 1, 0, "%s%s%s", g_physPaused ? "PHYSICS PAUSED  " : "", g_slowmo ? "SLOW MOTION  " : "", g_stress ? "STRESS VIEW" : "");
    // top right: the piece under the crosshair
    if (g_aim >= 0 && g_aimT < 12 && g_inMach < 0) { const Piece& p = g_P[g_aim];
        float pw = 196, px = W - pw - 4, py = 4; u.panel(px, py, pw, 70);
        if (p.item == IT_MACHINE) { int mi = machOfPiece(g_aim); u.text(px + 6, py + 4, mi >= 0 && g_mach[mi].kind ? "CRAWLER CRANE" : "BULLDOZER", HAZARD); u.text(px + 6, py + 16, "E TO GET IN", PAPER); }
        else { u.textf(px + 6, py + 4, HAZARD, 1, 0, "%s", p.item < NITEMS ? ITEMS[p.item].name : "?"); u.textf(px + pw - 6, py + 4, PAPER, 1, 2, "%.1f KG", p.mass);
            float d[3] = { p.h.x * 2 / INCH, p.h.y * 2 / INCH, p.h.z * 2 / INCH }; std::sort(d, d + 3); fmtLen(d[2], b, 32); fmtFrac(d[1], c2, 32); fmtFrac(d[0], c3, 32);
            if (d[1] >= 24) fmtLen(d[1], c2, 32); u.textf(px + 6, py + 15, PAPER, 1, 0, "%s x %s x %s", b, c2, c3);
            float ut = p.util; u.text(px + 6, py + 26, p.body >= 0 ? "LOOSE" : "LOAD", PAPER); if (p.body < 0) { u.rect(px + 40, py + 27, 90, 6, C(0, 0, 0, .6f)); vec3 uc = utilCol(ut); u.rect(px + 40, py + 27, 90 * clampf(ut, 0, 1), 6, C(uc.x, uc.y, uc.z)); u.textf(px + pw - 6, py + 26, PAPER, 1, 2, "%d%%", (int)(ut * 100 + 0.5f)); }
            u.textf(px + 6, py + 37, PAPER, 1, 0, "CONDITION %d%%   %d C%s%s", (int)(100 * clampf(p.hp / tmax(p.hpMax, 1e-6f), 0, 1)), (int)p.temp, p.burning ? "  BURNING" : "", p.wet > 0 ? "  CURING" : "");
            int cnt[16] = { 0 }; for (int ji : p.joints) if (g_J[ji].type >= 0 && g_J[ji].type < 11) cnt[g_J[ji].type]++;
            std::string js; int shown = 0; for (int t = 0; t < 11 && shown < 3; t++) if (cnt[t]) { char q[48]; snprintf(q, sizeof q, "%s%s x%d", js.empty() ? "" : ", ", JT_NAME[t], cnt[t]); js += q; shown++; }
            u.textf(px + 6, py + 48, GREY, 1, 0, "%s", js.empty() ? "NOT CONNECTED" : js.c_str());
            if (p.rebar) u.text(px + 6, py + 59, "REINFORCED", BLUE); } }
    // bottom: the hotbar
    float bw = 52, bx = floorf(W * 0.5f - T_COUNT * bw * 0.5f), by = (float)H - 22;
    for (int i = 0; i < T_COUNT; i++) { float x = bx + i * bw; bool sel = g_tool == i; u.rect(x + 1, by, bw - 2, 18, sel ? C(1, .78f, .1f, .9f) : C(.08f, .08f, .09f, .75f)); u.frame(x + 1, by, bw - 2, 18, sel ? INK : C(.35f, .35f, .37f, .9f));
        u.textf(x + 3, by + 1, sel ? INK : GREY, 1, 0, "%d", (i + 1) % 10); u.textf(x + bw * 0.5f + 2, by + 8, sel ? INK : PAPER, 1, 1, "%s", TOOL_SHORT[i]); }
    // the current tool, in words
    float ty = by - 26; std::string l1, l2;
    if (g_inMach >= 0) { const Machine& m = g_mach[g_inMach]; l1 = m.kind ? "CRAWLER CRANE" : "BULLDOZER"; l2 = m.kind ? "A/D SWING   W/S BOOM UP/DOWN   SPACE/CTRL HOIST UP/DOWN   E GET OUT" : "W/S DRIVE   A/D STEER   E GET OUT"; }
    else if (g_tool <= T_STEEL) { int it = g_slotItem[g_tool]; const Item& I = ITEMS[it]; char lb[32] = ""; if (I.lenMode) fmtLen(g_len[it], lb, sizeof lb);
        const char* ax[3] = { "RUNNING E-W", "STANDING UP", "RUNNING N-S" }; char gb[16]; fmtFrac(g_key[VK_SHIFT] ? 0.5f : GRIDS[g_gridI], gb, sizeof gb);
        snprintf(b, sizeof b, "%s %s%s  %s   %s   GRID %s%s", I.name, I.lenMode == 2 ? "SQUARE " : "", lb, ax[g_axis[it]], FM_NAME[g_mode], gb, g_rebar && (I.mat == MT_CONCRETE || MATS[I.mat].masonry) ? "   REBAR" : ""); l1 = b;
        l2 = "LMB PLACE  RMB REMOVE  WHEEL ITEM  Z/X LENGTH  R TURN  T ROLL  F FASTENER  G GRID  B REBAR"; }
    else if (g_tool == T_SLEDGE) { l1 = "10 LB SLEDGEHAMMER"; l2 = "HOLD LMB TO SWING. KNOCKS PIECES LOOSE, CRACKS BLOCK, PUNCHES DRYWALL"; }
    else if (g_tool == T_SAW) { l1 = "SAW: WOOD BLADE / ABRASIVE DISC"; l2 = "HOLD LMB ON A PIECE TO CUT IT WHERE YOU AIM. SHEETS CUT ACROSS YOUR VIEW"; }
    else if (g_tool == T_TORCH) { l1 = "PROPANE TORCH  +  EXTINGUISHER"; l2 = "LMB SETS WOOD ALIGHT AND SOFTENS STEEL.  RMB PUTS FIRE OUT"; }
    else if (g_tool == T_BOMB) { snprintf(b, sizeof b, "CHARGE: %g KG TNT   (%d PLACED)", CHARGE_KG[g_chargeI], (int)g_charges.size()); l1 = b; l2 = "WHEEL SIZE   LMB STICK A CHARGE ON   RMB DETONATE IN SEQUENCE   Z CLEAR"; }
    else { l1 = g_machineKind ? "CRAWLER CRANE WITH 3 T WRECKING BALL" : "BULLDOZER, 13 T"; l2 = "WHEEL CHOOSE   LMB DELIVER WHERE YOU LOOK   RMB SEND ONE AWAY   E GET IN"; }
    u.textf(W * 0.5f, ty, PAPER, 1, 1, "%s", l1.c_str()); u.textf(W * 0.5f, ty + 11, GREY, 1, 1, "%s", l2.c_str());
    if (g_tool <= T_STEEL && g_gh.show && !g_gh.ok && g_inMach < 0) u.textf(cx, cy + 12, RED, 1, 1, "%s", g_gh.why);
    if (g_toastT > 0) { float a = clampf(g_toastT, 0, 1); int tw = Ui::width(g_toast); u.rect(W * 0.5f - tw * 0.5f - 6, 40, tw + 12.0f, 15, C(0, 0, 0, .55f * a)); u.text(W * 0.5f - tw * 0.5f, 43, g_toast, fade(HAZARD, a)); }
    if (g_time < 12 && !g_paused) { float a = clampf(12 - g_time, 0, 1); u.textf(W * 0.5f, 60, fade(PAPER, a), 1, 1, "ESC FOR THE MENU AND THE FULL LIST OF CONTROLS"); }
}

// ------------------------------------------------------------------ headless self-test (run by build.bat when obj\selftest exists)
static void selfTest() {
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq);
    initItemState(); g_sgrid.clear(); buildDemo();
    auto census = [&](const char* tag) {
        int alive = 0, stat = 0, dyn = 0, j = 0; for (const Piece& p : g_P) if (p.alive) { alive++; if (p.body < 0) stat++; else dyn++; } for (const Joint& q : g_J) if (q.alive) j++;
        int nb = 0; for (const Body& b : g_B) if (b.alive && !b.sphere) nb++;
        LOG("[%s] t=%.1f  pieces %d (static %d, loose %d in %d bodies)  joints %d  comps %d", tag, (float)g_simTime, alive, stat, dyn, nb, j, (int)g_C.size());
        for (size_t c = 0; c < g_C.size(); c++) if (g_C[c].pcs.size() > 3) LOG("   comp %d: %d pieces, grounded %d, max util %.3f, converged %d", (int)c, (int)g_C[c].pcs.size(), g_C[c].grounded ? 1 : 0, g_C[c].maxUtil, g_C[c].converged ? 1 : 0);
    };
    int evc[8] = { 0 };
    auto run = [&](float secs, const char* tag) { QueryPerformanceCounter(&t0); int frames = 0; double worst = 0;
        for (float t = 0; t < secs; t += 1.0f / 60) { LARGE_INTEGER a, bq; QueryPerformanceCounter(&a); simFrame(1.0f / 60, 2, 1.0f / 120); QueryPerformanceCounter(&bq); worst = tmax(worst, (bq.QuadPart - a.QuadPart) * 1000.0 / fq.QuadPart);
            for (const SimEvent& e : g_ev) evc[e.type]++; g_ev.clear(); frames++; }
        QueryPerformanceCounter(&t1); LOG("[%s] %d frames, %.2f ms avg, %.1f ms worst; events impact %d joint %d snap %d shatter %d crumble %d ignite %d", tag, frames, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart / frames, worst, evc[EV_IMPACT], evc[EV_JOINT], evc[EV_SNAP], evc[EV_SHATTER], evc[EV_CRUMBLE], evc[EV_IGNITE]); memset(evc, 0, sizeof evc); };
    census("built"); run(1, "settle 1s"); census("after 1s"); run(9, "settle 10s"); census("after 10s");
    // the most loaded joints
    { std::vector<std::pair<float, int>> js; for (size_t k = 0; k < g_J.size(); k++) if (g_J[k].alive) js.push_back(std::make_pair(-g_J[k].util, (int)k)); std::sort(js.begin(), js.end());
      for (size_t k = 0; k < js.size() && k < 8; k++) { const Joint& q = g_J[js[k].second]; vec3 p, n, t1v, t2v; jointWorld(q, p, n, t1v, t2v); LOG("   joint %s util %.3f at (%.2f %.2f %.2f) %s-%s", JT_NAME[q.type], q.util, p.x, p.y, p.z, MATS[g_P[q.a].mat].name, q.b >= 0 ? MATS[g_P[q.b].mat].name : "GROUND"); } }
    { std::vector<std::pair<float, int>> ps; for (size_t k = 0; k < g_P.size(); k++) if (g_P[k].alive) ps.push_back(std::make_pair(-g_P[k].util, (int)k)); std::sort(ps.begin(), ps.end());
      for (size_t k = 0; k < ps.size() && k < 8; k++) { const Piece& q = g_P[ps[k].second]; LOG("   piece %s util %.3f at (%.2f %.2f %.2f) h (%.3f %.3f %.3f)", ITEMS[q.item].name, q.util, q.pos.x, q.pos.y, q.pos.z, q.h.x, q.h.y, q.h.z); } }
    // a dozer, the crane, fire, and explosives
    spawnMachine(0, V(-2, 0.03f, -4), 0); spawnMachine(1, V(10, 0.03f, 6), 0); run(3, "machines"); census("machines");
    g_inMach = 0; for (int f = 0; f < 240; f++) { g_drive.on = true; g_drive.piece = g_mach[0].pcs[0]; g_drive.body = g_P[g_mach[0].pcs[0]].body; g_drive.throttle = 1; g_drive.steer = 0; simFrame(1.0f / 60, 2, 1.0f / 120); g_ev.clear(); }
    LOG("[dozer] drove to (%.2f %.2f %.2f)", g_P[g_mach[0].pcs[0]].pos.x, g_P[g_mach[0].pcs[0]].pos.y, g_P[g_mach[0].pcs[0]].pos.z); g_drive.on = false; g_inMach = -1;
    { int pi = -1; for (size_t i = 0; i < g_P.size(); i++) if (g_P[i].alive && g_P[i].mat == MT_SPF && g_P[i].pos.x < -10) { pi = (int)i; break; } if (pi >= 0) { heatPiece(pi, 600); LOG("[fire] lit piece %d", pi); } }
    for (int k = 0; k < 4; k++) { run(15, "fire 15s"); int nb = 0, burnt = 0; for (const Piece& p : g_P) if (p.alive) { if (p.burning) nb++; } for (const Piece& p : g_P) if (p.alive && p.charr > 0.5f) burnt++; LOG("   burning now %d, badly charred %d", nb, burnt); }
    census("fire"); for (Piece& p : g_P) if (p.alive && p.burning) { p.burning = false; p.temp = 20; }
    Charge c; c.kg = 2; c.pos = V(-11, 1.2f, -18); c.piece = -1; c.lit = true; c.fuse = 0; blast(c.pos, c.kg); run(4, "blast house 2kg"); census("blast house");
    blast(V(-3.5f, 0.5f, -17.4f), 0.5f); run(4, "blast wall 0.5kg"); census("blast wall");
    blast(V(10, 1.5f, -16.6f), 10); run(6, "blast portal 10kg"); census("blast portal");
    // what a 0.5 kg charge on the block wall does to the deck 5 m away, over time
    { buildDemo(); run(2, "rebuild"); blast(V(-3.5f, 0.5f, -17.4f), 0.5f); float marks[6] = { 0.05f, 0.2f, 0.5f, 1, 2, 4 }; float t = 0;
      for (int k = 0; k < 6; k++) { while (t < marks[k]) { simFrame(1.0f / 60, 2, 1.0f / 120); g_ev.clear(); t += 1.0f / 60; }
        int deck = 0, wall = 0, flying = 0; for (const Piece& p : g_P) if (p.alive) { if (p.body < 0 && p.pos.x > 1.9f && p.pos.x < 5.8f && p.pos.z < -17.4f) deck++; if (p.body < 0 && p.pos.x < -0.3f && p.pos.x > -6.6f && p.pos.z > -18.1f && p.pos.z < -17.2f) wall++; if (p.body >= 0 && g_B[p.body].alive && len(g_B[p.body].v) > 8) flying++; }
        LOG("[wall blast +%.2fs] deck static %d/36, wall static %d, debris faster than 8 m/s: %d", t, deck, wall, flying); }
      int shown = 0; for (size_t bi = 0; bi < g_B.size() && shown < 6; bi++) { const Body& b = g_B[bi]; if (!b.alive || len(b.v) < 8) continue; shown++;
        LOG("   fast body: %d pcs, %.1f kg, at (%.2f %.2f %.2f) v (%.2f %.2f %.2f) w %.2f, sleeping %d, first piece %s h (%.3f %.3f %.3f)", (int)b.pcs.size(), b.m, b.x.x, b.x.y, b.x.z, b.v.x, b.v.y, b.v.z, len(b.w), b.sleeping ? 1 : 0, b.pcs.empty() ? "-" : ITEMS[g_P[b.pcs[0]].item].name, b.pcs.empty() ? 0 : g_P[b.pcs[0]].h.x, b.pcs.empty() ? 0 : g_P[b.pcs[0]].h.y, b.pcs.empty() ? 0 : g_P[b.pcs[0]].h.z); } }
    // sanity: nothing has gone to NaN
    int bad = 0; for (const Piece& p : g_P) if (p.alive && !(p.pos.x == p.pos.x && p.pos.y == p.pos.y && p.pos.z == p.pos.z)) bad++; LOG("NaN pieces: %d", bad);
    LOG("selftest done");
}

// ------------------------------------------------------------------ offscreen screenshots (build.bat runs these when obj\shots exists)
// The window is put beyond the edge of the desktop and never activated; pictures come from the renderer's own readback.
static void pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
static void shotRun(int frames) { for (int i = 0; i < frames; i++) { pump(); memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_wheel = 0; g_mx = g_my = 0; frame(1.0f / 60); drawHud(); g_r.draw(F); } }
static void shot(const char* name, int frames) {
    shotRun(frames - 1); pump(); memset(g_hit, 0, sizeof g_hit); frame(1.0f / 60); drawHud(); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sobj\\shots\\%s.png", g_dir, name); g_r.draw(F); LOG("shot %s", name);
}
static void lookAt(vec3 eye, vec3 target) { vec3 d = norm(target - eye); g_pl.p = eye - V(0, 1.62f, 0); g_pl.yaw = atan2f(d.x, -d.z); g_pl.pitch = asinf(d.y); g_pl.v = V(0, 0, 0); }
static void runShots() {
    CreateDirectoryA((std::string(g_dir) + "obj\\shots").c_str(), 0); g_r.shotK = 2;
    initItemState(); g_sgrid.clear(); buildDemo(); g_paused = false; g_time = 20; g_pl.fly = true;
    lookAt(V(4, 9, 10), V(-1, 0, -14)); shot("01_site", 40);
    lookAt(V(-5.5f, 2.2f, -10.5f), V(-12, 1.2f, -17)); g_tool = T_LUMBER; shot("02_house", 6);
    g_stress = true; shot("03_stress", 6); g_stress = false;
    lookAt(V(-2, 1.7f, -13.5f), V(-3.5f, 0.3f, -18)); g_tool = T_MASONRY; shot("04_build_block", 6);
    lookAt(V(-14, 1.7f, -11.5f), V(-13.5f, 1.2f, -15.5f)); g_tool = T_LUMBER; shot("05_ghost_closeup", 6);
    { int pi = -1; for (size_t i = 0; i < g_P.size(); i++) if (g_P[i].alive && g_P[i].mat == MT_OSB && g_P[i].pos.x > -10.5f) { pi = (int)i; break; } if (pi >= 0) heatPiece(pi, 700); }
    lookAt(V(-4, 2.5f, -12), V(-11, 1.5f, -18)); g_tool = T_TORCH; shotRun(420); shot("06_fire", 2);
    Charge c; c.kg = 2; c.piece = -1; c.serial = 0; c.lit = true; c.fuse = 0.05f; c.pos = V(-3.5f, 0.6f, -17.3f); g_charges.push_back(c); g_tool = T_BOMB;
    lookAt(V(-1, 2.0f, -8), V(-3.5f, 1.0f, -17.5f)); shotRun(6); shot("07_blast", 4); shotRun(80); shot("08_after", 2);
    spawnMachine(0, V(12, 0.03f, 2), 0.0f); shotRun(30); g_inMach = (int)g_mach.size() - 1; g_pl.yaw = 2.6f; g_pl.pitch = -0.35f; g_key['W'] = true; shotRun(150); g_key['W'] = false; shot("09_dozer", 2);
    g_inMach = -1; spawnMachine(1, V(-4, 0.03f, -4), 0.0f); g_inMach = (int)g_mach.size() - 1; g_pl.yaw = 0.8f; g_pl.pitch = -0.25f; g_key['A'] = true; shotRun(160); g_key['A'] = false; shot("10_crane", 30);
    g_inMach = -1; g_paused = true; shot("11_menu", 3); g_page = 2; shot("12_help", 3);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    if (strstr(cmd, "--selftest")) { char lp[MAX_PATH]; snprintf(lp, MAX_PATH, "%sobj\\selftest.txt", g_dir); g_log = fopen(lp, "w"); g_quiet = true; selfTest(); if (g_log) fclose(g_log); return 0; }
    bool shots = strstr(cmd, "--shots") != 0;
    char lp[MAX_PATH]; snprintf(lp, MAX_PATH, shots ? "%sobj\\shots.txt" : "%sconstructor.log", g_dir); g_log = fopen(lp, "w"); g_quiet = shots; if (!shots) loadCfg(); bool windowed = strstr(cmd, "--windowed") != 0 || shots; int keepFs = cfg.fullscreen; if (windowed) cfg.fullscreen = 0;
    { HMODULE u32m = GetModuleHandleA("user32.dll"); typedef BOOL(WINAPI * DpiFn)(); DpiFn f = u32m ? (DpiFn)GetProcAddress(u32m, "SetProcessDPIAware") : 0; if (f) f(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "constructor"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    if (shots) {   // beyond the right edge of the whole desktop, never activated, no taskbar button
        int vx = GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) + 200, vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        g_wnd = CreateWindowExA(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, "constructor", "CONSTRUCTOR SHOTS", WS_POPUP, vx, vy, 1280, 720, 0, 0, hi, 0); ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
    } else g_wnd = CreateWindowA("constructor", "CONSTRUCTOR", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    if (!shots) { RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid); }
    if (cfg.fullscreen) setFullscreen(true);
    timeBeginPeriod(1); loadPixFont();
    g_r.init(g_wnd, hi, shots ? false : cfg.vsync != 0, shots ? 360 : cfg.lines);
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    if (shots) { runShots(); g_r.shutdown(); if (g_log) fclose(g_log); return 0; }
    g_au.init(cfg.volume / 100.0f);
    initItemState(); g_sgrid.clear(); buildDemo(); resetPlayer(); g_paused = true; g_page = 0; g_sel = 0;
    LARGE_INTEGER fq, last; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last);
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_mbUp[0] = g_mbUp[1] = false; g_wheel = 0; g_mx = g_my = 0;
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f);
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        capture(g_focus && !g_paused);
        frame(dt); drawHud();
        if (g_hit[VK_F12]) { SYSTEMTIME st; GetLocalTime(&st); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sconstructor_%02d%02d%02d.png", g_dir, st.wHour, st.wMinute, st.wSecond); toast("SCREENSHOT SAVED"); }
        if (g_resized) { g_resized = false; g_r.dirty = true; }
        g_r.draw(F);
        if (!g_focus) Sleep(10);
    }
    if (windowed) cfg.fullscreen = keepFs; saveCfg(); g_au.shutdown(); g_r.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
