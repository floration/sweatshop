#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oC;
void main() {
    vec2 q = vUv * 2 - 1;
    vec3 d = normalize(FR.F.xyz + FR.R.xyz * q.x * FR.R.w - FR.U.xyz * q.y * FR.U.w);
    vec3 c = skyCol(d);
    float s = dot(d, FR.disc.xyz);
    c += FR.glow.rgb * smoothstep(.99985, .99992, s) * 40.0;
    float mo = dot(d, normalize(vec3(-FR.disc.x, max(-FR.disc.y, .2), -FR.disc.z + .3)));
    c += vec3(.75, .80, .9) * smoothstep(.99982, .99988, mo) * NIGHT * 1.6 + vec3(.05, .06, .09) * pow(max(mo, 0.0), 300.0) * NIGHT;
    float dark = smoothstep(.75, 1.0, NIGHT);
    if (dark > 0 && d.y > 0) { // stars, one to a square of a cube around us
        vec3 a = abs(d);
        vec2 f = a.x > a.y && a.x > a.z ? d.yz / d.x : a.y > a.z ? d.xz / d.y : d.xy / d.z;
        vec2 g = f * 160.0;
        uint h = hs3(uint(int(floor(g.x)) + 1000), uint(int(floor(g.y)) + 1000), a.x > a.y && a.x > a.z ? 1u : a.y > a.z ? 2u : 3u);
        float b = float(h >> 8 & 255u) / 255.0;
        if ((h & 31u) == 0u) c += vec3(.8, .85, 1) * smoothstep(.26, .06, length(fract(g) - .5)) * dark * b * b * b * smoothstep(.05, .5, d.y);
    }
    if (d.y < 0) { // the land goes on
        c = vec3(.20, .19, .09) * (FR.sunC.rgb * max(FR.sun.y, 0.0) + FR.amb.rgb);
        float L = FR.cam.y / max(-d.y, 1e-6);
        c = mix(haze(c, d * min(L, 400000.0)), haze(skyCol(d), d * 60000.0), smoothstep(90000.0, 330000.0, L)); // from very high up it fades into the sky
    } else c = haze0(c, d * 60000.0);
    oC = vec4(c, 1);
}
