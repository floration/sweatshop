#version 450
#extension GL_GOOGLE_include_directive : require
// One step up in a pyramid: the smaller, softer picture texA is laid over the next larger one. All the steps together fall off
// like light that is scattered: a bright middle and a very wide, very weak skirt.
#include "crt_common.glsl"
layout(push_constant) uniform PC { vec2 size, texel; float k; } pc;   // size of the target; one dot of texA; how much of it
layout(location = 0) out vec4 o;

void main() {
    vec2 uv = gl_FragCoord.xy / pc.size, t = pc.texel; vec3 c = texture(texA, uv).rgb * 4.0;
    c += (texture(texA, uv + vec2(t.x, 0)).rgb + texture(texA, uv - vec2(t.x, 0)).rgb + texture(texA, uv + vec2(0, t.y)).rgb + texture(texA, uv - vec2(0, t.y)).rgb) * 2.0;
    c += texture(texA, uv + t).rgb + texture(texA, uv - t).rgb + texture(texA, uv + vec2(t.x, -t.y)).rgb + texture(texA, uv + vec2(-t.x, t.y)).rgb;
    o = vec4(c / 16.0 * pc.k, pc.k);
}
