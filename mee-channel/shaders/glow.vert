#version 460
// H: wood on the ground that still has to be worked up, lit so it can be seen from anywhere. A skin just outside the bark.
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec4 n; layout(location = 2) in vec2 t; layout(location = 3) in vec4 c;
layout(location = 0) out vec3 wp; layout(location = 1) out vec3 N;
void main() { Inst q = I[gl_InstanceIndex]; N = instNrm(q, n.xyz); wp = instPos(q, p); wp += N * (0.008 + 0.0008 * length(S.cam.xyz - wp)); gl_Position = S.vp * vec4(wp, 1); }
