// UniverseBox portable core: language shim.
//
// Every file under include/ubx/core is written in a common subset of C++17 and
// GLSL 4.50, so the exact same source runs on the CPU (reference / bake path)
// and on the GPU (Vulkan compute). Rules for core code:
//   * prefix every function with UBX_FN
//   * no swizzles beyond single components (.x .y .z .w)
//   * no arrays, no pointers, no recursion, no overloading on out-params
//   * pass large structs with UBX_CREF(T), outputs with UBX_OUT(T) / UBX_INOUT(T)
//   * wrap each file in UBX_NS_BEGIN / UBX_NS_END
//
// A GLSL translation unit must `#define UBX_GLSL 1` before including core headers.
#ifndef UBX_CORE_LANG_H
#define UBX_CORE_LANG_H

#ifdef UBX_GLSL

#define UBX_FN
#define UBX_CREF(T) in T
#define UBX_OUT(T) out T
#define UBX_INOUT(T) inout T
#define UBX_NS_BEGIN
#define UBX_NS_END

#else  // C++

#include <cmath>
#include <cstdint>
#include <type_traits>

#define UBX_FN inline
#define UBX_CREF(T) const T&
#define UBX_OUT(T) T&
#define UBX_INOUT(T) T&
#define UBX_NS_BEGIN namespace ubx {
#define UBX_NS_END }

