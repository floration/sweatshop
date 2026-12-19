#version 450
layout(set = 0, binding = 3) uniform sampler2D texFont;   // R8 glyph atlas, one solid white cell for boxes
layout(location = 0) in vec2 vUV;
layout(location = 1) in vec4 vC;
layout(location = 0) out vec4 outC;
void main() {
  float a = textureLod(texFont, vUV, 0.0).r;
  outC = vec4(vC.rgb, vC.a * a);
}
