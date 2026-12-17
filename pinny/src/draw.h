// Everything you see: the procedurally painted playfield artwork (a 1024x2048 texture), the static table mesh
// (cabinet, walls, rails, rubbers, posts, the wire ramp, the neon backboard), the moving parts every frame
// (flippers, balls, bumpers, drop targets, spinner, plunger, inserts and their glow, sparks), the camera, and the
// 2D overlay: the orange dot-matrix display and the side panels.
#pragma once

// ---- lamps (inserts) ------------------------------------------------------------------------------------------------
enum { L_SHOOT, L_BX2, L_BX3, L_BX4, L_BX5, L_BX6, L_EB, L_LOCK, L_DROP0, L_DROP1, L_DROP2, L_RAMP, L_JACK, L_ORBIT,
       L_KICK, L_LANE0, L_LANE1, L_LANE2, L_SPIN, L_COMBO, L_SAUCER, L_COUNT };
enum { SH_CIRCLE, SH_ARROW, SH_RECT, SH_TRI };
struct Insert { V2 p; int shape; float size, ang; Col c; int lamp; const char* label; };
static const Insert kInserts[] = {
  {{24.0f, 11.0f}, SH_CIRCLE, 1.5f, 0, {1.0f, 0.25f, 0.15f, 1}, L_SHOOT, "SHOOT AGAIN"},
  {{18.0f, 25.5f}, SH_CIRCLE, 0.95f, 0, {1.0f, 0.75f, 0.15f, 1}, L_BX2, "2X"},
  {{21.0f, 26.6f}, SH_CIRCLE, 0.95f, 0, {1.0f, 0.75f, 0.15f, 1}, L_BX3, "3X"},
  {{24.0f, 27.0f}, SH_CIRCLE, 0.95f, 0, {1.0f, 0.75f, 0.15f, 1}, L_BX4, "4X"},
  {{27.0f, 26.6f}, SH_CIRCLE, 0.95f, 0, {1.0f, 0.75f, 0.15f, 1}, L_BX5, "5X"},
  {{30.0f, 25.5f}, SH_CIRCLE, 0.95f, 0, {1.0f, 0.75f, 0.15f, 1}, L_BX6, "6X"},
  {{24.0f, 31.6f}, SH_CIRCLE, 1.25f, 0, {1.0f, 0.15f, 0.3f, 1}, L_EB, "EXTRA BALL"},
  {{24.0f, 36.4f}, SH_ARROW, 1.9f, PI / 2, {0.2f, 1.0f, 0.4f, 1}, L_LOCK, "LOCK"},
  {{kDropX[0], 39.6f}, SH_RECT, 1.0f, 0, {1.0f, 0.55f, 0.1f, 1}, L_DROP0, ""},
  {{kDropX[1], 39.6f}, SH_RECT, 1.0f, 0, {1.0f, 0.55f, 0.1f, 1}, L_DROP1, ""},
  {{kDropX[2], 39.6f}, SH_RECT, 1.0f, 0, {1.0f, 0.55f, 0.1f, 1}, L_DROP2, ""},
  {{35.75f, 47.0f}, SH_ARROW, 2.3f, 1.42f, {0.15f, 0.65f, 1.0f, 1}, L_RAMP, "RAMP"},
  {{35.4f, 42.6f}, SH_CIRCLE, 1.1f, 0, {1.0f, 0.15f, 0.15f, 1}, L_JACK, "JACKPOT"},
  {{2.7f, 47.5f}, SH_ARROW, 1.7f, PI / 2, {1.0f, 0.85f, 0.1f, 1}, L_ORBIT, "ORBIT"},
  {{1.7f, 13.5f}, SH_CIRCLE, 0.85f, 0, {1.0f, 0.3f, 0.1f, 1}, L_KICK, ""},
  {{kLaneX[0], 94.5f}, SH_CIRCLE, 1.0f, 0, {0.3f, 0.9f, 1.0f, 1}, L_LANE0, "P"},
  {{kLaneX[1], 94.5f}, SH_CIRCLE, 1.0f, 0, {0.3f, 0.9f, 1.0f, 1}, L_LANE1, "I"},
  {{kLaneX[2], 94.5f}, SH_CIRCLE, 1.0f, 0, {0.3f, 0.9f, 1.0f, 1}, L_LANE2, "N"},
  {{2.7f, 57.0f}, SH_CIRCLE, 0.8f, 0, {0.9f, 0.4f, 1.0f, 1}, L_SPIN, ""},
  {{24.0f, 52.4f}, SH_TRI, 1.2f, PI / 2, {1.0f, 0.5f, 0.9f, 1}, L_SAUCER, ""},
};
static const int NINS = sizeof kInserts / sizeof kInserts[0];

static inline float blink(float hz, float duty = 0.5f) { float f = G.t * hz; return f - floorf(f) < duty ? 1.0f : 0.0f; }
// how lit a lamp is, 0..1 (attract mode runs a chase over all of them)
static float lampLevel(int id) {
  if (G.state == GS_ATTRACT || G.state == GS_OVER) {
    float ph = G.t * 1.7f - id * 0.17f;
    return powf(0.5f + 0.5f * sinf(ph * 2 * PI), 4.0f);
  }
  switch (id) {
    case L_SHOOT: return G.saveT > 3 ? 1 : G.saveT > 0 ? blink(6) : (G.extraBalls > 0 ? 1 : 0);
    case L_BX2: case L_BX3: case L_BX4: case L_BX5: case L_BX6: return G.bonusX >= id - L_BX2 + 2 ? 1 : 0;
    case L_EB: return G.ebLit ? blink(3) : 0;
    case L_LOCK: return G.lockLit ? blink(4) : G.locks > 0 ? 0.35f : 0;
    case L_DROP0: case L_DROP1: case L_DROP2: return gDropDown[id - L_DROP0] ? 1 : (G.fDrop[id - L_DROP0] > 0 ? 1 : 0);
    case L_RAMP: return G.multiball ? blink(5) : G.comboT > 0 ? blink(8) : (G.fRamp > 0 ? 1 : 0.15f + 0.85f * blink(1.2f, 0.3f));
    case L_JACK: return G.multiball ? blink(3, 0.6f) : 0;
    case L_ORBIT: return G.comboT > 0 ? blink(8) : (G.fOrbit > 0 ? 1 : 0);
    case L_KICK: return gKickbackLit ? 1 : 0;
    case L_LANE0: case L_LANE1: case L_LANE2: {
      int i = id - L_LANE0;
      if (G.skillLive && i == G.skillLane) return blink(6);
      return G.lanes[i] ? 1 : (G.fLane[i] > 0 ? 1 : 0);
    }
    case L_SPIN: return G.fSpin > 0 ? 1 : 0;
    case L_SAUCER: return G.lockLit || G.ebLit ? blink(4) : 0;
  }
  return 0;
}

