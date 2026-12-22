#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec3 n; layout(location = 2) in vec4 c; layout(location = 3) in uint m;
void main() { float k = cos(pos.w), s = sin(pos.w); vec3 v = vec3(p.x * k + p.z * s, p.y, -p.x * s + p.z * k) + pos.xyz; gl_Position = (m & 255u) == M_ROOM ? vec4(0, 0, -1, 1) : lvp * vec4(v, 1); }   // walls and floor only receive shadows
