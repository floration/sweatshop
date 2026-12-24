#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "tex.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
  vec3 c = textureLod(SC, uv, 0.0).rgb, b = vec3(0.0); for (int i = 2; i < 6; i++) b += max(bic(SC, uv, float(i)).rgb - 0.95, 0.0) * 0.30; c += b;
  float l = max(c.r, max(c.g, c.b)); vec3 t = l > 0.75 ? c / l * (0.75 + 0.25 * (1.0 - exp(-(l - 0.75) * 1.3))) : c; float over = clamp((l - 1.9) * 0.22, 0.0, 1.0); t = mix(t, vec3(max(t.r, max(t.g, t.b))), over);
  t = pow(max(t, 0.0), vec3(1.0 / 2.2)); t += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 255.0; o = vec4(t, 1.0);
}
