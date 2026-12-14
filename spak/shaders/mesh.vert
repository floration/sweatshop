#version 450
#extension GL_GOOGLE_include_directive : enable
// One instance = one primitive part: a 3x4 transform, a material (base colour + metalness, roughness, pattern,
// emission, extra). pc.mode.x: 0 lit, 1 shadow map, 2 hologram ghost, 3 additive glow billboard.
#include "common.glsl"
layout(location = 0) in vec3 inP;
layout(location = 1) in vec3 inN;
layout(location = 2) in vec4 r0;
layout(location = 3) in vec4 r1;
layout(location = 4) in vec4 r2;
layout(location = 5) in vec4 col;
layout(location = 6) in vec4 prm;
layout(location = 0) out vec3 vW;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec4 vC;
layout(location = 3) out vec4 vP;
layout(location = 4) out vec3 vS;
layout(location = 5) out vec3 vLN;

void main() {
    vec3 c0 = vec3(r0.x, r1.x, r2.x), c1 = vec3(r0.y, r1.y, r2.y), c2 = vec3(r0.z, r1.z, r2.z);
    vec3 w;
    if (pc.mode.x > 2.5) {   // billboard: centre in the translation, size in the first column's length
        vec3 ctr = vec3(r0.w, r1.w, r2.w);
        float sz = length(c0);
        w = ctr + (g.camR.xyz * inP.x + g.camU.xyz * inP.z) * sz;
        vN = -g.camF.xyz;
        vS = inP * 2.0;
    } else {
        vec4 p = vec4(inP, 1.0);
        w = vec3(dot(r0, p), dot(r1, p), dot(r2, p));
        vN = c0 * (inN.x / max(dot(c0, c0), 1e-20)) + c1 * (inN.y / max(dot(c1, c1), 1e-20)) + c2 * (inN.z / max(dot(c2, c2), 1e-20));
        vS = inP * vec3(length(c0), length(c1), length(c2));
    }
    vW = w; vC = col; vP = prm; vLN = inN;
    if (pc.mode.x > 0.5 && pc.mode.x < 1.5) gl_Position = g.lvp * vec4(w, 1.0);
    else gl_Position = g.vp * vec4(w, 1.0);
}
