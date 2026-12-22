#version 450
// Anti-aliased shapes. Mode in prm.x: 0 flat, 1 capsule (y half length, z radius), 2 ring (y radius, z half width),
// 3 distance field text (y boldness), 4 soft blob, 5 rounded box (y,z half size, w = corner radius * 4 + outline / 64).
layout(set = 0, binding = 0) uniform sampler2D fontTex;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) flat in vec4 prm;
layout(location = 0) out vec4 o;
void main() {
  int mode = int(prm.x + 0.5);
  float a = 1.0;
  if (mode == 1) {
    a = clamp(0.5 - (length(vec2(max(abs(uv.x) - prm.y, 0.0), uv.y)) - prm.z), 0.0, 1.0);
  } else if (mode == 2) {
    a = clamp(0.5 - (abs(length(uv) - prm.y) - prm.z), 0.0, 1.0);
  } else if (mode == 3) {
    float s = texture(fontTex, uv).r + prm.y;
    float w = max(length(vec2(dFdx(s), dFdy(s))) * 0.8, 0.004);
    a = smoothstep(0.5 - w, 0.5 + w, s);
  } else if (mode == 4) {
    float r2 = dot(uv, uv);
    a = exp(-r2 * 2.5) * (1.0 - smoothstep(0.6, 1.0, r2));
  } else if (mode == 5) {
    float r = floor(prm.w) / 4.0, line = fract(prm.w) * 64.0;
    vec2 q = abs(uv) - vec2(prm.y, prm.z) + r;
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
    if (line > 0.01) d = abs(d + line * 0.5) - line * 0.5;
    a = clamp(0.5 - d, 0.0, 1.0);
  }
  float al = c.a * a;
  o = vec4(c.rgb * al, al);
}
