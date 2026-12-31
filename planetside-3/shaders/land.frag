#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C;
layout(location = 0) out vec4 o;
// the edges of dried salt: distance to the border between the two nearest seeds
vec2 plates(vec2 p) {
    vec2 i = floor(p), f = p - i;
    float a = 9., b = 9.;
    vec2 who = vec2(0);
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            vec2 c = vec2(x, y), h = vec2(hash(vec3(i + c, 1.)), hash(vec3(i + c, 7.)));
            float d = length(c + h * .85 + .07 - f);
            if (d < a) b = a, a = d, who = i + c;
            else if (d < b) b = d;
        }
    return vec2(b - a, hash(vec3(who, 3.)));
}
void main() {
    vec3 n = normalize(iN);
    float dist = length(P - g.cam.xyz), slope = 1. - n.y, wide = max(length(dFdx(P)), length(dFdy(P)));
    float a = fbm(P * .021), b = noise(P * .37 + 9.);
    vec3 c = C.rgb * C.rgb; // stored as a square root
    float flat_ = 1. - smoothstep(.02, .07, slope);
    // salt plates with raised rims, only as fine as a pixel can still show
    float f1 = (1. - smoothstep(.10, .50, wide)) * flat_ * (1. - C.a);
    if (f1 > .01) {
        vec2 w = plates(P.xz * .42 + vec2(noise(P * .8), noise(P * .8 + 5.)) * .35);
        float rim = 1. - smoothstep(.02, .13, w.x);
        c *= 1. + f1 * ((w.y - .5) * .13 + rim * .16 - (1. - smoothstep(.0, .025, w.x)) * .30);
    }
    float f2 = 1. - smoothstep(.02, .12, wide);
    if (f2 > .01) {
        vec3 q = P * 6.1;
        const float e = .3;
        float g0 = noise(q), g1 = noise(P * 19.);
        n = normalize(n - (vec3(noise(q + vec3(e, 0, 0)), noise(q + vec3(0, e, 0)), noise(q + vec3(0, 0, e))) - g0) * .5 * f2);
        c *= 1. + ((g0 - .5) * .22 + (g1 - .5) * .28) * f2;
    }
    // ripples the last tide left in the sand
    float f3 = (1. - smoothstep(.15, .6, wide)) * smoothstep(.35, .6, b) * flat_;
    float rp = sin(P.x * 3.1 + P.z * 1.7 + noise(P * .35) * 9.);
    n = normalize(n + vec3(.85, 0, .47) * cos(P.x * 3.1 + P.z * 1.7 + noise(P * .35) * 9.) * .11 * f3);
    c *= 1. + rp * .045 * f3;
    // rock where it is steep, in bands as the sea laid it down
    float bands = noise(vec3(P.y * .55 + a * 5., a * 3., 2.));
    vec3 rock = mix(vec3(.20, .13, .115), vec3(.47, .30, .21), bands) * (.7 + .5 * noise(P * .9)) * (.85 + .3 * noise(P * vec3(3., 6., 3.)));
    c = mix(c, rock, smoothstep(.13, .30, slope + (b - .5) * .08));
    c *= .80 + .40 * a;
    float wet = C.a;
    c *= 1. - .45 * wet;
    float sk;
    vec3 v = normalize(g.cam.xyz - P);
    vec3 r = c * lightAt(P, n, .85, sk);
    float fr = pow(1. - max(dot(n, v), 0.), 5.);
    r += skyBase(reflect(-v, n)) * wet * (.04 + .5 * fr);
    r += g.sunCol.rgb * pow(max(dot(n, normalize(v + g.sun.xyz)), 0.), 60.) * (wet * .5 + .06 * flat_) * sk;
    o = vec4(haze(r, P), 1);
}
