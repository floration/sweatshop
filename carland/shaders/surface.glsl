// surface.glsl - what the ground is made of, close up: tarmac, paving, grass, soil, sand, gravel and snow. Used by world.frag.
// Needs common.glsl and grain/gone first. p: metres across the ground, pm: how many metres a pixel covers. Everything here
// multiplies the surface's own colour by something that averages out near 1, and fades away once it's finer than a pixel.
float band(float n, float w) { return mix(n - 0.5, 0.0, gone(w)); }               // noise, -0.5..0.5, gone when a pixel covers w of its cells
float soft(vec2 p, float f, int s, float pm) { float w = pm * f; return w > 1.1 ? 0.0 : band(vnoise(p * f, s), w); }
float speck(vec2 p, float f, int s, float pm) { return grain(p * f, s, pm * f) - 0.5; }
vec2 turned(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(p.x * c - p.y * s, p.x * s + p.y * c); }

// cracks wide metres across: the jagged borders between scattered plates, f of them to a metre, with stretches left out so they
// start and stop. Thinner than a pixel, they get fainter instead
float crack(vec2 p, float f, float wide, int s, float pm) {
    float w = pm * f; if (w > 0.6) return 0.0;
    float here = smoothstep(0.46, 0.6, vnoise(p * f * 0.9, s + 2)); if (here <= 0.0) return 0.0;
    vec2 q = p * f + (vec2(vnoise(p * f * 6.0, s), vnoise(p * f * 6.0, s + 1)) - 0.5) * 0.22; ivec2 c = ivec2(floor(q)); vec2 a = vec2(9.0), b = a; float da = 1e9, db = 1e9;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { ivec2 k = c + ivec2(i, j); vec2 r = vec2(k) + vec2(hash(ivec3(k, s)), hash(ivec3(k, s + 1))) - q; float d = dot(r, r); if (d < da) { db = da; b = a; da = d; a = r; } else if (d < db) { db = d; b = r; } }
    float d = dot(0.5 * (a + b), normalize(b - a + vec2(1e-5, 0.0))) / f, e = wide * here + pm;   // metres to the border between the nearest two
    return (1.0 - smoothstep(wide * 0.3 * here, e, d)) * min(1.0, wide * 1.6 / e) * here * (1.0 - smoothstep(0.25, 0.6, w));
}
// stones: x is how much of one covers this spot, y how light it is (lit from one side)
vec2 stones(vec2 p, float f, float share, int s, float pm) {
    float w = pm * f; if (w > 0.7) return vec2(0.0);
    vec2 q = p * f; ivec2 c = ivec2(floor(q)); float a = hash(ivec3(c, s)); if (a > share) return vec2(0.0);
    vec2 o = vec2(hash(ivec3(c, s + 1)), hash(ivec3(c, s + 2))); float r = 0.16 + 0.2 * fract(a * 57.0); vec2 d = q - vec2(c) - mix(vec2(r), vec2(1.0 - r), o);
    float in_ = 1.0 - smoothstep(r - 0.06 - w, r + w, length(d));
    return vec2(in_ * (1.0 - smoothstep(0.3, 0.7, w)), fract(a * 131.0) - 0.5 + dot(d, vec2(0.7, 0.7)) / r * 0.5);
}

