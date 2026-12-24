#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "common.glsl"
#include "surface.glsl"
struct GroundV { float h, road; uint townWood, normal, color; };
layout(std430,set=0,binding=2) readonly buffer Land { GroundV G[]; };
layout(push_constant) uniform P { vec4 off; vec4 cut; vec4 water; } p;   // off: where the tile starts, its slot. cut: middle, half size, 0 none 1 square 2 round
layout(location=0) out vec3 rel;
layout(location=1) out vec2 txz;
layout(location=2) out vec3 nrm;
layout(location=3) out vec3 land;
layout(location=4) out vec3 tn;
layout(location=5) out vec4 own;    // a color of its own, and how much of it
layout(location=6) out float deep;  // for water: how far down the ground is
layout(location=7) out float wy;
const int GW = 257;
void main() {
    GroundV g = G[int(p.off.w)*GW*GW + gl_VertexIndex];
    txz = vec2(gl_VertexIndex%GW, gl_VertexIndex/GW)*2.0;
    vec2 q = unpackSnorm2x16(g.normal);
    tn = vec3(q.x, -v.env.w*sqrt(max(0.0, 1.0 - dot(q,q))), q.y);
    nrm = tn;
    own = unpackUnorm4x8(g.color);
    deep = p.water.x - g.h;
    land = vec3(g.road, unpackUnorm2x16(g.townWood));
    float h = g.h;
    if (p.water.w > 2.5 && p.water.w < 3.5) { // the roof of a cave
        tn.y = -tn.y;
        nrm = tn;
    } else if (p.water.w > 0.5) {
        h = p.water.x;
        nrm = vec3(0.0, -v.env.w, 0.0);
    }
    wy = h;
    rel = bend(vec3(txz.x + p.off.x, h, txz.y + p.off.z), nrm) - v.cam.xyz;
    gl_Position = shiver(v.vp*vec4(rel,1));
}
