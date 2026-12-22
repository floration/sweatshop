#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec3 n; layout(location = 2) in vec4 c; layout(location = 3) in uint m;
layout(location = 0) out vec3 wp; layout(location = 1) out vec3 lp; layout(location = 2) out vec3 wn; layout(location = 3) out vec3 ln; layout(location = 4) out vec4 col; layout(location = 5) flat out uint mt; layout(location = 6) out float lvl;
vec3 rot(vec3 v, float a) { float k = cos(a), s = sin(a); return vec3(v.x * k + v.z * s, v.y, -v.x * s + v.z * k); }
void main() {
    uint part = m >> 8 & 15u; lvl = part < 4u ? l0[part] : part < 8u ? l1[part - 4u] : 0.0; uint k = m & 255u; vec3 q = p;
    // skins and cymbals visibly shiver while they sound
    if (k == M_BRASS) q.y += sin(dot(p.xz, vec2(19.0, 13.0)) + cam.w * 41.0) * lvl * 0.012;
    if (k == M_HEAD) q += n * sin(dot(p, vec3(17.0, 9.0, 13.0)) + cam.w * 57.0) * lvl * 0.004;
    wp = rot(q, pos.w) + pos.xyz; lp = p; wn = rot(n, pos.w); ln = n; col = c; mt = m; gl_Position = vp * vec4(wp, 1);
}
