#version 460
// Paints every tiling texture once at startup: pass 0 color + height (or cut-out), pass 1 normal, roughness, cavity.
layout(push_constant) uniform P { int layer, pass, res, pad; } p;
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 oC;
float h1(vec2 q, float s) { uvec3 v = uvec3(ivec3(floor(q.x), floor(q.y), floor(s * 97.)) + 4096); v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return float(v.x >> 8u) / 16777216.; }
vec2 h2(vec2 q, float s) { return vec2(h1(q, s), h1(q + 57.3, s + 3.1)); }
float vn(vec2 x, vec2 per, float s) { vec2 i = floor(x), f = fract(x); f = f * f * f * (f * (f * 6. - 15.) + 10.); vec2 a = mod(i, per), b = mod(i + 1., per); return mix(mix(h1(a, s), h1(vec2(b.x, a.y), s), f.x), mix(h1(vec2(a.x, b.y), s), h1(b, s), f.x), f.y); }
float fb(vec2 uv, vec2 per, int o, float s) { float r = 0., a = .5, n = 0.; for (int i = 0; i < o; i++) { r += a * vn(uv * per, per, s + float(i)); n += a; a *= .55; per *= 2.; } return r / n; }
vec3 wor(vec2 uv, vec2 per, float s) { vec2 x = uv * per, i = floor(x), f = fract(x); float a = 9., b = 9., id = 0.; for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) { vec2 c = vec2(z, y), w = mod(i + c, per), d = c + .05 + .90 * h2(w, s) - f; float l = dot(d, d); if (l < a) { b = a; a = l; id = h1(w, s + 9.); } else b = min(b, l); } return vec3(sqrt(a), sqrt(b), id); }
struct M { vec3 c; float h, r, a, bump; };

vec3 stoneCol(float id) {   // what a glacier leaves on a beach
  float k = fract(id * 7.31), v = .72 + .56 * fract(id * 23.7); vec3 c = k < .34 ? vec3(.255, .265, .270) : k < .50 ? vec3(.155, .160, .170) : k < .64 ? vec3(.37, .345, .31) : k < .76 ? vec3(.33, .27, .215) : k < .85 ? vec3(.30, .20, .165) : k < .93 ? vec3(.23, .265, .235) : vec3(.56, .54, .50); return c * v; }
// a layer of rounded stones: height of each, or 0 between them
vec2 stones(vec2 u, float per, float s, float keep) { vec2 q = u + .010 * (vec2(fb(u, vec2(9.), 3, s + 40.), fb(u, vec2(9.), 3, s + 50.)) - .5); vec3 w = wor(q, vec2(per), s); float in_ = w.y - w.x, on = step(fract(w.z * 13.7), keep), r = 2.15 * w.x / (w.x + w.y); return vec2(on * sqrt(clamp(1. - r * r, 0., 1.)) * smoothstep(.0, .12, in_) * (.65 + .35 * fract(w.z * 5.3)), w.z); }
float needles(vec2 u, float seed, out float id) { float b = 0.; id = 0.; for (int k = 0; k < 8; k++) { float per = 15. + float(k) * 3.; vec2 q = u * per + float(k) * .37, c = floor(q); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 e = c + vec2(x, y), w = mod(e, per); vec2 o = h2(w, seed + float(k)); float an = h1(w, seed + 20. + float(k)) * 6.283; vec2 d = q - e - o; float al = d.x * cos(an) + d.y * sin(an), ac = d.y * cos(an) - d.x * sin(an) + .10 * al * al; float v = smoothstep(.055, .015, abs(ac)) * step(abs(al), .85) * (.5 + .5 * o.x); if (v > b) { b = v; id = o.y; } } } return b; }

