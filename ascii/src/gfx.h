#pragma once
// Software framebuffer: everything is drawn on the CPU into FB (1px lines, 1-bit glyphs, flat colours),
// then vk.h uploads it as a texture and scales it to the window with nearest filtering.

static const int W = 1280, H = 720;   // integer-scaled to the window; letterboxed (side borders) where it can't be
static u32 FB[W * H];
// pixel-double the block (x, y, w/z, h/z) in place to fill (x, y, w, h): lets a panel draw chunky at z x
static void upscaleInPlace(int x, int y, int w, int h, int z) {
    if (z <= 1) return;
    for (int r = h - 1; r >= 0; r--) for (int c = w - 1; c >= 0; c--) {
        int dx = x + c, dy = y + r; if (dx < 0 || dy < 0 || dx >= W || dy >= H) continue;
        int sx = x + c / z, sy = y + r / z; if (sx < 0 || sy < 0 || sx >= W || sy >= H) continue;
        FB[dy * W + dx] = FB[sy * W + sx];
    }
}

static inline u32 RGBc(int r, int g, int b) { return 0xff000000u | (u32)b << 16 | (u32)g << 8 | (u32)r; }
static inline u32 dimc(u32 c, float k) {
    int r = (int)((c & 255) * k), g = (int)((c >> 8 & 255) * k), b = (int)((c >> 16 & 255) * k);
    return RGBc(tmin(r, 255), tmin(g, 255), tmin(b, 255));
}

