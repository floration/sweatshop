// grain.glsl - what one big grain looks like up close. Shared by the box and the buttons.
// g: kind, q: -1..1 across the grain, a: how it is turned, sd: its own random number, K: absorption, L: surface, temp: heat
vec4 grainLook(int g, vec2 q, float a, float sd, vec3 K, vec4 L, float temp, float extra) {
  float c = cos(a), s = sin(a), r2 = dot(q, q), th = atan(q.y, q.x), d; vec3 n, o; vec3 bg = vec3(0.80, 0.76, 0.72);
  #define TURN(v) vec3(c * (v).x - s * (v).y, s * (v).x + c * (v).y, (v).z)
  #define EDGE(d) smoothstep(0.5, -0.5, (d) / max(fwidth(d), 1e-4))
  if (g == 4) { d = sqrt(r2) - 0.95; n = vec3(q, sqrt(max(1.0 - r2, 0.02))); if (L.y > 0.6) { n.xy += 0.18 * vec2(sin(q.x * 13.0 + sd * 40.0), sin(q.y * 12.0 + sd * 70.0)); K += 0.05; } n = normalize(TURN(n)); o = shade(n, K, L, 1.3, 0.5, 0.0, bg, 0.55 + 0.45 * smoothstep(-0.9, 0.6, n.y)); return vec4(o, EDGE(d)); }
  if (g == 7) { // a cut stone: a flat table, slanted sides, and light bouncing around inside
    float sec = 1.0472, k = floor(th / sec + 0.5) * sec; vec2 e = vec2(cos(k), sin(k)); float m = dot(q, e); d = m - 0.86; float t = step(m, 0.44); float k2 = floor(th / sec) * sec + sec * 0.5; vec2 e2 = vec2(cos(k2), sin(k2));
    n = normalize(TURN(mix(vec3(e * 0.85, 0.75), vec3((h1(sd * 3.0) - 0.5) * 0.3, (h1(sd * 5.0) - 0.5) * 0.3, 1.0), t))); vec3 in_ = normalize(TURN(vec3(e2 * (0.5 + 0.5 * t), 0.7))); vec3 base = exp(-K);
    o = base * (0.22 + 0.55 * env(reflect(vec3(0.0, 0.0, -1.0), in_), 0.10)) + env(reflect(vec3(0.0, 0.0, -1.0), n), 0.02) * (0.10 + 0.12 * base); return vec4(o, EDGE(d)); }
  if (g == 8) { const float asp = 2.8; vec2 p = q * vec2(asp, 1.0); float x = max(abs(p.x) - (asp - 1.0), 0.0); vec2 v = vec2(x * sign(p.x), p.y); d = length(v) - 0.92; n = normalize(TURN(vec3(v, sqrt(max(1.0 - dot(v, v), 0.03))))); o = shade(n, K, L, 1.0, 0.5, 0.0, bg, 0.9); return vec4(o, EDGE(d)); }
  if (g == 9) { d = max(abs(q.x), abs(q.y)) - 0.9; n = normalize(TURN(vec3(0.12 * q.x, sin(extra) * 0.8, 0.9))); o = shade(n, K, L, 1.0, 0.5, 0.0, bg, 1.0) * (cos(extra) < 0.0 ? 0.78 : 1.0); return vec4(o, EDGE(d)); }
  if (g == 10) { float R = 0.86 + 0.07 * sin(th * 3.0 + sd * 40.0) + 0.05 * sin(th * 5.0 + sd * 97.0) - 0.05 * abs(sin(th * 2.0 + sd * 13.0)); d = sqrt(r2) - R; vec2 v = q / R; float z = min(dot(v, v), 0.98); float chip = L.y > 0.45 ? 1.0 : 2.4; vec2 b = vec2(sin(q.x * 4.0 + sd * 31.0 + 2.0 * q.y), sin(q.y * 5.0 + sd * 57.0 - q.x)); n = normalize(TURN(vec3(v * 0.9 + 0.16 * chip * b, sqrt(1.0 - z)))); vec3 kk = K - log(0.72 + 0.55 * h1(sd * 7.0));
    o = shade(n, kk, L, 1.0, 0.5, 0.0, bg, 0.9); o *= 0.92 + 0.12 * sin(q.x * 17.0 + sd * 9.0) * sin(q.y * 19.0 + sd * 21.0); if (temp > 0.12) { // embers: glowing through cracks and from the inside, ash gray crust, each one breathing on its own
      float w1 = sin(q.x * 1.9 + sd * 50.0 + 1.2 * sin(q.y * 1.7 + sd * 23.0)), cr = smoothstep(-0.7, 0.9, w1), br = 0.7 + 0.3 * sin(U.grav.w * 1.7 + sd * 80.0), on = smoothstep(0.12, 0.6, temp), gl = on * br * cr * (0.25 + 0.75 * fract(sd * 17.0));
      o = o * (1.0 - 0.5 * on) + vec3(1.35, 0.11, 0.0) * gl + vec3(0.5, 0.55, 0.05) * gl * gl * gl; } return vec4(o, EDGE(d)); }
  if (g == 11) { float w = mix(0.50, 0.90, smoothstep(-0.95, 0.35, q.y)); vec2 v = vec2(q.x / w, q.y / 0.94); d = (length(v) - 0.97) * w; n = normalize(TURN(vec3(v * 0.9, sqrt(max(1.0 - dot(v, v), 0.03))))); vec3 kk = mix(vec3(0.05, 0.16, 0.6), K, smoothstep(-0.75, -0.35, q.y)); kk = mix(kk, vec3(0.6, 1.8, 3.5), smoothstep(0.15, 0.6, temp) * 0.7); o = shade(n, kk, L, 1.0, 0.5, 0.0, bg, 0.9); return vec4(o, EDGE(d)); }
  if (g == 12) { float best = -1.0; vec2 bc = vec2(0.0); d = 9.0; for (int i = 0; i < 5; i++) { float h = h1(sd * 11.0 + float(i) * 3.7), t = float(i) * 1.2566 + h * 0.9 + sd * 6.0; vec2 ce = i == 4 ? vec2(0.05, 0.0) : vec2(cos(t), sin(t)) * (0.40 + 0.10 * h); float R = 0.40 + 0.12 * h; vec2 v = q - ce; float z = R * R - dot(v, v), zz = z > 0.0 ? sqrt(z) + 0.12 * h : -1.0; d = min(d, length(v) - R); if (zz > best) { best = zz; bc = v / R; } }
    n = normalize(TURN(vec3(bc * 0.95, sqrt(max(1.0 - dot(bc, bc), 0.05))))); vec3 kk = mix(K + vec3(0.25, 0.9, 2.2), K, smoothstep(0.05, 0.42, best)); o = shade(n, kk, L, 1.0, 0.5, 0.0, bg, 0.55 + 0.45 * smoothstep(0.0, 0.5, best)); return vec4(o, EDGE(d)); }
  return vec4(exp(-K), EDGE(sqrt(r2) - 0.95));
}
