#version 450
// Shape modes (prm.x, +8 = additive: contributes light but never covers what is underneath):
//  0 flat fill          1 capsule  (uv = pixels from segment centre; y = half length, z = radius, w = glow px)
//  2 ring (uv px; y = radius, z = half thickness, w = glow px)
//  3 SDF text (uv = atlas uv; y = boldness, w = glow)    4 soft radial blob (uv -1..1)
//  5 pixel sprite (sprite atlas, nearest) multiplied by the vertex colour
//  6 tinted sprite: atlas r = coverage, g = how white, b = how dark; colour comes from the vertex
//  7 sprite silhouette in the vertex colour (hit flashes, glows)
// Output is premultiplied alpha. The post pass (post.frag) snaps the finished frame to the palette.
//
// The look is 640x360 in a native-resolution window: round shapes are evaluated on big "low-res" pixels
// (pc.res.z window pixels each) with hard edges. The grid belongs to each shape, not the screen, so things
// still move smoothly on the native grid.
layout(set = 0, binding = 0) uniform sampler2D fontTex;
layout(set = 0, binding = 1) uniform sampler2D sprTex;
layout(push_constant) uniform P { vec4 res; } pc;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 c;
layout(location = 2) flat in vec4 prm;
layout(location = 0) out vec4 o;
void main() {
  int mode = int(prm.x + 0.5);
  bool add = mode >= 8;
  mode &= 7;
  float LP = pc.res.z;
  vec2 dux = dFdx(uv), duy = dFdy(uv);
  if (mode >= 5) {
    vec4 t = texture(sprTex, uv);
    vec3 rgb; float al;
    if (mode == 5) { rgb = t.rgb * c.rgb; al = t.a * c.a; }
    else if (mode == 6) { rgb = mix(c.rgb, vec3(1.0), t.g) * (1.0 - 0.55 * t.b); al = t.r * c.a; }
    else { rgb = c.rgb; al = t.a * c.a; }
    if (al < 0.004) discard;
    o = vec4(rgb * al, add ? 0.0 : al);
    return;
  }
  float a = 1.0, glow = 0.0;
  if (mode == 1 || mode == 2) {
    vec2 q = (floor(uv / LP) + 0.5) * LP;   // centre of this shape-local big pixel
    float d = mode == 1 ? length(vec2(max(abs(q.x) - prm.y, 0.0), q.y)) - prm.z
                        : abs(length(q) - prm.y) - prm.z;
    a = d < LP * 0.35 ? 1.0 : 0.0;          // hard edge; thin lines still show
    if (prm.w > 0.0) { float e = max(d, 0.0) / prm.w; glow = (exp(-e * e * 2.2) * 0.6 + exp(-e * 3.0) * 0.25) * (1.0 - a); }
  } else if (mode == 3) {
    // text uses a finer grid (half a big pixel) so small UI text stays readable
    float tp = max(1.0, LP * 0.5);
    vec2 cellUV = vec2(64.0 / 1024.0, 80.0 / 512.0);
    vec2 base = floor(uv / cellUV) * cellUV;
    vec2 st = tp * vec2(abs(dux.x) + abs(duy.x), abs(dux.y) + abs(duy.y));
    vec2 q = base + (floor((uv - base) / st) + 0.5) * st;
    float s = texture(fontTex, q).r + prm.y;
    a = s > 0.5 ? 1.0 : 0.0;
    if (prm.w > 0.0) glow = smoothstep(0.1, 0.5, s) * (1.0 - a) * prm.w;
  } else if (mode == 4) {
    vec2 st = LP * vec2(abs(dux.x) + abs(duy.x), abs(dux.y) + abs(duy.y));
    vec2 q = (floor(uv / st) + 0.5) * st;
    float r2 = dot(q, q);
    a = exp(-r2 * 4.0) * (1.0 - smoothstep(0.8, 1.0, r2));
  }
  float al = c.a * a;
  if (al + glow <= 0.002) discard;
  vec3 rgb = c.rgb * al + c.rgb * glow * c.a;
  o = vec4(rgb, add ? 0.0 : al);
}
