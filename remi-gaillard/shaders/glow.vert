#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// a neon letter: one square that faces you and holds the letter with its glow, or the light it throws on the ground (+ 8)
layout(location = 0) in vec3 inPos;   // the middle of the letter; for the ground the corner itself
layout(location = 1) in vec3 inUv;    // which corner; for the ground the middle of the letter
layout(location = 2) in vec4 inCol;   // rgb, a = which letter
layout(location = 0) flat out vec3 vCol;
layout(location = 1) flat out vec3 vMid;
layout(location = 2) flat out int vWhat;
layout(location = 3) out vec3 vWorld;
layout(location = 4) out vec2 vAlong;

void main() {
    vWhat = int(inCol.a * 255.0 + 0.5); vCol = inCol.rgb; vAlong = inUv.xy;
    if (vWhat == 100) { vMid = inUv; vWorld = inPos; gl_Position = U.vp * vec4(vWorld, 1.0); return; }      // a drop of rain
    if (vWhat >= 8) { vMid = inUv; vWorld = inPos; }
    else { vMid = inPos; vec3 f = normalize(U.cam.xyz - inPos), r = normalize(cross(vec3(0.0, 1.0, 0.0), f)), u = cross(f, r); vWorld = inPos + (r * inUv.x + u * inUv.y) * 0.95 + f * 0.26; }      // a little in front, so that the ground does not cut into it
    gl_Position = U.vp * vec4(vWorld, 1.0);
}
