// skies.glsl - goochie: a sky for every level of the desert, snow, city, cloud and space islands (kinds 6..27, in the order
// of ISL in src\islands.h). Along an island they move on: the time of day, the weather, how far up you are. Each has its own
// kind of cloud, not only its own colours. p: across and up the screen (p.y 0 the horizon). fog / top: the level's own colours.
vec3 iFogC() { return v.fogCol.rgb; }
vec3 iTopC() { return v.skyTop.rgb; }
vec2 iRot(vec2 q, float a) { float c = cos(a), s = sin(a); return vec2(q.x*c - q.y*s, q.x*s + q.y*c); }
float iRidge(vec2 q, int sd) { return 1.0 - abs(2.0 * vnoise(q, sd) - 1.0); }
// a cloud ceiling running away to the horizon
vec2 iCeil(vec2 p, float hgt) { float ih = 1.0 / (p.y + hgt); return vec2(p.x * ih, ih); }

vec3 skyDuneShore(vec2 p, vec3 d) {   // first light: a rose belt over the horizon, a thin crescent moon, the last stars, long soft sea mist
    float h = p.y; vec3 c = mix(iFogC(), vec3(0.93, 0.56, 0.60), smoothstep(0.0, 0.16, h)); c = mix(c, vec3(0.62, 0.54, 0.74), smoothstep(0.12, 0.32, h)); c = mix(c, iTopC(), smoothstep(0.26, 0.62, h));
    vec2 q = (p - vec2(-0.62, 0.47)) / 0.055; float disc = smoothstep(1.12, 0.88, length(q)), bite = smoothstep(0.84, 1.08, length(q - vec2(0.48, 0.23))); c = mix(c, vec3(1.0, 0.96, 0.88), disc * bite * 0.95); c += vec3(0.5, 0.4, 0.4) * exp(-length(q) * 0.9) * 0.18;
    c += starPts(d) * v.ext.x * smoothstep(0.34, 0.60, h) * 0.8;
    float m = fbm3(vec2(p.x * 1.1 + v.cam.w * 0.008, h * 9.0), 201) * smoothstep(0.0, 0.05, h) * (1.0 - smoothstep(0.10, 0.26, h)); return mix(c, vec3(1.0, 0.84, 0.74), smoothstep(0.42, 0.75, m) * 0.6);
}
vec3 skyCactus(vec2 p, vec3 d) {   // high noon: hard deep blue bleaching out at the horizon, mares' tails combed across it
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.52, 0.72, 0.90), smoothstep(0.0, 0.18, h)); c = mix(c, iTopC(), smoothstep(0.12, 0.62, h));
    vec2 q = iRot(p, -0.42); q.x += t * 0.006; float bend = vnoise(q * vec2(1.3, 2.2), 211) - 0.5; q.y += bend * 0.35 + q.x * q.x * 0.10;
    float fib = vnoise(vec2(q.x * 1.6, q.y * 26.0), 212) * 0.6 + vnoise(vec2(q.x * 3.6 + 4.0, q.y * 60.0), 213) * 0.4, where = smoothstep(0.50, 0.78, vnoise(q * vec2(1.4, 3.0) + 7.0, 214));
    return mix(c, vec3(1.0, 0.99, 0.96), smoothstep(0.34, 0.80, fib) * where * smoothstep(0.08, 0.24, h) * 0.85);
}
vec3 skyOasis(vec2 p, vec3 d) {   // the golden hour: a rippled sheet of cloud like sand under water, lit apricot
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.95, 0.72, 0.52), smoothstep(0.02, 0.22, h)); c = mix(c, iTopC(), smoothstep(0.16, 0.60, h)); c += vec3(0.9, 0.55, 0.15) * exp(-length((p - vec2(0.55, 0.10)) * vec2(1.0, 1.5)) * 3.2) * 0.35;
    if (h > 0.0) { vec2 q = iCeil(p, 0.16); q = iRot(q, 0.35); q += (vec2(vnoise(q * 0.8, 221), vnoise(q * 0.8 + 5.0, 222)) - 0.5) * 1.5; float rip = 0.5 + 0.5 * sin(q.y * 9.0 + vnoise(q * 1.4, 223) * 5.0 + t * 0.05), brk = vnoise(q * vec2(2.6, 1.6), 224), patch_ = smoothstep(0.38, 0.62, vnoise(q * 0.45 + 3.0, 225)); float m = smoothstep(0.42, 0.85, rip * 0.6 + brk * 0.5) * patch_ * smoothstep(0.07, 0.20, h);
        c = mix(c, mix(vec3(0.98, 0.62, 0.40), vec3(1.0, 0.92, 0.70), smoothstep(0.3, 0.9, rip)), m * 0.75); }
    return c;
}
vec3 skySunTemple(vec2 p, vec3 d) {   // blazing dusk: great dark cumulus with burning rims, light fanning out from behind them
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.93, 0.36, 0.22), smoothstep(0.0, 0.20, h)); c = mix(c, iTopC(), smoothstep(0.14, 0.58, h));
    vec2 S = p - vec2(-0.42, 0.14); float an = atan(S.y, S.x), r = length(S); float ray = vnoise(vec2(an * 5.0 + t * 0.02, 2.5), 231) * 0.6 + vnoise(vec2(an * 13.0 - t * 0.03, 6.5), 232) * 0.4; c += vec3(1.0, 0.55, 0.20) * (smoothstep(0.48, 0.80, ray) * exp(-r * 2.4) * 0.55 + exp(-r * 4.5) * 0.50) * smoothstep(-0.02, 0.05, h);
    if (h > 0.0) { vec2 k = heaps(d, t * 0.004 + 31.0, 0.52, 234); float rim = smoothstep(0.02, 0.45, k.x) * (1.0 - smoothstep(0.45, 0.98, k.x)); vec3 cl = mix(vec3(0.36, 0.11, 0.18), vec3(0.78, 0.30, 0.22), k.y * exp(-r * 1.3)); c = mix(c, cl, k.x * 0.92 * smoothstep(0.0, 0.05, h)); c += vec3(1.0, 0.62, 0.26) * rim * exp(-r * 1.6) * 1.3; }
    return c;
}
vec3 skyWyrm(vec2 p, vec3 d) {   // nightfall: a wall of sand boiling up over the horizon, bruise-violet above with a few stars, lightning in the dust
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), iTopC(), smoothstep(0.05, 0.55, h)); c += starPts(d) * v.ext.x * smoothstep(0.40, 0.62, h);
    float edge = 0.30 + 0.16 * vnoise(vec2(p.x * 1.6 + t * 0.015, 1.5), 241) + 0.05 * vnoise(vec2(p.x * 6.0 + t * 0.05, 4.0), 242); vec2 q = vec2(p.x * 3.0 + t * 0.05, h * 5.0 - t * 0.09); q += (vec2(vnoise(q * 0.9, 243), vnoise(q * 0.9 + 6.0, 244)) - 0.5) * 1.1; float n = fbm3(q, 245), up = fbm3(q + vec2(-0.12, 0.28), 245);
    float m = smoothstep(edge + 0.05, edge - 0.07, h + (0.5 - n) * 0.22); vec3 dust = mix(iFogC() * vec3(0.62, 0.52, 0.52), iFogC() * vec3(1.55, 1.45, 1.25), clamp((n - up) * 3.0 + 0.45, 0.0, 1.0)); dust = mix(iFogC(), dust, smoothstep(0.0, 0.12, h)); c = mix(c, dust, m);
    vec2 B = vec2(0.45 * sin(floor(t / 5.3) * 2.4), 0.16); return c + vec3(1.0, 0.62, 0.40) * v.sun.z * exp(-length((p - B) * vec2(1.0, 1.7)) * 4.0) * 0.8 * (0.5 + n);
}
vec3 skyIceFloe(vec2 p, vec3 d) {   // a cold clear morning: no cloud, but ice crystals: a small low sun with a faint wide halo and mock suns on it
    float h = p.y; vec3 c = mix(iFogC(), vec3(0.70, 0.82, 0.92), smoothstep(0.0, 0.22, h)); c = mix(c, iTopC(), smoothstep(0.14, 0.64, h)); vec2 S = p - vec2(-0.46, 0.13); float r = length(S);
    c = mix(c, vec3(1.0, 0.86, 0.62), exp(-r * 7.5) * 0.85); c = mix(c, vec3(1.0, 0.98, 0.92), smoothstep(0.045, 0.034, r)); c = mix(c, vec3(0.98, 0.97, 0.95), exp(-(r - 0.40) * (r - 0.40) * 5200.0) * 0.34 * smoothstep(0.0, 0.05, h));
    for (int s = -1; s <= 1; s += 2) { vec2 q = S - vec2(0.40 * float(s), 0.0); vec3 pr = mix(vec3(1.0, 0.62, 0.42), vec3(0.80, 0.93, 1.0), clamp(0.5 + q.x * float(s) * 16.0, 0.0, 1.0)); c = mix(c, pr, exp(-dot(q * vec2(1.0, 0.6), q * vec2(1.0, 0.6)) * 1500.0) * 0.80); }
    return c;
}
vec3 skyFrostPass(vec2 p, vec3 d) {   // a low lid of snow cloud, sagging in soft pouches
    float h = max(p.y, 0.0), t = v.cam.w; vec2 q = iCeil(vec2(p.x, h), 0.24) * 1.5 + vec2(t * 0.02, t * 0.03); vec2 g = q * 1.2, gi = floor(g), gf = g - gi; float dm = 9.0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { ivec2 k = ivec2(gi) + ivec2(x, y); vec2 o = vec2(x, y) + 0.2 + 0.6 * vec2(hash(ivec3(k, 251)), hash(ivec3(k, 252))) - gf; dm = min(dm, dot(o, o)); }
    float pouch = 1.0 - sqrt(dm), n = pouch * 0.6 + fbm3(q * 1.6, 253) * 0.5; vec3 cl = mix(iTopC() * 0.86, mix(iFogC(), vec3(0.92, 0.95, 1.0), 0.45), smoothstep(0.35, 0.90, n)); return mix(iFogC(), cl, smoothstep(0.02, 0.26, p.y));
}
vec3 skyIgloo(vec2 p, vec3 d) {   // dusk: the earth's blue shadow, a band of pink over it, lens clouds stacked like plates
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.93, 0.56, 0.66), smoothstep(0.02, 0.17, h)); c = mix(c, vec3(0.46, 0.40, 0.70), smoothstep(0.16, 0.33, h)); c = mix(c, iTopC(), smoothstep(0.28, 0.62, h)); float st = 1.0;
    for (int i = 0; i < 6; i++) { float f = float(i); vec2 o = i < 3 ? vec2(0.62 + 0.03 * f, 0.29 + 0.052 * f) : vec2(-0.55 + 0.05 * f, 0.20 + 0.047 * (f - 3.0)); vec2 s = i < 3 ? vec2(0.34 - 0.07 * f, 0.030) : vec2(0.24 - 0.05 * (f - 3.0), 0.022); vec2 q = (p - o - vec2(sin(t * 0.03 + f) * 0.01, 0.0)) / s; q.y += q.x * q.x * 0.30; float e = length(q) + (vnoise(p * vec2(5.0, 26.0) + f * 3.0, 261) - 0.5) * 0.30; float m = smoothstep(1.0, 0.55, e); c = mix(c, mix(vec3(0.98, 0.55, 0.56), vec3(0.50, 0.42, 0.74), smoothstep(-0.7, 0.5, q.y)), m * 0.88); st *= 1.0 - m; }
    return c + starPts(d) * v.ext.x * smoothstep(0.26, 0.52, h) * st;
}
vec3 skyAurora(vec2 p, vec3 d) {   // the aurora: three curtains hanging in folds, green at the hem and violet above, rippling
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), iTopC(), smoothstep(0.0, 0.50, h)); float cov = 0.0; vec3 a = vec3(0.0);
    for (int i = 0; i < 3; i++) { float f = float(i); float base = 0.10 + 0.10 * f + 0.13 * (vnoise(vec2(p.x * 1.3 + t * 0.035 * (1.0 + f) + f * 9.0, 0.5), 271 + i) - 0.35) + 0.035 * sin(p.x * 7.0 + t * 0.4 + f * 2.0); float y = h - base; float fold = vnoise(vec2(p.x * (15.0 + 5.0 * f) + sin(p.x * 5.0 + t * 0.2) * 2.0 + t * 0.10, f * 3.0), 275) * 0.6 + vnoise(vec2(p.x * 46.0 - t * 0.25, f * 5.0), 276) * 0.4; float I = smoothstep(-0.012, 0.018, y) * exp(-max(y, 0.0) * (5.2 - f * 0.9)) * (0.25 + 1.0 * smoothstep(0.25, 0.80, fold)); I *= 0.55 + 0.75 * vnoise(vec2(p.x * 1.7 - t * 0.06, f * 7.0 + t * 0.05), 277);
        a += mix(vec3(0.16, 1.0, 0.50), mix(vec3(0.20, 0.70, 0.95), vec3(0.72, 0.26, 0.98), smoothstep(0.10, 0.34, y)), smoothstep(0.02, 0.20, y)) * I * (0.95 - 0.18 * f); cov += I; }
    return c + starPts(d) * v.ext.x * smoothstep(0.04, 0.22, h) * (1.0 - clamp(cov, 0.0, 0.8)) + a * 0.85;
}
vec3 skyGlacier(vec2 p, vec3 d) {   // a blizzard night: a small hard moon in a ring of ice light, rags of cloud racing across it
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), iTopC(), smoothstep(0.02, 0.60, h)); vec2 S = p - vec2(-0.44, 0.40); float r = length(S); c += vec3(0.45, 0.60, 0.90) * (exp(-r * 5.0) * 0.42 + exp(-(r - 0.27) * (r - 0.27) * 1500.0) * 0.30); c = mix(c, vec3(0.93, 0.97, 1.0) * (0.90 - 0.20 * vnoise(S * 34.0, 281)), smoothstep(0.055, 0.041, r)); c += starPts(d) * v.ext.x * smoothstep(0.30, 0.55, h) * smoothstep(0.05, 0.10, r);
    vec2 q = vec2(p.x * 1.9 + t * 0.16, h * 5.2 - p.x * 0.7); q += (vec2(vnoise(q * 0.8, 282), vnoise(q * 0.8 + 4.0, 283)) - 0.5) * 1.2; float n = fbm3(q, 284), m = smoothstep(0.44, 0.70, n) * smoothstep(0.0, 0.10, h); return mix(c, mix(vec3(0.13, 0.18, 0.30), vec3(0.62, 0.74, 0.92), exp(-r * 3.2) * 0.9 + 0.10), m * 0.72);
}
vec3 skyDocks(vec2 p, vec3 d) {   // a grey morning: one flat shelf of sea fog with a torn lower edge, peach light under it
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.98, 0.80, 0.62), smoothstep(0.0, 0.10, h) * 0.75); c = mix(c, iTopC(), smoothstep(0.30, 0.66, h)); float lo = 0.17 + 0.05 * vnoise(vec2(p.x * 2.0 + t * 0.01, 1.0), 291) + 0.02 * vnoise(vec2(p.x * 11.0 + t * 0.03, 3.0), 292), n = fbm3(vec2(p.x * 1.7 + t * 0.012, h * 8.0), 293); float m = smoothstep(lo - 0.02, lo + 0.07, h) * (1.0 - smoothstep(0.38, 0.52, h + (n - 0.5) * 0.20));
    return mix(c, mix(vec3(0.58, 0.61, 0.66), vec3(0.86, 0.84, 0.82), n), m * 0.88);
}
vec3 skyNeon(vec2 p, vec3 d) {   // low rain cloud with the city's signs glowing on its underside, pink here and teal there
    float h = max(p.y, 0.0), t = v.cam.w; vec2 q = iCeil(vec2(p.x, h), 0.20) * 1.1 + vec2(t * 0.02, t * 0.05); float n = fbm3(q * 1.5, 301), hue = vnoise(vec2(p.x * 1.3 + t * 0.03, h * 1.6), 304), pulse = 0.85 + 0.15 * sin(t * 1.3 + p.x * 4.0); vec3 lit = mix(vec3(0.95, 0.16, 0.58), vec3(0.10, 0.66, 0.86), smoothstep(0.38, 0.64, hue)); lit = mix(lit, vec3(0.95, 0.52, 0.20), smoothstep(0.70, 0.86, vnoise(p * 1.6 + 8.0, 305)) * 0.6);
    vec3 c = iTopC() + lit * smoothstep(0.32, 0.80, n) * exp(-h * 2.6) * 0.62 * pulse; return mix(iFogC(), c, smoothstep(0.0, 0.14, p.y));
}
vec3 skySubway(vec2 p, vec3 d) { return mix(iFogC(), iTopC(), smoothstep(0.0, 0.5, abs(p.y))); }   // no sky down here
vec3 skyRooftops(vec2 p, vec3 d) {   // night over the city: amber glow along the horizon, thin torn cloud picking it up, stars where it's clear
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.16, 0.10, 0.24), smoothstep(0.0, 0.20, h)); c = mix(c, iTopC(), smoothstep(0.14, 0.50, h)); c += vec3(0.95, 0.46, 0.16) * exp(-max(h, 0.0) * 9.0) * 0.20 * smoothstep(-0.02, 0.03, h); vec2 q = vec2(p.x * 1.4 + t * 0.01, h * 6.5 + p.x * 0.5); float n = fbm3(q + vnoise(q * 0.8, 311), 312); float m = smoothstep(0.52, 0.80, n) * smoothstep(0.05, 0.16, h) * (1.0 - smoothstep(0.38, 0.60, h));
    c += starPts(d) * v.ext.x * smoothstep(0.18, 0.44, h) * (1.0 - m); return mix(c, mix(vec3(0.56, 0.30, 0.28), vec3(0.18, 0.17, 0.32), smoothstep(0.08, 0.40, h)), m * 0.70);
}
vec3 skyMistGate(vec2 p, vec3 d) {   // inside a pearl: soft white with mother-of-pearl colours sliding through it
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), iTopC(), smoothstep(0.02, 0.62, h)); vec2 q = p * vec2(1.6, 2.6) + vec2(t * 0.012, 0.0); q += (vec2(vnoise(q * 1.2, 321), vnoise(q * 1.2 + 5.0, 322)) - 0.5) * 1.4; float n = fbm3(q, 323), veil = smoothstep(0.36, 0.72, n); c = mix(c, vec3(1.0, 0.985, 0.97), veil * 0.62 * smoothstep(0.0, 0.12, h));
    vec3 ir = 0.5 + 0.5 * cos(6.2832 * (n * 2.6 + vec3(0.0, 0.33, 0.67)) + h * 5.0); c += (ir - 0.5) * vec3(0.20, 0.17, 0.20) * smoothstep(0.30, 0.55, n) * (1.0 - smoothstep(0.60, 0.80, n)) * smoothstep(0.04, 0.22, h); return c + vec3(0.10, 0.08, 0.04) * exp(-length(p - vec2(0.3, 0.42)) * 3.0);
}
vec3 skyRainbow(vec2 p, vec3 d) {   // washed clean after the rain: tall sugar-pink cumulus against bright blue, a double rainbow
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.66, 0.82, 0.98), smoothstep(0.0, 0.16, h)); c = mix(c, iTopC(), smoothstep(0.12, 0.60, h));
    if (h > 0.0) { vec2 k = heaps(d, t * 0.005 + 57.0, 0.56, 331); vec3 cl = mix(vec3(0.80, 0.62, 0.86), vec3(1.0, 0.97, 0.96), k.y); cl = mix(cl, vec3(1.0, 0.78, 0.84), 0.35 * (1.0 - k.y)); c = mix(c, cl, k.x * 0.94 * smoothstep(0.0, 0.05, h)); }
    float r = length(p - vec2(-0.30, -0.30)); for (int i = 0; i < 2; i++) { float x = i == 0 ? (r - 0.72) / 0.075 : (0.98 - r) / 0.09; if (x > 0.0 && x < 1.0) { vec3 rb = clamp(abs(fract(vec3(0.83, 0.83 + 0.667, 0.83 + 0.333) - x * 0.80) * 6.0 - 3.0) - 1.0, 0.0, 1.0); c = mix(c, rb * 0.6 + 0.4, smoothstep(0.0, 0.25, x) * smoothstep(1.0, 0.75, x) * (i == 0 ? 0.42 : 0.16) * smoothstep(0.0, 0.10, h)); } }
    return c;
}
vec3 skyThunder(vec2 p, vec3 d) {   // under the anvil: a huge flat-topped storm cloud, curtains of rain, lightning going off inside
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.40, 0.50, 0.50), smoothstep(0.0, 0.10, h) * 0.7); c = mix(c, iTopC(), smoothstep(0.08, 0.40, h)); vec2 q = vec2(p.x * 2.4 + t * 0.012, h * 4.2 - t * 0.02); q += (vec2(vnoise(q, 341), vnoise(q + 7.0, 342)) - 0.5) * 0.9; float n = fbm3(q, 343), up = fbm3(q + vec2(0.10, 0.30), 343); float ax = abs(p.x + 0.12), w = 0.30 + 0.75 * smoothstep(0.24, 0.42, h); float m = smoothstep(0.10, -0.06, ax - w - (n - 0.5) * 0.55) * smoothstep(0.06, 0.16, h + (n - 0.5) * 0.10) * (1.0 - smoothstep(0.50, 0.56, h + (n - 0.5) * 0.05));
    vec3 cl = mix(vec3(0.055, 0.075, 0.115), vec3(0.34, 0.41, 0.47), clamp((n - up) * 3.0 + 0.34, 0.0, 1.0)); float g1 = pow(max(0.0, sin(t * 2.3 + 1.0)), 40.0), g2 = pow(max(0.0, sin(t * 1.7 + 4.0)), 50.0); cl += vec3(0.62, 0.60, 1.0) * n * (exp(-length(p - vec2(-0.35, 0.27)) * 6.0) * g1 + exp(-length(p - vec2(0.28, 0.33)) * 6.0) * g2 + exp(-length(p - vec2(-0.05, 0.22)) * 4.0) * v.sun.z) * 2.0; c = mix(c, cl, m * 0.95);
    float rain = vnoise(vec2((p.x + h * 0.25) * 34.0, h * 1.5 + t * 0.8), 344) * smoothstep(0.55, 0.15, ax) * (1.0 - smoothstep(0.06, 0.20, h)) * step(0.0, h); return c * (1.0 - rain * 0.45) + vec3(0.30, 0.32, 0.50) * v.sun.z * 0.18;
}
vec3 skyStormCastle(vec2 p, vec3 d) {   // the storm winding round its eye: a spiral of cloud overhead, gold pouring down through the middle
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), iTopC(), smoothstep(0.02, 0.62, h)); vec2 S = (p - vec2(0.12, 0.40)) * vec2(1.0, 2.3); float r = length(S), a = atan(S.y, S.x); float tw = a * 2.0 + log(r + 0.05) * 5.0 + t * 0.10; vec2 q = vec2(cos(tw), sin(tw)) * 1.5 + vec2(r * 3.0, 0.0); float n = fbm3(q + r * 2.0, 351), arm = 0.5 + 0.5 * cos(tw), m = smoothstep(0.34, 0.74, n * 0.62 + arm * 0.42) * smoothstep(0.10, 0.34, r) * smoothstep(0.02, 0.14, h);
    float eye = exp(-r * 4.6); c += vec3(1.0, 0.72, 0.36) * eye * 1.0; vec3 cl = mix(vec3(0.20, 0.13, 0.36), vec3(1.0, 0.64, 0.46), exp(-r * 1.9) * (0.4 + 0.8 * n)); c = mix(c, cl, m * 0.88); float ray = vnoise(vec2((p.x - 0.12) / max(0.62 - h, 0.12) * 6.0, 1.5 + t * 0.05), 354); c += vec3(1.0, 0.66, 0.34) * smoothstep(0.50, 0.80, ray) * smoothstep(0.36, 0.20, h) * smoothstep(0.0, 0.06, h) * exp(-abs(p.x - 0.12) * 2.6) * 0.30; return c + vec3(0.40, 0.30, 0.60) * v.sun.z * 0.35;
}
vec3 skyLaunchPad(vec2 p, vec3 d) {   // the top of the air: an ember line, a thin blue rim, then black and stars, electric ripples of the highest cloud
    float h = p.y, t = v.cam.w; vec3 c = mix(iFogC(), vec3(0.42, 0.66, 0.88), smoothstep(0.02, 0.12, h)); c = mix(c, vec3(0.08, 0.20, 0.52), smoothstep(0.10, 0.24, h)); c = mix(c, iTopC(), smoothstep(0.20, 0.44, h)); vec2 q = iRot(p, 0.10) * vec2(2.2, 15.0) + vec2(t * 0.01, 0.0); q.y += (vnoise(p * vec2(3.0, 5.0), 361) - 0.5) * 6.0; float w = 0.5 + 0.5 * sin(q.y * 2.6 + vnoise(q * vec2(1.6, 0.3), 362) * 4.0), m = smoothstep(0.55, 1.0, w) * smoothstep(0.40, 0.70, vnoise(p * vec2(1.8, 6.0) + 3.0, 363)) * smoothstep(0.09, 0.15, h) * (1.0 - smoothstep(0.22, 0.34, h));
    return c + vec3(0.40, 0.80, 1.0) * m * 0.60 + starPts(d) * v.ext.x * smoothstep(0.16, 0.36, h);
}
vec3 skyMoon(vec2 p, vec3 d) {   // no air at all: black, hard stars, and a blue world with weather on it coming up over the hills
    vec3 c = mix(iFogC(), iTopC(), smoothstep(0.0, 0.10, p.y)); vec2 S = (p - vec2(0.50, 0.33)) / 0.155; float r = length(S); c += starPts(d) * v.ext.x * smoothstep(0.0, 0.06, p.y) * step(1.0, r) * 1.1;
    float b = dot(d, normalize(vec3(-0.5, 0.86, 0.0))) - 0.40; c += vec3(0.30, 0.32, 0.46) * exp(-b * b * 40.0) * fbm3(d.xy * 7.0, 371) * 0.30 * smoothstep(0.02, 0.2, p.y) * step(1.0, r);
    if (r < 1.0) { vec3 n = vec3(S, sqrt(1.0 - r * r)); vec2 q = vec2(atan(n.x, n.z) + v.cam.w * 0.012, n.y) * 2.4; float land = smoothstep(0.50, 0.56, fbm3(q * 1.3 + 3.0, 373)), cl = smoothstep(0.48, 0.70, fbm3(q * vec2(1.6, 3.4) + vnoise(q * 2.0, 377) * 1.5, 375)); vec3 e = mix(vec3(0.05, 0.22, 0.56), mix(vec3(0.20, 0.44, 0.20), vec3(0.62, 0.52, 0.32), smoothstep(0.0, 0.5, abs(n.y))), land); e = mix(e, vec3(1.0), max(cl * 0.92, smoothstep(0.80, 0.92, abs(n.y)))); float lit = smoothstep(-0.10, 0.55, dot(n, normalize(vec3(-0.70, 0.45, 0.45)))); c = mix(c, e * (0.02 + lit * 1.05) + vec3(0.25, 0.55, 1.0) * pow(r, 7.0) * lit * 0.6, smoothstep(1.0, 0.92, r)); }
    return c + vec3(0.20, 0.46, 1.0) * exp(-max(r - 1.0, 0.0) * 14.0) * smoothstep(0.90, 1.0, r) * 0.32;
}
vec3 skyStarField(vec2 p, vec3 d) {   // deep in a nebula: teal and magenta gas, dark lanes with lit edges, stars all the way down
    float t = v.cam.w; vec2 q = p * 1.9 + vec2(t * 0.004, 3.0); vec2 w = vec2(fbm3(q, 381), fbm3(q + 5.2, 384)); vec2 u = q + w * 1.9; float n = fbm3(u, 387), n2 = fbm3(u * 1.7 + 9.0, 390), dark = smoothstep(0.50, 0.66, fbm3(u * 1.2 + 20.0, 393)); vec3 gas = mix(vec3(0.06, 0.42, 0.56), vec3(0.72, 0.16, 0.56), smoothstep(0.36, 0.64, w.x)); gas = mix(gas, vec3(1.0, 0.58, 0.30), smoothstep(0.56, 0.76, n2) * 0.75);
    float I = smoothstep(0.32, 0.76, n); vec3 c = iTopC() + gas * I * I * 0.95; float rim = dark * (1.0 - dark) * 4.0; c = c * (1.0 - 0.78 * dark) + gas * rim * I * 0.30; c += starPts(d) * (1.0 - 0.7 * dark) + starPts(d * 1.6) * 0.6 * (1.0 - dark); return mix(iFogC(), c, 0.55 + 0.45 * smoothstep(0.0, 0.12, abs(p.y)));
}
vec3 skyCosmic(vec2 p, vec3 d) {   // an exploded star: a ragged shell of red and gold threads round a cold blue heart
    float t = v.cam.w; vec3 c = mix(iFogC(), iTopC(), smoothstep(0.0, 0.22, abs(p.y))) + starPts(d) * smoothstep(0.0, 0.10, p.y); vec2 S = (p - vec2(0.42, 0.36)) * vec2(1.0, 1.22); S = iRot(S, 0.35); float r = length(S * vec2(1.0, 1.25)) * (1.0 + 0.0 * t); float wob = fbm3(S * 3.2 + 4.0, 401); float R = r / (0.40 + 0.18 * (wob - 0.5)); vec2 q = S * 7.0 + (vec2(vnoise(S * 6.0, 404), vnoise(S * 6.0 + 8.0, 405)) - 0.5) * 3.0;
    float f1 = pow(iRidge(q * 0.7, 406), 4.5), f2 = pow(iRidge(q * 1.2 + 5.0, 407), 5.0), in_ = 1.0 - smoothstep(0.85, 1.12, R); float shell = smoothstep(0.25, 0.85, R) * in_; c += vec3(0.20, 0.42, 0.78) * exp(-R * 2.4) * (0.55 + 0.5 * wob) * in_ * 0.95; c += mix(vec3(1.0, 0.62, 0.26), vec3(0.95, 0.20, 0.14), smoothstep(0.35, 1.0, R)) * (f1 * 0.9 + f2 * 0.55) * in_ * (0.35 + 0.75 * shell); c += vec3(0.60, 0.14, 0.12) * shell * wob * 0.35;
    float pl = 0.5 + 0.5 * sin(t * 3.0); c += vec3(0.85, 0.95, 1.0) * exp(-length(S) * 60.0) * (0.7 + 0.5 * pl); return c;
}

