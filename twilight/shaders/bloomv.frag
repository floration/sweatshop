#version 450
#include "common.glsl"
layout(set = 0, binding = 5) uniform sampler2D bloomA;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    float py = 4.0 / U.post[7].y; vec3 acc = vec3(0); float ws = 0.0;
    for (int i = -9; i <= 9; i++) { float w = exp(-float(i * i) / 26.0); acc += texture(bloomA, uv + vec2(0.0, float(i) * py)).rgb * w; ws += w; }
    o = vec4(acc / ws, 1.0);
}
