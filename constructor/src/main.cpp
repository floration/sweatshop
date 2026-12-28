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
struct Config { int volume, fullscreen, vsync, lines, outlines, fov; float sens; };
static Config cfg = { 80, 1, 1, 720, 1, 70, 1.0f };   // lines: how many rows of pixels the picture aims for, 0 for as many as the window has
static const int PIXELS[5] = { 270, 360, 540, 720, 0 }; static const char* PIXEL_NAME[5] = { "CHUNKY", "MEDIUM", "FINE", "SMALL", "FULL RESOLUTION" };
static int pixelIdx() { for (int k = 0; k < 5; k++) if (PIXELS[k] == cfg.lines) return k; return 3; }
static int linesFor(int l) { return l > 0 ? l : 4320; }   // 0: the full window resolution
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%sconstructor.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(fullscreen) I(vsync) I(outlines) I(fov) if (!strcmp(k, "pixels")) cfg.lines = atoi(v);   /* older files say "lines": left behind when the default got finer */ if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
#undef I
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.sens = clampf(cfg.sens, .2f, 3); cfg.lines = PIXELS[pixelIdx()]; cfg.fullscreen &= 1; cfg.vsync &= 1; cfg.outlines &= 1; cfg.fov = (int)clampf((float)cfg.fov, 50, 110);
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "volume %d\nfullscreen %d\nvsync %d\npixels %d\noutlines %d\nfov %d\nsens %.2f\n", cfg.volume, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.outlines, cfg.fov, cfg.sens); fclose(f); }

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
enum { T_LUMBER, T_SHEET, T_MASONRY, T_CONCRETE, T_STEEL, T_SLEDGE, T_SAW, T_TORCH, T_BOMB, T_MACHINE, T_GUN, T_COUNT };
static const char* TOOL_SHORT[T_COUNT] = { "LUMBER", "SHEETS", "MASONRY", "CONCRETE", "STEEL", "HAMMERS", "SAWS", "FIRE", "BOMBS", "MACHINES", "WEAPONS" };
// the weapons slot (the minus key). Bullets are hitscan; the slingshot stone and the rocket fly as projectiles
enum { WK_SLING, WK_RIFLE, WK_AUTO, WK_RPG, WK_COUNT };
struct WeaponDef { const char* name; const char* help; float cooldown, impulse, power, spread; bool hold; };
static const WeaponDef WEAPONS[WK_COUNT] = {
    { "SLINGSHOT", "LMB LOOSE A STEEL BALL (55 M/S). BREAKS WINDOWS, DENTS DRYWALL, ANNOYS EVERYTHING ELSE", 0.45f, 1.6f, 0.35f, 0, false },
    { "HUNTING RIFLE (.30-06)", "LMB FIRE. PUNCHES THROUGH GLASS, DRYWALL AND WOOD; CHIPS BLOCK AND CONCRETE; SPARKS OFF STEEL", 0.5f, 8.5f, 1.6f, 0, false },
    { "AUTOMATIC RIFLE", "HOLD LMB: 10 ROUNDS A SECOND. SHREDS GLASS AND DRYWALL, CHEWS AWAY AT MASONRY", 0.09f, 4.0f, 0.75f, 0.012f, true },
    { "ROCKET LAUNCHER (RPG)", "LMB FIRE A ROCKET: FLIES STRAIGHT AND BURSTS ON IMPACT LIKE 2 KG OF TNT", 1.6f, 0, 0, 0.004f, false } };
static int g_weapK = WK_RIFLE;
struct Tracer { vec3 a, b; float t; }; static std::vector<Tracer> g_tracers;
// each destruction slot holds several tools: the mouse wheel picks one
enum { HK_SLEDGE, HK_PRY, HK_JACK }; static const char* HAMMER_NAME[3] = { "10 LB SLEDGEHAMMER", "PRY BAR", "JACKHAMMER" };
enum { SK_CIRC, SK_CHAIN, SK_CUTOFF }; static const char* SAW_NAME[3] = { "CIRCULAR SAW", "CHAINSAW", "CUT-OFF SAW (ABRASIVE DISC)" };
enum { FK_TORCH, FK_FLAME, FK_MOLOTOV }; static const char* FIRE_NAME[3] = { "PROPANE TORCH", "FLAMETHROWER", "MOLOTOV COCKTAILS" };
struct BombDef { const char* name; float kg; int type; };   // type 0 stick-on TNT, 1 thrown dynamite, 2 thermite
static const BombDef BOMBS[] = { { "TNT CHARGE 0.1 KG", 0.1f, 0 }, { "TNT CHARGE 0.5 KG", 0.5f, 0 }, { "TNT CHARGE 2 KG", 2.0f, 0 }, { "TNT CHARGE 10 KG", 10.0f, 0 }, { "TNT CHARGE 50 KG", 50.0f, 0 }, { "TNT CHARGE 1,000 KG", 1000.0f, 0 }, { "TNT CHARGE 10,000 KG", 10000.0f, 0 },
    { "DYNAMITE STICKS (THROWN, 3 S FUSE)", 0.25f, 1 }, { "THERMITE (BURNS THROUGH STEEL)", 0, 2 } };
static const int NBOMBS = 9; static_assert(sizeof(BOMBS) / sizeof(BOMBS[0]) == NBOMBS, "count the charges");
enum { MK_DOZER, MK_CRANE, MK_EXCAVATOR, MK_TRUCK }; static const char* MACH_NAME[4] = { "BULLDOZER", "CRAWLER CRANE", "EXCAVATOR", "DUMP TRUCK" };
static int g_hammerK, g_sawK, g_fireK, g_bombK = 1;
static const char* machHelp(int k) {
    switch (k) { case MK_DOZER: return "W/S DRIVE   A/D STEER   E GET OUT"; case MK_CRANE: return "A/D SWING   W/S BOOM UP/DOWN   SPACE/CTRL HOIST UP/DOWN   E GET OUT";
    case MK_EXCAVATOR: return "WASD DRIVE   HOLD RMB: BUCKET TO WHERE YOU AIM   SPACE/CTRL LIFT   LMB BREAKER   E OUT"; default: return "W/S DRIVE   A/D STEER   RAM THINGS, HAUL DEBRIS IN THE BED   E GET OUT"; }
}
static int g_tool = T_LUMBER; static int g_slotItem[5] = { IT_2X4, IT_OSB, IT_CMU, IT_SLAB, IT_W8 };
static float g_len[NITEMS]; static int g_axis[NITEMS], g_roll[NITEMS];
static int g_mode = FM_NAILS, g_gridI = 1; static const float GRIDS[4] = { 0.5f, 4, 8, 16 }; static bool g_rebar;
static int g_machineKind = 0;
static bool g_paused, g_stress, g_slowmo; static int g_page, g_sel; static float g_time, g_shake, g_flash; static vec3 g_flashCol;
static char g_toast[160]; static float g_toastT; static int g_testClick = -1;   // the screenshot tour clicks menu entries through this
static void toast(const char* fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(g_toast, sizeof g_toast, fmt, a); va_end(a); g_toastT = 3.0f; }

struct Player { vec3 p, v; float yaw, pitch; bool ground, fly; float stepT, swingT; } g_pl;
static vec3 g_eye, g_fw, g_rt, g_up;

