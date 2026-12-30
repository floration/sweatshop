// base.h - math and small helpers. No dependencies beyond the C/C++ runtime.
#pragma once
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int64_t i64;

static const float PI = 3.14159265358979f;

template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

struct vec3 {
    float x, y, z;
};
static inline vec3 V(float x, float y, float z) {
    vec3 v = { x, y, z };
    return v;
}
static inline vec3 operator+(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 operator-(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 operator*(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) {
    float l = len(a);
    return l > 1e-8f ? a * (1.0f / l) : V(0, 1, 0);
}
static inline u32 rnd32(u32& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}
static inline float rnd01(u32& s) { return (rnd32(s) >> 8) * (1.0f / 16777216.0f); }
static inline u64 hashOf(const void* p, size_t n, u64 h = 1469598103934665603ull) {
    const u8* b = (const u8*)p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    return h;
}
static inline u64 hashOf(const std::string& s, u64 h = 1469598103934665603ull) { return hashOf(s.data(), s.size(), h); }
static inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
static inline std::vector<std::string> split(const std::string& s, char c) {
    std::vector<std::string> o(1);
    for (char q : s) {
        if (q == c) o.push_back("");
        else o.back() += q;
    }
    return o;
}
static inline std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> o;
    std::string w;
    for (char q : s + " ") {
        if (q != ' ' && q != '\t' && q != '\r' && q != '\n') w += q;
        else if (!w.empty()) {
            o.push_back(w);
            w.clear();
        }
    }
    return o;
}
static inline std::string lower(std::string s) {
    for (char& c : s) c = (char)tolower((u8)c);
    return s;
}
static inline void replaceAll(std::string& s, const std::string& a, const std::string& b) {
    for (size_t i = s.find(a); i != std::string::npos; i = s.find(a, i + b.size())) s.replace(i, a.size(), b);
}

void logf_(const char* fmt, ...);
#define LOG(...) logf_(__VA_ARGS__)
void fatal(const char* fmt, ...);
