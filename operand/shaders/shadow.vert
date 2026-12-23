#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z, tint, misc;
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(location = 0) out vec2 oY;
void main() {
    Inst i = inst[gl_InstanceIndex];
    gl_Position = g.sh * vec4(i.x.xyz * pos.x + i.y.xyz * pos.y + i.z.xyz * pos.z + vec3(i.x.w, i.y.w, i.z.w), 1);
    oY = vec2(pos.y, i.misc.y);
}
