#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) out vec3 rel; layout(location=1) out vec3 col;
const int G = 112;   // keep in step with GRASS_G in render.h
void main() {
    const float sp = 0.5; int per = int(WORLD) * 2; int W = int(WORLD);   // half-metre cells across the whole map, wraps cleanly
    ivec2 g = ivec2(gl_InstanceIndex % G, gl_InstanceIndex / G) - G/2; ivec2 c = ivec2(floor(v.cam.xz/sp)) + g; ivec2 h = c & (per-1);
    int blade = gl_VertexIndex / 3, k = gl_VertexIndex % 3;
    float r0 = hash(ivec3(h, 20+blade)), r1 = hash(ivec3(h, 40+blade)), r2 = hash(ivec3(h, 60+blade)), r3 = hash(ivec3(h, 80+blade));
    vec2 w = (vec2(c) + vec2(r0, r1))*sp; float patchy = vnoise(vec2(h)*sp/4.0, W/4, 9)*0.7 + vnoise(vec2(h)*sp, W, 10)*0.3;
    float d = length(w - v.cam.xz); float tall = smoothstep(0.38, 0.75, patchy) * (0.16 + 0.46*r2*r2) + 0.05;
    tall *= 1.0 - smoothstep(v.fog.w*0.75, v.fog.w, d); tall *= smoothstep(0.25, 0.9, d);
    float y = heightAt(w); if (mouth(vec3(w.x, y, w.y))) tall = 0.0; vec3 p = vec3(w.x, y - 0.03, w.y); float ang = r3*6.283; vec2 side = vec2(cos(ang), sin(ang));
    float wid = max(0.014, d*v.fog.z*0.75);
    if (k == 0) p.xz -= side*wid; else if (k == 1) p.xz += side*wid; else {
        float gust = sin(v.cam.w*1.6 + w.x*0.35 + w.y*0.22)*0.5 + sin(v.cam.w*2.7 + w.y*0.6)*0.25;
        float wk = floor(v.air.w/8.0)/20.0, wy = v.air.w - floor(v.air.w/8.0)*8.0;   // the zone's wind: how hard, and toward where
        p.y += tall; p.xz += (vec2(r1, r0)-0.5)*tall*1.1 + vec2(sin(wy), -cos(wy))*tall*(0.40*gust*min(wk, 2.0) + 0.26*wk); }
    float s = (k == 2) ? 1.25 : 0.55; col = mix(vec3(0.135,0.140,0.098), vec3(0.205,0.195,0.150), r2) * s * (0.75 + 0.4*r1);
    rel = shear(p - v.cam.xyz); gl_Position = tall < 0.02 ? vec4(2,2,2,1) : proj(rel);
}
