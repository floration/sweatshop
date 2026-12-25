#version 450
#extension GL_GOOGLE_include_directive : require
// The last pass: from light to the numbers a real monitor wants. texA = the finished television, texB = its bloom.
// Until here 1 is the white of the desktop, and nothing has been cut off.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

vec3 bend(vec3 c, float knee, float top) { return mix(c, knee + (top - knee) * (1.0 - exp(-(c - knee) / (top - knee))), greaterThan(c, vec3(knee))); }   // too bright bends over instead of being cut off

void main() {
    vec3 c = max(texelFetch(texA, ivec2(gl_FragCoord.xy), 0).rgb, 0.0);
    if (m.show.y > 0.0) c = mix(c, texture(texB, gl_FragCoord.xy / m.win.xy).rgb, m.show.y);                 // the eye scatters a little of everything
    c *= m.show.x;
    if (m.show.z > 0.0) { o = vec4(bend(c * m.show.z, m.show.w * 0.7, m.show.w), 1); return; }              // HDR: linear, 1 = 80 nits, the colors of sRGB
    c = bend(c, 0.8, 1.0);
    c = mix(12.92 * c, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, greaterThan(c, vec3(0.0031308)));
    o = vec4(c + (hash(gl_FragCoord.xy + m.seed.x * 61.0) - 0.5) / 255.0, 1);                                // no bands in the dark parts
}
