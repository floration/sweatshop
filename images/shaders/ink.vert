#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec4 p;
layout(location = 0) out float ink;
void main() { ink = p.w; gl_Position = vec4(p.xy / g.misc.zw * 2.0 - 1.0, p.z, 1); }
