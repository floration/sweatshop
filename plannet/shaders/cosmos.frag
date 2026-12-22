#version 450
// The universe, printed like a plate from an old star atlas: a handful of flat inks on dark paper, with all shading
// done in engraved lines whose thickness carries the tone. The numbers of the run drive everything.
layout(push_constant) uniform P {
  vec4 a;  // window size, time, seed
  vec4 b;  // centre (px), unit (px), flash
  vec4 c;  // how much of: first fire, galaxy, planet, ending
  vec4 d;  // heat, order, life, mind (0..1)
  vec4 e;  // strife, craft, ending id, ocean
  vec4 f;  // moons, rings, twin star, small star
  vec4 g;  // pulse 0..1, pulse ink, stars, dim behind the text
  vec4 h;  // variant for Cut Short, spare
} pc;
layout(location = 0) out vec4 o;

const vec3 INK = vec3(0.043, 0.060, 0.105), PAPER = vec3(0.93, 0.875, 0.75), RED = vec3(0.80, 0.26, 0.15), GOLD = vec3(0.86, 0.63, 0.25),
           VERD = vec3(0.30, 0.54, 0.44), SEA = vec3(0.20, 0.36, 0.48), SAND = vec3(0.74, 0.56, 0.36), ICE = vec3(0.74, 0.80, 0.80);
const float TAU = 6.2831853;

