#version 450
// Every shape in the game: a signed distance that is inflated into a lump of clay, iron, wood or stone and lit like a
// prerendered model. One warm lamp at the top left, dim purple light from everywhere else. Premultiplied output.
layout(set = 0, binding = 0) uniform sampler2D fontTex;
layout(push_constant) uniform P { vec4 view; vec4 misc; } pc;
layout(location = 0) in vec2 vP;
layout(location = 1) in vec2 vW;
layout(location = 2) flat in vec4 fHalf;
layout(location = 3) flat in vec4 fPar;
layout(location = 4) flat in vec4 fFx;
layout(location = 5) flat in vec4 fC0;
layout(location = 6) flat in vec4 fC1;
layout(location = 7) flat in vec4 fCo;
layout(location = 8) flat in vec2 fRot;
layout(location = 0) out vec4 o;
layout(constant_id = 0) const int TH = 0;  // which look: 0 is the game's own, the others live in themes.glsl

// integer hash: a float one gave slightly different answers on the two sides of a cell, which showed up as seams in the water
float hash(vec2 p) {
  ivec2 i = ivec2(floor(p + 0.5)); uint n = uint(i.x) * 1597334677u ^ uint(i.y) * 3812015801u;
  n = (n ^ (n >> 15)) * 2246822519u; n = (n ^ (n >> 13)) * 3266489917u; return float((n ^ (n >> 16)) >> 8) / 16777216.0;
}
// noise with its slope, so a texture can be bumpy without sampling it three times: x value, yz slope
vec3 nd(vec2 p) {
  vec2 i = floor(p), f = p - i, u = f * f * (3.0 - 2.0 * f), du = 6.0 * f * (1.0 - f);
  float a = hash(i), b = hash(i + vec2(1, 0)), c = hash(i + vec2(0, 1)), d = hash(i + vec2(1, 1)), k = a - b - c + d;
  return vec3(a + (b - a) * u.x + (c - a) * u.y + k * u.x * u.y, du * (vec2(b - a, c - a) + k * u.yx));
}
float noise(vec2 p) { return nd(p).x; }
vec3 fd(vec2 p) { vec3 a = nd(p), b = nd(p * 2.03 + 7.1), c = nd(p * 4.1 + 3.7); return vec3(a.x * 0.55 + b.x * 0.3 + c.x * 0.15, a.yz * 0.55 + b.yz * 0.61 + c.yz * 0.61); }
float fbm(vec2 p) { return fd(p).x; }

float sdBox(vec2 p, vec2 b, float r) { vec2 q = abs(p) - b + r; return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r; }
float sdEll(vec2 p, vec2 r) { float k0 = length(p / r), k1 = length(p / (r * r)); return k1 < 1e-5 ? -min(r.x, r.y) : k0 * (k0 - 1.0) / k1; }
float sdTri(vec2 p, vec2 q) {  // isosceles, tip up, inside the half-size box
  p.y += q.y; p.x = abs(p.x); vec2 t = vec2(q.x, q.y * 2.0);
  vec2 a = p - t * clamp(dot(p, t) / dot(t, t), 0.0, 1.0);
  vec2 b = p - t * vec2(clamp(p.x / t.x, 0.0, 1.0), 1.0);
  float k = sign(t.y), d = min(dot(a, a), dot(b, b)), s = max(k * (p.x * t.y - p.y * t.x), k * (p.y - t.y));
  return sqrt(d) * sign(s);
}
float sdStar(vec2 p, float r, float n, float m) {
  float an = 3.141593 / n, en = 3.141593 / m;
  vec2 acs = vec2(cos(an), sin(an)), ecs = vec2(cos(en), sin(en));
  float bn = mod(atan(p.x, -p.y), 2.0 * an) - an;
  p = length(p) * vec2(cos(bn), abs(sin(bn)));
  p -= r * acs; p += ecs * clamp(-dot(p, ecs), 0.0, r * acs.y / ecs.y);
  return length(p) * sign(p.x);
}
float sdHeart(vec2 p) {  // tip at the bottom, about 1.1 tall
  p.y = -p.y + 0.55; p.x = abs(p.x);
  if (p.y + p.x > 1.0) return length(p - vec2(0.25, 0.75)) - sqrt(2.0) / 4.0;
  vec2 a = p - vec2(0.0, 1.0), b = p - 0.5 * max(p.x + p.y, 0.0);
  return sqrt(min(dot(a, a), dot(b, b))) * sign(p.x - p.y);
}

