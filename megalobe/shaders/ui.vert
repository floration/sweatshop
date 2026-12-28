#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 aP;
layout(location = 1) in vec4 aC;
layout(location = 0) out vec4 vC;
void main() { vC = aC; gl_Position = vec4(aP / pc.m.xy * 2 - 1, 0, 1); }
