// flat noise for walls and panels: marble, travertine, silk, velvet
float n2h(ivec2 p) { uint n = uint(p.x) * 374761393u + uint(p.y) * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; return float((n ^ (n >> 16)) & 0xffffffu) / 16777215.; }
float n2(vec2 p) { vec2 f = floor(p), t = p - f; ivec2 i = ivec2(f); t = t * t * t * (t * (t * 6. - 15.) + 10.); return mix(mix(n2h(i), n2h(i + ivec2(1, 0)), t.x), mix(n2h(i + ivec2(0, 1)), n2h(i + ivec2(1, 1)), t.x), t.y); }
float fb2(vec2 p, int o) { float s = 0., a = .5; for (int i = 0; i < o; i++) { s += a * n2(p); p = vec2(p.x * 1.6 - p.y * 1.2 + 7.3, p.x * 1.2 + p.y * 1.6 + 3.1); a *= .5; } return s; }
float vein1(vec2 p) { vec2 w = vec2(fb2(p * .8 + vec2(11, 0), 3), fb2(p * .8 + vec2(0, 31), 3)); return fb2(p * .6 + w * 1.7, 4) - .455; }
// thin branching veins, 0..1. Divided by the slope, so a vein stays a thin line where the noise is flat
float veins(vec2 p, float sharp) { const float e = .012; float a = vein1(p); vec2 g = (vec2(vein1(p + vec2(e, 0)), vein1(p + vec2(0, e))) - a) / e; float d = abs(a) / (length(g) + .10), w = smoothstep(.34, .60, fb2(p * .9 + 5., 3)); return clamp(w * (exp(-d * sharp * 3.2) + .16 * exp(-d * sharp * .45)), 0., 1.); }
