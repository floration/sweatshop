#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C;
layout(location = 3) in vec4 M;
layout(location = 4) in float Y;
layout(location = 0) out vec4 o;
void main() {
    if (Y > M.y) discard;
    vec3 n = normalize(iN), v = normalize(g.cam.xyz - P), up = upAt(P);
    if (dot(n, v) < 0. && C.w <= 0.) n = -n; // leaves have two sides
    if (M.w > .5) { // a ghost: where something is going to stand
        float f = pow(1. - abs(dot(n, v)), 1.5), band = .5 + .5 * sin(Y * 9. - g.cam.w * 5.);
        float a = .30 + .45 * f + .10 * band;
        o = vec4(mix(C.rgb, vec3(1), .2) * a * 1.3, a);
        return;
    }
    vec3 c = C.rgb;
    float grain = noise(P * 3.1) * .6 + noise(P * 11.) * .4;
    float sk;
    vec3 r;
    if (C.w > .9) {
        r = c * 2.1;
    } else {
        bool metal = C.w > .2 && C.w < .45, glass = C.w >= .45;
        if (!glass) c *= .88 + .22 * grain;
        float occ = .55 + .45 * smoothstep(-.4, 1.2, Y);
        vec3 l = lightAt(P, n, up, occ, sk), rf = reflect(-v, n);
        float fr = pow(1. - max(dot(n, v), 0.), 4.), day = dayAt(P, up);
        vec3 env = airGlow(rf, up, day) + mix(vec3(.05, .055, .07), vec3(.35, .37, .40), day) * smoothstep(-.3, .6, dot(rf, up));
        vec3 h = normalize(g.sun.xyz + v);
        float sp = max(dot(n, h), 0.);
        if (glass) r = c * l * .5 + env * (.35 + .9 * fr) + g.sunCol.rgb * pow(sp, 220.) * 5. * sk;
        else if (metal) r = c * l * .62 + c * env * (.9 + fr) + g.sunCol.rgb * c * pow(sp, 48.) * 1.8 * sk;
        else r = c * l + env * fr * .10 + g.sunCol.rgb * pow(sp, 30.) * .10 * sk;
    }
    if (M.y < 1e6) r += vec3(1., .62, .15) * 2.2 * smoothstep(.16, 0., M.y - Y); // still being built: the edge glows
    r = mix(r, vec3(2.2, 2.0, 1.8), M.x * .5);
    r = haze(r, P, up);
    o = vec4(veil(r, M.z, 1.), 1);
}
