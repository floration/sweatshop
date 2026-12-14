#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) out vec3 c; layout(location=4) flat out int mat; layout(location=5) out vec4 sp;
void main() {
    vec3 p = pos; int m = int(col.a * 255.0 + 0.5); vec3 nn = nrm.xyz;
    float t = v.cam.w;
    if (m == 11) {   // simmering liquid: a slow wobble
        p.y += (sin(p.x * 60.0 + t * 2.3) * sin(p.z * 55.0 - t * 1.7)) * 0.0015;
    }
    if (m == 22) {   // the walls breathe once things go wrong
        float b = sin(t * 0.9 + p.y * 2.0) * 0.5 + 0.5; p += nn * b * 0.02 * v.misc.y;
    }
    rel = p - v.cam.xyz; n = nn; wp = p; c = col.rgb; mat = m;
    sp = v.shadow * vec4(p + nn * 0.004, 1.0);
    gl_Position = v.vp * vec4(rel, 1.0);
}