vec3 islandSky(vec3 d, float kind) {
    vec2 p = d.xy / max(-d.z, 0.15); int k = int(kind + 0.5) - 6; if (p.y < 0.0 && k != 12 && k != 20) return iFogC();   // below the horizon there's only haze, except out in space
    if (k < 5) return k == 0 ? skyDuneShore(p, d) : k == 1 ? skyCactus(p, d) : k == 2 ? skyOasis(p, d) : k == 3 ? skySunTemple(p, d) : skyWyrm(p, d);
    if (k < 10) return k == 5 ? skyIceFloe(p, d) : k == 6 ? skyFrostPass(p, d) : k == 7 ? skyIgloo(p, d) : k == 8 ? skyAurora(p, d) : skyGlacier(p, d);
    if (k < 14) return k == 10 ? skyDocks(p, d) : k == 11 ? skyNeon(p, d) : k == 12 ? skySubway(p, d) : skyRooftops(p, d);
    if (k < 18) return k == 14 ? skyMistGate(p, d) : k == 15 ? skyRainbow(p, d) : k == 16 ? skyThunder(p, d) : skyStormCastle(p, d);
    return k == 18 ? skyLaunchPad(p, d) : k == 19 ? skyMoon(p, d) : k == 20 ? skyStarField(p, d) : skyCosmic(p, d);
}
