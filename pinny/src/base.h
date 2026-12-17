// Common includes, small vector math, random numbers and the per-frame vertex lists everything draws into.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <string>
#include <deque>
#include <algorithm>

static const float PI = 3.14159265f;

struct V2 { float x, y; };
static inline V2 v2(float x, float y) { return {x, y}; }
static inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
static inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
static inline V2 operator-(V2 a) { return {-a.x, -a.y}; }
static inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
static inline V2 operator*(float s, V2 a) { return {a.x * s, a.y * s}; }
static inline V2& operator+=(V2& a, V2 b) { a.x += b.x; a.y += b.y; return a; }
static inline V2& operator-=(V2& a, V2 b) { a.x -= b.x; a.y -= b.y; return a; }
static inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
static inline float len(V2 a) { return sqrtf(dot(a, a)); }
static inline V2 norm(V2 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V2{0, 0}; }
static inline V2 perp(V2 a) { return {-a.y, a.x}; }

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 v3(V2 p, float z) { return {p.x, p.y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
static inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3 operator*(float s, V3 a) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3& operator+=(V3& a, V3 b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-8f ? a * (1.0f / l) : V3{0, 0, 0}; }
static inline V3 lerp3(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }

static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rndu() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rndu() >> 8) * (1.0f / 16777216.0f); }
static inline float frand2() { return frand() * 2 - 1; }

struct M4 { float m[16]; };  // column major: m[col * 4 + row]
// Vulkan clip space (y down, depth 0..1), vertical fov in degrees
static M4 lookPersp(V3 eye, V3 at, V3 up, float fovY, float aspect, float zn, float zf) {
  V3 f = norm(at - eye), r = norm(cross(f, up)), u = cross(r, f);
  float ty = tanf(fovY * PI / 360.0f), tx = ty * aspect;
  float px = 1 / tx, py = 1 / ty, A = zf / (zf - zn), B = -zf * zn / (zf - zn);
  float rows[4][4] = {{px * r.x, px * r.y, px * r.z, -px * dot(r, eye)},
                      {-py * u.x, -py * u.y, -py * u.z, py * dot(u, eye)},
                      {A * f.x, A * f.y, A * f.z, -A * dot(f, eye) + B},
                      {f.x, f.y, f.z, -dot(f, eye)}};
  M4 M;
  for (int c = 0; c < 4; c++) for (int r_ = 0; r_ < 4; r_++) M.m[c * 4 + r_] = rows[r_][c];
  return M;
}

// ---- vertex lists -------------------------------------------------------------------------------------------------
struct Vtx { float p[3]; float n[3]; float c[4]; float t[2]; float m; };
static std::vector<Vtx> gW, gA, gFx, gUi;  // world opaque, world alpha-blended, additive glow, 2D overlay
static V3 gCamPos, gCamR, gCamU, gCamF;

// world materials (world.frag)
enum { MAT_PLASTIC = 0, MAT_FIELD = 1, MAT_EMIT = 2, MAT_CHROME = 3, MAT_BALL = 4, MAT_RUBBER = 5, MAT_WOOD = 6,
       MAT_SHADOW = 7, MAT_GLASSY = 8 };

struct Col { float r, g, b, a; };
static inline Col col(float r, float g, float b, float a = 1) { return {r, g, b, a}; }
static inline Col colMul(Col c, float k) { return {c.r * k, c.g * k, c.b * k, c.a}; }

