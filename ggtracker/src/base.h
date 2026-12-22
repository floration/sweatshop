// base.h - small math, color and rng helpers. Nothing beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <vector>
#include <string>

typedef uint8_t u8; typedef int8_t i8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32;

static const float PI = 3.14159265358979f, TAU = 6.28318530717959f;

template<class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template<class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline int clampi(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float fract(float x) { return x - floorf(x); }

static inline u32 rnd32(u32& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col hexc(u32 h, float a = 1) { return C((h >> 16 & 255) / 255.0f, (h >> 8 & 255) / 255.0f, (h & 255) / 255.0f, a); }
static inline Col mixc(Col x, Col y, float t) { return C(lerpf(x.r, y.r, t), lerpf(x.g, y.g, t), lerpf(x.b, y.b, t), lerpf(x.a, y.a, t)); }
static inline Col alpha(Col c, float a) { return C(c.r, c.g, c.b, a); }

void fatal(const char* fmt, ...);
