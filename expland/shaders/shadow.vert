#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "xform.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    gl_Position = v.shadow * vec4(xformPos(pos), 1.0);
    if (m == 10 || m == 16) gl_Position = vec4(0, 0, -2, 1);   // lights and road paint don't cast shadows
}
