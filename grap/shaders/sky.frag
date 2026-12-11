#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// black sky, an eclipse, and far below everything a sea of fire
layout(location=0) in vec2 ndc; layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(v.fwd.xyz + v.right.xyz*ndc.x*v.right.w - v.up.xyz*ndc.y*v.up.w); float T = v.cam.w;
    vec3 c = fogCol(d);
    if (d.y > 0.0) {
        vec3 s = d*160.0; float h = hash(ivec3(floor(s))); if (h > 0.986) { vec3 f = fract(s) - 0.5; c += vec3(0.9,0.75,0.7) * smoothstep(0.32, 0.0, length(f)) * (h - 0.986) * 70.0 * (0.6 + 0.4*sin(T*2.0 + h*90.0)) * smoothstep(0.05, 0.3, d.y); }
        vec2 cp = d.xz / (d.y + 0.12); float cl = vnoise(cp*1.3 + vec2(T*0.02, 0.0)) * 0.6 + vnoise(cp*3.1 - vec2(T*0.035, T*0.01)) * 0.4;
        c = mix(c, vec3(0.16,0.02,0.03) + vec3(0.5,0.55,0.8)*v.fog.y*0.6, smoothstep(0.45, 0.85, cl) * smoothstep(0.55, 0.05, d.y) * 0.8);
    }
    vec3 M = normalize(v.moon.xyz); float a = acos(clamp(dot(d, M), -1.0, 1.0)), R = 0.095;
    if (a < R) c = vec3(0.012,0.0,0.004) + vec3(0.25,0.03,0.02)*smoothstep(R*0.7, R, a);
    else { float k = a - R; c += vec3(1.0,0.30,0.12) * exp(-k*20.0) * 0.9 + vec3(1.0,0.85,0.6) * exp(-k*110.0) * 1.4; }
    if (d.y < 0.0) {   // the abyss: a plane of slow fire far down
        vec2 p = d.xz / max(-d.y, 0.04) * 40.0; float n = vnoise(p*0.07 + vec2(T*0.03, -T*0.02)) * 0.65 + vnoise(p*0.21 - vec2(T*0.05, T*0.04)) * 0.35;
        float vein = 1.0 - abs(vnoise(p*0.11 + vec2(-T*0.02, T*0.03)) - 0.5)*2.0; vein = pow(vein, 8.0);
        float crack = smoothstep(0.6, 0.78, n) * 0.7 + vein * 0.8; vec3 lava = mix(vec3(0.07,0.008,0.01), vec3(0.95,0.32,0.06), clamp(crack,0.0,1.0)) + vec3(1.0,0.8,0.4)*smoothstep(0.82, 0.92, n)*0.6;
        float depth = smoothstep(0.02, 0.4, -d.y); c = mix(c * (1.0 - depth*0.6), lava * v.fog.z, depth * 0.92);
    }
    o = vec4(c, 1);
}