// ---- goochie's 64-colour palette: every frame is snapped to it (quantizeFB) ----
static const u32 PAL_HEX[64] = {
    0x000000, 0xfabbaf, 0xeb758f, 0xd94c8e, 0xb32d7d, 0xfa9891, 0xff7070, 0xf53141, 0xc40c2e, 0x852264, 0xfaa032, 0xf58122,
    0xf2621f, 0xdb4b16, 0x9e4c4c, 0xfad937, 0xffb938, 0xe69b22, 0xcc8029, 0xad6a45, 0xccc73d, 0xb3b02d, 0x989c27, 0x8c8024,
    0x7a5e37, 0x94bf30, 0x55b33b, 0x179c43, 0x068051, 0x116061, 0xa0eba8, 0x7ccf9a, 0x5cb888, 0x3da17e, 0x20806c, 0x49c2f2,
    0x25acf5, 0x1793e6, 0x1c75bd, 0x195ba6, 0xae88e3, 0x7e7ef2, 0x586ac4, 0x3553a6, 0x243966, 0xe29bfa, 0xca7ef2, 0xa35dd9,
    0x773bbf, 0x4e278c, 0xb58c7f, 0x9e7767, 0x875d58, 0x6e4250, 0x472e3e, 0xa69a9c, 0x807980, 0x696570, 0x495169, 0x0d2140,
    0x050e1a, 0xd9a798, 0xc4bbb3, 0xf2f2da,
};
static u32 g_pal[64];
static u8 g_palLut[32768];   // 5:5:5 rgb -> nearest palette index
static void buildPalette() {
    for (int i = 0; i < 64; i++) { u32 h = PAL_HEX[i]; g_pal[i] = RGBc(h >> 16 & 255, h >> 8 & 255, h & 255); }
    for (int k = 0; k < 32768; k++) {
        int r = (k >> 10 & 31) * 255 / 31, g = (k >> 5 & 31) * 255 / 31, b = (k & 31) * 255 / 31;
        int best = 0; long long bd = 1LL << 50;
        for (int i = 0; i < 64; i++) {
            u32 h = PAL_HEX[i]; int pr = h >> 16 & 255, pg = h >> 8 & 255, pb = h & 255;
            int rm = (r + pr) / 2, dr = r - pr, dg = g - pg, db = b - pb;   // "redmean" weighted distance
            long long d = (long long)(512 + rm) * dr * dr / 256 + 4LL * dg * dg + (long long)(767 - rm) * db * db / 256;
            if (d < bd) { bd = d; best = i; }
        }
        g_palLut[k] = (u8)best;
    }
    // goochie: no blues except mana. Every blue entry still catches the same colours, but what lands on it
    // is drawn as the brown/beige of similar brightness instead (the mana blue 0x1793e6 is kept).
    // goochie (later): the UI in blacks, greys and whites, no brown. So the blues and the palette's browns,
    // mauves and beiges (frames, dim text, text, highlights) are all shown as neutral greys of the same lightness.
    static const u32 BLUE2BROWN[][2] = {
        { 0x050e1a, 0x121212 },   // the background: near black
        { 0x0d2140, 0x242424 },   // textures and hover just above the background
        { 0x472e3e, 0x333333 },   // the dark mauve that dark tints land on
        { 0x243966, 0x484848 }, { 0x3553a6, 0x484848 }, { 0x195ba6, 0x484848 }, { 0x495169, 0x484848 },
        { 0x1c75bd, 0x6c6c6c }, { 0x586ac4, 0x6c6c6c },
        { 0x7e7ef2, 0x9a9a9a },
        { 0x25acf5, 0xd0d0d0 }, { 0x49c2f2, 0xd0d0d0 },   // bright cyans (explore, charted): light grey
        { 0x6e4250, 0x4c4c4c }, { 0x875d58, 0x646464 },   // window frames
        { 0x9e7767, 0x7c7c7c }, { 0xb58c7f, 0x969696 },   // dim text
        { 0x807980, 0x7e7e7e }, { 0x696570, 0x686868 }, { 0xa69a9c, 0xa4a4a4 },
        { 0xd9a798, 0xbcbcbc }, { 0xc4bbb3, 0xc6c6c6 }, { 0xf2f2da, 0xf4f4f4 },   // text and highlights
    };
    for (auto& m : BLUE2BROWN) for (int i = 0; i < 64; i++) if (PAL_HEX[i] == m[0]) g_pal[i] = RGBc(m[1] >> 16 & 255, m[1] >> 8 & 255, m[1] & 255);
}
// light mode (goochie: "reverse it so it looks like light mode"): every displayed colour keeps its hue and
// saturation but has its lightness flipped, so the dark brown background turns light beige, beige text turns
// dark brown, and every tint and shade flips with them. Drawing code is untouched; only the output changes.
static bool g_light = false;   // dark is the look; light mode was reverted (still on L / F1 to try, never saved)
static u32 g_palDark[64];
static u32 flipLightness(u32 c) {
    float r = (c & 255) / 255.f, g = (c >> 8 & 255) / 255.f, b = (c >> 16 & 255) / 255.f;
    float mx = tmax(r, tmax(g, b)), mn = tmin(r, tmin(g, b)), L = (mx + mn) / 2, d = mx - mn, h = 0, s = 0;
    if (d > 1e-5f) {
        s = L > .5f ? d / (2 - mx - mn) : d / (mx + mn);
        h = mx == r ? (g - b) / d + (g < b ? 6 : 0) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4; h /= 6;
    }
    if (L < .35f) s *= .45f;     // dark tints (ground, map texture, strip cells) become soft pastels, not loud mint
    float L0 = L;
    L = .07f + .86f * (1 - L);   // never quite white or black
    if (L0 >= .35f) L *= 1 - .4f * s;   // coloured ink (names, gold, red, green) goes darker so it reads on the light paper
    auto hue = [](float p, float q, float t) { if (t < 0) t += 1; if (t > 1) t -= 1; if (t < 1.f / 6) return p + (q - p) * 6 * t; if (t < .5f) return q; if (t < 2.f / 3) return p + (q - p) * (2.f / 3 - t) * 6; return p; };
    float q = L < .5f ? L * (1 + s) : L + s - L * s, p = 2 * L - q;
    float R = s < 1e-5f ? L : hue(p, q, h + 1.f / 3), G = s < 1e-5f ? L : hue(p, q, h), B = s < 1e-5f ? L : hue(p, q, h - 1.f / 3);
    return RGBc((int)(R * 255 + .5f), (int)(G * 255 + .5f), (int)(B * 255 + .5f));
}
// ---- display palettes (switched in the debug menu, F1) ----
// Everything is drawn with goochie's original 64 (PAL_HEX), then each of those colours is shown as its
// brown remap, flipped for light mode, and finally snapped to the nearest colour of the chosen palette.
static const u32 PAL_P2[64] = {   // goochie's second palette (uploaded hex chart), in its own order
    0xfff8e4, 0xfff3a1, 0xff946d, 0xff6b6b, 0xff4646, 0xd81111, 0x790303, 0xff8f32, 0xd84710, 0xb12e2e, 0x793030, 0xba502a,
    0xcb713e, 0xe5a353, 0xffd668, 0xf4ff94, 0xffffff, 0x196336, 0x258f2e, 0x53a434, 0x5fcb73, 0x96e967, 0xddff83, 0x2e3d45,
    0x3d5b5b, 0x657d73, 0x90a49c, 0xb4e9cc, 0x5fa498, 0x4b7382, 0x87ffde, 0x61bbdc, 0x5a96c7, 0x666ba0, 0x585179, 0x453a52,
    0x1d1c1e, 0xf3ecff, 0xe7bdff, 0xb784d4, 0x8f708f, 0x684f63, 0x5b3a49, 0xffb2ff, 0xd879be, 0xc7517c, 0xb1364c, 0x862525,
    0x342728, 0xe1e1e1, 0xadadad, 0x797979, 0x494949, 0x272727, 0x000000, 0xffe6d8, 0xe1ad99, 0xcb8266, 0xb16548, 0x934635,
    0x793425, 0x5b3020, 0x411915, 0x340a0a,
};
struct PalDef { const char* name; int n; const u32* hex; };
static const PalDef PALS[] = {
    { "goochie 64 (browns)", 0, nullptr },   // n = 0: the remapped original, no extra snapping
    { "goochie palette 2", 64, PAL_P2 },
};
static const int PALS_N = (int)(sizeof PALS / sizeof *PALS);
static int g_palSel = 0;
static u32 nearestIn(const PalDef& P, u32 c) {
    int r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255; long long bd = 1LL << 60; u32 best = c;
    for (int i = 0; i < P.n; i++) {
        u32 h = P.hex[i]; int pr = h >> 16 & 255, pg = h >> 8 & 255, pb = h & 255;
        int rm = (r + pr) / 2, dr = r - pr, dg = g - pg, db = b - pb;
        long long d = (long long)(512 + rm) * dr * dr / 256 + 4LL * dg * dg + (long long)(767 - rm) * db * db / 256;
        if (d < bd) { bd = d; best = RGBc(pr, pg, pb); }
    }
    return best;
}
static void applyMode() {
    static bool saved = false; if (!saved) { saved = true; for (int i = 0; i < 64; i++) g_palDark[i] = g_pal[i]; }
    g_palSel = tclamp(g_palSel, 0, PALS_N - 1);
    for (int i = 0; i < 64; i++) {
        u32 c = g_light ? flipLightness(g_palDark[i]) : g_palDark[i];
        g_pal[i] = PALS[g_palSel].n ? nearestIn(PALS[g_palSel], c) : c;
    }
}
// the display settings survive restarts (ascii_settings.txt next to the exe)
static void saveDisplay() { if (FILE* f = fopen("ascii_settings.txt", "w")) { fprintf(f, "palette %d\nlight %d\n", g_palSel, g_light ? 1 : 0); fclose(f); } }
static void loadDisplay() {
    if (FILE* f = fopen("ascii_settings.txt", "r")) { int p = 0, l = 1; if (fscanf(f, "palette %d light %d", &p, &l) >= 1) { g_palSel = p; } fclose(f); }
}
static inline u32 palSnap(u32 c) { int r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255; return g_pal[g_palLut[(r >> 3) << 10 | (g >> 3) << 5 | (b >> 3)]]; }
static u32 PALC(u32 hex) { return RGBc(hex >> 16 & 255, hex >> 8 & 255, hex & 255); }

static u32 C_BG = 0xff000000u;
static u32 C_FRAME, C_DIM, C_TXT, C_HI, C_RED, C_GRN, C_CYN, C_YEL, C_ORG, C_MAG, C_BLU, C_GREY, C_HOV;
#define C_MONEY C_GRN   // zakali (money) is green everywhere
static void initColors() {
    buildPalette(); loadDisplay(); applyMode();
    // the UI's named colours, picked straight from the palette
    // windows: a soft brown-beige frame (goochie: "not too bright"), dim text a lighter beige-brown
    // C_BG is drawn as the dark brown 0x050e1a is remapped to
    C_BG = PALC(0x050e1a); C_FRAME = PALC(0x875d58); C_DIM = PALC(0xb58c7f); C_TXT = PALC(0xc4bbb3); C_HI = PALC(0xf2f2da);
    C_RED = PALC(0xf53141); C_GRN = PALC(0x55b33b); C_CYN = PALC(0x49c2f2); C_YEL = PALC(0xfad937);
    C_ORG = PALC(0xf58122); C_MAG = PALC(0xca7ef2); C_BLU = PALC(0x1793e6);
    C_HOV = PALC(0x0d2140);    // hover highlight: one step above the background (remapped to a dark brown)
    C_GREY = PALC(0x696570);   // neutral dim grey, for uncoloured pages (stats, skills)
}
// a dark tint of c that stays visible: the palette entry nearest to c*k, but never black or the background
static u32 shade(u32 c, float k) {
    u32 t = dimc(c, k); int r = t & 255, g = t >> 8 & 255, b = t >> 16 & 255;
    int best = 59; long long bd = 1LL << 50;
    for (int i = 1; i < 64; i++) {
        if (PAL_HEX[i] == 0x050e1a) continue;   // the background
        u32 h = PAL_HEX[i]; int pr = h >> 16 & 255, pg = h >> 8 & 255, pb = h & 255;
        int rm = (r + pr) / 2, dr = r - pr, dg = g - pg, db = b - pb;
        long long d = (long long)(512 + rm) * dr * dr / 256 + 4LL * dg * dg + (long long)(767 - rm) * db * db / 256;
        if (d < bd) { bd = d; best = i; }
    }
    return PALC(PAL_HEX[best]);   // the palette's own colour: quantizeFB maps it to what's displayed (remap, light mode)
}
// snap the whole frame to the palette (blends and dimmed colours land on their nearest palette entry)
static void quantizeFB() { for (int i = 0; i < W * H; i++) FB[i] = palSnap(FB[i]); }

