#pragma once
// CPU drawing for the custom UI (classic 3D-bevel look). Everything draws into g_ui (logical pixels);
// alpha 0 leaves a hole that shows the canvas or a live shader swatch underneath.
#include "font.h"

static std::vector<u32> g_ui;
static int UW = 0, UH = 0;
static IRect g_clip;

static const u32 C_FACE = HEX(0xC0C0C0), C_LIGHT = HEX(0xFFFFFF), C_SHADOW = HEX(0x808080), C_DARK = HEX(0x000000), C_HILITE = HEX(0xDFDFDF);
static const u32 C_TITLE = HEX(0x000080), C_TITLE2 = HEX(0x1084D0), C_SELBG = HEX(0x000080), C_TEXT = HEX(0x000000), C_GRAYTEXT = HEX(0x808080), C_WHITE = HEX(0xFFFFFF);

static void uiResize(int w, int h) { UW = w; UH = h; g_ui.assign((size_t)w * h, 0); g_clip = mkRect(0, 0, w, h); }
static void setClip(const IRect& r) { g_clip = r.clipped(UW, UH); }
static void noClip() { g_clip = mkRect(0, 0, UW, UH); }
static inline void pset(int x, int y, u32 c) { if (g_clip.has(x, y)) g_ui[(size_t)y * UW + x] = c; }
static inline void pblend(int x, int y, u32 c, int a) {
    if (!g_clip.has(x, y)) return; u32& d = g_ui[(size_t)y * UW + x];
    d = RGBA((CR(c) * a + CR(d) * (255 - a)) / 255, (CG(c) * a + CG(d) * (255 - a)) / 255, (CB(c) * a + CB(d) * (255 - a)) / 255, tmax(CA(d), a));
}
static void fillRect(int x, int y, int w, int h, u32 c) {
    IRect r = mkRect(x, y, w, h); IRect k; k.x0 = tmax(r.x0, g_clip.x0); k.y0 = tmax(r.y0, g_clip.y0); k.x1 = tmin(r.x1, g_clip.x1); k.y1 = tmin(r.y1, g_clip.y1);
    if (k.empty()) return;
    for (int yy = k.y0; yy < k.y1; yy++) { u32* p = &g_ui[(size_t)yy * UW + k.x0]; for (int xx = 0; xx < k.w(); xx++) p[xx] = c; }
}
static void hline(int x, int y, int w, u32 c) { fillRect(x, y, w, 1, c); }
static void vline(int x, int y, int h, u32 c) { fillRect(x, y, 1, h, c); }
static void rectOutline(int x, int y, int w, int h, u32 c) { hline(x, y, w, c); hline(x, y + h - 1, w, c); vline(x, y, h, c); vline(x + w - 1, y, h, c); }
// classic bevels
static void bevelRaised(int x, int y, int w, int h) {   // button
    hline(x, y, w - 1, C_LIGHT); vline(x, y, h - 1, C_LIGHT);
    hline(x, y + h - 1, w, C_DARK); vline(x + w - 1, y, h, C_DARK);
    hline(x + 1, y + h - 2, w - 2, C_SHADOW); vline(x + w - 2, y + 1, h - 2, C_SHADOW);
}
static void bevelSunken(int x, int y, int w, int h) {   // field / pressed
    hline(x, y, w - 1, C_SHADOW); vline(x, y, h - 1, C_SHADOW);
    hline(x, y + h - 1, w, C_LIGHT); vline(x + w - 1, y, h, C_LIGHT);
    hline(x + 1, y + 1, w - 3, C_DARK); vline(x + 1, y + 1, h - 3, C_DARK);
}
static void bevelThin(int x, int y, int w, int h, bool sunken) {
    hline(x, y, w, sunken ? C_SHADOW : C_LIGHT); vline(x, y, h, sunken ? C_SHADOW : C_LIGHT);
    hline(x, y + h - 1, w, sunken ? C_LIGHT : C_SHADOW); vline(x + w - 1, y, h, sunken ? C_LIGHT : C_SHADOW);
}
static void dottedRect(int x, int y, int w, int h, u32 c) {
    for (int i = 0; i < w; i += 2) { pset(x + i, y, c); pset(x + i, y + h - 1, c); }
    for (int i = 0; i < h; i += 2) { pset(x, y + i, c); pset(x + w - 1, y + i, c); }
}
static void lineUI(int x0, int y0, int x1, int y1, u32 c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) { pset(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
}
// text: y is the top of the capitals
static int drawText(int x, int y, const std::string& s, u32 c, int scale = 1) {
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
static const int CAP_H = 9;   // height of a capital at the 12 px size (rows 3..11)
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
static Icon IC_MARKER = { "................", "............kk..", "...........kggk.", "..........kggk..", ".........krrk...", "........krrrk...", ".......krrrk....", "......krrrk.....",
                          ".....krrrk......", "....krrrk.......", "...kwrrk........", "..krrrk.........", "..krrk..........", "..rrk...........", "................", "................" };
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
static Icon IC_DUP = { "................", "................", "..kkkkkkk.......", "..kwwwwwk.......", "..kwwwwwk.......", "..kwwkkkkkkk....", "..kwwkwwwwwk....", "..kkkkwwwwwk....",
                       ".....kwwwwwk....", ".....kwwwwwk....", ".....kkkkkkk....", "................", "................", "................", "................", "................" };
static Icon IC_TRASH = { "................", "................", "......kkkk......", "...kkkkkkkkkk...", "....kwwwwwwk....", "....kwkwkwkk....", "....kwkwkwkk....", "....kwkwkwkk....",
                         "....kwkwkwkk....", "....kwkwkwkk....", "....kwwwwwwk....", ".....kkkkkk.....", "................", "................", "................", "................" };
static Icon IC_MERGE = { "................", "................", ".......k........", ".......k........", ".......k........", ".....k.k.k......", "......kkk.......", ".......k........",
                         "...kkkkkkkkk....", "...kwwwwwwwk....", "...kkkkkkkkk....", "................", "................", "................", "................", "................" };

// window caption buttons (drawn in black on a face-coloured button)
static void drawCaptionGlyph(int x, int y, int kind, bool maxed) {
    if (kind == 0) fillRect(x + 4, y + 9, 6, 2, C_DARK);
    else if (kind == 1) {
        if (!maxed) { rectOutline(x + 3, y + 2, 9, 9, C_DARK); hline(x + 3, y + 3, 9, C_DARK); }
        else { rectOutline(x + 5, y + 1, 6, 6, C_DARK); hline(x + 5, y + 2, 6, C_DARK); fillRect(x + 3, y + 4, 6, 6, C_FACE); rectOutline(x + 3, y + 4, 6, 6, C_DARK); hline(x + 3, y + 5, 6, C_DARK); }
    } else { for (int i = 0; i < 7; i++) { pset(x + 4 + i, y + 3 + i, C_DARK); pset(x + 5 + i, y + 3 + i, C_DARK); pset(x + 10 - i, y + 3 + i, C_DARK); pset(x + 11 - i, y + 3 + i, C_DARK); } }
}
// the app icon: a little painter's palette
static void drawAppIcon(int x, int y) {
    static Icon ic = { "................", "....kkkkkkk.....", "..kksssssssskk..", ".kssrsssssssssk.", ".ksrrrsssbbsssk.", "kssrssssbbbssssk", "kssssssssbssssk.", "ksseessssssskk..",
                       "kseeessssssk....", "ksseesssssk.....", "ksssssyysssk....", ".kssssyyyssssk..", "..kkssyyssssk...", "....kkkkkkkk....", "................", "................" };
    drawIcon(x, y, ic);
}
