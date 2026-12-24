#version 450
// Puts the picture (960 x 540, or 1920 x 1080 for the dates) on the window: square pixels with just enough smoothing for odd scales, and a glow around
// everything that is lit. The picture's alpha says how much a pixel glows.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D pic;
layout(set = 0, binding = 1) uniform sampler2D letters;      // as fine or twice as fine, color already multiplied by alpha
layout(push_constant) uniform PC { vec2 win; vec2 off; vec2 size; float glow; float pad; } pc;
void main() {
  vec2 p = (uv * pc.win - pc.off) / pc.size;
  if (any(lessThan(p, vec2(0.0))) || any(greaterThan(p, vec2(1.0)))) { o = vec4(0.012, 0.012, 0.018, 1.0); return; }
  vec2 RES = vec2(textureSize(pic, 0)); float big = RES.y / 540.0;
  vec2 t = p * RES, scale = pc.size / RES, f = fract(t), c = floor(t);
  vec2 r = 0.5 - 0.5 / max(scale, vec2(1.0));
  vec2 q = (clamp(f - 0.5, -r, r) - (f - 0.5)) * -max(scale, vec2(1.0));
  vec3 col = texture(pic, (c + 0.5 + clamp(q, -0.5, 0.5)) / RES).rgb;
  vec4 l = texture(letters, p); col = col * (1.0 - l.a) + l.rgb;
  vec3 g = vec3(0.0); float w = 0.0;
  for (int i = 0; i < 28; i++) {
    float a = float(i) * 2.39996, d = sqrt(float(i) + 0.5) * 1.35, k = exp(-d * d * 0.035);
    vec2 at = (t + vec2(cos(a), sin(a)) * d * big) / RES; vec4 s = texture(pic, at), h = texture(letters, at); s.rgb = s.rgb * (1.0 - h.a) + h.rgb;
    g += s.rgb * s.rgb * s.a * k; w += k;
  }
  col += g / w * pc.glow;
  o = vec4(col, 1.0);
}
