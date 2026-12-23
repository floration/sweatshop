#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform P { vec4 off; vec4 cut; vec4 water; } p;
layout(location=0) in vec3 rel;
layout(location=1) in vec2 txz;
layout(location=2) in vec3 nrm;
layout(location=3) in vec3 land;   // meters to the road, town, wood
layout(location=4) in vec3 tn;
layout(location=5) in vec4 own;
layout(location=6) in float deep;
layout(location=0) out vec4 o;
float pn(vec2 q, int per, int sd) {
    ivec2 i = ivec2(floor(q));
    vec2 f = q - vec2(i);
    f = f*f*(3.0-2.0*f);
    int m = per-1;
    return mix(mix(hash(ivec3(i&m,sd)), hash(ivec3((i+ivec2(1,0))&m,sd)), f.x), mix(hash(ivec3((i+ivec2(0,1))&m,sd)), hash(ivec3((i+ivec2(1,1))&m,sd)), f.x), f.y);
}
void main() {   // src/export.h paints the same ground into a texture
    if (p.cut.w > 0.5 && p.off.y < 0.5) { // in blocks, whole columns were left out already
        vec2 e = abs(txz - p.cut.xy);
        if (p.cut.w > 1.5 ? dot(e,e) > p.cut.z*p.cut.z : max(e.x,e.y) > p.cut.z) discard;
    }
    vec3 n = normalize(nrm), t = normalize(tn);
    g_sun = sunlit(rel);
    float d = length(rel), px = d*v.misc.y, aa = px*0.9 + 0.01, det = 1.0 - smoothstep(0.3, 1.2, px*4.0), up = abs(t.y);
    float big = pn(txz/8.0,64,1), med = pn(txz,512,2);
    float tex = mix(0.5, hash(ivec3(ivec2(floor(txz*4.0))&2047,3)), det), tx2 = mix(0.5, hash(ivec3(ivec2(floor(txz))&511,5)), 1.0 - smoothstep(0.3,1.2,px));
    vec3 grass = mix(vec3(0.40,0.47,0.24), vec3(0.58,0.53,0.28), big), wood = vec3(0.25,0.33,0.22), rock = vec3(0.45,0.39,0.37)*(0.8+0.4*med), pave = vec3(0.52,0.48,0.44);
    vec3 c = mix(grass, wood, smoothstep(0.40,0.62,land.z+0.2*(med-0.5)));
    c = mix(c, rock, smoothstep(0.84,0.70,up+0.08*(med-0.5)));
    c = mix(c, pave*(0.9+0.15*tx2), smoothstep(0.52,0.66,land.y+0.12*(med-0.5))*smoothstep(0.7,0.85,up));
    c = mix(c, own.rgb, own.a);
    c *= 0.84 + 0.18*tex + 0.14*tx2;
    if (p.water.w > 0.5) {             // a sheet of water or lava, over the ground it hides
        if (deep < -0.4) discard;
        vec3 wc = vec3(mod(p.water.y, 2.0), floor(p.water.y*0.5)/255.0, p.water.z), V = rel/max(d,1e-4), N = normalize(nrm);
        float tm = v.cam.w, dd = max(deep, 0.0);
        if (p.water.w > 1.5) {
            float a = pn(txz/8.0 + tm*0.02, 64, 21), b = pn(txz/2.0 - tm*0.03, 256, 22), e = pn(txz*2.0, 1024, 23), k = smoothstep(0.42, 0.62, a*0.6 + b*0.3 + e*0.1 + 0.10*sin(tm*0.6 + a*9.0));
            vec3 hot = mix(wc*0.42, min(wc*1.15 + vec3(0.12,0.10,0.04), vec3(1.0)), k);
            hot = mix(hot, vec3(1.0,0.93,0.70)*max(wc + 0.25, vec3(0.6)), smoothstep(0.75, 1.0, k)*smoothstep(1.2, 0.0, dd)*0.7);
            o = vec4(throughAir(hot, V, d, haze(d)*0.8), 1);
            return;
        }
        float w1 = pn(txz/4.0 + vec2(tm*0.10, tm*0.06), 128, 31) - 0.5, w2 = pn(txz/4.0 + vec2(-tm*0.07, tm*0.11) + 17.0, 128, 32) - 0.5, w3 = pn(txz*2.0 + vec2(tm*0.6, -tm*0.5), 1024, 33) - 0.5, w4 = pn(txz*2.0 + vec2(-tm*0.5, -tm*0.6) + 9.0, 1024, 34) - 0.5;
        float calm = 1.0 - smoothstep(0.02, 0.5, px);
        vec3 R = reflect(V, normalize(N + vec3(w1*0.10 + w3*0.09*calm, 0.0, w2*0.10 + w4*0.09*calm) + dropsOn(txz, px)));
        if (v.surf.x < 0.0) R.y = abs(R.y);
        float fr = 0.06 + 0.80*pow(1.0 - max(dot(-V, N), 0.0), 4.0), gl = max(dot(R, v.sun.xyz), 0.0);
        vec3 body = mix(c*mix(vec3(1.0), wc, 0.35), wc*(0.92 + 0.10*tex), 1.0 - exp(-dd*0.55));
        body *= daylight(N, tn, v.env.y - 40.0*v.env.w)*1.05;
        float edge = (1.0 - smoothstep(0.0, 0.28, abs(dd - 0.12 - 0.12*sin(tm*0.9 + w1*14.0))))*smoothstep(1.4, 0.2, px);
        body = mix(body, v.pal[6].rgb*0.95, edge*0.45);
        vec3 above = air(R), glint = v.pal[4].rgb*(pow(gl, 220.0)*0.9 + pow(gl, 30.0)*0.10)*(1.0 - v.pal[0].w)*v.bodies.z;
        if (v.bodies.x > 0.5) {        // the planets lie in it upside down, and every sun leaves its own path of light
            float none;
            above = orbsOver(above, R, false, none);
            for (int i = 0; i < int(v.bodies.x + 0.5); i++) {
                float g = max(dot(R, v.orb[i*6].xyz), 0.0);
                glint += v.orb[i*6+1].rgb*v.orb[i*6+2].w*(pow(g, 220.0)*0.9 + pow(g, 30.0)*0.10);
            }
        }
        body = mix(body, above, fr) + glint;
        o = vec4(throughAir(body, V, d, haze(d)), 1);
        return;
    }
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
    c = mix(c, spot, near_*wild*(1.0-cliff)*(1.0-own.a)*step(0.986, hash(ivec3(ivec2(floor(txz*5.0))&4095, 12)))*0.7);
    c = mix(c, vec3(0.84,0.78,0.62), 0.8*town*(smoothstep(3.25-aa,3.3,r)-smoothstep(3.5,3.55+aa,r)));
    vec3 V = rel/max(d,1e-4);
    vec2 wp = v.surf.x < 0.0 ? rel.xz + v.cam.xz + v.walk.xz : txz; // so that it does not end at the edge of a tile
    float white = settled(t.y, wp)*(1.0 - 0.45*(1.0-smoothstep(3.0-aa,3.6+aa,r))*step(v.wx[0].w, 0.85)), wet = v.wx[1].z*(1.0 - white)*max(t.y, 0.0);
    c = mix(c, SNOW*(0.95 + 0.05*tex + 0.03*med), white);
    c *= 1.0 - 0.38*wet;
    c *= daylight(n, t, v.env.y - 26.0*v.env.w)*1.05;
    if (wet > 0.0) {                   // it shines, and stands in the hollows
        float pool = smoothstep(0.76 - 0.14*wet, 0.80 - 0.11*wet, vnoise(wp/11.0, 71)*0.62 + vnoise(wp/3.1, 72)*0.38)*smoothstep(0.93, 0.985, t.y)*wet;
        vec3 R = reflect(V, normalize(mix(n, vec3(0,1,0), pool) + dropsOn(txz, px)*pool));
        R.y = v.surf.x < 0.0 ? abs(R.y) : R.y;
        float fr = 0.05 + 0.95*pow(1.0 - max(dot(-V, n), 0.0), 4.0);
        c = mix(c, air(R), clamp(pool*(0.30 + 0.65*fr) + 0.30*wet*fr*(1.0-pool), 0.0, 0.9));
        c += v.pal[4].rgb*pow(max(dot(R, v.sun.xyz), 0.0), 160.0)*pool*0.8*(1.0 - v.wx[2].w)*(1.0 - v.pal[0].w)*g_sun;
    }
    o = vec4(throughAir(c, V, d, haze(d)), 1);
}
