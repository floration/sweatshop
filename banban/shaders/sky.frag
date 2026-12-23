#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;
float h2(vec2 p) { p = fract(p * vec2(123.34, 345.45)); p += dot(p, p + 34.345); return fract(p.x * p.y); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h2(i), h2(i + vec2(1, 0)), f.x), mix(h2(i + vec2(0, 1)), h2(i + vec2(1, 1)), f.x), f.y); }
// pc.q: haze color, pc.p.x: aspect. Soft clouds over the haze color.
void main() {
    float t = ndc.y * 0.5 + 0.5; vec3 hz = pc.q.rgb; vec3 c = mix(hz * vec3(0.72, 0.80, 0.98), mix(hz, vec3(1.0), 0.25), t); vec2 p = vec2(ndc.x * pc.p.x, ndc.y) * 1.6 + vec2(pc.cam.w * 0.02, 0.0); float n = vn(p) * 0.5 + vn(p * 2.1 + 5.0) * 0.3 + vn(p * 4.3) * 0.2; c = mix(c, vec3(1.0), smoothstep(0.52, 0.75, n) * 0.35); o = vec4(c, 1.0);
}
