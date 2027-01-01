#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 D;
layout(location = 0) out vec4 o;
void body(inout vec3 c, vec3 d, vec3 at, float size, vec3 tint, float strong) { // the moon, lit from where the sun is
    float k = dot(d, at);
    if (k < cos(size * 1.05)) return;
    vec3 r = normalize(cross(at, vec3(0, 1, 0))), u = cross(r, at);
    vec2 q = vec2(dot(d, r), dot(d, u)) / sin(size);
    float l = length(q);
    if (l > 1.02) return;
    vec3 n = normalize(r * q.x + u * q.y - at * sqrt(max(1. - l * l, 0.)));
    float lit = smoothstep(-.10, .55, dot(n, normalize(vec3(.5, .35, .2) - at * .9)));
    float cr = fbm(n * 3.2 + 4.) * .6 + smoothstep(.55, .62, noise(n * 6.)) * .22;
    c = mix(c, c * .4 + tint * (.55 + .7 * cr) * (lit + .05), smoothstep(1.02, .97, l) * strong);
}
vec3 aurora(vec3 d) {
    if (g.wx[2].y <= 0. || d.y < .03) return vec3(0);
    float t = g.cam.w * .035, j = hash(vec3(gl_FragCoord.xy, 9.));
    vec3 sum = vec3(0);
    const int N = 20;
    for (int i = 0; i < N; i++) {
        float h = (float(i) + j) / float(N);
        vec2 p = d.xz / (d.y + .05) * (1. + .75 * h);
        float w = noise2(p * .55 + vec2(t, 3.), 51.) * 3.2 + noise2(p * 1.7 - vec2(t * .7, 0.), 52.) * .7, line = abs(fract(p.y * .30 + w * .42 + .2 * sin(t)) - .5);
        float ray = .45 + .9 * noise2(vec2(p.x * 5. + w * 2., t * 3.), 53.), k = exp(-line * line * 260.) * ray;
        vec3 c = mix(vec3(.16, 1., .48), mix(vec3(.20, .55, .95), vec3(.72, .24, .85), smoothstep(.45, 1., h)), smoothstep(.10, .60, h));
        sum += c * k * smoothstep(0., .08, h) * pow(1. - h, 1.3);
    }
    return sum / float(N) * 2.2 * g.wx[2].y * smoothstep(.03, .22, d.y);
}
void main() {
    vec3 d = normalize(D);
    if (studio()) {
        o = vec4(mix(vec3(.10, .105, .115), vec3(.26, .27, .29), smoothstep(-.5, .6, d.y)), 1);
        return;
    }
    vec3 c = skyBase(d);
    float night = g.wx[3].z, s = dot(d, g.sun.xyz), high = smoothstep(.02, .2, d.y);
    if (night > .2 && high > 0.) { // stars, no two as bright, and the band they thicken into
        vec3 q = floor(d * 210.), ax = normalize(vec3(.35, .5, -.8));
        float band = exp(-pow(dot(d, ax) * 3.2, 2.)) * (.4 + .9 * fbm(d * 5.)), b = hash(q + 811.);
        if (hash(q + 700.) > .9972 - .004 * band) {
            float l = length(d - normalize(q + .5)) * 210., w = .16 + .24 * b * b * b;
            c += vec3(.8, .85, 1.) * exp(-l * l / (w * w)) * (.5 + 1.8 * b) * (night - .2) * high;
        }
        c += vec3(.050, .055, .085) * band * smoothstep(.3, .8, fbm(d * 9. + 3.) + .2) * (night - .2) * high;
    }
    if (g.sunCol.w > .5) body(c, d, g.sun.xyz, .052, vec3(1.25, 1.25, 1.15), g.sun.w);
    else c += g.pal[4].rgb * (smoothstep(.99955, .99985, s) * 16. + smoothstep(.96, 1., s) * .12) * g.sun.w;
    c += aurora(d);
    vec4 k = overcast(d, 1e6);
    c = mix(c, k.rgb, k.a);
    c += rainbow(d);
    c = mix(c, skyBase(normalize(vec3(d.x, max(d.y * .6, .01), d.z))), min(fogAt(d, 9000.), .985));
    o = vec4(c, 1);
}
