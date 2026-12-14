#version 450
// Shape modes (prm.x, +8 = additive):
//  0 flat fill
//  1 capsule  (uv = px from segment centre; y = half length, z = radius, w = glow px)
//  2 ring     (uv px; y = radius, z = half thickness, w = glow px)
//  3 SDF text (uv = atlas uv; y = boldness, w = glow)
//  4 soft radial glow (uv -1..1)
//  5 rounded box (uv px from centre; y = half width, z = half height, w = corner radius)
//  6 rounded box outline (same parameters, a 3px border just inside the edge)
// Output is premultiplied alpha.
layout(set = 0, binding = 0) uniform sampler2D fontTex;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) flat in vec4 prm;
layout(location = 0) out vec4 o;
void main() {
  int mode = int(prm.x + 0.5);
  bool add = mode >= 8;
  mode &= 7;
  float a = 1.0, glow = 0.0;
  if (mode == 1 || mode == 2) {
    float d = mode == 1 ? length(vec2(max(abs(uv.x) - prm.y, 0.0), uv.y)) - prm.z
                        : abs(length(uv) - prm.y) - prm.z;
    a = clamp(0.5 - d, 0.0, 1.0);
    if (prm.w > 0.0) { float e = max(d, 0.0) / prm.w; glow = exp(-e * e * 2.2) * 0.6 + exp(-e * 3.0) * 0.25; glow *= 1.0 - a; }
  } else if (mode == 3) {
    float s = texture(fontTex, uv).r + prm.y;
    float w = max(fwidth(s) * 0.75, 0.004);
    a = smoothstep(0.5 - w, 0.5 + w, s);
    if (prm.w > 0.0) glow = smoothstep(0.05, 0.5, s) * (1.0 - a) * prm.w;
  } else if (mode == 4) {
    float r2 = dot(uv, uv);
    a = exp(-r2 * 4.0) * (1.0 - smoothstep(0.8, 1.0, r2));
  } else if (mode == 5 || mode == 6) {
    vec2 q = abs(uv) - vec2(prm.y, prm.z) + prm.w;
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - prm.w;
    if (mode == 6) d = abs(d + 1.5) - 1.5;
    a = clamp(0.5 - d, 0.0, 1.0);
  }
  float al = c.a * a;
  vec3 rgb = c.rgb * al + c.rgb * glow * c.a;
  o = vec4(rgb, add ? 0.0 : al);
}
