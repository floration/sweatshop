// Small shared helpers: maths, a xorshift RNG and big-number formatting. No Windows headers, so the headless
// balance test (simtest.cpp) can use the game logic too.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <algorithm>

static const float PI = 3.14159265f, TAU = 6.2831853f;

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float sat(float t) { return clampf(t, 0, 1); }
static inline float smooth01(float t) { t = sat(t); return t * t * (3 - 2 * t); }

struct Rng {
  uint32_t s = 0x9E3779B9u;
  uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  float f() { return (u() >> 8) * (1.0f / 16777216.0f); }
  float r(float a, float b) { return a + (b - a) * f(); }
  float n() { return (f() + f() + f() + f() - 2.0f) * 1.7320508f; }  // ~unit gaussian
  int i(int n) { return n <= 0 ? 0 : (int)(u() % (uint32_t)n); }
};

// 1234 -> "1,234"; 12345 -> "12.3K"; 1.5e40 -> "1.50e40"
static void fmtNum(double v, char* out, size_t n, bool frac = false) {
  if (!(v == v)) { snprintf(out, n, "NaN"); return; }
  if (v > 1e300 || v < -1e300) { snprintf(out, n, v > 0 ? "inf" : "-inf"); return; }
  if (v < 0) { out[0] = '-'; fmtNum(-v, out + 1, n - 1, frac); return; }
  if (v < 1000) {
    if (frac && v < 100 && v != floor(v)) snprintf(out, n, "%.1f", v);
    else snprintf(out, n, "%d", (int)floor(v + 1e-9));
    return;
  }
  if (v < 10000) { int x = (int)floor(v); snprintf(out, n, "%d,%03d", x / 1000, x % 1000); return; }
  static const char* suf[] = {"", "K", "M", "B", "T", "Qa", "Qi", "Sx", "Sp", "Oc", "No", "Dc", "UDc", "DDc", "TDc"};
  int e = (int)floor(log10(v) + 1e-9);
  int g = e / 3;
  if (g < 15) {
    double m = v / pow(10.0, g * 3);
    if (m >= 999.95) { m /= 1000; g++; }
    if (g < 15) {
      if (m < 10) snprintf(out, n, "%.2f%s", floor(m * 100) / 100, suf[g]);
      else if (m < 100) snprintf(out, n, "%.1f%s", floor(m * 10) / 10, suf[g]);
      else snprintf(out, n, "%d%s", (int)floor(m), suf[g]);
      return;
    }
  }
  double m = v / pow(10.0, e);
  snprintf(out, n, "%.2fe%d", floor(m * 100) / 100, e);
}

static void fmtTime(double s, char* out, size_t n) {
  if (s < 0) s = 0;
  long long t = (long long)s;
  if (t < 60) snprintf(out, n, "%llds", t);
  else if (t < 3600) snprintf(out, n, "%lldm %02llds", t / 60, t % 60);
  else snprintf(out, n, "%lldh %02lldm", t / 3600, (t / 60) % 60);
}
