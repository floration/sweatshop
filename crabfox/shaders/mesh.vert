#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) flat out vec4 c; layout(location=4) flat out int mat;
void main() {
    rel = pos - v.cam.xyz; n = nrm.xyz; wp = pos; c = col; mat = int(col.a*255.0 + 0.5);
    gl_Position = v.vp * vec4(rel, 1.0);
}
