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
void main() {
    vec3 V = normalize(u.cam.xyz - vP), N = normalize(vN); if (dot(N, V) < 0.) N = -N;
    vec3 alb = vC.rgb; float rough = vM.x, metal = vM.y, em = vM.z;
    if (vK == 7) { o = vec4(alb * (1. + em * 8.), 1); return; }
    if (vK == 1) {
        float g = vnoise(vec3(vUV.x * .7, vUV.y * 9., 1.)) * .6 + vnoise(vec3(vUV.x * 2.5, vUV.y * 46., 4.)) * .4; float ring = .5 + .5 * sin(vUV.y * 7. + vnoise(vec3(vUV * vec2(.35, 1.1), 2.)) * 9.);
        alb *= mix(.55, 1.25, g) * mix(.78, 1.08, ring); rough = mix(.38, .62, g); float wear = vnoise(vec3(vUV * 1.7, 8.)); alb *= mix(.8, 1.1, wear);
    }
    if (vK == 2) {
        float a = vnoise(vec3(vUV.x * 26., vUV.y * 190., 0.)) - .5, b = vnoise(vec3(vUV.x * 210., vUV.y * 24., 5.)) - .5, c = vnoise(vec3(vUV * 60., 9.)) - .5;
        N = normalize(N + (vec3(a, b, -a) * .9 + vec3(b, c, a) * .6) * rough * .75);
    }
    if (vK == 3) { float a = vnoise(vec3(vUV * 26., 1.)); alb *= .75 + .45 * a; rough = .55 + .3 * a; N = normalize(N + vec3(dFdx(a), 0, dFdy(a)) * .8); }
    if (vK == 4) { float r = length(vUV); alb *= .8 + .3 * vnoise(vec3(r * 60., 0, 0)); rough = .28 + .2 * vnoise(vec3(r * 90., 3, 0)); }
    if (vK == 5) { alb *= .92 + .16 * vnoise(vec3(vUV * 20., 0)); }
    if (vK == 6) { float a = vnoise(vP * 14.) * .6 + vnoise(vP * 41.) * .4; alb *= .4 + 1.1 * a; N = normalize(N + (hash3(floor(vP * 30.)) - .5) * .35); }
    vec3 L = normalize(u.sun.xyz), R = reflect(-V, N), H = normalize(L + V); float nv = max(dot(N, V), .001), nl = max(dot(N, L), 0.), nh = max(dot(N, H), 0.);
    float S = shadowAt(vP, N); vec3 F0 = mix(vec3(.04), alb, metal), F = F0 + (max(vec3(1. - rough), F0) - F0) * pow(1. - nv, 5.);
    vec3 amb = mix(vec3(.16, .115, .085), vec3(.33, .34, .38), N.y * .5 + .5);
    float occ = mix(.45, 1., S);
    vec3 dif = alb * (1. - metal) * (amb * occ + vec3(1.75, 1.62, 1.42) * nl * S);
    float a2 = max(rough * rough, .002); a2 *= a2; float D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.) + 1., 2.)); vec3 spec = F * (env(R, rough) * mix(.6, 1., S) + min(D, 40.) * .22 * nl * S * vec3(1.7, 1.5, 1.25));
    vec3 c = dif + spec;
    if (vK == 5) c += alb * vec3(.35, .10, .05) * pow(1. - nv, 2.);
    if (vK == 8) c += alb * pow(1. - nv, 2.5) * 1.6;
    c += heatGlow(em);
    float dist = length(vP.xz) ; c *= mix(1., .22, smoothstep(4.5, 13., dist));
    o = vec4(c, 1);
}
