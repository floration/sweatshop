// "Ephemeris": an original typeface for this game, after the lettering on old star charts. Every letter is a few pen
// strokes (lines, curves, arcs). The pen is thicker going down than across and flares at the ends of strokes.
// The strokes are turned into a signed distance atlas at startup, so text stays crisp at any size.
// Units: capitals run from y 0 to 10 (the baseline), small letters start at 3.4, tails reach 13.
//   M move  L line  C cubic curve  O arc cx cy rx ry from to (degrees)  D dot x y r
#pragma once
#include "base.h"

struct GlyphDef { char ch; float adv; const char* path; };
static const GlyphDef GLYPHS[] = {
  {' ', 3.6f, ""},
  {'A', 8.6f, "M.4 10L4.3 0L8.2 10M1.9 6.7L6.7 6.7"},
  {'B', 7.2f, "M1 0L1 10M1 0L3.4 0C6.7 0 6.7 4.7 3.4 4.7L1 4.7M3.4 4.7C7.7 4.7 7.7 10 3.4 10L1 10"},
  {'C', 8.2f, "O4.9 5 4.2 5 -48 -312"},
  {'D', 8.8f, "M1 0L1 10M1 0L3.2 0C9.7 0 9.7 10 3.2 10L1 10"},
  {'E', 6.6f, "M1 0L1 10M1 0L5.8 0M1 4.8L5 4.8M1 10L6 10"},
  {'F', 6.1f, "M1 0L1 10M1 0L5.8 0M1 4.9L4.9 4.9"},
  {'G', 9.f, "O4.9 5 4.2 5 -48 -320M8.1 5.7L8.1 9.4M5.6 5.7L8.1 5.7"},
  {'H', 8.4f, "M1 0L1 10M7.4 0L7.4 10M1 4.8L7.4 4.8"},
  {'I', 3.f, "M1.5 0L1.5 10"},
  {'J', 4.6f, "M3.4 0L3.4 7.6C3.4 9.8 2 10.6 .3 9.9"},
  {'K', 7.6f, "M1 0L1 10M6.8 0L1 5.9M2.9 4L7.3 10"},
  {'L', 6.f, "M1 0L1 10M1 10L5.8 10"},
  {'M', 10.4f, "M1 10L1.7 0L5.2 7.6L8.7 0L9.4 10"},
  {'N', 8.8f, "M1 10L1 0L7.8 10L7.8 0"},
  {'O', 9.8f, "O4.9 5 4.2 5 0 360"},
  {'P', 6.9f, "M1 0L1 10M1 0L3.4 0C7.4 0 7.4 5.5 3.4 5.5L1 5.5"},
  {'Q', 9.8f, "O4.9 5 4.2 5 0 360M5.3 7.5L8.9 11.6"},
  {'R', 7.5f, "M1 0L1 10M1 0L3.4 0C7.2 0 7.2 5.2 3.4 5.2L1 5.2M3.5 5.2L7.2 10"},
  {'S', 6.8f, "M5.8 1.5C4.6 -.6 1 -.4 1 2.4C1 5.3 6 4.4 6 7.5C6 10.7 1.8 10.8 .7 8.4"},
  {'T', 7.4f, "M.4 0L7 0M3.7 0L3.7 10"},
  {'U', 8.4f, "M1 0L1 6.4C1 11.2 7.4 11.2 7.4 6.4L7.4 0"},
  {'V', 8.f, "M.3 0L4 10L7.7 0"},
  {'W', 11.6f, "M.3 0L3.1 10L5.8 1.6L8.5 10L11.3 0"},
  {'X', 7.6f, "M.7 0L7.1 10M6.9 0L.5 10"},
  {'Y', 7.4f, "M.3 0L3.7 5.2L3.7 10M7.1 0L3.7 5.2"},
  {'Z', 7.2f, "M.8 0L6.5 0L.7 10L6.8 10"},
  {'a', 6.2f, "M1.1 4.7C1.9 2.9 5 2.8 5 5.6L5 10M5 6.3C2.5 6.2 .8 6.8 .8 8.3C.8 10.6 4.3 10.5 5 8.1"},
  {'b', 6.9f, "M1 -.4L1 10O3.5 6.7 2.5 3.3 0 360"},
  {'c', 5.7f, "O3.5 6.7 2.7 3.3 -45 -315"},
  {'d', 6.8f, "O3.3 6.7 2.5 3.3 0 360M5.8 -.4L5.8 10"},
  {'e', 6.3f, "M.7 7L5.8 6.2M5.8 6.2C5.6 2.6 .7 2.4 .7 6.9C.7 10.7 4.6 10.9 5.7 8.6"},
  {'f', 4.1f, "M4.3 .1C2.7 -.9 1.7 .1 1.7 1.8L1.7 10M.3 3.7L3.7 3.7"},
  {'g', 6.8f, "O3.3 6.5 2.5 3.1 0 360M5.8 3.4L5.8 10.6C5.8 13.6 2.3 13.9 1 12.2"},
  {'h', 6.7f, "M1 -.4L1 10M1 5.9C1.7 2.6 5.7 2.4 5.7 5.9L5.7 10"},
  {'i', 2.7f, "M1.35 3.6L1.35 10D1.35 1.1 .78"},
  {'j', 2.9f, "M1.6 3.6L1.6 11.2C1.6 12.9 .7 13.4 -.3 13D1.6 1.1 .78"},
  {'k', 6.1f, "M1 -.4L1 10M5.2 3.5L1 7.2M2.5 6L5.8 10"},
  {'l', 2.7f, "M1.35 -.4L1.35 10"},
  {'m', 10.2f, "M1 3.5L1 10M1 5.7C1.6 2.7 5.1 2.5 5.1 5.7L5.1 10M5.1 5.7C5.7 2.7 9.2 2.5 9.2 5.7L9.2 10"},
  {'n', 6.7f, "M1 3.5L1 10M1 5.9C1.7 2.6 5.7 2.4 5.7 5.9L5.7 10"},
  {'o', 6.8f, "O3.4 6.7 2.7 3.3 0 360"},
  {'p', 6.9f, "M1 3.5L1 13.3O3.5 6.7 2.5 3.3 0 360"},
  {'q', 6.8f, "O3.3 6.7 2.5 3.3 0 360M5.8 3.5L5.8 13.3"},
  {'r', 4.5f, "M1 3.5L1 10M1 6C1.4 3.9 2.7 3.1 4.2 3.7"},
  {'s', 5.3f, "M4.4 4.5C3.6 2.9 .9 3 .9 5C.9 7.1 4.6 6.3 4.6 8.3C4.6 10.5 1.3 10.5 .6 8.9"},
  {'t', 4.3f, "M1.8 1.4L1.8 8.3C1.8 10.1 3 10.4 4 9.7M.4 3.7L3.9 3.7"},
  {'u', 6.7f, "M1 3.5L1 7.4C1 11 5 11 5.7 7.6M5.7 3.5L5.7 10"},
  {'v', 6.1f, "M.4 3.5L3.05 10L5.7 3.5"},
  {'w', 9.2f, "M.4 3.5L2.6 10L4.6 4.4L6.6 10L8.8 3.5"},
  {'x', 5.9f, "M.7 3.5L5.2 10M5.1 3.5L.6 10"},
  {'y', 6.1f, "M.4 3.5L3.1 9.8M5.7 3.5L2.5 11.6C2 12.9 1.2 13.3 .3 13"},
  {'z', 5.7f, "M.8 3.7L5 3.7L.7 10L5.2 10"},
  {'0', 6.8f, "O3.4 5 2.7 5 0 360"},
  {'1', 6.8f, "M1.8 2L3.9 0L3.9 10"},
  {'2', 6.8f, "M.9 2.5C1.4 -.9 5.9 -.8 5.7 2.7C5.6 5 2.5 7 .8 10L6 10"},
  {'3', 6.8f, "M1 1.4C2.2 -.8 5.6 -.4 5.5 2.3C5.4 4.2 4 4.7 2.6 4.7C4.5 4.7 6 5.6 5.9 7.4C5.7 10.7 1.8 10.8 .7 8.5"},
  {'4', 6.8f, "M4.6 10L4.6 0L.5 7L6.3 7"},
  {'5', 6.8f, "M5.4 0L1.7 0L1.3 4.6C3 3.3 6 3.9 5.9 6.9C5.8 10.6 1.8 10.8 .7 8.7"},
  {'6', 6.8f, "M5.1 .2C1.9 .8 .7 3.6 .7 6.9O3.4 6.9 2.7 3.1 180 540"},
  {'7', 6.8f, "M.7 0L6 0L2.4 10"},
  {'8', 6.8f, "O3.4 2.4 2.1 2.4 0 360O3.4 7.3 2.7 2.7 0 360"},
  {'9', 6.8f, "O3.4 3.1 2.7 3.1 0 360M6.1 3.1C6.1 6.4 4.9 9.2 1.7 9.8"},
  {'.', 2.6f, "D1.2 9.4 .85"},
  {',', 2.6f, "D1.3 9.4 .8M1.6 9.5L.8 11.7"},
  {':', 2.8f, "D1.4 4.6 .85D1.4 9.4 .85"},
  {';', 2.8f, "D1.4 4.6 .85D1.4 9.4 .8M1.7 9.5L.9 11.7"},
  {'!', 3.f, "M1.5 0L1.5 6.8D1.5 9.4 .85"},
  {'?', 6.f, "M.8 2.1C1.4 -.8 5.3 -.7 5.2 2.2C5.1 4.3 2.9 4.4 2.9 7D2.9 9.4 .85"},
  {'\'', 2.4f, "M1.3 -.2L1.1 2.4"},
  {'"', 4.f, "M1.2 -.2L1 2.4M3 -.2L2.8 2.4"},
  {'-', 4.6f, "M.8 6.4L3.8 6.4"},
  {'+', 6.8f, "M.8 5.4L6 5.4M3.4 2.8L3.4 8"},
  {'=', 6.8f, "M.8 4.2L6 4.2M.8 6.8L6 6.8"},
  {'(', 3.8f, "M3.3 -1C.4 2.4 .4 8.6 3.3 12"},
  {')', 3.8f, "M.5 -1C3.4 2.4 3.4 8.6 .5 12"},
  {'/', 5.f, "M4.4 -.6L.6 11.4"},
  {'%', 9.4f, "O2.4 2.3 1.7 2.3 0 360O7 7.7 1.7 2.3 0 360M7.4 0L2 10"},
  {'&', 8.6f, "M7.8 10L2 2.9C.6 -.7 5.6 -.9 5 2.2C4.6 4.2 .8 4.6 .8 7.4C.8 11.2 6.6 10.8 7.4 5.6"},
  {'*', 5.f, "M2.5 0L2.5 4.4M.6 1.1L4.4 3.3M4.4 1.1L.6 3.3"},
};

