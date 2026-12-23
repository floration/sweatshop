#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 nrm;
layout(location = 2) in vec3 uvt;
layout(location = 3) in vec4 col;
layout(location = 4) in float kind;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 wn;
layout(location = 2) out vec3 lp;
layout(location = 3) out vec3 ln;
layout(location = 4) out vec3 uv;
layout(location = 5) out vec4 c;
layout(location = 6) flat out int id;
layout(location = 7) flat out int kd;
vec3 rot(vec4 r[3], vec3 v) { return vec3(dot(r[0].xyz, v), dot(r[1].xyz, v), dot(r[2].xyz, v)); }
void main() {
    Inst i = inst[gl_InstanceIndex]; id = gl_InstanceIndex; kd = int(kind + 0.5);
    wp = rot(i.w, pos) + vec3(i.w[0].w, i.w[1].w, i.w[2].w); lp = rot(i.l, pos) + vec3(i.l[0].w, i.l[1].w, i.l[2].w);
    // squashed parts need the normal divided by the squared column lengths
    vec3 s = vec3(dot(vec3(i.l[0].x, i.l[1].x, i.l[2].x), vec3(i.l[0].x, i.l[1].x, i.l[2].x)), dot(vec3(i.l[0].y, i.l[1].y, i.l[2].y), vec3(i.l[0].y, i.l[1].y, i.l[2].y)), dot(vec3(i.l[0].z, i.l[1].z, i.l[2].z), vec3(i.l[0].z, i.l[1].z, i.l[2].z)));
    ln = normalize(rot(i.l, nrm / s) * s.x); wn = normalize(rot(i.w, nrm / s) * s.x / max(abs(i.w[1].y), 1e-12));
    uv = uvt; c = col; gl_Position = pc.vp * vec4(wp, 1.0);
}
