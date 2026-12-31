#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z;
    uint tint, misc, a, b;
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(push_constant) uniform Push { float which; } pc;
void main() {
    Inst i = inst[gl_InstanceIndex];
    gl_Position = g.sh[int(pc.which)] * vec4(i.x.xyz * pos.x + i.y.xyz * pos.y + i.z.xyz * pos.z + vec3(i.x.w, i.y.w, i.z.w), 1);
}
