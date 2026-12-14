// Vertex lists for every pass, plus the texture atlas (GDI-rendered font + procedural sprites).
#pragma once
#include "base.h"

// One vertex format for everything. uv.x < 0 = untextured; normal of length 0 = unlit;
// colour alpha < 0 = additive (glow), |alpha| is the strength.
struct Vtx { float p[3]; float n[3]; float uv[2]; float c[4]; };

static std::vector<Vtx> VOp;      // opaque world (depth write)
static std::vector<Vtx> VTr;      // transparent / additive world (depth test, no write)
static std::vector<Vtx> VUi;      // screen space, pixels
static std::vector<Vtx> TV;       // terrain vertices
static std::vector<uint32_t> TI;  // terrain indices
static uint32_t g_terrainVersion = 1;

static const int ATLAS = 512;
static std::vector<uint8_t> g_atlas;  // RGBA
static float g_glyphAdv[96];
static const float FONT_PX = 28.0f;

struct Spr { float u0, v0, u1, v1; };
static Spr sprRect(int x, int y, int w, int h) { return {x / (float)ATLAS, y / (float)ATLAS, (x + w) / (float)ATLAS, (y + h) / (float)ATLAS}; }
static const Spr SPR_FIRE = sprRect(0, 192, 64, 64);
static const Spr SPR_GLOW = sprRect(64, 192, 64, 64);
static const Spr SPR_ROCK = sprRect(128, 192, 64, 64);
static const Spr SPR_SMOKE = sprRect(192, 192, 64, 64);
static const Spr SPR_WIZ = sprRect(256, 192, 64, 128);
static const Spr SPR_ROBE = sprRect(320, 192, 64, 128);
static const Spr SPR_RING = sprRect(384, 192, 64, 64);
static const Spr SPR_STAR = sprRect(448, 192, 64, 64);
static const Spr SPR_SHEEP0 = sprRect(0, 320, 64, 64);   // side view facing right, two walk frames
static const Spr SPR_SHEEP1 = sprRect(64, 320, 64, 64);
static const Spr SPR_BALL = sprRect(128, 320, 64, 64);    // white shaded sphere, tinted by owner
static const Spr SPR_NONE = {-1, -1, -1, -1};

static inline void pushV(std::vector<Vtx>& L, V3 p, V3 n, float u, float v, Col c) {
  Vtx x = {{p.x, p.y, p.z}, {n.x, n.y, n.z}, {u, v}, {c.r, c.g, c.b, c.a}};
  L.push_back(x);
}
static void tri(std::vector<Vtx>& L, V3 a, V3 b, V3 c, Col col, bool lit = true) {
  V3 n = lit ? norm(cross(b - a, c - a)) : v3(0, 0, 0);
  pushV(L, a, n, -1, -1, col); pushV(L, b, n, -1, -1, col); pushV(L, c, n, -1, -1, col);
}
static void quad(std::vector<Vtx>& L, V3 a, V3 b, V3 c, V3 d, Col col, bool lit = true) { tri(L, a, b, c, col, lit); tri(L, a, c, d, col, lit); }
// textured quad from centre + half axes
static void spriteQuad(std::vector<Vtx>& L, V3 c, V3 rx, V3 uy, const Spr& s, Col col) {
  V3 n = v3(0, 0, 0);
  V3 p0 = c - rx + uy, p1 = c + rx + uy, p2 = c + rx - uy, p3 = c - rx - uy;
  pushV(L, p0, n, s.u0, s.v0, col); pushV(L, p1, n, s.u1, s.v0, col); pushV(L, p2, n, s.u1, s.v1, col);
  pushV(L, p0, n, s.u0, s.v0, col); pushV(L, p2, n, s.u1, s.v1, col); pushV(L, p3, n, s.u0, s.v1, col);
}

