#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 dir; layout(location=0) out vec4 o;
void main() { vec3 d = normalize(dir);
    if (tox() && !thermal()) {   // deep blue, the purple fog rising up into it from the horizon
        vec2 q = d.xz/(max(d.y, 0.0) + 0.25)*2.0 + vec2(v.cam.w*0.010, v.cam.w*0.006); float n = vnoise(q, 256, 91)*0.65 + vnoise(q*2.4, 256, 92)*0.35;
        vec3 blue = mix(vec3(0.030, 0.075, 0.420), vec3(0.012, 0.030, 0.230), smoothstep(0.25, 0.95, d.y)) * (0.85 + 0.3*n);
        o = vec4(mix(skyCol(d), blue, smoothstep(0.03, 0.34, d.y + (n - 0.5)*0.10)), 1); return; }
    if (room() && !thermal()) {   // panoptik: a ceiling of light panels 24 m up, dissolving into the white
        vec3 c = skyCol(d); if (d.y > 0.02) { vec2 q = (v.cam.xz + d.xz*((24.0 - v.cam.y)/d.y))/6.0, e = abs(fract(q) - 0.5), w = fwidth(q)*1.5 + 0.004; float dist = length(q*6.0 - v.cam.xz);
            float lit = (1.0 - smoothstep(0.36 - w.x, 0.36 + w.x, e.x))*(1.0 - smoothstep(0.42 - w.y, 0.42 + w.y, e.y)); c += (mix(vec3(-0.045, -0.035, -0.025), vec3(0.09, 0.07, 0.05), lit))*exp(-dist*dist/3600.0); }
        o = vec4(c, 1); return; }
    if (jungle() && !thermal()) {   // canopy: a roof of leaves with a few pale holes in it overhead, the void below
        if (d.y <= 0.0) { o = vec4(voidCol(d), 1); return; }
        vec3 c = skyCol(d); float t = max(118.0 - v.cam.y, 20.0)/max(d.y, 0.02), k = 32.0/WORLD; vec2 p = (v.cam.xz + d.xz*t)*k; float n = vnoise(p, 32, 54)*0.45 + vnoise(p*2.0, 64, 55)*0.30 + vnoise(p*8.0, 256, 56)*0.30, hole = smoothstep(0.60, 0.74, n), near = exp(-t/75.0);
        o = vec4(mix(c, mix(c*0.35, vec3(0.30, 0.39, 0.35), hole), near), 1); return; }
    if (thermal()) { float n = vnoise(d.xz/(abs(d.y)+0.3)*3.0, 256, 7); o = vec4(vec3(0.05 + 0.03*n + 0.05*exp(-abs(d.y)*6.0)), 1); } else o = vec4(skyCol(d), 1); }
