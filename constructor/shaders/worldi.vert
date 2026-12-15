#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "boxi.glsl"
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) out vec3 c; layout(location=4) flat out int mat; layout(location=5) out vec4 sp;
layout(location=6) out vec4 lc; layout(location=7) flat out vec4 hh; layout(location=8) flat out float ab;
void main() {
    vec3 L, nl, h; int face; boxCorner(L, nl, face, h); mat3 R = boxRot();
    vec3 p = ic.xyz + R * L; n = R * nl;
    rel = p - v.cam.xyz; wp = p; c = icol.rgb; mat = int(icol.a * 255.0 + 0.5); lc = vec4(L, float(face)); hh = vec4(h, ic.w); ab = iab.x;
    sp = v.shadow * vec4(p + n * 0.03, 1.0);
    gl_Position = v.vp * vec4(rel, 1.0);
}