static inline void pv(std::vector<Vtx>& v, V3 p, V3 n, Col c, float u, float w, float mat) {
  Vtx x = {{p.x, p.y, p.z}, {n.x, n.y, n.z}, {c.r, c.g, c.b, c.a}, {u, w}, mat};
  v.push_back(x);
}
static void tri(std::vector<Vtx>& v, V3 a, V3 b, V3 c, V3 n, Col col, float mat) {
  pv(v, a, n, col, 0, 0, mat); pv(v, b, n, col, 0, 0, mat); pv(v, c, n, col, 0, 0, mat);
}
static void quad(std::vector<Vtx>& v, V3 a, V3 b, V3 c, V3 d, V3 n, Col col, float mat) {
  pv(v, a, n, col, 0, 0, mat); pv(v, b, n, col, 1, 0, mat); pv(v, c, n, col, 1, 1, mat);
  pv(v, a, n, col, 0, 0, mat); pv(v, c, n, col, 1, 1, mat); pv(v, d, n, col, 0, 1, mat);
}
static void quadAuto(std::vector<Vtx>& v, V3 a, V3 b, V3 c, V3 d, Col col, float mat) {
  quad(v, a, b, c, d, norm(cross(b - a, c - a)), col, mat);
}
static void box(std::vector<Vtx>& v, V3 mn, V3 mx, Col col, float mat) {
  V3 p[8];
  for (int i = 0; i < 8; i++) p[i] = {i & 1 ? mx.x : mn.x, i & 2 ? mx.y : mn.y, i & 4 ? mx.z : mn.z};
  quad(v, p[0], p[2], p[6], p[4], {-1, 0, 0}, col, mat);
  quad(v, p[1], p[5], p[7], p[3], {1, 0, 0}, col, mat);
  quad(v, p[0], p[4], p[5], p[1], {0, -1, 0}, col, mat);
  quad(v, p[2], p[3], p[7], p[6], {0, 1, 0}, col, mat);
  quad(v, p[0], p[1], p[3], p[2], {0, 0, -1}, col, mat);
  quad(v, p[4], p[6], p[7], p[5], {0, 0, 1}, col, mat);
}
// a 2D outline (any winding, convex or star-shaped around its centroid) pulled up from z0 to z1: sides + top cap
static void extrude(std::vector<Vtx>& v, const std::vector<V2>& poly, float z0, float z1, Col side, Col top, float matSide,
                    float matTop, bool cap = true) {
  int n = (int)poly.size();
  if (n < 3) return;
  float area = 0;
  for (int i = 0; i < n; i++) { V2 a = poly[i], b = poly[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
  float s = area >= 0 ? 1.0f : -1.0f;
  V2 cen = {0, 0};
  for (auto& p : poly) cen += p;
  cen = cen * (1.0f / n);
  for (int i = 0; i < n; i++) {
    V2 a = poly[i], b = poly[(i + 1) % n];
    V2 e = b - a;
    V2 on = norm(V2{e.y, -e.x}) * s;
    // smooth normals: average with the neighbours' edges
    V2 ep = poly[i] - poly[(i + n - 1) % n], en = poly[(i + 2) % n] - b;
    V2 na = norm(on + norm(V2{ep.y, -ep.x}) * s), nb = norm(on + norm(V2{en.y, -en.x}) * s);
    if (dot(na, on) < 0.7f) na = on;
    if (dot(nb, on) < 0.7f) nb = on;
    V3 A0 = v3(a, z0), B0 = v3(b, z0), A1 = v3(a, z1), B1 = v3(b, z1);
    pv(v, A0, v3(na, 0), side, 0, 0, matSide); pv(v, B0, v3(nb, 0), side, 0, 0, matSide); pv(v, B1, v3(nb, 0), side, 0, 0, matSide);
    pv(v, A0, v3(na, 0), side, 0, 0, matSide); pv(v, B1, v3(nb, 0), side, 0, 0, matSide); pv(v, A1, v3(na, 0), side, 0, 0, matSide);
    if (cap) tri(v, v3(cen, z1), A1, B1, {0, 0, 1}, top, matTop);
  }
}
static std::vector<V2> capsuleOutline(V2 a, V2 b, float r, int segs = 8) {
  std::vector<V2> o;
  V2 d = norm(b - a);
  if (len(b - a) < 1e-5f) d = {1, 0};
  float base = atan2f(d.y, d.x);
  for (int i = 0; i <= segs; i++) { float t = base - PI / 2 + PI * i / segs; o.push_back(b + V2{cosf(t), sinf(t)} * r); }
  for (int i = 0; i <= segs; i++) { float t = base + PI / 2 + PI * i / segs; o.push_back(a + V2{cosf(t), sinf(t)} * r); }
  return o;
}
static std::vector<V2> circleOutline(V2 c, float r, int segs) {
  std::vector<V2> o;
  for (int i = 0; i < segs; i++) { float t = 2 * PI * i / segs; o.push_back(c + V2{cosf(t), sinf(t)} * r); }
  return o;
}
static void cylinder(std::vector<Vtx>& v, V2 c, float r, float z0, float z1, Col side, Col top, float matSide, float matTop,
                     int segs = 20) {
  extrude(v, circleOutline(c, r, segs), z0, z1, side, top, matSide, matTop);
}
static void disc(std::vector<Vtx>& v, V3 c, float r, Col col, float mat, int segs = 20) {
  for (int i = 0; i < segs; i++) {
    float a0 = 2 * PI * i / segs, a1 = 2 * PI * (i + 1) / segs;
    tri(v, c, c + V3{cosf(a0) * r, sinf(a0) * r, 0}, c + V3{cosf(a1) * r, sinf(a1) * r, 0}, {0, 0, 1}, col, mat);
  }
}
static void ring(std::vector<Vtx>& v, V3 c, float r0, float r1, Col col, float mat, int segs = 24) {
  for (int i = 0; i < segs; i++) {
    float a0 = 2 * PI * i / segs, a1 = 2 * PI * (i + 1) / segs;
    V3 i0 = c + V3{cosf(a0) * r0, sinf(a0) * r0, 0}, i1 = c + V3{cosf(a1) * r0, sinf(a1) * r0, 0};
    V3 o0 = c + V3{cosf(a0) * r1, sinf(a0) * r1, 0}, o1 = c + V3{cosf(a1) * r1, sinf(a1) * r1, 0};
    quad(v, i0, o0, o1, i1, {0, 0, 1}, col, mat);
  }
}
static void sphere(std::vector<Vtx>& v, V3 c, float r, Col col, float mat, int seg = 18, int rings = 12) {
  for (int j = 0; j < rings; j++) {
    float t0 = PI * j / rings - PI / 2, t1 = PI * (j + 1) / rings - PI / 2;
    for (int i = 0; i < seg; i++) {
      float p0 = 2 * PI * i / seg, p1 = 2 * PI * (i + 1) / seg;
      V3 n00 = {cosf(t0) * cosf(p0), cosf(t0) * sinf(p0), sinf(t0)}, n10 = {cosf(t0) * cosf(p1), cosf(t0) * sinf(p1), sinf(t0)};
      V3 n01 = {cosf(t1) * cosf(p0), cosf(t1) * sinf(p0), sinf(t1)}, n11 = {cosf(t1) * cosf(p1), cosf(t1) * sinf(p1), sinf(t1)};
      pv(v, c + n00 * r, n00, col, 0, 0, mat); pv(v, c + n10 * r, n10, col, 0, 0, mat); pv(v, c + n11 * r, n11, col, 0, 0, mat);
      pv(v, c + n00 * r, n00, col, 0, 0, mat); pv(v, c + n11 * r, n11, col, 0, 0, mat); pv(v, c + n01 * r, n01, col, 0, 0, mat);
    }
  }
}
// a round tube through 3D points (wire ramps)
static void tube(std::vector<Vtx>& v, const std::vector<V3>& p, float r, Col col, float mat, int sides = 6) {
  int n = (int)p.size();
  if (n < 2) return;
  std::vector<V3> ringP[2], ringN[2];
  V3 prevSide = {0, 0, 1};
  for (int i = 0; i < n; i++) {
    V3 t = norm(p[i < n - 1 ? i + 1 : i] - p[i > 0 ? i - 1 : i]);
    V3 s = cross(t, {0, 0, 1});
    if (len(s) < 1e-3f) s = cross(t, {1, 0, 0});
    s = norm(s);
    V3 u = cross(s, t);
    (void)prevSide;
    std::vector<V3>& RP = ringP[i & 1];
    std::vector<V3>& RN = ringN[i & 1];
    RP.clear(); RN.clear();
    for (int k = 0; k < sides; k++) {
      float a = 2 * PI * k / sides;
      V3 nn = s * cosf(a) + u * sinf(a);
      RN.push_back(nn); RP.push_back(p[i] + nn * r);
    }
    if (i > 0) {
      std::vector<V3>& QP = ringP[(i - 1) & 1];
      std::vector<V3>& QN = ringN[(i - 1) & 1];
      for (int k = 0; k < sides; k++) {
        int k2 = (k + 1) % sides;
        pv(v, QP[k], QN[k], col, 0, 0, mat); pv(v, RP[k], RN[k], col, 0, 0, mat); pv(v, RP[k2], RN[k2], col, 0, 0, mat);
        pv(v, QP[k], QN[k], col, 0, 0, mat); pv(v, RP[k2], RN[k2], col, 0, 0, mat); pv(v, QP[k2], QN[k2], col, 0, 0, mat);
      }
    }
  }
}
// camera-facing glow sprite (additive list)
static void glow(V3 p, float s, float r, float g, float b, float a = 1) {
  Col c = {r, g, b, a};
  V3 R = gCamR * s, U = gCamU * s, n = -gCamF;
  pv(gFx, p - R - U, n, c, 0, 0, 0); pv(gFx, p + R - U, n, c, 1, 0, 0); pv(gFx, p + R + U, n, c, 1, 1, 0);
  pv(gFx, p - R - U, n, c, 0, 0, 0); pv(gFx, p + R + U, n, c, 1, 1, 0); pv(gFx, p - R + U, n, c, 0, 1, 0);
}
// flat glow lying on the playfield (insert halos)
static void floorGlow(V3 p, float s, float r, float g, float b, float a = 1) {
  Col c = {r, g, b, a};
  V3 n = {0, 0, 1};
  pv(gFx, p + V3{-s, -s, 0}, n, c, 0, 0, 0); pv(gFx, p + V3{s, -s, 0}, n, c, 1, 0, 0); pv(gFx, p + V3{s, s, 0}, n, c, 1, 1, 0);
  pv(gFx, p + V3{-s, -s, 0}, n, c, 0, 0, 0); pv(gFx, p + V3{s, s, 0}, n, c, 1, 1, 0); pv(gFx, p + V3{-s, s, 0}, n, c, 0, 1, 0);
}
// glowing line from a to b (camera facing), w = half width
static void beam(V3 a, V3 b, float w, float r, float g, float bl, float al) {
  Col c = {r, g, bl, al};
  V3 d = b - a;
  V3 side = norm(cross(d, gCamPos - (a + b) * 0.5f));
  if (len(side) < 0.5f) side = gCamU;
  side = side * w;
  V3 n = -gCamF;
  pv(gFx, a - side, n, c, 0.5f, 0, 1); pv(gFx, b - side, n, c, 0.5f, 0, 1); pv(gFx, b + side, n, c, 0.5f, 1, 1);
  pv(gFx, a - side, n, c, 0.5f, 0, 1); pv(gFx, b + side, n, c, 0.5f, 1, 1); pv(gFx, a + side, n, c, 0.5f, 1, 1);
}

// ---- 2D overlay (pixel coordinates, y down) ------------------------------------------------------------------------
static void uiRect(float x, float y, float w, float h, Col c, float mode = 0) {
  V3 n = {0, 0, 1};
  pv(gUi, {x, y, 0}, n, c, 0, 0, mode); pv(gUi, {x + w, y, 0}, n, c, 1, 0, mode); pv(gUi, {x + w, y + h, 0}, n, c, 1, 1, mode);
  pv(gUi, {x, y, 0}, n, c, 0, 0, mode); pv(gUi, {x + w, y + h, 0}, n, c, 1, 1, mode); pv(gUi, {x, y + h, 0}, n, c, 0, 1, mode);
}
// vertical gradient rectangle
static void uiGrad(float x, float y, float w, float h, Col top, Col bot) {
  V3 n = {0, 0, 1};
  pv(gUi, {x, y, 0}, n, top, 0, 0, 0); pv(gUi, {x + w, y, 0}, n, top, 1, 0, 0); pv(gUi, {x + w, y + h, 0}, n, bot, 1, 1, 0);
  pv(gUi, {x, y, 0}, n, top, 0, 0, 0); pv(gUi, {x + w, y + h, 0}, n, bot, 1, 1, 0); pv(gUi, {x, y + h, 0}, n, bot, 0, 1, 0);
}
