// Art: the uploaded SBS isometric tilesets (PNG + their Tiled .tsx, embedded as resources, see src/rts.rc) are packed
// into one CPU atlas together with sprites made here in code (the little soldiers, shadows, blood, cursor) and the
// Determination font, then the atlas gets a box-filtered mip chain and goes to the GPU.
#pragma once
#include <math.h>
#include <string>
#include "png.h"

struct Spr { float u0 = 0, v0 = 0, u1 = 0, v1 = 0; int w = 0, h = 0, ax = 0, ay = 0; };
struct Sheet {
  int ax = 0, ay = 0, tw = 0, th = 0, cols = 1, count = 0, w = 0, h = 0;
  Spr tile(int i) const {
    Spr s; s.w = tw; s.h = th; s.ax = ax + (i % cols) * tw; s.ay = ay + (i / cols) * th;
    s.u0 = s.ax / (float)ATLAS; s.v0 = s.ay / (float)ATLAS; s.u1 = (s.ax + tw) / (float)ATLAS; s.v1 = (s.ay + th) / (float)ATLAS;
    return s;
  }
};

static std::vector<u32> g_atlas;  // ATLAS x ATLAS mip 0
static int g_shelfX = 0, g_shelfY = 0, g_shelfH = 0;

static bool atlasAlloc(int w, int h, int& x, int& y) {
  int aw = (w + 7) & ~7, ah = (h + 7) & ~7;
  if (g_shelfX + aw > ATLAS) { g_shelfX = 0; g_shelfY += g_shelfH; g_shelfH = 0; }
  if (g_shelfY + ah > ATLAS) return false;
  x = g_shelfX; y = g_shelfY;
  g_shelfX += aw + 8;
  if (ah + 8 > g_shelfH) g_shelfH = ah + 8;
  return true;
}
static Spr atlasPut(const u32* px, int w, int h) {
  Spr s; int x, y;
  if (!atlasAlloc(w, h, x, y)) fatal("texture atlas is full");
  for (int j = 0; j < h; j++) memcpy(&g_atlas[(size_t)(y + j) * ATLAS + x], px + (size_t)j * w, (size_t)w * 4);
  s.w = w; s.h = h; s.ax = x; s.ay = y;
  s.u0 = x / (float)ATLAS; s.v0 = y / (float)ATLAS; s.u1 = (x + w) / (float)ATLAS; s.v1 = (y + h) / (float)ATLAS;
  return s;
}

static bool resData(int id, const u8*& d, DWORD& n) {
  HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
  if (!r) return false;
  HGLOBAL hg = LoadResource(0, r);
  d = hg ? (const u8*)LockResource(hg) : nullptr;
  n = SizeofResource(0, r);
  return d && n;
}

// Reads the bits of a Tiled .tsx we need: tile size, columns, count and the transparent colour key.
static int tsxInt(const std::string& s, const char* key, int def) {
  std::string k = std::string(" ") + key + "=\"";
  size_t p = s.find(k);
  if (p == std::string::npos) return def;
  return atoi(s.c_str() + p + k.size());
}
static int tsxTrans(const std::string& s) {
  size_t p = s.find("trans=\"");
  if (p == std::string::npos) return -1;
  return (int)strtol(s.c_str() + p + 7, 0, 16);
}

static bool loadSheet(int tsxId, int pngId, Sheet& sh, std::vector<u32>* avg) {
  const u8* d; DWORD n;
  if (!resData(tsxId, d, n)) return false;
  std::string tsx((const char*)d, n);
  if (!resData(pngId, d, n)) return false;
  std::vector<u32> px; int w, h;
  if (!pngDecode(d, n, px, w, h)) return false;
  int key = tsxTrans(tsx);
  if (key >= 0) {
    u32 kc = rgba(key >> 16 & 255, key >> 8 & 255, key & 255);
    for (auto& c : px) if ((c | 0xff000000u) == kc) c = 0;
  }
  sh.tw = tsxInt(tsx, "tilewidth", 64); sh.th = tsxInt(tsx, "tileheight", 64);
  sh.cols = tsxInt(tsx, "columns", w / sh.tw); if (sh.cols < 1) sh.cols = 1;
  sh.count = tsxInt(tsx, "tilecount", sh.cols * (h / sh.th));
  sh.w = w; sh.h = h;
  Spr s = atlasPut(px.data(), w, h);
  sh.ax = s.ax; sh.ay = s.ay;
  if (avg) {
    avg->assign(sh.count, 0);
    for (int i = 0; i < sh.count; i++) {
      int x0 = (i % sh.cols) * sh.tw, y0 = (i / sh.cols) * sh.th;
      double r = 0, g = 0, b = 0; int k = 0;
      for (int y = y0; y < y0 + sh.th && y < h; y++)
        for (int x = x0; x < x0 + sh.tw && x < w; x++) {
          u32 c = px[(size_t)y * w + x];
          if ((c >> 24) < 128) continue;
          r += c & 255; g += c >> 8 & 255; b += c >> 16 & 255; k++;
        }
      if (k) (*avg)[i] = rgba((int)(r / k), (int)(g / k), (int)(b / k));
    }
  }
  return true;
}

