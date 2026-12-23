//# module stuff
// Surface materials and drawn looks. Every one of them comes out of a project's own shader; lights, shadows and fog were left behind.
// Colors that were linear light in the original are turned into screen colors at the end (toShow), so all of them look alike here.

const float TAU = 6.2831853;

vec3 toShow(vec3 c) { return pow(max(c, vec3(0.0)), vec3(1.0 / 2.2)); }
vec3 toLight(vec3 c) { return pow(max(c, vec3(0.0)), vec3(2.2)); }
vec4 solid(vec3 c) { return vec4(clamp(c, vec3(0.0), vec3(1.0)), 1.0); }
vec4 shine(vec3 c) { return vec4(max(c, vec3(0.0)), 1.0); }
float sat1(float x) { return clamp(x, 0.0, 1.0); }
// the flat coordinates of a place: picked by the direction it faces, or simply xy when it is mapped flat already
vec2 sideOf(vec3 p) {
    vec3 a = abs(gO);
    if (p.z == 0.0) return p.xy;
    if (a.y > a.x && a.y > a.z) return p.xz;
    if (a.x > a.z) return p.zy;
    return p.xy;
}
// the same in the pixels of a game, with y down
vec2 gamePx(vec3 p, float s) { vec2 q = sideOf(p) * s; return vec2(q.x, -q.y); }
// where on a ball one looks: 0,0 in the middle, 1 at the rim, y up
vec2 seenAt(vec3 n) { vec3 sd = normalize(cross(vec3(0.02, 1.0, 0.01), gV)), up = cross(gV, sd); return vec2(dot(n, sd), dot(n, up)); }

// ---------------------------------------------------------------- johnjohn: noise from -1 to 1
float jhash(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float jnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    float a = jhash(i), b = jhash(i + vec3(1.0, 0.0, 0.0)), c = jhash(i + vec3(0.0, 1.0, 0.0)), d = jhash(i + vec3(1.0, 1.0, 0.0));
    float e = jhash(i + vec3(0.0, 0.0, 1.0)), g = jhash(i + vec3(1.0, 0.0, 1.0)), h = jhash(i + vec3(0.0, 1.0, 1.0)), k = jhash(i + vec3(1.0, 1.0, 1.0));
    return mix(mix(mix(a, b, f.x), mix(c, d, f.x), f.y), mix(mix(e, g, f.x), mix(h, k, f.x), f.y), f.z) * 2.0 - 1.0;
}
float jfbm(vec3 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { s += jnoise(p) * a; p = p * 2.07 + vec3(1.7, 9.2, 3.1); a *= 0.5; } return s; }
float jfbm2(vec3 p) { return jnoise(p) * 0.65 + jnoise(p * 2.13 + 3.7) * 0.35; }
float jcells(vec3 p) {
    vec3 i = floor(p), f = fract(p); float d = 8.0;
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec3 c = vec3(float(x), float(y), float(z)), r = c + vec3(jhash(i + c), jhash(i + c + 17.0), jhash(i + c + 41.0)) - f; d = min(d, dot(r, r)); }
    return sqrt(d);
}
// x: height of the bundle, y: the fine fibers in it, z: the seam between bundles
vec3 jfibers(vec3 p) {
    vec3 w = p + vec3(jnoise(p * vec3(1.0, 0.7, 1.0)), 0.0, jnoise(p * vec3(1.0, 0.7, 1.0) + 9.0)) * 0.30;
    float a = jnoise(w * vec3(3.2, 0.35, 3.2)), b = jnoise(w * vec3(11.0, 0.7, 11.0) + 4.0), c = jnoise(w * vec3(27.0, 1.6, 27.0));
    return vec3(1.0 - (1.0 - smoothstep(0.0, 0.22, abs(a))), b * 0.6 + c * 0.4, 1.0 - smoothstep(0.0, 0.10, abs(a)));
}
float jveins(vec3 p) { float v = abs(jnoise(p * 0.9) + 0.5 * jnoise(p * 2.1 + 7.0)); return 1.0 - smoothstep(0.0, 0.07, v); }
float beatOf(float rate) { return pow(0.5 + 0.5 * sin(time * rate * TAU), 4.0) * step(0.001, rate); }
vec3 veined(vec3 a, vec3 w, float k, float pu) { float flow = 0.5 + 0.5 * sin(dot(w, vec3(0.7, 0.3, 0.6)) * 1.5 - time * 5.0); return mix(a, mix(vec3(0.22, 0.08, 0.38), vec3(0.6, 0.02, 0.08), pu * flow), sat1(k * (0.7 + pu * 0.3))); }
float wetRough(float wet) { return clamp(0.72 - wet * 0.24, 0.08, 1.0); }
float relief(float h) { return clamp(0.6 + 0.4 * h, 0.0, 1.0); }

//# node raw_muscle | Raw muscle | Cloth and skin | johnjohn
//# about Skinned muscle in long wet bundles, marbled with fat.
//# use surface
//# knob scale Scale 0.3 5 2
//# knob fatty Fat 0 1.3 1
//# knob fascia White_skin 0 2 1
//# knob bruise Bruises 0 1.4 1
//# color dark Dark_fibers 0.40 0.025 0.045
//# color bright Bright_fibers 0.74 0.15 0.14
//# color fatc Fat_color 0.94 0.80 0.56
//# out height number
//# out rough number
vec4 raw_muscle(vec3 p, float scale, float fatty, float fascia, float bruise, vec3 dark, vec3 bright, vec3 fatc, out float height, out float rough) {
    vec3 w = p * scale + 5.0, f = jfibers(w);
    vec3 c = mix(dark, bright, clamp(0.5 + f.y * 1.1, 0.0, 1.0)); c = mix(c, vec3(0.20, 0.0, 0.02), f.z * 0.75);
    float fa = smoothstep(0.18, 0.55, jnoise(w * vec3(1.5, 0.8, 1.5) + 3.0) + f.y * 0.35); c = mix(c, vec3(0.86, 0.66, 0.62), sat1(fa * 0.42 * fascia));
    float mb = smoothstep(0.50, 0.62, jnoise(w * vec3(5.0, 1.3, 5.0) + 11.0)); c = mix(c, fatc, mb * 0.75 * fatty);
    float br = smoothstep(0.35, 0.75, jnoise(w * 1.3 + 21.0)); c = mix(c, c * vec3(0.45, 0.25, 0.40), br * 0.7 * bruise);
    float vein = (1.0 - smoothstep(0.0, 0.045, abs(jnoise(w * vec3(2.4, 1.2, 2.4) + 7.0) + 0.3 * jnoise(w * 6.0)))) * 0.55; c = veined(c, w, vein, 0.0);
    height = clamp(f.x * 0.55 + f.y * 0.30 + jnoise(w * 2.0) * 0.3 + 0.2, 0.0, 1.0); rough = wetRough(1.5 - mb * 0.5); return solid(c);
}

vec4 jpustule(vec3 p) {
    vec3 i = floor(p), f = fract(p); vec4 b = vec4(9.0, 9.0, 9.0, 0.0);
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec3 c = vec3(float(x), float(y), float(z)); float id = jhash(i + c); vec3 r = c + 0.2 + 0.6 * vec3(id, jhash(i + c + 17.0), jhash(i + c + 41.0)) - f;
        if (dot(r, r) < dot(b.xyz, b.xyz)) b = vec4(r, id); }
    return b;
}
//# node torn_skin | Torn skin | Cloth and skin | johnjohn
//# about Blotchy skin with moles and ripe boils, ripped open to the muscle in places.
//# use surface
//# knob scale Scale 1 10 4
//# knob tear Torn_open -0.5 0.5 0
//# knob boils Boils 0 1 0.45
//# knob rashy Rash 0 1.6 1
//# knob beat Heartbeat 0 3 1
//# color skinc Skin 0.80 0.52 0.48
//# color blotch Blotches 0.64 0.28 0.32
//# color fatc Fat 0.96 0.80 0.42
//# out height number
//# out rough number
vec4 torn_skin(vec3 p, float scale, float tear, float boils, float rashy, float beat, vec3 skinc, vec3 blotch, vec3 fatc, out float height, out float rough) {
    vec3 w = p * scale + 7.0, c = skinc; float pu = beatOf(beat), wet = 0.45, pores = smoothstep(0.45, 0.8, jnoise(w * 13.0)), lump = 0.0;
    c = mix(c, blotch, smoothstep(0.0, 0.6, jfbm(w * 0.35)) * 0.7); c *= 1.0 - pores * 0.35;
    c = mix(c, vec3(0.25, 0.12, 0.09), smoothstep(0.86, 0.9, jnoise(w * 1.7 + 3.0)));
    float rash = smoothstep(0.3, 0.8, jnoise(w * 0.8 + 9.0)) * smoothstep(0.55, 0.75, jnoise(w * 7.0)); c = mix(c, vec3(0.85, 0.2, 0.2), sat1(rash * 0.6 * rashy));
    float crs = smoothstep(0.9, 0.98, 1.0 - abs(jnoise(w * vec3(1.3, 3.0, 1.3)))); c *= 1.0 - crs * 0.35;
    float vein = jveins(w) * 0.6;
    vec4 pz = jpustule(w * 0.85); float R = (0.20 + 0.22 * fract(pz.w * 7.0)) * (1.0 + pu * 0.12), q = length(pz.xyz) / R;
    if (pz.w > 1.0 - boils && q < 1.8) {
        c = mix(c, vec3(0.78, 0.16, 0.18), (1.0 - smoothstep(0.8, 1.8, q)) * 0.75);
        if (q < 1.0) { c = mix(c, vec3(0.95, 0.90, 0.55), 1.0 - smoothstep(0.40, 0.55, q)); wet = 1.6; lump = sqrt(1.0 - q * q); }
    }
    float tn = jnoise(w * 0.31 + 3.0) * 0.75 + jnoise(w * 1.9) * 0.2 + jnoise(w * 6.0) * 0.06 + tear;
    if (tn > 0.2) {
        c = mix(c, vec3(0.45, 0.04, 0.06), smoothstep(0.20, 0.27, tn) * 0.8);
        c = mix(c, fatc * (0.8 + 0.3 * jnoise(w * 9.0)), smoothstep(0.255, 0.27, tn));
        float fib = sin(dot(w, vec3(1.0, 0.25, 0.6)) * 30.0 + jfbm2(w * 1.5) * 6.0);
        vec3 raw = mix(vec3(0.46, 0.02, 0.05), vec3(0.78, 0.18, 0.18), 0.5 + 0.5 * fib); raw = mix(raw, vec3(0.9, 0.8, 0.75), smoothstep(0.75, 0.95, fib) * smoothstep(0.1, 0.5, jnoise(w * 1.1)) * 0.7);
        c = mix(c, raw, smoothstep(0.305, 0.335, tn)); wet = mix(wet, 2.2, smoothstep(0.22, 0.32, tn)); vein *= 1.0 - smoothstep(0.2, 0.3, tn); lump *= 1.0 - smoothstep(0.25, 0.32, tn);
    }
    c = veined(c, w, vein, pu);
    height = clamp(0.62 - smoothstep(0.25, 0.36, tn) * 0.45 + jnoise(w * 2.5) * 0.09 - pores * 0.09 - crs * 0.12 + lump * 0.25, 0.0, 1.0); rough = wetRough(wet); return solid(c);
}

//# node raw_flesh | Marbled flesh | Cloth and skin | johnjohn
//# about Raw oozing meat, marbled pink and white, with dark clots.
//# use surface
//# knob scale Scale 0.5 8 2.5
//# knob marbling Marbling 0 2 1
//# knob clots Clots 0 1.6 1
//# knob vessels Vessels 0 1 1
//# knob beat Heartbeat 0 3 1
//# color dark Dark_meat 0.55 0.06 0.10
//# color pale Pale_meat 0.92 0.42 0.44
//# color fatc Fat 0.95 0.88 0.72
//# out height number
//# out rough number
vec4 raw_flesh(vec3 p, float scale, float marbling, float clots, float vessels, float beat, vec3 dark, vec3 pale, vec3 fatc, out float height, out float rough) {
    vec3 w = p * scale + 5.0; float m = jfbm(w * 0.9 + jfbm(w * 2.1) * 1.5);
    vec3 c = mix(dark, pale, smoothstep(-0.1, 0.4, m)); c = mix(c, fatc, sat1(smoothstep(0.42, 0.5, m) * 0.5 * marbling));
    c = mix(c, vec3(0.3, 0.0, 0.02), sat1(smoothstep(0.55, 0.8, jnoise(w * 3.0 + 5.0)) * 0.6 * clots));
    c = veined(c, w, jveins(w * 1.3) * vessels, beatOf(beat)); height = relief(jfbm2(w * 1.7) * 0.8); rough = wetRough(1.9); return solid(c);
}

//# node old_bone | Stained bone | Cloth and skin | johnjohn
//# about Old bone with pits, hairline cracks, brown stains and a little blood.
//# use surface
//# knob scale Scale 0.5 8 3
//# knob pits Pits 0 1.5 1
//# knob cracks Cracks 0 1.6 1
//# knob stain Brown_stains 0 2 1
//# knob blood Blood 0 1.6 1
//# color bonec Bone 0.90 0.85 0.72
//# color stainc Stain 0.55 0.38 0.2
//# out height number
//# out rough number
vec4 old_bone(vec3 p, float scale, float pits, float cracks, float stain, float blood, vec3 bonec, vec3 stainc, out float height, out float rough) {
    vec3 w = p * scale + 5.0; float pit = 1.0 - smoothstep(0.03, 0.1, jcells(w * 4.5)), cr = 1.0 - smoothstep(0.0, 0.03, abs(jfbm(w * 0.8)));
    vec3 c = bonec * (0.9 + 0.1 * jnoise(w * 3.0)); c *= 1.0 - sat1(pit * 0.45 * pits); c *= 1.0 - sat1(cr * 0.6 * cracks);
    c = mix(c, stainc, sat1(smoothstep(0.4, 0.8, jnoise(w * 0.7 + 2.0)) * 0.35 * stain));
    float bl = sat1(smoothstep(0.75, 0.85, jnoise(w * 2.5 + 8.0)) * 0.6 * blood); c = mix(c, vec3(0.5, 0.05, 0.05), bl);
    height = clamp(0.75 + jnoise(w * 3.0) * 0.1 - pit * 0.3 * pits - cr * 0.4 * cracks, 0.0, 1.0); rough = mix(0.67, 0.35, bl); return solid(c);
}

//# node gut_wall | Gut wall | Cloth and skin | johnjohn
//# about Slick folded inner wall, pink going green, with vessels that throb.
//# use surface
//# knob scale Scale 0.5 6 2.5
//# knob folds Folds 0 1.6 1
//# knob slime Slime 0 2 1
//# knob beat Heartbeat 0 3 1
//# color pinkc Pink 0.74 0.44 0.40
//# color bilec Green 0.45 0.55 0.22
//# out height number
//# out rough number
vec4 gut_wall(vec3 p, float scale, float folds, float slime, float beat, vec3 pinkc, vec3 bilec, out float height, out float rough) {
    vec3 w = p * scale + 5.0; float f = sin(w.x * 5.0 + jnoise(w * 1.3) * 4.0) * sin(w.z * 4.0 + w.y * 3.0);
    vec3 c = mix(pinkc, bilec, smoothstep(0.0, 0.7, jfbm(w * 0.6))); c *= 0.7 + 0.3 * f * folds;
    c = veined(c, w, jveins(w * 1.2) * 0.7, beatOf(beat));
    float streak = smoothstep(0.25, 0.75, jnoise(vec3(w.x * 1.4 + w.z * 1.1, w.y * 0.3 + time * 0.35, w.z * 1.4 - w.x * 0.7))), pool = smoothstep(0.35, 0.65, jnoise(w * 0.6 + vec3(0.0, time * 0.05, 0.0)));
    float sl = mix(pool, streak, 1.0 - abs(gN.y)) * 0.96 * slime; c = mix(c, c * vec3(0.8, 0.85, 0.6), sat1(sl * 0.3));
    height = clamp(0.5 + f * 0.45 * folds, 0.0, 1.0); rough = wetRough(2.2 + sl * 1.5); return solid(c);
}

//# node pus_sac | Pus sac | Cloth and skin | johnjohn
//# about A taut sac with clots drifting inside and capillaries over the top.
//# use surface
//# knob scale Scale 0.5 6 2
//# knob drift Drift 0 5 1
//# knob vessels Capillaries 0 1.3 1
//# knob glows Glow 0 4 1
//# color pale Pale_pus 0.97 0.92 0.62
//# color dark Dark_pus 0.72 0.66 0.22
//# color rim Skin 0.80 0.22 0.18
//# out rough number
//# out glow color
vec4 pus_sac(vec3 p, float scale, float drift, float vessels, float glows, vec3 pale, vec3 dark, vec3 rim, out float rough, out vec4 glow) {
    vec3 w = p * scale + 5.0, q = w * 2.2 - gN * 0.35 + vec3(0.0, time * 0.06 * drift, 0.0); float cl = jcells(q * 1.3), face = max(dot(gN, gV), 0.0);
    vec3 c = mix(pale, dark, smoothstep(0.15, 0.7, cl)); c = mix(c, vec3(0.50, 0.42, 0.12), smoothstep(0.35, 0.7, jnoise(q * 1.7 + 4.0)) * 0.6);
    c = mix(rim, c, smoothstep(0.15, 0.65, face)); c = mix(c, vec3(0.62, 0.05, 0.08), sat1((1.0 - smoothstep(0.0, 0.07, abs(jfbm(w * 1.7)))) * 0.75 * vessels));
    c = mix(c, vec3(0.55, 0.16, 0.10), smoothstep(0.1, 0.6, jnoise(w * 1.1 + 9.0)) * 0.45); c *= vec3(0.70, 0.62, 0.55);
    glow = shine(c * (0.16 + 0.05 * sin(time * 2.0 + w.x)) * smoothstep(0.1, 0.8, face) * glows); rough = 0.12; return solid(c);
}

