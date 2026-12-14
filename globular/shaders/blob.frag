#version 450
// Metaball splat. Each drop adds a smooth bump (1-r^2)^3 into two float targets with additive blending:
//  target 0: transmission colour * f, f
//  target 1: metalness * f, glow * f, sparkle * f, radius px * f
// The post shader thresholds the sum, so drops that come close bridge and flow into each other.
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) flat in vec4 prm;
layout(location = 0) out vec4 o0;
layout(location = 1) out vec4 o1;
void main() {
  float k = max(1.0 - dot(uv, uv), 0.0);
  float f = k * k * k * c.a;
  o0 = vec4(c.rgb * f, f);
  o1 = vec4(prm.x * f, prm.y * f, prm.z * f, prm.w * f);
}
