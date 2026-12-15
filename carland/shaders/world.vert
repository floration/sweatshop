#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform PC { vec4 off; vec4 texo; } pc;   // off: chunk origin relative to the eye, texo: chunk origin for texturing
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) out vec3 c; layout(location=4) flat out int mat; layout(location=5) out vec4 sp;
void main() {
    int m = int(col.a * 255.0 + 0.5);
    rel = pos + pc.off.xyz; wp = pos + pc.texo.xyz; n = nrm.xyz; mat = m;
    c = pow(col.rgb, vec3(2.2));
    sp = v.shadow * vec4(rel + nrm.xyz * 0.06, 1.0);
    gl_Position = v.vp * vec4(rel, 1.0);
}
