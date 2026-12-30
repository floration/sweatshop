#version 460
#extension GL_GOOGLE_include_directive : require
#define WIDE
#include "common.glsl"
layout(location = 0) out vec2 uv;
layout(location = 1) out vec3 vW;
layout(location = 2) out vec3 vN;
// i.x: 0 sky, 1 ground, 2 cut-out, 3 its shadow, 4 saucer, 5 beam, 6 shadow of the saucer.  f: where, and which way it faces.  h: tilt x, tilt z, size, fade
const vec2 PR[11] = vec2[](vec2(0.0, -0.26), vec2(0.62, -0.30), vec2(1.12, -0.36), vec2(1.18, -0.24), vec2(2.62, 0.02), vec2(2.72, 0.08), vec2(2.58, 0.15), vec2(1.05, 0.44), vec2(0.80, 0.50), vec2(0.46, 0.74), vec2(0.0, 0.80));
const vec2 BOX[10] = vec2[](vec2(1.45, 3.75), vec2(2.35, 1.75), vec2(0.95, 2.45), vec2(1.55, 3.55), vec2(2.45, 1.95), vec2(0.85, 2.45), vec2(1.95, 1.90), vec2(2.70, 2.60), vec2(0.90, 0.75), vec2(1.10, 3.40));
void main() {
    const vec2 Q[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1)); vec2 q = Q[gl_VertexIndex % 6]; int m = pc.i.x; vN = vec3(0, 1, 0);
    if (m == 0) { uv = q; vW = vec3(0); gl_Position = vec4(q, 1, 1); return; }
    if (m == 1) { uv = q * 90.0; vW = vec3(uv.x, 0, uv.y); gl_Position = g.vp * vec4(vW, 1); return; }
    if (m == 2 || m == 3) {
        vec2 b = BOX[pc.i.y]; uv = vec2(q.x * b.x, q.y > 0.0 ? b.y : -0.12); vec3 r = vec3(cos(pc.f.w), 0, -sin(pc.f.w)); float s = pc.h.z;
        if (m == 2) vW = pc.f.xyz + r * uv.x * s + (vec3(0, 1, 0) + vec3(pc.h.x, 0, pc.h.y)) * uv.y * s; else vW = vec3(pc.f.x, 0.012, pc.f.z) + r * uv.x * s + vec3(0.62, 0, 0.34) * (uv.y * s + pc.f.y);
        vN = vec3(sin(pc.f.w), 0, cos(pc.f.w)); gl_Position = g.vp * vec4(vW, 1); return;
    }
    if (m == 4) {
        int c = gl_VertexIndex / 6, sg = c / 72, a = c % 72; vec2 k = q * 0.5 + 0.5; vec2 p0 = PR[sg], p1 = PR[sg + 1], p = mix(p0, p1, k.y), t = normalize(p1 - p0); float an = 6.2831853 * (float(a) + k.x) / 72.0; uv = vec2(an, float(sg) + k.y); vec3 l = vec3(cos(an) * p.x, p.y, sin(an) * p.x); vN = vec3(cos(an) * t.y, -t.x, sin(an) * t.y);
        l.y += pc.h.x * l.x + pc.h.y * l.z; vW = pc.f.xyz + l * pc.h.z; gl_Position = g.vp * vec4(vW, 1); return;
    }
    if (m == 5) { int a = gl_VertexIndex / 6; vec2 k = q * 0.5 + 0.5; float an = 6.2831853 * (float(a) + k.x) / 48.0; uv = vec2(an, k.y); vec3 top = pc.f.xyz + vec3(cos(an) * 0.75, -0.3, sin(an) * 0.75), bot = vec3(pc.f.x + cos(an) * 1.45, 0.03, pc.f.z + sin(an) * 1.45); vW = mix(bot, top, k.y); gl_Position = g.vp * vec4(vW, 1); return; }
    uv = q * 2.9; vW = vec3(pc.f.x + uv.x * pc.h.z + 1.9, 0.02, pc.f.z + uv.y * pc.h.z + 1.05); gl_Position = g.vp * vec4(vW, 1);
}