float g_a;
M mat(vec2 u) {
  M m; m.c = vec3(.3); m.h = .5; m.r = .85; m.a = 1.; m.bump = 2.; g_a = -1.; int L = p.layer;
  if (L == 0 || L == 1) {   // pebbles, gravel
    float k = L == 0 ? 1. : 2.1; vec2 s3 = stones(u, floor(78. * k), 5., 1.), s2 = stones(u, floor(40. * k), 3., .72), s1 = stones(u, floor(21. * k), 1., L == 0 ? .50 : .25); float g = fb(u, vec2(170.), 3, 7.), n = fb(u, vec2(60.), 4, 11.);
    m.h = .10 + .18 * s3.x + .05 * g; m.c = mix(vec3(.10, .092, .080) * (.7 + .6 * g), stoneCol(s3.y), smoothstep(.15, .5, s3.x)); float id = s3.y;
    float h = .16 + .36 * s2.x; if (s2.x > .22 && h > m.h) { m.h = h; m.c = stoneCol(s2.y + .13); id = s2.y; } h = .22 + .62 * s1.x; if (s1.x > .20 && h > m.h) { m.h = h; m.c = stoneCol(s1.y + .37); id = s1.y; }
    float vein = smoothstep(.05, .0, abs(fract((u.x * cos(id * 60.) + u.y * sin(id * 60.)) * 16. + n * .7) - .5)) * step(.80, fract(id * 31.)); m.c = mix(m.c, vec3(.55), vein * .7); m.c *= .78 + .44 * n; m.a = smoothstep(.02, .42, m.h) * .75 + .25; m.c *= .55 + .45 * m.a; m.r = .72 + .2 * g; m.bump = L == 0 ? 7. : 4.; }
  else if (L == 2) {   // rock: folded layers with cracks
    vec2 w = u + .05 * vec2(fb(u, vec2(4.), 4, 1.), fb(u, vec2(4.), 4, 9.)); float n = fb(u, vec2(5.), 7, 3.), st = fb(w, vec2(3., 22.), 5, 5.); vec3 c1 = wor(w + .02 * fb(u, vec2(14.), 3, 2.), vec2(5., 9.), 4.), c2 = wor(w, vec2(13., 21.), 6.); float k1 = smoothstep(0., .09, c1.y - c1.x), k2 = smoothstep(0., .11, c2.y - c2.x);
    float some = smoothstep(.45, .7, fb(u, vec2(3.), 4, 41.)); k1 = mix(1., k1, some * .4); k2 = mix(1., k2, (1. - some) * .35); m.h = .45 * n + .40 * st + .12 * k1 * (.8 + .2 * c1.z) + .05 * k2; m.c = mix(vec3(.17, .165, .16), vec3(.36, .345, .32), n * .6 + st * .5) * (.96 + .08 * c1.z); m.c = mix(m.c, vec3(.30, .245, .18), smoothstep(.56, .72, fb(u, vec2(6.), 5, 21.)) * .45); m.c = mix(m.c, vec3(.42, .44, .37), smoothstep(.64, .70, fb(u, vec2(24.), 4, 31.)) * .55);   // rust, lichen
    m.a = (.45 + .55 * k1) * (.65 + .35 * k2); m.c *= .55 + .45 * m.a; m.r = .86; m.bump = 9.; }
  else if (L == 3) { float id, b = needles(u, 3., id), n = fb(u, vec2(6.), 5, 2.), g = fb(u, vec2(90.), 3, 4.); m.c = mix(vec3(.070, .050, .032) * (.6 + .9 * g), mix(vec3(.155, .088, .042), vec3(.25, .17, .09), id), smoothstep(.1, .5, b)); m.c *= .65 + .7 * n; m.h = .25 * n + .25 * g + .45 * b; m.a = .45 + .55 * smoothstep(.15, .6, m.h); m.r = .93; m.bump = 4.; }
  else if (L == 4) { float n = fb(u, vec2(7.), 5, 1.), g = fb(u, vec2(120.), 3, 4.); vec3 w = wor(u, vec2(46.), 2.), w2 = wor(u, vec2(100.), 5.); float cu = (1. - w.x) * .6 + (1. - w2.x) * .4; float id, b = needles(u + .3, 8., id); m.c = mix(vec3(.045, .070, .018), vec3(.155, .205, .055), clamp(cu * .8 + g * .5 - .25, 0., 1.)) * (.7 + .6 * n); m.c = mix(m.c, vec3(.17, .11, .055), b * step(.55, id) * .7); m.h = .35 * n + .5 * cu + .15 * g; m.a = .4 + .6 * smoothstep(.3, .75, cu); m.r = .95; m.bump = 4.; }
  else if (L == 5) { float q = fb(u, vec2(20., 3.), 5, 1.); vec3 w = wor(u + .05 * fb(u, vec2(6.), 3, 5.), vec2(13., 4.), 3.); float c = smoothstep(.02, .30, w.y - w.x); m.h = c * .7 + .3 * q; m.c = mix(vec3(.12, .10, .085), vec3(.42, .36, .30), c * (.45 + .6 * q)); m.a = .4 + .6 * c; m.r = .95; m.bump = 6.; }
  else if (L == 6) {   // a spruce branch lying along u, seen from above
    float al = 0., z = 0.; vec2 q = vec2(u.x, u.y - .5); float jit = 0.; for (int i = -1; i < 17; i++) for (int k = -1; k <= 1; k += 2) {
      float f = (float(i) + .5 + .3 * h1(vec2(i, k), 2.)) / 17.; vec2 o = vec2(max(f, 0.) * .93, 0.); float an = mix(1.05, .55, f) + .25 * (h1(vec2(i, k), 5.) - .5), len = .47 * (1. - f * .86) * (.75 + .35 * h1(vec2(i, k), 3.)) * smoothstep(-.12, .12, f); vec2 d = vec2(cos(an), sin(an) * float(k)); vec2 e = q - o; float a = dot(e, d), c = e.y * d.x - e.x * d.y; if (a < -.01 || a > len + .03) continue;
      float wd = .032 * smoothstep(len + .03, len * .55, a) + .006, comb = fract((a * 1. + abs(c) * -1.1) * 62. + (c > 0. ? .5 : 0.)); float v = abs(c) < .005 ? 1. : abs(c) < wd ? smoothstep(.62, .44, abs(comb - .5) * 1.5) : 0.; if (v > .3) { float zz = .35 + .5 * h1(vec2(i, k), 8.) - abs(c) * 6.; if (zz > z || al < .5) { z = max(zz, .05); al = v; jit = h1(vec2(i, k), 11.) + a * .8; } } }
    float mc = abs(q.y); if (mc < .007 && u.x < .95) { al = 1.; z = 1.; jit = -1.; } float tip = smoothstep(.93, 1., u.x); if (mc < .05 * (1. - tip) && u.x > .80 && u.x < .985) { float comb = fract((u.x - mc * 1.1) * 62.); if (abs(comb - .5) < .3) { al = 1.; z = .8; jit = .9; } }
    m.c = jit < 0. ? vec3(.13, .09, .06) : mix(vec3(.050, .085, .038), vec3(.135, .190, .070), clamp(jit * .75, 0., 1.)) * (.7 + .5 * z); m.h = z; g_a = al; m.r = .7; m.a = .6 + .4 * z; }
  else if (L == 7) {   // a whole spruce for far away
    float v = 1. - u.y, x = (u.x - .5) * 2.; float tier = v * 15. + .35 * sin(x * 5.), t = fract(tier), id = floor(tier); float w = (1. - v) * .86 * (.62 + .46 * (1. - t)) + .012; w *= .82 + .36 * h1(vec2(id, step(0., x)), 3.); float edge = fb(u * vec2(1., 2.), vec2(26., 40.), 4, 2.), al = step(abs(x) + (edge - .5) * .34 * (1. - v * .7), w) * step(.03, v + step(abs(x), .03)); float tex = fb(u, vec2(36., 90.), 3, 6.);
    if (v < .06) al = step(abs(x), .025); m.c = mix(vec3(.040, .068, .032), vec3(.110, .155, .062), clamp((1. - t) * .35 + tex * .9 - .2, 0., 1.)); m.h = .5; g_a = al; m.r = .8; }
  else if (L == 8) { float g = fb(u, vec2(40.), 5, 1.), n = fb(u, vec2(9.), 4, 4.); vec3 w = wor(u, vec2(60.), 3.); float pit = smoothstep(.34, .0, w.x) * step(.88, w.z); m.h = .5 * g + .3 * n - .10 * pit + .2; m.c = vec3(m.h); m.a = 1. - .35 * pit; m.r = .5 + .5 * g; m.bump = 2.2; }
  else { float n = fb(u, vec2(5.), 6, 1.), r = .5 + .5 * sin((u.y * 14. + .6 * fb(u, vec2(3.), 3, 5.)) * 6.2831), g = fb(u, vec2(150.), 2, 4.); m.c = vec3(.200, .185, .140) * (.65 + .6 * n) * (.85 + .3 * g); m.h = .25 * r + .3 * n + .1 * g; m.a = .8 + .2 * r; m.r = .95; m.bump = 2.5; }
  return m;
}
void main() {
  float e = 1. / float(p.res); M m = mat(vUv); float al = g_a;
  if (p.pass == 0) { oC = vec4(m.c, al >= 0. ? al : clamp(m.h, 0., 1.)); return; }
  float hx = mat(fract(vUv + vec2(e, 0.))).h - mat(fract(vUv - vec2(e, 0.))).h, hy = mat(fract(vUv + vec2(0., e))).h - mat(fract(vUv - vec2(0., e))).h; vec3 n = normalize(vec3(-hx, -hy, 2. * e * 100. / max(m.bump, .1)));
  oC = vec4(n.xy * .5 + .5, clamp(m.r, 0., 1.), clamp(m.a, 0., 1.));
}
