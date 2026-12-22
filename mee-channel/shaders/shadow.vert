#version 460
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec4 n; layout(location = 2) in vec2 t; layout(location = 3) in vec4 c;
layout(location = 0) out vec2 uv;
void main() { Inst q = I[gl_InstanceIndex]; vec3 wp = instPos(q, p); if (q.a.w > 0) wp = sway(q, wp, p.y); uv = t; gl_Position = S.sh[int(pc.a.x)] * vec4(wp, 1); }
