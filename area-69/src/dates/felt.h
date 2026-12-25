// Cards as things: textures, quads in perspective, shadows, halos, and the light of the room falling on them.
#pragma once
#include <emmintrin.h>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
// a few helpers that paint rows of the picture at the same time; whatever they are given must not touch other rows
static struct Crew {
  std::mutex m; std::condition_variable go, done; std::function<void(int, int)> job; std::atomic<int> next{0}; int end = 0, turn = 0, working = 0; int n = -1; static const int CHUNK = 12;
  void eat() { int a; while ((a = next.fetch_add(CHUNK)) < end) job(a, std::min(end, a + CHUNK)); }
  void hire() { n = std::max(0, std::min(3, (int)std::thread::hardware_concurrency() - 2)); for (int i = 0; i < n; i++) std::thread([this] { int seen = 0; for (;;) { { std::unique_lock<std::mutex> l(m); go.wait(l, [&] { return turn != seen; }); seen = turn; } eat(); { std::lock_guard<std::mutex> l(m); if (!--working) done.notify_one(); } } }).detach(); }
  template <class F> void rows(int a, int b, F f) { if (n < 0) hire(); if (!n || b - a < CHUNK * 3) { if (b > a) f(a, b); return; } { std::lock_guard<std::mutex> l(m); job = f; next = a; end = b; working = n; turn++; } go.notify_all(); eat(); std::unique_lock<std::mutex> l(m); done.wait(l, [&] { return working == 0; }); }
} CREW;
struct Tex { int n = 0, w[4] = {}, h[4] = {}; std::vector<u32> px[4]; };      // smaller and smaller copies, color already multiplied by alpha
struct Quad { float x[4], y[4]; };                                            // corners: top left, top right, bottom right, bottom left
struct V2 { float x, y; };

static V2 toScreen(float X, float Y, float Z, float* deep = 0) { float q[3] = {X - EYE[0], Y - EYE[1], Z - EYE[2]}; float d = -(q[1] * CAMN[1] + q[2] * CAMN[2]); if (deep) *deep = d; return {WW / 2 + FOC * q[0] / d, HH / 2 - FOC * (q[1] * CAMU[1] + q[2] * CAMU[2]) / d}; }
static V2 toTable(float x, float y, float Z = .06f) { float a = (x - WW / 2) / FOC, b = (HH / 2 - y) / FOC, vy = CAMU[1] * b - CAMN[1], vz = CAMU[2] * b - CAMN[2], t = (Z - EYE[2]) / vz; return {EYE[0] + a * t, EYE[1] + vy * t}; }
static Quad flat(float X, float Y, float Z, float s = 1, float rot = 0) { float c = cosf(rot), k = sinf(rot); Quad q; static const float U[4] = {-.5f, .5f, .5f, -.5f}, V[4] = {.5f, .5f, -.5f, -.5f}; for (int i = 0; i < 4; i++) { float u = U[i] * s, v = V[i] * CARDH * s; V2 p = toScreen(X + u * c - v * k, Y + u * k + v * c, Z); q.x[i] = p.x; q.y[i] = p.y; } return q; }
static Quad held(float cx, float cy, float w, float rot = 0) { float c = cosf(rot), k = sinf(rot); Quad q; static const float U[4] = {-.5f, .5f, .5f, -.5f}, V[4] = {-.5f, -.5f, .5f, .5f}; for (int i = 0; i < 4; i++) { float u = U[i] * w, v = V[i] * w * CARDH; q.x[i] = cx + u * c - v * k; q.y[i] = cy + u * k + v * c; } return q; }
// the unit square -> the quad
struct Homo { float a, b, c, d, e, f, g, h; V2 at(float u, float v) const { float w = g * u + h * v + 1; return {(a * u + b * v + c) / w, (d * u + e * v + f) / w}; } };
static Homo homo(const Quad& q) {
  float dx1 = q.x[1] - q.x[2], dx2 = q.x[3] - q.x[2], sx = q.x[0] - q.x[1] + q.x[2] - q.x[3], dy1 = q.y[1] - q.y[2], dy2 = q.y[3] - q.y[2], sy = q.y[0] - q.y[1] + q.y[2] - q.y[3], D = dx1 * dy2 - dx2 * dy1; if (fabsf(D) < 1e-6f) D = 1e-6f;
  Homo m; m.g = (sx * dy2 - dx2 * sy) / D; m.h = (dx1 * sy - sx * dy1) / D; m.a = q.x[1] - q.x[0] + m.g * q.x[1]; m.b = q.x[3] - q.x[0] + m.h * q.x[3]; m.c = q.x[0]; m.d = q.y[1] - q.y[0] + m.g * q.y[1]; m.e = q.y[3] - q.y[0] + m.h * q.y[3]; m.f = q.y[0]; return m;
}
static Quad grow(const Quad& q, float mx, float my, float dx = 0, float dy = 0) { Homo m = homo(q); V2 p[4] = {m.at(-mx, -my), m.at(1 + mx, -my), m.at(1 + mx, 1 + my), m.at(-mx, 1 + my)}; Quad o; for (int i = 0; i < 4; i++) { o.x[i] = p[i].x + dx; o.y[i] = p[i].y + dy; } return o; }

