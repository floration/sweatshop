#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inCol;      // rgb, a = material
layout(location = 3) in vec4 inNrm;
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec2 vUv;
layout(location = 2) out vec3 vNrm;
layout(location = 3) out vec3 vWorld;
layout(location = 4) flat out int vMat;
void main() {
    vCol = inCol.rgb; vUv = inUv; vNrm = inNrm.xyz; vWorld = inPos; vMat = int(inCol.a * 255.0 + 0.5);
    gl_Position = U.vp * vec4(inPos, 1.0);
}