namespace ubx {

typedef uint32_t uint;

// ---- scalar intrinsics (GLSL names) ----------------------------------------
inline float abs(float x) { return std::fabs(x); }
inline int abs(int x) { return x < 0 ? -x : x; }
inline float floor(float x) { return std::floor(x); }
inline float ceil(float x) { return std::ceil(x); }
inline float fract(float x) { return x - std::floor(x); }
// Mixed float/double arguments (e.g. max(x, 0.0)) are legal GLSL because
// GLSL literals are float; route every floating-point combination to float.
template <class A, class B>
using ubx_fp2 = typename std::enable_if<std::is_arithmetic<A>::value && std::is_arithmetic<B>::value &&
                                        (std::is_floating_point<A>::value || std::is_floating_point<B>::value),
                                        float>::type;
template <class A, class B, class C>
using ubx_fp3 = typename std::enable_if<std::is_arithmetic<A>::value && std::is_arithmetic<B>::value &&
                                        std::is_arithmetic<C>::value,
                                        float>::type;
template <class A, class B> inline ubx_fp2<A, B> min(A a, B b) { return float(a) < float(b) ? float(a) : float(b); }
template <class A, class B> inline ubx_fp2<A, B> max(A a, B b) { return float(a) > float(b) ? float(a) : float(b); }
template <class A, class B> inline ubx_fp2<A, B> pow(A a, B b) { return std::pow(float(a), float(b)); }
template <class A, class B> inline ubx_fp2<A, B> mod(A a, B b) { return float(a) - float(b) * std::floor(float(a) / float(b)); }
template <class A, class B> inline ubx_fp2<A, B> step(A e, B x) { return float(x) < float(e) ? 0.0f : 1.0f; }
template <class A, class B> inline ubx_fp2<A, B> atan(A y, B x) { return std::atan2(float(y), float(x)); }
template <class A, class B, class C> inline ubx_fp3<A, B, C> clamp(A x, B lo, C hi) {
    float v = float(x), a = float(lo), b = float(hi);
    return v < a ? a : (v > b ? b : v);
}
template <class A, class B, class C> inline ubx_fp3<A, B, C> mix(A a, B b, C t) {
    return float(a) + (float(b) - float(a)) * float(t);
}
template <class A, class B, class C> inline ubx_fp3<A, B, C> smoothstep(A lo, B hi, C x) {
    float t = clamp((float(x) - float(lo)) / (float(hi) - float(lo)), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline int min(int a, int b) { return a < b ? a : b; }
inline int max(int a, int b) { return a > b ? a : b; }
inline uint min(uint a, uint b) { return a < b ? a : b; }
inline uint max(uint a, uint b) { return a > b ? a : b; }
inline int clamp(int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
inline float sign(float x) { return x > 0.0f ? 1.0f : (x < 0.0f ? -1.0f : 0.0f); }
inline float exp(float x) { return std::exp(x); }
inline float exp2(float x) { return std::exp2(x); }
inline float log(float x) { return std::log(x); }
inline float log2(float x) { return std::log2(x); }
inline float sqrt(float x) { return std::sqrt(x); }
inline float inversesqrt(float x) { return 1.0f / std::sqrt(x); }
inline float sin(float x) { return std::sin(x); }
inline float cos(float x) { return std::cos(x); }
inline float tan(float x) { return std::tan(x); }
inline float asin(float x) { return std::asin(x); }
inline float acos(float x) { return std::acos(x); }
inline float atan(float x) { return std::atan(x); }

// ---- vectors ----------------------------------------------------------------
struct vec2 {
    float x, y;
    vec2() : x(0), y(0) {}
    explicit vec2(float s) : x(s), y(s) {}
    vec2(float a, float b) : x(a), y(b) {}
};
struct vec3 {
    float x, y, z;
    vec3() : x(0), y(0), z(0) {}
    explicit vec3(float s) : x(s), y(s), z(s) {}
    vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    vec3(vec2 a, float c) : x(a.x), y(a.y), z(c) {}
};
struct vec4 {
    float x, y, z, w;
    vec4() : x(0), y(0), z(0), w(0) {}
    explicit vec4(float s) : x(s), y(s), z(s), w(s) {}
    vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
    vec4(vec3 a, float d) : x(a.x), y(a.y), z(a.z), w(d) {}
};
struct uvec4 {
    uint x, y, z, w;
    uvec4() : x(0), y(0), z(0), w(0) {}
    uvec4(uint a, uint b, uint c, uint d) : x(a), y(b), z(c), w(d) {}
};

#define UBX_V2_BINOP(op)                                                              \
    inline vec2 operator op(vec2 a, vec2 b) { return vec2(a.x op b.x, a.y op b.y); } \
    inline vec2 operator op(vec2 a, float s) { return vec2(a.x op s, a.y op s); }   \
    inline vec2 operator op(float s, vec2 a) { return vec2(s op a.x, s op a.y); }
#define UBX_V3_BINOP(op)                                                                         \
    inline vec3 operator op(vec3 a, vec3 b) { return vec3(a.x op b.x, a.y op b.y, a.z op b.z); } \
    inline vec3 operator op(vec3 a, float s) { return vec3(a.x op s, a.y op s, a.z op s); }   \
    inline vec3 operator op(float s, vec3 a) { return vec3(s op a.x, s op a.y, s op a.z); }
#define UBX_V4_BINOP(op)                                                                       \
    inline vec4 operator op(vec4 a, vec4 b) {                                                 \
        return vec4(a.x op b.x, a.y op b.y, a.z op b.z, a.w op b.w);                          \
    }                                                                                         \
    inline vec4 operator op(vec4 a, float s) { return vec4(a.x op s, a.y op s, a.z op s, a.w op s); } \
    inline vec4 operator op(float s, vec4 a) { return vec4(s op a.x, s op a.y, s op a.z, s op a.w); }
UBX_V2_BINOP(+) UBX_V2_BINOP(-) UBX_V2_BINOP(*) UBX_V2_BINOP(/)
UBX_V3_BINOP(+) UBX_V3_BINOP(-) UBX_V3_BINOP(*) UBX_V3_BINOP(/)
UBX_V4_BINOP(+) UBX_V4_BINOP(-) UBX_V4_BINOP(*) UBX_V4_BINOP(/)
#undef UBX_V2_BINOP
#undef UBX_V3_BINOP
#undef UBX_V4_BINOP

inline vec2 operator-(vec2 a) { return vec2(-a.x, -a.y); }
inline vec3 operator-(vec3 a) { return vec3(-a.x, -a.y, -a.z); }
inline vec4 operator-(vec4 a) { return vec4(-a.x, -a.y, -a.z, -a.w); }
template <class V> inline V& operator+=(V& a, const V& b) { a = a + b; return a; }
template <class V> inline V& operator-=(V& a, const V& b) { a = a - b; return a; }
template <class V> inline V& operator*=(V& a, const V& b) { a = a * b; return a; }
inline vec2& operator*=(vec2& a, float s) { a = a * s; return a; }
inline vec3& operator*=(vec3& a, float s) { a = a * s; return a; }
inline vec4& operator*=(vec4& a, float s) { a = a * s; return a; }
inline vec3& operator/=(vec3& a, float s) { a = a / s; return a; }

inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float dot(vec4 a, vec4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
inline vec3 cross(vec3 a, vec3 b) {
    return vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline float length(vec2 a) { return std::sqrt(dot(a, a)); }
inline float length(vec3 a) { return std::sqrt(dot(a, a)); }
inline vec2 normalize(vec2 a) { return a / length(a); }
inline vec3 normalize(vec3 a) { return a / length(a); }
inline float distance(vec3 a, vec3 b) { return length(a - b); }

#define UBX_V3_FN1(fn) inline vec3 fn(vec3 a) { return vec3(fn(a.x), fn(a.y), fn(a.z)); }
UBX_V3_FN1(abs) UBX_V3_FN1(floor) UBX_V3_FN1(fract) UBX_V3_FN1(exp) UBX_V3_FN1(log)
UBX_V3_FN1(sqrt) UBX_V3_FN1(sin) UBX_V3_FN1(cos) UBX_V3_FN1(sign)
#undef UBX_V3_FN1
inline vec2 floor(vec2 a) { return vec2(std::floor(a.x), std::floor(a.y)); }
inline vec2 fract(vec2 a) { return vec2(fract(a.x), fract(a.y)); }
inline vec3 min(vec3 a, vec3 b) { return vec3(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)); }
inline vec3 max(vec3 a, vec3 b) { return vec3(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)); }
inline vec3 min(vec3 a, float b) { return vec3(min(a.x, b), min(a.y, b), min(a.z, b)); }
inline vec3 max(vec3 a, float b) { return vec3(max(a.x, b), max(a.y, b), max(a.z, b)); }
inline vec3 clamp(vec3 a, float lo, float hi) {
    return vec3(clamp(a.x, lo, hi), clamp(a.y, lo, hi), clamp(a.z, lo, hi));
}
inline vec3 pow(vec3 a, vec3 b) { return vec3(pow(a.x, b.x), pow(a.y, b.y), pow(a.z, b.z)); }
inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline vec3 mix(vec3 a, vec3 b, vec3 t) { return a + (b - a) * t; }
inline vec2 mix(vec2 a, vec2 b, float t) { return a + (b - a) * t; }

}  // namespace ubx

#endif  // UBX_GLSL

#define UBX_PI 3.14159265358979
#define UBX_TWO_PI 6.28318530717959
#define UBX_INV_PI 0.318309886183791
#define UBX_INV_4PI 0.0795774715459477

#endif  // UBX_CORE_LANG_H
