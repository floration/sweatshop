// Vertex format and little mesh builders. A vertex with a zero normal is drawn unlit (glowing / UI).
#pragma once
#include "base.h"

struct Vtx { float p[3]; float n[3]; uint32_t c; };
typedef std::vector<Vtx> Mesh;

static inline void vput(Mesh& o, V3 p, V3 n, uint32_t c) { o.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, c}); }
static inline void tri(Mesh& o, V3 a, V3 b, V3 c, uint32_t col) {
  V3 n = norm(cross(b - a, c - a));
  vput(o, a, n, col); vput(o, b, n, col); vput(o, c, n, col);
}
static inline void triE(Mesh& o, V3 a, V3 b, V3 c, uint32_t col) {
  V3 z = {0, 0, 0};
  vput(o, a, z, col); vput(o, b, z, col); vput(o, c, z, col);
}
static inline void quad(Mesh& o, V3 a, V3 b, V3 c, V3 d, uint32_t col) { tri(o, a, b, c, col); tri(o, a, c, d, col); }
static inline void quadE(Mesh& o, V3 a, V3 b, V3 c, V3 d, uint32_t col) { triE(o, a, b, c, col); triE(o, a, c, d, col); }

// oriented box: centre c, half-extent axes ax ay az
static void box(Mesh& o, V3 c, V3 ax, V3 ay, V3 az, uint32_t col, bool glow = false) {
  V3 p[8];
  for (int i = 0; i < 8; i++) p[i] = c + ax * ((i & 1) ? 1.f : -1.f) + ay * ((i & 2) ? 1.f : -1.f) + az * ((i & 4) ? 1.f : -1.f);
  static const int f[6][4] = {{0, 2, 6, 4}, {1, 5, 7, 3}, {0, 4, 5, 1}, {2, 3, 7, 6}, {0, 1, 3, 2}, {4, 6, 7, 5}};
  for (auto& q : f) {
    if (glow) quadE(o, p[q[0]], p[q[1]], p[q[2]], p[q[3]], col);
    else quad(o, p[q[0]], p[q[1]], p[q[2]], p[q[3]], col);
  }
}
// box from a to b (thickness along two axes perpendicular to b-a, oriented by hint)
static void beam(Mesh& o, V3 a, V3 b, float w, float h, V3 hint, uint32_t col, bool glow = false) {
  V3 d = b - a;
  float l = len(d);
  if (l < 1e-4f) return;
  V3 f = d * (1 / l);
  V3 s = cross(f, hint);
  if (len(s) < 1e-3f) s = cross(f, v3(1, 0, 0));
  s = norm(s);
  V3 u = cross(s, f);
  box(o, (a + b) * 0.5f, f * (l * 0.5f), s * w, u * h, col, glow);
}
// smooth-shaded tube segment between two rings
static void tubeSeg(Mesh& o, V3 c0, V3 r0, V3 u0, V3 c1, V3 r1, V3 u1, float rad, int sides, uint32_t col0, uint32_t col1, bool glow = false) {
  for (int k = 0; k < sides; k++) {
    float a0 = TAU * k / sides, a1 = TAU * (k + 1) / sides;
    V3 n00 = r0 * cosf(a0) + u0 * sinf(a0), n01 = r0 * cosf(a1) + u0 * sinf(a1);
    V3 n10 = r1 * cosf(a0) + u1 * sinf(a0), n11 = r1 * cosf(a1) + u1 * sinf(a1);
    V3 p00 = c0 + n00 * rad, p01 = c0 + n01 * rad, p10 = c1 + n10 * rad, p11 = c1 + n11 * rad;
    V3 z = {0, 0, 0};
    if (glow) { n00 = n01 = n10 = n11 = z; }
    vput(o, p00, n00, col0); vput(o, p10, n10, col1); vput(o, p11, n11, col1);
    vput(o, p00, n00, col0); vput(o, p11, n11, col1); vput(o, p01, n01, col0);
  }
}
// low-poly cone / pyramid
static void cone(Mesh& o, V3 base, float r, float h, int sides, uint32_t col, float rot = 0) {
  V3 top = base + v3(0, h, 0);
  for (int k = 0; k < sides; k++) {
    float a0 = rot + TAU * k / sides, a1 = rot + TAU * (k + 1) / sides;
    V3 p0 = base + v3(cosf(a0) * r, 0, sinf(a0) * r), p1 = base + v3(cosf(a1) * r, 0, sinf(a1) * r);
    tri(o, p0, top, p1, col);
  }
}
// faceted blob (octahedron-ish with jitter)
static void blob(Mesh& o, V3 c, V3 rad, uint32_t col, Rng& rng, bool glow = false) {
  V3 pts[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
  for (auto& p : pts) p = c + mulc(p, rad) * rng.r(0.85f, 1.15f);
  static const int f[8][3] = {{0, 2, 4}, {4, 2, 1}, {1, 2, 5}, {5, 2, 0}, {4, 3, 0}, {1, 3, 4}, {5, 3, 1}, {0, 3, 5}};
  for (auto& t : f) {
    if (glow) triE(o, pts[t[0]], pts[t[1]], pts[t[2]], col);
    else tri(o, pts[t[0]], pts[t[1]], pts[t[2]], col);
  }
}
// camera-facing quad (for the blended pass)
static void bill(Mesh& o, V3 p, V3 r, V3 u, float s, uint32_t col) {
  V3 a = p - r * s - u * s, b = p + r * s - u * s, c = p + r * s + u * s, d = p - r * s + u * s;
  quadE(o, a, b, c, d, col);
}
static void streak(Mesh& o, V3 a, V3 b, V3 camPos, float w, uint32_t col) {
  V3 d = b - a, toC = camPos - a;
  V3 s = norm(cross(d, toC)) * w;
  quadE(o, a - s, b - s, b + s, a + s, col);
}
// 2D (pixels) for UI, premultiplied colour
static void rect2(Mesh& o, float x, float y, float w, float h, uint32_t col) {
  quadE(o, v3(x, y, 0), v3(x + w, y, 0), v3(x + w, y + h, 0), v3(x, y + h, 0), col);
}
static inline uint32_t pm(V3 c, float a) { return rgba(c * a, a); }  // premultiplied