static Tex texOf(const Pic& p) {
  Tex t; t.w[0] = p.w; t.h[0] = p.h; t.px[0].resize(p.px.size()); for (size_t i = 0; i < p.px.size(); i++) { u32 c = p.px[i], a = c >> 24, k = a + (a >> 7); t.px[0][i] = a << 24 | ((c & 0xFF00FF) * k >> 8 & 0xFF00FF) | ((c & 0xFF00) * k >> 8 & 0xFF00); }
  for (t.n = 1; t.n < 4 && t.w[t.n - 1] > 7 && t.h[t.n - 1] > 7; t.n++) { int k = t.n, W = t.w[k - 1], w = t.w[k] = W / 2, h = t.h[k] = t.h[k - 1] / 2; const u32* s = t.px[k - 1].data(); t.px[k].resize(w * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const u32* q = s + y * 2 * W + x * 2; u32 A = 0, B = 0; for (u32 c : {q[0], q[1], q[W], q[W + 1]}) { A += c & 0xFF00FF; B += c >> 8 & 0xFF00FF; } t.px[k][y * w + x] = ((A + 0x20002) >> 2 & 0xFF00FF) | ((B + 0x20002) >> 2 & 0xFF00FF) << 8; } }
  return t;
}
static inline u32 mix8(u32 a, u32 b, u32 t) { return (((a & 0xFF00FF) * (256 - t) + (b & 0xFF00FF) * t) >> 8 & 0xFF00FF) | (((a >> 8 & 0xFF00FF) * (256 - t) + (b >> 8 & 0xFF00FF) * t) & 0xFF00FF00); }
static std::vector<u8> LIGHT; static int LW = 0, LHT = 0;      // how bright a card is at every fourth pixel, r g b, 128 = as painted
static const u32 PLAIN = 0xFFFFFFFF;
// lit: -1 = by the room, else the same everywhere (128 = as painted). tint: use only the alpha of the texture and paint it in this color
static void quad(const Tex& t, const Quad& q, int alpha = 256, int lit = -1, u32 tint = PLAIN, float from = -1e9f) {
  if (!t.n || alpha <= 0) return; Homo m = homo(q); float A = m.e - m.f * m.h, B = m.c * m.h - m.b, C = m.b * m.f - m.c * m.e, D = m.f * m.g - m.d, E = m.a - m.c * m.g, F = m.c * m.d - m.a * m.f, G = m.d * m.h - m.e * m.g, H = m.b * m.g - m.a * m.h, I = m.a * m.e - m.b * m.d;      // screen -> square
  float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (int i = 0; i < 4; i++) { x0 = std::min(x0, q.x[i]); x1 = std::max(x1, q.x[i]); y0 = std::min(y0, q.y[i]); y1 = std::max(y1, q.y[i]); } float wide = hypotf(q.x[2] - q.x[3], q.y[2] - q.y[3]); if (wide < 2) return; y0 = std::max(y0, from);
  float ratio = t.w[0] / wide; int lv = 0; while (lv + 1 < t.n && ratio > 1.7f) { ratio *= .5f; lv++; } int w = t.w[lv], h = t.h[lv]; const u32* px = t.px[lv].data(); int X0 = std::max(CL.x0, (int)floorf(x0)), X1 = std::min(CL.x1, (int)ceilf(x1) + 1), Y0 = std::max(CL.y0, (int)floorf(y0)), Y1 = std::min(CL.y1, (int)ceilf(y1) + 1);
  const bool two = ratio > 1.2f && tint == PLAIN;
  CREW.rows(Y0, Y1, [&](int ya, int yb) { u32 lr = 0, lg = 0, lb = 0; if (lit >= 0) lr = lg = lb = lit; for (int y = ya; y < yb; y++) {
    float fx = X0 + .5f, fy = y + .5f, U = A * fx + B * fy + C, V = D * fx + E * fy + F, S = G * fx + H * fy + I; u32* d = PX + y * WW + X0; const u8* L = lit < 0 && !LIGHT.empty() ? &LIGHT[(y >> 2) * LW * 3] : 0;
    for (int x = X0; x < X1; x++, d++, U += A, V += D, S += G) {
      float k = 1 / S, u = U * k * w - .5f, v = V * k * h - .5f; if (u < -.5f || v < -.5f || u > w - .5f || v > h - .5f) continue;
      auto get = [&](float u, float v) { int a = (int)(std::max(u, 0.f) * 256), b = (int)(std::max(v, 0.f) * 256), i = a >> 8, j = b >> 8, i1 = std::min(i + 1, w - 1), j1 = std::min(j + 1, h - 1); i = std::min(i, w - 1); j = std::min(j, h - 1); const u32* p = px + j * w; const u32* r = px + j1 * w; return mix8(mix8(p[i], p[i1], a & 255), mix8(r[i], r[i1], a & 255), b & 255); };
      u32 c; if (two) { float o = ratio * .25f; c = mix8(get(u - o, v - o), get(u + o, v + o), 128); } else c = get(u, v);
      u32 a = c >> 24; if (!a) continue; if (tint != PLAIN) { u32 k2 = a + (a >> 7); c = a << 24 | ((tint & 0xFF00FF) * k2 >> 8 & 0xFF00FF) | ((tint & 0xFF00) * k2 >> 8 & 0xFF00); }
      else { if (L) { const u8* l = L + (x >> 2) * 3; lr = l[0]; lg = l[1]; lb = l[2]; } u32 r = std::min(a, (c >> 16 & 255) * lr >> 7), g = std::min(a, (c >> 8 & 255) * lg >> 7), b = std::min(a, (c & 255) * lb >> 7); c = a << 24 | r << 16 | g << 8 | b; }
      if (alpha < 256) { c = fadeT(c, alpha); a = c >> 24; } u32 z = 256 - (a + (a >> 7)); if (TROW[y]) cover(x, y, 256 - z); *d = fadeT(*d & 0xFFFFFF, z) + (c & 0xFFFFFF);
    }
  } });
}

