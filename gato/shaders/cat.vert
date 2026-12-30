#version 450
#extension GL_GOOGLE_include_directive : require
#define VERT
#include "common.glsl"
layout(location = 0) in vec3 pos; layout(location = 1) in vec3 nrm; layout(location = 2) in uvec4 kind; layout(location = 3) in uvec4 jt; layout(location = 4) in vec4 wt;
layout(location = 0) out vec3 P; layout(location = 1) out vec3 N; layout(location = 2) out vec3 R; layout(location = 3) flat out uint K; layout(location = 4) out vec3 RN;
void main() {
    vec3 r = pos; float puff = bone[COAT + 6].w; if (kind.x == 0u) { float t = smoothstep(-.17, -.25, pos.z) * step(.17, pos.y); r += nrm * puff * (t * .013 + (1. - t) * .004 * smoothstep(.17, .24, pos.y) * step(pos.z, .20)); }
    vec4 a = vec4(0), b = vec4(0), c = vec4(0); for (int i = 0; i < 4; i++) { uint j = jt[i] * 3u; a += bone[j] * wt[i]; b += bone[j + 1u] * wt[i]; c += bone[j + 2u] * wt[i]; }
    vec4 h = vec4(r, 1); P = vec3(dot(a, h), dot(b, h), dot(c, h)); N = vec3(dot(a.xyz, nrm), dot(b.xyz, nrm), dot(c.xyz, nrm)); R = pos; RN = nrm; K = kind.x; gl_Position = (p.x < .5 ? V.vp : p.x < 1.5 ? V.svNear : p.x < 2.5 ? V.svFar : V.topM) * vec4(P, 1);
}
