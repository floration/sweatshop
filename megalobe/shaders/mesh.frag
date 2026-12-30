#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 vRel;
layout(location = 1) in vec3 vN;
layout(location = 2) flat in vec4 vC;
layout(location = 3) flat in vec4 vT;
layout(location = 4) flat in vec4 vX;
layout(location = 0) out vec4 oC;
// materials: 0 plain, 1 glass, 2 headlight, 3 tail light, 4 takes the tint, 5 blinks, 6 glows warm, 7 leaves, 8 glows in the tint, 9 and 10 the lights of a police car (on when it is told to glow)
void main() {
    int m = int(vC.a * 255.0 + .5);
    vec3 n = normalize(vN), a = vC.rgb * vC.rgb, e = vec3(0), wp = vRel + FR.cam.xyz;
    if (m == 4) a *= vT.rgb; else if (m == 7) a *= mix(vec3(1), vT.rgb, .6);
    if (m == 2) e = vec3(1, .93, .8) * mix(.5, 5.0, NIGHT);
    if (m == 3) e = vec3(1, .06, .03) * mix(.25, 1.6, NIGHT) * (1 + 3 * vX.x);
    if (m == 5) e = vec3(1, .05, .03) * (fract(FR.cam.w * .7 + wp.x * (17.0 / 1344.0)) < .22 ? mix(1.2, 6.0, NIGHT) : .10);
    if (m == 6) e = vec3(1, .74, .44) * mix(.35, 5.0, NIGHT);
    if (m == 9 || m == 10) { bool on = (fract(FR.cam.w * 2.2) < .5) == (m == 9); e = (m == 9 ? vec3(1, .04, .03) : vec3(.05, .16, 1)) * (on && vX.x > .5 ? mix(4.0, 9.0, NIGHT) : .06); }
    if (m == 8) e = vT.rgb * mix(.8, 2.5, NIGHT);
    float open_ = openSky(wp + vec3(0, 3, 0)), sh = shadowAt(vRel, n, gl_FragCoord.xy);
    vec3 L = light(vRel, n, 1.0, sh, open_);
    if (FR.room0.w > 0 && all(greaterThan(vRel, FR.room0.xyz)) && all(lessThan(vRel, FR.room1.xyz))) L = indoors(n) + heads(vRel, n), open_ = .1, sh = 0;
    else if (m == 7) L += FR.sunC.rgb * .16 * shadowAt(vRel, FR.sun.xyz, gl_FragCoord.xy); // some comes through
    vec3 o = a * L + e;
    if (m == 1 || m == 4) {
        vec3 v = normalize(vRel), r = reflect(v, n);
        float f = mix(m == 1 ? .16 : .05, 1.0, pow(1 - max(dot(-v, n), 0.0), 5.0));
        o = mix(o, skyCol(vec3(r.x, abs(r.y), r.z)) * (open_ * .8 + .1), f * (m == 1 ? 1.0 : .6));
        o += FR.sunC.rgb * sh * pow(max(dot(r, FR.sun.xyz), 0.0), 90.0) * .5;
    }
    oC = vec4(haze(o, vRel), vT.a);
}
