#version 450
#extension GL_GOOGLE_include_directive : require
// The last pass: from light to the numbers a real monitor wants. texA = the finished television.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    vec3 c = max(texelFetch(texA, ivec2(gl_FragCoord.xy), 0).rgb, 0.0);
    c = mix(c, 0.8 + 0.2 * (1.0 - exp(-(c - 0.8) / 0.2)), greaterThan(c, vec3(0.8)));                        // too bright bends over instead of being cut off
    c = mix(12.92 * c, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, greaterThan(c, vec3(0.0031308)));
    o = vec4(c + (hash(gl_FragCoord.xy + m.seed.x * 61.0) - 0.5) / 255.0, 1);                                // no bands in the dark parts
}
