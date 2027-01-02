#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) in vec2 uv; layout(location = 6) flat in vec4 iq; layout(location = 7) flat in uvec4 ix; layout(location = 8) in vec3 ln;
layout(location = 0) out vec4 o;
float h1(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float h2(vec2 p) { return h1(vec3(p, 7.7)); }
float ns(vec3 p) { vec3 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(mix(h1(i), h1(i + vec3(1, 0, 0)), f.x), mix(h1(i + vec3(0, 1, 0)), h1(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(h1(i + vec3(0, 0, 1)), h1(i + vec3(1, 0, 1)), f.x), mix(h1(i + vec3(0, 1, 1)), h1(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
float fbm(vec3 p) { return ns(p) * .5 + ns(p * 2.03 + 5.) * .27 + ns(p * 4.1 + 9.) * .15 + ns(p * 8.3) * .08; }
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
vec3 hex(uint h) { return lin(vec3(h >> 16 & 255u, h >> 8 & 255u, h & 255u) / 255.); }
vec3 qr(vec4 q, vec3 v) { vec3 t = 2. * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
vec3 qi(vec4 q, vec3 v) { return qr(vec4(-q.xyz, q.w), v); }
// the lamps hang in four rows; each lights a pool under it
float pool(vec3 p) { float x = (p.x - .2) / 2.15; x = (x - clamp(round(x), -2., 2.)) * 2.15; float z = (p.z + 2.05) / 3.4; z = (z - clamp(round(z), 0., 3.)) * 3.4; float d = (max(abs(x) - .45, 0.) * max(abs(x) - .45, 0.) + z * z); return (.20 + .95 / (1. + d * .9 + d * d * .22)) * (1. - .88 * smoothstep(2.1, 2.5, p.y)); }
const vec3 PROBE = vec3(.2, 1.45, -.35);
// the sky over the yard
vec3 sky(vec3 d) { vec3 S = views[view].sun.xyz, hz = vec3(.66, .74, .84); vec3 c = mix(hz, vec3(.17, .35, .70), pow(max(d.y, 0.), .55)); c = mix(c, vec3(.47, .49, .50), smoothstep(0., -.45, d.y)); float s = max(dot(d, S), 0.); return (c + vec3(1., .86, .62) * (pow(s, 120.) * .9 + pow(s, 9.) * .10)) * 1.15; }
vec3 room(vec3 p, vec3 r, float ro) {
    if (views[view].misc.z > .5) return mix(sky(r), sky(vec3(r.x, abs(r.y) * .5 + .15, r.z)) * .8, ro * .7);
    if (views[view].misc.y < .5) return mix(vec3(.10, .095, .09), vec3(.30, .31, .32), r.y * .5 + .5);
    vec3 a = vec3(-7.2, 0, -5.4), b = vec3(7.2, 2.32, 12.4), q = clamp(p, a + .05, b - .05), iv = 1. / (r + step(abs(r), vec3(1e-5)) * 2e-5), t = max((a - q) * iv, (b - q) * iv); float k = min(t.x, min(t.y, t.z)); return min(textureLod(envTex, q + r * k - PROBE, clamp(ro * 7.5, 0., 7.)).rgb, vec3(30));
}
float shadow(vec3 p, vec3 n) {
    View v = views[view]; vec4 q = v.sa * vec4(p + n * (.0009 + v.shad.w), 1); vec2 t = q.xy * .5 + .5; float an = h2(gl_FragCoord.xy) * 6.2832; mat2 m = mat2(cos(an), sin(an), -sin(an), cos(an)); vec2 e = min(t, 1. - t);
    if (min(e.x, e.y) > .004 && v.shad.x > 0.) {
        float px = 1. / float(textureSize(rawA, 0).x), d = 0., c = 0., R = .030 / (2. * v.shad.x); for (int i = 0; i < 12; i++) { float a = float(i) * 2.39996, r = sqrt((float(i) + .5) / 12.) * R; float z = texture(rawA, t + m * vec2(cos(a), sin(a)) * r).r; if (z < q.z - .0003) { d += z; c += 1.; } } if (c < .5) return 1.;
        float pen = clamp((q.z - d / c) * v.shad.y * .17 / (2. * v.shad.x), px * 1.1, R * 1.6), s = 0.; for (int i = 0; i < 16; i++) { float a = float(i) * 2.39996, r = sqrt((float(i) + .5) / 16.) * pen; s += texture(shadA, vec3(t + m * vec2(cos(a), sin(a)) * r, q.z - .00012 - pen * .12)); } return s / 16.; }
    q = v.sb * vec4(p + n * (.012 + v.shad.w * 3.), 1); t = q.xy * .5 + .5; if (any(lessThan(t, vec2(0))) || any(greaterThan(t, vec2(1)))) return 1.; float s = 0.; for (int i = 0; i < 9; i++) { float a = float(i) * 2.39996, r = sqrt((float(i) + .5) / 9.) * .0022; s += texture(shadB, vec3(t + m * vec2(cos(a), sin(a)) * r, q.z - .0012)); } return s / 9.;
}
vec3 bump(vec3 n, float h, float k) { vec3 dx = dFdx(wp), dy = dFdy(wp); float hx = dFdx(h), hy = dFdy(h); vec3 r1 = cross(dy, n), r2 = cross(n, dx); float d = dot(dx, r1); return normalize(abs(d) * n - sign(d) * (hx * r1 + hy * r2) * k); }
const uint PAINT[8] = uint[8](0xc81e1eu, 0x1c56b4u, 0xe8b414u, 0x1e8a3cu, 0xe8e6deu, 0xe86a10u, 0x6a2c9cu, 0x18a0a8u);
const uint GEMC[8] = uint[8](0xd21230u, 0x0f9a50u, 0x1a48d8u, 0x8a2fc8u, 0xf0a418u, 0x48c8e8u, 0xf3f6f8u, 0xe85a9au);
// where a ray inside a brilliant leaves it: table, crown, girdle, pavilion. Millimeters.
float gemHit(vec3 p, vec3 d, out vec3 n) { float b = 1e9; n = vec3(0, 1, 0); if (d.y > 1e-4) b = (1.33 - p.y) / d.y; for (int i = 0; i < 8; i++) { float a = float(i) * .7853982; vec2 s = vec2(cos(a), sin(a)); vec3 c = normalize(vec3(s.x * .62, 1, s.y * .62)), e = normalize(vec3(s.x * 1.02, -1, s.y * 1.02)); float k = dot(c, d), t = (1.93 - 0.0 - dot(c, p) * 1.0) / k; if (k > 1e-4) { t = (dot(c, vec3(s.x * 2.3, .42, s.y * 2.3)) - dot(c, p)) / k; if (t < b) { b = t; n = c; } } k = dot(e, d); if (k > 1e-4) { t = (dot(e, vec3(s.x * 2.3, .28, s.y * 2.3)) - dot(e, p)) / k; if (t < b) { b = t; n = e; } } } return max(b, 0.); }

void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn), gn = n; if (dot(n, E) < 0. && mat.z != 25u) { n = -n; gn = n; }
    vec3 c = lin(col.rgb); float rough = float(mat.x) / 255., metal = float(mat.y) / 255., ao = float(ix.w) / 255., sss = 0., coat = 0.; uint k = mat.z; vec3 q = lp * 1000.; float sd = float(ix.z), px = length(fwidth(wp)) * 700., hs = h1(vec3(sd, 3., 9.)); bool it = k >= 10u && k < 30u; vec3 em = vec3(0); float fine = clamp(1.5 - px * 4., 0., 1.);   // px: how many millimeters a pixel covers, about
    if (k == 38u) { o = vec4(vec3(1., .955, .88) * (v.misc.y < .5 ? 26. : 11.), 1); return; } const bool yd = v.misc.z > .5;
    if (k == 44u) { vec3 d = normalize(wp - v.eye.xyz), s = sky(d); vec2 u = d.xz / (abs(d.y) + .10); float cl = smoothstep(.50, .80, fbm(vec3(u * .9 + v.misc.x * .002, 3.))) * smoothstep(.03, .30, d.y); o = vec4(mix(s, vec3(1.25, 1.22, 1.18) * (.75 + .25 * fbm(vec3(u * 2.3, 8.))), cl * .85), 1); return; }
    if (k == 39u) { float s = texture(fontTex, uv).r, w = max(fwidth(s) * .75, .02), a = smoothstep(.5 - w, .5 + w, s); if (a < .35) discard; rough = .7; }
    // ---- things out of the drums
    if (k == 10u) { c *= .88 + .2 * hs; float e = smoothstep(2.2, 3.2, abs(q.x)); c = mix(c, c * vec3(.97, .92, .82), e); c *= .93 + .10 * ns(vec3(q.x * .8, q.yz * 7.) + sd); c = mix(c, vec3(.78, .74, .66), .45 * smoothstep(.45, .75, ns(q * .55 + sd * 3.1))); sss = .35; }
    else if (k == 11u) { c *= .82 + .36 * hs; c = mix(c, c * vec3(1.05, .78, .55), ns(q * 1.1 + sd)); c *= .90 + .18 * ns(q * 5. + sd); float e = smoothstep(.25, .0, abs(q.y)) * smoothstep(1.9, 2.4, length(q.xz)); c *= 1. - .25 * e; sss = .25; }
    else if (k == 12u) { if (ix.y == 7u && min(c.r, min(c.g, c.b)) > .9) c = hex(PAINT[int(sd) % 8]);   /* toy cars: whatever is white gets one of eight paints */
        if (ix.y == 8u) { float f = sin(q.y * .5 + fbm(q * .10 + sd) * 6.); c = mix(hex(PAINT[int(sd) % 8]), hex(PAINT[(int(sd) / 8 + 3) % 8]), smoothstep(-.3, .3, f)); }
        c *= .97 + .05 * hs; n = bump(n, ns(q * 14.) * .0000035, 1. * fine); rough += .06 * ns(q * 1.3 + sd); }
    else if (k == 13u) { c *= .8 + .5 * hs; vec2 a = vec2(q.x, q.z); float g = length(a / vec2(1.25, .62)); if (q.y < -1.5) { c = mix(c, vec3(.62, .58, .50), 1. - smoothstep(.85, 1., g)); c = mix(c, vec3(.10, .07, .05), (1. - smoothstep(.10, .28, abs(a.y))) * (1. - smoothstep(.7, .9, g))); } c += .012 * ns(q * 3. + sd); rough += .12 * ns(q * .9 + sd); }
    else if (k == 14u) { c = mix(c, hex(0xb3a94cu), .55 * hs * hs); c *= .86 + .26 * ns(q * .8 + sd); float w = ns(q * 1.5 + sd * 5.); n = bump(n, abs(w - .5) * .00016, 1. * fine); c *= .86 + .14 * smoothstep(0., .07, abs(w - .5)); c *= vec3(.80, .74, .80); sss = .2; }
    else if (k == 15u) { float t = h1(vec3(sd, 1., 2.)); c = t < .25 ? hex(0x8f8a80u) : t < .45 ? hex(0x6d6a66u) : t < .62 ? hex(0xa8957cu) : t < .78 ? hex(0x7c6a58u) : t < .9 ? hex(0xc2bcb0u) : hex(0x4e5054u); c *= .85 + .3 * hs; c *= .72 + .5 * fbm(q * .55 + sd * 2.); c *= .84 + .32 * ns(q * 5.5 + sd); if (hs > .6) { float b = abs(dot(q, normalize(vec3(hs - .5, .6, h1(vec3(sd, 8., 1.)) - .5))) - 1. + .8 * ns(q * .5 + sd)); c = mix(c, hex(0xd6d2c8u), .75 * smoothstep(.45, .25, b)); } n = bump(n, ns(q * 3. + sd) * .00005, 1. * fine); rough = .62; }
    else if (k == 17u || k == 18u) {
        vec2 a = k == 17u ? uv : q.xz / 16.2; bool up = ln.y > 0.; float lay = k == 17u ? float(ix.y) * 2. + (up ? 0. : 1.) : 12. + float(ix.y); vec2 t = vec2(up || k == 18u ? a.x : -a.x, a.y) * .5 + .5;
        if (k == 18u) { c = lin(texture(artTex, vec3(t, lay)).rgb); rough = .20 + .1 * ns(q * .8 + sd); coat = 1.; float sc = ns(vec3(a * 60. * mat2(.8, .6, -.6, .8), sd)); c = mix(c, vec3(.42), smoothstep(.86, .9, sc * .6 + .4 * ns(vec3(a * 7., sd + 3.))) * .7); }
        else if (abs(ln.y) > .7) { float e = 1.5 / 512., z = texture(artTex, vec3(t, lay)).r, zx = texture(artTex, vec3(t + vec2(e, 0), lay)).r - texture(artTex, vec3(t - vec2(e, 0), lay)).r, zz = texture(artTex, vec3(t + vec2(0, e), lay)).r - texture(artTex, vec3(t - vec2(0, e), lay)).r; vec2 g = vec2(up ? zx : -zx, zz) / (4. * e); vec3 l = vec3(-g.x * .055, up ? 1. : -1., -g.y * .055); n = normalize(qr(iq, normalize(l))); if (dot(n, E) < 0.) n = normalize(n + E * (.02 - dot(n, E))); float wear = ns(vec3(a * 3., sd)), age = h1(vec3(sd, 5., 5.)); float low = 1. - smoothstep(.0, .45, z); c *= mix(1., mix(.42, .80, wear), low * (.35 + .65 * age)); c *= .74 + .30 * age; if (ix.y == 0u) { c = mix(c, hex(0x5a3a26u), .75 * smoothstep(.35, .9, age) * (.55 + .45 * low)); } rough = mix(.20, .44, age * .7 + .3 * wear) + .06 * low; }
        else { c *= .8; if (ix.y >= 2u && ix.y < 5u) { float an = atan(q.z, q.x) * length(q.xz); c *= mix(.72, .45 + .6 * smoothstep(-.3, .5, sin(an * 9.)), fine); } rough = .34; }
    }
    else if (k == 19u) { c = vec3(.66, .65, .62) * (.8 + .2 * ns(q * .6 + sd)); rough = .32; }
    else if (k == 20u) { n = gn = normalize(qr(iq, lp)); c = vec3(.72, .73, .74); rough = .045; metal = 1.; }
    else if (k == 21u) { c *= .94 + .1 * hs; rough = .13; sss = .25; }
    else if (k == 22u) { c = mix(vec3(.80, .58, .25), vec3(.52, .34, .14), .7 * ns(q * .45 + sd) * hs); rough = .22 + .14 * ns(q * 1.2 + sd); n = bump(n, ns(vec3(q.xz * 1.2, q.y * 9.)) * .000012, fine); }
    else if (k == 23u) { c = vec3(.60, .60, .59); rough = .27; float a = atan(q.z, q.x), r = length(q.xz); n = bump(n, ns(vec3(r * 9., sd, a * .5)) * .000016, fine); }
    else if (k == 24u) { c = mix(vec3(.64, .66, .70), vec3(.72, .68, .52), .35 * ns(q * .5 + sd) + .2 * hs); rough = .28 + .1 * ns(q * .7 + sd); }
    else if (k == 26u) { c *= .88 + .24 * hs; c *= .90 + .18 * ns(q * 1.1 + sd); if (ix.y == 1u) c = mix(c, vec3(.42, .47, .58), .08 + .22 * ns(q * .6 + sd * 2.)); n = bump(n, ns(q * 5. + sd) * .000007, fine); sss = .3; }   // whatever grew: petals, fruit skin, seeds. 1: with a bloom on it
    else if (k == 27u) { uint t = ix.y; float f = fbm(q * .35 + sd);   // minerals. 1 banded, 2 pyrite, 3 milky crystal, 4 volcanic glass
        if (t == 1u) { float b = sin(dot(q, normalize(vec3(hs - .5, .7, h1(vec3(sd, 2., 2.)) - .5))) * 1.5 + f * 8.); c = mix(c * .30, c * 1.35, smoothstep(-.5, .5, b)); c = mix(c, c * .5, smoothstep(.7, .95, sin(b * 3.1))); }
        else if (t == 2u) { vec3 a = abs(ln); float s = a.x > .6 ? q.y : a.y > .6 ? q.z : q.x; n = bump(n, sin(s * 5.) * .000004, fine); c *= .85 + .3 * f; }
        else if (t == 3u) { c = mix(c, vec3(.95), .45 * smoothstep(.40, .70, fbm(q * .55 + sd * 3.))); c *= .85 + .2 * hs; sss = .7; }
        else if (t == 4u) c *= .6 + .8 * f;
        else c *= .7 + .5 * f; }
    else if (k == 28u) { c *= .95 + .07 * ns(q * .5 + sd); rough += .05 * ns(q * .6 + sd) + .05 * hs; }   // steel of any color
    else if (k == 29u) { float t = ns(vec3(q.x * 2.5, q.y * .35, q.z * 2.5) + sd); c *= (.88 + .16 * t) * (.92 + .14 * hs); }   // turned wood
    // ---- the workshop
    else if (k == 30u) { vec2 a = wp.xz; float m = fbm(vec3(a * .7, 1.)), f = fbm(vec3(a * 6., 4.)), g = ns(vec3(a * 140., 2.)); c = mix(vec3(.20, .195, .185), vec3(.34, .335, .32), m * .8 + f * .4 - .1) * (.94 + .12 * g * clamp(1.4 - px * .25, 0., 1.)); vec2 s = abs(fract(a / 3.1 + .5) - .5) * 3.1; c *= mix(.5, 1., smoothstep(.003, .010 + px * .001, min(s.x, s.y))); float cr = abs(fbm(vec3(a * 1.3, 7.)) - .5); c *= mix(1., mix(.80, 1., smoothstep(.0, .0016 + px * .0004, cr)), smoothstep(.56, .64, fbm(vec3(a * .5, 21.)))) * .74; float oil = smoothstep(.60, .72, fbm(vec3(a * 1.1 + 11., 9.))); c *= 1. - .45 * oil; rough = .40 + .35 * f - .18 * oil; float lz = a.y + .33; lz -= 3.4 * clamp(round(lz / 3.4), 0., 3.); float ly = abs(abs(lz) - .80); c = mix(c, vec3(.62, .42, .05) * (.7 + .4 * f), (1. - smoothstep(.040, .043 + px * .001, ly)) * smoothstep(.30, .46, fbm(vec3(a * 7., 8.))) * .85); }
    else if (k == 31u) { bool sx = abs(wn.x) > .5; vec2 a = vec2(sx ? wp.z : wp.x, wp.y) / vec2(.40, .20); a.x += .5 * mod(floor(a.y), 2.); vec2 id = floor(a), g = abs(fract(a) - .5); float e = min((.5 - g.x) * .40, (.5 - g.y) * .20), z = clamp(1.6 - px * .16, 0., 1.); c = mix(vec3(.58, .575, .55), vec3(.16, .24, .25), 1. - smoothstep(1.20, 1.203 + px * .001, wp.y)); c *= .95 + .07 * h2(id) * z; c *= mix(1., mix(.72, 1., smoothstep(.002, .009, e)), z); c *= .80 + .32 * fbm(vec3(wp.xz * .9, wp.y * .45).xzy); float gr = ns(vec3(a * vec2(40., 20.), 3.)); c *= .96 + .08 * gr * z; n = bump(n, smoothstep(.0, .012, e) * .0016, z); c = mix(c, c * vec3(.62, .58, .5), smoothstep(.55, .75, fbm(vec3(wp.xz * 2.2, wp.y * .4).xzy + 3.)) * .5); rough = .62; }
    else if (k == 32u) { float t = wp.x / .076 * 6.2832, z = clamp(1.3 - px * .04, 0., 1.); n = normalize(n + vec3(cos(t) * .5 * z, 0, 0)); c = vec3(.34, .35, .35) * (.86 + .14 * sin(t) * z) * (.8 + .3 * fbm(wp * .8)); rough = .5; }
    else if (k == 33u) { vec3 b = c, qp = v.misc.z > .5 ? q * .28 : q; float t = fbm(qp * .012 + sd * 7.), u = fbm(qp * .045 + sd * 3.); c *= .84 + .28 * t; float ch = smoothstep(.655, .672, t * .5 + u * .56 - (v.misc.z > .5 ? .04 : 0.)); float s2 = ns(vec3(qp.x * .006 + qp.z * .004, qp.y * .25, sd)) * ns(qp * .03 + sd); c *= 1. + .25 * smoothstep(.55, .7, s2); c = mix(c, mix(vec3(.20, .085, .035), vec3(.34, .34, .33), smoothstep(.52, .60, fbm(qp * .11 + 3.))), ch);   /* big things in the yard: bigger and fewer chips */ rough += .22 * t + .25 * ch - .10; n = bump(n, ch * -.00025, 1.); c *= .80 + .20 * smoothstep(.0, .25, wp.y); }
    else if (k == 34u) { vec2 g = (abs(ln.y) > .5 ? q.xz : abs(ln.x) > .5 ? q.zy : q.xy) * .105; vec2 i = floor(g); float b = 9., id = 0.; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 e = i + vec2(x, y); vec2 r = e + vec2(h2(e), h2(e + 7.)) - g; float d = dot(r, r); if (d < b) { b = d; id = h2(e + 3.); } } c = vec3(.50, .52, .53) * (.92 + .11 * id) * (.88 + .2 * fbm(q * .02)); rough = .42 + .08 * id; metal = .85; }
    else if (k == 35u) { float s = ns(vec3(q.x * .15, q.y * 11., q.z * .15)) * .6 + ns(vec3(q.x * .5, q.y * 30., q.z * .5)) * .4; c = vec3(.60, .605, .60) * (.90 + .14 * s * fine); rough = .25 + .14 * s; }
    else if (k == 36u) { float f = ns(q * 2.6), g = fbm(q * .012); c = mix(vec3(.085, .125, .135), vec3(.105, .15, .158), g) * (.94 + .12 * f * clamp(1.5 - px * 1.5, 0., 1.)); vec3 r = vec3(q.x * .03, 0, q.z * .03); float sc = smoothstep(.79, .82, ns(vec3((q.x + q.z * .3) * .9, q.z * .012, 4.))) * ns(r * 5.) + smoothstep(.80, .83, ns(vec3(q.x * .010, (q.z - q.x * .45) * .9, 9.))) * ns(r * 4. + 9.); c *= .50; c = mix(c, vec3(.13, .165, .175), .30 * sc * fine); n = bump(n, f * .00003, fine); rough = .66 + .1 * g; }
    else if (k == 37u) { vec3 a = q; if (abs(ln.y) > .5) a = q.xyz; float t = ns(vec3(a.x * .008, a.y * .1, a.z * .16)) * .5 + ns(vec3(a.x * .03, a.y * .3, a.z * .7)) * .5; c = mix(vec3(.44, .30, .17), vec3(.62, .46, .28), t) * (.85 + .25 * fbm(a * .006)); rough = .7; }
    else if (k == 40u) { c *= .95 + .07 * ns(q * 3.); c *= .9 + .12 * fbm(q * .05 + 3.); }
    else if (k == 41u) { c *= .9 + .2 * ns(q * 4.); }
    else if (k == 42u) { c *= .88 + .2 * fbm(q * .012 + 5.); float w = sin((q.x + q.z) * 1.4); c *= 1. + .04 * w * clamp(1.5 - px * 2., 0., 1.); }
    // ---- the yard
    else if (k == 43u) { vec2 a = wp.xz; float m = fbm(vec3(a * .21, 1.)), f = fbm(vec3(a * 2.3, 4.)), g = ns(vec3(a * 38., 2.)), z = clamp(1.5 - px * .05, 0., 1.); c = mix(vec3(.17, .16, .145), vec3(.30, .285, .26), m * .9 + f * .35 - .1) * (.86 + .28 * g * z); float st = smoothstep(.62, .75, ns(vec3(a * 9., 5.))); c = mix(c, vec3(.36, .35, .32), st * .35 * z); float tr = abs(sin(a.x * 1.9 + fbm(vec3(a * .3, 2.)) * 5.)); c *= mix(1., .80 + .20 * smoothstep(.0, .5, tr), smoothstep(.45, .65, fbm(vec3(a * .12, 31.)))); float wet = smoothstep(.62, .72, fbm(vec3(a * .16 + 7., 13.))); c *= 1. - .45 * wet; rough = mix(.9, .30, wet); n = bump(n, (f * .6 + g * .4) * .004 * (1. - wet), z); }
    else if (k == 45u) { uint t = ix.y; float f = fbm(q * .021 + sd * 3.), g = ns(q * .55 + sd), z = clamp(1.6 - px * .05, 0., 1.);   // fired clay, 1 concrete, 2 granite
        if (t == 0u) { c *= .72 + .5 * hs; c = mix(c, c * vec3(.55, .45, .42), smoothstep(.55, .8, f)); c = mix(c, vec3(.62, .58, .52), .30 * smoothstep(.62, .78, fbm(q * .06 + sd * 9.))); c *= .88 + .2 * g * z; rough = .9; }
        else if (t == 1u) { c *= .80 + .24 * hs; c *= .80 + .36 * f; c *= 1. - .35 * smoothstep(.74, .84, g) * z; c = mix(c, c * vec3(.80, .78, .70), smoothstep(.5, .8, fbm(q * .008 + sd))); rough = .92; }
        else { float s1 = ns(q * .9 + sd), s2 = ns(q * .33 + sd * 2.); c = mix(c * .55, c * 1.25, smoothstep(.3, .7, s2)); c = mix(c, vec3(.08), smoothstep(.72, .80, s1) * z); c = mix(c, vec3(.78, .74, .70), smoothstep(.26, .18, s1) * .6 * z); rough = .6; }
        n = bump(n, (g * .5 + f) * .0012, z); }
    else if (k == 46u) { vec3 a = abs(ln.x) > .7 ? q.zyx : q; float t = ns(vec3(a.x * .004, a.y * .16, a.z * .16) + sd) * .55 + ns(vec3(a.x * .016, a.y * .5, a.z * .5) + sd) * .45, z = clamp(1.6 - px * .05, 0., 1.); c *= (.70 + .55 * t) * (.82 + .3 * hs); c = mix(c, vec3(dot(c, vec3(.33))) * vec3(1., .98, .94), .25 + .35 * fbm(q * .006 + sd * 5.)); c *= 1. - .5 * smoothstep(.74, .80, fbm(q * .018 + sd * 11.)) * smoothstep(.5, .6, h1(vec3(sd, 4., 1.))); n = bump(n, t * .0012, z); rough = .85; }
    else if (k == 47u) { c *= .93 + .10 * hs; float sc = ns(vec3((q.x + q.z * .4) * .6, q.y * .03, q.z * .05) + sd); c = mix(c, c * .7 + .12, smoothstep(.84, .90, sc) * .3); c *= .90 + .14 * fbm(q * .02 + sd * 2.); rough += .10 * ns(q * .08 + sd); }
    if (it && k != 16u && k != 25u) {   // nothing in a drum is new: every piece is a little faded, dull in patches, scratched and grubby, each to its own degree
        if (k == 20u) { q = normalize(lp) * 7.; rough = .16; c *= .78 + .2 * hs; }   /* a ball is one mesh at every size: measure along its own surface. Used bearing steel is gray and smeared, not a mirror */
        float age = h1(vec3(sd, 6., 2.)), w1 = fbm(q * .45 + sd * 1.7), w2 = ns(q * 2.3 + sd * 4.); vec3 d1 = normalize(vec3(hs - .5, .35, age - .5)), d2 = normalize(cross(d1, vec3(.3, 1., .2)));
        float scr = smoothstep(.78, .86, ns(vec3(dot(q, d1) * .3, dot(q, d2) * 8., sd * 1.3)) * .75 + .25 * w2) * fine, grime = smoothstep(.42, .72, w1) * (.30 + .60 * age);
        bool grown = k == 10u || k == 11u || k == 13u || k == 14u || k == 15u || k == 26u || k == 27u;
        if (metal > .5) { float g2 = smoothstep(.30, .85, fbm(q * .16 + sd * 1.7)) * (.4 + .6 * age); c = mix(c, c * vec3(.72, .66, .57), g2 * .55); c *= 1. - .12 * age * w2; rough += .17 + .24 * g2 + .20 * age + .22 * scr; }   /* tarnish in soft clouds, not spots */
        else { c = mix(c, vec3(dot(c, vec3(.3, .6, .1))), .08 + .16 * age); c = mix(c, c * .60 + vec3(.030, .026, .020), grime * .55); if (!grown) c = mix(c, c + .09, scr * .7); rough = mix(rough, max(rough, .70), .62 + .36 * age) + .20 * grime + (grown ? 0. : .3 * scr); }
        n = bump(n, (w2 * .4 + w1) * .000014, fine * (.4 + .6 * age));
    }
    rough = clamp(rough, .03, 1.); ao = ao * ao;
    vec3 S = v.sun.xyz; float ndl = dot(n, S), pl = yd ? 1. : pool(wp), sh = ndl > -sss ? shadow(wp, gn) : 0.; vec3 key = v.sunC.rgb * pl; float up = n.y * .5 + .5; vec3 amb = mix(vec3(.150, .142, .130), vec3(.44, .45, .46), up * up * .6 + up * .4) * (.30 + .70 * pl); if (yd) amb = mix(vec3(.30, .27, .23), vec3(.52, .66, .92), up * up * .5 + up * .5) * .62; else if (wp.y > 2.3) amb *= .8;
    vec3 R = reflect(-E, n); float ne = clamp(dot(n, E), 0., 1.), fr = pow(1. - ne, 5.); vec3 dif = key * max((ndl + sss) / (1. + sss), 0.) * sh + amb * ao; vec3 under = wp.y > .84 && abs(wp.z - clamp(wp.z, -2.3, 2.)) >= 0. ? vec3(.10, .135, .145) : vec3(.18);
    vec3 gnd = mix(under, c * (1. - metal * .6), ao < .98 ? .7 : .25) * (key * .55 * mix(.35, 1., sh) + amb * .8);   // what lies right below small things
    #define ENV(r, g) (it ? mix(gnd, room(wp, r, g), smoothstep(-.22 - g * .4, .10 + g * .4, (r).y)) : room(wp, r, g))

    if (k == 6u) { vec3 e = room(wp, R, .03); float a = clamp(.07 + .75 * fr, 0., 1.); o = vec4(e * (.05 + .9 * fr) / max(a, .05) + vec3(.02), a); return; }
    if (k == 25u) {   // glass marbles: look into them. Light comes in on the far side and goes through, so ask for shadow where it comes in
        sh = shadow(wp - normalize(qr(iq, lp)) * .008 + S * .0100, S); gnd = mix(under, vec3(.16), ao < .98 ? .7 : .0) * (key * .55 * mix(.35, 1., sh) + amb * .8);   // one answer for the whole marble, or its own shadow line shows inside the glass
        n = normalize(qr(iq, lp)); ne = clamp(dot(n, E), 0., 1.); fr = .04 + .96 * pow(1. - ne, 5.); R = reflect(-E, n); vec3 p0 = normalize(lp), d = refract(qi(iq, -E), p0, 1. / 1.5); float L = max(-2. * dot(p0, d), 0.); uint t = ix.y; int ci = int(sd) % 8; vec3 acc = vec3(0), lit = key * (.25 + .75 * sh) * .8 + amb; float T = 1.;
        const uint A[8] = uint[8](0x1c5fd0u, 0x129a4cu, 0xe8b018u, 0xd02a1cu, 0xe8e6e0u, 0x18a0b8u, 0xe06a14u, 0x5a2aa0u); vec3 a1 = hex(A[ci]), a2 = hex(A[(ci * 3 + 1) % 8]), tint = vec3(.90, .965, .94);
        if (t == 0u) { for (int i = 0; i < 22 && T > .03; i++) { vec3 x = p0 + d * L * (float(i) + .5) / 22.; float r = length(x.yz), an = atan(x.z, x.y) + x.x * 1.7, bl = abs(sin(an * 1.5)) * r, den = smoothstep(.10, .05, bl) * smoothstep(.60, .52, r + .55 * x.x * x.x) * 9. * L / 2.; float u = 1. - exp(-den * .9); vec3 cc = mix(a1, mix(a1, vec3(.85), .45), smoothstep(.34, .52, r)) * lit * (.65 + .5 * x.y * 0. + .4 * (1. - r)); acc += T * u * cc; T *= 1. - u; } }
        else if (t == 1u || t == 3u) {
            vec3 x = p0; float w = fbm(x * 1.6 + sd); float f = t == 1u ? sin(x.x * 7. + atan(x.z, x.y) * 2. + w * 5.) : sin(x.y * 5. + w * 11. + x.x * 2.); vec3 b = t == 1u ? hex(0xe9e7dfu) : hex(0xcfc8b6u), s = t == 1u ? a1 : hex(0x5a0f0cu); float m = smoothstep(-.15, .05, f); vec3 cc = mix(s, b, t == 3u ? m * .55 : m); if (t == 1u) cc = mix(cc, a2, smoothstep(.80, .9, f) * .8); else { cc = mix(cc, hex(0x8a1a12u), .5 * smoothstep(.45, .6, ns(x * 5. + sd))); cc = mix(cc, hex(0x1a1210u), smoothstep(.62, .7, ns(vec3(x.x * 2., x.y * 9., x.z * 2.) + sd)) * .7); }
            vec3 dl = key * max((dot(n, S) + .25) / 1.25, 0.) * sh + amb * ao; acc = cc * dl; T = 0.; }
        else { tint = mix(vec3(1), a1, .72); for (int i = 0; i < 3; i++) { vec3 z = (vec3(h1(vec3(sd, i, 1.)), h1(vec3(sd, i, 2.)), h1(vec3(sd, i, 3.))) - .5) * 1.1; float t = clamp(dot(z - p0, d), 0., L), e = length(p0 + d * t - z), q = .035 + .05 * h1(vec3(sd, i, 4.)); float ring = smoothstep(q, q * .8, e) * (.25 + .75 * smoothstep(q * .5, q, e)); acc += tint * lit * ring * .35; T *= 1. - .4 * ring; } }
        if (T > .01) { vec3 p1 = p0 + d * L, e = refract(d, -p1, 1.5); if (dot(e, e) < .1) e = reflect(d, -p1); vec3 we = qr(iq, e), g0 = gnd; vec3 pw = qr(iq, p1);
            if (we.y < -.01) { vec2 hit = pw.xz + we.xz * (1. + pw.y) / -we.y, cs = -S.xz / S.y; g0 *= mix(.42, 1., smoothstep(.2, 2.4, length(hit))); vec2 dc = hit - cs; g0 += under * tint * key * sh * 1.6 * exp(-dot(dc, dc) * 5.); }   // its own shadow on the table, with the bright spot the glass makes in it
            vec3 b = mix(g0, room(wp, we, .30), smoothstep(-.55, .50, we.y)) * 1.05; float foc = pow(max(dot(-qr(iq, p1), S), 0.), 24.); b += key * foc * 1.1 * sh; vec3 ab = pow(tint, vec3(L * (t == 2u ? .5 : .7))); acc += T * b * ab * (t == 2u ? 1.5 : 1.15); }
        float mw = smoothstep(.50, .78, fbm(p0 * 3.2 + sd * 2.3)) * (.35 + .65 * h1(vec3(sd, 6., 2.)));   /* played with: patches rubbed dull */ acc = mix(acc, lit * vec3(.50, .51, .50), mw * .20);
        vec3 rf = ENV(R, .02 + .30 * mw) * mix(1., ao, .7) * (1. - .45 * mw); vec3 H = normalize(E + S); o = vec4(mix(acc, rf, fr), 1); return;
    }
    if (k == 31u) R = reflect(-E, gn);
    if (k == 16u) { sh = shadow(wp + S * .004, S); vec3 tint = hex(GEMC[int(sd) % 8]); vec3 l = normalize(ln), D = qi(iq, -E); if (dot(l, D) > 0.) l = -l; float f0 = .08 + .92 * pow(1. - clamp(-dot(l, D), 0., 1.), 5.); vec3 d = refract(D, l, 1. / 1.77), x = q, acc = vec3(0), T = vec3(1), ab = -log(max(tint, vec3(.02))) * .30; for (int i = 0; i < 4; i++) { vec3 m; float t = gemHit(x, d, m); x += d * t; T *= exp(-ab * t); vec3 e = refract(d, -m, 1.77); if (dot(e, e) > .1) { vec3 w = qr(iq, e); acc += T * (i == 3 ? 1. : .85) * ENV(w, .06); T *= .15; } d = reflect(d, m); x -= m * 1e-3; } acc += T * tint * (key * sh + amb) * .25; o = vec4(mix(acc * 1.15 + tint * .05 * key * sh, ENV(R, .03), f0), 1); return; }

    vec3 H = normalize(E + S); float a2 = clamp(rough * rough + .03, .0, 1.); a2 *= a2; float nh = max(dot(n, H), 0.), D = a2 / (3.1416 * pow(nh * nh * (a2 - 1.) + 1., 2.)), nl = max(ndl, 0.); vec3 F0 = mix(vec3(.04), c, metal), Fe = F0 + (max(vec3(1. - rough), F0) - F0) * fr;
    float occ = mix(1., ao, .85); vec3 env = ENV(R, rough); if (k == 34u) { env = room(wp, R, .7); env = mix(vec3(dot(env, vec3(.3, .6, .1))), env, .35); } vec3 spec = env * Fe * occ + key * sh * nl * min(D, 12.) * F0 * .30; vec3 r = c * (1. - metal) * dif + spec;
    if (it && metal < .5) r += c * key * .05 * ao;
    if (any(isnan(r)) || any(isinf(r))) r = c; if (yd) { vec3 d = wp - v.eye.xyz; float l = length(d); r = mix(r, sky(vec3(d.x / l, .04, d.z / l)), 1. - exp(-l * .0035)); }   /* haze */
    o = vec4(max(r, vec3(0)), 1);
}