// x: how much maggot (0..1), y: along the body (0..1), z: roundness
vec3 grubs(vec2 q, float t, float s) {
    q *= s; vec2 i = floor(q), f = fract(q); vec3 best = vec3(0.0);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 c = vec2(float(x), float(y)); float h = jhash(vec3(i + c, 3.0)), h2 = jhash(vec3(i + c, 9.0));
        float a = h * 6.283 + sin(t * (1.5 + h2 * 2.0) + h * 40.0) * 0.7, len = 0.30 + 0.08 * sin(t * (4.0 + h2 * 3.0) + h * 20.0); vec2 dir = vec2(cos(a), sin(a));
        vec2 r = f - (c + 0.5 + vec2(sin(t * 0.6 + h * 30.0), cos(t * 0.5 + h2 * 30.0)) * 0.3);
        float u = dot(r, dir), w = dot(r, vec2(-dir.y, dir.x)) + sin(u * 9.0 + t * 5.0 + h * 9.0) * 0.05, k = clamp(u / len, -1.0, 1.0);
        float d = length(vec2(u - k * len, w)) / (0.135 * (1.0 - 0.35 * k)); if (d < 1.0) { float z = sqrt(1.0 - d * d); if (z > best.z) best = vec3(1.0, k * 0.5 + 0.5, z); } }
    return best;
}
vec3 grubColor(vec3 m, vec3 body) { vec3 c = body * (0.45 + 0.6 * m.z) * (0.86 + 0.14 * sin(m.y * 40.0)); return mix(c, vec3(0.16, 0.06, 0.03), smoothstep(0.90, 0.97, m.y)); }
//# node maggots | Maggots | Strange | johnjohn
//# about A solid mass of wriggling maggots, three layers deep.
//# use surface
//# knob scale Scale 0.5 6 2
//# knob speed Speed 0 4 1
//# color body Body 0.93 0.87 0.68
//# color under Underneath 0.24 0.05 0.03
//# out height number
//# out rough number
vec4 maggots(vec3 p, float scale, float speed, vec3 body, vec3 under, out float height, out float rough) {
    vec2 uv = sideOf(p) * scale; float t = time * speed; vec3 a1 = grubs(uv + 0.13, t, 3.1), a2 = grubs(uv * 1.07 + 4.7, t * 0.8 + 5.0, 3.7), a3 = grubs(uv * 0.93 + 9.1, t * 1.2, 4.6), c = under; height = 0.0;
    if (a3.x > 0.0) { c = grubColor(a3, body) * 0.55; height = 0.05 + 0.25 * a3.z; }
    if (a2.x > 0.0) { c = grubColor(a2, body) * 0.8; height = 0.35 + 0.25 * a2.z; }
    if (a1.x > 0.0) { c = grubColor(a1, body); height = 0.65 + 0.35 * a1.z; }
    rough = 0.28; return solid(c);
}

//# node watching_eye | Bloodshot eyeball | Strange | johnjohn
//# about A wet bloodshot eyeball that keeps looking at you and blinks. Best on a ball.
//# use surface
//# knob pupil Pupil 0.05 0.45 0.25
//# knob bloodshot Bloodshot 0 1.3 1
//# knob twitch Twitching 0 3 1
//# knob blinks Blinks_a_second 0 1 0.15
//# knob gaze_x Look_sideways -1 1 0
//# knob gaze_y Look_up -1 1 0
//# color iris Iris 0.30 0.55 0.30
//# color lidc Eyelid 0.74 0.42 0.38
//# toggle lids Eyelids 1
//# out height number
//# out rough number
vec4 watching_eye(vec3 p, float pupil, float bloodshot, float twitch, float blinks, float gaze_x, float gaze_y, vec3 iris, vec3 lidc, float lids, out float height, out float rough) {
    vec3 nn = normalize(gN), w = nn * 0.68 + 3.0; float beat = floor(time * 1.7);
    vec3 g0 = normalize(gV), s0 = normalize(cross(vec3(0.02, 1.0, 0.01), g0)), u0 = cross(g0, s0);
    vec3 dart = vec3(jnoise(vec3(beat, 25.3, 1.4)), 0.0, jnoise(vec3(beat, 25.3, 9.4))) * 0.12 * twitch, g = normalize(g0 + dart + s0 * gaze_x + u0 * gaze_y);
    vec3 up = normalize(vec3(0.02, 1.0, 0.01) - g * g.y), sd = cross(up, g); float r = acos(clamp(dot(nn, g), -1.0, 1.0)); vec2 q = vec2(dot(nn, sd), dot(nn, up));
    float vv = abs(jfbm(nn * 2.6 + 15.0)), v2 = abs(jnoise(nn * 9.0 + 5.5)); vec3 c = mix(vec3(0.95, 0.90, 0.78), vec3(0.92, 0.55, 0.45), smoothstep(0.7, 1.4, r));
    c = mix(c, vec3(0.75, 0.03, 0.06), sat1((1.0 - smoothstep(0.0, 0.075, vv) + (1.0 - smoothstep(0.0, 0.10, v2)) * 0.5) * smoothstep(0.45, 1.0, r) * bloodshot));
    vec3 ir = iris * (0.65 + 0.35 * sin(atan(q.y, q.x + 1e-5) * 34.0 + jnoise(nn * 20.0) * 3.0)); ir = mix(ir, vec3(0.05), smoothstep(0.46, 0.52, r));
    c = mix(c, ir, 1.0 - smoothstep(0.51, 0.54, r)); c = mix(c, vec3(0.005), 1.0 - smoothstep(pupil, pupil + 0.03, r)); rough = 0.05; height = 0.4;
    if (lids > 0.5) {
        float ph = fract(time * blinks + 0.2), bl = 1.0 - smoothstep(0.004, 0.022 + 0.1 * blinks, abs(ph - 0.5)), top = mix(0.60 + 0.05 * sin(time * 0.7), -0.12, bl), bot = mix(-0.58, -0.14, bl), cv = q.x * q.x * 0.35;
        float lid = max(q.y - (top - cv), (bot + cv) - q.y); if (r > 1.5) lid = max(lid, 0.2);
        if (lid > 0.0) {
            c = mix(vec3(0.80, 0.10, 0.14), mix(lidc, lidc * vec3(0.68, 0.43, 0.58), smoothstep(-0.2, 0.5, jnoise(w * 5.0))), smoothstep(0.02, 0.09, lid));
            float fold = smoothstep(0.75, 1.0, sin(lid * 45.0)); c *= 1.0 - 0.4 * fold; rough = 0.38; height = 0.6 + 0.3 * smoothstep(0.0, 0.09, lid) - 0.2 * fold;
        } else c *= 0.55 + 0.45 * (1.0 - smoothstep(-0.12, 0.0, lid));
    }
    return solid(c);
}

//# node grub_egg | Grub egg | Strange | johnjohn
//# about A soft egg lit from inside, with a grub turning over in it. Best on a ball.
//# use surface
//# knob speed Speed 0 4 1
//# knob glows Glow 0 4 1
//# knob vessels Vessels 0 1.2 1
//# knob seed Which_one 0 50 3
//# color bright Middle 0.95 0.42 0.16
//# color rim Rim 0.62 0.10 0.06
//# color grub Grub 0.40 0.09 0.07
//# out rough number
//# out glow color
vec4 grub_egg(vec3 p, float speed, float glows, float vessels, float seed, vec3 bright, vec3 rim, vec3 grub, out float rough, out vec4 glow) {
    vec3 nn = normalize(gN); float id = seed * 0.37, face = max(dot(nn, gV), 0.0), t = time * speed; vec2 q = seenAt(nn) * 1.25;
    float a2 = id + sin(t * 0.7 + id * 5.0) * 0.5 + smoothstep(0.7, 1.0, sin(t * 2.3 + id * 9.0)) * 0.5, ca = cos(a2), sa = sin(a2); q = vec2(ca * q.x + sa * q.y, ca * q.y - sa * q.x);
    float ba = atan(q.y, q.x + 1e-5), br = length(q), along = clamp((ba + 2.6) / 4.6, 0.0, 1.0), body = abs(br - 0.42) - (0.20 - 0.11 * along) * (0.92 + 0.08 * sin(ba * 13.0));
    if (ba < -2.6 || ba > 2.0) body = 0.4;
    body = min(body, length(q - vec2(-0.40, -0.26)) - 0.26);
    float eyeD = length(q - vec2(-0.47, -0.19)) - 0.055, bk = 1.0 - smoothstep(-0.05, 0.05, body); vec3 c = mix(bright, rim, 1.0 - smoothstep(0.2, 0.9, face)) * vec3(0.80, 0.66, 0.60);
    float em = 0.40 * smoothstep(0.1, 0.8, face) * (1.0 - bk * 0.6); c = mix(c, grub * (0.8 + 0.35 * sin(ba * 13.0)), bk * 0.9); c = mix(c, vec3(0.02, 0.0, 0.0), 1.0 - smoothstep(-0.02, 0.02, eyeD));
    c = mix(c, vec3(0.45, 0.02, 0.05), sat1((1.0 - smoothstep(0.0, 0.07, abs(jnoise(nn * 2.6 + id) + 0.5 * jnoise(nn * 6.0 + id)))) * 0.85 * vessels));
    glow = shine(c * em * glows); rough = 0.06; return solid(c);
}

//# node bile_pool | Bubbling bile | Strange | johnjohn
//# about Acid green liquid with bubbles and rafts of brown scum.
//# use surface
//# knob scale Scale 0.5 8 3
//# knob speed Speed 0 4 1
//# knob scum Scum -0.3 0.4 0
//# knob glows Glow 0 4 1
//# color dark Dark 0.30 0.45 0.04
//# color bright Bubbles 0.7 0.85 0.2
//# color scumc Scum_color 0.62 0.50 0.22
//# out height number
//# out rough number
//# out glow color
vec4 bile_pool(vec3 p, float scale, float speed, float scum, float glows, vec3 dark, vec3 bright, vec3 scumc, out float height, out float rough, out vec4 glow) {
    vec2 w = sideOf(p) * scale; float t = time * speed, r = jnoise(vec3(w * 0.8, t * 0.6)) + jnoise(vec3(w * 2.3, t * 1.3)) * 0.5, bub = smoothstep(0.75, 0.9, jnoise(vec3(w * 3.0, t * 2.0)));
    vec3 c = mix(dark, bright, bub) * (0.85 + 0.25 * r); float s = jfbm(vec3(w * 0.5 + t * 0.05, t * 0.04)) + scum, on = smoothstep(0.12, 0.2, s);
    c = mix(c, scumc, on * 0.85); c = mix(c, vec3(0.85, 0.82, 0.55), smoothstep(0.10, 0.13, s) * (1.0 - smoothstep(0.14, 0.18, s)));
    glow = shine(c * (0.18 + bub * 0.35) * (1.0 - 0.8 * on) * glows); height = clamp(0.4 + r * 0.12 + bub * 0.25 + on * 0.15, 0.0, 1.0); rough = mix(0.08, 0.5, on); return solid(c);
}

// ---------------------------------------------------------------- timmy: everything is counted in pixels of the game
float thash(vec2 p) {
    ivec2 i = ivec2(floor(p + 0.5)); uint n = uint(i.x) * 1597334677u ^ uint(i.y) * 3812015801u;
    n = (n ^ (n >> 15u)) * 2246822519u; n = (n ^ (n >> 13u)) * 3266489917u; return float((n ^ (n >> 16u)) >> 8u) / 16777216.0;
}
float tnoise(vec2 p) {
    vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f);
    return mix(mix(thash(i), thash(i + vec2(1.0, 0.0)), f.x), mix(thash(i + vec2(0.0, 1.0)), thash(i + vec2(1.0, 1.0)), f.x), f.y);
}
// noise with its slope: x value, yz slope
vec3 tnoiseD(vec2 p) {
    vec2 i = floor(p), f = p - i, u = f * f * (3.0 - 2.0 * f), du = 6.0 * f * (1.0 - f);
    float a = thash(i), b = thash(i + vec2(1.0, 0.0)), c = thash(i + vec2(0.0, 1.0)), d = thash(i + vec2(1.0, 1.0)), k = a - b - c + d;
    return vec3(a + (b - a) * u.x + (c - a) * u.y + k * u.x * u.y, du * (vec2(b - a, c - a) + k * u.yx));
}
float tfbm(vec2 p) { return tnoise(p) * 0.55 + tnoise(p * 2.03 + 7.1) * 0.3 + tnoise(p * 4.1 + 3.7) * 0.15; }
vec3 tfbmD(vec2 p) { vec3 a = tnoiseD(p), b = tnoiseD(p * 2.03 + 7.1), c = tnoiseD(p * 4.1 + 3.7); return vec3(a.x * 0.55 + b.x * 0.3 + c.x * 0.15, a.yz * 0.55 + b.yz * 0.61 + c.yz * 0.61); }
float tlum(vec3 c) { return dot(c, vec3(0.3, 0.59, 0.11)); }
vec3 tsat(vec3 c, float k) { return max(mix(vec3(tlum(c)), c, k), vec3(0.0)); }
float thued(vec3 c) { return smoothstep(0.05, 0.20, max(max(c.r, c.g), c.b) - min(min(c.r, c.g), c.b)); }
vec2 tturn(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(p.x * c - p.y * s, p.x * s + p.y * c); }
float tbox(vec2 p, vec2 b, float r) { vec2 q = abs(p) - b + r; return min(max(q.x, q.y), 0.0) + length(max(q, vec2(0.0))) - r; }
float lampOn() { return max(dot(normalize(gN), sunDir), 0.0); }
float pxIn(float s) { return max(px * s, 0.001); }
// lines whose width follows the tone. 1: bare paper, 0: ink
float engrave(float v, float per, float tone, float aa) { float x = abs(fract(v / per) - 0.5) * 2.0, a = min(2.0 * aa / per, 0.5), k = mix(-a, 1.0 + a, clamp(tone, 0.0, 1.0)); return 1.0 - smoothstep(k - a, k + a, x); }
float halftone(vec2 w, float per, float v, float aa) { vec2 f = (fract(tturn(w, 0.38) / per) - 0.5) * per; float r = sqrt(clamp(v, 0.0, 1.0)) * per * 0.72; return clamp(0.5 - (length(f) - r) / aa, 0.0, 1.0) * step(0.004, v); }
float wire(float x, float th, float aa) { return clamp(0.5 - (abs(x) - th) / aa, 0.0, 1.0); }
// broken into panes: distance to the nearest crack, and two numbers that belong to the pane
vec3 panes(vec2 p) {
    vec2 n = floor(p), f = p - n, mr = vec2(0.0), mg = vec2(0.0); float md = 8.0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec2 c = vec2(float(i), float(j)), r = c + 0.15 + 0.7 * vec2(thash(n + c), thash(n + c + 57.0)) - f; float l = dot(r, r); if (l < md) { md = l; mr = r; mg = c; } }
    md = 8.0;
    for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { vec2 c = mg + vec2(float(i), float(j)), r = c + 0.15 + 0.7 * vec2(thash(n + c), thash(n + c + 57.0)) - f; vec2 e = mr - r; if (dot(e, e) > 1e-5) md = min(md, dot(0.5 * (mr + r), normalize(r - mr))); }
    return vec3(md, thash(n + mg + 11.0), thash(n + mg + 23.0));
}
vec3 goldTone(float k) { return mix(vec3(0.20, 0.10, 0.03), vec3(1.0, 0.80, 0.40), clamp(k, 0.0, 1.0)); }

//# node worn_iron | Worn painted iron | Metal | timmy
//# about Painted iron, scratched, with the paint gone in patches.
//# use surface
//# knob scale Scale 20 200 60
//# knob wear Wear -0.2 0.3 0.06
//# knob mottled Uneven_paint 0 1 0.2
//# color paint Paint 0.42 0.16 0.13
//# color under Bare_iron 0.07 0.05 0.04
//# out height number
//# out rough number
//# out metal number
vec4 worn_iron(vec3 p, float scale, float wear, float mottled, vec3 paint, vec3 under, out float height, out float rough, out float metal) {
    vec2 w = gamePx(p, scale); float n = tfbm(w * 0.35 + 3.0), worn = smoothstep(0.50, 0.66, n + wear);
    vec3 c = paint * (1.0 + mottled * (tfbm(w * 0.09 + 20.0) - 0.5)); c = mix(c, c * 0.42 + under, sat1(worn * 0.9));
    height = clamp(0.75 - worn * 0.4 + 0.25 * n, 0.0, 1.0); rough = mix(0.35, 0.55, worn); metal = step(0.6, worn); return solid(c);
}

//# node old_grain | Splintery wood | Wood and plants | timmy
//# about Old wood with a deep rough grain you could catch a nail on.
//# use surface
//# knob scale Scale 20 250 70
//# knob rings Grain_lines 4 40 17
//# knob contrast Contrast 0 2 1
//# knob seed Which_piece 0 20 1
//# color woodc Wood 0.55 0.36 0.21
//# out height number
//# out rough number
vec4 old_grain(vec3 p, float scale, float rings, float contrast, float seed, vec3 woodc, out float height, out float rough) {
    vec2 w = gamePx(p, scale); float n = tnoise(vec2(w.x * 0.045 + seed * 7.0, w.y * 0.62 * 0.25 + seed * 3.0)), g = sin(n * rings + w.y * 0.22), f = tnoise(w * vec2(0.07, 0.5) + 5.0), s = tnoise(w * vec2(0.12, 0.9));
    float k = 0.74 + 0.20 * g + 0.26 * f; height = clamp(0.45 + 0.3 * g + 0.25 * s, 0.0, 1.0); rough = 0.8; return solid(woodc * mix(0.87, k, contrast));
}

//# node lava_crust | Broken lava crust | Strange | timmy
//# about Lava flowing under a black crust that has broken up.
//# use surface
//# knob scale Scale 30 400 120
//# knob crackw Crack_width 0.3 3 1
//# knob speed Speed 0 5 1
//# knob glows Glow 0 6 2
//# color crust Crust 0.16 0.10 0.09
//# color hot Hot 0.95 0.30 0.04
//# color hottest Hottest 1.0 0.80 0.30
//# out height number
//# out rough number
//# out glow color
vec4 lava_crust(vec3 p, float scale, float crackw, float speed, float glows, vec3 crust, vec3 hot, vec3 hottest, out float height, out float rough, out vec4 glow) {
    vec2 w = gamePx(p, scale); float t = time * speed, a = abs(tnoise(w * 0.030 + vec2(t * 0.10, t * 0.06)) - 0.5), b = abs(tnoise(w * 0.055 - t * 0.08 + 5.0) - 0.5);
    float k = (1.0 - smoothstep(0.0, 0.16 * crackw, a)) * 0.8 + (1.0 - smoothstep(0.0, 0.10 * crackw, b)) * 0.4, n = tfbm(w * 0.06), in1 = smoothstep(0.02, 0.35, k);
    vec3 c = crust * (0.7 + 0.6 * n), h = mix(hot, hottest, smoothstep(0.35, 0.95, k)); glow = shine(h * in1 * glows); height = clamp((1.0 - in1) * (0.55 + 0.45 * n), 0.0, 1.0); rough = 0.85; return solid(mix(c, h * 0.4, in1));
}

//# node burnt_parchment | Burnt parchment | Paint and paper | timmy
//# about Old spotted parchment, scorched ragged toward its edges.
//# use surface
//# knob scale Scale 50 500 200
//# knob burn Burn_depth 0 4 1
//# knob halfsize Sheet_size 0.2 2 1
//# knob spots Old_stains 0 1.6 1
//# color sheet Parchment 0.85 0.73 0.52
//# color scorch Scorched 0.38 0.22 0.12
//# out height number
//# out rough number
vec4 burnt_parchment(vec3 p, float scale, float burn, float halfsize, float spots, vec3 sheet, vec3 scorch, out float height, out float rough) {
    vec2 u = sideOf(p), w = gamePx(p, scale); float a = tfbm(w * 0.020 + 2.0), b = tnoise(w * vec2(0.35, 0.55)); vec3 c = sheet * (0.80 + 0.26 * a + 0.10 * b);
    c = mix(c, c * vec3(0.72, 0.58, 0.42), sat1(smoothstep(0.56, 0.72, tfbm(w * 0.011 + 17.0)) * 0.55 * spots)); height = clamp(0.5 * a + 0.4 * b, 0.0, 1.0);
    if (burn > 0.05) { float v = (halfsize - max(abs(u.x), abs(u.y))) * scale, e = v - (9.0 * tfbm(w * 0.075 + 5.0) + 2.0 * b) * burn + 1.0; c *= mix(scorch, vec3(1.0), smoothstep(0.0, 15.0 * burn, e)); c *= smoothstep(-0.8, 2.6, e); height *= smoothstep(-0.8, 2.6, e); }
    rough = 0.92; return solid(c);
}

