#version 450
#extension GL_GOOGLE_include_directive : require
// Halation, a quarter of the picture's size. Light that hits the front of the thick glass too flat is thrown back and lights the
// phosphor again some way off: a ring around everything bright. The rest is scattered. texA = the light, texB = the light, very soft.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    vec2 uv = gl_FragCoord.xy / vec2(256.0, 192.0), a = 0.5 / vec2(ASP, 1.0); vec3 c = vec3(0);
    for (int i = 0; i < 12; i++) { float w = float(i) * 0.523599; c += texture(texA, uv + vec2(cos(w), sin(w)) * a * ((i & 1) == 0 ? 0.034 : 0.050)).rgb; }
    o = vec4(c / 12.0 * m.glow.y + texture(texB, uv).rgb * (1.0 - m.glow.y), 1);
}