// ---------------------------------------------------------------- tilesets ----------------------------------------------------------------
enum { SH_T1, SH_T2, SH_T3, SH_FOREST, SH_WATER, SH_BRICK, SH_STONE, SH_CRATES, SH_COUNT };
static Sheet g_sheet[SH_COUNT];
static std::vector<u32> g_tileAvg[SH_COUNT];

// ---------------------------------------------------------------- generated sprites ----------------------------------------------------------------
struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 norm3(V3 a) { float l = sqrtf(dot3(a, a)); return l > 1e-6f ? a * (1 / l) : a; }

// A tiny depth-tested point splatter that projects like the map: 1 cell = 64x32 px, 1 cell of height = 32 px.
struct Canvas {
  int w, h, fx, fy;  // fx,fy: where the unit's feet land
  std::vector<u32> px; std::vector<float> z;
  Canvas(int W, int H, int FX, int FY) : w(W), h(H), fx(FX), fy(FY), px(W * H, 0), z(W * H, -1e9f) {}
  float scale = 1.0f;
  void put(V3 p, V3 n, u32 col) {
    p = p * scale;
    int sx = (int)floorf(fx + (p.x - p.y) * 32 + 0.5f), sy = (int)floorf(fy + (p.x + p.y) * 16 - p.z * 32 + 0.5f);
    if (sx < 0 || sy < 0 || sx >= w || sy >= h) return;
    float d = (p.x + p.y) + p.z;
    int i = sy * w + sx;
    if (d < z[i]) return;
    z[i] = d;
    V3 L = norm3(v3(-0.55f, -0.25f, 0.8f));
    float sh = 0.42f + 0.78f * fmaxf(0, dot3(norm3(n), L));
    int r = (int)fminf(255, (col & 255) * sh), g = (int)fminf(255, (col >> 8 & 255) * sh), b = (int)fminf(255, (col >> 16 & 255) * sh);
    px[i] = rgba(r, g, b);
  }
  void ellipsoid(V3 c, V3 A, V3 B, V3 C, float a, float b, float cc, u32 col) {
    for (int i = 0; i <= 28; i++) {
      float th = 3.14159265f * i / 28;
      for (int j = 0; j < 56; j++) {
        float ph = 6.2831853f * j / 56;
        float sx = sinf(th) * cosf(ph), sy = sinf(th) * sinf(ph), sz = cosf(th);
        V3 p = c + A * (a * sx) + B * (b * sy) + C * (cc * sz);
        V3 n = A * (sx / a) + B * (sy / b) + C * (sz / cc);
        put(p, n, col);
      }
    }
  }
  void sphere(V3 c, float r, u32 col) { ellipsoid(c, v3(1, 0, 0), v3(0, 1, 0), v3(0, 0, 1), r, r, r, col); }
  void capsule(V3 p0, V3 p1, float r, u32 col) {
    V3 ax = p1 - p0; float len = sqrtf(dot3(ax, ax));
    V3 d = len > 1e-5f ? ax * (1 / len) : v3(0, 0, 1);
    V3 u = fabsf(d.z) < 0.9f ? norm3(v3(-d.y, d.x, 0)) : v3(1, 0, 0);
    V3 w = v3(d.y * u.z - d.z * u.y, d.z * u.x - d.x * u.z, d.x * u.y - d.y * u.x);
    int steps = 4 + (int)(len * 140);
    for (int i = 0; i <= steps; i++) {
      V3 c = p0 + ax * (i / (float)steps);
      for (int j = 0; j < 24; j++) {
        float ph = 6.2831853f * j / 24;
        V3 n = u * cosf(ph) + w * sinf(ph);
        put(c + n * r, n, col);
      }
    }
    sphere(p0, r, col); sphere(p1, r, col);
  }
  void outline(u32 oc) {
    std::vector<u32> o = px;
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        if (px[y * w + x] >> 24) continue;
        bool nb = (x > 0 && px[y * w + x - 1] >> 24) || (x < w - 1 && px[y * w + x + 1] >> 24) ||
                  (y > 0 && px[(y - 1) * w + x] >> 24) || (y < h - 1 && px[(y + 1) * w + x] >> 24);
        if (nb) o[y * w + x] = oc;
      }
    px = o;
  }
};