struct ClipR { int x0, y0, x1, y1; };
static ClipR g_clip = { 0, 0, W, H };
static void setClip(int x, int y, int w, int h) { g_clip = { tmax(0, x), tmax(0, y), tmin(W, x + w), tmin(H, y + h) }; }
static void noClip() { g_clip = { 0, 0, W, H }; }

static inline void px(int x, int y, u32 c) { if (x >= g_clip.x0 && y >= g_clip.y0 && x < g_clip.x1 && y < g_clip.y1) FB[y * W + x] = c; }
static void fill(int x, int y, int w, int h, u32 c) {
    int x0 = tmax(x, g_clip.x0), y0 = tmax(y, g_clip.y0), x1 = tmin(x + w, g_clip.x1), y1 = tmin(y + h, g_clip.y1);
    for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) FB[yy * W + xx] = c;
}
static void hline(int x0, int x1, int y, u32 c) { fill(x0, y, x1 - x0 + 1, 1, c); }
static void vline(int x, int y0, int y1, u32 c) { fill(x, y0, 1, y1 - y0 + 1, c); }
// goochie: no dotted lines anywhere, only dashes (3 on, 2 off), whatever pattern a caller asks for
static void dashH(int x0, int x1, int y, u32 c, int on = 3, int off = 2) { (void)on; (void)off; for (int x = x0; x <= x1; x++) if ((x - x0) % 5 < 3) px(x, y, c); }
static void dashV(int x, int y0, int y1, u32 c, int on = 3, int off = 2) { (void)on; (void)off; for (int y = y0; y <= y1; y++) if ((y - y0) % 5 < 3) px(x, y, c); }
// the one exception: the world map's grid stays dotted (1 on, `gap` off)
static void dotH(int x0, int x1, int y, u32 c, int gap = 2) { for (int x = x0; x <= x1; x++) if ((x - x0) % (gap + 1) == 0) px(x, y, c); }
static void dotV(int x, int y0, int y1, u32 c, int gap = 2) { for (int y = y0; y <= y1; y++) if ((y - y0) % (gap + 1) == 0) px(x, y, c); }
static void box(int x, int y, int w, int h, u32 c) { hline(x, x + w - 1, y, c); hline(x, x + w - 1, y + h - 1, c); vline(x, y, y + h - 1, c); vline(x + w - 1, y, y + h - 1, c); }
// the panel frame: dashed top and bottom, solid sides (like a terminal's - and |)
static void frame(int x, int y, int w, int h, u32 c) { dashH(x, x + w - 1, y, c); dashH(x, x + w - 1, y + h - 1, c); vline(x, y, y + h - 1, c); vline(x + w - 1, y, y + h - 1, c); }
static void line(int x0, int y0, int x1, int y1, u32 c, int dash = 0) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy, step = 0;
    for (;;) {
        if (!dash || step % 5 < 3) px(x0, y0, c);   // any dashed line: 3 on, 2 off (never dotted)
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; }
        step++;
    }
}

// scanline polygon fill; dither = true fills only every other pixel in a checker (1-bit shading)
static void fillPoly(const float* xs, const float* ys, int n, u32 col, bool dither) {
    float y0 = ys[0], y1 = ys[0]; for (int i = 1; i < n; i++) { y0 = tmin(y0, ys[i]); y1 = tmax(y1, ys[i]); }
    for (int y = (int)ceilf(y0); y <= (int)floorf(y1); y++) {
        float cut[16]; int nc = 0; float fy = y + .5f;
        for (int i = 0; i < n && nc < 16; i++) { int j = (i + 1) % n; float a = ys[i], b = ys[j]; if ((a <= fy && b > fy) || (b <= fy && a > fy)) cut[nc++] = xs[i] + (fy - a) / (b - a) * (xs[j] - xs[i]); }
        std::sort(cut, cut + nc);
        for (int k = 0; k + 1 < nc; k += 2) for (int x = (int)ceilf(cut[k] - .5f); x <= (int)floorf(cut[k + 1] - .5f); x++) if (!dither || ((x + y) & 1)) px(x, y, col);
    }
}

// ---- 9-slice frames baked from goochie's 1-bit frame sheets (tools\bake.cpp -> frames.inc) ----
struct FrameDef { u8 c, bt, bb, bl, br; u32 corner[4][16]; u32 top, bot, left, right; };
static const FrameDef FRAMES[] = {
#include "frames.inc"
};
static const int FRAME_N = (int)(sizeof FRAMES / sizeof *FRAMES);
// styles picked from the sheets (numbers are the bake order, see the --shots frame showcase)
// 185+ are from goochie's third sheet (assets\frames-more.png)
// every window uses the bag panel's frame (220), as goochie asked; buttons and tooltips keep their own
enum { FR_BAG = 220, FR_PANEL = FR_BAG, FR_FANCY = FR_BAG, FR_BUTTON = 84, FR_TIP = 117,
       FR_WORLD = FR_BAG, FR_ACT = FR_BAG, FR_TABS = FR_BAG, FR_LOG = FR_BAG, FR_CHAR = FR_BAG };
