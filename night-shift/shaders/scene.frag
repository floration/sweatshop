#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) flat in vec2 org; layout(location = 6) flat in float ix;
layout(location = 0) out vec4 o;
// OPERAND's surfaces (one plain color, soft blotchy grain; paint, bare metal, glass, glow) under a night sky: one weak moon that casts the shadows,
// a few real lamps near the camera, and a lamp over every street crossing. Two more materials: wet asphalt and ice.
float hash(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float noise(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3. - 2. * f);
    return mix(mix(mix(hash(i), hash(i + vec3(1, 0, 0)), f.x), mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), f.x), mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
float shadowAt(vec3 p, vec3 n) {
    float w = views[view].misc.z; vec4 q = views[view].svp * vec4(p + n * .0016 * w, 1); vec2 t2 = q.xy * .5 + .5; if (any(lessThan(t2, vec2(0))) || any(greaterThan(t2, vec2(1)))) return 1.; float s = 0., t = 1. / 4096.;
    float a = hash(vec3(gl_FragCoord.xy, 7.7)) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    float soft = mix(2.0, 9.0, views[view].misc.y); for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(t2 + m * k[i] * t * soft, q.z - .0009)); return s / 8.;
}
struct Sum { vec3 d, s; };
void lamp(inout Sum u, vec3 at, float reach, vec3 c, vec3 n, vec3 E, float gloss) {
    vec3 v = at - wp; float d2 = dot(v, v), r = reach * reach; if (d2 > r) return; float d = sqrt(d2); v /= max(d, 1e-3); float k = 1. - d2 / r; k = k * k / (1. + d2 * 7. / r);
    u.d += c * k * (max(dot(n, v), 0.) * .85 + .15); if (gloss > 0.) u.s += c * k * pow(max(dot(n, normalize(v + E)), 0.), gloss);
}
Sum lampsAt(vec3 n, vec3 E, float gloss) {
    Sum u; u.d = u.s = vec3(0); int N = int(lm[0].x); for (int i = 0; i < N; i++) lamp(u, lm[1 + i * 2].xyz, lm[1 + i * 2].w, lm[2 + i * 2].rgb, n, E, gloss);
    vec4 g = lm[100], e = lm[101]; vec2 q = (wp.xz - g.xy) / g.zw, b = floor(q);   // the four crossings round this point
    for (int k = 0; k < 4; k++) { vec2 c = b + vec2(k & 1, k >> 1); if (c.x < 0. || c.y < 0. || c.x > e.x || c.y > e.y) continue; float l = lm[102 + int(c.y * (e.x + 1.) + c.x)].x; if (l > .01) lamp(u, vec3(g.x + c.x * g.z, e.w, g.y + c.y * g.w), 13.5, vec3(1., .66, .32) * 1.9 * l, n, E, gloss); }
    return u;
}
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn), S = v.sun.xyz; if (dot(n, E) < 0.) n = -n; vec3 gn = n, c = lin(col.rgb); uint k = mat.z; float T = v.misc.x, in1 = v.misc.y;
    // ---- flat marks and lights
    if (k == 50u) { float d = length(lp.xz) * 2.; o = vec4(c * ix, col.a * pow(max(1. - d, 0.), 2.)); return; }   // a pool of light, or a puff
    if (k == 51u) { vec2 q = abs(lp.xz); float d = max(q.x, q.y), w = fwidth(d), l = min(q.x, q.y); o = vec4(c * ix, col.a * smoothstep(w, -w, abs(d - .40) - .035) * smoothstep(.19, .21, l)); return; }   // four corners painted on the floor
    if (k == 52u) { vec2 q = abs(lp.xz); float d = max(abs(q.x - q.y) * .707 - .045, max(q.x, q.y) - .26), w = fwidth(d); o = vec4(c * ix, col.a * smoothstep(w, -w, d)); return; }   // a chalk cross
    if (k == 53u) { vec2 q = abs(lp.xz); float d = max(q.x, q.y) - .47, w = fwidth(d); o = vec4(c * ix, col.a * smoothstep(w, -w, d) * (.35 + .65 * smoothstep(-.10, 0., d))); return; }   // a tile lit up
    if (k == 54u) { float d = abs(length(lp.xz) - .40) - .03, w = fwidth(d); o = vec4(c * ix, col.a * smoothstep(w, -w, d)); return; }   // a ring
    if (k == 73u) { o = vec4(c * 2.6 * ix, 1); return; }   // glows
    if (k == 74u) {   // a window. ix: how many of them are lit
        float h = hash(vec3(org * .37, float(mat.y) * 1.7)), h2 = hash(vec3(org.yx * .53, float(mat.y) * 2.3)); float lit = smoothstep(h - .02, h + .02, ix * 1.02 - .01); vec3 w = mix(vec3(1., .60, .24), vec3(1., .82, .55), h2) * (.7 + .8 * h2); float mv = fract(h2 * 7.); if (mv < .06) w = vec3(.45, .65, 1.) * (.7 + .3 * noise(vec3(T * 3., h * 90., 0.)));
        vec3 R = reflect(-E, n); o = vec4(mix(vec3(.010, .015, .024) + vec3(.03, .045, .07) * smoothstep(.0, .9, R.y), w * 1.15, lit), 1); return;
    }
    // ---- everything that is lit from outside
    vec3 sc = v.sunC.rgb; float wide = max(length(dFdx(wp)), length(dFdy(wp))), f1 = 1. - smoothstep(.10, .35, wide), f2 = 1. - smoothstep(.03, .10, wide), grain = noise(wp * 3.1) * .6 * f1 + .3 * (1. - f1) + noise(wp * 11.) * .4 * f2 + .2 * (1. - f2), gloss = 0., wet = 0.;
    float big = noise(wp * .35);
    if (k == 76u) {   // wet asphalt: dark, with puddles that hold the lights
        wet = smoothstep(.42, .66, noise(vec3(wp.x * .55, 0., wp.z * .55)) * .7 + noise(vec3(wp.x * 1.7, 3., wp.z * 1.7)) * .3); c *= mix(.85 + .30 * grain, .72, wet); vec3 q = wp * 2.3; float h0 = noise(q); n = normalize(n - (vec3(noise(q + vec3(.2, 0, 0)), h0, noise(q + vec3(0, 0, .2))) - h0) * mix(.55, .10, wet)); gloss = mix(16., 70., wet);
    } else if (k == 77u) {   // ice: pale, with cracks under the surface
        vec2 g = abs(lp.xz); vec3 q = wp * 1.35 + 5.; float a = abs(noise(q) - .5), b = abs(noise(q * 2.3 + 9.) - .5); float crack = smoothstep(.022, .0, a) * .8 + smoothstep(.020, .0, b) * .4; c *= .74 + .30 * noise(wp * vec3(.9, 1., 2.2)) + .5 * crack; c *= 1. - .30 * smoothstep(.470, .495, max(g.x, g.y)); gloss = 90.; n = normalize(n + (vec3(noise(wp * 5.), 0., noise(wp * 5. + 7.)) - .5) * vec3(.10, 0., .10)); wet = .75;
    } else if (k == 78u) {   // a floor of tiles
        vec2 g = abs(lp.xz); float w = fwidth(lp.x) + 1e-5; c *= (.86 + .26 * grain) * (.93 + .14 * hash(vec3(org, 1.))); c *= 1. - .55 * smoothstep(.480 - w, .492, max(g.x, g.y)); gloss = 20.; wet = .10;
    } else { if (k != 72u) c *= .86 + .26 * grain; c *= .94 + .12 * big; gloss = k == 71u ? 46. : k == 72u ? 160. : 24.; }
    float sk = dot(gn, S) > 0. ? shadowAt(wp, gn) : 0., fr = pow(1. - max(dot(n, E), 0.), 4.); vec3 l = sc * max(dot(n, S), 0.) * sk + v.amb.rgb * (.62 + .38 * n.y); Sum u = lampsAt(n, E, gloss); vec3 R = reflect(-E, n), H = normalize(S + E); float sp = dot(gn, S) > 0. ? max(dot(n, H), 0.) : 0.;
    vec3 env = v.amb.rgb * (.5 + 1.2 * smoothstep(-.2, .8, R.y)), r;
    if (k == 72u) r = c * (l + u.d) * .5 + env * (.5 + fr) + sc * pow(sp, 180.) * 2. * sk + u.s * 1.4;
    else if (k == 71u) r = c * (l + u.d) * .70 + c * env * (1. + fr) + c * (sc * pow(sp, 40.) * 1.2 * sk + u.s * 1.5);
    else r = c * (l + u.d) + env * fr * .15 + (sc * pow(sp, 24.) * .25 * sk + u.s) * (wet > 0. ? mix(.10, .75, wet) : .05);
    r += c * mat.w / 255.; o = vec4(max(r, vec3(0)), 1);
}
