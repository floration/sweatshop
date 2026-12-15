#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col; layout(location=3) in vec4 loc; layout(location=4) in vec4 hx;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    gl_Position = v.shadow * vec4(pos, 1.0);
    if (m == 11 || m == 12 || m == 15 || m == 9 || m == 1 || m == 14) gl_Position = vec4(0, 0, -2, 1);   // flames, smoke, the ghost, glass and the ground cast nothing
}