// draws frame style f stretched to w x h in colour col; returns false (draws nothing) if it doesn't fit
static bool frame9(int f, int x, int y, int w, int h, u32 col) {
    if (f < 0 || f >= FRAME_N) return false;
    const FrameDef& F = FRAMES[f]; int c = F.c;
    if (w < 2 * c + 1 || h < 2 * c + 1) return false;
    for (int q = 0; q < 4; q++) {
        int ox = q & 1 ? x + w - c : x, oy = q >> 1 ? y + h - c : y;
        for (int yy = 0; yy < c; yy++) { u32 m = F.corner[q][yy]; for (int xx = 0; xx < c; xx++) if (m >> xx & 1) px(ox + xx, oy + yy, col); }
    }
    for (int d = 0; d < 16; d++) {
        if (F.top >> d & 1) for (int xx = x + c; xx < x + w - c; xx++) px(xx, y + d, col);
        if (F.bot >> d & 1) for (int xx = x + c; xx < x + w - c; xx++) px(xx, y + h - 1 - d, col);
        if (F.left >> d & 1) for (int yy = y + c; yy < y + h - c; yy++) px(x + d, yy, col);
        if (F.right >> d & 1) for (int yy = y + c; yy < y + h - c; yy++) px(x + w - 1 - d, yy, col);
    }
    return true;
}

// ---- 16x16 1-bit icons from goochie's general sheet (tools\bake.cpp -> icons.inc) ----
static const u16 ICONS[][16] = {
#include "icons.inc"
};
static const int ICON_N = (int)(sizeof ICONS / sizeof *ICONS);
enum { IC_CURSOR = 0, IC_ARCH = 5, IC_GATE = 6, IC_RUG = 13, IC_SIGN = 22, IC_GRASS = 32, IC_BUSH = 33, IC_TREE = 34,
       IC_WEB = 39, IC_BONES = 54, IC_ROCKS = 67 };
static void icon(int i, int x, int y, u32 col) {
    if (i < 0 || i >= ICON_N) return;
    for (int r = 0; r < 16; r++) { u16 m = ICONS[i][r]; for (int c = 0; c < 16; c++) if (m >> c & 1) px(x + c, y + r, col); }
}
static void iconBig(int i, int x, int y, int s, u32 col) {
    if (i < 0 || i >= ICON_N) return;
    for (int r = 0; r < 16; r++) { u16 m = ICONS[i][r]; for (int c = 0; c < 16; c++) if (m >> c & 1) fill(x + c * s, y + r * s, s, s, col); }
}

// ---- 32x32 isometric tiles from goochie's iso pack (tools\bake.cpp -> iso.inc), two tones each ----
struct IsoTile { u32 l[32], d[32]; };
static const IsoTile ISO[] = {
#include "iso.inc"
};
static const int ISO_N = (int)(sizeof ISO / sizeof *ISO);
// light pixels in lc, dark pixels in dc (dc = 0 leaves them see-through)
static void isoTile(int i, int x, int y, u32 lc, u32 dc) {
    if (i < 0 || i >= ISO_N) return;
    for (int r = 0; r < 32; r++) for (int c = 0; c < 32; c++) {
        if (ISO[i].l[r] >> c & 1) px(x + c, y + r, lc); else if (dc && (ISO[i].d[r] >> c & 1)) px(x + c, y + r, dc);
    }
}

// ---- 16x16 tiling patterns from goochie's pattern sheet (tools\bake.cpp -> patterns.inc) ----
static const u16 PATS[][16] = {
#include "patterns.inc"
};
static const int PAT_N = (int)(sizeof PATS / sizeof *PATS);
// fills a rect with pattern p, anchored to the screen so neighbouring fills line up; ink in col
// (inv = true paints the paper instead of the ink)
static void patFill(int p, int x, int y, int w, int h, u32 col, bool inv = false) {
    if (p < 0 || p >= PAT_N) return;
    for (int yy = y; yy < y + h; yy++) { u16 m = PATS[p][yy & 15]; for (int xx = x; xx < x + w; xx++) if (((m >> (xx & 15)) & 1) != inv) px(xx, yy, col); }
}
// the same, with the pattern shifted by (ox, oy): anchored to a scrolling world instead of the screen
static void patFillAt(int p, int x, int y, int w, int h, u32 col, int ox, int oy) {
    if (p < 0 || p >= PAT_N) return;
    for (int yy = y; yy < y + h; yy++) { u16 m = PATS[p][(yy - oy) & 15]; for (int xx = x; xx < x + w; xx++) if ((m >> ((xx - ox) & 15)) & 1) px(xx, yy, col); }
}

// ---- 32x32 framed item pictures from goochie's items pack (tools\bake.cpp -> art32.inc) ----
struct Art32 { const char* name; u32 rows[32]; };
static const Art32 ART32[] = {
#include "art32.inc"
};
static const int ART32_N = (int)(sizeof ART32 / sizeof *ART32);
static int art32Find(const char* n) { for (int i = 0; i < ART32_N; i++) if (!strcmp(ART32[i].name, n)) return i; return -1; }
static void art32(int i, int x, int y, u32 col) {
    if (i < 0 || i >= ART32_N) return;
    for (int r = 0; r < 32; r++) for (int c = 0; c < 32; c++) if (ART32[i].rows[r] >> c & 1) px(x + c, y + r, col);
}

// ---- big effect patterns from goochie's fx tiles (tools\bake.cpp -> fxpats.inc) ----
#include "fxpats.inc"
enum { FX_INTER0, FX_INTER1, FX_INTER2, FX_THREAD, FX_BLO, FX_SWIRL, FX_WHTVR, FX_ARC, FX_ARC2, FX_ARCWAVE, FX_N };
static int fxW(int i) { return FXP[i][0] | FXP[i][1] << 8; }
static int fxH(int i) { return FXP[i][2]; }
static bool fxAt(int i, int x, int y) { int w = fxW(i), h = fxH(i); x %= w; y %= h; if (x < 0) x += w; if (y < 0) y += h; return FXP[i][3 + y * ((w + 7) / 8) + (x >> 3)] >> (x & 7) & 1; }
// tiles effect i over a rect; ox/oy shift the tiling (for scrolling), so it lines up across calls
static void fxFill(int i, int x, int y, int w, int h, u32 col, int ox = 0, int oy = 0) {
    for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) if (fxAt(i, xx + ox, yy + oy)) px(xx, yy, col);
}
// draws effect i once (not tiled) with its top-left at x,y
static void fxDraw(int i, int x, int y, u32 col) { for (int yy = 0; yy < fxH(i); yy++) for (int xx = 0; xx < fxW(i); xx++) if (fxAt(i, xx, yy)) px(x + xx, y + yy, col); }
// the three interference frames (241-243) played as a loop: 0 1 2 1
static int fxInterFrame(double t) { static const int F[4] = { FX_INTER0, FX_INTER1, FX_INTER2, FX_INTER1 }; return F[(int)(t * 4) & 3]; }

