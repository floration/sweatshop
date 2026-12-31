// CRABFOX - an endless forward-scrolling bullet-hell rail shooter. You are a flying crab.
// Raw Win32 + Vulkan + waveOut. No third-party code beyond the Khronos headers that declare the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "game.h"
#include "ui.h"
#include "gif.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "CRABFOX", MB_ICONERROR | MB_OK); ExitProcess(1); }

static char g_dir[MAX_PATH];
// textPx: how tall the HUD font's capitals are, in game pixels (the comms font follows it). baseLines: the game's base
// resolution, in lines (360 = 640x360 at 16:9); fewer lines = chunkier pixels and a bigger UI, more = finer and smaller
struct Config { int fullscreen, vsync, volume, impactRings, textPx, baseLines; };
static Config cfg = { 0, 1, 80, 0, 32, 360 };   // goochie: Bigdex at 32 px on the 720p UI, the game on a 640x360 base
static const int CFG_VERSION = 6;   // older crabfox.cfg files (no version) get the new text/base defaults
static const int TEXT_MIN = 12, TEXT_MAX = 56, BASE_MIN = 180, BASE_MAX = 720, BASE_STEP = 30;
static void loadCfg() {
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scrabfox.cfg", g_dir); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[64]; int ver = 0;
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %63s", k, v) == 2) { if (!strcmp(k, "fullscreen")) cfg.fullscreen = atoi(v) & 1; if (!strcmp(k, "vsync")) cfg.vsync = atoi(v) & 1; if (!strcmp(k, "volume")) cfg.volume = (int)clampf((float)atoi(v), 0, 100); if (!strcmp(k, "impact_rings")) cfg.impactRings = atoi(v) & 1;
        if (!strcmp(k, "text_px")) cfg.textPx = clampi(atoi(v), TEXT_MIN, TEXT_MAX); if (!strcmp(k, "base_lines")) cfg.baseLines = clampi(atoi(v), BASE_MIN, BASE_MAX); if (!strcmp(k, "version")) ver = atoi(v); }
    if (ver < CFG_VERSION) { cfg.textPx = 32; cfg.baseLines = 360; }
    fclose(f);
}
static void saveCfg() { char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scrabfox.cfg", g_dir); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "version %d\n", CFG_VERSION); fprintf(f, "fullscreen %d\nvsync %d\nvolume %d\nimpact_rings %d\ntext_px %d\nbase_lines %d\n", cfg.fullscreen, cfg.vsync, cfg.volume, cfg.impactRings, cfg.textPx, cfg.baseLines); fclose(f); }
static long long loadBest() { char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scrabfox.sav", g_dir); FILE* f = fopen(p, "r"); if (!f) return 0; long long b = 0; if (fscanf(f, "%lld", &b) != 1) b = 0; fclose(f); return b; }
static void saveBest(long long b) { char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scrabfox.sav", g_dir); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "%lld\n", b); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_quit, g_resized, g_hideCursor; static POINT g_cursor = { 640, 360 };
static std::string g_typed; static float g_wheel = 0;   // this frame's typed characters and mouse wheel notches (the editor)
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; }
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); ClipCursor(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT && g_hideCursor) { SetCursor(0); return TRUE; } break;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
    case WM_CHAR: if (wp >= 32 && wp < 127) g_typed += (char)wp; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.0f; return 0;
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 759 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
}
static void clip(bool on) { if (on && g_focus) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); } else ClipCursor(0); }

// ------------------------------------------------------------------ the rest of the program
enum State { ST_TITLE, ST_PLAY, ST_PAUSE, ST_OVER, ST_MAP, ST_EDIT, ST_BEST, ST_LSEL };
// where a run came from, so it goes back there: the title's test tiles, a node on the world map, or the editor's test fly
enum Origin { OR_TITLE, OR_MAP, OR_EDIT }; static Origin g_origin = OR_TITLE;
static Renderer R; static Game G; static Audio A; static FrameDesc F; static State g_state = ST_TITLE; static float g_clock, g_overT; static bool g_newBest;
static const float TAN_HALF_FOV = .70f;   // 70 degrees tall

// goochie: the UI is drawn at 720p, on its own canvas over the low-res game. UI_W follows the window's shape
static const float UI_H = 720; static float UI_W = 1280;
static void uiCanvas() { if (R.W > 0 && R.H > 0) UI_W = floorf(UI_H * R.W / (float)R.H + .5f); F.uiW = UI_W; F.uiH = UI_H; }
static void setupFrame(float t) {
    uiCanvas();
    F.time = t; F.ty = TAN_HALF_FOV; F.tx = F.ty * R.W / (float)R.H;
    float u = G.uw, vd = G.vd;   // level 1 is under water: blue fog that closes in. The loading box: black, with stars
    // the canyon (dark): navy water
    F.fogCol = mix(mix(mix(V(1.0f, .50f, .42f), V(.05f, .30f, .46f), u), V(.06f, .11f, .36f), G.dark), V(.004f, 0, .018f), vd); F.skyTop = V(.10f, .06f, .30f); F.fogD = (330 - 175 * u - 45 * G.dark) * (1 - vd) + 260 * vd; F.amb = .38f + .06f * u - .12f * G.dark; F.uw = u * (1 - vd); F.vd = vd; F.dark = G.dark * (1 - vd); F.cloudy = 0;
    if (G.look && !G.mystic) {   // goochie: a jungle level: that look's own fog and sky, fading to the loading box's black
        G.lookSky(F); F.dim *= 1 - vd; F.bolt *= 1 - vd; F.fogCol = mix(F.fogCol, V(.004f, 0, .018f), vd); F.fogD = F.fogD * (1 - vd) + 260 * vd; F.vd = tmax(F.vd * (1 - vd), vd); F.cloudy *= 1 - vd; F.stars *= 1 - vd; F.cool *= 1 - vd; F.moon *= 1 - vd; F.uw = 0; F.dark = 0; }
    if (G.mystic) { float br = .5f + .5f * sinf(t * .22f), br2 = .5f + .5f * sinf(t * .13f + 2);   // the colours breathe: indigo, toward teal, toward magenta
        F.fogCol = V(.03f + .07f * br2, .05f + .06f * (1 - br2) * br, .20f + .06f * br); F.skyTop = V(.04f, .02f, .16f); F.fogD = 120; F.amb = .16f; F.dark = 0; F.cloudy = 1; }   // cloudy under water = night in the shaders   // goochie: the title's night sea
    F.flash = G.flash; F.hurt = tmax(0.0f, G.hurtT) * 1.3f; F.fade = G.fadeK;
}
static vec3 cursorAim(float cx, float cy) {   // cx, cy in UI (720p) pixels
    float nx = cx / UI_W * 2 - 1, ny = cy / UI_H * 2 - 1; return norm(V(nx * F.tx, -ny * F.ty, -1));
}
static bool project(vec3 p, float& sx, float& sy) {   // to UI (720p) pixels
    vec3 d = p - F.cam; if (d.z > -.1f) return false; float iz = 1 / -d.z; sx = (d.x * iz / F.tx * .5f + .5f) * UI_W; sy = (-d.y * iz / F.ty * .5f + .5f) * UI_H; return true;
}
// one health pip: a little pixel crab (open pincers, eyes on stalks, legs), dark outline; empty ones are a dim silhouette
// the size of one pixel of the HUD's little pixel-art bits (pips, bars, crosshair): grows with the text size
static float uiPx() { return (float)tmax(1, (int)(g_pf.cap / 12.0f)); }
// little pixel icons for the HUD counters (goochie: icons instead of the words), drawn s px per cell, top-left at x,y
// one colour, like a glyph of the font (goochie): solid silhouettes with the details cut out
static void pixIcon(Ui& u, float x, float y, float s, const char* const* M, int rows, Col col) {
    const int sd = Ui::shadowPx();
    for (int step = sd; step >= 0; step--) {   // a drop shadow stepped down-right first, exactly like the font's
        Col cc = step == 0 ? col : C(0, 0, 0, col.a * (step == sd ? .8f : .45f)); float ox = x + step, oy = y + step;
        for (int r = 0; r < rows; r++) for (int c = 0; M[r][c];) { if (M[r][c] != '#') { c++; continue; } int e = c; while (M[r][e] == '#') e++; u.rect(ox + c * s, oy + r * s, (e - c) * s, s, cc); c = e; } }
}
// goochie: the icons are drawn at twice the detail now the UI is 720p (18 cells across, half-size cells: same size on screen)
static float iconPx() { return (float)tmax(1, (int)(g_pf.cap / 16.0f + .5f)); }   // one icon cell in UI pixels
static const char* JELLY_ICON[17] = {
    "......######......", "....##########....", "...############...", "..###..#########..", ".###.############.", ".##.#############.",
    "##################", "##################", ".#..#..#..#..#..#.", ".#..#..#..#..#..#.", "..#..#..#..#..#...", "..#..#..#..#..#...",
    ".#..#..#..#..#....", ".#..#..#..#..#....", "..#..#..#..#..#...", "..#..#..#..#..#...", ".#..#..#..#..#...." };
// goochie: a crab seen from above: two big open pincers out in front, eyes on stalks, a wide oval shell, legs splayed out the sides
static const int CRAB_H = 16;
static const char* CRAB_ICON[CRAB_H] = {   // the stage bar's crab, and the health pips
    "##..##......##..##", "##..##......##..##", "######......######", ".####........####.", "..##..........##..",
    "...##.#....#.##...", ".....########.....",
    "...############...", ".##..########..##.",   // goochie: three legs a side, each a clean diagonal sweeping out and back
    "#..############..#", ".##..########..##.",   // from the shell, with gaps between them so they read
    "#..############..#", ".##..########..##.",
    "#....########....#", "......######......", ".......####......." };
// the round ones are cut from real circles: a coin (rim, an inset ring, a shine) and the roll bubble (a ring, a shine)
static const char* const* roundIcon(int which) {
    static char buf[2][18][19]; static const char* rows[2][18]; static bool made = false;
    if (!made) { made = true; for (int w = 0; w < 2; w++) for (int y = 0; y < 18; y++) { for (int x = 0; x < 18; x++) {
            float dx = x - 8.5f, dy = y - 8.5f, d = sqrtf(dx * dx + dy * dy); bool on;
            bool shine = dx < -.5f && dy < -.5f && fabsf(dx - dy) < 2.6f;
            if (w == 0) on = d <= 8.9f && !(d > 6.0f && d < 7.1f) && !(shine && d > 3.0f && d < 4.6f);
            else on = d <= 8.9f && d > 7.3f;
            buf[w][y][x] = on ? '#' : '.'; } buf[w][y][18] = 0; rows[w][y] = buf[w][y]; } }
    return rows[which];
}
static bool bubbleInside(int x, int y) { float dx = x - 8.5f, dy = y - 8.5f; return dx * dx + dy * dy <= 7.3f * 7.3f; }
static bool bubbleShine(int x, int y) { float dx = x - 8.5f, dy = y - 8.5f, d = sqrtf(dx * dx + dy * dy); return dx < -1 && dy < -1 && fabsf(dx - dy) < 2.2f && d > 4.2f && d < 6.0f; }
// goochie: proper coloured pixel icons for the collect counts: a treasure chest (wood, gold bands, a lock) and a pink jelly
// (shaded dome, a shine, a scalloped frill, wavy tentacles). Each letter is a colour; '.' is empty
static const char* CHEST_PIX[13] = {
    "..kkkkkkkkkkkkkk..", ".kggwwwwwwwwwwggk.", "kggwhhwwwwwwwwwggk", "kggddddddddddddggk", "kggggggggggggggggk",
    "kggwwwkyyyykwwwggk", "kggwwwkyllykwwwggk", "kggdddkgllgkdddggk", "kggwwwwkggkwwwwggk", "kggddddddddddddggk",
    "kggwwwwwwwwwwwwggk", "kggggggggggggggggk", "kkkkkkkkkkkkkkkkkk" };
static const char* JELLY_PIX[17] = {
    // goochie: solid all the way through: a white shine (it was wood-brown), a filled frill, tentacles 2 px thick so they don't break up
    "......kkkkkk......", "....kkppppppkk....", "...kpeepppppppk...", "..kpeerppppppppk..", ".kperppppppppppqk.",
    ".kprpppppppppppqk.", "kpppppppppppppqqqk", "kqpqpqpqpqpqpqpqqk", ".kqqkkqqkkqqkkqqk.",
    "..pp..rr..pp..rr..", "...pp..rr..pp..rr.", "...pp..rr..pp..rr.", "..pp..rr..pp..rr..", "..pp..rr..pp..rr..",
    "...pp..rr..pp..rr.", "...pp..rr..pp..rr.", "..pp..rr..pp..rr.." };
