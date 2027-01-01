#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm; // w: how much this is a road
layout(location = 2) in vec4 col; // a: how much grows here
layout(location = 0) out vec3 oP;
layout(location = 1) out vec4 oN;
layout(location = 2) out vec4 oC;
void main() {
    oP = pos, oN = nrm, oC = col;
    gl_Position = g.vp * vec4(pos, 1);
}
