#version 450
// Shape modes (prm.x, +8 = "light": drawn as a sparse dither on top instead of covering):
//  0 flat fill          1 capsule  (uv = pixels from segment centre; y = half length, z = radius, w = glow px)
//  2 ring (uv px; y = radius, z = half thickness, w = glow px)
//  3 SDF text (uv = atlas uv; y = boldness, w = glow)    4 soft radial blob (uv -1..1)
//  5 pixel sprite (sprite atlas, nearest) multiplied by the vertex colour
//  6 tinted sprite: atlas r = coverage, g = how white, b = how dark; colour comes from the vertex
//  7 sprite silhouette in the vertex colour (hit flashes, glows)
//
// The look: a 640x360-style picture in a native-resolution window.
//  - Round shapes are evaluated on a grid of big "low-res" pixels (pc.res.z window pixels each). The grid is
//    anchored to each shape, not the screen, so things still move on the fine native grid.
//  - Every pixel is forced to the nearest colour of the fixed 32-colour palette.
//  - Nothing is ever half see-through: partial coverage becomes an ordered dither on the low-res grid.
layout(set = 0, binding = 0) uniform sampler2D fontTex;
layout(set = 0, binding = 1) uniform sampler2D sprTex;
layout(push_constant) uniform P { vec4 res; } pc;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) flat in vec4 prm;
layout(location = 0) out vec4 o;

const vec3 PAL[32] = vec3[32](
  vec3(0x2f, 0x25, 0x56), vec3(0x58, 0x4c, 0x84), vec3(0x82, 0x7c, 0xaf), vec3(0xae, 0xab, 0xd3), vec3(0xce, 0xcf, 0xf0),
  vec3(0xff, 0xff, 0xff), vec3(0xc9, 0xff, 0xbf), vec3(0x78, 0xd8, 0xb7), vec3(0x34, 0xad, 0xa1), vec3(0x25, 0x7d, 0x9b),
  vec3(0x25, 0xbc, 0xc6), vec3(0xa0, 0xff, 0xf0), vec3(0x84, 0xa5, 0x94), vec3(0xcf, 0xd3, 0xaf), vec3(0xff, 0xf2, 0xd1),
  vec3(0xff, 0xd9, 0xae), vec3(0xff, 0xa5, 0x82), vec3(0xff, 0x80, 0x7e), vec3(0xff, 0x54, 0x70), vec3(0x98, 0x58, 0x68),
  vec3(0xb7, 0x84, 0x82), vec3(0xdd, 0xa4, 0x9f), vec3(0xe0, 0xbd, 0xc1), vec3(0x77, 0x89, 0xef), vec3(0x5e, 0xc1, 0xff),
  vec3(0xba, 0xe6, 0xff), vec3(0xe2, 0xd3, 0xff), vec3(0xbe, 0x9b, 0xff), vec3(0x99, 0x68, 0xe2), vec3(0xff, 0x9b, 0xb6),
  vec3(0xff, 0xcc, 0xdc), vec3(0xff, 0xea, 0xf6));

vec3 nearestPal(vec3 col) {
  col = clamp(col, 0.0, 1.0) * 255.0;
  float best = 1e20; vec3 bc = PAL[0];
  for (int i = 0; i < 32; i++) {
    vec3 d = col - PAL[i];
    float rm = (col.r + PAL[i].r) * 0.5 / 256.0;   // "redmean" weighting: cheap and close to how we see it
    float e = (2.0 + rm) * d.r * d.r + 4.0 * d.g * d.g + (3.0 - rm) * d.b * d.b;
    if (e < best) { best = e; bc = PAL[i]; }
  }
  return bc / 255.0;
}
float bayer4(vec2 p) {
  ivec2 q = ivec2(mod(floor(p), 4.0));
  const float m[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
  return (m[q.y * 4 + q.x] + 0.5) / 16.0;
}
void main() {
  int mode = int(prm.x + 0.5);
  bool add = mode >= 8;
  mode &= 7;
  float LP = pc.res.z;                 // one low-res pixel, in window pixels
  vec2 dux = dFdx(uv), duy = dFdy(uv);  // (taken up front: derivatives need uniform control flow)
  vec3 rgb; float al;
  if (mode >= 5) {
    vec4 t = texture(sprTex, uv);
    if (mode == 5) { rgb = t.rgb * c.rgb; al = t.a * c.a; }
    else if (mode == 6) { rgb = mix(c.rgb, vec3(1.0), t.g) * (1.0 - 0.55 * t.b); al = t.r * c.a; }
    else { rgb = c.rgb; al = t.a * c.a; }
    al = t.a > 0.5 || mode == 6 ? al : 0.0;
  } else {
    float a = 1.0, glow = 0.0;
    if (mode == 1 || mode == 2) {
      vec2 q = (floor(uv / LP) + 0.5) * LP;   // the centre of this shape-local big pixel
      float d = mode == 1 ? length(vec2(max(abs(q.x) - prm.y, 0.0), q.y)) - prm.z
                          : abs(length(q) - prm.y) - prm.z;
      // thin shapes never vanish: anything at least ~a third of a big pixel thick still shows
      a = d < LP * 0.35 ? 1.0 : 0.0;
      if (prm.w > 0.0) { float e = max(d, 0.0) / prm.w; glow = (exp(-e * e * 2.2) * 0.6 + exp(-e * 3.0) * 0.25) * (1.0 - a); }
    } else if (mode == 3) {
      // text keeps a finer pixel grid (half a big pixel) so small UI text stays readable
      float tp = max(1.0, LP * 0.5);
      vec2 cellUV = vec2(64.0 / 1024.0, 80.0 / 512.0);
      vec2 base = floor(uv / cellUV) * cellUV;
      vec2 step = tp * vec2(abs(dux.x) + abs(duy.x), abs(dux.y) + abs(duy.y));
      vec2 q = base + (floor((uv - base) / step) + 0.5) * step;
      float s = texture(fontTex, q).r + prm.y;
      a = s > 0.5 ? 1.0 : 0.0;
      if (prm.w > 0.0) glow = smoothstep(0.1, 0.5, s) * (1.0 - a) * prm.w;
    } else if (mode == 4) {
      vec2 step = LP * vec2(abs(dux.x) + abs(duy.x), abs(dux.y) + abs(duy.y));
      vec2 q = (floor(uv / step) + 0.5) * step;
      float r2 = dot(q, q);
      a = exp(-r2 * 4.0) * (1.0 - smoothstep(0.8, 1.0, r2));
    }
    rgb = c.rgb;
    al = c.a * a + c.a * glow * 0.8;
  }
  if (add) al *= 0.6;   // lights are a sparse sprinkle over what's below
  // screen-door transparency on the low-res grid, then the palette
  if (al < 0.999 && al < bayer4(gl_FragCoord.xy / LP)) discard;
  if (al <= 0.004) discard;
  o = vec4(nearestPal(rgb), 1.0);
}