float shape(int t, vec2 p, vec2 h, vec4 k) {
  if (t == 0) return sdBox(p, h, min(k.x, min(h.x, h.y)));
  if (t == 1) return sdEll(p, h);
  if (t == 2) return sdTri(p, h);
  if (t == 3) {  // ring or arc: radius h.x, half thickness k.x, half angle k.y around +x
    float a = abs(atan(p.y, p.x));
    if (k.y >= 3.14 || a < k.y) return abs(length(p) - h.x + k.x) - k.x;
    vec2 e = vec2(cos(k.y), sin(k.y)) * (h.x - k.x);
    return length(vec2(p.x, abs(p.y)) - e) - k.x;
  }
  if (t == 4) return sdStar(p, h.x, k.x, k.y);
  if (t == 5) return sdHeart(p / (h.y / 0.55)) * (h.y / 0.55);
  if (t == 6) {  // balloon: an egg that narrows toward the knot
    float f = 1.0 + 0.30 * p.y / h.y + 0.10 * (p.y / h.y) * (p.y / h.y);
    return sdEll(vec2(p.x * f, p.y), h) * 0.9;
  }
  if (t == 7) {  // pie slice, half angle k.y around +x
    float a = k.y; vec2 c = vec2(sin(a), cos(a)); vec2 q = vec2(abs(p.y), p.x);
    float l = length(q) - h.x, m = length(q - c * clamp(dot(q, c), 0.0, h.x));
    return max(l, m * sign(c.y * q.x - c.x * q.y));
  }
  if (t == 8) {  // glyph: k = uv center and uv half size; extra = stroke half width in atlas px
    float px = h.x / (k.z * 1024.0);
    vec2 q = clamp(p, -h + px, h - px); float v = texture(fontTex, k.xy + q / h * k.zw).r;  // never read the neighbour's cell
    if (v < 0.01) return 1e3;  // past the reach of the baked distance
    return ((1.0 - v) * 12.0 - fFx.w) * px + length(p - q);
  }
  if (t == 9) {  // trapezoid: top half width = k.x * h.x
    float w = mix(k.x, 1.0, clamp(p.y / h.y * 0.5 + 0.5, 0.0, 1.0)) * h.x;
    return max(abs(p.y) - h.y, (abs(p.x) - w) * 0.95);
  }
  return sdBox(p, h, 0.0);
}

const vec3 LAMP = vec3(-0.505, -0.615, 0.606);
vec2 toW(vec2 g) { return vec2(g.x * fRot.x - g.y * fRot.y, g.x * fRot.y + g.y * fRot.x); }   // a slope in the shape's own frame, turned to the screen's
vec3 dome(float d, float R, vec2 g) { float k = 1.0 - clamp(-d / R, 0.0, 1.0); return vec3(g * k, sqrt(max(1.0 - k * k, 0.0)) + 0.03); }
vec3 lit(vec3 alb, vec3 N, float gloss, float spec) {
  N = normalize(N); float dif = max(dot(N, LAMP), 0.0);
  vec3 amb = mix(vec3(0.17, 0.12, 0.15), vec3(0.34, 0.31, 0.35), clamp(0.5 - 0.5 * N.y, 0.0, 1.0));
  float rim = pow(1.0 - clamp(N.z, 0.0, 1.0), 2.5) * max(dot(N.xy, vec2(0.77, 0.64)), 0.0);
  vec3 c = alb * (amb + vec3(1.42, 1.27, 1.05) * dif) + (alb + 0.05) * rim * vec3(0.50, 0.30, 0.42);
  return c + vec3(1.0, 0.92, 0.78) * spec * pow(max(dot(N, normalize(LAMP + vec3(0, 0, 1))), 0.0), gloss);
}

