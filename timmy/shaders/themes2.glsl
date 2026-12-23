// The second five looks, after Stained Glass turned out to be the favorite: strong color, light, and one real craft each.
// Included by themes.glsl, which has the helpers.
const float TAU = 6.2831853;
const int MOSAIC = 6, ENAMEL = 7, UV = 8, GEMS = 9, PAPER = 10;

bool isBall(int m) { return m == 1 || m == 7; }
vec3 jewel(int m, vec3 c) {  // bright and pure, but grays keep their own brightness
  float L = lum(c); vec3 f = sat(c, m == 5 ? 0.8 : 1.45); float mx = max(max(f.r, f.g), max(f.b, 0.05));
  f *= mix(1.0, 0.92 / mx, isBall(m) ? 0.75 * hued(c) : 0.42); if (m == 5) f *= vec3(0.62, 0.74, 0.92); if (isBall(m) && L < 0.4 && hued(c) < 0.5) f *= 0.40; return f;
}
vec3 goldc(float k) { return mix(vec3(0.20, 0.10, 0.03), vec3(1.0, 0.80, 0.40), clamp(k, 0.0, 1.0)); }
vec4 fan(vec2 w, float R) {  // overlapping scales: distance from the scale's center, angle, and its number
  float j0 = floor(w.y / R);
  for (int k = 1; k >= -1; k--) { float j = j0 + float(k), off = mod(j, 2.0) * R; vec2 id = vec2(floor((w.x - off) / (2.0 * R) + 0.5), j), r = w - vec2(id.x * 2.0 * R + off, j * R); if (dot(r, r) < R * R * 1.0001) return vec4(length(r), atan(r.y, r.x), id); }
  return vec4(R, 0.0, 0.0, 0.0);
}
bool bigRock(int m, vec2 h) { return m == 15 && h.x > 300.0; }
float vign(vec2 q) { vec2 k = q * q; return smoothstep(0.40, 1.9, dot(k, k) + k.x * k.y * 1.4); }
float rim(vec2 p, vec2 h) { return abs(p.x) - h.x > abs(p.y) - h.y ? p.y : p.x; }

