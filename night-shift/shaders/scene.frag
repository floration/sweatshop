#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) flat in vec2 org; layout(location = 6) flat in float ix;
layout(location = 7) in vec3 op; layout(location = 8) in vec3 on; layout(location = 9) in vec3 bd;
layout(location = 0) out vec4 o;
// Real surfaces under a night sky: brick, boards, cloth, leaves, slates, tin, concrete. One weak moon casts the shadows, a few real lamps stand near the
// camera, and one hangs over every street crossing. Patterns live on the object, not in the world, so they travel along when it is pushed.
float hash(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float noise(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3. - 2. * f);
    return mix(mix(mix(hash(i), hash(i + vec3(1, 0, 0)), f.x), mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), f.x), mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
float shadowAt(vec3 p, vec3 n) {
    float w = views[view].misc.z; vec4 q = views[view].svp * vec4(p + n * .0016 * w, 1); vec2 t2 = q.xy * .5 + .5; if (any(lessThan(t2, vec2(0))) || any(greaterThan(t2, vec2(1)))) return 1.; float s = 0., t = 1. / 4096.;
    float a = hash(vec3(gl_FragCoord.xy, 7.7)) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[12] = vec2[12](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1), vec2(.05, -.25), vec2(-.35, .7), vec2(.4, .25), vec2(-.55, -.1));
    float soft = mix(2.0, 9.0, views[view].misc.y); for (int i = 0; i < 12; i++) s += texture(shadowTex, vec3(t2 + m * k[i] * t * soft, q.z - .0009)); return s / 12.;
}
struct Sum { vec3 d, s; };
void lamp(inout Sum u, vec3 at, float reach, vec3 c, vec3 n, vec3 E, float gloss, float wrap) {
    vec3 v = at - wp; float d2 = dot(v, v), r = reach * reach; if (d2 > r) return; float d = sqrt(d2); v /= max(d, 1e-3); float k = 1. - d2 / r; k = k * k / (1. + d2 * 7. / r);
    u.d += c * k * max((dot(n, v) + wrap) / (1. + wrap), 0.); if (gloss > 0.) u.s += c * k * pow(max(dot(n, normalize(v + E)), 0.), gloss);
}
Sum lampsAt(vec3 n, vec3 E, float gloss, float wrap) {
    Sum u; u.d = u.s = vec3(0); int N = int(lm[0].x); for (int i = 0; i < N; i++) lamp(u, lm[1 + i * 2].xyz, lm[1 + i * 2].w, lm[2 + i * 2].rgb, n, E, gloss, wrap);
    vec4 g = lm[100], e = lm[101]; vec2 q = (wp.xz - g.xy) / g.zw, b = floor(q);   // the four crossings round this point
    for (int k = 0; k < 4; k++) { vec2 c = b + vec2(k & 1, k >> 1); if (c.x < 0. || c.y < 0. || c.x > e.x || c.y > e.y) continue; float l = lm[102 + int(c.y * (e.x + 1.) + c.x)].x; if (l > .01) lamp(u, vec3(g.x + c.x * g.z, e.w, g.y + c.y * g.w), 13.5, vec3(1., .66, .32) * 1.9 * l, n, E, gloss, wrap); }
    return u;
}
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn), S = v.sun.xyz; if (dot(n, E) < 0.) n = -n; vec3 gn = n, c = lin(col.rgb); uint k = mat.z; float T = v.misc.x, in1 = v.misc.y;
    // ---- flat marks and lights
    if (k == 50u) { float d = length(lp.xz) * 2.; o = vec4(c * ix, col.a * pow(max(1. - d, 0.), 2.)); return; }   // a pool of light, or a puff
    float worn = smoothstep(.16, .40, noise(wp * 9.) * .6 + noise(wp * 31.) * .4);   // paint and chalk on a rough floor
    if (k == 51u) { vec2 q = abs(lp.xz); float d = max(q.x, q.y), w = fwidth(d), l = min(q.x, q.y); o = vec4(c * ix, col.a * worn * smoothstep(w, -w, abs(d - .40) - .032) * smoothstep(.17, .18, l)); return; }   // four corners painted on the floor
    if (k == 52u) { vec2 q = lp.xz + (vec2(noise(wp * 6.), noise(wp * 6. + 9.)) - .5) * .05; q = abs(q); float d = max(abs(q.x - q.y) * .707 - .032, max(q.x, q.y) - .25), w = fwidth(d) + .012; o = vec4(c * ix, col.a * smoothstep(w, -w, d) * mix(.35, 1., worn)); return; }   // a chalk cross
    if (k == 53u) { vec2 q = abs(lp.xz); float d = max(q.x, q.y) - .47, w = fwidth(d); o = vec4(c * ix, col.a * smoothstep(w, -w, d) * (.22 + .78 * smoothstep(-.045, -.03, d))); return; }   // a tile lit up
    if (k == 54u) { float d = abs(length(lp.xz) - .40) - .03, w = fwidth(d); o = vec4(c * ix, col.a * smoothstep(w, -w, d)); return; }   // a ring
    if (k == 55u) { vec4 r = lm[200 + int(ix + .5)]; float s = texture(fontTex, mix(r.xy, r.zw, lp.xz + .5)).r, w = max(fwidth(s) * .7, .01); o = vec4(c * 1.5, col.a * smoothstep(.5 - w, .5 + w, s)); return; }   // a number printed on something
    if (k == 73u) { o = vec4(c * 2.6 * ix, 1); return; }   // glows
    if (k == 74u) {   // a window. ix: how many of them are lit. Behind the lit ones hangs a curtain, or somebody's lamp
        float h = hash(vec3(org * .37, float(mat.y) * 1.7)), h2 = hash(vec3(org.yx * .53, float(mat.y) * 2.3)); float lit = smoothstep(h - .02, h + .02, ix * 1.02 - .01); vec3 w = mix(vec3(1., .56, .20), vec3(1., .80, .50), h2) * (.55 + .75 * h2); float mv = fract(h2 * 7.); if (mv < .06) w = vec3(.40, .60, 1.) * (.6 + .4 * noise(vec3(T * 3., h * 90., 0.)));
        vec2 q = bd.xy; float near = 1. - smoothstep(.03, .10, length(fwidth(op))); w *= mix(1., mix(1.15, .62, smoothstep(.1, .9, q.y)) * (fract(h * 9.) < .5 ? smoothstep(.0, .06, abs(q.x - .5) - .04) * .5 + .5 : 1.), near); vec3 R = reflect(-E, n); float bar = max(smoothstep(.05, .03, abs(q.x - .5)), smoothstep(.04, .025, abs(q.y - .55))) * near;
        vec3 g = mix(vec3(.010, .015, .024) + vec3(.03, .045, .07) * smoothstep(.0, .9, R.y), w * 1.1, lit); o = vec4(mix(g, vec3(.02, .018, .016), bar), 1); return;
    }
    // ---- everything that is lit from outside
    vec3 sc = v.sunC.rgb; float wide = max(length(dFdx(wp)), length(dFdy(wp))), f1 = 1. - smoothstep(.05, .20, wide), f2 = 1. - smoothstep(.015, .05, wide), f3 = 1. - smoothstep(.006, .02, wide);
    vec3 a = abs(on); vec2 u = a.y > .62 ? op.xz : a.x > a.z ? op.zy : op.xy; float gloss = 20., wet = 0., shine = .05, wrap = .15, fine = f3 > 0. ? noise(op * 42.) - .5 : 0., rough = f2 > 0. ? noise(op * 9.) - .5 : 0., ao = 1.;
    if (k == 60u) {   // bricks, laid in rows
        vec2 b = u / vec2(.21, .082); float r = floor(b.y); b.x += .5 * mod(r, 2.); vec2 i = floor(b), f = b - i; float h = hash(vec3(i, 3.)), e = min(min(f.x, 1. - f.x) * .21, min(f.y, 1. - f.y) * .082), m = smoothstep(.010, .004, e) * f1; c *= mix(1., .66 + .62 * h, f1) * (1. + .30 * fine * f3); c = mix(vec3(dot(c, vec3(.333))), c, .84); c = mix(c, vec3(dot(c, vec3(.333))) * 1.5 + .012, m * .75); shine = .02;
        c *= .84 + .30 * noise(op * vec3(1.6, .8, 1.6));
    } else if (k == 61u) {   // a board: the grain runs along it, every board is a little different
        float r = hash(vec3(float(mat.y), bd.z * 7. + 1., 2.)); vec2 g = bd.xy; float w = noise(vec3(g.x * 2.2 + r * 60., g.y * 6., r * 9.)), l = noise(vec3(g.x * 3. + r * 31., g.y * 58. + w * 9., r * 17.)), l2 = noise(vec3(g.x * 9. + r * 11., g.y * 150., 4.)); c *= .74 + .46 * r; c *= mix(1., .62 + .60 * l + .22 * (l2 - .5), f1); c = mix(c, c * vec3(.55, .42, .34), smoothstep(.80, .90, noise(vec3(g.x * 5. + r * 90., g.y * 14., 1.))) * .8 * f1); gloss = 14.; shine = .035;
    } else if (k == 62u) {   // cloth
        c *= 1. + (.22 * fine + .16 * rough) * f2; shine = 0.; wrap = .35;
    } else if (k == 63u) {   // leaves
        float h = hash(vec3(float(mat.y), org * .7)), h2 = hash(vec3(float(mat.y) * 1.3, org.yx)); c *= mix(vec3(.55, .62, .60), vec3(1.55, 1.40, .85), h * h); c = mix(c, c * vec3(2.3, 1.05, .45), smoothstep(.86, .95, h2)); wrap = .55; shine = 0.; ao = .42 + .58 * smoothstep(.9, 2.2, lp.y);
    } else if (k == 64u) {   // slates on a roof
        float s = abs(on.x) > abs(on.z) ? op.x * on.y - op.y * on.x : op.z * on.y - op.y * on.z, x = abs(on.x) > abs(on.z) ? op.z : op.x; vec2 b = vec2(x, s) / vec2(.20, .15); if (a.y > .97) b = u / .5; float r = floor(b.y); b.x += .5 * mod(r, 2.); vec2 i = floor(b), f = b - i; float h = hash(vec3(i, 7.)); c *= mix(1., (.74 + .50 * h) * (1. - .45 * smoothstep(.12, .0, f.y)) * (1. - .4 * smoothstep(.06, .0, min(f.x, 1. - f.x))), f1); c *= .85 + .3 * noise(op * 1.4); gloss = 30.; shine = .16;
    } else if (k == 65u) {   // concrete and plaster: rain has run down the walls
        float s = a.y > .62 ? noise(op * vec3(1.1, 1., 1.1)) : noise(vec3(u.x * 3.2, u.y * .45, 2.)); c *= .80 + .34 * s; c *= 1. + (.20 * fine) * f3 + .14 * rough * f2; shine = .02;
    } else if (k == 66u) {   // tin with ribs
        float x = a.y > .5 ? op.x : a.x > a.z ? op.z : op.x, q = x * 26.; c *= mix(1., .80 + .30 * sin(q), f2); n = normalize(n + (a.y > .5 || a.z > a.x ? vec3(1, 0, 0) : vec3(0, 0, 1)) * cos(q) * .28 * f2); c = mix(c, vec3(.105, .050, .026), smoothstep(.62, .80, noise(op * vec3(1.3, .7, 1.3)) * .7 + noise(op * 7.) * .3) * .6); gloss = 34.; shine = .14;
    } else if (k == 76u) {   // asphalt, damp. A few puddles hold the lights
        wet = .8 * smoothstep(.66, .80, noise(vec3(wp.x * .42, 0., wp.z * .42)) * .75 + noise(vec3(wp.x * 1.9, 3., wp.z * 1.9)) * .25); c *= mix(.90 + .20 * noise(wp * vec3(.8, 1., .8)) + .5 * (noise(wp * 60.) - .5) * f3, .72, wet); gloss = mix(12., 90., wet); shine = mix(.10, .65, wet);
    } else if (k == 77u) {   // ice: clear and deep in the middle of the floor, white where it has been scratched and where it meets the edge
        vec3 q = wp * 1.1 + 5.; q += (noise(q * 2.) - .5) * .7; float r = abs(noise(q) - .5), r2 = abs(noise(q * 2.7 + 9.) - .5), crack = smoothstep(.010, .0, r) * .7 + smoothstep(.007, .0, r2) * .35 * f1, frost = noise(q * 1.5 + 3.) * .64 + noise(q * 3.7 + 1.) * .26 + noise(wp * 31.) * .10; vec2 g = abs(lp.xz); float e = max(g.x, g.y);
        c = mix(c * vec3(.42, .60, .70), c * 1.05 + .02, smoothstep(.30, .78, frost)); c += vec3(.34, .42, .46) * crack; float sx = noise(vec3((wp.x + wp.z) * 1.4, 1., (wp.x - wp.z) * 46.)); c += .10 * smoothstep(.80, .90, sx) * f2; c *= 1. - .28 * smoothstep(.486, .496, e); gloss = 130.; shine = .85; n = normalize(n + (vec3(noise(wp * 4.), 0., noise(wp * 4. + 7.)) - .5) * vec3(.07, 0., .07));
    } else if (k == 78u) {   // a poured floor, cut into squares, with years of wheels on it
        vec2 g = abs(lp.xz); float e = max(g.x, g.y), w = fwidth(lp.x) + 1e-5; float st = noise(wp * vec3(.55, 1., .55) + 2.) * .6 + noise(wp * vec3(2.3, 1., 2.3)) * .4, oil = smoothstep(.70, .82, noise(wp * vec3(.9, 1., .9) + 40.)), tire = smoothstep(.72, .86, noise(vec3(wp.x * 7., 5., wp.z * .35))) + smoothstep(.74, .88, noise(vec3(wp.x * .35, 9., wp.z * 7.)));
        c *= .80 + .34 * st + (.34 * (noise(wp * 55.) - .5)) * f3 + .10 * (noise(wp * 17.) - .5); c *= (1. - .34 * oil) * (1. - .14 * tire * f1); c *= 1. - .62 * smoothstep(.488 - w, .494, e); c *= 1. + .16 * (smoothstep(.470 - w, .478, e) - smoothstep(.484, .490, e)); gloss = 26.; shine = .07 + .10 * oil;
    } else if (k == 79u) {   // a street of small stones. A row of longer ones runs round every tile
        vec2 q = lp.xz + .5; float e = max(abs(lp.x), abs(lp.z)), h, d; if (e > .425) { bool sd = abs(lp.x) > abs(lp.z); float t = (sd ? q.y : q.x) * 4.; h = hash(vec3(org + floor(t), sd ? 3. : 4.)); d = min(min(fract(t), 1. - fract(t)) * .25, min(.5 - e, e - .425)); c *= 1.10; } else { vec2 b = (q - .075) / .85 * vec2(5., 6.); float r = floor(b.y); b.x += .5 * mod(r, 2.); vec2 i = floor(b), f = b - i; h = hash(vec3(i + org * 3., 1.)); d = min(min(f.x, 1. - f.x) * .17, min(f.y, 1. - f.y) * .14); }
        c *= mix(1., .74 + .46 * h, f1) * (1. + .30 * (noise(wp * 26.) - .5) * f2); c *= mix(1., .38 + .62 * smoothstep(.002, .018, d), f1); vec2 up = vec2(dFdx(d), dFdy(d)); gloss = 40.; shine = .10 + .10 * h; c *= .88 + .24 * noise(wp * vec3(.5, 1., .5));
    } else if (k == 80u) {   // the desk: long old planks under varnish
        float r = floor(wp.z / 24. + .3333), h = hash(vec3(r, 4., 1.)); float w = noise(vec3(wp.x * .018 + h * 50., wp.z * .10, h * 9.)), l = noise(vec3(wp.x * .03 + h * 20., wp.z * 1.1 + w * 9., h * 7.)), l2 = noise(vec3(wp.x * .12, wp.z * 4.5 + w * 14., h * 3.)); c *= (.70 + .45 * h) * (.50 + .75 * l + .30 * (l2 - .5)); gloss = 46.; shine = .16; n = normalize(n + vec3(0, 0, (l - .5) * .06));
    } else if (k == 81u) {   // grass and bare earth in the yards between the houses
        float g = noise(wp * vec3(.9, 1., .9)) * .6 + noise(wp * vec3(4.2, 1., 4.2)) * .4; c *= .62 + .62 * g + .5 * (noise(wp * 38.) - .5) * f3; c = mix(c, vec3(.060, .046, .034), smoothstep(.58, .70, noise(wp * vec3(.7, 1., .7) + 20.)) * .55); shine = 0.;
    } else if (k == 71u) { c *= 1. + .18 * (noise(op * vec3(60., 6., 60.)) - .5) * f3 + .16 * rough * f2; gloss = 46.;
    } else if (k == 72u) gloss = 160.;
    else { c *= 1. + (.12 * fine * f3 + .10 * rough * f2) + .10 * (noise(op * 1.3) - .5); gloss = 24.; }
    float sk = dot(gn, S) > 0. ? shadowAt(wp, gn) : 0., fr = pow(1. - max(dot(n, E), 0.), 4.); vec3 l = (sc * max((dot(n, S) + wrap * .5) / (1. + wrap * .5), 0.) * sk + v.amb.rgb * (.58 + .42 * n.y)) * ao; Sum U = lampsAt(n, E, gloss, wrap); U.d *= ao; vec3 R = reflect(-E, n), H = normalize(S + E); float sp = dot(gn, S) > 0. ? max(dot(n, H), 0.) : 0.;
    vec3 env = v.amb.rgb * (.5 + 1.2 * smoothstep(-.2, .8, R.y)), r;
    if (k == 72u) r = c * (l + U.d) * .5 + env * (.5 + fr) + sc * pow(sp, 180.) * 2. * sk + U.s * 1.4;
    else if (k == 71u) r = c * (l + U.d) * .70 + c * env * (1. + fr) + c * (sc * pow(sp, 40.) * 1.2 * sk + U.s * 1.5);
    else r = c * (l + U.d) + env * fr * (k == 62u ? c * 6. : vec3(.12 + shine * .5)) + (sc * pow(sp, gloss) * .30 * sk + U.s) * shine;
    r += c * mat.w / 255.; o = vec4(max(r, vec3(0)), 1);
}
