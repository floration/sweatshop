#version 450
#include "common.glsl"
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inCol;   // r + g * 256 = which view, b = which size
layout(location = 3) in vec4 inNrm;
layout(location = 0) out vec2 vUv;
layout(location = 1) out float vFog;
layout(location = 2) flat out uvec2 vId;

void main() {
    gl_Position = U.vp * vec4(inPos, 1.0);
    // a quarter of a pixel aside, so a texel's edge never falls right on a pixel's center
    gl_Position.xy += vec2(0.5, 0.5) / U.misc.yz * gl_Position.w;
    vUv = inUv;
    uvec4 c = uvec4(inCol * 255.0 + 0.5);
    vId = uvec2(c.r + c.g * 256u, c.b);
    vFog = clamp((length(inPos - U.cam.xyz) - U.fogCol.w) / max(U.misc.x - U.fogCol.w, 1.0), 0.0, 1.0);
    vFog = 1.0 - (1.0 - vFog) * (1.0 - mistTo(inPos));
}
