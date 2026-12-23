// What each material looks like, inside and out. Textures are baked once at startup (bake.frag).
struct Surf { vec3 alb; float rough, metal, ao; vec3 n; float coat; vec3 emit; };
const int L_ASPHALT = 0, L_CONCRETE = 1, L_AGG = 2, L_CLAY = 3, L_WOOD = 4, L_FINE = 5, L_METAL = 6, L_RUBBER = 7, L_PLASTER = 8, L_SHINGLE = 9, L_SIDING = 10, L_FABRIC = 11, L_TERRA = 12, L_GRASS = 13, L_SKIN = 14, L_LEAF = 15, L_BARK = 16, L_CORRUG = 17, L_SOIL = 18, L_BLOCK = 19, L_SPLINT = 20, L_FENCE = 21;

void samp(int layer, vec2 uv, out vec4 a, out vec4 n) { a = texture(tAlb, vec3(uv, float(layer))); n = texture(tNrm, vec3(uv, float(layer))); n.xy = n.xy * 2. - 1.; }
// Triplanar in object space, so the texture stays put on every fragment. g: grain axis for wood-like layers.
void tri(int layer, vec3 p, vec3 n, float scale, float bump, int g, out vec4 alb, out vec4 nr, out vec3 on) {
  vec3 w = pow(abs(n), vec3(8.)); w /= w.x + w.y + w.z; alb = vec4(0.); nr = vec4(0.); vec3 add = vec3(0.); p /= scale; vec4 a, m;
  if (w.x > .02) { bool f = g == 2; samp(layer, f ? p.zy : p.yz, a, m); alb += a * w.x; nr += m * w.x; add += w.x * (f ? vec3(0., m.y, m.x) : vec3(0., m.x, m.y)); }
  if (w.y > .02) { bool f = g != 2; samp(layer, f ? p.xz : p.zx, a, m); alb += a * w.y; nr += m * w.y; add += w.y * (f ? vec3(m.x, 0., m.y) : vec3(m.y, 0., m.x)); }
  if (w.z > .02) { bool f = g != 1; samp(layer, f ? p.xy : p.yx, a, m); alb += a * w.z; nr += m * w.z; add += w.z * (f ? vec3(m.x, m.y, 0.) : vec3(m.y, m.x, 0.)); }
  on = normalize(n + add * bump);
}
float line(float x, float c, float hw, float aa) { return smoothstep(hw + aa, hw - aa, abs(x - c)); }

