#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "crowd.glsl"
layout(set = 0, binding = 5) readonly buffer Shows { Shown shown[]; };
layout(set = 0, binding = 6) readonly buffer Ids { uint ids[]; };
layout(location = 0) in vec3 pos;
void main() {
    Shown w = shown[ids[gl_InstanceIndex]];
    float c = w.p.w, s = w.s;
    gl_Position = g.sh[1] * vec4(w.p.xyz + vec3(c * pos.x + s * pos.z, pos.y, c * pos.z - s * pos.x), 1);
}
