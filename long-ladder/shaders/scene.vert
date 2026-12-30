#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 P; layout(location = 1) in vec3 N; layout(location = 2) in vec4 C; layout(location = 3) in uvec4 M;
layout(location = 4) in vec4 R0; layout(location = 5) in vec4 R1; layout(location = 6) in vec4 R2; layout(location = 7) in vec4 IC; layout(location = 8) in uint IK; layout(location = 9) in float IX;
layout(location = 10) in float IP; layout(location = 11) in vec2 T; layout(location = 12) in uvec4 B;
layout(location = 0) out vec3 wp; layout(location = 1) out vec3 wn; layout(location = 2) out vec4 col; layout(location = 3) out vec3 lp; layout(location = 4) flat out uvec4 mat; layout(location = 5) out vec2 uv; layout(location = 6) flat out float ix;
void main() {
    ix = IX;
    vec4 h = vec4(P, 1), r0 = R0, r1 = R1, r2 = R2, c = IC;
    if (IP > 0.) {   // somebody: bones instead of a place, and a color by what the point belongs to
        uint o = uint(IP + .5), a = o + 5u + B.x * 3u, b = o + 5u + B.y * 3u; float w = float(B.z) / 255.;
        r0 = mix(lm[a], lm[b], w); r1 = mix(lm[a + 1u], lm[b + 1u], w); r2 = mix(lm[a + 2u], lm[b + 2u], w); c = vec4(lm[o + B.w].rgb, 1);
    }
    wp = vec3(dot(r0, h), dot(r1, h), dot(r2, h));
    vec3 s = vec3(dot(vec3(r0.x, r1.x, r2.x), vec3(r0.x, r1.x, r2.x)), dot(vec3(r0.y, r1.y, r2.y), vec3(r0.y, r1.y, r2.y)), dot(vec3(r0.z, r1.z, r2.z), vec3(r0.z, r1.z, r2.z)));
    vec3 n = N / max(s, vec3(1e-9)); wn = vec3(dot(r0.xyz, n), dot(r1.xyz, n), dot(r2.xyz, n));
    if (B.w == 9u) c = vec4(1);   // painted in its own color, whoever it belongs to
    col = C * c; lp = P; mat = M; if (IK > 0u) mat.z = IK; uv = T * 2.;
    gl_Position = (flag == 1u ? views[view].svp : views[view].vp) * vec4(wp, 1);
}
