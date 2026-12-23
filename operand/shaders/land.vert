#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 up;  // w: how fertile
layout(location = 3) in float h;
layout(location = 4) in vec4 fog; // x seen now, y ever seen
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec3 oU;
layout(location = 3) out vec2 oH;
layout(location = 4) out vec2 oF;
layout(push_constant) uniform Push { float water; } pc;
void main() {
    vec3 u = normalize(up.xyz), p = pos;
    if (pc.water > .5) p += u * (g.geo.w - h);
    oP = p, oN = nrm.xyz, oU = u;
    oH = vec2(h, up.w * 2.);
    oF = fog.xy;
    gl_Position = g.vp * vec4(p, 1);
}
