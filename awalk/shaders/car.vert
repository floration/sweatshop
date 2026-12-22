#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 ip; layout(location = 1) in vec4 in_; layout(location = 2) in vec4 if0; layout(location = 3) in vec4 if1;
layout(push_constant) uniform P { vec4 r0, r1, r2; vec4 paint, paint2, p0, p1; } pc;
layout(location = 0) out vec3 rel; layout(location = 1) out vec3 nrm; layout(location = 2) out vec3 lp; layout(location = 3) out vec4 f0; layout(location = 4) out vec4 f1; layout(location = 5) flat out int mat; layout(location = 6) out vec3 ln;
void main() {
    vec4 q = vec4(ip, 1.0); rel = vec3(dot(pc.r0, q), dot(pc.r1, q), dot(pc.r2, q));
    nrm = vec3(dot(pc.r0.xyz, in_.xyz), dot(pc.r1.xyz, in_.xyz), dot(pc.r2.xyz, in_.xyz)); lp = ip; ln = in_.xyz; f0 = if0; f1 = if1; mat = int(in_.w * 32767.0 + 0.5);
    gl_Position = u.vp * vec4(rel, 1.0);
}