struct UndoRec { int piece; u32 serial; }; static std::vector<UndoRec> g_undo;
struct Charge { int piece = -1; u32 serial = 0; vec3 lp, pos; float kg = 1, fuse = 0; bool lit = false; int type = 0; float burn = 0; bool cut = false; }; static std::vector<Charge> g_charges;
struct Throw { int kind; vec3 p, v; float fuse, t; int piece; u32 serial; vec3 lp; bool stuck; }; static std::vector<Throw> g_throws;   // kind 0 dynamite, 1 molotov, 2 rocket, 3 slingshot ball
struct Pool { vec3 p; float t, r; }; static std::vector<Pool> g_pools;   // burning fuel on the ground
struct Machine { int kind; std::vector<int> pcs; std::vector<u32> ser; int ball; float slew, luff, rope; vec3 tip, tipPrev; vec3 tipL; float hamT; };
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
static int g_rot;     // quarter turns about that origin: 0 leaves the front of a building facing +z, 1 turns it to +x, 2 to -z, 3 to -x
static vec3 turnIn(float x, float y, float z) { switch (g_rot & 3) { case 1: return V(z, y, -x); case 2: return V(-x, y, -z); case 3: return V(-z, y, x); default: return V(x, y, z); } }
static vec3 atIn(float x, float y, float z) { return g_org + turnIn(x, y, z) * INCH; }
static int putIn(int item, float x0, float y0, float z0, float x1, float y1, float z1, int mode, bool rebar = false) {
    vec3 a = atIn(x0, y0, z0), b = atIn(x1, y1, z1); return putBox(item, vmin(a, b), vmax(a, b), mode, rebar);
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
static void clearSite();
// ---- helpers for the bigger sites (inches, around g_org)
struct Open { float u0, u1, y0, y1; bool glass; };   // a hole in a wall: along the wall, and up from the wall's bottom
// a 2x4 stud wall along x (ax 0) or z (ax 2), from a0 to a1, its inside face... from t0 to t0 + 3.5, standing on yb, H tall overall
static void studWall(int ax, float a0, float a1, float t0, float yb, float H, const Open* op, int nop) {
    auto box = [&](int it, float u0, float y0, float u1, float y1, float th0, float th1, int mode) { if (ax == 0) putIn(it, u0, y0, th0, u1, y1, th1, mode); else putIn(it, th0, y0, u0, th1, y1, u1, mode); };
    float t1 = t0 + 3.5f, yp = yb + 1.5f, ys = yb + H - 3.0f;
    // plates longer than a board are spliced. The pieces don't flex, so one 40' plate would carry a whole wall by itself and snap
    auto plate = [&](float y, float off) { const float len = a1 - a0; if (len <= 192) { box(IT_2X4, a0, y, a1, y + 1.5f, t0, t1, FM_NAILS); return; }
        float u = a0; for (float cut = a0 + off + 0.75f; ; cut += 80) { const bool end = cut > a1 - 40; box(IT_2X4, u, y, end ? a1 : cut, y + 1.5f, t0, t1, FM_NAILS); if (end) break; u = cut; } };
    plate(yb, 80);
    std::vector<float> st; for (float u = a0; u < a1 - 1.5f - 0.01f; u += 16) st.push_back(u); st.push_back(a1 - 1.5f);
    for (int i = 0; i < nop; i++) { std::vector<float> keep; for (float u : st) if (!(u + 1.5f > op[i].u0 - 1.5f && u < op[i].u1 + 1.5f)) keep.push_back(u); keep.push_back(op[i].u0 - 1.5f); keep.push_back(op[i].u1); st = keep; }
    std::sort(st.begin(), st.end());
    for (float u : st) box(IT_2X4, u, yp, u + 1.5f, ys, t0, t1, FM_NAILS);
    plate(ys, 96); plate(ys + 1.5f, 64);   // the splices of the two top layers staggered
    for (int i = 0; i < nop; i++) { const Open& o = op[i]; float y1 = yb + o.y1, y0 = yb + o.y0;
        if (y1 + 5.5f <= ys) { box(IT_2X6, o.u0, y1, o.u1, y1 + 5.5f, t0, t1, FM_NAILS);   // header, with cripple studs up to the plate
            if (ys - (y1 + 5.5f) > 1.0f) for (float u = o.u0; u < o.u1 - 0.1f; u += 12) { float uu = tmin(u, o.u1 - 1.5f); box(IT_2X4, uu, y1 + 5.5f, uu + 1.5f, ys, t0, t1, FM_NAILS); if (uu >= o.u1 - 1.5f) break; } }
        if (y0 > yp + 1.0f) box(IT_2X4, o.u0, y0 - 1.5f, o.u1, y0, t0, t1, FM_NAILS);
        if (o.glass) { float tm = t0 + 1.625f; box(IT_GLASS, o.u0, y0, (o.u0 + o.u1) * 0.5f, y1, tm, tm + 0.25f, FM_GLUE); box(IT_GLASS, (o.u0 + o.u1) * 0.5f, y0, o.u1, y1, tm, tm + 0.25f, FM_GLUE); } }
}
// 4' sheets over a wall face from a0 to a1, cut around the openings
static void sheathWall(int item, int ax, float a0, float a1, float y0, float y1, float t0, float t1, const Open* op, int nop, float yb) {
    for (float s = a0; s < a1 - 0.1f; s += 48) { float e = tmin(s + 48, a1); const Open* hit = 0; for (int i = 0; i < nop; i++) if (op[i].u1 > s && op[i].u0 < e) { hit = &op[i]; break; }
        if (hit) sheetRect(item, ax, s, e, y0, y1, t0, t1, FM_NAILS, true, hit->u0, hit->u1, yb + hit->y0, yb + hit->y1); else sheetRect(item, ax, s, e, y0, y1, t0, t1, FM_NAILS); }
}
static void buildTwoStory(vec3 o) {   // a 24' x 20' two-story stud house with a bearing wall down the middle and a block chimney
    g_org = o; putIn(IT_SLAB, 0, 0, 0, 288, 4, 240, FM_NAILS);
    const float H = 97.125f + 4.5f;   // plate, 92-5/8" studs, double top plate
    for (int fl = 0; fl < 2; fl++) { float yb = 4 + fl * (H + 10.0f);
        Open s1[3] = { { 40, 76, 0, 82, false }, { 128, 164, 36, 80, true }, { 216, 252, 36, 80, true } }; Open s2[3] = { { 40, 76, 36, 80, true }, { 128, 164, 36, 80, true }, { 216, 252, 36, 80, true } };
        Open n1[2] = { { 64, 100, 36, 80, true }, { 188, 224, 36, 80, true } }; Open e1[1] = { { 100, 136, 36, 80, true } };
        const Open* so = fl ? s2 : s1;
        studWall(0, 0, 288, 236.5f, yb, H, so, 3); studWall(0, 0, 288, 0, yb, H, n1, 2);
        studWall(2, 3.5f, 236.5f, 0, yb, H, 0, 0); studWall(2, 3.5f, 236.5f, 284.5f, yb, H, e1, 1);
        studWall(0, 3.5f, 284.5f, 118.25f, yb, H, 0, 0);   // the bearing wall down the middle
        sheathWall(IT_OSB, 0, -0.4375f, 288.4375f, yb + 1.5f, yb + H, 240, 240.4375f, so, 3, yb); sheathWall(IT_OSB, 0, -0.4375f, 288.4375f, yb + 1.5f, yb + H, -0.4375f, 0, n1, 2, yb);
        sheathWall(IT_OSB, 2, 0, 240, yb + 1.5f, yb + H, -0.4375f, 0, 0, 0, yb); sheathWall(IT_OSB, 2, 0, 240, yb + 1.5f, yb + H, 288, 288.4375f, e1, 1, yb);
        // floor / roof joists: 2x10 at 16" spanning onto the middle wall, plywood on top
        float yj = yb + H; for (int h = 0; h < 2; h++) for (int k = 0; k <= 18; k++) { float x = k == 18 ? 282.5f : 3.5f + k * 15.5f; float z0 = h ? 120 : 0, z1 = h ? 240 : 120; putIn(IT_2X10, x, yj, z0, x + 1.5f, yj + 9.25f, z1, FM_NAILS); }
        for (int s = 0; s < 6; s++) for (int r = 0; r < 3; r++) { float z0 = r * 96.0f, z1 = tmin(z0 + 96, 240.0f); putIn(IT_PLY, s * 48.0f, yj + 9.25f, z0, s * 48.0f + 48, yj + 10.0f, z1, FM_NAILS); } }
    // a block chimney up the east side, free standing beside the wall
    for (int c = 0; c < 30; c++) { float y = c * 8.0f, x0 = 296, z0 = 160; bool m = c & 1;
        if (!m) { putIn(IT_CMU, x0, y, z0, x0 + 16, y + 8, z0 + 8, FM_NAILS, true); putIn(IT_CMU, x0 + 16, y, z0, x0 + 24, y + 8, z0 + 16, FM_NAILS, true); putIn(IT_CMU, x0 + 8, y, z0 + 16, x0 + 24, y + 8, z0 + 24, FM_NAILS, true); putIn(IT_CMU, x0, y, z0 + 8, x0 + 8, y + 8, z0 + 24, FM_NAILS, true); }
        else { putIn(IT_CMU, x0, y, z0, x0 + 8, y + 8, z0 + 16, FM_NAILS, true); putIn(IT_CMU, x0 + 8, y, z0, x0 + 24, y + 8, z0 + 8, FM_NAILS, true); putIn(IT_CMU, x0 + 16, y, z0 + 8, x0 + 24, y + 8, z0 + 24, FM_NAILS, true); putIn(IT_CMU, x0, y, z0 + 16, x0 + 16, y + 8, z0 + 24, FM_NAILS, true); } }
}
static void buildOffice(vec3 o) {   // three stories of bolted steel: HSS 6x6 columns, W12 girders and beams, 6" reinforced slabs, a glass front
    g_org = o; const float BX = 240, BZ = 240; const int NX = 3, NZ = 2; float yb = 6;
    // spans between grid lines meet on the line; the outermost ones run 3" past it to cover the columns
    auto lo = [](int i, float B, float e) { return i * B - (i == 0 ? e : 0); }; auto hi = [](int i, int n, float B, float e) { return (i + 1) * B + (i == n - 1 ? e : 0); };
    for (int i = 0; i < NX; i++) for (int j = 0; j < NZ; j++) putIn(IT_SLAB6, lo(i, BX, 3), 0, lo(j, BZ, 3), hi(i, NX, BX, 3), 6, hi(j, NZ, BZ, 3), FM_NAILS, true);
    for (int st = 0; st < 3; st++) {
        g_jointOverride = J_BOLT;
        for (int i = 0; i <= NX; i++) for (int j = 0; j <= NZ; j++) putIn(IT_HSS6, i * BX - 3, yb, j * BZ - 3, i * BX + 3, yb + 120, j * BZ + 3, FM_NAILS);
        float yg = yb + 120;
        for (int i = 1; i < NX; i++) for (int j = 0; j < NZ; j++) { float z = (j + 0.5f) * BZ; putIn(IT_HSS6, i * BX - 3, yb, z - 3, i * BX + 3, yg + 12.25f, z + 3, FM_NAILS); }   // interior posts under the long beams
        for (int j = 0; j <= NZ; j++) for (int i = 0; i < NX; i++) putIn(IT_W12, lo(i, BX, 3), yg, j * BZ - 3.25f, hi(i, NX, BX, 3), yg + 12.25f, j * BZ + 3.25f, FM_NAILS);
        float yz = yg + 12.25f;
        for (int i = 0; i <= NX * 4; i++) for (int j = 0; j < NZ; j++) { float x = i * BX * 0.25f; x = clampf(x, 3.25f, NX * BX - 3.25f); putIn(IT_W12, x - 3.25f, yz, lo(j, BZ, 3), x + 3.25f, yz + 12.25f, hi(j, NZ, BZ, 3), FM_NAILS); }
        g_jointOverride = -1;
        float ys = yz + 12.25f;
        for (int i = 0; i < NX * 2; i++) for (int j = 0; j < NZ; j++) putIn(IT_SLAB6, lo(i, BX * 0.5f, 3), ys, lo(j, BZ, 3), hi(i, NX * 2, BX * 0.5f, 3), ys + 6, hi(j, NZ, BZ, 3), FM_NAILS, true);
        // a glass front on the south face, bay by bay, standing on this floor under the girder above
        for (int i = 0; i < NX; i++) for (int k = 0; k < 5; k++) { float w = (BX - 6) / 5, x0 = i * BX + 3 + k * w; putIn(IT_GLASS, x0, yb, NZ * BZ - 0.5f, x0 + w, yb + 119, NZ * BZ - 0.25f, FM_GLUE); }   // an inch of slack under the girder
        yb = ys + 6; }
}
static void buildTower(vec3 o) {   // a 16' square granite tower, 24' tall, with a door, arrow slits and battlements
    g_org = o; const float S = 192;
    for (int c = 0; c < 24; c++) { float y = c * 12.0f; bool ns = (c & 1) == 0;
        auto run = [&](int ax, float a0, float a1, float t0) { float u = a0; bool half = false;
            if (c % 4 >= 2) { half = true; }
            while (u < a1 - 0.1f) { float L = (half && u == a0) ? 12.0f : 24.0f; if (u + L > a1) L = a1 - u; if (L < 11.9f) break;
                bool south = ax == 0 && t0 > 100; bool door = south && ((c < 7 && u >= 72 && u < 108) || (c == 7 && u + L > 60 && u < 132)); bool slit = (c == 10 || c == 11 || c == 18 || c == 19) && u >= 84 && u + L <= 108;
                if (!door && !slit) { int it = L > 13 ? IT_STONE : IT_STONE12; if (ax == 0) putIn(it, u, y, t0, u + L, y + 12, t0 + 12, FM_NAILS); else putIn(it, t0, y, u, t0 + 12, y + 12, u + L, FM_NAILS); }
                u += L; } };
        if (ns) { run(0, 0, S, 0); run(0, 0, S, S - 12); run(2, 12, S - 12, 0); run(2, 12, S - 12, S - 12); }
        else { run(2, 0, S, 0); run(2, 0, S, S - 12); run(0, 12, S - 12, 0); run(0, 12, S - 12, S - 12); } }
    // an oak lintel over the door and a timber floor halfway up, on oak beams that sit in the walls' top course
    putIn(IT_OAK8, 60, 84, S - 12, 132, 96, S, FM_NAILS);
    for (int k = 0; k < 4; k++) { float y = 288; float x = 12 + k * 52.0f; if (x + 7.5f > S - 12) break; putIn(IT_OAK8, x, y, 0, x + 7.5f, y + 7.5f, S, FM_NAILS); }
    for (int k = 0; k < 4; k++) { float x0 = k * 48.0f; putIn(IT_PLY, x0, 295.5f, 0, x0 + 48, 296.25f, 96, FM_NAILS); putIn(IT_PLY, x0, 295.5f, 96, x0 + 48, 296.25f, S, FM_NAILS); }
    for (int k = 0; k < 8; k++) { float u = k * 24.0f; putIn(IT_STONE12, u, 296.25f, 0, u + 12, 308.25f, 12, FM_NAILS); putIn(IT_STONE12, u + 12, 296.25f, S - 12, u + 24, 308.25f, S, FM_NAILS); }
}
static void buildBarn(vec3 o) {   // a 30' x 40' pole barn: oak posts on piers, glulam beams, corrugated steel roof and siding, straw inside
    g_org = o; const float LX = 480, LZ = 360, PH = 144;
    float zs[2] = { 0, LZ - 7.5f };
    for (int i = 0; i <= 4; i++) for (int s = 0; s < 2; s++) { float x = tmin(i * 120.0f, LX - 7.5f); putIn(IT_PIER, x - 2.25f, 0, zs[s] - 2.25f, x + 9.75f, 12, zs[s] + 9.75f, FM_NAILS); putIn(IT_OAK8, x, 12, zs[s], x + 7.5f, 12 + PH, zs[s] + 7.5f, FM_NAILS); }
    float yb = 12 + PH;
    for (int s = 0; s < 2; s++) for (int h = 0; h < 2; h++) putIn(IT_GLULAM, h * 240.0f, yb, zs[s] + 1.2f, h * 240.0f + 240, yb + 12, zs[s] + 6.3f, FM_NAILS);
    float yc = yb + 12;
    for (int i = 0; i <= 4; i++) { float x = tmin(i * 120.0f, LX - 7.5f) + 1.2f; putIn(IT_GLULAM, x, yc, 0, x + 5.125f, yc + 12, LZ, FM_NAILS); }
    float yr = yc + 12; for (int b = 0; b < 4; b++) for (int r = 0; r < 14; r++) { float z0 = r * 26.0f, z1 = tmin(z0 + 26, LZ); float x0 = b * 120.0f + 1.2f, x1 = b == 3 ? LX : (b + 1) * 120.0f + 6.3f; if (b > 0) x0 += 5.125f; putIn(IT_CORR, x0, yr, z0, x1, yr + 0.75f, z1, FM_SCREWS); }
    // girts between the posts on the long sides, siding outside them
    for (int s = 0; s < 2; s++) { float zf = s ? LZ : 0; float zg0 = s ? LZ - 1.5f : 0, zg1 = s ? LZ : 1.5f;
        for (int i = 0; i < 4; i++) { float x0 = i * 120.0f + 7.5f, x1 = tmin((i + 1) * 120.0f, LX - 7.5f); for (int g = 0; g < 3; g++) { float y = 12 + 30 + g * 44.0f; putIn(IT_2X6, x0, y, zg0, x1, y + 5.5f, zg1, FM_NAILS); } }
        for (float x = 0; x < LX - 0.1f; x += 26) { float x1 = tmin(x + 26, LX); putIn(IT_CORR, x, 14, s ? zf : -0.75f, x1, 12 + PH, s ? zf + 0.75f : 0, FM_SCREWS); } }
    // straw stacked inside, three high
    for (int r = 0; r < 3; r++) for (int k = 0; k < 6; k++) { float x0 = 150 + k * 36.0f + (r & 1) * 18.0f, y0 = r * 14.0f; if (x0 + 36 > 380) continue; putIn(IT_STRAW, x0, y0, 120, x0 + 36, y0 + 14, 138, FM_NONE); putIn(IT_STRAW, x0, y0, 138, x0 + 36, y0 + 14, 156, FM_NONE); }
}
static void buildGarage(vec3 o) {   // a two-level parking deck: 12" columns, 12x18 beams, 6" slabs, all reinforced, jersey barriers on top
    g_org = o; const float B = 216; float yb = 12;
    for (int i = 0; i <= 3; i++) for (int j = 0; j <= 2; j++) putIn(IT_PIER, i * B - 24, 0, j * B - 24, i * B + 24, 12, j * B + 24, FM_NAILS, true);   // spread footings
    for (int lv = 0; lv < 2; lv++) {
        for (int i = 0; i <= 3; i++) for (int j = 0; j <= 2; j++) putIn(IT_COLUMN, i * B - 6, yb, j * B - 6, i * B + 6, yb + 108, j * B + 6, FM_NAILS, true);
        auto lo = [](int i, float b) { return i * b - (i == 0 ? 6.0f : 0.0f); }; auto hi = [](int i, int n, float b) { return (i + 1) * b + (i == n - 1 ? 6.0f : 0.0f); };
        for (int j = 0; j <= 2; j++) for (int i = 0; i < 3; i++) putIn(IT_BEAM, lo(i, B), yb + 108, j * B - 6, hi(i, 3, B), yb + 126, j * B + 6, FM_NAILS, true);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) putIn(IT_SLAB6, lo(i, B), yb + 126, lo(j, B), hi(i, 3, B), yb + 132, hi(j, 2, B), FM_NAILS, true);
        yb += 132; }
    for (int k = 0; k < 6; k++) { float x0 = k * 120.0f - 6; if (x0 + 120 > 3 * B + 6.1f) break; putIn(IT_JERSEY, x0, yb, -4, x0 + 120, yb + 32, 16, FM_NONE); putIn(IT_JERSEY, x0, yb, 2 * B - 16, x0 + 120, yb + 32, 2 * B + 4, FM_NONE); }
}
static void buildFactory(vec3 o) {   // tilt-up concrete walls, a steel and corrugated roof, and a 45' block smokestack
    g_org = o; const float LX = 480, LZ = 288, WH = 168;
    putIn(IT_FOOTING, -8, 0, -8, LX + 8, 12, 16, FM_NAILS); putIn(IT_FOOTING, -8, 0, LZ - 16, LX + 8, 12, LZ + 8, FM_NAILS);
    putIn(IT_FOOTING, -8, 0, 16, 16, 12, LZ - 16, FM_NAILS); putIn(IT_FOOTING, LX - 16, 0, 16, LX + 8, 12, LZ - 16, FM_NAILS);
    for (int k = 0; k < 5; k++) { float x0 = k * 96.0f; putIn(IT_CWALL, x0, 12, 0, x0 + 96, 12 + WH, 8, FM_NAILS, true); if (k != 2) putIn(IT_CWALL, x0, 12, LZ - 8, x0 + 96, 12 + WH, LZ, FM_NAILS, true); else putIn(IT_CWALL, x0, 12 + 120, LZ - 8, x0 + 96, 12 + WH, LZ, FM_NAILS, true); }
    for (int k = 0; k < 3; k++) { float z0 = 8 + k * 90.67f; putIn(IT_CWALL, 0, 12, z0, 8, 12 + WH, z0 + 90.67f, FM_NAILS, true); putIn(IT_CWALL, LX - 8, 12, z0, LX, 12 + WH, z0 + 90.67f, FM_NAILS, true); }
    float yr = 12 + WH; g_jointOverride = J_ANCHOR;
    for (int k = 0; k <= 5; k++) { float x = tmin(k * 96.0f, LX - 6.5f); putIn(IT_W12, x, yr, 0, x + 6.5f, yr + 12.25f, LZ, FM_NAILS); }
    g_jointOverride = -1;
    for (int b = 0; b < 5; b++) for (float z = 0; z < LZ - 0.1f; z += 26) { float x0 = b * 96.0f + (b ? 3.25f : 0), x1 = b == 4 ? LX : (b + 1) * 96.0f + 3.25f; putIn(IT_CORR, x0, yr + 12.25f, z, x1, yr + 13.0f, tmin(z + 26, LZ), FM_SCREWS); }
    // the stack: 24" square in pinwheel bond, grouted and reinforced
    float x0 = LX + 60, z0 = 100; putIn(IT_PIER, x0 - 12, 0, z0 - 12, x0 + 36, 12, z0 + 36, FM_NAILS, true);
    for (int c = 0; c < 66; c++) { float y = 12 + c * 8.0f; bool m = c & 1;
        if (!m) { putIn(IT_CMU, x0, y, z0, x0 + 16, y + 8, z0 + 8, FM_NAILS, true); putIn(IT_CMU, x0 + 16, y, z0, x0 + 24, y + 8, z0 + 16, FM_NAILS, true); putIn(IT_CMU, x0 + 8, y, z0 + 16, x0 + 24, y + 8, z0 + 24, FM_NAILS, true); putIn(IT_CMU, x0, y, z0 + 8, x0 + 8, y + 8, z0 + 24, FM_NAILS, true); }
        else { putIn(IT_CMU, x0, y, z0, x0 + 8, y + 8, z0 + 16, FM_NAILS, true); putIn(IT_CMU, x0 + 8, y, z0, x0 + 24, y + 8, z0 + 8, FM_NAILS, true); putIn(IT_CMU, x0 + 16, y, z0 + 8, x0 + 24, y + 8, z0 + 24, FM_NAILS, true); putIn(IT_CMU, x0, y, z0 + 16, x0 + 16, y + 8, z0 + 24, FM_NAILS, true); } }
}
static void buildShanty(vec3 o) {   // odd materials: an adobe hut, a sandbag ring, a straw bale shed, a glass block wall, a foam shack
    g_org = o;
    // adobe hut, 6' square, 5' of 4" courses, oak vigas and a plywood roof
    for (int c = 0; c < 15; c++) { float y = c * 4.0f; bool a = c & 1;
        auto run = [&](int ax, float a0, float a1, float t0) { float u = a0 + (a ? 7 : 0); if (a) { if (ax == 0) putIn(IT_ADOBE, a0, y, t0, a0 + 7, y + 4, t0 + 10, FM_NAILS); else putIn(IT_ADOBE, t0, y, a0, t0 + 10, y + 4, a0 + 7, FM_NAILS); }
            while (u < a1 - 0.1f) { float L = tmin(14.0f, a1 - u); bool sth = ax == 0 && t0 > 30; bool door = sth && ((c < 12 && u >= 21 && u + L <= 49) || ((c == 12 || c == 13) && u + L > 14 && u < 56)); if (!door) { if (ax == 0) putIn(IT_ADOBE, u, y, t0, u + L, y + 4, t0 + 10, FM_NAILS); else putIn(IT_ADOBE, t0, y, u, t0 + 10, y + 4, u + L, FM_NAILS); } u += L; } };
        if (!a) { run(0, 0, 72, 0); run(0, 0, 72, 62); run(2, 10, 62, 0); run(2, 10, 62, 62); } else { run(2, 0, 72, 0); run(2, 0, 72, 62); run(0, 10, 62, 0); run(0, 10, 62, 62); } }
    putIn(IT_OAK8, 14, 48, 62, 56, 56, 72, FM_NAILS);
    for (int k = 0; k < 4; k++) { float x = 2 + k * 21.0f; putIn(IT_4X4, x, 60, -6, x + 3.5f, 63.5f, 78, FM_NAILS); }
    putIn(IT_PLY, -4, 63.5f, -6, 44, 64.25f, 78, FM_NAILS); putIn(IT_PLY, 44, 63.5f, -6, 80, 64.25f, 78, FM_NAILS);
    // a sandbag ring, 8' across, six bags high
    for (int c = 0; c < 6; c++) { float y = c * 5.0f, X = 150, Z = 0, S = 100; bool a = c & 1;
        for (int k = 0; k < 4; k++) { float u = k * 24.0f + (a ? 12 : 0); if (u + 24 <= S) { putIn(IT_SANDBAG, X + u, y, Z, X + u + 24, y + 5, Z + 14, FM_NONE); if (!(u >= 36 && u <= 48)) putIn(IT_SANDBAG, X + u, y, Z + S - 14, X + u + 24, y + 5, Z + S, FM_NONE); } }
        for (int k = 0; k < 3; k++) { float u = 14 + k * 24.0f - (a ? 0 : 0); if (u + 24 <= S - 14 + 0.1f) { putIn(IT_SANDBAG, X, y, Z + u, X + 14, y + 5, Z + u + 24, FM_NONE); putIn(IT_SANDBAG, X + S - 14, y, Z + u, X + S, y + 5, Z + u + 24, FM_NONE); } } }
    // a straw bale shed: two walls of bales, a 2x6 and plywood roof
    for (int c = 0; c < 4; c++) { float y = c * 14.0f; bool a = c & 1;
        for (int k = 0; k < 4; k++) { float z0 = 150 + k * 36.0f + (a ? 18 : 0); if (z0 + 36 > 300.1f) continue; putIn(IT_STRAW, 0, y, z0, 18, y + 14, z0 + 36, FM_NONE); putIn(IT_STRAW, 90, y, z0, 108, y + 14, z0 + 36, FM_NONE); } }
    for (int k = 0; k < 7; k++) { float z = 150 + k * 22.0f; putIn(IT_2X6, -6, 56, z, 114, 61.5f, z + 1.5f, FM_NAILS); }
    putIn(IT_PLY, -6, 61.5f, 150, 42, 62.25f, 297, FM_NAILS); putIn(IT_PLY, 42, 61.5f, 150, 90, 62.25f, 297, FM_NAILS); putIn(IT_PLY, 90, 61.5f, 150, 114, 62.25f, 297, FM_NAILS);
    // a glass block wall on a footing
    putIn(IT_FOOTING, 160, 0, 200, 264, 12, 224, FM_NAILS); for (int c = 0; c < 9; c++) for (int k = 0; k < 12; k++) putIn(IT_GBLOCK, 164 + k * 8.0f, 12 + c * 8.0f, 210, 172 + k * 8.0f, 20 + c * 8.0f, 214, FM_NAILS, true);
    // a foam board and 2x4 shack
    { float X = 320, Z = 60;
      studWall(0, X, X + 96, Z, 0, 96, 0, 0); studWall(0, X, X + 96, Z + 92.5f, 0, 96, 0, 0); studWall(2, Z + 3.5f, Z + 92.5f, X, 0, 96, 0, 0); studWall(2, Z + 3.5f, Z + 92.5f, X + 92.5f, 0, 96, 0, 0);
      putIn(IT_FOAM, X, 1.5f, Z - 2, X + 48, 96, Z, FM_NAILS); putIn(IT_FOAM, X + 48, 1.5f, Z - 2, X + 96, 96, Z, FM_NAILS); putIn(IT_FOAM, X, 1.5f, Z + 96, X + 48, 96, Z + 98, FM_NAILS); putIn(IT_FOAM, X + 48, 1.5f, Z + 96, X + 96, 96, Z + 98, FM_NAILS);
      putIn(IT_FOAM, X + 96, 1.5f, Z, X + 98, 96, Z + 48, FM_NAILS); putIn(IT_FOAM, X + 96, 1.5f, Z + 48, X + 98, 96, Z + 96, FM_NAILS);
      for (int k = 0; k < 2; k++) putIn(IT_CORR, X - 4, 96, Z - 4 + k * 52.0f, X + 100, 96.75f, Z + 48 + k * 52.0f, FM_SCREWS); }
}
// ---- the big ones
struct Hole { float u0, u1, y0, y1; };
// a wall of blocks bl long and bh high in running bond along x (ax 0) or z (ax 2), cut around holes
static void blockWall(int item, int ax, float a0, float a1, float t0, float t1, float y0, int nc, float bl, float bh, const Hole* hs, int nh, bool grout) {
    for (int c = 0; c < nc; c++) { float y = y0 + c * bh, yt = y + bh; float u = a0;
        while (u < a1 - 0.1f) { float L = (u == a0 && (c & 1)) ? bl * 0.5f : bl; float e = tmin(u + L, a1); if (a1 - e < bl * 0.25f) e = a1;
            float segs[16][2]; int ns = 1; segs[0][0] = u; segs[0][1] = e;
            for (int h = 0; h < nh; h++) { const Hole& o = hs[h]; if (o.y0 >= yt - 0.01f || o.y1 <= y + 0.01f) continue;
                int n2 = 0; float out[16][2]; for (int s = 0; s < ns; s++) { float s0 = segs[s][0], s1 = segs[s][1]; if (o.u1 <= s0 || o.u0 >= s1) { out[n2][0] = s0; out[n2][1] = s1; n2++; continue; }
                    if (o.u0 > s0 && n2 < 15) { out[n2][0] = s0; out[n2][1] = o.u0; n2++; } if (o.u1 < s1 && n2 < 15) { out[n2][0] = o.u1; out[n2][1] = s1; n2++; } }
                ns = n2; for (int s = 0; s < ns; s++) { segs[s][0] = out[s][0]; segs[s][1] = out[s][1]; } }
            for (int s = 0; s < ns; s++) { if (segs[s][1] - segs[s][0] < 3.9f) continue; if (ax == 0) putIn(item, segs[s][0], y, t0, segs[s][1], yt, t1, FM_NAILS, grout); else putIn(item, t0, y, segs[s][0], t1, yt, segs[s][1], FM_NAILS, grout); }
            u = e; } }
}
static void buildHighRise(vec3 o) {   // ten stories of W14 columns, W24 girders, W12 beams, 6" slabs and an aluminum and glass curtain wall
    g_org = o; const float B = 288; const int N = 3, NS = 10; const float H = 144, E = 7.25f;
    auto lo = [&](int i, float b, float e) { return i * b - (i == 0 ? e : 0); }; auto hi = [&](int i, int n, float b, float e) { return (i + 1) * b + (i == n - 1 ? e : 0); };
    for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) putIn(IT_PIER, i * B - 72, 0, j * B - 72, i * B + 72, 24, j * B + 72, FM_NAILS, true);   // 12' square caps spread 2.3 MN per column into the soil
    for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) putIn(IT_SLAB6, lo(i, B, 72), 24, lo(j, B, 72), hi(i, N, B, 72), 30, hi(j, N, B, 72), FM_NAILS, true);
    float yb = 30;
    for (int s = 0; s < NS; s++) {
        // columns run the full story; girders frame into their sides, beams into the girders, all flush on top
        float yt = yb + H + 24.1f, yg = yb + H;
        g_jointOverride = J_MOMENT;
        for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) putIn(IT_W14, i * B - 7.25f, yb, j * B - 7, i * B + 7.25f, yt, j * B + 7, FM_NAILS);
        for (int j = 0; j <= N; j++) for (int i = 0; i < N; i++) putIn(IT_W24, i * B + 7.25f, yg, j * B - 4.5f, (i + 1) * B - 7.25f, yt, j * B + 4.5f, FM_NAILS);
        for (int i = 0; i <= N; i++) for (int j = 0; j < N; j++) putIn(IT_W24, i * B - 4.5f, yg, j * B + 7, i * B + 4.5f, yt, (j + 1) * B - 7, FM_NAILS);
        for (int i = 0; i < N; i++) for (int k = 1; k < 3; k++) for (int j = 0; j < N; j++) { float x = i * B + k * B / 3; putIn(IT_W12, x - 3.25f, yt - 12.25f, j * B + 4.5f, x + 3.25f, yt, (j + 1) * B - 4.5f, FM_NAILS); }
        g_jointOverride = -1;
        float ys = yt;
        // slab strips run across the beams (long way along x), 8' wide
        for (int i = 0; i < N; i++) for (int m = 0; m < N * 3; m++) putIn(IT_SLAB6, lo(i, B, 14) + 0.125f, ys, lo(m, B / 3, 14) + 0.125f, hi(i, N, B, 14) - 0.125f, ys + 6, hi(m, N * 3, B / 3, 14) - 0.125f, FM_NONE, true);   // precast, bearing on the steel
        // curtain wall: mullions every 8' anchored to the slab edges above and below, glass hung between them on structural silicone
        float top = ys - 0.5f; const float W = B / 3; (void)yg;   // a slip joint at the head, so the floor above can deflect
        for (int f = 0; f < 4; f++) { bool alongX = f < 2; float pl = (f & 1) ? N * B + 7.5f : -11.5f;   // outer plane, 4" deep
            for (int k = 0; k <= N * 3; k++) { float u = k * W; if (alongX) putIn(IT_MULLION, u - 1, yb, pl, u + 1, top, pl + 4, FM_NAILS); else putIn(IT_MULLION, pl, yb, u - 1, pl + 4, top, u + 1, FM_NAILS); }
            for (int k = 0; k < N * 3; k++) { float u0 = k * W + 1, u1 = (k + 1) * W - 1; if (s == 0 && (f == 1) && (k == 4)) continue;   // the lobby door
                float gp = pl + 1.875f, g0 = yb + 0.25f, g1 = top - 0.25f; if (alongX) putIn(IT_GLASS, u0, g0, gp, u1, g1, gp + 0.25f, FM_GLUE); else putIn(IT_GLASS, gp, g0, u0, gp + 0.25f, g1, u1, FM_GLUE); } }
        yb = ys + 6; }
}
static void buildCourthouse(vec3 o) {   // two tall stories of 12" limestone ashlar, slab floors, a marble portico and a copper roof
    g_org = o; const float LX = 864, LZ = 576, BL = 48, BH = 16; const int NC = 10;
    putIn(IT_FOOTING, -12, 0, -12, LX + 12, 12, 24, FM_NAILS, true); putIn(IT_FOOTING, -12, 0, LZ - 24, LX + 12, 12, LZ + 12, FM_NAILS, true);
    putIn(IT_FOOTING, -12, 0, 24, 24, 12, LZ - 24, FM_NAILS, true); putIn(IT_FOOTING, LX - 24, 0, 24, LX + 12, 12, LZ - 24, FM_NAILS, true);
    putIn(IT_FOOTING, 24, 0, 276, LX - 24, 12, 300, FM_NAILS, true);
    float yb = 12;
    for (int s = 0; s < 2; s++) {
        Hole hl[16]; int nh = 0;   // windows on the long walls (each with its lintel course), the doors
        // tall windows and doors run up to the floor slab, which spans over them
        for (int k = 0; k < 7; k++) { float u = 72 + k * 120.0f; if (s == 0 && k == 3) { hl[nh++] = { u - 12, u + 60, 0, 160 }; continue; } hl[nh++] = { u, u + 48, 32, 160 }; }
        Hole hn[16]; int nn = 0; for (int k = 0; k < 7; k++) { float u = 72 + k * 120.0f; hn[nn++] = { u, u + 48, 32, 160 }; }
        blockWall(IT_LIME, 0, 0, LX, 0, 12, yb, NC, BL, BH, hl, nh, false); blockWall(IT_LIME, 0, 0, LX, LZ - 12, LZ, yb, NC, BL, BH, hn, nn, false);
        Hole he[1] = { { 216, 264, 32, 160 } };
        blockWall(IT_LIME, 2, 12, LZ - 12, 0, 12, yb, NC, BL, BH, he, 1, false); blockWall(IT_LIME, 2, 12, LZ - 12, LX - 12, LX, yb, NC, BL, BH, he, 1, false);
        Hole hi2[2] = { { 192, 240, 0, 160 }, { 624, 672, 0, 160 } };
        blockWall(IT_LIME, 0, 12, LX - 12, 282, 294, yb, NC, BL, BH, hi2, 2, false);   // the bearing wall down the middle
        // hollow clay tile partitions in the back half
        blockWall(IT_TILE, 2, 294, LZ - 12, 430, 434, yb, 13, 12, 12, 0, 0, false);
        float yf = yb + NC * BH;
        for (int k = 0; k < 9; k++) for (int r = 0; r < 2; r++) putIn(IT_SLAB6, k * 96.0f, yf, r ? 288.0f : 0.0f, k * 96.0f + 96, yf + 6, r ? LZ : 288.0f, FM_NAILS, true);
        yb = yf + 6; }
    // a parapet, and copper over the roof
    blockWall(IT_LIME, 0, 0, LX, 0, 12, yb, 2, BL, BH, 0, 0, false); blockWall(IT_LIME, 0, 0, LX, LZ - 12, LZ, yb, 2, BL, BH, 0, 0, false);
    blockWall(IT_LIME, 2, 12, LZ - 12, 0, 12, yb, 2, BL, BH, 0, 0, false); blockWall(IT_LIME, 2, 12, LZ - 12, LX - 12, LX, yb, 2, BL, BH, 0, 0, false);
    for (int k = 0; k < 9; k++) for (int r = 0; r < 2; r++) { float x0 = tmax(12.0f, k * 96.0f), x1 = tmin(LX - 12, k * 96.0f + 95.75f), z0 = r ? 288.25f : 12.0f, z1 = r ? LZ - 12 : 288.0f; putIn(IT_COPPER, x0, yb, z0, x1, yb + 0.5f, z1, FM_SCREWS); }
    // the portico on the south front: marble columns of stacked drums, a concrete entablature, a slab roof, limestone steps
    float zc0 = -168, top = 12 + 2 * (NC * BH + 6); int nd = (int)((top - 12) / 24);
    for (int k = 0; k < 6; k++) { float x = 228 + k * 84.0f; putIn(IT_PIER, x - 6, 0, zc0 - 6, x + 30, 12, zc0 + 30, FM_NAILS, true);
        for (int d = 0; d < nd; d++) putIn(IT_DRUM, x, 12 + d * 24.0f, zc0, x + 24, 36 + d * 24.0f, zc0 + 24, FM_NAILS); }
    float ye = 12 + nd * 24.0f;
    putIn(IT_BEAM, 228, ye, zc0, 672, ye + 18, zc0 + 24, FM_NAILS, true); for (int k = 0; k < 2; k++) { float x = k ? 648.0f : 228.0f; putIn(IT_BEAM, x, ye, zc0 + 24, x + 24, ye + 18, 0, FM_NAILS, true); }
    putIn(IT_SLAB6, 216, ye + 18, zc0 - 12, 684, ye + 24, 0, FM_NAILS, true);
    for (int st = 0; st < 3; st++) putIn(IT_LIME, 204, st * 4.0f, zc0 - 60 + st * 16.0f, 696, st * 4.0f + 4, zc0 - 10, FM_NONE);
}
static void buildTimberTower(vec3 o) {   // six stories of cross-laminated timber, platform framed, with glulam posts and windows
    g_org = o; const float S = 384, T = 6.875f, WH = 120; const int NS = 6;
    putIn(IT_SLAB, -12, 0, -12, S + 12, 6, S + 12, FM_NAILS, true);
    float yb = 6;
    for (int s = 0; s < NS; s++) {
        // walls: four 96" panels a side, the middle two with a window (sill panel, header panel, glass)
        for (int f = 0; f < 4; f++) { bool ax = f < 2; float t0 = (f & 1) ? S - T : 0;
            for (int k = 0; k < 4; k++) { float u0 = k * 96.0f + (ax ? 0 : T), u1 = (k + 1) * 96.0f - (ax ? 0 : T); if (!ax) { u0 = k == 0 ? T : k * 96.0f; u1 = k == 3 ? S - T : (k + 1) * 96.0f; }
                auto put = [&](int it, float y0, float y1, float a, float b, float th0, float th1, int mode) { if (ax) putIn(it, a, y0, th0, b, y1, th1, mode); else putIn(it, th0, y0, a, th1, y1, b, mode); };
                if (k == 1 || k == 2) { put(IT_CLT, yb, yb + 36, u0, u1, t0, t0 + T, FM_SCREWS); put(IT_CLT, yb + 96, yb + WH, u0, u1, t0, t0 + T, FM_SCREWS);
                    put(IT_CLT, yb + 36, yb + 96, u0, u0 + 12, t0, t0 + T, FM_SCREWS); put(IT_CLT, yb + 36, yb + 96, u1 - 12, u1, t0, t0 + T, FM_SCREWS);
                    float tm = t0 + T * 0.5f - 0.125f; put(IT_GLASS, yb + 36, yb + 96, u0 + 12, u1 - 12, tm, tm + 0.25f, FM_GLUE); }
                else put(IT_CLT, yb, yb + WH, u0, u1, t0, t0 + T, FM_SCREWS); } }
        // a glulam post line down the middle carrying a glulam beam
        for (int k = 1; k < 4; k++) { float x = k * 96.0f; putIn(IT_GLULAM, x - 2.5625f, yb, S * 0.5f - 6, x + 2.5625f, yb + WH - 12, S * 0.5f + 6, FM_SCREWS); }
        putIn(IT_GLULAM, T, yb + WH - 12, S * 0.5f - 2.5625f, S - T, yb + WH, S * 0.5f + 2.5625f, FM_SCREWS);
        // floor: CLT panels spanning from the walls to the beam
        float yf = yb + WH; for (int k = 0; k < 4; k++) for (int r = 0; r < 2; r++) putIn(IT_CLT, k * 96.0f, yf, r ? S * 0.5f : 0.0f, k * 96.0f + 96, yf + T, r ? S : S * 0.5f, FM_SCREWS);
        yb = yf + T; }
}
static void buildLogCabin(vec3 o) {   // 20' x 14' of 10" pine logs, notched at the corners, a door and a plank roof
    g_org = o; const float LX = 240, LZ = 168, D = 10; putIn(IT_SLAB, -6, 0, -6, LX + 6, 4, LZ + 6, FM_NAILS);
    for (int c = 0; c < 10; c++) { float y = 4 + c * D; bool a = c & 1;
        float ex = a ? 0 : 6, ez = a ? 6 : 0;   // which pair runs past the corners this course
        bool door = c < 7;
        if (door) { putIn(IT_LOG, -ex, y, 0, 84, y + D, D, FM_NAILS); putIn(IT_LOG, 120, y, 0, LX + ex, y + D, D, FM_NAILS); } else putIn(IT_LOG, -ex, y, 0, LX + ex, y + D, D, FM_NAILS);
        putIn(IT_LOG, -ex, y, LZ - D, LX + ex, y + D, LZ, FM_NAILS);
        putIn(IT_LOG, 0, y, D, D, y + D, LZ - D, FM_NAILS); putIn(IT_LOG, LX - D, y, D, LX, y + D, LZ - D, FM_NAILS); (void)ez; }
    for (int k = 0; k < 6; k++) { float z = 10 + k * 28.0f; putIn(IT_LOG, -12, 104, z, LX + 12, 112, z + 8, FM_NAILS); }
    for (int k = 0; k < 6; k++) putIn(IT_1X6, -12, 112, -12 + k * 32.0f, LX + 12, 112.75f, -12 + k * 32.0f + 32, FM_NAILS);
}
#include "sites2.h"
#include "sites3.h"
#include "sites4.h"
#include "kit.h"
#include "sites5.h"
#include "sites6.h"
#include "sites7.h"
static const char* SITE_NAME[] = { "CONSTRUCTION YARD", "TWO-STORY HOUSE", "STEEL OFFICE BUILDING", "GRANITE KEEP", "DAIRY BARN", "PARKING DECK", "FACTORY AND SMOKESTACK", "SHANTY TOWN", "STEEL HIGH-RISE", "LIMESTONE COURTHOUSE", "TIMBER TOWER",
    "BRICK ROW HOUSES", "WATER TOWER", "TRUSS BRIDGE", "BRICK LIGHTHOUSE", "GRAIN TERMINAL", "BRICK CHURCH", "TRUCK STOP", "SUBURBAN STREET", "CASTLE", "AIRCRAFT HANGAR",
    "STEP PYRAMID", "GIANT BLOCK TOWERS", "GRANITE DOMINOES", "STADIUM", "BROADCAST TOWER", "MARBLE TEMPLE", "WAREHOUSE", "STRIP MALL", "TIMBER TRESTLE", "PANEL BLOCK APARTMENTS", "32-STORY SKYSCRAPER", "MIDRISE APARTMENTS", "102-STORY TOWER", "4,000-FOOT RADIO MAST", "THE BRAID: 800 STORIES", "BASALT: 800 STORIES", "EMPTY LOT" };
static const char* SITE_DESC[] = { "FIVE SMALL STRUCTURES TO PRACTICE ON, A TOWER CRANE, SCAFFOLDING, A HALF-BUILT HOUSE", "44' X 30' WITH A PORCH, A GARAGE, A CHIMNEY AND A SHED, FURNISHED", "FIVE STORIES OF STEEL FRAME BEHIND BRICK, FULL OF DESKS",
    "48' SQUARE, FOUR OAK FLOORS, TWO ROUND TOWERS", "110' LONG: OAK POSTS, A GLULAM ROOF, A LOFT OF STRAW, TWO SILOS", "FIVE LEVELS OF REINFORCED CONCRETE, MOSTLY FULL OF CARS", "A 120' TILT-UP HALL FULL OF MACHINES AND A 110' BRICK STACK",
    "ADOBE, SANDBAGS, STRAW, AND A CROWD OF TIN SHACKS", "SIXTEEN STORIES OF W14 / W24 STEEL BEHIND A GLASS CURTAIN WALL, FURNISHED",
    "LIMESTONE ASHLAR, A MARBLE PORTICO, COURTROOMS UNDER A COPPER DOME", "EIGHT FURNISHED STORIES OF CROSS-LAMINATED TIMBER, AND A PINE LOG LODGE",
    "SIX THREE-STORY BRICK HOUSES SHARING PARTY WALLS", "A WELDED STEEL TANK 105' UP ON FOUR BRACED LEGS", "THREE 100' STEEL TRUSS SPANS OVER A RIVER, WITH TRAFFIC ON THEM",
    "95' OF ROUND BRICK, A GLASS LANTERN AND THE KEEPER'S HOUSE", "EIGHT 95' CONCRETE SILOS, A 130' ELEVATOR TOWER AND A FREIGHT TRAIN", "AN 80' BRICK NAVE, STAINED GLASS, A SLATE ROOF, A TALL STEEPLE",
    "A STEEL CANOPY, EIGHT PUMPS, A STOCKED SHOP, A CAR WASH, TRUCKS", "SIX FURNISHED HOUSES, GARAGES, CARS AND PICKET FENCES", "FOUR ROUND TOWERS, 24' GRANITE WALLS, A GATEHOUSE, A GREAT HALL",
    "120' STEEL PORTAL FRAMES OVER AN AIRLINER, AND A CONTROL TOWER", "OVER 3,000 DRY-LAID STONE BLOCKS, A TEMPLE AND OBELISKS", "EIGHT TOWERS OF GLULAM BLOCKS, THE TALLEST 108', SOME ALREADY PULLED",
    "OVER 200 GRANITE SLABS ON END. KNOCK OVER THE FIRST ONE", "TWO GRANDSTANDS, A PRESS BOX, A SCOREBOARD AND LIGHT TOWERS", "A 200' STEEL LATTICE WITH DISHES, TWO SHELTERS AND A FENCE",
    "42 MARBLE DRUM COLUMNS UNDER A TILED ROOF, A STATUE INSIDE", "FOURTEEN LOADED STEEL RACKS UNDER ONE ROOF, FORKLIFTS, TRUCKS", "SIX STOCKED SHOPS BEHIND STOREFRONT GLASS, AND THEIR PARKING LOT",
    "OAK BENTS 40' HIGH AND 196' LONG WITH A STEAM TRAIN ON TOP", "NINE STORIES OF PRECAST PANELS, 54 FURNISHED APARTMENTS", "460' OF STEEL AND GLASS ON A CITY STREET. BRING A LOT OF TNT", "SEVEN FULL-SIZE STORIES, SIXTY-TWO FURNISHED APARTMENTS, STAIRS, AN ELEVATOR", "FULL SIZE: 1,450' OF STEEL AND LIMESTONE, A CITY BLOCK WIDE", "THREE QUARTERS OF A MILE OF STEEL LATTICE, 12' WIDE, HELD UP BY 36 CABLES", "10,000': THREE GLASS TOWERS TWISTED TOGETHER, SEVEN TOWNS HUNG BETWEEN THEM. BRING 10 TONS", "10,000': NINETEEN SIX-SIDED TOWERS PACKED SOLID, A SPIRAL STAIR OF GARDENS AND A WATERFALL", "NOTHING BUT DIRT" };
static const int NSITES = 38;
static_assert(sizeof(SITE_NAME) / sizeof(SITE_NAME[0]) == NSITES && sizeof(SITE_DESC) / sizeof(SITE_DESC[0]) == NSITES, "every site needs a name and a description"); static int g_site = 0;
static void buildSite(int k) {
    clearSite(); g_site = k;
    static void (*const BUILD[])() = { siteYard, siteHouse, siteOffices, siteKeep, siteBarn, siteDeck, siteFactory, siteShanty, siteHighRise, siteCourthouse, siteTimber, siteRows, siteWaterTower, siteBridge, siteLighthouse, siteSilos, siteChurch,
        siteGas, siteSuburb, siteCastle, siteHangar, sitePyramid, siteBlocks, siteDominoes, siteStadium, siteCell, siteTemple, siteWarehouse, siteMall, siteTrestle, siteFlats, siteSkyscraper, siteMidrise, siteTower, siteMast, siteBraid, siteBasalt };
    static_assert(sizeof(BUILD) / sizeof(BUILD[0]) == NSITES - 1, "one builder for each site but the empty lot"); if (k < NSITES - 1) BUILD[k]();
    if (giant()) g_bombK = 6; else if (BOMBS[g_bombK].kg > 500) g_bombK = 1;   // the 10,000 kg charges are for the two 800-story ones
    { bool green = false; for (const Pave& p : g_pave) if (p.kind == GK_GRASS || p.kind == GK_YELLOW || p.kind == GK_ASPHALT) green = true;   // a finished place with lawns, a street or a car park stands on grass, not on a building lot
        if (green) { Pave p = { -g_pad, -g_pad, g_pad, g_pad, GK_GRASS }; g_pave.insert(g_pave.begin(), p); g_groundQ.clear(); } }
    g_rot = 0; g_jointOverride = -1; recomputeTopology(); LOG("site %s: %d pieces, %d joints", SITE_NAME[k], (int)g_P.size(), (int)g_J.size());
}
static void resetPlayer() { g_pl.p = g_spawn; g_pl.v = V(0, 0, 0); g_pl.yaw = 0; g_pl.pitch = g_spawnPitch; g_pl.fly = false; }
static void clearParts();
static void clearSite() { clearWorld(); resetGround(); g_rot = 0; g_sr = 77; clearParts(); g_undo.clear(); g_charges.clear(); g_throws.clear(); g_tracers.clear(); g_pools.clear(); g_mach.clear(); g_inMach = -1; g_simTime = 0; g_sgrid.clear(); }
static void buildDemo() { buildSite(0); }