//# node ember_rock | Glowing cracked rock | Stone and ground | timmy
//# about Rough rock split by dark cracks, some of them glowing from below.
//# use surface
//# knob scale Scale 40 400 150
//# knob crackw Crack_width 0.3 4 1
//# knob glows Glow 0 5 1.5
//# knob spread Glowing_part 0 1 0.5
//# color dark Dark_rock 0.24 0.21 0.23
//# color pale Pale_rock 0.42 0.37 0.36
//# color fire Fire 0.95 0.30 0.04
//# out height number
//# out rough number
//# out glow color
vec4 ember_rock(vec3 p, float scale, float crackw, float glows, float spread, vec3 dark, vec3 pale, vec3 fire, out float height, out float rough, out vec4 glow) {
    vec2 w = gamePx(p, scale); float a = tfbm(w * 0.026), b = tfbm(w * 0.115 + 8.0), k = abs(tnoise(w * 0.021 + 9.0) - 0.5) / crackw;
    vec3 c = mix(dark, pale, a) * (0.70 + 0.50 * b) * mix(0.42, 1.0, smoothstep(0.0, 0.022, k)); float on = smoothstep(0.94 - spread, 1.12 - spread, tfbm(w * 0.009 + 4.0));
    glow = shine(fire * glows * (1.0 - smoothstep(0.0, 0.018, k)) * on); height = clamp((0.45 * a + 0.55 * b) * (0.3 + 0.7 * smoothstep(0.0, 0.035, k)), 0.0, 1.0); rough = 0.85; return solid(c);
}

//# node mossy_flags | Chipped mossy paving | Built | timmy
//# about Chipped flagstones laid in rows, with moss creeping over them.
//# use surface
//# knob scale Scale 30 300 80
//# knob joint Joint_width 0 5 1.2
//# knob moss Moss 0 1.4 1
//# knob chips Chipped_edges 0 6 3
//# color dark Dark_stone 0.30 0.28 0.30
//# color pale Pale_stone 0.47 0.44 0.43
//# color mossc Moss_color 0.20 0.27 0.13
//# out height number
//# out rough number
vec4 mossy_flags(vec3 p, float scale, float joint, float moss, float chips, vec3 dark, vec3 pale, vec3 mossc, out float height, out float rough) {
    vec2 w = gamePx(p, scale); float row = floor(w.y / 30.0); vec2 v = vec2(w.x + mod(row, 2.0) * 21.0, w.y) / vec2(42.0, 30.0), id = floor(v), u = (fract(v) - 0.5) * vec2(42.0, 30.0);
    float a = tfbm(w * 0.10 + thash(id) * 40.0), e = tbox(u, vec2(21.0 - joint, 15.0 - joint), 3.0) + a * chips - 0.4 * chips, m = sat1(smoothstep(0.52, 0.72, tfbm(w * 0.03 + 6.0)) * 0.70 * moss);
    vec3 c = mix(dark, pale, thash(id)) * (0.74 + 0.44 * a); c = mix(c, mossc, m); float inside = 1.0 - smoothstep(-0.8, 0.9, e); c *= mix(0.22, 1.0, inside);
    height = clamp((1.0 - smoothstep(-3.0, 1.0, e)) * (0.6 + 0.3 * a + 0.1 * thash(id + 3.0)), 0.0, 1.0); rough = mix(0.75, 0.95, m); return solid(c);
}

vec3 woodWash(vec3 c, vec3 pap, float k) { float mx = max(max(c.r, c.g), max(c.b, 0.001)); return mix(pap, pap * mix(vec3(1.0), c / mx, 0.92) * mix(0.55, 1.0, mx), k); }
//# node woodcut_print | Woodcut | Paint and paper | timmy
//# about Black engraved lines that bend with the shape and get wider away from the sun, colored by hand.
//# use surface
//# knob scale Finer_lines 15 250 60
//# knob tone Lightness -0.5 0.8 0.22
//# knob bend Lines_bend -1 1.5 0.35
//# knob wobble Wobble 0 4 1
//# knob strength Color_strength 0 1 1
//# color tint Color 0.75 0.20 0.13
//# color pap Paper 0.92 0.85 0.70
//# color inkc Ink 0.095 0.070 0.060
//# out height number
//# out rough number
vec4 woodcut_print(vec3 p, float scale, float tone, float bend, float wobble, float strength, vec3 tint, vec3 pap, vec3 inkc, out float height, out float rough) {
    float dif = lampOn(), wob = tnoise(gamePx(p, scale) * 0.09) * 2.2 * wobble, lm = tlum(tint), v = (-p.y + (p.x * p.x + p.z * p.z) * bend) * scale; vec3 c = woodWash(tsat(tint, 1.35), pap, strength);
    c *= mix(0.16 + 0.84 * smoothstep(0.12, 0.72, lm), 1.0, thued(tint)); float k = engrave(v + wob * 0.5, 4.0, dif * 1.35 + tone, pxIn(scale)); if (dif > 0.955) { c = pap * 1.06; k = 1.0; }
    height = k; rough = 0.95; return solid(mix(inkc, c, k));
}

vec3 leadBar(float e) { return mix(vec3(0.035, 0.035, 0.045), vec3(0.20, 0.20, 0.23), (1.0 - smoothstep(0.0, 0.75, abs(e))) * 0.7); }
//# node stained_panes | Stained glass panes | Gems and glass | timmy
//# about Pieces of colored church glass between lead bars, with light behind them.
//# use surface
//# knob scale Scale 40 500 160
//# knob bar Lead_width 0.3 5 1.15
//# knob light Light_behind 0 3 1.1
//# knob streaks Streaks 0 2 1
//# color one First_glass 0.02 0.27 0.15
//# color two Second_glass 0.09 0.46 0.20
//# color three Third_glass 0.04 0.22 0.40
//# color four Rare_glass 0.28 0.10 0.38
//# out height number
//# out rough number
//# out glow color
vec4 stained_panes(vec3 p, float scale, float bar, float light, float streaks, vec3 one, vec3 two, vec3 three, vec3 four, out float height, out float rough, out vec4 glow) {
    vec2 w = gamePx(p, scale); vec3 k = panes(w / 58.0); float e = k.x * 58.0, tex = 1.0 + (0.74 + 0.36 * tfbm(w * 0.045 + 3.0) + 0.16 * tnoise(w * vec2(0.35, 0.06)) - 1.0) * streaks;
    vec3 f = mix(one, two, k.y); f = mix(f, three, step(0.80, k.z)); f = mix(f, four, step(k.z, 0.09));
    f *= tex; f *= 0.72 + 0.36 * smoothstep(0.0, 7.0, e - bar); f += f * smoothstep(0.80, 0.95, tnoise(w * 0.16 + k.y * 40.0)) * 0.35;
    float in1 = smoothstep(bar - 0.45, bar + 0.45, e); glow = shine(f * light * in1 * 1.3); height = 1.0 - smoothstep(bar - 0.6, bar + 0.9, e) * 0.7; rough = mix(0.5, 0.1, in1); return solid(mix(leadBar(e / bar), f * 0.35, in1));
}

//# node paper_lantern | Paper lantern | Paint and paper | timmy
//# about Thin colored paper over ribs, with a flame inside. Best on a ball.
//# use surface
//# knob ribs Ribs 4 40 10 1
//# knob flame Flame 0 2.5 1
//# knob flicker Flicker 0 1 0.1
//# knob fibers Paper_fibers 0 3 1
//# color sheet Paper 0.90 0.28 0.16
//# color fire Fire 1.0 0.78 0.42
//# out height number
//# out rough number
//# out glow color
vec4 paper_lantern(vec3 p, float ribs, float flame, float flicker, float fibers, vec3 sheet, vec3 fire, out float height, out float rough, out vec4 glow) {
    float rib = abs(fract(atan(p.x, p.z + 1e-5) * floor(ribs + 0.5) / TAU + 0.5) - 0.5); vec2 q = seenAt(normalize(gN)), fl = vec2(q.x, -q.y - 0.30) * vec2(1.0, 0.80);
    float heart = exp(-dot(fl, fl) * 2.6) * flame * (1.0 + flicker * (tnoise(vec2(time * 7.0, 3.0)) - 0.5) * 2.0); vec3 f = tsat(sheet, 1.35); float mx = max(max(f.r, f.g), max(f.b, 0.06)); f *= mix(1.0, 0.85 / mx, 0.55 * thued(sheet));
    vec3 g = f * (0.46 + 1.05 * heart) + fire * heart * heart * heart * 0.42; float shade = mix(0.62, 1.0, smoothstep(0.02, 0.10, rib)) * (1.0 + fibers * (0.16 * tnoise(sideOf(p) * vec2(14.0, 26.0)) - 0.10));
    glow = shine(g * shade); height = 1.0 - smoothstep(0.0, 0.25, rib) * 0.6; rough = 0.9; return solid(f * 0.3 * shade);
}

float feltFiber(vec2 w) { return 0.80 + 0.17 * tnoise(tturn(w, 0.6) * vec2(1.25, 0.16)) + 0.17 * tnoise(tturn(w, -0.9) * vec2(1.15, 0.15) + 9.0) + 0.10 * tnoise(tturn(w, 2.0) * vec2(1.5, 0.22) + 4.0); }
float runStitch(float v, float at, float u, float len, float th, float aa) { float x = (abs(fract(u / len) - 0.5) - 0.29) * len; return clamp(0.5 - max(abs(v - at) - th, x) / aa, 0.0, 1.0); }

//# node quilted | Patchwork quilt | Cloth and skin | timmy
//# about Felt squares in quiet colors, some with dots, sewn together by hand.
//# use surface
//# knob scale Scale 60 500 180
//# knob dotted Dotted_squares 0 1 0.28
//# knob seam Sunken_seams 0 1 0.3
//# knob bright Brightness 0.5 3 1.4
//# color one First 0.235 0.300 0.165
//# color two Second 0.300 0.340 0.190
//# color three Third 0.180 0.265 0.215
//# color four Fourth 0.290 0.225 0.150
//# color thread Thread 0.80 0.76 0.58
//# out height number
//# out rough number
vec4 quilted(vec3 p, float scale, float dotted, float seam, float bright, vec3 one, vec3 two, vec3 three, vec3 four, vec3 thread, out float height, out float rough) {
    vec2 w = gamePx(p, scale), id = floor(w / 100.0), f = w - (id + 0.5) * 100.0; float e = 50.0 - max(abs(f.x), abs(f.y)), u = abs(f.x) > abs(f.y) ? f.y : f.x, k = thash(id + 3.0), fb = feltFiber(w);
    vec3 a = k < 0.30 ? one : k < 0.58 ? two : k < 0.80 ? three : k < 0.92 ? four : vec3(0.250, 0.165, 0.230); a *= (0.78 + 0.40 * tfbm(w * 0.012)) * bright;
    if (thash(id + 71.0) > 1.0 - dotted) { vec2 z = abs(fract(tturn(f, 0.785) / 17.0) - 0.5) * 17.0; a *= 1.0 + 0.16 * clamp(0.5 - (length(z) - 2.6), 0.0, 1.0); }
    a *= fb; a *= 1.0 - seam + seam * smoothstep(0.0, 7.0, e); float st = runStitch(e, 4.5, u, 8.0, 0.65, pxIn(scale)) * 0.75; a = mix(a, thread * fb, st);
    height = clamp(0.2 + 0.6 * smoothstep(0.0, 22.0, e) + 0.2 * (fb - 0.9) + st * 0.15, 0.0, 1.0); rough = 0.97; return solid(a);
}

//# node knitted | Knitted wool | Cloth and skin | timmy
//# about Rows of knitted loops in thick wool.
//# use surface
//# knob scale Scale 20 300 80
//# knob gap Dark_between 0 1 0.55
//# knob fuzz Fuzz 0 2 1
//# color wool Wool 0.55 0.33 0.50
//# out height number
//# out rough number
vec4 knitted(vec3 p, float scale, float gap, float fuzz, vec3 wool, out float height, out float rough) {
    vec2 w = gamePx(p, scale), u = w / vec2(9.0, 7.0); float x = fract(u.x) - 0.5, y = fract(u.y + abs(x) * 1.3), k = 1.0 - pow(abs(y - 0.5) * 2.0, 3.0) * gap - smoothstep(0.40, 0.5, abs(x)) * 0.45;
    height = clamp(k, 0.0, 1.0); rough = 1.0; return solid(wool * max(k, 0.0) * (1.05 + 0.25 * (feltFiber(w) - 1.0) * fuzz));
}

//# node stitched_felt | Stitched felt | Cloth and skin | timmy
//# about Soft felt with a sunken seam and a running stitch along both sides of it.
//# use surface
//# knob scale Scale 20 250 70
//# knob gap Between_seams 20 250 70
//# knob len Stitch_length 3 20 6
//# knob thick Thread_width 0.2 2 0.55
//# knob fuzz Fibers 0 1.6 1
//# color feltc Felt 0.74 0.24 0.20
//# color thread Thread 0.95 0.84 0.58
//# out height number
//# out rough number
vec4 stitched_felt(vec3 p, float scale, float gap, float len, float thick, float fuzz, vec3 feltc, vec3 thread, out float height, out float rough) {
    vec2 w = gamePx(p, scale); float fb = feltFiber(w), x = abs(mod(w.x + gap * 0.5, gap) - gap * 0.5), st = runStitch(x, 3.4, w.y, len, thick, pxIn(scale)), seam = clamp(0.6 - x / 0.9, 0.0, 1.0);
    vec3 c = tsat(feltc, 1.18) * (1.0 + (fb * 1.05 - 1.0) * fuzz); c = mix(c, c * 0.45, seam * 0.8); c = mix(c, thread * (0.85 + 0.15 * fb), st * 0.9);
    height = clamp(0.25 + 0.5 * smoothstep(0.0, 6.0, x) + 0.3 * (fb - 1.0) + 0.2 * st, 0.0, 1.0); rough = 0.98; return solid(c);
}

vec3 popColor(vec3 c) { float hu = thued(c); c = tsat(c, 1.75); float mx = max(max(c.r, c.g), max(c.b, 0.04)); return clamp(c * mix(1.0, 0.95 / mx, mix(0.15, 0.72, hu)), vec3(0.0), vec3(1.0)); }
//# node comic_dots | Horror comic print | Paint and paper | timmy
//# about Flat cheap ink with a dotted half shadow, a solid one and one hard highlight.
//# use surface
//# knob scale Finer_dots 15 250 60
//# knob dotsize Dot_strength 0 1.2 0.85
//# knob edge Shadow_edge 0 0.9 0.28
//# knob soft Dotted_band 0.05 0.8 0.38
//# color tint Color 0.60 0.72 0.22
//# color shadowc Shadow_tint 0.38 0.30 0.52
//# toggle spark Highlight 1
//# out rough number
vec4 comic_dots(vec3 p, float scale, float dotsize, float edge, float soft, vec3 tint, vec3 shadowc, float spark, out float rough) {
    vec2 w = gamePx(p, scale); float dif = lampOn(); vec3 f = popColor(tint), sh = f * shadowc; f = mix(f, sh, halftone(w, 4.2, (1.0 - smoothstep(edge, edge + soft, dif)) * dotsize, pxIn(scale)));
    f = mix(sh, f, smoothstep(edge - 0.02, edge + 0.02, dif)); f = mix(f, vec3(1.0), smoothstep(0.955, 0.968, dif) * spark); rough = 0.9; return solid(f);
}

// f: from the tile's middle. Every tile sits a little crooked, so some of them catch the light
vec3 oneTile(vec2 f, vec2 h2, vec2 id, vec3 col, float gold, float aa) {
    float e = min(h2.x - abs(f.x), h2.y - abs(f.y)), a = thash(id + 3.0), b = thash(id + 41.0), tw = 0.5 + 0.5 * sin(time * 0.9 + b * 40.0); vec3 c = col * (0.70 + 0.55 * a); c += c * (f.x + f.y) / (h2.x + h2.y) * (b - 0.5) * 0.8;
    c += mix(col * 0.8, vec3(1.0, 0.82, 0.45), gold) * smoothstep(0.86, 1.0, b) * (0.25 + 0.55 * tw) * mix(0.6, 1.0, gold); return mix(vec3(0.030, 0.026, 0.036), c, smoothstep(0.30, 0.30 + aa * 1.2, e));
}
float tileTop(vec2 f, vec2 h2, vec2 id) { float e = min(h2.x - abs(f.x), h2.y - abs(f.y)); return clamp(smoothstep(0.2, 1.0, e) * (0.75 + 0.25 * (f.x * (thash(id + 41.0) - 0.5) + f.y * (thash(id + 13.0) - 0.5)) / h2.x), 0.0, 1.0); }

//# node gold_mosaic | Gold mosaic | Built | timmy
//# about Small gold and brown tiles, each a little crooked, so that some of them sparkle.
//# use surface
//# knob scale Scale 20 300 70
//# knob size Tile_size 4 30 8.6
//# knob wavy Wavy_rows 0 10 3
//# knob gold Gold 0 1 1
//# color dark Dark_tiles 0.33 0.19 0.075
//# color pale Pale_tiles 0.62 0.43 0.17
//# out height number
//# out rough number
//# out metal number
vec4 gold_mosaic(vec3 p, float scale, float size, float wavy, float gold, vec3 dark, vec3 pale, out float height, out float rough, out float metal) {
    vec2 w = gamePx(p, scale), u = w + vec2(sin(w.y * 0.03), sin(w.x * 0.03)) * wavy; vec3 col = mix(dark, pale, tfbm(w * 0.02)); u /= size; u.x += 0.5 * mod(floor(u.y), 2.0); vec2 id = floor(u), f = (u - id - 0.5) * size;
    height = tileTop(f, vec2(size * 0.5), id); float on = step(0.4, height); rough = mix(0.9, 0.22, on); metal = on * step(0.5, gold); return solid(oneTile(f, vec2(size * 0.5), id, col, gold, pxIn(scale)));
}

vec4 fanScale(vec2 w, float R) {
    float j0 = floor(w.y / R);
    for (int k = 1; k >= -1; k--) { float j = j0 + float(k), off = mod(j, 2.0) * R; vec2 id = vec2(floor((w.x - off) / (2.0 * R) + 0.5), j), r = w - vec2(id.x * 2.0 * R + off, j * R); if (dot(r, r) < R * R * 1.0001) return vec4(length(r), atan(r.y, r.x + 1e-5), id); }
    return vec4(R, 0.0, 0.0, 0.0);
}
//# node fan_mosaic | Fan mosaic | Built | timmy
//# about Overlapping fans laid out of rings of glass tiles, each with a gold rim.
//# use surface
//# knob scale Scale 40 400 130
//# knob twinkle Rim_gold 0 1 1
//# color one First_fan 0.025 0.145 0.310
//# color two Second_fan 0.018 0.270 0.245
//# color rimc Rim 0.34 0.23 0.08
//# color middle Middle 0.26 0.09 0.14
//# out height number
//# out rough number
//# out metal number
vec4 fan_mosaic(vec3 p, float scale, float twinkle, vec3 one, vec3 two, vec3 rimc, vec3 middle, out float height, out float rough, out float metal) {
    vec2 w = gamePx(p, scale); vec4 f = fanScale(w, 60.0); float ring = floor(f.x / 10.0), n = max(floor(TAU * (ring + 0.5) + 0.5), 3.0), ua = (f.y / TAU + 0.5) * n, ia = floor(ua), arc = TAU * max(f.x, 5.0) / n; vec2 at = vec2((ua - ia - 0.5) * arc, f.x - (ring + 0.5) * 10.0);
    vec3 b = mix(one, two, thash(f.zw + 7.0)) * mix(1.25, 0.70, f.x / 60.0); float edge = step(4.5, ring); b = mix(b, rimc, edge); if (ring < 0.5) b = middle;
    vec2 h2 = vec2(arc, 10.0) * 0.5, id = vec2(ia + ring * 57.0, f.z * 13.0 + f.w * 131.0); height = tileTop(at, h2, id); rough = mix(0.9, 0.15, step(0.4, height)); metal = edge * step(0.4, height) * step(0.5, twinkle); return solid(oneTile(at, h2, id, b * 1.4, edge * twinkle, pxIn(scale)));
}

