#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec2 uv; layout(location=0) out vec4 o;
float h21(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
void main() {
    vec3 d = normalize(v.fwd.xyz + v.right.xyz * uv.x * v.right.w - v.up.xyz * uv.y * v.up.w);
    vec3 c = skyColor(d);
    if (d.y > 0.0) {   // slow clouds
        vec2 q = d.xz / (d.y + 0.15) * 1.5 + vec2(v.cam.w * 0.01, 0.0);
        float cl = smoothstep(0.55, 0.85, vn(q) * 0.65 + vn(q * 2.7) * 0.35);
        c = mix(c, mix(vec3(0.95, 0.93, 0.9), vec3(0.5, 0.08, 0.08), v.env.x), cl * 0.55 * smoothstep(0.0, 0.25, d.y));
    }
    o = vec4(c, 1.0);
}
