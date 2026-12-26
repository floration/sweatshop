#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "push.glsl"
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 o;
void main() { float f = floor(pc.r2.x); vec2 q = (vUv * 0.48 + 0.5 + vec2(mod(f, 2.0), floor(f / 2.0))) * 0.5; float a = textureLod(fx, vec3(q, 4.0), 0.0).r * pc.r2.y; if (f > 3.5) { a = max(0.0, 1.0 - length(vUv)); a = a * a * (3.0 - 2.0 * a) * pc.r2.y; if (a < 0.002) discard; o = vec4(pc.r1.rgb, a); return; } if (a < 0.01) discard; o = vec4(mix(pc.r1.rgb, vec3(1), a * a), min(1.0, a * 1.2)); }
