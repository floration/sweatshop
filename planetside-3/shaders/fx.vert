#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 uv; // z: shape
layout(location = 2) in vec4 col;
layout(location = 0) out vec3 oU;
layout(location = 1) out vec4 oC;
layout(location = 2) out vec3 oL; // what lamps throw on smoke
void main() {
    oU = uv, oC = col, oL = vec3(0);
    if (col.a > 0.) {
        for (int i = 0; i < NL; i++) {
            if (g.lp[i].w <= 0.) break;
            float k = clamp(1. - length(g.lp[i].xyz - pos) / g.lp[i].w, 0., 1.);
            oL += g.lc[i].rgb * (k * k * .55);
        }
        oL = min(oL + g.tc.rgb * (torchOn(pos) * .35), vec3(2.));
    }
    gl_Position = g.vp * vec4(pos, 1);
    gl_Position.z *= 1.004; // a hair nearer, so marks on the ground do not flicker
}
