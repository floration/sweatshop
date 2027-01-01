#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec4 iN;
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
    vec3 n = normalize(iN.xyz);
    float dist = length(P - g.cam.xyz), slope = 1. - n.y, wide = max(length(dFdx(P)), length(dFdy(P)));
    float a = fbm(P * .021), b = noise(P * .37 + 9.), road = clamp(iN.w * 2., 0., 1.), lush = C.a;
    vec3 c = C.rgb * C.rgb, base = c; // stored as a square root
    float gray = dot(base, vec3(.3, .6, .1)), dry = clamp((base.r - base.b) * 4., 0., 1.) * (1. - lush); // red ground cracks, black and white ground does not
    float flat_ = 1. - smoothstep(.02, .07, slope), mud = smoothstep(.50, .62, noise(P * .045 + 31.)) * dry * (1. - road);
    float f1 = (1. - smoothstep(.10, .50, wide)) * flat_ * mud;
    if (f1 > .01) {
        vec2 w = plates(P.xz * .62 + vec2(noise(P * .8), noise(P * .8 + 5.)) * .35);
        c *= 1. + f1 * ((w.y - .5) * .16 - (1. - smoothstep(.0, .05, w.x)) * .42);
    }
    float f2 = 1. - smoothstep(.02, .12, wide);
    if (f2 > .01) {
        vec3 q = P * 6.1;
        const float e = .3;
        float g0 = noise(q), g1 = noise(P * 23.), st = smoothstep(.70, .76, noise(P * 11.)) * (1. - mud) * (1. - .8 * lush); // grit, and pebbles where it is not mud
        n = normalize(n - (vec3(noise(q + vec3(e, 0, 0)), noise(q + vec3(0, e, 0)), noise(q + vec3(0, 0, e))) - g0) * .7 * f2);
        c *= 1. + ((g0 - .5) * .30 + (g1 - .5) * .40) * f2;
        c = mix(c, mix(vec3(gray), base, .4) * (.8 + 1.1 * g1), st * f2 * .7);
        if (lush > .05) { // blades lie over each other
            float bl = noise(vec3(P.x * 19. + noise(P * 3.) * 6., P.y * 9., P.z * 7.)) * .6 + noise(vec3(P.x * 8., 3., P.z * 27.)) * .4;
            c *= mix(1., .55 + .95 * bl, lush * f2 * (1. - smoothstep(.15, .35, slope)));
        }
    }
    if (road > .02) { // packed by wheels: two tracks and loose stones between them
        float r = smoothstep(.25, .8, road), gr = noise(P * 2.1) * .5 + noise(P * 9.) * .5;
        c = mix(c, c * (.72 + .55 * gr), r);
    }
    // growth in patches, seen from further off as a change of tone
    c *= .80 + .40 * noise(P * .16 + 4.);
    // rock where it is steep, in the color of this land
    vec3 w3 = abs(n);
    vec2 uv = w3.x > w3.z ? P.zy : P.xy;
    float far_ = smoothstep(.06, .5, wide); // two sizes, one of them turned, change places so that no pattern shows; far away only the layers are left
    vec4 t = mix(texture(skins, vec3(uv / 9., 14.)), texture(skins, vec3(vec2(uv.x * .8 - uv.y * .6, uv.x * .6 + uv.y * .8) / 25. + .31, 14.)), clamp(smoothstep(.38, .62, noise(P * .06 + 17.)) + far_ * .5, 0., 1.));
    t.xyz = mix(t.xyz, vec3(.5, .5, .46), far_ * .75);
    float layer = noise(vec3(P.y * .35 + a * 4., a * 3., 2.));
    vec3 stone = mix(vec3(gray * .9 + .05), base, .55);
    vec3 rock = stone * mix(.62, 1.35, layer) * t.z * 2.;
    float ro = smoothstep(.13, .28, slope + (b - .5) * .10);
    c = mix(c, rock, ro);
    if (ro > .01) {
        vec2 s = t.xy * 2. - 1.;
        n = normalize(n + (w3.x > w3.z ? vec3(0, s.y, s.x) : vec3(s.x, s.y, 0)) * .8 * ro);
    }
    c *= .82 + .36 * a;
    c = mix(vec3(dot(c, vec3(.3, .6, .1))), c, mix(.48, .82, lush));
    float sn = settled(iN.y / length(iN.xyz), P.xz) * (1. - .75 * road);
    c = mix(c, vec3(.62, .66, .74) * (.9 + .12 * noise(P * 5.)), sn);
    // rain: everything darker, puddles in the hollows of flat ground
    float wet = g.wx[1].z * (1. - sn), pud = smoothstep(.56, .66, noise(vec3(P.xz * .13, 8.)) * .7 + noise(vec3(P.xz * .6, 8.)) * .3) * smoothstep(.03, .01, slope) * smoothstep(.45, .9, wet);
    c *= 1. - .42 * wet;
    if (pud > .01) {
        vec2 rp = P.xz * 3.1;
        float w = g.cam.w * 1.3;
        vec2 id = floor(rp), e = fract(rp) - .5;
        float h = fract(hash(vec3(id, 4.)) + w), l = length(e), ring = sin(clamp((l - h * .45) * 50., -3.14, 3.14)) * (1. - h) * g.wx[1].w * (1. - smoothstep(.01, .05, wide));
        n = normalize(mix(n, normalize(vec3(e.x * ring * .5, 1., e.y * ring * .5)), pud));
        c *= 1. - .5 * pud;
    }
    float sk;
    vec3 v = normalize(g.cam.xyz - P);
    vec3 r = c * lightAt(P, n, .92, sk);
    r += c * g.sunCol.rgb * (.05 + .10 * smoothstep(.1, .6, slope)); // what the sunny ground throws back onto walls in the shade
    float shine = max(wet * .35, pud), fr = pow(1. - max(dot(n, v), 0.), 5.);
    vec3 rf = reflect(-v, n);
    r += skyBase(vec3(rf.x, abs(rf.y), rf.z)) * shine * (.03 + .8 * fr);
    r += g.sunCol.rgb * pow(max(dot(n, normalize(v + g.sun.xyz)), 0.), 90.) * (shine * .8 + sn * .05) * sk;
    o = vec4(haze(r, P), 1);
}
