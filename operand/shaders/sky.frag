#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 D;
layout(location = 0) out vec4 o;
void main() {
    vec3 d = normalize(D);
    if (g.fwd.w > 2.5) { // the studio
        o = vec4(mix(vec3(.10, .105, .115), vec3(.26, .27, .29), smoothstep(-.5, .6, d.y)), 1);
        return;
    }
    vec3 up = upAt(g.cam.xyz);
    float day = dayAt(g.cam.xyz, up);
    vec2 uv = skyUv(d), px = 1. / vec2(textureSize(skyMap, 0));
    vec3 s = textureLod(skyMap, uv, 0.).rgb;
    // a texel of the sky is wider than a pixel, so stars come out as blobs: measure each against its surroundings and draw it narrower
    vec3 lo = s, hi = s;
    for (int i = 0; i < 8; i++) {
        float an = float(i) * .7853982;
        vec2 e = vec2(cos(an), sin(an)) * px;
        lo = min(lo, textureLod(skyMap, uv + e * 2.2, 0.).rgb);
        hi = max(hi, textureLod(skyMap, uv + e * 1.1, 0.).rgb);
    }
    float pk = max(hi.r, max(hi.g, hi.b)), over = max(pk - max(lo.r, max(lo.g, lo.b)), 1e-5), at = max(s.r, max(s.g, s.b)) - max(lo.r, max(lo.g, lo.b));
    float narrow = smoothstep(.02, .12, over) * (1. - smoothstep(1.5, 3., pk)), t = clamp(at / over, 0., 1.);
    s = mix(s, lo + (s - lo) * t * t * t * 1.5, narrow);
    vec3 a = airGlow(d, up, day);
    float hide = clamp(dot(a, vec3(.5)) * 1.1, 0., .85); // stars drown in a bright sky, the sun does not
    s = min(s, vec3(30));
    float hot = smoothstep(2., 8., max(s.r, max(s.g, s.b)));
    o = vec4(s * (1. - hide * (1. - hot)) + a, 1);
}
