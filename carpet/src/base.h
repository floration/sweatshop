// Math, random and small helpers shared by everything.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <string>
#include <algorithm>

static const float PI = 3.14159265f;
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float sstep(float a, float b, float x) { return smooth01((x - a) / (b - a)); }

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
static inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3& operator+=(V3& a, V3 b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
static inline V3& operator-=(V3& a, V3 b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1.0f / l) : v3(0, 0, 0); }
static inline V3 lerpv(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline float len2d(float x, float z) { return sqrtf(x * x + z * z); }
static inline float wrapAng(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }

// column-major 4x4, Vulkan clip space (y down, depth 0..1)
struct M4 { float m[16]; };
static M4 mmul(const M4& a, const M4& b) {
  M4 r;
  for (int c = 0; c < 4; c++)
    for (int rr = 0; rr < 4; rr++) {
      float s = 0;
      for (int k = 0; k < 4; k++) s += a.m[k * 4 + rr] * b.m[c * 4 + k];
      r.m[c * 4 + rr] = s;
    }
  return r;
}
static M4 perspective(float fovy, float aspect, float zn, float zf) {
  M4 r = {};
  float t = tanf(fovy * 0.5f);
  r.m[0] = 1.0f / (aspect * t);
  r.m[5] = -1.0f / t;
  r.m[10] = zf / (zn - zf);
  r.m[11] = -1;
  r.m[14] = zn * zf / (zn - zf);
  return r;
}
static M4 lookAt(V3 eye, V3 at, V3 up) {
  V3 f = norm(at - eye), s = norm(cross(f, up)), u = cross(s, f);
  M4 r = {};
  r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
  r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
  r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
  r.m[12] = -dot(s, eye); r.m[13] = -dot(u, eye); r.m[14] = dot(f, eye);
  r.m[15] = 1;
  return r;
}
static M4 ortho2d(float w, float h) {
  M4 r = {};
  r.m[0] = 2.0f / w; r.m[5] = 2.0f / h; r.m[10] = 1; r.m[12] = -1; r.m[13] = -1; r.m[15] = 1;
  return r;
}
// world point -> window pixels; false if behind the camera
static bool project(const M4& vp, V3 p, float W, float H, float& sx, float& sy) {
  float x = vp.m[0] * p.x + vp.m[4] * p.y + vp.m[8] * p.z + vp.m[12];
  float y = vp.m[1] * p.x + vp.m[5] * p.y + vp.m[9] * p.z + vp.m[13];
  float w = vp.m[3] * p.x + vp.m[7] * p.y + vp.m[11] * p.z + vp.m[15];
  if (w < 0.1f) return false;
  sx = (x / w * 0.5f + 0.5f) * W; sy = (y / w * 0.5f + 0.5f) * H;
  return true;
}

static inline uint32_t xs32(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static uint32_t g_rng = 0x9E3779B9u;
static inline float frand() { return (xs32(g_rng) >> 8) * (1.0f / 16777216.0f); }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline int irand(int n) { return n > 0 ? (int)(xs32(g_rng) % (uint32_t)n) : 0; }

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

struct Col { float r, g, b, a; };
static inline Col rgba(float r, float g, float b, float a = 1) { return {r, g, b, a}; }
static inline Col cmul(Col c, float s) { return {c.r * s, c.g * s, c.b * s, c.a}; }
static inline Col cmix(Col a, Col b, float t) { return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)}; }
static inline Col calpha(Col c, float a) { return {c.r, c.g, c.b, a}; }
