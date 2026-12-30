#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) in vec2 uv;
layout(location = 0) out vec4 o;
float h1(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float h2(vec2 p) { return h1(vec3(p, 7.7)); }
float ns(vec3 p) { vec3 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(mix(h1(i), h1(i + vec3(1, 0, 0)), f.x), mix(h1(i + vec3(0, 1, 0)), h1(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(h1(i + vec3(0, 0, 1)), h1(i + vec3(1, 0, 1)), f.x), mix(h1(i + vec3(0, 1, 1)), h1(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
float fbm(vec3 p) { return ns(p) * .5 + ns(p * 2.03 + 5.) * .27 + ns(p * 4.1 + 9.) * .15 + ns(p * 8.3) * .08; }
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
vec3 dusk(vec3 d) { float h = clamp(d.y, 0., 1.); vec3 c = mix(vec3(.95, .42, .16), vec3(.36, .16, .30), smoothstep(0., .25, h)); return mix(c, vec3(.05, .06, .16), smoothstep(.15, .8, h)); }
// what a shiny thing mirrors: brown floor, warm walls with a dark dado, a bright ceiling with a lamp here and there
vec3 room(vec3 r, float ro) { float w = .06 + ro * .8; vec3 c = mix(vec3(.13, .065, .035), vec3(.20, .10, .05), smoothstep(-.8, -.2, r.y)); c = mix(c, vec3(.62, .42, .23), smoothstep(-w, w, r.y + .02)); c = mix(c, vec3(.95, .80, .58), smoothstep(.35 - w, .35 + w, r.y)); vec2 g = abs(fract(r.xz / max(abs(r.y), .15) * .8) - .5); return c + vec3(3.4, 2.6, 1.6) * smoothstep(.16 + ro * .3, .10, length(g)) * smoothstep(.15, .4, r.y) * (1. - ro * .8); }
float shadowAt(vec3 p, vec3 n) { vec4 q = views[view].svp * vec4(p + n * .014, 1); vec2 t2 = q.xy * .5 + .5; if (any(lessThan(t2, vec2(0))) || any(greaterThan(t2, vec2(1)))) return 1.; float s = 0., t = 1. / 4096.;
    float a = h2(gl_FragCoord.xy) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(t2 + m * k[i] * t * 6.5, q.z - .0009)); return s / 8.; }
// ---- cloth. q is in meters: round the body, and along it. c is the color of the cloth, w how wide a pixel is.
float band(float x, float a, float b, float w) { return smoothstep(a - w, a + w, x) - smoothstep(b - w, b + w, x); }
float drop1(vec2 p, float r) { float a = max(0., -p.y); return length(vec2(p.x * (1. + a / r * .55), p.y * (p.y < 0. ? .62 : 1.))) - r; }   // a drop with its tail down
vec3 cloth(uint id, vec2 q, vec3 c, float w) {
    vec3 L = mix(c, vec3(.84, .72, .50), .72), D = c * .30; float far = clamp(1. - w * 60., 0., 1.); w *= .7;
    if (id == 1u) { vec2 f = fract(q / .058); float ww = w / .058; float a = band(f.x, .08, .50, ww), b = band(f.y, .08, .50, ww); vec3 r = c * mix(1., .34, a * .55 + b * .45); r = mix(r, L, .75 * band(f.x, .70, .76, ww)); r = mix(r, L, .75 * band(f.y, .70, .76, ww)); r = mix(r, vec3(.05, .035, .03), .55 * max(band(f.x, .27, .31, ww), band(f.y, .27, .31, ww))); return r; }
    if (id == 2u) { float f = fract(q.y / .052), ww = w / .052; vec3 r = mix(c, vec3(.60, .14, .05), band(f, .10, .44, ww)); return mix(r, vec3(.70, .36, .06), band(f, .50, .64, ww)); }
    if (id == 3u) { vec2 g = q / .034; g.x += .5 * floor(g.y); vec2 f = fract(g) - .5; return mix(c, vec3(.88, .80, .62), smoothstep(.27 + w / .034, .27 - w / .034, length(f))); }
    if (id == 4u) { vec2 g = q / .046; g.x += .5 * mod(floor(g.y), 2.); vec2 i = floor(g); float r = h2(i), an = r * 6.28; vec2 f = fract(g) - .5 - (vec2(h2(i + 3.), h2(i + 5.)) - .5) * .22; float a = atan(f.y, f.x) + an, l = length(f), ww = w / .046; vec3 K = r < .4 ? vec3(.62, .15, .04) : r < .7 ? vec3(.76, .36, .05) : vec3(.16, .24, .10); float pet = .25 + .085 * cos(a * 5.); vec3 s = mix(c, vec3(.17, .22, .07), .8 * smoothstep(ww, -ww, abs(l - .40) - .030) * step(.2, sin(a * 2.))); s = mix(s, K, smoothstep(ww, -ww, l - pet)); return mix(s, r < .4 ? vec3(.86, .52, .10) : vec3(.42, .12, .04), smoothstep(ww, -ww, l - .09)); }
    if (id == 5u) { vec2 g = q / vec2(.075, .11); vec2 f = abs(fract(g) - .5); float d = f.x + f.y - .5, ww = w / .08; vec3 r = mix(L, D, smoothstep(-ww, ww, d)); vec2 k = abs(fract(g + vec2(.25)) - .5); return mix(r, vec3(.8, .7, .5), .6 * smoothstep(ww, -ww, abs(k.x - k.y) - .012)); }
    if (id == 6u) { float f = fract(q.x / .017); return mix(c, L, .34 * band(f, .42, .52, w / .017)); }
    if (id == 7u) { float y = q.y / .085 + .22 * sin(q.x * 62.), f = fract(y), ww = w / .085; vec3 r = mix(c, vec3(.52, .13, .04), band(f, .08, .34, ww)); r = mix(r, vec3(.86, .74, .50), band(f, .40, .58, ww)); return mix(r, vec3(.16, .07, .03), band(f, .64, .76, ww)); }
    if (id == 8u) { vec2 g = q / .062; g.x += .5 * mod(floor(g.y), 2.); vec2 i = floor(g), f = fract(g) - .5; float an = (h2(i) - .5) * 2.4 + (h2(i + 9.) < .5 ? 0. : 3.14); f = mat2(cos(an), sin(an), -sin(an), cos(an)) * f; f.x += .10 * f.y * f.y * 4.; float d = drop1(f - vec2(0, .10), .19), ww = w / .062; vec3 r = mix(c * (1. + .10 * sin(q.x * 300.) * far), vec3(.86, .66, .30), smoothstep(ww, -ww, abs(d) - .022)); r = mix(r, L, smoothstep(ww, -ww, d + .055)); r = mix(r, D, smoothstep(ww, -ww, length(f - vec2(0, .12)) - .055)); return mix(r, vec3(.86, .66, .30), smoothstep(ww, -ww, abs(length(fract(g + .5) - .5) - .07) - .02) * .7); }
    if (id == 9u) { float f = h2(floor(q * 480.)), f2 = fract((q.x + abs(fract(q.y / .024) - .5) * .024) / .008); return mix(c, c * (.62 + .76 * f) * mix(.80, 1.12, step(.5, f2)), far); }
    return c;
}
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn); if (dot(n, E) < 0.) n = -n; vec3 gn = n;
    vec3 c = lin(col.rgb); float rough = float(mat.x) / 255., metal = float(mat.y) / 255., em = float(mat.w) / 255.; uint k = mat.z; float alpha = col.a, ao = k == 6u ? 1. : col.a, sheen = 0., wrap = 0.; float px = length(fwidth(wp)) * .7, fine = clamp(1.4 - px * 900., 0., 1.);
    if (k == 30u) { o = vec4(c * 1.9, alpha); return; }
    if (k == 43u) { o = vec4(dusk(normalize(vec3(lp.x, max(lp.y, 0.), lp.z))) * .8, 1); return; }
    if (k == 45u) { vec2 q = vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y) / vec2(1.1, 1.5), g = abs(fract(q) - .5); float lit = step(.52, h2(floor(q) + 3.)); c = mix(c * .10, vec3(1.0, .60, .22) * (.4 + h2(floor(q))), lit * step(max(g.x, g.y), .27)); o = vec4(c, 1); return; }
    vec2 T = dot(uv, uv) > 0. ? uv : vec2(lp.x + lp.z * .4, lp.y - lp.z * .3);
    if (k == 4u) { vec3 q = abs(wn.y) > .6 ? lp.xzy : lp.xyz; float t = ns(q * vec3(5, 60, 60)) * .5 + ns(q * vec3(2.2, 15, 15)) * .5; c *= .66 + .62 * t; rough += .10 * t - .05; }
    else if (k == 20u) {   // linoleum: two colors in a checkerboard, marbled, with the shine worn off along the paths
        vec2 q = wp.xz / .60; vec2 id = floor(q); float ck = mod(id.x + id.y, 2.); vec3 a = lin(vec3(.93, .83, .64)), b = lin(vec3(.60, .26, .15)); c = mix(a, b, ck); float m = fbm(vec3(q * 2.6 + h2(id) * 40., 1.)), m2 = ns(vec3(q * 9. + h2(id) * 20., 3.)); c *= .74 + .5 * m; c = mix(c, ck > .5 ? a : b, .16 * smoothstep(.60, .80, m2)); c *= .93 + .12 * h2(id + 9.); vec2 g = abs(fract(q + .5) - .5) * .60; c *= mix(.55, 1., smoothstep(0., .004 + px, min(g.x, g.y))); rough = .22 + .42 * fbm(wp * 1.7); }
    else if (k == 21u) {   // wood paneling
        float a = abs(wn.x) > .5 ? wp.z : wp.x, r = floor(a / .16); float t = ns(vec3(a * 60., wp.y * 2.2, r * 7.)) * .5 + ns(vec3(a * 18., wp.y * .9, r * 3.)) * .5; c *= (.62 + .62 * t) * (.84 + .3 * h2(vec2(r, 2.))); float d = (fract(a / .16 + .5) - .5) * .16, g = abs(d); c *= mix(.34, 1., smoothstep(0., .008 + px, g)); vec3 al = abs(wn.x) > .5 ? vec3(0, 0, 1) : vec3(1, 0, 0); n = normalize(n - al * sign(d) * .55 * smoothstep(.012, .003, g) * clamp(.010 / px, 0., 1.)); }
    else if (k == 22u) {   // wallpaper: rounded squares inside each other, every second one upside down
        vec2 q = vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y) / .56; vec2 id = floor(q), f2 = fract(q) - .5; float fl = mod(id.x + id.y, 2.); f2.y += (fl - .5) * .16; vec2 d = abs(f2) - .16; float r = length(max(d, 0.)) + min(max(d.x, d.y), 0.); float w = px / .56 + .003;
        vec3 A = lin(vec3(.94, .84, .64)), B = lin(vec3(.86, .52, .18)), C = lin(vec3(.68, .27, .11)), D = lin(vec3(.36, .17, .09)); c = A; c = mix(c, B, smoothstep(w, -w, r - .20)); c = mix(c, C, smoothstep(w, -w, r - .11)); c = mix(c, fl > .5 ? D : A, smoothstep(w, -w, r - .02)); c = mix(c, B, smoothstep(w, -w, r + .07)); c *= .90 + .12 * ns(wp * 40.); c *= .86 + .2 * fbm(wp * .8); rough = .9; }
    else if (k == 23u) { vec2 q = (abs(wn.y) > .5 ? wp.xz : vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y)) / vec2(abs(wn.y) > .5 ? .20 : .15); float s = abs(wn.y) > .5 ? .20 : .15; c *= .88 + .16 * h2(floor(q)); vec2 g = abs(fract(q + .5) - .5) * s; float e = smoothstep(0., .005 + px, min(g.x, g.y)); c = mix(c * .55 + .03, c, e); rough = mix(.9, .16, e); }
    else if (k == 24u) { c *= .93 + .12 * ns(lp * 9.); float f = ns(lp * 340.); c *= mix(1., .93 + .14 * f, fine); }
    else if (k == 25u) { float t = ns(lp * 14.); c *= .90 + .18 * t; n = normalize(n + (vec3(ns(lp * 420.), ns(lp * 420. + 7.), ns(lp * 420. + 13.)) - .5) * .16 * fine); }
    else if (k == 26u) { vec2 q = wp.xz / .62; vec2 g = abs(fract(q + .5) - .5) * .62; c *= .92 + .1 * h2(floor(q)); c *= mix(.93, .86 + .2 * step(.25, h2(floor(wp.xz * 70.))), clamp(1.4 - px * 90., 0., 1.)); c *= mix(.55, 1., smoothstep(.004, .012 + px, min(g.x, g.y))); }
    else if (k == 27u) { c = cloth(mat.w, T, c, px); float t = sin(T.x * 2600.) * sin(T.y * 2600.); c *= 1. + .10 * t * clamp(1.4 - px * 1800., 0., 1.); c *= .90 + .17 * ns(lp * 13.); em = 0.; sheen = rough > .7 ? .10 : .0; wrap = .15; }
    else if (k == 28u) { c *= .96 + .07 * ns(lp * 22.); }
    else if (k == 29u) { float t = ns(vec3(uv.x * 420., uv.y * 26., 1.)) * .6 + ns(vec3(uv.x * 130., uv.y * 12., 4.)) * .4; if (dot(uv, uv) == 0.) t = .5; c *= .72 + .56 * t; n = normalize(n + (t - .5) * .34 * normalize(cross(n, vec3(0, 1, .01)))); wrap = .12; }
    else if (k == 31u) { c *= .97 + .05 * ns(lp * 30.); }
    else if (k == 32u) { c *= .84 + .32 * fbm(lp * 85.); n = normalize(n + (vec3(ns(lp * 300.), ns(lp * 300. + 7.), ns(lp * 300. + 13.)) - .5) * .30 * fine); wrap = .2; }
    else if (k == 34u) { c = cloth(mat.w, T, c, px); float f = fract(T.x / .0062) - .5, y = fract(T.y / .0052 + abs(f) * 1.3); c *= mix(1., (.66 + .5 * smoothstep(.5, .15, abs(f))) * (.84 + .26 * smoothstep(0., .5, y)), clamp(1.5 - px * 420., 0., 1.) * .9); em = 0.; sheen = .16; wrap = .25; }
    else if (k == 35u) { float t = ns(lp * vec3(9., 7., 9.)), f = sin((T.x + T.y * 1.4) * 1700.); c = mix(c, c * 1.7 + .05, smoothstep(.45, .85, t) * .45); c *= 1. + .16 * f * clamp(1.4 - px * 1100., 0., 1.); c *= .82 + .36 * h2(floor(T * 900.)) * fine + .18 * (1. - fine); em = 0.; sheen = .06; wrap = .1; }
    else if (k == 36u) { float f = fract(T.x / .0070) - .5, z = clamp(1.5 - px * 330., 0., 1.); c = cloth(mat.w, T, c, px); c *= mix(.92, .58 + .56 * smoothstep(.5, .1, abs(f)), z); c *= .90 + .2 * ns(lp * 12.); em = 0.; sheen = .16; wrap = .15; }
    else if (k == 37u) { rough += .10 * ns(lp * vec3(30., 6., 30.)) - .03; c *= .96 + .06 * ns(lp * 20.); }
    else if (k == 39u) { c *= .84 + .26 * ns(lp * 40.); n = normalize(n + (vec3(ns(lp * 500.), ns(lp * 500. + 7.), ns(lp * 500. + 13.)) - .5) * .12 * fine); }
    bool skin = k == 28u; if (skin) wrap = .38; rough = clamp(rough, .05, 1.);
    vec3 S = v.sun.xyz; float ndl = dot(n, S), nl = max(ndl, 0.), sh = ndl > -wrap ? shadowAt(wp, gn) : 0.; float up = n.y * .5 + .5, aod = mix(1., ao, .85);
    vec3 amb = mix(vec3(.23, .12, .07), vec3(.52, .42, .34), up) * v.amb.x; if (skin) amb *= mix(vec3(1.10, .98, .93), vec3(1), ao); vec3 dif = v.sunC.rgb * max((ndl + wrap) / (1. + wrap), 0.) * (wrap > .3 ? mix(vec3(.42, .22, .16), vec3(1), sh) : vec3(sh)) * mix(.55, 1., ao) + amb * aod * aod;
    vec3 R = reflect(-E, n), hot = vec3(0); float gl = 4. + 900. * pow(1. - rough, 3.);
    int m = int(lm[0].x); for (int i = 0; i < m; i++) { vec4 L = lm[1 + i * 2]; vec3 d = L.xyz - wp; float r2 = dot(d, d); if (r2 > L.w * L.w) continue; d *= inversesqrt(r2); float at = 1. / (.35 + r2) * smoothstep(L.w * L.w, 0., r2); float q = max((dot(n, d) + wrap) / (1. + wrap), 0.); vec3 lc = lm[2 + i * 2].rgb * at * mix(.45, 1., ao); dif += (wrap > .3 ? mix(vec3(1.15, .92, .84), vec3(1), q) : vec3(1)) * lc * q; hot += lc * pow(max(dot(normalize(E + d), n), 0.), gl) * (gl + 8.) * .045 * step(.001, q); }
    float occ = clamp(.62 + wp.y * .9, .62, 1.); if (gn.y > .9 && wp.y < .02) occ = 1.; dif *= occ;
    vec3 H = normalize(E + S); float ne = clamp(dot(n, E), 0., 1.), fr = pow(1. - ne, 5.); vec3 F0 = mix(vec3(k == 33u ? .06 : .04), c, metal), ev = room(R, k == 33u ? 1.25 : rough) * (.35 + .4 * v.amb.x) * occ * mix(1., ao, .9); vec3 sp = v.sunC.rgb * pow(max(dot(n, H), 0.), gl) * (gl + 8.) / 25. * nl * sh + hot;
    if (k == 6u) { float a = clamp(alpha + fr * .6, 0., 1.); vec3 g = ev * (.10 + .8 * fr) + sp * .16; o = vec4(c * dif * alpha / max(a, .02) + g / max(a, .1), a); return; }
    vec3 spec = (F0 + (1. - F0) * fr * (1. - rough) * .8) * ev * (1. - rough * .80) + F0 * sp * mix(1., 1.6, metal);
    if (k == 33u) spec = vec3(.012, .010, .008) + fr * .08;   // the spark in the eye is a thing of its own
    if (k == 29u) { vec3 t =normalize(cross(n, cross(vec3(0, 1, .25), n))); float s = sqrt(max(1. - pow(dot(t, normalize(E + S)), 2.), 0.)); spec = spec * .45 + (c * .8 + .012) * pow(s, 40.) * .8 * (.4 + sh) * ao; }
    vec3 r = c * (1. - metal * .92) * dif + spec + c * em * 3.2 + mix(c, vec3(1), .3) * sheen * pow(1. - ne, 3.) * dif; if (any(isnan(r)) || any(isinf(r))) r = c; o = vec4(max(r, vec3(0)), alpha);
}
