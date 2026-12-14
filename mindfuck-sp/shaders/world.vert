#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 wp; layout(location=3) flat out vec4 c; layout(location=4) flat out int mat;
void main() {
    vec3 p = pos; int m = int(col.a*255.0 + 0.5); vec3 nn = nrm.xyz;
    if (m == 2) {   // the sea: slow heavy swell
        float t = v.cam.w;
        p.y += sin(p.x*0.11 + t*0.9)*0.22 + sin(p.z*0.083 - t*0.7)*0.25 + sin((p.x+p.z)*0.23 + t*1.7)*0.07;
        nn = normalize(vec3(-cos(p.x*0.11 + t*0.9)*0.024 - cos((p.x+p.z)*0.23 + t*1.7)*0.016, 1.0, cos(p.z*0.083 - t*0.7)*0.021 - cos((p.x+p.z)*0.23 + t*1.7)*0.016));
    }
    rel = p - v.cam.xyz; n = nn; wp = p; c = col; mat = m;
    gl_Position = v.vp * vec4(rel, 1.0);
}