enum { UT_TROOPER, UT_BRUISER, UT_RUNNER, UT_MOBILE, UT_BARRACKS = UT_MOBILE, UT_FORTRESS, UT_COUNT };
enum { FR_IDLE, FR_WALK1, FR_WALK2, FR_ATTACK, FR_COUNT };
// Units are small: about 12 px wide and 16 px tall at zoom 1.
static const int USPR_W = 24, USPR_H = 24, USPR_FX = 12, USPR_FY = 20;
static const float USPR_SCALE = 0.7f;
static int g_sprH[3], g_sprW[3];
static Spr g_unitSpr[2][UT_MOBILE][8][FR_COUNT];
static const u32 TEAM_COL[2] = {rgba(64, 120, 232), rgba(212, 54, 46)};
static const u32 TEAM_DARK[2] = {rgba(34, 58, 130), rgba(120, 26, 24)};

static void makeUnitSprite(int type, int team, int dir, int frame) {
  Canvas cv(USPR_W, USPR_H, USPR_FX, USPR_FY);
  cv.scale = USPR_SCALE * (type == UT_BRUISER ? 0.81f : type == UT_RUNNER ? 0.93f : 0.875f);  // trooper 16 px tall, runner 15, bruiser a bit bigger
  float th = dir * 0.785398f;
  V3 f = v3(cosf(th), sinf(th), 0), r = v3(-sinf(th), cosf(th), 0), up = v3(0, 0, 1);
  u32 tc = TEAM_COL[team], td = TEAM_DARK[team];
  u32 skin = rgba(232, 184, 140), pants = rgba(70, 62, 54), boot = rgba(38, 32, 30), metal = rgba(170, 176, 186), gun = rgba(52, 52, 58);
  float sz = type == UT_BRUISER ? 1.2f : type == UT_RUNNER ? 0.88f : 1.0f;
  auto P = [&](float fw, float rt, float h) { return f * (fw * sz) + r * (rt * sz) + up * (h * sz); };
  float walk = frame == FR_WALK1 ? 1.f : frame == FR_WALK2 ? -1.f : 0.f;
  // legs
  cv.capsule(P(0, -0.045f, 0.2f), P(0.07f * walk, -0.05f, 0.03f), 0.034f * sz, pants);
  cv.capsule(P(0, 0.045f, 0.2f), P(-0.07f * walk, 0.05f, 0.03f), 0.034f * sz, pants);
  cv.sphere(P(0.07f * walk + 0.015f, -0.05f, 0.02f), 0.03f * sz, boot);
  cv.sphere(P(-0.07f * walk + 0.015f, 0.05f, 0.02f), 0.03f * sz, boot);
  // torso
  float bob = walk != 0 ? 0.008f : 0;
  if (type == UT_BRUISER) {
    cv.ellipsoid(P(0, 0, 0.3f + bob), f, r, up, 0.085f * sz, 0.12f * sz, 0.12f * sz, tc);
    cv.sphere(P(0, -0.11f, 0.38f), 0.05f * sz, metal);
    cv.sphere(P(0, 0.11f, 0.38f), 0.05f * sz, metal);
  } else if (type == UT_RUNNER) {
    cv.ellipsoid(P(0, 0, 0.3f + bob), f, r, up, 0.06f * sz, 0.085f * sz, 0.1f * sz, tc);
  } else {
    cv.ellipsoid(P(0, 0, 0.3f + bob), f, r, up, 0.065f * sz, 0.095f * sz, 0.11f * sz, tc);
    cv.ellipsoid(P(-0.04f, 0, 0.31f + bob), f, r, up, 0.04f * sz, 0.07f * sz, 0.07f * sz, td);  // backpack
  }
  // head + headgear
  cv.sphere(P(0.005f, 0, 0.465f + bob), 0.056f, skin);
  if (type == UT_BRUISER) cv.ellipsoid(P(0, 0, 0.49f + bob), f, r, up, 0.066f, 0.066f, 0.045f, metal);
  else if (type == UT_RUNNER) cv.ellipsoid(P(-0.012f, 0, 0.48f + bob), f, r, up, 0.064f, 0.066f, 0.06f, td);
  else cv.ellipsoid(P(0, 0, 0.495f + bob), f, r, up, 0.066f, 0.066f, 0.04f, td);
  // arms and weapon
  bool atk = frame == FR_ATTACK;
  if (type == UT_BRUISER) {
    V3 hand = atk ? P(0.12f, 0.06f, 0.5f) : P(0.08f, 0.1f, 0.25f);
    cv.capsule(P(0, 0.11f, 0.36f), hand, 0.03f * sz, tc);
    cv.capsule(P(0, -0.11f, 0.36f), P(0.06f, -0.1f, 0.24f), 0.03f * sz, tc);
    V3 head = atk ? P(0.2f, 0.04f, 0.66f) : P(0.16f, 0.12f, 0.42f);
    cv.capsule(hand, head, 0.016f, rgba(110, 76, 44));
    cv.sphere(head, 0.05f, metal);
  } else {
    float kick = atk ? -0.03f : 0;
    V3 hand1 = P(0.1f + kick, 0.03f, 0.31f), hand2 = P(0.03f + kick, 0.06f, 0.3f);
    cv.capsule(P(0, 0.09f, 0.37f), hand1, 0.026f * sz, tc);
    cv.capsule(P(0, -0.09f, 0.37f), hand2, 0.026f * sz, tc);
    if (type == UT_RUNNER) {
      cv.capsule(P(0.0f + kick, 0.04f, 0.33f), P(0.18f + kick, 0.04f, 0.33f), 0.016f, gun);
      cv.capsule(P(0.15f + kick, -0.05f, 0.33f), P(0.15f + kick, 0.13f, 0.33f), 0.012f, rgba(110, 76, 44));  // crossbow arms
    } else {
      cv.capsule(P(-0.04f + kick, 0.04f, 0.32f), P(0.26f + kick, 0.04f, 0.34f), 0.018f, gun);
      cv.capsule(P(-0.06f + kick, 0.04f, 0.31f), P(0.02f + kick, 0.04f, 0.3f), 0.022f, rgba(110, 76, 44));
    }
  }
  cv.outline(rgba(16, 14, 20));
  {
    int y0 = 99, y1 = -1, x0 = 99, x1 = -1;
    for (int y = 0; y < cv.h; y++)
      for (int x = 0; x < cv.w; x++)
        if (cv.px[y * cv.w + x] >> 24) { y0 = std::min(y0, y); y1 = std::max(y1, y); x0 = std::min(x0, x); x1 = std::max(x1, x); }
    g_sprH[type] = std::max(g_sprH[type], y1 - y0 + 1);
    if (frame == FR_IDLE) g_sprW[type] = std::max(g_sprW[type], x1 - x0 + 1);
  }
  g_unitSpr[team][type][dir][frame] = atlasPut(cv.px.data(), cv.w, cv.h);
}

