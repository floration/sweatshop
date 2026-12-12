// common.glsl - shared by the 3D shaders. Included, never compiled on its own.
layout(push_constant) uniform P { mat4 vp; vec4 cam; vec4 right; vec4 up; vec4 fwd; } pc;

float hash13(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float vnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    float a = hash13(i), b = hash13(i + vec3(1,0,0)), c = hash13(i + vec3(0,1,0)), d = hash13(i + vec3(1,1,0));
    float e = hash13(i + vec3(0,0,1)), g = hash13(i + vec3(1,0,1)), h = hash13(i + vec3(0,1,1)), k = hash13(i + vec3(1,1,1));
    return mix(mix(mix(a, b, f.x), mix(c, d, f.x), f.y), mix(mix(e, g, f.x), mix(h, k, f.x), f.y), f.z) * 2.0 - 1.0;
}
float fbm(vec3 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { s += vnoise(p) * a; p = p * 2.07 + vec3(1.7, 9.2, 3.1); a *= 0.5; } return s; }
// distance to the nearest random feature point: blobby cells
float cells(vec3 p) {
    vec3 i = floor(p), f = fract(p); float d = 8.0;
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec3 o = vec3(x, y, z); vec3 r = o + vec3(hash13(i + o), hash13(i + o + 17.0), hash13(i + o + 41.0)) - f; d = min(d, dot(r, r)); }
    return sqrt(d);
}

float won() { return pc.fwd.w > 5.0 ? 1.0 : 0.0; }
float pulse() { return pc.fwd.w - won() * 10.0; }

vec3 skyColor(vec3 d) {
    float t = pc.cam.w, pu = pulse(), w = won();
    float h = clamp(d.y, -1.0, 1.0);
    vec3 zen = mix(vec3(0.10, 0.01, 0.02), vec3(0.42, 0.22, 0.30), w);
    vec3 hor = mix(vec3(0.50, 0.12, 0.10), vec3(0.95, 0.70, 0.55), w);
    vec3 col = mix(hor, zen, pow(clamp(h, 0.0, 1.0), 0.55));
    if (h < 0.0) col = mix(hor, vec3(0.18, 0.02, 0.03), clamp(-h * 3.0, 0.0, 1.0));
    // veins across the membrane of the sky
    if (h > 0.02) {
        vec2 q = d.xz / (h + 0.15) * 1.6;
        float v = abs(fbm(vec3(q * 0.9, t * 0.02)));
        float v2 = abs(vnoise(vec3(q * 2.4 + 5.0, 1.0)));
        float lines = smoothstep(0.06, 0.0, v) * 0.9 + smoothstep(0.05, 0.0, v2) * 0.5;
        col = mix(col, vec3(0.30, 0.02, 0.05) * (1.0 + pu * 0.8), lines * smoothstep(0.02, 0.25, h) * 0.75);
        float cl = fbm(vec3(q * 0.35 + vec2(t * 0.01, 0.0), 3.0));
        col += vec3(0.25, 0.06, 0.05) * smoothstep(0.0, 0.5, cl) * smoothstep(0.0, 0.3, h);
    }
    // a distant heart that lights the world, swelling on each beat
    vec3 sd = normalize(vec3(0.35, 0.55, -0.75));
    float s = max(dot(d, sd), 0.0);
    col += vec3(1.0, 0.25, 0.2) * pow(s, 60.0) * (1.2 + pu * 1.5) + vec3(0.6, 0.12, 0.1) * pow(s, 6.0) * (0.35 + pu * 0.4);
    col += vec3(0.2, 0.02, 0.02) * pu * 0.3;
    return col;
}
