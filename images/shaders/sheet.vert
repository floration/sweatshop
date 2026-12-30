#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) out vec2 uv;
layout(location = 1) out vec3 vW;
// i.x: which sheet, or -1 for the whole screen
void main() {
    const vec2 Q[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1)); vec2 q = Q[gl_VertexIndex];
    if (pc.i.x < 0) { uv = (q * 0.5 + 0.5) * g.misc.zw; vW = vec3(0); gl_Position = vec4(q, 0, 1); return; }
    int s = pc.i.x; uv = q * vec2(g.shU[s].w, g.shV[s].w); vW = g.shC[s].xyz + g.shU[s].xyz * uv.x + g.shV[s].xyz * uv.y; gl_Position = g.vp * vec4(vW, 1);
}
