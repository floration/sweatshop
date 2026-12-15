#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    gl_Position = v.shadow * vec4(pos, 1.0);
    if (m == 2 || m == 5 || m == 19 || m == 15 || m == 1 || m == 3 || m == 4 || m == 20) gl_Position = vec4(0, 0, -2, 1);   // ground, water, glow and smoke cast nothing
}
