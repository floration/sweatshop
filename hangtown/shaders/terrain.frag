#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec2 wxz; layout(location=2) in vec3 nrm; layout(location=3) in vec3 land; layout(location=0) out vec4 o;
float pn(vec2 p, int per, int sd) { ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f); int m = per-1; return mix(mix(hash(ivec3(i&m,sd)), hash(ivec3((i+ivec2(1,0))&m,sd)), f.x), mix(hash(ivec3((i+ivec2(0,1))&m,sd)), hash(ivec3((i+ivec2(1,1))&m,sd)), f.x), f.y); }
void main() {   // the ground of this world, seen from below: it is the ceiling
    vec3 n = normalize(nrm); float d = length(rel), aa = d*0.006 + 0.03, det = 1.0 - smoothstep(25.0, 110.0, d); float big = pn(wxz/8.0,64,1), med = pn(wxz,512,2), tex = mix(0.5, hash(ivec3(ivec2(floor(wxz*4.0))&2047,3)), det), tx2 = mix(0.5, hash(ivec3(ivec2(floor(wxz))&511,5)), det);
    vec3 grass = mix(vec3(0.40,0.47,0.24), vec3(0.58,0.53,0.28), big), wood = vec3(0.25,0.33,0.22), rock = vec3(0.45,0.39,0.37)*(0.8+0.4*med), pave = vec3(0.52,0.48,0.44);
    vec3 c = mix(grass, wood, smoothstep(0.40,0.62,land.z+0.2*(med-0.5))); c = mix(c, rock, smoothstep(0.84,0.70,-n.y+0.08*(med-0.5))); c = mix(c, pave*(0.9+0.15*tx2), smoothstep(0.52,0.66,land.y+0.12*(med-0.5))*smoothstep(0.7,0.85,-n.y)); c *= 0.84 + 0.18*tex + 0.14*tx2;
    float r = land.x, town = smoothstep(0.35,0.5,land.y); c = mix(c, pave*1.08, town*(1.0-smoothstep(5.4-aa,5.4+aa,r))); vec3 tar = mix(vec3(0.47,0.39,0.31), vec3(0.17,0.185,0.205), smoothstep(0.2,0.4,land.y)); tar *= 0.92 + 0.16*tex; c = mix(c, tar, 1.0-smoothstep(3.9-aa,3.9+aa,r));
    c = mix(c, vec3(0.84,0.78,0.62), 0.8*town*(smoothstep(3.25-aa,3.3,r)-smoothstep(3.5,3.55+aa,r)));
    c = c*daylight(n, v.env.y-26.0)*1.05 + c*lights(rel,n)*3.0; o = vec4(mix(c, air(rel/d), haze(d)), 1);
}
