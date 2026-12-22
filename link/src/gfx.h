#pragma once
// Software drawing. The game draws 256x144, the editor 640x360, both into the top left of FB (0xRRGGBB).
#include "swap.h"
static const int GW = 256, GH = 144, W = 640, H = 360;
static const int BAR = 16, PH = GH - BAR;              // the status bar on top and the world under it: 16 x 8 tiles
static u32 FB[W * H];
static int g_vw = GW, g_vh = GH;                       // the part of FB that is shown
static int CX0 = 0, CY0 = 0, CX1 = GW, CY1 = GH;       // clip box
struct Clip { int a, b, c, d; Clip(int x, int y, int w, int h) : a(CX0), b(CY0), c(CX1), d(CY1) { CX0 = tmax(CX0, x); CY0 = tmax(CY0, y); CX1 = tmin(CX1, x + w); CY1 = tmin(CY1, y + h); } ~Clip() { CX0 = a; CY0 = b; CX1 = c; CY1 = d; } };

static inline void dot(int x, int y, u32 c) { if (x >= CX0 && y >= CY0 && x < CX1 && y < CY1) FB[y * W + x] = c; }
static void fill(int x, int y, int w, int h, u32 c) { int x0 = tmax(x, CX0), y0 = tmax(y, CY0), x1 = tmin(x + w, CX1), y1 = tmin(y + h, CY1); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) FB[j * W + i] = c; }
static void box(int x, int y, int w, int h, u32 c) { fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c); fill(x, y, 1, h, c); fill(x + w - 1, y, 1, h, c); }
static u32 mix(u32 a, u32 b, int t) { u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (((a >> s & 255) * (256 - t) + (b >> s & 255) * t) >> 8) << s; return o; }   // t 0..256
static void tint(int x, int y, int w, int h, u32 c, int t) { int x0 = tmax(x, CX0), y0 = tmax(y, CY0), x1 = tmin(x + w, CX1), y1 = tmin(y + h, CY1); for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) FB[j * W + i] = mix(FB[j * W + i], c, t); }

// ---- text ----
// the game uses the font's own 8 px cells; the editor sets letters by their real width so more fits
static int g_gx[256], g_gw[256];
static void initFont() { for (int c = 0; c < 256; c++) { int l = 8, r = -1; for (int y = 0; y < 9; y++) for (int x = 0; x < 8; x++) if (g_font.rows[c][y] >> (7 - x) & 1) { l = tmin(l, x); r = tmax(r, x); } if (r < 0) { g_gx[c] = 0; g_gw[c] = 3; } else { g_gx[c] = l; g_gw[c] = r - l + 1; } } }
static void glyph(int c, int x, int y, u32 col) { for (int j = 0; j < 9; j++) { u8 r = g_font.rows[c & 255][j]; if (r) for (int i = 0; i < 8; i++) if (r >> (7 - i) & 1) dot(x + i, y + j, col); } }
static void text8(int x, int y, const std::string& s, u32 c) { for (unsigned char ch : s) { glyph(ch, x, y, c); x += 8; } }
static int textW(const std::string& s) { int w = 0; for (unsigned char c : s) w += g_gw[c] + 1; return w; }
static void text(int x, int y, const std::string& s, u32 c) { for (unsigned char ch : s) { glyph(ch, x - g_gx[ch], y, c); x += g_gw[ch] + 1; } }
static std::string fitText(std::string s, int w) { if (textW(s) <= w) return s; while (!s.empty() && textW(s) + 5 > w) s.pop_back(); return s + ".."; }

