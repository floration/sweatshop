#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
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
// kinds: 0 plain, 1 wood, 2 worked metal, 3 leather, 4 spinning lap, 5 skin, 6 charcoal, 7 glowing, 8 velvet, 9 rainbow titanium, 10 meteorite, and those of relief.h: 11 carbon fiber, 12 damascus, 13 banded stone, 14 speckled stone, 15 opal, 16 mother of pearl, 17 enamel, 18 glows in the dark, 19 brushed from the middle out, 20 cloth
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
    const int lm = int(u.misc.w + .5); const vec3 ambM = lm == 1 ? vec3(1.5, 1.6, 1.8) : lm == 2 ? vec3(.80, .46, .24) : lm == 4 ? vec3(.16, .05, .42) : vec3(1), keyM = lm == 1 ? vec3(1.5, 1.5, 1.5) : lm == 2 ? vec3(.42, .24, .11) : lm == 4 ? vec3(.06, .02, .20) : vec3(1);
    vec3 V = normalize(u.cam.xyz - vP), N = normalize(vN); if (dot(N, V) < 0.) N = -N;
    vec3 alb = vC.rgb; float rough = vM.x, metal = vM.y, em = vM.z, cave = 1.; int vK = vK; vec2 vUV = vUV;
    vec3 px = dFdx(vP), py = dFdy(vP); vec2 ux = dFdx(vUV), uy = dFdy(vUV); vec3 T = vec3(1, 0, 0), B = vec3(0, 1, 0);
    if (vS > 0) {   // follow the look down into the cuts, then take the slope and the filling found there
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
    vec3 L = normalize(u.sun.xyz), R = reflect(-V, N), H = normalize(L + V); float nv = max(dot(N, V), .001), nl = max(dot(N, L), 0.), nh = max(dot(N, H), 0.);
    float S = shadowAt(vP, N); vec3 F0 = mix(vec3(.04), alb, metal), F = F0 + (max(vec3(1. - rough), F0) - F0) * pow(1. - nv, 5.);
    vec3 amb = mix(vec3(.16, .115, .085), vec3(.33, .34, .38), N.y * .5 + .5);
    float occ = mix(.45, 1., S);
    vec3 dif = alb * (1. - metal) * (amb * ambM * occ + vec3(1.75, 1.62, 1.42) * keyM * nl * S);
    float a2 = max(rough * rough, .002); a2 *= a2; float D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.) + 1., 2.)); vec3 room = envLab(R, rough, lm); if (u.tab.w > .5 && metal > .5) room = lm == 1 ? min(room, vec3(5)) * .72 : room + ambM * vec3(.48, .465, .45) * smoothstep(-.55, .95, R.y + .35 * dot(R, V)) * (1. - .5 * smoothstep(.55, .8, abs(R.x)));   // jewelry gets a soft white screen held over it, as photographers do: in a dark room platinum looks like iron
    vec3 spec = F * (room * mix(.6, 1., S) + min(D, 40.) * .22 * nl * S * vec3(1.7, 1.5, 1.25) * keyM);
    vec3 c = (dif + spec) * cave; if (vK == 18) c += alb * (lm == 4 ? 1.5 : lm == 2 ? .22 : 0.);   // lume
    if (vK == 5) c += alb * vec3(.35, .10, .05) * pow(1. - nv, 2.);
    if (vK == 8) c += alb * pow(1. - nv, 2.5) * 1.6 * ambM;
    c += heatGlow(em);
    float dist = length(vP.xz) ; c *= mix(1., .22, smoothstep(4.5, 13., dist));
    o = vec4(c, 1);
}
