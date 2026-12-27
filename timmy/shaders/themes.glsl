// Five other ways to draw the same game. Every theme answers the same question as material() in prim.frag: what does this
// stuff look like here? Included by prim.frag; TH is fixed when the pipeline is made, so the look in use costs nothing extra.
const int WOODCUT = 1, GLASS = 2, NIGHT = 3, FELT = 4, COMIC = 5;

float lum(vec3 c) { return dot(c, vec3(0.3, 0.59, 0.11)); }
vec3 sat(vec3 c, float k) { return max(mix(vec3(lum(c)), c, k), 0.0); }
float hued(vec3 c) { return smoothstep(0.05, 0.20, max(max(c.r, c.g), c.b) - min(min(c.r, c.g), c.b)); }  // 0 for grays: a black balloon has to stay black
vec2 turn(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(p.x * c - p.y * s, p.x * s + p.y * c); }
// lines whose width follows the tone. 1 = bare paper, 0 = ink
float engrave(float v, float per, float tone) {
  float x = abs(fract(v / per) - 0.5) * 2.0, a = 2.0 * pc.misc.x / per, k = mix(-a, 1.0 + a, clamp(tone, 0.0, 1.0)); return 1.0 - smoothstep(k - a, k + a, x);
}
float dots(vec2 w, float per, float v) {  // halftone: how much of this pixel the dots cover
  vec2 f = (fract(turn(w, 0.38) / per) - 0.5) * per; float r = sqrt(clamp(v, 0.0, 1.0)) * per * 0.72; return clamp(0.5 - (length(f) - r) / pc.misc.x, 0.0, 1.0) * step(0.004, v);
}
vec3 cells(vec2 p) {  // broken into panes: distance to the nearest crack, and two numbers that belong to the pane
  vec2 n = floor(p), f = p - n, mr = vec2(0), mg = vec2(0); float md = 8.0;
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec2 c = vec2(i, j), r = c + 0.15 + 0.7 * vec2(hash(n + c), hash(n + c + 57.0)) - f; float l = dot(r, r); if (l < md) { md = l; mr = r; mg = c; } }
  md = 8.0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { vec2 c = mg + vec2(i, j), r = c + 0.15 + 0.7 * vec2(hash(n + c), hash(n + c + 57.0)) - f; if (dot(mr - r, mr - r) > 1e-5) md = min(md, dot(0.5 * (mr + r), normalize(r - mr))); }
  return vec3(md, hash(n + mg + 11.0), hash(n + mg + 23.0));
}
float along(int t, vec2 p, vec2 h) {  // how far around the edge we are, for stitches
  if (t == 1 || t == 4 || t == 6) return atan(p.y / h.y, p.x / h.x) * (h.x + h.y) * 0.5;
  return abs(p.x) - h.x > abs(p.y) - h.y ? p.y : p.x;
}
bool isGround(int m) { return m == 10 || m == 13 || m == 16 || m == 17 || m == 18; }
vec2 tufts(vec2 w, float cell, float keep) {  // little strokes of grass: x ink, y which tuft
  vec2 id = floor(w / cell), f = w - (id + 0.5) * cell - (vec2(hash(id + 5.0), hash(id + 9.0)) - 0.5) * cell * 0.5; if (hash(id) > keep) return vec2(0.0); float k = 0.0;
  for (int i = -1; i <= 1; i++) { vec2 a = vec2(float(i) * 1.6, 3.0), b = vec2(float(i) * 4.0, -3.5 + abs(float(i)) * 1.8), e = b - a, r = f - a; float l = clamp(dot(r, e) / dot(e, e), 0.0, 1.0); k = max(k, clamp(0.5 - (length(r - e * l) - 0.95 * (1.0 - l * 0.7)) / pc.misc.x, 0.0, 1.0)); }
  return vec2(k, hash(id + 31.0));
}

