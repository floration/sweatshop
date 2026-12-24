#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) out vec2 q; layout(location = 1) flat out int id;
void main() { id = gl_VertexIndex / 6; const vec2 cs[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1)); q = cs[gl_VertexIndex % 6]; vec4 r = uq[id].rect; gl_Position = vec4((r.xy + q * r.zw) / U.res.xy * 2.0 - 1.0, 0.0, 1.0); }
