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
    vec3 up = normalize(iU), n0 = normalize(iN), n = n0;
    float dist = length(P - g.cam.xyz), near_ = 1. - smoothstep(40., 130., dist);
    float a = fbm(P * .11), b = fbm(P * .55 + 9.), slope = 1. - dot(n, up);
    float d = near_ > 0. ? noise(P * 4.3) * .6 + noise(P * 9.7) * .4 : .5;
    // small bumps: the noise's slope tips the normal over
    if (near_ > 0.) {
        const float e = .12;
        float h0 = noise(P * 2.6), hx = noise((P + vec3(e, 0, 0)) * 2.6), hy = noise((P + vec3(0, e, 0)) * 2.6), hz = noise((P + vec3(0, 0, e)) * 2.6);
        n = normalize(n - (vec3(hx, hy, hz) - h0) * (1.0 + .7 * smoothstep(.1, .3, slope)) * near_);
    }
    // blades, grit and pebbles: only as fine as a pixel can still show
    float wide = max(length(dFdx(P)), length(dFdy(P))), f1 = 1. - smoothstep(.05, .16, wide), f2 = 1. - smoothstep(.025, .08, wide), grit = 0.;
    if (f1 > 0.) {
        vec3 q = P * 7.3;
        const float e = .3;
        float g0 = noise(q), g1 = noise(P * 15.7 + 5.);
        n = normalize(n - (vec3(noise(q + vec3(e, 0, 0)), noise(q + vec3(0, e, 0)), noise(q + vec3(0, 0, e))) - g0) * .55 * f1);
        grit = (g0 - .5) * .55 * f1 + (g1 - .5) * .75 * f2;
    }
    float t = H.x / g.low.w + (a - .5) * 1.3;
    vec3 c = mix(g.low.rgb, g.mid.rgb, smoothstep(-1.1, .1, t));
    c = mix(c, g.top.rgb, smoothstep(.35, 1.5, t));
    c *= .72 + .36 * b + .20 * d;
    c = mix(c, c * g.mid.rgb * 2.2, smoothstep(.45, .7, a) * .25);
    // bare earth in patches, rock where it is steep, sand by the water
    c = mix(c, mix(g.cliff.rgb, g.mid.rgb, .45) * (.8 + .3 * d), smoothstep(.56, .70, b) * .5);
    float layers = .82 + .28 * noise(vec3(H.x * 2.1, a * 5., 3.));
    c = mix(c, g.cliff.rgb * layers * (.75 + .5 * d), smoothstep(.10, .24, slope + (b - .5) * .10));
    c *= 1. + grit;
    float shore = H.x - g.geo.w;
    if (g.wat.w < .5) c = mix(c, mix(g.top.rgb, vec3(.62, .55, .42), .6) * (.8 + .3 * d), smoothstep(.9, .25, shore + (b - .5) * .7) * .8);
    else c += g.wat.rgb * smoothstep(1.0, .0, shore + (b - .5)) * .35;
    if (g.mid.w > .5) { // choosing where a farm goes
        vec3 s = H.y < .8 ? vec3(.75, .28, .10) : H.y < 1.1 ? vec3(.75, .65, .15) : vec3(.15, .75, .25);
        c = mix(c, s, .45);
    }
    if (g.misc.w > .5) { // the building grid, by curves of equal height
        float q = abs(fract(H.x * .5) - .5) / max(fwidth(H.x * .5), 1e-4);
        c = mix(c, vec3(1), (1. - smoothstep(.0, 1.2, abs(q))) * .12);
    }
    float sk;
    vec3 r = c * lightAt(P, n, up, .75 + .25 * d, sk);
    r = haze(r, P, up);
    vec2 fo = clamp(F + (a - .5) * 2.4 * F * (1. - F), 0., 1.); // the edge of what is known wanders a little
    fo = fo * fo * (3. - 2. * fo);
    o = vec4(veil(r, fo.x, fo.y), 1);
}
