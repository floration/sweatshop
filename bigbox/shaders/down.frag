#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "tex.glsl"
// blur chain of "is there stuff here" and the color of light that gets through it
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
  if (pc.i.x < 0) { vec4 a = textureLod(F0, uv, 0.0); float c = smoothstep(0.04, 0.17, a.a); vec3 k = a.rgb / max(a.a, 1e-4); float op = textureLod(F1, uv, 0.0).z / max(a.a, 1e-4); o = vec4(exp(-k) * (1.0 - 0.75 * clamp(op, 0.0, 1.0)) * c, c); return; }
  float l = float(pc.i.x); vec2 t = 1.0 / vec2(textureSize(BL, pc.i.x)); o = 0.25 * (textureLod(BL, uv + t * vec2(-1, -1), l) + textureLod(BL, uv + t * vec2(1, -1), l) + textureLod(BL, uv + t * vec2(-1, 1), l) + textureLod(BL, uv + t, l));
}
