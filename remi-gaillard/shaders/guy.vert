#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUv;    // x: which bone it hangs on. yz: a place on the page
layout(location = 2) in vec4 inCol;   // rgb, a = what it is made of
layout(location = 3) in vec4 inNrm;   // w: how open it lies
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec2 vUv;
layout(location = 2) out vec3 vNrm;
layout(location = 3) flat out int vPart;
layout(location = 4) out vec3 vWorld;
layout(location = 5) out vec3 vOwn;
layout(location = 6) out float vOpen;
layout(location = 7) flat out int vBone;

void main() {
    int b = int(inUv.x + 0.5); vec4 X = U.bone[b * 3], Y = U.bone[b * 3 + 1], Z = U.bone[b * 3 + 2], p = vec4(inPos, 1.0);
    vCol = inCol.rgb; vUv = inUv.yz; vPart = int(inCol.a * 255.0 + 0.5); vOwn = inPos; vNrm = inNrm.xyz; vOpen = inNrm.w; vBone = b; vWorld = vec3(dot(X, p), dot(Y, p), dot(Z, p)); gl_Position = U.vp * vec4(vWorld, 1.0);
}
