#version 450
// The 1997 step: more contrast, faint scanlines, then every pixel is dithered onto a fixed palette.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler3D pal;   // 64x64x64: the nearest palette color for any color
layout(push_constant) uniform P { vec4 view; vec4 misc; } pc;  // view: picture origin and window size in pixels; misc.x: screen pixels per dot
layout(location = 0) out vec4 o;
float bayer2(vec2 a) { a = floor(a); return fract(a.x * 0.5 + a.y * a.y * 0.75); }
float bayer4(vec2 a) { return bayer2(a * 0.5) * 0.25 + bayer2(a); }
void main() {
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