// ---- 16x16 sprites: goochie's Guignol sheet (0-159, monsters and items) and PCB RPG pack (160-319) ----
static const u16 SPR[][16] = {
#include "sprites.inc"
    {   // the last slot: goochie's player model (assets\player.png, baked into src\player.inc)
#include "player.inc"
    },
};
static const int SPR_N = (int)(sizeof SPR / sizeof *SPR);
// draws sprite i; half = true draws it at 8x8 (each 2x2 block on if any pixel in it is on)
// a 16x16 sprite blown up s times; flip mirrors it; dither draws every other pixel (fading out)
static void spriteBig(int i, int x, int y, int s, u32 col, bool flip = false, bool dither = false) {
    if (i < 0 || i >= SPR_N) return;
    for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++) if (SPR[i][r] >> c & 1) {
        int dx = flip ? 15 - c : c;
        for (int yy = 0; yy < s; yy++) for (int xx = 0; xx < s; xx++) { int X = x + dx * s + xx, Y = y + r * s + yy; if (!dither || ((X + Y) & 1)) px(X, Y, col); }
    }
}
static void sprite(int i, int x, int y, u32 col, bool half = false) {
    if (i < 0 || i >= SPR_N) return;
    if (!half) { for (int r = 0; r < 16; r++) { u16 m = SPR[i][r]; for (int c = 0; c < 16; c++) if (m >> c & 1) px(x + c, y + r, col); } return; }
    for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
        int n = (SPR[i][r * 2] >> (c * 2) & 1) + (SPR[i][r * 2] >> (c * 2 + 1) & 1) + (SPR[i][r * 2 + 1] >> (c * 2) & 1) + (SPR[i][r * 2 + 1] >> (c * 2 + 1) & 1);
        if (n >= 2) px(x + c, y + r, col);
    }
}

// ---- goochie's plants & rocks sheet (any size up to 32 wide, 40 tall) ----
// kind: 0 rock, 1 sprout, 2 plant, 3 tall plant, 4 boulder, 5 grass tuft
enum { PK_ROCK, PK_SPROUT, PK_PLANT, PK_TALL, PK_BOULDER, PK_GRASS, PK_N };
struct PlantSpr { u8 w, h, kind; u32 rows[40]; };
static const PlantSpr PLANTS[] = {
#include "plants.inc"
};
static const int PLANT_N = (int)(sizeof PLANTS / sizeof *PLANTS);
// draws plant i standing on (cx, by): centred on cx, its bottom row on by
static void plant(int i, int cx, int by, u32 col, bool flip = false) {
    if (i < 0 || i >= PLANT_N) return;
    const PlantSpr& p = PLANTS[i]; int x0 = cx - p.w / 2, y0 = by - p.h + 1;
    for (int r = 0; r < p.h; r++) for (int c = 0; c < p.w; c++) if (p.rows[r] >> c & 1) px(x0 + (flip ? p.w - 1 - c : c), y0 + r, col);
}
// a deterministic pick of kind k (-1 when the sheet has none)
static int plantOf(int k, u32 h) {
    static std::vector<int> L[PK_N]; static bool built = false;
    if (!built) { built = true; for (int i = 0; i < PLANT_N; i++) if (PLANTS[i].kind < PK_N && PLANTS[i].w > 1) L[PLANTS[i].kind].push_back(i); }
    if (k < 0 || k >= PK_N || L[k].empty()) return -1;
    return L[k][h % L[k].size()];
}

// ---- font: goochie's DePixelSchmal baked into the exe, sampled from its own outlines (GDI as a fallback) ----
static const u8 FONT_TTF[] = {
#include "font_main.inc"
};
struct PixFont { u32 rows[95][32]; int adv[95]; int h, top, capH, xH; bool det; };
static PixFont g_pf;
static const int LH = 11;   // line height (capitals 6px, lowercase 5px, room for descenders)
static int glyphRows(int c, int& top) { int t = 99, b = -1; for (int y = 0; y < 32; y++) if (g_pf.rows[c - 32][y]) { t = tmin(t, y); b = y; } top = t; return b < 0 ? 0 : b - t + 1; }

