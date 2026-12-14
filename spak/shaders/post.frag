#version 450
#extension GL_GOOGLE_include_directive : enable
// HDR scene -> display: a little bloom from the bright parts, ACES filmic tonemap, vignette, sRGB encode, dither.
#include "common.glsl"
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outC;
vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }
void main() {
    vec2 ts = 1.0 / vec2(textureSize(hdrTex, 0));
    vec3 c = texture(hdrTex, vUV).rgb;
    vec3 bl = vec3(0.0);
    for (int i = 0; i < 12; i++) {
        float a = float(i) * 0.5236 + 0.3;
        vec2 o = vec2(cos(a), sin(a));
        vec3 s1 = texture(hdrTex, vUV + o * ts * 5.0).rgb, s2 = texture(hdrTex, vUV + o * ts * 14.0).rgb, s3 = texture(hdrTex, vUV + o * ts * 32.0).rgb;
        bl += max(s1 - 1.0, 0.0) * 0.5 + max(s2 - 1.2, 0.0) * 0.3 + max(s3 - 1.5, 0.0) * 0.2;
    }
    c += bl / 12.0 * 0.6;
    c *= g.camF.w;
    c = aces(c);
    vec2 q = vUV - 0.5;
    c *= 1.0 - dot(q, q) * 0.55;
    c = pow(c, vec3(1.0 / 2.2));
    c += (hash12(gl_FragCoord.xy + fract(g.cam.w) * 61.0) - 0.5) / 255.0;
    outC = vec4(c, 1.0);
}
