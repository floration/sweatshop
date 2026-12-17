// Shared fog (included by bsp/world/skin.frag; needs the PC push block and vP).
//   pc.misc.x = distance fog density (squared exponential: thick, with a clear zone up close)
// The push block is full, so colours travel as 8-bit RGB packed into the raw bits of one float each:
//   pc.misc.y = distance fog colour (also the clear colour), pc.misc.z = volumetric fog colour,
//   pc.misc.w = z-buffer view near colour,
//   pc.lcol.w bits: 0-23 z-buffer view far colour, 24-30 volumetric fog amount (percent), 31 z-buffer view on
// Volumetric fog: a short ray march from the camera to the surface through drifting 3D value noise, so patches of
// haze hang in the air and move; a rocket/rail flash (pc.lpos/lcol) lights the fog around it.

float fogHash(vec3 p) {
  p = fract(p * 0.3183099 + 0.1);
  p *= 17.0;
  return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}
float fogNoise(vec3 x) {
  vec3 i = floor(x), f = fract(x);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(mix(fogHash(i), fogHash(i + vec3(1, 0, 0)), f.x), mix(fogHash(i + vec3(0, 1, 0)), fogHash(i + vec3(1, 1, 0)), f.x), f.y),
             mix(mix(fogHash(i + vec3(0, 0, 1)), fogHash(i + vec3(1, 0, 1)), f.x), mix(fogHash(i + vec3(0, 1, 1)), fogHash(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
vec3 unpackCol(float f) {
  uint u = floatBitsToUint(f);
  return vec3(float(u & 255u), float((u >> 8) & 255u), float((u >> 16) & 255u)) / 255.0;
}
bool fogDepthView() { return (floatBitsToUint(pc.lcol.w) >> 31) != 0u; }
vec3 depthNearCol() { return unpackCol(pc.misc.w); }
vec3 depthFarCol() { return unpackCol(pc.lcol.w); }

// the z-buffer view's ramp: 0 up close .. 1 far away (view depth, high contrast)
float depthRamp(vec3 P) {
  vec3 Fw = normalize(vec3(pc.vp[0][3], pc.vp[1][3], pc.vp[2][3]));
  float z = max(dot(P - pc.cam.xyz, Fw), 0.0);
  float v = 1.0 - exp(-z / 700.0);
  v = clamp((v - 0.45) * 1.6 + 0.45, 0.0, 1.0);
  return v * v * (3.0 - 2.0 * v);
}
vec3 depthColour(vec3 P) { return mix(depthNearCol(), depthFarCol(), depthRamp(P)); }
// models (players, items, the gun): in the z-buffer view they fade into the depth colour at their distance just
// like the walls behind them, so the ramp acts as fog on them too; then the regular fog
vec3 applyFog(vec3 col, vec3 P);
vec3 applyModelFog(vec3 col, vec3 P) {
  if (fogDepthView()) col = mix(col, depthColour(P), depthRamp(P));
  return applyFog(col, P);
}

vec3 applyFog(vec3 col, vec3 P) {
  vec3 fc = unpackCol(pc.misc.y);
  vec3 vc = unpackCol(pc.misc.z);
  vec3 D = P - pc.cam.xyz;
  float d = length(D);
  float k = pc.misc.x * d;
  col = mix(col, fc, 1.0 - exp(-k * k));
  float vol = float((floatBitsToUint(pc.lcol.w) >> 24) & 127u) / 100.0;
  if (vol > 0.0) {
    const int N = 12;
    float L = min(d, 1600.0);
    float st = L / float(N);
    float j = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    vec3 dir = D / max(d, 1e-3);
    vec3 wind = vec3(18.0, 7.0, 2.5) * pc.cam.w;
    float T = 1.0;
    vec3 S = vec3(0.0);
    for (int i = 0; i < N; i++) {
      vec3 p = pc.cam.xyz + dir * ((float(i) + j) * st);
      vec3 q = (p + wind) * 0.0055;
      float n = fogNoise(q) * 0.65 + fogNoise(q * 2.3 + vec3(7.1, 3.7, 1.3)) * 0.35;
      float den = vol * 0.0035 * smoothstep(0.32, 0.8, n);
      vec3 dl = pc.lpos.xyz - p;
      float att = clamp(1.0 - length(dl) / max(pc.lpos.w, 1.0), 0.0, 1.0);
      vec3 sc = vc * 1.08 + pc.lcol.rgb * att * att * 2.5;
      float a = 1.0 - exp(-den * st);
      S += T * a * sc;
      T *= 1.0 - a;
    }
    col = col * T + S;
  }
  return col;
}
