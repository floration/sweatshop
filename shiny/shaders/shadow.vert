#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in vec4 aC; layout(location = 3) in vec4 aM; layout(location = 4) in vec2 aUV;
void main() { gl_Position = u.shadow * vec4(aP, 1); }