// ---------------------------------------------------------------- 6: a floor of glass and gold tiles
vec3 tile(vec2 f, vec2 half2, vec2 id, vec3 col, float gold) {  // f: from the tile's middle. Every tile sits a little crooked, so some of them catch the light
  float e = min(half2.x - abs(f.x), half2.y - abs(f.y)), a = pc.misc.x, h1 = hash(id + 3.0), h2 = hash(id + 41.0);
  vec3 c = col * (0.70 + 0.55 * h1); c += c * (f.x + f.y) / (half2.x + half2.y) * (h2 - 0.5) * 0.8; float tw = 0.5 + 0.5 * sin(pc.misc.y * 0.9 + h2 * 40.0);
  c += mix(col * 0.8, vec3(1.0, 0.82, 0.45), gold) * smoothstep(0.86, 1.0, h2) * (0.25 + 0.55 * tw) * mix(0.6, 1.0, gold); return mix(vec3(0.030, 0.026, 0.036), c, smoothstep(0.30, 0.30 + a * 1.2, e));
}
vec3 tiles(vec2 w, float T, vec3 col, float gold) { vec2 u = w / T; u.x += 0.5 * mod(floor(u.y), 2.0); vec2 id = floor(u); return tile((u - id - 0.5) * T, vec2(T * 0.5), id, col, gold); }
vec4 mosaic(int m, int t, float d, vec2 p, vec2 h, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb);
  if (m == 0) { if (t != 8 && fFx.y <= 0.0 && L > 0.12) c.rgb = sat(c.rgb, 1.35) * 1.1; return c; }
  if (m == 6) { c = fC0; c.a *= pow(clamp(1.0 - length(q), 0.0, 1.0), 1.8) * 0.55; return c; }
  if (m == 23) return vec4(0.012, 0.010, 0.022, fC0.a * 0.95 * vign(q));
  if (m == 21) { c.rgb = tiles(w, 7.0, sat(fC0.rgb, 1.2), 0.0); c.a *= smoothstep(1.0, 0.5, length(q)) * 0.8; return c; }
  if (m == 18) { if (L < 0.30) return vec4(0.03, 0.026, 0.036, c.a); vec2 u = w + vec2(sin(w.y * 0.03), sin(w.x * 0.03)) * 3.0; float n = fbm(w * 0.02); return vec4(tiles(u, 8.6, mix(vec3(0.33, 0.19, 0.075), vec3(0.42, 0.29, 0.13), n), 1.0), c.a); }
  if (m == 9 || m == 11) { vec2 u = w + vec2(0.0, sin(w.x * 0.045) * 5.0); float n = 0.5 + 0.5 * sin(floor(u.y / 7.5) * 0.9 + w.x * 0.03 - T * 1.1); vec3 k = m == 9 ? mix(vec3(0.02, 0.26, 0.48), vec3(0.16, 0.72, 0.74), n * n) : mix(vec3(0.70, 0.05, 0.02), vec3(1.0, 0.55, 0.08), n); return vec4(tiles(u, 7.5, k, 0.0), c.a); }
  if (isGround(m) || bigRock(m, h)) {
    const float R = 60.0, S = 10.0; vec4 f = fan(w, R); float ring = floor(f.x / S), n = max(floor(TAU * (ring + 0.5) + 0.5), 3.0), ua = (f.y / TAU + 0.5) * n, ia = floor(ua); vec2 at = vec2((ua - ia - 0.5) * TAU * max(f.x, S * 0.5) / n, f.x - (ring + 0.5) * S);
    float hk = hash(f.zw + 7.0); vec3 b = m == 10 ? mix(vec3(0.025, 0.145, 0.310), vec3(0.018, 0.270, 0.245), hk) : sat(mix(fC0.rgb, fC1.rgb, hk), 1.6) * 0.75; b *= mix(1.25, 0.70, f.x / R); float edge = step(4.5, ring); b = mix(b, vec3(0.34, 0.23, 0.08), edge); if (ring < 0.5) b = m == 10 ? vec3(0.26, 0.09, 0.14) : b * 1.6;
    return vec4(tile(at, vec2(TAU * max(f.x, S * 0.5) / n, S) * 0.5, vec2(ia + ring * 57.0, f.z * 13.0 + f.w * 131.0), b, edge), c.a);
  }
  if (m == 19) return vec4(tiles(w, 10.0, mix(vec3(0.085, 0.045, 0.115), vec3(0.120, 0.050, 0.085), fbm(w * 0.02)), 0.0), 1.0);
  if (m == 14) { vec3 k = tiles(w, 9.0, vec3(0.94, 0.87, 0.70), 0.0); c.rgb = mix(vec3(0.90, 0.83, 0.67), k, 0.22); if (v < 1.2) c.rgb = vec3(0.03); return c; }
  if (m == 20) { float u = rim(p, h), W = fPar.y, i = floor(u / 9.0); vec3 k = mod(i, 3.0) < 1.0 ? vec3(0.62, 0.07, 0.10) : vec3(0.80, 0.57, 0.20); return vec4(tile(vec2(u - (i + 0.5) * 9.0, v - W * 0.5), vec2(4.5, W * 0.5), vec2(i, W), k, 1.0), 1.0); }
  if (m == 24 || m == 25) { vec3 k = tiles(w, m == 24 ? 8.0 : 9.0, sat(fC0.rgb, 1.35) * (m == 24 ? 1.45 : 1.5) + 0.02, 0.0); k = mix(k, sat(fC0.rgb, 1.35) * 1.3, 0.35) * (1.08 - 0.30 * dot(q, q)); float o = m == 24 ? 4.6 : 3.8; if (v < o) { float u = rim(p, h), i = floor(u / 6.0); k = tile(vec2(u - (i + 0.5) * 6.0, v - o * 0.5), vec2(3.0, o * 0.5), vec2(i, 7.0), mix(vec3(0.66, 0.46, 0.17), fC1.rgb, 0.3), 1.0); } return vec4(k, fC0.a); }
  vec3 f = jewel(m, c.rgb); f *= 0.42 + 0.72 * dif;
  if (s > 8.5 && t != 8) {  // courses of tiles that follow the outline inward
    float Z = s > 24.0 ? 6.0 : 5.0, r = floor(v / Z), len = (h.x + h.y) * 0.5 * TAU * max(1.0 - (r + 0.5) * Z / s, 0.12), n = max(floor(len / Z), 3.0), a = (atan(p.y / h.y, p.x / h.x) / TAU + 0.5) * n + r * 0.37, i = floor(a);
    vec3 k = tile(vec2((a - i - 0.5) * len / n, v - (r + 0.5) * Z), vec2(len / n, Z) * 0.5, vec2(i, r + fFx.z * 90.0), f * 1.34, 0.0); f = max(k, f * 0.42);  /* thin colored grout, or small things turn to soot */
  }
  if (isBall(m) || m == 5) f += vec3(1.0, 0.97, 0.88) * smoothstep(0.955, 0.985, dif) * 0.75; return vec4(f, c.a);
}

