#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec3 iU;
layout(location = 3) in vec2 H;
layout(location = 4) in vec2 F;
layout(location = 0) out vec4 o;
void main() {
    float deep = g.geo.w - H.x;
    if (deep < -.05) discard;
    vec3 up = normalize(iU), v = normalize(g.cam.xyz - P);
    float T = g.cam.w;
    vec3 r;
    float al;
    if (g.wat.w > .5) { // lava: dark plates drifting on light
        vec3 q = P * .35 + vec3(sin(T * .05), T * .03, cos(T * .04)) * .8;
        float a = fbm(q), b = fbm(q * 2.3 + a * 2.), crack = 1. - smoothstep(.0, .10, abs(b - .5)), glow = smoothstep(.35, .75, a) * .5 + crack;
        r = mix(vec3(.05, .025, .02), g.wat.rgb * 1.6 + vec3(.25, .08, .0) * crack, clamp(glow, 0., 1.));
        r += g.wat.rgb * smoothstep(.7, .0, deep) * .8;
        al = 1.;
    } else {
        vec3 w1 = P * 1.1 + vec3(T * .5, T * .3, -T * .4), w2 = P * 2.7 - vec3(T * .4, -T * .5, T * .3);
        const float e = .15;
        float h0 = noise(w1) + noise(w2) * .5;
        vec3 gr = vec3(noise(w1 + vec3(e, 0, 0)) + noise(w2 + vec3(e, 0, 0)) * .5, noise(w1 + vec3(0, e, 0)) + noise(w2 + vec3(0, e, 0)) * .5, noise(w1 + vec3(0, 0, e)) + noise(w2 + vec3(0, 0, e)) * .5) - h0;
        vec3 n = normalize(up - gr * .55);
        float sk, fr = .03 + .97 * pow(1. - max(dot(n, v), 0.), 5.), day = dayAt(P, up);
        vec3 l = lightAt(P, n, up, 1., sk), rf = reflect(-v, n);
        if (dot(rf, up) < 0.) rf -= up * dot(rf, up) * 1.8;
        vec3 sky = airGlow(rf, up, day) * 1.1 + min(texture(skyMap, skyUv(rf)).rgb, vec3(1.5)) * .6;
        r = g.wat.rgb * l * .8;
        r = mix(r, sky, fr) + g.sunCol.rgb * pow(max(dot(rf, g.sun.xyz), 0.), 260.) * 5. * sk;
        float foam = smoothstep(.42, .0, deep + (noise(P * 1.7 + T * .25) - .5) * .5);
        r = mix(r, vec3(.9) * l, foam * .55);
        al = clamp(smoothstep(-.02, 1.3, deep) * .75 + .22 + fr * .5 + foam * .3, 0., .97);
        al *= smoothstep(-.04, .16, deep + (noise(P * 2.3) - .5) * .12); // runs out on the shore instead of ending at the edge of a triangle
    }
    r = haze(r, P, up);
    o = vec4(veil(r, F.x, F.y) * al, al);
}