// ---- screen space ----
static void uiQuad(float x, float y, float w, float h, const Spr& s, Col c) {
  V3 n = v3(0, 0, 0);
  pushV(VUi, v3(x, y, 0), n, s.u0, s.v0, c); pushV(VUi, v3(x + w, y, 0), n, s.u1, s.v0, c); pushV(VUi, v3(x + w, y + h, 0), n, s.u1, s.v1, c);
  pushV(VUi, v3(x, y, 0), n, s.u0, s.v0, c); pushV(VUi, v3(x + w, y + h, 0), n, s.u1, s.v1, c); pushV(VUi, v3(x, y + h, 0), n, s.u0, s.v1, c);
}
static void uiRect(float x, float y, float w, float h, Col c) { uiQuad(x, y, w, h, SPR_NONE, c); }
static void uiFrame(float x, float y, float w, float h, float t, Col c) {
  uiRect(x, y, w, t, c); uiRect(x, y + h - t, w, t, c); uiRect(x, y, t, h, c); uiRect(x + w - t, y, t, h, c);
}
static float textW(const char* s, float size) {
  float w = 0, k = size / FONT_PX;
  for (; *s; s++) { int ch = (unsigned char)*s; if (ch < 32 || ch > 127) ch = '?'; w += g_glyphAdv[ch - 32] * k; }
  return w;
}
static void text(float x, float y, float size, const char* s, Col c, bool shadow = true) {
  float k = size / FONT_PX;
  if (shadow) text(x + 2 * k, y + 2 * k, size, s, rgba(0, 0, 0, c.a * 0.7f), false);
  for (; *s; s++) {
    int ch = (unsigned char)*s; if (ch < 32 || ch > 127) ch = '?';
    int gi = ch - 32;
    if (ch != ' ') uiQuad(x - 2 * k, y - 2 * k, 32 * k, 32 * k, sprRect((gi % 16) * 32, (gi / 16) * 32, 32, 32), c);
    x += g_glyphAdv[gi] * k;
  }
}
static void textC(float cx, float y, float size, const char* s, Col c) { text(cx - textW(s, size) * 0.5f, y, size, s, c); }

