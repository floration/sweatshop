#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec2 uv; layout(location=1) flat out int shape; layout(location=2) out vec4 c; layout(location=3) out float dist;
void main() {
    vec3 rel = pos - v.cam.xyz; uv = nrm.xy; shape = int(nrm.z*127.0 + 0.5); c = col; dist = length(rel);
    gl_Position = v.vp * vec4(rel, 1.0);
}
