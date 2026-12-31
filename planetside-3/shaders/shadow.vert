#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z, tint, misc;
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(location = 0) out vec2 oY;
layout(push_constant) uniform Push { float which; } pc;
void main() {
    Inst i = inst[gl_InstanceIndex];
    gl_Position = g.sh[int(pc.which)] * vec4(i.x.xyz * pos.x + i.y.xyz * pos.y + i.z.xyz * pos.z + vec3(i.x.w, i.y.w, i.z.w), 1);
    oY = vec2(i.misc.y, .5); // a cloaked one throws no shadow
}
