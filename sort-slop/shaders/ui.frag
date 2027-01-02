#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 col; layout(location = 2) flat in vec4 q; layout(location = 3) flat in uint ty; layout(location = 0) out vec4 o;
float rr(vec2 p, vec2 h, float r) { vec2 d = abs(p) - h + r; return length(max(d, 0.)) + min(max(d.x, d.y), 0.) - r; }
void main() {
    float a = 1.; vec3 c = col.rgb;
    if (ty == 0u || ty == 4u) { float d = rr(uv, q.xy, q.z), w = max(q.w, fwidth(uv.x)); a = clamp(.5 - d / w, 0., 1.); if (ty == 4u) a *= clamp(.5 + (d + 1.4) / w, 0., 1.); if (q.w > 2.) a = a * a; }
    else if (ty == 1u) { float s = (texture(fontTex, uv).r - .5) * q.x + q.y; a = clamp(s + .5, 0., 1.); }
    o = vec4(c, a * col.a);
}
