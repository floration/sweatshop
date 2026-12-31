#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z; // columns of the turn and the scale, with the place in w
    uint tint, misc, a, b; // misc: flash, cloaked
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 col;
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec4 oC; // w: material
layout(location = 3) out vec3 oM;
layout(location = 4) out vec3 oL;
void main() {
    Inst i = inst[gl_InstanceIndex];
    vec3 p = i.x.xyz * pos.x + i.y.xyz * pos.y + i.z.xyz * pos.z + vec3(i.x.w, i.y.w, i.z.w);
    vec3 n = nrm.xyz;
    oN = i.x.xyz / dot(i.x.xyz, i.x.xyz) * n.x + i.y.xyz / dot(i.y.xyz, i.y.xyz) * n.y + i.z.xyz / dot(i.z.xyz, i.z.xyz) * n.z;
    oP = p;
    oL = pos;
    oC = vec4(col.a > .5 ? col.rgb : col.rgb * unpackUnorm4x8(i.tint).rgb, nrm.w);
    oM = vec3(unpackUnorm2x16(i.misc), abs(col.a - .5) < .35 ? 1. : 0.);
    gl_Position = g.vp * vec4(p, 1);
}
