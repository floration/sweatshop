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
layout(location = 4) out vec3 vRel;
void main() {
    vPos = aPos; vRel = aPos - pc.cam.xyz; vNrm = aNrm; vUv = aUv; vTint = aTint; gl_Position = pc.m * vec4(aPos, 1.0);
    if (pc.p.x > 1.5 || (pc.p.x > 0.5 && pc.p.z < 0.5)) gl_Position.z *= 1.0004;   // grids lie on top of brushes at the same height instead of fighting them
}
