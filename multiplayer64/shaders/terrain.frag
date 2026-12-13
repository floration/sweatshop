#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec2 wxz; layout(location=2) in vec3 nrm;
layout(location=0) out vec4 o;
void main() {
    vec3 n = normalize(nrm); float d = length(rel);
    float big = vnoise(wxz/8.0, 64, 1), med = vnoise(wxz, 512, 2);
    ivec2 t = ivec2(floor(wxz*8.0)) & 4095; float tex = mix(hash(ivec3(t, 3)), 0.5, smoothstep(6.0, 30.0, d));
    ivec2 t2 = ivec2(floor(wxz*2.0)) & 1023; float tex2 = mix(hash(ivec3(t2, 5)), 0.5, smoothstep(15.0, 60.0, d));
    if (thermal()) { float T = 0.12 + 0.06*big + 0.05*med + 0.04*tex2 + 0.10*dot(n, vec3(-0.6,0.35,-0.72)); o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + lights(rel,n).r*0.15), 1); return; }
    if (hell()) {   // a lava sea: slow rivers of melt between cooling black crust
        float tt = v.cam.w; float h = vnoise(wxz/8.0 + vec2(tt*0.030, tt*0.018), 64, 11)*0.6 + vnoise(wxz/2.0 - vec2(tt*0.07, -tt*0.05), 256, 12)*0.4;
        vec3 rock = vec3(0.075, 0.035, 0.03) * (0.7 + 0.5*tex) * daylight(n);
        vec3 lav = mix(vec3(0.75, 0.12, 0.02), vec3(1.6, 0.72, 0.12), smoothstep(0.6, 0.82, h)); lav = mix(lav, vec3(1.9, 1.4, 0.5), smoothstep(0.84, 0.95, h));
        vec3 c = mix(rock, lav, smoothstep(0.46, 0.58, h));
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0) * 0.85), 1); return;
    }
    float grass = smoothstep(0.30, 0.62, big*0.65 + med*0.35 + (n.y-0.9)*0.9);
    vec3 soil = vec3(0.105, 0.098, 0.088), turf = vec3(0.150, 0.158, 0.118);
    if (frost()) { float rock = smoothstep(0.80, 0.70, n.y) * 0.8 + smoothstep(0.62, 0.78, med*0.7 + big*0.3)*0.25; soil = vec3(0.30, 0.31, 0.33); turf = vec3(0.80, 0.84, 0.90); grass = 1.0 - rock; }   // snow, with dark rock showing where it's steep
    vec3 c = mix(soil, turf, grass) * (0.66 + 0.40*tex + 0.20*tex2 + 0.12*med);
    c *= daylight(n); c += c*lights(rel, n)*5.0;
    o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