// ---------------------------------------------------------------- the front of a card: the picture, a clay frame over it, the heart and its number
static Tex SHADOW, HALO, SOFTROW, BACK; typedef unsigned long long u64; static std::map<u64, Tex> FACES; static const float HM = .16f;      // HM = how far a halo reaches past the card
static bool numbered(const Def& d) { if (d.kind == TALK) return true; for (auto& a : d.a) if (a.when && (a.num == POWER || a.num == GONE || a.num == POWERPASSED)) return true; return false; }
static void over(Pic& t, const Pic& s, int x, int y) { for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= t.w || Y >= t.h) continue; u32 c = s.px[j * s.w + i], a = c >> 24; if (!a) continue; u32& p = t.px[Y * t.w + X]; u32 b = p >> 24, o = a + b * (255 - a) / 255; p = o << 24 | mixc(p & 0xFFFFFF, c & 0xFFFFFF, (int)(a * 256 / std::max(o, 1u))); } }
static void stamp(Pic& t, int cx, int cy, const std::string& s, u32 c, int k, int a) { int w = 0; for (char q : s) w += FT[NUMS].g[k - 1][q - 32].adv; int x = cx - w / 2, base = cy + FT[NUMS].digit[k - 1] / 2; for (char q : s) { const Glyph& g = FT[NUMS].g[k - 1][q - 32]; for (int j = 0; j < g.h; j++) for (int i = 0; i < g.w; i++) { int X = x + g.ox + i, Y = base - g.oy + j; if (X < 0 || Y < 0 || X >= t.w || Y >= t.h) continue; u32& p = t.px[Y * t.w + X]; p = (p & 0xFF000000) | mixc(p & 0xFFFFFF, c, g.a[j * g.w + i] * a >> 8); } x += g.adv; } }
static Pic framed(const Pic& pic, const Pic& fr) {      // the frame throws a shadow onto the picture
  Pic t; t.w = FACEW; t.h = FACEH; t.px.assign(FACEW * FACEH, 0); if (pic.w != FACEW || pic.h != FACEH || fr.w != FACEW || fr.h != FACEH) return t;
  for (int y = 9; y < FACEH - 9; y++) for (int x = 9; x < FACEW - 9; x++) { float l = (float)(x - 16), u = (float)(y - 16), r = (float)(FACEW - 16 - x), b = (float)(FACEH - 16 - y), k = 1 - .62f * expf(-std::max(0.f, std::min(l, u)) / 7) - .3f * expf(-std::max(0.f, std::min(r, b)) / 4); t.px[y * FACEW + x] = 0xFF000000 | mixc(0, pic.px[y * FACEW + x] & 0xFFFFFF, (int)(std::max(k, 0.f) * 256)); }
  over(t, fr, 0, 0); return t;
}
// t = rounds left on its countdown: a clock hangs in the other corner, and the tally, if it keeps one, below
static const Tex& face(int def, bool theirs, int str, int was, int left = 0, int tal = 0) {
  int mood = str > was ? 1 : str < was ? 2 : 0; u64 key = def | (theirs ? 1 : 0) << 8 | mood << 9 | (u64)(str + 128) << 11 | (u64)left << 20 | (u64)(left ? tal : 0) << 24; auto f = FACES.find(key); if (f != FACES.end()) return f->second; if (FACES.size() > 300) FACES.clear();
  static const char* FN_[4] = {"frame_talk", "frame_arg", "frame_joke", "frame_them"}; char n[8]; sprintf(n, "c%02d", def); Pic t = framed(art(n), art(FN_[theirs ? 3 : CARD[def].kind]));
  if (numbered(CARD[def])) { const Pic& h = art(theirs ? "heart_them" : "heart_you"); Pic s = h; for (auto& c : s.px) c = (c >> 24) * 5 / 9 << 24; over(t, s, 2, 6); over(t, s, 5, 8); over(t, h, 0, 1); int cx = h.w / 2 + 1, cy = h.h / 2 - 3; std::string v = std::to_string(str); int k = v.size() > 1 ? 2 : 3; u32 c = mood == 1 ? 0xC4F878 : mood == 2 ? 0xFFB050 : 0xFFF2DA; for (int i = -2; i <= 3; i++) for (int j = -2; j <= 4; j++) stamp(t, cx + i, cy + j, v, 0x14060C, k, 60); stamp(t, cx, cy, v, c, k, 256); }
  auto hang = [&](const char* n, int x, int y, int v, int k, u32 c, int dy) { const Pic& h = art(n); Pic s = h; for (auto& c : s.px) c = (c >> 24) * 5 / 9 << 24; over(t, s, x - 3, y + 5); over(t, s, x - 1, y + 7); over(t, h, x, y); int cx = x + h.w / 2, cy = y + h.h / 2 + dy; std::string w = std::to_string(v); for (int i = -2; i <= 3; i++) for (int j = -2; j <= 4; j++) stamp(t, cx + i, cy + j, w, 0x14060C, k, 60); stamp(t, cx, cy, w, c, k, 256); };
  if (left) { const Pic& c = art("clock"); hang("clock", FACEW - c.w - 1, 0, left, 3, left == 1 ? 0xFF8058 : 0xFFF2DA, 5); if (CARD[def].clock.on) { const Pic& p = art("tally"); hang("tally", FACEW - p.w - 5, FACEH - p.h - 5, tal, tal > 9 ? 2 : 3, tal > CARD[def].clock.tally ? 0xC4F878 : tal < CARD[def].clock.tally ? 0xFFB050 : 0xFFF2DA, 0); } }
  return FACES[key] = texOf(t);
}
static void makeTextures() {
  auto soft = [](int w, int h, auto f) { Pic p; p.w = w; p.h = h; p.px.resize(w * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) p.px[y * w + x] = (u32)(std::max(0.f, std::min(1.f, f(x + .5f, y + .5f))) * 255) << 24; return texOf(p); };
  auto box = [](float x, float y, float cx, float cy, float a, float b, float r) { float u = fabsf(x - cx) - a + r, v = fabsf(y - cy) - b + r; return hypotf(std::max(u, 0.f), std::max(v, 0.f)) + std::min(std::max(u, v), 0.f) - r; };
  float s = 110, W = s * (1 + 2 * HM), H = s * CARDH * (1 + 2 * HM); SHADOW = soft((int)W, (int)H, [&](float x, float y) { float d = box(x, y, W / 2, H / 2, s / 2, s * CARDH / 2, 8), t = std::max(0.f, std::min(1.f, .5f - d / 26)); return t * t * (3 - 2 * t); });
  HALO = soft((int)W, (int)H, [&](float x, float y) { float d = box(x, y, W / 2, H / 2, s / 2, s * CARDH / 2, 8); return d < -4 ? 0.f : expf(-(d - 1) * (d - 1) / 5) + (d > 0 ? .6f * expf(-d / 6) * std::min(1.f, (HM * s - d) / 6) : 0); });
  SOFTROW = soft(500, 90, [&](float x, float y) { float d = box(x, y, 250, 45, 246, 42, 10); return d > 0 ? 0.f : .35f + .65f * expf(d / 5); });
  BACK = texOf(framed(art("back"), art("frame_back"))); const Pic& l = art("light"); LW = l.w; LHT = l.h; LIGHT.clear(); if (LW * 4 >= WW && LHT * 4 >= HH) for (u32 c : l.px) { LIGHT.push_back(c >> 16 & 255); LIGHT.push_back(c >> 8 & 255); LIGHT.push_back(c & 255); }
}

