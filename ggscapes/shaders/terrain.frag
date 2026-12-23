#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform P { vec4 off; vec4 cut; } p;
layout(location=0) in vec3 rel;
layout(location=1) in vec2 txz;
layout(location=2) in vec3 nrm;
layout(location=3) in vec3 land;   // meters to the road, town, wood
layout(location=4) in vec3 tn;
layout(location=0) out vec4 o;
float pn(vec2 q, int per, int sd) {
    ivec2 i = ivec2(floor(q));
    vec2 f = q - vec2(i);
    f = f*f*(3.0-2.0*f);
    int m = per-1;
    return mix(mix(hash(ivec3(i&m,sd)), hash(ivec3((i+ivec2(1,0))&m,sd)), f.x), mix(hash(ivec3((i+ivec2(0,1))&m,sd)), hash(ivec3((i+ivec2(1,1))&m,sd)), f.x), f.y);
}
void main() {   // src/export.h paints the same ground into a texture
    if (p.cut.w > 0.5) {
        vec2 e = abs(txz - p.cut.xy);
        if (p.cut.w > 1.5 ? dot(e,e) > p.cut.z*p.cut.z : max(e.x,e.y) > p.cut.z) discard;
    }
    vec3 n = normalize(nrm), t = normalize(tn);
    float d = length(rel), px = d*v.misc.y, aa = px*0.9 + 0.01, det = 1.0 - smoothstep(0.3, 1.2, px*4.0), up = abs(t.y);
    float big = pn(txz/8.0,64,1), med = pn(txz,512,2);
    float tex = mix(0.5, hash(ivec3(ivec2(floor(txz*4.0))&2047,3)), det), tx2 = mix(0.5, hash(ivec3(ivec2(floor(txz))&511,5)), 1.0 - smoothstep(0.3,1.2,px));
    vec3 grass = mix(vec3(0.40,0.47,0.24), vec3(0.58,0.53,0.28), big), wood = vec3(0.25,0.33,0.22), rock = vec3(0.45,0.39,0.37)*(0.8+0.4*med), pave = vec3(0.52,0.48,0.44);
    vec3 c = mix(grass, wood, smoothstep(0.40,0.62,land.z+0.2*(med-0.5)));
    c = mix(c, rock, smoothstep(0.84,0.70,up+0.08*(med-0.5)));
    c = mix(c, pave*(0.9+0.15*tx2), smoothstep(0.52,0.66,land.y+0.12*(med-0.5))*smoothstep(0.7,0.85,up));
    c *= 0.84 + 0.18*tex + 0.14*tx2;
    float r = land.x, town = smoothstep(0.35,0.5,land.y);
    c = mix(c, pave*1.08, town*(1.0-smoothstep(5.4-aa,5.4+aa,r)));
    vec3 tar = mix(vec3(0.47,0.39,0.31), vec3(0.17,0.185,0.205), smoothstep(0.2,0.4,land.y))*(0.92 + 0.16*tex);
    c = mix(c, tar, 1.0-smoothstep(3.9-aa,3.9+aa,r));
    float near_ = 1.0 - smoothstep(14.0, 60.0, px*700.0), kerb = smoothstep(3.9-aa,3.95,r)*(1.0-smoothstep(4.12,4.17+aa,r)), walk = step(4.0,r)*(1.0-step(5.4,r))*town,
          wild = (1.0-smoothstep(0.42,0.56,land.y))*smoothstep(4.4,6.0,r), cliff = smoothstep(0.84,0.70,up);
    vec2 gm = min(fract(txz), 1.0-fract(txz));
    c *= 1.0 - 0.22*near_*max(walk, smoothstep(0.60,0.70,land.y)*step(5.4,r)*0.8)*step(min(gm.x,gm.y), 0.045);                 // paving, slab by slab
    c = mix(c, vec3(0.70,0.66,0.60), kerb*town);
    c *= 1.0 - 0.13*step(0.80, hash(ivec3(ivec2(floor(txz*0.5))&255, 11)))*(1.0-step(3.2,r))*near_;                            // mended asphalt
    c *= mix(1.0, 0.86 + 0.28*hash(ivec3(ivec2(floor(txz*vec2(9.0,3.0)))&8191, 13)), near_*wild*(1.0-cliff));
    vec3 spot = mix(vec3(0.90,0.80,0.52), vec3(0.62,0.36,0.22), smoothstep(0.40,0.62,land.z));                                 // petals in the open, dead leaves in the woods
    c = mix(c, spot, near_*wild*(1.0-cliff)*step(0.986, hash(ivec3(ivec2(floor(txz*5.0))&4095, 12)))*0.7);
    c = mix(c, vec3(0.84,0.78,0.62), 0.8*town*(smoothstep(3.25-aa,3.3,r)-smoothstep(3.5,3.55+aa,r)));
    c *= daylight(n, t, v.env.y - 26.0*v.env.w)*1.05;
    o = vec4(mix(c, air(rel/max(d,1e-4)), haze(d)), 1);
}
