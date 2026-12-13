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
    if (desert()) {   // freight: the desert going by under the train. Everything is sampled where the ground was, so it all slides toward +z
        float sc = mod(v.cam.w * TRAIN_SPEED, WORLD); vec2 q = wxz - vec2(0.0, sc); float dx = abs(q.x - TRAIN_X);
        float b1 = vnoise(q/8.0, 64, 21), b2 = vnoise(q/2.0, 256, 22), b3 = vnoise(q, 512, 23);
        ivec2 tq = ivec2(floor(q*4.0)) & 2047; float grain = mix(hash(ivec3(tq, 24)), 0.5, smoothstep(4.0, 24.0, d));   // coarse grain: at 80 km/h anything finer just shimmers
        vec3 sand = mix(vec3(0.60, 0.38, 0.21), vec3(0.80, 0.56, 0.33), b1*0.6 + b2*0.4) * (0.86 + 0.22*grain);
        sand = mix(sand, vec3(0.47, 0.29, 0.16), smoothstep(0.62, 0.76, b2*0.7 + b3*0.3)*0.6);           // darker hardpan
        sand = mix(sand, vec3(0.88, 0.66, 0.42), smoothstep(0.70, 0.85, b1*0.5 + b3*0.5)*0.4);           // pale drifts
        float bal = 1.0 - smoothstep(2.1, 2.9, dx + (b3 - 0.5)*0.6);
        vec3 c = mix(sand, vec3(0.36, 0.31, 0.27) * (0.7 + 0.5*grain), bal);                              // the ballast bed
        float tz = fract(q.y / 0.64); if (dx < 1.3 && tz < 0.4) c = vec3(0.24, 0.16, 0.10) * (0.8 + 0.35*grain);   // sleepers, 800 to the loop so the scroll wraps cleanly
        if (abs(dx - 0.72) < 0.045) c = vec3(0.58, 0.53, 0.50);                                          // the rails
        c *= daylight(n) * vec3(1.08, 1.0, 0.92); c += c*lights(rel, n)*5.0;
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return;
    }
    float grass = smoothstep(0.30, 0.62, big*0.65 + med*0.35 + (n.y-0.9)*0.9);
    vec3 soil = vec3(0.105, 0.098, 0.088), turf = vec3(0.150, 0.158, 0.118);
    if (frost()) { float rock = smoothstep(0.80, 0.70, n.y) * 0.8 + smoothstep(0.62, 0.78, med*0.7 + big*0.3)*0.25; soil = vec3(0.30, 0.31, 0.33); turf = vec3(0.80, 0.84, 0.90); grass = 1.0 - rock; }   // snow, with dark rock showing where it's steep
    vec3 c = mix(soil, turf, grass) * (0.66 + 0.40*tex + 0.20*tex2 + 0.12*med);
    c *= daylight(n); c += c*lights(rel, n)*5.0;
    o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
