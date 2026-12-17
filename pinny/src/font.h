// "Highwaist": pinny's own hand-drawn 5x7 pixel font. Its trademark is the raised waist: the crossbars of A, B, E,
// F, H, P, R, S, 2, 3, 4, 5, 6 and 8 sit on the third row instead of the middle, which gives the lettering a tall,
// leggy, slightly art-deco look on the dot-matrix display. Corners are clipped (chamfered) on the round letters.
// Used for the DMD, the painted playfield text, the neon backboard sign and the HUD.
#pragma once

struct GlyphDef { char c; const char* r[7]; };
static const GlyphDef kGlyphs[] = {
  {'A', {".###.", "#...#", "#####", "#...#", "#...#", "#...#", "#...#"}},
  {'B', {"####.", "#...#", "####.", "#...#", "#...#", "#...#", "####."}},
  {'C', {".####", "#....", "#....", "#....", "#....", "#....", ".####"}},
  {'D', {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."}},
  {'E', {"#####", "#....", "####.", "#....", "#....", "#....", "#####"}},
  {'F', {"#####", "#....", "####.", "#....", "#....", "#....", "#...."}},
  {'G', {".####", "#....", "#....", "#..##", "#...#", "#...#", ".###."}},
  {'H', {"#...#", "#...#", "#####", "#...#", "#...#", "#...#", "#...#"}},
  {'I', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####"}},
  {'J', {"..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."}},
  {'K', {"#...#", "#..#.", "###..", "#..#.", "#...#", "#...#", "#...#"}},
  {'L', {"#....", "#....", "#....", "#....", "#....", "#....", "#####"}},
  {'M', {"#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#", "#...#"}},
  {'N', {"#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"}},
  {'O', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
  {'P', {"####.", "#...#", "####.", "#....", "#....", "#....", "#...."}},
  {'Q', {".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"}},
  {'R', {"####.", "#...#", "####.", "#..#.", "#...#", "#...#", "#...#"}},
  {'S', {".####", "#....", ".###.", "....#", "....#", "....#", "####."}},
  {'T', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
  {'U', {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
  {'V', {"#...#", "#...#", "#...#", "#...#", ".#.#.", ".#.#.", "..#.."}},
  {'W', {"#...#", "#...#", "#...#", "#...#", "#.#.#", "##.##", "#...#"}},
  {'X', {"#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"}},
  {'Y', {"#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."}},
  {'Z', {"#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"}},
  {'0', {".###.", "#..##", "#.#.#", "#.#.#", "##..#", "#...#", ".###."}},
  {'1', {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."}},
  {'2', {".###.", "#...#", ".###.", "#....", "#....", "#....", "#####"}},
  {'3', {"####.", "....#", ".###.", "....#", "....#", "....#", "####."}},
  {'4', {"#...#", "#...#", "#####", "....#", "....#", "....#", "....#"}},
  {'5', {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."}},
  {'6', {".###.", "#....", "####.", "#...#", "#...#", "#...#", ".###."}},
  {'7', {"#####", "....#", "...#.", "..#..", "..#..", "..#..", "..#.."}},
  {'8', {".###.", "#...#", ".###.", "#...#", "#...#", "#...#", ".###."}},
  {'9', {".###.", "#...#", "#...#", ".####", "....#", "....#", ".###."}},
  {'!', {"..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."}},
  {'.', {".....", ".....", ".....", ".....", ".....", ".....", "..#.."}},
  {',', {".....", ".....", ".....", ".....", ".....", "..#..", ".#..."}},
  {':', {".....", "..#..", ".....", ".....", ".....", "..#..", "....."}},
  {'-', {".....", ".....", ".....", ".###.", ".....", ".....", "....."}},
  {'\'', {"..#..", "..#..", ".....", ".....", ".....", ".....", "....."}},
  {'?', {".###.", "#...#", "...#.", "..#..", "..#..", ".....", "..#.."}},
  {'/', {"....#", "...#.", "...#.", "..#..", ".#...", ".#...", "#...."}},
  {'+', {".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."}},
  {'%', {"##..#", "##.#.", "...#.", "..#..", ".#...", ".#.##", "#..##"}},
  {'x', {".....", ".....", "#...#", ".#.#.", "..#..", ".#.#.", "#...#"}},
  {'<', {"...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."}},
  {'>', {".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."}},
  {'*', {".....", "#.#.#", ".###.", "#####", ".###.", "#.#.#", "....."}},
  {'=', {".....", ".....", "#####", ".....", "#####", ".....", "....."}},
  {'(', {"...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."}},
  {')', {".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."}},
  {'#', {".#.#.", "#####", ".#.#.", ".#.#.", ".#.#.", "#####", ".#.#."}},
};
static uint8_t gGlyph[128][7];  // 5 bits per row, bit 4 = leftmost column
static void fontInit() {
  memset(gGlyph, 0, sizeof gGlyph);
  for (auto& g : kGlyphs)
    for (int y = 0; y < 7; y++) {
      uint8_t b = 0;
      for (int x = 0; x < 5; x++) if (g.r[y][x] == '#') b |= (uint8_t)(16 >> x);
      gGlyph[(int)g.c][y] = b;
    }
  for (int c = 'a'; c <= 'z'; c++) if (c != 'x') memcpy(gGlyph[c], gGlyph[c - 32], 7);
}
static inline bool glyphPix(char c, int x, int y) {
  unsigned uc = (unsigned char)c;
  if (uc >= 128 || x < 0 || x > 4 || y < 0 || y > 6) return false;
  return (gGlyph[uc][y] >> (4 - x)) & 1;
}
static int textW(const char* s) { int n = (int)strlen(s); return n ? n * 6 - 1 : 0; }

static std::string commas(long long v) {
  char b[32]; snprintf(b, sizeof b, "%lld", v < 0 ? -v : v);
  std::string s = b, o;
  int n = (int)s.size();
  for (int i = 0; i < n; i++) { o += s[i]; if ((n - 1 - i) % 3 == 0 && i < n - 1) o += ','; }
  return o;
}

// ---- dot matrix display: 128 x 32 dots, 16 brightness levels ------------------------------------------------------
static const int DW = 128, DH = 32;
static uint8_t gDmd[DH][DW];
static void dClear() { memset(gDmd, 0, sizeof gDmd); }
static inline void dPix(int x, int y, int v) {
  if (x < 0 || y < 0 || x >= DW || y >= DH) return;
  if (v > gDmd[y][x]) gDmd[y][x] = (uint8_t)(v > 15 ? 15 : v);
}
static inline void dSet(int x, int y, int v) {
  if (x < 0 || y < 0 || x >= DW || y >= DH) return;
  gDmd[y][x] = (uint8_t)clampf((float)v, 0, 15);
}
static void dRect(int x, int y, int w, int h, int v) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dPix(x + i, y + j, v); }
static void dFrame(int x, int y, int w, int h, int v) {
  for (int i = 0; i < w; i++) { dPix(x + i, y, v); dPix(x + i, y + h - 1, v); }
  for (int j = 0; j < h; j++) { dPix(x, y + j, v); dPix(x + w - 1, y + j, v); }
}
static void dLine(int x0, int y0, int x1, int y1, int v) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (int k = 0; k < 400; k++) {
    dPix(x0, y0, v);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}
// text at scale s; align -1 left, 0 centred, 1 right on x. Scaled text gets a dimmer one-dot shadow edge on the
// right and bottom so big letters read as embossed.
static void dText(int x, int y, const char* s, int sc, int v, int align = 0) {
  int w = textW(s) * sc;
  if (align == 0) x -= w / 2; else if (align > 0) x -= w;
  for (int i = 0; s[i]; i++) {
    int gx = x + i * 6 * sc;
    for (int py = 0; py < 7; py++)
      for (int px = 0; px < 5; px++)
        if (glyphPix(s[i], px, py))
          for (int a = 0; a < sc; a++)
            for (int b = 0; b < sc; b++) {
              int vv = v;
              if (sc > 1 && (a == sc - 1 || b == sc - 1) && !glyphPix(s[i], px + (a == sc - 1), py + (b == sc - 1))) vv = v * 2 / 3;
              dPix(gx + px * sc + a, y + py * sc + b, vv);
            }
  }
}

// ---- HUD text drawn as little quads ---------------------------------------------------------------------------------
// glossy two-tone fill (top colour on the upper rows, bottom colour lower) with a dark drop shadow; px = pixel size
static void uiText(float x, float y, const char* s, float px, Col top, Col bot, int align = -1, bool shadow = true) {
  float w = textW(s) * px;
  if (align == 0) x -= w / 2; else if (align > 0) x -= w;
  x = floorf(x); y = floorf(y);
  for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
    float ox = pass == 0 ? maxf(1, floorf(px * 0.5f)) : 0, oy = ox;
    for (int i = 0; s[i]; i++)
      for (int py = 0; py < 7; py++)
        for (int pxl = 0; pxl < 5; pxl++)
          if (glyphPix(s[i], pxl, py)) {
            Col c = pass == 0 ? col(0, 0, 0, 0.75f * top.a) : (py < 3 ? top : bot);
            if (pass == 1 && py == 0) c = col(minf(1, top.r * 1.3f + 0.25f), minf(1, top.g * 1.3f + 0.25f), minf(1, top.b * 1.3f + 0.25f), top.a);
            uiRect(x + (i * 6 + pxl) * px + ox, y + py * px + oy, px, px, c);
          }
  }
}
