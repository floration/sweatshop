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
    { float y = v.cam.y + rel.y, near_ = 1.0 - smoothstep(14.0, 60.0, d), kerb = smoothstep(3.9-aa,3.95,r)*(1.0-smoothstep(4.12,4.17+aa,r)), walk = step(4.0,r)*(1.0-step(5.4,r))*town, wild = (1.0-smoothstep(0.42,0.56,land.y))*smoothstep(4.4,6.0,r), cliff = smoothstep(0.84,0.70,-n.y);
      vec2 g = fract(wxz), gm = min(g, 1.0-g); c *= 1.0 - 0.22*near_*max(walk, smoothstep(0.60,0.70,land.y)*step(5.4,r)*0.8)*step(min(gm.x,gm.y), 0.045);                      // paving, slab by slab
      c = mix(c, vec3(0.70,0.66,0.60), kerb*town); float patch_ = step(0.80, hash(ivec3(ivec2(floor(wxz*0.5))&255, 11)))*(1.0-step(3.2,r)); c *= 1.0 - 0.13*patch_*near_;
      float s = hash(ivec3(ivec2(floor(wxz*5.0))&4095, 12)), blade = hash(ivec3(ivec2(floor(wxz*vec2(9.0,3.0)))&8191, 13)); c *= mix(1.0, 0.86 + 0.28*blade, near_*wild*(1.0-cliff));
      vec3 spot = mix(vec3(0.90,0.80,0.52), vec3(0.62,0.36,0.22), smoothstep(0.40,0.62,land.z)); c = mix(c, spot, near_*wild*(1.0-cliff)*step(0.986, s)*0.7);                      // petals in the open, dead leaves in the woods
      c *= mix(1.0, 0.82 + 0.30*hash(ivec3(int(floor(y*1.3 + 1.4*med)) + 900, 14, 0)), cliff*0.9); }                                                                                 // layers in the rock
    c = mix(c, vec3(0.84,0.78,0.62), 0.8*town*(smoothstep(3.25-aa,3.3,r)-smoothstep(3.5,3.55+aa,r)));
    c = c*daylight(n, v.env.y-26.0)*1.05 + c*lights(rel,n)*3.0; o = vec4(mix(c, air(rel/d), haze(d)), 1);
}
