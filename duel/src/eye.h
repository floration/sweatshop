// The bleeding eye on the menu (goochie's uploads/eye.svg, "bleeding-eye" from SVG Repo). The SVG path is parsed
// here, filled even-odd with 4x4 supersampling into the font atlas (alpha only), together with a solid down-right
// extruded shadow the same as the text's, and drawn as two quads queued with the text (see textFlush).
#pragma once

static const char* EYE_PATH =
  "M1.53 10.104l0-0-0-0zM1.53 10.104c1.687 3.084 3.637 4.794 3.644 8.252 0.002 1.374-1.003 1.841-1.003 2.879 0 0.567 "
  "0.725 1.13 1.312 1.13 0.574 0 1.348-0.605 1.348-1.202 0-1.032-0.964-1.41-0.964-2.624 0-4.068 7.063-1.541 7.398 "
  "4.118 0.171 2.894-1.421 3.089-1.421 4.482 0 1.116 0.734 1.531 1.494 1.531 0.743 0 1.348-0.355 1.348-1.531 0-0.961-"
  "1.276-1.583-1.239-4.446 0.078-5.998 5.074-3.994 5.357 2.296 0.084 1.866-1.203 2.521-1.203 3.972 0 0.807 0.626 1.385 "
  "1.312 1.385 0.67 0 1.385-0.608 1.385-1.458 0-1.53-1.278-2.071-1.239-3.972 0.14-6.893 4.328-11.686 5.102-4.847 0.185 "
  "1.636-0.984 2.22-0.984 3.681 0 0.87 0.596 1.494 1.166 1.494 0.583 0 1.13-0.595 1.13-1.421 0-1.413-1.187-2.103-0.984-"
  "3.79 0.761-6.337 4.365-7.4 6.086-9.928-7.623-11.055-23.096-11.073-29.044-0zM3.168 10.101v0c5.177-9.274 19.619-9.291 "
  "25.768 0.309-9.348 6.764-17.486 6.775-25.768-0.309zM20.825 9.259c0 2.806-2.275 5.081-5.081 5.081s-5.081-2.275-5.081-"
  "5.081 2.275-5.081 5.081-5.081 5.081 2.275 5.081 5.081zM17.532 9.062c0 1.006-0.816 1.822-1.822 1.822s-1.822-0.816-"
  "1.822-1.822 0.816-1.822 1.822-1.822c1.006 0 1.822 0.816 1.822 1.822z";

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
static const float EYE_X0 = 1.4f, EYE_Y0 = 1.6f, EYE_X1 = 30.7f, EYE_Y1 = 30.5f;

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
  scale = floorf(scale * 4) / 4;  // fewer rebuilds while a window is resized
  if (scale < 1 || !eyeBuild(scale, std::max(0, sh))) return;
  float x = floorf(cx - gEye.w * 0.5f), y = floorf(cy - gEye.h * 0.5f);
  const float black[4] = {0, 0, 0, 1}, white[4] = {1, 1, 1, 1};
  if (gEye.sh > 0) eyeQuad(x, y, gEye.sx, gEye.sy, gEye.w + gEye.sh, gEye.h + gEye.sh, black, gUiShadow);
  eyeQuad(x, y, gEye.ax, gEye.ay, gEye.w, gEye.h, white, gUiFace);
}