vec4 material(int m, float d, vec2 p, vec2 h, vec2 g) {
  vec2 q = p / h, w = vW;
  float T = pc.misc.y, seed = fFx.z;
  vec4 c = mix(fC0, fC1, clamp(q.y * 0.5 + 0.5, 0.0, 1.0));
  if (m == 0) return c;
  float s = min(h.x, h.y); vec3 N = vec3(0, 0, 1);
  if (fHalf.z > 7.5 && fHalf.z < 8.5) s = fFx.w * h.x / (fPar.z * 1024.0) * 1.1;   // for a letter: how thick its strokes are
  if (fHalf.z > 2.5 && fHalf.z < 3.5) s = fPar.x;
  if (m == 7) c = mix(fC0, fC1, smoothstep(0.42, 0.50, abs(fract(q.y * 1.15 + 0.16 * q.x * q.x + 0.1) - 0.5) * 2.0));  // stripes that bend around the balloon
  if (fFx.w > 0.5 && (m == 1 || m == 5 || m == 7 || m == 8) && fHalf.z < 7.5) {  // camouflage: two sizes of blotch, over any skin
    vec2 k = q * 2.1 + seed * 17.0; float n1 = noise(k + 3.0), n2 = noise(k * 1.35 + 11.0);
    c.rgb = mix(c.rgb, vec3(0.40, 0.42, 0.20), smoothstep(0.52, 0.55, n2));
    c.rgb = mix(c.rgb, vec3(0.12, 0.17, 0.09), smoothstep(0.56, 0.59, n1));
  }
  if (m == 1 || m == 7) {  // stretched skin: a tight ball, wet highlight, grime toward the bottom
    N = dome(d, s, g); vec3 n = fd(p * 0.16 + seed * 13.0); N.xy -= toW(n.yz) * 0.10;
    c.rgb *= mix(0.72, 1.06, smoothstep(0.25, 0.60, n.x));
    c.rgb = lit(c.rgb, N, 38.0, 0.62) + c.rgb * pow(max(dot(normalize(N), LAMP), 0.0), 6.0) * 0.25;
  } else if (m == 2) {  // painted iron: bevelled, scratched, the paint gone along the edges
    float bw = clamp(s * 0.55, 0.8, 5.0); N = dome(d, bw, g); vec3 n = fd(p * 0.35 + seed * 9.0 + 3.0); N.xy -= toW(n.yz) * 0.22;
    float worn = smoothstep(0.50, 0.66, n.x + 0.22 * clamp(1.0 + d / bw, 0.0, 1.0));
    c.rgb = mix(c.rgb, c.rgb * 0.42 + vec3(0.07, 0.05, 0.04), worn * 0.62);
    c.rgb = lit(c.rgb, N, 22.0, 0.30 * (1.0 - worn * 0.6));
  } else if (m == 3) {  // old wood: grain you could catch a nail on
    vec3 n = nd(vec2(p.x * 0.045 + seed * 7.0, p.y * 0.62 + seed * 3.0)); float r = n.x * 17.0 + p.y * 0.22, gr = sin(r);
    N = dome(d, clamp(s * 0.6, 0.8, 4.0), g); N.xy -= toW(vec2(0.0, cos(r) * 0.42)) + toW(nd(p * vec2(0.12, 0.9)).yz) * 0.10;
    c.rgb *= 0.74 + 0.20 * gr + 0.26 * noise(p * vec2(0.07, 0.5) + 5.0); c.rgb = lit(c.rgb, N, 12.0, 0.08);
  } else if (m == 4) {  // hair, kneaded out of clay
    N = dome(d, s, g); vec3 a = nd(p * vec2(0.95, 0.60) + seed * 31.0), b = nd(p * 0.27 + seed * 5.0 + 9.0);
    N.xy -= toW(a.yz) * 0.34 + toW(b.yz) * 0.20; c.rgb *= 0.66 + 0.42 * a.x + 0.16 * b.x; c.rgb = lit(c.rgb, N, 8.0, 0.05);
  } else if (m == 5) {  // bare metal: reflects a dark room with one lamp, rust in the pits
    N = dome(d, max(s * 0.75, 0.8), g); vec3 n = fd(p * 0.22 + seed * 11.0 + 1.0); N.xy -= toW(n.yz) * 0.24; vec3 M = normalize(N);
    float e = 0.5 + 0.5 * sin((M.x * 0.9 + M.y * 1.5) * 3.3 + 2.6 + n.x * 1.2), pit = smoothstep(0.58, 0.70, n.x);
    vec3 a = mix(c.rgb, vec3(0.26, 0.13, 0.07), pit * 0.65);
    c.rgb = lit(a * (0.42 + 0.75 * e * e), N, 46.0, 0.85 * (1.0 - pit));
  } else if (m == 6) {  // glow, fades to nothing at the rim
    float r = length(q); c = fC0; c.a *= pow(clamp(1.0 - r, 0.0, 1.0), 1.6);
  } else if (m == 8) {  // fired clay: dull, dented, thumb marks
    N = dome(d, s, g); vec3 a = fd(p * 0.17 + seed * 6.0), b = nd(p * 0.7); N.xy -= toW(a.yz) * 0.34 + toW(b.yz) * 0.12;
    c.rgb *= 0.68 + 0.50 * a.x + 0.10 * b.x; c.rgb = lit(c.rgb, N, 9.0, 0.10);
  } else if (m == 9) {  // black water with slow ripples
    vec3 a = nd(w * 0.035 + vec2(T * 0.16, T * 0.10)), b = nd(w * 0.080 - vec2(T * 0.14, -T * 0.19) + 5.0), e = nd(w * 0.19 + T * 0.2);
    N.xy = -(a.yz * 0.30 + b.yz * 0.26 + e.yz * 0.14); c = mix(fC0, fC1, fbm(w * 0.012 + 3.0));
    c.rgb = lit(c.rgb, N, 60.0, 0.55); c.rgb += c.rgb * smoothstep(0.55, 0.9, a.x) * 0.4; if (fFx.w < 0.5) c.rgb *= mix(0.45, 1.0, smoothstep(0.0, 14.0, -d));
  } else if (m == 10) {  // trampled turf, mud showing through
    vec3 a = fd(w * 0.016), b = nd(w * vec2(0.55, 0.30)), e = nd(w * vec2(1.1, 0.42) + 3.0);
    c = mix(fC0, fC1, smoothstep(0.32, 0.68, a.x)); N.xy = -(a.yz * 0.25 + b.yz * 0.28 + e.yz * 0.30);
    float mud = smoothstep(0.55, 0.70, fbm(w * 0.028 + 31.0)); c.rgb = mix(c.rgb, vec3(0.20, 0.145, 0.10), mud * 0.75);
    c.rgb *= 0.68 + 0.30 * b.x + 0.34 * e.x; c.rgb = lit(c.rgb, N, 6.0, 0.0);
  } else if (m == 11) {  // lava under a broken crust
    float a = abs(noise(w * 0.030 + vec2(T * 0.10, T * 0.06)) - 0.5), b = abs(noise(w * 0.055 - T * 0.08 + 5.0) - 0.5);
    float k = smoothstep(0.16, 0.0, a) * 0.8 + smoothstep(0.10, 0.0, b) * 0.4; vec3 n = fd(w * 0.06);
    vec3 crust = lit(vec3(0.16, 0.10, 0.09), vec3(-n.yz * 0.8, 1.0), 10.0, 0.0);
    c = vec4(mix(mix(crust, fC0.rgb, smoothstep(0.02, 0.35, k)), fC1.rgb, smoothstep(0.35, 0.95, k)), fC0.a); c.rgb *= mix(0.45, 1.0, smoothstep(0.0, 9.0, -d));
  } else if (m == 12) {  // leaves, thick and dusty
    N = dome(d, s, g); vec3 a = nd(p * 0.23 + seed * 9.0), b = nd(p * 0.62); N.xy -= toW(a.yz) * 0.55 + toW(b.yz) * 0.30;
    c.rgb *= 0.58 + 0.50 * a.x + 0.20 * b.x; c.rgb = lit(c.rgb, N, 14.0, 0.10);
  } else if (m == 13) {  // sand, rippled by the wind
    vec3 a = fd(w * 0.012); float r = w.y * 0.30 + a.x * 15.0; N.xy = vec2(0.0, -cos(r) * 0.20) - a.yz * 0.22 - nd(w * 0.6).yz * 0.16;
    c = mix(fC0, fC1, a.x); c.rgb *= 0.86 + 0.18 * noise(w * 0.09 + 4.0); float n = hash(floor(w * 0.5)); c.rgb *= 1.0 + (step(0.975, n) - step(n, 0.03)) * 0.25; c.rgb = lit(c.rgb, N, 6.0, 0.0);
  } else if (m == 14) {  // parchment; the extra value burns the edges ragged
    vec3 a = fd(w * 0.020 + 2.0), b = nd(w * vec2(0.35, 0.55)); c.rgb *= 0.80 + 0.26 * a.x + 0.10 * b.x;
    c.rgb = mix(c.rgb, c.rgb * vec3(0.72, 0.58, 0.42), smoothstep(0.56, 0.72, fbm(w * 0.011 + 17.0)) * 0.55);
    c.rgb *= 1.0 + dot(-(a.yz * 0.10 + b.yz * 0.10), LAMP.xy);
    if (fFx.w > 0.05) { float e = -d - (9.0 * fbm(w * 0.075 + 5.0) + 2.0 * b.x) * fFx.w + 1.0;   // the value is how deep the burn goes
      c.rgb *= mix(vec3(0.38, 0.22, 0.12), vec3(1.0), smoothstep(0.0, 15.0 * fFx.w, e)); c.rgb *= smoothstep(-0.8, 2.6, e); c.a *= smoothstep(-2.6, -1.0, e); }
  } else if (m == 15) {  // rock; the extra value lets the cracks glow
    vec3 a = fd(w * 0.026), b = fd(w * 0.115 + 8.0); c = mix(fC0, fC1, a.x);
    vec3 cr = nd(w * 0.021 + 9.0); float k = abs(cr.x - 0.5);
    N = dome(d, min(s * 0.7, 9.0), g); N.xy -= a.yz * 0.75 + b.yz * 0.62 + sign(cr.x - 0.5) * cr.yz * smoothstep(0.035, 0.0, k) * 0.7;
    c.rgb *= (0.70 + 0.50 * b.x) * mix(0.42, 1.0, smoothstep(0.0, 0.022, k)); c.rgb = lit(c.rgb, N, 9.0, 0.06);
    c.rgb += fFx.w * vec3(0.95, 0.30, 0.04) * smoothstep(0.018, 0.0, k) * smoothstep(0.44, 0.62, fbm(w * 0.005 + 4.0));
  } else if (m == 16) {  // old snow, ash blown over it
    vec3 a = fd(w * 0.014), b = nd(w * 0.30); c = mix(fC0, fC1, smoothstep(0.3, 0.7, a.x)); N = d < 0.0 ? dome(d, min(s * 0.5, 7.0), g) : N; N.xy -= a.yz * 0.36 + b.yz * 0.16;
    c.rgb = mix(c.rgb, c.rgb * vec3(0.60, 0.58, 0.62), smoothstep(0.52, 0.70, fbm(w * 0.030 + 13.0)) * 0.6); c.rgb = lit(c.rgb, N, 20.0, 0.10);
  } else if (m == 17) {  // flagstones, chipped and mossy
    float row = floor(w.y / 30.0); vec2 v = vec2(w.x + mod(row, 2.0) * 21.0, w.y) / vec2(42.0, 30.0), id = floor(v), f = fract(v);
    vec2 u = (f - 0.5) * vec2(42.0, 30.0); vec3 a = fd(w * 0.10 + hash(id) * 40.0); float e = sdBox(u, vec2(19.8, 13.8), 3.0) + a.x * 3.0 - 1.2;
    vec2 eg = abs(u.x) - 19.8 > abs(u.y) - 13.8 ? vec2(sign(u.x), 0.0) : vec2(0.0, sign(u.y)); float k = clamp(1.0 + e / 3.0, 0.0, 1.0);
    N.xy = eg * k * 0.95 - a.yz * 0.42 + (vec2(hash(id + 3.0), hash(id + 9.0)) - 0.5) * 0.22; c = mix(fC0, fC1, hash(id)); c.rgb *= 0.74 + 0.44 * a.x;
    c.rgb = mix(c.rgb, vec3(0.20, 0.27, 0.13), smoothstep(0.52, 0.72, fbm(w * 0.03 + 6.0)) * 0.70); c.rgb = lit(c.rgb, N, 14.0, 0.07) * mix(1.0, 0.22, smoothstep(-0.8, 0.9, e));
  } else if (m == 18) {  // dirt road: ruts and stones
    vec3 a = fd(w * 0.045), b = fd(w * 0.21 + 3.0); c = mix(fC0, fC1, a.x); N.xy = -(a.yz * 0.40 + b.yz * 0.42);
    vec2 id = floor(w / 11.0), f = w - (id + 0.5) * 11.0 - (vec2(hash(id + 7.0), hash(id + 19.0)) - 0.5) * 6.0; float r = 1.0 + 2.4 * hash(id + 2.0), l = length(f);
    if (hash(id) > 0.60 && l < r) { N = vec3(f / r, 0.45); c.rgb *= 1.12; } else if (hash(id) > 0.60) c.rgb *= mix(0.62, 1.0, smoothstep(0.0, 1.8, length(f - 0.7) - r));
    c.rgb *= 0.74 + 0.44 * b.x; c.rgb = lit(c.rgb, N, 8.0, 0.03);
  } else if (m == 19) {  // the slab behind the sidebar and the menus: rough hewn, nearly black
    vec3 a = fd(w * 0.030 + 40.0), b = fd(w * 0.095 + 11.0); c = mix(fC0, fC1, a.x); N = dome(d, 5.0, g); N.xy -= a.yz * 0.85 + b.yz * 0.80; c.rgb *= 0.62 + 0.60 * b.x; c.rgb = lit(c.rgb, N, 14.0, 0.09);
  } else if (m == 20) {  // carved stone frame: two braided bands, a groove, then a thin gilt strip. par.y = its width
    float W = fPar.y, v = -d; bool side = abs(p.x) - h.x > abs(p.y) - h.y; float u = side ? p.y : p.x; vec2 out2 = side ? vec2(sign(p.x), 0.0) : vec2(0.0, sign(p.y)), al = side ? vec2(0.0, 1.0) : vec2(1.0, 0.0);
    vec3 n = fd(w * 0.16 + 3.0); float gilt = 1.6 + W * 0.10, bw = W - gilt - 1.2, mid = bw * 0.5, A = bw * 0.20, R = bw * 0.17, fr = 3.141593 / (bw * 1.25);
    c.rgb *= 0.78; N.xy = out2 * (smoothstep(1.6, 0.0, v) - smoothstep(bw - 1.4, bw, v)) * 0.9;
    for (int i = 0; i < 2; i++) { float ph = u * fr + (i == 0 ? 0.0 : 3.141593), cv = mid + A * sin(ph), x = (v - cv) / R; float over = cos(ph * 1.0) * (i == 0 ? 1.0 : 1.0);
      if (abs(x) < 1.0 && (i == 0 || over > 0.0 || abs((v - mid - A * sin(u * fr)) / R) >= 1.0)) { N = vec3(-out2 * x * 0.95 - al * 0.25 * cos(ph), sqrt(1.0 - x * x * 0.9)); c.rgb = fC0.rgb * 1.22; }
      else if (abs(x) < 1.7) c.rgb *= 0.70; }
    c.rgb *= 0.74 + 0.46 * n.x; N.xy -= n.yz * 0.40;
    if (v > bw && v < bw + 1.2) c.rgb *= 0.12; float gx = (v - bw - 1.2) / gilt * 2.0 - 1.0;
    if (v >= bw + 1.2) { c.rgb = fC1.rgb * (0.75 + 0.5 * n.x); N = vec3(-out2 * clamp(gx, -1.0, 1.0) * 0.9, 0.5); N.xy -= n.yz * 0.3; }
    c.rgb = lit(c.rgb, N, 24.0, v >= bw + 1.2 ? 0.45 : 0.08);
  } else if (m == 21) {  // smoke: a ball of murk with holes in it
    float r = length(q); vec3 a = fd(p * 0.075 + seed * 7.0 + vec2(0.0, T * 0.35)); c = fC0; c.rgb *= 0.65 + 0.65 * a.x + 0.35 * clamp(-dot(q, vec2(0.6, 0.7)), -0.6, 0.8); c.a *= smoothstep(1.0, 0.25, r + (a.x - 0.5) * 0.9);
  } else if (m == 22) {  // bone; below the line at height seed it is soaked in blood
    N = dome(d, s * 0.95, g); vec3 a = fd(p * 0.20 + 4.0), b = nd(p * 0.8); N.xy -= toW(a.yz) * 0.26 + toW(b.yz) * 0.10; bool wet = fFx.w > 0.5 && w.y > seed + sin(w.x * 0.45 + T * 2.0) * 0.6;
    c.rgb *= 0.70 + 0.44 * a.x + 0.08 * b.x; if (wet) c.rgb = vec3(0.60, 0.05, 0.05) * (0.7 + 0.5 * a.x); c.rgb = lit(c.rgb, N, wet ? 40.0 : 12.0, wet ? 0.6 : 0.14);
  } else if (m == 23) {  // darkness gathering at the edges
    vec2 k = q * q; c = fC0; c.a *= smoothstep(0.45, 1.9, dot(k, k) + k.x * k.y * 1.4);
  } else if (m == 24) {  // button: rusty bronze frame around a stone face; colors are the face and the frame
    vec3 a = fd(w * 0.11 + 2.0), b = nd(w * 0.45); float v = -d, B = clamp(s * 0.26, 2.6, 4.6);
    if (v < B) { float x = v / B * 2.0 - 1.0; N = vec3(-g * x * 0.9, 0.5); N = vec3(g * -x * 0.95, sqrt(max(1.0 - x * x * 0.85, 0.05))); N.xy -= a.yz * 0.35 + b.yz * 0.18; c.rgb = fC1.rgb * (0.62 + 0.62 * a.x); c.rgb = lit(c.rgb, N, 26.0, 0.42); }
    else { N.xy = -(a.yz * 0.62 + b.yz * 0.22); c.rgb = lit(fC0.rgb * (0.60 + 0.62 * a.x), N, 14.0, 0.07) * mix(0.18, 1.0, smoothstep(0.6, 4.2, v - B)); }
    c.a = fC0.a;
  } else if (m == 25) {  // a niche in the wall, lined with colored cloth
    float v = -d; vec3 a = fd(w * 0.13 + 6.0); if (v < 3.0) { N = vec3(-g * (v / 1.5 - 1.0) * 0.9, 0.5); N.xy -= a.yz * 0.5; c.rgb = lit(fC1.rgb * (0.7 + 0.6 * a.x), N, 16.0, 0.10); }
    else { float r = length(q * vec2(0.9, 0.95) + vec2(0.0, 0.12)); c.rgb = fC0.rgb * (0.25 + 1.0 * smoothstep(1.05, 0.05, r)) * (0.82 + 0.36 * noise(w * vec2(0.9, 0.5))); c.rgb *= smoothstep(1.5, 6.0, v) * 0.85 + 0.15; }
    c.a = fC0.a;
  }
  return c;
}

