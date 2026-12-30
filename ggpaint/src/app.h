#pragma once
// The application: window layout (after goochie's concept image), drawing the UI, tools and input.
#include "dialogs.h"
static void aiUpdate(); static void aiDraw(); static void aiOpenDialog(); static int aiLamp();   // the AI connector (ai.h)

// ---------------------------------------------------------------- layout ----------------------------------------------------------------
// Every position below is measured from the concept (uploads/image.png, 1280 x 720); things anchored to the
// right or bottom edge keep the concept's distance to that edge when the window is another size.
struct Layout {
    IRect title, capMin, capMax, capClose, menu, tools, optA, optB, frame, view, hsb, vsb, layers, layList, layOpacity, palArea, fgbg, modeBox, preview, status, st1, st2, st3;
    IRect layBtn[6];
};
static Layout LY;
// goochie: the big paint preview sits at the far left of the paint bar (x 6..103), left of the fg/bg boxes, the page
// arrows and all the colour / pattern / shader wells
static const int PREV_W = 104;                 // how far the preview pushes the rest of the paint bar right
static const int PAL_X = 54 + PREV_W;          // the paint bar's wells start right of the page arrows
// The colour, pattern and shader rows each have a pair of scrollbar-style arrows between the preview boxes and the
// row that flip the row's pages (wrapping round). Up = previous page, down = next.
enum { ROW_PAL, ROW_PAT, ROW_FX };
static const int PAGE_N = 32;                              // pattern / shader wells per page
static const int NPAL_PAGES = 1;                           // only the user's own palette so far: more palettes are coming
// goochie: the first well of every page is always "none" (no pattern / no shader), like the transparent tile in the
// colour row; each page shows the next PAGE_N - 1 after it
static const int PAGE_ITEMS = PAGE_N - 1;
static const int NPAT_PAGES = (NPATTERNS - 1 + PAGE_ITEMS - 1) / PAGE_ITEMS, NFX_PAGES = (FX_COUNT + PAGE_ITEMS - 1) / PAGE_ITEMS;
static int g_rowPage[3] = { 0, 0, 0 };
static int rowPages(int row) { return row == ROW_PAL ? NPAL_PAGES : row == ROW_PAT ? NPAT_PAGES : NFX_PAGES; }
static void flipPage(int row, int dir) { int n = rowPages(row); if (n > 1) g_rowPage[row] = ((g_rowPage[row] + dir) % n + n) % n; }
struct MenuItem { const char* label; int id; IRect r; int tx; };
enum { M_NEW, M_OPEN, M_RECENT, M_SAVE, M_SAVEAS, M_SAVEGIF, M_SEP, M_UNDO, M_REDO, M_FLIPH, M_FLIPV, M_ROTL, M_ROTR, M_OPTIONS, M_PRINT, M_HELP, M_ACH, M_AI, M_DEV };
static MenuItem g_menu[] = { { "New", M_NEW }, { "Open..", M_OPEN }, { "Recent", M_RECENT }, { "Save", M_SAVE }, { "Save As..", M_SAVEAS }, { "Save GIF..", M_SAVEGIF }, { "|", M_SEP },
                             { "Undo", M_UNDO }, { "Redo", M_REDO }, { "Flip H", M_FLIPH }, { "Flip V", M_FLIPV }, { "Rotate L", M_ROTL }, { "Rotate R", M_ROTR }, { "|", M_SEP },
                             { "Options", M_OPTIONS }, { "Print", M_PRINT }, { "Help", M_HELP }, { "Achievements", M_ACH }, { "AI", M_AI },{ "|", M_SEP }, { "Dev", M_DEV } };
static const int NMENU = sizeof g_menu / sizeof g_menu[0];
// concept text columns ("Save GIF.." is new, so everything after it moves right by its width; Dev is ours)
static const int MENU_X[NMENU] = { 10, 44, 85, 131, 167, 0, 222, 234, 269, 304, 339, 375, 424, 473, 484, 529, 560, 0, 0, 0, 0 };
static const int LAYERS_W = 50;   // the layers panel is not in the concept; it sits right of the canvas frame

// the toolbox packs the tool buttons in order, TOOL_COLS to a row, with no empty slots. Every tool has its own
// button; Fire's three kinds (blowtorch, flames, lava) are three buttons (from gqpaint)
struct ToolButton { int tool, mode; };   // mode: the fire kind, -1 for other tools
static const std::vector<ToolButton>& toolButtons() {
    static std::vector<ToolButton> v;
    if (v.empty()) for (int t = 0; t < T_COUNT; t++) { if (!TOOL_ICONS[t]) continue; if (t == T_FIRE) for (int m = 0; m < 3; m++) v.push_back({ t, m }); else v.push_back({ t, -1 }); }
    return v;
}
static bool toolButtonOn(const ToolButton& b) { return g_tool == b.tool && (b.mode < 0 || g_fireMode == b.mode); }
static const char* const* toolButtonIcon(const ToolButton& b) { return b.mode == 0 ? IC_TORCH : b.mode == 2 ? IC_LAVA : TOOL_ICONS[b.tool]; }
static std::string toolButtonHint(const ToolButton& b) {
    if (b.mode < 0) return std::string(TOOL_NAMES[b.tool]) + ": " + TOOL_HINTS[b.tool];
    return FIRE_MODE_NAMES[b.mode];   // each already starts with its name ("Lava: hold to pour ...")
}
// a tool's slot (Fire: its first, the blowtorch)
static int toolSlot(int t) { auto& v = toolButtons(); for (int i = 0; i < (int)v.size(); i++) if (v[i].tool >= t) return i; return (int)v.size(); }
static int toolRows() { return ((int)toolButtons().size() + TOOL_COLS - 1) / TOOL_COLS; }
#include <array>
#include "achieve.h"
static void doLayout() {
    // 5 tools to a row, unless the window (or a big interface size) leaves no room for the options box under them
    TOOL_COLS = 5; while (TOOL_COLS < 12 && 50 + toolRows() * 25 + 7 + 66 > UH - 148 - 4) TOOL_COLS++;
    const int TOOL_ROWS = toolRows();
    LY.title = mkRect(4, 4, UW - 8, 18);
    LY.capClose = mkRect(UW - 22, 6, 16, 14); LY.capMax = mkRect(UW - 40, 6, 16, 14); LY.capMin = mkRect(UW - 56, 6, 16, 14);
    LY.menu = mkRect(4, 22, UW - 8, 20);
    int end = 0;
    for (int i = 0; i < NMENU; i++) {
        bool sep = g_menu[i].id == M_SEP, afterSep = i > 0 && g_menu[i - 1].id == M_SEP;
        int x = tmax(MENU_X[i], end + (sep ? 12 : afterSep ? 11 : 12));
        if (sep) { g_menu[i].r = mkRect(x, 25, 2, 13); g_menu[i].tx = x; end = x + 1; continue; }
        int w = textWidth(g_menu[i].label) - 1;
        g_menu[i].tx = x; g_menu[i].r = mkRect(x - 6, 24, w + 12, 16); end = x + w - 1;
    }
    int fy1 = UH - 148;                                    // canvas frame bottom (exclusive): concept rows 42..571
    LY.layers = mkRect(UW - 4 - LAYERS_W, 42, LAYERS_W, fy1 - 42);
    const int LEFT_W = 8 + TOOL_COLS * 25 + 6;   // the left panel: toolbox + options (114 with the concept's 4 columns)
    LY.frame = mkRect(LEFT_W, 42, LY.layers.x0 - 2 - LEFT_W, fy1 - 42);
    IRect F = LY.frame;
    LY.vsb = mkRect(F.x1 - 18, F.y0 + 2, 16, F.h() - 20);
    LY.hsb = mkRect(F.x0 + 1, F.y1 - 18, F.w() - 19, 16);   // its left button tucks under the frame's inner line, as in the concept
    LY.view = mkRect(F.x0 + 2, F.y0 + 2, F.w() - 20, F.h() - 20);
    LY.tools = mkRect(8, 50, TOOL_COLS * 25, TOOL_ROWS * 25);   // rows of 5 (the concept had 4 x 9; the rest are ours)
    int oy = 50 + TOOL_ROWS * 25 + 7, ow = (TOOL_COLS * 25 - 6) / 2;   // two options boxes side by side, as wide as the toolbox
    LY.optA = mkRect(8, oy, ow, 66); LY.optB = mkRect(8 + TOOL_COLS * 25 - ow, oy, ow, 66);
    // layers panel: title, list, opacity, buttons
    IRect L = LY.layers;
    // narrow: just wide enough for the eye and the preview; the buttons are the same 18 x 18, in those two columns
    // goochie: the buttons touch, like the toolbox (21 x 21, no gaps)
    int by = L.y1 - 4 - 3 * 21, bx = L.x0 + (L.w() - 42) / 2;
    for (int i = 0; i < 6; i++) LY.layBtn[i] = mkRect(bx + (i % 2) * 21, by + (i / 2) * 21, 21, 21);
    std::swap(LY.layBtn[3], LY.layBtn[5]);   // goochie: merge down where move-up was, and the other way round
    LY.layOpacity = mkRect(L.x0 + 4, by - 22, L.w() - 8, 18);
    LY.layList = mkRect(L.x0 + 2, L.y0 + 22, L.w() - 4, LY.layOpacity.y0 - 16 - (L.y0 + 22));
    int pr = UH - 138;                                     // first palette row (concept y 582)
    LY.palArea = mkRect(0, fy1, UW, UH - 29 - fy1);
    LY.fgbg = mkRect(4 + PREV_W, pr, 31, 32); LY.modeBox = mkRect(4 + PREV_W, pr + 32, 31, 32);
    // goochie: the preview of what you paint with (colours + pattern + shader together), left of all the pickers,
    // as tall as the three rows
    LY.preview = mkRect(6, pr, PREV_W - 8, UH - 40 - pr);
    LY.status = mkRect(0, UH - 29, UW, 29);
    int w1 = tclamp(UW - 886, 120, 394);
    LY.st1 = mkRect(8, UH - 25, w1, 21); LY.st2 = mkRect(LY.st1.x1 + 2, UH - 25, 115, 21); LY.st3 = mkRect(LY.st2.x1 + 2, UH - 25, 116, 21);
}
static IRect slotCell(int s) { return mkRect(8 + (s % TOOL_COLS) * 25, 50 + (s / TOOL_COLS) * 25, 25, 25); }
static IRect toolCell(int t) { return slotCell(toolSlot(t)); }
// colour wells: transparent (PAL_CLEAR) is a big 32 x 32 tile first, over the "none" wells below it (goochie);
// the other 127 colours follow in two rows of 16 x 16
static IRect palCell(int i) {
    if (i == PAL_CLEAR) return mkRect(PAL_X, UH - 138, 32, 32);
    int c = i % 64, r = i / 64; return mkRect(PAL_X + 32 + c * 16, UH - 138 + r * 16, 16, 16);
}
// i = the well on the current page (0..31); the pattern / shader it shows is page * 32 + i
static IRect patCell(int i) { return mkRect(PAL_X + i * 32, UH - 106, 32, 32); }
static IRect fxCell(int i) { return mkRect(PAL_X + i * 32, UH - 72, 32, 32); }   // own row under the patterns: 0 = no shader
static int patAt(int i) { return i == 0 ? 0 : g_rowPage[ROW_PAT] * PAGE_ITEMS + i; }
// The shader row's order (goochie): no shader, the 8 scrolling patterns (arrows), the two-colour patterns (they use
// both colours), the special shaders with colours of their own, then only rainbows. Ids stay as they were, so saved
// pictures don't change; this is only where each one sits in the bar.
static const int FX_TWO_GROUP[] = { 11, 16, 29, 66, 67, 68, 69, 70, 71, 72, 73, 74 };
static const int FX_RAINBOW_GROUP[] = { 1, 104, 105, 106, 107, 108, 109, 2, 4, 10, 20, 38, 45, 46, 52, 53, 80, 94 };
static int fxGroupOf(int id) {   // 0 none, 1 scrolling, 2 two-colour, 3 special, 4 rainbow
    if (id == 0) return 0;
    if (fxs::fxScrollId(id)) return 1;
    for (int v : FX_TWO_GROUP) if (v == id) return 2;
    for (int v : FX_RAINBOW_GROUP) if (v == id) return 4;
    return 3;
}
static const std::vector<int>& fxOrder() {
    static std::vector<int> o;
    if (o.empty()) {
        o.push_back(0);
        for (int v : FX_TWO_GROUP) o.push_back(v);
        for (int id = 1; id <= FX_COUNT; id++) if (fxGroupOf(id) == 3) o.push_back(id);
        for (int v : FX_RAINBOW_GROUP) o.push_back(v);
        // goochie: the 8 scrolling-pattern shaders (the arrows) open page two, right after its "no shader" well
        std::vector<int> sc; for (int k = 0; k < 8; k++) sc.push_back(FX_SCROLL0 + k);
        o.insert(o.begin() + tmin((int)o.size(), PAGE_ITEMS + 1), sc.begin(), sc.end());
    }
    return o;
}
// well i on the shader row's page -> shader id; past the last one it gives FX_COUNT + 1 ("no shader here")
static int fxAt(int i) {
    int pos = i == 0 ? 0 : g_rowPage[ROW_FX] * PAGE_ITEMS + i; auto& o = fxOrder();
    return pos >= 0 && pos < (int)o.size() ? o[pos] : FX_COUNT + 1;
}
static int fxPosOf(int id) { auto& o = fxOrder(); for (int i = 0; i < (int)o.size(); i++) if (o[i] == id) return i; return 0; }
static IRect pageArrow(int row, int down) { int y = row == ROW_PAL ? UH - 138 : row == ROW_PAT ? UH - 106 : UH - 72; return mkRect(36 + PREV_W, y + down * 16, 16, 16); }
static IRect rowArea(int row) { IRect a = pageArrow(row, 0); return mkRect(a.x0, a.y0, UW - a.x0, 32); }

// ---------------------------------------------------------------- view ----------------------------------------------------------------
static float viewW() { return (float)LY.view.w() * g_scale; }
static float viewH() { return (float)LY.view.h() * g_scale; }
static float originX() { return LY.view.x0 * g_scale + g_panX; }
static float originY() { return LY.view.y0 * g_scale + g_panY; }
static void clampPan() {
    float m = 3.f * g_scale, cw = g_doc.w * g_zoom, ch = g_doc.h * g_zoom;   // 3 px of workspace around the canvas (concept)
    if (cw + 2 * m <= viewW()) g_panX = m; else g_panX = tclamp(g_panX, viewW() - cw - m, m);
    if (ch + 2 * m <= viewH()) g_panY = m; else g_panY = tclamp(g_panY, viewH() - ch - m, m);
    g_panX = floorf(g_panX); g_panY = floorf(g_panY);
}
static void zoomAt(float nz, float sx, float sy) {   // keep the canvas point under window pixel (sx, sy)
    nz = tclamp(nz, ZOOMS[0], ZOOMS[sizeof ZOOMS / sizeof ZOOMS[0] - 1]);
    float cx = (sx - originX()) / g_zoom, cy = (sy - originY()) / g_zoom;
    g_zoom = nz; g_panX = sx - LY.view.x0 * g_scale - cx * nz; g_panY = sy - LY.view.y0 * g_scale - cy * nz; clampPan();
}
static void zoomStep(int dir, float sx, float sy) {
    int n = sizeof ZOOMS / sizeof ZOOMS[0], k = 0; for (int i = 0; i < n; i++) if (ZOOMS[i] <= g_zoom + 1e-4f) k = i;
    if (dir > 0 && ZOOMS[k] < g_zoom - 1e-4f) {} else k += dir;
    zoomAt(ZOOMS[tclamp(k, 0, n - 1)], sx, sy);
}
static void zoomFit() {
    float f = tmin((viewW() - 6 * g_scale) / g_doc.w, (viewH() - 6 * g_scale) / g_doc.h); float z = ZOOMS[0];
    for (float q : ZOOMS) if (q <= f + 1e-4f) z = q;
    g_zoom = tmin(z, 1.f > f ? z : 1.f); if (f >= 1) g_zoom = 1; g_panX = g_panY = 0; clampPan();
}
static void viewCenterOn() { g_panX = (viewW() - g_doc.w * g_zoom) / 2; g_panY = (viewH() - g_doc.h * g_zoom) / 2; clampPan(); }

// ---------------------------------------------------------------- tool state ----------------------------------------------------------------
struct ToolState {
    int btn = -1; float lx = 0, ly = 0, dist = 0; int sx = 0, sy = 0, ex = 0, ey = 0;
    int curveStage = 0; float cp[8] = { 0 };
    bool polyOn = false; std::vector<float> poly;
    bool gradLine = false;   // gradient tool: dragging out its line
    bool textOn = false; int tx = 0, ty = 0; std::string text;
    int selMode = 0; std::vector<float> lasso; float grabX = 0, grabY = 0;
    bool cloneSet = false; int cloneX = 0, cloneY = 0;
    bool panning = false; float panMX = 0, panMY = 0, panPX = 0, panPY = 0;
    bool spaceDown = false;
    float mcx = -1, mcy = -1;   // mouse in canvas coordinates
    bool overView = false;
    double airAcc = 0;
};
static ToolState TS;
enum Capture { CAP_NONE, CAP_CANVAS, CAP_PAN, CAP_HSB, CAP_VSB, CAP_OPACITY, CAP_UI, CAP_LAYERDRAG, CAP_OVERSPRAY, CAP_FONTBAR, CAP_CANVASSIZE };
static int g_cap = CAP_NONE; static float g_capGrab = 0; static DocShape g_capShape; static bool g_recentOpen = false;
static int g_hoverLayer = -1;
struct Particle { float x, y, vx, vy, life; u32 c; };
static std::vector<Particle> g_parts;
struct ClipImg { int w = 0, h = 0; std::vector<u32> c, f; } g_clipb; static u32 g_clipSeq = 0xffffffffu;

static bool isSelTool(int t) { return t == T_FREESEL || t == T_RECTSEL || t == T_ELLSEL || t == T_POLYSEL; }
static u32 g_rndS8 = 0x1234567, g_rndSF = 0xBEEF;
static u8 rnd8() { u32& s = g_rndS8; s = s * 1664525u + 1013904223u; return (u8)(s >> 24); }
static float rndf() { u32& s = g_rndSF; s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; }

static void setupPaint(int btn, int fxOverride = -1) {
    Action& A = g_act; u32 c1 = btn == 1 ? g_bg : g_fg, c2 = btn == 1 ? g_fg : g_bg; u8 seed = rnd8();
    int fx = fxOverride >= 0 ? fxOverride : g_fx;
    A.pa.color = c1; A.pa.color2 = c2; A.pa.pattern = g_pattern; A.pa.fxId = fx; A.pa.seed = seed; A.pa.scale = g_fxScale;
    A.pb = A.pa; A.pb.color = c2; A.pb.color2 = c1;
}
static void commitText() {
    if (!TS.textOn) return;
    TS.textOn = false;
    if (TS.text.empty()) actCancel(); else actEnd();
}
static std::string g_textDrawnKey;   // the font / size / smoothing the text being typed was last drawn with
static std::string textStyleKey() { return g_textFont + "|" + std::to_string(g_textSize) + (g_textAA ? "a" : "c") + (g_textVert ? "v" : "h"); }
static void renderText() {
    Action& A = g_act; clearCov(A.last);
    IRect r = textCov(TS.tx, TS.ty, TS.text);
    IRect u = A.last; u.add(r); A.dirty.add(r); recompose(u); A.last = r;
    g_textDrawnKey = textStyleKey();
}
static void curveRender() {
    Action& A = g_act; clearCov(A.last); IRect u = A.last, n; float* c = TS.cp;
    float px = c[0], py = c[1];
    for (int i = 1; i <= 64; i++) {
        float t = i / 64.f, a = (1 - t) * (1 - t) * (1 - t), b = 3 * (1 - t) * (1 - t) * t, d = 3 * (1 - t) * t * t, e = t * t * t;
        float x = a * c[0] + b * c[2] + d * c[4] + e * c[6], y = a * c[1] + b * c[3] + d * c[5] + e * c[7];
        n.add(segCov(px, py, x, y, (float)g_lineWidth, g_smooth)); px = x; py = y;
    }
    u.add(n); A.dirty.add(n); recompose(u); A.last = n;
}
static void finishCurve() { if (TS.curveStage) { TS.curveStage = 0; actEnd(); } }
static void polyRender(bool closed) {
    Action& A = g_act; clearCov(A.last); IRect n, u = A.last; auto& P = TS.poly; int k = (int)P.size() / 2;
    if (closed && g_fillStyle > 0 && k >= 3) {
        n.add(polyFill(g_act.covB, g_doc.w, g_doc.h, 0, 0, P, g_smooth));
        if (g_fillStyle == 2) { A.pb.color = A.pa.color; A.pb.color2 = A.pa.color2; }
    }
    if (!closed || g_fillStyle != 2) for (int i = 1; i < k + (closed ? 1 : 0); i++) { int j = i % k; n.add(segCov(P[(i - 1) * 2], P[(i - 1) * 2 + 1], P[j * 2], P[j * 2 + 1], (float)g_lineWidth, g_smooth)); }
    u.add(n); A.dirty.add(n); recompose(u); A.last = n;
}
static void finishPoly(bool close) {
    if (!TS.polyOn) return;
    TS.polyOn = false;
    if (TS.poly.size() >= 6 && close) polyRender(true);
    if (TS.poly.size() < 4) actCancel(); else actEnd();
    TS.poly.clear();
}
static void finishPolySel(bool commit) {
    if (TS.selMode != 4) return;
    TS.selMode = 0;
    if (!commit || TS.lasso.size() < 6) { TS.lasso.clear(); return; }
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; auto& P = TS.lasso;
    for (size_t i = 0; i < P.size(); i += 2) { x0 = tmin(x0, P[i]); x1 = tmax(x1, P[i]); y0 = tmin(y0, P[i + 1]); y1 = tmax(y1, P[i + 1]); }
    int bx = (int)floorf(x0), by = (int)floorf(y0), bw = (int)ceilf(x1) - bx + 1, bh = (int)ceilf(y1) - by + 1;
    selSetBox(bx, by, bw, bh); polyFill(g_sel.m, bw, bh, bx, by, P, false); selTrim(); TS.lasso.clear();
}
static bool g_dripping = false;   // spray-can drips still running after the button was let go
static void dripsFinish();
// everything pending gets finished (before undo, save, tool change...)
static void treeFinishNow();
static void pbFlush();
static void lavaFinish();
static void termitesFinish();
static void finishPending() {
    treeFinishNow(); pbFlush(); lavaFinish(); termitesFinish();
    commitText(); finishCurve(); finishPoly(true); finishPolySel(true);
    if (g_dripping) dripsFinish();
    if (g_act.on) actEnd();
}
static void setTool(int t) {
    if (t < 0 || t >= T_COUNT || !TOOL_ICONS[t]) return;
    finishPending();
    if (!isSelTool(t)) selCommit();
    if (t == T_PICKER && g_tool != T_PICKER) g_prevTool = g_tool;
    g_tool = t;
}
// the band just outside a selection's box (24 screen px wide, whatever the zoom) where a drag rotates it
static const int SEL_ROT_BAND = 24;
static bool selRotateZone(float cx, float cy) {
    if (!g_sel.on || g_sel.w <= 0) return false;
    float dx = tmax(tmax((float)g_sel.x - cx, cx - (float)(g_sel.x + g_sel.w)), 0.f), dy = tmax(tmax((float)g_sel.y - cy, cy - (float)(g_sel.y + g_sel.h)), 0.f);
    if (dx <= 0 && dy <= 0) return false;   // inside the box
    float d = sqrtf(dx * dx + dy * dy) * g_zoom / g_scale;
    return d <= SEL_ROT_BAND;
}
static void deselect() { finishPending(); selCommit(); selClearMask(); }

// ---------------------------------------------------------------- document level actions ----------------------------------------------------------------
static std::string docName() { return g_doc.path.empty() ? std::string("untitled") : fileName(g_doc.path); }
static void bombsForget();   // lit bombs and flying rockets belong to the picture they were let off in, not to the next one
static void afterDocChange() { bombsForget(); TS = ToolState();selClearMask(); g_act = Action(); g_zoom = 1; zoomFit(); }
static bool docHasFx() { if (!g_doc.balloons.empty()) return true; for (auto& l : g_doc.layers) for (u32 f : l->fx) if (f & 255) return true; return false; }
static void planesFinishNow();
static std::string g_devSaveName;   // the default name for saving a Dev grab
static bool g_dithAsked = false;   // dithering only applies to saves from the Save As dialog, never a plain Ctrl+S
static bool saveTo(const std::string& path) {
    planesFinishNow(); finishPending(); selCommit();
    struct Keep { DitherSet d = g_dith; Keep() { if (!g_dithAsked) g_dith.mode = 0; } ~Keep() { g_dith = d; } } keepDith;
    std::string err;
    std::string e = fileExt(path);
    g_dith.c1 = g_fg; g_dith.c2 = g_bg;
    std::string dl = g_dith.mode && e != "ggp" ? " - dithered: " + ditherLabel(g_dith) : std::string();
    struct AchSave { bool ok = false, gif, dith; AchSave(bool g, bool d) : gif(g), dith(d) {} ~AchSave() { if (!ok || !g_achTrack || g_aiActing) return; g_achS.n["saves"]++; if (gif) g_achS.n["gifs"]++; if (dith) g_achS.n["dithers"]++; achCheck(); } }
        achSaved(e == "gif" && docAnimated(g_doc), !dl.empty());
    if (e == "gif") {   // an export: the document keeps its own name and stays unsaved
        if (!saveImageFile(path, g_doc, (float)g_fxTime, err)) { msgBox("GGPaint", "Could not save " + fileName(path) + ": " + err); return false; }
        achSaved.ok = true; g_lastDir = fileDir(path); saveConfig();
        toast((docAnimated(g_doc) ? fmt("Saved %s: %d frames at %d fps, loops seamlessly", fileName(path).c_str(), gifFrames(g_gifFps), g_gifFps) : "Saved " + fileName(path) + " (no shader paint, so one frame)") + dl, 6);
        return true;
    }
    if (!saveImageFile(path, g_doc, (float)g_fxTime, err)) { msgBox("GGPaint", "Could not save " + fileName(path) + ": " + err); return false; }
    achSaved.ok = true;
    if (!dl.empty()) {   // a dithered picture is an export too: the document keeps its own name, so Ctrl+S doesn't overwrite a dithered copy
        g_lastDir = fileDir(path); saveConfig(); toast("Saved " + fileName(path) + dl, 6); return true;
    }
    g_doc.path = path; g_doc.modified = false; addRecent(path); g_lastDir = fileDir(path); saveConfig();
    if (e != "ggp" && (g_doc.layers.size() > 1 || docHasFx())) toast("Saved " + fileName(path) + " (flattened; save as .ggp to keep layers and animated paint)", 5);
    else toast("Saved " + fileName(path));
    return true;
}
static void saveAs(std::function<void()> then) {
    std::string def = g_doc.path.empty() ? std::string(docHasFx() || g_doc.layers.size() > 1 ? "untitled.ggp" : "untitled.png") : fileName(g_doc.path);
    if (g_doc.path.empty() && !g_devSaveName.empty() && !g_doc.layers.empty() && g_doc.layers[0]->name.rfind("reference:", 0) == 0) def = g_devSaveName;   // a Dev grab
    std::string dir = g_doc.path.empty() ? g_lastDir : fileDir(g_doc.path);
    pushDialog(new FileDialog(true, dir, def, [then](const std::string& p) { g_dithAsked = true; bool ok = saveTo(p); g_dithAsked = false; if (ok && then) then(); }));
}
// straight to a looping GIF (Save As can also pick GIF as the file type)
static void saveGif() {
    std::string base = g_doc.path.empty() ? std::string("untitled") : fileName(g_doc.path);
    size_t d = base.find_last_of('.'); if (d != std::string::npos) base = base.substr(0, d);
    std::string dir = g_doc.path.empty() ? g_lastDir : fileDir(g_doc.path);
    FileDialog* fd = new FileDialog(true, dir, base + ".gif", [](const std::string& p) { g_dithAsked = true; saveTo(p); g_dithAsked = false; });   /* goochie: the dialog's dither applies here too */
    fd->title = "Save GIF"; pushDialog(fd);
}
static void save(std::function<void()> then) {
    if (g_doc.path.empty()) { saveAs(then); return; }
    if (saveTo(g_doc.path) && then) then();
}
static void confirmDiscard(std::function<void()> then) {
    finishPending();
    if (!g_doc.modified) { then(); return; }
    pushDialog(new MsgDialog("GGPaint", "Save changes to " + docName() + "?", { "Yes", "No", "Cancel" }, [then](int r) {
        if (r == 0) save(then); else if (r == 1) then();
    }));
}
static void openPath(const std::string& p) {
    Doc d; std::string err;
    if (!loadImageFile(p, d, err)) { msgBox("GGPaint", "Could not open " + fileName(p) + ": " + err); g_recent.erase(std::remove(g_recent.begin(), g_recent.end(), p), g_recent.end()); saveConfig(); return; }
    g_doc = d; resetUndo(); afterDocChange(); addRecent(p); g_lastDir = fileDir(p); saveConfig();
    toast(fmt("Opened %s (%d x %d, %d layer%s)", fileName(p).c_str(), d.w, d.h, (int)d.layers.size(), d.layers.size() == 1 ? "" : "s"));
}
static void cmdNew() { confirmDiscard([]() { docNew(800, 600, HEX(0xFFFFFF)); afterDocChange(); }); }
static void cmdOpen() { confirmDiscard([]() { pushDialog(new FileDialog(false, g_lastDir, "", [](const std::string& p) { openPath(p); })); }); }
static void appCanvasSize(int w, int h, bool scale) {
    deselect();
    if (scale) docScale(w, h); else docResizeCanvas(w, h, g_bg);
    clampPan();
}
static void planesFinishNow();
static void cmdUndo() { planesFinishNow(); if (TS.curveStage || TS.polyOn || TS.textOn) { TS.curveStage = 0; TS.polyOn = false; TS.textOn = false; actCancel(); TS.poly.clear(); return; } finishPending(); selCommit(); if (doUndo()) { toast("Undo: " + g_redo.back().what, 1.5); achAdd("undos"); } clampPan(); }
static void cmdRedo() { planesFinishNow(); finishPending(); selCommit(); if (doRedo()) toast("Redo: " + g_undo.back().what, 1.5); clampPan(); }
static void cmdTransform(int op) {   // 0 flip h, 1 flip v, 2 rotate left, 3 rotate right
    finishPending();
    if (g_sel.on) { if (!g_sel.floating) selLift(false, 0); selTransform(op); return; }
    if (op == 0) docFlip(true); else if (op == 1) docFlip(false); else docRotate(op == 3);
    clampPan();
}
// clipboard
static void copySel(bool cut) {
    finishPending();
    Layer& L = activeLayer(); ClipImg c;
    if (g_sel.on) {
        c.w = g_sel.w; c.h = g_sel.h; c.c.assign((size_t)c.w * c.h, 0); c.f.assign((size_t)c.w * c.h, 0);
        if (g_sel.floating) { c.c = g_sel.fc; c.f = g_sel.ff; }
        else for (int y = 0; y < c.h; y++) for (int x = 0; x < c.w; x++) {
            size_t k = (size_t)y * c.w + x, i = (size_t)(g_sel.y + y) * g_doc.w + g_sel.x + x; int m = g_sel.m[k]; if (!m) continue;
            c.c[k] = withA(L.col[i], CA(L.col[i]) * m / 255); c.f[k] = L.fx[i];
        }
    } else { c.w = g_doc.w; c.h = g_doc.h; c.c = L.col; c.f = L.fx; }
    std::vector<u32> flat(c.c.size());
    for (int y = 0; y < c.h; y++) for (int x = 0; x < c.w; x++) { size_t k = (size_t)y * c.w + x; flat[k] = fxEval(c.c[k], c.f[k], x, y, (float)g_fxTime); }
    g_clipb = c;
    if (platClipboardSetImage(flat.data(), c.w, c.h)) g_clipSeq = platClipboardSeq();
    if (cut) {
        if (g_sel.on && g_sel.floating) { std::fill(g_sel.fc.begin(), g_sel.fc.end(), 0u); g_sel.what = "Cut"; selStamp(mkRect(g_sel.x, g_sel.y, g_sel.w, g_sel.h)); selCommit(); selClearMask(); }
        else {
            actBegin("Cut", PM_ERASE); IRect r = g_sel.on ? mkRect(g_sel.x, g_sel.y, g_sel.w, g_sel.h) : mkRect(0, 0, g_doc.w, g_doc.h);
            r = r.clipped(g_doc.w, g_doc.h);
            for (int y = r.y0; y < r.y1; y++) memset(&g_act.covA[(size_t)y * g_doc.w + r.x0], 255, r.w());
            g_act.dirty = r; recompose(r); actEnd(); selClearMask();
        }
    }
    toast(cut ? "Cut" : "Copied", 1.2);
}
static void paste() {
    finishPending();
    std::vector<u32> px; int w = 0, h = 0; ClipImg c;
    if (platClipboardSeq() != g_clipSeq && platClipboardGetImage(px, w, h)) { c.w = w; c.h = h; c.c = px; c.f.assign(px.size(), 0); }
    else c = g_clipb;
    if (!c.w) { toast("Nothing to paste"); return; }
    if (c.w > g_doc.w || c.h > g_doc.h) {
        int nw = tmax(c.w, g_doc.w), nh = tmax(c.h, g_doc.h);
        toast(fmt("The canvas grew to %d x %d to fit the paste", nw, nh)); docResizeCanvas(nw, nh, g_bg);
    }
    int x = tclamp((int)floorf(-g_panX / g_zoom), 0, g_doc.w - 1), y = tclamp((int)floorf(-g_panY / g_zoom), 0, g_doc.h - 1);
    if (g_tool != T_RECTSEL && g_tool != T_FREESEL && g_tool != T_ELLSEL && g_tool != T_POLYSEL) setTool(T_RECTSEL);
    selPasteFloat(c.c, c.f, c.w, c.h, tmax(0, x), tmax(0, y));
}
static void deleteSel() {
    finishPending();
    if (!g_sel.on) return;
    if (g_sel.floating) { std::fill(g_sel.fc.begin(), g_sel.fc.end(), 0u); g_sel.what = "Delete"; selStamp(mkRect(g_sel.x, g_sel.y, g_sel.w, g_sel.h)); selCommit(); selClearMask(); return; }
    actBegin("Delete", PM_ERASE); IRect r = mkRect(g_sel.x, g_sel.y, g_sel.w, g_sel.h).clipped(g_doc.w, g_doc.h);
    for (int y = r.y0; y < r.y1; y++) memset(&g_act.covA[(size_t)y * g_doc.w + r.x0], 255, r.w());
    g_act.dirty = r; recompose(r); actEnd();
}
static void selectAll() { finishPending(); selCommit(); selSetBox(0, 0, g_doc.w, g_doc.h); std::fill(g_sel.m.begin(), g_sel.m.end(), (u8)255); selTrim(); if (!isSelTool(g_tool)) g_tool = T_RECTSEL; }
static void nudge(int dx, int dy) {
    if (!g_sel.on) return; finishPending();
    if (!g_sel.floating) selLift(g_selTransparent, g_bg);
    selMoveTo(g_sel.x + dx, g_sel.y + dy);
}

// ---------------------------------------------------------------- input dialog (rename) ----------------------------------------------------------------
struct InputDialog : Dialog {
    TextField f; std::string label; std::function<void(const std::string&)> done;
    InputDialog(const std::string& t, const std::string& l, const std::string& init, std::function<void(const std::string&)> cb) { title = t; label = l; done = cb; w = 320; h = 130; f.set(init); f.focus = true; f.maxLen = 64; }
    IRect field() const { return mkRect(bx() + 12, by() + 26, w - 24, 21); }
    IRect ok() const { return mkRect(bx() + w - 172, by() + h - 24 - 34, 75, 23); }
    IRect cn() const { return mkRect(bx() + w - 88, by() + h - 24 - 34, 75, 23); }
    void drawBody() override { drawText(bx() + 12, by() + 10, label, C_TEXT); f.draw(field()); drawButton(ok(), "OK", true, true); drawButton(cn(), "Cancel"); }
    void mouseDown(int x, int y, int b, bool dbl) override { if (!b && field().has(x, y)) f.click(field(), x, dbl); }
    void mouseUp(int x, int y, int b) override { if (b) return; if (clickedIn(ok(), x, y)) { closed = true; done(f.text); } else if (clickedIn(cn(), x, y)) cancel(); }
    void key(int k, int mods) override { if (k == K_ESC) cancel(); else if (k == K_ENTER) { closed = true; done(f.text); } else f.key(k, mods); }
    void chr(u32 c) override { f.chr(c); }
};

// ---------------------------------------------------------------- menu ----------------------------------------------------------------
// ---------------------------------------------------------------- Dev mode: grab the UI to edit it ----------------------------------------------------------------
// goochie: Dev in the menu bar, then click anywhere in the window: everything drawn within the circle around that
// spot (backgrounds, bevels and frames, icons, skin bitmaps, text...) opens as a new picture, one layer per element,
// at 1:1 UI pixels and zoomed in. Edit the layers with any tool, Save As .ggp and drop the file in the Discord:
// each layer's name says what it is and where it sits ("toolbox / tool button Brush / skin SK_TOOL_12 22x22 @9,76 22x22"),
// and the hidden bottom layer is the window as it looked.
static bool g_devMode = false, g_devSwallowUp = false;
static int g_devR = 24;
static void drawAll();
static std::string devAssetName(const void* p) {
    static std::vector<std::pair<const void*, std::string>> reg;
    if (reg.empty()) {
#define DEVREG(x) reg.push_back({ (const void*)x, #x });
        DEVREG(IC_FREESEL) DEVREG(IC_RECTSEL) DEVREG(IC_ELLSEL) DEVREG(IC_POLYSEL) DEVREG(IC_ERASER) DEVREG(IC_FILL) DEVREG(IC_GRADIENT) DEVREG(IC_PICKER)
        DEVREG(IC_ZOOM) DEVREG(IC_AIRBRUSH) DEVREG(IC_PENCIL) DEVREG(IC_BRUSH) DEVREG(IC_CALLIG) DEVREG(IC_STAMP) DEVREG(IC_SHADER) DEVREG(IC_TEXT)
        DEVREG(IC_LINE) DEVREG(IC_CURVE) DEVREG(IC_POLYGON) DEVREG(IC_RECT) DEVREG(IC_ELLIPSE) DEVREG(IC_RRECT) DEVREG(IC_BUBBLE) DEVREG(IC_BOMB)
        DEVREG(IC_PIXSORT) DEVREG(IC_DRAIN) DEVREG(IC_PLANE) DEVREG(IC_GRASS) DEVREG(IC_BALL) DEVREG(IC_TREE) DEVREG(IC_POSSESSED) DEVREG(IC_DRIFT)
        DEVREG(IC_PAINTBALL) DEVREG(IC_LASER) DEVREG(IC_RAYS) DEVREG(IC_WIRE) DEVREG(IC_ARROW) DEVREG(IC_BOLT) DEVREG(IC_EYES) DEVREG(IC_FIRE)
        DEVREG(IC_TORCH) DEVREG(IC_LAVA) DEVREG(IC_MARKER) DEVREG(IC_TERMITES) DEVREG(IC_REPLACE) DEVREG(IC_EYE) DEVREG(IC_UP) DEVREG(IC_DOWN)
        DEVREG(IC_PLUS) DEVREG(IC_DUP) DEVREG(IC_TRASH) DEVREG(IC_MERGE)
        DEVREG(SK_APPICON) DEVREG(SK_CAP_MIN) DEVREG(SK_CAP_RESTORE) DEVREG(SK_CAP_CLOSE) DEVREG(SK_OPT_0_0) DEVREG(SK_OPT_0_1) DEVREG(SK_OPT_1_0)
        DEVREG(SK_OPT_1_1) DEVREG(SK_FGBG) DEVREG(SK_FGBG2) DEVREG(SK_STICON1) DEVREG(SK_STICON2)
#undef DEVREG
        for (int i = 0; i < 36; i++) if (SK_TOOL[i]) reg.push_back({ (const void*)SK_TOOL[i], fmt("SK_TOOL_%d (%s)", i, i < T_COUNT ? TOOL_NAMES[i] : "?") });
    }
    for (auto& r : reg) if (r.first == p) return r.second;
    return fmt("(unnamed %p)", p);
}
static void devToggle() {
    g_devMode = !g_devMode;
    LOG("dev mode %s (mouse %d,%d)", g_devMode ? "on" : "off", g_m.x, g_m.y);
    if (g_devMode) achMax("dev", 1);
    toast(g_devMode ? "Dev: click any part of the window to grab everything inside the circle as layers. Mouse wheel sizes the circle, Esc or right-click stops."
                    : "Dev mode off", 8);
}
static void devDrawOverlay() {
    if (!mkRect(0, 0, UW, UH).has(g_m.x, g_m.y)) return;
    noClip();
    int R = g_devR, n = (int)(2 * 3.14159f * R) + 8;
    for (int i = 0; i < n; i++) {
        float a = i * 6.28318f / n; int x = g_m.x + (int)lroundf(cosf(a) * R), y = g_m.y + (int)lroundf(sinf(a) * R);
        pset(x, y, ((i / 3) & 1) ? HEX(0xFF00FF) : HEX(0x000000));
    }
    pset(g_m.x, g_m.y, HEX(0xFF00FF));
    std::string s = fmt("DEV grab r=%d", R); int tx = tmin(g_m.x + R + 4, UW - textWidth(s) - 6), ty = tmax(g_m.y - R - 12, 4);
    fillRect(tx - 2, ty - 3, textWidth(s) + 4, CAP_H + 6, HEX(0xFFFFE0)); rectOutline(tx - 2, ty - 3, textWidth(s) + 4, CAP_H + 6, C_DARK);
    drawText(tx, ty, s, C_TEXT);
}
// grab everything drawn around (cx, cy); returns the picture (empty layers list when nothing is there)
static Doc devGrabDoc(int cx, int cy, int R) {
    const int M = 72;   // small elements touching the circle are taken whole, up to this far outside it
    g_devArea = mkRect(cx - R - M, cy - R - M, 2 * (R + M) + 1, 2 * (R + M) + 1).clipped(UW, UH);
    g_devEls.clear(); g_devCtx.clear(); g_devDepth = 0; g_devCur = -1;
    g_devRec = true; drawAll(); g_devRec = false;
    const IRect A = g_devArea; const int AW = A.w();
    struct Got { int el; IRect bb; size_t n; };
    std::vector<Got> got;
    IRect reg = mkRect(cx - R, cy - R, 2 * R + 1, 2 * R + 1);
    for (int e = 0; e < (int)g_devEls.size(); e++) {
        auto& px = g_devEls[e].px; if (px.empty()) continue;
        IRect bb; bb.x0 = bb.y0 = 1 << 30; bb.x1 = bb.y1 = -(1 << 30); bool touch = false;
        for (auto& p : px) {
            int x = A.x0 + (int)(p.first % AW), y = A.y0 + (int)(p.first / AW);
            bb.x0 = tmin(bb.x0, x); bb.y0 = tmin(bb.y0, y); bb.x1 = tmax(bb.x1, x + 1); bb.y1 = tmax(bb.y1, y + 1);
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= R * R) touch = true;
        }
        got.push_back({ e, bb, px.size() });
        if (touch && bb.w() <= 2 * M && bb.h() <= 2 * M) { reg.x0 = tmin(reg.x0, bb.x0); reg.y0 = tmin(reg.y0, bb.y0); reg.x1 = tmax(reg.x1, bb.x1); reg.y1 = tmax(reg.y1, bb.y1); }
    }
    reg.x0 = tmax(reg.x0, A.x0); reg.y0 = tmax(reg.y0, A.y0); reg.x1 = tmin(reg.x1, A.x1); reg.y1 = tmin(reg.y1, A.y1);
    // everything that draws inside that area comes along (so the layers rebuild it exactly); the rest is dropped
    got.erase(std::remove_if(got.begin(), got.end(), [&](const Got& g) { return g.bb.x1 <= reg.x0 || g.bb.y1 <= reg.y0 || g.bb.x0 >= reg.x1 || g.bb.y0 >= reg.y1; }), got.end());
    Doc d; d.w = reg.w(); d.h = reg.h();
    if (got.empty() || reg.empty()) return d;
    const size_t N = (size_t)d.w * d.h;
    // one layer per element, in drawing order (the first drawn at the bottom)
    struct L1 { std::string name; std::vector<u32> px; size_t n; };
    std::vector<L1> ls;
    for (auto& g : got) {
        L1 l; l.px.assign(N, 0); l.n = 0;
        for (auto& p : g_devEls[g.el].px) {
            int x = A.x0 + (int)(p.first % AW) - reg.x0, y = A.y0 + (int)(p.first / AW) - reg.y0;
            if (x < 0 || y < 0 || x >= d.w || y >= d.h) continue;
            l.px[(size_t)y * d.w + x] = p.second; l.n++;
        }
        if (!l.n) continue;
        l.name = g_devEls[g.el].name + fmt(" @%d,%d %dx%d", g.bb.x0, g.bb.y0, g.bb.w(), g.bb.h());
        ls.push_back(std::move(l));
    }
    // a picture has at most 64 layers: merge neighbours from the same widget, smallest first
    auto ctxOf = [](const std::string& s) { size_t k = s.rfind(" / "); return k == std::string::npos ? std::string() : s.substr(0, k); };
    while (ls.size() > 62) {
        int best = -1; size_t bestN = (size_t)-1; bool bestSame = false;
        for (int i = 0; i + 1 < (int)ls.size(); i++) {
            bool same = ctxOf(ls[i].name) == ctxOf(ls[i + 1].name); size_t n = ls[i].n + ls[i + 1].n;
            if ((same && !bestSame) || (same == bestSame && n < bestN)) { best = i; bestN = n; bestSame = same; }
        }
        L1& a = ls[best]; L1& b = ls[best + 1];
        for (size_t k = 0; k < N; k++) if (b.px[k]) a.px[k] = b.px[k];
        a.n += b.n; a.name = (a.name + " + " + b.name).substr(0, 400);
        ls.erase(ls.begin() + best + 1);
    }
    LayerP ref = std::make_shared<Layer>();
    ref->name = fmt("reference: the window as it looked, not an asset @%d,%d %dx%d (window %dx%d, interface size %.2f)", reg.x0, reg.y0, d.w, d.h, UW, UH, g_scale);
    ref->col.assign(N, 0); ref->fx.assign(N, 0); ref->visible = false;
    for (int y = 0; y < d.h; y++) for (int x = 0; x < d.w; x++) ref->col[(size_t)y * d.w + x] = g_ui[(size_t)(reg.y0 + y) * UW + reg.x0 + x];
    ref->gpuDirty = mkRect(0, 0, d.w, d.h);
    d.layers.push_back(ref);
    for (auto& l : ls) { LayerP L = std::make_shared<Layer>(); L->name = l.name; L->col = std::move(l.px); L->fx.assign(N, 0); L->gpuDirty = mkRect(0, 0, d.w, d.h); d.layers.push_back(L); }
    d.active = (int)d.layers.size() - 1;
    g_devEls.clear(); g_devEls.shrink_to_fit();
    return d;
}
static void devGrab(int cx, int cy) {
    std::shared_ptr<Doc> d = std::make_shared<Doc>(devGrabDoc(cx, cy, g_devR));
    g_devMode = false;
    g_dialogs.clear();   // a grabbed dialog closes (as if cancelled) before the picture opens
    if (d->layers.empty()) { toast("Dev: nothing drawn there", 4); return; }
    std::string nm = fmt("ui_edit_%d_%d.ggp", cx, cy);
    confirmDiscard([d, nm]() {
        g_doc = *d; g_doc.path = ""; g_doc.modified = false; resetUndo(); afterDocChange();
        float f = tmin((viewW() - 6 * g_scale) / g_doc.w, (viewH() - 6 * g_scale) / g_doc.h), z = ZOOMS[0];
        for (float q : ZOOMS) if (q <= f + 1e-4f && q <= 16.f) z = q;
        g_zoom = z; g_panX = g_panY = 0; clampPan();
        g_devSaveName = nm;
        toast(fmt("Dev: grabbed %d pieces as layers (the hidden bottom one is the reference). Edit them, then Save As %s and drop it in the Discord.", (int)g_doc.layers.size() - 1, nm.c_str()), 10);
    });
}
static bool menuEnabled(int id) {
    if (id == M_UNDO) return !g_undo.empty() || TS.curveStage || TS.polyOn || TS.textOn;
    if (id == M_REDO) return !g_redo.empty();
    if (id == M_PRINT) return false;
    return true;
}
static void runMenu(int id) {
    switch (id) {
    case M_NEW: cmdNew(); break;
    case M_OPEN: cmdOpen(); break;
    case M_RECENT: g_recentOpen = !g_recentOpen; break;
    case M_SAVE: finishPending(); save(nullptr); break;
    case M_SAVEAS: finishPending(); saveAs(nullptr); break;
    case M_SAVEGIF: finishPending(); saveGif(); break;
    case M_UNDO: cmdUndo(); break;
    case M_REDO: cmdRedo(); break;
    case M_FLIPH: cmdTransform(0); break;
    case M_FLIPV: cmdTransform(1); break;
    case M_ROTL: cmdTransform(2); break;
    case M_ROTR: cmdTransform(3); break;
    case M_OPTIONS: pushDialog(new OptionsDialog()); break;
    case M_HELP: pushDialog(new MsgDialog("Help", HELP_TEXT, { "OK" }, nullptr, 560)); break;
    case M_ACH: pushDialog(new AchDialog()); break;
    case M_AI: aiOpenDialog(); break;
    case M_DEV: devToggle(); break;
    }
}
static IRect recentItem(int i) { IRect m = g_menu[2].r; return mkRect(m.x0, m.y1 + 2 + i * 18, 420, 18); }
static IRect recentBox() { int n = tmax(1, (int)g_recent.size()); IRect m = g_menu[2].r; return mkRect(m.x0 - 2, m.y1, 424, n * 18 + 6); }

// ---------------------------------------------------------------- drawing ----------------------------------------------------------------
// goochie: the shader wells show your own foreground (and background) colour, whatever it is; it used to swap in a
// made-up colour whenever the foreground was dark, grey or white. Only a see-through foreground gets a stand-in.
static u32 fxPreviewBase(int id) {
    if (CA(g_fg)) return withA(g_fg, 255);
    if (id >= 32) return hsv2rgbU(fmodf(id * 0.61803f, 1.f), 0.75f, 1.f);
    static const u32 def[32] = { 0, 0xFF0000, 0xFF0000, 0x2060FF, 0xFF0000, 0xFFC000, 0xFF6000, 0xFF2080, 0x80FF80, 0x0080FF, 0xFF0000, 0x00A0FF, 0xE0A020, 0x20FF60, 0xFF4000, 0xA0C0FF, 0xFF00FF, 0x00FFFF, 0x00FF80,
        0xFF20C0, 0xFF0000, 0x8090B0, 0x3060C0, 0x4080FF, 0xFF8000, 0x2090FF, 0xFF0080, 0x6A7A3A, 0xE01030, 0xFF2040, 0x2080C0, 0xFF6020 };
    return HEX(def[id]);
}
static UBOData g_ubo; static int g_nsw = 0;
static const int PREVIEW_MAG = 4;   // the preview box draws the pattern 4x
static const int MAX_SWATCHES = 80;   // matches Sw sw[80] in shaders/screen.frag (shader row + pattern row + preview box)
static void addSwatch(const IRect& r, int id, u32 base, int pat = 0, int mag = 1) {
    if (g_nsw >= MAX_SWATCHES || id <= 0) return;
    IRect c = r; c.x0 = tmax(c.x0, 0); c.x1 = tmin(c.x1, UW); if (c.empty()) return;
    fillRect(r.x0, r.y0, r.w(), r.h(), 0);
    g_ubo.swScale[g_nsw] = (float)mag;
    auto& s = g_ubo.sw[g_nsw++];
    s.rect[0] = (float)r.x0 * g_scale; s.rect[1] = (float)r.y0 * g_scale; s.rect[2] = (float)r.x1 * g_scale; s.rect[3] = (float)r.y1 * g_scale;
    s.info[0] = (float)id + (float)(fxPack2(id, 0, g_bg) >> 8) * 256.f;   /* two-colour paints carry the background colour too */ s.info[1] = CR(base) / 255.f + (fxs::fxScrollId(id) ? 2.f * pat : 0.f); s.info[2] = CG(base) / 255.f; s.info[3] = CB(base) / 255.f;
}
static void drawPatternSwatch(const IRect& r, int p, u32 a, u32 b) {
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) pset(x, y, (PATTERNS[p][(y - r.y0) & 7] >> (7 - ((x - r.x0) & 7)) & 1) ? a : b);
}
// what painting looks like now: pattern p in the foreground / background colour, with the shader (if any) on the
// pattern's dots, exactly like paintAt. The shader shows through a hole in the UI (addSwatch), the gaps are drawn over it.
// mag: the pattern drawn that many times bigger (the big preview box)
static void drawPaintSwatch(const IRect& r, int p, int fx, int mag = 1) {
    u32 a = withA(g_fg, 255), b = withA(g_bg, 255);
    if (fxs::fxScrollId(fx)) { addSwatch(r, fx, g_fg, p, mag); return; }   // the GPU slides the pattern itself
    if (fx) addSwatch(r, fx, g_fg);
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) {
        bool bit = p == 0 || (PATTERNS[p][((y - r.y0) / mag) & 7] >> (7 - (((x - r.x0) / mag) & 7)) & 1);
        if (!bit) pset(x, y, b); else if (!fx) pset(x, y, a);
    }
}
// a scrolling-pattern well: a black arrow on white pointing the way the pattern slides
static void drawScrollArrow(const IRect& r, int id) {
    fxs::vec2 d = fxs::fxScrollShift(id, 0.2f);   // one step in: the direction (each axis -1, 0 or 1)
    float dx = d.x, dy = d.y, n = sqrtf(dx * dx + dy * dy); if (n <= 0) return; dx /= n; dy /= n;
    float cx = r.x0 + r.w() / 2.f, cy = r.y0 + r.h() / 2.f;
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) {
        float px = x + 0.5f - cx, py = y + 0.5f - cy, u = px * dx + py * dy, v = fabsf(-px * dy + py * dx);
        bool shaft = u >= -10.f && u <= 1.f && v <= 2.f, head = u >= 0.f && u <= 10.f && v <= (10.f - u) * 0.85f;
        pset(x, y, shaft || head ? C_DARK : C_WHITE);
    }
}
static void drawNoSymbol(const IRect& c) {   // white with a red slash: "none"
    fillRect(c.x0 + 2, c.y0 + 2, 28, 28, C_WHITE);
    for (int k = 0; k < 24; k++) for (int t = 0; t < 2; t++) pset(c.x0 + 4 + k + t, c.y0 + 27 - k, HEX(0xE00000));
}
static void drawCheckerSwatch(const IRect& r, u32 c) {   // a colour that may be see-through
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) {
        u32 k = (((x - r.x0) >> 2) + ((y - r.y0) >> 2)) & 1 ? HEX(0xC0C0C0) : HEX(0xFFFFFF); int a = CA(c);
        pset(x, y, RGBA((CR(c) * a + CR(k) * (255 - a)) / 255, (CG(c) * a + CG(k) * (255 - a)) / 255, (CB(c) * a + CB(k) * (255 - a)) / 255));
    }
}
static void drawTitle() {
    drawTitleFill(LY.title);
    drawAppIcon(4, 4);
    std::string s = (g_doc.modified ? "*" : "") + docName() + " - GGPaint";
    g_bold = true; drawText(24, 8, fitText(s, LY.capMin.x0 - 30), C_WHITE); g_bold = false;   // title bars bold, the rest regular
    IRect bs[3] = { LY.capMin, LY.capMax, LY.capClose };
    for (int i = 0; i < 3; i++) {
        IRect b = bs[i]; bool dn = pressedIn(b);
        fillRect(b.x0, b.y0, b.w(), b.h(), C_FACE);
        if (dn) bevelPressed(b.x0, b.y0, b.w(), b.h()); else bevelRaised(b.x0, b.y0, b.w(), b.h());
        drawCaptionGlyph(b.x0 + (dn ? 1 : 0), b.y0 + (dn ? 1 : 0), i, platIsMaximized());
    }
}
static void drawMenu() {
    for (int i = 0; i < NMENU; i++) {
        const MenuItem& m = g_menu[i];
        DEV_CTX(m.id == M_SEP ? std::string("menu separator") : std::string("menu ") + m.label);
        if (m.id == M_SEP) { DEV_EL("separator"); vline(m.r.x0, m.r.y0, m.r.h(), C_SHADOW); vline(m.r.x0 + 1, m.r.y0, m.r.h(), C_WHITE); continue; }
        bool en = menuEnabled(m.id), open = m.id == M_RECENT && g_recentOpen;
        bool hot = en && hovering(m.r) && !topDialog(), dn = open || (hot && g_m.down[0] && m.r.has(g_m.pressX, g_m.pressY));
        if (dn) bevelThin(m.r.x0, m.r.y0, m.r.w(), m.r.h(), true); else if (hot) bevelThin(m.r.x0, m.r.y0, m.r.w(), m.r.h(), false);
        if (m.id == M_AI && aiLamp()) fillRect(m.r.x1 - 5, 27, 4, 4, aiLamp() == 2 ? HEX(0xE0A000) : HEX(0x00A000));   /* green: listening, yellow: working */
        drawText(m.tx + (dn ? 1 : 0), 27 + (dn ? 1 : 0), m.label,en ? C_TEXT : C_GRAYTEXT);   // concept: caps at y 27, disabled = plain 808080
    }
}
// ---- spray can overspray: a strip at the bottom of the right options box; click or drag to set 0..100 ----
static IRect oversprayBar() { return mkRect(LY.optB.x0 + (LY.optB.w() - 41) / 2, LY.optB.y0 + 44, 41, 19); }
static void oversprayAt(int mx) { IRect b = oversprayBar(); g_overspray = tclamp((int)lroundf((mx - (b.x0 + 1)) * 100.f / (b.w() - 3)), 0, 100); }
static void drawOverspray(const IRect& b) {
    fillRect(b.x0, b.y0, b.w(), b.h(), C_WHITE); bevelSunken(b.x0, b.y0, b.w(), b.h());
    // a little preview: a solid dot on the left with its mist thinning out to the right, as far as the setting
    int iw = b.w() - 4, ih = b.h() - 4, x0 = b.x0 + 2, y0 = b.y0 + 2, cy = y0 + ih / 2;
    float reach = (iw - 6) * g_overspray / 100.f;
    for (int y = 0; y < ih; y++) for (int x = 0; x < iw; x++) {
        float dx = (float)x, dy = (float)(y - ih / 2);
        if (dx < 6 && (dx - 1) * (dx - 1) * 0.6f + dy * dy < 30) { pset(x0 + x, y0 + y, C_DARK); continue; }
        float u = (dx - 5) / tmax(1.f, reach); if (u >= 1 || u < 0) continue;
        u32 hsh = (u32)(x * 374761393u + y * 668265263u); hsh = (hsh ^ (hsh >> 13)) * 1274126177u; float r = (hsh & 1023) / 1023.f;
        float p = (1 - u) * (1 - u) * 0.75f * (1.f - fabsf(dy) / (ih * 0.6f));
        if (r < p) pset(x0 + x, y0 + y, C_DARK);
    }
    int mx = b.x0 + 1 + (int)lroundf(g_overspray * (b.w() - 3) / 100.f);
    vline(mx, b.y0 + 1, b.h() - 2, HEX(0xFF0000)); (void)cy;
}
// a cap's little sample stroke: a short sweep with its shape, edge and a touch of mist
static void optBg(const IRect& r, bool on);
static void drawCapPreview(const IRect& r, int cap, bool on) {
    optBg(r, on); const SprayCap& C = SPRAY_CAPS[cap];
    u32 ink = on ? C_WHITE : C_DARK; float R = 4.5f * C.rScale, ca = cosf(-C.ang), sa = sinf(-C.ang);
    float cy = r.y0 + r.h() / 2.f, xa = r.x0 + 12.f, xb = r.x1 - 12.f;
    for (int y = r.y0 + 1; y < r.y1 - 1; y++) for (int x = r.x0 + 2; x < r.x1 - 2; x++) {
        float best = 1e9f;
        for (float sx = xa; sx <= xb; sx += 1.f) {
            float dx = x + .5f - sx, dy = y + .5f - cy, qx = (dx * ca - dy * sa) / C.sx, qy = (dx * sa + dy * ca) / C.sy;
            best = tmin(best, sqrtf(qx * qx + qy * qy) / R);
        }
        u32 h = (u32)(x * 374761393u + y * 668265263u + cap * 97u); h = (h ^ (h >> 13)) * 1274126177u; float rr = (h & 1023) / 1023.f;
        float p = best < 1 - C.soft ? 1.f : best < 1 ? (C.soft > 0 ? (1 - best) / C.soft * 0.8f : 1.f) : 0.35f * C.os * tmax(0.f, 1 - (best - 1) / 0.8f);
        if (rr < p) pset(x, y, ink);
    }
}
// ---- the two options boxes under the toolbox (concept: 47 x 66 at (8, 282) and (61, 282)) ----
struct OptItem { IRect r; bool on; std::function<void(const IRect&, bool)> draw; std::function<void()> click; std::string hint; };
static void optBg(const IRect& r, bool on) { if (on) fillRect(r.x0, r.y0, r.w(), r.h(), C_OPTSEL); }
static void optText(const IRect& r, const std::string& s, bool on) { optBg(r, on); drawTextCentered(r.x0, r.y0, r.w(), r.h(), s, on ? C_WHITE : C_TEXT); }
static int g_sizeLo = 1, g_sizeHi = 200;   // the current tool's size limits, as its options box's - / + buttons have them
static std::vector<OptItem> buildOptions() {
    std::vector<OptItem> v;
    // the controls keep the concept's 45 x 64, centred in the (wider) boxes
    const int ax = LY.optA.x0 + (LY.optA.w() - 45) / 2, bx = LY.optB.x0 + (LY.optB.w() - 45) / 2, y0 = LY.optA.y0 + 1, IW = 45, IH = 64;
    auto row = [&](int x, int n, int k) { int h = IH / n; return mkRect(x, y0 + k * h, IW, h); };
    int* sz = toolSizePtr(g_tool);
    // a column of size presets: dots, squares (eraser) or bars (line widths)
    auto presets = [&](int x, std::vector<int> vals, int kind) {
        int n = (int)vals.size();
        for (int k = 0; k < n; k++) {
            int val = vals[k];
            v.push_back({ row(x, n, k), *sz == val, [val, kind](const IRect& r, bool on) {
                optBg(r, on); u32 c = on ? C_WHITE : C_DARK; int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
                if (kind == 2) { int t = tmin(val, r.h() - 4); fillRect(r.x0 + 7, cy - t / 2, r.w() - 14, t, c); }
                else if (kind == 1) { int s = tmin(val, r.h() - 4); fillRect(cx - s / 2, cy - s / 2, s, s, c); }
                else { float rr = tmin(val, r.h() - 3) / 2.f; for (int y = -8; y <= 8; y++) for (int x = -8; x <= 8; x++) if ((x + .5f) * (x + .5f) + (y + .5f) * (y + .5f) <= rr * rr + .3f) pset(cx + x, cy + y, c); }
            }, [val]() { *toolSizePtr(g_tool) = val; }, fmt("Size %d", val) });
        }
    };
    // a number with - / + under it
    g_sizeLo = 1; g_sizeHi = 200;
    auto adjust = [&](int x, int* p, int lo, int hi, const char* what) {
        if (p == toolSizePtr(g_tool)) { g_sizeLo = lo; g_sizeHi = hi; }   // the mouse wheel keeps to the same limits
        v.push_back({ mkRect(x, y0, IW, 20), false, [p](const IRect& r, bool) { drawTextCentered(r.x0, r.y0, r.w(), r.h(), std::to_string(*p), C_TEXT); }, nullptr, what });
        // goochie: styled like the layer panel's buttons (21 x 21 toolbox-style buttons with an icon, touching)
        v.push_back({ mkRect(x + 1, y0 + 20, 21, 21), false, [](const IRect& r, bool) { drawIconButton(r, IC_MINUS); }, [p, lo]() { *p = tmax(lo, *p - (*p > 20 ? 5 : 1)); }, std::string(what) + ": smaller" });
        v.push_back({ mkRect(x + 22, y0 + 20, 21, 21), false, [](const IRect& r, bool) { drawIconButton(r, IC_PLUS); }, [p, hi]() { *p = tmin(hi, *p + (*p >= 20 ? 5 : 1)); }, std::string(what) + ": bigger" });
    };
    // a column of pattern / shader scales (1x..4x), each showing the picked pattern (or a checker) at that size
    auto scales = [&](int x) {
        for (int k = 0; k < 4; k++) {
            int sc = k + 1;
            v.push_back({ row(x, 4, k), g_fxScale == sc, [sc](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int pat = g_pattern ? g_pattern : 22;
                IRect s = mkRect(r.x0 + 4, r.y0 + 2, r.w() - 8, r.h() - 4);
                for (int y = 0; y < s.h(); y++) for (int xx = 0; xx < s.w(); xx++)
                    if (PATTERNS[pat][(y / sc) & 7] >> (7 - ((xx / sc) & 7)) & 1) pset(s.x0 + xx, s.y0 + y, ink);
            }, [sc]() { g_fxScale = sc; }, fmt("Pattern and shader scale %dx", sc) });
        }
    };
    auto smoothItem = [&](int x) {
        v.push_back({ mkRect(x, y0 + 42, IW, 22), g_smooth, [](const IRect& r, bool on) { optText(r, "AA", on); }, []() { g_smooth = !g_smooth; }, "Smooth (anti-aliased) edges" });
    };
    if (isSelTool(g_tool)) {
        for (int k = 0; k < 2; k++)
            v.push_back({ mkRect(ax, y0 + 1 + k * 32, IW, 29), g_selTransparent == (k == 1), [k](const IRect& r, bool on) { optBg(r, on); blitKeyed(r.x0, r.y0, k ? SK_OPT_0_1 : SK_OPT_0_0, 45, 29); },
                          [k]() { g_selTransparent = k == 1; }, k ? "Transparent: the background color is see-through when the selection moves" : "Opaque: the selection moves with its background" });
        return v;
    }
    switch (g_tool) {
    case T_BRUSH:   // AA and the hatch button share the bottom row; the hatch button cycles solid / hatched / cross-hatched
        scales(ax); adjust(bx, sz, 1, 200, "Size");
        v.push_back({ mkRect(bx, y0 + 42, 22, 22), g_smooth, [](const IRect& r, bool on) { optText(r, "AA", on); }, []() { g_smooth = !g_smooth; }, "Smooth (anti-aliased) edges" });
        v.push_back({ mkRect(bx + 23, y0 + 42, 22, 22), g_brushHatch != 0, [](const IRect& r, bool on) {
            optBg(r, on); u32 ink = on ? C_WHITE : C_DARK;
            for (int y = 3; y < r.h() - 3; y++) for (int x = 3; x < r.w() - 3; x++) {
                bool a = ((x + y) % 5) == 0, b = ((x - y + 40) % 5) == 0;
                if (g_brushHatch == 2 ? (a || b) : a) pset(r.x0 + x, r.y0 + y, ink);
            }
        }, []() { g_brushHatch = (g_brushHatch + 1) % 3; }, "Hatch: the brush paints in hand-drawn ink lines (click: solid / hatched / cross-hatched; the scale on the left spaces them out)" });
        break;
    case T_PENCIL:   // normal / pixel perfect, each showing a little hand-drawn staircase as it would come out
        for (int k = 0; k < 2; k++)
            v.push_back({ mkRect(ax, y0 + 1 + k * 32, IW, 29), g_pencilPP == (k == 1), [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK;
                static const int st[][2] = { {0,6},{1,6},{1,5},{2,5},{2,4},{3,4},{3,3},{4,3},{4,2},{5,2},{5,1},{6,1},{6,0} };
                for (auto& p : st) {
                    if (k == 1 && (p[0] + p[1]) % 2 == 1 && p[0] < 7) continue;   /* the doubled corners, taken out */
                    fillRect(r.x0 + 6 + p[0] * 4, r.y0 + 1 + p[1] * 4, 3, 3, ink);
                }
            }, [k]() { g_pencilPP = k == 1; }, k ? "Pixel perfect: no doubled-up corners in freehand lines, a clean 1 px staircase (like Aseprite)" : "Normal pencil: every pixel the mouse passes over" });
        break;
    case T_CALLIG: case T_STAMP: scales(ax); adjust(bx, sz, 1, 200, "Size"); if (g_tool != T_CALLIG) smoothItem(bx); break;
    case T_TWIRL:
        for (int k = 0; k < 2; k++)   // clockwise / counter-clockwise: a circling arrow
            v.push_back({ mkRect(ax + k * 23, y0, 22, 32), g_twirlCCW == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; float cx = r.x0 + r.w() / 2.f, cy = r.y0 + r.h() / 2.f, rr = 7.f;
                for (int i = 0; i <= 40; i++) { float a = -1.2f + i / 40.f * 4.9f; pset((int)lroundf(cx + cosf(a) * rr), (int)lroundf(cy + sinf(a) * rr), ink); }
                float ea = k ? -1.2f : 3.7f, ex = cx + cosf(ea) * rr, ey = cy + sinf(ea) * rr, tx = -sinf(ea) * (k ? -1.f : 1.f), ty = cosf(ea) * (k ? -1.f : 1.f);
                for (int s = 1; s <= 3; s++) { pset((int)lroundf(ex - tx * s + ty * s), (int)lroundf(ey - ty * s - tx * s), ink); pset((int)lroundf(ex - tx * s - ty * s), (int)lroundf(ey - ty * s + tx * s), ink); }
            }, [k]() { g_twirlCCW = k; }, k ? "Twirl counter-clockwise" : "Twirl clockwise" });
        for (int k = 0; k < 3; k++)   // speed: 1, 2 or 3 little swirl rings
            v.push_back({ mkRect(ax + k * 15, y0 + 34, 15, 30), g_twirlSpeed == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; float cx = r.x0 + r.w() / 2.f, cy = r.y0 + r.h() / 2.f;
                for (int ring = 0; ring <= k; ring++) { float rr = 2.f + ring * 2.f; for (int i = 0; i < 24; i++) { float a = i / 24.f * 6.2831853f; if (i % 6 == 5) continue; pset((int)lroundf(cx + cosf(a) * rr), (int)lroundf(cy + sinf(a) * rr), ink); } }
            }, [k]() { g_twirlSpeed = k; }, k == 0 ? "Twirl slowly" : k == 1 ? "Twirl at a steady speed" : "Twirl fast" });
        adjust(bx, sz, 4, 600, "Radius"); smoothItem(bx); break;
    case T_ERASER: presets(ax, { 4, 6, 8, 10 }, 1); adjust(bx, sz, 1, 200, "Size"); break;
    case T_AIRBRUSH:
        for (int k = 0; k < SPRAY_CAP_COUNT; k++)
            v.push_back({ row(ax, SPRAY_CAP_COUNT, k), g_sprayCap == k, [k](const IRect& r, bool on) { drawCapPreview(r, k, on); },
                          [k]() { g_sprayCap = k; }, SPRAY_CAPS[k].hint });
        adjust(bx, sz, 2, 200, "Size");
        v.push_back({ oversprayBar(), false, [](const IRect& r, bool) { drawOverspray(r); }, nullptr, fmt("Overspray %d%%: drag to change how much mist lands around the spray", g_overspray) });
        break;
    case T_MARKER: scales(ax); adjust(bx, sz, 1, 200, "Size"); break;
    case T_BOMB:
        for (int k = 0; k < 4; k++) {
            static const int bs[4] = { 40, 120, 200, 400 }; int val = bs[k], n = bombCount(val);
            v.push_back({ row(ax, 4, k), g_bombSize == val, [k](const IRect& r, bool on) {
                optBg(r, on); u32 c = on ? C_WHITE : C_DARK;   // a little round pile with as many dots as bombs
                for (auto& s : bombRings(bombCount(bs[k]), 4.2f, 0)) fillRect(r.x0 + r.w() / 2 - 1 + (int)lroundf(s.x), r.y0 + r.h() / 2 - 1 + (int)lroundf(s.y), 3, 3, c);
            }, [val]() { g_bombSize = val; }, fmt(n == 1 ? "Blast %d px across, %d bomb" : "Blast %d px across, a pile of %d bombs", val, n) });
        }
        adjust(bx, sz, 10, 600, "Blast size"); break;
    case T_SHADER: scales(ax); adjust(bx, sz, 1, 200, "Size"); break;
    case T_PIXSORT:
        for (int k = 0; k < 4; k++)   // sort direction: an arrow over a little dark-to-light ramp
            v.push_back({ row(ax, 4, k), g_sortDir == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
                float dx = k == 0 ? 1.f : k == 2 ? -1.f : 0.f, dy = k == 1 ? 1.f : k == 3 ? -1.f : 0.f;
                for (int t = -7; t <= 7; t++) { int g = (t + 7) * 255 / 14; fillRect(cx + (int)(dx * t * 1.4f) - (dy != 0 ? 2 : 0), cy + (int)(dy * t * 0.5f) - (dx != 0 ? 2 : 0), dy != 0 ? 5 : 2, dx != 0 ? 5 : 1, RGBA(g, g, g)); }
                int hx = cx + (int)(dx * 13), hy = cy + (int)(dy * 5);
                for (int s = 0; s < 4; s++) { pset(hx - (int)(dx * s) - (int)(dy * s), hy - (int)(dy * s) - (int)(dx * s), ink); pset(hx - (int)(dx * s) + (int)(dy * s), hy - (int)(dy * s) + (int)(dx * s), ink); }
            }, [k]() { g_sortDir = k; }, k == 0 ? "Sort rows: dark on the left, light on the right" : k == 1 ? "Sort columns: dark at the top, light at the bottom"
                                         : k == 2 ? "Sort rows: dark on the right, light on the left" : "Sort columns: dark at the bottom, light at the top" });
        adjust(bx, &g_sortThresh, 0, 255, "Threshold (only pixels at least this bright get sorted)"); break;
    case T_DRAIN: presets(ax, { 8, 16, 32, 64 }, 0); adjust(bx, sz, 2, 200, "Size"); break;
    case T_PLANE: scales(ax); adjust(bx, sz, 2, 80, "Contrail"); break;   // like the other brushes: pattern / shader scale, size
    case T_DRIFT:
        for (int k = 0; k < 3; k++)   // tires: ice (a snowflake-ish star), drift (a worn tread), sticky (a deep tread)
            v.push_back({ row(ax, 3, k), g_driftGrip == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
                if (k == 0) { for (int t = -5; t <= 5; t++) { pset(cx + t, cy, ink); pset(cx, cy + t * 3 / 5, ink); pset(cx + t * 7 / 10, cy + t * 3 / 5, ink); pset(cx - t * 7 / 10, cy + t * 3 / 5, ink); } }
                else { fillRect(cx - 12, cy - 6, 24, 13, ink); u32 bg = on ? C_OPTSEL : HEX(0xC0C0C0);
                       for (int s = 0; s < 6; s++) { int x = cx - 10 + s * 4; if (k == 2) fillRect(x, cy - 5, 2, 11, bg); else fillRect(x, cy - 1 + (s & 1) * 2, 2, 1, bg); } }
            }, [k]() { g_driftGrip = k; }, DRIFT_GRIP_NAMES[k] });
        adjust(bx, sz, 20, 300, "Car size"); break;
    case T_PAINTBALL:
        for (int k = 0; k < 3; k++)   // fire mode: one ball, a stream of balls, a spread
            v.push_back({ row(ax, 3, k), g_pbMode == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
                auto dot = [&](int x, int y, int rr) { for (int yy = -rr; yy <= rr; yy++) for (int xx = -rr; xx <= rr; xx++) if (xx * xx + yy * yy <= rr * rr + rr) pset(x + xx, y + yy, ink); };
                if (k == 0) dot(cx, cy, 3);
                else if (k == 1) { dot(cx - 11, cy, 2); dot(cx - 3, cy, 2); dot(cx + 5, cy, 2); dot(cx + 13, cy, 1); }
                else { dot(cx - 8, cy - 4, 1); dot(cx - 1, cy + 4, 2); dot(cx + 6, cy - 3, 1); dot(cx + 10, cy + 3, 1); dot(cx - 11, cy + 3, 1); }
            }, [k]() { g_pbMode = k; }, PB_MODE_NAMES[k] });
        adjust(bx, sz, 4, 200, "Splat size"); break;
    case T_LASER:
        for (int k = 0; k < 2; k++)   // a beam bouncing inside a box; a beam bouncing between dark walls
            v.push_back({ row(ax, 2, k), g_laserWalls == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK, beam = HEX(0xFF2020); int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
                if (k == 0) {
                    for (int x = -14; x <= 14; x++) { pset(cx + x, cy - 9, ink); pset(cx + x, cy + 9, ink); }
                    for (int t = 0; t <= 18; t++) { pset(cx - 12 + t, cy + 8 - t * 16 / 18, beam); pset(cx + 6 + t / 3, cy - 8 + t * 16 / 18, beam); }
                } else {
                    fillRect(cx - 14, cy - 9, 3, 19, ink); fillRect(cx + 12, cy - 9, 3, 19, ink);
                    for (int t = 0; t <= 22; t++) { int x = cx - 11 + t; pset(x, cy - 7 + (t < 11 ? t : 22 - t), beam); pset(x, cy + 1 + (t < 11 ? t / 2 : (22 - t) / 2), beam); }
                }
            }, [k]() { g_laserWalls = k; }, LASER_WALL_NAMES[k] });
        adjust(bx, sz, 1, 40, "Beam width"); break;
    case T_RAYS:
        adjust(ax, &g_rayStrength, 5, 100, "Brightness %");
        v.push_back({ mkRect(ax, y0 + 42, IW, 22), false, [](const IRect& r, bool) {   /* the tilt, as a little slanted beam */
            optBg(r, false); float a = g_rayAngle * 0.01745329f; int cx = r.x0 + r.w() / 2, top = r.y0 + 2;
            for (int t = 0; t < r.h() - 4; t++) for (int w = -1; w <= 1; w++) pset(cx + (int)lroundf(sinf(a) / cosf(a) * t) + w + t / 6 * w, top + t, HEX(0xFFE060));
        }, nullptr, "Tilt (turn the mouse wheel over the picture)" });
        adjust(bx, sz, 4, 400, "Widest ray"); break;
    case T_EYES:
        for (int k = 0; k < 2; k++)   // back and forth (an eye with a pupil and a swinging arc), round and round (a circling arrow)
            v.push_back({ row(ax, 2, k), g_eyeMode == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
                for (int y = -10; y <= 10; y++) for (int x = -10; x <= 10; x++) {
                    float d = sqrtf((float)(x * x + y * y)); if (d > 10.5f) continue;
                    pset(cx + x, cy + y, d > 9.f ? HEX(0x000000) : HEX(0xFFFFFF));
                }
                int px = k == 0 ? 0 : 3, py = k == 0 ? 3 : -3;
                for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) if (x * x + y * y <= 17) pset(cx + px + x, cy + py + y, HEX(0x000000));
                if (k == 0) for (int s = 0; s < 4; s++) { pset(cx - 16 + s, cy + 3 - s, ink); pset(cx - 16 + s, cy + 3 + s, ink); pset(cx + 16 - s, cy + 3 - s, ink); pset(cx + 16 - s, cy + 3 + s, ink); }   /* < eye > */
                else {   /* a circling arrow */
                    for (int i = 0; i < 24; i++) { float a = i / 24.f * 5.f + 0.9f; pset(cx + 16 + (int)lroundf(cosf(a) * 4), cy + (int)lroundf(sinf(a) * 4), ink); }
                    pset(cx + 19, cy + 1, ink); pset(cx + 21, cy + 1, ink); pset(cx + 20, cy + 2, ink);
                }
            }, [k]() { g_eyeMode = k; }, EYE_MODE_NAMES[k] });
        adjust(bx, sz, 4, 126, "Eye size"); break;
    case T_BALLOON:
        adjust(bx, sz, 8, 300, "Balloon size"); break;
    case T_NEON:
        adjust(ax, &g_neonSpeed, 0, 10, "Flicker speed, 0 (steady light) to 10 (frantic)");
        v.push_back({ mkRect(ax, y0 + 42, IW, 22), g_neonBad != 0, [](const IRect& r, bool on) {   /* a glowing wave with a dead stretch in it */
            optBg(r, on); int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2;
            for (int pass = 0; pass < 2; pass++) for (int x = -14; x <= 14; x++) {
                int y = (int)lroundf(sinf(x * 0.42f) * 5.f); bool dead = x > -4 && x < 7;
                if (!pass) fillRect(cx + x - 1, cy + y - 2, 3, 5, dead ? HEX(0x606060) : HEX(0xFF30B0));
                else fillRect(cx + x, cy + y - 1, 1, 2, dead ? HEX(0x909090) : HEX(0xFFFFFF));
            }
        }, []() { g_neonBad = !g_neonBad; }, "Faulty: it also cuts out in bursts, like a sign on its last legs (more often at a higher flicker speed)" });
        adjust(bx, sz, 2, 60, "Tube thickness"); break;
    case T_TERMITES:
        adjust(ax, &g_termiteCount, 1, 40, "Termites per click");
        adjust(bx, sz, 1, 40, "Tunnel width"); break;
    case T_WIRE:
        adjust(ax, &g_wireBeat, 10, 200, "Barb spacing");
        adjust(bx, sz, 2, 24, "Wire thickness"); break;
    case T_ARROW:
        for (int k = 0; k < 2; k++)   // just the arrow; the arrow with the magnifier ring on its tip
            v.push_back({ mkRect(ax + k * 23, y0, 22, 24), g_arrowCircle == k, [k](const IRect& r, bool on) {
                optBg(r, on); int cx = r.x0 + r.w() / 2, cy = r.y0 + r.h() / 2; u32 red = HEX(0xE01818);
                if (k == 0) { for (int t = -6; t <= 4; t++) { pset(cx + t, cy - t, red); pset(cx + t + 1, cy - t, red); } for (int s = 0; s < 4; s++) { pset(cx + 5 - s, cy - 6, red); pset(cx + 6, cy - 5 + s, red); } }
                else {
                    for (int t = -8; t <= -2; t++) { pset(cx + t, cy + 4 - (t + 8) / 2, red); }
                    for (int yy = -6; yy <= 6; yy++) for (int xx = -6; xx <= 6; xx++) { float d = sqrtf((float)(xx * xx + yy * yy)); if (d > 3.8f && d < 6.2f) pset(cx + 3 + xx, cy - 2 + yy, red); }
                    pset(cx + 3, cy - 2, on ? C_WHITE : C_DARK);
                }
            }, [k]() { g_arrowCircle = k; }, k ? "Arrow with a magnifier: a red ring on its tip that shows what's inside 2x bigger (the mouse wheel sizes the ring)" : "Just the arrow" });
        if (g_arrowCircle) {   // the ring's thickness, under the two buttons
            v.push_back({ mkRect(ax, y0 + 25, IW, 16), false, [](const IRect& r, bool) { drawTextCentered(r.x0, r.y0, r.w(), r.h(), std::to_string(g_arrowRing), C_TEXT); }, nullptr, "Ring thickness" });
            v.push_back({ mkRect(ax + 1, y0 + 42, 21, 21), false, [](const IRect& r, bool) { drawIconButton(r, IC_MINUS); }, []() { g_arrowRing = tmax(1, g_arrowRing - 1); }, "Ring thickness: thinner" });
            v.push_back({ mkRect(ax + 22, y0 + 42, 21, 21), false, [](const IRect& r, bool) { drawIconButton(r, IC_PLUS); }, []() { g_arrowRing = tmin(40, g_arrowRing + 1); }, "Ring thickness: thicker" });
        }
        adjust(bx, sz, 2, 80, "Arrow thickness"); break;
    case T_LIGHTNING:
        for (int k = 0; k < 4; k++)   // how much it forks: a bolt with 0..3 forks
            v.push_back({ row(ax, 4, k), g_boltBranch == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? HEX(0xFFFF60) : C_DARK; int x = r.x0 + 6, y = r.y0 + r.h() / 2;
                static const int zig[7] = { 0, -3, 1, -2, 2, -1, 0 };
                for (int s = 0; s < 6; s++) for (int t = 0; t < 6; t++) pset(x + s * 6 + t, y + zig[s] + (zig[s + 1] - zig[s]) * t / 6, ink);
                for (int f = 0; f < k; f++) { int fx = x + 8 + f * 10; for (int t = 0; t < 5; t++) pset(fx + t, y + 1 + t / 2 + (f & 1 ? 0 : 1), ink); }
            }, [k]() { g_boltBranch = k; }, k == 0 ? "Forks: none, a single bolt" : k == 1 ? "Forks: a few" : k == 2 ? "Forks: plenty" : "Forks: lots, a whole tree of them" });
        adjust(bx, sz, 1, 30, "Bolt thickness"); break;
    case T_FIRE:   // blowtorch / flames / lava have their own toolbox buttons (as in gqpaint); the options box keeps the size
        adjust(bx, sz, g_fireMode == 1 ? 8 : g_fireMode == 0 ? 2 : 4, g_fireMode == 1 ? 124 : 200, g_fireMode == 0 ? "Torch size" : g_fireMode == 1 ? "Flame height" : "Lava amount"); break;
    case T_POSSESSED:
        for (int k = 0; k < 6; k++)   // six sigils, 2 x 3: each one is a different spirit moving the pen
            v.push_back({ mkRect(ax + (k % 2) * 23, y0 + (k / 2) * 21, 22, 21), g_possMode == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? HEX(0xFF4040) : (k == 5 ? HEX(0x900000) : C_DARK);
                int ox = r.x0 + (r.w() - 9) / 2, oy = r.y0 + (r.h() - 9) / 2;
                int j = k == 5 && on ? (int)(g_now * 20) % 2 : 0;   // the rage one shakes when it's picked
                for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) if (POSS_SIGILS[k][y][x] == 'k') pset(ox + x + j, oy + y, ink);
            }, [k]() { g_possMode = k; }, POSS_NAMES[k] });
        adjust(bx, sz, 1, 120, "Nib size");
        v.push_back({ mkRect(bx, y0 + 42, IW, 22), false, [](const IRect& r, bool) {   // how far it strays: 1..3 pairs of horns
            int n = g_possReach + 1, w = n * 9, x0 = r.x0 + (r.w() - w) / 2, y = r.y0 + 8;
            for (int k = 0; k < n; k++) { int x = x0 + k * 9; pset(x + 1, y, C_DARK); pset(x + 1, y + 1, C_DARK); pset(x + 2, y + 2, C_DARK); pset(x + 6, y, C_DARK); pset(x + 6, y + 1, C_DARK); pset(x + 5, y + 2, C_DARK); fillRect(x + 2, y + 3, 4, 3, HEX(0x900000)); }
        }, []() { g_possReach = (g_possReach + 1) % 3; }, fmt("How far it strays from your cursor: %s (click to change)", g_possReach == 0 ? "close" : g_possReach == 1 ? "a way off" : "far") });
        break;
    case T_TREE:
        for (int k = 0; k < 4; k++)   // tree shapes: slim, oak, wide, weeping, drawn as little trees
            v.push_back({ row(ax, 4, k), g_treeShape == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int cx = r.x0 + r.w() / 2, gy = r.y1 - 2;
                fillRect(cx, gy - 5, 1, 5, ink);
                int rw = k == 0 ? 3 : k == 1 ? 6 : k == 2 ? 10 : 7, rh = k == 0 ? 6 : 4, cy = gy - 6 - rh / 2;
                for (int y = -rh; y <= rh; y++) for (int x = -rw; x <= rw; x++) {
                    float e = (float)(x * x) / (rw * rw) + (float)(y * y) / (rh * rh); if (e > 1) continue;
                    if (k == 3 && y > 0 && (x & 1)) continue;   // weeping: hanging strands
                    pset(cx + x, cy + y, ink);
                }
                if (k == 3) for (int x = -rw; x <= rw; x += 2) for (int y = 1; y <= 4; y++) pset(cx + x, cy + rh + y - 2, ink);
            }, [k]() { g_treeShape = k; }, k == 0 ? "Slim tree" : k == 1 ? "Oak" : k == 2 ? "Wide spreading tree" : "Weeping willow" });
        adjust(bx, sz, 30, 600, "Tree height"); break;
    case T_BALL:
        for (int k = 0; k < 4; k++) {   // bounce height: a ball over a ground line, higher for each row
            static const int hs[4] = { 20, 60, 140, 300 }; int val = hs[k];
            v.push_back({ row(ax, 4, k), g_ballHeight == val, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; int gy = r.y1 - 3, bx = r.x0 + r.w() / 2, lift = 1 + k * 3;
                fillRect(r.x0 + 6, gy, r.w() - 12, 1, ink);
                for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) if (x * x + y * y <= 5) pset(bx + x, gy - 3 - lift + y, ink);
                for (int y = gy - 2; y > gy - 2 - lift; y -= 2) pset(bx - 5, y, ink);
            }, [val]() { g_ballHeight = val; }, fmt("Bounce %d px high", val) });
        }
        adjust(bx, sz, 4, 200, "Ball size");
        v.push_back({ mkRect(bx, y0 + 42, IW, 22), g_ballSquish > 0, [](const IRect& r, bool on) {
            optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; float sy = 1.f - BALL_SQUISH[g_ballSquish] * 0.32f, sx = 1.f / sy; int cx = r.x0 + r.w() / 2, cy = r.y1 - 3 - (int)(7 * sy);
            for (int y = -10; y <= 10; y++) for (int x = -16; x <= 16; x++) { float a = x / (7 * sx), b = y / (7 * sy); if (a * a + b * b <= 1) pset(cx + x, cy + y, ink); }
        }, []() { g_ballSquish = (g_ballSquish + 1) % 4; }, fmt("Squash: %s (click for more)", BALL_SQUISH_NAMES[g_ballSquish]) });
        break;
    case T_GRASS:
        for (int k = 0; k < 4; k++)   // how thick it grows: a strip of 2, 4, 7 or 12 little blades
            v.push_back({ row(ax, 4, k), g_grassDensity == k, [k](const IRect& r, bool on) {
                optBg(r, on); int nb = k == 0 ? 2 : k == 1 ? 4 : k == 2 ? 7 : 12, by = r.y1 - 2;
                for (int b = 0; b < nb; b++) {
                    int bx = r.x0 + 4 + b * (r.w() - 8) / tmax(1, nb - 1) - (nb == 1 ? 0 : 0), h = 4 + ((b * 7 + k) % 3);
                    for (int y = 0; y < h; y++) pset(bx + (y > h / 2 ? 1 : 0), by - y, on ? HEX(0x80FF80) : HEX(0x008000));
                }
            }, [k]() { g_grassDensity = k; }, k == 0 ? "Sparse grass" : k == 1 ? "Some grass" : k == 2 ? "Thick grass" : "Lush lawn" });
        adjust(bx, sz, 4, 120, "Height"); break;
    case T_LINE: case T_CURVE: scales(ax); adjust(bx, sz, 1, 100, "Width"); smoothItem(bx); break;
    case T_RECT: case T_ELLIPSE: case T_RRECT: case T_BUBBLE: case T_POLYGON:
        for (int k = 0; k < 3; k++)
            v.push_back({ row(ax, 3, k), g_fillStyle == k, [k](const IRect& r, bool on) {
                optBg(r, on); IRect s = mkRect(r.x0 + 9, r.y0 + 5, 27, 11); u32 ink = on ? C_WHITE : C_DARK;
                if (k > 0) fillRect(s.x0, s.y0, s.w(), s.h(), C_TOOLSH);
                if (k < 2) rectOutline(s.x0, s.y0, s.w(), s.h(), ink);
            }, [k]() { g_fillStyle = k; }, k == 0 ? "Outline" : k == 1 ? "Outline and fill (fill uses the background color)" : "Fill only" });
        if (g_tool != T_BUBBLE) { presets(bx, { 1, 2, 3, 5, 8 }, 2); break; }
        // speech bubble: the style on top (speech / thought / zigzag, as little outline icons), line width below
        for (int k = 0; k < 3; k++)
            v.push_back({ mkRect(bx + k * 15, y0, 15, 30), g_bubbleStyle == k, [k](const IRect& r, bool on) {
                optBg(r, on); u32 ink = on ? C_WHITE : C_DARK; float cx = r.x0 + 7.5f, cy = r.y0 + 13.f;
                std::vector<float> st; if (k == 2) for (int i = 0; i < 16; i++) { float a = i * 6.2832f / 16 + 0.2f, rr = (i & 1) ? 3.6f : 6.4f; st.push_back(cx + cosf(a) * rr); st.push_back(cy - 1 + sinf(a) * rr * 0.9f); }
                for (int y = r.y0 + 2; y < r.y1 - 1; y++) for (int x = r.x0 + 1; x < r.x1 - 1; x++) {
                    float px = x + .5f, py = y + .5f, d;
                    if (k == 0) d = tmin(sdEllipse(px, py, cx, cy - 2, 6.2f, 5.f), sdPoly(px, py, { cx - 3.5f, cy + 1.5f, cx - 0.5f, cy + 2.5f, cx - 5.f, cy + 8.5f }));
                    else if (k == 1) { d = sdEllipse(px, py, cx, cy - 2, 4.2f, 3.2f); for (int i = 0; i < 6; i++) { float a = i * 1.0472f; float dx = px - (cx + cosf(a) * 4.2f), dy = py - (cy - 2 + sinf(a) * 3.2f); d = tmin(d, sqrtf(dx * dx + dy * dy) - 2.3f); } float ex = px - (cx - 3.5f), ey = py - (cy + 7.f); d = tmin(d, sqrtf(ex * ex + ey * ey) - 1.3f); }
                    else d = sdPoly(px, py, st);
                    if (fabsf(d) < 0.6f) pset(x, y, ink);
                }
            }, [k]() { g_bubbleStyle = k; }, k == 0 ? "Speech bubble" : k == 1 ? "Thought bubble (a cloud with a trail of puffs; every one a bit different)" : "Zigzag shout bubble (spiky; every one a bit different)" });
        for (int k = 0; k < 3; k++) {
            int val = k == 0 ? 1 : k == 1 ? 3 : 6;
            v.push_back({ mkRect(bx + k * 15, y0 + 32, 15, 32), g_lineWidth == val, [val](const IRect& r, bool on) {
                optBg(r, on); int t = tmin(val, 8); fillRect(r.x0 + 7 - t / 2, r.y0 + 4, t, r.h() - 8, on ? C_WHITE : C_DARK);
            }, [val]() { g_lineWidth = val; }, fmt("Outline width %d (the mouse wheel and [ ] go to any width)", val) });
        }
        break;
    case T_TEXT:
        // left: the font (opens the font picker), smooth / crisp edges; right: the size in pixels
        v.push_back({ mkRect(ax, y0, IW, 24), false, [](const IRect& r, bool) { drawButton(mkRect(r.x0 + 1, r.y0 + 1, r.w() - 2, r.h() - 2), "Font"); },
                      []() { openFontDialog(); }, "Font: " + fontDisplayName(g_textFont) + " (click to pick a font and size)" });
        for (int k = 0; k < 2; k++)
            v.push_back({ mkRect(ax, y0 + 24 + k * 20, IW, 20), g_textAA == (k == 0), [k](const IRect& r, bool on) { optText(r, k == 0 ? "Smooth" : "Crisp", on); },
                          [k]() { g_textAA = k == 0; }, k == 0 ? "Smooth (anti-aliased) edges" : "Crisp edges, no in-between pixels" });
        adjust(bx, &g_textSize, 4, 400, "Text size in pixels");
        v.push_back({ mkRect(bx, y0 + 42, IW, 22), g_textVert, [](const IRect& r, bool on) { optText(r, "Vert.", on); }, []() { g_textVert = !g_textVert; }, "Vertical text: letters stacked top to bottom (Enter starts the next column)" });
        break;
    case T_FILL: scales(ax); adjust(bx, &g_tolerance, 0, 255, "Tolerance"); break;
    case T_GRADIENT:
        for (int k = 0; k < 2; k++)
            v.push_back({ row(ax, 2, k), g_gradRadial == (k == 1), [k](const IRect& r, bool on) {
                optBg(r, on); IRect s = mkRect(r.x0 + 7, r.y0 + 6, 31, 20);
                for (int y = 0; y < s.h(); y++) for (int x = 0; x < s.w(); x++) {
                    float t = k ? tmin(1.f, sqrtf((x - 15.f) * (x - 15.f) + (y - 9.5f) * (y - 9.5f) * 2.f) / 16.f) : x / 30.f; int g = (int)(t * 255);
                    pset(s.x0 + x, s.y0 + y, RGBA(g, g, g));
                }
                rectOutline(s.x0 - 1, s.y0 - 1, s.w() + 2, s.h() + 2, on ? C_WHITE : C_DARK);
            }, [k]() { g_gradRadial = k == 1; }, k ? "Radial gradient" : "Linear gradient" });
        break;
    case T_ZOOM: {
        static const float zl[4] = { 1, 2, 6, 8 };
        for (int k = 0; k < 4; k++) {
            float z = zl[k];
            v.push_back({ row(ax, 4, k), fabsf(g_zoom - z) < 1e-3f, [z](const IRect& r, bool on) { optText(r, fmt("%dx", (int)z), on); },
                          [z]() { zoomAt(z, (LY.view.x0 + LY.view.w() / 2.f) * g_scale, (LY.view.y0 + LY.view.h() / 2.f) * g_scale); }, fmt("Zoom %dx", (int)z) });
        }
        break;
    }
    }
    return v;
}
static void drawOptions() {
    bevelOptBox(LY.optA.x0, LY.optA.y0, LY.optA.w(), LY.optA.h()); bevelOptBox(LY.optB.x0, LY.optB.y0, LY.optB.w(), LY.optB.h());
    for (auto& it : buildOptions()) it.draw(it.r, it.on);
}
static void clickOptions(int mx, int my) { for (auto& it : buildOptions()) if (it.click && it.r.has(mx, my)) { it.click(); return; } }
static std::string optionsHint(int mx, int my) { for (auto& it : buildOptions()) if (it.r.has(mx, my)) return it.hint; return ""; }
// toolbox: 5 to a row, buttons of 25 x 25 from (8, 50), white / 808080 / black bevel, the concept's own icons
static void drawToolbox() {
    auto& TB = toolButtons(); int ns = toolRows() * TOOL_COLS;
    for (int s = 0; s < ns; s++) {
        IRect c = slotCell(s); bool has = s < (int)TB.size(); ToolButton tb = has ? TB[s] : ToolButton{ -1, -1 };
        int tool = tb.tool, i = tool;
        DEV_CTX(has ? fmt("tool button %s", tb.mode >= 0 ? FIRE_MODE_NAMES[tb.mode] : TOOL_NAMES[tool]).substr(0, 40) : std::string("empty tool slot"));
        bool on = has && toolButtonOn(tb); int o = on ? 1 : 0;
        if (on) {
            { DEV_EL("pressed tool dither"); for (int y = c.y0 + 1; y < c.y1 - 1; y++) for (int x = c.x0 + 1; x < c.x1 - 1; x++) pset(x, y, ((x + y) & 1) ? C_WHITE : C_FACE); }
            bevelToolDown(c.x0, c.y0, c.w(), c.h());
        } else bevelTool(c.x0, c.y0, c.w(), c.h());
        if (!has) continue;
        IRect old = g_clip; setClip(mkRect(c.x0 + 1, c.y0 + 1, 23, 23));
        if (tb.mode < 0 && i < 36 && SK_TOOL[i]) blitKeyed(c.x0 + 1 + o, c.y0 + 1 + o, SK_TOOL[i], 22, 22);
        else drawIcon(c.x0 + 4 + o, c.y0 + 4 + o, toolButtonIcon(tb));   // tools the concept has no icon for, and Fire's three kinds
        g_clip = old;
    }
    drawOptions();
}
// scrollbars: 16 px buttons (DBDBDB / FBFBFB / 7B7B7B / black), dithered track whose outer edge uses FFF8FF like the concept
static void drawScrollbar(const IRect& r, bool horiz, float total, float visible, float pos) {
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) {
        bool edge = horiz ? y == r.y0 : x == r.x0;
        pset(x, y, ((x + y) & 1) == 0 ? C_LIGHT : edge ? C_PHI : C_FACE);
    }
    IRect a = mkRect(r.x0, r.y0, 16, 16), b = horiz ? mkRect(r.x1 - 16, r.y0, 16, 16) : mkRect(r.x0, r.y1 - 16, 16, 16);
    for (int k = 0; k < 2; k++) {
        IRect q = k ? b : a; bool dn = pressedIn(q); int o = dn ? 1 : 0;
        fillRect(q.x0, q.y0, 16, 16, C_FACE);
        if (dn) rectOutline(q.x0, q.y0, 16, 16, C_SHADOW); else bevelScroll(q.x0, q.y0, 16, 16);
        for (int i = 0; i < 4; i++) {
            if (horiz) vline(q.x0 + o + (k ? 9 - i : 5 + i), q.y0 + o + 7 - i, 2 * i + 1, C_DARK);
            else hline(q.x0 + o + 7 - i, q.y0 + o + (k ? 9 - i : 6 + i), 2 * i + 1, C_DARK);
        }
    }
    int track = (horiz ? r.w() : r.h()) - 32;
    if (total <= visible + 0.5f || track < 8) return;
    int th = tmax(8, (int)(track * visible / total)), tp = (int)((track - th) * pos / (total - visible));
    IRect t = horiz ? mkRect(r.x0 + 16 + tp, r.y0, th, 16) : mkRect(r.x0, r.y0 + 16 + tp, 16, th);
    fillRect(t.x0, t.y0, t.w(), t.h(), C_FACE); bevelScroll(t.x0, t.y0, t.w(), t.h());
}
static void scrollInfo(bool horiz, float& total, float& vis, float& pos) {
    float m = 3.f * g_scale;
    if (horiz) { total = g_doc.w * g_zoom + 2 * m; vis = viewW(); pos = m - g_panX; }
    else { total = g_doc.h * g_zoom + 2 * m; vis = viewH(); pos = m - g_panY; }
    pos = tclamp(pos, 0.f, tmax(0.f, total - vis));
}
static inline int cxToUI(float cx) { return (int)floorf((originX() + cx * g_zoom) / g_scale); }
static inline int cyToUI(float cy) { return (int)floorf((originY() + cy * g_zoom) / g_scale); }
static void antsPixel(int x, int y, int phase) { pset(x, y, (((x + y + phase) >> 2) & 1) ? C_DARK : C_WHITE); }
static void antsLine(int x0, int y0, int x1, int y1, int phase) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy, guard = 0;
    for (;;) { antsPixel(x0, y0, phase); if ((x0 == x1 && y0 == y1) || ++guard > 20000) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
}
static void drawBombs();
static void drawToolOverlays(int phase);   // pixel sort box, airplane path, planes and contrails
// ---- the canvas handles: drag one to resize the canvas (left / top ones grow or crop that side) ----
// 0 top-left, 1 top, 2 top-right, 3 left, 4 right, 5 bottom-left, 6 bottom, 7 bottom-right
static IRect canvasHandle(int i) {
    int x0 = cxToUI(0), y0 = cyToUI(0), x1 = cxToUI((float)g_doc.w), y1 = cyToUI((float)g_doc.h), mx = (x0 + x1) / 2 - 1, my = (y0 + y1) / 2 - 1;
    int hx[8] = { x0 - 3, mx, x1, x0 - 3, x1, x0 - 3, mx, x1 }, hy[8] = { y0 - 3, y0 - 3, y0 - 3, my, my, y1, y1, y1 };
    return mkRect(hx[i], hy[i], 3, 3);
}
static int canvasHandleAt(int x, int y) {   // a little bigger than the 3 x 3 dot, so it's easy to grab
    if (!LY.view.has(x, y)) return -1;
    if (x >= cxToUI(0) && x < cxToUI((float)g_doc.w) && y >= cyToUI(0) && y < cyToUI((float)g_doc.h)) return -1;   // never steals a press on the picture itself
    for (int i = 7; i >= 0; i--) { IRect h = canvasHandle(i); if (x >= h.x0 - 3 && x < h.x1 + 3 && y >= h.y0 - 3 && y < h.y1 + 3) return i; }
    return -1;
}
static bool hLeft(int i) { return i == 0 || i == 3 || i == 5; }
static bool hRight(int i) { return i == 2 || i == 4 || i == 7; }
static bool hTop(int i) { return i <= 2; }
static bool hBottom(int i) { return i >= 5; }
static int handleCursor(int i) { return (i == 1 || i == 6) ? CUR_SIZENS : (i == 3 || i == 4) ? CUR_SIZEWE : (i == 0 || i == 7) ? CUR_SIZENWSE : CUR_SIZENESW; }
struct CanvasDrag { int handle = -1; float sx = 0, sy = 0; int nw = 0, nh = 0, ox = 0, oy = 0; };
static CanvasDrag g_cdrag;
static void canvasDragMove(float wx, float wy) {
    CanvasDrag& D = g_cdrag; int i = D.handle; if (i < 0) return;
    int dx = (int)lroundf((wx - D.sx) / g_zoom), dy = (int)lroundf((wy - D.sy) / g_zoom), W = g_doc.w, H = g_doc.h;
    D.nw = W; D.nh = H; D.ox = D.oy = 0;
    if (hRight(i)) D.nw = tclamp(W + dx, 1, 8192);
    if (hLeft(i)) { D.nw = tclamp(W - dx, 1, 8192); D.ox = D.nw - W; }
    if (hBottom(i)) D.nh = tclamp(H + dy, 1, 8192);
    if (hTop(i)) { D.nh = tclamp(H - dy, 1, 8192); D.oy = D.nh - H; }
    toast(fmt("Canvas %d x %d", D.nw, D.nh), 1.0);
}
static void canvasDragEnd() {
    CanvasDrag D = g_cdrag; g_cdrag.handle = -1;
    if (D.handle < 0 || (D.nw == g_doc.w && D.nh == g_doc.h && !D.ox && !D.oy)) return;
    finishPending(); deselect();
    docResizeCanvas(D.nw, D.nh, g_bg, D.ox, D.oy);
    g_panX -= D.ox * g_zoom; g_panY -= D.oy * g_zoom;   // the picture stays where it was on screen; only the edge you dragged moves
    clampPan(); toast(fmt("Canvas size %d x %d", g_doc.w, g_doc.h), 1.5);
}
static void balloonsHazards();
static void drawCanvasOverlays() {
    setClip(LY.view);
    int phase = (int)(g_now * 8);
    {   // the concept's 3 x 3 canvas handles (white with a black centre) around the picture
        for (int i = 0; i < 8; i++) { IRect h = canvasHandle(i); fillRect(h.x0, h.y0, 3, 3, C_WHITE); pset(h.x0 + 1, h.y0 + 1, C_DARK); }
    }
    if (g_cdrag.handle >= 0) {   // dragging a handle: the new canvas edge as a dotted outline
        const CanvasDrag& D = g_cdrag;
        int ux0 = cxToUI((float)-D.ox), uy0 = cyToUI((float)-D.oy), ux1 = cxToUI((float)(D.nw - D.ox)), uy1 = cyToUI((float)(D.nh - D.oy));
        antsLine(ux0, uy0, ux1, uy0, phase); antsLine(ux1, uy0, ux1, uy1, phase); antsLine(ux1, uy1, ux0, uy1, phase); antsLine(ux0, uy1, ux0, uy0, phase);
    }
    // selection outline
    if (g_sel.on) {
        auto& E = g_sel.edges;
        if (E.size() / 3 > 200000) { antsLine(cxToUI((float)g_sel.x), cyToUI((float)g_sel.y), cxToUI((float)(g_sel.x + g_sel.w)), cyToUI((float)g_sel.y), phase); }
        for (size_t i = 0; i + 2 < E.size(); i += 3) {
            int x = g_sel.x + E[i], y = g_sel.y + E[i + 1];
            int ax = cxToUI((float)x), ay = cyToUI((float)y);
            if (E[i + 2] == 0) { int bx = cxToUI((float)x + 1); for (int k = ax; k <= tmax(ax, bx - 1); k++) antsPixel(k, tmin(ay, LY.view.y1 - 1), phase); }
            else { int by_ = cyToUI((float)y + 1); for (int k = ay; k <= tmax(ay, by_ - 1); k++) antsPixel(tmin(ax, LY.view.x1 - 1), k, phase); }
        }
    }
    // rubber bands for making selections
    if (TS.selMode == 1) {
        int x0 = tmin(TS.sx, TS.ex), x1 = tmax(TS.sx, TS.ex) + 1, y0 = tmin(TS.sy, TS.ey), y1 = tmax(TS.sy, TS.ey) + 1;
        int ux0 = cxToUI((float)x0), uy0 = cyToUI((float)y0), ux1 = cxToUI((float)x1), uy1 = cyToUI((float)y1);
        if (g_tool == T_ELLSEL) {
            float cx = (ux0 + ux1) / 2.f, cy = (uy0 + uy1) / 2.f, rx = (ux1 - ux0) / 2.f, ry = (uy1 - uy0) / 2.f; int n = (int)(rx + ry) * 2 + 16;
            for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; antsPixel((int)(cx + cosf(a) * rx), (int)(cy + sinf(a) * ry), phase); }
        } else { antsLine(ux0, uy0, ux1, uy0, phase); antsLine(ux1, uy0, ux1, uy1, phase); antsLine(ux1, uy1, ux0, uy1, phase); antsLine(ux0, uy1, ux0, uy0, phase); }
    }
    if ((TS.selMode == 2 || TS.selMode == 4) && TS.lasso.size() >= 2) {
        auto& P = TS.lasso;
        for (size_t i = 2; i < P.size(); i += 2) antsLine(cxToUI(P[i - 2]), cyToUI(P[i - 1]), cxToUI(P[i]), cyToUI(P[i + 1]), phase);
        if (TS.selMode == 4 && TS.overView) antsLine(cxToUI(P[P.size() - 2]), cyToUI(P[P.size() - 1]), cxToUI(TS.mcx), cyToUI(TS.mcy), phase);
    }
    // gradient guide: the line you are drawing, a square of each end colour, and the radius for a radial gradient
    if (TS.gradLine && g_act.on) {
        int ax = cxToUI(g_act.gx0), ay = cyToUI(g_act.gy0), bx = cxToUI(g_act.gx1), by = cyToUI(g_act.gy1);
        if (g_act.gradRadial) {
            float r = sqrtf((float)((bx - ax) * (bx - ax) + (by - ay) * (by - ay))); int n = (int)(r * 6.3f) + 8;
            for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; antsPixel((int)(ax + cosf(a) * r), (int)(ay + sinf(a) * r), phase); }
        }
        antsLine(ax, ay, bx, by, phase);
        u32 ends[2] = { g_act.pa.color, g_act.pa.color2 }; int ex[2] = { ax, bx }, ey[2] = { ay, by };
        for (int k = 0; k < 2; k++) { rectOutline(ex[k] - 4, ey[k] - 4, 9, 9, C_DARK); rectOutline(ex[k] - 3, ey[k] - 3, 7, 7, C_WHITE); fillRect(ex[k] - 2, ey[k] - 2, 5, 5, withA(ends[k], 255)); }
    }
    // text box + caret
    if (TS.textOn) {
        if (g_textDrawnKey != textStyleKey()) renderText();   // the font, size, smoothing or direction changed while typing
        if (g_textVert) {   // the box round the columns, the caret a short bar under the last letter
            int cols = 1, rows = 0, cur = 0; size_t i = 0;
            while (i < TS.text.size()) { u32 c = utf8Next(TS.text, i); if (c == '\n') { cols++; cur = 0; } else rows = tmax(rows, ++cur); }
            int cw = textColW(), st = textVStep(), top = TS.ty + textCapH() - textAscent();
            int x0 = cxToUI((float)TS.tx - 2), y0 = cyToUI((float)top - 2), x1 = cxToUI((float)TS.tx + cols * cw + 2), y1 = cyToUI((float)top + tmax(rows, 1) * st + 4);
            for (int x = x0; x <= x1; x += 2) { pset(x, y0, C_DARK); pset(x, y1, C_DARK); }
            for (int y = y0; y <= y1; y += 2) { pset(x0, y, C_DARK); pset(x1, y, C_DARK); }
            if (fmod(g_now, 1.0) < 0.6) {
                int cx0 = cxToUI((float)TS.tx + (cols - 1) * cw + cw / 6), cx1 = cxToUI((float)TS.tx + cols * cw - cw / 6), cy = cyToUI((float)top + cur * st + 1);
                for (int x = cx0; x <= cx1; x++) { pset(x, cy, C_DARK); pset(x, cy + 1, C_WHITE); }
            }
        } else {
        int lines = 1, w = 0; { size_t a = 0; while (true) { size_t b = TS.text.find('\n', a); w = tmax(w, textLineW(TS.text.substr(a, b == std::string::npos ? std::string::npos : b - a), g_textAA)); if (b == std::string::npos) break; lines++; a = b + 1; } }
        int lh = textLineH(), capH = textCapH(), top = TS.ty + capH - textAscent();
        w = tmax(w, g_textSize / 2);
        int x0 = cxToUI((float)TS.tx - 2), y0 = cyToUI((float)top - 2), x1 = cxToUI((float)TS.tx + w + 2), y1 = cyToUI((float)top + lines * lh + 2);
        for (int x = x0; x <= x1; x += 2) { pset(x, y0, C_DARK); pset(x, y1, C_DARK); }
        for (int y = y0; y <= y1; y += 2) { pset(x0, y, C_DARK); pset(x1, y, C_DARK); }
        if (fmod(g_now, 1.0) < 0.6) {
            std::string last = TS.text; size_t nl = last.rfind('\n'); int ln = lines - 1; if (nl != std::string::npos) last = last.substr(nl + 1);
            int cx = cxToUI((float)TS.tx + textLineW(last, g_textAA)), cy = cyToUI((float)top + ln * lh);
            int ch = (int)ceilf(lh * g_zoom / g_scale); for (int k = 0; k < ch; k++) { pset(cx, cy + k, C_DARK); pset(cx + 1, cy + k, C_WHITE); }
        }
        }
    }
    // clone source
    if (g_tool == T_STAMP && TS.cloneSet) {
        float sx = (float)TS.cloneX, sy = (float)TS.cloneY;
        if (g_act.on && g_act.mode == PM_CLONE) { sx = TS.mcx + g_act.cloneDx; sy = TS.mcy + g_act.cloneDy; }
        int ux = cxToUI(sx), uy = cyToUI(sy);
        for (int k = -6; k <= 6; k++) { if (abs(k) < 2) continue; antsPixel(ux + k, uy, 0); antsPixel(ux, uy + k, 0); }
    }
    // brush outline
    int* sz = toolSizePtr(g_tool);
    if (TS.overView && sz && !isSelTool(g_tool) && g_tool != T_LINE && g_tool != T_CURVE && g_tool != T_POLYGON && g_tool != T_RECT && g_tool != T_ELLIPSE && g_tool != T_RRECT && g_tool != T_BUBBLE && g_tool != T_DRIFT && g_tool != T_PAINTBALL && !(g_tool == T_FIRE && g_fireMode == 1) && g_tool != T_LASER && g_tool != T_RAYS && g_tool != T_EYES && g_tool != T_WIRE && g_tool != T_LIGHTNING && g_tool != T_ARROW && g_tool != T_TEXT && g_tool != T_TERMITES) {
        float r = (g_tool == T_AIRBRUSH ? *sz * SPRAY_CAPS[g_sprayCap].rScale : *sz / 2.f) * g_zoom / g_scale;
        int ux = (int)floorf((originX() + TS.mcx * g_zoom) / g_scale), uy = (int)floorf((originY() + TS.mcy * g_zoom) / g_scale);
        if (r >= 3) {
            if (g_tool == T_AIRBRUSH) {   // the cap's own outline (circle, or the flat cap's tilted ellipse)
                const SprayCap& C = SPRAY_CAPS[g_sprayCap]; float ca = cosf(C.ang), sa = sinf(C.ang);
                int n = (int)(r * C.sx * 6.3f) + 8;
                for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n, ex = cosf(a) * r * C.sx, ey = sinf(a) * r * C.sy; antsPixel(ux + (int)lroundf(ex * ca - ey * sa), uy + (int)lroundf(ex * sa + ey * ca), 0); }
            }
            else if (g_tool == T_ERASER) { int rr = (int)r; for (int k = -rr; k <= rr; k++) { antsPixel(ux + k, uy - rr, 0); antsPixel(ux + k, uy + rr, 0); antsPixel(ux - rr, uy + k, 0); antsPixel(ux + rr, uy + k, 0); } }
            else { int n = (int)(r * 6.3f) + 8; for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; antsPixel(ux + (int)lroundf(cosf(a) * r), uy + (int)lroundf(sinf(a) * r), 0); } }
        }
    }
    drawToolOverlays(phase);
    drawBombs();
    // explosions
    for (auto& p : g_parts) pset((int)p.x, (int)p.y, p.c);   // 1 px sparks and debris
    noClip();
}
static void layerThumb(Layer& L, int tw, int th) {
    if (L.thumbVer == L.version && (int)L.thumb.size() == tw * th) return;
    if (L.thumbVer >= 0 && g_now - L.thumbAt < 0.25 && (int)L.thumb.size() == tw * th) return;
    L.thumb.assign((size_t)tw * th, 0); L.thumbVer = L.version; L.thumbAt = g_now;
    float s = tmax(g_doc.w / (float)tw, g_doc.h / (float)th); int ox = (int)((tw - g_doc.w / s) / 2), oy = (int)((th - g_doc.h / s) / 2);
    for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) {
        int cx = (int)((x - ox + .5f) * s), cy = (int)((y - oy + .5f) * s);
        u32 k = ((x >> 2) + (y >> 2)) & 1 ? HEX(0xC8C8C8) : HEX(0xFFFFFF);
        if (cx < 0 || cy < 0 || cx >= g_doc.w || cy >= g_doc.h) { L.thumb[(size_t)y * tw + x] = C_FACE; continue; }
        size_t i = (size_t)cy * g_doc.w + cx; u32 c = fxEval(L.col[i], L.fx[i], cx, cy, 0.f);
        u32 o = k; overPx(o, c, CA(c)); L.thumb[(size_t)y * tw + x] = o;
    }
}
static int g_layScroll = 0;
static const int LROW = 21;   // eye toggle and a preview of the same size, side by side, touching (goochie: no gaps)
static IRect layerRow(int k) { return mkRect(LY.layList.x0 + (LY.layList.w() - 42) / 2, LY.layList.y0 + 2 + k * LROW - g_layScroll, 42, LROW); }   // k = 0 is the top layer
static IRect layerEye(const IRect& r) { return mkRect(r.x0, r.y0, 21, 21); }
static int rowToLayer(int k) { return (int)g_doc.layers.size() - 1 - k; }
static void drawLayers() {
    IRect P = LY.layers;
    etchedH(P.x0, P.y0, P.w()); etchedH(P.x0, P.y1 - 2, P.w());   // the same etched lines that bound the concept's left panel
    drawText(P.x0 + 4, P.y0 + 7, "Layers", C_TEXT);
    IRect l = LY.layList; fillRect(l.x0, l.y0, l.w(), l.h(), C_FACE); bevelSunken(l.x0, l.y0, l.w(), l.h());   // window gray, not white
    setClip(mkRect(l.x0 + 2, l.y0 + 2, l.w() - 4, l.h() - 4));
    int n = (int)g_doc.layers.size();
    for (int k = 0; k < n; k++) {
        IRect r = layerRow(k); if (r.y1 < l.y0 || r.y0 > l.y1) continue;
        int li = rowToLayer(k); Layer& L = *g_doc.layers[li]; bool act = li == g_doc.active;
        IRect eye = layerEye(r); fillRect(eye.x0, eye.y0, eye.w(), eye.h(), C_FACE);
        if (L.visible) bevelTool(eye.x0, eye.y0, eye.w(), eye.h()); else bevelToolDown(eye.x0, eye.y0, eye.w(), eye.h());
        if (L.visible) drawIcon(eye.x0 + 2, eye.y0 + 2, IC_EYE);
        // preview: a 21 x 21 tile right against the eye; the layer you paint on gets a blue frame
        IRect tb = mkRect(r.x0 + 21, r.y0, 21, 21);
        if (act) { fillRect(tb.x0, tb.y0, 21, 21, C_SELBG); rectOutline(tb.x0, tb.y0, 21, 21, C_DARK); }
        else bevelWell(tb.x0, tb.y0, 21, 21);
        layerThumb(L, 17, 17);
        for (int y = 0; y < 17; y++) for (int x = 0; x < 17; x++) pset(tb.x0 + 2 + x, tb.y0 + 2 + y, L.thumb[(size_t)y * 17 + x]);
    }
    noClip();
    // opacity
    Layer& A = activeLayer();
    drawText(P.x0 + 4, LY.layOpacity.y0 - 11, fmt("%d%%", (int)lroundf(A.opacity * 100)), C_TEXT);
    drawSlider(LY.layOpacity, A.opacity);
    const char* const* ics[6] = { IC_PLUS, IC_DUP, IC_TRASH, IC_UP, IC_DOWN, IC_MERGE };
    bool en[6] = { n < 64, n < 64, n > 1, g_doc.active < n - 1, g_doc.active > 0, g_doc.active > 0 };
    for (int i = 0; i < 6; i++) drawIconButton(LY.layBtn[i], ics[i], en[i]);
}
// colour well content: a colour that may be see-through shows over the palette's own light checker
static void drawWellColor(const IRect& r, u32 c) {
    int a = CA(c);
    if ((c & 0xFFFFFF) == (HEX(0xFFFFFF) & 0xFFFFFF)) c = withA(C_PHI, a);   // the concept shows white wells as FFF8FF
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) {
        u32 k = (((x - r.x0) >> 2) + ((y - r.y0) >> 2)) & 1 ? C_PLT : C_PHI;
        pset(x, y, a == 255 ? c : RGBA((CR(c) * a + CR(k) * (255 - a)) / 255, (CG(c) * a + CG(k) * (255 - a)) / 255, (CB(c) * a + CB(k) * (255 - a)) / 255));
    }
}
// the fg / bg widget: the concept's pixels, with the two 11 x 11 colour squares filled in.
// fg square content at (+6, +7); bg square content at (+13, +14), partly behind the fg square (which spans +4..+18, +5..+19)
static void drawFgBgWidget(const IRect& b, const u32* tmpl, std::function<void(const IRect&)> fgFill, u32 bg) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 31; x++) pset(b.x0 + x, b.y0 + y, tmpl[y * 31 + x]);
    for (int y = 14; y < 25; y++) for (int x = 13; x < 24; x++) if (!(x <= 18 && y <= 19)) drawWellColor(mkRect(b.x0 + x, b.y0 + y, 1, 1), bg);
    fgFill(mkRect(b.x0 + 6, b.y0 + 7, 11, 11));
}
static void drawPalette() {
    drawFgBgWidget(LY.fgbg, SK_FGBG, [](const IRect& r) { drawWellColor(r, g_fg); }, g_bg);
    // second widget: the shader you paint with (or the plain colour); the pattern with your colours is in the big preview
    drawFgBgWidget(LY.modeBox, SK_FGBG2, [](const IRect& r) {   // the pattern and shader in your colours, as they'll paint
        if (CA(g_fg) < 255 && !g_fx && !g_pattern) drawWellColor(r, g_fg);
        else drawPaintSwatch(r, g_pattern, g_fx);
    }, g_bg);
    hline(LY.modeBox.x0, LY.modeBox.y1, 28, C_PLT);   // the concept's stray light row under the second box
    if (!LY.preview.empty()) {   // the big preview: foreground + background colour, pattern and (animated) shader as they'll paint
        IRect p = LY.preview;
        bevelSunken(p.x0, p.y0, p.w(), p.h());
        IRect in = mkRect(p.x0 + 2, p.y0 + 2, p.w() - 4, p.h() - 4);
        if (CA(g_fg) < 255 && !g_fx && !g_pattern) drawWellColor(in, g_fg);   // see-through paint over the checker
        else drawPaintSwatch(in, g_pattern, g_fx, PREVIEW_MAG);   // the pattern big (4x) so you can see it
    }
    for (int i = 0; i < 128; i++) {
        IRect c = palCell(i); if (c.x0 >= UW) continue;
        if (i == PAL_CLEAR) {   // transparent: the big tile, see-through checker with the "none" wells' red slash
            bevelWell(c.x0, c.y0, 32, 32); drawWellColor(mkRect(c.x0 + 2, c.y0 + 2, 28, 28), 0);
            for (int k = 0; k < 24; k++) for (int t = 0; t < 2; t++) pset(c.x0 + 4 + k + t, c.y0 + 27 - k, HEX(0xE00000));
            continue;
        }
        bevelWell(c.x0, c.y0, 16, 16); drawWellColor(mkRect(c.x0 + 2, c.y0 + 2, 12, 12), g_pal[i]);
    }
    auto picked = [](const IRect& c) {   // the chosen pattern / shader: a black line, then 2 px of yellow inside the well (goochie: easier to see)
        rectOutline(c.x0 + 2, c.y0 + 2, 28, 28, C_DARK);
        rectOutline(c.x0 + 3, c.y0 + 3, 26, 26, HEX(0xFFE000)); rectOutline(c.x0 + 4, c.y0 + 4, 24, 24, HEX(0xFFE000));
    };
    for (int i = 0; i < PAGE_N; i++) {
        IRect c = patCell(i); int p = patAt(i); if (c.x0 >= UW || p >= NPATTERNS) continue;
        bevelWell(c.x0, c.y0, 32, 32);
        if (p == 0) { drawNoSymbol(c); pset(c.x0, c.y0, C_PLT); }   // no pattern (the concept's first well has a light top-left pixel)
        else drawPatternSwatch(mkRect(c.x0 + 2, c.y0 + 2, 28, 28), p, HEX(0x000000), HEX(0xFFFFFF));   // goochie: always black and white here; the preview shows your colours
        if (p == g_pattern) picked(c);
    }
    // shader row: the first well of page 1 is "no shader" (plain paint), then every shader
    for (int i = 0; i < PAGE_N; i++) {
        IRect c = fxCell(i); int id = fxAt(i); if (c.x0 >= UW || id > FX_COUNT) continue;
        bevelWell(c.x0, c.y0, 32, 32);
        if (id == 0) drawNoSymbol(c);
        else if (fxs::fxScrollId(id)) drawScrollArrow(mkRect(c.x0 + 2, c.y0 + 2, 28, 28), id);
        else addSwatch(mkRect(c.x0 + 2, c.y0 + 2, 28, 28), id, fxPreviewBase(id));
        if (id == g_fx) picked(c);
    }
    // the page arrows: scrollbar buttons; greyed out while a row has only one page
    for (int row = 0; row < 3; row++) for (int k = 0; k < 2; k++) {
        IRect q = pageArrow(row, k); bool en = rowPages(row) > 1, dn = en && pressedIn(q); int o = dn ? 1 : 0;
        fillRect(q.x0, q.y0, 16, 16, C_FACE);
        if (dn) rectOutline(q.x0, q.y0, 16, 16, C_SHADOW); else bevelScroll(q.x0, q.y0, 16, 16);
        for (int i = 0; i < 4; i++) {
            int x = q.x0 + o + 7 - i, y = q.y0 + o + (k ? 9 - i : 6 + i);
            if (en) hline(x, y, 2 * i + 1, C_DARK);
            else { hline(x + 1, y + 1, 2 * i + 1, C_WHITE); hline(x, y, 2 * i + 1, C_SHADOW); }
        }
    }
}
static std::string g_hoverHint;
static void drawStatus() {
    etchedH(4, LY.status.y0, UW - 8);
    // the three panels; the concept draws each one's corner pixels a little differently, so they are spelled out
    IRect a = LY.st1, b = LY.st2, c = LY.st3;
    hline(a.x0, a.y0, a.w(), C_SHADOW); vline(a.x0, a.y0, a.h(), C_SHADOW); hline(a.x0, a.y1 - 1, a.w(), C_LIGHT); vline(a.x1 - 1, a.y0, a.h(), C_LIGHT);
    hline(b.x0 + 1, b.y1 - 1, b.w() - 1, C_LIGHT); vline(b.x1 - 1, b.y0 + 1, b.h() - 1, C_LIGHT); hline(b.x0, b.y0, b.w(), C_SHADOW); vline(b.x0, b.y0, b.h(), C_SHADOW);
    hline(c.x0 + 1, c.y1 - 1, c.w() - 1, C_LIGHT); vline(c.x1 - 1, c.y0 + 1, c.h() - 1, C_LIGHT); hline(c.x0, c.y0, c.w(), C_SHADOW); vline(c.x0, c.y0, c.h(), C_SHADOW);
    std::string hint = !g_hoverHint.empty() ? g_hoverHint : (g_status.empty() ? std::string("For Help, click Help.") : g_status);
    IRect oc = g_clip; setClip(mkRect(a.x0 + 1, a.y0 + 1, a.w() - 2, a.h() - 2));
    drawText(a.x0 + 3, a.y0 + 6, fitText(hint, a.w() - 6), C_TEXT);   // concept: "For Help, click Help." at x 11, caps at y H-19
    g_clip = oc;
    const int SIW = (int)(sizeof SK_STICON1 / sizeof SK_STICON1[0]) / 19;
    blitKeyed(b.x0 + 1, b.y0 + 1, SK_STICON1, SIW, 19); blitKeyed(c.x0 + 1, c.y0 + 1, SK_STICON2, SIW, 19);
    if (TS.overView && TS.mcx >= 0 && TS.mcy >= 0 && TS.mcx < g_doc.w && TS.mcy < g_doc.h) drawText(b.x0 + 22, b.y0 + 6, fmt("%d, %d", (int)floorf(TS.mcx), (int)floorf(TS.mcy)), C_TEXT);
    std::string sz;
    if (TS.selMode == 1) sz = fmt("%d x %d", abs(TS.ex - TS.sx) + 1, abs(TS.ey - TS.sy) + 1);
    else if (g_act.on && (g_tool == T_RECT || g_tool == T_ELLIPSE || g_tool == T_RRECT || g_tool == T_BUBBLE || g_tool == T_LINE) && TS.btn >= 0) sz = fmt("%d x %d", abs(TS.ex - TS.sx) + 1, abs(TS.ey - TS.sy) + 1);
    else if (g_sel.on) sz = fmt("%d x %d", g_sel.w, g_sel.h);
    else sz = fmt("%d x %d  %d%%", g_doc.w, g_doc.h, (int)lroundf(g_zoom * 100));
    setClip(mkRect(c.x0 + 1, c.y0 + 1, c.w() - 2, c.h() - 2)); drawText(c.x0 + 22, c.y0 + 6, sz, C_TEXT); g_clip = oc;
}
static void drawToast() {
    if (g_toast.empty() || g_now > g_toastUntil) return;
    int w = textWidth(g_toast) + 16, h = 20; int x = LY.view.x1 - w - 8, y = LY.view.y1 - h - 8;
    fillRect(x, y, w, h, HEX(0xFFFFE1)); rectOutline(x, y, w, h, C_DARK); drawText(x + 8, y + 6, g_toast, C_TEXT);
}
static void drawRecent() {
    if (!g_recentOpen) return;
    IRect b = recentBox(); fillRect(b.x0, b.y0, b.w(), b.h(), C_FACE); bevelRaised(b.x0, b.y0, b.w(), b.h());
    if (g_recent.empty()) { drawTextEmbossed(b.x0 + 8, b.y0 + 8, "(no recent files)"); return; }
    for (int i = 0; i < (int)g_recent.size(); i++) {
        IRect r = recentItem(i); bool hot = hovering(r);
        if (hot) fillRect(r.x0, r.y0, r.w(), r.h(), C_SELBG);
        drawText(r.x0 + 6, r.y0 + 5, fitText(fmt("%d  ", i + 1) + g_recent[i], r.w() - 12), hot ? C_WHITE : C_TEXT);
    }
}
// ---- the Fonts toolbar: floats over the canvas while the Text tool is on (drag it by its grip). A font dropdown
// that shows every font's name in that font, a size dropdown, and smooth edges on / off ----
static int g_fbX = 0, g_fbY = 0, g_fbOpen = 0, g_fbScroll = 0, g_fbSScroll = 0, g_fbDragDX = 0, g_fbDragDY = 0;
static const int FB_W = 400, FB_H = 30, FB_ROW = 22, FB_ROWS = 14, FB_SROW = 16;
static const int FB_SIZES[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 24, 28, 32, 36, 40, 48, 56, 64, 72, 96, 128, 160, 200, 300, 400 };
static const int FB_NSIZES = (int)(sizeof FB_SIZES / sizeof FB_SIZES[0]);
static bool fontBarOn() { return g_tool == T_TEXT && !topDialog(); }
static IRect fontBar() {
    int x = tclamp(LY.view.x0 + 8 + g_fbX, LY.view.x0, tmax(LY.view.x0, LY.view.x1 - FB_W)), y = tclamp(LY.view.y0 + 8 + g_fbY, LY.view.y0, tmax(LY.view.y0, LY.view.y1 - FB_H));
    return mkRect(x, y, FB_W, FB_H);
}
static IRect fbGrip() { IRect b = fontBar(); return mkRect(b.x0 + 2, b.y0 + 2, 10, b.h() - 4); }
static IRect fbFont() { IRect b = fontBar(); return mkRect(b.x0 + 14, b.y0 + 4, 196, 22); }
static IRect fbSize() { IRect f = fbFont(); return mkRect(f.x1 + 6, f.y0, 56, 22); }
static IRect fbSmooth() { IRect s = fbSize(); return mkRect(s.x1 + 6, s.y0, 52, 22); }
static IRect fbVert() { IRect s = fbSmooth(); return mkRect(s.x1 + 4, s.y0, 60, 22); }
static IRect fbFontList() { IRect f = fbFont(); int n = tmin(FB_ROWS, (int)installedFonts().size()); IRect r = mkRect(f.x0, f.y1, 270, n * FB_ROW + 4); if (r.y1 > LY.view.y1 && f.y0 - r.h() >= LY.view.y0) r = mkRect(f.x0, f.y0 - r.h(), 270, r.h()); return r; }
static IRect fbSizeList() { IRect s = fbSize(); return mkRect(s.x0, s.y1, s.w(), FB_ROWS * FB_SROW + 4); }
static int fbFontRows() { return (fbFontList().h() - 4) / FB_ROW; }
// each font's name drawn in that font (rendered once, then only the little picture is kept)
struct FontNameImg { int w = 0; bool done = false; std::vector<u8> cov; };   // cov: w x FB_ROW, baseline at row 16
static std::map<std::string, FontNameImg> g_fontNameImgs; static int g_fontNameBudget = 0;
static FontNameImg& fontNameImg(const FontEntry& e) {
    FontNameImg& I = g_fontNameImgs[e.path];
    if (I.done || g_fontNameBudget <= 0) return I;
    g_fontNameBudget--; I.done = true;
    TtfFace F; if (!loadFontFile(e.path, F)) return I;
    std::string name = e.path.empty() ? std::string("Determination") : e.name;
    bool sym = F.gid('A') == 0 && F.gid(0xF041) != 0;   // a symbol font (Wingdings and co): its glyphs sit at F000 + code
    std::vector<TGlyph> gs; float x = 0; size_t i = 0; int missing = 0;
    while (i < name.size()) { u32 c = utf8Next(name, i); if (sym && c < 256) c |= 0xF000; if (c != ' ' && !F.gid(c)) missing++; gs.emplace_back(); ttfRaster(F, c, e.path.empty() ? 12.f : 15.f, !e.path.empty(), gs.back()); if (c == ' ' && gs.back().adv <= 0) gs.back().adv = 4; x += gs.back().adv; }
    if (missing * 2 > (int)gs.size()) return I;   // can't show its own name: the list uses the plain UI font
    I.w = tclamp((int)ceilf(x) + 2, 1, 600); I.cov.assign((size_t)I.w * FB_ROW, 0); x = 0;
    for (auto& G : gs) {
        int gx = (int)lroundf(x) + G.x0, gy = 16 + G.y0;
        for (int r = 0; r < G.h; r++) for (int k = 0; k < G.w; k++) { int px = gx + k, py = gy + r; if (px < 0 || py < 0 || px >= I.w || py >= FB_ROW) continue; u8& d = I.cov[(size_t)py * I.w + px]; d = (u8)tmax((int)d, (int)G.cov[(size_t)r * G.w + k]); }
        x += G.adv;
    }
    return I;
}
static void drawFontName(const FontEntry& e, int x, int y, int maxW, u32 ink) {
    FontNameImg& I = fontNameImg(e);
    if (I.w <= 0) { drawText(x, y + 7, fitText(e.name, maxW), I.done ? ink : C_GRAYTEXT); return; }
    for (int r = 0; r < FB_ROW; r++) for (int k = 0; k < tmin(I.w, maxW); k++) { u8 a = I.cov[(size_t)r * I.w + k]; if (a) pblend(x + k, y + r, ink, a); }
}
static int fbCurrentFont() { const auto& F = installedFonts(); for (int i = 0; i < (int)F.size(); i++) if (F[i].path == g_textFont) return i; return 0; }
static void drawComboArrow(const IRect& c) { IRect a = mkRect(c.x1 - 18, c.y0 + 2, 16, c.h() - 4); fillRect(a.x0, a.y0, a.w(), a.h(), C_FACE); bevelRaised(a.x0, a.y0, a.w(), a.h()); drawIcon(a.x0, a.y0 + 2, IC_DOWN); }
static void drawFontBar() {
    if (!fontBarOn()) { g_fbOpen = 0; return; }
    g_fontNameBudget = 6;   // at most a few new fonts read per frame, so opening the list never stalls
    const auto& F = installedFonts();
    IRect b = fontBar(), old = g_clip; setClip(LY.view);
    fillRect(b.x0, b.y0, b.w(), b.h(), C_FACE); bevelRaised(b.x0, b.y0, b.w(), b.h());
    IRect g = fbGrip(); for (int k = 0; k < 2; k++) { vline(g.x0 + 2 + k * 4, g.y0 + 2, g.h() - 4, C_HILITE); vline(g.x0 + 3 + k * 4, g.y0 + 2, g.h() - 4, C_SHADOW); }
    IRect f = fbFont(); fillRect(f.x0, f.y0, f.w(), f.h(), C_WHITE); bevelSunken(f.x0, f.y0, f.w(), f.h());
    { IRect o2 = g_clip; setClip(mkRect(f.x0 + 2, f.y0 + 1, f.w() - 22, f.h() - 2)); drawFontName(F[fbCurrentFont()], f.x0 + 4, f.y0, f.w() - 26, C_TEXT); g_clip = o2; }
    drawComboArrow(f);
    IRect s = fbSize(); fillRect(s.x0, s.y0, s.w(), s.h(), C_WHITE); bevelSunken(s.x0, s.y0, s.w(), s.h());
    drawText(s.x0 + 5, s.y0 + 7, std::to_string(g_textSize), C_TEXT); drawComboArrow(s);
    drawButton(fbSmooth(), "Smooth", true, false, g_textAA);
    drawButton(fbVert(), "Vertical", true, false, g_textVert);
    if (g_fbOpen == 1) {
        IRect l = fbFontList(); int rows = fbFontRows(); g_fbScroll = tclamp(g_fbScroll, 0, tmax(0, (int)F.size() - rows));
        fillRect(l.x0, l.y0, l.w(), l.h(), C_WHITE); rectOutline(l.x0, l.y0, l.w(), l.h(), C_DARK);
        IRect o2 = g_clip; setClip(mkRect(l.x0 + 1, l.y0 + 1, l.w() - 10, l.h() - 2));
        for (int i = 0; i < rows; i++) {
            int k = g_fbScroll + i; if (k >= (int)F.size()) break;
            int y = l.y0 + 2 + i * FB_ROW; bool hot = mkRect(l.x0, y, l.w(), FB_ROW).has(g_m.x, g_m.y), cur = F[k].path == g_textFont;
            if (hot || cur) fillRect(l.x0 + 1, y, l.w() - 2, FB_ROW, hot ? C_SELBG : HEX(0xC8D0E8));
            drawFontName(F[k], l.x0 + 5, y, l.w() - 18, hot ? C_WHITE : C_TEXT);
        }
        g_clip = o2;
        if ((int)F.size() > rows) { int th = tmax(10, (l.h() - 4) * rows / (int)F.size()), ty = l.y0 + 2 + (l.h() - 4 - th) * g_fbScroll / tmax(1, (int)F.size() - rows); fillRect(l.x1 - 7, ty, 5, th, C_SHADOW); }
    }
    if (g_fbOpen == 2) {
        IRect l = fbSizeList(); g_fbSScroll = tclamp(g_fbSScroll, 0, tmax(0, FB_NSIZES - FB_ROWS));
        fillRect(l.x0, l.y0, l.w(), l.h(), C_WHITE); rectOutline(l.x0, l.y0, l.w(), l.h(), C_DARK);
        for (int i = 0; i < FB_ROWS; i++) {
            int k = g_fbSScroll + i; if (k >= FB_NSIZES) break;
            int y = l.y0 + 2 + i * FB_SROW; bool hot = mkRect(l.x0, y, l.w(), FB_SROW).has(g_m.x, g_m.y), cur = FB_SIZES[k] == g_textSize;
            if (hot || cur) fillRect(l.x0 + 1, y, l.w() - 2, FB_SROW, hot ? C_SELBG : HEX(0xC8D0E8));
            drawText(l.x0 + 6, y + 4, std::to_string(FB_SIZES[k]), hot ? C_WHITE : C_TEXT);
        }
    }
    g_clip = old;
}
static bool fontBarHit(int x, int y) {
    if (!fontBarOn()) return false;
    return fontBar().has(x, y) || (g_fbOpen == 1 && fbFontList().has(x, y)) || (g_fbOpen == 2 && fbSizeList().has(x, y));
}
// a press: true if the toolbar took it (an open list also eats a click outside it, which closes it)
static bool fontBarDown(int mx, int my, int b) {
    if (!fontBarOn()) return false;
    const auto& F = installedFonts();
    if (g_fbOpen == 1 && fbFontList().has(mx, my)) {
        int k = g_fbScroll + (my - fbFontList().y0 - 2) / FB_ROW;
        if (b == 0 && k >= 0 && k < (int)F.size() && mx < fbFontList().x1 - 8) { g_textFont = F[k].path; g_fbOpen = 0; saveConfig(); }
        return true;
    }
    if (g_fbOpen == 2 && fbSizeList().has(mx, my)) {
        int k = g_fbSScroll + (my - fbSizeList().y0 - 2) / FB_SROW;
        if (b == 0 && k >= 0 && k < FB_NSIZES) { g_textSize = FB_SIZES[k]; g_fbOpen = 0; saveConfig(); }
        return true;
    }
    if (fontBar().has(mx, my)) {
        if (b != 0) return true;
        if (fbGrip().has(mx, my)) { g_fbOpen = 0; g_cap = CAP_FONTBAR; g_fbDragDX = mx - g_fbX; g_fbDragDY = my - g_fbY; return true; }
        if (fbFont().has(mx, my)) { g_fbOpen = g_fbOpen == 1 ? 0 : 1; if (g_fbOpen) g_fbScroll = tmax(0, fbCurrentFont() - fbFontRows() / 2); }
        else if (fbSize().has(mx, my)) { g_fbOpen = g_fbOpen == 2 ? 0 : 2; if (g_fbOpen) { g_fbSScroll = 0; for (int i = 0; i < FB_NSIZES; i++) if (FB_SIZES[i] >= g_textSize) { g_fbSScroll = tmax(0, i - FB_ROWS / 2); break; } } }
        else if (fbSmooth().has(mx, my)) { g_textAA = !g_textAA; g_fbOpen = 0; saveConfig(); }
        else if (fbVert().has(mx, my)) { g_textVert = !g_textVert; g_fbOpen = 0; saveConfig(); }
        else g_fbOpen = 0;
        g_cap = CAP_UI; return true;
    }
    if (g_fbOpen) { g_fbOpen = 0; return true; }
    return false;
}
static bool fontBarWheel(float dy) {
    if (!fontBarOn() || !g_fbOpen) return false;
    if (g_fbOpen == 1) g_fbScroll = tclamp(g_fbScroll - (int)(dy * 3), 0, tmax(0, (int)installedFonts().size() - fbFontRows()));
    else g_fbSScroll = tclamp(g_fbSScroll - (int)(dy * 3), 0, tmax(0, FB_NSIZES - FB_ROWS));
    return true;
}

static void drawAll() {
    g_nsw = 0;
    std::fill(g_ui.begin(), g_ui.end(), C_FACE);
    if (g_devRec) { DEV_EL("window face " + devHex(C_FACE)); for (int y = g_devArea.y0; y < g_devArea.y1; y++) for (int x = g_devArea.x0; x < g_devArea.x1; x++) devPx(x, y, C_FACE); }
    { DEV_CTX("window frame"); bevel4(0, 0, UW, UH, C_HILITE, C_LIGHT, C_SHADOW, C_DARK); }   // the concept's 4 px window frame
    { DEV_CTX("title bar"); drawTitle(); }
    { DEV_CTX("menu bar"); drawMenu(); }
    IRect F = LY.frame;
    { DEV_CTX("left panel"); etchedH(4, F.y0, F.x0 - 5); etchedH(4, F.y1 - 2, F.x0 - 5); }  // left panel's top and bottom lines (x 4..112)
    { DEV_CTX("toolbox"); drawToolbox(); }
    {
        DEV_CTX("scrollbars");
        float tot, vis, pos;
        scrollInfo(true, tot, vis, pos); drawScrollbar(LY.hsb, true, tot, vis, pos);
        scrollInfo(false, tot, vis, pos); drawScrollbar(LY.vsb, false, tot, vis, pos);
        fillRect(LY.vsb.x0, LY.hsb.y0, 16, 16, C_FACE);
    }
    { DEV_CTX("canvas frame"); bevelSunken(F.x0, F.y0, F.w(), F.h()); }                       // over the scrollbar's first column, like the concept
    { DEV_CTX("canvas"); fillRect(LY.view.x0, LY.view.y0, LY.view.w(), LY.view.h(), 0); }   // hole: the GPU draws the canvas (and 7B7B7B workspace) here
    { DEV_CTX("canvas overlays"); drawCanvasOverlays(); }
    { DEV_CTX("font bar"); drawFontBar(); }
    { DEV_CTX("layers panel"); drawLayers(); }
    { DEV_CTX("paint bar"); drawPalette(); }
    { DEV_CTX("status bar"); drawStatus(); }
    { DEV_CTX("toast"); drawToast(); }
    { DEV_CTX("achievement popup"); drawAchPopup(); }
    { DEV_CTX("recent list"); drawRecent(); }
    for (auto& d : g_dialogs) { DEV_CTX("dialog " + d->title); d->draw(); }
    { DEV_CTX("AI panel"); aiDraw(); }
    if (g_devMode && !g_devRec) devDrawOverlay();
}

// ---------------------------------------------------------------- tools: canvas input ----------------------------------------------------------------
static bool isShapeTool(int t) { return t == T_LINE || t == T_RECT || t == T_ELLIPSE || t == T_RRECT || t == T_BUBBLE; }
static bool isBrushTool(int t) { return t == T_PENCIL || t == T_BRUSH || t == T_CALLIG || t == T_ERASER || t == T_MARKER || t == T_STAMP || t == T_SHADER || t == T_AIRBRUSH; }
static void brushParams(float& r, bool& aa, int& kind) {
    kind = DAB_ROUND; aa = g_smooth;
    g_dabHatch = g_tool == T_BRUSH ? g_brushHatch : 0; g_dabHatchSp = 4.f * tclamp(g_fxScale, 1, 4);
    g_dabPP = g_tool == T_PENCIL && g_pencilPP;
    switch (g_tool) {
    case T_PENCIL: r = 0.5f; aa = false; break;
    case T_ERASER: r = g_eraserSize / 2.f; kind = DAB_SQUARE; aa = false; break;
    case T_CALLIG: r = g_brushSize / 2.f + 1; kind = DAB_NIB; aa = false; break;
    case T_MARKER: r = g_markerSize / 2.f; aa = true; break;
    case T_SHADER: r = g_shaderSize / 2.f; aa = true; break;
    default: r = g_brushSize / 2.f; if (g_brushSize <= 1) r = 0.5f;
    }
}
// ---- spray can: dense spray, and drips that run down from it ----
// Holding the can still builds up "dwell": the longer it stays in one spot, the more drips start there and
// the longer and thicker they get (drips keep being fed while the can stays near where they started).
struct Drip { float sx, sy, x, len, target, w, wob; u8 s; bool done; };
static std::vector<Drip> g_drips;
static float g_dripAnchorX = 0, g_dripAnchorY = 0, g_dwell = 0, g_dripAcc = 0;
static void dripDraw(Drip& d, float from, float to, IRect& out) {
    // the column from 'from' to 'to' (lengths below the start), full current width, wobbling a little
    float hw = d.w / 2;
    for (float l = tmax(0.f, from); l <= to; l += 0.5f) {
        float cx = d.x + sinf((d.sy + l) * 0.09f + d.wob) * tmin(1.5f, l * 0.02f), cy = d.sy + l;
        for (int x = (int)floorf(cx - hw); x <= (int)floorf(cx + hw); x++) {
            float c = tclamp(hw + 0.5f - fabsf(x + 0.5f - cx), 0.f, 1.f);
            covMax(g_act.covA, x, (int)floorf(cy), (int)(c * 255), d.s); out.add(x, (int)floorf(cy));
        }
    }
}
static void dripBulb(Drip& d, IRect& out) {   // the round blob a drip ends in
    float r = d.w * 0.5f + 0.9f, cx = d.x + sinf((d.sy + d.len) * 0.09f + d.wob) * tmin(1.5f, d.len * 0.02f), cy = d.sy + d.len;
    for (int y = (int)floorf(cy - r - 1); y <= (int)ceilf(cy + r + 1); y++) for (int x = (int)floorf(cx - r - 1); x <= (int)ceilf(cx + r + 1); x++) {
        float dd = sqrtf((x + .5f - cx) * (x + .5f - cx) + (y + .5f - cy) * (y + .5f - cy));
        float c = tclamp(r + 0.5f - dd, 0.f, 1.f); covMax(g_act.covA, x, y, (int)(c * 255), d.s); out.add(x, y);
    }
}
// the spray's real radius with the current cap; drips are sized from it (skinny cap: thin drips, fat cap: fat ones)
static float dripR() { return tmax(1.f, (float)g_airSize * SPRAY_CAPS[g_sprayCap].rScale); }
static float dripMaxW() { return tmax(1.5f, dripR() * 0.42f + 1.f); }
static float dripWidth(float heavy) {   // heavy 0..~3: how much paint is behind it
    float R = dripR(); return tclamp(R * (0.13f + 0.07f * heavy) * (0.8f + 0.4f * rndf()), 1.f, dripMaxW());
}
static void dripsStep(double dt, bool held, IRect& out) {
    float R = dripR();
    for (auto& d : g_drips) {
        if (d.done) continue;
        bool fed = held && (TS.lx - d.sx) * (TS.lx - d.sx) + (TS.ly - d.sy) * (TS.ly - d.sy) < R * R * 1.2f;
        if (fed) { d.target += (float)dt * 30.f; d.w = tmin(d.w + (float)dt * (0.15f + R * 0.03f), dripMaxW()); }
        float speed = 7.f + 80.f * tclamp((d.target - d.len) / 40.f, 0.f, 1.f);   // runs fast, eases to a stop at its end
        float nl = tmin(d.target, d.len + speed * (float)dt);
        if (fed && d.len > 0) dripDraw(d, 0, nl, out); else dripDraw(d, d.len, nl, out);   // a fed drip thickens all the way down
        d.len = nl;
        if (!fed && d.len >= d.target - 0.01f) { dripBulb(d, out); d.done = true; }
    }
}
// ---- wet paint: how much paint has landed on each pixel this stroke. Where it piles up the paint sags and
// drips run from the bottom edge of the wet patch, anywhere along the stroke, while spraying and for a moment after.
static std::vector<float> g_wet; static IRect g_wetBox; static float g_wetMax = 0, g_settleT = 0;
static const float WET_POOL = 9.f;   // paint hits on a pixel before it can start to run
static int g_poolDrips = 0, g_poolMinY = 1 << 30;   // for the self-test
static void wetReset() { size_t n = (size_t)g_doc.w * g_doc.h; if (g_wet.size() != n) g_wet.assign(n, 0.f); else if (!g_wetBox.empty()) { IRect r = g_wetBox.clipped(g_doc.w, g_doc.h); for (int y = r.y0; y < r.y1; y++) std::fill(&g_wet[(size_t)y * g_doc.w + r.x0], &g_wet[(size_t)y * g_doc.w + r.x0] + r.w(), 0.f); } g_wetBox = IRect(); g_wetMax = 0; }
static inline void wetAdd(int x, int y, float v) {
    if (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h || g_wet.empty()) return;
    float& w = g_wet[(size_t)y * g_doc.w + x]; w += v; if (w > g_wetMax) g_wetMax = w; g_wetBox.add(x, y);
}
static inline float wetAt(int x, int y) { return (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h || g_wet.empty()) ? 0.f : g_wet[(size_t)y * g_doc.w + x]; }
static void poolDrips(double dt, float rate) {
    IRect b = g_wetBox.clipped(g_doc.w, g_doc.h); if (b.empty() || g_wetMax < WET_POOL || g_drips.size() >= 400) return;
    float R = dripR(); u8 s = (u8)((int)(TS.dist / 4) & 255);
    int samples = (int)(12000 * dt) + 1;
    for (int k = 0; k < samples; k++) {
        int x = b.x0 + (int)(rndf() * b.w()), y = b.y0 + (int)(rndf() * b.h()); if (x >= b.x1 || y >= b.y1) continue;
        float w = wetAt(x, y); if (w < WET_POOL) continue;
        float excess = tmin(3.f, (w - WET_POOL) / WET_POOL);
        if (rndf() > (0.012f + 0.02f * excess) * rate) continue;
        // run down to the bottom edge of this wet patch: that is where the paint collects and lets go
        int by = y;   // (steps over the small holes a speckled spray leaves)
        while (by - y < 200) {
            float below = tmax(wetAt(x, by + 1), tmax(wetAt(x, by + 2), tmax(wetAt(x - 1, by + 1), wetAt(x + 1, by + 1))));
            if (below <= WET_POOL * 0.3f) break;
            by += wetAt(x, by + 1) > WET_POOL * 0.3f || wetAt(x - 1, by + 1) > WET_POOL * 0.3f || wetAt(x + 1, by + 1) > WET_POOL * 0.3f ? 1 : 2;
        }
        by = tmin(by, g_doc.h - 1);
        float dw = dripWidth(excess);
        float gap = 1e9f; for (auto& o : g_drips) if (fabsf(o.sy - by) < 30) gap = tmin(gap, fabsf(o.x - x) - (o.w + dw) * 0.5f);
        if (gap < 1.5f) continue;   // already a drip right here
        // starts a little up inside the paint, so the drip grows out of it instead of hanging below it
        float up = dw + 2.f + R * 0.15f;
        Drip dr; dr.sx = x + .5f; dr.sy = by + .5f - up; dr.x = dr.sx; dr.len = 0;
        dr.target = up + 8.f + excess * 45.f + rndf() * (15.f + excess * 30.f);
        dr.w = dw;
        dr.wob = rndf() * 6.28f; dr.s = s; dr.done = false; g_drips.push_back(dr);
        g_poolDrips++; g_poolMinY = tmin(g_poolMinY, by);
        // that spot has given up its paint
        for (int yy = by - 6; yy <= by + 1; yy++) for (int xx = x - 3; xx <= x + 3; xx++) if (xx >= 0 && yy >= 0 && xx < g_doc.w && yy < g_doc.h) g_wet[(size_t)yy * g_doc.w + xx] *= 0.35f;
        if (g_drips.size() >= 400) break;
    }
}
static void dripsFinish() {   // something else needs the picture now: the drips still running jump to their ends
    IRect out;
    for (auto& d : g_drips) if (!d.done) { dripDraw(d, d.len, d.target, out); d.len = d.target; dripBulb(d, out); d.done = true; }
    g_drips.clear(); g_dripping = false;
    if (!out.empty()) { g_act.dirty.add(out); recompose(out); }
}
// after the button is let go the drips keep running, slow down and settle; then the stroke becomes one undo step
static void dripsRelease() {
    bool any = false;
    for (auto& d : g_drips) if (!d.done) { d.target += 3.f + d.w * 2.5f + rndf() * 8.f; any = true; }   // a little momentum
    g_settleT = 0;
    g_dripping = any || g_wetMax >= WET_POOL;   // heavy paint can still sag and let go after the can stops
}
static void dripsSettle(double dt) {
    if (!g_dripping) return;
    if (!g_act.on) { g_drips.clear(); g_dripping = false; return; }
    g_settleT += (float)dt;
    if (g_settleT < 1.5f) poolDrips(dt, 1.f - g_settleT / 1.5f);   // the wet paint sags for a moment, less and less
    IRect out; dripsStep(dt, false, out);
    if (!out.empty()) { g_act.dirty.add(out); recompose(out); }
    bool running = false; for (auto& d : g_drips) if (!d.done) running = true;
    if (!running && g_settleT >= 1.5f) { g_drips.clear(); g_dripping = false; actEnd(); }
}
// paint that builds up: each faint dot covers part of what is still uncovered
static inline void covBuild(std::vector<u8>& cv, int x, int y, int v, u8 s) {
    if (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h || v <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; int c = cv[i], nc = c + (tmin(v, 255) * (255 - c) + 254) / 255;
    if (nc > c) { if (&cv == &g_act.covA) g_act.sdist[i] = s; cv[i] = (u8)tmin(nc, 255); }
}
// blotchy value noise for the overspray mist (0..1), different every stroke
static u32 g_mistSeed = 1;
static float mistNoise(float x, float y) {
    auto h = [](int i, int j) { u32 k = (u32)i * 73856093u ^ (u32)j * 19349663u ^ g_mistSeed * 83492791u; k ^= k >> 13; k *= 0x5bd1e995u; k ^= k >> 15; return (k & 0xFFFF) / 65535.f; };
    auto one = [&](float fx, float fy) {
        int ix = (int)floorf(fx), iy = (int)floorf(fy); float u = fx - ix, v = fy - iy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
        float a = h(ix, iy), b = h(ix + 1, iy), c = h(ix, iy + 1), d = h(ix + 1, iy + 1);
        return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
    };
    return one(x * 0.11f, y * 0.11f) * 0.65f + one(x * 0.31f + 17.f, y * 0.31f + 5.f) * 0.35f;
}
static const double SPRAY_FLOW = 2.6;   // how much paint comes out: piles up solid fast, and wet enough to run soon
static float g_sprayPX = 0, g_sprayPY = 0;   // where the can was last frame: paint is laid along the path, no gaps
// caps (nozzles) for the spray can: SprayCap / SPRAY_CAPS are in state.h
static void sprayFrame(double dt) {
    if (!g_act.on || g_tool != T_AIRBRUSH || TS.btn < 0) return;
    const SprayCap& C = SPRAY_CAPS[g_sprayCap];
    float R = tmax(1.f, (float)g_airSize * C.rScale); u8 s = (u8)((int)(TS.dist / 4) & 255);
    float px = g_sprayPX, py = g_sprayPY, mvx = TS.lx - px, mvy = TS.ly - py, mv = sqrtf(mvx * mvx + mvy * mvy);
    g_sprayPX = TS.lx; g_sprayPY = TS.ly;
    float ca = cosf(C.ang), sa = sinf(C.ang);
    auto shape = [&](float a, float d, float& ox, float& oy) {   // the cap's spray shape: a circle, or a tilted flat ellipse
        float ex = cosf(a) * d * C.sx, ey = sinf(a) * d * C.sy; ox = ex * ca - ey * sa; oy = ex * sa + ey * ca;
    };
    // core: lots of paint, a solid patch in about half a second, plus more when sweeping so fast strokes stay covered
    TS.airAcc += (dt * (1800 + R * R * 22.0 * C.sx * C.sy) + mv * R * 3.0) * C.rate * SPRAY_FLOW;
    int n = (int)TS.airAcc; TS.airAcc -= n; n = tmin(n, 300000);
    int nBase = (int)(n / SPRAY_FLOW);   // the mist keeps its old amount
    IRect out;
    for (int i = 0; i < n; i++) {
        float t = rndf(), a = rndf() * 6.2831853f, k = powf(rndf(), C.expo), d = k * R, ox, oy; shape(a, d, ox, oy);
        int v = 255; if (C.soft > 0 && k > 1 - C.soft) v = (int)(255 * (1 - (k - (1 - C.soft)) / C.soft) * (0.5f + 0.5f * rndf()));   // feathered edge
        int x = (int)floorf(px + mvx * t + ox), y = (int)floorf(py + mvy * t + oy);
        covBuild(g_act.covA, x, y, v, s); out.add(x, y); wetAdd(x, y, v / 255.f);
    }
    // overspray: faint, blotchy mist that thins out past the edge of the spray
    float os = tmin(1.5f, g_overspray / 100.f * C.os);
    if (os > 0) {
        float reach = R * (0.4f + 2.6f * os) + 3.f;   // how far past the edge it can land
        int m = tmin((int)(nBase * (0.5f + 2.5f * os)), 200000);
        for (int i = 0; i < m; i++) {
            float t = rndf(), a = rndf() * 6.2831853f, u = powf(rndf(), 1.6f);    // most of it close to the edge
            float d = R * 0.75f + u * (reach + R * 0.25f), ox, oy; shape(a, d, ox, oy);
            float fx = px + mvx * t + ox, fy = py + mvy * t + oy;
            float fade = 1.f - u; fade *= fade;
            float nz = mistNoise(fx, fy); nz = tclamp((nz - 0.15f) * 1.5f, 0.f, 1.f);
            int v = (int)((40.f + 150.f * os) * fade * nz * (0.4f + 0.6f * rndf()));
            int x = (int)floorf(fx), y = (int)floorf(fy);
            covBuild(g_act.covA, x, y, v, s); out.add(x, y);
        }
    }
    // dwell: how long the can has stayed near one spot
    float mx = TS.lx - g_dripAnchorX, my = TS.ly - g_dripAnchorY;
    if (mx * mx + my * my > R * R * 0.36f) { g_dripAnchorX = TS.lx; g_dripAnchorY = TS.ly; g_dwell *= 0.35f; }
    else g_dwell += (float)dt;
    // new drips: a few even while moving, many more the longer the can stays put
    g_dripAcc += (float)dt * (2.2f * tmax(1.f, R / 8.f) + tclamp(g_dwell - 0.2f, 0.f, 2.f) * 1.6f);
    while (g_dripAcc >= 1.f && g_drips.size() < 400) {
        g_dripAcc -= 1.f;
        // start somewhere across the lower part of the sprayed circle, away from the drips already running here
        float bx = 0, by = 0, best = -1;
        for (int k = 0; k < 6; k++) {
            float a = rndf() * 3.14159f, d = sqrtf(rndf()) * R * 0.85f, x = TS.lx + cosf(a) * d, y = TS.ly + sinf(a) * d * 0.5f, gap = 1e9f;
            for (auto& o : g_drips) if (fabsf(o.sy - y) < R * 2) gap = tmin(gap, fabsf(o.x - x));
            if (gap > best) { best = gap; bx = x; by = y; }
        }
        Drip dr; dr.sx = bx; dr.sy = by; dr.x = bx; dr.len = 0;
        dr.target = 6.f + g_dwell * 40.f + rndf() * (10.f + g_dwell * 25.f);
        dr.w = dripWidth(tmin(3.f, g_dwell * 1.2f));
        dr.wob = rndf() * 6.28f; dr.s = s; dr.done = false; g_drips.push_back(dr);
    }
    poolDrips(dt, 1.f);
    dripsStep(dt, true, out);
    if (!out.empty()) { g_act.dirty.add(out); recompose(out); }
}
// ---- balloons (goochie): click to tie one on; they bob over the picture until something pops them ----
static void balloonPlace(int btn, float cx, float cy) {
    if ((int)g_doc.balloons.size() >= MAX_BALLOONS) { toast("That's as many balloons as one picture can hold", 2.0); return; }
    finishPending(); selCommit();
    u32 c = btn == 1 ? g_bg : g_fg; if (!CA(c)) c = HEX(0xE02030);   // a see-through colour: a red one
    Balloon b = {}; b.x = cx; b.y = cy; b.r = tmax(4.f, g_balloonSize / 2.f); b.phase = rndf() * BALLOON_TAU; b.col = withA(c, 255); b.seed = (u32)(rndf() * 1e9f);
    b.col2 = btn == 1 ? g_fg : g_bg; if (g_fx || g_pattern) b.paint = (u32)(g_fx & 255) | (u32)(g_pattern & 255) << 8 | (u32)(tclamp(g_fxScale, 1, 128) - 1) << 16;
    DocShape before = captureShape(); b.born = balloonBorn(); g_doc.balloons.push_back(b); pushShapeUndo("Balloon", before);
}
// pop every balloon touching the circle (x, y, rad) as it is right now; rubber shreds fly off on screen
static int balloonsPopCircle(float x, float y, float rad) {
    auto hits = [&](const Balloon& b, float& cx, float& cy) {
        balloonCenter(b, (float)g_fxTime, cx, cy);
        float dx = (x - cx) / (b.r + rad), dy = (y - cy) / (b.r * 1.18f + rad); return dx * dx + dy * dy <= 1.f;
    };
    { bool any = false; float a, c; for (auto& b : g_doc.balloons) if (hits(b, a, c)) { any = true; break; } if (!any) return 0; }
    DocShape before = captureShape(); int n = 0;
    for (size_t i = 0; i < g_doc.balloons.size();) {
        const Balloon& b = g_doc.balloons[i]; float cx, cy;
        if (!hits(b, cx, cy)) { i++; continue; }
        float ux = (originX() + cx * g_zoom) / g_scale, uy = (originY() + cy * g_zoom) / g_scale, ur = b.r * g_zoom / g_scale;
        for (int k = 0; k < 26; k++) {
            float a = rndf() * BALLOON_TAU, v = (60 + rndf() * 160) * tmax(1.f, ur / 30.f);
            u32 bit = balloonRubber(b, (int)(cosf(a) * b.r * 0.6f), (int)(sinf(a) * b.r * 0.7f), (float)g_fxTime); if (!bit) bit = b.col;   /* shreds of the paint it had there */
            g_parts.push_back({ ux + cosf(a) * ur * 0.6f, uy + sinf(a) * ur * 0.7f, cosf(a) * v, sinf(a) * v - 50, 0.25f + rndf() * 0.35f, k % 5 == 0 ? HEX(0xFFFFFF) : bit });
        }
        g_doc.balloons.erase(g_doc.balloons.begin() + i); n++;
    }
    if (n) { pushShapeUndo(n == 1 ? "Pop balloon" : "Pop balloons", before); toast(n == 1 ? "Pop!" : fmt("Pop! x%d", n), 1.2); achAdd("pops", n); }
    return n;
}
static int balloonsPopSegment(float x0, float y0, float x1, float y1, float rad) {   // along a line (the laser beam)
    float len = hypotf(x1 - x0, y1 - y0); int steps = tmax(1, (int)ceilf(len / tmax(2.f, rad))), n = 0;
    for (int s = 0; s <= steps && !g_doc.balloons.empty(); s++) { float t = (float)s / steps; n += balloonsPopCircle(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, rad); }
    return n;
}
// (the balloons themselves are drawn by the GPU, straight over the layers: balloonTop in shaders/screen.frag)

// ---- bomb: a lit bomb sits on the picture, the fuse burns down, then it blows the paint apart ----
struct Bomb { float x, y, t, R; LayerP L; u32 seed; };
static std::vector<Bomb> g_bombs;
struct Blast { float x, y, t, R; };   // the flash / shock ring drawn for a moment after a bang
static std::vector<Blast> g_blasts;
static const float BOMB_FUSE = 1.8f;
static void bombAt(float cx, float cy) {
    finishPending(); selCommit();
    Bomb b; b.x = cx; b.y = cy; b.t = 0; b.R = g_bombSize / 2.f; b.L = g_doc.layers[g_doc.active]; b.seed = (u32)(rndf() * 1e9f) + 1;
    g_bombs.push_back(b);
}
static inline float bombHash(int x, int y, u32 s) { u32 k = (u32)x * 73856093u ^ (u32)y * 19349663u ^ s * 83492791u; k ^= k >> 13; k *= 0x5bd1e995u; k ^= k >> 15; return (k & 0xFFFF) / 65535.f; }
static float bombNoise(float x, float y, u32 s) {   // smooth value noise 0..1
    int ix = (int)floorf(x), iy = (int)floorf(y); float u = x - ix, v = y - iy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    float a = bombHash(ix, iy, s), b = bombHash(ix + 1, iy, s), c = bombHash(ix, iy + 1, s), d = bombHash(ix + 1, iy + 1, s);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
static inline u32 mixCol(u32 a, u32 b, float t) {
    t = tclamp(t, 0.f, 1.f);
    return RGBA((int)(CR(a) + (CR(b) - (int)CR(a)) * t), (int)(CG(a) + (CG(b) - (int)CG(a)) * t), (int)(CB(a) + (CB(b) - (int)CB(a)) * t), (int)(CA(a) + (CA(b) - (int)CA(a)) * t));
}
// darken a colour by k (0 = unchanged, 1 = black), keeping its alpha
static u32 bombDarken(u32 c, float k) {
    float m = 1.f - tclamp(k, 0.f, 1.f);
    return RGBA((int)(CR(c) * m), (int)(CG(c) * m), (int)(CB(c) * m), CA(c));
}
static void bombExplode(const Bomb& b) {
    // the layer it was dropped on (or the active one if that layer is gone)
    int li = -1; for (int i = 0; i < (int)g_doc.layers.size(); i++) if (g_doc.layers[i] == b.L) li = i;
    int keep = g_doc.active; if (li >= 0) g_doc.active = li;
    actBegin("Bomb"); g_doc.active = keep;
    Layer& L = *g_act.L; const std::vector<u32>& S = g_act.sc; const std::vector<u32>& SF = g_act.sf;
    int W = g_doc.w, H = g_doc.h; float R = tmax(4.f, b.R), cx = b.x, cy = b.y; u32 sd = b.seed;
    IRect box = mkRect((int)floorf(cx - R * 1.9f), (int)floorf(cy - R * 1.9f), (int)ceilf(R * 3.8f) + 1, (int)ceilf(R * 3.8f) + 1).clipped(W, H);
    if (box.empty()) { actEnd(); return; }
    auto put = [&](int x, int y, u32 c, u32 f) {   // honours the selection
        if (x < 0 || y < 0 || x >= W || y >= H) return; int s = selAt(x, y); if (!s) return;
        size_t i = (size_t)y * W + x; if (s < 255) { c = mixCol(L.col[i], c, s / 255.f); if (s < 128) f = L.fx[i]; }
        L.col[i] = c; L.fx[i] = f;
    };
    auto srcAt = [&](int x, int y, u32& c, u32& f) { x = tclamp(x, 0, W - 1); y = tclamp(y, 0, H - 1); size_t i = (size_t)y * W + x; c = S[i]; f = SF[i]; };
    // 1. blast: a smooth warp, no confetti. The picture is stretched outward from the bang (more along some rays than
    //    others), rippled by rings of shock waves, and only a few patches near the middle are left gritty and broken up.
    const float reach = R * 1.6f, wave = tmax(5.f, R * 0.32f);
    parRows(box.y0, box.y1, (i64)box.w() * 16, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
        float dx = x + .5f - cx, dy = y + .5f - cy, d = sqrtf(dx * dx + dy * dy), nd = d / reach; if (nd >= 1.f) continue;
        float ang = atan2f(dy, dx), fall = 1.f - nd, fall2 = fall * fall;
        float n1 = bombNoise(x * 0.05f, y * 0.05f, sd), n2 = bombNoise(x * 0.22f, y * 0.22f, sd + 7);
        // rays: smooth noise around the circle (wrapped, so there is no seam) picks which directions get stretched hardest
        float ray = bombNoise(cosf(ang) * 3.2f + 10, sinf(ang) * 3.2f + 10, sd + 11), rayFine = bombNoise(cosf(ang) * 9.f + 30, sinf(ang) * 9.f + 30, sd + 12);
        float streak = tclamp((ray - 0.35f) * 1.8f, 0.f, 1.f) * 0.7f + rayFine * 0.3f;
        // stretched outward: each pixel shows what was nearer the bang (identity at the rim, so there's no seam)
        float sdist = d * (1.f - fall2 * (0.45f + 0.45f * streak));
        // ripples: rings of radial push / pull that fade toward the rim
        sdist += sinf(d / wave * 6.2831853f - (n1 - 0.5f) * 2.f) * wave * 0.28f * fall;
        // a gentle swirl so the rings wobble instead of being perfect circles
        float sang = ang + (n1 - 0.5f) * 0.5f * fall2;
        float sx = cx + cosf(sang) * tmax(0.f, sdist), sy = cy + sinf(sang) * tmax(0.f, sdist);
        // keep some of the noise: patchy grit, strongest in the middle
        float grit = tclamp((n2 - 0.58f) * 5.f, 0.f, 1.f) * fall2;
        if (grit > 0 && bombHash(x, y, sd + 5) < 0.4f + 0.6f * grit) {
            float j = grit * R * 0.12f + 1.f;
            sx += (bombHash(x, y, sd + 1) - 0.5f) * 2 * j; sy += (bombHash(x, y, sd + 2) - 0.5f) * 2 * j;
        }
        u32 c, f; srcAt((int)floorf(sx), (int)floorf(sy), c, f);
        put(x, y, c, f);   // 2. nothing is darkened: only moved
    } });
    // 3. debris: bits of the area's own paint flung out past the edge, in their own colours; empty spots throw nothing
    int nDeb = (int)(R * R * 0.25f) + 80;
    for (int i = 0; i < nDeb; i++) {
        float a = rndf() * 6.2831853f, from = sqrtf(rndf()) * R * 0.8f;
        u32 c, f; srcAt((int)(cx + cosf(a) * from), (int)(cy + sinf(a) * from), c, f);
        if (!CA(c)) continue;
        float to = R * (0.85f + powf(rndf(), 2.f) * 0.95f); int sz = rndf() < 0.25f ? 2 : 1;
        int px = (int)floorf(cx + cosf(a) * to), py = (int)floorf(cy + sinf(a) * to);
        for (int yy = 0; yy < sz; yy++) for (int xx = 0; xx < sz; xx++) put(px + xx, py + yy, c, f);
    }
    g_act.dirty = box; ballsStay(box); layerTouch(L, box); actEnd();
    balloonsPopCircle(cx, cy, R * 1.6f);   // the blast pops balloons
    // sparks and a flash on screen
    float ux = (originX() + cx * g_zoom) / g_scale, uy = (originY() + cy * g_zoom) / g_scale, ur = R * g_zoom / g_scale;
    int np = 80 + (int)tmin(400.f, ur * 2);
    for (int i = 0; i < np; i++) {
        float a = rndf() * 6.2831853f, v = (40 + rndf() * 260) * tmax(1.f, ur / 60.f); static const u32 cs[4] = { 0xFFFF80, 0xFF8000, 0xFF2000, 0x303030 };
        g_parts.push_back({ ux, uy, cosf(a) * v, sinf(a) * v - 60, 0.4f + rndf() * 0.7f, HEX(cs[i & 3]) });
    }
    g_blasts.push_back({ cx, cy, 0, R });
}
// the bomb on the canvas is the toolbox's own 22 x 22 bomb (SK_TOOL[T_BOMB]) copied pixel for pixel, always the
// same size: a bigger blast is a bigger pile of them (bombCount). Its pixels are sorted once into the ball, the
// wick (dark pixels above the ball) and the spark (the yellow starburst).
struct BombSprite { std::vector<int> ball, wick, spark; float cx = 11, cy = 14, sx = 0, sy = 0, bw = 14; };
static const BombSprite& bombSprite() {
    static BombSprite S; static bool done = false; if (done) return S; done = true;
    const u32* px = SK_TOOL[T_BOMB]; if (!px) return S;
    auto yellow = [](u32 c) { return CR(c) > 160 && CG(c) > 160 && CB(c) < 120; };
    int top = 22;   // the ball starts at the first row with a wide run of dark pixels
    for (int y = 0; y < 22 && top == 22; y++) { int n = 0; for (int x = 0; x < 22; x++) if (px[y * 22 + x] && !yellow(px[y * 22 + x])) n++; if (n >= 4) top = y; }
    float x0 = 22, x1 = 0, y0 = 22, y1 = 0, ssx = 0, ssy = 0;
    for (int y = 0; y < 22; y++) for (int x = 0; x < 22; x++) {
        u32 c = px[y * 22 + x]; if (!c) continue; int k = y * 22 + x;
        if (yellow(c)) { S.spark.push_back(k); ssx += x + .5f; ssy += y + .5f; }
        else if (y < top) S.wick.push_back(k);
        else { S.ball.push_back(k); x0 = tmin(x0, (float)x); x1 = tmax(x1, x + 1.f); y0 = tmin(y0, (float)y); y1 = tmax(y1, y + 1.f); }
    }
    std::sort(S.wick.begin(), S.wick.end());   // top of the wick first: that end burns away first
    if (!S.ball.empty()) { S.cx = (x0 + x1) / 2; S.cy = (y0 + y1) / 2; S.bw = x1 - x0; }
    if (!S.spark.empty()) { S.sx = ssx / S.spark.size(); S.sy = ssy / S.spark.size(); }
    return S;
}
static float bombPixel() { return tmax(1.f, g_zoom / g_scale); }   // UI px per icon pixel
// the pile: goochie: "they shouldn't always be distributed evenly and also they should draw back to front". Bombs thrown
// at random into a circle round the click, some leaning on each other, some with a gap, different every time; none so
// close that it hides another. Places are in whole icon pixels from the click to the middle of each ball, the furthest
// back (highest up) first: they drop in and are drawn in that order, so a new one always lands in front.
static std::vector<PileSpot> bombPile(const Bomb& b) {
    std::vector<PileSpot> v; int n = bombCount((int)lroundf(b.R * 2)); if (n == 1) { v.push_back({ 0, 0 }); return v; }
    const float bw = bombSprite().bw, reach = bw * 0.5f * sqrtf((float)n) * 1.02f; float mx = 0, my = 0;
    for (int k = 0; k < n; k++) {
        PileSpot best = { 0, 0 }; float bestD = -1, want = bw * (0.55f + 0.45f * bombHash(k, 5, b.seed));   // how near its neighbours this one may lie
        for (int t = 0; t < 60 && bestD < want; t++) {
            float a = bombHash(k * 64 + t, 1, b.seed) * 6.2831853f, r = reach * powf(bombHash(k * 64 + t, 2, b.seed), k * 3 < n ? 1.1f : 0.6f), d = 1e9f;   // the first few near the middle, so it's never hollow
            PileSpot s = { cosf(a) * r, sinf(a) * r }; for (auto& o : v) d = tmin(d, hypotf(o.x - s.x, o.y - s.y));
            if (d > bestD) { bestD = d; best = s; }
        }
        v.push_back(best); mx += best.x / n; my += best.y / n;
    }
    for (auto& s : v) { s.x = floorf(s.x - mx + .5f); s.y = floorf(s.y - my + .5f); }
    std::stable_sort(v.begin(), v.end(), [](const PileSpot& p, const PileSpot& q) { return p.y < q.y; });
    return v;
}
// bomb k of a pile drops in a moment after the one before it and bounces once; false = not there yet
static bool bombDrop(const Bomb& b, int k, int n, float& dy) {
    dy = 0; if (k == 0) return true;
    float t = b.t - k * tmin(0.07f, 0.8f / n); if (t < 0) return false;
    if (t < 0.14f) { float u = t / 0.14f; dy = -floorf(30 * (1 - u * u)); }
    else if (t < 0.24f) { float u = (t - 0.14f) / 0.1f; dy = -floorf(12 * u * (1 - u) + .5f); }
    return true;
}
// how much wick bomb k has left: they burn a little unevenly but all run out at the bang
static float bombLeft(const Bomb& b, int k) {
    float left = 1.f - tclamp(b.t / BOMB_FUSE, 0.f, 1.f);
    return k ? powf(left, 0.75f + 0.6f * bombHash(k, 77, b.seed)) : left;
}
static int bombWickLeft(float left) { int n = (int)bombSprite().wick.size(); return tclamp((int)ceilf(left * n), 0, n); }
// how far the spark has moved down the wick (icon pixels): from the original top of the wick to the top of what's left
static void bombSparkShift(float left, float& dx, float& dy) {
    const BombSprite& S = bombSprite(); dx = dy = 0; int n = (int)S.wick.size(), keep = bombWickLeft(left);
    if (!n || keep == n) return;
    int a = S.wick[0], b = S.wick[tmin(n - 1, n - keep)];
    dx = (float)(b % 22 - a % 22); dy = (float)(b / 22 - a / 22);
}
static void bombTip(float left, float& ix, float& iy) { float dx, dy; bombSparkShift(left, dx, dy); ix = bombSprite().sx + dx - .5f; iy = bombSprite().sy + dy - .5f; }
static void bombsUpdate(double dt) {
    for (auto& b : g_blasts) b.t += (float)dt;
    g_blasts.erase(std::remove_if(g_blasts.begin(), g_blasts.end(), [](const Blast& b) { return b.t > 0.35f; }), g_blasts.end());
    for (size_t i = 0; i < g_bombs.size();) {
        Bomb& b = g_bombs[i]; b.t += (float)dt;
        // sparks off the burning fuses (a big pile doesn't throw many times more of them)
        std::vector<PileSpot> pile = bombPile(b); int n = (int)pile.size();
        for (int k = 0; k < n; k++) {
            float left = bombLeft(b, k), dy; if (left <= 0 || !bombDrop(b, k, n, dy) || rndf() >= 0.6f * tmin(1.f, 3.f / n)) continue;
            float ps = bombPixel(), bx = (originX() + b.x * g_zoom) / g_scale, by = (originY() + b.y * g_zoom) / g_scale, ix, iy; bombTip(left, ix, iy);
            float tx = bx + (pile[k].x + ix + 0.5f - bombSprite().cx) * ps, ty = by + (pile[k].y + dy + iy + 0.5f - bombSprite().cy) * ps;
            float a = rndf() * 6.2831853f, v = 30 + rndf() * 60;
            g_parts.push_back({ tx, ty, cosf(a) * v, sinf(a) * v - 40, 0.15f + rndf() * 0.25f, rndf() < 0.5f ? HEX(0xFFE060) : HEX(0xFF8020) });
        }
        if (b.t >= BOMB_FUSE && !g_act.on && !TS.textOn) { Bomb done = b; g_bombs.erase(g_bombs.begin() + i); bombExplode(done); continue; }
        i++;
    }
}
// the bomb itself on the canvas: black ball, shine, cap, the fuse getting shorter and a spark on its tip
static void drawBombs() {
    for (auto& b : g_blasts) {   // white-hot flash, then a ring running outward
        int ux = cxToUI(b.x), uy = cyToUI(b.y); float r = b.R * g_zoom / g_scale * (0.3f + b.t / 0.35f * 0.9f);
        if (b.t < 0.08f) { int rr = (int)(r * 0.8f); for (int y = -rr; y <= rr; y++) for (int x = -rr; x <= rr; x++) if (x * x + y * y <= rr * rr) pset(ux + x, uy + y, (x * x + y * y) < rr * rr / 3 ? C_WHITE : HEX(0xFFE080)); }
        int n = (int)(r * 6.3f) + 8; for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; for (int k = 0; k < 2; k++) pset(ux + (int)lroundf(cosf(a) * (r - k)), uy + (int)lroundf(sinf(a) * (r - k)), k ? HEX(0xFF8000) : HEX(0xFFFFA0)); }
    }
    // every bomb of every pile, back to front (by where it lies, not where it is while dropping), so piles that overlap mix properly
    std::vector<std::vector<PileSpot>> piles; struct Item { float y; int b, k; }; std::vector<Item> items;
    for (size_t i = 0; i < g_bombs.size(); i++) {
        piles.push_back(bombPile(g_bombs[i]));
        for (size_t k = 0; k < piles[i].size(); k++) items.push_back({ g_bombs[i].y * g_zoom / g_scale + piles[i][k].y * bombPixel(), (int)i, (int)k });
    }
    std::stable_sort(items.begin(), items.end(), [](const Item& p, const Item& q) { return p.y < q.y; });
    {
      for (const Item& it : items) {
        const Bomb& b = g_bombs[it.b]; const std::vector<PileSpot>& pile = piles[it.b]; const int k = it.k, n = (int)pile.size();
        float dy; if (!bombDrop(b, k, n, dy)) continue;
        float left = bombLeft(b, k), ps = bombPixel();
        float ux = (originX() + b.x * g_zoom) / g_scale + pile[k].x * ps, uy = (originY() + b.y * g_zoom) / g_scale + (pile[k].y + dy) * ps;
        bool blink = b.t > BOMB_FUSE * 0.8f && (((int)(g_now * 16) + k) & 1);
        const BombSprite& S = bombSprite(); const u32* spr = SK_TOOL[T_BOMB]; if (!spr) continue;
        auto block = [&](float ix, float iy, u32 c) {   // one icon pixel, blown up
            int x0 = (int)floorf(ux + (ix - S.cx) * ps), y0 = (int)floorf(uy + (iy - S.cy) * ps);
            int x1 = (int)floorf(ux + (ix + 1 - S.cx) * ps), y1 = (int)floorf(uy + (iy + 1 - S.cy) * ps);
            fillRect(x0, y0, tmax(1, x1 - x0), tmax(1, y1 - y0), c);
        };
        // a white outline one icon pixel wide round the ball and what's left of the wick, part of the sprite:
        // worked out on the unscaled 22 x 22 icon and zoomed with it (it also keeps the bombs of a pile apart)
        {
            u8 m[24][24] = {};   // icon pixels, shifted by 1 so the outline fits round the edge
            for (int k : S.ball) m[k / 22 + 1][k % 22 + 1] = 1;
            int nw0 = (int)S.wick.size(), keep0 = bombWickLeft(left);
            for (int i = nw0 - keep0; i < nw0; i++) m[S.wick[i] / 22 + 1][S.wick[i] % 22 + 1] = 1;
            for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) {
                if (m[y][x]) continue;
                bool edge = (x > 0 && m[y][x - 1]) || (x < 23 && m[y][x + 1]) || (y > 0 && m[y - 1][x]) || (y < 23 && m[y + 1][x]);
                if (edge) block((float)(x - 1), (float)(y - 1), C_WHITE);
            }
        }
        // the ball exactly as in the toolbox (its dark pixels flash red just before the bang)
        for (int k : S.ball) { u32 c = spr[k]; if (blink && CR(c) < 80 && CG(c) < 80 && CB(c) < 80) c = HEX(0xD02010); block((float)(k % 22), (float)(k / 22), c); }
        // the wick, burning away from its top end
        int nw = (int)S.wick.size(), keep = bombWickLeft(left);
        for (int i = nw - keep; i < nw; i++) block((float)(S.wick[i] % 22), (float)(S.wick[i] / 22), spr[S.wick[i]]);
        // the toolbox's spark, riding down the wick and flickering
        if (left > 0) {
            float dx, dy; bombSparkShift(left, dx, dy);
            for (int k : S.spark) {
                float r = rndf(); if (r < 0.25f) continue;
                u32 c = r < 0.8f ? spr[k] : r < 0.92f ? C_WHITE : HEX(0xFF8000);
                block(k % 22 + dx, k / 22 + dy, c);
            }
        }
      }
    }
}
static void pickAt(int x, int y, int btn) {
    if (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h) return;
    u32 c = compositeAt(g_doc, x, y, 0, false); int fx = 0;
    for (int i = (int)g_doc.layers.size() - 1; i >= 0; i--) { Layer& L = *g_doc.layers[i]; size_t k = (size_t)y * g_doc.w + x; if (L.visible && CA(L.col[k]) > 0) { fx = L.fx[k] & 255; break; } }
    if (!CA(c)) c = 0; else c = withA(c, CA(c));
    if (fx > FX_COUNT) fx = 0;   // grass is a tool, not a shader paint
    if (btn == 1) g_bg = c; else { g_fg = c; g_fx = fx; }
    g_tool = g_prevTool == T_PICKER ? T_PENCIL : g_prevTool;
}
// ---------------------------------------------------------------- drift car ----------------------------------------------------------------
// A little top-down car, a rigid body on four tires. You hold it by the front passenger tire (a stiff spring from the
// cursor to that tire) and fling it about. Each tire grips sideways up to a limit and then slides; a sliding tire lays
// down a tire mark in the paint (your colour / dither / shader), darker the harder it slides. Let go and it coasts and
// spins out until it stops. Everything from grabbing it to it stopping is one undo step.
struct DriftCar {
    bool placed = false, held = false;
    float x = 0, y = 0, a = -1.5707963f, vx = 0, vy = 0, w = 0, gx = 0, gy = 0;
    float lx[4] = {}, ly[4] = {}, dist[4] = {}; bool last = false;
    float slip[4] = {};   // how hard each tire is sliding (px / s sideways), for the marks and the wheel smoke
};
static DriftCar g_car;
static const char* DRIFT_ACT = "Drift Car";
static void driftWheelLocal(int i, float& fx, float& sx) {   // 0 front driver, 1 front passenger, 2 rear driver, 3 rear passenger
    float L = (float)g_driftSize, W = L * 0.48f;
    fx = i < 2 ? L * 0.31f : -L * 0.31f; sx = (i % 2 ? 1.f : -1.f) * W * 0.5f;
}
static void driftWheelPos(const DriftCar& c, int i, float& wx, float& wy) {
    float fx, sx; driftWheelLocal(i, fx, sx); float ca = cosf(c.a), sa = sinf(c.a);
    wx = c.x + ca * fx - sa * sx; wy = c.y + sa * fx + ca * sx;   // forward (cos, sin), passenger side (-sin, cos)
}
static bool driftMine() { return g_act.on && g_act.what == DRIFT_ACT; }
static void driftDown(int btn, float cx, float cy) {
    DriftCar& C = g_car; float L = (float)g_driftSize;
    if (!C.placed || hypotf(cx - C.x, cy - C.y) > L * 0.9f) {   // put the car down with its passenger front tire under the cursor
        C.placed = true; C.a = -1.5707963f; C.vx = C.vy = C.w = 0;
        float fx, sx; driftWheelLocal(1, fx, sx); float ca = cosf(C.a), sa = sinf(C.a);
        C.x = cx - (ca * fx - sa * sx); C.y = cy - (sa * fx + ca * sx);
    }
    C.held = true; C.gx = cx; C.gy = cy;
    if (!driftMine()) {
        if (g_act.on) actEnd();
        selCommit(); actBegin(DRIFT_ACT); setupPaint(btn); g_act.opacity = 0.85f; C.last = false;
    }
}
static void driftFrame(double dt) {
    DriftCar& C = g_car; if (!C.placed) return;
    if (g_tool != T_DRIFT) { C.held = false; C.vx = C.vy = C.w = 0; return; }
    const float L = (float)g_driftSize, W = L * 0.48f, m = 1.f, I = m * (L * L + W * W) / 12.f;
    static const float GRIP[3] = { 380.f, 1300.f, 3200.f };   // how hard the tires can push before they slide (px/s^2 for the whole car)
    const float cap = GRIP[g_driftGrip] * m / 4.f, tw = tmax(2.f, L * 0.085f);
    bool mine = driftMine(); IRect dirty;
    if (!C.last) { for (int i = 0; i < 4; i++) driftWheelPos(C, i, C.lx[i], C.ly[i]); C.last = true; }
    int n = tclamp((int)ceil(dt * 240.0), 1, 40); float h = (float)dt / n;
    for (int step = 0; step < n; step++) {
        float Fx = 0, Fy = 0, T = 0, ca = cosf(C.a), sa = sinf(C.a);
        auto applyAt = [&](float px, float py, float fx, float fy) { Fx += fx; Fy += fy; T += (px - C.x) * fy - (py - C.y) * fx; };
        if (C.held) {   // the hand on the passenger front tire: a stiff, damped spring
            float qx, qy; driftWheelPos(C, 1, qx, qy);
            float vqx = C.vx - C.w * (qy - C.y), vqy = C.vy + C.w * (qx - C.x);
            float k = 320.f, d = 2.f * sqrtf(k) * 0.55f, fx = (k * (C.gx - qx) - d * vqx) * m, fy = (k * (C.gy - qy) - d * vqy) * m;
            float f = sqrtf(fx * fx + fy * fy), mx = 60000.f * m; if (f > mx) { fx *= mx / f; fy *= mx / f; }
            applyAt(qx, qy, fx, fy);
        }
        for (int i = 0; i < 4; i++) {   // the tires: they stop sideways motion up to their grip, and roll on forwards
            float qx, qy; driftWheelPos(C, i, qx, qy);
            float vqx = C.vx - C.w * (qy - C.y), vqy = C.vy + C.w * (qx - C.x);
            float vf = vqx * ca + vqy * sa, vs = -vqx * sa + vqy * ca;
            float need = -vs * (m / 4.f) / h * 0.5f;   // what it would take to stop the sideways slide right now
            float roll = -vf * (m / 4.f) * 0.9f - (vf > 0 ? 1.f : vf < 0 ? -1.f : 0.f) * tmin(fabsf(vf) / h * (m / 4.f), 35.f * m / 4.f);
            float tot = sqrtf(need * need + roll * roll), s = tot > cap ? cap / tot : 1.f;
            float fs = need * s, ff = roll * s;
            C.slip[i] = tot > cap ? fabsf(vs) + fabsf(vf) * (1.f - s) * 0.3f : 0.f;
            applyAt(qx, qy, ca * ff - sa * fs, sa * ff + ca * fs);
        }
        C.vx += Fx / m * h; C.vy += Fy / m * h; C.w += T / I * h; C.w *= 1.f - 0.4f * h;
        C.x += C.vx * h; C.y += C.vy * h; C.a += C.w * h;
        // the canvas edges are walls: it bounces back in
        if (C.x < 0) { C.x = 0; C.vx = fabsf(C.vx) * 0.4f; } if (C.x > g_doc.w) { C.x = (float)g_doc.w; C.vx = -fabsf(C.vx) * 0.4f; }
        if (C.y < 0) { C.y = 0; C.vy = fabsf(C.vy) * 0.4f; } if (C.y > g_doc.h) { C.y = (float)g_doc.h; C.vy = -fabsf(C.vy) * 0.4f; }
        // tire marks: a sliding tire drags a dark streak from where it was to where it is
        for (int i = 0; i < 4; i++) {
            float qx, qy; driftWheelPos(C, i, qx, qy);
            float ddx = qx - C.lx[i], ddy = qy - C.ly[i], len = sqrtf(ddx * ddx + ddy * ddy);
            if (mine && C.slip[i] > 30.f && len > 0) {
                int v = (int)(255 * tclamp(0.25f + (C.slip[i] - 30.f) / 300.f, 0.f, 1.f));
                int nd = tmax(1, (int)ceilf(len)); float r = tw * 0.5f;
                for (int k = 0; k <= nd; k++) {
                    float t = (float)k / nd, px = C.lx[i] + ddx * t, py = C.ly[i] + ddy * t;
                    u8 sd = (u8)((int)((C.dist[i] + len * t) / 4) & 255);
                    for (int yy = (int)floorf(py - r); yy <= (int)ceilf(py + r); yy++) for (int xx = (int)floorf(px - r); xx <= (int)ceilf(px + r); xx++) {
                        float ex = xx + .5f - px, ey = yy + .5f - py; if (ex * ex + ey * ey > r * r) continue;
                        covMax(g_act.covA, xx, yy, v, sd);
                    }
                }
                dirty.add(mkRect((int)floorf(tmin(qx, C.lx[i]) - r) - 1, (int)floorf(tmin(qy, C.ly[i]) - r) - 1, (int)ceilf(fabsf(ddx) + 2 * r) + 3, (int)ceilf(fabsf(ddy) + 2 * r) + 3));
            }
            C.dist[i] += len; C.lx[i] = qx; C.ly[i] = qy;
        }
    }
    if (mine && !dirty.empty()) { dirty = dirty.clipped(g_doc.w, g_doc.h); if (!dirty.empty()) { g_act.dirty.add(dirty); recompose(dirty); } }
    if (!C.held && hypotf(C.vx, C.vy) < 3.f && fabsf(C.w) < 0.05f) { C.vx = C.vy = C.w = 0; if (mine) actEnd(); }
}
static void drawDriftCar(int phase) {
    const DriftCar& C = g_car; if (!C.placed || g_tool != T_DRIFT) return;
    float L = (float)g_driftSize, W = L * 0.48f, ca = cosf(C.a), sa = sinf(C.a);
    int ux = cxToUI(C.x), uy = cyToUI(C.y), R = (int)ceilf(L * 0.62f * g_zoom / g_scale) + 2;
    float wl = L * 0.2f, ww = tmax(2.f, L * 0.1f);
    // which way each front wheel points: where it's rolling, a little
    float steer = 0; { float qx, qy; driftWheelPos(C, 1, qx, qy); float vqx = C.vx - C.w * (qy - C.y), vqy = C.vy + C.w * (qx - C.x), vf = vqx * ca + vqy * sa, vs = -vqx * sa + vqy * ca;
        if (fabsf(vf) + fabsf(vs) > 20) steer = tclamp(atan2f(vs, fabsf(vf)), -0.55f, 0.55f); if (C.held) steer = tclamp((float)(sinf((float)g_now * 3.f) * 0.1f) + steer, -0.55f, 0.55f); }
    bool grab = C.held || (TS.overView && hypotf(TS.mcx - C.x, TS.mcy - C.y) < L * 0.9f);
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
        int sx = ux + x, sy = uy + y;
        float cx = (sx * g_scale + g_scale * 0.5f - originX()) / g_zoom - C.x, cy = (sy * g_scale + g_scale * 0.5f - originY()) / g_zoom - C.y;
        float lf = cx * ca + cy * sa, ls = -cx * sa + cy * ca;   // car-local: forward, passenger side
        u32 col = 0; bool hit = false;
        for (int i = 0; i < 4 && !hit; i++) {   // tires
            float fx, sxw; driftWheelLocal(i, fx, sxw); float df = lf - fx, ds = ls - sxw;
            if (i < 2) { float c2 = cosf(steer), s2 = sinf(steer), a = df * c2 + ds * s2, b = -df * s2 + ds * c2; df = a; ds = b; }
            if (fabsf(df) <= wl * 0.5f && fabsf(ds) <= ww * 0.5f) {
                hit = true; col = HEX(0x181818);
                if (fabsf(df) > wl * 0.5f - 1.2f || fabsf(ds) > ww * 0.5f - 1.2f) col = i == 1 && grab ? HEX(0xFFD000) : HEX(0x404040);
            }
        }
        if (!hit) {   // the body: a rounded box, windscreen and rear window, a racing stripe
            float hf = L * 0.5f, hs = W * 0.5f, cr = W * 0.22f, ef = fabsf(lf) - (hf - cr), es = fabsf(ls) - (hs - cr);
            bool in = fabsf(lf) <= hf && fabsf(ls) <= hs && !(ef > 0 && es > 0 && ef * ef + es * es > cr * cr);
            if (in) {
                hit = true; col = HEX(0xD82020);
                bool edge = fabsf(lf) > hf - 1.3f || fabsf(ls) > hs - 1.3f || (ef > 0 && es > 0 && ef * ef + es * es > (cr - 1.3f) * (cr - 1.3f));
                if (edge) col = HEX(0x601010);
                else if (lf > L * 0.06f && lf < L * 0.2f && fabsf(ls) < W * 0.38f) col = HEX(0x3A6A90);   // windscreen
                else if (lf < -L * 0.24f && lf > -L * 0.34f && fabsf(ls) < W * 0.34f) col = HEX(0x2A4A68);   // rear window
                else if (fabsf(ls) < W * 0.07f) col = HEX(0xF0F0F0);   // stripe
                else if (lf > L * 0.42f && fabsf(ls) > W * 0.25f) col = HEX(0xFFF4B0);   // headlights
            }
        }
        if (hit) pset(sx, sy, col);
    }
    if (C.held) { float qx, qy; driftWheelPos(C, 1, qx, qy); antsLine(cxToUI(C.gx), cyToUI(C.gy), cxToUI(qx), cyToUI(qy), phase); }
}

// ---------------------------------------------------------------- paintball gun ----------------------------------------------------------------
// Each shot is a ball that flies in from the bottom right (big, as if just fired from close up, shrinking as it goes
// into the picture) and bursts where you aimed: a lumpy splat, spikes of paint shooting out all round
// out with a drop on the end, loose droplets, and a few drips that run down afterwards. Everything from pressing the
// trigger until the last drip stops is one undo step.
struct PBall { float sx, sy, tx, ty, t, dur, R; };
// goochie: "make it so the paintballs splatter on the balloons properly". Wherever a balloon is in the way the paint
// sticks to it (its skin, see doc.h) and bobs along with it; what misses it lands on the picture behind, which stays
// clean where the balloon covered it. Drips on a balloon follow its round belly and stop at its bottom edge.
static const int PB_PICTURE = -1, PB_ANY = -2;   // where paint goes: the picture, whatever is in front there, or (0 and up) that balloon
struct PDrip { float x, y, w, len, grown, speed; u8 s; int bal; };   // on a balloon x, y count from its middle
struct PbBalloon { int i; float cx, cy, r; int mx, my; };            // the balloons a splat can reach, topmost first
static std::vector<PbBalloon> g_pbNear;
static void pbLookAround(float x, float y, float reach) {
    g_pbNear.clear();
    for (int i = (int)g_doc.balloons.size() - 1; i >= 0; i--) {
        const Balloon& b = g_doc.balloons[i]; PbBalloon k; k.i = i; k.r = b.r; balloonCenter(b, (float)g_fxTime, k.cx, k.cy);
        if (fabsf(k.cx - x) > b.r + reach || fabsf(k.cy - y) > b.r * 1.18f + reach) continue;
        k.mx = (int)lroundf(k.cx); k.my = (int)lroundf(k.cy); g_pbNear.push_back(k);
    }
}
static const PbBalloon* pbBalloonAt(float x, float y) {
    for (auto& k : g_pbNear) {
        float u = (x - k.cx) / k.r, v = (y - k.cy) / (k.r * 1.18f); if (u * u + v * v > 1.f) continue;
        if (g_act.on && !g_act.so.empty() && x >= 0 && y >= 0 && x < g_doc.w && y < g_doc.h) {   // something was painted in front of the balloon there: it lands on that
            const u32 o = g_act.so[(size_t)y * g_doc.w + (size_t)x]; if (ovCov(o) >= 32 && ovNewer(o, g_doc.balloons[k.i].born)) return nullptr;
        }
        return &k;
    }
    return nullptr;
}
static void pbPut(int where, int x, int y, int v, u8 s) {
    if (v <= 0) return;
    if (where >= 0) { skinPaint(where, x, y, v, s); return; }
    if (where == PB_ANY && !g_pbNear.empty()) if (const PbBalloon* k = pbBalloonAt(x + .5f, y + .5f)) {
        if (x >= 0 && y >= 0 && x < g_doc.w && y < g_doc.h) skinPaint(k->i, x - k->mx, y - k->my, tmin(v, 255) * selAt(x, y) / 255, s);
        return;
    }
    covMax(g_act.covA, x, y, v, s);
}
static std::vector<PBall> g_pballs; static std::vector<PDrip> g_pdrips;
static bool g_pbHeld = false; static float g_pbAimX = 0, g_pbAimY = 0, g_pbFireT = 0;
static const char* PB_ACT = "Paintball";
static bool pbMine() { return g_act.on && g_act.what == PB_ACT; }
static void pbDisc(float x, float y, float r, IRect& dirty, u8 s, int where) {
    if (r <= 0.05f) return;
    int x0 = (int)floorf(x - r - 1), x1 = (int)ceilf(x + r + 1), y0 = (int)floorf(y - r - 1), y1 = (int)ceilf(y + r + 1);
    for (int yy = y0; yy <= y1; yy++) for (int xx = x0; xx <= x1; xx++) {
        float d = hypotf(xx + .5f - x, yy + .5f - y), v = tclamp(r - d + 0.5f, 0.f, 1.f);
        if (v > 0) pbPut(where, xx, yy, (int)(v * 255), s);
    }
    if (where < 0) dirty.add(mkRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1));
}
// the piece of a drip from a to b px down its run
static void pbDrip(const PDrip& d, float a, float b, IRect& dirty) {
    if (d.bal >= (int)g_doc.balloons.size()) return;
    float ry = d.bal >= 0 ? g_doc.balloons[d.bal].r * 1.18f : 1.f;
    auto belly = [&](float y) { float v = tclamp(y / ry, -0.98f, 0.98f); return sqrtf(1.f - v * v); };
    auto xAt = [&](float y) { return d.bal >= 0 ? d.x * belly(d.y + y) / belly(d.y) : d.x; };   // round the balloon like a line of longitude
    for (float y = a; y <= b; y += 0.5f) pbDisc(xAt(y) + sinf(y * 0.15f) * 0.4f, d.y + y, d.w * (1.f - 0.35f * y / d.len), dirty, d.s, d.bal);
    if (d.len - b < 0.3f) pbDisc(xAt(b), d.y + b, d.w * 1.3f, dirty, d.s, d.bal);   // a bulb at the end
}
static void pbFire(float tx, float ty, float R) {
    float k = 1.f / tmax(0.25f, g_zoom);   // where it comes from is fixed on screen, whatever the zoom
    PBall b; b.tx = tx; b.ty = ty; b.sx = tx + (140.f + 60.f * rndf()) * k; b.sy = ty + (240.f + 40.f * rndf()) * k;
    b.t = 0; b.dur = 0.11f + 0.04f * rndf(); b.R = R; g_pballs.push_back(b);
}
static void pbTrigger() {   // one pull of the trigger: one ball, or the shotgun's spread
    float R = g_pbSize / 2.f;
    if (g_pbMode == 2) { for (int i = 0; i < 5; i++) { float a = rndf() * 6.2831853f, d = R * 1.8f * sqrtf(rndf()); pbFire(g_pbAimX + cosf(a) * d, g_pbAimY + sinf(a) * d, R * (0.45f + 0.2f * rndf())); } }
    else { float j = g_pbMode == 1 ? R * 0.35f : 0.f; pbFire(g_pbAimX + (rndf() - .5f) * 2 * j, g_pbAimY + (rndf() - .5f) * 2 * j, R * (0.9f + 0.2f * rndf())); }
}
static void pbSplat(const PBall& b, IRect& dirty) {
    // goochie: "the paintball splatter has an angle bias, it should splatter everywhere". Every ball flies in from the
    // bottom right, and the splat used to be stretched and thrown that way (up-left) every time. Now it bursts the
    // same in every direction: a lumpy rim with no favourite side, spikes and droplets at evenly random angles.
    float R = b.R, p1 = rndf() * 6.28f, p2 = rndf() * 6.28f, p3 = rndf() * 6.28f;
    u8 s = (u8)(rndf() * 255); pbLookAround(b.tx, b.ty, R * 4.5f);
    auto edge = [&](float a) {   // the splat's lumpy rim
        return R * (1.f + 0.16f * sinf(3 * a + p1) + 0.1f * sinf(5 * a + p2) + 0.07f * sinf(11 * a + p3));
    };
    int ext = (int)ceilf(R * 1.4f) + 2;
    for (int yy = -ext; yy <= ext; yy++) for (int xx = -ext; xx <= ext; xx++) {
        float px = xx + .5f + (b.tx - floorf(b.tx)) - .5f, py = yy + .5f + (b.ty - floorf(b.ty)) - .5f;
        float d = hypotf(px, py), v = tclamp(edge(atan2f(py, px)) - d + 0.5f, 0.f, 1.f);
        if (v > 0) pbPut(PB_ANY, (int)floorf(b.tx) + xx, (int)floorf(b.ty) + yy, (int)(v * 255), s);
    }
    dirty.add(mkRect((int)floorf(b.tx) - ext, (int)floorf(b.ty) - ext, 2 * ext + 1, 2 * ext + 1));
    int spikes = 5 + (int)(rndf() * 7);
    float a0 = rndf() * 6.2831853f;
    for (int i = 0; i < spikes; i++) {   // spikes of paint all round, tapering, with a drop on the end (spread evenly, jittered)
        float a = a0 + (i + (rndf() - .5f) * 0.8f) * 6.2831853f / spikes, ca = cosf(a), sa = sinf(a);
        float r0 = edge(a) * 0.75f, len = R * (0.4f + 1.9f * rndf() * rndf()), w = R * (0.1f + 0.14f * rndf());
        int n = (int)ceilf(len); for (int k = 0; k <= n; k++) { float t = (float)k / tmax(1, n); pbDisc(b.tx + ca * (r0 + len * t), b.ty + sa * (r0 + len * t), w * (1.f - 0.8f * t), dirty, s, PB_ANY); }
        float gap = rndf() < 0.5f ? 0.f : w * (1.5f + 2.f * rndf());
        pbDisc(b.tx + ca * (r0 + len + gap), b.ty + sa * (r0 + len + gap), w * (0.5f + 0.5f * rndf()), dirty, s, PB_ANY);
    }
    int drops = 4 + (int)(rndf() * 10);
    for (int i = 0; i < drops; i++) {   // loose droplets flung further out
        float a = rndf() * 6.2831853f, d = R * (1.4f + 1.8f * rndf());
        pbDisc(b.tx + cosf(a) * d, b.ty + sinf(a) * d, R * (0.03f + 0.1f * rndf() * rndf()), dirty, s, PB_ANY);
    }
    int drips = 1 + (int)(rndf() * 3);
    for (int i = 0; i < drips; i++) {   // drips from the lower part of the splat, run down over the next second or so
        float a = 1.5707963f + (rndf() - .5f) * 1.6f, r = edge(a) * 0.7f;
        PDrip d; d.x = b.tx + cosf(a) * r; d.y = b.ty + sinf(a) * r; d.w = R * (0.1f + 0.1f * rndf()); d.len = R * (0.6f + 2.6f * rndf() * rndf());
        d.grown = 0; d.speed = 40.f + 120.f * rndf(); d.s = s; d.bal = PB_PICTURE;
        if (const PbBalloon* k = pbBalloonAt(d.x, d.y)) {   // on a balloon: carried along by it, and no further than its bottom edge
            if (selAt((int)floorf(d.x), (int)floorf(d.y)) < 128) continue;
            d.bal = k->i; d.x -= k->mx; d.y -= k->my; d.len = tmin(d.len, k->r * 1.18f - d.w - d.y); if (d.len < 2.f) continue;
        }
        g_pdrips.push_back(d);
    }
}
static void pbFlush() {   // land everything in the air and run every drip to its end, right now
    if (!pbMine()) return;
    IRect dirty;
    for (auto& b : g_pballs) pbSplat(b, dirty);
    g_pballs.clear();
    for (auto& d : g_pdrips) pbDrip(d, d.grown, d.len, dirty);
    g_pdrips.clear();
    dirty = dirty.clipped(g_doc.w, g_doc.h); if (!dirty.empty()) { g_act.dirty.add(dirty); recompose(dirty); }
    actEnd();
}
static void pbDown(int btn, float cx, float cy) {
    if (pbMine()) {   // still dripping from the last shots: those become their own undo step now; balls still flying and
                      // drips still running carry on into the new one (unless the paint has changed: then they finish at once)
        const Paint& P = g_act.pa; u32 c1 = btn == 1 ? g_bg : g_fg;
        if (P.color != c1 || P.pattern != g_pattern || P.fxId != g_fx || P.scale != g_fxScale) pbFlush();
        else actEnd();
    }
    if (!pbMine()) { if (g_act.on) actEnd(); selCommit(); actBegin(PB_ACT); setupPaint(btn); }
    g_pbHeld = true; g_pbAimX = cx; g_pbAimY = cy; g_pbFireT = 0; pbTrigger();
}
static void pbFrame(double dt) {
    if (g_tool != T_PAINTBALL) { g_pballs.clear(); g_pdrips.clear(); g_pbHeld = false; return; }
    if (!pbMine()) { g_pballs.clear(); g_pdrips.clear(); return; }
    IRect dirty;
    if (g_pbHeld && g_pbMode == 1) { g_pbFireT += (float)dt; while (g_pbFireT >= 0.09f) { g_pbFireT -= 0.09f; pbTrigger(); } }
    for (size_t i = 0; i < g_pballs.size();) {
        PBall& b = g_pballs[i]; b.t += (float)dt;
        if (b.t >= b.dur) { PBall hit = b; g_pballs.erase(g_pballs.begin() + i); pbSplat(hit, dirty); continue; }
        i++;
    }
    for (size_t i = 0; i < g_pdrips.size();) {
        PDrip& d = g_pdrips[i]; float before = d.grown;
        d.grown = tmin(d.len, d.grown + d.speed * (float)dt * (0.25f + 0.75f * (1.f - d.grown / d.len)));   // slows as it runs out
        pbDrip(d, before, d.grown, dirty);
        if (d.len - d.grown < 0.3f) { g_pdrips.erase(g_pdrips.begin() + i); continue; }
        i++;
    }
    if (!dirty.empty()) { dirty = dirty.clipped(g_doc.w, g_doc.h); if (!dirty.empty()) { g_act.dirty.add(dirty); recompose(dirty); } }
    if (!g_pbHeld && g_pballs.empty() && g_pdrips.empty()) actEnd();
}
static void drawPaintballs() {   // balls in flight: big and close at first, shrinking into the picture
    if (g_tool != T_PAINTBALL) return;
    const Paint& P = g_act.pa;
    for (auto& b : g_pballs) {
        float e = tclamp(b.t / b.dur, 0.f, 1.f), k = 1.f / tmax(0.25f, g_zoom);
        float x = b.sx + (b.tx - b.sx) * e, y = b.sy + (b.ty - b.sy) * e - sinf(e * 3.14159f) * 30.f * k;
        float r = tmax(2.f, b.R * 0.35f * g_zoom / g_scale) * (3.2f - 2.2f * e);
        int ux = cxToUI(x), uy = cyToUI(y), ir = (int)ceilf(r);
        u32 c, f; paintAt(P, (int)b.tx, (int)b.ty, 0, c, f); if (f) c = fxEval(c, f, (int)b.tx, (int)b.ty, (float)g_fxTime);
        for (int yy = -ir; yy <= ir; yy++) for (int xx = -ir; xx <= ir; xx++) {
            float d2 = (float)(xx * xx + yy * yy); if (d2 > r * r) continue;
            u32 col = c;
            if (d2 > (r - 1.2f) * (r - 1.2f)) col = mixCol(c, HEX(0x000000), 0.45f);   // a dark rim
            else if ((xx + r * 0.35f) * (xx + r * 0.35f) + (yy + r * 0.35f) * (yy + r * 0.35f) < r * r * 0.08f) col = mixCol(c, HEX(0xFFFFFF), 0.7f);   // the shine
            pset(ux + xx, uy + yy, col);
        }
    }
}

// ---------------------------------------------------------------- fire: torch, flames, lava ----------------------------------------------------------------
// Torch: heat builds up under the nozzle while you hold it; every pixel is redrawn from the picture as it was, more
// cooked the hotter it got: sepia, brown, charred black, glowing embers (the Embers shader), then a hole.
// Flames: blades of FX_FLAME pixels from where you paint up to the flame height; the shader decides moment by moment
// how high the fire reaches in each spot, so the tongues really leap and flicker and loop like every other paint.
// Lava: hold to pour; the pool flows downhill a little each frame, heating the paint ahead of it until it gives way
// and becomes lava (light colours give way quickly, dark ones hold out longer); when it has used up what you poured it
// crusts over at the edges. Each is one undo step.
static std::vector<float> g_heat;   // torch heat / lava melt progress, canvas sized, for the action in progress
static std::vector<u8> g_lavaOn; static float g_fireX = 0, g_fireY = 0, g_flameDist = 0, g_flameLX = 0, g_flameLY = 0;
static IRect g_fireBox; static float g_lavaBudget = 0, g_lavaUsed = 0, g_lavaIdle = 0, g_lavaTime = 0; static bool g_lavaHeld = false;
static bool fireMine(const char* what) { return g_act.on && g_act.what == what; }
static void fireBuffers() { size_t n = (size_t)g_doc.w * g_doc.h; g_heat.assign(n, 0.f); g_lavaOn.assign(n, 0); }
static u32 torchCook(u32 c, float h) {   // the picture's colour, cooked by heat h (0 none .. 2 burnt through)
    float r = CR(c), g = CG(c), b = CB(c), lum = (0.3f * r + 0.59f * g + 0.11f * b) / 255.f;
    float k1 = tclamp(h / 0.5f, 0.f, 1.f) * 0.65f;   // yellowed / sepia
    r += (lum * 235 + 20 - r) * k1; g += (lum * 190 + 10 - g) * k1; b += (lum * 110 - b) * k1;
    float k2 = tclamp((h - 0.4f) / 0.75f, 0.f, 1.f);   // browned
    r += (90 * (0.4f + 0.6f * lum) - r) * k2; g += (52 * (0.4f + 0.6f * lum) - g) * k2; b += (22 - b) * k2;
    float k3 = tclamp((h - 1.05f) / 0.5f, 0.f, 1.f);   // charred
    r += (24 - r) * k3; g += (18 - g) * k3; b += (16 - b) * k3;
    return RGBA((int)r, (int)g, (int)b, CA(c));
}
static void torchStart(float cx, float cy) {
    selCommit(); actBegin("Torch"); fireBuffers(); g_fireX = cx; g_fireY = cy; g_fireBox = IRect();
}
static void torchFrame(double dt) {
    if (g_tool != T_FIRE || !fireMine("Torch") || TS.btn < 0) return;
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; const auto& SC = g_act.sc; const auto& SF = g_act.sf;
    float R = tmax(2.f, g_torchSize / 2.f);
    IRect box = mkRect((int)floorf(g_fireX - R) - 1, (int)floorf(g_fireY - R) - 1, (int)ceilf(2 * R) + 3, (int)ceilf(2 * R) + 3).clipped(W, H);
    if (box.empty()) return;
    float fl = 0.8f + 0.4f * rndf();   // the flame flickers
    for (int y = box.y0; y < box.y1; y++) for (int x = box.x0; x < box.x1; x++) {
        float d = hypotf(x + .5f - g_fireX, y + .5f - g_fireY) / R; if (d >= 1.f) continue;
        size_t i = (size_t)y * W + x; if (selAt(x, y) < 128 || !CA(SC[i])) continue;   // nothing there to burn
        float h0 = g_heat[i], h = h0 + (float)dt * 1.5f * fl * powf(1.f - d, 1.3f) * (0.75f + 0.5f * bombHash(x, y, 77)); g_heat[i] = h;
        if (h >= 2.f) { L.col[i] = 0; L.fx[i] = 0; continue; }   // burnt right through
        L.col[i] = torchCook(SC[i], h);
        L.fx[i] = h >= 1.55f ? 31u : h < 0.35f ? SF[i] : 0u;   // the edge of a burn glows with flickering embers
    }
    g_fireBox.add(box); g_act.dirty.add(box); layerTouch(L, box);
}
static void flameStamp(float bx, float by) {
    Layer& L = *g_act.L; const int W = g_doc.w, Hh = g_doc.h; int Hf = tclamp(g_flameSize, 8, 124);
    float hw0 = Hf * 0.24f * (0.8f + 0.4f * rndf()); IRect out;
    for (int k = 0; k <= Hf; k++) {
        int y = (int)floorf(by) - k; if (y < 0 || y >= Hh) continue;
        float u0 = (float)k / Hf, hw = hw0 * powf(1.f - u0, 0.55f) + 0.5f;
        for (int x = (int)floorf(bx - hw + 0.5f); x <= (int)floorf(bx + hw - 0.5f); x++) {
            if (x < 0 || x >= W || selAt(x, y) < 128) continue;
            // the flame is shorter towards its sides, so the edges are tongues too, not a straight wall
            float e = fabsf(x + .5f - bx) / tmax(1.f, hw0); int Hx = tmax(4, (int)(Hf * (1.f - 0.75f * e * e)));
            if (k > Hx) continue;
            float u = (float)k / Hx;
            size_t i = (size_t)y * W + x; u32 f = L.fx[i];
            if ((f & 255) == FX_FLAME) {   // already fire: keep whichever is nearer its own base
                if ((float)flameH(f) / tmax(1, flameFull(f)) <= u) continue;
                L.fx[i] = flamePack(L.col[i], k, Hx);
            } else {   // the colour stays in the layer and shows wherever the flame isn't reaching just now
                if (isGrassFx(f)) L.col[i] = grassUnder(f);
                L.fx[i] = flamePack(L.col[i], k, Hx);
            }
            out.add(mkRect(x, y, 1, 1));
        }
    }
    out = out.clipped(W, Hh); if (!out.empty()) { g_act.dirty.add(out); layerTouch(L, out); }
}
static void flameAlong(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy), sp = tmax(1.5f, g_flameSize * 0.09f), d = 0;
    while (g_flameDist + (len - d) >= sp) { d += sp - g_flameDist; g_flameDist = 0; float t = len > 0 ? d / len : 0; flameStamp(x0 + dx * t + (rndf() - .5f) * sp, y0 + dy * t); }
    g_flameDist += len - d;
}
static void flameDown(float cx, float cy) {
    selCommit(); actBegin("Flames"); g_flameDist = 0; g_flameLX = cx; g_flameLY = cy;
    for (int k = 0; k < 4; k++) flameStamp(cx + (rndf() - .5f) * g_flameSize * 0.25f, cy);
}
static void lavaSeed(float cx, float cy, float r) {
    const int W = g_doc.w, H = g_doc.h;
    IRect b = mkRect((int)floorf(cx - r), (int)floorf(cy - r), (int)ceilf(2 * r) + 2, (int)ceilf(2 * r) + 2).clipped(W, H);
    for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
        if (hypotf(x + .5f - cx, y + .5f - cy) > r || selAt(x, y) < 128) continue;
        size_t i = (size_t)y * W + x; if (!g_lavaOn[i]) { g_lavaOn[i] = 1; g_lavaUsed += 1; }
    }
    g_fireBox.add(b);
}
static void lavaStart(float cx, float cy) {
    selCommit(); actBegin("Lava"); fireBuffers(); g_fireBox = IRect(); g_lavaHeld = true; g_fireX = cx; g_fireY = cy;
    float R = tmax(2.f, g_lavaSize / 2.f); g_lavaUsed = 0; g_lavaBudget = 3.14159f * R * R * 3.f; g_lavaIdle = 0; g_lavaTime = 0;
    lavaSeed(cx, cy, R * 0.6f);
}
static void lavaFinish() {   // crust: the pool's edge cools into glowing embers, then it's one undo step
    if (!fireMine("Lava")) return;
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; IRect b = g_fireBox.clipped(W, H);
    for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
        size_t i = (size_t)y * W + x; if (!g_lavaOn[i]) continue;
        bool edge = x == 0 || y == 0 || x == W - 1 || y == H - 1 || !g_lavaOn[i - 1] || !g_lavaOn[i + 1] || !g_lavaOn[i - W] || !g_lavaOn[i + W];
        if (edge) { L.col[i] = HEX(0x5A1A0C); L.fx[i] = 31; }
    }
    for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) { size_t i = (size_t)y * W + x; g_lavaOn[i] = 0; g_heat[i] = 0; }
    if (!b.empty()) layerTouch(L, b);
    actEnd();
}
static void lavaFrame(double dt) {
    if (!fireMine("Lava")) return;
    if (g_tool != T_FIRE) { lavaFinish(); return; }
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; const auto& SC = g_act.sc;
    float R = tmax(2.f, g_lavaSize / 2.f); g_lavaTime += (float)dt;
    if (g_lavaHeld) { g_lavaBudget += (float)dt * R * R * 5.f; lavaSeed(g_fireX, g_fireY, R * 0.45f); }
    IRect b = mkRect(g_fireBox.x0 - 2, g_fireBox.y0 - 2, g_fireBox.w() + 4, g_fireBox.h() + 4).clipped(W, H);
    std::vector<size_t> melt; float before = g_lavaUsed;
    if (g_lavaUsed < g_lavaBudget)
        for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
            size_t i = (size_t)y * W + x; if (g_lavaOn[i] || selAt(x, y) < 128) continue;
            auto on = [&](int xx, int yy) { return xx >= 0 && yy >= 0 && xx < W && yy < H && g_lavaOn[(size_t)yy * W + xx]; };
            // it runs downhill: lava above pushes hardest, beside a little, below hardly at all
            float w = (on(x, y - 1) ? 1.f : 0.f) + (on(x - 1, y - 1) || on(x + 1, y - 1) ? 0.3f : 0.f) + (on(x - 1, y) ? 0.07f : 0.f) + (on(x + 1, y) ? 0.07f : 0.f) + (on(x, y + 1) ? 0.01f : 0.f);
            if (w <= 0) continue;
            u32 c = SC[i]; float lum = (0.3f * CR(c) + 0.59f * CG(c) + 0.11f * CB(c)) / 255.f;
            float give = CA(c) < 30 ? 1.5f : 0.22f + 1.1f * lum;   // light paint melts fast, dark paint holds out
            give *= 0.25f + 1.5f * bombNoise(x * 0.13f, y * 0.035f, 99);   // and it runs in drippy fingers
            g_heat[i] += (float)dt * 9.f * w * give * (0.55f + 0.9f * bombHash(x, y, 31));
            if (g_heat[i] >= 1.f) melt.push_back(i);
            else {   // heating up: scorched, then glowing red just before it gives way
                float p = g_heat[i]; u32 s = torchCook(c, p * 1.2f);
                L.col[i] = p > 0.55f ? mixCol(s, HEX(0xE03010), (p - 0.55f) * 1.6f) : s; L.fx[i] = p < 0.2f ? g_act.sf[i] : 0;
            }
        }
    for (size_t i : melt) { if (g_lavaUsed >= g_lavaBudget) break; g_lavaOn[i] = 1; g_lavaUsed += 1; int x = (int)(i % W), y = (int)(i / W); g_fireBox.add(mkRect(x - 1, y - 1, 3, 3)); }
    // the lava itself: molten (its own look); the colour kept underneath is a hot orange, tinted a little by what it swallowed
    b = mkRect(g_fireBox.x0 - 1, g_fireBox.y0 - 1, g_fireBox.w() + 2, g_fireBox.h() + 2).clipped(W, H);
    for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
        size_t i = (size_t)y * W + x; if (!g_lavaOn[i]) continue;
        L.col[i] = CA(SC[i]) ? mixCol(HEX(0xFF6410), withA(SC[i], 255), 0.08f) : HEX(0xFF6410); L.fx[i] = FX_MOLTEN;
    }
    g_act.dirty.add(b); layerTouch(L, b);
    g_lavaIdle = g_lavaUsed > before ? 0.f : g_lavaIdle + (float)dt;
    if (!g_lavaHeld && (g_lavaUsed >= g_lavaBudget || g_lavaIdle > 2.5f || g_lavaTime > 25.f)) lavaFinish();
}
static void fireDown(int btn, float cx, float cy) {
    (void)btn;
    if (fireMine("Lava")) lavaFinish();
    if (g_fireMode == 0) torchStart(cx, cy); else if (g_fireMode == 1) flameDown(cx, cy); else lavaStart(cx, cy);
}
static void fireMove(float cx, float cy) {
    if (fireMine("Flames")) { flameAlong(g_flameLX, g_flameLY, cx, cy); g_flameLX = cx; g_flameLY = cy; return; }
    g_fireX = cx; g_fireY = cy;
}
static void drawTorchFlame() {   // the blowtorch's flame at the cursor while it's lit
    if (g_tool != T_FIRE || !fireMine("Torch") || TS.btn < 0) return;
    float R = tmax(2.f, g_torchSize / 2.f) * g_zoom / g_scale * 0.6f; int ux = cxToUI(g_fireX), uy = cyToUI(g_fireY), ir = (int)ceilf(R) + 2;
    for (int y = -ir; y <= ir; y++) for (int x = -ir; x <= ir; x++) {
        float d = sqrtf((float)(x * x + y * y)) / tmax(1.f, R); if (d > 1.f || rndf() < d * 0.7f) continue;
        pset(ux + x, uy + y, d < 0.3f ? HEX(0xC8E0FF) : d < 0.55f ? HEX(0x4070FF) : rndf() < 0.5f ? HEX(0xFFA020) : HEX(0xFF5010));
    }
}

// ---------------------------------------------------------------- termites ----------------------------------------------------------------
// goochie: "add the termites tool". Click to let a colony loose on the active layer (hold to keep more coming out of
// the nest under the cursor). Each termite wanders through the paint chewing a see-through tunnel with a gnawed,
// darkened rim; at the edge of the paint it turns back in, so they eat the picture from the inside. When it's had
// its fill (or gets tired) it's gone; once the last one is, the whole colony is one undo step.
struct Termite { float x, y, a, ate, age, full, leg; };
static std::vector<Termite> g_terms;
static std::vector<u8> g_termState;   // per pixel for the colony in progress: 0 untouched, 1 gnawed rim, 2 eaten
static float g_termX = 0, g_termY = 0, g_termSpawn = 0; static bool g_termHeld = false;
static bool termMine() { return g_act.on && g_act.what == "Termites"; }
static bool termPaint(int x, int y) {   // is there paint here for a termite (as it was before they came; tunnels count)
    if (x < 0 || y < 0 || x >= g_doc.w || y >= g_doc.h || selAt(x, y) < 128) return false;
    return CA(g_act.sc[(size_t)y * g_doc.w + x]) > 20;
}
static void termAdd(float x, float y) {
    if (g_terms.size() >= 80) return;
    float r = tmax(1.f, g_termiteSize * 0.5f);
    Termite t; t.x = x + (rndf() - .5f) * 6; t.y = y + (rndf() - .5f) * 6; t.a = rndf() * 6.2831853f; t.ate = 0; t.age = 0; t.leg = rndf() * 6.f;
    t.full = 3.14159f * r * r * (120.f + 160.f * rndf());   // how much one eats before it's had enough
    g_terms.push_back(t);
}
static void termitesFinish() {
    if (!termMine()) return;
    g_terms.clear(); g_termHeld = false;
    std::fill(g_termState.begin(), g_termState.end(), (u8)0);
    actEnd();
}
static void termitesDown(int btn, float cx, float cy) {
    if (!termMine()) { selCommit(); actBegin("Termites"); setupPaint(btn); g_termState.assign((size_t)g_doc.w * g_doc.h, 0); }
    g_termHeld = true; g_termX = cx; g_termY = cy; g_termSpawn = 0;
    for (int i = 0; i < g_termiteCount; i++) termAdd(cx, cy);
}
static void termitesFrame(double dt) {
    if (!termMine()) return;
    if (g_tool != T_TERMITES) { termitesFinish(); return; }
    if (g_termHeld) { g_termSpawn += (float)dt; while (g_termSpawn > 0.3f) { g_termSpawn -= 0.3f; termAdd(g_termX, g_termY); } }
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; const auto& SC = g_act.sc; const auto& SF = g_act.sf;
    const float r = tmax(1.f, g_termiteSize * 0.5f), ro = r + tmax(1.5f, r * 0.6f), speed = 14.f + 4.f * r;
    IRect box;
    for (auto& t : g_terms) {
        t.age += (float)dt; t.leg += (float)dt * 30.f;
        float dist = speed * (float)dt * (0.6f + 0.8f * rndf());
        for (float moved = 0; moved < dist; moved += 0.5f) {
            t.a += (rndf() - .5f) * 0.5f;   // a nervous little zigzag
            bool inPaint = termPaint((int)floorf(t.x), (int)floorf(t.y));
            float nx = t.x + cosf(t.a) * 0.5f, ny = t.y + sinf(t.a) * 0.5f;
            float px = t.x + cosf(t.a) * (r + 2), py = t.y + sinf(t.a) * (r + 2);
            bool out = nx < 0 || ny < 0 || nx >= W || ny >= H;
            if (out || (inPaint && !termPaint((int)floorf(px), (int)floorf(py)))) {   // the edge of the paint (or the canvas): turn back in
                t.a += (rndf() < .5f ? 1.f : -1.f) * (1.2f + 1.5f * rndf());
                continue;
            }
            t.x = nx; t.y = ny;
            // chew: the mouth eats a round hole, the jaws gnaw the rim around it darker (once, from the picture as it was)
            IRect b = mkRect((int)floorf(t.x - ro), (int)floorf(t.y - ro), (int)ceilf(2 * ro) + 2, (int)ceilf(2 * ro) + 2).clipped(W, H);
            for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
                size_t i = (size_t)y * W + x; u8& s = g_termState[i]; if (s == 2 || selAt(x, y) < 128 || !CA(SC[i])) continue;
                float dx = x + .5f - t.x, dy = y + .5f - t.y, d2 = dx * dx + dy * dy;
                // goochie: the tunnel floor is the foreground paint (see-through when that's transparent) and the
                // walls are the background paint (when that's transparent, the picture gnawed darker)
                if (d2 < r * r) {
                    s = 2; t.ate += 1; u32 c, f; paintAt(g_act.pa, x, y, (u8)((x + y) & 255), c, f);
                    if (CA(c)) { L.col[i] = c; L.fx[i] = f; } else { L.col[i] = 0; L.fx[i] = 0; }
                }
                else if (d2 < ro * ro && s == 0) {
                    s = 1; u32 wc, wf; paintAt(g_act.pb, x, y, (u8)((x + y) & 255), wc, wf);
                    if (CA(wc)) { L.col[i] = wc; L.fx[i] = wf; }
                    else {
                        u32 c = isGrassFx(SF[i]) ? grassUnder(SF[i]) : SC[i]; float k = 0.45f + 0.25f * bombHash(x, y, 53);
                        L.col[i] = withA(mixCol(withA(c, 255), HEX(0x4A2A12), k), CA(c)); L.fx[i] = 0;   /* gnawed: plain, still */
                    }
                }
            }
            box.add(b);
        }
    }
    g_terms.erase(std::remove_if(g_terms.begin(), g_terms.end(), [](const Termite& t) { return t.ate >= t.full || t.age > 14.f; }), g_terms.end());
    box = box.clipped(W, H);
    if (!box.empty()) { g_act.dirty.add(box); layerTouch(L, box); }
    if (!g_termHeld && g_terms.empty()) termitesFinish();
}
static void drawTermites() {   // the termites themselves, on top of the picture while they're at it
    if (!termMine()) return;
    float s = tmax(1.f, tmax(1.f, g_termiteSize * 0.5f) * g_zoom / g_scale);
    for (const auto& t : g_terms) {
        float ca = cosf(t.a), sa = sinf(t.a);
        const int bx = cxToUI(t.x), by = cyToUI(t.y);
        auto blob = [&](float along, float rad, u32 c) {
            int ux = bx + (int)lroundf(ca * along * s), uy = by + (int)lroundf(sa * along * s), ir = (int)ceilf(rad);
            for (int y = -ir; y <= ir; y++) for (int x = -ir; x <= ir; x++) if (x * x + y * y <= rad * rad + 0.5f) pset(ux + x, uy + y, c);
        };
        for (int sd = -1; sd <= 1; sd += 2) for (int k = -1; k <= 1; k++) {   // six little legs, scuttling
            float w = sinf(t.leg + k * 2.f) * 0.6f, lx = ca * (k * 0.9f + w) * s - sa * sd * 2.f * s, ly = sa * (k * 0.9f + w) * s + ca * sd * 2.f * s;
            pset(bx + (int)lroundf(lx), by + (int)lroundf(ly), HEX(0x2A1808));
        }
        blob(-1.6f, s * 1.0f, HEX(0xE8D8B0));   // abdomen (pale, the colour of a real termite)
        blob(0.f, s * 0.7f, HEX(0xD8C090));     // thorax
        blob(1.3f, s * 0.65f, HEX(0x8A4A18));   // head
        float mx = bx + ca * 2.2f * s, my = by + sa * 2.2f * s;
        pset((int)(mx - sa), (int)(my + ca), HEX(0x2A1808)); pset((int)(mx + sa), (int)(my - ca), HEX(0x2A1808));   // jaws
    }
}

// a box of the layer back to how it was before the action (the tools that redraw themselves on every move start with this)
static void actRestore(const IRect& r) {
    if (r.empty()) return; Layer& L = *g_act.L; const int W = g_doc.w;
    parRows(r.y0, r.y1, r.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) { size_t i = (size_t)y * W + r.x0; memcpy(&L.col[i], &g_act.sc[i], r.w() * 4); memcpy(&L.fx[i], &g_act.sf[i], r.w() * 4); } });
}
// ---------------------------------------------------------------- laser pointer ----------------------------------------------------------------
// Press where the pointer is, drag to aim. The beam is traced from the pointer, bouncing off the canvas edges (and,
// if picked, off paint of another colour on the layer: a wall's side is found by testing the step in x and in y on their own),
// until it has bounced 50 times or gone three times round the canvas. It's painted as FX_LASER pixels: the colour,
// a white-hot core and pulses running along it (the shader), with a soft static glow round it. Re-traced from the
// snapshot on every move, so aiming is live; letting go keeps it (one undo step).
static float g_lzX0 = 0, g_lzY0 = 0, g_lzEX = 0, g_lzEY = 0; static u32 g_lzCol = 0; static IRect g_lzLast;
static std::vector<float> g_lzD, g_lzA; static std::vector<float> g_lzPts;
static bool laserMine() { return g_act.on && g_act.what == "Laser"; }
static void laserTrace(float x0, float y0, float dx, float dy, std::vector<float>& pts) {
    const int W = g_doc.w, H = g_doc.h; const auto& S = g_act.sc;
    pts.clear(); float l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return;
    dx /= l; dy /= l; float x = tclamp(x0, 0.01f, W - 0.01f), y = tclamp(y0, 0.01f, H - 0.01f);
    pts.push_back(x); pts.push_back(y);
    // walls: paint clearly a different colour from the spot the pointer starts on (so lines drawn on any
    // background work, light or dark); transparent counts as its own colour
    u32 c0 = S[(size_t)tclamp((int)y, 0, H - 1) * W + tclamp((int)x, 0, W - 1)];
    auto wall = [&](float fx, float fy) {
        if (!g_laserWalls) return false; int ix = (int)floorf(fx), iy = (int)floorf(fy);
        if (ix < 0 || iy < 0 || ix >= W || iy >= H) return false;
        u32 c = S[(size_t)iy * W + ix]; bool o0 = CA(c0) > 128, o1 = CA(c) > 128;
        if (o0 != o1) return true; if (!o1) return false;
        return abs((int)CR(c) - (int)CR(c0)) + abs((int)CG(c) - (int)CG(c0)) + abs((int)CB(c) - (int)CB(c0)) > 120;
    };
    bool free = !wall(x, y);
    const float st = 0.5f, maxLen = 3.f * (W + H); float len = 0; int bounces = 0;
    while (len < maxLen && bounces < 50) {
        float nx = x + dx * st, ny = y + dy * st; bool bx = nx < 0 || nx >= W, by = ny < 0 || ny >= H, hit = bx || by;
        if (!hit && free && wall(nx, ny)) {
            bool wx = wall(nx, y), wy = wall(x, ny);
            if (wx) bx = true; if (wy) by = true; if (!wx && !wy) bx = by = true;
            hit = true;
        }
        if (hit) { if (bx) dx = -dx; if (by) dy = -dy; pts.push_back(x); pts.push_back(y); bounces++; continue; }
        x = nx; y = ny; len += st; if (!free && !wall(x, y)) free = true;
    }
    pts.push_back(x); pts.push_back(y);
}
// which pixels of row y can be within reach of the line from (ax, ay) to (ax + sx, ay + sy): x0 .. x1 - 1 (a little generous)
static bool segSpan(float ax, float ay, float sx, float sy, float reach, int y, int W, int& x0, int& x1) {
    float py = y + .5f - ay, m = reach + 1.f, t0 = 0.f, t1 = 1.f;
    if (fabsf(sy) > 1e-4f) {
        float a = (py - m) / sy, b = (py + m) / sy; if (a > b) std::swap(a, b);
        t0 = tmax(t0, a); t1 = tmin(t1, b); if (t0 > t1) return false;
    } else if (fabsf(py) > m) return false;
    float xa = ax + sx * t0, xb = ax + sx * t1; if (xa > xb) std::swap(xa, xb);
    x0 = tmax(0, (int)floorf(xa - m)); x1 = tmin(W, (int)ceilf(xb + m) + 1);
    return x0 < x1;
}
static void laserRender(float ax, float ay) {
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; const auto& SC = g_act.sc;
    IRect old = g_lzLast.clipped(W, H); actRestore(old);
    g_lzLast = IRect();
    laserTrace(g_lzX0, g_lzY0, ax - g_lzX0, ay - g_lzY0, g_lzPts);
    if (g_lzPts.size() >= 4) {
        size_t n = (size_t)W * H; if (g_lzD.size() != n) { g_lzD.assign(n, 1e9f); g_lzA.assign(n, 0.f); }
        float r = tmax(0.7f, g_laserSize / 2.f), glow = tmax(2.f, r * 1.3f), reach = r + glow; IRect box;
        for (size_t k = 0; k + 3 < g_lzPts.size(); k += 2) {
            float x0 = g_lzPts[k], y0 = g_lzPts[k + 1], x1 = g_lzPts[k + 2], y1 = g_lzPts[k + 3];
            box.add(mkRect((int)floorf(tmin(x0, x1) - reach) - 1, (int)floorf(tmin(y0, y1) - reach) - 1, (int)ceilf(fabsf(x1 - x0) + 2 * reach) + 3, (int)ceilf(fabsf(y1 - y0) + 2 * reach) + 3).clipped(W, H));
        }
        box = box.clipped(W, H);
        parRows(box.y0, box.y1, (i64)box.w() * 4, [&](int ya, int yb) {
        float along0 = 0;
        for (size_t k = 0; k + 3 < g_lzPts.size(); k += 2) {   // each straight run, keeping each pixel's nearest distance
            float x0 = g_lzPts[k], y0 = g_lzPts[k + 1], sx = g_lzPts[k + 2] - x0, sy = g_lzPts[k + 3] - y0, sl = sqrtf(sx * sx + sy * sy);
            int xa, xb;
            for (int y = ya; y < yb; y++) if (segSpan(x0, y0, sx, sy, reach, y, W, xa, xb)) for (int x = xa; x < xb; x++) {
                float px = x + .5f - x0, py = y + .5f - y0, t = sl > 0 ? tclamp((px * sx + py * sy) / (sl * sl), 0.f, 1.f) : 0.f;
                float ddx = px - sx * t, ddy = py - sy * t, d2 = ddx * ddx + ddy * ddy; if (d2 > reach * reach) continue;
                size_t i = (size_t)y * W + x; float d = tmin(sqrtf(d2), reach); if (d < g_lzD[i]) { g_lzD[i] = d; g_lzA[i] = along0 + t * sl; }
            }
            along0 += sl;
        }
        for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
            size_t i = (size_t)y * W + x; float d = g_lzD[i]; if (d > reach) continue;
            g_lzD[i] = 1e9f; if (selAt(x, y) < 128) continue;
            if (d <= r) {
                u32 q = (u32)tclamp((int)lroundf(d / r * 15.f), 0, 15), a = (u32)tclamp((int)g_lzA[i], 0, 65535);
                L.col[i] = withA(g_lzCol, 255); L.fx[i] = FX_LASER | a << 8 | q << 24;
            } else {
                float g = 1.f - (d - r) / glow; g *= g;
                if (CA(SC[i])) L.col[i] = mixCol(SC[i], withA(g_lzCol, CA(SC[i])), g * 0.55f);
                else L.col[i] = withA(g_lzCol, (int)(g * 0.55f * 255));
            }
        }
        });
        g_lzLast = box; g_act.dirty.add(box);
        size_t m = g_lzPts.size(); g_lzEX = g_lzPts[m - 2]; g_lzEY = g_lzPts[m - 1];
    }
    IRect t = old; t.add(g_lzLast); t = t.clipped(W, H); if (!t.empty()) layerTouch(L, t);
}
static void laserDown(int btn, float cx, float cy) {
    selCommit(); actBegin("Laser"); g_lzX0 = cx; g_lzY0 = cy; g_lzEX = cx; g_lzEY = cy; g_lzLast = IRect(); g_lzPts.clear();
    g_lzCol = btn == 1 ? g_bg : g_fg;
}
static void laserMove(float cx, float cy, bool shift) {
    if (!laserMine()) return;
    float dx = cx - g_lzX0, dy = cy - g_lzY0;
    if (shift) { float a = roundf(atan2f(dy, dx) / 0.2617994f) * 0.2617994f, l = sqrtf(dx * dx + dy * dy); dx = cosf(a) * l; dy = sinf(a) * l; }
    if (dx * dx + dy * dy < 4.f) return;   // not aimed yet
    laserRender(g_lzX0 + dx, g_lzY0 + dy);
}
static void drawLaserPointer() {   // while aiming: the pointer's dot and where the beam ends, both pulsing
    if (!laserMine()) return;
    float pulse = 0.5f + 0.5f * sinf((float)g_now * 12.f), k = g_zoom / g_scale, r = tmax(2.f, g_laserSize / 2.f * k) * (1.2f + 0.5f * pulse);
    auto dot = [&](float cx, float cy, float rr) {
        int ux = cxToUI(cx), uy = cyToUI(cy), ir = (int)ceilf(rr) + 1;
        for (int y = -ir; y <= ir; y++) for (int x = -ir; x <= ir; x++) {
            float d = sqrtf((float)(x * x + y * y)) / rr; if (d > 1) continue;
            pblend(ux + x, uy + y, d < 0.45f ? HEX(0xFFFFFF) : withA(g_lzCol, 255), (int)(255 * (1.f - d * d * 0.7f)));
        }
    };
    dot(g_lzX0, g_lzY0, r); if (g_lzPts.size() >= 4) dot(g_lzEX, g_lzEY, r * 0.8f);
}

// ---------------------------------------------------------------- god rays ----------------------------------------------------------------
// A click shines a ray of light from the top edge of the picture down through the clicked spot, tilted by g_rayAngle
// (the mouse wheel). Each ray gets a random width (up to g_raySize, rolled ahead so the preview shows the real one),
// widens as it goes down, has soft edges and fades out towards the bottom. Pixels of plain paint become FX_RAYS
// (the light animates over them); anything already animated keeps its own animation and gets the light baked in.
static float g_rayNextW = -1; static int g_rayNextSeed = 0;
static void rayRoll() { g_rayNextW = tmax(3.f, g_raySize * (0.3f + 0.7f * rndf())); g_rayNextSeed = rnd8() & 63; }
struct RayGeom { float ox, dx, dy, nx, ny, hw0, hw1, len; };
static RayGeom rayGeom(float cx, float cy) {
    RayGeom g; float a = tclamp((float)g_rayAngle, -75.f, 75.f) * 0.01745329f;
    g.dx = sinf(a); g.dy = cosf(a); g.nx = g.dy; g.ny = -g.dx;
    g.ox = cx - g.dx / g.dy * cy;                     // where it comes in at the top edge
    g.len = (g_doc.h + 2) / g.dy;                     // down to the bottom edge
    g.hw0 = g_rayNextW / 2; g.hw1 = g.hw0 * 1.7f;     // it spreads out as it goes
    return g;
}
static void raysPlace(int btn, float cx, float cy) {
    finishPending(); selCommit();
    if (g_rayNextW < 0) rayRoll();
    const int W = g_doc.w, H = g_doc.h; RayGeom g = rayGeom(cx, cy);
    float fadeLen = g.len * (0.75f + 0.5f * rndf()), str = g_rayStrength / 100.f;
    u32 tint = btn == 1 ? g_bg : g_fg; int seed = g_rayNextSeed;
    float xs[4] = { g.ox - g.nx * g.hw0, g.ox + g.nx * g.hw0, g.ox + g.dx * g.len - g.nx * g.hw1, g.ox + g.dx * g.len + g.nx * g.hw1 };
    float ys[4] = { -g.ny * g.hw0, g.ny * g.hw0, g.dy * g.len - g.ny * g.hw1, g.dy * g.len + g.ny * g.hw1 };
    float bx0 = xs[0], bx1 = xs[0], by0 = ys[0], by1 = ys[0];
    for (int k = 1; k < 4; k++) { bx0 = tmin(bx0, xs[k]); bx1 = tmax(bx1, xs[k]); by0 = tmin(by0, ys[k]); by1 = tmax(by1, ys[k]); }
    IRect box = mkRect((int)floorf(bx0) - 1, (int)floorf(by0) - 1, (int)ceilf(bx1 - bx0) + 3, (int)ceilf(by1 - by0) + 3).clipped(W, H);
    if (box.empty()) { rayRoll(); return; }
    actBegin("God Rays"); Layer& L = *g_act.L;
    parRows(box.y0, box.y1, (i64)box.w() * 2, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
        if (selAt(x, y) < 128) continue;
        float px = x + .5f - g.ox, py = y + .5f, s = tmax(0.f, px * g.dx + py * g.dy);   /* (a tilted ray's corner at the top edge counts as its start) */
        float u = px * g.nx + py * g.ny, hw = g.hw0 + (g.hw1 - g.hw0) * tmin(s / g.len, 1.f), r = fabsf(u) / hw; if (r >= 1) continue;
        float prof = 1 - r * r; prof *= prof;                                  // soft edges
        float fade = powf(tclamp(1 - s / fadeLen, 0.f, 1.f), 1.3f);            // bright at the top, gone by the bottom
        int k = (int)lroundf(63 * str * prof * fade); if (k <= 0) continue;
        size_t i = (size_t)y * W + x; u32 f = L.fx[i]; int id = (int)(f & 255);
        u32 nf = raysPack(tint, k, seed);
        if (id == FX_RAYS) {   // an older ray here: the two lights add up into one (still moving), colours mixed by strength
            int ko = raysK(f); fxs::vec3 to = raysTint(f); float wo = (float)ko / tmax(1, ko + k), wn = 1.f - wo;
            u32 mixed = RGBA((int)lroundf((to.x * wo + CR(tint) / 255.f * wn) * 255), (int)lroundf((to.y * wo + CG(tint) / 255.f * wn) * 255), (int)lroundf((to.z * wo + CB(tint) / 255.f * wn) * 255), 255);
            // the older ray's seed throughout the overlap: picking per pixel by whichever is stronger made the
            // breathing and the streaks flip back and forth through the crossing (goochie: "crossing rays mix weirdly")
            L.fx[i] = raysPack(mixed, tmin(63, ko + k), raysSeed(f));
            continue;
        }
        if (id == 0 || id == FX_OVER) L.fx[i] = nf;
        else L.col[i] = raysBake(L.col[i], nf);                                 // animated paint keeps moving, lit up
    } });
    g_act.dirty.add(box); layerTouch(L, box); actEnd();
    rayRoll();
}
static void drawRaysPreview(int phase) {   // the next ray's edges, from the top edge through the cursor
    if (g_tool != T_RAYS || !TS.overView || topDialog()) return;
    if (g_rayNextW < 0) rayRoll();
    RayGeom g = rayGeom(TS.mcx, TS.mcy);
    for (int sd = -1; sd <= 1; sd += 2) {
        float x0 = g.ox + sd * g.nx * g.hw0, y0 = sd * g.ny * g.hw0, x1 = g.ox + g.dx * g.len + sd * g.nx * g.hw1, y1 = g.dy * g.len + sd * g.ny * g.hw1;
        antsLine(cxToUI(x0), cyToUI(y0), cxToUI(x1), cyToUI(y1), phase);
    }
}

// ---------------------------------------------------------------- heartbeat wire ----------------------------------------------------------------
// Drag a line and it's drawn as a heart monitor's trace (flat, a little P bump, the sharp QRS spike, the T bump, every
// beat) made of two chrome strands twisted round each other, with a barb (a coil and four spikes) every so often.
// It's redrawn from the layer's "before" picture on every move, like the laser. The chrome is baked into the colour;
// the pixels are FX_WIRE and remember how far along the wire they are, so the beat can sweep along it (fx.glsl).
static float g_wrX0 = 0, g_wrY0 = 0; static IRect g_wrLast;
static std::vector<float> g_wrZ, g_wrCov, g_wrAl; static std::vector<u32> g_wrC;
static bool wireMine() { return g_act.on && g_act.what == "Heartbeat Wire"; }
static float wireWave(float u, float P) {   // the trace's height at distance u along it, in beat heights
    float s = fxs::fract(u / P);
    auto bump = [](float s, float c, float w) { float d = (s - c) / w; return expf(-d * d); };
    float y = 0.12f * bump(s, 0.2f, 0.04f) + 0.25f * bump(s, 0.68f, 0.06f);
    if (s >= 0.32f && s < 0.35f) y += -0.15f * (s - 0.32f) / 0.03f;
    else if (s >= 0.35f && s < 0.38f) y += -0.15f + 1.15f * (s - 0.35f) / 0.03f;
    else if (s >= 0.38f && s < 0.42f) y += 1.f - 1.35f * (s - 0.38f) / 0.04f;
    else if (s >= 0.42f && s < 0.45f) y += -0.35f + 0.35f * (s - 0.42f) / 0.03f;
    return y;
}
static u32 wireChrome(float c, float lit) {   // chrome across a round wire: c = -1 its top .. 1 its bottom
    c = tclamp(c, -1.f, 1.f);
    float v = c < 0 ? 1.0f + (0.62f - 1.0f) * (c + 1) : 0.16f + 0.62f * c;   /* sky above the horizon line, ground below */
    v *= 1.f - 0.25f * c * c * c * c; v += 0.6f * expf(-(c + 0.55f) * (c + 0.55f) * 36.f); v *= lit;
    auto q = [](float x) { return (int)lroundf(tclamp(x, 0.f, 1.f) * 255); };
    return RGBA(q(v * 0.94f), q(v * 0.97f), q(v * 1.02f), 255);
}
// Freehand: the mouse path (g_wrRaw) is resampled every pixel and smoothed, and the trace rides along it, its beats
// standing up off the path wherever it goes, so it turns with the stroke. (Shift: a straight line from the start.)
static std::vector<float> g_wrRaw, g_wrPX, g_wrPY, g_wrTX, g_wrTY;
static float g_wrStableU = 0;   // the path up to here is final
static void wireBuildPath(float ex, float ey) {
    std::vector<float> R = g_wrRaw; R.push_back(ex); R.push_back(ey);
    std::vector<float> X, Y; X.push_back(R[0]); Y.push_back(R[1]);
    float carry = 0; int nStored = 1;
    for (size_t k = 2; k + 1 < R.size(); k += 2) {   // every pixel of arc length along the mouse path
        if (k == R.size() - 2) nStored = (int)X.size();   /* the last bit runs to the live mouse */
        float ax = R[k - 2], ay = R[k - 1], bx = R[k], by = R[k + 1], sl = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
        if (sl < 1e-4f) continue;
        float d = 1.f - carry;
        while (d <= sl) { X.push_back(ax + (bx - ax) * d / sl); Y.push_back(ay + (by - ay) * d / sl); d += 1.f; }
        carry = sl - (d - 1.f);
    }
    int n = (int)X.size(), S = 5, T = 8;   /* smoothing half-window; the tangent looks this far each way */
    {   // how much of the path can't change any more (it doesn't depend on the live mouse end): committed in steps
        int st = nStored - S - T - 3; g_wrStableU = st < 2 * T + S + 4 ? 0.f : (float)st;
    }
    g_wrPX.assign(n, 0); g_wrPY.assign(n, 0); g_wrTX.assign(n, 1); g_wrTY.assign(n, 0);
    for (int i = 0; i < n; i++) {   // smoothed position (ends stay put)
        int h = tmin(S, tmin(i, n - 1 - i)); float sx = 0, sy = 0;
        for (int j = i - h; j <= i + h; j++) { sx += X[j]; sy += Y[j]; }
        g_wrPX[i] = sx / (2 * h + 1); g_wrPY[i] = sy / (2 * h + 1);
    }
    float ltx = 1, lty = 0;
    for (int i = 0; i < n; i++) {
        int a = tmax(0, i - T), b = tmin(n - 1, i + T); float tx = g_wrPX[b] - g_wrPX[a], ty = g_wrPY[b] - g_wrPY[a], tl = sqrtf(tx * tx + ty * ty);
        if (tl > 1e-3f) { ltx = tx / tl; lty = ty / tl; }
        g_wrTX[i] = ltx; g_wrTY[i] = lty;
    }
    if (n > 1) for (int i = 0; i < n && i <= T; i++) { g_wrTX[i] = g_wrTX[tmin(n - 1, T)]; g_wrTY[i] = g_wrTY[tmin(n - 1, T)]; }   /* a steady start */
}
static void wirePathAt(float u, float& x, float& y, float& tx, float& ty) {
    int n = (int)g_wrPX.size(); int i = tclamp((int)floorf(u), 0, n - 1), j = tmin(n - 1, i + 1); float f = tclamp(u - i, 0.f, 1.f);
    x = g_wrPX[i] + (g_wrPX[j] - g_wrPX[i]) * f; y = g_wrPY[i] + (g_wrPY[j] - g_wrPY[i]) * f;
    tx = g_wrTX[i] + (g_wrTX[j] - g_wrTX[i]) * f; ty = g_wrTY[i] + (g_wrTY[j] - g_wrTY[i]) * f;
    float l = sqrtf(tx * tx + ty * ty); if (l > 1e-4f) { tx /= l; ty /= l; } else { tx = 1; ty = 0; }
}
// goochie: "barbed wire is laggy when drawing longer lines": it used to redraw the whole wire over its whole bounding
// box on every mouse move. Now the part of the path that can't change any more is committed in steps (into the "kept"
// buffers g_wrZ/Cov/C/Al) and only the live tail near the mouse is redrawn (into the g_wrT* buffers); just the pixels
// they touch are rewritten and uploaded.
struct WireWalk { int k = 0; float arc = 0, px0 = 0, py0 = 0, nextBarb = 0; };
static WireWalk g_wrWalk;                                      // how far the kept part has been drawn
static std::vector<float> g_wrTZ, g_wrTCov, g_wrTAl; static std::vector<u32> g_wrTC;
static std::vector<u32> g_wrKeptPx, g_wrTailPx;                // pixels each part touches
static float g_wrArc = 0;                                       // the wire's length so far
static std::vector<u32> g_wrMark, g_wrChanged; static u32 g_wrGen = 0;   // kept pixels changed this pass
static void wireBuffers() {
    size_t n = (size_t)g_doc.w * g_doc.h;
    if (g_wrMark.size() != n) { g_wrMark.assign(n, 0); g_wrGen = 0; }
    if (g_wrZ.size() != n) { g_wrZ.assign(n, -1e9f); g_wrCov.assign(n, 0.f); g_wrAl.assign(n, 0.f); g_wrC.assign(n, 0); g_wrKeptPx.clear(); }
    if (g_wrTZ.size() != n) { g_wrTZ.assign(n, -1e9f); g_wrTCov.assign(n, 0.f); g_wrTAl.assign(n, 0.f); g_wrTC.assign(n, 0); g_wrTailPx.clear(); }
}
static void wireComposite(size_t i, u32 Lq) {   // one pixel: the "before" picture with the nearer of the two parts over it
    Layer& L = *g_act.L; const int W = g_doc.w;
    L.col[i] = g_act.sc[i]; L.fx[i] = g_act.sf[i];
    float kc = g_wrCov[i], tc = g_wrTCov[i], cov = tmax(kc, tc); if (cov <= 0) return;
    bool tail = tc > 0 && (kc <= 0 || g_wrTZ[i] > g_wrZ[i]);
    u32 c = tail ? g_wrTC[i] : g_wrC[i]; float al = tail ? g_wrTAl[i] : g_wrAl[i];
    int x = (int)(i % W), y = (int)(i / W);
    if (selAt(x, y) < 128) return;
    u32 under = layerPxAt(g_doc, L, x, y, 0.f);   // (just restored to the "before" picture)
    if (cov < 1.f) {
        if (CA(under)) c = mixCol(withA(under, 255), c, cov), c = withA(c, CA(under) + (int)((255 - CA(under)) * cov));
        else c = withA(c, (int)lroundf(cov * 255));
    }
    L.col[i] = c; L.fx[i] = FX_WIRE | (u32)tclamp((int)al, 0, 65535) << 8 | Lq << 24;
}
static u32 wireLq() { return (u32)tclamp((int)(g_wrArc / 8.f) + 1, 1, 255); }
static void wireReset() {   // forget everything drawn this stroke (the pixels go back to "before")
    wireBuffers(); IRect box;
    for (u32 i : g_wrKeptPx) { g_wrCov[i] = 0; g_wrZ[i] = -1e9f; }
    for (u32 i : g_wrTailPx) { g_wrTCov[i] = 0; g_wrTZ[i] = -1e9f; }
    if (g_act.on && g_act.L) {
        const int W = g_doc.w;
        for (auto* V : { &g_wrKeptPx, &g_wrTailPx }) for (u32 i : *V) { wireComposite(i, 1); int x = (int)(i % W), y = (int)(i / W); box.add(mkRect(x, y, 1, 1)); }
        if (!box.empty()) layerTouch(*g_act.L, box);
    }
    g_wrKeptPx.clear(); g_wrTailPx.clear(); g_wrWalk = WireWalk(); g_wrArc = 0;
}
// walk the path from s up to uEnd, stamping into the kept buffers (tail = false) or the tail buffers
static void wireWalk(WireWalk& s, float uEnd, bool tail) {
    const int W = g_doc.w, H = g_doc.h;
    std::vector<float>& Z = tail ? g_wrTZ : g_wrZ; std::vector<float>& CV = tail ? g_wrTCov : g_wrCov; std::vector<float>& AL = tail ? g_wrTAl : g_wrAl;
    std::vector<u32>& CC = tail ? g_wrTC : g_wrC; std::vector<u32>& PX = tail ? g_wrTailPx : g_wrKeptPx;
    const float w = (float)g_wireSize, A = (float)g_wireBeat;
    auto stamp = [&](float cx, float cy, float r, float depth, float al, float lit) {
        IRect b = mkRect((int)floorf(cx - r) - 1, (int)floorf(cy - r) - 1, (int)ceilf(2 * r) + 3, (int)ceilf(2 * r) + 3).clipped(W, H);
        float ir = 1.f / tmax(r, 0.5f);
        for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
            float px = x + .5f - cx, py = y + .5f - cy, d2 = px * px + py * py, lim = r + 0.5f;
            if (d2 >= lim * lim) continue;
            float d = sqrtf(d2), cov = tclamp(r + 0.5f - d, 0.f, 1.f);
            size_t i = (size_t)y * W + x; float z = depth + sqrtf(tmax(0.f, r * r - d2));
            if (CV[i] <= 0) PX.push_back((u32)i);
            if (!tail && g_wrMark[i] != g_wrGen) { g_wrMark[i] = g_wrGen; g_wrChanged.push_back((u32)i); }   /* recomposite this pass */
            if (cov > CV[i]) CV[i] = cov;
            if (z > Z[i]) { Z[i] = z; CC[i] = wireChrome(py * ir, lit); AL[i] = al; }
        }
    };
    const float twist = tmax(6.f, w * 2.6f), so = w * 0.24f, sr = tmax(0.75f, w * 0.3f);
    if (s.k == 0) { s.px0 = g_wrPX[0]; s.py0 = g_wrPY[0]; s.nextBarb = tmax(6.f, w * 2); s.arc = 0; }
    for (;; s.k++) {   // the trace, sampled finely and walked by arc length
        float u = s.k * 0.05f; if (u > uEnd) break;
        float x, y, btx, bty; wirePathAt(u, x, y, btx, bty);   // plain wire along the path
        float sx = x - s.px0, sy = y - s.py0, sl = sqrtf(sx * sx + sy * sy);
        if (u > 0 && sl < 0.45f) continue;
        if (u > 0) s.arc += sl;
        float tx = u > 0 ? sx / sl : g_wrTX[0], ty = u > 0 ? sy / sl : g_wrTY[0], onx = -ty, ony = tx;
        s.px0 = x; s.py0 = y;
        for (int k = 0; k < 2; k++) {   // two strands, twisting round each other
            float ph = s.arc / twist * 6.2831853f + k * 3.1415927f, o = sinf(ph) * so;
            stamp(x + onx * o, y + ony * o, sr, cosf(ph) * so, s.arc, 0.85f + 0.15f * cosf(ph));
        }
        if (u >= s.nextBarb) {   // a barb every so often (spacing from the options): four spikes
            s.nextBarb = u + A;
            float cr = tmax(1.2f, w * 0.5f), rr = tmax(0.7f, w * 0.2f), sl2 = w * 1.6f + 4.f;
            for (int sp = 0; sp < 4; sp++) {
                float ang = atan2f(ty, tx) + (sp & 1 ? 0.95f : -0.95f) + (sp & 2 ? 3.1415927f : 0.f), ax = cosf(ang), ay = sinf(ang);
                for (float l = cr * 0.6f; l <= sl2; l += 0.4f) stamp(x + ax * l, y + ay * l, tmax(0.5f, rr * (1.f - l / sl2) + 0.35f), w * 1.2f - l * 0.1f, s.arc, 1.f);
            }
        }
    }
}
static void wireRender(float ex, float ey) {
    Layer& L = *g_act.L; const int W = g_doc.w;
    wireBuffers();
    wireBuildPath(ex, ey);
    float len = (float)g_wrPX.size() - 1;
    // the old tail goes: its pixels get recomposited below (as kept wire or the "before" picture)
    std::vector<u32> oldTail; oldTail.swap(g_wrTailPx);
    for (u32 i : oldTail) { g_wrTCov[i] = 0; g_wrTZ[i] = -1e9f; }
    g_wrChanged.clear(); if (++g_wrGen == 0) { std::fill(g_wrMark.begin(), g_wrMark.end(), 0u); g_wrGen = 1; }
    if (len >= 2.f) {
        if (g_wrStableU > 0) wireWalk(g_wrWalk, g_wrStableU, false);   // commit what's final
        WireWalk t = g_wrWalk; wireWalk(t, len, true);                  // redraw only the live end
        g_wrArc = t.arc;
    }
    u32 Lq = wireLq(); IRect box;
    auto touch = [&](u32 i) { wireComposite(i, Lq); int x = (int)(i % W), y = (int)(i / W); box.add(mkRect(x, y, 1, 1)); };
    for (u32 i : oldTail) touch(i);
    for (u32 i : g_wrChanged) touch(i);
    for (u32 i : g_wrTailPx) touch(i);
    if (!box.empty()) { g_act.dirty.add(box); layerTouch(L, box); }
}
// the end of the stroke: the whole wire learns its final length (the beat's sweep uses it), and the buffers are cleared
static void wireFinish() {
    if (!wireMine()) return;
    Layer& L = *g_act.L; const int W = g_doc.w; u32 Lq = wireLq(); IRect box;
    for (auto* V : { &g_wrKeptPx, &g_wrTailPx }) for (u32 i : *V) {
        if ((L.fx[i] & 255) == FX_WIRE && L.fx[i] != g_act.sf[i]) L.fx[i] = (L.fx[i] & 0x00FFFFFFu) | Lq << 24;
        int x = (int)(i % W), y = (int)(i / W); box.add(mkRect(x, y, 1, 1));
    }
    for (u32 i : g_wrKeptPx) { g_wrCov[i] = 0; g_wrZ[i] = -1e9f; }
    for (u32 i : g_wrTailPx) { g_wrTCov[i] = 0; g_wrTZ[i] = -1e9f; }
    g_wrKeptPx.clear(); g_wrTailPx.clear(); g_wrWalk = WireWalk();
    if (!box.empty()) layerTouch(L, box);
}
static void wireDown(float cx, float cy) {
    selCommit(); actBegin("Heartbeat Wire"); g_wrX0 = cx; g_wrY0 = cy; g_wrLast = IRect(); g_wrRaw = { cx, cy };
    wireBuffers(); g_wrKeptPx.clear(); g_wrTailPx.clear(); g_wrWalk = WireWalk(); g_wrArc = 0;
}
static void wireMove(float cx, float cy, bool shift) {
    if (!wireMine()) return;
    if (shift) {   // a straight line from where you started, snapped to 15 degree steps (redrawn whole: its path moves)
        float dx = cx - g_wrX0, dy = cy - g_wrY0, a = roundf(atan2f(dy, dx) / 0.2617994f) * 0.2617994f, l = sqrtf(dx * dx + dy * dy);
        if (g_wrWalk.k) wireReset();
        g_wrRaw = { g_wrX0, g_wrY0 }; wireRender(g_wrX0 + cosf(a) * l, g_wrY0 + sinf(a) * l); return;
    }
    size_t n = g_wrRaw.size(); float ddx = cx - g_wrRaw[n - 2], ddy = cy - g_wrRaw[n - 1];
    if (ddx * ddx + ddy * ddy >= 9.f) { g_wrRaw.push_back(cx); g_wrRaw.push_back(cy); }   // freehand: keep the mouse's path
    wireRender(cx, cy);
}

// ---------------------------------------------------------------- neon sign ----------------------------------------------------------------
// Freehand glass tubing (the mouse's path resampled and smoothed by wireBuildPath). Every pixel keeps its distance to
// the tube's middle: inside it's the glass, outside the light it throws on the picture. The pixels are FX_NEON2, so the
// light flickers live (fx.glsl), and both the glass and the glow are in the colour the picked pattern and shader give
// at that pixel (the paint is a record in g_neonRecs, doc.h). As with the wire, the part of the path that can't change
// any more is kept and only the end near the mouse is redone on each move. The tube's ends are plain round glass
// (goochie: no end caps).
struct NeonPart { std::vector<float> d, along; std::vector<u32> px; };   // distance to the tube, how far along it, the pixels touched
static NeonPart g_nnKept, g_nnTail;
static std::vector<u32> g_nnChanged;
static int g_nnDone = 0, g_nnPhase = 0, g_nnRec = 0; static u32 g_nnCol = 0; static float g_nnX0 = 0, g_nnY0 = 0;
static bool neonMine() { return g_act.on && g_act.what == "Neon Sign"; }
static float neonR() { return tmax(0.8f, g_neonSize / 2.f); }
static float neonGlowW() { return tmin(90.f, 8.f + neonR() * 3.2f); }
static u32 neonTint(u32 c) {   // light can't be dark: the colour at full brightness; black (the default colour) is lit with neon's own red-orange
    int m = tmax(CR(c), tmax(CG(c), CB(c))); if (m < 24 || !CA(c)) return RGBA(255, 70, 30, 255);
    return RGBA(CR(c) * 255 / m, CG(c) * 255 / m, CB(c) * 255 / m, 255);
}
static void neonClear(NeonPart& P) {
    size_t n = (size_t)g_doc.w * g_doc.h;
    if (P.d.size() != n) { P.d.assign(n, 1e9f); P.along.assign(n, 0.f); } else for (u32 i : P.px) P.d[i] = 1e9f;
    P.px.clear();
}
static void neonStamp(NeonPart& P, const std::vector<int>& bits, bool kept) {   // the straight bits of tube between points of the path (from, to, from, to..)
    if (bits.empty()) return;
    const int W = g_doc.w, H = g_doc.h; const float reach = neonR() + neonGlowW(); float ya = 1e9f, yb = -1e9f;
    for (int p : bits) { ya = tmin(ya, g_wrPY[p]); yb = tmax(yb, g_wrPY[p]); }
    const int r0 = tclamp((int)floorf(ya - reach) - 1, 0, H), r1 = tclamp((int)ceilf(yb + reach) + 2, 0, H);
    const int n = parBands(r1 - r0, (i64)(reach * 2) * (i64)bits.size()); if (n <= 0) return;
    std::vector<std::vector<u32>> fresh(n), changed(n);   // every band of rows goes through all the bits and keeps its own lists
    parJobs(n, [&](int k) {
        const int b0 = r0 + (int)((i64)(r1 - r0) * k / n), b1 = r0 + (int)((i64)(r1 - r0) * (k + 1) / n); int xa, xb;
        for (size_t q = 0; q + 1 < bits.size(); q += 2) {
            const int a = bits[q], b = bits[q + 1]; float x0 = g_wrPX[a], y0 = g_wrPY[a], sx = g_wrPX[b] - x0, sy = g_wrPY[b] - y0, l2 = sx * sx + sy * sy;
            for (int y = b0; y < b1; y++) if (segSpan(x0, y0, sx, sy, reach, y, W, xa, xb)) for (int x = xa; x < xb; x++) {
                float px = x + .5f - x0, py = y + .5f - y0, t = l2 > 1e-6f ? tclamp((px * sx + py * sy) / l2, 0.f, 1.f) : 0.f;
                float ex = px - sx * t, ey = py - sy * t, d2 = ex * ex + ey * ey; if (d2 >= reach * reach) continue;
                size_t i = (size_t)y * W + x; float old = P.d[i]; if (d2 > old * old * 1.0001f) continue;
                float d = sqrtf(d2); if (d >= old) continue;
                if (old > 1e8f) fresh[k].push_back((u32)i);
                if (kept) changed[k].push_back((u32)i);
                P.d[i] = d; P.along[i] = a + t * (b - a);
            }
        }
    });
    for (int k = 0; k < n; k++) { P.px.insert(P.px.end(), fresh[k].begin(), fresh[k].end()); g_nnChanged.insert(g_nnChanged.end(), changed[k].begin(), changed[k].end()); }
}
static void neonPixel(size_t i, u32& col, u32& fx) {   // one pixel: the "before" picture with the sign over it
    const int W = g_doc.w; const float r = neonR(), glow = neonGlowW();
    const u32 c0 = g_act.sc[i], f0 = g_act.sf[i]; const int id0 = (int)(f0 & 255);
    col = c0; fx = f0;
    float d = tmin(g_nnKept.d[i], g_nnTail.d[i]); if (d >= r + glow) return;
    int x = (int)(i % W), y = (int)(i / W); if (selAt(x, y) < 128) return;
    const Paint& P = g_act.pa; bool back = !fxs::fxScrollId(P.fxId) && !patBit(P.pattern, floorDiv(x, P.scale), floorDiv(y, P.scale));
    if (back && !CA(P.color2)) return;   // the pattern's gaps are see-through: no glass and no light there
    int along = (int)(g_nnKept.d[i] <= g_nnTail.d[i] ? g_nnKept.along[i] : g_nnTail.along[i]);
    if (d <= r) { col = back ? withA(P.color2, 255) : g_nnCol; fx = neonPack(tmin(15, (int)lroundf(d / r * 15.f)), g_nnRec, g_nnPhase, back, along); return; }
    static const int B4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };   /* dithered, so the falloff has no rings */
    int q = 64 - (int)floorf(48.f * (1.f - (d - r) / glow) + (B4[(y & 3) * 4 + (x & 3)] + .5f) / 16.f);
    if (q > 63) return;
    q = tmax(16, q); u32 f = neonPack(q, g_nnRec, g_nnPhase, back, along);
    if (isNeon(f0)) {   // another tube's: its glass stays in front; where two glows meet the stronger one lives, the other is baked in
        int q0 = neonQ(f0); if (q0 <= 15) return;
        if (q0 <= q) { col = neonBake(c0, f, x, y); return; }
        col = neonBake(c0, f0, x, y);
    } else if (id0 && id0 != FX_OVER) { col = neonBake(c0, f, x, y); return; }   // animated paint keeps moving, lit up
    fx = f;
}
static void neonTouch(const std::vector<u32>& V, IRect& box) {
    const int W = g_doc.w; Layer& L = *g_act.L; std::mutex m;
    parRows(0, (int)V.size(), 4, [&](int a, int b) {
        IRect o; for (int k = a; k < b; k++) { const u32 i = V[k]; u32 c, f; neonPixel(i, c, f); L.col[i] = c; L.fx[i] = f; o.add((int)(i % W), (int)(i / W)); }
        if (!o.empty()) { std::lock_guard<std::mutex> l(m); box.add(o); }
    });
}
static void neonRender(float ex, float ey) {
    wireBuildPath(ex, ey);
    const int n = (int)g_wrPX.size(), step = 1 + (int)((neonR() + neonGlowW()) / 24.f);
    std::vector<u32> old = g_nnTail.px; neonClear(g_nnTail); g_nnChanged.clear();
    std::vector<int> bits;
    while (g_nnDone + step <= (int)g_wrStableU) { bits.push_back(g_nnDone); g_nnDone += step; bits.push_back(g_nnDone); }
    neonStamp(g_nnKept, bits, true); bits.clear();
    int k = g_nnDone; do { int e = tmin(n - 1, k + step); bits.push_back(k); bits.push_back(e); k = e; } while (k < n - 1);
    neonStamp(g_nnTail, bits, false);
    IRect box; neonTouch(old, box); neonTouch(g_nnChanged, box); neonTouch(g_nnTail.px, box);
    if (!box.empty()) { g_act.dirty.add(box); layerTouch(*g_act.L, box); }
}
static void neonReset() {   // forget the stroke so far (its pixels go back to "before")
    std::vector<u32> a = g_nnKept.px, b = g_nnTail.px; neonClear(g_nnKept); neonClear(g_nnTail); g_nnDone = 0;
    IRect box; neonTouch(a, box); neonTouch(b, box); if (!box.empty()) layerTouch(*g_act.L, box);
}
static void neonFinish() { neonClear(g_nnKept); neonClear(g_nnTail); }
static int neonRecord() {   // the picked colours, pattern, shader and flicker as a record
    const Paint& P = g_act.pa; NeonRec r = {};
    auto rgb = [](u32 c) { return (float)((u32)CR(c) << 16 | (u32)CG(c) << 8 | (u32)CB(c)); };
    bool plain = !P.pattern && !P.fxId, two = fxTwoColorId(P.fxId);
    r.v[0][0] = rgb(g_nnCol); r.v[1][0] = (float)g_neonSpeed; r.v[1][1] = g_neonBad ? 1.f : 0.f; r.v[1][2] = plain ? 0.82f : 0.4f;
    if (P.pattern) r.v[0][1] = rgb(P.color2);
    if (P.fxId) {
        r.v[0][2] = (float)(P.fxId | (tclamp(P.scale, 1, 128) - 1) << 8); r.v[1][3] = (float)(P.seed & 0xC0);   /* a few seeds, so strokes share records */
        if (two) r.v[0][3] = (float)((CR(P.color2) >> 3) << 11 | (CG(P.color2) >> 2) << 5 | CB(P.color2) >> 3 | (fxs::fxScrollId(P.fxId) ? P.pattern : 0) << 16);
    }
    return neonRecAdd(r);
}
static void neonDown(int btn, float cx, float cy) {
    selCommit(); actBegin("Neon Sign"); g_nnX0 = cx; g_nnY0 = cy; g_wrRaw = { cx, cy };
    neonClear(g_nnKept); neonClear(g_nnTail); g_nnDone = 0;
    setupPaint(btn); g_nnCol = neonTint(g_act.pa.color); g_nnRec = neonRecord(); g_nnPhase = (g_nnPhase + 1) & 3;   /* each tube flickers at its own moment */
    neonRender(cx, cy);
}
static void neonMove(float cx, float cy, bool shift) {
    if (!neonMine()) return;
    if (shift) {   // a straight tube from where you started, snapped to 15 degree steps
        float dx = cx - g_nnX0, dy = cy - g_nnY0, a = roundf(atan2f(dy, dx) / 0.2617994f) * 0.2617994f, l = sqrtf(dx * dx + dy * dy);
        neonReset(); g_wrRaw = { g_nnX0, g_nnY0 }; neonRender(g_nnX0 + cosf(a) * l, g_nnY0 + sinf(a) * l); return;
    }
    size_t n = g_wrRaw.size(); float ddx = cx - g_wrRaw[n - 2], ddy = cy - g_wrRaw[n - 1];
    if (ddx * ddx + ddy * ddy >= 9.f) { g_wrRaw.push_back(cx); g_wrRaw.push_back(cy); }
    neonRender(cx, cy);
}

// ---------------------------------------------------------------- red arrow ----------------------------------------------------------------
// Drag from one point to another: a fat red arrow, black outlined like the toolbox's, its tip on the second point.
// With the magnifier option the second point is the middle of a red ring, the arrow's tip touching it from outside,
// and inside the ring the picture (all visible layers, as it was when you pressed) is shown enlarged 2x.
// Redrawn from the layer's "before" picture while you drag. Plain paint (it covers whatever's there).
static float g_arX0 = 0, g_arY0 = 0, g_arX1 = 0, g_arY1 = 0; static IRect g_arLast; static std::vector<u32> g_arFlat;
static bool arrowMine() { return g_act.on && g_act.what == "Red Arrow"; }
static void arrowRender(float x1, float y1) {
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; const auto& SC = g_act.sc; const auto& SF = g_act.sf;
    IRect old = g_arLast.clipped(W, H); actRestore(old);
    g_arLast = IRect(); g_arX1 = x1; g_arY1 = y1;
    float dx = x1 - g_arX0, dy = y1 - g_arY0, dist = sqrtf(dx * dx + dy * dy);
    const bool ring = g_arrowCircle != 0;
    const float R = (float)g_arrowRadius, cw = tmax(1.f, (float)g_arrowRing), ringOut = R + cw / 2;
    if (dist >= 3.f || ring) {
        if (dist > 1e-3f) { dx /= dist; dy /= dist; } else { dx = 1; dy = 0; }
        float nx = -dy, ny = dx;
        float len = ring ? dist - ringOut + tmax(1.f, cw / 8.f) : dist;   // with the ring the tip stops at its rim
        bool arrow = len >= 3.f;
        float hw = tmax(1.f, g_arrowSize / 2.f), hh = hw * 2.4f + 2.f, hl = tmin(len * 0.7f, hh * 1.9f), ow = tmax(1.f, g_arrowSize / 8.f), rw = tmax(1.f, cw / 8.f);
        float pu[7] = { 0, len - hl, len - hl, len, len - hl, len - hl, 0 }, pv[7] = { -hw, -hw, -hh, 0, hh, hw, hw };
        float X[7], Y[7]; for (int k = 0; k < 7; k++) { X[k] = g_arX0 + dx * pu[k] + nx * pv[k]; Y[k] = g_arY0 + dy * pu[k] + ny * pv[k]; }
        IRect box;
        if (arrow) {
            float bx0 = X[0], bx1 = X[0], by0 = Y[0], by1 = Y[0];
            for (int k = 1; k < 7; k++) { bx0 = tmin(bx0, X[k]); bx1 = tmax(bx1, X[k]); by0 = tmin(by0, Y[k]); by1 = tmax(by1, Y[k]); }
            box.add(mkRect((int)floorf(bx0) - 2, (int)floorf(by0) - 2, (int)ceilf(bx1 - bx0) + 5, (int)ceilf(by1 - by0) + 5));
        }
        if (ring) box.add(mkRect((int)floorf(x1 - ringOut) - 2, (int)floorf(y1 - ringOut) - 2, (int)ceilf(2 * ringOut) + 5, (int)ceilf(2 * ringOut) + 5));
        box = box.clipped(W, H);
        const u32 RED = HEX(0xE01818), LIT = HEX(0xFF5A4A), INK = HEX(0x000000);
        auto mag = [&](float px, float py) {   // the picture under the ring's middle, twice the size (bilinear)
            float sx = x1 + (px - x1) / 2.f - .5f, sy = y1 + (py - y1) / 2.f - .5f;
            int ix = (int)floorf(sx), iy = (int)floorf(sy); float fx = sx - ix, fy = sy - iy;
            auto at = [&](int x, int y) { return g_arFlat[(size_t)tclamp(y, 0, H - 1) * W + tclamp(x, 0, W - 1)]; };
            return mixCol(mixCol(at(ix, iy), at(ix + 1, iy), fx), mixCol(at(ix, iy + 1), at(ix + 1, iy + 1), fx), fy);
        };
        auto over = [](u32 under, u32 c, float cov) {   // c over under with coverage cov (straight alpha)
            if (cov >= 1.f) return c;
            return CA(under) ? withA(mixCol(withA(under, 255), c, cov), CA(under) + (int)((255 - CA(under)) * cov)) : withA(c, (int)lroundf(cov * 255));
        };
        parRows(box.y0, box.y1, (i64)box.w() * 8, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
            if (selAt(x, y) < 128) continue;
            float px = x + .5f, py = y + .5f; bool touched = false;
            size_t i = (size_t)y * W + x; u32 c = 0;
            auto touch = [&]() { if (!touched) c = SF[i] && (SF[i] & 255) != FX_OVER ? layerPxAt(g_doc, L, x, y, 0.f) : SC[i]; touched = true; };   // what's under it, only looked up where something lands
            if (ring) {
                float d = sqrtf((px - x1) * (px - x1) + (py - y1) * (py - y1));
                if (d < R + 0.5f && !g_arFlat.empty()) { touch(); c = over(c, withA(mag(px, py), 255), tclamp(R + 0.5f - d, 0.f, 1.f)); }
                float sd = fabsf(d - R) - cw / 2, cov = tclamp(0.5f - sd, 0.f, 1.f);
                if (cov > 0) { touch(); c = over(c, mixCol(INK, RED, tclamp(-sd - rw + 0.5f, 0.f, 1.f)), cov); }
            }
            if (arrow) {
                float dmin = 1e9f; bool in = false;
                for (int a = 0, b = 6; a < 7; b = a++) {   // even-odd inside test and the distance to the nearest edge
                    if ((Y[a] > py) != (Y[b] > py) && px < (X[b] - X[a]) * (py - Y[a]) / (Y[b] - Y[a]) + X[a]) in = !in;
                    float ex = X[b] - X[a], ey = Y[b] - Y[a], el = ex * ex + ey * ey, t = el > 0 ? tclamp(((px - X[a]) * ex + (py - Y[a]) * ey) / el, 0.f, 1.f) : 0.f;
                    float qx = px - X[a] - ex * t, qy = py - Y[a] - ey * t; dmin = tmin(dmin, qx * qx + qy * qy);
                }
                float sd = (in ? -1.f : 1.f) * sqrtf(dmin), cov = tclamp(0.5f - sd, 0.f, 1.f);
                if (cov > 0) {
                    float fill = tclamp(-sd - ow + 0.5f, 0.f, 1.f);
                    float v = (px - g_arX0) * nx + (py - g_arY0) * ny;   // a lighter band along one side, like the sprite's shine
                    u32 body = v < -hw * 0.15f && (px - g_arX0) * dx + (py - g_arY0) * dy < len - hl * 0.3f ? mixCol(RED, LIT, 0.7f) : RED;
                    touch(); c = over(c, mixCol(INK, body, fill), cov);
                }
            }
            if (!touched) continue;
            L.col[i] = c; L.fx[i] = 0;
        } });
        g_arLast = box; g_act.dirty.add(box);
    }
    IRect t = old; t.add(g_arLast); t = t.clipped(W, H); if (!t.empty()) layerTouch(L, t);
}
static void arrowDown(float cx, float cy) {
    selCommit(); if (g_arrowCircle) flatten(g_doc, g_arFlat, 0.f); else g_arFlat.clear(); actBegin("Red Arrow"); g_arX0 = g_arX1 = cx; g_arY0 = g_arY1 = cy; g_arLast = IRect();
    if (g_arrowCircle) arrowRender(cx, cy);   // the ring shows straight away
}
static void arrowMove(float cx, float cy, bool shift) {
    if (!arrowMine()) return;
    float dx = cx - g_arX0, dy = cy - g_arY0;
    if (shift) { float a = roundf(atan2f(dy, dx) / 0.2617994f) * 0.2617994f, l = sqrtf(dx * dx + dy * dy); dx = cosf(a) * l; dy = sinf(a) * l; }
    arrowRender(g_arX0 + dx, g_arY0 + dy);
}
static void drawArrowRingPreview(int phase) {   // hovering with the magnifier on: where the ring would go
    if (g_tool != T_ARROW || !g_arrowCircle || arrowMine() || !TS.overView || topDialog()) return;
    float R = (float)g_arrowRadius; int n = tmax(16, (int)(R * 4));
    for (int k = 0; k < n; k++) {
        float a0 = k * 6.2831853f / n, a1 = (k + 1) * 6.2831853f / n;
        antsLine(cxToUI(TS.mcx + cosf(a0) * R), cyToUI(TS.mcy + sinf(a0) * R), cxToUI(TS.mcx + cosf(a1) * R), cyToUI(TS.mcy + sinf(a1) * R), phase);
    }
}

// ---------------------------------------------------------------- lightning ----------------------------------------------------------------
// A click strikes from the top edge down to the clicked spot; a drag arcs between the press and where you let go.
// Two different jagged bolts (midpoint displacement, with forks and twigs) are baked along the same ends and take
// turns striking, one a second, each flashing, flickering and fading (fx.glsl: boltAmount). Redrawn from the layer's
// "before" picture while you drag, with the same random seed so it doesn't jitter.
static float g_btX0 = 0, g_btY0 = 0; static u32 g_btSeed = 1, g_btCol = 0; static bool g_btDragged = false; static IRect g_btLast;
static std::vector<float> g_btQ[2]; static std::vector<u8> g_btL[2];
static bool boltMine() { return g_act.on && g_act.what == "Lightning"; }
struct BoltRng { u32 s; float f() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; } };
// the jagged path from (x0,y0) to (x1,y1): midpoint displacement down to ~3 px pieces
static void boltPath(BoltRng& R, float x0, float y0, float x1, float y1, float rough, std::vector<float>& out) {
    out.clear(); out.push_back(x0); out.push_back(y0); out.push_back(x1); out.push_back(y1);
    float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)), off = len * rough;
    while (true) {
        bool split = false; std::vector<float> nx; nx.push_back(out[0]); nx.push_back(out[1]);
        for (size_t k = 0; k + 3 < out.size(); k += 2) {
            float ax = out[k], ay = out[k + 1], bx = out[k + 2], by = out[k + 3], dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy);
            if (l > 3.f) {
                float o = (R.f() * 2 - 1) * off;
                nx.push_back((ax + bx) / 2 - dy / l * o); nx.push_back((ay + by) / 2 + dx / l * o); split = true;
            }
            nx.push_back(bx); nx.push_back(by);
        }
        out.swap(nx); off *= 0.55f; if (!split) break;
    }
}
static void boltRender(float x1, float y1) {
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; const auto& SC = g_act.sc; const auto& SF = g_act.sf;
    IRect old = g_btLast.clipped(W, H); actRestore(old);
    g_btLast = IRect();
    float x0 = g_btX0, y0 = g_btY0;
    if (!g_btDragged) { BoltRng r{ g_btSeed * 7u + 3u }; x0 = x1 + (r.f() - 0.5f) * tmin(160.f, y1 * 0.5f); y0 = 0; }   // a click: from the top edge
    float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
    if (len < 3.f) { IRect t = old.clipped(W, H); if (!t.empty()) layerTouch(L, t); return; }
    size_t n = (size_t)W * H;
    for (int v = 0; v < 2; v++) if (g_btQ[v].size() != n) { g_btQ[v].assign(n, 99.f); g_btL[v].assign(n, 0); }
    const float r0 = tmax(0.6f, g_boltSize / 2.f);
    IRect box;
    struct Bit { float ax, ay, sx, sy, reach; int y0, y1; u8 lvl; }; std::vector<Bit> bits[2];   // every straight piece of both, drawn further down
    for (int v = 0; v < 2; v++) {   // the two bolts
        BoltRng R{ g_btSeed * 2654435761u + (u32)v * 97u + 11u };
        struct Br { float ax, ay, bx, by, r; int lvl; };
        std::vector<Br> todo; todo.push_back({ x0, y0, x1, y1, r0, 0 });
        std::vector<float> P;
        for (size_t bi = 0; bi < todo.size() && bi < 60; bi++) {
            Br b = todo[bi];
            boltPath(R, b.ax, b.ay, b.bx, b.by, b.lvl ? 0.22f : 0.18f, P);
            float total = 0; for (size_t k = 0; k + 3 < P.size(); k += 2) total += sqrtf((P[k + 2] - P[k]) * (P[k + 2] - P[k]) + (P[k + 3] - P[k + 1]) * (P[k + 3] - P[k + 1]));
            float along = 0;
            for (size_t k = 0; k + 3 < P.size(); k += 2) {
                float ax = P[k], ay = P[k + 1], bx = P[k + 2], by = P[k + 3], sx = bx - ax, sy = by - ay, sl = sqrtf(sx * sx + sy * sy);
                float rr = b.r * (b.lvl ? 1.f - 0.7f * along / tmax(1.f, total) : 1.f), reach = rr / 0.3f;
                IRect sb = mkRect((int)floorf(tmin(ax, bx) - reach) - 1, (int)floorf(tmin(ay, by) - reach) - 1, (int)ceilf(fabsf(sx) + 2 * reach) + 3, (int)ceilf(fabsf(sy) + 2 * reach) + 3).clipped(W, H);
                if (!sb.empty()) { bits[v].push_back({ ax, ay, sx, sy, reach, sb.y0, sb.y1, (u8)b.lvl }); box.add(sb); }
                // forks: off the main bolt and its branches, heading on the same way, bent off to one side
                float chance = (b.lvl == 0 ? 0.035f : 0.02f) * g_boltBranch * sl / 3.f;
                if (b.lvl < 2 && g_boltBranch > 0 && R.f() < chance && along > 6) {
                    float rest = total - along, bl = tmax(8.f, rest * (0.25f + 0.3f * R.f())) * (b.lvl ? 0.6f : 1.f);
                    float a = atan2f(b.by - b.ay, b.bx - b.ax) + (R.f() < 0.5f ? -1.f : 1.f) * (0.35f + 0.5f * R.f());
                    todo.push_back({ bx, by, bx + cosf(a) * bl, by + sinf(a) * bl, rr * 0.6f, b.lvl + 1 });
                }
                along += sl;
            }
        }
    }
    box = box.clipped(W, H);
    u32 v333 = (u32)(CR(g_btCol) * 7 + 127) / 255 << 6 | (u32)(CG(g_btCol) * 7 + 127) / 255 << 3 | (u32)(CB(g_btCol) * 7 + 127) / 255;
    u32 phase = g_btSeed & 7;
    // thousands of short pieces with wide, overlapping glows: bands of rows on several cores, four pixels at a time, and
    // g_btQ keeps the distance squared (1 = the glow's edge) so the square root is only taken once per pixel at the end
    parRows(box.y0, box.y1, (i64)box.w() * 8, [&](int ya, int yb) {
    for (int v = 0; v < 2; v++) for (const Bit& b : bits[v]) {
        const float l2 = b.sx * b.sx + b.sy * b.sy, inv = l2 > 0 ? 1.f / l2 : 0.f, ir2 = 1.f / (b.reach * b.reach);
        const __m128 SX = _mm_set1_ps(b.sx), SY = _mm_set1_ps(b.sy), IV = _mm_set1_ps(inv), IR = _mm_set1_ps(ir2), ONE = _mm_set1_ps(1.f), STEP = _mm_setr_ps(.5f, 1.5f, 2.5f, 3.5f);
        int xa, xb;
        for (int y = tmax(ya, b.y0); y < tmin(yb, b.y1); y++) {
            if (!segSpan(b.ax, b.ay, b.sx, b.sy, b.reach, y, W, xa, xb)) continue;
            float* Q = &g_btQ[v][(size_t)y * W]; u8* V = &g_btL[v][(size_t)y * W]; const float py = y + .5f - b.ay; const __m128 PY = _mm_set1_ps(py), PS = _mm_set1_ps(py * b.sy);
            int x = xa;
            for (; x + 4 <= xb; x += 4) {
                __m128 px = _mm_add_ps(_mm_set1_ps((float)x - b.ax), STEP), t = _mm_min_ps(_mm_max_ps(_mm_mul_ps(_mm_add_ps(_mm_mul_ps(px, SX), PS), IV), _mm_setzero_ps()), ONE);
                __m128 dx = _mm_sub_ps(px, _mm_mul_ps(SX, t)), dy = _mm_sub_ps(PY, _mm_mul_ps(SY, t)), q = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dy, dy)), IR), o = _mm_loadu_ps(Q + x);
                __m128 m = _mm_and_ps(_mm_cmplt_ps(q, ONE), _mm_cmplt_ps(q, o)); int k = _mm_movemask_ps(m); if (!k) continue;
                _mm_storeu_ps(Q + x, _mm_or_ps(_mm_and_ps(m, q), _mm_andnot_ps(m, o)));
                for (int j = 0; j < 4; j++) if (k >> j & 1) V[x + j] = b.lvl;
            }
            for (; x < xb; x++) {
                float px = (float)x - b.ax + .5f, t = tclamp((px * b.sx + py * b.sy) * inv, 0.f, 1.f), dx = px - b.sx * t, dy = py - b.sy * t, q = (dx * dx + dy * dy) * ir2;
                if (q < 1.f && q < Q[x]) { Q[x] = q; V[x] = b.lvl; }
            }
        }
    }
    for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
        size_t i = (size_t)y * W + x; float qa = g_btQ[0][i], qb = g_btQ[1][i];
        if (qa >= 1 && qb >= 1) continue;
        qa = sqrtf(qa); qb = sqrtf(qb); g_btQ[0][i] = g_btQ[1][i] = 99.f;
        if (selAt(x, y) < 128) continue;
        u32 ia = qa < 1 ? (u32)tclamp((int)lroundf(qa * 14), 0, 14) : 15u, ib = qb < 1 ? (u32)tclamp((int)lroundf(qb * 14), 0, 14) : 15u;
        L.col[i] = SF[i] && (SF[i] & 255) != FX_OVER ? layerPxAt(g_doc, L, x, y, 0.f) : SC[i];   // anything animated under it stays as it looks now
        L.fx[i] = FX_BOLT | ia << 8 | ib << 12 | (u32)g_btL[0][i] << 16 | (u32)g_btL[1][i] << 18 | phase << 20 | v333 << 23;
    }
    });
    g_btLast = box; g_act.dirty.add(box);
    IRect t = old; t.add(g_btLast); t = t.clipped(W, H); if (!t.empty()) layerTouch(L, t);
}
static void boltDown(int btn, float cx, float cy) {
    selCommit(); actBegin("Lightning"); g_btX0 = cx; g_btY0 = cy; g_btDragged = false; g_btLast = IRect();
    g_btSeed = (u32)(rndf() * 16777216.f) + 1; g_btCol = btn == 1 ? g_bg : g_fg;
}
static void boltMove(float cx, float cy) {
    if (!boltMine()) return;
    if (!g_btDragged && (cx - g_btX0) * (cx - g_btX0) + (cy - g_btY0) * (cy - g_btY0) < 16.f) return;   // not a drag yet
    g_btDragged = true; boltRender(cx, cy);
}
static void boltUp(float cx, float cy) {
    if (!boltMine()) return;
    if (g_btDragged) boltRender(cx, cy); else boltRender(g_btX0, g_btY0);   // a click: from the sky down to here
    actEnd();
}

// ---------------------------------------------------------------- googly eyes ----------------------------------------------------------------
// Press to put an eye's middle down; let go where you pressed for one the set size, or drag out to its rim for your own
// size. Each eye's pixels are FX_EYE and know where they are in it, so the renderers draw the white, the rim and the
// rolling pupil live. Every eye gets its own phase so a row of them doesn't move in lockstep.
static bool g_eyeOn = false; static float g_eyeX = 0, g_eyeY = 0, g_eyeR = 0; static int g_eyePhase = 0;
static float eyeRadius() { return tclamp(g_eyeR > 0 ? g_eyeR : g_eyeSize / 2.f, 2.f, 63.f); }
static void eyePlace(float cx, float cy, float R, int mode, int phase) {
    const int W = g_doc.w, H = g_doc.h; int ix = (int)floorf(cx), iy = (int)floorf(cy), r = (int)ceilf(R) + 1;
    IRect box = mkRect(ix - r, iy - r, 2 * r + 1, 2 * r + 1).clipped(W, H);
    if (box.empty()) return;
    actBegin("Googly Eye"); Layer& L = *g_act.L;
    for (int y = box.y0; y < box.y1; y++) for (int x = box.x0; x < box.x1; x++) {
        if (selAt(x, y) < 128) continue;
        int dx = x - ix, dy = y - iy; if (fxs::eyeCover((float)dx, (float)dy, R) <= 0) continue;
        size_t i = (size_t)y * W + x; u32 f = L.fx[i];
        if (f && (f & 255) != FX_OVER) L.col[i] = layerPxAt(g_doc, L, x, y, 0.f);   // anything animated under the rim's edge stays as it looks now
        L.fx[i] = eyePack((int)lroundf(R), dx, dy, mode, phase);
    }
    g_act.dirty.add(box); layerTouch(L, box); actEnd();
}
static void eyesDown(int btn, float cx, float cy) { (void)btn; selCommit(); g_eyeOn = true; g_eyeX = cx; g_eyeY = cy; g_eyeR = 0; }
static void eyesMove(float cx, float cy) {
    if (!g_eyeOn) return;
    float d = sqrtf((cx - g_eyeX) * (cx - g_eyeX) + (cy - g_eyeY) * (cy - g_eyeY));
    g_eyeR = d >= 2.f ? d : 0;
}
static void eyesUp() {
    if (!g_eyeOn) return;
    g_eyeOn = false; eyePlace(g_eyeX, g_eyeY, eyeRadius(), g_eyeMode, g_eyePhase); g_eyePhase = (g_eyePhase + 3) & 7; g_eyeR = 0;
}
static void drawEyesPreview(int phase) {   // the eye's outline: where it's going (or, hovering, the set size)
    if (g_tool != T_EYES || topDialog()) return;
    if (!g_eyeOn && !TS.overView) return;
    float cx = g_eyeOn ? g_eyeX : TS.mcx, cy = g_eyeOn ? g_eyeY : TS.mcy, R = g_eyeOn ? eyeRadius() : tclamp(g_eyeSize / 2.f, 2.f, 63.f);
    cx = floorf(cx) + .5f; cy = floorf(cy) + .5f;
    int n = tmax(16, (int)(R * 4));
    for (int k = 0; k < n; k++) {
        float a0 = k * 6.2831853f / n, a1 = (k + 1) * 6.2831853f / n;
        antsLine(cxToUI(cx + cosf(a0) * R), cyToUI(cy + sinf(a0) * R), cxToUI(cx + cosf(a1) * R), cyToUI(cy + sinf(a1) * R), phase);
    }
}

// ---------------------------------------------------------------- twirl ----------------------------------------------------------------
// Hold it down and the picture under it turns round its middle, most in the centre and fading out to the rim. Every
// pixel remembers where in the stroke's starting picture it came from (g_twX / g_twY), and each frame adds a little
// more turn to that map, so however long you twirl the picture is only resampled once: it stays crisp, never mush.
static std::vector<float> g_twX, g_twY, g_twTX, g_twTY; static float g_twCX = 0, g_twCY = 0; static int g_twDir = 1;
static const float TWIRL_SPEED[3] = { 1.4f, 3.2f, 7.f };   // turns of the middle, radians per second
static void twirlStart(int btn, float cx, float cy) {
    selCommit(); actBegin("Twirl");
    const int W = g_doc.w, H = g_doc.h; g_twX.resize((size_t)W * H); g_twY.resize((size_t)W * H);
    parRows(0, H, W, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; g_twX[i] = x + .5f; g_twY[i] = y + .5f; } });
    g_twCX = cx; g_twCY = cy; g_twDir = (g_twirlCCW ? -1 : 1) * (btn == 1 ? -1 : 1);
}
static void twirlFrame(double dt) {
    if (g_tool != T_TWIRL || !g_act.on || g_act.what != "Twirl" || TS.btn < 0) return;
    Layer& L = *g_act.L; const std::vector<u32>& SC = g_act.sc; const std::vector<u32>& SF = g_act.sf; const int W = g_doc.w, H = g_doc.h;
    float R = tmax(2.f, g_twirlSize / 2.f), cx = g_twCX, cy = g_twCY, da = g_twDir * TWIRL_SPEED[g_twirlSpeed] * (float)tmin(dt, 0.1);
    IRect box = mkRect((int)floorf(cx - R) - 1, (int)floorf(cy - R) - 1, (int)ceilf(2 * R) + 3, (int)ceilf(2 * R) + 3).clipped(W, H);
    if (box.empty()) return;
    int bw = box.w(); size_t n = (size_t)bw * box.h(); g_twTX.resize(n); g_twTY.resize(n);
    auto mapAt = [&](float x, float y, float& ox, float& oy) {   // the source map, bilinear (it's the identity off the edge)
        x -= .5f; y -= .5f; int x0 = (int)floorf(x), y0 = (int)floorf(y); float fx = x - x0, fy = y - y0;
        if (x0 < 0 || y0 < 0 || x0 + 1 >= W || y0 + 1 >= H) { ox = x + .5f; oy = y + .5f; return; }
        size_t a = (size_t)y0 * W + x0, b = a + 1, c = a + W, d = c + 1;
        ox = (g_twX[a] * (1 - fx) + g_twX[b] * fx) * (1 - fy) + (g_twX[c] * (1 - fx) + g_twX[d] * fx) * fy;
        oy = (g_twY[a] * (1 - fx) + g_twY[b] * fx) * (1 - fy) + (g_twY[c] * (1 - fx) + g_twY[d] * fx) * fy;
    };
    // 1. turn the map: this pixel now shows what was a little way round the circle (back against the turn)
    parRows(box.y0, box.y1, (i64)bw * 4, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
        size_t k = (size_t)(y - box.y0) * bw + (x - box.x0), i = (size_t)y * W + x;
        float px = x + .5f - cx, py = y + .5f - cy, d = sqrtf(px * px + py * py);
        if (d >= R) { g_twTX[k] = g_twX[i]; g_twTY[k] = g_twY[i]; continue; }
        float k1 = 1.f - d / R, a = -da * k1 * k1 * (selAt(x, y) / 255.f), ca = cosf(a), sa = sinf(a);
        mapAt(cx + px * ca - py * sa, cy + px * sa + py * ca, g_twTX[k], g_twTY[k]);
    } });
    // 2. draw the box from the starting picture through the map
    parRows(box.y0, box.y1, (i64)bw * 2, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = box.x0; x < box.x1; x++) {
        size_t k = (size_t)(y - box.y0) * bw + (x - box.x0), i = (size_t)y * W + x;
        float sx = g_twTX[k], sy = g_twTY[k]; g_twX[i] = sx; g_twY[i] = sy;
        int nx = tclamp((int)floorf(sx), 0, W - 1), ny = tclamp((int)floorf(sy), 0, H - 1); size_t j = (size_t)ny * W + nx;
        u32 c = SC[j];
        if (g_smooth) {   // smooth: blend the 4 nearest source pixels
            float fx = sx - .5f, fy = sy - .5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
            if (x0 >= 0 && y0 >= 0 && x0 + 1 < W && y0 + 1 < H) {
                size_t a = (size_t)y0 * W + x0;
                c = mixCol(mixCol(SC[a], SC[a + 1], tx), mixCol(SC[a + W], SC[a + W + 1], tx), ty);
            }
        }
        L.col[i] = c; L.fx[i] = SF[j];
    } });
    g_act.dirty.add(box); ballsStay(box); layerTouch(L, box);
}

// ---------------------------------------------------------------- possessed marker ----------------------------------------------------------------
// While the button is down a ghost pen moves by itself near the cursor (and keeps going when you hold still) and
// paints where it goes, in your colour / pattern / shader. What moves it is picked by a sigil:
//   0 Eye: wanders on a leash around your cursor    1 Spiral: circles it, spirograph style
//   2 Broken arrow: your strokes come out turned to a random direction that keeps changing
//   3 Pentagram: draws stars around you             4 Lightning: follows you with a tremor and sudden jerks
//   5 Rage: furious hatching, overshooting scribbles and long slashes, with the pressure all over the place
struct Possessed { float gx = 0, gy = 0, vx = 0, vy = 0, ox = 0, oy = 0, ovx = 0, ovy = 0, a = 0, w = 0, ph = 0, tx = 0, ty = 0, timer = 0, press = 1, t = 0;
                   float cx = 0, cy = 0, pcx = 0, pcy = 0, cvx = 0, cvy = 0, hatch = 0; int side = 1, vert = 0; bool on = false; };
static Possessed g_poss;
static float possReach() { static const float R[3] = { 28.f, 70.f, 150.f }; return R[g_possReach] + g_possSize * 1.5f; }
static void possessedStart(int btn, float cx, float cy) {
    selCommit(); actBegin(TOOL_NAMES[T_POSSESSED]); setupPaint(btn); g_act.opacity = 0.9f;
    Possessed& P = g_poss; P = Possessed(); P.on = true; P.gx = P.cx = P.pcx = P.tx = cx; P.gy = P.cy = P.pcy = P.ty = cy;
    P.a = rndf() * 6.2831853f; P.hatch = rndf() * 3.14159f; P.ph = rndf() * 6.2831853f; P.side = rndf() < 0.5f ? 1 : -1; TS.dist = 0;
    if (g_possMode == 1) {   // the Spiral: a new width and ring gap every stroke
        float R = possReach(); P.w = R * (0.35f + 0.95f * rndf());
        P.ovx = tmax(g_possSize * 1.6f + 3.f, P.w * (0.08f + 0.17f * rndf()));
        P.ox = 0;
    }
}
static void possessedFrame(double dtAll) {
    Possessed& P = g_poss;
    if (!P.on) return;
    if (g_tool != T_POSSESSED || !g_act.on || TS.btn < 0) { P.on = false; return; }
    const float R = possReach(), h = 1.f / 240; int steps = tclamp((int)lround(dtAll / h), 1, 60);
    // the cursor's own velocity, smoothed over the frame
    float fdt = (float)tmax(dtAll, 1e-3);
    P.cvx += ((P.cx - P.pcx) / fdt - P.cvx) * 0.5f; P.cvy += ((P.cy - P.pcy) / fdt - P.cvy) * 0.5f; P.pcx = P.cx; P.pcy = P.cy;
    IRect dirty; float baseR = tmax(0.5f, g_possSize / 2.f);
    for (int s = 0; s < steps; s++) {
        float lx = P.gx, ly = P.gy, press = 1.f; P.t += h;
        switch (g_possMode) {
        case 0: {   // the Eye: wanders with a wandering heading (so it loops and curls), leashed to the cursor
            P.w += (rndf() - 0.5f) * 160.f * h; P.w = tclamp(P.w * 0.995f, -11.f, 11.f);
            float d = sqrtf(P.ox * P.ox + P.oy * P.oy);
            if (d > R * 0.8f) {   // too far: turn back toward the cursor
                float back = atan2f(-P.oy, -P.ox), diff = back - P.a; while (diff > 3.14159f) diff -= 6.2831853f; while (diff < -3.14159f) diff += 6.2831853f;
                P.a += diff * tclamp((d - R * 0.8f) / R, 0.f, 1.f) * 10.f * h;
            }
            P.a += P.w * h; float sp = 170.f + 90.f * sinf(P.t * 2.3f);
            P.ox += cosf(P.a) * sp * h; P.oy += sinf(P.a) * sp * h; P.gx = P.cx + P.ox; P.gy = P.cy + P.oy; break;
        }
        case 1: {   // the Spiral: grows out of the cursor, ring after ring, to this stroke's own width (P.w) with its own
                    // gap between the rings (P.ovx), then winds back in and out again; turns its own way (P.side)
            float da = tclamp(300.f / tmax(P.ox, 8.f), 2.f, 16.f) * h;   // about the same speed along the line at any radius
            P.ph += da * P.side;
            P.ox += P.ovx * da / 6.2831853f * (P.vert ? -1.f : 1.f);
            if (P.ox >= P.w) { P.ox = P.w; P.vert = 1; } else if (P.ox <= 0) { P.ox = 0; P.vert = 0; }
            P.gx = P.cx + cosf(P.ph) * P.ox; P.gy = P.cy + sinf(P.ph) * P.ox; break;
        }
        case 2: {   // the Broken Arrow: your movement, turned some random way that drifts and sometimes snaps
            P.timer -= h; if (P.timer <= 0) { P.a = rndf() * 6.2831853f; P.timer = 0.4f + rndf() * 0.9f; }
            P.a += (rndf() - 0.5f) * 6.f * h;
            float ca = cosf(P.a), sa = sinf(P.a), sp = sqrtf(P.cvx * P.cvx + P.cvy * P.cvy);
            P.gx += (P.cvx * ca - P.cvy * sa) * 1.4f * h + ca * 80.f * h; P.gy += (P.cvx * sa + P.cvy * ca) * 1.4f * h + sa * 80.f * h;
            float dx = P.gx - P.cx, dy = P.gy - P.cy, d = sqrtf(dx * dx + dy * dy); if (d > R * 1.6f) { P.gx -= dx / d * (d - R * 1.6f) * 0.08f; P.gy -= dy / d * (d - R * 1.6f) * 0.08f; }
            (void)sp; break;
        }
        case 3: {   // the Pentagram: corner to corner of a slowly turning star round the cursor; every stroke starts at its
                    // own random corner (P.ph) and goes round its own way (P.side), turning either way
            float rot = P.t * 0.5f * P.side, ang = P.ph + rot + P.vert * 2.5132741f * P.side;   // every second corner: 144 degrees
            P.tx = P.cx + cosf(ang) * R * 0.85f; P.ty = P.cy + sinf(ang) * R * 0.85f;
            float dx = P.tx - P.gx, dy = P.ty - P.gy, d = sqrtf(dx * dx + dy * dy), step = 520.f * h;
            if (d <= step) { P.gx = P.tx; P.gy = P.ty; P.vert = (P.vert + 1) % 5; } else { P.gx += dx / d * step; P.gy += dy / d * step; }
            break;
        }
        case 4: {   // the Lightning: lags behind you, trembling, with sudden jerks
            if (rndf() < 3.5f * h) { float an = rndf() * 6.2831853f, v = R * (10.f + 18.f * rndf()); P.vx += cosf(an) * v; P.vy += sinf(an) * v; }
            P.vx *= 0.93f; P.vy *= 0.93f;
            float tr = R * 0.06f;
            P.gx += (P.cx - P.gx) * 10.f * h + P.vx * h + (rndf() - 0.5f) * tr; P.gy += (P.cy - P.gy) * 10.f * h + P.vy * h + (rndf() - 0.5f) * tr;
            press = 0.7f + 0.6f * rndf(); break;
        }
        default: {  // the Rage: jabbing straight strokes back and forth, creeping sideways like furious shading,
                    // changing direction, stabbing, slashing right across, pressing hard then barely touching
            float dx = P.tx - P.gx, dy = P.ty - P.gy, d = sqrtf(dx * dx + dy * dy), step = P.vx * h;   // vx: this stroke's speed
            if (d <= step || P.vx <= 0) {
                if (d <= step) { P.gx = P.tx; P.gy = P.ty; }
                float q = rndf();
                if (rndf() < 0.07f) { P.hatch = rndf() * 3.14159f; P.ph = 0; }   // attack from a new angle
                if (q < 0.78f) {   // hatching: back and forth, each stroke a little further along
                    P.side = -P.side; P.ph += R * (0.05f + 0.1f * rndf()) * (P.vert ? -1.f : 1.f);
                    if (fabsf(P.ph) > R * 0.6f) P.vert = !P.vert;
                    float l = R * (0.3f + 0.6f * rndf()), cr = P.ph + (rndf() - 0.5f) * R * 0.12f, hw = P.hatch + (rndf() - 0.5f) * 0.35f;
                    P.tx = P.cx + cosf(hw) * l * P.side - sinf(hw) * cr; P.ty = P.cy + sinf(hw) * l * P.side + cosf(hw) * cr;
                    P.vx = 1300.f + 1400.f * rndf();
                } else if (q < 0.93f) {   // stab somewhere near
                    float an = rndf() * 6.2831853f, l = R * sqrtf(rndf()) * 0.8f; P.tx = P.cx + cosf(an) * l; P.ty = P.cy + sinf(an) * l; P.vx = 2200.f;
                } else {   // slash right across
                    float an = rndf() * 6.2831853f; P.tx = P.cx + cosf(an) * R * 2.2f; P.ty = P.cy + sinf(an) * R * 2.2f; P.vx = 3200.f;
                }
                P.press = 0.3f + 1.7f * rndf() * rndf();
            } else { P.gx += dx / d * step + (rndf() - 0.5f) * 1.6f; P.gy += dy / d * step + (rndf() - 0.5f) * 1.6f; }   // shaking with fury
            press = P.press * (0.8f + 0.4f * rndf()); break;
        }
        }
        float r = tmax(0.5f, baseR * press);
        IRect out; dabLine(lx, ly, P.gx, P.gy, r, g_smooth && r > 1, DAB_ROUND, TS.dist, out); dirty.add(out);
    }
    if (!dirty.empty()) { g_act.dirty.add(dirty); recompose(dirty); }
}
static void drawPossessedGhost() {   // a pair of red eyes over the ghost pen's tip
    if (!g_poss.on) return;
    int ux = cxToUI(g_poss.gx), uy = cyToUI(g_poss.gy);
    bool blink = fmod(g_now, 2.3) < 0.12;
    for (int e = -1; e <= 1; e += 2) { int ex = ux + e * 4, ey = uy - 7; if (blink) { fillRect(ex - 1, ey, 3, 1, HEX(0xFF2020)); continue; } fillRect(ex - 1, ey - 1, 3, 3, HEX(0x400000)); pset(ex, ey, HEX(0xFF3030)); }
    antsPixel(ux, uy, 0);
}

// ---------------------------------------------------------------- tree ----------------------------------------------------------------
// A click plants a seed, then a bare trunk and branches grow up (no roots, no leaves): each branch shoves the
// picture aside and drags it along the way it grows; the bark is your colour / pattern / shader. While it grows the
// layer is redrawn from the snapshot every frame; it's one undo step, and anything else you do finishes it at once.
struct TreeSeg { float x0, y0, x1, y1, w0, w1, t0, t1, s0; bool root; };
struct TreeLeaf { float x, y, r, t; u32 seed; bool popped; };
struct Tree { bool on = false; float x = 0, y = 0, S = 0, age = 0; u32 seed = 1; std::vector<TreeSeg> segs; std::vector<TreeLeaf> leaves; IRect box; Paint pa, pb; };
// goochie: planting another tree doesn't finish the growing ones at once any more: they all keep growing together
// (in one undo step), each pushing the picture the ones before it already pushed
static std::vector<Tree> g_trees;   // growing now, in planting order
static Tree g_tree;                 // the last one planted (on while it grows)
static const float TREE_GROW = 3.0f, TREE_SEED = 0.f;   // seconds from planting to full tree (no seed any more: it starts growing at once)
static void treeBranch(Tree& T, float x, float y, float ang, float len, float w, int depth, int maxDepth, float t, float s, bool root) {
    const float tp = 1.f / (T.S * 1.3f);   // growth time per pixel of branch
    int shape = g_treeShape; float px = x, py = y, pw = w;
    for (int k = 0; k < 4; k++) {   // a slightly wobbly branch in 4 pieces
        ang += (rndf() - 0.5f) * 0.28f;
        if (root) ang += (1.5708f - ang) * 0.12f;                                    // roots dive down
        else if (shape == 3 && depth >= 2) ang += (1.5708f - ang) * 0.10f * depth;   // weeping: droops
        else ang += (-1.5708f - ang) * 0.05f;                                        // reach for the light
        float l = len / 4, nx = px + cosf(ang) * l, ny = py + sinf(ang) * l, nw = w * (1.f - 0.3f * (k + 1) / 4.f);
        T.segs.push_back({ px, py, nx, ny, pw, nw, t, t + l * tp, s, root });
        t += l * tp; s += l; px = nx; py = ny; pw = nw;
    }
    if (depth >= maxDepth || len < 5) {
        if (!root) T.leaves.push_back({ px, py, T.S * (0.06f + 0.04f * rndf()) * (shape == 2 ? 1.25f : 1.f), t, (u32)(rndf() * 1e6f), false });
        return;
    }
    float spread = shape == 0 ? 0.32f : shape == 2 ? 0.75f : shape == 3 ? 0.6f : 0.5f;
    int kids = root ? 2 : (rndf() < 0.35f ? 3 : 2);
    for (int c = 0; c < kids; c++) {
        float side = kids == 2 ? (c ? 1.f : -1.f) : (float)(c - 1);
        float a = ang + side * spread * (0.7f + 0.6f * rndf()) + (rndf() - 0.5f) * 0.2f;
        float ll = len * (root ? 0.6f : (shape == 0 ? 0.78f : 0.7f)) * (0.85f + 0.3f * rndf());
        treeBranch(T, px, py, a, ll, pw * (kids == 3 ? 0.62f : 0.72f), depth + 1, maxDepth, t, s, root);
    }
    if (!root && depth >= 2) T.leaves.push_back({ px, py, T.S * 0.06f * (0.8f + 0.5f * rndf()), t, (u32)(rndf() * 1e6f), false });
}
static void treeRender(Tree& T, float g, const std::vector<u32>& SC, const std::vector<u32>& SF) {
    Layer& L = *g_act.L;
    const int W = g_doc.w; IRect B = T.box; if (B.empty()) return;
    int bw = B.w(), bh = B.h(); size_t n = (size_t)bw * bh;
    static std::vector<float> dx, dy, pw, dk; dx.assign(n, 0); dy.assign(n, 0); pw.assign(n, 0); dk.assign(n, 0);
    auto grown = [&](const TreeSeg& s, float& ex, float& ey, float& w) {   // how much of this piece has grown by now
        if (g <= s.t0) return false;
        float f = tclamp((g - s.t0) / tmax(1e-4f, s.t1 - s.t0), 0.f, 1.f);
        ex = s.x0 + (s.x1 - s.x0) * f; ey = s.y0 + (s.y1 - s.y0) * f;
        w = (s.w0 + (s.w1 - s.w0) * f) * (0.3f + 0.7f * tclamp((g - s.t0) / 0.3f, 0.f, 1.f));   // and thickens as it ages
        return true;
    };
    // 1. the push: every grown piece shoves the picture away from itself and drags it along the way it grew
    for (auto& s : T.segs) {
        float ex, ey, w; if (!grown(s, ex, ey, w)) continue;
        float ri = s.root ? w * 3.f + 5 : w * 3.2f + 7, ax = s.x0, ay = s.y0, vx = ex - ax, vy = ey - ay, vl2 = vx * vx + vy * vy, vl = sqrtf(vl2);
        float ux = vl > 0 ? vx / vl : 0, uy = vl > 0 ? vy / vl : -1;
        int x0 = tmax(B.x0, (int)floorf(tmin(ax, ex) - ri)), x1 = tmin(B.x1 - 1, (int)ceilf(tmax(ax, ex) + ri));
        int y0 = tmax(B.y0, (int)floorf(tmin(ay, ey) - ri)), y1 = tmin(B.y1 - 1, (int)ceilf(tmax(ay, ey) + ri));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float px = x + .5f - ax, py = y + .5f - ay, tt = vl2 > 0 ? tclamp((px * vx + py * vy) / vl2, 0.f, 1.f) : 0.f;
            float qx = px - vx * tt, qy = py - vy * tt, d = sqrtf(qx * qx + qy * qy); if (d >= ri) continue;
            float k = 1.f - d / ri, push = (s.root ? w * 1.3f + 1.5f : w * 1.1f + 2.5f) * k * k;
            size_t i = (size_t)(y - B.y0) * bw + (x - B.x0);
            if (push > pw[i]) {
                float nx = d > 0.01f ? qx / d : -uy, ny = d > 0.01f ? qy / d : ux;
                pw[i] = push; dx[i] = nx * push + ux * push * 0.6f; dy[i] = ny * push + uy * push * 0.6f;
            }
            if (s.root) dk[i] = tmax(dk[i], 0.5f * tclamp(1.f - d / (w * 0.6f + 1.2f), 0.f, 1.f));   // the crack itself
            else dk[i] = tmax(dk[i], 0.18f * k * k);                                                  // a soft shadow round the bark
        }
    }
    auto srcIdx = [&](float sx, float sy) { int x = tclamp((int)floorf(sx), 0, W - 1), y = tclamp((int)floorf(sy), 0, g_doc.h - 1); return (size_t)y * W + x; };
    auto put = [&](int x, int y, u32 c, u32 f) {   // honours the selection
        int sl = selAt(x, y); size_t i = (size_t)y * W + x; if (!sl) { L.col[i] = SC[i]; L.fx[i] = SF[i]; return; }
        if (sl < 255) { c = mixCol(SC[i], c, sl / 255.f); if (sl < 128) f = SF[i]; }
        L.col[i] = c; L.fx[i] = f;
    };
    for (int y = B.y0; y < B.y1; y++) for (int x = B.x0; x < B.x1; x++) {
        size_t i = (size_t)(y - B.y0) * bw + (x - B.x0), j = pw[i] > 0 ? srcIdx(x + .5f - dx[i], y + .5f - dy[i]) : (size_t)y * W + x;
        put(x, y, dk[i] > 0 ? bombDarken(SC[j], dk[i]) : SC[j], SF[j]);
    }
    // 2. bark, in the paint you picked, shaded round
    const Paint& P = T.pa;
    for (auto& s : T.segs) {
        if (s.root) continue;
        float ex, ey, w; if (!grown(s, ex, ey, w)) continue;
        float r = tmax(0.6f, w / 2), ax = s.x0, ay = s.y0, vx = ex - ax, vy = ey - ay, vl2 = vx * vx + vy * vy, vl = sqrtf(vl2);
        int x0 = tmax(B.x0, (int)floorf(tmin(ax, ex) - r)), x1 = tmin(B.x1 - 1, (int)ceilf(tmax(ax, ex) + r));
        int y0 = tmax(B.y0, (int)floorf(tmin(ay, ey) - r)), y1 = tmin(B.y1 - 1, (int)ceilf(tmax(ay, ey) + r));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float px = x + .5f - ax, py = y + .5f - ay, tt = vl2 > 0 ? tclamp((px * vx + py * vy) / vl2, 0.f, 1.f) : 0.f;
            float qx = px - vx * tt, qy = py - vy * tt, d2 = qx * qx + qy * qy; if (d2 > r * r) continue;
            float across = vl > 0 ? (qx * vy - qy * vx) / vl / r : 0;   // -1 .. 1 across the branch
            u32 c, f; paintAt(P, x, y, (u8)((int)(s.s0 + tt * vl) & 255), c, f);
            float shade = 0.08f + 0.32f * tclamp(across, 0.f, 1.f) + 0.12f * bombHash(x / 2, y, T.seed);   // dark side + grain
            if (across < -0.4f) shade -= 0.12f;
            put(x, y, shade > 0 ? bombDarken(c, shade) : c, f);
        }
    }
    // 3. leaves: clumps of the picture itself, swirled and tinted, popping out as their twigs get there
    u32 leafTint = T.pb.color;
    for (auto& lf : T.leaves) {
        if (g <= lf.t) continue;
        float sc = tclamp((g - lf.t) / 0.12f, 0.f, 1.f); sc = sc * sc * (3 - 2 * sc) * (1.f + 0.15f * sinf(tclamp((g - lf.t) / 0.12f, 0.f, 1.f) * 3.14159f));
        float r = lf.r * sc; if (r < 0.8f) continue;
        int x0 = tmax(B.x0, (int)floorf(lf.x - r * 1.2f)), x1 = tmin(B.x1 - 1, (int)ceilf(lf.x + r * 1.2f));
        int y0 = tmax(B.y0, (int)floorf(lf.y - r * 1.2f)), y1 = tmin(B.y1 - 1, (int)ceilf(lf.y + r * 1.2f));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float px = x + .5f - lf.x, py = y + .5f - lf.y, d = sqrtf(px * px + py * py), a = atan2f(py, px);
            float edge = r * (0.78f + 0.34f * bombNoise(cosf(a) * 2.2f + 5, sinf(a) * 2.2f + 5, lf.seed)), dd = d / edge; if (dd >= 1) continue;
            float sw = 1.3f * (1.f - dd) + (lf.seed % 628) / 100.f, cs = cosf(sw) * 1.6f, sn = sinf(sw) * 1.6f;   // swirl, zoomed out
            size_t j = srcIdx(lf.x + px * cs - py * sn, lf.y + px * sn + py * cs);
            u32 c = mixCol(withA(SC[j], 255), leafTint, 0.38f);
            float dap = bombNoise(x * 0.32f, y * 0.32f, T.seed + 3);   // dappled light through the leaves
            float dark = 0.3f * tclamp((dd - 0.7f) / 0.3f, 0.f, 1.f) + 0.28f * tclamp((dap - 0.45f) * 3.f, 0.f, 1.f) + (px + py > 0 ? 0.1f : 0.f);
            if (px + py < -r * 0.5f && dap < 0.4f) c = mixCol(c, HEX(0xFFFFFF), 0.12f);   // sunny side
            put(x, y, bombDarken(c, dark), 0);
        }
        if (!lf.popped) {   // a puff of leaf bits as it bursts out
            lf.popped = true;
            float ux = (originX() + lf.x * g_zoom) / g_scale, uy = (originY() + lf.y * g_zoom) / g_scale;
            for (int k = 0; k < 3; k++) { float an = rndf() * 6.2831853f, v = 30 + rndf() * 50; g_parts.push_back({ ux, uy, cosf(an) * v, sinf(an) * v - 60, 0.4f + rndf() * 0.3f, mixCol(HEX(0x40A030), leafTint, 0.4f) }); }
        }
    }
    g_act.dirty.add(B); layerTouch(L, B);
}
// every growing tree at its own stage: the area under them all back from the snapshot, then each tree in planting
// order, the later ones pushing the picture as the earlier ones left it
static float treeStage(const Tree& T) { return tclamp((T.age - TREE_SEED) / (TREE_GROW - TREE_SEED), 0.f, 1.f); }
static void treeRenderAll(bool full) {
    if (g_trees.empty() || !g_act.on) return;
    Layer& L = *g_act.L; const int W = g_doc.w;
    for (auto& T : g_trees) for (int y = T.box.y0; y < T.box.y1; y++) for (int x = T.box.x0; x < T.box.x1; x++) { size_t i = (size_t)y * W + x; L.col[i] = g_act.sc[i]; L.fx[i] = g_act.sf[i]; }
    static std::vector<u32> wc, wf;
    for (size_t k = 0; k < g_trees.size(); k++) {
        Tree& T = g_trees[k]; float g = full ? 1.f : treeStage(T);
        bool overlap = false;
        for (size_t j = 0; j < k; j++) { const IRect& o = g_trees[j].box; if (o.x0 < T.box.x1 && T.box.x0 < o.x1 && o.y0 < T.box.y1 && T.box.y0 < o.y1) overlap = true; }
        if (!overlap) { treeRender(T, g, g_act.sc, g_act.sf); continue; }
        wc = L.col; wf = L.fx; treeRender(T, g, wc, wf);   // grows through what the earlier trees did
    }
}
static void treePlant(int btn, float cx, float cy) {
    bool joining = !g_trees.empty() && g_act.on && g_act.what == "Tree";   // the others keep growing
    if (!joining) { g_trees.clear(); finishPending(); selCommit(); actBegin("Tree"); }
    setupPaint(btn);
    Tree T; T.on = true; T.x = cx; T.y = cy; T.S = (float)g_treeSize; T.seed = (u32)(rndf() * 1e9f) + 1; T.pa = g_act.pa; T.pb = g_act.pb;
    float S = T.S, trunkW = S * 0.055f + 1.5f;
    int depth = S < 70 ? 3 : S < 160 ? 4 : 5;
    float trunkLen = S * (g_treeShape == 0 ? 0.36f : g_treeShape == 2 ? 0.26f : 0.31f);
    treeBranch(T, cx, cy, -1.5708f + (rndf() - 0.5f) * 0.2f, trunkLen, trunkW, 0, depth, 0.12f, 0, false);
    T.leaves.clear();   // bare branches: no roots, no leaves
    // times run 0..1 over the whole growth
    float tmaxv = 0.01f; for (auto& s : T.segs) tmaxv = tmax(tmaxv, s.t1); for (auto& l : T.leaves) tmaxv = tmax(tmaxv, l.t + 0.12f);
    float k = 1.f / tmaxv; for (auto& s : T.segs) { s.t0 *= k; s.t1 *= k; } for (auto& l : T.leaves) l.t *= k;
    IRect b; for (auto& s : T.segs) { float m = s.w0 * 3.3f + 9; b.add(mkRect((int)floorf(tmin(s.x0, s.x1) - m), (int)floorf(tmin(s.y0, s.y1) - m), (int)ceilf(fabsf(s.x1 - s.x0) + 2 * m) + 1, (int)ceilf(fabsf(s.y1 - s.y0) + 2 * m) + 1)); }
    for (auto& l : T.leaves) { float m = l.r * 1.45f + 2; b.add(mkRect((int)floorf(l.x - m), (int)floorf(l.y - m), (int)ceilf(2 * m) + 1, (int)ceilf(2 * m) + 1)); }
    T.box = b.clipped(g_doc.w, g_doc.h);
    if (T.box.empty()) { if (!joining) actCancel(); return; }
    g_trees.push_back(T); g_tree = T;
}
static void treeFinishNow() {
    if (g_trees.empty()) { g_tree.on = false; return; }
    if (g_act.on && g_act.what == "Tree") { treeRenderAll(true); actEnd(); }
    g_trees.clear(); g_tree.on = false;
}
static void treeUpdate(double dt) {
    if (g_trees.empty()) return;
    if (!g_act.on || g_act.what != "Tree") { g_trees.clear(); g_tree.on = false; return; }
    bool allDone = true;
    for (auto& T : g_trees) { T.age += (float)dt; if (treeStage(T) < 1.f) allDone = false; }
    if (allDone) { treeFinishNow(); return; }
    treeRenderAll(false);
}

// ---------------------------------------------------------------- pixel sort ----------------------------------------------------------------
// Drag a box. In every row (or column) of it, each unbroken run of pixels at least as bright as the threshold is
// sorted by brightness, dark to light in the picked direction. Pixels keep their shader paint as they move.
static bool g_sortDrag = false; static float g_sortX0 = 0, g_sortY0 = 0, g_sortX1 = 0, g_sortY1 = 0;
static inline int lumaOf(u32 c) { return (CR(c) * 77 + CG(c) * 150 + CB(c) * 29) >> 8; }
static IRect sortBox() {
    int x0 = (int)floorf(tmin(g_sortX0, g_sortX1)), y0 = (int)floorf(tmin(g_sortY0, g_sortY1));
    int x1 = (int)floorf(tmax(g_sortX0, g_sortX1)) + 1, y1 = (int)floorf(tmax(g_sortY0, g_sortY1)) + 1;
    return mkRect(x0, y0, x1 - x0, y1 - y0);
}
static int pixelSort(IRect r) {
    r = r.clipped(g_doc.w, g_doc.h); if (r.empty()) return 0;
    actBegin("Pixel Sort"); Layer& L = *g_act.L; const int W = g_doc.w;
    bool vert = g_sortDir == 1 || g_sortDir == 3, rev = g_sortDir >= 2;
    int lines = vert ? r.w() : r.h(), len = vert ? r.h() : r.w(), runs = 0;
    struct Px { int k; u32 c, f; };
    std::vector<Px> buf;
    for (int li = 0; li < lines; li++) {
        auto idx = [&](int t) -> size_t {
            int u = rev ? len - 1 - t : t;
            return vert ? (size_t)(r.y0 + u) * W + (r.x0 + li) : (size_t)(r.y0 + li) * W + (r.x0 + u);
        };
        auto in = [&](int t) { size_t i = idx(t); u32 c = L.col[i]; return CA(c) > 0 && lumaOf(c) >= g_sortThresh && selAt((int)(i % W), (int)(i / W)) >= 128; };
        for (int t = 0; t < len;) {
            if (!in(t)) { t++; continue; }
            int s = t; while (t < len && in(t)) t++;
            if (t - s < 2) continue;
            buf.clear(); for (int u = s; u < t; u++) { size_t i = idx(u); buf.push_back({ lumaOf(L.col[i]), L.col[i], L.fx[i] }); }
            std::stable_sort(buf.begin(), buf.end(), [](const Px& a, const Px& b) { return a.k < b.k; });
            for (int u = s; u < t; u++) { size_t i = idx(u); L.col[i] = buf[u - s].c; L.fx[i] = buf[u - s].f; }
            runs++;
        }
    }
    g_act.dirty = r; ballsStay(r); layerTouch(L, r); actEnd();
    return runs;
}

// ---------------------------------------------------------------- pixel drain ----------------------------------------------------------------
// While held, every column under the brush slides its paint downward (the top keeps feeding, so it stretches), each
// column at its own speed and for its own distance below the brush: the paint melts off in drippy streaks.
static std::vector<float> g_drainAcc; static float g_drainX = 0, g_drainY = 0; static u32 g_drainSeed = 1;
static void drainFrame(double dt) {
    if (g_tool != T_DRAIN || !g_act.on || g_act.what != "Pixel Drain" || TS.btn < 0) return;
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; float R = tmax(1.f, g_drainSize / 2.f), cx = g_drainX, cy = g_drainY;
    if ((int)g_drainAcc.size() != W) g_drainAcc.assign(W, 0.f);
    IRect d;
    for (int x = (int)floorf(cx - R); x <= (int)ceilf(cx + R); x++) {
        if (x < 0 || x >= W) continue;
        float dx = x + .5f - cx; if (fabsf(dx) > R) continue;
        float hh = sqrtf(R * R - dx * dx), h1 = bombHash(x, 1, g_drainSeed), h2 = bombHash(x, 2, g_drainSeed);
        float speed = (20.f + 100.f * h1 * h1) * (0.35f + 0.65f * hh / R);   // px per second, fastest under the middle
        g_drainAcc[x] += speed * (float)dt; int n = (int)g_drainAcc[x]; if (n <= 0) continue; g_drainAcc[x] -= n;
        int top = tmax(0, (int)floorf(cy - hh)), bot = tmin(H - 1, (int)ceilf(cy + hh + R * (0.3f + 2.6f * h2 * h2)));
        if (bot - top < 2) continue;
        n = tmin(n, bot - top);
        for (int y = bot; y >= top + n; y--) {
            if (selAt(x, y) < 128) continue;
            size_t i = (size_t)y * W + x, j = (size_t)(y - n) * W + x;
            L.col[i] = L.col[j]; L.fx[i] = L.fx[j];
        }
        d.add(mkRect(x, top, 1, bot - top + 1));
    }
    if (!d.empty()) { g_act.dirty.add(d); ballsStay(d); layerTouch(L, d); }
}

// ---------------------------------------------------------------- grass ----------------------------------------------------------------
// Dragging grows blades along the stroke: tapered, a little bent, darker at the root. Each blade pixel remembers how
// high above its root it is and what colour was under it, and the screen shader sways it sideways in the wind.
static float g_grassDist = 0, g_grassLX = 0, g_grassLY = 0; static u32 g_grassColor = 0;
static const float GRASS_SPACING[4] = { 6.f, 3.5f, 2.f, 1.1f };
static void grassBlade(float bx, float by) {
    Layer& L = *g_act.L; const int W = g_doc.w, H = g_doc.h; float S = (float)g_grassSize;
    float Hb = S * (0.45f + 0.55f * rndf()), w0 = tmax(1.6f, S * 0.085f * (0.7f + 0.6f * rndf())), bend = ((rndf() - 0.5f) * 0.7f + 0.12f) * Hb;
    float v = 0.72f + 0.4f * rndf(), hue = (rndf() - 0.5f) * 0.12f; const Paint& P = g_act.pa;
    IRect out;
    int n = (int)ceilf(Hb);
    for (int k = 0; k < n; k++) {
        float t = k / Hb, xc = bx + bend * t * t, hw = w0 * 0.5f * powf(1.f - t, 0.9f) + 0.3f;
        int y = (int)floorf(by) - k; if (y < 0 || y >= H) continue;
        float sh = v * (0.55f + 0.6f * t);
        for (int x = (int)floorf(xc - hw + 0.5f); x <= (int)floorf(xc + hw - 0.5f); x++) {
            if (x < 0 || x >= W || selAt(x, y) < 128) continue;
            // like any brush: the dither pattern's dots get the colour (and shader), its gaps the other colour
            int px = floorDiv(x, P.scale), py = floorDiv(y, P.scale);
            bool bit = P.pattern == 0 || (PATTERNS[P.pattern][py & 7] >> (7 - (px & 7)) & 1);
            u32 base = bit ? P.color : P.color2; int shader = bit ? P.fxId : 0;
            int r = tclamp((int)(CR(base) * sh * (1 - hue)), 0, 255), g = tclamp((int)(CG(base) * sh), 0, 255), b = tclamp((int)(CB(base) * sh * (1 + hue)), 0, 255);
            u32 c = RGBA(r, g, b, 255);
            if (shader) c = grassKPack(c, sh);   // so the shader's colours get this blade's light / shade too
            size_t i = (size_t)y * W + x; u32 f = L.fx[i];
            u32 under = isGrassFx(f) ? grassUnder(f) : L.col[i];
            L.col[i] = c; L.fx[i] = grassPack(under, k, shader);
            out.add(mkRect(x, y, 1, 1));
        }
    }
    out = out.clipped(W, H);
    if (!out.empty()) { L.grass = true; g_act.dirty.add(out); layerTouch(L, out); }
}
static void grassAlong(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy), sp = GRASS_SPACING[g_grassDensity], S = (float)g_grassSize;
    float d = 0;
    while (g_grassDist + (len - d) >= sp) {
        d += sp - g_grassDist; g_grassDist = 0; float t = len > 0 ? d / len : 0;
        grassBlade(x0 + dx * t + (rndf() - 0.5f) * S * 0.3f, y0 + dy * t + (rndf() - 0.5f) * S * 0.15f);
    }
    g_grassDist += len - d;
}
static void grassDown(int btn, float cx, float cy) {
    selCommit(); actBegin("Grass"); setupPaint(btn); g_grassColor = btn == 1 ? g_bg : g_fg; g_grassDist = 0; g_grassLX = cx; g_grassLY = cy;
    int tuft = 3 + g_grassDensity * 2;   // a click grows a little tuft
    for (int k = 0; k < tuft; k++) grassBlade(cx + (rndf() - 0.5f) * g_grassSize * 0.35f, cy + (rndf() - 0.5f) * g_grassSize * 0.1f);
}

// ---------------------------------------------------------------- bouncy ball ----------------------------------------------------------------
// A click drops a ball (centred where you click) that bounces up and down forever, squashing when it lands and
// stretching when it's fast. The ball's settings go in the document's ball table; the box it bounces through gets
// fx FX_BALL | number << 8 and keeps its colour as what's under the ball. Undo / redo / layers / GIFs all just work.
static int ballBouncesPerLoop(float H) { return tclamp((int)lroundf(4.f / (0.3f + sqrtf(H) / 20.f)), 1, 12); }
static IRect ballBox(float cx, float cy, float R, float H) {
    int x0 = (int)floorf(cx - R * 2.1f - 2), x1 = (int)ceilf(cx + R * 2.1f + 2), y1 = (int)ceilf(cy + R + 1), y0 = (int)floorf(cy + R - H - 2 * R * 1.35f - 2);
    return mkRect(x0, y0, x1 - x0, y1 - y0);
}
static bool ballDrop(int btn, float cx, float cy) {
    if ((int)g_doc.balls.size() >= MAX_BALLS) { toast("That's as many balls as one picture can hold", 2.0); return false; }
    finishPending(); selCommit();
    float R = tmax(2.f, g_ballSize / 2.f), H = (float)g_ballHeight;
    u32 A = btn == 1 ? g_bg : g_fg, B = btn == 1 ? g_fg : g_bg;
    auto pack = [](u32 c) { return (float)((u32)CR(c) << 16 | (u32)CG(c) << 8 | CB(c)); };
    BallRow b = {};
    b.v[0][0] = cx; b.v[0][1] = cy; b.v[0][2] = R; b.v[0][3] = H;
    b.v[1][0] = (float)ballBouncesPerLoop(H); b.v[1][1] = BALL_SQUISH[g_ballSquish]; b.v[1][2] = rndf(); b.v[1][3] = (float)tclamp(g_fxScale, 1, 4);
    b.v[2][0] = pack(A); b.v[2][1] = pack(B);
    u32 fw = g_fx ? fxPack2(g_fx, (u32)g_fx | (u32)rnd8() << 16, B) : 0; b.v[2][2] = (float)(fw & 0xFFFFFF);
    for (int k = 0; k < 4; k++) { const u8* P = PATTERNS[g_pattern]; int r0 = g_pattern ? P[2 * k] : 255, r1 = g_pattern ? P[2 * k + 1] : 255; b.v[3][k] = (float)(r0 | r1 << 8); }
    b.v[4][0] = b.v[4][1] = b.v[4][2] = -1; b.v[4][3] = 0;
    IRect box = ballBox(cx, cy, R, H).clipped(g_doc.w, g_doc.h);
    if (box.empty()) return false;
    actBegin("Bouncy Ball"); Layer& L = *g_act.L; const int W = g_doc.w; int idx = (int)g_doc.balls.size();
    // older balls whose boxes this one covers keep bouncing underneath it (the 3 newest of them)
    int ov[3] = { -1, -1, -1 };
    for (int y = box.y0; y < box.y1; y++) for (int x = box.x0; x < box.x1; x++) {
        u32 f = L.fx[(size_t)y * W + x]; if ((f & 255) != FX_BALL) continue;
        int j = ballIdx(f);
        if (j == ov[0] || j == ov[1] || j == ov[2]) continue;
        if (j > ov[2]) { ov[2] = j; if (ov[2] > ov[1]) std::swap(ov[1], ov[2]); if (ov[1] > ov[0]) std::swap(ov[0], ov[1]); }
    }
    for (int k = 0; k < 3; k++) b.v[4][k] = (float)ov[k];
    for (int y = box.y0; y < box.y1; y++) for (int x = box.x0; x < box.x1; x++) {
        if (selAt(x, y) < 128) continue;
        size_t i = (size_t)y * W + x; u32 f = L.fx[i]; int id = (int)(f & 255);
        // remember what's under the ball so it keeps moving there (shader paint, grass, lava, flames, laser)
        u32 under = 0;
        if (id == FX_RAYS) L.col[i] = raysBake(L.col[i], f);   // the light stays (still) under the ball
        if (id == FX_EYE) L.col[i] = eyePx(L.col[i], f, 0.f);  // so does a googly eye (its pupil stops)
        if (isNeon(f)) L.col[i] = neonBake(L.col[i], f, x, y);  // and a neon sign (lit, not flickering)
        if (id == FX_BALL) under = f & 0xFFFE0000u;
        else if (isGrassFx(f)) under = (u32)BALL_U_GRASS << 17 | (u32)(grassH(f) / 2 & 63) << 24;
        else if (id >= 1 && id <= FX_COUNT) under = (u32)id << 17 | (f >> 8 & 255) << 24;   /* keeps its stroke distance */
        else if (id == FX_MOLTEN) under = (u32)BALL_U_MOLTEN << 17;
        else if (id == FX_FLAME) under = (u32)BALL_U_FLAME << 17 | (u32)(flameH(f) / 4 & 31) << 24 | (u32)tclamp(flameFull(f) / 16 - 1, 0, 7) << 29;
        else if (id == FX_LASER) under = (u32)BALL_U_LASER << 17 | (f >> 24 & 15) << 24;
        L.fx[i] = FX_BALL | (u32)idx << 8 | under;
    }
    g_doc.balls.push_back(b);
    g_act.dirty = box; layerTouch(L, box); actEnd();
    return true;
}

// ---------------------------------------------------------------- airplane ----------------------------------------------------------------
// Drag a flight path (or just click: it flies off to the right). When you let go a little plane flies the path, then
// straight on until it's off the canvas, puffing out a contrail that's painted into the layer as it goes, in the
// colour / dither / shader you picked. Each plane keeps its own "before" picture so its whole contrail is one undo
// step, even while you carry on painting (only the pixels the contrail covered are undone).
struct Puff { float x, y, r, age; u8 s; };
struct Plane {
    std::vector<float> path; std::vector<float> segLen; float len = 0, d = 0, size = 10, ex = 1, ey = 0;
    float x = 0, y = 0, dx = 1, dy = 0; bool flying = true; float emitAt = 0;
    LayerP L; Paint pa; u32 seed = 1;
    std::vector<u32> sc, sf, so; std::vector<u8> cov; IRect dirty;   // the layer before the plane, the contrail's coverage
};
static std::vector<Plane> g_planes; static std::vector<float> g_planePath; static bool g_planeDrag = false;
static const float PLANE_SPEED = 260.f;   // canvas px per second
static float planeLength(const Plane&) { return 32.f; }   // the sprite is always the same size; the options size the contrail
static void planeAt(const Plane& p, float dist, float& x, float& y, float& dx, float& dy) {
    const auto& P = p.path; size_t n = P.size() / 2;
    if (dist <= p.len && n >= 2) {
        for (size_t i = 1; i < n; i++) {
            float L = p.segLen[i - 1];
            if (dist <= L || i == n - 1) {
                float t = L > 0 ? tclamp(dist / L, 0.f, 1.f) : 0.f, ax = P[2 * i - 2], ay = P[2 * i - 1], bx = P[2 * i], by = P[2 * i + 1];
                x = ax + (bx - ax) * t; y = ay + (by - ay) * t; if (L > 0) { dx = (bx - ax) / L; dy = (by - ay) / L; } else { dx = p.ex; dy = p.ey; }
                return;
            }
            dist -= L;
        }
    }
    float e = dist - p.len; x = P[P.size() - 2] + p.ex * e; y = P[P.size() - 1] + p.ey * e; dx = p.ex; dy = p.ey;
}
static void planeLaunch(int btn) {
    auto& P = g_planePath; if (P.size() < 2) return;
    finishPending(); selCommit();
    Plane p; p.path = P; p.size = (float)g_planeSize; p.L = g_doc.layers[g_doc.active]; p.seed = (u32)(rndf() * 1e9f) + 1;
    p.pa.color = btn == 1 ? g_bg : g_fg; p.pa.color2 = btn == 1 ? g_fg : g_bg; p.pa.pattern = g_pattern; p.pa.fxId = g_fx; p.pa.seed = rnd8(); p.pa.scale = g_fxScale;
    for (size_t i = 2; i + 1 < P.size(); i += 2) { float a = P[i] - P[i - 2], b = P[i + 1] - P[i - 1], l = sqrtf(a * a + b * b); p.segLen.push_back(l); p.len += l; }
    // the way out: the direction of the last few pixels of the path (a click flies off to the right)
    p.ex = 1; p.ey = 0;
    if (p.len > 2) {
        float bx = P[P.size() - 2], by = P[P.size() - 1], ax = bx, ay = by;
        for (size_t i = P.size() - 2; i >= 2; i -= 2) { ax = P[i - 2]; ay = P[i - 1]; if ((bx - ax) * (bx - ax) + (by - ay) * (by - ay) > 64) break; }
        float l = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); if (l > 0.5f) { p.ex = (bx - ax) / l; p.ey = (by - ay) / l; }
    }
    planeAt(p, 0, p.x, p.y, p.dx, p.dy);
    frontOpen(*p.L); p.sc = p.L->col; p.sf = p.L->fx; p.so = p.L->ov; p.cov.assign(p.sc.size(), 0);
    g_planes.push_back(std::move(p));
}
static bool planeLayerOk(const Plane& p) {
    if (p.L->col.size() != p.sc.size() || p.sc.size() != (size_t)g_doc.w * g_doc.h) return false;
    for (auto& l : g_doc.layers) if (l == p.L) return true;
    return false;
}
// are there balloons for the plane's paint to go in front of?
static bool planeFront(Plane& p, bool shareAct) {
    if (!frontOpen(*p.L)) return false;
    if (p.so.size() != p.sc.size()) p.so.assign(p.sc.size(), 0);   // the first balloon came after take-off
    if (shareAct && g_act.so.size() != p.sc.size()) g_act.so.assign(p.sc.size(), 0);
    return true;
}
// one pixel of the plane's paint, covering v
static inline void planePut(Plane& p, int x, int y, int v, u8 s, bool shareAct, bool front) {
    const size_t i = (size_t)y * g_doc.w + x; if (v <= p.cov[i]) return;
    p.cov[i] = (u8)v; Layer& L = *p.L;
    u32 c = p.sc[i], f = p.sf[i], pc, pf; paintAt(p.pa, x, y, s, pc, pf); blendInto(c, f, pc, pf, v);
    L.col[i] = c; L.fx[i] = f;
    if (front) { FrontPx fp = frontPrev(p.so[i], p.sc[i], x, y); frontBlend(fp, pc, v); L.ov[i] = frontPack(fp, g_doc.gen, p.so[i] && frontLight(f)); }
    if (shareAct) { g_act.sc[i] = c; g_act.sf[i] = f; if (front) g_act.so[i] = L.ov[i]; }
}
static void planePuff(Plane& p, const Puff& q) {   // a soft, slightly ragged round puff, painted straight into the layer
    if (!planeLayerOk(p)) return;
    Layer& L = *p.L; const int W = g_doc.w;
    bool shareAct = g_act.on && g_act.L == p.L && g_act.sc.size() == p.sc.size();   // a stroke in progress paints over it
    IRect box = mkRect((int)floorf(q.x - q.r), (int)floorf(q.y - q.r), (int)ceilf(2 * q.r) + 2, (int)ceilf(2 * q.r) + 2).clipped(W, g_doc.h);
    if (box.empty()) return;
    const bool front = planeFront(p, shareAct);
    for (int y = box.y0; y < box.y1; y++) for (int x = box.x0; x < box.x1; x++) {
        float ddx = x + .5f - q.x, ddy = y + .5f - q.y, dd = (ddx * ddx + ddy * ddy) / (q.r * q.r); if (dd >= 1) continue;
        int v = (int)(tclamp((1.f - dd) * 1.8f - bombHash(x, y, p.seed) * 0.35f, 0.f, 1.f) * 255) * selAt(x, y) / 255;
        planePut(p, x, y, v, q.s, shareAct, front);
    }
    p.dirty.add(box); layerTouch(L, box, false);
    if (shareAct) recompose(box);
}
// a hard-edged disc of the plane's paint (for the crash splatter), straight into its layer like the puffs
static void planeDisc(Plane& p, float cx, float cy, float r, u8 s, IRect& box) {
    if (r <= 0.05f) return;
    const int W = g_doc.w;
    bool shareAct = g_act.on && g_act.L == p.L && g_act.sc.size() == p.sc.size(); const bool front = planeFront(p, shareAct);
    IRect b = mkRect((int)floorf(cx - r) - 1, (int)floorf(cy - r) - 1, (int)ceilf(2 * r) + 3, (int)ceilf(2 * r) + 3).clipped(W, g_doc.h);
    for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
        int v = (int)(tclamp(r - hypotf(x + .5f - cx, y + .5f - cy) + 0.5f, 0.f, 1.f) * 255) * selAt(x, y) / 255;
        planePut(p, x, y, v, s, shareAct, front);
    }
    box.add(b);
}
// a mid-air crash: the plane bursts into a splat of its paint, thrown on the way it was flying
struct PlaneBoom { float x, y, age, R; };
static std::vector<PlaneBoom> g_planeBooms;
static void planeSplatter(Plane& p, float cx, float cy) {
    if (!planeLayerOk(p)) return;
    float R = tmax(9.f, p.size * 1.6f + 6.f), th = atan2f(p.dy, p.dx), p1 = rndf() * 6.28f, p2 = rndf() * 6.28f;
    float ox = cx + p.dx * R * 0.35f, oy = cy + p.dy * R * 0.35f; u8 s = (u8)(rndf() * 255); IRect box;
    auto edge = [&](float a) { return R * (1.f + 0.2f * sinf(3 * a + p1) + 0.12f * sinf(7 * a + p2)) * (0.75f + 0.5f * tmax(0.f, cosf(a - th))); };
    for (int k = 0; k < 48; k++) {   // the blob: a fan of overlapping discs out to the lumpy rim
        float a = k / 48.f * 6.2831853f, e = edge(a);
        for (float d = 0; d < e; d += R * 0.3f) planeDisc(p, ox + cosf(a) * d, oy + sinf(a) * d, R * 0.32f, s, box);
    }
    int spikes = 7 + (int)(rndf() * 7);
    for (int i = 0; i < spikes; i++) {   // streaks of paint flung on, mostly forwards
        float a = rndf() < 0.7f ? th + (rndf() - .5f) * 2.4f : rndf() * 6.2831853f, ca = cosf(a), sa = sinf(a);
        float r0 = edge(a) * 0.8f, len = R * (0.6f + 2.2f * rndf() * rndf()), w = R * (0.08f + 0.12f * rndf());
        for (float t = 0; t <= 1.f; t += 1.f / tmax(2.f, len)) planeDisc(p, ox + ca * (r0 + len * t), oy + sa * (r0 + len * t), w * (1.f - 0.75f * t), s, box);
        if (rndf() < 0.6f) planeDisc(p, ox + ca * (r0 + len + w * 2.5f), oy + sa * (r0 + len + w * 2.5f), w * 0.8f, s, box);
    }
    for (int i = 0, n = 8 + (int)(rndf() * 12); i < n; i++) {   // loose droplets (bits of plane)
        float a = rndf() < 0.6f ? th + (rndf() - .5f) * 3.f : rndf() * 6.2831853f, d = R * (1.3f + 2.4f * rndf());
        planeDisc(p, ox + cosf(a) * d, oy + sinf(a) * d, R * (0.04f + 0.1f * rndf() * rndf()), s, box);
    }
    box = box.clipped(g_doc.w, g_doc.h);
    if (!box.empty()) { p.dirty.add(box); layerTouch(*p.L, box, false); if (g_act.on && g_act.L == p.L && g_act.sc.size() == p.sc.size()) recompose(box); }
}
static void planeDone(Plane& p) {   // one undo step for the whole contrail, touching only the pixels it covered
    if (!planeLayerOk(p) || p.dirty.empty()) return;
    IRect r = p.dirty.clipped(g_doc.w, g_doc.h); const int W = g_doc.w; const bool front = !p.so.empty() && p.so.size() == p.L->ov.size();
    for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) {
        size_t i = (size_t)y * W + x; if (!p.cov[i]) { p.sc[i] = p.L->col[i]; p.sf[i] = p.L->fx[i]; if (front) p.so[i] = p.L->ov[i]; }
    }
    pushPixelUndo("Bottle Rocket", p.L, r, p.sc, p.sf, p.so);
}
static void planeStep(Plane& p, float dt) {
    float nd = p.d + PLANE_SPEED * dt, back = planeLength(p) * 0.42f;
    for (; p.emitAt <= nd; p.emitAt += 2.5f) {   // a puff every 2.5 px, from behind the plane
        float x, y, dx, dy; planeAt(p, p.emitAt, x, y, dx, dy);
        float j = p.size * 0.18f, r = tmax(1.f, p.size * 0.5f * (0.75f + 0.45f * rndf()));
        float bk = back + r * 0.8f + j;   // the puff's front edge stays behind the tail, so the trail never runs under the plane
        planePuff(p, { x - dx * bk + (rndf() - .5f) * 2 * j, y - dy * bk + (rndf() - .5f) * 2 * j, r, 0.f, (u8)((int)(p.emitAt / 4) & 255) });
    }
    p.d = nd; planeAt(p, p.d, p.x, p.y, p.dx, p.dy);
    float m = planeLength(p) + p.size * 2;
    bool out = p.x < -m || p.y < -m || p.x > g_doc.w + m || p.y > g_doc.h + m;
    if ((p.d > p.len && out) || p.d > p.len + 4000) p.flying = false;
}
static void planesCollide() {   // two planes that meet in the air both go up in a splatter of their paint
    for (size_t i = 0; i < g_planes.size(); i++) for (size_t j = i + 1; j < g_planes.size(); j++) {
        Plane& a = g_planes[i]; Plane& b = g_planes[j];
        if (!a.flying || !b.flying) continue;
        float hit = planeLength(a) * 0.55f, dx = a.x - b.x, dy = a.y - b.y;
        if (dx * dx + dy * dy > hit * hit) continue;
        if (a.x < 0 || a.y < 0 || a.x > g_doc.w || a.y > g_doc.h) continue;   // only over the canvas
        float cx = (a.x + b.x) / 2, cy = (a.y + b.y) / 2;
        planeSplatter(a, cx, cy); planeSplatter(b, cx, cy);
        a.flying = b.flying = false;
        g_planeBooms.push_back({ cx, cy, 0.f, tmax(14.f, (a.size + b.size) * 0.9f + 12.f) });
        float ux = (float)cxToUI(cx), uy = (float)cyToUI(cy);
        for (int k = 0; k < 30; k++) {   // bits of plane and paint flying off (particles live in screen space)
            float an = rndf() * 6.2831853f, sp = 50.f + 180.f * rndf();
            g_parts.push_back({ ux, uy, cosf(an) * sp, sinf(an) * sp - 70.f, 0.4f + 0.5f * rndf(), k % 3 == 0 ? HEX(0xE8E8E8) : k % 3 == 1 ? a.pa.color : b.pa.color });
        }
    }
}
static void planesUpdate(double dt) {
    for (auto& b : g_planeBooms) b.age += (float)dt;
    g_planeBooms.erase(std::remove_if(g_planeBooms.begin(), g_planeBooms.end(), [](const PlaneBoom& b) { return b.age > 0.45f; }), g_planeBooms.end());
    for (auto& p : g_planes) if (p.flying) planeStep(p, (float)dt);
    planesCollide();
    for (size_t i = 0; i < g_planes.size();) {
        Plane& p = g_planes[i];
        if (!p.flying) { planeDone(p); g_planes.erase(g_planes.begin() + i); continue; }
        i++;
    }
}
static void bombsForget() { g_bombs.clear(); g_blasts.clear(); g_planes.clear(); g_planeBooms.clear(); }
static void planesFinishNow() {   // before undo / save: every plane flies the rest of its way at once
    for (auto& p : g_planes) { int n = 0; while (p.flying && n++ < 4000) planeStep(p, 1.f / 60.f); planeDone(p); }
    g_planes.clear();
}
static void drawToolOverlays(int phase) {
    if (g_sortDrag) {
        IRect b = sortBox(); int ux0 = cxToUI((float)b.x0), uy0 = cyToUI((float)b.y0), ux1 = cxToUI((float)b.x1), uy1 = cyToUI((float)b.y1);
        antsLine(ux0, uy0, ux1, uy0, phase); antsLine(ux1, uy0, ux1, uy1, phase); antsLine(ux1, uy1, ux0, uy1, phase); antsLine(ux0, uy1, ux0, uy0, phase);
    }
    drawPossessedGhost();
    drawDriftCar(phase);
    drawPaintballs(); drawTorchFlame(); drawTermites(); drawLaserPointer(); drawRaysPreview(phase); drawEyesPreview(phase); drawArrowRingPreview(phase);
    if (g_tool == T_BALL && TS.overView) {   // how high it will bounce
        float R = tmax(2.f, g_ballSize / 2.f); int ux = cxToUI(TS.mcx), top = cyToUI(TS.mcy - R - g_ballHeight), bot = cyToUI(TS.mcy - R);
        for (int y = top; y < bot; y += 3) antsPixel(ux, y, 0);
        for (int k = -3; k <= 3; k++) antsPixel(ux + k, top, 0);
    }
    if (g_planeDrag) { auto& P = g_planePath; for (size_t i = 2; i + 1 < P.size(); i += 2) antsLine(cxToUI(P[i - 2]), cyToUI(P[i - 1]), cxToUI(P[i]), cyToUI(P[i + 1]), phase); }
    float k = g_zoom / g_scale;
    for (auto& b : g_planeBooms) {   // the crash: a fireball that swells and burns away into holes
        float e = b.age / 0.45f, r = b.R * (0.35f + 0.9f * sqrtf(e)) * k; int ux = cxToUI(b.x), uy = cyToUI(b.y), ir = (int)ceilf(r);
        for (int y = -ir; y <= ir; y++) for (int x = -ir; x <= ir; x++) {
            float d = sqrtf((float)(x * x + y * y)) / tmax(1.f, r); if (d > 1) continue;
            u32 hsh = (u32)(x * 374761393 + y * 668265263) ^ (u32)(b.x * 97 + b.y * 13); hsh = (hsh ^ (hsh >> 13)) * 1274126177u;
            if ((hsh & 1023) / 1023.f < e * 1.1f - 0.1f + d * 0.3f) continue;   // burning away, from the edge in
            pset(ux + x, uy + y, d < 0.35f + 0.3f * (1 - e) ? HEX(0xFFF6C0) : d < 0.7f ? HEX(0xFFB020) : HEX(0xE04010));
        }
    }
    // the planes go over everything painted, every contrail included (theirs and each other's): first all the
    // shadows, then all the outlines, then all the planes, so no plane's shadow or outline lands on another plane
    auto planeMask = [&](Plane& p, float ox, float oy, int pass) {
        float ps = planeLength(p) / 16.f * k, ca = p.dx, sa = p.dy, ux = (originX() + p.x * g_zoom) / g_scale + ox, uy = (originY() + p.y * g_zoom) / g_scale + oy;
        int R = (int)ceilf(ps * 12) + 1;
        auto at = [&](int x, int y) -> char {
            float lx = (x * ca + y * sa) / ps + 8.f, ly = (-x * sa + y * ca) / ps + 8.f;
            int ix = (int)floorf(lx), iy = (int)floorf(ly); if (ix < 0 || iy < 0 || ix > 15 || iy > 15) return '.';
            return IC_PLANE[iy][ix];
        };
        for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
            char ch = at(x, y);
            if (pass == 2) { if (ch != '.') pset((int)ux + x, (int)uy + y, iconColor(ch)); continue; }
            if (pass == 0) { if (ch != '.') pblend((int)ux + x, (int)uy + y, HEX(0x000000), 90); continue; }
            if (ch == '.' && (at(x - 1, y) != '.' || at(x + 1, y) != '.' || at(x, y - 1) != '.' || at(x, y + 1) != '.')) pset((int)ux + x, (int)uy + y, HEX(0x101010));
        }
    };
    float sh = tmax(2.f, 32.f / 16.f * k * 2.5f);
    for (auto& p : g_planes) if (p.flying) planeMask(p, sh, sh, 0);
    for (auto& p : g_planes) if (p.flying) planeMask(p, 0, 0, 1);
    for (auto& p : g_planes) if (p.flying) planeMask(p, 0, 0, 2);
    for (auto& p : g_planes) if (p.flying) {   // the rocket's sparks, spitting out of its tail
        float ps = planeLength(p) / 16.f * k, ux = (originX() + p.x * g_zoom) / g_scale - p.dx * ps * 6.5f, uy = (originY() + p.y * g_zoom) / g_scale - p.dy * ps * 6.5f;
        for (int i = 0; i < 14; i++) {
            float d = rndf() * ps * 5.f, a = (rndf() - .5f) * 1.3f, ca = cosf(a), sa = sinf(a);
            float vx = -(p.dx * ca - p.dy * sa), vy = -(p.dx * sa + p.dy * ca);
            u32 c = rndf() < 0.35f ? HEX(0xFFFFC0) : rndf() < 0.6f ? HEX(0xFFD020) : HEX(0xFF7010);
            int sz = ps >= 2.f && rndf() < 0.4f ? 2 : 1;
            fillRect((int)(ux + vx * d), (int)(uy + vy * d), sz, sz, c);
        }
    }
}
static void toolDown(int btn, float cx, float cy, bool dbl) {
    int px = (int)floorf(cx), py = (int)floorf(cy);
    int mods = platMods();
    if (g_tool != T_TREE) treeFinishNow();   // a growing tree is finished at once by anything but planting another
    bool keepDrips = false;
    if (g_dripping) {
        // spraying again in the same colour while drips still run: the last stroke becomes its own undo step now and
        // its drips keep running on into the new stroke (they used to be merged into one step, so one undo took
        // away several strokes)
        if (g_tool == T_AIRBRUSH && g_act.on && g_act.pa.color == (btn == 1 ? g_bg : g_fg) && g_act.pa.fxId == g_fx) { actEnd(); g_dripping = false; keepDrips = true; }
        else { dripsFinish(); actEnd(); }
    }
    TS.btn = btn;
    achToolUsed(g_tool, g_fireMode, btn);
    if (g_tool == T_PICKER) { pickAt(px, py, btn); TS.btn = -1; return; }
    if (g_tool == T_ZOOM) { zoomStep(btn == 1 ? -1 : 1, originX() + cx * g_zoom, originY() + cy * g_zoom); TS.btn = -1; return; }
    if (g_tool == T_BOMB) { bombAt(cx, cy); TS.btn = -1; return; }
    if (g_tool == T_PIXSORT) { selCommit(); g_sortDrag = true; g_sortX0 = g_sortX1 = cx; g_sortY0 = g_sortY1 = cy; return; }
    if (g_tool == T_PLANE) { g_planeDrag = true; g_planePath = { cx, cy }; return; }
    if (g_tool == T_GRASS) { grassDown(btn, cx, cy); return; }
    if (g_tool == T_BALL) { ballDrop(btn, cx, cy); TS.btn = -1; return; }
    if (g_tool == T_TREE) { treePlant(btn, cx, cy); TS.btn = -1; return; }
    if (g_tool == T_POSSESSED) { possessedStart(btn, cx, cy); return; }
    if (g_tool == T_TWIRL) { twirlStart(btn, cx, cy); return; }
    if (g_tool == T_DRIFT) { driftDown(btn, cx, cy); return; }
    if (g_tool == T_PAINTBALL) { pbDown(btn, cx, cy); return; }
    if (g_tool == T_FIRE) { fireDown(btn, cx, cy); return; }
    if (g_tool == T_TERMITES) { termitesDown(btn, cx, cy); return; }
    if (g_tool == T_BALLOON) { balloonPlace(btn, cx, cy); TS.btn = -1; return; }
    if (g_tool == T_LASER) { laserDown(btn, cx, cy); return; }
    if (g_tool == T_RAYS) { raysPlace(btn, cx, cy); TS.btn = -1; return; }
    if (g_tool == T_EYES) { eyesDown(btn, cx, cy); return; }
    if (g_tool == T_WIRE) { wireDown(cx, cy); return; }
    if (g_tool == T_NEON) { neonDown(btn, cx, cy); return; }
    if (g_tool == T_LIGHTNING) { boltDown(btn, cx, cy); return; }
    if (g_tool == T_ARROW) { arrowDown(cx, cy); return; }
    if (g_tool == T_DRAIN) {
        selCommit(); actBegin("Pixel Drain"); g_drainX = cx; g_drainY = cy; g_drainSeed = (u32)(rndf() * 1e9f) + 1;
        g_drainAcc.assign(g_doc.w, 0.f); return;
    }
    if (g_tool == T_TEXT) {
        commitText(); selCommit();
        actBegin("Text"); setupPaint(btn); TS.textOn = true; TS.tx = px; TS.ty = py; TS.text.clear(); TS.btn = -1; return;
    }
    if (g_tool == T_FILL) {
        selCommit(); actBegin("Fill"); setupPaint(btn);
        IRect r = floodCov(px, py, g_tolerance); g_act.dirty = r; recompose(r); actEnd(); TS.btn = -1; return;
    }
    if (isSelTool(g_tool)) {
        if (btn != 0) { TS.btn = -1; return; }
        if (g_tool == T_POLYSEL && TS.selMode == 4) {
            auto& P = TS.lasso; float dx = (cx - P[0]) * g_zoom, dy = (cy - P[1]) * g_zoom;
            if (dbl || (P.size() >= 6 && dx * dx + dy * dy < 64)) { finishPolySel(true); TS.btn = -1; return; }
            P.push_back(cx); P.push_back(cy); TS.btn = -1; return;
        }
        if (g_sel.on && selAt(px, py) > 0) {
            if (!g_sel.floating) {
                selLift(g_selTransparent, g_bg);
                if (mods & MOD_CTRL) { g_sel.baseC = g_sel.undoC; g_sel.baseF = g_sel.undoF; g_sel.baseO = g_sel.undoO; g_sel.what = "Copy selection"; }
            } else if (mods & MOD_CTRL) {   // drop a copy here and keep dragging another
                IRect cur = mkRect(g_sel.x, g_sel.y, g_sel.w, g_sel.h).clipped(g_doc.w, g_doc.h);
                for (int y = cur.y0; y < cur.y1; y++) { size_t i = (size_t)y * g_doc.w + cur.x0; memcpy(&g_sel.baseC[i], &g_sel.L->col[i], cur.w() * 4); memcpy(&g_sel.baseF[i], &g_sel.L->fx[i], cur.w() * 4); if (!g_sel.baseO.empty() && g_sel.baseO.size() == g_sel.L->ov.size()) memcpy(&g_sel.baseO[i], &g_sel.L->ov[i], cur.w() * 4); }
            }
            TS.selMode = 3; TS.grabX = cx - g_sel.x; TS.grabY = cy - g_sel.y; return;
        }
        if (selRotateZone(cx, cy)) {   // goochie: grab just outside the selection and drag up / down to turn it
            if (!g_sel.floating) selLift(g_selTransparent, g_bg);
            selRotateBegin(); TS.selMode = 5; TS.grabY = (float)g_m.y; return;
        }
        selCommit(); selClearMask();
        if (g_tool == T_RECTSEL || g_tool == T_ELLSEL) { TS.selMode = 1; TS.sx = TS.ex = px; TS.sy = TS.ey = py; }
        else if (g_tool == T_FREESEL) { TS.selMode = 2; TS.lasso = { cx, cy }; }
        else { TS.selMode = 4; TS.lasso = { cx, cy }; TS.btn = -1; }
        return;
    }
    if (g_tool == T_CURVE && TS.curveStage) {
        if (TS.curveStage == 1) { TS.cp[2] = TS.cp[4] = cx; TS.cp[3] = TS.cp[5] = cy; } else { TS.cp[4] = cx; TS.cp[5] = cy; }
        curveRender(); return;
    }
    if (g_tool == T_POLYGON) {
        if (!TS.polyOn) { selCommit(); actBegin("Polygon"); setupPaint(btn); TS.polyOn = true; TS.poly = { floorf(cx) + .5f, floorf(cy) + .5f, floorf(cx) + .5f, floorf(cy) + .5f }; polyRender(false); return; }
        auto& P = TS.poly; float dx = (cx - P[0]) * g_zoom, dy = (cy - P[1]) * g_zoom;
        if (dbl || (P.size() >= 8 && dx * dx + dy * dy < 64)) { if (!dbl || P.size() >= 8) { if (!dbl) { P.pop_back(); P.pop_back(); } } finishPoly(true); TS.btn = -1; return; }
        P.push_back(floorf(cx) + .5f); P.push_back(floorf(cy) + .5f); polyRender(false); return;
    }
    selCommit();
    if (isShapeTool(g_tool) || g_tool == T_CURVE) {
        actBegin(TOOL_NAMES[g_tool]); setupPaint(btn); TS.sx = TS.ex = px; TS.sy = TS.ey = py;
        if (g_tool == T_BUBBLE) g_bubbleSeed = (u32)rnd8() << 24 ^ (u32)rnd8() << 16 ^ (u32)rnd8() << 8 ^ rnd8();   // this bubble's own wobble
        if (g_tool == T_CURVE) { TS.cp[0] = TS.cp[2] = TS.cp[4] = TS.cp[6] = px + .5f; TS.cp[1] = TS.cp[3] = TS.cp[5] = TS.cp[7] = py + .5f; }
        return;
    }
    if (g_tool == T_GRADIENT) {
        actBegin("Gradient", PM_GRADIENT); setupPaint(btn); g_act.gradRadial = g_gradRadial;
        g_act.gx0 = g_act.gx1 = cx; g_act.gy0 = g_act.gy1 = cy;
        TS.gradLine = true; return;   // only a guide line while dragging; the gradient goes down on release
    }
    if (isBrushTool(g_tool)) {
        if (g_tool == T_STAMP && (btn == 1 || (mods & MOD_ALT))) { TS.cloneSet = true; TS.cloneX = px; TS.cloneY = py; toast("Clone source set", 1.2); TS.btn = -1; return; }
        if (g_tool == T_STAMP && !TS.cloneSet) { toast("Right-click to set where to copy from first"); TS.btn = -1; return; }
        int mode = g_tool == T_ERASER ? PM_ERASE : g_tool == T_STAMP ? PM_CLONE : PM_PAINT;
        actBegin(TOOL_NAMES[g_tool], mode); setupPaint(btn, g_tool == T_SHADER ? (g_fx ? g_fx : 1) : -1);
        if (g_tool == T_MARKER) g_act.opacity = 0.42f;
        if (g_tool == T_STAMP) { g_act.cloneDx = TS.cloneX - px; g_act.cloneDy = TS.cloneY - py; }
        TS.lx = cx; TS.ly = cy; TS.dist = 0; TS.airAcc = 0;
        if (g_tool == T_AIRBRUSH) { if (!keepDrips) g_drips.clear(); g_dwell = 0; g_dripAcc = 1.f; /* the first drip starts right away */ g_dripAnchorX = cx; g_dripAnchorY = cy; g_sprayPX = cx; g_sprayPY = cy; g_mistSeed = (u32)(rndf() * 1e6f) + 1; wetReset(); sprayFrame(1.0 / 30); return; }
        float r; bool aa; int kind; brushParams(r, aa, kind);
        ppReset(); IRect out; dabLine(cx, cy, cx, cy, r, aa, kind, TS.dist, out); g_dabHatch = 0; g_dabPP = false; g_act.dirty.add(out); recompose(out);
    }
}
static void toolMove(float cx, float cy) {
    int px = (int)floorf(cx), py = (int)floorf(cy); bool shift = (platMods() & MOD_SHIFT) != 0;
    if (TS.polyOn) { auto& P = TS.poly; P[P.size() - 2] = floorf(cx) + .5f; P[P.size() - 1] = floorf(cy) + .5f; polyRender(false); return; }
    if (TS.btn < 0) return;
    if (isSelTool(g_tool)) {
        if (TS.selMode == 3) selMoveTo((int)lroundf(cx - TS.grabX), (int)lroundf(cy - TS.grabY));
        else if (TS.selMode == 5) {   // down turns it clockwise, up anticlockwise; goochie: in whole 1 degree steps (one per 2 px), Shift snaps to 15
            float deg = roundf(g_selRot.startAng * 180.f / 3.14159265f + (g_m.y - TS.grabY) * 0.5f);
            if (shift) deg = roundf(deg / 15.f) * 15.f;
            int shown = ((int)deg % 360 + 360) % 360;
            if (fabsf(deg * 3.14159265f / 180.f - g_selRot.ang) > 1e-5f) selRotateTo(deg * 3.14159265f / 180.f);
            toast(fmt("Rotate: %d degrees", shown), 1.5);
        }
        else if (TS.selMode == 1) { TS.ex = px; TS.ey = py; if (shift) { int d = tmax(abs(TS.ex - TS.sx), abs(TS.ey - TS.sy)); TS.ex = TS.sx + (TS.ex < TS.sx ? -d : d); TS.ey = TS.sy + (TS.ey < TS.sy ? -d : d); } }
        else if (TS.selMode == 2) { auto& P = TS.lasso; float dx = cx - P[P.size() - 2], dy = cy - P[P.size() - 1]; if (dx * dx + dy * dy >= 1) { P.push_back(cx); P.push_back(cy); } }
        return;
    }
    if (g_tool == T_PIXSORT && g_sortDrag) {
        g_sortX1 = cx; g_sortY1 = cy;
        if (shift) { float d = tmax(fabsf(cx - g_sortX0), fabsf(cy - g_sortY0)); g_sortX1 = g_sortX0 + (cx < g_sortX0 ? -d : d); g_sortY1 = g_sortY0 + (cy < g_sortY0 ? -d : d); }
        return;
    }
    if (g_tool == T_PLANE && g_planeDrag) {
        auto& P = g_planePath; float dx = cx - P[P.size() - 2], dy = cy - P[P.size() - 1];
        if (dx * dx + dy * dy >= 4) { P.push_back(cx); P.push_back(cy); }
        return;
    }
    if (g_tool == T_EYES) { eyesMove(cx, cy); return; }
    if (!g_act.on) return;
    if (g_tool == T_DRAIN) { g_drainX = cx; g_drainY = cy; return; }
    if (g_tool == T_POSSESSED) { g_poss.cx = cx; g_poss.cy = cy; return; }
    if (g_tool == T_TWIRL) { g_twCX = cx; g_twCY = cy; return; }
    if (g_tool == T_DRIFT) { g_car.gx = cx; g_car.gy = cy; return; }
    if (g_tool == T_PAINTBALL) { g_pbAimX = cx; g_pbAimY = cy; return; }
    if (g_tool == T_FIRE) { fireMove(cx, cy); return; }
    if (g_tool == T_TERMITES) { g_termX = cx; g_termY = cy; return; }
    if (g_tool == T_LASER) { laserMove(cx, cy, shift); return; }
    if (g_tool == T_WIRE) { wireMove(cx, cy, shift); return; }
    if (g_tool == T_NEON) { neonMove(cx, cy, shift); return; }
    if (g_tool == T_LIGHTNING) { boltMove(cx, cy); return; }
    if (g_tool == T_ARROW) { arrowMove(cx, cy, shift); return; }
    if (g_tool == T_GRASS) { grassAlong(g_grassLX, g_grassLY, cx, cy); g_grassLX = cx; g_grassLY = cy; return; }
    if (g_tool == T_CURVE && TS.curveStage) {
        if (TS.curveStage == 1) { TS.cp[2] = TS.cp[4] = cx; TS.cp[3] = TS.cp[5] = cy; } else { TS.cp[4] = cx; TS.cp[5] = cy; }
        curveRender(); return;
    }
    if (isShapeTool(g_tool) || g_tool == T_CURVE) {
        TS.ex = px; TS.ey = py;
        Action& A = g_act; clearCov(A.last); IRect n;
        if (g_tool == T_LINE || g_tool == T_CURVE) {
            float ex = px + .5f, ey = py + .5f, sx = TS.sx + .5f, sy = TS.sy + .5f;
            if (shift) { float dx = ex - sx, dy = ey - sy, a = atan2f(dy, dx), s = roundf(a / 0.785398f) * 0.785398f, l = sqrtf(dx * dx + dy * dy); ex = sx + roundf(cosf(s) * l); ey = sy + roundf(sinf(s) * l); }
            n = segCov(sx, sy, ex, ey, (float)g_lineWidth, g_smooth);
            if (g_tool == T_CURVE) { TS.cp[6] = ex; TS.cp[7] = ey; TS.cp[2] = sx; TS.cp[3] = sy; TS.cp[4] = ex; TS.cp[5] = ey; }
        } else {
            int ex = px, ey = py;
            if (shift) { int d = tmax(abs(ex - TS.sx), abs(ey - TS.sy)); ex = TS.sx + (ex < TS.sx ? -d : d); ey = TS.sy + (ey < TS.sy ? -d : d); }
            float x0 = (float)tmin(TS.sx, ex), x1 = (float)tmax(TS.sx, ex) + 1, y0 = (float)tmin(TS.sy, ey), y1 = (float)tmax(TS.sy, ey) + 1;
            int kind = g_tool == T_ELLIPSE ? SH_ELLIPSE : g_tool == T_RRECT ? SH_RRECT : g_tool == T_BUBBLE ? (g_bubbleStyle == 1 ? SH_THOUGHT : g_bubbleStyle == 2 ? SH_SHOUT : SH_BUBBLE) : SH_RECT;
            if (g_fillStyle == 2) { A.pb.color = A.pa.color; A.pb.color2 = A.pa.color2; }
            n = shapeCov(kind, x0, y0, x1, y1, (float)g_lineWidth, g_fillStyle, g_smooth);
        }
        IRect u = A.last; u.add(n); A.dirty.add(n); recompose(u); A.last = n; return;
    }
    if (g_tool == T_GRADIENT) {
        g_act.gx1 = cx; g_act.gy1 = cy;
        if (shift) { float dx = cx - g_act.gx0, dy = cy - g_act.gy0, a = atan2f(dy, dx), s = roundf(a / 0.785398f) * 0.785398f, l = sqrtf(dx * dx + dy * dy); g_act.gx1 = g_act.gx0 + cosf(s) * l; g_act.gy1 = g_act.gy0 + sinf(s) * l; }
        return;
    }
    if (isBrushTool(g_tool)) {
        if (g_tool == T_AIRBRUSH) { TS.dist += sqrtf((cx - TS.lx) * (cx - TS.lx) + (cy - TS.ly) * (cy - TS.ly)); TS.lx = cx; TS.ly = cy; return; }
        float r; bool aa; int kind; brushParams(r, aa, kind);
        IRect out; dabLine(TS.lx, TS.ly, cx, cy, r, aa, kind, TS.dist, out); g_dabHatch = 0; g_dabPP = false; TS.lx = cx; TS.ly = cy;
        g_act.dirty.add(out); recompose(out);
    }
}
static void toolUp(int btn, float cx, float cy) {
    if (btn != TS.btn) return;
    TS.btn = -1;
    if (g_tool == T_DRIFT) { g_car.held = false; return; }   // let go: it coasts on, still marking, until it stops
    if (g_tool == T_PAINTBALL) { g_pbHeld = false; return; }   // balls still in the air land, drips run, then the step ends
    if (g_tool == T_LASER) { if (laserMine()) { balloonsHazards(); actEnd(); } g_lzPts.clear(); return; }
    if (g_tool == T_EYES) { eyesUp(); return; }
    if (g_tool == T_LIGHTNING) { boltUp(cx, cy); return; }
    if (g_tool == T_ARROW) { if (arrowMine()) { arrowMove(cx, cy, (platMods() & MOD_SHIFT) != 0); actEnd(); } return; }
    if (g_tool == T_WIRE) { if (wireMine()) { wireMove(cx, cy, (platMods() & MOD_SHIFT) != 0); wireFinish(); actEnd(); } return; }
    if (g_tool == T_NEON) { if (neonMine()) { neonMove(cx, cy, (platMods() & MOD_SHIFT) != 0); neonFinish(); actEnd(); } return; }
    if (g_tool == T_TERMITES) { g_termHeld = false; return; }   // no more come out; the ones loose keep eating
    if (g_tool == T_FIRE) {   // the torch and the flames end here; poured lava keeps flowing until it runs out
        if (fireMine("Lava")) { g_lavaHeld = false; return; }
        if (fireMine("Torch") || fireMine("Flames")) actEnd();
        return;
    }
    if (g_sortDrag) {
        g_sortDrag = false; IRect b = sortBox();
        if (b.w() < 2 && b.h() < 2) return;
        int runs = pixelSort(b); if (!runs) toast("Nothing bright enough to sort: lower the threshold", 2.0);
        return;
    }
    if (g_planeDrag) {
        g_planeDrag = false; auto& P = g_planePath; float dx = cx - P[P.size() - 2], dy = cy - P[P.size() - 1];
        if (dx * dx + dy * dy >= 1) { P.push_back(cx); P.push_back(cy); }
        planeLaunch(btn); return;
    }
    if (isSelTool(g_tool)) {
        if (TS.selMode == 3 || TS.selMode == 5) { TS.selMode = 0; return; }
        if (TS.selMode == 1) {
            TS.selMode = 0; int x0 = tmin(TS.sx, TS.ex), y0 = tmin(TS.sy, TS.ey), w = abs(TS.ex - TS.sx) + 1, h = abs(TS.ey - TS.sy) + 1;
            if (TS.sx == TS.ex && TS.sy == TS.ey) return;
            selSetBox(x0, y0, w, h);
            if (g_tool == T_ELLSEL) { float rx = w / 2.f, ry = h / 2.f; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float dx = (x + .5f - rx) / rx, dy = (y + .5f - ry) / ry; g_sel.m[(size_t)y * w + x] = dx * dx + dy * dy <= 1 ? 255 : 0; } }
            else std::fill(g_sel.m.begin(), g_sel.m.end(), (u8)255);
            selTrim(); return;
        }
        if (TS.selMode == 2) { TS.selMode = 4; finishPolySel(true); return; }
        return;
    }
    if (g_tool == T_CURVE && g_act.on) {
        if (TS.curveStage == 0) { if (TS.sx == TS.ex && TS.sy == TS.ey) { actCancel(); return; } TS.curveStage = 1; return; }
        if (TS.curveStage == 1) { TS.curveStage = 2; return; }
        finishCurve(); return;
    }
    if (g_tool == T_POLYGON) return;
    if (TS.gradLine) {   // the line is drawn: now fill the selection (or the whole layer) with the gradient
        TS.gradLine = false;
        if (!g_act.on) return;
        float dx = (g_act.gx1 - g_act.gx0) * g_zoom, dy = (g_act.gy1 - g_act.gy0) * g_zoom;
        if (dx * dx + dy * dy < 4) { actCancel(); return; }   // just a click: nothing
        IRect r = g_sel.on ? mkRect(g_sel.x, g_sel.y, g_sel.w, g_sel.h).clipped(g_doc.w, g_doc.h) : mkRect(0, 0, g_doc.w, g_doc.h);
        for (int y = r.y0; y < r.y1; y++) memset(&g_act.covA[(size_t)y * g_doc.w + r.x0], 255, r.w());
        g_act.dirty = r; recompose(r);
    }
    (void)cx; (void)cy;
    if (g_tool == T_AIRBRUSH && g_act.on) { dripsRelease(); if (g_dripping) return; }
    if (g_act.on && !TS.textOn) actEnd();
}

// ---------------------------------------------------------------- window input ----------------------------------------------------------------
static float g_mxP = 0, g_myP = 0;   // mouse in window pixels
static void updateCanvasMouse() {
    TS.mcx = (g_mxP - originX()) / g_zoom; TS.mcy = (g_myP - originY()) / g_zoom;
    TS.overView = LY.view.has(g_m.x, g_m.y) && !topDialog() && !fontBarHit(g_m.x, g_m.y) && g_cap != CAP_FONTBAR;
}
static void updateHover() {
    g_hoverHint.clear(); g_hoverLayer = -1;
    if (topDialog()) return;
    { auto& TB = toolButtons(); for (int s = 0; s < (int)TB.size(); s++) if (slotCell(s).has(g_m.x, g_m.y)) { g_hoverHint = toolButtonHint(TB[s]); return; } }
    for (int row = 0; row < 3; row++) for (int k = 0; k < 2; k++) if (pageArrow(row, k).has(g_m.x, g_m.y)) {
        static const char* what[3] = { "Palettes", "Patterns", "Shaders" };
        g_hoverHint = rowPages(row) > 1 ? fmt("%s: page %d of %d. Click (or scroll the wheel over the row) to flip %s.", what[row], g_rowPage[row] + 1, rowPages(row), k ? "forward" : "back")
                                        : std::string(what[row]) + ": more palettes are coming.";
        return;
    }
    for (int i = 0; i < PAGE_N; i++) if (fxCell(i).has(g_m.x, g_m.y)) {
        int id = fxAt(i); if (id > FX_COUNT) break;
        g_hoverHint = fxs::fxScrollId(id) ? std::string("Shader paint: ") + FX_NAMES[id] + ". Paints the picked pattern in both colors and keeps it sliding that way."
                    : id ? std::string("Shader paint: ") + FX_NAMES[id] + (fxTwoColorId(id) ? " (uses both colors)" : "") + ". Works with patterns: the shader goes where the pattern is set."
                         : "No shader: paint plain colors (and patterns).";
        return;
    }
    for (int i = 0; i < PAGE_N; i++) if (patCell(i).has(g_m.x, g_m.y)) { int p = patAt(i); if (p >= NPATTERNS) break; g_hoverHint = p ? "Pattern: paints the foreground color where the pattern is set and the background color elsewhere." : "Solid: no pattern."; return; }
    if (LY.optA.has(g_m.x, g_m.y) || LY.optB.has(g_m.x, g_m.y)) { g_hoverHint = optionsHint(g_m.x, g_m.y); if (!g_hoverHint.empty()) return; }
    if (LY.modeBox.has(g_m.x, g_m.y)) { g_hoverHint = "What you paint with. Click for plain color."; return; }
    if (LY.preview.has(g_m.x, g_m.y)) { g_hoverHint = "Preview: your colours, pattern and shader together, as they'll paint. Click for plain color."; return; }
    if (LY.fgbg.has(g_m.x, g_m.y)) { g_hoverHint = "Foreground / background colors. Click to edit, X swaps them."; return; }
    if (palCell(PAL_CLEAR).has(g_m.x, g_m.y)) { g_hoverHint = "Transparent: paints see-through (left: foreground, right: background)"; return; }
    for (int i = 0; i < 128; i++) if (palCell(i).has(g_m.x, g_m.y)) { u32 c = g_pal[i]; g_hoverHint = fmt("#%02X%02X%02X  left: foreground, right: background, double-click: edit", CR(c), CG(c), CB(c)); return; }
    static const char* lb[6] = { "New layer", "Duplicate layer", "Delete layer", "Move layer up", "Move layer down", "Merge down" };
    for (int i = 0; i < 6; i++) if (LY.layBtn[i].has(g_m.x, g_m.y)) { g_hoverHint = lb[i]; return; }
    if (LY.layList.has(g_m.x, g_m.y)) g_hoverHint = "Click a layer to paint on it. Eye: show/hide. The slider below sets the picked layer's opacity.";
    if (TS.overView) g_hoverHint = std::string(TOOL_NAMES[g_tool]) + ": " + TOOL_HINTS[g_tool];
    if (canvasHandleAt(g_m.x, g_m.y) >= 0) g_hoverHint = "Drag to resize the canvas (new space is the background colour; dragging in crops)";
}
static void setCursorForPos() {
    if (topDialog() || !TS.overView) { platSetCursor(CUR_ARROW); return; }
    if (TS.panning || TS.spaceDown) { platSetCursor(CUR_HAND); return; }
    if (g_cap == CAP_CANVASSIZE) { platSetCursor(handleCursor(g_cdrag.handle)); return; }
    if (g_cap == CAP_NONE) { int h = canvasHandleAt(g_m.x, g_m.y); if (h >= 0) { platSetCursor(handleCursor(h)); return; } }
    if (isSelTool(g_tool) && g_sel.on && selAt((int)floorf(TS.mcx), (int)floorf(TS.mcy)) > 0) { platSetCursor(CUR_MOVE); return; }
    if (isSelTool(g_tool) && (TS.selMode == 5 || (TS.selMode == 0 && selRotateZone(TS.mcx, TS.mcy)))) { platSetCursor(CUR_SIZENS); return; }   // up / down turns it
    if (g_tool == T_TEXT) { platSetCursor(CUR_IBEAM); return; }
    platSetCursor(CUR_CROSS);
}
static void scrollbarClick(bool horiz, int mx, int my) {
    IRect r = horiz ? LY.hsb : LY.vsb; float tot, vis, pos; scrollInfo(horiz, tot, vis, pos);
    int along = horiz ? mx - r.x0 : my - r.y0, len = horiz ? r.w() : r.h();
    float step = 32.f * g_scale, page = vis * 0.9f;
    float& pan = horiz ? g_panX : g_panY;
    if (along < 16) pan += step; else if (along >= len - 16) pan -= step;
    else {
        int track = len - 32; if (tot <= vis || track < 8) return;
        int th = tmax(8, (int)(track * vis / tot)), tp = (int)((track - th) * pos / (tot - vis)) + 16;
        if (along < tp) pan += page; else if (along >= tp + th) pan -= page;
        else { g_cap = horiz ? CAP_HSB : CAP_VSB; g_capGrab = (float)(along - tp); return; }
    }
    clampPan();
}
static void scrollbarDrag(bool horiz, int mx, int my) {
    IRect r = horiz ? LY.hsb : LY.vsb; float tot, vis, pos; scrollInfo(horiz, tot, vis, pos);
    int along = horiz ? mx - r.x0 : my - r.y0, len = horiz ? r.w() : r.h(), track = len - 32;
    if (tot <= vis || track < 8) return;
    int th = tmax(8, (int)(track * vis / tot)); float tp = along - 16 - g_capGrab;
    float np = tclamp(tp / tmax(1, track - th), 0.f, 1.f) * (tot - vis);
    if (horiz) g_panX = 3.f * g_scale - np; else g_panY = 3.f * g_scale - np;
    clampPan();
}
static void layerClick(int x, int y, bool dbl) {
    for (int k = 0; k < (int)g_doc.layers.size(); k++) {
        IRect r = layerRow(k); if (!r.has(x, y) || !LY.layList.has(x, y)) continue;
        int li = rowToLayer(k);
        if (layerEye(r).has(x, y)) {
            finishPending(); DocShape b = captureShape(); g_doc.layers[li]->visible = !g_doc.layers[li]->visible; pushShapeUndo(g_doc.layers[li]->visible ? "Show layer" : "Hide layer", b); return;
        }
        if (li != g_doc.active) { finishPending(); selCommit(); g_doc.active = li; }
        (void)dbl;   // no layer names any more, so no rename
        return;
    }
}
static void layerButton(int i) {
    finishPending(); selCommit();
    switch (i) { case 0: docAddLayer(); break; case 1: docDupLayer(); break; case 2: docDeleteLayer(); break; case 3: docMoveLayer(1); break; case 4: docMoveLayer(-1); break; case 5: docMergeDown(); break; }
}

static inline int toUI(int v) { return (int)floorf(v / g_scale); }   // window pixels -> UI pixels
static void appMouseMove(int x, int y) {
    g_mxP = (float)x; g_myP = (float)y; g_m.x = toUI(x); g_m.y = toUI(y);
    updateCanvasMouse();
    if (Dialog* d = topDialog()) { d->move(g_m.x, g_m.y); return; }
    switch (g_cap) {
    case CAP_PAN: g_panX = TS.panPX + (x - TS.panMX); g_panY = TS.panPY + (y - TS.panMY); clampPan(); updateCanvasMouse(); break;
    case CAP_HSB: scrollbarDrag(true, g_m.x, g_m.y); break;
    case CAP_VSB: scrollbarDrag(false, g_m.x, g_m.y); break;
    case CAP_OPACITY: activeLayer().opacity = roundf(sliderValue(LY.layOpacity, g_m.x) * 100) / 100.f; break;
    case CAP_CANVAS: toolMove(TS.mcx, TS.mcy); break;
    case CAP_UI: break;
    case CAP_OVERSPRAY: oversprayAt(g_m.x); break;
    case CAP_CANVASSIZE: canvasDragMove((float)x, (float)y); break;
    case CAP_FONTBAR: g_fbX = g_m.x - g_fbDragDX; g_fbY = g_m.y - g_fbDragDY; { IRect b = fontBar(); g_fbX = b.x0 - LY.view.x0 - 8; g_fbY = b.y0 - LY.view.y0 - 8; } break;
    default:
        if (TS.overView && (TS.polyOn)) toolMove(TS.mcx, TS.mcy);
    }
}
static void appMouseButton(int b, bool down, int x, int y, bool dbl) {
    g_mxP = (float)x; g_myP = (float)y; g_m.x = toUI(x); g_m.y = toUI(y);
    if (b < 3) g_m.down[b] = down;
    if (down && b == 0) { g_m.pressX = g_m.x; g_m.pressY = g_m.y; }
    updateCanvasMouse();
    int mx = g_m.x, my = g_m.y;
    if (g_devMode && down && g_cap == CAP_NONE) {   // Dev: the click grabs (even over a dialog); right-click stops
        g_devSwallowUp = true;
        int di = -1; for (int i = 0; i < NMENU; i++) if (g_menu[i].id == M_DEV) di = i;
        if (b != 0 || (di >= 0 && g_menu[di].r.has(mx, my) && !topDialog())) { g_devMode = false; toast("Dev mode off", 3); return; }
        devGrab(mx, my); return;
    }
    if (!down && g_devSwallowUp) { g_devSwallowUp = false; g_m.pressX = g_m.pressY = -1; return; }
    if (Dialog* d = topDialog()) {
        if (down) d->down(mx, my, b, dbl); else d->up(mx, my, b);
        g_dialogs.erase(std::remove_if(g_dialogs.begin(), g_dialogs.end(), [](const std::unique_ptr<Dialog>& p) { return p->closed; }), g_dialogs.end());
        if (!down) g_m.pressX = g_m.pressY = -1;
        return;
    }
    if (down) {
        if (g_recentOpen) {
            for (int i = 0; i < (int)g_recent.size(); i++) if (recentItem(i).has(mx, my)) { std::string p = g_recent[i]; g_recentOpen = false; confirmDiscard([p]() { openPath(p); }); return; }
            if (!g_menu[2].r.has(mx, my)) { g_recentOpen = false; return; }
        }
        if (g_cap != CAP_NONE) return;
        if (fontBarDown(mx, my, b)) { if (g_cap == CAP_NONE) g_cap = CAP_UI; updateCanvasMouse(); return; }
        if ((b == 2 || (b == 0 && TS.spaceDown)) && LY.view.has(mx, my)) { g_cap = CAP_PAN; TS.panning = true; TS.panMX = (float)x; TS.panMY = (float)y; TS.panPX = g_panX; TS.panPY = g_panY; return; }
        if (b == 0 && !TS.polyOn && !TS.curveStage) {   // a canvas handle: drag it to resize the canvas
            int h = canvasHandleAt(mx, my);
            if (h >= 0) { if (TS.textOn) commitText(); g_cdrag = CanvasDrag(); g_cdrag.handle = h; g_cdrag.sx = (float)x; g_cdrag.sy = (float)y; canvasDragMove((float)x, (float)y); g_cap = CAP_CANVASSIZE; return; }
        }
        if (LY.view.has(mx, my)) {
            if (TS.textOn && g_tool == T_TEXT && b == 0) { commitText(); }
            g_cap = CAP_CANVAS; toolDown(b, TS.mcx, TS.mcy, dbl); if (TS.btn < 0 && !TS.polyOn) g_cap = CAP_NONE; return;
        }
        if (b == 0 && LY.hsb.has(mx, my)) { scrollbarClick(true, mx, my); return; }
        if (b == 0 && LY.vsb.has(mx, my)) { scrollbarClick(false, mx, my); return; }
        if (b == 0 && mkRect(LY.layOpacity.x0 - 4, LY.layOpacity.y0, LY.layOpacity.w() + 8, LY.layOpacity.h()).has(mx, my)) {
            finishPending(); g_capShape = captureShape(); g_cap = CAP_OPACITY; activeLayer().opacity = roundf(sliderValue(LY.layOpacity, mx) * 100) / 100.f; return;
        }
        if (LY.layList.has(mx, my) && b == 0) { layerClick(mx, my, dbl); return; }
        // palette (left / right click)
        for (int i = 0; i < 128; i++) if (palCell(i).has(mx, my)) {
            if (dbl && b == 0 && i != PAL_CLEAR) { int idx = i; pushDialog(new ColorDialog(g_pal[i], "Edit Colors", [idx](u32 c) { g_pal[idx] = c; g_fg = c; saveConfig(); })); return; }
            if (b == 0) g_fg = g_pal[i]; else if (b == 1) g_bg = g_pal[i];
            return;
        }
        if (LY.fgbg.has(mx, my) && b == 0) {
            bool bgHit = mx >= LY.fgbg.x0 + 19 || my >= LY.fgbg.y0 + 20;   // outside the front (fg) square
            if (bgHit) pushDialog(new ColorDialog(g_bg, "Background Color", [](u32 c) { g_bg = c; }));
            else pushDialog(new ColorDialog(g_fg, "Foreground Color", [](u32 c) { g_fg = c; }));
            return;
        }
        if (LY.modeBox.has(mx, my) || LY.preview.has(mx, my)) { g_fx = 0; g_pattern = 0; return; }
        for (int row = 0; row < 3; row++) for (int k = 0; k < 2; k++) if (pageArrow(row, k).has(mx, my)) { flipPage(row, k ? 1 : -1); g_cap = CAP_UI; return; }
        for (int i = 0; i < PAGE_N; i++) if (patCell(i).has(mx, my)) { if (patAt(i) < NPATTERNS) g_pattern = patAt(i); return; }   // patterns and shaders are picked separately
        for (int i = 0; i < PAGE_N; i++) if (fxCell(i).has(mx, my)) {
            if (fxAt(i) <= FX_COUNT) g_fx = fxAt(i);   // picking a shader (like a colour or a dither) never changes the tool
            return;
        }
        if (b == 0) {
            { auto& TB = toolButtons(); for (int s = 0; s < (int)TB.size(); s++) if (slotCell(s).has(mx, my)) { setTool(TB[s].tool); if (TB[s].mode >= 0) g_fireMode = TB[s].mode; return; } }
            if (g_tool == T_AIRBRUSH && oversprayBar().has(mx, my)) { oversprayAt(mx); g_cap = CAP_OVERSPRAY; return; }
            if (LY.optA.has(mx, my) || LY.optB.has(mx, my)) { clickOptions(mx, my); g_cap = CAP_UI; return; }
            g_cap = CAP_UI;   // buttons fire on release
        }
        return;
    }
    // release
    int cap = g_cap; g_cap = CAP_NONE;
    if (cap == CAP_PAN) { TS.panning = false; return; }
    if (cap == CAP_CANVASSIZE) { canvasDragEnd(); g_m.pressX = g_m.pressY = -1; updateCanvasMouse(); return; }
    if (cap == CAP_FONTBAR) { g_m.pressX = g_m.pressY = -1; updateCanvasMouse(); return; }
    if (cap == CAP_CANVAS) { toolUp(b, TS.mcx, TS.mcy); if (TS.polyOn) g_cap = CAP_NONE; g_m.pressX = g_m.pressY = -1; return; }
    if (cap == CAP_OPACITY) { if (fabsf(g_capShape.refs[g_capShape.active].opacity - activeLayer().opacity) > 1e-4f) pushShapeUndo("Layer opacity", g_capShape); return; }
    if (cap == CAP_UI && b == 0) {
        if (clickedIn(LY.capClose, mx, my)) appCloseRequest();
        else if (clickedIn(LY.capMax, mx, my)) platToggleMaximize();
        else if (clickedIn(LY.capMin, mx, my)) platMinimize();
        for (int i = 0; i < NMENU; i++) if (g_menu[i].id != M_SEP && clickedIn(g_menu[i].r, mx, my) && menuEnabled(g_menu[i].id)) runMenu(g_menu[i].id);
        for (int i = 0; i < 6; i++) if (clickedIn(LY.layBtn[i], mx, my)) layerButton(i);
    }
    g_m.pressX = g_m.pressY = -1;
}
static void appWheel(float dy, float dx, int x, int y) {
    g_m.x = toUI(x); g_m.y = toUI(y);
    if (g_devMode) { if (dy) g_devR = tclamp(g_devR + (dy > 0 ? 4 : -4), 4, 200); return; }
    if (Dialog* d = topDialog()) { d->wheel(dy); return; }
    if (fontBarWheel(dy)) return;
    if (LY.layList.has(g_m.x, g_m.y)) { int tot = (int)g_doc.layers.size() * LROW, vis = LY.layList.h() - 4; g_layScroll = tclamp(g_layScroll - (int)(dy * LROW), 0, tmax(0, tot - vis)); return; }
    for (int row = 0; row < 3; row++) if (rowArea(row).has(g_m.x, g_m.y)) { if (dy) flipPage(row, dy > 0 ? -1 : 1); return; }   // the paint bar: flip pages
    if (!LY.view.has(g_m.x, g_m.y)) return;
    int mods = platMods();
    if (mods & MOD_CTRL) { if (dy) zoomStep(dy > 0 ? 1 : -1, (float)x, (float)y); return; }
    if (g_tool == T_ARROW && g_arrowCircle && dy && !(mods & (MOD_SHIFT | MOD_ALT))) {   // red arrow with the magnifier: the wheel sizes the ring
        int s = g_arrowRadius, n = (int)lroundf(s * powf(1.12f, dy)); if (n == s) n = s + (dy > 0 ? 1 : -1);
        g_arrowRadius = tclamp(n, 6, 300); if (arrowMine()) arrowRender(g_arX1, g_arY1); return;
    }
    if (g_tool == T_RAYS && dy && !(mods & (MOD_SHIFT | MOD_ALT))) { g_rayAngle = tclamp(g_rayAngle + (dy > 0 ? 5 : -5), -75, 75); return; }   // god rays: the wheel tilts them
    // the wheel changes the tool's size (up = bigger), about 12% a notch and at least 1, within the tool's own limits
    if (int* sz = toolSizePtr(g_tool)) if (dy && !(mods & (MOD_SHIFT | MOD_ALT))) {
        buildOptions();   // finds the limits
        int s = *sz, n = (int)lroundf(s * powf(1.12f, dy));
        if (n == s) n = s + (dy > 0 ? 1 : -1);
        *sz = tclamp(n, g_sizeLo, g_sizeHi); updateCanvasMouse(); return;
    }
    float step = 48.f * g_scale;
    if (mods & MOD_ALT) { g_panX += dy * step; }
    else if (mods & MOD_SHIFT || !toolSizePtr(g_tool)) { g_panY += dy * step; g_panX -= dx * step; }
    else g_panX -= dx * step;
    clampPan(); updateCanvasMouse();
}
// ---- interface scale (Ctrl +/-), from gqpaint ----
static float uiScaleWanted() { return g_uiScale > 0 ? g_uiScale : (float)tmax(1, (platDpi() + 24) / 96); }
// the biggest of the steps up to `want` that still leaves the layout its minimum 640 x 420 UI pixels
static float uiScaleFor(int w, int h, float want) {
    float best = 1.f;
    for (int i = 0; i < UI_SCALE_COUNT; i++) if (UI_SCALES[i] <= want + 1e-3f && w / UI_SCALES[i] >= 640.f && h / UI_SCALES[i] >= 420.f) best = UI_SCALES[i];
    return best;
}
static void uiScaleStep(int dir) {
    int k = 0; for (int i = 0; i < UI_SCALE_COUNT; i++) if (UI_SCALES[i] <= g_scale + 1e-3f) k = i;
    int n = tclamp(k + dir, 0, UI_SCALE_COUNT - 1);
    if (dir > 0 && uiScaleFor(g_winW, g_winH, UI_SCALES[n]) <= g_scale + 1e-3f) { toast(fmt("Interface size %d%% is as big as this window allows", (int)lroundf(g_scale * 100))); return; }
    g_uiScale = UI_SCALES[n]; saveConfig();
    toast(fmt("Interface size %d%%  (Ctrl + / Ctrl -)", (int)lroundf(uiScaleFor(g_winW, g_winH, g_uiScale) * 100)), 1.5);
}
static void appKey(int k, bool down, int mods) {
    if (k == K_SPACE && !TS.textOn && !topDialog()) { TS.spaceDown = down; return; }
    if (!down) return;
    if (k == K_ESC && g_devMode) { g_devMode = false; toast("Dev mode off", 3); return; }
    if (k == K_ESC && g_fbOpen && !topDialog()) { g_fbOpen = 0; return; }   // closes the Fonts toolbar's open list
    if (Dialog* d = topDialog()) {
        d->key(k, mods);
        g_dialogs.erase(std::remove_if(g_dialogs.begin(), g_dialogs.end(), [](const std::unique_ptr<Dialog>& p) { return p->closed; }), g_dialogs.end());
        return;
    }
    bool ctrl = (mods & MOD_CTRL) != 0, shift = (mods & MOD_SHIFT) != 0;
    if (g_recentOpen && k == K_ESC) { g_recentOpen = false; return; }
    if (TS.textOn && !ctrl) {
        if (k == K_ESC) { commitText(); return; }
        if (k == K_ENTER) { TS.text += '\n'; renderText(); return; }
        if (k == K_BACK) { if (!TS.text.empty()) { size_t s = TS.text.size(); do { s--; } while (s > 0 && (TS.text[s] & 0xC0) == 0x80); TS.text.erase(s); renderText(); } return; }
        return;   // letters arrive through appChar
    }
    if (ctrl) {
        switch (k) {
        case 'N': if (shift) { finishPending(); selCommit(); docAddLayer(); } else cmdNew(); return;
        case 'O': cmdOpen(); return;
        case 'S': finishPending(); if (shift) saveAs(nullptr); else save(nullptr); return;
        case 'Z': if (shift) cmdRedo(); else cmdUndo(); return;
        case 'Y': cmdRedo(); return;
        case 'A': selectAll(); return;
        case 'D': deselect(); return;
        case 'C': copySel(false); return;
        case 'X': copySel(true); return;
        case 'V': paste(); return;
        case 'E': finishPending(); selCommit(); docMergeDown(); return;
        case 'J': finishPending(); selCommit(); docDupLayer(); return;
        case K_PLUS: uiScaleStep(1); return;    // Ctrl +/- scale the whole interface; Ctrl+wheel still zooms the picture
        case K_MINUS: uiScaleStep(-1); return;
        case '0': zoomFit(); return;
        case '1': zoomAt(1, (LY.view.x0 + LY.view.w() / 2.f) * g_scale, (LY.view.y0 + LY.view.h() / 2.f) * g_scale); return;
        }
        return;
    }
    switch (k) {
    case K_ESC:
        if (TS.polyOn) { TS.polyOn = false; TS.poly.clear(); actCancel(); return; }
        if (TS.curveStage) { finishCurve(); return; }
        if (TS.selMode == 4) { finishPolySel(false); return; }
        if (g_dripping) { dripsFinish(); actEnd(); return; }   // the spray is already down; Esc just finishes the drips at once
        if (g_act.on) { actCancel(); TS.btn = -1; TS.gradLine = false; g_cap = CAP_NONE; return; }
        deselect(); return;
    case K_ENTER: if (TS.polyOn) finishPoly(true); else if (TS.selMode == 4) finishPolySel(true); else if (TS.curveStage) finishCurve(); return;
    case K_DEL: deleteSel(); return;
    case K_LEFT: nudge(shift ? -10 : -1, 0); return;
    case K_RIGHT: nudge(shift ? 10 : 1, 0); return;
    case K_UP: nudge(0, shift ? -10 : -1); return;
    case K_DOWN: nudge(0, shift ? 10 : 1); return;
    case K_LBRACKET: case K_RBRACKET: { int* s = toolSizePtr(g_tool); if (s) { int d = *s >= 20 ? 5 : 1; *s = tclamp(*s + (k == K_RBRACKET ? d : -d), 1, 200); } return; }
    case K_F1: runMenu(M_HELP); return;
    case 'X': std::swap(g_fg, g_bg); return;
    case 'P': setTool(T_PENCIL); return; case 'B': setTool(T_BRUSH); return; case 'E': setTool(T_ERASER); return; case 'F': setTool(T_FILL); return;
    case 'I': setTool(T_PICKER); return; case 'T': setTool(T_TEXT); return; case 'L': setTool(T_LINE); return; case 'R': setTool(T_RECT); return;
    case 'O': setTool(T_ELLIPSE); return; case 'S': setTool(T_RECTSEL); return; case 'M': if (!g_fx) g_fx = 1; setTool(T_BRUSH); return; case 'G': setTool(T_GRADIENT); return;
    case 'A': setTool(T_AIRBRUSH); return; case 'Z': setTool(T_ZOOM); return; case 'K': setTool(T_MARKER); return; case 'C': setTool(T_CURVE); return;
    }
}
static void appChar(u32 c) {
    if (Dialog* d = topDialog()) { d->chr(c); return; }
    if (TS.textOn && c >= 32) { utf8Append(TS.text, c); renderText(); }
}
static void appDropFile(const std::string& p) { confirmDiscard([p]() { openPath(p); }); }
static void appCloseRequest() { confirmDiscard([]() { g_quitNow = true; }); }
static int appHitTest(int x, int y) {
    int lx = toUI(x), ly = toUI(y);
    if (ly < 22 && !LY.capMin.has(lx, ly) && !LY.capMax.has(lx, ly) && !LY.capClose.has(lx, ly)) return 1;
    return 0;
}

// ---------------------------------------------------------------- per frame ----------------------------------------------------------------
static double g_lastFrame = 0;
static void appInit() {
    fontInit(); skInitTools(); initPalette();
    g_cfgPath = platConfigDir() + platPathSep() + "ggpaint.ini"; loadConfig();
    if (g_lastDir.empty()) g_lastDir = platHomeDir();
    docNew(800, 600, HEX(0xFFFFFF));
}
// goochie: the laser, fire and the drift car pop balloons they touch (the bomb pops them when it goes off)
static void balloonsHazards() {
    if (g_doc.balloons.empty()) return;
    if (laserMine() && g_lzPts.size() >= 4) {
        float rad = tmax(1.f, g_laserSize / 2.f);
        for (size_t k = 0; k + 3 < g_lzPts.size(); k += 2) balloonsPopSegment(g_lzPts[k], g_lzPts[k + 1], g_lzPts[k + 2], g_lzPts[k + 3], rad);
    }
    // fire and the car sweep from where they were last frame, so a fast drag can't jump over a balloon
    static float fx = 0, fy = 0, dx = 0, dy = 0; static bool fOn = false, dOn = false;
    bool f = g_tool == T_FIRE && TS.btn >= 0 && (fireMine("Torch") || fireMine("Flames") || fireMine("Lava"));
    if (f) {
        bool fl = fireMine("Flames"); float x = fl ? g_flameLX : g_fireX, y = fl ? g_flameLY : g_fireY;
        int sz = fl ? g_flameSize : fireMine("Lava") ? g_lavaSize : g_torchSize;
        balloonsPopSegment(fOn ? fx : x, fOn ? fy : y, x, y, tmax(2.f, sz / 2.f)); fx = x; fy = y;
    }
    fOn = f;
    bool d = g_tool == T_DRIFT && g_car.placed && (g_car.held || hypotf(g_car.vx, g_car.vy) > 5.f);
    if (d) {
        bool same = dOn && hypotf(g_car.x - dx, g_car.y - dy) < g_driftSize * 2.f;   // further than that: it was put down somewhere else
        balloonsPopSegment(same ? dx : g_car.x, same ? dy : g_car.y, g_car.x, g_car.y, g_driftSize * 0.45f); dx = g_car.x; dy = g_car.y;
    }
    dOn = d;
}
static void appUpdateParticles(double dt) {
    for (auto& p : g_parts) { p.x += p.vx * (float)dt; p.y += p.vy * (float)dt; p.vy += 400 * (float)dt; p.life -= (float)dt; }
    g_parts.erase(std::remove_if(g_parts.begin(), g_parts.end(), [](const Particle& p) { return p.life <= 0; }), g_parts.end());
}
static void appUpdate() {
    g_now = platTime(); double dt = tmin(0.1, g_now - g_lastFrame); g_lastFrame = g_now;
    if (g_animate) g_fxTime += dt * g_fxSpeed;
    if (g_fxTime >= 60 * FX_LOOP) g_fxTime -= 60 * FX_LOOP;   // whole loops, so the wrap is invisible
    int w, h; platWindowSize(w, h); w = tmax(w, 1); h = tmax(h, 1);
    float sc = uiScaleFor(w, h, uiScaleWanted());
    int uw = (int)ceilf(w / sc), uh = (int)ceilf(h / sc);
    if (uw != UW || uh != UH || sc != g_scale || w != g_winW || h != g_winH) { float oz = g_zoom; g_scale = sc; g_winW = w; g_winH = h; uiResize(uw, uh); doLayout(); g_zoom = oz; clampPan(); }
    aiUpdate();
    sprayFrame(dt); dripsSettle(dt); bombsUpdate(dt); drainFrame(dt); planesUpdate(dt); treeUpdate(dt); possessedFrame(dt); twirlFrame(dt); driftFrame(dt); pbFrame(dt); torchFrame(dt); lavaFrame(dt); termitesFrame(dt); balloonsHazards(); appUpdateParticles(dt);
    achTick();
    updateCanvasMouse(); updateHover(); setCursorForPos();
    static std::string lastTitle; std::string t = (g_doc.modified ? "*" : "") + docName() + " - GGPaint"; if (t != lastTitle) { platSetTitle(t); lastTitle = t; }
    drawAll();
    // uniforms
    UBOData& U = g_ubo;
    U.view[0] = originX(); U.view[1] = originY(); U.view[2] = g_zoom; U.view[3] = (float)g_fxTime;
    U.canvas[0] = (float)g_doc.w; U.canvas[1] = (float)g_doc.h; U.canvas[2] = (float)tmin((int)g_doc.layers.size(), 64); U.canvas[3] = (float)g_nsw;
    U.clip[0] = (float)LY.view.x0 * g_scale; U.clip[1] = (float)LY.view.y0 * g_scale; U.clip[2] = (float)LY.view.x1 * g_scale; U.clip[3] = (float)LY.view.y1 * g_scale;
    U.misc[0] = (float)g_scale; U.misc[1] = g_grid ? 1.f : 0.f; U.misc[2] = 8;
    int nb = tmin((int)g_doc.balls.size(), MAX_BALLS); U.misc[3] = (float)nb;
    if (nb) memcpy(U.ball, g_doc.balls.data(), (size_t)nb * sizeof(BallRow));
    if (!g_neonRecs.empty()) memcpy(U.neon, g_neonRecs.data(), g_neonRecs.size() * sizeof(NeonRec));
    for (int p = 0; p < 96 && p < NPATTERNS; p++) for (int k = 0; k < 4; k++) { const u8* P = PATTERNS[p]; int r0 = p ? P[2 * k] : 255, r1 = p ? P[2 * k + 1] : 255; U.pat[p][k] = (float)(r0 | r1 << 8); }
    for (int i = 0; i < 64; i++) { float o = 0; if (i < (int)g_doc.layers.size()) { Layer& L = *g_doc.layers[i]; o = L.visible ? L.opacity : 0; } U.layer[i][0] = o; U.layer[i][1] = (i < (int)g_doc.layers.size() && g_doc.layers[i]->grass) ? 1.f : 0.f; U.layer[i][2] = i < (int)g_doc.layers.size() && !g_doc.layers[i]->ov.empty() ? 1.f : 0.f; U.layer[i][3] = 0; }
    for (auto& l : g_doc.layers) if (l->visible && !l->ov.empty()) U.layer[0][3] = 1;   // something may be in front of the balloons
}
