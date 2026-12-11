#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 lit; layout(location=1) in vec3 lp; layout(location=2) in vec3 nl; layout(location=3) in vec4 fog; layout(location=4) flat in vec4 c; layout(location=5) flat in vec4 misc; layout(location=6) flat in vec4 ext;
layout(location=0) out vec4 o;
// materials (misc.x): 0 plain, 1 checker floor, 2 hazard stripes, 3 glowing, 4 zigzag trim, 5 bouncy candy stripes
void main() {
    vec3 N = normalize(nl), an = abs(N); float T = v.cam.w + misc.w;
    vec2 fc = an.x > 0.5 ? lp.zy : an.y > 0.5 ? lp.xz : lp.xy; vec2 fe = an.x > 0.5 ? ext.zy : an.y > 0.5 ? ext.xz : ext.xy;
    float edge = min(fe.x - abs(fc.x), fe.y - abs(fc.y)); float bev = 0.8 + 0.2*smoothstep(0.0, 0.06, edge);
    int m = int(misc.x + 0.5); vec3 alb = c.rgb; vec3 emi = vec3(0);
    if (m == 1) { vec2 w = lp.xz; vec2 g = floor(w / 2.0); float ch = mod(g.x + g.y, 2.0); alb = c.rgb * (0.78 + 0.22*ch);
        float rr = length(lp.xz); alb = mix(alb, vec3(1.0,0.95,0.9), smoothstep(0.08, 0.0, abs(rr - 4.0)) * 0.6); }
    else if (m == 2) { float s = step(0.5, fract((fc.x + fc.y) * 1.6 - T*1.5)); alb = mix(vec3(0.08,0.06,0.1), c.rgb, s) * bev; emi = c.rgb * s * 0.25; }
    else if (m == 3) { emi = c.rgb * (0.9 + 0.3*sin(T*8.0)); alb = vec3(0.0); }
    else if (m == 4) { float z = abs(fract(fc.x*2.0) - 0.5)*0.5; alb = mix(c.rgb, vec3(1.0), step(abs(fc.y - z + 0.12), 0.06) * 0.7) * bev; }
    else if (m == 5) { float s = step(0.5, fract(atan(lp.z, lp.x) * 1.2732 + lp.y*0.8)); alb = mix(c.rgb, vec3(1.0), s*0.75) * bev; }
    else alb *= bev;
    vec3 col = c.a > 0.5 ? c.rgb * (1.4 + misc.y) : alb * lit + emi + c.rgb * misc.y;
    col += misc.z * vec3(1.0,1.0,1.0);
    o = vec4(mix(col, fog.rgb, fog.a), 1);
}
