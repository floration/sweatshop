#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 U;
layout(location = 1) in vec4 C; // already times alpha; a 0 only adds light
layout(location = 2) in vec3 L;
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
    else if (s == 6) { // the field in a doorway: a fine net with waves running through it, brighter at its edge
        vec2 q = U.xy * vec2(14., 9.);
        q.x += mod(floor(q.y), 2.) * .5;
        vec2 e = abs(fract(q) - .5);
        float net = smoothstep(.36, .5, max(e.x * .9 + e.y * .5, e.y)), wave = .5 + .5 * sin(U.y * 9. - g.cam.w * 2.6 + 2. * noise(vec3(U.xy * 2., g.cam.w * .4)));
        k = .16 + .55 * net * (.4 + .6 * wave) + .9 * smoothstep(.90, 1., max(abs(U.x), abs(U.y)));
    } else if (s == 9) k = smoothstep(1., .6, r) * .8; // a flake
    if (k <= .002) discard;
    o = C * k;
    if (C.a > 0. && s != 4 && s != 6) o.rgb *= min(clamp(dot(g.pal[9].rgb, vec3(.9)) + dot(g.sunCol.rgb, vec3(.13)) + g.wx[2].z * .5, .05, 1.) + L, vec3(1.6)); // smoke is no brighter than the day and the lamps near it
}
