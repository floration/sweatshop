// type.h - the six fonts and how text is dressed: fill, stroke and shadow. Drop Zone is font.h, the other five are baked into fonts.inc.
// Text is drawn over the finished picture in real window pixels, so the bigger fonts can be as small as a line of the HUD.
#pragma once
#include "base.h"
#include "font.h"

struct BakedGlyph { int c, x, y, w, h, adv; const char* px; };
struct BakedFont { const char* name; const BakedGlyph* g; int n, cap; float wide; };
#include "fonts.inc"

static const int NFONT = 1 + (int)(sizeof g_baked / sizeof g_baked[0]);
struct Box { short x, y, w, h; };
struct Letter { std::vector<Box> all, fill; int adv = 0; };                       // all: the letter with its stroke, fill: what is inside
struct Font { const char* name; int cap; float wide; bool own; Letter g[128]; };      // cap: rows of a capital, wide: how far a capital moves the pen. own: Drop Zone, it has no stroke of its own and gets one around it

// few boxes instead of many pixels. cut: rows no box may run across, for the light at the top and the dark foot of Drop Zone
static void boxes(std::vector<Box>& out, const char* px, int w, int h, int x0, int y0, bool all, bool cut) {
    std::vector<char> on(w * h); for (int i = 0; i < w * h; i++) on[i] = all ? px[i] != ' ' : px[i] == 'o';
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (!on[y * w + x]) continue; int bw = 1, bh = 1; while (x + bw < w && on[y * w + x + bw]) bw++;
        for (; y + bh < h && !(cut && (y + bh == 2 || y + bh == 5)); bh++) { bool ok = true; for (int i = 0; i < bw && ok; i++) ok = on[(y + bh) * w + x + i] != 0; if (!ok) break; }
        for (int j = 0; j < bh; j++) for (int i = 0; i < bw; i++) on[(y + j) * w + x + i] = 0; out.push_back({ (short)(x + x0), (short)(y + y0), (short)bw, (short)bh }); }
}
static const Font* fonts() {
    static Font F[NFONT]; static bool made = false; if (made) return F; made = true;
    F[0].name = "DROP ZONE"; F[0].cap = 7; F[0].wide = 7; F[0].own = true;
    for (int c = 32; c < 127; c++) { const Glyph* g = findGlyph((char)c); Letter& s = F[0].g[c]; if (!g) { s.adv = 4; continue; } int w = (int)strlen(g->rows[0]); s.adv = w + 1; std::string p; for (int r = 0; r < 7; r++) for (int i = 0; i < w; i++) p += g->rows[r][i] == '#' ? 'o' : ' ';
        boxes(s.all, p.c_str(), w, 7, 0, 0, true, false); boxes(s.fill, p.c_str(), w, 7, 0, 0, false, true); }
    for (int f = 1; f < NFONT; f++) { const BakedFont& b = g_baked[f - 1]; F[f].name = b.name; F[f].cap = b.cap; F[f].wide = b.wide; F[f].own = false;
        for (int i = 0; i < b.n; i++) { const BakedGlyph& g = b.g[i]; Letter& s = F[f].g[g.c]; s.adv = g.adv; if (g.w) { boxes(s.all, g.px, g.w, g.h, g.x, g.y, true, false); boxes(s.fill, g.px, g.w, g.h, g.x, g.y, false, false); } }
        F[f].g[32].adv = tmax(F[f].g[32].adv, (int)(b.wide * 0.5f + 0.5f)); }      // some of them have hardly any room between words
    return F;
}

struct Paint { const char* name; float r, g, b; };
static const Paint g_paint[] = {
    { "BLACK", 0.02f, 0.02f, 0.05f }, { "GRAPHITE", 0.20f, 0.21f, 0.25f }, { "GRAY", 0.50f, 0.52f, 0.56f }, { "SILVER", 0.76f, 0.79f, 0.84f }, { "WHITE", 0.98f, 0.98f, 0.95f }, { "CREAM", 1.0f, 0.92f, 0.72f },
    { "YELLOW", 1.0f, 0.88f, 0.15f }, { "GOLD", 0.95f, 0.70f, 0.15f }, { "ORANGE", 1.0f, 0.52f, 0.10f }, { "RED", 0.92f, 0.16f, 0.14f }, { "MAROON", 0.42f, 0.05f, 0.10f }, { "BROWN", 0.42f, 0.25f, 0.13f },
    { "PINK", 1.0f, 0.60f, 0.75f }, { "MAGENTA", 0.95f, 0.18f, 0.65f }, { "PURPLE", 0.52f, 0.22f, 0.80f }, { "INDIGO", 0.20f, 0.13f, 0.45f }, { "NAVY", 0.06f, 0.12f, 0.35f }, { "BLUE", 0.15f, 0.38f, 0.95f },
    { "SKY", 0.45f, 0.78f, 1.0f }, { "CYAN", 0.25f, 0.95f, 1.0f }, { "TEAL", 0.05f, 0.52f, 0.52f }, { "FOREST", 0.08f, 0.33f, 0.15f }, { "GREEN", 0.20f, 0.78f, 0.30f }, { "LIME", 0.70f, 1.0f, 0.25f } };
static const int NPAINT = (int)(sizeof g_paint / sizeof g_paint[0]);

struct Type {      // colors count through g_paint. fill -1: whatever color the game gives that text. stroke and shade -1: none
    int font = 0, fill = -1, stroke = 0, shade = 0, sx = 1, sy = 1, grow = 0;      // the shadow: how far right and down, and how much fatter than the letter, in pixels of the font
    static const int FAR_ = 6, FAT = 4;
    void fix() { font = clampi(font, 0, NFONT - 1); fill = clampi(fill, -1, NPAINT - 1); stroke = clampi(stroke, -1, NPAINT - 1); shade = clampi(shade, -1, NPAINT - 1); sx = clampi(sx, -FAR_, FAR_); sy = clampi(sy, -FAR_, FAR_); grow = clampi(grow, 0, FAT); }
    static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
};
