#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) flat in float ix;
layout(location = 0) out vec4 o;
float h1(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float h2(vec2 p) { return h1(vec3(p, 7.7)); }
float ns(vec3 p) { vec3 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(mix(h1(i), h1(i + vec3(1, 0, 0)), f.x), mix(h1(i + vec3(0, 1, 0)), h1(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(h1(i + vec3(0, 0, 1)), h1(i + vec3(1, 0, 1)), f.x), mix(h1(i + vec3(0, 1, 1)), h1(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
float fbm(vec3 p) { return ns(p) * .5 + ns(p * 2.03 + 5.) * .27 + ns(p * 4.1 + 9.) * .15 + ns(p * 8.3) * .08; }
// which of a jumble of cells p is in: a hash, and how close it is to the edge
vec2 cell(vec3 p) { vec3 i = floor(p), f = fract(p); float a = 9., b = 9., id = 0.; for (int k = 0; k < 27; k++) { vec3 g = vec3(k % 3, k / 3 % 3, k / 9) - 1., q = i + g, r = g + vec3(h1(q), h1(q + 31.), h1(q + 67.)) - f; float d = dot(r, r); if (d < a) { b = a; a = d; id = h1(q + 11.); } else b = min(b, d); } return vec2(id, sqrt(b) - sqrt(a)); }
vec3 hue(float t) { return .5 + .5 * cos(6.2832 * (t + vec3(0, .33, .67))); }
// an imaginary photo studio, for things that shine
vec3 env(vec3 r, float rough) { float w = .06 + rough * .5; vec3 c = mix(vec3(.16, .12, .09), vec3(.62, .66, .70), smoothstep(-.4 - w, .5 + w, r.y));
    float a = atan(r.x, r.z); float s = smoothstep(w + .22, .16, abs(r.y - .55)) * (smoothstep(w + .5, .3, abs(a - .9)) + .8 * smoothstep(w + .35, .2, abs(a + 1.7))); return c * .75 + s * vec3(1.9, 1.8, 1.6) * (1. - rough * .7); }
float shadowAt(vec3 p, vec3 n) { vec4 q = views[view].svp * vec4(p + n * .035, 1); vec2 uv = q.xy * .5 + .5; if (any(lessThan(uv, vec2(0))) || any(greaterThan(uv, vec2(1)))) return 1.; float s = 0., t = 1.3 / 4096.;
    float a = h2(gl_FragCoord.xy) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(uv + m * k[i] * t * 1.6, q.z - .0004)); return s / 8.; }
vec4 light(vec3 p) { const int W = 132, H = 114; vec2 u = clamp((p.xz + vec2(6, 6)) * 3. - .5, vec2(0), vec2(W - 2, H - 2)); ivec2 i = ivec2(u); vec2 f = u - vec2(i); int a = i.y * W + i.x; return mix(mix(lm[a], lm[a + 1], f.x), mix(lm[a + W], lm[a + W + 1], f.x), f.y); }
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn); if (dot(n, E) < 0.) n = -n;
    vec3 c = pow(col.rgb, vec3(2.2)); float rough = float(mat.x) / 255., metal = float(mat.y) / 255., em = float(mat.w) / 255.; uint k = mat.z; float alpha = col.a; vec3 add = vec3(0); float px = length(fwidth(wp));
    if (k == 30u) { o = vec4(c * 1.6, alpha); return; }
    if (k == 2u) { float t = ns(lp * vec3(26, 60, 26) * ix); c *= .72 + .5 * t; n = normalize(n + (vec3(t, ns(lp * 41. * ix), ns(lp * 37. * ix + 3.)) - .5) * .35); }
    else if (k == 3u) { float t = fbm(lp * 7.); c *= .62 + .72 * t; c = mix(c, c * .42, smoothstep(.66, .78, ns(lp * 46.)) * .7); n = normalize(n + (vec3(ns(lp * 14.), ns(lp * 14. + 7.), ns(lp * 14. + 13.)) - .5) * .5); }
    else if (k == 4u) { float t = ns(lp * vec3(3, 40, 40)) * .6 + ns(lp * vec3(9, 11, 9)) * .4; c *= .7 + .55 * t; }
    else if (k == 5u) { float t = dot(n, E); vec3 q = hue(t * .9 + ns(lp * 3.) * .5 + ix * .1); c = mix(c, c * q * 1.9 + q * .05, .62); }
    else if (k == 7u) { float t = sin((length(lp * vec3(1, 1.3, 1)) + ns(lp * 4.) * .35) * 48.); c *= .55 + .55 * smoothstep(-.6, .6, t); }
    else if (k == 8u) { vec2 q = cell(lp * 24. + ns(lp * 9.) * 1.5), q2 = cell(lp * 41. + 5.); vec3 w = hue(.18 + q.x * .55 + dot(n, E) * .7), w2 = hue(.3 + q2.x * .5 + dot(n, E) * 1.1); float g = smoothstep(.2, .9, fract(q.x * 7.3) + .35 * sin(dot(E, vec3(9, 7, 11)) + q.x * 20.)); c = mix(vec3(.012, .016, .035), w * w * .85, g * smoothstep(0., .25, q.y)) + w2 * w2 * .22 * step(.55, q2.x); }
    else if (k == 31u) { metal = 1.; rough = .22; }
    else if (k == 32u) { float t = fbm(lp * vec3(3., 3., 3.) + ix * 7.); c *= .9 + .2 * t; c = mix(c, c * .62, smoothstep(.05, .0, abs(t - .5)) * .7); rough = .16; }
    else if (k == 9u) { c *= .8 + .4 * step(.5, fract(lp.y * 9.)); }
    else if (k == 20u) { float t = fbm(wp * 1.7); c *= .78 + .36 * t; vec2 g = abs(fract(wp.xz / 4. + .5) - .5) * 4.; c *= mix(.78, 1., smoothstep(0., .03 + px, min(g.x, g.y))); rough = .8; }
    else if (k == 21u) { float r = floor(wp.x * 3.), q = wp.z / 2.6 + h2(vec2(r, 1.)); float id = h2(vec2(r, floor(q))); c *= .72 + .42 * id; c *= .86 + .22 * ns(vec3(wp.x * 30., wp.z * 2.5, id * 9.)); vec2 g = vec2(abs(fract(wp.x * 3. + .5) - .5) / 3., abs(fract(q + .5) - .5) * 2.6); c *= mix(.5, 1., smoothstep(0., .014 + px, min(g.x, g.y))); rough = .5; }
    else if (k == 22u) { vec2 q = wp.xz * 2.; vec2 i = floor(q), f = fract(q); bool sw = mod(i.x + i.y, 2.) > .5; if (sw) f = f.yx; float r = floor(f.x * 4.); float id = h2(i * 4.1 + r); c *= .74 + .4 * id; c *= .9 + .16 * ns(vec3(f.x * 20., f.y * 3., id * 40.)); float g = min(abs(fract(f.x * 4. + .5) - .5) / 8., min(f.y, 1. - f.y) * .5); c *= mix(.6, 1., smoothstep(0., .01 + px, g)); rough = .3; }
    else if (k == 23u) { vec2 q = wp.xz; bool d = mod(floor(q.x) + floor(q.y), 2.) > .5; float t = fbm(wp * 2.2 + (d ? 9. : 0.)); float ve = smoothstep(.06, .0, abs(t - .5)); c = d ? vec3(.055, .06, .062) + ve * .10 : vec3(.80, .77, .71) - ve * .20 + (t - .5) * .12; vec2 g = abs(fract(q + .5) - .5); c *= mix(.7, 1., smoothstep(0., .012 + px, min(g.x, g.y))); rough = .1; }
    else if (k == 24u) { float t = fbm(vec3(wp.xz * .55, 1.)); float b = ns(vec3(wp.xz * 19., 3.)); c *= (.66 + .5 * t) * (.82 + .36 * b); }
    else if (k == 25u) { vec2 q = wp.xz * 1.0; float t = h2(floor(q)); c *= .84 + .2 * t; c *= .9 + .2 * ns(wp * 9.); vec2 g = abs(fract(q + .5) - .5); c *= mix(.66, 1., smoothstep(0., .02 + px, min(g.x, g.y))); }
    else if (k == 26u) { float u = abs(n.x) > .5 ? wp.z : wp.x; float r = floor(wp.y * 7.); vec2 q = vec2(u * 3. + mod(r, 2.) * .5, wp.y * 7.); float t = h2(floor(q)); c *= .72 + .45 * t; vec2 g = abs(fract(q + .5) - .5) / vec2(3, 7); if (abs(n.y) < .5) c = mix(vec3(.55, .5, .44), c, smoothstep(.004, .014 + px, min(g.x, g.y))); }
    else if (k == 27u) { c *= .93 + .12 * fbm(wp * 3.); }
    else if (k == 28u) { float t = ns(vec3(wp.x * .8, wp.y * 14., wp.z * .8)) * .6 + ns(wp * vec3(3., 30., 3.)) * .4; c *= .66 + .6 * t; rough = .35; }
    else if (k == 29u) { c *= .8 + .35 * ns(wp * 16.); }
    bool studio = flag == 2u; vec4 L = studio ? vec4(.62, .56, .47, 1) : light(wp); float sh = studio ? 1. : shadowAt(wp, normalize(wn) * sign(dot(wn, v.sun.xyz) + 1e-5));
    vec3 S = v.sun.xyz; float nl = max(dot(n, S), 0.); if (k == 2u) nl = max((dot(n, S) + .25) / 1.25, 0.);
    float up = n.y * .5 + .5; vec3 dif = v.sunC.rgb * nl * sh + mix(vec3(.42, .36, .30), vec3(.86, .93, 1.), up) * v.amb.rgb * L.a + L.rgb * (.34 + .66 * max(n.y, 0.) + .25 * max(n.z, 0.)) * smoothstep(3.6, .6, wp.y);
    vec3 R = reflect(-E, n), H = normalize(E + S); float fr = pow(1. - clamp(dot(n, E), 0., 1.), 5.); float gl = 2. + 900. * pow(1. - rough, 4.); float sp = pow(max(dot(n, H), 0.), gl) * (gl + 8.) / 25. * nl * sh; vec3 F0 = mix(vec3(.04), c, metal);
    vec3 ev = env(R, rough) * (dot(v.amb.rgb, vec3(.33)) * 1.1 + dot(L.rgb, vec3(.3))) * mix(.45, 1., L.a);
    if (k == 1u) { vec3 T = refract(-E, n, .62), f0 = floor(T * 4.5 + lp * 3.), m1 = normalize(vec3(h1(f0), h1(f0 + 19.), h1(f0 + 43.)) - .5); vec3 in1 = env(T, .05), in2 = vec3(env(reflect(T, m1), .03).r, env(reflect(refract(-E, n, .60), m1), .03).g, env(reflect(refract(-E, n, .57), m1), .03).b); c = c * (.10 + .45 * in1 + .75 * in2 * in2); add = env(R, .02) * (.07 + .8 * fr) + sp * .6 * v.sunC.rgb; float s = pow(h1(floor(n * 40.)), 18.); add += s * .6; o = vec4(c * (dif * .75 + .18) + add, alpha); return; }
    if (k == 6u) { vec3 g = env(R, .03) * (.05 + .75 * fr) * (dot(v.amb.rgb, vec3(.6)) + .3) + pow(max(dot(n, H), 0.), 300.) * 3. * sh; float a = clamp(alpha + fr * .5, 0., 1.); o = vec4(c * dif * alpha / max(a, .02) + g / max(a, .08), a); return; }
    vec3 spec = (F0 + (1. - F0) * fr * (1. - rough) * .8) * ev * (1. - rough * .75) + F0 * sp * v.sunC.rgb * mix(1., 3., metal);
    vec3 r = c * (1. - metal * .92) * dif + spec + c * em * 2.6; if (any(isnan(r)) || any(isinf(r))) r = c; o = vec4(max(r, vec3(0)), alpha);
}