static bool rasterFont(const wchar_t* face, int pxs) {
    HFONT f = CreateFontW(-pxs, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    if (!f) return false;
    HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return false; }
    HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f);
    SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); bool same = !_wcsicmp(got, face);
    TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_pf.h = tmin((int)tm.tmHeight, 32);
    int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) {
        memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush();
        SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 32);
        const u32* p = (const u32*)bits;
        for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (p[y * 64 + x] & 0xffffff) m |= 1u << x; g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } }
        int right = 0;
        for (int y = 0; y < 32; y++) for (int x = 31; x >= 0; x--) if (g_pf.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; }
        if (right) g_pf.adv[c] = tmin(tmax(g_pf.adv[c], right + 1), 32);   // wide glyphs never touch the next one
    }
    g_pf.top = top < 99 ? top : 0;
    for (int c = 0; c < 95; c++) for (int y = 0; y < 32; y++) if (g_pf.rows[c][y]) g_pf.h = tmax(g_pf.h, y + 1);   // descenders can hang below the cell
    SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    return same && top < bot;
}
// Reads the glyph outlines straight from the TTF and samples them on the font's own pixel grid
// (the gcd of all its coordinates), so every glyph comes out exactly as drawn: no GDI hinting.
static bool ttfPixels(const u8* d, size_t N) {
    auto u16_ = [&](size_t o) -> u32 { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
    auto s16_ = [&](size_t o) -> int { return (int)(int16_t)u16_(o); };
    auto u32_ = [&](size_t o) -> u32 { return u16_(o) << 16 | u16_(o + 2); };
    size_t head = 0, maxp = 0, hhea = 0, hmtx = 0, loca = 0, glyf = 0, cmap = 0;
    u32 nt = u16_(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N) break; size_t o = u32_(r + 8);
        if (!memcmp(d + r, "head", 4)) head = o; else if (!memcmp(d + r, "maxp", 4)) maxp = o; else if (!memcmp(d + r, "hhea", 4)) hhea = o;
        else if (!memcmp(d + r, "hmtx", 4)) hmtx = o; else if (!memcmp(d + r, "loca", 4)) loca = o; else if (!memcmp(d + r, "glyf", 4)) glyf = o; else if (!memcmp(d + r, "cmap", 4)) cmap = o;
    }
    if (!head || !maxp || !hhea || !hmtx || !loca || !glyf || !cmap) { LOG("ttf: missing tables (CFF font?)"); return false; }
    int upem = (int)u16_(head + 18), longLoca = s16_(head + 50), ng = (int)u16_(maxp + 4), nhm = (int)u16_(hhea + 34), asc = s16_(hhea + 4);
    // cmap: a format 4 subtable for unicode
    size_t sub = 0; u32 ncm = u16_(cmap + 2);
    for (u32 i = 0; i < ncm; i++) { u32 pl = u16_(cmap + 4 + 8 * i), en = u16_(cmap + 6 + 8 * i); size_t o = cmap + u32_(cmap + 8 + 8 * i); if (u16_(o) == 4 && (pl == 0 || (pl == 3 && en == 1))) sub = o; }
    if (!sub) { LOG("ttf: no format 4 cmap"); return false; }
    auto gidOf = [&](u32 ch) -> int {
        u32 sc = u16_(sub + 6) / 2; size_t ends = sub + 14, starts = ends + 2 * sc + 2, deltas = starts + 2 * sc, ros = deltas + 2 * sc;
        for (u32 s = 0; s < sc; s++) {
            if (ch > u16_(ends + 2 * s)) continue; u32 st = u16_(starts + 2 * s); if (ch < st) return 0;
            u32 ro = u16_(ros + 2 * s); if (!ro) return (int)((ch + u16_(deltas + 2 * s)) & 0xffff);
            u32 g = u16_(ros + 2 * s + ro + 2 * (ch - st)); return g ? (int)((g + u16_(deltas + 2 * s)) & 0xffff) : 0;
        }
        return 0;
    };
    auto glyphAt = [&](int g, size_t& len) -> size_t {
        if (g < 0 || g >= ng) { len = 0; return 0; }
        size_t a = longLoca ? u32_(loca + 4 * g) : u16_(loca + 2 * g) * 2u, b = longLoca ? u32_(loca + 4 * g + 4) : u16_(loca + 2 * g + 2) * 2u;
        len = b > a ? b - a : 0; return glyf + a;
    };
    struct Ed { float x0, y0, x1, y1; };
    // outline of a glyph as straight edges (quadratics split into 4), composites resolved with their x/y offsets
    std::function<void(int, int, int, std::vector<Ed>&, int)> outline = [&](int g, int dx, int dy, std::vector<Ed>& E, int depth) {
        size_t len; size_t o = glyphAt(g, len); if (!len || depth > 4) return;
        int nc = s16_(o);
        if (nc < 0) {
            size_t p = o + 10; u32 fl;
            do {
                fl = u16_(p); int cg = (int)u16_(p + 2); p += 4; int ax, ay;
                if (fl & 1) { ax = s16_(p); ay = s16_(p + 2); p += 4; } else { ax = (int8_t)d[p]; ay = (int8_t)d[p + 1]; p += 2; }
                if (fl & 8) p += 2; else if (fl & 0x40) p += 4; else if (fl & 0x80) p += 8;
                outline(cg, dx + ((fl & 2) ? ax : 0), dy + ((fl & 2) ? ay : 0), E, depth + 1);
            } while (fl & 0x20);
            return;
        }
        std::vector<int> endPt(nc); for (int i = 0; i < nc; i++) endPt[i] = (int)u16_(o + 10 + 2 * i);
        int np = nc ? endPt[nc - 1] + 1 : 0; size_t p = o + 10 + 2 * nc; p += 2 + u16_(p);
        std::vector<u8> fl(np); for (int i = 0; i < np;) { u8 f = d[p++]; fl[i++] = f; if (f & 8) { int rep = d[p++]; while (rep-- && i < np) fl[i++] = f; } }
        std::vector<int> X(np), Y(np); int v = 0;
        for (int i = 0; i < np; i++) { if (fl[i] & 2) { int b = d[p++]; v += (fl[i] & 16) ? b : -b; } else if (!(fl[i] & 16)) { v += s16_(p); p += 2; } X[i] = v + dx; }
        v = 0;
        for (int i = 0; i < np; i++) { if (fl[i] & 4) { int b = d[p++]; v += (fl[i] & 32) ? b : -b; } else if (!(fl[i] & 32)) { v += s16_(p); p += 2; } Y[i] = v + dy; }
        int s = 0;
        for (int c = 0; c < nc; c++) {
            int e = endPt[c], n = e - s + 1; if (n < 2) { s = e + 1; continue; }
            // walk the contour, expanding implied on-curve points between two off-curve ones
            std::vector<float> px_, py_; std::vector<bool> on;
            for (int k = 0; k < n; k++) {
                int i = s + k, j = s + (k + 1) % n; px_.push_back((float)X[i]); py_.push_back((float)Y[i]); on.push_back(fl[i] & 1);
                if (!(fl[i] & 1) && !(fl[j] & 1)) { px_.push_back((X[i] + X[j]) * .5f); py_.push_back((Y[i] + Y[j]) * .5f); on.push_back(true); }
            }
            int m = (int)px_.size(), st0 = 0; while (st0 < m && !on[st0]) st0++; if (st0 == m) { s = e + 1; continue; }
            float cx = px_[st0], cy = py_[st0];
            for (int k = 1; k <= m; k++) {
                int i = (st0 + k) % m;
                if (on[i]) { E.push_back({ cx, cy, px_[i], py_[i] }); cx = px_[i]; cy = py_[i]; continue; }
                int j = (i + 1) % m; float qx = px_[i], qy = py_[i], ex = px_[j], ey = py_[j];
                for (int t = 1; t <= 4; t++) { float u = t / 4.f, a = (1 - u) * (1 - u), b = 2 * u * (1 - u), cc = u * u; float nx = a * cx + b * qx + cc * ex, ny = a * cy + b * qy + cc * ey; E.push_back({ cx, cy, nx, ny }); cx = nx; cy = ny; }
                k++;
            }
            s = e + 1;
        }
    };
    // the pixel unit: gcd of every coordinate and advance among the printable glyphs
    auto gcd = [](int a, int b) { a = abs(a); b = abs(b); while (b) { int t = a % b; a = b; b = t; } return a; };
    int unit = 0; std::vector<Ed> E[95]; int advU[95];
    for (int c = 0; c < 95; c++) {
        int g = gidOf((u32)(c + 32)); outline(g, 0, 0, E[c], 0);
        advU[c] = (int)u16_(hmtx + 4 * (g < nhm ? g : nhm - 1));
        unit = gcd(unit, advU[c]);
        for (auto& e : E[c]) { unit = gcd(unit, (int)e.x0); unit = gcd(unit, (int)e.y0); unit = gcd(unit, (int)e.x1); unit = gcd(unit, (int)e.y1); }
    }
    LOG("ttf: upem %d ascender %d glyphs %d pixel unit %d (%.2f px per em)", upem, asc, ng, unit, unit ? (float)upem / unit : 0.f);    // fonts exported from pixel editors often use a fractional grid (2048 / 5 = 409.6): find the smallest
    // pixels-per-em where every coordinate lands within a couple of units of a pixel line
    float u = 0;
    // candidates: em / k, then ascender / k (DePixelSchmal: 1000-unit em, 908 ascender = 8 pixels of 113.5)
    for (int k = 1; k <= 80 && u == 0; k++) {
        float cand = k <= 40 ? (float)upem / k : (float)asc / (k - 40); bool ok = cand > 4;
        auto near_ = [&](float v) { float q = v / cand; return fabsf(q - roundf(q)) * cand <= 2.5f; };
        for (int c = 0; c < 95 && ok; c++) { ok = near_((float)advU[c]); for (auto& e : E[c]) if (!near_(e.x0) || !near_(e.y0)) { ok = false; break; } }
        if (ok) u = cand;
    }
    if (u == 0) {
        for (int c : { 'H' - 32, 'i' - 32, 'o' - 32 }) { std::string s; for (auto& e : E[c]) s += fmt("(%g,%g) ", e.x0, e.y0); LOG("ttf: glyph %c adv %d: %s", c + 32, advU[c], s.substr(0, 400).c_str()); }
        LOG("ttf: no clean pixel grid, falling back to GDI"); return false;
    }
    unit = (int)lroundf(u);
    int ascPx = (int)ceilf(asc / u - .01f);
    memset(&g_pf, 0, sizeof g_pf);
    for (int c = 0; c < 95; c++) {
        g_pf.adv[c] = tmin((int)lroundf(advU[c] / u), 32);
        for (int r = 0; r < 32; r++) {
            float sy = (ascPx - r - .5f) * u; u32 m = 0;
            for (int i = 0; i < 32; i++) {
                float sx = (i + .5f) * u; int wnd = 0;
                for (auto& e : E[c]) {
                    if ((e.y0 <= sy) == (e.y1 <= sy)) continue;
                    float t = (sy - e.y0) / (e.y1 - e.y0), xx = e.x0 + t * (e.x1 - e.x0);
                    if (xx > sx) wnd += e.y1 > e.y0 ? 1 : -1;
                }
                if (wnd) m |= 1u << i;
            }
            g_pf.rows[c][r] = m; if (m) g_pf.h = tmax(g_pf.h, r + 1);
        }
    }
    int t; glyphRows('H', t); g_pf.top = t < 99 ? t : 0;
    g_pf.det = glyphRows('H', t) > 0;
    LOG("ttf: em is %.0f pixels, H is %d rows", upem / u, glyphRows('H', t));
    return g_pf.det;
}
static void loadFont() {
    const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF;
    if (N > 12 && ttfPixels(d, N)) { int t; g_pf.capH = glyphRows('H', t); g_pf.xH = glyphRows('x', t); LOG("font: DePixelSchmal from its own outlines (h %d, cap top %d, cap height %d, x height %d, adv H %d, adv i %d)", g_pf.h, g_pf.top, g_pf.capH, g_pf.xH, g_pf.adv['H' - 32], g_pf.adv['i' - 32]); return; }
    wchar_t face[64] = { 0 };
    if (N > 12) {
        auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
        auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
        u32 nt = be16(4);
        for (u32 i = 0; i < nt; i++) {
            size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue;
            size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
            for (u32 k = 0; k < cnt; k++) {
                size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10);
                if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
                if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
                else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; }
            }
        }
    }
    DWORD nf = 0;
    g_pf.det = false;
    if (face[0] && AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) {
        // find the pixel size whose 'H' is exactly 6 rows (the font's design size), else the closest one
        int best = -1, bestD = 99;
        for (int s = 4; s <= 24; s++) { if (!rasterFont(face, s)) continue; int t; int d = abs(glyphRows('H', t) - 6); if (d < bestD) { bestD = d; best = s; } if (!d) break; }
        if (best > 0) g_pf.det = rasterFont(face, best);
        LOG("font: 8-bit-hud rasterised at %dpx", best);
    }
    if (!g_pf.det) rasterFont(L"Courier New", 10);
    int t; g_pf.capH = glyphRows('H', t); g_pf.xH = glyphRows('x', t);
    LOG("font: %s (h %d, cap top %d, cap height %d, x height %d, adv H %d, adv i %d)", g_pf.det ? "8-bit-hud" : "Courier New fallback", g_pf.h, g_pf.top, g_pf.capH, g_pf.xH, g_pf.adv['H' - 32], g_pf.adv['i' - 32]);
}

