#version 450
// The 1997 step: more contrast, faint scanlines, then every pixel is dithered onto a fixed palette.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler3D pal;   // 64x64x64: the nearest palette color for any color
layout(push_constant) uniform P { vec4 view; vec4 misc; } pc;  // view: picture origin and window size in pixels; misc.x: screen pixels per dot
layout(location = 0) out vec4 o;
float bayer2(vec2 a) { a = floor(a); return fract(a.x * 0.5 + a.y * a.y * 0.75); }
float bayer4(vec2 a) { return bayer2(a * 0.5) * 0.25 + bayer2(a); }
layout(constant_id = 0) const int TH = 0;  // the look, as in prim.frag
float h1(vec2 p) { ivec2 i = ivec2(floor(p)); uint n = uint(i.x) * 1597334677u ^ uint(i.y) * 3812015801u; n = (n ^ (n >> 15)) * 2246822519u; n = (n ^ (n >> 13)) * 3266489917u; return float((n ^ (n >> 16)) >> 8) / 16777216.0; }
float vn(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(h1(i), h1(i + vec2(1, 0)), f.x), mix(h1(i + vec2(0, 1)), h1(i + vec2(1, 1)), f.x), f.y); }
vec3 at(vec2 px) { return clamp(texture(scene, (px + pc.view.xy) / pc.view.zw).rgb, 0.0, 1.0); }
vec3 bloom(vec2 px, float r, float lo) {  // light that spills over: only what is brighter than lo
  vec3 s = vec3(0.0); float w = 0.0; for (int i = 0; i < 28; i++) { float q = sqrt((float(i) + 0.5) / 28.0), a = float(i) * 2.39996, g = exp(-q * q * 2.2); s += max(at(px + vec2(cos(a), sin(a)) * q * r) - lo, 0.0) * g; w += g; } return s / w;
}
void other() {
  vec2 px = gl_FragCoord.xy - pc.view.xy, u = px / pc.misc.x; float S = pc.misc.x; vec3 c;
  if (TH == 1) { c = at(px); float n = vn(u * 0.012) * 0.6 + vn(u * 0.05) * 0.4; c *= 0.90 + 0.13 * n; c *= 0.965 + 0.05 * vn(u * vec2(0.9, 0.35)); c += (1.0 - c) * 0.10 * step(0.90, vn(u * 0.8)) * vn(u * 0.1); }
  else if (TH == 2) { c = at(px); c += bloom(px, 22.0 * S, 0.30) * 0.42; c = mix(c, c * c * (3.0 - 2.0 * c), 0.35); }
  else if (TH == 3) { c = at(px); c += bloom(px, 26.0 * S, 0.34) * vec3(0.80, 0.62, 0.50); c += (h1(px) - 0.5) * 0.014; }
  else if (TH == 4) { c = at(px); c = mix(c, c * c * (3.0 - 2.0 * c), 0.25) * vec3(1.02, 1.0, 0.97); }
  else if (TH == 6 || TH == 7) { c = at(px); c += bloom(px, 14.0 * S, 0.45) * 0.35; c = mix(c, c * c * (3.0 - 2.0 * c), 0.30); }
  else if (TH == 8) { c = at(px); c += bloom(px, 20.0 * S, 0.30) * 0.75; c += (h1(px) - 0.5) * 0.014; }
  else if (TH == 9) { c = at(px); c += bloom(px, 18.0 * S, 0.50) * 0.45; c = mix(c, c * c * (3.0 - 2.0 * c), 0.35); }
  else if (TH == 10) { c = at(px); c += bloom(px, 30.0 * S, 0.42) * vec3(0.40, 0.32, 0.24); c = mix(vec3(dot(c, vec3(0.3, 0.59, 0.11))), c, 0.90); c += (h1(px) - 0.5) * 0.012; }
  else if (TH == 11) { c = at(px); c += (bayer4(u) - 0.47) / 15.0; c = floor(clamp(c, 0.0, 1.0) * 15.0 + 0.5) / 15.0; }  // 4096 colors and a checkerboard for everything in between
  else { vec2 e = vec2(0.75, 0.5) * S; c = vec3(at(px - e).r, at(px).g, at(px + e * 0.6).b); c = c * vec3(1.0, 0.965, 0.87) + vec3(0.030, 0.022, 0.026); c *= 0.94 + 0.08 * vn(u * vec2(0.7, 0.5)); }
  o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
void main() {
  if (TH != 0) { other(); return; }
  float k = pc.misc.x;
  vec2 cell = floor((gl_FragCoord.xy - pc.view.xy) / k);
  vec3 c = texture(scene, ((cell + 0.5) * k + pc.view.xy) / pc.view.zw).rgb;
  c = clamp(c, 0.0, 1.0);
  c = mix(c, c * c * (3.0 - 2.0 * c), 0.45);
  c *= mod(cell.y, 2.0) < 1.0 ? 1.02 : 0.96;
  float l = dot(c, vec3(0.3, 0.6, 0.1));
  c += (bayer4(cell) - 0.47) * mix(0.05, 0.10, smoothstep(0.02, 0.35, l));   // gentler in the dark, or black turns to static
  o = vec4(texelFetch(pal, ivec3(clamp(c, 0.0, 1.0) * 63.0 + 0.5), 0).rgb, 1.0);
}
