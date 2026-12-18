// Weapon icons: goochie's SVGs (uploads/*.svg, from SVG Repo), their path data copied in here and rasterised at
// runtime by a small SVG path filler (M L H V C S Z, absolute and relative, nonzero winding, analytic horizontal
// coverage over 4 sub-rows per pixel) into the font atlas, once per icon size, so they draw like glyphs: white
// silhouettes with the same short black shadow as text. Only the fills are used (the files' 1-unit white strokes
// and the laser's black class fill are left out: every icon is a plain white shape).
#pragma once

// in W_ order: LASER, RAIL, ROCKET, PLASMA, SHOTGUN, PISTOL
static const char* ICON_D[NW] = {
  // laser.svg (a <polygon>, written as a path)
  "M386.415,193.208 L287.481,193.208 L359.434,0 L161.566,0 L125.585,280.151 L206.528,280.151 L170.557,512 Z",
  // rail.svg
  "m507.641,431.876l-224-384.002c-5.734-9.828-16.258-15.875-27.641-15.875-11.383,0-21.906,6.047-27.641,15.875l-224,384.002"
  "c-5.773,9.898-5.813,22.125-0.109,32.063 5.711,9.938 16.289,16.063 27.75,16.063h448.001c11.461,0 22.039-6.125 27.75-16.063 "
  "5.703-9.938 5.664-22.165-0.11-32.063zm-155.641-95.876h-57.375l20.688,20.688c6.25,6.25 6.25,16.375 0,22.625-3.125,3.125-7.219,"
  "4.687-11.313,4.687-4.094,0-8.188-1.563-11.313-4.688l-20.687-20.687v57.375c0,8.836-7.164,16-16,16s-16-7.164-16-16v-57.375"
  "l-20.688,20.688c-3.125,3.125-7.218,4.687-11.312,4.687-4.094,0-8.188-1.563-11.313-4.688-6.25-6.25-6.25-16.375 0-22.625"
  "l20.688-20.687h-57.375c-8.836,0-16-7.164-16-16s7.164-16 16-16h57.375l-20.688-20.688c-6.25-6.25-6.25-16.375 0-22.625"
  "s16.375-6.25 22.625,0l20.688,20.688v-57.375c0-8.836 7.164-16 16-16s16,7.164 16,16v57.375l20.688-20.688c6.25-6.25 16.375-6.25 "
  "22.625,0s6.25,16.375 0,22.625l-20.688,20.688h57.375c8.836,0 16,7.164 16,16s-7.164,16-16,16z",
  // rocket.svg (three paths, each starting from 0,0: their leading m made absolute M here)
  "M0 24h3.15c-.176-.634-.552-1.906-1.13-4.9l-2.019 4.9z"
  "M10.62 19.1c-.578 2.994-.954 4.266-1.13 4.9h3.15l-2.018-4.9z"
  "M6.317 12.662c-1.268 0-2.297-1.028-2.297-2.297 0-1.268 1.028-2.297 2.297-2.297 1.268 0 2.297 1.028 2.298 2.297 0 1.269-1.029 "
  "2.297-2.298 2.297zm4.525-2.976c-.248-7.249-4.525-9.686-4.525-9.686s-4.278 2.436-4.525 9.686c-.23 6.72 2.268 14.314 2.268 14.314"
  "h4.514s2.498-7.594 2.268-14.314z",
  // plasma.svg
  "M347.23 23.738c-30.88.348-54.187 33.782-38.234 65.9 27.51 55.38-8.916 128.376-33.87 127.078-22.65 3.18-23.026 2.874-39.174 "
  "1.213-16.244 1.693-49.453-53.98-31.032-89.866 13.22-25.754-10.464-53.07-36.617-45.154-30.397 9.2-28.025 44.015-11.676 55.166 "
  "32.177 21.946 45.407 84.595 23.582 100.34-1.68 1.116-3.327 2.28-4.954 3.465 22.32 22.08 50.217 36.42 82.742 38.708 42.065 2.96 "
  "73.905-8.254 94.627-27.026-2.628-2.502-5.35-4.905-8.168-7.197l.467.162c-.466-.28-.918-.583-1.367-.888-1.047-.838-2.105-1.66-3.176"
  "-2.468-29.222-25.908-16.064-108.42 33.96-138.356 24.04-14.386 29.526-66.077-13.504-79.1-4.628-1.4-9.194-2.027-13.606-1.978z"
  "M56.977 58.86c-.834-.016-1.664-.006-2.49.033-6.615.306-12.97 2.392-18.26 6.044-10.443 7.21-17.63 21.37-16.288 37.245 1.343 "
  "15.876 10.833 33.877 35.806 48.824 59.178 35.422 83.054 111.95 65.617 174.63v.003c-13.175 47.362-.92 88.896 24.944 119.317 "
  "25.862 30.42 65.612 49.268 107.082 49.268 49.833 0 86.897-23.327 111.188-53.412 24.29-30.085 34.85-67.278 31.51-91.217-4.508"
  "-32.312-6.234-57.578-1.65-77.62 4.583-20.04 17.547-34.925 37.638-40.415 45.54-12.445 60.74-33.136 62.78-51.156 2.038-18.02"
  "-9.91-36.214-25.96-43.63-26.064-12.042-68.95 9.33-69.312 53.54-.506 61.757-55.606 115.057-142.898 108.917-45.827-3.224-83.848"
  "-27.697-110.668-62.26-26.82-34.566-42.89-79.244-45.998-124.628-1.855-27.076-13.025-41.893-25.704-48.82-5.547-3.03-11.505-4.537"
  "-17.34-4.66z",
  // shotgun.svg (a shotgun shell)
  "M8.5 2.875v18.75c0 1.875 0 1.875 1.875 1.875h11.25c1.875 0 1.875 0 1.875-1.875v-18.75c0-1.875 0-1.875-1.875-1.875h-11.25"
  "c-1.875 0-1.875 0-1.875 1.875zM12.25 4.75h7.5v13.125h-7.5v-13.125zM9.333 26.312h13.333c0.46 0 0.833 0.373 0.833 0.833v3.021"
  "c0 0.46-0.373 0.833-0.833 0.833h-13.333c-0.46 0-0.833-0.373-0.833-0.833v-3.021c0-0.46 0.373-0.833 0.833-0.833z",
  // pistol.svg (a bullet; two paths)
  "M335.738,436.459V184.656c0-4.642-3.752-8.393-8.393-8.393H176.263c-4.642,0-8.393,3.752-8.393,8.393v251.803 "
  "c0,4.642,3.752,8.393,8.393,8.393v8.393c-4.642,0-8.393,3.752-8.393,8.393v33.574c0,4.642,3.752,8.393,8.393,8.393h151.082 "
  "c4.642,0,8.393-3.752,8.393-8.393V461.64c0-4.642-3.752-8.393-8.393-8.393v-8.393 C331.986,444.853,335.738,441.101,335.738,436.459z"
  "M184.656,159.478h134.295c4.642,0,8.393-3.752,8.393-8.393v-8.393c0-55.178-26.364-107.889-70.505-141.01 "
  "c-2.988-2.241-7.084-2.241-10.072,0c-44.141,33.121-70.505,85.831-70.505,141.01v8.393 C176.263,155.726,180.014,159.478,184.656,159.478z",
};

