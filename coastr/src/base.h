// Small math kit: vectors, matrices (column-major, reversed infinite Z for Vulkan), rng, value noise.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <vector>
#include <algorithm>
#include <unordered_map>

static const float PI = 3.14159265f, TAU = 6.2831853f, G = 9.81f;

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
static inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3 operator*(float s, V3 a) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3& operator+=(V3& a, V3 b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
static inline V3& operator-=(V3& a, V3 b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }
static inline V3& operator*=(V3& a, float s) { a.x *= s; a.y *= s; a.z *= s; return a; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V3{0, 1, 0}; }
static inline V3 lerp(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline V3 mulc(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float sgn(float v) { return v < 0 ? -1.0f : 1.0f; }
static inline float hlen(V3 a) { return sqrtf(a.x * a.x + a.z * a.z); }
static const V3 UPV = {0, 1, 0};

struct Rng {
  uint32_t s = 1;
  uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  float f() { return (u() >> 8) * (1.0f / 16777216.0f); }
  float r(float a, float b) { return a + (b - a) * f(); }
  int i(int n) { return (int)(u() % (uint32_t)n); }
  bool chance(float p) { return f() < p; }
};

static inline uint32_t hash3(int x, int y, uint32_t s) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float hashf(int x, int y, uint32_t s) { return hash3(x, y, s) * (1.0f / 4294967296.0f); }

static float vnoise(float x, float z, uint32_t s) {
  float fx = floorf(x), fz = floorf(z);
  int ix = (int)fx, iz = (int)fz;
  float tx = x - fx, tz = z - fz;
  tx = tx * tx * (3 - 2 * tx); tz = tz * tz * (3 - 2 * tz);
  float a = hashf(ix, iz, s), b = hashf(ix + 1, iz, s), c = hashf(ix, iz + 1, s), d = hashf(ix + 1, iz + 1, s);
  return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), tz);
}
static float fbm(float x, float z, int oct, uint32_t s) {
  float sum = 0, amp = 1, tot = 0;
  for (int i = 0; i < oct; i++) {
    sum += (vnoise(x, z, s + i * 101) * 2 - 1) * amp; tot += amp;
    amp *= 0.5f; x = x * 2.03f + 17.1f; z = z * 2.03f - 9.3f;
  }
  return sum / tot;
}

// column-major 4x4: m[col*4+row]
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
// reversed, infinite far plane: depth = n / -z_view (1 at the near plane, 0 at infinity); Vulkan clip y points down
static M4 perspRevInf(float fovy, float aspect, float n) {
  M4 r = {};
  float f = 1.0f / tanf(fovy * 0.5f);
  r.m[0] = f / aspect; r.m[5] = -f; r.m[11] = -1; r.m[14] = n;
  return r;
}
static M4 lookDir(V3 eye, V3 fwd, V3 up) {
  V3 f = norm(fwd), s = norm(cross(f, up)), u = cross(s, f);
  M4 r = {};
  r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
  r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
  r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
  r.m[12] = -dot(s, eye); r.m[13] = -dot(u, eye); r.m[14] = dot(f, eye); r.m[15] = 1;
  return r;
}
static M4 ortho2d(float w, float h) {
  M4 r = {};
  r.m[0] = 2 / w; r.m[5] = 2 / h; r.m[12] = -1; r.m[13] = -1; r.m[15] = 1;
  return r;
}

static inline uint32_t rgba(V3 c, float a = 1) {
  auto q = [](float v) { v = clampf(v, 0, 1); return (uint32_t)(v * 255.0f + 0.5f); };
  return q(c.x) | (q(c.y) << 8) | (q(c.z) << 16) | (q(a) << 24);
}
static inline V3 hexc(uint32_t h) { return {((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f}; }
