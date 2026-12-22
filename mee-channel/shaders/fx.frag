#version 460
#include "common.glsl"
layout(location = 0) in vec3 wp; layout(location = 1) in vec2 uv; layout(location = 2) in vec4 col; layout(location = 0) out vec4 o;
void main() { // dust and loose earth: soft puffs lit by sky and whatever sun gets through
    float d = length(uv), n = noise(vec3(uv * 2.2 + col.a * 9, S.cam.w * 0.3)); float a = smoothstep(1.0, 0.15, d + (n - 0.5) * 0.7) * col.a; vec3 c = col.rgb * col.rgb * (S.skyC.rgb * 1.1 + S.sunC.rgb * 0.35 * shadowAt(wp, vec3(0))); o = vec4(c * a, a);
}
