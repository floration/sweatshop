#version 450
// Blows the 480x360 picture up to the window with nearest filtering, snaps every pixel to the ENDESGA 32 palette
// through a light 4x4 ordered dither, and (when the pixels are big enough) darkens the gaps between them like a
// handheld LCD.
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(push_constant) uniform P { vec4 dst; vec4 opt; } pc;  // dst: x, y, w, h in window px; opt: palette on, lcd strength
layout(location = 0) out vec4 o;
const vec3 PAL[32] = vec3[32](
  vec3(0.745,0.290,0.184), vec3(0.843,0.463,0.263), vec3(0.918,0.831,0.667), vec3(0.894,0.651,0.447),
  vec3(0.722,0.435,0.314), vec3(0.451,0.243,0.224), vec3(0.243,0.153,0.192), vec3(0.635,0.149,0.200),
  vec3(0.894,0.231,0.267), vec3(0.969,0.463,0.133), vec3(0.996,0.682,0.204), vec3(0.996,0.906,0.380),
  vec3(0.388,0.780,0.302), vec3(0.243,0.537,0.282), vec3(0.149,0.361,0.259), vec3(0.098,0.235,0.243),
  vec3(0.071,0.306,0.537), vec3(0.000,0.600,0.859), vec3(0.173,0.910,0.961), vec3(1.000,1.000,1.000),
  vec3(0.753,0.796,0.863), vec3(0.545,0.608,0.706), vec3(0.353,0.412,0.533), vec3(0.227,0.267,0.400),
  vec3(0.149,0.169,0.267), vec3(0.094,0.078,0.145), vec3(1.000,0.000,0.267), vec3(0.408,0.220,0.424),
  vec3(0.710,0.314,0.533), vec3(0.965,0.459,0.478), vec3(0.910,0.718,0.588), vec3(0.761,0.522,0.412));
const float BAYER[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
void main() {
  vec2 uv = (gl_FragCoord.xy - pc.dst.xy) / pc.dst.zw;
  if (uv.x < 0.0 || uv.y < 0.0 || uv.x >= 1.0 || uv.y >= 1.0) { o = vec4(0.094, 0.078, 0.145, 1.0); return; }
  vec2 res = vec2(textureSize(scene, 0));
  vec2 p = uv * res;
  ivec2 ip = ivec2(p);
  vec3 c = texelFetch(scene, ip, 0).rgb;
  if (pc.opt.x > 0.5) {
    float d = (BAYER[(ip.x & 3) + (ip.y & 3) * 4] + 0.5) / 16.0 - 0.5;
    c += d * 0.085;
    float best = 1e9; vec3 bc = c;
    for (int i = 0; i < 32; i++) {
      vec3 e = c - PAL[i];
      float dd = dot(e * e, vec3(0.30, 0.50, 0.20));
      if (dd < best) { best = dd; bc = PAL[i]; }
    }
    c = bc;
  }
  if (pc.opt.y > 0.0) {
    vec2 cell = pc.dst.zw / res;
    vec2 f = fract(p) * cell;
    if (f.x < 1.0 || f.y < 1.0) c *= 1.0 - pc.opt.y;
  }
  o = vec4(c, 1.0);
}
