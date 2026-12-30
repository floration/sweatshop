#pragma once
// CPU drawing for the custom UI (classic 3D-bevel look). Everything draws into g_ui (logical pixels);
// alpha 0 leaves a hole that shows the canvas or a live shader swatch underneath.
#include "font.h"

static std::vector<u32> g_ui;
static int UW = 0, UH = 0;
static IRect g_clip;

// colours measured from goochie's concept image (uploads/image.png)
static const u32 C_FACE = HEX(0xBBBBBB), C_LIGHT = HEX(0xFBFBFB), C_SHADOW = HEX(0x7B7B7B), C_DARK = HEX(0x000000), C_HILITE = HEX(0xDBDBDB);
static const u32 C_TITLE = HEX(0x0000BF), C_TITLE2 = HEX(0x131313), C_SELBG = HEX(0x0000BF), C_TEXT = HEX(0x000000), C_GRAYTEXT = HEX(0x808080), C_WHITE = HEX(0xFFFFFF);
static const u32 C_TOOLSH = HEX(0x808080), C_OPTSEL = HEX(0x000080);                          // tool button inner shadow, selected option (dark navy)
static const u32 C_PSH = HEX(0x7F787F), C_PLT = HEX(0xBFB8BF), C_PHI = HEX(0xFFF8FF);          // palette well bevel (shadow, light, highlight)
static const u32 C_NONE = 1;                                                                    // "skip this line" in bevel4

static void uiResize(int w, int h) { UW = w; UH = h; g_ui.assign((size_t)w * h, 0); g_clip = mkRect(0, 0, w, h); }
static void setClip(const IRect& r) { g_clip = r.clipped(UW, UH); }
static void noClip() { g_clip = mkRect(0, 0, UW, UH); }

// ---- dev editor: which drawing call put each pixel there ----
// While g_devRec is on (one redraw, when the Dev mode grabs a spot), every pixel written inside g_devArea is also
// logged against the element that drew it: the outermost DEV_EL scope (a fill, a bevel, a line of text, an icon,
// a skin bitmap...), named with the DEV_CTX widget it sits in ("toolbox / tool Brush / icon IC_BRUSH").
struct DevEl { std::string name; std::vector<std::pair<u32, u32>> px; };   // (index into g_devArea, colour)
static bool g_devRec = false; static IRect g_devArea; static int g_devDepth = 0, g_devCur = -1;
static std::vector<DevEl> g_devEls; static std::vector<std::string> g_devCtx;
static std::string devCtxName() { std::string s; for (auto& c : g_devCtx) { s += c; s += " / "; } return s; }
static int devMisc() {   // loose pixels outside any element: one "pixels" element per widget context
    std::string n = devCtxName() + "pixels";
    for (int i = (int)g_devEls.size() - 1; i >= 0 && i >= (int)g_devEls.size() - 4; i--) if (g_devEls[i].name == n) return i;
    g_devEls.push_back({ n, {} }); return (int)g_devEls.size() - 1;
}
static inline void devPx(int x, int y, u32 c) {
    if (!g_devArea.has(x, y)) return;
    int e = g_devCur < 0 ? devMisc() : g_devCur;
    g_devEls[e].px.push_back({ (u32)((y - g_devArea.y0) * g_devArea.w() + (x - g_devArea.x0)), c });
}
struct DevElScope {
    bool on = false;
    template <class F> explicit DevElScope(F name) { if (!g_devRec) return; on = true; if (g_devDepth++ == 0) { g_devEls.push_back({ devCtxName() + name(), {} }); g_devCur = (int)g_devEls.size() - 1; } }
    ~DevElScope() { if (on && --g_devDepth == 0) g_devCur = -1; }
};
struct DevCtxScope {
    bool on = false;
    template <class F> explicit DevCtxScope(F name) { if (!g_devRec) return; on = true; g_devCtx.push_back(name()); }
    ~DevCtxScope() { if (on) g_devCtx.pop_back(); }
};
#define DEV_CAT2(a, b) a##b
#define DEV_CAT(a, b) DEV_CAT2(a, b)
#define DEV_EL(nameExpr) DevElScope DEV_CAT(devEl_, __LINE__)([&]() { return std::string(nameExpr); })
#define DEV_CTX(nameExpr) DevCtxScope DEV_CAT(devCtx_, __LINE__)([&]() { return std::string(nameExpr); })
static std::string devHex(u32 c) { return fmt("#%02X%02X%02X", CR(c), CG(c), CB(c)); }

