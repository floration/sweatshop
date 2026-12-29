// The surface of the lake, number for number the one the stones hit: src/water.h. Wind waves are a sum, the rings of the stones come from the
// grid the game works out.
const int RT = 32, RN = 320, RU = 36; const float RCELL = .05;
layout(std430, set = 0, binding = 12) readonly buffer Rings { int at[RN * RN]; float h[]; } G_;
float cellHash(int x, int z) { uint h = uint(x) * 374761393u + uint(z) * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return float(h & 0xffffu) / 65535.; }
float gustNoise(vec2 p) { vec2 i = floor(p), f = p - i; ivec2 a = ivec2(i); f = f * f * (3. - 2. * f); return mix(mix(cellHash(a.x, a.y), cellHash(a.x + 1, a.y), f.x), mix(cellHash(a.x, a.y + 1), cellHash(a.x + 1, a.y + 1), f.x), f.y); }
float gust(vec2 p) { float a = gustNoise((p - U.wind.xy * U.wind.z) / 23.), b = gustNoise((p - U.wind.xy * U.wind.z * 1.3) / 7. + vec2(40., 11.)), n = smoothstep(.18, .85, a * .7 + b * .3); return U.wind.w * (.12 + 1.45 * n) * (.22 + .78 * smoothstep(2., 48., -p.y)); }
// foot: how much water one pixel covers. Waves smaller than that become shine instead of shape: lost gets their slope squared
float windWaves(vec2 p, float foot, out vec2 slope, out float lost) {
  slope = vec2(0.); lost = 0.; float y = 0.; if (U.wind.w <= 0.) return 0.; float A = gust(p);
  for (int i = 0; i < 24; i++) { vec4 w = U.wv[i]; float a = U.wa[i >> 2][i & 3] * A, k = w.z, keep = exp(-foot * foot * k * k * .35), q = k * dot(w.xy, p) + w.w; y += a * sin(q) * keep; slope += w.xy * (a * k * cos(q) * keep); lost += .5 * a * a * k * k * (1. - keep * keep); }
  return y;
}
float ringAt(int s, ivec2 c) { return G_.h[s * RU * RU + (c.y + 2) * RU + c.x + 2]; }
// smooth (cubic B-spline) height and slope of the grid
float rings(vec2 p, out vec2 slope) {
  slope = vec2(0.); vec2 g = (p + float(RN * RT) * RCELL * .5) / RCELL - .5, f = floor(g); ivec2 c = ivec2(f), t = c >> 5; if (any(lessThan(t, ivec2(0))) || any(greaterThanEqual(t, ivec2(RN)))) return 0.;
  int s = G_.at[t.y * RN + t.x]; if (s < 0) return 0.; c -= t << 5; vec2 u = g - f; vec4 wx, wy, dx, dy; float a = u.x, b = u.y;
  wx = vec4((1. - a) * (1. - a) * (1. - a), 3. * a * a * a - 6. * a * a + 4., -3. * a * a * a + 3. * a * a + 3. * a + 1., a * a * a) / 6.; wy = vec4((1. - b) * (1. - b) * (1. - b), 3. * b * b * b - 6. * b * b + 4., -3. * b * b * b + 3. * b * b + 3. * b + 1., b * b * b) / 6.;
  dx = vec4(-(1. - a) * (1. - a), 3. * a * a - 4. * a, -3. * a * a + 2. * a + 1., a * a) * .5; dy = vec4(-(1. - b) * (1. - b), 3. * b * b - 4. * b, -3. * b * b + 2. * b + 1., b * b) * .5; float y = 0.;
  for (int j = 0; j < 4; j++) { vec4 h = vec4(ringAt(s, c + ivec2(-1, j - 1)), ringAt(s, c + ivec2(0, j - 1)), ringAt(s, c + ivec2(1, j - 1)), ringAt(s, c + ivec2(2, j - 1))); float r = dot(h, wx); y += r * wy[j]; slope += vec2(dot(h, dx) * wy[j], r * dy[j]) / RCELL; } return y;
}
