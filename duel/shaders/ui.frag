#version 450
// uv.x < 0 is a solid fill, otherwise a glyph from the font atlas.
layout(set = 0, binding = 0) uniform sampler2D font;
layout(location = 0) in vec4 vC;
layout(location = 1) in vec2 vUV;
layout(location = 0) out vec4 o;
void main() {
  float a = vC.a;
  if (vUV.x >= 0.0) a *= texture(font, vUV).r;
  o = vec4(vC.rgb, a);
}
