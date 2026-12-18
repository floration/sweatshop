#version 450
// Colour grading, applied to the finished 3D frame before the HUD is drawn over it (F1 debug menu).
//   p0 = exposure (multiplier), contrast, saturation, vignette
//   p1 = white balance rgb (temperature + tint), lift (shadows)
//   p2 = gamma (midtones), gain (highlights), split-tone amount, -
//   p3 = split-tone shadow colour, p4 = split-tone highlight colour
//   p5 = posterize tone levels (0 off), colour quantize steps per channel (0 off), dither amount, dither pixel size
//   p6 = halftone amount, halftone dot cell size (px), time (s), dither pattern
//   p7 = world outline amount, outline width (px), sensitivity 0..1, fade-out distance (units)
layout(push_constant) uniform PC { vec4 p0; vec4 p1; vec4 p2; vec4 p3; vec4 p4; vec4 p5; vec4 p6; vec4 p7; } pc;
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(set = 0, binding = 1) uniform sampler2D worldDepth;  // the world pass's depth buffer
layout(set = 0, binding = 2) uniform sampler2D vmDepth;     // the view model's (1 where it isn't)
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 o;

const float ZN = 2.0, ZF = 8000.0;  // the world projection's near / far planes (main.cpp)
float viewZ(vec2 uv) { return ZN * ZF / (ZF - texture(worldDepth, uv).r * (ZF - ZN)); }

float hash12(vec2 p) {
  vec3 q = fract(vec3(p.xyx) * 0.1031);
  q += dot(q, q.yzx + 33.33);
  return fract((q.x + q.y) * q.z);
}
float bayer4(vec2 p) {
  ivec2 i = ivec2(mod(p, 4.0));
  int a = i.x ^ i.y, b = i.y;
  return (float(((a & 1) << 3) | ((b & 1) << 2) | (a & 2) | ((b & 2) >> 1)) + 0.5) / 16.0;
}
float bayer2(vec2 p) {
  ivec2 i = ivec2(mod(p, 2.0));
  return (float(((i.x ^ i.y) << 1) | i.y) + 0.5) / 4.0;
}

// 8x8 ordered (Bayer) threshold, 0..1: bit-reversed interleave of (x xor y) and y
float bayer8(vec2 p) {
  ivec2 i = ivec2(mod(p, 8.0));
  int a = i.x ^ i.y, b = i.y;
  int v = ((a & 1) << 5) | ((b & 1) << 4) | ((a & 2) << 2) | ((b & 2) << 1) | ((a & 4) >> 1) | ((b & 4) >> 2);
  return (float(v) + 0.5) / 64.0;
}

// the dither threshold (0..1) for one pixel block, by pattern:
//   0 Bayer 8x8, 1 Bayer 4x4, 2 Bayer 2x2, 3 clustered dot (45 degrees), 4 horizontal lines, 5 diagonal lines,
//   6 crosshatch, 7 interleaved gradient noise, 8 R2 quasi-random ("blue-ish" noise), 9 white noise,
//   10 animated white noise
float ditherT(vec2 p, int kind) {
  if (kind == 1) return bayer4(p);
  if (kind == 2) return bayer2(p);
  if (kind == 3) {
    vec2 q = mat2(0.7071, -0.7071, 0.7071, 0.7071) * p * (3.14159 / 4.0);
    return 0.5 + 0.25 * (cos(q.x) + cos(q.y));
  }
  if (kind == 4) return fract(p.y / 4.0) * 0.9375 + 0.03125;
  if (kind == 5) return fract((p.x + p.y) / 6.0) * 0.9 + 0.05;
  if (kind == 6) return min(abs(fract((p.x + p.y) / 8.0) - 0.5), abs(fract((p.x - p.y) / 8.0) - 0.5)) * 2.0;
  if (kind == 7) return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
  if (kind == 8) return fract(dot(p, vec2(0.7548776662, 0.5698402910)) + 0.5);
  if (kind == 9) return hash12(p);
  if (kind == 10) return hash12(p + floor(pc.p6.z * 30.0) * vec2(37.1, 17.3));
  return bayer8(p);
}

// print-style halftone: one dot screen per channel at its own angle, dot area = channel value
vec3 halftone(vec3 c, vec2 fc, float size) {
  vec3 outc;
  float ang[3] = float[](0.2618, 1.3090, 0.7854);  // 15, 75, 45 degrees
  for (int k = 0; k < 3; k++) {
    float s = sin(ang[k]), co = cos(ang[k]);
    vec2 p = mat2(co, -s, s, co) * fc / size;
    vec2 cell = fract(p) - 0.5;
    float r = sqrt(clamp(c[k], 0.0, 1.0) / 3.14159) * 1.05;
    float aa = 0.75 / size;
    outc[k] = smoothstep(r + aa, r - aa, length(cell));
  }
  return outc;
}

