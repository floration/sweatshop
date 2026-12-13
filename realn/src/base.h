// Small math + random helpers shared by everything.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <algorithm>

static const float PI = 3.14159265f;
struct V2 { float x, y; };
static inline V2 v2(float x, float y) { return {x, y}; }
static inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
static inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
static inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
static inline V2& operator+=(V2& a, V2 b) { a.x += b.x; a.y += b.y; return a; }
static inline V2& operator-=(V2& a, V2 b) { a.x -= b.x; a.y -= b.y; return a; }
static inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
static inline float len2(V2 a) { return a.x * a.x + a.y * a.y; }
static inline float len(V2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
static inline V2 norm(V2 a) { float l = len(a); return l > 1e-6f ? a * (1.0f / l) : v2(0, 0); }
static inline V2 angv(float a) { return {cosf(a), sinf(a)}; }
static inline float angOf(V2 a) { return atan2f(a.y, a.x); }
static inline V2 rot(V2 a, float r) { float c = cosf(r), s = sinf(r); return {a.x * c - a.y * s, a.x * s + a.y * c}; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline V2 lerpv(V2 a, V2 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
static inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }

static inline uint32_t xs32(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static uint32_t g_rng = 0x9E3779B9u;
static inline float frand() { return (xs32(g_rng) >> 8) * (1.0f / 16777216.0f); }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline int irand(int n) { return n > 0 ? (int)(xs32(g_rng) % (uint32_t)n) : 0; }

struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed ? seed : 1) { for (int i = 0; i < 4; i++) xs32(s); }
  uint32_t u() { return xs32(s); }
  float f() { return (u() >> 8) * (1.0f / 16777216.0f); }
  int i(int n) { return n > 0 ? (int)(u() % (uint32_t)n) : 0; }
};

static inline uint32_t hash3(int x, int y, uint32_t s) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float hashf(int x, int y, uint32_t s) { return (hash3(x, y, s) >> 8) * (1.0f / 16777216.0f); }
static float vnoise(float x, float y, uint32_t s) {
  int ix = (int)floorf(x), iy = (int)floorf(y);
  float fx = x - ix, fy = y - iy;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  float a = hashf(ix, iy, s), b = hashf(ix + 1, iy, s), c = hashf(ix, iy + 1, s), d = hashf(ix + 1, iy + 1, s);
  return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm(float x, float y, uint32_t s, int oct = 4) {
  float sum = 0, amp = 0.5f, tot = 0;
  for (int i = 0; i < oct; i++) { sum += vnoise(x, y, s + i * 1013) * amp; tot += amp; x = x * 2.03f + 17.1f; y = y * 2.03f + 9.7f; amp *= 0.5f; }
  return sum / tot;
}
