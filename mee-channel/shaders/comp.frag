#version 460
#include "common.glsl"
layout(set = 1, binding = 0) uniform sampler2D depthT; layout(set = 1, binding = 1) uniform sampler2D sceneT; layout(set = 1, binding = 2) uniform sampler2D airT;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy), hs = textureSize(airT, 0); float z = 0.05 / max(texelFetch(depthT, p, 0).r, 1e-6); vec4 sum = vec4(0); float w = 0; ivec2 b = p / 2;
    for (int y = -1; y <= 2; y++) for (int x = -1; x <= 2; x++) { ivec2 q = clamp(b + ivec2(x, y), ivec2(0), hs - 1); float zq = 0.05 / max(texelFetch(depthT, q * 2, 0).r, 1e-6); float k = 1 / (0.02 + abs(z - zq) / min(z, zq)); sum += texelFetch(airT, q, 0) * k; w += k; }
    vec4 a = sum / w; o = vec4(texelFetch(sceneT, p, 0).rgb * a.a + a.rgb, 1);
}
