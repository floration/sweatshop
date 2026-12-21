#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 ip; layout(location = 1) in vec4 in_; layout(location = 2) in vec4 ic; layout(location = 3) in vec2 iuv;
layout(location = 4) in vec4 ipos; layout(location = 5) in vec4 iscl; layout(location = 6) in vec4 itint;
layout(push_constant) uniform P { vec4 r0, r1, r2; vec4 paint, paint2, p0, p1; } pc;
layout(location = 0) out vec2 uv; layout(location = 1) flat out int mat;
void main() {
    float s = sin(ipos.w), c = cos(ipos.w); vec3 p = ip * vec3(iscl.x, iscl.y, iscl.x); p = vec3(p.x * c - p.z * s, p.y, p.x * s + p.z * c);
    uv = iuv; mat = int(ic.a * 255.0 + 0.5); gl_Position = u.sh[int(pc.p1.w)] * vec4(p + ipos.xyz - u.cam.xyz, 1.0);
}