// ------------------------------------------------------------------ machines
static int machPiece(int kind, vec3 c, float ang, vec3 off, vec3 h, int look) {
    quat q = qaxis(V(0, 1, 0), ang); vec3 pos = c + qrot(q, off); int pi = addPiece(IT_MACHINE, MT_MACHINE, h, pos, q, false); g_P[pi].look = look; gridInsert(pi); (void)kind; return pi;
}
static void weldAll(const std::vector<int>& pcs) {
    for (size_t k = 1; k < pcs.size(); k++) { const Piece& A = g_P[pcs[0]]; const Piece& B = g_P[pcs[k]]; vec3 p = (A.pos + B.pos) * 0.5f, n = norm(B.pos - A.pos), t1, t2; basis(n, t1, t2); makeJoint(pcs[0], pcs[k], p, n, t1, t2, 0.5f, 0.5f, J_WELD); }
}
static bool spawnMachine(int kind, vec3 c, float yaw) {
    float ang = PI * 0.5f - yaw; Machine m; m.kind = kind; m.ball = -1; m.slew = yaw; m.luff = 0.85f; m.rope = 9; m.tipL = V(6, 1.0f, 0); m.hamT = 0; std::vector<int>& P = m.pcs;
    vec3 ext = kind == MK_DOZER ? V(3.2f, 3.3f, 3.2f) : kind == MK_TRUCK ? V(4.2f, 3.0f, 4.2f) : kind == MK_EXCAVATOR ? V(3.0f, 2.0f, 3.0f) : V(3.0f, 2.0f, 3.0f);
    if (overlapsAny(c + V(0, ext.y * 0.5f + 0.05f, 0), V(ext.x, ext.y * 0.5f, ext.z))) return false;
    if (kind == MK_EXCAVATOR || kind == MK_CRANE) for (size_t i = 0; i < g_mach.size(); i++) if (g_mach[i].kind == kind) { toast("ONLY ONE %s ON SITE: THE OLD ONE WAS REMOVED", MACH_NAME[kind]); for (int pi : g_mach[i].pcs) if (g_P[pi].alive) killPiece(pi); if (g_mach[i].ball >= 0) freeBody(g_mach[i].ball); g_mach.erase(g_mach.begin() + i); if (g_inMach == (int)i) g_inMach = -1; else if (g_inMach > (int)i) g_inMach--; break; }
    if (kind == MK_EXCAVATOR) {   // tracks and a deck; the house, boom and stick ride on top, the bucket is its own heavy body on the arm
        P.push_back(machPiece(2, c, ang, V(0, 1.05f, 0), V(1.5f, 0.22f, 1.2f), 1));
        P.push_back(machPiece(2, c, ang, V(0, 0.42f, 1.15f), V(2.1f, 0.42f, 0.38f), 2)); P.push_back(machPiece(2, c, ang, V(0, 0.42f, -1.15f), V(2.1f, 0.42f, 0.38f), 2));
    } else if (kind == MK_TRUCK) {   // a three-axle dump truck: chassis, cab, an open steel bed you can load
        P.push_back(machPiece(3, c, ang, V(0, 0.95f, 0), V(3.4f, 0.22f, 1.05f), 4));
        P.push_back(machPiece(3, c, ang, V(2.55f, 1.95f, 0), V(0.85f, 0.78f, 1.2f), 1)); P.push_back(machPiece(3, c, ang, V(3.05f, 2.25f, 0), V(0.38f, 0.38f, 1.22f), 3));
        P.push_back(machPiece(3, c, ang, V(-0.9f, 1.25f, 0), V(2.4f, 0.08f, 1.25f), 1));
        P.push_back(machPiece(3, c, ang, V(-0.9f, 1.85f, 1.19f), V(2.4f, 0.55f, 0.06f), 1)); P.push_back(machPiece(3, c, ang, V(-0.9f, 1.85f, -1.19f), V(2.4f, 0.55f, 0.06f), 1));
        P.push_back(machPiece(3, c, ang, V(1.44f, 1.95f, 0), V(0.06f, 0.65f, 1.25f), 1)); P.push_back(machPiece(3, c, ang, V(-3.24f, 1.7f, 0), V(0.06f, 0.4f, 1.13f), 1));
        float ax[3] = { 2.45f, -0.8f, -2.15f }; for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) P.push_back(machPiece(3, c, ang, V(ax[a], 0.52f, s * 1.08f), V(0.52f, 0.52f, 0.24f), 2));
    } else if (kind == MK_DOZER) {   // bulldozer, nose along local +x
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
    if (kind == MK_EXCAVATOR) {   // the bucket: a 1.5 t steel lump on the arm
        int bi = allocBody(); Body& b = g_B[bi]; float r = 0.42f; b.sphere = true; b.machine = true; b.radius = r; b.m = 1500; b.invM = 1 / b.m;
        float I = 0.4f * b.m * r * r; b.Il = M3(V(I, 0, 0), V(0, I, 0), V(0, 0, I)); b.invIl = minv(b.Il);
        quat q = qaxis(V(0, 1, 0), ang); b.x = c + V(0, 1.05f, 0) + qrot(q, m.tipL); b.v = b.w = V(0, 0, 0); updateBodyPieces(b); m.ball = bi;
    }
    if (kind == MK_CRANE) {   // the wrecking ball
        int bi = allocBody(); Body& b = g_B[bi]; float r = 0.45f; b.sphere = true; b.machine = true; b.radius = r; b.m = 7850 * 4.0f / 3.0f * PI * r * r * r; b.invM = 1 / b.m;
        float I = 0.4f * b.m * r * r; b.Il = M3(V(I, 0, 0), V(0, I, 0), V(0, 0, I)); b.invIl = minv(b.Il);
        vec3 piv = c + V(0, 3.0f, 0); m.tip = piv + dirFrom(m.slew, m.luff) * 20.0f; m.tipPrev = m.tip; b.x = m.tip - V(0, m.rope, 0); if (b.x.y < r + 0.05f) { m.rope = m.tip.y - r - 0.3f; b.x.y = r + 0.3f; }
        b.v = b.w = V(0, 0, 0); updateBodyPieces(b); m.ball = bi; g_rope.on = true; g_rope.body = bi; g_rope.tip = m.tip; g_rope.tipV = V(0, 0, 0); g_rope.len = m.rope;
    }
    g_mach.push_back(m); g_topoDirty = true; return true;
}
static bool machAlive(const Machine& m) { for (size_t k = 0; k < m.pcs.size(); k++) { const Piece& p = g_P[m.pcs[k]]; if (!p.alive || p.serial != m.ser[k]) return false; } return true; }
static int machOfPiece(int pi) { for (size_t i = 0; i < g_mach.size(); i++) for (int q : g_mach[i].pcs) if (q == pi) return (int)i; return -1; }
static void removeMachine(int i) { Machine& m = g_mach[i]; for (size_t k = 0; k < m.pcs.size(); k++) if (g_P[m.pcs[k]].alive && g_P[m.pcs[k]].serial == m.ser[k]) killPiece(m.pcs[k]); if (m.ball >= 0) { freeBody(m.ball); if (g_rope.body == m.ball) g_rope.on = false; if (g_grip.body == m.ball) g_grip.on = false; }
    if (g_inMach == i) g_inMach = -1; else if (g_inMach > i) g_inMach--; g_mach.erase(g_mach.begin() + i); g_drive.on = false; }

