#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "wall.glsl"
layout(set = 0, binding = 1) uniform sampler2DShadow sh;
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec4 vC; layout(location = 3) in vec3 vM; layout(location = 4) in vec2 vUV; layout(location = 5) flat in int vK; layout(location = 6) flat in int vS;
layout(location = 0) out vec4 o;
// what is cut into the metal, see relief.h. vS: which sheet, counted from 1, or 0 for none; then vUV is a place on it in cm
layout(std430, set = 0, binding = 7) readonly buffer RB { uint rl[]; };
uint sAt; ivec2 sN; vec2 sCm; float sD, sPat; int sLv; bool sWrap;
void openSheet(int s) { int h = (s - 1) * 12; sAt = rl[h]; sN = ivec2(rl[h + 1] & 0xffffu, rl[h + 1] >> 16); sCm = vec2(uintBitsToFloat(rl[h + 2]), uintBitsToFloat(rl[h + 3])); sD = uintBitsToFloat(rl[h + 4]); sWrap = (rl[h + 5] & 1u) != 0u; sLv = int(rl[h + 5] >> 8); sPat = uintBitsToFloat(rl[h + 10]); }
vec3 sheetAt(int l, vec2 cm) {   // depth and the two fillings, smoothly between texels
    uint at = sAt; ivec2 n = sN; for (int i = 0; i < l; i++) { at += uint(n.x * n.y); n >>= 1; } vec2 q = (cm / sCm + .5) * vec2(n) - .5, f = fract(q); ivec2 p = ivec2(floor(q)); vec3 r[4];
    for (int k = 0; k < 4; k++) { ivec2 t = p + ivec2(k & 1, k >> 1); t.x = sWrap ? ((t.x % n.x) + n.x) % n.x : clamp(t.x, 0, n.x - 1); t.y = clamp(t.y, 0, n.y - 1); uint v = rl[at + uint(t.y * n.x + t.x)]; r[k] = vec3(float(v & 0xffffu) / 65535., float((v >> 16) & 255u) / 255., float(v >> 24) / 255.); }
    return mix(mix(r[0], r[1], f.x), mix(r[2], r[3], f.x), f.y);
}
vec3 sheetIn(float l, vec2 cm) { int a = int(l); return mix(sheetAt(a, cm), sheetAt(min(a + 1, sLv - 1), cm), l - float(a)); }
vec3 unpack(uint c) { vec3 v = vec3(float(c & 255u), float((c >> 8) & 255u), float((c >> 16) & 255u)) / 255.; return v * v; }
// kinds: 0 plain, 1 wood, 2 worked metal, 3 leather, 4 spinning lap, 5 skin, 6 charcoal, 7 glowing, 8 velvet, 9 rainbow titanium, 10 meteorite, and those of relief.h: 11 carbon fiber, 12 damascus, 13 banded stone, 14 speckled stone, 15 opal, 16 mother of pearl, 17 enamel, 18 glows in the dark, 19 brushed from the middle out, 20 cloth, 21 epoxy resin with glitter, 22 beetle shell, 23 plasma, 24 to 26 resin with pressed flowers, a beach or a galaxy in it, 27 clear acrylic or glass, 28 glitter, 29 hologram foil, 30 the lens of sunglasses, 31 concrete, 32 tortoiseshell acetate
// a painted nail, see nails.h: twelve numbers a spot, mixed between spots and between the sizes the sheet is kept in
struct Nail { vec4 a, b, c; }; int nH; uint nAt; ivec2 nN;
vec4 bytes(uint v) { return vec4(uvec4(v, v >> 8, v >> 16, v >> 24) & 255u) / 255.; }
Nail nailAt(int l, vec2 uv) {
    uint at = nAt; ivec2 n = nN; for (int i = 0; i < l; i++) { at += uint(n.x * n.y) * 3u; n >>= 1; } vec2 q = uv * vec2(n) - .5, f = fract(q); ivec2 p = ivec2(floor(q)); Nail r = Nail(vec4(0), vec4(0), vec4(0));
    for (int k = 0; k < 4; k++) { ivec2 t = clamp(p + ivec2(k & 1, k >> 1), ivec2(0), n - 1); uint i = at + uint(t.y * n.x + t.x) * 3u; float w = ((k & 1) == 0 ? 1. - f.x : f.x) * (k < 2 ? 1. - f.y : f.y); r.a += w * bytes(rl[i]); r.b += w * bytes(rl[i + 1u]); r.c += w * bytes(rl[i + 2u]); } return r;
}
float nailH(int l, vec2 uv) { uint at = nAt; ivec2 n = nN; for (int i = 0; i < l; i++) { at += uint(n.x * n.y) * 3u; n >>= 1; } vec2 q = uv * vec2(n) - .5, f = fract(q); ivec2 p = ivec2(floor(q)); float s = 0.; for (int k = 0; k < 4; k++) { ivec2 t = clamp(p + ivec2(k & 1, k >> 1), ivec2(0), n - 1); s += ((k & 1) == 0 ? 1. - f.x : f.x) * (k < 2 ? 1. - f.y : f.y) * float((rl[at + uint(t.y * n.x + t.x) * 3u + 1u] >> 8) & 255u) / 255.; } return s; }
vec3 bumped(vec3 N, vec3 px, vec3 py, float h) { vec3 a = cross(py, N), b = cross(N, px); float d = dot(px, a); vec3 g = sign(d) * (dFdx(h) * a + dFdy(h) * b); return normalize(abs(d) * N - g); }
vec2 flower(vec2 p, vec3 h) {   // how much of a pressed flower or leaf is here, and how far from its middle. h: three numbers of its own
    p = mat2(cos(h.x * 6.28), sin(h.x * 6.28), -sin(h.x * 6.28), cos(h.x * 6.28)) * p; float r = length(p), a = atan(p.y, p.x); if (h.z > .74) { float w = .075 * sin(clamp((p.x + .24) / .48, 0., 1.) * 3.1416); return vec2(1. - smoothstep(-.008, .010, abs(p.y) - w), 1. + abs(p.y) / .075); }
    float n = h.z > .45 ? 5. : h.z > .2 ? 8. : 13., R = (.17 + .09 * h.y) * (.42 + .58 * pow(abs(cos(a * n * .5)), .55)); return vec2(1. - smoothstep(-.010, .010, r - R), r / (.17 + .09 * h.y));
}
float shadowAt(vec3 p, vec3 n) {
    vec4 q = u.shadow * vec4(p + n * .025, 1); vec2 uv = q.xy * .5 + .5; float s = 0.;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) s += texture(sh, vec3(uv + vec2(x, y) * 1.3 / 2048., q.z - .0006));
    return s / 25.;
}
vec3 envLab(vec3 d, float r, int m) {   // the room as metal sees it in the cut lab's other lights, blurred by its polish. Matches envGem
    if (m == 0) return env(d, r); float s = .02 + r * .8, k = 1. / (1. + r * 1.5);
    if (m == 1) { vec3 c = mix(vec3(.10, .09, .075), mix(vec3(1.15, 1.22, 1.30), vec3(.36, .62, 1.15), smoothstep(.1, 1., d.y)), smoothstep(-.06 - r * .5, .10 + r * .5, d.y)); c *= mix(.45, 1.2, smoothstep(.35, .65, vnoise(d * 3.2 + 4.))); return c + vec3(26., 24., 20.) * k * k * smoothstep(.985 - r * .5, .995, dot(d, normalize(vec3(-.42, .78, .46)))); }
    if (m == 4) return vec3(.028, .010, .080) + vec3(.55, .12, 2.3) * k * (softRect(d, normalize(vec3(-.5, .8, .3)), vec2(.75, .07), s, 0.) + softRect(d, normalize(vec3(.6, .7, .2)), vec2(.75, .07), s, 0.));
    vec3 c = mix(vec3(.040, .021, .012), vec3(.30, .175, .10), smoothstep(-.4, .9, d.y)), q = d * 6., i = floor(q); float h = hash1(i + 11.), t = length(fract(q) - .5 - (hash3(i + 5.) - .5) * .5); if (r > .6) return c * 1.3; return c + step(.52, h) * smoothstep(.20 + r * .5, .06 * (1. - min(r * 2., 1.)), t) * smoothstep(-.15, .15, d.y) * vec3(17., 9.5, 3.8) * (.6 + .8 * fract(h * 91.)) * k * .7;
}
void main() {
    gl_SampleMask[0] = 15;
    const int lm = int(u.misc.w + .5); const vec3 ambM = lm == 1 ? vec3(1.5, 1.6, 1.8) : lm == 2 ? vec3(.80, .46, .24) : lm == 4 ? vec3(.16, .05, .42) : vec3(1), keyM = lm == 1 ? vec3(1.5, 1.5, 1.5) : lm == 2 ? vec3(.42, .24, .11) : lm == 4 ? vec3(.06, .02, .20) : vec3(1);
    vec3 V = normalize(u.cam.xyz - vP), N = normalize(vN); if (dot(N, V) < 0.) N = -N;
    vec3 alb = vC.rgb; float rough = vM.x, metal = vM.y, em = vM.z, cave = 1.; int vK = vK; vec2 vUV = vUV;
    vec3 px = dFdx(vP), py = dFdy(vP); vec2 ux = dFdx(vUV), uy = dFdy(vUV); vec3 T = vec3(1, 0, 0), B = vec3(0, 1, 0);
    if (vS > 0 && vK != 33) {   // follow the look down into the cuts, then take the slope and the filling found there
        openSheet(vS); float det = ux.x * uy.y - ux.y * uy.x; if (sN.x > 0 && abs(det) > 1e-14) {
            T = (px * uy.y - py * ux.y) / det; B = (py * ux.x - px * uy.x) / det; float k = 1. / max(length(T), 1e-5); vec2 step1 = vec2(sN) / sCm; float lod = clamp(log2(max(length(ux * step1), length(uy * step1))) + .1, 0., float(sLv - 1)); int l0 = int(lod);
            vec2 go = -vec2(dot(V, T), dot(V, B)) * k * k / max(dot(V, N), .22) / k; float dep = 0.; vec2 uv = vUV; if (sD > .003 && lod < 3.5) { const int M = 12; float was = 0., h0 = sheetAt(l0, uv).x * sD; for (int i = 1; i <= M; i++) { float s = sD * float(i) / float(M); vec2 q = vUV + go * s; float h = sheetAt(l0, q).x * sD; if (s >= h) { float a = max(h0 - was, 0.), b = s - h, t = a / max(a + b, 1e-6); dep = mix(was, s, t); break; } was = s; h0 = h; dep = s; } uv = vUV + go * dep; }
            vec2 e = sCm / vec2(sN) * exp2(lod) * .75; vec3 c = sheetIn(lod, uv); float gx = (sheetIn(lod, uv + vec2(e.x, 0)).x - sheetIn(lod, uv - vec2(e.x, 0)).x) * sD / (2. * e.x), gy = (sheetIn(lod, uv + vec2(0, e.y)).x - sheetIn(lod, uv - vec2(0, e.y)).x) * sD / (2. * e.y);
            N = normalize(N + normalize(T) * gx + normalize(B) * gy); if (dot(N, V) < .02) N = normalize(N + V * (.03 - dot(N, V))); float near = sheetAt(min(l0 + 3, sLv - 1), uv).x; cave = 1. - .55 * clamp((c.x - near) * 1.6, 0., 1.) * clamp(sD / .02, 0., 1.);
            float dirt = sPat * smoothstep(.10, .55, max(c.x - near * .5, 0.) * 1.3); alb *= 1. - .93 * dirt; rough = mix(rough, .6, dirt); metal *= 1. - .92 * dirt;   // what is left black is no metal any more: it does not mirror the lamps
            int hd = (vS - 1) * 12; for (int f = 0; f < 2; f++) { float m = f == 0 ? c.y : c.z; if (m < .02) continue; uint a = rl[hd + 6 + f * 2], b = rl[hd + 7 + f * 2]; alb = mix(alb, unpack(a), m); rough = mix(rough, float(b & 255u) / 255., m); metal = mix(metal, float((b >> 8) & 255u) / 255., m); if (m > .5) vK = int(a >> 24); }
            vUV = uv;
        }
    }
    if (vK == 35) {   // the bench top and the mat of a UI theme: in full light they show exactly the color the theme asks for, and far off the top runs into the wall. metal: 1 takes the color of the shape, 0 that of the floor
        vec2 at = gl_FragCoord.xy / u.misc.yz; float S = shadowAt(vP, N), f = 1. - max(dot(N, V), 0.); bool own = metal > .5; vec3 c = own ? alb : u.fl.rgb; c *= mix(vec3(.50, .47, .46), vec3(1), S) * (.5 + .5 * min(max(dot(N, normalize(u.sun.xyz)), 0.) / .82, 1.12)) * (own ? 1. : .985 + .03 * vnoise(vP * 3.));
        c = c * wallLight(lm) + min(envLab(reflect(-V, N), .22, lm), vec3(1.5)) * u.vn.w * (.05 + .5 * f * f * f * f); if (!own) c = mix(c, wallHere(at) * wallLight(lm), smoothstep(1.5, 13., -vP.z + abs(vP.x) * .25)); o = vec4(untone(c, at), 0); return;
    }
    if (vK == 7) { o = vec4(alb * (1. + em * 8.), 1); return; }
    if (vK == 1) {
        float g = vnoise(vec3(vUV.x * .7, vUV.y * 9., 1.)) * .6 + vnoise(vec3(vUV.x * 2.5, vUV.y * 46., 4.)) * .4; float ring = .5 + .5 * sin(vUV.y * 7. + vnoise(vec3(vUV * vec2(.35, 1.1), 2.)) * 9.);
        alb *= mix(.55, 1.25, g) * mix(.78, 1.08, ring); rough = mix(.38, .62, g); float wear = vnoise(vec3(vUV * 1.7, 8.)); alb *= mix(.8, 1.1, wear);
    }
    if (vK == 2 || vK == 9) {
        float a = vnoise(vec3(vUV.x * 26., vUV.y * 190., 0.)) - .5, b = vnoise(vec3(vUV.x * 210., vUV.y * 24., 5.)) - .5, c = vnoise(vec3(vUV * 60., 9.)) - .5;
        N = normalize(N + (vec3(a, b, -a) * .9 + vec3(b, c, a) * .6) * rough * .75);
    }
    if (vK == 3) { float a = vnoise(vec3(vUV * 26., 1.)); alb *= .75 + .45 * a; rough = .55 + .3 * a; N = normalize(N + vec3(dFdx(a), 0, dFdy(a)) * .8); }
    if (vK == 4) { float r = length(vUV); alb *= .8 + .3 * vnoise(vec3(r * 60., 0, 0)); rough = .28 + .2 * vnoise(vec3(r * 90., 3, 0)); }
    if (vK == 5) { alb *= .92 + .16 * vnoise(vec3(vUV * 20., 0)); }
    if (vK == 6) { float a = vnoise(vP * 14.) * .6 + vnoise(vP * 41.) * .4; alb *= .4 + 1.1 * a; N = normalize(N + (hash3(floor(vP * 30.)) - .5) * .35); }
    if (vK == 9) { float f = max(dot(N, V), 0.), t = vUV.x * .32 + vUV.y * .6 + .55 * vnoise(vP * 1.3) + .35 * f; alb = .10 + .80 * pow(.5 + .5 * cos(6.2831853 * (t + vec3(0., .33, .67))), vec3(1.3)); }   // titanium with an oxide skin: its thickness, and so its color, drifts along the piece
    if (vK == 10) {   // iron from a meteorite, etched: crystals that took a million years per degree to cool, crossing at sixty degrees
        vec2 x = vUV * vec2(1., 1.) * 9.; float tone = .55, top = -1.; for (int i = 0; i < 3; i++) { float an = float(i) * 1.0472 + .35, a = dot(x, vec2(cos(an), sin(an))), b = dot(x, vec2(-sin(an), cos(an))); float row = floor(a * 1.7), h = hash1(vec3(row, float(i), floor(b * .28 + hash1(vec3(row, i, 5.)) * 7.))); if (h > top) { top = h; float e = abs(fract(a * 1.7) - .5); tone = mix(.42 + .42 * fract(h * 37.), .95, smoothstep(.40, .47, e)); } }
        alb *= tone * 1.25; rough = mix(rough, .30, .6) + .10 * (1. - tone);
    }
    if (vK == 11) { vec2 q = vUV * 26., i = floor(q), f = fract(q) - .5; bool up = mod(i.x + i.y, 4.) < 2.; float a = up ? f.x : f.y, w = .5 + .5 * sin((up ? vUV.y : vUV.x) * 900.); alb *= up ? 1.5 : .55; alb *= .8 + .4 * w; N = normalize(N + (up ? normalize(B) : normalize(T)) * a * .7); }   // carbon fiber: a twill, two over and two under
    if (vK == 12) { float w = vnoise(vec3(vUV * 3.1, 2.)) * 5. + vnoise(vec3(vUV * 9., 7.)) * 1.3, l = .5 + .5 * sin((vUV.y * 9. + w) * 6.2831853); l = smoothstep(.25, .75, l); alb *= mix(.28, 1.3, l); rough = mix(.38, .14, l); }   // damascus: two steels folded together, then etched
    if (vK == 13) { float w = vUV.y * 2.2 + vUV.x * .7 + vnoise(vec3(vUV * 2.6, 3.)) * 1.9, l = .5 + .5 * sin(w * 34.) * .6 + .5 * sin(w * 13. + 1.) * .4; alb *= mix(.34, 1.75, clamp(l, 0., 1.)); }
    if (vK == 14) { float n = vnoise(vec3(vUV * 14., 1.)), v = abs(vnoise(vec3(vUV * 7., 6.)) - .5); alb *= .7 + .6 * n; float gold = step(.82, vnoise(vec3(vUV * 62., 9.))); if (alb.b > alb.g * 2.) { alb = mix(alb, vec3(.80, .58, .22), gold); metal = gold; rough = mix(rough, .3, gold); alb = mix(alb, vec3(.55, .57, .62), .6 * smoothstep(.03, .0, v)); } else alb = mix(alb, vec3(.05, .032, .02), .85 * smoothstep(.035, .012, v)); }
    if (vK == 15) { vec2 q = vUV * 13.; vec2 i = floor(q); float best = 9., id = 0.; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = i + vec2(x, y); vec3 h = hash3(vec3(g, 3.)); float d = length(g + h.xy - q); if (d < best) { best = d; id = h.z; } } float f = fract(id * 7.3 + dot(N, V) * 1.6 + dot(V.xz, vec2(.7, .4))); vec3 c = .5 + .5 * cos(6.2831853 * (f + vec3(0., .33, .67))); alb = alb * .7 + c * c * mix(.15, .75, smoothstep(.35, .75, fract(id * 3.1 + V.x * 1.3 + V.y))); }
    if (vK == 16) { float t = vnoise(vec3(vUV * 5., 2.)) * 1.6 + vnoise(vec3(vUV * 15., 5.)) * .4 + dot(N, V) * .9; alb *= .72 + .42 * cos(6.2831853 * (t + vec3(0., .28, .55))) * .55 + .12; }
    if (vK == 19) { vec2 d = vUV / max(length(vUV), 1e-4); float a = atan(d.y, d.x), s = vnoise(vec3(a * 90., 1., 0.)) - .5 + (vnoise(vec3(a * 260., 4., 0.)) - .5) * .6; vec3 side = normalize(-d.y * T + d.x * B); N = normalize(N + side * s * .22); rough = max(rough, .16); }   // a sunburst dial: every scratch runs from the middle out, so the light gathers in fans
    if (vK == 20) { vec2 q = vUV * 34.; float w = sin(q.x * 6.2831853) * sin(q.y * 6.2831853); alb *= .8 + .35 * w; rough = .85; N = normalize(N + (normalize(T) * cos(q.x * 6.28) + normalize(B) * cos(q.y * 6.28)) * .18); }
    vec3 inside = vec3(0); float cov = 1.;   // cov: how much of what is behind it is hidden. Below 1 only some of the samples of a pixel are drawn, so nothing has to be sorted
    if (vK == 32) { float a = vnoise(vec3(vUV * 3.4, 2.)) * .65 + vnoise(vec3(vUV * 8.5, 7.)) * .35; alb = mix(alb, vec3(.022, .008, .004), smoothstep(.40, .60, a)); inside = alb * .35; }   // tortoiseshell acetate: dark clouds in amber
    if (vK == 21 && vM.y > .3) { metal = 0.; float f = max(dot(N, V), 0.); inside = alb * (.30 + .75 * pow(1. - f, 1.5) + .35 * smoothstep(.2, -.8, dot(N, normalize(u.sun.xyz)))) * ambM; alb *= .75; }   // gummy: no glitter, the light soaks through and comes out at the thin edges and on the far side
    else if (vK == 21) {   // clear epoxy: clouds of pigment and flakes of glitter hang at different depths, so they slide past each other when the piece turns
        float det = ux.x * uy.y - ux.y * uy.x; if (abs(det) > 1e-14) { T = normalize((px * uy.y - py * ux.y) / det); B = normalize((py * ux.x - px * uy.x) / det); }
        vec2 go = -vec2(dot(V, T), dot(V, B)) / (1.5 * max(dot(N, V), .38)), q = vUV + go * .16; float w = vnoise(vec3(q * 1.3, 2.)), s = vnoise(vec3(q * 2.3 + w * 3.4, 7.)), v = vnoise(vec3((vUV + go * .07) * 3.1 + s * 2.6, 4.)); vec3 pig = alb;
        alb = pig * mix(.30, 1.25, smoothstep(.25, .75, s)); alb = mix(alb, pig * .35 + vec3(.62), .55 * smoothstep(.62, .80, v)); vec3 Ls = normalize(u.sun.xyz);
        for (int l = 0; l < 4; l++) { float d = .03 + float(l) * .09, z = 11. + float(l) * 5.; vec2 g = (vUV + go * d) * z, i = floor(g); vec3 h = hash3(vec3(i, float(l) + 3.)); if (h.z < .60) continue; float r = length(fract(g) - .25 - .5 * h.xy), aa = max(fwidth(g.x) + fwidth(g.y), .001); float m = 1. - smoothstep(.17 - aa * .3, .17 + aa * .3, r); vec3 fn = normalize(N + (hash3(vec3(i, float(l) + 19.)) - .5) * 1.5), fr = reflect(-V, fn); vec3 tone = mix(vec3(1., .78, .42), pig * 1.2 + .25, step(.5, fract(h.z * 17.))); inside += tone * m * exp(-d * 3.) * (.16 + envLab(fr, .25, lm) * .35 + 5. * pow(max(dot(fr, Ls), 0.), 26.)); }
        inside += pig * pow(1. - max(dot(N, V), 0.), 2.) * .55 * ambM;
    }
    if (vK >= 24 && vK <= 26) {
        float det = ux.x * uy.y - ux.y * uy.x; if (abs(det) > 1e-14) { T = normalize((px * uy.y - py * ux.y) / det); B = normalize((py * ux.x - px * uy.x) / det); } vec2 go = -vec2(dot(V, T), dot(V, B)) / (1.5 * max(dot(N, V), .38)); vec3 pig = alb; const vec3 PET[6] = vec3[6](vec3(.30, .10, .55), vec3(.80, .74, .62), vec3(.80, .20, .34), vec3(.10, .24, .62), vec3(.86, .52, .05), vec3(.62, .05, .08));
        if (vK == 24) { alb = pig * (.80 + .35 * vnoise(vec3((vUV + go * .26) * 2.2, 3.))); for (int l = 0; l < 3; l++) { float z = .52 - float(l) * .04; for (int s = 1; s >= 0; s--) { vec2 q = (vUV + go * (.22 - float(l) * .08 + float(s) * .05) + float(s) * vec2(.018, .022)) / z + float(l) * 7.3, i = floor(q); for (int e = 0; e < 9; e++) { vec2 g = i + vec2(e % 3 - 1, e / 3 - 1); vec3 h = hash3(vec3(g, float(l) + 2.)), k = hash3(vec3(g, float(l) + 31.)); if (k.x > .70) continue; vec2 f = flower((q - g - .25 - .5 * k.yz) * z, h); if (f.x <= 0.) continue; if (s == 1) { alb *= 1. - .35 * f.x; continue; } vec3 c = f.y > 1. && h.z > .74 ? mix(vec3(.10, .26, .07), vec3(.22, .36, .10), fract(f.y * 3.)) : mix(PET[int(k.x * 8.5)] * 1.15, PET[int(k.x * 8.5)] * .55, smoothstep(.25, .95, f.y) * .7); if (h.z <= .74 && f.y < .27) c = mix(vec3(.62, .36, .03), vec3(.22, .10, .02), step(.17, f.y)); alb = mix(alb, c, f.x * .94); } } } }
        if (vK == 25) { vec2 q = vUV + go * .14, w = vUV + go * .03; float y = q.y + .20 * (vnoise(vec3(q * 1.3, 1.)) - .5); alb = mix(vec3(.62, .46, .28) * (.8 + .4 * vnoise(vec3(vUV * 46., 2.))), pig * 1.6 + .04, smoothstep(-.72, -.35, y)); alb = mix(alb, pig * vec3(.18, .30, .55), smoothstep(-.30, 1.0, y)); float foam = 0.; for (int k = 0; k < 5; k++) { float d = w.y - (-.70 + .44 * float(k) + .10 * sin(w.x * 2.3 + float(k) * 1.7) + .30 * (vnoise(vec3(w * 1.5, float(k) + 5.)) - .5)); foam = max(foam, smoothstep(.055, .015, abs(d)) * (.55 + .6 * vnoise(vec3(w * 15., 3.)))); foam = max(foam, smoothstep(.36, .0, d) * step(0., d) * smoothstep(.085, .02, abs(vnoise(vec3(w * 5.2, float(k))) - .5)) * .85); } alb = mix(alb, vec3(.86, .90, .90), clamp(foam, 0., 1.)); }
        if (vK == 26) { alb = pig * .10; vec2 a = vUV + go * .22, b = vUV + go * .10; float n = vnoise(vec3(a * 1.5 + vnoise(vec3(a * 3., 2.)) * .8, 1.)), m = vnoise(vec3(b * 2.1 + vnoise(vec3(b * 4.2, 6.)) * .9, 8.)); inside += (pig * 1.1 * smoothstep(.45, .85, n) + pig.brg * .9 * smoothstep(.52, .88, m) + vec3(.9, .75, .8) * pow(smoothstep(.55, .95, n * .6 + m * .5), 3.)) * .8; for (int l = 0; l < 4; l++) { float z = 7. + float(l) * 5.; vec2 g = (vUV + go * (.30 - float(l) * .07)) * z, i = floor(g); vec3 h = hash3(vec3(i, float(l) + 3.)); if (h.z < .55) continue; float r = length(fract(g) - .2 - .6 * h.xy), aa = max(fwidth(g.x) + fwidth(g.y), .001), R = .035 + .06 * fract(h.z * 31.); inside += mix(vec3(1., .85, .65), vec3(.7, .85, 1.), h.x) * (1. - smoothstep(R - aa * .2, R + aa * .5, r)) * R * R / max(R * R, aa * aa * .15) * 1.5; } }
    }
    if (vK == 22) { float f = max(dot(N, V), 0.), t = f * 1.25 + vnoise(vec3(vUV * 1.1, 3.)) * .7; vec3 c = .5 + .5 * cos(6.2831853 * (t + vec3(0., .33, .67))); alb = mix(alb, alb * .25 + c * c * .95, .30 + .60 * smoothstep(.0, .85, 1. - f * .75)); }   // a skin like a beetle's: its color depends on where one looks from
    if (vK == 23) { float f = max(dot(N, V), 0.); vec3 c = alb * (.85 + 1.5 * f * f) + vec3(.55) * pow(f, 5.); o = vec4(c * (lm == 4 ? 1.5 : 1.15), 1); return; }   // plasma behind thin glass
    if (vK == 27) {   // clear plastic or glass: what comes through is the room behind it, bent and tinted, brighter where the edge gathers the light. metal: how strongly it is tinted
        float f = max(dot(N, V), 0.), e = 1. - f; cov = mix(mix(.22, .66, smoothstep(.15, .6, metal)), .95, pow(e, 1.7)); vec3 Ls = normalize(u.sun.xyz), a = refract(-V, N, 1. / 1.5), b = refract(-V, normalize(N + (V - N * f) * .6), 1. / 1.42); vec3 path = pow(max(alb, vec3(.002)), vec3(mix(.35, 1.5, metal) * (.55 + 1.3 * f))); vec3 back = mix(vec3(.10, .11, .12), vec3(.42, .43, .46), smoothstep(-.7, .6, a.y + .5 * N.y)) * ambM;
        vec3 thru = envLab(a, .30, lm) * .30 + envLab(b, .10, lm) * .28 + back; float edge = smoothstep(.35, 1., e); inside = path * thru * (.62 + .9 * edge) + path * 3.2 * pow(max(dot(-N, Ls), 0.) * .6 + max(dot(b, Ls), 0.) * .5, 5.) * ambM; alb *= .10; metal = 0.; rough = min(rough, .06);
    }
    if (vK == 28) {   // glitter: a crowd of tiny flakes, each a mirror that looks its own way
        vec3 sum = vec3(0); vec3 Ls = normalize(u.sun.xyz), pig = alb; float far2 = clamp((max(length(ux), length(uy)) * 30. - .35) * 2., 0., 1.); for (int l = 0; l < 3; l++) { float z = 22. + float(l) * 15.; vec2 g = vUV * z + float(l) * 3.7, i = floor(g); vec3 h = hash3(vec3(i, float(l) + 3.)); vec3 fn = normalize(N + (hash3(vec3(i, float(l) + 23.)) - .5) * 1.9), fr = reflect(-V, fn); vec3 tone = mix(pig * 1.3 + .08, vec3(1), step(.80, h.x) * .7); tone *= .75 + .5 * cos(6.283 * (h.y + vec3(0., .33, .67))); sum += tone * (envLab(fr, .22, lm) * .30 + 7. * pow(max(dot(fr, Ls), 0.), 34.) * keyM); }
        inside = mix(sum * .55, pig * 1.1 * ambM, far2 * .6); alb = pig * .55; metal = 0.; rough = .35;
    }
    if (vK == 29) {   // hologram foil: a grating in little tiles. The color runs across it as the piece turns
        vec3 Ls = normalize(u.sun.xyz), hv = normalize(Ls + V); vec2 c = floor(vUV * 5.5), q = fract(vUV * 5.5) - .5; float tile = hash1(vec3(c, 2.)) * .22 + .10 * (abs(q.x) + abs(q.y)); float t = dot(vP, vec3(.33, .52, .21)) + dot(V, T) * 1.3 + dot(N, V) * 1.9 + dot(hv, N) * 1.2 + tile; vec3 c3 = .5 + .5 * cos(6.2831853 * (t + vec3(0., .33, .67))); alb = mix(alb, c3 * c3 * .95 + .10, .74); inside = c3 * c3 * .16 * ambM; metal = .82; rough = max(rough, .13);
    }
    if (vK == 30) {   // the lens of sunglasses, darker toward the top. metal: how much of a mirror it is
        float g = smoothstep(-1.4, 1.4, vUV.y), f = max(dot(N, V), 0.); vec3 deep = alb * mix(.70, .16, g); inside = deep * (envLab(refract(-V, N, .8), .4, lm) * .25 + .35 * ambM); vec3 c = mix(alb, .5 + .5 * cos(6.2831853 * (vUV.y * .16 + .9 * (1. - f) + vec3(.0, .2, .45))), .35); alb = mix(deep * .4, c, metal); rough = .035; cov = mix(.70 + .22 * g, 1., smoothstep(.2, .7, metal));
    }
    if (vK == 31) {   // cast concrete: sand, pores and the marks of the mold
        float n = vnoise(vec3(vUV * 3.1, 2.)), s = vnoise(vec3(vUV * 58., 5.)), p = smoothstep(.76, .86, vnoise(vec3(vUV * 13., 9.))); alb *= (.72 + .40 * n) * (.80 + .36 * s) * (1. - .62 * p); N = normalize(N + (vec3(s, vnoise(vec3(vUV * 58., 15.)), n) - .5) * .30); rough = .92;
    }
    float coatR = -1., glowK = 0., gel = 0.; vec3 N0 = N;
    if (vK == 33) {   // nail polish
        nH = (vS - 1) * 16; nAt = rl[nH]; nN = ivec2(rl[nH + 1] & 0xffffu, rl[nH + 1] >> 16); int lv = int(rl[nH + 2]); vec2 cm = vec2(uintBitsToFloat(rl[nH + 3]), uintBitsToFloat(rl[nH + 4])); float hdr[8]; for (int i = 0; i < 8; i++) hdr[i] = uintBitsToFloat(rl[nH + 5 + i]);
        float lod = clamp(log2(max(length(ux * vec2(nN)), length(uy * vec2(nN))) + 1e-6) - .15, 0., float(lv - 1)); int l0 = int(lod); Nail n0 = nailAt(l0, vUV), n1 = nailAt(min(l0 + 1, lv - 1), vUV); float lf = lod - float(l0); vec4 a = mix(n0.a, n1.a, lf), b = mix(n0.b, n1.b, lf), c = mix(n0.c, n1.c, lf);
        float det = ux.x * uy.y - ux.y * uy.x; if (abs(det) > 1e-14) { T = (px * uy.y - py * ux.y) / det; B = (py * ux.x - px * uy.x) / det; }
        vec2 e = exp2(float(l0)) / vec2(nN); float hs = .030 * .42, gx = (nailH(l0, vUV + vec2(e.x, 0)) - nailH(l0, vUV - vec2(e.x, 0))) * hs / (2. * e.x), gy = (nailH(l0, vUV + vec2(0, e.y)) - nailH(l0, vUV - vec2(0, e.y))) * hs / (2. * e.y); vec3 Tn = normalize(T), Bn = normalize(B); N = normalize(N - Tn * gx / max(length(T), 1e-4) - Bn * gy / max(length(B), 1e-4)); if (dot(N, V) < .02) N = normalize(N + V * (.03 - dot(N, V)));
        alb = a.rgb * a.rgb; metal = a.a; rough = b.x; coatR = hdr[2]; gel = hdr[7]; glowK = max(c.z, hdr[6]); float glit = max(b.z, hdr[4]), irid = max(b.w, hdr[5]), holo = max(c.x, hdr[3]), cat = c.y; vec2 q = vUV * cm; vec3 Ls = normalize(u.sun.xyz), hv = normalize(Ls + V); float f = max(dot(N, V), 0.);
        if (coatR > .3) rough = max(rough, coatR); if (coatR > .3) metal *= .55; N0 = normalize(mix(N, N0, gel));
        if (cat > .01) { vec2 p = (vUV - .5) * cm; float ca = cos(hdr[0]), sa = sin(hdr[0]); float d = p.x * ca + p.y * sa - hdr[1] + .55 * (dot(V, Tn) * ca + dot(V, Bn) * sa) + .10 * (vnoise(vec3(q * 2.2, 4.)) - .5); float w = mix(.75, .13, smoothstep(.55, .95, cat)), band = exp(-d * d / (w * w)); band += .22 * exp(-d * d / (w * w * 9.)); float dust = .55 + .9 * vnoise(vec3(q * 95., 2.)); alb = mix(alb, alb * .10 + (alb * 1.7 + .16) * band * dust, clamp(cat * 1.4, 0., 1.)); metal = mix(metal, .55 * clamp(band, 0., 1.), clamp(cat * 1.4, 0., 1.)); inside += (alb * .9 + .06) * band * band * cat * ambM * .55; glit *= .25 + band; }
        if (irid > .01) { float t = f * 1.05 + vUV.y * .30 + .22 * vnoise(vec3(q * 1.3, 3.)) + .15 * dot(hv, Tn); vec3 k = .5 + .5 * cos(6.2831853 * (t + vec3(0., .33, .67))); float lum = dot(alb, vec3(.3, .6, .1)); alb = mix(alb, alb * .45 + k * k * mix(.55, .75, lum) + lum * .12, irid * mix(.55, .85, 1. - f)); }
        if (holo > .01) { float s = dot(hv, Tn) + .25 * dot(hv, Bn), z = abs(s) * 4.2 + vUV.y * .12; vec3 k = clamp(vec3(1.5) - abs(4. * fract(z + .04) - vec3(3., 2., 1.)), 0., 1.) + clamp(vec3(1.5) - abs(4. * fract(z + .04) - vec3(3., 2., 1.) + 4.), 0., 1.); float g = .55 + .9 * hash1(floor(vec3(q * 130., 3.))); inside += k * holo * g * (.10 + .75 * exp(-s * s * 2.2) * pow(max(dot(N, hv), 0.), 3.)) * mix(vec3(1), alb * 2., .35) * ambM; alb *= 1. - .35 * holo; }
        if (glit > .01) { vec3 sum = vec3(0), pig = alb; float far2 = clamp((max(length(ux * cm), length(uy * cm)) * 26. - .30) * 1.6, 0., 1.); for (int l = 0; l < 3; l++) { float z = 27. + float(l) * 17.; vec2 g = q * z + float(l) * 3.7, i = floor(g); vec3 h = hash3(vec3(i, float(l) + 3.)); if (h.y > .25 + glit * .8) continue; vec3 fn = normalize(N + (hash3(vec3(i, float(l) + 23.)) - .5) * 1.7), fr = reflect(-V, fn); vec3 tone = mix(pig * 1.35 + .05, vec3(1), step(.84, h.x) * .6); tone *= .8 + .4 * cos(6.283 * (h.z + vec3(0., .33, .67))); sum += tone * (envLab(fr, .2, lm) * .26 + 7. * pow(max(dot(fr, Ls), 0.), 30.) * keyM); } inside += mix(sum * .5, pig * 1.1 * ambM, far2 * .6) * glit; alb = pig * (1. - .4 * glit); }
        if (c.w < .97) { float ed = 1. - f; cov = mix(c.w, 1., .85 * pow(ed, 2.2)); vec3 back = refract(-V, N, 1. / 1.45); inside += alb * (envLab(back, .25, lm) * .30 + .30 * ambM) * (1. - c.w); alb *= mix(.35, 1., c.w); }
    }
    if (vK == 34) {   // skin: pores, the creases over the joints, and veins of a slightly different tone
        float a = vnoise(vP * 5.), b = vnoise(vP * 17. + 3.); alb *= vec3(.93, .90, .89) + vec3(.14, .18, .20) * (a * .6 + b * .4); vec3 q = vP * 62.; float por = vnoise(q) * .6 + vnoise(q * 2.3 + 7.) * .4, s = vUV.x * 8.5 + (vnoise(vP * 9.) - .5) * 2.6, line = 1. - smoothstep(0., .34, abs(fract(s) - .5)); line *= smoothstep(.25, .6, vnoise(vec3(floor(s) * 3.1, vP.xz * 7.)));
        float h = por * .0016 - line * vUV.y * .0085; N = bumped(N, px, py, h); alb *= 1. - vec3(.16, .26, .28) * line * vUV.y; rough = .44 + .12 * b;
    }
    vec3 L = normalize(u.sun.xyz), R = reflect(-V, N), H = normalize(L + V); float nv = max(dot(N, V), .001), nl = max(dot(N, L), 0.), nh = max(dot(N, H), 0.);
    float S = shadowAt(vP, N); vec3 F0 = mix(vec3(.04), alb, metal), F = F0 + (max(vec3(1. - rough), F0) - F0) * pow(1. - nv, 5.);
    vec3 amb = mix(vec3(.16, .115, .085), vec3(.33, .34, .38), N.y * .5 + .5);
    float occ = mix(.45, 1., S);
    vec3 dif = alb * (1. - metal) * (amb * ambM * occ + vec3(1.75, 1.62, 1.42) * keyM * nl * S);
    float a2 = max(rough * rough, .002); a2 *= a2; float D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.) + 1., 2.)); vec3 room = envLab(R, rough, lm); if (u.tab.w > .5 && metal > .5) room = lm == 1 ? min(room, vec3(5)) * .72 : room + ambM * vec3(.48, .465, .45) * smoothstep(-.55, .95, R.y + .35 * dot(R, V)) * (1. - .5 * smoothstep(.55, .8, abs(R.x)));   // jewelry gets a soft white screen held over it, as photographers do: in a dark room platinum looks like iron
    if (metal > .9 && rough < .03) {   // liquid chrome: a studio with a hard horizon, dark just below it and white just above, which is what makes a mirror look like one
        float h = R.y + .11 * sin(R.x * 3.1 + 1.) + .05 * sin(R.x * 7. + R.z * 3.); vec3 up = mix(mix(vec3(1.22, 1.26, 1.32), vec3(.13, .16, .22), smoothstep(.03, .55, h)), vec3(.85, .88, .94), smoothstep(.60, .97, h)), dn = mix(vec3(.025, .028, .036), vec3(.46, .46, .48), smoothstep(.05, .85, -h));
        vec3 ch = mix(dn, up, smoothstep(-.012, .028, h)) + vec3(1.1) * smoothstep(.07, .05, abs(R.x - .58 + .12 * R.y)) * smoothstep(-.35, .1, h) + vec3(.7) * smoothstep(.05, .035, abs(R.x + .66 + .15 * R.y)) * smoothstep(-.2, .2, h); room = ch * mix(vec3(1), ambM, .8) + max(envLab(R, rough, lm) - 1., 0.) * .5;
    }
    vec3 spec = F * (room * mix(.6, 1., S) + min(D, 40.) * .22 * nl * S * vec3(1.7, 1.5, 1.25) * keyM);
    if (cov < .99) { spec *= min(1. / cov, 2.6); float d = fract(52.9829189 * fract(dot(floor(gl_FragCoord.xy), vec2(.06711056, .00583715)))); gl_SampleMask[0] = (1 << int(clamp(cov * 4. + d, 1., 4.))) - 1; } else gl_SampleMask[0] = 15;
    vec3 c = (dif + spec) * cave + inside * occ; if (vK == 18) c += alb * (lm == 4 ? 1.5 : lm == 2 ? .22 : 0.);   // lume
    if (vK == 34) { float w = dot(N, L); c += alb * vec3(1., .34, .20) * (smoothstep(-.45, .20, w) * (1. - smoothstep(.10, .75, w))) * .42 * mix(.35, 1., S) * keyM; c += alb * vec3(.30, .10, .06) * pow(1. - nv, 2.) * ambM; }   // light that went in and came out red a little further on
    if (vK == 33) {
        c += alb * glowK * (lm == 4 ? 2.6 : lm == 2 ? .25 : .10); if (lm == 4) c += alb * vec3(.10, .06, .20);
        if (coatR >= 0. && coatR < .45) { float n0 = max(dot(N0, V), .001), fr = .045 + .955 * pow(1. - n0, 5.); vec3 r0 = reflect(-V, N0); float ch = max(dot(N0, H), 0.), a3 = max(coatR * coatR, .0012); a3 *= a3; float d3 = a3 / (3.14159 * pow(ch * ch * (a3 - 1.) + 1., 2.)); vec3 rm = envLab(r0, coatR, lm); c = c * (1. - fr) + fr * (rm * mix(.65, 1., S) * (1. + .5 * gel) + min(d3, 60.) * .22 * nl * S * vec3(1.7, 1.5, 1.25) * keyM); }   // the clear coat on top
    }
    if (vK == 5) c += alb * vec3(.35, .10, .05) * pow(1. - nv, 2.);
    if (vK == 8) c += alb * pow(1. - nv, 2.5) * 1.6 * ambM;
    c += heatGlow(em);
    float dist = length(vP.xz); if (u.wt.w < .5) c *= mix(1., .22, smoothstep(4.5, 13., dist)); else if (dist > 5.) { vec2 at = gl_FragCoord.xy / u.misc.yz; c = mix(c, untone(wallHere(at) * wallLight(lm), at), .6 * smoothstep(5., 15., dist)); }
    o = vec4(c, 1);
}
