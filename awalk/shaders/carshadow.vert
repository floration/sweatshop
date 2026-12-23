#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 ip;
layout(push_constant) uniform P { vec4 r0, r1, r2; vec4 paint, paint2, p0, p1; } pc;
layout(location = 0) out vec2 uv; layout(location = 1) flat out int mat;
void main() { vec4 q = vec4(crumple(ip, pc.p0.z), 1.0); uv = vec2(0.0); mat = 0; gl_Position = u.sh[int(pc.p1.w)] * vec4(dot(pc.r0, q), dot(pc.r1, q), dot(pc.r2, q), 1.0); }