// ---------------------------------------------------------------- 1: a woodcut out of an old book, colored by hand
const vec3 INKC = vec3(0.095, 0.070, 0.060), PAP = vec3(0.92, 0.85, 0.70);
vec3 wash(vec3 c, float k) { float mx = max(max(c.r, c.g), max(c.b, 0.001)); return mix(PAP, PAP * mix(vec3(1.0), c / mx, 0.92) * mix(0.55, 1.0, mx), k); }
vec4 woodcut(int m, int t, float d, vec2 p, vec2 h, vec2 g, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, wob = noise(w * 0.09) * 2.2, v = -d, L = lum(c.rgb);
  if (m == 0) {
    if (fFx.y > 0.0 && L < 0.2) return vec4(INKC, c.a > 0.01 ? (1.0 - engrave(w.x + w.y + wob, 4.4, 0.52)) * min(1.0, c.a * 3.0) : 0.0);
    if (L > 0.70 && w.x < 1001.0 && (t == 3 || (t == 4 && c.a < 0.98))) return vec4(INKC, c.a);  // white rings and sparks would vanish on paper
    float mx = max(max(c.r, c.g), c.b); c.rgb = mx < 0.23 ? INKC : wash(c.rgb, 1.0) * mix(0.62, 1.0, smoothstep(0.2, 0.6, mx)); return c;
  }
  if (m == 6) { float r = length(q), a = atan(q.y, q.x), ray = abs(fract(a * 5.73) - 0.5) * 2.0; c.rgb = wash(fC0.rgb, 0.45); c.a = fC0.a * smoothstep(0.02, -0.02, r - 0.50 - 0.30 * ray * ray) * 0.92; return c; }
  if (m == 23) { vec2 k = q * q; float a = fC0.a * smoothstep(0.55, 2.0, dot(k, k) + k.x * k.y * 1.4); return vec4(INKC, 1.0 - engrave(w.x - w.y + wob, 5.0, 1.0 - a * 0.95)); }
  if (m == 21) { float r = length(q), a = smoothstep(0.9, 0.8, r + (fbm(p * 0.075 + T * 0.2) - 0.5) * 0.9); return vec4(PAP * mix(0.75, 1.0, engrave(p.y + wob, 4.0, 0.7)), fC0.a * a); }
  if (m == 9) { float n = fbm(w * 0.02 + vec2(T * 0.10, 0.0)); float l = engrave(w.y + sin(w.x * 0.055 + T * 0.9) * 2.6 + wob * 1.6, 7.0, 0.16 + 0.42 * smoothstep(0.40, 0.75, n)); return vec4(mix(vec3(0.085, 0.13, 0.17), PAP * vec3(0.80, 0.93, 0.95), l), c.a); }
  if (m == 11) { float n = fbm(w * 0.03 + T * 0.08); return vec4(mix(INKC, vec3(0.80, 0.26, 0.12), engrave(w.y + wob * 3.0, 6.0, smoothstep(0.3, 0.7, n))), c.a); }
  if (isGround(m) || (m == 15 && h.x > 300.0)) {
    if (m == 18) { if (L < 0.30) return vec4(INKC, c.a); vec2 id = floor(w / 13.0), f = w - (id + 0.5) * 13.0 - (vec2(hash(id + 7.0), hash(id + 19.0)) - 0.5) * 8.0; float r = 0.8 + 1.5 * hash(id + 2.0), l = length(f * vec2(0.8, 1.2));
      c.rgb = PAP * 1.04; if (hash(id) > 0.55) c.rgb = mix(c.rgb, INKC, clamp(0.5 - (abs(l - r) - 0.45) / pc.misc.x, 0.0, 1.0)); c.rgb = mix(INKC, c.rgb, engrave(w.y * 0.7 + w.x * 0.2 + wob * 2.0, 6.0, 0.93 - 0.30 * smoothstep(0.55, 0.75, fbm(w * 0.02 + 9.0)))); return c; }
    float n = fbm(w * 0.013 + 3.0); vec3 block = m == 10 ? vec3(0.740, 0.690, 0.525) : mix(vec3(0.78, 0.70, 0.54), sat(c.rgb, 0.5) + 0.25, 0.3); c.rgb = block;
    c.rgb = mix(INKC, c.rgb, engrave(w.y + wob * 3.0 + sin(w.x * 0.02) * 6.0, 6.5, 1.0 - 0.42 * smoothstep(0.50, 0.72, n)));
    c.rgb = mix(c.rgb, INKC, tufts(w, 27.0, 0.42).x); return c;
  }
  if (m == 19) { float n = fbm(w * 0.03); return vec4(mix(INKC, PAP * 0.62, engrave(w.y * 0.35 + w.x + wob * 3.0, 9.0, 0.20 * smoothstep(0.35, 0.7, n))), 1.0); }
  if (m == 14) { c.rgb = wash(c.rgb, 0.55) * (0.95 + 0.07 * fbm(w * 0.05)); if (v < 1.4) c.rgb = INKC; return c; }
  if (m == 20) { float W = fPar.y, e = v / W, u = abs(p.x) - h.x > abs(p.y) - h.y ? p.y : p.x; float tooth = abs(fract(u / 7.0) - 0.5) * 2.0; bool lt = (e > 0.12 && e < 0.24) || (e > 0.34 && e < 0.34 + 0.40 * tooth); return vec4(lt ? PAP : INKC, 1.0); }
  if (m == 24) { vec3 f = wash(fC0.rgb, 1.0) * mix(0.45, 0.75, lum(fC0.rgb) * 2.0); f = mix(INKC, f, engrave(w.y + wob, 4.2, 0.62 + 0.45 * -q.y)); if (v < 1.3) f = INKC; else if (v < 2.5) f = wash(fC1.rgb, 0.5) * 0.92; else if (v < 3.7) f = INKC; return vec4(f, fC0.a); }
  if (m == 25) { vec2 k = q * vec2(0.95, 1.0) + vec2(0.0, 0.22); float r = length(k), a = atan(k.y, k.x), on = smoothstep(0.02, 0.14, lum(fC0.rgb)); float ray = abs(fract(a * 3.82) - 0.5) * 2.0;
    vec3 f = mix(INKC, wash(fC0.rgb * 2.0, 0.75) * 0.95, smoothstep(0.04, -0.04, r - 0.52 - 0.40 * ray) * mix(0.35, 1.0, on)); if (v < 1.2 || (v > 2.4 && v < 3.4)) f = INKC; else if (v < 2.4) f = PAP * 0.8; return vec4(f, fC0.a); }
  // everything solid: lines that bend with the form, wider where the lamp does not reach
  float k = m == 1 || m == 7 ? 1.0 : m == 5 ? 0.35 : m == 22 ? 0.10 : m == 12 ? 0.75 : 0.72; float bend = m == 3 ? p.y : p.y + q.x * q.x * h.y * 0.35 * (m == 1 || m == 7 ? 1.0 : 0.6);
  float tone = dif * 1.30 + 0.12 - (1.0 - clamp(L * 1.7, 0.0, 1.0)) * 0.30; if (m == 1 || m == 7) tone = dif * 1.35 + 0.22;
  vec3 f = wash(sat(c.rgb, 1.35), k); if (m == 1 || m == 7 || m == 5) f *= mix(0.16 + 0.84 * smoothstep(0.12, 0.72, L), 1.0, hued(c.rgb)); if (m == 5) f *= vec3(0.70, 0.79, 0.90);
  f = mix(INKC, f, engrave(bend + wob * 0.5, m == 1 || m == 7 ? 4.0 : 3.3, tone)); if ((m == 1 || m == 7 || m == 5) && dif > 0.955) f = PAP * 1.06;
  return vec4(f, c.a);
}

