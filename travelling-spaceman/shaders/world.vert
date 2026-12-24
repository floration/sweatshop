#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 nrm;
layout(location = 2) in vec2 dat;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 wn;
layout(location = 2) out vec3 lp;
layout(location = 3) out vec3 ln;
layout(location = 4) out vec2 dt;
layout(location = 5) flat out int id;
void main() {
    Inst i = inst[gl_InstanceIndex]; id = gl_InstanceIndex; vec4 p = vec4(pos, 1.0); wp = vec3(dot(i.w[0], p), dot(i.w[1], p), dot(i.w[2], p));
    // stretched parts need the normal divided by the squared column lengths
    vec3 cx = vec3(i.w[0].x, i.w[1].x, i.w[2].x), cy = vec3(i.w[0].y, i.w[1].y, i.w[2].y), cz = vec3(i.w[0].z, i.w[1].z, i.w[2].z); vec3 n = nrm / max(vec3(dot(cx, cx), dot(cy, cy), dot(cz, cz)), vec3(1e-9));
    wn = normalize(cx * n.x + cy * n.y + cz * n.z); lp = pos; ln = nrm; dt = dat; gl_Position = g.vp * vec4(wp, 1.0);
}
