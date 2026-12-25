#version 450
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aCol;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 p; } pc;   // p.x: pulled toward the eye, p.w: opacity
layout(location = 0) out vec4 vCol;
void main() { vCol = vec4(aCol.rgb, aCol.a * pc.p.w); gl_Position = pc.m * vec4(aPos, 1.0); gl_Position.z *= 1.0 + pc.p.x; }