//# node cloisonne | Cloisonne clouds | Metal | timmy
//# about Glassy enamel filled in between gold wires that curl into little clouds.
//# use surface
//# knob scale Scale 40 400 130
//# knob pitch Curl_spacing 4 16 7.5
//# knob thick Wire_width 0.2 2 0.42
//# knob sheen Uneven_glass 0 2 1
//# color dark Dark_enamel 0.012 0.150 0.245
//# color pale Pale_enamel 0.018 0.300 0.290
//# out height number
//# out rough number
//# out metal number
vec4 cloisonne(vec3 p, float scale, float pitch, float thick, float sheen, vec3 dark, vec3 pale, out float height, out float rough, out float metal) {
    vec2 w = gamePx(p, scale), u = w; u.x += 31.0 * mod(floor(u.y / 62.0), 2.0); vec2 id = floor(u / 62.0), f = u - (id + 0.5) * 62.0 - (vec2(thash(id + 3.0), thash(id + 9.0)) - 0.5) * 16.0;
    float r = length(f), sg = thash(id + 21.0) < 0.5 ? 1.0 : -1.0, an = atan(f.y, f.x * sg + 1e-5) + thash(id) * TAU, R = 14.0 + 8.0 * thash(id + 33.0), aa = pxIn(scale), arm = (fract(r / pitch - an / TAU) - 0.5) * pitch;
    vec3 k = mix(dark, pale, tfbm(w * 0.035)); if (r < R) k *= 1.25;
    k *= 1.0 + ((0.62 + 0.55 * tnoise(w * 0.013 + 5.0)) * 1.15 - 1.0) * sheen; float g = max(wire(arm, thick, aa) * step(r, R) * step(2.0, r), wire(r - R, thick, aa));
    k = mix(k, goldTone(0.42 + 0.55 * tnoise(w * 0.05 + 2.0)), g); height = 0.5 + 0.5 * g; rough = mix(0.08, 0.25, g); metal = step(0.5, g); return solid(k);
}

//# node black_light | Black light velvet | Paint and paper | timmy
//# about Black velvet with contour lines in ink that glows under an ultraviolet lamp.
//# use surface
//# knob scale Scale 50 600 250
//# knob lines Lines 3 30 11
//# knob thick Line_width 0.2 3 0.65
//# knob drift Drift 0 30 0
//# knob glows Glow 0 4 1.25
//# color one First_ink 0.03 0.42 0.30
//# color two Second_ink 0.20 0.10 0.62
//# out height number
//# out rough number
//# out glow color
vec4 black_light(vec3 p, float scale, float lines, float thick, float drift, float glows, vec3 one, vec3 two, out float height, out float rough, out vec4 glow) {
    vec2 w = gamePx(p, scale), q = w + vec2(time * drift, 0.0); float nap = 0.65 + 0.7 * tnoise(w * vec2(1.3, 0.55)); vec3 f = tfbmD(q * 0.0085), l = mix(one, two, smoothstep(0.35, 0.65, tfbm(w * 0.006 + 9.0)));
    float gr = max(length(f.yz) * 0.0085 * lines * 0.8, 0.012), k = clamp((thick - (0.5 - abs(fract(f.x * lines) - 0.5)) / gr) / pxIn(scale) + 0.5, 0.0, 1.0);
    glow = shine(l * k * 0.9 * glows); height = clamp(0.3 * nap + 0.4 * k, 0.0, 1.0); rough = 1.0; return solid(mix(l * 0.11 * nap + vec3(0.010, 0.008, 0.026), l, k * 0.6));
}

//# node agate_slab | Polished agate | Gems and glass | timmy
//# about A cut agate with wandering bands and fine lines in them.
//# use surface
//# knob scale Scale 30 500 170
//# knob bands Bands 3 40 13
//# knob fine Fine_lines 0 3 1
//# knob blush Blush 0 1 1
//# color dark Dark_bands 0.255 0.285 0.360
//# color pale Pale_bands 0.500 0.520 0.580
//# color warm Warm_part 0.42 0.31 0.36
//# out rough number
vec4 agate_slab(vec3 p, float scale, float bands, float fine, float blush, vec3 dark, vec3 pale, vec3 warm, out float rough) {
    vec2 w = gamePx(p, scale); float n = tfbm(w * 0.011 + 4.0), b = n * bands, k = 0.5 + 0.5 * sin(b * TAU * 0.5), t = 0.5 + 0.5 * sin(b * TAU * 2.5); vec3 f = mix(dark, pale, k * k); f = mix(f, warm, smoothstep(0.62, 0.75, n) * blush);
    f *= 1.0 + (0.14 * t - 0.10) * fine; f += 0.10 * smoothstep(0.62, 0.9, tnoise(w * vec2(0.012, 0.03) + 8.0)); rough = 0.07; return solid(f);
}

//# node geode | Geode crystals | Gems and glass | timmy
//# about Raw crystal points crowded together, each tilted its own way, a few of them sparkling.
//# use surface
//# knob scale Scale 40 500 150
//# knob edges Bright_edges 0 2 1
//# knob sparkle Sparkle 0 4 1
//# knob mixed Second_color 0 1 0.5
//# color dark1 First_dark 0.095 0.040 0.190
//# color pale1 First_bright 0.265 0.115 0.430
//# color dark2 Second_dark 0.020 0.110 0.150
//# color pale2 Second_bright 0.060 0.330 0.330
//# out height number
//# out rough number
//# out glow color
vec4 geode(vec3 p, float scale, float edges, float sparkle, float mixed, vec3 dark1, vec3 pale1, vec3 dark2, vec3 pale2, out float height, out float rough, out vec4 glow) {
    vec2 w = gamePx(p, scale), u = w / 36.0, id = floor(u); vec3 k = panes(u); vec2 dir = vec2(cos(k.y * TAU), sin(k.y * TAU)); float li = 0.5 + 0.5 * dot(dir, vec2(-0.66, -0.75)), inside = dot(u - id - 0.5, dir), e = k.x * 36.0;
    vec3 b = mix(mix(dark1, pale1, li * li), mix(dark2, pale2, li * li), smoothstep(0.94 - mixed, 1.08 - mixed, tfbm(w * 0.007 + 2.0))); b *= 0.82 + 0.45 * inside + 0.20 * tnoise(w * 0.3); b += b * (1.0 - smoothstep(0.2, 1.6, e)) * 0.9 * edges; b *= 0.60 + 0.40 * smoothstep(0.0, 0.8, abs(e - 2.2)); b *= 1.6;
    glow = shine(vec3(0.75, 0.70, 1.0) * smoothstep(0.965, 0.995, k.z) * smoothstep(0.35, 1.0, sin(time * 1.2 + k.y * 40.0)) * 0.35 * sparkle); height = clamp(0.25 + 0.5 * smoothstep(0.0, 12.0, e) + 0.3 * inside, 0.0, 1.0); rough = 0.12; return solid(b);
}

float sheetHill(vec2 w) { return tnoise(w * 0.0062 + 3.0) * 0.72 + tnoise(w * 0.01426 + 8.0) * 0.28; }
//# node cut_paper | Stacked cut paper | Paint and paper | timmy
//# about A stack of colored sheets, each with a smaller hole than the one above, and a shadow under every edge.
//# use surface
//# knob scale Scale 60 900 320
//# knob sheets Sheets 3 20 10 1
//# knob shadow Shadow 0 1 0.45
//# knob rims Bright_edges 0 1.5 0.3
//# knob drift Drift 0 30 0
//# color top Top_sheets 0.045 0.135 0.245
//# color middle Middle_sheets 0.030 0.270 0.310
//# color low Deep_sheets 0.180 0.480 0.370
//# out height number
//# out rough number
vec4 cut_paper(vec3 p, float scale, float sheets, float shadow, float rims, float drift, vec3 top, vec3 middle, vec3 low, out float height, out float rough) {
    vec2 w = gamePx(p, scale), q = w + vec2(time * drift, sin(time * 0.6) * drift); float n = floor(sheets + 0.5), hh = sheetHill(q), h2 = sheetHill(q - vec2(5.0, 7.0)), l = floor(hh * n), k = clamp((l - n * 0.2) / (n * 0.6), 0.0, 1.0);
    float sh = clamp((h2 * n - (l + 1.0)) * 2.2, 0.0, 1.0), lip = 1.0 - smoothstep(0.0, 0.10, fract(hh * n)), gr = 0.93 + 0.10 * tnoise(tturn(w, 0.5) * vec2(0.9, 0.22)); vec3 b = mix(top, middle, 1.0 - smoothstep(0.45, 1.0, k)); b = mix(b, low, 1.0 - smoothstep(0.0, 0.45, k));
    b = tsat(b, 0.72) * gr * 1.15; b *= 1.0 - shadow * sh; b += b * lip * rims; height = clamp(l / n, 0.0, 1.0); rough = 0.95; return solid(b);
}

// ---------------------------------------------------------------- ggsculpt: places in millimeters, colors in linear light
vec3 ghash(ivec3 p) { uvec3 v = uvec3(p + 32768); v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return vec3(v) * (1.0 / 4294967295.0); }
float gsoft(vec3 p) {
    ivec3 i = ivec3(floor(p)); vec3 f = p - vec3(i); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(mix(ghash(i).x, ghash(i + ivec3(1, 0, 0)).x, f.x), mix(ghash(i + ivec3(0, 1, 0)).x, ghash(i + ivec3(1, 1, 0)).x, f.x), f.y),
        mix(mix(ghash(i + ivec3(0, 0, 1)).x, ghash(i + ivec3(1, 0, 1)).x, f.x), mix(ghash(i + ivec3(0, 1, 1)).x, ghash(i + ivec3(1, 1, 1)).x, f.x), f.y), f.z);
}
float gfbm(vec3 p, int n) { float s = 0.0, a = 0.5, t = 0.0; for (int i = 0; i < n; i++) { s += a * gsoft(p); t += a; a *= 0.5; p = vec3(-0.8 * p.y - 0.6 * p.z, 0.8 * p.x + 0.36 * p.y - 0.48 * p.z, 0.6 * p.x - 0.48 * p.y + 0.64 * p.z) * 2.03 + 7.1; } return s / t; }
vec3 gcells(vec3 p, out vec3 id) {
    ivec3 i = ivec3(floor(p)); vec3 f = p - vec3(i); float a = 9.0, b = 9.0; id = vec3(0.0);
    for (int z = -1; z < 2; z++) for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { ivec3 c = ivec3(x, y, z); vec3 h = ghash(i + c), r = vec3(c) + h - f; float d = dot(r, r); if (d < a) { b = a; a = d; id = h; } else if (d < b) { b = d; } }
    return vec3(sqrt(a), sqrt(b), sqrt(b) - sqrt(a));
}
float gveins(vec3 p, float s) {
    vec3 q = p / s; q += (vec3(gfbm(q * 0.7, 4), gfbm(q * 0.7 + 17.0, 4), gfbm(q * 0.7 + 41.0, 4)) - 0.5) * 2.6;
    float a = abs(gfbm(q * vec3(0.55, 1.1, 0.55) + 3.0, 5) - 0.5) * 2.0, b = abs(gfbm(q * vec3(1.7, 1.2, 1.7) + 11.0, 4) - 0.5) * 2.0; return max(pow(max(0.0, 1.0 - a * 3.2), 3.0), 0.55 * pow(max(0.0, 1.0 - b * 5.0), 3.0));
}

//# node speckled_stoneware | Speckled stoneware | Stone and ground | ggsculpt
//# about Fired stoneware clay with sand grains and dark iron spots in it.
//# use surface
//# knob mm Millimeters_a_unit 10 120 35
//# knob grains Grains 0 0.6 0.2
//# knob spots Iron_spots 0 0.5 0.1
//# knob smoke Fired_dark 0 1 0.3
//# color bright Clay 0.79 0.72 0.61
//# color dark Dark_clay 0.61 0.55 0.48
//# out height number
//# out rough number
vec4 speckled_stoneware(vec3 p, float mm, float grains, float spots, float smoke, vec3 bright, vec3 dark, out float height, out float rough) {
    vec3 q = p * mm, id, k = gcells(q / 1.7, id), c = mix(toLight(bright), toLight(dark), smoke); float n = gsoft(q / 0.55);
    if (id.x > 1.0 - grains) c = mix(c, id.y > 0.5 ? c * 0.45 : c * 1.3, 1.0 - smoothstep(0.2, 0.34, k.x));
    float sp = 0.0; if (id.z > 1.0 - spots) { sp = 1.0 - smoothstep(0.16, 0.3, k.x); c = mix(c, vec3(0.05, 0.025, 0.015), sp); }
    height = clamp(0.35 + 0.5 * n + 0.15 * gfbm(q / 6.0, 3) - 0.2 * sp, 0.0, 1.0); rough = 0.85; return solid(toShow(c));
}

//# node nero_marble | Black veined marble | Stone and ground | ggsculpt
//# about Polished black marble crossed by pale gold veins.
//# use surface
//# knob mm Millimeters_a_unit 20 300 90
//# knob veinsize Vein_size 15 150 48
//# knob amount Veins 0 1.1 0.85
//# knob polish Polish 0 1 1
//# color ground Stone 0.155 0.150 0.155
//# color veinc Veins_color 0.914 0.883 0.828
//# out height number
//# out rough number
vec4 nero_marble(vec3 p, float mm, float veinsize, float amount, float polish, vec3 ground, vec3 veinc, out float height, out float rough) {
    vec3 q = p * mm; float v = smoothstep(0.25, 0.9, gveins(q + 200.0, veinsize)); vec3 c = mix(toLight(ground), toLight(veinc), sat1(v * amount)); c = mix(c, vec3(0.55), (1.0 - smoothstep(0.0, 0.55, polish)) * 0.32);
    height = mix(gsoft(q / 0.4), 0.5, polish); rough = mix(0.7, 0.045, smoothstep(0.3, 0.98, polish)); return solid(toShow(c));
}

//# node banded_sandstone | Banded sandstone | Stone and ground | ggsculpt
//# about Grainy sandstone in wavy layers of yellow and red.
//# use surface
//# knob mm Millimeters_a_unit 15 150 50
//# knob wavy Waviness 0 3 1
//# knob red Red_bands 0 1 0.55
//# knob grain Grains 0 2 1
//# color sandc Sand 0.877 0.743 0.596
//# color redc Red 0.762 0.533 0.409
//# color palec Pale 0.929 0.850 0.730
//# out height number
//# out rough number
vec4 banded_sandstone(vec3 p, float mm, float wavy, float red, float grain, vec3 sandc, vec3 redc, vec3 palec, out float height, out float rough) {
    vec3 q = p * mm, w = q + (vec3(gfbm(q / 60.0, 4), gfbm(q / 55.0 + 9.0, 4), 0.5) - 0.5) * vec3(30.0, 26.0, 0.0) * wavy; float y = w.y + w.x * 0.07, a = gsoft(vec3(1.5, y * 0.11, 2.0)), b = gsoft(vec3(4.0, y * 0.5, 7.0)), f = gsoft(vec3(9.0, y * 1.7, 3.0));
    vec3 c = mix(toLight(sandc), toLight(redc), smoothstep(1.0 - red, 1.3 - red, a)); c = mix(c, toLight(palec), smoothstep(0.55, 0.8, b) * 0.7); c *= 0.8 + 0.3 * f; vec3 id = ghash(ivec3(floor(q / 0.42))); c *= 1.0 + (0.32 * id.x - 0.16) * grain;
    height = clamp(0.45 + 0.2 * f - 0.15 * b + 0.35 * (gsoft(q / 0.42) - 0.3) * grain, 0.0, 1.0); rough = 0.92; return solid(toShow(c));
}

//# node crystal_granite | Coarse granite | Stone and ground | ggsculpt
//# about Granite with clear crystals of white, pink and gray stone and shiny black mica.
//# use surface
//# knob mm Millimeters_a_unit 8 100 32
//# knob mica Black_mica 0 0.6 0.14
//# knob polish Polish 0 1 0.6
//# color white White_crystals 0.828 0.805 0.781
//# color pink Pink_crystals 0.805 0.681 0.629
//# color gray Gray_crystals 0.730 0.730 0.730
//# out height number
//# out rough number
vec4 crystal_granite(vec3 p, float mm, float mica, float polish, vec3 white, vec3 pink, vec3 gray, out float height, out float rough) {
    vec3 q = p * mm, id; gcells(q / 2.6 + (gfbm(q, 3) - 0.5) * 0.5, id); float x = id.x, m = step(1.0 - mica, x); x /= max(1.0 - mica, 0.01);
    vec3 c = x < 0.488 ? toLight(white) : x < 0.79 ? toLight(pink) : toLight(gray); c = mix(c, vec3(0.04, 0.038, 0.036), m); c *= 0.75 + 0.4 * id.y; c = mix(c, vec3(0.6), (1.0 - smoothstep(0.0, 0.55, polish)) * 0.32);
    float s = smoothstep(0.3, 0.98, polish); height = mix(0.3 + 0.4 * id.z + 0.3 * gsoft(q / 0.8), 0.5, s); rough = mix(mix(0.7, 0.25, m), 0.05, s); return solid(toShow(c));
}

