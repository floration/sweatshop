#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The room around the traced stone as a map of every direction (an unfolded octahedron, with the ceiling in the middle), drawn once
// for each kind of light. Not colors, but how much of each lamp there is: trace.frag knows their spectra. The formulas are room() in optics.glsl.
layout(push_constant) uniform PC { float mode, tab, size; } pc;
layout(location = 0) out vec4 a;
layout(location = 1) out vec4 b;
void main() {
    vec2 e = gl_FragCoord.xy / pc.size * 2. - 1.; vec3 d = vec3(e.x, 1. - abs(e.x) - abs(e.y), e.y); if (d.y < 0.) d.xz = (1. - abs(d.zx)) * vec2(d.x >= 0. ? 1. : -1., d.z >= 0. ? 1. : -1.); d = normalize(d); const int mode = int(pc.mode + .5); a = b = vec4(0);
    if (mode == 1) {
        float up = smoothstep(-.06, .10, d.y), cloud = smoothstep(.35, .65, vnoise(d * 3.2 + 4.)) * .75; a = vec4(vec3(.12, .10, .07) * (1. - up), up * (1. - cloud) * mix(.95, .55, smoothstep(0., 1., d.y))); b = vec4(up * cloud * 1.5, pc.tab < .5 ? 70. * smoothstep(.9945, .9965, dot(d, normalize(vec3(-.42, .78, .46)))) : 0., 0., 0.); a *= .55; b *= .55; return;
    }
    if (mode == 4) { a = vec4(.018 + .85 * (softRect(d, normalize(vec3(-.5, .8, .3)), vec2(.75, .07), .02, 0.) + softRect(d, normalize(vec3(.6, .7, .2)), vec2(.75, .07), .02, 0.)), .006, 0., 0.); return; }
    if (mode == 2) {
        float c = mix(.018, .15, smoothstep(-.4, .9, d.y)); vec3 x = d * 6., i = floor(x); float h = hash1(i + 11.), t = length(fract(x) - .5 - (hash3(i + 5.) - .5) * .5);
        a.x = c + step(.55, h) * smoothstep(.17, .07, t) * smoothstep(-.15, .15, d.y) * 15. * (.6 + .8 * fract(h * 91.)); return;
    }
    float base = smoothstep(-.5, .9, d.y); a = vec4(vec3(.035, .022, .015) * (1. - base), .12 * base + 1.6 * softRect(d, normalize(vec3(.05, .99, .12)), vec2(.45, .30), .02, 0.));
    b = vec4(3.4 * softRect(d, normalize(vec3(-.75, .62, .60)), vec2(.50, .42), .02, .9), 6.5 * softRect(d, normalize(vec3(.80, .66, .30)), vec2(.24, .24), .02, 0.), 1.9 * softRect(d, normalize(vec3(.10, .42, -.90)), vec2(1.1, .10), .02, 0.), 0.);
    vec3 x = d * 5., i = floor(x); float h = hash1(i + 3.), t = length(fract(x) - .5 - (hash3(i) - .5) * .5), s = step(.80, h) * smoothstep(.13, .05, t) * smoothstep(-.1, .3, d.y) * 9.; if (fract(h * 57.) < .5) b.y += s; else b.z += s; a *= .8; b *= .8;
}