// ---- playfield artwork --------------------------------------------------------------------------------------------
static const int FTW = 1024, FTH = 2048;
static std::vector<float> gFT;  // rgb floats
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float hashf(int x, int y) { return (hash2(x, y) & 0xFFFFFF) / 16777216.0f; }
static float vnoise(float x, float y) {
  int ix = (int)floorf(x), iy = (int)floorf(y);
  float fx = x - ix, fy = y - iy;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  float a = hashf(ix, iy), b = hashf(ix + 1, iy), c = hashf(ix, iy + 1), d = hashf(ix + 1, iy + 1);
  return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm(float x, float y) {
  float s = 0, a = 0.5f;
  for (int i = 0; i < 4; i++) { s += vnoise(x, y) * a; x = x * 2.03f + 17; y = y * 2.03f + 5; a *= 0.5f; }
  return s;
}
static inline void texelToTable(int tx, int ty, float& x, float& y) {
  x = (tx + 0.5f) / FTW * 52.0f;
  y = (1.0f - (ty + 0.5f) / FTH) * 113.0f - 6.0f;
}
static inline void tableToTexel(float x, float y, int& tx, int& ty) {
  tx = (int)floorf(x / 52.0f * FTW);
  ty = (int)floorf((1.0f - (y + 6.0f) / 113.0f) * FTH);
}
static inline void blendT(int tx, int ty, Col c, float a) {
  if (tx < 0 || ty < 0 || tx >= FTW || ty >= FTH || a <= 0) return;
  float* p = &gFT[((size_t)ty * FTW + tx) * 3];
  p[0] += (c.r - p[0]) * a; p[1] += (c.g - p[1]) * a; p[2] += (c.b - p[2]) * a;
}
// paint by signed distance (cm, negative inside) over a table-space box, anti-aliased over ~one texel
template <class F> static void paintSD(float x0, float y0, float x1, float y1, Col c, float alpha, F sd) {
  int ta, tb, tc, td;
  tableToTexel(x0, y1, ta, tb);
  tableToTexel(x1, y0, tc, td);
  float aa = 52.0f / FTW;
  for (int ty = std::max(0, tb - 1); ty <= std::min(FTH - 1, td + 1); ty++)
    for (int tx = std::max(0, ta - 1); tx <= std::min(FTW - 1, tc + 1); tx++) {
      float x, y; texelToTable(tx, ty, x, y);
      float d = sd(x, y);
      float a = clampf(0.5f - d / aa, 0, 1) * alpha;
      if (a > 0) blendT(tx, ty, c, a);
    }
}
static void paintCircle(V2 c, float r, Col col, float a = 1) {
  paintSD(c.x - r - 0.2f, c.y - r - 0.2f, c.x + r + 0.2f, c.y + r + 0.2f, col, a, [&](float x, float y) { return len(V2{x, y} - c) - r; });
}
static void paintRing(V2 c, float r0, float r1, Col col, float a = 1) {
  paintSD(c.x - r1 - 0.2f, c.y - r1 - 0.2f, c.x + r1 + 0.2f, c.y + r1 + 0.2f, col, a, [&](float x, float y) {
    float d = len(V2{x, y} - c);
    return maxf(r0 - d, d - r1);
  });
}
static float sdSeg(V2 p, V2 a, V2 b) { V2 q = closestOnSeg(p, a, b, nullptr); return len(p - q); }
static void paintLine(V2 a, V2 b, float w, Col col, float al = 1) {
  paintSD(minf(a.x, b.x) - w - 0.2f, minf(a.y, b.y) - w - 0.2f, maxf(a.x, b.x) + w + 0.2f, maxf(a.y, b.y) + w + 0.2f, col, al,
          [&](float x, float y) { return sdSeg({x, y}, a, b) - w; });
}
// a convex polygon (any winding)
static void paintPoly(const std::vector<V2>& P, Col col, float al = 1, float grow = 0) {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  for (auto& p : P) { x0 = minf(x0, p.x); y0 = minf(y0, p.y); x1 = maxf(x1, p.x); y1 = maxf(y1, p.y); }
  float area = 0;
  int n = (int)P.size();
  for (int i = 0; i < n; i++) { V2 a = P[i], b = P[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
  float s = area >= 0 ? 1.0f : -1.0f;
  paintSD(x0 - grow - 0.2f, y0 - grow - 0.2f, x1 + grow + 0.2f, y1 + grow + 0.2f, col, al, [&](float x, float y) {
    float d = -1e9f;
    for (int i = 0; i < n; i++) {
      V2 a = P[i], b = P[(i + 1) % n], e = b - a;
      V2 on = norm(V2{e.y, -e.x}) * s;
      d = maxf(d, dot(V2{x, y} - a, on));
    }
    return d - grow;
  });
}
static std::vector<V2> insertShape(const Insert& in, float grow) {
  std::vector<V2> P;
  float s = in.size + grow;
  V2 ax = {cosf(in.ang), sinf(in.ang)}, ay = perp(ax);
  auto T = [&](float u, float v) { return in.p + ax * u + ay * v; };
  if (in.shape == SH_ARROW) {
    P = {T(s * 1.1f, 0), T(-s * 0.2f, s * 0.75f), T(-s * 0.9f, s * 0.5f), T(-s * 0.9f, -s * 0.5f), T(-s * 0.2f, -s * 0.75f)};
  } else if (in.shape == SH_RECT) {
    P = {T(-s * 1.2f, -s * 0.45f), T(s * 1.2f, -s * 0.45f), T(s * 1.2f, s * 0.45f), T(-s * 1.2f, s * 0.45f)};
  } else if (in.shape == SH_TRI) {
    P = {T(s, 0), T(-s * 0.6f, s * 0.85f), T(-s * 0.6f, -s * 0.85f)};
  } else {
    for (int i = 0; i < 20; i++) P.push_back(in.p + V2{cosf(i * PI / 10), sinf(i * PI / 10)} * s);
  }
  return P;
}
// text painted on the playfield: px = size of one font pixel in cm, centred on (cx, cy)
static void paintText(float cx, float cy, const char* s, float px, Col top, Col bot, float outline = 0, Col oc = {0, 0, 0, 1}) {
  float w = textW(s) * px, x0 = cx - w / 2, ytop = cy + 3.5f * px;
  for (int pass = outline > 0 ? 0 : 1; pass < 2; pass++)
    for (int i = 0; s[i]; i++)
      for (int gy = 0; gy < 7; gy++)
        for (int gx = 0; gx < 5; gx++) {
          if (!glyphPix(s[i], gx, gy)) continue;
          float X = x0 + (i * 6 + gx) * px, Y = ytop - (gy + 1) * px;
          float g = outline > 0 && pass == 0 ? outline : 0;
          Col c = pass == 0 ? oc : (gy < 3 ? top : bot);
          if (pass == 1 && gy == 0) c = col(minf(1, top.r + 0.3f), minf(1, top.g + 0.3f), minf(1, top.b + 0.3f));
          std::vector<V2> q = {{X - g, Y - g}, {X + px + g, Y - g}, {X + px + g, Y + px + g}, {X - g, Y + px + g}};
          paintPoly(q, c, 1);
        }
}

static void buildFieldTexture() {
  gFT.assign((size_t)FTW * FTH * 3, 0);
  // the base: deep indigo to violet with drifting nebula clouds, starfield and a halftone wash
  for (int ty = 0; ty < FTH; ty++)
    for (int tx = 0; tx < FTW; tx++) {
      float x, y; texelToTable(tx, ty, x, y);
      float k = clampf((y + 6) / 113.0f, 0, 1);
      V3 c = lerp3(v3(0.02f, 0.03f, 0.10f), v3(0.07f, 0.02f, 0.15f), k);
      float n1 = fbm(x * 0.07f, y * 0.07f), n2 = fbm(x * 0.05f + 40, y * 0.05f + 9);
      c += v3(0.0f, 0.24f, 0.34f) * smooth01((n1 - 0.48f) * 3.2f);
      c += v3(0.26f, 0.02f, 0.2f) * smooth01((n2 - 0.55f) * 3.0f);
      // stars
      int sx = (int)floorf(x / 0.45f), sy = (int)floorf(y / 0.45f);
      float h = hashf(sx + 1000, sy + 77);
      if (h > 0.975f) {
        float cx = (sx + 0.2f + 0.6f * hashf(sx, sy)) * 0.45f, cy = (sy + 0.2f + 0.6f * hashf(sy, sx)) * 0.45f;
        float d = len(V2{x - cx, y - cy});
        c += v3(0.9f, 0.9f, 1.0f) * maxf(0, 1 - d / 0.09f) * (h - 0.975f) * 40;
      }
      // rays behind the pop bumpers
      V2 bc = {21.8f, 68.5f};
      V2 d = V2{x, y} - bc;
      float r = len(d);
      if (r < 24) {
        float a = atan2f(d.y, d.x);
        float ray = (fmodf(a * 16 / PI + 64, 2.0f) < 1.0f) ? 1.0f : 0.0f;
        c += v3(0.12f, 0.05f, 0.16f) * ray * (1 - r / 24) * (1 - r / 24);
      }
      // halftone dots fading up the lower playfield
      if (y > 6 && y < 46) {
        float s = 0.8f;
        float u = (x + y) * 0.7071f / s, v = (x - y) * 0.7071f / s;
        float fu = u - floorf(u) - 0.5f, fv = v - floorf(v) - 0.5f;
        float rr = (1 - (y - 6) / 40.0f) * 0.38f;
        if (fu * fu + fv * fv < rr * rr) c += v3(0.16f, 0.03f, 0.14f);
      }
      float* p = &gFT[((size_t)ty * FTW + tx) * 3];
      p[0] = c.x; p[1] = c.y; p[2] = c.z;
    }
  Col black = {0.01f, 0.01f, 0.02f, 1};
  // shooter lane: dark brushed metal with chevrons
  paintSD(48.2f, -6, 52, 80, col(0.09f, 0.09f, 0.11f), 1, [](float x, float y) { return maxf(48.3f - x, -1.0f + 0 * y); });
  for (int i = 0; i < 9; i++) {
    float y = 14 + i * 7.0f;
    paintLine({49.0f, y}, {50.2f, y + 1.4f}, 0.18f, col(0.9f, 0.5f, 0.1f), 0.8f);
    paintLine({51.4f, y}, {50.2f, y + 1.4f}, 0.18f, col(0.9f, 0.5f, 0.1f), 0.8f);
  }
  // lane bands: inlanes cyan, outlanes red
  for (int sgn = 0; sgn < 2; sgn++) {
    auto M = [&](V2 p) { return sgn ? mir(p) : p; };
    paintLine(M({1.7f, 12}), M({1.7f, 33}), 1.1f, col(0.45f, 0.04f, 0.06f), 0.55f);
    paintLine(M({5.7f, 22.5f}), M({5.7f, 33}), 1.2f, col(0.02f, 0.3f, 0.4f), 0.6f);
    paintLine(M({5.7f, 22.0f}), M({13.5f, 17.6f}), 1.3f, col(0.02f, 0.3f, 0.4f), 0.6f);
    // slingshot shadow halo
    std::vector<V2> tri = {M({8.0f, 31.0f}), M({8.0f, 24.0f}), M({13.8f, 20.6f})};
    paintPoly(tri, col(0.9f, 0.2f, 0.6f), 0.35f, 1.4f);
  }
  // bumper rings
  for (int i = 0; i < 3; i++) {
    paintRing(kBumper[i], 3.1f, 3.6f, col(0.9f, 0.8f, 0.3f), 0.5f);
    paintCircle(kBumper[i], 3.1f, col(0.05f, 0.02f, 0.1f), 0.7f);
  }
  // the saucer's target ring and the lock zone
  paintRing(kSaucer, 2.2f, 2.6f, col(1.0f, 0.4f, 0.8f), 0.7f);
  paintRing(kSaucer, 3.0f, 3.2f, col(1.0f, 0.4f, 0.8f), 0.4f);
  // orbit lane floor
  paintSD(0, 54, kOrbitX, 80, col(0.03f, 0.02f, 0.08f), 0.6f, [](float x, float y) { return maxf(x - kOrbitX, maxf(54 - y, y - 80)); });
  // ramp entrance runway
  paintSD(kRampX0, 40, kRampX1, 57.6f, col(0.02f, 0.18f, 0.32f), 0.55f, [](float x, float y) { return maxf(maxf(kRampX0 - x, x - kRampX1), maxf(40 - y, y - 57.6f)); });
  // inserts: dark cups with a thin bright rim, then their labels
  for (int i = 0; i < NINS; i++) {
    const Insert& in = kInserts[i];
    paintPoly(insertShape(in, 0.45f), black, 0.9f);
    paintPoly(insertShape(in, 0.2f), col(in.c.r * 0.6f, in.c.g * 0.6f, in.c.b * 0.6f), 0.9f);
    paintPoly(insertShape(in, 0.0f), col(in.c.r * 0.12f, in.c.g * 0.12f, in.c.b * 0.12f), 1);
  }
  Col lt = col(1.0f, 0.95f, 0.8f), lb = col(1.0f, 0.7f, 0.3f);
  paintText(24, 8.2f, "SHOOT AGAIN", 0.2f, lt, lb, 0.06f);
  paintText(24, 29.3f, "EXTRA BALL", 0.2f, lt, lb, 0.06f);
  paintText(24, 33.9f, "LOCK", 0.22f, col(0.6f, 1, 0.7f), col(0.2f, 0.9f, 0.4f), 0.06f);
  paintText(35.75f, 50.9f, "RAMP", 0.24f, col(0.6f, 0.9f, 1), col(0.2f, 0.6f, 1), 0.06f);
  paintText(35.6f, 40.6f, "JACKPOT", 0.2f, col(1, 0.6f, 0.5f), col(1, 0.2f, 0.2f), 0.06f);
  paintText(2.85f, 51.0f, "ORBIT", 0.15f, col(1, 1, 0.6f), col(1, 0.8f, 0.1f), 0.05f);
  paintText(24.0f, 23.4f, "BONUS", 0.18f, lt, lb, 0.05f);
  const char* bx[] = {"2X", "3X", "4X", "5X", "6X"};
  for (int i = 0; i < 5; i++) paintText(kInserts[1 + i].p.x, kInserts[1 + i].p.y, bx[i], 0.17f, col(0.1f, 0.05f, 0), col(0.1f, 0.05f, 0));
  const char* ln[] = {"P", "I", "N"};
  for (int i = 0; i < 3; i++) paintText(kLaneX[i], 94.5f, ln[i], 0.22f, col(0.02f, 0.1f, 0.15f), col(0.02f, 0.1f, 0.15f));
  paintText(1.7f, 11.2f, "K", 0.2f, lt, lb, 0.05f);
  // the logo between the slingshots
  paintText(24.0f, 18.4f, "PINNY", 0.66f, col(1.0f, 0.92f, 0.3f), col(1.0f, 0.4f, 0.1f), 0.16f, col(0.25f, 0.0f, 0.2f));
  paintText(24.0f, 14.9f, "* HIGHWAIST TABLES *", 0.11f, col(0.9f, 0.7f, 1.0f), col(0.7f, 0.4f, 1.0f));
  // top arch lettering
  paintText(26.0f, 101.0f, "SHOOT FOR THE STARS", 0.2f, col(0.8f, 0.9f, 1), col(0.4f, 0.7f, 1), 0.06f);
}
static void uploadFieldTexture() {
  std::vector<std::vector<uint8_t>> levels;
  std::vector<float> cur = gFT;
  int w = FTW, h = FTH;
  for (;;) {
    std::vector<uint8_t> l((size_t)w * h * 4);
    for (size_t i = 0; i < (size_t)w * h; i++) {
      for (int k = 0; k < 3; k++) l[i * 4 + k] = (uint8_t)clampf(sqrtf(clampf(cur[i * 3 + k], 0, 1)) * 255.0f + 0.5f, 0, 255);
      l[i * 4 + 3] = 255;
    }
    levels.push_back(std::move(l));
    if (w == 1 && h == 1) break;
    int nw = std::max(1, w / 2), nh = std::max(1, h / 2);
    std::vector<float> nx((size_t)nw * nh * 3);
    for (int y = 0; y < nh; y++)
      for (int x = 0; x < nw; x++)
        for (int k = 0; k < 3; k++) {
          int x0 = std::min(w - 1, x * 2), x1 = std::min(w - 1, x * 2 + 1), y0 = std::min(h - 1, y * 2), y1 = std::min(h - 1, y * 2 + 1);
          nx[((size_t)y * nw + x) * 3 + k] = 0.25f * (cur[((size_t)y0 * w + x0) * 3 + k] + cur[((size_t)y0 * w + x1) * 3 + k] +
                                                        cur[((size_t)y1 * w + x0) * 3 + k] + cur[((size_t)y1 * w + x1) * 3 + k]);
        }
    cur.swap(nx); w = nw; h = nh;
  }
  rendererFieldTexture(FTW, FTH, levels);
}
// (the texture is stored square-rooted so the 8 bits spend more steps on the dark colours; world.frag squares it)

// ---- static table mesh ---------------------------------------------------------------------------------------------
static std::vector<Vtx> gStatic, gStaticA;
static const Col C_CHROME = {0.95f, 0.95f, 1.0f, 1}, C_RUBBER = {0.05f, 0.05f, 0.06f, 1};
static const Col C_WOOD = {0.32f, 0.12f, 0.06f, 1}, C_DARK = {0.04f, 0.03f, 0.07f, 1};

static void wallStrip(std::vector<Vtx>& v, V2 a, V2 b, float h) {
  // an inner wall face: chrome band at the bottom, painted dark above
  V2 d = norm(b - a), n = perp(d);
  quad(v, v3(a, 0), v3(b, 0), v3(b, 1.4f), v3(a, 1.4f), v3(n, 0), C_CHROME, MAT_CHROME);
  quad(v, v3(a, 1.4f), v3(b, 1.4f), v3(b, h), v3(a, h), v3(n, 0), col(0.08f, 0.04f, 0.14f), MAT_PLASTIC);
}

static void buildStatic() {
  auto& v = gStatic;
  v.clear(); gStaticA.clear();
  // playfield
  for (int j = 0; j < 24; j++)
    for (int i = 0; i < 8; i++) {
      float x0 = i * 6.5f, x1 = x0 + 6.5f, y0 = -6 + j * 113.0f / 24, y1 = y0 + 113.0f / 24;
      quad(v, {x0, y0, 0}, {x1, y0, 0}, {x1, y1, 0}, {x0, y1, 0}, {0, 0, 1}, col(1, 1, 1), MAT_FIELD);
    }
  // the deck outside the arch and the arch wall
  const float DH = 3.6f;
  const int AN = 48;
  for (int i = 0; i < AN; i++) {
    float a0 = PI - PI * i / AN, a1 = PI - PI * (i + 1) / AN;
    V2 p0 = kArcC + V2{cosf(a0), sinf(a0)} * (kArcR + 0.25f), p1 = kArcC + V2{cosf(a1), sinf(a1)} * (kArcR + 0.25f);
    auto edge = [&](V2 p, float a) {
      V2 d = {cosf(a), sinf(a)};
      float t = 1e9f;
      if (d.y > 1e-4f) t = minf(t, (107.0f - p.y) / d.y);
      if (d.x < -1e-4f) t = minf(t, (0.0f - p.x) / d.x);
      if (d.x > 1e-4f) t = minf(t, (52.0f - p.x) / d.x);
      return p + d * t;
    };
    V2 q0 = edge(p0, a0), q1 = edge(p1, a1);
    quad(v, v3(p0, DH), v3(p1, DH), v3(q1, DH), v3(q0, DH), {0, 0, 1}, col(0.07f, 0.03f, 0.12f), MAT_PLASTIC);
    wallStrip(v, p1, p0, DH);
    // neon trim along the arch
    quad(v, v3(p0, DH + 0.02f), v3(p1, DH + 0.02f), v3(p1 + norm(p1 - kArcC) * 0.35f, DH + 0.02f), v3(p0 + norm(p0 - kArcC) * 0.35f, DH + 0.02f),
         {0, 0, 1}, col(1.6f, 0.25f, 1.2f), MAT_EMIT);
  }
  // side walls of the playfield
  wallStrip(v, {0.25f, -6}, {0.25f, 80}, DH);
  wallStrip(v, {51.75f, 80}, {51.75f, -6}, DH);
  // cabinet: side rails (wood with a chrome cap), lockdown bar, backboard
  box(v, {-4.5f, -12, -30}, {0, 108, DH + 1.6f}, C_WOOD, MAT_WOOD);
  box(v, {52, -12, -30}, {56.5f, 108, DH + 1.6f}, C_WOOD, MAT_WOOD);
  box(v, {-4.8f, -12, DH + 1.6f}, {-0.3f, 108, DH + 2.3f}, col(0.3f, 0.3f, 0.34f), MAT_CHROME);
  box(v, {52.3f, -12, DH + 1.6f}, {56.8f, 108, DH + 2.3f}, col(0.3f, 0.3f, 0.34f), MAT_CHROME);
  box(v, {-4.8f, -12.5f, DH + 0.6f}, {56.8f, -8.0f, DH + 2.6f}, col(0.35f, 0.35f, 0.4f), MAT_CHROME);
  box(v, {0, -8.0f, -30}, {52, -6.0f, DH}, C_WOOD, MAT_WOOD);
  box(v, {-4.5f, 107, -30}, {56.5f, 110, 36}, col(0.05f, 0.03f, 0.08f), MAT_PLASTIC);
  // neon sign on the backboard: the font's pixels as glowing tubes
  {
    const char* s = "PINNY";
    float px = 1.55f, w = textW(s) * px, x0 = 26 - w / 2, z0 = 26;
    for (int i = 0; s[i]; i++)
      for (int gy = 0; gy < 7; gy++)
        for (int gx = 0; gx < 5; gx++)
          if (glyphPix(s[i], gx, gy)) {
            float X = x0 + (i * 6 + gx) * px, Z = z0 - gy * px;
            box(v, {X + 0.15f, 106.3f, Z - px + 0.15f}, {X + px - 0.15f, 106.9f, Z - 0.15f}, col(3.2f, 0.5f, 2.4f), MAT_EMIT);
          }
  }
  // apron
  {
    std::vector<V2> ap = {{0.0f, -6}, {48.2f, -6}, {48.2f, 3.2f}, {34.0f, 5.6f}, {24.0f, 6.0f}, {14.0f, 5.6f}, {0.0f, 3.2f}};
    extrude(v, ap, 0, 2.4f, col(0.3f, 0.05f, 0.25f), col(0.12f, 0.02f, 0.12f), MAT_PLASTIC, MAT_PLASTIC, true);
    // instruction cards
    quad(v, {3, -4.5f, 2.42f}, {15, -4.5f, 2.42f}, {15, 1.5f, 2.42f}, {3, 1.5f, 2.42f}, {0, 0, 1}, col(0.85f, 0.82f, 0.75f), MAT_PLASTIC);
    quad(v, {33, -4.5f, 2.42f}, {45, -4.5f, 2.42f}, {45, 1.5f, 2.42f}, {33, 1.5f, 2.42f}, {0, 0, 1}, col(0.85f, 0.82f, 0.75f), MAT_PLASTIC);
    // the text on the cards, as tiny dark boxes
    const char* L1[] = {"RAMP: JACKPOT", "TARGETS: LOCK", "2 LOCKS: MULTI", "3 RAMPS: XBALL"};
    const char* L2[] = {"ORBITS: KICKBK", "LANES: BONUS X", "COMBOS: 4 SEC", "UP: NUDGE"};
    for (int card = 0; card < 2; card++)
      for (int li = 0; li < 4; li++) {
        const char* s = card == 0 ? L1[li] : L2[li];
        float px = 0.13f, x0 = (card ? 39.0f : 9.0f) - textW(s) * px / 2, yt = 0.7f - li * 1.4f;
        for (int i = 0; s[i]; i++)
          for (int gy = 0; gy < 7; gy++)
            for (int gx = 0; gx < 5; gx++)
              if (glyphPix(s[i], gx, gy)) {
                float X = x0 + (i * 6 + gx) * px, Y = yt - gy * px;
                quad(v, {X, Y - px, 2.44f}, {X + px, Y - px, 2.44f}, {X + px, Y, 2.44f}, {X, Y, 2.44f}, {0, 0, 1}, col(0.15f, 0.05f, 0.2f), MAT_PLASTIC);
              }
      }
  }
  // walls from the physics description
  for (auto& s : gSegs) {
    if (s.kind == K_WALL || s.kind == K_DROP || s.kind == K_GATE) continue;
    if (s.kind == K_RAIL || s.kind == K_ORBIT) {
      extrude(v, capsuleOutline(s.a, s.b, s.r, 6), 0, 1.7f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME);
    } else if (s.kind == K_RUBBER || s.kind == K_POST) {
      extrude(v, capsuleOutline(s.a, s.b, s.r, 8), 0.35f, 1.65f, C_RUBBER, C_RUBBER, MAT_RUBBER, MAT_RUBBER);
      if (s.kind == K_POST) {
        // lane guide plastic on top
        extrude(v, capsuleOutline(s.a, s.b, s.r + 0.15f, 6), 2.0f, 2.5f, col(0.2f, 0.75f, 0.95f), col(0.4f, 0.9f, 1.0f), MAT_PLASTIC, MAT_PLASTIC);
        cylinder(v, s.a, 0.3f, 0, 2.0f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, 10);
        cylinder(v, s.b, 0.3f, 0, 2.0f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, 10);
      }
    } else if (s.kind == K_RAMPWALL) {
      extrude(gStaticA, capsuleOutline(s.a, s.b, s.r, 6), 0, 3.0f, col(0.3f, 0.8f, 1.0f, 0.35f), col(0.5f, 0.9f, 1.0f, 0.6f), MAT_GLASSY, MAT_GLASSY);
    }
  }
  // the slingshot assemblies: posts and plastic covers
  for (int sgn = 0; sgn < 2; sgn++) {
    auto M = [&](V2 p) { return sgn ? mir(p) : p; };
    V2 A = M({8.0f, 31.0f}), B = M({8.0f, 24.0f}), C = M({13.8f, 20.6f});
    V2 pts[3] = {A, B, C};
    for (auto p : pts) {
      cylinder(v, p, 0.4f, 0, 2.6f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, 10);
      cylinder(v, p, 0.55f, 2.6f, 3.0f, col(1.0f, 0.5f, 0.1f), col(1.0f, 0.6f, 0.2f), MAT_PLASTIC, MAT_PLASTIC, 10);
    }
    std::vector<V2> cover = {A + V2{sgn ? 0.4f : -0.4f, 0.4f}, B + V2{sgn ? 0.4f : -0.4f, -0.4f}, C + V2{0.4f, -0.3f}};
    if (sgn) cover[2] = C + V2{-0.4f, -0.3f};
    extrude(v, cover, 2.6f, 3.0f, col(0.5f, 0.1f, 0.7f), col(0.35f, 0.08f, 0.55f), MAT_PLASTIC, MAT_PLASTIC);
    // inlane divider post caps and the outlane post
    V2 d0 = M({3.6f, 33.0f});
    cylinder(v, d0, 0.55f, 1.7f, 2.4f, col(1.0f, 0.3f, 0.4f), col(1.0f, 0.4f, 0.5f), MAT_PLASTIC, MAT_PLASTIC, 10);
  }
  // pop bumper bases
  for (int i = 0; i < 3; i++) {
    cylinder(v, kBumper[i], 2.9f, 0, 0.35f, col(0.1f, 0.1f, 0.12f), col(0.12f, 0.1f, 0.14f), MAT_PLASTIC, MAT_PLASTIC, 28);
    ring(v, v3(kBumper[i], 0.36f), 2.45f, 2.85f, C_CHROME, MAT_CHROME, 28);
  }
  // saucer: a dark hole with a chrome rim and a little back plate
  disc(v, v3(kSaucer, 0.01f), 1.55f, col(0, 0, 0), MAT_PLASTIC, 24);
  ring(v, v3(kSaucer, 0.03f), 1.55f, 1.95f, C_CHROME, MAT_CHROME, 24);
  {
    std::vector<V2> plate;
    for (int i = 0; i <= 10; i++) { float a = PI * 0.1f + PI * 0.8f * i / 10; plate.push_back(kSaucer + V2{cosf(a), sinf(a)} * 2.3f); }
    for (int i = 10; i >= 0; i--) { float a = PI * 0.1f + PI * 0.8f * i / 10; plate.push_back(kSaucer + V2{cosf(a), sinf(a)} * 1.95f); }
    extrude(v, plate, 0, 1.6f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, false);
  }
  // orbit post
  cylinder(v, {kOrbitX, 54.0f}, 0.75f, 0.35f, 1.65f, C_RUBBER, C_RUBBER, MAT_RUBBER, MAT_RUBBER, 12);
  cylinder(v, {kOrbitX, 54.0f}, 0.35f, 0, 2.4f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, 10);
  // spinner bracket
  box(v, {0.3f, kSpinY - 0.15f, 0}, {0.6f, kSpinY + 0.15f, 3.2f}, C_CHROME, MAT_CHROME);
  box(v, {kOrbitX - 0.6f, kSpinY - 0.15f, 0}, {kOrbitX - 0.3f, kSpinY + 0.15f, 3.2f}, C_CHROME, MAT_CHROME);
  box(v, {0.3f, kSpinY - 0.15f, 3.2f}, {kOrbitX - 0.3f, kSpinY + 0.15f, 3.5f}, C_CHROME, MAT_CHROME);
  // drop target bank housing
  box(v, {kDropX[0] - 1.9f, kDropY + 0.45f, 0}, {kDropX[2] + 1.9f, kDropY + 1.0f, 0.8f}, col(0.15f, 0.15f, 0.18f), MAT_PLASTIC);
  // shooter gate frame
  box(v, {48.2f, 79.0f, 2.6f}, {52.0f, 79.4f, 3.0f}, C_CHROME, MAT_CHROME);
  // the ramp: a clear plastic entry that climbs off the playfield, then a steel wireform
  {
    int n = (int)gRampP.size();
    float plasticEnd = 16.0f;
    std::vector<V3> wl, wr, bl, br;
    for (int i = 0; i < n; i++) {
      V3 p = gRampP[i];
      V3 d = norm(gRampP[i < n - 1 ? i + 1 : i] - gRampP[i > 0 ? i - 1 : i]);
      V3 s = norm(cross(d, {0, 0, 1}));
      V3 u = norm(cross(s, d));
      if (gRampS[i] < plasticEnd && i < n - 1) {
        V3 p1 = gRampP[i + 1];
        V3 d1 = norm(gRampP[std::min(n - 1, i + 2)] - gRampP[i]);
        V3 s1 = norm(cross(d1, {0, 0, 1}));
        float W = 2.1f;
        quad(gStaticA, p - s * W, p + s * W, p1 + s1 * W, p1 - s1 * W, u, col(0.05f, 0.25f, 0.45f, 0.55f), MAT_GLASSY);
        quad(gStaticA, p - s * W, p1 - s1 * W, p1 - s1 * W + V3{0, 0, 2.6f}, p - s * W + V3{0, 0, 2.6f}, s, col(0.2f, 0.6f, 0.9f, 0.18f), MAT_GLASSY);
        quad(gStaticA, p + s * W, p1 + s1 * W, p1 + s1 * W + V3{0, 0, 2.6f}, p + s * W + V3{0, 0, 2.6f}, -s, col(0.2f, 0.6f, 0.9f, 0.18f), MAT_GLASSY);
        quad(v, p - s * W + V3{0, 0, 2.6f}, p1 - s1 * W + V3{0, 0, 2.6f}, p1 - s1 * W + V3{0, 0, 2.75f}, p - s * W + V3{0, 0, 2.75f}, s, col(0.4f, 1.6f, 2.4f), MAT_EMIT);
        quad(v, p + s * W + V3{0, 0, 2.6f}, p1 + s1 * W + V3{0, 0, 2.6f}, p1 + s1 * W + V3{0, 0, 2.75f}, p + s * W + V3{0, 0, 2.75f}, s, col(0.4f, 1.6f, 2.4f), MAT_EMIT);
      }
      if (gRampS[i] >= plasticEnd - 1.0f) {
        wl.push_back(p - s * 1.6f + u * 1.4f); wr.push_back(p + s * 1.6f + u * 1.4f);
        bl.push_back(p - s * 0.7f + u * 0.15f); br.push_back(p + s * 0.7f + u * 0.15f);
      }
    }
    tube(v, wl, 0.13f, C_CHROME, MAT_CHROME); tube(v, wr, 0.13f, C_CHROME, MAT_CHROME);
    tube(v, bl, 0.13f, C_CHROME, MAT_CHROME); tube(v, br, 0.13f, C_CHROME, MAT_CHROME);
    // hoops and supports
    float lastHoop = -100, lastPost = -100;
    for (int i = 0; i < n; i++) {
      if (gRampS[i] < plasticEnd) continue;
      V3 p = gRampP[i];
      V3 d = norm(gRampP[i < n - 1 ? i + 1 : i] - gRampP[i > 0 ? i - 1 : i]);
      V3 s = norm(cross(d, {0, 0, 1}));
      V3 u = norm(cross(s, d));
      if (gRampS[i] - lastHoop > 5.0f) {
        lastHoop = gRampS[i];
        std::vector<V3> h;
        for (int k = 0; k <= 8; k++) {
          float a = PI * k / 8;
          h.push_back(p + s * (-cosf(a) * 1.6f) + u * (1.4f - sinf(a) * 1.25f));
        }
        tube(v, h, 0.1f, C_CHROME, MAT_CHROME, 5);
      }
      if (gRampS[i] - lastPost > 16.0f && p.z > 2.0f && gRampS[i] < gRampLen - 6) {
        lastPost = gRampS[i];
        V3 base = {p.x, p.y, 0};
        std::vector<V3> post = {base, p + u * 0.1f};
        tube(v, post, 0.22f, C_CHROME, MAT_CHROME, 8);
        cylinder(v, {p.x, p.y}, 0.5f, 0, 0.3f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, 10);
      }
    }
  }
}

// ---- moving parts -------------------------------------------------------------------------------------------------
static void drawFlipper(int i) {
  Flipper& f = gFl[i];
  V2 ax = {cosf(f.ang), sinf(f.ang)};
  V2 tip = f.piv + ax * f.len;
  std::vector<V2> o;
  float base = atan2f(ax.y, ax.x);
  // tapered outline: back half-circle round the pivot, front half-circle round the tip, joined by tangents
  float dr = f.r0 - f.r1, phi = asinf(clampf(dr / f.len, -1, 1));
  for (int k = 0; k <= 10; k++) { float t = base + PI / 2 + phi + (PI - 2 * phi) * k / 10; o.push_back(f.piv + V2{cosf(t), sinf(t)} * f.r0); }
  for (int k = 0; k <= 8; k++) { float t = base - PI / 2 - phi + (PI + 2 * phi) * k / 8; o.push_back(tip + V2{cosf(t), sinf(t)} * f.r1); }
  std::vector<V2> big = o;
  V2 c = (f.piv + tip) * 0.5f;
  for (auto& p : big) p = p + norm(p - c) * 0.12f;
  extrude(gW, big, 0.35f, 1.25f, col(0.85f, 0.1f, 0.12f), col(0.85f, 0.1f, 0.12f), MAT_RUBBER, MAT_RUBBER, false);
  float glowF = G.fFlip[i] > 0 || f.held ? 1.0f : 0.0f;
  extrude(gW, o, 0.15f, 1.55f, col(0.92f, 0.92f, 0.95f), col(0.95f, 0.95f, 0.98f), MAT_PLASTIC, MAT_PLASTIC);
  // a glowing stripe on top
  V2 s0 = f.piv + ax * (f.r0 * 0.6f), s1 = tip - ax * 0.4f;
  V2 nn = perp(ax);
  float w0 = 0.32f, w1 = 0.16f;
  Col sc = col(0.2f + 1.8f * glowF, 0.6f + 1.4f * glowF, 1.0f + 1.6f * glowF);
  quad(gW, v3(s0 - nn * w0, 1.57f), v3(s1 - nn * w1, 1.57f), v3(s1 + nn * w1, 1.57f), v3(s0 + nn * w0, 1.57f), {0, 0, 1}, sc, MAT_EMIT);
  cylinder(gW, f.piv, 0.38f, 1.55f, 1.75f, C_CHROME, C_CHROME, MAT_CHROME, MAT_CHROME, 10);
}

static void drawBumper(int i) {
  V2 c = kBumper[i];
  float f = G.fBump[i] / 0.18f;
  float push = f * 0.35f;
  static const Col bc[3] = {{0.2f, 0.7f, 1.0f, 1}, {1.0f, 0.25f, 0.7f, 1}, {1.0f, 0.8f, 0.2f, 1}};
  Col k = bc[i];
  float lit = (G.state == GS_ATTRACT ? 0.5f + 0.5f * sinf(G.t * 3 + i * 2) : 0.35f) + f * 3.0f;
  // body: a glowing translucent cylinder, then the cap and the star on top
  cylinder(gW, c, 2.1f, 0.35f - push, 2.3f - push, col(k.r * lit + 0.1f, k.g * lit + 0.1f, k.b * lit + 0.1f), C_DARK, MAT_EMIT, MAT_EMIT, 24);
  ring(gW, v3(c, 1.0f - push), 2.0f, 2.75f, C_CHROME, MAT_CHROME, 24);  // the ring that pulls down
  cylinder(gW, c, 2.7f, 2.3f - push, 2.9f - push, col(0.92f, 0.92f, 0.95f), col(0.95f, 0.95f, 0.98f), MAT_PLASTIC, MAT_PLASTIC, 28);
  std::vector<V2> star;
  for (int k2 = 0; k2 < 10; k2++) {
    float a = PI / 2 + k2 * PI / 5 + G.t * (G.multiball ? 2.0f : 0.3f);
    star.push_back(c + V2{cosf(a), sinf(a)} * (k2 & 1 ? 0.9f : 2.1f));
  }
  extrude(gW, star, 2.9f - push, 3.05f - push, col(k.r * (1 + lit), k.g * (1 + lit), k.b * (1 + lit)), col(k.r * (1 + lit), k.g * (1 + lit), k.b * (1 + lit)), MAT_EMIT, MAT_EMIT);
  glow(v3(c, 2.0f), 4.5f + f * 4, k.r, k.g, k.b, 0.25f + f * 1.3f);
}

static void drawDropTargets() {
  for (int i = 0; i < 3; i++) {
    float down = gDropDown[i] ? 1.0f : 0.0f;
    static float anim[3] = {0, 0, 0};
    anim[i] += (down - anim[i]) * 0.35f;
    float z1 = 2.6f - anim[i] * 2.55f;
    if (z1 < 0.08f) continue;
    float x = kDropX[i];
    box(gW, {x - 1.45f, kDropY - 0.3f, 0}, {x + 1.45f, kDropY + 0.3f, z1}, col(1.0f, 0.55f, 0.08f), MAT_PLASTIC);
    // face decal
    float fl = G.fDrop[i] > 0 ? 3.0f : 0.0f;
    quad(gW, {x - 1.0f, kDropY - 0.31f, z1 - 1.9f}, {x + 1.0f, kDropY - 0.31f, z1 - 1.9f}, {x + 1.0f, kDropY - 0.31f, z1 - 0.4f},
         {x - 1.0f, kDropY - 0.31f, z1 - 0.4f}, {0, -1, 0}, fl > 0 ? col(fl, fl * 0.6f, fl * 0.2f) : col(0.95f, 0.9f, 0.75f),
         fl > 0 ? MAT_EMIT : MAT_PLASTIC);
  }
}

static void drawSpinner() {
  float a = gSpinAng;
  V3 c = {kOrbitX * 0.5f + 0.15f, kSpinY, 2.4f};
  V3 ax = {1, 0, 0};
  V3 d = {0, cosf(a), sinf(a)};
  (void)ax;
  float hw = (kOrbitX - 1.0f) * 0.5f, hh = 1.3f;
  V3 p0 = c + V3{-hw, 0, 0} + d * 0.0f, p1 = c + V3{hw, 0, 0};
  V3 dn = d * hh;
  quadAuto(gW, p0, p1, p1 - dn * 1.6f, p0 - dn * 1.6f, C_CHROME, MAT_CHROME);
  (void)p1;
  float g = G.fSpin > 0 ? 1.0f : 0.0f;
  quadAuto(gW, p0 - dn * 0.4f + V3{0.3f, 0, 0}, p1 - dn * 0.4f - V3{0.3f, 0, 0}, p1 - dn * 1.2f - V3{0.3f, 0, 0}, p0 - dn * 1.2f + V3{0.3f, 0, 0},
           col(0.5f + 2 * g, 0.2f + 0.6f * g, 0.9f + 2 * g), MAT_EMIT);
}

static void drawPlunger() {
  float tipY = kPlungerRest - gPlunger * 2.8f;
  std::vector<V3> rod = {{50.2f, -13.0f, 1.0f}, {50.2f, tipY - 0.6f, 1.0f}};
  tube(gW, rod, 0.3f, C_CHROME, MAT_CHROME, 10);
  // tip
  std::vector<V3> tip = {{50.2f, tipY - 0.7f, 1.0f}, {50.2f, tipY, 1.0f}};
  tube(gW, tip, 0.75f, col(0.9f, 0.1f, 0.15f), MAT_RUBBER, 12);
  // spring (a coil)
  std::vector<V3> coil;
  float y0 = -5.0f, y1 = tipY - 0.8f;
  for (int k = 0; k <= 90; k++) {
    float t = k / 90.0f, a = t * 2 * PI * 9;
    coil.push_back({50.2f + cosf(a) * 0.6f, lerpf(y0, y1, t), 1.0f + sinf(a) * 0.6f});
  }
  tube(gW, coil, 0.08f, C_CHROME, MAT_CHROME, 4);
  // knob outside the cabinet
  sphere(gW, {50.2f, -13.8f - gPlunger * 2.8f, 1.0f}, 1.4f, col(0.9f, 0.15f, 0.2f), MAT_PLASTIC, 14, 8);
}

static void drawGate() {
  float a = G.fGate > 0 ? sinf(G.fGate / 0.3f * PI) * 1.2f : 0;
  V3 top0 = {48.4f, 79.2f, 2.7f}, top1 = {51.8f, 79.2f, 2.7f};
  V3 dn = {0, sinf(a) * 2.3f, -cosf(a) * 2.3f};
  std::vector<V3> w = {top0, top0 + dn, top1 + dn, top1};
  tube(gW, w, 0.1f, C_CHROME, MAT_CHROME, 5);
  // the orbit's one-way gate
  V3 o0 = {0.3f, 79.7f, 2.7f}, o1 = {kOrbitX + 0.8f, 77.4f, 2.7f};
  float b2 = G.fOrbit > 0.5f ? sinf((G.fOrbit - 0.5f) / 0.3f * PI) * 1.2f : 0;
  V3 dn2 = {0, sinf(b2) * 2.3f, -cosf(b2) * 2.3f};
  std::vector<V3> w2 = {o0, o0 + dn2, o1 + dn2, o1};
  tube(gW, w2, 0.1f, C_CHROME, MAT_CHROME, 5);
}

static void drawInserts() {
  for (int i = 0; i < NINS; i++) {
    const Insert& in = kInserts[i];
    float l = lampLevel(in.lamp);
    std::vector<V2> P = insertShape(in, 0);
    V2 c = {0, 0};
    for (auto& p : P) c += p;
    c = c * (1.0f / P.size());
    float k = 0.10f + l * 3.2f;
    Col cc = col(in.c.r * k, in.c.g * k, in.c.b * k);
    Col ce = col(in.c.r * k * 0.5f, in.c.g * k * 0.5f, in.c.b * k * 0.5f);
    int n = (int)P.size();
    for (int j = 0; j < n; j++) {
      pv(gW, v3(c, 0.02f), {0, 0, 1}, cc, 0, 0, MAT_EMIT);
      pv(gW, v3(P[j], 0.02f), {0, 0, 1}, ce, 0, 0, MAT_EMIT);
      pv(gW, v3(P[(j + 1) % n], 0.02f), {0, 0, 1}, ce, 0, 0, MAT_EMIT);
    }
    if (l > 0.05f) floorGlow(v3(c, 0.05f), in.size * 3.2f, in.c.r, in.c.g, in.c.b, 0.55f * l);
  }
}

static void drawBalls() {
  for (auto& b : gBalls) {
    if (b.mode == BM_GONE) continue;
    float z = b.z + BR;
    V3 p = v3(b.p, z);
    if (b.mode == BM_SAUCER) p.z = BR * 0.45f;
    sphere(gW, p, BR, col(1, 1, 1), MAT_BALL, 24, 16);
    // soft shadow straight down (onto the playfield) and a smaller contact shadow
    float sh = 1.0f / (1.0f + b.z * 0.25f);
    V3 sp = {b.p.x + 0.25f + b.z * 0.08f, b.p.y - 0.35f - b.z * 0.15f, 0.03f};
    float s = 1.9f + b.z * 0.2f;
    pv(gA, sp + V3{-s, -s, 0}, {0, 0, 1}, col(0, 0, 0, 0.65f * sh), 0, 0, MAT_SHADOW);
    pv(gA, sp + V3{s, -s, 0}, {0, 0, 1}, col(0, 0, 0, 0.65f * sh), 1, 0, MAT_SHADOW);
    pv(gA, sp + V3{s, s, 0}, {0, 0, 1}, col(0, 0, 0, 0.65f * sh), 1, 1, MAT_SHADOW);
    pv(gA, sp + V3{-s, -s, 0}, {0, 0, 1}, col(0, 0, 0, 0.65f * sh), 0, 0, MAT_SHADOW);
    pv(gA, sp + V3{s, s, 0}, {0, 0, 1}, col(0, 0, 0, 0.65f * sh), 1, 1, MAT_SHADOW);
    pv(gA, sp + V3{-s, s, 0}, {0, 0, 1}, col(0, 0, 0, 0.65f * sh), 0, 1, MAT_SHADOW);
    if (b.mode == BM_RAMP) glow(p, 3.0f, 0.2f, 0.6f, 1.0f, 0.3f);
    if (G.multiball) glow(p, 2.6f, 1.0f, 0.4f, 0.9f, 0.18f);
  }
}

static void drawDynamic() {
  for (int i = 0; i < 3; i++) drawFlipper(i);
  for (int i = 0; i < 3; i++) drawBumper(i);
  drawDropTargets();
  drawSpinner();
  drawPlunger();
  drawGate();
  drawInserts();
  drawBalls();
  // slingshot rubber flash and kick
  for (int s = 0; s < 2; s++) {
    float f = G.fSling[s] / 0.15f;
    V2 a = s ? mir({8.0f, 31.0f}) : V2{8.0f, 31.0f}, b = s ? mir({13.8f, 20.6f}) : V2{13.8f, 20.6f};
    V2 n = perp(norm(b - a)) * (s ? -1.0f : 1.0f);
    if (s == 0) n = -n;
    V2 mid = (a + b) * 0.5f + n * (f * 0.5f);
    std::vector<V2> o1 = capsuleOutline(a, mid, 0.6f, 6), o2 = capsuleOutline(mid, b, 0.6f, 6);
    Col rc = col(0.9f + f * 2, 0.9f + f * 0.6f, 0.95f + f * 0.4f);
    extrude(gW, o1, 0.35f, 1.65f, rc, rc, f > 0 ? MAT_EMIT : MAT_RUBBER, f > 0 ? MAT_EMIT : MAT_RUBBER);
    extrude(gW, o2, 0.35f, 1.65f, rc, rc, f > 0 ? MAT_EMIT : MAT_RUBBER, f > 0 ? MAT_EMIT : MAT_RUBBER);
    V2 cc = (a + b) * 0.5f + V2{s ? 1.5f : -1.5f, 0};
    float pulse = G.state == GS_ATTRACT ? 0.5f + 0.5f * sinf(G.t * 4 + s * 3) : 0.3f;
    glow(v3(cc, 3.2f), 3.5f + f * 3, 0.8f, 0.2f, 1.0f, 0.12f * pulse + f * 0.8f);
  }
  // GI bulbs
  static const V3 gi[10] = {{1.0f, 8.0f, 3.5f}, {47.0f, 8.0f, 3.5f}, {1.0f, 30.0f, 3.5f}, {47.0f, 30.0f, 3.5f}, {1.0f, 52.0f, 3.5f},
                            {47.0f, 52.0f, 3.5f}, {3.0f, 76.0f, 3.5f}, {45.0f, 76.0f, 3.5f}, {14.0f, 98.0f, 3.5f}, {38.0f, 98.0f, 3.5f}};
  for (auto& p : gi) glow(p, 1.6f, 1.0f, 0.75f, 0.45f, 0.45f);
  // neon sign glow and the ramp's jackpot beacon
  if (G.multiball || G.fJack > 0) {
    float k = G.fJack > 0 ? G.fJack : 0.5f + 0.5f * sinf(G.t * 10);
    for (int i = 0; i < 6; i++) {
      V3 p = rampAt(gRampLen * (0.15f + i * 0.14f)) + V3{0, 0, 2.0f};
      glow(p, 3.5f, 1.0f, 0.3f, 0.1f, 0.35f * k);
    }
  }
  if (G.fRamp > 0) {
    float k = G.fRamp;
    for (int i = 0; i < 12; i++) {
      float s = gRampLen * (1 - k) + i * 2.0f;
      if (s < gRampLen) glow(rampAt(s) + V3{0, 0, 1.4f}, 2.0f, 0.2f, 0.8f, 1.0f, 0.5f);
    }
  }
  // kickback flash
  if (G.fKick > 0) glow({1.7f, 14.0f, 1.0f}, 6, 1.0f, 0.3f, 0.1f, G.fKick * 2);
  // particles
  for (auto& p : gParts) {
    float k = 1 - p.life / p.max;
    glow(p.p, p.size * (0.6f + k), p.r, p.g, p.b, 1.6f * k);
  }
}

// ---- camera -------------------------------------------------------------------------------------------------------
static int gCamMode = 0;
static float gCamFollowY = 40;
static void cameraFor(float aspect, M4& vp) {
  V3 eye, at;
  float fov = 50;
  float hi = 0;
  for (auto& b : gBalls) if (b.mode != BM_GONE && b.p.y > hi) hi = b.p.y;
  gCamFollowY += (clampf(hi, 20, 90) - gCamFollowY) * 0.03f;
  float f = (gCamFollowY - 40) / 50.0f;
  if (gCamMode == 0) { eye = {24.6f, -40.0f + f * 4, 70.0f}; at = {24.6f, 50.0f + f * 6, 0}; fov = 46; }
  else if (gCamMode == 1) { eye = {25.0f, -14.0f, 118.0f}; at = {25.0f, 48.0f, 0}; fov = 48; }
  else if (gCamMode == 2) { eye = {24.0f, -38.0f, 34.0f}; at = {24.0f, 52.0f, 0}; fov = 50; }
  else { eye = {24.0f, gCamFollowY - 46.0f, 52.0f}; at = {24.0f, gCamFollowY + 6, 0}; fov = 48; }
  // narrow screens need a wider view to fit the table
  if (aspect < 1.2f) fov *= 1.2f / maxf(aspect, 0.6f);
  if (G.shake > 0) {
    float s = G.shake * G.shake * 1.2f;
    eye += V3{frand2() * s, frand2() * s, frand2() * s};
  }
  gCamPos = eye;
  gCamF = norm(at - eye);
  gCamR = norm(cross(gCamF, {0, 0, 1}));
  gCamU = cross(gCamR, gCamF);
  vp = lookPersp(eye, at, {0, 0, 1}, fov, aspect, 1.0f, 600.0f);
}

// ---- dot-matrix display -----------------------------------------------------------------------------------------------
static void dmdShow(const Show& s) {
  float t = s.t, k = t / s.dur;
  bool on = !(s.style & ST_FLASH) || fmodf(t, 0.3f) < 0.2f || t > s.dur * 0.6f;
  if (s.style & ST_RAYS) {
    for (int i = 0; i < 16; i++) {
      float a = i * PI / 8 + t * 1.5f;
      int x1 = 64 + (int)(cosf(a) * 90), y1 = 16 + (int)(sinf(a) * 90);
      dLine(64, 16, x1, y1, 3);
    }
  }
  if (s.style & ST_STRIPES) {
    for (int y = 0; y < DH; y++)
      for (int x = 0; x < DW; x++)
        if (((x + y + (int)(t * 40)) / 6) % 2 == 0) dPix(x, y, 2);
  }
  if (s.style & ST_SPARK) {
    for (int i = 0; i < 24; i++) {
      float a = i * 2.39996f, r = t * 70 * (0.4f + 0.6f * hashf(i, 3));
      dPix(64 + (int)(cosf(a) * r), 16 + (int)(sinf(a) * r * 0.5f), 15);
    }
  }
  if (s.style & ST_FRAME) {
    int inset = (int)(fmodf(t * 8, 3));
    dFrame(inset, inset, DW - inset * 2, DH - inset * 2, 8);
  }
  int xoff = 0;
  if (s.style & ST_SCROLL) xoff = (int)((1 - smooth01(t / 0.35f)) * 128);
  if (!on) return;
  const char* a = s.a.c_str();
  const char* b = s.b.c_str();
  bool hasB = s.b.size() > 0;
  int wa = textW(a);
  if ((s.style & ST_HUGE) && wa * 3 <= DW - 2 && (!hasB || k < 0.55f)) {
    // zoom in at the start
    if (t < 0.12f) dText(64 + xoff, 9, a, 2, 15, 0);
    else dText(64 + xoff, 5, a, 3, 15, 0);
  } else if ((s.style & (ST_BIG | ST_HUGE)) && wa * 2 <= DW - 2) {
    dText(64 + xoff, hasB ? 2 : 9, a, 2, 15, 0);
    if (hasB) dText(64 - xoff, 22, b, 1, 11, 0);
  } else {
    dText(64 + xoff, hasB ? 6 : 12, a, 1, 15, 0);
    if (hasB) dText(64 - xoff, 18, b, 1, 11, 0);
  }
  if ((s.style & ST_HUGE) && hasB && k >= 0.55f) {
    dClear();
    if (s.style & ST_RAYS) for (int i = 0; i < 12; i++) { float an = i * PI / 6 - t; dLine(64, 16, 64 + (int)(cosf(an) * 90), 16 + (int)(sinf(an) * 90), 2); }
    dText(64, 2, a, 2, 13, 0);
    int wb = textW(b);
    dText(64, 19, b, wb * 2 <= DW ? 1 : 1, 15, 0);
  }
}
static void composeDmd() {
  dClear();
  if (!G.shows.empty()) { dmdShow(G.shows.front()); return; }
  if (G.state == GS_ATTRACT || G.state == GS_OVER) {
    int page = (int)(G.t / 3.5f) % 5;
    float t = fmodf(G.t, 3.5f);
    if (page == 0) {
      // logo with a sweeping shine
      dText(64, 3, "PINNY", 3, 12, 0);
      int sx = (int)(t * 80) - 30;
      for (int y = 0; y < 26; y++) for (int x = 0; x < 6; x++) { int X = sx + x + y / 2; if (X >= 0 && X < DW && gDmd[y][X] > 0) gDmd[y][X] = 15; }
      dText(64, 25, "HIGHWAIST TABLES", 1, 6, 0);
    } else if (page == 1) {
      dText(64, 4, "PRESS START", 1, 15, 0);
      if (fmodf(t, 0.8f) < 0.5f) dText(64, 16, "ENTER OR 1", 1, 9, 0);
      dFrame(0, 0, DW, DH, 5);
    } else if (page == 2) {
      dText(64, 3, "HIGH SCORE", 1, 10, 0);
      dText(64, 14, commas(G.high).c_str(), 2, 15, 0);
    } else if (page == 3) {
      dText(64, 3, "LAST SCORE", 1, 10, 0);
      dText(64, 14, commas(G.last).c_str(), 2, 15, 0);
    } else {
      static const char* tips[] = {"RAMP 3X = EXTRA BALL", "TARGETS LIGHT LOCK", "2 LOCKS = MULTIBALL", "RAMP = JACKPOT"};
      int ti = (int)(G.t / 17.5f) % 4;
      dText(64, 4, "HOW TO PLAY", 1, 9, 0);
      int w = textW(tips[ti]);
      int x = 128 - (int)(t * 60);
      if (w < 120) x = 64 - w / 2;
      dText(x, 18, tips[ti], 1, 15, -1);
    }
    return;
  }
  if (G.state == GS_BALLEND) {
    dText(64, 3, G.tilted ? "TILTED" : "BONUS", 1, 12, 0);
    char b[48];
    snprintf(b, sizeof b, "%dX", G.bonusX);
    dText(124, 3, b, 1, 8, 1);
    long long v = G.bonusTotal < 0 ? 0 : G.bonusShown;
    if (G.bonusTotal == -1) dText(64, 14, commas(G.score).c_str(), 2, 15, 0);
    else dText(64, 14, commas(v).c_str(), 2, 15, 0);
    return;
  }
  // the score
  std::string sc = commas(G.score);
  int w = textW(sc.c_str());
  if (w * 2 <= DW) dText(64, 2, sc.c_str(), 2, 15, 0);
  else dText(64, 6, sc.c_str(), 1, 15, 0);
  char b[48];
  snprintf(b, sizeof b, "BALL %d", G.ball);
  dText(1, 24, b, 1, 8, -1);
  if (G.multiball) {
    std::string j = "JP " + commas(G.jackpot);
    if (fmodf(G.t, 0.6f) < 0.4f) dText(127, 24, j.c_str(), 1, 13, 1);
  } else {
    const char* st = G.lockLit ? "LOCK LIT" : G.ebLit ? "XBALL LIT" : G.locks == 1 ? "1 LOCKED" : "";
    if (st[0] && fmodf(G.t, 0.8f) < 0.55f) dText(127, 24, st, 1, 12, 1);
    else { snprintf(b, sizeof b, "%dX", G.bonusX); dText(127, 24, b, 1, 6, 1); }
  }
  if (G.saveT > 0 && fmodf(G.t, 0.5f) < 0.3f) dRect(0, 20, 128, 1, 3);
  if (G.tiltMeter > 2.1f) dFrame(0, 0, DW, DH, fmodf(G.t, 0.2f) < 0.1f ? 15 : 0);
}

static void drawDmd(float x, float y, float pitch) {
  float W = DW * pitch, H = DH * pitch;
  float pad = pitch * 3;
  uiRect(x - pad - 3, y - pad - 3, W + pad * 2 + 6, H + pad * 2 + 6, col(0.25f, 0.25f, 0.3f, 1));
  uiRect(x - pad, y - pad, W + pad * 2, H + pad * 2, col(0.02f, 0.015f, 0.01f, 1));
  for (int j = 0; j < DH; j++)
    for (int i = 0; i < DW; i++) {
      int v = gDmd[j][i];
      float k = v / 15.0f;
      Col c = col(0.1f + 0.95f * k, 0.03f + 0.45f * k * k + 0.05f * k, 0.01f + 0.12f * k * k, 1);
      uiRect(x + i * pitch, y + j * pitch, pitch, pitch, c, 1);
    }
  // glow pass for bright dots
  for (int j = 0; j < DH; j++)
    for (int i = 0; i < DW; i++)
      if (gDmd[j][i] >= 10) {
        float s = pitch * 3;
        uiRect(x + i * pitch + pitch * 0.5f - s / 2, y + j * pitch + pitch * 0.5f - s / 2, s, s, col(1.0f, 0.45f, 0.1f, 0.09f), 2);
      }
  // glass sheen
  uiGrad(x - pad, y - pad, W + pad * 2, (H + pad * 2) * 0.45f, col(1, 1, 1, 0.05f), col(1, 1, 1, 0.0f));
}

static void drawHud(float W, float H) {
  float pitch = floorf(minf(W * 0.46f / DW, H * 0.17f / DH) * 4) / 4;
  if (pitch < 1.5f) pitch = 1.5f;
  float dw = DW * pitch;
  float dx = floorf((W - dw) / 2), dy = floorf(pitch * 4 + 6);
  composeDmd();
  drawDmd(dx, dy, pitch);
  float px = maxf(2, floorf(H / 280));
  Col hdr = col(1.0f, 0.6f, 0.95f), hdr2 = col(0.7f, 0.3f, 1.0f);
  Col txt = col(0.95f, 0.9f, 1.0f), txt2 = col(0.7f, 0.65f, 0.85f);
  // left panel: what is lit
  float lx = 24, ly = H * 0.30f, lh = px * 11;
  if (G.state == GS_PLAY || G.state == GS_BALLEND) {
    uiText(lx, ly, "TABLE", px * 1.4f, hdr, hdr2); ly += lh * 1.6f;
    char b[64];
    snprintf(b, sizeof b, "BALL %d OF %d", G.ball, G.ballsPer); uiText(lx, ly, b, px, txt, txt2); ly += lh;
    if (G.extraBalls) { uiText(lx, ly, "+ EXTRA BALL", px, col(1, 0.5f, 0.6f), col(1, 0.2f, 0.4f)); ly += lh; }
    snprintf(b, sizeof b, "BONUS %dX", G.bonusX); uiText(lx, ly, b, px, txt, txt2); ly += lh;
    snprintf(b, sizeof b, "RAMPS %d", G.ramps); uiText(lx, ly, b, px, txt, txt2); ly += lh;
    snprintf(b, sizeof b, "LOCKS %d/2", G.locks); uiText(lx, ly, b, px, txt, txt2); ly += lh;
    if (gKickbackLit) { uiText(lx, ly, "KICKBACK ON", px, col(1, 0.6f, 0.3f), col(1, 0.3f, 0.1f)); ly += lh; }
    if (G.lockLit) { uiText(lx, ly, "LOCK IS LIT", px, col(0.5f, 1, 0.6f), col(0.2f, 0.9f, 0.3f)); ly += lh; }
    if (G.ebLit) { uiText(lx, ly, "EXTRA BALL LIT", px, col(1, 0.5f, 0.6f), col(1, 0.2f, 0.4f)); ly += lh; }
    if (G.multiball) {
      ly += lh * 0.5f;
      uiText(lx, ly, "MULTIBALL", px * 1.4f, col(1, 0.9f, 0.4f), col(1, 0.5f, 0.1f)); ly += lh * 1.5f;
      uiText(lx, ly, ("JACKPOT " + commas(G.jackpot)).c_str(), px, txt, txt2); ly += lh;
    }
    if (G.saveT > 0) { uiText(lx, ly, "BALL SAVE", px, col(0.5f, 0.9f, 1), col(0.2f, 0.6f, 1)); ly += lh; }
    if (G.tilted) uiText(lx, ly, "TILT", px * 2, col(1, 0.3f, 0.3f), col(1, 0.1f, 0.1f));
  } else {
    uiText(lx, ly, "PINNY", px * 2.2f, col(1.0f, 0.92f, 0.3f), col(1.0f, 0.45f, 0.1f)); ly += lh * 2.4f;
    uiText(lx, ly, "A HIGHWAIST TABLE", px, txt2, txt2); ly += lh * 2;
    if (fmodf(G.t, 1.0f) < 0.7f) uiText(lx, ly, "PRESS ENTER TO PLAY", px, col(1, 1, 0.6f), col(1, 0.7f, 0.2f));
    ly += lh * 1.6f;
    uiText(lx, ly, ("HIGH " + commas(G.high)).c_str(), px, txt, txt2);
  }
  // right panel: controls
  float rx = W - 24, ry = H * 0.30f;
  const char* lines[] = {"CONTROLS", "", "FLIPPERS", "SHIFT  Z  /", "ARROWS LEFT RIGHT", "", "PLUNGER", "HOLD SPACE OR DOWN", "",
                         "NUDGE  UP", "CAMERA  C", "MUSIC  M", "PAUSE  P", "FULLSCREEN  F11"};
  for (int i = 0; i < 14; i++) {
    if (!lines[i][0]) { ry += lh * 0.6f; continue; }
    if (i == 0) { uiText(rx, ry, lines[i], px * 1.4f, hdr, hdr2, 1); ry += lh * 1.6f; continue; }
    bool head = i == 2 || i == 6;
    uiText(rx, ry, lines[i], px, head ? col(1, 0.85f, 0.4f) : txt2, head ? col(1, 0.6f, 0.2f) : txt2, 1);
    ry += lh;
  }
}
