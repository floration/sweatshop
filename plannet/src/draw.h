// Immediate-mode 2D drawing. Everything is given in sheet units (1920 x 1080, centred in the window) and goes through
// the current transform, so a card can be drawn once and moved or scaled as a whole.
#pragma once
#include "font.h"

struct Col { float r, g, b, a; };
static inline Col withA(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)}; }

static const Col INK = {0.043f, 0.060f, 0.105f, 1}, PAPER = {0.93f, 0.875f, 0.75f, 1}, RED = {0.78f, 0.24f, 0.14f, 1}, GOLD = {0.86f, 0.63f, 0.25f, 1},
                 VERD = {0.22f, 0.45f, 0.37f, 1}, BLUE = {0.22f, 0.40f, 0.55f, 1}, FADED = {0.60f, 0.60f, 0.57f, 1};
static const Col REDL = {0.95f, 0.45f, 0.32f, 1};  // red that reads on ink

struct Vtx { float x, y, u, v; Col c; float p[4]; };
static std::vector<Vtx> VO;
enum { M_FILL = 0, M_CAP = 1, M_RING = 2, M_TEXT = 3, M_SOFT = 4, M_BOX = 5 };

struct Xf { float s, x, y, a; };  // scale, offset, opacity
static Xf X = {1, 0, 0, 1};
static inline float tx(float x) { return x * X.s + X.x; }
static inline float ty(float y) { return y * X.s + X.y; }

static void quadP(const float* xy, const float* uv, Col c, float m, float a, float b, float d) {
  static const int idx[6] = {0, 1, 2, 0, 2, 3};
  c.a *= X.a;
  for (int k : idx) VO.push_back({xy[k * 2], xy[k * 2 + 1], uv[k * 2], uv[k * 2 + 1], c, {m, a, b, d}});
}
// rounded box; line > 0 draws only an outline that thick
static void boxS(float x, float y, float w, float h, float r, Col c, float line = 0) {
  x = tx(x); y = ty(y); w *= X.s; h *= X.s; r *= X.s; line *= X.s;
  if (line > 0 && line < 1) { c.a *= line; line = 1; }
  float hw = w / 2, hh = h / 2, e = 1.5f;
  r = std::min(r, std::min(hw, hh));
  float xy[8] = {x - e, y - e, x + w + e, y - e, x + w + e, y + h + e, x - e, y + h + e};
  float uv[8] = {-hw - e, -hh - e, hw + e, -hh - e, hw + e, hh + e, -hw - e, hh + e};
  // corner radius and line width share one slot: radius in whole units of 1/4 px, line below 64 px
  quadP(xy, uv, c, M_BOX, hw, hh, floorf(r * 4) + line / 64);
}
static void capS(float ax, float ay, float bx, float by, float r, Col c) {
  ax = tx(ax); ay = ty(ay); bx = tx(bx); by = ty(by); r *= X.s;
  if (r < 0.5f) { c.a *= r / 0.5f; r = 0.5f; }
  float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy), ux = 1, uy = 0;
  if (l > 1e-4f) { ux = dx / l; uy = dy / l; }
  float vx = -uy, vy = ux, hl = l / 2, B = r + 1.5f, A = hl + B, cx = (ax + bx) / 2, cy = (ay + by) / 2;
  float xy[8] = {cx - ux * A - vx * B, cy - uy * A - vy * B, cx + ux * A - vx * B, cy + uy * A - vy * B,
                 cx + ux * A + vx * B, cy + uy * A + vy * B, cx - ux * A + vx * B, cy - uy * A + vy * B};
  float uv[8] = {-A, -B, A, -B, A, B, -A, B};
  quadP(xy, uv, c, M_CAP, hl, r, 0);
}
static inline void discS(float x, float y, float r, Col c) { capS(x, y, x, y, r, c); }
static void ringS(float x, float y, float R, float half, Col c) {
  x = tx(x); y = ty(y); R *= X.s; half *= X.s;
  if (half < 0.5f) { c.a *= half / 0.5f; half = 0.5f; }
  float e = R + half + 1.5f;
  float xy[8] = {x - e, y - e, x + e, y - e, x + e, y + e, x - e, y + e};
  float uv[8] = {-e, -e, e, -e, e, e, -e, e};
  quadP(xy, uv, c, M_RING, R, half, 0);
}
static void softS(float x, float y, float rx, float ry, Col c) {
  x = tx(x); y = ty(y); rx *= X.s; ry *= X.s;
  float xy[8] = {x - rx, y - ry, x + rx, y - ry, x + rx, y + ry, x - rx, y + ry};
  float uv[8] = {-1, -1, 1, -1, 1, 1, -1, 1};
  quadP(xy, uv, c, M_SOFT, 0, 0, 0);
}
static void arcE(float x, float y, float rx, float ry, float a0, float a1, float half, Col c) {
  int n = (int)(fabsf(a1 - a0) * std::max(rx, ry) * X.s / 6) + 4;
  if (n > 90) n = 90;
  for (int i = 0; i < n; i++) {
    float b0 = lerpf(a0, a1, (float)i / n), b1 = lerpf(a0, a1, (float)(i + 1) / n);
    capS(x + cosf(b0) * rx, y + sinf(b0) * ry, x + cosf(b1) * rx, y + sinf(b1) * ry, half, c);
  }
}