// ---------------------------------------------------------------- 2: a church window with the sun behind it
vec3 lead(float e) { return mix(vec3(0.035, 0.035, 0.045), vec3(0.20, 0.20, 0.23), smoothstep(0.75, 0.0, abs(e)) * 0.7); }  // e: -1..1 across the bar
vec4 stained(int m, int t, float d, vec2 p, vec2 h, vec2 g, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb), seed = fFx.z;
  vec2 lc = (w - vec2(500.0, 320.0)) / vec2(520.0, 400.0); float sun = 0.62 + 0.62 * exp(-dot(lc, lc)); vec3 a = fd(w * 0.045 + 3.0), b = nd(w * vec2(0.35, 0.06)); float tex = 0.74 + 0.36 * a.x + 0.16 * b.x;
  if (m == 0) { if (fFx.y > 0.0) c.a *= 0.9; else if (t != 8 && L > 0.12) c.rgb = sat(c.rgb, 1.35) * 1.15; return c; }
  if (m == 6) { float r = length(q); c = fC0; c.rgb = sat(c.rgb, 1.4); c.a *= pow(clamp(1.0 - r, 0.0, 1.0), 1.8) * 0.55; return c; }
  if (m == 23) { vec2 k = q * q; c = fC0; c.a *= 0.75 * smoothstep(0.45, 1.9, dot(k, k) + k.x * k.y * 1.4); return c; }
  if (m == 21) { float r = length(q); c.rgb = sat(fC0.rgb, 1.3); c.a *= smoothstep(1.0, 0.3, r) * 0.8; return c; }
  if (m == 9 || isGround(m) || m == 11 || (m == 15 && h.x > 300.0)) {
    bool dk = m == 18 && L < 0.30; if (dk) return vec4(lead(0.6), c.a);
    float sc = m == 9 ? 24.0 : m == 18 ? 27.0 : 58.0, bar = m == 18 ? 0.8 : 1.15; vec2 u = m == 9 ? vec2(w.x / 58.0 + sin(w.y * 0.06) * 0.15, w.y / 17.0 + sin(w.x * 0.05) * 0.30) : w / sc + 0.3 * vec2(a.x, b.x) * 0.0;
    vec3 k = cells(u); float e = k.x * (m == 9 ? 19.0 : sc); vec3 f;
    if (m == 9) f = mix(vec3(0.03, 0.17, 0.50), vec3(0.10, 0.55, 0.78), k.y) * (0.85 + 0.35 * sin(T * 1.3 + k.z * 6.28));
    else if (m == 18) f = mix(vec3(0.56, 0.27, 0.10), vec3(0.76, 0.47, 0.20), k.y) * (0.80 + 0.28 * k.z);  /* amber, darker than any balloon */
    else if (m == 11) f = mix(vec3(0.75, 0.05, 0.02), vec3(1.0, 0.55, 0.05), k.y);
    else if (m == 10) { f = mix(vec3(0.02, 0.27, 0.15), vec3(0.09, 0.46, 0.20), k.y); f = mix(f, vec3(0.04, 0.22, 0.40), step(0.80, k.z)); f = mix(f, vec3(0.28, 0.10, 0.38), step(k.z, 0.09)); f *= 0.74; }
    else f = sat(mix(fC0.rgb, fC1.rgb, k.y), 1.9) * (0.6 + 0.5 * k.z);
    f *= tex * sun * 1.12; f *= 0.72 + 0.36 * smoothstep(0.0, 7.0, e - bar); f += f * smoothstep(0.80, 0.95, noise(w * 0.16 + k.y * 40.0)) * 0.35;
    f = mix(lead(e / bar), f, smoothstep(bar - 0.45, bar + 0.45, e)); return vec4(f, c.a);
  }
  if (m == 19) { vec3 k = cells(w / 74.0); float e = k.x * 74.0; vec3 f = mix(vec3(0.13, 0.05, 0.20), vec3(0.22, 0.06, 0.15), k.y) * (0.7 + 0.5 * k.z) * tex; return vec4(mix(lead(e / 1.2), f, smoothstep(0.8, 1.6, e)), 1.0); }
  if (m == 14) { float r = length(q); c.rgb = mix(c.rgb, vec3(1.0, 0.94, 0.76), 0.45) * (0.80 + 0.22 * a.x + 0.08 * b.x) * (1.10 - 0.22 * r); c.rgb = mix(vec3(0.10, 0.08, 0.10), c.rgb, smoothstep(0.6, 1.8, v)); return c; }
  if (m == 20) { float W = fPar.y, u = abs(p.x) - h.x > abs(p.y) - h.y ? p.y : p.x, id = floor(u / 26.0), f = abs(fract(u / 26.0) - 0.5) * 26.0; float i = hash(vec2(id, 3.0)); vec3 col = i < 0.33 ? vec3(0.75, 0.07, 0.10) : i < 0.66 ? vec3(0.08, 0.26, 0.72) : vec3(0.90, 0.58, 0.12);
    float e = min(min(v, W - v), 13.0 - f); return vec4(mix(lead(e / 1.4), col * tex * (0.8 + 0.5 * smoothstep(1.0, 3.0, e)), smoothstep(1.2, 2.0, e)), 1.0); }
  if (m == 24) { vec3 f = sat(fC0.rgb, 1.45) * 1.65 * tex * (1.05 - 0.45 * dot(q * vec2(0.8, 0.8), q)); f = mix(vec3(0.02), f, smoothstep(2.2, 5.5, v)); if (v < 3.0) f = lead((v - 1.5) / 1.5) * 1.5 + fC1.rgb * 0.18; return vec4(f, fC0.a); }
  if (m == 25) { vec2 u = turn(w, 0.785) / 11.0, f = abs(fract(u) - 0.5) * 11.0; float e = 5.5 - max(f.x, f.y), r = length(q + vec2(0.0, 0.2)); vec3 k = (sat(fC0.rgb, 1.5) * 1.5 + vec3(0.03, 0.03, 0.06)) * tex * (1.35 - r) * (0.8 + 0.4 * hash(floor(u))); k = mix(k * 0.30, k, smoothstep(0.3, 1.0, e)); if (v < 2.4) k = lead((v - 1.2) / 1.2) * 1.4; return vec4(k, fC0.a); }
  // objects: a painted pane, brightest where it is thickest, darkened toward the lead
  float body = clamp(N.z, 0.0, 1.0); vec3 f = sat(c.rgb, m == 5 ? 0.8 : 1.45); float mx = max(max(f.r, f.g), max(f.b, 0.05)); f *= mix(1.0, 0.92 / mx, (m == 1 || m == 7 ? 0.75 : m == 22 ? 0.4 : 0.42) * (m == 1 || m == 7 ? hued(c.rgb) : 1.0)); if (m == 5) f *= vec3(0.62, 0.74, 0.92); if (m == 7 && L < 0.4) f *= 0.35;
  f *= (0.50 + 0.72 * smoothstep(0.1, 1.0, body)) * (0.80 + 0.32 * a.x + 0.10 * nd(p * 0.30 + seed * 7.0).x); if (m == 3 || m == 4) f *= 0.82 + 0.24 * step(0.5, fract(p.y / 5.0 + 0.2 * sin(p.x * 0.3)));
  f += f * pow(max(dif, 0.0), 10.0) * 0.55; if (m == 1 || m == 7 || m == 5) f += vec3(1.0, 0.96, 0.85) * smoothstep(0.972, 0.99, dif) * 0.75;
  return vec4(f, c.a);
}

