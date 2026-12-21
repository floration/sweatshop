#version 450
#include "common.glsl"
// quarter size: keep what is brighter than the threshold and smear it sideways
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec2 px = 1.0 / U.post[7].xy; float th = U.post[2].y; vec3 acc = vec3(0); float ws = 0.0;
    for (int i = -9; i <= 9; i++) {
        float w = exp(-float(i * i) / 26.0); vec2 c = uv + vec2(float(i) * 4.0 * px.x, 0.0); vec3 s = vec3(0);
        for (int k = 0; k < 4; k++) { vec2 d = vec2(k & 1, k >> 1) * 2.0 - 1.0; s += min(max(texture(sceneTex, clamp(c + d * px, vec2(0.001), vec2(0.999))).rgb - th, 0.0), vec3(6.0)); }
        acc += s * 0.25 * w; ws += w;
    }
    o = vec4(acc / ws, 1.0);
}
