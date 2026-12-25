#version 450
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNrm;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec4 aTint;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 p; } pc;   // cam.w: grid size, p: mode, grid on faces, lit, alpha
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec3 vNrm;
layout(location = 2) out vec2 vUv;
layout(location = 3) out vec4 vTint;
void main() { vPos = aPos; vNrm = aNrm; vUv = aUv; vTint = aTint; gl_Position = pc.m * vec4(aPos, 1.0); }