// ---------------------------------------------------------------- 7: cloisonne, glassy enamel between gold wires
float wire(float x, float th) { return clamp(0.5 - (abs(x) - th) / pc.misc.x, 0.0, 1.0); }
vec4 enamel(int m, int t, float d, vec2 p, vec2 h, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb); vec3 a = fd(w * 0.035); float sheen = 0.62 + 0.55 * noise(w * 0.013 + 5.0); vec3 gw = goldc(0.42 + 0.55 * noise(w * 0.05 + 2.0));
  if (m == 0) { if (t != 8 && fFx.y <= 0.0 && L > 0.12) c.rgb = sat(c.rgb, 1.3) * 1.1; return c; }
  if (m == 6) { c = fC0; c.a *= pow(clamp(1.0 - length(q), 0.0, 1.0), 1.8) * 0.50; return c; }
  if (m == 23) return vec4(0.010, 0.012, 0.030, fC0.a * 0.95 * vign(q));
  if (m == 21) { float r = length(q) + (fbm(p * 0.07 + T * 0.2) - 0.5) * 0.7; c.rgb = mix(sat(fC0.rgb, 1.3) * (1.2 - 0.6 * r), gw, wire((r - 0.72) * s, 0.8)); c.a *= step(r, 0.76) * 0.85; return c; }
  if (m == 9) { vec4 f = fan(w + vec2(T * 3.0, 0.0), 21.0); vec3 k = mix(vec3(0.03, 0.40, 0.52), vec3(0.02, 0.13, 0.36), f.x / 21.0) * (0.8 + 0.6 * a.x); k = mix(k, gw * 0.8, max(wire(f.x - 20.4, 0.45), wire(f.x - 13.5, 0.30))); return vec4(k, c.a); }
  if (m == 11) { float n = fbm(w * 0.03 + T * 0.06) * 5.0; return vec4(mix(mix(vec3(0.55, 0.03, 0.03), vec3(1.0, 0.45, 0.05), fract(n)), gw, smoothstep(0.08, 0.02, abs(fract(n) - 0.5) - 0.42)), c.a); }
  if (m == 18) { if (L < 0.30) return vec4(goldc(0.35 + 0.5 * noise(w * 0.06)), c.a); vec3 k = mix(vec3(0.22, 0.055, 0.20), vec3(0.32, 0.09, 0.25), a.x) * (0.75 + 0.5 * sheen); vec2 u = turn(w, 0.785) / 15.0, f = (fract(u) - 0.5) * 15.0; k = mix(k, gw * 0.85, wire(length(f) - 2.3, 0.40)); return vec4(k, c.a); }
  if (isGround(m) || bigRock(m, h)) {  // scrolls, the little clouds that fill every empty space on an old vase
    const float Q = 62.0; vec2 u = w; u.x += Q * 0.5 * mod(floor(u.y / Q), 2.0); vec2 id = floor(u / Q), f = u - (id + 0.5) * Q - (vec2(hash(id + 3.0), hash(id + 9.0)) - 0.5) * 16.0; float r = length(f), sg = hash(id + 21.0) < 0.5 ? 1.0 : -1.0, an = atan(f.y, f.x * sg) + hash(id) * TAU, R = 14.0 + 8.0 * hash(id + 33.0);
    vec3 k = m == 10 ? mix(vec3(0.012, 0.150, 0.245), vec3(0.018, 0.300, 0.290), a.x) : sat(mix(fC0.rgb, fC1.rgb, a.x), 1.6) * 0.62; float pitch = 7.5, arm = (fract(r / pitch - an / TAU) - 0.5) * pitch;
    if (r < R) k *= 1.25; k *= sheen * 1.15; float g = max(wire(arm, 0.42) * step(r, R) * step(2.0, r), wire(r - R, 0.42)); k = mix(k, gw * 0.62, g * 0.85); return vec4(k, c.a);
  }
  if (m == 19) { vec2 u = turn(w, 0.785) / 24.0, f = abs(fract(u) - 0.5) * 24.0; vec3 k = mix(vec3(0.085, 0.018, 0.050), vec3(0.130, 0.024, 0.055), a.x) * sheen * 1.4; return vec4(mix(k, gw * 0.42, max(wire(12.0 - f.x, 0.35), wire(12.0 - f.y, 0.35))), 1.0); }
  if (m == 14) { c.rgb = vec3(0.84, 0.78, 0.62) * (0.88 + 0.14 * sheen); c.rgb += 0.04 * smoothstep(0.0, -1.0, q.y); if (abs(v - 4.0) < 0.6) c.rgb = goldc(0.6); if (v < 1.4) c.rgb = goldc(0.25); return c; }
  if (m == 20) { float W = fPar.y, x = v / W * 2.0 - 1.0; vec3 k = goldc(0.62 - 0.55 * x * x + 0.25 * noise(w * 0.07)); float u = rim(p, h); if (abs(x) < 0.42) k = mix(vec3(0.02, 0.24, 0.34), goldc(0.8), wire(abs(fract(u / 14.0) - 0.5) * 14.0 - 5.0, 0.6)); return vec4(k, 1.0); }
  if (m == 24 || m == 25) { vec3 b = sat(fC0.rgb, 1.4); float r = length(q + vec2(0.0, 0.25)); vec3 k = b * (1.65 - 0.75 * r) + 0.012; float o = m == 24 ? 3.2 : 2.6; if (m == 25) { vec4 f = fan(p, 13.0); k = mix(k, k * 0.55 + goldc(0.7) * 0.10, wire(f.x - 12.6, 0.35)); } k += vec3(0.10) * smoothstep(0.1, 0.0, abs(q.y + 0.62) - 0.12) * step(o + 2.0, v) * (m == 24 ? 1.0 : 0.3); if (v < o) k = goldc(0.95 - 0.8 * abs(v / o * 2.0 - 0.8)) * mix(0.55, 1.0, clamp(lum(fC1.rgb) * 2.5, 0.0, 1.0)); return vec4(k, fC0.a); }
  vec3 f = jewel(m, c.rgb), n2 = N; float body = clamp(N.z, 0.0, 1.0); f *= mix(1.18, 0.62, smoothstep(0.35, 1.0, body)) * (0.62 + 0.55 * dif) * 1.12;  // glass pools darker in the middle
  if (m == 22) f = vec3(0.92, 0.86, 0.70) * (0.55 + 0.55 * dif); if (m == 5) f = mix(f, vec3(0.80, 0.86, 0.95) * pow(dif, 2.0), 0.4);
  if (isBall(m) && s > 9.0) { f += vec3(1.0) * smoothstep(0.90, 0.94, dif) * smoothstep(1.0, 0.965, dif) * 0.18; f += vec3(1.0) * smoothstep(0.962, 0.974, dif) * 0.85; f += f * smoothstep(0.55, 0.95, dot(normalize(N.xy + 1e-4), vec2(0.6, 0.8)) * (1.0 - body)) * 0.9; } else f += vec3(1.0, 0.96, 0.88) * pow(dif, 26.0) * 0.55;
  return vec4(f, c.a);
}