struct IconPt { float x, y; };
// the path flattened into closed polygons (cubics cut into 16 lines)
static void iconParse(const char* s, std::vector<std::vector<IconPt>>& polys) {
  std::vector<IconPt> cur;
  float cx = 0, cy = 0, sx = 0, sy = 0, lcx = 0, lcy = 0;
  bool lastCubic = false;
  char cmd = 0;
  auto sep = [&]() { while (*s == ' ' || *s == ',' || *s == '\n' || *s == '\r' || *s == '\t') s++; };
  auto num = [&](float& v) -> bool {
    sep();
    if (!(*s == '-' || *s == '+' || *s == '.' || (*s >= '0' && *s <= '9'))) return false;
    char* e = nullptr;
    v = strtof(s, &e);
    if (e == s) return false;
    s = e;
    return true;
  };
  auto endPoly = [&]() { if (cur.size() > 2) polys.push_back(cur); cur.clear(); };
  auto cubic = [&](float x1, float y1, float x2, float y2, float x, float y) {
    for (int k = 1; k <= 16; k++) {
      float t = k / 16.0f, m = 1 - t;
      cur.push_back({m * m * m * cx + 3 * m * m * t * x1 + 3 * m * t * t * x2 + t * t * t * x,
                     m * m * m * cy + 3 * m * m * t * y1 + 3 * m * t * t * y2 + t * t * t * y});
    }
    lcx = x2; lcy = y2; cx = x; cy = y; lastCubic = true;
  };
  for (;;) {
    sep();
    if (!*s) break;
    if ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z')) {
      cmd = *s++;
      if (cmd == 'z' || cmd == 'Z') { endPoly(); cx = sx; cy = sy; lastCubic = false; continue; }
    }
    bool rel = cmd >= 'a' && cmd <= 'z';
    char C = (char)(rel ? cmd - 32 : cmd);
    float ox = rel ? cx : 0, oy = rel ? cy : 0;
    float a[6];
    bool ok = true;
    switch (C) {
      case 'M':
        if (!(num(a[0]) && num(a[1]))) { ok = false; break; }
        endPoly();
        cx = sx = a[0] + ox; cy = sy = a[1] + oy;
        cur.push_back({cx, cy});
        cmd = rel ? 'l' : 'L';  // further pairs are lines
        lastCubic = false;
        break;
      case 'L':
        if (!(num(a[0]) && num(a[1]))) { ok = false; break; }
        cx = a[0] + ox; cy = a[1] + oy; cur.push_back({cx, cy}); lastCubic = false;
        break;
      case 'H':
        if (!num(a[0])) { ok = false; break; }
        cx = a[0] + ox; cur.push_back({cx, cy}); lastCubic = false;
        break;
      case 'V':
        if (!num(a[0])) { ok = false; break; }
        cy = a[0] + oy; cur.push_back({cx, cy}); lastCubic = false;
        break;
      case 'C':
        for (int k = 0; k < 6 && ok; k++) ok = num(a[k]);
        if (!ok) break;
        cubic(a[0] + ox, a[1] + oy, a[2] + ox, a[3] + oy, a[4] + ox, a[5] + oy);
        break;
      case 'S': {
        for (int k = 0; k < 4 && ok; k++) ok = num(a[k]);
        if (!ok) break;
        float x1 = lastCubic ? 2 * cx - lcx : cx, y1 = lastCubic ? 2 * cy - lcy : cy;
        cubic(x1, y1, a[0] + ox, a[1] + oy, a[2] + ox, a[3] + oy);
        break;
      }
      default: ok = false;  // (no Q / T / A in these files)
    }
    if (!ok) break;
  }
  endPoly();
}