// ---------------------------------------------------------------- 3: a moonlit night, and the balloons are lanterns
const vec3 MOON = vec3(0.52, 0.66, 1.0);
vec3 relief(int m, vec2 w) { vec3 a = fd(w * 0.030), b = m == 10 ? nd(w * vec2(0.55, 0.26)) : fd(w * 0.17 + 3.0); return normalize(vec3(-(a.yz * 0.40 + b.yz * 0.34), 1.0)); }
vec4 night(int m, int t, float d, vec2 p, vec2 h, vec2 g, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb);
  if (m == 0) { if (t != 8 && fFx.y <= 0.0) { float hot = smoothstep(0.55, 0.95, max(c.r, max(c.g, c.b))); c.rgb = mix(c.rgb * vec3(0.55, 0.62, 0.85), c.rgb, max(hot, step(1000.0, w.x))); } return c; }
  if (m == 6) { float r = length(q); c = fC0; vec3 n = relief(18, w); float fall = pow(clamp(1.0 - r, 0.0, 1.0), 2.0); c.rgb *= fall * fC0.a * (w.x < 1001.0 ? 0.35 + 1.1 * max(dot(n, normalize(vec3(-q, 0.55))), 0.0) : 0.8); c.a = 1.0; return c; }  // light, not paint: main() adds it
  if (m == 23) { vec2 k = q * q; c.rgb = vec3(0.006, 0.010, 0.026); c.a = fC0.a * smoothstep(0.35, 1.9, dot(k, k) + k.x * k.y * 1.4); return c; }
  if (m == 21) { float r = length(q); vec3 a = fd(p * 0.075 + vec2(0.0, T * 0.35)); c.rgb = fC0.rgb * vec3(0.35, 0.42, 0.65); c.a *= smoothstep(1.0, 0.25, r + (a.x - 0.5) * 0.9); return c; }
  if (m == 9) { vec3 a = nd(w * 0.035 + vec2(T * 0.16, T * 0.10)), b = nd(w * vec2(0.05, 0.16) - vec2(T * 0.10, -T * 0.16) + 5.0); vec3 n = normalize(vec3(-(a.yz * 0.30 + b.yz * 0.40), 1.0)); float gl = pow(max(dot(n, normalize(vec3(-0.18, -0.30, 1.0))), 0.0), 220.0);
    return vec4(vec3(0.008, 0.020, 0.045) + MOON * vec3(0.05, 0.08, 0.13) * a.x + MOON * gl * 0.75, c.a); }
  if (m == 11) { float a = abs(noise(w * 0.030 + T * 0.08) - 0.5); return vec4(mix(vec3(0.02, 0.01, 0.02), vec3(1.0, 0.36, 0.06), smoothstep(0.14, 0.0, a)), c.a); }
  if (isGround(m) || (m == 15 && h.x > 300.0)) {
    vec3 n = relief(m, w); float mo = max(dot(n, normalize(vec3(-0.62, -0.62, 0.50))), 0.0); vec3 alb;
    if (m == 18) alb = L < 0.30 ? vec3(0.02, 0.025, 0.045) : vec3(0.30, 0.32, 0.40) * (0.7 + 0.5 * fbm(w * 0.05)); else if (m == 10) alb = mix(vec3(0.060, 0.115, 0.125), vec3(0.085, 0.150, 0.135), fbm(w * 0.016)); else alb = sat(c.rgb, 0.4) * vec3(0.24, 0.29, 0.40);
    c.rgb = alb * (0.42 + MOON * 1.90 * mo * mo); return c;
  }
  if (m == 19) { vec3 a = fd(w * 0.02); c.rgb = mix(vec3(0.030, 0.034, 0.072), vec3(0.046, 0.050, 0.100), a.x) * (0.8 + 0.4 * noise(w * vec2(0.02, 0.6))); c.a = 1.0; return c; }
  if (m == 14) { float r = length(q * vec2(0.9, 0.8)); c.rgb = mix(c.rgb, vec3(1.0, 0.74, 0.40), 0.55) * (1.05 - 0.42 * r * r) * (0.90 + 0.14 * nd(w * vec2(0.05, 0.7)).x); c.rgb *= smoothstep(0.0, 2.0, v); return c; }
  if (m == 20) { float W = fPar.y, x = abs(v - W * 0.55); vec3 f = vec3(0.035, 0.035, 0.070); f = mix(vec3(0.80, 0.60, 0.28) * (0.7 + 0.5 * noise(w * 0.05)), f, smoothstep(0.7, 1.4, x)); return vec4(f, 1.0); }
  if (m == 24) { vec3 f = fC0.rgb * (0.55 + 1.0 * smoothstep(1.1, 0.0, length(q * vec2(0.7, 0.9)))); f = mix(f, vec3(0.03, 0.03, 0.06), smoothstep(4.0, 2.0, v)); f = mix(fC1.rgb * 1.15, f, smoothstep(0.5, 1.1, abs(v - 1.6))); return vec4(f, fC0.a); }
  if (m == 25) { float r = length(q + vec2(0.0, 0.18)); vec3 f = vec3(0.028, 0.032, 0.066) + (fC0.rgb * 1.15 + MOON * 0.05) * pow(clamp(1.15 - r, 0.0, 1.0), 1.4); f = mix(vec3(0.42, 0.34, 0.22) * (0.5 + lum(fC1.rgb)), f, smoothstep(0.4, 1.0, abs(v - 1.4))); return vec4(f, fC0.a); }
  if (m == 1 || m == 7) {  // thin paper over ribs with a flame inside
    float y = clamp(q.y, -0.98, 0.98), lon = q.x / sqrt(1.0 - y * y); float rib = abs(fract(asin(clamp(lon, -1.0, 1.0)) * 1.59 + 0.5) - 0.5); vec2 fl = (q - vec2(0.0, 0.30)) * vec2(1.0, 0.80); float heart = exp(-dot(fl, fl) * 2.6);
    vec3 f = sat(c.rgb, 1.35); float mx = max(max(f.r, f.g), max(f.b, 0.06)), hu = hued(c.rgb); f *= mix(1.0, 0.85 / mx, 0.55 * hu); heart *= mix(smoothstep(0.1, 0.7, L), 1.0, hu); if (L < 0.4 && hu < 0.5) f *= 0.35; f *= 0.46 + 1.05 * heart; f += vec3(1.0, 0.78, 0.42) * heart * heart * heart * 0.42; f *= mix(0.62, 1.0, smoothstep(0.02, 0.10, rib)); f *= 0.90 + 0.16 * noise(p * 0.5); f += MOON * 0.35 * smoothstep(0.35, 1.0, 1.0 - N.z) * max(dot(N.xy, vec2(-0.64, -0.76)), 0.0); return vec4(f, c.a);
  }
  // the rest is nearly a silhouette, with the moon along its upper left edge
  vec3 n = normalize(N + vec3(-(nd(p * 0.5).yz) * 0.18, 0.0)); float md = max(dot(n, normalize(vec3(-0.60, -0.68, 0.42))), 0.0); vec3 alb = sat(c.rgb, 0.9);
  bool shop = w.x > 1001.0; vec3 f = alb * (shop ? vec3(0.34, 0.34, 0.42) : vec3(0.24, 0.25, 0.35)) + alb * MOON * md * (shop ? 1.35 : 1.70) + MOON * pow(1.0 - clamp(n.z, 0.0, 1.0), 2.2) * max(dot(n.xy, vec2(-0.64, -0.76)), 0.0) * 0.55 + alb * vec3(1.0, 0.55, 0.20) * max(dot(n, vec3(0.45, 0.80, 0.30)), 0.0) * 0.45;
  if (m == 5) f += MOON * pow(max(dot(n, normalize(vec3(-0.35, -0.42, 1.0))), 0.0), 40.0) * 0.6; return vec4(f, c.a);
}

