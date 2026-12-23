#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "inst.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
void main() { Inst k = I[gl_InstanceIndex]; gl_Position = v.sh*vec4(place(k, pos, scaleOf(k)), 1); }
