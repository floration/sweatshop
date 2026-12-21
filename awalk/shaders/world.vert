#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 ip; layout(location = 1) in vec4 in_; layout(location = 2) in vec4 ic; layout(location = 3) in vec2 iuv;
layout(location = 4) in vec4 ipos;   // instance: xyz, yaw
layout(location = 5) in vec4 iscl;   // scale xz, scale y, wind, seed
layout(location = 6) in vec4 itint;
layout(location = 0) out vec3 rel; layout(location = 1) out vec3 nrm; layout(location = 2) out vec4 col; layout(location = 3) out vec2 uv; layout(location = 4) flat out int mat; layout(location = 5) out vec3 wp; layout(location = 6) out float ao;
void main() {
    float s = sin(ipos.w), c = cos(ipos.w); vec3 p = ip * vec3(iscl.x, iscl.y, iscl.x);
    p = vec3(p.x * c - p.z * s, p.y, p.x * s + p.z * c); vec3 n = vec3(in_.x * c - in_.z * s, in_.y, in_.x * s + in_.z * c);
    float w = iscl.z * max(ip.y, 0.0) * 0.012; float ph = iscl.w * 40.0 + u.cam.w * 1.7;
    p.x += sin(ph) * w + sin(ph * 2.7 + ip.x) * w * 0.35; p.z += cos(ph * 0.8) * w * 0.6;
    wp = p + ipos.xyz; rel = wp - u.cam.xyz; nrm = n; col = vec4(ic.rgb * itint.rgb, 1.0); uv = iuv; mat = int(ic.a * 255.0 + 0.5); ao = in_.w;
    gl_Position = u.vp * vec4(rel, 1.0);
}
