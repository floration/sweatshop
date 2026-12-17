// The bleeding eye on the menu (goochie's uploads/eye.svg, "bleeding-eye" from SVG Repo). The SVG path is parsed
// here, filled even-odd with 4x4 supersampling into the font atlas (alpha only), together with a solid down-right
// extruded shadow the same as the text's, and drawn as two quads queued with the text (see textFlush).
#pragma once

// (now goochie's uploads/fleur.svg, a fleur-de-lis from SVG Repo, 512-unit view box; it replaced the bleeding eye,
// then the crossed swords)
static const char* EYE_PATH =
  "M256 24c-31.466 48-62.932 96-62.932 160 0 56.794 37.144 113.568 45.514 148h34.836c8.37-34.432 45.514-91.206 "
  "45.514-148 0-64-31.466-112-62.932-160zM98.637 206c-47.2 0-78.664 32-78.664 80 0 32 22.115 63.526 62.93 64-15.732-16 "
  ".002-64 31.468-64 31.89 0 56.58 21.916 69.253 46h33.828c-13.744-47.52-49.108-126-118.813-126zm314.726 0c-69.705 0-"
  "105.07 78.48-118.814 126h33.827c12.673-24.084 37.362-46 69.252-46 31.465 0 47.2 48 31.466 64 40.816-.474 62.93-32 "
  "62.93-64 0-48-31.464-80-78.663-80zM153.076 350c-38.705 0-54.44 16-54.44 48 0 16 15.734 48 47.2 48 35.4 0 61.948-27 "
  "73.01-54h-35.682c-4.657 3.57-11.5 6-21.596 6-15.733 0-31.464-32-8.492-48zm37.694 0c.017.064.03.127.048.19-13.29 "
  "2.16-12.694 23.343 1.793 23.79v.02H319.39l-.003-.02c14.486-.447 15.083-21.63 1.792-23.79.017-.063.03-.126.048-.19H"
  "190.77zm168.154 0c22.972 16 7.24 48-8.492 48-10.096 0-16.94-2.43-21.596-6h-35.682c11.062 27 37.61 54 73.01 54 "
  "31.466 0 47.2-32 47.2-48 0-32-15.735-48-54.44-48zm-118.656 42c-15.733 16-15.734 48-31.467 64l31.468-16c0 16 0 32 "
  "15.732 48 15.733-16 15.732-32 15.732-48l31.467 16c-15.734-16-15.735-48-31.468-64h-31.464z";

struct EyePt { float x, y; };
// the path as closed polygons (curves flattened), in SVG units
static std::vector<std::vector<EyePt>> eyePolys() {
  std::vector<std::vector<EyePt>> polys;
  const char* s = EYE_PATH;
  char cmd = 0;
  float cx = 0, cy = 0, sx = 0, sy = 0, lcx = 0, lcy = 0;  // current point, subpath start, last cubic control
  auto skip = [&]() { while (*s == ' ' || *s == ',' || *s == '\n') s++; };
  auto isNum = [&]() { skip(); return (*s >= '0' && *s <= '9') || *s == '-' || *s == '+' || *s == '.'; };
  auto num = [&]() { skip(); char* e; float v = strtof(s, &e); s = e; return v; };
  auto cubic = [&](float x1, float y1, float x2, float y2, float x3, float y3) {
    for (int i = 1; i <= 16; i++) {
      float t = i / 16.0f, m = 1 - t;
      float x = m * m * m * cx + 3 * m * m * t * x1 + 3 * m * t * t * x2 + t * t * t * x3;
      float y = m * m * m * cy + 3 * m * m * t * y1 + 3 * m * t * t * y2 + t * t * t * y3;
      polys.back().push_back({x, y});
    }
    lcx = x2; lcy = y2; cx = x3; cy = y3;
  };
  for (;;) {
    skip();
    if (!*s) break;
    if ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z')) cmd = *s++;
    bool rel = cmd >= 'a';
    float ox = rel ? cx : 0, oy = rel ? cy : 0;
    switch (cmd | 0x20) {
      case 'm': {
        float x = num() + ox, y = num() + oy;
        cx = sx = x; cy = sy = y;
        polys.push_back({{x, y}});
        cmd = rel ? 'l' : 'L';  // further pairs are line-tos
        break;
      }
      case 'l': { float x = num() + ox, y = num() + oy; cx = x; cy = y; polys.back().push_back({x, y}); break; }
      case 'h': { cx = num() + ox; polys.back().push_back({cx, cy}); break; }
      case 'v': { cy = num() + (rel ? cy : 0); polys.back().push_back({cx, cy}); break; }
      case 'c': {
        float x1 = num() + ox, y1 = num() + oy, x2 = num() + ox, y2 = num() + oy, x3 = num() + ox, y3 = num() + oy;
        cubic(x1, y1, x2, y2, x3, y3);
        break;
      }
      case 's': {
        float x1 = 2 * cx - lcx, y1 = 2 * cy - lcy;
        float x2 = num() + ox, y2 = num() + oy, x3 = num() + ox, y3 = num() + oy;
        cubic(x1, y1, x2, y2, x3, y3);
        break;
      }
      case 'z': cx = sx; cy = sy; polys.back().push_back({sx, sy}); break;
      default: s++; break;
    }
    if ((cmd | 0x20) != 'c' && (cmd | 0x20) != 's') { lcx = cx; lcy = cy; }
    if ((cmd | 0x20) == 'z') continue;
    // a command letter may repeat implicitly while numbers follow
    if (!isNum()) continue;
  }
  return polys;
}

// the drawn part of the path (the SVG's 32 x 32 view box has margins)
static const float EYE_X0 = 18, EYE_Y0 = 22, EYE_X1 = 494, EYE_Y1 = 506;

