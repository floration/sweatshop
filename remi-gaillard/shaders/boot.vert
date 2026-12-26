#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "bend.glsl"
layout(push_constant) uniform PC { vec4 X, Y, Z, k; } pc;      // the boot's own axes in the world, w: where it is. k.x: how far the toes are bent up
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUv;
layout(location = 2) in vec4 inCol;   // rgb, a = which part
layout(location = 3) in vec4 inNrm;
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec3 vUv;
layout(location = 2) out vec3 vNrm;
layout(location = 3) flat out int vPart;
layout(location = 4) out vec3 vWorld;
layout(location = 5) out vec3 vOwn;

void main() {
    vCol = inCol.rgb; vUv = inUv; vPart = int(inCol.a * 255.0 + 0.5); vOwn = inPos; vNrm = inNrm.xyz;
    vec3 p = bendPos(inPos, pc.k.x); vWorld = pc.X.xyz * p.x + pc.Y.xyz * p.y + pc.Z.xyz * p.z +vec3(pc.X.w, pc.Y.w, pc.Z.w); gl_Position = U.vp * vec4(vWorld, 1.0);
}
