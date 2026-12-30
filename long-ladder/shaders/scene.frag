#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) in vec2 uv;
layout(location = 0) out vec4 o;
// a sunny morning: warm sun, blue sky, light bouncing off pale stone
float h1(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float h2(vec2 p) { return h1(vec3(p, 7.7)); }
float ns(vec3 p) { vec3 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(mix(h1(i), h1(i + vec3(1, 0, 0)), f.x), mix(h1(i + vec3(0, 1, 0)), h1(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(h1(i + vec3(0, 0, 1)), h1(i + vec3(1, 0, 1)), f.x), mix(h1(i + vec3(0, 1, 1)), h1(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
vec3 sky(vec3 r, float ro) { float w = .08 + ro * .7; vec3 c = mix(vec3(.42, .38, .26), vec3(.92, .95, 1.), smoothstep(-w, w, r.y)); return mix(c, vec3(.40, .62, 1.), smoothstep(.1, 1., r.y)); }
float shadowAt(vec3 p, vec3 n) { vec4 q = views[view].svp * vec4(p + n * .02, 1); vec2 t2 = q.xy * .5 + .5; if (any(lessThan(t2, vec2(0))) || any(greaterThan(t2, vec2(1)))) return 1.; float s = 0., t = 1. / 4096.;
    float a = h2(gl_FragCoord.xy) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(t2 + m * k[i] * t * 3.5, q.z - .0012)); return s / 8.; }
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn); if (dot(n, E) < 0.) n = -n; vec3 gn = n; float T = v.misc.x;
    vec3 c = lin(col.rgb); float rough = float(mat.x) / 255., metal = float(mat.y) / 255., em = float(mat.w) / 255.; uint k = mat.z; float ao = col.a, wrap = 0., sheen = 0., px = length(fwidth(wp)) * .7;
    if (k == 6u || k == 50u) { o = vec4(c, col.a); return; }   // marks on the ground
    if (k == 30u) { o = vec4(c * 1.8, 1); return; }
    if (k == 51u) {   // a dot in the middle of a tile
        float d = length(lp.xz), w = fwidth(d); o = vec4(c, col.a * smoothstep(w, -w, d - .085)); return; }
    if (k == 52u) {   // a cross: something is in the way
        vec2 q = abs(lp.xz); float d = max(abs(q.x - q.y) * .707 - .05, max(q.x, q.y) - .27), w = fwidth(d); o = vec4(c, col.a * smoothstep(w, -w, d)); return; }
    if (k == 53u) {   // a soft square
        vec2 q = abs(lp.xz) - .33; float d = length(max(q, 0.)) - .13, w = fwidth(d); o = vec4(c, col.a * (smoothstep(w, -w, d) * .55 + .45 * smoothstep(w, -w, abs(d + .02) - .018))); return; }
    if (k == 54u) { float d = length(lp.xz); o = vec4(c, col.a * smoothstep(.5, .05, d)); return; }
    if (k == 4u) { vec3 q = abs(wn.y) > .6 ? lp.xzy : lp.xyz; float t = ns(q * vec3(4, 50, 50)) * .5 + ns(q * vec3(2.2, 15, 15)) * .5; c *= .80 + .36 * t; }
    else if (k == 41u) { float h = h2(floor(wp.xz + .5)); c *= .93 + .10 * h; c *= .92 + .13 * ns(wp * vec3(9., 9., 9.)) ; c *= .97 + .06 * ns(wp * 60.); }
    else if (k == 40u) { c *= .95 + .08 * ns(wp * 5.) ; c *= .98 + .04 * ns(wp * 46.); }
    else if (k == 44u && lp.y > 1.17 && lp.y < 1.30) {   // the low roofs: rows of clay tiles, each a little different, each row lying over the next
        vec2 q = vec2(wp.x * 4., (wp.z + .5) * 5.); float row = floor(q.y); q.x += mod(row, 2.) * .5; vec2 f = fract(q); float h = h2(floor(q) + 3.), w = fwidth(q.x) + .01, w2 = fwidth(q.y) + .01; c *= .80 + .42 * h; c = mix(c, c * vec3(1.05, 1.25, 1.2), step(.8, h2(floor(q) + 17.)) * .6);
        float round_ = 1. - pow(abs(f.x - .5) * 2., 4.) * .30, lip = smoothstep(0., .16, f.y) * .5 + .5; c *= round_ * mix(lip, 1., .25) * (.92 + .16 * f.y); c *= 1. - .55 * smoothstep(.05 + w, .02, min(f.x, 1. - f.x)); c *= 1. - .35 * smoothstep(.06 + w2, .02, f.y); c *= .92 + .14 * ns(wp * 9.); }
    else if (k == 44u) { c *= .88 + .2 * ns(wp * vec3(7., 7., 7.)); }
    else if (k == 42u) { c *= .70 + .55 * ns(wp * 13.); wrap = .35; }
    else if (k == 45u) { float f = fract(lp.y / .074 + .2), w = fwidth(lp.y) / .074; c = mix(c, lin(vec3(.86, .30, .22)), smoothstep(-w, w, f - .52) * smoothstep(w, -w, f - 1.)); wrap = .2; sheen = .1; }
    else if (k == 27u || k == 35u) { c *= .95 + .1 * ns(lp * 30.); wrap = .2; sheen = .12; }
    else if (k == 28u) wrap = .35;
    else if (k == 29u) { c *= .85 + .3 * ns(vec3(lp.x * 60., lp.y * 9., lp.z * 60.)); }
    else if (k == 60u) {   // grass
        float t = ns(vec3(wp.xz * 1.3, 1.)) * .6 + ns(vec3(wp.xz * 7., 3.)) * .4; c *= .80 + .40 * t; c *= .92 + .16 * ns(vec3(wp.x * 40., wp.z * 14., 1.)); }
    else if (k == 61u) {   // water in the canal
        vec2 q = wp.xz; float a = ns(vec3(q * 3.2 + vec2(T * .25, T * .1), T * .35)), b = ns(vec3(q * 5.1 - vec2(T * .15, T * .22), T * .4 + 9.)); vec2 g = vec2(a - .5, b - .5) * .30; n = normalize(vec3(g.x, 1, g.y)); float ca = 1. - abs(a + b - 1.) * 5.; c = mix(lin(vec3(.13, .50, .62)), lin(vec3(.30, .72, .78)), a * .7); c += vec3(.35, .45, .42) * smoothstep(.72, 1., ca) * .5; rough = .06; }
    vec3 S = v.sun.xyz; float ndl = dot(n, S), sh = ndl > -wrap ? shadowAt(wp, gn) : 0., up = n.y * .5 + .5, aod = mix(1., ao, .9);
    vec3 amb = mix(vec3(.40, .36, .28), vec3(.50, .60, .78), up) * v.amb.x * aod, dif = v.sunC.rgb * max((ndl + wrap) / (1. + wrap), 0.) * sh * mix(.6, 1., ao) + amb;
    vec3 H = normalize(E + S), R = reflect(-E, n); float gl = 4. + 900. * pow(1. - rough, 3.), ne = clamp(dot(n, E), 0., 1.), fr = pow(1. - ne, 5.); vec3 F0 = mix(vec3(.04), c, metal), sp = v.sunC.rgb * pow(max(dot(n, H), 0.), gl) * (gl + 8.) / 25. * max(ndl, 0.) * sh;
    vec3 spec = (F0 + (1. - F0) * fr * (1. - rough) * .8) * sky(R, rough) * (1. - rough * .85) * ao + F0 * sp;
    vec3 r = c * (1. - metal * .9) * dif + spec + c * em * 1.5 + mix(c, vec3(1), .3) * sheen * pow(1. - ne, 3.) * dif;
    float far = smoothstep(14., 34., length(wp.xz - v.misc.yz)); r = mix(r, vec3(.62, .78, .92), far * .85); o = vec4(max(r, vec3(0)), 1);
}