//# node masonry | Mason brickwork | Built | ggsculpt
//# about Rough red bricks laid in sandy mortar, all the way through.
//# use surface
//# knob mm Millimeters_a_unit 40 400 130
//# knob joint Joint_width 0 10 3.4
//# knob crooked Crooked 0 4 1
//# knob varied Color_variation 0 1.4 1
//# color one Red_brick 0.730 0.447 0.343
//# color two Dark_brick 0.629 0.381 0.326
//# color mortarc Mortar 0.781 0.762 0.723
//# out height number
//# out rough number
vec4 masonry(vec3 p, float mm, float joint, float crooked, float varied, vec3 one, vec3 two, vec3 mortarc, out float height, out float rough) {
    const vec3 B = vec3(75.0, 25.0, 37.5); vec3 q = p * mm + vec3(11.0, 6.0, 5.0), w = q + (vec3(gsoft(q * 0.23), gsoft(q * 0.23 + 31.0), gsoft(q * 0.23 + 67.0)) - 0.5) * 1.6 * crooked; w.x += mod(floor(w.y / B.y), 2.0) * B.x * 0.5; w.z += 18.75;
    vec3 id = floor(w / B), f = w - id * B, e = min(f, B - f), c; if (p.z == 0.0) e.z = 9.0;
    float d = min(min(e.x, e.y), e.z) - joint * 0.5; rough = 0.93;
    if (d > 0.0) {
        vec3 h = ghash(ivec3(id)), k2; float n = gfbm(q / 5.0, 5); c = mix(toLight(one), toLight(two), h.x * min(varied, 1.0)); c = mix(c, vec3(0.58, 0.3, 0.17), sat1(h.y * h.y * 0.7 * varied)); c *= 0.72 + 0.55 * n;
        vec3 k = gcells(q / 2.4, k2); if (k2.y > 0.82) c = mix(c, k2.z > 0.6 ? vec3(0.7, 0.55, 0.42) : vec3(0.12, 0.06, 0.05), 1.0 - smoothstep(0.18, 0.32, k.x)); height = clamp(0.45 + 0.3 * smoothstep(0.0, 2.5, d) + 0.25 * n, 0.0, 1.0);
    } else { vec3 h = ghash(ivec3(floor(q / 0.7))); float n = gfbm(q / 2.0, 4); c = toLight(mortarc) * (0.7 + 0.5 * n) * (0.85 + 0.3 * h.x); height = clamp(0.15 + 0.25 * n, 0.0, 1.0); }
    return solid(toShow(c));
}

const vec3 GLAZE_ABS[13] = vec3[13](vec3(0.03, 0.03, 0.05), vec3(0.95, 0.35, 0.62), vec3(1.6, 2.8, 4.6), vec3(4.6, 2.9, 0.55), vec3(0.9, 5.2, 4.6), vec3(0.06, 0.07, 0.1), vec3(0.18, 0.5, 0.9), vec3(3.4, 0.75, 1.9), vec3(9.0, 9.0, 8.6), vec3(0.35, 1.2, 4.2), vec3(3.6, 0.5, 0.55), vec3(0.1, 0.1, 0.12), vec3(0.7, 0.5, 1.5));
const vec3 GLAZE_OPQ[13] = vec3[13](vec3(0.0, 0.0, 0.0), vec3(0.05, 0.05, 0.05), vec3(0.02, 0.01, 0.005), vec3(0.015, 0.03, 0.1), vec3(0.1, 0.012, 0.012), vec3(0.9, 0.9, 0.9), vec3(0.72, 0.6, 0.48), vec3(0.02, 0.08, 0.05), vec3(0.004, 0.004, 0.004), vec3(0.06, 0.03, 0.006), vec3(0.03, 0.22, 0.24), vec3(0.85, 0.84, 0.81), vec3(0.2, 0.2, 0.11));
const float GLAZE_COVER[13] = float[13](0.0, 0.12, 0.35, 0.3, 0.35, 0.92, 0.85, 0.15, 0.6, 0.1, 0.45, 0.95, 0.3);
const float GLAZE_ROUGH[13] = float[13](0.05, 0.07, 0.06, 0.05, 0.05, 0.09, 0.32, 0.05, 0.04, 0.05, 0.06, 0.42, 0.14);
const vec3 GLAZE_THIN[13] = vec3[13](vec3(1.0, 1.0, 1.0), vec3(1.0, 1.0, 1.0), vec3(0.42, 0.14, 0.035), vec3(0.5, 0.4, 0.32), vec3(0.78, 0.72, 0.62), vec3(0.72, 0.5, 0.32), vec3(0.6, 0.22, 0.07), vec3(1.0, 1.0, 1.0), vec3(0.16, 0.07, 0.03), vec3(1.0, 1.0, 1.0), vec3(0.7, 0.6, 0.5), vec3(0.82, 0.74, 0.62), vec3(0.6, 0.45, 0.28));
//# node pottery_glaze | Crackled pottery glaze | Gems and glass | ggsculpt
//# about Thirteen real kinds of pottery glaze over clay, running thin and thick, with fine cracks.
//# use surface
//# knob mm Millimeters_a_unit 10 200 45
//# knob thick Thickness 0.05 1 0.5
//# knob runs Runs 0 1 0.5
//# knob crackle Crackle 0 1 0.35
//# color clayc Clay 0.86 0.76 0.67
//# choice kind Glaze Clear|Celadon|Tenmoku|Cobalt|Copper_red|Titanium|Shino|Jade|Mirror_black|Honey|Turquoise|Satin_white|Ash 1
//# out height number
//# out rough number
vec4 pottery_glaze(vec3 p, float mm, float thick, float runs, float crackle, vec3 clayc, float kind, out float height, out float rough) {
    int i = int(clamp(kind + 0.5, 0.0, 12.0)); vec3 q = p * mm; float t = clamp(thick * (1.0 + runs * (2.4 * gfbm(q * vec3(0.10, 0.022, 0.10), 3) - 1.2 - 0.5 * p.y)), 0.02, 1.0), cover = GLAZE_COVER[i], thin = 1.0 - smoothstep(0.12, 0.46, t); vec3 th = GLAZE_THIN[i];
    vec3 base = toLight(clayc), c = base * exp(-GLAZE_ABS[i] * t * 2.2); c = mix(c, GLAZE_OPQ[i], 1.0 - exp(-t * 6.0 * cover / max(0.05, 1.0 - cover * 0.8)));
    float rusty = (i == 2 || i == 5 || i == 6 || i == 8 || i == 12) ? 1.0 : 0.0; c = mix(c, c * mix(vec3(1.0), th, 0.5) + th * 0.25 * rusty, thin); float l = 0.0;
    if (crackle > 0.02) { vec3 id, w = q + (vec3(gsoft(q * 0.3), gsoft(q * 0.3 + 9.0), gsoft(q * 0.3 + 19.0)) - 0.5) * 3.0; float a = gcells(w / 9.0, id).z * 9.0, b = gcells(w / 4.0 + 7.0, id).z * 4.0; l = max(1.0 - smoothstep(0.04, 0.30, a), 0.6 * (1.0 - smoothstep(0.03, 0.2, b))); c *= 1.0 - crackle * l * 0.75; }
    height = clamp(0.3 + 0.6 * t - 0.05 * l * crackle, 0.0, 1.0); rough = GLAZE_ROUGH[i]; return solid(toShow(c));
}

//# node metal_leaf | Metal leaf | Metal | ggsculpt
//# about Thin gold, silver, copper or bronze leaf laid on by hand, slightly wrinkled and rubbed.
//# use surface
//# knob mm Millimeters_a_unit 5 120 30
//# knob polish Polish 0 1 0.5
//# knob rubbed Rubbed_off 0 1 0.25
//# color under Underneath 0.45 0.14 0.09
//# choice kind Metal Gold|Silver|Copper|Bronze 0
//# out height number
//# out rough number
//# out metal number
vec4 metal_leaf(vec3 p, float mm, float polish, float rubbed, vec3 under, float kind, out float height, out float rough, out float metal) {
    vec3 q = p * mm, m = kind < 0.5 ? vec3(1.0, 0.72, 0.3) : kind < 1.5 ? vec3(0.95, 0.93, 0.88) : kind < 2.5 ? vec3(0.95, 0.55, 0.38) : vec3(0.62, 0.4, 0.22); float w = gfbm(q / 1.6, 4), gone = smoothstep(1.0 - rubbed * 0.62, 1.06 - rubbed * 0.62, gfbm(q / 5.0 + 30.0, 5));
    height = clamp((0.4 + 0.6 * w * (1.0 - 0.7 * polish)) * (1.0 - 0.4 * gone), 0.0, 1.0); rough = mix(mix(0.38, 0.09, polish) + w * 0.14, 0.7, gone); metal = 1.0 - step(0.5, gone); return solid(mix(toShow(m), under, gone));
}

// ---------------------------------------------------------------- gginstruments: meters, linear light
float ihash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float inoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(ihash(i), ihash(i + vec2(1.0, 0.0)), f.x), mix(ihash(i + vec2(0.0, 1.0)), ihash(i + vec2(1.0, 1.0)), f.x), f.y); }
float ifbm(vec2 p) { return inoise(p) * 0.5 + inoise(p * 2.1 + 7.3) * 0.27 + inoise(p * 4.3 + 1.7) * 0.15 + inoise(p * 8.7 + 3.1) * 0.08; }

//# node turned_brass | Turned brass | Metal | gginstruments
//# about Brass finished on a lathe, with fine rings around the upright axis like a cymbal.
//# use surface
//# knob rings Rings 5 200 39
//# knob depth Ring_depth 0 1 0.5
//# knob uneven Uneven_bands 0 3 1
//# knob dull Roughness 0.05 0.8 0.26
//# color brassc Brass 0.81 0.65 0.32
//# out height number
//# out rough number
//# out metal number
vec4 turned_brass(vec3 p, float rings, float depth, float uneven, float dull, vec3 brassc, out float height, out float rough, out float metal) {
    float r = p.z == 0.0 ? length(p.xy) : length(p.xz), g = fract(r * rings), fade = clamp(1.4 - px * rings * 1.6, 0.0, 1.0); vec3 al = brassc * brassc; al *= 1.0 + (0.16 * inoise(vec2(r * rings * 0.346, 0.5)) - 0.1) * uneven;
    height = 0.5 + (abs(g - 0.5) * 2.0 - 0.5) * depth * fade; rough = dull; metal = 1.0; return solid(sqrt(max(al, vec3(0.0))));
}

//# node stage_planks | Varnished planks | Wood and plants | gginstruments
//# about A shiny floor of long narrow boards, each of its own shade.
//# use surface
//# knob scale Meters_a_unit 0.1 3 0.7
//# knob width Board_width 0.04 0.4 0.13
//# knob length_ Board_length 0.3 5 1.9
//# knob gapd Dark_gaps 0 1 0.55
//# knob varied Shades 0 2 1
//# knob varnish Varnish 0 1 0.7
//# color woodc Wood 0.62 0.42 0.25
//# out height number
//# out rough number
vec4 stage_planks(vec3 p, float scale, float width, float length_, float gapd, float varied, float varnish, vec3 woodc, out float height, out float rough) {
    vec2 u = sideOf(p) * scale + vec2(0.31, 0.17); float row = floor(u.x / width), y = u.y + ihash(vec2(row, 3.0)) * 2.4, b = floor(y / length_), t = ihash(vec2(row, b) + 100.0); vec2 e = vec2(fract(u.x / width), fract(y / length_));
    float g = ifbm(vec2(u.x * 42.0 + t * 90.0, y * 2.6)), gap = 1.0 - smoothstep(0.0, 0.03, min(e.x, 1.0 - e.x)) + 1.0 - smoothstep(0.0, 0.002, min(e.y, 1.0 - e.y)); vec3 al = woodc * woodc * 1.3; al *= (1.0 + (0.42 * t - 0.26) * varied) * (0.80 + 0.42 * g); al *= 1.0 - gapd * sat1(gap);
    height = clamp(0.8 - 0.7 * sat1(gap) + 0.12 * g * (1.0 - varnish), 0.0, 1.0); rough = mix(0.8, 0.09, varnish) + 0.1 * sat1(gap); return solid(sqrt(max(al, vec3(0.0))));
}

// ---------------------------------------------------------------- mee-channel: trees, in meters
float bh(vec2 i, float w, float s) { i.x = mod(i.x, w); vec3 p = fract(vec3(i.x, i.y, i.x) * vec3(0.1031, 0.1030, 0.0973) + s * 0.137); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float bn(vec2 p, float w, float s) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(bh(i, w, s), bh(i + vec2(1.0, 0.0), w, s), f.x), mix(bh(i + vec2(0.0, 1.0), w, s), bh(i + vec2(1.0, 1.0), w, s), f.x), f.y); }
// noise with cells sx by sy meters that fits around the trunk a whole number of times
float bz(vec2 p, float W, float sx, float sy, float s) { float n = max(3.0, floor(W / sx + 0.5)); return bn(vec2(p.x / W * n, p.y / sy), n, s); }
// x: how far to the nearest crack, y: a number for the plate, zw: where in the plate
vec4 bplates(vec2 p, float W, float sx, float sy, float jit, float s) {
    float n = max(3.0, floor(W / sx + 0.5)), d1 = 9.0, id = 0.0, e = 9.0; vec2 q = vec2(p.x / W * n, p.y / sy), i = floor(q), f = q - i, br = vec2(0.0), bo = vec2(0.0);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 a = vec2(float(x), float(y)), c = i + a, r = a + 0.5 + jit * (vec2(bh(c, n, s), bh(c, n, s + 3.0)) - 0.5) - f; float d = dot(r, r); if (d < d1) { d1 = d; br = r; bo = a; id = bh(c, n, s + 7.0); } }
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { vec2 a = vec2(float(x), float(y)), c = i + a; if (abs(a.x - bo.x) + abs(a.y - bo.y) < 0.5) continue; vec2 r = a + 0.5 + jit * (vec2(bh(c, n, s), bh(c, n, s + 3.0)) - 0.5) - f, k = normalize(r - br + 1e-6); e = min(e, dot(0.5 * (r + br), k) / length(k * vec2(1.0, sx / sy))); }
    return vec4(e, id, -br.x, -br.y);
}
float bridge(vec2 p, float W, float sx, float sy, float s) { p.x += sx * 0.9 * (bz(p, W, sx * 1.6, sy * 0.45, s + 5.0) - 0.5); return abs(bz(p, W, sx, sy, s) - 0.5) * 2.0; }
float fall(float a, float b, float x) { return 1.0 - smoothstep(b, a, x); }   // 1 at b and below, 0 at a and above
float barkHeight(vec2 p, float W, int sp, float s, out float t) {
    float fine = bz(p, W, 0.004, 0.012, s + 20.0); t = 0.0;
    if (sp == 0) {
        float len = bz(p, W, 0.05, 0.011, s), row = bz(p, W, 0.30, 0.10, s + 2.0), dash = smoothstep(0.70, 0.76, len) * smoothstep(0.40, 0.62, row); vec4 c = bplates(p, W, 0.24, 0.34, 0.8, s + 4.0);
        float eyeK = c.y > 0.72 ? fall(0.30, 0.16, length(c.zw * vec2(1.0, 2.6) + vec2(0.0, abs(c.z) * 0.9))) : 0.0, curl = bz(p, W, 0.16, 0.055, s + 9.0), lip = smoothstep(0.60, 0.63, curl) * fall(0.74, 0.66, curl); t = max(dash, eyeK); return 0.72 - 0.45 * t + 0.55 * lip + 0.05 * fine;
    }
    if (sp == 1) {
        vec4 c = bplates(p, W, 0.17, 0.26, 0.9, s); float eyeK = c.y > 0.62 ? fall(0.34, 0.20, length(c.zw * vec2(1.0, 2.0))) : 0.0, foot = fall(1.1, 0.1, p.y + 0.5 * bz(p, W, 0.06, 0.2, s + 3.0)), r = smoothstep(0.05, 0.5, bridge(p, W, 0.035, 0.16, s + 6.0));
        t = max(eyeK, foot * (1.0 - r)); return mix(0.8 - 0.5 * eyeK + 0.12 * bz(p, W, 0.02, 0.012, s + 8.0), r, foot);
    }
    if (sp == 2) { vec4 c = bplates(p, W, 0.055, 0.42, 0.85, s); float e = smoothstep(0.02, 0.16, c.x), lift = smoothstep(-0.1, 0.55, abs(c.w)); t = c.y; return e * (0.45 + 0.45 * lift * (0.5 + c.y)) + 0.12 * bz(p, W, 0.006, 0.09, s + 5.0) * e; }
    if (sp == 3) { vec4 c = bplates(p + 0.012 * vec2(bz(p, W, 0.02, 0.02, s + 1.0), bz(p, W, 0.02, 0.02, s + 2.0)), W, 0.062, 0.105, 0.95, s); float e = smoothstep(0.015, 0.13, c.x), fl = bz(p, W, 0.024, 0.017, s + 6.0) + 0.35 * c.y; t = fract(fl * 3.2); return e * (0.55 + 0.13 * floor(fl * 3.2)) + 0.05 * fine; }
    if (sp == 4) {
        vec2 q = p + vec2(0.022 * (bz(p, W, 0.07, 0.09, s + 1.0) - 0.5), 0.03 * bz(p, W, 0.03, 0.05, s + 2.0)); vec4 c = bplates(q, W, 0.040, 0.15, 0.95, s), b = bplates(q, W, 0.030, 0.042, 0.9, s + 6.0); float k = smoothstep(0.0, 0.30, c.x + 0.10 * (bz(p, W, 0.010, 0.022, s + 3.0) - 0.5)), br = smoothstep(0.0, 0.14, b.x);
        t = 0.6 * c.y + 0.4 * bz(p, W, 0.05, 0.11, s + 8.0); return k * mix(0.74, 1.0, br) * (0.74 + 0.16 * c.y) + 0.14 * bz(p, W, 0.006, 0.030, s + 9.0) * k;
    }
    if (sp == 5) {
        vec2 q = p + vec2(0.05 * (bz(p, W, 0.14, 0.22, s + 1.0) - 0.5), 0.06 * bz(p, W, 0.06, 0.10, s + 2.0)); vec4 c = bplates(q, W, 0.085, 0.42, 0.95, s), b = bplates(q, W, 0.036, 0.085, 0.9, s + 6.0); float k = smoothstep(0.0, 0.34, c.x + 0.10 * (bz(p, W, 0.018, 0.05, s + 3.0) - 0.5)), br = smoothstep(0.0, 0.16, b.x);
        t = 0.6 * c.y + 0.4 * bz(p, W, 0.08, 0.05, s + 8.0); return k * mix(0.72, 1.0, br) * (0.72 + 0.16 * c.y) + 0.14 * bz(p, W, 0.010, 0.05, s + 9.0) * k;
    }
    if (sp == 6) { vec4 c = bplates(p, W, 0.036, 0.040, 0.95, s); float e = smoothstep(0.02, 0.20, c.x); t = c.y; return e * (0.55 + 0.38 * c.y - 0.35 * c.w * (0.4 + c.y)) + 0.06 * fine; }
    float r = bridge(p, W, 0.17, 2.6, s), k = smoothstep(0.02, 0.5, r), f2 = bz(p + vec2(0.03 * bz(p, W, 0.1, 0.5, s + 2.0), 0.0), W, 0.013, 0.55, s + 5.0), f3 = bz(p, W, 0.005, 0.22, s + 6.0); t = bz(p, W, 0.20, 1.1, s + 8.0); return k * 0.66 + 0.22 * f2 + 0.12 * f3;
}
vec3 barkColor(vec2 p, float W, int sp, float s, float h, float t, float up) {
    float big = bz(p, W, 0.30, 0.5, s + 30.0), sm = bz(p, W, 0.012, 0.02, s + 31.0); vec3 c;
    if (sp == 0) { c = mix(vec3(0.88, 0.86, 0.81), vec3(0.80, 0.69, 0.58), smoothstep(0.55, 0.85, bz(p, W, 0.25, 0.07, s + 11.0)) * 0.8); c = mix(c, vec3(0.93, 0.80, 0.66), smoothstep(0.95, 1.2, h)); c = mix(c, vec3(0.13, 0.11, 0.10), smoothstep(0.25, 0.75, t)); c = mix(c, vec3(0.19, 0.16, 0.14), fall(0.55, 0.0, p.y + 0.4 * big) * 0.85); }
    else if (sp == 1) { c = mix(vec3(0.62, 0.65, 0.50), vec3(0.74, 0.74, 0.66), big); c = mix(c, vec3(0.13, 0.12, 0.10), smoothstep(0.2, 0.7, t)); }
    else if (sp == 2) c = mix(vec3(0.13, 0.11, 0.10), mix(vec3(0.45, 0.42, 0.38), vec3(0.58, 0.55, 0.50), t), smoothstep(0.05, 0.55, h));
    else if (sp == 3) { c = mix(vec3(0.12, 0.07, 0.055), mix(vec3(0.47, 0.29, 0.20), vec3(0.66, 0.45, 0.33), t * 0.7 + 0.3 * sm), smoothstep(0.08, 0.5, h)); c = mix(c, vec3(0.78, 0.46, 0.26) * (0.75 + 0.35 * h), smoothstep(6.0, 14.0, up) * 0.7); }
    else if (sp == 4) c = mix(vec3(0.11, 0.095, 0.08), mix(vec3(0.42, 0.39, 0.34), vec3(0.56, 0.54, 0.49), t), smoothstep(0.08, 0.7, h));
    else if (sp == 5) c = mix(vec3(0.20, 0.10, 0.055), mix(vec3(0.36, 0.29, 0.245), vec3(0.50, 0.42, 0.36), t), smoothstep(0.10, 0.62, h));
    else if (sp == 6) c = mix(vec3(0.20, 0.13, 0.115), mix(vec3(0.42, 0.35, 0.34), vec3(0.58, 0.52, 0.50), t), smoothstep(0.08, 0.6, h));
    else { c = mix(vec3(0.17, 0.075, 0.05), mix(vec3(0.50, 0.26, 0.165), vec3(0.62, 0.41, 0.31), t), smoothstep(0.12, 0.85, h)); c = mix(c, vec3(0.50, 0.44, 0.40), smoothstep(0.62, 0.85, big) * 0.35 * h); }
    return c * (0.88 + 0.24 * sm);
}
float mhash(vec3 p) { p = fract(p * vec3(0.1031, 0.1130, 0.1370)); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float mnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(mhash(i), mhash(i + vec3(1.0, 0.0, 0.0)), f.x), mix(mhash(i + vec3(0.0, 1.0, 0.0)), mhash(i + vec3(1.0, 1.0, 0.0)), f.x), f.y), mix(mix(mhash(i + vec3(0.0, 0.0, 1.0)), mhash(i + vec3(1.0, 0.0, 1.0)), f.x), mix(mhash(i + vec3(0.0, 1.0, 1.0)), mhash(i + vec3(1.0, 1.0, 1.0)), f.x), f.y), f.z);
}
float mfbm(vec3 p) { return 0.53 * mnoise(p) + 0.27 * mnoise(p * 2.03 + 7.1) + 0.14 * mnoise(p * 4.1 + 3.7) + 0.06 * mnoise(p * 8.3); }