// ---------------------------------------------------------------- 4: felt, burlap and thread
float fibre(vec2 w) { return 0.80 + 0.17 * nd(turn(w, 0.6) * vec2(1.25, 0.16)).x + 0.17 * nd(turn(w, -0.9) * vec2(1.15, 0.15) + 9.0).x + 0.10 * nd(turn(w, 2.0) * vec2(1.5, 0.22) + 4.0).x; }
float weave(vec2 w, float per) { vec2 u = w / per, i = floor(u), f = abs(fract(u) - 0.5) * 2.0; bool o = mod(i.x + i.y, 2.0) < 1.0; float a = o ? f.y : f.x, b = o ? f.x : f.y; return (1.0 - 0.55 * a * a) * (1.0 - 0.18 * b) * (0.88 + 0.24 * hash(o ? vec2(i.y, 1.0) : vec2(i.x, 2.0))); }
float stitch(float v, float at, float u, float len, float th) { float x = (abs(fract(u / len) - 0.5) - 0.29) * len; return clamp(0.5 - (max(abs(v - at) - th, x)) / pc.misc.x, 0.0, 1.0); }  // a running stitch this far inside the edge
vec4 felt(int m, int t, float d, vec2 p, vec2 h, vec2 g, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb), fb = fibre(w), seed = fFx.z;
  if (m == 0) { if (t != 8 && fFx.y <= 0.0) c.rgb *= mix(1.0, fibre(p), 0.7); if (t != 8 && fFx.y > 0.0) c.rgb = vec3(0.07, 0.05, 0.07); return c; }
  if (m == 6) { float r = length(q); c = fC0; c.a *= pow(clamp(1.0 - r, 0.0, 1.0), 1.7) * 0.40; return c; }
  if (m == 23) { vec2 k = q * q; c = fC0; c.a *= 0.85 * smoothstep(0.30, 1.9, dot(k, k) + k.x * k.y * 1.4); return c; }
  if (m == 21) { float r = length(q); float n = fbm(p * 0.12 + seed * 7.0); c.rgb = (fC0.rgb * 0.7 + 0.35) * (0.7 + 0.5 * n) * fb; c.a *= smoothstep(0.95, 0.55, r + (n - 0.5) * 0.9); return c; }  // cotton wool
  if (m == 9) { float r = w.y * 0.055 + sin(w.x * 0.018 + T * 0.35) * 1.5 + fbm(w * 0.012) * 4.0, sh = 0.5 + 0.5 * sin(r * 2.2 + T * 0.5); vec3 f = mix(vec3(0.09, 0.27, 0.40), vec3(0.34, 0.62, 0.72), sh * sh) * (0.93 + 0.10 * sin(w.x * 2.4)); f += vec3(0.5, 0.6, 0.6) * pow(sh, 14.0) * 0.45; return vec4(f, c.a); }  // satin
  if (m == 11) { float n = noise(w * 0.05 + T * 0.1); return vec4(mix(vec3(0.62, 0.10, 0.06), vec3(0.98, 0.55, 0.12), smoothstep(0.35, 0.7, n)) * fb, c.a); }
  if (m == 18) { vec3 f = L < 0.30 ? vec3(0.24, 0.17, 0.12) * fb : vec3(0.80, 0.64, 0.43) * weave(w, 3.6); return vec4(f, c.a); }
  if (isGround(m) || (m == 15 && h.x > 300.0)) {  // a quilt
    const float Q = 100.0; vec2 id = floor(w / Q), f = w - (id + 0.5) * Q; float e = Q * 0.5 - max(abs(f.x), abs(f.y)), u = abs(f.x) > abs(f.y) ? f.y : f.x, k = hash(id + 3.0);
    vec3 a = m == 10 ? (k < 0.30 ? vec3(0.235, 0.300, 0.165) : k < 0.58 ? vec3(0.300, 0.340, 0.190) : k < 0.80 ? vec3(0.180, 0.265, 0.215) : k < 0.92 ? vec3(0.290, 0.225, 0.150) : vec3(0.250, 0.165, 0.230)) * (0.78 + 0.40 * fbm(w * 0.012)) : sat(mix(fC0.rgb, fC1.rgb, k), 1.2) * 1.15;
    if (hash(id + 71.0) > 0.72) { vec2 z = abs(fract(turn(f, 0.785) / 17.0) - 0.5) * 17.0; a *= 1.0 + 0.16 * clamp(0.5 - (length(z) - 2.6), 0.0, 1.0); } a *= fb; a *= 0.70 + 0.30 * smoothstep(0.0, 7.0, e); a = mix(a, vec3(0.80, 0.76, 0.58) * fb, stitch(e, 4.5, u, 8.0, 0.65) * 0.75); return vec4(a, c.a);
  }
  if (m == 19) { vec2 u = w / vec2(9.0, 7.0); float col = floor(u.x); float x = fract(u.x) - 0.5, y = fract(u.y + abs(x) * 1.3); float k = 1.0 - pow(abs(y - 0.5) * 2.0, 3.0) * 0.55 - smoothstep(0.40, 0.5, abs(x)) * 0.45; return vec4(vec3(0.27, 0.19, 0.27) * k * (0.85 + 0.25 * fb), 1.0); }  // knitted
  if (m == 14) { vec3 f = mix(c.rgb, vec3(0.93, 0.87, 0.74), 0.60) * (0.62 + 0.42 * weave(w, 2.6)); return vec4(f, c.a); }  // linen
  if (m == 20) { float W = fPar.y, u = abs(p.x) - h.x > abs(p.y) - h.y ? p.y : p.x; vec3 f = vec3(0.50, 0.16, 0.18) * fb * (0.75 + 0.35 * smoothstep(0.0, 2.5, min(v, W - v))); float a = stitch(v, W * 0.5, u, 9.0, 0.8); return vec4(mix(f, vec3(0.95, 0.84, 0.58), a), 1.0); }
  if (m == 24) { vec3 f = sat(fC0.rgb, 1.15) * 1.75 * fb; f = mix(f, vec3(lum(f)), 0.10) * (0.72 + 0.34 * smoothstep(0.0, 4.0, v)) * (1.08 - 0.16 * q.y); f = mix(f, vec3(0.95, 0.86, 0.62), stitch(v, 3.6, along(0, p, h), 8.0, 0.75) * (fC0.a)); return vec4(f, fC0.a); }
  if (m == 25) { vec3 f = (sat(fC0.rgb, 1.1) * 1.35 + 0.035) * fb * (1.12 - 0.35 * length(q)); f *= 0.70 + 0.30 * smoothstep(0.0, 3.0, v); f = mix(f, vec3(0.70, 0.60, 0.45), stitch(v, 2.6, along(0, p, h), 6.5, 0.55) * 0.85); return vec4(f, fC0.a); }
  // everything else is cut from felt and stuffed a little
  float wr = clamp(0.42 + 0.72 * dif, 0.0, 1.2); vec3 f = sat(c.rgb, m == 5 ? 0.5 : 1.18); if (m == 1 || m == 7) { float mx = max(max(f.r, f.g), max(f.b, 0.05)); f *= mix(1.0, 0.86 / mx, 0.4 * hued(c.rgb)); if (L < 0.4 && hued(c.rgb) < 0.5) f *= 0.45; } else f = f * 1.18 + 0.02;
  f *= wr * mix(1.0, fibre(p + seed * 31.0) * 1.05, 0.95); f += f * pow(1.0 - clamp(N.z, 0.0, 1.0), 2.0) * 0.45; if (m == 5) f += 0.25 * pow(dif, 10.0); if (m == 12) f *= 0.8 + 0.4 * noise(p * 0.35);
  if (t != 8 && s > 6.5) { vec3 th = mix(f * 0.4 + 0.02, min(f * 1.5 + 0.22, 1.0), step(lum(f), 0.55)); f = mix(f, th, stitch(v, clamp(s * 0.20, 1.7, 3.4), along(t, p, h), 6.0, 0.55) * 0.9); if ((m == 1 || m == 7) && s > 9.0) f = mix(f, f * 0.45, clamp(0.6 - abs(p.x + (q.y * q.y - 0.4) * s * 0.35) / 0.9, 0.0, 1.0) * 0.8); }
  return vec4(f, c.a);
}

