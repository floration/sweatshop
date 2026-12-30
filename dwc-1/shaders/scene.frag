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
// what a shiny thing mirrors: gray floor, green and cream walls, a dark roof with rows of lamps
vec3 room(vec3 r, float ro) { float w = .06 + ro * .8; vec3 c = mix(vec3(.10, .10, .095), vec3(.17, .17, .16), smoothstep(-.8, -.2, r.y)); c = mix(c, vec3(.42, .46, .40), smoothstep(-w, w, r.y + .02)); c = mix(c, vec3(.40, .46, .48), smoothstep(.35 - w, .35 + w, r.y)); vec2 g = abs(fract(r.xz / max(abs(r.y), .15) * .8) - .5); return c + vec3(3.0, 3.1, 2.9) * smoothstep(.16 + ro * .3, .10, length(g)) * smoothstep(.15, .4, r.y) * (1. - ro * .8); }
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
    if (k == 47u) { o = vec4(c * 4.5, 1); return; }
    if (k == 43u) { float d = fbm(wp * vec3(1.3, .6, 1.3)), y = smoothstep(3.6, 5.6, wp.y); o = vec4(mix(vec3(.62, .66, .58), vec3(.80, .92, .98), y) * (.62 + .75 * d) * mix(.55, 1., smoothstep(.0, .5, ns(vec3(wp.x * 9., wp.y * 1.2, 2.)))), 1); return; }   // dirty glass with daylight behind it
    if (k == 46u) { float f = clamp(dot(n, E), 0., 1.), t = fbm(wp * 6. + vec3(0, -v.misc.x * .5, 0)); o = vec4(c * (.45 + .35 * n.y + .3 * t), clamp(col.a * pow(f, 1.6) * smoothstep(.12, .75, t) * 1.7, 0., .92)); return; }   // smoke
    vec2 T = dot(uv, uv) > 0. ? uv : vec2(lp.x + lp.z * .4, lp.y - lp.z * .3);
    if (k == 4u) { vec3 q = abs(wn.y) > .6 ? lp.xzy : lp.xyz; float t = ns(q * vec3(5, 60, 60)) * .5 + ns(q * vec3(2.2, 15, 15)) * .5; c *= .66 + .62 * t; rough += .10 * t - .05; }
    else if (k == 20u) {   // concrete, painted long ago: slabs, stains, tire marks, yellow lines worn down where people walk
        vec2 p = wp.xz; float m = fbm(vec3(p * .9, 1.)), f = fbm(vec3(p * 7., 4.)), g = ns(vec3(p * 90., 2.)); c = mix(vec3(.17, .18, .17), vec3(.30, .31, .29), m * .9 + f * .35 - .12) * (.93 + .14 * g * fine + .07 * (1. - fine));
        vec2 s = abs(fract(p / 3. + .5) - .5) * 3.; c *= mix(.45, 1., smoothstep(.004, .012 + px, min(s.x, s.y))); rough = .42 + .4 * f;
        float wear = smoothstep(.34, .50, fbm(vec3(p * 5., 8.)) + .10), y = max(max(1. - smoothstep(.045, .050 + px, abs(p.y + 2.35)), 1. - smoothstep(.045, .050 + px, abs(p.y + 3.75))), (1. - smoothstep(.045, .050 + px, abs(p.y + 8.6)))); vec2 b = abs(p - vec2(.2, .78)) - vec2(3.0, 1.95); float bd = abs(max(b.x, b.y)); y = max(y, 1. - smoothstep(.035, .040 + px, bd)); c = mix(c, vec3(.80, .52, .05), y * wear * .9);
        float tr = 0.; for (int i = 0; i < 2; i++) { float z = -3.0 + (float(i) - .5) * .94 + .06 * sin(p.x * .5); tr = max(tr, 1. - smoothstep(.05, .10, abs(p.y - z))); } c *= 1. - .38 * tr * (.4 + .6 * step(.3, fract(p.x * 9.)) * fine) * smoothstep(.35, .6, fbm(vec3(p.x * .8, p.y * 6., 6.)));
        float oil = smoothstep(.60, .66, fbm(vec3(p * 1.3 + 11., 9.))); c = mix(c, c * .28, oil * .8); rough = mix(rough, .16, oil); }
    else if (k == 21u) {   // corrugated steel sheet, seams and rust runs
        float a = abs(wn.y) > .5 ? wp.x : abs(wn.x) > .5 ? wp.z : wp.x, b = abs(wn.y) > .5 ? wp.z : wp.y, t = a / .11 * 6.2832, z = clamp(1.3 - px * 28., 0., 1.); vec3 al = abs(wn.x) > .5 ? vec3(0, 0, 1) : vec3(1, 0, 0); n = normalize(n + al * cos(t) * .62 * z); c = c * vec3(.50, .56, .54) * (.86 + .14 * sin(t) * z); float r = smoothstep(.52, .72, fbm(vec3(a * 3.2, b * .55, 3.)) + .10 * smoothstep(.5, 0., fract(b / 2.05))); c = mix(c, vec3(.20, .085, .035) * (.6 + .8 * ns(wp * 30.)), r * .75); c *= mix(.6, 1., smoothstep(0., .012 + px, abs(fract(b / 2.05 + .5) - .5) * 2.05)); rough = .5 + .3 * r; metal = 0.; }
    else if (k == 22u) {   // painted brick: green below, cream above, a dark line between
        vec2 q = vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y) / vec2(.25, .085); q.x += .5 * mod(floor(q.y), 2.); vec2 id = floor(q), g = abs(fract(q) - .5); float e = min((.5 - g.x) * .25, (.5 - g.y) * .085), z = clamp(1.4 - px * 70., 0., 1.); c = mix(vec3(.62, .60, .47), vec3(.10, .24, .18), 1. - smoothstep(1.28, 1.285 + px, wp.y)); c = mix(c, vec3(.05, .06, .055), 1. - smoothstep(.030, .032 + px, abs(wp.y - 1.30))); c *= .90 + .16 * h2(id) * z; c *= mix(1., mix(.62, 1., smoothstep(.002, .008, e)), z);
        float ch = smoothstep(.66, .69, fbm(vec3(q * 1.1, 5.))); c = mix(c, vec3(.36, .15, .09), ch * .8); c *= .72 + .42 * fbm(vec3(wp.xz * 1.2, wp.y * .5).xzy) + .10 * smoothstep(0., .6, wp.y) - .08; rough = .55; }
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
    else if (k == 40u) {   // machine paint: chipped to the primer and the steel, greasy in the corners
        float t = fbm(lp * 13.), u = fbm(lp * 34. + 3.); float ch = smoothstep(.680, .700, t * .55 + u * .52); c *= .86 + .22 * fbm(lp * 4.); c = mix(c, c * vec3(.42, .36, .30), smoothstep(.50, .75, fbm(lp * vec3(5., 2.2, 5.) + 7.)) * .55 + (1. - ao) * .35); vec3 st = mix(vec3(.30, .11, .045), vec3(.36, .37, .37), smoothstep(.5, .6, u)); c = mix(c, st, ch); rough = mix(rough + .12 * t, .55, ch); }
    else if (k == 41u) { float q = fract((wp.x + wp.y + wp.z) / .11), w2 = px / .11 + .01; float s = smoothstep(.5 - w2, .5 + w2, abs(q - .5) * 2.); c = mix(vec3(.80, .50, .02), vec3(.018), s); c *= .75 + .4 * fbm(lp * 18.); c = mix(c, vec3(.33), smoothstep(.62, .66, fbm(lp * 30.)) * .7); }
    else if (k == 42u) {   // the belt, moving: worn rubber with a seam now and then
        float a = wp.x - (wp.z > -3. ? v.misc.y : v.misc.z); float t = fbm(vec3(a * 5., wp.z * 5., 1.)), r = fract(a / .05); c = vec3(.030, .031, .030) * (.7 + .9 * t); c *= mix(1., .72 + .4 * smoothstep(.1, .3, abs(r - .5)), clamp(1.3 - px * 90., 0., 1.)); c = mix(c, vec3(.10, .095, .08), smoothstep(.55, .75, fbm(vec3(a * 2., wp.z * 11., 6.))) * .7); float sm = abs(fract(a / 2.4) - .5) * 2.4; c = mix(c, vec3(.16, .15, .13), 1. - smoothstep(.014, .018 + px, sm)); rough = .72; }
    else if (k == 44u) { float t = ns(lp * vec3(220., 4., 220.)); c *= .86 + .16 * fbm(lp * 9.) + .06 * t * fine; }
    bool skin = k == 28u; if (skin) wrap = .38; rough = clamp(rough, .05, 1.);
    vec3 S = v.sun.xyz; float ndl = dot(n, S), nl = max(ndl, 0.), sh = ndl > -wrap ? shadowAt(wp, gn) : 0.; float up = n.y * .5 + .5, aod = mix(1., ao, .85);
    vec3 amb = mix(vec3(.17, .17, .155), vec3(.42, .46, .45), up) * v.amb.x; if (skin) amb *= mix(vec3(1.10, .98, .93), vec3(1), ao); vec3 dif = v.sunC.rgb * max((ndl + wrap) / (1. + wrap), 0.) * (wrap > .3 ? mix(vec3(.42, .22, .16), vec3(1), sh) : vec3(sh)) * mix(.55, 1., ao) + amb * aod * aod;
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
