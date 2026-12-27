// 11: "Shareware". Everything is a ray traced solid from a 1996 home computer: plastic balls, pipes, cones and bevelled boxes
// under one hard lamp, bumpy ground, chrome that reflects a sky that isn't there. post.frag dithers it down afterwards.
// Included by themes.glsl after the second five.
const int PLAST = 11;

vec2 tw(vec2 l) { return vec2(l.x * fRot.x - l.y * fRot.y, l.x * fRot.y + l.y * fRot.x); }
// The direction the surface faces. Every flat shape stands for a real solid: a circle is a ball, a triangle a cone, a long box a pipe.
vec3 solidN(int t, vec2 p, vec2 h, float d, vec2 g, float s) {
  if (t == 1 || t == 6) {
    vec2 e = p / h; if (t == 6) e.x *= 1.0 + 0.30 * e.y + 0.10 * e.y * e.y;
    float z = sqrt(max(1.0 - dot(e, e), 0.0)), k = min(h.x, h.y); return normalize(vec3(tw(e * k / h), z + 0.02));
  }
  if (t == 2 || t == 9) {
    float w = t == 2 ? h.x * (p.y + h.y) / (2.0 * h.y) : mix(fPar.x, 1.0, clamp(p.y / h.y * 0.5 + 0.5, 0.0, 1.0)) * h.x, x = clamp(p.x / max(w, 0.01), -1.0, 1.0);
    return normalize(vec3(tw(vec2(x, t == 2 ? -0.35 * h.x / h.y : -0.10)), sqrt(1.0 - x * x) + 0.05));
  }
  float R = s; if (t == 0) R = fPar.x > s * 0.45 || s < 3.0 ? s : clamp(s * 0.30, 1.5, 5.0); else if (t == 4 || t == 5 || t == 7) R = s * 0.45;
  return normalize(dome(d, max(R, 0.6), g));
}
vec3 shade(vec3 a, vec3 N, float gloss, float spec) {  // plain old Phong, one lamp, a little light coming back from below
  float dif = max(dot(N, LAMP), 0.0), back = max(dot(N, normalize(vec3(0.65, 0.60, 0.25))), 0.0);
  vec3 R = reflect(-LAMP, N); return a * (0.26 + 0.92 * dif + 0.16 * back) + vec3(1.0) * spec * pow(max(R.z, 0.0), gloss);
}
vec3 candy(vec3 c, float k) { float hu = hued(c); c = sat(c, 1.0 + 0.55 * k * hu); float mx = max(max(c.r, c.g), max(c.b, 0.05)); return clamp(c * mix(1.0, 0.95 / mx, k * hu), 0.0, 1.0); }  // toward the full color, grays stay
vec3 chrome(vec3 N) { float y = N.y + 0.12 * sin(N.x * 5.0); return y < 0.05 ? mix(vec3(0.28, 0.46, 0.86), vec3(0.95, 0.97, 1.0), smoothstep(-0.95, 0.0, y)) : mix(vec3(0.20, 0.13, 0.12), vec3(0.72, 0.60, 0.54), smoothstep(0.05, 0.9, y)); }
vec3 sky(vec2 w) {
  vec2 u = w * vec2(0.0040, 0.0066) + vec2(pc.misc.y * 0.006, 0.0); float n = fbm(u * 1.4 + 2.0) * 0.65 + fbm(u * 3.3 + 9.0) * 0.35, l = fbm((u + vec2(-0.03, -0.05)) * 1.4 + 2.0) * 0.65 + fbm((u + vec2(-0.03, -0.05)) * 3.3 + 9.0) * 0.35, k = smoothstep(0.47, 0.64, n);
  return mix(mix(vec3(0.12, 0.33, 0.68), vec3(0.42, 0.66, 0.90), clamp(w.y / 720.0, 0.0, 1.0)), vec3(0.86, 0.88, 0.93) * (0.92 - 1.6 * (l - n)), k);
}
vec4 plast(int m, int t, float d, vec2 p, vec2 h, vec2 g, vec4 c, float s) {
  vec2 q = p / h, w = vW; float T = pc.misc.y, v = -d, L = lum(c.rgb), seed = fFx.z;
  bool field = t == 0 && h.x > 120.0 && h.y > 80.0;
  if (m == 6) { c = fC0; c.a *= pow(clamp(1.0 - length(q), 0.0, 1.0), 1.7) * 0.42; return c; }
  if (m == 23) return vec4(0.0);  // no gloom at the edges: the lamp reaches everywhere
  if (m == 21) { float r2 = dot(q, q), z = sqrt(max(1.0 - r2, 0.0)); return vec4(shade(mix(fC0.rgb, vec3(0.75), 0.35), normalize(vec3(q, z + 0.05)), 20.0, 0.2), fC0.a * smoothstep(1.0, 0.35, r2 + (fbm(p * 0.05 + T * 0.1) - 0.5) * 0.7) * 0.7); }
  if (m == 0 && t == 8) return c;
  if (m == 0 && (c.a < 0.97 || fFx.y > 0.0 || field)) return c;
  if (m == 29) {  // a pipe along the edge: par.y is how thick it is
    float x = clamp(v / fPar.y * 2.0 - 1.0, -1.0, 1.0); return vec4(shade(c.rgb, normalize(vec3(-g * x, sqrt(1.0 - x * x) + 0.05)), 26.0, 0.45), c.a);
  }
  if (m == 18 && !field) {  // the road: the dark rough board everything rolls on
    if (L < 0.12) return vec4(0.05, 0.045, 0.06, c.a);
    vec3 a = fd(w * 0.030), b = fd(w * vec2(0.13, 0.085) + 4.0), e = nd(w * 0.42); vec3 N = normalize(vec3(-(a.yz * 0.55 + b.yz * 0.70 + e.yz * 0.16), 1.0));
    vec3 k = mix(vec3(0.225, 0.215, 0.220), vec3(0.285, 0.265, 0.255), a.x); return vec4(shade(mix(k, k * (0.7 + c.rgb), 0.45), N, 18.0, 0.10), c.a);
  }
  if (m == 17) {  // square plates let into the board
    const float Q = 40.0; vec2 id = floor(w / Q), f = w - (id + 0.5) * Q; float e = sdBox(f, vec2(Q * 0.5 - 4.0), 3.0); vec3 b = fd(w * 0.11 + 7.0); vec2 eg = abs(f.x) > abs(f.y) ? vec2(sign(f.x), 0.0) : vec2(0.0, sign(f.y));
    vec3 N = normalize(vec3(-b.yz * 0.55 - eg * smoothstep(-3.0, 0.0, e) * step(e, 1.5) * 0.9, 1.0)), k = (field || h.x > 60.0 ? mix(fC0.rgb, fC1.rgb, hash(id)) : vec3(0.27, 0.26, 0.29)) * (0.85 + 0.3 * b.x); return vec4(shade(k, N, 16.0, 0.12) * mix(0.62, 1.0, smoothstep(0.5, -0.5, e)), c.a);
  }
  if (m == 9) {  // blue as only a computer can make it
    vec3 a = nd(w * 0.030 + vec2(T * 0.20, T * 0.12)), b = nd(w * vec2(0.055, 0.10) - vec2(T * 0.16, -T * 0.22) + 5.0); vec3 N = normalize(vec3(-(a.yz * 0.55 + b.yz * 0.55), 1.0));
    vec3 k = candy(mix(fC0.rgb, fC1.rgb, 0.6), 0.55) * 0.80; k = mix(k, vec3(0.06, 0.30, 0.80), 0.45 * step(fC1.r, fC1.b));  /* ketchup, coffee and cola keep their color */ return vec4(shade(k, N, 60.0, 0.85) + k * smoothstep(0.55, 0.9, b.x) * 0.35, c.a);
  }
  if (m == 11) { vec3 a = nd(w * 0.05 + vec2(T * 0.12, T * 0.07)), b = nd(w * 0.11 - T * 0.10); float n = a.x * 0.65 + b.x * 0.35; vec3 N = normalize(vec3(-(a.yz + b.yz * 0.6), 1.0)); return vec4(shade(mix(vec3(0.85, 0.10, 0.02), vec3(1.0, 0.82, 0.10), smoothstep(0.30, 0.72, n)), N, 40.0, 0.7), c.a); }
  if (m == 19) {
    if (h.x > 400.0) return vec4(sky(w), 1.0);
    vec3 a = fd(w * 0.05), b = nd(w * vec2(0.02, 0.9)); vec3 N = normalize(vec3(-a.yz * 0.10, 1.0) + vec3(dome(d, 6.0, g).xy, 0.0)); return vec4(shade(vec3(0.40, 0.385, 0.500) * (0.94 + 0.08 * b.x), N, 20.0, 0.10), 1.0);  // the casing of the machine
  }
  if (isGround(m) || bigRock(m, h) || (m == 0 && field)) {  // hills out of a height field, with a second color rubbed into the hollows
    vec3 a = fd(w * 0.0085 + 1.7), b = fd(w * 0.045 + 5.0), e = nd(w * 0.26); vec3 k = candy(mix(fC0.rgb, fC1.rgb, smoothstep(0.35, 0.65, b.x)), m == 16 ? 0.0 : 0.30) * (m == 16 ? 0.92 : 1.05);
    float rust = smoothstep(0.80, 0.62, k.g / max(k.r, 0.01)) * step(k.b, k.g * 0.85); if (m != 16) k = mix(min(sat(k, 1.45), 1.0), sat(k, 0.92) * 0.78, rust);  // rust stays rust, or the hills look like lava
    k = mix(k, k * vec3(1.35, 1.10, 0.45),smoothstep(0.52, 0.72, a.x) * (m == 16 ? 0.0 : 0.55)); vec3 N = normalize(vec3(-(a.yz * 1.15 + b.yz * 0.48 + e.yz * 0.10), 1.0));
    if (m == 16) { vec2 id = floor(w / 74.0), f = w - (id + 0.5) * 74.0 - (vec2(hash(id + 3.0), hash(id + 8.0)) - 0.5) * 34.0; float r = 9.0 + 13.0 * hash(id + 5.0), l = length(f * vec2(0.8, 1.35)); if (hash(id) > 0.35) N = normalize(N + vec3(normalize(f + 0.001) * (smoothstep(r * 0.5, r * 0.9, l) * smoothstep(r * 1.15, r * 0.9, l)) * -0.9 + normalize(f + 0.001) * smoothstep(r * 0.95, r * 1.1, l) * smoothstep(r * 1.4, r * 1.1, l) * 0.5, 0.0)); }
    return vec4(shade(k, N, 12.0, 0.05), c.a);
  }
  if (m == 14) {  // a screen: dark glass with a faint line pattern and a bevel round it
    vec3 k = mix(vec3(0.085, 0.060, 0.215), vec3(0.055, 0.045, 0.145), clamp(q.y * 0.5 + 0.5, 0.0, 1.0)); k += vec3(0.020, 0.018, 0.045) * step(0.5, fract(w.y * 0.25)); if (v < 3.0) { vec2 eg = g; k = shade(vec3(0.42, 0.40, 0.78), normalize(vec3(eg * -0.9, 0.6)), 20.0, 0.2); } return vec4(k, c.a);
  }
  if (m == 20) {  // a frame is one thick lilac pipe
    float x = clamp(v / fPar.y * 2.0 - 1.0, -1.0, 1.0); return vec4(shade(vec3(0.47, 0.46, 0.86), normalize(vec3(-g * x, sqrt(1.0 - x * x) + 0.05)), 26.0, 0.5), 1.0);
  }
  if (m == 24) {  // a glossy plastic key
    float hu = hued(fC0.rgb); vec3 k = mix(vec3(0.40, 0.38, 0.52), candy(fC0.rgb, 1.0) * 0.72, hu); float R = min(s * 0.62, 11.0); vec3 N = normalize(dome(d, R, g) * vec3(0.92, 0.92, 1.0)); N = normalize(N + vec3(q * vec2(0.10, 0.22), 0.0));
    k = shade(k, N, 34.0, 0.65); if (v < 1.2) k *= 0.35; return vec4(k, fC0.a);
  }
  if (m == 25) {  // a slot in the inventory
    float hu = hued(fC0.rgb) * step(0.04, lum(fC0.rgb)); vec3 k = mix(vec3(0.185, 0.085, 0.360), candy(fC0.rgb, 0.9) * 0.46, hu * 0.85); k *= 1.10 - 0.25 * q.y; if (v < 2.2) k = mix(vec3(0.44, 0.42, 0.82), candy(fC1.rgb, 0.8), 0.30) * (q.x + q.y < 0.0 ? 1.05 : 0.70); return vec4(k, fC0.a);
  }
  if (L < 0.12 && min(h.x, h.y) > 60.0 && !isBall(m)) return c;  // a hole that deep has no surface to shine
  // everything solid
  vec3 N = solidN(t, p, h, d, g, s), a = candy(c.rgb, isBall(m) ? 0.75 : 0.32); float gloss = 42.0, spec = 0.62;
  if (t == 8) { a = m == 5 ? mix(vec3(1.0, 0.86, 0.10), vec3(0.95, 0.42, 0.05), clamp(q.y * 0.7 + 0.5, 0.0, 1.0)) : c.rgb; return vec4(shade(a, normalize(dome(d, max(s, 0.8), g)), 20.0, 0.45) * 1.05, c.a); }
  if (m == 28) { a = candy(c.rgb, 0.8); return vec4(min(a * (0.80 + 0.45 * N.z) + vec3(0.8) * pow(max(dot(N, LAMP), 0.0), 30.0), 1.0), c.a); }  // a little bulb, switched on
  if (m == 5) { vec3 k = chrome(N); return vec4(mix(k, k * a * 1.9, 0.55) * (0.70 + 0.45 * max(dot(N, LAMP), 0.0)) + 0.8 * pow(max(reflect(-LAMP, N).z, 0.0), 60.0), c.a); }
  if (m == 3) { vec2 r = p * vec2(0.10, 0.55) + seed * 9.0; float n = noise(r * 0.5), k = fract(length(r + vec2(3.0, 9.0) + n) * 0.8); a = mix(a * 0.55, a * 1.12, smoothstep(0.0, 0.75, k)); gloss = 30.0; spec = 0.35; }  // the wood that came with the program
  if (m == 27 && s > 3.0) { vec2 u = p * clamp(9.0 / s, 0.28, 0.9); vec3 b = nd(u + seed * 5.0 + 3.0); N = normalize(N - vec3(tw(b.yz) * 0.62, 0.0)); }  // knobbly, like a morning star with a cold
  if (m == 8 || m == 15 || m == 12 || m == 4) { vec3 b = fd(p * (m == 15 ? 0.13 : 0.30) + seed * 7.0); N = normalize(N - vec3(tw(b.yz) * (m == 15 ? 0.85 : 0.42), 0.0)); gloss = 16.0; spec = 0.20; if (m == 15 && fFx.w > 0.0) a += fFx.w * vec3(0.8, 0.25, 0.0) * smoothstep(0.04, 0.0, abs(b.x - 0.5)); }
  if (m == 22) a = vec3(0.92, 0.90, 0.80);
  if (s < 1.3) { gloss = 12.0; spec *= 0.35; }
  vec3 f = shade(a, N, gloss, spec); if (isBall(m)) f += a * pow(1.0 - clamp(N.z, 0.0, 1.0), 3.0) * 0.30 + (L < 0.25 ? vec3(0.10, 0.10, 0.17) * pow(1.0 - clamp(N.z, 0.0, 1.0), 1.6) * 2.2 : vec3(0.0));  // black ones keep a lit edge, the road is dark too
  return vec4(f, c.a);
}
