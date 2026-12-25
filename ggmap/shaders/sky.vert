#version 450
// the sky, seen through a face of the map
layout(location = 0) in vec3 aPos;
layout(location = 3) in vec4 aTint;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 a; vec4 b; vec4 c; } pc;
layout(location = 0) out vec3 vDir;
layout(location = 1) out vec4 vTint;
invariant gl_Position;   // the layers meet at exactly the same depth
void main() { vDir = aPos - pc.cam.xyz; vTint = aTint; gl_Position = pc.m * vec4(aPos, 1.0); }
