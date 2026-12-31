#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C; // a: how deep it is here
layout(location = 0) out vec4 o;
void main() {
    if (C.a < .004) discard;
    float t = g.cam.w;
    vec3 v = normalize(g.cam.xyz - P);
    float d = length(P - g.cam.xyz), k = 1. / (1. + d * .02);
    vec3 a = vec3(P.xz * .55, t * .5), b = vec3(P.xz * 1.7 + 9., t * .9);
    vec3 n = normalize(vec3((noise(a) - noise(a + vec3(.5, 0, 0))) * .30 * k + (noise(b) - noise(b + vec3(.4, 0, 0))) * .12 * k, 1., (noise(a) - noise(a + vec3(0, .5, 0))) * .30 * k + (noise(b) - noise(b + vec3(0, .4, 0))) * .12 * k));
    float sk = shadowAt(P, vec3(0, 1, 0)), fr = .03 + .97 * pow(1. - max(dot(n, v), 0.), 5.);
    vec3 rf = reflect(-v, n);
    rf.y = abs(rf.y);
    float deep = smoothstep(.0, .75, C.a);
    vec3 body = mix(vec3(.12, .26, .24), vec3(.015, .075, .10), deep) * (.55 + .55 * sk);
    vec3 c = mix(body, skyBase(rf), fr) + g.sunCol.rgb * pow(max(dot(n, normalize(v + g.sun.xyz)), 0.), 400.) * 6. * sk;
    float al = mix(.35, .94, deep);
    al = max(al, fr);
    float foam = (1. - smoothstep(.01, .06, C.a + (noise(vec3(P.xz * 1.3, t * .3)) - .5) * .05)) * .5;
    c = mix(c, vec3(.95, .93, .88) * (.5 + .6 * sk), foam);
    al = max(al, foam) * smoothstep(.004, .02, C.a);
    o = vec4(haze(c, P) * al, al);
}
