#version 450
#include "common.glsl"
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec4 inN;
layout(location = 2) in vec4 inC;
layout(location = 3) in vec2 inUV;
layout(location = 4) in uvec4 inM;
layout(location = 0) out vec3 vRel;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec4 vC;
layout(location = 3) out vec2 vUV;
layout(location = 4) flat out uvec4 vM;
layout(location = 5) out vec3 vW;
void main() {
    uint m = inM.x; vec4 p2 = U.mat[m * 4u + 2u];
    vec3 w = inPos; float t = U.cam.w;
    // cloth and plants (shading type 10) lean sideways together, so thin stalks keep their shape; everything else swells in and out
    if (p2.w > 0.0 && int(p2.x + 0.5) == 10) w.xz += vec2(sin(t * 1.7 + w.y * 1.6 + w.x * 0.6), 0.6 * cos(t * 1.3 + w.y * 1.3 + w.z * 0.6)) * p2.w * 0.05;
    else if (p2.w > 0.0) w += inN.xyz * p2.w * sin(t * 3.0 + w.y * 4.0 + w.x * 2.0 + w.z) * 0.08;
    vW = w; vRel = w - U.cam.xyz;
    gl_Position = U.vp * vec4(vRel, 1.0);
    vN = inN.xyz; vC = inC; vUV = inUV + p2.yz * t; vM = inM;
}
