#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 8) uniform sampler2DArray skins;
// cracked mud: distance to the border between the two nearest seeds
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
    float flat_ = 1. - smoothstep(.02, .07, slope), mud = smoothstep(.50, .62, noise(P * .045 + 31.));
    float f1 = (1. - smoothstep(.10, .50, wide)) * flat_ * (1. - C.a) * mud;
    if (f1 > .01) {
        vec2 w = plates(P.xz * .62 + vec2(noise(P * .8), noise(P * .8 + 5.)) * .35);
        c *= 1. + f1 * ((w.y - .5) * .16 - (1. - smoothstep(.0, .05, w.x)) * .42);
    }
    float f2 = 1. - smoothstep(.02, .12, wide);
    if (f2 > .01) {
        vec3 q = P * 6.1;
        const float e = .3;
        float g0 = noise(q), g1 = noise(P * 23.), st = smoothstep(.70, .76, noise(P * 11.)) * (1. - mud); // grit, and pebbles where it is not mud
        n = normalize(n - (vec3(noise(q + vec3(e, 0, 0)), noise(q + vec3(0, e, 0)), noise(q + vec3(0, 0, e))) - g0) * .7 * f2);
        c *= 1. + ((g0 - .5) * .30 + (g1 - .5) * .40) * f2;
        c = mix(c, vec3(.34, .32, .30) * (.6 + .7 * g1), st * f2 * .8);
    }
    // tufts and patches of dry growth, seen from further off as a change of tone
    c *= .78 + .44 * noise(P * .16 + 4.);
    // rock where it is steep
    vec3 w3 = abs(n);
    vec2 uv = w3.x > w3.z ? P.zy : P.xy;
    float far_ = smoothstep(.06, .5, wide); // two sizes, one of them turned, change places so that no pattern shows; far away only the layers are left
    vec4 t = mix(texture(skins, vec3(uv / 9., 14.)), texture(skins, vec3(vec2(uv.x * .8 - uv.y * .6, uv.x * .6 + uv.y * .8) / 25. + .31, 14.)), clamp(smoothstep(.38, .62, noise(P * .06 + 17.)) + far_ * .5, 0., 1.));
    t.xyz = mix(t.xyz, vec3(.5, .5, .46), far_ * .75);
    vec3 rock = mix(vec3(.20, .17, .15), vec3(.40, .34, .28), noise(vec3(P.y * .35 + a * 4., a * 3., 2.))) * t.z * 2.;
    float ro = smoothstep(.13, .28, slope + (b - .5) * .10);
    c = mix(c, rock, ro);
    if (ro > .01) {
        vec2 s = t.xy * 2. - 1.;
        n = normalize(n + (w3.x > w3.z ? vec3(0, s.y, s.x) : vec3(s.x, s.y, 0)) * .8 * ro);
    }
    c *= .80 + .40 * a;
    float wet = C.a;
    c *= 1. - .45 * wet;
    float sk;
    vec3 v = normalize(g.cam.xyz - P);
    vec3 r = c * lightAt(P, n, .85, sk);
    float fr = pow(1. - max(dot(n, v), 0.), 5.);
    r += skyBase(reflect(-v, n)) * wet * (.04 + .5 * fr);
    r += g.sunCol.rgb * pow(max(dot(n, normalize(v + g.sun.xyz)), 0.), 60.) * (wet * .5) * sk;
    o = vec4(haze(r, P), 1);
}