// lane: how far across the road, in lanes from its middle. wear: how much traffic has marked it (0 where roads cross, and off the road)
vec3 tarmac(vec3 col, vec2 p, float pm, float lane, float wear, out float shine) {
    float age = vnoise(p * 0.045, 9), blot = fbm3(p * 0.33, 7), m = 1.0;
    m += 0.34 * (age - 0.5) + 0.42 * (blot - 0.5);
    m += 0.30 * soft(p, 3.1, 31, pm);
    m += 0.42 * speck(p, 14.0, 8, pm) + 0.5 * speck(p, 38.0, 32, pm);                 // the stones in it
    vec2 st = stones(p, 22.0, 0.16, 33, pm); m += st.x * (0.45 + 0.5 * st.y);          // some of them pale
    float u = fract(lane), dt = min(abs(u - 0.26), abs(u - 0.74));                     // two wheel tracks to a lane
    float ragged = 0.03 * (vnoise(p * 1.3, 34) - 0.5);
    float track = 1.0 - smoothstep(0.03, 0.13, dt + ragged), oil = 1.0 - smoothstep(0.0, 0.13, abs(u - 0.5) + ragged), seam = 1.0 - smoothstep(0.0, 0.09, min(u, 1.0 - u) + ragged);
    m *= 1.0 - wear * (0.27 * track * (0.6 + 0.8 * vnoise(p * 0.5, 35)) + 0.2 * oil * smoothstep(0.35, 0.8, vnoise(p * 0.8, 36)));
    m *= 1.0 + 0.16 * wear * seam;                                                    // dust gathers where nobody drives
    float bad = smoothstep(0.42, 0.68, vnoise(p * 0.07, 37));                         // some stretches have cracked, others are sound
    m *= 1.0 - 0.55 * max(crack(p, 0.3, 0.018, 38, pm) * (0.3 + 0.7 * bad), bad > 0.0 ? 0.8 * bad * crack(p, 1.7, 0.01, 41, pm) : 0.0);
    float stain = smoothstep(0.74, 0.84, vnoise(p * 0.9, 44)) * smoothstep(0.5, 0.7, vnoise(p * 0.11, 45)); m *= 1.0 - 0.3 * stain;   // old oil
    shine = 0.7 + 0.8 * wear * track + 0.8 * stain;
    return col * max(m, 0.15) * mix(vec3(1.05, 1.0, 0.93), vec3(0.96, 1.0, 1.05), blot);
}

vec3 concrete(vec3 col, vec2 p, float pm, bool flat_) {
    float m = 1.0 + 0.2 * (fbm3(p * 0.45, 11) - 0.5) + 0.12 * soft(p, 4.0, 51, pm) + 0.16 * speck(p, 24.0, 52, pm);
    if (flat_) {
        m *= 0.84;   // in full sun a paler pavement would burn out to plain white
        m *= 1.0 + 0.16 * (hash(ivec3(ivec2(floor(p / 3.0 + 0.045)), 53)) - 0.5) * (1.0 - gone(pm / 3.0));   // no two slabs were poured on the same day
        vec2 gum = stones(p, 2.6, 0.22, 54, pm * 2.0); m *= 1.0 - 0.16 * gum.x;
        m *= 1.0 - 0.4 * crack(p, 0.33, 0.014, 57, pm) * smoothstep(0.5, 0.62, vnoise(p * 0.13, 60));
        m *= 1.0 - 0.2 * smoothstep(0.6, 0.85, vnoise(p * 0.6, 61));                    // damp and dirt
    }
    return col * max(m, 0.2);
}