static Col iconPal(char ch) {
    switch (ch) {
    case 'k': return C(.16f, .08f, .05f); case 'w': return C(.66f, .38f, .17f); case 'd': return C(.46f, .25f, .11f); case 'h': return C(.86f, .58f, .30f);
    case 'g': return C(1, .78f, .18f); case 'y': return C(1, .96f, .62f); case 'l': return C(.12f, .06f, .03f);
    case 'p': return C(1, .52f, .82f); case 'q': return C(.80f, .28f, .62f); case 'r': return C(1, .80f, .95f); default: return C(1, 1, 1);
    }
}
static void palIcon(Ui& u, float x, float y, float s, const char* const* M, int rows, bool jelly) {
    const int sd = Ui::shadowPx();
    for (int step = sd; step >= 1; step--) { Col cc = C(0, 0, 0, step == sd ? .8f : .45f);   // the same stepped drop shadow as the crab icon
        for (int r = 0; r < rows; r++) for (int c = 0; M[r][c]; c++) if (M[r][c] != '.') u.rect(x + c * s + step, y + r * s + step, s, s, cc); }
    for (int r = 0; r < rows; r++) for (int c = 0; M[r][c]; c++) { char ch = M[r][c]; if (ch == '.') continue;
        Col cc = iconPal(ch); if (jelly && ch == 'k') cc = C(.34f, .08f, .28f); u.rect(x + c * s, y + r * s, s, s, cc); }
}
// "icon  12/34" right-aligned at rx: returns nothing, draws the count then the icon to its left, both a text line tall
static void iconCount(Ui& u, float rx, float y, bool chest, Col tc, int got, int total) {
    char b[32]; snprintf(b, sizeof b, "%d/%d", got, total); int tw = Ui::width(b);
    int rows = chest ? 13 : 17; float s = iconPx(), iw = 18 * s, ih = rows * s;
    u.text(rx - tw, y, b, tc); palIcon(u, floorf(rx - tw - s * 4 - iw), floorf(y + (g_pf.cap - ih) * .5f), s, chest ? CHEST_PIX : JELLY_PIX, rows, !chest);
}
static void healthPip(Ui& u, float x, float y, bool full, float pulse) {
    static const char* M[10] = {
        "#.#.........#.#",
        "###.........###",
        ".#...e...e...#.",
        ".#...#...#...#.",
        "..###########..",
        ".##hhh########.",
        ".#############.",
        "..###########..",
        ".#.#.#...#.#.#.",
        "#.#.#.....#.#.#" };
    Col o = C(.15f, .03f, .02f, .9f), c = full ? C(1.0f, .38f + .3f * pulse, .16f + .3f * pulse) : C(.25f, .12f, .10f, .7f);
    Col hi = full ? C(1, .78f, .55f) : c, ey = full ? C(1, 1, 1) : c;
    const float p = uiPx();
    for (int r = 0; r < 10; r++) for (int k = 0; k < 15; k++) if (M[r][k] != '.') u.rect(x + (k - 1) * p, y + (r - 1) * p, 3 * p, 3 * p, o);
    for (int r = 0; r < 10; r++) for (int k = 0; k < 15; k++) { char m = M[r][k]; if (m != '.') u.rect(x + k * p, y + r * p, p, p, m == 'e' ? ey : m == 'h' ? hi : c); }
}
static void crosshair(Ui& u, float cx, float cy) {
    bool lock = G.aimHit >= 0 || G.hazLocked || G.aimGol == 1 || G.aimGol >= 3 ||G.aimChest >= 0 || G.aimPick >= 0 || (G.aimPil >= 0 && G.pils[G.aimPil].brk);
    // goochie: white, just the four ticks (no ring, no dot), 3px lines with a hard shadow; it spins round with you when you roll
    const float K = UI_H / 360.0f, w = 1.5f * K, o0 = (float)Ui::shadowPx(); const Col c = C(1, 1, 1), sh = C(0, 0, 0, .8f);
    float r = (lock ? 6.0f : 8.0f) * K, sp = lock ? g_clock * 6 : 0;
    if (G.rollT > 0) sp += -G.rollDir * 2 * PI * smooth(0, 1, 1 - G.rollT / ROLL_T);
    for (int pass = 0; pass < 2; pass++) { Col cc = pass ? c : sh; float o = pass ? 0.0f : o0;
        for (int k = 0; k < 4; k++) { float a = k * PI * .5f + sp + PI * .25f * (lock ? 1 : 0); float ca = cosf(a), sa = sinf(a); u.line(cx + o + ca * (r - 1 * K), cy + o + sa * (r - 1 * K), cx + o + ca * (r + 5 * K), cy + o + sa * (r + 5 * K), w, cc); } }
}
// goochie: three dots evenly spaced in the world between the crab and where you're aiming, so they bunch up with perspective
static void aimDots(Ui& u) {
    const float K = UI_H / 360.0f, o0 = (float)Ui::shadowPx(); vec3 a = G.pp, b = G.cam + G.aim * 34.0f;
    for (int i = 1; i <= 3; i++) { vec3 p = a + (b - a) * (i / 4.0f); float sx, sy; if (!project(p, sx, sy)) continue;
        float depth = tmax(1.0f, G.cam.z - p.z), r = floorf(clampf(22 * K / depth, 1.0f * K, 4.0f * K)); sx = floorf(sx); sy = floorf(sy);
        u.rect(sx - r + o0, sy - r + o0, 2 * r, 2 * r, C(0, 0, 0, .7f)); u.rect(sx - r, sy - r, 2 * r, 2 * r, C(1, 1, 1, .9f)); }
}
// ---- target brackets: four corner marks round an enemy, turned by ang
static void bracket(Ui& u, float cx, float cy, float hw, float hh, float ang, Col c) {
    // goochie: 3px lines on the 720p UI with a hard shadow; each arm starts half a line past the corner so the corner is square
    const float K = UI_H / 360.0f, w = 1.5f * K, h = w * .5f, o0 = (float)Ui::shadowPx();
    float ca = cosf(ang), sa = sinf(ang), L = tmax(4.0f * K, tmin(hw, hh) * .45f);
    auto R2 = [&](float x, float y, float& ox, float& oy) { ox = cx + x * ca - y * sa; oy = cy + x * sa + y * ca; };
    for (int pass = 0; pass < 2; pass++) { Col cc = pass ? c : C(0, 0, 0, c.a * .8f); float o = pass ? 0.0f : o0;
        for (int k = 0; k < 4; k++) { float sx = (k & 1) ? 1.0f : -1.0f, sy = (k & 2) ? 1.0f : -1.0f, xa, ya, xb, yb, x1, y1, x2, y2;
            R2(sx * (hw + h), sy * hh, xa, ya); R2(sx * hw, sy * (hh + h), xb, yb); R2(sx * (hw - L), sy * hh, x1, y1); R2(sx * hw, sy * (hh - L), x2, y2);
            u.line(xa + o, ya + o, x1 + o, y1 + o, w, cc); u.line(xb + o, yb + o, x2 + o, y2 + o, w, cc); } }
}
// new contacts get a bracket that snaps in from wide; a bracket that spins and blinks means "about to fire"
static void enemyMarks(Ui& u) {
    for (const Enemy& e : G.en) {
        if (!e.alive || (e.state == ES_ENTER && e.t < e.enterDelay)) continue;
        float sx, sy, ex, ey; if (!project(e.p, sx, sy) || !project(e.p + V(e.r, 0, 0), ex, ey)) continue;
        float rp = tmax(5.0f, fabsf(ex - sx) * .85f); if (sx < -rp || sx > UI_W + rp || sy < -rp || sy > UI_H + rp) continue;
        vec3 sc = ETI[e.type].shot; float fi = G.fireIn(e);
        if (e.state == ES_WIND || fi < .65f) {   // winding up: spin fast and blink, in red for a dive
            if (fmodf(g_clock, .14f) > .08f) continue;
            Col c = e.state == ES_WIND ? C(1, .2f, .15f) : C(mix(sc, V(1, .25f, .2f), .4f).x, mix(sc, V(1, .25f, .2f), .4f).y, mix(sc, V(1, .25f, .2f), .4f).z);
            float k = e.state == ES_WIND ? 1.0f : 1 - fi / .65f;   // tightens as the moment arrives
            bracket(u, sx, sy, rp * (1.35f - .25f * k), rp * (1.35f - .25f * k), g_clock * 9 + e.idx, c);
        } else if (e.seen < 2.2f) {   // a new contact
            float in = clampf(e.seen / .35f, 0, 1), s = 1 + (1 - in) * (1 - in) * 2.2f, a = clampf((2.2f - e.seen) / .5f, 0, 1);
            bracket(u, sx, sy, rp * s, rp * .8f * s, 0, C(.55f, 1, .85f, a * (.4f + .6f * in)));
        }
    }
    for (const Chest& c : G.chests) {   // shut chests get a slow gold bracket once they're close enough to hit
        if (c.state != 0 || c.p.z < -160 || c.p.z > -14) continue; vec3 m = c.p + V(0, .6f * CHEST_S, 0);
        float sx, sy, ex, ey; if (!project(m, sx, sy) || !project(m + V(CHEST_S * 1.1f, 0, 0), ex, ey)) continue;
        float rp = tmax(6.0f, fabsf(ex - sx)), pulse = .5f + .5f * sinf(g_clock * 5);
        bracket(u, sx, sy, rp * (1.1f + .1f * pulse), rp * (.85f + .1f * pulse), 0, C(1, .82f, .3f, .55f + .35f * pulse));
    }
    for (const Pick& k : G.picks) {   // jellies to collect: an aqua bracket
        if (k.state != 0 || k.p.z < -85 || k.p.z > -6) continue;   // goochie: only once they're within half the old 170
        float sx, sy, ex, ey; if (!project(k.p, sx, sy) || !project(k.p + V(1.4f, 0, 0), ex, ey)) continue;
        float rp = tmax(5.0f, fabsf(ex - sx)), pulse = .5f + .5f * sinf(g_clock * 6 + k.ph);
        bracket(u, sx, sy, rp * (1.15f + .1f * pulse), rp * (1.15f + .1f * pulse), g_clock * .8f, C(.5f, 1, .95f, .5f + .4f * pulse));
    }
    for (const Haz& h : G.hz) {   // the things in the lane worth shooting
        if (h.dead || (h.k != HZ_COCO && h.k != HZ_CRYSTAL && h.k != HZ_TOTEM && h.k != HZ_BUG && h.k != HZ_THIEF)) continue; float r = h.k == HZ_BUG ? 1.7f : h.k == HZ_TOTEM ? 3.4f : 2.4f;
        float sx, sy, ex, ey; if (h.t < 1 || !project(h.p, sx, sy) || !project(h.p + V(r, 0, 0), ex, ey)) continue;
        float rp = tmax(6.0f, fabsf(ex - sx)), pulse = .5f + .5f * sinf(g_clock * 6); bracket(u, sx, sy, rp * (1.1f + .1f * pulse), rp * (1.1f + .1f * pulse), h.k == HZ_BUG ? g_clock * 2 : 0, h.k == HZ_CRYSTAL ? C(.6f, 1, 1, .5f + .4f * pulse) : C(1, .82f, .3f, .5f + .4f * pulse));
    }
    if (G.gol.on && G.gol.phase == Game::GP_FIGHT) { float sx, sy, ex, ey; vec3 d = G.golDia(); if (project(d, sx, sy) && project(d + V(GDIA_R, 0, 0), ex, ey)) { float rp = fabsf(ex - sx) * (1.25f + .08f * sinf(g_clock * 7)); bracket(u, sx, sy, rp, rp, 0, C(.6f, .95f, 1, .8f)); } }
    for (const Pillar& q : G.pils) {   // breakable pillars: an orange bracket at crab height
        if (!q.brk || q.p.z < -150 || q.p.z > -8) continue; vec3 m = V(q.p.x, G.pp.y, q.p.z + q.r);
        float sx, sy, ex, ey; if (!project(m, sx, sy) || !project(m + V(q.r * 1.3f, 0, 0), ex, ey)) continue;
        float rp = tmax(5.0f, fabsf(ex - sx)), pulse = .5f + .5f * sinf(g_clock * 5);
        bracket(u, sx, sy, rp, rp * 1.6f, 0, C(1, .55f, .2f, .45f + .35f * pulse));
    }
}
// a medal: a ribboned disc. m 1 bronze, 2 silver, 3 gold
static void medal(Ui& u, float cx, float cy, float r, int m, float a) {
    static const Col MC[4] = { { .4f, .4f, .45f, 1 }, { .85f, .52f, .25f, 1 }, { .82f, .86f, .94f, 1 }, { 1, .82f, .28f, 1 } };
    Col c = MC[m], dk = C(c.r * .6f, c.g * .6f, c.b * .6f, a), rib = m == 3 ? C(.9f, .2f, .25f, a) : m == 2 ? C(.25f, .45f, .95f, a) : C(.25f, .7f, .35f, a); c.a = a;
    u.rect(cx - r * .7f, cy - r * 2.1f, r * .55f, r * 1.4f, rib); u.rect(cx + r * .15f, cy - r * 2.1f, r * .55f, r * 1.4f, fade(rib, .8f));
    for (float dy = -r; dy <= r; dy += 1) { float hw = floorf(sqrtf(tmax(0.0f, r * r - dy * dy))); u.rect(cx - hw, cy + dy, hw * 2 + 1, 1, dy > r * .55f ? dk : c); }
    float ri = r * .62f; for (float dy = -ri; dy <= ri; dy += 1) { float hw = floorf(sqrtf(tmax(0.0f, ri * ri - dy * dy))); u.rect(cx - hw, cy + dy, 1, 1, dk); u.rect(cx + hw, cy + dy, 1, 1, dk); }
    u.rect(cx - r * .35f, cy - r * .45f, r * .25f, r * .25f, C(1, 1, 1, a * .8f));   // a glint
}
// the platinum trophy (every jelly): a pale silver-blue cup with handles on a stepped base, a sheen sweeping over it and
// twinkles round it. (cx, cy) is the middle of the cup, r its half width
static void trophy(Ui& u, float cx, float cy, float r, float a, float t) {
    Col pl = C(.86f, .94f, 1, a), dk = C(.45f, .55f, .70f, a), hi = C(1, 1, 1, a);
    for (float dy = -r; dy <= r * .55f; dy += 1) {   // the bowl: flat rim, round bottom
        float k = dy < 0 ? 1.0f : sqrtf(tmax(0.0f, 1 - (dy / (r * .55f)) * (dy / (r * .55f)))); float hw = floorf(r * (.55f + .45f * k));
        u.rect(cx - hw, cy + dy, hw * 2 + 1, 1, dy > r * .25f ? dk : pl); }
    u.rect(cx - r, cy - r - 2, r * 2 + 1, 2, hi);   // the lip
    for (int s = -1; s <= 1; s += 2) {   // handles: open rings either side
        float hx = cx + s * (r + r * .28f), hr = r * .38f;
        for (float dy = -hr; dy <= hr; dy += 1) { float hw = floorf(sqrtf(tmax(0.0f, hr * hr - dy * dy))); u.rect(hx - hw, cy - r * .35f + dy, 2, 1, pl); u.rect(hx + hw - 1, cy - r * .35f + dy, 2, 1, pl); } }
    u.rect(cx - r * .12f, cy + r * .55f, r * .24f + 1, r * .45f, dk);   // the stem
    u.rect(cx - r * .45f, cy + r, r * .9f + 1, r * .18f + 1, pl); u.rect(cx - r * .62f, cy + r * 1.18f, r * 1.24f + 1, r * .26f + 1, dk);   // the base
    float sw = fmodf(t * .9f, 1.6f) - .3f; if (sw > 0 && sw < 1) { float sx = cx - r + sw * r * 2; u.rect(sx, cy - r, 2, r * 1.3f, C(1, 1, 1, a * .55f)); u.rect(sx + 3, cy - r, 1, r * 1.3f, C(1, 1, 1, a * .3f)); }   // the sheen
    for (int i = 0; i < 5; i++) {   // twinkles
        float ph = t * 2.2f + i * 1.7f, k = .5f + .5f * sinf(ph); if (k < .35f) continue; float ang = i * 2.4f + 1, d = r * (1.55f + .25f * (i & 1));
        float sx = floorf(cx + cosf(ang) * d), sy = floorf(cy + sinf(ang) * d * .8f), l = floorf(1 + k * 3);
        u.rect(sx - l, sy, l * 2 + 1, 1, C(.85f, 1, 1, a * k)); u.rect(sx, sy - l, 1, l * 2 + 1, C(.85f, 1, 1, a * k)); }
}
// the platinum pop on the card: confetti flung out of the trophy, falling and fading, plus a ring rushing out. dt: time since
static void confetti(Ui& u, float cx, float cy, float dt, float a) {
    if (dt < 0 || dt > 2.4f) return;
    static const Col P[5] = { { .75f, .95f, 1, 1 }, { 1, .45f, .9f, 1 }, { 1, .9f, .4f, 1 }, { .4f, 1, .7f, 1 }, { 1, 1, 1, 1 } };
    for (int i = 0; i < 70; i++) {
        u32 h = (u32)i * 2654435761u; float ang = (h % 6283) / 1000.0f, sp = 60 + (h >> 13) % 130, fall = 90;
        float x = cx + cosf(ang) * sp * dt, y = cy + sinf(ang) * sp * dt * .8f + fall * dt * dt; float f = clampf(1 - dt / 2.4f, 0, 1);
        Col c = P[(h >> 7) % 5]; c.a = a * f; float s = 1 + (h >> 20) % 3; u.rect(floorf(x), floorf(y), s, (h & 1) ? s : s + 1, c);
    }
    if (dt < .45f) { float rr = 10 + dt * 260, al = a * (1 - dt / .45f); for (int k = 0; k < 48; k++) { float an = k * 6.2832f / 48; u.rect(floorf(cx + cosf(an) * rr), floorf(cy + sinf(an) * rr * .8f), 2, 2, C(.8f, 1, 1, al)); } }
}
// goochie: a shiny spinning 3D trophy, drawn pixel by pixel as a lathed cup (rim, round bowl, stem, stepped base), lit
// from the top left with a hot specular streak, engraved bands that turn with it, and two handles swinging round the
// sides (the far one passes behind the cup). m: the medal (1 bronze .. 4 platinum). (cx, cy): the bowl's middle, r its radius
static void trophy3D(Ui& u, float cx, float cy, float r, int m, float a, float t) {
    static const vec3 MB[5] = { { .55f, .55f, .6f }, { .86f, .50f, .24f }, { .80f, .84f, .92f }, { 1, .76f, .18f }, { .78f, .92f, 1 } };
    vec3 base = MB[clampi(m, 0, 4)]; float spin = t * 1.8f;
    auto R = [&](float y) -> float {   // the profile: radius (in r) at height y (in r, down is +)
        if (y < -1.0f) return 0; if (y < -.92f) return 1.08f;   // the lip
        if (y < .45f) { float q = (y + .45f) / .92f; return y < -.45f ? 1.0f : sqrtf(tmax(0.0f, 1 - q * q)) * .9f + .1f; }
        if (y < .85f) return (fabsf(y - .65f) < .07f) ? .22f : .13f;   // the stem, with a knot
        if (y < 1.0f) return .5f; if (y < 1.2f) return .68f; return 0; };
    // goochie: a real 3D solid now, ray-marched per pixel, so it can be tipped any way: it spins on its own axis, and that axis
    // is pitched toward you and rolled to the side by ~30 degrees each (you look down into the bowl, the cup leaning over)
    auto cl = [&](vec3 c) { return C(clampf(c.x, 0, 1), clampf(c.y, 0, 1), clampf(c.z, 0, 1), a); };
    // goochie: the gold trophy uses the treasure coins' gold matcap (sampled by the view-space normal: x right, y down)
    const bool gm = m == 3 && sizeof MATCAP_GOLD >= 256 * 256 * 3;
    auto cap = [&](float nx, float ny) -> vec3 { int ix = clampi((int)((nx * .48f + .5f) * 256), 0, 255), iy = clampi((int)((ny * .48f + .5f) * 256), 0, 255);
        const u8* p = MATCAP_GOLD + ((size_t)iy * 256 + ix) * 3; return V(p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f); };
    const float PITCH = .52f, ROLL = -.52f;   // ~30 degrees each; goochie: rolled so it leans right, toward the medal name
    const float cP = cosf(PITCH), sP = sinf(PITCH), cR = cosf(ROLL), sR = sinf(ROLL), cS = cosf(spin), sS = sinf(spin);
    // object space: y up the axis, in units of r. view space: x right, y up, z toward you. view = Rz(roll) Rx(pitch) Ry(spin) obj
    auto toObj = [&](vec3 v) { vec3 q = V(v.x * cR + v.y * sR, -v.x * sR + v.y * cR, v.z);   // Rz(-roll)
        q = V(q.x, q.y * cP + q.z * sP, -q.y * sP + q.z * cP);                                    // Rx(-pitch)
        return V(q.x * cS - q.z * sS, q.y, q.x * sS + q.z * cS); };                               // Ry(-spin)
    auto toView = [&](vec3 o) { vec3 q = V(o.x * cS + o.z * sS, o.y, -o.x * sS + o.z * cS);      // Ry(spin)
        q = V(q.x, q.y * cP - q.z * sP, q.y * sP + q.z * cP);                                     // Rx(pitch)
        return V(q.x * cR - q.y * sR, q.x * sR + q.y * cR, q.z); };                               // Rz(roll)
    // the shape as a field (< 0 inside): the lathed cup minus its hollow, plus two ring handles
    auto field = [&](vec3 p) -> float {
        float yd = -p.y, rho = sqrtf(p.x * p.x + p.z * p.z), Rv = R(yd);
        float lath = Rv > 0 ? rho - Rv : rho + tmin(fabsf(yd + 1.0f), fabsf(yd - 1.2f)) + .02f;
        float cav = tmax(rho - .9f * tmax(R(yd), .001f), yd - .25f);   // the inside of the bowl, open at the top
        float body = tmax(lath, -cav), f = body;
        for (int sg = -1; sg <= 1; sg += 2) { float qx = p.x - sg * 1.22f, qy = p.y - .35f, qz = p.z;
            float ring = sqrtf(qx * qx + qy * qy) - .40f; f = tmin(f, sqrtf(ring * ring + qz * qz) - .085f); }
        return f; };
    const float BR = 1.8f;   // everything fits inside this sphere
    const vec3 LD = norm(V(-.5f, .6f, .65f)), HV = norm(LD + V(0, 0, 1));
    for (float py = -BR * r; py <= BR * r; py += 1) for (float px = -BR * r; px <= BR * r; px += 1) {
        float X = px / r, Y = -py / r, d2 = X * X + Y * Y; if (d2 >= BR * BR) continue;
        float zt = sqrtf(BR * BR - d2), z = zt; bool hit = false; vec3 p = V(0, 0, 0);
        for (int it = 0; it < 90 && z > -zt; it++) { p = toObj(V(X, Y, z)); float f = field(p);
            if (f < .004f) { hit = true; break; } z -= clampf(f * .7f, .006f, .08f); }
        if (!hit) continue;
        const float e = .015f;
        vec3 g = V(field(p + V(e, 0, 0)) - field(p - V(e, 0, 0)), field(p + V(0, e, 0)) - field(p - V(0, e, 0)), field(p + V(0, 0, e)) - field(p - V(0, 0, e)));
        vec3 n = norm(toView(norm(g)));
        float rho = sqrtf(p.x * p.x + p.z * p.z), yd = -p.y; bool outer = rho > .8f * R(yd);
        float th = atan2f(p.z, p.x); float eng = (outer && yd > -.7f && yd < .1f && fabsf(sinf(th * 3)) < .12f) ? .35f : 0;   // engraved bands, turning with it
        vec3 col;
        if (gm) col = cap(n.x, -n.y) * (1 - eng) * (outer ? 1.0f : .8f);
        else { float dif = tmax(0.0f, dot(n, LD)), sp = powf(tmax(0.0f, dot(n, HV)), 40) * .9f;
            col = base * (.28f + .85f * dif) * (1 - eng) * (outer ? 1.0f : .8f) + V(1, 1, 1) * sp; }
        u.rect(floorf(cx + px), floorf(cy + py), 1, 1, cl(col)); }
    for (int i = 0; i < 4; i++) {   // twinkles
        float ph = t * 2.2f + i * 1.7f, k = .5f + .5f * sinf(ph); if (k < .4f) continue; float ang = i * 2.4f + 1, d = r * (1.7f + .25f * (i & 1));
        float sx = floorf(cx + cosf(ang) * d), sy = floorf(cy + sinf(ang) * d * .8f), l = floorf(1 + k * 3);
        u.rect(sx - l, sy, l * 2 + 1, 1, C(1, 1, .9f, a * k)); u.rect(sx, sy - l, 1, l * 2 + 1, C(1, 1, .9f, a * k)); }
}
// goochie: twinkling 4-point star glints scattered over a piece of text; each glint lives one short cycle, then pops up elsewhere
static void textSparkle(Ui& u, float rx, float ry, float rw, float rh, float s, float a, int seed) {
    if (a <= 0 || rw <= 0) return;
    int n = clampi((int)(rw / (16 * s)) + 3, 3, 14);
    for (int i = 0; i < n; i++) {
        float per = 1.1f + (i % 3) * .27f, tt = g_clock / per + i * .618f + seed * .13f; int cyc = (int)floorf(tt); float f = tt - cyc;
        unsigned h = (unsigned)(cyc * 2654435761u) ^ (unsigned)((i + 1) * 40503u) ^ (unsigned)(seed * 977u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
        float sx = floorf(rx + (h & 1023) / 1023.0f * rw), sy = floorf(ry + ((h >> 10) & 1023) / 1023.0f * rh);
        float k = sinf(f * PI); k *= k; if (k < .08f) continue;
        float l = floorf((2 + 5 * k) * s * .75f + 1), p = tmax(1.0f, floorf(s * .5f));
        Col cw = C(1, 1, .95f, a * k), cs = C(1, .95f, .7f, a * k * .55f);
        u.rect(sx - l, sy, 2 * l + p, p, cw); u.rect(sx, sy - l, p, 2 * l + p, cw);
        float d = floorf(l * .45f); u.rect(sx - d, sy - d, p, p, cs); u.rect(sx + d, sy - d, p, p, cs); u.rect(sx - d, sy + d, p, p, cs); u.rect(sx + d, sy + d, p, p, cs);
        u.rect(sx - p, sy - p, 3 * p, 3 * p, C(1, 1, 1, a * k * .9f)); }
}
// the loading box: the last level's results (jellies counted up, then the medal), and a loading bar for the next
static void loadCard(Ui& u) {
    if (G.phase != PH_LOAD) return;
    float W = UI_W, H = UI_H; const float c = (float)g_pf.cap, lh = (float)g_pf.lh; float t = G.phT, BL = G.boxLen();
    float a = clampf((t - .35f) * 3, 0, 1) * clampf((BL - .25f - t) * 3, 0, 1); if (G.goAt >= 0) a *= clampf(1 - (t - G.goAt) * 5, 0, 1);   // clicked away: gone at once, the crab's launch is the show
    if (a <= 0) return;
    char b[80]; snprintf(b, sizeof b, "%s CLEAR", G.resName);
    // goochie: no "<next> READY" / "LOADING" line: that row holds the trophy and its name now; the bonus is a row of the list
    const float s = c / 11, P = floorf(16 * s);   // every gap grows with the text size (laid out for 11 px)
    // goochie: the trophy's left edge (its handle) lines up with where the rows above start, and its name sits right after it
    float medH = floorf(tmax(2 * c + 8 * s, 48 * s)), mX = P + floorf(22 * s), tX = floorf(68 * s);   // goochie: trophy snug up to its name   // goochie: a bigger trophy
    float bw = tmin(W - 20, tmax(tmax(330 * s, Ui::width(b, 2) + 40 * s), Ui::width("PLATINUM", 2) + Ui::width("CLICK TO GO ON") + tX + 2 * P)), bh = 2 * c + lh * (G.resChests ? 4 : 3) + medH + floorf(72 * s);
    float x = floorf((W - bw) * .5f), y = floorf((H - bh) * .5f);   // goochie: dead centre
    // goochie: no drop shadow here; a thin white 90s zigzag runs round the box instead, slowly crawling
    u.rect(x, y, bw, bh, C(.01f, 0, .04f, .86f * a));
    u.zigzag(x, y, bw, bh, s, (float)g_clock, C(1, 1, 1, .95f * a));   // goochie: thicker, right on the box's edge
    float yy = y + floorf(12 * s);
    {   // the title, its letters hopping in turn: odd and even ones alternate
        float tw = (float)Ui::width(b, 2), lx = floorf(W * .5f - tw * .5f); char one[2] = { 0, 0 };
        // goochie: a hue-rotating rainbow drop shadow, and a psychedelic trail of rainbow ghosts left behind as each letter hops
        // goochie: the usual black drop shadow stays right under the letters, the rainbow one sits below that
        const float sd = (float)(Ui::shadowPx() * 2) * 2; u.shadowOv = 0;
        auto hopAt = [&](int i, float tt) { return -fabsf(sinf(tt * 5 + (i & 1) * PI * .5f)) * 4 * s; };
        for (int i = 0; b[i]; i++) { one[0] = b[i]; float hop = hopAt(i, g_clock), hue = g_clock * .6f + i * .07f;
            for (int k = 7; k >= 1; k--) {   // the trail: where the letter was a moment ago, each ghost further round the hue wheel and fainter
                float tt = g_clock - k * .035f, hk = hopAt(i, tt); vec3 rc = Game::rainbow(hue - k * .09f); float ga = a * .42f * (1 - k / 8.0f);
                u.text(lx + sd + k * .6f * s, yy + sd + floorf(hk) + k * 1.1f * s, one, C(rc.x, rc.y, rc.z, ga), 2); }
            vec3 sc = Game::rainbow(hue); u.text(lx + sd, yy + floorf(hop) + sd, one, C(sc.x, sc.y, sc.z, a), 2);   // the rainbow shadow
            u.shadowOv = -1; u.text(lx, yy + floorf(hop), one, fade(WHITE, a), 2); u.shadowOv = 0;   // the letter, with its normal black shadow
            lx += Ui::width(one, 2); }
        u.shadowOv = -1; }
    yy += 2 * c + floorf(26 * s);   // goochie: more breathing room under the title
    u.textf(x + P, yy, fade(AQUA, a), 1, 0, "JELLIES"); u.textf(x + bw - P, yy, fade(G.resShown >= G.resTotal && G.resTotal > 0 ? C(.8f, .95f, 1) : WHITE, a), 1, 2, "%d / %d", G.resShown, G.resTotal); yy += lh;
    if (G.resChests) { u.textf(x + P, yy, fade(GOLD, a * .85f), 1, 0, "TREASURE"); u.textf(x + bw - P, yy, fade(WHITE, a), 1, 2, "%d / %d", G.resCoins, G.chestTotal()); yy += lh; }
    static const Col MCOL[5] = { { .7f, .7f, .75f, 1 }, { .95f, .6f, .3f, 1 }, { .85f, .9f, 1, 1 }, { 1, .85f, .3f, 1 }, { .8f, .96f, 1, 1 } };
    bool shown = t >= G.medalAt(); float mt = t - G.medalAt(), k = clampf(mt * 5, 0, 1);
    if (shown && G.resBonus > 0) {   // the medal's bonus pops into the list, in white
        float pop = floorf(-6 * s * clampf(1 - mt * 5, 0, 1));
        u.textf(x + P, yy + pop, fade(MCOL[G.resMedal], a * k), 1, 0, "%s BONUS", MEDAL_NAME[G.resMedal]); u.textf(x + bw - P, yy + pop, fade(WHITE, a * k), 1, 2, "+%lld", G.resBonus);
        char bb[32]; snprintf(bb, sizeof bb, "%s BONUS", MEDAL_NAME[G.resMedal]); textSparkle(u, x + P, yy + pop, Ui::width(bb), c, s, a * k, 11);
        snprintf(bb, sizeof bb, "+%lld", G.resBonus); float bwd = Ui::width(bb); textSparkle(u, x + bw - P - bwd, yy + pop, bwd, c, s, a * k, 23); }
    yy += lh;
    {   // goochie: the total score, counted up alongside the jellies, then bumped by the medal's bonus when it lands
        long long base = G.score - G.resBonus, v;
        float cu = clampf((t - .9f) / tmax(.6f, G.countDur()), 0, 1); cu = 1 - (1 - cu) * (1 - cu);
        if (!shown) v = (long long)(base * cu);
        else v = base + (long long)(G.resBonus * clampf(mt / .5f, 0, 1));
        float bump = shown && G.resBonus > 0 ? clampf(1 - mt * 2.5f, 0, 1) : 0;
        u.textf(x + P, yy, fade(SAND, a), 1, 0, "SCORE");
        u.textf(x + bw - P, yy - floorf(4 * s * bump), fade(bump > 0 ? GOLD : WHITE, a), 1, 2, "%lld", v); }
    yy += lh + floorf(6 * s);
    float my = yy + medH * .5f;
    if (shown) {   // the trophy row: a spinning trophy and the medal's name, and once you can go on, the prompt on the right
        if (G.resMedal > 0) { float pop = 1 + .5f * clampf(1 - mt * 4, 0, 1); trophy3D(u, x + mX, my - 1 * s, floorf(15 * s * pop), G.resMedal, a * k, g_clock); if (G.resMedal == 4) confetti(u, x + mX, my, mt, a); }
        u.textf(G.resMedal > 0 ? x + tX : x + P, floorf(my - c), fade(MCOL[G.resMedal], a * k), 2, 0, "%s", MEDAL_NAME[G.resMedal]);
        if (G.resMedal > 0) textSparkle(u, x + tX, floorf(my - c), Ui::width(MEDAL_NAME[G.resMedal], 2), 2 * c, s * 1.4f, a * k, 37);
    }
    float lk = clampf(t / G.readyAt(), 0, 1); int segs = 20, on = (int)(lk * segs);   // the loading bar, in blocks: full when you can go on
    if (lk >= 1 && G.boxEnd <= 0 && fmodf(g_clock, 1.0f) < .7f) u.textf(x + bw - P, floorf(my - c * .5f), fade(WHITE, a), 1, 2, "CLICK TO GO ON");
    yy += medH + floorf(6 * s);
    const Col Y1 = C(1, .86f, .22f, a), Y2 = C(1, .72f, .12f, a);   // goochie: yellow segments
    // goochie: each segment squiggles on its own (the bar's line stays put): a little wave runs along every segment, each at its
    // own pace and phase, so they wriggle like worms; the newest lit one wriggles harder. The bar's two ends are rounded off.
    float sw = (bw - 2 * P) / segs, bh0 = floorf(6 * s);
    // goochie ("more like a rope"): one gentle wave running along the whole bar, about a twist per segment, so the ends of
    // touching segments sit at the same height and it still reads as a line
    // goochie: the joins sit at a different height every moment (two waves whose lengths don't match the segments), and it's
    // chunky: drawn in ps-wide pixel columns that step up and down by whole ps
    // goochie: double the resolution: the pixel blocks are half the size, the wave as big as before
    const float ps0 = tmax(2.0f, floorf(1.5f * s)), ps = tmax(1.0f, floorf(ps0 * .5f)), x0b = x + P, k1 = 6.2832f / tmax(1.0f, sw * 1.37f), k2 = 6.2832f / tmax(1.0f, sw * 2.9f), ampR = tmax(ps0 * 1.2f, 1.8f * s);
    auto seg = [&](float sx, float sy, float w, float h, Col col, bool capL, bool capR) {
        float r = floorf(h * .5f);
        for (float px = 0; px < w; px += ps) {
            float cw = tmin(ps, w - px), mid = px + cw * .5f, in = 0;
            if (capL && mid < r) { float d = r - mid; in = r - sqrtf(tmax(0.0f, r * r - d * d)); }
            if (capR && mid > w - r) { float d = r - (w - mid); in = r - sqrtf(tmax(0.0f, r * r - d * d)); }
            in = floorf(in / ps + .5f) * ps;
            float gx = sx + mid - x0b, wv = sinf(g_clock * 5.3f - gx * k1) * .65f + sinf(g_clock * -3.1f - gx * k2 + 1.7f) * .35f;
            float dy = floorf(wv * ampR / ps + .5f) * ps;
            if (h - 2 * in > 0) u.rect(sx + px, sy + dy + in, cw, h - 2 * in, col); } };
    for (int i = 0; i < segs; i++) { bool lit = i < on;
        seg(floorf(x + P + i * sw), floorf(yy), floorf(sw - 2), bh0, lit ? (i & 1 ? Y2 : Y1) : C(1, 1, 1, .08f * a), i == 0, i == segs - 1); }
}
// ---- comms portraits: 22x22 cells of 2 px, mouth flaps while the line types out
static float g_portS = 2;   // one portrait cell in UI pixels
static void portrait(Ui& u, float ox, float oy, int who, bool open, float t) {
    const float S = g_portS; auto P = [&](int x, int y, int w, int h, Col c) { u.rect(ox + x * S, oy + y * S, w * S, h * S, c); };
    auto disc = [&](float cx, float cy, float r, Col c) { for (int dy = -(int)r; dy <= (int)r; dy++) { int hw = (int)(sqrtf(tmax(0.0f, r * r - dy * dy)) + .3f); P((int)cx - hw, (int)cy + dy, hw * 2 + 1, 1, c); } };
    Col blk = C(.03f, .02f, .04f), wht = C(1, 1, 1); bool blink = fmodf(t + who * .7f, 3.3f) < .12f;
    switch (who) {
    case W_BARN: {   // an old lobster in a captain's hat with a walrus moustache
        Col red = C(.85f, .26f, .15f), dk = C(.55f, .12f, .07f);
        disc(11, 13, 8, red); P(3, 13, 2, 4, dk); P(17, 13, 2, 4, dk);
        if (!blink) { P(6, 9, 3, 3, wht); P(13, 9, 3, 3, wht); P(7, 10, 1, 2, blk); P(14, 10, 1, 2, blk); } else { P(6, 10, 3, 1, blk); P(13, 10, 3, 1, blk); }
        P(5, 7, 5, 1, C(.8f, .8f, .82f)); P(12, 7, 5, 1, C(.8f, .8f, .82f)); P(5, 6, 2, 1, C(.8f, .8f, .82f)); P(15, 6, 2, 1, C(.8f, .8f, .82f));
        P(10, 12, 2, 2, dk);
        P(9, 17, 4, open ? 3 : 1, blk);
        P(5, 15, 12, 2, C(.95f, .95f, .92f)); P(4, 16, 3, 2, C(.95f, .95f, .92f)); P(15, 16, 3, 2, C(.95f, .95f, .92f));
        P(4, 1, 14, 5, C(.12f, .16f, .38f)); P(2, 5, 18, 1, C(.08f, .1f, .25f)); P(10, 2, 2, 2, C(1, .82f, .25f));
    } break;
    case W_SHRIMP: {   // a pink shrimp, backwards cap, huge grin, antennae everywhere
        Col pk = C(1, .55f, .62f), dk = C(.85f, .35f, .45f);
        P(3, 0, 1, 7, dk); P(2, 0, 1, 2, dk); P(18, 0, 1, 7, dk); P(19, 0, 1, 2, dk);
        disc(11, 12, 8, pk); for (int k = 0; k < 3; k++) P(4 + k, 16 + k * 2, 14 - k * 2, 1, dk);
        P(4, 3, 14, 4, C(.2f, .75f, .35f)); P(1, 6, 6, 1, C(.12f, .5f, .22f)); P(10, 4, 2, 1, wht);
        if (!blink) { P(6, 9, 3, 4, blk); P(13, 9, 3, 4, blk); P(7, 9, 1, 1, wht); P(14, 9, 1, 1, wht); } else { P(6, 11, 3, 1, blk); P(13, 11, 3, 1, blk); }
        if (open) { P(7, 15, 8, 3, blk); P(7, 15, 8, 1, wht); P(9, 17, 4, 1, C(.9f, .3f, .35f)); } else { P(7, 15, 8, 1, blk); P(6, 14, 1, 1, blk); P(15, 14, 1, 1, blk); }
    } break;
    case W_OCTA: {   // a purple octopus in big headphones, permanently unimpressed
        Col pu = C(.62f, .38f, .88f), dk = C(.42f, .22f, .66f), cy = C(.3f, .95f, 1);
        for (int k = 0; k < 5; k++) P(2 + k * 4, 17, 2, 4 + (k & 1), dk);
        disc(11, 10, 8, pu); P(6, 3, 2, 2, C(.75f, .55f, .95f));
        P(4, 1, 14, 2, cy); P(2, 3, 2, 3, cy); P(18, 3, 2, 3, cy); P(1, 7, 4, 6, cy); P(17, 7, 4, 6, cy); P(2, 8, 2, 4, C(.1f, .4f, .5f)); P(18, 8, 2, 4, C(.1f, .4f, .5f));
        P(6, 10, 4, 2, wht); P(12, 10, 4, 2, wht); P(6, 9, 4, blink ? 3 : 1, dk); P(12, 9, 4, blink ? 3 : 1, dk); if (!blink) { P(8, 10, 1, 2, blk); P(14, 10, 1, 2, blk); }
        P(10, 15, 3, open ? 2 : 1, blk);
    } break;
    case W_YOU: {   // you: orange shell, eyestalks, claws up
        Col sh = C(.95f, .40f, .15f), dk = C(.6f, .18f, .06f);
        P(7, 3, 1, 7, dk); P(14, 3, 1, 7, dk); P(6, 1, 3, 3, blink ? dk : blk); P(13, 1, 3, 3, blink ? dk : blk); P(6, 1, 1, 1, wht); P(13, 1, 1, 1, wht);
        disc(11, 14, 8, sh); P(5, 10, 12, 2, C(1, .6f, .3f));
        P(0, 8, 4, 5, sh); P(0, 7, 2, 2, dk); P(18, 8, 4, 5, sh); P(20, 7, 2, 2, dk);
        P(9, 16, 4, open ? 2 : 1, blk);
    } break;
    default: {   // BIG PUFFDAR: spikes, one furious eye
        Col o = C(.95f, .55f, .2f), sp = C(.45f, .25f, .1f);
        for (int k = 0; k < 8; k++) { float a = k * PI / 4; P((int)(11 + cosf(a) * 10) - 1, (int)(11 + sinf(a) * 10) - 1, 2, 2, sp); }
        disc(11, 11, 8, o); P(6, 15, 10, 4, C(1, .85f, .6f));
        P(7, 7, 8, 6, C(1, .2f, .15f)); P(10, 8, 2, 4, blk); P(6, 6, 4, 1, blk); P(12, 5, 4, 1, blk); P(10, 6, 2, 1, blk);
        P(7, 16, 8, open ? 3 : 1, blk); if (open) { P(8, 16, 1, 1, wht); P(11, 16, 1, 1, wht); P(14, 16, 1, 1, wht); }
    } break;
    }
}
static void commBox(Ui& u) {
    if (G.comms.empty()) return; const Line& l = G.comms[0]; float W = UI_W;
    const float k = UI_H / 360;   // laid out for a 360-tall screen; the UI canvas is 720 now
    float lh = (float)tmax(12, g_pfNpc.lh), ty = 7 * k + g_pf.lh;   // the name in Bigdex (its own line height), then up to five lines in Bakso Sapi
    // as wide as fits between the HUD columns (the score on the left, health pips and counters on the right), and as tall as the line needs
    float is = (float)tmax(1, (int)(g_pf.cap / 8.0f + .5f)), hs = (float)tmax(1, (int)(g_pf.cap / 9.0f + .5f));
    float rightW = tmax((float)MAX_HP * 11 * hs, 11 * is + Ui::width("999/999")), leftW = (float)Ui::width("888888", 2);
    float side = tmax(leftW, rightW) + 14 * k;
    const float PS = 44 * k, TX = PS + 14 * k;   // the portrait's size, where the text starts
    float bw = floorf(tmax(260 * k, tmin(560 * k, W - 2 * side)));
    std::vector<std::string> lines = Ui::wrap(l.t, (int)(bw - TX - 8 * k), &g_pfNpc); int nl = tmax(1, tmin(5, (int)lines.size()));
    // goochie: the bottom padding matches the top (the name sits 7k below the top edge, so the last line ends 7k above the bottom)
    float bh = tmax(PS + 12 * k, ty + (nl - 1) * lh + g_pfNpc.cap + 7 * k), x = floorf((W - bw) * .5f), y = 6 * k; float a = clampf(G.commT * 6, 0, 1); y -= (1 - a) * 10 * k;
    vec3 wc = WHO_COL[l.who]; Col edge = C(wc.x, wc.y, wc.z, a);
    // goochie ("this was proper"): no border line, a thick hard shadow offset down-right in the speaker's colour, no blur
    // the same shadow depth as every box
    // goochie: the scoreboard's white zigzag round it now, instead of the coloured drop shadow
    u.rect(x, y, bw, bh, C(.03f, .03f, .03f, .86f * a));   // goochie: near-black, no tint at all
    u.zigzag(x, y, bw, bh, k * .75f, (float)g_clock, edge);   // goochie: in the speaker's colour
    // the portrait: no shadow any more (goochie)
    float px = x + 6 * k, py = y + 6 * k; u.rect(px, py, PS, PS, C(.09f, .09f, .09f, a));
    int full = (int)strlen(l.t), typed = tmin(full, (int)(G.commT * Game::TYPE_CPS)); bool talking = typed < full && ((int)(G.commT * 11) & 1);
    g_portS = 2 * k; portrait(u, px, py, l.who, talking, g_clock);
    for (float sy = py; sy < py + PS; sy += 2 * k) u.rect(px, sy, PS, k, C(0, 0, 0, .18f * a));   // scanlines on the video feed
    if (fmodf(g_clock * 7, 5.0f) < .3f) u.rect(px, py + fmodf(g_clock * 90 * k, PS), PS, 2 * k, C(1, 1, 1, .12f * a));
    u.text(x + TX, y + 7 * k, WHO_NAME[l.who], edge);
    int left = typed;
    u.pf = &g_pfNpc;   // what they say is in Bakso Sapi
    u.boil = 1; u.boilFrame = (int)(g_clock * 8);   // ...with a line boil, redrawn 8 times a second (goochie)
    for (size_t i = 0; i < lines.size() && i < 5 && left > 0; i++) { std::string s = lines[i].substr(0, (size_t)tmin(left, (int)lines[i].size())); u.text(x + TX, y + ty + i * lh, s.c_str(), fade(WHITE, a)); left -= (int)lines[i].size() + 1; }
    u.pf = &g_pf; u.boil = 0;   // (no key hints on the HUD: goochie)
}
static void hud(float cxI, float cyI) {
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; const float c = (float)g_pf.cap, lh = (float)g_pf.lh;   // everything is spaced off the font's own size
    // goochie: while the scoreboard is out, nothing else of the HUD: just the card (it carries the score now)
    if (G.phase == PH_LOAD) { loadCard(u); return; }
    if (G.alive) enemyMarks(u);
    // score and multiplier
    // goochie: a bit more breathing room between the HUD and the window's edges
    const float PX = 16, PY = 14;
    u.text(PX, PY, "SCORE", fade(SAND, .8f)); u.textf(PX, PY + lh, WHITE, 2, 0, "%lld", G.score);
    float my = PY + lh + 2 * c + 8;
    if (G.mult > 1) { u.textf(PX, my, ORANGE, 1, 0, "x%d CHAIN", G.mult); u.rect(PX, my + c + 3, 60, 2, C(0, 0, 0, .5f)); u.rect(PX, my + c + 3, 60 * clampf(G.multT / 2.5f, 0, 1), 2, ORANGE); }
    if (G.noteT > 0 && G.note[0] && G.alive) {   // notices ("FORMATION CLEAR") sit under the chain, the same size as it
        float a = clampf(G.noteT * 2, 0, 1), ny = my + c + 10; u.textf(PX, ny, C(G.noteCol.x, G.noteCol.y, G.noteCol.z, a), 1, 0, "%s", G.note);
        if (G.noteSub[0]) u.textf(PX, ny + lh, fade(WHITE, a * .85f), 1, 0, "%s", G.noteSub); }
    // health (goochie: "SHELL" is only the on-screen label for the player's health; in code it's health)
    // goochie: the health pips are the stage bar's little crab icon: coral when you have it, a faint ghost when it's gone, white on a hit
    float hs = iconPx();
    // goochie: the health pips sit bottom left (the label over them), the rolls bottom right, the stage bar bottom centre
    // a lost one: the crab's lines in solid dark, no see-through ghost (goochie)
    // goochie: the health (shown as SHELL) and ROLL labels sit under their icons, in the same sand colour as SCORE
    const float labY = floorf(H - PY - c);
    float pipY = floorf(labY - 6 - CRAB_H * hs);
    for (int i = 0; i < MAX_HP; i++) { float ix = floorf(PX + i * 22 * hs);
        if (i < G.hp) pixIcon(u, ix, pipY, hs, CRAB_ICON, CRAB_H, G.hurtT > 0 && fmodf(G.time, .12f) < .06f ? WHITE : CORAL);
        else for (int r = 0; r < CRAB_H; r++) for (int c = 0; c < 18; c++) if (CRAB_ICON[r][c] == '#') u.rect(ix + c * hs, pipY + r * hs, hs, hs, C(.06f, .04f, .10f)); }
    u.text(PX, labY, "SHELL", fade(SAND, .8f));
    float ry2 = PY;   // the treasure and jelly counts take the top right corner, under a COLLECT label (goochie)
    if (!G.intro && G.phase != PH_LOAD) {
        // goochie: jellies first (teal), then treasure (yellow)
        const Col YEL = C(1, .86f, .22f), TEAL = C(.25f, .95f, .85f);
        u.text(floorf(W - PX - Ui::width("COLLECT")), ry2, "COLLECT", fade(SAND, .8f)); ry2 += lh;
        iconCount(u, W - PX, ry2, false, TEAL, G.pickGot, G.pickTotal); ry2 += lh;
        if ((G.level == 0 || G.script) && G.chestTotal() > 0) iconCount(u, W - PX, ry2, true, YEL, G.coins, G.chestTotal());
    }
    // roll
    // a row of long gems, one per roll: full ones bright, the one refilling fills from the left, spent ones are dark sockets
    float ry = H - PY - 2 - c;
    { float s = iconPx(); float rowW = (ROLL_SEGS - 1) * 22 * s + 18 * s, rx = floorf(W - PX - rowW);
      u.text(floorf(W - PX - Ui::width("SKILLS")), labY, "SKILLS", fade(SAND, .8f));   // goochie: was ROLL
      // goochie: bubbles instead of gems, and no border: each is a solid, shiny, opaque ball, lit from the top left (pale there,
      // deep blue round the far side), with a bright shine and a soft bounce light. The one refilling fills from the bottom;
      // spent ones are a faint ghost of the ball
      float gy = floorf(labY - 6 - 18 * s);
      for (int k = 0; k < ROLL_SEGS; k++) {
          float gx = floorf(rx + k * 22 * s), f = clampf(G.rollCharge - k, 0, 1); bool full = f >= 1;
          int lvl = (int)(18 * f + .5f);   // rows filled from the bottom
          { const int sd = Ui::shadowPx(); float sa = full ? 1.0f : f > 0 ? .6f : .3f;   // goochie: the same stepped drop shadow as the crab icon
            for (int step = sd; step >= 1; step--) { Col sc = C(0, 0, 0, sa * (step == sd ? .8f : .45f));
                for (int r = 0; r < 18; r++) { int x0 = -1, x1 = -1; for (int x = 0; x < 18; x++) if (bubbleInside(x, r)) { if (x0 < 0) x0 = x; x1 = x; }
                    if (x0 >= 0) u.rect(gx + x0 * s + step, gy + r * s + step, (x1 - x0 + 1) * s, s, sc); } } }
          for (int r = 0; r < 18; r++) for (int x = 0; x < 18; x++) { if (!bubbleInside(x, r)) continue;
              float lx = x - 5.6f, ly = r - 5.6f, nd = clampf(sqrtf(lx * lx + ly * ly) / 11.5f, 0, 1);
              Col c = C(.96f + (.38f - .96f) * nd, 1 + (.86f - 1) * nd, 1 + (.84f - 1) * nd, 1);   // goochie: white into a pale teal (was deep blue)
              bool filled = r >= 18 - lvl;
              if (filled) u.rect(gx + x * s, gy + r * s, s, s, full ? c : C(c.r, c.g, c.b, .8f));
              else u.rect(gx + x * s, gy + r * s, s, s, C(c.r, c.g, c.b, .16f)); }
          if (full) { for (int r = 0; r < 18; r++) for (int x = 0; x < 18; x++) if (bubbleShine(x, r)) u.rect(gx + x * s, gy + r * s, s, s, C(1, 1, 1, .95f));
              u.rect(gx + 4.5f * s, gy + 4.5f * s, 2 * s, 2 * s, C(1, 1, 1, .9f));   // the hot spot
              u.rect(gx + 11 * s, gy + 12 * s, 2 * s, 1 * s, C(.85f, 1, .98f, .55f)); }   // bounce light low on the far side
      }
      // goochie: the ZAP energy bar (M2) over the bubbles: a chunky pixel bar, yellow, ticked in tenths. It only fills from kills,
      // flashes white when a kill tops it up, and blinks red when it's too low to fire
      // goochie: 8 segments and ornamental: a gold rail with diamond finials at both ends, eight bevelled cells set in it like gems,
      // each filling in turn; a full bar pulses and the finials glow
      { const int NSEG = 8; const float sd = (float)Ui::shadowPx();
        const float fin = 4 * s, bh = floorf(8 * s), by = floorf(gy - 9 * s - bh), bx = rx + fin + s, bw = rowW - 2 * (fin + s), gap = s;
        const float cw = floorf((bw - (NSEG - 1) * gap) / NSEG / s) * s, tw = NSEG * cw + (NSEG - 1) * gap, x0 = floorf(bx + (bw - tw) * .5f);
        const bool full = G.zap >= 1 && !G.waveOn, low = G.zap < ZAP_COST; const float fl = clampf(G.zapFlash / .35f, 0, 1), pu = full ? .5f + .5f * sinf(G.time * 9) : 0;
        const Col gold = C(1, .78f, .25f), goldD = C(.55f, .32f, .08f), frame = C(.06f, .04f, .10f, .95f);
        auto diamond = [&](float cx, float cy, float r, Col col) { for (float d = -r; d <= r; d += s) { float hw = r - fabsf(d); u.rect(cx - hw - s * .5f, cy + d - s * .5f, 2 * hw + s, s, col); } };
        // the hard shadow under the whole piece
        u.rect(x0 - 2 * s + sd, by - 2 * s + sd, tw + 4 * s, bh + 4 * s, C(0, 0, 0, .7f));
        diamond(x0 - 2 * s - fin * .5f + sd, by + bh * .5f + sd, fin, C(0, 0, 0, .7f)); diamond(x0 + tw + 2 * s + fin * .5f + sd, by + bh * .5f + sd, fin, C(0, 0, 0, .7f));
        // the gold rail round the cells, dark inside
        u.rect(x0 - 2 * s, by - 2 * s, tw + 4 * s, bh + 4 * s, goldD); u.rect(x0 - 2 * s, by - 2 * s, tw + 4 * s, s, gold);
        u.rect(x0 - s, by - s, tw + 2 * s, bh + 2 * s, frame);
        // the finials: gold diamonds with a bright core, glowing when the bar is full
        Col fc0 = full ? C(1, 1, .8f) : gold;
        for (int e = 0; e < 2; e++) { float cx = e ? x0 + tw + 2 * s + fin * .5f : x0 - 2 * s - fin * .5f, cy = floorf(by + bh * .5f);
            diamond(cx, cy, fin, goldD); diamond(cx, cy, fin - s, fc0); diamond(cx, cy, s, full ? C(1, 1, 1) : C(1, .95f, .7f)); }
        for (int k = 0; k < NSEG; k++) {
            float cx = x0 + k * (cw + gap), f = clampf(G.zap * NSEG - k, 0, 1);
            u.rect(cx, by, cw, bh, C(.14f, .10f, .18f, 1));   // the empty socket
            u.rect(cx, by + bh - s, cw, s, C(.22f, .17f, .28f, 1));
            if (f > 0) { float fh = floorf(bh * f / s) * s, fy = by + bh - fh;   // it fills from the bottom
                Col base = C(1, .82f + .18f * fl, .18f + .82f * fl);
                u.rect(cx, fy, cw, fh, f >= 1 ? base : C(base.r * .8f, base.g * .7f, base.b * .6f));
                if (f >= 1) { u.rect(cx, by, cw, s, C(1, 1, .85f)); u.rect(cx, by + s, s, bh - 2 * s, C(1, .95f, .6f));   // bevel: lit top and left
                    u.rect(cx, by + bh - s, cw, s, C(.75f, .42f, .05f)); u.rect(cx + cw - s, by + s, s, bh - 2 * s, C(.85f, .55f, .1f));   // shaded bottom and right
                    u.rect(cx + s, by + s, s, s, C(1, 1, 1)); } }   // a glint
            if (full) u.rect(cx, by, cw, bh, C(1, 1, 1, .12f + .3f * pu));
        }
        if (low && fmodf(G.time, .5f) < .25f) u.rect(x0, by, tw, bh, C(1, .2f, .2f, .3f)); }
    }
    // the stage bar (goochie): a dot where each level starts and one at the end, the crab travelling along it
    // goochie: chunkier and nicer: a pixel capsule track with a dark outline and hard shadow, a shine on the travelled part,
    // gem markers where each level starts, a chequered flag at the finish, the crab riding on top
    { float s = (float)tmax(1, (int)(g_pf.cap / 8.0f + .5f)); const int NS = G.script ? 1 : 2; const float sd = (float)Ui::shadowPx();
      float bw = floorf(tmin(W * .3f, 70 * s)), bx0 = floorf((W - bw) * .5f - 3 * s), bx1 = bx0 + bw, th = 2 * s, by = floorf(ry + c * .5f);
      float prog = clampf(G.stageProgress() / NS, 0, 1), cx = floorf(bx0 + bw * prog);
      // goochie: the details are drawn at twice the resolution (p = half a cell): same size on screen, finer pixels
      const float p = tmax(1.0f, floorf(s * .5f));
      auto pill = [&](float x, float y, float w, float h, Col col) { if (w <= 0) return; u.rect(x + 2 * p, y, tmax(0.0f, w - 4 * p), h, col); u.rect(x + p, y + p, w - 2 * p, h - 2 * p, col); u.rect(x, y + 2 * p, w, h - 4 * p, col); };
      const Col OLN = C(.03f, .03f, .10f, .92f), SH = C(0, 0, 0, .8f);
      // the finish flag first, so the track sits over its pole's foot: a thin pole with a gold knob, a waving chequered flag
      { float fx = floorf(bx1), py = by - 7 * s, ph = 7 * s + th;
        u.rect(fx + sd, py + sd, p, ph, SH); u.rect(fx - p, py - p, 3 * p, ph + p, OLN); u.rect(fx, py, p, ph, C(.85f, .85f, .9f));
        u.rect(fx - p, py - 3 * p, 3 * p, 3 * p, OLN); u.rect(fx, py - 2 * p, p, p, GOLD);
        float flx = fx + p; const int FC = 6, FR = 4; auto wave = [&](int q) { return (q == 2 || q == 3) ? p : 0.0f; };
        for (int q = 0; q < FC; q++) u.rect(flx + q * 2 * p + sd, py + wave(q) + sd, 2 * p, FR * 2 * p, SH);
        for (int q = 0; q < FC; q++) u.rect(flx + q * 2 * p, py + wave(q) - p, 2 * p + (q == FC - 1 ? p : 0), FR * 2 * p + 2 * p, OLN);
        for (int r = 0; r < FR; r++) for (int q = 0; q < FC; q++) u.rect(flx + q * 2 * p, py + wave(q) + r * 2 * p, 2 * p, 2 * p, ((r + q) & 1) ? C(.08f, .08f, .14f) : WHITE); }   // goochie: stays black and white at the goal
      pill(bx0 - p + sd, by - p + sd, bw + 2 * p, th + 2 * p, SH);   // hard shadow
      pill(bx0 - p, by - p, bw + 2 * p, th + 2 * p, OLN);              // a fine outline, rounded
      u.rect(bx0 + p, by, bw - 2 * p, th, C(.16f, .18f, .32f)); u.rect(bx0, by + p, bw, th - 2 * p, C(.16f, .18f, .32f));   // the road still to go
      u.rect(bx0 + p, by + th - p, bw - 2 * p, p, C(.10f, .11f, .22f));                    // its shaded underside
      if (cx > bx0 + p) { float tw = cx - bx0; u.rect(bx0 + p, by, tw - p, th, SAND); u.rect(bx0, by + p, tw, th - 2 * p, SAND);   // travelled:
          u.rect(bx0 + p, by + p, tw - 2 * p, p, C(1, .97f, .86f));                       // a shine,
          u.rect(bx0 + p, by + th - p, tw - p, p, C(.78f, .62f, .38f)); }                 // a shaded underside
      for (int k = 1; k < NS; k++) {   // a faceted gem where each later level starts
          float dx = floorf(bx0 + bw * k / NS), my = floorf(by + th * .5f); bool passed = prog * NS >= k - .001f;
          Col dc = passed ? GOLD : C(.45f, .5f, .7f), dl = passed ? C(1, .95f, .6f) : C(.7f, .75f, .95f), dd = passed ? C(.8f, .5f, .1f) : C(.3f, .33f, .5f);
          const int R = 4;   // radius in fine pixels
          for (int pass = 0; pass < 2; pass++) { float o = pass == 0 ? sd : 0; Col col = pass == 0 ? SH : OLN;
              for (int r = -R - 1; r <= R + 1; r++) { float hw = (R + 1 - abs(r)) * p + p; u.rect(dx - hw + o, my + r * p + o, 2 * hw, p, col); } }
          for (int r = -R; r <= R; r++) { float hw = (R - abs(r)) * p + p; u.rect(dx - hw, my + r * p, 2 * hw, p, r < 0 ? dl : r > 0 ? dd : dc); u.rect(dx - hw, my + r * p, hw, p, r < 0 ? dc : r > 0 ? dc : dc); }
          u.rect(dx - 2 * p, my - 2 * p, p, p, C(1, 1, 1, passed ? 1.0f : .6f)); }   // a glint
      (void)cx; }   // goochie: no crab icon riding the bar any more, the sand fill shows how far you've come
    // goochie: no graze counter on the HUD any more
    // the big one's health, under the comms box
    for (const Enemy& e : G.en) if (e.alive && e.type == E_HEAVY && e.state != ES_ENTER) { float bw = tmin(W * .5f, 240.0f), bx = floorf((W - bw) * .5f), by = 90 + c + 4; u.textf(W * .5f, 90, C(1, .6f, .3f), 1, 1, "BIG PUFFDAR"); u.rect(bx - 1, by, bw + 2, 6, C(0, 0, 0, .6f)); u.rect(bx, by + 1, bw * clampf(e.hp / e.maxhp, 0, 1), 4, e.hp < e.maxhp * .4f ? C(1, .2f, .15f) : C(1, .6f, .2f)); break; }
    if (G.gol.on && G.gol.phase != Game::GP_INTRO) { const Game::Golem& e = G.gol; float bw = tmin(W * .5f, 320.0f), bx = floorf((W - bw) * .5f), ty = G.comms.empty() ? 14.0f : 168.0f, by = ty + c + 6, f = clampf(e.hp / e.maxhp, 0, 1); u.textf(W * .5f, ty, C(1, .5f, .2f), 1, 1, "MAGMA GOLEM");   /* under the comms box while someone's talking */ u.rect(bx - 2, by, bw + 4, 10, C(0, 0, 0, .7f)); u.rect(bx, by + 2, bw * f, 6, e.dia > 0 ? WHITE : e.rage ? C(1, .2f, .12f) : C(1, .55f, .15f)); u.rect(bx + floorf(bw * .25f), by, 2, 10, C(1, 1, 1, .5f)); }
    // banners
    if (G.bannerT > 0 && G.banner[0] && G.alive) { float a = clampf(G.bannerT * 2, 0, 1); Col bc = C(G.bannerCol.x, G.bannerCol.y, G.bannerCol.z, a);
        u.boil = 2; u.boilFrame = (int)(g_clock * 8); u.textf(W * .5f, H * .30f, bc, 2, 1, "%s", G.banner); u.boil = 0; if (G.sub[0]) u.textf(W * .5f, H * .30f + 2 * c + 10, fade(WHITE, a * .85f), 1, 1, "%s", G.sub); }
    // score popups where things died
    for (Popup& p : G.pops) if (p.arc) {   // thrown up and sideways from where it died, then falls off the screen (speeds in screen heights per second)
        if (p.sx < -1e8f) { if (!project(p.p, p.sx, p.sy)) { p.life = 0; continue; } }
        float t = p.age, x = p.sx + p.vx * H * t, y = p.sy + (-.75f * t + .9f * t * t) * H;
        if (y > H + 20 || x < -100 || x > W + 100) { p.life = 0; continue; }
        u.textf(x, y, C(p.col.x, p.col.y, p.col.z, 1), 1, 1, "%s", p.txt); }
    for (const Popup& p : G.pops) { if (p.arc) continue; float sx, sy; if (project(p.p, sx, sy)) u.textf(sx, sy, C(p.col.x, p.col.y, p.col.z, clampf(p.life * 2, 0, 1)), 1, 1, "%s", p.txt); }
    loadCard(u);
    commBox(u);
    if (A.recording && fmodf(g_clock, 1.0f) < .7f) { u.rect(W * .5f - 30, H - 8 - c, 7, 7, C(1, .15f, .1f)); u.text(W * .5f - 19, H - 10 - c, "REC  F9", C(1, .3f, .25f)); }
    if (G.alive && G.phase != PH_LOAD) { aimDots(u); crosshair(u, floorf(cxI) + .5f, floorf(cyI) + .5f); }
}
// the title's test tiles (goochie): square buttons that drop you straight into a level, or into the transition at the moment
// Big Puffdar pops. Also keys 1 2 3.
static const int TILES = 6; static const char* TILE_NAME[TILES] = { "CORAL DEEP", "PILLARS", "TRANSITION", "LEVEL EDITOR", "BESTIARY", "LEVEL SELECT" };
// goochie: the dev links are small text only, no icons. A right-aligned column of comms-font lines in the bottom right.
// tileRect gives each line's hit box: x, y its top left, w its width, h its height
static void tileRect(int i, float& x, float& y, float& w, float& h) {
    float W = UI_W, H = UI_H; h = (float)g_pfNpc.lh + 2; char b[64]; snprintf(b, sizeof b, "%d  %s", i + 1, TILE_NAME[i]);
    w = (float)Ui::width(b, 1, &g_pfNpc) + 8; x = floorf(W - 10 - w); y = floorf(H - 10 - (TILES - i) * h);
}
static int tileAt(float cx, float cy) { for (int i = 0; i < TILES; i++) { float x, y, w, h; tileRect(i, x, y, w, h); if (cx >= x && cx < x + w && cy >= y && cy < y + h) return i; } return -1; }
static void drawTiles(Ui& u, int hover) {
    u.pf = &g_pfNpc;
    for (int i = 0; i < TILES; i++) {
        float x, y, w, h; tileRect(i, x, y, w, h);
        u.textf(x + w - 4, y + 1, hover == i ? C(1, .9f, .5f) : fade(SAND, .75f), 1, 2, "%d  %s", i + 1, TILE_NAME[i]);
    }
    u.pf = &g_pf;
}
static void titleScreen(int hover) {
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; float y = floorf(H * .15f); const float c = (float)g_pf.cap, lh = (float)g_pf.lh;
    u.rect(0, 0, W, H, C(0, 0, 0, .18f));
    // everything sized off the font so it fits at any text size: the title as big as fits in the width and a fifth of the height
    const char* TITLE = "CRABMOG64";   // goochie
    int tk = tmax(1, tmin(5, tmin((int)(W * .85f / tmax(1, Ui::width(TITLE))), (int)(H * .2f / c))));
    u.textf(W * .5f + 2, y + 2, C(.35f, .05f, .15f, .9f), tk, 1, "%s", TITLE); u.textf(W * .5f, y, CORAL, tk, 1, "%s", TITLE);
    float sy = y + tk * c + 12; u.textf(W * .5f, sy, ORANGE, 1, 1, "I ain't give a flyin' crab");   // goochie: in orange
    int ck = (2 * c <= H * .08f && Ui::width("CLICK TO CRAB", 2) < W * .6f) ? 2 : 1;
    if (fmodf(g_clock, 1.0f) < .65f) u.textf(W * .5f, floorf(sy + lh + H * .05f), WHITE, ck, 1, "CLICK TO CRAB");   // goochie
    // goochie: no controls tips on the title any more
    if (G.best > 0) u.textf(W - 10, 10, ORANGE, 1, 2, "BEST  %lld", G.best);   // top right: the dev links have the bottom right
    drawTiles(u, hover);
}
static void overScreen() {
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; float a = clampf(g_overT - 1.2f, 0, 1); if (a <= 0) return; const float c = (float)g_pf.cap, lh = (float)g_pf.lh;
    u.rect(0, 0, W, H, C(.05f, 0, .05f, .45f * a)); float y = floorf(H * .2f);
    int tk = Ui::width("SHELL CRACKED", 4) > W - 20 ? 3 : 4;
    u.textf(W * .5f, y, fade(CORAL, a), tk, 1, "SHELL CRACKED"); y += tk * c + 14;
    u.textf(W * .5f, y, fade(WHITE, a), 2, 1, "%lld", G.score); y += 2 * c + 10;
    if (g_newBest) u.textf(W * .5f, y, fade(ORANGE, a), 1, 1, "NEW BEST!"); else u.textf(W * .5f, y, fade(ORANGE, a * .8f), 1, 1, "best %lld", G.best); y += lh;
    u.textf(W * .5f, y, fade(SAND, a * .85f), 1, 1, "%d down   %d grazes   %d m   wave %d", G.kills, G.grazes, (int)(G.scroll * .5f), G.wave); y += lh * 2;
    if (g_overT > 2.2f && fmodf(g_clock, 1.0f) < .65f) u.textf(W * .5f, y, fade(WHITE, a), 1, 1, "click to fly again     esc for the %s", g_origin == OR_MAP ? "map" : g_origin == OR_EDIT ? "editor" : "title");
}
static void pauseScreen() {
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; u.rect(0, 0, W, H, C(0, 0, 0, .45f)); const float c = (float)g_pf.cap, lh = (float)g_pf.lh;
    float y = H * .33f; u.textf(W * .5f, y, WHITE, 3, 1, "PAUSED"); y += 3 * c + 14;
    u.textf(W * .5f, y, SAND, 1, 1, "click or esc to fly on     Q to give up%s", g_origin == OR_MAP ? " (back to the map)" : g_origin == OR_EDIT ? " (back to the editor)" : ""); y += lh;
    u.textf(W * .5f, y, fade(SAND, .7f), 1, 1, "volume %d  (- / +)     M mute", cfg.volume);
}
// ------------------------------------------------------------------ the world map and the editor
void edSound(int s, float v) { if (G.au) A.play(s, v); }   // (no audio in the self-test)
static void startGame(); static void toTitle();
#include "world.h"
#include "editor.h"
static Origin g_edFrom = OR_TITLE; static int g_runNode = -1; static LevelDef g_playLevel; static Overworld g_ow; static Editor g_ed; static float g_testFrom = 0; static bool g_edOpened = false;
static void resetDemo() { long long b = G.best; G.reset(); G.best = b; G.demo = true; G.invuln = 0; }
static void beginRun() { long long b = G.best; G.reset(); G.best = b; G.demo = false; G.god = false; G.islandWings = false; g_state = ST_PLAY; g_overT = 0; g_newBest = false; memset(g_mbHit, 0, sizeof g_mbHit); }
static void toMap() { resetDemo(); g_state = ST_MAP; g_origin = OR_MAP; g_ow.at = clampi(g_ow.at, 0, (int)g_ow.w.nodes.size() - 1); g_ow.cam.focus = V(g_ow.w.nodes[g_ow.at].x, 0, g_ow.w.nodes[g_ow.at].z - 4); g_ow.lastIsl = -2; }
static void toEditor(Origin from) {
    resetDemo(); g_state = ST_EDIT; g_edFrom = from;
    if (!g_edOpened || from != OR_EDIT) { g_ed.enter(&g_ow.w, &g_ow.prog, g_ow.at); g_edOpened = true; }
    g_ed.wantPlay = g_ed.wantExit = false;
}
static void playNode(int k) {
    if (k < 0 || k >= (int)g_ow.w.nodes.size()) return; const WNode& n = g_ow.w.nodes[k]; if (n.lv == LV_START) return;
    beginRun(); g_runNode = k; g_origin = OR_MAP; edSound(S_START, .4f); G.islandWings = onCloud(g_ow.w, n.x, n.z);
    if (n.lv == LV_FILE) { nodeLevel(g_ow.w, k, g_playLevel); G.startScripted(&g_playLevel); }
    else if (n.lv == LV_DEEP && !g_ow.prog.cleared[k]) G.startIntro();   // the first time: the squad's briefing
    else { G.level = n.lv; G.intro = false; G.leaveBox(); }
    G.mapRun = true;
}
static void testLevel(float from) {   // the editor's test fly, from the playhead
    g_playLevel = g_ed.lv; g_playLevel.sort(); beginRun(); g_origin = OR_EDIT; g_testFrom = from; G.startScripted(&g_playLevel, from); G.mapRun = true;
}
// a run's over (finished: you reached the end): back wherever it came from
static void afterRun(bool finished) {
    if (G.score > G.best) { G.best = G.score; saveBest(G.best); }
    if (g_origin == OR_EDIT) { toEditor(OR_EDIT); return; }
    if (g_origin == OR_MAP) { if (finished) { g_ow.recordStat(g_runNode, G.pickGot, G.pickTotal, G.coins, G.chestTotal()); g_ow.clearNode(g_runNode); } toMap(); return; }
    toTitle();
}
static void retryRun() { if (g_origin == OR_MAP) playNode(g_runNode); else if (g_origin == OR_EDIT) testLevel(g_testFrom); else startGame(); }

// F1: the debug settings menu. Up/down (or W/S) picks, enter/space/click toggles, F1 or esc closes. The game holds still while it is open.
static bool g_dbg = false; static int g_dbgSel = 0;
// the base size steps by whole pixel scales of the window (anything in between looks the same): dir +1 = bigger pixels
static void stepBase(int dir) {
    int wh = tmax(1, (int)R.scExt.height), s = tmax(1, (int)(wh / (float)R.targetLines + .5f)), ns = s + dir;
    if (ns < 1 || wh / ns < BASE_MIN || wh / ns > BASE_MAX * 2) return;
    cfg.baseLines = clampi(wh / ns, BASE_MIN, BASE_MAX * 2); R.targetLines = wh / ns; R.dirty = true; saveCfg();
}
static void debugMenu(const bool* hitK, bool click) {
    static int skip = 0;   // an action, not a setting: ends the current level (results, loading box, next level)
    static int wings = 0; wings = G.forceWings ? 1 : 0;
    enum { K_TOG, K_ACT, K_TEXT, K_BASE };
    struct Item { const char* name; int* v; int kind; } items[] = { { "impact rings", &cfg.impactRings, K_TOG }, { "crab wings (later stages)", &wings, K_TOG }, { "ui text size", &cfg.textPx, K_TEXT },
        { "base size", &cfg.baseLines, K_BASE }, { "skip to next level", &skip, K_ACT } };
    const int N = (int)(sizeof items / sizeof items[0]);
    if (hitK[VK_UP] || hitK['W']) g_dbgSel = (g_dbgSel + N - 1) % N;
    if (hitK[VK_DOWN] || hitK['S']) g_dbgSel = (g_dbgSel + 1) % N;
    Item& it = items[g_dbgSel];
    int dir = (hitK[VK_RIGHT] || hitK['D'] || hitK[VK_OEM_PLUS] || hitK[VK_ADD]) ? 1 : (hitK[VK_LEFT] || hitK['A'] || hitK[VK_OEM_MINUS] || hitK[VK_SUBTRACT]) ? -1 : 0;
    if ((hitK[VK_RETURN] || hitK[VK_SPACE] || click) && (it.kind == K_TOG || it.kind == K_ACT)) { *it.v ^= 1; if (it.kind == K_TOG) saveCfg(); A.play(S_UI, .3f); }
    G.forceWings = wings != 0;
    if (dir && it.kind == K_TEXT) { int n = clampi(cfg.textPx + dir, TEXT_MIN, TEXT_MAX); if (n != cfg.textPx) { cfg.textPx = n; loadFonts(n); saveCfg(); A.play(S_UI, .3f); } }
    if (dir && it.kind == K_BASE) { stepBase(-dir); A.play(S_UI, .3f); }   // right = a bigger base resolution (finer pixels)
    if (skip) { skip = 0; if (g_state == ST_PLAY && G.phase == PH_PLAY) { if (G.intro) G.endIntro(); G.endLevel(); g_dbg = false; return; } }
    if (hitK[VK_ESCAPE]) g_dbg = false;
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; const float c = (float)g_pf.cap, lh = (float)g_pf.lh;
    float bw = 0;   // as wide as the longest name plus its value, or the hint line
    for (int i = 0; i < N; i++) bw = tmax(bw, (float)(Ui::width("> ") + Ui::width(items[i].name) + Ui::width("< 1280X720 >")) + c * 3);
    bw = tmin(W - 20, tmax(bw, Ui::width("enter toggles   left/right changes   F1 closes") + c * 2));
    float bh = 3 * c + 28 + N * (lh + 4) + lh, bx = floorf((W - bw) * .5f), by = floorf(tmax(10.0f, H * .5f - bh * .5f));
    u.rect(0, 0, W, H, C(0, 0, 0, .4f)); u.rect(bx, by, bw, bh, C(.03f, .02f, .08f, .92f)); u.rect(bx, by, bw, 1, C(.6f, .5f, 1)); u.rect(bx, by + bh - 1, bw, 1, C(.6f, .5f, 1));
    float y = by + 10; u.textf(W * .5f, y, WHITE, 2, 1, "DEBUG"); y += 2 * c + 14;
    for (int i = 0; i < N; i++) { bool sel = i == g_dbgSel; Col col = sel ? C(1, .9f, .5f) : SAND;
        u.textf(bx + 14, y, col, 1, 0, "%s %s", sel ? ">" : " ", items[i].name); float vx = bx + bw - 14; Col vc = C(.5f, .9f, 1);
        switch (items[i].kind) {
        case K_ACT: u.textf(vx, y, vc, 1, 2, "GO"); break;
        case K_TOG: u.textf(vx, y, *items[i].v ? C(.5f, 1, .6f) : C(1, .4f, .35f), 1, 2, *items[i].v ? "ON" : "OFF"); break;
        case K_TEXT: u.textf(vx, y, vc, 1, 2, "%s %d px %s", cfg.textPx > TEXT_MIN ? "<" : " ", cfg.textPx, cfg.textPx < TEXT_MAX ? ">" : " "); break;
        case K_BASE: u.textf(vx, y, vc, 1, 2, "< %dx%d >", R.W, R.H); break;
        }
        y += lh + 4; }
    u.textf(W * .5f, y + 4, fade(SAND, .6f), 1, 1, "enter toggles   left/right changes   F1 closes");
}
static void startGame() { beginRun(); g_origin = OR_TITLE; G.startIntro(); }
static void toTitle() { resetDemo(); G.mystic = true; g_state = ST_TITLE; g_origin = OR_TITLE; }
static Input demoInput(float t) { Input in; float tx = sinf(t * .5f) * 3.5f, ty = -2.2f + sinf(t * .73f + 1) * 1.2f; in.mx = clampf((tx - G.pp.x) * .5f, -1, 1); in.my = clampf((ty - G.pp.y) * .5f, -1, 1); in.fire = false; in.roll = fmodf(t, 7.0f) < .02f; in.aim = norm(V(sinf(t * .4f) * .2f, .05f, -1)); return in; }

// ------------------------------------------------------------------ the test run: plays itself (can't die) and saves pictures into test_results
static void shot(const char* name) { snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name); R.draw(F); }
static Input botInput(float t, float& cx, float& cy) {
    Input in; in.fire = fmodf(t, 1.3f) < .8f; in.roll = false; int best = -1; float bd = 1e9f;
    for (size_t i = 0; i < G.en.size(); i++) { const Enemy& e = G.en[i]; if (!e.alive || (e.state == ES_ENTER && e.t < e.enterDelay + .5f) || e.p.z > -3) continue; float d = len(e.p - G.pp) + (e.type == E_HEAVY ? -30 : 0); if (d < bd) { bd = d; best = (int)i; } }
    vec3 target = best >= 0 ? G.en[best].p : V(0, 2, -40); float sl = 1;
    for (const Pick& k : G.picks) if (k.state == 0 && k.p.z < -8 && k.p.z > -120) { target = k.p; sl = .15f; break; }   // jellies first
    for (const Pillar& q : G.pils) if (q.brk && q.p.z < -6 && q.p.z > -110) { target = V(q.p.x, G.pp.y, q.p.z + q.r); sl = .1f; break; }   // then cracked rock in the way
    target += V(sinf(t * 6.1f) * 2.6f, cosf(t * 4.7f) * 2.2f, 0) * sl; in.aim = norm(target - G.cam);   // a sloppy shot, like a person
    float tx = sinf(t * .45f) * 5, ty = sinf(t * .7f) * 2.5f;   // drift, and slide away from whatever is about to arrive
    {   // pillars coming: head for the nearest x that's clear of every pillar in the next row
        float rowZ = -1e9f; for (const Pillar& q : G.pils) if (q.p.z < -1 && q.p.z > -60 && q.p.z > rowZ) rowZ = q.p.z;
        if (rowZ > -1e9f) { float bestX = G.pp.x, bd2 = 1e9f;
            for (float x = -PX; x <= PX + .01f; x += .25f) { bool ok = true; for (const Pillar& q : G.pils) if (fabsf(q.p.z - rowZ) < 3 && fabsf(x - q.p.x) < q.r + CRAB_HW + .35f && !(q.brk && q.hp < q.maxhp * .5f)) ok = false;
                if (ok && fabsf(x - G.pp.x) < bd2) { bd2 = fabsf(x - G.pp.x); bestX = x; } }
            tx = bestX; }
    }
    for (const Bullet& b : G.bu) if (b.p.z < 0 && b.v.z > 0) { float tc = -b.p.z / b.v.z; if (tc > .6f) continue; vec3 x = b.p + b.v * tc; float dx = G.pp.x - x.x, dy = G.pp.y - x.y, d2 = dx * dx + dy * dy; if (d2 < 2.5f) { tx = G.pp.x + dx * 4; ty = G.pp.y + dy * 4; } }
    in.mx = clampf((tx - G.pp.x) * 1.2f, -1, 1); in.my = clampf((ty - G.pp.y) * .6f, -1, 1);
    float sx = UI_W * .5f, sy = UI_H * .5f; project(G.cam + in.aim * 50, sx, sy); cx = sx; cy = sy;
    return in;
}
// ------------------------------------------------------------------ the bestiary (goochie): a page per island, its creatures
// in a list, and the picked one turning in 3D: idle, its attack, and its death, on a loop
static const int BEST_PAGES = 8;
static int bestList(int page, int* out) {
    if (page == 0) { static const int S[] = { E_DART, E_SPIN, E_JELLY, E_LANCE, E_PIRANHA, E_URCHIN, E_MANTIS, E_EEL, E_HERMIT, E_ANGLER }; for (int i = 0; i < 10; i++) out[i] = S[i]; return 10; }
    if (page == 7) { out[0] = E_HEAVY; return 1; }
    int n = BIOME_FOE_N[page]; for (int i = 0; i < n; i++) out[i] = BIOME_FOES[page][i]; return n;
}
static const char* bestPageName(int p) { return p == 7 ? "BOSSES" : BIOME_NAME[p]; }
static Col bestPageCol(int p) { return p == 7 ? C(1, .4f, .35f) : WORLD_NAME_COL; }   // world names are yellow (goochie)
static const char* bestBlurb(int t) {
    switch (t) {
    case E_DART: return "A gull-winged drone. Flies in lines and Vs, throws fans of shots, then peels off to dive at you.";
    case E_SPIN: return "A spinning saw disc with a violet eye. Sprays spirals while it turns.";
    case E_JELLY: return "A drifting jellyfish, dome tipped toward you. Stings in rings.";
    case E_LANCE: return "A needle fish, all point. Lines up and lances straight through.";
    case E_HEAVY: return "Guardian of the Coral Deep: a great armoured pufferfish. Throws everything, angrier when hurt.";
    case E_PIRANHA: return "All teeth, chomping. Comes in schools.";
    case E_URCHIN: return "A ball of needles, slowly turning. Spits them out in a growing star.";
    case E_EEL: return "A long wriggling eel, crackling with charge.";
    case E_HERMIT: return "A crab in a heavy spiral shell. Slow, and very tough.";
    case E_FROG: return "A poison dart frog: bright, spotted, throat puffing. Spits poison fans.";
    case E_WASP: return "A giant wasp, stinger and all. Fast, and stings early.";
    case E_BEETLE: return "Armoured and thorny. Curls up and rolls at you.";
    case E_TOAD: return "A fat toad with a toadstool on its back. Puffs out spores that hang, then rush at you.";
    case E_SCORP: return "Claws out, the sting curled over its back.";
    case E_LOCUST: return "A small hopper, wings a blur. Never alone: a whole swarm.";
    case E_VULTURE: return "Big dark wings, a bald pink head. Circles high, then drops on you.";
    case E_CACTUS: return "A walking cactus, needles everywhere. Shoots them in a star.";
    case E_BAT: return "A frost bat: leathery wings, an ice-blue glare. Bursts of ice shards.";
    case E_YETI: return "A yeti curled up in a rolling snowball. Bowls into you.";
    case E_SPIDER: return "A crystal spider: a glassy body, ice shards on its back.";
    case E_FOX: return "An arctic fox mid-bound, big bushy tail. Quick and dodgy.";
    case E_RAT: return "A sewer rat: whiskers, buck teeth, a long pink tail. Scurries up from below.";
    case E_PIGEON: return "A pigeon in a bandit's mask. Dive-bombs from above.";
    case E_LIGHT: return "A traffic light come alive: red, amber, green, then a beam of shots.";
    case E_TAXI: return "A yellow cab, headlights on. Honk honk: it rams you.";
    case E_SPRITE: return "A wisp of wind with a face, swirling. Little magic shooters.";
    case E_MOTH: return "A fuzzy sky moth, eye spots on its wings. Shakes off blooms of dust.";
    case E_CROW: return "A storm crow, sparks crackling off its feathers.";
    case E_HARPY: return "Half bird: feathered wings, talons, a wild crest. Swoops at you.";
    case E_MITE: return "A tiny star mite: spiky, glowing, lots of legs. Comes in swarms.";
    case E_DRONE: return "A floating crystal with an eye, shards orbiting it. Sprays a spinning cross.";
    case E_NEBULA: return "A cosmic jellyfish: a glowing dome with stars inside, trailing light.";
    case E_ROCKCRAB: return "An asteroid with claws: a cratered shell, glowing cracks.";
    case E_ANGLER: return "A huge jaw, needle teeth and a glowing lure. Throws a wall of light with one gap.";
    case E_MANTIS: return "Rainbow plates, club arms cocked. Jinks about, then punches straight through you.";
    case E_TOUCAN: return "That huge rainbow beak. Spits fans of seeds from the canopy.";
    case E_SNAPPER: return "A man-eating flower pod. Rises from below and blooms pollen flowers.";
    case E_TUMBLE: return "A tumbleweed bouncing in on the wind, a pair of beady eyes inside.";
    case E_SCARAB: return "A golden temple guardian holding up a sun disc. Throws walls.";
    case E_PENGUIN: return "A penguin in flying goggles. Belly-flop dive bombs.";
    case E_ICICLE: return "A frozen crown of icicles and a cold face. Walls of falling ice.";
    case E_COPTER: return "A news chopper: spinning rotor, a searchlight sweeping for you.";
    case E_BOOMBOX: return "A boombox on little wings, speakers thumping. The bass drops in rings.";
    case E_PUFFBALL: return "Swells up, cheeks puffed, and bursts into rings.";
    case E_KITE: return "A manta made of kite cloth, a ribbon tail streaming.";
    case E_UFO: return "A chrome saucer with a little green pilot under the dome. Ray spirals.";
    case E_COMET: return "Pale wings, an icy head, a long tail of stardust. Very fast.";
    case E_MONKEY: return "Swings down from the canopy on a vine, pelting you with coconuts.";
    case E_FLYMONKEY: return "Feathered wings, a red vest and a fez. Swoops out of the clouds lobbing cloud-puffs.";
    default: return "";
    }
}
static const char* bestAttack(int base) {
    switch (base) { case FB_FAN: return "fans"; case FB_SPIRAL: return "spirals"; case FB_RING: return "rings"; case FB_BURST: return "aimed bursts";
    case FB_BOSS: return "everything"; case FB_NONE: return "rams you"; case FB_WALL: return "walls, one gap";
    case FB_FLOWER: return "flower blooms"; case FB_STAR: return "growing stars"; case FB_BLADE: return "sweeping blades"; case FB_SURGE: return "hang, then rush";
    case FB_ORBIT: return "curling lattice"; case FB_CROSS: return "spinning cross"; case FB_TWIN: return "twin spirals"; case FB_HELIX: return "corkscrews"; default: return "-"; }
}
struct BestShot { vec3 p, v; float delay, age, curl = 0, accel = 0; };
struct BestPart { vec3 p, v, col; float life, max, size; bool chunk; };
static struct Bestiary { int page = 0, sel = 0, mode = 0; float t = 0; std::vector<BestShot> shots; std::vector<BestPart> parts; bool fired = false, burst = false; float lastCt = 0; } g_best;
static void bestReset() { g_best.t = 0; g_best.shots.clear(); g_best.parts.clear(); g_best.fired = g_best.burst = false; g_best.lastCt = 0; }
static void toBestiary() { g_state = ST_BEST; bestReset(); }
// ---- goochie: quick level select (a title submenu): every level on the map in one screen, a column per island.
// Click or enter plays it (a normal map run: it counts as cleared, and you land back on the map after)
static int g_lsCol = 0, g_lsRow = 0;
struct LsCol { int biome; std::vector<int> nodes; };
static std::vector<LsCol> lsColumns() {
    std::vector<LsCol> cols;
    for (int b = B_SEA; b < B_N; b++) { LsCol c; c.biome = b;
        for (size_t k = 0; k < g_ow.w.nodes.size(); k++) { const WNode& n = g_ow.w.nodes[k]; if (n.lv == LV_START) continue;
            int isl = islandAt(g_ow.w, n.x, n.z), nb = isl >= 0 ? g_ow.w.isl[isl].biome : B_SEA; if (nb == b) c.nodes.push_back((int)k); }
        if (!c.nodes.empty()) cols.push_back(c); }
    return cols;
}
// layout: columns as wide as their longest name, wrapping onto a second band if they don't fit across
// each column as wide as its own names; columns packed left to right into bands that fit the width, each band as tall as its
// longest column. The island names are in the comms font too so the whole map fits on one screen
static const float LS_TOP = 92, LS_GAP = 18;
static float lsColW(const LsCol& c) { float cw = (float)Ui::width(BIOME_NAME[c.biome], 1, &g_pfNpc) + 12; for (int k : c.nodes) cw = tmax(cw, (float)Ui::width(g_ow.w.nodes[k].name, 1, &g_pfNpc) + 20); return floorf(cw); }
static void lsRect(const std::vector<LsCol>& cols, int ci, int ri, float& x, float& y, float& w, float& h, float* hx = nullptr, float* hy = nullptr) {
    float W = UI_W; const float rh = (float)g_pfNpc.lh + 2, hh = (float)g_pfNpc.lh + 8;
    int bandOf[16] = {}, nb = 0; float bandW[16] = {}, bandH[16] = {};
    for (int i = 0; i < (int)cols.size() && i < 16; i++) { float cw = lsColW(cols[i]);
        if (bandW[nb] > 0 && bandW[nb] + LS_GAP + cw > W - 40) nb++;
        bandW[nb] += (bandW[nb] > 0 ? LS_GAP : 0) + cw; bandH[nb] = tmax(bandH[nb], hh + cols[i].nodes.size() * rh + 16); bandOf[i] = nb; }
    int b = bandOf[ci]; float bx = floorf((W - bandW[b]) * .5f), by = LS_TOP; for (int k = 0; k < b; k++) by += bandH[k];
    for (int i = 0; i < ci; i++) if (bandOf[i] == b) bx += lsColW(cols[i]) + LS_GAP;
    x = bx; w = lsColW(cols[ci]); h = rh; if (hx) *hx = x; if (hy) *hy = by; y = by + hh + ri * rh;
}
static void toLevelSelect() { g_state = ST_LSEL; }
static void levelSelectScreen(float cx, float cy, bool click) {
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; const float lh = (float)g_pf.lh;
    std::vector<LsCol> cols = lsColumns(); if (cols.empty()) { toTitle(); return; }
    u.rect(0, 0, W, H, C(0, 0, 0, .55f));
    u.textf(W * .5f, floorf((LS_TOP - lh) * .5f), ORANGE, 1, 1, "LEVEL SELECT");
    // keys: up/down in a column, left/right across
    g_lsCol = clampi(g_lsCol, 0, (int)cols.size() - 1);
    if (g_hit[VK_LEFT] || g_hit['A']) g_lsCol = (g_lsCol + (int)cols.size() - 1) % (int)cols.size();
    if (g_hit[VK_RIGHT] || g_hit['D']) g_lsCol = (g_lsCol + 1) % (int)cols.size();
    int n = (int)cols[g_lsCol].nodes.size(); g_lsRow = clampi(g_lsRow, 0, n - 1);
    if (g_hit[VK_UP] || g_hit['W']) g_lsRow = (g_lsRow + n - 1) % n;
    if (g_hit[VK_DOWN] || g_hit['S']) g_lsRow = (g_lsRow + 1) % n;
    int hovC = -1, hovR = -1;
    for (int ci = 0; ci < (int)cols.size(); ci++) for (int ri = 0; ri < (int)cols[ci].nodes.size(); ri++) { float x, y, w, h; lsRect(cols, ci, ri, x, y, w, h);
        if (cx >= x && cx < x + w && cy >= y && cy < y + h) { hovC = ci; hovR = ri; } }
    static float lastCx = -1, lastCy = -1; if ((cx != lastCx || cy != lastCy) && hovC >= 0) { g_lsCol = hovC; g_lsRow = hovR; } lastCx = cx; lastCy = cy;
    const Col SELY = C(1, .86f, .22f), SELT = C(.08f, .06f, .02f);
    for (int ci = 0; ci < (int)cols.size(); ci++) {
        float x, y, w, h, hx, hy; lsRect(cols, ci, 0, x, y, w, h, &hx, &hy);
        u.pf = &g_pfNpc;
        u.textf(hx + 4, hy, WORLD_NAME_COL, 1, 0, "%s", BIOME_NAME[cols[ci].biome]);   // world names are orange (goochie)
        u.rect(hx + 4, hy + g_pfNpc.lh + 1, w - 8, 2, fade(WORLD_NAME_COL, .5f));
        for (int ri = 0; ri < (int)cols[ci].nodes.size(); ri++) { lsRect(cols, ci, ri, x, y, w, h); const WNode& nd = g_ow.w.nodes[cols[ci].nodes[ri]];
            int k = cols[ci].nodes[ri]; bool sel = ci == g_lsCol && ri == g_lsRow, clr = k < (int)g_ow.prog.cleared.size() && g_ow.prog.cleared[k];
            if (sel) { u.rect(x, y, w, h, SELY); u.shadowOv = 0; }
            Col tc = sel ? SELT : nd.boss ? CORAL : clr ? C(.35f, 1, .45f) : WHITE;
            u.textf(x + 8, y + 3, tc, 1, 0, "%s", nd.name); u.shadowOv = -1; }
        u.pf = &g_pf; }
    u.pf = &g_pfNpc; u.textf(W * .5f, H - 14 - g_pfNpc.lh, fade(SAND, .8f), 1, 1, "ENTER PLAYS    ESC BACK"); u.pf = &g_pf;
    bool go = g_hit[VK_RETURN] || g_hit[VK_SPACE] || (click && hovC >= 0);
    if (go) { int k = cols[g_lsCol].nodes[g_lsRow]; A.play(S_UI, .3f); playNode(k); }
}
static const vec3 BEST_HOME = { -.2f, .5f, -10 };
// the 3D side: the creature on a glowing pedestal in the starry void, doing its thing
static void bestiary3D(int type, float dt) {
    Bestiary& b = g_best; b.t += dt; const ETInfo& I = ETI[type];
    F.cam = V(0, 0, 0); F.scroll = 0; F.uw = 0; F.dark = 0; F.vd = 1; F.cloudy = 0; F.fogCol = V(.004f, 0, .018f); F.fogD = 400; F.amb = .55f; F.flash = 0; F.hurt = 0; F.fade = 1;
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; const vec3 home = BEST_HOME, cam = V(0, 0, 0);
    float s = I.scale * tmin(1.5f, 2.2f / I.r), tm = g_clock;
    { Light l; l.pos = home + V(4, 5, 5); l.radius = 22; l.col = V(1, .95f, .9f) * .8f; F.lights.push_back(l); Light r; r.pos = home + V(-5, 1, -3); r.radius = 16; r.col = V(.4f, .5f, 1) * .9f; F.lights.push_back(r); }
    vec3 pc = home + V(0, -3.4f, 0); ellip(o, xfAt(pc), V(0, 0, 0), V(3.4f, .25f, 3.4f), 16, 4, V(.12f, .10f, .22f), V(.06f, .05f, .12f));   // the pedestal
    for (int k = 0; k < 32; k++) { float a0 = k * 2 * PI / 32, a1 = (k + 1) * 2 * PI / 32; beam(g, pc + V(cosf(a0) * 3.4f, .26f, sinf(a0) * 3.4f), pc + V(cosf(a1) * 3.4f, .26f, sinf(a1) * 3.4f), .07f, V(.3f, .95f, 1), .8f, cam); }
    vec3 pos = home + V(0, sinf(tm * 1.7f) * .2f, 0), face = V(0, 0, 1); float fl = 0, sc = s; bool show = true;
    if (b.mode == 0) { float yaw = b.t * .8f; face = V(sinf(yaw), 0, cosf(yaw)); }
    else if (b.mode == 1) {   // the attack: wind up (blinking, the red ring), fire its pattern, and dive if it's a rammer
        const float T = 3.2f; float ct = fmodf(b.t, T); if (ct < b.lastCt) b.fired = false; b.lastCt = ct;
        face = norm(V(sinf(b.t * .5f) * .15f, 0, 1));
        if (ct < .9f) { if (fmodf(ct, .12f) < .06f) fl = .7f; sprite(g, pos, I.r * 1.2f * s / I.scale, G_RING, V(1, .2f, .2f), .5f + .5f * sinf(tm * 30)); }
        if (I.base == FB_NONE) { float d = smooth(.9f, 1.4f, ct) - smooth(1.9f, 2.9f, ct); pos = pos + V(0, -d * 1.2f, d * 7.5f); if (d > .05f) sprite(g, pos, I.r * 1.2f * s / I.scale, G_RING, V(1, .2f, .2f), .7f); }
        else pos = pos + V(0, 0, -.4f * smooth(.9f, 1.0f, ct) * (1 - smooth(1.0f, 1.5f, ct)));
        if (ct >= .9f && !b.fired) { b.fired = true; vec3 o0 = pos + V(0, 0, 1);
            auto shot = [&](vec3 p, vec3 v, float d, float curl = 0, float accel = 0) { b.shots.push_back({ p, v, d, 0, curl, accel }); };
            auto rad = [&](float a, float r, float z) { return V(cosf(a) * r, sinf(a) * r, z); };
            auto fan = [&](float d) { for (int i = -3; i <= 3; i++) { float a = i * .2f; shot(o0, V(sinf(a) * 5.5f, -.5f + fabsf((float)i) * .25f, cosf(a) * 5.5f), d); } };
            auto ring = [&](float d, float off) { for (int i = 0; i < 18; i++) { float a = i * 2 * PI / 18 + off; shot(o0, V(cosf(a) * 5, sinf(a) * 5, 2.5f), d); } };
            switch (I.base) {
            case FB_FAN: fan(0); fan(.25f); break;
            case FB_SPIRAL: for (int k = 0; k < 30; k++) { float a = k * .5f; shot(o0, V(cosf(a) * 4.5f, sinf(a) * 4.5f, 3), k * .035f); } break;
            case FB_RING: ring(0, 0); ring(.35f, PI / 18); break;
            case FB_BURST: for (int v = 0; v < 3; v++) for (int k = 0; k < 4; k++) { vec3 tg = V((k - 1.5f) * .35f, .2f + (k & 1) * .3f, 0); shot(o0, norm(tg - o0) * 12, v * .14f); } break;
            case FB_WALL: for (float x = -6.4f; x <= 6.41f; x += 1.6f) for (float y = -3.3f; y <= 4.31f; y += 1.52f) { if (fabsf(x) < 1.7f && fabsf(y - .5f) < 1.7f) continue; shot(V(x, y, o0.z - 2), V(0, 0, 4), fabsf(x) * .02f); } break;
            case FB_BOSS: ring(0, 0); fan(.3f); ring(.6f, PI / 18); break;
            case FB_FLOWER: for (int v = 0; v < 2; v++) for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5 + v * PI / 5; shot(o0, rad(a, 5.5f, 2.5f), v * .6f); shot(o0, rad(a - .2f, 4.4f, 2.5f), v * .6f); shot(o0, rad(a + .2f, 4.4f, 2.5f), v * .6f); shot(o0, rad(a, 2.6f, 2.5f), v * .6f); } break;
            case FB_STAR: for (int v = 0; v < 2; v++) for (int k = 0; k < 30; k++) { float a = k * 2 * PI / 30, pk = fabsf(cosf(a * 2.5f)), f = .4f + .6f * pk * pk * pk; shot(o0, rad(a + v * .6f, 5.6f * f, 2.5f), v * .6f); } break;
            case FB_BLADE: for (int k = 0; k < 19; k++) { float x = (k - 9) * .7f; shot(o0, V(x, 0, 3), 0); shot(o0, V(0, x, 3), .7f); } break;
            case FB_SURGE: for (int k = 0; k < 16; k++) shot(o0, norm(V(rnd(-.7f, .7f), rnd(-.55f, .55f), 1)) * 1.0f, 0, 0, 9); break;
            case FB_ORBIT: for (int k = 0; k < 14; k++) { float a = k * 2 * PI / 14; shot(o0, rad(a, 4, 2.5f), 0, 1.3f); shot(o0, rad(a + PI / 14, 4, 2.5f), 0, -1.3f); } break;
            case FB_CROSS: for (int k = 0; k < 24; k++) for (int j = 0; j < 4; j++) shot(o0, rad(k * .16f + j * PI * .5f, 4.5f, 3), k * .07f); break;
            case FB_TWIN: for (int k = 0; k < 18; k++) for (int j = 0; j < 2; j++) { shot(o0, rad(k * .38f + j * PI, 4.5f, 3), k * .09f); shot(o0, rad(-k * .38f + j * PI, 4.5f, 3), k * .09f); } break;
            case FB_HELIX: for (int k = 0; k < 30; k++) for (int j = 0; j < 2; j++) shot(o0, rad(k * .75f + j * PI, .7f, 6), k * .04f); break;
            default: break;
            } }
    } else {   // the death: a white flash, a shudder and a spin, then it bursts into sparks and chunks; back after a beat
        const float T = 2.8f; float ct = fmodf(b.t, T); if (ct < b.lastCt) b.burst = false; b.lastCt = ct;
        if (ct < .3f) { fl = 1; sc = s * (1 - smooth(.12f, .3f, ct) * .6f); float sp = ct * 30; face = V(sinf(sp), 0, cosf(sp)); pos = pos + V(sinf(tm * 70) * .15f, 0, 0); }
        else if (ct < 2.0f) show = false;
        else { sc = s * smooth(2.0f, 2.6f, ct); }
        if (ct >= .3f && !b.burst) { b.burst = true;
            for (int k = 0; k < 40; k++) { vec3 d = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); b.parts.push_back({ pos, d * rnd(3, 12), mix(I.shot, V(1, 1, .8f), rnd(0, .5f)), 0, 0, rnd(.25f, .7f), false }); b.parts.back().life = b.parts.back().max = rnd(.5f, 1.2f); }
            for (int k = 0; k < 14; k++) { vec3 d = norm(V(rnd(-1, 1), rnd(-.2f, 1), rnd(-1, 1))); b.parts.push_back({ pos, d * rnd(3, 8), I.body, 0, 0, rnd(.25f, .55f) * s / 1.45f, true }); b.parts.back().life = b.parts.back().max = rnd(.9f, 1.5f); }
            b.parts.push_back({ pos, V(0, 0, 0), V(1, .85f, .55f), .35f, .35f, 9, false }); }
    }
    if (show && sc > .01f && type == E_MONKEY) { Xf mx = xfLook(pos, face, sc); drawLiana(o, mx(MONKEY_GRIP + V(0, 9, 0)), mx(MONKEY_GRIP), V(0, 0, 0), .07f * sc, 1.9f * sc, tm, 3); }   // it hangs on its liana here too
    if (show && sc > .01f) drawFoe(o, type, xfLook(pos, face, sc), tm, 0, fl, b.mode == 2 ? 1.0f : 0.0f);
    for (size_t i = 0; i < b.shots.size();) { BestShot& q = b.shots[i]; q.age += dt; float live = q.age - q.delay;
        if (live > 0) { if (q.curl != 0) { float a = q.curl * dt, c = cosf(a), s = sinf(a), x = q.v.x * c - q.v.y * s, y = q.v.x * s + q.v.y * c; q.v.x = x; q.v.y = y; }
            if (q.accel != 0 && live > .5f) { float s0 = len(q.v), ns = tmin(s0 + q.accel * dt, 10.0f); q.v = q.v * (ns / tmax(s0, 1e-4f)); }
            q.p = q.p + q.v * dt; }
        if (live > 2.4f || q.p.z > -.6f) { b.shots.erase(b.shots.begin() + i); continue; }
        if (live > 0) { sphere(o, q.p, .3f, mix(I.shot, V(1, 1, 1), .25f), M_CAP1); sprite(g, q.p, .95f, G_SOFT, I.shot, .55f); }
        i++; }
    for (size_t i = 0; i < b.parts.size();) { BestPart& q = b.parts[i]; q.life -= dt; if (q.life <= 0) { b.parts.erase(b.parts.begin() + i); continue; }
        q.p = q.p + q.v * dt; q.v = q.v * (1 - tmin(1.0f, 1.6f * dt)); q.v.y -= (q.chunk ? 14 : 4) * dt; float k = q.life / q.max;
        if (q.chunk) box(o, xfRot(xfAt(q.p), norm(V(1, .7f, .3f)), q.life * 9 + i), V(0, 0, 0), V(q.size, q.size, q.size), q.col);
        else sprite(g, q.p, q.size * (q.max > .34f && q.max < .36f ? 1 : k), G_SOFT, q.col, k);
        i++; }
}
// the flat side: the island tabs, the list, the facts, the preview buttons. Immediate mode: draws and takes clicks in one pass
static void bestiaryScreen(float cx, float cy, bool click, float dt) {
    Bestiary& b = g_best; int L[16]; int n = bestList(b.page, L); b.sel = clampi(b.sel, 0, n - 1); int type = L[b.sel];
    if (g_hit['A'] || g_hit[VK_LEFT]) { b.page = (b.page + BEST_PAGES - 1) % BEST_PAGES; b.sel = 0; bestReset(); A.play(S_UI, .25f); }
    if (g_hit['D'] || g_hit[VK_RIGHT]) { b.page = (b.page + 1) % BEST_PAGES; b.sel = 0; bestReset(); A.play(S_UI, .25f); }
    n = bestList(b.page, L);
    if (g_hit['W'] || g_hit[VK_UP] || g_wheel > 0) { b.sel = (b.sel + n - 1) % n; bestReset(); A.play(S_UI, .2f); }
    if (g_hit['S'] || g_hit[VK_DOWN] || g_wheel < 0) { b.sel = (b.sel + 1) % n; bestReset(); A.play(S_UI, .2f); }
    for (int m = 0; m < 3; m++) if (g_hit['1' + m]) { b.mode = m; bestReset(); A.play(S_UI, .25f); }
    if (g_hit[VK_SPACE] || g_hit[VK_TAB]) { b.mode = (b.mode + 1) % 3; bestReset(); A.play(S_UI, .25f); }
    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; float W = UI_W, H = UI_H; const float c = (float)g_pf.cap, lh = (float)g_pf.lh;
    auto in = [&](float x, float y, float w, float h) { return cx >= x && cx < x + w && cy >= y && cy < y + h; };
    bool clicked = false;   // only one thing takes a click
    // goochie: the selected one gets a full yellow background (dark text on it); no line under the < > arrows
    const Col SELY = C(1, .86f, .22f), SELT = C(.08f, .06f, .02f);
    auto button = [&](float x, float y, float w, float h, const char* label, bool on, Col col, bool line = true) {
        bool hv = in(x, y, w, h); u.rect(x, y, w, h, on ? SELY : C(0, 0, 0, hv ? .6f : .45f));
        if (line && !on) u.rect(x, y + h - 3, w, 3, hv ? fade(col, .8f) : fade(col, .35f));
        u.shadowOv = on ? 0 : -1; u.textf(x + w * .5f, floorf(y + (h - (float)u.pf->cap) * .5f), on ? SELT : hv ? col : fade(SAND, .85f), 1, 1, "%s", label); u.shadowOv = -1;
        if (hv && click && !clicked) { clicked = true; return true; } return false; };
    // the title and the island tabs
    u.textf(24 + 2, 22 + 2, C(.35f, .05f, .15f, .9f), 1, 0, "BESTIARY"); u.textf(24, 22, CORAL, 1, 0, "BESTIARY");
    Col pcol = bestPageCol(b.page); float hx = W * .5f, hy = 14, aw = 46;
    float nw = (float)tmax(Ui::width(bestPageName(b.page), 2), 300);
    if (button(hx - nw * .5f - aw - 10, hy, aw, 2 * c, "<", false, pcol, false)) { b.page = (b.page + BEST_PAGES - 1) % BEST_PAGES; b.sel = 0; bestReset(); A.play(S_UI, .25f); }
    if (button(hx + nw * .5f + 10, hy, aw, 2 * c, ">", false, pcol, false)) { b.page = (b.page + 1) % BEST_PAGES; b.sel = 0; bestReset(); A.play(S_UI, .25f); }
    u.textf(hx, hy, pcol, 2, 1, "%s", bestPageName(b.page));
    for (int p = 0; p < BEST_PAGES; p++) { float dx = hx + (p - (BEST_PAGES - 1) * .5f) * 18; u.rect(dx - 4, hy + 2 * c + 10, 8, 8, p == b.page ? pcol : C(1, 1, 1, .25f)); }
    n = bestList(b.page, L); b.sel = clampi(b.sel, 0, n - 1);
    // goochie: the list, the facts and the animation picker all in the spoken-text font (Bakso Sapi), easier to read
    u.pf = &g_pfNpc; const float nlh = (float)g_pfNpc.lh, nc = (float)g_pfNpc.cap;
    // the list
    float lx = 24, ly = 120, lw = 240, rh = floorf(nlh + 10);
    for (int i = 0; i < n; i++) lw = tmax(lw, (float)Ui::width(ETI[L[i]].name, 1, &g_pfNpc) + 30);
    u.rect(lx - 8, ly - 8, lw + 16, n * rh + 16, C(0, 0, 0, .4f));
    for (int i = 0; i < n; i++) { float y = ly + i * rh; bool on = i == b.sel, hv = in(lx, y, lw, rh);
        if (on) u.rect(lx, y, lw, rh - 2, SELY);
        else if (hv) u.rect(lx, y, lw, rh - 2, C(1, 1, 1, .08f));
        u.shadowOv = on ? 0 : -1; u.textf(lx + 14, floorf(y + (rh - 2 - nc) * .5f), on ? SELT : hv ? pcol : fade(SAND, .85f), 1, 0, "%s", ETI[L[i]].name); u.shadowOv = -1;
        if (hv && click && !clicked) { clicked = true; if (i != b.sel) { b.sel = i; bestReset(); A.play(S_UI, .2f); } } }
    type = L[b.sel]; const ETInfo& I = ETI[type];
    // the facts: no description paragraph, just the stats, the attack and the group size
    float ix = W - 24 - 400, iy = 120, iw = 400;
    float ph = nc + 14 + 3 * nlh + 18;
    u.rect(ix - 8, iy - 8, iw + 16, ph, C(0, 0, 0, .45f)); u.rect(ix - 8, iy - 8, iw + 16, 3, pcol);
    u.textf(ix + 6, iy + 4, WHITE, 1, 0, "%s", I.name); float y = iy + 4 + nlh + 6;
    auto fact = [&](float x, const char* k, Col vc, const char* v) { u.text(x, y, k, fade(SAND, .75f)); u.text(x + Ui::width(k, 1, &g_pfNpc) + 10, y, v, vc); };
    char sb[48]; snprintf(sb, sizeof sb, "%d", (int)I.hp); fact(ix + 6, "HEALTH", WHITE, sb); snprintf(sb, sizeof sb, "%d", I.score); fact(ix + iw * .5f, "POINTS", ORANGE, sb); y += nlh;
    fact(ix + 6, "ATTACK", C(I.shot.x, I.shot.y, I.shot.z), bestAttack(I.base)); y += nlh;
    if (I.nr > 1) snprintf(sb, sizeof sb, "%d to %d at a time", I.n0, I.n0 + I.nr - 1); else snprintf(sb, sizeof sb, "alone"); fact(ix + 6, "GROUP", WHITE, sb);
    // goochie: the animation picker in a vertical list under the stats
    { const char* MN[3] = { "IDLE", "ATTACK", "DEATH" }; float bw = iw + 16, bh = floorf(nlh + 10), gap = 6, bx = ix - 8, by = iy - 8 + ph + 14;
      for (int m = 0; m < 3; m++) { char lab[32]; snprintf(lab, sizeof lab, "%d  %s", m + 1, MN[m]); if (button(bx, by + m * (bh + gap), bw, bh, lab, b.mode == m, pcol)) { b.mode = m; bestReset(); A.play(S_UI, .25f); } } }
    u.pf = &g_pf;
    // the death's points popping up
    if (b.mode == 2) { float ct = fmodf(b.t, 2.8f); if (ct > .3f && ct < 1.5f) { float sx, sy; if (project(BEST_HOME + V(0, 1.5f + (ct - .3f) * 1.5f, 0), sx, sy)) u.textf(sx, sy, fade(ORANGE, clampf((1.5f - ct) * 2, 0, 1)), 1, 1, "+%d", I.score); } }
    u.textf(W - 24, 22, fade(SAND, .7f), 1, 2, "%d / %d", b.sel + 1, n);
    u.pf = &g_pfNpc; u.textf(W * .5f, H - 10 - (float)g_pfNpc.lh, fade(SAND, .8f), 1, 1, "A D  islands      W S  creatures      1 2 3  idle / attack / death      ESC  back"); u.pf = &g_pf;
    (void)dt;
}
// check the baked music: both loops decode, and the loop seam is smooth. Writes the 6 s around each seam
// (end of the loop running into its start) to test_results\seam_*.wav so it can be listened to.
static void musicPreview() {
    Audio* a = new Audio(); a->resetMusic();
    Stream* S[2] = { &a->trDeep, &a->trSun }; const char* N[2] = { "deep", "sunset" };
    for (int k = 0; k < 2; k++) { Stream& s = *S[k]; if (!s.ok()) { LOG("music %s: missing, the synth plays instead", N[k]); continue; }
        size_t fr = s.frames; double jump = 0, typ = 0;
        for (int c = 0; c < 2; c++) { jump += fabs((double)s.pcm[c] - s.pcm[(fr - 1) * 2 + c]); for (size_t i = 1; i < fr; i++) typ += fabs((double)s.pcm[i * 2 + c] - s.pcm[(i - 1) * 2 + c]); }
        LOG("music %s seam: jump %.0f vs typical step %.0f", N[k], jump / 2, typ / (2.0 * fr));
        u32 half = s.rate * 3; std::vector<short> pcm; for (u32 i = 0; i < half * 2; i++) { size_t j = (fr - half + i) % fr; pcm.push_back(s.pcm[j * 2]); pcm.push_back(s.pcm[j * 2 + 1]); }
        char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\seam_%s.wav", g_dir, N[k]); FILE* f = fopen(p, "wb");
        if (f) { u32 data = (u32)pcm.size() * 2; auto w32 = [&](u32 x) { fwrite(&x, 4, 1, f); }; auto w16 = [&](u16 x) { fwrite(&x, 2, 1, f); };
            fwrite("RIFF", 1, 4, f); w32(36 + data); fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(s.rate); w32(s.rate * 4); w16(4); w16(16); fwrite("data", 1, 4, f); w32(data); fwrite(pcm.data(), 2, pcm.size(), f); fclose(f); } }
    delete a;
}
// a pilot that looks ahead: it only knows what a player can see coming (warnings, things in the lane, shots on their way), picks
// where to be out of a grid, changes its mind 12 times a second and aims a bit sloppily. For testing that things can be dodged
static Input pilot(float t, int f, float& cx, float& cy) {
    static vec3 to = V(0, 0, 0); Input in = {}; const bool golem = G.gol.on && G.gol.phase == Game::GP_FIGHT;
    if (f % 5 == 0) {
        struct BH { float t, x, y, r; }; static std::vector<BH> bh; bh.clear();
        for (const Bullet& b : G.bu) if (b.fade == 0 && b.popT <= 0 && b.p.z < 0 && b.v.z > 1) { float tc = -b.p.z / b.v.z; if (tc < 1.2f) bh.push_back({ tc, b.p.x + b.v.x * tc, b.p.y + b.v.y * tc, b.r * .8f }); }
        vec3 want = V(0, golem ? .5f : 0, 0); float pull = .25f;
        for (const Haz& h : G.hz) { if (h.k == HZ_RINGS) { for (int r = 0; r < RING_N; r++) { vec3 c = ringAt(h, r); if (c.z < -2 && c.z > -70) { want = c; pull = 2.5f; break; } } } else if ((h.k == HZ_COIN || h.k == HZ_SHELL) && h.p.z < -1 && h.p.z > -60) { want = h.p; pull = 2; } }
        float best = 1e9f; vec3 bp = G.pp;
        for (int j = 0; j < 9; j++) for (int i = 0; i < 13; i++) {
            vec3 q = i == 12 && j == 8 ? G.pp : V(-PX + .3f + i * (2 * PX - .6f) / 12, PY0 + .2f + j * (PY1 - PY0 - .4f) / 8, 0), d = V(q.x - G.pp.x, q.y - G.pp.y, 0); float L = len(d), pen = .12f * L; vec3 dir = L > .01f ? d * (1 / L) : V(0, 0, 0);
            auto at = [&](float tau) { return G.pp + dir * tmin(L, tmax(0.0f, tau - .07f) * 12.5f); };
            for (float tau = 0; tau < 1.5f; tau += .04f) { vec3 p = at(tau); float w = 60 / (1 + tau * 2);
                for (const Game::Strike& s : G.stk) if (G.strikeTouch(s, p.x, p.y, tau, .25f)) pen += w;
                for (const Haz& h : G.hz) if (G.hazTouch(h, p.x, p.y, tau, .25f)) pen += w;
                for (const Pillar& s : G.pils) { float z = s.p.z + G.speed * G.flowK * tau; if (fabsf(z) < s.r + .6f && fabsf(p.x - s.p.x) < s.r + CRAB_HW + .2f) pen += w; } }
            for (const BH& b : bh) { vec3 p = at(b.t); float ex = (b.x - p.x) / (HIT_RX + b.r + .25f), ey = (b.y - p.y) / (HIT_RY + b.r + .25f); if (ex * ex + ey * ey < 1) pen += 70 / (1 + b.t * 1.5f); }
            float wx = q.x - want.x, wy = q.y - want.y; pen += pull * .3f * sqrtf(wx * wx + wy * wy); if (pen < best) { best = pen; bp = q; } }
        to = bp;
    }
    vec3 tg = V(0, 2, -40); float bd = 1e9f, sl = .5f; bool shootIt = false, zapIt = false;
    for (const Enemy& e : G.en) if (e.alive && !(e.state == ES_ENTER && e.t < e.enterDelay + .5f) && e.p.z < -3 && len(e.p - G.pp) < bd) { bd = len(e.p - G.pp); tg = e.p; shootIt = true; }
    for (const Haz& h : G.hz) { if (h.dead || h.p.z > -4) continue;
        if (h.k == HZ_VINES && h.p.z > -150) { tg = V(to.x, to.y, h.p.z); sl = .8f; shootIt = zapIt = true; break; }
        if (h.t > 1.2f && (h.k == HZ_COCO || h.k == HZ_CRYSTAL || h.k == HZ_BUG || h.k == HZ_THIEF)) { tg = h.p; shootIt = true; break; } if (h.k == HZ_TOTEM && h.t > 1.2f) { tg = h.p + V(h.a > 0 ? -1.5f : 1.5f, 1, 2.2f); shootIt = true; sl = .25f; break; } }
    if (golem) { shootIt = true; sl = .55f; tg = G.golDia(); float tt; if (G.golemRay(G.cam, norm(tg - G.cam), &tt) != 1) { bool other = false; static const float OF[8][2] = { { 1.6f, 0 }, { -1.6f, 0 }, { 0, 1.6f }, { 0, -1.6f }, { 1.2f, 1.2f }, { -1.2f, 1.2f }, { 1.2f, -1.2f }, { -1.2f, -1.2f } };   // peeping round the hand
            for (int k = 0; k < 8 && !other; k++) { vec3 q = G.golDia() + V(OF[k][0], OF[k][1], 0); if (G.golemRay(G.cam, norm(q - G.cam), &tt) == 1) { tg = q; other = true; } } if (!other) for (int k = 0; k < 3; k++) if (G.gol.head[k].dead <= 0) { tg = G.gol.head[k].p; other = true; break; } }
        else zapIt = G.zap > .3f; }
    static vec3 aimAt = V(0, 2, -40); aimAt = damp(aimAt, tg, 9, 1 / 60.0f);   // a hand takes a moment to get there
    in.aim = norm(aimAt + V(sinf(t * 6.1f) * 1.4f, cosf(t * 4.7f) * 1.2f, 0) * sl - G.cam); in.fire = shootIt; in.fire2 = zapIt;
    in.mx = clampf((to.x - G.pp.x) * 1.6f, -1, 1); in.my = clampf((to.y - G.pp.y) * 1.6f, -1, 1); float l = sqrtf(in.mx * in.mx + in.my * in.my); if (l > 1) { in.mx /= l; in.my /= l; }
    float sx = UI_W * .5f, sy = UI_H * .5f; project(G.cam + in.aim * 50, sx, sy); cx = sx; cy = sy; return in;
}
static void golemShots() {   // goochie: the fifteen things in the lane, one by one, then the MAGMA GOLEM, flown by the pilot
    float cx = UI_W * .5f, cy = UI_H * .5f; auto pic = [&](const char* n) { F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); shot(n); };
    static LevelDef L; static const int LK[HZ_N] = { 4, 1, 5, 6, 1, 2, 6, 4, 1, 2, 1, 4, 2, 7, 1 }; static const float AT[HZ_N] = { -19, -17, -27, -26, 3, -30, 3.4f, 3.2f, -17, 3, -17, 3.2f, -14, 2.4f, 1.9f };
    for (int k = 0; k < HZ_N; k++) { int hits = 0, came = 0, done = 0, bul = 0; bool shown = false;
        for (int run = 0; run < 4; run++) {
            L = LevelDef(); snprintf(L.name, sizeof L.name, "TEST %d", run); L.theme = (run == 0 ? LK[k] : (run & 1) ? 5 : LK[k]) + 1; L.length = 60; g_rng = 991 + run * 77 + k; LvEvent e = makeEvent(EV_ENEMY, .3f); e.a = E_MONKEY; e.b = 4; e.y = k == HZ_STAMPEDE ? 0.0f : 3.0f; e.c = F_LINE; if (k == HZ_COCO || k == HZ_CRYSTAL || k == HZ_STAMPEDE) L.ev.push_back(e); LvEvent s = makeEvent(EV_SPAWN, 1); s.a = k; L.ev.push_back(s); L.sort();
            startGame(); G.startScripted(&L); G.hazRng = 0x9E3779B9u * (run + 1) + k; G.bannerT = 0; int f = 0;
            for (; f < 60 * 22; f++) { float t = f / 60.0f; Input in = pilot(t, f, cx, cy); if (run == 0 && !shown && AT[k] > 0) in.fire = in.fire2 = false; G.hp = 3; G.alive = true; int hb = G.hazHits[k]; G.update(1 / 60.0f, in); if (G.hp < 3 && G.hazHits[k] == hb) bul++;
                if (run == 0 && !shown) for (const Haz& h : G.hz) if (h.k == k && (AT[k] < 0 ? h.p.z > AT[k] : h.t > AT[k])) { shown = true; R.sheet = 1; F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); Ui u = { &F.ui, (int)UI_W, (int)UI_H }; u.textf(UI_W * .5f, 14, WORLD_NAME_COL, 1, 1, "%s", HZ_NAME[k]); R.sheet = k == HZ_N - 1 ? 2 : 1; shot("0h_all_hazards"); break; }
                if (f > 120 && G.hz.empty()) break; }
            came += G.hazCount[k]; hits += G.hazHits[k]; done += G.hazDone[k]; }
        LOG("HAZ %s: came %d, hit the pilot %d, got %d, other hits %d%s%s", HZ_NAME[k], came, hits, done, bul, shown ? "" : "  <-- NO PICTURE", hits > 1 ? "  <-- UNFAIR?" : ""); }
    {   // the hands and heads close up: every finger there, thumbs on the right side
        L = LevelDef(); L.theme = 6; L.length = 60; startGame(); G.startScripted(&L); for (int i = 0; i < 90; i++) G.update(1 / 60.0f, demoInput(i / 60.0f)); G.bannerT = 0; G.comms.clear(); F.clear(); setupFrame(G.time); G.alive = false; G.pils.clear(); G.draw(F);
        auto hand = [&](float x, float y, float z, vec3 f, vec3 b, float curl, bool right) { Xf q; vec3 zz = norm(f), yy = norm(b - zz * dot(b, zz)); q.o = V(x, y, z); q.Z = zz; q.Y = yy; q.X = cross(yy, zz); gHand(F.dyn, F.glow, q, right ? -1.0f : 1.0f, curl, 1, 0, 0, G.cam); };
        hand(-9, 5.5f, -9, V(0, 1, 0), V(0, 0, -1), .06f, false); hand(-3, 5.5f, -9, V(0, 1, 0), V(0, 0, 1), .06f, false); hand(3, 5.5f, -9, V(0, 1, 0), V(0, 0, -1), .06f, true); hand(9, 5.5f, -9, V(0, 1, 0), V(0, 0, 1), .06f, true);
        hand(-8, -2.5f, -9, V(0, 0, 1), V(0, 1, 0), 1, false); hand(-2.5f, -2.5f, -9, V(1, .16f, .05f), V(0, .1f, 1), .1f, false); hand(8, -2.5f, -9, V(-.3f, 0, 1), V(0, 1, 0), 1, true); gHead(F.dyn, F.glow, V(4, -2, -9), 1.7f, .8f, 1, 0, .3f, 81, G.cam); shot("0g0_hands_close"); size_t v0 = F.dyn.size(); G.golReset(); G.spawnGolem(); G.gol.phase = Game::GP_FIGHT; G.drawGolem(F); LOG("golem: %zu of its own mesh verts, scene %zu", F.dyn.size() - v0, v0); }
    // the whole boss
    for (int run = 0; run < 5; run++) {
        L = LevelDef(); snprintf(L.name, sizeof L.name, "VOLCANO CORE"); L.theme = 6; L.length = 9; L.ev.clear(); L.ev.push_back(makeEvent(EV_GOLEM, 1)); L.ev.push_back(makeEvent(EV_END, 9)); g_rng = 4242 + run * 1313; startGame(); G.startScripted(&L); G.bannerT = 0; G.zap = 1;
        int f = 0, hits = 0, rockN = 0; float tRage = 0, tEnd = 0, open = 0, fight = 0; u32 seen = 0; size_t mv = 0, mb = 0; char nm[64]; auto once = [&](int b, bool c, const char* n) { if (run || !c || (seen >> b & 1)) return; seen |= 1u << b; pic(n); };
        for (; f < 60 * 240 && G.phase != PH_OUT && G.phase != PH_LOAD; f++) { Input in = pilot(f / 60.0f, f, cx, cy); if (!G.gol.on) in.fire = false; G.hp = 3; G.alive = true; int g0 = G.golHits; G.update(1 / 60.0f, in); if (G.hp < 3) { hits++; if (G.golHits > g0) { rockN++; for (const Game::Strike& s : G.stk) if (s.hit) LOG("GOLEM HIT run %d: kind %d, rage %d, cells %d, dt %.2f, pilot %.1f %.1f, pillar %.1f %.1f to %.1f %.1f, %d blows due, %zu shots", run, s.kind, (int)G.gol.rage, s.cells, G.time - s.tHit, G.pp.x, G.pp.y, s.a.x, s.a.y, s.b.x, s.b.y, (int)G.stk.size(), G.bu.size()); } } mb = tmax(mb, G.bu.size());
            const Game::Golem& e = G.gol; if (e.on && e.phase == Game::GP_FIGHT) { fight += 1 / 60.0f; float tt; if (G.golemRay(G.cam, norm(G.golDia() - G.cam), &tt) == 1) open += 1 / 60.0f; if (e.rage && !tRage) tRage = fight; if (!tEnd) tEnd = 0; } if (e.phase == Game::GP_DYING && !tEnd) tEnd = fight;
            if (run == 0) { once(0, e.phase == Game::GP_INTRO && e.t > 2.2f, "0g1_golem_rising"); once(1, e.phase == Game::GP_FIGHT && e.t > .6f, "0g2_golem");
                for (const Game::Strike& s : G.stk) { float d = G.time - s.tHit; int n = 0; for (int c = 0; c < 6; c++) n += s.cells >> c & 1; if (s.kind == Game::SK_PUNCH) { once(2, n == 1 && d > -.3f && d < -.1f, "0g3_punch_coming"); once(3, n == 1 && d > -.02f && d < .1f, "0g4_punch"); once(4, n == 2 && d > -.02f && d < .1f, "0g5_punch_two"); once(12, e.rage && d > -.12f && d < 0, "0gb_rage_fists"); }
                    once(5, s.kind == Game::SK_SLAM && d > -.05f && d < .1f, "0g6_slam"); once(6, s.kind == Game::SK_SWIPE && d > .0f && d < .1f, "0g7_swipe"); if (s.kind == Game::SK_PILLAR && d > -.33f && d < -.2f) { bool up = fabsf(s.b.x - s.a.x) < .1f, flat = s.a.y == s.b.y; once(up ? 9 : flat ? 7 : 8, true, up ? "0ga_pillar_up" : flat ? "0g8_pillar_flat" : "0g9_pillar_diag"); } }
                int mg = 0, vo = 0; for (const Bullet& b : G.bu) { if (b.magma && b.p.z > -16 && b.p.z < -4) mg++; if (!b.magma && b.p.z > -13) vo++; } once(10, mg >= 2, "0gc_magma"); once(11, vo > 45, "0gd_volley"); once(16, vo > 45 && e.vol > 1, "0gd_volley2"); once(17, vo > 45 && e.vol > 2, "0gd_volley3"); once(13, e.phase == Game::GP_DYING && e.t > 1.2f, "0ge_dying"); once(14, e.phase == Game::GP_FIGHT && !e.rage && e.t > 3.5f && e.exposed > .8f, "0gf_exposed"); mv = tmax(mv, F.dyn.size()); } }
        (void)nm; LOG("GOLEM run %d: %s in %.0f s of fighting (rage from %.0f s), diamond open %.0f%%, hits on the pilot %d (rock %d, shots %d), %d blows, %d magma balls, most shots %zu, %zu mesh verts, level over %d", run, tEnd > 0 ? "beaten" : "NOT BEATEN  <-- WRONG", tEnd, tRage, open / tmax(.1f, fight) * 100, hits, rockN, hits - rockN, G.golStrikes, G.golBalls, mb, mv, G.phase == PH_OUT); }
    startGame(); G.god = false;
    // the jungle's levels as they are, start to end
    { static LevelDef IL; const int ND[7] = { 4, 5, 6, 7, 8, 9, 32 }; for (int c = 0; c < 7; c++) { nodeLevel(g_ow.w, ND[c], IL); g_rng = 77 + c; startGame(); G.startScripted(&IL); int f = 0, hits = 0, pil = 0; char mix_[160] = {}; int cnt[HZ_N] = {}, hh[HZ_N] = {};
        for (; f < 60 * 260 && G.phase != PH_OUT && G.phase != PH_LOAD; f++) { Input in = pilot(f / 60.0f, f, cx, cy); G.hp = 3; G.alive = true; G.update(1 / 60.0f, in); if (G.hp < 3) hits++; for (int k = 0; k < HZ_N; k++) { cnt[k] = tmax(cnt[k], G.hazCount[k]); hh[k] = tmax(hh[k], G.hazHits[k]); } }
        pil = G.dodgeN; int tot = 0, th = 0; for (int k = 0; k < HZ_N; k++) if (cnt[k]) { tot += cnt[k]; th += hh[k]; size_t n = strlen(mix_); snprintf(mix_ + n, sizeof mix_ - n, " %s", HZ_NAME[k]); }
        LOG("LANE %s: %.0f s, %d things + %d to steer round, pilot hit %d (%d by the things), golem beaten %d:%s", IL.name, f / 60.0f, tot, pil, hits, th, (int)G.gol.dead, mix_); }
      startGame(); }
}
static void runShots() {
    LOG("hud font ok: %d", g_pf.ok ? 1 : 0); Game::autoGo = true;   // the self-test clicks through the results cards itself
    {   // obj\autotest saying "golem" runs just that part
        char pth[MAX_PATH], w[32] = {}; snprintf(pth, sizeof pth, "%sobj\\autotest", g_dir); if (FILE* q = fopen(pth, "r")) { if (!fgets(w, sizeof w, q)) w[0] = 0; fclose(q); }
        g_ow.w = defaultWorld(); g_ow.prog.cleared.assign(g_ow.w.nodes.size(), 0); golemShots(); toTitle(); g_rng = 0x1234567u; if (!strncmp(w, "golem", 5)) return; }
    musicPreview();
    toTitle(); for (int i = 0; i < 120; i++) { G.update(1 / 60.0f, demoInput(i / 60.0f)); } F.clear(); setupFrame(G.time); G.draw(F); titleScreen(1); shot("00_title");
    {   // goochie: the quick level select, with the jungle's temple picked
        toLevelSelect(); g_lsCol = 1; g_lsRow = 3; F.clear(); setupFrame(G.time); G.draw(F); levelSelectScreen(-1, -1, false); shot("00b_level_select");
        std::vector<LsCol> cols = lsColumns(); LOG("level select: %zu columns", cols.size()); toTitle(); }
    {   // the world map and the editor, on the map as it ships (nothing read from or written to the player's files)
        g_ow.w = defaultWorld(); g_ow.prog.cleared.assign(g_ow.w.nodes.size(), 0); g_ow.prog.cleared[1] = g_ow.prog.cleared[2] = 1; g_ow.at = 2; g_ow.place();
        auto mapShot = [&](const char* name, int hov, int frames = 90) { toMap(); for (int k = 0; k < frames; k++) g_ow.update(1 / 60.0f); F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); g_ow.draw(F, hov); Ui u = { &F.ui, (int)UI_W, (int)UI_H }; mapScreen(u, g_ow, hov); shot(name); };
        mapShot("0m1_map_sea", 3); LOG("map: %zu islands, %zu nodes, %zu paths, %zu mesh verts", g_ow.w.isl.size(), g_ow.w.nodes.size(), g_ow.w.paths.size(), F.dyn.size());
        { int farN = 31, at0 = g_ow.at; bool ok = g_ow.routeTo(farN); int steps = 0; for (; steps < 60 * 120 && g_ow.moving(); steps++) g_ow.update(1 / 60.0f);
          int open = 0; for (int k = 0; k < (int)g_ow.w.nodes.size(); k++) if (nodeState(g_ow.w, g_ow.prog, k) > 0) open++;
          LOG("map: open-all %d, %d/%zu nodes open, route %d -> %d %s, ended at %d (%s) after %.1f s", (int)g_openAll, open, g_ow.w.nodes.size(), at0, farN, ok ? "found" : "NOT FOUND", g_ow.at, g_ow.w.nodes[g_ow.at].name, steps / 60.0f);
          g_ow.at = at0; g_ow.place(); }
        g_ow.routeTo(4); for (int k = 0; k < 200 && g_ow.moving(); k++) g_ow.update(1 / 60.0f); LOG("map: walked to %d (%s)", g_ow.at, g_ow.w.nodes[g_ow.at].name);
        for (int k = 3; k <= 8; k++) g_ow.prog.cleared[k] = 1; g_ow.at = 7; g_ow.place(); mapShot("0m2_map_jungle", 9);
        for (int k = 9; k <= 13; k++) g_ow.prog.cleared[k] = 1; g_ow.at = 13; g_ow.place(); mapShot("0m3_map_desert", 14, 330);
        for (int k = 14; k <= 18; k++) g_ow.prog.cleared[k] = 1; g_ow.at = 18; g_ow.place(); mapShot("0m4_map_snow", 19);
        g_ow.at = 21; g_ow.place(); mapShot("0m5_map_city", 23);
        g_ow.at = 24; g_ow.place(); mapShot("0m5b_map_cloud", 27);
        {   // flying up to cloud island on the crab's new wings
            toMap(); g_ow.at = 23; g_ow.place(); for (int k = 0; k < 60; k++) g_ow.update(1 / 60.0f); bool ok = g_ow.routeTo(24); int f = 0;
            for (; f < 600 && g_ow.moving() && g_ow.trU < .55f; f++) g_ow.update(1 / 60.0f);
            F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); g_ow.draw(F, 24); { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; mapScreen(u, g_ow, 24); } shot("0m5e_map_flying");
            LOG("map: flight to cloud island %s, flying %d, along %.2f, wings %.2f", ok ? "started" : "NOT started", (int)g_ow.flying(), g_ow.trU, g_ow.wingK);
            for (; f < 1200 && g_ow.moving(); f++) g_ow.update(1 / 60.0f); for (int k = 0; k < 60; k++) g_ow.update(1 / 60.0f);
            LOG("map: landed at %d (%s), wings %.2f", g_ow.at, g_ow.w.nodes[g_ow.at].name, g_ow.wingK); }
        {   // flying on up from cloud island into space: the sky goes from white cloud to stars on the way
            int ca = -1, cb = -1; for (const WPath& p : g_ow.w.paths) { auto bio = [&](int n) { int i = islandAt(g_ow.w, g_ow.w.nodes[n].x, g_ow.w.nodes[n].z); return i >= 0 ? g_ow.w.isl[i].biome : -1; };
                if (bio(p.a) == B_CLOUD && bio(p.b) == B_SPACE) { ca = p.a; cb = p.b; } else if (bio(p.b) == B_CLOUD && bio(p.a) == B_SPACE) { ca = p.b; cb = p.a; } }
            if (ca >= 0) { toMap(); g_ow.at = ca; g_ow.place(); for (int k = 0; k < 60; k++) g_ow.update(1 / 60.0f); bool ok = g_ow.routeTo(cb); int f = 0;
                for (; f < 900 && g_ow.moving() && g_ow.trU < .5f; f++) g_ow.update(1 / 60.0f);
                F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); g_ow.draw(F, cb); { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; mapScreen(u, g_ow, cb); } shot("0m5f_map_to_space");
                LOG("map: flight %d -> %d to space %s, flying %d, along %.2f", ca, cb, ok ? "started" : "NOT started", (int)g_ow.flying(), g_ow.trU);
                for (; f < 1800 && g_ow.moving(); f++) g_ow.update(1 / 60.0f); LOG("map: landed at %d (%s)", g_ow.at, g_ow.w.nodes[g_ow.at].name); }
            else LOG("map: no path from cloud island to space island"); }
        g_ow.at = 28; g_ow.place(); mapShot("0m5c_map_space", 31);
        g_ow.at = 7; g_ow.place(); mapShot("0m5d_map_volcano", 32);
        {   // a cloud up close: the camera aimed so the nearest one sits mid-screen
            g_ow.at = 4; g_ow.place(); toMap(); for (int k = 0; k < 30; k++) g_ow.update(1 / 60.0f);
            int best = 0; float bd = 1e9f; for (int k = 0; k < CLOUDS; k++) { vec3 c = cloudPos(k, g_ow.t); float d = fabsf(c.x - 110) + fabsf(c.z); if (d < bd) { bd = d; best = k; } }
            vec3 c = cloudPos(best, g_ow.t); g_ow.cam.focus = V(c.x, 0, c.z - c.y / tanf(g_ow.cam.pitch) + 14);
            F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); MapDraw md; md.prog = &g_ow.prog; drawWorld(F, g_ow.w, g_ow.cam, g_ow.t, md); shot("0m6_map_clouds"); }
        {   // the peephole: wait for a cloud to drift right over the crab, then look
            g_ow.at = 2; g_ow.place(); toMap(); for (int k = 0; k < 120; k++) g_ow.update(1 / 60.0f);
            float h = surfH(g_ow.w, g_ow.crab.x, g_ow.crab.z, 0); float csx, csy; project(g_ow.cam.W(V(g_ow.crab.x, h + 2, g_ow.crab.z)), csx, csy);
            float best = 1e9f, bt = 0; for (float tt = 0; tt < 450; tt += .25f) for (int k = 0; k < CLOUDS; k++) { float sx, sy; if (!project(g_ow.cam.W(cloudPos(k, tt)), sx, sy)) continue; float dd = fabsf(sx - csx) + fabsf(sy - csy); if (dd < best) { best = dd; bt = tt; } }
            g_ow.t = bt; F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); g_ow.draw(F, -1); shot("0m8_map_peephole"); LOG("map: peephole shot at t %.1f, cloud %.0f px off the crab", bt, best); }
        for (const WIsland& I : g_ow.w.isl) if (I.biome == B_JUNGLE) {   // the tiki totem up close
            MapCam c = g_ow.cam; vec3 p = islSpot(I, TIKI_DEG, TIKI_U); c.focus = V(p.x, p.y + 6, p.z); c.dist = 30; c.pitch = .55f;
            F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); MapDraw md; md.prog = &g_ow.prog; drawWorld(F, g_ow.w, c, g_ow.t, md); shot("0m7_map_tiki"); break; }
        g_ow.at = 4; g_ow.place();
        // the editor: a placeholder jungle level with a keyframe picked, then the map tab
        g_edOpened = false; toEditor(OR_MAP); g_ed.openNode(4); for (size_t i = 0; i < g_ed.lv.ev.size(); i++) if (g_ed.lv.ev[i].type == EV_ENEMY && g_ed.lv.ev[i].t > 10) { g_ed.sel = (int)i; g_ed.playhead = g_ed.lv.ev[i].t - .5f; break; }
        for (int k = 0; k < 60; k++) G.update(1 / 60.0f, demoInput(k / 60.0f));
        F.clear(); setupFrame(G.time); G.draw(F); { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; g_ed.frame(F, u, 1 / 60.0f, UI_W * .5f, UI_H * .3f); } shot("0e1_editor_level");
        LOG("editor: %s, %zu keyframes, %.0f s, %d jellies", g_ed.lv.name, g_ed.lv.ev.size(), g_ed.lv.length, g_ed.lv.jellyCount());
        for (size_t i = 0; i < g_ed.lv.ev.size(); i++) if (g_ed.lv.ev[i].type == EV_PILLARS || g_ed.lv.ev[i].type == EV_JELLY) { g_ed.sel = (int)i; g_ed.playhead = g_ed.lv.ev[i].t; if (g_ed.lv.ev[i].type == EV_JELLY && g_ed.lv.ev[i].a == 2) break; }
        F.clear(); setupFrame(G.time); G.draw(F); { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; g_ed.frame(F, u, 1 / 60.0f, UI_W * .5f, UI_H * .3f); } shot("0e2_editor_jelly");
        g_ed.tab = 1; g_ed.mSel = 7; g_ed.mc.focus = V(130, 0, -10);
        F.clear(); setupFrame(G.time); { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; g_ed.frame(F, u, 1 / 60.0f, UI_W * .5f, UI_H * .5f); } shot("0e3_editor_map");
        {   // the palm tool: a palm picked, turned a quarter round from how it was
            int pk = -1; float bd = 1e9f; for (size_t i = 0; i < g_ed.w->palms.size(); i++) { float d = fabsf(g_ed.w->palms[i].x - 112) + fabsf(g_ed.w->palms[i].z + 2); if (d < bd) { bd = d; pk = (int)i; } }
            g_ed.mSel = -1; g_ed.tool = 3; g_ed.mPalm = pk; g_ed.mc.focus = V(118, 0, -6); g_ed.mc.dist = 70;
            F.clear(); setupFrame(G.time); { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; g_ed.frame(F, u, 1 / 60.0f, UI_W * .5f, UI_H * .5f); } shot("0e4_editor_palms");
            LOG("editor: %zu palms on the map, palm %d picked", g_ed.w->palms.size(), pk);
            g_ed.tool = 0; g_ed.mPalm = -1; g_ed.mc.dist = 110; }
        g_ed.tab = 0;
        // fly the placeholder level the bot's way, as if from the map, to its end
        playNode(4); LOG("script run: %s, %zu keyframes, %d jellies, level %d", g_playLevel.name, g_playLevel.ev.size(), G.pickTotal, G.level);
        { float cx = 0, cy = 0; int f = 0; G.god = true; bool shotA = false;
          for (; f < 60 * 140 && !G.mapDone; f++) { G.update(1 / 60.0f, botInput(f / 60.0f, cx, cy)); if (!shotA && G.scriptT > 24) { shotA = true; F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); shot("0s1_script_play"); } if (G.phase == PH_LOAD) G.boxGo = true; }
          LOG("script run: %s after %.0f s (script %.0f s, next %zu/%zu), jellies %d/%d, kills %d, phase %d", G.mapDone ? "finished" : "NOT finished", f / 60.0f, G.scriptT, G.scriptNext, g_playLevel.ev.size(), G.pickGot, G.pickTotal, G.kills, G.phase);
          G.god = false; }
        g_origin = OR_TITLE; g_edOpened = false; toTitle();
    }
    {   // the title's test tiles: the pillars straight away, and the transition from Big Puffdar popping
        startGame(); G.testJump(1); for (int k = 0; k < 90; k++) G.update(1 / 60.0f, demoInput(k / 60.0f));
        F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot("00t_test_pillars");
        LOG("test tile 2: level %d, phase %d, %d rows", G.level, G.phase, (int)G.rows.size());
        startGame(); G.testJump(2); LOG("test tile 3: phase %d (1 = fading out), banner %s, jellies %d/%d, treasure %d, medal %s", G.phase, G.banner, G.resGot, G.resTotal, G.resCoins, MEDAL_NAME[G.resMedal]);
        for (int k = 0; k < 20; k++) G.update(1 / 60.0f, demoInput(k / 60.0f)); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot("00u_test_pop");
        Game::autoGo = false; for (int k = 0; k < 60 * 9; k++) G.update(1 / 60.0f, demoInput(k / 60.0f)); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot("00v_test_box"); Game::autoGo = true;
        LOG("  4 s on: phase %d, level %d", G.phase, G.level);
        startGame(); G.testJump(0); G.invuln = 0; for (int k = 0; k < 60; k++) G.update(1 / 60.0f, demoInput(k / 60.0f));
        G.hp = 1; for (int k = 0; k < 14; k++) G.update(1 / 60.0f, demoInput(1 + k / 60.0f)); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot("00w_legs_falling");
        LOG("legs: hp %d, mask %02x, %d falling", G.hp, G.legMask, (int)G.lostLegs.size());
        for (int k = 0; k < 120; k++) G.update(1 / 60.0f, demoInput(2 + k / 60.0f)); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot("00x_legs_three_left");
        {   // each island's creatures lined up (goochie's lists)
            static const char* NM[7] = { "0f1_foes_sea", "0f2_foes_jungle", "0f3_foes_desert", "0f4_foes_ice", "0f5_foes_city", "0f6_foes_cloud", "0f7_foes_space" };
            for (int b = 0; b < 7; b++) { startGame(); G.testJump(0); G.god = true; G.en.clear(); G.gr.clear(); G.bu.clear(); G.nextHeavy = 1e9f;
                const int nf = BIOME_FOE_N[b]; for (int k = 0; k < nf; k++) G.addGroup(BIOME_FOES[b][k], 1, F_LINE, EN_FAR, V(-11.0f + k * 22.0f / (nf - 1), k & 1 ? 3.5f : .5f, -24), 99, false);
                for (int k = 0; k < 60 * 4; k++) { G.spawnT = 99; G.update(1 / 60.0f, demoInput(k / 60.0f)); }
                G.bu.clear(); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot(NM[b]);
                int alive = 0; for (const Enemy& e : G.en) if (e.alive) alive++; std::string nm; for (int k = 0; k < nf; k++) { if (k) nm += ", "; nm += ETI[BIOME_FOES[b][k]].name; } LOG("foes %d: %d of %d up (%s)", b, alive, nf, nm.c_str()); }
            G.god = false; }
        {   // goochie: the new bullet shapes, one creature each, firing in a real level (it's made tough so it stays up)
            struct PS { int type; float at; const char* name; };
            static const PS P[] = { { E_SNAPPER, 1.6f, "0p1_pattern_flower" }, { E_URCHIN, 1.5f, "0p2_pattern_star" }, { E_TOUCAN, 1.3f, "0p3_pattern_blade" }, { E_TOAD, 1.9f, "0p4_pattern_surge" },
                                    { E_SPIDER, 1.8f, "0p5_pattern_orbit" }, { E_DRONE, 2.2f, "0p6_pattern_cross" }, { E_UFO, 2.2f, "0p7_pattern_twin" }, { E_EEL, 1.6f, "0p8_pattern_helix" } };
            auto calm = [](float t) { Input in = demoInput(t); in.fire = false; in.roll = false; return in; };
            for (const PS& s : P) { startGame(); G.testJump(0); G.god = true; G.en.clear(); G.gr.clear(); G.bu.clear(); G.nextHeavy = 1e9f;
                G.addGroup(s.type, 1, F_LINE, EN_FAR, V(0, 2, -30), 99, false);
                for (int k = 0; k < 60 * 2; k++) { G.spawnT = 99; for (Enemy& e : G.en) { e.hp = 9999; e.fireCd = 1; e.patT = 0; } G.update(1 / 60.0f, calm(k / 60.0f)); }
                for (Enemy& e : G.en) { e.fireCd = 0; e.patT = 0; e.burstCd = 0; }
                int fr = (int)(s.at * 60); for (int k = 0; k < fr; k++) { G.spawnT = 99; for (Enemy& e : G.en) e.hp = 9999; G.update(1 / 60.0f, calm(2 + k / 60.0f)); }
                F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot(s.name); LOG("pattern %s: %s, %zu shots up", s.name, ETI[s.type].name, G.bu.size()); }
            G.god = false; }
        {   // goochie: six concepts for what the jungle island's levels could look like, each with some of its creatures
            static const int LT[7][3] = { { E_TOUCAN, E_FROG, E_MONKEY }, { E_WASP, E_SNAPPER, E_MONKEY }, { E_TOUCAN, E_WASP, E_TOUCAN },
                                          { E_MONKEY, E_BEETLE, E_TOAD }, { E_BEETLE, E_WASP, E_TOAD }, { E_FROG, E_SNAPPER, E_TOAD }, { E_TOUCAN, E_WASP, E_MONKEY } };
            for (int c = 1; c <= 7; c++) { startGame(); G.testJump(0); G.god = true; G.en.clear(); G.gr.clear(); G.bu.clear(); G.nextHeavy = 1e9f; G.look = c;
                for (int k = 0; k < 3; k++) G.addGroup(LT[c - 1][k], k == 1 ? 3 : 2, F_LINE, EN_FAR, V(-9.0f + k * 9, k == 1 ? 3.0f : .5f, -26.0f - k * 4), 99, false);
                for (int k = 0; k < 60 * 3; k++) { G.spawnT = 99; G.update(1 / 60.0f, demoInput(k / 60.0f)); }
                G.uw = 0; G.dark = 0; G.picks.clear(); G.chests.clear(); G.bu.clear(); G.pa.clear(); G.bannerT = 0;
                F.clear(); setupFrame(G.time); jungleLookSky(F, c); G.draw(F); hud(320, 180);
                { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; const float lh = (float)g_pf.lh;
                  u.textf(UI_W * .5f, 150, ORANGE, 2, 1, "%s", JUNGLE_LOOK_NAME[c]); u.textf(UI_W * .5f, 150 + lh * 2 + 4, WHITE, 1, 1, "%s", JUNGLE_LOOK_SUB[c]); }
                char nm[64]; snprintf(nm, sizeof nm, "0j%d_jungle_%s", c, JUNGLE_LOOK_SLUG[c]); shot(nm);
                LOG("jungle concept %d (%s): %zu mesh verts, %zu glow verts", c, JUNGLE_LOOK_NAME[c], F.dyn.size(), F.glow.size()); }
            G.look = 0; G.god = false; }
        {   // goochie: the jungle looks as real levels: a placeholder level per look, played a few seconds in
            static LevelDef JL[6];
            for (int c = 0; c < 6; c++) { if (c != 0 && c != 3 && c != 4) continue;
                JL[c] = starterLevel(JUNGLE_LOOK_NAME[c + 1], 2 + c, 77 + c, false, B_JUNGLE); startGame(); G.god = true; G.startScripted(&JL[c]);
                for (int k = 0; k < 60 * 9; k++) G.update(1 / 60.0f, demoInput(k / 60.0f));
                F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180);
                char nm[64]; snprintf(nm, sizeof nm, "0k%d_jungle_level_%s", c + 1, JUNGLE_LOOK_SLUG[c + 1]); shot(nm);
                LOG("jungle level %s: look %d, uw %.2f, %zu enemies", JL[c].name, G.look, G.uw, G.en.size()); }
            startGame(); G.god = false; }
        {   // goochie: the monkeys on their lianas: sweeping in, swinging, one shot off its liana and one letting go to dive
            for (int c = 0; c < 4; c++) { startGame(); G.testJump(0); G.god = true; G.en.clear(); G.gr.clear(); G.bu.clear(); G.nextHeavy = 1e9f; G.look = 2;
                G.addGroup(E_MONKEY, 4, F_ARC, EN_TOP, V(0, 1, -24), c == 3 ? .3f : 99, false); const float AT[4] = { 1.25f, 4.2f, 5.0f, 4.6f };
                for (int k = 0; k < (int)(AT[c] * 60); k++) { G.spawnT = 99; if (c == 2 && k == 280) G.killEnemy(1, true); G.update(1 / 60.0f, demoInput(k / 60.0f)); }
                G.uw = 0; G.dark = 0; G.picks.clear(); G.chests.clear(); if (c < 2) G.bu.clear(); G.bannerT = 0; F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180);
                R.stackHold = !(c & 1); shot(c < 2 ? "0m1_monkeys_swing" : "0m2_monkeys_letgo"); LOG("monkeys %d: %zu loose lianas, state %d", c, G.loose.size(), G.en.empty() ? -1 : G.en[0].state); }
            startGame(); G.look = 0; G.god = false; }
        {   // goochie: every level's sky under the next one, to see that no two look alike
            static const char* SN[7] = { "PALM BEACH", "MANGO FALLS", "VINE CANOPY", "MONKEY TEMPLE", "VOLCANO CORE", "HIDDEN GROTTO", "CANOPY KING" };
            for (int c = 1; c <= 7; c++) { startGame(); G.testJump(0); G.god = true; G.nextHeavy = 1e9f; G.look = c; for (int k = 0; k < 90; k++) { G.spawnT = 99; G.update(1 / 60.0f, demoInput(k / 60.0f)); }
                G.en.clear(); G.bu.clear(); G.pa.clear(); G.uw = 0; G.dark = 0; F.clear(); setupFrame(G.time); jungleLookSky(F, c); G.draw(F);
                Ui u = { &F.ui, (int)UI_W, (int)UI_H }; u.textf(16, 14, WORLD_NAME_COL, 1, 0, "%s", SN[c - 1]); R.sheet = c == 7 ? 2 : 1; shot("0s_all_skies"); }
            startGame(); G.look = 0; G.god = false; }
        {   // goochie: every level on the volcano island, loaded just as the map loads it, two to a picture
            static LevelDef IL; const int ND[7] = { 4, 5, 6, 7, 8, 9, 32 }; const char* PN[7] = { 0, "0v1_island_beach_canopy", 0, "0v2_island_falls_temple", 0, "0v3_island_grotto_king", "0v4_island_volcano_core" };
            for (int c = 0; c < 7; c++) { const WNode& n = g_ow.w.nodes[ND[c]];
                nodeLevel(g_ow.w, ND[c], IL); startGame(); G.god = true; G.startScripted(&IL);
                for (int k = 0; k < 60 * 14; k++) { G.update(1 / 60.0f, demoInput(k / 60.0f)); if (k > 60 * 10 && G.comms.empty() && G.en.size() >= 3) break; }
                F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180);
                Ui u = { &F.ui, (int)UI_W, (int)UI_H }; u.textf(UI_W * .5f, 14, WORLD_NAME_COL, 1, 1, "%s", n.name);
                R.stackHold = PN[c] == 0; shot(PN[c] ? PN[c] : "held");
                LOG("island level %s: look %d, %zu enemies at %.1f s", n.name, G.look, G.en.size(), G.time); }
            startGame(); G.god = false; }
        {   // goochie: things to dodge on the jungle's ground levels: both kinds of each close up, then every level flown by the bot, not cheating
            static LevelDef IL; const int ND[7] = { 4, 5, 6, 7, 8, 9, 32 }; float cx = 0, cy = 0;
            for (int c = 0; c < 7; c++) { nodeLevel(g_ow.w, ND[c], IL); startGame(); G.god = true; G.startScripted(&IL); const int lk = G.look;
                if (jungleGround(lk)) { for (int k = 0; k < 90; k++) G.update(1 / 60.0f, demoInput(k / 60.0f)); G.en.clear(); G.bu.clear(); G.pa.clear(); G.pils.clear(); G.bannerT = 0; G.comms.clear(); G.dodgeRng = 77 + c;
                    int have[2] = { 0, 0 }; for (int i = 0; i < 60 && G.pils.size() < 3; i++) { u32 was = G.dodgeRng; G.addDodge(G.pils.empty() ? 1 : G.pils.size() == 1 ? 3 : 0, 0); int kd = (int)(hashf(G.pils.back().seed, 2, 5) * 2) & 1; if (G.pils.size() < 3 && have[kd]) { G.pils.pop_back(); rnd32(G.dodgeRng); (void)was; continue; } have[kd]++; }
                    for (size_t i = 0; i < G.pils.size(); i++) G.pils[i].p.z = i == 0 ? -19.0f : i == 1 ? -24.0f : -90.0f;
                    if (lk == 1) for (int i = 0; i < 4000; i++) { bool wet = false; for (const Pillar& q : G.pils) if (lagoonWet(q.p.x, q.p.z - G.scroll, 2.4f)) wet = true; if (!wet) break; G.scroll += 1; }   // set down on dry sand, as in the game
                    F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); char nm[64]; snprintf(nm, sizeof nm, "0z%d_dodge_%s", lk, JUNGLE_LOOK_SLUG[lk]); shot(nm); }
                startGame(); G.god = true; G.startScripted(&IL); int hits = 0, tight = 0, wetN = 0; size_t most = 0; bool pic = !jungleGround(lk); std::vector<u32> seen; G.god = false; G.invuln = 0;
                for (int f = 0; f < 60 * 100 && G.phase != PH_OUT && G.phase != PH_LOAD; f++) { Input in = botInput(f / 60.0f, cx, cy); G.hp = 3; G.alive = true; G.update(1 / 60.0f, in); most = tmax(most, G.pils.size());
                    for (const Pillar& q : G.pils) { if (q.hit) { bool old = false; for (u32 s : seen) if (s == q.seed) old = true; if (!old) { seen.push_back(q.seed); hits++; } } }
                    for (const Pillar& q : G.pils) { int row = 0; for (const Pillar& p : G.pils) if (fabsf(p.p.z - q.p.z) < 12) row++; if (row > 2) tight++; if (lk == 1 && fabsf(q.p.z) < .4f && lagoonWet(q.p.x, q.p.z - G.scroll, 1.8f)) { wetN += jungleDodgeKind(q.seed); /* only palms mind; a sea stack may */ LOG("DODGE wet: %s at x %.1f, map z %.1f", jungleDodgeKind(q.seed) ? "palms" : "sea stack", q.p.x, q.p.z - G.scroll); } }
                    if (!pic && !G.pils.empty() && G.scriptT > 25 && !G.en.empty() && G.pils[0].p.z > -48 && G.pils[0].p.z < -30) { pic = true; F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); char nm[64]; snprintf(nm, sizeof nm, "0z%d_dodge_%s_play", lk, JUNGLE_LOOK_SLUG[lk]); shot(nm); } }
                LOG("DODGE %s: look %d, %d to dodge, bot hit %d, rows over two %d, in water %d, %zu at once, %.0f s%s", IL.name, lk, G.dodgeN, hits, tight, wetN, most, G.scriptT, tight || wetN || jungleGround(lk) != (G.dodgeN > 0) ? "  <-- WRONG" : ""); }
            startGame(); G.god = false; }
        {   // goochie: every level on the desert, snow, city, cloud and space islands, loaded as the map loads it, two to a picture
            static LevelDef IL; int held = 0, last = 31;
            for (int c = 10; c <= last; c++) { const WNode& n = g_ow.w.nodes[c];
                nodeLevel(g_ow.w, c, IL); startGame(); G.god = true; G.startScripted(&IL); G.testProg = .6f;
                for (int k = 0; k < 60 * 14; k++) { G.update(1 / 60.0f, demoInput(k / 60.0f)); if (k > 60 * 10 && G.comms.empty() && G.en.size() >= 3) break; }
                G.bu.clear(); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180);
                Ui u = { &F.ui, (int)UI_W, (int)UI_H }; u.textf(UI_W * .5f, 14, WORLD_NAME_COL, 1, 1, "%s", n.name);
                char nm[64]; snprintf(nm, sizeof nm, "0w%02d_islands", (c - 10) / 2 + 1); R.stackHold = !(held++ & 1) && c != last; shot(nm);
                LOG("ISLES %s: look %d, %zu enemies at %.1f s, %zu mesh verts, %zu glow verts", n.name, G.look, G.en.size(), G.time, F.dyn.size(), F.glow.size()); }
            for (int c = 0; c < 4; c++) {   // goochie: Thunderhead's cloud towers, at four places along it
                nodeLevel(g_ow.w, 26, IL); startGame(); G.god = true; G.startScripted(&IL); G.testProg = c / 3.0f; for (int k = 0; k < 60 * (4 + c * 6); k++) G.update(1 / 60.0f, demoInput(k / 60.0f));
                G.en.clear(); G.bu.clear(); G.pa.clear(); F.clear(); setupFrame(G.time); G.draw(F); R.stackHold = !(c & 1); shot(c < 2 ? "0y1_thunder_towers" : "0y2_thunder_towers"); LOG("ISLES towers %d: %zu mesh verts", c, F.dyn.size()); }
            for (int c = 0; c < 2; c++) {   // goochie: Storm Castle's arches, coming up and close by
                nodeLevel(g_ow.w, 27, IL); startGame(); G.god = true; G.startScripted(&IL); G.testProg = .5f; const float want = c ? -30.0f : -58.0f;
                for (int k = 0; k < 60 * 40; k++) { G.update(1 / 60.0f, demoInput(k / 60.0f)); float d = fmodf(G.scroll - want, 124); if (k > 200 && (d < 1.5f || d > 122.5f)) break; }
                G.en.clear(); G.bu.clear(); G.pa.clear(); F.clear(); setupFrame(G.time); G.draw(F); R.stackHold = c == 0; shot("0y3_castle_arches"); }
            // each island's sky and landmark, level under level, at the start and the end of each
            static const int FIRST[5] = { 0, 5, 10, 14, 18 }, CNT[5] = { 5, 5, 4, 4, 4 }; static const char* SN[5] = { "0x1_sky_desert", "0x2_sky_snow", "0x3_sky_city", "0x4_sky_cloud", "0x5_sky_space" };
            for (int b = 0; b < 5; b++) for (int j = 0; j < CNT[b] * 2; j++) { startGame(); G.testJump(0); G.god = true; G.nextHeavy = 1e9f; G.look = ISL_LOOK0 + FIRST[b] + j / 2; G.testProg = j & 1 ? 1.0f : 0.0f;
                for (int k = 0; k < 60; k++) { G.spawnT = 99; G.update(1 / 60.0f, demoInput(k / 60.0f)); }
                G.en.clear(); G.bu.clear(); G.pa.clear(); G.uw = 0; G.dark = 0; F.clear(); setupFrame(G.time); G.draw(F);
                Ui u = { &F.ui, (int)UI_W, (int)UI_H }; u.textf(16, 14, WORLD_NAME_COL, 1, 0, "%s", ISL[FIRST[b] + j / 2].theme); R.sheet = j == CNT[b] * 2 - 1 ? 2 : 1; shot(SN[b]); }
            startGame(); G.testProg = -1; G.look = 0; G.god = false; }
        {   // the bestiary: a creature idling, attacking and dying, on a few pages
            struct BS { int page, sel, mode; float at; const char* name; };
            static const BS S[] = { { 1, 1, 0, 1.0f, "0b1_bestiary_idle" }, { 1, 1, 1, 1.6f, "0b2_bestiary_attack" }, { 1, 1, 2, .55f, "0b3_bestiary_death" },
                                    { 6, 3, 1, 1.5f, "0b4_bestiary_ufo" }, { 2, 5, 1, 1.5f, "0b5_bestiary_wall" }, { 7, 0, 1, 1.4f, "0b6_bestiary_boss" }, { 5, 1, 0, 2.2f, "0b7_bestiary_flymonkey" }, { 5, 1, 1, 1.3f, "0b8_bestiary_flymonkey_attack" } };
            for (const BS& s : S) { g_state = ST_BEST; g_best.page = s.page; g_best.sel = s.sel; g_best.mode = s.mode; bestReset(); int L[16]; int n = bestList(s.page, L);
                int f = (int)(s.at * 60); for (int k = 0; k < f; k++) { F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); bestiary3D(L[s.sel], 1 / 60.0f); }
                F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); bestiaryScreen(-1, -1, false, 0); bestiary3D(L[s.sel], 1 / 60.0f); shot(s.name);
                LOG("bestiary %s: page %s, %d creatures, %s, %zu shots, %zu bits", s.name, bestPageName(s.page), n, ETI[L[s.sel]].name, g_best.shots.size(), g_best.parts.size()); }
            int total = 0; for (int p = 0; p < BEST_PAGES; p++) { int L[16]; total += bestList(p, L); } LOG("bestiary: %d pages, %d creatures", BEST_PAGES, total);
            g_state = ST_TITLE; }
        {   // a platinum run with lots of jellies: the count speeds up, the trophy pops, and the box waits for all of it
            Game::autoGo = false; startGame(); G.testJump(0); G.pickTotal = 220; G.pickGot = 220; G.endLevel();
            int f = 0; for (; f < 60 * 30 && G.phase != PH_LOAD; f++) G.update(1 / 60.0f, demoInput(f / 60.0f));
            float mAt = G.medalAt(), bl = G.boxLen(); LOG("platinum test: medal %s at %.2f s, box %.2f s, bonus %lld", MEDAL_NAME[G.resMedal], mAt, bl, G.resBonus);
            const float T[4] = { 1.9f, 3.2f, mAt + .25f, mAt + 1.6f }; const char* N[4] = { "00y_count_mid", "00y_count_late", "00z_platinum_pop", "00z_platinum_after" };
            for (int s = 0; s < 4; s++) { while (G.phase == PH_LOAD && G.phT < T[s]) G.update(1 / 60.0f, demoInput(f++ / 60.0f));
                LOG("  t %.2f: shown %d/%d", G.phT, G.resShown, G.resGot); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot(N[s]); }
            {   // the gold trophy (gold matcap), at a few turns of its spin
                int keep = G.resMedal; G.resMedal = 3; float c0 = g_clock;
                for (int k = 0; k < 3; k++) { g_clock = c0 + k * .45f; F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); char nm[32]; snprintf(nm, sizeof nm, "00z_gold_trophy_%d", k + 1); shot(nm); }
                g_clock = c0; G.resMedal = keep; }
            float waitTo = G.readyAt() + 4;   // nobody presses: the card has to stay up
            while (G.phase == PH_LOAD && G.phT < waitTo) G.update(1 / 60.0f, demoInput(f++ / 60.0f));
            LOG("  waiting: phase %d at %.2f s (still in the box: %d)", G.phase, G.phT, G.phase == PH_LOAD ? 1 : 0); F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot("00z_waiting_for_press");
            G.boxGo = true; Game::autoGo = true;
            {   // goochie: clicked away, the crab charges up in a rainbow outline, then shoots off to the horizon
                const float LT[4] = { .25f, 1.0f, Game::LAUNCH_CHARGE + .15f, Game::LAUNCH_CHARGE + .5f }; const char* LN[4] = { "00z_launch_a", "00z_launch_b_charge", "00z_launch_c_go", "00z_launch_d_away" };
                G.update(1 / 60.0f, demoInput(f++ / 60.0f)); float g0 = G.goAt;
                for (int s = 0; s < 4; s++) { while (G.phase == PH_LOAD && G.phT < g0 + LT[s]) G.update(1 / 60.0f, demoInput(f++ / 60.0f));
                    F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); shot(LN[s]); }
            }
            while (G.phase == PH_LOAD) G.update(1 / 60.0f, demoInput(f++ / 60.0f)); LOG("  box left at %.2f s total", f / 60.0f);
        }
        // goochie: a video of the scoreboard transition, made only when a video.req file sits next to the exe (it's removed
        // afterwards): a moment of play, the level ending, the box counting up, the medal, a click, the launch away, the next level
        { char req[MAX_PATH]; snprintf(req, sizeof req, "%svideo.req", g_dir);
          if (GetFileAttributesA(req) != INVALID_FILE_ATTRIBUTES) {
            GifClip clip; std::vector<unsigned short> fb; int fr = 0;
            // every third 60 Hz step: 20 fps, a third the size (fits Discord's 8 MB). g_clock is stepped here too: the UI's
            // animations (hops, rainbows, the zigzag crawl, the trophy spin) run on it and it doesn't tick in --shots
            auto grabNow = [&]() { R.grab = &fb; R.draw(F); R.grab = nullptr; clip.w = R.grabW; clip.h = R.grabH; clip.add(fb, 5); };
            auto rec = [&]() { g_clock += 1 / 60.0f; if (fr++ % 3) return; F.clear(); setupFrame(G.time); G.draw(F); hud(320, 180); grabNow(); };
            auto save = [&](const char* name) { char out[MAX_PATH]; snprintf(out, sizeof out, "%stest_results\\%s.gif", g_dir, name); long sz = clip.write(out);
                LOG("video: %zu frames %dx%d, %.1f s, %.2f MB -> %s", clip.frames.size(), clip.w, clip.h, clip.frames.size() / 20.0f, sz / 1048576.0, out); clip = GifClip(); fr = 0; };
            {   // clip 1: the level select (walk to a node, its box pops up), then a fight with the laser and the zap
                for (int k = 3; k <= 8; k++) g_ow.prog.cleared[k] = 1; g_ow.at = 7; g_ow.place(); toMap();
                auto mapRec = [&]() { g_clock += 1 / 60.0f; g_ow.update(1 / 60.0f); if (fr++ % 3) return; F.clear(); setupFrame(G.time); F.cam = V(0, 0, 0); g_ow.draw(F, -1);
                    Ui u = { &F.ui, (int)UI_W, (int)UI_H }; mapScreen(u, g_ow, -1); grabNow(); };
                for (int k = 0; k < 60; k++) mapRec();
                g_ow.routeTo(9); for (int k = 0; k < 60 * 6 && g_ow.moving(); k++) mapRec();
                for (int k = 0; k < 90; k++) mapRec();
                Game::autoGo = true; startGame(); G.testJump(0); G.invuln = 99; int f = 0;
                for (; f < 60 * 6; f++) G.update(1 / 60.0f, demoInput(f / 60.0f));   // skip the title card, into the thick of it
                for (int k = 0; k < 60 * 6; k++) { Input in = demoInput(f / 60.0f); if (k > 140 && k < 230) { in.fire2 = true; G.zap = tmax(G.zap, .5f); } G.update(1 / 60.0f, in); f++; rec(); }
                save("level_select_and_combat"); }
            Game::autoGo = false; startGame(); G.testJump(0); G.invuln = 99; int f = 0;
            for (; f < 60 * 8; f++) G.update(1 / 60.0f, demoInput(f / 60.0f));
            for (int k = 0; k < 60 * 2; k++) { G.update(1 / 60.0f, demoInput(f++ / 60.0f)); rec(); }
            G.pickTotal = 68; G.pickGot = 61; G.endLevel();
            while (G.phase != PH_LOAD && f < 60 * 20) { G.update(1 / 60.0f, demoInput(f++ / 60.0f)); rec(); }
            float clickAt = G.readyAt() + 1.2f;
            while (G.phase == PH_LOAD && G.phT < clickAt && f < 60 * 40) { G.update(1 / 60.0f, demoInput(f++ / 60.0f)); rec(); }
            G.boxGo = true; Game::autoGo = true;
            while (G.phase == PH_LOAD && f < 60 * 50) { G.update(1 / 60.0f, demoInput(f++ / 60.0f)); rec(); }
            for (int k = 0; k < 40; k++) { G.update(1 / 60.0f, demoInput(f++ / 60.0f)); rec(); }
            save("scoreboard_transition"); DeleteFileA(req);
            G.invuln = 0; }
        }
        toTitle(); g_rng = 0x1234567u;
    }
    {   // every comms line has to fit its box (3 lines)
        const Line* sets[] = { INTRO, L_HURT, L_LOW, L_CLEAR, L_DIVE, L_CHAIN, L_GRAZE, L_IDLE, L_BOSS, L_BOSSDEAD, L_DEAD, L_CHEST, L_CHEST3, L_PILLARS, L_DEEP2, L_PILLARHIT, L_DODGEHIT, L_BREAK, L_FINAL, L_JELLY, L_JELLYALL, L_LOAD, L_THIEF, L_SPLIT, L_STAMPEDE, L_GOLEM, L_GOLEMRAGE, L_GOLEMDEAD };
        const int ns[] = { NL(INTRO), NL(L_HURT), NL(L_LOW), NL(L_CLEAR), NL(L_DIVE), NL(L_CHAIN), NL(L_GRAZE), NL(L_IDLE), NL(L_BOSS), NL(L_BOSSDEAD), NL(L_DEAD), NL(L_CHEST), NL(L_CHEST3), NL(L_PILLARS), NL(L_DEEP2), NL(L_PILLARHIT), NL(L_DODGEHIT), NL(L_BREAK), NL(L_FINAL), NL(L_JELLY), NL(L_JELLYALL), NL(L_LOAD), NL(L_THIEF), NL(L_SPLIT), NL(L_STAMPEDE), NL(L_GOLEM), NL(L_GOLEMRAGE), NL(L_GOLEMDEAD) };
        int bad = 0, total = 0; for (int s = 0; s < (int)(sizeof ns / sizeof ns[0]); s++) for (int i = 0; i < ns[s]; i++) { total++; size_t n = Ui::wrap(sets[s][i].t, 392 - 66, &g_pfNpc).size(); if (n > 3) { bad++; LOG("comms line too long (%zu lines): %s", n, sets[s][i].t); } }
        LOG("comms: %d lines, %d too long", total, bad);
    }
    startGame(); G.god = true; G.nextHeavy = 52;
    { float cx0 = 0, cy0 = 0; int k = 0; const float IT[] = { 3.2f, 7.6f, 10.6f, 17.5f }; for (int f = 0; f < 60 * 18 && k < 4; f++) { float t = f / 60.0f; G.update(1 / 60.0f, demoInput(t)); if (t >= IT[k]) { F.clear(); setupFrame(G.time); G.draw(F); hud(UI_W * .5f, UI_H * .45f); char n[32]; snprintf(n, sizeof n, "0%c_intro", 'a' + k); shot(n); k++; } } (void)cx0; (void)cy0; }
    G.endIntro(); G.nextHeavy = G.time + 40;
    const float SH[] = { 3, 9, 16, 24, 33, 42, 50, 57 }; int si = 0; int maxB = 0, maxE = 0; float cx = 0, cy = 0;
    for (int f = 0; f < 60 * 90 && si < (int)(sizeof SH / sizeof SH[0]); f++) {
        float t = f / 60.0f; F.clear(); setupFrame(G.time); Input in = botInput(t, cx, cy); G.update(1 / 60.0f, in);
        int ne = 0; for (const Enemy& e : G.en) if (e.alive) ne++; maxB = tmax(maxB, (int)G.bu.size()); maxE = tmax(maxE, ne);
        if (t >= SH[si]) { F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); char n[64]; snprintf(n, sizeof n, "%02d_play_%03ds", si + 1, (int)SH[si]); shot(n);
            LOG("t %.1f: wave %d, %d enemies, %d bullets, %d particles, %zu mesh verts, %zu glow verts, score %lld, kills %d, grazes %d, shots popped %d, red %d/%d, rings through %d", G.time, G.wave, ne, (int)G.bu.size(), (int)G.pa.size(), F.dyn.size(), F.glow.size(), G.score, G.kills, G.grazes, G.bulletsPopped, [] { int r = 0; for (const Bullet& b : G.bu) r += b.hard; return r; }(), (int)G.bu.size(), G.ringsThrough); si++; }
    }
    LOG("peak: %d bullets, %d enemies at once", maxB, maxE);
    {   // a treasure chest right ahead: shut, popped open with the coin out, then the coin flying home
        LOG("chests seen by now: %d, coins %d", G.chestNext, G.coins);
        G.en.clear(); for (Group& g : G.gr) g.active = false; G.bu.clear(); G.spawnChest(-125, 12); int ci = (int)G.chests.size() - 1;
        Input I = {}; I.aim = V(0, 0, -1);
        auto frame = [&](const char* n) { F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); shot(n); };
        for (int f = 0; f < 30; f++) G.update(1 / 60.0f, I);
        frame("12a_chest");
        for (int k = 0; k < 3; k++) G.hitChest(ci, G.chests[ci].p + V(0, CHEST_S, 0));
        for (int f = 0; f < 55; f++) G.update(1 / 60.0f, I);
        frame("12b_chest_open");
        for (int f = 0; f < 120; f++) G.update(1 / 60.0f, I);
        LOG("coins after the forced chest: %d", G.coins);
        G.spawnChest(-38, 7); G.update(1 / 60.0f, I); frame("12c_chest_close");
        G.spawnChest(-75, -7); ci = (int)G.chests.size() - 1; for (int k = 0; k < 3; k++) G.hitChest(ci, G.chests[ci].p);
        for (int f = 0; f < 50; f++) G.update(1 / 60.0f, I); frame("12d_coin_close");
    }
    auto snap = [&](const char* n) { F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); shot(n); };
    {   // goochie: the M2 zap: a thick yellow beam in lightning, blasting a stream of shots coming at you
        G.bu.clear(); G.pops.clear(); for (Enemy& e : G.en) e.alive = false; G.spawnT = 99; G.zap = .65f;
        Input I = {}; I.aim = V(0, 0, -1); for (int f = 0; f < 30; f++) G.update(1 / 60.0f, I);
        G.bu.clear(); G.pops.clear();
        vec3 tgt = V(G.pp.x - 9, G.pp.y + 4, -45); I.aim = norm(tgt - G.cam);
        for (int k = 0; k < 8; k++) G.shoot(tgt + V(0, 0, k * 3.0f), V(0, 0, 1), 4, V(1, .3f, .3f), .4f);
        size_t nb = G.bu.size(); int p0 = G.bulletsPopped; float z0 = G.zap; I.fire2 = true;
        for (int f = 0; f < 4; f++) G.update(1 / 60.0f, I);
        snap("13z_zap");
        LOG("zap: %zu bullets out, %d popped, energy %.2f -> %.2f, %zu beams", nb, G.bulletsPopped - p0, z0, G.zap, G.be.size());
        I.fire2 = false; for (int f = 0; f < 20; f++) G.update(1 / 60.0f, I);
        // goochie: Q, the flash wave, on a full bar: enemies coming in and a sky full of shots, then the wave goes through them
        G.spawnGroup(); G.spawnGroup(); for (int f = 0; f < 90; f++) G.update(1 / 60.0f, I);
        for (int k = 0; k < 40; k++) G.shoot(V(rnd(-14, 14), G.pp.y + rnd(-5, 7), -20 - rnd(0, 60)), V(0, 0, 1), 3, V(1, .3f, .3f), .4f);
        auto alive = [] { int n = 0; for (const Enemy& e : G.en) n += e.alive; return n; };
        auto live = [] { int n = 0; for (const Bullet& b : G.bu) n += b.fade == 0 && b.popT <= 0; return n; };
        int e0 = alive(), b0 = live(); G.zap = 1; I.super = true; G.update(1 / 60.0f, I); I.super = false;
        for (int f = 0; f < 14; f++) G.update(1 / 60.0f, I);
        snap("13y_flash_wave");
        for (int f = 0; f < 120; f++) G.update(1 / 60.0f, I);
        LOG("flash wave: enemies %d -> %d, live shots %d -> %d, zap %.2f, wave %s", e0, alive(), b0, live(), G.zap, G.waveOn ? "still going" : "done");
    }
    {   // a jelly to collect, close up
        Input I = {}; I.aim = V(0, 0, -1); size_t n0 = G.picks.size(); G.spawnPick(V(G.pp.x + 3.5f, G.pp.y + 1.5f, -26)); G.pickSpawned--; for (int f = 0; f < 10; f++) G.update(1 / 60.0f, I); snap("13_jelly");
        if (G.picks.size() > n0) G.picks.pop_back();
    }
    {   // play on till Big Puffdar turns up and gets popped (or force it), then the results and the loading box
        float t0 = 60; int f = 0;
        float bossAt = -1; for (; f < 60 * 70 && G.phase == PH_PLAY; f++) { Input in = botInput(t0 + f / 60.0f, cx, cy); G.update(1 / 60.0f, in);
            if (bossAt < 0) for (const Enemy& e : G.en) if (e.alive && e.type == E_HEAVY) { bossAt = f / 60.0f; break; } }
        LOG("coral deep: boss %s (game time %.0f, next boss due %.0f, alive %d, hp %d)", bossAt >= 0 ? "arrived" : "never arrived", G.time, G.nextHeavy, (int)G.alive, G.hp);
        for (size_t i = 0; i < G.gr.size(); i++) if (G.gr[i].active) { const Group& g = G.gr[i]; int al = 0, st[4] = {}; for (const Enemy& e : G.en) if (e.alive && e.group == (int)i) { al++; st[e.state & 3]++; }
            LOG("  active group %d: type %d n %d killed %d escaped %d heavy %d, alive %d (enter %d hold %d wind %d dive %d)", (int)i, g.type, g.n, g.killed, g.escaped, (int)g.heavy, al, st[0], st[1], st[2], st[3]); }
        LOG("coral deep: %s after %.0f s more; jellies %d/%d (spawned %d), coins %d", G.phase == PH_PLAY ? "boss not popped, forcing the end" : "popped Big Puffdar", f / 60.0f, G.pickGot, G.pickTotal, G.pickSpawned, G.coins);
        if (G.phase == PH_PLAY) G.endLevel();
        LOG("medal %s, bonus %lld", MEDAL_NAME[G.resMedal], G.resBonus);
        bool s1 = false, s2 = false, s3 = false;
        for (int k = 0; k < 60 * 14 && !(G.phase == PH_PLAY && G.level == 1); k++) { Input in = botInput(t0 + k / 60.0f, cx, cy); G.update(1 / 60.0f, in);
            if (!s1 && G.phase == PH_OUT && G.phT > 1.0f) { s1 = true; snap("14_level_out"); }
            if (!s2 && G.phase == PH_LOAD && G.phT > 1.0f) { s2 = true; snap("15_loadbox"); }
            if (!s3 && G.phase == PH_LOAD && G.phT > 4.5f) { s3 = true; snap("16_loadbox_card"); } }
        LOG("after the box: level %d, phase %d, %d pillar rows planned, %d jellies in the run", G.level, G.phase, (int)G.rows.size(), G.pickTotal);
        int counts[SLOTS + 1] = {}; int blocked = 0; for (const Row& r : G.rows) { int n = 0, way = 0; for (int k = 0; k < SLOTS; k++) { if (r.kind[k]) n++; if (r.kind[k] != 1) way++; } counts[n]++; if (!way) blocked++; }
        LOG("rows by pillars: 1:%d 2:%d 3:%d 4:%d, rows with no way through: %d", counts[1], counts[2], counts[3], counts[4], blocked);
    }
    {   // a staged row up close: stone, cracked, open, cracked, stone, stone
        size_t n0 = G.pils.size(); Row r = {}; const u8 K[SLOTS] = { 1, 2, 0, 2 }; memcpy(r.kind, K, sizeof K); G.spawnRow(r);
        for (size_t i = n0; i < G.pils.size(); i++) G.pils[i].p.z = -32;
        G.pils[n0 + 2].hp = 2; G.pp = V(G.slotX(2), -3.5f, 0); G.updateCam(0); snap("16b_breakables");
        G.pils.resize(n0);
    }
    {   // the Pillar Straits, start to finish
        const float PS[] = { 5, 12, 24, 38, 52, 62, 70 }; int pi = 0; int f = 0, hits = 0, lastHp = G.hp; bool god0 = G.god; G.god = false; G.hp = 99;
        for (; f < 60 * 110 && G.phase == PH_PLAY && G.level == 1; f++) { float t = f / 60.0f; Input in = botInput(200 + t, cx, cy); G.update(1 / 60.0f, in);
            if (G.hp < lastHp) hits++; lastHp = G.hp; G.invuln = tmin(G.invuln, .3f);
            if (pi < (int)(sizeof PS / sizeof PS[0]) && t >= PS[pi]) { char n[32]; snprintf(n, sizeof n, "%02d_pillars_%02ds", 17 + pi, (int)PS[pi]); snap(n); LOG("pillars t %.0f: row %d/%d, %zu pillars up, jellies %d/%d, %zu mesh verts, %zu glow verts", t, G.rowNext, (int)G.rows.size(), G.pils.size(), G.pickGot, G.pickTotal, F.dyn.size(), F.glow.size()); pi++; }
        }
        LOG("pillar run: %s after %.0f s, bot crashed into %d pillars, jellies %d/%d", G.phase != PH_PLAY ? "finished" : "NOT finished", f / 60.0f, hits, G.pickGot, G.pickTotal);
        G.god = god0; G.hp = MAX_HP;
        bool s1 = false;
        for (int k = 0; k < 60 * 14 && !(G.phase == PH_PLAY && G.level == 0); k++) { Input in = botInput(300 + k / 60.0f, cx, cy); G.update(1 / 60.0f, in);
            if (!s1 && G.phase == PH_LOAD && G.phT > 4.8f) { s1 = true; snap("24_loadbox_pillars"); } }
        LOG("medal %s; now level %d loop %d", MEDAL_NAME[G.resMedal], G.level, G.loop);
        for (int k = 0; k < 60 * 3; k++) { Input in = botInput(320 + k / 60.0f, cx, cy); G.update(1 / 60.0f, in); } snap("25_deep_again");
    }
    G.god = false; G.invuln = 0; G.rollT = 0; G.hp = 1; G.hurtPlayer(); for (int f = 0; f < 200; f++) { G.update(1 / 60.0f, botInput(f / 60.0f, cx, cy)); g_overT += 1 / 60.0f; } g_state = ST_OVER;
    F.clear(); setupFrame(G.time); G.draw(F); hud(cx, cy); overScreen(); shot("90_over");
    startGame(); g_state = ST_PAUSE; F.clear(); setupFrame(G.time); G.draw(F); hud(UI_W * .6f, UI_H * .4f); pauseScreen(); shot("91_pause");
    { static bool none[256]; F.clear(); setupFrame(G.time); G.draw(F); hud(UI_W * .6f, UI_H * .4f); debugMenu(none, false); shot("92_debug");
        cfg.textPx = 15; loadFonts(15); g_dbgSel = 2; F.clear(); setupFrame(G.time); G.draw(F); hud(UI_W * .6f, UI_H * .4f); debugMenu(none, false); shot("93_debug_text15");
        cfg.textPx = 32; loadFonts(32); g_dbgSel = 3; R.targetLines = 240; R.dirty = true; F.clear(); setupFrame(G.time); G.draw(F); R.draw(F);
        F.clear(); setupFrame(G.time); G.draw(F); hud(UI_W * .6f, UI_H * .4f); debugMenu(none, false); shot("94_debug_base240"); LOG("base 240: internal %dx%d", R.W, R.H);
        R.targetLines = cfg.baseLines; R.dirty = true; }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; } g_dataDir = g_dir;
    bool shots = strstr(cmd, "--shots") != 0; bool windowed = strstr(cmd, "--windowed") != 0 || shots;
    char lp[MAX_PATH]; snprintf(lp, MAX_PATH, shots ? "%stest_results\\log.txt" : "%scrabfox.log", g_dir); if (shots) CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); g_log = fopen(lp, "w"); g_quiet = shots;
    loadCfg(); if (windowed) cfg.fullscreen = 0;
    timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "crabfox"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(shots ? WS_EX_NOACTIVATE : 0, "crabfox", "CRABFOX", WS_OVERLAPPEDWINDOW, 80, 80, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    ShowWindow(g_wnd, shots ? SW_SHOWNOACTIVATE : SW_SHOW);
    if (cfg.fullscreen) setFullscreen(true);
    loadFonts(cfg.textPx);
    {   // the driver compiles the shaders in here, which can take a while the first time: done on a thread, so the window keeps answering
        static HINSTANCE inst = hi; SetWindowTextA(g_wnd, "CRABFOX - loading..."); DWORD t0 = GetTickCount();
        HANDLE th = CreateThread(0, 0, [](LPVOID) -> DWORD { R.init(g_wnd, inst, cfg.vsync != 0, cfg.baseLines); return 0; }, 0, 0, 0); if (!th) fatal("Could not start a thread");
        for (;;) { DWORD w = MsgWaitForMultipleObjects(1, &th, FALSE, INFINITE, QS_ALLINPUT); if (w != WAIT_OBJECT_0 + 1) break;
            MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) { if (g_log) fclose(g_log); ExitProcess(0); } }   // closed while loading
        CloseHandle(th); SetWindowTextA(g_wnd, "CRABFOX"); LOG("boot: graphics ready in %u ms", (u32)(GetTickCount() - t0)); memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false;
    }
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    G.best = loadBest(); g_ow.load();
    if (shots) { g_rng = 0x1234567u; runShots(); R.shutdown(); LOG("shots done"); if (g_log) fclose(g_log); timeEndPeriod(1); return 0; }
    A.init(cfg.volume / 100.0f); G.au = &A;
    toTitle();
    LARGE_INTEGER fq, last; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last); float muteVol = -1;
    while (!g_quit) {
        R.waitFrame();   // goochie: aim lag. Wait for the GPU first, then read the mouse, so the frame shows where it is now
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_typed.clear(); g_wheel = 0;
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f); g_clock += dt;
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        if (g_hit[VK_F9]) {   // record the game's own sound output to crabfox_rec.wav (press again to stop)
            if (!A.recording) { A.rec.clear(); A.recording = true; LOG("audio: recording"); }
            else { char p[MAX_PATH]; snprintf(p, sizeof p, "%scrabfox_rec.wav", g_dir); A.saveRecording(p); } }
        bool typingNow = g_state == ST_EDIT && g_ed.typing != 0;   // the editor's text fields get the letters, not the hotkeys
        if (typingNow) { g_hit['M'] = g_hit[VK_OEM_MINUS] = g_hit[VK_SUBTRACT] = g_hit[VK_OEM_PLUS] = g_hit[VK_ADD] = false; }
        if (g_hit['M']) { if (muteVol < 0) { muteVol = A.volume; A.volume = 0; } else { A.volume = muteVol; muteVol = -1; } }
        if (g_hit[VK_OEM_MINUS] || g_hit[VK_SUBTRACT]) { cfg.volume = tmax(0, cfg.volume - 10); A.volume = cfg.volume / 100.0f; muteVol = -1; saveCfg(); }
        if (g_hit[VK_OEM_PLUS] || g_hit[VK_ADD]) { cfg.volume = tmin(100, cfg.volume + 10); A.volume = cfg.volume / 100.0f; muteVol = -1; saveCfg(); }
        static bool dbgHit[256]; bool dbgClick = false;
        if (g_hit[VK_F1]) { g_dbg = !g_dbg; A.play(S_UI, .3f); g_hit[VK_F1] = false; }
        if (g_dbg) { memcpy(dbgHit, g_hit, sizeof dbgHit); dbgClick = g_mbHit[0]; memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; }   // the menu eats the keys
        G.impactRings = cfg.impactRings != 0;
        F.clear(); setupFrame(G.time);
        uiCanvas(); float cxI = g_cursor.x * UI_H / (float)(R.H * R.scale), cyI = g_cursor.y * UI_H / (float)(R.H * R.scale);   // the cursor in UI (720p) pixels
        Input in; in.mx = (g_key['D'] ? 1.0f : 0.0f) - (g_key['A'] ? 1.0f : 0.0f); in.my = (g_key['W'] ? 1.0f : 0.0f) - (g_key['S'] ? 1.0f : 0.0f);
        if (in.mx != 0 && in.my != 0) { in.mx *= .7071f; in.my *= .7071f; }
        in.fire = g_mb[0] && g_focus; in.fire2 = g_mb[1] && g_focus; in.super = g_hit['Q']; in.roll = g_hit[VK_SPACE] || g_hit[VK_SHIFT]; in.aim = cursorAim(cxI, cyI);
        g_hideCursor = g_state == ST_PLAY; clip(g_state == ST_PLAY);
        switch (g_state) {
        case ST_TITLE:
            { int hov = tileAt(cxI, cyI); A.musicK = .55f; G.update(dt, demoInput(g_clock)); G.draw(F); titleScreen(hov);
            int pick = g_hit['1'] ? 0 : g_hit['2'] ? 1 : g_hit['3'] ? 2 : g_hit['4'] || g_hit[VK_TAB] ? 3 : g_hit['5'] || g_hit['B'] ? 4 : g_hit['6'] || g_hit['L'] ? 5 : (g_mbHit[0] && hov >= 0) ? hov : -1;
            if (pick == 5) { toLevelSelect(); A.play(S_UI, .3f); }
            else if (pick == 3) { toEditor(OR_TITLE); A.play(S_UI, .3f); }
            else if (pick == 4) { toBestiary(); A.play(S_UI, .3f); }
            else if (pick >= 0) { startGame(); G.testJump(pick); A.play(S_UI, .3f); }
            else if (g_mbHit[0] || g_hit[VK_RETURN] || g_hit[VK_SPACE]) { toMap(); A.play(S_UI, .3f); } }
            if (g_hit[VK_ESCAPE] && g_state == ST_TITLE) g_quit = true;
            break;
        case ST_LSEL: {
            A.musicK = .55f; G.update(dt, demoInput(g_clock)); G.draw(F);
            if (g_hit[VK_ESCAPE]) { toTitle(); A.play(S_UI, .3f); g_hit[VK_ESCAPE] = false; break; }
            levelSelectScreen(cxI, cyI, g_mbHit[0]);
        } break;
        case ST_BEST: {
            A.musicK = .45f; F.cam = V(0, 0, 0);
            bestiaryScreen(cxI, cyI, g_mbHit[0], dt);
            int L[16]; bestList(g_best.page, L); bestiary3D(L[g_best.sel], dt);
            if (g_hit[VK_ESCAPE]) { toTitle(); A.play(S_UI, .3f); }
        } break;
        case ST_MAP: {
            A.musicK = .5f; F.cam = V(0, 0, 0);
            int hov = g_ow.moving() ? -1 : g_ow.pick(cxI, cyI);
            if (!g_ow.moving()) {
                if (g_hit['A'] || g_hit[VK_LEFT]) g_ow.push(-1, 0); else if (g_hit['D'] || g_hit[VK_RIGHT]) g_ow.push(1, 0);
                else if (g_hit['W'] || g_hit[VK_UP]) g_ow.push(0, -1); else if (g_hit['S'] || g_hit[VK_DOWN]) g_ow.push(0, 1);
            }
            bool go = false;
            if (g_mbHit[0] && hov >= 0) { if (hov == g_ow.at && !g_ow.moving()) go = true; else if (g_ow.routeTo(hov)) A.play(S_UI, .25f); }
            if ((g_hit[VK_RETURN] || g_hit[VK_SPACE] || g_hit['E']) && !g_ow.moving()) go = true;
            g_ow.update(dt); g_ow.draw(F, hov);
            { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; mapScreen(u, g_ow, hov); }
            if (go && g_ow.w.nodes[g_ow.at].lv != LV_START) playNode(g_ow.at);
            else if (g_hit[VK_TAB] || g_hit[VK_F2]) { toEditor(OR_MAP); A.play(S_UI, .3f); }
            else if (g_hit[VK_ESCAPE]) toTitle();
        } break;
        case ST_EDIT: {
            A.musicK = .35f;
            if (g_ed.tab == 0) { G.update(dt, demoInput(g_clock)); G.draw(F); }
            { Ui u = { &F.ui, (int)UI_W, (int)UI_H }; g_ed.frame(F, u, dt, cxI, cyI); }
            if (g_ed.wantPlay) { g_ed.wantPlay = false; if (g_ed.editable()) { g_ed.autosave(); testLevel(g_ed.playFrom); A.play(S_UI, .3f); } }
            else if (g_ed.wantExit) { g_ed.wantExit = false; if (g_edFrom == OR_MAP) toMap(); else toTitle(); }
        } break;
        case ST_PLAY:
            if (G.intro && g_hit[VK_RETURN]) G.endIntro();
            if (G.phase == PH_LOAD && G.phT >= G.readyAt() && (g_mbHit[0] || g_hit[VK_RETURN] || g_hit[VK_SPACE] || g_hit['E'])) G.boxGo = true;   // the results card waits for you
            if (g_hit['E'] || g_mbHit[1]) G.advanceComm();
            if (G.intro && !G.comms.empty() && g_hit[VK_SPACE]) { G.advanceComm(); in.roll = g_hit[VK_SHIFT]; }   // in the intro, space moves the talk on instead of rolling
            A.musicK = G.intro ? .6f : .9f; if (!g_dbg) G.update(dt, in); G.draw(F); hud(cxI, cyI);
            if (!G.alive) { g_state = ST_OVER; g_overT = 0; g_newBest = G.score > 0 && G.score >= G.best; if (G.score > G.best) G.best = G.score; saveBest(G.best); }
            else if (G.mapDone) afterRun(true);   // a map node or an editor test: done, back there
            else if (g_hit[VK_ESCAPE] || !g_focus) { g_state = ST_PAUSE; A.play(S_UI, .3f); }
            break;
        case ST_PAUSE:
            A.musicK = .3f; G.draw(F); hud(cxI, cyI); pauseScreen();
            if (g_hit[VK_ESCAPE] || (g_mbHit[0] && g_focus)) { g_state = ST_PLAY; A.play(S_UI, .3f); }
            if (g_hit['Q']) afterRun(false);
            break;
        case ST_OVER: {
            g_overT += dt; A.musicK = .4f; Input idle = in; idle.fire = false; idle.roll = false; idle.mx = idle.my = 0; G.update(dt, idle); G.draw(F); hud(cxI, cyI); overScreen();
            if (g_overT > 2.2f && (g_mbHit[0] || g_hit[VK_RETURN] || g_hit[VK_SPACE])) retryRun();
            else if (g_hit[VK_ESCAPE]) afterRun(false);
        } break;
        }
        if (g_dbg) debugMenu(dbgHit, dbgClick);
        if (g_hit[VK_F12]) { SYSTEMTIME st; GetLocalTime(&st); snprintf(R.shotPath, sizeof R.shotPath, "%scrabfox_%02d%02d%02d.png", g_dir, st.wHour, st.wMinute, st.wSecond); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        R.draw(F);
    }
    ClipCursor(0); saveCfg(); if (A.recording) { char p[MAX_PATH]; snprintf(p, sizeof p, "%scrabfox_rec.wav", g_dir); A.saveRecording(p); } A.shutdown(); R.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
