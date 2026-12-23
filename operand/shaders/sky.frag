#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 D;
layout(location = 0) out vec4 o;
void main() {
    vec3 d = normalize(D);
    if (g.fwd.w > 2.5) { // the studio
        o = vec4(mix(vec3(.10, .105, .115), vec3(.26, .27, .29), smoothstep(-.5, .6, d.y)), 1);
        return;
    }
    vec3 up = upAt(g.cam.xyz);
    float day = dayAt(g.cam.xyz, up);
    vec3 s = textureLod(skyMap, skyUv(d), 0.).rgb;
    vec3 a = airGlow(d, up, day);
    float hide = clamp(dot(a, vec3(.5)) * 1.1, 0., .85); // stars drown in a bright sky, the sun does not
    s = min(s, vec3(30));
    float hot = smoothstep(2., 8., max(s.r, max(s.g, s.b)));
    o = vec4(s * (1. - hide * (1. - hot)) + a, 1);
}
