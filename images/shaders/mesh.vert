#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 p;
layout(location = 1) in vec3 n;
layout(location = 2) in vec2 c;
layout(location = 0) out vec3 vP;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec3 vW;
layout(location = 3) out vec2 vC;
// i.x: 1 = the fat pen line around it, i.y: which head, i.z: 1 = the face at the back
void main() {
    vec3 q = p, m = n; if (pc.i.z == 1) { q.xz = -q.xz; m.xz = -m.xz; }
    mat4 h = g.head[pc.i.y]; vec4 w = h * vec4(q, 1); vP = p; vN = normalize(mat3(h) * m); vW = w.xyz; vC = c;
    gl_Position = g.vp * w;
    if (pc.i.x == 1) {
        vec2 s = vec2(dot(vN, g.right.xyz), -dot(vN, g.up.xyz)); float l = length(s);
        float px = pc.f.x * (0.65 + 0.7 * vnoise(p * 5.0));
        gl_Position.xy += s / max(l, 1e-4) * px * 2.0 / g.misc.zw * gl_Position.w;
    }
}
