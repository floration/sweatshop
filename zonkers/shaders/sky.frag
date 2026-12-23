#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 dir; layout(location=0) out vec4 o;
float fbm(vec2 p) { return vnoise(p,1)*0.52 + vnoise(p*2.3+7.0,2)*0.26 + vnoise(p*5.1+3.0,3)*0.14 + vnoise(p*11.0,4)*0.08; }
void main() {
    vec3 d = normalize(dir);
    if (v.misc.w > 0.5) { o = vec4(mix(vec3(0.16,0.17,0.21), vec3(0.30,0.31,0.36), d.y*0.5+0.5), 1); return; }   // the studio the models are looked at in
    vec3 c = air(d); float s = dot(d, v.sun.xyz), up = smoothstep(0.0, 0.2, d.y);
    // stars sit in cells of a cube so they do not swim, and twinkle
    if (v.env.y > 0.2 && d.y > 0.0) {
        vec3 a = abs(d); vec2 q = a.x > a.y && a.x > a.z ? d.yz/a.x : a.y > a.z ? d.xz/a.y : d.xy/a.z; q = q*90.0 + (a.x > a.y && a.x > a.z ? 300.0 : a.y > a.z ? 600.0 : 900.0);
        ivec2 i = ivec2(floor(q)); float h = hash(ivec3(i,7)); vec2 f = fract(q) - vec2(0.3 + 0.4*hash(ivec3(i,8)), 0.3 + 0.4*hash(ivec3(i,9)));
        float tw = 0.7 + 0.3*sin(v.cam.w*(2.0 + 5.0*h) + h*90.0); c += mix(vec3(0.7,0.8,1.0), vec3(1.0,0.85,0.65), hash(ivec3(i,10)))*step(0.90,h)*smoothstep(0.11,0.0,length(f))*tw*(h-0.88)*9.0*(v.env.y-0.2)*up;
        float band = exp(-pow(dot(d, normalize(vec3(0.5,0.35,0.8)))*3.2, 2.0)); c += vec3(0.20,0.22,0.34)*band*fbm(d.xz*4.0 + d.y*3.0)*0.35*v.env.y*up;
    }
    c = mix(c, vec3(1.9,1.3,0.75), smoothstep(0.9986, 0.9990, s)*v.sun.w);
    // the moon, with its seas
    float m = dot(d, v.moon.xyz); if (m > 0.9985 && v.moon.w > 0.0) {
        vec3 r = normalize(cross(v.moon.xyz, vec3(0,1,0))), u = cross(r, v.moon.xyz); vec2 q = vec2(dot(d,r), dot(d,u))/0.050; float l = length(q);
        vec3 k = vec3(1.15,1.12,0.98)*(0.78 + 0.32*fbm(q*2.2 + 9.0))*(1.0 - 0.25*l*l); c = mix(c, k, smoothstep(1.0, 0.95, l)*v.moon.w);
    }
    if (d.y > 0.015) {   // clouds, lit from whichever side the light is on
        vec2 p = d.xz/(d.y + 0.10)*1.5 + vec2(0.010,0.006)*v.cam.w; float a = fbm(p), b = fbm(p + v.key.xz*0.22), cover = smoothstep(0.62 - 0.30*v.cloudA.w, 0.80 - 0.18*v.cloudA.w, a), l = clamp(0.5 + (a-b)*3.2, 0.0, 1.0);
        c = mix(c, mix(v.cloudA.rgb, v.cloudB.rgb, l), cover*0.86*smoothstep(0.015, 0.16, d.y));
    }
    o = vec4(c, 1);
}