// ---- text: y is the top of the capitals' line box, size is the em size, align 0 left 1 centre 2 right ----
static float textW(const char* s, float size) {
  float w = 0;
  for (; *s; s++) { unsigned char ch = (unsigned char)*s; if (ch < 128) w += g_fontAdv[ch]; }
  return w * size / FEM;
}
static void text(float x, float y, const char* s, float size, Col c, int align = 0, float bold = 0, int reveal = 1 << 30, float track = 0) {
  float k = size / FEM;
  float w = textW(s, size) + track * (float)strlen(s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  y += size * 0.18f;
  bold += 0.035f * sat((19 - size * X.s) / 7);  // small text gets a slightly heavier pen
  for (int n = 0; *s && n < reveal; s++, n++) {
    unsigned char ch = (unsigned char)*s;
    if (ch >= 128) continue;
    if (ch > ' ') {
      int i = ch - 32;
      float u0 = (float)((i % FCOLS) * FCELL_W) / FONT_W, v0 = (float)((i / FCOLS) * FCELL_H) / FONT_H;
      float u1 = u0 + (float)FCELL_W / FONT_W, v1 = v0 + (float)FCELL_H / FONT_H;
      float qx = tx(x - FORG_X * k), qy = ty(y - FORG_Y * k), qw = FCELL_W / FU * k * X.s, qh = FCELL_H / FU * k * X.s;
      float xy[8] = {qx, qy, qx + qw, qy, qx + qw, qy + qh, qx, qy + qh};
      float uv[8] = {u0, v0, u1, v0, u1, v1, u0, v1};
      Col cc = c;
      if (reveal - n < 10) cc.a *= (reveal - n) / 10.0f;
      quadP(xy, uv, cc, M_TEXT, bold, 0, 0);
    }
    x += g_fontAdv[ch] * k + track;
  }
}
static std::vector<std::string> wrap(const std::string& s, float size, float maxW) {
  std::vector<std::string> out;
  std::string line, word;
  auto flushWord = [&]() {
    if (word.empty()) return;
    std::string t = line.empty() ? word : line + " " + word;
    if (!line.empty() && textW(t.c_str(), size) > maxW) { out.push_back(line); line = word; } else line = t;
    word.clear();
  };
  for (char ch : s) {
    if (ch == ' ') flushWord();
    else if (ch == '\n') { flushWord(); out.push_back(line); line.clear(); }
    else word += ch;
  }
  flushWord();
  if (!line.empty()) out.push_back(line);
  return out;
}
// returns the height used. A line break in the source adds a small paragraph gap.
static float para(float x, float y, const std::string& s, float size, float maxW, Col c, int align = 0, float lh = 1.32f, int reveal = 1 << 30, bool drawIt = true) {
  float y0 = y;
  size_t start = 0;
  while (start <= s.size()) {
    size_t e = s.find('\n', start);
    if (e == std::string::npos) e = s.size();
    for (auto& l : wrap(s.substr(start, e - start), size, maxW)) {
      if (drawIt && reveal > 0) text(x, y, l.c_str(), size, c, align, 0, reveal);
      reveal -= (int)l.size() + 1;
      y += size * lh;
    }
    if (e < s.size()) y += size * 0.45f;
    start = e + 1;
  }
  return y - y0;
}

// ---- the card art language, see cards.h ----
static void drawArt(const char* p, float ox, float oy, float k) {
  Col c = INK; float th = 1.0f;
  auto P = [&](float x, float y, float& X1, float& Y1) { X1 = ox + x * k; Y1 = oy + y * k; };
  while (*p) {
    while (*p == ' ') p++;
    if (!*p) break;
    char op = *p++;
    std::vector<float> a;
    for (;;) {
      while (*p == ' ') p++;
      if (!((*p >= '0' && *p <= '9') || *p == '-' || *p == '.')) break;
      char* e; a.push_back(strtof(p, &e)); p = e;
    }
    float half = th * 1.05f * k, x, y;
    auto need = [&](size_t n) { return a.size() >= n; };
    switch (op) {
      case 'k': c = INK; break;
      case 'r': c = RED; break;
      case 'g': c = {0.80f, 0.53f, 0.14f, 1}; break;
      case 'v': c = VERD; break;
      case 'b': c = BLUE; break;
      case 't': if (need(1)) th = a[0]; break;
      case 'l': for (size_t i = 0; i + 3 < a.size(); i += 2) { float x2, y2; P(a[i], a[i + 1], x, y); P(a[i + 2], a[i + 3], x2, y2); capS(x, y, x2, y2, half, c); } break;
      case 'c': if (need(3) && a[2] > 0) { P(a[0], a[1], x, y); ringS(x, y, a[2] * k, half, c); } break;
      case 'd': if (need(3)) { P(a[0], a[1], x, y); discS(x, y, a[2] * k, c); } break;
      case 'o': if (need(4)) { P(a[0], a[1], x, y); arcE(x, y, a[2] * k, a[3] * k, 0, TAU, half, c); } break;
      case 'e': if (need(5)) {  // tilted ellipse
        float cs = cosf(a[4] * PI / 180), sn = sinf(a[4] * PI / 180);
        for (int i = 0; i < 48; i++) {
          float q[4];
          for (int j = 0; j < 2; j++) { float t = (i + j) * TAU / 48, u = cosf(t) * a[2], v = sinf(t) * a[3]; P(a[0] + u * cs - v * sn, a[1] + u * sn + v * cs, q[j * 2], q[j * 2 + 1]); }
          capS(q[0], q[1], q[2], q[3], half, c);
        }
      } break;
      case 'a': if (need(5)) { P(a[0], a[1], x, y); arcE(x, y, a[2] * k, a[2] * k, a[3] * PI / 180, a[4] * PI / 180, half, c); } break;
      case 's': if (need(4)) {
        P(a[0], a[1], x, y);
        discS(x, y, a[2] * 0.62f * k, c);
        for (int i = 0; i < (int)a[3]; i++) {
          float t = i * TAU / a[3], r0 = a[2] * 0.85f * k, r1 = a[2] * ((i & 1) ? 1.25f : 1.6f) * k;
          capS(x + cosf(t) * r0, y + sinf(t) * r0, x + cosf(t) * r1, y + sinf(t) * r1, half * 0.8f, c);
        }
      } break;
      case 'w': if (need(5)) {
        int n = (int)(a[4] * 18);
        for (int i = 0; i < n; i++) {
          float t0 = (float)i / n, t1 = (float)(i + 1) / n, x2, y2;
          P(lerpf(a[0], a[2], t0), a[1] + sinf(t0 * a[4] * TAU) * a[3], x, y); P(lerpf(a[0], a[2], t1), a[1] + sinf(t1 * a[4] * TAU) * a[3], x2, y2);
          capS(x, y, x2, y2, half, c);
        }
      } break;
      case 'h': if (need(3)) {  // a ball with engraved shading on its lower right
        P(a[0], a[1], x, y); float R = a[2] * k;
        ringS(x, y, R, half, c);
        int n = (int)(a[2] / 2.6f);
        for (int i = 0; i < n; i++) {
          float d = R * (0.05f + 0.9f * i / n), hc = sqrtf(std::max(0.0f, R * R - d * d)), s = 0.7071f;
          capS(x + d * s - hc * s * 0.9f, y + d * s + hc * s * 0.9f, x + d * s + hc * s * 0.9f, y + d * s - hc * s * 0.9f, half * 0.55f, c);
        }
      } break;
    }
  }
}
