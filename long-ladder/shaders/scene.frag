#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 wn; layout(location = 2) in vec4 col; layout(location = 3) in vec3 lp; layout(location = 4) flat in uvec4 mat; layout(location = 5) in vec2 uv; layout(location = 6) flat in float ix;
layout(location = 0) out vec4 o;
// OPERAND's light and surfaces (../operand/shaders: mesh, land, water, common), with the colors of Selvage, its desert halo.
// Grain is finer here because one tile is about 1.8 of its meters
const float SC = 1.8;
const vec3 AIR = vec3(.90, .75, .55), LOW = vec3(.60, .47, .29), MID = vec3(.72, .58, .37), TOP = vec3(.80, .68, .48), CLIFF = vec3(.48, .34, .23); const float AIRY = .55;
float hash(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
float noise(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3. - 2. * f);
    return mix(mix(mix(hash(i), hash(i + vec3(1, 0, 0)), f.x), mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), f.x), mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
float fbm(vec3 p) { return noise(p) * .5 + noise(p * 2.03 + 7.1) * .27 + noise(p * 4.1 + 3.7) * .15 + noise(p * 8.3) * .08; }
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
float SPOT = 1.;   // how much of the lamp's light gets here; 1 under the sun
float shadowAt(vec3 p, vec3 n) { vec4 q = views[view].svp * vec4(p + n * .02, 1); q.xyz /= q.w; vec2 t2 = q.xy * .5 + .5; if (any(lessThan(t2, vec2(0))) || any(greaterThan(t2, vec2(1)))) return 1.; float s = 0., t = 1. / 4096.;
    float a = hash(vec3(gl_FragCoord.xy, 7.7)) * 6.28; mat2 m = mat2(cos(a), sin(a), -sin(a), cos(a)); const vec2 k[8] = vec2[8](vec2(-.3, .2), vec2(.5, -.4), vec2(-.6, -.6), vec2(.8, .5), vec2(.1, .95), vec2(-.95, .3), vec2(.2, -.9), vec2(.95, -.1));
    for (int i = 0; i < 8; i++) s += texture(shadowTex, vec3(t2 + m * k[i] * t * 3.5, q.z - .0012)); return s / 8.; }
vec3 airGlow(vec3 d, vec3 S, vec3 sc) { float rim = pow(1. - clamp(abs(d.y), 0., 1.), 3.), s = max(dot(d, S), 0.); return (AIR * (.16 + .55 * rim) + sc * (pow(s, 12.) * .30 + pow(s, 90.) * .5)) * AIRY; }
vec3 lightAt(vec3 p, vec3 n, vec3 gn, vec3 S, vec3 sc, float occ, out float sk) {
    sk = dot(gn, S) > 0. ? shadowAt(p, gn) * SPOT : 0.; vec3 c = sc * (max(dot(n, S), 0.) * sk * 1.62); return c + mix(MID * .5 + .08, AIR * .34 + .17, .5 + .5 * n.y) * occ * views[view].amb.yzw * mix(.15, 1., SPOT);
}
vec3 stars(vec3 d, float n, float keep, float r) {   // one star in some cells, small and still
    vec3 p = d * n, i = floor(p), c = vec3(0); float h = hash(i + 3.1); if (h < keep) return c; vec3 at = i + .3 + .4 * vec3(hash(i + 11.), hash(i + 23.), hash(i + 37.)); float l = length(p - normalize(at) * length(p)), k = (h - keep) / (1. - keep), w = max(r * (.4 + .8 * k * k), length(fwidth(p)) * .55);
    return mix(vec3(.62, .75, 1.), vec3(1., .74, .48), hash(i + 51.)) * smoothstep(w, w * .35, l) * (.25 + 1.6 * k * k * k);
}
vec3 space(vec3 d, float T) {
    float a = T * .0012, s = sin(a), c = cos(a); d = vec3(d.x * c - d.z * s, d.y, d.x * s + d.z * c); float f = fbm(d * 2.3 + 4.), g = fbm(d * 5.5 + f * 2.);
    vec3 r = mix(vec3(.0045, .0048, .0065), vec3(.058, .034, .022), smoothstep(.42, .78, f) * (.4 + .9 * g)); r += vec3(.030, .020, .034) * smoothstep(.55, .85, g) * .5; r *= 1. - .5 * smoothstep(.52, .70, noise(d * 7. + 2.)) * smoothstep(.4, .7, f);
    return r * 1.5 + stars(d, 46., .88, .085) * 1.6 + stars(d, 95., .84, .13) * .9 + stars(d, 17., .965, .045) * 2.4;
}
void main() {
    View v = views[view]; vec3 E = normalize(v.eye.xyz - wp), n = normalize(wn), S = v.sun.xyz, sc = v.sunC.rgb; if (dot(n, E) < 0.) n = -n; vec3 gn = n; float T = v.misc.x, sk; vec3 c = lin(col.rgb); uint k = mat.z;
    if (v.sun.w > .5) { S = normalize(v.sun.xyz - wp); float off = length(max(abs(wp.xz - v.misc.yz) - vec2(v.eye.w, v.sunC.w), 0.)); SPOT = 1. - smoothstep(0., 2.7, off); SPOT *= SPOT * mix(1., mix(.34, 1., smoothstep(-1.15, .1, wp.y)), step(.001, off)); if (k == 75u) { o = vec4(.004, .0045, .006, 1); return; } }
    if (k == 75u) { o = vec4(space(-E, T), 1); return; }
    if (flag == 2u) { float s = fract((gl_FragCoord.x + gl_FragCoord.y) / 7.); o = vec4(mix(c, vec3(1), .12) * 1.5, s < .55 ? .80 : .30); return; }   // hidden behind something: it shines through, hatched
    if (k <= 54u && k != 41u) c *= 1.5;
    if (k == 6u || k == 50u) { o = vec4(c, col.a); return; }   // marks on the ground
    if (k == 30u) { o = vec4(c * 1.8, 1); return; }
    if (k == 73u) { o = vec4(c * 2.8, 1); return; }
    if (k == 51u) {   // a dot in the middle of a tile
        float d = length(lp.xz), w = fwidth(d); o = vec4(c, col.a * smoothstep(w, -w, d - .085)); return; }
    if (k == 52u) {   // a cross: something is in the way
        vec2 q = abs(lp.xz); float d = max(abs(q.x - q.y) * .707 - .05, max(q.x, q.y) - .27), w = fwidth(d); o = vec4(c, col.a * smoothstep(w, -w, d)); return; }
    if (k == 53u) {   // a square with its corners cut, like the panels
        vec2 q = abs(lp.xz); float d = max(max(q.x, q.y) - .46, (q.x + q.y - .80) * .707), w = fwidth(d); o = vec4(c, col.a * (smoothstep(w, -w, d) * .50 + .50 * smoothstep(w, -w, abs(d + .025) - .016))); return; }
    if (k == 54u) { float d = length(lp.xz); o = vec4(c, col.a * smoothstep(.5, .05, d)); return; }
    vec3 P = wp * SC;
    if (k == 41u || k == 60u) {   // sand: soft drifts, small bumps, grit
        if (n.y < .5) { float d = noise(P * 4.3); c = CLIFF * (.82 + .28 * noise(vec3(wp.y * 9., P.x * .7 + P.z * .7, 3.))) * (.75 + .5 * d); o = vec4(c * lightAt(wp, n, gn, S, sc, .55, sk), 1); return; }
        float a = fbm(P * .16), b = fbm(P * .55 + 9.), d = noise(P * 4.3) * .6 + noise(P * 9.7) * .4, wide = max(length(dFdx(P)), length(dFdy(P))), f1 = 1. - smoothstep(.05, .16, wide), f2 = 1. - smoothstep(.025, .08, wide); const float e = .12, e2 = .3;
        float h0 = noise(P * 2.6); n = normalize(n - (vec3(noise((P + vec3(e, 0, 0)) * 2.6), h0, noise((P + vec3(0, 0, e)) * 2.6)) - h0) * .8); vec3 q = P * 7.3; float g0 = noise(q), g1 = noise(P * 15.7 + 5.); n = normalize(n - (vec3(noise(q + vec3(e2, 0, 0)), g0, noise(q + vec3(0, 0, e2))) - g0) * .55 * f1);
        float t = .15 + (a - .5) * 1.3; vec3 s = mix(LOW, MID, smoothstep(-1.1, .1, t)); s = mix(s, TOP, smoothstep(.35, 1.5, t)); s *= .72 + .36 * b + .20 * d; s = mix(s, mix(CLIFF, MID, .45) * (.8 + .3 * d), smoothstep(.56, .70, b) * .5); s *= 1. + (g0 - .5) * .55 * f1 + (g1 - .5) * .75 * f2;
        if (k == 41u) { vec2 g = abs(fract(wp.xz) - .5), w = fwidth(wp.xz) + 1e-5; vec2 l = 1. - smoothstep(w * .6, w * 1.7 + .004, g); s *= 1.03 * c; s = mix(s, s * .52, max(l.x, l.y) * .75); }   // the building grid
        else s *= .90 * c;
        o = vec4(s * lightAt(wp, n, gn, S, sc, .75 + .25 * d, sk), 1); return;
    }
    if (k == 61u) {   // the canal. ix: which of its sides are land
        vec3 w1 = P * 1.1 + vec3(T * .5, T * .3, -T * .4), w2 = P * 2.7 - vec3(T * .4, -T * .5, T * .3); const float e = .15; float h0 = noise(w1) + noise(w2) * .5; vec3 gr = vec3(noise(w1 + vec3(e, 0, 0)) + noise(w2 + vec3(e, 0, 0)) * .5, h0, noise(w1 + vec3(0, 0, e)) + noise(w2 + vec3(0, 0, e)) * .5) - h0; n = normalize(vec3(0, 1, 0) - gr * .75);
        uint m = uint(ix + .5); float shore = 1.; if ((m & 1u) > 0u) shore = min(shore, .5 - lp.x); if ((m & 2u) > 0u) shore = min(shore, .5 - lp.z); if ((m & 4u) > 0u) shore = min(shore, .5 + lp.x); if ((m & 8u) > 0u) shore = min(shore, .5 + lp.z); for (int i = 0; i < 4; i++) if ((m & (16u << i)) > 0u) shore = min(shore, length(vec2((i & 1) > 0 ? .5 - lp.x : .5 + lp.x, (i & 2) > 0 ? .5 - lp.z : .5 + lp.z)));
        float fr = .03 + .97 * pow(1. - max(dot(n, E), 0.), 5.); vec3 l = lightAt(wp, n, gn, S, sc, 1., sk), R = reflect(-E, n); R.y = abs(R.y); vec3 deep = vec3(.05, .24, .31), shallow = vec3(.24, .40, .36); if (col.r < .95) { deep = c; shallow = c * 1.5; } vec3 r = mix(shallow, deep, smoothstep(.0, .42, shore + (noise(P * 1.3) - .5) * .2)) * l * .8; r = mix(r, airGlow(R, S, sc) * 1.1 + .05, fr + .04) + sc * pow(max(dot(R, S), 0.), 260.) * 5. * sk;
        float foam = smoothstep(.13, .0, shore + (noise(P * 3.4 + T * .25) - .5) * .16); o = vec4(mix(r, vec3(.9) * l, foam * .55), 1); return;
    }
    if (k == 62u) {   // ice: pale and smooth, long cracks inside, a skin of frost along the building grid
        if (n.y < .5) { o = vec4(vec3(.22, .42, .52) * lightAt(wp, n, gn, S, sc, .6, sk), 1); return; }
        vec2 q = wp.xz * 1.35 + (noise(P * .9) - .5) * .9; float a = abs(fract(q.x * .62 + q.y * .23 + noise(P * .45) * .8) - .5), b = abs(fract(q.y * .55 - q.x * .31 + noise(P * .38 + 4.) * .9) - .5), w = fwidth(q.x) + .004, cr = max(1. - smoothstep(0., .014 + w, a), .7 * (1. - smoothstep(0., .010 + w, b)));
        float f = fbm(P * .8 + 3.), d = noise(P * 5.3); vec2 g = abs(fract(wp.xz) - .5), gw = fwidth(wp.xz) + 1e-5, gl = 1. - smoothstep(gw * .6, gw * 1.7 + .004, g); vec3 s = mix(vec3(.085, .30, .47), vec3(.26, .53, .68), smoothstep(.25, .75, f)); s = mix(s, vec3(.72, .90, .97), cr * .75); s = mix(s, vec3(.55, .76, .85), smoothstep(.62, .80, noise(P * 1.7 + 8.) * .7 + d * .3) * .40); s = mix(s, s * .62, max(gl.x, gl.y) * .7);
        n = normalize(n + (vec3(noise(P * 1.3), .5, noise(P * 1.3 + 9.)) - .5) * .10); vec3 l = lightAt(wp, n, gn, S, sc, 1., sk), R = reflect(-E, n); R.y = abs(R.y); float fr = .04 + .96 * pow(1. - max(dot(n, E), 0.), 5.);
        o = vec4(s * l * .92 + (airGlow(R, S, sc) + .10) * (fr + .06) + sc * pow(max(dot(R, S), 0.), 180.) * 3. * sk, 1); return;
    }
    if (k == 76u) {   // the test rooms' concrete: its lightness is its height, so shadows hardly darken what lies flat. Layers half a tile thick, with a gap between them
        c *= .93 + .14 * fbm(P * .42 + 3.); c *= .97 + .06 * noise(P * 11.); bool flat1 = n.y > .45; if (flat1) n = normalize(mix(n, vec3(0, 1, 0), .30)); vec2 g = abs(fract(wp.xz) - .5), w = fwidth(wp.xz) + 1e-5, l2 = 1. - smoothstep(w * .7, w * 1.8 + .006, g); float y = wp.y * 2., yw = fwidth(y) + .01;
        if (flat1) { if (abs(wp.y) < .01) c *= 1. - .42 * max(l2.x, l2.y); } else c *= .60 * (1. - .72 * (1. - smoothstep(.035, .035 + yw * 1.5, abs(y - round(y)))));
        vec3 l = lightAt(wp, n, gn, S, sc, .9, sk); if (flat1) l += sc * (max(dot(n, S), 0.) * (1. - sk) * 1.62 * .68); o = vec4(c * l, 1); return;
    }
    if (k >= 80u && k <= 95u) {   // the surfaces of the themes (src/themes.h)
        float gl = .04, hard = 30., wide = max(length(dFdx(P)), length(dFdy(P))), fine = 1. - smoothstep(.03, .13, wide), top = step(.6, n.y); vec2 xz = wp.xz;
        if (k == 80u) { float a = noise(P * 17.), b = noise(P * 31. + 5.), m = fbm(P * .5); c *= .80 + .24 * m + (.42 * (a - .5) + .40 * (b - .5)) * fine; }   // gravel, soil, sugar
        else if (k == 81u) { float a = noise(P * 8.3), b = noise(P * 17.7 + 3.), m = fbm(P * .7); const float e = .05; n = normalize(n - (vec3(noise((P + vec3(e, 0, 0)) * 8.3), noise((P + vec3(0, e, 0)) * 8.3), noise((P + vec3(0, 0, e)) * 8.3)) - a) * 1.5); c *= (.42 + .62 * a + .42 * (b - .3) * fine) * (.72 + .6 * m); c += c * vec3(.35, .30, 0) * smoothstep(.62, .9, b) * fine; }   // leaves
        else if (k == 82u) { float v = abs(noise(P * 1.1 + fbm(P * 1.7) * 2.6) - .5), u = abs(noise(P * 2.6 + fbm(P * 2.3 + 4.) * 2. + 9.) - .5); c *= .95 + .10 * fbm(P); c *= 1. - .22 * smoothstep(.055, .0, v) - .10 * smoothstep(.035, .0, u); gl = .22; hard = 70.; }   // marble
        else if (k == 83u) { float a = noise(P * 9.), b = noise(P * 21. + 2.); c *= .86 + .26 * fbm(P * 1.3); c *= 1. - .42 * smoothstep(.60, .78, a) - .30 * smoothstep(.62, .80, b) * fine; }   // sponge cake
        else if (k == 84u || k == 85u) { vec3 q = k == 84u ? lp : lp.zyx; q += floor(wp.xzx + .5) * 3.7; float a = noise(q * vec3(2.2, 24., 24.)), b = noise(q * vec3(5., 70., 70.)); c *= .70 + .42 * a + .22 * b * fine; gl = .06; }   // wood, along x or z
        else if (k == 86u) {   // mosaic: a border round every tile and a little star in it
            vec2 g = fract(xz + .5) * 12., id = floor(g), f = abs(fract(g) - .5), w = fwidth(g); vec2 h = abs(id - 5.5); float r = max(h.x, h.y), d = h.x + h.y; float q = hash(vec3(floor((xz + .5) * 12.), 3.)); vec3 t = c * (.80 + .38 * q); if (r > 5.) t = lin(vec3(.33, .43, .47)) * (.75 + .5 * q); else if (d < 2.5) t = lin(vec3(.62, .30, .20)) * (.8 + .4 * q);
            float gr = max(smoothstep(.40 - w.x * .5, .40 + w.x * .5, f.x), smoothstep(.40 - w.y * .5, .40 + w.y * .5, f.y)); c = top > 0. ? mix(t, vec3(.40, .34, .25), gr * .45) : c * .8; gl = .10; hard = 60.; }
        else if (k == 87u) { float a = noise(P * 13.), b = noise(P * 29.), m = fbm(P * .35); float s = smoothstep(-.12, .12, sin(xz.x * 3.1416 * .8)); c *= (.62 + .30 * m + .10 * s) * (1. + (.5 * (a - .5) + .5 * (b - .5)) * fine); }   // a mown lawn
        else if (k == 88u) { vec2 s = step(.5, fract(xz * .42)); c = mix(c * 1.12, c * .78, (s.x + s.y) * .5); float t = .5 + .5 * sin(xz.x * 160.) * sin(xz.y * 160.); c *= 1. - .10 * t * fine; }   // a tablecloth
        else if (k == 89u) {   // wet planks, along x
            float y = (xz.y + .5) * 4., i = floor(y), f = abs(fract(y) - .5), w = fwidth(y), x = xz.x * .37 + hash(vec3(i, 1., 7.)) * 9.; float j = abs(fract(x) - .5), wj = fwidth(x); float a = noise(vec3(xz.x * 3., i * 7., y * 9.)), b = noise(vec3(xz.x * 9., i * 3., y * 26.)); c *= .62 + .30 * hash(vec3(i, floor(x), 2.)) + .30 * a + .16 * b * fine; if (top > 0.) c *= 1. - .72 * max(smoothstep(.46 - w, .46 + w, f), smoothstep(.492 - wj, .492 + wj, j)); float pud = smoothstep(.52, .66, fbm(P * .45 + 2.)); c *= 1. - .35 * pud; gl = mix(.10, .75, pud); hard = 60.; }
        else if (k == 90u) { float a = noise(P * 1.5 + vec3(T * .1, 0, 0)); n = normalize(n + (vec3(noise(P * 1.7 + T * .12), .5, noise(P * 1.7 + 9.)) - .5) * .22); c = mix(vec3(.42, .012, .045), vec3(.62, .05, .09), a); gl = 1.; hard = 150.; }   // raspberry sauce
        else if (k == 91u) {   // a parquet floor, along x
            float y = (xz.y + .5) * 5., i = floor(y), f = abs(fract(y) - .5), w = fwidth(y), x = xz.x * .55 + hash(vec3(i, 4., 7.)) * 9.; float j = abs(fract(x) - .5), wj = fwidth(x); float a = noise(vec3(xz.x * 2.5, i * 5., y * 7.)), b = noise(vec3(xz.x * 7., i * 9., y * 30.)); c *= .68 + .24 * hash(vec3(i, floor(x), 5.)) + .20 * a + .10 * b * fine; if (top > 0.) c *= 1. - .45 * max(smoothstep(.475 - w, .475 + w, f), smoothstep(.494 - wj, .494 + wj, j)); gl = .16; hard = 50.; }
        else if (k == 92u) { float a = noise(P * 19.), m = fbm(P * .4); c *= .72 + .30 * m + .40 * (a - .5) * fine; }   // a street
        else if (k == 93u) { gl = .16; hard = 45.; if (abs(wp.y) < .01) { vec2 g = abs(fract(xz) - .5), w = fwidth(xz) + 1e-5, l2 = 1. - smoothstep(w * .7, w * 1.8 + .008, g); c *= 1. - .24 * max(l2.x, l2.y); } }   // icing, glaze
        else if (k == 94u) { c *= .74 + .36 * fbm(P * 1.1) + .14 * (noise(P * 12.) - .5) * fine; if (top < .5) { float y = (wp.y + 9.) * 4., i = floor(y), x = (xz.x + xz.y) * 1.5 + .5 * mod(i, 2.) + hash(vec3(i, 2., 2.)) * .3; vec2 f = abs(fract(vec2(x, y)) - .5), w = fwidth(vec2(x, y)); c *= .86 + .24 * hash(vec3(i, floor(x), 1.)); c *= 1. - .35 * max(smoothstep(.48 - w.x, .48 + w.x, f.x), smoothstep(.46 - w.y, .46 + w.y, f.y)); } }   // cut stone
        else { vec2 q = top > 0. ? xz * vec2(4., 8.) : vec2((xz.x + xz.y) * 4., (wp.y + 9.) * 9.); float i = floor(q.y); q.x += .5 * mod(i, 2.); vec2 f = abs(fract(q) - .5), w = fwidth(q); c *= .74 + .50 * hash(vec3(i, floor(q.x), 6.)); c *= .88 + .24 * noise(P * 9.); c = mix(c, vec3(.42, .36, .28), .75 * max(smoothstep(.455 - w.x, .455 + w.x, f.x), smoothstep(.42 - w.y, .42 + w.y, f.y))); }   // bricks
        float occ = .62 + .38 * smoothstep(-.8, .8, wp.y); vec3 l = lightAt(wp, n, gn, S, sc, occ, sk), R = reflect(-E, n); float fr = pow(1. - max(dot(n, E), 0.), 4.), sp = dot(gn, S) > 0. ? max(dot(n, normalize(S + E)), 0.) : 0.; vec3 env = (airGlow(R, S, sc) + vec3(.35, .37, .40) * smoothstep(-.3, .6, R.y)) * mix(.12, 1., SPOT);
        o = vec4(c * l + env * gl * (.10 + .9 * fr) + sc * pow(sp, hard) * gl * 1.3 * sk, 1); return;
    }
    // everything that was built: 70 paint, 71 bare metal, 72 glass
    if (k == 74u) {   // concrete: stains, pores, the seams of its boards, and on the floor the joints between the tiles
        float wide = max(length(dFdx(P)), length(dFdy(P))), near1 = 1. - smoothstep(.03, .11, wide); c *= .78 + .40 * fbm(P * .42 + 3.); c *= 1. - .15 * smoothstep(.70, .86, noise(P * 15.)) * near1; vec2 g = abs(fract(wp.xz) - .5), w = fwidth(wp.xz) + 1e-5, l = 1. - smoothstep(w * .7, w * 1.8 + .006, g); float y = fract(wp.y * 6.), yw = fwidth(wp.y * 6.) + .03;
        if (n.y > .5) { if (abs(wp.y) < .01) c *= 1. - .55 * max(l.x, l.y); } else c *= 1. - .20 * (1. - smoothstep(yw * .5, yw * 1.5, min(y, 1. - y)));
    }
    float grain = noise(P * 3.1) * .6 + noise(P * 11.) * .4; if (k != 72u) c *= .88 + .22 * grain; float occ = .55 + .45 * smoothstep(-.4, 1.2, wp.y * SC); vec3 l = lightAt(wp, n, gn, S, sc, occ, sk), R = reflect(-E, n), r; float fr = pow(1. - max(dot(n, E), 0.), 4.), sp = max(dot(n, normalize(S + E)), 0.); if (dot(gn, S) <= 0.) sp = 0.;
    vec3 env = (airGlow(R, S, sc) + vec3(.35, .37, .40) * smoothstep(-.3, .6, R.y)) * mix(.12, 1., SPOT);
    if (k == 72u) r = c * l * .5 + env * (.35 + .9 * fr) + sc * pow(sp, 220.) * 5. * sk; else if (k == 71u) r = c * l * .62 + c * env * (.9 + fr) + sc * c * pow(sp, 48.) * 1.8 * sk; else r = c * l + env * fr * .10 + sc * pow(sp, 30.) * .10 * sk;
    o = vec4(max(r, vec3(0)), 1);
}
