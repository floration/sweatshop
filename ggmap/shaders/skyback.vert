#version 450
// the sky behind everything: a cube endlessly far away
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 a; vec4 b; vec4 c; } pc;
layout(location = 0) out vec3 vDir;
layout(location = 1) out vec4 vTint;
const int IX[36] = int[36](0,1,3, 0,3,2, 4,5,7, 4,7,6, 0,1,5, 0,5,4, 2,3,7, 2,7,6, 0,2,6, 0,6,4, 1,3,7, 1,7,5);
void main() { int i = IX[gl_VertexIndex]; vDir = vec3((i & 1) * 2 - 1, (i >> 1 & 1) * 2 - 1, (i >> 2 & 1) * 2 - 1); vTint = vec4(0.0); gl_Position = pc.m * vec4(vDir, 0.0); }