// ---------------------------------------------------------------- 8: a black velvet poster under an ultraviolet lamp
vec3 fluo(vec3 c) { float hu = hued(c), L = lum(c); c = sat(c, 2.1); float mx = max(max(c.r, c.g), max(c.b, 0.03)); c = clamp(c / mx, 0.0, 1.0); return mix(mix(vec3(0.05, 0.03, 0.12), vec3(0.72, 0.80, 1.0), smoothstep(0.15, 0.8, L)), c, hu); }
float contour(vec2 w, float sc, float n, float th) { vec3 f = fd(w * sc); float x = f.x * n, gr = max(length(f.yz) * sc * n * 0.8, 0.012); return clamp((th - (0.5 - abs(fract(x) - 0.5)) / gr) / pc.misc.x + 0.5, 0.0, 1.0); }  // even lines, however steep the hill
vec4 velvet(int m, int t, float d, vec2 p, vec2 h, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb), nap = 0.65 + 0.7 * nd(w * vec2(1.3, 0.55)).x;
  if (m == 0) { if (t != 8 && fFx.y <= 0.0 && L > 0.12) c.rgb = mix(c.rgb, fluo(c.rgb), 0.75); return c; }
  if (m == 6) { float r = length(q); return vec4(fluo(fC0.rgb) * nap, fC0.a * pow(clamp(1.0 - r, 0.0, 1.0), 2.0) * 0.42); }
  if (m == 23) return vec4(0.0, 0.0, 0.012, fC0.a * 0.95 * vign(q));
  if (m == 21) { float r = length(q) + (fbm(p * 0.075 + T * 0.2) - 0.5) * 0.8; return vec4(fluo(fC0.rgb) * nap * 0.7, fC0.a * smoothstep(0.95, 0.4, r) * 0.8); }
  if (m == 9) { float k = contour(w + vec2(T * 5.0, 0.0), 0.020, 9.0, 0.8); return vec4(mix(vec3(0.01, 0.03, 0.12) * nap, vec3(0.05, 0.75, 1.0), k * 0.9), c.a); }
  if (m == 11) { float k = contour(w + T * 3.0, 0.020, 8.0, 1.5); return vec4(mix(vec3(0.20, 0.0, 0.02), vec3(1.0, 0.42, 0.02), k), c.a); }
  if (m == 18) { if (L < 0.30) return vec4(0.95, 0.16, 0.72, c.a); float k = contour(w + 300.0, 0.012, 9.0, 0.55); return vec4(mix(vec3(0.075, 0.018, 0.130) * nap, vec3(0.52, 0.10, 0.62), k * 0.55), c.a); }
  if (isGround(m) || bigRock(m, h)) { vec3 l = m == 10 ? mix(vec3(0.03, 0.42, 0.30), vec3(0.20, 0.10, 0.62), smoothstep(0.35, 0.65, fbm(w * 0.006 + 9.0))) : fluo(c.rgb) * 0.55; float k = contour(w, 0.0085, 11.0, 0.65); vec3 f = l * 0.085 * nap + vec3(0.008, 0.006, 0.020); return vec4(mix(f * 1.3, min(l * 1.25, 1.0), k * 0.90), c.a); }
  if (m == 19) { float k = contour(w + 900.0, 0.010, 10.0, 0.5); return vec4(mix(vec3(0.022, 0.012, 0.050) * nap, vec3(0.24, 0.07, 0.46), k * 0.5), 1.0); }
  if (m == 14) { float r = length(q * vec2(0.85, 0.8)); vec3 f = mix(vec3(0.84, 0.84, 0.40), vec3(0.92, 0.50, 0.42), smoothstep(0.3, 1.3, r)) * (0.93 + 0.07 * nap); if (v < 1.5) f = vec3(0.03, 0.0, 0.06); return vec4(f, c.a); }
  if (m == 20) { float W = fPar.y, x = v / W; return vec4(mix(vec3(0.02, 0.0, 0.05), vec3(0.10, 0.95, 0.85), smoothstep(0.30, 0.20, abs(x - 0.5))), 1.0); }
  if (m == 24 || m == 25) { vec3 b = lum(fC0.rgb) < 0.10 && hued(fC0.rgb) < 0.6 ? vec3(0.30, 0.22, 0.42) : fluo(fC0.rgb); float r = length(q * (m == 24 ? vec2(0.75, 0.9) : vec2(1.0)) + vec2(0.0, 0.1)); vec3 k = b * mix(m == 24 ? 0.50 : 0.42, 0.07, smoothstep(0.0, 1.15, r)) * nap; float o = m == 24 ? 1.6 : 1.3; k = mix(k, b * mix(0.45, 1.0, lum(fC0.rgb) > 0.10 ? 1.0 : 0.0), wire(v - o, 0.75)); return vec4(k, fC0.a); }
  // paint sprayed on black: full color in the light, nothing in the shadow, and a hard bright line around it
  vec3 b = m == 22 ? vec3(0.86, 0.98, 0.80) : m == 5 ? vec3(0.45, 0.62, 1.0) * mix(0.5, 1.1, L) : fluo(c.rgb); bool ball = isBall(m); float k = smoothstep(0.10, 0.92, dif);
  vec3 f = mix(b * b * 0.10, b, k * (ball ? 1.0 : 0.80)) * mix(1.0, nap, 0.25); if (!ball && L < 0.22) f *= 0.45; if (ball && s > 9.0 || s > 14.0) { vec3 e = hued(c.rgb) < 0.5 && L < 0.4 ? vec3(0.50, 0.32, 1.0) : mix(b, vec3(1.0), 0.25); f = mix(f, e, wire(v - 0.9, 0.55) * 0.85); }
  if (ball) f = mix(f, vec3(1.0), smoothstep(0.955, 0.98, dif) * 0.95); return vec4(f, c.a);
}

