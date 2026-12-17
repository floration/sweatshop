#version 450
// 2D overlay: flat colour (mode 0), round dot-matrix dots (mode 1), soft glow blob (mode 2)
layout(location = 0) in vec4 vc;
layout(location = 1) in vec2 vuv;
layout(location = 2) flat in float vm;
layout(location = 0) out vec4 o;
void main() {
  if (vm > 1.5) {
    float d = length(vuv * 2.0 - 1.0);
    o = vec4(vc.rgb, vc.a * exp(-d * d * 3.0) * clamp(1.0 - d, 0.0, 1.0));
  } else if (vm > 0.5) {
    float d = length(vuv * 2.0 - 1.0);
    float a = 1.0 - smoothstep(0.62, 0.95, d);
    vec3 c = vc.rgb * (1.15 - 0.35 * d);
    o = vec4(c, vc.a * a);
  } else {
    o = vc;
  }
}
