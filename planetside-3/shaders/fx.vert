#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 uv; // z: shape
layout(location = 2) in vec4 col;
layout(location = 0) out vec3 oU;
layout(location = 1) out vec4 oC;
void main() {
    oU = uv, oC = col;
    gl_Position = g.vp * vec4(pos, 1);
    gl_Position.z *= 1.004; // a hair nearer, so marks on the ground do not flicker
}
