#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "crowd.glsl"
layout(set = 0, binding = 5) readonly buffer Shows { Shown shown[]; };
layout(set = 0, binding = 6) readonly buffer Ids { uint ids[]; };
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 col;
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec4 oC; // w: material
layout(location = 3) out vec3 oM;
layout(location = 4) out vec3 oL;
void main() {
    Shown w = shown[ids[gl_InstanceIndex]];
    float c = w.p.w, s = w.s;
    oP = w.p.xyz + vec3(c * pos.x + s * pos.z, pos.y, c * pos.z - s * pos.x);
    oN = vec3(c * nrm.x + s * nrm.z, nrm.y, c * nrm.z - s * nrm.x);
    oL = pos;
    oC = vec4(col.a > .5 ? col.rgb : col.rgb * unpackUnorm4x8(w.tint).rgb, nrm.w);
    oM = vec3(unpackUnorm2x16(w.misc), 0.);
    gl_Position = g.vp * vec4(oP, 1);
}