static Spr g_white, g_disc, g_blood[4], g_cursor, g_flagCloth;
static void makeMiscSprites() {
  std::vector<u32> w(8 * 8, 0xffffffffu);
  g_white = atlasPut(w.data(), 8, 8);
  // soft-edged disc for shadows / rings (hard alpha in the shader, so this is a clean ellipse)
  std::vector<u32> d(32 * 16, 0);
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 32; x++) {
      float dx = (x + 0.5f - 16) / 16, dy = (y + 0.5f - 8) / 8;
      if (dx * dx + dy * dy <= 1) d[y * 32 + x] = 0xffffffffu;
    }
  g_disc = atlasPut(d.data(), 32, 16);
  uint32_t s = 12345;
  auto rnd = [&]() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xffff) / 65535.0f; };
  for (int k = 0; k < 4; k++) {
    std::vector<u32> b(32 * 16, 0);
    for (int blob = 0; blob < 7; blob++) {
      float cx = 16 + (rnd() - 0.5f) * 16, cy = 8 + (rnd() - 0.5f) * 7, rr = 2 + rnd() * 4;
      for (int y = 0; y < 16; y++)
        for (int x = 0; x < 32; x++) {
          float dx = (x - cx) / rr, dy = (y - cy) / (rr * 0.55f);
          if (dx * dx + dy * dy <= 1) {
            int sh = (int)(rnd() * 30);
            b[y * 32 + x] = rgba(120 - sh, 14, 16);
          }
        }
    }
    g_blood[k] = atlasPut(b.data(), 32, 16);
  }
  // arrow cursor 12x18: 1 = white, 2 = black outline
  static const char* CUR[] = {
      "2...........", "22..........", "212.........", "2112........", "21112.......", "211112......", "2111112.....",
      "21111112....", "211111112...", "2111111112..", "21111122222.", "2112112.....", "212.2112....", "22..2112....",
      "2....2112...", ".....2112...", "......22....", "............"};
  std::vector<u32> c(12 * 18, 0);
  for (int y = 0; y < 18; y++)
    for (int x = 0; x < 12; x++) c[y * 12 + x] = CUR[y][x] == '1' ? rgba(250, 250, 240) : CUR[y][x] == '2' ? rgba(10, 10, 14) : 0;
  g_cursor = atlasPut(c.data(), 12, 18);
}