//# node tree_bark | Bark of eight trees | Wood and plants | mee-channel
//# about The bark of eight kinds of trees, wrapped around the upright axis, with moss and lichen.
//# use surface
//# knob radius Trunk_radius 0.05 1 0.2
//# knob up Height_on_the_tree 0 14 1.5
//# knob moss Moss 0 1 0.35
//# knob lichen Lichen 0 1 0.6
//# knob seed Which_tree 0 40 3
//# color mossc Moss_color 0.36 0.42 0.18
//# color lichenc Lichen_color 0.58 0.63 0.52
//# choice kind Tree Birch|Aspen|Hickory|Red_pine|White_oak|Douglas_fir|Spruce|Redwood 4
//# out height number
//# out rough number
vec4 tree_bark(vec3 p, float radius, float up, float moss, float lichen, float seed, vec3 mossc, vec3 lichenc, float kind, out float height, out float rough) {
    int sp = int(clamp(kind + 0.5, 0.0, 7.0)); float W = TAU * radius, sd = floor(seed), t; vec2 q = vec2((atan(p.z, p.x + 1e-5) / TAU + 0.5) * W, p.y * radius + up); if (p.z == 0.0) { W = 40.0 * radius; q.x = p.x * radius + W * 0.5; }
    vec3 l = p * radius + vec3(3.0, up, 5.0); float h = barkHeight(q, W, sp, sd, t); vec3 c = barkColor(q, W, sp, sd, h, t, up); h = clamp(h, 0.0, 1.0); c *= mix(0.6, 1.0, smoothstep(0.0, 0.7, h));
    float m = sat1(smoothstep(0.50, 0.72, mnoise(l * vec3(3.0, 1.2, 3.0) + sd) + 0.35 * mnoise(l * 9.0) - 0.45 + 0.6 * moss) * step(0.01, moss)), mf = mnoise(l * 160.0); c = mix(c, mix(mossc * 0.48, mossc, mf) * (0.6 + 0.4 * h), 0.85 * m);
    if (sp != 7 && sp != 0) { float li = smoothstep(0.66, 0.70, mnoise(l * 13.0 + sd) * 0.6 + 0.4 * mnoise(l * 37.0)) * smoothstep(1.05 - lichen, 1.25 - lichen, mnoise(l * 1.7 + 9.0)); c = mix(c, lichenc * (0.75 + 0.35 * mf), li * 0.75 * (1.0 - m)); }
    height = clamp(h + 0.12 * m * mf, 0.0, 1.0); rough = mix(0.85, 0.95, m); return solid(c);
}

const vec3 SAPWOOD[8] = vec3[8](vec3(0.90, 0.80, 0.62), vec3(0.93, 0.88, 0.74), vec3(0.90, 0.79, 0.58), vec3(0.93, 0.80, 0.56), vec3(0.86, 0.73, 0.51), vec3(0.92, 0.78, 0.56), vec3(0.93, 0.85, 0.68), vec3(0.91, 0.77, 0.58));
const vec3 HEARTWOOD[8] = vec3[8](vec3(0.80, 0.63, 0.43), vec3(0.86, 0.78, 0.60), vec3(0.67, 0.46, 0.30), vec3(0.80, 0.52, 0.31), vec3(0.63, 0.46, 0.29), vec3(0.76, 0.46, 0.27), vec3(0.86, 0.72, 0.52), vec3(0.58, 0.25, 0.16));
//# node log_end | Sawn log | Wood and plants | mee-channel
//# about Freshly cut wood: rings on the top, long grain on the sides, darker in the heart.
//# use surface
//# knob diameter Diameter_in_meters 0.1 1.5 0.45
//# knob rings Ring_strength 0 2.5 1
//# knob heartk Dark_heart 0 1 0.77
//# knob barkw Bark_ring 0 0.2 0.05
//# knob seed Which_log 0 40 3
//# choice kind Tree Birch|Aspen|Hickory|Red_pine|White_oak|Douglas_fir|Spruce|Redwood 5
//# out height number
//# out rough number
vec4 log_end(vec3 p, float diameter, float rings, float heartk, float barkw, float seed, float kind, out float height, out float rough) {
    int sp = int(clamp(kind + 0.5, 0.0, 7.0)); float D = diameter, rad = D * 0.5; vec3 l = (p.z == 0.0 ? vec3(p.x, 0.0, p.y) : p) * rad; float e = p.z == 0.0 ? 1.0 : smoothstep(0.35, 0.85, abs(gO.y)), r = length(l.xz), rel = r / rad, an = atan(l.z, l.x + 1e-6);
    float per = max(0.0045, D * 0.017), rr = r + D * 0.012 * mnoise(vec3(cos(an) * 2.0 + 9.0, sin(an) * 2.0 + 9.0, seed)) + D * 0.006 * mnoise(l * 9.0 + 40.0), f = fract(rr / per), late = smoothstep(0.45, 0.95, f) * (1.0 - smoothstep(0.96, 1.0, f));
    vec3 c = mix(SAPWOOD[sp], HEARTWOOD[sp], fall(heartk + 0.03, heartk - 0.03, rel)); c *= 1.0 - sat1(0.30 * late * clamp(per / max(px * rad, 1e-5) * 0.35, 0.0, 1.0) * mix(0.75, 1.0, e) * rings);
    float gr = mnoise(vec3(l.x * 130.0, l.y * 7.0, l.z * 130.0) + 50.0), g2 = mnoise(vec3(l.x * 38.0, l.y * 2.5, l.z * 38.0) + 50.0); c *= mix(0.80 + 0.26 * gr + 0.16 * (g2 - 0.5), 0.93 + 0.12 * mnoise(l * 150.0 + 70.0), e); height = clamp(0.4 + 0.4 * gr * (1.0 - e) + 0.15 * (1.0 - late) + 0.1 * g2, 0.0, 1.0); rough = 0.72;
    float edge = 1.0 - barkw + (mnoise(l * 40.0 + 20.0) - 0.5) * barkw * 0.35, b = step(edge, rel) * step(0.001, barkw) * e; c = mix(c, vec3(0.78, 0.80, 0.50), smoothstep(edge - 0.02, edge, rel) * 0.55 * step(0.001, barkw) * e); c = mix(c, vec3(0.22, 0.16, 0.12) * (0.7 + 0.6 * gr), b); return solid(c);
}

//# node forest_floor | Leaf litter and moss | Stone and ground | mee-channel
//# about Brown leaf litter with patches of moss and trodden dirt.
//# use surface
//# knob scale Meters_a_unit 0.2 6 1.2
//# knob moss Moss 0 1 0.47
//# knob trodden Trodden 0 1 0.15
//# color dark Dark_litter 0.33 0.22 0.14
//# color pale Pale_litter 0.50 0.35 0.21
//# color mossc Moss_color 0.37 0.43 0.15
//# color dirtc Dirt 0.50 0.40 0.30
//# out height number
//# out rough number
vec4 forest_floor(vec3 p, float scale, float moss, float trodden, vec3 dark, vec3 pale, vec3 mossc, vec3 dirtc, out float height, out float rough) {
    vec2 w = sideOf(p) * scale + 20.0; float n1 = mfbm(vec3(w * 1.05, 1.0)), n2 = mnoise(vec3(w * 2.3, 4.0)), n3 = mnoise(vec3(w * vec2(31.0, 27.0), 2.0)), n4 = mnoise(vec3(w * vec2(70.0, 88.0), 9.0)); vec3 litter = mix(dark, pale, clamp(n3 * 0.7 + n4 * 0.5 - 0.1, 0.0, 1.2)); litter = mix(litter, vec3(0.62, 0.46, 0.26), smoothstep(0.80, 0.9, n4) * 0.6);
    float m = smoothstep(0.93 - moss, 1.07 - moss, n1 + (n2 - 0.5) * 0.25); vec3 c = mix(litter, mix(mossc * 0.55, mossc, n3), m * 0.85), dirt = mix(dirtc * vec3(0.76, 0.725, 0.70), dirtc, n2 * 0.6 + n4 * 0.4); float d = smoothstep(0.35, 0.75, trodden + (n2 - 0.5) * 0.6); c = mix(c, dirt, d); c = mix(c, litter * 0.92, smoothstep(0.62, 0.8, n3) * 0.5); c *= 0.78 + 0.22 * n3;
    height = clamp(0.4 * n3 + 0.2 * n4 + 0.35 * n2 - 0.15 * d, 0.0, 1.0); rough = 0.95; return solid(c);
}

//# node lumber_plaid | Lumberjack plaid | Cloth and skin | mee-channel
//# about A thick red and black checked shirt with thin yellow lines.
//# use surface
//# knob scale Checks 0.5 10 3
//# knob lines Yellow_lines 0 1 0.55
//# knob weave Weave 0 1 0.12
//# color red First 0.50 0.13 0.11
//# color dark Second 0.09 0.07 0.08
//# color linec Lines_color 0.80 0.68 0.44
//# out height number
//# out rough number
vec4 lumber_plaid(vec3 p, float scale, float lines, float weave, vec3 red, vec3 dark, vec3 linec, out float height, out float rough) {
    vec2 k = sideOf(p) * scale, f = fract(k), ln = abs(fract(k + 0.25) - 0.5); float a = step(f.x, 0.5), b = step(f.y, 0.5), w = sin(k.x * 100.0) * sin(k.y * 100.0) * clamp(1.6 - px * scale * 60.0, 0.0, 1.0); vec3 c = mix(red, dark, (a + b) * 0.42); c = mix(c, linec, max(step(ln.x, 0.022), step(ln.y, 0.022)) * lines); c *= 1.0 - weave + weave * w;
    height = clamp(0.5 + 0.2 * w + 0.3 * (mnoise(vec3(k * 0.6 + 9.0, 2.0)) - 0.5), 0.0, 1.0); rough = 0.95; return solid(c);
}

// ---------------------------------------------------------------- ggcanvas: cloth, varnish and paper
float cfbm(vec2 p) { return tnoise(p) * 0.5 + tnoise(p * 2.03 + 7.1) * 0.27 + tnoise(p * 4.1 + 3.7) * 0.15 + tnoise(p * 8.3 + 1.3) * 0.08; }
float cnoise(vec2 p) { return clamp(0.5 + 0.66 * (tnoise(p + 131.7) + tnoise(vec2(0.62 * p.x + 0.78 * p.y, 0.62 * p.y - 0.78 * p.x) * 1.09 + 57.3) - 1.0), 0.0, 1.0); }
float chash(vec2 p, float k) { return thash(p + vec2(k * 37.0, k * 91.0)); }

//# node artist_canvas | Artist canvas | Cloth and skin | ggcanvas
//# about Woven canvas with uneven threads. Plug a picture into it to see it painted on cloth.
//# use surface
//# in paint color 0 0 0 0
//# knob threads Threads 5 100 26
//# knob uneven Uneven_threads 0 3 1
//# knob strands Twisted_strands 0 3 1
//# knob shade Dark_between 0 1 0.3
//# color clothc Cloth 0.88 0.83 0.74
//# out height number
//# out rough number
vec4 artist_canvas(vec3 p, vec4 paint, float threads, float uneven, float strands, float shade, vec3 clothc, out float height, out float rough) {
    vec2 u = sideOf(p) * threads; u += vec2(cfbm(vec2(u.x * 0.6, u.y * 0.07)) - 0.5, cfbm(vec2(u.x * 0.07, u.y * 0.6) + 31.0) - 0.5) * 0.9 * uneven; vec2 f = fract(u) * 2.0 - 1.0, c = floor(u); float s = mod(c.x + c.y, 2.0) < 0.5 ? 1.0 : -1.0;
    float warp = sqrt(max(1.0 - f.x * f.x * 0.9, 0.0)) + 0.5 * s * cos(f.y * 1.5707963), weft = sqrt(max(1.0 - f.y * f.y * 0.9, 0.0)) - 0.5 * s * cos(f.x * 1.5707963); bool up = warp > weft; float th = 0.8 + 0.4 * thash(up ? vec2(c.x, 3.0) : vec2(c.y + 977.0, 5.0)), k = thash(up ? vec2(c.x, 9.0) : vec2(c.y + 977.0, 9.0)); vec2 g = up ? f : f.yx;
    float st = (0.09 * sin((g.x * 1.1 + g.y) * 4.712389 + k * 6.28) + 0.13 * (tnoise(vec2((g.x * 1.1 + g.y) * 6.0 + k * 90.0, (g.y - g.x) * 0.9 + 40.0 * thash(c))) - 0.5)) * (1.0 - g.x * g.x) * strands, h = (max(warp, weft) - 1.12 + st) * 1.3 * th; height = clamp(0.62 + 0.55 * h, 0.0, 1.0);
    vec3 col = clothc * (1.0 + (tnoise(u * 0.13) - 0.5) * 0.06); col = paint.rgb + col * (1.0 - clamp(paint.a, 0.0, 1.0)); rough = mix(0.95, 0.6, clamp(paint.a, 0.0, 1.0)); return solid(col * (1.0 - shade * (1.0 - height)));
}

// distance to the nearest crack of a dry mud pattern
float mudCrack(vec2 q, float k) {
    vec2 c = floor(q), a = vec2(0.0), ia = c; float d1 = 9.0, d = 9.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 e = c + vec2(float(x), float(y)), r = e + 0.12 + 0.76 * vec2(chash(e, k), chash(e, k + 1.0)) - q; if (dot(r, r) < d1) { d1 = dot(r, r); a = r; ia = e; } }
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { if (abs(x) + abs(y) == 0) continue; vec2 e = ia + vec2(float(x), float(y)), r = e + 0.12 + 0.76 * vec2(chash(e, k), chash(e, k + 1.0)) - q; d = min(d, dot(0.5 * (a + r), normalize(r - a))); }
    return d;
}
float thinLine(float d, float w, float aa) { return clamp((w - abs(d)) / aa + 0.5, 0.0, 1.0) * min(1.0, 2.0 * w / aa); }
//# node cracked_varnish | Cracked varnish | Paint and paper | ggcanvas
//# about An old oil painting whose varnish has gone brown and broken into little islands with raised rims.
//# use surface
//# in paint color 0.55 0.38 0.24 1
//# knob mm Millimeters_a_unit 10 200 45
//# knob amount Cracks 0 1 0.7
//# knob island Island_size 2 20 6.5
//# knob width Crack_width 0.3 4 1
//# knob age Browned 0 2.5 0.7
//# knob curl Raised_rims 0 1 0.6
//# color crackc In_the_cracks 0.10 0.07 0.05
//# out height number
//# out rough number
vec4 cracked_varnish(vec3 p, vec4 paint, float mm, float amount, float island, float width, float age, float curl, vec3 crackc, out float height, out float rough) {
    vec2 q = sideOf(p) * mm, w = q + 0.9 * (vec2(cnoise(q / 3.0), cnoise(q / 3.0 + 35.0)) - 0.5) + 0.25 * vec2(cnoise(q / 0.7), cnoise(q / 0.7 + 35.0)); float aa = pxIn(mm), on = smoothstep(0.75 - 0.65 * amount, 1.0 - 0.6 * amount, cnoise(q / 40.0 + 55.0) * 0.8 + 0.2) * step(0.001, amount);
    float d1 = mudCrack(w / island, 90.0) * island, d2 = mudCrack(w / (island * 0.37) + 11.0, 94.0) * island * 0.37, fine = smoothstep(0.35, 0.65, cnoise(q / 9.0 + 61.0)), a = on * max(thinLine(d1, (0.09 + 0.10 * amount * cnoise(q / 2.0)) * width, aa), 0.8 * fine * thinLine(d2, (0.045 + 0.04 * amount) * width, aa));
    vec3 c = paint.rgb; float br = age * (0.55 + 0.25 * cnoise(q / 45.0 + 15.0)); c = toShow((toLight(c) + 0.012 * br) * exp(-br * vec3(0.10, 0.27, 0.72) * 1.6)); c = mix(c, crackc, 0.82 * a); height = clamp(0.5 + on * curl * (0.45 * exp(-d1 / 0.7) + 0.2 * fine * exp(-d2 / 0.35)) - 0.8 * a, 0.0, 1.0); rough = mix(0.16, 0.8, a); return solid(c);
}

