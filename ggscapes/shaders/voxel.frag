#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(std430,set=0,binding=2) readonly buffer Land { uint C[]; };
layout(push_constant) uniform P { vec4 off; vec4 cut; vec4 water; } p;
layout(location=0) in vec3 rel;
layout(location=1) in vec2 txz;
layout(location=2) in vec3 nrm;
layout(location=4) in vec3 tn;
layout(location=5) in vec4 own;
layout(location=7) in float wy;
layout(location=8) flat in vec2 span;
layout(location=9) flat in ivec2 cell;
layout(location=0) out vec4 o;
float higher(int x, int z) {       // does the column over there stand in the light?
    int n = int(512.0/p.off.y + 0.5);
    ivec2 c = cell + ivec2(x,z);
    if (c.x < 0 || c.y < 0 || c.x >= n || c.y >= n) return 0.0;
    return step(0.01, (float(int(C[uint(p.off.w)*257u*257u*5u + uint(c.y*n + c.x)] >> 19) - 4096)*p.off.y - span.x)*(p.water.w > 2.5 ? v.env.w : -v.env.w));
}
void main() {   // src/voxel.h has the same colors for exports
    bool roof = p.water.w > 2.5;       // of a cave: the same thing upside down
    float B = p.off.y, up = roof ? v.env.w : -v.env.w, d = length(rel), px = d*v.misc.y;
    vec3 n = normalize(nrm), t = normalize(tn), c = own.rgb, P = vec3(txz.x, wy, txz.y), V = rel/max(d,1e-4);
    if (roof && dot(n, V) > 0.0) discard;
    g_slack = 0.6 + B*1.5;
    wetOrDark(P+ vec3(p.off.x, 0, p.off.z), rel, t, V);
    if (g_rock && !roof) {
        o = vec4(throughAir(vec3(0.155,0.140,0.135)*(0.6 + 0.6*max(v.pal[9].g, 0.2)), V, d, haze(d)), away(d));
        return;
    }
    bool side = abs(t.y) < 0.5;
    g_sun *= sunlit(rel);
    ivec3 id = ivec3(floor((P - t*0.5*B)/B));
    vec2 f = fract((side ? (abs(t.x) > 0.5 ? P.zy : P.xy) : P.xz)/B);
    float down = (span.x - P.y)*up/B, lip = 0.0;
    if (side) {
        if (down < 1.0) c *= 0.92;
        else {
            c = mix(c*vec3(0.74,0.68,0.62), vec3(0.42,0.33,0.25), 0.4);
            if (down >= 4.0) c = mix(c, vec3(0.40,0.37,0.36), 0.55);
        }
        c *= 0.92 + 0.14*hash(ivec3(id.x&511, id.y, id.z&511));
        float low = clamp((P.y - span.y)*up/B, 0.0, 1.0);
        c *= 1.0 - 0.34*(1.0-low)*(1.0-low);
        lip = step(down, 0.22 + 0.16*hash(ivec3(id.x&511, 7, id.z&511)))*step(0.0, up);
    } else {
        vec4 e = vec4(higher(-1,0), higher(1,0), higher(0,-1), higher(0,1))*vec4(1.0-f.x, f.x, 1.0-f.y, f.y);
        vec4 k = vec4(higher(-1,-1), higher(1,-1), higher(-1,1), higher(1,1))*vec4((1.0-f.x)*(1.0-f.y), f.x*(1.0-f.y), (1.0-f.x)*f.y, f.x*f.y);
        e *= e;
        float a = max(max(max(e.x,e.y), max(e.z,e.w)), max(max(k.x,k.y), max(k.z,k.w)));
        c *= 1.0 - 0.36*a;
    }
    float det = 1.0 - smoothstep(0.03, 0.16, px/B), fine = hash(ivec3(ivec2(floor(f*8.0)) + (side ? id.xz + id.y*3 : id.xz)*8 & 4095, 5));
    c *= 1.0 + (fine - 0.5)*0.09*det;                                       // each block has a grain of 8 x 8
    vec2 e = min(f, 1.0-f)*B;
    c *= 1.0 - 0.16*det*(1.0 - smoothstep(0.02*B, 0.02*B + px, min(e.x,e.y)));
    c = surfaceOf(c, P, t, px, g_shine);
    vec2 wp = v.surf.x < 0.0 ? rel.xz + v.cam.xz + v.walk.xz : txz;
    vec2 mid = wp - txz + (vec2(cell) + 0.5)*B;                             // a block has snow on it or it does not
    float white = (side ? settled(1.0, mid)*lip : settled(t.y, mid))*(roof ? 0.0 : g_out), wet = v.wx[1].z*(1.0 - white)*max(t.y, 0.0)*g_out;
    c = mix(c, SNOW*(0.95 + 0.05*fine), white);
    c *= 1.0 - 0.38*wet;
    c *= daylight(n, t, v.env.y - 26.0*v.env.w)*1.05;
    if (wet > 0.0) {
        float pool = smoothstep(0.50, 0.52, vnoise(mid/11.0, 71)*0.62 + vnoise(mid/3.1, 72)*0.38 - 0.20*(1.0 - wet))*wet;
        vec3 R = reflect(V, normalize(n + dropsOn(txz, px)*pool));
        R.y = v.surf.x < 0.0 ? abs(R.y) : R.y;
        float fr = 0.05 + 0.95*pow(1.0 - max(dot(-V, n), 0.0), 4.0);
        c = mix(c, air(R), clamp(pool*(0.22 + 0.60*fr) + 0.25*wet*fr*(1.0-pool), 0.0, 0.9));
        c += v.pal[4].rgb*pow(max(dot(R, v.sun.xyz), 0.0), 160.0)*pool*0.8*(1.0 - v.wx[2].w)*(1.0 - v.pal[0].w)*g_sun;
    }
    o = vec4(throughAir(finish(c, n, t, V) + g_shine, V, d, haze(d)), away(d));
}