static inline void pset(int x, int y, u32 c) { if (g_clip.has(x, y)) { g_ui[(size_t)y * UW + x] = c; if (g_devRec) devPx(x, y, c); } }
static inline void pblend(int x, int y, u32 c, int a) {
    if (!g_clip.has(x, y)) return; u32& d = g_ui[(size_t)y * UW + x];
    d = RGBA((CR(c) * a + CR(d) * (255 - a)) / 255, (CG(c) * a + CG(d) * (255 - a)) / 255, (CB(c) * a + CB(d) * (255 - a)) / 255, tmax(CA(d), a));
    if (g_devRec) devPx(x, y, withA(c, a));
}
static void fillRect(int x, int y, int w, int h, u32 c) {
    IRect r = mkRect(x, y, w, h); IRect k; k.x0 = tmax(r.x0, g_clip.x0); k.y0 = tmax(r.y0, g_clip.y0); k.x1 = tmin(r.x1, g_clip.x1); k.y1 = tmin(r.y1, g_clip.y1);
    if (k.empty()) return;
    for (int yy = k.y0; yy < k.y1; yy++) { u32* p = &g_ui[(size_t)yy * UW + k.x0]; for (int xx = 0; xx < k.w(); xx++) p[xx] = c; }
    if (g_devRec) {
        DEV_EL(c ? "fill " + devHex(c) : std::string("see-through hole"));
        IRect q; q.x0 = tmax(k.x0, g_devArea.x0); q.y0 = tmax(k.y0, g_devArea.y0); q.x1 = tmin(k.x1, g_devArea.x1); q.y1 = tmin(k.y1, g_devArea.y1);
        if (!q.empty()) for (int yy = q.y0; yy < q.y1; yy++) for (int xx = q.x0; xx < q.x1; xx++) devPx(xx, yy, c);
    }
}
static void hline(int x, int y, int w, u32 c) { fillRect(x, y, w, 1, c); }
static void vline(int x, int y, int h, u32 c) { fillRect(x, y, 1, h, c); }
static void rectOutline(int x, int y, int w, int h, u32 c) { hline(x, y, w, c); hline(x, y + h - 1, w, c); vline(x, y, h, c); vline(x + w - 1, y, h, c); }
// Bevels, exactly as the concept draws them: top/left lines first, then bottom/right lines over the corners.
// Outer ring (to, bo) and inner ring (ti, bi); C_NONE skips a line.
static void bevel4(int x, int y, int w, int h, u32 to, u32 ti, u32 bi, u32 bo) {
    DEV_EL(fmt("bevel %dx%d", w, h));
    if (to != C_NONE) { hline(x, y, w, to); vline(x, y, h, to); }
    if (ti != C_NONE) { hline(x + 1, y + 1, w - 2, ti); vline(x + 1, y + 1, h - 2, ti); }
    if (bi != C_NONE) { hline(x + 1, y + h - 2, w - 2, bi); vline(x + w - 2, y + 1, h - 2, bi); }
    if (bo != C_NONE) { hline(x, y + h - 1, w, bo); vline(x + w - 1, y, h, bo); }
}
static void bevelRaised(int x, int y, int w, int h) { DEV_EL(fmt("bevelRaised %dx%d", w, h)); bevel4(x, y, w, h, C_LIGHT, C_HILITE, C_SHADOW, C_DARK); }    // caption / push buttons
static void bevelPressed(int x, int y, int w, int h) { DEV_EL(fmt("bevelPressed %dx%d", w, h)); bevel4(x, y, w, h, C_DARK, C_SHADOW, C_HILITE, C_LIGHT); }
static void bevelScroll(int x, int y, int w, int h) { DEV_EL(fmt("bevelScroll %dx%d", w, h)); bevel4(x, y, w, h, C_HILITE, C_LIGHT, C_SHADOW, C_DARK); }    // scrollbar buttons + thumbs
static void bevelSunken(int x, int y, int w, int h) { DEV_EL(fmt("bevelSunken %dx%d", w, h)); bevel4(x, y, w, h, C_SHADOW, C_DARK, C_HILITE, C_LIGHT); }    // canvas frame, fields
static void bevelTool(int x, int y, int w, int h) { DEV_EL(fmt("bevelTool %dx%d", w, h)); bevel4(x, y, w, h, C_WHITE, C_NONE, C_TOOLSH, C_DARK); }        // toolbox buttons
static void bevelToolDown(int x, int y, int w, int h) { DEV_EL(fmt("bevelToolDown %dx%d", w, h)); bevel4(x, y, w, h, C_DARK, C_TOOLSH, C_NONE, C_WHITE); }
static void bevelWell(int x, int y, int w, int h) { DEV_EL(fmt("bevelWell %dx%d", w, h)); bevel4(x, y, w, h, C_PSH, C_DARK, C_PLT, C_PHI); }               // palette / pattern / shader wells
static void bevelThin(int x, int y, int w, int h, bool sunken) { DEV_EL(fmt("bevelThin %dx%d", w, h)); bevel4(x, y, w, h, sunken ? C_SHADOW : C_LIGHT, C_NONE, C_NONE, sunken ? C_LIGHT : C_SHADOW); }
// the options boxes: thin sunken without the two odd corner pixels
static void bevelOptBox(int x, int y, int w, int h) {
    DEV_EL(fmt("bevelOptBox %dx%d", w, h));
    hline(x, y, w - 1, C_SHADOW); vline(x, y, h - 1, C_SHADOW);
    hline(x + 1, y + h - 1, w - 1, C_LIGHT); vline(x + w - 1, y + 1, h - 1, C_LIGHT);
}
static void etchedH(int x, int y, int w) { DEV_EL(fmt("etched line %d wide", w)); hline(x, y, w, C_SHADOW); hline(x, y + 1, w, C_LIGHT); }
static std::string devAssetName(const void* p);   // the name of a skin bitmap or icon (registered in app.h)
static void blitKeyed(int x, int y, const u32* px, int w, int h) { DEV_EL("skin " + devAssetName(px) + fmt(" %dx%d", w, h)); for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) if (px[r * w + c]) pset(x + c, y + r, px[r * w + c]); }
static void dottedRect(int x, int y, int w, int h, u32 c) {
    DEV_EL("dotted rect " + devHex(c));
    for (int i = 0; i < w; i += 2) { pset(x + i, y, c); pset(x + i, y + h - 1, c); }
    for (int i = 0; i < h; i += 2) { pset(x, y + i, c); pset(x + w - 1, y + i, c); }
}
static void lineUI(int x0, int y0, int x1, int y1, u32 c) {
    DEV_EL("line " + devHex(c));
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) { pset(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
}
// the AI connector asks what's on screen: while g_uiRec is set, texts, buttons, checkboxes and text boxes note themselves down
struct UiRec { IRect r; std::string label; char kind; bool on; };   // t text, b button, c checkbox, f text box
static std::vector<UiRec>* g_uiRec = 0;
static void uiRec(const IRect& r, const std::string& s, char kind, bool on = false) { if (g_uiRec) { UiRec e; e.r = r; e.label = s; e.kind = kind; e.on = on; g_uiRec->push_back(e); } }
// text: y is the top of the capitals
static int drawText(int x, int y, const std::string& s, u32 c, int scale = 1) {
    if (g_uiRec) uiRec(mkRect(x, y, textWidth(s) * scale, CAP_H), s, 't');
    DEV_EL("text \"" + s.substr(0, 40) + "\" " + devHex(c));
    int cx = x, cy = y - FONT_CAPTOP * scale; size_t i = 0;
    while (i < s.size()) {
        u32 ch = utf8Next(s, i);
        if (ch == '\n') { cx = x; cy += FONT_LINE * scale; continue; }
        const Glyph& G = glyphOf(ch);
        for (int r = 0; r < FONT_H; r++) for (int k = 0; k < G.w; k++) if (G.px[(size_t)r * G.w + k]) {
            if (scale == 1) pset(cx + k, cy + r, c); else fillRect(cx + k * scale, cy + r * scale, scale, scale, c);
        }
        cx += G.adv * scale;
    }
    return cx;
}
static void drawTextCentered(int x, int y, int w, int h, const std::string& s, u32 c) { drawText(x + (w - textWidth(s)) / 2, y + (h - CAP_H) / 2, s, c); }
static void drawTextEmbossed(int x, int y, const std::string& s) { drawText(x + 1, y + 1, s, C_LIGHT); drawText(x, y, s, C_SHADOW); }
static std::string fitText(const std::string& s, int w) {
    if (textWidth(s) <= w) return s;
    std::string t = s; while (!t.empty() && textWidth(t + "...") > w) t.pop_back();
    return t + "...";
}

// ---------------------------------------------------------------- icons ----------------------------------------------------------------
// 16x16 pixel art. 'd' = black on every other pixel (dotted selection outlines).
static u32 iconColor(char ch) {
    switch (ch) {
    case 'k': return HEX(0x000000); case 'w': return HEX(0xFFFFFF); case 'G': return HEX(0xC0C0C0); case 'g': return HEX(0x808080);
    case 'r': return HEX(0xFF0000); case 'R': return HEX(0x800000); case 'y': return HEX(0xFFFF00); case 'Y': return HEX(0x808000);
    case 'b': return HEX(0x0000FF); case 'n': return HEX(0x000080); case 'c': return HEX(0x00FFFF); case 'C': return HEX(0x008080);
    case 'e': return HEX(0x00C000); case 'E': return HEX(0x008000); case 'o': return HEX(0xFF8000); case 'p': return HEX(0xFF80C0);
    case 'm': return HEX(0xC000C0); case 'B': return HEX(0x804000); case 's': return HEX(0xFFC080);
    }
    return 0;
}
typedef const char* Icon[16];
static void drawIcon(int x, int y, const char* const* ic, bool disabled = false) {
    DEV_EL("icon " + devAssetName(ic) + (disabled ? " (greyed)" : ""));
    for (int r = 0; r < 16; r++) {
        const char* row = ic[r]; if (!row) break;
        for (int k = 0; k < 16 && row[k]; k++) {
            char ch = row[k]; if (ch == '.') continue;
            if (ch == 'd') { if ((k + r) & 1) continue; ch = 'k'; }
            u32 c = iconColor(ch); if (!c) continue;
            if (disabled) { pset(x + k + 1, y + r + 1, C_LIGHT); pset(x + k, y + r, C_SHADOW); } else pset(x + k, y + r, c);
        }
    }
}

static Icon IC_FREESEL = { "................", "......dd........", ".....d..d.......", "....d....d......", "...d......ddd...", "..d..........d..", "..d..........d..", "...d........d...",
                           "....d.......d...", "...d.........d..", "..d....dd....d..", "..d...d..d...d..", "...ddd....ddd...", "................", "................", "................" };
static Icon IC_RECTSEL = { "................", "................", "..dddddddddddd..", "..d..........d..", "..d..........d..", "..d..........d..", "..d..........d..", "..d..........d..",
                           "..d..........d..", "..d..........d..", "..d..........d..", "..d..........d..", "..dddddddddddd..", "................", "................", "................" };
static Icon IC_ELLSEL = { "................", "................", ".....dddddd.....", "...dd......dd...", "..d..........d..", "..d..........d..", ".d............d.", ".d............d.",
                          ".d............d.", ".d............d.", "..d..........d..", "..d..........d..", "...dd......dd...", ".....dddddd.....", "................", "................" };
static Icon IC_POLYSEL = { "................", "................", "....ddddddd.....", "...d.......d....", "..d.........d...", ".d...........d..", ".d............d.", "..d...........d.",
                           "...d.........d..", "....d.......d...", ".....d.....d....", "......ddddd.....", "........d.......", ".......d........", "........d.......", "................" };
static Icon IC_ERASER = { "................", "................", "................", "........kkkkkk..", ".......krrrrrrk.", "......krrrrrrkk.", ".....krrrrrrkwk.", "....kwwwwwwkwk..",
                          "...kwwwwwwkwk...", "..kwwwwwwkwk....", "..kkkkkkkkk.....", "................", "................", "................", "................", "................" };
static Icon IC_FILL = { "................", "......kk........", ".....k..k.......", ".....k.kwk......", "....k.kwwwk.....", "...kkkwwwwwk....", "..kbbkwwwwwwk...", ".kbbbbkwwwwwwk..",
                        ".kbbbbbkwwwwk...", ".kbb.bbbkwwk....", ".kbb..bbbkk.....", ".kb....bk.......", "..b.............", "..b.............", "................", "................" };
static Icon IC_GRADIENT = { "................", ".kkkkkkkkkkkkkk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.",
                            ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".knnnbbbbcccwwk.", ".kkkkkkkkkkkkkk.", "................", "................" };
static Icon IC_PICKER = { "................", "...........kk...", "..........kkkk..", ".........kkkkk..", "......k.kkkkk...", ".......kkkkk....", "......kwkkk.....", ".....kwwwk.k....",
                          "....kwwwk.......", "...kwwwk........", "..kwwwk.........", ".kcwwk..........", ".kcck...........", "..kk............", "................", "................" };
static Icon IC_ZOOM = { "................", "....kkkk........", "..kk....kk......", "..k..ww..k......", ".k..w.....k.....", ".k.w......k.....", ".k........k.....", ".k........k.....",
                        "..k......k......", "..kk....kk......", "....kkkkkkk.....", "..........kkk...", "...........kkk..", "............kkk.", ".............kk.", "................" };
static Icon IC_AIRBRUSH = { "................", ".....b..........", "...b...b........", "..b..b....kk....", "....b..b.kkk....", "..b...b..kgk....", ".....b..kkkkk...", "........kgggk...",
                            "........kgwgk...", "........kgwgk...", "........kgggk...", "........kgggk...", "........kgggk...", "........kkkkk...", "................", "................" };
static Icon IC_PENCIL = { "................", "...........kkk..", "..........krrrk.", ".........kyrrk..", "........kyyyk...", ".......kyyyk....", "......kyyyk.....", ".....kyyyk......",
                          "....kyyyk.......", "...ksyyk........", "..ksssk.........", "..kssk..........", ".kkkk...........", ".kk.............", "................", "................" };
static Icon IC_BRUSH = { "................", "...........kk...", "..........kBBk..", ".........kBBk...", "........kBBk....", ".......kBBk.....", "......kggk......", ".....kgggk......",
                         "....kkkkk.......", "...kkkkk........", "...kkkk.........", "..kkkk..........", "..kkk...........", ".kk.............", "................", "................" };
static Icon IC_CALLIG = { "................", "..........kk....", ".........kbbk...", "........kbbbk...", ".......kbbbk....", "......kbbbk.....", ".....kggk.......", "....kwwgk.......",
                          "...kwwkgk.......", "...kwkwk........", "..kwwwk.........", "..kkkk..........", ".k..............", "................", "bbbbbbbbb.......", "................" };
static Icon IC_STAMP = { "................", "......kkkk......", ".....kyyyyk.....", ".....kyyyyk.....", "......kyyk......", "......kyyk......", "......kyyk......", "...kkkkkkkkkk...",
                         "..kyyyyyyyyyyk..", "..kYYYYYYYYYYk..", "..kkkkkkkkkkkk..", "...kbbbbbbbbk...", "...kkkkkkkkkk...", "................", "................", "................" };
static Icon IC_SHADER = { "................", "..........kk....", ".........kBBk...", "........kBBk....", ".......kBBk.....", "......kggk......", ".....kgggk......", "....kkkkk.......",
                          "...krrrk........", "..kooyk.........", "..kyeek.........", ".kebbk..........", ".kbmk...........", "..kk............", "................", "................" };
static Icon IC_TEXT = { "................", "................", ".......kk.......", ".......kk.......", "......kkkk......", "......k.kk......", ".....kk..kk.....", ".....k...kk.....",
                        "....kkkkkkkk....", "....k.....kk....", "...kk......kk...", "...k.......kk...", "..kkkk...kkkkk..", "................", "................", "................" };
static Icon IC_LINE = { "................", "................", "................", "..k.............", "...kk...........", ".....kk.........", ".......kk.......", ".........kk.....",
                        "...........kk...", ".............k..", "................", "................", "................", "................", "................", "................" };
static Icon IC_CURVE = { "................", "................", "..........kk....", ".........k..k...", "........k.......", "........k.......", ".......k........", "......k.........",
                         ".....k..........", ".....k..........", "..k.k...........", "...k............", "................", "................", "................", "................" };
static Icon IC_POLYGON = { "................", "................", "......k.........", ".....k.k........", "....k...k.......", "...k.....kkkk...", "..k.........k...", "..k........k....",
                           "..k.......k.....", "..k......k......", "..k......k......", "..kkkkkkkk......", "................", "................", "................", "................" };
static Icon IC_RECT = { "................", "................", "..kkkkkkkkkkkk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..",
                        "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kkkkkkkkkkkk..", "................", "................", "................" };
static Icon IC_ELLIPSE = { "................", ".....kkkkkk.....", "...kkwwwwwwkk...", "..kwwwwwwwwwwk..", ".kwwwwwwwwwwwwk.", ".kwwwwwwwwwwwwk.", "kwwwwwwwwwwwwwwk", "kwwwwwwwwwwwwwwk",
                           "kwwwwwwwwwwwwwwk", "kwwwwwwwwwwwwwwk", ".kwwwwwwwwwwwwk.", ".kwwwwwwwwwwwwk.", "..kwwwwwwwwwwk..", "...kkwwwwwwkk...", ".....kkkkkk.....", "................" };
static Icon IC_RRECT = { "................", "................", "....kkkkkkkk....", "...kwwwwwwwwk...", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..",
                         "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "..kwwwwwwwwwwk..", "...kwwwwwwwwk...", "....kkkkkkkk....", "................", "................", "................" };
static Icon IC_BUBBLE = { "................", "................", "...kkkkkkkkkk...", "..kwwwwwwwwwwk..", ".kwwwwwwwwwwwwk.", ".kwwwwwwwwwwwwk.", ".kwwwwwwwwwwwwk.", "..kwwwwwwwwwwk..",
                          "...kkwkkkkkkk...", "....kwk.........", "....kk..........", "....k...........", "................", "................", "................", "................" };
static Icon IC_BOMB = { "................", "..........y.....", ".........y.o....", "........k.......", ".......k........", "....kkkkkk......", "...kkkkkkkk.....", "..kkwkkkkkkk....",
                        "..kwkkkkkkkk....", "..kkkkkkkkkk....", "..kkkkkkkkkk....", "..kkkkkkkkkk....", "...kkkkkkkk.....", "....kkkkkk......", "................", "................" };
// pixel sort: rainbow bars sorted shortest to tallest
static Icon IC_PIXSORT = { "................", "................", "............rr..", "............rr..", "..........oorr..", "..........oorr..", "........yyoorr..", "........yyoorr..",
                           "......eeyyoorr..", "......eeyyoorr..", "....cceeyyoorr..", "....cceeyyoorr..", "..bbcceeyyoorr..", "..bbcceeyyoorr..", "..bbcceeyyoorr..", "................" };
// pixel drain: a band of paint running down in drips of different lengths
static Icon IC_DRAIN = { "................", "................", "..mmmmmmmmmmmm..", "..mmmmmmmmmmmm..", "..mmmmmmmmmmmm..", "...m..mm..m.m...", "...m..mm..m.m...", "...m..mm..m.m...",
                         "...m..mm..m.....", "...m..mm..m.....", "...m...m..m.....", "...m...m..m.....", "...m...m........", ".......m........", ".......m........", "................" };
// airplane: seen from above, flying right
// a bottle rocket, nose to the right: red tube with a white band, yellow cone, a stick under it, sparks out the back
static Icon IC_PLANE = { "................", "................", "................", "................", "................", "....kkkkkkkkkk..", ".y..krrwrrrryyk.", "..oykrrwrrrryyyk",
                         "..oykrrwrrrryyyk", ".y..krrwrrrryyk.", "....kkkkkkkkkk..", "BBBBBBBBB.......", "................", "................", "................", "................" };
// grass: a tuft of blades leaning in the wind
static Icon IC_GRASS = { "................", "............e...", "..e.........e...", "..e....e...e....", "...e...e...e..e.", "...e...e..ee..e.", "...e..ee..e..e..", "..ee..e...e..e..",
                         "..E...E..EE.Ee..", ".EE..EE..E..E...", ".E...E..EE.EE...", ".E..EE..E..E....", "EE..E..EE.EE....", "E..EE.EE..E.....", "EEEEEEEEEEEEEEEE", "................" };
// bouncy ball: a red ball over a squashed one on the ground, with motion lines
static Icon IC_BALL = { "......kkkk......", "....kkrrrrkk....", "...krrwwrrrrk...", "...krwwrrrrrk...", "...krrrrrrrRk...", "...krrrrrrRRk...", "....kkRRRRkk....", "......kkkk......",
                        "..g..........g..", "...g...kk...g...", "......k..k......", "..kkkkrrrrkkkk..", ".krrwwrrrrrrRRk.", ".kRRRRRRRRRRRRk.", "..kkkkkkkkkkkk..", "GGGGGGGGGGGGGGGG" };
// tree: a round green crown on a forked brown trunk, roots in the ground
static Icon IC_TREE = { ".....EEEEE......", "...EEeeeeeEE....", "..EeeeEeeeeeE...", ".EeeeeeeeEeeeE..", ".EeEeeeeeeeeeeE.", ".EeeeeeEeeeeEeE.", ".EEeeBeeeeBeeEE.", "..EEEeBeeBeEEE..",
                        "....EEBBBBEE....", "......BBB.......", "......BBB.......", "......BBB.......", "......BBBB......", ".....BBBBBB.....", "GGGGBGGGGGBGGGGG", "...B.......B...." };
// possessed marker: a marker with little horns and glowing red eyes, scribbling on its own
static Icon IC_POSSESSED = { "..k......k......", "..kk....kk......", "...kkkkkk.......", "...kwwwwk.......", "...krwwrk.......", "...kwwwwk.......", "...kmmmmk.......", "...kmmmmk.......",
                             "...kmmmmk.......", "...kmmmmk.......", "....kmmk........", ".....kk...m.m...", "......m.m.m.m.m.", ".......m...m.m.m", "..........m...m.", "................" };
static Icon IC_DRIFT = { "......kkkk......", ".....krrrrk.....", "....krrrrrrk....", "..kkkrccccrkkk..", "..kkkcccccckkk..", "..kkkrrrrrrkkk..", "....krrrrrrk....", "....krrwwrrk....",
                         "....krrrrrrk....", "..kkkrccccrkkk..", "..kkkrrrrrrkkk..", "..kkkrrrrrrkkk..", "....kkrrrrkk....", "...g..kkkk..g...", "..g..........g..", ".g............g." };
static Icon IC_PAINTBALL = { "............m..m", "....kkk.....mmm.", "...kbbbk...mmmmm", "...kbbbk....mmm.", "....kbk.....m..m", ".kkkkkkkkkkk....", "kggggggggggggk..", "kggggggggggkkk..",
                             ".kkkkggkkkk.....", "....kggk........", "...kggk.k.......", "...kggkk........", "..kggk..........", "..kggk..........", "..kkk...........", "................" };
// a laser pointer in the bottom left, its red beam bouncing off the right edge
static Icon IC_LASER = { "..........r.....", "...........r....", "............r...", ".............r..", "..............r.", "..............r.", ".............r..", "............r...",
                         "...........r....", "....kk....r.....", "...kGGk..r......", "..kGGGgkr.......", ".kGGGgkp........", "kGGGgk..........", "kGgk............", ".kk............." };
// god rays: a bright edge along the top, beams of light slanting down and fading out
static Icon IC_RAYS = { "yyyyyyyyyyyyyyyy", ".ywy..ywwy..ywy.", ".ywy..ywwy..ywy.", "..ywy..ywwy..ywy", "..ywy..ywwy..ywy", "...ywy..ywwy..yw", "...ywy..ywwy..yw", "....ywy..ywwy..y",
                        "....y.y..y.wy..y", ".....y.y..y.y...", ".....y....y..y..", "......y....y....", "..........y.....", "................", "................", "................" };
// heartbeat wire: a chrome heartbeat trace with two barbs on its baseline
static Icon IC_WIRE = { "......k.........", ".....kwk........", ".....gwg........", ".....g.g........", ".....g.g........", "....gk.gk.......", "....g..g........", "....g...g.......",
                        ".k.kg...g..k.k..", "kgwgk...g.kgwgkk", ".k.k....gkgk.k..", "........gg......", "........k.......", "................", "................", "................" };
// the red arrow (the concept's sprite is what the toolbox shows; this is for anywhere else)
static Icon IC_ARROW = { "................", "................", "...........kkkk.", "..........krrrk.", "...........krrk.", "..........krrrk.", ".........krrkrk.", "........krrk.k..",
                         ".......krrk.....", "......krrk......", ".....krrk.......", "....krrk........", "....krk.........", "....kk..........", "................", "................" };
// lightning: a jagged yellow bolt with a fork
static Icon IC_BOLT = { "........kk......", ".......kyk......", "......kyk.......", ".....kyyk.......", "....kyyk........", "...kyyyykkkk....", "..kyyyyyyyyk....", "..kkkkkyyyk.....",
                        "......kyyk.kk...", ".....kyyk.kyk...", ".....kyk.kyk....", "....kyykkyk.....", "....kyk.kk......", "...kyk..........", "...kk...........", "................" };
// googly eyes: two of them side by side, pupils looking different ways
static Icon IC_EYES = { "................", "................", "................", "................", "..kkkk....kkkk..", ".kwwwwk..kwwwwk.", "kwwwwwwkkwwwwwwk", "kwwwwwwkkwwwwwwk",
                        "kwkkwwwkkwwwkkwk", "kkkkwwwkkwwwkkkk", ".kkkwwk..kwwkkk.", "..kkkk....kkkk..", "................", "................", "................", "................" };
static Icon IC_FIRE = { "......r.........", "......rr........", ".....rror.......", ".....roor...r...", "....roooor..rr..", "...rooyyor.rorr.", "...royyyyorroor.", "..rroyyyyyooyor.",
                        "..royywwyyyyyor.", "..roywwwwyyyyor.", "..roywwwwwyyyor.", "...roywwwwyyor..", "....rooyyyyoor..", ".....rrooooorr..", "......rrrrrr....", "................" };
// blowtorch: a red tank and grey nozzle, its blue jet ending in a yellow-hot tip (from gqpaint)
static Icon IC_TORCH = { "................", "...........o....", "..........oyo...", ".........oywo...", "........byyo....", ".......bcbo.....", "......bcb.......", ".....kGGk.......",
                         "....kGGGgk......", "...kGGGgk.......", "..kRRRgk........", ".kRRRRk.........", ".kRRRk..........", "..kRk...........", "...k............", "................" };
// lava: a glowing blob running down in drips over a crusted pool (from gqpaint)
static Icon IC_LAVA = { "................", "..kkkkkkkkkkkk..", ".krrooyyyoorrrk.", ".kroyyyyyyyorrk.", ".kRroooyyoorrRk.", "..kRrrookorrRk..", "...kRrk..kRrk...", "...kRrk...krk...",
                        "....kRk...krk...", "....kRk....k....", "....krk.........", ".....k..........", "................", "..kkkkkkkkkkkk..", ".kRRrrooorrRRRk.", "..kkkkkkkkkkkk.." };
static Icon IC_MARKER = { "................", "............kk..", "...........kggk.", "..........kggk..", ".........krrk...", "........krrrk...", ".......krrrk....", "......krrrk.....",
                          ".....krrrk......", "....krrrk.......", "...kwrrk........", "..krrrk.........", "..krrk..........", "..rrk...........", "................", "................" };
// neon sign: a heart bent out of one pink tube with a white-hot middle
static Icon IC_NEON = { "................", "..mmmm....mmmm..", ".mwwwwm..mwwwwm.", "mwmmmmwmmwmmmmwm", "mwm..mmwwmm..mwm", "mwm...mmmm...mwm", "mwm..........mwm", "mwwm........mwwm",
                        ".mwwm......mwwm.", "..mwwm....mwwm..", "...mwwm..mwwm...", "....mwwmmwwm....", ".....mwwwwm.....", "......mwwm......", ".......mm.......", "................" };
// termites: a plank of wood with tunnels chewed through it, and a pale termite on it
static Icon IC_BALLOON = { "....kkkkk.......", "...krrrrrk......", "..krwwrrrrk.....", "..krwrrrrrk.....", "..krrrrrrRk.....", "..krrrrrrRk.....", "..krrrrrRRk.....", "...krrrRRk......",
                           "....krRRk.......", ".....kRk........", "......k.........", ".......k........", "......k.........", ".....k..........", "......k.........", ".......k........" };
static Icon IC_TERMITES ={ "................", "BBBBBBBBBBBBBBBB", "BBoB..BBBoBBBBBB", "BB..BB.BBBBoB..B", "BB.BBBB..BB..BBB", "BoBBBBBBB..BBBBB", "BBBBoBBBBBBBBoBB", "B..BBBBBBBk.kBBB",
                            "BB...BBBBBBkRkBB", "BBBB..BBBkswsBBB", "BBoBB..BBkswsBBB", "BBBBBB..Bkswsk.B", "BBBBBBB....wwk.B", "BBBBBBBBBBkkkBBB", "BBBBBBBBBBBBBBBB", "................" };
static Icon IC_REPLACE = { "................", ".kkkkkkkkkkkkkk.", ".kbbbbbbbbbbbbk.", ".kbkkkkkkkkkkbk.", ".kbkcccccccckbk.", ".kbkckkkkkkckbk.", ".kbkckbbbbkckbk.", ".kbkckbbbbkckbk.",
                           ".kbkckbbbbkckbk.", ".kbkckbbbbkckbk.", ".kbkckkkkkkckbk.", ".kbkcccccccckbk.", ".kbkkkkkkkkkkbk.", ".kbbbbbbbbbbbbk.", ".kkkkkkkkkkkkkk.", "................" };
static Icon IC_EYE = { "................", "................", "................", "................", ".....kkkkkk.....", "...kk......kk...", "..k....kk....k..", ".k....kkkk....k.",
                       "..k....kk....k..", "...kk......kk...", ".....kkkkkk.....", "................", "................", "................", "................", "................" };
static Icon IC_UP = { "................", "................", "................", "................", ".......k........", "......kkk.......", ".....kkkkk......", "....kkkkkkk.....",
                      "...kkkkkkkkk....", "................", "................", "................", "................", "................", "................", "................" };
static Icon IC_DOWN = { "................", "................", "................", "................", "................", "...kkkkkkkkk....", "....kkkkkkk.....", ".....kkkkk......",
                        "......kkk.......", ".......k........", "................", "................", "................", "................", "................", "................" };
static Icon IC_PLUS = { "................", "................", "................", "................", ".......kk.......", ".......kk.......", ".......kk.......", "....kkkkkkkk....",
                        "....kkkkkkkk....", ".......kk.......", ".......kk.......", ".......kk.......", "................", "................", "................", "................" };
static Icon IC_MINUS = { "................", "................", "................", "................", "................", "................", "................", "....kkkkkkkk....",
                         "....kkkkkkkk....", "................", "................", "................", "................", "................", "................", "................" };
static Icon IC_DUP = { "................", "................", "..kkkkkkk.......", "..kwwwwwk.......", "..kwwwwwk.......", "..kwwkkkkkkk....", "..kwwkwwwwwk....", "..kkkkwwwwwk....",
                       ".....kwwwwwk....", ".....kwwwwwk....", ".....kkkkkkk....", "................", "................", "................", "................", "................" };
static Icon IC_TRASH = { "................", "................", "......kkkk......", "...kkkkkkkkkk...", "....kwwwwwwk....", "....kwkwkwkk....", "....kwkwkwkk....", "....kwkwkwkk....",
                         "....kwkwkwkk....", "....kwkwkwkk....", "....kwwwwwwk....", ".....kkkkkk.....", "................", "................", "................", "................" };
static Icon IC_MERGE = { "................", "................", ".......k........", ".......k........", ".......k........", ".....k.k.k......", "......kkk.......", ".......k........",
                         "...kkkkkkkkk....", "...kwwwwwwwk....", "...kkkkkkkkk....", "................", "................", "................", "................", "................" };

// window caption buttons (drawn in black on a face-coloured button)
// (x, y) = the button's top-left; glyphs are the concept's, cut into skin.inc (12 x 10 starting at +2,+2)
static void drawCaptionGlyph(int x, int y, int kind, bool maxed) {
    const u32* g = kind == 0 ? SK_CAP_MIN : kind == 2 ? SK_CAP_CLOSE : maxed ? SK_CAP_RESTORE : nullptr;
    DEV_EL(g ? "skin " + devAssetName(g) : std::string("caption glyph maximize (drawn)"));
    if (g) { for (int r = 0; r < 10; r++) for (int c = 0; c < 12; c++) if (g[r * 12 + c]) pset(x + 2 + c, y + 2 + r, C_DARK); return; }
    rectOutline(x + 3, y + 2, 9, 9, C_DARK); hline(x + 3, y + 3, 9, C_DARK);   // maximize, drawn to match the restore glyph
}
static void drawAppIcon(int x, int y) { blitKeyed(x, y, SK_APPICON, 18, 18); }   // the concept's icon, 18 x 18 from the frame corner
// title bar colours: the concept's blue fading (dithered) into near-black, stretched to width
static void drawTitleFill(const IRect& t) {
    const int N = (int)(sizeof SK_TITLE / sizeof SK_TITLE[0]);
    DEV_EL("skin SK_TITLE (title bar gradient, stretched)");
    for (int x = t.x0; x < t.x1; x++) {
        int i = tclamp((int)((long long)(x - t.x0) * N / tmax(1, t.w())), 0, N - 1);
#ifdef SKIN_TITLEIMG
        if (t.h() == 18) { for (int y = 0; y < 18; y++) pset(x, t.y0 + y, SK_TITLEIMG[y * N + i]); continue; }
#endif
        vline(x, t.y0, t.h(), SK_TITLE[i]);
    }
}
