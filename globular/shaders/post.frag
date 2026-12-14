#version 450
// The dish. A backlit petri dish on a light table: cream floor with a counting grid, drops of coloured liquid that
// absorb light by thickness (Beer-Lambert), refract the grid, focus caustics and catch a specular highlight;
// quicksilver and gilded drops reflect a fake studio instead. Glass rim, slate bench, the core's lensing, the finale.
layout(set = 0, binding = 0) uniform sampler2D fA;
layout(set = 0, binding = 1) uniform sampler2D fB;
layout(push_constant) uniform P {
  vec4 a;  // res.xy, time, ui scale
  vec4 b;  // dish centre xy (px), dish radius (px), metaball threshold
  vec4 c;  // core xy (px), core radius (px), core on
  vec4 d;  // ending 0..1, white flash, frenzy 0..1, distill swirl
} pc;
layout(location = 0) out vec4 o;

const vec3 LIGHT = vec3(-0.43, -0.59, 0.68);
const vec2 L2 = vec2(-0.6, -0.8);

float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vnoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), u.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);
}
float fbm(vec2 p) {
  float s = 0.0, m = 0.5;
  for (int i = 0; i < 4; i++) { s += vnoise(p) * m; p = p * 2.03 + vec2(17.1, 9.7); m *= 0.5; }
  return s;
}

vec3 floorCol(vec2 p) {
  float u = pc.a.w;
  vec2 q = p - pc.b.xy;
  float r = length(q) / pc.b.z;
  vec3 base = vec3(0.955, 0.93, 0.865);
  base *= 1.035 - 0.13 * r * r;  // the light table is brightest in the middle
  float cell = 30.0 * u;
  vec2 g = abs(fract(q / cell + 0.5) - 0.5) * cell;
  float line = 1.0 - smoothstep(0.35 * u, 0.35 * u + 1.0, min(g.x, g.y));
  vec2 g4 = abs(fract(q / (cell * 4.0) + 0.5) - 0.5) * cell * 4.0;
  float line4 = 1.0 - smoothstep(0.6 * u, 0.6 * u + 1.0, min(g4.x, g4.y));
  float fade = 1.0 - smoothstep(0.55, 0.97, r);
  base *= 1.0 - (0.05 * line + 0.08 * line4) * fade;
  base *= 0.975 + 0.05 * fbm(q * 0.03 / u + 3.0);
  return base;
}

ivec2 clampI(ivec2 p) { return clamp(p, ivec2(0), textureSize(fA, 0) - 1); }  // the image's real size, not the window's

