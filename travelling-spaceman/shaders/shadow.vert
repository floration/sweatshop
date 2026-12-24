#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
void main() { Inst i = inst[gl_InstanceIndex]; vec4 p = vec4(pos, 1.0); gl_Position = g.sh * vec4(dot(i.w[0], p), dot(i.w[1], p), dot(i.w[2], p), 1.0); }