static const float FU = 4.4f;             // atlas pixels per unit
static const float FEM = 1.0f / 0.07f;    // units per em: a size of 20 gives capitals 14 tall
static const float FPX = FEM * FU;        // the size the atlas is drawn at
static const float FSPREAD = 2.2f;        // units of distance on each side of an edge
static const int FCELL_W = 76, FCELL_H = 90, FCOLS = 16, FROWS = 6;
static const int FONT_W = FCELL_W * FCOLS, FONT_H = FCELL_H * FROWS;
static const float FORG_X = 2.4f, FORG_Y = 3.6f;  // where a glyph's (0,0) sits inside its cell, in units
static float g_fontAdv[128];
static bool g_fontHas[128];
static std::vector<uint8_t> g_fontPix;

struct FSeg { float x0, y0, x1, y1, r0, r1; };

static void fontInit() {
  g_fontPix.assign(FONT_W * FONT_H, 0);
  for (const GlyphDef& g : GLYPHS) {
    int gi = g.ch - 32;
    g_fontAdv[(int)g.ch] = g.adv + 0.32f;g_fontHas[(int)g.ch] = true;
    std::vector<std::vector<std::pair<float, float>>> strokes;
    std::vector<FSeg> segs;
    const char* p = g.path;
    auto num = [&]() { char* e; float v = strtof(p, &e); p = e; while (*p == ' ') p++; return v; };
    while (*p) {
      char c = *p++;
      if (c == 'M') { float x = num(), y = num(); strokes.push_back({{x, y}}); }
      else if (c == 'L') {
        float x = num(), y = num(); auto a = strokes.back().back();
        for (int i = 1; i <= 8; i++) strokes.back().push_back({lerpf(a.first, x, i / 8.f), lerpf(a.second, y, i / 8.f)});
      } else if (c == 'C') {
        float ax = num(), ay = num(), bx = num(), by = num(), x = num(), y = num(); auto a = strokes.back().back();
        for (int i = 1; i <= 20; i++) {
          float t = i / 20.f, u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
          strokes.back().push_back({a.first * k0 + ax * k1 + bx * k2 + x * k3, a.second * k0 + ay * k1 + by * k2 + y * k3});
        }
      } else if (c == 'O') {
        float cx = num(), cy = num(), rx = num(), ry = num(), a0 = num() * PI / 180, a1 = num() * PI / 180;
        strokes.push_back({});
        for (int i = 0; i <= 44; i++) { float t = lerpf(a0, a1, i / 44.f); strokes.back().push_back({cx + rx * cosf(t), cy + ry * sinf(t)}); }
      } else if (c == 'D') { float x = num(), y = num(), r = num(); segs.push_back({x, y, x, y, r, r}); }
    }
    for (auto& s : strokes) {
      size_t n = s.size();
      if (n < 2) continue;
      std::vector<float> len(n, 0);
      for (size_t i = 1; i < n; i++) len[i] = len[i - 1] + hypotf(s[i].first - s[i - 1].first, s[i].second - s[i - 1].second);
      float total = len[n - 1];
      bool closed = hypotf(s[0].first - s[n - 1].first, s[0].second - s[n - 1].second) < 0.05f;
      auto rad = [&](size_t i) {
        size_t a = i ? i - 1 : 0, b = i + 1 < n ? i + 1 : n - 1;
        float dx = s[b].first - s[a].first, dy = s[b].second - s[a].second, l = hypotf(dx, dy);
        float v = l > 0 ? fabsf(dy) / l : 0;
        float r = lerpf(0.40f, 0.62f, v);
        if (!closed) r *= 1 + 0.30f * expf(-std::min(len[i], total - len[i]) / 0.7f);
        return r;
      };
      for (size_t i = 1; i < n; i++) segs.push_back({s[i - 1].first, s[i - 1].second, s[i].first, s[i].second, rad(i - 1), rad(i)});
    }
    int cx = (gi % FCOLS) * FCELL_W, cy = (gi / FCOLS) * FCELL_H;
    for (int y = 0; y < FCELL_H; y++) for (int x = 0; x < FCELL_W; x++) {
      float ux = (x + 0.5f) / FU - FORG_X, uy = (y + 0.5f) / FU - FORG_Y, best = 99;
      for (const FSeg& s : segs) {
        float dx = s.x1 - s.x0, dy = s.y1 - s.y0, l2 = dx * dx + dy * dy;
        float t = l2 > 0 ? sat(((ux - s.x0) * dx + (uy - s.y0) * dy) / l2) : 0;
        float ex = ux - s.x0 - dx * t, ey = uy - s.y0 - dy * t;
        best = std::min(best, sqrtf(ex * ex + ey * ey) - lerpf(s.r0, s.r1, t));
      }
      g_fontPix[(cy + y) * FONT_W + cx + x] = (uint8_t)(sat(0.5f - best / (2 * FSPREAD)) * 255 + 0.5f);
    }
  }
}