// ---- proper capitalisation, applied to everything drawn (so the game's strings can stay plain) ----
// Capitalises the first letter of a string, of every sentence (after . ! ? :) and of each line, the
// word "i", and writes short game abbreviations (hp, mp, xp, lf, afk) in full capitals.
// A string starting with '\x01' is a wrapped continuation line: its first letter is left alone.
static const char* capText(const char* s) {
    static std::string out; out.assign(s);
    bool start = true;
    if (!out.empty() && out[0] == '\x01') start = false;
    size_t n = out.size();
    for (size_t i = 0; i < n; i++) {
        char c = out[i];
        if (c == '\n') { start = true; continue; }
        if (isalpha((u8)c)) {
            size_t j = i; while (j < n && (isalpha((u8)out[j]) || out[j] == '\'')) j++;
            std::string wd = out.substr(i, j - i);
            bool prevAl = i > 0 && isalnum((u8)out[i - 1]) && !isdigit((u8)out[i - 1]);
            if (!prevAl) {
                if (wd == "hp" || wd == "mp" || wd == "xp" || wd == "lf" || wd == "afk" || wd == "ui") for (size_t k = i; k < j; k++) out[k] = (char)toupper((u8)out[k]);
                else if (wd == "i" || wd.rfind("i'", 0) == 0) out[i] = 'I';
                else if (start) out[i] = (char)toupper((u8)out[i]);
            }
            start = false; i = j - 1; continue;
        }
        if (isdigit((u8)c)) { start = false; continue; }
        if ((c == '.' || c == '!' || c == '?' || c == ':') && i + 1 < n && out[i + 1] == ' ') start = true;
    }
    return out.c_str();
}
static int textW(const char* s) { s = capText(s); int w = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c >= 0 && c < 95) w += g_pf.adv[c]; } return w; }
static int textW(const std::string& s) { return textW(s.c_str()); }