// ---------------------------------------------------------------- 9: everything is a cut gemstone, lying in a split geode
vec4 gems(int m, int t, float d, vec2 p, vec2 h, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb), a1 = pc.misc.x;
  if (m == 0) { if (t != 8 && fFx.y <= 0.0 && L > 0.12) c.rgb = sat(c.rgb, 1.35) * 1.1; return c; }
  if (m == 6) { c = fC0; c.rgb = sat(c.rgb, 1.3); c.a *= pow(clamp(1.0 - length(q), 0.0, 1.0), 1.8) * 0.45; return c; }
  if (m == 23) return vec4(0.010, 0.006, 0.026, fC0.a * 0.95 * vign(q));
  if (m == 21) { float r = length(q); vec3 k = cells(p * 0.11 + fFx.z * 9.0); return vec4(sat(fC0.rgb, 1.3) * (0.5 + 0.9 * k.y), fC0.a * smoothstep(1.0, 0.45, r) * 0.75); }
  if (m == 18) {  // polished agate, a quiet stone so the bright ones stand out
    if (L < 0.30) return vec4(goldc(0.22 + 0.35 * noise(w * 0.07)), c.a); vec3 n = fd(w * 0.011 + 4.0); float b = n.x * 13.0, k = 0.5 + 0.5 * sin(b * TAU * 0.5), fine = 0.5 + 0.5 * sin(b * TAU * 2.5); vec3 f = mix(vec3(0.255, 0.285, 0.360), vec3(0.500, 0.520, 0.580), k * k); f = mix(f, vec3(0.42, 0.31, 0.36), smoothstep(0.62, 0.75, n.x)); f *= 0.90 + 0.14 * fine; f += 0.10 * smoothstep(0.62, 0.9, noise(w * vec2(0.012, 0.03) + 8.0)); return vec4(f, c.a); }
  if (m == 9 || m == 11 || m == 19 || isGround(m) || bigRock(m, h)) {  // raw crystal points, every one tilted its own way
    float sc = m == 9 ? 30.0 : m == 19 ? 40.0 : 36.0; vec2 u = w / sc, id = floor(u); vec3 k = cells(u); vec2 dir = vec2(cos(k.y * TAU), sin(k.y * TAU)); if (m == 9 || m == 11) dir = turn(dir, T * 0.35 * (k.z - 0.5)); float li = 0.5 + 0.5 * dot(dir, vec2(-0.66, -0.75)), inside = dot(u - id - 0.5, dir);
    vec3 b = m == 9 ? mix(vec3(0.01, 0.10, 0.42), vec3(0.10, 0.62, 0.95), li * li) : m == 11 ? mix(vec3(0.45, 0.02, 0.02), vec3(1.0, 0.50, 0.08), li) : m == 19 ? mix(vec3(0.030, 0.028, 0.055), vec3(0.090, 0.075, 0.140), li) : m == 10 ? mix(mix(vec3(0.095, 0.040, 0.190), vec3(0.265, 0.115, 0.430), li * li), mix(vec3(0.020, 0.110, 0.150), vec3(0.060, 0.330, 0.330), li * li), smoothstep(0.44, 0.58, fbm(w * 0.007 + 2.0))) : sat(mix(fC1.rgb, fC0.rgb, li), 1.7) * (0.35 + 0.65 * li);
    b *= 0.82 + 0.45 * inside + 0.20 * noise(w * 0.3); float e = k.x * sc; b += b * smoothstep(1.6, 0.2, e) * 0.9; b *= 0.60 + 0.40 * smoothstep(0.0, 0.8, abs(e - 2.2)); b += vec3(0.75, 0.70, 1.0) * smoothstep(0.965, 0.995, k.z) * smoothstep(0.35, 1.0, sin(T * 1.2 + k.y * 40.0)) * 0.35; return vec4(b, c.a);
  }
  if (m == 14) { float n = fbm(w * vec2(0.010, 0.026) + 3.0), vein = smoothstep(0.035, 0.0, abs(n - 0.52)); c.rgb = mix(vec3(0.80, 0.76, 0.69), vec3(0.62, 0.54, 0.54), vein * 0.8) * (0.96 + 0.07 * n); if (v < 1.4) c.rgb = goldc(0.35); return c; }  // marble
  if (m == 20) { float W = fPar.y, u = rim(p, h), i = floor(u / 20.0), f = abs(fract(u / 20.0) - 0.5) * 20.0, x = abs(v - W * 0.5); vec3 k = goldc(0.75 - 0.6 * x / W * 2.0); float g = max(f, x * 1.3) - W * 0.34; if (g < 0.0) { float hh = hash(vec2(i, 5.0)); k = (hh < 0.33 ? vec3(0.85, 0.05, 0.14) : hh < 0.66 ? vec3(0.06, 0.65, 0.34) : vec3(0.14, 0.30, 0.95)) * (g < -W * 0.17 ? 1.15 : 0.65); } return vec4(k, 1.0); }
  if (m == 24 || m == 25) {  // an emerald cut: a flat table with sloping steps around it
    vec3 b = sat(fC0.rgb, 1.45); float st = m == 24 ? 4.0 : 5.0, r = min(floor(v / st), 2.0); bool side = abs(p.x) - h.x > abs(p.y) - h.y; float li = side ? (p.x < 0.0 ? 1.20 : 0.62) : (p.y < 0.0 ? 1.55 : 0.45); vec3 k = b * mix(li, 1.15, r * 0.5) * (r > 1.5 ? 0.92 + 0.35 * step(0.0, sin((w.x + w.y * 0.8) * 0.045)) : 1.0) + 0.012; k += b * smoothstep(1.0, 0.0, abs(fract(v / st) - 0.5) * -st + st * 0.5) * step(v, st * 2.4) * 0.5; if (v < 1.8) k = goldc(0.5) * mix(0.5, 1.0, clamp(lum(fC1.rgb) * 2.5, 0.0, 1.0)); return vec4(k, fC0.a); }
  vec3 f = jewel(m, c.rgb); if (m == 22) f = vec3(0.93, 0.90, 0.86);
  if (t == 8 || s < 5.0) { f *= 0.40 + 0.75 * dif + 0.5 * pow(dif, 12.0); return vec4(f, c.a); }
  float K = s > 24.0 ? 12.0 : 8.0, r = clamp(1.0 - v / s, 0.0, 1.0), tab = 0.46, an = atan(q.y, q.x) / TAU * K, ring; vec2 fdir; float up;  // a brilliant cut: table, star, crown
  float zig = abs(fract(an) - 0.5) * 2.0, cut = mix(0.60, 0.86, zig), ai, ed;
  if (r < tab) { up = 1.0; fdir = vec2(0.0); ai = 0.0; ed = (tab - r) * s; } else if (r < cut) { ai = floor(an); up = 0.72; ai += 0.5; ed = min(r - tab, cut - r) * s; } else { ai = floor(an + 0.5); up = 0.45; ed = (r - cut) * s; ai += 0.0; }
  if (r >= tab) { float x = ai / K * TAU; fdir = vec2(cos(x), sin(x)); } vec3 n = normalize(vec3(fdir * (1.0 - up * 0.45), up)); float li = max(dot(n, LAMP), 0.0), back = max(dot(-fdir, LAMP.xy), 0.0);
  float fl = hash(vec2(ai + (r < tab ? 77.0 : 0.0), floor(up * 10.0) + floor(fFx.z * 40.0))); f *= 0.28 + 0.95 * li * li + 0.55 * back * (1.0 - up) + 0.24 * fl; if (r < tab) f *= 0.80 + 0.55 * step(0.0, q.x * 0.8 + q.y + 0.18);  // the light comes in one side and leaves by the other
  f += (f * 0.8 + 0.05) * smoothstep(0.9, 0.2, ed) * (isBall(m) ? 0.8 : 0.35); if (isBall(m) || m == 5) f += vec3(1.0) * smoothstep(0.90, 1.0, li) * (r < tab ? 0.0 : 0.30) + vec3(1.0) * smoothstep(0.970, 0.985, dif) * 0.85; return vec4(f, c.a);
}

