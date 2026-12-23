// wear.glsl - accidents of the hand, of handling, of time and of the photograph. Only the camera uses it (lens.frag); the painting itself
// is never touched. Everything depends on the place on the canvas in mm and on one number for the arrangement, never on pixels, so the
// preview and a file of any size show the same marks. What changes the relief changes its slope, and the lights of the scene do the rest.
#define WR(i) ph.wr[(i) >> 2][(i) & 3]
float aaMM = 0.1;  // how many mm of the canvas a pixel covers
float shine_ = 0.0;
vec2 wOff; uint wSeed;
float wh(ivec2 p, int k) { return hash3(p, wSeed + uint(k)); }
// two grids across each other, so that no squares show
float wn(vec2 p) { return clamp(0.5 + 0.66 * (vnoise(p + wOff) + vnoise(vec2(0.62 * p.x + 0.78 * p.y, 0.62 * p.y - 0.78 * p.x) * 1.09 + wOff.yx) - 1.0), 0.0, 1.0); }
vec3 wAt(vec2 c) { return S_(clamp(c, lim_.xy + 0.5, lim_.zw - 0.5)).rgb; }
// A line or a dot thinner than a pixel does not vanish, it gets fainter
float thin_(float d, float w) { return clamp((w - abs(d)) / aaMM + 0.5, 0.0, 1.0) * min(1.0, 2.0 * w / aaMM); }
vec2 turned(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(c * p.x + s * p.y, c * p.y - s * p.x); }
vec2 back(vec2 p, float a) { return turned(p, -a); }
// the bare support, as resolve.comp shows it
vec3 bareColor() {
    vec4 r0 = g.supR[0], r1 = g.supR[1]; const float k = 0.13; r0 = 0.96 * (1.0 - k) * r0 / (1.0 - k * r0) + 0.0165; r1 = 0.96 * (1.0 - k) * r1 / (1.0 - k * r1) + 0.0165;
    return max(vec3(dot(r0, g.W[0]) + dot(r1, g.W[1]), dot(r0, g.W[2]) + dot(r1, g.W[3]), dot(r0, g.W[4]) + dot(r1, g.W[5])), vec3(0.01));
}
// Only what is darker than its surroundings, 1.6 mm around: lines and edges, but not flat areas
vec3 linesAt(vec2 c) { const float e = 8.0 * Z; vec3 m = 0.25 * (wAt(c + vec2(e, 0)) + wAt(c - vec2(e, 0)) + wAt(c + vec2(0, e)) + wAt(c - vec2(0, e))); return clamp((wAt(c) + 0.01) / (m + 0.01), vec3(0.03), vec3(1)); }
// distance to the nearest crack of a dry mud pattern, and the way to it
float cracks(vec2 q, int k, out vec2 to) {
    ivec2 c = ivec2(floor(q)); float d1 = 9.0; vec2 a = vec2(0); ivec2 ia = c; for (int i = 0; i < 9; i++) { ivec2 e = c + ivec2(i % 3, i / 3) - 1; vec2 o = vec2(e) + 0.12 + 0.76 * vec2(wh(e, k), wh(e, k + 1)) - q; if (dot(o, o) < d1) { d1 = dot(o, o); a = o; ia = e; } }
    float d = 9.0; to = vec2(0); for (int i = 0; i < 25; i++) { ivec2 e = ia + ivec2(i % 5, i / 5) - 2; if (e == ia) continue; vec2 o = vec2(e) + 0.12 + 0.76 * vec2(wh(e, k), wh(e, k + 1)) - q, n = normalize(o - a); float m = dot(0.5 * (a + o), n); if (m < d) { d = m; to = n; } } return d;
}
float crumple(vec2 q) { vec2 a = q / 34.0, b = turned(q, 1.1) / 21.0; a += 0.35 * vec2(wn(a * 1.7 + 5.0), wn(a * 1.7 + 25.0)); return 3.4 * abs(wn(a) - 0.5) + 1.7 * abs(wn(b + 60.0) - 0.5) + 0.6 * wn(q / 9.0); }

