#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z; // columns of the turn and the scale, with the place in w
    vec4 tint;
    vec4 misc;    // x flash, y cut off above this height, z how well seen, w ghost
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 col;
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec4 oC; // w: material
layout(location = 3) out vec4 oM;
layout(location = 4) out float oY;
void main() {
    Inst i = inst[gl_InstanceIndex];
    vec3 q = pos, t = vec3(i.x.w, i.y.w, i.z.w);
    vec3 p = i.x.xyz * q.x + i.y.xyz * q.y + i.z.xyz * q.z + t;
    vec3 n = nrm.xyz;
    oN = i.x.xyz / dot(i.x.xyz, i.x.xyz) * n.x + i.y.xyz / dot(i.y.xyz, i.y.xyz) * n.y + i.z.xyz / dot(i.z.xyz, i.z.xyz) * n.z;
    oP = p;
    oC = vec4(col.a > .5 ? col.rgb : col.rgb * i.tint.rgb, nrm.w);
    if (i.tint.a > .5) oC.rgb = i.tint.rgb;
    oM = i.misc;
    oY = q.y;
    gl_Position = g.vp * vec4(p, 1);
}
