#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "surface.glsl"
struct GroundV { float h, road; uint townWood, normal; };
layout(std430,set=0,binding=2) readonly buffer Land { GroundV G[]; };
layout(push_constant) uniform P { vec4 off; vec4 cut; } p;   // off: where the tile starts, its slot. cut: middle, half size, 0 none 1 square 2 round
layout(location=0) out vec3 rel;
layout(location=1) out vec2 txz;
layout(location=2) out vec3 nrm;
layout(location=3) out vec3 land;
layout(location=4) out vec3 tn;
const int GW = 257;
void main() {
    GroundV g = G[int(p.off.w)*GW*GW + gl_VertexIndex];
    txz = vec2(gl_VertexIndex%GW, gl_VertexIndex/GW)*2.0;
    vec2 q = unpackSnorm2x16(g.normal);
    tn = vec3(q.x, -v.env.w*sqrt(max(0.0, 1.0 - dot(q,q))), q.y);
    nrm = tn;
    land = vec3(g.road, unpackUnorm2x16(g.townWood));
    rel = bend(vec3(txz.x + p.off.x, g.h, txz.y + p.off.z), nrm) - v.cam.xyz;
    gl_Position = v.vp*vec4(rel,1);
}
