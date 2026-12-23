#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 1) uniform sampler2DShadow sh;
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec4 vC; layout(location = 3) in vec3 vM; layout(location = 4) in vec2 vUV; layout(location = 5) flat in int vK;
layout(location = 0) out vec4 o;
// kinds: 0 plain, 1 wood, 2 worked metal, 3 leather, 4 spinning lap, 5 skin, 6 charcoal, 7 glowing, 8 velvet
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
    vec3 alb = vC.rgb; float rough = vM.x, metal = vM.y, em = vM.z;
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
    vec3 L = normalize(u.sun.xyz), R = reflect(-V, N), H = normalize(L + V); float nv = max(dot(N, V), .001), nl = max(dot(N, L), 0.), nh = max(dot(N, H), 0.);
    float S = shadowAt(vP, N); vec3 F0 = mix(vec3(.04), alb, metal), F = F0 + (max(vec3(1. - rough), F0) - F0) * pow(1. - nv, 5.);
    vec3 amb = mix(vec3(.16, .115, .085), vec3(.33, .34, .38), N.y * .5 + .5);
    float occ = mix(.45, 1., S);
    vec3 dif = alb * (1. - metal) * (amb * ambM * occ + vec3(1.75, 1.62, 1.42) * keyM * nl * S);
    float a2 = max(rough * rough, .002); a2 *= a2; float D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.) + 1., 2.)); vec3 room = envLab(R, rough, lm); if (u.tab.w > .5 && metal > .5) room = lm == 1 ? min(room, vec3(5)) * .72 : room + ambM * vec3(.48, .465, .45) * smoothstep(-.55, .95, R.y + .35 * dot(R, V)) * (1. - .5 * smoothstep(.55, .8, abs(R.x)));   // jewelry gets a soft white screen held over it, as photographers do: in a dark room platinum looks like iron
    vec3 spec = F * (room * mix(.6, 1., S) + min(D, 40.) * .22 * nl * S * vec3(1.7, 1.5, 1.25) * keyM);
    vec3 c = dif + spec;
    if (vK == 5) c += alb * vec3(.35, .10, .05) * pow(1. - nv, 2.);
    if (vK == 8) c += alb * pow(1. - nv, 2.5) * 1.6 * ambM;
    c += heatGlow(em);
    float dist = length(vP.xz) ; c *= mix(1., .22, smoothstep(4.5, 13., dist));
    o = vec4(c, 1);
}