// ---------------------------------------------------------------- 10: sheets of cut paper with a lamp behind them
vec3 dye(int m, vec3 c) { return sat(c, m == 5 ? 0.65 : isBall(m) ? 0.98 : 0.86) * (isBall(m) ? 1.06 : 1.12); }  // old dyed paper: nothing brighter than the lamp
vec4 paper(int m, int t, float d, vec2 p, vec2 h, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb), gr = 0.93 + 0.10 * nd(turn(w, 0.5) * vec2(0.9, 0.22)).x; vec2 lc = (w - vec2(500.0, 350.0)) / vec2(560.0, 420.0); float lamp = 0.55 + 0.65 * exp(-dot(lc, lc) * 1.1);
  if (m == 0) { if (t != 8 && fFx.y <= 0.0 && L > 0.12) c.rgb = sat(c.rgb, 0.92) * 1.02 * gr; return c; }
  if (m == 6) { c = fC0; c.a *= pow(clamp(1.0 - length(q), 0.0, 1.0), 1.7) * 0.42; return c; }
  if (m == 23) return vec4(0.012, 0.012, 0.045, fC0.a * 0.85 * vign(q));
  if (m == 21) { float r = length(q) + (fbm(p * 0.05 + T * 0.12) - 0.5) * 0.7, k = floor(r * 5.0) / 5.0; return vec4((sat(fC0.rgb, 1.2) * 1.3 + 0.10) * (1.1 - 0.5 * k) * gr, fC0.a * step(r, 0.80) * 0.75); }
  if (t == 8 && m == 5) return vec4(mix(vec3(1.0, 0.90, 0.56), vec3(0.88, 0.58, 0.32), clamp(q.y * 0.5 + 0.5, 0.0, 1.0)) * 0.94 * gr, c.a);  // titles are cut right through to the lamp
  bool field = t == 0 && h.x > 120.0 && h.y > 80.0;  // a whole map's ground, or its small picture
  if (m == 17) { float l = floor(noise(w * 0.013 + 4.0) * 5.0) / 4.0; return vec4(mix(vec3(0.60, 0.47, 0.47), vec3(0.90, 0.76, 0.66), l) * gr * lamp, c.a); }  // cut stone: the same light, through grayer paper
  if (m == 18 && !field) { if (L < 0.30) return vec4(0.030, 0.050, 0.105, c.a); return vec4(mix(vec3(0.74, 0.58, 0.42), vec3(0.88, 0.75, 0.56), fbm(w * 0.012)) * gr * lamp * 1.02, c.a); }  // the road is the hole where the lamp shines through
  if (m == 9 || m == 11 || m == 19 || isGround(m) || bigRock(m, h)) {  // a stack of sheets, each with a smaller hole than the one above
    float sc = m == 9 ? 0.020 : m == 19 ? 0.007 : 0.0062, n = m == 19 ? 7.0 : m == 9 ? 7.0 : 10.0; vec2 mv = m == 9 || m == 11 ? vec2(T * 4.0, sin(T * 0.6) * 5.0) : vec2(0.0); float hh = noise((w + mv) * sc + 3.0) * 0.72 + noise((w + mv) * sc * 2.3 + 8.0) * 0.28, h2 = noise((w + mv - vec2(5.0, 7.0)) * sc + 3.0) * 0.72 + noise((w + mv - vec2(5.0, 7.0)) * sc * 2.3 + 8.0) * 0.28;
    float l = floor(hh * n), k = clamp((l - n * 0.2) / (n * 0.6), 0.0, 1.0), sh = clamp((h2 * n - (l + 1.0)) * 2.2, 0.0, 1.0), lip = smoothstep(0.10, 0.0, fract(hh * n)); vec3 b;  /* deeper sheets are nearer the lamp */
    if (m == 9 && c.r > c.b * 1.25) b = mix(vec3(0.17, 0.20, 0.03), vec3(0.80, 0.82, 0.24), 1.0 - k); else if (m == 9) b = mix(vec3(0.03, 0.16, 0.42), vec3(0.22, 0.74, 0.90), 1.0 - k); else if (m == 11) b = mix(vec3(0.42, 0.02, 0.04), vec3(1.0, 0.62, 0.18), 1.0 - k); else if (m == 19) b = mix(vec3(0.045, 0.035, 0.110), vec3(0.190, 0.080, 0.210), 1.0 - k); else if (m == 10) { b = mix(vec3(0.045, 0.135, 0.245), vec3(0.030, 0.270, 0.310), smoothstep(1.0, 0.45, k)); b = mix(b, vec3(0.180, 0.480, 0.370), smoothstep(0.45, 0.0, k)); } else if (m == 18) b = mix(vec3(0.115, 0.055, 0.110), vec3(0.470, 0.250, 0.200), 1.0 - k); else b = sat(mix(fC1.rgb, fC0.rgb, 1.0 - k), 1.5) * mix(0.35, 1.0, 1.0 - k);
    b = sat(b, 0.72); b *= gr * (m == 19 ? 1.0 : lamp); b *= 1.0 - 0.45 * sh; b += b * lip * 0.30; return vec4(b, c.a);
  }
  if (m == 14) { c.rgb = vec3(1.0, 0.89, 0.68) * (1.03 - 0.16 * dot(q * 0.8, q * 0.8)) * gr; c.rgb *= 0.62 + 0.38 * smoothstep(0.0, 7.0, min(v, p.y + h.y + 1.0)); return c; }
  if (m == 20) { float W = fPar.y, u = rim(p, h), saw = abs(fract(u / 12.0) - 0.5) * 2.0; vec3 k = v / W > 0.35 + 0.38 * saw ? vec3(0.72, 0.56, 0.36) : vec3(0.22, 0.09, 0.12); return vec4(k * gr, 1.0); }
  if (m == 24 || m == 25) { vec3 b = sat(fC0.rgb, 0.78) * 0.82; float r = m == 24 ? 4.5 : 6.0, l = min(floor(v / r), 2.0), f = fract(v / r); vec3 k = (b * (0.72 + 0.42 * l) + 0.02 * l + 0.010) * gr; if (l < 2.0 || v < r * 2.6) k *= 0.72 + 0.28 * smoothstep(0.0, 0.55, f + (v < r ? 1.0 : 0.0)); if (m == 25) k *= 1.20 - 0.45 * length(q); return vec4(k, fC0.a); }
  if (m == 28) {  // a hole cut through the sheet: the cut edge shows along the top left, then the lamp, hottest low down
    float e = clamp(s * 0.30, 0.8, 2.6); vec2 lo = vec2(fRot.x + fRot.y, fRot.x - fRot.y) * e; float in_ = shape(t, p - lo, h, fPar); vec3 k = sat(mix(c.rgb, fC1.rgb, clamp(length(q) * 0.75, 0.0, 1.0)), 1.25);
    return vec4(mix(k * (1.05 + 0.10 * sin(T * 5.0 + fFx.z * 40.0)), c.rgb * 0.14 + vec3(0.05, 0.015, 0.03), smoothstep(-0.5, 0.5, in_)), c.a);
  }
  if (m == 26 || m == 27) {  // one crease down the middle, or many: a side that faces the light and a side that doesn't
    float an = atan(p.y, p.x) / TAU, side, cr; bool ringy = t == 1 || t == 4;
    if (m == 26 && t == 4) { float u = (atan(p.x, -p.y) / TAU) * fPar.x * 2.0; side = mod(floor(u), 2.0); cr = min(fract(u), 1.0 - fract(u)) * length(p) * TAU / (fPar.x * 2.0); }
    else if (m == 26) { side = step(0.0, p.x); cr = abs(p.x); }
    else if (ringy) { float n = max(10.0, floor(s * 1.1)), u = an * n * 2.0; side = mod(floor(u + 0.001), 2.0); cr = min(fract(u), 1.0 - fract(u)) * length(p) * TAU / (n * 2.0); }
    else { float w2 = clamp(h.x * 0.24, 2.2, 7.0), u = p.x / w2 + 0.5; side = mod(floor(u), 2.0); cr = min(fract(u), 1.0 - fract(u)) * w2; }
    vec3 f = dye(2, c.rgb); f *= mix(1.04, 0.62, side) * (m == 27 && ringy ? mix(0.80, 1.05, clamp(length(q), 0.0, 1.0)) : 1.0); f += f * smoothstep(1.1, 0.3, cr) * 0.35 + f * smoothstep(1.4, 0.4, v) * 0.30; return vec4(f * gr, c.a);
  }
  // three sheets, the top ones smaller and shifted toward the light. Only the edges cast shadows, faces stay flat
  vec3 f = dye(m, c.rgb); if (m == 22) f = vec3(0.86, 0.79, 0.66); if (t == 8 || s < 4.0) return vec4(f * (0.78 + 0.25 * dif) * gr, c.a);
  if (t == 6) { vec2 e = q * vec2(1.0 + 0.30 * q.y, 1.0) * 0.92; dif = clamp(dot(normalize(vec3(-0.42, -0.52, 0.74)), vec3(e, sqrt(max(1.0 - dot(e, e), 0.0)))), 0.0, 1.0); }  // a balloon's sheets are round: the shape's own ridge left a notch like a nose in them
  float a = dif, l = smoothstep(0.0, 0.03, a - 0.52) + smoothstep(0.0, 0.03, a - 0.80), sh = smoothstep(0.14, 0.0, 0.52 - a) * step(a, 0.52) + smoothstep(0.10, 0.0, 0.80 - a) * step(0.52, a) * step(a, 0.80); f *= 0.56 + 0.25 * l; f *= 1.0 - 0.30 * sh; f += f * l * l * 0.03;
  if (isBall(m)) { float in_ = smoothstep(0.10, 0.95, v / s); f = f * (0.92 + 0.42 * in_) + vec3(0.050, 0.026, 0.0) * in_; } else if (m == 5) f = mix(f, vec3(1.0, 0.98, 0.92), smoothstep(0.962, 0.972, a) * 0.6);  // paper doesn't shine: the lamp is inside, so it is brightest in the middle
  f += f * smoothstep(1.4, 0.4, v) * 0.35; return vec4(f * gr, c.a);
}
