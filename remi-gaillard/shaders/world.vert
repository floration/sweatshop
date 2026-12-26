#version 450
#include "common.glsl"
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUv;
layout(location = 2) in vec4 inCol;   // rgb, a = material byte
layout(location = 3) in vec4 inNrm;
layout(location = 0) out vec3 vCol;
layout(location = 1) out vec3 vUv;
layout(location = 2) out float vFog;
layout(location = 3) flat out int vMat;
layout(location = 4) out vec3 vWorld;
layout(location = 5) out float vSun;  // how much of the light is the sun's: that part goes away in a shadow

void main() {
    vec4 c = U.vp * vec4(inPos, 1.0);
    if (U.misc.w > 0.5 && c.w > 0.05) {   // snap to the pixel grid
        vec2 g = U.misc.yz * 0.5;
        vec2 n = c.xy / c.w; n = floor(n * g + 0.5) / g; c.xy = n * c.w;
    }
    gl_Position = c;
    int m = int(inCol.a * 255.0 + 0.5);
    vec3 n = inNrm.xyz; float nl = length(n); n = nl > 0.01 ? n / nl : vec3(0, 1, 0);
    vSun = 0.0; vCol = inCol.rgb;
    if (m < 128) {
        vec3 sky = mix(vec3(0.80, 0.76, 0.70), vec3(0.96, 1.0, 1.08), n.y * 0.5 + 0.5) * U.sun.w;
        vec3 sun = U.sunCol.rgb * max(dot(n, U.sun.xyz), 0.0);
        vCol = inCol.rgb * (sky + sun);
        vSun = dot(sun, vec3(1.0)) / max(dot(sky + sun, vec3(1.0)), 0.001);
    }
    vUv = inUv;
    vFog = clamp((length(inPos - U.cam.xyz) - U.fogCol.w) / max(U.misc.x - U.fogCol.w, 1.0), 0.0, 1.0);
    vMat = m;
    vWorld = inPos;
}
