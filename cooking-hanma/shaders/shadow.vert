#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    gl_Position = v.shadow * vec4(pos, 1.0);
    // the room itself (walls, floor, ceiling, window, lamps, guides) never casts: the key light is "inside"
    if (m == 1 || m == 5 || m == 6 || m == 12 || m == 14 || m == 15 || m == 22) gl_Position = vec4(0, 0, -2, 1);
}