// ------------------------------------------------------------------ particles
enum { PK_DUST, PK_SMOKE, PK_FIRE, PK_SPARK, PK_CHIP, PK_SPRAY, PK_FLASH };
struct Part { vec3 p, v, col; float t, life, size, seed; int kind; };
static std::vector<Part> g_parts;
static void clearParts() { g_parts.clear(); }
static void spawn(int kind, vec3 p, vec3 v, float life, float size, vec3 col) { if (g_parts.size() >= (size > 8 ? 11000u : 8000u) || !finite3(p) || !finite3(v)) return; Part q; q.p = p; q.v = v; q.col = col; q.t = 0; q.life = life; q.size = size; q.seed = rnd(); q.kind = kind; g_parts.push_back(q); }
static vec3 dustCol(int m) { if (isGypsum(m)) return V(.92f, .91f, .88f); if (m == MT_ADOBE || m == MT_SANDBAG) return V(.7f, .58f, .42f); if (m == MT_STRAW) return V(.85f, .75f, .45f); if (m == MT_FOAM) return V(.7f, .82f, .95f); if (m == MT_STONE) return V(.72f, .7f, .68f); if (m == MT_BRICK) return V(.6f, .35f, .27f); if (isWoodish(m)) return V(.75f, .62f, .45f); if (m == MT_CONCRETE || m == MT_CMU) return V(.7f, .69f, .66f); return V(.6f, .6f, .6f); }
static void dustBurst(vec3 p, int m, int n, float sp, float size) { vec3 c = dustCol(m); for (int i = 0; i < n; i++) spawn(PK_DUST, p + rndDir() * 0.1f, rndDir() * sp * rnd(0.3f, 1) + V(0, 0.3f, 0), rnd(1.5f, 3.5f), size * rnd(0.6f, 1.2f), c * rnd(0.85f, 1.05f)); }
static void chipBurst(vec3 p, int m, int n, float sp) { vec3 c = m >= 0 && m < MT_COUNT ? MATS[m].col : V(.5f, .5f, .5f); for (int i = 0; i < n; i++) spawn(PK_CHIP, p, rndDir() * sp * rnd(0.3f, 1) + V(0, sp * 0.4f, 0), rnd(1.5f, 3.0f), rnd(0.012f, 0.035f) * (m == MT_GLASS ? 0.7f : 1.0f), c * rnd(0.8f, 1.1f)); }
static void sparkBurst(vec3 p, vec3 dir, int n, float sp) { for (int i = 0; i < n; i++) spawn(PK_SPARK, p, norm(dir + rndDir() * 0.7f) * sp * rnd(0.4f, 1.2f), rnd(0.3f, 0.9f), 0.015f, V(1.0f, 0.75f, 0.35f)); }
static void updateParts(float dt) {
    for (size_t i = 0; i < g_parts.size();) { Part& q = g_parts[i]; q.t += dt; if (q.t >= q.life) { q = g_parts.back(); g_parts.pop_back(); continue; }
        switch (q.kind) {
        case PK_DUST: q.v *= expf(-2.2f * dt); q.v.y += 0.12f * dt; q.size += dt * (q.size > 8 ? 7.0f : 0.35f); break;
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
static int hitSound(int m) { if (m < 0 || m == MT_STRAW || m == MT_SANDBAG || m == MT_FOAM || m == MT_FABRIC) return S_THUD; if (m == MT_GLASSBLOCK) return S_HIT_MASON; if (isWoodish(m) && !isGypsum(m)) return S_HIT_WOOD; if (isGypsum(m)) return S_HIT_DRYWALL; if (MATS[m].masonry || m == MT_CONCRETE) return S_HIT_MASON; if (m == MT_GLASS) return S_GLASS; return S_HIT_METAL; }
static void onEvent(const SimEvent& e) {
    switch (e.type) {
    case EV_IMPACT: { float g = clampf(log10f(e.mag + 1) * 0.28f - 0.25f, 0.05f, 1.2f); int s = hitSound(e.a); if (e.mag > 4000 && e.a != MT_GLASS) play(S_HIT_BIG, e.p, g * 0.8f); play(s, e.p, g * (s == S_GLASS ? 0.4f : 1.0f)); if (e.mag > 600 && e.a >= 0 && e.a != MT_MACHINE) dustBurst(e.p, e.a, 3, 0.8f, 0.15f); break; }
    case EV_JOINT: { int t = e.a; if (t == J_FILLET) { play(S_HIT_METAL, e.p, 0.7f, 0.5f); sparkBurst(e.p, V(0, 1, 0), 10, 2.5f); }
        else if (t == J_TAPE) play(S_RATTLE, e.p, 0.3f, 2.0f);
        else if (t == J_ADHESIVE || t == J_EPOXY) play(S_CRACK, e.p, 0.5f, t == J_EPOXY ? 0.9f : 1.2f);
        else if (isMechJoint(t)) { bool heavy = t == J_BOLT || t == J_THRUBOLT || t == J_LAGS || t == J_STRAP; play(heavy ? S_HIT_METAL : S_POP, e.p, 0.5f, heavy ? 0.6f : t == J_BRADS || t == J_STAPLES ? 1.5f : t == J_SPIKES ? 0.8f : 1.0f); } else if (t == J_MORTAR || t == J_CONCRETE || t == J_GROUNDCAST) { play(S_CCRACK, e.p, 0.6f, 1.3f); dustBurst(e.p, e.b, 4, 0.6f, 0.12f); } else if (t == J_GLUE) play(S_CRACK, e.p, 0.5f, 1.3f); break; }
    case EV_SNAP: { int m = e.a; if (isWoodish(m) && !isGypsum(m)) play(S_CRACK, e.p, 1.0f); else if (isGypsum(m)) play(S_HIT_DRYWALL, e.p, 0.9f, 0.8f); else if (isSteel(m)) play(S_HIT_METAL, e.p, 0.9f, 0.5f); else if (m == MT_GLASS) play(S_GLASS, e.p, 0.8f); else play(S_CCRACK, e.p, 1.0f);
        chipBurst(e.p, m, 10, 2.5f); if (m != MT_GLASS && !isSteel(m)) dustBurst(e.p, m, 6, 0.9f, 0.2f); break; }
    case EV_CREAK: { if (isWoodish(e.a)) play(S_CREAK, e.p, 0.45f, rnd(0.8f, 1.2f)); else if (isSteel(e.a)) play(S_CREAK, e.p, 0.4f, 0.5f); else { play(S_RATTLE, e.p, 0.3f, 0.7f); dustBurst(e.p, e.a, 2, 0.2f, 0.08f); } break; }
    case EV_SHATTER: { int m = e.a; if (m == MT_GLASS) play(S_GLASS, e.p, 1.0f); else if (isWoodish(m) && !isGypsum(m)) play(S_CRACK, e.p, 0.9f, 0.9f); else play(S_CRUMBLE, e.p, 0.9f);
        chipBurst(e.p, m, m == MT_GLASS ? 25 : 14, 3.0f); if (m != MT_GLASS) dustBurst(e.p, m, 10, 1.2f, 0.3f); break; }
    case EV_IGNITE: play(S_IGNITE, e.p, 0.6f); break;
    case EV_BURNOUT: play(S_RATTLE, e.p, 0.4f, 0.8f); for (int i = 0; i < 8; i++) spawn(PK_SMOKE, e.p + rndDir() * 0.2f, V(0, 0.5f, 0) + rndDir() * 0.3f, rnd(3, 6), 0.4f, V(.2f, .2f, .2f)); sparkBurst(e.p, V(0, 1, 0), 12, 2.0f); break;
    case EV_GUY: { const float g = clampf(1.4f - len(e.p - g_eye) * 0.0008f, 0.5f, 1.4f); g_au.at(S_HIT_METAL, norm(e.p - g_eye) * 6.0f, g_rt, g, 0.35f); g_au.at(S_RICO, norm(e.p - g_eye) * 6.0f, g_rt, g, 0.4f, 0.03f); sparkBurst(e.p, V(0, 1, 0), 40, 9); break; }   // a cable under fifteen tons of pull lets go: heard all over the field
    case EV_PLUME: { play(S_HIT_BIG, e.p, 1.2f, rnd(0.45f, 0.7f)); const vec3 c = V(.62f, .6f, .57f); for (int i = 0; i < 18; i++) { const float a = rnd() * 2 * PI; const vec3 d = V(cosf(a), 0, sinf(a)); spawn(PK_DUST, e.p + d * (e.mag * rnd(0.7f, 1.0f)) + V(0, rnd(-6, 10), 0), d * rnd(40, 420) + V(0, rnd(0, 110), 0), rnd(12, 26), rnd(24, 52), c * rnd(0.8f, 1.05f)); } break; }   // a whole story flattened: dust shoots out on every side
    case EV_CRUMBLE: { int m = e.a; if (m == MT_GLASS) { chipBurst(e.p, m, 8, 1.5f); } else { dustBurst(e.p, m, 3, 0.6f, 0.12f); chipBurst(e.p, m, 4, 1.5f); } break; }
    }
}

// ------------------------------------------------------------------ geometry
static std::vector<Vtx>* g_dv; static std::vector<Vtx> g_tv;   // opaque, and blended (drawn last)
static inline i8 sn(float x) { return (i8)clampf(x * 127.0f, -127, 127); }
static inline u8 cb(float x) { return (u8)clampf(x * 255.0f + 0.5f, 0, 255); }
static void quadV(const vec3* w, vec3 n, vec3 col, int m, u8 a, const vec3* l, int face, vec3 h, float seed) {
    static const int ix[6] = { 0, 1, 2, 0, 2, 3 }; std::vector<Vtx>* out = (m == 9 || m == 11 || m == 12 || m == 15) ? &g_tv : g_dv;
    for (int k = 0; k < 6; k++) { int i = ix[k]; Vtx v; v.x = w[i].x; v.y = w[i].y; v.z = w[i].z; v.nx = sn(n.x); v.ny = sn(n.y); v.nz = sn(n.z); v.a = a; v.r = cb(col.x); v.g = cb(col.y); v.b = cb(col.z); v.m = (u8)m;
        v.lx = l[i].x; v.ly = l[i].y; v.lz = l[i].z; v.face = (float)face; v.hx = h.x; v.hy = h.y; v.hz = h.z; v.seed = seed; out->push_back(v); }
}
static std::vector<Inst>* g_di;
static void emitBox(vec3 c, const mat3& Rm, vec3 h, vec3 col, int m, u8 a, float seed) {
    if (g_di && !(m == 9 || m == 11 || m == 12 || m == 15)) {   // opaque: one instance, the GPU builds the corners
        Inst q; q.cx = c.x; q.cy = c.y; q.cz = c.z; q.seed = seed; vec3 c0 = mcol(Rm, 0), c1 = mcol(Rm, 1), c2 = mcol(Rm, 2);
        q.r0[0] = c0.x; q.r0[1] = c0.y; q.r0[2] = c0.z; q.hx = h.x; q.r1[0] = c1.x; q.r1[1] = c1.y; q.r1[2] = c1.z; q.hy = h.y; q.r2[0] = c2.x; q.r2[1] = c2.y; q.r2[2] = c2.z; q.hz = h.z;
        q.r = cb(col.x); q.g = cb(col.y); q.b = cb(col.z); q.m = (u8)m; q.a = a; q.p0 = q.p1 = q.p2 = 0; g_di->push_back(q); return; }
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
    vec3 h = V(4000, 0.01f, 4000);
    auto q = [&](float x0, float z0, float x1, float z1, float y, vec3 col, int m) { vec3 w[4] = { V(x0, y, z0), V(x1, y, z0), V(x1, y, z1), V(x0, y, z1) }; vec3 l[4]; for (int k = 0; k < 4; k++) l[k] = V(w[k].x, w[k].z, 0); quadV(w, V(0, 1, 0), col, m, 0, l, 2, h, 0.1f); };
    const float P = g_pad; if (g_groundQ.empty()) layGround();
    const float U = giant() ? 24000.0f : colossal() ? 9000.0f : 1800.0f; q(-U, -U, U, U, -6, V(.33f, .47f, .2f), 14);   // under everything, so no crack shows the sky
    for (const GroundQ& g : g_groundQ) q(g.x0, g.z0, g.x1, g.z1, 0, GK_COL[g.kind], GK_MAT[g.kind]);
    // trees around the lot
    for (int i = 0; i < 60; i++) { float a = i * 2.399f, r = P * 1.42f + 4 + hashf(i, 1, 5) * 60; vec3 b = V(cosf(a) * r, 0, sinf(a) * r); float ht = 5 + hashf(i, 2, 5) * 6, tr = 0.18f + hashf(i, 3, 5) * 0.12f; if (groundKindAt(b.x, b.z) != GK_GRASS) continue;
        emitBox(b + V(0, ht * 0.35f, 0), mident(), V(tr, ht * 0.35f, tr), V(.36f, .27f, .19f), 21, 0, 0.2f);
        for (int k = 0; k < 3; k++) { float s = (1.8f + hashf(i, 4, 5) * 1.4f) * (1 - k * 0.25f); quat qq = qaxis(V(0, 1, 0), hashf(i, 10 + k, 5) * 3); emitBox(b + V(0, ht * 0.62f + k * s * 0.8f, 0), qmat(qq), V(s, s * 0.75f, s), V(.24f, .42f, .17f) * (0.85f + 0.3f * hashf(i, 20 + k, 5)), 20, 0, 0.1f * k); } }
}

static vec3 utilCol(float u) { if (u < 0.5f) return mix(V(.2f, .55f, 1.0f), V(.3f, .9f, .35f), u * 2); if (u < 0.85f) return mix(V(.3f, .9f, .35f), V(1.0f, .85f, .15f), (u - 0.5f) / 0.35f); return mix(V(1.0f, .85f, .15f), V(1.0f, .15f, .1f), clampf((u - 0.85f) / 0.3f, 0, 1)); }
static float pixelAt(float dist) { return dist * 2 * F.ty / (float)tmax(g_r.H, 1); }   // how wide one pixel is that far away
static void emitGuys() {   // cables hang in a slight curve; from far off they are kept about a pixel thick, or they would flicker
    auto seg = [](vec3 a, vec3 b, vec3 col) { vec3 m = (a + b) * 0.5f, ab = b - a; const float t = clampf(dot(g_eye - a, ab) / tmax(dot(ab, ab), 1e-6f), 0, 1), d = len(a + ab * t - g_eye), dm = len(m - g_eye); emitBeam(a, b, tmax(0.03f, pixelAt(tmin(dm, d * 3 + 20)) * 0.42f), col, 19); };
    for (const Guy& g : g_guys) { if (!g.alive) continue; vec3 a = endPt(g.e[0], true), b = endPt(g.e[1], true); const float sag = guySag(g, len(b - a)); const int n = 40; vec3 p = a; for (int k = 1; k <= n; k++) { vec3 q = guyAt(a, b, sag, (float)k / n); seg(p, q, V(.3f, .31f, .33f)); p = q; } }
    for (const Whip& w : g_whips) for (size_t k = 0; k + 1 < w.p.size(); k++) seg(w.p[k], w.p[k + 1], V(.3f, .31f, .33f));
}
static void emitPieces() {
    const bool big = colossal(); const float far2 = giant() ? 8000.0f * 8000.0f : big ? 4000.0f * 4000.0f : hugeSite() ? 1200.0f * 1200.0f : 300.0f * 300.0f;
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive) continue;
        vec3 hh = aabbHalf(p); vec3 d = p.pos - g_eye; float rr = len(hh); if (dot(d, g_fw) < -rr) continue; if (len2(d) > far2) continue;
        float seed = (p.seed % 997) / 1000.0f;
        if (p.item == IT_MACHINE) { int m = 13; vec3 col = V(.95f, .68f, .1f); u8 a = 0;
            if (p.look == 2) { m = 18; col = V(.16f, .16f, .17f); } else if (p.look == 3) { m = 9; col = V(.25f, .32f, .36f); a = 170; } else if (p.look == 4) { m = 8; col = V(.3f, .3f, .32f); } else if (p.look == 5) { m = 16; col = V(.08f, .08f, .08f); }
            emitBox(p.pos, p.R, p.h, col, m, a, seed); continue; }
        const MatInfo& M = MATS[p.mat]; int m = M.shader; const int tn = p.look & 31; vec3 col = tn > 0 && tn < TINT_COUNT ? TINTS[tn] : M.col; u8 a = 0;
        if (p.look >= 32) m = 40 + ((p.look >> 7) & 3) * 3 + ((p.look >> 5) & 3) - 1; else if (tn == TN_LEAF) m = 20;   // see dress() in sites5.h
        float v = (p.seed >> 10 & 255) / 255.0f; col = col * (0.92f + 0.14f * v);
        if (p.mat == MT_GLASS) a = 95;
        if (p.mat == MT_CONCRETE && p.wet > 0) a = cb(p.wet / WET_TIME);
        if (heatSoft(p.mat) && p.temp > 420) a = cb(clampf((p.temp - 420) / 600, 0, 1));
        if (p.mat == MT_GLASSBLOCK) a = 0;
        if (p.mat == MT_PARTITION && p.charr > 0) col = mix(col, V(.25f, .23f, .2f), p.charr);
        else if (M.flammable && p.mat != MT_DRYWALL) { if (p.burning) a = cb(0.45f + 0.55f * p.charr); col = mix(col, V(.09f, .07f, .06f), clampf(p.charr * 1.3f, 0, 0.92f)); }
        if (p.mat == MT_DRYWALL && p.charr > 0) col = mix(col, V(.35f, .32f, .28f), p.charr);
        if (g_stress) { m = 16; col = utilCol(p.util); a = 0; if (p.body >= 0) col = V(.45f, .45f, .47f); }
        if (big) { vec3 at = p.pos, h = p.h; mat3 R = p.R; if (p.sway) swayPose(p, at, R); const float dist = len(at - g_eye); if (dist > 150) { const float mn = 0.45f * pixelAt(dist); h = V(tmax(h.x, mn), tmax(h.y, mn), tmax(h.z, mn)); }
            if (p.item == IT_MULLION && p.look == TN_RED) { const float ph = fmodf(g_time * 0.6f, 1.0f), on = ph < 0.45f ? sinf(ph / 0.45f * PI) : 0; if (on > 0.02f && p.body < 0) emitBill(at, tmax(0.7f, 3.0f * pixelAt(dist)), V(1.0f, .12f, .06f) * (1.5f * on), 11, 0, 0); }   // the warning lights breathe
            emitBox(at, R, h, col, m, a, seed); continue; }
        emitBox(p.pos, p.R, p.h, col, m, a, seed); }
    for (size_t i = 0; i < g_B.size(); i++) { const Body& b = g_B[i]; if (b.alive && b.sphere) emitSphere(b.x, b.radius, V(.25f, .25f, .27f), 8); }
}
static void emitParts() {
    static std::vector<std::pair<float, int>> ord; ord.clear();   // far to near, so the blended puffs layer properly
    for (size_t i = 0; i < g_parts.size(); i++) { vec3 d = g_parts[i].p - g_eye; float z = dot(d, g_fw); if (!(z >= -1 && z < 1e6f)) continue; ord.push_back(std::make_pair(-z, (int)i)); }
    std::sort(ord.begin(), ord.end());
    for (const auto& oi : ord) { const Part& q = g_parts[oi.second]; float f = q.t / q.life;
        switch (q.kind) {
        case PK_DUST: emitBill(q.p, q.size, q.col, 12, cb(q.size > 8 ? 0.8f * (1 - f) * smooth(0, 0.04f, f) : 0.55f * (1 - f) * (1 - f)), q.seed); break;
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
    if (P.fly) { sp *= clampf(P.p.y / 25, 1, giant() ? 24.0f : colossal() ? 12.0f : 5.0f);   // faster the higher up you are
        vec3 v = wish * (sp * 2.2f); if (g_key[VK_SPACE]) v.y += sp * 1.5f; if (g_key[VK_CONTROL]) v.y -= sp * 1.5f; P.v = v; P.p += P.v * dt; if (P.p.y < 0) P.p.y = 0; }
    else {
        float acc = P.ground ? 40.0f : 8.0f; vec3 hv = V(P.v.x, 0, P.v.z), want = wish * sp; vec3 dv = want - hv; float dl = len(dv), mx = acc * dt; if (dl > mx) dv = dv * (mx / dl); P.v.x += dv.x; P.v.z += dv.z;
        if (P.ground && g_hit[VK_SPACE]) { P.v.y = 4.6f; P.ground = false; }
        P.v.y -= 17.0f * dt; P.p += P.v * dt;
        if (P.ground && len(hv) > 1.0f) { P.stepT -= dt * len(hv); if (P.stepT < 0) { P.stepT = 1.6f; g_au.ui(S_STEP, 0.12f, rnd(0.9f, 1.1f)); } }
    }
    bool gr = false; for (int it = 0; it < 3; it++) { float ys[3] = { 0.3f, 0.9f, 1.45f }; for (int s = 0; s < 3; s++) { vec3 c = P.p + V(0, ys[s], 0); bool g2 = false; pushSphere(c, 0.3f, P.v, g2); if (s == 0 && g2) gr = true; P.p = c - V(0, ys[s], 0); } }
    if (P.p.y <= 0) { P.p.y = 0; if (P.v.y < 0) P.v.y = 0; gr = true; } P.ground = gr && !P.fly;
    const float edge = tmax(300.0f, g_world); P.p.x = clampf(P.p.x, -edge, edge); P.p.z = clampf(P.p.z, -edge, edge);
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
    else if ((int)g_P.size() - (int)g_freeP.size() > MAX_ALIVE - 1500) { g_gh.ok = false; g_gh.why = "SITE IS FULL"; }
}
static void fastenSound(vec3 p) {
    switch (g_mode) {
    case FM_NAILS: play(S_NAIL, p, 0.7f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.6f, 1.05f, 0.16f); break;
    case FM_BRADS: play(S_NAIL, p, 0.35f, 1.9f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.3f, 1.9f, 0.08f); break;
    case FM_STAPLES: play(S_NAIL, p, 0.4f, 2.4f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.35f, 2.4f, 0.06f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.3f, 2.4f, 0.12f); break;
    case FM_SPIKES: play(S_NAIL, p, 0.9f, 0.7f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.8f, 0.72f, 0.22f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.8f, 0.74f, 0.44f); break;
    case FM_SCREWS: play(S_SCREW, p, 0.6f); break;
    case FM_LAGS: play(S_SCREW, p, 0.7f, 0.55f); break;
    case FM_THRUBOLT: play(S_SCREW, p, 0.6f, 0.45f); g_au.at(S_HIT_METAL, p - g_eye, g_rt, 0.3f, 1.6f, 0.5f); break;
    case FM_STRAPS: play(S_HIT_METAL, p, 0.35f, 1.5f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.5f, 1.2f, 0.12f); g_au.at(S_NAIL, p - g_eye, g_rt, 0.5f, 1.2f, 0.26f); break;
    case FM_WELD: play(S_IGNITE, p, 0.5f, 1.8f); sparkBurst(p, V(0, 1, 0), 24, 3.5f); break;
    case FM_TAPE: play(S_RATTLE, p, 0.3f, 1.7f); break;
    case FM_GLUE: case FM_ADHESIVE: case FM_EPOXY: play(S_POUR, p, 0.2f, 2.2f); break;
    default: break; }
}
static void placeSound(int it, vec3 p) {
    int m = ITEMS[it].mat;
    if (m == MT_CONCRETE) { play(S_POUR, p, 0.8f); return; } if (isSteel(m)) { play(S_PLACE_STEEL, p, 0.6f); return; } if (MATS[m].masonry) { play(S_PLACE_BLOCK, p, 0.7f); return; }
    if (m == MT_GLASS) { play(S_PLACE_SHEET, p, 0.5f, 1.4f); return; }
    play(ITEMS[it].slot == SLOT_SHEET ? S_PLACE_SHEET : S_PLACE_WOOD, p, 0.6f);
    fastenSound(p);
}

// ------------------------------------------------------------------ tools
static int g_sawP = -1; static u32 g_sawSer; static float g_sawProg, g_sawNeed, g_sawAt; static int g_sawAxis;
// cross-section cut per second (m2/s) for a circular saw; the other saws scale it
static float cutRate(int m) {
    switch (m) { case MT_DRYWALL: return 0.06f; case MT_OAK: return 0.012f; case MT_GLULAM: return 0.018f; case MT_STRAW: return 0.12f; case MT_FOAM: return 0.25f; case MT_SANDBAG: return 0.05f;
    case MT_METAL: return 0.004f; case MT_STONE: return 0.004f; case MT_ADOBE: return 0.02f; case MT_PLATE: return 0.004f; default: break; }
    if (isWoodish(m)) return 0.02f; if (MATS[m].masonry) return 0.006f; if (m == MT_CONCRETE) return 0.0035f; if (isSteel(m)) return 0.01f; return 1.0f;
}
static float sawMult(int k, int m) {
    bool hard = MATS[m].masonry || m == MT_CONCRETE || heatSoft(m) || m == MT_GLASS;
    if (k == SK_CHAIN) return hard ? 0.0f : m == MT_DRYWALL ? 1.5f : 5.0f;
    if (k == SK_CUTOFF) return hard ? (heatSoft(m) ? 3.0f : 4.0f) : 0.8f;
    return hard && m != MT_GLASS && !heatSoft(m) ? 0.6f : 1.0f;
}
static void detonate(Charge& c);
static int g_pryP = -1; static u32 g_prySer; static float g_pryT;
static bool pryable(int t) { return t == J_NAILS || t == J_SCREWS || t == J_GLUE || t == J_MORTAR || t == J_ANCHOR || t == J_BRADS || t == J_STAPLES || t == J_SPIKES || t == J_LAGS || t == J_STRAP || t == J_ADHESIVE || t == J_TAPE; }
static float pryTime(int t) {
    switch (t) { case J_TAPE: return 0.15f; case J_BRADS: return 0.2f; case J_STAPLES: return 0.3f; case J_NAILS: return 0.45f; case J_SPIKES: return 0.7f; case J_SCREWS: return 0.8f; case J_GLUE: return 0.9f;
    case J_MORTAR: return 1.1f; case J_ADHESIVE: return 1.3f; case J_STRAP: return 1.8f; case J_LAGS: return 2.0f; default: return 1.6f; }
}
static int pryTarget(const Piece& p) {   // the fastened joint of this piece nearest to where you aim
    int best = -1; float bd = 1e9f; for (int ji : p.joints) { const Joint& j = g_J[ji]; if (!j.alive || !pryable(j.type)) continue; vec3 jp, jn, t1, t2; jointWorld(j, jp, jn, t1, t2); float d = len2(jp - g_aimP); if (d < bd) { bd = d; best = ji; } }
    return best;
}
static void pryBar(float dt) {
    if (!g_mb[0] || g_aim < 0 || g_aimT > 2.5f || g_P[g_aim].item == IT_MACHINE) { g_pryP = -1; g_pryT = 0; return; }
    Piece& p = g_P[g_aim]; if (g_aim != g_pryP || p.serial != g_prySer) { g_pryP = g_aim; g_prySer = p.serial; g_pryT = 0; }
    int ji = pryTarget(p); if (ji < 0) { if (g_mbHit[0]) { g_au.ui(S_ERR, 0.3f); toast("NOTHING TO PRY OFF THERE (CAST, BOLTED OR JUST RESTING)"); } return; }
    g_pryT += dt; if (rnd() < dt * 6) play(S_CREAK, g_aimP, 0.35f, rnd(1.2f, 1.6f));
    if (g_pryT >= pryTime(g_J[ji].type)) { int t = g_J[ji].type; vec3 jp, jn, t1, t2; jointWorld(g_J[ji], jp, jn, t1, t2); breakJoint(ji, true); g_pryT = 0;
        p.kick = -g_fw * 0.6f + V(0, 0.4f, 0); p.kickT = 0.2f; g_urgent = true; play(t == J_MORTAR ? S_CCRACK : S_POP, jp, 0.8f, 1.2f); if (t == J_MORTAR) dustBurst(jp, p.mat, 4, 0.5f, 0.1f); }
}
static void jackhammer() {   // ~15 blows a second: chips a fist-sized chunk out of whatever it's on
    if (g_aim < 0 || g_aimT > 2.2f || g_P[g_aim].item == IT_MACHINE) return;
    int pi = carveChunk(g_aim, g_aimP, 0.14f, 0.22f); if (pi < 0 || !g_P[pi].alive) return; Piece& p = g_P[pi]; int m = p.mat;
    float dmg = MATS[m].masonry || m == MT_CONCRETE ? 0.9f : m == MT_GLASS ? 5.0f : heatSoft(m) ? 0.02f : isGypsum(m) || m == MT_FOAM ? 2.0f : 0.25f;
    p.hp -= dmg; vec3 F = g_fw * 4000.0f; p.Fh += F; p.Th += cross(g_aimP - p.pos, F); g_urgent = true;
    if (rnd() < 0.5f) play(hitSound(m), g_aimP, 0.35f, 1.6f); if (rnd() < 0.25f) play(S_RATTLE, g_aimP, 0.25f, 1.4f);
    if (!heatSoft(m)) dustBurst(g_aimP, m, 1, 0.5f, 0.06f); chipBurst(g_aimP, m, 1, 1.5f); if (heatSoft(m)) sparkBurst(g_aimP, g_aimN, 2, 3);
    g_shake = tmax(g_shake, 0.06f);
}
// the excavator's hydraulic breaker: hammers whatever the bucket is touching
static void breakerHit(vec3 at, float rad, float power) {
    std::vector<int> touch; vec3 r3 = V(rad, rad, rad); u32 st = newStamp();
    auto f = [&](int qi) { if (g_stamp[qi] == st) return; g_stamp[qi] = st; const Piece& q = g_P[qi]; if (!q.alive || q.item == IT_MACHINE) return; vec3 l = mtmul(q.R, at - q.pos); vec3 cl = V(clampf(l.x, -q.h.x, q.h.x), clampf(l.y, -q.h.y, q.h.y), clampf(l.z, -q.h.z, q.h.z)); if (len(l - cl) < rad) touch.push_back(qi); };
    g_sgrid.query(at - r3, at + r3, f); g_dgrid.query(at - r3, at + r3, f);
    for (int qi : touch) { if (!g_P[qi].alive) continue; vec3 l = mtmul(g_P[qi].R, at - g_P[qi].pos); const Piece& q0 = g_P[qi]; vec3 cp = q0.pos + q0.R * V(clampf(l.x, -q0.h.x, q0.h.x), clampf(l.y, -q0.h.y, q0.h.y), clampf(l.z, -q0.h.z, q0.h.z));
        int pi = carveChunk(qi, cp, 0.3f, 0.35f); if (pi < 0 || !g_P[pi].alive) continue; Piece& p = g_P[pi]; int m = p.mat;
        float dmg = (MATS[m].masonry || m == MT_CONCRETE ? 4.0f : m == MT_GLASS ? 20.0f : heatSoft(m) ? 0.3f : 2.5f) * power; p.hp -= dmg;
        vec3 d = p.pos - at; vec3 F = (len2(d) > 1e-6f ? norm(d) : V(0, -1, 0)) * (60e3f * power); p.Fh += F; p.Th += cross(cp - p.pos, F); if (p.body >= 0) { wakeBody(p.body); g_B[p.body].v += norm(F) * tmin(3.0f, 300.0f * g_B[p.body].invM); }
        play(hitSound(m), cp, 0.7f, 0.8f); chipBurst(cp, m, 3, 2.5f); if (!heatSoft(m)) dustBurst(cp, m, 2, 0.8f, 0.15f); else sparkBurst(cp, -F, 4, 3); }
    if (touch.empty()) play(S_HIT_METAL, at, 0.25f, 1.5f);
    g_urgent = true; g_shake = tmax(g_shake, 0.08f);
}
static void flamethrower(float dt) {
    g_au.torchK = 1.4f; vec3 tip = g_eye + g_fw * 0.7f - g_up * 0.2f + g_rt * 0.15f;
    for (int i = 0; i < 4; i++) spawn(PK_FIRE, tip + g_fw * rnd(0.3f, 1.5f), g_fw * rnd(11, 16) + rndDir() * 1.2f + V(0, rnd(0, 1.5f), 0), rnd(0.35f, 0.7f), rnd(0.08f, 0.18f), V(1, 1, 1));
    if (rnd() < dt * 20) spawn(PK_SMOKE, g_eye + g_fw * rnd(4, 8), V(0, 1, 0) + rndDir() * 0.4f, rnd(2, 4), 0.3f, V(.15f, .14f, .13f));
    for (size_t i = 0; i < g_P.size(); i++) { Piece& p = g_P[i]; if (!p.alive || p.item == IT_MACHINE) continue; vec3 d = p.pos - g_eye; float z = dot(d, g_fw); if (z < 0.3f || z > 9) continue;
        float off = len(d - g_fw * z); if (off > 0.25f * z + len(aabbHalf(p)) * 0.6f + 0.3f) continue; heatPiece((int)i, 520 * dt * (1 - z / 11)); }
}
static void throwIt(int kind) {   // dynamite (0) or a molotov (1), lobbed from the hand
    if (g_throws.size() >= 16) { g_au.ui(S_ERR, 0.3f); return; }
    Throw t; t.kind = kind; t.p = g_eye + g_fw * 0.5f + g_rt * 0.2f - g_up * 0.1f; t.v = g_fw * (kind ? 13.0f : 15.0f) + V(0, 2.5f, 0) + g_pl.v; t.fuse = kind ? 0 : 3.0f; t.t = 0; t.piece = -1; t.serial = 0; t.lp = V(0, 0, 0); t.stuck = false;
    g_throws.push_back(t); play(S_SWING, t.p, 0.4f, kind ? 0.9f : 1.2f); if (!kind) play(S_IGNITE, t.p, 0.3f, 1.8f);
}
static void molotovBurst(vec3 p) {
    play(S_GLASS, p, 0.8f, 1.1f); play(S_IGNITE, p, 1.0f, 0.7f); chipBurst(p, MT_GLASS, 8, 2.0f);
    for (int i = 0; i < 40; i++) spawn(PK_FIRE, p + rndDir() * 0.3f, rndDir() * 3 + V(0, 2.5f, 0), rnd(0.4f, 1.0f), rnd(0.15f, 0.35f), V(1, 1, 1));
    for (size_t i = 0; i < g_P.size(); i++) { Piece& q = g_P[i]; if (!q.alive) continue; vec3 l = mtmul(q.R, p - q.pos); vec3 cl = V(clampf(l.x, -q.h.x, q.h.x), clampf(l.y, -q.h.y, q.h.y), clampf(l.z, -q.h.z, q.h.z)); if (len(l - cl) < 1.6f) heatPiece((int)i, 420); }
    Pool pl; pl.p = V(p.x, tmax(0.02f, p.y), p.z); pl.t = 12; pl.r = 1.2f; g_pools.push_back(pl);
}
// a bullet or a slingshot ball arriving at piece pi: momentum J (N s) along dir, damage scaled by power
static void projectileHit(int pi, vec3 at, vec3 n, vec3 dir, float J, float power) {
    Piece& p = g_P[pi]; int m = p.mat;
    if (p.item == IT_MACHINE) { sparkBurst(at, n, 6, 4); play(S_HIT_METAL, at, 0.5f, 1.6f); if (rnd() < 0.5f) play(S_RICO, at, 0.5f, rnd(0.8f, 1.2f)); return; }
    if (m == MT_GLASS) { emit(EV_SHATTER, p.pos, p.mass, m, 0); shatterPiece(pi, dir * 2.0f, 0.5f); g_urgent = true; return; }
    float dmg = power * (isGypsum(m) || m == MT_FOAM ? 7.0f : MATS[m].masonry || m == MT_CONCRETE ? 1.0f : heatSoft(m) ? 0.06f : 2.5f);
    p.hp -= dmg;
    if (p.body >= 0) { Body& b = g_B[p.body]; wakeBody(p.body); b.v += dir * (J * b.invM); b.w += b.invIw * cross(at - b.x, dir * J); }
    else { vec3 F = dir * (J / 0.005f); p.Fh += F; p.Th += cross(at - p.pos, F); g_urgent = true; }
    if (heatSoft(m)) { sparkBurst(at, n, 8, 4); play(S_HIT_METAL, at, 0.35f, 1.7f); if (rnd() < 0.4f) play(S_RICO, at, 0.5f, rnd(0.8f, 1.25f)); }
    else { play(hitSound(m), at, 0.45f, 1.5f); chipBurst(at, m, 3, 3.0f); dustBurst(at, m, 1, 0.6f, 0.06f);
        // masonry and concrete come away in fistfuls now and then
        if ((MATS[m].masonry || m == MT_CONCRETE) && rnd() < 0.12f * power && (int)g_P.size() - (int)g_freeP.size() < MAX_ALIVE - 1500) { int c = carveChunk(pi, at, 0.06f, 0.09f); if (c >= 0 && g_P[c].alive) { emit(EV_CRUMBLE, g_P[c].pos, pieceVol(g_P[c]), m, 0); killPiece(c); } } }
}
static void fireWeapon() {
    const WeaponDef& w = WEAPONS[g_weapK]; vec3 dir = norm(g_fw + (g_rt * rnd(-1, 1) + g_up * rnd(-1, 1)) * w.spread);
    vec3 muzzle = g_eye + g_fw * 0.6f + g_rt * 0.14f - g_up * 0.12f;
    if (g_weapK == WK_SLING || g_weapK == WK_RPG) {
        if (g_throws.size() >= 24) { g_au.ui(S_ERR, 0.3f); return; }
        Throw t; t.kind = g_weapK == WK_RPG ? 2 : 3; t.p = muzzle; t.v = dir * (t.kind == 2 ? 75.0f : 55.0f) + g_pl.v; t.fuse = 0; t.t = 0; t.piece = -1; t.serial = 0; t.lp = V(0, 0, 0); t.stuck = false; g_throws.push_back(t);
        if (t.kind == 2) { play(S_LAUNCH, muzzle, 1.0f, 1.0f); g_shake = tmax(g_shake, 0.3f); for (int i = 0; i < 16; i++) spawn(PK_SMOKE, g_eye - g_fw * rnd(0.3f, 1.5f) + g_rt * 0.14f, -g_fw * rnd(2, 6) + rndDir() * 0.8f, rnd(1.5f, 3), 0.25f, V(.6f, .58f, .55f)); }
        else play(S_SLING, muzzle, 0.6f, rnd(0.9f, 1.1f));
        return; }
    // a bullet: the first thing on the line takes it
    float th; vec3 n; int hp = rayPieces(muzzle, dir, 400, th, n, true);
    { float gt, at; int gi = g_guys.empty() ? -1 : rayGuy(muzzle, dir, hp >= 0 ? th : 400.0f, 0.1f, gt, at); if (gi >= 0) { vec3 p = muzzle + dir * gt; sparkBurst(p, -dir, 14, 5); play(S_HIT_METAL, p, 0.6f, 1.4f); if ((g_guys[gi].hp -= 1) <= 0) cutGuy(gi, at); } }
 float tg = dir.y < -1e-4f ? -muzzle.y / dir.y : 1e9f; vec3 end;
    if (hp >= 0 && th < tg) { end = muzzle + dir * th; projectileHit(hp, end, n, dir, w.impulse, w.power); }
    else if (tg < 400) { end = muzzle + dir * tg; chipBurst(end, -1, 3, 2.0f); spawn(PK_DUST, end, V(0, 1, 0) + rndDir() * 0.5f, 1.2f, 0.12f, V(.55f, .47f, .37f)); }
    else end = muzzle + dir * 400;
    Tracer tr = { muzzle + dir * 0.4f, end, 0.06f }; g_tracers.push_back(tr);
    play(S_SHOT, muzzle, g_weapK == WK_AUTO ? 0.7f : 1.0f, g_weapK == WK_AUTO ? rnd(1.05f, 1.15f) : rnd(0.95f, 1.0f));
    // a small flash at the muzzle, off to the lower right; the smoke drifts away from the line of sight
    spawn(PK_FLASH, muzzle + g_fw * 0.3f, V(0, 0, 0), 0.03f, 0.05f, V(1, 1, 1)); if (rnd() < 0.4f) spawn(PK_SMOKE, muzzle + g_fw * 0.4f + g_rt * 0.1f, g_rt * 0.4f + V(0, 0.4f, 0), rnd(0.4f, 0.8f), 0.025f, V(.7f, .7f, .7f));
    g_pl.pitch = clampf(g_pl.pitch + (g_weapK == WK_AUTO ? 0.004f : 0.015f), -1.5f, 1.5f); g_shake = tmax(g_shake, g_weapK == WK_AUTO ? 0.04f : 0.09f);
}
static void updateThrows(float dt) {
    for (size_t i = 0; i < g_tracers.size();) { g_tracers[i].t -= dt; if (g_tracers[i].t <= 0) { g_tracers.erase(g_tracers.begin() + i); continue; } i++; }
    for (size_t i = 0; i < g_throws.size();) { Throw& t = g_throws[i]; t.t += dt; bool kill = false;
        if (t.kind == 0) { t.fuse -= dt; if (rnd() < dt * 40) spawn(PK_SPARK, t.p, rndDir() * 0.8f + V(0, 0.5f, 0), 0.3f, 0.01f, V(1, .8f, .4f)); }
        if (t.stuck) { if (t.piece >= 0) { const Piece& q = g_P[t.piece]; if (q.alive && q.serial == t.serial) t.p = q.pos + q.R * t.lp; else { t.piece = -1; t.stuck = false; t.v = V(0, 0, 0); } } }
        else { vec3 np = t.p + t.v * dt; t.v += GRAV * (t.kind == 2 ? 0.08f : 1.0f) * dt; vec3 d = np - t.p; float L = len(d); float th; vec3 n; int hp = L > 1e-5f ? rayPieces(t.p, d / L, L + 0.05f, th, n, true) : -1;
            if (t.kind == 2) { for (int k = 0; k < 3; k++) spawn(PK_SMOKE, t.p - d * (k / 3.0f), rndDir() * 0.3f + V(0, 0.2f, 0), rnd(1.5f, 3.0f), 0.12f, V(.75f, .73f, .7f)); spawn(PK_FIRE, t.p - norm(t.v) * 0.3f, -t.v * 0.05f, 0.08f, 0.1f, V(1, 1, 1)); }
            if (t.kind == 2 && hp < 0 && !g_guys.empty() && L > 1e-5f) { float gt, at; if (rayGuy(t.p, d / L, L, 0.15f, gt, at) >= 0) { Charge c; c.kg = 2.0f; c.pos = t.p + d / L * gt; c.type = 0; c.piece = -1; g_throws.erase(g_throws.begin() + i); detonate(c); continue; } }
            bool ground = hp < 0 && np.y < 0.03f;
            if ((hp >= 0 || ground) && t.kind >= 2) { vec3 at = hp >= 0 ? t.p + d / L * th + n * 0.05f : V(np.x, 0.05f, np.z); kill = true;
                if (t.kind == 2) { Charge c; c.kg = 2.0f; c.pos = at; c.type = 0; c.piece = -1; detonate(c); }
                else if (hp >= 0) { vec3 v = t.v; projectileHit(hp, at, n, len2(v) > 1e-6f ? norm(v) : g_fw, 0.067f * len(v), WEAPONS[WK_SLING].power); }
                else { chipBurst(at, -1, 2, 1.0f); play(S_THUD, at, 0.2f, 2.0f); } }
            else if (hp >= 0) { vec3 at = t.p + d / L * th + n * 0.03f; if (t.kind == 1) { molotovBurst(at); kill = true; } else { const Piece& q = g_P[hp]; t.stuck = true; t.p = at; t.piece = hp; t.serial = q.serial; t.lp = mtmul(q.R, at - q.pos); play(S_THUD, at, 0.3f, 1.6f); } }
            else if (np.y < 0.03f) { if (t.kind == 1) { molotovBurst(V(np.x, 0.03f, np.z)); kill = true; } else { t.p = V(np.x, 0.03f, np.z); t.stuck = true; t.piece = -1; play(S_THUD, t.p, 0.25f, 1.8f); } }
            else t.p = np; }
        if (t.kind == 0 && t.fuse <= 0) { vec3 p = t.p; g_throws.erase(g_throws.begin() + i); Charge c; c.kg = 0.25f; c.pos = p; c.type = 0; c.piece = -1; detonate(c); continue; }
        if (kill || t.t > 20) { g_throws.erase(g_throws.begin() + i); continue; }
        i++; }
    for (size_t i = 0; i < g_pools.size();) { Pool& pl = g_pools[i]; pl.t -= dt; if (pl.t <= 0) { g_pools.erase(g_pools.begin() + i); continue; }
        float k = tmin(1.0f, pl.t / 3); if (rnd() < dt * 30 * k) spawn(PK_FIRE, pl.p + V(rnd(-1, 1) * pl.r, 0.05f, rnd(-1, 1) * pl.r), V(0, rnd(0.8f, 1.8f), 0), rnd(0.4f, 0.9f), rnd(0.12f, 0.3f), V(1, 1, 1));
        if (rnd() < dt * 5 * k) spawn(PK_SMOKE, pl.p + V(0, 1.2f, 0), V(rnd(-.2f, .2f), 1.2f, rnd(-.2f, .2f)), rnd(4, 7), 0.4f, V(.12f, .11f, .1f));
        vec3 r3 = V(pl.r + 0.3f, 1.5f, pl.r + 0.3f); u32 st = newStamp();
        auto f = [&](int qi) { if (g_stamp[qi] == st) return; g_stamp[qi] = st; if (g_P[qi].alive) heatPiece(qi, 160 * dt * k); };
        g_sgrid.query(pl.p - r3, pl.p + r3, f); g_dgrid.query(pl.p - r3, pl.p + r3, f); i++; }
}
static float thermiteBurn(Charge& c, float dt) {   // returns true while burning; cuts through what it sits on after 5 s
    c.burn += dt; vec3 p = c.pos; g_au.torchK = tmax(g_au.torchK, 0.8f);
    for (int i = 0; i < 4; i++) spawn(PK_SPARK, p, rndDir() * rnd(1, 4) + V(0, 2, 0), rnd(0.3f, 0.8f), 0.015f, V(1, .95f, .8f));
    if (rnd() < dt * 12) spawn(PK_SMOKE, p + V(0, 0.2f, 0), V(0, 1.4f, 0) + rndDir() * 0.3f, rnd(2, 4), 0.25f, V(.85f, .85f, .82f));
    if (c.piece >= 0 && g_P[c.piece].alive && g_P[c.piece].serial == c.serial) { heatPiece(c.piece, 3000 * dt);
        if (c.burn > 5 && !c.cut) { Piece& q = g_P[c.piece]; int ax = 0; for (int k = 1; k < 3; k++) if (q.h[k] > q.h[ax]) ax = k; c.cut = true;
            if (q.h[ax] > 0.06f) { int mid = carveChunk(c.piece, p, 0.035f, 0.05f); if (mid >= 0 && g_P[mid].alive) { emit(EV_CRUMBLE, g_P[mid].pos, pieceVol(g_P[mid]), g_P[mid].mat, 0); killPiece(mid); g_urgent = true; } } sparkBurst(p, V(0, -1, 0), 40, 4); play(S_HIT_METAL, p, 0.6f, 0.4f); } }
    vec3 r3 = V(0.35f, 0.35f, 0.35f); u32 st = newStamp(); auto f = [&](int qi) { if (g_stamp[qi] == st) return; g_stamp[qi] = st; if (g_P[qi].alive) heatPiece(qi, 300 * dt); }; g_sgrid.query(p - r3, p + r3, f); g_dgrid.query(p - r3, p + r3, f);
    return c.burn < 8 ? 1.0f : 0.0f;
}
static void emitExtras() {
    for (const Tracer& tr : g_tracers) emitBeam(tr.a + (tr.b - tr.a) * (1 - tr.t / 0.06f) * 0.6f, tr.b, 0.008f, V(1, .85f, .45f), 11);
    for (const Throw& t : g_throws) {
        if (t.kind == 2) { vec3 d = norm(t.v); emitBeam(t.p - d * 0.45f, t.p + d * 0.2f, 0.035f, V(.28f, .32f, .2f), 13); emitBeam(t.p + d * 0.2f, t.p + d * 0.42f, 0.05f, V(.22f, .25f, .16f), 13); emitBill(t.p - d * 0.55f, 0.12f, V(1, .7f, .3f), 11, 0, 0); continue; }
        if (t.kind == 3) { emitBeam(t.p - V(0.0125f, 0, 0), t.p + V(0.0125f, 0, 0), 0.0125f, V(.55f, .56f, .6f), 13); continue; }
        if (t.kind == 0) { vec3 d = norm(t.v + V(0.01f, 0, 0)); if (t.stuck) d = V(1, 0, 0); emitBeam(t.p - d * 0.1f, t.p + d * 0.1f, 0.016f, V(.75f, .12f, .08f), 13); emitBill(t.p + d * 0.11f, 0.02f, V(1, .7f, .3f), 11, 0, 0); }
        else { emitBox(t.p, qmat(qaxis(norm(V(0.3f, 1, 0.2f)), t.t * 12)), V(0.04f, 0.09f, 0.04f), V(.3f, .5f, .3f), 9, 140, 0); emitBill(t.p + V(0, 0.1f, 0), 0.05f, V(1, .6f, .2f), 11, 0, 0); } }
    for (const Pool& pl : g_pools) { float k = tmin(1.0f, pl.t / 3); emitBill(pl.p + V(0, 0.15f, 0), pl.r * 0.9f * k, V(1, .45f, .12f) * 0.5f, 11, 0, 0.3f); }
}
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
        if (g_wheel) { g_hammerK = ((g_hammerK - g_wheel) % 3 + 3) % 3; g_au.ui(S_UI, 0.25f); g_pryP = -1; }
        g_pl.swingT -= dt;
        if (g_hammerK == HK_SLEDGE) { if (g_mb[0] && g_pl.swingT <= 0) { g_pl.swingT = 0.55f; sledge(); } }
        else if (g_hammerK == HK_JACK) { if (g_mb[0]) { g_au.sawK = 0.55f; if (g_pl.swingT <= 0) { g_pl.swingT = 0.065f; jackhammer(); } } }
        else pryBar(dt);
    } else if (g_tool == T_SAW) {
        if (g_wheel) { g_sawK = ((g_sawK - g_wheel) % 3 + 3) % 3; g_au.ui(S_UI, 0.25f); g_sawP = -1; }
        if (g_mb[0] && g_aim >= 0 && g_aimT < (g_sawK == SK_CHAIN ? 2.4f : 3.0f) && g_P[g_aim].item != IT_MACHINE) {
            Piece& p = g_P[g_aim]; float rate = cutRate(p.mat) * sawMult(g_sawK, p.mat);
            if (rate <= 0) { if (g_mbHit[0]) { g_au.ui(S_ERR, 0.3f); toast("THE %s WON'T CUT %s", g_sawK == SK_CHAIN ? "CHAINSAW" : "SAW", MATS[p.mat].name); } return; }
            if (g_aim != g_sawP || p.serial != g_sawSer) { g_sawP = g_aim; g_sawSer = p.serial; g_sawProg = 0;
                int ax = 0; for (int k = 1; k < 3; k++) if (p.h[k] > p.h[ax]) ax = k; int ax2 = -1; for (int k = 0; k < 3; k++) if (k != ax && p.h[k] > 0.4f * p.h[ax] && p.h[k] > 0.1f) ax2 = k;
                if (ax2 >= 0 && fabsf(dot(mcol(p.R, ax2), g_rt)) > fabsf(dot(mcol(p.R, ax), g_rt))) ax = ax2; g_sawAxis = ax;
                vec3 l = mtmul(p.R, g_aimP - p.pos); g_sawAt = l[ax]; int b = (ax + 1) % 3, c = (ax + 2) % 3; g_sawNeed = 0.3f + 4 * p.h[b] * p.h[c] / rate; }
            g_sawProg += dt; g_au.sawK = g_sawK == SK_CHAIN ? 1.3f : 1; int m = p.mat;
            if (isSteel(m) || MATS[m].masonry || m == MT_CONCRETE) sparkBurst(g_aimP, g_aimN + g_rt, 1, 4); if (!isSteel(m) && rnd() < 0.5f) spawn(PK_DUST, g_aimP, g_aimN * 0.6f + rndDir() * 0.3f, 1.5f, 0.05f, dustCol(m));
            if (rnd() < 0.3f) spawn(PK_CHIP, g_aimP, rndDir() * 1.5f + g_aimN, 1.0f, 0.006f, MATS[m].col);
            if (g_sawProg >= g_sawNeed) { if (m == MT_GLASS) { emit(EV_SHATTER, p.pos, p.mass, m, 0); shatterPiece(g_aim, V(0, 0, 0), 0.5f); } else { splitPiece(g_aim, g_sawAxis, g_sawAt); play(S_SAWCUT, g_aimP, 0.8f); } g_sawP = -1; g_urgent = true; }
        } else { g_sawP = -1; g_sawProg = 0; }
    } else if (g_tool == T_TORCH) {
        if (g_wheel) { g_fireK = ((g_fireK - g_wheel) % 3 + 3) % 3; g_au.ui(S_UI, 0.25f); }
        g_pl.swingT -= dt;
        if (g_fireK == FK_FLAME && g_mb[0]) flamethrower(dt);
        else if (g_fireK == FK_MOLOTOV && g_mbHit[0] && g_pl.swingT <= 0) { g_pl.swingT = 0.6f; throwIt(1); }
        else if (g_fireK == FK_TORCH && g_mb[0]) { g_au.torchK = 1; vec3 tip = g_eye + g_fw * 0.6f - g_up * 0.15f + g_rt * 0.12f;
            for (int i = 0; i < 3; i++) spawn(PK_FIRE, tip, g_fw * rnd(3, 6) + rndDir() * 0.4f, rnd(0.15f, 0.35f), 0.05f, V(1, 1, 1));
            if (g_aim >= 0 && g_aimT < 3.5f) { heatPiece(g_aim, 260 * dt); for (int i = 0; i < 2; i++) spawn(PK_FIRE, g_aimP + g_aimN * 0.03f, g_aimN * 0.5f + rndDir() * 0.5f + V(0, 1, 0), rnd(0.2f, 0.5f), 0.08f, V(1, 1, 1)); if (isSteel(g_P[g_aim].mat)) sparkBurst(g_aimP, g_aimN, 1, 2); } }
        else if (g_mb[1]) { g_au.sprayK = 1; coolArea(g_eye, g_fw, 7, 700 * dt); vec3 tip = g_eye + g_fw * 0.6f - g_up * 0.2f + g_rt * 0.15f; for (int i = 0; i < 4; i++) spawn(PK_SPRAY, tip, g_fw * rnd(6, 10) + rndDir() * 0.8f, rnd(0.6f, 1.2f), 0.08f, V(1, 1, 1)); }
    } else if (g_tool == T_BOMB) {
        if (g_wheel) { g_bombK = ((g_bombK - g_wheel) % NBOMBS + NBOMBS) % NBOMBS; g_au.ui(S_UI, 0.25f); }
        g_pl.swingT -= dt; const BombDef& bd = BOMBS[g_bombK];
        if (bd.type == 1) { if (g_mbHit[0] && g_pl.swingT <= 0) { g_pl.swingT = 0.45f; throwIt(0); } }
        else if (g_mbHit[0]) { float tg = g_fw.y < -1e-4f ? -g_eye.y / g_fw.y : 1e9f; Charge c; c.kg = bd.type == 2 ? 1.0f : bd.kg; c.type = bd.type; c.burn = 0; c.cut = false; c.fuse = 0; c.lit = false; c.piece = -1; c.serial = 0;
            if (g_aim >= 0 && g_aimT < 5 && g_aimT < tg) { const Piece& p = g_P[g_aim]; c.piece = g_aim; c.serial = p.serial; c.pos = g_aimP + g_aimN * 0.04f; c.lp = mtmul(p.R, c.pos - p.pos); }
            else if (tg < 5) { c.pos = g_eye + g_fw * tg + V(0, 0.04f, 0); c.lp = c.pos; } else { g_au.ui(S_ERR, 0.3f); c.kg = 0; }
            if (c.kg > 0) { if (g_charges.size() >= 24) toast("24 CHARGES IS ENOUGH"); else { g_charges.push_back(c); play(S_ARM, c.pos, 0.5f); } } }
        if (g_mbHit[1] && !g_charges.empty()) { bool any = false; for (Charge& c : g_charges) if (c.lit) any = true; if (!any) { for (size_t i = 0; i < g_charges.size(); i++) { g_charges[i].lit = true; g_charges[i].fuse = 0.4f + i * 0.13f; } g_au.ui(S_UI2, 0.5f); toast("FIRE IN THE HOLE"); } }
        if (g_hit['Z']) { g_charges.clear(); toast("CHARGES CLEARED"); }
    } else if (g_tool == T_MACHINE) {
        if (g_wheel) { g_machineKind = ((g_machineKind - g_wheel) % 4 + 4) % 4; g_au.ui(S_UI, 0.25f); }
        if (g_mbHit[0]) { float tg = g_fw.y < -1e-4f ? -g_eye.y / g_fw.y : 1e9f; if (tg < 25) { vec3 p = g_eye + g_fw * tg; p += saved_fwYaw() * 3.0f; p.y = 0.03f;
                if (fabsf(p.x) > 42 || fabsf(p.z) > 42) toast("OFF THE LOT"); else if (spawnMachine(g_machineKind, p, g_pl.yaw)) { play(S_PLACE_STEEL, p, 0.6f, 0.7f); toast("%s ON SITE: WALK UP AND PRESS E", MACH_NAME[g_machineKind]); } else { g_au.ui(S_ERR, 0.3f); toast("NOT ENOUGH ROOM THERE"); } } }
        if (g_mbHit[1] && g_aim >= 0 && g_P[g_aim].item == IT_MACHINE) { int mi = machOfPiece(g_aim); if (mi >= 0) { removeMachine(mi); g_au.ui(S_UI2, 0.4f); } }
    } else if (g_tool == T_GUN) {
        if (g_wheel) { g_weapK = ((g_weapK - g_wheel) % WK_COUNT + WK_COUNT) % WK_COUNT; g_au.ui(S_UI, 0.25f); }
        g_pl.swingT -= dt; const WeaponDef& w = WEAPONS[g_weapK];
        if ((w.hold ? g_mb[0] : g_mbHit[0]) && g_pl.swingT <= 0) { g_pl.swingT = w.cooldown; fireWeapon(); }
    }
}
static void updateCharges(float dt) {
    for (size_t i = 0; i < g_charges.size();) { Charge& c = g_charges[i];
        if (c.piece >= 0) { const Piece& p = g_P[c.piece]; if (p.alive && p.serial == c.serial) c.pos = p.pos + p.R * c.lp; else c.piece = -1; }
        if (c.piece < 0 && c.pos.y > 0.04f) c.pos.y = tmax(0.04f, c.pos.y - 3 * dt);
        if (c.lit) { c.fuse -= dt; if (c.fuse <= 0) {
            if (c.type == 2) { if (c.burn == 0) play(S_IGNITE, c.pos, 1.0f, 0.6f); if (thermiteBurn(c, dt) <= 0) { g_charges.erase(g_charges.begin() + i); continue; } i++; continue; }
            Charge cc = c; g_charges.erase(g_charges.begin() + i); detonate(cc); continue; } }
        i++; }
}
static void breakerHit(vec3 at, float rad, float power);
static void updateMachines(float dt) {
    g_drive.on = false; g_au.engineK = 0; g_grip.on = false;
    for (int i = (int)g_mach.size() - 1; i >= 0; i--) if (!machAlive(g_mach[i])) { if (g_mach[i].ball >= 0 && g_rope.body == g_mach[i].ball) g_rope.on = false; if (g_mach[i].ball >= 0) freeBody(g_mach[i].ball); if (g_inMach == i) g_inMach = -1; else if (g_inMach > i) g_inMach--; g_mach.erase(g_mach.begin() + i); }
    for (size_t i = 0; i < g_mach.size(); i++) { Machine& m = g_mach[i]; const Piece& h = g_P[m.pcs[0]]; bool in = g_inMach == (int)i;
        if (m.kind != MK_CRANE && in) { g_drive.on = true; g_drive.body = h.body; g_drive.piece = m.pcs[0]; g_drive.throttle = (g_key['W'] ? 1.0f : 0) - (g_key['S'] ? 0.7f : 0); g_drive.steer = (g_key['D'] ? 1.0f : 0) - (g_key['A'] ? 1.0f : 0); if (h.body < 0) g_drive.on = false;
            g_drive.speed = m.kind == MK_TRUCK ? 11.0f : m.kind == MK_EXCAVATOR ? 1.8f : 2.8f; g_drive.accel = m.kind == MK_TRUCK ? 4.5f : 4.0f; g_drive.turn = m.kind == MK_TRUCK ? 0.55f : m.kind == MK_EXCAVATOR ? 0.6f : 0.75f;
            if (m.kind == MK_TRUCK && h.body >= 0) { float vf = fabsf(dot(g_B[h.body].v, mcol(h.R, 0))); g_drive.steer *= clampf(vf / 3.0f, 0.25f, 1.0f); }
            g_au.engineK = 0.7f; g_au.engineRpm = clampf(fabsf(g_drive.throttle) * 0.8f + fabsf(g_drive.steer) * 0.3f, 0, 1); }
        if (m.kind == MK_EXCAVATOR && m.ball >= 0 && g_B[m.ball].alive) {
            vec3 base = h.pos + V(0, 0.2f, 0); mat3 Rm = h.R;
            if (in) {   // hold RMB: the bucket goes where you aim. Space / Ctrl lift and lower it. LMB: the breaker
                float tg = g_fw.y < -1e-4f ? -g_eye.y / g_fw.y : 1e9f; float t; vec3 n; int hp = rayPieces(g_eye, g_fw, 40, t, n, false); vec3 aim; bool ok = true;
                if (hp >= 0 && t < tg) aim = g_eye + g_fw * t + n * 0.3f; else if (tg < 40) aim = g_eye + g_fw * tg + V(0, 0.45f, 0); else ok = false;
                if (g_mb[1] && ok) { vec3 want = mtmul(Rm, aim - base); m.tipL = m.tipL + (want - m.tipL) * tmin(1.0f, 3.0f * dt); }
                if (g_key[VK_SPACE]) m.tipL.y += 2.5f * dt; if (g_key[VK_CONTROL]) m.tipL.y -= 2.5f * dt;
                m.hamT -= dt; if (g_mb[0] && m.hamT <= 0) { m.hamT = 0.09f; breakerHit(g_B[m.ball].x, g_B[m.ball].radius + 0.15f, 1.0f); }
                g_au.engineK = 0.75f; g_au.engineRpm = tmax(g_au.engineRpm, (g_mb[0] || g_mb[1] || g_key[VK_SPACE] || g_key[VK_CONTROL]) ? 0.7f : 0.2f); }
            // keep the bucket within the arm's reach
            { float r = sqrtf(m.tipL.x * m.tipL.x + m.tipL.z * m.tipL.z); if (r < 1e-3f) { m.tipL.x = 2.6f; m.tipL.z = 0; } else if (r < 2.6f || r > 8.4f) { float s = clampf(r, 2.6f, 8.4f) / r; m.tipL.x *= s; m.tipL.z *= s; } m.tipL.y = clampf(m.tipL.y, -0.6f, 7.5f); }
            vec3 tw = base + Rm * m.tipL; if (tw.y < 0.42f) tw.y = 0.42f;
            g_grip.on = true; g_grip.body = m.ball; g_grip.targetV = (tw - m.tip) / tmax(dt, 1e-4f); if (len(g_grip.targetV) > 8) g_grip.targetV = norm(g_grip.targetV) * 8.0f; g_grip.target = tw; g_grip.fmax = 160e3f; m.tipPrev = m.tip; m.tip = tw;
            vec3 d = g_B[m.ball].x - base; m.slew = atan2f(d.x, -d.z); }
        if (m.kind == MK_CRANE) {
            if (in) { m.slew += ((g_key['A'] ? 1.0f : 0) - (g_key['D'] ? 1.0f : 0)) * -0.45f * dt; m.luff = clampf(m.luff + ((g_key['W'] ? 1.0f : 0) - (g_key['S'] ? 1.0f : 0)) * 0.25f * dt, 0.35f, 1.3f);
                m.rope = clampf(m.rope + ((g_key[VK_CONTROL] ? 1.0f : 0) - (g_key[VK_SPACE] ? 1.0f : 0)) * 2.5f * dt, 2.0f, 19.0f); g_au.engineK = 0.5f; g_au.engineRpm = (g_key['A'] || g_key['D'] || g_key['W'] || g_key['S'] || g_key[VK_SPACE] || g_key[VK_CONTROL]) ? 0.6f : 0.15f; }
            vec3 piv = h.pos + V(0, 1.8f, 0) + V(sinf(m.slew), 0, -cosf(m.slew)) * 1.0f; m.tipPrev = m.tip; m.tip = piv + dirFrom(m.slew, m.luff) * 20.0f;
            if (m.ball >= 0 && g_B[m.ball].alive) { g_rope.on = true; g_rope.body = m.ball; g_rope.tip = m.tip; g_rope.tipV = (m.tip - m.tipPrev) / tmax(dt, 1e-4f); g_rope.len = m.rope; g_B[m.ball].sleeping = false; } }
    }
}
static void emitMachines() {
    for (size_t i = 0; i < g_mach.size(); i++) { const Machine& m = g_mach[i]; if (m.kind != MK_EXCAVATOR || m.ball < 0 || !g_B[m.ball].alive) continue; const Piece& h = g_P[m.pcs[0]];
        quat q = qaxis(V(0, 1, 0), PI * 0.5f - m.slew); mat3 Rm = qmat(q); vec3 base = h.pos + V(0, 0.22f, 0); vec3 Y = V(.95f, .68f, .1f);
        emitBox(base + Rm * V(-0.5f, 0.75f, -0.15f), Rm, V(1.4f, 0.55f, 1.05f), Y, 13, 0, 0.1f);
        emitBox(base + Rm * V(0.55f, 1.15f, 0.65f), Rm, V(0.5f, 0.75f, 0.45f), V(.25f, .32f, .36f), 9, 170, 0.2f);
        emitBox(base + Rm * V(-1.95f, 0.85f, 0), Rm, V(0.35f, 0.5f, 1.1f), V(.3f, .3f, .32f), 8, 0, 0.3f);
        vec3 P = base + Rm * V(0.75f, 0.9f, -0.2f), T = g_B[m.ball].x; const float L1 = 5.2f, L2 = 3.4f; vec3 D = T - P; float L = clampf(len(D), 0.5f, (L1 + L2) * 0.995f); vec3 dn = norm(D);
        vec3 up = V(0, 1, 0) - dn * dn.y; up = len2(up) > 1e-6f ? norm(up) : V(1, 0, 0); float ca = clampf((L1 * L1 + L * L - L2 * L2) / (2 * L1 * L), -1, 1), sa = sqrtf(1 - ca * ca);
        vec3 E = P + (dn * ca + up * sa) * L1;
        emitBeam(P, E, 0.22f, Y, 13); emitBeam(E, T, 0.16f, Y, 13); emitBeam(P + V(0, -0.35f, 0), E + (P - E) * 0.45f, 0.07f, V(.75f, .75f, .78f), 8); emitBeam(E, T + (E - T) * 0.4f + V(0, 0.2f, 0), 0.06f, V(.75f, .75f, .78f), 8);
        emitBox(T + V(0, 0.38f, 0), mident(), V(0.16f, 0.18f, 0.16f), V(.2f, .2f, .22f), 8, 0, 0.4f); }
    for (size_t i = 0; i < g_mach.size(); i++) { const Machine& m = g_mach[i]; if (m.kind != MK_CRANE) continue; const Piece& h = g_P[m.pcs[0]];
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
static const char* g_siteFile = "constructor_site.txt";   // the self-tests save somewhere else, never over a player's own site
static void sitePath(char* o) { snprintf(o, MAX_PATH, "%s%s", g_dir, g_siteFile); }
static void saveSite() {
    char p[MAX_PATH]; sitePath(p); FILE* f = fopen(p, "w"); if (!f) { toast("COULD NOT SAVE"); return; }
    std::vector<int> id(g_P.size(), -1); int n = 0; fprintf(f, "CONSTRUCTOR 1\n"); if (colossal()) fprintf(f, "W %g %g %g %g %d\n", g_world, g_wind.x, g_wind.y, g_wind.z, (g_mast ? 1 : 0) + (g_solid ? 2 : 0));
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& q = g_P[i]; if (!q.alive || q.item == IT_MACHINE) continue; id[i] = n++;
        fprintf(f, "P %d %d %d %g %g %g %g %g %g %g %g %g %g %g %g %g %g %d %g %d\n", q.item, q.mat, q.rebar ? 1 : 0, q.h.x, q.h.y, q.h.z, q.pos.x, q.pos.y, q.pos.z, q.q.w, q.q.x, q.q.y, q.q.z, q.hp, q.hpMax, q.temp, q.wet, q.burning ? 1 : 0, q.charr, q.look); }
    for (size_t k = 0; k < g_J.size(); k++) { const Joint& j = g_J[k]; if (!j.alive || id[j.a] < 0 || (j.b >= 0 && id[j.b] < 0)) continue; vec3 jp, jn, t1, t2; jointWorld(j, jp, jn, t1, t2);
        fprintf(f, "J %d %d %d %g %g %g %g %g %g %g %g %g %g %g %g %g %g\n", id[j.a], j.b >= 0 ? id[j.b] : -1, j.type, jp.x, jp.y, jp.z, jn.x, jn.y, jn.z, t1.x, t1.y, t1.z, t2.x, t2.y, t2.z, j.e1, j.e2); }
    for (const Guy& g : g_guys) { if (!g.alive || !endHolds(g.e[0]) || !endHolds(g.e[1]) || id[g.e[0].piece] < 0 || id[g.e[1].piece] < 0) continue; const vec3 a = g.e[0].lp, b = g.e[1].lp; fprintf(f, "U %d %d %g %g %g %g %g %g %g %g %g %g\n", id[g.e[0].piece], id[g.e[1].piece], a.x, a.y, a.z, b.x, b.y, b.z, g.EA, g.T0, g.brk, g.L0); }
    fprintf(f, "Y %g\n", g_pad); for (const Pave& q : g_pave) fprintf(f, "G %g %g %g %g %d\n", q.x0, q.z0, q.x1, q.z1, q.kind);
    fclose(f); toast("SITE SAVED: %d PIECES", n);
}
static void loadSite() {
    char p[MAX_PATH]; sitePath(p); FILE* f = fopen(p, "r"); if (!f) { toast("NO SAVED SITE YET (F5 SAVES)"); return; }
    clearSite(); char l[512]; std::vector<int> map;
    while (fgets(l, sizeof l, f)) {
        if (l[0] == 'P') { int it, mt, rb, bu, lk = 0; float v[16]; if (sscanf(l, "P %d %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d %f %d", &it, &mt, &rb, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &bu, &v[14], &lk) < 19) continue;   // the color came later: older saves have 19 numbers
            if (it < 0 || it >= NITEMS || mt < 0 || mt >= MT_COUNT) { map.push_back(-1); continue; }
            int pi = addPiece(it, mt, V(v[0], v[1], v[2]), V(v[3], v[4], v[5]), Q(v[6], v[7], v[8], v[9]), rb != 0); Piece& q = g_P[pi]; q.hp = v[10]; q.hpMax = v[11]; q.temp = v[12]; q.wet = v[13]; q.burning = bu != 0; q.charr = v[14]; q.look = lk; map.push_back(pi); }
        else if (l[0] == 'J') { int a, b, t; float v[14]; if (sscanf(l, "J %d %d %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &a, &b, &t, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13]) != 17) continue;
            if (a < 0 || a >= (int)map.size() || b >= (int)map.size() || map[a] < 0 || (b >= 0 && map[b] < 0) || t < 0 || t >= J_COUNT) continue;
            makeJoint(map[a], b >= 0 ? map[b] : -1, V(v[0], v[1], v[2]), V(v[3], v[4], v[5]), V(v[6], v[7], v[8]), V(v[9], v[10], v[11]), v[12], v[13], t); }
        else if (l[0] == 'W') { float w; vec3 d; int m; if (sscanf(l, "W %f %f %f %f %d", &w, &d.x, &d.y, &d.z, &m) == 5 && w > 100 && w < 20000 && len2(d) < 1e4f) { g_world = w; g_wind = d; g_mast = (m & 1) != 0; g_solid = (m & 2) != 0; } }
        else if (l[0] == 'U') { int a, b; float v[10]; if (sscanf(l, "U %d %d %f %f %f %f %f %f %f %f %f %f", &a, &b, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9]) != 12 || !(v[6] > 0 && v[7] > 0 && v[9] > 0.1f)) continue;
            if (a < 0 || b < 0 || a >= (int)map.size() || b >= (int)map.size() || map[a] < 0 || map[b] < 0) continue; const Piece &A = g_P[map[a]], &B = g_P[map[b]]; addGuy(map[a], A.pos + A.R * V(v[0], v[1], v[2]), map[b], B.pos + B.R * V(v[3], v[4], v[5]), v[6], v[7], v[8]); g_guys.back().L0 = v[9]; }
        else if (l[0] == 'Y') { float v; if (sscanf(l, "Y %f", &v) == 1 && v > 1 && v < 1000) { g_pad = v; g_groundQ.clear(); } }
        else if (l[0] == 'G') { Pave q; if (sscanf(l, "G %f %f %f %f %d", &q.x0, &q.z0, &q.x1, &q.z1, &q.kind) == 5 && q.kind >= 0 && q.kind < GK_COUNT) { g_pave.push_back(q); g_groundQ.clear(); } }
    }
    fclose(f); for (const Piece& q : g_P) if (q.pos.y > 200) { setGridCell(giant() ? 12.0f : 2.0f); break; }
    recomputeTopology(); toast("SITE LOADED: %d PIECES", (int)map.size());
}

// ------------------------------------------------------------------ menu
static const char* MENU_MAIN[] = { "BACK TO WORK", "CHOOSE A SITE", "RESTART THIS SITE", "SAVE SITE  (F5)", "LOAD SITE  (F9)", "SETTINGS", "CONTROLS", "QUIT" };
static const int NMAIN = 8;
static const char* MENU_SET[] = { "VOLUME", "MOUSE SPEED", "PIXEL SIZE", "INK OUTLINES", "FIELD OF VIEW", "VSYNC", "FULLSCREEN", "BACK" };
static void settingText(int i, char* b, int n) {
    switch (i) { case 0: snprintf(b, n, "%d%%", cfg.volume); break; case 1: snprintf(b, n, "%.1f", cfg.sens); break; case 2: snprintf(b, n, "%s", PIXEL_NAME[pixelIdx()]); break;
    case 3: snprintf(b, n, "%s", cfg.outlines ? "ON" : "OFF"); break; case 4: snprintf(b, n, "%d", cfg.fov); break; case 5: snprintf(b, n, "%s", cfg.vsync ? "ON" : "OFF"); break; case 6: snprintf(b, n, "%s", cfg.fullscreen ? "ON" : "OFF"); break; default: b[0] = 0; }
}
static void changeSetting(int i, int d) {
    switch (i) { case 0: cfg.volume = (int)clampf((float)(cfg.volume + d * 10), 0, 100); g_au.volume = cfg.volume / 100.0f; break; case 1: cfg.sens = clampf(cfg.sens + d * 0.1f, 0.2f, 3); break;
    case 2: { cfg.lines = PIXELS[(pixelIdx() + d + 5) % 5]; g_r.targetLines = linesFor(cfg.lines); g_r.dirty = true; break; }
    case 3: cfg.outlines ^= 1; break; case 4: cfg.fov = cfg.fov + d * 5 > 110 ? 50 : cfg.fov + d * 5 < 50 ? 110 : cfg.fov + d * 5; break; case 5: cfg.vsync ^= 1; g_r.vsync = cfg.vsync != 0; break; case 6: cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); break; }
    saveCfg(); g_au.ui(S_CLICK, 0.3f);
}
static void menuAction(int i) {
    g_au.ui(S_UI2, 0.4f);
    if (g_page == 1) { if (i == 7) { g_page = 0; g_sel = 5; } else changeSetting(i, 1); return; }
    if (g_page == 2) { g_page = 0; g_sel = 6; return; }
    if (g_page == 3) { if (i >= NSITES) { g_page = 0; g_sel = 1; return; } buildSite(i); resetPlayer(); g_paused = false; g_page = 0; g_sel = 0; toast("%s: %s", SITE_NAME[i], SITE_DESC[i]); return; }
    switch (i) { case 0: g_paused = false; break; case 1: g_page = 3; g_sel = g_site; break;
    case 2: buildSite(g_site); resetPlayer(); g_paused = false; toast("%s, AS NEW", SITE_NAME[g_site]); break; case 3: saveSite(); g_paused = false; break; case 4: loadSite(); g_paused = false; break;
    case 5: g_page = 1; g_sel = 0; break; case 6: g_page = 2; break; case 7: g_quit = true; break; }
}
static const char* HELP[] = {
    "WASD MOVE   SHIFT RUN   SPACE JUMP   C FLY (SPACE/CTRL UP/DOWN)   MOUSE LOOK",
    "1-5 MATERIALS   6 HAMMERS   7 SAWS   8 FIRE   9 BOMBS   0 MACHINES   - WEAPONS   (WHEEL PICKS WITHIN EACH)",
    "BUILDING:  LMB PLACE   RMB REMOVE   WHEEL PICK ITEM   Z/X SHORTER/LONGER",
    "  R TURN   T ROLL   F/SHIFT+F FASTENERS   G GRID   B REBAR   SHIFT FINE GRID   Q COPY   CTRL+Z UNDO",
    "HAMMERS: SLEDGE, PRY BAR (PULLS FASTENERS), JACKHAMMER.  SAWS: CIRCULAR, CHAINSAW, CUT-OFF",
    "FIRE: TORCH, FLAMETHROWER, MOLOTOVS (LMB)   RMB EXTINGUISHER",
    "BOMBS: TNT 0.1-50 KG (LMB STICK ON, RMB FIRE ALL, Z CLEAR), THROWN DYNAMITE, THERMITE",
    "MACHINES: DOZER, CRANE, EXCAVATOR, DUMP TRUCK   LMB DELIVER   RMB REMOVE   E GET IN/OUT",
    "  DOZER/TRUCK: W/S DRIVE  A/D STEER    CRANE: A/D SWING  W/S BOOM  SPACE/CTRL HOIST",
    "  EXCAVATOR: WASD DRIVE  HOLD RMB TO AIM THE BUCKET  SPACE/CTRL LIFT  LMB BREAKER",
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
        if (g_hit['6']) g_tool = T_SLEDGE; if (g_hit['7']) g_tool = T_SAW; if (g_hit['8']) g_tool = T_TORCH; if (g_hit['9']) g_tool = T_BOMB; if (g_hit['0']) g_tool = T_MACHINE; if (g_hit[VK_OEM_MINUS] || g_hit[VK_SUBTRACT]) g_tool = T_GUN;
        for (int k = '0'; k <= '9'; k++) if (g_hit[k]) g_au.ui(S_CLICK, 0.25f);
        if (g_hit['F'] && g_tool <= T_STEEL) { int k = 0; while (k < FM_COUNT && FM_ORDER[k] != g_mode) k++; k = (k + (g_key[VK_SHIFT] ? FM_COUNT - 1 : 1)) % FM_COUNT; g_mode = FM_ORDER[k];
            toast("%s - %s", FM_NAME[g_mode], FM_NOTE[g_mode]); g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['G']) { g_gridI = (g_gridI + 1) % 4; char b[32]; fmtFrac(GRIDS[g_gridI], b, sizeof b); toast("GRID %s", b); g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['B']) { g_rebar = !g_rebar; toast("REBAR / GROUT %s", g_rebar ? "ON: CONCRETE AND BLOCK GET STEEL" : "OFF"); g_au.ui(S_CLICK, 0.3f); }
        if (g_hit['V']) { g_stress = !g_stress; toast(g_stress ? "STRESS VIEW: BLUE IDLE, GREEN WORKING, YELLOW NEAR LIMIT, RED FAILING" : "STRESS VIEW OFF"); }
        if (g_hit['M']) { g_slowmo = !g_slowmo; toast(g_slowmo ? "SLOW MOTION" : "FULL SPEED"); }
        if (g_hit['P']) { g_physPaused = !g_physPaused; toast(g_physPaused ? "PHYSICS PAUSED" : "PHYSICS RUNNING"); }
        if (g_hit['C'] && g_inMach < 0) { g_pl.fly = !g_pl.fly; toast(g_pl.fly ? "FLYING" : "WALKING"); }
        if (g_hit['Z'] && g_key[VK_CONTROL]) { while (!g_undo.empty()) { UndoRec u = g_undo.back(); g_undo.pop_back(); if (u.piece < (int)g_P.size() && g_P[u.piece].alive && g_P[u.piece].serial == u.serial) { killPiece(u.piece); g_au.ui(S_UI, 0.3f); break; } } g_hit['Z'] = false; }
        if (g_hit['E']) {
            if (g_inMach >= 0) { const Machine& m = g_mach[g_inMach]; const Piece& h = g_P[m.pcs[0]]; vec3 side = norm(cross(mcol(h.R, 0), V(0, 1, 0))); g_pl.p = h.pos + side * 2.8f; g_pl.p.y = 0; g_pl.v = V(0, 0, 0); g_inMach = -1; g_au.ui(S_UI, 0.3f); }
            else { int best = -1; float bd = 6; for (size_t i = 0; i < g_mach.size(); i++) { float d = len(g_P[g_mach[i].pcs[0]].pos - (g_pl.p + V(0, 1, 0))); if (d < bd) { bd = d; best = (int)i; } } if (best >= 0) { g_inMach = best; g_pl.fly = false; g_au.ui(S_UI2, 0.3f); toast("%s: %s", MACH_NAME[g_mach[best].kind], machHelp(g_mach[best].kind)); } }
        }
        if (g_hit['Q'] && g_aim >= 0 && g_P[g_aim].item != IT_MACHINE && g_P[g_aim].item < NITEMS) { const Piece& p = g_P[g_aim]; int it = p.item; g_tool = ITEMS[it].slot; g_slotItem[g_tool] = it; if (ITEMS[it].lenMode) g_len[it] = clampf(floorf(p.h.x * 2 / INCH / ITEMS[it].lstep + 0.5f) * ITEMS[it].lstep, ITEMS[it].lmin, ITEMS[it].lmax); toast("COPIED %s", ITEMS[it].name); }
        if (g_inMach < 0) updatePlayer(rdt);
    }
    // the camera
    if (g_inMach >= 0) { const Machine& m = g_mach[g_inMach]; const Piece& h = g_P[m.pcs[0]]; vec3 look = h.pos + V(0, 2.0f, 0); vec3 d = dirFrom(g_pl.yaw, g_pl.pitch); float dist = m.kind == MK_CRANE ? 14.0f : m.kind == MK_EXCAVATOR ? 12.0f : 10.0f; if (m.kind == MK_EXCAVATOR) look.y += 1.5f; g_eye = look - d * dist; if (g_eye.y < 0.4f) g_eye.y = 0.4f; g_fw = norm(look - g_eye); }
    else { g_eye = g_pl.p + V(0, 1.62f, 0); g_fw = dirFrom(g_pl.yaw, g_pl.pitch); }
    if (g_shake > 0) { g_eye += rndDir() * (g_shake * 0.05f); g_shake = tmax(0.0f, g_shake - rdt * 2.5f); }
    g_rt = norm(cross(g_fw, V(0, 1, 0))); g_up = cross(g_rt, g_fw);
    // what we're looking at
    { float t; vec3 n; g_aim = rayPieces(g_eye, g_fw, 40, t, n, true); g_aimT = t; g_aimN = n; g_aimP = g_eye + g_fw * t; }
    if (!g_paused) {
        if (g_inMach < 0) useTools(rdt); else { g_au.sawK = g_au.torchK = g_au.sprayK = 0; g_gh.show = false; }
        updateMachines(rdt); updateCharges(rdt); updateThrows(g_slowmo ? rdt * 0.25f : rdt);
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
    float fovy = cfg.fov * PI / 180; F.ty = tanf(fovy * .5f); F.tx = F.ty * (float)g_r.W / (float)tmax(g_r.H, 1);
    F.fogCol = V(.80f, .87f, .95f); F.skyTop = V(.32f, .55f, .9f); F.fogD = giant() ? 7000.0f : colossal() ? 3200.0f : hugeSite() ? 750.0f : 260.0f; F.zn = giant() ? 0.15f : colossal() ? 0.1f : 0.04f; F.zf = giant() ? 34000.0f : colossal() ? 13000.0f : 1500.0f; F.night = 0; F.sun = norm(V(.5f, .78f, .35f)); F.amb = .6f; F.sunCol = V(1.05f, 1.0f, .9f); F.shadowK = .75f; F.ground = V(.42f, .38f, .3f); F.clouds = 1;
    F.shadowR = clampf(48 + g_eye.y * 0.9f, 48, 150); F.shadowC = g_eye + V(g_fw.x, 0, g_fw.z) * (F.shadowR * 0.45f); if (g_eye.y > 10) F.shadowC.y *= 0.5f;   // from higher up you see farther, so shadows have to reach farther
    F.outline = cfg.outlines ? 1.0f : 0.0f; F.dither = 0; F.vignette = 0.3f; F.sat = 1.05f; F.irisR = 9; F.irisX = .5f; F.irisY = .5f; F.fade = 0;
    F.flash = g_flash; F.flashCol = g_flashCol; g_flash = tmax(0.0f, g_flash - rdt * 2.5f);
    g_dv = &F.dyn; g_di = &F.inst; F.dyn.reserve(400000); g_tv.clear();
    emitGround(); emitPieces(); emitGuys(); emitMachines(); emitParts();
    for (const Charge& c : g_charges) { if (c.type == 2) { emitBox(c.pos, mident(), V(0.05f, 0.07f, 0.05f), V(.55f, .55f, .58f), 8, 0, 0.5f); if (c.lit && c.fuse <= 0) emitBill(c.pos + V(0, 0.05f, 0), 0.25f + 0.08f * sinf(g_time * 40), V(1, .95f, .85f), 11, 0, 0); continue; }
        float s = 0.05f + 0.04f * cbrtf(c.kg); emitBox(c.pos, mident(), V(s, s * 0.6f, s), V(.8f, .12f, .08f), 13, 0, 0.5f); bool on = c.lit ? fmodf(g_time, 0.15f) < 0.07f : fmodf(g_time, 1.0f) < 0.1f; if (on) emitBill(c.pos + V(0, s, 0), 0.03f, V(1, .2f, .1f), 11, 0, 0); }
    if (g_gh.show && g_tool <= T_STEEL && g_inMach < 0 && !g_paused) emitBox(g_gh.c, g_gh.Rm, g_gh.h + V(0.002f, 0.002f, 0.002f), g_gh.ok ? V(.35f, 1.0f, .45f) : V(1.0f, .3f, .25f), 15, 0, 0);
    if (g_tool == T_SAW && g_sawP >= 0 && g_P[g_sawP].alive) { const Piece& p = g_P[g_sawP]; vec3 ax = mcol(p.R, g_sawAxis); vec3 c = p.pos + ax * g_sawAt; vec3 h = p.h; h[g_sawAxis] = 0.003f; emitBox(c, p.R, h + V(0.004f, 0.004f, 0.004f), V(1, .3f, .2f), 15, 0, 0); }
    emitExtras();
    F.transStart = F.dyn.size(); F.dyn.insert(F.dyn.end(), g_tv.begin(), g_tv.end());
    // lights: fires, flashes, torch
    { std::vector<std::pair<float, int>> fl; for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (p.alive && p.burning) fl.push_back(std::make_pair(len2(p.pos - g_eye), (int)i)); }
      std::sort(fl.begin(), fl.end()); for (size_t k = 0; k < fl.size() && k < 12; k++) { const Piece& p = g_P[fl[k].second]; Light L; L.pos = p.pos + V(0, 0.3f, 0); L.radius = 4 + tmin(pieceArea(p), 3.0f); float fl2 = 0.8f + 0.2f * sinf(g_time * 13 + k); L.col = V(1.0f, .45f, .12f) * (1.6f * fl2); F.lights.push_back(L); }
      for (const Part& q : g_parts) if (q.kind == PK_FLASH) { Light L; L.pos = q.p; L.radius = 25; L.col = V(4, 3.2f, 2) * (1 - q.t / q.life); F.lights.push_back(L); }
      if (g_tool == T_TORCH && g_mb[0] && !g_paused && g_fireK != FK_MOLOTOV) { Light L; L.pos = g_eye + g_fw * (g_fireK == FK_FLAME ? 4.0f : 1.0f); L.radius = g_fireK == FK_FLAME ? 10.0f : 5.0f; L.col = V(1.2f, .6f, .25f) * (g_fireK == FK_FLAME ? 1.6f : 1.0f); F.lights.push_back(L); }
      for (const Charge& c : g_charges) if (c.type == 2 && c.lit && c.fuse <= 0) { Light L; L.pos = c.pos + V(0, 0.3f, 0); L.radius = 12; L.col = V(2.5f, 2.3f, 2.0f); F.lights.push_back(L); }
      for (const Pool& pl : g_pools) { Light L; L.pos = pl.p + V(0, 0.6f, 0); L.radius = 6; L.col = V(1.0f, .45f, .12f) * (1.4f * tmin(1.0f, pl.t / 3)); F.lights.push_back(L); } }
}

// ------------------------------------------------------------------ the HUD
static std::vector<std::string> holdLines(const Hold* h) {   // the three strongest kinds of joint, plain resting last
    std::vector<int> k; for (int t = 0; t < J_COUNT; t++) if (h[t].n) k.push_back(t);
    std::sort(k.begin(), k.end(), [&](int a, int b) { if ((a == J_FRICTION) != (b == J_FRICTION)) return b == J_FRICTION; return tmin(h[a].T, h[a].S) > tmin(h[b].T, h[b].S); });
    std::vector<std::string> l; for (size_t i = 0; i < k.size() && i < 3; i++) l.push_back(holdText(k[i], h[k[i]])); return l; }
static void drawHud() {
    Ui u; u.v = &F.ui; const int us = g_r.uiScale(); u.W = g_r.W / us; u.H = g_r.H / us; int W = u.W, H = u.H; char b[256], c2[64], c3[64];
    if (g_paused) {
        u.rect(0, 0, (float)W, (float)H, C(0.03f, 0.03f, 0.04f, 0.55f));
        float mx = g_cursor.x / (float)tmax(g_r.scale * us, 1), my = g_cursor.y / (float)tmax(g_r.scale * us, 1);
        u.stripes(0, 18, (float)W, 6, HAZARD, INK); u.textf(W * 0.5f, 34, HAZARD, 3, 1, "CONSTRUCTOR"); u.textf(W * 0.5f, 64, PAPER, 1, 1, "BUILD IT RIGHT. THEN TEAR IT DOWN.");
        if (g_page == 2) { float y = 86; u.panel(6, y - 6, W - 12.0f, 16 * 11 + 26); for (int i = 0; i < 16; i++) { u.text(14, y, HELP[i], i < 12 ? PAPER : C(.75f, .75f, .72f)); y += 11; } u.textf(W * 0.5f, y + 6, HAZARD, 1, 1, "ESC / CLICK: BACK"); if (g_mbHit[0] || g_hit[VK_RETURN]) menuAction(0); return; }
        int n = g_page == 1 ? 8 : g_page == 3 ? NSITES + 1 : NMAIN; float y0 = 92, lh = g_page == 3 ? 16.0f : 18.0f, w = 220;
        int cols = g_page == 3 ? 3 : 1, rows = (n + cols - 1) / cols; if (cols > 1) { w = 196; y0 = 86; }
        auto colX = [&](int i) { return W * 0.5f + ((i / rows) - (cols - 1) * 0.5f) * (w + 6); };   // centre of item i's column
        u.panel(W * 0.5f - (w + 6) * cols * 0.5f - 7, y0 - 10, (w + 6) * cols + 14, rows * lh + 16);
        if (g_hit[VK_UP] || g_hit['W']) g_sel = (g_sel + n - 1) % n; if (g_hit[VK_DOWN] || g_hit['S']) g_sel = (g_sel + 1) % n;
        if (cols > 1 && g_hit[VK_RIGHT] && g_sel + rows < n) g_sel += rows; if (cols > 1 && g_hit[VK_LEFT] && g_sel - rows >= 0) g_sel -= rows;
        int click = -1;
        for (int i = 0; i < n; i++) { float y = y0 + (i % rows) * lh, cxm = colX(i); bool hov = mx > cxm - w * 0.5f && mx < cxm + w * 0.5f && my > y - 3 && my < y + lh - 3;
            static POINT lastC; if (hov && (g_cursor.x != lastC.x || g_cursor.y != lastC.y)) g_sel = i; if (i == n - 1) lastC = g_cursor;
            if (g_sel == i) u.rect(cxm - w * 0.5f, y - 3, w, lh - 2, C(1, .78f, .1f, .18f));
            const char* label = g_page == 1 ? MENU_SET[i] : g_page == 3 ? (i < NSITES ? SITE_NAME[i] : "BACK") : MENU_MAIN[i];
            if (g_page == 1 && i < 7) { u.text(W * 0.5f - w * 0.5f + 8, y, label, g_sel == i ? HAZARD : PAPER); settingText(i, b, sizeof b); u.textf(W * 0.5f + w * 0.5f - 8, y, g_sel == i ? HAZARD : PAPER, 1, 2, "< %s >", b); }
            else u.textf(cxm, y, g_sel == i ? HAZARD : PAPER, 1, 1, "%s", label);
            if ((hov && g_mbHit[0]) || g_testClick == i) click = i; else if (hov && g_mbHit[1] && g_page == 1) changeSetting(i, -1); }
        // act only once the list is drawn: an action can switch pages, and the rest of this list must not be read as the new page
        if (click >= 0) { menuAction(click); return; }
        if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) { menuAction(g_sel); return; }
        if (g_page == 1 && (g_hit[VK_LEFT] || g_hit['A'])) changeSetting(g_sel, -1); if (g_page == 1 && (g_hit[VK_RIGHT] || g_hit['D'])) changeSetting(g_sel, 1);
        if (g_page == 3 && g_sel < NSITES) u.textf(W * 0.5f, y0 + rows * lh + 14, HAZARD, 1, 1, "%s", SITE_DESC[g_sel]);
        u.textf(W * 0.5f, (float)H - 16, GREY, 1, 1, "A CONSTRUCTION SANDBOX  -  MATERIALS AND FASTENERS AT REAL SIZES AND STRENGTHS");
        return;
    }
    // crosshair
    float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f); Col ch = C(1, 1, 1, .85f);
    if (g_tool == T_SLEDGE && g_hammerK == HK_PRY && g_pryP >= 0 && g_P[g_pryP].alive) { int ji = pryTarget(g_P[g_pryP]); if (ji >= 0) { float f = clampf(g_pryT / pryTime(g_J[ji].type), 0, 1); u.rect(cx - 20, cy + 10, 40, 3, C(0, 0, 0, .6f)); u.rect(cx - 20, cy + 10, 40 * f, 3, HAZARD); } }
    if (g_inMach < 0 || g_mach[g_inMach].kind == MK_EXCAVATOR) { u.rect(cx - 4, cy, 3, 1, ch); u.rect(cx + 2, cy, 3, 1, ch); u.rect(cx, cy - 4, 1, 3, ch); u.rect(cx, cy + 2, 1, 3, ch); }
    if (g_tool == T_SAW && g_sawP >= 0) { float f = clampf(g_sawProg / tmax(g_sawNeed, 0.01f), 0, 1); u.rect(cx - 20, cy + 10, 40, 3, C(0, 0, 0, .6f)); u.rect(cx - 20, cy + 10, 40 * f, 3, HAZARD); }
    // top left: status
    int alive = (int)g_P.size() - (int)g_freeP.size(), nbod = 0; for (const Body& bb : g_B) if (bb.alive && !bb.sphere && !bb.machine && !bb.settled) nbod++;
    u.panel(4, 4, 150, 30); u.text(9, 8, "CONSTRUCTOR", HAZARD); u.textf(9, 19, PAPER, 1, 0, "%d PIECES  %d LOOSE", alive, nbod);
    if (g_slowmo || g_physPaused || g_stress) u.textf(158, 8, ORANGE, 1, 0, "%s%s%s", g_physPaused ? "PHYSICS PAUSED  " : "", g_slowmo ? "SLOW MOTION  " : "", g_stress ? "STRESS VIEW" : "");
    // top right: the piece under the crosshair
    if (g_aim >= 0 && g_aimT < 12 && g_inMach < 0) { const Piece& p = g_P[g_aim];
        std::vector<std::string> hl; if (p.item != IT_MACHINE) { Hold h[J_COUNT] = {}; for (int ji : p.joints) if (g_J[ji].alive) addHold(h, g_J[ji]); hl = holdLines(h); if (hl.empty()) hl.push_back("NOT CONNECTED"); }
        float pw = 196; for (const std::string& s : hl) pw = tmax(pw, Ui::width(s.c_str()) + 12.0f); const float px = W - pw - 4, py = 4; u.panel(px, py, pw, 51 + 11.0f * hl.size() + (p.rebar ? 11.0f : 0.0f) + (p.item == IT_MACHINE ? 19.0f : 0.0f));
        if (p.item == IT_MACHINE) { int mi = machOfPiece(g_aim); u.text(px + 6, py + 4, mi >= 0 ? MACH_NAME[g_mach[mi].kind] : "MACHINE", HAZARD); u.text(px + 6, py + 16, "E TO GET IN", PAPER); }
        else { u.textf(px + 6, py + 4, HAZARD, 1, 0, "%s", p.item < NITEMS ? ITEMS[p.item].name : "?"); u.textf(px + pw - 6, py + 4, PAPER, 1, 2, "%.1f KG", p.mass);
            float d[3] = { p.h.x * 2 / INCH, p.h.y * 2 / INCH, p.h.z * 2 / INCH }; std::sort(d, d + 3); fmtLen(d[2], b, 32); fmtFrac(d[1], c2, 32); fmtFrac(d[0], c3, 32);
            if (d[1] >= 24) fmtLen(d[1], c2, 32); u.textf(px + 6, py + 15, PAPER, 1, 0, "%s x %s x %s", b, c2, c3);
            float ut = p.util; u.text(px + 6, py + 26, p.body >= 0 ? g_B[p.body].settled ? "AT REST" : "LOOSE" : "LOAD", PAPER); if (p.body < 0) { u.rect(px + 40, py + 27, 90, 6, C(0, 0, 0, .6f)); vec3 uc = utilCol(ut); u.rect(px + 40, py + 27, 90 * clampf(ut, 0, 1), 6, C(uc.x, uc.y, uc.z)); u.textf(px + pw - 6, py + 26, PAPER, 1, 2, "%d%%", (int)(ut * 100 + 0.5f)); }
            u.textf(px + 6, py + 37, PAPER, 1, 0, "CONDITION %d%%   %d C%s%s", (int)(100 * clampf(p.hp / tmax(p.hpMax, 1e-6f), 0, 1)), (int)p.temp, p.burning ? "  BURNING" : "", p.wet > 0 ? "  CURING" : "");
            for (size_t k = 0; k < hl.size(); k++) u.text(px + 6, py + 48 + 11 * k, hl[k].c_str(), GREY);
            if (p.rebar) u.text(px + 6, py + 48 + 11 * hl.size(), "REINFORCED", BLUE); } }
    // bottom: the hotbar
    float bw = 52, bx = floorf(W * 0.5f - T_COUNT * bw * 0.5f), by = (float)H - 22;
    for (int i = 0; i < T_COUNT; i++) { float x = bx + i * bw; bool sel = g_tool == i; u.rect(x + 1, by, bw - 2, 18, sel ? C(1, .78f, .1f, .9f) : C(.08f, .08f, .09f, .75f)); u.frame(x + 1, by, bw - 2, 18, sel ? INK : C(.35f, .35f, .37f, .9f));
        if (i < 10) u.textf(x + 3, by + 1, sel ? INK : GREY, 1, 0, "%d", (i + 1) % 10); else u.text(x + 3, by + 1, "-", sel ? INK : GREY); u.textf(x + bw * 0.5f + 2, by + 8, sel ? INK : PAPER, 1, 1, "%s", TOOL_SHORT[i]); }
    // the current tool, in words
    float ty = by - 26; std::string l1, l2;
    if (g_inMach >= 0) { const Machine& m = g_mach[g_inMach]; l1 = MACH_NAME[m.kind]; l2 = machHelp(m.kind); }
    else if (g_tool <= T_STEEL) { int it = g_slotItem[g_tool]; const Item& I = ITEMS[it]; char lb[32] = ""; if (I.lenMode) fmtLen(g_len[it], lb, sizeof lb);
        const char* ax[3] = { "RUNNING E-W", "STANDING UP", "RUNNING N-S" }; char gb[16]; fmtFrac(g_key[VK_SHIFT] ? 0.5f : GRIDS[g_gridI], gb, sizeof gb);
        snprintf(b, sizeof b, "%s %s%s  %s   %s   GRID %s%s", I.name, I.lenMode == 2 ? "SQUARE " : "", lb, ax[g_axis[it]], FM_NAME[g_mode], gb, g_rebar && (I.mat == MT_CONCRETE || MATS[I.mat].masonry) ? "   REBAR" : ""); l1 = b;
        l2 = "LMB PLACE  RMB REMOVE  WHEEL ITEM  Z/X LENGTH  R TURN  T ROLL  F FASTENER  G GRID  B REBAR"; }
    else if (g_tool == T_SLEDGE) { snprintf(b, sizeof b, "%s   (WHEEL: SLEDGE / PRY BAR / JACKHAMMER)", HAMMER_NAME[g_hammerK]); l1 = b;
        l2 = g_hammerK == HK_SLEDGE ? "HOLD LMB TO SWING. KNOCKS PIECES LOOSE, CRACKS BLOCK, PUNCHES DRYWALL" : g_hammerK == HK_PRY ? "HOLD LMB ON A PIECE: PRIES OFF ITS NAILS, SCREWS, GLUE AND MORTAR ONE JOINT AT A TIME" : "HOLD LMB: CHIPS OUT CONCRETE, BLOCK AND STONE A FISTFUL AT A TIME"; }
    else if (g_tool == T_SAW) { snprintf(b, sizeof b, "%s   (WHEEL: CIRCULAR / CHAINSAW / CUT-OFF)", SAW_NAME[g_sawK]); l1 = b;
        l2 = g_sawK == SK_CHAIN ? "HOLD LMB: TEARS THROUGH WOOD, STRAW AND FOAM. WON'T TOUCH MASONRY OR STEEL" : g_sawK == SK_CUTOFF ? "HOLD LMB: CUTS CONCRETE, BLOCK, STONE AND STEEL. SLOW IN WOOD" : "HOLD LMB ON A PIECE TO CUT IT WHERE YOU AIM. SHEETS CUT ACROSS YOUR VIEW"; }
    else if (g_tool == T_TORCH) { snprintf(b, sizeof b, "%s  +  EXTINGUISHER   (WHEEL: TORCH / FLAMETHROWER / MOLOTOV)", FIRE_NAME[g_fireK]); l1 = b;
        l2 = g_fireK == FK_TORCH ? "LMB SETS WOOD ALIGHT AND SOFTENS STEEL.  RMB PUTS FIRE OUT" : g_fireK == FK_FLAME ? "HOLD LMB: A 9 M JET OF BURNING FUEL.  RMB PUTS FIRE OUT" : "LMB THROWS ONE: IT SMASHES AND SPREADS BURNING FUEL.  RMB PUTS FIRE OUT"; }
    else if (g_tool == T_BOMB) { const BombDef& bd = BOMBS[g_bombK]; snprintf(b, sizeof b, "%s   (%d PLACED)", bd.name, (int)g_charges.size()); l1 = b;
        l2 = bd.type == 1 ? "LMB THROWS A LIT STICK (0.25 KG). WHEEL PICKS WHAT ELSE TO USE" : bd.type == 2 ? "LMB STICK IT ON, RMB LIGHTS EVERYTHING: 8 S AT 2500 C, CUTS THROUGH WHAT IT SITS ON" : "WHEEL SIZE   LMB STICK A CHARGE ON   RMB DETONATE IN SEQUENCE   Z CLEAR"; }
    else if (g_tool == T_GUN) { snprintf(b, sizeof b, "%s   (WHEEL: SLINGSHOT / RIFLE / AUTOMATIC / RPG)", WEAPONS[g_weapK].name); l1 = b; l2 = WEAPONS[g_weapK].help; }
    else { l1 = MACH_NAME[g_machineKind]; l2 = "WHEEL CHOOSE   LMB DELIVER WHERE YOU LOOK   RMB SEND ONE AWAY   E GET IN"; }
    u.textf(W * 0.5f, ty, PAPER, 1, 1, "%s", l1.c_str()); u.textf(W * 0.5f, ty + 11, GREY, 1, 1, "%s", l2.c_str());
    if (g_tool <= T_STEEL && g_gh.show && !g_gh.ok && g_inMach < 0) u.textf(cx, cy + 12, RED, 1, 1, "%s", g_gh.why);
    if (g_tool <= T_STEEL && g_gh.show && g_gh.ok && g_inMach < 0) {   // how it would be held if it went here
        const Item& I = ITEMS[g_gh.item]; Piece q = Piece(); q.alive = true; q.item = g_gh.item; q.mat = I.mat; q.h = g_gh.h; q.pos = g_gh.c; q.R = g_gh.Rm; q.body = -1; q.rebar = g_rebar && (I.mat == MT_CONCRETE || MATS[I.mat].masonry);
        Hold h[J_COUNT] = {}; previewHolds(q, g_mode, h); std::vector<std::string> l = holdLines(h); for (size_t k = 0; k < l.size(); k++) { const float w = (float)Ui::width(l[k].c_str()), y = cy + 12 + 12 * k; u.rect(cx - w * 0.5f - 3, y - 1, w + 6, 11, C(0, 0, 0, .5f)); u.text(cx - floorf(w * 0.5f), y, l[k].c_str(), PAPER); } }
    if (g_toastT > 0) { float a = clampf(g_toastT, 0, 1); int tw = Ui::width(g_toast); u.rect(W * 0.5f - tw * 0.5f - 6, 40, tw + 12.0f, 15, C(0, 0, 0, .55f * a)); u.text(W * 0.5f - tw * 0.5f, 43, g_toast, fade(HAZARD, a)); }
    if (g_time < 12 && !g_paused) { float a = clampf(12 - g_time, 0, 1); u.textf(W * 0.5f, 60, fade(PAPER, a), 1, 1, "ESC FOR THE MENU AND THE FULL LIST OF CONTROLS"); }
}