// ---------------------------------------------------------------- the room: the picture, plus the candles, which are never quite still
static void room(float t) {
  const Pic& p = art("table"); const Pic& f = art("fire"); clearText(); if (p.w != WW || p.h != HH || f.px.size() != p.px.size()) { memset(PX, 0, sizeof PX); return; }
  static int bx = 0, by = 0; if (!bx) for (int y = 0; y < HH; y++) for (int x = 0; x < WW; x++) if ((f.px[y * WW + x] & 0xF8F8F8)) { bx = std::max(bx, x + 1); by = std::max(by, y + 1); }
  float k = .5f + .22f * sinf(t * 7.3f) * sinf(t * 2.1f + 1) + .16f * sinf(t * 13.7f + 2 * sinf(t * 3.1f)) + .1f * sinf(t * 23); int a = (int)(std::max(0.f, std::min(1.f, k)) * 256 / 3); __m128i z = _mm_setzero_si128(), m = _mm_set1_epi16((short)a), no = _mm_set1_epi32(0xFFFFFF); int w = std::min(WW, (bx + 3) & ~3);
  CREW.rows(0, HH, [&](int ya, int yb) { for (int y = ya; y < yb; y++) {
    const u32* s = p.px.data() + y * WW; const u32* g = f.px.data() + y * WW; u32* d = PX + y * WW; int e = y < by ? w : 0;
    for (int x = 0; x < e; x += 4) { __m128i q = _mm_loadu_si128((const __m128i*)(g + x)), lo = _mm_srli_epi16(_mm_mullo_epi16(_mm_unpacklo_epi8(q, z), m), 8), hi = _mm_srli_epi16(_mm_mullo_epi16(_mm_unpackhi_epi8(q, z), m), 8); _mm_storeu_si128((__m128i*)(d + x), _mm_and_si128(no, _mm_adds_epu8(_mm_loadu_si128((const __m128i*)(s + x)), _mm_packus_epi16(lo, hi)))); }
    for (int x = e; x < WW; x++) d[x] = s[x] & 0xFFFFFF;
  } });
}
static void touch(const Box& b, float amt) {            // the light that comes on over a thing you can press
  const Pic& t = art("touch"); if (amt < .01f || t.w != WW) return; const int m = 44; for (int y = std::max(0, b.y - m); y < std::min(HH, b.y + b.h + m); y++) for (int x = std::max(0, b.x - m); x < std::min(WW, b.x + b.w + m); x++) {
    int o = std::max(std::max(b.x - x, x - b.x - b.w + 1), std::max(b.y - y, y - b.y - b.h + 1)); int k = (int)(amt * 256 * (o <= 0 ? 1.f : 1 - (float)o / m)); u32 c = t.px[y * WW + x], &p = PX[y * WW + x]; u32 r = std::min(255u, (p >> 16 & 255) + ((c >> 16 & 255) * k >> 8)), g = std::min(255u, (p >> 8 & 255) + ((c >> 8 & 255) * k >> 8)), l = std::min(255u, (p & 255) + ((c & 255) * k >> 8)); p = r << 16 | g << 8 | l; }
}
// a slab of dark clay of any size: the four corners of one picture, blended where they meet
static void slab(int x, int y, int w, int h, u32 tint = 0, int much = 0, int a = 256, const char* which = "plain") {
  const Pic& s = art(which); if (s.px.empty()) return; const int IN_X = 10, IN_Y = 8; int sw = s.w - 2 * IN_X, sh = s.h - 2 * IN_Y; w = std::min(w, sw * 2 - 60); h = std::min(h, sh * 2 - 60); float bw = std::min(40.f, w * .3f), bh = std::min(40.f, h * .3f);
  for (int j = 0; j < h + 10; j++) for (int i = 0; i < w + 10; i++) if (i > w - 1 || j > h - 1) dot(x + i, y + j, 0, a * (10 - std::max(i - w + 1, j - h + 1)) / 26);
  for (int j = 0; j < h; j++) { float v = std::max(0.f, std::min(1.f, (j - h * .5f) / bh + .5f)); for (int i = 0; i < w; i++) {
    float u = std::max(0.f, std::min(1.f, (i - w * .5f) / bw + .5f)); auto at = [&](int X, int Y) { return s.px[(Y + IN_Y) * s.w + X + IN_X]; }; int i2 = sw - w + i, j2 = sh - h + j; auto row = [&](int J) { if (u <= 0) return at(std::min(i, sw - 1), J); if (u >= 1) return at(std::max(i2, 0), J); return mix8(at(std::min(i, sw - 1), J), at(std::max(i2, 0), J), (u32)(u * 256)); };
    u32 c = v <= 0 ? row(std::min(j, sh - 1)) : v >= 1 ? row(std::max(j2, 0)) : mix8(row(std::min(j, sh - 1)), row(std::max(j2, 0)), (u32)(v * 256)); int o = c >> 24; if (!o) continue; c &= 0xFFFFFF; if (much) { u32 g = std::min(255u, ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) + 26); c = mixc(c, ((tint >> 16 & 255) * g >> 7 > 255 ? 255 : (tint >> 16 & 255) * g >> 7) << 16 | std::min(255u, (tint >> 8 & 255) * g >> 7) << 8 | std::min(255u, (tint & 255) * g >> 7), much); } dot(x + i, y + j, c, (o + (o >> 7)) * a >> 8); } }
}
static void ball(float x, float y, float r, int a = 256) { static Tex t; if (!t.n) t = texOf(art("ball")); quad(t, {{x - r, x + r, x + r, x - r}, {y - r, y - r, y + r, y + r}}, a, 128); }