// ---------------------------------------------------------------- 5: a cheap horror comic
const vec3 BLK = vec3(0.045, 0.030, 0.060);
vec3 pop(vec3 c) { float hu = hued(c); c = sat(c, 1.75); float mx = max(max(c.r, c.g), max(c.b, 0.04)); return clamp(c * mix(1.0, 0.95 / mx, mix(0.15, 0.72, hu)), 0.0, 1.0); }
vec4 comic(int m, int t, float d, vec2 p, vec2 h, vec2 g, vec4 c, vec3 N, float dif, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb);
  if (m == 0) { if (fFx.y > 0.0) return vec4(BLK, dots(w, 4.6, min(c.a * 1.5, 0.8))); if (t == 8) { if (L < 0.12) c.rgb = BLK; return c; } if (L < 0.13) c.rgb = BLK; else c.rgb = pop(c.rgb); return c; }
  if (m == 6) { float r = length(q); return vec4(mix(pop(fC0.rgb), vec3(1.0, 0.95, 0.65), 0.35), fC0.a * dots(w, 5.4, pow(clamp(1.05 - r, 0.0, 1.0), 1.3) * 0.95)); }
  if (m == 23) { vec2 k = q * q; return vec4(BLK, dots(w, 6.5, fC0.a * smoothstep(0.75, 2.2, dot(k, k) + k.x * k.y * 1.4) * 0.85)); }
  if (m == 21) { float r = length(q) + (fbm(p * 0.075 + T * 0.2) - 0.5) * 0.8; vec3 f = r > 0.66 ? BLK : mix(vec3(0.95), pop(fC0.rgb), dots(w, 4.6, 0.4 + 0.4 * q.y)); return vec4(f, fC0.a * step(r, 0.76)); }
  if (m == 9) { float a = noise(w * vec2(0.022, 0.075) + vec2(T * 0.2, 0.0)); vec3 f = vec3(0.05, 0.42, 0.72); f = mix(f, vec3(0.03, 0.16, 0.42), dots(w, 5.0, smoothstep(0.35, 0.8, fbm(w * 0.02 + 5.0)))); f = mix(f, BLK, smoothstep(0.022, 0.008, abs(a - 0.40))); f = mix(f, vec3(0.80, 0.97, 1.0), smoothstep(0.75, 0.77, a)); return vec4(f, c.a); }
  if (m == 11) { float n = noise(w * 0.05 + T * 0.1); return vec4(n > 0.62 ? vec3(1.0, 0.90, 0.20) : n > 0.42 ? vec3(0.98, 0.42, 0.05) : vec3(0.72, 0.06, 0.05), c.a); }
  bool field = t == 0 && h.x > 120.0 && h.y > 80.0;  // a whole map's ground, or its small picture
  if (m == 18 && !field) { if (L < 0.30) return vec4(BLK, c.a); float n = fbm(w * 0.022 + 9.0); vec3 f = mix(vec3(0.97, 0.89, 0.70), vec3(0.80, 0.56, 0.45), dots(w, 5.0, smoothstep(0.42, 0.85, n) * 0.8)); vec2 id = floor(w / 21.0), k = w - (id + 0.5) * 21.0 - (vec2(hash(id + 7.0), hash(id + 19.0)) - 0.5) * 12.0; if (hash(id) > 0.62) f = mix(f, BLK, clamp(0.5 - (abs(length(k * vec2(0.7, 1.2)) - 2.0) - 0.4 - step(k.y, 0.0) * -0.4) / pc.misc.x, 0.0, 1.0)); return vec4(f, c.a); }
  if (isGround(m) || (m == 15 && field)) {
    float n = fbm(w * 0.011 + 2.0); vec3 a = m == 10 ? vec3(0.53, 0.62, 0.27) : m == 18 ? pop(c.rgb) * 1.35 + 0.05 : m == 17 ? mix(pop(c.rgb), vec3(0.90, 0.87, 0.80), 0.62) : pop(c.rgb), b = m == 10 ? vec3(0.23, 0.17, 0.37) : a * (m == 17 ? vec3(0.74, 0.70, 0.80) : vec3(0.45, 0.4, 0.6)); vec3 f = mix(a, b, dots(w, 6.2, smoothstep(0.30, 0.72, n) * 0.95));
    vec2 k = tufts(w, 34.0, 0.38); f = mix(f, BLK, k.x); return vec4(f, c.a);
  }
  if (m == 19) { vec3 f = mix(vec3(0.36, 0.13, 0.42), vec3(0.17, 0.06, 0.25), dots(w, 7.0, clamp(w.y / 720.0, 0.05, 0.95))); return vec4(f, 1.0); }
  if (m == 14) { vec3 f = mix(c.rgb, vec3(1.0, 0.93, 0.58), 0.70); f = mix(f, f * vec3(0.98, 0.78, 0.45), dots(w, 4.8, smoothstep(0.55, 1.5, length(q)) * 0.55)); if (v < 1.2) f = BLK; return vec4(f, c.a); }
  if (m == 20) { float W = fPar.y; return vec4(v > W * 0.38 && v < W * 0.74 ? vec3(0.93, 0.20, 0.14) : BLK, 1.0); }
  if (m == 24) { bool off = lum(fC0.rgb) < 0.19 && max(fC0.r, max(fC0.g, fC0.b)) < 0.23; vec3 f = off ? vec3(0.30, 0.26, 0.36) : pop(fC0.rgb) * 0.80; f = mix(f, f * 0.42, dots(w, 4.8, smoothstep(-0.5, 1.2, q.y) * 0.85)); if (v < 2.2) f = BLK; else if (v < 3.6 && !off) f = vec3(1.0, 0.88, 0.35); return vec4(f, fC0.a); }
  if (m == 25) { vec2 k = q + vec2(0.0, 0.15); float a = atan(k.y, k.x), on = smoothstep(0.05, 0.12, lum(fC0.rgb)); vec3 f = mix(vec3(0.20, 0.16, 0.27), pop(fC0.rgb), on); f = fract(a * 1.9099 + 0.25) < 0.5 ? f : f * 0.62; f = mix(f, BLK, dots(w, 4.6, smoothstep(0.30, 1.25, q.y + 0.25) * 0.9)); if (v < 1.8) f = BLK; return vec4(f, fC0.a); }
  // flat color, a dotted half shadow, a solid one, and one hard highlight
  vec3 f = L < 0.10 && m != 1 ? BLK * 2.2 : m == 5 ? vec3(0.66, 0.74, 0.84) * mix(0.7, 1.2, L) : m == 22 ? vec3(1.0, 0.95, 0.78) : pop(c.rgb), sh = f * vec3(0.38, 0.30, 0.52);
  if ((m == 1 || m == 7) && L < 0.4 && hued(c.rgb) < 0.5) { f = vec3(0.17, 0.15, 0.24); sh = BLK; }
  f = mix(f, sh, dots(w, 4.2, smoothstep(0.66, 0.28, dif) * 0.85)); f = mix(sh, f, smoothstep(0.26, 0.30, dif)); if (m == 3) f = mix(f, sh, smoothstep(0.80, 0.92, abs(sin(p.y * 0.62 + sin(p.x * 0.08) * 1.2)))); if ((m == 1 || m == 7 || m == 5 || m == 2) && s > 3.0) f = mix(f, vec3(1.0), smoothstep(0.955, 0.968, dif)); return vec4(f, c.a);
}

