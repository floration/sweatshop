// The bleeding eye on the menu (goochie's uploads/eye.svg, "bleeding-eye" from SVG Repo). The SVG path is parsed
// here, filled even-odd with 4x4 supersampling into the font atlas (alpha only), together with a solid down-right
// extruded shadow the same as the text's, and drawn as two quads queued with the text (see textFlush).
#pragma once

// (now goochie's uploads/swords-svgrepo-com.svg, crossed swords from SVG Repo; it replaced the bleeding eye, the
// first crossed swords and the fleur-de-lis). Its four paths sit in a group with transform
// translate(0,511) scale(0.1,-0.1): EYE_TX / EYE_TY below apply that. The drawn bounds are measured from the polygons.
static const char* EYE_PATH =
  "M9336.9,4935.4c-208.7-106.5-366.3-342.9-366.3-551.6c0-44.7-121.4-176.8-585.7-641.1l-585.7-585.7l-372.7,372.7"
  "c-308.8,308.8-372.7,383.4-372.7,432.4c0,187.4-225.8,308.8-402.6,219.4c-213-110.8-172.5-438.8,59.7-502.7"
  "c57.5-14.9,155.5-98,374.8-319.5l298.2-298.2l-176.8-176.8l-174.6-174.7v-285.4v-285.4l283.3,14.9l281.2,14.9"
  "l170.4,168.3l170.4,170.4l336.5-336.5c183.2-183.2,334.4-349.3,334.4-366.3c0-57.5,83.1-168.3,151.2-204.5"
  "c78.8-40.5,204.5-31.9,283.3,19.2c74.5,49,125.7,174.7,108.6,264.1c-19.2,108.6-129.9,217.2-234.3,234.3"
  "c-76.7,10.6-127.8,53.2-475,398.3l-387.6,385.5l590,590c519.7,519.7,600.6,592.1,658.1,592.1"
  "c251.3,0,543.1,264.1,592.1,536.7c19.2,110.7-17.1,232.2-93.7,304.6c-55.4,51.1-85.2,63.9-198.1,70.3"
  "C9488.1,5001.4,9454.1,4992.9,9336.9,4935.4z M7647.9,2664.9c-34.1-200.2-27.7-191.7-193.8-219.4"
  "c-83.1-12.8-153.4-21.3-155.5-19.2c-8.5,8.5,46.9,293.9,57.5,306.7c10.6,8.5,300.3,68.2,308.8,61.8"
  "C7669.2,2792.7,7660.7,2735.2,7647.9,2664.9z"
  "M244.5,4914.1c-38.3-21.3-85.2-66-106.5-98c-55.4-85.2-49-270.5,10.6-391.9c98-204.5,342.9-383.4,526.1-383.4"
  "c83.1,0,100.1-14.9,677.3-592.1l590-590l-368.5-368.5c-285.4-285.4-379.1-366.3-421.7-366.3"
  "c-76.7,0-193.8-83.1-238.5-170.4c-66-129.9-10.6-285.4,123.5-349.3c151.2-72.4,304.6-12.8,372.7,142.7"
  "c25.6,57.5,147,196,338.6,387.6l300.3,298.2l166.1-166.1l164-164h291.8h289.7l-10.6,272.6l-10.6,270.5"
  "l-168.3,170.4l-168.3,170.4l347.2,347.2c189.6,189.6,362.1,345,381.3,345c59.6,0,164,106.5,187.4,191.7"
  "c49,178.9-78.8,340.8-272.6,340.8c-80.9,0-106.5-10.6-176.8-83.1c-63.9-63.9-83.1-100.1-83.1-153.3"
  "c0-66-38.3-110.7-394-466.4l-394-394L1614,3697.9c-581.5,581.5-581.5,581.5-594.2,688"
  "C972.9,4769.2,517.2,5080.2,244.5,4914.1z M2502.2,2696.9l119.3-25.5l23.4-119.3c12.8-66,29.8-136.3,34.1-155.5"
  "c6.4-23.4,0-38.3-19.2-38.3c-68.2,0-283.3,51.1-296.1,70.3c-6.4,12.8-19.2,66-27.7,119.3c-6.4,53.2-17,115-23.4,136.3"
  "C2299.8,2728.8,2331.8,2731,2502.2,2696.9z"
  "M5839.7,1516.9L4955.8,633L4106,1480.7l-847.7,845.6l10.7-270.5l10.6-272.6h-291.8h-289.7l851.9-851.9L4402,79.3"
  "L2568.2-1756.7L734.4-3594.7L564-3871.6C385.1-4163.4,189.2-4534,165.7-4632c-6.4-32-4.3-61.8,6.4-70.3"
  "c59.6-36.2,647.5,264.1,1024.5,523.9c147,100.1,749.7,692.2,3130.9,3075.5l2949.9,2949.8l-279-12.8l-281.1-14.9"
  "l12.8,291.8c4.3,159.7,6.4,289.7,2.1,289.7C6727.8,2400.8,6325.3,2002.5,5839.7,1516.9z"
  "M5556.4-534.1l-270.5-270.5L6983.4-2500C8813-4323.1,8700.1-4223,9256-4542.5c232.1-134.2,453.7-234.3,513.3-234.3"
  "c76.7,0,10.6,183.2-217.3,592.1c-276.9,498.4-238.5,455.8-2027.6,2247C6604.3-1015.4,5846.1-261.5,5839.7-261.5"
  "S5705.5-382.9,5556.4-534.1z";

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
  // the group transform: translate(0,511) scale(0.1,-0.1) (the flip reverses winding; even-odd doesn't care)
  for (auto& p : polys)
    for (auto& q : p) { q.x = q.x * 0.1f; q.y = 511 - q.y * 0.1f; }
  return polys;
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
  eyeShape();  // (measures the bounds)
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
