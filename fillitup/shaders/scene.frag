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
vec3 sky(vec3 d, float eve) { float h = clamp(d.y, 0., 1.); vec3 day = mix(vec3(.95, .86, .70), vec3(.30, .52, .80), pow(h, .5)), dusk = mix(vec3(1.05, .52, .26), vec3(.14, .17, .36), pow(h, .42)); vec3 c = mix(day, dusk, eve);
    vec2 q = d.xz / (d.y + .16); float n = fbm(vec3(q * 1.3, 2.)); float cl = smoothstep(.50, .72, n) * smoothstep(.0, .12, d.y); return mix(c, mix(vec3(1.05, 1., .93), vec3(1.0, .56, .42), eve), cl * .75); }
float shadowAt(vec3 p, vec3 n) { vec4 q = views[view].svp * vec4(p + n * .06, 1); vec2 uv = q.xy * .5 + .5; if (any(lessThan(uv, vec2(0))) || any(greaterThan(uv, vec2(1)))) return 1.; float s = 0., t = 1.3 / 4096.;
    float a = h2(gl_FragCoord.xy) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(uv + m * k[i] * t * 1.7, q.z - .0004)); return s / 8.; }
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn); if (dot(n, E) < 0.) n = -n; float eve = v.misc.z;
    vec3 c = pow(col.rgb, vec3(2.2)); float rough = float(mat.x) / 255., metal = float(mat.y) / 255., em = float(mat.w) / 255.; uint k = mat.z; float alpha = col.a; float px = length(fwidth(wp));
    if (k == 30u) { o = vec4(c * 1.4, alpha); return; }
    if (k == 43u) { o = vec4(sky(normalize(wp - v.eye.xyz), eve), 1); return; }
    if (k == 4u) { float t = ns(lp * vec3(2, 9, 9)) * .6 + ns(lp * vec3(5, 4, 5)) * .4; c *= .72 + .5 * t; }
    else if (k == 20u) { float t = fbm(wp * .35); c *= .80 + .32 * t; c *= .93 + .12 * ns(wp * 5.); vec2 g = abs(fract(wp.xz / 26. + .5) - .5) * 26.; c *= mix(.72, 1., smoothstep(0., .18 + px, min(g.x, g.y))); }
    else if (k == 21u) { float r = floor(wp.x * .55), q = wp.z / 14. + h2(vec2(r, 1.)); float id = h2(vec2(r, floor(q))); c *= .74 + .40 * id; c *= .88 + .2 * ns(vec3(wp.x * 6., wp.z * .5, id * 9.)); vec2 g = vec2(abs(fract(wp.x * .55 + .5) - .5) / .55, abs(fract(q + .5) - .5) * 14.); c *= mix(.5, 1., smoothstep(0., .07 + px, min(g.x, g.y))); }
    else if (k == 24u) { float t = fbm(vec3(wp.xz * .06, 1.)), b = ns(vec3(wp.xz * vec2(3.1, 2.3), 3.)); c *= (.62 + .6 * t) * mix(1., .70 + .55 * b, exp(-px * 1.6)); n = normalize(n + (vec3(b, .5, ns(vec3(wp.zx * 2.7, 8.))) - .5) * .5 * exp(-px * 1.6)); }
    else if (k == 25u) { vec2 q = wp.xz / vec2(5., 3.6); q.x += mod(floor(q.y), 2.) * .5; float t = h2(floor(q)); c *= .78 + .3 * t; c *= .9 + .2 * ns(wp * 2.); vec2 g = abs(fract(q + .5) - .5) * vec2(5., 3.6); c *= mix(.55, 1., smoothstep(.02, .16 + px, min(g.x, g.y))); }
    else if (k == 40u) { // paper: fibers, soft creases, and the grid printed inside
        float iu = mod(ix, 16.), iv = mod(floor(ix / 16.), 16.), dr = floor(ix / 256.); vec3 q = vec3(lp.xy + vec2(iu, iv), dr * 3.7); float t = fbm(q * 2.3); c *= .84 + .3 * t; c *= .95 + .10 * ns(q * vec3(38., 9., 1.)); vec3 g = vec3(ns(q * 1.7), ns(q * 1.7 + 9.), ns(q * 1.7 + 21.)) - .5; n = normalize(n + g * .34);
        vec2 e = .5 - abs(lp.xy); float w = fwidth(lp.x) + fwidth(lp.y); c *= mix(.62, 1., smoothstep(.012, .03 + w, min(e.x, e.y))); rough = .95; }
    else if (k == 41u) { float r = abs(fract(wp.x * .8) - .5); c *= .75 + .5 * smoothstep(.12, .2 + px, r); c *= .86 + .3 * ns(wp * vec3(3., 3., 1.2)); }
    else if (k == 42u) { float y = fract(wp.y / 1.7); c *= .90 + .1 * ns(wp * vec3(.6, 4., .6)); c *= mix(.62, 1., smoothstep(0., .09 + px * .5, y)); n = normalize(n + vec3(0, -.18, 0)); }
    else if (k == 44u) { float t = ns(lp * 9. + 3.); c *= .68 + .6 * t; n = normalize(n + (vec3(ns(lp * 7.), ns(lp * 7. + 7.), ns(lp * 7. + 13.)) - .5) * .5); }
    else if (k == 45u) { vec2 q = vec2(wp.x, wp.y) / 1.6; float t = h2(floor(q)); c *= .88 + .16 * t; vec2 g = abs(fract(q + .5) - .5) * 1.6; c *= mix(.72, 1., smoothstep(.0, .06 + px, min(g.x, g.y))); }
    else if (k == 46u) { vec2 q = vec2(lp.x / 2.4, lp.z / 1.6); q.x += mod(floor(q.y), 2.) * .5; float t = h2(floor(q)); c *= .74 + .46 * t; c *= mix(.6, 1., smoothstep(0., .16, fract(q.y))); }
    else if (k == 47u) { float t = fbm(lp * 5.); c = mix(c, vec3(.86, .93, .97), smoothstep(.50, .78, t) * .5); }
    else if (k == 48u) { vec3 q = normalize(lp - vec3(.5)); float a = atan(q.x, q.z) * 5.5 / 3.14159 + (ns(q * 7.) - .5) * 1.0 + (ns(q * 19.) - .5) * .4; float s = smoothstep(.10, .26, abs(fract(a) - .5)); c = mix(vec3(.022, .10, .030), vec3(.17, .40, .10), s); }
    else if (k == 49u) { float t = fbm(lp * 6.); c *= .72 + .55 * t; c *= .9 + .2 * ns(lp * 40.); }
    else if (k == 50u) { c *= .82 + .34 * fbm(lp * 8.); }
    bool studio = flag == 2u, inside = !studio && wp.z < -72.7 && wp.x > 5. && wp.x < 55. && wp.y > -7. && wp.y < 21.; vec3 S = v.sun.xyz; float sh = studio || inside ? 1. : shadowAt(wp, normalize(wn) * sign(dot(wn, S) + 1e-5)); float nl = max(dot(n, S), 0.); if (k == 44u || k == 24u) nl = max((dot(n, S) + .3) / 1.3, 0.); if (inside) nl = 0.;
    float up = n.y * .5 + .5; vec3 am = mix(mix(vec3(.46, .40, .32), vec3(.30, .20, .20), eve), mix(vec3(.72, .84, 1.0), vec3(.42, .44, .70), eve), up); if (studio) am = vec3(.8); vec3 dif = v.sunC.rgb * nl * sh + am * v.amb.x; vec3 pl = vec3(0);
    if (inside) dif = vec3(.20, .165, .125) * (.6 + .4 * up);
    if (!studio) { vec3 d = vec3(27., 11.5, -96.) - wp; float r2 = dot(d, d); if (inside) dif += vec3(1.0, .74, .44) * 3.0 * (max(dot(n, normalize(d)), 0.) * .8 + .2) * (120. / (90. + r2)); d = vec3(30.4, 8., -69.) - wp; r2 = dot(d, d); if (!inside) dif += vec3(1.0, .62, .28) * (.25 + .9 * eve) * (max(dot(n, normalize(d)), 0.) * .8 + .2) * (40. / (40. + r2)); }
    vec3 R = reflect(-E, n), H = normalize(E + S); float fr = pow(1. - clamp(dot(n, E), 0., 1.), 5.), gl = 2. + 900. * pow(1. - rough, 4.), sp = pow(max(dot(n, H), 0.), gl) * (gl + 8.) / 25. * nl * sh; vec3 F0 = mix(vec3(.04), c, metal);
    vec3 ev = inside ? vec3(.34, .27, .2) * (.5 + .8 * max(R.y, 0.)) : studio ? mix(vec3(.3), vec3(1.), smoothstep(-.2, .7, R.y)) : R.y > 0. ? sky(R, eve) * .9 : vec3(.24, .22, .17) * mix(1., .6, eve);
    if (k == 6u) { float a = clamp(alpha + fr * .5, 0., 1.); vec3 g = ev * (.05 + .7 * fr) + pow(max(dot(n, H), 0.), 300.) * 2.5 * sh; o = vec4(c * dif * alpha / max(a, .02) + g / max(a, .1), a); return; }
    vec3 spec = (F0 + (1. - F0) * fr * (1. - rough) * .8) * ev * (1. - rough * .75) + F0 * sp * v.sunC.rgb * mix(1., 3., metal);
    vec3 r = c * (1. - metal * .92) * dif + spec + c * em * 2.6; if (!studio && !inside) { float ds = length(v.eye.xyz - wp); r = mix(r, sky(normalize(vec3(-E.x, .03, -E.z)), eve), 1. - exp(-max(ds - 90., 0.) * .0022)); }
    if (any(isnan(r)) || any(isinf(r))) r = c; o = vec4(max(r, vec3(0)), alpha);
}