#include "themes2.glsl"
#include "themes3.glsl"

vec4 themed(int m, int t, float d, vec2 p, vec2 h, vec2 g) {
  vec2 q = p / h; vec4 c = mix(fC0, fC1, clamp(q.y * 0.5 + 0.5, 0.0, 1.0)); float s = min(h.x, h.y), seed = fFx.z;
  if (t == 8) s = fFx.w * h.x / (fPar.z * 1024.0) * 1.1; if (t == 3) s = fPar.x;
  if (m == 7) c = mix(fC0, fC1, smoothstep(0.42, 0.50, abs(fract(q.y * 1.15 + 0.16 * q.x * q.x + 0.1) - 0.5) * 2.0));
  if (fFx.w > 0.5 && (m == 1 || m == 5 || m == 7 || m == 8) && t < 8) { vec2 k = q * 2.1 + seed * 17.0; float n1 = noise(k + 3.0), n2 = noise(k * 1.35 + 11.0); c.rgb = mix(c.rgb, vec3(0.40, 0.42, 0.20), smoothstep(0.52, 0.55, n2)); c.rgb = mix(c.rgb, vec3(0.12, 0.17, 0.09), smoothstep(0.56, 0.59, n1)); }
  if (m == 22 && fFx.w > 0.5 && vW.y > seed + sin(vW.x * 0.45 + pc.misc.y * 2.0) * 0.6) c.rgb = vec3(0.66, 0.06, 0.06);
  if (TH == PLAST) return plast(m, t, d, p, h, g, c, s);
  float R = m == 2 ? clamp(s * 0.55, 0.8, 5.0) : m == 3 ? clamp(s * 0.6, 0.8, 4.0) : m == 15 ? min(s * 0.7, 9.0) : max(s, 0.8); vec3 N = normalize(dome(d, R, g)); float dif = max(dot(N, LAMP), 0.0);
  if (TH == WOODCUT) return woodcut(m, t, d, p, h, g, c, N, dif, s); if (TH == GLASS) return stained(m, t, d, p, h, g, c, N, dif, s); if (TH == NIGHT) return night(m, t, d, p, h, g, c, N, dif, s);
  if (TH == MOSAIC) return mosaic(m, t, d, p, h, c, N, dif, s); if (TH == ENAMEL) return enamel(m, t, d, p, h, c, N, dif, s); if (TH == UV) return velvet(m, t, d, p, h, c, N, dif, s);
  if (TH == GEMS) return gems(m, t, d, p, h, c, N, dif, s); if (TH == PAPER) return paper(m, t, d, p, h, c, N, dif, s);
  if (TH == FELT) return felt(m, t, d, p, h, g, c, N, dif, s); return comic(m, t, d, p, h, g, c, N, dif, s);
}
