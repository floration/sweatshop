#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "land.glsl"
#include "turf.glsl"
// No vertex buffer: every instance is a tuft of three blades in one cell of a grid that follows the eye.
layout(location=0) out vec3 rel; layout(location=1) out vec3 c; layout(location=2) out vec3 nrm;
const int G = 260; const float S = 0.25;
void main() {
    ivec2 g = ivec2(gl_InstanceIndex%G, gl_InstanceIndex/G) - G/2, cell = ivec2(floor(v.cam.xz/S)) + g, k = cell & 2047;
    vec2 j = vec2(hash(ivec3(k,41)), hash(ivec3(k,42))), p = (vec2(cell) + j)*S; vec4 L = landAt(p);
    vec2 dxz = p - v.cam.xz; float far = length(dxz), h = hash(ivec3(k,43));
    float wild = (1.0-smoothstep(0.49,0.60,L.z))*smoothstep(mix(4.3,5.5,smoothstep(0.35,0.42,L.z)),6.4,L.y), keep = wild*(1.0 - smoothstep(18.0, 31.0, far));
    vec3 e = vec3(landAt(p+vec2(0.5,0)).x - L.x, 0.5, landAt(p+vec2(0,0.5)).x - L.x), gn = normalize(vec3(-e.x, 0.5, -e.z)); keep *= smoothstep(0.70, 0.82, gn.y);
    if (keep < h*0.9 + 0.02) { gl_Position = vec4(2,2,2,1); rel = vec3(0); c = vec3(0); nrm = vec3(0,1,0); return; }
    int bl = gl_VertexIndex/3, vi = gl_VertexIndex%3; float a = 6.2832*(hash(ivec3(k,44)) + float(bl)/3.0), hgt = (0.16 + 0.30*hash(ivec3(k,45+bl))*(0.5 + pn(p*0.5,256,2)))*min(1.0, (keep - h*0.9)*5.0);
    vec2 o = vec2(cos(a), sin(a)); vec3 q = vec3(o.x*0.05, 0.0, o.y*0.05), w = vec3(-o.y, 0, o.x)*0.020*(1.0 + far*0.05);
    if (vi == 0) q -= w; else if (vi == 1) q += w; else {
        float gust = sin(v.cam.w*1.6 + p.x*0.35 + p.y*0.22)*0.6 + sin(v.cam.w*3.9 + p.x*1.3)*0.25 + 0.3; vec2 lean = o*0.10 + vec2(1,0.6)*gust*0.10*v.misc.y;
        float foot = smoothstep(0.9, 0.2, far)*step(v.misc.z, 0.6); lean += dxz/max(far,0.05)*foot*0.3;            // bends away from your feet
        q += vec3(lean.x, hgt*(1.0 - 0.6*foot), lean.y);
    }
    rel = vec3(dxz.x, L.x - v.cam.y - 0.02, dxz.y) + q; nrm = normalize(gn + vec3(o.x,0,o.y)*0.25);
    vec3 base = turf(pn(p/8.0,64,1), pn(p,512,2), L.w); c = base*(vi == 2 ? 1.45 : 0.62)*(0.85 + 0.3*h); if (h > 0.985 && vi == 2) c = vec3(0.9,0.85,0.7);
    gl_Position = v.vp*vec4(rel,1);
}
