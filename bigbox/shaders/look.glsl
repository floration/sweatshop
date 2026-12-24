// look.glsl - light. A small photo studio wrapped around the box, and how each surface answers it.
float sq(float x) { return x * x; }
float win(vec2 q, vec2 c, vec2 h, float s) { vec2 d = abs(q - c) - h; return smoothstep(s, -s, d.x) * smoothstep(s, -s, d.y); }
vec3 env(vec3 r, float rough) {
  vec2 q = r.xy / (1.02 + r.z); float s = 0.02 + rough * 0.7, dim = 1.0 / (1.0 + rough * 5.0);
  vec3 c = mix(vec3(0.24, 0.20, 0.22), vec3(0.80, 0.86, 0.96), smoothstep(-0.7, 0.7, r.y)); c *= mix(1.0, 0.22, exp(-sq((r.y + 0.42) / (0.20 + rough)))); c += vec3(0.30, 0.22, 0.17) * smoothstep(-0.2, -0.9, r.y);
  c += vec3(1.0, 0.98, 0.94) * 5.5 * dim * win(q, vec2(-0.42, 0.52), vec2(0.27, 0.17), s) * mix(1.0 - 0.8 * win(q, vec2(-0.42, 0.52), vec2(0.012, 0.3), 0.012), 1.0, min(1.0, rough * 6.0));
  c += vec3(0.80, 0.90, 1.0) * 2.6 * dim * win(q, vec2(0.72, 0.05), vec2(0.05, 0.48), s); c += vec3(1.0, 0.75, 0.6) * 1.1 * dim * win(q, vec2(0.1, -0.9), vec2(0.6, 0.06), s + 0.05); return c;
}
vec3 rainbow(float t) { return 0.5 + 0.5 * cos(6.28318 * (t + vec3(0.0, 0.33, 0.67))); }
vec3 heat(float t) { t = clamp(t, 0.0, 1.0); return vec3(0.85, 0.055, 0.004) * smoothstep(0.12, 0.6, t) + vec3(0.35, 0.36, 0.018) * smoothstep(0.55, 1.05, t); }
// n: surface normal, K: absorption, L: metal rough opacity pearl, th: thickness, bg: what is seen through it
vec3 shade(vec3 n, vec3 K, vec4 L, float th, float z, float temp, vec3 bg, float ao) {
  const vec3 key = normalize(vec3(-0.45, 0.70, 0.62)); vec3 r = reflect(vec3(0.0, 0.0, -1.0), n), base = exp(-K); float f = pow(1.0 - clamp(n.z, 0.0, 1.0), 4.0), fr = 0.045 + 0.60 * f * (1.0 - 0.7 * L.y);
  float dif = clamp(dot(n, key) * 0.62 + 0.38, 0.0, 1.0); vec3 lit = base * (0.40 * ao + 0.85 * dif) * mix(vec3(1.0), vec3(1.05, 1.0, 0.94), dif);
  vec3 tr = exp(-K * th), back = 0.55 + 0.75 * vec3(clamp(-dot(n.xy, normalize(key.xy)) * 0.9 + 0.35, 0.0, 1.0)); vec3 clear = bg * tr * mix(1.0, 0.86, f) + base * back * (1.0 - tr) * 0.34; vec3 c = mix(clear, lit, L.z);
  if (L.w > 0.001) { vec3 ir = rainbow(n.z * 1.3 + z * 1.6 + n.x * 0.35); c = mix(c, c * (0.62 + 0.75 * ir) + 0.10 * ir, L.w); }
  vec3 e = env(r, L.y); c = c * (1.0 - fr) + e * fr * mix(1.0, 1.35, L.w); vec3 me = e * mix(base, vec3(1.0), f) * mix(0.55, 1.0, ao); c = mix(c, me, L.x);
  float gl = smoothstep(0.1, 0.5, temp); return c * (1.0 - 0.6 * gl * L.z) + heat(temp + (z - 0.5) * 0.5) * (0.55 + 0.9 * z) * L.z;
}
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