// coverage (0..255) of the path, fitted (aspect kept) and centred in a box x box bitmap
static void iconRaster(const char* d, int box, std::vector<uint8_t>& out) {
  std::vector<std::vector<IconPt>> polys;
  iconParse(d, polys);
  out.assign((size_t)box * box, 0);
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  for (auto& p : polys) for (auto& q : p) { x0 = minf(x0, q.x); y0 = minf(y0, q.y); x1 = maxf(x1, q.x); y1 = maxf(y1, q.y); }
  if (x1 <= x0 || y1 <= y0) return;
  float sc = box / maxf(x1 - x0, y1 - y0);
  float offX = (box - (x1 - x0) * sc) * 0.5f, offY = (box - (y1 - y0) * sc) * 0.5f;
  for (auto& p : polys) for (auto& q : p) { q.x = (q.x - x0) * sc + offX; q.y = (q.y - y0) * sc + offY; }
  const int SUB = 4;
  std::vector<float> row(box);
  struct Cross { float x; int w; };
  std::vector<Cross> xs;
  for (int py = 0; py < box; py++) {
    std::fill(row.begin(), row.end(), 0.0f);
    for (int j = 0; j < SUB; j++) {
      float y = py + (j + 0.5f) / SUB;
      xs.clear();
      for (auto& p : polys)
        for (size_t k = 0; k < p.size(); k++) {
          const IconPt& a = p[k]; const IconPt& b = p[(k + 1) % p.size()];
          if ((a.y <= y) == (b.y <= y)) continue;
          float t = (y - a.y) / (b.y - a.y);
          xs.push_back({a.x + t * (b.x - a.x), b.y > a.y ? 1 : -1});
        }
      std::sort(xs.begin(), xs.end(), [](const Cross& a, const Cross& b) { return a.x < b.x; });
      int wind = 0;
      for (size_t k = 0; k + 1 < xs.size(); k++) {
        wind += xs[k].w;
        if (!wind) continue;
        float xa = clampf(xs[k].x, 0, (float)box), xb = clampf(xs[k + 1].x, 0, (float)box);
        for (int px = (int)xa; px < box && px < xb; px++) {
          float c = minf(xb, px + 1.0f) - maxf(xa, (float)px);
          if (c > 0) row[px] += c / SUB;
        }
      }
    }
    for (int px = 0; px < box; px++) out[(size_t)py * box + px] = (uint8_t)lroundf(clampf(row[px], 0, 1) * 255);
  }
}

