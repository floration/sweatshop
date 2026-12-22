#version 450
// Every shape in the game: a signed distance, a material, one light from the top left. Premultiplied output.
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
layout(location = 0) out vec4 o;

// integer hash: a float one gave slightly different answers on the two sides of a cell, which showed up as seams in the water
float hash(vec2 p) {
  ivec2 i = ivec2(floor(p + 0.5)); uint n = uint(i.x) * 1597334677u ^ uint(i.y) * 3812015801u;
  n = (n ^ (n >> 15)) * 2246822519u; n = (n ^ (n >> 13)) * 3266489917u; return float((n ^ (n >> 16)) >> 8) / 16777216.0;
}
float noise(vec2 p) {
  vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { return noise(p) * 0.55 + noise(p * 2.03 + 7.1) * 0.3 + noise(p * 4.1 + 3.7) * 0.15; }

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

float caustic(vec2 p, float t) {
  vec2 q = p + vec2(noise(p * 1.3 + t * 0.25), noise(p * 1.3 + 9.0 - t * 0.22)) * 1.6;
  float a = abs(noise(q + t * 0.12) - 0.5), b = abs(noise(q * 1.7 - t * 0.15 + 4.0) - 0.5);
  return smoothstep(0.12, 0.0, a) * 0.6 + smoothstep(0.10, 0.0, b) * 0.4;
}

vec4 material(int m, float d, vec2 p, vec2 h, vec2 g) {
  vec2 q = p / h, w = vW;
  float T = pc.misc.y, seed = fFx.z;
  vec4 c = mix(fC0, fC1, clamp(q.y * 0.5 + 0.5, 0.0, 1.0));
  float s = min(h.x, h.y);
  float lit = dot(g, normalize(vec2(-0.6, -0.8)));
  if (m == 1) {  // rubber: soft ball, bright rim on the far side, one window highlight
    float e = clamp(-d / s, 0.0, 1.0), edge = (1.0 - e) * (1.0 - e);
    c.rgb *= 1.0 + lit * edge * 0.30;
    c.rgb = mix(c.rgb, c.rgb * c.rgb * 0.75, edge * max(-lit, 0.0) * 0.7);
    c.rgb += fC0.rgb * pow(1.0 - e, 4.0) * max(-lit, 0.0) * 0.35;
    vec2 hp = (q - vec2(-0.36, -0.42)) * mat2(0.80, -0.6, 0.6, 0.80);
    c.rgb = mix(c.rgb, vec3(1.0), smoothstep(1.0, 0.55, length(hp / vec2(0.15, 0.27))) * 0.80);
  } else if (m == 2) {  // moulded plastic: bevelled edge
    float bw = clamp(s * 0.35, 1.0, 5.0), e = clamp(1.0 + d / bw, 0.0, 1.0);
    c.rgb = mix(c.rgb, lit > 0.0 ? vec3(1.0) : c.rgb * 0.45, abs(lit) * e * (lit > 0.0 ? 0.42 : 0.6));
  } else if (m == 3) {  // wood
    float r = fbm(vec2(p.x * 0.06 + seed * 7.0, p.y * 0.55 + seed * 3.0));
    c.rgb *= 0.86 + 0.24 * sin(r * 22.0 + p.y * 0.25) * 0.4 + 0.10 * r;
    float e = clamp(1.0 + d / 3.0, 0.0, 1.0); c.rgb *= 1.0 + lit * e * 0.25;
  } else if (m == 4) {  // plush
    c.rgb *= 0.90 + 0.20 * noise(p * 1.4 + seed * 31.0);
    float e = clamp(1.0 + d / (s * 0.8), 0.0, 1.0); c.rgb *= 1.0 + lit * e * e * 0.28;
  } else if (m == 5) {  // foil: hard reflections
    float b = sin((p.x * 0.8 - p.y * 0.6) / s * 5.0 + g.x * 1.8 + noise(p * 0.12 + seed) * 3.0 + T * 0.8);
    c.rgb = mix(c.rgb * 0.62, vec3(1.0), smoothstep(-0.2, 0.95, b) * 0.85);
    float e = clamp(1.0 + d / (s * 0.35), 0.0, 1.0); c.rgb *= 1.0 + lit * e * 0.35;
  } else if (m == 6) {  // glow, fades to nothing at the rim
    float r = length(q); c = fC0; c.a *= pow(clamp(1.0 - r, 0.0, 1.0), 1.6);
  } else if (m == 7) {  // clear rubber with paper bits inside
    float e = clamp(-d / s, 0.0, 1.0);
    c.a *= 0.36 + 0.5 * pow(1.0 - e, 3.0);
    vec2 cell = q * 3.1 + vec2(0.0, sin(T * 2.0 + seed * 6.0) * 0.2), id = floor(cell), f = fract(cell) - 0.5;
    float hh = hash(id + floor(seed * 50.0)), an = hh * 6.28 + T * (hh - 0.5) * 3.0;
    f = mat2(cos(an), -sin(an), sin(an), cos(an)) * f;
    float bit = step(abs(f.x), 0.30) * step(abs(f.y), 0.17) * step(length(q), 0.86);
    vec3 pal = 0.55 + 0.45 * cos(6.28 * (hh * 5.0 + vec3(0.0, 0.33, 0.67)));
    c = mix(c, vec4(pal, 1.0), bit);
    vec2 hp = q - vec2(-0.40, -0.45);
    c = mix(c, vec4(1.0), smoothstep(0.24, 0.12, length(hp)) * 0.9);
  } else if (m == 8) {  // crepe paper fringe in rows
    float row = (p.y + s) / s * 2.6, r = floor(row), f = fract(row);
    float cut = noise(vec2(p.x / s * 9.0, r * 5.0));
    vec3 pal = 0.62 + 0.38 * cos(6.28 * ((r + seed * 3.0) * 0.29 + vec3(0.0, 0.33, 0.67)));
    c.rgb = pal * (0.72 + 0.38 * f) * (0.86 + 0.22 * cut);
  } else if (m == 9) {  // water
    float k = caustic(w * 0.030, T);
    c = mix(fC0, fC1, fbm(w * 0.008 + 3.0)); c.rgb += k * vec3(0.16, 0.20, 0.20);
    c.rgb *= mix(0.72, 1.0, smoothstep(0.0, 16.0, -d));
  } else if (m == 10) {  // woven rug
    float v = sin(w.x * 1.9) * sin(w.y * 1.9);
    c = mix(fC0, fC1, smoothstep(0.35, 0.65, fbm(w * 0.012)));
    c.rgb *= 0.965 + 0.035 * v + 0.05 * (noise(w * 0.9) - 0.5);
  } else if (m == 11 || m == 15) {  // boards along x (15: worn and dusty)
    float bh = m == 11 ? 90.0 : 60.0, r = floor(w.y / bh), f = fract(w.y / bh);
    float off = hash(vec2(r, 3.0)) * 400.0, seam = fract((w.x + off) / 420.0) * 420.0, cid = floor((w.x + off) / 420.0);
    float gr = fbm(vec2(w.x * 0.008 + r * 9.0 + cid * 5.0, w.y * 0.11));
    c = mix(fC0, fC1, hash(vec2(r, cid)) * 0.55 + 0.35 * gr);
    c.rgb *= 0.95 + 0.10 * sin(gr * 34.0) * 0.55;
    float line = min(min(f, 1.0 - f) * bh, min(seam, 420.0 - seam));
    c.rgb *= mix(0.62, 1.0, smoothstep(0.4, 2.2, line));
    if (m == 15) c.rgb = mix(c.rgb, vec3(0.50, 0.46, 0.44), smoothstep(0.50, 0.85, fbm(w * 0.011 + 20.0)) * 0.30);
  } else if (m == 12) {  // lawn, mown in stripes
    float st = step(0.5, fract((w.x + w.y * 0.35) / 150.0));
    c = mix(fC0, fC1, 0.30 + 0.30 * st + 0.4 * (fbm(w * 0.02) - 0.5));
    c.rgb *= 0.94 + 0.13 * noise(vec2(w.x * 0.9, w.y * 0.30));
  } else if (m == 13) {  // speckled counter
    c = mix(fC0, fC1, fbm(w * 0.006)); float n = hash(floor(w * 0.5));
    c.rgb += (step(0.965, n) - step(n, 0.035)) * 0.07;
  } else if (m == 14) {  // paper dots, for panels
    vec2 f = fract((w + vec2(0.0, floor(w.x / 14.0) * 7.0)) / 14.0) - 0.5;
    c.rgb *= 1.0 - 0.035 * smoothstep(0.20, 0.13, length(f));
  } else if (m == 16) {  // gingham
    vec2 f = step(0.5, fract(w / 26.0)); c = mix(fC0, fC1, (f.x + f.y) * 0.5);
    c.rgb *= 0.98 + 0.03 * sin(w.x * 2.0) * sin(w.y * 2.0);
  } else if (m == 17) {  // foam
    vec2 cell = w / 9.0, id = floor(cell), f = fract(cell) - 0.5; float r = 0.30 + 0.25 * hash(id);
    c.rgb = mix(c.rgb, vec3(1.0), smoothstep(0.10, 0.0, abs(length(f + (hash(id + 3.0) - 0.5) * 0.3) - r)) * 0.55);
  } else if (m == 18) {  // dirt with gravel
    c = mix(fC0, fC1, fbm(w * 0.05)); c.rgb *= 0.92 + 0.14 * noise(w * 0.5);
    c.rgb += step(0.94, hash(floor(w * 0.33))) * 0.10;
  } else if (m == 19) {  // dashed: used by outlines of sneaky balloons and range rings
    float a = atan(p.y, p.x) / 6.28318; c.a *= smoothstep(0.42, 0.5, abs(fract(a * fPar.z + T * 0.15) - 0.5) * 2.0);
  }
  return c;
}

void main() {
  int t = int(fHalf.z + 0.5), m = int(fHalf.w + 0.5);
  float aa = pc.misc.x;
  float d = shape(t, vP, fHalf.xy, fPar);
  vec2 g = vec2(dFdx(d), dFdy(d)); g = dot(g, g) > 1e-9 ? normalize(g) : vec2(0.0);
  float cover = fFx.y > 0.0 ? 1.0 - smoothstep(-fFx.y, fFx.y, d) : clamp(0.5 - d / aa, 0.0, 1.0);
  vec4 c = material(m, d, vP, fHalf.xy, g);
  c.rgb = clamp(c.rgb, 0.0, 1.0);
  vec4 f = vec4(c.rgb * c.a, c.a) * cover;
  if (fFx.x > 0.0) {
    float oc = clamp(0.5 - (d - fFx.x) / aa, 0.0, 1.0) * (1.0 - cover) * fCo.a;
    f += vec4(fCo.rgb * oc, oc);
  }
  if (f.a < 0.002) discard;
  o = f;
}
