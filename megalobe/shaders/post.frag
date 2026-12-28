#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oC;
vec3 film(vec3 x) { return clamp((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0.0, 1.0); }
void main() {
    int h = int(pc.m.x);
    vec2 px = 1.0 / vec2(textureSize(tHist[h], 0));
    vec3 c = textureLod(tHist[h], vUv, 0).rgb, b = vec3(0);
    b += textureLod(tHist[h], vUv + vec2(px.x, 0), 0).rgb + textureLod(tHist[h], vUv - vec2(px.x, 0), 0).rgb + textureLod(tHist[h], vUv + vec2(0, px.y), 0).rgb + textureLod(tHist[h], vUv - vec2(0, px.y), 0).rgb;
    c = max(c + clamp((c - b * .25) * .35, -.12 * c, .25 * c), 0.0); // the smoothing took some edge off
    c += textureLod(tBloom[0], vUv, 0).rgb * .16;
    c = film(c * FR.windv.z);
    vec2 q = vUv - .5;
    c *= 1 - dot(q, q) * .28;
    c = pow(c, vec3(1 / 2.2));
    oC = vec4(c + (ign(gl_FragCoord.xy) - .5) / 255.0, 1);
}