// ---- atlas ----
static void apx(int x, int y, float r, float g, float b, float a) {
  if (x < 0 || y < 0 || x >= ATLAS || y >= ATLAS) return;
  uint8_t* p = &g_atlas[(y * ATLAS + x) * 4];
  // simple "over" compositing so layered shapes work
  float da = p[3] / 255.0f, oa = a + da * (1 - a);
  auto mixc = [&](uint8_t d, float s) { return oa > 0 ? (uint8_t)clampf((s * a + d / 255.0f * da * (1 - a)) / oa * 255.0f, 0, 255) : (uint8_t)0; };
  p[0] = mixc(p[0], r); p[1] = mixc(p[1], g); p[2] = mixc(p[2], b); p[3] = (uint8_t)clampf(oa * 255.0f, 0, 255);
}
static void buildFont() {
  int W = 512, H = 192;
  BITMAPINFO bi = {};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
  void* bits = 0;
  HDC dc = CreateCompatibleDC(0);
  HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
  SelectObject(dc, bm);
  memset(bits, 0, W * H * 4);
  HFONT f = CreateFontA(-(int)FONT_PX + 4, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                        ANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
  SelectObject(dc, f);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, RGB(255, 255, 255));
  for (int i = 0; i < 96; i++) {
    char ch = (char)(32 + i);
    SIZE sz; GetTextExtentPoint32A(dc, &ch, 1, &sz);
    g_glyphAdv[i] = (float)sz.cx;
    TextOutA(dc, (i % 16) * 32 + 2, (i / 16) * 32 + 2, &ch, 1);
  }
  GdiFlush();
  uint8_t* px = (uint8_t*)bits;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      uint8_t v = px[(y * W + x) * 4 + 1];
      uint8_t* d = &g_atlas[(y * ATLAS + x) * 4];
      d[0] = d[1] = d[2] = 255; d[3] = v;
    }
  DeleteObject(f); DeleteObject(bm); DeleteDC(dc);
}
static void buildSprites() {
  // fireball: hot core, orange flames, ragged edge
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 64; x++) {
      float dx = (x - 31.5f) / 32, dy = (y - 31.5f) / 32, r = sqrtf(dx * dx + dy * dy);
      float ang = atan2f(dy, dx);
      float edge = 0.78f + 0.14f * sinf(ang * 7) + 0.08f * vnoise(x * 0.3f, y * 0.3f, 5);
      float a = clampf((edge - r) * 5, 0, 1);
      float heat = clampf(1 - r / edge, 0, 1);
      apx(x, 192 + y, 1, clampf(0.25f + heat * 1.1f, 0, 1), clampf(heat * heat * 1.4f - 0.2f, 0, 1), a);
      // glow
      float g = clampf(1 - r, 0, 1);
      apx(64 + x, 192 + y, 1, 1, 1, g * g);
      // rock
      float rr = 0.82f + 0.1f * vnoise(ang * 3 + 10, 1, 9);
      if (r < rr) {
        float sh = clampf(0.55f - dx * 0.35f - dy * 0.35f + 0.25f * vnoise(x * 0.25f, y * 0.25f, 3), 0.1f, 1);
        apx(128 + x, 192 + y, 0.45f * sh, 0.36f * sh, 0.3f * sh, clampf((rr - r) * 12, 0, 1));
      }
      // smoke puff
      float sm = clampf(1 - r * (1.0f + 0.4f * vnoise(x * 0.15f, y * 0.15f, 7)), 0, 1);
      apx(192 + x, 192 + y, 1, 1, 1, sm * sm * 0.9f);
      // ring
      float ring = clampf(1 - fabsf(r - 0.85f) * 14, 0, 1);
      apx(384 + x, 192 + y, 1, 1, 1, ring);
      // star sparkle
      float st = clampf(1 - fabsf(dx) * 8, 0, 1) * clampf(1 - fabsf(dy) * 1.1f, 0, 1) + clampf(1 - fabsf(dy) * 8, 0, 1) * clampf(1 - fabsf(dx) * 1.1f, 0, 1);
      st = clampf(st + clampf(1 - r * 3, 0, 1), 0, 1);
      apx(448 + x, 192 + y, 1, 1, 1, st);
    }
  // wizard: robe + hat mask (tinted by player colour) at x 320, face / beard / staff at x 256
  int RX = 320, BX = 256, Y0 = 192;
  for (int y = 0; y < 128; y++)
    for (int x = 0; x < 64; x++) {
      float fx = x + 0.5f, fy = y + 0.5f;
      // hat cone
      float hw = (fy - 2) / 38.0f * 18;
      bool hat = fy > 2 && fy < 40 && fabsf(fx - 32 + (40 - fy) * 0.12f) < hw;
      bool brim = fy >= 37 && fy < 44 && fabsf(fx - 32) < 26 - (fy - 37) * 0.5f;
      // robe trapezoid with sleeves
      float rw = 13 + (fy - 54) * 0.25f;
      bool robe = fy >= 54 && fy < 124 && fabsf(fx - 32) < rw;
      bool sleeve = fy >= 66 && fy < 82 && fabsf(fx - 32) < 26 - fabsf(fy - 74) * 0.6f;
      if (hat || brim || robe || sleeve) {
        float shade = 0.75f + 0.25f * (1 - fabsf(fx - 32) / 30);
        if (brim) shade *= 0.8f;
        if (robe && ((int)(fy) % 18) < 2) shade *= 0.7f;  // trim bands
        if (hat && fabsf(fy - 34) < 2) shade = 1.15f;
        apx(RX + x, Y0 + y, clampf(shade, 0, 1), clampf(shade, 0, 1), clampf(shade, 0, 1), 1);
        // hat stars (stay white-ish because they're bright)
        if (hat && hashf(x / 4, y / 4, 11) > 0.9f) apx(RX + x, Y0 + y, 1, 1, 1, 1);
      }
      // face
      float fdx = fx - 32, fdy = fy - 49;
      if (fdx * fdx + fdy * fdy < 64) {
        float s = 0.9f - fdy * 0.02f;
        apx(BX + x, Y0 + y, 0.95f * s, 0.75f * s, 0.6f * s, 1);
        if ((fabsf(fdx - 3.5f) < 1.3f || fabsf(fdx + 3.5f) < 1.3f) && fabsf(fdy + 1) < 1.4f) apx(BX + x, Y0 + y, 0.05f, 0.05f, 0.1f, 1);
      }
      // beard
      float bw = 9 - (fy - 52) * 0.3f;
      if (fy > 51 && fy < 82 && fabsf(fx - 32) < bw) {
        float s = 0.85f + 0.15f * vnoise(fx * 0.6f, fy * 0.3f, 4);
        apx(BX + x, Y0 + y, 0.92f * s, 0.92f * s, 0.95f * s, 1);
      }
      // hands
      if ((fx - 8) * (fx - 8) + (fy - 78) * (fy - 78) < 14 || (fx - 56) * (fx - 56) + (fy - 78) * (fy - 78) < 14)
        apx(BX + x, Y0 + y, 0.9f, 0.7f, 0.55f, 1);
      // staff
      if (fabsf(fx - 57) < 1.6f && fy > 24 && fy < 126) apx(BX + x, Y0 + y, 0.45f, 0.28f, 0.12f, 1);
      float odx = fx - 57, ody = fy - 22;
      if (odx * odx + ody * ody < 22) apx(BX + x, Y0 + y, 1, 0.95f, 0.6f, 1);
    }
}
static void buildMobSprites() {
  for (int f = 0; f < 2; f++) {
    int X0 = f * 64, Y0 = 320;
    for (int y = 0; y < 64; y++)
      for (int x = 0; x < 64; x++) {
        float fx = x + 0.5f, fy = y + 0.5f;
        // legs (dark), swinging between frames
        float sw = f ? 3.0f : -3.0f;
        float legs[4] = {20 + sw, 26 - sw, 38 + sw, 44 - sw};
        for (float lx : legs)
          if (fabsf(fx - lx) < 2.2f && fy > 40 && fy < 56) apx(X0 + x, Y0 + y, 0.12f, 0.1f, 0.1f, 1);
        // woolly body: a lumpy ellipse
        float bx = (fx - 31) / 21, by = (fy - 32) / 13;
        float lump = 0.12f * sinf(fx * 0.9f) * sinf(fy * 0.8f);
        if (bx * bx + by * by < 1 + lump) {
          float s = 0.82f + 0.18f * vnoise(fx * 0.4f, fy * 0.4f, 7) - by * 0.08f;
          apx(X0 + x, Y0 + y, s, s, s * 0.96f, 1);
        }
        // head (dark face) at the front, with an ear
        float hx = (fx - 53) / 7.5f, hy = (fy - 28) / 6.5f;
        if (hx * hx + hy * hy < 1) apx(X0 + x, Y0 + y, 0.16f, 0.13f, 0.12f, 1);
        if (fabsf(fx - 49) < 3 && fabsf(fy - 22) < 1.6f) apx(X0 + x, Y0 + y, 0.2f, 0.16f, 0.15f, 1);
        if ((fx - 56) * (fx - 56) + (fy - 26) * (fy - 26) < 1.6f) apx(X0 + x, Y0 + y, 0.95f, 0.95f, 0.9f, 1);
      }
  }
  // mana ball: shaded sphere with a highlight
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 64; x++) {
      float dx = (x - 31.5f) / 30, dy = (y - 31.5f) / 30, r2 = dx * dx + dy * dy;
      if (r2 >= 1) continue;
      float nz = sqrtf(1 - r2);
      float l = clampf(-dx * 0.45f - dy * 0.55f + nz * 0.7f, 0, 1);
      float s = 0.45f + 0.55f * l;
      float spec = powf(clampf(-dx * 0.4f - dy * 0.5f + nz * 0.77f, 0, 1), 30);
      float v = clampf(s + spec, 0, 1);
      apx(128 + x, 320 + y, v, v, v, clampf((1 - sqrtf(r2)) * 30, 0, 1));
    }
}
// ---- the art palette: every asset colour is picked from (or snapped to) these 46 ----
static const uint32_t PALETTE[] = {
  0x172038, 0x253a5e, 0x3c5e8b, 0x4f8fba, 0x73bed3, 0xa4dddb,
  0x19332d, 0x25562e, 0x468232, 0x75a743, 0xa8ca58, 0xd0da91,
  0x4d2b32, 0x7a4841, 0xad7757, 0xc09473, 0xd7b594, 0xe7d5b3,
  0x341c27, 0x602c2c, 0x884b2b, 0xbe772b, 0xde9e41, 0xe8c170,
  0x241527, 0x411d31, 0x752438, 0xa53030, 0xcf573c, 0xda863e,
  0x1e1d39, 0x402751, 0x7a367b, 0xa23e8c, 0xc65197, 0xdf84a5,
  0x090a14, 0x10141f, 0x151d28, 0x202e37, 0x394a50, 0x577277,
  0x819796, 0xa8b5b2, 0xc7cfcc, 0xebede9};
