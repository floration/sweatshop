// The bleeding eye on the menu (goochie's uploads/eye.svg, "bleeding-eye" from SVG Repo). The SVG path is parsed
// here, filled even-odd with 4x4 supersampling into the font atlas (alpha only), together with a solid down-right
// extruded shadow the same as the text's, and drawn as two quads queued with the text (see textFlush).
#pragma once

// (now goochie's uploads/knight-svgrepo-com.svg, a chess knight from SVG Repo, drawn twice back to back: the file's
// knight faces right, a mirrored copy faces left, their backs a small gap apart; see eyePolys. It replaced the
// bleeding eye, two sets of crossed swords and a fleur-de-lis.)
// (now goochie's uploads/eclipse-svgrepo-com.svg, a crescent eclipse, drawn once: EYE_MIRROR off)
static const char* EYE_PATH =
  "M281.278,401.973c-93.772,0-169.796-76.03-169.796-169.82c0-93.779,76.023-169.808,169.796-169.808"
  "c84.951,0,155.143,62.455,167.648,143.896C439.515,90.79,343.027,0,225.158,0C101.066,0,0.467,100.598,0.467,224.703"
  "c0,124.092,100.599,224.691,224.691,224.691c96.768,0,179.01-61.281,210.643-147.062"
  "C409.073,361.056,350.01,401.973,281.278,401.973z";
static const bool EYE_MIRROR = false;  // true: the shape twice, back to back (the knights)
static const float EYE_GAP = 10;  // SVG units between the two knights' backs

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
  // two knights back to back: the original (facing right) with its back edge just right of x = 0, and a mirrored copy
  // (facing left) just left of it (mirroring reverses winding; even-odd doesn't care)
  if (!EYE_MIRROR) return polys;
  float minX = 1e9f;
  for (auto& p : polys)
    for (auto& q : p) minX = std::min(minX, q.x);
  std::vector<std::vector<EyePt>> both;
  for (auto& p : polys) {
    std::vector<EyePt> r, l;
    for (auto& q : p) {
      r.push_back({q.x - minX + EYE_GAP * 0.5f, q.y});
      l.push_back({-(q.x - minX) - EYE_GAP * 0.5f, q.y});
    }
    both.push_back(r); both.push_back(l);
  }
  return both;
}

// the drawn part of the path: its bounding box, measured once
static float EYE_X0 = 0, EYE_Y0 = 0, EYE_X1 = 1, EYE_Y1 = 1;
static const std::vector<std::vector<EyePt>>& eyeShape() {
  static std::vector<std::vector<EyePt>> polys;
  if (polys.empty()) {
    polys = eyePolys();
    EYE_X0 = EYE_Y0 = 1e9f; EYE_X1 = EYE_Y1 = -1e9f;
    for (auto& p : polys)
      for (auto& q : p) {
        EYE_X0 = std::min(EYE_X0, q.x); EYE_X1 = std::max(EYE_X1, q.x);
        EYE_Y0 = std::min(EYE_Y0, q.y); EYE_Y1 = std::max(EYE_Y1, q.y);
      }
  }
  return polys;
}

struct EyeSprite { int w = 0, h = 0, sh = 0, ax = -1, ay = -1, sx = -1, sy = -1, resets = -1; float scale = 0; };
static EyeSprite gEye;

// rasterise at `scale` pixels per SVG unit into the atlas (the eye and its shadow), unless already there
static bool eyeBuild(float scale, int sh) {
  if (gEye.scale == scale && gEye.sh == sh && gEye.resets == g_atlasResets && gEye.ax >= 0) return true;
  const auto& polys = eyeShape();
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
      // swept in quarter-pixel steps with bilinear samples, so thin tips leave a smooth wedge instead of streaks
      float v = 0;
      for (int q = 2; q <= sh * 4; q++) {
        float t = q * 0.25f, fx = x - t, fy = y - t;
        int ix = (int)floorf(fx), iy = (int)floorf(fy);
        float ax = fx - ix, ay = fy - iy;
        float s = (px(ix, iy) * (1 - ax) + px(ix + 1, iy) * ax) * (1 - ay) + (px(ix, iy + 1) * (1 - ax) + px(ix + 1, iy + 1) * ax) * ay;
        v = std::max(v, s);
      }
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
  eyeShape();  // (measures the bounds)
  float scale = std::min(maxW / (EYE_X1 - EYE_X0), maxH / (EYE_Y1 - EYE_Y0));
  // snap to whole 4-pixel steps of width: fewer rebuilds while a window is resized
  float wu = EYE_X1 - EYE_X0;
  scale = floorf(scale * wu / 4) * 4 / wu;
  if (scale * wu < 8 || !eyeBuild(scale, std::max(0, sh))) return;
  float x = floorf(cx - gEye.w * 0.5f), y = floorf(cy - gEye.h * 0.5f);
  const float black[4] = {UI_INK, UI_INK, UI_INK, 1}, white[4] = {1, 1, 1, 1};
  if (gEye.sh > 0) eyeQuad(x, y, gEye.sx, gEye.sy, gEye.w + gEye.sh, gEye.h + gEye.sh, black, gUiShadow);
  eyeQuad(x, y, gEye.ax, gEye.ay, gEye.w, gEye.h, white, gUiFace);
}