// ------------------------------------------------------------------ headless self-test (run by build.bat when obj\selftest exists)
#include "phystest.h"
#include "toppletest.h"
static bool testFlag(const char* file, char c) {   // the flag files in obj\ may hold letters that pick which tests to run
    FILE* f = fopen((std::string(g_dir) + "obj\\" + file).c_str(), "r"); if (!f) return false; int k; bool hit = c == '*'; while ((k = fgetc(f)) != EOF && k != '\n') if (k == c) hit = true; fclose(f); return hit; }
static bool siteWanted(int k) {   // numbers in obj\selftest limit the site tests and pictures to those sites
    FILE* f = fopen((std::string(g_dir) + "obj\\selftest").c_str(), "r"); if (!f) return true; char b[400]; size_t n = fread(b, 1, sizeof b - 1, f); b[n] = 0; fclose(f);
    bool any = false; for (const char* p = b; *p;) { if (*p >= '0' && *p <= '9') { char* e; if ((int)strtol(p, &e, 10) == k) return true; p = e; any = true; } else p++; } return !any; }
static void selfTest(const std::string& part) {   // part: which tests this process runs (see runTests)
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); initItemState(); g_sgrid.clear(); const bool demo = part == "demo";
    g_crashOn = !testFlag("selftest", 'o');   // 'o': without the crash landings, to compare
    if (part == "phys") { physTest(); return; }
    if (part == "pause") { pauseTest(); return; }
    if (part == "rest") { restTest(); return; }
    if (part.compare(0, 6, "topple") == 0) { toppleTest(atoi(part.c_str() + 6), false); return; }
    if (part.compare(0, 4, "land") == 0) { toppleTest(atoi(part.c_str() + 4), true); return; }
    if (demo) { // what each fastener gives on a 3.5" x 3.5" patch between pairs of materials
      int pairs[5][2] = { { IT_2X4, IT_2X4 }, { IT_W8, IT_W8 }, { IT_2X4, IT_W8 }, { IT_2X4, IT_CMU }, { IT_2X4, IT_GLASS } };
      for (int pr = 0; pr < 5; pr++) { int a = addPiece(pairs[pr][0], ITEMS[pairs[pr][0]].mat, V(.1f, .1f, .1f), V(0, 0, 0), orientQ(0, 0), false), b = addPiece(pairs[pr][1], ITEMS[pairs[pr][1]].mat, V(.1f, .1f, .1f), V(0, 0, 0), orientQ(0, 0), false);
        LOG("fasteners %s - %s:", MATS[g_P[a].mat].name, MATS[g_P[b].mat].name);
        for (int k = 0; k < FM_COUNT; k++) { int m = FM_ORDER[k]; Joint j = Joint(); j.a = a; j.b = b; j.e1 = j.e2 = 3.5f * INCH; j.type = jointTypeFor(g_P[a].mat, g_P[b].mat, m); jointCaps(j);
            LOG("   %-22s %-18s pull %8.0f N  shear %8.0f N", FM_NAME[m], JT_NAME[j.type], j.T, j.S); } }
      g_P.clear(); g_freeP.clear(); initItemState(); g_sgrid.clear(); buildDemo(); }
    auto census = [&](const char* tag) {
        int alive = 0, stat = 0, dyn = 0, j = 0; for (const Piece& p : g_P) if (p.alive) { alive++; if (p.body < 0) stat++; else dyn++; } for (const Joint& q : g_J) if (q.alive) j++;
        int nb = 0; for (const Body& b : g_B) if (b.alive && !b.sphere) nb++;
        LOG("[%s] t=%.1f  pieces %d (static %d, loose %d in %d bodies)  joints %d  comps %d", tag, (float)g_simTime, alive, stat, dyn, nb, j, (int)g_C.size());
        double up = 0, all = 0, top = 0; int awake = 0; for (const Piece& p : g_P) if (p.alive) { all += p.mass; if (p.pos.y > 4) up += p.mass; if (p.body < 0) top = tmax(top, (double)p.pos.y); } for (const Body& b : g_B) if (b.alive && !b.sleeping) awake++;
        LOG("   mass %.0f t, %.1f%% of it over 4 m up; tallest standing piece %.1f m; %d bodies awake", all / 1000, 100 * up / tmax(all, 1.0), top, awake);
        int shown = 0; for (size_t c = 0; c < g_C.size(); c++) if (g_C[c].pcs.size() > 3 && shown++ < 10) LOG("   comp %d: %d pieces, grounded %d, max util %.3f, converged %d, its %d, residual %.4f", (int)c, (int)g_C[c].pcs.size(), g_C[c].grounded ? 1 : 0, g_C[c].maxUtil, g_C[c].converged ? 1 : 0, g_C[c].its, g_C[c].res);
    };
    int evc[EV_COUNT] = { 0 };
    int nlog = 0;
    auto run = [&](float secs, const char* tag) { QueryPerformanceCounter(&t0); if (tag[0] == 's') nlog = 0; else nlog = 99; int frames = 0; double worst = 0;
        for (float t = 0; t < secs; t += 1.0f / 60) { LARGE_INTEGER a, bq; QueryPerformanceCounter(&a); simFrame(1.0f / 60, 2, 1.0f / 120); QueryPerformanceCounter(&bq); worst = tmax(worst, (bq.QuadPart - a.QuadPart) * 1000.0 / fq.QuadPart);
            for (const SimEvent& e : g_ev) { evc[e.type]++; if ((e.type == EV_SNAP || e.type == EV_JOINT) && nlog < 6) { nlog++; LOG("     %s %s at (%.2f %.2f %.2f)", e.type == EV_SNAP ? "snap" : "joint", e.type == EV_JOINT ? (e.a >= 0 && e.a < J_COUNT ? JT_NAME[e.a] : "?") : e.a >= 0 && e.a < MT_COUNT ? MATS[e.a].name : "?", e.p.x, e.p.y, e.p.z); } } g_ev.clear(); frames++; }
        LOG("   frame solver: %d steps, %d answers; %.0f factorings, %.2f ms each, biggest core %.0f", g_solveIts, g_solveRounds, g_tm[8], g_tm[7] / tmax(g_tm[8], 1.0), g_tm[9]); g_solveIts = g_solveRounds = 0;
        { std::vector<float> sp; for (const Body& b : g_B) if (b.alive && !b.sleeping) sp.push_back(len(b.v)); std::sort(sp.begin(), sp.end()); size_t n = sp.size();
          LOG("   fell asleep %d, woken by contact %d, by losing support %d, by a neighbor going %d; %d awake, speed median %.3f, 90%% under %.3f; %d contacts, at most %d solved serially", g_wakes[3], g_wakes[0], g_wakes[1], g_wakes[2], (int)n, n ? sp[n / 2] : 0, n ? sp[n * 9 / 10] : 0, (int)g_ct.size(), g_serialCt); g_serialCt = 0; memset(g_wakes, 0, sizeof g_wakes); }
        LOG("   per frame ms: topo %.2f contacts %.2f solve %.2f integ %.2f damage %.2f fire %.2f struct %.2f", g_tm[0] / frames, g_tm[1] / frames, g_tm[2] / frames, g_tm[3] / frames, g_tm[4] / frames, g_tm[5] / frames, g_tm[6] / frames); memset(g_tm, 0, sizeof g_tm);
        QueryPerformanceCounter(&t1); LOG("[%s] %d frames, %.2f ms avg, %.1f ms worst; events impact %d joint %d snap %d shatter %d crumble %d ignite %d", tag, frames, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart / frames, worst, evc[EV_IMPACT], evc[EV_JOINT], evc[EV_SNAP], evc[EV_SHATTER], evc[EV_CRUMBLE], evc[EV_IGNITE]); memset(evc, 0, sizeof evc); };
    static int nbl;   // name the first few joints that let go on each site
    void (*namer)(int) = [](int ji) { const Joint& q = g_J[ji]; if (q.type == J_FRICTION || nbl++ >= 14) return; vec3 p, n, t1v, t2v; jointWorld(q, p, n, t1v, t2v);
        LOG("     BREAK %s util %.2f at (%.2f %.2f %.2f) %s - %s", JT_NAME[q.type], q.util, p.x, p.y, p.z, q.a >= 0 && g_P[q.a].item < NITEMS ? ITEMS[g_P[q.a].item].name : "?", q.b >= 0 && g_P[q.b].item < NITEMS ? ITEMS[g_P[q.b].item].name : "GROUND"); };
    auto worstOf = [&]() {
        std::vector<std::pair<float, int>> js; for (size_t q = 0; q < g_J.size(); q++) if (g_J[q].alive) js.push_back(std::make_pair(-g_J[q].util, (int)q)); std::sort(js.begin(), js.end());
        for (size_t q = 0; q < js.size() && q < 4; q++) { const Joint& jj = g_J[js[q].second]; vec3 p, n, t1v, t2v; jointWorld(jj, p, n, t1v, t2v); LOG("   joint %s util %.3f at (%.2f %.2f %.2f) %s-%s", JT_NAME[jj.type], jj.util, p.x, p.y, p.z, MATS[g_P[jj.a].mat].name, jj.b >= 0 ? MATS[g_P[jj.b].mat].name : "GROUND"); }
        std::vector<std::pair<float, int>> ps; for (size_t q = 0; q < g_P.size(); q++) if (g_P[q].alive) ps.push_back(std::make_pair(-g_P[q].util, (int)q)); std::sort(ps.begin(), ps.end());
        for (size_t q = 0; q < ps.size() && q < 4; q++) { const Piece& pp = g_P[ps[q].second]; LOG("   piece %s util %.3f at (%.2f %.2f %.2f)", ITEMS[pp.item].name, pp.util, pp.pos.x, pp.pos.y, pp.pos.z); } };
    // the midrise: stand, lose one corner's worth of columns, then lose the whole ground floor
    auto col = [](int i, int j) { const float z[4] = { 0, 264, 360, 624 }; return V(-15.24f + i * 6.096f, 1.8f, -24 + z[j] * INCH); };
    if (part == "corner") { nbl = 0; g_breakLog = namer; buildSite(32); census("midrise built");
        { int n = 0; for (const Piece& p : g_P) if (p.alive && p.body >= 0 && n++ < 8) LOG("   not connected: %s at (%.2f %.2f %.2f), half size %.2f %.2f %.2f, %d joints", ITEMS[p.item].name, p.pos.x, p.pos.y, p.pos.z, p.h.x, p.h.y, p.h.z, (int)p.joints.size()); }
        run(1, "settle 1s"); run(4, "settle 5s"); census("midrise settled"); worstOf();
        { int n = 0; for (const Piece& p : g_P) if (p.alive && p.body >= 0 && n++ < 60 && n % 5 == 0) LOG("   loose: %s at (%.2f %.2f %.2f)", ITEMS[p.item].name, p.pos.x, p.pos.y, p.pos.z); } g_breakLog = nullptr;
        for (int i = 0; i < 2; i++) for (int j = 2; j < 4; j++) blast(col(i, j), 10); g_ev.clear();
        run(1, "midrise corner 0-1s"); census("corner"); run(2, "midrise corner 1-3s"); census("corner"); run(5, "midrise corner 3-8s"); census("corner"); return; }
    if (part == "all") { buildSite(32); run(4, "settle 4s"); for (int i = 0; i <= 5; i++) for (int j = 0; j < 4; j++) blast(col(i, j), 10); g_ev.clear();
        run(1, "midrise all 0-1s"); census("all"); run(2, "midrise all 1-3s"); census("all"); run(5, "midrise all 3-8s"); census("all"); run(6, "midrise all 8-14s"); census("all"); return; }
    if (part == "sky") { buildSite(31); run(4, "settle 4s"); census("skyscraper"); for (int i = 0; i <= 3; i++) for (int j = 0; j <= 3; j++) blast(V(-11 + i * 7.3152f, 2.5f, -46 + j * 7.3152f), 25);
        g_ev.clear(); run(2, "skyscraper collapse 0-2s"); census("skyscraper"); run(4, "skyscraper collapse 2-6s"); census("skyscraper"); run(6, "skyscraper collapse 6-12s"); census("skyscraper"); return; }
    // the tower: stand, then lose its ground-floor columns: "tower" all of them, "towerside" only the west half
    if (part == "tower" || part == "towerside") { nbl = part == "tower" ? -30 : 0; g_breakLog = namer; { double t = qnow(); buildSite(33); LOG("built in %.0f ms", qnow() - t); } census("tower built"); run(1, "settle 1s"); run(5, "settle 6s"); census("tower settled"); worstOf(); g_breakLog = nullptr;
        const bool side = part == "towerside"; if (side) { blast(TW_ORG + V(4 * TW_BX + 22, TW_Y0 + 60, 5 * TW_BZ) * INCH, 50); g_ev.clear(); run(4, "one street column gone, 4s"); census("tower less one column"); }
        for (int i = 0; i <= (side ? 6 : TW_NX); i++) for (int j = 0; j <= TW_NZ; j++) blast(TW_ORG + V(i * TW_BX + 22, TW_Y0 + 60, j * TW_BZ) * INCH, 50); g_ev.clear();
        run(1, "tower 0-1s"); census("tower"); run(2, "tower 1-3s"); census("tower"); run(5, "tower 3-8s"); census("tower"); if (side) return; run(6, "tower 8-14s"); census("tower"); return; }
    // what the machine is busy with, what a wait costs, and how the contact solver does on 1 to 8 threads with the same heap
    if (part == "sync") { auto load = [&]() { FILETIME i0, k0, u0, i1, k1, u1; GetSystemTimes(&i0, &k0, &u0); Sleep(1000); GetSystemTimes(&i1, &k1, &u1); auto d = [](FILETIME a, FILETIME b) { return (double)(((unsigned long long)b.dwHighDateTime << 32 | b.dwLowDateTime) - ((unsigned long long)a.dwHighDateTime << 32 | a.dwLowDateTime)); };
            LOG("everything else on this computer uses %.0f%% of its %d CPU threads", 100 * (1 - d(i0, i1) / tmax(d(k0, k1) + d(u0, u1), 1.0)), (int)std::thread::hardware_concurrency()); };
        load(); static const int use[5] = { 7, 5, 3, 1, 0 };
        for (int k = 0; k < 4; k++) { g_pool.threads(); g_pool.use = use[k]; int n = g_pool.threads(); static SpinBarrier b; b.n = n; b.count = 0; double t = qnow(); g_pool.run([&](int tid) { if (tid < n) for (int i = 0; i < 20000; i++) b.wait(); }); LOG("%d threads: a wait takes %.2f us", n, (qnow() - t) / 20);
            t = qnow(); for (int i = 0; i < 2000; i++) g_pool.run([](int) {}); LOG("   waking them all takes %.1f us", (qnow() - t) / 2); }
        for (int k = 0; k < 5; k++) { g_pool.use = use[k]; g_rng = 12345; buildSite(8); for (int i = 0; i <= 3; i++) for (int j = 0; j <= 3; j++) blast(V(-11 + i * 7.3152f, 1.8f, -38 + j * 7.3152f), 15); g_ev.clear(); LOG("---- %d threads", g_pool.threads()); run(2, "highrise 0-2s"); run(2, "highrise 2-4s"); }
        g_pool.use = -1; load(); return; }
    // the mast: stand in the wind, then: "mast0" one anchor of the outer ring blown up, "mast1" the foot, "mast2" one cable at a time, and saving
    if (part.compare(0, 4, "mast") == 0) { const int how = part[4] - '0'; g_breakLog = namer; nbl = 0; buildSite(34); census("mast built"); const float top0 = 1219.2f;
        auto state = [&](const char* tag) { float hi = 0, st = 0, lean = 0; int held = 0, slack = 0, sway = 0; float T0 = 1e30f, T1 = 0; vec3 tip = V(0, 0, 0); for (const Piece& p : g_P) if (p.alive) { vec3 at; mat3 R; swayPose(p, at, R); if (at.y > hi) { hi = at.y; tip = at; } if (p.body < 0) { if (at.y > st) st = at.y; if (p.sway) { sway++; lean = tmax(lean, len(V(at.x - p.pos.x, 0, at.z - p.pos.z))); } } }
            for (const Guy& g : g_guys) if (g.alive) { held++; if (g.slack || g.T <= 0) slack++; else { T0 = tmin(T0, g.T); T1 = tmax(T1, g.T); } } LOG("   %s: highest piece %.1f m of %.1f at x %.1f z %.1f, standing up to %.1f m, leaning at most %.2f m (%d pieces); %d cables, %d slack, pull %.0f to %.0f kN; bad numbers %d", tag, hi, top0, tip.x, tip.z, st, lean, sway, held, slack, T1 > 0 ? T0 / 1000 : 0.0f, T1 / 1000, g_nanFixes); };
        run(1, "settle 1s"); state("1 s"); run(5, "settle 6s"); state("6 s"); census("mast settled"); worstOf(); run(3, "settle 9s"); state("9 s");
        if (how == 2) { g_siteFile = "obj\\test_site.txt"; saveSite(); clearWorld(); loadSite(); run(5, "saved and loaded, 5s"); state("saved and loaded"); worstOf();
            for (int k = 0; k < 9; k++) { cutGuy(35 - k, 0.5f); g_ev.clear(); run(5, "a cable cut, 5s"); state("one cable less"); } g_breakLog = nullptr; return; }
        if (how == 0) blast(mastAnchor(2, 1) + V(0, 1.75f, 0), 50); else for (int k = 0; k < 4; k++) blast(V(k & 1 ? 1.6f : -1.6f, 2.5f, k & 2 ? -38.4f : -41.6f), 10); g_ev.clear();
        for (int k = 0; k < 20; k++) { run(2, "mast coming down 2s"); char t[32]; snprintf(t, sizeof t, "%d s after", 2 * (k + 1)); state(t); if (k % 5 == 4) census("mast"); } g_breakLog = nullptr; return; }
    // the Braid: "braid0" does it stand, saving, "braid1" one strand cut at the bottom, "braid2" all three, "braid3" one strand halfway up
    // Basalt the same way: "basal1" the columns along one side at the ground, "basal2" all around the outside, "basal3" one side halfway up
    const bool bas = part.compare(0, 5, "basal") == 0;
    if (bas || part.compare(0, 5, "braid") == 0) { const int how = part[5] - '0'; g_breakLog = namer; nbl = 0; { double t = qnow(); buildSite(bas ? 36 : 35); LOG("built in %.0f ms", qnow() - t); } census("braid built");
        auto state = [&](const char* tag) { float hi = 0, st = 0; int up = 0; for (const Piece& p : g_P) if (p.alive) { hi = tmax(hi, p.pos.y); if (p.body < 0) { up++; st = tmax(st, p.pos.y); } } size_t big = 0; for (const Body& b : g_B) if (b.alive) big = tmax(big, b.pcs.size()); LOG("   %s: highest piece %.0f m, standing up to %.0f m (%d pieces), biggest loose section %d pieces, %d hinges, bad numbers %d", tag, hi, st, up, (int)big, (int)g_hinges.size(), g_nanFixes);
            for (const Comp& C : g_C) if (C.pcs.size() > 1000) LOG("   group of %d: grounded %d, solving %d, converged %d, its %d, residual %.5f, max util %.2f", (int)C.pcs.size(), C.grounded, C.solving, C.converged, C.its, C.res, C.maxUtil); };
        if (!how) {   // a design check: with nothing allowed to break, the worst of each kind of member and joint, by height
            g_noBreak = true; run(4, "design check"); std::map<std::string, std::vector<float>> tab; auto put = [&](const std::string& n, float y, float u) { std::vector<float>& v = tab[n]; if (v.empty()) v.assign(8, 0); float& q = v[(int)clampf(y / 390, 0, 7)]; q = tmax(q, u); };
            for (const Joint& j : g_J) if (j.alive) { vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); if (g_P[j.a].body >= 0 || p.y < 1 || len(V(p.x, 0, p.z)) > 130) continue; put(std::string(JT_NAME[j.type]) + ": " + ITEMS[g_P[j.a].item].name + " - " + (j.b >= 0 ? ITEMS[g_P[j.b].item].name : "GROUND"), p.y, j.util); }
            for (const Piece& p : g_P) if (p.alive && len(V(p.pos.x, 0, p.pos.z)) < 130) put(std::string("piece ") + ITEMS[p.item].name, p.pos.y, p.util); for (auto& t : tab) { char s[200]; int k = 0; for (float v : t.second) k += snprintf(s + k, sizeof s - k, " %5.2f", v); LOG("   DESIGN%s  %s", s, t.first.c_str()); }
            float lean = 0; for (const Piece& p : g_P) if (p.alive) lean = tmax(lean, sqrtf((float)(p.x[0] * p.x[0] + p.x[2] * p.x[2]))); LOG("   DESIGN moves sideways at most %.2f m", lean); g_noBreak = false; }
        run(1, "settle 1s"); state("1 s"); run(5, "settle 6s"); state("6 s"); census("braid settled"); worstOf(); if (!how) { run(8, "settle 14s"); state("14 s"); g_siteFile = "obj\\test_site.txt"; saveSite(); clearWorld(); loadSite(); run(6, "saved and loaded, 6s"); state("saved and loaded"); worstOf(); g_breakLog = nullptr; return; }
        g_snapLog = 0; const int lv = how == 3 ? 100 : 0; if (bas) { int n = 0; for (const vec3& c : bsCharges(how, lv)) { blast(c, 10000); n++; } LOG("%d charges of 10,000 kg", n); } else for (int k = 0; k < 3; k++) { if (how != 2 && k) continue; BrAt b = brAt(k, lv + 0.3f); for (int j = 0; j < 4; j++) blast(b.c + (b.er * BR_SX[j] + b.et * BR_SZ[j]) * (b.a - 0.4f), 10000); } g_ev.clear();
        const double t1 = qnow(); for (int k = 0; k < 40 && qnow() - t1 < 150e3; k++) { run(2, "braid coming down 2s"); char t[32]; snprintf(t, sizeof t, "%d s after", 2 * (k + 1)); state(t); if (k % 6 == 5) census("braid"); } g_breakLog = nullptr; return; }
    if (part == "high") { buildSite(8); run(2, "settle 2s"); for (int i = 0; i <= 3; i++) for (int j = 0; j <= 3; j++) blast(V(-11 + i * 7.3152f, 1.8f, -38 + j * 7.3152f), 15);
        g_ev.clear(); run(2, "highrise collapse 0-2s"); run(4, "highrise collapse 2-6s"); census("highrise collapse"); return; }
    if (part.compare(0, 5, "sites") == 0) { const int sh = atoi(part.c_str() + 5);   // every premade site has to stand up on its own
        g_breakLog = namer; for (int k = 0; k < NSITES - 1; k++) { if (k % 4 != sh || !siteWanted(k)) continue; nbl = 0; { double t = qnow(); buildSite(k); LOG("---- site %d %s built in %.0f ms", k, SITE_NAME[k], qnow() - t); } census(SITE_NAME[k]);
            auto loose = [&](const char* what) { int n = 0; std::vector<int> per(NITEMS + 1, 0); for (const Piece& p : g_P) if (p.alive && p.body >= 0) { int it = tmin(p.item, NITEMS); if (per[it]++ < 3 && n++ < 24) LOG("   %s: %s at (%.2f %.2f %.2f), half size %.2f %.2f %.2f, %d joints", what, it < NITEMS ? ITEMS[it].name : "?", p.pos.x, p.pos.y, p.pos.z, p.h.x, p.h.y, p.h.z, (int)p.joints.size()); } for (int it = 0; it < NITEMS; it++) if (per[it] > 3) LOG("   %s: %s, %d of them", what, ITEMS[it].name, per[it]); };
            loose("not connected"); g_snapLog = 0; run(1, "settle 1s"); run(5, "settle 6s"); census(SITE_NAME[k]); loose("came loose"); worstOf(); } g_breakLog = nullptr; return; }
    if (demo) { census("built"); run(1, "settle 1s"); census("after 1s"); run(9, "settle 10s"); census("after 10s");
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
    return; }
    // the new machines and bombs on the office block
    buildSite(2); run(1, "office again");
    spawnMachine(MK_EXCAVATOR, V(0, 0.03f, -4), PI); spawnMachine(MK_TRUCK, V(14, 0.03f, 2), 0); run(2, "exc+truck"); census("exc+truck");
    { int ex = -1; for (size_t i = 0; i < g_mach.size(); i++) if (g_mach[i].kind == MK_EXCAVATOR) ex = (int)i; if (ex >= 0) { g_inMach = ex; Machine& m = g_mach[ex];
        for (int f = 0; f < 300; f++) { m.tipL = V(7.5f, f < 150 ? 3.0f : 1.0f, 0); updateMachines(1.0f / 60); if (f % 6 == 0) breakerHit(g_B[m.ball].x, g_B[m.ball].radius + 0.15f, 1.0f); simFrame(1.0f / 60, 2, 1.0f / 120); for (const SimEvent& e : g_ev) evc[e.type]++; g_ev.clear(); }
        LOG("[excavator] bucket at (%.2f %.2f %.2f) target (%.2f %.2f %.2f); events joint %d snap %d shatter %d", g_B[m.ball].x.x, g_B[m.ball].x.y, g_B[m.ball].x.z, m.tip.x, m.tip.y, m.tip.z, evc[EV_JOINT], evc[EV_SNAP], evc[EV_SHATTER]); memset(evc, 0, sizeof evc); g_inMach = -1; } }
    { int tr = -1; for (size_t i = 0; i < g_mach.size(); i++) if (g_mach[i].kind == MK_TRUCK) tr = (int)i; if (tr >= 0) { g_inMach = tr; for (int f = 0; f < 240; f++) { g_key['W'] = true; updateMachines(1.0f / 60); simFrame(1.0f / 60, 2, 1.0f / 120); g_ev.clear(); } g_key['W'] = false;
        const Piece& h = g_P[g_mach[tr].pcs[0]]; LOG("[truck] drove to (%.2f %.2f %.2f) speed %.2f", h.pos.x, h.pos.y, h.pos.z, h.body >= 0 ? len(g_B[h.body].v) : -1.0f); g_inMach = -1; } }
    { int col = -1; for (size_t i = 0; i < g_P.size(); i++) if (g_P[i].alive && g_P[i].item == IT_W14 && g_P[i].pos.y < 3) { col = (int)i; break; }
      if (col >= 0) { Charge c; c.type = 2; c.piece = col; c.serial = g_P[col].serial; c.pos = g_P[col].pos + V(0, 0, 0.08f); c.lp = mtmul(g_P[col].R, c.pos - g_P[col].pos); c.lit = true; c.fuse = 0; c.burn = 0; c.cut = false; c.kg = 1; g_charges.push_back(c);
          int before = 0; for (const Piece& p : g_P) if (p.alive && p.body < 0) before++;
          for (int f = 0; f < 600; f++) { updateCharges(1.0f / 60); simFrame(1.0f / 60, 2, 1.0f / 120); g_ev.clear(); }
          int after = 0; for (const Piece& p : g_P) if (p.alive && p.body < 0) after++; LOG("[thermite] on a column: static pieces %d -> %d, charges left %d", before, after, (int)g_charges.size()); } }
    { Throw t; t.kind = 0; t.p = V(0, 1.6f, 6); t.v = V(0, 3, -14); t.fuse = 3; t.t = 0; t.piece = -1; t.serial = 0; t.stuck = false; g_throws.push_back(t); t.kind = 1; t.v = V(2, 3, -14); g_throws.push_back(t);
      for (int f = 0; f < 300; f++) { updateThrows(1.0f / 60); simFrame(1.0f / 60, 2, 1.0f / 120); for (const SimEvent& e : g_ev) evc[e.type]++; g_ev.clear(); }
      LOG("[throws] left %d, pools %d, events snap %d shatter %d ignite %d", (int)g_throws.size(), (int)g_pools.size(), evc[EV_SNAP], evc[EV_SHATTER], evc[EV_IGNITE]); memset(evc, 0, sizeof evc); }
    blast(V(0, 1, -10), 50); run(6, "50 kg in the office"); census("office after 50 kg");
    // sanity: nothing has gone to NaN
    int bad = 0; for (const Piece& p : g_P) if (p.alive && !(p.pos.x == p.pos.x && p.pos.y == p.pos.y && p.pos.z == p.pos.z)) bad++; LOG("NaN pieces: %d", bad);
}
// The test runner: each part is its own process. Checks that only need the right answer run side by side, the benchmarks one
// at a time. People use this computer while it runs: everything together keeps to half its CPU threads (ten at most, one per
// core) and to idle priority, and the processes it starts inherit both.
static void runTests() {
    { int n = tmin((int)std::thread::hardware_concurrency(), 20); DWORD_PTR m = 0; for (int k = 0; k < n; k += 2) m |= (DWORD_PTR)1 << k; if (m) SetProcessAffinityMask(GetCurrentProcess(), m); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); }
    struct Part { std::string name; HANDLE h; }; std::vector<Part> ps; const double t0 = qnow(); const std::string obj = std::string(g_dir) + "obj\\";
    auto launch = [&](const char* mode, const std::string& name, int threads) { char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH);
        std::string c = std::string("\"") + exe + "\" --" + mode + " --part=" + name + " --threads=" + std::to_string(threads) + " "; std::vector<char> cb(c.begin(), c.end()); cb.push_back(0);
        FILE* f = fopen((obj + "test_" + name + ".txt").c_str(), "w"); if (f) fclose(f);   // so an old result can't pass for a new one
        STARTUPINFOA si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi = {}; Part p; p.name = name; p.h = 0;
        if (CreateProcessA(0, cb.data(), 0, 0, FALSE, IDLE_PRIORITY_CLASS, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); p.h = pi.hProcess; } ps.push_back(p); };
    auto collect = [&]() { for (Part& p : ps) { DWORD code = 999; if (p.h) { WaitForSingleObject(p.h, INFINITE); GetExitCodeProcess(p.h, &code); CloseHandle(p.h); }
        LOG("======== %s (exit code %u, %.0f s in)", p.name.c_str(), (unsigned)code, (qnow() - t0) / 1000);
        FILE* f = fopen((obj + "test_" + p.name + ".txt").c_str(), "r"); if (f) { char b[2000]; while (fgets(b, sizeof b, f)) { size_t n = strlen(b); while (n && (b[n - 1] == '\n' || b[n - 1] == '\r')) b[--n] = 0; LOG("%s", b); } fclose(f); } } ps.clear(); };
    if (testFlag("selftest", 'p')) { launch("selftest", "phys", 8); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }
    if (testFlag("selftest", 'k') || testFlag("selftest", 'l')) { static const int ks[10] = { 6, 8, 10, 12, 14, 15, 25, 31, 32, 33 }; for (int k = 0; k < 10; k++) launch("selftest", (testFlag("selftest", 'l') ? "land" : "topple") + std::to_string(ks[k]), 1); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }   // tall things pushed over: do they break up
    if (testFlag("selftest", 'r')) { launch("selftest", "rest", 0); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }   // does rubble turn back into scenery, and come loose when it should
    if (testFlag("selftest", 'w')) { launch("shots", "holdshots", 4); collect(); return; }
    if (testFlag("selftest", 'h')) { launch("shots", "landshots", 6); collect(); return; }   // pictures of landings, before and after
    if (testFlag("selftest", 'm')) { for (int k = 0; k < 3; k++) launch("selftest", "mast" + std::to_string(k), 3); if (testFlag("takeshots", 'm')) launch("shots", "mastshots", 3); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }   // the 4,000' mast
    if (testFlag("selftest", 'n')) { for (int k = 0; k < 4; k++) launch("selftest", "braid" + std::to_string(k), 3); if (testFlag("takeshots", 'n')) launch("shots", "braidshots", 3); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }   // the 800-story one
    if (testFlag("selftest", 'z')) { for (int k = 0; k < 4; k++) if (testFlag("selftest", (char)('0' + k))) launch("selftest", "basal" + std::to_string(k), 3); if (testFlag("takeshots", 'z')) launch("shots", "basaltshots", 4); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }   // the other 800-story one: "z0" to "z3" say which parts
    if (testFlag("selftest", 'g')) { launch("selftest", "pause", 0); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }   // does anything stop in mid-air, at the frame rates people play at
    if (testFlag("selftest", 'c')) {   // just the big collapses, one at a time, with how busy the rest of the computer is
        const char* big[4] = { "all", "sky", "high", "tower" }; for (int k = 0; k < 4; k++) { FILETIME i0, k0, u0, i1, k1, u1; GetSystemTimes(&i0, &k0, &u0); Sleep(1000); GetSystemTimes(&i1, &k1, &u1);
            auto d = [](FILETIME a, FILETIME b) { return (double)(((unsigned long long)b.dwHighDateTime << 32 | b.dwLowDateTime) - ((unsigned long long)a.dwHighDateTime << 32 | a.dwLowDateTime)); };
            LOG("the rest of this computer is %.0f%% busy", 100 * (1 - d(i0, i1) / tmax(d(k0, k1) + d(u0, u1), 1.0))); launch("selftest", big[k], 0); collect(); }
        LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }
    if (testFlag("selftest", 'b')) {   // just the buildings: does each site stand, and what does it look like
        for (int k = 0; k < 4; k++) launch("selftest", "sites" + std::to_string(k), 2); if (testFlag("takeshots", 'b')) { launch("shots", "sets0", 1); launch("shots", "sets1", 1); } collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }
    const bool self = testFlag("selftest", '*') && !testFlag("selftest", '-'), quick = testFlag("selftest", 'q'), shots = testFlag("takeshots", '*') && !testFlag("takeshots", '-');
    if (self && !quick) { for (int k = 0; k < 4; k++) launch("selftest", "sites" + std::to_string(k), 2); launch("selftest", "demo", 2); launch("selftest", "office", 2); }
    if (testFlag("selftest", 's')) { launch("selftest", "sync", 0); collect(); LOG("tests done in %.0f s", (qnow() - t0) / 1000); return; }
    if (self) launch("selftest", "towerside", 6);
    if (shots && testFlag("takeshots", 'm')) { launch("shots", "tour", 2); launch("shots", "cornershots", 6); launch("shots", "allshots", 6); }
    if (shots && testFlag("takeshots", 't')) launch("shots", "towershots", 8);
    else if (shots && !testFlag("takeshots", 'm')) { launch("shots", "old", 2); launch("shots", "sets0", 1); launch("shots", "sets1", 1); }
    collect();
    if (testFlag("playtest", 'y')) { for (int k = 0; k < 4; k++) launch("shots", "play" + std::to_string(k), k & 2 ? 1 : 4); collect(); }   // half the sites each, single-threaded and not
    const char* bench[5] = { "tower", "corner", "all", "sky", "high" }; if (self) for (int k = 0; k < (testFlag("selftest", 't') ? 1 : 5); k++) { launch("selftest", bench[k], 0); collect(); }
    LOG("tests done in %.0f s", (qnow() - t0) / 1000);
}

