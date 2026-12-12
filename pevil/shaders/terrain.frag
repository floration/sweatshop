#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 wp; layout(location=1) in vec3 n; layout(location=2) in vec4 c;   // c.a: corruption
layout(location=0) out vec4 o;
float h21(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
void main() {
    vec3 N = normalize(n);
    float g = vn(wp.xz * 1.7) * 0.6 + vn(wp.xz * 6.0) * 0.4;
    vec3 base = c.rgb * (0.86 + 0.28 * g);
    float k = c.a;
    if (k > 0.01) {   // living ground: veins that crawl, a slow pulse
        vec2 q = wp.xz * 0.35;
        float vein = abs(vn(q + vec2(v.cam.w * 0.05, 0.0)) - 0.5) + abs(vn(q * 2.3 + 7.0) - 0.5) * 0.5;
        float line = smoothstep(0.06, 0.0, vein) * k;
        base = mix(base, vec3(0.06, 0.0, 0.02), line * 0.8);
        base += vec3(0.55, 0.02, 0.05) * line * (0.35 + 0.35 * v.env.y);
    }
    float d = max(dot(N, v.sun.xyz), 0.0);
    vec3 amb = mix(v.fogc.rgb * 0.5, v.sky.rgb, 0.5 + 0.5 * N.y) * 0.55;
    vec3 col = base * (amb + d * vec3(1.0, 0.93, 0.82) * 0.95);
    col += vec3(1.0, 0.9, 0.85) * pow(max(dot(reflect(-v.sun.xyz, N), normalize(v.cam.xyz - wp)), 0.0), 20.0) * k * 0.25;
    o = vec4(applyFog(col, wp), 1.0);
}
