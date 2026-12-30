#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in float ink;
layout(location = 0) out vec4 o;
void main() { o = vec4(mix(g.bg.rgb, g.fg.rgb, ink), 1); }
