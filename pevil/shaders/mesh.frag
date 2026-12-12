#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 wp; layout(location=1) in vec3 n; layout(location=2) in vec3 c; layout(location=3) flat in vec4 misc;
layout(location=0) out vec4 o;
void main() {
    vec3 N = normalize(n), L = v.sun.xyz, V = normalize(v.cam.xyz - wp);
    float d = max(dot(N, L), 0.0);
    vec3 amb = mix(v.fogc.rgb * 0.55, v.sky.rgb, N.y * 0.5 + 0.5) * 0.6;
    vec3 col = c * (amb + d * vec3(1.0, 0.93, 0.82) * 0.95);
    float wet = misc.w;
    float rim = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    col += c * vec3(1.0, 0.35, 0.3) * rim * wet * 0.8;                                   // light bleeding through skin
    col += vec3(1.0, 0.9, 0.85) * pow(max(dot(reflect(-L, N), V), 0.0), 28.0) * wet * 0.55; // slime highlight
    col += c * misc.x;
    o = vec4(applyFog(col, wp), 1.0);
}