void worn(vec2 c, vec4 lim, inout vec4 s, inout vec2 sl) {
    if (ph.wr[6].w < 0.5) return;
    const float seed_ = ph.wr[6].z; wSeed = uint(seed_) * 7919u + 17u; wOff = vec2(hash2(ivec2(int(seed_), 3)), hash2(ivec2(int(seed_), 8))) * 700.0;
    const float mm = 5.0 * Z; const vec2 q = (c - lim.xy) / mm, E = (lim.zw - lim.xy) / mm; const float rim = min(min(q.x, q.y), min(E.x - q.x, E.y - q.y)); const vec3 G = bareColor(); vec3 col = s.rgb; vec3 k = vec3(1); float w;

    // ---- marks of the hand. They work on the picture itself, so first of all it is looked at again a little to the side.
    if ((w = WR(2)) > 0.0) { // line weight: dark lines swell or thin out along their way
        const float n = clamp(2.6 * (wn(q / 7.0) - 0.5), -1.0, 1.0), e = (0.10 + 0.22 * abs(n)) * mm * min(1.0, 0.5 + w); vec3 a = wAt(c + vec2(e, 0)), b = wAt(c - vec2(e, 0)), d = wAt(c + vec2(0, e)), f = wAt(c - vec2(0, e));
        col = mix(col, n > 0.0 ? min(min(a, b), min(d, f)) : max(max(a, b), max(d, f)), min(1.0, abs(n) * w * 1.3)); }
    if ((w = WR(5)) > 0.0) { // blending: rubbed soft here, left raw there
        const float m = smoothstep(0.46, 0.56, 0.75 * wn(q / 17.0 + 9.0) + 0.25 * wn(q / 3.5)); if (m > 0.0) { vec3 a = col; for (int i = 0; i < 10; i++) { float t = float(i) * 2.4; a += wAt(c + vec2(cos(t) * 1.6, sin(t)) * sqrt((float(i) + 0.5) / 10.0) * 1.5 * mm); } col = mix(col, a / 11.0, m * w); } }
    if ((w = WR(0)) > 0.0) { const float a = 6.28 * wn(q / 60.0 + 31.0); col *= pow(linesAt(c + vec2(cos(a), sin(a)) * (0.7 + 0.7 * wn(q / 25.0)) * mm), vec3(0.85 * w * smoothstep(0.38, 0.55, wn(q / 21.0 + 77.0)))); }
    if ((w = WR(1)) > 0.0) { const vec2 o = turned(q - 0.5 * E, 0.022 * (wh(ivec2(1), 5) - 0.5)) * (1.0 + 0.03 * (wh(ivec2(2), 5) - 0.5)) + 0.5 * E + 6.0 * (vec2(wh(ivec2(3), 5), wh(ivec2(4), 5)) - 0.5) + vec2(2.2, -1.6); col *= pow(linesAt(lim.xy + o * mm), vec3(0.42 * w * smoothstep(0.25, 0.6, wn(q / 28.0 + 13.0)))); }
    // from here on: how much covers the ground, as a density that can grow and shrink
    const vec3 den = clamp(col / G, vec3(0.002), vec3(3)); const float there = smoothstep(0.03, 0.45, dot(abs(log(den)), vec3(0.34)));
    const float pit = WR(6) + WR(8) + WR(9) > 0.0 ? supportH(q * 5.0, g.sup[1].x, g.sup[1].y, 1.0) : 0.0; float bare_ = 0.0;
    if ((w = WR(3)) > 0.0) { // hatching: some strokes heavier, some lighter, in one direction here and another there
        const vec2 a = turned(q, 0.8), b = turned(q, -0.5); const float m = smoothstep(0.42, 0.58, wn(q / 26.0 + 3.0)), n = mix(0.7 * wn(vec2(a.x * 0.05, a.y * 0.9)) + 0.3 * wn(vec2(a.x * 0.09, a.y * 2.3)), 0.7 * wn(vec2(b.x * 0.05, b.y * 0.8) + 40.0) + 0.3 * wn(vec2(b.x * 0.09, b.y * 2.1) + 40.0), m); k *= max(1.0 + 2.6 * w * (n - 0.5), 0.1); }
    if ((w = WR(4)) > 0.0) { // overlaps: a stroke went over the same place twice
        const ivec2 i0 = ivec2(floor(q / 34.0)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 20) > 0.35 + 0.5 * w) continue; vec2 p = turned(q - (vec2(e) + vec2(wh(e, 21), wh(e, 22))) * 34.0, -0.6 + 1.2 * wh(e, 23)); const float L = 9.0 + 14.0 * wh(e, 24), R = 1.4 + 2.6 * wh(e, 25); p.y += 0.7 * sin(p.x * 0.11 + 6.0 * wh(e, 26)); const float d = max(abs(p.x) - L - 1.2 * wn(vec2(p.y * 1.4, 5.0)), abs(p.y) - R - 0.25 * wn(vec2(p.x * 0.5, 9.0))); k += w * (0.55 * smoothstep(0.15, -0.15, d) + 0.35 * smoothstep(0.35, 0.0, abs(d + 0.25))); } }
    if ((w = WR(7)) > 0.0) { // pooling: dark rims where wet color stopped, and drops that stood too long
        const float e = 5.5 * Z; const vec3 a = 0.25 * (wAt(c + vec2(e, 0)) + wAt(c - vec2(e, 0)) + wAt(c + vec2(0, e)) + wAt(c - vec2(0, e))); const float rise = clamp((dot(a, vec3(0.33)) + 0.01) / (dot(col, vec3(0.33)) + 0.01) - 1.0, 0.0, 1.5); k += w * 0.9 * rise * smoothstep(0.3, 0.6, wn(q / 12.0 + 90.0));
        const ivec2 i0 = ivec2(floor(q / 11.0)); for (int i = 0; i < 9; i++) { ivec2 o = i0 + ivec2(i % 3, i / 3) - 1; if (wh(o, 30) > 0.5 * w) continue; const vec2 p = q - (vec2(o) + vec2(wh(o, 31), wh(o, 32))) * 11.0; const float R = (0.9 + 2.6 * wh(o, 33)) * (0.75 + 0.5 * wn(q / 1.9)), d = length(p * vec2(1, 0.8)) / R; const float in_ = smoothstep(1.03, 0.93, d); k += in_ * w * (0.35 + 0.9 * smoothstep(0.7, 0.98, d)); s.a = mix(s.a, max(s.a, 0.5), in_ * w * there * 0.7); } }
    // Fading: red pigments go first, so what they swallow - green - comes back most. Carbon and graphite are gray, and light does nothing to them.
    if ((w = WR(21)) > 0.0) { const vec3 a = abs(log(den)); const float hue = smoothstep(0.15, 0.6, 1.0 - min(a.x, min(a.y, a.z)) / max(max(a.x, max(a.y, a.z)), 0.02)); k *= 1.0 - w * mix(vec3(0.10), vec3(0.45, 0.62, 0.52), hue); }
    col = G * pow(den, k); if (WR(21) > 0.0) col = mix(col, vec3(dot(col, vec3(0.3, 0.6, 0.1))), 0.25 * WR(21));
    if ((w = WR(6)) > 0.0) { // dry brush: the hairs run out of paint and skip the hollows
        const float a = 0.5 * (wn(q / 80.0) - 0.5); const vec2 p = turned(q, a); const float n = 0.6 * wn(vec2(p.x * 0.035, p.y * 1.5)) + 0.4 * wn(vec2(p.x * 0.08, p.y * 4.2)); bare_ = max(bare_, smoothstep(1.0, 1.22, n + 0.55 * w - 0.45 * pit + 0.45 * smoothstep(0.35, 0.7, wn(q / 19.0 + 50.0)))); }
    if ((w = WR(9)) > 0.0) bare_ = max(bare_, smoothstep(0.62, 0.95, w * 0.75 - 0.75 * pit + 0.5 * (wn(q / 6.0 + 8.0) - 0.35)));
    if ((w = WR(8)) > 0.0) { const vec3 U = G * mix(vec3(0.60, 0.33, 0.17), vec3(0.46, 0.36, 0.24), wn(q / 30.0)); const vec2 a = turned(q, 0.9 * (wn(q / 70.0 + 4.0) - 0.5)); const float n = 0.40 * wn(q / 15.0 + 21.0) + 0.40 * wn(vec2(a.x * 0.05, a.y * 1.1) + 6.0) + 0.20 * wn(vec2(a.x * 0.15, a.y * 3.6)); const float thin = smoothstep(0.62, 1.02, n + 0.38 * w - 0.26 * pit); col = mix(col, mix(U, col, 0.25), 0.8 * there * thin); bare_ *= 0.9; col = mix(col, U, bare_ * there * 0.7 * w); bare_ *= 1.0 - 0.7 * w; }
    col = mix(col, G * 0.97, bare_ * 0.92 * there); s.a *= 1.0 - bare_ * 0.7;

    // ---- handling
    if ((w = WR(10)) > 0.0) { // a sleeve or the side of a hand drags the color along
        const ivec2 i0 = ivec2(floor(q / 58.0)); for (int i = 0; i < 9; i++) {
            ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 40) > 0.35 + 0.6 * w) continue; const float a = -0.5 + 1.3 * wh(e, 41), L = 10.0 + 16.0 * wh(e, 42), R = 3.5 + 6.0 * wh(e, 43); vec2 p = turned(q - (vec2(e) + vec2(wh(e, 44), wh(e, 45))) * 58.0, a); p.y += p.x * p.x * 0.006; if (abs(p.x) > L || abs(p.y) > R * 1.3) continue;
            const float hair = 0.6 * wn(vec2(p.x * 0.03, p.y * 1.2)) + 0.4 * wn(vec2(p.x * 0.06, p.y * 3.4)), m = w * smoothstep(L, L * 0.35, abs(p.x)) * smoothstep(1.25, 0.6, abs(p.y) / R + 0.4 * (hair - 0.5)) * (0.45 + 0.9 * hair); vec3 d = vec3(0); for (int j = 0; j < 9; j++) d += log(clamp(wAt(c - back(vec2(float(j) * 1.7 + 0.3, 0.12 * p.y / R), a) * mm) / G, vec3(0.01), vec3(1.5))) / 9.0;
            col = mix(col, G * pow(clamp(col / G, vec3(0.002), vec3(3)), vec3(0.55)) * exp(0.75 * d), min(1.35 * m, 0.95)); } }
    if ((w = WR(13)) > 0.0) { // where an eraser went the drawing is pale and the paper a little gray
        const ivec2 i0 = ivec2(floor(q / 62.0)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 50) > 0.25 + 0.5 * w) continue; vec2 p = turned(q - (vec2(e) + vec2(wh(e, 51), wh(e, 52))) * 62.0, 3.1 * wh(e, 53)); const float L = 6.0 + 9.0 * wh(e, 54); p.x += 0.5 * p.y; const float hair = 0.6 * wn(vec2(p.x * 0.55, p.y * 0.05)) + 0.4 * wn(vec2(p.x * 1.6, p.y * 0.1)), m = w * smoothstep(7.5, 5.0, abs(p.y) + 5.0 * hair) * smoothstep(L, L - 2.5, abs(p.x)) * (0.45 + 0.75 * hair); col = mix(col, G * pow(clamp(col / G, vec3(0.002), vec3(3)), vec3(0.45)) * 0.93, 0.8 * m); } }
    if ((w = WR(12)) > 0.0) { // grease from skin: it turns paper a little see-through, yellow and shiny, mostly where a sheet is held
        const float m = w * smoothstep(0.42, 0.95, 0.6 * wn(q / 17.0 + 66.0) + 0.4 * wn(q / 7.0 + 12.0) + 0.24 * exp(-max(rim, 0.0) / 16.0)); col = pow(max(col, vec3(0)), vec3(1.0 + 0.22 * m)) * mix(vec3(1), vec3(0.97, 0.91, 0.76), m); s.a = mix(s.a, 0.62, m * 0.7); shine_ = max(shine_, m); }
    if ((w = WR(11)) > 0.0) {
        const ivec2 i0 = ivec2(floor(q / 40.0)); for (int i = 0; i < 9; i++) {
            ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 60) > 0.25 + 0.65 * w) continue; vec2 p = turned(q - (vec2(e) + vec2(wh(e, 61), wh(e, 62))) * 40.0, 6.28 * wh(e, 63)); const float R = 7.0 + 2.0 * wh(e, 64), l = length(p * vec2(1.0, 0.74)) / R; if (l > 1.1) continue;
            // ridges half a millimeter apart run round a core above the middle, and flatten out below it
            const vec2 o = p + vec2(0.8, 2.0); const float loop_ = length(vec2(o.x, o.y * (o.y > 0.0 ? 0.42 : 0.9))) + 1.1 * wn(p / 4.5 + 19.0) + 0.35 * wn(p / 1.5), ridge = mix(0.5, smoothstep(0.3, 0.7, 0.5 + 0.5 * sin(6.2832 * loop_ / 0.52)), clamp(1.6 - 4.5 * aaMM, 0.0, 1.0));
            const float touch = smoothstep(1.05, 0.72, l + 0.3 * (wn(p / 2.6 + 4.0) - 0.5)) * smoothstep(0.12, 0.5, wn(p / 3.2 + 44.0) + 0.15) * ridge * w; const bool sooty = wh(e, 65) < 0.65; if (sooty) { const float dark = dot(col, vec3(0.33)) / dot(G, vec3(0.33)); col = mix(col, G * mix(0.45, 0.30, wh(e, 66)), 0.62 * touch * mix(0.35, 1.0, dark)); } s.a = mix(s.a, 0.7, touch * (sooty ? 0.25 : 0.7)); if (!sooty) col *= 1.0 - 0.14 * touch; } }
    if ((w = WR(15)) > 0.0) { // drips and splashes that dried from the edge inward, and once a cup
        vec3 st = vec3(0); const vec3 tea = vec3(0.16, 0.36, 0.80); const ivec2 i0 = ivec2(floor(q / 24.0)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 70) > 0.15 + 0.55 * w) continue; const float z = wh(e, 73), R = (0.35 + 4.0 * z * z * z) * (0.86 + 0.28 * wn(q / (0.6 + 2.5 * z))), d = distance(q, (vec2(e) + vec2(wh(e, 71), wh(e, 72))) * 24.0) / R; st += tea * w * (0.30 * smoothstep(1.03, 0.97, d) + 0.55 * smoothstep(0.80, 0.98, d) * smoothstep(1.04, 0.99, d)) * (0.5 + wh(e, 74)); }
        if (w > 0.45) { const vec2 o = E * (0.2 + 0.6 * vec2(wh(ivec2(7), 75), wh(ivec2(8), 75))); const float d = length(q - o) - 36.0 + 0.8 * wn(q / 7.0), a = wn((q - o) / 17.0 + 3.0); st += tea * (w - 0.2) * smoothstep(0.25, 0.6, a) * (0.75 * smoothstep(1.3, 0.2, abs(d)) * (0.6 + 0.6 * wn(q / 1.3)) + 0.12 * smoothstep(0.0, -1.0, d)); } col *= exp(-st); }

    // ---- time
    if ((w = WR(22)) > 0.0) { // foxing: rusty spots in clouds, mold or iron in the paper
        vec3 f = vec3(0); const float crowd = smoothstep(0.25, 0.75, wn(q / 38.0 + 70.0)); for (int o = 0; o < 2; o++) { const float C = o == 0 ? 11.0 : 4.0; const ivec2 i0 = ivec2(floor(q / C)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 80 + o) > (0.12 + 0.75 * w) * (0.25 + 0.75 * crowd)) continue; const float z = wh(e, 82 + o), R = C * (0.03 + 0.17 * z * z), d = distance(q, (vec2(e) + vec2(wh(e, 84 + o), wh(e, 86 + o))) * C) / R * (0.8 + 0.4 * wn(q / 0.7)); f += (0.25 + 0.75 * wh(e, 88)) * (0.7 * exp(-d * d * 1.3) + 0.5 * exp(-d * d * 9.0)) * vec3(0.18, 0.48, 1.0); } } col *= exp(-1.05 * w * f); }
    if ((w = WR(23)) > 0.0) { // air and light turn paper, oil and varnish brown, the open edges first
        const float a = w * (0.55 + 0.25 * wn(q / 45.0 + 15.0) + 0.9 * exp(-max(rim, 0.0) / 7.0) * (0.6 + 0.8 * wn(q / 9.0))); col = (col + 0.012 * a) * exp(-a * vec3(0.10, 0.27, 0.72)); }
    if ((w = WR(20)) > 0.0) { // craquelure: old stiff paint breaks into islands whose rims curl up
        const vec2 p = q + 0.9 * (vec2(wn(q / 3.0), wn(q / 3.0 + 35.0)) - 0.5) + 0.25 * vec2(wn(q / 0.7), wn(q / 0.7 + 35.0)); vec2 t1, t2; const float where_ = smoothstep(0.75 - 0.65 * w, 1.0 - 0.6 * w, wn(q / 40.0 + 55.0) * 0.8 + 0.2), d1 = cracks(p / 6.5, 90, t1) * 6.5, d2 = cracks(p / 2.4 + 11.0, 94, t2) * 2.4, fine_ = smoothstep(0.35, 0.65, wn(q / 9.0 + 61.0));
        const float a = where_ * max(thin_(d1, 0.09 + 0.10 * w * wn(q / 2.0)), 0.8 * fine_ * thin_(d2, 0.045 + 0.04 * w)); col *= 1.0 - 0.82 * a; sl += where_ * w * (0.42 * t1 * exp(-d1 / 0.7) + 0.20 * fine_ * t2 * exp(-d2 / 0.35)); s.a *= 1.0 - a; }

    // ---- the sheet itself. Slopes only: the light finds them.
    if ((w = WR(17)) > 0.0) { const float e = 0.35, h0 = crumple(q); sl += 1.5 * w * vec2(crumple(q + vec2(e, 0)) - h0, crumple(q + vec2(0, e)) - h0) / e; }
    if ((w = WR(16)) > 0.0) {
        // folded in half twice, and one corner bent over; the crease has lost some of its color
        const vec2 o = q - 0.5 * E; const float ca = wh(ivec2(9), 100); const vec2 cn = normalize(vec2(ca < 0.5 ? 1.0 : -1.0, 0.7 + 0.6 * wh(ivec2(9), 101))), cp = vec2(ca < 0.5 ? 0.0 : E.x, 0.0) + cn * (0.16 + 0.1 * wh(ivec2(9), 102)) * E.x; const vec3 D = vec3(o.x + 0.5 * (wn(vec2(q.y / 5.0, 1.0)) - 0.5), o.y + 0.5 * (wn(vec2(q.x / 5.0, 2.0)) - 0.5), dot(q - cp, cn) + 0.4 * (wn(q / 6.0) - 0.5)); const vec2 N[3] = vec2[3](vec2(1, 0), vec2(0, 1), cn);
        for (int i = 0; i < 3; i++) { const float d = D[i], a = abs(d), up = i == 1 ? -1.0 : 1.0; sl += N[i] * up * (d < 0.0 ? -1.0 : 1.0) * w * (0.50 * exp(-a / 0.9) + 0.13 * exp(-a / 14.0)) * smoothstep(0.0, max(aaMM, 0.12), a); const float lost = smoothstep(0.35, 0.75, wn(q / 0.55 + float(i) * 9.0) * 0.7 + 0.5 * exp(-a / 0.25)) * smoothstep(0.9, 0.1, a); col = mix(col, G * 0.86, 0.75 * w * lost); col *= 1.0 - 0.30 * w * thin_(d, 0.09); } }
    if ((w = WR(18)) > 0.0) { const ivec2 i0 = ivec2(floor(q / 44.0)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 110) > 0.35 + 0.6 * w) continue; const float a = 3.14 * wh(e, 113), z = wh(e, 114), R = 1.2 + 6.0 * z * z, f = 1.0 + 2.2 * wh(e, 115); const vec2 p = turned(q - (vec2(e) + vec2(wh(e, 111), wh(e, 112))) * 44.0, a) / R / vec2(f, 1.0); const float l2 = dot(p, p); if (l2 < 9.0) sl += back(p / vec2(f, 1.0), a) * 1.5 * w * exp(-1.6 * l2) * (wh(e, 116) < 0.75 ? 1.0 : -1.0); } }
    if ((w = WR(19)) > 0.0) for (int o = 0; o < 2; o++) { const float C = o == 0 ? 42.0 : 15.0; const ivec2 i0 = ivec2(floor(q / C)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 120 + o) > 0.3 + 0.6 * w) continue; const float a = (o == 0 ? 3.1 : 1.2) * wh(e, 122), L = C * (0.15 + 0.6 * wh(e, 123)) * 0.95, W = o == 0 ? 0.05 + 0.13 * wh(e, 124) : 0.035; vec2 p = turned(q - (vec2(e) + vec2(wh(e, 125), wh(e, 126))) * C, a); if (abs(p.x) > L) continue; p.y += 0.004 * (wh(e, 127) - 0.5) * p.x * p.x + 0.12 * (wn(vec2(p.x / 4.0, wh(e, 128) * 90.0)) - 0.5); const float f = smoothstep(L, L * 0.6, abs(p.x)) * smoothstep(0.15, 0.4, wn(vec2(p.x / 2.5, 7.0)) + 0.15), b = thin_(p.y, W) * f * min(1.0, w * 1.3); col = mix(col, mix(col, G, 0.75) * 1.02, b * (o == 0 ? 0.85 : 0.5)); sl += back(vec2(0.0, clamp(p.y / W, -1.0, 1.0)), a) * 0.6 * b; } }

    // ---- loose on top of everything
    if ((w = WR(13)) > 0.0) { // crumbs of rubber, rolled into little worms
        const ivec2 i0 = ivec2(floor(q / 5.0)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 130) > 0.42 * w * smoothstep(0.3, 0.75, wn(vec2(e) * 5.0 / 33.0 + 17.0)) + 0.03 * w) continue; const float a = 6.28 * wh(e, 131), L = 0.35 + 1.3 * wh(e, 132), R = 0.13 + 0.17 * wh(e, 133); const vec2 f = q - (vec2(e) + vec2(wh(e, 134), wh(e, 135))) * 5.0; vec2 p = turned(f, a); p.y += (wh(e, 136) - 0.5) * 0.9 * p.x * p.x; const vec2 h = vec2(max(abs(p.x) - L, 0.0), p.y); const float d = length(h), r_ = R * (1.0 - 0.35 * min(abs(p.x) / L, 1.0)) * (0.85 + 0.3 * wn(q / 0.25)); vec2 sp = turned(f - vec2(0.16, 0.18), a); sp.y += (wh(e, 136) - 0.5) * 0.9 * sp.x * sp.x; const float sh = smoothstep(r_ * 1.7, r_ * 0.4, length(vec2(max(abs(sp.x) - L, 0.0), sp.y))); col *= 1.0 - 0.45 * sh; const float in_ = clamp((r_ - d) / aaMM + 0.5, 0.0, 1.0) * min(1.0, 2.0 * r_ / aaMM); if (in_ > 0.0) { const vec2 up = back(h / max(r_, 1e-3), a); col = mix(col, mix(vec3(0.42, 0.38, 0.37), vec3(0.24, 0.235, 0.24), wh(e, 137)), in_); sl = mix(sl, 1.3 * clamp(up, -1.0, 1.0), in_ * 0.9); s.a = mix(s.a, 0.1, in_); } } }
    if ((w = WR(14)) > 0.0) {
        col = mix(col, vec3(0.42, 0.40, 0.37), 0.10 * w * (0.5 + wn(q / 20.0))); for (int o = 0; o < 2; o++) { const float C = o == 0 ? 1.5 : 4.0; const ivec2 i0 = ivec2(floor(q / C)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 140 + o) > 0.55 * w) continue; const float R = (o == 0 ? 0.03 : 0.07) + (o == 0 ? 0.05 : 0.10) * wh(e, 142), d = distance(q, (vec2(e) + vec2(wh(e, 143), wh(e, 144))) * C) * (0.8 + 0.5 * wn(q / 0.12)); col = mix(col, vec3(wh(e, 145) < 0.6 ? 0.62 : 0.16) * vec3(1.0, 0.97, 0.92), 0.75 * clamp((R - d) / aaMM + 0.5, 0.0, 1.0) * min(1.0, 4.0 * R * R / (aaMM * aaMM))); } }
        // hairs and lint
        const ivec2 i0 = ivec2(floor(q / 19.0)); for (int i = 0; i < 9; i++) { ivec2 e = i0 + ivec2(i % 3, i / 3) - 1; if (wh(e, 150) > 0.62 * w) continue; const float L = 1.6 + 5.0 * wh(e, 151), b = (wh(e, 152) - 0.5) * 0.22; vec2 p = turned(q - (vec2(e) + vec2(wh(e, 153), wh(e, 154))) * 19.0, 6.28 * wh(e, 155)); if (abs(p.x) > L) continue; p.y += b * (p.x * p.x - 3.0) + 0.5 * sin(p.x * 0.9 + 6.0 * wh(e, 156)) * wh(e, 157); const float sl_ = 2.0 * b * p.x + 0.45 * cos(p.x * 0.9 + 6.0 * wh(e, 156)) * wh(e, 157), f = thin_(p.y / sqrt(1.0 + sl_ * sl_), 0.035) * smoothstep(L, L - 0.3, abs(p.x)); col = mix(col, vec3(wh(e, 158) < 0.5 ? 0.70 : 0.07), 0.85 * f); } }
    s.rgb = max(col, vec3(0)); s.a = clamp(s.a, 0.0, 1.0);
}
// A window behind whoever takes the picture, and the flash. They lie on the paint as in a mirror, so its relief breaks them up.
vec3 mirrored(vec2 c, vec4 lim, vec3 n, vec3 V, float gloss) {
    const float w = WR(25); if (ph.wr[6].w < 0.5 || w <= 0.0) return vec3(0); const vec2 E = 0.5 * (lim.zw - lim.xy); vec2 p = (c - lim.xy - E) / E.x + reflect(-V, n).xy * 0.14; const float side = wh(ivec2(11), 160) < 0.5 ? 1.0 : -1.0; p += 0.35 * (vec2(wh(ivec2(11), 161), wh(ivec2(11), 162)) - 0.5); vec2 a = vec2((p.x * side - 0.42 + 0.22 * p.y), p.y + 0.18) / vec2(0.24, 0.34);
    const vec2 e = smoothstep(vec2(1.06), vec2(0.90), abs(a)); float pane = e.x * e.y * (1.0 - 0.85 * smoothstep(0.10, 0.05, abs(a.x))) * (1.0 - 0.85 * smoothstep(0.08, 0.04, abs(a.y + 0.15))); const vec2 f = p - vec2(-0.30 * side, 0.12); const float d = dot(f, f);
    const float hold_ = 0.22 + 0.78 * max(gloss, 0.6 * shine_); return w * hold_ * (0.9 * pane * vec3(0.82, 0.93, 1.10) + (1.5 * exp(-d / 0.004) + 0.45 * exp(-d / 0.035)) * vec3(1.0, 0.97, 0.90) + 0.06);
}
// Bad light at the moment of the picture: one side falls off, two lamps of different color, and the shadow of whoever holds the phone
vec3 badLight(vec2 f) {
    const float w = WR(24); if (ph.wr[6].w < 0.5 || w <= 0.0) return vec3(1); wSeed = uint(ph.wr[6].z) * 7919u + 17u; const float a = 6.28 * wh(ivec2(12), 170); const vec2 d = vec2(cos(a), 0.6 * sin(a)); const float t = clamp(0.5 + 0.5 * dot(f, d), 0.0, 1.0);
    vec3 l = mix(mix(vec3(1.18, 0.92, 0.55), vec3(0.72, 0.95, 1.12), smoothstep(0.1, 0.9, t)), vec3(1.0), 0.35) * mix(1.15, 0.34, pow(1.0 - t, 1.4)); const float s = wh(ivec2(13), 170) < 0.5 ? 1.0 : -1.0;
    vec2 p = vec2(f.x * s, f.y) - vec2(0.18, 0.72); p.x += 0.25 * p.y; float b = max(abs(p.x) - 0.30, -p.y - 0.42); const vec2 h = (p - vec2(0.36, -0.10)) / vec2(0.20, 0.13); b = min(b, (length(h) - 1.0) * 0.13); l *= 1.0 - 0.52 * smoothstep(0.09, -0.09, b); return mix(vec3(1), l * 0.86, w);
}
