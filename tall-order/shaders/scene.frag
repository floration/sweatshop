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
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
vec3 dusk(vec3 d) { float h = clamp(d.y, 0., 1.); vec3 c = mix(vec3(.95, .42, .16), vec3(.36, .16, .30), smoothstep(0., .25, h)); return mix(c, vec3(.05, .06, .16), smoothstep(.15, .8, h)); }
// what a shiny thing mirrors: brown floor, warm walls, a bright ceiling with a lamp here and there
vec3 room(vec3 r) { vec3 c = mix(vec3(.20, .10, .05), vec3(.46, .29, .15), smoothstep(-.5, .3, r.y)); c = mix(c, vec3(.75, .60, .42), smoothstep(.2, .8, r.y)); vec2 g = abs(fract(r.xz / max(abs(r.y), .15) * .8) - .5); return c + vec3(2.6, 1.9, 1.1) * smoothstep(.20, .05, length(g)) * smoothstep(.15, .4, r.y); }
float shadowAt(vec3 p, vec3 n) { vec4 q = views[view].svp * vec4(p + n * .012, 1); vec2 uv = q.xy * .5 + .5; if (any(lessThan(uv, vec2(0))) || any(greaterThan(uv, vec2(1)))) return 1.; float s = 0., t = 1. / 4096.;
    float a = h2(gl_FragCoord.xy) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(uv + m * k[i] * t * 5.5, q.z - .0007)); return s / 8.; }
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn); if (dot(n, E) < 0.) n = -n; vec3 gn = n;
    vec3 c = lin(col.rgb); float rough = float(mat.x) / 255., metal = float(mat.y) / 255., em = float(mat.w) / 255.; uint k = mat.z; float alpha = col.a; float px = length(fwidth(wp));
    if (k == 30u) { o = vec4(c * 1.6, alpha); return; }
    if (k == 43u) { o = vec4(dusk(normalize(vec3(lp.x, max(lp.y, 0.), lp.z))) * .8, 1); return; }
    if (k == 45u) { vec2 q = vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y) / vec2(1.1, 1.5), g = abs(fract(q) - .5); float lit = step(.52, h2(floor(q) + 3.)); c = mix(c * .10, vec3(1.0, .60, .22) * (.4 + h2(floor(q))), lit * step(max(g.x, g.y), .27)); o = vec4(c, 1); return; }
    if (k == 4u) { float t = ns(lp * vec3(3, 40, 40)) * .5 + ns(lp * vec3(9, 9, 9)) * .5; c *= .70 + .55 * t; }
    else if (k == 20u) {   // linoleum: two colors in a checkerboard, marbled, with the shine worn off along the paths
        vec2 q = wp.xz / .60; vec2 id = floor(q); float ck = mod(id.x + id.y, 2.); vec3 a = lin(vec3(.93, .83, .64)), b = lin(vec3(.62, .29, .17)); c = mix(a, b, ck); float m = fbm(vec3(q * 2.6 + h2(id) * 40., 1.)); c *= .74 + .5 * m; c *= .93 + .12 * h2(id + 9.); vec2 g = abs(fract(q + .5) - .5) * .60; c *= mix(.62, 1., smoothstep(0., .006 + px, min(g.x, g.y))); rough = .32 + .35 * fbm(wp * 1.7); }
    else if (k == 21u) {   // wood paneling
        float a = abs(wn.x) > .5 ? wp.z : wp.x, r = floor(a / .16); float t = ns(vec3(a * 60., wp.y * 2.2, r * 7.)) * .5 + ns(vec3(a * 18., wp.y * .9, r * 3.)) * .5; c *= (.62 + .62 * t) * (.84 + .3 * h2(vec2(r, 2.))); float g = abs(fract(a / .16 + .5) - .5) * .16; c *= mix(.40, 1., smoothstep(0., .008 + px, g)); }
    else if (k == 22u) {   // wallpaper: rounded squares inside each other, every second one upside down
        vec2 q = vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y) / .56; vec2 id = floor(q), f2 = fract(q) - .5; float fl = mod(id.x + id.y, 2.); f2.y += (fl - .5) * .16; vec2 d = abs(f2) - .16; float r = length(max(d, 0.)) + min(max(d.x, d.y), 0.); float w = px / .56 + .004;
        vec3 A = lin(vec3(.94, .84, .64)), B = lin(vec3(.88, .52, .16)), C = lin(vec3(.70, .27, .10)), D = lin(vec3(.36, .17, .09)); c = A; c = mix(c, B, smoothstep(w, -w, r - .20)); c = mix(c, C, smoothstep(w, -w, r - .11)); c = mix(c, fl > .5 ? D : A, smoothstep(w, -w, r - .02)); c = mix(c, B, smoothstep(w, -w, r + .07)); c *= .90 + .12 * ns(wp * 40.); c *= .86 + .2 * fbm(wp * .8); rough = .9; }
    else if (k == 23u) { vec2 q = (abs(wn.y) > .5 ? wp.xz : vec2(abs(wn.x) > .5 ? wp.z : wp.x, wp.y)) / vec2(.20, .20); c *= .90 + .14 * h2(floor(q)); vec2 g = abs(fract(q + .5) - .5) * .20; float e = smoothstep(0., .006 + px, min(g.x, g.y)); c *= mix(.62, 1., e); rough = mix(.9, .25, e); }
    else if (k == 24u) { vec3 q = floor(lp * 90.); float t = h1(q); c = t > .90 ? c * .55 : t < .08 ? min(c * 1.5, vec3(1)) : c; c *= .94 + .1 * ns(lp * 14.); }
    else if (k == 25u) { float t = ns(lp * 110.) * .5 + ns(lp * 14.) * .5; c *= .86 + .24 * t; n = normalize(n + (vec3(ns(lp * 120.), ns(lp * 120. + 7.), ns(lp * 120. + 13.)) - .5) * .10); }
    else if (k == 26u) { vec2 q = wp.xz / .62; vec2 g = abs(fract(q + .5) - .5) * .62; c *= .92 + .1 * h2(floor(q)); c *= .86 + .2 * step(.25, h2(floor(wp.xz * 70.))); c *= mix(.55, 1., smoothstep(.004, .012 + px, min(g.x, g.y))); }
    else if (k == 27u) { float t = sin(lp.x * 420.) * sin(lp.y * 420.) * .5 + .5; c *= mix(.90, 1.04, mix(t, .5, clamp(px * 60., 0., 1.))); c *= .88 + .2 * ns(lp * 11.); rough = .95; }
    else if (k == 28u) { c *= .95 + .08 * ns(lp * 18.); }
    else if (k == 29u) { float t = ns(lp * vec3(70., 14., 70.)); c *= .62 + .7 * t; n = normalize(n + (vec3(ns(lp * vec3(80., 9., 80.)), .5, ns(lp * vec3(80., 9., 80.) + 5.)) - .5) * .55); }
    else if (k == 31u) { float t = step(.93, h1(floor(lp * 260.))); c *= 1. - .30 * t; c *= .95 + .07 * ns(lp * 30.); }
    else if (k == 32u) { c *= .72 + .5 * fbm(lp * 60.); }
    vec3 S = v.sun.xyz; float nl = max(dot(n, S), 0.), sh = nl > 0. ? shadowAt(wp, gn) : 0.; float up = n.y * .5 + .5; bool skin = k == 28u;
    vec3 dif = v.sunC.rgb * (skin ? max((dot(n, S) + .35) / 1.35, 0.) * mix(.45, 1., sh) : nl * sh) + mix(vec3(.24, .13, .08), vec3(.50, .40, .32), up) * v.amb.x; vec3 R = reflect(-E, n); vec3 hot = vec3(0); float gl = 4. + 700. * pow(1. - rough, 3.);
    int m = int(lm[0].x); for (int i = 0; i < m; i++) { vec4 L = lm[1 + i * 2]; vec3 d = L.xyz - wp; float r2 = dot(d, d); d *= inversesqrt(r2); float at = 1. / (.35 + r2) * smoothstep(L.w * L.w, 0., r2); float q = dot(n, d); q = skin ? max((q + .4) / 1.4, 0.) : max(q, 0.); vec3 lc = lm[2 + i * 2].rgb * at; dif += lc * q; hot += lc * pow(max(dot(R, d), 0.), gl) * (gl + 2.) * .06 * step(.001, q); }
    float occ = clamp(.45 + wp.y * 1.1, .45, 1.); if (gn.y > .9 && wp.y < .02) occ = 1.; dif *= occ;
    vec3 H = normalize(E + S); float fr = pow(1. - clamp(dot(n, E), 0., 1.), 5.); vec3 F0 = mix(vec3(.04), c, metal), ev = room(R) * (.35 + .4 * v.amb.x) * occ; vec3 sp = v.sunC.rgb * pow(max(dot(n, H), 0.), gl) * (gl + 8.) / 25. * nl * sh + hot;
    if (k == 6u) { float a = clamp(alpha + fr * .6, 0., 1.); vec3 g = ev * (.10 + .8 * fr) + sp * .16; o = vec4(c * dif * alpha / max(a, .02) + g / max(a, .1), a); return; }
    vec3 spec = (F0 + (1. - F0) * fr * (1. - rough) * .7) * ev * (1. - rough * .85) + F0 * sp * mix(1., 1.6, metal);
    vec3 r = c * (1. - metal * .9) * dif + spec + c * em * 3.2; if (any(isnan(r)) || any(isinf(r))) r = c; o = vec4(max(r, vec3(0)), alpha);
}