float hash1(vec2 p) {
  uvec2 v = floatBitsToUint(p + 0.0) * 1664525u + 1013904223u;
  v.x += v.y * 1664525u; v.y += v.x * 1664525u;
  v ^= v >> 16u;
  v.x += v.y * 1664525u; v.y += v.x * 1664525u;
  v ^= v >> 16u;
  return float(v.x >> 8u) / 16777216.0;
}
float hash3(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float noise(vec3 x) {
  vec3 i = floor(x), f = fract(x);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(mix(hash3(i), hash3(i + vec3(1, 0, 0)), f.x), mix(hash3(i + vec3(0, 1, 0)), hash3(i + vec3(1, 1, 0)), f.x), f.y),
             mix(mix(hash3(i + vec3(0, 0, 1)), hash3(i + vec3(1, 0, 1)), f.x), mix(hash3(i + vec3(0, 1, 1)), hash3(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float fbm(vec3 p) {
  float s = 0.0, m = 0.5;
  for (int i = 0; i < 5; i++) { s += noise(p) * m; p = p * 2.03 + 11.7; m *= 0.5; }
  return s;
}
mat2 rot(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }

// one engraved line per whole step of x, covering `tone` of the gap. w = how much x changes per pixel
float engrave(float x, float tone, float w) {
  float f = abs(fract(x) - 0.5) * 2.0;
  w = clamp(w * 2.0, 0.002, 1.0);
  float a = smoothstep(1.0 - tone - w, 1.0 - tone + w, f);
  a = mix(a, tone, smoothstep(0.5, 1.0, w));
  return a * smoothstep(0.0, 0.06, tone);
}
float thin(float d, float px) { return clamp(px - abs(d) + 0.5, 0.0, 1.0); }  // d in pixels
float disc(float d) { return clamp(0.5 - d, 0.0, 1.0); }

vec3 heatInk(float h) { return h < 0.5 ? mix(ICE * vec3(0.7, 0.9, 1.05), GOLD, smoothstep(0.1, 0.5, h)) : mix(GOLD, RED, smoothstep(0.5, 0.95, h)); }

void sunAt(inout vec3 col, vec2 q, vec2 at, float r, vec3 ink, float U, float amt, float t) {
  vec2 v = q - at;
  float d = length(v), a = atan(v.y, v.x);
  float n = 16.0, k = a / TAU * n + t * 0.05, w = abs(fract(k) - 0.5) * 2.0, even = mod(floor(k), 2.0);
  float len = r * (even < 0.5 ? 1.95 : 1.6);
  float wob = even < 0.5 ? 0.0 : sin(d / r * 9.0) * 0.16;
  float along = clamp((d - r * 1.12) / (len - r * 1.12), 0.0, 1.0);
  float width = (1.0 - along) * 0.62;
  float side = abs((fract(k) - 0.5) * 2.0 + wob);
  float arcpx = d * TAU / n * 0.5 * U;
  float ray = clamp((width - side) * arcpx + 0.5, 0.0, 1.0) * step(r * 1.12, d) * step(d, len);
  col = mix(col, ink, ray * amt);
  float body = disc((d - r) * U);
  vec3 face = mix(ink, ink * 0.62, engrave((v.x + v.y) / r * 5.0, clamp((v.x + v.y) / r * 0.45, 0.0, 0.7), 7.0 / (r * U)));
  col = mix(col, face, body * amt);
  col = mix(col, INK, thin((d - r * 0.84) * U, 0.7) * amt * 0.5);
}

vec3 stars(vec3 col, vec2 q, float U, float amt, float t, float goldy) {
  for (int k = 0; k < 2; k++) {
    float cell = k == 0 ? 7.0 : 15.0;
    vec2 g = q * cell + float(k) * 31.7, id = floor(g), f = fract(g) - 0.5;
    float h = hash1(id + pc.a.w);
    if (h > amt * (k == 0 ? 0.42 : 0.5)) continue;
    vec2 off = (vec2(hash1(id + 3.1), hash1(id + 7.7)) - 0.5) * 0.7;
    vec2 v = (f - off) / cell * U;
    float big = hash1(id + 1.9), tw = 0.75 + 0.25 * sin(t * (0.6 + big) + h * 90.0);
    float s = U / 400.0, r = (k == 0 ? 1.3 + 1.7 * big * big : 0.9) * max(s, 0.6);
    vec3 ink = big > 0.8 ? mix(PAPER, GOLD, 0.8) : PAPER;
    ink = mix(ink, GOLD, goldy);
    float a = disc(length(v) - r) * (k == 0 ? 0.9 : 0.5) * tw;
    if (k == 0 && big > 0.72) {
      float L = r * 4.2;
      vec2 av = abs(v);
      a = max(a, clamp(1.1 - min(av.x, av.y) - 0.6 * max(av.x, av.y) / L, 0.0, 1.0) * step(max(av.x, av.y), L) * 0.8 * tw);
    }
    col = mix(col, ink, a);
  }
  return col;
}

void main() {
  vec2 px = gl_FragCoord.xy;
  float U = pc.b.z, t = pc.a.z;
  vec2 q = (px - pc.b.xy) / U;
  float r = length(q), ang = atan(q.y, q.x);
  float heat = pc.d.x, order = pc.d.y, life = pc.d.z, mind = pc.d.w, strife = pc.e.x, craft = pc.e.y;
  int fx = int(pc.e.z + 0.5);
  float fa = pc.c.w;
  #define FX(n) (fx == (n) ? fa : 0.0)

  // the plate: dark paper, a faint chart grid
  vec3 col = INK * (1.0 + 0.5 * exp(-r * r * 0.6));
  col *= 0.94 + 0.12 * noise(vec3(px * 0.35, 1.0));
  float grid = 0.0;
  grid = max(grid, thin((abs(fract(r * 2.0 + 0.5) - 0.5) / 2.0) * U, 0.4) * 0.5);
  float spokes = abs(fract(ang / TAU * 24.0 + 0.5) - 0.5) * TAU / 24.0 * r * U;
  grid = max(grid, thin(spokes, 0.3) * smoothstep(0.45, 0.6, r) * 0.4);
  float tick = abs(fract(ang / TAU * 180.0 + 0.5) - 0.5) * TAU / 180.0 * r * U;
  grid = max(grid, thin(tick, 0.4) * step(1.0, r) * step(r, 1.03));
  col = mix(col, mix(INK, PAPER, 0.35), grid * 0.42);

  float starAmt = pc.g.z * (1.0 - 0.93 * FX(0)) * (1.0 - FX(4)) * (1.0 - FX(2));
  vec2 sq = q;
  if (fx == 1) sq = q * (1.0 + 1.6 * fa * fa);
  if (starAmt > 0.01) col = stars(col, sq, U, starAmt, t, 0.0);

  // ---- the first fire ----
  float wb = pc.c.x;
  if (wb > 0.003) {
    float messy = mix(1.25, 0.10, smoothstep(0.1, 0.85, order));
    float w1 = fbm(vec3(q * 2.6, t * 0.09)) - 0.48;
    float ha = ang + 0.5236, hexr = r * cos(mod(ha, TAU / 6.0) - TAU / 12.0) * 1.06;
    float rr = mix(r, hexr, smoothstep(0.6, 0.95, order)) + w1 * messy * 0.55;
    float R0 = 0.16 + 0.44 * wb;
    vec3 hot = heatInk(heat);
    float tone = clamp(1.05 - rr / R0, 0.0, 1.0);
    float ring = engrave(rr * 17.0 - t * 0.35, tone * 0.95 + 0.12 * step(rr, R0 * 1.25), 17.0 / U * 1.4);
    float ex = 1.0 - smoothstep(R0 * 1.2, R0 * 1.55, rr);
    vec3 ink1 = mix(hot, PAPER, smoothstep(0.35, 0.95, tone));
    col = mix(col, ink1, ring * ex * wb);
    float rays = engrave(ang / TAU * 96.0, 0.34 * (1.0 - smoothstep(R0, R0 + 0.55 + heat * 0.4, r + w1 * messy * 0.8)), 96.0 / TAU / max(r, 0.05) / U);
    col = mix(col, hot, rays * step(R0 * 1.3, rr) * wb * 0.75);
  }

  // ---- the galaxy ----
  float wg = pc.c.y;
  if (wg > 0.003) {
    vec2 g = rot(-0.42) * q; g.y *= 1.75;
    float gr = length(g), ga = atan(g.y, g.x) - t * 0.035;
    float wob = (fbm(vec3(g * 3.0, 4.0)) - 0.48) * mix(2.2, 0.35, order);
    float arm = 0.5 + 0.5 * cos(2.0 * ga + 6.2 * log(gr + 0.09) + wob * 2.0);
    float tone = (exp(-gr * 5.0) * 1.1 + exp(-gr * 0.9) * pow(arm, 3.0) * 0.95 + 0.07) * (1.0 - smoothstep(0.75, 1.2, gr - arm * 0.12));
    float ln = engrave(gr * 30.0 + ga / TAU * 4.0 + wob * 0.8, clamp(tone, 0.0, 0.92), 30.0 * 1.75 / U);
    vec3 ink = mix(mix(PAPER, ICE, 0.4), heatInk(heat), smoothstep(0.85, 0.1, gr));
    col = mix(col, ink, ln * wg * 0.92);
    vec2 cg = rot(t * 0.035) * g * 17.0; vec2 id = floor(cg); vec2 cf = fract(cg) - 0.5 - (vec2(hash1(id), hash1(id + 5.0)) - 0.5) * 0.6;
    float hh = hash1(id + 2.0);
    float dotr = 0.10 + 0.12 * hash1(id + 9.0);
    float dd = clamp((dotr - length(cf)) / 17.0 * U + 0.5, 0.0, 1.0) * step(hh, tone * 0.95);
    col = mix(col, hash1(id + 4.0) > 0.72 ? RED : GOLD, dd * wg);
    if (pc.f.x < -0.5) {  // a black hole was made
      float hd = length(g);
      col = mix(col, INK * 0.4, disc((hd - 0.10) * U) * wg);
      col = mix(col, PAPER, thin((hd - 0.115) * U / 1.3, 1.0) * wg);
    }
  }

  // ---- the world ----
  float wp = pc.c.z;
  if (wp > 0.003) {
    float R = 0.60 * (0.6 + 0.4 * smoothstep(0.0, 1.0, wp));
    float show = smoothstep(0.0, 0.5, wp);
    float sr = (0.085 + 0.07 * heat) * (pc.f.w > 0.5 ? 0.72 : 1.0);
    vec3 sunInk = pc.f.w > 0.5 ? RED : mix(GOLD, RED, smoothstep(0.65, 1.0, heat));
    float sunOn = show * (1.0 - FX(13)) ;
    vec2 sp = vec2(-0.97, -0.50);
    sunAt(col, q, sp, sr, sunInk, U, sunOn, t);
    if (pc.f.z > 0.5) sunAt(col, q, sp + vec2(-0.06, 0.40), sr * 0.55, RED, U, sunOn, -t);

    // orbits, moons and rings go behind and in front of the ball
    vec2 oq = rot(0.22) * q; oq.y *= 3.4;
    float od = length(oq);
    float front = step(0.0, (rot(0.22) * q).y);
    float ringA = 0.0;
    if (pc.f.y > 0.5) {
      float band = smoothstep(0.80, 0.81, od) * (1.0 - smoothstep(1.12, 1.13, od)) * (1.0 - smoothstep(0.93, 0.935, od) * (1.0 - smoothstep(0.96, 0.965, od)));
      ringA = engrave(od * 46.0, 0.62, 46.0 * 2.2 / U) * band;
    }
    float moonA = 0.0; vec3 moonC = PAPER;
    int nm = int(max(pc.f.x, 0.0) + 0.5);
    for (int i = 0; i < nm; i++) {
      float ma = t * (0.10 + 0.07 * float(i)) + float(i) * 2.4 + 0.5;
      vec2 mp = vec2(cos(ma), sin(ma) * 0.30) * (1.02 + 0.16 * float(i));
      mp = rot(-0.22) * mp;
      float mr = nm == 1 ? 0.10 : 0.055, md = length(q - mp);
      bool inFront = sin(ma) > 0.0;
      if (!inFront && length(q) < R) continue;
      vec2 mv = (q - mp) / mr;
      float sh = clamp(0.35 + dot(mv, vec2(0.75, 0.45)) * 0.7, 0.0, 0.95);
      float a = disc((md - mr) * U);
      vec3 mc = mix(PAPER * 0.92, INK * 1.6, engrave((mv.x * 0.5 + mv.y) * 5.0, sh, 6.0 / (mr * U)));
      if (a > moonA) { moonA = a; moonC = mc; }
    }
    moonA *= 1.0 - FX(17);  // nothing crosses the eye
    if (front < 0.5 && r > R) col = mix(col, GOLD, ringA * show * 0.9);

    float ball = disc((r - R) * U);
    if (ball > 0.0) {
      vec2 n2 = q / R;
      float z = sqrt(max(0.0, 1.0 - dot(n2, n2)));
      vec3 n = vec3(n2, z);
      vec3 m = n;
      m.xy = rot(0.32) * m.xy;
      m.xz = rot(t * 0.045 * (1.0 - FX(9) * 0.6)) * m.xz;
      float hgt = fbm(m * 2.1 + pc.a.w * 7.0) + 0.35 * (noise(m * 1.3 + pc.a.w * 3.0) - 0.5);
      float sea = mix(0.30, 0.56, pc.e.w);
      sea -= 0.5 * smoothstep(0.75, 1.0, heat) + FX(10) * 0.12 + FX(6) * (pc.h.x < 0.5 ? 0.5 : 0.0);
      float land = smoothstep(-0.004, 0.004, hgt - sea);
      float gw = max(fwidth(hgt), 1e-4);
      land = clamp((hgt - sea) / gw + 0.5, 0.0, 1.0);
      float lat = abs(m.y);
      // flat inks
      float green = smoothstep(0.62, 0.30, fbm(m * 3.7 + 5.0) + 0.30 - life * 0.62);
      green *= 1.0 - max(max(FX(5), FX(10)), FX(9));
      vec3 lc = mix(SAND, VERD, green);
      lc = mix(lc, RED * 0.85, smoothstep(0.68, 1.0, heat) * 0.7);
      vec3 sc = mix(SEA, SEA * vec3(0.75, 1.25, 1.0), life * 0.5);
      sc = mix(sc, RED, smoothstep(0.85, 1.0, heat) * 0.8);
      float wavy = engrave(m.y * 26.0 + (noise(m * 5.0) - 0.5) * 1.1, 0.30, 26.0 / (U * R) * 1.6);
      sc = mix(sc, mix(sc, PAPER, 0.55), wavy);
      vec3 bc = mix(sc, lc, land);
      float contour = thin((hgt - sea) / gw, 1.0) + 0.45 * land * engrave((hgt - sea) * 16.0, 0.12, gw * 16.0);
      bc = mix(bc, INK, clamp(contour, 0.0, 1.0) * 0.8);
      float cap = smoothstep(0.0, 0.03, lat + (hgt - 0.5) * 0.35 - mix(0.30, 1.12, smoothstep(0.08, 0.62, heat)));
      cap = max(cap, FX(0));
      bc = mix(bc, mix(ICE, PAPER, 0.5), cap);
      // clouds: a few open contour bands
      float cl = fbm(m * vec3(2.4, 4.2, 2.4) + vec3(t * 0.02, 9.0, 0.0));
      float cloud = smoothstep(0.60, 0.62, cl + pc.e.w * 0.05 - 0.05 * heat) * (1.0 - FX(5) * 0.6);
      bc = mix(bc, PAPER, cloud * 0.78);

      // endings that change the ground
      float burn = FX(9);
      if (burn > 0.0) {
        float cr = noise(m * 5.0 + 3.0), crack = abs(cr - 0.5);
        vec3 ash = mix(INK * 2.4, INK * 1.3, fbm(m * 6.0));
        ash = mix(ash, RED * 1.15, smoothstep(0.035, 0.01, crack) * (0.75 + 0.25 * sin(t * 2.0 + cr * 40.0)));
        bc = mix(bc, ash, smoothstep(0.0, 0.25, burn * 1.3 - fbm(m * 1.7 + 2.0)));
      }
      if (FX(10) > 0.0) bc = mix(bc, mix(SAND * 0.8, vec3(0.42, 0.33, 0.27), fbm(m * 5.0)), FX(10) * 0.75);
      if (FX(5) > 0.0) bc = mix(bc, mix(vec3(dot(bc, vec3(0.33))), bc, 0.35), FX(5));
      if (FX(6) > 0.0) {
        vec3 k = pc.h.x < 0.5 ? mix(RED, GOLD, noise(m * 6.0)) : pc.h.x < 1.5 ? mix(ICE, PAPER, noise(m * 4.0)) :
                 pc.h.x < 2.5 ? mix(mix(RED, VERD, step(0.5, noise(m * 9.0 + floor(t * 4.0)))), SEA, step(0.6, noise(m * 14.0 - floor(t * 5.0)))) :
                 mix(ICE * 0.75, PAPER, step(0.5, fract((floor(m.x * 9.0) + floor(m.y * 9.0) + floor(m.z * 9.0)) * 0.5)));
        bc = mix(bc, k, FX(6) * 0.85);
      }
      if (FX(8) > 0.0) {  // the world wakes: slow rings of light running along the green
        float pulse = 0.5 + 0.5 * sin(hgt * 60.0 - t * 1.4);
        bc = mix(bc, mix(VERD * 1.15, GOLD, smoothstep(0.75, 1.0, pulse)), FX(8) * 0.75);
      }
      if (FX(11) > 0.0) {  // tidy squares
        vec2 ll = vec2(atan(m.x, m.z), asin(clamp(m.y, -1.0, 1.0))) * 9.0;
        vec2 fr = abs(fract(ll) - 0.5);
        vec2 fw = max(fwidth(ll), vec2(1e-4)); fw = min(fw, vec2(0.3));
        float edge = max(smoothstep(0.42 - fw.x, 0.42 + fw.x, fr.x), smoothstep(0.42 - fw.y, 0.42 + fw.y, fr.y));
        float on = step(hash1(floor(ll) + 2.0), fa * 1.02);
        vec3 tile = mix(PAPER * 0.86, INK * 1.4, edge);
        tile = mix(tile, RED, step(0.93, hash1(floor(ll) + floor(t * 0.7))) * (1.0 - edge));
        bc = mix(bc, tile, on);
      }
      if (FX(16) > 0.0) {  // everyone in step
        float b = engrave(length(n2 - vec2(0.0)) * 9.0 - t * 0.5, 0.45, 9.0 / (U * R));
        bc = mix(bc, mix(INK * 1.5, PAPER, b), FX(16) * 0.92);
      }
      if (FX(19) > 0.0) bc = mix(bc, mix(bc, VERD * 1.2, 0.35), FX(19));

      // engraved shadow
      float lit = dot(n, normalize(vec3(-0.80, -0.36, 0.46)));
      float sh = smoothstep(0.62, -0.10, lit);
      float hatch = engrave(n2.y * 24.0 + n2.x * 3.0 + z * 4.0, sh * 1.05, 26.0 / (U * R));
      float night = smoothstep(0.02, -0.16, lit);
      vec3 shade = mix(bc, INK * 0.9, max(hatch * 0.82, night * 0.94) * (1.0 - 0.75 * FX(16)));
      // lights in the dark: homes, then cities, then fires
      vec3 cg = m * 15.0, ci = floor(cg), cf = fract(cg) - 0.5;
      float ch = hash3(ci + 0.5);
      float people = smoothstep(0.42, 1.0, mind * 0.6 + craft * 0.65) * (1.0 - FX(9)) * (1.0 - FX(10) * 0.85) * (1.0 - FX(14)) * (1.0 - FX(13)) * (1.0 - FX(19) * 0.6) * (1.0 - FX(6)) * (1.0 - FX(11));
      if (pc.h.y < 0.5) people = 0.0;
      float lamp = smoothstep(0.30, 0.10, length(cf)) * step(ch, people * 0.75) * land;
      shade = mix(shade, GOLD * 1.12, lamp * night);
      float war = smoothstep(0.45, 1.0, strife) * (1.0 - FX(11)) * pc.h.y;
      float fire = smoothstep(0.34, 0.12, length(cf)) * step(0.985 - war * 0.10, ch) * land * (0.6 + 0.4 * sin(t * 5.0 + ch * 200.0));
      shade = mix(shade, RED * 1.2, fire);
      if (FX(14) > 0.0) {  // one lit window
        shade = mix(shade, INK * 1.15, FX(14) * 0.72);
        vec2 wq = q - vec2(0.17, 0.10), wa = abs(wq);
        float win = disc((max(wa.x - 0.034, wa.y - 0.044)) * U);
        float bars = max(thin(wq.x * U, 1.0), thin(wq.y * U, 1.0));
        shade = mix(shade, GOLD * 0.9, exp(-dot(wq, wq) * 60.0) * 0.55 * FX(14));
        shade = mix(shade, mix(GOLD * 1.15, INK, bars), win * FX(14));
      }
      if (FX(17) > 0.0) {  // it looks back
        float open = smoothstep(0.15, 0.8, fa) * (1.0 - 0.95 * smoothstep(0.985, 1.0, sin(t * 0.8)));
        float lid = abs(n2.y) - open * 0.62 * (1.0 - n2.x * n2.x * 1.12);
        float eye = disc(lid * U * R * 0.7) * step(abs(n2.x), 0.95);
        vec2 look = vec2(0.05 * sin(t * 0.31), 0.03 * sin(t * 0.47));
        float er = length(n2 - look), ea = atan(n2.y - look.y, n2.x - look.x);
        vec3 ec = PAPER;
        float iris = disc((er - 0.42) * U * R);
        vec3 ic = mix(SEA * 0.8, GOLD, smoothstep(0.40, 0.16, er));
        ic = mix(ic, INK, engrave(ea / TAU * 60.0, 0.35, 60.0 / TAU / max(er, 0.05) / (U * R)) * 0.65);
        ec = mix(ec, ic, iris);
        ec = mix(ec, INK * 0.6, disc((er - 0.17) * U * R));
        ec = mix(ec, PAPER, disc((length(n2 - look - vec2(-0.08, -0.09)) - 0.045) * U * R));
        ec = mix(ec, INK, thin((er - 0.42) * U * R, 1.2));
        shade = mix(shade, ec, eye);
        shade = mix(shade, INK, thin(lid * U * R * 0.7, 1.6) * step(abs(n2.x), 0.95) * open);
      }
      col = mix(col, shade, ball * show);
    }
    col = mix(col, PAPER, thin((r - R - 0.004) * U, 0.9) * show * 0.85);
    // air: a couple of broken lines, only once there's something to breathe it
    float air = smoothstep(0.2, 0.6, life) * (1.0 - FX(9)) * (1.0 - FX(5) * 0.7);
    for (int i = 0; i < 2; i++) {
      float ar = R + 0.028 + 0.024 * float(i);
      float dash = step(0.35, fract(ang / TAU * (18.0 + 8.0 * float(i)) + t * 0.01 * (i == 0 ? 1.0 : -1.0)));
      col = mix(col, ICE, thin((r - ar) * U, 0.5) * dash * air * show * 0.7);
    }
    // things they've put up there
    float up = smoothstep(0.55, 0.95, craft) * pc.h.y * (1.0 - FX(9)) * (1.0 - FX(10)) * (1.0 - FX(16)) * (1.0 - FX(17));
    for (int i = 0; i < 3; i++) {
      if (up < 0.15 + 0.3 * float(i)) break;
      vec2 s = rot(-0.7 + 0.75 * float(i)) * q; s.y *= 2.9;
      float sd = length(s), rad = 0.74 + 0.05 * float(i);
      bool hid = r < R && s.y < 0.0;
      if (hid) continue;
      col = mix(col, PAPER, clamp(0.9 - abs(sd - rad) * U / 1.9, 0.0, 1.0) * 0.45 * show);
      float sa = t * (0.25 + 0.06 * float(i)) + float(i) * 2.0;
      for (int k = 0; k < 3; k++) {
        vec2 at = vec2(cos(sa + float(k) * 2.094), sin(sa + float(k) * 2.094)) * rad;
        vec2 dv = s - at; dv.y /= 2.9;
        col = mix(col, GOLD, disc((length(dv) - 0.0085) * U) * show);
      }
    }
    if (front > 0.5 || r <= R) if (front > 0.5) col = mix(col, GOLD, ringA * show * 0.9);
    col = mix(col, moonC, moonA * show);
  }

  // ---- endings that change the sky ----
  if (fx == 0 && fa > 0.0) col = mix(col, INK * 0.55 + ICE * 0.02, fa * 0.86 * smoothstep(-0.2, 0.9, fa * 1.3 - 0.3 * r));
  if (fx == 1 && fa > 0.0) {  // crunch: lines falling into a point
    float k = engrave(ang / TAU * 120.0, 0.45 * smoothstep(1.5, 0.1, r), 120.0 / TAU / max(r, 0.04) / U);
    float dash = step(0.4, fract(log(r + 0.001) * 3.0 + t * 1.2 + hash1(vec2(floor(ang / TAU * 120.0 + 0.5), 1.0))));
    col = mix(col, mix(RED, GOLD, smoothstep(0.6, 0.0, r)), k * dash * fa);
    float hole = 0.05 + 0.02 * sin(t * 3.0);
    col = mix(col, PAPER, disc((r - hole * 1.8) * U) * fa);
    col = mix(col, INK * 0.3, disc((r - hole) * U) * fa);
  }
  if (fx == 2 && fa > 0.0) {  // flash: the plate turns negative
    float w = fbm(vec3(q * 2.0, t * 0.4));
    float k = engrave((r + w * 0.5) * 22.0 - t * 1.5, 0.10 + 0.10 * sin(r * 6.0 - t), 22.0 * 1.6 / U);
    vec3 wht = mix(PAPER * 1.05, GOLD, k * 0.75);
    col = mix(col, wht, smoothstep(0.0, 1.0, fa * 2.2 - r * 0.7));
  }
  if (fx == 3 && fa > 0.0) {  // static
    vec2 cell = floor(px / max(2.0, U / 130.0));
    float n = hash1(cell + floor(t * 11.0) * 7.13);
    float blob = fbm(vec3(q * 3.0, t * 0.7));
    float on = step(n, 0.42 * smoothstep(0.30, 0.62, blob) + 0.05);
    vec3 ink = mix(PAPER, mix(RED, GOLD, step(0.5, hash1(cell + 9.0))), step(0.75, hash1(cell + 4.0)));
    col = mix(col, ink, on * fa * (1.0 - smoothstep(0.9, 1.7, r)));
  }
  if (fx == 4 && fa > 0.0) {  // crystal: a perfect triangular lattice
    float s = 6.0, best = 0.0;
    for (int i = 0; i < 3; i++) {
      float x = dot(q, vec2(cos(float(i) * TAU / 6.0), sin(float(i) * TAU / 6.0))) * s;
      best = max(best, thin(abs(fract(x + 0.5) - 0.5) / s * U, 0.7));
    }
    vec2 b = vec2(q.x - q.y / 1.7320508, q.y * 1.1547005) * s * 0.8660254;
    vec2 tc = floor(b) + step(1.0, fract(b.x) + fract(b.y)) * 0.37;
    float facet = hash1(tc + 3.0);
    float wave = smoothstep(0.0, 0.25, fa * 2.4 - r);
    col = mix(col, mix(SEA, ICE, facet), (0.10 + 0.34 * facet * (0.7 + 0.3 * sin(t * 0.5 + facet * 20.0))) * wave);
    col = mix(col, PAPER, best * wave * 0.75);
  }
  if ((fx == 12 || fx == 13) && fa > 0.0) {  // a seam in the sky, and what goes through it
    bool all = fx == 13;
    vec2 g = q - vec2(all ? 0.0 : 0.98, all ? 0.0 : -0.34);
    float open = smoothstep(0.1, 0.9, fa), hh = (all ? 0.62 : 0.30) * open, ww = (all ? 0.17 : 0.045) * open;
    float edge = abs(g.x) - ww * max(0.0, 1.0 - pow(abs(g.y) / max(hh, 0.001), 2.0));
    float ga = atan(g.y, g.x), gl = length(g);
    float beams = engrave(ga / TAU * 72.0 + t * 0.06, 0.40 * smoothstep(all ? 1.7 : 0.7, 0.1, gl), 72.0 / TAU / max(gl, 0.04) / U);
    col = mix(col, GOLD, beams * open * (all ? 0.8 : 0.6) * step(0.0, edge));
    if (all) {  // everyone, streaming toward it from the world that's coming apart
      vec2 cc = vec2(ga / TAU * 40.0, log(gl + 0.02) * 6.0 + t * 0.9);
      vec2 id = floor(cc), cf = fract(cc) - 0.5;
      float s = step(hash1(id), 0.42);
      float dr = mix(0.26, 0.05, smoothstep(0.1, 1.4, gl));  // specks stay about the same size as they fall in
      col = mix(col, PAPER, s * smoothstep(dr + 0.03, dr - 0.03, length(cf * vec2(1.0, 1.05))) * open * step(0.02, edge) * smoothstep(1.7, 1.2, gl));
    }
    col = mix(col, PAPER * 1.06, disc(edge * U) * step(abs(g.y), hh) * open);
    col = mix(col, INK, thin((edge + 0.012) * U, 0.8) * step(abs(g.y), hh * 0.93) * open * 0.6);
  }
  if (fx == 15 && fa > 0.0) {  // the long table: lamps, and lines between neighbours
    vec2 g = q * 2.6; vec2 id = floor(g); float ln = 0.0, lamp = 0.0;
    vec2 pts[9]; int k = 0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
      vec2 c = id + vec2(x, y);
      pts[k++] = c + 0.5 + (vec2(hash1(c + 1.0), hash1(c + 2.0)) - 0.5) * 0.8;
    }
    for (int i = 0; i < 9; i++) {
      float reach = smoothstep(0.0, 0.2, fa * 1.9 - length(pts[i]) / 2.6);
      lamp = max(lamp, disc((length(g - pts[i]) - 0.045) / 2.6 * U) * reach);
      lamp = max(lamp, thin((length(g - pts[i]) - 0.085) / 2.6 * U, 0.6) * reach);
      for (int j = i + 1; j < 9; j++) {
        vec2 A = pts[i], ba = pts[j] - A;
        if (dot(ba, ba) > 1.3) continue;
        float hseg = clamp(dot(g - A, ba) / dot(ba, ba), 0.0, 1.0);
        float dseg = length(g - A - ba * hseg) / 2.6 * U;
        ln = max(ln, thin(dseg, 0.6) * reach * 0.8);
      }
    }
    float out_ = pc.c.z > 0.1 ? smoothstep(0.62, 0.66, r) : 1.0;
    col = mix(col, GOLD, ln * out_ * 0.85);
    col = mix(col, PAPER, lamp * out_);
  }
  if (fx == 18 && fa > 0.0) {  // the same picture, inside the picture
    float z = fract(t * 0.05), open = smoothstep(0.0, 0.7, fa);
    for (int i = 0; i < 7; i++) {
      float s = 1.55 * pow(0.62, float(i) - z) * open, turn = (float(i) - z) * 0.10;
      vec2 g = rot(turn) * q / s;
      vec2 b = abs(g) - vec2(0.62, 0.80) * 0.9;
      float d = max(b.x, b.y) * s * U;
      float f0 = smoothstep(0.0, 0.8, float(i) + 1.0 - z);
      col = mix(col, INK * (1.0 + 0.5 * exp(-dot(g, g) * 3.0)), disc(d) * f0);
      col = mix(col, i % 2 == 0 ? PAPER : GOLD, thin(d + 2.0, 1.3) * f0);
      col = mix(col, PAPER, thin(d + 0.03 * s * U, 0.5) * f0 * 0.6);
      float gl = length(g);
      col = mix(col, PAPER, engrave(gl * 14.0, 0.5 * smoothstep(0.52, 0.1, gl), 14.0 / (s * U)) * f0 * 0.8 * step(gl, 0.5));
    }
    col = mix(col, PAPER, disc((r - 0.02) * U) * open);
  }

  // a card landing: one ring runs out from the middle
  if (pc.g.x > 0.0 && pc.g.x < 1.0) {
    float pr = 1.9 * (1.0 - pow(1.0 - pc.g.x, 2.5)), k = 1.0 - pc.g.x;
    int pi = int(pc.g.y + 0.5);
    vec3 ink = pi == 0 ? GOLD : pi == 1 ? ICE : pi == 2 ? SAND : pi == 3 ? PAPER : pi == 4 ? RED : VERD;
    col = mix(col, ink, thin((r - pr) * U, 2.2 * k + 0.4) * k);
    col = mix(col, ink, thin((r - pr * 0.93) * U, 0.8) * k * 0.7);
  }
  col = mix(col, PAPER, pc.b.w * exp(-r * r * 1.2));

  // quiet the bottom of the plate so text can sit on it
  float y = px.y / pc.a.y;
  col = mix(col, INK * 0.80, smoothstep(0.52, 0.64, y) * pc.g.w);
  // and the sky behind the two columns of numbers and rules
  float sx = q.x * 400.0 + 960.0;
  col = mix(col, INK * 0.82, max(smoothstep(500.0, 380.0, sx), smoothstep(1470.0, 1540.0, sx)) * 0.78 * pc.h.z);
  vec2 vq = px / pc.a.xy - 0.5;
  col *= 1.0 - 0.55 * dot(vq, vq);
  col += (hash1(px + fract(t)) - 0.5) / 255.0;
  o = vec4(col, 1.0);
}
