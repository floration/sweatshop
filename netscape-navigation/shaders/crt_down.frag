#version 450
#extension GL_GOOGLE_include_directive : require
// One step down in a pyramid: texA at half or at a quarter of its size. Five taps, each of them is four dots.
#include "crt_common.glsl"
layout(push_constant) uniform PC { vec2 size, texel; float k; } pc;   // size of the target; one dot of texA; weight of the middle tap (0 for a quarter)
layout(location = 0) out vec4 o;

void main() {
    vec2 uv = gl_FragCoord.xy / pc.size, t = pc.texel;
    vec3 c = texture(texA, uv + t).rgb + texture(texA, uv - t).rgb + texture(texA, uv + vec2(t.x, -t.y)).rgb + texture(texA, uv + vec2(-t.x, t.y)).rgb;
    if (pc.k > 0.0) c += texture(texA, uv).rgb * pc.k;
    o = vec4(min(c / (4.0 + pc.k), vec3(64.0)), 1);
}
