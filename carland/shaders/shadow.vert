#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform PC { vec4 off; vec4 texo; } pc;
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    vec3 rel = pos + pc.off.xyz;
    gl_Position = v.shadow * vec4(rel, 1.0);
    if (m == 2 || m == 3 || m == 4 || m == 5 && nrm.y > 0.9) gl_Position = vec4(0.0, 0.0, -2.0, 1.0);   // water and road surfaces cast nothing
}
