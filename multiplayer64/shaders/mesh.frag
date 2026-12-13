#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 lp; layout(location=3) flat in vec4 c; layout(location=4) flat in vec4 misc; layout(location=5) flat in vec2 fl;
layout(location=0) out vec4 o;
void main() {
    float d = length(rel); vec3 N = normalize(n);
    ivec3 t = ivec3(floor(lp*misc.z)) + 4096, t2 = ivec3(floor(lp*misc.z*0.31)) + 4096;
    float a = hash(t), b = hash(t2); bool glow = fl.x > 0.5;
    if (thermal()) {
        float T = 0.15 + 0.05*b + 0.04*N.y;
        if (c.a > 0.99) T += 0.06 + misc.x*0.75; else T = mix(T, 0.40 + 0.58*c.a + 0.06*(a-0.5) + 0.06*N.y, fl.y * step(0.02, c.a));
        o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + lights(rel,N).r*0.1), 1); return;
    }
    if (glow && misc.y > 0.0) {   // eyes: misc.y is 1 + the player's colour slot
        const vec3 EC[8] = vec3[](vec3(1,0,0), vec3(0,1,0.8), vec3(0,1,0), vec3(1,0,1), vec3(1,1,0), vec3(0,0.15,1), vec3(1,0.5,0), vec3(0.55,0,1));
        int k = int(misc.y + 0.5) - 1; vec3 ec = (k >= 0 && k < 8) ? EC[k] : vec3(1.0,0.16,0.10);
        o = vec4(mix(ec*1.4*(0.8+0.4*a), skyCol(rel/d), fogAmt(rel, v.fog.y)), 1); return; }
    vec3 q = c.rgb * (0.70 + 0.34*a + 0.30*b) * daylight(N); q += c.rgb*lights(rel,N)*4.0; if (c.a > 0.99) q += vec3(0.8,0.16,0.03)*misc.x*misc.x*0.35;
    o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
