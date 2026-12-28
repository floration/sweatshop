#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform PC { vec4 k; } pc;      // x: 1 = drawing the shadow map, 2 = only the distances, for ao.frag
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUv;
layout(location = 2) in vec4 inCol;   // rgb, a = material byte
layout(location = 3) in vec4 inNrm;
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec3 vUv;
layout(location = 2) out vec3 vNrm;
layout(location = 3) flat out int vMat;
layout(location = 4) out vec3 vWorld;

void main() {
    int m = int(inCol.a * 255.0 + 0.5); vCol = inCol.rgb; vUv = inUv; vNrm = inNrm.xyz; vMat = m; vWorld = inPos;
    if (pc.k.x > 0.5) { gl_Position = (m == 5 || m == 8 || m == 15 || m == 17 || m == 23 || m == 26 || m >= 128 || (m == 9 && pc.k.x > 1.5)) ? vec4(0.0, 0.0, -1.0, 1.0) : (pc.k.x > 1.5 ? U.vp : U.svp) * vec4(inPos, 1.0); return; }      // nets, wire and the dark inside of a tree throw no shadow
    if ((m == 8 || m == 17 || m == 26) && inUv.z > 0.0) for (int i = 0; i < 4; i++) { vec3 d = inPos - U.knock[i].xyz; vWorld += inNrm.xyz * (U.knock[i].w * inUv.z * exp(-dot(d, d) * 0.9)); }      // the fence shakes
    gl_Position = U.vp * vec4(vWorld, 1.0);
}