// ---- the second font: goochie's Alkhemikal, for the start button ----
static const u8 FONT_ALK[] = {
#include "font_alk.inc"
};
static PixFont g_pfAlk; static bool g_alkOk = false;
// loads it through the same TTF reader (which fills g_pf), keeping the main font as it was
static void loadAlkFont() {
    if (sizeof FONT_ALK <= 12) { LOG("font: no Alkhemikal baked in"); return; }
    PixFont keep = g_pf;
    g_alkOk = ttfPixels(FONT_ALK, sizeof FONT_ALK);
    if (g_alkOk) { int t; g_pf.capH = glyphRows('H', t); g_pfAlk = g_pf; LOG("font: Alkhemikal (h %d, cap top %d, cap height %d, adv H %d)", g_pfAlk.h, g_pfAlk.top, g_pfAlk.capH, g_pfAlk.adv['H' - 32]); }
    else LOG("font: Alkhemikal could not be read, the start button keeps the main font");
    g_pf = keep;
}
static int textWAlk(const char* s) { if (!g_alkOk) return textW(s); s = capText(s); int w = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c >= 0 && c < 95) w += g_pfAlk.adv[c]; } return w; }
// draws with Alkhemikal; y is the top of its capitals
static int textAlk(int x, int y, const char* s, u32 col) {
    std::string capped = capText(s); s = capped.c_str();
    const PixFont& F = g_alkOk ? g_pfAlk : g_pf; int oy = y - F.top;
    for (; *s; s++) {
        int c = (u8)*s - 32; if (c < 0 || c >= 95) continue;
        for (int r = 0; r < F.h; r++) { u32 m = F.rows[c][r]; for (int i = 0; i < 32 && (m >> i); i++) if (m >> i & 1) px(x + i, oy + r, col); }
        x += F.adv[c];
    }
    return x;
}
// y is the top of a line; capitals sit on rows y+3..y+8 (centred where the old 8px font sat)
static int text(int x, int y, const char* s, u32 col) {
    int oy = y + 3 - g_pf.top;
    std::string capped = capText(s); s = capped.c_str();
    for (; *s; s++) {
        int c = (u8)*s - 32; if (c < 0 || c >= 95) continue;
        for (int r = 0; r < g_pf.h; r++) { u32 m = g_pf.rows[c][r]; for (int i = 0; i < 32 && (m >> i); i++) if (m >> i & 1) px(x + i, oy + r, col); }
        x += g_pf.adv[c];
    }
    return x;
}
static int text(int x, int y, const std::string& s, u32 col) { return text(x, y, s.c_str(), col); }
// a half-size (8px) icon for a line of text at y, its drawn pixels centred on the capitals
static void iconForText(int spr, int x, int y, u32 col) {
    if (spr < 0 || spr >= SPR_N) return;
    int t = 99, b = -1;
    for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
        int n = (SPR[spr][r * 2] >> (c * 2) & 1) + (SPR[spr][r * 2] >> (c * 2 + 1) & 1) + (SPR[spr][r * 2 + 1] >> (c * 2) & 1) + (SPR[spr][r * 2 + 1] >> (c * 2 + 1) & 1);
        if (n >= 2) { t = tmin(t, r); b = tmax(b, r); }
    }
    if (b < 0) return;
    int capH = g_pf.capH > 0 ? g_pf.capH : 8;
    int sy = (2 * (y + 3) + capH - 1 - (t + b) + 1) / 2;   // ink centre = cap centre (rounded down the page)
    sprite(spr, x, sy, col, true);
}
static int textR(int xr, int y, const std::string& s, u32 col) { return text(xr - textW(s), y, s, col); }
static int textC(int xc, int y, const std::string& s, u32 col) { return text(xc - textW(s) / 2, y, s, col); }
static std::string fitText(std::string s, int w) {
    if (textW(s) <= w) return s;
    while (!s.empty() && textW(s + "..") > w) s.pop_back();
    return s + "..";
}
static std::vector<std::string> wrapText(const std::string& s, int w) {
    std::vector<std::string> out; std::string line, word;
    // a line that only exists because the previous one was too long starts with '\x01' (no capital)
    auto push = [&]() { if (!word.empty()) { std::string t = line.empty() ? word : line + " " + word; if (textW(t) > w && !line.empty() && line != "\x01") { out.push_back(line); line = "\x01" + word; } else line = line == "\x01" ? line + word : t; word.clear(); } };
    for (char c : s) { if (c == ' ') push(); else if (c == '\n') { push(); out.push_back(line); line.clear(); } else word += c; }
    push(); if (!line.empty()) out.push_back(line);
    while (!out.empty()) { bool cut = false; for (auto& l : out) if (textW(l) > w) { l = fitText(l, w); cut = true; } if (!cut) break; }
    return out;
}

// ---- PNG writer (stored deflate) for --shots ----
static u32 crcT[256];
static u32 crc32b(u32 c, const u8* p, size_t n) {
    if (!crcT[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcT[i] = k; }
    c = ~c; for (size_t i = 0; i < n; i++) c = crcT[(c ^ p[i]) & 255] ^ (c >> 8); return ~c;
}
static void be32p(std::vector<u8>& v, u32 x) { v.push_back(x >> 24); v.push_back(x >> 16); v.push_back(x >> 8); v.push_back(x); }
static void pngChunk(FILE* f, const char* t, const std::vector<u8>& d) {
    std::vector<u8> b; be32p(b, (u32)d.size()); b.insert(b.end(), t, t + 4); b.insert(b.end(), d.begin(), d.end());
    u32 c = crc32b(0, b.data() + 4, b.size() - 4); be32p(b, c); fwrite(b.data(), 1, b.size(), f);
}
// writes FB (or a region of it, scaled up by k for inspecting pixels)
static void writePNG(const char* path, int rx = 0, int ry = 0, int rw = W, int rh = H, int k = 1) {
    FILE* f = fopen(path, "wb"); if (!f) return;
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    int ow = rw * k, oh = rh * k;
    std::vector<u8> hdr; be32p(hdr, ow); be32p(hdr, oh); hdr.push_back(8); hdr.push_back(2); hdr.push_back(0); hdr.push_back(0); hdr.push_back(0);
    pngChunk(f, "IHDR", hdr);
    std::vector<u8> raw; raw.reserve((ow * 3 + 1) * oh);
    for (int y = 0; y < oh; y++) { raw.push_back(0); for (int x = 0; x < ow; x++) { u32 c = FB[(ry + y / k) * W + rx + x / k]; raw.push_back(c & 255); raw.push_back(c >> 8 & 255); raw.push_back(c >> 16 & 255); } }
    std::vector<u8> z; z.push_back(0x78); z.push_back(0x01);
    size_t pos = 0; u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (pos < raw.size()) {
        size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n == raw.size();
        z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n;
    }
    be32p(z, b << 16 | a);
    pngChunk(f, "IDAT", z); pngChunk(f, "IEND", {}); fclose(f);
}