//# node foxed_paper | Foxed old paper | Paint and paper | ggcanvas
//# about Yellowed paper with rusty spots in clouds, tea stains and soft creases.
//# use surface
//# in paint color 0 0 0 0
//# knob mm Millimeters_a_unit 20 300 80
//# knob spots Rusty_spots 0 1 0.6
//# knob age Yellowed 0 2 0.5
//# knob tea Tea_stains 0 1 0.35
//# knob crumpled Crumpled 0 1 0.4
//# color sheet Paper 0.95 0.93 0.88
//# out height number
//# out rough number
vec4 foxed_paper(vec3 p, vec4 paint, float mm, float spots, float age, float tea, float crumpled, vec3 sheet, out float height, out float rough) {
    vec2 q = sideOf(p) * mm; vec3 c = toLight(paint.rgb + sheet * (1.0 - clamp(paint.a, 0.0, 1.0))), f = vec3(0.0), st = vec3(0.0); float crowd = smoothstep(0.25, 0.75, cnoise(q / 38.0 + 70.0));
    for (int n = 0; n < 2; n++) { float C = n == 0 ? 11.0 : 4.0, k = 80.0 + float(n); vec2 i0 = floor(q / C); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 e = i0 + vec2(float(x), float(y)); if (chash(e, k) > (0.12 + 0.75 * spots) * (0.25 + 0.75 * crowd)) continue; float z = chash(e, k + 2.0), R = C * (0.03 + 0.17 * z * z), d = distance(q, (e + vec2(chash(e, k + 4.0), chash(e, k + 6.0))) * C) / R * (0.8 + 0.4 * cnoise(q / 0.7)); f += (0.25 + 0.75 * chash(e, 88.0)) * (0.7 * exp(-d * d * 1.3) + 0.5 * exp(-d * d * 9.0)) * vec3(0.18, 0.48, 1.0); } }
    c *= exp(-1.05 * spots * f); vec2 i1 = floor(q / 24.0);
    if (tea > 0.0) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 e = i1 + vec2(float(x), float(y)); if (chash(e, 70.0) > 0.15 + 0.55 * tea) continue; float z = chash(e, 73.0), R = (0.35 + 9.0 * z * z * z) * (0.86 + 0.28 * cnoise(q / (0.6 + 2.5 * z))), d = distance(q, (e + vec2(chash(e, 71.0), chash(e, 72.0))) * 24.0) / R; st += vec3(0.16, 0.36, 0.80) * tea * (0.30 * fall(1.03, 0.97, d) + 0.55 * smoothstep(0.80, 0.98, d) * fall(1.04, 0.99, d)) * (0.5 + chash(e, 74.0)); }
    c *= exp(-st); float a = age * (0.55 + 0.25 * cnoise(q / 45.0 + 15.0)); c = (c + 0.012 * a) * exp(-a * vec3(0.10, 0.27, 0.72));
    vec2 u = q / 34.0; u += 0.35 * vec2(cnoise(u * 1.7 + 5.0), cnoise(u * 1.7 + 25.0)); float cr = 3.4 * abs(cnoise(u) - 0.5) + 1.7 * abs(cnoise(vec2(0.454 * q.x + 0.891 * q.y, 0.454 * q.y - 0.891 * q.x) / 21.0 + 60.0) - 0.5) + 0.6 * cnoise(q / 9.0); height = clamp(0.5 + (cr * 0.4 - 0.4) * crumpled + 0.06 * (cfbm(q * 1.3) - 0.5), 0.0, 1.0); rough = 0.93; return solid(toShow(c));
}

//# node pastel_marble | Pastel marble | Stone and ground | ggcanvas
//# about Cream, blush and lilac marble with soft wandering veins.
//# use surface
//# knob scale Scale 40 800 260
//# knob veins Veins 0 1.4 0.42
//# knob clouds Clouds 0 2 0.75
//# color cream Upper 0.977 0.951 0.918
//# color blush Middle 0.965 0.906 0.886
//# color lilac Lower 0.895 0.865 0.930
//# color veinc Vein_color 0.76 0.71 0.79
//# out rough number
vec4 pastel_marble(vec3 p, float scale, float veins, float clouds, vec3 cream, vec3 blush, vec3 lilac, vec3 veinc, out float rough) {
    vec2 w = gamePx(p, scale) + 700.0; float k = clamp(0.5 - 0.5 * p.y + (cfbm(w * 0.0045 + 20.0) - 0.5) * clouds, 0.0, 1.0); vec3 c = mix(mix(cream, blush, smoothstep(0.0, 0.5, k)), lilac, smoothstep(0.42, 1.0, k));
    vec2 q = w + (vec2(cfbm(w * 0.006), cfbm(w * 0.006 + 40.0)) - 0.5) * 170.0; float a = abs(cfbm(q * vec2(0.0042, 0.0075)) - 0.5), b = abs(cfbm(q * vec2(0.013, 0.008) + 70.0) - 0.5), v = 0.75 * exp(-a * 34.0) * smoothstep(0.30, 0.62, tnoise(q * 0.008 + 5.0)) + 0.35 * exp(-b * 46.0);
    c = mix(c, veinc, sat1(veins * v)) + 0.018 * (tnoise(w * 0.02) - 0.5); rough = 0.12; return solid(c);
}

// ---------------------------------------------------------------- zzcfd: blocks of 16 pixels
//# node keyhole_paper | Keyhole wallpaper | Paint and paper | zzcfd
//# about Striped old wallpaper in chunky pixels, printed with keyholes and damp in places.
//# use surface
//# knob scale Blocks_a_unit 0.3 6 1.5
//# knob bright Brightness 0.5 5 2.2
//# knob damp Damp 0 1 0.4
//# knob motif Keyhole_brightness 0 3 1.75
//# color one First_stripe 0.155 0.19 0.115
//# color two Second_stripe 0.105 0.135 0.085
//# toggle flipped Upside_down 0
//# out height number
//# out rough number
vec4 keyhole_paper(vec3 p, float scale, float bright, float damp, float motif, vec3 one, vec3 two, float flipped, out float height, out float rough) {
    vec2 uv = sideOf(p) * scale, t = floor(uv * 16.0); vec3 c = mod(floor(t.x / 4.0), 2.0) < 0.5 ? one : two; vec2 m = mod(t + vec2(0.0, 8.0 * mod(floor(t.x / 8.0), 2.0)), vec2(8.0, 16.0)); if (flipped > 0.5) m.y = 15.0 - m.y;
    vec2 k = m - vec2(1.5, 9.5); bool on = length(k) < 1.9 || (abs(k.x) < 0.8 - k.y * 0.15 && k.y < 0.0 && k.y > -5.0); if (on) c *= motif;
    float d = smoothstep(0.95 - damp, 1.25 - damp, tnoise(uv * 1.7 + 9.0)); c = mix(c, c * vec3(0.45, 0.38, 0.28), d); height = on ? 0.7 : 0.5; rough = mix(0.9, 0.5, d); return solid(c * (0.85 + 0.25 * thash(t)) * bright);
}

//# node sleeping_wax | Sleeping wax | Strange | zzcfd
//# about Pale glowing wax blocks with rows of shut eyes in them, slowly breathing.
//# use surface
//# knob scale Blocks_a_unit 0.3 6 1.5
//# knob eyes Eyes 0 1 0.55
//# knob breath Breathing 0 1 0.25
//# knob glows Glow 0 8 2
//# color wax Wax 0.10 0.15 0.17
//# out height number
//# out rough number
//# out glow color
vec4 sleeping_wax(vec3 p, float scale, float eyes, float breath, float glows, vec3 wax, out float height, out float rough, out vec4 glow) {
    vec2 uv = sideOf(p) * scale, t = floor(uv * 16.0), q = mod(t, 16.0), cell = floor(uv * 2.0), g = fract(uv * 2.0) * 8.0; vec3 c = wax * (0.6 + 0.5 * thash(t)); height = 0.6;
    if (thash(cell + 300.0) > 1.0 - eyes && floor(g.y) == 3.0 && g.x > 1.5 && g.x < 6.5) { c *= 0.15; height = 0.2; }
    if (q.x < 0.5 || q.y < 0.5) { c *= 1.6; height = 0.8; }
    c *= 1.0 + breath * sin(time * 1.3 + uv.x + uv.y); glow = shine(c * glows); rough = 0.45; return solid(c);
}

// ---------------------------------------------------------------- zonkers: the town
//# node old_asphalt | Old wet asphalt | Built | zonkers
//# about A worn street with tarred cracks, mended squares, painted lines and puddles.
//# use surface
//# knob scale Meters_a_unit 0.5 12 3
//# knob cracks Cracks 0 1 0.6
//# knob patches Mended_patches 0 1 0.2
//# knob puddles Puddles 0 1 0.4
//# knob painted Painted_lines 0 1 0.6
//# color tar Asphalt 0.225 0.232 0.255
//# color linec Paint 0.78 0.78 0.74
//# out height number
//# out rough number
vec4 old_asphalt(vec3 p, float scale, float cracks, float patches, float puddles, float painted, vec3 tar, vec3 linec, out float height, out float rough) {
    vec2 w = sideOf(p) * scale + 40.0; float med = tnoise(w + 7.0), tex = thash(floor(w * 32.0)), b = tnoise(w * 0.7 + 32.0) * 0.6 + tnoise(w / 6.0 + 9.0) * 0.4; vec3 c = tar * (0.92 + 0.16 * tex + 0.14 * (med - 0.5)); c *= 1.0 - 0.13 * step(1.0 - patches, thash(floor(w * 0.5) + 11.0));
    float sx = mod(w.x, 2.6667), aa = max(px * scale, 0.002), ln = fall(0.05 + aa * 1.5, 0.05, min(sx, 2.6667 - sx)) * painted; c = mix(c, linec * (0.75 + 0.3 * tex), ln * (0.85 - 0.4 * smoothstep(0.55, 0.75, b)));
    float oil = tnoise(w * 1.3 + 33.0); c *= 1.0 - smoothstep(0.72, 0.85, oil) * 0.35; float crk = fall(0.035, 0.0, abs(tnoise(w * 0.5 + 21.0) - 0.5)) * step(1.02 - cracks, tnoise(w / 4.0 + 22.0) * 0.5 + 0.5); c *= 1.0 - 0.45 * crk;
    float wet = smoothstep(0.94 - 0.5 * puddles, 1.0 - 0.5 * puddles, tnoise(w * 0.45 + 31.0) * 0.7 + med * 0.3) * step(0.001, puddles); c *= mix(1.0, 0.55, wet); height = mix(clamp(0.45 + 0.25 * tex - 0.3 * crk + 0.2 * med, 0.0, 1.0), 0.4, wet); rough = mix(0.92, 0.04, wet); return solid(c);
}

//# node town_front | Town house front | Built | zonkers
//# about Rows of windows with curtains and frames, some of them lit, in brick, panel or crumbling plaster.
//# use surface
//# knob scale Meters_a_unit 2 30 7
//# knob lit Lit_windows 0 1 0.35
//# knob glows Light 0 6 1.6
//# knob seed Which_house 0 50 4
//# knob wide Wide_windows 0 1 0
//# color wallc Wall 0.62 0.42 0.35
//# color lamp Lamplight 1.0 0.72 0.34
//# color glassc Dark_glass 0.10 0.14 0.20
//# choice made Made_of Brick|Panels|Plaster 0
//# out height number
//# out rough number
//# out glow color
vec4 town_front(vec3 p, float scale, float lit, float glows, float seed, float wide, vec3 wallc, vec3 lamp, vec3 glassc, float made, out float height, out float rough, out vec4 glow) {
    vec2 m = sideOf(p) * scale + vec2(1.2, 1.7), cell = m / vec2(2.4, 3.4), id = floor(cell), f = fract(cell); float s = floor(seed) * 17.0, aa = clamp(px * scale * 0.5, 0.004, 0.5), h = chash(id, s + 1.0), h2 = chash(id, s + 2.0), h3 = chash(id, s + 3.0);
    vec2 lo = mix(vec2(0.14, 0.22), vec2(0.04, 0.34), wide), hi = 1.0 - mix(vec2(0.14, 0.20), vec2(0.04, 0.16), wide), w2 = smoothstep(lo - aa, lo + aa, f) * (1.0 - smoothstep(hi - aa, hi + aa, f)), b = m * vec2(2.4, 5.2) + 64.0; float w = w2.x * w2.y; b.x += 0.5 * mod(floor(b.y), 2.0); vec2 bf = fract(b);
    float joint = max(step(bf.x, 0.09), step(bf.y, 0.16)), bh1 = chash(floor(b), s + 5.0); vec3 trim = mix(wallc * 1.25, vec3(0.86, 0.80, 0.70), 0.35), c = wallc * (0.94 + 0.10 * chash(vec2(0.0, id.y), s)); c *= 1.0 - 0.20 * (1.0 - smoothstep(0.0, 0.06 + aa, f.y)); height = 0.5;
    if (made < 0.5) { c *= (0.88 + 0.22 * bh1) * (1.0 - 0.16 * joint); height -= 0.12 * joint; }
    else if (made < 1.5) { vec2 e = min(f, 1.0 - f) * vec2(2.4, 3.4); float seam = 1.0 - smoothstep(0.03, 0.07 + aa, min(e.x, e.y)); c *= (1.0 - 0.28 * seam) * (0.95 + 0.09 * chash(id + 7.0, s)); height -= 0.2 * seam; }
    else { float bare = smoothstep(0.66, 0.72, tnoise(m * vec2(0.55, 0.42) + s) * 0.75 + 0.25 * tnoise(m * 2.5 + s)); c = mix(c, vec3(0.50, 0.30, 0.24) * (0.8 + 0.3 * bh1) * (1.0 - 0.2 * joint), bare * 0.85); height -= bare * (0.12 + 0.08 * joint); }
    c *= 0.90 + 0.16 * tnoise(vec2(m.x * 2.7 + s, m.y * 0.23)); vec2 fo = vec2(0.055, 0.045), fr = smoothstep(lo - fo - aa, lo - fo + aa, f) * (1.0 - smoothstep(hi + fo - aa, hi + fo + aa, f)); float frame_ = fr.x * fr.y * (1.0 - w); c = mix(c, trim, frame_ * 0.8); height += 0.2 * frame_;
    float sill = step(lo.x - 0.09, f.x) * step(f.x, hi.x + 0.09) * step(lo.y - 0.105, f.y) * step(f.y, lo.y - 0.04); c = mix(c, trim * 1.15, sill); height += 0.35 * sill;
    vec2 at = (f - lo) / (hi - lo); float cover = h2 < 0.30 ? step(1.0 - (0.2 + 0.6 * h3), at.y) : h2 < 0.58 ? step(0.5 - (0.16 + 0.2 * h3), abs(at.x - 0.5)) : 0.0; vec3 cloth = mix(vec3(0.72, 0.66, 0.56), mix(vec3(0.60, 0.34, 0.30), vec3(0.40, 0.50, 0.52), step(0.5, h3)), step(0.6, fract(h3 * 7.0))) * (0.86 + 0.20 * step(0.5, fract(h2 < 0.30 ? at.y * 9.0 : at.x * 11.0)));
    float bars = max(1.0 - smoothstep(0.02, 0.035 + aa * 0.4, abs(f.x - 0.5)), 1.0 - smoothstep(0.02, 0.03 + aa * 0.4, abs(at.y - 0.62) * (hi.y - lo.y))), on = step(1.0 - lit, h); vec3 gl = mix(glassc * (0.75 + 0.45 * h3), cloth * 0.62, cover * 0.9), li = lamp * (1.06 - 0.22 * (1.0 - at.y)); li = mix(li, li * cloth * 1.1, cover);
    gl = mix(gl, trim * 0.75, bars * 0.9); c = mix(c, gl, w); glow = shine(li * on * w * (1.0 - bars * 0.9) * glows); height = clamp(height * (1.0 - w) + 0.1 * w, 0.0, 1.0); rough = mix(0.88, mix(0.06, 0.6, bars), w); return solid(c);
}

// ---------------------------------------------------------------- portark, multiplayer64, ggscapes
float pfbm3(vec3 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 3; i++) { s += a * vnoise(p); p = p * 2.03 + 17.1; a *= 0.5; } return s * 1.143; }
//# node bryce_rock | Grassy snowy rock | Stone and ground | portark
//# about A little world: bare stone on the cliffs, grass where it faces up and snow on the top.
//# use surface
//# knob scale Scale 0.5 8 2.5
//# knob bumps Bumps 0 2 0.7
//# knob grassy Grass -0.6 0.6 0
//# knob snowy Snow -0.8 0.8 0
//# color stonec Stone 0.80 0.75 0.70
//# color grassc Grass_color 0.674 0.743 0.481
//# color snowc Snow_color 0.977 0.982 1.0
//# out height number
//# out rough number
vec4 bryce_rock(vec3 p, float scale, float bumps, float grassy, float snowy, vec3 stonec, vec3 grassc, vec3 snowc, out float height, out float rough) {
    vec3 q = p * scale + 11.0; float e = 0.25, b0 = pfbm3(q); vec3 grad = vec3(pfbm3(q + vec3(e, 0.0, 0.0)) - b0, pfbm3(q + vec3(0.0, e, 0.0)) - b0, pfbm3(q + vec3(0.0, 0.0, e)) - b0) / e; float up = normalize(gN - grad * bumps).y; vec3 st = toLight(stonec), gr = toLight(grassc);
    vec3 c = mix(mix(st * 0.67, st, pfbm3(q * 3.0)), mix(gr * vec3(0.48, 0.73, 0.6), gr, pfbm3(q * 2.0 + 5.0)), smoothstep(0.35, 0.65, up + (b0 - 0.5) * 0.6 + grassy)); float s = smoothstep(0.72, 0.9, p.y + (b0 - 0.5) * 0.4 + snowy) * smoothstep(0.2, 0.6, up); c = mix(c, toLight(snowc), s);
    height = clamp(b0, 0.0, 1.0); rough = mix(0.92, 0.6, s); return solid(toShow(c));
}

//# node acid_pool | Swirling acid | Strange | multiplayer64
//# about Thick green acid that swirls slowly, with bright veins.
//# use surface
//# knob scale Meters_a_unit 0.5 20 5
//# knob speed Speed 0 5 1
//# knob veins Veins 0 3 1
//# knob glows Glow 0 4 0.7
//# color dark Dark 0.06 0.34 0.03
//# color pale Bright 0.28 0.80 0.08
//# color veinc Vein_color 0.30 0.55 0.10
//# out height number
//# out rough number
//# out glow color
vec4 acid_pool(vec3 p, float scale, float speed, float veins, float glows, vec3 dark, vec3 pale, vec3 veinc, out float height, out float rough, out vec4 glow) {
    vec2 w = sideOf(p) * scale + 60.0; float t = time * speed; vec2 q = w + vec2(tnoise(w * 0.35 + t * 0.10 + 41.0), tnoise(w * 0.35 - t * 0.08 + 142.0)) * 3.0; float a = tnoise(q * 0.5 + vec2(t * 0.10, -t * 0.06) + 43.0) * 0.6 + tnoise(q * 1.7 - vec2(t * 0.16, t * 0.12) + 44.0) * 0.4, v = 1.0 - smoothstep(0.0, 0.07, abs(a - 0.5));
    vec3 c = mix(dark, pale, smoothstep(0.25, 0.75, a)) + veinc * v * 0.55 * veins; glow = shine(c * glows); height = clamp(0.3 + 0.5 * a, 0.0, 1.0); rough = 0.08; return solid(c);
}