// ---------------------------------------------------------------- font (Determination, 12 px, GDI) ----------------------------------------------------------------
struct Glyph { Spr s; int adv = 0; };
static Glyph g_glyph[128];
static int g_fontCapTop = 3, g_fontLine = 13;

static bool ttfFamily(const u8* d, size_t n, wchar_t* out, int cap) {
  auto U16 = [&](size_t o) -> uint32_t { return o + 2 <= n ? (uint32_t)(d[o] << 8 | d[o + 1]) : 0; };
  auto U32 = [&](size_t o) -> uint32_t { return o + 4 <= n ? (U16(o) << 16 | U16(o + 2)) : 0; };
  if (n < 12) return false;
  uint32_t nt = U16(4);
  for (uint32_t i = 0; i < nt; i++) {
    size_t r = 12 + 16 * (size_t)i;
    if (r + 16 > n) return false;
    if (memcmp(d + r, "name", 4) != 0) continue;
    size_t off = U32(r + 8);
    uint32_t count = U16(off + 2);
    size_t strs = off + U16(off + 4);
    bool got = false;
    for (uint32_t j = 0; j < count; j++) {
      size_t q = off + 6 + 12 * (size_t)j;
      uint32_t plat = U16(q), nameId = U16(q + 6), len = U16(q + 8), so = U16(q + 10);
      if (nameId != 1 || strs + so + len > n) continue;
      const u8* s = d + strs + so;
      int k = 0;
      if (plat == 3 || plat == 0) {
        for (uint32_t b = 0; b + 1 < len && k < cap - 1; b += 2) out[k++] = (wchar_t)(s[b] << 8 | s[b + 1]);
        out[k] = 0;
        return k > 0;
      }
      if (plat == 1 && !got) {
        for (uint32_t b = 0; b < len && k < cap - 1; b++) out[k++] = (wchar_t)s[b];
        out[k] = 0;
        got = k > 0;
      }
    }
    return got;
  }
  return false;
}

