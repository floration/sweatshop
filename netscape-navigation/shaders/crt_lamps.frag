#version 450
#extension GL_GOOGLE_include_directive : require
// Four lamps, 2 x 2 dots: the average color and brightness of each quarter of the screen. They light the room. They follow the
// screen slowly, so nothing in the room flickers. texA = the light picture, texB = these lamps before.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    ivec2 q = ivec2(gl_FragCoord.xy); vec4 c = vec4(0);
    for (int j = 0; j < 9; j++) for (int i = 0; i < 12; i++) c += texture(texA, (vec2(q * ivec2(24, 18)) + vec2(i, j) * 2.0 + 1.0) / vec2(48.0, 36.0));
    c /= 108.0;
    o = m.lamp.y >= 1.0 ? c : mix(texelFetch(texB, q, 0), c, m.lamp.y);
}