#include "themes.glsl"

void main() {
  int t = int(fHalf.z + 0.5), m = int(fHalf.w + 0.5);
  float aa = pc.misc.x;
  float d = shape(t, vP, fHalf.xy, fPar);
  vec2 g = vec2(dFdx(d), dFdy(d)); g = dot(g, g) > 1e-9 ? normalize(g) : vec2(0.0);
  float cover = fFx.y > 0.0 ? 1.0 - smoothstep(-fFx.y, fFx.y, d) : clamp(0.5 - d / aa, 0.0, 1.0);
  vec4 c; if (TH == 0) c = material(m, d, vP, fHalf.xy, g); else c = themed(m, t, d, vP, fHalf.xy, g);
  c.rgb = clamp(c.rgb, 0.0, 1.0);
  vec4 f = vec4(c.rgb * c.a, c.a) * cover;
  if (TH == NIGHT && m == 6) { if (max(f.r, max(f.g, f.b)) < 0.002) discard; o = vec4(f.rgb, 0.0); return; }
  if (TH != 0 && fFx.x > 0.0) {  // every theme has its own line around things
    float ow = fFx.x, oc, big = min(min(fHalf.x, fHalf.y) * 0.22, 1.0); vec3 ink = fCo.rgb;
    if (t == 8) oc = clamp(0.5 - (d - ow * 0.8) / aa, 0.0, 1.0);
    else {
      vec2 off = vec2(ow * 0.9, ow * 1.35), lo = vec2(off.x * fRot.x + off.y * fRot.y, -off.x * fRot.y + off.y * fRot.x);
      float thrown = shape(t, vP - lo, fHalf.xy, fPar), under = shape(t, vP - lo * 0.45, fHalf.xy, fPar);
      if (TH == WOODCUT) { oc = max(clamp(0.5 - (d - ow * 0.62) / aa, 0.0, 1.0), clamp(0.5 - (under - ow * 0.62) / aa, 0.0, 1.0)); ink = INKC; }
      else if (TH == GLASS) { oc = clamp(0.5 - (d - ow * 1.05) / aa, 0.0, 1.0); ink = lead(d / (ow * 0.55) - 1.0); }
      else if (TH == NIGHT) oc = max(clamp(0.5 - (d - ow * 0.30) / aa, 0.0, 1.0) * 0.85, (1.0 - smoothstep(-ow * 0.8, ow * 1.9, thrown)) * 0.55);
      else if (TH == FELT) { oc = (1.0 - smoothstep(-ow * 0.8, ow * 2.0, thrown)) * 0.62; ink = vec3(0.07, 0.04, 0.06); }
      else if (TH == MOSAIC) { oc = max(clamp(0.5 - (d - ow * 0.85) / aa, 0.0, 1.0), (1.0 - smoothstep(-ow * 0.8, ow * 1.7, thrown)) * 0.55); ink = vec3(0.030, 0.026, 0.036); }
      else if (TH == ENAMEL) { oc = max(clamp(0.5 - (d - ow * 0.95) / aa, 0.0, 1.0), (1.0 - smoothstep(-ow * 0.8, ow * 1.9, thrown)) * 0.55); ink = mix(goldc(0.95 - 0.75 * abs(d / ow * 2.0 - 0.7)), vec3(0.02), smoothstep(ow * 0.80, ow * 0.95, d)); }
      else if (TH == UV) { oc = clamp(0.5 - (d - ow * 0.90) / aa, 0.0, 1.0); ink = vec3(0.008, 0.0, 0.02); }
      else if (TH == GEMS) { oc = max(clamp(0.5 - (d - ow * 0.55) / aa, 0.0, 1.0), (1.0 - smoothstep(-ow * 0.8, ow * 1.9, thrown)) * 0.62); ink = vec3(0.02, 0.012, 0.035); }
      else if (TH == PAPER) { oc = max((1.0 - smoothstep(-ow * 0.4, ow * 1.1, d)) * 0.42, (1.0 - smoothstep(-ow * 1.4, ow * 2.4, thrown)) * 0.62); ink = vec3(0.030, 0.022, 0.040); }  // no drawn line, only the shadow one sheet throws on the next
      else if (TH == PLAST) { oc = max(clamp(0.5 - (d - ow * 0.30) / aa, 0.0, 1.0) * 0.85, (1.0 - smoothstep(-ow * 0.3, ow * 0.9, shape(t, vP - lo * 1.35, fHalf.xy, fPar))) * 0.55); ink = vec3(0.01, 0.0, 0.03); }  // a hard computer shadow
      else { oc = max(clamp(0.5 - (d - ow * 0.85) / aa, 0.0, 1.0), clamp(0.5 - (under - ow * 0.95) / aa, 0.0, 1.0)); ink = BLK; }
    }
    oc *= (1.0 - cover) * fCo.a; f += vec4(ink * oc, oc);
  }
  if (TH == 0 && fFx.x > 0.0) {  // a thin dark crevice around the shape, and the shadow it throws on whatever is behind it
    float ow = fFx.x, oc;
    if (t == 8) oc = clamp(0.5 - (d - ow * 0.8) / aa, 0.0, 1.0);
    else { vec2 off = vec2(ow * 0.9, ow * 1.35), lo = vec2(off.x * fRot.x + off.y * fRot.y, -off.x * fRot.y + off.y * fRot.x);
      oc = max(clamp(0.5 - (d - ow * 0.38) / aa, 0.0, 1.0) * 0.92, (1.0 - smoothstep(-ow * 0.8, ow * 1.7, shape(t, vP - lo, fHalf.xy, fPar))) * 0.62); }
    oc *= (1.0 - cover) * fCo.a; f += vec4(fCo.rgb * oc, oc);
  }
  if (f.a < 0.002) discard;
  o = f;
}
