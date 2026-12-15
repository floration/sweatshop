#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col; layout(location=3) in vec4 loc; layout(location=4) in vec4 hx;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) out vec3 c; layout(location=4) flat out int mat; layout(location=5) out vec4 sp;
layout(location=6) out vec4 lc; layout(location=7) flat out vec4 hh; layout(location=8) flat out float ab;
void main() {
    vec3 p = pos; int m = int(col.a * 255.0 + 0.5);
    rel = p - v.cam.xyz; n = nrm.xyz; wp = p; c = col.rgb; mat = m; lc = loc; hh = hx;
    float s = round(nrm.w * 127.0); ab = (s < 0.0 ? s + 256.0 : s) / 255.0;   // the 4th byte is stored unsigned; read back through SNORM
    sp = v.shadow * vec4(p + nrm.xyz * 0.03, 1.0);
    gl_Position = v.vp * vec4(rel, 1.0);
}
