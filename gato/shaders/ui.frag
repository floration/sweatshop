#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 c; layout(location = 2) flat in vec4 b; layout(location = 3) flat in uint t; layout(location = 0) out vec4 o;
float rr(vec2 q, vec2 h, float r) { vec2 d = abs(q) - h + r; return length(max(d, 0.)) + min(max(d.x, d.y), 0.) - r; }
void main() {   // 0 plain, 1 rounded, 2 a rounded board of painted wood
    if (t == 0u) { o = c; return; } float d = rr(uv, b.xy, b.z), a = clamp(.5 - d / max(b.w, 1.), 0., 1.); vec3 k = c.rgb;
    if (t == 2u) { float g = vn(vec3(uv.x * .010 + b.x, uv.y * .20, 1.)) * .6 + vn(vec3(uv.x * .022, uv.y * .55, 4.)) * .4; k *= .90 + .20 * g; k *= 1. + .16 * smoothstep(-5., -1.5, d) * clamp(-uv.y / b.y * 1.6, -1., 1.); } o = vec4(k, a * c.a);
}