// sand, straw and ripe crops are so pale that full sun would burn them out to plain white, texture and all: bring them down (not snow)
vec3 unburnt(vec3 col) { return col / (1.0 + 2.5 * max(dot(col, vec3(0.3, 0.6, 0.1)) - 0.16, 0.0) * smoothstep(0.0, 0.15, col.r - col.b)); }
// the patches of lusher and drier growth. The blades standing in a meadow take this too, so they match the ground under them
vec3 growth(vec2 p) {
    float a = fbm3(p * 0.085, 71), b = vnoise(p * 0.55, 74), k = clamp((a - 0.5) * 3.2 + (b - 0.5) * 0.9, -1.0, 1.0);
    return mix(vec3(1.0), k > 0.0 ? vec3(1.75, 1.16, 0.6) : vec3(0.6, 0.74, 0.86), abs(k) * 0.85);
}
vec3 turf(vec3 col, vec2 p, float pm) {
    vec2 a = turned(p, 0.5), b = turned(p, -0.7);
    float tuft = soft(p, 2.6, 75, pm) + 0.6 * soft(p, 6.5, 76, pm);                                         // clumps
    float blade = band(vnoise(a * vec2(34.0, 8.0), 77), pm * 20.0) + band(vnoise(b * vec2(30.0, 7.0), 78), pm * 18.0);   // and the blades in them, lying two ways
    float m = 1.0 + 0.55 * tuft + 0.75 * blade + 0.25 * speck(p, 11.0, 79, pm);
    vec3 c = col * growth(p) * max(m, 0.2);
    c *= mix(vec3(1.0), vec3(1.2, 1.06, 0.7), clamp(blade + tuft * 0.5, 0.0, 1.0));                          // the tips are yellower than the roots
    float bald = smoothstep(0.76, 0.96, vnoise(p * 0.31, 80) + 0.3 * (vnoise(p * 2.1, 81) - 0.5)) * smoothstep(0.45, 0.65, vnoise(p * 0.04, 84));           // worn through to the soil here and there
    vec3 soil = vec3(0.17, 0.115, 0.065) * (1.0 + 0.7 * soft(p, 5.0, 82, pm) + 0.5 * speck(p, 16.0, 83, pm));
    return mix(c, soil * (0.35 + 1.6 * dot(col, vec3(0.3, 0.6, 0.1)) / 0.3), bald * 0.6);
}
vec3 earth(vec3 col, vec2 p, float pm) {
    float snow = smoothstep(0.45, 0.75, col.b), sand = smoothstep(0.28, 0.45, col.r) * (1.0 - snow);
    float m = 1.0 + 0.5 * (fbm3(p * 0.4, 91) - 0.5) + 0.5 * soft(p, 2.3, 94, pm) * (1.0 - 0.5 * sand) + 0.4 * soft(p, 7.0, 95, pm) + 0.4 * speck(p, 26.0, 96, pm);
    float rw = pm * 2.6; m += 0.2 * sand * sin(6.2832 * (p.x * 1.1 + p.y * 2.3 + 1.7 * vnoise(p * 0.35, 97))) * smoothstep(0.35, 0.65, vnoise(p * 0.06, 98)) * (1.0 - gone(rw * 1.4));   // ripples blown into the sand
    vec2 st = stones(p, 3.6, 0.3 * (1.0 - 0.75 * sand), 99, pm), sm = stones(p + 7.3, 11.0, 0.4 * (1.0 - 0.6 * sand), 102, pm);
    m = mix(m, 1.25 + 0.7 * sm.y, sm.x * 0.8); m = mix(m, 1.3 + 0.7 * st.y, st.x * 0.85);
    m = mix(m, 1.0 + 0.12 * (fbm3(p * 0.25, 105) - 0.5) + 0.1 * speck(p, 18.0, 108, pm), snow);              // snow is nearly smooth
    vec3 tint = mix(vec3(0.94, 1.0, 1.06), vec3(1.08, 1.0, 0.9), fbm3(p * 0.14, 109));
    return col * max(m, 0.2) * mix(tint, vec3(1.0), snow);
}
// kind: 1 grass, 0 bare earth, -1 paved over; in between, the two are mixed in clumps with a ragged edge, not faded into each other
vec3 groundTex(vec3 col, vec2 p, float pm, float kind) {
    float n = (vnoise(p * 1.1, 111) - 0.5) * 0.5 + soft(p, 5.0, 112, pm) * 0.5;
    float g = smoothstep(0.36, 0.62, kind + n * smoothstep(0.0, 0.25, kind) * (1.0 - smoothstep(0.8, 1.0, kind))), h = smoothstep(0.4, 0.6, -kind + n * step(0.02, -kind) * (1.0 - smoothstep(0.8, 1.0, -kind)));
    vec3 o = vec3(0.0);
    if (g > 0.0) o += turf(col, p, pm) * g;
    if (h > 0.0) o += concrete(col, p, pm, true) * h;
    if (g + h < 1.0) o += earth(col, p, pm) * (1.0 - g - h);
    return o;
}