// one icon at one size, in the atlas (see gIconCache in font.h: emptied when the atlas starts over)
static const Glyph& iconGlyph(int icon, int box) {
  for (auto& c : gIconCache) if (c.icon == icon && c.box == box) return c.g;
  std::vector<uint8_t> px;
  iconRaster(ICON_D[icon], box, px);
  int ax, ay;
  if (!atlasAlloc(box, box, ax, ay)) {
    atlasReset();
    gUiShadow.clear(); gUiFace.clear();
    g_atlasFull = false;
    atlasAlloc(box, box, ax, ay);
  }
  for (int y = 0; y < box; y++)
    for (int x = 0; x < box; x++) g_fontPix[(size_t)(ay + y) * FONT_W + ax + x] = px[(size_t)y * box + x];
  gFontDirty = true;
  IconCache c; c.icon = icon; c.box = box; c.g = {ax, ay, box, box, 0, 0, box};
  gIconCache.push_back(c);
  return gIconCache.back().g;
}

// an icon centred on (cx, cy) in a box x box square: white (or r g b), with a solid black shadow down-right of
// shadow pixels, like text. Queued with the text (textFlush), so it lands over panels drawn before it.
static void uiIcon(int icon, float cx, float cy, int box, float r, float g, float b, float a, int shadow) {
  if (icon < 0 || icon >= NW || box < 4) return;
  Glyph gl = iconGlyph(icon, box);
  float x0 = floorf(cx - box * 0.5f + 0.5f), y0 = floorf(cy - box * 0.5f + 0.5f);
  float u0 = (float)gl.ax / FONT_W, v0 = (float)gl.ay / FONT_H, u1 = (float)(gl.ax + gl.w) / FONT_W, v1 = (float)(gl.ay + gl.h) / FONT_H;
  V3 n = {gUiDither ? 1.0f : 0.0f, 0, 1};
  auto quad = [&](std::vector<Vtx>& v, float x, float y, const float* c) {
    float x1 = x + gl.w, y1 = y + gl.h;
    pv(v, {x, y, 0}, n, c, u0, v0); pv(v, {x1, y, 0}, n, c, u1, v0); pv(v, {x1, y1, 0}, n, c, u1, v1);
    pv(v, {x, y, 0}, n, c, u0, v0); pv(v, {x1, y1, 0}, n, c, u1, v1); pv(v, {x, y1, 0}, n, c, u0, v1);
  };
  float sc[4] = {0, 0, 0, a}, fc[4] = {r, g, b, a};
  for (int k = 1; k <= shadow; k++) quad(gUiShadow, x0 + k, y0 + k, sc);
  quad(gUiFace, x0, y0, fc);
}