//# node sea_net | Sunlit sea floor | Stone and ground | ggscapes
//# about Sand under clear water, with the bright moving net the waves throw on it.
//# use surface
//# knob scale Meters_a_unit 0.5 12 3.5
//# knob depth Depth 0 2 0.25
//# knob net Light_net 0 2 1
//# knob speed Speed 0 4 1
//# knob glows Glow 0 1 0.15
//# color sandc Sand 0.80 0.72 0.54
//# out height number
//# out rough number
//# out glow color
vec4 sea_net(vec3 p, float scale, float depth, float net, float speed, float glows, vec3 sandc, out float height, out float rough, out vec4 glow) {
    vec2 w = sideOf(p) * scale, q = mod(w * 0.72, vec2(TAU)) - 250.0, i = q; float t = time * 0.45 * speed + 23.0, k = 1.0;
    for (int n = 0; n < 4; n++) { float a = t * (1.0 - 3.5 / float(n + 1)); i = q + vec2(cos(a - i.x) + sin(a + i.y), sin(a - i.y) + cos(a + i.x)); k += 1.0 / length(vec2(q.x / (sin(i.x + a) / 0.005), q.y / (cos(i.y + a) / 0.005))); }
    k = 1.17 - pow(k / 4.0, 1.4); k = clamp(pow(abs(k), 8.0), 0.0, 1.6); float rip = 0.5 + 0.5 * sin(w.y * 9.0 + tfbm(w * 0.8) * 14.0), gr = thash(floor(w * 60.0)); vec3 l = exp(-depth * vec3(2.8, 1.55, 1.2)), c = sandc * (0.84 + 0.12 * gr + 0.12 * rip) * l;
    glow = shine(c * k * net * glows * 4.0); height = clamp(0.3 + 0.4 * rip + 0.1 * gr, 0.0, 1.0); rough = 0.9; return solid(c * mix(1.0, 0.50 + 1.9 * k, net * 0.6));
}

// ---------------------------------------------------------------- shiny: metals and stones on a jeweler's bench
float softRect(vec3 d, vec3 a, vec2 h, float s, float bar) {
    float z = dot(d, a); if (z <= 0.02) return 0.0;
    vec3 r = normalize(cross(vec3(0.0, 1.0, 0.0), a)), t = cross(a, r); vec2 q = vec2(dot(d, r), dot(d, t)) / z, e = abs(q) - h;
    float w = 1.0 - smoothstep(-s, s, max(e.x, e.y)), b = max(1.0 - smoothstep(0.02, 0.02 + s, abs(q.x)), 1.0 - smoothstep(0.02, 0.02 + s, abs(q.y))); return w * (1.0 - bar * b);
}
// what a stone sees: a workshop with a window, a warm lamp, a strip light, and little lights that make it sparkle
vec3 workshop(vec3 d) {
    float s = 0.044, k = 0.957; vec3 c = mix(vec3(0.050, 0.032, 0.022), vec3(0.17, 0.16, 0.165), smoothstep(-0.5, 0.9, d.y));
    c += vec3(3.3, 3.8, 4.4) * softRect(d, normalize(vec3(-0.75, 0.62, 0.60)), vec2(0.50, 0.42), s, 0.79) * k; c += vec3(6.5, 4.6, 2.7) * softRect(d, normalize(vec3(0.80, 0.66, 0.30)), vec2(0.24, 0.24), s, 0.0) * k;
    c += vec3(1.7, 2.0, 2.5) * softRect(d, normalize(vec3(0.10, 0.42, -0.90)), vec2(1.1, 0.10), s, 0.0) * k; c += vec3(2.3, 2.2, 2.0) * softRect(d, normalize(vec3(0.05, 0.99, 0.12)), vec2(0.45, 0.30), s, 0.0) * k;
    vec3 q = d * 5.0, i = floor(q); float h = rnd3(i + 3.0), t = length(fract(q) - 0.5 - (rnd33(i) - 0.5) * 0.5); return c + step(0.80, h) * (1.0 - smoothstep(0.05, 0.17, t)) * smoothstep(-0.1, 0.3, d.y) * mix(vec3(9.0, 7.0, 5.0), vec3(6.0, 8.0, 10.0), fract(h * 57.0)) * 0.8;
}
float dielectric(float ci, float n1, float n2) { float s = n1 / n2, k = 1.0 - s * s * (1.0 - ci * ci); if (k <= 0.0) return 1.0; float ct = sqrt(k), a = (n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), b = (n1 * ct - n2 * ci) / (n1 * ct + n2 * ci); return 0.5 * (a * a + b * b); }
vec3 hueRing(float h) { return clamp(abs(fract(h + vec3(0.0, 0.667, 0.333)) * 6.0 - 3.0) - 1.0, vec3(0.0), vec3(1.0)); }

//# node meteor_iron | Meteorite iron | Metal | shiny
//# about Etched iron from a meteorite, with long crystals crossing at sixty degrees.
//# use surface
//# knob scale Scale 0.2 5 1
//# knob contrast Contrast 0 1.6 1
//# knob dull Roughness 0.05 0.8 0.3
//# color iron Iron 0.78 0.77 0.76
//# out height number
//# out rough number
//# out metal number
vec4 meteor_iron(vec3 p, float scale, float contrast, float dull, vec3 iron, out float height, out float rough, out float metal) {
    vec2 x = sideOf(p) * scale * 9.0; float tone = 0.55, top = -1.0;
    for (int i = 0; i < 3; i++) { float n = float(i), an = n * 1.0472 + 0.35, a = dot(x, vec2(cos(an), sin(an))), b = dot(x, vec2(-sin(an), cos(an))), row = floor(a * 1.7), h = rnd3(vec3(row, n, floor(b * 0.28 + rnd3(vec3(row, n, 5.0)) * 7.0))); if (h > top) { top = h; float e = abs(fract(a * 1.7) - 0.5); tone = mix(0.42 + 0.42 * fract(h * 37.0), 0.95, smoothstep(0.40, 0.47, e)); } }
    float k = 1.0 + (tone * 1.25 - 1.0) * contrast; height = clamp(tone, 0.0, 1.0); rough = clamp(dull + 0.10 * (1.0 - tone), 0.03, 1.0); metal = 1.0; return solid(toShow(toLight(iron) * k));
}

//# node oxide_titanium | Rainbow titanium | Metal | shiny
//# about Titanium with an oxide skin whose color drifts along the piece and with the angle.
//# use surface
//# knob scale Scale 0.1 4 0.7
//# knob shift Color_shift 0 1 0
//# knob angle Changes_with_angle 0 1.5 0.35
//# knob cloudy Cloudy 0 2 0.55
//# knob brushed Brushed 0 1 0.5
//# out height number
//# out rough number
//# out metal number
vec4 oxide_titanium(vec3 p, float scale, float shift, float angle, float cloudy, float brushed, out float height, out float rough, out float metal) {
    vec2 u = sideOf(p) * scale; float f = max(dot(gN, gV), 0.0), t = u.x * 0.32 + u.y * 0.6 + cloudy * vnoise(p * scale * 1.3 + 9.0) + angle * f + shift; vec3 c = 0.10 + 0.80 * pow(0.5 + 0.5 * cos(TAU * (t + vec3(0.0, 0.33, 0.67))), vec3(1.3));
    height = clamp(0.5 + (vnoise(vec3(u.x * 26.0, u.y * 190.0, 0.0)) - 0.5) * brushed, 0.0, 1.0); rough = 0.2 + 0.15 * brushed; metal = 1.0; return solid(toShow(c));
}

//# node malachite | Malachite | Gems and glass | shiny
//# about Polished green stone with rings of light and dark around one spot.
//# use surface
//# knob scale Scale 0.2 4 0.8
//# knob rings Rings 8 90 34
//# knob warp Uneven 0 2 1
//# color dark Dark_green 0.10 0.326 0.244
//# color pale Pale_green 0.335 0.703 0.533
//# out rough number
vec4 malachite(vec3 p, float scale, float rings, float warp, vec3 dark, vec3 pale, out float rough) {
    vec3 q = p * scale; float r = length(q - vec3(0.35, 0.15, 0.2)) + (0.35 * vnoise(q * 1.7 + 9.0) + 0.05 * vnoise(q * 7.0 + 9.0)) * warp, b = 0.5 + 0.5 * sin(r * rings + 3.0 * sin(r * 9.0)); rough = 0.08; return solid(toShow(mix(toLight(dark), toLight(pale), smoothstep(0.1, 0.9, b))));
}

//# node lapis_lazuli | Lapis lazuli | Gems and glass | shiny
//# about Deep blue stone with white clouds and flecks of gold.
//# use surface
//# knob scale Scale 0.3 5 1.2
//# knob clouds White_clouds 0 1.5 0.55
//# knob flecks Gold_flecks 0 0.5 0.2
//# color dark Dark_blue 0.123 0.187 0.481
//# color pale Blue 0.218 0.326 0.703
//# color goldc Gold 1.0 0.872 0.579
//# out rough number
//# out metal number
vec4 lapis_lazuli(vec3 p, float scale, float clouds, float flecks, vec3 dark, vec3 pale, vec3 goldc, out float rough, out float metal) {
    vec3 q = p * scale + 5.0, c = mix(toLight(dark), toLight(pale), vnoise(q * 4.0)); c = mix(c, vec3(0.42, 0.46, 0.55), sat1(clouds * smoothstep(0.70, 0.85, vnoise(q * 3.1 + 5.0)))); float f = smoothstep(1.0 - flecks, 1.06 - flecks, vnoise(q * 15.0 + 2.0)); c = mix(c, toLight(goldc), f); rough = mix(0.08, 0.25, f); metal = step(0.5, f); return solid(toShow(c));
}

vec3 opalFire(vec3 p, vec3 d) { vec3 c = floor(p * 6.2 + 1.3 * vec3(vnoise(p * 6.0), vnoise(p * 6.0 + 9.0), vnoise(p * 6.0 + 17.0))), r = rnd33(c + 2.0); float k = abs(dot(d, normalize(r - 0.5001))); return hueRing(r.y + k * 1.1) * smoothstep(0.50, 1.0, fract(r.x * 7.3 + k * 1.7)) * 1.7; }
//# node fire_opal | Precious opal | Gems and glass | shiny
//# about Milky stone with patches of every color that change as you walk around it.
//# use surface
//# knob scale Scale 0.2 4 1
//# knob fire Fire 0 3 1
//# knob milk Milk 0 1.5 0.5
//# knob reflect_ Reflection 0 2 1
//# color body Body 0.80 0.84 0.88
//# out rough number
//# out glow color
vec4 fire_opal(vec3 p, float scale, float fire, float milk, float reflect_, vec3 body, out float rough, out vec4 glow) {
    vec3 n = normalize(gN), d = refract(-gV, n, 1.0 / 1.45), q = p * scale + 5.0; float l = 0.9, ci = max(dot(gV, n), 0.0); vec3 e = opalFire(q + d * l * 0.12, d) + 0.4 * opalFire(q + d * l * 0.6, d); e = e * (1.0 - exp(-3.0 * l)) * 0.62 * 0.78 * fire + toLight(body) * 0.55 * (1.0 - exp(-milk));
    e += dielectric(ci, 1.0, 1.45) * workshop(reflect(-gV, n)) * reflect_; glow = shine(toShow(min(e, vec3(3.0)))); rough = 0.06; return solid(body * 0.06);
}

//# node moonstone | Moonstone and labradorite | Gems and glass | shiny
//# about A cloudy stone that flashes when its hidden layers catch the window.
//# use surface
//# knob scale Scale 0.2 4 1
//# knob flash Flash 0 4 1.3
//# knob turned Turn_the_layers -3.14 3.14 0
//# knob reflect_ Reflection 0 2 1
//# color sheen Sheen 0.62 0.78 1.0
//# color body Body 0.62 0.64 0.70
//# toggle many Many_colors 0
//# out rough number
//# out glow color
vec4 moonstone(vec3 p, float scale, float flash, float turned, float reflect_, vec3 sheen, vec3 body, float many, out float rough, out vec4 glow) {
    vec3 n = normalize(gN), d = refract(-gV, n, 1.0 / 1.53), q = p * scale + 5.0, l = normalize(vec3(-0.35, 0.85, 0.40)), h = normalize(l - d), a = normalize(vec3(0.14, 0.08, 1.0)); a = vec3(cos(turned) * a.x + sin(turned) * a.z, a.y, cos(turned) * a.z - sin(turned) * a.x);
    float s = pow(abs(dot(h, a)), many > 0.5 ? 16.0 : 9.0), w = vnoise(q * 2.6 + 3.0), ci = max(dot(gV, n), 0.0); vec3 c = many > 0.5 ? hueRing(0.36 + 0.42 * vnoise(q * 1.9 + 7.0)) * smoothstep(0.25, 0.6, w) * 1.9 : toLight(sheen) * (0.6 + 0.8 * w), dark = toLight(body) * (many > 0.5 ? 0.12 : 0.45);
    vec3 e = s * c * flash * 0.8 + dark + dielectric(ci, 1.0, 1.53) * workshop(reflect(-gV, n)) * reflect_; glow = shine(toShow(min(e, vec3(3.0)))); rough = 0.06; return solid(body * 0.06);
}

vec3 facetOf(vec3 n, float cuts) { float a = TAU / cuts, b = TAU / cuts, th = (floor(atan(n.z, n.x + 1e-5) / a) + 0.5) * a, ph = (floor(asin(clamp(n.y, -0.999, 0.999)) / b) + 0.5) * b; return vec3(cos(ph) * cos(th), sin(ph), cos(ph) * sin(th)); }
//# node cut_gem | Cut gemstone | Gems and glass | shiny
//# about A faceted stone that bends the light of a workshop through it, once for each color. Best on a ball.
//# use surface
//# knob ior Bends_light 1.3 2.6 1.77
//# knob fire Splits_colors 0 0.3 0.05
//# knob depth Color_depth 0 3 0.8
//# knob cuts Facets 5 40 14 1
//# knob bright Brightness 0.2 4 1.2
//# color tint Color 0.92 0.16 0.24
//# toggle round_ No_facets 0
//# out rough number
//# out glow color
vec4 cut_gem(vec3 p, float ior, float fire, float depth, float cuts, float bright, vec3 tint, float round_, out float rough, out vec4 glow) {
    float k = floor(cuts + 0.5); vec3 x = normalize(gN), d = -gV, m = round_ > 0.5 ? x : facetOf(x, k), ab = -log(clamp(toLight(tint), vec3(0.004), vec3(1.0))) * depth, sum = vec3(0.0); if (dot(d, m) > -0.02) m = x; float ci = max(-dot(d, m), 0.0);
    for (int ch = 0; ch < 3; ch++) {
        vec3 pick = ch == 0 ? vec3(1.0, 0.0, 0.0) : ch == 1 ? vec3(0.0, 1.0, 0.0) : vec3(0.0, 0.0, 1.0); float n = ior + fire * (ch == 0 ? -0.5 : ch == 1 ? 0.0 : 0.6), F = dielectric(ci, 1.0, n), L = F * dot(workshop(reflect(d, m)), pick), a = 1.0 - F; vec3 r = refract(d, m, 1.0 / n), q = x;
        for (int b = 0; b < 6; b++) {
            float t = max(-2.0 * dot(r, q), 0.05); q = normalize(q + r * t); a *= exp(-dot(ab, pick) * t * 0.5); vec3 nm = round_ > 0.5 ? q : facetOf(q, k); float c = dot(r, nm); if (c <= 0.0) { nm = q; c = max(dot(r, nm), 0.001); }
            float f = dielectric(c, n, 1.0); if (f < 1.0) { L += a * (1.0 - f) * dot(workshop(refract(r, -nm, n)), pick); a *= f; }
            r = reflect(r, nm); if (a < 0.012) break;
        }
        sum += pick * (L + a * 0.10);
    }
    sum *= bright; glow = shine(toShow(sum / (1.0 + sum * 0.3))); rough = 0.03; return solid(tint * 0.03);
}

// ---------------------------------------------------------------- touch-grass, twilight
//# node greasy_glass | Greasy glass | Gems and glass | touch-grass
//# about Dark glass with wiped streaks, smudges and a big fingerprint on it.
//# use surface
//# knob scale Scale 0.2 4 0.8
//# knob smudge Smudges 0 2 1
//# knob streaks Streaks 0 2 1
//# knob finger Fingerprint 0 2 1
//# color glassc Glass 0.05 0.07 0.08
//# color grease Grease 0.42 0.44 0.44
//# out rough number
vec4 greasy_glass(vec3 p, float scale, float smudge, float streaks, float finger, vec3 glassc, vec3 grease, out float rough) {
    vec2 u = sideOf(p) * scale + 0.5; float f = tfbm(u * 2.3 + vec2(3.7, 1.3)), st = tfbm(vec2((u.x + u.y * 0.35) * 9.0, u.y * 1.2) + 11.0), pr = length(u - vec2(0.68, 0.62)), mark = (1.0 - smoothstep(0.0, 0.25, pr)) * (0.6 + 0.4 * sin(pr * 160.0));
    float s = clamp(smoothstep(0.45, 0.8, f) * 0.8 * smudge + smoothstep(0.55, 0.85, st) * 0.5 * streaks + mark * 0.6 * finger, 0.0, 1.0); rough = mix(0.03, 0.55, s); return solid(mix(glassc, grease, s * 0.35));
}

//# node slick_flesh | Slick flesh | Cloth and skin | pevil
//# about Bare wet flesh, slimy in the light and with red shining through at its rim.
//# use surface
//# knob scale Scale 0.3 8 2.5
//# knob wet Slime 0 1 0.8
//# knob through Light_through_the_rim 0 3 1
//# knob mottle Blotches 0 1 0.5
//# color flesh Flesh 0.66 0.30 0.28
//# out height number
//# out rough number
//# out glow color
vec4 slick_flesh(vec3 p, float scale, float wet, float through, float mottle, vec3 flesh, out float height, out float rough, out vec4 glow) {
    vec3 w = p * scale + 3.0;
    float n = jfbm(w), rim = pow(1.0 - max(dot(gN, gV), 0.0), 3.0);
    vec3 c = flesh * (1.0 + n * 0.7 * mottle);
    glow = shine(c * vec3(1.0, 0.35, 0.3) * rim * wet * through * 0.8);
    height = clamp(0.5 + 0.5 * n, 0.0, 1.0);
    rough = mix(0.85, 0.22, wet);
    return solid(c);
}

//# node hologram | Hologram skin | Strange | twilight
//# about A see-through projection made of running lines, brightest at its rim.
//# use surface
//# knob lines Lines 5 200 45
//# knob speed Speed -4 4 1
//# knob rim Rim 0 5 2
//# knob flicker Flicker 0 1 0.15
//# knob glows Glow 0 4 1
//# color tint Color 0.25 0.80 1.0
//# out rough number
//# out glow color
vec4 hologram(vec3 p, float lines, float speed, float rim, float flicker, float glows, vec3 tint, out float rough, out vec4 glow) {
    float fr = pow(1.0 - max(dot(gN, gV), 0.0), 3.0), sl = 0.5 + 0.5 * sin(p.y * lines * TAU * 0.5 - time * 8.0 * speed); vec3 c = tint * (0.6 + fr * rim) * (0.6 + 0.6 * sl) * (0.35 + 0.4 * sl) * 1.4 * (1.0 - flicker + flicker * sin(time * 30.0)); glow = shine(c * glows); rough = 0.4; return solid(tint * 0.03);
}
