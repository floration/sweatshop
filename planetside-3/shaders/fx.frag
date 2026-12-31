#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 U;
layout(location = 1) in vec4 C; // already times alpha; a 0 only adds light
layout(location = 0) out vec4 o;
void main() {
    float r = length(U.xy), k = 1.;
    int s = int(U.z + .5);
    if (s == 0) k = smoothstep(1., .0, r) * smoothstep(1., .3, r);         // glow
    else if (s == 1) k = smoothstep(1., .93, r) * smoothstep(.72, .86, r); // ring
    else if (s == 3) {                                                    // smoke
        float n = noise(vec3(U.xy * 2.6, C.r * 31. + C.a * 7.)) * .6 + noise(vec3(U.xy * 6., C.r * 17.)) * .4;
        k = smoothstep(1., .35, r + (n - .5) * .9);
    } else if (s == 4) k = smoothstep(1., .0, abs(U.x)) * smoothstep(1., .5, abs(U.y)); // streak
    else if (s == 5) { // burnt ground: dark in the middle, ragged and streaked outward
        float n = noise(vec3(U.xy * 3.1, 4.)) * .6 + noise(vec3(U.xy * 9., 9.)) * .4;
        float ray = noise(vec3(normalize(U.xy + 1e-4) * 5., 2.));
        k = smoothstep(1., .2, r + (n - .5) * .5 + (ray - .5) * .45 * r) * smoothstep(1., .85, r);
    }
    if (k <= .002) discard;
    o = C * k;
}
