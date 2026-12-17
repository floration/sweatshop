#version 450
// additive glow: soft round sprites (mat 0) and soft-edged beams (mat 1)
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 wn;
layout(location = 2) in vec4 vc;
layout(location = 3) in vec2 vuv;
layout(location = 4) flat in float vm;
layout(location = 0) out vec4 o;
void main() {
  float a;
  if (vm > 0.5) {
    float d = abs(vuv.y * 2.0 - 1.0);
    a = (1.0 - d) * (1.0 - d);
  } else {
    float d = length(vuv * 2.0 - 1.0);
    a = exp(-d * d * 5.0) * clamp(1.0 - d, 0.0, 1.0);
  }
  o = vec4(vc.rgb * vc.a * a, 0.0);
}