// ------------------------------------------------------------------ offscreen screenshots (build.bat runs these when obj\shots exists)
// The window is put beyond the edge of the desktop and never activated; pictures come from the renderer's own readback.
static void pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
static void shotRun(int frames) { for (int i = 0; i < frames; i++) { pump(); memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_wheel = 0; g_mx = g_my = 0; frame(1.0f / 60); drawHud(); g_r.draw(F); } }
static void shot(const char* name, int frames) {
    shotRun(frames - 1); pump(); memset(g_hit, 0, sizeof g_hit); frame(1.0f / 60); drawHud(); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sobj\\shots\\%s.png", g_dir, name); g_r.draw(F); LOG("shot %s", name);
}
static void lookAt(vec3 eye, vec3 target) { vec3 d = norm(target - eye); g_pl.p = eye - V(0, 1.62f, 0); g_pl.yaw = atan2f(d.x, -d.z); g_pl.pitch = asinf(d.y); g_pl.v = V(0, 0, 0); }
static void midriseShots(const std::string& part) {
    auto at = [](float x, float y, float z) { return V(-15.24f, 0, -24) + V(x, y, z) * INCH; };
    buildSite(32); g_pl.fly = true; g_paused = false; g_tool = T_BOMB;
    if (part == "tour") { lookAt(V(22, 12, 18), V(0, 9, -14)); shot("50_midrise", 60); lookAt(V(-24, 8, -42), V(0, 9, -16)); shot("51_midrise_back", 3);
    lookAt(at(300, 200, 610), at(262, 175, 420)); shot("52_living", 3); lookAt(at(262, 205, 400), at(330, 165, 600)); shot("53_living2", 3);
    lookAt(at(390, 205, 480), at(460, 160, 600)); shot("54_bedroom", 3); lookAt(at(385, 200, 375), at(470, 150, 440)); shot("55_bath", 3);
    lookAt(at(30, 200, 312), at(600, 190, 312)); shot("56_corridor", 3); lookAt(at(600, 85, 600), at(560, 60, 380)); shot("57_lobby", 3); lookAt(at(540, 205, 245), at(520, 150, 100)); shot("58_stairs", 3);
    g_stress = true; lookAt(V(22, 12, 18), V(0, 9, -14)); shot("59_stress", 3); g_stress = false; return; }
    shotRun(200);
    const float zl[4] = { 0, 264, 360, 624 }; auto charge = [&](int i, int j) { Charge c; c.kg = 10; c.lit = true; c.fuse = 0.05f; c.piece = -1; c.serial = 0; c.pos = at(i * 240.0f, 70, zl[j]); g_charges.push_back(c); };
    auto film = [&](const char* tag, const int* fr, int n) { int f = 0; for (int k = 0; k < n; k++) { double t0 = qnow(); int c = fr[k] - f; shotRun(c - 1); char nm[48]; snprintf(nm, sizeof nm, "%s_%03d", tag, fr[k]); double t = qnow() - t0; shot(nm, 1); f = fr[k]; LOG("%s: frames to %d took %.1f ms each (sim and drawing)", tag, f, t / tmax(c - 1, 1));
        for (const Comp& C : g_C) if (C.grounded && C.pcs.size() > 200) LOG("   standing group: %d pieces, solving %d, converged %d, its %d, residual %.5f, max util %.2f", (int)C.pcs.size(), C.solving, C.converged, C.its, C.res, C.maxUtil); } };
    if (part == "cornershots") { lookAt(V(-30, 9, 22), V(-4, 9, -14)); for (int i = 0; i < 2; i++) for (int j = 2; j < 4; j++) charge(i, j); { int fr[5] = { 20, 60, 100, 160, 400 }; film("60_corner", fr, 5); } return; }
    lookAt(V(26, 12, 24), V(0, 8, -14)); for (int i = 0; i < 6; i++) for (int j = 0; j < 4; j++) charge(i, j); { int fr[6] = { 20, 60, 100, 150, 240, 600 }; film("61_all", fr, 6); }
}
static void towerShots() {
    buildSite(33); resetPlayer(); g_paused = false; g_tool = T_BOMB; shot("70_tower_start", 30); g_pl.fly = true;
    lookAt(V(170, 60, 230), V(0, 185, -42)); shot("71_tower", 3); lookAt(V(45, 1.7f, 30), V(0, 30, -14)); shot("72_tower_street", 3); lookAt(V(60, 330, 40), V(0, 300, -42)); shot("73_tower_top", 3);
    vec3 in = TW_ORG + V(6.2f * TW_BX, TW_Y0 + 4 * TW_FH + 64, 3.8f * TW_BZ) * INCH; lookAt(in, in + V(-10, -1.0f, -4)); shot("74_tower_inside", 3);
    g_stress = true; lookAt(V(170, 60, 230), V(0, 185, -42)); shot("75_tower_stress", 60); g_stress = false;
    for (int i = 0; i <= TW_NX; i++) for (int j = 0; j <= TW_NZ; j++) { Charge c; c.kg = 50; c.lit = true; c.fuse = 0.05f + i * 0.08f; c.piece = -1; c.serial = 0; c.pos = TW_ORG + V(i * TW_BX + 22, TW_Y0 + 60, j * TW_BZ) * INCH; g_charges.push_back(c); }
    int f = 0; const int fr[6] = { 60, 150, 270, 420, 660, 1000 }; for (int k = 0; k < 6; k++) { double t0 = qnow(); shotRun(fr[k] - f - 1); LOG("tower film: frames to %d took %.1f ms each (sim and drawing)", fr[k], (qnow() - t0) / (fr[k] - f - 1)); char nm[48]; snprintf(nm, sizeof nm, "76_tower_%04d", fr[k]); shot(nm, 1); f = fr[k]; }
}
static void playTest(int half);
static void braidShots() {
    buildSite(35); resetPlayer(); g_paused = false; g_tool = T_BOMB; shotRun(60); shot("90_braid_start", 30); g_pl.fly = true;
    g_paused = true; g_page = 3; g_sel = 35; shot("89_braid_menu", 3); g_page = 0; g_paused = false;
    lookAt(V(1500, 500, 2300), V(0, 1500, 0)); shot("91_braid", 3); lookAt(V(260, 60, 330), V(0, 260, 0)); shot("92_braid_low", 3); lookAt(V(2, 1.7f, 30), V(0, 900, 0)); shot("93_braid_up", 3);
    { const float y = BR_Y0 + 100 * BR_MOD, R = brRadius(0.5f); lookAt(V(R * 1.9f, y + 45, R * 1.5f), V(0, y, 0)); shot("94_braid_town", 3); const float y1 = BR_Y0 + 25 * BR_MOD, R1 = brRadius(0.125f); lookAt(V(-R1 * 1.6f, y1 + 60, R1 * 1.2f), V(0, y1, 0)); shot("95_braid_town1", 3); BrAt a = brAt(0, 25), b = brAt(1, 25); vec3 m = (a.c + b.c) * 0.5f, d = norm(b.c - a.c); lookAt(m - d * 40 + V(0, 1.9f, 0), m + d * 40 + V(0, 3, 0)); shot("96_braid_street", 3); }
    lookAt(V(90, 3150, 120), V(0, 3070, 0)); shot("97_braid_crown", 3); g_stress = true; lookAt(V(1500, 500, 2300), V(0, 1500, 0)); shot("98_braid_stress", 3); g_stress = false;
    { double t = qnow(); shotRun(120); LOG("standing: %.2f ms a frame, sim and drawing", (qnow() - t) / 120); }
    lookAt(V(2300, 700, 2600), V(0, 1300, 0)); { BrAt b = brAt(0, 0.3f); for (int j = 0; j < 4; j++) { Charge c; c.kg = 10000; c.lit = true; c.fuse = 0.05f + 0.2f * j; c.piece = -1; c.serial = 0; c.pos = b.c + (b.er * BR_SX[j] + b.et * BR_SZ[j]) * (b.a - 0.4f); g_charges.push_back(c); } }
    const double t1 = qnow(); int f = 0; const int fr[10] = { 60, 240, 540, 840, 1140, 1440, 1800, 2200, 2700, 3600 }; for (int k = 0; k < 10 && qnow() - t1 < 200e3; k++) { double t0 = qnow(); shotRun(fr[k] - f - 1); LOG("braid film: frames to %d took %.1f ms each (sim and drawing)", fr[k], (qnow() - t0) / (fr[k] - f - 1)); char nm[48]; snprintf(nm, sizeof nm, "99_braid_%04d", fr[k]); shot(nm, 1); f = fr[k]; }
    vec3 m = V(0, 0, 0); float n = 0; for (const Piece& p : g_P) if (p.alive && p.body >= 0) { m += p.pos; n += 1; } if (n > 0) m = m / n; lookAt(m + V(500, 420, 700), m); shot("99_braid_wreck", 3);
}
static void basaltShots() {
    buildSite(36); resetPlayer(); g_paused = false; g_tool = T_BOMB; shotRun(60); shot("50_basalt_start", 30); g_pl.fly = true;
    g_paused = true; g_page = 3; g_sel = 36; shot("49_basalt_menu", 3); g_page = 0; g_paused = false;
    lookAt(V(1100, 900, 1900), V(0, 1550, 0)); shot("51_basalt", 3); lookAt(V(-1500, 900, 1500), V(0, 1550, 0)); shot("51_basalt_back", 3); lookAt(V(-250, 330, 480), V(0, 330, 0)); shot("52_basalt_low", 3);
    for (int q = 0; q < 3; q++) { const int k = q == 0 ? 0 : q == 1 ? 7 : 14; const vec3 c = g_bs.c[k] + V(0, bsY(bsH(k)), 0), d = bsDir(g_bs.up[k]), a = bsAlong(g_bs.up[k]); lookAt(c + norm(V(c.x, 0, c.z)) * 52 + V(0, 36, 0), c + V(0, 4, 0)); char nm[32]; snprintf(nm, sizeof nm, "53_basalt_garden%d", k); shot(nm, 3);
        if (q == 1) { lookAt(c - d * 15 + a * 3 + V(0, 2.1f, 0), c + d * 14 + V(0, 12, 0)); shot("54_basalt_walk", 3); } }
    { const float y = bsY(120); lookAt(V(560, y + 420, 420), V(0, y - 40, 0)); shot("55_basalt_stair", 3); } lookAt(V(150, 3150, 190), V(0, 3095, 0)); shot("56_basalt_crown", 3); g_stress = true; lookAt(V(1100, 900, 1900), V(0, 1550, 0)); shot("57_basalt_stress", 3); g_stress = false;
    { double t = qnow(); shotRun(120); LOG("standing: %.2f ms a frame, sim and drawing", (qnow() - t) / 120); }
    lookAt(V(1600, 700, 2700), V(0, 1300, 0)); { int j = 0; for (const vec3& p : bsCharges(1, 0)) { Charge c; c.kg = 10000; c.lit = true; c.fuse = 0.05f + 0.1f * j++; c.piece = -1; c.serial = 0; c.pos = p; g_charges.push_back(c); } }
    const double t1 = qnow(); int f = 0; const int fr[10] = { 60, 240, 540, 840, 1140, 1440, 1800, 2200, 2700, 3600 }; for (int k = 0; k < 10 && qnow() - t1 < 240e3; k++) { double t0 = qnow(); shotRun(fr[k] - f - 1); LOG("basalt film: frames to %d took %.1f ms each (sim and drawing)", fr[k], (qnow() - t0) / (fr[k] - f - 1)); char nm[48]; snprintf(nm, sizeof nm, "58_basalt_%04d", fr[k]); shot(nm, 1); f = fr[k]; }
}
static void landShots() {   // the 102-story tower and the high-rise coming down on their side, by the old rules and the new
    static const int site[2] = { 33, 8 }; for (int s = 0; s < 2; s++) for (int on = 0; on < 2; on++) { g_crashOn = on != 0; buildSite(site[s]); resetPlayer(); g_paused = false; g_tool = T_BOMB; g_pl.fly = true; shotRun(30); float H = 0; int j0 = 0; layDown(H, j0);
        const float L = H * 1.05f; int f = 0; const int fr[4] = { 5, 90, 210, 420 }; for (int k = 0; k < 4; k++) { lookAt(V(L * 0.45f, L * 0.45f, L * 0.95f), V(L * 0.45f, L * 0.05f, 0)); shotRun(fr[k] - f - 1); char nm[48]; snprintf(nm, sizeof nm, "70_land%d_%s_%03d", site[s], on ? "new" : "old", fr[k]); shot(nm, 1); f = fr[k]; } }
    g_crashOn = true;
}
static void mastShots() {
    buildSite(34); resetPlayer(); g_paused = false; g_tool = T_BOMB; shotRun(60); shot("80_mast_start", 30); g_pl.fly = true;
    lookAt(V(700, 160, 820), V(0, 560, -40)); shot("81_mast", 3); lookAt(V(14, 1230, -14), V(0, 1190, -40)); shot("82_mast_top", 3); lookAt(V(7, 541, -28), V(0, 536, -40)); shot("83_mast_level", 3);
    { vec3 q = mastAnchor(0, 3); lookAt(q + V(9, 4, 7), q + V(-3, 2.4f, -4)); shot("84_mast_anchor", 3); } lookAt(V(38, 14, 4), V(6, 4, -40)); shot("85_mast_foot", 3); g_stress = true; lookAt(V(30, 260, 10), V(0, 262, -40)); shot("86_mast_stress", 3); g_stress = false; lookAt(V(3, 1.7f, -30), V(0, 60, -41)); shot("87_mast_up", 3);
    { double t = qnow(); shotRun(120); LOG("standing: %.2f ms a frame, sim and drawing", (qnow() - t) / 120); }
    lookAt(V(500, 60, 900), V(0, 520, -40)); { Charge c; c.kg = 50; c.lit = true; c.fuse = 0.05f; c.piece = -1; c.serial = 0; c.pos = mastAnchor(2, 1) + V(0, 1.75f, 0); g_charges.push_back(c); }
    int f = 0; const int fr[9] = { 60, 240, 420, 600, 780, 960, 1200, 1500, 2000 }; for (int k = 0; k < 9; k++) { double t0 = qnow(); shotRun(fr[k] - f - 1); LOG("mast film: frames to %d took %.1f ms each (sim and drawing)", fr[k], (qnow() - t0) / (fr[k] - f - 1)); char nm[48]; snprintf(nm, sizeof nm, "88_mast_%04d", fr[k]); shot(nm, 1); f = fr[k]; }
    lookAt(V(120, 40, 60), V(0, 5, -40)); shot("89_mast_down", 3);
}
static void siteShots(int half) {   // every second site, each framed from its own bounding box
    for (int k = half; k < NSITES - 1; k += 2) { if (!siteWanted(k)) continue; buildSite(k); g_pl.fly = true; vec3 mn = V(1e9f, 1e9f, 1e9f), mx = -mn;
        for (const Piece& p : g_P) if (p.alive) { vec3 h = aabbHalf(p); for (int a = 0; a < 3; a++) { mn[a] = tmin(mn[a], p.pos[a] - h[a]); mx[a] = tmax(mx[a], p.pos[a] + h[a]); } }
        vec3 c = (mn + mx) * 0.5f, e = mx - mn; float s = tmax(e.x, tmax(e.y, e.z)); lookAt(c + V(0.38f * s + 4, 0.26f * s + 3, 0.55f * s + 6), c);
        char nm2[32]; snprintf(nm2, sizeof nm2, "s%02d", k); shot(nm2, 40); resetPlayer(); snprintf(nm2, sizeof nm2, "s%02d_start", k); shot(nm2, 3); }
}
static void runShots(const std::string& part) {
    CreateDirectoryA((std::string(g_dir) + "obj\\shots").c_str(), 0); g_r.shotK = 1;
    if (part.compare(0, 4, "play") == 0) { initItemState(); playTest(atoi(part.c_str() + 4) & 1); return; }
    if (part == "tour" || part == "cornershots" || part == "allshots") { initItemState(); g_time = 20; midriseShots(part); return; }
    if (part == "holdshots") { initItemState(); g_time = 20; buildSite(NSITES - 1); resetPlayer(); g_paused = false;   // what the info box and the ghost say about joints: the same beam end on a wide and on a narrow post
        for (int k = 0; k < 4; k++) { const float x = k * 1.5f, w = k & 1 ? 2.0f : 4.0f; int a = placePiece(k < 2 ? IT_HSS : IT_4X4, V(24, w, 4) * (INCH * .5f), V(x, 12 * INCH, 0), orientQ(1, 0), false, FM_WELD, true); int b = placePiece(k < 2 ? IT_HSS : IT_4X4, V(24, 4, 4) * (INCH * .5f), V(x, 26 * INCH, 0), orientQ(0, 0), false, k < 2 ? FM_WELD : FM_NAILS, true); (void)a;
            Hold h[J_COUNT] = {}; for (int ji : g_P[b].joints) addHold(h, g_J[ji]); for (const std::string& s : holdLines(h)) LOG("post %d: %s", k, s.c_str()); }
        g_tool = T_SLEDGE; for (int k = 0; k < 4; k++) { lookAt(V(k * 1.5f, 1.3f, 1.6f), V(k * 1.5f, 26 * INCH, 0)); char nm[32]; snprintf(nm, sizeof nm, "60_hold%d", k); shot(nm, 6); }
        g_tool = T_STEEL; g_mode = FM_WELD; lookAt(V(0, 1.6f, 1.5f), V(0, 28 * INCH, 0)); shot("61_ghost_weld", 6); g_tool = T_LUMBER; g_mode = FM_NAILS; lookAt(V(3, 1.6f, 1.5f), V(3, 28 * INCH, 0)); shot("62_ghost_nails", 6); return; }
    if (part == "landshots") { initItemState(); g_time = 20; landShots(); return; }
    if (part == "braidshots") { initItemState(); g_time = 20; braidShots(); return; }
    if (part == "basaltshots") { initItemState(); g_time = 20; basaltShots(); return; }
    if (part == "mastshots") { initItemState(); g_time = 20; mastShots(); return; }
    if (part == "towershots") { initItemState(); g_time = 20; towerShots(); return; }
    if (part.compare(0, 4, "sets") == 0) { initItemState(); g_paused = false; g_time = 20; siteShots(atoi(part.c_str() + 4)); return; }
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
    g_inMach = -1; g_paused = true; shot("11_menu", 3); g_page = 2; shot("12_help", 3); g_page = 3; g_sel = 2; shot("13_sites", 3); g_page = 0; g_paused = false;
    buildSite(2); g_pl.fly = true;
    spawnMachine(MK_EXCAVATOR, V(0, 0.03f, -4), PI); spawnMachine(MK_TRUCK, V(8, 0.03f, 0), 0.6f); shotRun(30);
    { int ex = (int)g_mach.size() - 2; g_inMach = ex; g_pl.yaw = -0.7f; g_pl.pitch = -0.3f; g_mach[ex].tipL = V(7, 3.5f, 0); shotRun(120); shot("21_excavator", 2); g_inMach = -1; }
    { Charge c; c.kg = 10; c.lit = true; c.fuse = 0.05f; c.pos = V(0, 1.0f, -9.6f); g_charges.push_back(c); }
    lookAt(V(10, 4, 4), V(0, 3, -14)); shotRun(8); shot("22_office_blast", 3); shotRun(120); shot("23_office_after", 2);
    { Pool pl; pl.p = V(4, 0.03f, -2); pl.t = 12; pl.r = 1.2f; g_pools.push_back(pl); }
    g_tool = T_TORCH; g_fireK = FK_FLAME; g_mb[0] = true; lookAt(V(7, 1.7f, 2), V(0, 1, -9)); shotRun(90); shot("24_flamethrower", 2); g_mb[0] = false; g_tool = T_BOMB;
    // the weapons on the ten-story high-rise's glass front
    { buildSite(8); g_tool = T_GUN; g_weapK = WK_AUTO; lookAt(V(2, 1.7f, -3), V(0, 5, -16)); shotRun(2); int s0 = (int)g_P.size(); g_mb[0] = true; shotRun(70); shot("40_autorifle", 2); g_mb[0] = false;
      LOG("auto rifle: %d pieces before, %d after, %d tracers", s0, (int)g_P.size(), (int)g_tracers.size());
      g_weapK = WK_RIFLE; lookAt(V(-4, 1.7f, -3), V(-6, 3, -16)); shotRun(2); for (int k = 0; k < 6; k++) { fireWeapon(); shotRun(20); } shot("41_rifle", 2);
      g_weapK = WK_SLING; lookAt(V(6, 1.7f, -6), V(6, 2.5f, -16)); shotRun(2); for (int k = 0; k < 5; k++) { fireWeapon(); shotRun(25); } shot("42_slingshot", 2);
      g_weapK = WK_RPG; lookAt(V(0, 1.7f, 6), V(0, 4, -16)); shotRun(2); double t0 = qnow(); fireWeapon(); shotRun(16); shot("43_rpg_hit", 2); shotRun(60); shot("44_rpg_after", 2);
      LOG("rpg: %.0f (timer units) for 80 frames, %d pieces, %d throws left", (qnow() - t0) * 1000, (int)g_P.size(), (int)g_throws.size()); g_tool = T_BOMB; }
    // the big ones
    buildSite(8); g_pl.fly = true; lookAt(V(48, 34, 22), V(0, 26, -27)); shot("25_highrise", 60);
    for (int i = 0; i <= 3; i++) for (int j = 0; j <= 3; j++) { Charge c; c.kg = 15; c.lit = true; c.fuse = 0.05f; c.piece = -1; c.serial = 0; c.pos = V(-11 + i * 7.3152f, 1.8f, -38 + j * 7.3152f); g_charges.push_back(c); }
    lookAt(V(40, 20, 20), V(0, 12, -27));
    { LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&a); shotRun(120); QueryPerformanceCounter(&b); LOG("high-rise collapse, 120 rendered frames: %.2f ms per frame (sim + draw)", (b.QuadPart - a.QuadPart) * 1000.0 / fq.QuadPart / 120); }
    shot("28_highrise_falling", 2);
    { LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&a); shotRun(240); QueryPerformanceCounter(&b); LOG("high-rise rubble, 240 rendered frames: %.2f ms per frame (sim + draw)", (b.QuadPart - a.QuadPart) * 1000.0 / fq.QuadPart / 240); }
    shot("29_highrise_down", 2);
}
// play every site the way a player does: pick it from the menu, walk in, set off charges, watch it come down
static void playTest(int half) {
    LARGE_INTEGER fq; QueryPerformanceFrequency(&fq);
    auto now = [&]() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart * 1000.0 / fq.QuadPart; };
    auto timed = [&](int frames, double& worst, double& sum) { for (int i = 0; i < frames; i++) { double a = now(); shotRun(1); double d = now() - a; worst = tmax(worst, d); sum += d; } };
    LOG("== playing with %d threads", g_pool.threads());
    for (int k = half; k < NSITES; k += 2) { LOG("play %d %s", k, SITE_NAME[k]); g_page = 3; g_paused = true; double t0 = now(); g_testClick = k; shotRun(1); g_testClick = -1; double tb = now() - t0;
        if (g_paused || g_site != k) LOG("   MENU CLICK DID NOT LOAD THE SITE"); g_tool = T_BOMB;
        double w1 = 0, s1 = 0, w2 = 0, s2 = 0;
        g_key['W'] = true; timed(90, w1, s1); g_key['W'] = false;
        vec3 mn = V(1e9f, 1e9f, 1e9f), mx = -mn; int n = 0; for (const Piece& p : g_P) if (p.alive) { n++; for (int a = 0; a < 3; a++) { mn[a] = tmin(mn[a], p.pos[a]); mx[a] = tmax(mx[a], p.pos[a]); } }
        if (n) for (int b = 0; b < 4; b++) blast(V(mn.x + (mx.x - mn.x) * (0.2f + 0.2f * b), 1.2f, mn.z + (mx.z - mn.z) * (b & 1 ? 0.7f : 0.3f)), 25);
        timed(300, w2, s2); int alive = 0, dyn = 0; for (const Piece& p : g_P) if (p.alive) { alive++; if (p.body >= 0) dyn++; }
        LOG("   build %.0f ms; standing %.1f avg %.1f worst; wrecking %.1f avg %.1f worst; %d pieces, %d loose; bad numbers caught %d", tb, s1 / 90, w1, s2 / 300, w2, alive, dyn, g_nanFixes); g_nanFixes = 0; }
}
// if the game ever goes down, leave a note next to the exe saying where, so it can be sent back and fixed
static LONG WINAPI crashLog(EXCEPTION_POINTERS* e) {
    char b[512]; int alive = 0; for (const Piece& p : g_P) if (p.alive) alive++;
    snprintf(b, sizeof b, "CONSTRUCTOR crashed: exception %08X at exe+0x%llX\nsite %d %s, %d pieces, %d bodies, %d contacts, tool %d, fasteners %d, bad numbers caught %d",
        (unsigned)e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0)),
        g_site, g_site >= 0 && g_site < NSITES ? SITE_NAME[g_site] : "?", alive, (int)g_B.size(), (int)g_ct.size(), g_tool, g_mode, g_nanFixes);
    LOG("%s", b);
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%sconstructor_crash.txt", g_dir); FILE* f = fopen(p, "w"); if (f) { fprintf(f, "%s\n", b); fclose(f); }
    if (!g_quiet) MessageBoxA(0, (std::string(b) + "\n\nThis was saved to constructor_crash.txt next to the game.").c_str(), "CONSTRUCTOR", MB_OK | MB_ICONERROR);
    return EXCEPTION_CONTINUE_SEARCH;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    SetUnhandledExceptionFilter(crashLog);
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    auto arg = [&](const char* k) { const char* p = strstr(cmd, k); std::string v; if (p) for (p += strlen(k); *p && *p != ' '; p++) v += *p; return v; };
    const std::string part = arg("--part="); { int nth = atoi(arg("--threads=").c_str()); if (nth > 0) g_pool.use = nth - 1; }
    char lp[MAX_PATH]; snprintf(lp, MAX_PATH, "%sobj\\%s%s.txt", g_dir, part.empty() ? "tests" : "test_", part.c_str());
    if (strstr(cmd, "--runtests")) { g_log = fopen(lp, "w"); g_quiet = true; runTests(); if (g_log) fclose(g_log); return 0; }
    if (strstr(cmd, "--selftest")) { g_log = fopen(lp, "w"); g_quiet = true; selfTest(part); if (g_log) fclose(g_log); return 0; }
    bool shots = strstr(cmd, "--shots") != 0;
    if (!shots) snprintf(lp, MAX_PATH, "%sconstructor.log", g_dir); g_log = fopen(lp, "w"); g_quiet = shots; if (!shots) loadCfg(); bool windowed = strstr(cmd, "--windowed") != 0 || shots; int keepFs = cfg.fullscreen; if (windowed) cfg.fullscreen = 0;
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
    g_r.init(g_wnd, hi, shots ? false : cfg.vsync != 0, shots ? 720 : linesFor(cfg.lines));
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    if (shots) { runShots(part); g_r.shutdown(); if (g_log) fclose(g_log); return 0; }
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