static void fontInit() {
  const u8* data; DWORD size;
  wchar_t face[64] = L"Arial";
  if (resData(1, data, size)) {
    if (ttfFamily(data, size, face, 64)) { DWORD cnt = 0; AddFontMemResourceEx((void*)data, size, 0, &cnt); }
  }
  const int FW = 48, FH = 32;
  HDC dc = CreateCompatibleDC(0);
  BITMAPINFO bi = {};
  bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = FW; bi.bmiHeader.biHeight = -FH;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
  u32* px = 0;
  HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&px, 0, 0);
  SelectObject(dc, bmp);
  HFONT fnt = CreateFontW(-12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS,
                          NONANTIALIASED_QUALITY, DEFAULT_PITCH, face);
  SelectObject(dc, fnt);
  SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
  TEXTMETRICW tm; GetTextMetricsW(dc, &tm);
  int cellH = tm.tmHeight; if (cellH < 8 || cellH > FH - 4) cellH = 16;
  int capTop = -1;
  for (int c = 32; c < 127; c++) {
    wchar_t ch = (wchar_t)c;
    memset(px, 0, FW * FH * 4); GdiFlush();
    TextOutW(dc, 2, 0, &ch, 1); GdiFlush();
    SIZE sz = {}; GetTextExtentPoint32W(dc, &ch, 1, &sz);
    int right = -1;
    for (int y = 0; y < cellH; y++)
      for (int x = 0; x < FW; x++)
        if ((px[y * FW + x] & 0xff) > 127) {
          if (x - 2 > right) right = x - 2;
          if (c == 'H' && (capTop < 0 || y < capTop)) capTop = y;
        }
    int gw = right + 1; if (gw < 1) gw = 1;
    std::vector<u32> g((size_t)gw * cellH, 0);
    for (int y = 0; y < cellH; y++)
      for (int x = 0; x < gw; x++)
        if ((px[y * FW + x + 2] & 0xff) > 127) g[(size_t)y * gw + x] = 0xffffffffu;
    g_glyph[c].s = atlasPut(g.data(), gw, cellH);
    int adv = sz.cx; if (right + 2 > adv) adv = right + 2;
    g_glyph[c].adv = c == ' ' ? (sz.cx > 0 ? sz.cx : 4) : adv;
  }
  if (capTop >= 0) g_fontCapTop = capTop;
  DeleteObject(fnt); DeleteObject(bmp); DeleteDC(dc);
}

// ---------------------------------------------------------------- build it all ----------------------------------------------------------------
static Spr g_minimapSpr;  // 128x128 region rewritten per map
static void buildMips(std::vector<std::vector<u32>>& mips) {
  mips.resize(ATLAS_MIPS);
  mips[0] = g_atlas;
  for (int l = 1; l < ATLAS_MIPS; l++) {
    int s = ATLAS >> l, ps = ATLAS >> (l - 1);
    mips[l].assign((size_t)s * s, 0);
    const auto& P = mips[l - 1];
    for (int y = 0; y < s; y++)
      for (int x = 0; x < s; x++) {
        u32 c[4] = {P[(size_t)(2 * y) * ps + 2 * x], P[(size_t)(2 * y) * ps + 2 * x + 1], P[(size_t)(2 * y + 1) * ps + 2 * x], P[(size_t)(2 * y + 1) * ps + 2 * x + 1]};
        int r = 0, g = 0, b = 0, a = 0, k = 0;
        for (u32 q : c) { a += q >> 24; if ((q >> 24) >= 128) { r += q & 255; g += q >> 8 & 255; b += q >> 16 & 255; k++; } }
        if (k) mips[l][(size_t)y * s + x] = rgba(r / k, g / k, b / k, k >= 2 ? 255 : 0);
      }
  }
}

static void assetsInit() {
  g_atlas.assign((size_t)ATLAS * ATLAS, 0);
  static const int SHEET_IDS[SH_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7};
  for (int i = 0; i < SH_COUNT; i++)
    if (!loadSheet(100 + SHEET_IDS[i], 200 + SHEET_IDS[i], g_sheet[i], &g_tileAvg[i])) fatal("could not load an embedded tileset");
  makeMiscSprites();
  for (int team = 0; team < 2; team++)
    for (int t = 0; t < UT_MOBILE; t++)
      for (int d = 0; d < 8; d++)
        for (int fr = 0; fr < FR_COUNT; fr++) makeUnitSprite(t, team, d, fr);
  std::vector<u32> mm(128 * 128, 0);
  g_minimapSpr = atlasPut(mm.data(), 128, 128);
  fontInit();
  std::vector<std::vector<u32>> mips;
  buildMips(mips);
  uploadAtlas(mips);
}
