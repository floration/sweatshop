#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C;
layout(location = 3) in vec2 M;
layout(location = 4) in vec3 L;
layout(location = 0) out vec4 o;
void main() {
    vec3 n = normalize(iN), v = normalize(g.cam.xyz - P);
    if (dot(n, v) < 0.) n = -n;
    if (M.y > .5) { // cloaked: a shimmer that lets most of the picture through
        ivec2 q = ivec2(gl_FragCoord.xy);
        float f = pow(1. - abs(dot(n, v)), 2.);
        if (((q.x + q.y * 2) & 3) != 0 && f < .55) discard;
        o = vec4(haze(skyBase(reflect(-v, n)) * (.55 + .5 * f), P), 1);
        return;
    }
    vec3 c = C.rgb;
    float sk;
    vec3 r;
    if (C.w > .9) {
        r = c * 2.3;
    } else {
        bool metal = C.w > .2 && C.w < .45, glass = C.w >= .45;
        float near_ = 1. - smoothstep(20., 90., length(P - g.cam.xyz));
        if (!glass) c *= .86 + .16 * noise(L * 2.3) + .12 * noise(L * 9.) * near_ + .06;
        // salt creeps up everything that stands in the basin
        if (!glass && !studio()) c = mix(c, vec3(.80, .74, .66), .10 * smoothstep(.35, .9, n.y) + .10 * noise(P * 1.3));
        vec3 l = lightAt(P, n, .9, sk), rf = reflect(-v, n), h = normalize(g.sun.xyz + v);
        float fr = pow(1. - max(dot(n, v), 0.), 4.), sp = max(dot(n, h), 0.);
        vec3 env = rf.y > 0. ? skyBase(rf) : mix(skyBase(vec3(rf.x, .02, rf.z)), vec3(.34, .27, .21), smoothstep(0., .35, -rf.y));
        if (studio()) env = mix(vec3(.16), vec3(.65), smoothstep(-.3, .8, rf.y));
        if (glass) r = c * l * .5 + env * (.30 + .9 * fr) + g.sunCol.rgb * pow(sp, 220.) * 4. * sk;
        else if (metal) r = c * l * .60 + c * env * (.8 + fr) + g.sunCol.rgb * c * pow(sp, 48.) * 1.6 * sk;
        else r = c * l + env * fr * .10 + g.sunCol.rgb * pow(sp, 30.) * .10 * sk;
    }
    r = mix(r, vec3(2.2, 2.0, 1.8), M.x * .5);
    o = vec4(haze(r, P), 1);
}