// ---- tiles ----
static std::vector<int> g_animOf; static std::vector<u8> g_animPh;
static void buildAnims() {
    g_animOf.assign(TILE_N, -1); g_animPh.assign(TILE_N, 0);
    auto cols = [](int t) { for (int s = SHEET_N - 1; s >= 0; s--) if (t >= SHEETS[s].first) return SHEETS[s].cols; return 1; };
    for (size_t a = 0; a < P.anims.size(); a++) { const TileAnim& A = P.anims[a]; int c = cols(A.first); for (int f = 0; f < A.frames; f++) for (int y = 0; y < A.h; y++) for (int x = 0; x < A.w; x++) { int t = A.first + f * A.step + y * c + x; if (t > 0 && t < TILE_N) { g_animOf[t] = (int)a; g_animPh[t] = (u8)f; } } }
}
static int animTile(int t) {
    if (t <= 0 || t >= TILE_N || g_animOf[t] < 0) return t;
    const TileAnim& A = P.anims[g_animOf[t]]; int ph = g_animPh[t], f = (int)((g_tick / A.delay + ph) % A.frames), n = t + (f - ph) * A.step; return n > 0 && n < TILE_N ? n : t;
}
// an 8x8 tile at k times its size
static void drawPx(const u8* px, const Pal& p, int x, int y, int fl, int k = 1) {
    if (x >= CX1 || y >= CY1 || x + 8 * k <= CX0 || y + 8 * k <= CY0) return;
    u32 pc[4]; for (int i = 0; i < 4; i++) pc[i] = swapArt(p.c[i]);
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) {
        int v = px[(fl & F_FLIPY ? 7 - j : j) * 8 + (fl & F_FLIPX ? 7 - i : i)];
        if (!v || (v == 1 && fl & F_KEY)) continue;
        if (k == 1) dot(x + i, y + j, pc[v - 1]); else fill(x + i * k, y + j * k, k, k, pc[v - 1]);
    }
}
static void drawCell(const Cell& c, int x, int y, int k = 1, bool anim = true) {
    if (!c.t) return; const Tile& t = P.tiles[anim ? animTile(c.t) : c.t]; drawPx(t.px, P.pals[c.pal ? c.pal - 1 : t.pal], x, y, c.fl, k);
}
static void drawLayer(const Room& r, int l, int ox, int oy, int k = 1) {
    int s = 8 * k, x0 = tmax(0, (CX0 - ox) / s), y0 = tmax(0, (CY0 - oy) / s), x1 = tmin(r.w, (CX1 - ox + s - 1) / s), y1 = tmin(r.h, (CY1 - oy + s - 1) / s);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) drawCell(r.L[l][(size_t)y * r.w + x], ox + x * s, oy + y * s, k);
}
// x,y is where the sprite's origin goes; flash swaps every colour for one
static void drawSprite(int id, int frame, int x, int y, int k = 1, int pal = 0, u32 flash = 0) {
    if (id < 0 || id >= (int)P.sprites.size()) return;
    const Sprite& s = P.sprites[id]; if (s.frames < 1) return; frame = tclamp(frame, 0, s.frames - 1);
    Pal f; if (flash) for (u32& c : f.c) c = flash;
    for (int j = 0; j < s.fh; j++) for (int i = 0; i < s.fw; i++) { const SCell& c = s.at(frame, i, j); drawPx(c.px, flash ? f : P.pals[pal ? pal - 1 : c.pal], x + (i * 8 - s.ox) * k, y + (j * 8 - s.oy) * k, 0, k); }
}
static int animFrame(const Sprite& s, int t) { int f = t / tmax(1, s.delay); return s.loop ? f % s.frames : tmin(f, s.frames - 1); }

// ---- goochie's frames as stretchy boxes. Heights and widths of 16 more than a multiple of 16 keep the patterns whole ----
struct BoxInk { u32 bg, fg; bool dark; };   // the color inside the box, the one to write in, and whether the inside is the darker
static int lumOf(u32 c) { return (int)(c >> 16 & 255) * 3 + (int)(c >> 8 & 255) * 6 + (int)(c & 255); }
static BoxInk frameBox(int x, int y, int w, int h, int id) {
    bool flip = P.set.frameFlip > .5f; if (id == FRAME_FX) { id = FRAME_FXOF; flip ^= g_tick >> 4 & 1; }
    u32 paper = (u32)P.set.paper, ink = (u32)P.set.ink; if (flip) { u32 t = paper; paper = ink; ink = t; }
    const Frame& f = g_font.frames[tclamp(id, 0, FRAME_N - 1)]; int n = f.n, c = f.c, m = n - 2 * c; if (m < 1) return { paper, ink, false };
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int sx = i < c ? i : i >= w - c ? n - (w - i) : c + (i - c) % m, sy = j < c ? j : j >= h - c ? n - (h - j) : c + (j - c) % m;
        int v = f.px[(size_t)sy * n + sx]; if (v) dot(x + i, y + j, v == 1 ? paper : ink);
    }
    BoxInk b = { f.dark ? ink : paper, f.dark ? paper : ink, false }; b.dark = lumOf(b.bg) < lumOf(b.fg); return b;
}

// ---- PNG writer (stored deflate) for --shots ----
static u32 crcT[256];
static u32 crc32b(const u8* p, size_t n) { if (!crcT[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcT[i] = k; } u32 c = ~0u; for (size_t i = 0; i < n; i++) c = crcT[(c ^ p[i]) & 255] ^ (c >> 8); return ~c; }
static void writePNG(const std::string& path, int w, int h, int k) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
    auto be = [](std::vector<u8>& v, u32 x) { v.push_back(x >> 24); v.push_back(x >> 16); v.push_back(x >> 8); v.push_back(x); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { std::vector<u8> b; be(b, (u32)d.size()); b.insert(b.end(), t, t + 4); b.insert(b.end(), d.begin(), d.end()); be(b, crc32b(b.data() + 4, b.size() - 4)); fwrite(b.data(), 1, b.size(), f); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<u8> hd; be(hd, w * k); be(hd, h * k); hd.insert(hd.end(), { 8, 2, 0, 0, 0 }); chunk("IHDR", hd);
    std::vector<u8> raw; for (int y = 0; y < h * k; y++) { raw.push_back(0); for (int x = 0; x < w * k; x++) { u32 c = FB[(y / k) * W + x / k]; raw.push_back(c >> 16); raw.push_back(c >> 8); raw.push_back(c); } }
    std::vector<u8> z = { 0x78, 1 }; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (size_t p = 0; p < raw.size();) { size_t n = tmin<size_t>(65535, raw.size() - p); z.push_back(p + n == raw.size()); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + p, raw.begin() + p + n); p += n; }
    be(z, b << 16 | a); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