Surf surface(int m, vec3 o, vec3 on, vec3 wp, uvec4 d, vec3 col, float wear, out vec3 oN) {
  bool inside = (d.w & 1u) != 0u; float r = float(d.z) / 255.; int g = int(d.y); vec3 p = o + vec3(r * 7.3, r * 3.1, r * 5.7); vec4 a, n; Surf s; s.metal = 0.; s.coat = 0.; s.emit = vec3(0.); s.ao = 1.; oN = on;
  // one texture lookup for everybody: first say which picture, where, how large, how bumpy (keeps the compiled shader small)
  int tl = -1, tg = 0; vec3 tp = p; float ts = 1., tb = 1.;
  switch (m) {
    case M_WOOD: case M_FLOOR: case M_SIDING: case M_LACQUER: { bool sd = m == M_SIDING && !inside; tl = inside ? L_SPLINT : sd ? L_SIDING : L_WOOD; ts = sd ? 1.3 : .55; if (sd) tp = o; tb = inside ? 1.6 : m == M_LACQUER ? .08 : m == M_FLOOR ? .25 : .7; tg = g; break; }
    case M_CONCRETE: tl = inside ? L_AGG : L_CONCRETE; tp = o; ts = inside ? .45 : 1.4; tb = inside ? 1.6 : .8; break;
    case M_BRICK: tl = L_CLAY; ts = .35; tb = 1.1; break;
    case M_PLASTER: tl = inside ? L_AGG : L_PLASTER; tp = o; ts = inside ? .25 : 1.1; tb = inside ? .8 : .35; break;
    case M_SHINGLE: tl = inside ? L_ASPHALT : L_SHINGLE; tp = o; ts = inside ? .5 : 1.; tb = 1.2; break;
    case M_TERRA: tl = L_TERRA; ts = .30; tb = .7; break;
    case M_SOIL: tl = L_SOIL; ts = .22; tb = 1.8; break;
    case M_CERAMIC: if (inside) { tl = L_PLASTER; ts = .2; tb = .9; } break;
    case M_PLASTIC: case M_PCB: tl = L_FINE; ts = .16; tb = inside ? .8 : .22; break;
    case M_PAINT: tl = L_METAL; ts = .5; tb = .05; break;
    case M_STEEL: case M_ALU: tl = L_METAL; ts = .4; tb = .16 + wear * .4; tg = g; break;
    case M_RUBBER: tl = L_RUBBER; ts = .25; tb = .8; break;
    case M_FABRIC: tl = L_FABRIC; ts = .14; tb = 1.1; break;
    case M_PAPER: tl = L_PLASTER; ts = .12; tb = .25; break;
    case M_GRASS: tl = L_GRASS; tp = wp; ts = 1.1; tb = 1.3; break;
    case M_SKIN: tl = L_SKIN; ts = .055; tb = .55; break;
    case M_BARK: tl = L_BARK; ts = .7; tb = 1.6; tg = 1; break;
    case M_CORRUG: tl = L_CORRUG; tp = o; ts = 1.2; break;
    case M_BLOCK: tl = L_BLOCK; tp = o; ts = 1.2; tb = 1.2; break;
    case M_IRON: tl = inside ? L_AGG : L_FINE; ts = inside ? .12 : .10; tb = inside ? 1.4 : 1.1; break;
    case M_MELON: if (inside) { tl = L_SOIL; ts = .09; tb = .55; } break;
    case M_FRUIT: tl = inside || g == 4 ? L_SOIL : g == 3 ? L_BARK : L_FINE; ts = inside || g == 4 ? .07 : g == 3 ? .10 : g == 6 ? .035 : .12; tb = inside || g == 4 ? .35 : g == 3 ? 1.3 : g == 6 ? .9 : .10; break;
    case M_WATER: break;
    case M_CRT: case M_LIGHT: case M_LEAF: case M_FOLIAGE: case M_GLASS: break;
    default: tl = L_ASPHALT; tp = wp; ts = 1.15; tb = 1.25; break;
  }
  a = vec4(1.); n = vec4(0., 0., 1., 1.); if (tl >= 0) tri(tl, tp, on, ts, tb, tg, a, n, oN);
  if (m == M_WOOD || m == M_FLOOR || m == M_SIDING || m == M_LACQUER) {
    vec3 wood = a.rgb * vec3(.80, .56, .33) * 1.5; s.alb = inside ? wood : m == M_LACQUER ? col * mix(1., a.r * 1.6, .35) : col * a.rgb * 1.55; s.rough = inside ? .85 : m == M_LACQUER ? .16 : m == M_FLOOR ? .28 + .25 * n.z : m == M_SIDING ? .55 : .45 + .4 * n.z; if (m == M_LACQUER && !inside) s.coat = .7; s.ao = n.w;
  } else if (m == M_CONCRETE) { s.alb = col * a.rgb * 1.6; s.rough = n.z; s.ao = n.w; }
  else if (m == M_BRICK) {
    s.alb = (inside ? col * 1.25 : col) * a.rgb * 1.7; s.rough = .9; s.ao = n.w;
    if (!inside) {   // running bond: 215 x 75 mm with 10 mm joints
      bool ax = abs(on.x) > abs(on.z); float al = ax ? o.z + .1075 : o.x, y = (o.y - .10) / .075, row = floor(y), fx = al / .215 + .5 * mod(row, 2.); vec2 c = vec2(fract(fx), fract(y)), q = min(c, 1. - c) * vec2(.215, .075); float w = fwidth(o.x) + fwidth(o.y) + fwidth(o.z), h = hash(vec2(floor(fx), row) + (ax ? 31. : 0.));
      s.alb *= mix(.62, 1.30, h); float mt = 1. - smoothstep(.0045 - w * .5, .0062 + w * .7, min(q.x, q.y) + (a.a - .5) * .003); mt *= mix(1., .55, clamp(w * 40., 0., 1.)); if (abs(on.y) > .6) mt = smoothstep(.25, .45, vnoise(p.xz * 40.)); s.alb = mix(s.alb, vec3(.47, .45, .41) * (.65 + .5 * a.a), mt); s.ao *= 1. - .25 * mt; }
  } else if (m == M_PLASTER) { s.alb = inside ? vec3(.80, .79, .76) * (.75 + .5 * a.a) : col * a.rgb * 1.25; s.rough = .92; s.ao = n.w; }
  else if (m == M_SHINGLE) { s.alb = col * a.rgb * 1.6; s.rough = .93; s.ao = n.w; }
  else if (m == M_TERRA) { s.alb = col * a.rgb * (inside ? 1.75 : 1.45); s.rough = inside ? .95 : .78; s.ao = n.w; }
  else if (m == M_SOIL) { s.alb = col * a.rgb * 1.6; s.rough = 1.; s.ao = n.w; }
  else if (m == M_CERAMIC) { if (inside) { s.alb = vec3(.80, .78, .73) * a.rgb * 1.25; s.rough = .8; } else { s.alb = col * .92; s.rough = .09; s.coat = 0.; } }
  else if (m == M_PLASTIC || m == M_PCB) { s.alb = col * (inside ? 1.15 : 1.) * mix(1., a.r * 2., .25); s.rough = inside ? .65 : .36 + .18 * n.z; if (m == M_PCB && !inside) { vec2 q = abs(on.y) > .5 ? o.xz : o.zy; float tr = step(.62, vnoise(floor(q * 260.) * vec2(.31, 3.1))); s.alb = mix(col, vec3(.55, .40, .15), tr * .5); s.rough = .3; } }
  else if (m == M_PAINT) {
    float ch = vnoise(p.xy * 45. + p.z * 31.) * .5 + vnoise(p.yz * 120. + p.x * 77.) * .5, w = inside ? 1. : smoothstep(.62, .70, ch * .75 + wear * .62 - .10); vec3 fl = col * (1. + .10 * (vnoise(p.xy * 900. + p.zz * 600.) - .5));
    s.alb = mix(fl, vec3(.46, .45, .44) * a.rgb * 1.8, w); s.metal = w * .9; s.rough = mix(.30, .42 + .2 * n.z, w); s.coat = (1. - w) * (1. - .5 * wear); float du = smoothstep(.35, .75, fbm(p.xz * 2.3 + p.y)) * smoothstep(.8, .2, o.y); s.alb = mix(s.alb, vec3(.24, .21, .17), du * .16 * (1. - w)); s.coat *= 1. - du * .35;
  } else if (m == M_STEEL || m == M_ALU) { s.metal = 1.; s.alb = col * mix(1., a.r * 2., .4); s.rough = (m == M_ALU ? .26 : .30) + .30 * n.z + .15 * wear; if (dot(col, vec3(.33)) < .12) { s.metal = .4; s.rough += .2; } float ed = smoothstep(.40, .66, wear + (a.r - .5) * .35); s.alb = mix(s.alb, max(col, vec3(.44, .43, .42)) * (.8 + .5 * a.r), ed); s.metal = mix(s.metal, 1., ed); s.rough = mix(s.rough, .33, ed); s.ao = n.w; }   // rubbed bright along the edges
  else if (m == M_RUBBER) { s.alb = col * a.rgb * 2.; s.rough = .82; s.ao = n.w; }
  else if (m == M_FABRIC) { s.alb = col * a.rgb * 1.7; s.rough = .97; s.ao = n.w; }
  else if (m == M_CRT) { s.alb = inside ? vec3(.35, .42, .38) : col; s.rough = inside ? .12 : .05; if (!inside && min(col.r, min(col.g, col.b)) > .80) { s.metal = 1.; s.alb = vec3(.93); s.rough = .015; } }   // near white is a mirror
  else if (m == M_FRUIT) {   // g: 0 apple, 1 banana, 2 pineapple, 3 coconut, 4 bread and cream, 5 pumpkin, 6 citrus
    float n1 = vnoise(p.xy * 60. + p.z * 43.), n2 = vnoise(p.yz * 210. + p.x * 170.), tx = .72 + .55 * a.r; s.coat = 0.; s.rough = .4;
    if (inside) { vec3 fl = g == 0 ? vec3(.86, .80, .56) : g == 1 ? vec3(.90, .84, .62) : g == 2 ? vec3(.90, .68, .16) : g == 3 ? vec3(.24, .14, .07) : g == 4 ? col * 1.05 : g == 5 ? vec3(.88, .48, .13) : mix(col, vec3(.95, .62, .20), .35); s.alb = fl * tx * mix(.90, 1.08, n1); s.rough = g == 3 ? .9 : g == 4 ? .7 : .28; s.coat = g == 3 || g == 4 ? 0. : .3; }
    else if (g == 0) { s.alb = mix(col, col * vec3(1.1, 1.8, 1.4) + vec3(.03, .03, .01), smoothstep(.35, .95, n1) * .6); s.alb = mix(s.alb, vec3(.60, .42, .20), smoothstep(.86, .95, n2) * .35); s.rough = .24; s.coat = .55; }
    else if (g == 1) { s.alb = mix(col, vec3(.16, .085, .03), smoothstep(.70, .82, n1 * .55 + n2 * .5) * .85); s.alb = mix(s.alb, vec3(.46, .50, .12), smoothstep(.6, .95, vnoise(p.xz * 14.)) * .22); s.rough = .42; s.coat = .12; }
    else if (g == 2) { float an = atan(o.z, o.x) / (2. * PI), y = o.y * 34.; vec2 q = vec2(an * 13. + y * .5, an * 13. - y * .5), e = abs(fract(q) - .5); float ed = max(e.x, e.y), eye = length(fract(q) - .5); s.alb = mix(vec3(.78, .50, .13), vec3(.30, .27, .08), smoothstep(.25, .48, ed)); s.alb = mix(s.alb, vec3(.12, .07, .03), smoothstep(.43, .49, ed)); s.alb = mix(s.alb, vec3(.24, .12, .05), smoothstep(.13, .07, eye)); s.alb *= .75 + .5 * n2; s.ao = mix(1., .45, smoothstep(.36, .5, ed)); s.rough = .6; }
    else if (g == 3) { s.alb = col * mix(vec3(dot(a.rgb, vec3(.4, .4, .2))), a.rgb, .35) * 4.2 * (.7 + .6 * vnoise(vec2(atan(o.z, o.x) * 60., p.y * 500.))); s.rough = .97; s.ao = n.w; }
    else if (g == 4) { s.alb = col * tx * mix(.94, 1.05, n2); s.rough = .62; }
    else if (g == 5) { s.alb = col * mix(.80, 1.14, n1) * mix(.93, 1.05, n2) * (1. - .45 * pow(abs(cos(atan(o.z, o.x) * 5.)), 7.)); s.alb = mix(s.alb, vec3(.78, .56, .20), smoothstep(.72, .95, vnoise(p.xz * 17. + p.y * 9.)) * .35); s.rough = .38; s.coat = .22; }
    else { s.alb = col * mix(.88, 1.08, n1); s.rough = .33; s.coat = .30; }
  }
  else if (m == M_LIGHT) { s.alb = col * .85; s.rough = .10; s.emit = (inside || U.mode.x > 1.5) ? vec3(0.) : col * smoothstep(.6, 1., max(col.r, max(col.g, col.b))) * .55; }
  else if (m == M_PAPER) { s.alb = col * a.rgb * 1.2; s.rough = .85; if (abs(on.y) < .6 && o.y > .036 && o.y < .1225 && length(o.xz) < .038 && length(o.xz) > .03) { float an = atan(o.z, o.x) / PI, y = (o.y - .036) / .086; float bd = step(abs(y - .5), .47) * step(.43, abs(y - .5)), md = smoothstep(.27, .26, length(vec2(fract(an * 1.5) - .5, (y - .52) * .62))), ln = step(.5, fract(y * 11.)) * step(abs(y - .16), .09) * step(.45, hash(floor(vec2(an * 90., y * 11.)))); s.alb = mix(s.alb, vec3(.42, .045, .035), max(bd, md)); s.alb = mix(s.alb, vec3(.75, .55, .20), smoothstep(.185, .175, length(vec2(fract(an * 1.5) - .5, (y - .52) * .62)))); s.alb = mix(s.alb, vec3(.12), ln * .8); } }
  else if (m == M_LEAF) { s.alb = col; s.rough = .42; }
  else if (m == M_GRASS) { s.alb = a.rgb * mix(vec3(1.), vec3(1.35, 1.15, .7), fbm(wp.xz * .35)); s.rough = .95; s.ao = n.w; }
  else if (m == M_SKIN) { s.alb = col * a.rgb * 1.5; s.rough = .46 + .1 * n.z; s.ao = n.w; }
  else if (m == M_BARK) { s.alb = a.rgb * 1.2; s.rough = .95; s.ao = n.w; }
  else if (m == M_CORRUG) { s.alb = col * a.rgb * 1.6; s.rough = .5; s.metal = .25; s.ao = n.w; }
  else if (m == M_BLOCK) { s.alb = col * a.rgb * 1.6; float gr = fbm(vec2(o.x + o.z, o.y * .35) * 1.3); s.alb *= mix(1.05, .62, smoothstep(.45, .8, gr) * smoothstep(7., 0., o.y)); s.rough = .92; s.ao = n.w; }
  else if (m == M_FOLIAGE) { s.alb = col; s.rough = .6; }
  else if (m == M_WATER) { s.alb = col * .3; s.rough = .04; }
  else if (m == M_IRON) {   // cast iron: thick paint over a rough casting, bright grey grains where it snapped
    float ch = vnoise(p.xy * 38. + p.z * 23.) * .5 + vnoise(p.yz * 95. + p.x * 61.) * .5, w = inside ? 1. : smoothstep(.66, .72, ch * .8 + wear * .6 - .06); s.alb = mix(col * mix(.85, 1.1, a.r), vec3(.40, .39, .38) * a.rgb * 1.7, w); s.metal = inside ? .85 : w * .6; s.rough = mix(.38, inside ? .55 : .8, w); s.coat = (1. - w) * .5; s.ao = n.w;
  }
  else if (m == M_MELON) {   // built around (0, .142, 0) with half axes .185 .142 .142, so every shard knows how deep it was
    vec3 q = o - vec3(0., .142, 0.); float e = length(q / vec3(.185, .142, .142)); if (e > 1.35) { s.alb = vec3(.72, .07, .06); s.rough = .25; }
    else if (!inside) { float an = atan(q.y, q.z) / PI * 5.5, wob = .55 * (vnoise(vec2(q.x * 42., an * 2.)) - .5) + .35 * (vnoise(vec2(q.x * 110., an * 5.)) - .5), st = abs(fract(an + wob * .8) - .5) * 2., dk = smoothstep(.44, .62, st); vec3 lt = mix(vec3(.24, .40, .12), vec3(.36, .50, .20), vnoise(vec2(q.x * 160., an * 14.))); s.alb = mix(lt, vec3(.018, .075, .022), dk); float sc = smoothstep(.94, .99, abs(q.x) / .185); s.alb = mix(s.alb, vec3(.26, .20, .10), sc); s.rough = .32; s.coat = .35; }
    else { float w = .02 * (vnoise(q.yz * 60.) - .5), k = e + w; vec3 fl = mix(vec3(.86, .10, .075), vec3(.62, .030, .035), smoothstep(.2, .75, vnoise(q.xy * 55. + q.z * 47.))) * (.75 + .5 * a.r); s.alb = mix(fl, vec3(.88, .42, .32), smoothstep(.80, .87, k)); s.alb = mix(s.alb, vec3(.78, .84, .58), smoothstep(.865, .905, k)); s.alb = mix(s.alb, vec3(.06, .17, .045), smoothstep(.962, .975, k));
      vec3 c = q / vec3(.019, .015, .015), ci = floor(c), cf = fract(c) - .5; float h = hash(ci.xy + ci.z * 17.3); vec3 sd = (cf - (vec3(hash(ci.yz + ci.x * 5.), hash(ci.zx + ci.y * 9.), h) - .5) * .4) * vec3(.9, 1.7, 1.2); float seed = smoothstep(.30, .25, length(sd)) * step(.60, h) * smoothstep(.34, .42, k) * smoothstep(.80, .74, k); s.alb = mix(s.alb, h > .92 ? vec3(.75, .62, .42) : vec3(.022, .014, .010), seed); s.rough = mix(.24, .5, smoothstep(.87, .93, k)); s.coat = .5 * (1. - smoothstep(.85, .92, k)); }
  }
  else {   // the lot itself
    vec2 q = wp.xz; vec4 a2 = texture(tAlb, vec3(q * .21 + .37, float(L_ASPHALT))); float big = fbm(q * .16), mid = fbm(q * .9 + 4.); s.alb = a.rgb * mix(.72, 1.28, big) * mix(.88, 1.12, a2.a) * 1.12; s.rough = clamp(n.z + .02, .5, 1.); s.ao = n.w; float aa = fwidth(q.x) + fwidth(q.y);
    // resurfaced patches, sealed cracks, oil under the bays
    vec2 pc = floor(q / vec2(9., 7.)), pf = fract(q / vec2(9., 7.)); if (hash(pc + 3.) > .72) { vec2 w = vec2(.22, .28) * (.6 + hash(pc)); vec2 e = abs(pf - .5) - w; float inn = smoothstep(.006, -.006, max(e.x, e.y)); s.alb *= mix(1., .62, inn); float ed = smoothstep(.012, .0, abs(max(e.x, e.y))); s.alb *= 1. - .35 * ed; }
    vec2 cq = q * .22 + .25 * vec2(fbm(q * .7), fbm(q * .7 + 40.)); vec2 ci = floor(cq), cf = fract(cq); float d1 = 9., d2 = 9.; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 c = vec2(x, y), h = c + vec2(hash(ci + c), hash(ci + c + 71.)) - cf; float dd = dot(h, h); if (dd < d1) { d2 = d1; d1 = dd; } else d2 = min(d2, dd); } float ck = sqrt(d2) - sqrt(d1), wob = .012 + .02 * vnoise(q * 3.); float crack = smoothstep(wob + aa * .1, wob * .3, ck) * smoothstep(.38, .55, fbm(q * .13 + 9.)); s.alb *= 1. - .72 * crack; s.rough = mix(s.rough, .55, crack * .7); s.ao *= 1. - .3 * crack;
    // bay lines: two rows facing each other across an aisle
    float ln = 0.; float wear2 = smoothstep(.30, .62, a.a * .55 + mid * .6); vec2 b = vec2(abs(q.x), q.y); for (int k = 0; k < 2; k++) { float z0 = k == 0 ? -17.5 : 12.5, z1 = z0 + 5.2; if (b.x < 23.4 && q.y > z0 - .1 && q.y < z1 + .1) { float cell = 2.6, fx = q.x - cell * floor(q.x / cell + .5); ln = max(ln, line(fx, 0., .055, aa * .6) * step(z0, q.y) * step(q.y, z1)); ln = max(ln, line(q.y, k == 0 ? z0 : z1, .055, aa * .6)); } }
    { vec2 e = q - vec2(-10.2 + 20.4 * step(0., q.x), -2.); e.x = -e.x * (q.x > 0. ? 1. : -1.); float sh = line(e.y, 0., .07, aa * .6) * step(abs(e.x), 1.1); float hd = step(0., e.x - .55) * step(e.x, 1.25) * smoothstep(aa, -aa, abs(e.y) - (1.25 - e.x) * .55); ln = max(ln, max(sh * step(e.x, .6), hd)); }
    ln *= wear2; s.alb = mix(s.alb, vec3(.74, .73, .68) * (.55 + .6 * a.a), ln * .86); s.rough = mix(s.rough, .62, ln * .6);
    vec2 bay = vec2(floor(q.x / 2.6) + .5, 0.) * 2.6; if (abs(q.x) < 23.4) { for (int k = 0; k < 2; k++) { vec2 oc = vec2(bay.x + (hash(bay + 5.) - .5) * .7, k == 0 ? -14. : 16.); float rr = length((q - oc) * vec2(1., .8)) + .5 * (mid - .5); float oil = smoothstep(.55, .12, rr) * step(.45, hash(bay + float(k) * 9.)); s.alb *= 1. - .62 * oil; s.rough = mix(s.rough, .34, oil * .7); } }
    // what is left of last night's rain
    float pu = smoothstep(.635, .675, fbm(q * .23 + 31.) + .06 * (big - .5) - .06 * a.a - .035 * ln); s.alb *= mix(1., .42, smoothstep(.55, .67, fbm(q * .23 + 31.)) * .75); s.rough = mix(s.rough, .035, pu); oN = normalize(mix(oN, vec3(0., 1., 0.), pu * .97)); s.ao = mix(s.ao, 1., pu);
  }
  return s;
}
