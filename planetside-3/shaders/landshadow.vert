#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(push_constant) uniform Push { float which; } pc;
void main() { gl_Position = g.sh[int(pc.which)] * vec4(pos - vec3(0, .35, 0), 1); }
