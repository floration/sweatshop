#version 450
// uv.x < 0 is a solid fill, otherwise a glyph from the font atlas.
// vDither > 0.5: a 1x1 checkerboard, every other screen pixel left out (greyed-out HUD items)
layout(set = 0, binding = 0) uniform sampler2D font;
layout(location = 0) in vec4 vC;
layout(location = 1) in vec2 vUV;
layout(location = 2) in float vDither;
layout(location = 0) out vec4 o;
void main() {
  if (vDither > 0.5 && ((int(gl_FragCoord.x) + int(gl_FragCoord.y)) & 1) == 1) discard;
  float a = vC.a;
  if (vUV.x >= 0.0) a *= texture(font, vUV).r;
  o = vec4(vC.rgb, a);
}
