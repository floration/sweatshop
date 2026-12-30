#version 450
#extension GL_GOOGLE_include_directive : require
#define VERT
#include "common.glsl"
// Where a vertex is now has been worked out already (src/flesh.h); the resting place is still needed to paint the coat.
layout(location = 0) in vec3 pos; layout(location = 1) in vec3 nrm; layout(location = 2) in uvec4 kind;
layout(location = 0) out vec3 P; layout(location = 1) out vec3 N; layout(location = 2) out vec3 R; layout(location = 3) flat out uint K; layout(location = 4) out vec3 RN;
void main() {
    P = bone[SKIN + gl_VertexIndex * 2].xyz; N = bone[SKIN + gl_VertexIndex * 2 + 1].xyz; R = pos - vec3(0, bone[COAT + 7].w, 0); /* painted heights count from the sole, not from the pads under it */ RN = nrm; K = kind.x; gl_Position = (p.x < .5 ? V.vp : p.x < 1.5 ? V.svNear : p.x < 2.5 ? V.svFar : V.topM) * vec4(P, 1);
}