void main() {
  vec2 p = gl_FragCoord.xy;
  vec2 res = pc.a.xy;
  float time = pc.a.z, u = pc.a.w;
  vec2 C = pc.b.xy;
  float D = pc.b.z, T = pc.b.w;
  vec2 q = p - C;
  float dl = length(q);

  // gravitational lensing around the core: sample the dish as if light bent round it
  vec2 ps = p;
  float coreMask = 0.0, ring = 0.0;
  if (pc.c.w > 0.5) {
    vec2 cq = p - pc.c.xy;
    float cd = max(length(cq), 1e-3), cr = pc.c.z;
    float bend = min(cr * cr * 1.3 / cd, cr * 2.5);
    ps = p - cq / cd * bend;
    coreMask = 1.0 - smoothstep(cr - 1.5, cr + 1.5, cd);
    ring = exp(-pow((cd - cr * 1.1) / (2.0 * u + cr * 0.05), 2.0));
  }

  ivec2 ip = clampI(ivec2(ps));
  vec4 A = texelFetch(fA, ip, 0);
  vec4 B = texelFetch(fB, ip, 0);
  float f = A.a;
  int e = max(1, int(1.5 * u + 0.5));
  float fx1 = texelFetch(fA, clampI(ip + ivec2(e, 0)), 0).a, fx0 = texelFetch(fA, clampI(ip - ivec2(e, 0)), 0).a;
  float fy1 = texelFetch(fA, clampI(ip + ivec2(0, e)), 0).a, fy0 = texelFetch(fA, clampI(ip - ivec2(0, e)), 0).a;
  vec2 grad = vec2(fx1 - fx0, fy1 - fy0) / (2.0 * float(e));
  float fs = max(f, 1e-5);
  vec3 tc = clamp(A.rgb / fs, 0.0, 1.0);
  float metal = clamp(B.x / fs, 0.0, 1.0), glow = max(B.y / fs, 0.0), sparkle = clamp(B.z / fs, 0.0, 1.0);
  float rad = max(B.w / fs, 1.0);
  float w = max(fwidth(f) * 0.8, 1e-4);
  float inside = smoothstep(T - w, T + w, f);
  float h = clamp((f - T) / (1.0 - T), 0.0, 1.0);
  vec3 n = normalize(vec3(-grad * rad * 2.4, 1.0));

  // liquid: refracted floor, absorbed by thickness
  float th = sqrt(h) * rad / (34.0 * u);
  vec2 refr = -n.xy * (6.0 * u + rad * 0.45) * (0.4 + 0.6 * sqrt(h));
  vec3 under = floorCol(ps + refr);
  vec3 liquid = under * pow(max(tc, vec3(0.02)), vec3(0.6 + th * 1.5));
  float caus = pow(max(0.0, dot(n.xy, -normalize(L2))), 1.5) * h;
  liquid += tc * caus * 0.45;
  // metal: a fake studio reflected in the curved surface
  // (a dome normal: the field's own slope makes big metal drops look like cones)
  float gl = length(grad);
  vec2 gdir = gl > 1e-6 ? -grad / gl : vec2(0.0);
  float rho = clamp(1.0 - h, 0.0, 0.98);
  vec3 nm = normalize(mix(n, vec3(gdir * rho, sqrt(1.0 - rho * rho)), 0.85));
  vec3 R = reflect(vec3(0.0, 0.0, -1.0), nm);
  float env = smoothstep(-0.5, 0.5, -R.y * 0.8 - R.x * 0.35 + 0.2);
  vec3 envc = mix(vec3(0.13, 0.14, 0.17), vec3(1.0), env) + vec3(0.45) * exp(-pow((R.y + 0.25) * 9.0, 2.0));
  vec3 col = mix(liquid, envc * mix(vec3(1.0), tc, 0.85), metal);
  col += tc * glow * (0.35 + 0.65 * h) * 0.9;
  vec3 H = normalize(normalize(LIGHT) + vec3(0.0, 0.0, 1.0));
  float nh = max(dot(n, H), 0.0);
  col += vec3(1.0) * (pow(nh, 120.0) * 1.3 + pow(nh, 14.0) * 0.10) * (1.0 - 0.3 * metal);
  float em = 1.0 - smoothstep(0.0, 0.14, h);
  col = mix(col, col * 0.55, em * 0.6);
  if (sparkle > 0.01) {
    float s = hash(floor(p / (2.0 * u)) + floor(time * 8.0));
    col += vec3(1.0, 0.92, 0.6) * step(0.982, s) * sparkle * h * 2.0;
  }

  // floor around the drops: contact shadow and glow halo
  vec3 fl = floorCol(ps);
  ivec2 so = ivec2(round(vec2(4.0, 6.0) * u));
  float fsh = texelFetch(fA, clampI(ip - so), 0).a;
  fl *= 1.0 - 0.17 * smoothstep(T * 0.45, T * 1.2, fsh);
  if (f > 0.0005) fl += tc * glow * smoothstep(0.0, T, f) * 0.5;
  fl = mix(fl, fl * vec3(1.07, 0.97, 0.82), pc.d.z);
  vec3 dish = mix(fl, col, inside);
  dish *= 1.0 - 0.22 * smoothstep(D - 18.0 * u, D, dl);

  // glass rim
  float rimW = 13.0 * u;
  float rimT = clamp((dl - D) / rimW, 0.0, 1.0);
  vec2 dir = q / max(dl, 1e-3);
  float lit = max(0.0, dot(dir, normalize(L2)));
  vec3 rim = mix(vec3(0.55, 0.61, 0.64), vec3(0.86, 0.91, 0.92), sin(rimT * 3.14159));
  rim += vec3(1.0) * pow(lit, 5.0) * exp(-pow((rimT - 0.35) * 5.0, 2.0)) * 0.85;
  rim *= 0.72 + 0.28 * (1.0 - max(0.0, dot(dir, -normalize(L2))));

  // slate bench, warm spill from the light table, the dish's shadow
  vec3 bench = vec3(0.10, 0.108, 0.125) * (0.88 + 0.22 * fbm(p * 0.004 / u + 11.0));
  float outD = max(dl - D - rimW, 0.0);
  bench += vec3(0.95, 0.82, 0.6) * 0.13 * exp(-outD / (60.0 * u));
  float sd = length(p - C - vec2(10.0, 16.0) * u) - D - rimW;
  bench *= 1.0 - 0.5 * (1.0 - smoothstep(-8.0 * u, 36.0 * u, sd)) * step(0.0, dl - D - rimW);

  float inD = 1.0 - smoothstep(D - 1.0, D + 1.0, dl);
  float onRim = smoothstep(D - 1.0, D + 1.0, dl) * (1.0 - smoothstep(D + rimW - 1.0, D + rimW + 1.0, dl));
  vec3 c = bench;
  c = mix(c, rim, onRim);
  c = mix(c, dish, inD);

  if (pc.c.w > 0.5) {
    c = mix(c, vec3(0.0), coreMask);
    c += vec3(1.0, 0.62, 0.28) * ring * 0.85 * (1.0 - coreMask);
  }

  // the finale: everything gives way to deep space (the stars are drawn on top)
  if (pc.d.x > 0.0) {
    vec2 sq = (p - res * 0.5) / res.y;
    vec3 space = vec3(0.006, 0.008, 0.022) + vec3(0.07, 0.03, 0.09) * fbm(sq * 3.0 + time * 0.01) * fbm(sq * 6.0 - 3.0);
    c = mix(c, space, smoothstep(0.0, 1.0, pc.d.x));
  }

  c += vec3(pc.d.y);
  vec2 vq = (p - res * 0.5) / res;
  c *= 1.0 - 0.35 * dot(vq, vq);
  c += (hash(p + time) - 0.5) / 255.0;
  o = vec4(c, 1.0);
}
