// Small shared helpers: maths and a deterministic RNG. No Windows headers.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>

static const float PI = 3.14159265f, TAU = 6.2831853f;
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float sat(float t) { return clampf(t, 0, 1); }
static inline float smooth01(float t) { t = sat(t); return t * t * (3 - 2 * t); }
static inline float easeOut(float t) { t = 1 - sat(t); return 1 - t * t * t; }

struct Rng {
  uint32_t s = 0x9E3779B9u;
  void seed(uint32_t v) { s = v * 2654435761u ^ 0x5bd1e995u; if (!s) s = 1; for (int i = 0; i < 6; i++) u(); }
  uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  float f() { return (u() >> 8) * (1.0f / 16777216.0f); }
  int i(int n) { return n <= 0 ? 0 : (int)(u() % (uint32_t)n); }
};
