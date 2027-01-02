#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 P; layout(location = 1) in vec3 N; layout(location = 2) in vec4 C; layout(location = 3) in uvec4 M; layout(location = 4) in vec2 T;
layout(location = 5) in vec3 IP; layout(location = 6) in vec4 IC; layout(location = 7) in vec4 IQ; layout(location = 8) in float IS; layout(location = 9) in uvec4 IX;
layout(location = 0) out vec3 wp; layout(location = 1) out vec3 wn; layout(location = 2) out vec4 col; layout(location = 3) out vec3 lp; layout(location = 4) flat out uvec4 mat; layout(location = 5) out vec2 uv; layout(location = 6) flat out vec4 iq; layout(location = 7) flat out uvec4 ix; layout(location = 8) out vec3 ln;
vec3 qr(vec4 q, vec3 v) { vec3 t = 2. * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
void main() {
    vec4 q = normalize(IQ); wp = IP + qr(q, P * IS); wn = qr(q, N); ln = N; col = C * IC; lp = P; mat = M; uv = T; iq = q; ix = IX;
    gl_Position = (flag == 1u ? views[view].sa : flag == 2u ? views[view].sb : views[view].vp) * vec4(wp, 1);
}
