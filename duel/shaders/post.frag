#version 450
// Colour grading, applied to the finished 3D frame before the HUD is drawn over it (F1 debug menu).
//   p0 = exposure (multiplier), contrast, saturation, vignette
//   p1 = white balance rgb (temperature + tint), lift (shadows)
//   p2 = gamma (midtones), gain (highlights), split-tone amount, -
//   p3 = split-tone shadow colour, p4 = split-tone highlight colour
//   p5 = posterize tone levels (0 off), colour quantize steps per channel (0 off), dither amount, dither pixel size
//   p6 = halftone amount, halftone dot cell size (px), -, -
layout(push_constant) uniform PC { vec4 p0; vec4 p1; vec4 p2; vec4 p3; vec4 p4; vec4 p5; vec4 p6; vec4 p7; } pc;
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 o;

// 8x8 ordered (Bayer) threshold, 0..1: bit-reversed interleave of (x xor y) and y
float bayer8(vec2 p) {
  ivec2 i = ivec2(mod(p, 8.0));
  int a = i.x ^ i.y, b = i.y;
  int v = ((a & 1) << 5) | ((b & 1) << 4) | ((a & 2) << 2) | ((b & 2) << 1) | ((a & 4) >> 1) | ((b & 4) >> 2);
  return (float(v) + 0.5) / 64.0;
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
  vec3 c = texture(scene, vUV).rgb;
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
  vec2 fc = gl_FragCoord.xy;
  // halftone, mixed in by its amount
  if (pc.p6.x > 0.001) c = mix(c, halftone(c, fc, max(pc.p6.y, 2.0)), pc.p6.x);
  // ordered dither offset (in steps of whichever quantizer runs), in blocks of the dither pixel size
  float d = (bayer8(floor(fc / max(pc.p5.w, 1.0))) - 0.5) * pc.p5.z;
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
