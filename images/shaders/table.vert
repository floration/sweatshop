#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) out vec2 uv;
void main() { const vec2 Q[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1)); vec2 q = Q[gl_VertexIndex]; uv = q * 0.5 * vec2(g.misc.z / g.misc.w, 1.0); gl_Position = vec4(q, 0, 1); }