struct EyeSprite { int w = 0, h = 0, sh = 0, ax = -1, ay = -1, sx = -1, sy = -1, resets = -1; float scale = 0; };
static EyeSprite gEye;

// rasterise at `scale` pixels per SVG unit into the atlas (the eye and its shadow), unless already there
static bool eyeBuild(float scale, int sh) {
  if (gEye.scale == scale && gEye.sh == sh && gEye.resets == g_atlasResets && gEye.ax >= 0) return true;
  static std::vector<std::vector<EyePt>> polys = eyePolys();
  int w = (int)ceilf((EYE_X1 - EYE_X0) * scale) + 2, h = (int)ceilf((EYE_Y1 - EYE_Y0) * scale) + 2;
  std::vector<float> cov((size_t)w * h, 0.0f);
  const int SS = 4;
  std::vector<float> xs;
  for (int py = 0; py < h; py++)
    for (int k = 0; k < SS; k++) {
      // the sample row in SVG units
      float yy = EYE_Y0 + (py - 1 + (k + 0.5f) / SS) / scale;
      xs.clear();
      for (auto& p : polys)
        for (size_t i = 1; i < p.size(); i++) {
          EyePt a = p[i - 1], b = p[i];
          if ((a.y <= yy && b.y > yy) || (b.y <= yy && a.y > yy)) xs.push_back(a.x + (yy - a.y) / (b.y - a.y) * (b.x - a.x));
        }
      std::sort(xs.begin(), xs.end());
      for (size_t i = 0; i + 1 < xs.size(); i += 2) {
        // even-odd span, in pixels, with fractional coverage at its ends
        float xa = (xs[i] - EYE_X0) * scale + 1, xb = (xs[i + 1] - EYE_X0) * scale + 1;
        xa = std::max(0.0f, xa); xb = std::min((float)w, xb);
        if (xb <= xa) continue;
        int ia = (int)xa, ib = (int)xb;
        float* row = &cov[(size_t)py * w];
        if (ia == ib) { row[ia] += (xb - xa) / SS; continue; }
        row[ia] += (ia + 1 - xa) / SS;
        for (int x = ia + 1; x < ib && x < w; x++) row[x] += 1.0f / SS;
        if (ib < w) row[ib] += (xb - ib) / SS;
      }
    }
  int ax, ay, sx, sy;
  int sw = w + sh, shh = h + sh;
  g_atlasFull = false;
  if (!atlasAlloc(w, h, ax, ay) || !atlasAlloc(sw, shh, sx, sy)) {
    atlasReset();
    gUiShadow.clear(); gUiFace.clear();  // text queued this frame pointed into the wiped atlas (as in fontSize)
    if (!atlasAlloc(w, h, ax, ay) || !atlasAlloc(sw, shh, sx, sy)) return false;
  }
  auto px = [&](int x, int y) { return (x < 0 || y < 0 || x >= w || y >= h) ? 0.0f : std::min(1.0f, cov[(size_t)y * w + x]); };
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) g_fontPix[(size_t)(ay + y) * FONT_W + ax + x] = (uint8_t)lroundf(px(x, y) * 255);
  // the shadow: the eye pushed 1..sh pixels down-right, merged (a solid extrusion, like the letters')
  for (int y = 0; y < shh; y++)
    for (int x = 0; x < sw; x++) {
      float v = 0;
      for (int k = 1; k <= sh; k++) v = std::max(v, px(x - k, y - k));
      g_fontPix[(size_t)(sy + y) * FONT_W + sx + x] = (uint8_t)lroundf(v * 255);
    }
  gFontDirty = true;
  gEye.w = w; gEye.h = h; gEye.sh = sh; gEye.ax = ax; gEye.ay = ay; gEye.sx = sx; gEye.sy = sy;
  gEye.resets = g_atlasResets; gEye.scale = scale;
  return true;
}

static void eyeQuad(float x, float y, int ax, int ay, int w, int h, const float* c, std::vector<Vtx>& out) {
  V3 n = {0, 0, 1};
  float x1 = x + w, y1 = y + h;
  float u0 = (float)ax / FONT_W, v0 = (float)ay / FONT_H, u1 = (float)(ax + w) / FONT_W, v1 = (float)(ay + h) / FONT_H;
  pv(out, {x, y, 0}, n, c, u0, v0); pv(out, {x1, y, 0}, n, c, u1, v0); pv(out, {x1, y1, 0}, n, c, u1, v1);
  pv(out, {x, y, 0}, n, c, u0, v0); pv(out, {x1, y1, 0}, n, c, u1, v1); pv(out, {x, y1, 0}, n, c, u0, v1);
}

// draws the eye centred on (cx, cy), fitting a maxW x maxH box; sh = shadow length in pixels
static void drawEye(float cx, float cy, float maxW, float maxH, int sh) {
  float scale = std::min(maxW / (EYE_X1 - EYE_X0), maxH / (EYE_Y1 - EYE_Y0));
  // snap to whole 4-pixel steps of width: fewer rebuilds while a window is resized
  float wu = EYE_X1 - EYE_X0;
  scale = floorf(scale * wu / 4) * 4 / wu;
  if (scale * wu < 8 || !eyeBuild(scale, std::max(0, sh))) return;
  float x = floorf(cx - gEye.w * 0.5f), y = floorf(cy - gEye.h * 0.5f);
  const float black[4] = {0, 0, 0, 1}, white[4] = {1, 1, 1, 1};
  if (gEye.sh > 0) eyeQuad(x, y, gEye.sx, gEye.sy, gEye.w + gEye.sh, gEye.h + gEye.sh, black, gUiShadow);
  eyeQuad(x, y, gEye.ax, gEye.ay, gEye.w, gEye.h, white, gUiFace);
}
