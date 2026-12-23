#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "turf.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec2 wxz; layout(location=2) in vec3 nrm; layout(location=3) in vec3 land; layout(location=0) out vec4 o;
float leafAt(vec2 p, float s) { vec2 q = fract(p) - 0.5; float a = s*977.0; q = mat2(cos(a),-sin(a),sin(a),cos(a))*q; return 1.0 - step(0.30, length(q*vec2(1.0,2.4)) + 0.25*abs(q.x)); }   // a leaf, lying any which way
void main() {
    vec3 n = normalize(nrm); float d = length(rel), aa = d*0.006 + 0.03, det = 1.0 - smoothstep(25.0, 110.0, d); float big = pn(wxz/8.0,64,1), med = pn(wxz,512,2), tex = mix(0.5, hash(ivec3(ivec2(floor(wxz*4.0))&2047,3)), det), tx2 = mix(0.5, hash(ivec3(ivec2(floor(wxz))&511,5)), det);
    vec3 rock = vec3(0.42,0.38,0.35)*(0.8+0.4*med), pave = vec3(0.50,0.47,0.44), c = turf(big, med, land.z);
    c = mix(c, rock, smoothstep(0.84,0.70,n.y+0.08*(med-0.5))); c = mix(c, pave*(0.9+0.15*tx2), smoothstep(0.52,0.66,land.y+0.12*(med-0.5))*smoothstep(0.7,0.85,n.y)); c *= 0.84 + 0.18*tex + 0.14*tx2;
    float r = land.x, town = smoothstep(0.35,0.5,land.y); c = mix(c, pave*1.08, town*(1.0-smoothstep(5.4-aa,5.4+aa,r))); vec3 tar = mix(vec3(0.42,0.34,0.25), vec3(0.225,0.232,0.255), smoothstep(0.2,0.4,land.y)); tar *= 0.92 + 0.16*tex;
    float road = 1.0 - smoothstep(3.9-aa,3.9+aa,r); c = mix(c, tar, road);
    float y = v.cam.y + rel.y, near_ = 1.0 - smoothstep(14.0, 60.0, d), kerb = smoothstep(3.9-aa,3.95,r)*(1.0-smoothstep(4.12,4.17+aa,r)), walk = step(4.0,r)*(1.0-step(5.4,r))*town, wild = (1.0-smoothstep(0.42,0.56,land.y))*smoothstep(4.4,6.0,r), cliff = smoothstep(0.84,0.70,n.y);
    vec2 g = fract(wxz), gm = min(g, 1.0-g); c *= 1.0 - 0.22*near_*max(walk, smoothstep(0.60,0.70,land.y)*step(5.4,r)*0.8)*step(min(gm.x,gm.y), 0.045);   // paving, slab by slab
    c = mix(c, vec3(0.66,0.63,0.58), kerb*town); float patch_ = step(0.80, hash(ivec3(ivec2(floor(wxz*0.5))&255, 11)))*(1.0-step(3.2,r)); c *= 1.0 - 0.13*patch_*near_;
    float crack = smoothstep(0.035, 0.0, abs(pn(wxz*0.5,256,21) - 0.5))*step(0.62, pn(wxz/16.0,32,22)); c *= 1.0 - 0.35*crack*near_*max(road*step(0.3,land.y), walk);        // tarred-over cracks
    float s = hash(ivec3(ivec2(floor(wxz*5.0))&4095, 12)), blade = hash(ivec3(ivec2(floor(wxz*vec2(9.0,3.0)))&8191, 13)); c *= mix(1.0, 0.86 + 0.28*blade, near_*wild*(1.0-cliff));
    vec3 spot = mix(vec3(0.90,0.80,0.52), vec3(0.62,0.36,0.18), smoothstep(0.30,0.56,land.z)); c = mix(c, mix(vec3(0.42,0.27,0.12), spot, wild), near_*(1.0-cliff)*step(0.985 - 0.040*wild, s)*mix(0.45, 0.8, wild)*leafAt(wxz*5.0, s));            // petals in the open, dead leaves near the woods
    c *= mix(1.0, 0.82 + 0.30*hash(ivec3(int(floor(y*1.3 + 1.4*med)) + 900, 14, 0)), cliff*0.9);                                                                              // layers in the rock
    c = mix(c, vec3(0.74,0.69,0.55), 0.7*town*(smoothstep(3.25-aa,3.3,r)-smoothstep(3.5,3.55+aa,r)));
    // puddles in the low parts of the street, more of them when it rains
    float wet = road*step(0.3,land.y)*smoothstep(0.66 - 0.22*v.misc.x, 0.72 - 0.20*v.misc.x, pn(wxz*0.25,128,31)*0.7 + med*0.3)*smoothstep(0.90,0.97,n.y);
    vec3 V = rel/d, P = lights(rel,n); float sh = shadow(rel, n); vec3 q = c*(daylight(n, sh) + P*2.6)*mix(1.0, 0.8, v.misc.x);
    if (wet > 0.0) {
        vec2 rp = vec2(sin(wxz.x*5.0 + v.cam.w*2.0), cos(wxz.y*5.3 - v.cam.w*1.7))*(0.012 + 0.05*v.misc.x); vec3 R = reflect(V, normalize(n + vec3(rp.x,0,rp.y))); float fz = 0.16 + 0.70*pow(1.0 - max(dot(-V,n),0.0), 3.0);
        q = mix(q*mix(1.0,0.55,wet), air(vec3(R.x,abs(R.y),R.z)) + P*0.9, wet*fz);
    }
    o = vec4(mix(q, air(V), haze(d)), 1);
}