static const int NPAL = sizeof(PALETTE) / sizeof(PALETTE[0]);
static inline Col hexc(uint32_t h, float a = 1) { return {((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f, a}; }
// nearest palette colour (weighted RGB distance, a cheap stand-in for perceptual)
static Col palSnap(Col c) {
  float best = 1e9f; int bi = 0;
  for (int i = 0; i < NPAL; i++) {
    Col p = hexc(PALETTE[i]);
    float dr = c.r - p.r, dg = c.g - p.g, db = c.b - p.b;
    float d = dr * dr * 0.3f + dg * dg * 0.59f + db * db * 0.11f;
    if (d < best) { best = d; bi = i; }
  }
  Col p = hexc(PALETTE[bi], c.a);
  return p;
}
static void palSnapRegion(int x0, int y0, int w, int h) {
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++) {
      uint8_t* p = &g_atlas[(y * ATLAS + x) * 4];
      if (p[3] < 8) continue;
      Col c = palSnap({p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, 1});
      p[0] = (uint8_t)(c.r * 255 + 0.5f); p[1] = (uint8_t)(c.g * 255 + 0.5f); p[2] = (uint8_t)(c.b * 255 + 0.5f);
    }
}

// ---- N64-style skybox: one 512x128 panorama (360 degrees around, straight up to straight down) ----
static const int SKY_Y = 384, SKY_W = 512, SKY_H = 128;
static const Spr SPR_SKY = sprRect(0, SKY_Y, SKY_W, SKY_H);
static void buildSkyPano() {
  auto put = [&](int x, int y, Col c) {
    x = ((x % SKY_W) + SKY_W) % SKY_W;
    if (y < 0 || y >= SKY_H) return;
    uint8_t* p = &g_atlas[((SKY_Y + y) * ATLAS + x) * 4];
    p[0] = (uint8_t)(c.r * 255); p[1] = (uint8_t)(c.g * 255); p[2] = (uint8_t)(c.b * 255); p[3] = 255;
  };
  const int HOR = SKY_H / 2;  // horizon row
  // banded gradient, straight palette steps like an old console sky
  const uint32_t bands[] = {0x172038, 0x253a5e, 0x3c5e8b, 0x4f8fba, 0x73bed3, 0xa4dddb};
  for (int y = 0; y < SKY_H; y++)
    for (int x = 0; x < SKY_W; x++) {
      Col c;
      if (y >= HOR) c = hexc(y < HOR + 3 ? 0x577277 : 0x394a50);
      else {
        float t = y / (float)HOR;                   // 0 = zenith, 1 = horizon
        float tt = powf(t, 1.6f) * 6;
        // ordered 2x2 dither between neighbouring bands
        static const float D[4] = {0.0f, 0.5f, 0.75f, 0.25f};
        int b = std::min(5, (int)(tt + D[(y & 1) * 2 + (x & 1)] - 0.25f));
        c = hexc(bands[std::max(0, b)]);
      }
      put(x, y, c);
    }
  // far mountains around the whole horizon (periodic sum of sines)
  for (int x = 0; x < SKY_W; x++) {
    float a = x / (float)SKY_W * 2 * PI;
    float h1 = 7 + 4 * sinf(a * 3 + 1.1f) + 3 * sinf(a * 7 + 0.4f) + 1.5f * sinf(a * 17 + 2.0f);
    float h2 = 4 + 2.5f * sinf(a * 5 + 2.6f) + 2 * sinf(a * 11 + 1.3f) + sinf(a * 23);
    for (int y = HOR - (int)h1; y < HOR; y++) put(x, y, hexc(y < HOR - (int)h1 + 2 && h1 > 10 ? 0xc7cfcc : 0x577277));
    for (int y = HOR - (int)h2; y < HOR; y++) put(x, y, hexc(0x394a50));
  }
  // puffy clouds: clusters of round blobs, white tops and grey-blue bellies
  uint32_t s = 12345;
  auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; };
  for (int k = 0; k < 26; k++) {
    float cx = rnd() * SKY_W, cy = 14 + rnd() * (HOR - 30);
    float scale = 0.6f + rnd() * 0.9f * (cy / HOR + 0.3f);
    int puffs = 3 + (int)(rnd() * 5);
    for (int q = 0; q < puffs; q++) {
      float px = cx + (rnd() - 0.5f) * 30 * scale, py = cy + (rnd() - 0.5f) * 5 * scale;
      float r = (4 + rnd() * 5) * scale;
      for (int y = (int)(py - r); y <= (int)(py + r); y++)
        for (int x = (int)(px - r); x <= (int)(px + r); x++) {
          float dx = x - px, dy = (y - py) * 1.6f;
          if (dx * dx + dy * dy > r * r) continue;
          float under = (y - py) / r;  // -1 top .. 1 bottom
          put(x, y, hexc(under > 0.35f ? 0xa8b5b2 : under > -0.2f ? 0xc7cfcc : 0xebede9));
        }
    }
  }
}

static void buildAtlas() {
  g_atlas.assign(ATLAS * ATLAS * 4, 0);
  buildFont();
  buildSprites();
  buildMobSprites();
  palSnapRegion(0, 320, 128, 64);  // sheep
  buildSkyPano();
}
