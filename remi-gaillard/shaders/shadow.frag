#version 450
#extension GL_GOOGLE_include_directive : enable
#include "leaf.glsl"
layout(location = 1) in vec3 vUv;
layout(location = 3) flat in int vMat;
void main() { if (vMat == 9 && (vUv.z > 0.62 || leafCard(vUv.xy, vUv.z, 0.02) < 0.5)) discard; }
