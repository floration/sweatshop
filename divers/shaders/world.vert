#version 450
#include "common.glsl"
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec4 inCol;   // rgb, a = material byte
layout(location = 3) in vec4 inNrm;
layout(location = 0) out vec3 vCol;
layout(location = 1) noperspective out vec2 vUv;   // affine, like the PS1's texture mapper
layout(location = 2) out float vFog;
layout(location = 3) flat out int vMat;
layout(location = 4) out vec3 vWorld;

void main() {
    vec4 c = U.vp * vec4(inPos, 1.0);
    if (U.misc.w > 0.5 && c.w > 0.05) {   // snap to the pixel grid: the wobble
        vec2 g = U.misc.yz * 0.5;
        vec2 n = c.xy / c.w; n = floor(n * g + 0.5) / g; c.xy = n * c.w;
    }
    gl_Position = c;
    int m = int(inCol.a * 255.0 + 0.5);
    vec3 n = inNrm.xyz; float nl = length(n); n = nl > 0.01 ? n / nl : vec3(0, 1, 0);
    vec3 lit;
    if (m >= 128) lit = inCol.rgb;
    else {
        float d = max(dot(n, U.sun.xyz), 0.0);
        float back = max(dot(n, -U.sun.xyz), 0.0) * 0.15;
        lit = inCol.rgb * (vec3(U.sun.w) + U.sunCol.rgb * d + back * U.skyTop.rgb);
    }
    if (m == 17) lit = mix(lit, inCol.rgb, U.cloud.w);
    if (m == 18) lit = mix(vec3(0.16, 0.20, 0.27) * (U.sun.w + 0.5), inCol.rgb, U.cloud.w);
    vCol = lit;
    vUv = inUv;
    float dist = length(inPos - U.cam.xyz);
    vFog = clamp((dist - U.fogCol.w) / max(U.misc.x - U.fogCol.w, 1.0), 0.0, 1.0);
    vFog = 1.0 - (1.0 - vFog) * (1.0 - mistTo(inPos));
    if (m == 17 || m == 18) vFog *= 1.0 - 0.55 * U.cloud.w;      // lights carry far at night
    vMat = m;
    vWorld = inPos;
}