void main() {
  vec4 sc = texture(scene, vUV);
  vec3 c = sc.rgb;
  // scene alpha 0 = a player model (skin.frag): graded like everything else, but never dithered, posterized,
  // quantized or halftoned (goochie). Nearest sampling, so the mask is exact per pixel.
  bool model = sc.a < 0.5;
  // alpha 0.25: a player being electrocuted by the shaft (skin.frag): its outline is drawn white, not black
  bool zapped = sc.a > 0.1 && sc.a < 0.35;
  // alpha 0.4: a dissolving gib chunk (skin.frag): no outline on it at all (goochie)
  bool noLine = sc.a > 0.35 && sc.a < 0.5;
  c *= pc.p0.x;                                   // exposure
  c *= pc.p1.rgb;                                 // temperature / tint
  c = c * pc.p2.y + pc.p1.w * (1.0 - c);          // gain (highlights) and lift (shadows)
  c = pow(max(c, vec3(0.0)), vec3(pc.p2.x));      // gamma (midtones)
  c = (c - 0.5) * pc.p0.y + 0.5;                  // contrast around middle grey
  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
  c = mix(vec3(l), c, pc.p0.z);                   // saturation
  float L = clamp(l, 0.0, 1.0);                   // split toning: tint shadows and highlights separately
  c += pc.p2.z * ((1.0 - L) * (1.0 - L) * (pc.p3.rgb - 0.5) + L * L * (pc.p4.rgb - 0.5)) * 0.6;
  vec2 q = (vUV - 0.5) * vec2(1.25, 1.0);         // vignette
  c *= 1.0 - pc.p0.w * smoothstep(0.2, 0.85, length(q) * 1.2);
  c = clamp(c, 0.0, 1.0);
  // alpha 0.75: a pickup's plate / icon (world.frag): its exact colour, ungraded and unstylized (goochie: the same
  // colour as the weapon list); world outlines still go over it
  bool exact = sc.a > 0.6 && sc.a < 0.9;
  if (exact) c = clamp(sc.rgb, 0.0, 1.0);
  vec2 fc = gl_FragCoord.xy;
  // world outlines from the world pass's depth: silhouettes (a neighbour much farther away) and creases (1/depth is
  // linear across any flat surface, so a kink in it marks where two faces meet). Not over the view model.
  if (pc.p7.x > 0.001 && !noLine && texture(vmDepth, vUV).r >= 1.0) {
    vec2 px = pc.p7.y / vec2(textureSize(worldDepth, 0));
    // (and not on the pixels bordering a gib chunk either, so no line traces its edge from the world side)
    float al = texture(scene, vUV - vec2(px.x, 0)).a, ar = texture(scene, vUV + vec2(px.x, 0)).a;
    float ad = texture(scene, vUV - vec2(0, px.y)).a, au = texture(scene, vUV + vec2(0, px.y)).a;
    bool nearGib = (al > 0.35 && al < 0.5) || (ar > 0.35 && ar < 0.5) || (ad > 0.35 && ad < 0.5) || (au > 0.35 && au < 0.5);
    float zc = viewZ(vUV);
    float zl = viewZ(vUV - vec2(px.x, 0)), zr = viewZ(vUV + vec2(px.x, 0));
    float zd = viewZ(vUV - vec2(0, px.y)), zu = viewZ(vUV + vec2(0, px.y));
    float s = pc.p7.z;
    float sil = max(max(zl, zr), max(zd, zu)) - zc;          // only the nearer side of a jump draws the line
    float eSil = smoothstep(1.0, 1.5, sil / (zc * mix(0.6, 0.03, s)));
    float ic = 1.0 / zc;
    float kink = (abs(1.0 / zl + 1.0 / zr - 2.0 * ic) + abs(1.0 / zd + 1.0 / zu - 2.0 * ic)) / ic;
    float eCrease = smoothstep(1.0, 1.6, kink / (mix(0.006, 0.0002, s) * pc.p7.y));
    float fade = 1.0 - smoothstep(pc.p7.w * 0.6, pc.p7.w, zc);
    if (!nearGib) c = mix(c, vec3(zapped ? 1.0 : 0.0), max(eSil, eCrease) * fade * pc.p7.x);
  }
  if (model || exact) { o = vec4(c, 1.0); return; }
  // halftone, mixed in by its amount
  if (pc.p6.x > 0.001) c = mix(c, halftone(c, fc, max(pc.p6.y, 2.0)), pc.p6.x);
  // ordered dither offset (in steps of whichever quantizer runs), in blocks of the dither pixel size
  float d = (ditherT(floor(fc / max(pc.p5.w, 1.0)), int(pc.p6.w + 0.5)) - 0.5) * pc.p5.z;
  float tones = pc.p5.x, steps = pc.p5.y;
  if (pc.p5.z > 0.001 && tones < 1.5 && steps < 0.5) steps = 3.0;  // dither alone: 4 levels per channel
  // posterize: bands of brightness, hue kept
  if (tones > 1.5) {
    float lc = max(dot(c, vec3(0.2126, 0.7152, 0.0722)), 1e-4);
    float lq = clamp(floor(lc * (tones - 1.0) + 0.5 + d) / (tones - 1.0), 0.0, 1.0);
    c = clamp(c * (lq / lc), 0.0, 1.0);
    if (lq <= 0.0) c = vec3(0.0);
  }
  // colour quantization: each channel snapped to a few steps (a small fixed palette)
  if (steps > 0.5) c = clamp(floor(c * steps + 0.5 + d) / steps, 0.0, 1.0);
  o = vec4(c, 1.0);
}
