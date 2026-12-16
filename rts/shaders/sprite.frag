#version 450
// Nearest-sampled pixel art with a hard alpha cut. mode 0 lets the GPU pick the mip from the screen size of the
// sprite (zoomed-out tiles get the box-filtered levels); mode 1 always reads mip 0 (UI, text, minimap).
layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(location = 0) in vec2 vuv;
layout(location = 1) in vec4 vcol;
layout(location = 2) flat in float vmode;
layout(location = 0) out vec4 o;
void main() {
  vec4 a = texture(atlas, vuv);
  vec4 b = textureLod(atlas, vuv, 0.0);
  vec4 t = vmode > 0.5 ? b : a;
  if (t.a < 0.5) discard;
  o = vec4(t.rgb * vcol.rgb, vcol.a);
}
